#include <string.h>
#include <math.h>
#include "level.h"
#include "actors.h"
#include "sound.h"
#include "system.h"
#include "game.h"
#include "rooms.h"
#include "effects.h"
#include "loadList.h"
#include "maths.h"
#include "propwall.h"
#include "model.h"
#include "menu.h"
#include "physics.h"
#include "net.h"
#include "capsule.h"
#include "drawcalls.h"
#include "propparts.h"
#include "propcalls.h"
#include "contact.h"
#include "worldcalls.h"
#include "weapons.h"

/* set up of the prop tables, prop lists and model preloading */
extern int dword_4D192C;
extern int dword_7B6258;
extern Prop *dword_7B4FC0[];
extern int dword_7B5840[214], dword_7B6260[214], dword_7B5BA0[214];
extern Prop **dword_715FB4;
extern int dword_72F298, dword_7B54D8;
static int   dword_72F5F8, dword_72F5E0;
static char *dword_72F5F4;                              /* a bit for each prop that is worked on */
void sub_1295A0(void), sub_128FA0(Prop *p);
int bgGetRoomBlock(int room), bgBlockLoaded(int block);
typedef struct PropLink { struct PropLink *next; int unk04; } PropLink;
extern PropLink  dword_716290;
extern struct { int key; int *data; } dword_715FB8[];
#define ALIGN16(n) (((n) + 15) & ~15)
#define RADIANS(a) ((a) * 0.017453292f)
extern Vec3 dword_4D98A0;               /* degrees: how a weapon is turned on a carrier */

/* objectives (?) of a level */

/* counts an item as done if it exists at this difficulty and its handler agrees */
void sub_A05C0(PropSpawnSetup *it)
{
    if ((it->unk00[1] & 0x700) && byte_7DE455 != 10)
        return;
    switch (byte_7DE457) {
    case 0:
        if (!(it->unk00[1] & 0x100))
            return;
        break;
    case 2:
        if (!(it->unk00[1] & 0x400))
            return;
        break;
    default:
        if (!(it->unk00[1] & 0x200))
            return;
        break;
    }
    if (dword_7161C0 && dword_7161C0(it)) {
        int i = it - sub_6A850(dword_79094C)->items;
        dword_72F5EC[i]++;
    }
}

void sub_A0640(int id)
{
    LevelSetup *l = sub_6A850(dword_79094C);
    PropSpawnSetup *items;
    int i;
    if (!l)
        return;
    items = l->items;
    for (i = 0; i < l->numItems; i++) {
        if (items[i].kind == 1 && dword_72F5EC[i] < 1 && id == sub_25FA10(items[i].id))
            sub_A05C0(&items[i]);
    }
}


void sub_A06C0(void)
{
    LevelSetup *l = sub_6A850(dword_79094C);
    PropSpawnSetup *items;
    int i, k;
    if (g_gameFlags & 0x20000000)
        return;
    if (!l || !(items = l->items))
        return;
    for (i = 0; i < l->numItems; i++) {
        if (dword_72F5EC[i] < 1) {
            switch (items[i].kind) {
            case 0:
                for (k = 0; k < g_numPlayers; k++) {
                    Chr *c = g_players[k].prop->data;
                    if (c->node == sub_9CC40(items[i].id))
                        sub_A05C0(&items[i]);
                }
                break;
            case 1:
                break;
            case 2:
                if (sub_B0F60(sub_B2350(items[i].id)))
                    sub_A05C0(&items[i]);
                break;
            case 3:
                if (sub_160E80(items[i].id))
                    sub_A05C0(&items[i]);
                break;
            case 4:
                for (k = 0; k < g_numPlayers; k++)
                    if (g_players[k].prop->roomNum == items[i].id)
                        sub_A05C0(&items[i]);
                break;
            }
        }
    }
}

void sub_A17C0(Prop *p);
int sub_A1AB0(Prop *p, int view)
{
    int lod;
    for (;;) {
        if (p->modelNum == 1876)
            return (p->unk2B4 & 0x40000000) == 0;
        if (p->kind != 0x100000 || !p->unk208)
            break;
        p = p->unk208;
    }
    if (!view)
        return (p->unk2B4 & 0x40000000) == 0;
    if (p->unk031 || !p->unk032 || p->roomNum <= 0 || p->roomNum >= g_numRooms)
        return 0;
    if (p->unk2B4 & 0x80000000)
        sub_A17C0(p);
    lod = (p->unk2B4 >> (2 * view)) & 3;
    if (lod == 2 && (dword_7B0CC0->flags & 4) && (p->unk2B4 & 0x40000000))
        return 0;
    return lod != 0;
}

/* appends a prop to the list of a room, moving the list to the end of the pool when it is full */
static void sub_9E430(int room, Prop *p)
{
    int n = dword_7B54E0[room];
    if (n >= dword_7B5BA0[room]) {
        Prop **old = dword_7B5F00[room];
        int end;
        dword_7B5BA0[room] = ((dword_7B5BA0[room] + 7) & ~7) + 8;
        end = dword_72F298 + dword_7B5BA0[room];
        if (end >= 5325)
            return;
        dword_7B5F00[room] = &dword_715FB4[dword_72F298];
        dword_72F298 = end;
        if (dword_7B5F00[room] && n)
            memcpy(dword_7B5F00[room], old, n * 4);
    }
    dword_7B5F00[room][dword_7B54E0[room]] = p;
    dword_7B54E0[room]++;
}

/* builds the lists of the props that stay in fixed rooms; those come after the rooms' own props */
void sub_9E4B0(void)
{
    int i, k;
    dword_72F298 = 0;
    for (i = 0; i < 214; i++) {
        if (dword_7B5840[i]) {
            dword_7B5F00[i] = &dword_715FB4[dword_72F298];
            dword_72F298 += dword_7B5840[i];
        } else
            dword_7B5F00[i] = 0;
    }
    memcpy(dword_7B5BA0, dword_7B5840, sizeof(dword_7B5BA0));
    memset(dword_7B54E0, 0, sizeof(dword_7B54E0));
    for (i = g_numRooms; i < dword_7B4FAC; i++) {
        Prop *p = &g_props[i];
        if (!(p->flags & 0x80000000) && !(p->kind & 0x2101010) && ((p->def->flags & 7) || p->body))
            for (k = 0; k < p->numRooms; k++)
                sub_9E430(p->rooms[k], p);
    }
    memcpy(dword_7B5840, dword_7B5BA0, sizeof(dword_7B5840));
}

/* builds the per-room lists of props */
void sub_A1EA0(void)
{
    int i;
    dword_72F298 = 0;
    for (i = 0; i <= 213; i++) {
        if (dword_7B6260[i]) {
            dword_7B5F00[i] = &dword_715FB4[dword_72F298];
            dword_72F298 += dword_7B6260[i];
        } else
            dword_7B5F00[i] = 0;
    }
    memcpy(dword_7B5BA0, dword_7B6260, sizeof(dword_7B5BA0));
    memset(dword_7B54E0, 0, sizeof(dword_7B54E0));
    for (i = 0; i < dword_7B4FAC; i++) {
        Prop *p = &g_props[i];
        if ((dword_4D192C || p->kind != 2) && !(p->flags & 0x80000000) && (p->flags & 1)
            && (!p->parent || (p->parent->prop->flags & 0x200001) == 0x200001)) {
            int room = p->roomNum;
            p->obj->unk020[0] = 0;
            p->obj->unk020[1] = 0;
            p->obj->unk020[2] = 0;
            p->obj->unk020[3] = 0;
            sub_9E430(room, p);
        }
    }
    memcpy(dword_7B6260, dword_7B5BA0, sizeof(dword_7B5BA0));
}

/* next prop of a kind after p, wrapping around; kind -1: any but 2 */
Prop *sub_A2C60(Prop *p, int kind)
{
    int laps = 0;
    Prop *q = p;
    Prop *last = &g_props[dword_7B4FAC - 1];
    if (!q)
        q = g_props;
    q++;
    if (q > last) {
        q = g_props;
        laps++;
    }
    do {
        if (q == p)
            break;
        if (q->kind == kind || (kind == -1 && q->kind != 2))
            return q;
        q++;
        if (q > last) {
            q = g_props;
            laps++;
        }
    } while (laps < 4);
    return 0;
}

int sub_A3050(int room, Vec3 *from, Vec3 *way, float radius, int shape, ContactQuery *query, int skipKinds, int without)
{
    int result = 0, i;
    if (room <= g_numRooms) {
    if (g_roomObjs[room]->flags & 0x60)
        result = sub_92360(g_roomObjs[room]->obj, from, way, radius, shape, 0, query, 1, without);
    for (i = 0; i < dword_7B54E0[room]; i++) {
        Prop *p = dword_7B5F00[room][i];
        if (p->obj && !(p->flags & 0x80000000) && (p->flags & 0x60) && !(p->flags & 0x100) && !(p->kind & skipKinds))
            if (sub_92360(p->obj, from, way, radius, shape, 0, query, 1, without))
                result |= 1;
    }
    }
    return result;
}

int *sub_A59F0(int unused, int key, int size)
{
    int i;
    int *r;
    for (i = 0; i < dword_72F5F8; i++)
        if (dword_715FB8[i].key == key && key)
            return dword_715FB8[i].data;
    dword_715FB8[dword_72F5F8].key = key;
    r = memAllocAligned(64, size, 1);
    dword_715FB8[dword_72F5F8].data = r;
    *r = 0;
    dword_72F5F8++;
    return dword_715FB8[dword_72F5F8 - 1].data;
}

void sub_B0590(void), sub_AEAC0(void), sub_B3A50(void), sub_2479D0(void), sub_C2E30(void);
void sub_B2CC0(void), sub_1286D0(void), sub_AE910(void);

__inline int bitIndex(int bit)
{
    int i;
    for (i = 0; i < 32; i++) {
        if (bit == 1)
            return i;
        bit >>= 1;
    }
    return -1;
}

__inline void linksClear(void)
{
    PropLink *l = &dword_716290;
    do {
        l->unk04 = 0;
        l = l->next;
    } while (l);
}

void sub_A5AF0(void)
{
    memset(dword_7B5840, 0, sizeof(dword_7B5840));
    memset(dword_7B6260, 0, sizeof(dword_7B6260));
    dword_7B4FAC = 0;
    dword_7B6258 = 0;
    dword_7B4FA8 = 0;
    dword_7B625C = 0;
    dword_7B65B8 = 0;
    memset(g_props, 0, ALIGN16(dword_72F5E4 * sizeof(Prop)));
    memset(dword_7B4FC0, 0, 0x1C0);
    memset(dword_72F5EC, 0, 0x190);
    dword_72F5E0 = 1;
    linksClear();
    sub_B0590();
    sub_AEAC0();
    sub_B3A50();
    sub_2479D0();
    sub_C2E30();
    sub_17F2F0();
    dword_7B4CC0 = 0;
    dword_7B4CB8 = 0;
    dword_7B54D8 = 0;
    dword_72F5F0 = 0;
    if (dword_715FA8[0])
        dword_715FA8[0](0);
    sub_B2CC0();
    sub_1286D0();
    sub_AE910();
    g_propHandlers[bitIndex(8)][2] = (PropHandler)sub_5CEF0;
}

