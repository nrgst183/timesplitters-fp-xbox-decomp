/* 0x24C6E0 - 0x2517EE, the armoured helicopter 'TRCP' of the last boss level.
   It flies along the routes at 0x51B778; names of states and fields are guesses. */
#include <math.h>
#include "j.h"
#include "actors.h"
#include "cpu.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "model.h"
#include "random.h"
#include "rooms.h"
#include "sound.h"
#include "weapons.h"
#include "shots.h"
#include "curves.h"
#include "blast.h"
#include "animcalls.h"
#include "soundcalls.h"
#include "hits.h"
#include "chrcalls.h"

typedef struct FlightKey { Vec3 pos; float heading; } FlightKey;
typedef struct FlightStep {     /* 24 bytes */
    int   key[4];               /* 0x00 four points of a curve; below 0: made up on the way */
    int   flags;                /* 0x10 */
    float speed;                /* 0x14 */
} FlightStep;
typedef struct FlightRoute { int count; FlightStep *steps; FlightKey *keys; } FlightRoute;
typedef struct FlightEvent {    /* 24 bytes, 9 at 0x51B848: what is destroyed on the way */
    int   kind;                 /* 0x00 0 a named prop, 1 an objective */
    int   state;                /* 0x04 */
    float time;                 /* 0x08 */
    int   name;                 /* 0x0C */
    float damage;               /* 0x10 */
    int   done;                 /* 0x14 */
} FlightEvent;
typedef struct SmokePair { Emitter *front, *back; } SmokePair;

extern FlightRoute dword_51B778[17];
extern FlightEvent dword_51B848[9];
extern FlightStep unk_51B008[5], unk_51B0B0[1], unk_51B0C8[1], unk_51B1C0[3], unk_51B208[2], unk_51B238[1], unk_51B250[2], unk_51B280[1],
    unk_51B298[2], unk_51B2E8[2], unk_51B338[1], unk_51B4A0[6], unk_51B530[4], unk_51B590[9], unk_51B698[2], unk_51B708[1], unk_51B760[1];
/* the other lists of keys */
extern FlightKey unk_51AF88[8], unk_51B0E0[14], unk_51B318[2], unk_51B668[3], unk_51B6C8[4], unk_51B720[4];
/* keys of the routes 1 and 2, 9, and 10, 12 and 13 of dword_51B778. The list of route 9 has only two and its step lies behind them: sub_24F010 reads a third
   (0x24F2EC), as the original does */
extern FlightKey dword_51B080[3], dword_51B2C8[2], dword_51B350[21];
extern FlightKey dword_75EE60, dword_75EE70, dword_75EE80, dword_75EE90;
extern SmokePair dword_75EB10[2];
extern Emitter *dword_75EB20;
extern ParticleDef dword_75EC80, dword_75EDD8, dword_75F200;
extern EmitterDef unk_75EB28, unk_75ED08, unk_75EF28, unk_75F048, unk_75F118;
extern ParticleDef unk_75EBF8, unk_75EEA0;
extern FieldDef unk_75F010;
extern int dword_75C014;
extern Recoil dword_75EFF4, dword_75F1E4;

extern Vec3  dword_78B604;      /* the target */
extern float dword_78B610;      /* heading to turn to */
extern Vec3  dword_78B614;      /* where to fly */
extern Vec3  dword_78B620;      /* speed */
extern Vec3  dword_78B62C, dword_78B638;
extern float dword_78B644, dword_78B648, dword_78B64C, dword_78B650, dword_78B654, dword_78B658, dword_78B65C, dword_78B660;
extern int   dword_78B664;      /* route */
extern float dword_78B668;      /* place on the curve, 0 to 1 */
extern int   dword_78B66C;      /* step of the route */
extern float dword_78B670;      /* seconds in this state */
extern int   dword_78B674, dword_78B678, dword_78B67C;
extern int   dword_78B680;      /* damage, 0 to 3 */

void  sub_1EDE40(void);
void  sub_BCB00(int name, Vec3 *pos, float, float, int);
Prop *sub_CFEC0(Player *, int);

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define STEP (dword_51B778[dword_78B664].steps[dword_78B66C])
#define MODEL_POINT(model, n) (((RoomMesh *)(model) + (((n) >> 16) - (model)->numParts))->points[(n) & 0xFFFF].pos)
#define POINT(prop, n) MODEL_POINT((prop)->obj->model, n)
#define RADIANS(a) ((a) * 0.0174532924f)
#define COOP_STORY (byte_7DE455 == 10 && g_numPlayers > 1)

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float wrapDegrees(float x)
{
    float turns = ((float)floor((x - -180.0f) * (1.0f / 360.0f)));
    return x - turns * 360.0f;
}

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

static __forceinline void vecScale(Vec3 *out, Vec3 *v, float scale)
{
    float x = v->x, y = v->y, z = v->z;
    out->x = x * scale;
    out->y = y * scale;
    out->z = z * scale;
}

static __forceinline void vecAdd(Vec3 *v, Vec3 *a)
{
    v->x = a->x + v->x;
    v->y = a->y + v->y;
    v->z = a->z + v->z;
}

/* each component from -1 to 1 */
static __forceinline void randomVec(Vec3 *v)
{
    v->x = (randomFloat() - 0.5f) * 2.0f;
    v->y = (randomFloat() - 0.5f) * 2.0f;
    v->z = (randomFloat() - 0.5f) * 2.0f;
}

static __forceinline void setState(int state, int route)
{
    dword_78B600 = state;
    dword_78B664 = route;
    dword_78B668 = 0;
    dword_78B66C = 0;
    dword_78B670 = 0;
}

/* every state is of the second kind now */
int sub_24C6E0(void)
{
    int kind = 0, result = 0;
    switch (dword_78B600) {
    case 0: kind = 2; break;
    case 1: kind = 2; break;
    case 2: kind = 2; break;
    case 3: kind = 2; break;
    case 4: kind = 2; break;
    case 5: kind = 2; break;
    case 6: kind = 2; break;
    case 7: kind = 2; break;
    case 8: kind = 2; break;
    case 9: kind = 2; break;
    case 10: kind = 2; break;
    }
    switch (kind) {
    case 0: result = -1; break;
    case 1: result = 1; break;
    case 2: result = 2; break;
    case 3: result = 3; break;
    case 4: result = 4; break;
    }
    return result;
}

static float sub_24C760(void)
{
    switch (dword_78B600) {
    case 0: return 0;
    case 1: return 0;
    case 2: return 0;
    case 3: return 0;
    case 4: return 2.0f;
    case 5: return 2.0f;
    case 6: return 2.0f;
    case 7: return 2.0f;
    case 8: return 2.0f;
    case 9: return 2.0f;
    case 10: return 2.0f;
    }
    return 0;
}

/* hit a prop as if the helicopter had shot it */
static __forceinline void shoot(Prop *prop, Prop *target, float amount)
{
    Damage hit;
    Vec3 from, dir;
    from.x = target->centre.x + target->pos.x;
    from.y = (((syncRand() * 2.3283064e-10f) * 1.8f) + 0.1f) * target->centre.y + target->pos.y;
    from.z = target->centre.z + target->pos.z;
    dir.x = prop->pos.x - from.x;
    dir.y = prop->pos.y - from.y;
    dir.z = prop->pos.z - from.z;
    vecNormalise(&dir);
    sub_B91F0(&hit);
    hit.unk14 = 40;
    hit.type = 40;
    hit.position = &from;
    hit.target = target;
    hit.weapon = prop;
    hit.attacker = prop;
    hit.amount = amount;
    hit.unk2C = &dir;
    hit.direction = &dir;
    sub_BB6C0(&hit);
}

static void sub_24C7B0(Prop *prop, Prop *target, float amount)
{
    shoot(prop, target, amount);
}

void sub_24C920(void)
{
    dword_78B600 = 4;
    dword_78B664 = 10;
    dword_78B668 = 0;
    dword_78B66C = 0;
    dword_78B670 = 0;
}

static __forceinline float healthOf(int name)
{
    return propFindByName(name)->health;
}

