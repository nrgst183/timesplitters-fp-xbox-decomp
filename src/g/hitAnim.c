/* 0x1C8C20 - 0x1C91C0: rules for changing animations, those of a character that is thrown over, and the ones that hold its weapon */
#include <math.h>
#include "actors.h"
#include "animcalls.h"
#include "cpu.h"
#include "game.h"
#include "hits.h"
#include "maths.h"
#include "model.h"
#include "random.h"
#include "weapons.h"

int   sub_27D490(Prop *prop, int anim);

#define ANIM_FLAGS(anim) g_animFlags[g_animIndex[anim]]

/* may it change to this animation? */
int sub_1C8C20(Prop *prop, int anim)
{
    ObjInst *obj;

    if (prop->kind == 8) {
        Chr *chr = prop->chr;
        int now;
        if ((chr->flags28 & 0x800000) && !(ANIM_FLAGS(anim) & 0x1000028))
            return 0;
        now = prop->obj->slot[0].anim;
        if (now && (ANIM_FLAGS(now) & 0x20) && !(chr->flags10 & 0x100000000))
            return 0;
    }
    obj = prop->obj;
    if (obj->slot[0].anim && !(ANIM_FLAGS(anim) & 0x20) && (ANIM_FLAGS(obj->slot[0].anim) & 0x1C00) && !(ANIM_FLAGS(anim) & 0x1000000)
        && !obj->slot[0].unk50 && !(obj->slot[0].flags & 4))
        return 0;
    if (!(ANIM_FLAGS(anim) & 0x20) && obj->slot[0].anim && !(ANIM_FLAGS(anim) & 8) && (ANIM_FLAGS(obj->slot[0].anim) & 8) && !obj->slot[0].unk50)
        return 0;
    return 1;
}

/* how the arms of a character of the computer go over to a new animation, by the type of its skeleton */
void sub_1C8D70(Prop *prop, int anim, float blend, float speed)
{
    if (prop->kind == 8) {
        Chr *chr = prop->chr;
        if (chr && chr->index >= g_numPlayers) {
            int aims = sub_27D490(prop, anim);
            ObjInst *obj = prop->obj;
            switch (obj->skeleton->type) {
            case 0:
            case 124:
                if (aims)
                    sub_5C1C0(obj, 2, 0.4f);
                else if (ANIM_FLAGS(anim) & 0x20)
                    sub_5C1C0(obj, 1, 0.0f);
                else if (!sub_174E0(chr, 0x200))
                    sub_5C1C0(obj, 1, 0.4f);
                break;
            case 39:
            case 69:
            case 75:
            case 76:
            case 77:
            case 83:
            case 84:
            case 85:
            case 86:
            case 94:
            case 122:
            case 128:
                sub_5C1C0(obj, 1, 0.0f);
                break;
            default:
                sub_5C1C0(obj, 2, 0.0f);
                break;
            }
        }
    }
}

static __forceinline void normalize(Vec3 *v)
{
    float square = v->x * v->x + v->y * v->y + v->z * v->z;
    if (square > 1e-7f) {
        float scale = divSqrt(1.0f, square);
        v->x = scale * v->x;
        v->y = scale * v->y;
        v->z = scale * v->z;
    }
}

static __forceinline float wrap180(float x)
{
    float turns = (float)floor((x - -180.0f) * (1.0f / 360.0f));
    return x - turns * 360.0f;
}

/* a character falls, forwards or backwards and by which side the other one stands: 0, or 1 when it is dead */
int sub_1C8EE0(Prop *prop, Damage *hit)
{
    Vec3 way;
    float angle;
    Mtx own, other, turned;

    if (hit->unk2C) {
        way.x = 0.0f - hit->unk2C->x;
        way.y = 0.0f - hit->unk2C->y;
        way.z = 0.0f - hit->unk2C->z;
    } else if (hit->direction) {
        way.x = hit->direction->x;
        way.y = hit->direction->y;
        way.z = hit->direction->z;
    } else {
        way.x = prop->pos.x - hit->attacker->pos.x;
        way.y = prop->pos.y - hit->attacker->pos.y;
        way.z = prop->pos.z - hit->attacker->pos.z;
    }
    way.y = 0.0f;
    normalize(&way);
    angle = sub_5A220(prop) + prop->heading;
    sub_153440(&own, angle * 0.017453292f);
    sub_A14B0(&other, hit->attacker, 0, 0);
    if (prop->obj->mtx)
        matMul(&turned, &other, hit->attacker->obj->mtx);

    if (prop->health <= 0.0f) {
        if (own.m[2][0] * way.x + own.m[2][1] * way.y + own.m[2][2] * way.z > 0.0f) {
            sub_5F460(prop, 149, 0.0f, 1.8f);
        } else {
            sub_5F460(prop, 146, 0.0f, 1.8f);
            prop->heading = prop->unk0C4 = wrap180(angle + 180.0f);
        }
        return 1;
    }
    if (own.m[2][0] * way.x + own.m[2][1] * way.y + own.m[2][2] * way.z > 0.0f) {
        if (turned.m[0][0] * way.x + turned.m[0][1] * way.y + turned.m[0][2] * way.z > 0.0f)
            sub_5F460(prop, 150, 0.0f, 1.8f);
        else
            sub_5F460(prop, 151, 0.0f, 1.8f);
    } else {
        if (turned.m[0][0] * way.x + turned.m[0][1] * way.y + turned.m[0][2] * way.z > 0.0f)
            sub_5F460(prop, 147, 0.0f, 1.8f);
        else
            sub_5F460(prop, 148, 0.0f, 1.8f);
    }
    return 0;
}

/* the animation of the arms (guess) for the weapons it has, on the parts of the mask */
void sub_1C91C0(ObjInst *obj, int unused)
{
    Chr *chr = obj->prop->chr;
    int kind, flags;

    if (chr->unk080 && chr->unk094) {
        sub_58C50(obj, 0x1FF8, 110);
        return;
    }
    kind = chr->unk094;
    if (kind == 56 || kind == 43 || kind == 44 || kind == 46 || kind == 47 || kind == 40) {
        sub_58C50(obj, 0x1FF8, 113);
    } else if (sub_17510(chr, 0x60000)) {
        sub_58C50(obj, 0x1F8, 107);
    } else if (chr->gun[1].prop && chr->gun[0].prop) {
        if (kind < 14)
            sub_58C50(obj, 0x1FF8, 110);
        else
            sub_58C50(obj, 0x1FF8, 109);
    } else {
        flags = off_4F9BAC[chr->gun[1].weapon].unk0C;
        if (flags & 1) {
            if (!(flags & 0x100)
                && ((chr->def && (chr->def->flags & 0x800)) || obj->unk0A0 == 105
                    || (randomFloat() > 0.7f && obj->unk0A0 != 107) || chr->prop->player))
                sub_58C50(obj, 0x1FF8, 105);
            else
                sub_58C50(obj, 0x1FF8, 107);
        } else {
            if (!(flags & 0x100)
                && ((chr->def && (chr->def->flags & 0x800)) || obj->unk0A0 == 106
                    || (randomFloat() > 0.5f && obj->unk0A0 != 108)))
                sub_58C50(obj, 0x1FF8, 106);
            else
                sub_58C50(obj, 0x1FF8, 108);
        }
    }
}
