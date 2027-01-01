/* 0x82F20 - 0x8BDD0: the rooms of a level: the memory they are read into, which room is where, the portals between them */
#include "rooms.h"
#include "actors.h"
#include "texture.h"
#include "maths.h"
#include "draw.h"
#include "game.h"
#include "system.h"
#include "sound.h"
#include "pak.h"
#include "loading.h"
#include "modellight.h"
#include "roominfo.h"
#include "nearby.h"
#include "net.h"
#include "scenes.h"
#include "contact.h"
#include "drawstate.h"
#include "loadList.h"
#include "cpu.h"
#include "maptiles.h"
#include "../m/mapFile.h"
#include "placedtile.h"
#include "tileNodes.h"
#include "gamecalls.h"
#include "mapcalls.h"
#include "effects.h"
#include "worldcalls.h"
#include "boxTree.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static int g_bgBlocks;                                      /* 0x7087C8 */

typedef struct RoomLink {       /* 40 bytes, g_links */
    short x0, y0, x1, y1;       /* 0x00 on the screen */
    Vec3  least, most;          /* 0x08 */
    unsigned short changedMask; /* 0x20 one bit per view */
    unsigned short onMask;      /* 0x22 */
    int   unk24;
} RoomLink;

static Portal **dword_70878C;
static RoomLink *dword_708778;
static int dword_708458[200];                           /* rooms that a box touches */
static int *dword_70383C;                               /* by room */
extern int dword_7B9754;                                /* number of portals */
extern float       dword_7B9760[3], dword_7B976C[3];    /* level bounds */

int   sub_87310(void *pos, int *rooms, int max);
int   sub_8C620(Portal *portal, int, int);
void  sub_9E630(int model, void *a);
void  sub_8E920(ObjModel *m, ObjPartTex *partTex, int textures, Material *materials, int firstMaterial);
void  sub_1CF6B0(void), sub_85CC0(int), sub_389B0(void), sub_8C690(void);
extern int dword_703460[], dword_703140[], dword_708138[], dword_7B9780, dword_70AAE4;
extern Vec3 dword_7038F8[];              /* place of each room from a tile */
extern float dword_702E20[];            /* and degrees */
void  sub_83980(void);

static StreamEntry *g_streamEntries;                         /* 0x7087A4 */
static int dword_7087B0;
static Block *g_blocks;                 /* 7087BC */

void  debugNull();

static TexRef *dword_708780;
extern int **dword_70879C;      /* the rooms near each room, ends with 0 */
extern int dword_7087D0;
void  sub_8DF60(ObjModel *model, int *data);
void  sub_8E7D0(RoomModel *m, int *size, void *mem);

int bgStartRead(char *name, void *dst, int size)
{
    dword_4D96FC = pakGetSortKey(name, 0, "d:/build/game/bg/bg.c", 497);
    size = sub_29850(dword_4D96FC, dst, 0, (size + 2047) & ~2047);
    dword_7087A8 = 1;
    return size;
}

/* takes a piece from the heap for what is streamed in; 0 when nothing is free */
/* NONMATCHING: 41 of 73 instructions: registers; the original keeps the heap in ebp and loads the size of a piece by itself. Differential test: INCOMPLETE with seeds 1, 77 and 5303
   (instruction limit; 100% executed, 36 runs the same, none different) */
static void *streamHeapAlloc(unsigned int size)
{
    int again = 0, locked = 0;
    HeapNode *h = g_streamHeap, *rest, *after = 0;
    char *mem;

    for (;;) {
        if (h->locked)
            locked = 1;
        if (h->isFree && h->size >= ((size + 63) & ~63) + 256) {
            size = (size + 63) & ~63;
            rest = (HeapNode *)((char *)h + size + 128);
            if ((char *)h + h->size < (char *)g_streamHeap + STREAM_HEAP_SIZE)
                after = (HeapNode *)((char *)h + h->size);
            g_streamRover = h;
            rest->isFree = 1;
            rest->locked = 0;
            rest->unk08 = 0;
            rest->size = h->size - size - 128;
            rest->prevSize = size + 128;
            h->isFree = 0;
            mem = (char *)h + 128;
            h->size = size + 128;
            g_streamRover = rest;
            if (after)
                after->prevSize = rest->size;
            return mem;
        }
        h = (HeapNode *)((char *)h + h->size);
        if ((char *)h >= (char *)g_streamHeap + STREAM_HEAP_SIZE) {
            h = g_streamHeap;
            if (again && locked) {
                g_streamRover = h;
                return 0;
            }
            again = 1;
        }
    }
}

/* gives a piece back and joins it with its neighbours */
static void streamHeapFree(HeapNode *h)
{
    HeapNode *prev = 0, *next = 0, *after = 0;

    if (h->prevSize > 0)
        prev = (HeapNode *)((char *)h - h->prevSize);
    if ((char *)h + h->size < (char *)g_streamHeap + STREAM_HEAP_SIZE) {
        next = (HeapNode *)((char *)h + h->size);
        if ((char *)next + next->size < (char *)g_streamHeap + STREAM_HEAP_SIZE)
            after = (HeapNode *)((char *)next + next->size);
    }
    h->isFree = 1;
    h->locked = 0;
    h->unk08 = 0;
    if (prev && prev->isFree) {
        prev->size += h->size;
        h = prev;
        if (next)
            next->prevSize = h->size;
    }
    if (next && next->isFree) {
        h->size += next->size;
        if (after)
            after->prevSize = h->size;
    }
    if (next == g_streamRover)
        g_streamRover = h;
}

/* what a mesh has for one of its three groups of surfaces */
static __inline void meshCopyPart(RoomMesh *to, RoomMesh *from, int j)
{
    to->unk60[j] = from->unk60[j];
    to->unk00[j][0] = from->unk00[j][0];
    to->unk00[j][1] = from->unk00[j][1];
    to->unk00[j][2] = from->unk00[j][2];
    to->unk00[j][4] = from->unk00[j][4];
    to->unk00[j][3] = from->unk00[j][3];
    to->faces[j] = from->faces[j];
}

/* a room was read: its parts and textures go into the model */
void sub_830D0(RoomModel *m, StreamEntry *e)
{
    RoomModel *file = e->data->model ? (RoomModel *)((char *)e->data + e->data->model) : 0;
    RoomMesh *from, *to;
    int i, j;

    sub_8DF60(file, (int *)e->data);
    from = (RoomMesh *)file - file->numParts;
    to = (RoomMesh *)m - m->numParts;
    for (i = 0; i < file->numParts; i++) {
        for (j = 0; j < 3; j++)
            meshCopyPart(&to[i], &from[i], j);
    }
    if (!e->size)
        sub_8E7D0(m, &e->size, 0);
    e->buffer = streamHeapAlloc((e->size + 15) & ~15);
    sub_8E7D0(m, 0, e->buffer);
    m->streamed = e->data->textures ? (void *)((char *)e->data + e->data->textures) : 0;
    for (i = 0; m->streamed[i].index != -1; i++) {
        int *t = (int *)&m->streamed[i];
        ObjPartTex *ref = &m->partTex[t[0]];

        t[1] = t[1] ? (int)((char *)e->data + t[1]) : 0;
        if (ref->texture == 0x40000000)
            sub_18A30((void *)t[1], (TexRef *)ref, &ref->texture);
    }
    e->flags = e->flags & ~4 | 2;
}

/* a room goes: its memory, its parts, and the textures that no other room has. later: the memory is only marked, it goes two ticks later */
static void sub_832A0(StreamEntry *e, RoomModel *m, int later)
{
    RoomMesh *mesh = (RoomMesh *)m - m->numParts;
    HeapNode *h;
    int i, j, k;

    h = (HeapNode *)((char *)e->data - 128);
    if (later) {
        h->locked = 1;
        h->unk08 = 0;
    } else
        streamHeapFree(h);
    e->data = 0;
    h = (HeapNode *)(e->buffer - 128);
    if (later) {
        h->locked = 1;
        h->unk08 = 0;
    } else
        streamHeapFree(h);
    e->buffer = 0;
    e->flags &= ~2;
    for (i = 0; i < m->numParts; i++, mesh++) {
        mesh->faces = 0;
        for (j = 0; j < 3; j++) {
            mesh->unk60[j] = 0;
            mesh->unk00[j][0] = 0;
            mesh->unk00[j][1] = 0;
            mesh->unk00[j][2] = 0;
            mesh->unk00[j][4] = 0;
            mesh->unk00[j][3] = 0;
        }
    }
    for (i = 0; m->streamed[i].index != -1; i++) {
        int *t = (int *)&m->streamed[i];
        ObjPartTex *ref = &m->partTex[t[0]];
        int found = 0;

        for (j = 1; j <= g_numRooms && !found; j++) {
            RoomModel *other = g_rooms[j].model;

            if (other != m && other->streamed) {
                for (k = 0; other->streamed[k].index != -1; k++) {
                    if (other->streamed[k].index == t[0]) {
                        debugNull(ref->texture, other->streamed[k].data);
                        found = 1;
                        break;
                    }
                }
            }
        }
        if (!found) {
            texRelease(ref->texture);
            ref->texture = 0x40000000;
        }
    }
    m->streamed = 0;
}

int bgGetRoomBlock(int room)
{
    if (g_bgBlocks)
        return g_blockOfRoom[room];
    return 0;
}

int bgBlockLoaded(int block)
{
    if (g_bgBlocks)
        return g_blocks[block].data != 0;
    return 1;
}

unsigned int bgGetMaxBlockSize(void)
{
    char name[64];
    int level = dword_79094C;
    int i;
    unsigned int max = 0x96000;
    for (i = 0; i < g_numBlocks; i++) {
        unsigned int size;
        sprintf(name, "assets/ts/models/level%d/level%d/xbox/output/block%03d.xbr", level, level, i);
        size = pakFileSize(name);
        if (size > max)
            max = size;
    }
    return (max + 2047) & ~2047;
}

static void bgInvalidateRoom(int room)
{
    RoomModel *m = g_rooms[room].model;
    RoomMesh *mesh;
    int i, j;
    g_rooms[room].flags |= 0x40;
    mesh = (RoomMesh *)m - m->numParts;
    for (i = 0; i < m->numParts; i++, mesh++) {
        mesh->box = 0;
        for (j = 0; j < 3; j++) {
            mesh->unk60[j] = 0;
            mesh->unk00[j][0] = 0;
            mesh->unk00[j][1] = 0;
            mesh->unk00[j][2] = 0;
            mesh->unk00[j][4] = 0;
            mesh->unk00[j][3] = 0;
            mesh->unkBC[j] = 0;
        }
    }
}

void bgResetBlocks(void)
{
    int i;
    if (!g_bgBlocks)
        return;
    dword_7087CC = 0;
    i = 0;
    if (g_numBlocks > 0) {
        Block *b = g_blocks;
        do {
            b[i].expire = dword_7497B0 - 1;
            b[i].data = 0;
            i++;
        } while (i < g_numBlocks);
    }
    for (i = 1; i <= g_numRooms; i++)
        bgInvalidateRoom(i);
}


typedef struct BlockData {
    int texOffset;              /* 0x00 */
    int numRooms;               /* 0x04 */
    int unk08[4];
    struct { int room, unk04; } rooms[1];   /* 0x18 */
} BlockData;

void bgUnlinkBlock(BlockData *b)
{
    int n = b->numRooms;
    TexRef *t = b->texOffset ? (TexRef *)((char *)b + b->texOffset) : 0;
    int i;
    sub_192A0(b->unk08);
    if (t) {
        for (i = 0; t[i].tex != -1; i++)
            if (t[i].tex != 0x40000000 && dword_708780[i].tex == 0x40000000)
                texRelease(t[i].tex);
        debugNull();
    }
    for (i = 0; i < n; i++) {
        int room = b->rooms[i].room;
        bgInvalidateRoom(room);
        g_roomObjs[room]->flags &= ~1;
    }
}

int bgFreeBlock(int *data, int unused, int block, int force)
{
    if (g_blocks[block].expire >= dword_7497B0 && !force)
        return 0;
    bgUnlinkBlock((BlockData *)data);
    g_blocks[block].data = 0;
    return 1;
}

int bgStreamEntryLoaded(int i)
{
    if (g_bgStreaming && i >= 2312)
        return g_streamEntries[i].flags & 2;
    return 1;
}

void bgStreamReset(void)
{
    int i;
    HeapNode *h;
    if (!g_bgStreaming)
        return;
    streamClose(dword_4D96FC);
    dword_7087A8 = 0;
    for (i = 0; i < g_numRooms; i++) {
        StreamEntry *e = &g_streamEntries[2312 + i];
        if (e->flags & 2)
            sub_832A0(e, g_rooms[i + 1].model, 0);
        e->flags = 0;
    }
    h = g_streamHeap;
    h->isFree = 1;
    h->locked = 0;
    h->unk08 = 0;
    h->size = STREAM_HEAP_SIZE;
    g_streamRover = h;
    h->prevSize = 0;
}

void bgStreamInit(void)
{
    if (g_bgStreaming) {
        g_streamHeap = memAllocAligned(64, STREAM_HEAP_SIZE, 1);
        g_streamEntries = memAlloc(2512 * sizeof(StreamEntry), 1);
        memset(g_streamEntries, 0, 2512 * sizeof(StreamEntry));
        bgStreamReset();
    } else {
        g_streamHeap = 0;
        g_streamEntries = 0;
        dword_7087AC = 0;
    }
}

void  sub_89DE0(void *block, int size);
extern int (*g_blockNeighbours)[6];     /* blocks to keep loaded around each block */

__inline void *bgAllocBlock(int size, int block)
{
    void *dst;
    if (blockAlloc(&dst, bgFreeBlock, block) == -1)
        return 0;
    return dst;
}

static void bgLoadBlock(char *name, int block)
{
    int size = pakFileSize(name);
    void *p;
    if (size > 0 && size <= blockGetSize()) {
        p = dword_7087B4 = bgAllocBlock(size, block);
        if (p) {
            Block *b = g_blocks;
            b[block].data = p;
            dword_7087B0 = size;
            b[block].expire = dword_7497B0 + 2 * dword_4E7944;
            bgStartRead(name, p, size);
        }
    }
}

void *sub_86120(int size) { return memAlloc(size, 1); }

/* a room and those behind the portals that the box touches, each once */
void sub_86E10(int room, Vec3 *box, int *rooms, int *count, int max)
{
    int i, n, *numbers;
    Room *r;
    for (i = 0; i < *count; i++)
        if (rooms[i] == room)
            return;
    if (*count >= max)
        return;
    rooms[(*count)++] = room;
    r = &g_rooms[room];
    if (r->portals) {
        n = r->portals[0];
        numbers = r->portals + 1;
        for (i = 0; i < n; i++) {
            int portal = numbers[i];
            RoomLink *b = &dword_708778[portal];
            if (box[1].x >= b->least.x && b->most.x >= box[0].x && box[1].y >= b->least.y && b->most.y >= box[0].y
                && box[1].z >= b->least.z && b->most.z >= box[0].z) {
                Portal *p = dword_70878C[portal];
                int other = p->room;
                if (other == room)
                    other = p->unk04;
                sub_86E10(other, box, rooms, count, max);
            }
        }
    }
}

/* the rooms whose box holds the point */
int sub_86F20(Vec3 *pos, int *rooms, int max)
{
    int count = 0;
    int i;
    for (i = 1; i <= g_numRooms; i++) {
        if (pos->x >= g_rooms[i].unk70.x && pos->x <= g_rooms[i].unk7C.x && pos->y >= g_rooms[i].unk70.y && pos->y <= g_rooms[i].unk7C.y
            && pos->z >= g_rooms[i].unk70.z && pos->z <= g_rooms[i].unk7C.z) {
            rooms[count++] = i;
            if (count == max)
                return count;
        }
    }
    return count;
}

/* adds the rooms of a list that are not marked yet, each with a bit that says whether the box holds it (guess). out: how many, then the rooms */
int sub_87260(float *lo, float *hi, unsigned short *out, int n, unsigned short *rooms)
{
    int count = out[0];
    unsigned short *found = out + 1;
    int i;
    for (i = 0; i < n; i++) {
        int room = rooms[i];
        if (!(g_rooms[room].flags & 0x10)) {
            g_rooms[room].flags |= 0x10;
            found[count++] = sub_47560(lo, hi, &g_rooms[room].least.x, &g_rooms[room].most.x) | (room * 2);
        }
    }
    out[0] = count;
    return 0;
}

int boxInLevel(float *box) { return sub_47560(box, box + 3, dword_7B9760, dword_7B976C); }

extern int dword_702E00[];                              /* tree of the rooms */
int   sub_157440(void *tree, float *from, float *to, void *callback, int arg);

