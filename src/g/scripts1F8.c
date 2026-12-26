#include <math.h>
#include <string.h>
#include "scripts.h"
#include "actors.h"
#include "level.h"
#include "maths.h"
#include "sound.h"
#include "game.h"
#include "physics.h"
#include "effects.h"
#include "model.h"
#include "weapons.h"
#include "system.h"
#include "loadList.h"
#include "cpu.h"
#include "rooms.h"
#include "text.h"
#include "shots.h"
#include "curves.h"
#include "texture.h"
#include "nearby.h"
#include "chrcalls.h"
#include "hits.h"
#include "propcalls.h"
#include "worldcalls.h"
#include "soundcalls.h"


/* level scripts, 0x1F74B0 to 0x1FE960; levelScripts2.c was part of this file (dword_78DD98) */

float sub_16B930(int joint);
void  sub_16B8A0(int joint, float value);
void  sub_B0FB0(Damage *, int, int, float);
void  sub_1F8880(Prop *);
void  sub_1F88E0(Prop *prop);
void  sub_1F8FB0(Prop *);
void  sub_1F9040(Prop *);
void  sub_1F9090(Prop *);
void  sub_1FA6A0(Damage *hit);
void  sub_1F9610(int joint, int body);
void  sub_1FB490();
void  sub_1FB9C0();

void  sub_1F8CE0(Prop *);
void  sub_1FA730(void);
void  sub_16B900(int joint, int *bodyA, int *bodyB);

void  debugNull();
void  sub_1F9FF0(Prop *prop);
void  sub_1FBEA0(Prop *prop);
void  sub_1F92E0(Prop *prop), sub_1F9CA0(Prop *prop), sub_1FA640(Prop *prop), sub_1FA830(Prop *prop);

extern float dword_75C018, dword_75C020;
extern int   dword_75C01C, dword_75C024;
extern Emitter *dword_78DD9C;
extern EmitterDef dword_78DDE0;
extern ParticleDef dword_78DEC0;
extern FieldDef dword_78DDA0;
extern CsPak dword_502CE0[3], dword_502D28[3];
extern int   dword_75C030;      /* ticks */
extern float dword_502D74;
extern Vec3  dword_502D78[4];
static float dword_502DA8 = 0.02f, dword_502DAC = -0.2f, dword_502DB0 = 0.001f, dword_502DB4 = -0.2f;

static __forceinline void normalize(Vec3 *v)
{
    float lenSq = v->x * v->x + v->y * v->y + v->z * v->z;

    if (lenSq > 0.0000001f) {
        float s = divSqrt(1.0f, lenSq);

        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
}

extern float dword_78DD90;
void  sub_1FBAC0();

void  sub_1FACF0(Vec3 *from, Vec3 *to, float size, unsigned int colour, int texture);
void  sub_1FD550(void);
/* one drop of the fifteen of a splash, 132 bytes (guess) */
typedef struct SplashDrop {
    Vec3  pos, normal, speed;   /* 0x00 */
    float size;                 /* 0x24 */
    short moving;               /* 0x28 */
    short unk2A, unk2C, unk2E;
    Vec3  hitPos;               /* 0x30 where it meets the next wall */
    Piece *on;                  /* 0x3C the wall it creeps over, while moving is set */
    Wall *surface;              /* 0x40 the floor */
    Piece *next;                /* 0x44 the wall it meets */
    Vec3  trail[4];             /* 0x48 */
    float unk78;
    int   unk7C, unk80;
} SplashDrop;
extern SplashDrop *dword_78DD98;
extern int dword_78DD94;
#define RANDS() (((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f)
#define RAND1() ((((syncRand() * 2.3283064e-10f) - 0.5f) * 0.5f + 1.0f))

static __forceinline void drawWeapon(Prop *prop)
{
    Chr *chr = prop->chr;

    chr->unk094 = 2;
    U8(chr, 0x54C) = 0;
    sub_1BA220(chr, 1, 1000);
}

static __forceinline void pushFloat3Inline(float x, float y, float z)
{
    *g_vtxOut = x;
    g_vtxOut++;
    *g_vtxOut = y;
    g_vtxOut++;
    *g_vtxOut = z;
    g_vtxOut++;
}

#define SWAP_COLOUR(c) ((((c) << 16 | ((c) & 0xFF00)) << 8) | (((c) >> 16 | ((c) & 0xFF0000)) >> 8))
#define PUSH(type, value) *(type *)g_vtxOut = value; g_vtxOut++
#define BEAM_VERTEX(x, y, z, colour, u, v) \
    pushFloat3Inline(x, y, z); PUSH(unsigned int, SWAP_COLOUR(colour)); PUSH(float, u); PUSH(float, v)
extern int   dword_502D70;                  /* the last of the four voices */

static __inline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

/* 1 with the sign of x */
static __inline float signOf(float x)
{
    int bits = (*(int *)&x & 0x80000000) | 0x3F800000;
    return *(float *)&bits;
}

/* the place one and a half metres in front of the prop, turned with it (guess) */
static __forceinline void tipOf(Prop *prop, Vec3 *out)
{
    Vec3 tip;
    float m[16];

    tip.x = prop->pos.x;
    tip.y = prop->pos.y;
    tip.z = prop->pos.z + 1.5f;
    tip.x -= prop->pos.x;
    tip.y -= prop->pos.y;
    tip.z -= prop->pos.z;
    sub_153440(m, prop->heading);
    matTransformPoint(m, &tip);
    out->x = prop->pos.x + tip.x;
    out->y = prop->pos.y + tip.z;
    out->z = prop->pos.z + tip.z;
}

/* only with the flag 0x40: 25 boxes that fall into the room */
void sub_1F74B0(void)
{
    Prop *box[25];
    Vec3 pos, rot;
    int i;

    if (g_gameFlags & 0x40) {
        for (i = 0; i < 12; i++) {
            pos.x = 6.18f;
            pos.y = 6.52f;
            pos.z = 3.68f;
            rot.x = RANDS();
            rot.y = RANDS();
            rot.z = RANDS();
            rot.x *= 180.0f;
            rot.y *= 180.0f;
            rot.z *= 180.0f;
            pos.x *= RAND1();
            pos.y *= RAND1();
            pos.z *= RAND1();
            pos.y = 6.52f;
            box[i] = propCreate(460, &pos, &rot, 0, 0);
            box[i]->body = sub_16C170(box[i], 1);
            sub_172760(box[i]->body, box[i], 3, -1, 0xD00);
            sub_167880(box[i]->body);
        }
        for (i = 12; i < 25; i++) {
            pos.x = 6.18f;
            pos.y = 9.0f;
            pos.z = 3.68f;
            rot.x = RANDS();
            rot.y = RANDS();
            rot.z = RANDS();
            rot.x *= 180.0f;
            rot.y *= 180.0f;
            rot.z *= 180.0f;
            pos.x *= RAND1();
            pos.y *= RAND1();
            pos.z *= RAND1();
            pos.y = 11.0f;
            box[i] = propCreate(460, &pos, &rot, 0, 0);
            box[i]->body = sub_16C170(box[i], 1);
            sub_172760(box[i]->body, box[i], 3, -1, 0xD00);
            sub_167880(box[i]->body);
        }
    }
}

void sub_1F7870(void)
{
    sub_A5E40(1108);
    sub_A5E40(1151);
    sub_A5E40(1152);
    sub_45590(7);
    sub_45590(8);
    sub_D8C30();
}

/* start of the level: its paks, path nodes and effects */
void sub_1F78B0(void)
{
    Vec3 pos;

    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.1f;
    dword_75C030 = dword_4E8CEC * 3;
    dword_75C018 = 0.0f;
    dword_75C01C = -1;
    dword_75C020 = 0.0f;
    dword_75C024 = -1;
    sub_616D0(0, dword_502CE0, 3);
    sub_616D0(1, dword_502D28, 3);
    sub_61720(dword_502CE0, dword_502D28);
    if (g_players[0].prop)
        sub_A7070(g_players[0].prop, 1418);
    if (g_numPlayers > 1 && g_players[1].prop)
        sub_A7070(g_players[1].prop, 1395);
    g_pathNodes[sub_9CC40(1600)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1620)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1626)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1625)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1624)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1623)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1622)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1627)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1628)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1634)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1635)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1637)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1638)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1640)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1642)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1643)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1645)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1646)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1647)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1648)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1649)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1666)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1668)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1672)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1673)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1677)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1723)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1734)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1725)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1733)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1726)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1732)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1727)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1731)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1728)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1730)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1729)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1735)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1745)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1736)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1744)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1737)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1743)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1738)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1742)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1739)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1740)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1741)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1501)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1766)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1575)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1763)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1769)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1792)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1799)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1798)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1523)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1850)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1848)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1854)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1846)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1847)].flags |= 0x20000;
    dword_75C028 = 0;
    dword_75C02C = 0;
    dword_78DF44 = -1.0f;
    emitterDefInit(&dword_78DDE0, 0, 1, 1, 0.2f, 839, 0, 1.0f);
    sub_111680(0x7F7F7F00, 0x7F404000, 0, 1.0f, 0.0f, 0.0f, 0.1f);
    sub_1117F0(0.02f, 0.0f, 0.02f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 2.0f);
    sub_111920(0.0f, 0.0f, 1.8f, 0.0f);
    fieldDefInit(&dword_78DDA0, &pos, 0.1f, 656, 0xFF808080, 0xFFA03C00, 100.0f, 200.0f, 0.3f, 0.3f);
    sub_111A10(0.1f, 0, 0x7F64641E);
    particleDefInit(&dword_78DEC0, (int)&dword_78DDE0, 0, 0, 1.0f, 3.0f, 0.3f);
    sub_111510(0.1f, 0.0f, 400.0f, 0.0f);
    sub_1114F0(0.1f, 0.0f);
    sub_111550((int)&dword_78DDA0);
    sub_111AE0(&dword_78DD9C, &dword_78DEC0, 0, &pos, &pos);
    emitterDisable(dword_78DD9C);
}

