#ifndef PROCESS_H
#define PROCESS_H

#include <stdio.h>

#define NAME_LEN      32
#define MAX_PRIORITY   9   /* 0 = priorite la plus forte, 9 = la plus faible */
#define MAX_TIME   100000
#define MAX_MEMORY 100000

/* Un processus = un noeud de la liste chainee (file des processus). */
typedef struct Process {
    int  id;                 /* identifiant unique, >= 1 */
    char name[NAME_LEN];
    int  arrival;            /* date d'arrivee */
    int  burst;              /* duree d'execution (>= 1) */
    int  priority;           /* 0..MAX_PRIORITY */
    int  memory;             /* memoire demandee (>= 1) */
    struct Process *next;
} Process;

typedef enum { SORT_ID, SORT_ARRIVAL, SORT_BURST, SORT_PRIORITY } SortKey;

/* Cree un processus (malloc). Retourne NULL si l'allocation echoue. */
Process *process_new(int id, const char *name, int arrival, int burst,
                     int priority, int memory);

/* Retourne 1 si les champs respectent les contraintes, 0 sinon. */
int process_is_valid(int id, int arrival, int burst, int priority, int memory);

/* Ajoute en fin de liste. 0 = OK, -1 = id deja utilise, -2 = pointeur NULL. */
int list_add(Process **head, Process *p);

/* Supprime le processus d'id donne. 0 = OK, -1 = introuvable. */
int list_remove(Process **head, int id);

Process *list_find(Process *head, int id);
int      list_count(const Process *head);
void     list_free(Process **head);

/* Tri stable de la liste (insertion, en religeant les noeuds). */
void list_sort(Process **head, SortKey key);

void list_print(const Process *head);

/* Affiche les processus dont le nom contient 'pattern' (insensible a la casse).
   Retourne le nombre de resultats. */
int  list_search_name(const Process *head, const char *pattern);

#endif
