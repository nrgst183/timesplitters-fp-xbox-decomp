/* 0x27D590 - 0x27FE84: which script or order moves a character in this tick */
#include <string.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "model.h"
#include "physics.h"
#include "weapons.h"
#include "scenes.h"
#include "paths.h"
#include "chrcalls.h"
#include "propcalls.h"
#include "hits.h"

void sub_15DA10(Prop *prop);
void sub_15E450(Prop *prop);
void sub_2603F0(Prop *prop);
void sub_260940(Prop *prop);
void sub_261750(Prop *prop);
void sub_262720(Prop *prop);
void sub_262B20(Prop *prop);
void sub_262C20(Prop *prop);
void sub_262D40(Prop *prop);
void sub_263260(Prop *prop);
void sub_263710(Prop *prop);
void sub_263870(Prop *prop);
void sub_263D00(Prop *prop);
void sub_263E20(Prop *prop);
void sub_2648C0(Prop *prop);
void sub_264A10(Prop *prop);
void sub_2651A0(Prop *prop);
void sub_265820(Prop *prop);
void sub_265960(Prop *prop);
void sub_265CC0(Prop *prop);
void sub_266620(Prop *prop);
void sub_266B10(Prop *prop);
void sub_266DD0(Prop *prop);
void sub_267450(Prop *prop);
void sub_2682A0(Prop *prop);
void sub_269240(Prop *prop);
void sub_26A7A0(Prop *prop);
void sub_26B7A0(Prop *prop);
void sub_26C0E0(Prop *prop);
void sub_26C5E0(Prop *prop);
void sub_26C630(Prop *prop);
void sub_272800(Prop *prop);
void sub_273A20(Prop *prop);
void sub_274690(Prop *prop);
void sub_274BA0(Prop *prop);
void sub_275050(Prop *prop);
void sub_2784D0(Prop *prop);
void sub_27BEC0(Prop *prop);
void sub_27C0C0(Prop *prop);
void sub_27F160(Prop *prop);
void sub_280070(Prop *prop);
void sub_2806B0(Prop *prop);
void sub_280FA0(Prop *prop);
void sub_2816D0(Prop *prop);
void sub_281FE0(Prop *prop);
void sub_282300(Prop *prop);
void sub_2834B0(Prop *prop);
void sub_283730(Prop *prop);
void sub_284A00(Prop *prop);
void sub_2861A0(Prop *prop);
void sub_28B610(Prop *prop);
void sub_28FE30(Prop *boss);
void sub_293730(Prop *prop);
void sub_2998E0(Prop *prop);
void sub_29FE00(Prop *prop);
void sub_29FF40(Prop *prop);
void sub_2A0500(Prop *prop);
void sub_2A1F30(Prop *prop);
void sub_2AEFD0(Prop *prop);
void sub_2B1120(Prop *prop);
void sub_2B11B0(Prop *prop);
void sub_2B18E0(Prop *prop);
void sub_2B1A90(Prop *prop);
void sub_2B1E90(Prop *prop);
void sub_2B2050(Prop *prop);
void sub_2B2750(Prop *prop);
void sub_2B4060(Prop *prop);
void sub_2B4260(Prop *prop);
void sub_2B4510(Prop *prop);
void sub_2B4C70(Prop *prop);
void sub_2B55D0(Prop *prop);
void sub_2B5B90(Prop *prop);
void sub_2B6170(Prop *prop);
void sub_2B66A0(Prop *prop);
void sub_2B68B0(Prop *prop);
void sub_2B7CC0(Prop *prop);
void sub_2B7F30(Prop *prop);
void sub_2B8BD0(Prop *prop);
void sub_2B9990(Prop *prop);
void sub_2B9E90(Prop *prop);
void sub_2BA300(Prop *prop);
void sub_37B720(Prop *prop);

/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

