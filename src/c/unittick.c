#include <math.h>
#include "actors.h"
#include "level.h"
#include "sound.h"
#include "effects.h"
#include "weapons.h"
#include "maths.h"
#include "rooms.h"
#include "game.h"
#include "system.h"
#include "net.h"
#include "cpu.h"
#include "unit.h"
#include "paths.h"
#include "hud.h"
#include "physics.h"
#include "chrcalls.h"
#include "worldcalls.h"
#include "shots.h"

/* 0xB3C10 - 0xB7260: the units with flag 0x40 (seats and mounted weapons), once per tick */

int   bgAnyRoomVisible(char *obj);
int  *sub_1B5660(WeaponDef *def, int mode);
void  gunLoopSound(HeldGun *owner, int start, int loop, float rate, Prop *prop);
void  sub_147300(int controller);
void  sub_14E5C0(int controller);

extern struct { float start, factor; } dword_4ED3C0[];      /* shake of the pad by a shot, see src/f/gun.c */

#define DEG 0.017453292f
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float clampf(float x, float lo, float hi)
{
    return MAX(lo, MIN(x, hi));
}

static __inline float distSq(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return (z * z) + (y * y) + (x * x);
}

/* attachment point: part in the high half, number in the low one */
static __forceinline Vec3 *modelGetPoint(ObjModel *model, int n)
{
    return &((RoomMesh *)model + ((n >> 16) - model->numParts))->points[n & 0xFFFF].pos;
}

static __inline double wrap180(float a)
{
    float turns = (float)floor((a - -180.0f) * (1.0f / 360.0f));
    return (float)(a - (turns * 360.0f));
}
static __inline TypeDef *typeDefOf(Prop *p)
{
    Unit *u = p->unit;
    if (u && (u->flags & 0x40) && u->type >= 0 && u->type < 25)
        return &g_typeDefs[u->type];
    return 0;
}

static __inline TypeDef *unitTypeDef(int type)
{
    if (type >= 0 && type < 25)
        return &g_typeDefs[type];
    return 0;
}

static __inline int unitGunStill(Prop *p)
{
    Unit *u = p->unit;
    return (u->gun->unkF0 < 10 || u->gun->unkF4 < 10) && u->unk1C4 <= 0.0f;
}

/* the sound of getting in (on) or out, -1 none */
static __inline int unitSeatSound(int model, int on)
{
    switch (model) {
    case 54:
    case 55:
        return on ? 3426 : 3427;
    case 230:
        return on ? 1640 : -1;
    }
    return -1;
}

static __forceinline void soundAt(int id, Vec3 *pos)
{
    SoundRequest s;
    sub_45390(&s);
    s.hasPos = 1;
    s.id = id;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
}

/* 15 records of 44 bytes, keyed by the kind of unit */
typedef struct TypeRounds {
    int   type;                 /* 0x00 */
    int   unk04[8];
    int   perTick;              /* 0x24 taken from Unit+0x1CC in a tick */
    int   burst;                /* 0x28 a guess: goes on until a multiple of it is left */
} TypeRounds;
ASSERT_SIZE(TypeRounds, 44);
extern TypeRounds unk_4DAA50[15];

static TypeRounds *sub_B3C10(int type)
{
    TypeRounds *found = 0;
    int i;
    for (i = 0; i < 15; i++)
        if (unk_4DAA50[i].type == type)
            found = &unk_4DAA50[i];
    return found;
}

static __inline int partMask(Prop *p, int part)
{
    ObjModel *model = p->obj->model;
    return ((RoomMesh *)model + (part - model->numParts))->parts;
}

/* shows one of the parts first to first + count - 1 and hides the others: the first, or while it fires a random one every other tick */
static void sub_B3DA0(Prop *p, unsigned int count, int first)
{
    int i, shown;
    if (!unitGunStill(p))
        shown = first;
    else {
        if (dword_7DE318 & 1)
            return;
        shown = syncRand() % count + first;
    }
    if (shown > -1) {
        p->obj->shownParts |= partMask(p, shown);
        for (i = first; i < (int)(first + count); i++)
            if (i != shown)
                p->obj->shownParts &= ~partMask(p, i);
    }
}


static __forceinline void unitCountRounds(Unit *u, TypeRounds *r)
{
    u->unk1CC -= r->perTick * dword_4E7944;
    u->unk1D0 += r->perTick * dword_4E7944;
    u->unk1D4 += r->perTick * dword_4E7944;
}

/* the parts of the model that show what the gun does, and the sounds of two kinds */
static void sub_B3E40(Prop *p)
{
    Unit *u = p->unit;
    switch (u->type) {
    case 1:
    case 4:
        p->obj->shownParts |= 1;
        break;
    case 3:
        if (!(p->obj->shownParts & 7) || (u->unk198[0] > 0.001f && !(dword_7DE318 & 1))) {
            unsigned int next = MAX((p->obj->shownParts & 3) << 1, 1u);
            p->obj->shownParts &= ~7;
            p->obj->shownParts |= next;
        }
        break;
    case 8:
    case 9:
    case 10: {
        TypeRounds *r = sub_B3C10(u->type);
        if (sub_B3C60(p))
            unitCountRounds(u, r);
        else if (r->burst > 0 && (int)u->unk1CC % r->burst)
            unitCountRounds(u, r);
        break;
    }
    case 20:
        if (u->gun->weapon == 42)
            sub_B3DA0(p, 5, 5);
        break;
    case 17:
        if (u->gun->weapon == 42)
            sub_B3DA0(p, 5, 9);
        break;
    }
    if (dword_79094C == 100) {
        switch (u->gun->weapon) {
        case 13:
            p->unk0E8 = (p->unk0E8 * 0.9f) + (p->unk0E4 * 0.1f);
            p->unk0E4 = 1.0f;
            gunLoopSound(u->gun, 3165, 3164, 3.0f, p);
            if (S32(p, 0x228) >= 0)
                sub_454B0(S32(p, 0x228), p->unk0E8);
            break;
        case 10:
            gunLoopSound(u->gun, 3170, 3171, 1.0f, p);
            break;
        }
    }
}

