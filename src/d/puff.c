/* Sprite "puffs" (smoke, sparks): a ring of 200 entries linked into one list per type. */
#include <string.h>
#include <math.h>
#include "types.h"
#include "draw.h"
#include "maths.h"
#include "system.h"
#include "actors.h"
#include "game.h"
#include "effects.h"
#include "texture.h"
#include "model.h"
#include "sound.h"
#include "screen.h"
#include "drawcalls.h"
#include "animcalls.h"
#include "drawstate.h"

#define DEG2RAD(d) (0.017453292f * (d))


typedef struct Puff {       /* 0x68 bytes */
    Vec3  pos;
    int   owner;            /* 0C */
    int   unk10;
    int   type;             /* 14 */
    int   state;            /* 18, -1 when unused */
    int   slot;             /* 1C */
    float unk20;
    float unk24;
    Vec3  vel;              /* 28 */
    float angle;            /* 34 */
    float size[4];          /* 38 */
    int   room;             /* 48 looked up in PlayerView.roomVisible, sub_F7E20 */
    int   node, toNode;     /* 4C state 5: the matrices of its owner between which it lies; toNode -1: only the first */
    Vec3  offset;           /* 54 state 5: x up, z along, y how far it is from the first matrix to the second, grows by the seconds;
                               state 6: its place */
    struct Puff *prev;      /* 60 */
    struct Puff *next;      /* 64 */
} Puff;

typedef struct PuffType {   /* 0xEC bytes, 19 at 0x4DFB40 */
    int   filter;           /* 00 -1: not drawn, only heat */
    int   flags;            /* 04 1: drawn with another depth */
    float rise;             /* 08 how fast it goes up, grows with the age */
    float heat;             /* 0C sub_F9450 */
    float size[4];          /* 10 */
    char  unk20[0x20];
    int   numTextures;      /* 40 one after the other from texture on */
    int   texture;          /* 44 */
    int   numColours;       /* 48 */
    Vec4  colour[10];       /* 4C red, green, blue, alpha: 0 to 255 (guess) */
} PuffType;
ASSERT_SIZE(PuffType, 0xEC);

static Puff *g_puffs;
extern int   g_maxPuffs;
static int   g_nextPuff;
extern Puff *dword_739C40[];
extern Puff *dword_739AA0[][3];
extern PuffType unk_4DFB40[19];
extern int dword_739C20[7];     /* puffs in each state */
extern float dword_739C3C;

void  puffFreeOwner(int owner);
void  sub_F9450(int type, float *pos, float depth, float amount);

void puffUnlink(Puff *p)
{
    if (p->state != -1) {
        if (p->prev)
            p->prev->next = p->next;
        else if (p->state == 5)
            dword_739AA0[p->owner][p->slot] = p->next;
        else
            dword_739C40[p->type] = p->next;
        if (p->next)
            p->next->prev = p->prev;
    }
    p->state = -1;
}

void sub_F7690(void)
{
    dword_739C3C += (sub_153BD0() + 0.3f) * dword_4E794C;
    while (dword_739C3C >= 360.0f)
        dword_739C3C -= 360.0f;
}

#define TICK ((1.0f / dword_4E8CEC) * dword_4E794C)

