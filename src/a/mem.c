#include <string.h>
#include <stdio.h>
#include "draw.h"
#include "system.h"
#include "text.h"
#include "game.h"

/* memory pools. One region is split into a fixed part for data that is never freed ("Eternal")
   and a per level part, which is used from both ends: type 1 grows up, type 0 is a stack from the top. */

#define ETERNAL_SIZE 0x9DC00                /* 631 KB */
#define DEBUG_SIZE   0x266000
#define ALIGN16(x)   (((x) + 15) & ~15)

typedef struct { int addr, size; } MemBlock;

extern int g_memBase, g_memSize;
extern int g_memEternal, g_memEternalEnd, g_memEternalFree;
extern int g_memLevel, g_memLevelEnd, g_memLevelFree, g_memLevelTop;
extern int g_memAux;
static int g_memDebugOn = 1;
extern int g_memDebugBase, g_memDebugUsed, g_memNumDebug;
extern MemBlock g_memDebug[256];
extern int g_memExtraUsed, g_memNumExtra;
extern MemBlock g_memExtra[10];

void debugNull(int);
void sub_3526E0(void);

void memInit(int base, int size)
{
    g_memBase = base;
    g_memSize = size;
    g_memEternal = base;
    g_memEternalEnd = base + ETERNAL_SIZE;
    g_memEternalFree = g_memEternalEnd - base;
    g_memLevel = base + ETERNAL_SIZE;
    g_memLevelEnd = base + size;
    if (g_memDebugOn)
        g_memDebugBase = g_memLevelEnd - DEBUG_SIZE;
    g_memLevelFree = g_memLevelEnd - g_memLevel;
    g_memLevelTop = g_memLevelEnd;
}

void *memAlloc(int size, int memType)
{
    int result;

    size = ALIGN16(size);
    switch (memType) {
    case 0:
        if (size + 16 > g_memLevelFree) {
            debugNull(-1);
            debugNull(1);
        }
        g_memLevelTop -= size + 16;
        ((int *)g_memLevelTop)[0] = 'ACOL';
        ((int *)g_memLevelTop)[1] = 'MEML';
        ((int *)g_memLevelTop)[2] = size;
        ((int *)g_memLevelTop)[3] = g_memLevelTop;
        result = g_memLevelTop + 16;
        g_memLevelFree -= size + 16;
        break;
    case 1:
        if (size > g_memLevelFree) {
            debugNull(-1);
            debugNull(1);
        }
        result = g_memLevel;
        g_memLevel += size;
        g_memLevelFree -= size;
        break;
    case 2:
        result = g_memEternal;
        g_memEternal += size;
        g_memEternalFree -= size;
        break;
    case 4:
        result = g_memAux;
        g_memAux += size;
        break;
    default:
        result = 0;
        break;
    }
    return (void *)result;
}

void *memAllocAligned(int align, int size, int memType)
{
    int pad;
    void *result;

    switch (memType) {
    case 1:
        pad = ((g_memLevel + align - 1) & ~(align - 1)) - g_memLevel;
        g_memLevel += pad;
        g_memLevelFree -= pad;
        break;
    case 2:
        pad = ((g_memEternal + align - 1) & ~(align - 1)) - g_memEternal;
        g_memEternal += pad;
        g_memEternalFree -= pad;
        break;
    case 0:
        pad = ((g_memLevelTop + align - 1) & ~(align - 1)) - g_memLevelTop;
        g_memLevelTop += pad - align;
        g_memLevelFree += pad - align;
        result = memAlloc((size + align - 1) & ~(align - 1), 0);
        ((int *)g_memLevelTop)[2] += align - pad;
        return result;
    case 4:
        g_memAux = (g_memAux + align - 1) & ~(align - 1);
        break;
    }
    return memAlloc(size, memType);
}

void memFree(void *block)
{
    int *p = block;
    if (p[-4] != 'ACOL' || p[-3] != 'MEML')
        debugNull(1);
    if (p[-1] != g_memLevelTop)
        debugNull(1);
    g_memLevelTop += p[-2] + 16;
    g_memLevelFree += p[-2] + 16;
}

void memFreeStack(void)
{
    g_memLevelFree += g_memLevelEnd - g_memLevelTop;
    g_memLevelTop = g_memLevelEnd;
}

void memDrawStats(void)
{
    char text[256];
    int y;
    int a = sub_19D70(1);
    int b = sub_19650(0);
    int c = sub_3FA70(1);
    int d = textSetFont(2);

    sprintf(text, "Period    Alloc    Free    Used     Max\n");
    sub_41DC0(20.0f, 20.0f, text, 0x7F7F7F7F);
    y = 20.0f + flt_7E7264;
    sprintf(text, "---------------------------------------\n");
    sub_41DC0(20.0f, y, text, 0x7F7F7F7F);
    y = y + flt_7E7264;
    sprintf(text, "Level    %5dk  %5dk  %5dk\n", (g_memSize - ETERNAL_SIZE) / 1024, g_memLevelFree / 1024,
            (g_memSize - ETERNAL_SIZE) / 1024 - g_memLevelFree / 1024);
    sub_41DC0(20.0f, y, text, 0x7F7F7F7F);
    y = y + flt_7E7264;
    sprintf(text, "Eternal  %5dk  %5dk  %5dk\n", ETERNAL_SIZE / 1024, (g_memEternalEnd - g_memEternal) / 1024,
            ETERNAL_SIZE / 1024 - (g_memEternalEnd - g_memEternal) / 1024);
    sub_41DC0(20.0f, y, text, 0x7F7F7F7F);
    sub_19D70(a);
    sub_19650(b);
    sub_3FA70(c);
    textSetFont(d);
}

