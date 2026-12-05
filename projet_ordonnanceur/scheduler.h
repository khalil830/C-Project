#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdio.h>
#include "process.h"

typedef enum { ALGO_FCFS, ALGO_SJF, ALGO_PRIORITY, ALGO_RR } Algo;

/* Resultat de simulation pour un processus. */
typedef struct {
    int  pid;
    char name[NAME_LEN];
    int  arrival, burst, priority;
    int  start;        /* premiere mise en execution */
    int  finish;
    int  waiting;      /* finish - arrival - burst */
    int  turnaround;   /* finish - arrival */
} SimEntry;

/* Une tranche du diagramme de Gantt (pid = -1 : processeur inactif). */
typedef struct {
    int pid;
    int start, end;
} GanttSlice;

typedef struct {
    int         ok;                 /* 0 si la simulation n'a pas pu etre faite */
    char        algo[48];
    SimEntry   *entries;            /* tableau dynamique, n elements */
    int         n;
    GanttSlice *gantt;              /* tableau dynamique */
    int         gcount, gcap;
    double      avg_wait, avg_turnaround;
} SimResult;

const char *algo_name(Algo a);

/* Simule l'algorithme sur une COPIE des donnees : la liste d'origine n'est pas modifiee.
   'quantum' n'est utilise que pour ALGO_RR (>= 1). */
SimResult sim_run(const Process *list, Algo algo, int quantum);
void      sim_free(SimResult *r);

/* Affichage (stdout ou fichier) : tableau, Gantt, moyennes, moyenne par priorite. */
void sim_print(FILE *out, const SimResult *r);
void sim_print_by_priority(FILE *out, const SimResult *r);

/* Execute les 4 algorithmes et compare les temps moyens. */
void sim_compare(const Process *list, int quantum);

#endif