void sub_B05B0(void), sub_B3BE0(void), sub_248970(void), sub_C3540(void), sub_1806B0(void), debugNull();

void sub_A5C00(void)
{
    dword_72F5E4 = dword_79094C == 101 ? 20 : 550;
    g_props = memAlloc(ALIGN16(dword_72F5E4 * sizeof(Prop)), 1);
    dword_72F5EC = memAlloc(400, 1);
    dword_715FB4 = memAlloc(21312, 1);
    memset(dword_7B54E0, 0, sizeof(dword_7B54E0));
    memset(dword_7B5840, 0, sizeof(dword_7B5840));
    memset(dword_7B6260, 0, sizeof(dword_7B6260));
    sub_B05B0();
    sub_B3BE0();
    sub_248970();
    sub_C3540();
    sub_1806B0();
    debugNull();
    debugNull();
    sub_AEAC0();
    dword_716290.next = 0;
    linksClear();
    dword_72F5F8 = 0;
    if (dword_715FA8[1])
        dword_715FA8[1](0);
    sub_A5AF0();
}

void sub_9E690(Prop *p)
{
    int i;
    for (i = 0; i < dword_7B625C; i++) {
        if (dword_716148[i] == p) {
            memcpy(&dword_716148[i], &dword_716148[i + 1], (dword_7B625C - i) * 4 - 4);
            dword_7B625C--;
            return;
        }
    }
}

/* sets one of the callbacks at 0x154 and keeps the lists of props that have one */
void sub_A5CE0(Prop *p, int which, void *fn)
{
    int i, found;
    p->handlerTime = dword_7DE318;
    p->handler[which] = fn;
    if (which == 0) {
        for (i = 0; i < dword_7B6258; i++) {
            if (dword_7B4FC0[i] == p) {
                if (!fn) {
                    memcpy(&dword_7B4FC0[i], &dword_7B4FC0[i + 1], (dword_7B6258 - i) * 4 - 4);
                    dword_7B6258--;
                }
                return;
            }
        }
        if (fn)
            dword_7B4FC0[dword_7B6258++] = p;
    } else if (which == 8) {
        for (i = 0; i < dword_7B4FA8; i++) {
            if (dword_7161C8[i] == p) {
                if (!fn) {
                    memcpy(&dword_7161C8[i], &dword_7161C8[i + 1], (dword_7B4FA8 - i) * 4 - 4);
                    dword_7B4FA8--;
                }
                return;
            }
        }
        if (fn)
            dword_7161C8[dword_7B4FA8++] = p;
    } else if (which == 9) {
        if (fn) {
            found = 0;
            for (i = 0; i < dword_7B625C; i++)
                if (dword_716148[i] == p)
                    found = 1;
            if (!found)
                dword_716148[dword_7B625C++] = p;
        } else
            sub_9E690(p);
    }
}

void sub_B7DA0(int), sub_36C910(int);

/* models not needed in this mode */
__inline int modelIsUnused(ModelInfo *t)
{
    if (g_gameFlags & 0x40)
        return 0;
    if (dword_79094C == 100 || dword_79094C == 56)
        return 0;
    if (byte_7DE455 != 10 && dword_79094C != 102)
        return 0;
    return t->flags & 0x2000000;
}

__inline ModelInfo *modelGetDef(int model) { return &dword_791D4C[word_78B860[model]]; }

void sub_A5E40(int model)
{
    ModelInfo *t;
    if (model == -1 || model >= 2512)
        return;
    t = &dword_791D4C[word_78B860[model]];
    if (!modelIsUnused(t)) {
        t = modelGetDef(model);
        if (!dword_7DE304)
            sub_63A40(t->tex0, 0);
        else
            sub_63A40(t->tex0, 0);
        if (t->tex1)
            sub_63A40(t->tex1, 0);
        sub_166950(model, t->kind);
        switch (t->kind) {
        case 0x200:
            sub_45590(3065);
            sub_45590(sub_243060());
            sub_45590(3064);
            break;
        case 0x20000:
            sub_B7DA0(model);
            break;
        case 0x40000000:
            sub_36C910(model);
            break;
        }
    }
}

#define NUM_PARTS(obj) (obj)->model->numMatrices


/* detaches a prop from its carrier */
static void sub_A0010(Prop *p)
{
    int i;
    p->node = -1;
    p->parent = 0;
    p->unk134[0] = 0.0f;
    p->unk134[1] = 0.0f;
    p->unk134[2] = 0.0f;
    p->unk134[3] = 0.0f;
    p->unk134[4] = 0.0f;
    p->unk134[5] = 0.0f;
    p->unk128 = 0;
    p->flags &= ~0x40000000;
    if (p->obj && p->obj->mtx)
        for (i = 0; i < NUM_PARTS(p->obj); i++)
            sub_153240(p->obj->mtx + i * 16);
}

/* puts a prop on the list of those in use, and notes that it is drawn in this frame */
static void sub_9FBA0(Prop *p, int i)
{
    p->next = dword_7B4CC0;
    dword_7B4CC0 = p;
    dword_7B54D8++;
    dword_72F5F4[i / 8] |= 1 << (i % 8);
}

/* new matrices for a prop, all without a turn */
static void sub_A00B0(Prop *p)
{
    int i;

    if (!NUM_PARTS(p->obj)) {
        p->obj->mtx = 0;
    } else {
        p->obj->mtx018 = dbAlloc(ALIGN16(NUM_PARTS(p->obj) * 64));
        p->obj->mtx = p->obj->mtx018;
        p->flags &= ~0x100;
    }
    for (i = 0; i < NUM_PARTS(p->obj); i++)
        sub_153240(p->obj->mtx + i * 16);
}

#define ALL_VIEWS (((1 << g_numViews) - 1) & 0xFFFF)
#define SEEN(p) ((p)->unk00C & 0xFFFF)

static __inline int propIsUsed(int i)
{
    int bit = 1 << (i % 8);
    return (((unsigned char *)dword_72F5F4)[i / 8] & bit) != 0;
}
/* NONMATCHING: 19 of 345 instructions (5 without registers), size exact: the zero of the first loop and the second gun have ebp and edi exchanged
   (the second loop decides that: without the test of the bit the zero gets ebp).
   Tested bits, arguments and stores are the same; differential test, seeds 1, 77 and 5303: INCOMPLETE (one run each the same, 8 to 41% executed). 1,000 own runs on made-up
   valid records are the same, 336 of 345 instructions executed; 140 of 149 planted mistakes seen.
   Chooses the props that are worked on in this frame: those that were seen, that move or that ask for it */
void sub_A0130(void)
{
    char used[314];
    int i;

    sub_1295A0();
    dword_72F5F4 = used;
    memset(used, 0, sizeof(used));
    dword_7B4CC0 = 0;
    dword_7B54D8 = 0;
    for (i = 0; i < dword_7B4FAC; i++) {
        Prop *p = &g_props[i];

        if (p->flags & 0x80000000)
            continue;
        p->flags = (p->flags & ~0x200000) | 0x100000;
        p->unk014 = 0;
        p->obj->unk020[0] = 0;
        p->obj->unk020[1] = 0;
        p->obj->unk020[2] = 0;
        p->obj->unk020[3] = 0;
        if (p->flags018 & 4) {
            sub_8E970(p->obj);
            p->flags018 &= ~4;
        }
        if (p->unk01C)
            sub_128FA0(p);
        if (g_gameFlags & 0x20000000) {
            sub_9FBA0(p, i);
            p->room = ALL_VIEWS | p->unk00C;
            p->unk00C = 0;
            continue;
        } else if (p->kind == 8) {
            Chr *chr = p->chr;

            if (chr->index >= g_numPlayers) {
                if ((chr->unkB3C < 1.0f && (p->room & 0xFFFF)) || (netIsActive() && sub_358560(p))) {
                    if (!SEEN(p)) {
                        chr->unkB3C += (1.0f / dword_4E8CEC) * dword_4E794C;
                        p->unk00C |= 1;
                    } else {
                        chr->unkB3C = 0.0f;
                    }
                    if (SEEN(p))
                        chr->flags2C |= 0x10;
                } else if (SEEN(p)) {
                    chr->unkB3C = 0.0f;
                    if (SEEN(p))
                        chr->flags2C |= 0x10;
                }
            } else {
                Player *player = &g_players[chr->index];
                if (player->controller >= 0 && player->view)
                    p->unk00C = p->unk00C | (1 << player->view->num);
                else
                    p->unk00C = p->unk00C | 1;
            }
            {
                Prop *gun = chr->gun[1].prop;
                if (gun) {
                    if (p->unk00C & 0xFFFF)
                        sub_9FBA0(gun, i);
                    gun->room = p->unk00C;
                    gun->unk00C = 0;
                }
            }
            {
                Prop *gun = chr->gun[0].prop;
                if (gun) {
                    if (p->unk00C & 0xFFFF)
                        sub_9FBA0(gun, i);
                    gun->room = p->unk00C;
                    gun->unk00C = 0;
                }
            }
            sub_9FBA0(p, i);
            p->room = p->unk00C;
        } else if (p->kind == 0x20 && p->parent) {
            continue;
        } else if (p->kind == 2) {
            p->room = p->unk00C | ALL_VIEWS;
        } else {
            ModelInfo *def = p->def;

            if (def->flags & 0x20) {
                p->room = p->unk00C;
            } else if (def->flags & 0x200) {
                sub_9FBA0(p, i);
                p->room = p->unk00C | ALL_VIEWS;
                p->unk00C = 0;
                continue;
            } else {
                if ((p->flags018 & 0xC0) || ((def->flags & 0x40) && SEEN(p)) || ((def->flags & 0x80) && (p->unk00C & 0x80000000))
                    || ((def->flags & 0x4000) && p->obj && p->obj->slot[0].anim > 1
                        && (p->obj->slot[0].unk34 != 0.0f || (p->obj->slot[1].anim > 1 && p->obj->slot[1].unk34 != 0.0f)))
                    || ((def->flags & 0x100) && (p->unk00C & 0x40000000)) || ((def->flags & 0x1000) && (p->flags & 0x8000000))
                    || (p->flags & 0x4000000) || (def->unk24 && dword_7DE318 - p->handlerTime > def->unk24)
                    || (p->flags018 & 2) || (p->unk008 & 2)
                    || ((def->flags & 0x800000) && bgBlockLoaded(bgGetRoomBlock(p->roomNum))))
                    sub_9FBA0(p, i);
                p->room = p->unk00C;
            }
        }
        p->unk00C = 0;
    }
    for (i = 0; i < dword_7B4FAC; i++) {
        Prop *p = &g_props[i];
        if (propIsUsed(i)) {
            sub_A00B0(p);
            p->flags &= ~8;
        }
    }
}