/* the rooms that a box touches: their numbers, at most max. Returns how many there are */
int sub_87310(void *pos, int *rooms, int max)
{
    unsigned short found[214];
    int i, count, n, on;
    found[0] = 0;
    sub_157440(dword_702E00, pos, (float *)pos + 3, sub_87260, (int)found);
    n = 0;
    count = found[0];
    on = 1;
    for (i = 0; i < count; i++) {
        int entry = found[i + 1];
        int room = entry >> 1;
        g_rooms[room].flags &= ~0x10;
        if (entry & on) {
            rooms[n++] = room;
            if (n == max)
                on = 0;
        }
    }
    return n;
}

int bgFindRooms(int unused, Vec3 *box, int *rooms, int max)
{
    if (!g_rooms)
        return 0;
    return sub_87310(box, rooms, max);
}

int bgCountRooms(int unused, void *box)
{
    int rooms[50];
    if (!g_rooms)
        return 0;
    return sub_87310(box, rooms, 50);
}

void sub_873F0(int room, Vec3 *least, Vec3 *most)
{
    least->x = g_rooms[room].least.x;
    least->y = g_rooms[room].least.y;
    least->z = g_rooms[room].least.z;
    most->x = g_rooms[room].most.x;
    most->y = g_rooms[room].most.y;
    most->z = g_rooms[room].most.z;
}

/* is a place in the box of a room */
int sub_87450(int room, float *pos)
{
    Room *r = &g_rooms[room];
    return pos[0] > r->least.x && pos[0] < r->most.x && pos[1] > r->least.y && pos[1] < r->most.y && pos[2] > r->least.z && pos[2] < r->most.z;
}

/* the rooms that a box touches; from: the room to start from, through the portals in the box, 0 = look at all */
int sub_874B0(int from, Vec3 *box, int *rooms, int max)
{
    int count = 0;
    int i, n;
    if (from > 0 && from <= 200) {
        sub_86E10(from, box, rooms, &count, max);
    } else {
        n = g_numRooms;
        for (i = 1; i <= n; i++) {
            if (g_rooms[i].unk34.x >= box[0].x && box[1].x >= g_rooms[i].unk28.x && g_rooms[i].unk34.y >= box[0].y && box[1].y >= g_rooms[i].unk28.y
                && g_rooms[i].unk34.z >= box[0].z && box[1].z >= g_rooms[i].unk28.z) {
                rooms[count++] = i;
                if (count == max)
                    return count;
            }
        }
    }
    return count;
}

/* the rooms under a box, as far down as they go */
int sub_87590(int room, float *box, int *rooms, int max)
{
    float deep[6];
    deep[0] = box[0];
    deep[1] = -3.4028235e38f;
    deep[2] = box[2];
    deep[3] = box[3];
    deep[4] = box[4];
    deep[5] = box[5];
    return sub_87310(deep, rooms, max);
}

/* the rooms that a box touches, by another of their boxes; from: the room to start from, through the portals in the box, 0 = look at all */
int sub_87630(int from, Vec3 *box, int *rooms, int max)
{
    int count = 0;
    int i;
    if (from > 0 && from <= 200) {
        sub_86E10(from, box, rooms, &count, max);
    } else {
        for (i = 1; i <= g_numRooms; i++) {
            if (g_rooms[i].unk4C.x >= box[0].x && box[1].x >= g_rooms[i].unk40.x && g_rooms[i].unk4C.y >= box[0].y && box[1].y >= g_rooms[i].unk40.y
                && g_rooms[i].unk4C.z >= box[0].z && box[1].z >= g_rooms[i].unk40.z) {
                rooms[count++] = i;
                if (count == max)
                    return count;
            }
        }
    }
    return count;
}

/* the rooms next to a room, each once; returns how many */
int sub_87720(int room, int *rooms, int max)
{
    int *list = g_rooms[room].portals;
    int n, i, k, count;
    if (!list)
        return 0;
    count = *list;
    count = count > max ? max : count;
    n = 0;
    for (i = 0; i < count; i++) {
        Portal *p = dword_70878C[list[i + 1]];
        int other = p->room;
        int known;
        if (other == room)
            other = p->unk04;
        known = 0;
        for (k = 0; k < n; k++)
            if (rooms[k] == other)
                known = 1;
        if (!known)
            rooms[n++] = other;
    }
    return n;
}

void bgSetRoomFlags(int room, unsigned short flags) { g_rooms[room].flags |= flags; }

Prop *bgGetRoomObj(int room) { return g_roomObjs[room]; }

/* an attachment point (part << 16 | point) of a room's own model */
Vec3 *sub_877C0(int room, int point)
{
    ObjModel *model = g_roomObjs[room]->obj->model;
    return &((RoomMesh *)model + ((point >> 16) - model->numParts))->points[point & 0xFFFF].pos;
}

int sub_87800(int room, int useObj)
{
    if (useObj)
        return g_roomObjs[room]->numUnk1F0;
    return ((RoomMesh *)g_rooms[room].model - g_rooms[room].model->numParts)->unk50;
}

int sub_87840(int room, int useObj)
{
    if (useObj)
        return (int)g_roomObjs[room]->unk1F0;
    return (int)((RoomMesh *)g_rooms[room].model - g_rooms[room].model->numParts)->unk7C;
}

Vec3 **sub_87880(int room) { return g_rooms[room].boxes; }

/* nothing is on the screen yet: empty rectangles for the portals and the rooms of this view */
void sub_878A0(void)
{
    int i;
    for (i = 1; i <= dword_7B9754; i++) {
        dword_708778[i].x0 = dword_4E8CF0;
        dword_708778[i].y0 = dword_4E8CF4;
        dword_708778[i].x1 = -1;
        dword_708778[i].y1 = -1;
        dword_708778[i].unk24 = 0;
    }
    for (i = 1; i <= g_numRooms; i++) {
        dword_7B0CC0->roomInfo[i].distance = -1;
        dword_7B0CC0->roomInfo[i].x0 = dword_4E8CF0;
        dword_7B0CC0->roomInfo[i].y0 = dword_4E8CF4;
        dword_7B0CC0->roomInfo[i].x1 = -1;
        dword_7B0CC0->roomInfo[i].y1 = -1;
        dword_70383C[i] = 0;
    }
    S32(dword_7B0CC0, 0xD28) = -1;
}

int  sub_879A0(int i) { return dword_70878C[i]->unk16 != 0xFFFF; }

void sub_879C0(int i)
{
    Portal *t = dword_70878C[i];
    if (t)
        t->unk16 = 0xFFFF;
}

void sub_879E0(int i)
{
    Portal *t = dword_70878C[i];
    if (t)
        t->unk16 = 0;
}

void sub_87A00(int i, int bit)
{
    RoomLink *l = &dword_708778[i];
    if (!(l->changedMask & (1 << bit))) {
        l->changedMask |= 1 << bit;
        l->onMask |= 1 << bit;
    }
}

void sub_87A40(int i, int bit)
{
    RoomLink *l = &dword_708778[i];
    l->changedMask |= 1 << bit;
    l->onMask &= ~(1 << bit);
}

/* a polygon on the way to the screen, 408 bytes; w as the depth */
typedef struct ScreenPoly {
    Vec4  v[20];                /* 0x000 */
    int   outside[20];          /* 0x140 by the side that is being cut */
    int   hidden;               /* 0x190 nothing is left of it */
    int   count;                /* 0x194 */
} ScreenPoly;

/* cuts off what lies outside of one side */
static void sub_87A70(ScreenPoly *out, ScreenPoly *in, float limit, int axis)
{
    int i, last;

    out->count = 0;
    last = in->count - 1;
    for (i = 0; i < in->count; i++) {
        if (in->outside[last] != in->outside[i]) {
            Vec4 *a = &in->v[last], *b = &in->v[i], *v = &out->v[out->count];
            float d = a->w * limit - (&a->x)[axis];
            float t = d / (d - (b->w * limit - (&b->x)[axis]));
            v->x = (b->x - a->x) * t + a->x;
            v->y = (b->y - a->y) * t + a->y;
            v->w = (b->w - a->w) * t + a->w;
            out->count++;
        }
        if (!in->outside[i]) {
            Vec4 *v = &out->v[out->count];
            v->x = in->v[i].x;
            v->y = in->v[i].y;
            v->w = in->v[i].w;
            out->count++;
        }
        last = i;
    }
}

/* Cuts a polygon to a part of the screen and works out where its corners are. The first cut reads the polygon itself, the others what the last one left */
static void sub_87BB0(ScreenPoly *poly, int x0, int x1, int y0, int y1)
{
    ScreenPoly other, *to = &other, *from = poly, *swap;
    int i, any, all;
    float limit;

    any = 0;
    all = 1;
    for (i = 0; i < poly->count; i++) {
        if (0.0f > poly->v[i].w) {
            poly->outside[i] = 1;
            any = 1;
        } else {
            poly->outside[i] = 0;
            all = 0;
        }
    }
    if (all) {
        poly->hidden = 1;
        return;
    }
    if (any) {
        sub_87A70(to, from, 0.0f, 3);
        swap = from;
        from = to;
        to = swap;
    }

    any = 0;
    all = 1;
    limit = ((float)x0 - (float)dword_7E71C8->cx) / (float)dword_7E71C8->halfWidth;
    for (i = 0; i < from->count; i++) {
        if (from->v[i].w * limit > from->v[i].x) {
            from->outside[i] = 1;
            any = 1;
        } else {
            from->outside[i] = 0;
            all = 0;
        }
    }
    if (all) {
        poly->hidden = 1;
        return;
    }
    if (any) {
        sub_87A70(to, from, limit, 0);
        swap = from;
        from = to;
        to = swap;
    }

    any = 0;
    all = 1;
    limit = ((float)x1 - (float)dword_7E71C8->cx) / (float)dword_7E71C8->halfWidth;
    for (i = 0; i < from->count; i++) {
        if (from->v[i].x > from->v[i].w * limit) {
            from->outside[i] = 1;
            any = 1;
        } else {
            from->outside[i] = 0;
            all = 0;
        }
    }
    if (all) {
        poly->hidden = 1;
        return;
    }
    if (any) {
        sub_87A70(to, from, limit, 0);
        swap = from;
        from = to;
        to = swap;
    }

    any = 0;
    all = 1;
    limit = -(((float)y0 - (float)dword_7E71C8->cy) / (float)dword_7E71C8->halfHeight);
    for (i = 0; i < from->count; i++) {
        if (from->v[i].y > from->v[i].w * limit) {
            from->outside[i] = 1;
            any = 1;
        } else {
            from->outside[i] = 0;
            all = 0;
        }
    }
    if (all) {
        poly->hidden = 1;
        return;
    }
    if (any) {
        sub_87A70(to, from, limit, 1);
        swap = from;
        from = to;
        to = swap;
    }

    any = 0;
    all = 1;
    limit = -(((float)y1 - (float)dword_7E71C8->cy) / (float)dword_7E71C8->halfHeight);
    for (i = 0; i < from->count; i++) {
        if (from->v[i].y < from->v[i].w * limit) {
            from->outside[i] = 1;
            any = 1;
        } else {
            from->outside[i] = 0;
            all = 0;
        }
    }
    if (all) {
        poly->hidden = 1;
        return;
    }
    if (any) {
        sub_87A70(to, from, limit, 1);
        from = to;
    }

    poly->count = from->count;
    for (i = 0; i < from->count; i++) {
        Vec4 *v = &poly->v[i];

        v->x = ((float)dword_7E71C8->halfWidth * from->v[i].x) / from->v[i].w + (float)dword_7E71C8->cx;
        v->y = (float)dword_7E71C8->cy - ((float)dword_7E71C8->halfHeight * from->v[i].y) / from->v[i].w;
    }
    poly->hidden = 0;
}

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}



/* a room is seen through a part of the screen: notes the part, and goes on through its portals */
void sub_87F80(int room, int distance, int x0, int x1, int y0, int y1)
{
    Room *r = &g_rooms[room];
    float *matrix = dword_7B0CC0->mtx20C;
    struct RoomSeen *info = &dword_7B0CC0->roomInfo[room];
    int i;

    dword_70383C[room] = 1;
    if (distance > info->distance) {
        info->distance = distance;
        if (distance > dword_7B0CC0->maxDistance)
            dword_7B0CC0->maxDistance = distance;
    }
    if (x0 < info->x0)
        info->x0 = x0;
    if (y0 < info->y0)
        info->y0 = y0;
    if (x1 > info->x1)
        info->x1 = x1;
    if (y1 > info->y1)
        info->y1 = y1;
    if (r->portals) {
        int n = r->portals[0];
        int *numbers = r->portals + 1;
        for (i = 0; i < n; i++) {
            int number = numbers[i];
            Portal *p = dword_70878C[number];
            RoomLink *link = &dword_708778[number];
            int other = p->room == room ? p->unk04 : p->room;
            float side;

            if (other < 0 || dword_70383C[other])
                continue;
            {
                Vec3 way;
                way.x = dword_7B0CC0->unk27C.x - p->corners[0].x;
                way.y = dword_7B0CC0->unk27C.y - p->corners[0].y;
                way.z = dword_7B0CC0->unk27C.z - p->corners[0].z;
                side = p->normal.z * way.z + p->normal.y * way.y + p->normal.x * way.x;
            }
            if (!distance && absFloat(side) < 0.001f) {
                link->x0 = x0;
                link->y0 = y0;
                link->x1 = x1;
                link->y1 = y1;
                sub_87F80(other, 1, x0, x1, y0, y1);
                continue;
            }
            if (p->room == room && side > 0.0f)
                continue;
            if (p->unk04 == room && side < 0.0f)
                continue;
            if (p->unk16 & (1 << dword_7B0CC0->num))
                continue;
            if ((g_rooms[p->room].flags & 0x40) || (g_rooms[p->unk04].flags & 0x40))
                continue;
            if (sub_8C620(p, 0, 0) < 0)
                continue;
            if (dword_79094C == 100) {
                link->unk24++;
                if (link->unk24 == 2) {
                    x0 = dword_7E71C8->x0;
                    x1 = dword_7E71C8->x1;
                    y1 = dword_7E71C8->y1;
                    y0 = dword_7E71C8->y0;
                } else if (link->unk24 == 3) {
                    continue;
                }
            }
            {
                ScreenPoly poly;
                int k, left, right, top, bottom, changed;

                poly.count = p->numCorners;
                for (k = 0; k < p->numCorners; k++) {
                    poly.v[k].x = p->corners[k].x;
                    poly.v[k].y = p->corners[k].y;
                    poly.v[k].z = p->corners[k].z;
                    matTransformPoint4(matrix, (Vec3 *)&poly.v[k], (Vec4 *)&poly.v[k]);
                }
                sub_87BB0(&poly, x0, x1, y0, y1);
                if (poly.hidden)
                    continue;
                changed = 0;
                left = right = (int)poly.v[0].x;
                top = bottom = (int)poly.v[0].y;
                for (k = 1; k < poly.count; k++) {
                    if (left > poly.v[k].x)
                        left = (int)poly.v[k].x;
                    if (right < poly.v[k].x)
                        right = (int)poly.v[k].x;
                    if (top > poly.v[k].y)
                        top = (int)poly.v[k].y;
                    if (bottom < poly.v[k].y)
                        bottom = (int)poly.v[k].y;
                }
                right++;
                bottom++;
                if (left < x0)
                    left = x0;
                if (top < y0)
                    top = y0;
                if (right > x1)
                    right = x1;
                if (bottom > y1)
                    bottom = y1;
                if (left < link->x0) {
                    link->x0 = left;
                    changed = 1;
                }
                if (top < link->y0) {
                    link->y0 = top;
                    changed = 1;
                }
                if (right > link->x1) {
                    link->x1 = right;
                    changed = 1;
                }
                if (bottom > link->y1) {
                    link->y1 = bottom;
                    changed = 1;
                }
                if (dword_79094C != 100)
                    changed = 1;
                if (left < right && top < bottom && changed)
                    sub_87F80(other, distance + 1, left, right, top, bottom);
            }
        }
    }
    dword_70383C[room] = 0;
}

/* does a point lie inside the corners, seen along the third axis? */
static __forceinline int inside(Portal *p, float *at, int a, int b)
{
    Vec3 *last = &p->corners[p->numCorners - 1];
    int k;
    for (k = 0; k < p->numCorners; k++) {
        Vec3 *cur = &p->corners[k];
        if (((((&last->x)[b] - (&cur->x)[b]) * (at[a] - (&last->x)[a])) + (((&cur->x)[a] - (&last->x)[a]) * (at[b] - (&last->x)[b])) > 0.0f))
            return 0;
        last = cur;
    }
    return 1;
}

