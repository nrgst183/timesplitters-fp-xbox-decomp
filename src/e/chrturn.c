/* Characters turning on the spot: towards another prop, a point or an angle, at the speed of their state or at once.
   The new heading goes into Prop.unk0C4. The functions return 1 when they are there. */
#include <math.h>
#include "vec.h"
#include "actors.h"
#include "game.h"
#include "level.h"
#include "scenes.h"
#include "chrcalls.h"

static __forceinline float headingTo(Vec3 *to, Vec3 *from)
{
    float a = (float)atan2(to->x - from->x, to->z - from->z) * 57.2957764f;
    if (a < 0.0f)
        a += 360.0f;
    return a;
}

/* towards its target */
void sub_158DB0(Prop *prop, int atOnce)
{
    Chr *chr = prop->chr;
    float diff, step;
    if (!dword_4E7944 || !chr->target)
        return;
    diff = (headingTo(&chr->target->pos, &prop->pos) - prop->heading);
    while (diff <= -180.0f)
        diff += 360.0f;
    while (diff > 180.0f)
        diff -= 360.0f;
    chr->unkAE0 = diff;
    if (atOnce == 1)
        prop->unk0C4 += diff;
    else {
        step = chr->unkB2C * dword_4E794C;
        if ((g_gameFlags & 0x800) && !(dword_7DE45C & 0x2000000) && sub_C6140() && sub_C6140()->unk218 != 27)
            step *= dword_7DE4A4;
        if (absf(chr->unkAE0) >= step) {
            if (chr->unkAE0 > 0.0f)
                prop->unk0C4 += step;
            else
                prop->unk0C4 -= step;
        } else
            prop->unk0C4 = chr->unkAE0 + prop->unk0C4;
    }
    if (prop->unk0C4 > 360.0f)
        prop->unk0C4 -= 360.0f;
    if (prop->unk0C4 < 0.0f)
        prop->unk0C4 += 360.0f;
}

/* towards another prop */
int sub_158F80(Prop *prop, Prop *other, int atOnce)
{
    Chr *chr = prop->chr;
    int done = 0;
    float diff, step;
    if (!dword_4E7944)
        return 0;
    if (other) {
        diff = headingTo(&other->pos, &prop->pos) - prop->heading;
        while (diff <= -180.0f)
            diff += 360.0f;
        while (diff > 180.0f)
            diff -= 360.0f;
        if (atOnce != 1) {
            step = chr->unkB2C * dword_4E794C;
            if ((g_gameFlags & 0x800) && !(dword_7DE45C & 0x2000000) && sub_C6140() && sub_C6140()->unk218 != 27)
                step *= dword_7DE4A4;
        }
        if (atOnce != 1 && absf(diff) >= step) {
            if (diff > 0.0f)
                prop->unk0C4 += step;
            else
                prop->unk0C4 -= step;
        } else {
            prop->unk0C4 += diff;
            done = 1;
        }
        if (prop->unk0C4 > 360.0f)
            prop->unk0C4 -= 360.0f;
        if (prop->unk0C4 < 0.0f)
            prop->unk0C4 += 360.0f;
    }
    return done;
}

/* towards a point */
int sub_159150(Prop *prop, Vec3 *pos, int atOnce)
{
    Chr *chr = prop->chr;
    int done = 0;
    float diff, step;
    if (!dword_4E7944)
        return 0;
    diff = headingTo(pos, &prop->pos) - prop->heading;
    while (diff <= -180.0f)
        diff += 360.0f;
    while (diff > 180.0f)
        diff -= 360.0f;
    if (atOnce != 1) {
        step = chr->unkB2C * dword_4E794C;
        if ((g_gameFlags & 0x800) && !(dword_7DE45C & 0x2000000) && sub_C6140() && sub_C6140()->unk218 != 27)
            step *= dword_7DE4A4;
    }
    if (atOnce != 1 && absf(diff) >= step) {
        if (diff > 0.0f)
            prop->unk0C4 += step;
        else
            prop->unk0C4 -= step;
    } else {
        prop->unk0C4 += diff;
        done = 1;
    }
    if (prop->unk0C4 > 360.0f)
        prop->unk0C4 -= 360.0f;
    if (prop->unk0C4 < 0.0f)
        prop->unk0C4 += 360.0f;
    return done;
}

/* to an angle; 1 when it is within a ten thousandth of a degree */
int sub_159300(Prop *prop, float heading, int atOnce)
{
    Chr *chr = prop->chr;
    float diff = (heading - prop->heading);
    float step;
    while (diff <= -180.0f)
        diff += 360.0f;
    while (diff > 180.0f)
        diff -= 360.0f;
    if (atOnce)
        step = diff;
    else
        step = chr->unkB2C * dword_4E794C;
    if ((g_gameFlags & 0x800) && !(dword_7DE45C & 0x2000000) && sub_C6140() && sub_C6140()->unk218 != 27)
        step *= dword_7DE4A4;
    if (absf(diff) >= step) {
        if (diff > 0.0f)
            prop->unk0C4 += step;
        else
            prop->unk0C4 -= step;
    } else
        prop->unk0C4 = heading;
    if (prop->unk0C4 > 360.0f)
        prop->unk0C4 -= 360.0f;
    if (prop->unk0C4 < 0.0f)
        prop->unk0C4 += 360.0f;
    heading -= prop->unk0C4;
    while (heading <= -180.0f)
        heading += 360.0f;
    while (heading > 180.0f)
        heading -= 360.0f;
    return absf(heading) < 0.0001f;
}
