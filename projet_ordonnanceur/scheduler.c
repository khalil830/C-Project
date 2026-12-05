#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "scheduler.h"

#define GANTT_PER_ROW 10

const char *algo_name(Algo a)
{
    switch (a) {
    case ALGO_FCFS:     return "FCFS (premier arrive, premier servi)";
    case ALGO_SJF:      return "SJF (plus court d'abord, non preemptif)";
    case ALGO_PRIORITY: return "Priorite (non preemptif)";
    case ALGO_RR:       return "Round Robin";
    }
    return "?";
}

/* ---------- Diagramme de Gantt ---------- */

static void add_slice(SimResult *r, int pid, int start, int end)
{
    if (r->gcount > 0) {
        GanttSlice *last = &r->gantt[r->gcount - 1];
        if (last->pid == pid && last->end == start) {   /* fusion des tranches contigues */
            last->end = end;
            return;
        }
    }
    if (r->gcount == r->gcap) {
        int newcap = r->gcap ? r->gcap * 2 : 16;
        GanttSlice *tmp = realloc(r->gantt, (size_t)newcap * sizeof *tmp);
        if (!tmp) {
            r->ok = 0;
            return;
        }
        r->gantt = tmp;
        r->gcap = newcap;
    }
    r->gantt[r->gcount].pid   = pid;
    r->gantt[r->gcount].start = start;
    r->gantt[r->gcount].end   = end;
    r->gcount++;
}

/* ---------- Algorithmes non preemptifs : FCFS, SJF, Priorite ---------- */

/* Retourne 1 si 'a' doit passer avant 'b' selon l'algorithme. */
static int better(const SimEntry *a, const SimEntry *b, Algo algo)
{
    int ka = 0, kb = 0;

    if (algo == ALGO_SJF)      { ka = a->burst;    kb = b->burst; }
    if (algo == ALGO_PRIORITY) { ka = a->priority; kb = b->priority; }

    if (ka != kb)
        return ka < kb;
    if (a->arrival != b->arrival)       /* departage : arrivee, puis id */
        return a->arrival < b->arrival;
    return a->pid < b->pid;
}

static void run_nonpreemptive(SimResult *r, Algo algo)
{
    int n = r->n, time = 0, finished = 0;
    int *done = calloc((size_t)n, sizeof *done);
    if (!done) {
        r->ok = 0;
        return;
    }

    while (finished < n && r->ok) {
        int best = -1;
        for (int i = 0; i < n; i++)
            if (!done[i] && r->entries[i].arrival <= time &&
                (best < 0 || better(&r->entries[i], &r->entries[best], algo)))
                best = i;

        if (best < 0) {                         /* personne n'est arrive : CPU inactif */
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!done[i] && r->entries[i].arrival < next)
                    next = r->entries[i].arrival;
            add_slice(r, -1, time, next);
            time = next;
            continue;
        }

        SimEntry *e = &r->entries[best];
        e->start = time;
        add_slice(r, e->pid, time, time + e->burst);
        time += e->burst;
        e->finish = time;
        done[best] = 1;
        finished++;
    }
    free(done);
}

/* ---------- Round Robin ---------- */

static void run_rr(SimResult *r, int quantum)
{
    int n = r->n;
    int *rem     = malloc((size_t)n * sizeof *rem);
    int *order   = malloc((size_t)n * sizeof *order);   /* indices tries par arrivee */
    int *queue   = malloc((size_t)n * sizeof *queue);   /* file circulaire */
    int head = 0, count = 0, next_arr = 0, time = 0, finished = 0;

    if (!rem || !order || !queue) {
        free(rem); free(order); free(queue);
        r->ok = 0;
        return;
    }

    for (int i = 0; i < n; i++) {
        rem[i] = r->entries[i].burst;
        order[i] = i;
    }
    /* tri par insertion (arrivee, puis id) */
    for (int i = 1; i < n; i++) {
        int key = order[i], j = i - 1;
        while (j >= 0 && better(&r->entries[key], &r->entries[order[j]], ALGO_FCFS)) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = key;
    }

    while (finished < n && r->ok) {
        /* admission des processus arrives */
        while (next_arr < n && r->entries[order[next_arr]].arrival <= time) {
            queue[(head + count) % n] = order[next_arr++];
            count++;
        }
        if (count == 0) {                       /* CPU inactif jusqu'a la prochaine arrivee */
            int next = r->entries[order[next_arr]].arrival;
            add_slice(r, -1, time, next);
            time = next;
            continue;
        }

        int i = queue[head];
        head = (head + 1) % n;
        count--;

        SimEntry *e = &r->entries[i];
        if (e->start < 0)
            e->start = time;

        int run = rem[i] < quantum ? rem[i] : quantum;
        add_slice(r, e->pid, time, time + run);
        time += run;
        rem[i] -= run;

        /* les arrivees pendant l'execution passent AVANT le processus interrompu */
        while (next_arr < n && r->entries[order[next_arr]].arrival <= time) {
            queue[(head + count) % n] = order[next_arr++];
            count++;
        }
        if (rem[i] > 0) {
            queue[(head + count) % n] = i;
            count++;
        } else {
            e->finish = time;
            finished++;
        }
    }
    free(rem);
    free(order);
    free(queue);
}

