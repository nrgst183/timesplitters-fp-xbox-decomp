#ifndef POOL_H
#define POOL_H

/* fixed-size free list, functions in e/pool.c (0x156DB0 - 0x156E30) */
typedef struct Pool {
    void *base;                 /* 0x00 */
    struct PoolNode *free;      /* 0x04 */
    int   numFree;              /* 0x08 */
    int   count;                /* 0x0C */
} Pool;

void poolInit(Pool *pool, int size, void *base, unsigned int count);
void *poolReset(Pool *pool);
void *poolAlloc(Pool *pool);
void poolFree(Pool *pool, void *block);

void *sub_156E50(Pool *pool);                               /* the first block */
int poolNumFree(Pool *pool);
int poolNumUsed(Pool *pool);
int poolCapacity(Pool *pool);
#endif