/* NONMATCHING: 24 lines, 18 besides registers and stack words, all in side, toward, along and away (0x8851C to 0x885ED). Guesses: partX (the original makes the product of x once and adds it in both sums, y and z are
   multiplied again: 0x88562, 0x88580, 0x885B7), `still` (a kept answer), the way as a vector and the pairs in inside; without `still` three places turn, an unread value in its place does not do it.
   INCOMPLETE with seeds 1, 77 and 5303 (instruction limit; up to 78% of the code executed), no run differs; 200 made-up valid records the same, all of the code
   The room behind the nearest portal that a way goes through, or the same room. notThis: a room that does not count; endless: also portals
   beyond the end of the way; pos2, delta2: the place in the portal and the rest of the way */
int sub_88430(Vec3 *pos, Vec3 *delta, int room, int notThis, int endless, Vec3 *pos2, Vec3 *delta2)
{
    int found = room, still, i;
    float best = 3.4028235e38f;
    Vec3 hit;
    int *list;

    if (!room || room > 200)
        return room;
    list = g_rooms[room].portals;
    if (!list)
        return room;
    still = delta->x == 0.0f && delta->y == 0.0f && delta->z == 0.0f;
    if (still)
        return room;
    for (i = 0; i < list[0]; i++) {
        int number = list[i + 1];
        Portal *p;
        Vec3 way;
        float partX, side, toward, along, away, t, square;
        float step[3], at[3];
        int other, a, b;

        if (number < 0 || number > dword_7B9754)
            continue;
        p = dword_70878C[number];
        if (!p)
            continue;
        other = p->room == room ? p->unk04 : p->room;
        if (other == notThis)
            continue;
        way.x = pos->x - p->corners[0].x;
        way.y = pos->y - p->corners[0].y;
        way.z = pos->z - p->corners[0].z;
        side = (p->normal.y * way.y + p->normal.z * way.z) + p->normal.x * way.x;
        partX = p->normal.x * delta->x;
        toward = p->normal.z * delta->z + p->normal.y * delta->y + partX;
        if (side > 0.0f && toward > 0.0f)
            continue;
        if (side < 0.0f && toward < 0.0f)
            continue;
        along = p->normal.z * delta->z + p->normal.y * delta->y + partX;
        if (p->room == room && along <= 0.0f)
            continue;
        if (p->unk04 == room && along >= 0.0f)
            continue;
        away = p->normal.y * (p->corners[0].y - pos->y) + p->normal.z * (p->corners[0].z - pos->z) + p->normal.x * (p->corners[0].x - pos->x);
        if (away < 0.0f && along > 0.0f)
            continue;
        if (away > 0.0f && along < 0.0f)
            continue;
        if (!endless && absFloat(away) > absFloat(along))
            continue;
        t = away / along;
        step[0] = delta->x * t;
        step[1] = delta->y * t;
        step[2] = delta->z * t;
        square = step[2] * step[2] + step[1] * step[1] + step[0] * step[0];
        if (square > best)
            continue;
        at[0] = pos->x + step[0];
        at[1] = pos->y + step[1];
        at[2] = pos->z + step[2];
        if (p->normal.x < -0.57f) {
            b = 2;
            a = 1;
        } else if (p->normal.x > 0.57f) {
            b = 1;
            a = 2;
        } else if (p->normal.z < -0.57f) {
            b = 1;
            a = 0;
        } else if (p->normal.z > 0.57f) {
            b = 0;
            a = 1;
        } else if (p->normal.y < -0.57f) {
            b = 0;
            a = 2;
        } else {
            b = 2;
            a = 0;
        }
        if (!inside(p, at, a, b))
            continue;
        best = square;
        found = other;
        hit.x = at[0];
        hit.y = at[1];
        hit.z = at[2];
    }
    if (found != room) {
        if (delta2 && !endless) {
            delta2->x = pos->x + delta->x - hit.x;
            delta2->y = pos->y + delta->y - hit.y;
            delta2->z = pos->z + delta->z - hit.z;
        }
        if (pos2) {
            pos2->x = hit.x;
            pos2->y = hit.y;
            pos2->z = hit.z;
        }
    }
    return found;
}

/* the room at the end of a way that begins in a room */
int sub_888A0(Vec3 *pos, int room, Vec3 *delta, int endless)
{
    int last = 0, now = room, tries = 100, next;
    Vec3 from, way;

    if (dword_7B9754 > 0) {
        from.x = pos->x;
        from.y = pos->y;
        from.z = pos->z;
        way.x = delta->x;
        way.y = delta->y;
        way.z = delta->z;
        while (now != last && tries--) {
            next = sub_88430(&from, &way, now, last, endless, &from, &way);
            last = now;
            now = next;
        }
    }
    return now;
}

/* the nearest thing that a ray hits, room by room; endless: also beyond the end of the way */
static Prop *sub_88950(int room, Vec3 *from, Vec3 *way, int props, int endless, Vec3 *hitPos, Vec3 *hitNormal, int *hitRoom, Piece **hitPiece, int flags, int a, PropHits *hits)
{
    Vec3 pos = { 0.0f, 0.0f, 0.0f }, normal = { 0.0f, 1.0f, 0.0f };
    float limit = 3.4028235e38f, best, square;
    Vec3 at, p, n, rest;
    Prop *found = 0;
    Piece *foundPiece = 0;
    int last = 0, next;

    at.x = from->x;
    at.y = from->y;
    at.z = from->z;
    rest.x = way->x;
    rest.y = way->y;
    rest.z = way->z;
    square = way->z * way->z + way->y * way->y + way->x * way->x;
    if (!endless)
        limit = square;
    if (square < 0.0000001f)
        return 0;
    best = limit;
    if (room) do {
        Piece *hit = 0;
        Prop *prop;
        if (props)
            prop = sub_A7A00(room, from, way, endless, &p, &n, flags, a, hits);
        else
            prop = (Prop *)sub_A3500(room, from, way, endless, &p, &n, &hit, flags);
        if (prop) {
            Vec3 d;
            float dist;
            d.x = p.x - from->x;
            d.y = p.y - from->y;
            d.z = p.z - from->z;
            dist = d.z * d.z + d.y * d.y + d.x * d.x;
            if (best > dist && limit > dist) {
                found = prop;
                pos.x = p.x;
                pos.y = p.y;
                pos.z = p.z;
                normal.x = n.x;
                normal.y = n.y;
                normal.z = n.z;
                best = dist;
                foundPiece = hit;
            }
        }
        next = sub_88430(&at, &rest, room, last, endless, &at, &rest);
        {
            Vec3 d;
            d.x = at.x - from->x;
            d.y = at.y - from->y;
            d.z = at.z - from->z;
            if (d.z * d.z + d.y * d.y + d.x * d.x > best)
                break;
        }
        last = room;
        room = next;
    } while (room != last);
    if (hitRoom)
        *hitRoom = room;
    if (limit > best) {
        if (hitPiece)
            *hitPiece = foundPiece;
        if (hitPos) {
            hitPos->x = pos.x;
            hitPos->y = pos.y;
            hitPos->z = pos.z;
        }
        if (hitNormal) {
            float inv = 1.0f / (float)sqrt(normal.z * normal.z + normal.y * normal.y + normal.x * normal.x);
            hitNormal->x = normal.x * inv;
            hitNormal->y = normal.y * inv;
            hitNormal->z = normal.z * inv;
        }
        return found;
    }
    return 0;
}

Prop *sub_88C60(int room, Vec3 *from, Vec3 *dir, int endless, Vec3 *hitPos, Vec3 *hitNormal, int hitRoom, int flags, int a, int hits)
{
    return sub_88950(room, from, dir, 1, endless, hitPos, hitNormal, (int *)hitRoom, 0, flags, a, (PropHits *)hits);
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))

/* the props of all rooms that a way touches */
int sub_88CA0(int unused, Vec3 *pos, Vec3 *way, float radius, int shape, ContactQuery *query, int skipKinds, int without)
{
    Vec3 box[2], end;
    int i, count;

    end.x = pos->x + way->x;
    end.y = pos->y + way->y;
    end.z = pos->z + way->z;
    box[0].x = MIN(end.x, pos->x) - radius;
    box[0].y = MIN(end.y, pos->y) - radius;
    box[0].z = MIN(end.z, pos->z) - radius;
    box[1].x = MAX(pos->x, end.x) + radius;
    box[1].y = MAX(pos->y, end.y) + radius;
    box[1].z = MAX(pos->z, end.z) + radius;
    count = !g_rooms ? 0 : sub_87310(box, dword_708458, 200);
    for (i = 0; i < count; i++)
        sub_A3050(dword_708458[i], pos, way, radius, shape, query, skipKinds, without);
    return query->first != 0;
}

static __inline float length(float x, float y, float z)
{
    float square = z * z + y * y + x * x;

    return (float)sqrt(square);
}

/* the area of a wall with three or four corners */
float sub_88DF0(Wall *wall)
{
    float area = 0.0f;
    if (wall->numPoints >= 3) {
        float ax = wall->points[0].pos.x - wall->points[1].pos.x, ay = wall->points[0].pos.y - wall->points[1].pos.y, az = wall->points[0].pos.z - wall->points[1].pos.z;
        float bx = wall->points[2].pos.x - wall->points[1].pos.x, by = wall->points[2].pos.y - wall->points[1].pos.y, bz = wall->points[2].pos.z - wall->points[1].pos.z;
        area = (length(ax, ay, az)) * (length(bx, by, bz));
        if (wall->numPoints == 3)
            area *= 0.5f;
    }
    return area;
}

/* opens (0) or closes (0xFFFF) a portal for all views */
static __inline void portalSetAll(int i, int mask)
{
    Portal *p = dword_70878C[i];
    if (p)
        p->unk16 = mask;
}

/* NONMATCHING: 17 of 220 instructions: two pairs of registers, and the padding that follows from their code. Differential test: INCOMPLETE with
   seeds 1, 77 and 5303 (instruction and memory limit; 32 to 70% executed, 15 runs the same, none different) */
/* every tick: which rooms are needed; those that are not go, those that were read come in.
   The next piece of the heap is worked out in the test and in the step, as in the functions of the heap above; stepped once and tested then, two pairs of registers differ */
void sub_88EA0(void)
{
    char name[64];
    HeapNode *h = g_streamHeap;
    int i;

    if (!g_bgStreaming)
        return;
    for (;;) {
        if (h->locked) {
            h->unk08++;
            if (h->unk08 >= 2)
                streamHeapFree(h);
        }
        if ((char *)h + h->size >= (char *)g_streamHeap + STREAM_HEAP_SIZE)
            break;
        h = (HeapNode *)((char *)h + h->size);
    }
    for (i = 0; i < g_numRooms; i++)
        g_streamEntries[2312 + i].flags &= ~1;
    for (i = 0; i < g_numViews; i++) {
        if ((g_views[i].flags & 1) && (g_views[i].flags & 0x20)) {
            int *near = dword_70879C[g_views[i].room];
            for (; *near; near++)
                g_streamEntries[2312 + *near - 1].flags |= 1;
        }
    }
    for (i = 0; i < g_numRooms; i++) {
        StreamEntry *e = &g_streamEntries[2312 + i];
        if (!(e->flags & 1) && (e->flags & 2))
            sub_832A0(e, g_rooms[i + 1].model, 1);
    }
    for (i = 0; i < g_numRooms; i++) {
        StreamEntry *e = &g_streamEntries[2312 + i];
        if ((e->flags & 4) && !dword_7087A8) {
            sub_830D0(g_rooms[i + 1].model, e);
            sub_A6530(g_roomObjs[i + 1]);
        }
    }
    if (!dword_7087A8) {
        for (i = 0; i < g_numRooms; i++) {
            StreamEntry *e = &g_streamEntries[2312 + i];
            if ((e->flags & 1) && !(e->flags & 2)) {
                sprintf(name, "assets/ts/models/level%d/level%d/xbox/output/room%d.xbr", dword_79094C, dword_79094C, i + 1);
                break;
            }
        }
    }
    for (i = 0; i < dword_7B9754; i++) {
        Portal *p = dword_70878C[i + 1];
        if (p->room > 0 && p->unk04 > 0) {
            if ((g_streamEntries[2312 + p->room - 1].flags & 2) && (g_streamEntries[2312 + p->unk04 - 1].flags & 2))
                portalSetAll(i + 1, 0);
            else
                portalSetAll(i + 1, 0xFFFF);
        }
    }
    if (dword_7087A8 && streamIsDone(dword_4D96FC)) {
        dword_7087A8 = 0;
        streamClose(dword_4D96FC);
        dword_4D96FC = -1;
    }
    dword_7087D0 += dword_4E7944;
    if (dword_7087D0 > 120)
        dword_7087D0 = 0;
    padGetButtons(0);
}

Portal *sub_88E90(int i) { return dword_70878C[i]; }

/* does each corner of a wall lie in one of the boxes of the room? */
static int sub_89170(int room, Wall *wall)
{
    Vec3 **list = g_rooms[room].boxes;
    int all = (1 << wall->numPoints) - 1, found = 0, i, n;

    if (wall->numPoints <= 0)
        return 0;
    for (n = 0; list[n]; n++) {
        Vec3 *box = list[n];
        for (i = wall->numPoints - 1; i >= 0; i--) {
            Vec3 *v = &wall->points[i].pos;
            if (!(box[0].x - 0.1f > v->x || v->x >= box[1].x + 0.1f
                || box[0].y - 0.1f > v->y || v->y >= box[1].y + 0.1f
                || box[0].z - 0.1f > v->z || v->z >= box[1].z + 0.1f))
                found |= 1 << i;
            if (found == all)
                return 1;
        }
    }
    return 0;
}

/* the parts of a room stand in front of its model */
static __inline RoomMesh *modelMeshes(RoomModel *model) { return (RoomMesh *)model - model->numParts; }

/* NONMATCHING: the retail function has 215 instructions (874 bytes, 0x89280 through 0x895E9).
   The order of the centre calculations, the operand order of one sum and the padding before a loop differ.
   Constants, calls and stores are the same.
   INCOMPLETE with seeds 1, 77 and 5303 (memory and instruction limits; up to 84% of the code executed), no run differs.
   Works out the size of a room, the area of its walls and the share of each */
void sub_89280(int room)
{
    Room *r = &g_rooms[room];
    Wall **walls = (Wall **)sub_87840(room, 0);
    RoomModel *model = r->model;
    RoomMesh *mesh = modelMeshes(model);
    int i, k;

    for (i = 0; i < model->numParts; i++, mesh++) {
        Piece **pieces = mesh->unk80;
        Wall **list = mesh->unk7C;
        for (k = 0; k < mesh->unk50; k++)
            if (list[k]->unk08 & 0x80)
                r->flags |= 1;
        for (k = 0; k < mesh->unk52; k++)
            if (pieces[k]->unk04 & 0x40)
                r->flags |= 2;
    }
    if (r->unk7C.x > r->unk70.x) {
        Vec3 h;
        r->half.x = r->unk7C.x - r->unk70.x;
        r->half.y = r->unk7C.y - r->unk70.y;
        r->half.z = r->unk7C.z - r->unk70.z;
        r->volume = (r->unk7C.x - r->unk70.x) * (r->unk7C.y - r->unk70.y) * (r->unk7C.z - r->unk70.z);
        h.x = r->half.x * 0.5f;
        h.y = r->half.y * 0.5f;
        h.z = r->half.z * 0.5f;
        r->centre.x = r->unk70.x + h.x;
        r->centre.y = r->unk70.y + h.y;
        r->centre.z = r->unk70.z + h.z;
        r->radius = (float)sqrt(h.x * h.x + h.y * h.y + h.z * h.z);
    }
    dword_7B9760[0] = MIN(r->centre.x - r->half.x, dword_7B9760[0]);
    dword_7B9760[1] = MIN(r->centre.y - r->half.y, dword_7B9760[1]);
    dword_7B9760[2] = MIN(r->centre.z - r->half.z, dword_7B9760[2]);
    dword_7B976C[0] = MAX(dword_7B976C[0], r->centre.x + r->half.x);
    dword_7B976C[1] = MAX(dword_7B976C[1], r->centre.y + r->half.y);
    dword_7B976C[2] = MAX(dword_7B976C[2], r->centre.z + r->half.z);
    r->numWalls = 0;
    for (k = 0; k < sub_87800(room, 0); k++)
        r->numWalls++;
    r->area = 0.0f;
    r->unkAC = 0.0f;
    for (i = 0; i < sub_87800(room, 0); i++) {
        float area = sub_88DF0(walls[i]);
        r->area += area;
        if (sub_89170(room, walls[i]))
            r->unkAC = area + r->unkAC;
    }
    for (i = 0; i < sub_87800(room, 0); i++) {
        Wall *wall = walls[i];
        if (sub_89170(room, wall))
            wall->unk10 = sub_88DF0(wall) / r->unkAC;
        else
            wall->unk10 = 0.0f;
    }
}

