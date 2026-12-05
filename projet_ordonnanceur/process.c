#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "process.h"

Process *process_new(int id, const char *name, int arrival, int burst,
                     int priority, int memory)
{
    Process *p = malloc(sizeof *p);
    if (!p)
        return NULL;

    p->id = id;
    strncpy(p->name, name, NAME_LEN - 1);
    p->name[NAME_LEN - 1] = '\0';
    p->arrival  = arrival;
    p->burst    = burst;
    p->priority = priority;
    p->memory   = memory;
    p->next     = NULL;
    return p;
}

int process_is_valid(int id, int arrival, int burst, int priority, int memory)
{
    return id >= 1 &&
           arrival >= 0 && arrival <= MAX_TIME &&
           burst >= 1 && burst <= MAX_TIME &&
           priority >= 0 && priority <= MAX_PRIORITY &&
           memory >= 1 && memory <= MAX_MEMORY;
}

Process *list_find(Process *head, int id)
{
    for (; head; head = head->next)
        if (head->id == id)
            return head;
    return NULL;
}

int list_add(Process **head, Process *p)
{
    if (!p)
        return -2;
    if (list_find(*head, p->id))
        return -1;

    Process **pp = head;
    while (*pp)
        pp = &(*pp)->next;
    *pp = p;
    p->next = NULL;
    return 0;
}

int list_remove(Process **head, int id)
{
    for (Process **pp = head; *pp; pp = &(*pp)->next) {
        if ((*pp)->id == id) {
            Process *victim = *pp;
            *pp = victim->next;
            free(victim);
            return 0;
        }
    }
    return -1;
}

int list_count(const Process *head)
{
    int n = 0;
    for (; head; head = head->next)
        n++;
    return n;
}

void list_free(Process **head)
{
    Process *cur = *head;
    while (cur) {
        Process *next = cur->next;
        free(cur);
        cur = next;
    }
    *head = NULL;
}

static int compare(const Process *a, const Process *b, SortKey key)
{
    switch (key) {
    case SORT_ARRIVAL:  return a->arrival  - b->arrival;
    case SORT_BURST:    return a->burst    - b->burst;
    case SORT_PRIORITY: return a->priority - b->priority;
    case SORT_ID:
    default:            return a->id       - b->id;
    }
}

void list_sort(Process **head, SortKey key)
{
    Process *sorted = NULL;
    Process *cur = *head;

    while (cur) {
        Process *next = cur->next;
        Process **pp = &sorted;
        /* <= 0 : on avance sur les egaux, donc le tri est stable */
        while (*pp && compare(*pp, cur, key) <= 0)
            pp = &(*pp)->next;
        cur->next = *pp;
        *pp = cur;
        cur = next;
    }
    *head = sorted;
}

static void print_header(void)
{
    printf("%-5s %-20s %8s %7s %5s %8s\n",
           "ID", "Nom", "Arrivee", "Duree", "Prio", "Memoire");
    printf("--------------------------------------------------------------\n");
}

static void print_row(const Process *p)
{
    printf("%-5d %-20s %8d %7d %5d %8d\n",
           p->id, p->name, p->arrival, p->burst, p->priority, p->memory);
}

void list_print(const Process *head)
{
    if (!head) {
        puts("Aucun processus.");
        return;
    }
    print_header();
    for (; head; head = head->next)
        print_row(head);
}

static int contains_nocase(const char *text, const char *pattern)
{
    size_t tl = strlen(text), pl = strlen(pattern);
    if (pl == 0)
        return 1;
    for (size_t i = 0; i + pl <= tl; i++) {
        size_t j = 0;
        while (j < pl &&
               tolower((unsigned char)text[i + j]) == tolower((unsigned char)pattern[j]))
            j++;
        if (j == pl)
            return 1;
    }
    return 0;
}

int list_search_name(const Process *head, const char *pattern)
{
    int found = 0;
    for (; head; head = head->next) {
        if (contains_nocase(head->name, pattern)) {
            if (found == 0)
                print_header();
            print_row(head);
            found++;
        }
    }
    return found;
}
