/* flags: /GS */
/* where the library gets its memory from (the original's name of the file is not known) */
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include "fesl/base.h"
#include "fesl/platform.h"

FeslAllocator *gAllocator;                                          /* 0x771C60, hubsingle.cpp looks at it too */

void FeslAllocator::setRelease(void (*release)(void *, int))
{
    releaseCall = release;
}

void *FeslAllocator::alloc(unsigned int size, int kind)
{
    if (!allocCall)
        return 0;
    return allocCall(size, kind);
}

void FeslAllocator::release(void *memory, int kind)
{
    if (releaseCall && memory)
        releaseCall(memory, kind);
}

extern "C" {

FeslAllocator *sub_3ABBE0(void)
{
    if (!gAllocator)
        printf("no FESL allocator defined\n");
    return gAllocator;
}

static void *sub_3ABC00(unsigned int size, int kind)
{
    return malloc(size);
}

static void sub_3ABC10(void *memory, int kind)
{
    free(memory);
}

/* the same for the C files */
void *sub_3ABC20(int size)
{
    return sub_3ABBE0()->alloc(size, 0);
}

void sub_3ABC50(void *memory)
{
    sub_3ABBE0()->release(memory, 0);
}

void sub_3ABC80(void)
{
    if (gAllocator) {
        gAllocator->releaseCall(gAllocator, 0);
        gAllocator = 0;
    }
}

}

inline FeslAllocator::FeslAllocator(void *(*alloc)(unsigned int, int), void (*release)(void *, int))
{
    allocCall = alloc ? alloc : sub_3ABC00;
    releaseCall = release ? release : sub_3ABC10;
}

/* makes it, in memory of its own kind; without functions those of C are taken */
void sub_3ABCA0(void *(*alloc)(unsigned int, int), void (*release)(void *, int))
{
    if (!gAllocator) {
        if (alloc)
            gAllocator = new (alloc(sizeof(FeslAllocator), 0)) FeslAllocator(alloc, release);
        else
            gAllocator = new FeslAllocator(alloc, release);
    }
}

extern "C" void sub_3ABD10(void *(*alloc)(unsigned int, int), void (*release)(void *, int))
{
    sub_3ABCA0(alloc, release);
}
