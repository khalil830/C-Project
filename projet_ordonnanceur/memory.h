#ifndef MEMORY_H
#define MEMORY_H

/* Bloc de memoire contigu. pid == 0 : bloc libre. */
typedef struct {
    int start;
    int size;
    int pid;
} MemBlock;

/* Pool de memoire : tableau dynamique de blocs, toujours trie par adresse
   et recouvrant exactement [0, total). */
typedef struct {
    MemBlock *blocks;
    int count, cap;
    int total;
} MemoryPool;

typedef enum { FIT_FIRST, FIT_BEST } FitStrategy;

/* Retourne 0 si OK, -1 si erreur (taille invalide ou malloc). */
int  mem_init(MemoryPool *pool, int total);
void mem_destroy(MemoryPool *pool);

/* Alloue 'size' unites pour 'pid'.
   0 = OK, -1 = pas de bloc assez grand, -2 = pid deja alloue, -3 = erreur memoire/argument. */
int  mem_alloc(MemoryPool *pool, int pid, int size, FitStrategy strategy);

/* Libere le bloc de 'pid' et fusionne les blocs libres voisins. 0 = OK, -1 = introuvable. */
int  mem_free(MemoryPool *pool, int pid);

void mem_display(const MemoryPool *pool);

#endif