/* a player takes the seat of a unit that is free */
int sub_B4B60(Prop *p, Player *player)
{
    Unit *u = p->unit;
    Chr *chr;
    Prop *user;
    TypeDef *def;
    Vec3 pos;
    if (u->state == 5) {
        chr = player->prop->chr;
        user = chr->prop;
        def = typeDefOf(p);
        sub_242E60(p, &pos);
        u->unk74 = wrap180((float)atan2(pos.x - player->unk0A8, pos.z - player->unk0B0) * 57.295776f);
        u->unk78 = wrap180(-player->unk104);
        if (u->unk34 != u->unk38)
            u->unk78 = clampf(0.0f - player->unk104, u->unk34, u->unk38);
        {
            int id = unitSeatSound(p->modelNum, 1);
            if (id != -1)
                soundAt(id, (Vec3 *)&player->unk0A8);
        }
        u->state = 6;
        u->unkD8 = user;
        playerSetState(player, 32);
        chr->unkC14 = p;
        p->flags |= 0x4000000;
        player->unkF84 = 0;
        sub_1B6600(chr);
        sub_1B7D00(player, u->gun->weapon);
        if (dword_79094C == 2 || dword_79094C == 26)
            sub_14E5C0(player->controller);
        if ((u->flags & 0x8000) && player->view) {
            sub_CAFB0(player->view, 1.6f, 0.6f, 16.0f, 29.0f, 0.0f, 16.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 20.0f);
            sub_CBCF0(player->view, 5, user);
        }
        if ((u->flags & 0x4000) && def->unk38 >= 0)
            sub_5F460(user, def->unk38, 0.0f, 1.0f);
        return 1;
    }
    return 0;
}

/* looks for a local player who stands at the unit: 1 when there is one, who gets in if he presses the button */
static int sub_B4DF0(Prop *p)
{
    Unit *u = p->unit;
    int i;
    if (u->state != 5)
        return 0;
    for (i = 0; i < sub_1CDAE0(); i++) {
        Prop *q = g_chrs[sub_356800(i)].prop;
        Player *player = q->player;
        int buttons = padGetButtons(player->num);
        if (player->state == 2 && dword_4E7944 > 0
            && distSq(&q->pos, &p->pos) < 5.0625f) {
            Vec3 pos;
            float angle;
            sub_242E60(p, &pos);
            angle = wrap180((float)atan2(pos.x - player->unk0A8, pos.z - player->unk0B0) * 57.295776f - p->heading);
            if (u->unk3C == u->unk40 || (angle > u->unk3C && angle < u->unk40)) {
                if (player->controls.button[2] & buttons)
                    sub_B4B60(p, player);
                else
                    sub_1405B0(i, player->controls.button[2], 6096);
                return 1;
            }
        }
    }
    return 0;
}

#define UNIT_MTX(p, n) ((Mtx *)(p)->obj->mtx + (n))
#define UNIT_POINT(p, n) modelGetPoint((p)->obj->model, n)

#define UNIT_MTX(p, n) ((Mtx *)(p)->obj->mtx + (n))
#define UNIT_POINT(p, n) modelGetPoint((p)->obj->model, n)