/* two sounds whose volume depends on the room */
void sub_1F8320(void)
{
    float a = 0.0f, b = 0.0f;
    SoundPad *rec;

    switch (dword_7B0C7C->unkF54) {
    case 1:
        rec = sub_44850(1004);
        if (rec && rec->flags & 1)
            break;
        /* fall through */
    case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15:
    case 16: case 20: case 21: case 26:
        a = 1.0f;
        break;
    case 23: case 37: case 38: case 39: case 40:
        break;
    default:
        b = 0.6f;
        break;
    }
    approachValue(&dword_75C018, a, 0.03f);
    approachValue(&dword_75C020, b, 0.02f);
    sub_468A0(&dword_75C01C, 0, 7, dword_75C018, 50.0f, 1.0f, 0);
    sub_468A0(&dword_75C024, 0, 8, dword_75C020, 50.0f, 1.0f, 0);
}

/* which part of animation 1622 is playing, 0 to 3; 0 when it is none of them */
int sub_1F8430(Prop *prop, int *part)
{
    int frame;
    AnimSlot *slot = modelGetAnimSlot(prop);

    if (slot->anim != 1622)
        return 0;
    if (part) {
        animSlotGetFrames(slot, &frame, 0);
        if (frame >= 42 && frame <= 110) {
            *part = 0;
            return 1;
        }
        if (frame >= 125 && frame <= 165) {
            *part = 1;
            return 1;
        }
        if (frame >= 175 && frame <= 220) {
            *part = 2;
            return 1;
        }
        if (frame >= 240 && frame <= 300) {
            *part = 3;
            return 1;
        }
    }
    return 0;
}

#define SQ(x) ((x) * (x))
#define DISTANCE(a, b) ((float)sqrt(SQ((a).x - (b).x) + SQ((a).y - (b).y) + SQ((a).z - (b).z)))

/* puts an emitter where the hand(?) of the character touches */
void sub_1F84E0(Prop *prop)
{
    float m[16];
    Vec3 pos, target;
    int part;

    pos.x = 0.13f;
    pos.y = 0.125f;
    pos.z = 0.0f;
    if (!sub_1F8430(prop, &part)) {
        dword_78DD9C->flags &= ~0x400000;
        sub_10EB90(dword_78DD9C, 0.0f);
    } else {
        sub_1534E0(m, prop->pos.x, prop->pos.y, prop->pos.z, DEG(prop->heading));
        sub_153650(m, prop->obj->mtx + S32(prop->obj->bones, 0x54) * 16);
        matTransformPoint(m, &pos);
        target.x = dword_502D78[part].x;
        target.y = dword_502D78[part].y;
        target.z = dword_502D78[part].z;
        dword_502D74 = DISTANCE(pos, target);
        dword_502D74 = MAX(0.0f, dword_502D74) + 0.1f;
        emitterSetPos(dword_78DD9C, &target);
        sub_10EB90(dword_78DD9C, 1.0f);
        dword_78DD9C->flags |= 0x400000;
    }
}

