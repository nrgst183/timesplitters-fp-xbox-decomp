/* 0x061680-0x061FC0: archives of cut-scenes that are loaded while a level is played; at most two lists of them */
#include <string.h>
#include "types.h"
#include "actors.h"
#include "game.h"
#include "system.h"
#include "loadList.h"
#include "level.h"
#include "pak.h"
#include "blocks.h"
#include "loading.h"
#include "gamecalls.h"

typedef struct CsStream {
    int   state;                /* 0x00 1 nothing, 2 wanted, 4 and 8 loading, 16 ready, 32 load at once */
    CsPak *list[2];             /* 0x04 */
    int   count[2];             /* 0x0C */
    int   data;                 /* 0x14 */
    int   dst;                  /* 0x18 */
    int   file;                 /* 0x1C */
    int   pak[2];               /* 0x20 */
    int   current[2];           /* 0x28 index into the list */
} CsStream;
ASSERT_SIZE(CsStream, 48);

extern CsStream dword_6D7840;
extern int dword_6D7874, dword_6D7878;
static int dword_6D7870;

int   fileGetSize(char *name);
int   sub_3EE30(void);
void sub_25EA50(void);
void  sub_66580(int);
void  sub_237770(void);

void sub_61680(void)
{
    int i;
    memset(&dword_6D7840, 0, sizeof(dword_6D7840));
    dword_6D7840.file = -1;
    for (i = 0; i < 2; i++) {
        dword_6D7840.current[i] = -1;
        dword_6D7840.pak[i] = -1;
    }
    dword_6D7840.state = 1;
    dword_6D7870 = 0;
    dword_6D7874 = 0;
}

void sub_616D0(int which, CsPak *list, int count)
{
    int i;
    for (i = 0; i < count; i++)
        if (list[i].id != 'EMPY')
            list[i].size = fileGetSize(list[i].name);
    dword_6D7840.list[which] = list;
    dword_6D7840.count[which] = count;
}

/* memory for the largest pair of archives */
void sub_61720(CsPak *a, CsPak *b)
{
    int i, j, max = -1;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < dword_6D7840.count[i]; j++) {
            int size = (a ? a[j].size : 0) + (b ? b[j].size : 0);
            if ((a && a[j].name && strstr(a[j].name, "igcs_")) || (b && b[j].name && strstr(b[j].name, "igcs_")))
                size += 0x7D000;
            if (max < size)
                max = size;
        }
    }
    if (max != -1)
        blockInitSingle((max + 2047) & ~2047);
    else
        sub_3EE30();
}

int sub_61830(void *mem, int b, int c, int stop)
{
    int i;
    if (stop) {
        if (dword_6D7840.file != -1)
            streamClose(dword_6D7840.file);
        for (i = 0; i < 2; i++) {
            if (dword_6D7840.pak[i] != -1)
                pakClose(dword_6D7840.pak[i]);
            dword_6D7840.pak[i] = -1;
            dword_6D7840.current[i] = -1;
        }
        dword_6D7840.file = -1;
        dword_6D7840.state = 1;
    }
    return stop;
}

/* one step of the loading */
void sub_61910(void)
{
    CsPak *pak;
    int mem, result;
    char path[256];
    int i;

    switch (dword_6D7840.state) {
    case 2:
        result = blockAlloc((void **)&mem, sub_61830, 0);
        dword_6D7840.state = 4;
        if (result >= 0) {
            dword_6D7840.data = mem;
            dword_6D7840.dst = mem;
        } else {
            dword_6D7840.dst = dword_6D7840.data;
        }
        dword_6D7870 = 0;
        break;
    case 4:
        if (!dword_6D7840.list[dword_6D7870]) {
            dword_6D7870++;
        } else {
            pak = &dword_6D7840.list[dword_6D7870][dword_6D7840.current[dword_6D7870]];
            dword_6D7840.file = streamOpenName(pak->name, 0);
            if (dword_6D7840.file != -1) {
                sub_29850(dword_6D7840.file, (void *)dword_6D7840.dst, 0, (pak->size + 31) & ~31);
                dword_6D7840.state = 8;
            }
        }
        break;
    case 8:
        if (streamIsDone(dword_6D7840.file)) {
            pak = &dword_6D7840.list[dword_6D7870][dword_6D7840.current[dword_6D7870]];
            dword_6D7878 = dword_6D7840.pak[dword_6D7870] = pakOpenMemory((char *)dword_6D7840.dst, pak->size, 6);
            streamClose(dword_6D7840.file);
            if (pak->loaded)
                pak->loaded();
            dword_6D7840.file = -1;
            do {
                if (++dword_6D7870 >= 2) {
                    dword_6D7840.state = 16;
                    sub_237770();
                    return;
                }
            } while (dword_6D7840.current[dword_6D7870] == -1 || dword_6D7840.list[dword_6D7870][dword_6D7840.current[dword_6D7870]].id == 'EMPY');
            dword_6D7840.dst += (pak->size + 127) & ~127;
            dword_6D7840.state = 4;
        }
        break;
    case 32:
        mem = -1;
        if (blockAlloc((void **)&mem, sub_61830, 0) >= 0) {
            dword_6D7840.data = mem;
            dword_6D7840.dst = mem;
            dword_6D7870 = 0;
            for (i = 0; i < 2; i++) {
                int dst = mem;
                if (dword_6D7840.current[i] != -1) {
                    pak = &dword_6D7840.list[i][dword_6D7840.current[i]];
                    if (pak->id != 'EMPY') {
                        memcpy(path, pak->name, sizeof(path));
                        dword_6D7840.dst = dst;
                        fileLoadInto(path, (void *)dst, pak->size);
                        dword_6D7878 = dword_6D7840.pak[i] = pakOpenMemory((char *)dword_6D7840.dst, pak->size, 6);
                        if (pak->loaded)
                            pak->loaded();
                        mem = dst + ((pak->size + 127) & ~127);
                    }
                }
            }
            dword_6D7840.file = -1;
            dword_6D7840.state = 16;
            sub_237770();
        }
        break;
    }
}

