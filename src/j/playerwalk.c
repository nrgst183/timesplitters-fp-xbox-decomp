/* 0x25A7F0, 0x25C650: how the player's own body moves, as the others see it */
#include <math.h>
#include "j.h"
#include "level.h"
#include "actors.h"
#include "cpu.h"
#include "game.h"
#include "maths.h"
#include "model.h"
#include "rooms.h"
#include "system.h"
#include "weapons.h"
#include "animcalls.h"
#include "worldcalls.h"
#include "matchvars.h"
#include "chrcalls.h"

extern const float dword_49F278[2], dword_49F288[2];        /* from this speed on he runs: to the side; forward and back. By unk11C */

void  sub_CF8D0(void);
Prop *sub_D0730(Vec3 *pos, Vec3 *dir);
int   sub_259800(Player *player);
Prop *sub_259830(Player *player, Vec3 *from, Vec3 *to);

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline void play(Prop *prop, int anim, float blend, float speed)
{
    if (!modelIsPlaying(prop, anim))
        sub_5F460(prop, anim, blend, speed);
}

/* where his gun points and what he aims at, seen from the turning of the view */
void sub_25A7F0(float *turn)
{
    Prop *prop = dword_7B0C7C->prop;
    Chr *chr = prop->chr;
    float x = 0.0f, y = 0.0f, swayX = 0.0f, swayY = 0.0f;
    Prop *hit = 0;
    Vec3 dir;

    if ((dword_7B0C7C->flags & 0x80) && dword_7B0C7C->controller >= 0) {
        float dx, dy, lookX, lookY, lookZ;
        sub_CF8D0();
        if (dword_7B0C7C->settings->unk74 != 2 && (dword_7B0C7C->unkF5C || dword_6D60D8 == 7)) {
            float scale;
            dword_7B0C7C->unk0D8 = 1.0f;
            scale = 1.0f;
            if (sub_1CDAE0() == 2)
                scale = 0.5f;
            x = 0.0f - turn[0] * scale;
            y = 0.0f - turn[1];
            dword_7B0C7C->unkF84 = 0;
            swayX = x;
            swayY = y;
        } else {
            dword_7B0C7C->unkF84 = 0;
            F32(dword_7B0C7C, 0xCC) = dword_7B0C7C->unk0C0;
            F32(dword_7B0C7C, 0xD0) = dword_7B0C7C->unk0C4;
            F32(dword_7B0C7C, 0xD4) = dword_7B0C7C->unk0C8;
            if (dword_7B0CC0) {
                int flags = dword_7B0C7C->prop->flags;
                int room = dword_7B0C7C->unkF54;
                Prop *found = 0;
                Vec3 from, pos;
                if (!room)
                    room = 1;
                from.x = dword_7B0C7C->unk0B4.x;
                from.y = dword_7B0C7C->unk0B4.y;
                from.z = dword_7B0C7C->unk0B4.z;
                if (sub_259800(dword_7B0C7C) && !dword_7B0C7C->unkF84)
                    hit = sub_259830(dword_7B0C7C, &from, &chr->unkB7C);
                if (!hit) {
                    dword_7B0C7C->prop->flags &= ~0x20;
                    hit = sub_88C60(room, &from, &chr->unkB7C, 1, &dword_7B0C7C->unkF88, (Vec3 *)&dword_7B0C7C->unkF94, 0, 0x2010070, 0, 0);
                    dword_7B0C7C->prop->flags = flags;
                }
                if (hit && (hit->kind == 8 || (hit->kind != 2 && sub_9E6F0(hit))) && sub_D00F0(dword_7B0C7C, hit)) {
                    dword_7B0C7C->unkF7C = hit;
                    dword_7B0C7C->unkF84 = hit;
                } else {
                    found = sub_D0730(&pos, &dir);
                }
                if (found && dword_7B0C7C->state != 0x80) {
                    dword_7B0C7C->unkF78 = found;
                    matRotateVec(dword_7B0CC0->mtx208, &dir);
                    x = ((1.0f / dir.z) * dir.x) / dword_7B0CC0->halfWidth * -1.25f;
                    y = ((1.0f / dir.z) * dir.y) / dword_7B0CC0->halfHeight * 1.25f;
                    swayX = x;
                    swayY = y;
                } else {
                    dword_7B0C7C->unkF78 = 0;
                    x = turn[0] * -0.33f;
                    y = turn[1] * ((dword_7B0C7C->settings->flags & 1) ? 0.33f : -0.33f);
                    swayX = x;
                    swayY = y;
                    if (dword_7B0C7C->settings->unk74 == 2) {
                        swayX = x * 0.5f;
                        swayY = y * 0.5f;
                    }
                }
            }
        }

        dx = x - dword_7B0C7C->unkF6C;
        dy = y - dword_7B0C7C->unkF70;
        if (absFloat(dx) < 1.1920929e-7f)
            dword_7B0C7C->unkF6C = x;
        else
            dword_7B0C7C->unkF6C += dword_4E794C * dx * 0.1f;
        if (absFloat(dy) < 1.1920929e-7f)
            dword_7B0C7C->unkF70 = y;
        else
            dword_7B0C7C->unkF70 += dword_4E794C * dy * 0.1f;
        dx = swayX - dword_7B0C7C->unkF64;
        dy = swayY - dword_7B0C7C->unkF68;
        if (absFloat(dx) < 1.1920929e-7f)
            dword_7B0C7C->unkF64 = swayX;
        else
            dword_7B0C7C->unkF64 += dword_4E794C * dx * 0.1f;
        if (absFloat(dy) < 1.1920929e-7f)
            dword_7B0C7C->unkF68 = swayY;
        else
            dword_7B0C7C->unkF68 += dword_4E794C * dy * 0.1f;

        if (dword_7B0C7C->state == 0x80) {
            lookX = dword_7B0CC0->unk334.x;
            lookY = dword_7B0CC0->unk334.y;
            lookZ = dword_7B0CC0->unk334.z;
        } else {
            lookX = dword_7B0C7C->unk0C0;
            lookY = dword_7B0C7C->unk0C4;
            lookZ = dword_7B0C7C->unk0C8;
        }
        chr->unkB7C.x = (dword_7B0C7C->unkF6C * dword_7B0CC0->halfWidth * dword_7B0CC0->unk370.x * -0.8f) + (dword_7B0C7C->unkF70 * dword_7B0CC0->halfHeight * dword_7B0CC0->unk364.x * -0.8f) + lookX;
        chr->unkB7C.y = (dword_7B0C7C->unkF6C * dword_7B0CC0->halfWidth * dword_7B0CC0->unk370.y * -0.8f) + (dword_7B0C7C->unkF70 * dword_7B0CC0->halfHeight * dword_7B0CC0->unk364.y * -0.8f) + lookY;
        chr->unkB7C.z = (dword_7B0C7C->unkF6C * dword_7B0CC0->halfWidth * dword_7B0CC0->unk370.z * -0.8f) + (dword_7B0C7C->unkF70 * dword_7B0CC0->halfHeight * dword_7B0CC0->unk364.z * -0.8f) + lookZ;
        chr->unkB88.x = chr->unkB7C.x * 10.0f + chr->neckPos.x;
        chr->unkB88.y = chr->unkB7C.y * 10.0f + chr->neckPos.y + 0.2f;
        chr->unkB88.z = chr->unkB7C.z * 10.0f + chr->neckPos.z;

        if (!dword_7B0C7C->unkF84 || chr->unkC14) {
            prop->flags &= ~0x60;
            if (chr->gun[0].prop)
                chr->gun[0].prop->flags &= ~0x60;
            if (chr->gun[1].prop)
                chr->gun[1].prop->flags &= ~0x60;
            if (!chr->unkC14) {
                int room = dword_7B0C7C->unkF54 ? dword_7B0C7C->unkF54 : 1;
                Vec3 from;
                from.x = dword_7B0C7C->unk0B4.x;
                from.y = dword_7B0C7C->unk0B4.y;
                from.z = dword_7B0C7C->unk0B4.z;
                if (sub_259800(dword_7B0C7C) && !dword_7B0C7C->unkF84)
                    dword_7B0C7C->unkF84 = sub_259830(dword_7B0C7C, &from, &chr->unkB7C);
                if (!sub_259800(dword_7B0C7C) || !dword_7B0C7C->unkF84)
                    dword_7B0C7C->unkF84 = sub_88C60(room, &from, &chr->unkB7C, 1, &dword_7B0C7C->unkF88, (Vec3 *)&dword_7B0C7C->unkF94, 0, 0x2010070, 0, 0);
            }
            prop->flags |= 0x60;
            if (chr->gun[0].prop)
                chr->gun[0].prop->flags |= 0x60;
            if (chr->gun[1].prop)
                chr->gun[1].prop->flags |= 0x60;
            if (chr->unkC14)
                chr->unkC14->flags |= 0x60;
        }
        if (dword_7B0C7C->settings->unk74 == 2) {
            dword_7B0C7C->unkF6C = 0.0f;
            dword_7B0C7C->unkF70 = 0.0f;
        }
    } else {
        Vec3 pos;
        Prop *found;
        dword_7B0C7C->unkF84 = 0;
        found = sub_D0730(&pos, &dir);
        if (found) {
            dword_7B0C7C->unkF88.x = pos.x;
            dword_7B0C7C->unkF88.y = pos.y;
            dword_7B0C7C->unkF88.z = pos.z;
            dword_7B0C7C->unkF78 = found;
            chr->unkB7C.x = dir.x;
            chr->unkB7C.y = dir.y;
            chr->unkB7C.z = dir.z;
        } else {
            dword_7B0C7C->unkF78 = 0;
            chr->unkB7C.x = dword_7B0C7C->unk0C0;
            chr->unkB7C.y = dword_7B0C7C->unk0C4;
            chr->unkB7C.z = dword_7B0C7C->unk0C8;
        }
        if (dword_7B0C7C->unkF5C) {
            Vec3 look, side, up;
            float dx, dy, square;
            dword_7B0C7C->unkF78 = 0;
            look.x = dword_7B0C7C->unk0C0;
            look.y = dword_7B0C7C->unk0C4;
            look.z = dword_7B0C7C->unk0C8;
            dx = 0.0f - turn[0] - dword_7B0C7C->unkF64;
            dy = 0.0f - turn[1] - dword_7B0C7C->unkF68;
            dword_7B0C7C->unkF64 += dx * dword_4E794C * 0.1f;
            dword_7B0C7C->unkF68 += dy * dword_4E794C * 0.1f;
            dword_7B0C7C->unkF6C = dword_7B0C7C->unkF64;
            dword_7B0C7C->unkF70 = dword_7B0C7C->unkF68;
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            side.x = up.y * look.z - up.z * look.y;
            side.y = up.z * look.x - up.x * look.z;
            side.z = up.x * look.y - up.y * look.x;
            square = side.x * side.x + side.y * side.y + side.z * side.z;
            if (square > 1e-7f) {
                float scale = divSqrt(1.0f, square);
                side.x *= scale;
                side.y *= scale;
                side.z *= scale;
            }
            chr->unkB7C.x = (dword_7B0C7C->unkF6C * 0.43f * side.x * -0.8f) + (dword_7B0C7C->unkF70 * 0.77f * up.x * -0.8f) + look.x;
            chr->unkB7C.y = (dword_7B0C7C->unkF6C * 0.43f * side.y * -0.8f) + (dword_7B0C7C->unkF70 * 0.77f * up.y * -0.8f) + look.y;
            chr->unkB7C.z = (dword_7B0C7C->unkF6C * 0.43f * side.z * -0.8f) + (dword_7B0C7C->unkF70 * 0.77f * up.z * -0.8f) + look.z;
        }
        chr->unkB88.x = chr->unkB7C.x * 10.0f + chr->neckPos.x;
        chr->unkB88.y = chr->unkB7C.y * 10.0f + chr->neckHeight + 0.2f;
        chr->unkB88.z = chr->unkB7C.z * 10.0f + chr->neckPos.z;
    }
}

