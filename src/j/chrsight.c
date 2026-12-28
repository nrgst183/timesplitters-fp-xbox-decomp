/* 0x25FB70: which characters see each other */
#include "j.h"
#include "level.h"
#include "actors.h"
#include "game.h"
#include "maths.h"
#include "model.h"
#include "rooms.h"
#include "scenes.h"
#include "drawcalls.h"
#include "chrFlags.h"



static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* the tick at which b was last looked for by a */
static __inline int lastLook(int a, int b)
{
    return sub_15BD00(a, b)->checked;
}

#define CHR_FLAGS(chr) (byte_7DE455 == 10 ? (chr)->flags10 : (chr)->flags18)

/* a character of the computer that some things do not hide (guess) */
#define SEEN_THROUGH(c) ((c).index >= g_numPlayers && (sub_174E0(&(c), 0x2000000) || (sub_D6D00((c).type48) && ((c).unk094 == 0 || (c).unk094 == 54))))

/* while a character looks for others its own prop does not stop the look (a guess) */
static __inline void hideFromLook(Prop *prop)
{
    prop->flags &= ~0x60;
}

/* one character each tick looks for one other: for its target, for a player, or for the one it has not looked for longest */
/* FORM UNCERTAIN, a named exception of the maintainer against the general rule (docs/STANDARDS.md), no precedent: in the second look unkADC = 0 stands in both last cases, and the last case holds nothing else. Shown: the original keeps a 0 in ebx from 0x26023D on and stores it once, at 0x26031F, where all ways meet.
   In the texts tried our compiler keeps it only when the store is written twice, and joins the two; a value nobody reads in its place does not do it. That it was written twice is a guess: the first look has the like, the same call in both arms (0x2601B3, 0x2601CC),
   and sub_2B0B80 clears the field at two places (0x2B0C25, 0x2B1061).
   At 0x2600DC the address of the other character is still in ebx behind the call of sub_174E0, behind sub_D6D00 g_chrs is read again: the body of the first is known here (chrFlags.h) */