int sub_618A0(void) { return dword_6D7840.list[1][dword_6D7840.current[1]].triggers; }
int sub_61CA0(void) { return dword_6D7840.state & 16; }

/* the cut-scene that is started at a place */
static int sub_618C0(int trigger)
{
    int i, j;
    for (i = 0; i < 2; i++) {
        CsPak *list = dword_6D7840.list[i];
        for (j = 0; j < dword_6D7840.count[i]; j++)
            if (list[j].triggers & (1 << trigger))
                return list[j].id;
    }
    return -1;
}

static __inline int findPak(int which, int id)
{
    int i, found = -1;
    for (i = 0; i < dword_6D7840.count[which]; i++) {
        if (id == dword_6D7840.list[which][i].id) {
            found = i;
            break;
        }
    }
    return found;
}

int sub_61C10(int id, int now)
{
    int i, result = -4;
    if (dword_6D7840.state == 1) {
        sub_6D0B0();
        result = -1;
        for (i = 0; i < 2; i++) {
            int n = findPak(i, id);
            if (n != -1) {
                dword_6D7840.current[i] = n;
                result = 0;
            }
        }
        if (now) {
            if (result == 0) {
                dword_6D7840.state = 32;
                sub_61910();
            }
        } else {
            dword_6D7840.state = 2;
        }
    }
    return result;
}

/* 0 ready, -3 still loading, -1 not wanted */
int sub_61CB0(int id)
{
    int i, result = -1;
    if (dword_6D7840.state & 0x1E) {
        for (i = 0; i < 2; i++) {
            if (findPak(i, id) == dword_6D7840.current[i]) {
                if (dword_6D7840.state == 16)
                    return 0;
                result = -3;
            }
        }
    }
    return result;
}

int sub_61D20(int id)
{
    int result = -1;
    if (dword_6D7840.state & 0x1E) {
        if (findPak(1, id) == dword_6D7840.current[1])
            result = dword_6D7840.state == 16 ? 0 : -3;
    }
    return result;
}

int sub_61D80(int id)
{
    int i, result = -1;
    if (dword_6D7840.state & 0x1E) {
        for (i = 0; i < 2; i++) {
            if (findPak(i, id) == dword_6D7840.current[i]) {
                if (dword_6D7840.state == 16) {
                    result = 0;
                    if (dword_6D7840.data)
                        blockFree((void *)dword_6D7840.data);
                    if (dword_6D7840.file != -1)
                        streamClose(dword_6D7840.file);
                    if (dword_6D7840.pak[i] != -1)
                        pakClose(dword_6D7840.pak[i]);
                    dword_6D7840.pak[i] = -1;
                    dword_6D7840.file = -1;
                    dword_6D7840.current[i] = -1;
                    dword_6D7840.data = 0;
                    dword_6D7840.dst = 0;
                } else if (dword_6D7840.current[i] != -1) {
                    return -5;
                }
            }
        }
        dword_6D7840.state = 1;
    }
    return result;
}

void sub_61E60(void)
{
    int i;
    for (i = 0; i < 2; i++)
        if (dword_6D7840.current[i] != -1)
            sub_61D80(dword_6D7840.list[i][dword_6D7840.current[i]].id);
}

int sub_61E90(int id, int now)
{
    int old = sub_66560();
    if (old == id)
        return 0;
    if (g_gameFlags & 0x200)
        return 0;
    if (old != -1) {
        if (sub_61D80(old) == -5)
            return 0;
    }
    sub_5C2F0();
    sub_61C10(id, now);
    sub_66580(id);
    return 1;
}

/* cut-scene for the place where a player stands */
int sub_61EE0(int player)
{
    int id;
    if (!(g_gameFlags & 0x20000200) && g_chrs[player].node != -1) {
        id = sub_618C0(g_players[player].unk1568);
        if (id != -1)
            return id;
    }
    return -1;
}

void sub_61F30(void)
{
    int id = sub_61EE0(0);
    if (id != -1 && sub_61E90(id, 0) == 1) {
        if (byte_7DE455 != 10 || g_numPlayers <= 1)
            return;
        sub_25EA50();
    }
    if (byte_7DE455 == 10 && g_numPlayers > 1) {
        id = sub_61EE0(1);
        if (id != -1 && sub_61E90(id, 0) == 1)
            sub_25EA50();
    }
}