void memSetDebug(int on) { g_memDebugOn = on; }
int memGetDebug(void) { return g_memDebugOn; }
void sub_3E640(void) { memDrawStats(); }

void *memDebugAlloc(int size)
{
    int i, used;
    int addr = g_memDebugBase + g_memDebugUsed;

    size = ALIGN16(size);
    if (!g_memDebugOn)
        return 0;
    used = 0;
    for (i = 0; i < g_memNumDebug - 1; i++) {
        if (g_memDebug[i].addr == 0 && size == g_memDebug[i].size) {
            addr = used + g_memDebugBase;
            g_memDebug[i].size = size;
            g_memDebug[i].addr = addr;
            return (void *)addr;
        }
        used += g_memDebug[i].size;
    }
    g_memDebugUsed += size;
    g_memDebug[g_memNumDebug].size = size;
    g_memDebug[g_memNumDebug].addr = addr;
    g_memNumDebug++;
    return (void *)addr;
}

/* the entry exists, is free and has a size */
static __inline int memIsFree(int n)
{
    return n >= 0 && g_memDebug[n].addr == 0 && g_memDebug[n].size > 0;
}

void memDebugFree(int addr)
{
    int i;
    int n = g_memNumDebug - 1;
    if (addr == g_memDebug[n].addr) {
        g_memDebugUsed -= g_memDebug[n].size;
        g_memDebug[n].size = -1;
        while (memIsFree(--n)) {
            g_memDebugUsed -= g_memDebug[n].size;
            g_memDebug[n].size = -1;
        }
        g_memNumDebug = n + 1;
    } else {
        for (i = 0; i < n; i++)
            if (g_memDebug[i].addr == addr) {
                g_memDebug[i].addr = 0;
                return;
            }
    }
}

void *memExtraAlloc(int size)
{
    int addr = g_memLevelEnd + g_memExtraUsed;
    g_memExtraUsed += size;
    g_memExtra[g_memNumExtra].addr = addr;
    g_memExtra[g_memNumExtra].size = size;
    g_memNumExtra++;
    return (void *)addr;
}

static __inline int memExtraIsFree(int n)
{
    return n >= 0 && g_memExtra[n].addr == 0 && g_memExtra[n].size > 0;
}

int memExtraFree(void *block)
{
    int i;
    int n = g_memNumExtra - 1;
    if ((int)block == g_memExtra[n].addr) {
        g_memExtraUsed -= g_memExtra[n].size;
        g_memExtra[n].size = -1;
        while (memExtraIsFree(--n)) {
            g_memExtraUsed -= g_memExtra[n].size;
            g_memExtra[n].size = -1;
        }
        g_memNumExtra = n + 1;
        return 1;
    } else {
        for (i = 0; i < n; i++)
            if (g_memExtra[i].addr == (int)block) {
                g_memExtra[i].addr = 0;
                return 1;
            }
    }
    return 0;
}

/* room behind the level that stays free with bit 0x40 of the start flags (what uses it is not known) */
static __inline int reservedSize(int on)
{
    if (on)
        return 0x131800;
    return 0;
}

void memResetLevel(void)
{
    int old = g_memDebugOn;

    if (dword_7DE340.stage == 101)
        g_memDebugOn = 1;
    g_memLevel = g_memBase + ETERNAL_SIZE;
    g_memLevelEnd = g_memBase + g_memSize - (g_memDebugOn ? DEBUG_SIZE : 0) - reservedSize(dword_7DE340.flags & 0x40);
    if (dword_7DE340.flags & 0x40) {
        memset(g_memExtra, 0, sizeof(g_memExtra));
        g_memNumExtra = 0;
        g_memExtraUsed = 0;
    }
    g_memLevelFree = g_memLevelEnd - g_memLevel;
    memset((void *)g_memLevel, 0, g_memLevelEnd - g_memLevel);
    g_memLevelTop = g_memLevelEnd;
    if (!old && g_memDebugOn) {
        memset(g_memDebug, 0, sizeof(g_memDebug));
        g_memNumDebug = 0;
        g_memDebugUsed = 0;
        sub_3526E0();
    }
    g_memAux = 0;
}


void sub_3DF70(void)
{
    if (!dword_6B7AA8) {
        g_memLevel = 0;
        g_memLevelEnd = 0;
        g_memLevelFree = 0;
        g_memLevelTop = 0;
    }
}