/* the script of a character in story mode, by its flag */
static void sub_27D590(Prop *prop)
{
    Chr *chr = prop->chr;
    switch ((unsigned __int64)chr->flags10) {
    case 0x2000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2784D0(prop);
        if (prop->obj)
            sub_15F0D0(prop);
        break;
    case 0x4000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_29FF40(prop);
        break;
    case 0x8000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2A0500(prop);
        break;
    case 0x10000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_2A1F30(prop);
        break;
    case 0x20000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_2A29B0(prop);
        break;
    case 0x40000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_2A4120(prop);
        break;
    case 0x80000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2682A0(prop);
        break;
    case 0x100000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2B9990(prop);
        sub_15F0D0(prop);
        break;
    case 0x200000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2B9E90(prop);
        break;
    case 0x400000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_262B20(prop);
        break;
    case 0x800000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_262720(prop);
        break;
    case 0x1000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_26EFC0(prop);
        break;
    case 0x2000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_267450(prop);
        break;
    case 0x4000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_26C5E0(prop);
        break;
    case 0x8000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_26C630(prop);
        break;
    case 0x20000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_261750(prop);
        break;
    case 0x40000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2BA300(prop);
        break;
    case 0x80000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_26A7A0(prop);
        break;
    case 0x100000000:
        if (sub_D6DD0(chr->type48)) {
            strncpy(chr->nameText, "", sizeof(chr->nameText));
            sub_15F0D0(prop);
            sub_2861A0(prop);
        } else if (sub_D6D00(chr->type48)) {
            strncpy(chr->nameText, "", sizeof(chr->nameText));
            sub_15F0D0(prop);
            sub_2834B0(prop);
        } else {
            strncpy(chr->nameText, "", sizeof(chr->nameText));
            sub_15F0D0(prop);
            sub_2648C0(prop);
        }
        break;
    case 0x200000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_263D00(prop);
        break;
    case 0x400000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_262D40(prop);
        break;
    case 0x800000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_263260(prop);
        break;
    case 0x1000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_263710(prop);
        break;
    case 0x2000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_263870(prop);
        break;
    case 0x4000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_2806B0(prop);
        break;
    case 0x8000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_280FA0(prop);
        break;
    case 0x10000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2816D0(prop);
        break;
    case 0x20000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_281FE0(prop);
        break;
    case 0x40000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_282300(prop);
        break;
    case 0x80000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_262C20(prop);
        break;
    case 0x100000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_284A00(prop);
        break;
    case 0x200000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_37B720(prop);
        sub_15AF30(prop);
        break;
    case 0x400000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_26B7A0(prop);
        break;
    case 0x800000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_264A10(prop);
        break;
    case 0x1000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2651A0(prop);
        break;
    case 0x2000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_29FE00(prop);
        break;
    case 0x4000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_28FE30(prop);
        break;
    case 0x8000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_293730(prop);
        break;
    case 0x10000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_2998E0(prop);
        break;
    case 0x20000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_28B610(prop);
        break;
    case 0x40000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_265CC0(prop);
        break;
    case 0x200000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_263E20(prop);
        sub_15AF30(prop);
        break;
    case 0x400000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_2603F0(prop);
        break;
    default:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        break;
    }
}

/* the same in the other modes */
static void sub_27DF60(Prop *prop)
{
    Chr *chr = prop->chr;
    switch ((unsigned __int64)chr->flags18) {
    case 0x2000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_2B5B90(prop);
        break;
    case 0x4000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2B6170(prop);
        sub_15F0D0(prop);
        break;
    case 0x8000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2B1E90(prop);
        break;
    case 0x10000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2B2050(prop);
        break;
    case 0x20000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_2B66A0(prop);
        sub_1594E0(prop);
        break;
    case 0x40000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_2B55D0(prop);
        sub_1594E0(prop);
        break;
    case 0x100000:
        sub_15F0D0(prop);
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_273A20(prop);
        break;
    case 0x200000:
        sub_15F0D0(prop);
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_272800(prop);
        break;
    case 0x400000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_2B1120(prop);
        sub_1594E0(prop);
        break;
    case 0x800000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_2B11B0(prop);
        sub_1594E0(prop);
        break;
    case 0x1000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2B2750(prop);
        break;
    case 0x2000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_274BA0(prop);
        break;
    case 0x4000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_275050(prop);
        break;
    case 0x8000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_274690(prop);
        break;
    case 0x10000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_2B68B0(prop);
        break;
    case 0x4000000000000000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_2B4060(prop);
        break;
    default:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        break;
    }
}

static __forceinline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline float sqrtApprox(float x)
{
    int bits = (*(int *)&x >> 1) + 0x1FC00000;
    return *(float *)&bits;
}

/* something with a body runs into a character: it is pushed aside when there is room, otherwise hurt by the mass and the speed.
   NONMATCHING: seven instructions: the original loads prop again in each of the two branches behind sub_C5A50 and clears stuck only
   in the first; ours does both in front of the branch.
   difftest INCOMPLETE x3 (17 to 22 runs the same, none different, 18 to 38% executed) */