/* the sizes of all rooms, and the boxes round all portals */
void sub_895F0(void)
{
    int i, k;

    for (i = 1; i < g_numRooms + 1; i++)
        sub_89280(i);
    for (i = 1; i <= dword_7B9754; i++) {
        Portal *p = dword_70878C[i];
        RoomLink *l = &dword_708778[i];
        l->least.x = l->least.y = l->least.z = 3.4028235e38f;
        l->most.x = l->most.y = l->most.z = -3.4028235e38f;
        for (k = 0; k < p->numCorners; k++) {
            if (l->least.x > p->corners[k].x)
                l->least.x = p->corners[k].x;
            if (l->most.x < p->corners[k].x)
                l->most.x = p->corners[k].x;
            if (l->least.y > p->corners[k].y)
                l->least.y = p->corners[k].y;
            if (l->most.y < p->corners[k].y)
                l->most.y = p->corners[k].y;
            if (l->least.z > p->corners[k].z)
                l->least.z = p->corners[k].z;
            if (l->most.z < p->corners[k].z)
                l->most.z = p->corners[k].z;
        }
        l->changedMask = 0;
    }
}

void sub_89700(void)
{
    int i, before;

    bgStreamReset();
    bgResetBlocks();
    sub_1CF6B0();
    if (dword_79094C <= 100) {
        sub_85CC0(dword_79094C == 100);
        memset(g_roomVisible, 0, 214);
        g_roomVisible[213] = 1;
        for (i = 0; i < 5; i++)
            g_roomVisible[202 + i] = 0;
        for (i = 0; i < 6; i++)
            g_roomVisible[207 + i] = 0;
    }
    sub_389B0();
    dword_7B9780 = 0;
    for (i = 0; i < dword_7B9754; i++)
        dword_70878C[i + 1]->unk16 = 0;
    before = dword_70AAE4;
    dword_70AAE4 = 0;
    sub_8C690();
    dword_70AAE4 = before;
}

/* the rooms next to one, through portals that are open */
int sub_89A60(int room, int *rooms, int max)
{
    int *list = g_rooms[room].portals;
    int n, i, k, count;
    if (!list)
        return 0;
    count = *list;
    count = count > max ? max : count;
    n = 0;
    for (i = 0; i < count; i++) {
        Portal *p = dword_70878C[list[i + 1]];
        int other = p->room;
        int known;
        if (other == room)
            other = p->unk04;
        known = 0;
        if (p->unk16 != 0xFFFF) {
            for (k = 0; k < n; k++)
                if (rooms[k] == other)
                    known = 1;
            if (!known)
                rooms[n++] = other;
        }
    }
    return n;
}

/* the room of a point, from a place in a known room and the way there */
int sub_89BF0(int room, Vec3 *pos, Vec3 *way)
{
    Vec3 ray[2], box[2];     /* the way, and where it starts */
    int found[10], now = room, last = 0, first, next, i, count;

    if (!now)
        now = 1;
    first = now;
    ray[0].x = way->x;
    ray[0].y = way->y;
    ray[0].z = way->z;
    ray[1].x = pos->x;
    ray[1].y = pos->y;
    ray[1].z = pos->z;
    if (now) do {
        next = sub_88430(&ray[1], &ray[0], now, last, 0, &ray[1], &ray[0]);
        last = now;
        now = next;
    } while (now != last);
    if (now != first)
        return now;
    ray[1].x = 0.0f - way->x;
    ray[1].y = 0.0f - way->y;
    ray[1].z = 0.0f - way->z;
    ray[0].x = pos->x + way->x;
    ray[0].y = pos->y + way->y;
    ray[0].z = pos->z + way->z;
    box[0].x = MIN(ray[0].x, pos->x);
    box[0].y = MIN(ray[0].y, pos->y);
    box[0].z = MIN(ray[0].z, pos->z);
    box[1].x = MAX(pos->x, ray[0].x);
    box[1].y = MAX(pos->y, ray[0].y);
    box[1].z = MAX(pos->z, ray[0].z);
    count = !g_rooms ? 0 : sub_87310(box, found, 10);
    for (i = 0; i < count; i++) {
        int number = found[i];
        if (sub_88950(number, &ray[0], &ray[1], 1, 0, 0, 0, 0, 0, -3, 0, 0))
            room = number;
    }
    return room;
}

/* opens and closes portals for the views that asked for it */
static __inline void portalOpen(int i, int view)
{
    Portal *p = dword_70878C[i];
    if (p)
        p->unk16 |= 1 << view;
}

static __inline void portalClose(int i, int view)
{
    Portal *p = dword_70878C[i];
    if (p)
        p->unk16 &= ~(1 << view);
}

void sub_89AF0(void)
{
    int i, view;
    for (i = 1; i <= dword_7B9754; i++) {
        if (dword_708778[i].changedMask) {
            RoomLink *b = &dword_708778[i];
            unsigned short mask = b->changedMask;
            for (view = 0; view < g_numViews; view++) {
                if (mask & (1 << view)) {
                    if (b->onMask & (1 << view))
                        portalOpen(i, view);
                    else
                        portalClose(i, view);
                }
            }
            b->changedMask = 0;
            b->onMask = 0;
        }
    }
}

void sub_8C5C0(void);

/* which rooms are seen from the room of the view being processed (guess) */
void sub_89B90(void)
{
    int room = dword_7B0CC0->room;

    if (!room)
        room = dword_7B0CC0->room2;
    if (room >= 1 && room <= g_numRooms) {
        sub_8C5C0();
        sub_89AF0();
        sub_878A0();
        sub_87F80(room, 0, dword_7E71C8->x0, dword_7E71C8->x1, dword_7E71C8->y0, dword_7E71C8->y1);
    }
}

/* put off the time a block may be dropped */
static __inline void bgTouch(int block)
{
    if (block != -1 && !(g_gameFlags & 0x20000000) && !dword_7087CC)
        g_blocks[block].expire = dword_7497B0 + 2 * dword_4E7944;
}

/* Finishes the pending read, then requests the first missing block near any player */
void bgStreamTick(void)
{
    char name[64];
    int i, j, busy;
    if (!g_bgBlocks)
        return;
    if (dword_7087A8) {
        if (streamIsDone(dword_4D96FC)) {
            dword_7087A8 = 0;
            streamClose(dword_4D96FC);
            dword_4D96FC = -1;
        }
        if (dword_7087A8)
            return;
    }
    if (dword_7087B4) {
        if (!dword_7087AC)
            sub_89DE0(dword_7087B4, dword_7087B0);
        dword_7087B4 = 0;
    }
    if (dword_7087A8)
        return;
    busy = 0;
    for (i = 0; i < g_numViews && !busy; i++) {
        PlayerView *v = &g_views[i];
        if ((v->flags & 1) && (v->flags & 0x20) && v->room) {
            int *near = g_blockNeighbours[g_blockOfRoom[v->room]];
            for (j = 0; j < 6; j++)
                bgTouch(near[j]);
            if (!(g_gameFlags & 0x20000000) && !dword_7087CC) {
                for (j = 0; j < 6; j++) {
                    int block = near[j];
                    if (block != -1 && !g_blocks[block].data) {
                        sprintf(name, "assets/ts/models/level%d/level%d/xbox/output/block%03d.xbr",
                                dword_79094C, dword_79094C, block);
                        bgLoadBlock(name, block);
                        busy = 1;
                        break;
                    }
                }
            }
        }
    }
}

void bgRequestBlock(int block, int wait)
{
    char name[64];
    if (wait) {
        sub_45AB0();
        while (dword_7087A8) {
            bgStreamTick();
            sub_62B60();
        }
    } else if (dword_7087A8)
        return;
    sprintf(name, "assets/ts/models/level%d/level%d/xbox/output/block%03d.xbr", dword_79094C, dword_79094C, block);
    g_blocks[block].expire = dword_7497B0 + 2 * dword_4E7944;
    bgLoadBlock(name, block);
    if (wait) {
        while (dword_7087A8) {
            bgStreamTick();
            sub_62B60();
        }
        sub_45AF0();
    }
}

extern void *off_4D96F4;

/* sorts the lamps of the level by their place */
void sub_86130(void)
{
    BspItem *boxes = sub_3D6E0(3);
    int i, k, depth[2];

    for (i = 0; i < dword_70AAE0; i++) {
        boxes[i].index = i;
        for (k = 0; k < 3; k++) {
            boxes[i].min[k] = (&MODEL_LIGHTS[i].pos.x)[k] - MODEL_LIGHTS[i].def->range[1];
            boxes[i].max[k] = MODEL_LIGHTS[i].def->range[1] + (&MODEL_LIGHTS[i].pos.x)[k];
        }
    }
    depth[0] = 6;
    depth[1] = 6;
    sub_157970(off_4D96F4, depth, boxes, dword_70AAE0, sub_86120);
    sub_3D6B0(boxes);
    dword_70AAE4 = dword_70AAE0;
}

extern int dword_7087A0;
void  sub_A2900(int kind, int pass);
void  sub_A79B0(int room), sub_112EA0(int room, unsigned short list);
void  sub_23570(int on, float slope, float offset);
void  sub_1CE9F0(int arg), sub_99DC0(int pass);
void  sub_119B20(void), cloudsDraw(void), flagsDrawAlways(void), propThinkAll(void), sub_22E030(void), sub_115A40(void);
void sub_3442B0(void), sub_344350(void);
extern int dword_6B7ACC, dword_70AAD0, dword_7B4FB0, dword_7B5B98;
extern Prop **dword_7B5B9C;                             /* props that are drawn after the rooms, src/c/propsys.c */
static unsigned char byte_702DB0[80], byte_702D60[80];  /* how many rooms in the lists below */
static unsigned char byte_702A40[80][10];               /* rooms with flag 8, by distance: drawn as if farther than all others */
static unsigned char byte_7042B8[80][200];              /* rooms by distance */

/* does the part of the screen through which a room is seen reach into the present one? */
#define roomShown(room) \
    (dword_7B0CC0->roomInfo[room].x1 >= dword_7E71C8->x0 && dword_7B0CC0->roomInfo[room].x0 < dword_7E71C8->x1 \
        && dword_7B0CC0->roomInfo[room].x1 > dword_7B0CC0->roomInfo[room].x0 \
        && dword_7B0CC0->roomInfo[room].y1 >= dword_7E71C8->y0 && dword_7B0CC0->roomInfo[room].y0 < dword_7E71C8->y1 \
        && dword_7B0CC0->roomInfo[room].y1 > dword_7B0CC0->roomInfo[room].y0)

/* the solid parts of the rooms at a distance */
static void sub_86480(int distance)
{
    int n = byte_702DB0[distance], i;

    if (g_gameFlags & 0x20000200)
        stateSet(6, 0);
    else
        stateSet(6, 0x900);
    stateSet(29, 1);
    for (i = 0; i < n; i++) {
        int room = byte_7042B8[distance][i];

        if (roomShown(room)) {
            if (!dword_7B0CC0->num)
                dword_6B7ACC++;
            sub_19D70(0);
            sub_19650(4);
            sub_A79B0(room);
            sub_19D70(0);
            sub_19650(4);
            sub_A2900(room, 0);
            sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
        }
    }
}

/* and what is drawn over them: marks, glass, effects */
static void sub_865E0(int distance)
{
    int n = byte_702DB0[distance], i;

    stateSet(6, 0);
    stateSet(29, 0);
    dword_7087A0 = stateGet(8);
    for (i = 0; i < n; i++) {
        int room = byte_7042B8[distance][i];

        if (roomShown(room)) {
            sub_23570(1, -2.0f, -0.2f);
            sub_19D70(1);
            sub_23270(1);
            sub_19650(5);
            sub_A2900(room, 2);
            sub_23270(0);
            sub_19650(13);
            sub_A2900(room, 2);
            sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
            sub_23570(1, -3.0f, -0.4f);
            sub_23270(0);
            sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
            sub_19650(11);
            sub_19D70(1);
            sub_A2900(room, 1);
            sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
            sub_112EA0(room, 0);
            sub_112EA0(room, 2);
            sub_112EA0(room, 1);
            sub_23270(dword_7087A0);
        }
    }
    sub_23270(dword_7087A0);
    sub_23570(0, 0.0f, 0.0f);
}

/* the rooms of the view: the solid parts from the near ones to the far ones, the rest the other way; most: the greatest distance without the rooms that
   are drawn as if behind all others */
static void sub_867F0(int most)
{
    int i;

    dword_7B5B98 = 16;
    dword_7B4FB0 = 0;
    dword_7B5B9C = memAlloc(64, 0);
    dword_7087A0 = stateGet(8);
    for (i = most + 1; i <= dword_7B0CC0->maxDistance; i++)
        sub_86480(i);
    for (i = dword_7B0CC0->maxDistance; i > most; i--)
        sub_865E0(i);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    flagsDrawAlways();
    for (i = 0; i <= most; i++)
        sub_86480(i);
    if (g_gameFlags & 0x20000200) {
        sub_19D70(1);
        sub_19650(10);
        sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
        sub_99DC0(0);
    }
    stateSet(6, 0);
    stateSet(29, 0);
    sub_23570(1, -2.0f, -0.2f);
    sub_1CE9F0(2);
    sub_23270(0);
    sub_1CE9F0(1);
    sub_23270(dword_7087A0);
    for (i = most; i >= 0; i--)
        sub_865E0(i);
    if (g_gameFlags & 0x20000200) {
        sub_19D70(1);
        sub_19650(2);
        sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
        sub_99DC0(1);
    }
    if (dword_7B4FB0) {
        sub_23270(dword_7087A0);
        for (i = dword_7B4FB0; i;) {
            i--;
            sub_A2740(dword_7B5B9C[i], 0);
            sub_A2740(dword_7B5B9C[i], 2);
        }
        sub_23270(0);
        for (i = dword_7B4FB0; i;) {
            i--;
            sub_A2740(dword_7B5B9C[i], 1);
            dword_7B5B9C[i]->room &= ~0x4000000;
        }
    }
    dword_7B4FB0 = 0;
    memFree(dword_7B5B9C);
    dword_7B5B9C = 0;
    sub_23270(dword_7087A0);
}

/* draws the props that stand in no room, in three passes */
void sub_86A40(void)
{
    dword_7087A0 = stateGet(8);
    sub_19D70(0);
    sub_19650(4);
    sub_A2900(213, 0);
    sub_19D70(1);
    sub_19650(5);
    sub_A2900(213, 2);
    sub_19650(13);
    sub_A2900(213, 2);
    stateSet(29, 0);
    sub_23270(0);
    sub_19D70(1);
    sub_19650(2);
    sub_A2900(213, 1);
    sub_23270(dword_7087A0);
}

/* the sky, the rooms and the props in none */
void sub_86AE0(int most)
{
    int blend = sub_19650(12);

    sub_19D70(0);
    dword_7087A0 = stateGet(8);
    if (!(dword_7B0CC0->flags & 0x8000)) {
        stateSet(32, 0);
        if (dword_7B0CC0->sky)
            sub_A2900(dword_7B0CC0->num + 207, 0);
        stateSet(32, 1);
        sub_19D70(1);
        sub_19650(12);
        sub_23270(0);
        if (dword_7B0CC0->sky)
            sub_A2900(dword_7B0CC0->num + 207, 1);
        cloudsDraw();
    }
    sub_119B20();
    sub_23270(dword_7087A0);
    sub_22AC0(1, 0, 2);
    stateSet(29, 1);
    sub_19650(4);
    sub_1CE9F0(0);
    if (!(g_gameFlags & 0x20000200))
        sub_86A40();
    sub_867F0(most);
    if (g_gameFlags & 0x20000200)
        sub_86A40();
    sub_22AC0(0, 0, 1);
    propThinkAll();
    if (g_gameFlags & 0x40)
        sub_22E030();
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_19D70(1);
    sub_115A40();
    sub_19650(blend);
}

/* draws the level for the view: the rooms are listed by their distance first */
void sub_86C40(void)
{
    int extra = 0;
    int most = dword_7B0CC0->maxDistance;
    int i, k;

    dword_70AAD0 = 0;
    memset(byte_702DB0, 0, sizeof(byte_702DB0));
    memset(byte_702D60, 0, sizeof(byte_702D60));
    for (i = 1; i < g_numRooms + 1; i++) {
        int distance = dword_7B0CC0->roomInfo[i].distance;

        if (distance >= 0) {
            if (g_rooms[i].flags & 8) {
                extra = 1;
                if (byte_702D60[distance] < 10)
                    byte_702A40[distance][byte_702D60[distance]++] = i;
            } else
                byte_7042B8[distance][byte_702DB0[distance]++] = i;
        }
    }
    if (extra) {
        for (i = 0; i <= most; i++) {
            if (byte_702D60[i]) {
                dword_7B0CC0->maxDistance++;
                byte_702DB0[dword_7B0CC0->maxDistance] = byte_702D60[i];
                for (k = 0; k < byte_702D60[i]; k++)
                    byte_7042B8[dword_7B0CC0->maxDistance][k] = byte_702A40[i][k];
            }
        }
    }
    if (dword_7B0CC0->maxDistance >= 80)
        dword_7B0CC0->maxDistance = 79;
    if (!dword_7B0CC0->num)
        dword_6B7ACC = 0;
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_A79B0(213);
    sub_3442B0();
    sub_86AE0(most);
    sub_344350();
    dword_7B0CC0->maxDistance = most;
}