/* sway: timer is the strength, which goes to `target` */
static int sub_1F8690(Prop *prop, float target)
{
    float *strength = &prop->timer;
    Vec3 pos;
    float dt = 1.0f / dword_4E8CEC;
    int done;

    dt *= dword_4E794C;
    done = approachValue(strength, target, dt * 0.05f);
    pos.x = prop->centre.x + prop->pos.x;
    pos.y = prop->centre.y + prop->pos.y;
    pos.z = prop->centre.z + prop->pos.z;
    pos.y -= 5.0f;
    if (sub_468A0(&prop->sound22C, &pos, 1556, (*strength * 50.0f) * 1.2f, 35.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
    prop->unk0E0 = (sineOf(dword_7DE318 * 0.66f) * *strength) / MAX(prop->unk1C0.x * 2.0f, 1.0f);
    F32(prop, 0xE4) = (cosineOf(dword_7DE318 * 0.99f) * *strength) / MAX(prop->unk1C0.z * 2.0f, 1.0f);
    return done;
}

void sub_1F8830(Prop *prop)
{
    sub_1F8690(prop, 0.02f);
}

void sub_1F8850(Prop *prop)
{
    if (sub_1F8690(prop, 0.0f) && prop->sound22C < 0)
        sub_A5CE0(prop, 3, 0);
}

/* blinking light */
void sub_1F8880(Prop *prop)
{
    float dt = 1.0f / dword_4E8CEC;

    prop->timer -= dt * dword_4E794C;
    if (prop->timer <= 0.0f) {
        prop->timer = 0.9f;
        prop->obj->shownParts ^= 9;
    }
}

/* moves a value towards its goal by speed in a second; the result is the new value */
static __forceinline float stepTo(float *value, float goal, float speed, float dt)
{
    if (absf(*value - goal) < dt * speed)
        *value = goal;
    else if (*value < goal)
        *value += dt * speed;
    else if (*value > goal)
        *value -= dt * speed;
    return *value;
}

/* the fan turns for a while and then runs out; sparks fly from its tip as it does */
void sub_1F88E0(Prop *prop)
{
    float dt = 1.0f / dword_4E8CEC;
    Vec3 before, now, way;

    dt *= dword_4E794C;
    tipOf(prop, &before);
    if (prop->timer >= 0.0f) {
        prop->heading += stepTo(&prop->unk0D0, 15.0f, 5.0f, dt) * dt;
        prop->timer -= dt;
    } else if (prop->timer >= -2.0f) {
        if (prop->unk0D0 > 0.0f) {
            Fx *fx;

            prop->unk0D0 -= dt * 5.0f;
            prop->heading += prop->unk0D0 * dt;
            tipOf(prop, &now);
            way.x = now.x - before.x;
            way.y = now.y - before.y;
            way.z = now.z - before.z;
            normalize(&way);
            fx = sub_100AA0(0, 54, sub_1CDAE0() != 1 ? 0x80000 : 0, &now, &way, 0.0f);
            fxSetBrightness(fx, sub_153BD0());
            prop->timer -= dt;
        } else {
            prop->obj->shownParts = 35;
            sub_A5CE0(prop, 3, 0);
        }
    }
}

void sub_1F8C60(void)
{
    Prop *list[2];
    int i, n;

    sub_B7600('DGBT')->prop->obj->shownParts = 28;
    n = propGroupList('DARM', list, 2);
    for (i = 0; i < n; i++) {
        list[i]->timer = 2.25f;
        sub_A5CE0(list[i], 3, sub_1F88E0);
    }
}

void sub_1F8CE0(Prop *prop)
{
    float dt = 1.0f / dword_4E8CEC;

    prop->timer -= dt * dword_4E794C;
    if (prop->timer <= 0.0f) {
        prop->obj->shownParts ^= 3;
        prop->timer = sub_153BD0() * 0.8f;
    }
}

/* rise back to the height at 0xAC after a delay */
void sub_1F8D40(Prop *prop)
{
    float dt = 1.0f / dword_4E8CEC;
    float offset;

    dt *= dword_4E794C;
    if (prop->timer > 0.0f) {
        prop->timer -= dt;
    } else {
        offset = prop->pos.y - prop->unk0AC;
        prop->flags018 |= 0x40;
        prop->pos.y += MAX(prop->unk0B8 * absf(offset) * dt, 0.001f);
        if (offset >= 0.0f) {
            prop->pos.y = prop->unk0AC;
            sub_A5CE0(prop, 3, 0);
        }
    }
}

void sub_1F8E20(Prop *prop)
{
    Mover *data = prop->mover;
    float dt = 1.0f / dword_4E8CEC;
    float step;

    dt *= dword_4E794C;
    prop->timer -= dt;
    step = (sineOf(prop->timer * 5.0265484f) + 1.3f) * prop->unk0D0 * dt;
    prop->unk0CC += step;
    data->angle += step * 0.16f;
    if (data->angle >= 1.98f) {
        prop->timer = 0.0f;
        data->angle = 1.98f;
        sub_A5CE0(prop, 3, 0);
    }
}

/* a wheel that comes up to speed */
void sub_1F8EF0(Prop *prop)
{
    float dt = 1.0f / dword_4E8CEC;

    dt *= dword_4E794C;
    approachValue(&prop->unk0D0, 560.0f, dt * 240.0f);
    prop->unk0C0 += prop->unk0D0 * dt;
    if (prop->unk0C0 > 360.0f)
        prop->unk0C0 -= 360.0f;
    sub_468A0(&prop->sound22C, sub_A5A60(prop), 1553, prop->unk0D0 * (1.0f / 560.0f), 50.0f, 1.0f, 0);
}

void sub_1F8FB0(Prop *prop)
{
    float *angle = &prop->mover->angle;
    float fps = (float)dword_4E8CEC;
    float dt = 60.0f / fps;
    float step = dt * dword_4E794C * 7.0f;
    if (approachValue(angle, 30.0f, step))
        sub_A5CE0(prop, 3, 0);
}

void sub_1F9000(Prop *prop)
{
    Mover *data = prop->mover;

    if (data->angle < 30.0f)
        data->angle += dword_4E794C * 7.0f;
    else
        sub_A5CE0(prop, 3, 0);
}

void sub_1F9040(Prop *prop)
{
    float dt = 1.0f / dword_4E8CEC;

    dt *= dword_4E794C;
    if (prop->timer <= 0.0f)
        prop->obj->shownParts = 1;
    prop->timer -= dt;
}

void sub_1F9090(Prop *prop)
{
    Mover *data = prop->mover;

    if (data->angle < 180.0f)
        data->angle += dword_4E794C * 7.0f;
    else
        sub_A5CE0(prop, 3, 0);
}

void sub_1F90D0(Damage *hit)
{
    Prop *prop = hit->target;

    prop->health -= hit->amount;
    if (prop->health <= 0.0f) {
        Vec3 pos;

        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        prop->health = 0.0f;
        prop->flags &= ~0x10;
        prop->state = 2;
        sub_EFBD0(21, 0, &pos, &prop->unk284, 0, prop, 0.0f, 1);
    }
}

/* lock the joint once it has come to rest */
/* swings with the speed unk0B8: state 0 and 1 while it accelerates one way and the other, 2 while it comes to rest */
void sub_1F9170(Prop *prop)
{
    float t;
    float dt = 1.0f / dword_4E8CEC;

    dt *= dword_4E794C;
    switch (prop->state) {
    case 0:
        prop->unk0B8 += dword_502DA8;
        prop->timer += prop->unk0B8 * dt;
        if (prop->timer >= 0.0f)
            prop->state = 1;
        break;
    case 1:
        prop->unk0B8 += dword_502DAC;
        t = prop->unk0B8 * dt + prop->timer;
        prop->timer = t;
        if (dword_502DB4 >= t) {
            prop->state = 0;
            prop->timer = 0.0f;
            prop->unk0B8 = 0.0f;
        }
        break;
    case 2:
        prop->unk0B8 *= 1.0f - dword_502DB0 * dword_4E794C;
        if (absf(prop->unk0B8) < dt) {
            prop->unk0B8 = 0.0f;
            sub_A5CE0(prop, 3, 0);
        }
        break;
    }
    if (sub_468A0(&prop->sound22C, sub_A5A60(prop), 1552, 1.1f, 15.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

void sub_1F92E0(Prop *prop)
{
    sub_153240(prop->obj->mtx);
    sub_153550(prop->obj->mtx + 16, 0.0f, prop->timer, 0.0f);
    sub_153240(prop->obj->mtx + 32);
    prop->flags |= 0x200000;
}

/* breaks when a prop of kind 0x400000 hits it fast enough.
   NONMATCHING: the zero of the negations is kept in xmm0 for the comparison of the health. Differential test INCOMPLETE */
void sub_1F9330(Damage *hit)
{
    Prop *prop = hit->target;
    Vec3 pos, dir, speed;

    if (hit->unk24)
        return;
    if (hit->position) {
        pos.x = hit->position->x;
        pos.y = hit->position->y;
        pos.z = hit->position->z;
    } else {
        pos.x = prop->pos.x;
        pos.y = prop->pos.y;
        pos.z = prop->pos.z;
    }
    if (hit->unk2C) {
        dir.x = 0.0f - hit->unk2C->x;
        dir.y = 0.0f - hit->unk2C->y;
        dir.z = 0.0f - hit->unk2C->z;
    } else if (hit->direction) {
        dir.x = hit->direction->x;
        dir.y = hit->direction->y;
        dir.z = hit->direction->z;
    } else {
        float x = prop->pos.x - pos.x;
        float y = prop->pos.y - pos.y;
        float z = prop->pos.z - pos.z;
        float lenSq = x * x + y * y + z * z;

        dir.x = x;
        dir.y = y;
        dir.z = z;
        if (lenSq > 0.0000001f) {
            float s = divSqrt(1.0f, lenSq);

            dir.x = s * x;
            dir.y = s * y;
            dir.z = s * z;
        }
    }
    if (prop->health > 0.0f && !hit->unk24 && hit->attacker && hit->attacker->kind == 0x400000) {
        sub_166060(hit->attacker->body, &pos, &speed);
        if (absf(speed.x * dir.x + speed.y * dir.y + speed.z * dir.z) > 3.5f)
            prop->health = 0.0f;
    }
    sub_172170(hit);
}

/* the sound of a prop on a joint, louder the faster it turns */
void sub_1F9540(Prop *prop)
{
    float volume = -1.0f;
    int joint = sub_16B8C0(prop->state);

    if (joint >= 0) {
        int body;

        sub_16B900(joint, &body, 0);
        if (body) {
            float *v = sub_167A10(body);

            volume = (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) * 5.0f - 0.2f;
            if (volume > 1.0f)
                volume = 1.0f;
        }
    }
    if (sub_468A0(&prop->sound22C, &prop->pos, 1550, volume, 50.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

void sub_1F9610(int joint, int body)
{
    Prop *prop = sub_1656B0(body);

    if (absf(sub_16B930(joint)) < 0.05f) {
        sub_16B8A0(joint, 0.0f);
        bodySetFlags(body, bodyGetFlags(body) | 0x200100);
        prop->state = 2;
    } else {
        bodySetFlags(body, bodyGetFlags(body) & ~0x200100);
    }
}

/* start a prop on a joint swinging, away from the nearer end; state says which way it goes */
void sub_1F96A0(Prop *prop)
{
    int joint = sub_16B8C0(prop->state);

    if (joint >= 0) {
        int body;
        Prop *door;

        sub_16B900(joint, &body, 0);
        door = sub_1656B0(body);
        sub_167880(body);
        bodySetFlags(body, bodyGetFlags(body) | 0x200100);
        switch (door->state) {
        case 0: {
            float angle = sub_16B930(joint);
            float other;

            sub_16B7C0(joint, sub_1F9610);
            other = angle - -1.0471976f;
            if (absf(other) <= absf(angle)) {
                door->state = 2;
                sub_16B8A0(joint, 0.01f);
            } else {
                door->state = 1;
                sub_16B8A0(joint, -0.01f);
            }
            break;
        }
        case 2:
            door->state = 1;
            sub_16B8A0(joint, -0.01f);
            sub_16B7C0(joint, sub_1F9610);
            break;
        case 1:
            door->state = 2;
            sub_16B8A0(joint, 0.01f);
            sub_16B7C0(joint, sub_1F9610);
            break;
        }
    }
}


void sub_1F9A40(Prop *prop, Damage *by)
{
    if (!sub_2273C0(1)) {
        Damage hit;
        Prop *target = by->target;
        Vec3 pos, from, dir;

        pos.x = target->centre.x + target->pos.x;
        pos.y = target->centre.y + target->pos.y;
        pos.z = target->centre.z + target->pos.z;
        from.x = prop->centre.x + prop->pos.x;
        from.y = prop->centre.y + prop->pos.y;
        from.z = prop->centre.z + prop->pos.z;
        dir.x = pos.x - from.x;
        dir.y = pos.y - from.y;
        dir.z = pos.z - from.z;
        normalize(&dir);
        sub_B91F0(&hit);
        hit.unk24 = 18;
        hit.target = target;
        hit.attacker = prop;
        hit.position = &pos;
        hit.unk2C = &dir;
        hit.amount = 2.0f;
        sub_BD0F0(&hit);
    }
}

/* slides two parts along z: mode 1 back to 0, mode 2 out to 10 */
void sub_1F9BC0(Prop *prop)
{
    Mover *data = prop->mover;
    float m[16];
    float dt;

    switch (data->mode) {
    case 2:
        dt = 1.0f / dword_4E8CEC;
        F32(data, 0x0C) += dt * 2.0f;
        if (F32(data, 0x0C) > 10.0f) {
            F32(data, 0x0C) = 10.0f;
            data->mode = 3;
        }
        break;
    case 1:
        dt = 1.0f / dword_4E8CEC;
        F32(data, 0x0C) -= dt * 2.0f;
        if (F32(data, 0x0C) < 0.0f) {
            F32(data, 0x0C) = 0.0f;
            data->mode = 0;
        }
        break;
    }
    sub_153550(m, 0.0f, 0.0f, 0.0f - F32(data, 0x0C));
    sub_1531D0(prop->obj->mtx + 16, m);
    sub_1531D0(prop->obj->mtx + 32, m);
}

void sub_1F9CA0(Prop *prop)
{
    Mover *data = prop->mover;

    switch (data->mode) {
    case 0:
    case 1:
        data->mode = 2;
        break;
    case 2:
    case 3:
        data->mode = 1;
        break;
    }
}

/* show the health of the boss; -1: a new one */
void sub_1F9CE0(void)
{
    Chr *chr = sub_277FE0();

    if (chr) {
        Prop *prop = chr->prop;

        dword_7B0C7C->target = prop;
        if (dword_78DF44 == -1.0f) {
            prop->unk268 = messageAlloc();
            sub_12C830(prop->unk268, prop);
            dword_75C028 = 1;
        } else {
            prop->health = prop->maxHealth * dword_78DF44;
            dword_75C02C = 1;
        }
    }
}

void sub_1F9D50(void)
{
    Prop *prop;
    Chr *actor = sub_277FE0();

    if (actor) {
        prop = actor->prop;
        prop->unk268 = 0;
        dword_7B0C7C->target = 0;
        dword_78DF44 = prop->health / prop->maxHealth;
        dword_75C028 = 0;
        dword_75C02C = 0;
    }
}

/* the boss loses health all the time: until the roof falls, and at the end */
void sub_1F9DA0(void)
{
    if (dword_75C028) {
        Prop *roof = propFindByName('ROOF');

        if (roof && !roof->state) {
            Prop *boss = sub_277FE0()->prop;
            float rate = byte_7DE457 == 0 ? 0.015f : byte_7DE457 == 2 ? 0.035f : 0.025f;
            float dt = 1.0f / dword_4E8CEC;

            dt *= dword_4E7944;
            boss->health -= dt * rate;
            if (boss->health < 0.0f) {
                roof->state = 1;
                dword_75C028 = 0;
                sub_BD090(boss);
            }
        }
    }
    if (dword_75C02C) {
        Prop *boss = sub_277FE0()->prop;
        float rate = byte_7DE457 == 0 ? 0.015f : byte_7DE457 == 2 ? 0.035f : 0.025f;
        float dt = 1.0f / dword_4E8CEC;

        dt *= dword_4E7944;
        boss->health -= dt * rate;
        if (boss->health < 0.0f) {
            Vec3 a, b, c, dir;

            dir.x = 1.0f;
            dir.y = 0.0f;
            dir.z = 0.0f;
            a.x = -69.5f;
            a.y = 2.71f;
            a.z = 46.7f;
            b.x = -71.1f;
            b.y = 3.2f;
            b.z = 42.8f;
            c.x = -73.1f;
            c.y = 2.7f;
            c.z = 34.0f;
            sub_EFBD0(22, 23, &a, &dir, 0, 0, 0.0f, 1);
            sub_EFBD0(22, 23, &b, &dir, 0, 0, 0.0f, 1);
            sub_EFBD0(22, 23, &c, &dir, 0, 0, 0.0f, 1);
            dword_75C02C = 0;
            sub_BD090(boss);
        }
    }
}

/* the tank: four explosions, and a fifth of a second later it is thrown up */
void sub_1F9FF0(Prop *prop)
{
    if (prop->state) {
        Vec3 pos, up, force, left, spot, move;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        pos.x = 0.9f;
        pos.y = -3.0f;
        pos.z = -1.2f;
        force.x = 0.0f;
        force.y = 1500000.0f;
        force.z = 0.0f;
        left.x = -1.0f;
        left.y = 0.0f;
        left.z = 0.0f;
        spot.x = -13.24f;
        spot.y = 1.06f;
        spot.z = 39.33f;
        if (prop->timer > 0.2f) {
            prop->pos.y += 0.6f;
            if (!prop->body) {
                prop->body = sub_16C170(prop, 1);
                sub_172760(prop->body, prop, 3, -1, 0x200900);
                sub_16B790(prop->body, 16, -15);
            }
            sub_171100(prop->body, &pos, &force);
            prop->state = 0;
            sub_A5CE0(prop, 3, 0);
        } else if (prop->timer == 0.0f) {
            vecAdd(&move, &prop->pos, &pos);
            vecAdd(&pos, &prop->centre, &move);
            sub_EFBD0(22, 23, &pos, &up, 0, prop, 0.0f, 1);
            pos.z += 2.0f;
            sub_EFBD0(18, 23, &pos, &up, 0, prop, 0.0f, 1);
            pos.z += 2.0f;
            pos.y -= 2.0f;
            sub_EFBD0(22, 23, &pos, &up, 0, prop, 0.0f, 1);
            sub_EFBD0(22, 23, &spot, &left, 0, prop, 0.0f, 1);
        }
        prop->timer += (1.0f / dword_4E8CEC) * dword_4E794C;
    }
}

/* a lever(?) that is pulled and turned: timer runs while state is set */
void sub_1FA290(Prop *prop)
{
    float a[16], b[16], c[16];
    Vec3 axisX, axisZ;
    float turn, shift, t;
    Vec3 *point;
    float time = sub_153890() * (1.0f / dword_4E8CEC);

    axisZ.x = 0.0f;
    axisZ.y = 0.0f;
    axisZ.z = 1.0f;
    axisX.x = 1.0f;
    axisX.y = 0.0f;
    axisX.z = 0.0f;
    turn = 0.7853982f;
    shift = 0.0f;
    point = partPoints(prop->obj->model, 0);
    prop->obj->shownParts = (int)(time * 3.0f) & 1 ? 2 : 1;
    if (padGetButtons(0) & 0x80)
        prop->timer = 0.0f;
    if (prop->state)
        prop->timer += 1.0f / dword_4E8CEC;
    t = prop->timer;
    if (t <= 1.0f) {
        turn = t * 0.7853982f;
    } else {
        t -= 1.0f;
        if (t > 0.3f) {
            t -= 0.3f;
            if (t < 1.0f) {
                shift = t * 0.1f;
            } else {
                t -= 1.0f;
                if (t < 0.2f) {
                    shift = (1.0f - t * 5.0f) * 0.1f + t * 0.39999998f;
                } else {
                    t -= 0.2f;
                    if (t < 0.1f) {
                        shift = (1.0f - t * 10.0f) * 0.08f + t * 0.90000004f;
                    } else {
                        shift = 0.090000004f;
                        prop->state = 0;
                    }
                }
            }
        }
    }
    sub_153550(a, shift, 0.0f, 0.0f);
    sub_1536E0(b, shift * 12.566371f, &axisX, point);
    sub_153650(a, b);
    sub_1536E0(c, 0.0f - turn, &axisZ, point);
    matMul(prop->obj->mtx + 16, a, c);
}

void sub_1FA4E0(Prop *prop)
{
    KeyedProp *key = sub_B7600('SWWL');
    int i;

    if (key)
        prop->unk0D0 = key->unk40 != 0.0f ? 2.2f : 0.0f;
    if (prop->unk0D0 != 0.0f) {
        for (i = 0; i < dword_4E7944; i++) {
            if (prop->timer > prop->unk0D0)
                prop->timer *= 0.992f;
            else
                prop->timer *= 1.01f;
        }
    }
    if (prop->timer < 0.19634955f)
        prop->timer = 0.19634955f;
}

void sub_1FA5A0(Prop *prop)
{
    Vec3 axis;
    Vec3 *point;

    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    point = PART_POINTS(prop->obj->model, 0);
    sub_153240(prop->obj->mtx);
    sub_1536E0(prop->obj->mtx + 16, (sub_153BD0() - 0.5f) * (prop->timer - 0.19634955f) * 0.02f + prop->timer, &axis, point);
    prop->flags |= 0x200000;
}

void sub_1FA640(Prop *prop)
{
    void *matrix;

    matrix = sub_151640();
    sub_153240(matrix);
    objSetPartAnim(prop->obj, 0, matrix);
    matrix = sub_151640();
    sub_153240(matrix);
    objSetPartAnim(prop->obj, 1, matrix);
    matrix = sub_151640();
    sub_153240(matrix);
    objSetPartAnim(prop->obj, 2, matrix);
}

void sub_1FA6A0(Damage *hit)
{
    Prop *prop = hit->target;

    prop->health -= hit->amount;
    if (prop->health <= 0.0f) {
        Vec3 dir;

        dir.x = 0.0f;
        dir.y = -1.0f;
        dir.z = 0.0f;
        sub_EFBD0(4, 23, &prop->pos, &dir, 0, prop, 0.0f, 1);
        propFree(prop);
    } else if (prop->body) {
        sub_1711D0(hit, 0);
    }
}

/* every tick of the level: the actors of the scenes take their weapons */
void sub_1FA9C0(void)
{
    Prop *hitp = sub_15BA10('HTIP');
    Prop *dp07 = sub_15BA10('DP07');
    Prop *dp08 = sub_15BA10('DP08');
    Prop *dp09 = sub_15BA10('DP09');
    Prop *dp10 = sub_15BA10('DP10');

    sub_1F8320();
    sub_1F9DA0();
    if (hitp) {
        sub_1F84E0(hitp);
        if (modelIsPlaying(hitp, 1604)) {
            if (sub_61570(hitp, 1) || sub_59DB0(hitp, 1604)) {
                Chr *chr = hitp->chr;

                U8(chr, 0x54E) = 0;
                chr->unk094 = 0;
            }
        } else if (modelIsPlaying(hitp, 1605)) {
            if (sub_61570(hitp, 1) || sub_59DB0(hitp, 1605))
                drawWeapon(hitp);
        }
    }
    if (dp07 && sub_61570(dp07, 1)) {
        AnimSlot *slot = modelGetAnimSlot(dp07);

        if (S32(slot, 0) == 1683)
            drawWeapon(dp07);
        if (S32(slot, 0) == 1685)
            drawWeapon(dp07);
    }
    if (dp08 && sub_61570(dp08, 1)) {
        AnimSlot *slot = modelGetAnimSlot(dp08);

        if (S32(slot, 0) == 1683)
            drawWeapon(dp08);
        if (S32(slot, 0) == 1685)
            drawWeapon(dp08);
        if (S32(slot, 0) == 1686)
            drawWeapon(dp08);
    }
    if (dp10 && sub_61570(dp10, 1)) {
        AnimSlot *slot = modelGetAnimSlot(dp10);

        if (S32(slot, 0) == 1683)
            drawWeapon(dp10);
    }
    if (dp09 && sub_61570(dp09, 1)) {
        AnimSlot *slot = modelGetAnimSlot(dp09);

        if (S32(slot, 0) == 1683)
            drawWeapon(dp09);
        if (S32(slot, 0) == 1684)
            drawWeapon(dp09);
    }
    if (dword_7B0C7C && (dword_7B0C7C->unkF54 == 21 || dword_7B0C7C->unkF54 == 26)) {
        AnimSlot *slot = modelGetAnimSlot(dword_7B0C7C->prop);

        if (S32(slot, 0) == 1639 && F32(slot, 8) > 3.0f)
            sub_2274C0(8, 0.0f);
    }
}

/* a beam of three crossed strips; it fades out towards its end and its texture starts at random */
void sub_1FACF0(Vec3 *from, Vec3 *to, float size, unsigned int colour, int texture)
{
    float shift = sub_153BD0();
    Vec3 way, side, off, v;
    unsigned int faint = colour & 0xFFFFFF00;
    int i;

    way.x = to->x - from->x;
    way.y = to->y - from->y;
    way.z = to->z - from->z;
    side.x = way.y * 0.0f - way.z * 1.0f;
    side.y = way.z * 0.0f - way.x * 0.0f;
    side.z = way.x * 1.0f - way.y * 0.0f;
    if (absf(side.y) > 0.01f) {
        float square = side.z * side.z + side.x * side.x;

        if (square > 0.0000001f) {
            float inv = divSqrt(1.0f, square);

            side.x *= inv;
            side.z *= inv;
        }
    }
    for (i = 0; i < 3; i++) {
        int angle = (int)(((i * 0.33333334f) * 3.1415927f) * 325.94931f + 0.5f);

        off.x = dword_7A38A0[angle & 0x7FF] * side.x * size;
        off.y = dword_7A38A0[(angle + 512) & 0x7FF] * size;
        off.z = dword_7A38A0[angle & 0x7FF] * side.z * size;
        sub_1CD90(2, 146, 0, 4, texture);
        v.x = from->x + off.x;
        v.y = from->y + off.y;
        v.z = from->z + off.z;
        BEAM_VERTEX(v.x, v.y, v.z, colour, shift, 0.0f);
        v.x = to->x + off.x * 0.5f;
        v.y = to->y + off.y * 0.5f;
        v.z = to->z + off.z * 0.5f;
        BEAM_VERTEX(v.x, v.y, v.z, faint, shift + 1.0f, 0.0f);
        v.x = from->x - off.x;
        v.y = from->y - off.y;
        v.z = from->z - off.z;
        BEAM_VERTEX(v.x, v.y, v.z, colour, shift, 1.0f);
        v.x = to->x - off.x * 0.5f;
        v.y = to->y - off.y * 0.5f;
        v.z = to->z - off.z * 0.5f;
        BEAM_VERTEX(v.x, v.y, v.z, faint, shift + 1.0f, 1.0f);
        sub_1D380();
    }
}

/* the two beams from the eyes of 'HTIP' */
void sub_1FB170(void)
{
    Vec3 left, right, target, end, way;
    float m[16];
    Prop *prop;
    int which;

    left.x = 0.13f;
    left.y = 0.125f;
    left.z = 0.065f;
    right.x = 0.13f;
    right.y = 0.125f;
    right.z = -0.065f;
    prop = sub_15BA10('HTIP');
    if (prop && sub_1F8430(prop, &which)) {
        sub_1534E0(m, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
        sub_153650(m, prop->obj->mtx + prop->obj->bones->head * 16);
        matTransformPoint(m, &left);
        matTransformPoint(m, &right);
        target.x = dword_502D78[which].x;
        target.y = dword_502D78[which].y;
        target.z = dword_502D78[which].z;
        sub_19D70(2);
        sub_19650(2);
        way.x = target.x - left.x;
        way.y = target.y - left.y;
        way.z = target.z - left.z;
        end.x = (2.0f / dword_502D74) * way.x + left.x;
        end.y = (2.0f / dword_502D74) * way.y + left.y;
        end.z = (2.0f / dword_502D74) * way.z + left.z;
        sub_1FACF0(&left, &end, 0.02f, 0x7F1F1F7F, texGetId(830));
        way.x = target.x - right.x;
        way.y = target.y - right.y;
        way.z = target.z - right.z;
        end.x = (2.0f / dword_502D74) * way.x + right.x;
        end.y = (2.0f / dword_502D74) * way.y + right.y;
        end.z = (2.0f / dword_502D74) * way.z + right.z;
        sub_1FACF0(&right, &end, 0.02f, 0x7F1F1F7F, texGetId(830));
    }
}

void sub_1FB3D0(Prop *prop)
{
    float dt = 1.0f / dword_4E8CEC;
    float angle, turns;

    dt *= dword_4E794C;
    approachValue(&prop->unk0D0, 15.0f, dt * 3.0f);
    angle = prop->unk0D0 * dt + prop->heading;
    turns = (float)floor(angle * (1.0f / 360.0f));
    prop->heading = angle - turns * 360.0f;
    sub_468A0(&prop->sound22C, &prop->pos, 1547, prop->unk0D0 * (1.0f / 15.0f), 20.0f, 1.0f, 0);
}

void sub_1FB5E0(int unused)
{
    Prop *list[2];
    KeyedProp *target = sub_B7600('DGBT');
    Prop *door = propFindByName('DGTR');
    Prop *prop = target->prop;

    if (door) {
        sub_A5CE0(door, 3, sub_1F8830);
        sub_A5CE0(door, 2, sub_1FB490);
        sub_A5CE0(prop, 4, sub_1F8880);
        prop->timer = 0.25f;
        prop->obj->shownParts = 28;
        propGroupList('DARM', list, 2);
        sub_A5CE0(list[0], 3, sub_1FB3D0);
        sub_A5CE0(list[1], 3, sub_1FB3D0);
    }
}

void sub_1FBC20(void)
{
    KeyedProp *spawn = sub_B7600('BDBT');
    Prop *prop = spawn->prop;

    spawn->unk40 = 0.0f;
    sub_A5CE0(prop, 3, sub_1F9000);
    sub_A5CE0(prop, 2, sub_1FBAC0);
    prop->obj->shownParts = 1;
    sub_B8590(spawn, g_players->prop);
    sub_2274C0(3, 0.0f);
}

void sub_1FBC80(void)
{
    KeyedProp *a = sub_B7600('BDEG');
    KeyedProp *b = sub_B7600('BDBT');
    Prop *wheel, *prop, *other;

    soundPlayAt(1543, &a->prop->pos);
    wheel = propFindByName('BFAN');
    prop = a->prop;
    other = b->prop;
    a->unk40 = 0.0f;
    sub_A5CE0(prop, 3, sub_1F8FB0);
    sub_A5CE0(prop, 2, sub_1FB9C0);
    sub_A5CE0(wheel, 3, sub_1F8EF0);
    other->timer = 1.0f;
    other->obj->shownParts = 2;
    sub_A5CE0(other, 3, sub_1F9040);
}

void sub_1FBD60(void)
{
    KeyedProp *key = sub_B7600('EGSW');
    Prop *gate, *prop;

    key->flags |= 1;
    gate = propFindByName('EENG');
    prop = key->prop;
    key->unk40 = 0.0f;
    sub_A5CE0(prop, 3, sub_1F9090);
    sub_A5CE0(prop, 2, sub_1FB9C0);
    sub_A5CE0(gate, 3, sub_1F8850);
    soundPlayAt(1557, sub_A5A60(gate));
    sub_2274C0(1, 0.0f);
}

void sub_1FBE20(Damage *hit)
{
    Prop *by = hit->attacker;
    Prop *prop;

    if (!by)
        by = hit->weapon;
    prop = hit->target;
    if (by && hit->type == 23 && by->modelNum == 1120 && prop->name != 'SDTR') {
        sub_21910(1558, 1.3f, sub_A5A60(prop));
        sub_B0FB0(hit, 2, 124, 10000.0f);
        if (prop->name == 'SDBU')
            sub_2274C0(10, 0.0f);
    }
}

void sub_1FA730(void)
{
    Prop *prop = propFindByName('SHEL');

    prop->state = prop->state + dword_4E7944 * 2 < dword_4E8CEC ? prop->state + dword_4E7944 * 2 : dword_4E8CEC;
    prop->flags018 |= 0x40;
}

/* throws the shell */
static void sub_1FA770(Prop *shell)
{
    if (shell->flags & 0x200000) {
        Prop *prop;

        shell->pos.y += 0.05f;
        prop = sub_1727A0(shell->obj, 1, 1120, -1, 0.0f, 90.0f, 0.0f, 3, 0x2800C80, 0.0f);
        if (prop) {
            sub_1677E0(prop->body);
            shell->pos.y -= 0.05f;
            prop->flags09C |= 0x30;
            prop->flags |= 0x10;
            prop->maxHealth = 3.0f;
            prop->health = 3.0f;
            sub_9E720(prop, sub_1FA6A0);
            sub_A5CE0(prop, 3, sub_1FA730);
        }
    }
}

void sub_1FA830(Prop *prop)
{
    Prop *shell = propFindByName('SHEL');

    if (prop->state == 1 && shell->state == 0) {
        prop->state = 2;
        sub_5F460(prop, 1719, 0.0f, 1.0f);
    }
}

void sub_1FA880(Prop *prop)
{
    Prop *shell = propFindByName('SHEL');

    shell->state = MAX(0, shell->state - dword_4E7944);
    switch (prop->state) {
    case 0:
        if (sub_59DD0(prop->obj)) {
            sub_1FA770(shell);
            sub_5F460(shell, 1716, 0.0f, 0.0f);
            sub_5FEC0(shell, 0);
            prop->state = 1;
            sub_5F460(prop, 1718, 0.0f, 1.0f);
        }
        break;
    case 2:
        if (sub_59DD0(prop->obj) && !shell->state) {
            prop->state = 0;
            sub_5F460(prop, 1717, 0.0f, 1.0f);
            sub_5F460(shell, 1716, 0.0f, 1.0f);
            sub_5FEC0(shell, 0);
            sub_217B0(1555, sub_A5A60(prop));
        }
        break;
    }
    sub_468A0(&prop->sound22C, sub_A5A60(prop), 1551, 1.0f, 30.0f, 1.0f, 0);
}

/* tilted by unk0E0 and 0xE4; the turntable on it turns with 'TURN' */
void sub_1FB490(Prop *prop)
{
    float m[16];
    Vec3 axis, corner;
    Vec3 *point = partPoints(prop->obj->model, 0);
    Prop *turn;

    point += 2;
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    turn = propFindByName('TURN');
    matFromEuler(m, prop->unk0E0, 0.0f, F32(prop, 0xE4));
    corner.x = prop->unk1C0.x;
    corner.y = 0.0f;
    corner.z = prop->unk1C0.z;
    matRotateVec(m, &corner);
    F32(prop, 0xE8) = absf(corner.y);
    matSetPosition(m, 0.0f, F32(prop, 0xE8), 0.0f);
    sub_153190(prop->obj->mtx, m, prop->obj->model->numMatrices);
    if (turn) {
        sub_1536E0(m, turn->heading * 3.1415927f, &axis, point);
        sub_153650(prop->obj->mtx + 16, m);
    }
    prop->flags |= 0x200000;
}

void sub_1FB690(Prop *prop)
{
    KeyedProp *keyed = prop->keyed;
    float m[16];
    Vec3 c;

    c.x = partPoints(prop->obj->model, 0)->x;
    c.y = partPoints(prop->obj->model, 0)->y;
    c.z = partPoints(prop->obj->model, 0)->z;
    sub_151790(prop->obj->mtx + 16, c.x, c.y, c.z, prop->unk0CC, 0.0f, 0.0f);
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 16, m);
    c.x = (partPoints(prop->obj->model, 0) + 2)->x;
    c.y = (partPoints(prop->obj->model, 0) + 2)->y;
    c.z = (partPoints(prop->obj->model, 0) + 2)->z;
    sub_151790(prop->obj->mtx + 32, c.x, c.y, c.z, 0.0f, 0.0f, prop->unk0CC);
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 32, m);
    sub_153550(prop->obj->mtx + 48, 0.0f, keyed->unk40, 0.0f);
    sub_153240(prop->obj->mtx);
    prop->flags |= 0x200000;
}

void sub_1FB860(void)
{
    Prop *list[10];
    KeyedProp *keyed = sub_B7600('SWWL');
    Prop *water = propFindByName('SWWT');
    Prop *dial = propFindByName('DIAL');
    Prop *wheel = keyed->prop;
    int n;

    sub_966E0(wheel->obj, 1, 0.0f);
    wheel->timer = 0.0f;
    sub_A5CE0(wheel, 3, sub_1F8E20);
    sub_A5CE0(wheel, 2, sub_1FB690);
    wheel->unk0D0 = 1.0f;
    keyed->unk40 = 0.0f;
    sub_A5CE0(dial, 3, 0);
    if (water) {
        water->flags |= 1;
        water->flags &= ~0x40020000;
        water->timer = 1.0f;
        water->flags018 |= 0x40;
        water->unk0B8 = 0.16f;
        sub_A5CE0(water, 3, sub_1F8D40);
    }
    keyed = sub_B7600('DGBT');
    keyed->prop->obj->shownParts = 42;
    keyed->flags &= ~1;
    n = propGroupList('DMLT', list, 10);
    while (n) {
        n--;
        sub_A5CE0(list[n], 3, sub_1F8CE0);
        list[n]->obj->shownParts = 1 << (localRand() & 1);
        list[n]->timer = 0.0f;
    }
}

void sub_1FB9C0(Prop *prop)
{
    KeyedProp *keyed = prop->keyed;
    float m[16];
    Vec3 c;

    c.x = partPoints(prop->obj->model, 0)->x;
    c.y = partPoints(prop->obj->model, 0)->y;
    c.z = partPoints(prop->obj->model, 0)->z;
    sub_151790(prop->obj->mtx + 16, c.x, c.y, c.z, DEG(keyed->unk40), 0.0f, 0.0f);
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 16, m);
    sub_153240(prop->obj->mtx);
    prop->flags |= 0x200000;
}

void sub_1FBAC0(Prop *prop)
{
    KeyedProp *keyed = prop->keyed;
    float m[16];
    Vec3 c;

    c.x = partPoints(prop->obj->model, 0)->x;
    c.y = partPoints(prop->obj->model, 0)->y;
    c.z = partPoints(prop->obj->model, 0)->z;
    sub_153240(prop->obj->mtx + 48);
    sub_153550(m, c.x, c.y, c.z);
    sub_153650(prop->obj->mtx + 48, m);
    sub_1533E0(m, DEG(keyed->unk40));
    sub_153650(prop->obj->mtx + 48, m);
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 48, m);
    sub_153240(prop->obj->mtx);
    sub_153240(prop->obj->mtx + 16);
    sub_153240(prop->obj->mtx + 32);
    prop->flags |= 0x200000;
}

/* replaces the prop by one of model 1123 that hangs on a joint in its place; the joint has a name made of its place */
static void sub_1F9800(Prop *prop)
{
    Vec3 rot, pos, axis;
    Mtx m;
    Prop *door;
    int joint;

    sub_A5CE0(prop, 4, sub_1F9540);
    sub_A5CE0(prop, 0, sub_1F96A0);
    prop->flags |= 4;
    rot.x = prop->unk0C0;
    rot.y = prop->heading;
    rot.z = prop->unk0C8;
    door = sub_A6880(1123, &prop->pos, &rot);
    sub_9E720(door, sub_1F9330);
    door->health = 10.0f;
    door->maxHealth = 10.0f;
    door->flags |= 0x70;
    door->obj->shownParts = 1;
    door->body = sub_16C170(door, 1);
    door->state = 0;
    sub_172760(door->body, door, 9, -1, 0x600F40);
    sub_168160(door->body, 14);
    sub_A14B0(&m, prop, 1, 0);
    pos.x = PART_POINTS(prop->obj->model, 0)->x;
    pos.y = PART_POINTS(prop->obj->model, 0)->y;
    pos.z = PART_POINTS(prop->obj->model, 0)->z;
    matTransformPoint(&m, &pos);
    axis.x = ((float *)&m)[0];
    axis.y = ((float *)&m)[1];
    axis.z = ((float *)&m)[2];
    joint = sub_16B380(door->body, 0, &pos.x, &axis.x);
    sub_16B870(joint, -1.0471976f, 0.0f);
    sub_16B7E0(joint, 0.25f);
    sub_16B830(joint, 0.6f);
    prop->state = ((('B' << 8 | (char)absf(prop->pos.x)) << 8) | (char)absf(prop->pos.y)) << 8 | (char)absf(prop->pos.z);
    sub_16B850(joint, prop->state);
}

/* sparks between two places of the machine at random, and a voice now and then */
void sub_1FBEA0(Prop *prop)
{
    dword_75C030 -= dword_4E7944;
    if (dword_4E7944 && !sub_2273C0(1) && localRand() % (unsigned int)(dword_4E8CEC / 10) == 0) {
        Vec3 way, end[2];
        float square, scale;

        end[0].x = signOf(sub_153BD0() - 0.5f) * (sub_153BD0() * prop->unk1C0.x) + prop->centre.x + prop->pos.x;
        end[0].y = signOf(sub_153BD0() - 0.5f) * (sub_153BD0() * prop->unk1C0.y) + prop->centre.y + prop->pos.y;
        end[0].z = signOf(sub_153BD0() - 0.5f) * (sub_153BD0() * prop->unk1C0.z) + prop->centre.z + prop->pos.z;
        end[1].x = signOf(sub_153BD0() - 0.5f) * (sub_153BD0() * prop->unk1C0.x) + prop->centre.x + prop->pos.x;
        end[1].y = signOf(sub_153BD0() - 0.5f) * (sub_153BD0() * prop->unk1C0.y) + prop->centre.y + prop->pos.y;
        end[1].z = (signOf(sub_153BD0() - 0.5f) * (sub_153BD0() * prop->unk1C0.z)) + prop->centre.z + prop->pos.z;
        way.x = end[1].x - end[0].x;
        way.y = end[1].y - end[0].y;
        way.z = end[1].z - end[0].z;
        square = way.x * way.x + way.y * way.y + way.z * way.z;
        if (square > 0.0064f) {
            if (square > 0.36f) {
                scale = divSqrt(sub_153BD0() * 0.52000004f + 0.08f, square);
                way.x *= scale;
                way.y *= scale;
                way.z *= scale;
                end[1].x = way.x + end[0].x;
                end[1].y = way.y + end[0].y;
                end[1].z = way.z + end[0].z;
            }
            if ((float)dword_75C030 < 0.0f && sub_153BD0() > 0.9f) {
                int voice = 0, i = 0;

                while (voice == dword_502D70 && i++ < 10)
                    voice = localRand() & 3;
                dword_502D70 = voice;
                sub_217B0(voice + 1539, &prop->pos);
                dword_75C030 = (int)((sub_153BD0() * 0.75f + 1.0f) * dword_4E8CEC);
            }
            sub_12B840(&end[0], &end[1], (sub_153BD0() + 1.0f) * 0.75f);
        }
    }
}

/* a prop of the level was made: its handlers, health and state, by its model */
void sub_1FC200(Prop *prop, PropSetup *setup)
{
    Mover *data;

    switch (prop->modelNum) {
    case 1092:
        prop->pos.y = -21.0f;
        prop->flags &= ~1;
        break;
    case 1097:
        if (sub_234290('DAV1'))
            sub_1FB5E0(0);
        break;
    case 1098:
        prop->obj->shownParts = 56;
        break;
    case 1113:
        sub_168160(prop->body, 510);
        break;
    case 1095:
    case 1096:
        sub_16B790(prop->body, 16, -17);
        break;
    case 1106:
        prop->state = 0;
        prop->timer = 0.0f;
        prop->flags |= 0x10;
        prop->maxHealth = 10.0f;
        prop->health = 10.0f;
        sub_9E720(prop, sub_1F90D0);
        sub_A5CE0(prop, 3, sub_1F9170);
        sub_A5CE0(prop, 2, sub_1F92E0);
        break;
    case 1078:
    case 1079:
        prop->flags |= 0x10;
        prop->obj->shownParts = 1;
        prop->maxHealth = 7.0f;
        prop->health = 7.0f;
        sub_9E720(prop, sub_1FBE20);
        break;
    case 1116:
    case 1117:
        sub_A5CE0(prop, 4, sub_1FBEA0);
        sub_A5CE0(prop, 7, sub_1F9A40);
        break;
    case 1118:
        sub_5F460(prop, 1719, 0.0f, 1.0f);
        prop->flags |= 4;
        prop->state = 2;
        sub_A5CE0(prop, 0, sub_1FA830);
        sub_A5CE0(prop, 3, sub_1FA880);
        sub_A5CE0(prop, 2, sub_5CEF0);
        break;
    case 1119:
        sub_5F460(prop, 1716, 0.0f, 0.0f);
        sub_A5CE0(prop, 2, sub_5CEF0);
        break;
    case 1115:
    case 1354:
        sub_9E720(prop, sub_AE830);
        break;
    case 1123:
        if (!prop->body && setup)
            sub_1F9800(prop);
        break;
    case 1127:
        sub_A5CE0(prop, 3, sub_1F8830);
        sub_A5CE0(prop, 2, sub_1FB490);
        break;
    case 1129:
        prop->data = sub_A59F0((int)prop, (int)setup, 16);
        prop->flags |= 0x74;
        prop->useDistanceSq = (prop->unk1C0.x * prop->unk1C0.x + prop->unk1C0.y * prop->unk1C0.y + prop->unk1C0.z * prop->unk1C0.z) * 1.05f;
        prop->useCosine = 0.0f;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 4, sub_1F9BC0);
        sub_A5CE0(prop, 0, sub_1F9CA0);
        sub_9E720(prop, debugNull);
        break;
    case 1124:
        prop->unk032 = 2;
        break;
    case 1130:
        prop->obj->shownParts = 1;
        prop->state = 0;
        prop->timer = 0.0f;
        sub_A5CE0(prop, 3, sub_1FA290);
        break;
    case 1135:
        prop->state = 0;
        prop->timer = 0.0f;
        sub_A5CE0(prop, 3, sub_1F9FF0);
        break;
    case 1140:
    case 1141:
        data = prop->mover;
        prop->flags |= 0x10;
        prop->maxHealth = 15.0f;
        prop->health = 15.0f;
        prop->unk1DC = 9.0f;
        sub_9E720(prop, sub_AD910);
        data->pos = 0.25f;
        data->speed = 0.0f;
        data->state = 20;
        data->unkC8 = 0;
        break;
    case 1144:
        prop->unk0D0 = 0.0f;
        prop->timer = 0.0f;
        sub_A5CE0(prop, 3, sub_1FA4E0);
        sub_A5CE0(prop, 2, sub_1FA5A0);
        sub_966E0(prop->obj, 1, 0.0f);
        break;
    case 1142:
        sub_A5CE0(prop, 3, sub_1FA640);
        break;
    }
}

void sub_1FD530(Action *event)
{
    KeyedProp *spawn = sub_B7600(event->unk40);
    sub_B86A0(spawn, event->unk44);
}

void sub_1FD550(void)
{
    dword_78DD98 = 0;
    dword_78DD90 = 0.0f;
}

#ifndef MIN
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#endif

/* a splash of fifteen drops where the acid hits (guess) */
void sub_1FD570(int room, Vec3 *pos, Vec3 *normal)
{
    float m[16];
    Vec3 at, way, from;
    int moving = 1, i, k;
    int surface = 0;
    Piece *hit = 0;
    Prop *mine = dword_7B0C7C->prop;
    float ground;

    sub_EFBD0(41, 44, pos, normal, mine, 0, 0.0f, 1);
    if (byte_7DE455 == 10 && g_numPlayers > 1)
        return;
    if (!dword_78DD98) {
        dword_78DD98 = heapAlloc(15 * sizeof(SplashDrop), 1, &dword_78DD98, sub_1FD550);
        if (!dword_78DD98)
            return;
        memset(dword_78DD98, 0, 15 * sizeof(SplashDrop));
    }
    dword_78DD90 = 2.0f;
    dword_78DD94 = room;
    at.x = pos->x;
    at.y = pos->y;
    at.z = pos->z;
    at.y += 0.1f;
    ground = sub_C3B10(room, &at, 0.0f, (void *)&surface, 0, 1);
    if (absf(ground - pos->y) >= 1.0f) {
        way.x = normal->x * -3.0f;
        way.y = normal->y * -3.0f;
        way.z = normal->z * -3.0f;
        from.x = pos->x - way.x * 0.75f;
        from.y = pos->y - way.y * 0.75f;
        from.z = pos->z - way.z * 0.75f;
        sub_152B50(m, normal);
        sub_A3500(room, &from, &way, 1, 0, 0, &hit, -3);
    }
    if (ground == -3.4028235e38f || absf(ground - pos->y) < 1.0f || !hit) {
        sub_153240(m);
        if (ground != -3.4028235e38f && absf(ground - pos->y) < 1.0f)
            pos->y = ground;
        moving = 0;
    }
    for (i = 0; i < 15; i++) {
        SplashDrop *drop = &dword_78DD98[i];
        int angle = (int)(((syncRand() * 2.3283064e-10f) * 6.2831855f) * 325.94931f + 0.5f);

        way.x = dword_7A38A0[(angle + 512) & 0x7FF] * 15.0f;
        way.y = 0.0f;
        way.z = dword_7A38A0[angle & 0x7FF] * 15.0f;
        matRotateVec(m, &way);
        drop->pos.x = pos->x;
        drop->pos.y = pos->y;
        drop->pos.z = pos->z;
        drop->speed.x = way.x;
        drop->speed.y = way.y;
        drop->speed.z = way.z;
        drop->normal.x = normal->x;
        drop->normal.y = normal->y;
        drop->normal.z = normal->z;
        drop->moving = moving;
        drop->unk2C = 0;
        drop->unk2E = 0;
        drop->surface = (Wall *)surface;
        drop->on = hit;
        drop->size = (syncRand() * 2.3283064e-10f) * 0.02f;
        drop->unk78 = 0.0f;
        for (k = 0; k < 4; k++) {
            drop->trail[k].x = drop->pos.x;
            drop->trail[k].y = drop->pos.y;
            drop->trail[k].z = drop->pos.z;
        }
        drop->unk80 = 0;
    }
}

static __forceinline float vecDistance(Vec3 *a, Vec3 *b)
{
    float z = a->z - b->z, y = a->y - b->y, x = a->x - b->x;

    return ((float)sqrt(x * x + y * y + z * z));
}

/* is the room in sight of the camera? */
static __inline int roomVisible(int room)
{
    return dword_7B0CC0->roomVisible[room];
}

#define TICK ((1.0f / dword_4E8CEC) * dword_4E7944)

/* NONMATCHING: 11 of 714 instructions: the operands of three products (each with speed.y) and one address (0x1FD982). That speed is scaled by a loop over the axes is
   shown by two addresses only (0x1FDE40, 0x1FDE9F: written out they have base and index exchanged). Differential test INCOMPLETE (seeds 1, 77, 5303: instruction and memory limit), no run different.
   The drops of the splash creep over the walls and floors and draw a trail of four pieces behind them; ends with a push for every player */
void sub_1FD950(Prop *unused)
{
    int i, k;
    Vec3 at, hitNormal;

    if (!dword_78DD98)
        return;
    if (!(dword_78DD90 > 0.0f))
        return;
    if (!roomVisible(dword_78DD94))
        return;
    for (i = 0; i < 15; i++) {
        SplashDrop *drop = &dword_78DD98[i];

        drop->size -= TICK;
        if (drop->size <= 0.0f) {
            float m[16];

            if (drop->unk80)
                continue;
            if (drop->unk2C) {
                if (drop->unk2E) {
                    Vec3 normal;
                    float dy = drop->next->b.y - drop->next->a.y;
                    float dx = drop->next->b.x - drop->next->a.x;
                    float dz = drop->next->b.z - drop->next->a.z;
                    float along;

                    normal.x = dz * dy;
                    normal.y = (dx * 0.0f) - (dz * 0.0f);
                    normal.z = 0.0f - dx * dy;
                    normalize(&normal);
                    along = (drop->speed.x * normal.x + drop->speed.y * normal.y) + normal.z * drop->speed.z;
                    drop->speed.x += (0.0f - along) * normal.x;
                    drop->speed.z += (0.0f - along) * normal.z;
                    drop->speed.y = drop->speed.y + ((0.0f - along) * normal.y + absf(along));
                    drop->normal.x = normal.x;
                    drop->normal.y = normal.y;
                    drop->normal.z = normal.z;
                    drop->pos.x = drop->hitPos.x;
                    drop->pos.y = drop->hitPos.y;
                    drop->pos.z = drop->hitPos.z;
                    drop->on = drop->next;
                    drop->moving = 1;
                } else {
                    Wall *floor;
                    float ground;
                    Vec3 from;

                    from.x = drop->pos.x;
                    from.y = drop->pos.y;
                    from.z = drop->pos.z;
                    from.y += 0.1f;
                    ground = sub_C3B10(dword_78DD94, &from, 0.0f, &floor, 0, 1);
                    if (ground != -3.4028235e38f && !(drop->pos.y - ground > 0.2f)) {
                        float along;

                        drop->surface = floor;
                        drop->pos.y = ground;
                        along = (drop->speed.x * drop->normal.x + drop->speed.z * drop->normal.z) + drop->normal.y * drop->speed.y;
                        drop->speed.x += absf(along) * drop->normal.x;
                        drop->speed.z += absf(along) * drop->normal.z;
                        drop->moving = 0;
                        drop->speed.y = 0.0f;
                        drop->normal.x = 0.0f;
                        drop->normal.y = 1.0f;
                        drop->normal.z = 0.0f;
                    } else {
                        drop->speed.x = 0.0f - drop->speed.x;
                        drop->speed.y = 0.0f - drop->speed.y;
                        drop->speed.z = 0.0f - drop->speed.z;
                    }
                }
            }
            matFromAxisAngle(m, &drop->normal.x, ((syncRand() * 2.3283064e-10f) - 0.5f) * 3.1415927f);
            matRotateVec(m, &drop->speed);
            drop->unk2C = 0;
            drop->unk2E = 0;
            drop->size = 1.0f;
            if (sub_A3500(dword_78DD94, &drop->pos, &drop->speed, 0, &at, &hitNormal, &drop->next, -3)) {
                drop->unk2C = 1;
                drop->unk2E = 1;
                drop->hitPos.x = at.x;
                drop->hitPos.y = at.y;
                drop->hitPos.z = at.z;
                drop->size = vecDistance(&drop->pos, &at) * 0.06666667f;
            } else {
                if (!drop->moving) {
                    Wall *floor = drop->surface;
                    Vec3 next;

                    next.x = drop->speed.x + drop->pos.x;
                    next.y = drop->speed.y + drop->pos.y;
                    next.z = drop->speed.z + drop->pos.z;
                    if (floor && (next.x > floor->maxX || floor->minX > next.x || next.z > floor->maxZ || floor->minZ > next.z)) {
                        drop->unk2C = 1;
                        drop->size = 1.0f;
                        for (k = 0; k < 2; k++) {               /* x and z */
                            if ((&next.x)[k * 2] > (&floor->maxX)[k])
                                drop->size = MIN(drop->size, absf(((&drop->pos.x)[k * 2] - (&floor->maxX)[k]) / (&drop->speed.x)[k * 2]));
                            else if ((&floor->minX)[k] > ((&next.x)[k * 2] > (&next.x)[k * 2]))    /* the original compares with 0 or 1 here: meant was probably minX > x */
                                drop->size = MIN(drop->size, absf(((&drop->pos.x)[k * 2] - (&floor->minX)[k]) / (&drop->speed.x)[k * 2]));
                        }
                    }
                } else {
                    Piece *on = drop->on;
                    Vec3 next;

                    next.x = drop->speed.x + drop->pos.x;
                    next.y = drop->speed.y + drop->pos.y;
                    next.z = drop->speed.z + drop->pos.z;
                    if (next.x > on->maxX || on->minX > next.x || next.z > on->maxZ || on->minZ > next.z || next.y > on->b.y || on->a.y > next.y) {
                        drop->unk2C = 1;
                        if (on->a.y > next.y) {
                            float ground;
                            Vec3 from;

                            from.x = drop->pos.x;
                            from.y = drop->pos.y;
                            from.z = drop->pos.z;
                            from.y += 0.1f;
                            ground = sub_C3B10(dword_78DD94, &from, 0.0f, 0, 0, 1);
                            if (ground != -3.4028235e38f && next.y - ground < 0.02f && drop->speed.y < 0.0f) {
                                drop->unk2C = 1;
                                drop->size = absf((drop->pos.y - ground) / drop->speed.y);
                            }
                        } else if (next.y > on->b.y) {
                            drop->size = absf((drop->pos.y - on->b.y) / drop->speed.y);
                            drop->unk80 = 1;
                        } else {
                            drop->unk80 = 1;
                            for (k = 0; k < 2; k++) {               /* x and z */
                                if ((&next.x)[k * 2] > (&on->maxX)[k])
                                    drop->size = absf(((&drop->pos.x)[k * 2] - (&on->maxX)[k]) / (&drop->speed.x)[k * 2]);
                                else if ((&on->minX)[k] > ((&next.x)[k * 2] > (&next.x)[k * 2]))
                                    drop->size = absf(((&drop->pos.x)[k * 2] - (&on->minX)[k]) / (&drop->speed.x)[k * 2]);
                            }
                        }
                    }
                }
            }
            {
                float z = drop->speed.z, y = drop->speed.y, x = drop->speed.x;
                float s = divSqrt(15.0f, x * x + y * y + z * z);

                for (k = 0; k < 3; k++)
                    (&drop->speed.x)[k] *= s;
            }
        }
        drop->size -= TICK;
        drop->pos.x += TICK * drop->speed.x;
        drop->pos.y += TICK * drop->speed.y;
        drop->pos.z += TICK * drop->speed.z;
        drop->unk78 += TICK;
        if (drop->unk78 > 0.2f) {
            drop->trail[drop->unk7C].x = drop->pos.x;
            drop->trail[drop->unk7C].y = drop->pos.y;
            drop->trail[drop->unk7C].z = drop->pos.z;
            drop->unk78 -= 0.2f;
            drop->unk7C = (drop->unk7C + 1) % 4;
        }
        for (k = 0; k < 3; k++) {
            int from = (drop->unk7C + k) % 4;
            int to = (drop->unk7C + k + 1) % 4;

            if (k == 0) {
                Vec3 end, way;
                float t;

                way.x = drop->trail[from].x - drop->trail[to].x;
                way.y = drop->trail[from].y - drop->trail[to].y;
                way.z = drop->trail[from].z - drop->trail[to].z;
                t = 1.0f - drop->unk78 * 5.0f;
                end.x = t * way.x + drop->trail[to].x;
                end.y = t * way.y + drop->trail[to].y;
                end.z = t * way.z + drop->trail[to].z;
                sub_12B840(&drop->trail[to], &end, 0.1f);
            } else {
                sub_12B840(&drop->trail[from], &drop->trail[to], 0.1f);
            }
            casingSetScale(1.0f);
        }
        sub_12B840(&drop->trail[(drop->unk7C + 2) % 4], &drop->pos, 0.1f);
        casingSetScale(1.0f);
    }
    dword_78DD90 -= TICK;
    if (dword_78DD90 < 0.0f) {
        heapFree(dword_78DD98);
        dword_78DD98 = 0;
    }
    for (i = 0; i < g_numPlayers; i++) {
        float strength = dword_78DD90 * 0.5f;

        playerAddShake(&g_players[i], 0.1f, strength * 4.0f, strength * 0.5f);
    }
}

/* 0 to 1. The brackets are seen at 0x1FE551: without them the number is stored four instructions earlier */
#define RANDOM() (syncRand() * 2.3283064e-10f)
#define TO_FLOAT(x) ((float)(x))

/* a beam between two places, turned to the camera; its texture starts at random.
   NONMATCHING: 4 of 237 instructions, size exact: at 0x1FE743 the step of g_vtxOut stands in front of the sum of z and the load of 1.0f, in the original behind them.
   Guesses: vecSet, square as a value of its own (0x1FACF0 has one too), the division by the length, TO_FLOAT round the root (as in e/lockView.c and h/pieces.c) and the macro CROSS for the
   cross product. The last two were found by a count, not read in the original: together they put the loads and stores of the corners (0x1FE67D, 0x1FE7BA to 0x1FE7E0) and the six products right.
   TO_FLOAT alone puts the corners right and exchanges two products (0x1FE5B6, 0x1FE5D7); CROSS alone exchanges four (0x1FE5AF, 0x1FE5B6, 0x1FE5D7, 0x1FE5EB)
   Differential test INCOMPLETE (instruction limit; no difference with seeds 1, 77 and 5303) */
void sub_1FE500(float x, float y, float z, float x2, float y2, float z2, unsigned int colour, unsigned int colour2, float width, float width2)
{
    float shift = RANDOM();
    Vec3 way, side;
    float square, length;

    vecSet(&way, x2 - x, y2 - y, z2 - z);
    square = SQ(way.x) + SQ(way.y) + SQ(way.z);
    length = TO_FLOAT(sqrt(square));
    way.x /= length;
    way.y /= length;
    way.z /= length;
    CROSS(&side, &way, &dword_7B0CC0->unk334)
    sub_1CD90(2, 146, 0, 4, texGetId(829));
    x += (width * 0.05f) * side.x;
    y += (width * 0.05f) * side.y;
    z += (width * 0.05f) * side.z;
    BEAM_VERTEX(x, y, z, colour, 0.0f, 0.0f);
    x += (width * -0.1f) * side.x;
    y += (width * -0.1f) * side.y;
    z += (width * -0.1f) * side.z;
    BEAM_VERTEX(x, y, z, colour, 0.0f, 1.0f);
    x2 += (width2 * 0.05f) * side.x;
    y2 += (width2 * 0.05f) * side.y;
    z2 += (width2 * 0.05f) * side.z;
    BEAM_VERTEX(x2, y2, z2, colour2, (length / width2) * 0.1f + shift, 0.0f);
    x2 += (width2 * -0.1f) * side.x;
    y2 += (width2 * -0.1f) * side.y;
    z2 += (width2 * -0.1f) * side.z;
    BEAM_VERTEX(x2, y2, z2, colour2, (length / width2) * 0.1f + shift, 1.0f);
    sub_1D380();
}

void sub_1FE920(float a, float b, float c, float d, float e, float f, int g, int h)
{
    sub_1FE500(a, b, c, d, e, f, g, h, 1.0f, 1.0f);
}