/* puts the parts of a seat or mounted weapon where its angles want them */
void sub_B4F90(Prop *p)
{
    Unit *u = p->unit;
    TypeDef *def = &g_typeDefs[u->type];
    Vec3 at;
    float x, y, z;
    Mtx turn, shift;
    int i;
    sub_153200((float *)UNIT_MTX(p, 0), p->obj->model->numMatrices);
    at.x = UNIT_POINT(p, def->unk18)->x;
    at.y = UNIT_POINT(p, def->unk18)->y;
    at.z = UNIT_POINT(p, def->unk18)->z;
    sub_153550(UNIT_MTX(p, 0), 0.0f, u->unk194, 0.0f);
    sub_151790(&turn, at.x, at.y + u->unk194, at.z, u->unk1C * DEG, u->unk24 * DEG, u->unk2C * DEG);
    z = -at.z;
    y = -at.y;
    x = -at.x;
    sub_153550(&shift, x, y, z);
    sub_153650(&turn, &shift);
    if (def->unk14 >= 0)
        sub_1531D0(UNIT_MTX(p, def->unk14), UNIT_MTX(p, 0));
    if (def->unk1C >= 0)
        sub_1531D0(UNIT_MTX(p, def->unk1C), &turn);
    for (i = 0; i < def->numParts; i++) {
        TypePart *t = &def->parts[i];
        if (t->weight >= 0) {
            sub_153550(&shift, 0.0f, 0.0f, 0.0f - (u->unkB8 + u->unk198[i]));
            matMul(UNIT_MTX(p, t->weight), &shift, &turn);
        }
    }
    switch (u->type) {
    case 1:
    case 4:
        if (u->unk198[0] > 0.0f) {
            sub_153550(&shift, 0.0f, 0.0f, 0.0f - u->unk198[0]);
            matMul(UNIT_MTX(p, 7), &shift, &turn);
        } else
            sub_1531D0(UNIT_MTX(p, 7), &turn);
        sub_153190(UNIT_MTX(p, 2), &turn, 5);
        break;
    case 2:
        sub_1531D0(UNIT_MTX(p, 3), &turn);
        sub_151790(UNIT_MTX(p, 2), at.x, at.y + u->unk194, at.z, 0.0f, u->unk24 * DEG, u->unk2C * DEG);
        sub_153550(&shift, x, y, z);
        sub_153650(UNIT_MTX(p, 2), &shift);
        break;
    case 5: {
        Vec3 *c = UNIT_POINT(p, 5);
        Mtx tilt;
        sub_151790(UNIT_MTX(p, 1), at.x, at.y + u->unk194, at.z, 0.0f, u->unk24 * DEG, u->unk2C * DEG);
        sub_153550(&shift, x, y, z);
        sub_153650(UNIT_MTX(p, 1), &shift);
        sub_151790(&tilt, c->x, c->y, c->z, u->unk1C * DEG, 0.0f, 0.0f);
        sub_153550(&shift, 0.0f - c->x, 0.0f - c->y, 0.0f - c->z);
        sub_153650(&tilt, &shift);
        matMul(UNIT_MTX(p, 2), &tilt, UNIT_MTX(p, 1));
        break;
    }
    case 6:
    case 7: {
        Vec3 *c = UNIT_POINT(p, 1);
        sub_1534E0(UNIT_MTX(p, 5), c->x, u->unk194 + c->y, c->z, u->unk24 * DEG);
        sub_153550(&shift, 0.0f - c->x, 0.0f - c->y, 0.0f - c->z);
        sub_153650(UNIT_MTX(p, 5), &shift);
        break;
    }
    case 3: {
        Vec3 *c = UNIT_POINT(p, 2 << 16 | 4);
        if (u->unk198[0] > 0.0f) {
            sub_153550(&shift, 0.0f, 0.0f, 0.0f - u->unk198[0]);
            matMul(UNIT_MTX(p, 3), &shift, &turn);
        } else
            sub_1531D0(UNIT_MTX(p, 3), &turn);
        sub_153190(UNIT_MTX(p, 4), &turn, 3);
        sub_1534E0(UNIT_MTX(p, 7), c->x, c->y, c->z, u->unk24 * DEG);
        sub_153550(&shift, 0.0f - c->x, 0.0f - c->y, 0.0f - c->z);
        sub_153650(UNIT_MTX(p, 7), &shift);
        break;
    }
    case 24: {
        Vec3 *c = UNIT_POINT(p, 0), *d = UNIT_POINT(p, 1 << 16);
        sub_1534E0(UNIT_MTX(p, 1), c->x, u->unk194 + c->y, c->z, u->unk24 * DEG);
        sub_153550(&shift, 0.0f - c->x, 0.0f - c->y, 0.0f - c->z);
        sub_153650(UNIT_MTX(p, 1), &shift);
        sub_151790(&turn, d->x, d->y, d->z, u->unk1C * DEG, 0.0f, u->unk2C * DEG);
        sub_153550(&shift, 0.0f - d->x, 0.0f - d->y, 0.0f - d->z);
        sub_153650(&turn, &shift);
        matMul(UNIT_MTX(p, def->unk1C), &turn, UNIT_MTX(p, 1));
        for (i = 0; i < def->numParts; i++) {
            TypePart *t = &def->parts[i];
            if (t->weight >= 0) {
                sub_153550(&shift, 0.0f, 0.0f, 0.0f - (u->unkB8 + u->unk198[i]));
                matMul(UNIT_MTX(p, t->weight), &shift, UNIT_MTX(p, def->unk1C));
            }
        }
        break;
    }
    case 8:
    case 9:
    case 10: {
        Vec3 roll, pitch;
        Vec3 *c7, *c6, *c3, *c2, *c4, *c5;
        roll.x = 0.0f;
        roll.y = 0.0f;
        roll.z = 1.0f;
        pitch.x = 1.0f;
        pitch.y = 0.0f;
        pitch.z = 0.0f;
        c7 = UNIT_POINT(p, 7);
        c6 = UNIT_POINT(p, 6);
        c3 = UNIT_POINT(p, 3);
        c2 = UNIT_POINT(p, 2);
        c4 = UNIT_POINT(p, 4);
        c5 = UNIT_POINT(p, 5);
        sub_1536E0(UNIT_MTX(p, 8), u->unk1D0 * DEG, &roll, c7);
        sub_1536E0(UNIT_MTX(p, 7), (0.0f - u->unk1D0) * DEG, &roll, c6);
        sub_1536E0(UNIT_MTX(p, 4), u->unk1CC * DEG, &roll, c3);
        sub_1536E0(UNIT_MTX(p, 3), (0.0f - u->unk1CC) * DEG, &roll, c2);
        sub_1536E0(UNIT_MTX(p, 5), u->unk1D4 * DEG, &pitch, c4);
        sub_1536E0(UNIT_MTX(p, 6), (0.0f - u->unk1D4) * DEG, &pitch, c5);
        sub_1536E0(UNIT_MTX(p, 4), u->unk1CC * DEG, &roll, c3);
        sub_1536E0(UNIT_MTX(p, 3), (0.0f - u->unk1CC) * DEG, &roll, c2);
        sub_1536E0(UNIT_MTX(p, 5), u->unk1D4 * DEG, &pitch, c4);
        sub_1536E0(UNIT_MTX(p, 6), (0.0f - u->unk1D4) * DEG, &pitch, c5);
        matMul(UNIT_MTX(p, 8), UNIT_MTX(p, 8), &turn);
        matMul(UNIT_MTX(p, 7), UNIT_MTX(p, 7), &turn);
        matMul(UNIT_MTX(p, 4), UNIT_MTX(p, 4), &turn);
        matMul(UNIT_MTX(p, 3), UNIT_MTX(p, 3), &turn);
        matMul(UNIT_MTX(p, 5), UNIT_MTX(p, 5), &turn);
        matMul(UNIT_MTX(p, 6), UNIT_MTX(p, 6), &turn);
        switch (u->type) {
        case 10:
        sub_1531D0(UNIT_MTX(p, 14), &turn);
        sub_1531D0(UNIT_MTX(p, 13), &turn);
        break;
        case 9:
        sub_1536E0(UNIT_MTX(p, 12), u->unk1D0 * DEG, &roll, c7);
        sub_1536E0(UNIT_MTX(p, 11), (0.0f - u->unk1D0) * DEG, &roll, c6);
        matMul(UNIT_MTX(p, 12), UNIT_MTX(p, 12), &turn);
        matMul(UNIT_MTX(p, 11), UNIT_MTX(p, 11), &turn);
        break;
        case 8:
        sub_1536E0(UNIT_MTX(p, 10), u->unk1D0 * DEG, &roll, c7);
        sub_1536E0(UNIT_MTX(p, 9), (0.0f - u->unk1D0) * DEG, &roll, c6);
        matMul(UNIT_MTX(p, 10), UNIT_MTX(p, 10), &turn);
        matMul(UNIT_MTX(p, 9), UNIT_MTX(p, 9), &turn);
        break;
        }
        break;
    }
    case 17:
    case 18:
    case 19: {
        int part = -1;
        switch (u->gun->weapon) {
        case 42:
        case 48:
        case 52:
        case 64:
            part = 8;
            break;
        case 4:
        case 16:
        case 22:
        case 24:
        case 58:
            part = 15;
            break;
        case 10:
        case 13:
            part = 14;
            break;
        }
        sub_1531D0(UNIT_MTX(p, 3), &turn);
        sub_1531D0(UNIT_MTX(p, 7), &turn);
        sub_153190(UNIT_MTX(p, 9), &turn, 5);
        sub_1531D0(UNIT_MTX(p, part), &turn);
        break;
    }
    case 20:
    case 21:
    case 22: {
        int part = -1;
        switch (u->gun->weapon) {
        case 42:
            part = 4;
            break;
        case 52:
        case 64:
            part = 10;
            break;
        case 4:
        case 16:
        case 58:
            part = 18;
            break;
        case 22:
        case 24:
            part = 19;
            break;
        case 10:
            part = 16;
            break;
        case 13:
            part = 17;
            break;
        }
        if (u->unk198[0] > 0.0f) {
            sub_153550(&shift, 0.0f, 0.0f, 0.0f - u->unk198[0]);
            matMul(UNIT_MTX(p, 2), &shift, &turn);
        } else
            sub_1531D0(UNIT_MTX(p, 2), &turn);
        sub_1531D0(UNIT_MTX(p, part), &turn);
        sub_1531D0(UNIT_MTX(p, 5), &turn);
        sub_1531D0(UNIT_MTX(p, 6), &turn);
        sub_1531D0(UNIT_MTX(p, 7), &turn);
        sub_1531D0(UNIT_MTX(p, 8), &turn);
        sub_1531D0(UNIT_MTX(p, 9), &turn);
        sub_1531D0(UNIT_MTX(p, 11), &turn);
        sub_1531D0(UNIT_MTX(p, 12), &turn);
        sub_1531D0(UNIT_MTX(p, 13), &turn);
        sub_1531D0(UNIT_MTX(p, 14), &turn);
        sub_1531D0(UNIT_MTX(p, 15), &turn);
        break;
    }
    }
}

