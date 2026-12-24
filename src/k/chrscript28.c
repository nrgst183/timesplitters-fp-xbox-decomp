/* 0x2834B0 - 0x28B72F, scripts of characters */
#include "../j/chrscript.h"
#include "model.h"
#include "weapons.h"
#include "chrcalls.h"

void sub_28B5F0(Damage *hit);

/* nothing hurts it */
void sub_28B5F0(Damage *hit)
{
    hit->target->health = 1.0f;
}

void sub_2834B0(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        sub_15B1B0(prop, 1);
        if (chr->flags28 & 0x20000000) {
            prop->flags |= 0x60;
            scriptSetState(chr, 2);
        } else {
            AnimFrame f;
            prop->flags &= ~0x40;
            sub_59320(g_animHeaders[g_animIndex[283]], 0, 0, &f, chr->size);
            F32(prop->obj, 0xF4) = f.pos.y;
            sub_5F460(prop, 283, 0.0f, 0.0f);
            scriptSetState(chr, 1);
        }
        break;
    case 1:
        prop->flags |= 0x20;
        if (sub_15B240(prop) || (chr->fx.flags & 4)) {
            prop->flags |= 0x60;
            scriptSetState(chr, 2);
        }
        break;
    case 2:
        prop->flags &= ~0x60;
        prop->flags |= 0x20;
        if (!modelIsPlaying(prop, 283))
            sub_5F460(prop, 283, 0.333f, chr->turnLimit);
        else
            sub_5A070(prop->obj, chr->turnLimit);
        if (animStateNearEnd(prop->obj, 0.333f)) {
            prop->flags |= 0x60;
            sub_17570(chr, 8);
            sub_9E720(prop, sub_BC210);
        }
        break;
    }
    sub_15D470(prop);
}

/* waits, then plays an animation with a sound */
void sub_2861A0(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        sub_15B1B0(prop, 4);
        if (chr->flags28 & 0x20000000)
            scriptSetState(chr, 2);
        else {
            AnimFrame f;
            sub_59320(g_animHeaders[g_animIndex[227]], 0, 0, &f, chr->size);
            F32(prop->obj, 0xF4) = f.pos.y;
            sub_5F460(prop, 227, 0.0f, 0.0f);
            scriptSetState(chr, 1);
        }
        break;
    case 1:
        if ((chr->flags28 & 0x8400) || sub_15B240(prop)) {
            SoundRequest s;
            sub_45390(&s);
            s.hasPos = 1;
            s.id = 1240;
            s.pos.x = prop->pos.x;
            s.pos.y = prop->pos.y;
            s.pos.z = prop->pos.z;
            sub_45820(&s);
            scriptSetState(chr, 2);
        }
        break;
    case 2:
        sub_5A070(prop->obj, 1.0f);
        if (animStateNearEnd(prop->obj, 0.33f))
            sub_17570(chr, 4);
        break;
    }
}

void sub_28B610(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    if (chr->state == 0) {
        sub_9E720(prop, sub_28B5F0);
        prop->pos.x = -12.73f;
        prop->pos.y = -102.5f;
        prop->pos.z = 62.42f;
        prop->health = 2.0f;
        prop->flags &= ~0x4060;
        sub_5F460(prop, 579, 0.0f, 1.0f);
        scriptSetState(chr, 1);
    }
}
