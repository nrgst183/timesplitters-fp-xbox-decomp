/* flags: /Ob1 */
/* /Ob1: 0x187580 calls sub_185E80, which /O2 alone would inline; 0x186990 has sub_1844B0 once inlined and once called */
/* A liquid on the floor that burns: trails of nodes, spots that belong to a source, and the flames that run along the trails.
   Fixed pools, allocated at level start. What it is in the game is a guess. */
#include <math.h>
#include <float.h>
#include "system.h"
#include "menu.h"
#include "game.h"
#include "level.h"
#include "actors.h"
#include "rooms.h"
#include "sound.h"
#include "maths.h"
#include "effects.h"
#include "weapons.h"
#include "curves.h"
#include "spawn.h"
#include "draw.h"
#include "screen.h"
#include "cpu.h"
#include "drawcalls.h"
#include "nearby.h"
#include "texture.h"
#include "hits.h"
#include "vertexPut.h"


#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define RANDOM() (syncRand() * 2.3283064e-10f)

typedef struct PoolGroup {      /* 24 bytes, 30 of them */
    short id;               /* -1 = free */
    short active;           /* 0x02 */
    short life;             /* 0x04 ticks left after the last node is gone */
    short count;            /* 0x06 nodes */
    short firstNode;        /* 0x08 */
    short lastNode;         /* 0x0A */
    float unk0C;            /* 0x0C kept at 1 or less */
    struct PoolGroup *prev;     /* 0x10 */
    struct PoolGroup *next;     /* 0x14 */
} PoolGroup;

typedef struct Node {       /* 48 bytes, 200 of them */
    Vec3  pos;
    char  pad0C[0xC];
    float unk18;            /* 0x18 0 to 1 */
    short cellY, cellX;     /* 0x1C, 0x1E */
    short state;            /* 0x20 -1 = free, 0 and 4 not lit, 1 */
    short group;            /* 0x22 -1 = none */
    char  burnt;            /* 0x24 1: a flame has been here */
    char  unk25;            /* 0x25 the one before it is gone */
    short prevInGroup;      /* 0x26 */
    short nextInGroup;      /* 0x28 */
    short nextInCell;       /* 0x2A */
    short prevInCell;       /* 0x2C */
    short unk2E;
} Node;

typedef struct Flame {      /* 128 bytes, 20 of them */
    float length;           /* 0x00 from this node to the next */
    float dist;             /* 0x04 done of it */
    float speed;            /* 0x08 > 0: towards the nodes before */
    float time;             /* 0x0C */
    short node;             /* 0x10 -1 = none */
    int   count;            /* 0x14 places so far */
    Vec3  place[8];         /* 0x18 the last ones, by count & 7 */
    int   unk78;
    struct Flame *next;     /* 0x7C */
} Flame;

typedef struct PoolSlot {       /* 56 bytes, 100 of them */
    Vec3  pos;
    Vec3  normal;           /* 0x0C */
    float unk18;            /* 0x18 */
    short cellX, cellZ;     /* 0x1C */
    short id;               /* 0x20, -1 = free */
    short unk22;            /* 0x22 ticks (guess) */
    short unk24;            /* 0x24 ticks */
    short age;              /* 0x26 ticks */
    float unk28;            /* 0x28 */
    float angle;            /* 0x2C */
    float turn;             /* 0x30 a second */
    float size;             /* 0x34 */
} PoolSlot;

typedef struct SlotOwner {  /* 104 bytes, 20 of them */
    int   used;             /* 0x00 number of slots held */
    int   max;              /* 0x04 */
    int   kind;             /* 0x08 index into dword_4E89B8 */
    int   unk0C, room;      /* 0x10 */
    int   flags;            /* 0x14 4 keeps its slots, 8 may take its own again, 0x10 of the same kind, 0x20 of another */
    float unk18;            /* 0x18 radius for sub_1839D0 */
    float min[3], max2[3];  /* 0x1C box round its slots */
    char  drawn, unk35;     /* 0x34 */
    unsigned short unk36;   /* 0x36 */
    int   rooms[10];        /* 0x38 that the box touches */
    int   numRooms;         /* 0x60 */
    unsigned int prop;      /* 0x64 id, 0 = free */
} SlotOwner;

typedef struct SlotDef {    /* 88 bytes, kinds of slots */
    int   flags;            /* 0x00 1, 2, 0x400 */
    float unk04;
    float life;             /* 0x08 seconds */
    float unk0C, unk10, unk14, unk18;
    int   unk1C;
    int   texture;          /* 0x20 id for texGetId */
    unsigned char colour[4];
    unsigned char alpha;    /* 0x28 */
    unsigned char unk29;    /* 0x29 */
    unsigned char unk2A;
    unsigned char smoke;    /* 0x2B alpha of the smoke (guess) */
    float unk2C;            /* 0x2C */
    float radius;           /* 0x30 */
    float unk34;
    float size;             /* 0x38 */
    Vec3  min, max;         /* 0x3C limits when flags & 2 */
    float unk54;            /* 0x54 seconds */
} SlotDef;

static PoolGroup *dword_74C6F8, *dword_74C700;
static Node      *dword_74C714;
static PoolSlot  *dword_74C70C;
static short    **dword_74C720;
static Flame     *dword_74C67C, *dword_74C704;     /* all, and the list of those in use */
static unsigned short *dword_74C728;            /* free flames */
static unsigned int dword_74C71C;               /* how many */
static int        dword_74C678, dword_74C6FC, dword_74C708, dword_74C718, dword_74C724, dword_74C72C, dword_74C730;
static unsigned int dword_74C710;               /* node that comes next (guess) */
static int        dword_74C680[30];             /* 1: group reached by the present explosion */
int        dword_7A1620[100];            /* owner of each slot */
SlotOwner  dword_7A18A0[20];
EmitterDef dword_7A17C0;
ParticleDef dword_7A1580;
extern SlotDef    dword_4E89B8[];
/* a floor that slopes down on one side of a line, 28 bytes */
typedef struct Slope {
    int   x, z;             /* 0x00 direction */
    float start;            /* 0x08 where it begins */
    Vec3  normal;           /* 0x0C */
    float height;           /* 0x18 */
} Slope;
extern Slope      dword_4E8C78[2];
extern int        dword_4E8CB0;                 /* sound, -1 none */

void  sub_1830E0(int);

/* the highest floor near a place, or its own height; the room of the floor, and whether there was one */
static float sub_182C90(Vec3 *pos, int *room, int *found)
{
    int i, count;
    int result = 0, floorRoom = 0;
    float best = -FLT_MAX;
    float box[6];
    int rooms[10];

    box[0] = pos->x - 0.5f;
    box[1] = pos->y - 0.5f;
    box[2] = pos->z - 0.5f;
    box[3] = pos->x + 0.5f;
    box[4] = pos->y + 0.5f;
    box[5] = pos->z + 0.5f;
    count = sub_87590(0, box, rooms, 10);
    for (i = 0; i < count; i++) {
        int n = rooms[i];
        Prop *prop = g_roomObjs[n];
        float height = sub_C38F0(prop->numUnk1F0, prop->unk1F0, prop->obj->shownParts, pos, 0.0f, 0);
        if (height > best && pos->y + 0.1f > height) {
            best = height;
            result = 1;
            floorRoom = n;
        }
    }
    if (room)
        *room = floorRoom;
    if (found)
        *found = result;
    return result ? best : pos->y;
}

static void sub_182DE0(int index)
{
    Flame *flame, *last = 0;

    for (flame = dword_74C704; flame; flame = flame->next) {
        if (flame - dword_74C67C == index) {
            if (last)
                last->next = flame->next;
            else
                dword_74C704 = flame->next;
        }
        last = flame;
    }
    dword_74C728[dword_74C71C] = index;
    dword_74C71C++;
}