/* moves the puffs at a weapon or a part of a character (state 5): they lie between two of his matrices, or trail behind one. */
void sub_F76F0(int owner, int slot)
{
    Puff *p = dword_739AA0[owner][slot];
    Prop *prop = g_chrs[p->owner].prop;
    PuffType *t = &unk_4DFB40[p->type];
    float dt = TICK;
    Puff *next;
    Mtx m, turn, from, to;
    Vec3 offset, start, end;

    sub_153440(&m, prop->heading * 0.017453292f);
    matMul(&turn, (Mtx *)prop->obj->mtx + p->node, &m);
    sub_1534E0(&m, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
    matMul(&from, (Mtx *)prop->obj->mtx + p->node, &m);
    matMul(&to, (Mtx *)prop->obj->mtx + p->toNode, &m);
    do {
        float age;

        next = p->next;
        p->unk20 += dt;
        age = p->unk20 / p->unk24;
        if (age >= 0.0f && age < 1.0f) {
            dword_739C20[5]++;
            offset.x = 0.0f;
            offset.y = p->offset.x;
            offset.z = p->offset.z;
            matRotateVec(&turn, &offset);
            start.x = from.m[3][0] + offset.x;
            start.y = from.m[3][1] + offset.y;
            start.z = from.m[3][2] + offset.z;
            if (p->toNode >= 0) {
                end.x = to.m[3][0] + offset.x;
                end.y = to.m[3][1] + offset.y;
                end.z = to.m[3][2] + offset.z;
                p->pos.x = (end.x - start.x) * p->offset.y + start.x;
                p->pos.y = (end.y - start.y) * p->offset.y + start.y;
                p->pos.z = (end.z - start.z) * p->offset.y + start.z;
            } else {
                float weight = p->offset.y * 0.5f + 0.25f;
                float rest = (1.0f - p->offset.y) * 0.5f + 0.25f;
                float rise = t->rise * dt;
                Vec3 place;

                end.x = p->vel.x;
                end.y = p->vel.y;
                end.z = p->vel.z;
                matRotateVec(&turn, &end);
                place.x = (end.x + offset.x) * p->offset.y + start.x;
                place.y = (end.y + offset.y) * p->offset.y + start.y;
                place.z = (end.z + offset.z) * p->offset.y + start.z;
                if (p->unk10 & 1) {
                    p->pos.x = (p->pos.x + rise) * rest + place.x * weight;
                    p->pos.y = (p->pos.y + rise) * rest + place.y * weight;
                    p->pos.z = (p->pos.z + rise) * rest + place.z * weight;
                } else {
                    p->pos.x = place.x;
                    p->pos.y = place.y;
                    p->pos.z = place.z;
                }
            }
            p->offset.y += dt;
            p->unk10 |= 1;
        } else {
            puffUnlink(p);
        }
        p = next;
    } while (p);
}

/* moves all puffs and takes away those whose time is over */
void sub_F7B10(void)
{
    float dt = TICK;
    int i, k;

    if (!dword_4E7944)
        return;
    for (i = 0; i < 7; i++)
        dword_739C20[i] = 0;
    for (i = 0; i < 19; i++) {
        Puff *p, *next;

        for (p = dword_739C40[i]; p; p = next) {
            PuffType *t = &unk_4DFB40[i];
            float age;

            next = p->next;
            p->unk20 += dt;
            age = p->unk20 / p->unk24;
            if (age >= 0.0f && age < 1.0f) {
                dword_739C20[p->state]++;
                switch (p->state) {
                case 1:
                case 2:
                case 4: {
                    float follow = 1.0f - age * 0.5f;

                    if (g_chrs[p->owner].prop) {
                        p->pos.x += g_chrs[p->owner].prop->velocity.x * dword_4E794C * follow + p->vel.x * dt;
                        p->pos.y += (t->rise * age * age + p->vel.y) * dt + g_chrs[p->owner].prop->velocity.y * dword_4E794C * follow;
                        p->pos.z += g_chrs[p->owner].prop->velocity.z * dword_4E794C * follow + p->vel.z * dt;
                    }
                    break;
                }
                case 6: {
                    Vec3 place;

                    place.x = p->vel.x;
                    place.y = p->vel.y;
                    place.z = p->vel.z;
                    place.x = place.x * dt + p->offset.x;
                    place.y = place.y * dt + p->offset.y;
                    place.z = place.z * dt + p->offset.z;
                    p->offset.x = place.x;
                    p->offset.y = place.y;
                    p->offset.z = place.z;
                    p->pos.x = place.x;
                    p->pos.y = place.y;
                    p->pos.z = place.z;
                    break;
                }
                case 0:
                case 3:
                    p->pos.x += p->vel.x * dt;
                    p->pos.y += (t->rise * age * age + p->vel.y) * dt;
                    p->pos.z += p->vel.z * dt;
                    break;
                }
                p->unk10 |= 1;
            } else {
                puffUnlink(p);
            }
        }
    }
    for (i = 0; i < dword_74C37C; i++) {
        if (dword_7A3580[i])
            for (k = 0; k < 3; k++) {
                int owner = dword_7A3580[i]->index;

                if (dword_739AA0[owner][k])
                    sub_F76F0(owner, k);
            }
    }
}

Puff *puffAdd(int type, int room, Vec3 *pos, Vec3 *vel, float scale, float a6, float a7)
{
    Puff *p = &g_puffs[g_nextPuff];
    float *size;

    puffUnlink(p);
    p->type = type;
    p->state = 0;
    p->owner = -1;
    p->slot = -1;
    p->next = dword_739C40[type];
    dword_739C40[type] = p;
    p->prev = 0;
    if (p->next)
        p->next->prev = p;
    g_nextPuff++;
    if (g_nextPuff >= g_maxPuffs)
        g_nextPuff = 0;
    p->unk10 = 8;
    p->unk20 = a6;
    p->room = room;
    p->unk24 = a7;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->vel.x = vel->x;
    p->vel.y = vel->y;
    p->vel.z = vel->z;
    p->angle = DEG2RAD((sub_153BD0() - 0.5f) * 360.0f);
    size = unk_4DFB40[p->type].size;
    p->size[0] = size[0] * scale;
    p->size[1] = size[1] * scale;
    p->size[2] = size[2] * scale;
    p->size[3] = size[3] * scale;
    return p;
}

/* a puff that stays with its owner (state 4), seen only by that player when the owner is one (guess) */
Puff *sub_F8710(int type, Prop **owner, Vec3 *pos, Vec3 *vel, float scale, float a6, float a7)
{
    Puff *p = &g_puffs[g_nextPuff];
    int number = (int)owner[2];
    float *size;

    puffUnlink(p);
    p->type = type;
    p->state = 4;
    p->owner = number;
    p->slot = -1;
    p->next = dword_739C40[type];
    dword_739C40[type] = p;
    p->prev = 0;
    if (p->next)
        p->next->prev = p;
    g_nextPuff++;
    if (g_nextPuff >= g_maxPuffs)
        g_nextPuff = 0;
    p->unk10 = 4;
    if (S32(*owner, 0x150)) {
        PlayerView *view = FIELD(PlayerView *, S32(*owner, 0x150), 8);

        if (view)
            p->unk10 = (1 << (view->num + 16)) | 4;
    }
    p->room = S32(*owner, 0x34);
    p->unk20 = a6;
    p->unk24 = a7;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->vel.x = vel->x;
    p->vel.y = vel->y;
    p->vel.z = vel->z;
    p->angle = DEG2RAD((sub_153BD0() - 0.5f) * 360.0f);
    size = unk_4DFB40[p->type].size;
    p->size[0] = size[0] * scale;
    p->size[1] = size[1] * scale;
    p->size[2] = size[2] * scale;
    p->size[3] = size[3] * scale;
    return p;
}

/* frees the puffs of an owner, those without one as well; all of them at once with -1 */
void puffFreeOwner(int owner)
{
    int i;

    if (owner == -1) {
        if (g_maxPuffs > 0) {
            int n = g_maxPuffs;
            Puff *p = g_puffs;

            for (i = 0; i < n; i++, p++)
                p->state = -1;
        }
        for (i = 0; i < 19; i++)
            dword_739C40[i] = 0;
        memset(dword_739AA0, 0, 384);
        g_nextPuff = 0;
        dword_739C3C = 0.0f;
    } else if (g_maxPuffs > 0) {
        int n = g_maxPuffs;
        Puff *all = g_puffs;

        for (i = 0; i < n; i++) {
            Puff *p = &all[i];

            if (p->state != -1 && (owner < 0 || p->owner < 0 || p->owner == owner))
                puffUnlink(p);
        }
    }
}

#define SWAP_COLOUR(c) ((((c) << 16 | ((c) & 0xFF00)) << 8) | (((c) >> 16 | ((c) & 0xFF0000)) >> 8))
#define SINE(x) dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(x) dword_7A38A0[((int)((x) * 325.94931f + 0.5f) + 512) & 0x7FF]
#define MIXED(k) (int)(colours[next].k * part + colours[n].k * rest)

static __forceinline void puffVertex(float x, float y, float z, unsigned int colour, float u, float v)
{
    pushFloat3(x, y, z);
    *(unsigned int *)g_vtxOut = colour;
    g_vtxOut++;
    *g_vtxOut = u;
    g_vtxOut++;
    *g_vtxOut = v;
    g_vtxOut++;
}

/* draws one list of puffs. mask: the bit of the player whose own puffs these are (guess) */
void sub_F7E20(float *mtx, int type, Puff *p, int mask)
{
    int close = (dword_7B0CC0->flags & 4) && (!dword_7B0C7C || (S32(dword_7B0C7C, 0x114) != 0x80 && S32(dword_7B0C7C, 0x114) != 0x10000 && S32(dword_7B0C7C, 0x114) != 0x100));
    int own = mask | 2;
    Vec4 *colours = 0;
    PuffType *t = &unk_4DFB40[type];

    if (t->filter != -1)
        sub_19D70(t->filter);
    if (t->numColours > 0)
        colours = t->colour;
    if (t->flags & 1) {
        sub_55EA0();
        sub_55E70(8355841.0f, dword_4D1920, 0.0f);
        sub_56080();
    }
    for (; p; p = p->next) {
        float age, size, angle, inv, c, s;
        unsigned int colour;
        Vec4 v;
        Vec3 at;
        struct { float x, y; } c0, c1, c2, c3;

        if (!(p->unk10 & 1))
            continue;
        if (!(p->unk10 & 8) && !((p->unk10 & own) == own && close) && !((p->unk10 & 4) && (!(mask & p->unk10) || !close))
            && !((p->unk10 & 16) && (mask & p->unk10)))
            continue;
        if (!(p->unk20 >= 0.0f))
            continue;
        if (!(p->unk10 & 2) && !dword_7B0CC0->roomVisible[p->room])
            continue;
        age = p->unk20 / p->unk24;
        colour = 0;
        if (colours) {
            float place = (t->numColours - 1) * age;
            int n = (int)place;
            int next = n + 1;
            float part = place - n;
            float rest = 1.0f - part;

            colour = (((((MIXED(w) << 8) | MIXED(z)) << 8) | MIXED(y)) << 8) | MIXED(x);
        }
        if (t->numTextures > 0)
            sub_1ED50(texGetId((int)((t->numTextures - 1) * age) + t->texture));
        matTransformPoint4(mtx, &p->pos, &v);
        if (v.x >= -v.w && v.x <= v.w && v.y >= -v.w && v.y <= v.w && v.z >= -v.w && v.z <= v.w && v.w > 0.2f) {
            inv = 1.0f / v.w;
            size = (p->size[1] * age + p->size[0]) * dword_7B0CC0->unk268 * inv;
            angle = (age + 1.0f) * p->angle;
            if (size > p->size[2])
                size = p->size[2];
            c = COSINE(angle) * size;
            s = SINE(angle) * size;
            v.x = inv * v.x;
            v.y = inv * v.y;
            v.z = inv * v.z;
            at.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
            at.y = ((float)(-dword_7E71C8->halfHeight) * v.y) + dword_7E71C8->cy;
            at.z = dword_7E71C8->unk40 * p->size[3] + v.z;
            if (t->heat > 0.0f)
                sub_F9450(dword_7B0CC0->num, &at.x, v.z, t->heat);
            if (t->filter != -1) {
                unsigned int abgr;

                c1.x = at.x - c;
                c1.y = at.y - s;
                c2.x = at.x + s;
                c2.y = at.y - c;
                c0.x = at.x - s;
                c0.y = at.y + c;
                c3.x = at.x + c;
                c3.y = at.y + s;
                abgr = SWAP_COLOUR(colour);
                sub_18EA0(3, 13, 61, 6);
                puffVertex(c1.x, c1.y, v.z, abgr, 0.0f, 0.0f);
                puffVertex(c2.x, c2.y, v.z, abgr, 0.0f, 1.0f);
                puffVertex(c0.x, c0.y, v.z, abgr, 1.0f, 0.0f);
                puffVertex(c2.x, c2.y, v.z, abgr, 0.0f, 1.0f);
                puffVertex(c0.x, c0.y, v.z, abgr, 1.0f, 0.0f);
                puffVertex(c3.x, c3.y, v.z, abgr, 1.0f, 1.0f);
                sub_459D0();
                dword_6B7AB0 += 4;
                dword_6B7AB4 += 2;
                dword_6B7AB8 += 2;
            }
        }
    }
    if (t->flags & 1) {
        sub_55EC0();
        sub_56080();
    }
}

/* draws the puffs: those of the lists by type, then those of the players' weapons (guess) */
void sub_F8510(int a1, int player)
{
    int mask = 1 << (player + 16);
    int i, k;

    for (i = 0; i < 19; i++)
        if (dword_739C40[i])
            sub_F7E20((float *)a1, i, dword_739C40[i], mask);
    for (i = 0; i < dword_74C37C; i++) {
        if (dword_7A3580[i])
            for (k = 0; k < 3; k++) {
                Puff *p = dword_739AA0[S32(dword_7A3580[i], 8)][k];

                if (p)
                    sub_F7E20((float *)a1, p->type, p, mask);
            }
    }
}

void sub_F8A30(void)
{
    int blend = sub_19650(11);

    sub_F8510(S32(dword_7B0CC0, 0x20C), dword_7B0CC0->num);
    sub_19650(blend);
}

/* in one of the rooms that a prop touches */
Puff *puffAddInRoom(int type, Prop *prop, Vec3 *pos, Vec3 *vel, float scale, float a6, float a7)
{
    int room = prop->roomNum;
    if (prop->numRooms >= 1)
        room = prop->rooms[localRand() % prop->numRooms];
    return puffAdd(type, room, pos, vel, scale, a6, a7);
}

void sub_F8870(int owner)
{
    int i;

    if (g_maxPuffs > 0) {
        int n = g_maxPuffs;
        Puff *p = g_puffs;
        for (i = 0; i < n; i++, p++)
            if (p->state == 4 && p->owner == owner) {
                p->state = 3;
                p->owner = -1;
                p->unk10 = 8;
            }
    }
}

int sub_F88C0(void)
{
    int r = localRand() % 15;
    switch (r) {
    case 0:
    case 1:
    case 2:
        return 0;
    case 3:
        return 3;
    }
    return 2;
}

/* the local player's character burns (flag 4): two rounds that take a random number and drop it, probably what is left of flames in front of the view (guess).
   FORM UNCERTAIN: the original uses chr a second time (0xF89FC: its register), and nothing reads the result. That the use stands inside the loop is concluded from our compiler, not read. Which field it was is a guess:
   pos.y, chr->index and the flags give the same bytes; without chr in the loop two registers differ */
void sub_F89E0(void)
{
    int a = sub_19D70(2);
    int b = sub_19650(11);
    Chr *chr = dword_7B0C7C->prop->chr;

    if (chr->fx.flags & 4) {
        int i;

        for (i = 0; i < 2; i++) {
            float x = chr->prop->pos.x + sub_153BD0();
        }
    }
    sub_19D70(a);
    sub_19650(b);
}

void puffFreeAll(void)
{
    puffFreeOwner(-1);
}

void puffInit(void)
{
    g_maxPuffs = 200;
    g_puffs = memAlloc(200 * sizeof(Puff), 1);
    puffFreeOwner(-1);
}

void sub_F8AA0(void)
{
    dword_7AD29C = 64;
    dword_7AF31C = dword_74CF64 ? 64 : 56;
}

void sub_F8B00(void)
{
    dword_4E0D6C = -1;
}