/* ---------- Interface publique ---------- */

SimResult sim_run(const Process *list, Algo algo, int quantum)
{
    SimResult r;
    memset(&r, 0, sizeof r);

    if (algo == ALGO_RR)
        snprintf(r.algo, sizeof r.algo, "Round Robin (quantum = %d)", quantum);
    else
        snprintf(r.algo, sizeof r.algo, "%s", algo_name(algo));

    int n = list_count(list);
    if (n == 0 || (algo == ALGO_RR && quantum < 1))
        return r;

    r.entries = malloc((size_t)n * sizeof *r.entries);
    if (!r.entries)
        return r;
    r.n = n;

    int i = 0;
    for (const Process *p = list; p; p = p->next, i++) {
        SimEntry *e = &r.entries[i];
        e->pid = p->id;
        strncpy(e->name, p->name, NAME_LEN - 1);
        e->name[NAME_LEN - 1] = '\0';
        e->arrival  = p->arrival;
        e->burst    = p->burst;
        e->priority = p->priority;
        e->start = e->finish = -1;
    }

    r.ok = 1;
    if (algo == ALGO_RR)
        run_rr(&r, quantum);
    else
        run_nonpreemptive(&r, algo);

    if (!r.ok)
        return r;

    double sw = 0, st = 0;
    for (i = 0; i < n; i++) {
        SimEntry *e = &r.entries[i];
        e->turnaround = e->finish - e->arrival;
        e->waiting    = e->turnaround - e->burst;
        sw += e->waiting;
        st += e->turnaround;
    }
    r.avg_wait = sw / n;
    r.avg_turnaround = st / n;
    return r;
}

void sim_free(SimResult *r)
{
    free(r->entries);
    free(r->gantt);
    memset(r, 0, sizeof *r);
}

static void print_gantt(FILE *out, const SimResult *r)
{
    fprintf(out, "\nDiagramme de Gantt :\n");
    for (int base = 0; base < r->gcount; base += GANTT_PER_ROW) {
        int last = base + GANTT_PER_ROW;
        if (last > r->gcount)
            last = r->gcount;

        for (int i = base; i < last; i++) {
            char label[16];
            if (r->gantt[i].pid < 0)
                snprintf(label, sizeof label, "IDLE");
            else
                snprintf(label, sizeof label, "P%d", r->gantt[i].pid);
            fprintf(out, "| %-5s ", label);
        }
        fprintf(out, "|\n");
        for (int i = base; i < last; i++)
            fprintf(out, "%-8d", r->gantt[i].start);
        fprintf(out, "%d\n", r->gantt[last - 1].end);
    }
}

void sim_print_by_priority(FILE *out, const SimResult *r)
{
    fprintf(out, "\nTemps d'attente moyen par priorite :\n");
    fprintf(out, "%-10s %-12s %-14s\n", "Priorite", "Processus", "Attente moy.");
    for (int p = 0; p <= MAX_PRIORITY; p++) {
        int count = 0;
        double sum = 0;
        for (int i = 0; i < r->n; i++) {
            if (r->entries[i].priority == p) {
                count++;
                sum += r->entries[i].waiting;
            }
        }
        if (count > 0)
            fprintf(out, "%-10d %-12d %-14.2f\n", p, count, sum / count);
    }
}

void sim_print(FILE *out, const SimResult *r)
{
    if (!r->ok) {
        fprintf(out, "Simulation impossible (liste vide ou parametre invalide).\n");
        return;
    }
    fprintf(out, "\n=== %s ===\n", r->algo);
    fprintf(out, "%-5s %-16s %8s %6s %5s %6s %6s %8s %9s\n",
            "ID", "Nom", "Arrivee", "Duree", "Prio", "Debut", "Fin", "Attente", "Rotation");
    fprintf(out, "----------------------------------------------------------------------------\n");
    for (int i = 0; i < r->n; i++) {
        const SimEntry *e = &r->entries[i];
        fprintf(out, "%-5d %-16s %8d %6d %5d %6d %6d %8d %9d\n",
                e->pid, e->name, e->arrival, e->burst, e->priority,
                e->start, e->finish, e->waiting, e->turnaround);
    }
    print_gantt(out, r);
    fprintf(out, "\nTemps d'attente moyen   : %.2f\n", r->avg_wait);
    fprintf(out, "Temps de rotation moyen : %.2f\n", r->avg_turnaround);
    sim_print_by_priority(out, r);
}

void sim_compare(const Process *list, int quantum)
{
    Algo algos[] = { ALGO_FCFS, ALGO_SJF, ALGO_PRIORITY, ALGO_RR };

    printf("\n%-42s %14s %16s\n", "Algorithme", "Attente moy.", "Rotation moy.");
    printf("------------------------------------------------------------------------\n");
    for (int i = 0; i < 4; i++) {
        SimResult r = sim_run(list, algos[i], quantum);
        if (r.ok)
            printf("%-42s %14.2f %16.2f\n", r.algo, r.avg_wait, r.avg_turnaround);
        else
            printf("%-42s %14s %16s\n", r.algo, "-", "-");
        sim_free(&r);
    }
}