void sub_27EA10(Prop *prop, Prop *other, float speed, float along, Vec3 *normal, Contact *contact, float depth)
{
    Chr *chr = prop->chr;
    int flags = bodyGetFlags(other->body);
    float fast = absFloat(speed);
    int stuck, lying;
    if (chr->type48 == 66)
        return;
    if (chr->def && sub_2776F0(chr->def) && !(flags & 0x2000))
        return;
    if (sub_3520B0(&chr->ragdoll))
        return;
    if (chr->flags24 & 8)
        return;
    if (sub_174E0(chr, 1))
        return;
    if (chr->flagsAA8 & 1)
        return;
    if (!(flags & 0x2800))
        return;
    if (sub_1679A0(other->body))
        return;
    stuck = ((flags & 0x2000) && 0.0f - dword_53A3C8[chr->type48].unk24 > depth) || (flags & 0x80000);
    lying = modelIsPlaying(prop, 146) || modelIsPlaying(prop, 149) || modelIsPlaying(prop, 147) || modelIsPlaying(prop, 150)
        || modelIsPlaying(prop, 148) || modelIsPlaying(prop, 151);
    if (!stuck && (flags & 0x2000)) {
        Vec3 back, to;
        int hits[11];
        int shown, found;
        back.x = normal->x * (0.0f - depth);
        back.y = normal->y * (0.0f - depth);
        back.z = normal->z * (0.0f - depth);
        to.x = prop->pos.x + back.x;
        to.y = prop->pos.y + back.y;
        to.z = prop->pos.z + back.z;
        shown = other->flags & 0x60;
        other->flags &= ~shown;
        found = sub_C5A50(chr->index, &prop->pos, &to, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, hits, 1, 0);
        other->flags |= shown;
        stuck = 0;
        if (!(found & 0xE)) {
            prop->pos.x = to.x;
            prop->pos.y = to.y;
            prop->pos.z = to.z;
        } else
            stuck = 1;
    }
    if (!stuck && lying)
        return;
    if (along > 0.0f) {
        Damage hit;
        float amount;
        if (sub_277FE0() == chr)
            amount = 0.1f;
        else {
            float v = absFloat(fast);
            float m = sqrtApprox(bodyMass(other->body)) * v;
            amount = (flags & 0x2000 ? 0.015f : 0.0075f) * m + 0.1f;
        }
        sub_B91F0(&hit);
        if (other->kind == 0x400000)
            sub_179F70(other, &hit.weapon);
        else if (byte_7DE455 == 10 && (bodyGetFlags(other->body) & 0x1000000))
            hit.weapon = g_players[0].prop;
        else
            hit.weapon = 0;
        hit.unk48 = 0;
        hit.unk24 = 0;
        hit.attacker = other;
        hit.target = prop;
        hit.position = &contact->pos;
        hit.direction = normal;
        hit.type = flags & 0x2000 ? 36 : 0;
        hit.unk34 = fast;
        hit.unk4C = 0.85f;
        hit.unk50 = 4.0f;
        hit.amount = amount;
        if (!(amount < 10.0f))
            hit.amount = 10.0f;
        if (stuck)
            sub_BABA0(&hit);
        else
            sub_BB6C0(&hit);
    }
}

/* unarmed, and nothing to shoot with (guess) */
static int sub_27F100(Prop *prop)
{
    Chr *chr = prop->chr;
    if (dword_79094C == 100 && chr->unk094 == 54 && !chr->unk044 && !sub_27D510(chr))
        return 1;
    if (!chr->unk094 && !chr->unk044 && !chr->gun[1].prop && !sub_27D510(chr))
        return 1;
    return 0;
}

/* attacks without a weapon: goes to the target and hits it */
static void sub_27E4E0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 0);
    int node;
    chr->unkAD0 = chr->unkB14;
    sub_15B1B0(prop, 1);
    if (byte_7DE455 != 10 && chr->index == dword_7A3500 && !sub_2B2390()) {
        sub_17570(chr, 0x40000);
        return;
    }
    node = chr->target->chr->node;
    if (chr->unkAF4 < 2.25f && seen) {
        int kind = sub_350D40(chr);
        chr->flags28 |= 0x800;
        sub_158DB0(prop, 0);
        if (kind & 0xC0) {
            if (!modelIsPlaying(prop, 281))
                sub_5F460(prop, 281, 0.33f, 1.0f);
        } else {
            if (!modelIsPlaying(prop, 116))
                sub_5F460(prop, 116, 0.33f, 1.0f);
        }
    } else {
        chr->flags28 &= ~0x800;
        if (byte_7DE455 == 10) {
            if (!modelIsPlaying(prop, 42))
                sub_5F460(prop, 42, 0.33f, 1.0f);
        } else
            sub_1594E0(prop);
    }
    if (modelIsPlaying(prop, 116) || modelIsPlaying(prop, 281))
        sub_160F80(prop, 1, 0);
    if (chr->target && sub_15D500(prop, node)) {
        chr->unk030.x = chr->target->pos.x;
        chr->unk030.y = chr->target->pos.y;
        chr->unk030.z = chr->target->pos.z;
    }
    if (chr->target && (chr->target->chr->flags24 & 8)) {
        sub_17570(chr, 0x10);
        return;
    }
    if (chr->unkB30 > 0.3f && (chr->flags28 & 1)) {
        chr->flagsAB8 = 4;
        sub_17570(chr, 32);
    }
}