/* sorts the rooms by their place */
void sub_86FC0(void)
{
    int n = g_numRooms, i, depth[2];
    BspItem *boxes = sub_3D6E0(3);

    for (i = 1; i < n + 1; i++) {
        BspItem *box = &boxes[i - 1];
        box->index = i;
        box->min[0] = g_rooms[i].least.x;
        box->min[1] = g_rooms[i].least.y;
        box->min[2] = g_rooms[i].least.z;
        box->max[0] = g_rooms[i].most.x;
        box->max[1] = g_rooms[i].most.y;
        box->max[2] = g_rooms[i].most.z;
    }
    depth[0] = 4;
    depth[1] = 6;
    sub_157970(dword_702E00, depth, boxes, n, sub_86120);
    sub_3D6B0(boxes);
}

extern int dword_70877C, dword_708790;
extern RoomInfo *dword_7AC87C;
void  sub_1CF630(void), sub_89700(void), sub_8A780(void);
void  sub_8A330(char *name);
void  blockInit(int count, int size);

/* loads the rooms of the level */
void sub_8BC10(void)
{
    char name[64];

    dword_70877C = 0;
    g_rooms = 0;
    dword_70878C = 0;
    dword_708790 = 0;
    dword_7AC87C = 0;
    dword_70879C = 0;
    g_bgStreaming = 0;
    sub_1CF630();
    dword_7B9760[0] = 3.4028235e38f;
    dword_7B9760[1] = 3.4028235e38f;
    dword_7B9760[2] = 3.4028235e38f;
    dword_7B976C[0] = -3.4028235e38f;
    dword_7B976C[1] = -3.4028235e38f;
    dword_7B976C[2] = -3.4028235e38f;
    if (dword_79094C == 100) {
        if (sub_3C230(byte_4766D8))
            debugNull(0);
        sub_8A780();
    } else if (dword_79094C <= 100) {
        sprintf(name, "assets/ts/models/level%d/level%d/xbox/output/level%d.xbr", dword_79094C, dword_79094C, dword_79094C);
        sub_8A330(name);
    }
    if (g_bgBlocks)
        blockInit(6, bgGetMaxBlockSize());
    bgStreamInit();
    sub_86130();
    sub_86FC0();
    sub_89700();
}

void bgTick(void)
{
    sub_88EA0();
    bgStreamTick();
    sub_83980();
}


/* rooms added to a map, what is known of the record */
typedef struct BgFile {
    Room *rooms;
    int **portals;              /* 0x04 from 1, each begins with its two rooms */
    TexRef *textures;           /* 0x08 ends with a negative number */
    Material *materials;        /* 0x0C ends with a negative unk10 */
    struct Rec44 { int unk00, room; int unk08[9]; } *unk10;
    int   numRooms;             /* 0x14 */
    int   numPortals;           /* 0x18 */
    int   numTextures, numMaterials;    /* 0x1C */
    int   numUnk10;             /* 0x24 */
    int   firstRoom;            /* 0x28 added to the numbers of rooms */
    int   base;                 /* 0x2C added to the numbers of portals */
    int   firstTexture;         /* 0x30 */
    int   firstMaterial;        /* 0x34 */
    int   unk38;                /* 0x38 how the light goes (guess): RoomInfo.type comes from it */
    float unk3C, unk40;
    int   unk44, unk48, unk4C, unk50;
    Vec3  pos;                  /* 0x54 */
    float heading;              /* 0x60 degrees */
    int   mirrored;             /* 0x64 */
} BgFile;

static __inline int rectOnScreen(struct RoomSeen *r)
{
    if (r->x1 >= 0 && r->x0 < dword_4E8CF0 && r->x1 > r->x0 && r->y1 >= 0 && r->y0 < dword_4E8CF4 && r->y1 > r->y0)
        return 1;
    return 0;
}

/* which rooms each view sees, and which any of them */
void sub_83980(void)
{
    int room, i;

    for (room = 1; room < g_numRooms + 1; room++) {
        int any = 0;
        for (i = 0; i < g_numViews; i++) {
            PlayerView *view = &g_views[i];
            if (view->flags & 0x20) {
                char seen = rectOnScreen(&view->roomInfo[room]);
                view->roomVisible[room] = seen;
                if (seen)
                    any = 1;
            }
        }
        g_roomVisible[room] = any;
    }
}

extern int **dword_70879C;      /* the rooms near each room, ends with 0 */

/* makes the models of the rooms near the views */
void sub_837C0(void)
{
    char name[64];
    int i;

    if (!g_bgStreaming)
        return;
    for (i = 0; i < g_numViews; i++) {
        if (g_views[i].flags & 1) {
            int *near = dword_70879C[g_views[i].room];
            for (; *near; near++) {
                sprintf(name, "assets/ts/models/level%d/level%d/xbox/output/room%d.xbr", dword_79094C, dword_79094C, *near);
                sub_A6530(g_roomObjs[*near]);
            }
        }
    }
}

/* forgets the rooms */
void sub_86240(void)
{
    if (dword_6B7AA8)
        return;
    g_rooms = 0;
    dword_70383C = 0;
    dword_708778 = 0;
    g_roomObjs = 0;
    dword_7B9754 = 0;
    g_numRooms = 0;
    if (g_bgStreaming && dword_4D96FC != -1) {
        streamClose(dword_4D96FC);
        dword_4D96FC = -1;
    }
    memset(dword_702E00, 0, 32);
}

extern int (*g_blockNeighbours)[6];  /* the blocks near each block, -1 none */

/* loads the blocks round the first view that is in a room */
void sub_8BD20(void)
{
    int i, k, done = 0;

    if (g_bgBlocks && !(g_gameFlags & 0x20000000)) {
        for (i = 0; i < g_numViews && !done; i++) {
            if ((g_views[i].flags & 1) && g_views[i].room) {
                int *near = g_blockNeighbours[g_blockOfRoom[g_views[i].room]];
                done = 1;
                for (k = 0; k < 6; k++)
                    if (near[k] != -1)
                        bgRequestBlock(near[k], 1);
            }
        }
    }
}

/* gives the rooms of a file their numbers */
void sub_85710(BgFile *f)
{
    int i;

    for (i = 0; i < f->numPortals; i++) {
        int *p = f->portals[i + 1];
        if (p[0] >= 0)
            p[0] += f->firstRoom;
        if (p[1] >= 0)
            p[1] += f->firstRoom;
    }
    for (i = 0; i < f->numUnk10; i++)
    {
        struct Rec44 *p = &f->unk10[i];
        p->room += f->firstRoom;
    }
    for (i = 0; i < f->numRooms; i++) {
        sub_9E630(f->firstRoom + i + 2312, f->rooms[i + 1].model);
        dword_703460[f->firstRoom + i] = f->unk44;
        dword_703140[f->firstRoom + i] = f->unk50;
        dword_7038F8[f->firstRoom + i].x = f->pos.x;
        dword_7038F8[f->firstRoom + i].y = f->pos.y;
        dword_7038F8[f->firstRoom + i].z = f->pos.z;
        dword_702E20[f->firstRoom + i] = f->heading;
        dword_708138[f->firstRoom + i] = f->mirrored;
    }
}

static Material *dword_708784;

void sub_85880(BgFile *f)
{
    int i, k;

    for (i = 0; i < f->numRooms; i++) {
        Room *r = &f->rooms[i + 1];
        RoomMesh *mesh = (RoomMesh *)r->model - r->model->numParts;
        Pane **panes;
        sub_8E920(r->model, (ObjPartTex *)dword_708780, f->firstTexture, dword_708784, f->firstMaterial);
        panes = mesh->panes;
        if (panes)
            for (k = 0; k < mesh->numPanes; k++)
                panes[k]->unk04[0] += f->firstTexture;
    }
}

void sub_85830(BgFile *f)
{
    int i, j;
    for (i = 0; i < f->numRooms; i++) {
        int *list = *(int **)&f->rooms[i + 1].unk04[0];
        int n = *list;
        for (j = 0; j < n; j++)
            list[j + 1] += f->base;
    }
}

int bgAnyRoomVisible(char *obj)
{
    int i;
    int n = obj[48];
    for (i = 0; i < n; i++) {
        int room = *(int *)(obj + 56 + i * 4);
        if (g_roomVisible[room])
            return 1;
    }
    return 0;
}

/* exchanges the two corners of pieces that stand turned round, so that a is again the smaller one */
static void sub_83C60(Piece **pieces, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        if (pieces[i]->a.x != pieces[i]->b.x) {
            float x = pieces[i]->a.x;
            pieces[i]->a.x = pieces[i]->b.x;
            pieces[i]->b.x = x;
        }
        if (pieces[i]->a.z != pieces[i]->b.z) {
            float z = pieces[i]->a.z;
            pieces[i]->a.z = pieces[i]->b.z;
            pieces[i]->b.z = z;
        }
    }
}

#define SWAP_VEC(a, b) { \
    Vec3 old; \
    old.x = (a).x; \
    old.y = (a).y; \
    old.z = (a).z; \
    (a).x = (b).x; \
    (a).y = (b).y; \
    (a).z = (b).z; \
    (b).x = old.x; \
    (b).y = old.y; \
    (b).z = old.z; \
}


/* turns the corners of walls round, so that they face the other way */
static void sub_83E30(Wall **walls, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        if (walls[i]->numPoints == 3) {
            SWAP_VEC(walls[i]->points[1].pos, walls[i]->points[2].pos)
        } else if (walls[i]->numPoints == 4) {
            SWAP_VEC(walls[i]->points[1].pos, walls[i]->points[3].pos)
            SWAP_VEC(walls[i]->points[0].vec0C, walls[i]->points[1].vec0C)
            SWAP_VEC(walls[i]->points[2].vec0C, walls[i]->points[3].vec0C)
        }
    }
}

void  sub_A8FF0(Prop *p);

/* makes the prop of each room. In a level from the editor (tiles) the rooms are placed and turned one by one, and may be mirrored */
void sub_85CC0(int tiles)
{
    int i;

    g_roomObjs[0] = 0;
    if (tiles)
        memset(dword_7B54E0, 0, sizeof(dword_7B54E0));
    for (i = 0; i < g_numRooms; i++) {
        Vec3 pos = { 0.0f, 0.0f, 0.0f }, rot = { 0.0f, 0.0f, 0.0f };
        if (tiles) {
            pos.x = dword_7038F8[i].x;
            pos.y = dword_7038F8[i].y;
            pos.z = dword_7038F8[i].z;
            rot.y = dword_702E20[i];
            g_roomObjs[i + 1] = propCreate(i + 2312, &pos, &rot, 0, 0);
            g_roomObjs[i + 1]->roomNum = i + 1;
            g_roomObjs[i + 1]->unk032 = 1;
            g_roomObjs[i + 1]->unk031 = 0;
            g_roomObjs[i + 1]->obj->shownParts = dword_703460[i];
            g_roomObjs[i + 1]->nodes = (struct PropNodes *)dword_703140[i];
            if (!(g_roomObjs[i + 1]->obj->shownParts & 0x2000000) && sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->tileSet == 2)
                ownerDisableEmitters(g_roomObjs[i + 1]);
            if (dword_708138[i]) {
                Wall **walls = g_roomObjs[i + 1]->unk1F0;
                Piece **pieces = g_roomObjs[i + 1]->unk1F4;
                g_roomObjs[i + 1]->flags |= 0x20001000;
                sub_A8FF0(g_roomObjs[i + 1]);
                if (pieces)
                    sub_83C60(pieces, g_roomObjs[i + 1]->unk1E4);
                if (walls)
                    sub_83E30(walls, g_roomObjs[i + 1]->numUnk1F0);
                if (dword_702E20[i] == 0.0f || dword_702E20[i] == 180.0f)
                    g_roomObjs[i + 1]->centre.x = -g_roomObjs[i + 1]->centre.x;
                else
                    g_roomObjs[i + 1]->centre.z = -g_roomObjs[i + 1]->centre.z;
            }
        } else {
            Prop *prop = propCreate(i + 2312, &pos, &rot, 0, 0);
            Room *room = &g_rooms[i + 1];
            g_roomObjs[i + 1] = prop;
            g_roomObjs[i + 1]->roomNum = i + 1;
            g_roomObjs[i + 1]->unk032 = 0;
            g_roomObjs[i + 1]->unk031 = 0;
            g_roomObjs[i + 1]->centre.x = room->unk70.x + room->unk7C.x;
            g_roomObjs[i + 1]->centre.y = room->unk70.y + room->unk7C.y;
            g_roomObjs[i + 1]->centre.z = room->unk70.z + room->unk7C.z;
            g_roomObjs[i + 1]->centre.x *= 0.5f;
            g_roomObjs[i + 1]->centre.y *= 0.5f;
            g_roomObjs[i + 1]->centre.z *= 0.5f;
            g_roomObjs[i + 1]->unk1C0.x = room->unk7C.x - room->unk70.x;
            g_roomObjs[i + 1]->unk1C0.y = room->unk7C.y - room->unk70.y;
            g_roomObjs[i + 1]->unk1C0.z = room->unk7C.z - room->unk70.z;
            g_roomObjs[i + 1]->unk1C0.x *= 0.5f;
            g_roomObjs[i + 1]->unk1C0.y *= 0.5f;
            g_roomObjs[i + 1]->unk1C0.z *= 0.5f;
            g_roomObjs[i + 1]->obj->shownParts = -1;
        }
    }
}

/* the file with the rooms of a level. Its pointers are places in the file until sub_8A330 has been here */
typedef struct LevelRooms {
    int   unk00;
    Room *rooms;                /* 0x04 the first is not used, the last has no model */
    Portal **portals;           /* 0x08 */
    int  *unk0C;                /* 0x0C a count, then records: dword_708790 */
    int  *unk10;                /* 0x10 a count, then that many records of 192 bytes and a list for each room */
    int   unk14[2];
    int **near;                 /* 0x1C the rooms near each room, ends with 0 */
    int  *unk20;                /* 0x20 */
    int  *blocks;               /* 0x24 two counts, then two tables */
    int  *unk28;                /* 0x28 */
    void **unk2C;               /* 0x2C a list that ends with 0, its first entry not used */
} LevelRooms;

/* 192 bytes, what they are is unknown */
typedef struct LevelRec192 { char pad00[0xA8]; char *unkA8; char padAC[0x14]; } LevelRec192;

extern int dword_7330F8;                /* how many of the next */
extern LevelRec192 *dword_7330F4;
extern int **dword_7330FC;              /* a list for each room */
extern struct OccluderDef **dword_708794;
extern int *dword_708798;
extern int dword_7B9788, dword_7B9758;
void  sub_1CF6C0(void);

/* the place in the file becomes an address, 0 stays 0 */
#define TO_ADDRESS(p, file) ((p) = (void *)((p) ? (char *)(file) + (int)(p) : 0))

