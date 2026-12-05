#ifndef STORAGE_H
#define STORAGE_H

#include "process.h"
#include "scheduler.h"

/* Format : une ligne par processus -> id;nom;arrivee;duree;priorite;memoire */

/* Retourne le nombre de processus ecrits, ou -1 si le fichier ne peut pas etre ouvert. */
int save_processes(const char *filename, const Process *head);

/* Charge le fichier dans *head (qui doit etre vide). Les lignes invalides ou en double
   sont ignorees avec un avertissement. Retourne le nombre charge, ou -1 si fopen echoue. */
int load_processes(const char *filename, Process **head);

/* Ecrit le rapport d'une simulation dans un fichier texte. 0 = OK, -1 = erreur. */
int save_report(const char *filename, const SimResult *r);

#endif