void sub_25FB70(void)
{
    Chr *chr = &g_chrs[dword_7A3500];
    Prop *hit = 0;
    int kept = 0;
    int oldest = 0xFFFFFFF;
    int other = -1;
    int i, start;
    Vec3 eye, to, dir;
    Mtx m;

    if (g_gameFlags & 0x200)
        return;
    if (chr->prop) {
        if ((chr->target && chr->target->kind == 8) || (chr->target && (chr->flags2C & 0x200)) || (chr->flags10 & 0x1082000)) {
            other = 0;
            if (byte_7DE455 == 10 && g_numPlayers == 1) {
                Chr *friend = sub_277FE0();
                if (friend && friend->index != dword_7A3500) {
                    if (sub_12FC0(0, dword_7A3500) > sub_12FC0(friend->index, dword_7A3500))
                        other = friend->index;
                }
            } else if (g_chrs[0].team == g_chrs[1].team && dword_7A3500 != 1 && g_chrs[1].flags10) {
                if (sub_12FC0(0, dword_7A3500) > sub_12FC0(1, dword_7A3500))
                    other = 1;
            }
        }
        if (chr->target && chr->target->kind == 8) {
            if (chr->target->chr->index >= g_numPlayers && chr->target != chr->prop)
                other = chr->target->chr->index;
        } else if (chr->target) {
            if (chr->flags2C & 0x200) {
                kept = 1;
                chr->flags2C &= ~0x200;
            } else {
                other = -1;
            }
        }
        if (other != -1) {
            int limit;
            if (byte_7DE455 == 10 && g_numPlayers == 1 && sub_277FE0())
                limit = dword_74C37C * 3;
            else
                limit = dword_74C37C * 2;
            if (dword_7DE318 - lastLook(other, dword_7A3500) < limit) {
                for (i = 0; i < dword_74C37C; i++) {
                    Chr *c = dword_7A3580[i];
                    if (c->index != dword_7A3500 && lastLook(c->index, dword_7A3500) < oldest) {
                        oldest = lastLook(c->index, dword_7A3500);
                        other = c->index;
                    }
                }
            }
        }

        if (chr->prop) {
            if (sub_59F90(chr->prop, 0x180000000082) && !(chr->flags10 & 0x60000)) {
                eye.x = chr->prop->pos.x;
                if (absFloat(chr->neckPos.y - chr->prop->pos.y) < 0.25f)
                    eye.y = chr->prop->centre.y + chr->prop->pos.y;
                else
                    eye.y = chr->neckPos.y;
                eye.z = chr->prop->pos.z;
            } else if (chr->prop->unk032 == 2) {
                eye.x = chr->neckPos.x;
                eye.y = chr->neckPos.y;
                eye.z = chr->neckPos.z;
            } else {
                int part = (chr->prop->flags & 0x200000) ? chr->prop->obj->bones->part[3] : 0;
                sub_A14B0(&m, chr->prop, 1, 0);
                eye.x = chr->prop->obj->mtx[part * 16 + 12];
                eye.y = chr->prop->obj->mtx[part * 16 + 13];
                eye.z = chr->prop->obj->mtx[part * 16 + 14];
                matTransformPoint(&m, &eye);
            }
        }

        if (other != -1 && other != dword_7A3500) {
            Prop *them = g_chrs[other].prop;
            int flags = chr->prop->flags;
            hideFromLook(chr->prop);
            if (sub_59F90(them, 0x180000000082) && !(g_chrs[other].flags10 & 0x60000)) {
                to.x = them->pos.x;
                to.y = them->chr->neckPos.y;
                to.z = them->pos.z;
            } else if (them->unk032 == 2) {
                to.x = them->chr->neckPos.x;
                to.y = them->chr->neckPos.y;
                to.z = them->chr->neckPos.z;
            } else {
                int part = (them->flags & 0x200000) ? them->obj->bones->part[3] : 0;
                sub_A14B0(&m, them, 1, 0);
                to.x = them->obj->mtx[part * 16 + 12];
                to.y = them->obj->mtx[part * 16 + 13];
                to.z = them->obj->mtx[part * 16 + 14];
                matTransformPoint(&m, &to);
            }
            dir.x = to.x - eye.x;
            dir.y = to.y - eye.y;
            dir.z = to.z - eye.z;
            if (chr->prop->roomNum) {
                int mode = 1;
                if (SEEN_THROUGH(*chr) || SEEN_THROUGH(g_chrs[other]))
                    mode = 0x41;
                hit = sub_88C60(chr->prop->roomNum, &eye, &dir, 0, 0, 0, 0, 0x2410270, mode, 0);
            }
            if (hit == them) {
                sub_15BD30(dword_7A3500, other, 1, (int)&dir);
                if (them == chr->target)
                    chr->unkADC = 1;
            } else {
                if (hit && hit->kind == 8) {
                    sub_15BD30(dword_7A3500, hit->chr->index, 1, (int)&dir);
                    sub_15BD30(dword_7A3500, other, 0, (int)&dir);
                    if (them == chr->target)
                        chr->unkADC = 0;
                } else {
                    sub_15BD30(dword_7A3500, other, 0, (int)&dir);
                    if (them == chr->target)
                        chr->unkADC = 0;
                }
            }
            chr->prop->flags = flags;
        } else if (chr->target && other != dword_7A3500 && !kept) {
            int flags = chr->prop->flags;
            hideFromLook(chr->prop);
            to.x = chr->unkB88.x;
            to.y = chr->unkB88.y;
            to.z = chr->unkB88.z;
            dir.x = to.x - eye.x;
            dir.y = to.y - eye.y;
            dir.z = to.z - eye.z;
            if (sub_17510(chr, 0x8000) || sub_174E0(chr, 0x100))
                hit = sub_88C60(chr->prop->roomNum, &eye, &dir, 0, 0, 0, 0, 0x2410270, 1, 0);
            else
                hit = sub_88C60(chr->prop->roomNum, &eye, &dir, 0, 0, 0, 0, 0x2410070, 1, 0);
            chr->flags2C |= 0x200;
            if (hit == chr->target) {
                chr->unkADC = 1;
            } else if (hit && hit->kind == 8) {
                sub_15BD30(dword_7A3500, hit->chr->index, 1, (int)&dir);
                chr->unkADC = 0;
            } else {
                chr->unkADC = 0;
            }
            chr->prop->flags = flags;
        }
    }

    start = dword_7A3500;
    do {
        dword_7A3500++;
        if (dword_7A3500 >= dword_7A2958 + g_numPlayers)
            dword_7A3500 = g_numPlayers;
        if (start == dword_7A3500)
            break;
    } while ((g_chrs[dword_7A3500].flags10 & 0x4000000) || !CHR_FLAGS(&g_chrs[dword_7A3500]));
}