/* the rooms of a level from its file: its places become addresses, and the tables by room are made */
void sub_8A330(char *name)
{
    LevelRooms *file = sub_630C0(name)->data;
    int i, size;

    TO_ADDRESS(file->rooms, file);
    TO_ADDRESS(file->portals, file);
    TO_ADDRESS(file->unk0C, file);
    TO_ADDRESS(file->unk10, file);
    TO_ADDRESS(file->near, file);
    TO_ADDRESS(file->unk20, file);
    TO_ADDRESS(file->blocks, file);
    TO_ADDRESS(file->unk28, file);
    TO_ADDRESS(file->unk2C, file);
    g_rooms = file->rooms;
    dword_70878C = file->portals;
    if (file->unk0C) {
        int *list = file->unk0C;
        dword_7B9788 = *list++;
        dword_708790 = (int)list;
    }
    dword_708794 = (struct OccluderDef **)file->unk2C;
    dword_708798 = file->unk20;
    if (file->blocks) {
        int *blocks = file->blocks;
        int count = blocks[0], rooms = blocks[1];
        blocks += 2;
        g_blocks = (Block *)blocks;
        blocks += count * 2;
        g_blockOfRoom = blocks;
        blocks += rooms;
        g_blockNeighbours = (int (*)[6])blocks;
        g_numBlocks = count;
    }
    g_numRooms = 0;
    g_bgBlocks = 0;
    for (i = 1; g_rooms[i].model; i++) {
        if (g_rooms[i].model) {
            TO_ADDRESS(g_rooms[i].model, file);
            g_rooms[i].model->materials = dword_708784;
            sub_8DF60(g_rooms[i].model, (int *)file);
            g_rooms[i].model->partTex = (ObjPartTex *)dword_708780;
            sub_9E630(i + 2311, g_rooms[i].model);
            g_rooms[i].model->flags |= 0x200000;
            if (g_bgStreaming || g_bgBlocks)
                sub_8E7D0(g_rooms[i].model, &size, 0);
        }
        if (g_rooms[i].unk04[0])
            TO_ADDRESS(*(void **)&g_rooms[i].unk04[0], file);
        if (g_rooms[i].unk04[1])
            TO_ADDRESS(*(void **)&g_rooms[i].unk04[1], file);
        if (g_rooms[i].boxes) {
            TO_ADDRESS(g_rooms[i].boxes, file);
            {
                Vec3 **boxes = g_rooms[i].boxes;
                int k;
                for (k = 0; boxes[k]; k++)
                    TO_ADDRESS(boxes[k], file);
            }
        }
        g_numRooms++;
    }
    sub_1CF6C0();
    dword_7B9754 = 0;
    for (i = 1; dword_70878C[i]; i++) {
        TO_ADDRESS(dword_70878C[i], file);
        dword_7B9754++;
    }
    dword_7B9758 = 0;
    if (dword_708794) {
        for (i = 1; dword_708794[i]; i++) {
            TO_ADDRESS(dword_708794[i], file);
            dword_7B9758++;
        }
    }
    if (file->unk10) {
        dword_7330F8 = file->unk10[0];
        dword_7330F4 = (LevelRec192 *)(file->unk10 + 1);
        for (i = 0; i < dword_7330F8; i++)
            TO_ADDRESS(dword_7330F4[i].unkA8, file);
        dword_7330FC = (int **)((char *)file->unk10 + dword_7330F8 * sizeof(LevelRec192) + 4);
        for (i = 0; i <= g_numRooms; i++) {
            int **list;
            TO_ADDRESS(dword_7330FC[i], file);
            for (list = (int **)dword_7330FC[i]; *list; list++)
                TO_ADDRESS(*list, file);
        }
    }
    if (file->near) {
        g_bgStreaming = 1;
        dword_70879C = file->near;
        for (i = 0; i <= g_numRooms; i++)
            TO_ADDRESS(dword_70879C[i], file);
    }
    g_roomVisible = memAlloc(224, 1);
    dword_70383C = memAlloc(((g_numRooms + 1) * sizeof(int) + 15) & ~15, 1);
    dword_708778 = memAlloc(((dword_7B9754 + 1) * sizeof(RoomLink) + 15) & ~15, 1);
    g_roomObjs = memAlloc(((g_numRooms + 1) * sizeof(Prop *) + 15) & ~15, 1);
    sub_895F0();
}


/* puts a box where its tile stands: a macro, because sub_83A80 has it as its own code and sub_83F80 as an inline function */
#define PLACE_BOX(box, tile) { \
    float x0, z0, x1, z1; \
    x0 = box[0].x; \
    z0 = box[0].z; \
    x1 = box[1].x; \
    z1 = box[1].z; \
    switch (tile->turn) { \
    case 0: \
        box[0].x = tile->pos.x + x0; \
        box[0].y = tile->pos.y + box[0].y; \
        box[0].z = tile->pos.z + z0; \
        box[1].x = tile->pos.x + x1; \
        box[1].y = tile->pos.y + box[1].y; \
        box[1].z = tile->pos.z + z1; \
        break; \
    case 1: \
        box[0].x = tile->pos.x - z1; \
        box[0].y = tile->pos.y + box[0].y; \
        box[0].z = tile->pos.z + x0; \
        box[1].x = tile->pos.x - z0; \
        box[1].y = tile->pos.y + box[1].y; \
        box[1].z = tile->pos.z + x1; \
        break; \
    case 2: \
        box[0].x = tile->pos.x - x1; \
        box[0].y = tile->pos.y + box[0].y; \
        box[0].z = tile->pos.z - z1; \
        box[1].x = tile->pos.x - x0; \
        box[1].y = tile->pos.y + box[1].y; \
        box[1].z = tile->pos.z - z0; \
        break; \
    case 3: \
        box[0].x = tile->pos.x + z0; \
        box[0].y = tile->pos.y + box[0].y; \
        box[0].z = tile->pos.z - x1; \
        box[1].x = tile->pos.x + z1; \
        box[1].y = tile->pos.y + box[1].y; \
        box[1].z = tile->pos.z - x0; \
        break; \
    } \
}

/* a box of a mirrored tile, where the tile stands. The last parameter is not used: the caller passes its matrix */
void sub_83A80(Vec3 *box, PlacedTile *tile, void *unused)
{
    Mtx mirror;

    sub_153600(&mirror, -1.0f, 1.0f, 1.0f);
    matTransformPoint(&mirror, &box[0]);
    matTransformPoint(&mirror, &box[1]);
    if (box[0].x > box[1].x) {
        float x = box[0].x;
        box[0].x = box[1].x;
        box[1].x = x;
    }
    PLACE_BOX(box, tile)
}

/* the file of one tile. Its pointers are places in the file */
typedef struct TileFile {
    int   textures;             /* 0x00 */
    int   rooms;                /* 0x04 as in LevelRooms */
    int   portals;              /* 0x08 */
    int   unk0C;                /* 0x0C a count, then records of 44 bytes */
    int   unk10[6];
    int   materials;            /* 0x28 */
} TileFile;

#define IN_FILE(place, file) ((void *)((place) ? (char *)(file) + (place) : 0))
#define ALIGN16(n) (((n) + 15) & ~15)

extern char byte_7844C0[45][64], byte_7850C0[6][45][64];       /* names of the files of the tiles, and of their path nodes; both from 1 on */
extern int dword_703840[];              /* how many times each tile is still needed */
extern Mtx unk_528CA8[4], unk_528DA8[4];                /* by turn; the second for mirrored tiles */
extern float dword_528C98[];            /* degrees, by turn */
void  sub_9A7A0(TileNodes *file, Mtx *matrix, PlacedTile *tile);

typedef struct RoomBox { Vec3 least, most; } RoomBox;       /* one of the boxes of a Room */

/* gets the rooms of a tile that stands mirrored. When the tile is needed once more, everything that is changed here is copied, else the file itself is used.
   NONMATCHING: registers from the count of unk10 to the head of the loop over the rooms, 47 of 573 instructions; the size is right. The box is made in both arms, as in the matching
   sub_83F80; the compiler joins them. Constants, calls and jumps are the same. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (instruction limit, 2, 0 and 0 conclusive runs, none different) */
void sub_85030(BgFile *out, PlacedTile *tile, int unused, unsigned char model, unsigned char nodes)
{
    LoadFile *load = sub_631C0(byte_7844C0[model - 1]);
    LoadFile *second = sub_630C0(byte_7850C0[0][nodes - 1]);
    float turns[4];
    Mtx matrix;
    TileFile *file;
    int copy, i, count;

    dword_785000[tile->type] = second->data;
    file = load->data;
    if (dword_703840[model - 1] > 1) {
        copy = 1;
        dword_703840[model - 1]--;
    } else {
        copy = 0;
        dword_703840[model - 1]--;
    }
    turns[0] = 0.0f;
    turns[1] = 270.0f;
    turns[2] = 180.0f;
    turns[3] = 90.0f;
    out->heading = turns[tile->turn];
    out->pos.x = tile->pos.x;
    out->pos.y = tile->pos.y;
    out->pos.z = tile->pos.z;
    sub_1531D0(&matrix, &unk_528DA8[tile->turn]);
    matSetPosition(&matrix, tile->pos.x, tile->pos.y, tile->pos.z);
    out->mirrored = 1;
    out->textures = IN_FILE(file->textures, file);
    out->materials = IN_FILE(file->materials, file);
    if (copy) {
        Room *rooms = IN_FILE(file->rooms, file);
        int **portals = IN_FILE(file->portals, file);
        int count;
        for (count = 1; rooms[count].model; count++)
            ;
        out->rooms = memAlloc(ALIGN16((count + 1) * sizeof(Room)), 1);
        memcpy(out->rooms, rooms, (count + 1) * sizeof(Room));
        for (count = 1; portals[count]; count++)
            ;
        out->portals = memAlloc(ALIGN16((count + 1) * sizeof(int *)), 1);
        memcpy(out->portals, portals, (count + 1) * sizeof(int *));
        if (file->unk0C) {
            int *list = (int *)((char *)file + file->unk0C);
            out->numUnk10 = *list;
            out->unk10 = memAlloc(ALIGN16(out->numUnk10 * sizeof(struct Rec44)), 1);
            memcpy(out->unk10, list + 1, out->numUnk10 * sizeof(struct Rec44));
        } else {
            out->numUnk10 = 0;
            out->unk10 = 0;
        }
    } else {
        out->rooms = IN_FILE(file->rooms, file);
        out->portals = IN_FILE(file->portals, file);
        count = 0;
        if (file->unk0C) {
            int *list = (int *)((char *)file + file->unk0C);
            count = *list;
            out->unk10 = (struct Rec44 *)(list + 1);
        } else {
            out->unk10 = 0;
        }
        out->numUnk10 = count;
    }
    for (i = 0; i < out->numUnk10; i++) {
        struct Rec44 *p = &out->unk10[i];
        matTransformPoint(&matrix, (Vec3 *)&p->unk08[0]);
        matTransformPoint(&matrix, (Vec3 *)&p->unk08[3]);
        F32(p, 0x24) += dword_528C98[tile->turn];
        if (F32(p, 0x24) >= 360.0f)
            F32(p, 0x24) -= 360.0f;
    }
    out->unk50 = model - 1;
    out->numRooms = 0;
    out->unk38 = tile->unk20;
    out->unk40 = tile->unk24;
    out->unk3C = tile->unk28;
    out->unk48 = tile->unk18;
    out->unk4C = tile->unk1C;
    for (i = 1; out->rooms[i].model; i++) {
        if (copy) {
            out->rooms[i].model = IN_FILE((int)out->rooms[i].model, load->data);
            if (out->rooms[i].portals) {
                int *list = (int *)((char *)file + (int)out->rooms[i].portals);
                out->rooms[i].portals = memAlloc(ALIGN16((*list + 1) * sizeof(int)), 1);
                memcpy(out->rooms[i].portals, list, (*list + 1) * sizeof(int));
            }
            if (out->rooms[i].boxes) {
                out->rooms[i].boxes = memAlloc(16, 1);
                if (tile->unk178) {
                    Vec3 **boxes = out->rooms[i].boxes;
                    RoomBox *from = (RoomBox *)&out->rooms[i].least;
                    RoomBox *box = memAlloc(ALIGN16(sizeof(RoomBox)), 1);
                    boxes[0] = &box->least;
                    *box = *from;
                    sub_83A80(boxes[0], tile, &matrix);
                }
            }
        } else {
            out->rooms[i].model = IN_FILE((int)out->rooms[i].model, file);
            out->rooms[i].model->partTex = (ObjPartTex *)out->textures;
            out->rooms[i].model->materials = out->materials;
            sub_8DF60(out->rooms[i].model, (int *)file);
            if (out->rooms[i].portals)
                out->rooms[i].portals = (int *)((char *)file + (int)out->rooms[i].portals);
            if (out->rooms[i].boxes) {
                out->rooms[i].boxes = memAlloc(16, 1);
                if (tile->unk178) {
                    Vec3 **boxes = out->rooms[i].boxes;
                    RoomBox *from = (RoomBox *)&out->rooms[i].least;
                    RoomBox *box = memAlloc(ALIGN16(sizeof(RoomBox)), 1);
                    boxes[0] = &box->least;
                    *box = *from;
                    sub_83A80(boxes[0], tile, &matrix);
                }
            }
        }
        sub_83A80(&out->rooms[i].least, tile, &matrix);
        sub_83A80(&out->rooms[i].unk28, tile, &matrix);
        sub_83A80(&out->rooms[i].unk40, tile, &matrix);
        sub_83A80((Vec3 *)out->rooms[i].pad58, tile, &matrix);
        sub_83A80(&out->rooms[i].unk70, tile, &matrix);
        out->numRooms++;
    }
    out->numPortals = 0;
    for (i = 1; out->portals[i]; i++) {
        Portal *p;
        int k;
        if (copy) {
            Portal *from = IN_FILE((int)out->portals[i], file);
            out->portals[i] = memAlloc(ALIGN16((from->numCorners + 2) * sizeof(Vec3)), 1);
            memcpy(out->portals[i], from, (from->numCorners + 2) * sizeof(Vec3));
        } else {
            out->portals[i] = IN_FILE((int)out->portals[i], file);
        }
        out->numPortals++;
        p = (Portal *)out->portals[i];
        for (k = 0; k < p->numCorners; k++)
            matTransformPoint(&matrix, &p->corners[k]);
        SWAP_VEC(p->corners[1], p->corners[3])
        matRotateVec(&matrix, &p->normal);
    }
    out->numTextures = 0;
    for (i = 0; out->textures[i].tex >= 0; i++)
        out->numTextures++;
    out->numMaterials = 0;
    for (i = 0; out->materials[i].unk10 >= 0; i++)
        out->numMaterials++;
    if (dword_79094C != 102 && !copy) {
        for (i = 1; out->rooms[i].model; i++) {
            RoomModel *m = out->rooms[i].model;
            m->flags |= 0x300000;
        }
    }
    out->unk44 = tile->open;
    if (second->data)
        sub_9A7A0(second->data, &matrix, tile);
}

static __inline void placeBox(Vec3 *box, PlacedTile *tile)
{
    PLACE_BOX(box, tile)
}

