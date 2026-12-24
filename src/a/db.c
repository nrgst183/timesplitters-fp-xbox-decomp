#include <stdio.h>
#include "actors.h"
#include "draw.h"
#include "system.h"
#include "text.h"
#include "game.h"

#define ALIGN16(x)   (((x) + 15) & ~15)

extern int g_dbSize, g_dbNext, g_dbCur, g_dbOther, g_dbStart, g_dbPeak, g_dbTotal;

void  debugNull();
void  memFreeStack(void);

/* double buffered scratch memory ("DB"), swapped each frame */
void dbInit(int mode)
{
    switch (mode) {
    case 3:
        g_dbSize = byte_7DE455 == 10 ? 0x4B000 : 0x96000;
        if (dword_79094C == 100) {
            if (byte_7DE455 == 10) {
                g_dbSize = 0xBB800;
            } else {
                sub_1CDAE0();
                g_dbSize = 0xBB800;
            }
        }
        break;
    case 2:
        g_dbSize = 0x4B000;
        break;
    case 1:
        g_dbSize = 0x100000;
        break;
    case 0:
        g_dbSize = 0x4000;
        break;
    default:
        debugNull(0);
        break;
    }
    memFreeStack();
    g_dbStart = (int)memAlloc(g_dbSize * 2, 0);
    g_dbCur = g_dbStart;
    g_dbOther = g_dbStart + g_dbSize;
    g_dbNext = g_dbStart;
    g_dbPeak = 0;
    debugNull();
}

void sub_3E820(int mode) { dbInit(mode); }

void dbDrawStats(void)
{
    char text[256];
    int y;
    int a = sub_19D70(1);
    int b = sub_19650(0);
    int c = sub_3FA70(1);
    int d = textSetFont(2);

    y = flt_7E7264 * 4.0f + 20.0f;
    sprintf(text, "DB       %5dk  %5dk  %5dk  %5dk\n", g_dbSize / 1024, g_dbSize / 1024 - (g_dbNext - g_dbCur) / 1024,
            (g_dbNext - g_dbCur) / 1024, g_dbPeak / 1024);
    sub_41DC0(20.0f, y, text, 0x7F7F7F7F);
    sub_19D70(a);
    sub_19650(b);
    sub_3FA70(c);
    textSetFont(d);
}

void dbSwap(void)
{
    int t;
    if (g_dbNext - g_dbCur > g_dbPeak)
        g_dbPeak = g_dbNext - g_dbCur;
    t = g_dbOther;
    g_dbOther = g_dbCur;
    g_dbCur = t;
    g_dbNext = t;
}

void *dbAlloc(int size)
{
    int result = g_dbNext;
    size = ALIGN16(size);
    g_dbNext += size;
    g_dbTotal += size;
    return (void *)result;
}
