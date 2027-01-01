/* 0x188D40 - 0x18E8D0, the flying enemies: models 947, 1154 and 1363. Names and meanings are guesses.
   All of them are written. */
#include <math.h>
#include <string.h>
#include "actors.h"
#include "cpu.h"
#include "draw.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "random.h"
#include "model.h"
#include "physics.h"
#include "sound.h"
#include "weapons.h"
#include "scenes.h"
#include "system.h"
#include "radar.h"
#include "paths.h"
#include "rooms.h"
#include "blast.h"
#include "texture.h"

typedef struct Glider {         /* 280 bytes, Prop.data */
    int   kind;                 /* 0x00 0 model 947, 1 model 1154, 2 model 1363; index into dword_4E8CB8 */
    Vec3  pos;                  /* 0x04 */
    Vec3  speed;                /* 0x10 */
    Vec3  spin;                 /* 0x1C radians per second */
    Vec3  angles;               /* 0x28 */
    int   state;                /* 0x34 */
    int   flags;                /* 0x38 */
    int   path;                 /* 0x3C row of the list of paths */
    int   step;                 /* 0x40 of its script */
    float waited;               /* 0x44 seconds in a step of kind 15 */
    float stateTime;            /* 0x48 */
    float unk4C;                /* 0x4C */
    Vec3  hitFrom;              /* 0x50 where the player who shot it stood */
    float height;               /* 0x5C */
    float tilt;                 /* 0x60 degrees */
    float unk64;
    Vec3  target;               /* 0x68 */
    float unk74;                /* 0x74 */
    Emitter *smoke[3];          /* 0x78 */
    float reload[4];            /* 0x84 seconds until each gun can fire */
    float gunPitch;             /* 0x94 */
    Vec3  start;                /* 0x98 */
    Vec3  unkA4;                /* 0xA4 how far it is from the point of its script */
    float unkB0;                /* 0xB0 seconds until it looks for another place round its point */
    float nearest;              /* 0xB4 */
    int   unkB8;                /* 0xB8 counted to 10 in state 10 */
    PropLight light;            /* 0xBC */
    float soundDelay;           /* 0x110 */
    int   unk114;
} Glider;
ASSERT_SIZE(Glider, 280);

typedef struct FlyerKind { float mass, hit, turn, unk0C; } FlyerKind;
#define SINE_INDEX(angle) (int)((angle) * 325.94931f + 0.5f)

extern FlyerKind dword_4E8CB4[3];
extern ParticleDef unk_74CED8;

extern int dword_4E8CE4[2];     /* the rooms it must not leave */

void  sub_1FFA70(void);
void  sub_2035D0(void);
void  sub_1AEA0(float x0, float y0, float z0, float x1, float y1, float z1, unsigned int c0, unsigned int c1);

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

void  sub_188950(Prop *prop);
void  sub_188990(AimTarget *aim);
void  sub_18B790(Prop *prop, Glider *flyer);
void  sub_18D030(Prop *prop, Glider *flyer);