/* the same for a tile that is not mirrored */
void sub_83F80(BgFile *out, PlacedTile *tile, int unused, unsigned char model, unsigned char nodes)
{
    LoadFile *load = sub_631C0(byte_7844C0[model - 1]);
    LoadFile *second = sub_630C0(byte_7850C0[0][nodes - 1]);
    float turns[4];
    Mtx matrix;
    TileFile *file;
    int copy, i;

    dword_785000[tile->type] = second->data;
    file = load->data;
    if (dword_703840[model - 1] > 1) {
        copy = 1;
        dword_703840[model - 1]--;
    } else {
        copy = 0;
        dword_703840[model - 1]--;
    }
    turns[0] = 0.0f;
    turns[1] = 270.0f;
    turns[2] = 180.0f;
    turns[3] = 90.0f;
    out->heading = turns[tile->turn];
    out->pos.x = tile->pos.x;
    out->pos.y = tile->pos.y;
    out->pos.z = tile->pos.z;
    sub_1531D0(&matrix, &unk_528CA8[tile->turn]);
    matSetPosition(&matrix, tile->pos.x, tile->pos.y, tile->pos.z);
    out->mirrored = 0;
    out->textures = IN_FILE(file->textures, file);
    out->materials = IN_FILE(file->materials, file);
    if (copy) {
        Room *rooms = IN_FILE(file->rooms, file);
        int **portals = IN_FILE(file->portals, file);
        int count;
        for (count = 1; rooms[count].model; count++)
            ;
        out->rooms = memAlloc(ALIGN16((count + 1) * sizeof(Room)), 1);
        memcpy(out->rooms, rooms, (count + 1) * sizeof(Room));
        for (count = 1; portals[count]; count++)
            ;
        out->portals = memAlloc(ALIGN16((count + 1) * sizeof(int *)), 1);
        memcpy(out->portals, portals, (count + 1) * sizeof(int *));
        if (file->unk0C) {
            int *list = (int *)((char *)file + file->unk0C);
            out->numUnk10 = *list;
            out->unk10 = memAlloc(ALIGN16(out->numUnk10 * sizeof(struct Rec44)), 1);
            memcpy(out->unk10, list + 1, out->numUnk10 * sizeof(struct Rec44));
        } else {
            out->numUnk10 = 0;
            out->unk10 = 0;
        }
    } else {
        out->rooms = IN_FILE(file->rooms, file);
        out->portals = IN_FILE(file->portals, file);
        if (file->unk0C) {
            int *list = (int *)((char *)file + file->unk0C);
            out->numUnk10 = *list;
            out->unk10 = (struct Rec44 *)(list + 1);
        } else {
            out->numUnk10 = 0;
            out->unk10 = 0;
        }
    }
    for (i = 0; i < out->numUnk10; i++) {
        struct Rec44 *p = &out->unk10[i];
        matTransformPoint(&matrix, (Vec3 *)&p->unk08[0]);
        matRotateVec(&matrix, (Vec3 *)&p->unk08[3]);
        F32(p, 0x24) += dword_528C98[tile->turn];
        if (F32(p, 0x24) >= 360.0f)
            F32(p, 0x24) -= 360.0f;
    }
    out->unk50 = model - 1;
    out->numRooms = 0;
    out->unk38 = tile->unk20;
    out->unk40 = tile->unk24;
    out->unk3C = tile->unk28;
    out->unk48 = tile->unk18;
    out->unk4C = tile->unk1C;
    for (i = 1; out->rooms[i].model; i++) {
        if (copy) {
            out->rooms[i].model = IN_FILE((int)out->rooms[i].model, load->data);
            out->rooms[i].model->partTex = (ObjPartTex *)out->textures;
            out->rooms[i].model->materials = out->materials;
            if (out->rooms[i].portals) {
                int *list = (int *)((char *)file + (int)out->rooms[i].portals);
                out->rooms[i].portals = memAlloc(ALIGN16((*list + 1) * sizeof(int)), 1);
                memcpy(out->rooms[i].portals, list, (*list + 1) * sizeof(int));
            }
            if (out->rooms[i].boxes) {
                out->rooms[i].boxes = memAlloc(16, 1);
                if (tile->unk178) {
                    Vec3 **boxes = out->rooms[i].boxes;
                    RoomBox *from = (RoomBox *)&out->rooms[i].least;
                    RoomBox *box = memAlloc(ALIGN16(sizeof(RoomBox)), 1);
                    boxes[0] = &box->least;
                    *box = *from;
                    placeBox(boxes[0], tile);
                }
            }
        } else {
            out->rooms[i].model = IN_FILE((int)out->rooms[i].model, file);
            out->rooms[i].model->partTex = (ObjPartTex *)out->textures;
            out->rooms[i].model->materials = out->materials;
            sub_8DF60(out->rooms[i].model, (int *)file);
            if (out->rooms[i].portals)
                out->rooms[i].portals = (int *)((char *)file + (int)out->rooms[i].portals);
            if (out->rooms[i].boxes) {
                out->rooms[i].boxes = memAlloc(16, 1);
                if (tile->unk178) {
                    Vec3 **boxes = out->rooms[i].boxes;
                    RoomBox *from = (RoomBox *)&out->rooms[i].least;
                    RoomBox *box = memAlloc(ALIGN16(sizeof(RoomBox)), 1);
                    boxes[0] = &box->least;
                    *box = *from;
                    placeBox(boxes[0], tile);
                }
            }
        }
        placeBox(&out->rooms[i].least, tile);
        placeBox(&out->rooms[i].unk28, tile);
        placeBox(&out->rooms[i].unk40, tile);
        placeBox((Vec3 *)out->rooms[i].pad58, tile);
        placeBox(&out->rooms[i].unk70, tile);
        out->numRooms++;
    }
    out->numPortals = 0;
    for (i = 1; out->portals[i]; i++) {
        Portal *p;
        int k;
        if (copy) {
            Portal *from = IN_FILE((int)out->portals[i], file);
            out->portals[i] = memAlloc(ALIGN16((from->numCorners + 2) * sizeof(Vec3)), 1);
            memcpy(out->portals[i], from, (from->numCorners + 2) * sizeof(Vec3));
        } else {
            out->portals[i] = IN_FILE((int)out->portals[i], file);
        }
        out->numPortals++;
        p = (Portal *)out->portals[i];
        for (k = 0; k < p->numCorners; k++)
            matTransformPoint(&matrix, &p->corners[k]);
        matRotateVec(&matrix, &p->normal);
    }
    out->numTextures = 0;
    for (i = 0; out->textures[i].tex >= 0; i++)
        out->numTextures++;
    out->numMaterials = 0;
    for (i = 0; out->materials[i].unk10 >= 0; i++)
        out->numMaterials++;
    if (dword_79094C != 102 && !copy) {
        for (i = 1; out->rooms[i].model; i++) {
            RoomModel *m = out->rooms[i].model;
            m->flags |= 0x300000;
        }
    }
    out->unk44 = tile->open;
    if (second->data)
        sub_9A7A0(second->data, &matrix, tile);
}

void  sub_9A0F0(int count);

/* is this the first of the tiles that has this file? Only the first one brings its textures */
static __inline int isFirstOfFile(BgFile *files, int i)
{
    int k;

    for (k = 0; k < i; k++)
        if (files[k].unk50 == files[i].unk50)
            return 0;
    return 1;
}

/* takes a portal out of the lists of all rooms */
#define REMOVE_PORTAL(portal) \
    for (r = 0; r < g_numRooms; r++) { \
        int *list = g_rooms[r + 1].portals; \
        int count = list[0]; \
        for (k = 0; k < count; k++) { \
            if (list[k + 1] == (portal)) { \
                int m; \
                for (m = k; m < count - 1; m++) \
                    list[m + 1] = list[m + 2]; \
                list[0] = count - 1; \
                there[portal] = 0; \
                break; \
            } \
        } \
    }