/* the orders that all characters know, by the lowest thirteen flags */
static void sub_27F8E0(Prop *prop)
{
    Chr *chr = prop->chr;
    switch ((unsigned __int64)chrFlags(chr)) {
    case 0x1:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_27F160(prop);
        break;
    case 0x2:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_B2D20(prop);
        if (byte_7DE455 == 10) {
            sub_15F8C0(prop);
        } else {
            sub_2B4C70(prop);
        }
        break;
    case 0x20:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_27BEC0(prop);
        sub_1594E0(prop);
        break;
    case 0x4:
        sub_15F0D0(prop);
        if (!chr->target) {
            sub_17570(chr, 0x10);
            return;
        }
        if (!sub_27F100(prop)) {
            if (chr->target && chr->target->kind != 8) {
                strncpy(chr->nameText, "", sizeof(chr->nameText));
                sub_15CD00(prop);
                sub_1594E0(prop);
                sub_267790(prop);
            } else if (byte_7DE455 == 10) {
                if (sub_D6DD0(chr->unk04A)) {
                    if (dword_79094C == 100 && !chr->unk094 && !chr->gun[1].prop && !sub_27D510(chr)) {
                        strncpy(chr->nameText, "", sizeof(chr->nameText));
                        sub_15CD00(prop);
                        sub_27E4E0(prop);
                    } else {
                        strncpy(chr->nameText, "", sizeof(chr->nameText));
                        sub_283730(prop);
                    }
                } else if (sub_D6EC0(chr->unk04A)) {
                    strncpy(chr->nameText, "", sizeof(chr->nameText));
                    sub_260940(prop);
                } else if (sub_D6D00(chr->unk04A)) {
                    strncpy(chr->nameText, "", sizeof(chr->nameText));
                    sub_15CD00(prop);
                    sub_280070(prop);
                } else if (chr->unk04A == 81) {
                    strncpy(chr->nameText, "", sizeof(chr->nameText));
                    sub_265960(prop);
                } else {
                    strncpy(chr->nameText, "", sizeof(chr->nameText));
                    sub_2AEFD0(prop);
                }
            } else {
                strncpy(chr->nameText, "", sizeof(chr->nameText));
                sub_15CD00(prop);
                sub_2B7F30(prop);
            }
        } else {
            strncpy(chr->nameText, "", sizeof(chr->nameText));
            sub_15CD00(prop);
            sub_27E4E0(prop);
        }
        break;
    case 0x8:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        if (byte_7DE455 == 10) {
            sub_266DD0(prop);
        } else {
            sub_15CD00(prop);
            sub_2B7CC0(prop);
            sub_1594E0(prop);
        }
        break;
    case 0x10:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        if (byte_7DE455 == 10) {
            sub_15DA10(prop);
        } else {
            sub_2B7750(prop);
        }
        sub_1594E0(prop);
        break;
    case 0x40:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_27C0C0(prop);
        sub_1594E0(prop);
        break;
    case 0x80:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        if (byte_7DE455 == 10) {
            sub_266620(prop);
            sub_1594E0(prop);
        } else {
            sub_2B8BD0(prop);
        }
        break;
    case 0x100:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        if (byte_7DE455 == 10) {
            sub_269240(prop);
        } else {
            sub_2B18E0(prop);
        }
        break;
    case 0x200:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        if (byte_7DE455 == 10) {
            sub_26C0E0(prop);
        } else {
            sub_2B1A90(prop);
        }
        break;
    case 0x400:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        sub_15E450(prop);
        break;
    case 0x800:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        if (byte_7DE455 == 10) {
            sub_266B10(prop);
        } else {
            sub_2B4260(prop);
            sub_1594E0(prop);
        }
        break;
    case 0x1000:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        sub_15F0D0(prop);
        sub_15CD00(prop);
        if (byte_7DE455 == 10) {
            sub_265820(prop);
        } else {
            sub_2B4510(prop);
        }
        break;
    default:
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        break;
    }
}

/* one tick of a character that is not a player: the script or the order that its flags ask for */
void sub_27FE30(Prop *prop)
{
    Chr *chr = prop->chr;
    if (chrFlags(chr) & 0x1FFF)
        sub_27F8E0(prop);
    else if (byte_7DE455 == 10)
        sub_27D590(prop);
    else
        sub_27DF60(prop);
}
