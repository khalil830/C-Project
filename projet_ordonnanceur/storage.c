#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"

int save_processes(const char *filename, const Process *head)
{
    FILE *f = fopen(filename, "w");
    if (!f)
        return -1;

    int n = 0;
    for (; head; head = head->next, n++)
        fprintf(f, "%d;%s;%d;%d;%d;%d\n",
                head->id, head->name, head->arrival, head->burst,
                head->priority, head->memory);

    if (fclose(f) != 0)
        return -1;
    return n;
}

int load_processes(const char *filename, Process **head)
{
    FILE *f = fopen(filename, "r");
    if (!f)
        return -1;

    char line[256];
    int lineno = 0, loaded = 0;

    while (fgets(line, sizeof line, f)) {
        lineno++;
        if (line[0] == '\n' || line[0] == '\0')
            continue;

        int id, arrival, burst, priority, memory;
        char name[NAME_LEN];

        if (sscanf(line, "%d;%31[^;];%d;%d;%d;%d",
                   &id, name, &arrival, &burst, &priority, &memory) != 6 ||
            !process_is_valid(id, arrival, burst, priority, memory)) {
            printf("  Ligne %d ignoree (format ou valeurs invalides).\n", lineno);
            continue;
        }

        Process *p = process_new(id, name, arrival, burst, priority, memory);
        if (!p) {
            puts("  Erreur d'allocation memoire pendant le chargement.");
            break;
        }
        if (list_add(head, p) != 0) {
            printf("  Ligne %d ignoree (id %d deja present).\n", lineno, id);
            free(p);
            continue;
        }
        loaded++;
    }
    fclose(f);
    return loaded;
}

int save_report(const char *filename, const SimResult *r)
{
    FILE *f = fopen(filename, "w");
    if (!f)
        return -1;
    sim_print(f, r);
    return fclose(f) == 0 ? 0 : -1;
}