/* the next step of the route */
static void sub_24C960(Prop *prop)
{
    FlightRoute *route = &dword_51B778[dword_78B664];
    dword_78B668 = 0;
    if (++dword_78B66C == route->count) {
        dword_78B66C = 0;
        switch (dword_78B600) {
        case 1:
            switch (dword_78B664) {
            case 1: dword_78B664 = 2; break;
            case 7: dword_78B664 = 8; break;
            case 5: dword_78B664 = 6; break;
            case 3: dword_78B664 = 4; break;
            case 4:
                if (healthOf('BLK1') <= 0)
                    dword_78B664 = 5;
                break;
            case 6:
                if (healthOf('BLK2') <= 0)
                    dword_78B664 = 7;
                break;
            }
            break;
        case 0:
            dword_78B600 = 1;
            dword_78B664 = 1;
            dword_78B670 = 0;
            break;
        case 6:
            dword_78B600 = 7;
            dword_78B664 = 14;
            dword_78B670 = 0;
            break;
        case 5:
            dword_78B670 = 8.0f;
            break;
        case 8:
            sub_58670(prop->obj, 1.0f);
            dword_78B600 = 9;
            sub_46D80(923, 0, 1.0f, 1.0f, 0, 0);
            dword_78B670 = 0;
            break;
        }
        route = &dword_51B778[dword_78B664];
    }
    if (route->steps[dword_78B66C].flags & 0x8000)
        sub_1EDE40();
    if (route->steps[dword_78B66C].flags & 2) {
        int flags = route->steps[dword_78B66C].flags;
        if (route->steps[dword_78B66C].key[0] < 0) {
            dword_75EE60.pos.x = dword_75EE70.pos.x;
            dword_75EE60.pos.y = dword_75EE70.pos.y;
            dword_75EE60.pos.z = dword_75EE70.pos.z;
            dword_75EE60.heading = dword_75EE70.heading;
        } else {
            dword_75EE60.pos.x = route->keys[route->steps[dword_78B66C].key[0]].pos.x;
            dword_75EE60.pos.y = route->keys[route->steps[dword_78B66C].key[0]].pos.y;
            dword_75EE60.pos.z = route->keys[route->steps[dword_78B66C].key[0]].pos.z;
            dword_75EE60.heading = route->keys[route->steps[dword_78B66C].key[0]].heading;
        }
        if (route->steps[dword_78B66C].key[1] < 0) {
            dword_75EE70.pos.x = dword_75EE80.pos.x;
            dword_75EE70.pos.y = dword_75EE80.pos.y;
            dword_75EE70.pos.z = dword_75EE80.pos.z;
            dword_75EE70.heading = dword_75EE80.heading;
        } else {
            dword_75EE70.pos.x = route->keys[route->steps[dword_78B66C].key[1]].pos.x;
            dword_75EE70.pos.y = route->keys[route->steps[dword_78B66C].key[1]].pos.y;
            dword_75EE70.pos.z = route->keys[route->steps[dword_78B66C].key[1]].pos.z;
            dword_75EE70.heading = route->keys[route->steps[dword_78B66C].key[1]].heading;
        }
        if (route->steps[dword_78B66C].key[2] < 0) {
            dword_75EE80.pos.x = route->keys[-route->steps[dword_78B66C].key[2]].pos.x;
            dword_75EE80.pos.y = route->keys[-route->steps[dword_78B66C].key[2]].pos.y;
            dword_75EE80.pos.z = route->keys[-route->steps[dword_78B66C].key[2]].pos.z;
            dword_75EE80.heading = route->keys[-route->steps[dword_78B66C].key[2]].heading;
            if (flags & 0x400) {
                if (flags & 0x1000)
                    dword_75EE80.pos.x += randomFloat() * 14.0f - 7.0f;
                if (flags & 0x2000)
                    dword_75EE80.pos.y += randomFloat() * 8.0f - 4.0f;
                if (flags & 0x4000)
                    dword_75EE80.pos.z += randomFloat() * 24.0f - 12.0f;
            } else if (flags & 0x800) {
                if (flags & 0x1000)
                    dword_75EE80.pos.x += randomFloat() * 8.0f - 4.0f;
                if (flags & 0x2000)
                    dword_75EE80.pos.y += randomFloat() * 4.0f - 2.0f;
                if (flags & 0x4000)
                    dword_75EE80.pos.z += randomFloat() * 14.0f - 7.0f;
            }
        } else {
            dword_75EE80.pos.x = route->keys[route->steps[dword_78B66C].key[2]].pos.x;
            dword_75EE80.pos.y = route->keys[route->steps[dword_78B66C].key[2]].pos.y;
            dword_75EE80.pos.z = route->keys[route->steps[dword_78B66C].key[2]].pos.z;
            dword_75EE80.heading = route->keys[route->steps[dword_78B66C].key[2]].heading;
        }
        dword_75EE90.pos.x = route->keys[route->steps[dword_78B66C].key[3]].pos.x;
        dword_75EE90.pos.y = route->keys[route->steps[dword_78B66C].key[3]].pos.y;
        dword_75EE90.pos.z = route->keys[route->steps[dword_78B66C].key[3]].pos.z;
        dword_75EE90.heading = route->keys[route->steps[dword_78B66C].key[3]].heading;
    }
}

/* where to fly: a point of the route, or a place on its curve.
   FORM UNCERTAIN: the flags of the step are read once by the STEP macro and once by the name in full. Shown: one load serves the first two questions (0x24CF80, tested at 0x24CF84 and 0x24D00D),
   in its address the steps stand in front of the index, and behind the calls the flags are loaded anew (0x24D0B0). The matching sub_24F940 opens with the same line, int flags = STEP.flags.
   Which notation stood where is a guess: our compiler gives the same bytes for three other mixtures of the two; with the name in full everywhere the first address is turned */
static void sub_24CF60(Prop *prop)
{
    int route = dword_78B664;
    int flags = STEP.flags;

    if (flags & 4) {
        dword_78B614.x = dword_51B778[route].keys[dword_51B778[route].steps[dword_78B66C].key[0]].pos.x;
        dword_78B614.y = dword_51B778[route].keys[dword_51B778[route].steps[dword_78B66C].key[0]].pos.y;
        dword_78B614.z = dword_51B778[route].keys[dword_51B778[route].steps[dword_78B66C].key[0]].pos.z;
        dword_78B610 = dword_51B778[route].keys[dword_51B778[route].steps[dword_78B66C].key[0]].heading;
        dword_78B648 = (60.0f / dword_4E8CEC) * dword_51B778[route].steps[dword_78B66C].speed;
    } else {
        FlightKey *a, *b, *c, *d;
        Vec3 way, left;
        float length;
        if (flags & 2) {
            a = &dword_75EE60;
            b = &dword_75EE70;
            c = &dword_75EE80;
            d = &dword_75EE90;
        } else {
            a = &dword_51B778[route].keys[dword_51B778[route].steps[dword_78B66C].key[0]];
            b = &dword_51B778[route].keys[dword_51B778[route].steps[dword_78B66C].key[1]];
            c = &dword_51B778[route].keys[dword_51B778[route].steps[dword_78B66C].key[2]];
            d = &dword_51B778[route].keys[dword_51B778[route].steps[dword_78B66C].key[3]];
        }
        sub_154030(&dword_78B614, dword_78B668, &a->pos, &b->pos, &c->pos, &d->pos);
        dword_78B610 = sub_154300(dword_78B668, a->heading, b->heading, c->heading, d->heading);
        if (dword_51B778[route].steps[dword_78B66C].flags & 0x200)
            dword_78B614.x += dword_78B604.x;
        dword_78B648 = (60.0f / dword_4E8CEC) * dword_51B778[route].steps[dword_78B66C].speed;
        way.x = b->pos.x - c->pos.x;
        way.y = b->pos.y - c->pos.y;
        way.z = b->pos.z - c->pos.z;
        left.x = dword_78B614.x - prop->pos.x;
        left.y = dword_78B614.y - prop->pos.y;
        left.z = dword_78B614.z - prop->pos.z;
        length = (float)sqrt(way.z * way.z + way.y * way.y + way.x * way.x);
        dword_78B668 += length / ((float)sqrt(left.z * left.z + left.y * left.y + left.x * left.x) + 0.001f) * dword_78B648 * 0.005f;
    }
}

/* turn an angle towards another one, the shorter way */
static void sub_24D190(float *angle, float target, float speed)
{
    float diff = target - *angle, step;
    while (diff <= -180.0f)
        diff += 360.0f;
    while (diff > 180.0f)
        diff -= 360.0f;
    step = dword_4E794C * speed;
    if (step > absFloat(diff))
        *angle = target;
    else if (diff > 0.0f)
        *angle = *angle + step;
    else
        *angle = *angle - step;
}