/* the animation of the legs, and which way they point, for a movement of x to the side and y forward */
void sub_25C650(float x, float y, float more)
{
    Prop *prop = dword_7B0C7C->prop;
    Chr *chr = prop->chr;
    Player *player;
    int axis = -1;
    float heading, speed, side, ahead, diff, first, last, frames;

    if (dword_7B0C7C->flags & 0x400) {
        if (chr->unk094 == 1)
            play(prop, 116, 0.0f, 1.5f);
        else if (chr->unk094 == 54)
            play(prop, 273, 0.0f, 1.5f);
        else if ((off_4F9BAC[chr->gun[1].weapon].unk0C & 1) && !modelIsPlaying(prop, 1563))
            sub_5F460(prop, 1563, 0.0f, 1.5f);
        else if (off_4F9BAC[chr->gun[1].weapon].unk0C & 2)
            play(prop, 1546, 0.0f, 1.5f);
        if (sub_59DB0(prop, 1563) || sub_59DB0(prop, 1546) || sub_59DB0(prop, 273) || sub_59DB0(prop, 116))
            dword_7B0C7C->flags &= ~0x400;
        if (!modelIsPlaying(prop, 1563) && !modelIsPlaying(prop, 1546) && !modelIsPlaying(prop, 273) && !modelIsPlaying(prop, 116))
            dword_7B0C7C->flags &= ~0x400;
        return;
    }
    if (dword_7B0C7C->flags & 0x20000) {
        if ((off_4F9BAC[chr->gun[1].weapon].unk0C & 1) && !modelIsPlaying(prop, 52))
            sub_5F460(prop, 52, 0.0f, 1.5f);
        else if (off_4F9BAC[chr->gun[1].weapon].unk0C & 2)
            play(prop, 53, 0.0f, 1.5f);
        if (sub_59DB0(prop, 52) || sub_59DB0(prop, 53))
            dword_7B0C7C->flags &= ~0x20000;
        if (!sub_59DB0(prop, 52) && !sub_59DB0(prop, 53))
            dword_7B0C7C->flags &= ~0x20000;
        return;
    }
    if (dword_7B0C7C->state & 0x31000) {
        play(prop, 37, 0.33f, 1.0f);
        chr->unk094 = 0;
        sub_5C1C0(prop->obj, 1, 0.0f);
        return;
    }
    if (dword_7B0C7C->state & 0xB3180) {
        chr->unk094 = 0;
        sub_5C1C0(prop->obj, 1, 0.0f);
    }
    side = (&dword_7B0C7C->unk070)[dword_7B0C7C->unk11C] * x;
    ahead = (&dword_7B0C7C->unk078)[dword_7B0C7C->unk11C] * y;
    if (sub_59F90(prop, 0x40000))
        speed = 0.0f;
    else
        speed = (float)sqrt(ahead * ahead + side * side);
    if (speed < 0.15f) {
        if (dword_7B0C7C->flags & 0x10)
            play(prop, 46, 0.175f, 1.0f);
        else
            play(prop, 37, 0.175f, 1.0f);
        heading = dword_7B0C7C->yaw;
    } else if (absFloat(x) > absFloat(y)) {
        axis = 2;
        heading = (float)atan((-1.0f / x) * y) * 57.295776f + dword_7B0C7C->yaw;
        if (x > 0.0f) {
            if (dword_7B0C7C->flags & 0x10)
                play(prop, 47, 0.25f, 1.0f);
            else if (speed > dword_49F278[dword_7B0C7C->unk11C])
                play(prop, 38, 0.25f, 1.0f);
            else
                play(prop, 42, 0.25f, 1.0f);
        } else {
            if (dword_7B0C7C->flags & 0x10)
                play(prop, 48, 0.25f, 1.0f);
            else if (speed > dword_49F278[dword_7B0C7C->unk11C])
                play(prop, 39, 0.25f, 1.0f);
            else
                play(prop, 43, 0.25f, 1.0f);
        }
    } else {
        float turn;
        if (x != 0.0f) {
            turn = (float)atan(-(y / x)) * 57.295776f;
            if (x < 0.0f) {
                if (y > 0.0f)
                    turn -= 90.0f;
                else
                    turn += 90.0f;
            } else {
                if (y > 0.0f)
                    turn += 90.0f;
                else
                    turn -= 90.0f;
            }
        } else {
            turn = 0.0f;
        }
        prop->unk0C4 = dword_7B0C7C->yaw + turn;
        heading = dword_7B0C7C->yaw + turn;
        axis = 0;
        if (y > 0.0f) {
            if (dword_7B0C7C->flags & 0x10)
                play(prop, 50, 0.25f, 1.0f);
            else if (speed > dword_49F288[dword_7B0C7C->unk11C])
                play(prop, 41, 0.25f, 1.0f);
            else
                play(prop, 45, 0.25f, 1.0f);
        } else {
            if (dword_7B0C7C->flags & 0x10)
                play(prop, 49, 0.25f, 1.0f);
            else if (speed > dword_49F288[dword_7B0C7C->unk11C])
                play(prop, 40, 0.25f, 1.0f);
            else
                play(prop, 44, 0.25f, 1.0f);
        }
    }
    chr->turnSpeed = speed;
    player = dword_7B0C7C;
    diff = mathAngleDiffDeg(F32(player, 0x100C), heading);
    if (absFloat(diff) < 7.5f)
        prop->unk0C4 = heading;
    else if (diff > 0.0f)
        prop->unk0C4 = F32(player, 0x100C) + 7.5f;
    else
        prop->unk0C4 = F32(player, 0x100C) - 7.5f;
    F32(dword_7B0C7C, 0x100C) = prop->unk0C4;
    if (axis >= 0) {
        float length;
        sub_59B00(prop, &first, &last, &frames, axis);
        length = absFloat(last - first);
        if (length != 0.0f && prop->obj->blend == 0.0f)
            sub_5A070(prop->obj, frames * speed / (dword_4E8CEC * length));
        else
            sub_5A070(prop->obj, 1.0f);
    } else {
        sub_5A070(prop->obj, 1.0f);
    }
}