/* the matrices of a prop that is carried: that of the part of the carrier that holds it, turned and moved, and for a weapon so that its grip lies there */
void sub_A0860(Prop *p)
{
    ObjInst *obj = p->obj;
    Prop *carrier = p->parent->prop;
    ObjInst *from = carrier->obj;
    Mtx turn, move;
    int node;
    int point;

    if (!(carrier->flags & 0x200000)) {
        if (obj->mtx && obj->model->numMatrices)
            sub_153200(obj->mtx, obj->model->numMatrices);
        return;
    }
    p->flags |= 0x200000;
    if (from == carrier->unk074)
        node = p->node;
    else if ((carrier->flags & 0x1000000) && from == carrier->unk0A4)
        node = p->node;
    else
        node = p->unk130;
    sub_1531D0(obj->mtx, from->mtx + node * 16);
    sub_151790(&turn, p->unk134[0], p->unk134[1], p->unk134[2], RADIANS(p->unk134[3]), RADIANS(p->unk134[4]), RADIANS(p->unk134[5]));
    sub_153650(obj->mtx, &turn);
    sub_153240(&turn);
    switch (p->kind) {
    case 0x10:
    case 0x20:
        if (p->unk128 & 8) {
            point = sub_1B9920((int)p->nodes);
            matFromEuler(&turn, RADIANS(dword_4D98A0.x), RADIANS(dword_4D98A0.y), RADIANS(dword_4D98A0.z));
            if (point != -1) {
                Vec3 *grip = (Vec3 *)sub_12E90(p, point);
                sub_153550(&move, 0.0f - grip->x, 0.0f - grip->y, 0.0f - grip->z);
                sub_153650(&turn, &move);
            }
        } else if (p->unk128 & 1) {
            point = sub_1B9920((int)p->nodes);
            matFromEuler(&turn, 3.1415927f, -1.5707964f, 0.0f);
            if (point != -1) {
                Vec3 *grip = (Vec3 *)sub_12E90(p, point);
                sub_153550(&move, 0.0f - grip->x, 0.0f - grip->y, 0.0f - grip->z);
                sub_153650(&turn, &move);
            }
        } else if (p->unk128 & 2) {
            point = sub_1B98F0((int)p->nodes);
            matFromEuler(&turn, 3.1415927f, -1.5707964f, 0.0f);
            if (point != -1) {
                Vec3 *grip = (Vec3 *)sub_12E90(p, point);
                sub_153550(&move, 0.0f - grip->x, 0.0f - grip->y, 0.0f - grip->z);
                sub_153650(&turn, &move);
            }
        }
        break;
    case 0x40: {
        ObjModel *model = p->obj->model;
        PartPoint *points = ((RoomMesh *)model - model->numParts)->points;

        if (points) {
            matFromEuler(&turn, -0.34906587f, 0.0f, 1.5707964f);
            sub_153550(&move, 0.0f - points->pos.x, 0.0f - points->pos.y, 0.0f - points->pos.z);
            sub_153650(&turn, &move);
        } else {
            sub_151790(&turn, 0.5f, 0.0f, 0.0f, 0.7853982f, -3.1415927f, -1.5707964f);
        }
        break;
    }
    case 1:
        if (p->unk128 & 2) {
            point = sub_1B98F0((int)p->nodes);
            matFromEuler(&turn, 3.1415927f, -1.5707964f, 0.0f);
            if (point != -1) {
                Vec3 *grip = (Vec3 *)sub_12E90(p, point);
                sub_153550(&move, 0.0f - grip->x, 0.0f - grip->y, 0.0f - grip->z);
                sub_153650(&turn, &move);
            }
        }
        break;
    }
    sub_153650(obj->mtx, &turn);
    if (obj->model->numMatrices > 1)
        sub_153190(obj->mtx + 16, obj->mtx, obj->model->numMatrices - 1);
}

/* computes the matrices of a prop */
void sub_A0C50(Prop *p)
{
    ObjInst *obj = p->obj;
    int i;
    if (p->kind == 0x100000) {
        p->flags |= 0x200008;
        return;
    }
    if (obj->mtx) {
        if (p->parent)
            sub_A0860(p);
        else {
            obj->mtx[0] = 3.4028235e38f;
            if (p->handler[2])
                p->handler[2](p, 0);
            else
                propCallHandler(p, 2, 0);
            if (obj->mtx[0] == 3.4028235e38f) {
                for (i = 0; i < NUM_PARTS(obj); i++)
                    sub_153240(obj->mtx + i * 16);
                p->flags = (p->flags & ~8) | 0x200000;
                return;
            }
        }
        p->flags |= 8;
    } else
        p->flags |= 0x200000;
}

/* a carried prop takes over the position of its carrier */
void sub_A2B50(Prop *p)
{
    Prop *c = p->parent->prop;
    ObjInst *obj = p->obj;
    if (!(c->flags & 0x200000)) {
        p->roomNum = c->roomNum;
        p->pos.x = c->pos.x;
        p->pos.y = c->pos.y + 0.75f;
        p->pos.z = c->pos.z;
        p->unk248.x = p->pos.x;
        p->unk248.y = p->pos.y;
        p->unk248.z = p->pos.z;
    } else {
        p->pos.x = c->pos.x;
        p->pos.y = c->pos.y;
        p->pos.z = c->pos.z;
        p->unk0C0 = c->unk0C0;
        p->heading = c->heading;
        p->unk0C8 = c->unk0C8;
        p->unk248.x = obj->mtx[12];
        p->unk248.y = obj->mtx[13];
        p->unk248.z = obj->mtx[14];
        p->roomNum = c->roomNum;
    }
}


static void sub_A64D0(Prop *p, int moved)
{
    Mtx mtx;
    int i;
    if (p->numEmitters) {
        sub_A14B0(&mtx, p, 1, 0);
        for (i = 0; i < p->numEmitters; i++)
            if (p->emitters[i])
                sub_10ECD0(p, p->emitters[i], &mtx, moved);
    }
}

#define NUM_A(m)        (m)->unk52
#define NUM_C(m)        (m)->numPanes
#define NUM_EMITTERS(m) (m)->numEmitters
#define NUM_E(m)        (m)->unk5A
#define WALLS(m)        (m)->unk7C
#define PIECES_A(m)     (m)->unk80
#define PIECES_C(m)     ((m)->panes)
#define EMITTER_DEFS(m) (m)->unk88

#define BLOCK_SIZE 0x19000                                  /* bytes in each block after its PropLink */

/* zeroed memory from a chain of blocks that lasts as long as the level */
char *sub_9EED0(int size)
{
    PropLink *l = &dword_716290;
    char *data;
    if (size > BLOCK_SIZE)
        return 0;
    while (BLOCK_SIZE - l->unk04 < size) {
        if (l->next)
            l = l->next;
        else {
            l->next = memAlloc(BLOCK_SIZE + 16, 1);
            l = l->next;
            l->next = 0;
            l->unk04 = 0;
        }
    }
    data = (char *)(l + 1) + l->unk04;
    l->unk04 += size;
    memset(data, 0, size);
    return data;
}

/* gives a prop its own copies of the pieces of its model, or pointers to the shared ones if it cannot move */
static void sub_9EF60(Prop *p)
{
    int numA = 0, numWalls = 0, numPoints = 0, numC = 0, numCPoints = 0, numEmitters = 0, numE = 0;
    int shared = p->kind == 2 && dword_79094C != 100;
    int i, size;
    char *data;
    for (i = 0; i < MODEL(p->obj)->numParts; i++) {
        RoomMesh *m = PART(p->obj, i);
        int k;
        numA += NUM_A(m);
        numWalls += m->unk50;
        for (k = 0; k < m->unk50; k++) {
            Wall *wall = WALLS(m)[k];
            numPoints += wall->numPoints;
        }
        numC += NUM_C(m);
        for (k = 0; k < NUM_C(m); k++)
            numCPoints += PIECES_C(m)[k]->numCorners;
        numEmitters += NUM_EMITTERS(m);
        numE += NUM_E(m);
    }
    size = (numEmitters + numE + numC + numWalls + numA) * 4;
    if (!shared)
        size += numC * 64 + (numWalls + numA) * 60 + numCPoints * 28 + numPoints * 24;
    size += numE * 32;
    if (!size)
        return;
    data = sub_9EED0(size);
    p->flags |= 0x800;
    p->unk1F4 = (Piece **)data;
    data += numA * 4;
    p->unk1F0 = (Wall **)data;
    data += numWalls * 4;
    p->panes = (Pane **)data;
    data += numC * 4;
    p->unk01C = numC;
    p->numUnk1F0 = numWalls;
    p->emitters = (Emitter **)data;
    data += numEmitters * 4;
    p->unk1E4 = numA;
    p->numEmitters = numEmitters;
    p->unk1EC = numE;
    p->unk200 = (PropLamp **)data;
    data += numE * 4;
    numA = 0;
    numWalls = 0;
    numC = 0;
    numEmitters = 0;
    numE = 0;
    for (i = 0; i < MODEL(p->obj)->numParts; i++) {
        RoomMesh *m = PART(p->obj, i);
        int k;
        for (k = 0; k < NUM_A(m); k++) {
            if (shared)
                p->unk1F4[numA++] = PIECES_A(m)[k];
            else {
                p->unk1F4[numA++] = (Piece *)data;
                data += 60;
            }
        }
    }
    for (i = 0; i < MODEL(p->obj)->numParts; i++) {
        RoomMesh *m = PART(p->obj, i);
        int k;
        for (k = 0; k < m->unk50; k++) {
            if (shared)
                p->unk1F0[numWalls++] = WALLS(m)[k];
            else {
                unsigned int n;
                p->unk1F0[numWalls] = (Wall *)data;
                data += WALLS(m)[k]->numPoints * 24 + 60;
                for (n = 0; n < WALLS(m)[k]->numPoints; n++)
                    p->unk1F0[numWalls]->points[n].unk14 = WALLS(m)[k]->points[n].unk14;
                numWalls++;
            }
        }
    }
    for (i = 0; i < MODEL(p->obj)->numParts; i++) {
        RoomMesh *m = PART(p->obj, i);
        int k;
        for (k = 0; k < NUM_C(m); k++) {
            if (shared)
                p->panes[numC++] = PIECES_C(m)[k];
            else {
                p->panes[numC++] = (Pane *)data;
                data += PIECES_C(m)[k]->numCorners * 28 + 64;
            }
        }
    }
    for (i = 0; i < MODEL(p->obj)->numParts; i++) {
        RoomMesh *m = PART(p->obj, i);
        int k;
        int def = 0;            /* stays behind after a failure: the next try uses the same definition again */
        for (k = 0; k < NUM_EMITTERS(m); k++) {
            emitterHandleInit(&p->emitters[numEmitters]);
            if (sub_111DF0(&p->emitters[numEmitters], EMITTER_DEFS(m)[def], p, m->matrix)) {
                emitterSetFlags2(p->emitters[numEmitters], 1, 0);
                p->flags &= ~0x80000;
                numEmitters++;
                def++;
            } else
                p->numEmitters--;
        }
    }
    for (i = 0; i < MODEL(p->obj)->numParts; i++) {
        RoomMesh *m = PART(p->obj, i);
        int k;
        for (k = 0; k < NUM_E(m); k++) {
            p->unk200[numE++] = (PropLamp *)data;
            data += 32;
        }
    }
}


__inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* the heading of a matrix */
__inline float matGetYaw(float *m)
{
    float yaw;
    float pitch = (float)atan2(-m[9], (float)sqrt(m[10] * m[10] + m[8] * m[8]));
    float c = (float)cos(pitch);
    yaw = 0.0f;
    if (absf(c) > 0.0001f)
        yaw = (float)atan2(1.0f / c * m[8], 1.0f / c * m[10]);
    return yaw;
}

/* moves the prop's copies of the solid pieces of its model to where it is; usePart: with the matrix of the part first */
void sub_A5F40(Prop *p, int usePart)
{
    Mtx m;
    int i, k, n;
    if (!p->unk1F4)
        return;
    n = 0;
    sub_A14B0(&m, p, 1, 0);
    for (i = 0; i < MODEL(p->obj)->numParts; i++) {
        RoomMesh *part = PART(p->obj, i);
        for (k = 0; k < NUM_A(part); k++) {
            Piece *src = PIECES_A(part)[k];
            Piece *d = p->unk1F4[n++];
            float height = src->b.y - src->a.y;
            Vec3 a, b;
            unsigned int offset;
            a.x = src->a.x;
            a.y = src->a.y;
            a.z = src->a.z;
            b.x = src->b.x;
            b.y = src->a.y;
            b.z = src->b.z;
            if (usePart) {
                int matrix = part->matrix;
                if (p->def->flags & 0x40000) {
                    float *pm = p->obj->mtx + matrix * 16;
                    Mtx turn;
                    sub_1534E0(&turn, pm[12], pm[13], pm[14], matGetYaw(pm));
                    matTransformPoint(&turn, &a);
                    matTransformPoint(&turn, &b);
                } else {
                    float *mtx = p->obj->mtx;
                    if (mtx) {
                        matTransformPoint(mtx + matrix * 16, &a);
                        matTransformPoint(p->obj->mtx + matrix * 16, &b);
                    }
                }
            }
            matTransformPoint(&m, &a);
            matTransformPoint(&m, &b);
            d->unk00 = src->unk00;
            d->unk04 = src->unk04;
            offset = (char *)src->unk34 - (char *)PIECES_A(part)[0];
            if (offset < NUM_A(part) * sizeof(Piece))
                d->unk34 = (Piece *)((char *)p->unk1F4[0] + offset);
            offset = (char *)src->unk38 - (char *)PIECES_A(part)[0];
            if (offset < NUM_A(part) * sizeof(Piece))
                d->unk38 = (Piece *)((char *)p->unk1F4[0] + offset);
            d->a.x = a.x;
            d->a.y = a.y;
            d->a.z = a.z;
            d->b.x = b.x;
            d->b.y = b.y + height;
            d->b.z = b.z;
            if (d->b.x > d->a.x) {
                d->minX = d->a.x;
                d->maxX = d->b.x;
            } else {
                d->minX = d->b.x;
                d->maxX = d->a.x;
            }
            if (d->b.z > d->a.z) {
                d->minZ = d->a.z;
                d->maxZ = d->b.z;
            } else {
                d->minZ = d->b.z;
                d->maxZ = d->a.z;
            }
        }
    }
    p->unk1E4 = n;
}

void sub_A6290(Prop *p, int), sub_129920(Prop *p, int), sub_12C1F0(Prop *p, int);
void panesReset(Prop *p);

void sub_A67C0(Prop *p)
{
    int i;
    p->numUnk1F0 = 0;
    p->unk1E4 = 0;
    p->unk01C = 0;
    p->numEmitters = 0;
    p->unk1EC = 0;
    p->unk1F0 = 0;
    p->unk1F4 = 0;
    p->panes = 0;
    p->emitters = 0;
    p->unk200 = 0;
    sub_9EF60(p);
    if (p->kind != 2 || dword_79094C == 100) {
        sub_A5F40(p, 0);
        sub_A6290(p, 0);
        sub_129920(p, 0);
    }
    sub_A64D0(p, 0);
    sub_12C1F0(p, 0);
    for (i = 0; i < p->numUnk1F0; i++)
        p->unk1F0[i]->unk0C = 0;
    panesReset(p);
    p->flag = sub_128320(p);
}

void propClearName(unsigned int id), propLeaveGroup(unsigned int id), sub_129EC0(Prop *p), sub_15BFF0(Prop *p), sub_D2D50(Prop *p);
void sub_227920(Prop *p);

/* removes a prop from the game */
void sub_A7090(Prop *p)
{
    Prop *q, *prev;
    int i, k;
    if (p->handler[12])
        p->handler[12](p, 0);
    q = p->unk208;
    if (q && p->kind != 0x100000) {
        propCallHandler(q, 1, 0);
        sub_A7090(q);
        p->unk208 = 0;
    }
    if (p->id)
        propClearName(p->id);
    propLeaveGroup(p->id);
    p->name = 0;
    prev = (Prop *)&dword_7B4CC0;
    for (q = dword_7B4CC0; q; prev = q, q = q->next) {
        if (q == p) {
            if (p == dword_7B4CB8)
                dword_7B4CB8 = prev;
            prev->next = q->next;
            p->next = 0;
            break;
        }
    }
    p->flags &= 0xFFDFFB8F;
    sub_129EC0(p);
    sub_15BFF0(p);
    sub_D2D50(p);
    sub_227920(p);
    ownerFreeEmitters(p);
    for (i = 0; i < 18; i++) {
        /* sub_A5CE0 with no function */
        p->handlerTime = dword_7DE318;
        p->handler[i] = 0;
        if (i == 0) {
            for (k = 0; k < dword_7B6258; k++) {
                if (dword_7B4FC0[k] == p) {
                    memcpy(&dword_7B4FC0[k], &dword_7B4FC0[k + 1], (dword_7B6258 - k) * 4 - 4);
                    dword_7B6258--;
                    break;
                }
            }
        } else if (i == 8) {
            for (k = 0; k < dword_7B4FA8; k++) {
                if (dword_7161C8[k] == p) {
                    memcpy(&dword_7161C8[k], &dword_7161C8[k + 1], (dword_7B4FA8 - k) * 4 - 4);
                    dword_7B4FA8--;
                    break;
                }
            }
        } else if (i == 9)
            sub_9E690(p);
    }
    if (dword_79094C <= 100) {
        if (p->flags & 0x10000)
            sub_E0520(p);
        sub_1129B0(p);
    }
    if (p->unk074) {
        sub_8E9D0(p->unk074);
        p->unk074 = 0;
    }
    if (p->unk0A4) {
        sub_8E9D0(p->unk0A4);
        p->unk0A4 = 0;
    }
    p->obj = 0;
    if (p->body)
        sub_170ED0(p);
    if (p->flag)
        flagRemove(p->flag);
    if (p->parent)
        sub_A0010(p);
    if (p->sound22C >= 0) {
        sub_45460(p->sound22C);
        p->sound22C = -1;
    }
    if (p->sound228 >= 0) {
        sub_45460(p->sound228);
        p->sound228 = -1;
    }
    p->flags |= 0x80000000;
    p->id = 0;
    dword_7B65B8++;
}

void sub_A8FF0(Prop *p)
{
    sub_A5F40(p, 0);
    sub_A6290(p, 0);
    sub_129920(p, 0);
    sub_A64D0(p, 0);
    sub_12C1F0(p, 0);
}

void sub_9FD60(Prop *p), sub_57040(ObjInst *obj);

/* after a prop was updated: refreshes its rooms, bounds and velocity if it moved */
static void sub_A7360(Prop *p)
{
    int moved = 0, turned = 0;
    int changed = (p->unk008 | p->flags018) & 2;
    if (p->pos.x != p->prevPos.x || p->pos.y != p->prevPos.y || p->pos.z != p->prevPos.z) {
        p->flags018 |= 0x100;
        moved = 1;
    }
    if (p->unk0C0 != p->prevAngles[0] || p->heading != p->prevAngles[1] || p->unk0C8 != p->prevAngles[2])
        turned = 1;
    if (turned || changed) {
        sub_A6530(p);
        if (changed && p->obj && p->obj->partPoints)
            sub_57040(p->obj);
    }
    if (moved || turned || !p->numRooms || changed) {
        sub_9FBE0(p);
        if (p->flags & 0x800) {
            sub_A5F40(p, 1);
            sub_A6290(p, 1);
            sub_129920(p, 1);
            sub_A64D0(p, 1);
            sub_12C1F0(p, 1);
        }
        sub_9FD60(p);
    } else if ((p->unk008 | p->flags018) & 0x80) {
        sub_A5F40(p, 1);
        p->unk008 &= ~0x80;
        p->flags018 &= ~0x80;
    }
    if (p->pos.x != p->prevPos.x || p->pos.z != p->prevPos.z)
        p->unk2B4 |= 0x80000000;
    if (turned) {
        p->flags |= 0x1000;
        p->prevAngles[0] = p->unk0C0;
        p->prevAngles[1] = p->heading;
        p->prevAngles[2] = p->unk0C8;
    }
    p->velocity.x = 0.0f;
    p->velocity.y = 0.0f;
    p->velocity.z = 0.0f;
    if (moved) {
        Vec3 d;
        float rate;
        d.x = p->pos.x - p->prevPos.x;
        d.y = p->pos.y - p->prevPos.y;
        d.z = p->pos.z - p->prevPos.z;
        if (p->kind == 8 || p->kind == 0x10000000) {
            float dist = d.z * d.z + d.y * d.y + d.x * d.x;
            if (dist > 0.0f) {
                Chr *chr;
                if (p->kind == 0x10000000) {
                    MountedGun *m = p->mount;
                    chr = m->owner ? m->owner->chr : 0;
                } else
                    chr = p->chr;
                if (chr)
                    statAdd(48, chr->index, (float)sqrt(dist));
            }
        }
        rate = dword_4E7944 > 0 ? 1.0f / dword_4E794C : 0.0f;
        p->velocity.x = rate * d.x;
        p->velocity.y = rate * d.y;
        p->velocity.z = rate * d.z;
        p->prevPos.x = p->pos.x;
        p->prevPos.y = p->pos.y;
        p->prevPos.z = p->pos.z;
    }
    p->prevFlags = p->flags;
    p->handlerTime = dword_7DE318;
}

