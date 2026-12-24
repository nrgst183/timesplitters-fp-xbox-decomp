#include <string.h>
#include "system.h"
#include "game.h"

/* cache heap: blocks are thrown out in ring order when room is needed, and their owner is told */

typedef struct HeapBlock {
    int    state;       /* 0 free, 1 can be thrown out, 2 permanent */
    int    size;        /* including this 32 byte header */
    int    prevSize;
    int   *owner;       /* cleared when the block goes, unless there is a callback */
    void (*callback)();     /* gets owner */
    int    pad[3];
} HeapBlock;

extern int        g_heapSize;
static int        g_heapUsed;
extern int        g_heapFree, g_heapCapacity;
extern char      *g_heapMem;
extern HeapBlock *g_heapCur;
extern char      *g_heapFirst;
extern char      *g_heapEnd;


void heapReset(void)
{
    HeapBlock *b;
    int size = g_heapSize;
    memset(g_heapMem, 0, size);
    b = (HeapBlock *)g_heapMem;
    g_heapCur = b;
    g_heapFirst = (char *)b;
    g_heapFree = size;
    g_heapCapacity = size;
    g_heapUsed = 0;
    g_heapEnd = (char *)b + size;
    b->state = 0;
    b->size = size;
    b->prevSize = 0;
    b->owner = 0;
    b->callback = 0;
}

void heapInit(void)
{
    g_heapMem = memAllocAligned(64, g_heapSize, 1);
    heapReset();
}

void heapShutdown(void)
{
    if (!dword_6B7AA8) {
        g_heapMem = 0;
        g_heapCur = 0;
    }
}

void heapFreeBlock(char *p)
{
    char *q = p - 32;
    HeapBlock *b = (HeapBlock *)q;
    HeapBlock *n;

    if (b->state == 1) {
        b->state = 0;
        g_heapFree += b->size;
        n = (HeapBlock *)((char *)b + b->size);
        if ((char *)n < g_heapEnd && n->state == 0) {
            b->size += n->size;
            if (g_heapCur == n)
                g_heapCur = b;
        }
        n = (HeapBlock *)((char *)b - b->prevSize);
        if (n->state == 0 && n != b) {
            n->size += b->size;
            if (g_heapCur == b)
                g_heapCur = n;
            q = (char *)n;
            b = n;
        }
        n = (HeapBlock *)(q + b->size);
        if ((char *)n < g_heapEnd)
            n->prevSize = b->size;
    }
}

void heapFree(void *p)
{
    if (p)
        heapFreeBlock(p);
}

void *heapAllocPermanent(int size)
{
    HeapBlock *b = g_heapCur, *block;
    int old = b->size;

    size = (size + 95) & ~63;
    if (size + sizeof(HeapBlock) > (unsigned int)old)
        return 0;
    b->size = size;
    b->state = 2;
    b->owner = 0;
    b->callback = 0;
    b->prevSize = 0;
    block = b;
    b = (HeapBlock *)((char *)g_heapCur + size);         /* from here on: what is left behind the block */
    g_heapCur = b;
    g_heapFirst += size;
    g_heapFree -= size;
    g_heapCapacity -= size;
    b->state = 0;
    b->prevSize = 0;
    b->owner = 0;
    b->callback = 0;
    b->size = old - size;
    return block + 1;
}

/* moves on to a free block of the size; when there is none, throws blocks out until there is */
void sub_3EAF0(int size)
{
    HeapBlock *start, *b;
    int n;
    char *p;

    n = 0;
    start = g_heapCur;
    for (;;) {
        for (;;) {
            g_heapCur = (HeapBlock *)((char *)g_heapCur + g_heapCur->size);
            if ((char *)g_heapCur >= g_heapEnd)
                g_heapCur = (HeapBlock *)g_heapFirst;
            if (g_heapCur->state == 0 && g_heapCur != start) {
                if (size <= g_heapCur->size)
                    return;
                n++;
            } else {
                n++;
                if (n >= 20 || g_heapFree < size || g_heapCur == start)
                    break;
            }
        }
        g_heapCur = start;
        for (b = start; b->state == 0; b = g_heapCur) {
            g_heapCur = (HeapBlock *)((char *)g_heapCur + b->size);
            if ((char *)g_heapCur >= g_heapEnd)
                g_heapCur = (HeapBlock *)g_heapFirst;
        }
        p = (char *)(g_heapCur + 1);
        if (p && ((HeapBlock *)(p - 32))->state) {
            HeapBlock *b = (HeapBlock *)(p - 32);
            if (b->callback)
                b->callback(b->owner);
            else if (b->owner)
                *b->owner = 0;
            heapFreeBlock(p);
        }
        if (size <= g_heapCur->size)
            return;
    }
}

void *sub_3EBD0(int size, void *owner, void (*callback)())
{
    HeapBlock *b = g_heapCur, *block = 0;
    int old;

    size = (size + 95) & ~63;
    if (size > b->size) {
        if (size > g_heapCapacity)
            return block;
        sub_3EAF0(size);
        b = g_heapCur;
    }
    old = b->size;
    b->state = 1;
    if ((unsigned int)(old - size) < sizeof(HeapBlock))
        size = old;
    b->owner = owner;
    b->callback = callback;
    b->size = size;
    block = b;
    g_heapFree -= size;
    b = (HeapBlock *)((char *)g_heapCur + size);
    g_heapCur = b;
    if ((char *)b >= g_heapEnd) {
        g_heapCur = (HeapBlock *)g_heapFirst;
        if (g_heapCur->state != 0)
            sub_3EAF0(0);
    } else if (size == old) {
        sub_3EAF0(0);
    } else {
        b->state = 0;
        b->size = old - size;
        b->prevSize = size;
        b->owner = 0;
        b = (HeapBlock *)((char *)block + old);
        if ((char *)b < g_heapEnd)
            b->prevSize = old - size;
    }
    return block + 1;
}

void *heapAlloc(int size, int type, void *owner, void (*callback)())
{
    void *result = 0;
    switch (type) {
    case 1:
        result = sub_3EBD0(size, owner, callback);
        g_heapUsed = 1;
        break;
    case 2:
        result = heapAllocPermanent(size);
        break;
    }
    return result;
}
