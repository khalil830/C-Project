/* "It does not matter how slowly you go as long as you do not stop"
        -Confucius */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "process.h"
#include "scheduler.h"
#include "memory.h"
#include "storage.h"
#include "input.h"

#define DATA_FILE "processus.txt"
#define DEFAULT_MEMORY 1024
#define MAX_MEM_TOTAL 1000000

/* ---------- Saisie d'un processus ---------- */

/* Demande tous les champs sauf l'id. Retourne 0 si OK, -1 si EOF. */
static int ask_fields(char *name, int *arrival, int *burst, int *priority, int *memory)
{
    if (read_name("Nom : ", name, NAME_LEN) != 0)
        return -1;
    if (read_int("Date d'arrivee (>= 0) : ", 0, MAX_TIME, arrival) != 0)
        return -1;
    if (read_int("Duree d'execution (>= 1) : ", 1, MAX_TIME, burst) != 0)
        return -1;
    if (read_int("Priorite (0 = la plus forte, 9 = la plus faible) : ", 0, MAX_PRIORITY, priority) != 0)
        return -1;
    if (read_int("Memoire necessaire (>= 1) : ", 1, MAX_MEMORY, memory) != 0)
        return -1;
    return 0;
}

/* ---------- Actions sur la liste ---------- */

static void action_add(Process **list, int *modified)
{
    int id, arrival, burst, priority, memory;
    char name[NAME_LEN];

    if (read_int("Identifiant (>= 1) : ", 1, MAX_TIME, &id) != 0)
        return;
    if (list_find(*list, id))
    {
        printf("Erreur : l'identifiant %d existe deja.\n", id);
        return;
    }
    if (ask_fields(name, &arrival, &burst, &priority, &memory) != 0)
        return;

    Process *p = process_new(id, name, arrival, burst, priority, memory);
    if (!p)
    {
        puts("Erreur : memoire insuffisante.");
        return;
    }
    if (list_add(list, p) != 0)
    {
        free(p);
        puts("Erreur : ajout impossible.");
        return;
    }
    *modified = 1;
    puts("Processus ajoute.");
}

static void action_remove(Process **list, MemoryPool *pool, int *modified)
{
    int id;
    if (read_int("Identifiant a supprimer : ", 1, MAX_TIME, &id) != 0)
        return;

    if (list_remove(list, id) == 0)
    {
        mem_free(pool, id); /* libere aussi sa memoire s'il en avait */
        *modified = 1;
        puts("Processus supprime.");
    }
    else
    {
        puts("Processus introuvable.");
    }
}

static void action_modify(Process *list, int *modified)
{
    int id;
    if (read_int("Identifiant a modifier : ", 1, MAX_TIME, &id) != 0)
        return;

    Process *p = list_find(list, id);
    if (!p)
    {
        puts("Processus introuvable.");
        return;
    }
    printf("Valeurs actuelles : %s, arrivee=%d, duree=%d, prio=%d, memoire=%d\n",
           p->name, p->arrival, p->burst, p->priority, p->memory);
    puts("Saisissez les nouvelles valeurs :");

    int arrival, burst, priority, memory;
    char name[NAME_LEN];
    if (ask_fields(name, &arrival, &burst, &priority, &memory) != 0)
        return;

    strncpy(p->name, name, NAME_LEN - 1);
    p->name[NAME_LEN - 1] = '\0';
    p->arrival = arrival;
    p->burst = burst;
    p->priority = priority;
    p->memory = memory;
    *modified = 1;
    puts("Processus modifie.");
}

static void action_search(Process *list)
{
    int mode;
    puts("1. Par identifiant");
    puts("2. Par nom");
    if (read_int("Choix : ", 1, 2, &mode) != 0)
        return;

    if (mode == 1)
    {
        int id;
        if (read_int("Identifiant : ", 1, MAX_TIME, &id) != 0)
            return;
        Process *p = list_find(list, id);
        if (p)
        {
            Process copy = *p;
            copy.next = NULL; /* on n'affiche que ce noeud */
            list_print(&copy);
        }
        else
        {
            puts("Processus introuvable.");
        }
    }
    else
    {
        char pattern[NAME_LEN];
        if (read_line("Nom (ou partie du nom) : ", pattern, sizeof pattern) != 0)
            return;
        if (list_search_name(list, pattern) == 0)
            puts("Aucun resultat.");
    }
}

static void action_sort(Process **list, int *modified)
{
    int key;
    puts("Trier par : 1. Identifiant  2. Arrivee  3. Duree  4. Priorite");
    if (read_int("Choix : ", 1, 4, &key) != 0)
        return;

    SortKey keys[] = {SORT_ID, SORT_ARRIVAL, SORT_BURST, SORT_PRIORITY};
    list_sort(list, keys[key - 1]);
    *modified = 1;
    list_print(*list);
}