void sub_9F5E0(Prop *p), sub_36E430(void);

/* first part of the update of all props */
void sub_A7670(void)
{
    Prop *p;
    PropFn fn;
    sub_A06C0();
    for (p = dword_7B4CB8 = dword_7B4CC0; p; p = dword_7B4CB8 = dword_7B4CB8->next) {
        p->unk008 = p->flags018;
        p->flags018 = 0;
        p->obj->added[0] = 0;
        p->obj->added[1] = 0;
        p->obj->added[2] = 0;
        if (((p->flags & 0x1000000) && p->obj != p->unk0A4)
            || (!(p->flags & 0x1000000) && p->obj != p->unk074 && p->kind == 8))
            sub_9F5E0(p);
        if (p->unk008 & 4)
            sub_8E970(p->obj);
        if (!NUM_PARTS(p->obj))
            p->obj->mtx = 0;
        else {
            p->obj->mtx018 = dbAlloc(ALIGN16(NUM_PARTS(p->obj) * sizeof(Mtx)));
            p->obj->mtx = p->obj->mtx018;
            p->flags &= ~0x100;
        }
        if (!p->parent)
            sub_A0C50(p);
    }
    for (p = dword_7B4CB8 = dword_7B4CC0; p; p = dword_7B4CB8 = dword_7B4CB8->next)
        if (p->parent)
            sub_A0C50(p);
    for (p = dword_7B4CB8 = dword_7B4CC0; p; p = dword_7B4CB8 = dword_7B4CB8->next) {
        if (p->parent)
            continue;
        fn = g_propHandlers[bitIndex(p->kind)][3];
        if (fn)
            fn(p, 0);
        if (p->flags & 0x80000000)
            continue;
        if (p->handler[3])
            p->handler[3](p, 0);
        if (p->flags & 0x80000000)
            continue;
        if (p->handler[5])
            p->handler[5](p, 0);
        if (p->handler[6])
            p->handler[6](p, 0);
    }
    for (p = dword_7B4CB8 = dword_7B4CC0; p; p = dword_7B4CB8 = dword_7B4CB8->next)
        if (p->parent)
            sub_A2B50(p);
    sub_36E430();
}

void sub_3515D0(void), sub_171FB0(void), sub_8C8E0(void);
void sub_13A2C0(struct Message *, Prop *p);

/* second part of the update of all props */
void sub_A7870(void)
{
    Prop *p;
    PropFn fn;
    sub_8C690();
    sub_3515D0();
    sub_171FB0();
    for (p = dword_7B4CB8 = dword_7B4CC0; p; p = dword_7B4CB8 = dword_7B4CB8->next) {
        if (!p->parent) {
            fn = g_propHandlers[bitIndex(p->kind)][4];
            if (fn)
                fn(p, 0);
            if (p->handler[4])
                p->handler[4](p, 0);
            if (p->unk268)
                sub_13A2C0(p->unk268, p);
        }
    }
    for (p = dword_7B4CB8 = dword_7B4CC0; p; p = dword_7B4CB8 = dword_7B4CB8->next) {
        if (p->parent) {
            fn = g_propHandlers[bitIndex(p->kind)][4];
            if (fn)
                fn(p, 0);
            if (p->handler[4])
                p->handler[4](p, 0);
            if (p->flags018 & 1)
                sub_A0010(p);
            p->flags018 |= 2;
        }
    }
    for (dword_7B4CB8 = dword_7B4CC0; dword_7B4CB8; dword_7B4CB8 = dword_7B4CB8->next)
        sub_A7360(dword_7B4CB8);
    sub_8C8E0();
}

extern int dword_7B5180[214];

void sub_A79B0(int room)
{
    int i;
    dword_7B5180[room] = 1;
    for (i = 0; i < dword_7B54E0[room]; i++)
        sub_A2430(dword_7B5F00[room][i]);
}

Prop *sub_9EE00(void);
void *sub_8E4B0(char *name, int), *sub_8E590(char *name, int);

/* sub_A5CE0 with no function */
static __forceinline void handlerClear(Prop *p, int which)
{
    int i;
    p->handlerTime = dword_7DE318;
    p->handler[which] = 0;
    if (which == 0) {
        for (i = 0; i < dword_7B6258; i++) {
            if (dword_7B4FC0[i] == p) {
                memcpy(&dword_7B4FC0[i], &dword_7B4FC0[i + 1], (dword_7B6258 - i) * 4 - 4);
                dword_7B6258--;
                return;
            }
        }
    } else if (which == 8) {
        for (i = 0; i < dword_7B4FA8; i++) {
            if (dword_7161C8[i] == p) {
                memcpy(&dword_7161C8[i], &dword_7161C8[i + 1], (dword_7B4FA8 - i) * 4 - 4);
                dword_7B4FA8--;
                return;
            }
        }
    } else if (which == 9) {
        for (i = 0; i < dword_7B625C; i++) {
            if (dword_716148[i] == p) {
                memcpy(&dword_716148[i], &dword_716148[i + 1], (dword_7B625C - i) * 4 - 4);
                dword_7B625C--;
                return;
            }
        }
    }
}

/* makes a prop: loads the model if necessary and sets every field to its default */
Prop *sub_A6880(int model, Vec3 *pos, Vec3 *rot)
{
    Prop *p = sub_9EE00();
    ModelInfo *t;
    int i;
    p->modelInfo = word_78B860[model];
    t = p->def = &dword_791D4C[p->modelInfo];
    if (!t->header) {
        int flags = t->flags;
        if (dword_79094C == 102 && model >= 1980 && model <= 2165) {
            void *(*load)(char *, int) = sub_12EC0(t) ? sub_8E4B0 : sub_8E590;
            if (model >= 2154)
                p->def->header = load(t->tex0, 2);
            else
                p->def->header = load(t->tex0, 1);
        } else {
            p->def->header = sub_96410(t->tex0, model);
            if (!p->def->header) {
                p->id = 0;
                p->flags |= 0x80000000;
                dword_7B65B8++;
                return 0;
            }
            if (p->def->tex1)
                S32(p->def, 8) = (int)sub_96410(p->def->tex1, model);
            p->def->flags &= ~0x4000000;
        }
        if (p->def->kind == 16)
            sub_8E3D0(1);
        if (!(flags & 0x4000000) || !sub_12EC0(p->def))
            p->def->unk20 = 0;
    }
    p->id = (p->unk088 << 22) | dword_72F5E0;
    if (++dword_72F5E0 & 0xFFC00000)
        dword_72F5E0 = 1;
    p->setup = 0;
    p->modelNum = model;
    if (modelIsUnused(p->def))
        sub_6CDB0(p);
    p->kind = p->def->kind;
    p->nodes = (struct PropNodes *)-1;
    p->unk074 = p->obj = sub_97C00(p, p->def);
    p->unk0A4 = 0;
    p->room = 0;
    p->flags09C = 0;
    p->flags018 = 0;
    p->u0A0.all = 0;
    p->state = 0;
    p->flags = p->kind == 2 ? 0x1061 : 0x1161;
    p->unk014 = 0;
    p->unk0A8.x = pos->x;
    p->unk0AC = pos->y;
    p->unk0A8.z = pos->z;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->prevPos.x = pos->x;
    p->prevPos.y = pos->y;
    p->prevPos.z = pos->z;
    p->unk031 = 0;
    p->roomNum = 0;
    if (rot->x == 0.0f && rot->z == 0.0f)
        p->unk032 = 1;
    else
        p->unk032 = 2;
    p->unk0C0 = rot->x;
    p->heading = rot->y;
    p->unk0C4 = rot->y;
    p->unk0C8 = rot->z;
    p->unk0E0 = 0.0f;
    p->hitPos.y = 0.0f;
    p->hitPos.z = 0.0f;
    p->unk0B4 = 0.0f;
    p->unk0B8 = 0.0f;
    p->unk0BC = 0.0f;
    p->prevAngles[0] = rot->x;
    p->prevAngles[1] = rot->y;
    p->prevAngles[2] = rot->z;
    p->unk0CC = 0.0f;
    p->unk0D0 = 0.0f;
    p->unk134[0] = 0.0f;
    p->unk134[1] = 0.0f;
    p->unk134[2] = 0.0f;
    p->unk134[3] = 0.0f;
    p->unk134[4] = 0.0f;
    p->unk134[5] = 0.0f;
    p->maxHealth = 1.0f;
    p->health = 1.0f;
    p->unk208 = 0;
    p->unk20C = 0;
    p->body = 0;
    p->unk084 = 0;
    p->light = 0;
    p->numRooms = 0;
    p->parent = 0;
    p->unk128 = 0;
    p->node = -1;
    p->unk130 = -1;
    p->unk110 = -1;
    p->unk114 = 0;
    p->player = 0;
    p->unk1DC = 0.5f;
    p->unk270 = -1;
    p->sound228 = -1;
    p->sound22C = -1;
    p->unk2B4 = 0x80000000;
    for (i = 0; i < 9; i++)
        p->closestLight[i] = -1;
    p->life = 0;
    p->handlerTime = dword_7DE318;
    if (p->def->unk24 > 0)
        p->handlerTime -= syncRand() % p->def->unk24;
    for (i = 0; i < 18; i++)
        handlerClear(p, i);
    p->onHit = 0;
    p->unk26C = 0;
    p->useDistanceSq = p->kind == 4 ? 2.5f * 2.5f : 2.35f * 2.35f;
    p->useCosine = 0.2f;
    p->data = 0;
    if (p->def->flags & 0x10)
        sub_966E0(p->obj, 1, 0.0f);
    p->unk1E4 = 0;
    sub_A6530(p);
    p->unk1B4.x = p->centre.x;
    p->unk1B4.y = p->centre.y;
    p->unk1B4.z = p->centre.z;
    p->netId = 0;
    p->flags018 |= 0x20;
    if (dword_79094C == 101 || dword_79094C == 102)
        p->roomNum = 0;
    else {
        sub_9FBE0(p);
        if (p->kind != 2)
            p->roomNum = p->rooms[0];
        else
            p->roomNum = p->modelNum - 2311;
        if (!p->roomNum)
            p->roomNum = p->rooms[0];
    }
    if (dword_79094C != 102) {
        sub_A67C0(p);
        debugNull(p->obj);
    }
    sub_A6530(p);
    return p;
}

void sub_35AA70(int player, unsigned int id);

/* a player uses a prop */
void sub_A0D30(int num, Prop *prop)
{
    Player *player = &g_players[num];
    Prop *user = player->prop;
    sub_35AA70(num, prop->id);
    if (prop->handler[0])
        ((void (*)(Prop *, Prop *))prop->handler[0])(prop, user);
    S32(player, 0x1570) = 1;
    sub_2345D0(prop);
}