void sub_24D220(void)
{
    Prop *p = propFindByName('TRCP');
    if (p) {
        if (emitterValid(dword_75EB20))
            emitterRelease(dword_75EB20);
        propFree(p);
    }
}

int sub_24D260(Vec3 *pos)
{
    Prop *p = propFindByName('TRCP');
    if (p) {
        pos->x = p->pos.x;
        pos->y = p->pos.y;
        pos->z = p->pos.z;
        return 1;
    }
    return 0;
}

int sub_24D290(int stage)
{
    Prop *p;
    switch (stage) {
    case 0:
        dword_78B678 = 1;
        dword_78B600 = 10;
        dword_78B664 = 16;
        dword_78B680 = 3;
        dword_78B670 = 0;
        dword_78B66C = 0;
        dword_78B668 = 0;
        break;
    case 1:
        p = propFindByName('TRCP');
        if (p) {
            p->pos.x = dword_51B080[2].pos.x;
            p->pos.y = dword_51B080[2].pos.y;
            p->pos.z = dword_51B080[2].pos.z;
            p->heading = dword_51B080[2].heading;
        } else
            return 0;
        dword_78B600 = 1;
        dword_78B664 = 2;
        dword_78B670 = 0;
        dword_78B66C = 0;
        dword_78B668 = 0;
        break;
    case 4:
        dword_78B678 = 0;
        dword_78B600 = 10;
        dword_78B664 = 16;
        dword_78B680 = 3;
        dword_78B670 = 0;
        dword_78B66C = 0;
        dword_78B668 = 0;
        break;
    }
    return 1;
}

int sub_24D360(int a)
{
    switch (a) {
    case 0:
    case 1:
        return 3;
    case 2:
        return 1;
    case 3:
        return 4;
    }
    return 0;
}

/* choose the target */
static void sub_24D3A0(Prop *prop)
{
    float x, nearest = 3.40282347e+38f;
    int i, best = 0;
    for (i = 0; i < g_numPlayers; i++)
        if (nearest > g_players[i].unk0A8) {
            nearest = g_players[i].unk0A8;
            best = i;
        }
    if (dword_78B600 == 3) {
        dword_78B604.x = g_players[best].prop->pos.x;
        dword_78B604.y = g_players[best].prop->pos.y;
        dword_78B604.z = g_players[best].prop->pos.z;
    } else switch (dword_78B664) {
    case 14:
        if (dword_78B678) {
            if (dword_78B67C) {
                Vec3 at;
                at.x = g_players->prop->pos.x;
                at.z = g_players->prop->pos.z;
                dword_78B604.x = (mathClamp(at.x, -677.0f, -667.0f)) - dword_78B64C;
                dword_78B604.y = -1.0f;
                dword_78B604.z = at.z;
            } else if (propFindByName('CZS2')) {
                dword_78B604.x = (mathClamp(prop->pos.x, -656.0f, -651.0f)) - dword_78B64C;
                dword_78B604.y = -2.0f;
                dword_78B604.z = -1.5f;
            }
        } else {
            Prop *p = propFindByName('CZS1');
            if (p && S32(p->data, 4) == (int)prop) {
                dword_78B604.x = mathClamp(prop->pos.x, -250.0f, -244.0f);
                dword_78B604.y = -2.0f;
                dword_78B604.z = -13.0f;
            } else {
                Vec3 at;
                at.x = g_players->prop->pos.x;
                at.z = g_players->prop->pos.z;
                dword_78B604.x = at.x;
                dword_78B604.y = -1.0f;
                dword_78B604.z = at.z;
            }
        }
        break;
    case 3:
        dword_78B604.x = -166.0f;
        dword_78B604.y = -2.0f;
        dword_78B604.z = 1.0f;
        break;
    case 4:
        dword_78B604.x = -174.0f;
        dword_78B604.y = -2.0f;
        dword_78B604.z = -0.6f;
        break;
    case 6:
        dword_78B604.x = g_players[best].prop->pos.x;
        dword_78B604.y = -2.0f;
        dword_78B604.z = 0.6f;
        break;
    case 8:
        x = g_players[best].prop->pos.x;
        x = MAX(-193.0f, MIN(x, -187.0f));
        dword_78B604.x = x;
        dword_78B604.y = -2.0f;
        dword_78B604.z = 0;
        break;
    case 12:
    case 13:
        dword_78B604.x = prop->pos.x + 20.0f;
        dword_78B604.y = -3.5f;
        dword_78B604.z = 1.5f;
        break;
    case 9:
        dword_78B604.x = g_players[best].prop->pos.x;
        dword_78B604.y = g_players[best].prop->pos.y;
        dword_78B604.z = g_players[best].prop->pos.z;
        break;
    }
}