static __forceinline void vecNormalise(Vec3 *v)
{
    float len2 = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (len2 > 0.0000001f) {
        float inv = divSqrt(1.0f, len2);
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

typedef struct PathCorner { Vec3 pos, tex; float alpha; } PathCorner;     /* 28 bytes, 0x189AA0 */

/* the point of a line where its height is `y`; nothing when the line is level */
void sub_1899B0(PathCorner *out, PathCorner a, PathCorner b, float y)
{
    if (a.pos.y != b.pos.y) {
        Vec3 d, e;
        float t;

        a.tex.z = 0.0f;
        b.tex.z = 0.0f;
        t = (a.pos.y - y) / (a.pos.y - b.pos.y);
        d.x = b.pos.x - a.pos.x;
        d.y = b.pos.y - a.pos.y;
        d.z = b.pos.z - a.pos.z;
        out->pos.x = d.x * t + a.pos.x;
        out->pos.y = d.y * t + a.pos.y;
        out->pos.z = d.z * t + a.pos.z;
        e.x = b.tex.x - a.tex.x;
        e.y = b.tex.y - a.tex.y;
        e.z = b.tex.z - a.tex.z;
        out->tex.x = e.x * t + a.tex.x;
        out->tex.y = e.y * t + a.tex.y;
        out->tex.z = e.z * t + a.tex.z;
        out->alpha = a.alpha + (b.alpha - a.alpha) * t;
    }
}

#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) >> 16) | ((c) & 0xFF0000)) >> 8))
#define GROUND 50.0f            /* the light does not go below this height */

/* one value of a vertex; functions, not macros: the number of expressions in 0x189AA0 decides the order of the two halves of SWAP_COLOUR */
static __forceinline void putFloat(float v)
{
    *g_vtxOut = v;
    g_vtxOut++;
}

static __forceinline void putInt(unsigned int v)
{
    *(unsigned int *)g_vtxOut = v;
    g_vtxOut++;
}

static __forceinline void putPathCorner(PathCorner *corner, Vec3 *shift, unsigned int rgb, unsigned char light, unsigned char edge, int fades)
{
    unsigned int colour = rgb | (fades ? (unsigned char)(int)(light * corner->alpha) : edge);
    Vec3 at;

    at.x = shift->x + corner->pos.x;
    at.y = shift->y + corner->pos.y;
    at.z = shift->z + corner->pos.z;
    putFloat(at.x);
    putFloat(at.y);
    putFloat(at.z);
    putInt(SWAP_COLOUR(colour));
    putFloat(corner->tex.x);
    putFloat(corner->tex.y);
}

/* the light with which the flyers search: a triangle in front of each, 15 metres long and 30 high, cut off at a height of 50, the colour by
   what it is doing, in four layers; and a line that runs up and down in it */
/* NONMATCHING: 18 registers, all else is the same: the compiler puts sub_1899B0 in place in the
   second case only, as in the original. That needs the test of n in front of the loop. Left: `prop` and `i` have each
   other's register. The fraction of the seconds in one statement gives the stack places of `cut` and `layer`; with time -= .. they are exchanged. difftest INCOMPLETE (seeds 1, 77, 5303: instruction limit; none different, 2% of the code);
   500 valid records the same, 99% of the code */
void sub_189AA0(void)
{
    Prop *list[10];
    int n = propGroupList('FLYB', list, 10);
    int i;

    sub_1FFA70();
    sub_2035D0();
    i = 0;
    if (n <= 0)
        return;
    for (; i < n; i++) {
        Prop *prop = list[i];
        float scroll = sub_153890() * (1.0f / dword_4E8CEC) * -0.03f;
        Vec3 up, ahead, end;
        Glider *flyer;
        unsigned int rgb = 0;
        PathCorner corner[4];   /* the flyer, the high end, the low end, a fourth where the ground cuts */
        int blend, layer;
        int cut;                /* corner 3 is used */
        float time;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        ahead.x = 0.0f;
        ahead.y = 0.0f;
        ahead.z = 1.0f;
        flyer = (Glider *)prop->data;
        if (flyer->state == 4 || !(flyer->flags & 8))
            continue;
        switch (flyer->state) {
        case 0:
        case 3:
            rgb = 0x3F00;
            break;
        case 1:
            rgb = 0x3F1F0000;
            break;
        case 2:
        case 5:
        case 7:
            rgb = 0x7F000000;
            break;
        }
        matRotateVec(prop->matrix, &ahead);
        matRotateVec(prop->matrix, &up);
        blend = sub_19650(2);
        cut = 0;
        corner[0].pos.x = prop->pos.x;
        corner[0].pos.y = prop->pos.y;
        corner[0].pos.z = prop->pos.z;
        corner[1].pos.x = ahead.x * 15.0f + prop->pos.x;
        corner[1].pos.y = ahead.y * 15.0f + prop->pos.y;
        corner[1].pos.z = ahead.z * 15.0f + prop->pos.z;
        corner[1].pos.x += up.x * 15.0f;
        corner[1].pos.y += up.y * 15.0f;
        corner[1].pos.z += up.z * 15.0f;
        corner[2].pos.x = corner[1].pos.x - up.x * 30.0f;
        corner[2].pos.y = corner[1].pos.y - up.y * 30.0f;
        corner[2].pos.z = corner[1].pos.z - up.z * 30.0f;
        corner[0].tex.x = 0.0f;
        corner[0].tex.y = scroll + 0.5f;
        corner[1].tex.x = 1.0f;
        corner[1].tex.y = scroll;
        corner[2].tex.x = 1.0f;
        corner[2].tex.y = scroll + 1.0f;
        corner[0].alpha = 1.0f;
        corner[1].alpha = corner[2].alpha = 0.0f;
        if (corner[1].pos.y < GROUND && corner[2].pos.y < GROUND) {
            sub_1899B0(&corner[1], corner[1], corner[0], GROUND);
            sub_1899B0(&corner[2], corner[2], corner[0], GROUND);
            cut = 0;
        } else if (corner[1].pos.y < GROUND) {
            sub_1899B0(&corner[3], corner[1], corner[2], GROUND);
            sub_1899B0(&corner[1], corner[1], corner[0], GROUND);
            cut = 1;
        } else if (corner[2].pos.y < GROUND) {
            sub_1899B0(&corner[3], corner[2], corner[1], GROUND);
            sub_1899B0(&corner[2], corner[2], corner[0], GROUND);
            cut = 1;
        }
        for (layer = 0; layer < 4; layer++) {
            unsigned char light, edge = 0;     /* at the flyer, at the other corners when it does not fade */
            int fades, texture;
            Vec3 shift;

            shift.x = 0.0f;
            shift.y = 0.0f;
            shift.z = 0.0f;
            switch (layer) {
            case 0:
                shift.x = dword_7B0CC0->unk334.x * 0.1f;
                shift.y = dword_7B0CC0->unk334.y * 0.1f;
                shift.z = dword_7B0CC0->unk334.z * 0.1f;
                sub_19D70(0);
                sub_1ED60(3);
                light = 127;
                edge = light;
                texture = texGetId(0);
                fades = 0;
                break;
            case 1:
                sub_19D70(7);
                sub_1ED60(2);
                texture = texGetId(822);
                light = 0;
                edge = light;
                fades = 0;
                break;
            case 2:
                sub_19D70(1);
                sub_1ED60(1);
                light = 47;
                texture = texGetId(808);
                fades = 1;
                break;
            default:
                light = 15;
                texture = texGetId(0);
                fades = 1;
                break;
            }
            sub_1CD90(2, 0x92, 0, (cut != 0) + 3, texture);
            putPathCorner(&corner[0], &shift, rgb, light, light, fades);
            putPathCorner(&corner[1], &shift, rgb, light, edge, fades);
            putPathCorner(&corner[2], &shift, rgb, light, edge, fades);
            if (cut)
                putPathCorner(&corner[3], &shift, rgb, light, edge, fades);
            sub_1D380();
        }
        time = sub_153890() * (1.0f / dword_4E8CEC) - (int)(sub_153890() * (1.0f / dword_4E8CEC));
        time = (((int)(sub_153890() * (1.0f / dword_4E8CEC)) % 2 ? 1.0f - time : time) - 0.5f) * 30.0f;
        end.x = ahead.x * 15.0f + prop->pos.x;
        end.y = ahead.y * 15.0f + prop->pos.y;
        end.z = ahead.z * 15.0f + prop->pos.z;
        end.x += up.x * time;
        end.y += up.y * time;
        end.z += up.z * time;
        if (end.y < GROUND && end.y != prop->pos.y) {
            float part = (prop->pos.y - GROUND) / (prop->pos.y - end.y);
            Vec3 down;          /* the way to the ground; a vector of its own in the PS2 demo, the name is ours */

            down.x = end.x - prop->pos.x;
            down.y = end.y - prop->pos.y;
            down.z = end.z - prop->pos.z;
            end.x = down.x * part + prop->pos.x;
            end.y = down.y * part + prop->pos.y;
            end.z = down.z * part + prop->pos.z;
        }
        sub_1AEA0(prop->pos.x, prop->pos.y, prop->pos.z, end.x, end.y, end.z, rgb | 0x7F, rgb);
        sub_19650(blend);
    }
}

/* the flyers on the map of a player: a line where each is heading and an icon, the colour by what it is doing */
void sub_18A730(Radar *map, float scale)
{
    Prop *list[10];
    int n = propGroupList('FLYB', list, 10);

    while (n) {
        Prop *prop = list[--n];
        Glider *flyer = (Glider *)prop->data;

        if (flyer->state != 4) {
            int colour = 0;
            float x, y;
            struct { float x, y; } line;

            switch (flyer->state) {
            case 0:
            case 3:
                colour = 0x3FFF;
                break;
            case 1:
                colour = 0x3F1F00FF;
                break;
            case 2:
            case 5:
            case 7:
                colour = 0x7F0000FF;
                break;
            }
            x = (dword_7B0C7C->unk0A8 - prop->pos.x) * scale + map->width / 2 + map->x;
            y = (dword_7B0C7C->unk0B0 - prop->pos.z) * scale + map->height / 2 + map->y;
            line.x = dword_7A38A0[SINE_INDEX(flyer->angles.y + 3.1415927f) & 0x7FF] * scale * 15.0f;
            line.y = dword_7A38A0[(SINE_INDEX(flyer->angles.y + 3.1415927f) + 512) & 0x7FF] * scale * 15.0f;
            if (sub_42760(0) & 0x80) {
                line.y = 0.0f;
                line.x = 0.0f;
            }
            sub_1B090((int)x, (int)y, (int)(line.x + x), (int)(line.y + y), colour);
            sub_1F090((int)(x - 2.0f), (int)(y - 2.0f), (int)(x + 2.0f), (int)(y + 2.0f), 0, 0, 80, 80, colour);
        }
    }
}

/* keeps a flyer inside its two rooms: the nearer one, when it is in neither */
void sub_18ACC0(Prop *prop, Glider *flyer)
{
    int i, k, inside = 0;

    for (i = 0; i < 2; i++)
        if (prop->roomNum == dword_4E8CE4[i])
            inside = 1;
    if (!inside) {
        Vec3 lo, hi;
        float nearest = 3.40282347e+38f;
        int best = 0;

        for (i = 0; i < 2; i++) {
            float distance;

            sub_873F0(dword_4E8CE4[i], &lo, &hi);
            distance = 0;
            for (k = 0; k < 3; k++) {
                if ((&lo.x)[k] > (&flyer->pos.x)[k])
                    distance += (&lo.x)[k] - (&flyer->pos.x)[k];
                else if ((&flyer->pos.x)[k] > (&hi.x)[k])
                    distance += (&flyer->pos.x)[k] - (&hi.x)[k];
            }
            if (nearest > distance) {
                nearest = distance;
                best = i;
            }
        }
        sub_873F0(dword_4E8CE4[best], &lo, &hi);
        for (k = 0; k < 3; k++) {
            if ((&lo.x)[k] > (&flyer->pos.x)[k]) {
                (&flyer->pos.x)[k] = (&lo.x)[k];
                (&flyer->speed.x)[k] = absFloat((&flyer->speed.x)[k]);
            } else if ((&flyer->pos.x)[k] > (&hi.x)[k]) {
                (&flyer->pos.x)[k] = (&hi.x)[k];
                (&flyer->speed.x)[k] = 0.0f - absFloat((&flyer->speed.x)[k]);
            }
        }
    }
}

static __forceinline float lenSq(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

#define STEP_TIME ((1.0f / dword_4E8CEC) * dword_4E7944)
#define SECONDS ((1.0f / dword_4E8CEC) * dword_4E794C)

/* flies: the engine pushes along its own up, turned by the tilt; the props 'BDG1' and the next ones are blown away in room 56 */
void sub_1889C0(Prop *prop, Glider *flyer)
{
    Vec3 forward, up;
    Vec3 force;
    int angle;

    forward.x = 0;
    forward.y = 0;
    forward.z = 1.0f;
    up.x = 0;
    angle = SINE_INDEX((flyer->tilt * 0.0174532924f));
    up.y = dword_7A38A0[(angle + 512) & 0x7FF];
    up.z = dword_7A38A0[angle & 0x7FF];
    matRotateVec(prop->matrix, &forward);
    matRotateVec(prop->matrix, &up);
    force.x = flyer->unk4C * up.x;
    force.y = flyer->unk4C * up.y;
    force.z = flyer->unk4C * up.z;
    force.y = force.y - 9.8f;
    flyer->speed.x += (((1.0f / dword_4E8CEC) / dword_4E8CB4[flyer->kind].mass) * dword_4E7944) * force.x;
    flyer->speed.y += (((1.0f / dword_4E8CEC) / dword_4E8CB4[flyer->kind].mass) * dword_4E7944) * force.y;
    flyer->speed.z += (((1.0f / dword_4E8CEC) / dword_4E8CB4[flyer->kind].mass) * dword_4E7944) * force.z;
    flyer->pos.x += STEP_TIME * flyer->speed.x;
    flyer->pos.y += STEP_TIME * flyer->speed.y;
    flyer->pos.z += STEP_TIME * flyer->speed.z;
    if (prop->roomNum == 56) {
        Prop *p;

        for (p = propFindByName('BDG1'); p; p = propFindByName(p->name + 1)) {
            float len2;

            len2 = lenSq(p->pos.x - flyer->pos.x, p->pos.y - flyer->pos.y, p->pos.z - flyer->pos.z);
            if (len2 < 400.0f) {
                float close = 1.0f - len2 * 0.0025f;

                p->unk0B4 += (((1.0f / dword_4E8CEC) * close) * 0.09f) * flyer->speed.x;
                p->unk0B8 += (((1.0f / dword_4E8CEC) * close) * 0.09f) * flyer->speed.y;
                p->unk0BC += (((1.0f / dword_4E8CEC) * close) * 0.09f) * flyer->speed.z;
                if (flyer->pos.y > p->pos.y)
                    p->unk0E8 += (((1.0f / dword_4E8CEC) * flyer->speed.z) * close) * 0.6f;
                else
                    p->unk0E8 -= (((1.0f / dword_4E8CEC) * flyer->speed.z) * close) * 0.6f;
            }
        }
        if (flyer->pos.x > 250.0f && flyer->speed.x > 0)
            flyer->speed.x = 0.0f - flyer->speed.x;
    }
}

/* looks for players in front of it, and for shots that come close */
void sub_188D40(Prop *prop, Glider *flyer)
{
    Vec3 forward;
    int i;

    flyer->flags &= ~2;
    forward.x = 0;
    forward.y = 0;
    forward.z = 1.0f;
    for (i = 0; i < g_numPlayers; i++) {
        Vec3 d;

        d.x = g_players[i].unk0B4.x - flyer->pos.x;
        d.y = g_players[i].unk0B4.y - flyer->pos.y;
        d.z = g_players[i].unk0B4.z - flyer->pos.z;
        matRotateVec(prop->matrix, &forward);
        if (flyer->state == 5 || flyer->state == 6)
            return;
        if ((d.x * forward.x) + (d.y * forward.y) + (d.z * forward.z) > 0) {
            float len2;

            len2 = lenSq(forward.x - d.x, forward.y - d.y, forward.z - d.z);
            if (len2 < 225.0f || flyer->state == 3) {
                Vec3 side;

                side.x = 1.0f;
                side.y = 0;
                side.z = 0;
                matRotateVec(prop->matrix, &side);
                if ((side.x * d.x) + (side.y * d.y) + (side.z * d.z) < 0.7f) {
                    if (!(flyer->flags & 1) && len2 < 121.0f)
                        flyer->state = 2;
                    flyer->flags |= 2;
                    flyer->hitFrom.x = g_players[i].unk0B4.x;
                    flyer->hitFrom.y = g_players[i].unk0B4.y;
                    flyer->hitFrom.z = g_players[i].unk0B4.z;
                    flyer->stateTime = 0;
                }
            }
        }
        if (flyer->state != 2 && flyer->state != 7 && !(flyer->flags & 1)) {
            float len2;

            len2 = lenSq(g_players[i].shotPos.x - flyer->pos.x, g_players[i].shotPos.y - flyer->pos.y, g_players[i].shotPos.z - flyer->pos.z);
            if (len2 < (g_players[i].unk1008 * g_players[i].unk1008) * 16.0f) {
                flyer->state = 2;
                flyer->hitFrom.x = g_players[i].unk0B4.x;
                flyer->hitFrom.y = g_players[i].unk0B4.y;
                flyer->hitFrom.z = g_players[i].unk0B4.z;
                flyer->stateTime = 0;
            }
        }
    }
}

#define DOT(a, b) ((a).x * (b).x + (a).y * (b).y + (a).z * (b).z)

/* takes away what of the speed goes into a surface; along is the speed along its normal */
static __forceinline void stopAt(Glider *flyer, Contact *c, float along, float share)
{
    flyer->speed.x += (0.0f - (0.0f > along * share ? along * share : 0.0f)) * c->normal.x;
    flyer->speed.y += (0.0f - (0.0f > along * share ? along * share : 0.0f)) * c->normal.y;
    flyer->speed.z += (0.0f - (0.0f > along * share ? along * share : 0.0f)) * c->normal.z;
}

static __forceinline float vecLen(float x, float y, float z)
{
    return (float)sqrt((x * x) + (y * y) + (z * z));
}

static __forceinline int inGroup(PropSetup *setup)
{
    return setup && setup->unk04;
}

/* bounces off the walls, and off the flyers of its group; at is a point away from the wall.
   NONMATCHING: 59 lines, 13 besides registers and stack words, one byte short: the first dot (0x189141) and the two with dir (0x1895C3, 0x189609), whose orders are stated here as the original adds them. Guesses: `hits`,
   a kept answer, at both places (an unread value in its place does not do it); the share as a parameter of stopAt. difftest INCOMPLETE (seeds 1, 77, 5303: no run differs, 26 to 40% of the code); 100 made-up valid records the same, 395 of 396 instructions */
void sub_189040(Prop *prop, Glider *flyer, Vec3 *at)
{
    ContactQuery query;
    Prop *list[4];
    Vec3 pos, delta, dir;
    int i, n;

    query.first = 0;
    query.unk04 = 0;
    query.unk05 = 0;
    contactResetPool();
    if (flyer->kind == 2)
        return;
    {
        delta.x = flyer->speed.x * 2.0f;
        delta.y = flyer->speed.y * 2.0f;
        delta.z = flyer->speed.z * 2.0f;
        pos.x = prop->pos.x + prop->centre.x;
        pos.y = prop->pos.y + prop->centre.y;
        pos.z = prop->pos.z + prop->centre.z;
        flyer->nearest = 3.40282347e+38f;
        if (sub_88CA0(prop->roomNum, &pos, &delta, vecLen(prop->unk1C0.x, prop->unk1C0.y, prop->unk1C0.z), 0, &query, -16, 0)) {
            Contact *c;
            float nearest = 3.40282347e+38f;
            float along = DOT(flyer->speed, query.first->normal);

            for (c = query.first; c; c = c->next) {
                int hits;

                if (flyer->state == 3) {
                    hits = c->depth < STEP_TIME * 0.5f;
                    if (hits)
                        stopAt(flyer, c, DOT(flyer->speed, c->normal), 1.0f);
                } else {
                    if (nearest > c->depth)
                        nearest = c->depth;
                    hits = flyer->state == 2 && c->depth < STEP_TIME * 0.5f;
                    if (hits) {
                        stopAt(flyer, c, DOT(flyer->speed, c->normal), 1.2f);
                    } else if (c->unk18 > 0) {
                        stopAt(flyer, c, DOT(flyer->speed, c->normal) * 0.5f, 2.0f);
                        break;
                    }
                }
            }
            flyer->nearest = nearest;
            if (flyer->state == 3) {
                stopAt(flyer, query.first, along, 0.2f);
            } else {
                stopAt(flyer, query.first, along, 0.2f);
                at->x = query.first->normal.x * 2.0f + flyer->pos.x;
                at->y = query.first->normal.y * 2.0f + flyer->pos.y;
                at->z = query.first->normal.z * 2.0f + flyer->pos.z;
            }
        }
    }
    if (inGroup(prop->setup)) {
        n = propGroupList(prop->setup->unk04, list, 4);
        for (i = 0; i < n; i++) {
            if (list[i] != prop && lenSq(prop->pos.x - list[i]->pos.x, prop->pos.y - list[i]->pos.y, prop->pos.z - list[i]->pos.z) < 5.76f) {
                Glider *other = (Glider *)list[i]->data;
                float along;

                dir.x = list[i]->pos.x - prop->pos.x;
                dir.y = list[i]->pos.y - prop->pos.y;
                dir.z = list[i]->pos.z - prop->pos.z;
                vecNormalise(&dir);
                along = ((dir.z * flyer->speed.z) + ((dir.x * flyer->speed.x) + (dir.y * flyer->speed.y)));
                if (along > 0 && ((other->speed.x * dir.x + other->speed.z * dir.z) + other->speed.y * dir.y) < 0) {
                    Vec3 back;

                    flyer->speed.x += (along * -2.0f) * dir.x;
                    flyer->speed.y += (along * -2.0f) * dir.y;
                    flyer->speed.z += (along * -2.0f) * dir.z;
                    along = ((other->speed.x * dir.x + other->speed.z * dir.z) + other->speed.y * dir.y);
                    back.x = (along * -2.0f) * dir.x + other->speed.x;
                    back.y = (along * -2.0f) * dir.y + other->speed.y;
                    back.z = (along * -2.0f) * dir.z + other->speed.z;
                    other->speed.x = back.x;
                    other->speed.y = back.y;
                    other->speed.z = back.z;
                }
            }
        }
    }
}

/* matrices of the parts: three that tilt, two guns and two barrels */
void sub_1896A0(Prop *prop)
{
    Glider *flyer = (Glider *)prop->data;
    Vec3 axis;
    Vec3 engine[3];
    Vec3 gun[2];
    float m[16];
    float tilt;
    int i, j;

    engine[0].x = 0;
    engine[0].y = 0.475f;
    engine[0].z = -1.35f;
    engine[1].x = 0.7f;
    engine[1].y = 0.25f;
    engine[1].z = -0.225f;
    engine[2].x = -0.7f;
    engine[2].y = 0.25f;
    engine[2].z = -0.225f;
    gun[0].x = 0.75f;
    gun[0].y = 0.575f;
    gun[0].z = 0.195f;
    gun[1].x = -0.75f;
    gun[1].y = 0.575f;
    gun[1].z = 0.195f;
    axis.x = 1.0f;
    axis.y = 0;
    axis.z = 0;
    tilt = flyer->tilt * 0.0174532924f;
    if (flyer->kind == 2) {
        engine[0].x = 0;
        engine[0].y = 0.475f * 48.0f;
        engine[0].z = -1.35f * 48.0f;
        engine[1].x = 0.7f * 48.0f;
        engine[1].y = 0.25f * 48.0f;
        engine[1].z = -0.225f * 48.0f;
        engine[2].x = -0.7f * 48.0f;
        engine[2].y = 0.25f * 48.0f;
        engine[2].z = -0.225f * 48.0f;
        gun[0].x = 0.75f * 48.0f;
        gun[0].y = 0.575f * 48.0f;
        gun[0].z = 0.195f * 48.0f;
        gun[1].x = -0.75f * 48.0f;
        gun[1].y = 0.575f * 48.0f;
        gun[1].z = 0.195f * 48.0f;
    }
    if (flyer->state == 4)
        return;
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    for (i = 2; i < 5; i++)
        sub_1536E0(prop->obj->mtx + i * 16, tilt, &axis, &engine[i - 2]);
    for (i = 5; i < 9; i++) {
        float *reload = &flyer->reload[i - 5];

        if (i < 7) {
            sub_1536E0(prop->obj->mtx + i * 16, flyer->gunPitch, &axis, &gun[i - 5]);
            sub_153550(m, 0, 0, 0.0f - *reload);
            sub_153650(prop->obj->mtx + i * 16, m);
        } else
            sub_153550(prop->obj->mtx + i * 16, 0, 0, 0.0f - *reload);
        for (j = 0; j < dword_4E7944; j++)
            *reload *= 0.99f;
    }
    prop->flags |= 0x200000;
}

/* fires its two guns, or the two behind them */
void sub_18AF40(Prop *prop, Glider *flyer, int second)
{
    Vec3 dir;
    Vec3 muzzle[4];
    Mtx m;
    int first = 0, last = 2, n, i;

    dir.x = 0;
    dir.y = 0;
    dir.z = 1.0f;
    muzzle[0].x = 0.75f;
    muzzle[0].y = 0.575f;
    muzzle[0].z = 0.475f;
    muzzle[1].x = -0.75f;
    muzzle[1].y = 0.575f;
    muzzle[1].z = 0.475f;
    muzzle[2].x = 0.5f;
    muzzle[2].y = 0.4f;
    muzzle[2].z = 0.75f;
    muzzle[3].x = -0.5f;
    muzzle[3].y = 0.4f;
    muzzle[3].z = 0.75f;
    if (flyer->kind == 2) {
        muzzle[0].x = 0.75f * 48.0f;
        muzzle[0].y = 0.575f * 48.0f;
        muzzle[0].z = 0.475f * 48.0f;
        muzzle[1].x = -0.75f * 48.0f;
        muzzle[1].y = 0.575f * 48.0f;
        muzzle[1].z = 0.475f * 48.0f;
        muzzle[2].x = 0.5f * 48.0f;
        muzzle[2].y = 0.4f * 48.0f;
        muzzle[2].z = 0.75f * 48.0f;
        muzzle[3].x = -0.5f * 48.0f;
        muzzle[3].y = 0.4f * 48.0f;
        muzzle[3].z = 0.75f * 48.0f;
    }
    if ((flyer->reload[2] < 0.001f || flyer->reload[3] < 0.001f) && second) {
        first = 2;
        last = 4;
    } else {
        sub_1533E0(&m, flyer->gunPitch);
        matRotateVec(&m, &dir);
    }
    sub_A14B0(&m, prop, 1, 0);
    matRotateVec(&m, &dir);
    for (n = first; n < last; n++) {
        Vec3 at;

        matTransformPoint(&m, &muzzle[n]);
        at.x = muzzle[n].x;
        at.y = muzzle[n].y;
        at.z = muzzle[n].z;
        if (!first) {
            SoundRequest sound;

            if (n == 0) {
                float nearest = 3.40282347e+38f;
                int best = -1;

                for (i = 0; i < g_numPlayers; i++) {
                    Player *player = &g_players[i];
                    Vec3 e;
                    float len2;

                    len2 = lenSq(player->unk0A8 - flyer->pos.x, player->unk0AC - flyer->pos.y, player->unk0B0 - flyer->pos.z);
                    e.x = player->unk0B4.x - at.x;
                    e.y = player->unk0B4.y - at.y;
                    e.z = player->unk0B4.z - at.z;
                    if (nearest > len2 && (e.x * dir.x) + (e.y * dir.y) + (e.z * dir.z) > 0 && !playerIsDead(player)) {
                        nearest = len2;
                        best = i;
                    }
                }
                if (best != -1) {
                    Vec3 d;
                    float diff, step;
                    int bits;

                    d.x = g_players[best].unk0B4.x - at.x;
                    d.y = g_players[best].unk0B4.y - at.y;
                    d.z = g_players[best].unk0B4.z - at.z;
                    vecNormalise(&d);
                    diff = d.y - dir.y;
                    bits = *(int *)&diff & 0x7FFFFFFF;
                    step = STEP_TIME * 1.5707964f;
                    if (*(float *)&bits > step) {
                        if (dir.y > d.y)
                            flyer->gunPitch += step;
                        else if (d.y > dir.y)
                            flyer->gunPitch -= step;
                        if (flyer->gunPitch > 0.5235988f)
                            flyer->gunPitch = 0.5235988f;
                        else if (flyer->gunPitch < -0.5235988f)
                            flyer->gunPitch = -0.5235988f;
                    }
                }
            }
            if (prop->modelNum == 1154) {
                sub_DFFA0(2, 2.0f, &at, &dir, prop->id, 0);
                sub_EA9C0(30, &at, &dir, 3.0f, prop, 0, 6, 0, prop->roomNum, 0, 2, 0);
            } else {
                sub_DFFA0(0, 2.0f, &at, &dir, prop->id, 0);
                sub_EA9C0(4, &at, &dir, 3.0f, prop, 0, 6, 0, prop->roomNum, 0, 1, 0);
            }
            sub_45390(&sound);
            sound.pos.x = at.x;
            sound.pos.y = at.y;
            sound.hasPos = 1;
            sound.id = 1220;
            sound.pos.z = at.z;
            sub_45820(&sound);
            flyer->reload[n] = 0.05f;
        } else {
            sub_EA9C0(11, &at, &dir, 0.5f, prop, 0, 6, 0, prop->roomNum, 0, 2, 0);
            flyer->reload[n] = 0.1f;
        }
    }
}

/* each tick */
void sub_18DF30(Prop *prop)
{
    Glider *flyer = (Glider *)prop->data;
    PropLight *light = &flyer->light;
    Mtx m;
    int i;

    if (flyer->state == 4)
        return;
    memset(light, 0, sizeof(PropLight));
    light->ambient.x = -1.0f;
    light->ambient.y = -1.0f;
    light->ambient.z = -1.0f;
    light->colour[2].x = 1.0f;
    light->colour[2].y = 1.0f;
    light->colour[2].z = 0.85f;
    light->colour[1].x = -1.0f;
    light->colour[1].y = -1.0f;
    light->colour[1].z = -1.0f;
    light->colour[0].x = -1.0f;
    light->colour[0].y = -1.0f;
    light->colour[0].z = -1.0f;
    light->pitch[2] = 1.49599659f;
    light->strength[2] = 1.0f;
    light->yaw[2] = 0;
    prop->light = light;
    *((unsigned char *)&prop->obj->unk1F6) |= 0x10;
    prop->flags &= ~0x4000000;
    for (i = 0; i < g_numPlayers; i++) {
        if (lenSq(g_players[i].unk0B4.x - flyer->pos.x, g_players[i].unk0B4.y - flyer->pos.y, g_players[i].unk0B4.z - flyer->pos.z) < 6400.0f || prop->roomNum == 56)
            prop->flags |= 0x4000000;
    }
    sub_468A0((int *)((char *)prop + 0x22C), &prop->pos, 1221, 1.5f, 60.0f, 1.0f, 0);
    if (!dword_4E7944)
        return;
    if (flyer->state != 3) {
        sub_1889C0(prop, flyer);
        sub_18B790(prop, flyer);
    } else
        sub_18D030(prop, flyer);
    approachValue(&flyer->soundDelay, 0, SECONDS);
    if (flyer->state == 4)
        return;
    prop->pos.x = flyer->pos.x;
    prop->pos.y = flyer->pos.y;
    prop->pos.z = flyer->pos.z;
    prop->unk032 = 2;
    prop->unk0C0 = flyer->angles.x * 57.2957764f;
    prop->heading = flyer->angles.y * 57.2957764f;
    prop->unk0C8 = flyer->angles.z * 57.2957764f;
    {
    Vec3 dir = { 0.0f, -0.8666f, -0.5f };
    Vec3 left = { -0.68f, 0.1f, -0.2f };
    Vec3 right = { 0.68f, 0.1f, -0.2f };
    Vec3 back = { 0.0f, 0.1f, -1.35f };

    prop->pos.x += SECONDS * flyer->speed.x;
    prop->pos.y += SECONDS * flyer->speed.y;
    prop->pos.z += SECONDS * flyer->speed.z;
    sub_A14B0(&m, prop, 1, 0);
    prop->pos.x += (0.0f - SECONDS) * flyer->speed.x;
    prop->pos.y += (0.0f - SECONDS) * flyer->speed.y;
    prop->pos.z += (0.0f - SECONDS) * flyer->speed.z;
    if (flyer->kind == 2) {
        left.x *= 48.0f;
        left.y *= 48.0f;
        left.z *= 48.0f;
        right.x *= 48.0f;
        right.y *= 48.0f;
        right.z *= 48.0f;
        back.x *= 48.0f;
        back.y *= 48.0f;
        back.z *= 48.0f;
    }
    dir.y = -1.0f;
    dir.z = 0;
    matTransformPoint(prop->obj->mtx + 32, &dir);
    matRotateVec(&m, &dir);
    matTransformPoint(prop->obj->mtx + 48, &left);
    matTransformPoint(&m, &left);
    matTransformPoint(prop->obj->mtx + 48, &right);
    matTransformPoint(&m, &right);
    matTransformPoint(prop->obj->mtx + 32, &back);
    matTransformPoint(&m, &back);
    if (emitterValid(flyer->smoke[0])) {
        emitterSetPos(flyer->smoke[0], &left);
        emitterSetPos(flyer->smoke[1], &right);
        emitterSetPos(flyer->smoke[2], &back);
        emitterSetRot(flyer->smoke[0], &dir);
        emitterSetRot(flyer->smoke[1], &dir);
        emitterSetRot(flyer->smoke[2], &dir);
    } else {
        Vec3 down;

        down.x = 0;
        down.y = -1.0f;
        down.z = 0;
        sub_111AE0(&flyer->smoke[0], &unk_74CED8, 0x1000, &prop->pos, &down);
        sub_111AE0(&flyer->smoke[1], &unk_74CED8, 0x1000, &prop->pos, &down);
        sub_111AE0(&flyer->smoke[2], &unk_74CED8, 0x1000, &prop->pos, &down);
        if (flyer->kind == 2) {
            sub_10EB10(flyer->smoke[0], 48.0f, 48.0f);
            sub_10EB10(flyer->smoke[1], 48.0f, 48.0f);
            sub_10EB10(flyer->smoke[2], 48.0f, 48.0f);
        }
    }
    }
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static __forceinline float wrapAngle(float angle)
{
    while (angle <= -3.1415927f)
        angle += 6.2831855f;
    while (angle > 3.1415927f)
        angle -= 6.2831855f;
    return angle;
}

/* the brackets keep -4 from going through to the sum: without them the pushes with it in sub_18D030 become subtractions, the original adds in all (0x18D65F to 0x18D9E7) */
static __forceinline void pushBy(Glider *flyer, float amount, float x, float y, float z)
{
    flyer->speed.x += (STEP_TIME * amount) * x;
    flyer->speed.y += (STEP_TIME * amount) * y;
    flyer->speed.z += (STEP_TIME * amount) * z;
}

#define NODE(id) pathGetNode(sub_9CC40(id))

static __forceinline float clamp(float x, float lo, float hi)
{
    return MAX(lo, MIN(x, hi));
}

static __forceinline float lenSqXZ(float x, float y, float z)
{
    return (x * x + z * z) + y * y;
}

#define FRAME (1.0f / dword_4E8CEC)
#define DISTANCE2(a, b) lenSq((a).x - (b).x, (a).y - (b).y, (a).z - (b).z)

/* a random number round 0, n wide. A macro is a guess: written out, the players' places are read as [ecx + edi] from 18C1A2 on, where the original has [edi + ecx] */
#define RANDOM_ROUND(n) ((randomFloat() - 0.5f) * (n))

/* what it does: chooses a point to fly to by its state, fires, and turns towards the point. The vectors `to` and `off` are variables of their blocks: with one for the whole function the
   products at 18C479 begin with `forward` and `along` is not copied (18C4AD). */
void sub_18B790(Prop *prop, Glider *flyer)
{
    float oldTime = flyer->stateTime;
    float nearest = 3.40282347e+38f;
    int second = 0;
    int best = 0;
    int fire;
    Vec3 at, d;
    int i;

    flyer->stateTime += STEP_TIME;
    if (flyer->state != 3 && flyer->state != 7 && flyer->state != 6)
        flyer->tilt = 30.0f;
    sub_188D40(prop, flyer);
    for (i = 0; i < g_numPlayers; i++) {
        float len2 = lenSq(g_players[i].unk0A8 - flyer->pos.x, g_players[i].unk0AC - flyer->pos.y, g_players[i].unk0B0 - flyer->pos.z);

        if (nearest > len2 && !playerIsDead(&g_players[i])) {
            nearest = len2;
            best = i;
        }
    }
    switch (flyer->state) {
    case 6:
        if (flyer->unk114) {
            flyer->tilt = 0;
            flyer->unk4C = 40.0f;
            if (flyer->pos.y > 3.0f)
                flyer->unk4C = 0;
        } else {
            flyer->unk4C = 9.8f;
            flyer->tilt = 0;
        }
        break;
    case 5: {
        Vec3 off;

        off.x = RANDOM_ROUND(2.0f);
        off.y = RANDOM_ROUND(2.0f);
        off.z = RANDOM_ROUND(2.0f);
        off.x *= 15.0f;
        off.y *= 15.0f;
        off.z *= 15.0f;
        flyer->tilt = 40.0f;
        flyer->unk4C = 45.0f;
        if (flyer->pos.z < 67.09f && (flyer->target.z < 80.0f || flyer->target.x == 0)) {
            at.x = off.x + 231.18f;
            at.y = off.y + 76.03f;
            at.z = off.z + 104.69f;
        } else if (flyer->pos.z > 98.0f && (flyer->target.z > 80.0f || flyer->target.x == 0)) {
            at.x = off.x + 221.18f;
            at.y = off.y + 76.03f;
            at.z = off.z + 46.34f;
        } else {
            at.x = flyer->target.x;
            at.y = flyer->target.y;
            at.z = flyer->target.z;
        }
        flyer->unk74 += STEP_TIME;
        break;
    }
    case 0:
    case 3: {
        RouteStep *steps = dword_74C36C->patrolRoutes[flyer->path].steps;
        float dx, dz;

        if (steps[flyer->step].kind != 15)
            flyer->waited = 0;
        switch (steps[flyer->step].kind) {
        case 15:
            flyer->waited += STEP_TIME;
            if (flyer->waited > *(float *)&steps[flyer->step].node) {
                flyer->step++;
                if (steps[flyer->step].kind == 18)
                    flyer->step = 0;
            }
            break;
        case 14:
            flyer->height = *(float *)&steps[flyer->step].node;
            flyer->step++;
            if (steps[flyer->step].kind == 18)
                flyer->step = 0;
            break;
        }
        if (steps[flyer->step].kind == 0) {
            if (sub_9CC40(steps[flyer->step].node) != -1) {
                at.x = NODE(steps[flyer->step].node)->pos.x;
                at.y = NODE(steps[flyer->step].node)->pos.y;
                at.z = NODE(steps[flyer->step].node)->pos.z;
            }
        } else {
            if (sub_9CC40(steps[flyer->step].arg) != -1) {
                at.x = NODE(steps[flyer->step].arg)->pos.x;
                at.y = NODE(steps[flyer->step].arg)->pos.y;
                at.z = NODE(steps[flyer->step].arg)->pos.z;
            }
        }
        /* the two names, and z in front, are a guess: the original has both differences ready before it squares them (18BC73, 18BC7E); with x in front it makes z first there */
        dz = at.z - flyer->pos.z;
        dx = at.x - flyer->pos.x;
        if ((dx * dx) + (dz * dz) < 9.0f) {
            if (steps[flyer->step].kind == 1 || steps[flyer->step].kind == 0) {
                flyer->step++;
                if (steps[flyer->step].kind == 18)
                    flyer->step = 0;
            }
        }
        at.y += flyer->height;
        if (flyer->state == 3)
            at.y += dword_7A38A0[(SINE_INDEX(sub_153890() * FRAME * 2.0f) + 512) & 0x7FF];
        if (steps[flyer->step].kind == 15) {
            flyer->angles.x *= 0.97f;
            flyer->spin.x *= 0.97f;
        }
        if (flyer->state == 0) {
            flyer->unk4C = 16.0f;
        } else {
            float distance, up, old;

            old = flyer->unk4C;
            /* y first, as in the original: the last bits follow the order. A guess: the length by lenSq and a root here, though 0x189040 has vecLen for it: that is another count of
               brackets, and the text that matches was found with this one only */
            distance = (float)sqrt(lenSq(at.y - flyer->pos.y, at.x - flyer->pos.x, at.z - flyer->pos.z));
            up = (clamp(distance, 1.0f, 6.0f) - 1.0f) * 0.2f;
            if (flyer->pos.y > at.y)
                up = clamp(0.0f - (flyer->pos.y - at.y), -1.0f, 0.0f);
            flyer->unk4C = (1.0f - up) * 9.8f + up * 16.0f;
            flyer->unk74 += STEP_TIME;
            flyer->unk4C = flyer->unk4C * 0.1f + old * 0.9f;
            if (flyer->flags & 4) {
                Vec3 forward, away;
                int angle = SINE_INDEX(flyer->angles.y);

                forward.x = dword_7A38A0[angle & 0x7FF];
                forward.y = 0.0f;
                forward.z = dword_7A38A0[(angle + 512) & 0x7FF];
                away.x = at.x - flyer->pos.x;
                away.y = at.y - flyer->pos.y;
                away.z = at.z - flyer->pos.z;
                if (DOT(away, forward) > 0)
                    flyer->tilt = MIN(20.0f, FRAME * 10.0f + flyer->tilt);
                else
                    flyer->tilt = MAX(flyer->tilt - FRAME * 10.0f, -20.0f);
            } else {
                flyer->tilt = 0;
            }
        }
        break;
    }
    case 1:
        at.x = flyer->hitFrom.x;
        at.y = flyer->hitFrom.y;
        at.z = flyer->hitFrom.z;
        at.y += 1.5f;
        if (flyer->stateTime > 15.0f)
            flyer->state = 0;
        flyer->unk4C = 23.0f;
        break;
    case 2:
        at.x = g_players[best].unk0B4.x;
        at.y = g_players[best].unk0B4.y;
        at.z = g_players[best].unk0B4.z;
        at.y += 2.0f;
        flyer->unk4C = 45.0f;
        if (flyer->kind == 2) {
            flyer->unk4C = 450000.0f;
            flyer->tilt = 80.0f;
        } else {
            flyer->tilt = 50.0f;
        }
        flyer->unk74 += STEP_TIME;
        break;
    case 8:
        flyer->unk4C = 100000.0f;
        flyer->tilt = 85.0f;
        at.x = g_players[best].unk0B4.x;
        at.y = g_players[best].unk0B4.y;
        at.z = g_players[best].unk0B4.z;
        at.y += 150.0f;
        break;
    case 10:
        at.x = flyer->pos.x;
        at.y = flyer->pos.y;
        at.z = flyer->pos.z;
        if (prop->state)
            at.y = prop->setup->pos.y + 80.0f;
        flyer->unk4C = clamp(at.y - flyer->pos.y, 0.0f, 1.0f) * 30000.0f;
        flyer->tilt = 0;
        if (prop->state && flyer->pos.y >= at.y && flyer->unkB8 < 10)
            flyer->unkB8++;
        break;
    case 7: {
        float old;

        at.x = g_players[best].unk0B4.x;
        at.y = g_players[best].unk0B4.y;
        at.z = g_players[best].unk0B4.z;
        at.x += g_players[best].unk0C0 * 5.0f;
        at.y += dword_7A38A0[(SINE_INDEX(sub_153890() * FRAME * 2.0f) + 512) & 0x7FF];
        at.y += 1.5f;
        at.z += g_players[best].unk0C8 * 5.0f;
        old = flyer->unk4C;
        flyer->unk4C = 9.8f;
        flyer->unk74 += STEP_TIME;
        flyer->unk4C = flyer->unk4C * 0.1f + old * 0.9f;
        flyer->tilt = 30.0f;
        break;
    }
    }
    flyer->target.x = at.x;
    flyer->target.y = at.y;
    flyer->target.z = at.z;
    switch (flyer->state) {
    case 7:
        fire = (int)(oldTime * 5.0f) < (int)(flyer->stateTime * 5.0f);
        break;
    case 3:
        if (flyer->unk74 > 0.2f && flyer->stateTime < 2.0f && absFloat(prop->pos.y - at.y) < 1.0f) {
            fire = 1;
            flyer->unk74 = 0;
        } else {
            fire = 0;
        }
        break;
    case 2:
    case 5: {
        Vec3 forward, to;
        Mtx m;
        float along;

        forward.x = 0;
        forward.y = 0;
        forward.z = 1.0f;
        to.x = g_players[best].unk0B4.x - flyer->pos.x;
        to.y = g_players[best].unk0B4.y - flyer->pos.y;
        to.z = g_players[best].unk0B4.z - flyer->pos.z;
        vecNormalise(&to);
        sub_A14B0(&m, prop, 0, 0);
        matRotateVec(&m, &forward);
        along = DOT(to, forward);
        second = 0;
        if (along > dword_7A38A0[683] || DISTANCE2(g_players[best].unk0B4, flyer->pos) < 25.0f) {
            fire = flyer->unk74 > 0.2f;
            if (prop->modelNum != 1154)
                fire = flyer->unk74 > 0.1f;
            if (fire)
                flyer->unk74 = 0;
            if (prop->modelNum != 1154 && fire && along > dword_7A38A0[626] && DISTANCE2(flyer->pos, g_players[best].unk0B4) > 100.0f)
                second = 1;
        } else {
            fire = 0;
        }
        break;
    }
    default:
        fire = 0;
        break;
    }
    sub_189040(prop, flyer, &at);
    if (prop->pos.y < 50.0f) {
        float along = (((flyer->speed.x * 0.0f) + (flyer->speed.y * 1.0f) + (flyer->speed.z * 0.0f)) * 0.5f) * 2.0f;

        flyer->speed.x += (0.0f - (0.0f > along ? along : 0.0f)) * 0.0f;
        flyer->speed.y += (0.0f - (0.0f > along ? along : 0.0f)) * 1.0f;
        flyer->speed.z += (0.0f - (0.0f > along ? along : 0.0f)) * 0.0f;
    }
    d.x = at.x - flyer->pos.x;
    d.y = at.y - flyer->pos.y;
    d.z = at.z - flyer->pos.z;
    for (i = 0; i < dword_4E7944; i++) {
        float slow;

        if (flyer->state != 6) {
            float lift, down, lean, pitch, yaw, course, limit;

            lift = clamp(9.8f / flyer->unk4C, -1.0f, 1.0f);
            /* the root is written out here, by lenSqFlat in 0x18D030: with it here too other registers from 18CB14 on, and the match is lost.
               down and lean are names of the two angles, each read once: a guess. With the sum in one line the original's faddp (18C778) stands in front of two loads */
            down = (float)atan2(sqrt((d.z * d.z) + (d.x * d.x)), d.y);
            lean = (float)acos(lift);
            pitch = down + lean + 1.5707964f - flyer->tilt * 0.0174532924f;
            limit = 1.8f;
            if (flyer->flags & 4) {
                limit = 0.5f;
                pitch = (pitch - 3.1415927f) * 0.3f + 3.1415927f;
            }
            if (flyer->state == 10)
                pitch = 0;
            if (absFloat(pitch - flyer->angles.x) > limit) {
                if (wrapAngle(flyer->angles.x - pitch) > 0)
                    flyer->spin.x += FRAME * limit;
                else
                    flyer->spin.x -= FRAME * limit;
            }
            /* written out for both: a guess. The original works it out once and stores it into course (18C862), then into yaw (18C866) */
            course = (float)atan2(d.x, d.z);
            yaw = (float)atan2(d.x, d.z);
            if ((flyer->flags & 4) || flyer->state == 7) {
                if (!(flyer->flags & 2) && flyer->state != 7)
                    yaw = flyer->unk64 - wrapAngle(flyer->unk64 - yaw) * 0.5f;
                else
                    yaw = (float)atan2(g_players[best].unk0B4.x - flyer->pos.x, g_players[best].unk0B4.z - flyer->pos.z);
            } else if (flyer->state == 10) {
                yaw = (float)atan2(g_players[best].unk0B4.x - flyer->pos.x, g_players[best].unk0B4.z - flyer->pos.z);
            }
            if (flyer->state == 2 && lenSqXZ(flyer->pos.x - at.x, flyer->pos.y - at.y, flyer->pos.z - at.z) < 25.0f && DOT(flyer->speed, d) < 0 && flyer->stateTime < 1.0f)
                yaw = flyer->angles.y;
            if (flyer->kind != 2 || flyer->state == 10 || lenSqXZ(flyer->pos.x - at.x, flyer->pos.y - at.y, flyer->pos.z - at.z) > 5625.0f) {
                float turn = FRAME * dword_4E8CB4[flyer->kind].turn;

                if (flyer->kind == 0 && flyer->nearest < 1.0f)
                    turn = (1.333f - clamp(flyer->nearest, 0.0f, 1.0f)) * turn * 3.0f;
                if (absFloat(wrapAngle(flyer->angles.y - yaw)) > turn) {
                    if (wrapAngle(flyer->angles.y - yaw) < 0)
                        flyer->spin.y += turn;
                    else
                        flyer->spin.y -= turn;
                }
            }
            if (flyer->kind == 2) {
                float roll = FRAME * dword_4E8CB4[flyer->kind].unk0C;
                float bank = course;

                if (flyer->state == 10)
                    bank = flyer->angles.y;
                if (absFloat(wrapAngle(flyer->angles.y - bank)) > 0.3926991f && lenSqXZ(flyer->pos.x - at.x, flyer->pos.y - at.y, flyer->pos.z - at.z) > 5625.0f) {
                    if (wrapAngle(flyer->angles.y - bank) > roll)
                        flyer->spin.z += roll;
                    else if (wrapAngle(flyer->angles.y - bank) < 0.0f - roll)
                        flyer->spin.z -= roll;
                } else if (absFloat(flyer->angles.z) > absFloat(roll)) {
                    if (flyer->angles.z > 0)
                        flyer->spin.z -= roll;
                    else
                        flyer->spin.z += roll;
                }
            }
        }
        flyer->spin.x *= flyer->kind != 2 ? 0.99f : 0.95f;
        if (flyer->state == 3 || flyer->state == 7) {
            flyer->spin.y *= flyer->kind != 2 ? 0.98f : 0.95f;
        } else if (flyer->state == 2) {
            if (flyer->kind) {
                flyer->spin.y *= flyer->kind != 2 ? 0.98f : 0.95f;
            } else {
                flyer->spin.y *= 0.99f;
            }
        } else {
            flyer->spin.y *= flyer->kind != 2 ? 0.99f : 0.97f;
        }
        slow = flyer->kind != 2 ? 0.99f : 0.97f;
        flyer->spin.z *= slow;
        if (flyer->kind != 2)
            flyer->angles.z = 0;
        else
            flyer->angles.z = clamp(flyer->angles.z, -1.0471976f, 1.0471976f);
        flyer->angles.x = clamp(flyer->angles.x, -1.0471976f, 1.0471976f);
        if (flyer->flags & 4)
            flyer->angles.x = clamp(flyer->angles.x, -0.62831855f, 0.62831855f);
        else if (flyer->state == 7)
            flyer->angles.x = clamp(flyer->angles.x, -0.31415927f, 0.31415927f);
        flyer->angles.x += FRAME * flyer->spin.x;
        flyer->angles.y += FRAME * flyer->spin.y;
        flyer->angles.z += FRAME * flyer->spin.z;
    }
    if (flyer->kind == 0) {
        for (i = 0; i < dword_4E7944; i++) {
            flyer->speed.x *= 0.995f;
            flyer->speed.y *= 0.995f;
            flyer->speed.z *= 0.995f;
        }
    } else {
        for (i = 0; i < dword_4E7944; i++) {
            flyer->speed.x *= 0.987f;
            flyer->speed.y *= 0.987f;
            flyer->speed.z *= 0.987f;
        }
    }
    if (prop->name == 'PNH1' || prop->name == 'PNH2')
        sub_18ACC0(prop, flyer);
    if (fire)
        sub_18AF40(prop, flyer, second);
}

/* the square of a distance along the ground. Its brackets are a guess: with two pairs, or with lenSq(x, 0.0f, z), sums from 18D32F on begin with `at` instead of the field; with three the original's order */
static __forceinline float lenSqFlat(float x, float z)
{
    return ((x * x) + (z * z));
}

/* state 3: hovers round the points of its script, turned to the nearest player, and fires at him.
   NONMATCHING: one instruction, size exact: the 1.0 of 18D45E is loaded three instructions earlier; it moves with how the angle of the yaw is written (a bracket pair round its cast,
   a name for the difference), no form found. Guesses that belong together: the third random number by the macro of the other two (its 1.0 leaves no code), the root of the pitch by
   lenSqFlat, the cross product without brackets round its products: 18D738, 18D89B and 18DBC8 are right by them. 0x18B790 writes the same root out, z first: by lenSqFlat it
   loses its match. The group in the pitch and the brackets in the question with `up` stay: with DOT numbers are loaded in front of 18DBA5, and the products with 0 (18D5FE, 18D602) are
   left out. `up` as a vector: with 0, 1, 0 written out 63 instructions of an older text differed.
   400 valid records with the cycle counter 0x153890 replaced are the same (839 of 842 instructions). Seeds 1, 77, 5303: DIFFERENT; the counter is not
   the same twice. On this text: with the counter held still no run
   differs (306, 131 and 142 the same, the others ended by a limit), and the original against itself differs too while it runs (33 of 124 runs, ours 42 of 124, seed 1).
   1,000 valid records are the same with the counter's number on the x87 stack as well */
void sub_18D030(Prop *prop, Glider *flyer)
{
    float nearest = 3.40282347e+38f;
    int best = 0;
    Vec3 forward, up;
    Vec3 at;
    RouteStep *steps;
    float dt, pitch, yaw, along;
    Vec3 d;
    int i;

    forward.x = 0;
    forward.y = 0;
    forward.z = 1.0f;
    steps = dword_74C36C->patrolRoutes[flyer->path].steps;
    if (steps[flyer->step].kind != 15)
        flyer->waited = 0;
    for (i = 0; i < g_numPlayers; i++) {
        float len2 = lenSq(g_players[i].unk0A8 - flyer->pos.x, g_players[i].unk0AC - flyer->pos.y, g_players[i].unk0B0 - flyer->pos.z);

        if (nearest > len2 && !playerIsDead(&g_players[i])) {
            nearest = len2;
            best = i;
        }
    }
    switch (steps[flyer->step].kind) {
    case 15:
        flyer->waited += STEP_TIME;
        if (flyer->waited > *(float *)&steps[flyer->step].node) {
            flyer->step++;
            if (steps[flyer->step].kind == 18)
                flyer->step = 0;
        }
        break;
    case 14:
        flyer->height = *(float *)&steps[flyer->step].node;
        flyer->step++;
        if (steps[flyer->step].kind == 18)
            flyer->step = 0;
        break;
    }
    if (steps[flyer->step].kind == 0) {
        if (sub_9CC40(steps[flyer->step].node) != -1) {
            at.x = NODE(steps[flyer->step].node)->pos.x;
            at.y = NODE(steps[flyer->step].node)->pos.y;
            at.z = NODE(steps[flyer->step].node)->pos.z;
        }
    } else {
        if (sub_9CC40(steps[flyer->step].arg) != -1) {
            at.x = NODE(steps[flyer->step].arg)->pos.x;
            at.y = NODE(steps[flyer->step].arg)->pos.y;
            at.z = NODE(steps[flyer->step].arg)->pos.z;
        }
    }
    if (lenSqFlat(at.x - flyer->pos.x, at.z - flyer->pos.z) < 9.0f) {
        if (steps[flyer->step].kind == 1 || steps[flyer->step].kind == 0) {
            flyer->step++;
            if (steps[flyer->step].kind == 18)
                flyer->step = 0;
        }
    }
    at.y += flyer->height;
    flyer->pos.x = flyer->unkA4.x + at.x;
    flyer->pos.y = flyer->unkA4.y + at.y;
    flyer->pos.z = flyer->unkA4.z + at.z;
    prop->pos.x = flyer->pos.x;
    prop->pos.y = flyer->pos.y;
    prop->pos.z = flyer->pos.z;
    flyer->unkB0 -= STEP_TIME;
    if (flyer->unkB0 < 0) {
        flyer->start.z += RANDOM_ROUND(2.0f);
        flyer->start.y += RANDOM_ROUND(2.0f);
        flyer->start.x += RANDOM_ROUND(1.0f);
        flyer->unkB0 = (randomFloat() + 1.0f) * 0.5f;
    }
    flyer->start.x -= at.x;
    flyer->start.y -= at.y;
    flyer->start.z -= at.z;
    if (flyer->start.x > 0)
        flyer->start.x = 0.0f - flyer->start.x;
    else if (flyer->start.x < -6.0f)
        flyer->start.x = -6.0f - (flyer->start.x + 6.0f);
    if (flyer->start.y > 1.0f)
        flyer->start.y = 1.0f - (flyer->start.y - 1.0f);
    else if (flyer->start.y < -0.5f)
        flyer->start.y = -0.5f - (flyer->start.y + 0.5f);
    if (flyer->start.z > 4.0f)
        flyer->start.z = 4.0f - (flyer->start.z - 4.0f);
    else if (flyer->start.z < -4.0f)
        flyer->start.z = -4.0f - (flyer->start.z + 4.0f);
    flyer->start.x += at.x;
    flyer->start.y += at.y;
    flyer->start.z += at.z;
    matRotateVec(prop->matrix, &forward);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    at.x = forward.y * up.z - forward.z * up.y;
    at.y = forward.z * up.x - forward.x * up.z;
    at.z = forward.x * up.y - forward.y * up.x;
    if ((flyer->start.x * up.x) + (flyer->start.y * up.y) + (flyer->start.z * up.z) > (flyer->pos.x * up.x) + (flyer->pos.y * up.y) + (flyer->pos.z * up.z))
        pushBy(flyer, 4.0f, up.x, up.y, up.z);
    else
        pushBy(flyer, -4.0f, up.x, up.y, up.z);
    if (DOT(flyer->start, at) > DOT(flyer->pos, at))
        pushBy(flyer, 4.0f, at.x, at.y, at.z);
    else
        pushBy(flyer, -4.0f, at.x, at.y, at.z);
    if (DOT(flyer->start, forward) > DOT(flyer->pos, forward))
        pushBy(flyer, 4.0f, forward.x, forward.y, forward.z);
    else
        pushBy(flyer, -4.0f, forward.x, forward.y, forward.z);
    dt = 1.0f / dword_4E8CEC;
    if (dword_7A38A0[(SINE_INDEX(sub_153890() * dt) + 512) & 0x7FF] > flyer->unkA4.y)
        flyer->speed.y += dword_4E7944 * dt;
    else
        flyer->speed.y -= dword_4E7944 * dt;
    flyer->unkA4.x += STEP_TIME * flyer->speed.x;
    flyer->unkA4.y += STEP_TIME * flyer->speed.y;
    flyer->unkA4.z += STEP_TIME * flyer->speed.z;
    flyer->angles.z = (DOT(flyer->speed, at) * 0.1f + flyer->angles.z) * 0.5f;
    d.x = g_players[best].unk0B4.x - flyer->pos.x;
    d.y = g_players[best].unk0B4.y - flyer->pos.y;
    d.z = g_players[best].unk0B4.z - flyer->pos.z;
    flyer->tilt = -20.0f;
    pitch = (float)atan2(sqrt(lenSqFlat(d.x, d.z)), d.y) + ((forward.y * flyer->speed.y) + ((forward.x * flyer->speed.x) + (forward.z * flyer->speed.z))) * 0.1f + 1.74532926f;
    if (absFloat(pitch - flyer->angles.x) > dword_4E794C * 1.8f) {
        if (wrapAngle(flyer->angles.x - pitch) > 0)
            flyer->spin.x += STEP_TIME * 1.8f;
        else
            flyer->spin.x -= STEP_TIME * 1.8f;
    }
    flyer->angles.x += STEP_TIME * flyer->spin.x;
    yaw = (float)atan2(d.x, d.z);
    if (absFloat(wrapAngle(flyer->angles.y - yaw)) > SECONDS * 3.0f) {
        if (wrapAngle(flyer->angles.y - yaw) < 0)
            flyer->spin.y += STEP_TIME * 3.0f;
        else
            flyer->spin.y -= STEP_TIME * 3.0f;
    }
    flyer->angles.y += STEP_TIME * flyer->spin.y;
    flyer->spin.x *= 0.95f;
    flyer->spin.y *= 0.95f;
    flyer->speed.x *= 0.999f;
    flyer->speed.y *= 0.999f;
    flyer->speed.z *= 0.999f;
    sub_189040(prop, flyer, &at);
    d.x = g_players[best].unk0B4.x - flyer->pos.x;
    d.y = g_players[best].unk0B4.y - flyer->pos.y;
    d.z = g_players[best].unk0B4.z - flyer->pos.z;
    if (DOT(d, forward) > 0) {
        vecNormalise(&d);
        along = DOT(d, forward);
        if (along > dword_7A38A0[683])
            flyer->unk74 += STEP_TIME;
        if (flyer->unk74 > 0.2f) {
            flyer->unk74 = 0;
            sub_18AF40(prop, flyer, 0);
        }
    }
    sub_18ACC0(prop, flyer);
}

/* it is hit: it is turned aside, and explodes without health */
void sub_18B530(Damage *hit)
{
    if (hit->weapon && hit->weapon->modelNum != hit->target->modelNum)
        hit->target->health = hit->target->health - hit->amount;
    if (hit->position && hit->direction && hit->weapon != hit->target) {
        Glider *flyer = (Glider *)hit->target->data;
        Vec3 at, turn;

        at.x = hit->position->x - hit->target->pos.x;
        at.y = hit->position->y - hit->target->pos.y;
        at.z = hit->position->z - hit->target->pos.z;
        turn.x = (at.y * hit->direction->z) - (hit->direction->y * at.z);
        turn.y = (hit->direction->x * at.z) - (at.x * hit->direction->z);
        turn.x *= 0.25f;
        flyer->spin.x += (((1.0f / dword_4E8CEC) * dword_4E7944) * dword_4E8CB4[flyer->kind].hit) * turn.x;
        flyer->spin.y += (((1.0f / dword_4E8CEC) * dword_4E7944) * dword_4E8CB4[flyer->kind].hit) * turn.y;
        flyer->spin.z += (((1.0f / dword_4E8CEC) * dword_4E7944) * dword_4E8CB4[flyer->kind].hit) * 0.0f;
        if (flyer->soundDelay <= 0) {
            sub_217B0(1224, hit->position);
            flyer->soundDelay = 0.4f;
        }
        if (hit->type != 26)
            sub_21BB0((syncRand() & 1) + 1222, 75.0f, hit->position);
        if (!flyer->state && hit->weapon && hit->weapon->player) {
            flyer->state = 2;
            flyer->hitFrom.x = hit->weapon->player->unk0B4.x;
            flyer->hitFrom.y = hit->weapon->player->unk0B4.y;
            flyer->hitFrom.z = hit->weapon->player->unk0B4.z;
        }
        flyer->stateTime = 0;
    }
    if (hit->direction && hit->target->health < 0) {
        Glider *flyer = (Glider *)hit->target->data;

        if (hit->target->modelNum == 947)
            sub_EFBD0(32, hit->type, &hit->target->pos, hit->direction, hit->target, 0, 0, 1);
        else
            sub_EFBD0(40, hit->type, &hit->target->pos, hit->direction, hit->target, 0, 0, 1);
        propFree(hit->target);
        flyer->state = 4;
    }
}

/* made */
void sub_18E580(Prop *prop, PropSetup *setup)
{
    Glider *flyer = (Glider *)sub_A59F0((int)prop, (int)setup, sizeof(Glider));
    int letter;

    prop->data = flyer;
    memset(flyer, 0, sizeof(Glider));
    sub_A5CE0(prop, 3, sub_18DF30);
    sub_A5CE0(prop, 12, sub_188950);
    sub_A5CE0(prop, 9, sub_188990);
    sub_A5CE0(prop, 2, sub_1896A0);
    prop->flags |= 0x50;
    sub_9E720(prop, sub_18B530);
    S32(prop->obj, 0x30) = 0;
    if (setup)
        flyer->path = setup->node;
    flyer->pos.x = prop->pos.x;
    flyer->pos.y = prop->pos.y;
    flyer->pos.z = prop->pos.z;
    flyer->height = 3.0f;
    flyer->angles.x = prop->unk0C0 * 0.0174532924f;
    flyer->angles.y = prop->heading * 0.0174532924f;
    flyer->angles.z = prop->unk0C8 * 0.0174532924f;
    flyer->start.x = flyer->pos.x;
    flyer->start.y = flyer->pos.y;
    flyer->start.z = flyer->pos.z;
    flyer->unk4C = 16.0f;
    prop->health = 15.0f;
    prop->maxHealth = 15.0f;
    flyer->tilt = 30.0f;
    if (((char *)setup)[2] == 'G')
        flyer->flags |= 8;
    switch (prop->modelNum) {
    case 1363:
        flyer->kind = 2;
        flyer->state = 10;
        prop->rooms[0] = 213;
        prop->roomNum = 213;
        prop->numRooms = 1;
        flyer->height += 10.0f;
        prop->flags |= 0x40020000;
        flyer->tilt = 5.0f;
        break;
    case 1154:
        flyer->kind = 1;
        letter = ((unsigned char *)setup)[3];
        if (letter == 'P') {
            flyer->state = 0;
        } else if (letter == 'B') {
            flyer->state = 4;
            flyer->unk74 = randomFloat() * 0.2f;
            flyer->reload[3] = flyer->gunPitch = randomFloat() * 0.1f;
            prop->health *= 0.5f;
        } else {
            flyer->unk64 = 1.5707964f;
            flyer->state = 3;
            prop->health *= 0.25f;
            prop->maxHealth *= 0.25f;
            flyer->unkA4.y -= 5.0f;
            flyer->flags |= 5;
        }
        break;
    case 947:
        flyer->kind = 0;
        flyer->state = 6;
        flyer->pos.y -= 5.0f;
        prop->pos.y -= 5.0f;
        flyer->unk74 = randomFloat() * 0.2f;
        flyer->reload[3] = flyer->gunPitch = randomFloat() * 0.1f;
        prop->health *= 0.25f;
        flyer->tilt = 0;
        break;
    }
}
