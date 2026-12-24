/* event handlers of several bosses: hits, death and idle animations */
#include "k.h"
#include "weapons.h"
#include "effects.h"
#include "random.h"
#include "actors.h"
#include "model.h"
#include "level.h"
#include "sound.h"
#include "game.h"
#include <math.h>
#include "cpu.h"
#include "maths.h"
#include "rooms.h"
#include "../j/chrscript.h"
#include "hits.h"
#include "scenes.h"
#include "curves.h"
#include "chrcalls.h"
#include "drawcalls.h"

extern int dword_520838[][8], dword_520840[][8];
extern int dword_520898[4];         /* its four muzzles: part << 16 | point */
extern int unk_5208A8[4];

void sub_10EA90(Emitter *emitter, float);

static __inline float wrap360(float x)
{
    float turns = (float)floor(x * (1.0f / 360.0f));
    return x - turns * 360.0f;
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

static __forceinline void setState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

/* idle animations of a character with or without a gun */
void sub_27FE90(Prop *prop)
{
    Chr *chr = prop->chr;
    if (chr->fx.flags & 1)
        return;
    if (chr->def->flags58 & 0x4000) {
        if (!modelIsPlaying(prop, 288))
            sub_5F460(prop, 288, 0.333f, 1.0f);
    } else if (!chr->gun[1].prop && !chr->gun[0].prop) {
        if (!modelIsPlaying(prop, 275) && !modelIsPlaying(prop, 276)) {
            if (sub_59DB0(prop, 277) || (!modelIsPlaying(prop, 277) && !modelIsPlaying(prop, 275) && !modelIsPlaying(prop, 276))) {
                if (randomFloat() < 0.5f)
                    sub_5F460(prop, 275, 0.333f, chr->turnLimit);
                else
                    sub_5F460(prop, 276, 0.333f, chr->turnLimit);
            }
        } else if (sub_61570(prop, 2)) {
            if (randomFloat() < 0.1f)
                sub_5F460(prop, 277, 0.333f, chr->turnLimit);
        }
    } else if (!modelIsPlaying(prop, 291))
        sub_5F460(prop, 291, 0.333f, chr->turnLimit);
}

int sub_281620(Prop *prop, int event)
{
    Chr *chr;
    int result = 0;

    switch (event) {
    case 1:
        chr = prop->data;
        if (*(__int64 *)&chr->unk010 & ((__int64)0x80 << 32)) {
            if (chr->state != 4) {
                chr->unk9E0 = (randomFloat() * 0.2f) + chr->unkB30 + 0.2f;
                setState(chr, 4);
            }
            if (!(g_animFlags[prop->obj->slot[0].index] & 8))
                sub_5F460(prop, 298, 0.0f, 1.3f);
        }
        result = -1;
        break;
    }
    return result;
}

int sub_281F30(Prop *prop, int event)
{
    Chr *chr;
    Vec3 pos, dir;
    int result = 0;

    switch (event) {
    case 1:
        chr = prop->data;
        dir.x = 0.0f;
        prop->health = 0.0f;
        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        dir.y = -1.0f;
        dir.z = 0.0f;
        sub_EFBD0(45, 23, &pos, &dir, prop, prop, 0.0f, 1);
        chr->flags2C |= 0x100000;
        result = -1;
        break;
    }
    return result;
}

void sub_2836D0(Prop *prop)
{
    Chr *chr = prop->data;

    if (chr->fx.flags & 1)
        return;
    if (chr->flags24 & 4) {
        if (!modelIsPlaying(prop, 274))
            sub_5F460(prop, 274, 0.333f, 1.0f);
    } else if (chr->flags24 & 1) {
        sub_27FE90(prop);
    }
}

/* script of the characters with the animations of dword_520838: stands, runs or strikes, by the distance of its target. */
void sub_283730(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    int kind;
    chr->flags2C |= 0x400;
    kind = chr->type48 == 52 ? 0 : chr->type48 == 98 ? 2 : 1;
    if (!seen && chr->state != 6) {
        chr->unk9DC = chr->state;
        scriptWait(chr, 1.0f);
        scriptSetState(chr, 6);
    }
    sub_15D470(prop);
    if (chrIsGone(chr)) {
        chr->unk030.x = chr->prop->pos.x;
        chr->unk030.y = chr->prop->pos.y;
        chr->unk030.z = chr->prop->pos.z;
    } else {
        chr->unk030.x = chr->target->pos.x;
        chr->unk030.y = chr->target->pos.y;
        chr->unk030.z = chr->target->pos.z;
    }
    if (chr->target->chr->flags24 & 8) {
        sub_17570(chr, 16);
        return;
    }
    switch (chr->state) {
    case 0:
        chr->unkB30 = 0.0f;
        if (chr->unkAF4 < 289.0f || (chr->def->flags58 & 0x800000)) {
            scriptSetState(chr, 2);
            return;
        }
        scriptSetState(chr, 3);
        return;
    case 1:
        if (!modelIsPlaying(prop, dword_520838[kind][0]) && !modelIsPlaying(prop, dword_520838[kind][5]) && !modelIsPlaying(prop, dword_520838[kind][6]))
            sub_5F460(prop, dword_520838[kind][0], 0.33f, 1.0f);
        else if (kind == 0 && sub_59DD0(prop->obj)) {
            if (!(syncRand() & 1))
                sub_5F460(prop, dword_520838[0][5], 0.0f, 1.0f);
            else
                sub_5F460(prop, dword_520838[0][6], 0.0f, 1.0f);
        }
        if (chr->unkB30 > chr->unk9E0) {
            if (chr->unkAF4 < 100.0f || (syncRand() % 3 == 1 && chr->unkAF4 < 289.0f) || (chr->def->flags58 & 0x800000)) {
                scriptSetState(chr, 2);
                return;
            }
            scriptSetState(chr, 3);
            return;
        }
        sub_15CD00(prop);
        break;
    case 2:
        if (!modelIsPlaying(prop, dword_520838[kind][7]))
            sub_5F460(prop, dword_520838[kind][7], 0.2f, 1.0f);
        else if (sub_59DD0(prop->obj)) {
            if (kind == 2)
                scriptWait(chr, 0.75f);
            else
                scriptWait(chr, 0.25f);
            scriptSetState(chr, 1);
        }
        sub_15CD00(prop);
        break;
    case 3:
        if (!modelIsPlaying(prop, dword_520838[kind][4]) && !modelIsPlaying(prop, dword_520838[kind][2]) && !modelIsPlaying(prop, dword_520838[kind][3])
                && !modelIsPlaying(prop, dword_520838[kind][1]) && !modelIsPlaying(prop, dword_520838[kind][5]) && !modelIsPlaying(prop, dword_520838[kind][6]))
            sub_5F460(prop, dword_520838[kind][4], 0.2f, 1.0f);
        else if (sub_59DB0(prop, dword_520838[kind][4])) {
            if (kind == 0 && (off_4F9BAC[chr->gun[1].weapon].unk0C & 1))
                sub_5F460(prop, dword_520838[0][3], 0.0f, 1.0f);
            else
                sub_5F460(prop, dword_520838[kind][2], 0.0f, 1.0f);
        } else if (sub_59DB0(prop, dword_520838[kind][1]) && randomFloat() > 0.5f) {
            scriptWait(chr, 0.125f);
            scriptSetState(chr, 1);
            return;
        }
        if (kind == 0) {
            if (sub_59DB0(prop, dword_520838[0][2])) {
                int pick = syncRand() % 5;
                if (pick == 4)
                    sub_5F460(prop, dword_520838[0][2], 0.0f, 1.0f);
                else if (pick > 2)
                    sub_5F460(prop, dword_520838[0][5], 0.0f, 1.0f);
                else
                    sub_5F460(prop, dword_520838[0][6], 0.0f, 1.0f);
            } else if (sub_59DB0(prop, dword_520838[0][5]) || sub_59DB0(prop, dword_520838[0][6]))
                sub_5F460(prop, dword_520838[0][2], 0.0f, 1.0f);
        }
        if (sub_59DB0(prop, dword_520838[kind][2]) || sub_59DB0(prop, dword_520838[kind][3])) {
            if (chr->unkAF4 < 100.0f || syncRand() % 5 == 1)
                sub_5F460(prop, dword_520838[kind][1], 0.0f, 1.0f);
        }
        sub_15CD00(prop);
        break;
    case 5:
        if (!modelIsPlaying(prop, 2461))
            sub_5F460(prop, 2461, 0.33f, 1.0f);
        if (chr->unkB30 > chr->unk9E0) {
            scriptWait(chr, 0.25f);
            scriptSetState(chr, 1);
        }
        break;
    case 6:
        if (seen) {
            scriptSetState(chr, chr->unk9DC);
            break;
        }
        if (!(chr->def->flags58 & 0x800000) && chr->unkB30 > chr->unk9E0)
            sub_17570(chr, 8);
        if (!modelIsPlaying(prop, dword_520838[kind][0]))
            sub_5F460(prop, dword_520838[kind][0], 0.33f, 1.0f);
        sub_15CD00(prop);
        break;
    }
}

void sub_283ED0(Prop *prop)
{
    Chr *chr = prop->data;
    int kind;

    if (chr->fx.flags & 1)
        return;
    if (chr->type48 == 52)
        kind = 0;
    else if (chr->type48 == 98)
        kind = 2;
    else
        kind = 1;
    if (chr->flags24 & 4) {
        if (!modelIsPlaying(prop, dword_520838[kind][0]))
            sub_5F460(prop, dword_520838[kind][0], 0.333f, 1.0f);
    } else if (chr->flags24 & 1) {
        if (!modelIsPlaying(prop, dword_520840[kind][0]))
            sub_5F460(prop, dword_520840[kind][0], 0.333f, 1.0f);
    }
}

int sub_283F80(Prop *prop, int event, Damage *hit)
{
    Chr *chr;
    int result = 0;

    switch (event) {
    case 1:
        chr = prop->data;
        if (hit->type == 26 && chr->state != 5) {
            chr->unk9E0 = randomFloat() + chr->unkB30 + 1.0f;
            setState(chr, 5);
            result = -1;
        }
        if (chr->state == 5)
            result = -1;
        break;
    }
    return result;
}

#define RADIANS(a) ((a) * 0.017453292f)

/* the turn of its upper part: up or down by the angle at 0x9DC, about a point 1.298 above and 0.121 behind */
static void sub_283FF0(float *m, Prop *prop)
{
    Chr *chr = prop->chr;
    float other[16];
    sub_153550(m, 0.0f, 1.298f, -0.121f);
    sub_1533E0(other, RADIANS(0.0f - F32(chr, 0x9DC)));
    sub_153650(m, other);
    sub_153550(other, 0.0f, -1.298f, 0.121f);
    sub_153650(m, other);
}

/* from the boss to where it aims: its direction, 10 longer than the way to its target. */
static void sub_284070(Vec3 *out, Prop *prop)
{
    Chr *chr = prop->chr;
    Chr *target;
    float turn[16], upper[16];
    float z, y, x, length;

    sub_153440(turn, RADIANS(chr->unk9E0));
    sub_283FF0(upper, prop);
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 1.0f;
    matTransformPoint(upper, out);
    matTransformPoint(turn, out);
    length = (out->x * out->x) + (out->y * out->y) + (out->z * out->z);
    if (length > 0.0000001f) {
        float scale = divSqrt(1.0f, length);
        out->x *= scale;
        out->y *= scale;
        out->z *= scale;
    }
    target = chr->target->chr;
    z = prop->pos.z - target->unkBB4.z;
    y = prop->pos.y - target->unkBB4.y;
    x = prop->pos.x - target->unkBB4.x;
    length = (float)sqrt(x * x + y * y + z * z) + 10.0f;
    out->x *= length;
    out->y *= length;
    out->z *= length;
}

/* handler of event 2: turns the parts of its body, by state */
void sub_2841C0(Prop *prop)
{
    Chr *chr = prop->chr;
    float turn[16], other[16], first[16], upper[16];
    int i;

    sub_5CEF0(prop);
    if (!((prop->room | prop->unk00C) & 0xFFFF))
        return;
    switch (chr->state) {
    case 9:
        sub_153440(turn, RADIANS(prop->chr->unk9E0 - prop->heading));
        for (i = 1; i <= 4; i++)
            matMul(prop->obj->mtx + i * 16, prop->obj->mtx + i * 16, turn);
        break;
    case 5:
    case 6:
    case 7:
    case 8:
        sub_153440(turn, RADIANS(prop->chr->unk9E0 - prop->heading));
        sub_283FF0(upper, prop);
        matMul(prop->obj->mtx + 16, prop->obj->mtx + 16, turn);
        for (i = 2; i <= 4; i++) {
            matMul(prop->obj->mtx + i * 16, prop->obj->mtx + i * 16, upper);
            matMul(prop->obj->mtx + i * 16, prop->obj->mtx + i * 16, turn);
        }
        break;
    case 4:
        sub_1531D0(first, prop->obj->mtx);
        matInvertAffine(other, first);
        sub_1533E0(turn, RADIANS(chr->unk9E0 - prop->heading));
        for (i = 1; i <= 4; i++) {
            matMul(prop->obj->mtx + i * 16, prop->obj->mtx + i * 16, other);
            matMul(prop->obj->mtx + i * 16, prop->obj->mtx + i * 16, turn);
            matMul(prop->obj->mtx + i * 16, prop->obj->mtx + i * 16, first);
        }
    case 3:
        sub_153490(other, 0.0f - RADIANS(F32(chr, 0x9DC)));
        for (i = 0; i < prop->obj->model->numMatrices; i++)
            matMul(prop->obj->mtx + i * 16, prop->obj->mtx + i * 16, other);
        break;
    }
}

/* a point of a part: the number of the part is in the upper half */
static __forceinline PartPoint *partPoint(ObjInst *obj, int point)
{
    return &((RoomMesh *)obj->model + ((point >> 16) - obj->model->numParts))->points[point & 0xFFFF];
}

/* fires from one of its four muzzles to a point. The original adds the muzzle to the height of the point only, not to x and z. */
static void sub_284430(int index, Prop *prop, float *m, Vec3 *to)
{
    Vec3 from, dir, delta;
    float length;
    int room;

    from.x = partPoint(prop->obj, dword_520898[index])->pos.x;
    from.y = partPoint(prop->obj, dword_520898[index])->pos.y;
    from.z = partPoint(prop->obj, dword_520898[index])->pos.z;
    if ((prop->room | prop->unk00C) & 0xFFFF)
        matTransformPoint(prop->obj->mtx + (index < 2 ? 4 : 3) * 16, &from);
    matTransformPoint(m, &from);
    dir.x = to->x + prop->pos.x;
    dir.y = (to->y + prop->pos.y) + from.y;
    dir.z = to->z + prop->pos.z;
    from.x += prop->pos.x;
    from.y += prop->pos.y;
    from.z += prop->pos.z;
    dir.x -= from.x;
    dir.y -= from.y;
    dir.z -= from.z;
    length = (dir.x * dir.x) + (dir.y * dir.y) + (dir.z * dir.z);
    if (length > 0.0000001f) {
        float scale = divSqrt(1.0f, length);
        dir.x = scale * dir.x;
        dir.y = scale * dir.y;
        dir.z = scale * dir.z;
    }
    from.x += dir.x * 0.2f;
    from.y += dir.y * 0.2f;
    from.z += dir.z * 0.2f;
    delta.x = from.x - prop->pos.x;
    delta.y = from.y - prop->pos.y;
    delta.z = from.z - prop->pos.z;
    room = sub_88430(&prop->pos, &delta, prop->roomNum, 0, 0, 0, 0);
    sub_DFEC0(0, 2, 1.0f, -1, &from, &dir, -1);
    sub_EA9C0(30, &from, &dir, 1.0f, prop, prop->chr, 2, 0, room, 388, 1, 0.1f);
    soundAt(1220, &from);
}

/* switches four of a prop's emitters on or off */
void sub_284720(Prop *prop, int on)
{
    float amount, length;
    Emitter *emitter;
    int i;

    if (on) {
        amount = 1.0f;
        length = 1.0f;
    } else {
        amount = 0.0f;
        length = 0.0f;
    }

    for (i = 0; i < 4; i++) {
        if (unk_5208A8[i] < prop->numEmitters)
            emitter = prop->emitters[unk_5208A8[i]];
        else
            emitter = dword_7AD288;
        emitter->flags &= ~0x200000;
        sub_10EB90(emitter, amount);
        emitterSetLength(emitter, length);
        sub_10EA90(emitter, 0.0f);
        emitter->unk10 = on;
        emitter->unk11 = 0;
    }
}

int sub_2847C0(Prop *prop, int event, Damage *hit)
{
    Chr *chr, *who;
    int result = 0;
    switch (event) {
    case 1:
        result = -1;
        break;
    case 2:
        chr = prop->chr;
        who = 0;
        if (hit && hit->weapon && hit->weapon->kind == 8)
            who = hit->weapon->chr;
        sub_238E00(who, chr);
        prop->flags &= ~0x40;
        sub_15B1B0(prop, 8);
        sub_5F460(prop, 2046, 0.0f, 1.0f);
        chr->unk9E0 = wrap360(chr->unk9E0 + 180.0f);
        setState(chr, 9);
        soundAt(1233, &chr->prop->pos);
        result = -1;
        break;
    case 7:
        chr = prop->chr;
        sub_5F460(prop, 2041, 0.0f, 1.0f);
        setState(chr, 4);
        chr->unk9E0 = wrap360(prop->heading + 180.0f);
        soundAt(1234, &chr->prop->pos);
        result = -1;
        break;
    }
    return result;
}

/* scales the damage of a shot by the skin hit and the target's flags */
void sub_284980(Damage *shot)
{
    Chr *chr = shot->target->chr;

    if (damageTypeGetFlags(shot->unk14) & 2)
        shot->amount *= 2.0f;
    else if (chr->def->flags58 & 0x2000000)
        shot->amount *= 1.5f;
    else
        shot->amount *= 0.66666669f;
    sub_BA230(shot);
}

static __forceinline float clamp(float x, float lo, float hi)
{
    return lo > (x > hi ? hi : x) ? lo : (x > hi ? hi : x);
}

/* a step of its upward angle back to 0 */
static __forceinline float settle(float x, float t, float limit)
{
    x += (0.0f - x) * t;
    return clamp(x, 0.0f - limit, limit);
}

static __forceinline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* the distance between two positions, squared */
#define DISTANCE_SQ(a, b) (((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y) + ((a).z - (b).z) * ((a).z - (b).z))

/* it is at the node it was sent to, or without one within 20 of its target */
static __forceinline int hasArrived(Prop *prop, Chr *chr)
{
    if (chr->goal)
        return chr->node == chr->goal;
    return DISTANCE_SQ(prop->pos, chr->target->pos) < 400.0f;
}

/* how far ahead of its target it aims, along one axis: a guess */
#define AHEAD(d) ((((chr->unkAF4 > 10.0f ? 1.5f : 1.0f) * 1.7f) * clamp(chr->unkB30 * 0.625f, 0.0f, 1.0f)) * (d))

#define TO_TARGET(d, who) { \
    d.x = (who)->chr->unkBB4.x - prop->pos.x; \
    d.y = (who)->chr->unkBB4.y - prop->pos.y; \
    d.z = (who)->chr->unkBB4.z - prop->pos.z; \
    d.y -= 1.298f; \
}