/* does a switch answer to a player who only holds the button, or must be told so (guess) */
static __forceinline int keyedIsHeld(KeyedProp *keyed)
{
    return keyed->mode == 4 || (keyed->on && (keyed->flags & 0x20000)) || (!keyed->on && (keyed->flags & 0x10000));
}
/* the button for a keyed object that is held: a new press lets it go, or tells why not; without one, only within 12 ticks of its use (guess) */
static __forceinline void useKeyed(Prop *best, int pressed)
{
    KeyedProp *keyed = best->keyed;
    Chr *chr = dword_7B0C7C->prop->chr;

    if (pressed) {
        if (byte_7DE455 == 3 && chr->team == 2) {
            sub_2321C0(dword_7B0C7C);
            return;
        }
        if (keyed->on && !(keyed->flags & 0x20000)) {
            if (byte_7DE455 == 3)
                sub_2321C0(dword_7B0C7C);
            else
                sub_12D350(dword_7B0C7C->controller, 2, sub_3D7B0(4581), 0.0f);
            return;
        }
        chr->unk9E0 = 0.0f;
        sub_B8C60(best, dword_7B0C7C->prop);
        return;
    }
    if (absf((float)(chr->unk9DC - dword_7DE318)) > 12.0f) {
        chr->unk9E0 = 0.0f;
        return;
    }
    if (absf((float)(chr->unk9DC - keyed->usedTime)) < 12.0f)
        sub_B8C60(best, dword_7B0C7C->prop);
}


/* the button to use things: finds the prop in front of the player that is nearest to him and to the middle of his view, and uses it. Returns 1 when
   there was one */
int sub_A0D90(void)
{
    struct { Prop *prop; float distance, along; } found[20];
    Mtx turn;
    Vec3 eyes, ahead;
    Prop *user, *best;
    int count, pressed, i;
    float least;

    if (dword_7B0C7C->controller < 0 || dword_7B0C7C->prop->health <= 0.0f)
        return 0;
    S32(dword_7B0C7C, 0x1570) = 0;
    if ((dword_7B0C7C->controls.button[2] & sub_42760(dword_7B0C7C->num)) && dword_4E7944) {
        count = 0;
        user = dword_7B0C7C->prop;
        pressed = padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[2];
        eyes.x = dword_7B0C7C->unk0B4.x;
        eyes.y = dword_7B0C7C->unk0B4.y;
        eyes.z = dword_7B0C7C->unk0B4.z;
        sub_153440(&turn, dword_7B0C7C->yaw * 0.017453292f);
        ahead.x = turn.m[2][0];
        ahead.y = turn.m[2][1];
        ahead.z = turn.m[2][2];
        for (i = 0; i < dword_7B6258; i++) {
            Prop *prop = dword_7B4FC0[i];
            int held = 0;

            if (prop->kind == 0x20000 && keyedIsHeld(prop->keyed))
                held = 1;
            if (!pressed && !held)
                continue;
            if (!(prop->flags & 0x80000000) && (prop->flags & 4) && prop->handler[0]) {
                int through, point;
                Prop *between;
                Vec3 at, way, unit, sum;
                float square, distance, along;

                between = 0;
                through = 0;
                point = -1;
                if (prop->kind == 0x20000) {
                    if (prop->keyed->flags & 0x80000)
                        through = 1;                            /* also behind something */
                    point = prop->keyed->unk50;
                }
                if (point >= 0) {
                    Vec3 *place = (Vec3 *)sub_12E90(prop, point);
                    Mtx m;

                    at.x = place->x;
                    at.y = place->y;
                    at.z = place->z;
                    sub_153440(&m, prop->heading * 0.017453292f);
                    matRotateVec(&m, &at);
                    sum.x = prop->pos.x + at.x;
                    sum.y = prop->pos.y + at.y;
                    sum.z = prop->pos.z + at.z;
                    at.x = sum.x;
                    at.y = sum.y;
                    at.z = sum.z;
                } else {
                    sum.x = prop->centre.x + prop->pos.x;
                    sum.y = prop->centre.y + prop->pos.y;
                    sum.z = prop->centre.z + prop->pos.z;
                    at.x = sum.x;
                    at.y = sum.y;
                    at.z = sum.z;
                }
                way.x = at.x - eyes.x;
                way.y = at.y - eyes.y;
                way.z = at.z - eyes.z;
                square = way.z * way.z + way.y * way.y + way.x * way.x;
                if (square > prop->useDistanceSq)
                    continue;
                distance = (float)sqrt(square);
                unit.x = (1.0f / distance) * way.x;
                unit.y = (1.0f / distance) * way.y;
                unit.z = (1.0f / distance) * way.z;
                along = unit.z * ahead.z + unit.y * ahead.y + unit.x * ahead.x;
                if (prop->useCosine > along)
                    continue;
                {
                    int flags = prop->flags, userFlags = user->flags;

                    prop->flags = flags & ~0x20;                /* neither of the two may stop the ray */
                    user->flags &= ~0x20;
                    if (!through)
                        between = sub_88C60(user->roomNum, &eyes, &way, 0, 0, 0, 0, 0x2111070, 0, 0);
                    prop->flags = flags;
                    user->flags = userFlags;
                }
                if (!between && count < 20) {
                    found[count].prop = prop;
                    found[count].distance = distance;
                    found[count].along = along;
                    count++;
                }
            }
        }
        if (count) {
            least = 3.4028235e38f;
            best = 0;
            for (i = 0; i < count; i++) {
                float cost = 1.0f - found[i].along + found[i].distance * 0.2f;

                if (least > cost) {
                    best = found[i].prop;
                    least = cost;
                }
            }
            if (best) {
                if (best->kind == 0x20000 && keyedIsHeld(best->keyed)) {
                    useKeyed(best, pressed);
                } else
                    sub_A0D30(dword_7B0C7C->num, best);
                return 1;
            }
        }
    }
    return 0;
}

/* the middle of a prop; of one that is drawn in front of the camera (?), turned by the view */
void sub_A1450(Vec3 *out, Prop *prop)
{
    out->x = prop->centre.x + prop->pos.x;
    out->y = prop->centre.y + prop->pos.y;
    out->z = prop->centre.z + prop->pos.z;
    if (prop->unk031 == 1)
        matTransformPoint(FIELD(void *, dword_7B0CC0, 0x210), out);
}

/* place of an attachment point of a part */
void sub_A5720(Vec3 *out, Prop *prop, int part, int point)
{
    RoomMesh *mesh = part >= 0 && part < prop->obj->model->numParts ? (RoomMesh *)prop->obj->model + (part - prop->obj->model->numParts) : 0;
    PartPoint *from = &FIELD(PartPoint *, (RoomMesh *)prop->obj->model + (part - prop->obj->model->numParts), 0x78)[point];
    Vec3 pos;
    Mtx m;
    pos.x = from->pos.x;
    pos.y = from->pos.y;
    pos.z = from->pos.z;
    sub_A14B0(&m, prop, 1, 0);
    if (prop->obj->model->numMatrices > 0 && (prop->flags & 8) && (prop->flags & 0x200000))
        matMul(&m, prop->obj->mtx + mesh->matrix * 16, &m);
    matTransformPoint(&m, &pos);
    out->x = pos.x;
    out->y = pos.y;
    out->z = pos.z;
}

/* the same without a direction */
int sub_929C0(ObjInst *obj, Vec3 *pos, float radius, int shape, Prop *other, ContactQuery *query, int glass, int without)
{
    Vec3 way;
    way.x = 0.0f;
    way.y = 0.0f;
    way.z = 0.0f;
    return sub_92360(obj, pos, &way, radius, shape, other, query, glass, without);
}


static __inline float mirrorAt(float a, float plane)
{
    return plane - (a - plane);
}

/* The matrix of a prop, with its place or only the turn. mirror: number of a plane of it, by which it is mirrored; 0 none */
void sub_A14B0(Mtx *matrix, Prop *prop, int place, int mirror)
{
    int index = mirror - 1;
    float *plane = prop->unk2B8;
    Mtx scale;

    mirror = (prop->unk2B4 >> (mirror * 2)) & 3;            /* from here on: the axis of the plane, 1 to 3 */
    if (!prop->unk032) {
        sub_153240(matrix);
        return;
    }
    if (prop->flags & 0x1000) {
        prop->flags &= ~0x1000;
        switch (prop->unk032) {
        case 3:
            if (prop->parent && prop->parent->prop->unk032 == 2)
                matFromEuler(prop->matrix, RADIANS(prop->unk0C0), RADIANS(prop->heading), RADIANS(prop->unk0C8));
            else
                sub_153440(prop->matrix, RADIANS(prop->heading));
            break;
        case 2:
            matFromEuler(prop->matrix, RADIANS(prop->unk0C0), RADIANS(prop->heading), RADIANS(prop->unk0C8));
            break;
        case 1:
            sub_153440(prop->matrix, RADIANS(prop->heading));
            break;
        }
        if (prop->flags & 0x20000000) {
            sub_153600(&scale, -1.0f, 1.0f, 1.0f);
            sub_153650(prop->matrix, &scale);
        }
    }
    sub_1531D0(matrix, prop->matrix);
    switch (mirror) {
    case 0:
        if (place)
            matSetPosition((float *)matrix, prop->pos.x, prop->pos.y, prop->pos.z);
        break;
    case 1:
        sub_153600(&scale, -1.0f, 1.0f, 1.0f);
        matMul(matrix, matrix, &scale);
        if (place)
            matSetPosition((float *)matrix, mirrorAt(prop->pos.x, plane[index]), prop->pos.y, prop->pos.z);
        break;
    case 2:
        sub_153600(&scale, 1.0f, -1.0f, 1.0f);
        matMul(matrix, matrix, &scale);
        if (place)
            matSetPosition((float *)matrix, prop->pos.x, mirrorAt(prop->pos.y, plane[index]), prop->pos.z);
        break;
    case 3:
        sub_153600(&scale, 1.0f, 1.0f, -1.0f);
        matMul(matrix, matrix, &scale);
        if (place)
            matSetPosition((float *)matrix, prop->pos.x, prop->pos.y, mirrorAt(prop->pos.z, plane[index]));
        break;
    }
}

/* the highest floor that the props of a room have under a place; when there is none, those that stand in no room (213) */
/* NONMATCHING: 8 of 124 instructions: the two addresses of the room's list are in each other's register. Differential test: INCOMPLETE with seeds 1, 77 and 5303
   (instruction and memory limit; 54% executed, 9 runs the same, none different) */