/* ---------- Simulation ---------- */

static void action_simulate(const Process *list)
{
    if (!list)
    {
        puts("Ajoutez d'abord des processus.");
        return;
    }
    int choice, quantum = 1;
    puts("1. FCFS");
    puts("2. SJF (non preemptif)");
    puts("3. Priorite (non preemptif)");
    puts("4. Round Robin");
    if (read_int("Algorithme : ", 1, 4, &choice) != 0)
        return;

    Algo algos[] = {ALGO_FCFS, ALGO_SJF, ALGO_PRIORITY, ALGO_RR};
    if (algos[choice - 1] == ALGO_RR &&
        read_int("Quantum (>= 1) : ", 1, MAX_TIME, &quantum) != 0)
        return;

    SimResult r = sim_run(list, algos[choice - 1], quantum);
    sim_print(stdout, &r);

    if (r.ok)
    {
        int save;
        if (read_int("\nSauvegarder le rapport dans un fichier ? (1 = oui, 0 = non) : ", 0, 1, &save) == 0 && save)
        {
            char fname[128];
            if (read_line("Nom du fichier (ex. rapport.txt) : ", fname, sizeof fname) == 0 && fname[0])
            {
                if (save_report(fname, &r) == 0)
                    printf("Rapport ecrit dans '%s'.\n", fname);
                else
                    puts("Erreur : impossible d'ecrire le fichier.");
            }
        }
    }
    sim_free(&r);
}

static void action_compare(const Process *list)
{
    if (!list)
    {
        puts("Ajoutez d'abord des processus.");
        return;
    }
    int quantum;
    if (read_int("Quantum pour Round Robin (>= 1) : ", 1, MAX_TIME, &quantum) != 0)
        return;
    sim_compare(list, quantum);
}

/* ---------- Menu memoire ---------- */

static void report_alloc(int pid, int rc)
{
    switch (rc)
    {
    case 0:
        printf("P%d alloue.\n", pid);
        break;
    case -1:
        printf("P%d : pas de bloc libre assez grand.\n", pid);
        break;
    case -2:
        printf("P%d a deja de la memoire allouee.\n", pid);
        break;
    default:
        printf("P%d : erreur d'allocation.\n", pid);
        break;
    }
}

static void memory_menu(Process *list, MemoryPool *pool)
{
    int choice;
    do
    {
        puts("\n--- Gestion memoire ---");
        puts("1. (Re)initialiser la memoire");
        puts("2. Allouer la memoire d'un processus");
        puts("3. Allouer tous les processus");
        puts("4. Liberer un processus");
        puts("5. Afficher la memoire");
        puts("0. Retour");
        if (read_int("Choix : ", 0, 5, &choice) != 0)
            return;

        if (choice == 1)
        {
            int total;
            if (read_int("Taille totale de la memoire : ", 1, MAX_MEM_TOTAL, &total) != 0)
                return;
            MemoryPool fresh;
            if (mem_init(&fresh, total) != 0)
            {
                puts("Erreur d'initialisation.");
                continue;
            }
            mem_destroy(pool);
            *pool = fresh;
            puts("Memoire reinitialisee.");
        }
        else if (choice == 2 || choice == 3)
        {
            int strat;
            puts("Strategie : 1. First-fit  2. Best-fit");
            if (read_int("Choix : ", 1, 2, &strat) != 0)
                return;
            FitStrategy fit = (strat == 1) ? FIT_FIRST : FIT_BEST;

            if (choice == 2)
            {
                int id;
                if (read_int("Identifiant du processus : ", 1, MAX_TIME, &id) != 0)
                    return;
                Process *p = list_find(list, id);
                if (!p)
                    puts("Processus introuvable.");
                else
                    report_alloc(id, mem_alloc(pool, id, p->memory, fit));
            }
            else
            {
                for (Process *p = list; p; p = p->next)
                    report_alloc(p->id, mem_alloc(pool, p->id, p->memory, fit));
            }
        }
        else if (choice == 4)
        {
            int id;
            if (read_int("Identifiant du processus : ", 1, MAX_TIME, &id) != 0)
                return;
            puts(mem_free(pool, id) == 0 ? "Memoire liberee."
                                         : "Ce processus n'a pas de memoire allouee.");
        }
        else if (choice == 5)
        {
            mem_display(pool);
        }
    } while (choice != 0);
}

/* ---------- Donnees d'exemple ---------- */