/* the heading of a direction */
static __forceinline float yawTo(Vec3 *d, float *pitch)
{
    float yaw;
    sub_153CD0(d, pitch, &yaw);
    return yaw;
}

/* the script of this boss: it walks to its target or a node, stands up and turns, then fires its four guns. Names are guesses.
   NONMATCHING: in state 7 the new heading lies in another stack slot (two operands); all other bytes are identical.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (instruction limit; 11 runs the same, none different) */
void sub_284A00(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    float volume = -0.1f;

    if (!chr->target || dword_7A3500 == chr->index)
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
    if (!chr->target)
        return;
    switch (chr->state) {
    case 0:
        sub_284720(prop, 0);
        sub_A5CE0(prop, 2, sub_2841C0);
        chr->flags28 |= 0x4000000;
        dword_53A3C8[chr->type48].unk24 = 1.0f;
        if (chr->def->anim48 != -1) {
            sub_5F460(prop, chr->def->anim48, 0.0f, 1.0f);
            scriptSetState(chr, 2);
            prop->flags09C |= 0x4000000;
            sub_9E720(prop, sub_BC470);
            break;
        }
        if (chr->def->flags58 & 0x100000) {
            F32(chr, 0x9DC) = 0.0f;
            chr->unkAA0 = 1.0f;
            sub_5F460(prop, 2039, 0.0f, 1.0f);
            scriptSetState(chr, 3);
            prop->flags09C |= 0x4000000;
            sub_9E720(prop, sub_BC470);
            if (chr->goal)
                SCRIPT_GO_TO(chr, chr->goal)
            break;
        }
        if (chr->def->flags58 & 0x200000) {
            sub_5F460(prop, 2042, 0.0f, 1.0f);
            scriptSetState(chr, 7);
            sub_9E720(prop, sub_284980);
            chr->unk9E0 = prop->heading;
            F32(chr, 0x9DC) = 0.0f;
            chr->unkB30 = 0.0f;
            break;
        }
            sub_5F460(prop, 2037, 0.0f, 1.0f);
            scriptSetState(chr, 1);
            prop->flags09C |= 0x4000000;
            sub_9E720(prop, sub_BC470);
        break;
    case 1:
        if (sub_15B240(prop)) {
            if (DISTANCE_SQ(prop->pos, chr->target->pos) < 400.0f) {
                sub_5F460(prop, 2041, 0.0f, 1.0f);
                scriptSetState(chr, 4);
                chr->unk9E0 = mathWrap(prop->heading + 180.0f, 0.0f, 360.0f);
                sub_217B0(1234, &chr->prop->pos);
            } else {
                F32(chr, 0x9DC) = 0.0f;
                chr->unkAA0 = 1.0f;
                sub_5F460(prop, 2040, 0.0f, 1.0f);
                scriptSetState(chr, 3);
                if (chr->goal)
                    SCRIPT_GO_TO(chr, chr->goal)
            }
        }
        goto done;
    case 2:
        if (sub_59DD0(prop->obj)) {
            prop->unk0C4 = prop->heading = -180.0f;
            F32(chr, 0x9DC) = 0.0f;
            chr->unkAA0 = 1.0f;
            sub_5F460(prop, 2039, 0.0f, 1.0f);
            scriptSetState(chr, 3);
            if (chr->goal)
                SCRIPT_GO_TO(chr, chr->goal)
        }
        break;
    case 3: {
        Vec3 d;
        float yaw, turn;
        chr->unkB3C = 0.0f;
        volume = 1.0f;
        if (sub_59DB0(prop, 2040))
            sub_5F460(prop, 2039, 0.0f, chr->unkAA0);
        if (chr->unkC00) {
            Vec3 a, b, n;
            float length, slope, speed;
            sub_153C60(&d, 0.0f, prop->heading);
            b.x = chr->unkC00->points[1].pos.x - chr->unkC00->points[2].pos.x;
            b.y = chr->unkC00->points[1].pos.y - chr->unkC00->points[2].pos.y;
            b.z = chr->unkC00->points[1].pos.z - chr->unkC00->points[2].pos.z;
            a.x = chr->unkC00->points[1].pos.x - chr->unkC00->points[0].pos.x;
            a.y = chr->unkC00->points[1].pos.y - chr->unkC00->points[0].pos.y;
            a.z = chr->unkC00->points[1].pos.z - chr->unkC00->points[0].pos.z;
            n.x = a.z * b.y - a.y * b.z;
            n.y = a.x * b.z - a.z * b.x;
            n.z = a.y * b.x - a.x * b.y;
            length = n.x * n.x + n.y * n.y + n.z * n.z;
            if (length > 0.0000001f) {
                float scale = divSqrt(1.0f, length);
                n.x = scale * n.x;
                n.y = scale * n.y;
                n.z = scale * n.z;
            }
            slope = mathClamp((((0.0f - (b.x * n.x + b.y * n.y + b.z * n.z)) + d.z * n.z) + d.x * n.x) * (-1.0f / n.y), -0.36f, 0.36f);
            speed = mathStepClamped(chr->unkAA0, 1.0f - (slope > 0.0f ? (slope * 2.7777777f) * 0.33f : (slope * 2.7777777f) * 0.33f), 0.05f, 0.667f, 2.0f);
            chr->unkAA0 = speed;
            sub_5A070(prop->obj, speed);
        }
        if (!chr->goal && chr->unk684 != chr->target->chr->node)
            SCRIPT_GO_TO(chr, chr->target->chr->node)
        sub_15D500(prop, chr->unk684);
        sub_15CD00(prop);
        sub_15D470(prop);
        d.x = chr->unk030.x - prop->pos.x;
        d.y = chr->unk030.y - prop->pos.y;
        d.z = chr->unk030.z - prop->pos.z;
        yaw = yawTo(&d, 0);
        turn = mathClamp(mathWrap(yaw - prop->heading, -180.0f, 180.0f), -90.0f, 90.0f);
        F32(chr, 0x9DC) = mathStepClamped(F32(chr, 0x9DC), turn * 0.44444445f, 0.01f, -40.0f, 40.0f);
        chr->unkB2C = absFloat(F32(chr, 0x9DC)) * 0.1f + 1.0f;
        if (hasArrived(prop, chr) && sub_61570(prop, 0x200)) {
            sub_5F460(prop, 2041, 0.0f, 1.0f);
            scriptSetState(chr, 4);
            chr->unk9E0 = mathWrap(prop->heading + 180.0f, 0.0f, 360.0f);
            sub_217B0(1234, &chr->prop->pos);
        }
        break;
    }
    case 4: {
        Vec3 d, dir;
        float yaw;
        F32(chr, 0x9DC) = settle(F32(chr, 0x9DC), 0.099999994f, 40.0f);
        sub_9E720(prop, sub_284980);
        prop->flags09C &= ~0x4000000;
        if (sub_61630(prop, 0x200, 1)) {
            TO_TARGET(d, chr->target)
            yaw = yawTo(&d, 0);
            chr->unk9E0 = mathWrapStep(chr->unk9E0, yaw, 5.0f, 0.0f, 360.0f);
        }
        if (sub_59DB0(prop, 2041)) {
            sub_153C60(&dir, 0.0f, chr->unk9E0);
            if (seen && sub_161570(&prop->pos.x, &dir.x, &chr->target->pos.x, 0.98f)) {
                sub_5F460(prop, 2038, 0.0f, 1.0f);
                scriptSetState(chr, 5);
                F32(chr, 0x9DC) = 0.0f;
                chr->unkAA0 = 0.0f;
                chr->unkB30 = 0.0f;
            } else {
                sub_5F460(prop, 2042, 0.0f, 1.0f);
                scriptSetState(chr, 6);
                F32(chr, 0x9DC) = 0.0f;
                chr->unkAA0 = 0.0f;
                chr->unkB30 = 20.0f;
            }
        }
        break;
    }
    case 5:
        if (chr->unkB30 > 2.0f) {
            Vec3 dir;
            if (!(chr->def->flags58 & 0x200000) && (DISTANCE_SQ(prop->pos, chr->target->pos) > 225.0f || !seen)) {
                SCRIPT_GO_TO(chr, chr->target->chr->node)
                if (sub_1596F0(prop, &chr->node, 0) != -2) {
                    scriptSetState(chr, 8);
                    sub_217B0(1235, &chr->prop->pos);
                    sub_5F460(prop, 2043, 0.0f, 1.0f);
                    return;
                }
            }
            sub_153C60(&dir, 0.0f, chr->unk9E0);
            if (seen && sub_161570(&prop->pos.x, &dir.x, &chr->target->pos.x, 0.98f)) {
                chr->unkAA0 = 0.0f;
                chr->unkB30 = 0.0f;
                sub_5F460(prop, 2042, 0.0f, 1.0f);
                scriptSetState(chr, 6);
            } else {
                chr->unkB30 = 0.0f;
                chr->unkB34 = 2.0f;
                sub_5F460(prop, 2042, 0.0f, 1.0f);
                scriptSetState(chr, 7);
            }
            sub_284720(prop, 1);
        } else {
            Vec3 d, dir, at;
            float pitch, yaw, length;
            dir.x = chr->target->velocity.x;
            dir.y = chr->target->velocity.y;
            dir.z = chr->target->velocity.z;
            length = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
            if (length > 0.0000001f) {
                float scale = divSqrt(1.0f, length);
                dir.x = scale * dir.x;
                dir.y = scale * dir.y;
                dir.z = scale * dir.z;
            }
            at.x = chr->target->chr->unkBB4.x;
            at.y = chr->target->chr->unkBB4.y;
            at.z = chr->target->chr->unkBB4.z;
            at.x += AHEAD(dir.x);
            at.y += AHEAD(dir.y);
            at.z += AHEAD(dir.z);
            d.x = at.x - prop->pos.x;
            d.y = at.y - prop->pos.y;
            d.z = at.z - prop->pos.z;
            d.y -= 1.298f;
            sub_153CD0(&d, &pitch, &yaw);
            chr->unk9E0 = mathWrapLerp(chr->unk9E0, yaw, 0.1f, 0.0f, 360.0f);
            F32(chr, 0x9DC) = mathStepClamped(F32(chr, 0x9DC), pitch, 0.2f, -20.0f, 20.0f);
            if (sub_61570(prop, 1)) {
                Vec3 to;
                float m[16];
                sub_153440(m, RADIANS(prop->heading));
                sub_284070(&to, prop);
                sub_284430(0, prop, m, &to);
                sub_284430(1, prop, m, &to);
            } else if (sub_61570(prop, 2)) {
                Vec3 to;
                float m[16];
                sub_153440(m, RADIANS(prop->heading));
                sub_284070(&to, prop);
                sub_284430(2, prop, m, &to);
                sub_284430(3, prop, m, &to);
            }
        }
        break;
    case 7: {
        Vec3 d;
        float pitch, yaw, heading;
        if (!(chr->def->flags58 & 0x200000) && (DISTANCE_SQ(prop->pos, chr->target->pos) > 225.0f || !seen) && chr->unkB30 > 2.0f) {
            SCRIPT_GO_TO(chr, chr->target->chr->node)
            if (sub_1596F0(prop, &chr->node, 0) != -2) {
                scriptSetState(chr, 8);
                sub_217B0(1235, &chr->prop->pos);
                sub_5F460(prop, 2043, 0.0f, 1.0f);
                return;
            }
            chr->unkB30 = 0.0f;
        }
        if (seen)
            chr->unkB34 = 0.0f;
        else if (chr->unkB34 < 1.0f)
            seen = 1;
        if (seen) {
            TO_TARGET(d, chr->target)
            yaw = yawTo(&d, &pitch);
            chr->unkAA0 = mathSign(mathWrapDiff(chr->unk9E0, yaw, -180.0f, 180.0f));
            heading = mathWrapStep(chr->unk9E0, yaw, 5.0f, 0.0f, 360.0f);
            chr->unk9E0 = heading;
            F32(chr, 0x9DC) = mathStepClamped(F32(chr, 0x9DC), pitch, 0.2f, -20.0f, 20.0f);
            sub_153C60(&d, 0.0f, heading);
            if (sub_161570(&prop->pos.x, &d.x, &chr->target->pos.x, 0.995f)) {
                chr->unkAA0 = (absFloat(chr->unkAA0) > 15.0f ? 45.0f : 0.0f) * mathSign(chr->unkAA0);
                scriptSetState(chr, 6);
                chr->unkB30 = 100.0f;
            }
        }
        break;
    }
    case 6: {
        Vec3 d;
        float pitch, yaw, heading;
        if (seen)
            chr->unkB34 = 0.0f;
        if ((!seen && chr->unkB34 < 1.0f) || seen) {
        TO_TARGET(d, chr->target)
        sub_153CD0(&d, &pitch, &yaw);
        yaw += chr->unkAA0;
        chr->unkAA0 *= 0.95f;
        heading = mathWrapLerp(chr->unk9E0, yaw, 0.1f, 0.0f, 360.0f);
        chr->unk9E0 = heading;
        F32(chr, 0x9DC) = mathStepClamped(F32(chr, 0x9DC), pitch, 0.2f, -20.0f, 20.0f);
        sub_153C60(&d, 0.0f, heading);
        if (absFloat(chr->unkAA0) < 0.2f && chr->unkB30 > 2.0f && sub_161570(&prop->pos.x, &d.x, &chr->target->pos.x, 0.995f)) {
            sub_5F460(prop, 2038, 0.0f, 1.0f);
            scriptSetState(chr, 5);
            chr->unkB30 = 0.0f;
        } else if (!sub_161570(&prop->pos.x, &d.x, &chr->target->pos.x, 0.866f)) {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 7);
        }
        } else {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 7);
        }
        break;
    }
    case 8:
        chr->unk9E0 = mathWrapStep(chr->unk9E0, prop->heading + 180.0f, 0.2f, 0.0f, 360.0f);
        F32(chr, 0x9DC) = settle(F32(chr, 0x9DC), 0.2f, 20.0f);
        if (!modelIsPlaying(prop, 2043)) {
            sub_5F460(prop, 2043, 0.0f, 1.0f);
        } else if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, 2040, 0.0f, 1.0f);
            scriptSetState(chr, 3);
            prop->flags09C |= 0x4000000;
            sub_9E720(prop, sub_BC470);
        }
        break;
    case 9:
        if (absFloat(prop->heading - chr->unk9E0) < 3.0f)
            chr->unk9E0 = prop->heading;
        else
            chr->unk9E0 = mathWrapLerp(chr->unk9E0, prop->heading, 0.1f, 0.0f, 360.0f);
        if (sub_59DD0(prop->obj)) {
            Prop *other = sub_B3630(prop);
            sub_284720(other, 0);
            scriptSetState(chr, 10);
            return;
        }
        break;
    case 10:
        sub_228B40(prop);
        sub_15DDA0(prop);
        return;
    }
done:
    sub_468A0(&chr->prop->sound22C, &chr->prop->pos, 1232, volume, 50.0f, 1.0f, 0);
}