float sub_A46A0(int room, Vec3 *pos, Wall **wall, Prop **on)
{
    float best = -3.4028235e38f;
    Wall *found = 0;
    Prop *prop = 0;
    int i;

    for (i = 0; i < dword_7B54E0[room]; i++) {
        Prop *p = dword_7B5F00[room][i];
        if (p->unk1F0 && (p->def->flags & 6) && (p->flags & 0x40) && !(p->flags & 0x80000000)) {
            Wall *under;
            float y = sub_C38F0(p->numUnk1F0, p->unk1F0, p->obj->shownParts, pos, 0.0f, &under);
            if (y > best) {
                best = y;
                found = under;
                prop = p;
            }
        }
    }
    if (!prop) {
        for (i = 0; i < dword_7B54E0[213]; i++) {
            Prop *p = dword_7B5F00[213][i];
            if (p->unk1F0 && (p->def->flags & 6) && (p->flags & 0x40) && !(p->flags & 0x80000000)) {
                Wall *under;
                float y = sub_C38F0(p->numUnk1F0, p->unk1F0, p->obj->shownParts, pos, 0.0f, &under);
                if (y > best) {
                    best = y;
                    found = under;
                    prop = p;
                }
            }
        }
    }
    if (wall)
        *wall = found;
    if (on)
        *on = prop;
    return best;
}

extern Prop **dword_7B5B9C;             /* props that are drawn later, and how many */
extern int dword_7B4FB0;
void  sub_1B90A0(Prop *prop, int pass);
void  sub_1265B0(ChrFx *fx, int pass);


/* the part of the screen for a prop: of its room, or all; not 0: it is not seen */
static __forceinline int propHidden(Prop *prop)
{
    if (prop->roomNum > 0 && prop->roomNum <= 200)
        return prop->flags & 0x800000;
    prop->unk118[0] = (float)dword_7E71C8->x0;
    prop->unk118[1] = (float)dword_7E71C8->y0;
    prop->unk118[2] = (float)dword_7E71C8->x1;
    prop->unk118[3] = (float)dword_7E71C8->y1;
    prop->flags = prop->flags & ~0x802000 | 0x400000;
    return prop->flags & 0x800000;
}

/* draws a prop when it is on the screen */
void sub_A2740(Prop *prop, int pass)
{
    int seen;

    prop->unk00C |= 0x80000000;
    if (dword_7B0CC0->room == prop->roomNum)
        prop->unk00C |= 0x40000000;
    if (prop->modelNum != 1876 && prop->kind == 0x100000 && prop->unk208)
        seen = sub_A1AB0(prop->unk208, 0);
    else
        seen = !(prop->unk2B4 & 0x40000000);
    if (!seen)
        return;
    if (propHidden(prop) || (prop->obj->unk1F6 & 8))
        return;
    sub_1A010((int)prop->unk118[0], (int)prop->unk118[1], (int)prop->unk118[2], (int)prop->unk118[3]);
    if (prop->kind == 0x20)
        sub_1B90A0(prop, pass);
    else if (prop->kind == 8)
        sub_1265B0(&prop->chr->fx, pass);
    if (prop->room & 0x2000000) {
        if (dword_7B5B9C) {
            dword_7B5B9C[dword_7B4FB0] = prop;
            dword_7B4FB0++;
            prop->room = prop->room & ~0x2000000 | 0x4000000;
        }
    } else if (!(prop->obj->unk1F6 & 8))
        sub_8F950(prop->obj, pass, 0);
    if (prop->kind == 8)
        debugNull(&prop->chr->fx, pass);
}

/* draws the props of a room. pass 0 is the solid one; a room with flag 1 or 2 has parts of its props drawn once more, three times (light?) */
void sub_A2900(int room, int pass)
{
    int i, k, old;

    for (i = 0; i < dword_7B54E0[room]; i++) {
        Prop *prop = dword_7B5F00[room][i];

        if (prop->roomNum > 0 && prop->roomNum <= 200 && (prop->flags & 0x800000))
            continue;
        if (prop->obj->unk1F6 & 8)
            continue;
        if (!(prop->flags & 0x200000))
            prop->unk00C |= 1 << dword_7B0CC0->num;
        else
            sub_A1B80(prop);
    }
    if (g_rooms[room].flags & 3) {
        if (pass == 0) {
            old = stateGet(6);
            if (old == 0x900)
                stateSet(6, 0x901);
        }
        for (i = 0; i < dword_7B54E0[room]; i++) {
            Prop *prop = dword_7B5F00[room][i];

            if (!propHidden(prop) && !(prop->obj->unk1F6 & 8)) {
                sub_1A010((int)prop->unk118[0], (int)prop->unk118[1], (int)prop->unk118[2], (int)prop->unk118[3]);
                for (k = 1; k < 4; k++)
                    if (sub_A1AB0(prop, k))
                        sub_8F950(prop->obj, pass, k);
            }
        }
        if (pass == 0 && old == 0x900)
            stateSet(6, 0x900);
    }
    for (i = 0; i < dword_7B54E0[room]; i++)
        sub_A2740(dword_7B5F00[room][i], pass);
}


/* the contacts of a ball with the parts of a prop go into the query; returns the numbers of points, joined with "or" */
int sub_A5070(Prop *other, Vec3 *pos, float radius, int shape, Prop *prop, ContactQuery *query)
{
    ObjInst *obj = other->obj;
    ObjModel *model = obj->model;
    RoomMesh *mesh = (RoomMesh *)model - model->numParts;
    float depth = 0.0f;
    int i, moves, result = 0;
    Mtx turn, m;
    Vec3 point, normal;

    sub_A14B0(&turn, other, 0, 0);
    moves = model->numMatrices > 0 && (other->flags & 8) && (other->flags & 0x200000);
    for (i = 0; i < model->numParts; i++, mesh++) {
        if ((mesh->unk60[0] || mesh->unk60[1] || mesh->unk60[2]) && (!mesh->parts || (mesh->parts & obj->shownParts))) {
            Vec3 at;
            int n, number = mesh->matrix;

            if (number >= 0 && moves)
                matMul(&m, obj->mtx + number * 16, &turn);
            else
                sub_1531D0(&m, &turn);
            at.x = mesh->centre.x;
            at.y = mesh->centre.y;
            at.z = mesh->centre.z;
            matTransformPoint(&m, &at);
            at.x = other->pos.x + at.x;
            at.y = other->pos.y + at.y;
            at.z = other->pos.z + at.z;
            n = sub_4FE00(pos, radius, &at, &mesh->half, (float *)&m, &point, &normal, &depth);
            if (n) {
                Contact *c = contactAlloc();
                if (c) {
                    sub_1665F0(c, &point, &normal, 0.0f, depth, shape, other, prop, -1);
                    contactPush(&query->first, c);
                    result |= n;
                }
            }
        }
    }
    return result;
}

/* the contacts of a box with the parts of a prop go into the query; returns the numbers of points, joined with "or" */
int sub_A5290(Prop *other, Vec3 *pos, Vec3 *half, float *matrix, int shape, Prop *prop, ContactQuery *query)
{
    ObjInst *obj = other->obj;
    ObjModel *model = obj->model;
    RoomMesh *mesh = (RoomMesh *)model - model->numParts;
    int i, moves, result = 0;
    Mtx turn, m;
    Vec3 points[8], normal;
    float depths[8];

    sub_A14B0(&turn, other, 0, 0);
    moves = model->numMatrices > 0 && (other->flags & 8) && (other->flags & 0x200000);
    for (i = 0; i < model->numParts; i++, mesh++) {
        if ((mesh->unk60[0] || mesh->unk60[1] || mesh->unk60[2]) && (!mesh->parts || (mesh->parts & obj->shownParts))) {
            Vec3 at;
            int n, k, number = mesh->matrix;

            if (number >= 0 && moves)
                matMul(&m, obj->mtx + number * 16, &turn);
            else
                sub_1531D0(&m, &turn);
            at.x = mesh->centre.x;
            at.y = mesh->centre.y;
            at.z = mesh->centre.z;
            matTransformPoint(&m, &at);
            at.x = other->pos.x + at.x;
            at.y = other->pos.y + at.y;
            at.z = other->pos.z + at.z;
            n = sub_50630(&at, &mesh->half, (float *)&m, pos, half, matrix, points, &normal, depths, 8, 3);
            for (k = 0; k < n; k++) {
                Contact *c = contactAlloc();
                if (c) {
                    sub_1665F0(c, &points[k], &normal, 0.0f, depths[k], shape, other, prop, -1);
                    contactPush(&query->first, c);
                    result |= n;
                }
            }
        }
    }
    return result;
}

/* the contacts of a box with round edges (guess) with the parts of a prop go into the query; returns the numbers of points, joined with "or" */
int sub_A54E0(Prop *other, Vec3 *pos, Vec3 *half, float *matrix, int shape, Prop *prop, ContactQuery *query)
{
    ObjInst *obj = other->obj;
    ObjModel *model = obj->model;
    RoomMesh *mesh = (RoomMesh *)model - model->numParts;
    int i, moves, result = 0;
    Mtx turn, m;
    Vec3 points[4], normal;
    float depths[4];

    sub_A14B0(&turn, other, 0, 0);
    moves = model->numMatrices > 0 && (other->flags & 8) && (other->flags & 0x200000);
    for (i = 0; i < model->numParts; i++, mesh++) {
        if ((mesh->unk60[0] || mesh->unk60[1] || mesh->unk60[2]) && (!mesh->parts || (mesh->parts & obj->shownParts))) {
            Vec3 at;
            int n, k, number = mesh->matrix;

            if (number >= 0 && moves)
                matMul(&m, obj->mtx + number * 16, &turn);
            else
                sub_1531D0(&m, &turn);
            at.x = mesh->centre.x;
            at.y = mesh->centre.y;
            at.z = mesh->centre.z;
            matTransformPoint(&m, &at);
            at.x = other->pos.x + at.x;
            at.y = other->pos.y + at.y;
            at.z = other->pos.z + at.z;
            n = sub_52DE0(&at, &mesh->half, (float *)&m, pos, half, matrix, points, &normal, depths, 4, 3);
            for (k = 0; k < n; k++) {
                Contact *c = contactAlloc();
                if (c) {
                    sub_1665F0(c, &points[k], &normal, 0.0f, depths[k], shape, other, prop, -1);
                    contactPush(&query->first, c);
                    result |= n;
                }
            }
        }
    }
    return result;
}