void sub_182E40(void)
{
    int i, k;
    Vec3 scale = { 1.0f, 0.0f, 1.0f };

    dword_74C700 = 0;
    dword_74C704 = 0;
    for (i = 0; i < 200; i++)
        dword_74C714[i].state = -1;
    for (i = 0; i < 100; i++) {
        dword_74C70C[i].id = -1;
        dword_7A1620[i] = -1;
    }
    for (i = 0; i < 30; i++)
        dword_74C6F8[i].id = -1;
    for (i = 0; i < 20; i++)
        dword_74C728[i] = i;
    for (i = 0; i < 32; i++)
        for (k = 0; k < 32; k++)
            dword_74C720[i][k] = -1;
    for (i = 0; i < 20; i++)
        dword_7A18A0[i].prop = 0;
    dword_74C678 = 0;
    dword_74C710 = 0;
    dword_74C6FC = 0;
    dword_74C71C = 20;
    dword_74C72C = 0;
    dword_74C708 = 1;
    dword_74C718 = 1;
    dword_74C724 = 0;
    emitterDefInit(&dword_7A17C0, 0, 1, 1, 0.3f, 809, 0, 1.0f);
    sub_111680(0x080820FF, 0x080810FF, 0, 0.4f, 0.0f, 0.0f, 0.2f);
    sub_111860(-2.3561945f, 0.1f, 0.0f, 0.0f);
    sub_111920(0.001f, 0.75f, 0.0f, 0.0f);
    sub_1117F0(0.3f, 0.04958f, 0.4f, 0.1f, 1.0f, 0.5f);
    sub_111960(0.01f);
    particleDefInit(&dword_7A1580, (int)&dword_7A17C0, 1, 6, 1.0f, 0.0f, 0.1f);
    sub_111510(60.0f, 0.0f, 50.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    particleDefSetScale(&scale);
    dword_4E8CB0 = -1;
}

void sub_183040(int group)
{
    dword_74C6F8[group].active = 1;
}

void poolUnlinkNode(int index)
{
    Node *node = &dword_74C714[index];
    Node *nodes = dword_74C714;

    if (node->prevInCell == -1)
        dword_74C720[node->cellY][node->cellX] = node->nextInCell;
    else
        nodes[node->prevInCell].nextInCell = node->nextInCell;
    if (node->nextInCell != -1)
        nodes[node->nextInCell].prevInCell = node->prevInCell;
    node->cellY = -1;
    node->cellX = -1;
}

/* take a node away; the flames on it lose their place */
void sub_1830E0(int index)
{
    Node *nodes = dword_74C714;
    Node *node = &nodes[index];
    Flame *flame = dword_74C704;

    poolUnlinkNode(index);
    if (node->group != -1) {
        PoolGroup *group = &dword_74C6F8[node->group];
        group->count--;
        if (node->prevInGroup == -1) {
            if (group->firstNode == index) {
                short next = node->nextInGroup;
                group->firstNode = next;
                if (next != -1)
                    nodes[next].prevInGroup = -1;
            }
        } else
            nodes[node->prevInGroup].nextInGroup = node->nextInGroup;
        if (node->nextInGroup == -1) {
            if (group->lastNode == index) {
                short prev = node->prevInGroup;
                group->lastNode = prev;
                if (prev != -1) {
                    Node *last = &nodes[prev];
                    float x, z;
                    last->nextInGroup = -1;
                    x = node->pos.x - last->pos.x;
                    z = node->pos.z - last->pos.z;
                    group->unk0C += (float)sqrt(x * x + z * z) * 0.5f;
                    while (group->unk0C > 1.0f)
                        group->unk0C *= 0.5f;
                }
            }
        } else {
            Node *next = &nodes[node->nextInGroup];
            next->prevInGroup = node->prevInGroup;
            next->unk25 = 1;
        }
    }
    if (dword_74C704) {
        do {
            if (flame->node == index)
                flame->node = -1;
            flame = flame->next;
        } while (flame);
    }
    node->state = -1;
}

void poolFreeGroup(int index)
{
    PoolGroup *group = &dword_74C6F8[index];
    int node = group->firstNode;

    if (node != -1) {
        Node *nodes = dword_74C714;
        do {
            int next = nodes[node].nextInGroup;
            sub_1830E0(node);
            node = next;
        } while (node != -1);
    }
    if (group == dword_74C700)
        dword_74C700 = group->next;
    else
        group->prev->next = group->next;
    if (group->next)
        group->next->prev = group->prev;
    group->id = -1;
}

/* two boxes given by their least and their greatest corner */
static __inline int boxesTouch(Vec3 *a, Vec3 *b)
{
    return !(a[0].x > b[1].x || a[0].y > b[1].y || a[0].z > b[1].z || b[0].x > a[1].x || b[0].y > a[1].y || b[0].z > a[1].z);
}

/* a flame hurts what stands in the box round its last places */
void sub_1832C0(Flame *flame, int frame)
{
    Vec3 box[2];
    Vec3 pos;
    int rooms[10];
    int i, k, count;

    box[0].x = flame->place[0].x;
    box[0].y = flame->place[0].y;
    box[0].z = flame->place[0].z;
    box[1].x = flame->place[0].x;
    box[1].y = flame->place[0].y;
    box[1].z = flame->place[0].z;
    for (i = 1; i < 8; i++) {
        box[0].x = MIN(box[0].x, flame->place[i].x);
        box[0].y = MIN(box[0].y, flame->place[i].y);
        box[0].z = MIN(box[0].z, flame->place[i].z);
        box[1].x = MAX(box[1].x, flame->place[i].x);
        box[1].y = MAX(box[1].y, flame->place[i].y);
        box[1].z = MAX(box[1].z, flame->place[i].z);
    }
    box[0].x -= 0.5f;
    box[0].y -= 0.5f;
    box[0].z -= 0.5f;
    box[1].x += 0.5f;
    box[1].y += 0.5f;
    box[1].z += 0.5f;
    count = bgFindRooms(0, box, rooms, 10);
    for (i = 0; i < count; i++) {
        for (k = 0; k < dword_7B54E0[rooms[i]]; k++) {
            Prop *prop = dword_7B5F00[rooms[i]][k];
            Damage hit;
            Vec3 sides[2];
            if (prop->flags & 0x80000000)
                continue;
            pos.x = prop->pos.x + prop->centre.x;
            pos.y = prop->pos.y + prop->centre.y;
            pos.z = prop->pos.z + prop->centre.z;
            sides[0].x = prop->pos.x + prop->centre.x - prop->unk1C0.x;
            sides[0].y = prop->pos.y + prop->centre.y - prop->unk1C0.y;
            sides[0].z = prop->pos.z + prop->centre.z - prop->unk1C0.z;
            sides[1].x = prop->pos.x + prop->centre.x + prop->unk1C0.x;
            sides[1].y = prop->pos.y + prop->centre.y + prop->unk1C0.y;
            sides[1].z = prop->pos.z + prop->centre.z + prop->unk1C0.z;
            if (boxesTouch(sides, box)) {
                Vec3 delta, centre;

                centre.x = (box[1].x + box[0].x) * 0.5f;
                centre.y = (box[1].y + box[0].y) * 0.5f;
                centre.z = (box[1].z + box[0].z) * 0.5f;
                delta.x = centre.x - pos.x;
                delta.y = centre.y - pos.y;
                delta.z = centre.z - pos.z;
                if (prop->kind == 8) {
                    Chr *chr = prop->chr;
                    if ((chr && chr->index < g_numPlayers) || (dword_79094C == 4 && (chr->prop->name == 'CPTA' || chr->prop->name == 'ROCK'))) {
                        Damage burn;
                        sub_B91F0(&burn);
                        burn.target = prop;
                        burn.amount = 0.01f;
                        burn.unk14 = 21;
                        burn.type = 21;
                        burn.position = &centre;
                        burn.direction = &delta;
                        sub_BB6C0(&burn);
                    } else
                        sub_1252C0(&chr->fx, 1.0f, 0);
                } else {
                    sub_B91F0(&hit);
                    hit.target = prop;
                    hit.amount = 1.0f;
                    hit.unk14 = 21;
                    hit.type = 21;
                    hit.position = &centre;
                    hit.direction = &delta;
                    sub_BB6C0(&hit);
                }
            }
        }
    }
}

/* a flame from the list of free ones, first in the list of those in use */
static __inline int flameNew(void)
{
    if (dword_74C71C > 0) {
        int index = dword_74C728[--dword_74C71C];
        dword_74C67C[index].next = dword_74C704;
        dword_74C704 = &dword_74C67C[index];
        return index;
    }
    return -1;
}

/* a flame that starts at a node and runs along its group; 0 when there is none left, or the way is burnt */
int sub_1836A0(int index, float speed)
{
    Node *nodes = dword_74C714;
    Node *node = &nodes[index];
    int burnt = 0;
    int n, i;
    short to;
    Flame *flame;
    float x, y, z;

    if (node->burnt == 1)
        burnt = 1;
    if (node->state == 0 && speed < 0.0f)
        burnt = 1;
    if (node->nextInGroup != -1 && nodes[node->nextInGroup].burnt)
        burnt = 1;
    if (node->prevInGroup != -1 && nodes[node->prevInGroup].burnt)
        burnt = 1;
    if (burnt)
        return 0;
    n = flameNew();
    if (n != -1) {
        flame = &dword_74C67C[n];
        flame->node = index;
        flame->speed = speed;
        flame->dist = 0.0f;
        flame->count = 0;
        flame->time = 0.0f;
        to = speed > 0.0f ? node->prevInGroup : node->nextInGroup;
        if (to != -1) {
            x = node->pos.x - nodes[to].pos.x;
            y = node->pos.y - nodes[to].pos.y;
            z = node->pos.z - nodes[to].pos.z;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
        flame->length = (float)sqrt(x * x + y * y + z * z);
        for (i = 0; i < 8; i++) {
            flame->place[i].x = node->pos.x;
            flame->place[i].y = node->pos.y;
            flame->place[i].z = node->pos.z;
        }
        flame->unk78 = 0;
        return 1;
    }
    return 0;
}

/* the source for the slots of a prop, a new one when it has none; -1 when all are taken */
int sub_1838B0(Prop *prop, int kind, int unk0C, int flags, int max)
{
    if (prop) {
        int start = dword_74C72C;
        int room, i, n;

        sub_182C90(&prop->pos, &room, 0);
        for (i = 0; i < 20; i++)
            if (prop->id == dword_7A18A0[i].prop)
                return i;
        while (dword_7A18A0[dword_74C72C].prop && (dword_7A18A0[dword_74C72C].flags & 4)) {
            dword_74C72C++;
            if (dword_74C72C >= 20)
                dword_74C72C = 0;
            if (dword_74C72C == start)
                return -1;
        }
        dword_7A18A0[dword_74C72C].used = 0;
        dword_7A18A0[dword_74C72C].max = max;
        dword_7A18A0[dword_74C72C].flags = flags | 0x40;
        dword_7A18A0[dword_74C72C].kind = kind;
        dword_7A18A0[dword_74C72C].unk0C = unk0C;
        dword_7A18A0[dword_74C72C].room = room;
        dword_7A18A0[dword_74C72C].prop = prop->id;
        dword_7A18A0[dword_74C72C].unk36 = 0;
        n = dword_74C72C++;
        if (dword_74C72C >= 20)
            dword_74C72C = 0;
        return n;
    }
    return -1;
}

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float distance(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x;
    float y = a->y - b->y;
    float z = a->z - b->z;
    return (float)sqrt(x * x + y * y + z * z);
}

static __inline void vecSet(Vec3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

static __inline float lengthSquared(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

static __inline float distSq(Vec3 *a, Vec3 *b)
{
    return ((a->x - b->x) * (a->x - b->x)) + ((a->y - b->y) * (a->y - b->y)) + ((a->z - b->z) * (a->z - b->z));
}

/* does the slot take part in the search? */
static __inline int slotUsable(PoolSlot *slot)
{
    return (slot->id == 0 || slot->id == 4) && slot->unk22 == 0;
}

/* does it lie within the distance? radius: squared */
static __inline int slotNear(PoolSlot *slot, Vec3 *pos, float radius)
{
    return radius > distSq(&slot->pos, pos);
}

/* the slots near a place start again; 1 when there was one */
int sub_1839D0(Vec3 *pos, float radius)
{
    PoolSlot *slots = dword_74C70C;
    int result = 0;
    int i;

    radius *= radius;
    for (i = 0; i < 100; i++) {
        PoolSlot *slot = &slots[i];
        if (slotUsable(slot)) {
            if (slotNear(slot, pos, radius)) {
                slot->age = 0;
                dword_74C708 = 0;
                result = 1;
            }
        }
    }
    return result;
}

/* the slots near a place start to end now (guess); 1 when there was one */
int sub_183E50(Vec3 *pos, float radius)
{
    int result = 0;
    int i;
    PoolSlot *slots;

    radius *= radius;
    if (!dword_74C724)
        return result;
    slots = dword_74C70C;
    for (i = 0; i < 100; i++) {
        if ((slots[i].id == 0 || slots[i].id == 4) && slots[i].unk22 == 0) {
            if (radius > distSq(&slots[i].pos, pos)) {
                slots[i].unk22 = (short)(dword_4E8CEC * dword_4E89B8[dword_7A18A0[dword_7A1620[i]].kind].unk54);
                result = 1;
                dword_7A18A0[dword_7A1620[i]].unk36 = 1;
                dword_74C718 = 0;
            }
        }
    }
    return result;
}

/* the same with the size of each slot added to the radius */
int sub_183F40(Vec3 *pos, float radius)
{
    int result = 0;
    int i;
    PoolSlot *slots;

    if (!dword_74C724)
        return result;
    slots = dword_74C70C;
    for (i = 0; i < 100; i++) {
        if ((slots[i].id == 0 || slots[i].id == 4) && slots[i].unk22 == 0) {
            int kind = dword_7A18A0[dword_7A1620[i]].kind;
            float reach = dword_4E89B8[kind].radius * slots[i].size + radius;
            if (distSq(&slots[i].pos, pos) <= reach * reach) {
                slots[i].unk22 = (short)(dword_4E8CEC * dword_4E89B8[kind].unk54);
                result = 1;
                dword_7A18A0[dword_7A1620[i]].unk36 = 1;
                dword_74C718 = 0;
            }
        }
    }
    return result;
}

/* the same for the nearest slot within 10; 1 when there was one */
int sub_184040(Vec3 *pos)
{
    int result = 0;
    int nearest = -1;
    float best = 100.0f;
    int i;
    PoolSlot *slots;

    if (!dword_74C724)
        return result;
    slots = dword_74C70C;
    for (i = 0; i < 100; i++) {
        PoolSlot *slot = &slots[i];
        if ((slot->id == 0 || slot->id == 4) && slot->unk22 == 0) {
            float square = distSq(&slot->pos, pos);
            if (square < best) {
                best = square;
                nearest = i;
            }
        }
    }
    if (nearest != -1) {
        slots[nearest].unk22 = (short)(dword_4E8CEC * dword_4E89B8[dword_7A18A0[dword_7A1620[nearest]].kind].unk54);
        result = 1;
        dword_74C718 = 0;
        dword_7A18A0[dword_7A1620[nearest]].unk36 = 1;
    }
    return result;
}

static __inline void sub_1844B0(int slot)
{
    dword_74C70C[slot].id = -1;
    dword_74C724--;
    if (!dword_74C724)
        dword_74C708 = 1;
    if (dword_7A1620[slot] != -1) {
        dword_7A18A0[dword_7A1620[slot]].used--;
        dword_7A1620[slot] = -1;
    }
}

/* a slot for an owner: a free one, or one taken from an owner that lets it go; -1 when there is none */
static int sub_184500(int owner)
{
    int slot = dword_74C6FC;
    int found = 0;

    do {
        slot++;
        if (slot >= 100)
            slot = 0;
        if (dword_74C70C[slot].id == -1)
            found = 1;
        else {
            int other = dword_7A1620[slot];
            if (!(dword_7A18A0[other].flags & 4)) {
                if (owner == other) {
                    if (dword_7A18A0[owner].flags & 8) {
                        sub_1844B0(slot);
                        found = 1;
                    }
                } else if (((dword_7A18A0[owner].flags & 0x10) && dword_7A18A0[owner].kind == dword_7A18A0[other].kind) ||
                    ((dword_7A18A0[owner].flags & 0x20) && dword_7A18A0[owner].kind != dword_7A18A0[other].kind)) {
                    sub_1844B0(slot);
                    found = 1;
                }
            }
        }
        if (slot == dword_74C6FC)
            return -1;
    } while (!found);
    dword_74C6FC = slot;
    return slot;
}

static __inline Prop *propOf(unsigned int *id)
{
    Prop *prop;
    if (!*id)
        return 0;
    prop = &g_props[*id >> 22];
    if (prop->id != *id) {
        *id = 0;
        return 0;
    }
    return prop;
}

static __inline unsigned short lower(unsigned short a, unsigned short b)
{
    return a < b ? a : b;
}

/* boxes of two owners that overlap: joined when they are of one kind, otherwise parted along x or z */
static void sub_1845C0(void)
{
    int i, k;

    for (i = 0; i < 20; i++) {
        if (dword_7A18A0[i].prop && dword_7A18A0[i].used > 0) {
            dword_7A18A0[i].unk35 = 0;
            dword_7A18A0[i].drawn = 1;
        }
    }
    for (i = 0; i < 20; i++) {
        SlotOwner *a = &dword_7A18A0[i];
        if (!a->prop)
            continue;
        for (k = i + 1; k < 20; k++) {
            SlotOwner *b = &dword_7A18A0[k];
            if (!b->prop)
                continue;
            if (a->max2[0] >= b->min[0] && b->max2[0] >= a->min[0] && a->max2[1] >= b->min[1] && b->max2[1] >= a->min[1] &&
                a->max2[2] >= b->min[2] && b->max2[2] >= a->min[2]) {
                if (a->kind == b->kind) {
                    int n;

                    for (n = 0; n < 3; n++) {
                        if (b->min[n] > a->min[n])
                            b->min[n] = a->min[n];
                        if (a->max2[n] > b->max2[n])
                            b->max2[n] = a->max2[n];
                    }
                    b->unk35 = 1;
                    a->drawn = 0;
                } else {
                    Prop *p = propOf(&a->prop);
                    Prop *q = propOf(&b->prop);
                    int axis = (float)abs((int)(p->pos.z - q->pos.z)) > (float)abs((int)(p->pos.x - q->pos.x)) ? 2 : 0;
                    float middle;

                    if (a->max2[axis] > b->min[axis]) {
                        middle = (b->min[axis] + a->max2[axis]) * 0.5f;
                        a->max2[axis] = middle;
                        b->min[axis] = middle;
                    } else {
                        middle = (b->max2[axis] + a->min[axis]) * 0.5f;
                        a->min[axis] = middle;
                        b->max2[axis] = middle;
                    }
                }
                if (a->unk36 == 0 && b->unk36 > 0)
                    a->unk36 = 1;
                else if (b->unk36 == 0 && a->unk36 > 0)
                    b->unk36 = 1;
                b->unk36 = a->unk36 = lower(a->unk36, b->unk36);
            }
        }
    }
}

#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 0x200) & 0x7FF]
#define playerSeesRoom(p, room) ((p) < g_numViews ? g_views[p].roomVisible[room] : 0)
#define PUT_INT(c) (*(unsigned int *)g_vtxOut = (c), g_vtxOut++)

static __forceinline void putFloat3(float x, float y, float z)
{
    *g_vtxOut = x;
    g_vtxOut++;
    *g_vtxOut = y;
    g_vtxOut++;
    *g_vtxOut = z;
    g_vtxOut++;
}

static __forceinline void putFloat2(float a, float b)
{
    *g_vtxOut = a;
    g_vtxOut++;
    *g_vtxOut = b;
    g_vtxOut++;
}

static __forceinline void normalise(Vec3 *v)
{
    float square = v->x * v->x + v->y * v->y + v->z * v->z;

    if (square > 0.0000001f) {
        float scale = divSqrt(1.0f, square);
        v->x = scale * v->x;
        v->y = scale * v->y;
        v->z = scale * v->z;
    }
}

/* the colour of a corner with the light and the place in the picture that its direction from the camera gives */
static __forceinline unsigned int cornerColour(unsigned int colour, Vec3 *pos, float *uv)
{
    Vec3 dir;
    float light;

    dir.x = pos->x - dword_7B0CC0->unk27C.x;
    dir.y = pos->y - dword_7B0CC0->unk27C.y;
    dir.z = pos->z - dword_7B0CC0->unk27C.z;
    normalise(&dir);
    uv[0] = 0.5f - dir.x * 0.5f;
    uv[1] = 0.5f - dir.z * 0.5f;
    light = dir.y + 0.9f;
    light = MAX(light, 0.0f);
    return (((unsigned int)(((colour >> 16) & 0xFF) * light) & 0xFF) << 8 | ((unsigned int)(((colour >> 8) & 0xFF) * light) & 0xFF)) << 8 | ((unsigned int)((colour & 0xFF) * light) & 0xFF);
}

static __forceinline void vecScale(Vec3 *v, float s)
{
    v->x = s * v->x;
    v->y = s * v->y;
    v->z = s * v->z;
}

static __forceinline void vecAdd(Vec3 *v, Vec3 *a, Vec3 *b)
{
    v->x = a->x + b->x;
    v->y = a->y + b->y;
    v->z = a->z + b->z;
}

/* the colour of a kind of slot, its bytes from high to low */
static __inline unsigned int slotColour(int kind)
{
    return ((dword_4E89B8[kind].colour[0] << 8 | dword_4E89B8[kind].colour[1]) << 8 | dword_4E89B8[kind].colour[2]) << 8 | dword_4E89B8[kind].colour[3];
}

#define CORNER(colour, pos, uv, result) \
    dir.x = (pos).x - dword_7B0CC0->unk27C.x; \
    dir.y = (pos).y - dword_7B0CC0->unk27C.y; \
    dir.z = (pos).z - dword_7B0CC0->unk27C.z; \
    normalise(&dir); \
    (uv)[0] = 0.5f - dir.x * 0.5f; \
    (uv)[1] = 0.5f - dir.z * 0.5f; \
    light = dir.y + 0.9f; \
    light = MAX(light, 0.0f); \
    result = ((unsigned char)(unsigned int)(((colour >> 16) & 0xFF) * light) << 8 | (unsigned char)(unsigned int)(((colour >> 8) & 0xFF) * light)) << 8 | ((unsigned int)((colour & 0xFF) * light) & 0xFF)

/* draw the slots of all owners, the surface in the box round them, the smoke and the puffs above them, and on two levels some props a second time.
   NONMATCHING: bytes 2 and 3 of the colour are read through a pointer in the original, 3 instructions; size, constants, calls and jumps are the same. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (0% executed, instruction limit) */
static void sub_184850(void)
{
    int drawn = 0;
    int shown[20];
    int i, pass;

    sub_19650(2);
    if (dword_74C724 > 0) {
        for (i = 0; i < 20; i++) {
            int k;

            shown[i] = 0;
            if (dword_7A18A0[i].prop && dword_7A18A0[i].used > 0) {
                if (!dword_74C708)
                    dword_7A18A0[i].numRooms = bgFindRooms(dword_7A18A0[i].room, (Vec3 *)dword_7A18A0[i].min, dword_7A18A0[i].rooms, 10);
                for (k = 0; k < dword_7A18A0[i].numRooms; k++) {
                    if (playerSeesRoom(dword_7B0CC0->num, dword_7A18A0[i].rooms[k])) {
                        shown[i] = 1;
                        break;
                    }
                }
            }
        }
        if (dword_74C724 > 0) {
            for (i = 0; i < 20; i++) {
                if (dword_7A18A0[i].prop && dword_7A18A0[i].used > 0 && shown[i]) {
                    SlotDef *def = &dword_4E89B8[dword_7A18A0[i].kind];
                    for (pass = 0; pass < 3; pass++) {
                        int k;
                        float fade = 1.0f;

                        switch (pass) {
                        case 0:
                            if (def->flags & 0x800) {
                                float left = dword_7A18A0[i].unk36;
                                float total = def->unk54 * dword_4E8CEC;
                                if (left > total * 0.8f && left <= total)
                                    fade = (dword_4E8CEC * 60 - dword_7A18A0[i].unk36) / (dword_4E8CEC * 20.0f);
                            }
                            {
                                int alpha = (int)((def->alpha * 0.0078740157f) * (float)(int)(fade * 70.0f));
                                sub_1ED60(3);
                                sub_19D70(14);
                                sub_19B10(7, alpha, 0, 0, 2, 0);
                            }
                            for (k = 0; k < 100; k++) {
                                PoolSlot *slot = &dword_74C70C[k];
                                if (dword_7A1620[k] == i && (slot->id == 0 || slot->id == 4)) {
                                    SlotDef *own = &dword_4E89B8[dword_7A18A0[dword_7A1620[k]].kind];
                                    int texture = texGetId(own->texture);
                                    unsigned int colour = (unsigned int)(own->alpha * fade) << 24;
                                    Vec3 a, b, c, d;
                                    float angle, y;

                                    sub_1C720(texture);
                                    angle = slot->angle;
                                    a.x = (COSINE(angle) * own->radius) * slot->size + slot->pos.x;
                                    y = slot->pos.y + 0.05f;
                                    a.y = y - ((0.0f - slot->normal.x - slot->normal.z) * own->radius) * slot->size;
                                    a.z = (SINE(angle) * own->radius) * slot->size + slot->pos.z;
                                    angle += 1.5707964f;
                                    if (angle > 3.1415927f)
                                        angle -= 6.2831855f;
                                    b.x = (COSINE(angle) * own->radius) * slot->size + slot->pos.x;
                                    b.y = y - ((slot->normal.z - slot->normal.x) * own->radius) * slot->size;
                                    b.z = (SINE(angle) * own->radius) * slot->size + slot->pos.z;
                                    angle += 1.5707964f;
                                    if (angle > 3.1415927f)
                                        angle -= 6.2831855f;
                                    c.x = (COSINE(angle) * own->radius) * slot->size + slot->pos.x;
                                    c.y = y - ((slot->normal.x - slot->normal.z) * own->radius) * slot->size;
                                    c.z = (SINE(angle) * own->radius) * slot->size + slot->pos.z;
                                    angle += 1.5707964f;
                                    if (angle > 3.1415927f)
                                        angle -= 6.2831855f;
                                    d.x = (COSINE(angle) * own->radius) * slot->size + slot->pos.x;
                                    d.y = y - ((slot->normal.z + slot->normal.x) * own->radius) * slot->size;
                                    d.z = (SINE(angle) * own->radius) * slot->size + slot->pos.z;
                                    sub_1CD90(2, 146, 0, 4, texture);
                                    putVec(&a);
                                    PUT_INT(colour);
                                    putFloat2(0.0f, 0.0f);
                                    putVec(&b);
                                    PUT_INT(colour);
                                    putFloat2(0.0f, 1.0f);
                                    putVec(&d);
                                    PUT_INT(colour);
                                    putFloat2(1.0f, 0.0f);
                                    putVec(&c);
                                    PUT_INT(colour);
                                    putFloat2(1.0f, 1.0f);
                                    sub_1D380();
                                    drawn++;
                                }
                            }
                            break;
                        case 1:
                            if (drawn) {
                                unsigned int colour = slotColour(dword_7A18A0[i].kind) & 0xFFFFFF;

                                sub_1ED60(2);
                                sub_19650(0);
                                sub_19D70(6);
                                if (dword_7A18A0[i].drawn) {
                                    Vec3 a, b, c, d;

                                    a.x = dword_7A18A0[i].min[0];
                                    a.z = dword_7A18A0[i].min[2];
                                    a.y = dword_7A18A0[i].max2[1];
                                    a.y += 0.05f;
                                    b.x = dword_7A18A0[i].max2[0];
                                    b.y = dword_7A18A0[i].max2[1];
                                    b.z = dword_7A18A0[i].min[2];
                                    b.y += 0.05f;
                                    c.y = dword_7A18A0[i].max2[1];
                                    c.z = dword_7A18A0[i].max2[2];
                                    c.x = dword_7A18A0[i].min[0];
                                    c.y += 0.05f;
                                    d.x = dword_7A18A0[i].max2[0];
                                    d.y = dword_7A18A0[i].max2[1];
                                    d.z = dword_7A18A0[i].max2[2];
                                    d.y += 0.05f;
                                    if (!(dword_4E89B8[dword_7A18A0[i].kind].flags & 0x100)) {
                                        int texture = texGetId(0);
                                        sub_1F0F0(texture, &a, &b, &c, &d, colour, colour, colour, colour, 0.0f, 0.0f, 1.0f, 1.0f);
                                    } else {
                                        float uv[4][2];
                                        Vec3 dir;
                                        float light;
                                        unsigned int c4[4];
                                        float height = dword_7B0CC0->unk27C.y;
                                        int texture = texGetId(814);

                                        dword_7B0CC0->unk27C.y = 5.0f;
                                        CORNER(colour, a, uv[0], c4[0]);
                                        CORNER(colour, b, uv[1], c4[1]);
                                        CORNER(colour, c, uv[2], c4[2]);
                                        CORNER(colour, d, uv[3], c4[3]);
                                        dword_7B0CC0->unk27C.y = height;
                                        sub_1F430(texture, &a, &b, &c, &d, c4[0], c4[1], c4[2], c4[3], uv[0][0], uv[0][1], uv[1][0], uv[1][1], uv[2][0], uv[2][1], uv[3][0], uv[3][1]);
                                    }
                                }
                            }
                            break;
                        }
                    }
                }
            }
            for (i = 0; i < 100; i++) {
                PoolSlot *slot = &dword_74C70C[i];
                if (slot->id == 0 || slot->id == 4) {
                    SlotDef *def = &dword_4E89B8[dword_7A18A0[dword_7A1620[i]].kind];
                    if (slot->unk22 > 0 && def->flags & 0x1000) {
                        Vec3 speed;

                        speed.x = (RANDOM() - 0.5f) * 0.02f;
                        speed.y = (RANDOM() - 0.25f) * 0.05f;
                        speed.z = (RANDOM() - 0.5f) * 0.02f;
                        sub_19D70(2);
                        sub_19650(2);
                        if (slot->unk22 > slot->unk24)
                            puffAdd(1, dword_7A18A0[dword_7A1620[i]].room, &slot->pos, &speed, 1.0f, 0.4f, 0.7f);
                        else
                            puffAdd(17, dword_7A18A0[dword_7A1620[i]].room, &slot->pos, &speed, 1.0f, 0.4f, 0.7f);
                    } else if (slot->unk22 > 0) {
                        unsigned char alpha = (unsigned char)(slot->unk22 > dword_4E8CEC * 5 ? def->smoke : (float)slot->unk22 / (dword_4E8CEC * 5) * def->smoke);
                        unsigned char count = distSq(&slot->pos, &dword_7B0CC0->unk27C) > 7.0f ? 1 : 4;
                        unsigned int colour = alpha << 24 | 0x301616;
                        int filter = sub_19D70(2);
                        int blend = sub_19650(2);
                        Vec3 at;
                        int k;

                        for (k = 0; k < count; k++) {
                            float size = (RANDOM() + 0.5f) * 300.0f;
                            float scale;

                            at.x = (RANDOM() - 0.5f) * 2.0f;
                            at.y = (RANDOM() - 0.5f) * 2.0f;
                            at.z = (RANDOM() - 0.5f) * 2.0f;
                            at.y = 0.0f;
                            normalise(&at);
                            scale = slot->size * def->radius * 0.4f;
                            vecScale(&at, scale);
                            vecAdd(&at, &slot->pos, &at);
                            sub_107B60(texGetId(809), &at, size, size, (RANDOM() - 0.5f) * 6.2831855f, colour, 0);
                        }
                        sub_19D70(filter);
                        sub_19650(blend);
                    } else if (def->flags & 0x200 && syncRand() % 20 == 0) {
                        Vec3 speed;

                        speed.x = 0.0f;
                        speed.y = 1.0f;
                        speed.z = 0.0f;
                        puffAdd(8, dword_7A18A0[dword_7A1620[i]].room, &slot->pos, &speed, 1.0f, 0.4f, 0.7f);
                    }
                }
            }
            if (dword_79094C == 4) {
                if (playerSeesRoom(dword_7B0CC0->num, 53) || playerSeesRoom(dword_7B0CC0->num, 54)) {
                    Prop *list[10];
                    int count;
                    int old = sub_1CD60(0x900);

                    sub_19650(0);
                    sub_1ED60(1);
                    sub_19D70(6);
                    count = propGroupList('RPTT', list, 10);
                    for (i = 0; i < count; i++) {
                        sub_8F6B0(list[i]->obj, 0, 0);
                        sub_8F6B0(list[i]->obj, 0, 0);
                    }
                    sub_1CD60(old);
                }
            } else if (dword_79094C == 11) {
                if (playerSeesRoom(dword_7B0CC0->num, 37)) {
                    Prop *list[20];
                    float box[6];
                    int count, old;

                    box[0] = -FLT_MAX;
                    box[1] = -FLT_MAX;
                    box[2] = -FLT_MAX;
                    box[3] = FLT_MAX;
                    box[4] = FLT_MAX;
                    box[5] = FLT_MAX;
                    old = sub_1CD60(0x900);
                    sub_19650(0);
                    sub_1ED60(1);
                    sub_19D70(6);
                    count = sub_A2EE0(37, box, (void **)list, 0, 20, 2);
                    for (i = 0; i < count; i++) {
                        if (list[i]->modelNum == 800 && list[i]->name == 'RFTD') {
                            sub_8F6B0(list[i]->obj, 0, 0);
                            sub_8F6B0(list[i]->obj, 0, 0);
                        }
                    }
                    sub_1CD60(old);
                }
            }
        }
    }
    sub_1ED60(1);
    sub_19D70(1);
    sub_19650(0);
}

void poolAllocAll(void)
{
    int i;

    dword_74C720 = memAlloc(32 * sizeof(short *), 1);
    for (i = 0; i < 32; i++)
        dword_74C720[i] = memAlloc(32 * sizeof(short), 1);
    dword_74C714 = memAlloc(200 * sizeof(Node), 1);
    dword_74C70C = memAlloc(100 * sizeof(PoolSlot), 1);
    dword_74C6F8 = memAlloc(30 * sizeof(PoolGroup), 1);
    dword_74C67C = memAlloc(20 * sizeof(Flame), 1);
    dword_74C728 = memAlloc(48, 1);
    sub_182E40();
}

/* free a node when no flame is on it */
void sub_185E80(int index)
{
    Flame *flame;
    int n = 0;

    for (flame = dword_74C704; flame; flame = flame->next)
        if (flame->node == index)
            n++;
    if (n < 1)
        sub_1830E0(index);
}

/* draw the trails, the slots and the flames. */
void sub_185EB0(void)
{
    PoolGroup *group = dword_74C700;
    Flame *flame;
    Vec3 speed;
    int old;

    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    old = sub_19650(2);
    sub_19D70(1);
    for (; group; group = group->next) {
        int texture = texGetId(group->id ? -1 : 845);
        unsigned int colour = group->id ? 0x1F1F1F : 0x7F7F7F;
        float strength = group->id == 0 ? 0.45f : 0.75f;
        int count = group->count;
        int node = group->firstNode;
        float x = 0.0f, z = 0.0f;
        float u = group->unk0C;
        int far = 0;
        int last;

        while (count >= 2 && !far) {
            Node *a = &dword_74C714[node];
            Node *b = &dword_74C714[a->nextInGroup];
            x = b->pos.x - a->pos.x;
            z = b->pos.z - a->pos.z;
            if ((float)sqrt(z * z + x * x) > 0.1f)
                far = 1;
            else {
                count--;
                node = a->nextInGroup;
            }
        }
        node = group->lastNode;
        if (count >= 2) {
            Node *a = &dword_74C714[node];
            Node *b = &dword_74C714[a->prevInGroup];
            float length;
            x = b->pos.x - a->pos.x;
            z = b->pos.z - a->pos.z;
            length = (float)sqrt(z * z + x * x);
            if (length > 0.0f) {
                x *= (1.0f / length);
                z *= (1.0f / length);
            }
        }
        sub_1C720(texture);
        while (node != group->firstNode) {
            Node *p;
            int n = 0;
            last = node;
            do {
                p = &dword_74C714[last];
                n++;
                last = p->prevInGroup;
            } while (last != group->firstNode && !p->unk25);
            if (n > 0) {
                Node *before = 0;
                int i;
                Node *p = &dword_74C714[node];

                sub_18EA0(2, 13, 22, n * 2);
                for (i = 0; i < n; i++) {
                    unsigned int alpha = (unsigned int)((1.0f - p->unk18) * strength * 127.0f);
                    float half = 0.2f;      /* of the width */
                    Vec3 a, b;

                    if (before) {
                        float length;
                        x = p->pos.x - before->pos.x;
                        z = p->pos.z - before->pos.z;
                        length = ((float)sqrt(z * z + x * x));
                        if (length > 0.0f) {
                            x *= 1.0f / length;
                            z *= 1.0f / length;
                        }
                        u += length * 0.5f;
                    } else
                        alpha = 0;
                    a.x = z * half + p->pos.x; a.y = p->pos.y + 0.05f; a.z = p->pos.z - x * half;
                    b.x = p->pos.x - z * half; b.y = p->pos.y + 0.05f; b.z = x * half + p->pos.z;
                    putFloat3(a.x, a.y, a.z);
                    PUT_INT(alpha << 24 | colour);
                    putFloat2(u, 0.0f);
                    putFloat3(b.x, b.y, b.z);
                    PUT_INT(alpha << 24 | colour);
                    putFloat2(u, 1.0f);
                    before = p;
                    p = &dword_74C714[p->prevInGroup];
                }
                sub_459D0();
            }
            node = last;
        }
    }
    sub_184850();
    for (flame = dword_74C704; flame; flame = flame->next) {
        int rooms[20];
        int room = 0;
        int i, count;

        speed.x = (RANDOM() - 0.5f) * 0.02f;
        speed.y = (RANDOM() - 0.25f) * 0.05f;
        speed.z = (RANDOM() - 0.5f) * 0.02f;
        count = sub_86F20(&flame->place[flame->count & 7], rooms, 20);
        for (i = 0; i < count; i++) {
            if (dword_7B0CC0->roomVisible[rooms[i]]) {
                room = rooms[i];
                break;
            }
        }
        count = flame->time > 0.0f ? (int)(3.0f - flame->time * 3.0f) : 8;
        for (i = 0; i < count; i++)
            puffAdd(1, room, &flame->place[i], &speed, 1.0f, 0.4f, 0.7f);
    }
    sub_19650(old);
}

/* light the nodes and the nearest slot round a place; 1 when something caught fire */
int sub_186480(Vec3 *pos, float square)
{
    int x = (int)(pos->x + 4000.0f) & 31;
    int z = (int)(pos->z + 4000.0f) & 31;
    int size = (int)ceil(square) + 1;
    int result = 0;
    int i, k, dx, dz;

    for (i = 0; i < 30; i++)
        dword_74C680[i] = 0;
    dx = 0;
    for (i = 0; i < size * 2 + 1; i++) {
        dz = 0;
        for (k = 0; k < size * 2 + 1; k++) {
            int index = dword_74C720[(dx + x) & 31][(dz + z) & 31];
            while (index != -1) {
                Node *node = &dword_74C714[index];
                if (!node->burnt && (node->group == -1 || !dword_74C680[node->group])) {
                    float wayX = node->pos.x - pos->x, wayY = node->pos.y - pos->y, wayZ = node->pos.z - pos->z;
                    float distance = wayX * wayX + wayY * wayY + wayZ * wayZ;
                    float speed = 4.1f;
                    if (node->group != -1 && dword_74C6F8[node->group].id == 0)
                        speed = 8.2f;
                    if (square > distance) {
                        int lit = sub_1836A0(index, speed);
                        lit |= sub_1836A0(index, -speed);
                        if (lit) {
                            node->burnt = 1;
                            result = 1;
                            if (node->group != -1)
                                dword_74C680[node->group] = 1;
                        }
                    }
                }
                index = node->nextInCell;
            }
            if (dz > 0)
                dz = -dz;
            else
                dz = 1 - dz;
        }
        if (dx > 0)
            dx = -dx;
        else
            dx = 1 - dx;
    }
    result |= sub_184040(pos);
    if (result) {
        SoundRequest request;
        sub_45390(&request);
        request.hasPos = 1;
        request.id = 3179;
        vecSet(&request.pos, pos->x, pos->y, pos->z);
        sub_45820(&request);
    }
    return result;
}

/* a new slot on the floor below a place */
static int sub_1867C0(Vec3 *pos, int owner)
{
    int found;
    float y = sub_182C90(pos, 0, &found);

    if (found) {
        int slot = sub_184500(owner);
        if (slot != -1) {
            PoolSlot *s = &dword_74C70C[slot];
            float ticks;
            s->id = 0;
            s->unk22 = 0;
            s->unk18 = 1.0f;
            s->pos.x = pos->x;
            s->pos.y = y;
            s->pos.z = pos->z;
            s->normal.x = 0.0f;
            s->normal.y = 1.0f;
            s->normal.z = 0.0f;
            s->age = 0;
            s->unk28 = RANDOM() * 1.5f - 0.75f + 0.75f;
            s->angle = RANDOM() * 6.2831855f - 3.1415927f;
            s->turn = (RANDOM() - 0.5f) * 0.95492965f;
            s->size = dword_4E89B8[dword_7A18A0[owner].kind].size;
            ticks = (float)dword_4E8CEC;
            s->unk24 = (short)(RANDOM() * dword_4E89B8[dword_7A18A0[owner].kind].unk29 * (60.0f / ticks) + ticks * dword_4E89B8[dword_7A18A0[owner].kind].unk2C);
            dword_7A1620[slot] = owner;
            dword_7A18A0[owner].used++;
            dword_74C724++;
            dword_74C708 = 0;
            return 1;
        }
    }
    return 0;
}

/* a slot for a source now and then, one in rate */
int sub_1879B0(Vec3 *pos, int rate, int owner)
{
    int room, found;

    if (!dword_7A18A0[owner].prop)
        return 0;
    if (!dword_7A18A0[owner].used || syncRand() % rate == 0) {
        float y = sub_182C90(pos, &room, &found);
        if (dword_7A18A0[owner].used >= dword_7A18A0[owner].max && !(dword_7A18A0[owner].flags & 8))
            return 0;
        if (found) {
            Vec3 place;
            place.x = pos->x;
            place.y = y + 0.05f;
            place.z = pos->z;
            sub_1867C0(&place, owner);
            if (dword_7A18A0[owner].flags & 0x80)
                sub_1839D0(&place, dword_7A18A0[owner].unk18);
            if (!dword_7A18A0[owner].used)
                dword_7A18A0[owner].unk36 = 0;
        }
    }
    return found;
}

#define SQ(x) ((x) * (x))

/* the corners of the box a flame fills round a place */
static __inline void flameBox(Flame *flame, Vec3 *pos, float reach)
{
    int n;

    for (n = 0; n < 4; n++) {
        flame->place[n].x = n & 1 ? pos->x + reach : pos->x - reach;
        flame->place[n].y = pos->y;
        flame->place[n].z = pos->z - reach;
    }
    for (n = 4; n < 8; n++) {
        flame->place[n].x = n & 1 ? pos->x + reach : pos->x - reach;
        flame->place[n].y = pos->y;
        flame->place[n].z = pos->z + reach;
    }
}

/* the slots: those that end burn what is near them, the others move apart, stay on the tiles and get older */
/* NONMATCHING: registers only, 3 instructions: the order in which the old place is loaded again behind the loop over the other slots, and the operands of the test of a slope's bit; differential test: INCOMPLETE with seeds 1, 77 and 5303 (87 to 88% executed, 30 to 45 runs the same, none different, instruction limit); 400 runs on made-up valid records: none different, 99% executed
   Guesses: `d` as an array, and the test `k != 1` in the last loop (the original walks two pointers there, as an unrolled loop over the axes does) */
static void sub_186990(int frame)
{
    int i, k;
    int done;

    if (!dword_74C718) {
        dword_74C718 = 1;
        for (i = 0; i < 100; i++) {
            PoolSlot *slot = &dword_74C70C[i];
            SlotDef *def = &dword_4E89B8[dword_7A18A0[dword_7A1620[i]].kind];
            if ((slot->id == 0 || slot->id == 4) && slot->unk22 > 0) {
                short before = slot->unk22;
                slot->unk22 -= dword_4E7944;
                if (slot->unk22 <= slot->unk24 && before > slot->unk24)
                    sub_183F40(&slot->pos, def->radius * slot->size * 1.2f);
                if (syncRand() % (dword_4E8CEC * 10) == 0) {
                    Flame flame;
                    float reach = def->radius * slot->size * 0.5f;
                    flameBox(&flame, &slot->pos, reach);
                    sub_1832C0(&flame, frame);
                }
                if (slot->unk22 <= 0) {
                    slot->unk22 = -1;
                    if (!(def->flags & 0x400))
                        sub_1844B0(i);
                }
                if (!(def->flags & 0x400))
                    slot->size = (float)slot->unk22 / ((float)dword_4E8CEC * def->unk54);
                dword_74C718 = 0;
            }
        }
    }
    if (!dword_74C718) {
        if (dword_4E8CB0 < 0) {
            SoundRequest request;
            sub_45390(&request);
            request.id = 3067;
            request.volume = 0.8f;
            dword_4E8CB0 = sub_45820(&request);
        }
    } else if (dword_4E8CB0 >= 0) {
        sub_45460(dword_4E8CB0);
        dword_4E8CB0 = -1;
    }
    if (dword_74C708)
        return;
    done = 1;
    for (i = 0; i < 20; i++) {
        for (k = 0; k < 3; k++) {
            dword_7A18A0[i].min[k] = FLT_MAX;
            dword_7A18A0[i].max2[k] = -FLT_MAX;
        }
    }
    for (i = 0; i < 100; i++) {
        PoolSlot *slot = &dword_74C70C[i];
        int owner = dword_7A1620[i];
        SlotDef *def = &dword_4E89B8[dword_7A18A0[owner].kind];
        Vec3 old;
        if (slot->id != -1) {
            for (k = 0; k < 3; k++) {
                if (dword_7A18A0[owner].min[k] > (&slot->pos.x)[k])
                    dword_7A18A0[owner].min[k] = (&slot->pos.x)[k];
                if ((&slot->pos.x)[k] > dword_7A18A0[owner].max2[k])
                    dword_7A18A0[owner].max2[k] = (&slot->pos.x)[k];
            }
            if (dword_7A18A0[owner].unk36 >= dword_4E8CEC * 60) {
                sub_1844B0(i);
                continue;
            }
        }
        if (slot->id != 0)
            continue;
        vecSet(&old, slot->pos.x, slot->pos.y, slot->pos.z);
        if (def->flags & 1) {
            float left, moved;
            int slopes;
            for (k = i + 1; k < 100; k++) {
                PoolSlot *other = &dword_74C70C[k];
                if (other->id == 0 || other->id == 4) {
                    SlotDef *otherDef = &dword_4E89B8[dword_7A18A0[dword_7A1620[k]].kind];
                    int cells = (otherDef->unk1C + def->unk1C) / 2;
                    if (abs(other->cellX - slot->cellX) <= cells && abs(other->cellZ - slot->cellZ) <= cells) {
                        float reach = (otherDef->unk0C + def->unk0C) * 0.5f;
                        float square = lengthSquared(slot->pos.x - other->pos.x, slot->pos.y - other->pos.y, slot->pos.z - other->pos.z);
                        if (reach * reach > square) {
                            if (other->id == 4) {
                                if ((float)slot->age > dword_4E8CEC * def->life * 0.5f)
                                    slot->id = 4;
                                else {
                                    other->age = 0;
                                    other->id = 0;
                                }
                            } else {
                                float dist = (float)sqrt(square);
                                float near = (otherDef->unk10 + def->unk10) * 0.5f;
                                float high = (otherDef->unk18 + def->unk18) * 0.5f;
                                float low = (otherDef->unk14 + def->unk14) * 0.5f;
                                float push, time;
                                float pushX, pushZ;
                                float d[2];
                                d[0] = (slot->pos.x - other->pos.x) / dist;
                                d[1] = (slot->pos.z - other->pos.z) / dist;
                                if (near > dist) {
                                    push = (high - low) * (dist / near) + low;
                                    pushX = push * d[0];
                                    pushZ = push * d[1];
                                } else {
                                    push = 1.0f - (dist - near) / (reach - near);
                                    pushX = (push * d[0]) * high;
                                    pushZ = (push * d[1]) * high;
                                }
                                time = 1.0f - (float)(other->age + slot->age) / ((otherDef->life + def->life) * dword_4E8CEC);
                                pushX = (time * pushX);
                                pushZ = (time * pushZ);
                                slot->pos.x -= (((1.0f / (float)dword_4E8CEC) * (float)dword_4E7944) * pushX) * slot->unk28;
                                slot->pos.z -= (((1.0f / (float)dword_4E8CEC) * (float)dword_4E7944) * pushZ) * slot->unk28;
                                other->pos.x += (((1.0f / (float)dword_4E8CEC) * (float)dword_4E7944) * other->unk28) * pushX;
                                other->pos.z += (((1.0f / (float)dword_4E8CEC) * (float)dword_4E7944) * other->unk28) * pushZ;
                            }
                        }
                    }
                }
            }
            slopes = dword_7A18A0[dword_7A1620[i]].unk0C;
            if (slopes) {
                int sliding = 0, bit = 1;
                for (k = 0; slopes - bit >= 0; k++, bit <<= 1) {
                    if (slopes & bit) {
                        Slope *slope = &dword_4E8C78[k];
                        float at = slope->x * slot->pos.x + slope->z * slot->pos.z;
                        float time = (1.0f - (float)slot->age / (dword_4E8CEC * def->life)) * slot->unk28;
                        if (at > slope->start - 0.1f) {
                            if (slope->start + 0.1f > at && slope->normal.y != 1.0f) {
                                slot->normal.x = (at - slope->start + 0.1f) * slope->normal.x * 5.0f;
                                slot->normal.y = 1.0f - (at - slope->start + 0.1f) * (1.0f - slope->normal.z) * 5.0f;
                                slot->normal.z = (at - slope->start + 0.1f) * slope->normal.z * 5.0f;
                            } else {
                                slot->normal.x = slope->normal.x;
                                slot->normal.y = slope->normal.y;
                                slot->normal.z = slope->normal.z;
                            }
                            slot->pos.x += ((((1.0f / (float)dword_4E8CEC) * (float)dword_4E7944) * slot->normal.x) * def->unk04) * time;
                            slot->pos.y = slope->height - (at - (slope->x + slope->z) * slope->start) * slot->normal.z;
                            if (slot->normal.y == 1.0f)
                                slot->pos.y = slope->height;
                            slot->pos.z += ((((1.0f / (float)dword_4E8CEC) * (float)dword_4E7944) * slot->normal.z) * def->unk04) * time;
                            if (slot->normal.y != 1.0f)
                                sliding = 1;
                        }
                    }
                }
                if (!sliding) {
                    slot->normal.z = 0.0f;
                    slot->normal.y = 1.0f;
                    slot->normal.x = 0.0f;
                }
            }
            left = 1.0f - (float)slot->age / (dword_4E8CEC * def->life);
            moved = (SQ(old.x - slot->pos.x) + SQ(old.z - slot->pos.z)) * 20000.0f;
            if (moved < 1.0f)
                left *= moved;
            slot->angle += (1.0f / (float)dword_4E8CEC) * slot->turn * (float)dword_4E7944 * left;
            if (slot->angle > 3.1415927f)
                slot->angle -= 6.2831855f;
            else if (slot->angle < -3.1415927f)
                slot->angle += 6.2831855f;
            if (def->flags & 2) {
                if (def->min.x > slot->pos.x)
                    slot->pos.x = def->min.x;
                else if (slot->pos.x > def->max.x)
                    slot->pos.x = def->max.x;
                if (def->min.y > slot->pos.y)
                    slot->pos.y = def->min.y;
                else if (slot->pos.y > def->max.y)
                    slot->pos.y = def->max.y;
                if (def->min.z > slot->pos.z)
                    slot->pos.z = def->min.z;
                else if (slot->pos.z > def->max.z)
                    slot->pos.z = def->max.z;
            }
            slot->age += dword_4E7944;
            if ((float)slot->age > dword_4E8CEC * def->life) {
                slot->id = 4;
                slot->age = (short)(dword_4E8CEC * def->life);
            } else {
                slot->cellX = (int)(slot->pos.x + 4000.0f) & 31;
                slot->cellZ = (int)(slot->pos.z + 4000.0f) & 31;
            }
        }
        if (slot->id == 0) {
            done = 0;
            if (slot->size < 1.0f)
                slot->size += ((1.0f / (float)dword_4E8CEC) * (float)dword_4E7944) * def->unk34;
            if (slot->size > 1.0f)
                slot->size = 1.0f;
        }
    }
    for (i = 0; i < 20; i++) {
        if (dword_7A18A0[i].prop) {
            for (k = 0; k < 3; k++) {
                if (k != 1) {               /* not the height */
                    SlotDef *def = &dword_4E89B8[dword_7A18A0[i].kind];
                    dword_7A18A0[i].min[k] -= def->radius;
                    dword_7A18A0[i].max2[k] += def->radius;
                }
            }
            if (dword_7A18A0[i].unk36 > 0)
                dword_7A18A0[i].unk36 += dword_4E7944;
            if (!dword_7A18A0[i].used)
                dword_7A18A0[i].unk36 = 0;
        }
    }
    sub_1845C0();
    if (done)
        dword_74C708 = 1;
}

/* a tick of the nodes, the flames and the slots */
void sub_187580(void)
{
    float seconds = (1.0f / (float)dword_4E8CEC) * dword_4E794C;
    PoolGroup *group = dword_74C700, *nextGroup;
    Flame *flame, *nextFlame;

    if (!dword_4E7944)
        return;
    dword_74C730++;
    for (; group; group = nextGroup) {
        int index, last;
        nextGroup = group->next;
        index = group->lastNode;
        while ((last = index) != -1) {
            Node *node = &dword_74C714[index];
            int prev = node->prevInGroup;
            int age = dword_74C710 > (unsigned int)index ? index - dword_74C710 + 200 : index - dword_74C710;
            if (age >= 10)
                break;
            node->unk18 += seconds * 0.3f;
            if (node->unk18 > 1.0f) {
                node->unk18 = 1.0f;
                if (age < 5)
                    sub_1830E0(index);
            }
            index = prev;
        }
        index = group->firstNode;
        while (index != -1 && last != -1) {
            Node *node = &dword_74C714[index];
            if (!(node->unk18 > 0.0f))
                break;
            node->unk18 -= seconds * 3.0f;
            if (node->unk18 < 0.0f)
                node->unk18 = 0.0f;
            if (index == last)
                break;
            index = node->nextInGroup;
        }
        if (group->firstNode == -1) {
            group->life--;
            if (group->life <= 0)
                poolFreeGroup(group - dword_74C6F8);
        } else
            group->life = 120;
    }
    for (flame = dword_74C704; flame; flame = nextFlame) {
        nextFlame = flame->next;
        if (flame->node == -1)
            sub_182DE0(flame - dword_74C67C);
        else {
            Node *nodes = dword_74C714;
            int index = flame->node;
            Node *node = &nodes[index];
            int to = flame->speed > 0.0f ? node->prevInGroup : node->nextInGroup;
            if (to != -1 && nodes[to].burnt)
                to = -1;
            if (node->state == 0 || node->state == 4) {
                flame->time += seconds * 15.000001f;
                if (flame->time > 0.5f) {
                    node->state = 1;
                    sub_186480(&node->pos, 1.0f);
                    sub_1832C0(flame, dword_74C730);
                }
            } else if (node->state == 1 && flame->time < 1.0f) {
                flame->time += seconds * 15.000001f;
            } else if (to != -1) {
                float done;
                float at = absFloat(flame->dist) / flame->length;
                Node *before, *behind, *other = &nodes[to];
                flame->time = 0.0f;
                flame->dist += ((1.0f / (float)dword_4E8CEC) * dword_4E794C) * flame->speed;
                if (at > 1.0f)
                    at = 1.0f;
                before = node->nextInGroup != -1 ? &nodes[node->nextInGroup] : node;
                behind = other->prevInGroup != -1 ? &nodes[other->prevInGroup] : other;
                sub_154030(&flame->place[flame->count & 7], at, &before->pos, &node->pos, &other->pos, &behind->pos);
                flame->count++;
                done = absFloat(flame->dist);
                if (done >= flame->length) {
                    int old = flame->node;
                    flame->length = (distance(&other->pos, &node->pos));
                    flame->node = -1;
                    sub_185E80(old);
                    other->burnt = 1;
                    flame->dist = 0.0f;
                    flame->node = to;
                }
                sub_1832C0(flame, dword_74C730);
            } else {
                Vec3 pos;
                pos.x = node->pos.x;
                pos.y = node->pos.y;
                pos.z = node->pos.z;
                sub_182DE0(flame - dword_74C67C);
                sub_185E80(index);
                sub_186480(&pos, 1.0f);
            }
        }
    }
    sub_186990(dword_74C730);
}
