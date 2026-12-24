/* fixed-size block allocator over a caller-supplied buffer */
#include "pool.h"
typedef struct PoolNode {
    struct PoolNode *next;
} PoolNode;


void poolInit(Pool *pool, int size, void *base, unsigned int count)
{
    unsigned int i;
    PoolNode *prev = 0;
    char *p = base;
    pool->base = base;
    pool->numFree = count;
    pool->count = count;
    for (i = 0; i < count; i++) {
        PoolNode *node = (PoolNode *)p;
        p += size;
        node->next = prev;
        prev = node;
    }
    pool->free = prev;
}

void *poolReset(Pool *pool)
{
    void *base = pool->base;
    pool->base = 0;
    pool->free = 0;
    pool->numFree = 0;
    pool->count = 0;
    return base;
}

void *poolAlloc(Pool *pool)
{
    PoolNode *node = pool->free;
    if (node) {
        pool->free = node->next;
        pool->numFree--;
    }
    return node;
}

void poolFree(Pool *pool, void *block)
{
    ((PoolNode *)block)->next = pool->free;
    pool->free = block;
    pool->numFree++;
}

void *sub_156E50(Pool *pool) { return pool->base; }

int poolNumFree(Pool *pool)
{
    return pool->numFree;
}

int poolNumUsed(Pool *pool)
{
    return pool->count - pool->numFree;
}

int poolCapacity(Pool *pool)
{
    return pool->count;
}