static __inline float ABSF(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* the corners of the box of a prop, large enough for its pictures in the mirrors as well */
void sub_A1FA0(Prop *prop, Vec4 *corners)
{
    Vec3 least, most;
    int mirror;

    most.x = prop->pos.x + prop->centre.x;
    least.x = most.x;
    most.y = prop->centre.y + prop->pos.y;
    least.y = most.y;
    most.z = prop->pos.z + prop->centre.z;
    least.z = most.z;
    for (mirror = 1; mirror < 4; mirror++) {
        if (sub_A1AB0(prop, mirror)) {
            float *plane = &prop->unk2B8[mirror - 1];
            Vec3 at;

            switch ((prop->unk2B4 >> (mirror * 2)) & 3) {
            case 0:
                at.x = prop->pos.x + prop->centre.x;
                at.y = prop->centre.y + prop->pos.y;
                at.z = prop->pos.z + prop->centre.z;
                break;
            case 1:
                at.x = *plane - (prop->pos.x - *plane) - prop->centre.x;
                at.y = prop->centre.y + prop->pos.y;
                at.z = prop->pos.z + prop->centre.z;
                break;
            case 2:
                at.y = *plane - (prop->pos.y - *plane);
                at.x = prop->pos.x + prop->centre.x;
                at.y -= prop->centre.y;
                at.z = prop->pos.z + prop->centre.z;
                break;
            case 3:
                at.z = *plane - (prop->pos.z - *plane);
                at.x = prop->pos.x + prop->centre.x;
                at.y = prop->centre.y + prop->pos.y;
                at.z -= prop->centre.z;
                break;
            }
            if (least.x > at.x)
                least.x = at.x;
            if (at.x > most.x)
                most.x = at.x;
            if (least.y > at.y)
                least.y = at.y;
            if (at.y > most.y)
                most.y = at.y;
            if (least.z > at.z)
                least.z = at.z;
            if (at.z > most.z)
                most.z = at.z;
        }
    }
    corners[0].x = least.x - prop->unk1C0.x;
    corners[0].y = least.y - prop->unk1C0.y;
    corners[0].z = least.z - prop->unk1C0.z;
    corners[1].x = prop->unk1C0.x + most.x;
    corners[1].y = corners[0].y;
    corners[1].z = corners[0].z;
    corners[2].x = corners[0].x;
    corners[2].y = most.y + prop->unk1C0.y;
    corners[2].z = corners[0].z;
    corners[3].x = corners[1].x;
    corners[3].y = corners[2].y;
    corners[3].z = corners[0].z;
    corners[4].x = corners[0].x;
    corners[4].y = corners[0].y;
    corners[4].z = prop->unk1C0.z + most.z;
    corners[5].x = corners[1].x;
    corners[5].y = corners[0].y;
    corners[5].z = corners[4].z;
    corners[6].x = corners[0].x;
    corners[6].y = corners[2].y;
    corners[6].z = corners[4].z;
    corners[7].x = corners[1].x;
    corners[7].y = corners[2].y;
    corners[7].z = corners[4].z;
}

void sub_862C0(Prop *prop);                                 /* sets Prop.unk118 */
/* three arguments in the original's call; with a third parameter the definition in occlude.c does not match */
int  sub_8C020();                                          /* reads two arguments, but the caller pushes a third */

/* works out whether a prop can be seen, and sets its flags: 0x400000 in the view, 0x800000 not; 1 = outside the view. */
int sub_A2430(Prop *prop)
{
    Vec4 corners[8], seen[8];
    int i, hidden, inside;

    if (!prop->numRooms) {
        sub_9FBE0(prop);
        if (!prop->numRooms) {
            prop->flags |= 0x802000;
            return 1;
        }
    }
    sub_862C0(prop);
    sub_A1FA0(prop, corners);
    if (prop->kind != 2 && sub_8C020((Vec3 *)&corners[0], (Vec3 *)&corners[7], prop->unk088) < 0) {
        prop->flags |= 0x800000;
        return 1;
    }
    hidden = prop->kind != 2;
    for (i = 0; i < 8; i++) {
        matTransformPoint4(dword_7B0CC0->mtx20C, (Vec3 *)&corners[i], &seen[i]);
        if (seen[i].w >= 0.0f)
            hidden = 0;
    }
    if (hidden) {
        prop->flags |= 0x802000;
    } else {
        inside = prop->kind == 2;
        if (prop->kind != 2) {
            /* corners on each side of the area drawn: before it, level with it, behind it */
            int column[3] = { 0, 0, 0 }, row[3] = { 0, 0, 0 };

            for (i = 0; i < 8; i++) {
                float depth = ABSF(seen[i].w);
                float scale = depth > 0.0f ? 1.0f / depth : 0.0f;
                float x = seen[i].x * dword_7E71C8->halfWidth * scale + dword_7E71C8->cx;
                float y = dword_7E71C8->cy - seen[i].y * dword_7E71C8->halfHeight * scale;

                if (prop->unk118[0] > x)
                    column[0] = 1;
                else if (x > prop->unk118[2])
                    column[2] = 1;
                else
                    column[1] = 1;
                if (prop->unk118[1] > y)
                    row[0] = 1;
                else if (y > prop->unk118[3])
                    row[2] = 1;
                else
                    row[1] = 1;
                if ((column[1] || (column[0] && column[2])) && (row[1] || (row[0] && row[2]))) {
                    inside = 1;
                    break;
                }
            }
        }
        if (inside) {
            prop->flags |= 0x400000;
            prop->unk00C |= 1 << dword_7B0CC0->num;
            for (i = 0; i < 8; i++) {
                float limit = ABSF(seen[i].w) * 2.0f;

                if (seen[i].w < 0.0f || seen[i].x < 0.0f - limit || seen[i].x >= limit || seen[i].y < 0.0f - limit || seen[i].y >= limit) {
                    prop->flags |= 0x400000;
                    break;
                }
            }
            if (!(prop->flags & 0x200000))
                sub_A1DC0(prop);
            prop->flags &= ~0x802000;
        } else {
            prop->flags |= 0x800000;
        }
    }
    return (prop->flags & 0x800000) != 0;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* the part of the screen that the box round a prop covers: box is left, top, right, bottom. Returns how large it seems:
   the mean of one over the distance of its corners, at most 1 each */
float sub_A22A0(Prop *prop, float *box)
{
    Vec4 corners[8], seen[8];
    float size = 0.0f;
    int i;

    sub_A1FA0(prop, corners);
    box[0] = 10000.0f;
    box[1] = 10000.0f;
    box[2] = 0.0f;
    box[3] = 0.0f;
    for (i = 0; i < 8; i++) {
        float depth, scale, x, y;

        matTransformPoint4(dword_7B0CC0->mtx20C, (Vec3 *)&corners[i], &seen[i]);
        depth = ABSF(seen[i].w);
        scale = depth > 0.0f ? 1.0f / depth : 0.0f;
        size += MIN(scale, 1.0f) * 0.125f;
        x = seen[i].x * dword_7E71C8->halfWidth * scale + dword_7E71C8->cx;
        y = dword_7E71C8->cy - seen[i].y * dword_7E71C8->halfHeight * scale;
        if (box[0] > x)
            box[0] = x;
        if (x > box[2])
            box[2] = x;
        if (box[1] > y)
            box[1] = y;
        if (y > box[3])
            box[3] = y;
    }
    return size;
}

void  sub_9A060(Prop *prop), sub_116130(Prop *prop);

/* a prop that was not drawn gets its matrices, without time going on */
void sub_A1DC0(Prop *prop)
{
    if (prop->flags & 0x100000) {
        int   ticks = dword_4E7944;
        float time = dword_4E794C;

        if (!prop->obj->model->numMatrices) {
            prop->obj->mtx = 0;
        } else {
            prop->obj->mtx018 = dbAlloc((prop->obj->model->numMatrices * 64 + 15) & ~15);
            prop->obj->mtx = prop->obj->mtx018;
            prop->flags &= ~0x100;
        }
        if (prop->unk008 & 4)
            sub_8E970(prop->obj);
        dword_4E7944 = 0;
        dword_4E794C = 0.0f;
        sub_A0C50(prop);
        if (prop->kind == 8)
            sub_9A060(prop);
        dword_4E7944 = ticks;
        dword_4E794C = time;
    }
    if (dword_79094C == 100 && prop->kind == 2)
        sub_116130(prop);
}

/* do the boxes round two props touch? */
int sub_9E960(Prop *a, Prop *b)
{
    Vec3 leastA, mostA, leastB, mostB;
    float ax = a->centre.x + a->pos.x, ay = a->centre.y + a->pos.y, az = a->centre.z + a->pos.z;
    float bx = b->centre.x + b->pos.x, by = b->centre.y + b->pos.y, bz = b->centre.z + b->pos.z;

    leastA.x = ax - a->unk1C0.x;
    leastA.y = ay - a->unk1C0.y;
    leastA.z = az - a->unk1C0.z;
    mostA.x = a->unk1C0.x + ax;
    mostA.y = a->unk1C0.y + ay;
    mostA.z = a->unk1C0.z + az;
    leastB.x = bx - b->unk1C0.x;
    leastB.y = by - b->unk1C0.y;
    leastB.z = bz - b->unk1C0.z;
    mostB.x = b->unk1C0.x + bx;
    mostB.y = b->unk1C0.y + by;
    mostB.z = b->unk1C0.z + bz;
    return sub_47560(&leastA.x, &mostA.x, &leastB.x, &mostB.x);
}

void  sub_389B0();
void  sub_96C20(ObjInst *obj);
void  sub_99160(Prop *prop);
int   sub_8E630(void *mtx, char *model);
void  matMulArray(void *out, void *a, void *b, int count);

/* the matrices of a prop for one view: itself, and up to three times more where it is seen in a mirror (guess) */
void sub_A1B80(Prop *prop)
{
    ObjInst *obj = prop->obj;
    ObjModel *model = obj->model;
    Mtx packed, own, place;
    int i, k;

    if (prop->unk014 & (1 << dword_7B0CC0->num))
        return;
    prop->unk014 |= 1 << dword_7B0CC0->num;
    if (obj->model->unk08) {
        sub_96C20(obj);
        if (g_gameFlags & 0x20000000)
            sub_99160(prop);
    }
    if (obj->prop->kind == 8 && obj->unk008 && (obj->prop->u0A0.all & (1 << dword_7B0CC0->num))) {
        sub_389B0(obj->prop);
        obj->model = obj->unk008;
        obj->mtx = obj->unk014;
    }
    if (obj->mtx) {
        for (i = 0; i < 4; i++)
            if (sub_A1AB0(prop, i))
                obj->unk020[i] = (int)dbAlloc((obj->model->numMatrices * 64 + 15) & ~15);
    } else {
        for (i = 0; i < 4; i++)
            if (sub_A1AB0(prop, i))
                obj->unk020[i] = (int)dbAlloc(64);
    }
    for (i = 0; i < 4; i++) {
        if (sub_A1AB0(prop, i)) {
            Mtx *out = (Mtx *)obj->unk020[i];
            int  scaled = sub_8E630(&packed, (char *)model);

            if (!prop->unk031) {
                sub_A14B0(&own, prop, 1, i);
                matMul(&place, &own, dword_7B0CC0->mtx208);
            } else {
                sub_A14B0(&place, prop, 1, i);
            }
            if (obj->mtx) {
                int count = obj->model->numMatrices;

                if (prop->flags & 8)
                    matMulArray(out, obj->mtx, &place, count);
                else
                    sub_153190(out, &place, count);
                if (scaled)
                    for (k = 0; k < count; k++)
                        matMul(&out[k], &packed, &out[k]);
            } else {
                matMul(out, &packed, &place);
            }
        }
    }
}
