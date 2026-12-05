#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "memory.h"

int mem_init(MemoryPool *pool, int total)
{
    if (total < 1)
        return -1;

    pool->blocks = malloc(8 * sizeof *pool->blocks);
    if (!pool->blocks) {
        pool->count = pool->cap = pool->total = 0;
        return -1;
    }
    pool->cap = 8;
    pool->count = 1;
    pool->total = total;
    pool->blocks[0].start = 0;
    pool->blocks[0].size = total;
    pool->blocks[0].pid = 0;
    return 0;
}

void mem_destroy(MemoryPool *pool)
{
    free(pool->blocks);
    pool->blocks = NULL;
    pool->count = pool->cap = pool->total = 0;
}

static int find_pid(const MemoryPool *pool, int pid)
{
    for (int i = 0; i < pool->count; i++)
        if (pool->blocks[i].pid == pid)
            return i;
    return -1;
}

static int find_free_block(const MemoryPool *pool, int size, FitStrategy strategy)
{
    int best = -1;
    for (int i = 0; i < pool->count; i++) {
        const MemBlock *b = &pool->blocks[i];
        if (b->pid != 0 || b->size < size)
            continue;
        if (strategy == FIT_FIRST)
            return i;
        if (best < 0 || b->size < pool->blocks[best].size)   /* best-fit : le plus petit qui convient */
            best = i;
    }
    return best;
}

int mem_alloc(MemoryPool *pool, int pid, int size, FitStrategy strategy)
{
    if (!pool->blocks || pid < 1 || size < 1)
        return -3;
    if (find_pid(pool, pid) >= 0)
        return -2;

    int idx = find_free_block(pool, size, strategy);
    if (idx < 0)
        return -1;

    MemBlock *b = &pool->blocks[idx];
    if (b->size > size) {                      /* on decoupe : il reste un bloc libre */
        if (pool->count == pool->cap) {
            MemBlock *tmp = realloc(pool->blocks, (size_t)pool->cap * 2 * sizeof *tmp);
            if (!tmp)
                return -3;
            pool->blocks = tmp;
            pool->cap *= 2;
            b = &pool->blocks[idx];
        }
        memmove(&pool->blocks[idx + 2], &pool->blocks[idx + 1],
                (size_t)(pool->count - idx - 1) * sizeof *pool->blocks);
        pool->blocks[idx + 1].start = b->start + size;
        pool->blocks[idx + 1].size  = b->size - size;
        pool->blocks[idx + 1].pid   = 0;
        pool->count++;
        b->size = size;
    }
    b->pid = pid;
    return 0;
}

int mem_free(MemoryPool *pool, int pid)
{
    int idx = (pid >= 1) ? find_pid(pool, pid) : -1;
    if (idx < 0)
        return -1;
    pool->blocks[idx].pid = 0;

    /* fusion (coalescing) des blocs libres adjacents */
    for (int i = 0; i + 1 < pool->count; ) {
        if (pool->blocks[i].pid == 0 && pool->blocks[i + 1].pid == 0) {
            pool->blocks[i].size += pool->blocks[i + 1].size;
            memmove(&pool->blocks[i + 1], &pool->blocks[i + 2],
                    (size_t)(pool->count - i - 2) * sizeof *pool->blocks);
            pool->count--;
        } else {
            i++;
        }
    }
    return 0;
}

void mem_display(const MemoryPool *pool)
{
    if (!pool->blocks) {
        puts("Memoire non initialisee.");
        return;
    }
    int free_total = 0, largest = 0;

    printf("\nMemoire totale : %d unites\n", pool->total);
    printf("%-8s %-8s %-8s %s\n", "Debut", "Taille", "Fin", "Etat");
    printf("-------------------------------------\n");
    for (int i = 0; i < pool->count; i++) {
        const MemBlock *b = &pool->blocks[i];
        if (b->pid == 0) {
            printf("%-8d %-8d %-8d LIBRE\n", b->start, b->size, b->start + b->size - 1);
            free_total += b->size;
            if (b->size > largest)
                largest = b->size;
        } else {
            printf("%-8d %-8d %-8d P%d\n", b->start, b->size, b->start + b->size - 1, b->pid);
        }
    }
    printf("Libre : %d  |  Plus grand bloc libre : %d", free_total, largest);
    if (free_total > largest)
        printf("  (fragmentation externe)");
    printf("\n");
}