#define SQ(x) ((x) * (x))

static __inline void normalise(Vec3 *v)
{
    float d = (SQ(v->z)) + (SQ(v->y)) + (SQ(v->x));
    if (d > 0.0000001f) {
        float inv = divSqrt(1.0f, d);
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

/* turns the unit to where the camera of its player looks */
void sub_B4050(Prop *p, Prop *user)
{
    Unit *u = p->unit;
    Player *player = user->player;
    PlayerView *view = player->view;
    Vec3 d, hit, pos;
    float pitch, a;
    int old, oldUser;
    d.x = player->unk0B4.x - view->unk27C.x;
    d.y = player->unk0B4.y - view->unk27C.y;
    d.z = player->unk0B4.z - view->unk27C.z;
    normalise(&d);
    sub_153CD0(&d, &pitch, 0);
    pitch -= player->unk104;
    sub_CAFB0(view, view->unkFEC, MIN(pitch * 0.08f, 0.0f) + 1.1f, 16.0f, 29.0f, 0.0f, 16.0f, 0.0f, pitch, 0.0f, 0.0f, 2.0f, view->unkFF4);
    d.x = view->unk334.x * 500.0f;
    d.y = view->unk334.y * 500.0f;
    d.z = view->unk334.z * 500.0f;
    oldUser = player->prop->flags & 0x60;
    old = p->flags & 0x60;
    player->prop->flags &= ~0x60;
    p->flags &= ~0x60;
    if (sub_88C60(player->unkF54, &view->unk27C, &d, 0, &hit, 0, 0, 0x2110070, 1, 0)) {
        d.x = hit.x;
        d.y = hit.y;
        d.z = hit.z;
    } else {
        d.x += view->unk27C.x;
        d.y += view->unk27C.y;
        d.z += view->unk27C.z;
    }
    player->prop->flags |= oldUser;
    p->flags |= old;
    sub_242E60(p, &pos);
    d.x -= pos.x;
    d.y -= pos.y;
    d.z -= pos.z;
    normalise(&d);
    d.x = 0.0f - d.x;
    d.y = 0.0f - d.y;
    d.z = 0.0f - d.z;
    sub_153CD0(&d, &pitch, 0);
    a = u->unk1C;
    u->unk1C = wrap180(mathWrapDiff(a, pitch, -180.0f, 180.0f) * ((1.0f / dword_4E8CEC) * dword_4E794C * 7.0f) + a);
}


/* sits in a unit, and Chr.flags24 does not have bit 8 */
static __forceinline int chrInUnit(Chr *chr)
{
    return chr->unkC14 && !(chr->flags24 & 8);
}

/* the unit moves the camera of its player (?) */
static __forceinline int unitHasView(Unit *u, Player *player)
{
    return (u->flags & 0x8000) && player->view;
}

/* A unit with flag 0x40, once per tick. States: 5 free, 6 somebody gets in, 7 occupied, 13 and 14 move Unit.unk194; the others only cool down.
   A unit without a user is set free at a common exit (freeUnit) */
void sub_B6430(Prop *p)
{
    int i, j;
    Prop *user;
    Chr *chr;
    int buttons, id;
    float a;
    Unit *u = p->unit;
    TypeDef *def = typeDefOf(p);
    if (dword_4E7944) {
        float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
        Vec3 pos;
        switch (u->state) {
        case 5:
            u->unk1C = mathWrapLerp(u->unk1C, 5.0f, dt * 7.0f, 0.0f, 360.0f);
            if (sub_B4DF0(p))
                break;
            for (i = g_numPlayers; i < dword_74C37C; i++) {
                chr = dword_7A3580[i];
                if (chr) {
                    Prop *q = chr->prop;
                    if (sub_174E0(chr, 256) && dword_4E7944 > 0
                        && distSq(&q->pos, &p->pos) < 5.0625f) {
                        sub_242E60(p, &pos);
                        id = unitSeatSound(p->modelNum, 1);
                        if (id != -1)
                            soundAt(id, &q->pos);
                        u->unkD8 = q;
                        u->state = 6;
                        u->unk74 = (float)atan2(pos.x - q->pos.x, pos.z - q->pos.z) * 57.295776f;
                        u->unkD8 = q;
                        u->unk74 = mathWrap(u->unk74, -180.0f, 180.0f);
                        u->unk78 = mathWrap(0.0f - q->heading, -180.0f, 180.0f);
                        if (u->unk34 != u->unk38)
                            u->unk78 = mathClamp(u->unk78, u->unk34, u->unk38);
                        chr->unkC14 = p;
                        sub_1B6540(chr);
                        p->flags |= 0x4000000;
                        break;
                    }
                }
            }
            break;
        case 6: {
            Player *player;
            user = u->unkD8;
            if (user) {
                chr = user->chr;
                player = user->player;
                buttons = 0;
                p->flags018 |= 2;
                if (player)
                    buttons = padGetButtons(player->num);
                if (chrInUnit(chr)) {
                    if (player && (player->controls.button[2] & buttons)) {
                        u->state = 5;
                        p->flags &= ~0x4000000;
                        playerSetState(player, 2);
                        chr->unkC14 = 0;
                        player->unkF84 = 0;
                        u->unkD8 = 0;
                        if (unitHasView(u, player))
                            sub_CBCF0(player->view, 0, user);
                        sub_1B6650(chr);
                    } else {
                        int turned, there, raised;
                        float turn;
                        float step = dword_4E794C * 4.0f;
                        turned = 0;
                        raised = 0;
                        there = 0;
                        a = mathAngleDiffDeg(u->unk74, p->heading + u->unk24);
                        sub_243700(p, u->unk74, &pos);
                        if (player) {
                            float x = user->pos.x - pos.x, z = user->pos.z - pos.z;
                            if ((z * z) + (x * x) < 0.001f && absf(player->unk100 - u->unk74) < 0.001f
                                && absf(player->unk104 + u->unk78) < 0.001f)
                                there = 1;
                        } else {
                            there = 1;
                            turned = 1;
                            u->unk24 = user->heading - p->heading;
                            raised = 1;
                            u->state = 7;
                        }
                        if (absf(a) < step) {
                            turn = u->unk74 - p->heading;
                            turned = 1;
                        } else {
                            turn = a < 0.0f ? step : 0.0f - step;
                            turn += u->unk24;
                        }
                        u->unk24 = turn;
                        a = mathAngleDiffDeg(u->unk78, u->unk1C);
                        if (absf(a) < step) {
                            raised = 1;
                            u->unk1C = u->unk78;
                        } else
                            u->unk1C += a < 0.0f ? step : 0.0f - step;
                        if (turned && raised && there) {
                            u->state = 7;
                            if (player)
                                playerSetState(player, 64);
                        }
                    }
                } else {
                    u->state = 5;
                    p->flags &= ~0x4000000;
                }
            } else
                goto freeUnit;
            break;
        default:
            break;
        }
        case 7: {
            Player *player;
            user = u->unkD8;
            if (!user)
                goto freeUnit;
            player = user->player;
            chr = user->chr;
            buttons = 0;
            if (player) {
                if (distSq(&user->pos, &p->pos) > 5.0625f) {
                    u->state = 5;
                    p->flags &= ~0x4000000;
                    playerSetState(player, 2);
                    player->unkF84 = 0;
                }
                buttons = padGetButtons(player->num);
            }
            if (chrInUnit(chr)) {
                if (player) {
                    if (player->controls.button[3] & buttons) {
                        u->state = 5;
                        p->flags &= ~0x4000000;
                        playerSetState(player, 2);
                        chr->unkC14 = 0;
                        player->unkF84 = 0;
                        u->unkD8 = 0;
                        if (unitHasView(u, player))
                            sub_CBCF0(player->view, 0, user);
                        sub_1B6650(chr);
                        id = unitSeatSound(p->modelNum, 0);
                        if (id != -1)
                            soundAt(id, (Vec3 *)&player->unk0A8);
                        sub_147300(player->controller);
                        break;
                    }
                    if (player->controller >= 0)
                        sub_1405B0(player->controller, player->controls.button[3], 5648);
                    if ((u->flags & 0x8000) && player->view && *(int *)player->view->unk26C == 24) {
                        sub_B4050(p, player->prop);
                        p->flags018 |= 2;
                        break;
                    }
                } else {
                    float pitch;
                    u->unk24 = user->heading - p->heading;
                    sub_153CD0((Vec3 *)((char *)chr + 0x9F0), &pitch, 0);
                    u->unk1C = mathWrapLerp(u->unk1C, 0.0f - pitch, dt * 7.0f, -180.0f, 180.0f);
                }
                p->flags018 |= 2;
            } else {
                u->state = 5;
                p->flags &= ~0x4000000;
            }
            break;
        }
        case 13:
        case 14: {
            float target = u->state == 13 ? def->unk0C : 0.0f;
            float diff, step;
            diff = target - u->unk194;
            step = def->unk10 * dt;
            p->flags018 |= 2;
            if (absf(diff) >= step)
                u->unk194 += mathSign(diff) * step;
            else {
                u->unk194 = target;
                u->state = 8;
            }
            break;
        }
        }
        if (u->unk1C4 > 0.0f) {
            u->unk1C4 -= dt;
            if (u->unk1C4 < 0.0f) {
                u->unk1C4 = 0.0f;
                ownerDisableEmitters(p);
            } else if (u->unk1C4 > 0.1f)
                ownerEnableEmitters(p);
            u->gun->charge -= def->unk9C * dt;
        } else
            ownerDisableEmitters(p);
        u->gun->charge -= def->unk9C * dt * 0.5f;
        if (u->gun->charge < 0.0f)
            u->gun->charge = 0.0f;
        if (unitGunStill(p)) {
            u->unk1C8 += def->turns * dt;
            u->unk1C8 = u->unk1C8 - (float)floor(u->unk1C8);
        }
        u->unkB8 *= 1.0f - dword_4E794C * 0.2f;
        for (i = 0; i < def->numParts; i++) {
            float keep = 1.0f - def->unk08 * dword_4E794C;
            keep = MAX(keep, 0.0f);
            u->unk198[i] *= keep;
        }
        while (i--) {
            j = def->numParts;
            while (j--)
                if (def->parts[i].weight >= 0 && def->parts[i].weight == def->parts[j].weight)
                    u->unk198[i] = u->unk198[j] = MAX(u->unk198[i], u->unk198[j]);
        }
        if (u->unk1B0 > 0.1f && dword_4E7944 && u->unkD8 && u->unkD8->player) {
            int num = u->unkD8->player->num;
            if ((g_players[num].settings->flags & 0x50) == 0x50)
                sub_42B60(num, sub_42BF0(num) - (int)(u->unk1B0 * -128.0f));
        }
        if (u->gun && u->gun->weapon != -1) {
            WeaponDef *w = &off_4F9BAC[u->gun->weapon];
            u->unk1B0 *= dword_4ED3C0[sub_1B5660(w, 0)[25]].factor;
        }
        if (!(absf(u->unk4C) < 0.0001f && absf(u->unk50) < 0.0001f && absf(u->unk54) < 0.0001f)) {
            if (u->unk38 != u->unk34
                && (wrap180(u->unk1C + u->unk4C) > u->unk38 || wrap180(u->unk1C + u->unk4C) < u->unk34))
                u->unk4C = 0.0f - u->unk4C;
            else
                u->unk1C = wrap180(u->unk1C + u->unk4C);
            if (u->unk40 != u->unk3C
                && (wrap180(u->unk50 + u->unk24) > u->unk40 || wrap180(u->unk50 + u->unk24) < u->unk3C))
                u->unk50 = 0.0f - u->unk50;
            else
                u->unk24 = wrap180(u->unk50 + u->unk24);
            u->unk2C += u->unk54;
            u->unk2C = wrap180(u->unk2C);
            {
                float v = u->unk4C;
                u->unk4C = wrap180(mathWrapDiff(v, 0.0f, -180.0f, 180.0f) * dt * 2.0f + v);
            }
            {
                float v = u->unk50;
                u->unk50 = wrap180(mathWrapDiff(v, 0.0f, -180.0f, 180.0f) * dt * 2.0f + v);
            }
            p->flags018 |= 2;
        }
        sub_B3E40(p);
    }
    if (bgAnyRoomVisible((char *)p))
        sub_B4F90(p);
    if (def->turningPart >= 0) {
        void *m = sub_151640();
        sub_153550(m, u->unk1C8, 0.0f, 0.0f);
        objSetPartAnim(p->obj, def->turningPart, m);
    }
    return;

freeUnit:
    u->state = 5;
    p->flags &= ~0x4000000;
}

/* place of the muzzle(?) of such a unit, relative to its model */
/* a point of its model, raised by unk194 */
void sub_B4410(Prop *p, int unused, int point, Vec3 *out)
{
    Unit *u = p->unit;
    Vec3 *v = modelGetPoint(p->obj->model, point);

    out->x = v->x;
    out->y = v->y;
    out->z = v->z;
    out->y += u->unk194;
}

void sub_B4470(Prop *p, Vec3 *out)
{
    Unit *u = p->unit;
    TypeDef *def = unitTypeDef(u->type);
    switch (u->type) {
    case 5: {
        Vec3 *v = modelGetPoint(p->obj->model, def->unk18);
        Vec3 *w = modelGetPoint(p->obj->model, 5);
        out->x = v->x;
        out->y = w->y;
        out->z = v->z;
        break;
    }
    case 24: {
        float m[16], r[16];
        Vec3 *c = modelGetPoint(p->obj->model, 0);
        Vec3 *v = modelGetPoint(p->obj->model, 0x10000);
        sub_1534E0(m, c->x, c->y + u->unk194, c->z, u->unk24 * 0.017453292f);
        sub_153550(r, 0.0f - c->x, 0.0f - c->y, 0.0f - c->z);
        sub_153650(m, r);
        out->x = v->x;
        out->y = v->y;
        out->z = v->z;
        matTransformPoint(m, out);
        break;
    }
    default:
        out->x = modelGetPoint(p->obj->model, def->unk18)->x;
        out->y = modelGetPoint(p->obj->model, def->unk18)->y;
        out->z = modelGetPoint(p->obj->model, def->unk18)->z;
        out->y += u->unk194;
        break;
    }
}

/* the place of one of the points of its model when it stands as it does now */
void sub_B6090(Prop *p, int unused, int point, Vec3 *out)
{
    Vec3 *v = modelGetPoint(p->obj->model, point);
    Vec3 *c = modelGetPoint(p->obj->model, 0x10000);
    Vec3 base;
    Vec3 d;
    sub_B4470(p, &base);
    d.x = v->x - c->x;
    d.y = v->y - c->y;
    d.z = v->z - c->z;
    out->x = base.x + d.x;
    out->y = base.y + d.y;
    out->z = base.z + d.z;
}

static __inline void vecSub(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

static __inline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

/* place and direction of one of its parts in the level */
void sub_B6140(Prop *p, int part, int mode, Vec3 *pos, Vec3 *dir)
{
    Unit *u = p->unit;
    Vec3 v, centre, muzzle, point;
    float m[16], turn[16], own[16];
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    sub_B4470(p, &muzzle);
    sub_B3CF0(p, part, mode, &point);
    vecSub(&v, &point, &muzzle);
    sub_A14B0((Mtx *)own, p, 0, 0);
    matFromEuler(turn, u->unk1C * 0.017453292f, u->unk24 * 0.017453292f, u->unk2C * 0.017453292f);
    matMul(m, turn, own);
    sub_242E60(p, &centre);
    matRotateVec(m, &v);
    vecAdd(&v, &centre, &v);
    if (pos) {
        pos->x = v.x;
        pos->y = v.y;
        pos->z = v.z;
    }
    if (dir) {
        if (u->type == 23) {
            matFromEuler(turn, (u->unk1CC + u->unk1C) * 0.017453292f, u->unk24 * 0.017453292f, u->unk2C * 0.017453292f);
            matMul(m, turn, own);
        }
        if (u->holder) {
            dir->x = u->holder->centre.x + u->holder->pos.x;
            dir->y = u->holder->centre.y + u->holder->pos.y;
            dir->z = u->holder->centre.z + u->holder->pos.z;
            dir->x -= centre.x;
            dir->y -= centre.y;
            dir->z -= centre.z;
            normalise(dir);
        } else {
            dir->x = m[8];
            dir->y = m[9];
            dir->z = m[10];
        }
    }
}

/* handler 7: something pushes against the unit and turns it. */
void sub_B72E0(Prop *p, BodyPush *push)
{
    Prop *other = push->prop;
    Unit *u = p->unit;
    float v[2], side;
    Vec3 way, d, centre, dir;
    if (dword_4E7944 > 0 && other->kind == 8) {
        v[0] = (other->chr->unk03C * (1.0f / dword_4E794C)) * dword_4E8CEC;
        v[1] = (other->chr->unk040 * (1.0f / dword_4E794C)) * dword_4E8CEC;
    } else {
        Vec3 speed;

        if (!other->body)
            return;
        sub_166060(other->body, push->pos, &speed);
        v[0] = speed.x;
        v[1] = speed.z;
    }
    sub_B6140(p, 0, 0, 0, &dir);
    sub_242E60(p, &centre);
    d.x = other->centre.x + other->pos.x;
    d.y = other->centre.y + other->pos.y;
    d.z = other->centre.z + other->pos.z;
    d.x -= centre.x;
    d.y -= centre.y;
    d.z -= centre.z;
    side = (dir.z * v[1]) + (dir.x * v[0]) + (dir.y * 0.0f);
    way.x = v[0] - dir.x * side;
    way.y = 0.0f - dir.y * side;
    way.z = v[1] - dir.z * side;
    if (!((way.z * d.z) + (way.y * d.y) + (way.x * d.x) > 0.0f))
        u->unk50 += ((way.x * d.z) - (way.z * d.x)) * (1.0f / dword_4E8CEC) * u->unk5C * dword_4E794C * 0.5f;
}

static __inline float flatLength(float x, float z)
{
    return (float)sqrt((x * x) + (z * z));
}

/* handler 0: the level has made the unit */
void sub_B74C0(Prop *p, UnitSetup *setup)
{
    TypeDef *def = &g_typeDefs[setup->unk18[1]];
    Unit *u = p->unit;
    Vec3 pos;
    if (setup->weapon != -1)
        u->gun->weapon = setup->weapon;
    else
        u->gun->weapon = def->weapon;
    u->unk24 = 0.0f;
    u->unk1C = 0.0f;
    u->room = sub_C3C50(&p->pos, 0.1f, 0.1f);
    sub_243700(p, u->unk24, &pos);
    pos.y = p->centre.y + p->pos.y;
    p->unk218 = sub_C3E60(&pos, p->unk1C0.y, flatLength(p->unk1C0.x, p->unk1C0.z), 0, 0, 1);
    if (p->unk218 == -3.4028235e38f) {
        PathNode *n = pathGetNode(sub_9BCF0(&pos, 0.0f));
        if (n)
            p->unk218 = n->pos.y;
    }
    if (!(u->flags & 0x80000))
        sub_A5CE0(p, 7, sub_B72E0);
}

/* one shot of a unit with several barrels: takes the round, gives its place and goes on to the next barrel. Returns 0 while the unit still waits (Unit.unk1C4).
   NONMATCHING: 2 of 322 instructions: the operands of the last sum, `to->z += p->pos.z`, are exchanged. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (instruction limit, 43 to 45%
   executed, 330 runs the same, none different) */
int sub_B4680(Prop *p, HeldGun *gun, int mode, int hand, Vec3 *out)
{
    Unit *u = p->unit;
    TypeDef *def = &g_typeDefs[u->type];
    WeaponDef *weapon = &off_4F9BAC[gun->weapon];
    int ammo = weapon->ammo;
    WeaponMode *how;

    if (mode == 1 && def->unk20 >= 0) {
        how = (WeaponMode *)sub_1B5660(weapon, 1);
        if (weapon->ammo2)
            ammo = weapon->ammo2;
    } else {
        how = (WeaponMode *)sub_1B5660(weapon, 0);
    }
    if (u->unk1C4 > 0.0f) {
        if (gun->unkF0 > 5) {
            SoundRequest request;

            sub_45390(&request);
            request.pos.x = p->pos.x;
            request.pos.y = p->pos.y;
            request.hasPos = 1;
            request.id = 3388;
            request.pos.z = p->pos.z;
            sub_45820(&request);
            gun->unkF0 = 0;
            if (mode == 1 || !(weapon->unk0C & 0x400))
                gun->unkF4 = 0;
        }
        return 0;
    }
    gun->charge = def->unk98 - gun->charge * def->unk98 * 0.5f + gun->charge;
    if (gun->charge >= 1.0f) {
        u->unk1C4 = def->unkA0;
        gun->charge = 1.0f;
    }
    if (hand == 4)
        u->rounds[ammo]--;
    sub_B3CF0(p, u->barrel, mode, out);
    u->unk1B0 = dword_4ED3C0[how->shake].start;
    if (mode == 1 && def->unk20 >= 0)
        u->unkB8 = def->unk04 * 0.25f;
    else
        u->unk198[u->barrel] = def->unk04;
    u->barrel++;
    if (u->barrel >= def->numParts)
        u->barrel = 0;
    if (hand == 4 || ((u->flags & 0x8000) && hand == 1)) {
        if (mode == 1 && def->unk20 >= 0)
            syncRand();
        else
            syncRand();
        if (dword_7B0CC0)
            sub_C7910(dword_7B0CC0, 0.03f, 0.8f, 0.2f, 0.8f);
        if (how->unk54 != -1 && def->unk24[1] >= 0 && def->unk24[2] >= 0 && u->unkD8) {
            Vec3 *from = &u->gun->unk10, *to = &u->gun->unk20;
            Chr *chr = u->unkD8->chr;
            float turn[16], own[16];

            matFromEuler(turn, p->unk0C0 * 0.017453292f, p->heading * 0.017453292f, p->unk0C8 * 0.017453292f);
            matFromEuler(own, u->unk1C * 0.017453292f, u->unk24 * 0.017453292f, u->unk2C * 0.017453292f);
            sub_153650(turn, own);
            from->x = modelGetPoint(p->obj->model, def->unk24[1])->x;
            from->y = modelGetPoint(p->obj->model, def->unk24[1])->y;
            from->z = modelGetPoint(p->obj->model, def->unk24[1])->z;
            to->x = modelGetPoint(p->obj->model, def->unk24[2])->x;
            to->y = modelGetPoint(p->obj->model, def->unk24[2])->y;
            to->z = modelGetPoint(p->obj->model, def->unk24[2])->z;
            matRotateVec(turn, from);
            matRotateVec(turn, to);
            from->x += p->pos.x;
            from->y += p->pos.y;
            from->z += p->pos.z;
            to->x += p->pos.x;
            to->y += p->pos.y;
            to->z += p->pos.z;
            sub_F7070(-1, 2, how->unk54, u->gun, 0, weapon, how, chr);
        }
    }
    return 1;
}