static void load_demo(Process **list, int *modified)
{
    static const struct
    {
        int id;
        const char *name;
        int a, b, p, m;
    } demo[] = {
        {1, "Navigateur", 0, 8, 3, 300},
        {2, "Compilateur", 1, 4, 1, 200},
        {3, "Sauvegarde", 2, 9, 4, 150},
        {4, "Editeur", 3, 5, 2, 120},
        {5, "Antivirus", 4, 2, 1, 80},
    };
    for (size_t i = 0; i < sizeof demo / sizeof demo[0]; i++)
    {
        Process *p = process_new(demo[i].id, demo[i].name, demo[i].a,
                                 demo[i].b, demo[i].p, demo[i].m);
        if (p && list_add(list, p) != 0) /* id deja present : on ignore */
            free(p);
    }
    *modified = 1;
    puts("Exemple charge (les ids deja presents ont ete conserves).");
}

/* ---------- Sauvegarde / chargement ---------- */

static void action_save(const Process *list, int *modified)
{
    int n = save_processes(DATA_FILE, list);
    if (n < 0)
    {
        printf("Erreur : impossible d'ecrire '%s'.\n", DATA_FILE);
    }
    else
    {
        printf("%d processus sauvegarde(s) dans '%s'.\n", n, DATA_FILE);
        *modified = 0;
    }
}

static void action_load(Process **list, MemoryPool *pool, int *modified)
{
    if (*list)
    {
        int ok;
        if (read_int("Cela remplace la liste actuelle. Continuer ? (1 = oui, 0 = non) : ", 0, 1, &ok) != 0 || !ok)
            return;
    }
    Process *loaded = NULL;
    int n = load_processes(DATA_FILE, &loaded);
    if (n < 0)
    {
        printf("Erreur : impossible d'ouvrir '%s'.\n", DATA_FILE);
        return;
    }
    list_free(list);
    *list = loaded;

    /* la memoire allouee ne correspond plus aux processus : on repart de zero */
    int total = pool->total > 0 ? pool->total : DEFAULT_MEMORY;
    MemoryPool fresh;
    if (mem_init(&fresh, total) == 0)
    {
        mem_destroy(pool);
        *pool = fresh;
    }
    *modified = 0;
    printf("%d processus charge(s). La memoire a ete reinitialisee.\n", n);
}

/* ---------- Programme principal ---------- */

static void print_menu(void)
{
    puts("\n========= ORDONNANCEUR DE PROCESSUS =========");
    puts(" 1. Ajouter un processus");
    puts(" 2. Supprimer un processus");
    puts(" 3. Modifier un processus");
    puts(" 4. Rechercher un processus");
    puts(" 5. Afficher les processus");
    puts(" 6. Trier les processus");
    puts(" 7. Simuler un ordonnancement");
    puts(" 8. Comparer les algorithmes");
    puts(" 9. Gestion memoire");
    puts("10. Sauvegarder dans un fichier");
    puts("11. Charger depuis un fichier");
    puts("12. Charger un jeu d'exemple");
    puts(" 0. Quitter");
}

int main(void)
{
    Process *list = NULL;
    MemoryPool pool;
    int modified = 0, choice;

    if (mem_init(&pool, DEFAULT_MEMORY) != 0)
    {
        fputs("Erreur fatale : memoire insuffisante.\n", stderr);
        return EXIT_FAILURE;
    }

    do
    {
        print_menu();
        if (read_int("Votre choix : ", 0, 12, &choice) != 0)
            choice = 0; /* fin de flux : on quitte proprement */

        switch (choice)
        {
        case 1:
            action_add(&list, &modified);
            break;
        case 2:
            action_remove(&list, &pool, &modified);
            break;
        case 3:
            action_modify(list, &modified);
            break;
        case 4:
            action_search(list);
            break;
        case 5:
            list_print(list);
            break;
        case 6:
            action_sort(&list, &modified);
            break;
        case 7:
            action_simulate(list);
            break;
        case 8:
            action_compare(list);
            break;
        case 9:
            memory_menu(list, &pool);
            break;
        case 10:
            action_save(list, &modified);
            break;
        case 11:
            action_load(&list, &pool, &modified);
            break;
        case 12:
            load_demo(&list, &modified);
            break;
        case 0:
            if (modified)
            {
                int save;
                if (read_int("Modifications non sauvegardees. Sauvegarder ? (1 = oui, 0 = non) : ", 0, 1, &save) == 0 && save)
                    action_save(list, &modified);
            }
            break;
        }
    } while (choice != 0);

    list_free(&list);
    mem_destroy(&pool);
    puts("Au revoir.");
    return EXIT_SUCCESS;
}