/* the fire, sparks and smoke of the boss's level */
void sub_24D7A0(void)
{
    Vec3 pos = { 0.0f, 0.2f, 0.0f };
    Vec3 scale = { 0.4f, 0.4f, 0.4f };

    emitterDefInit(&unk_75EF28, 0, 0, 1, 3.0f, 0x329, 0, 1.0f);
    sub_111680(0xFFA00000, 0x202020FF, 0, 1.0f, 0.0f, 0.0f, 0.9f);
    sub_1117D0(127, 1e-10f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, 1.2f, 0.0f);
    sub_1117F0(1.0f, 0.04958f, 15.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(100.0f);
    particleDefInit(&dword_75EC80, (int)&unk_75EF28, 0, 0x4000, 3.0f, 0.0f, 0.01f);
    sub_111510(5.0f, 0.0f, 20.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);

    emitterDefInit(&unk_75EB28, 0, 0, 1, 3.0f, 0x329, 0, 1.0f);
    sub_111680(0xFFA00000, 0xFF, 0, 1.0f, 0.0f, 0.0f, 0.9f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, 1.2f, 0.0f);
    sub_1117F0(4.0f, 0.04958f, 15.0f, 0.1f, 1.0f, 3.0f);
    fieldDefInit(&unk_75F010, &pos, 0.6f, 656, 0xFFDC8CFF, 0xFFA03C00, 300.0f, 600.0f, 0.3f, 0.3f);
    sub_111A10(0.6f, 0, 0x7F7F7F1E);
    particleDefInit(&unk_75EBF8, (int)&unk_75EB28, 0, 0x4000, 6.0f, 2.0f, 1.0f);
    sub_111510(20.0f, 0.0f, 20.0f, 0.0f);
    sub_1114F0(20.0f, 0.0f);
    sub_111550((int)&unk_75F010);

    emitterDefInit(&unk_75F048, 0, 0, 1, 1.0f, 0x329, 0, 1.0f);
    sub_111680(0xFF, 0x80808FF, 0, 1.0f, 0.0f, 0.0f, 0.8f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, -1.2f, 0.0f);
    sub_1117F0(1.0f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(60.0f);
    particleDefInit(&dword_75EDD8, (int)&unk_75F048, 0, 0x4000, 0.0f, 0.0f, 0.01f);
    sub_111510(80.0f, 0.0f, 6.0f, 0.001f);
    sub_1114F0(0.0f, 0.0f);

    emitterDefInit(&unk_75F118, 0, 0, 1, 1.0f, 0x329, 0, 1.0f);
    sub_111680(0xFF, 0x101010FF, 0, 0.3f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, -1.2f, 0.0f);
    sub_1117F0(0.5f, 0.04958f, 5.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(10.0f);
    particleDefInit(&unk_75EEA0, (int)&unk_75F118, 0, 0, 0.5f, 0.0f, 0.01f);
    sub_111510(0.0f, 0.0f, 5.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);

    emitterDefInit(&unk_75ED08, 0, 0, 1, 0.8f, 0x329, 0, 1.0f);
    sub_111680(0xCF800000, 0x202020FF, 0x30200000, 1.0f, 0.0f, 0.0f, 0.5f);
    sub_1117D0(127, 0.8f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, -4.0f, 0.0f);
    sub_1117F0(0.4f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(150.0f);
    particleDefInit(&dword_75F200, (int)&unk_75ED08, 2, 1, 10.0f, 0.0f, 0.05f);
    sub_111510(15.0f, 0.0f, 100.0f, 0.0f);
    sub_1114F0(15.0f, 0.0f);
    particleDefSetScale(&scale);
}

/* a piece of the wreck flies */
void sub_24DCC0(Prop *prop)
{
    Vec3 move;
    float dt;
    if (prop->unk0D0 == 0.0f) {
        randomVec(&move);
        move.x *= 0.3f;
        move.y *= 0.3f;
        move.z *= 0.3f;
        puffAddInRoom(1, (struct PuffTextures *)prop, &prop->pos, &move, 1.3f, 0, 0.2f);
    }
    prop->unk0B4 = prop->unk0B4 - (prop->unk0B4 - 180.0f) * 0.001f;
    prop->unk0B8 = prop->unk0B8 - ((1.0f / dword_4E8CEC) * dword_4E7944) * 9.8f;
    move.x = prop->unk0B4;
    move.y = prop->unk0B8;
    move.z = prop->unk0BC;
    dt = (1.0f / dword_4E8CEC) * dword_4E7944;
    move.x = dt * move.x;
    move.y = dt * move.y;
    move.z = dt * move.z;
    prop->pos.x += move.x;
    prop->pos.y += move.y;
    prop->pos.z += move.z;
    prop->unk0C0 += (1.0f / dword_4E8CEC) * prop->unk0E0 * dword_4E7944;
    prop->heading += (1.0f / dword_4E8CEC) * prop->unk0E4 * dword_4E7944;
    prop->unk0C8 += (1.0f / dword_4E8CEC) * prop->unk0E8 * dword_4E7944;
    prop->roomNum = 213;
    if (prop->pos.y < -6.0f)
        propFree(prop);
}

/* the smoke grows */
static void sub_24DF30(Prop *prop)
{
    if (emitterValid(dword_75EB20)) {
        Vec3 at;
        Vec3 *point = &POINT(prop, 2);
        at.x = prop->pos.x + point->x;
        at.y = prop->pos.y + point->y - 0.5f;
        at.z = prop->pos.z + point->z;
        emitterSetPos(dword_75EB20, &at);
        dword_75EB20->unk74 += (1.0f / dword_4E8CEC) * dword_4E7944 * 0.1f;
        if (dword_75EB20->unk74 > 1.0f)
            dword_75EB20->unk74 = 1.0f;
        F32(PTR(dword_75EB20->def, 0x4C), 0x28) = dword_75EB20->unk74 * 0.05f;
        sub_10EB10(dword_75EB20, MAX(dword_75EB20->unk74, 0.4f), MAX(dword_75EB20->unk74, 0.4f));
    }
}

/* the smoke of the engines follows */
static void sub_24E070(Prop *prop)
{
    int i;
    Vec3 at, dir;
    if (prop && dword_78B680 > 0) {
        for (i = 0; i < 2; i++) {
            at.x = -2.00218606f;
            at.y = 1.00569105f;
            at.z = 0;
            dir.x = 0;
            dir.y = 0;
            dir.z = 1.0f;
            if (i == 1)
                at.x = 2.00218606f;
            matRotateVec(prop->matrix, &at);
            matRotateVec(prop->matrix, &dir);
            at.x = prop->pos.x + at.x;
            at.y = prop->pos.y + at.y;
            at.z = prop->pos.z + at.z;
            if (emitterValid(dword_75EB10[i].front)) {
                emitterSetPos(dword_75EB10[i].front, &at);
                emitterSetRot(dword_75EB10[i].front, &dir);
            }
            dir.x = 0.0f - dir.x;
            dir.y = 0.0f - dir.y;
            dir.z = 0.0f - dir.z;
            at.x = dir.x + at.x;
            at.y = dir.y + at.y;
            at.z = dir.z + at.z;
            if (emitterValid(dword_75EB10[i].back)) {
                emitterSetPos(dword_75EB10[i].back, &at);
                emitterSetRot(dword_75EB10[i].back, &dir);
            }
        }
    }
}

/* an engine starts to smoke */
void sub_24E210(Prop *prop)
{
    Vec3 dir;
    int side;
    dir.x = 0;
    dir.y = 0;
    dir.z = 1.0f;
    side = 0;
    if (dword_78B680 == 0)
        side = 1;
    else if (dword_78B680 > 1)
        return;
    emitterHandleInit(&dword_75EB10[side].front);
    emitterHandleInit(&dword_75EB10[side].back);
    sub_111AE0(&dword_75EB10[side].front, &dword_75F200, 0x1000, &dir, &dir);
    sub_111AE0(&dword_75EB10[side].back, &dword_75F200, 0x1000, &dir, &dir);
    sub_24E070(prop);
}

static __inline Vec3 *partPoint(Prop *prop, int n)
{
    ObjModel *model = prop->obj->model;
    return &MODEL_POINT(model, n);
}

/* muzzles of the two guns */
static void sub_24E2B0(Vec3 *left, Prop *prop, Vec3 *right)
{
    float m[16], part[16];
    Vec3 *centre = partPoint(prop, 2);
    Vec3 *p = partPoint(prop, 5);
    Vec3 *q = partPoint(prop, 6);
    Vec3 a = { 0.0f, 0.0f, 1.0f };
    Vec3 b = { 0.0f, 0.0f, 1.0f };
    a.x = p->x - centre->x;
    a.y = p->y - centre->y;
    a.z = p->z - centre->z;
    b.x = q->x - centre->x;
    b.y = q->y - centre->y;
    b.z = q->z - centre->z;
    sub_153550(m, prop->pos.x, prop->pos.y, prop->pos.z);
    matFromEuler(part, RADIANS(prop->unk0C0), RADIANS(prop->heading), RADIANS(prop->unk0C8));
    sub_153650(m, part);
    sub_153550(part, centre->x, centre->y, centre->z);
    sub_153650(m, part);
    matTransformPoint(m, &a);
    matTransformPoint(m, &b);
    if (left) {
        left->x = a.x;
        left->y = a.y;
        left->z = a.z;
    }
    if (right) {
        right->x = b.x;
        right->y = b.y;
        right->z = b.z;
    }
}

/* help the player to aim */
void sub_24E4A0(AimTarget *aim)
{
    if (dword_78B600 == 7) {
        Vec3 middle, left, right;
        Prop *prop = aim->prop;
        middle.x = prop->unk1B4.x + prop->pos.x;
        middle.y = prop->unk1B4.y + prop->pos.y;
        middle.z = prop->unk1B4.z + prop->pos.z;
        sub_24E2B0(&left, prop, &right);
        switch (dword_78B680) {
        case 0:
            sub_CF5A0(aim, &right, 500.0f, 500.0f, 1);
            break;
        case 1:
            sub_CF5A0(aim, &left, 500.0f, 500.0f, 1);
            break;
        case 2:
            sub_CF5A0(aim, &middle, 1000.0f, 1000.0f, 1);
            break;
        }
    }
}

/* it is hit */
void sub_24E580(Damage *hit)
{
    Prop *prop = hit->target;
    Vec3 dir;
    dir.x = 5.0f;
    dir.y = 0;
    dir.z = 0;
    if (dword_78B600 == 7) {
        if (hit->type == 42 && dword_78B680 < 3) {
            sub_24E210(prop);
            if (++dword_78B680 == 3) {
                prop->health = 0;
                sub_111AE0(&dword_75EB20, &dword_75EC80, 0, &prop->pos, &dir);
                sub_2274C0(11, 0);
            }
        }
    } else if (dword_78B600 == 4)
        prop->health = -1.0f;
}

static __inline float fireInterval(void)
{
    if (dword_78B600 == 6)
        return (1.0f / dword_4E8CEC) * 60.0f;
    return ((1.0f / dword_4E8CEC) * 60.0f) * 2.0f;
}

static __inline float burstLength(void)
{
    switch (dword_78B600) {
    case 0: return 4.0f;
    case 1: return 4.0f;
    case 2: return 4.0f;
    case 3: return 4.0f;
    case 4: return 4.0f;
    case 5: return 4.0f;
    case 6: return 4.0f;
    case 7: return 4.0f;
    case 8: return 4.0f;
    case 9: return 4.0f;
    case 10: return 4.0f;
    }
    return 0;
}

/* the guns */
static void sub_24E630(Prop *prop)
{
    float interval = fireInterval();
    if (dword_78B658 >= burstLength()) {
        dword_78B660 += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_78B660 >= sub_24C760()) {
            dword_78B660 = 0;
            dword_78B658 = 0;
        }
        return;
    }
    if (dword_78B65C > interval) {
        Vec3 aimLeft, aimRight, left, right, kick;
        float m[16];
        int room;
        aimLeft.x = 0.08f;
        aimLeft.y = 0;
        aimLeft.z = 1.0f;
        aimRight.x = -0.08f;
        aimRight.y = 0;
        aimRight.z = 1.0f;
        sub_E12D0(&dword_75F1E4, 0.03f, 0.01f, &kick);
        sub_24E2B0(&left, prop, &right);
        if (dword_78B678) {
            left.x += dword_78B64C;
            right.x += dword_78B64C;
        }
        if (dword_78B600 != 2 && dword_78B600 != 3) {
            matFromEuler(m, RADIANS(prop->unk0C0), RADIANS(prop->heading), RADIANS(prop->unk0C8));
            matTransformPoint(m, &aimLeft);
            matTransformPoint(m, &aimRight);
        } else {
            aimLeft.x = dword_78B604.x - left.x;
            aimLeft.y = dword_78B604.y - left.y;
            aimLeft.z = dword_78B604.z - left.z;
            aimRight.x = dword_78B604.x - right.x;
            aimRight.y = dword_78B604.y - right.y;
            aimRight.z = dword_78B604.z - right.z;
            vecNormalise(&aimLeft);
            vecNormalise(&aimRight);
        }
        room = sub_24C6E0();
        if (dword_78B680 < 2) {
            aimLeft.x = kick.x + aimLeft.x;
            aimLeft.y = kick.y + aimLeft.y;
            aimLeft.z = kick.z + aimLeft.z;
            sub_21C10(0x391, 50.0f, 1.2f, &left);
            sub_EA9C0(40, &left, &aimLeft, 6.0f, prop, 0, 6, 0, 213, 0x184, room, 0);
            sub_DFEC0(0, 0, 2.0f, -1, &left, &aimLeft, 213);
        }
        if (dword_78B680 < 1) {
            aimRight.x = kick.x + aimRight.x;
            aimRight.y = kick.y + aimRight.y;
            aimRight.z = kick.z + aimRight.z;
            sub_EA9C0(40, &right, &aimRight, 6.0f, prop, 0, 6, 0, 213, 0x184, room, 0);
            sub_DFEC0(0, 0, 2.0f, -1, &right, &aimRight, 213);
        }
        dword_78B65C = 0;
    } else
        dword_78B65C += dword_4E7944;
    {
        float angle = dword_4E794C * 33.0f + dword_78B650;
        dword_78B650 = angle - (((float)floor(angle * (1.0f / 360.0f))) * 360.0f);
    }
    dword_78B658 += (1.0f / dword_4E8CEC) * dword_4E794C;
}

/* turn a part round one of its points */
#define TURN_PART(n, point, pitch, yaw, roll) { \
    Vec3 *centre = &MODEL_POINT(model, point); \
    sub_153550(m, centre->x, centre->y, centre->z); \
    sub_153650(prop->obj->mtx + (n) * 16, m); \
    matFromEuler(m, pitch, yaw, roll); \
    sub_153650(prop->obj->mtx + (n) * 16, m); \
    sub_153550(m, 0.0f - centre->x, 0.0f - centre->y, 0.0f - centre->z); \
    sub_153650(prop->obj->mtx + (n) * 16, m); \
}

/* the rotors and the barrels turn */
static void sub_24EBB0(Prop *prop)
{
    float m[16];
    int i;
    dword_78B654 = dword_4E794C * 33.0f + dword_78B654;
    if (dword_78B654 > 360.0f)
        dword_78B654 -= 360.0f;
    for (i = 0; i < prop->obj->model->numMatrices; i++) {
        ObjModel *model = prop->obj->model;
        if (i == 1)
            TURN_PART(1, 2, 0, RADIANS(dword_78B654), 0)
        else if (i == 2)
            TURN_PART(2, 1, 0, 0.0f - RADIANS(dword_78B654), 0)
        else if (i == 4)
            TURN_PART(4, 3, 0, 0, RADIANS(dword_78B650))
        else if (i == 5)
            TURN_PART(5, 4, 0, 0, RADIANS(dword_78B650))
    }
}

/* the same with a limit on both sides of 0 */
static void sub_24EF50(float *angle, float target, float speed, float limit)
{
    sub_24D190(angle, target, speed);
    if (limit > -1.0f) {
        if (*angle < 180.0f) {
            if (*angle > limit)
                *angle = limit;
        } else if (360.0f - limit > *angle)
            *angle = 360.0f - limit;
    }
}

/* the state follows the players */
static void sub_24F010(Prop *prop)
{
    int i;
    switch (dword_78B600) {
    case 3: case 5: case 7: case 8: case 9: case 10:
        return;
    }
    for (i = 0; i < g_numPlayers; i++) {
        Prop *target = g_players[i].prop;
        if (target->health > 0) {
            Chr *chr = target->chr;
            switch (g_players[i].unk1568) {
            case 5:
                switch (sub_9A4C0(chr->node)) {
                case 1072:
                    prop->pos.x = dword_51B080[2].pos.x;
                    prop->pos.y = dword_51B080[2].pos.y;
                    prop->pos.z = dword_51B080[2].pos.z;
                    prop->heading = dword_51B080[2].heading;
                    setState(1, 2);
                    break;
                case 1071:
                    if (dword_78B600 != 1)
                        setState(1, 1);
                    break;
                }
                break;
            case 6:
                if (dword_78B600 == 4)
                    break;
                if (g_players[i].state != 0x200 && !(target->pos.x < -198.0f)) {
                    Prop *a, *b;
                    if (dword_78B600 == 3) {
                        if (g_players[1 - i].unk0A8 < -198.0f)
                            break;
                        if (g_players[1 - i].state == 0x200)
                            break;
                    }
                    dword_78B600 = 1;
                    dword_78B670 = 0;
                    if (dword_78B664 >= 3 && dword_78B664 <= 8)
                        break;
                    a = propFindByName('BLK1');
                    b = propFindByName('BLK2');
                    if (b && !(b->health <= 0)) {
                        if (a && !(a->health <= 0))
                            dword_78B664 = 3;
                        else
                            dword_78B664 = 6;
                    } else
                        dword_78B664 = 8;
                    dword_78B668 = 0;
                    dword_78B66C = 0;
                    sub_24D3A0(prop);
                } else if (COOP_STORY) {
                    if (dword_78B664 != 4 && dword_78B664 != 6)
                        dword_78B664 = 6;
                    dword_78B600 = 3;
                } else if (dword_78B600 != 2 && dword_78B600 != 3) {
                    prop->pos.x = dword_51B2C8[0].pos.x;
                    prop->pos.y = dword_51B2C8[0].pos.y;
                    prop->pos.z = dword_51B2C8[0].pos.z;
                    prop->pos.x += dword_78B604.x;
                    prop->heading = dword_51B2C8[0].heading;
                    setState(2, 9);
                }
                break;
            case 7:
                if (dword_78B600 == 4)
                    break;
                if (g_players[i].state != 0x200)
                    break;
                if (COOP_STORY) {
                    if (dword_78B664 != 4 && dword_78B664 != 6)
                        dword_78B664 = 6;
                    dword_78B600 = 3;
                } else if (dword_78B600 != 2 && dword_78B600 != 3) {
                    prop->pos.x = dword_51B2C8[2].pos.x;
                    prop->pos.y = dword_51B2C8[2].pos.y;
                    prop->pos.z = dword_51B2C8[2].pos.z;
                    prop->heading = dword_51B2C8[2].heading;
                    prop->pos.x += dword_78B604.x;
                    dword_78B600 = 2;
                    dword_78B670 = 0;
                    dword_78B664 = 9;
                    dword_78B668 = 0;
                    dword_78B66C = 0;
                }
                break;
            case 8:
                if (dword_78B600 == 6)
                    break;
                prop->pos.x = dword_51B350[6].pos.x;
                prop->pos.y = dword_51B350[6].pos.y;
                prop->pos.z = dword_51B350[6].pos.z;
                prop->heading = dword_51B350[6].heading;
                dword_78B664 = 12;
                dword_78B600 = 6;
                dword_78B670 = 0;
                dword_78B668 = 0;
                dword_78B66C = 0;
                sub_24D3A0(prop);
                break;
            case 20:
                if (dword_78B600 == 6)
                    break;
                prop->pos.x = dword_51B350[6].pos.x;
                prop->pos.y = dword_51B350[6].pos.y;
                prop->pos.z = dword_51B350[6].pos.z;
                prop->heading = dword_51B350[6].heading;
                dword_78B664 = 13;
                dword_78B600 = 6;
                dword_78B670 = 0;
                dword_78B668 = 0;
                dword_78B66C = 0;
                sub_24D3A0(prop);
                break;
            }
        }
    }
}

/* throw out a piece of the wreck */
static void sub_24F490(Vec3 *pos, unsigned int kind, int model, float speed, float spin)
{
    Prop *prop;
    Vec3 rot;
    randomVec(&rot);
    rot.x *= 6.2831855f;
    rot.y *= 6.2831855f;
    rot.z *= 6.2831855f;
    prop = sub_A6EC0(1, model, pos, &rot, 0, 0);
    if (prop) {
        prop->unk0E0 = rot.x;
        prop->unk0E4 = rot.y;
        prop->unk0E8 = rot.z;
        prop->unk0E0 *= spin;
        prop->unk0E4 *= spin;
        prop->unk0E8 *= spin;
        prop->unk0D0 = (float)(syncRand() % kind);
        prop->unk0B4 = (randomFloat() - 0.5f) * 2.0f;
        prop->unk0B8 = (randomFloat() - 0.5f) * 2.0f;
        prop->unk0BC = (randomFloat() - 0.5f) * 2.0f;
        if (syncRand() % 5 <= 2 && kind != 1) {
            prop->pos.x = -265.0f;
            prop->pos.y = (randomFloat() * 2.0f - 1.0f) * 4.0f - 2.0f;
            prop->pos.z = (randomFloat() * 2.0f - 1.0f) * 3.0f;
            prop->unk0B4 = prop->pos.x - pos->x;
            prop->unk0B8 = prop->pos.y - pos->y;
            prop->unk0BC = prop->pos.z - pos->z;
            prop->unk0B8 += 2.0f;
            {
                float len2 = (prop->unk0B4 * prop->unk0B4) + (prop->unk0B8 * prop->unk0B8) + (prop->unk0BC * prop->unk0BC);
                if (len2 > 0.0000001f) {
                    float inv = divSqrt(1.0f, len2);
                    prop->unk0B4 = inv * prop->unk0B4;
                    prop->unk0B8 = inv * prop->unk0B8;
                    prop->unk0BC = inv * prop->unk0BC;
                }
            }
        } else
            prop->unk0B8 += 1.0f;
        prop->unk0B4 *= speed;
        prop->unk0B8 *= speed;
        prop->unk0BC *= speed;
        sub_A5CE0(prop, 3, sub_24DCC0);
    }
}

/* matrices of the parts */
void sub_24F830(Prop *prop)
{
    int i;
    if (dword_78B600 == 9) {
        Vec3 offset;
        offset.x = -240.0f;
        offset.y = 9.0f;
        offset.z = 0;
        sub_2274C0(38, 0);
        if (dword_78B678)
            offset.x = dword_78B64C - 240.0f;
        sub_5F430(prop);
        for (i = 1; i < prop->obj->model->numMatrices; i++)
            sub_1531D0(prop->obj->mtx + i * 16, prop->obj->mtx);
        prop->pos.x = offset.x + prop->pos.x;
        prop->pos.y = prop->pos.y + offset.y;
        prop->pos.z = prop->pos.z - offset.z;
    } else {
        for (i = 0; i < prop->obj->model->numMatrices; i++)
            sub_153240(prop->obj->mtx + i * 16);
    }
    sub_24EBB0(prop);
    prop->flags |= 0x200000;
}

/* aim at the target and shoot */
static void sub_24F940(Prop *prop)
{
    Vec3 at, d;
    float yaw, pitch, limit;
    int flags = STEP.flags;
    at.x = dword_78B604.x;
    at.y = dword_78B604.y;
    at.z = dword_78B604.z;
    if (flags & 0x10000) {
        float hi = at.x + 2.8f, lo = at.x - 2.8f, now = prop->pos.x;
        at.x = MAX(lo, MIN(now, hi));
    }
    if (flags & 0x20000) {
        float hi = at.z + 1.5f, lo = at.z - 1.5f, now = prop->pos.z;
        at.z = MAX(lo, MIN(now, hi));
    }
    d.x = at.x - prop->pos.x;
    d.y = at.y - prop->pos.y;
    d.z = at.z - prop->pos.z;
    yaw = wrapDegrees((float)atan2(d.x, d.z) * 57.2957764f - prop->heading) + prop->heading;
    limit = dword_78B600 == 7 ? 35.0f : 25.0f;
    pitch = -((float)atan2(d.y, (float)sqrt((d.z * d.z) + (d.x * d.x))) * 57.2957764f);
    sub_24EF50(&prop->unk0C0, pitch, 60.0f / dword_4E8CEC * 0.2f, limit);
    sub_24D190(&prop->heading, yaw, dword_78B600 == 8 ? 1.8f : 60.0f / dword_4E8CEC * 1.5f);
    sub_24E630(prop);
}

static void sub_24FC80(Prop *prop, Vec3 *at)
{
    Vec3 d;
    float pitch;
    d.x = at->x - prop->pos.x;
    d.y = at->y - prop->pos.y;
    d.z = at->z - prop->pos.z;
    pitch = -((float)atan2(d.y, (float)sqrt(d.z * d.z + d.x * d.x)) * 57.2957764f);
    sub_24EF50(&prop->unk0C0, pitch, 60.0f / dword_4E8CEC * 0.2f, 25.0f);
    sub_24E630(prop);
}

/* it comes down on the platform */
static void sub_24FDB0(void)
{
    Prop *prop = propFindByName('LPTR');
    Vec3 pos, dir;
    int i;
    pos.x = -275.1f;
    pos.y = -1.9f;
    pos.z = 0;
    dir.x = 0;
    dir.y = 1.0f;
    dir.z = 0;
    pos.x = prop->pos.x - 275.1f;
    sub_EFBD0(29, 0, &pos, &dir, 0, 0, 0, 1);
    if (!COOP_STORY)
        sub_EFBD0(31, 0, &pos, &dir, 0, 0, 2.0f, 1);
    for (i = 0; i < (COOP_STORY ? 0 : 20); i++) {
        sub_24F490(&pos, 5, 0x377, 15.0f, 160.0f);
        sub_24F490(&pos, 5, 0x378, 15.0f, 160.0f);
        sub_24F490(&pos, 5, 0x379, 15.0f, 160.0f);
    }
}

static __forceinline float turnSpeed(void)
{
    return dword_78B600 == 8 ? 1.8f : 60.0f / dword_4E8CEC * 1.5f;
}
#define TILT_SPEED (60.0f / dword_4E8CEC * 0.2f)

/* degrees */
#define HEADING_OF(x, z) ((float)atan2((x), (z)) * 57.2957764f)

static __inline float length2(float x, float z)
{
    return (float)sqrt(z * z + x * x);
}

static __forceinline float clampTo(float x, float lo, float hi)
{
    return MAX(lo, MIN(x, hi));
}

static __inline float lengthSq(Vec3 *v)
{
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

/* fly. The speed is copied into a record of its own and the time into a local before they are multiplied: only then does the time stand first in the products (0x2501B7).
   That sine and cosine have names is a guess: with two named values more in front of 0x250633 (these, or the turn and the slower speed) every byte is right, without them four instructions differ there */
static void sub_24FEE0(Prop *prop)
{
    float accel = dword_78B644 * dword_4E794C;
    float speed, length, yaw, pitch, roll, ticks;
    Vec3 dir, step, move;
    dir.x = prop->pos.x - dword_78B614.x;
    dir.y = prop->pos.y - dword_78B614.y;
    dir.z = prop->pos.z - dword_78B614.z;
    if (lengthSq(&dir) < 1.0f && dword_78B600 != 8) {
        dword_78B674 = 0;
        if (dword_78B600 == 5)
            dword_78B670 = 8.0f;
    } else if (lengthSq(&dir) > 16.0f) {
        if (!dword_78B674)
            dword_78B674 = 1;
    }
    if (!dword_78B674)
        dword_78B648 = lengthSq(&dir) * dword_78B648 * 0.0625f;
    dir.x = dword_78B614.x;
    dir.y = dword_78B614.y;
    dir.z = dword_78B614.z;
    dir.x -= prop->pos.x;
    dir.y -= prop->pos.y;
    dir.z -= prop->pos.z;
    vecNormalise(&dir);
    dir.x = dword_78B62C.x + dir.x;
    dir.y = dword_78B62C.y + dir.y;
    dir.z = dword_78B62C.z + dir.z;
    vecNormalise(&dir);
    step.x = dir.x * accel;
    step.y = dir.y * accel;
    step.z = dir.z * accel;
    dword_78B620.x = dword_78B620.x + step.x;
    dword_78B620.y = dword_78B620.y + step.y;
    dword_78B620.z = dword_78B620.z + step.z;
    if (!dword_78B674) {
        dword_78B620.x *= 0.8f;
        dword_78B620.y *= 0.8f;
        dword_78B620.z *= 0.8f;
    }
    speed = (float)sqrt(dword_78B620.z * dword_78B620.z + dword_78B620.y * dword_78B620.y + dword_78B620.x * dword_78B620.x);
    if (speed > dword_78B648) {
        float inv = 1.0f / speed;
        dword_78B620.x *= inv;
        dword_78B620.y *= inv;
        dword_78B620.z *= inv;
        speed -= accel;
        dword_78B620.x *= speed;
        dword_78B620.y *= speed;
        dword_78B620.z *= speed;
    }
    move.x = dword_78B620.x;
    move.y = dword_78B620.y;
    move.z = dword_78B620.z;
    ticks = dword_4E794C;
    move.x = ticks * move.x;
    move.y = ticks * move.y;
    move.z = ticks * move.z;
    prop->pos.x = prop->pos.x + move.x;
    prop->pos.y = prop->pos.y + move.y;
    prop->pos.z = prop->pos.z + move.z;
    dword_78B62C.x *= 0.95f;
    dword_78B62C.y *= 0.95f;
    dword_78B62C.z *= 0.95f;
    prop->pos.x += dword_78B638.x;
    prop->pos.y += dword_78B638.y;
    prop->pos.z += dword_78B638.z;
    if (randomFloat() > 0.95f) {
        randomVec(&dword_78B638);
        dword_78B638.x *= 0.02f;
        dword_78B638.y *= 0.01f;
        dword_78B638.z *= 0.03f;
    }
    yaw = HEADING_OF(dword_78B620.x + 0.3f, dword_78B620.z);
    length = length2(dword_78B620.x + 0.3f, dword_78B620.z) * 10.0f;
    if (dword_78B620.x < 0)
        yaw = yaw * -1.0f;
    yaw -= prop->heading;
    while (yaw <= -180.0f)
        yaw += 360.0f;
    while (yaw > 180.0f)
        yaw -= 360.0f;
    {
        int angle = (int)(RADIANS(yaw) * 325.94931f + 0.5f);
        float c = dword_7A38A0[(angle + 512) & 0x7FF], s = dword_7A38A0[angle & 0x7FF];
        pitch = c * length;
        roll = (0.0f - s) * length;
    }
    if (dword_78B620.x < 0)
        pitch = clampTo(dword_78B620.x * -10.0f, 0.0f, 4.0f) * pitch;
    if (STEP.flags & 8) {
        Vec3 at;
        at.x = prop->pos.x;
        at.y = -1.0f;
        at.z = -3.0f;
        sub_24FC80(prop, &at);
        sub_24D190(&prop->heading, dword_78B610, turnSpeed());
        sub_24EF50(&prop->unk0C8, roll, TILT_SPEED, 35.0f);
    } else if (STEP.flags & 0x40) {
        if (dword_78B664 == 9) {
            if (g_players[0].unk1568 == 7 || (g_numPlayers > 1 && g_players[1].unk1568 == 7)) {
                sub_24F940(prop);
                sub_24EF50(&prop->unk0C8, roll, TILT_SPEED, 35.0f);
            } else {
                sub_24EF50(&prop->unk0C0, pitch, TILT_SPEED, 25.0f);
                sub_24D190(&prop->heading, dword_78B610, turnSpeed());
                sub_24EF50(&prop->unk0C8, roll, TILT_SPEED, 35.0f);
            }
        }
    } else if (dword_78B600 == 3) {
        float aim = (float)atan2(dword_78B604.x - prop->pos.x, dword_78B604.z - prop->pos.z);
        sub_24E630(prop);
        sub_24EF50(&prop->unk0C0, pitch, TILT_SPEED, 25.0f);
        sub_24D190(&prop->heading, aim * 57.2957764f, turnSpeed());
        sub_24EF50(&prop->unk0C8, roll, TILT_SPEED, 35.0f);
    } else if (STEP.flags & 0x10) {
        sub_24F940(prop);
        sub_24EF50(&prop->unk0C8, roll, TILT_SPEED, 35.0f);
    } else {
        sub_24EF50(&prop->unk0C0, pitch, TILT_SPEED, 25.0f);
        sub_24D190(&prop->heading, dword_78B610, turnSpeed());
        sub_24EF50(&prop->unk0C8, roll, TILT_SPEED, 35.0f);
    }
}

static __inline void vecSum(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

/* the crash */
static void sub_250950(void)
{
    SoundRequest sound;
    Vec3 spread, at;
    int frame, frame2, i;
    Prop *wreck = propFindByName('HLC2');
    Prop *prop = propFindByName('TRCP');
    Prop *platform = propFindByName('LPTR');
    AnimSlot *slot;
    if (!prop || !wreck)
        return;
    slot = modelGetAnimSlot(prop);
    if (slot->anim != 0xBA1)
        return;
    animSlotGetFrames(slot, &frame, &frame2);
    if (frame >= 375 && S32(wreck->obj, 0x30) != 2) {
        Vec3 pos = { 0.0f, -1.9f, 0.0f };
        Vec3 blast = { -262.72f, -1.9f, 0.0f };
        Vec3 dir = { 0.0f, 1.0f, 0.0f };
        pos.x = platform->pos.x - 268.1f;
        sub_24FDB0();
        if (!COOP_STORY)
            sub_EFBD0(30, 0, &pos, &dir, 0, 0, 0, 1);
        sub_1129B0(wreck);
        S32(wreck->obj, 0x30) = 2;
        sub_A5CE0(wreck, 3, 0);
        emitterRelease(dword_75EB20);
        sub_BCB00('BLKC', &blast, 20.0f, 0, 9);
        if (!COOP_STORY) {
            spread.x = 10.0f;
            spread.y = 0;
            spread.z = 0;
            for (i = 0; i <= 4; i++) {
                vecSum(&at, &POINT(wreck, i), &wreck->pos);
                sub_111AE0(0, &dword_75EDD8, 0, &at, &dir);
                sub_10E9D0(&spread);
                sub_10E660(1.0f);
            }
            at.x = wreck->pos.x + 1.0f;
            at.y = wreck->pos.y;
            at.z = wreck->pos.z;
            sub_111AE0(0, &dword_75EDD8, 0, &at, &dir);
            sub_10E9D0(&spread);
            sub_10E660(1.0f);
            at.x = wreck->pos.x;
            at.y = wreck->pos.y + 3.0f;
            at.z = wreck->pos.z - 2.0f;
            sub_111AE0(0, &dword_75EDD8, 0, &at, &dir);
            sub_10E9D0(&spread);
            sub_10E660(1.0f);
        }
        if (dword_78B678)
            sub_2274C0(0, 0);
        else
            sub_2274C0(6, 0);
    }
    if (sub_59DD0(prop->obj)) {
        for (i = 0; i < 2; i++) {
            emitterRelease(dword_75EB10[i].front);
            emitterRelease(dword_75EB10[i].back);
        }
        sub_462B0(0);
        sub_45460(S32(prop, 0x22C));
        S32(prop, 0x22C) = -1;
        sub_45390(&sound);
        S32(&sound, 0) = 924;
        sub_45820(&sound);
        propFree(prop);
    }
}

/* each tick */
void sub_250CD0(Prop *prop)
{
    int i;
    if (dword_78B680 >= 3 || dword_78B600 == 5)
        sub_24DF30(prop);
    switch (dword_78B600) {
    case 2:
    case 3:
        for (i = 0; i < g_numPlayers; i++) {
            Prop *target = g_players[i].prop;
            if (target->pos.x < -225.0f && target->health > 0) {
                shoot(prop, target, 100000.0f);
                break;
            }
        }
        break;
    case 5:
        dword_78B670 += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_78B670 >= 8.4f) {
            Vec3 dir;
            dir.x = 0;
            dir.y = 1.0f;
            dir.z = 0;
            emitterRelease(dword_75EB20);
            sub_462B0(0);
            sub_45460(S32(prop, 0x22C));
            S32(prop, 0x22C) = -1;
            sub_21780(924);
            propFree(prop);
            sub_EFBD0(33, 0, &prop->pos, &dir, 0, 0, 0, 1);
            if (!COOP_STORY) {
                for (i = 0; i < 5; i++) {
                    sub_24F490(&prop->pos, 1, 0x38B, 15.0f, 160.0f);
                    sub_24F490(&prop->pos, 1, 0x38C, 15.0f, 160.0f);
                    sub_24F490(&prop->pos, 1, 0x38D, 15.0f, 160.0f);
                }
            }
            return;
        }
        if (dword_78B670 >= 8.0f && !sub_2273C0(24)) {
            Vec3 dir;
            dir.x = 0;
            dir.y = 1.0f;
            dir.z = 0;
            sub_EFBD0(33, 0, &prop->pos, &dir, 0, 0, 0, 1);
            if (!COOP_STORY)
                sub_EFBD0(33, 0, &prop->pos, &dir, 0, 0, 0, 1);
            sub_21780(924);
            if (!COOP_STORY) {
                for (i = 0; i < 5; i++) {
                    sub_24F490(&prop->pos, 1, 0x38B, 15.0f, 160.0f);
                    sub_24F490(&prop->pos, 1, 0x38C, 15.0f, 160.0f);
                    sub_24F490(&prop->pos, 1, 0x38D, 15.0f, 160.0f);
                }
            }
            sub_2274C0(24, 0);
        }
        break;
    case 4:
        if (prop->health < 0) {
            Vec3 dir;
            dir.x = -5.0f;
            dir.y = 0;
            dir.z = 0;
            dword_78B600 = 5;
            dword_78B664 = 11;
            dword_78B66C = 0;
            dword_78B668 = 0;
            dword_78B670 = 0;
            sub_111AE0(&dword_75EB20, &dword_75EC80, 0, &prop->pos, &dir);
        }
        break;
    case 7:
        if (!dword_78B678 && dword_78B670 > 35.0f)
            prop->health = -1.0f;
        if (prop->health <= 0) {
            sub_46CB0(923, 0, 0);
            dword_78B600 = 8;
            sub_2274C0(11, 0);
            dword_78B670 = 0;
            dword_78B66C = 0;
            dword_78B668 = 0;
            dword_78B664 = 16;
        }
        break;
    case 8:
    case 9:
        if (dword_78B600 == 9)
            sub_250950();
        break;
    }
    if (S32(prop, 0x22C) >= 0)
        sub_45600(S32(prop, 0x22C), &prop->pos, 1.5f);
    sub_24E070(prop);
    if (dword_4E7944 && (prop->flags & 1) && dword_78B600 != 9) {
        sub_E1200(&dword_75F1E4, 2.0f);
        sub_E1200(&dword_75EFF4, 2.0f);
        dword_78B670 += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (!dword_78B678) {
            for (i = 0; i < 9; i++) {
                if (dword_78B600 == dword_51B848[i].state && dword_78B670 >= dword_51B848[i].time && !dword_51B848[i].done) {
                    switch (dword_51B848[i].kind) {
                    case 0: {
                        Prop *target = propFindByName(dword_51B848[i].name);
                        if (target)
                            sub_24C7B0(prop, target, dword_51B848[i].damage);
                        break;
                    }
                    case 1:
                        sub_2274C0(dword_51B848[i].name, 0);
                        break;
                    }
                    dword_51B848[i].done = 1;
                }
            }
        }
        if (dword_78B678) {
            prop->pos.x -= dword_78B64C;
            if (!dword_78B67C) {
                for (i = 0; i < g_numPlayers; i++) {
                    if (sub_CFEC0(&g_players[i], 1) == prop) {
                        sub_2274C0(12, 0);
                        dword_78B67C = 1;
                        break;
                    }
                }
            }
        }
        if (dword_78B668 >= 1.0f)
            sub_24C960(prop);
        if (STEP.flags & 0x210)
            sub_24D3A0(prop);
        sub_24F010(prop);
        sub_24CF60(prop);
        sub_24FEE0(prop);
        if (dword_78B678) {
            Prop *platform = propFindByName('LPTR');
            Prop *wreck = propFindByName('HLC2');
            dword_78B64C = platform->pos.x;
            prop->pos.x += dword_78B64C;
            wreck->pos.x = platform->pos.x - 277.75f;
        }
    }
}

/* made. NONMATCHING: both moves of x are turned, 5 instructions: at 25158B the original has the added value first, at 2515C6 the field (the wreck's own x),
   here it is the other way round at each; seeds 1, 77, 5303: INCOMPLETE, instruction limit, no difference */
void sub_251450(Prop *prop, int unused)
{
    Vec3 start = { -169.0f, 20.0f, -15.0f };
    int i;

    sub_A5CE0(prop, 2, sub_24F830);
    sub_A5CE0(prop, 3, sub_250CD0);
    sub_9E720(prop, sub_24E580);
    sub_A5CE0(prop, 9, sub_24E4A0);
    prop->flags |= 0x40000010;
    prop->flags09C |= 0x4000000;
    prop->roomNum = 213;
    prop->unk032 = 2;
    switch (byte_7DE457) {
    case 0:
        prop->maxHealth = 10.0f;
        prop->health = 10.0f;
        break;
    case 1:
        prop->maxHealth = 10.0f;
        prop->health = 10.0f;
        break;
    default:
        prop->maxHealth = 10.0f;
        prop->health = 10.0f;
        break;
    }
    if (dword_75C014)
        return;
    dword_78B668 = 0;
    dword_78B66C = 0;
    if (g_players->unk1568 > 15) {
        Prop *platform = propFindByName('LPTR');
        Prop *wreck = propFindByName('HLC2');
        dword_78B678 = 1;
        prop->pos.x = dword_51B350[6].pos.x;
        prop->pos.y = dword_51B350[6].pos.y;
        prop->pos.z = dword_51B350[6].pos.z;
        prop->heading = dword_51B350[6].heading;
        dword_78B600 = 6;
        dword_78B670 = 0;
        dword_78B664 = 13;
        dword_78B64C = platform->pos.x;
        prop->pos.x += dword_78B64C;
        if (prop->sound22C < 0) {
            sub_462B0(3);
            prop->sound22C = sub_217B0(0x390, &prop->pos);
        }
        if (wreck) {
            wreck->pos.x += platform->pos.x;
            wreck->obj->shownParts = 1;
            wreck->roomNum = 213;
            wreck->flags |= 0x40000000;
        }
    } else {
        dword_78B678 = 0;
        prop->pos.x = start.x;
        prop->pos.y = start.y;
        prop->pos.z = start.z;
        dword_78B600 = 0;
        dword_78B670 = 0;
        dword_78B664 = 0;
        dword_78B64C = 0;
        if (prop->sound22C < 0) {
            sub_462B0(3);
            prop->sound22C = sub_217B0(0x390, &prop->pos);
        }
    }
    dword_78B648 = 0;
    dword_78B650 = 0;
    dword_78B644 = (60.0f / dword_4E8CEC) * 0.02f;
    dword_78B680 = 0;
    dword_78B67C = 0;
    for (i = 0; i < 9; i++)
        dword_51B848[i].done = 0;
    dword_78B620.x = 0;
    dword_78B620.y = 0;
    dword_78B620.z = 0;
    dword_78B62C.x = 0;
    dword_78B62C.y = 0;
    dword_78B62C.z = 0;
    dword_78B614.x = 0;
    dword_78B614.y = 0;
    dword_78B614.z = 0;
    randomVec(&dword_78B638);
    dword_78B638.x *= 0.02f;
    dword_78B638.y *= 0.01f;
    dword_78B638.z *= 0.03f;
    sub_24D7A0();
    sub_E1100(&dword_75F1E4);
    sub_E1100(&dword_75EFF4);
}