static __inline void vecBetween(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

/* does the portal lead from one of the two rooms to the other? That the original has a function for this test is a guess: another test of sub_8A780 as a function gives the same code */
static __inline int joinsRooms(Portal *p, int a, int b)
{
    return a == p->room && b == p->unk04 || a == p->unk04 && b == p->room;
}

#define DIFFERS(a, b) ((b) - 0.001f > (a) || (a) > (b) + 0.001f)
#define MAX_TILE_PORTALS 4096

/* puts the rooms of an edited map together: each tile brings a file with rooms and portals. Then the portals of neighbouring tiles are joined where they meet, those that lead nowhere go, and several
   between the same two rooms become one.
   That the vectors of the joining are float[3] is a lead from the symbols of TimeSplitters 2, another game of the same engine; the original's frame does not tell it from Vec3.
   NONMATCHING: 2 of 1,411 instructions differ, and two fillers: which factor of normal.y * inv is loaded first (8b8f2). Constants, calls and conditions
   are the same. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (12% executed, 1,078 runs the same, none different, 2 at the instruction limit);
   10 runs with a made-up map file, 96% executed: the same (evidence, no verdict) */
void sub_8A780(void)
{
    BgFile *files = 0;
    int textures = 0, materials = 0, numTiles = -1, tileSet = -1;
    char there[MAX_TILE_PORTALS];           /* portals that are still used; only the first half is set (a mistake?) */
    int same[24];
    PlacedTile place;
    char *data;
    int i, j, k, r, done, n, spare, room;

    memset(dword_703460, 0, 200 * sizeof(int));
    memset(dword_703140, 0, 200 * sizeof(int));
    memset(dword_708138, 0, 200 * sizeof(int));
    data = (char *)g_mapData + 8;
    g_numRooms = 0;
    dword_7B9754 = 0;
    dword_7B9788 = 0;
    dword_7B9758 = 0;
    while (data < (char *)g_mapData + MAP_FILE_SIZE) {
        MapChunk *chunk = (MapChunk *)data;

        data += sizeof(MapChunk);
        if (chunk->tag == MAP_CHUNK_END)
            break;
        switch (chunk->tag) {
        case MAP_CHUNK_TILES: {
            char *at = data;

            files = memAlloc(ALIGN16(numTiles * sizeof(BgFile)), 0);
            for (i = 0; i < numTiles; i++) {
                SavedTile *tile = (SavedTile *)at;
                TileShape *shape = &dword_529510[tile->type];
                int numItems = tile->numItems;
                int mirrored = shape->flags & 1;
                int x, y, z;

                place.type = tile->type;
                place.unk178 = tile->unk23;
                z = tile->z;
                y = tile->y;
                x = tile->x;
                switch (tile->rot) {
                case 0:
                    if (mirrored)
                        x += shape->width;
                    break;
                case 1:
                    if (mirrored) {
                        x += shape->depth;
                        y += shape->width;
                    } else {
                        x += shape->depth;
                    }
                    break;
                case 2:
                    if (mirrored) {
                        y += shape->depth;
                    } else {
                        x += shape->width;
                        y += shape->depth;
                    }
                    break;
                case 3:
                    if (!mirrored)
                        y += shape->width;
                    break;
                }
                place.pos.x = (float)x * 6.0f;
                place.pos.y = (float)z * 5.0f;
                place.pos.z = (float)y * 6.0f;
                place.turn = tile->rot;
                place.open = tile->open;
                place.unk18 = tile->colour[0];
                place.unk1C = tile->colour[1];
                place.unk20 = tile->unk22;
                place.unk24 = tile->unk14;
                place.unk28 = tile->unk18;
                place.numPairs = tile->numLinks;
                place.numBlocked = 0;
                place.numTaken = 0;
                for (j = 0; j < place.numPairs; j++) {
                    place.pairs[j].a = tile->links[j].unk00;
                    place.pairs[j].b = tile->links[j].unk02;
                    place.pairs[j].flags = (unsigned char)tile->links[j].unk04;
                }
                at += (sub_333700(tile->type) + sub_2FDF50(tile->type)) * 8 + 40;
                for (j = 0; j < numItems; j++) {
                    SavedItem *item = (SavedItem *)at;

                    at += (item->numNodes * 4 + 27) & ~3;
                    if (sub_2F7830(item->type)) {
                        for (k = 0; k < item->numNodes; k++)
                            place.taken[place.numTaken + k] = (unsigned short)item->node[k];
                        place.numTaken += item->numNodes;
                    } else {
                        for (k = 0; k < item->numNodes; k++)
                            place.blocked[place.numBlocked + k] = (unsigned short)item->node[k];
                        place.numBlocked += item->numNodes;
                    }
                }
                if (mirrored)
                    sub_85030(&files[i], &place, tileSet + 1, shape->unk10, shape->unk11);
                else
                    sub_83F80(&files[i], &place, tileSet + 1, shape->unk10, shape->unk11);
            }
            break;
        }
        case MAP_CHUNK_HEADER: {
            MapHeader *header = (MapHeader *)data;

            tileSet = header->tileSet;
            numTiles = header->numTiles;
            header->name[31] = 0;
            sub_9A0F0(numTiles * 16);
            break;
        }
        }
        data += chunk->size;
    }

    for (i = 0; i < numTiles; i++) {
        files[i].firstRoom = g_numRooms;
        g_numRooms += files[i].numRooms;
        files[i].base = dword_7B9754;
        dword_7B9754 += files[i].numPortals;
        if (isFirstOfFile(files, i)) {
            files[i].firstTexture = textures;
            files[i].firstMaterial = materials;
            textures += files[i].numTextures;
            materials += files[i].numMaterials;
        }
        dword_7B9788 += files[i].numUnk10;
    }
    g_rooms = memAlloc(ALIGN16((g_numRooms + 1) * sizeof(Room)), 1);
    dword_70878C = memAlloc(ALIGN16((dword_7B9754 + 1) * sizeof(Portal *)), 1);
    dword_708780 = memAlloc(ALIGN16((textures + 1) * sizeof(TexRef)), 1);
    dword_708784 = memAlloc(ALIGN16((materials + 1) * sizeof(Material)), 1);
    for (i = 0; i < numTiles; i++) {
        BgFile *f = &files[i];

        sub_85710(f);
        sub_85830(f);
        if (isFirstOfFile(files, i))
            sub_85880(f);
    }
    /* from the last one down: the unused first entry of each covers the end of the one before */
    for (i = numTiles - 1; i >= 0; i--) {
        memcpy(&g_rooms[files[i].firstRoom], files[i].rooms, (files[i].numRooms + 1) * sizeof(Room));
        memcpy(&dword_70878C[files[i].base], files[i].portals, (files[i].numPortals + 1) * sizeof(Portal *));
    }
    for (i = 0; i < numTiles; i++) {
        if (isFirstOfFile(files, i)) {
            memcpy(&dword_708780[files[i].firstTexture], files[i].textures, (files[i].numTextures + 1) * sizeof(TexRef));
            memcpy(&dword_708784[files[i].firstMaterial], files[i].materials, (files[i].numMaterials + 1) * sizeof(Material));
        }
    }

    for (i = 0; i < dword_7B9754 - 1; i++) {
        Portal *p = dword_70878C[i + 1];
        if (p->room == p->unk04)
            p->room = -1;
    }
    memset(there, 1, 2048);
    do {
        done = 1;
        for (i = 0; i < dword_7B9754 - 1; i++) {
            Portal *p = dword_70878C[i + 1];

            if (p->room < 0 || p->unk04 < 0) {
                for (j = i + 1; j < dword_7B9754; j++) {
                    Portal *q = dword_70878C[j + 1];

                    if (q->room < 0 || q->unk04 < 0) {
                        float facing = p->normal.x * q->normal.x + p->normal.y * q->normal.y + p->normal.z * q->normal.z;

                        if (facing < -0.999f || facing > 0.001f) {
                            float centre[3] = { 0.0f, 0.0f, 0.0f };
                            float least[3] = { 3.4028235e38f, 3.4028235e38f, 3.4028235e38f };
                            float most[3] = { -3.4028235e38f, -3.4028235e38f, -3.4028235e38f };
                            float centre2[3] = { 0.0f, 0.0f, 0.0f };
                            float least2[3] = { 3.4028235e38f, 3.4028235e38f, 3.4028235e38f };
                            float most2[3] = { -3.4028235e38f, -3.4028235e38f, -3.4028235e38f };
                            float apart[3], apartLeast[3], apartMost[3];
                            float part;

                            for (k = 0; k < p->numCorners; k++) {
                                centre[0] += p->corners[k].x;
                                centre[1] += p->corners[k].y;
                                centre[2] += p->corners[k].z;
                                if (p->corners[k].x > most[0])
                                    most[0] = p->corners[k].x;
                                if (p->corners[k].y > most[1])
                                    most[1] = p->corners[k].y;
                                if (p->corners[k].z > most[2])
                                    most[2] = p->corners[k].z;
                                if (p->corners[k].x < least[0])
                                    least[0] = p->corners[k].x;
                                if (p->corners[k].y < least[1])
                                    least[1] = p->corners[k].y;
                                if (p->corners[k].z < least[2])
                                    least[2] = p->corners[k].z;
                            }
                            part = 1.0f / (float)p->numCorners;
                            centre[0] *= part;
                            centre[1] *= part;
                            centre[2] *= part;
                            for (k = 0; k < q->numCorners; k++) {
                                centre2[0] += q->corners[k].x;
                                centre2[1] += q->corners[k].y;
                                centre2[2] += q->corners[k].z;
                                if (q->corners[k].x > most2[0])
                                    most2[0] = q->corners[k].x;
                                if (q->corners[k].y > most2[1])
                                    most2[1] = q->corners[k].y;
                                if (q->corners[k].z > most2[2])
                                    most2[2] = q->corners[k].z;
                                if (q->corners[k].x < least2[0])
                                    least2[0] = q->corners[k].x;
                                if (q->corners[k].y < least2[1])
                                    least2[1] = q->corners[k].y;
                                if (q->corners[k].z < least2[2])
                                    least2[2] = q->corners[k].z;
                            }
                            part = 1.0f / (float)q->numCorners;
                            centre2[0] *= part;
                            centre2[1] *= part;
                            centre2[2] *= part;
                            apart[0] = centre2[0] - centre[0];
                            apart[1] = centre2[1] - centre[1];
                            apart[2] = centre2[2] - centre[2];
                            apartLeast[0] = least2[0] - least[0];
                            apartLeast[1] = least2[1] - least[1];
                            apartLeast[2] = least2[2] - least[2];
                            apartMost[0] = most2[0] - most[0];
                            apartMost[1] = most2[1] - most[1];
                            apartMost[2] = most2[2] - most[2];
                            if (apart[0] * apart[0] + apart[1] * apart[1] + apart[2] * apart[2] <= 0.2501f
                                && apartLeast[0] * apartLeast[0] + apartLeast[1] * apartLeast[1] + apartLeast[2] * apartLeast[2] <= 0.2501f
                                && apartMost[0] * apartMost[0] + apartMost[1] * apartMost[1] + apartMost[2] * apartMost[2] <= 1.2501f) {
                                int room, room2;
                                int keep, drop;
                                Vec3 size, size2;

                                if (p->room < 0)
                                    room = p->unk04;
                                else
                                    room = p->room;
                                if (q->room >= 0)
                                    room2 = q->room;
                                else
                                    room2 = q->unk04;
                                vecBetween(&size, (Vec3 *)most, (Vec3 *)least);
                                vecBetween(&size2, (Vec3 *)most2, (Vec3 *)least2);
                                /* the larger one of the two stays */
                                if (size.x * size.x + size.y * size.y + size.z * size.z
                                    > size2.x * size2.x + size2.y * size2.y + size2.z * size2.z) {
                                    keep = i + 1;
                                    drop = j + 1;
                                } else {
                                    keep = j + 1;
                                    drop = i + 1;
                                }
                                there[drop] = 0;
                                if (p->room < 0)
                                    p->room = room2;
                                else
                                    p->unk04 = room2;
                                if (q->room < 0)
                                    q->room = room;
                                else
                                    q->unk04 = room;
                                for (r = 0; r < g_numRooms; r++) {
                                    int *list = g_rooms[r + 1].portals;
                                    int count = list[0];

                                    for (k = 0; k < count; k++)
                                        if (list[k + 1] == drop)
                                            list[k + 1] = keep;
                                }
                                done = 0;
                            }
                        }
                    }
                }
            }
        }
    } while (!done);

    /* those with a room on one side only */
    for (i = 0; i < dword_7B9754; i++) {
        Portal *p = dword_70878C[i + 1];

        if (p->room < 0 || p->unk04 < 0)
            REMOVE_PORTAL(i + 1)
    }

    /* upright ones with four corners between the same two rooms: the first one takes the size of all */
    for (n = 0; n < dword_7B9754 - 1; n++) {
        Portal *p = dword_70878C[n + 1];

        if (!(p->normal.y > 0.9f) && !(p->normal.y < -0.9f) && p->numCorners == 4) {
            if (p->room >= 0 && p->unk04 >= 0 && there[n + 1]) {
                int room = p->room, other = p->unk04;
                int count;

                same[0] = n + 1;
                count = 1;
                for (j = n + 1; j < dword_7B9754; j++) {
                    Portal *q = dword_70878C[j + 1];

                    if (q->room >= 0 && q->unk04 >= 0 && there[j + 1] && joinsRooms(q, room, other)) {
                        same[count++] = j + 1;
                        if (count == 24)
                            break;
                    }
                }
                if (count > 1) {
                    Vec3 most, least, up, across, old;
                    float square;

                    most.x = most.y = most.z = -3.4028235e38f;
                    least.x = least.y = least.z = 3.4028235e38f;

                    for (j = 0; j < count; j++) {
                        Portal *q = dword_70878C[same[j]];

                        for (k = 0; k < q->numCorners; k++) {
                            if (q->corners[k].x > most.x)
                                most.x = q->corners[k].x;
                            if (q->corners[k].y > most.y)
                                most.y = q->corners[k].y;
                            if (q->corners[k].z > most.z)
                                most.z = q->corners[k].z;
                            if (q->corners[k].x < least.x)
                                least.x = q->corners[k].x;
                            if (q->corners[k].y < least.y)
                                least.y = q->corners[k].y;
                            if (q->corners[k].z < least.z)
                                least.z = q->corners[k].z;
                        }
                    }
                    p = dword_70878C[same[0]];
                    p->corners[0].x = most.x;
                    p->corners[0].y = most.y;
                    p->corners[0].z = most.z;
                    p->corners[1].x = most.x;
                    p->corners[1].y = least.y;
                    p->corners[1].z = most.z;
                    p->corners[2].x = least.x;
                    p->corners[2].y = least.y;
                    p->corners[2].z = least.z;
                    p->corners[3].x = least.x;
                    p->corners[3].y = most.y;
                    p->corners[3].z = least.z;
                    up.x = p->corners[0].x - p->corners[1].x;
                    up.y = p->corners[0].y - p->corners[1].y;
                    up.z = p->corners[0].z - p->corners[1].z;
                    across.x = p->corners[1].x - p->corners[2].x;
                    across.y = p->corners[1].y - p->corners[2].y;
                    across.z = p->corners[1].z - p->corners[2].z;
                    old.x = p->normal.x;
                    old.y = p->normal.y;
                    old.z = p->normal.z;
                    p->normal.x = up.y * across.z - up.z * across.y;
                    p->normal.y = up.z * across.x - up.x * across.z;
                    p->normal.z = up.x * across.y - up.y * across.x;
                    square = p->normal.x * p->normal.x + p->normal.y * p->normal.y + p->normal.z * p->normal.z;
                    if (square > 0.0000001f) {
                        float inv = divSqrt(1.0f, square);
                        p->normal.x = inv * p->normal.x;
                        p->normal.y = inv * p->normal.y;
                        p->normal.z = inv * p->normal.z;
                    }
                    /* it faces the other way now: the rooms change places */
                    if (DIFFERS(p->normal.x, old.x) || DIFFERS(p->normal.y, old.y) || DIFFERS(p->normal.z, old.z)) {
                        int swap = p->room;
                        p->room = p->unk04;
                        p->unk04 = swap;
                    }
                    for (spare = 1; spare < count; spare++)
                        REMOVE_PORTAL(same[spare])
                }
            }
        }
    }

    g_roomVisible = memAlloc(224, 1);
    dword_70383C = memAlloc(ALIGN16((g_numRooms + 1) * sizeof(int)), 1);
    dword_708778 = memAlloc(ALIGN16((dword_7B9754 + 1) * sizeof(RoomLink)), 1);
    sub_895F0();
    g_roomObjs = memAlloc(ALIGN16((g_numRooms + 1) * sizeof(Prop *)), 1);
    dword_7AC87C = memAlloc(ALIGN16(g_numRooms * sizeof(RoomInfo)), 1);
    for (i = 0; i < numTiles; i++) {
        for (room = files[i].firstRoom; room < files[i].firstRoom + files[i].numRooms; room++) {
            RoomInfo *info = &dword_7AC87C[room];

            info->unk14 = files[i].unk48;
            info->unk18 = files[i].unk4C;
            info->unk0C = 0x01010101;
            info->unk10 = -1;
            if (!files[i].unk38) {
                info->type = 0;
                info->unk04 = 0.5f;
                info->unk08 = 1.0f;
            } else {
                info->unk04 = files[i].unk3C;
                info->unk08 = files[i].unk40;
                switch (files[i].unk38) {
                case 1:
                    info->type = 3;
                    info->unk08 = 0.7f;
                    break;
                case 2:
                    info->type = 2;
                    break;
                case 3:
                    info->type = 1;
                    break;
                default:
                    info->type = 0;
                    info->unk04 = 0.5f;
                    info->unk08 = 1.0f;
                    info->unk18 = info->unk14;
                    break;
                }
            }
        }
    }
    if (files)
        memFree(files);
}

/* the part of the screen in which a prop can be seen: that of the rooms it touches, cut to the camera in use */
void sub_862C0(Prop *prop)
{
    int i;

    if (prop->roomNum > 0 && prop->roomNum <= 200) {
        prop->unk118[0] = 1000.0f;
        prop->unk118[1] = 1000.0f;
        prop->unk118[2] = -1.0f;
        prop->unk118[3] = -1.0f;
        for (i = 0; i < prop->numRooms; i++) {
            struct RoomSeen *info = &dword_7B0CC0->roomInfo[prop->rooms[i]];

            if (info->distance >= 0) {
                if (prop->unk118[0] > info->x0)
                    prop->unk118[0] = (float)info->x0;
                if (prop->unk118[1] > info->y0)
                    prop->unk118[1] = (float)info->y0;
                if (prop->unk118[2] < info->x1)
                    prop->unk118[2] = (float)info->x1;
                if (prop->unk118[3] < info->y1)
                    prop->unk118[3] = (float)info->y1;
            }
        }
        if (prop->unk118[0] < dword_7E71C8->x0)
            prop->unk118[0] = (float)dword_7E71C8->x0;
        if (prop->unk118[1] < dword_7E71C8->y0)
            prop->unk118[1] = (float)dword_7E71C8->y0;
        if (prop->unk118[2] > dword_7E71C8->x1)
            prop->unk118[2] = (float)dword_7E71C8->x1;
        if (prop->unk118[3] > dword_7E71C8->y1)
            prop->unk118[3] = (float)dword_7E71C8->y1;
    } else {
        prop->unk118[0] = (float)dword_7E71C8->x0;
        prop->unk118[1] = (float)dword_7E71C8->y0;
        prop->unk118[2] = (float)dword_7E71C8->x1;
        prop->unk118[3] = (float)dword_7E71C8->y1;
    }
}

int   sub_949C0(ModelSurface *surface);

/* the file of a block of rooms. The vertices of all its rooms are in one buffer */
typedef struct RoomBlockFile {
    int   textures;             /* 0x00 offset of a list of TexRef, 0 = none */
    int   numRooms;             /* 0x04 */
    int   vertices[3];          /* 0x08 a D3DVertexBuffer: Common, Data, Lock */
    struct { int model, room; } rooms[1];                   /* 0x14 the model as an offset */
} RoomBlockFile;

/* a block has been read: its textures, vertices and rooms come into use */
void sub_89DE0(void *block, int size)
{
    RoomBlockFile *file = block;
    int count = file->numRooms;
    TexRef *textures = file->textures ? (TexRef *)((char *)file + file->textures) : 0;
    unsigned short first = 0;
    int data, i, j, k, n;

    __wbinvd();
    data = file->vertices[1] ? (int)file + file->vertices[1] : 0;
    file->vertices[0] = 1;
    file->vertices[1] = data & 0x7FFFFFFF;
    file->vertices[2] = 0;
    sub_19260((int)file->vertices);
    if (textures) {
        texRefsFixup(textures, file);
        for (i = 0; textures[i].tex != -1; i++) {
            if (textures[i].tex != 0x40000000)
                sub_18A30((void *)textures[i].tex, &textures[i], &textures[i].tex);
            else
                textures[i] = dword_708780[i];
        }
    }
    for (i = 0; i < count; i++) {
        int room = file->rooms[i].room;
        RoomModel *from = file->rooms[i].model ? (RoomModel *)((char *)file + file->rooms[i].model) : 0;
        RoomModel *model = g_rooms[room].model;
        RoomMesh *to, *meshes;

        g_rooms[room].flags &= ~0x40;
        g_roomObjs[room]->flags |= 1;
        sub_8DF60(from, (int *)file);
        model->flags = from->flags;
        meshes = modelMeshes(from);
        to = modelMeshes(model);
        for (n = 0; n < model->numParts; n++) {
            RoomMesh *mesh = &to[n], *read = &meshes[n];
            for (j = 0; j < 3; j++) {
                ModelSurface *surface;
                SurfaceIndices *list;
                int vertices;

                mesh->unk60[j] = read->unk60[j];
                mesh->unk00[j][0] = read->unk00[j][0];
                mesh->unk00[j][1] = read->unk00[j][1];
                mesh->unk00[j][2] = read->unk00[j][2];
                mesh->unk00[j][4] = read->unk00[j][4];
                mesh->unk00[j][3] = read->unk00[j][3];
                mesh->unkBC[j] = read->unkBC[j];
                vertices = sub_949C0(mesh->unk60[j]);
                surface = mesh->unk60[j];
                list = mesh->unkBC[j];
                if (surface) {
                    for (; surface->last >= 0; surface++, list++) {
                        unsigned short *index = list->index;

                        for (k = 0; k < list->count; k++)
                            index[k] += first;
                    }
                }
                first += vertices;
            }
            mesh->box = read->box;
        }
        if (textures)
            model->partTex = (ObjPartTex *)textures;
        model->flags |= 0x200000;
        sub_89280(room);
        sub_A6530(g_roomObjs[room]);
    }
}

void sub_637E0(int id, int arg, int *out);

void sub_17600(int a, int b);

/* the file of a level that has one: its textures and materials */
void sub_85B80(void)
{
    char name[64];
    int *data;
    int  i;

    if (dword_79094C == 100 || dword_79094C == 101 || dword_79094C == 102 || dword_79094C == 103 || dword_79094C == 104 || dword_79094C == 105
        || dword_79094C == 107 || dword_79094C == 106)
        return;
    sprintf(name, "assets/ts/models/level%d/level%d/xbox/output/level%d.xbr", dword_79094C, dword_79094C, dword_79094C);
    data = sub_630C0(name)->data;
    if (data[7])
        g_bgStreaming = 1;
    dword_708780 = data[0] ? (TexRef *)((char *)data + data[0]) : 0;
    dword_708784 = data[10] ? (Material *)((char *)data + data[10]) : 0;
    sub_8DD10(dword_708784, data, dword_708780);
    if (dword_708780) {
        texRefsFixup(dword_708780, data);
        for (i = 0; dword_708780[i].tex != -1; i++) {
            TexRef *ref = &dword_708780[i];

            if (ref->tex != 0x40000000 && (ref->flags & 0x200000)) {
                if (ref->flags & 0x10000000)
                    sub_18A30((void *)ref->tex, ref, &ref->tex);
                else
                    sub_637E0(ref->tex, (int)ref, &ref->tex);
            }
        }
    }
    sub_17600(data[5], data[6]);
}

static __inline int viewHasRoom(PlayerView *view, int room)
{
    int i;

    for (i = 0; i < view->numRooms2; i++)
        if (view->rooms[i] == room)
            return 1;
    return 0;
}

/* how each view sees the rooms: PlayerView.rooms from the farthest to the nearest, then those that touch its room */
void sub_897D0(void)
{
    int near[30];
    int i, k, room;

    if (!dword_70877C) {
        dword_70877C = 1;
        return;
    }
    for (i = 0; i < g_numViews; i++) {
        PlayerView *view = &g_views[i];
        int distance, count;

        if (view->flags & 0x20) {
            view->numRooms2 = 0;
            view->numRooms = 0;
            if (view->maxDistance >= 80)
                view->maxDistance = 79;
            for (distance = 0; distance <= view->maxDistance; distance++)
                byte_702DB0[distance] = 0;
            for (room = 1; room < g_numRooms + 1; room++) {
                distance = view->roomInfo[room].distance;
                if (distance >= 0 && distance < 80) {
                    int n = byte_702DB0[distance]++;

                    byte_7042B8[distance][n] = room;
                }
            }
            for (distance = view->maxDistance; distance >= 0; distance--) {
                count = byte_702DB0[distance];
                for (k = 0; k < count; k++) {
                    room = byte_7042B8[distance][k];
                    if (view->roomInfo[room].x1 >= 0 && view->roomInfo[room].x0 < dword_4E8CF0 && view->roomInfo[room].x1 > view->roomInfo[room].x0)
                        view->rooms[view->numRooms2++] = room;
                }
            }
            view->numRooms = view->numRooms2;
            if (view->room != 213) {
                count = sub_87720(view->room, near, 30);
                for (k = 0; k < count; k++) {


                    if (!viewHasRoom(view, near[k]) && view->numRooms2 < 213) {
                        view->rooms[view->numRooms2] = near[k];
                        view->numRooms2++;
                    }
                }
            }
        }
    }
}

extern int dword_703780[45];            /* the same for the path nodes of the tiles */
extern char byte_704278[];
void  sub_639E0(char *name, void *data), sub_63A40(char *name, void *data);

/* Asks for the file of the level, or for those of the tiles of a map: how often each is needed is counted first.
   data and chunk weigh the same for their two stack places: how many names the headers declare decides between them, as in sub_240590 */
void sub_85920(void)
{
    if (dword_79094C == 100) {
        char *data = (char *)g_mapData + 8;
        int   numTiles = 0, tileSet = 0;
        int   i, k;

        if (sub_3C230(byte_4766D8))
            return;
        memset(dword_703840, 0, 45 * sizeof(int));
        memset(dword_703780, 0, 45 * sizeof(int));
        memset(dword_785000, 0, 45 * sizeof(int));
        while (data < (char *)g_mapData + MAP_FILE_SIZE) {
            MapChunk *chunk = (MapChunk *)data;

            data += sizeof(MapChunk);
            if (chunk->tag == MAP_CHUNK_END)
                break;
            switch (chunk->tag) {
            case MAP_CHUNK_TILES: {
                char *at = data;

                for (i = 0; i < numTiles; i++) {
                    SavedTile *tile = (SavedTile *)at;
                    TileShape *shape = &dword_529510[tile->type];
                    int numItems = tile->numItems;

                    dword_703840[shape->unk10 - 1]++;
                    dword_703780[shape->unk11 - 1]++;
                    at += (sub_333700(tile->type) + sub_2FDF50(tile->type)) * 8 + 40;
                    for (k = 0; k < numItems; k++)
                        at += (((SavedItem *)at)->numNodes * 4 + 27) & ~3;
                }
                break;
            }
            case MAP_CHUNK_HEADER: {
                MapHeader *header = (MapHeader *)data;

                tileSet = header->tileSet;
                numTiles = header->numTiles;
                break;
            }
            }
            data += chunk->size;
        }
        for (i = 0; i < 45; i++) {
            if (dword_703840[i]) {
                strcpy(byte_7844C0[i], strFormat("tileset%d/tile%d_%d", tileSet + 1, tileSet + 1, i + 1));
                sub_63A40(byte_7844C0[i], 0);
            }
            if (dword_703780[i]) {
                char *name = strFormat("pad/data/tile%d_%d.raw", tileSet + 1, i + 1);

                if (pakFileSize(name) <= 0)
                    name = strFormat("pad/data/tile%d_%d.raw", 1, i + 1);
                strcpy(byte_7850C0[0][i], name);
                sub_639E0(byte_7850C0[0][i], 0);
            }
        }
    } else {
        sprintf(byte_704278, "assets/ts/models/level%d/level%d/xbox/output/level%d.xbr", dword_79094C, dword_79094C, dword_79094C);
        sub_639E0(byte_704278, 0);
    }
}
