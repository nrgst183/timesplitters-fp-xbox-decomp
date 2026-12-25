/* 0x280070 - 0x281F17, scripts of characters that fight in story mode; which ones is not known */
#include "k.h"
#include "weapons.h"
#include "effects.h"
#include "cpu.h"
#include "rooms.h"
#include "../j/chrscript.h"
#include "scenes.h"
#include "level.h"
#include "hits.h"
#include "animcalls.h"
#include "propcalls.h"
#include "chrcalls.h"
#include "worldcalls.h"

extern Emitter *dword_78B1F0[4];        /* of the character of sub_2816D0 */

int  sub_1B66B0(int item);
void sub_BC4D0(Damage *hit);

static __forceinline void normalize(Vec3 *v)
{
    float len = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (len > 1e-7f) {
        float scale = divSqrt(1.0f, len);
        v->x = scale * v->x;
        v->y = scale * v->y;
        v->z = scale * v->z;
    }
}

/* each component from -1 to 1 */
static __forceinline void randomVec(Vec3 *v)
{
    v->x = (randomFloat() - 0.5f) * 2.0f;
    v->y = (randomFloat() - 0.5f) * 2.0f;
    v->z = (randomFloat() - 0.5f) * 2.0f;
}

static __forceinline float chrReach(Chr *chr)
{
    return sub_D6C90(chr->unk04A) ? 1.0f : 2.0f;
}

/* script: beside its target */
void sub_280070(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    if (!chr->target)
        return;
    if (chr->target->kind != 8) {
        sub_267790(prop);
        return;
    }
    chr->unk030.x = chr->target->pos.x;
    chr->unk030.y = chr->target->pos.y;
    chr->unk030.z = chr->target->pos.z;
    if (chr->target->chr->node != chr->unk684)
        SCRIPT_GO_TO(chr, chr->target->chr->node);
    switch (chr->state) {
    case 0:
        if (dword_79094C == 100)
            chr->unk094 = sub_1B66B0(chr->unk094);
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
        chr->unk9E0 = randomFloat() + 1.0f;
        if (!chr->gun[1].prop && !chr->gun[0].prop)
            scriptSetState(chr, 1);
        else if (chr->unk094 == 54)
            scriptSetState(chr, 3);
        else
            scriptSetState(chr, 2);
        break;
    case 1:
        if (chr->unkAF4 > chrReach(chr) * chrReach(chr))
            sub_27FE90(prop);
        else {
            int striking = modelIsPlaying(prop, 278) || modelIsPlaying(prop, 279) || modelIsPlaying(prop, 281) || modelIsPlaying(prop, 280);
            if (sub_59DD0(prop->obj)) {
                if (chr->target->obj->mtx[13] - prop->obj->mtx[13] > 1.0f)
                    sub_5F460(prop, 280, 0.333f, 1.0f);
                else {
                    float r = randomFloat();
                    if (r < 0.33f)
                        sub_5F460(prop, 278, 0.333f, 1.0f);
                    else if (r < 0.66f)
                        sub_5F460(prop, 279, 0.333f, 1.0f);
                    else
                        sub_5F460(prop, 281, 0.333f, 1.0f);
                }
            }
            if (striking) {
                AnimSlot *slot;
                if (modelIsPlaying(prop, 279))
                    sub_160F80(prop, 1, 0);
                else
                    sub_160F80(prop, 0, 0);
                slot = modelGetAnimSlot(prop);
                if (!(slot->flags & 8) && sub_61570(prop, 0x20)) {
                    sub_217B0((syncRand() & 1) + 3377, &prop->pos);
                    slot->flags |= 8;
                }
            }
        }
        break;
    case 2:
        if (!chr->gun[1].prop && !chr->gun[0].prop)
            scriptSetState(chr, 0);
        else if (!modelIsPlaying(prop, 291) && !modelIsPlaying(prop, 292))
            sub_5F460(prop, 291, 0.333f, chr->turnLimit);
        else if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, 292, 0.0f, 1.0f);
            chr->flags2C |= 0x400;
        }
        break;
    case 3:
        if (chr->unkAF4 > chrReach(chr) * chrReach(chr)) {
            if (!modelIsPlaying(prop, 294))
                sub_5F460(prop, 294, 0.333f, chr->turnLimit);
        } else if (!modelIsPlaying(prop, 293))
            sub_5F460(prop, 293, 0.333f, chr->turnLimit);
        else if (sub_59DD0(prop->obj))
            sub_5F460(prop, 293, 0.0f, chr->turnLimit);
        if (modelIsPlaying(prop, 293))
            sub_160F80(prop, 1, 1);
        break;
    }
    sub_15D470(prop);
    if (chrIsGone(chr)) {
        if (chr->unk094 && chr->unk094 != 54) {
            chr->unk030.x = prop->pos.x;
            chr->unk030.y = prop->pos.y;
            chr->unk030.z = prop->pos.z;
        }
    }
    if (chr->flags28 & 1) {
        sub_17570(chr, 16);
        return;
    }
    if (scriptTargetGone(chr)) {
        sub_17570(chr, 16);
        return;
    }
    if (!seen) {
        if (chr->unkB30 > 1.0f && chr->unkAF4 > 4.0f) {
            sub_17570(chr, 16);
            return;
        }
    } else
        chr->unkB30 = 0.0f;
}

/* script: aims at its target and fires a beam that breaks what it hits */
void sub_2806B0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    chr->unk030.x = prop->pos.x;
    chr->unk030.y = prop->pos.y;
    chr->unk030.z = prop->pos.z;
    sub_158DB0(prop, 0);
    switch (chr->state) {
    case 0:
        if (chr->def)
            sub_11D990((char *)prop, chr->def->target, 0);
        scriptSetState(chr, 1);
        scriptWait(chr, 0.05f);
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
        break;
    case 1:
        if (seen) {
            if (!modelIsPlaying(prop, 275))
                sub_5F460(prop, 275, 0.33f, 1.0f);
            if (chr->unkB30 > chr->unk9E0) {
                scriptSetState(chr, 2);
                scriptWait(chr, 0.075f);
            }
        } else if (!modelIsPlaying(prop, 274))
            sub_5F460(prop, 274, 0.33f, 1.0f);
        break;
    case 2:
        if (!modelIsPlaying(prop, 289))
            sub_5F460(prop, 289, 0.33f, 1.5f);
        else if (sub_59DD0(prop->obj) && chr->unkB30 > chr->unk9E0) {
            if (seen)
                scriptSetState(chr, 3);
            else
                scriptSetState(chr, 0);
        }
        break;
    case 3:
        if (!modelIsPlaying(prop, 290)) {
            sub_5F460(prop, 290, 0.33f, 1.0f);
            chr->campPos.x = chr->unkB88.x;
            chr->campPos.y = chr->unkB88.y;
            chr->campPos.z = chr->unkB88.z;
        } else if (sub_59DD0(prop->obj))
            scriptSetState(chr, 0);
        else if (modelGetAnimProgress(prop) > 0.8f) {
            float matrix[16];
            Vec3 from, dir, hitPos, end;
            Prop *hit;
            int i;
            sub_217B0(1375, &prop->pos);
            sub_1534E0(matrix, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
            from.x = prop->obj->mtx[prop->obj->bones->hand[1] * 16 + 12];
            from.y = prop->obj->mtx[prop->obj->bones->hand[1] * 16 + 13];
            from.z = prop->obj->mtx[prop->obj->bones->hand[1] * 16 + 14];
            matTransformPoint(matrix, &from);
            dir.x = chr->campPos.x - from.x;
            dir.y = chr->campPos.y - from.y;
            dir.z = chr->campPos.z - from.z;
            normalize(&dir);
            from.x += dir.x * 0.1f;
            from.y += dir.y * 0.1f;
            from.z += dir.z * 0.1f;
            dir.x *= 30.0f;
            dir.y *= 30.0f;
            dir.z *= 30.0f;
            hit = sub_88C60(prop->roomNum, &from, &dir, 0, &hitPos, 0, 0, 0x10000, 0, 0);
            from.x -= dir.x * 0.0033333334f;
            from.y -= dir.y * 0.0033333334f;
            from.z -= dir.z * 0.0033333334f;
            if (hit && hit != prop) {
                Damage shot;
                Vec3 way;
                way.x = dir.x;
                way.y = dir.y;
                way.z = dir.z;
                normalize(&way);
                end.x = hitPos.x;
                end.y = hitPos.y;
                end.z = hitPos.z;
                for (i = 0; i < 4; i++) {
                    Vec3 spark;
                    randomVec(&spark);
                    normalize(&spark);
                    spark.x = spark.x * 0.5f + hitPos.x;
                    spark.y = spark.y * 0.5f + hitPos.y;
                    spark.z = spark.z * 0.5f + hitPos.z;
                    sub_12B840(&hitPos, &spark, (1.0f / dword_4E8CEC) * 3.0f);
                    casingSetScale(0.4f);
                }
                sub_B91F0(&shot);
                shot.unk14 = 26;
                shot.type = 26;
                shot.target = hit;
                shot.unk0C = prop;
                shot.attacker = prop;
                shot.weapon = prop;
                shot.unk10 = chr;
                shot.amount = 0.15f;
                shot.position = &hitPos;
                shot.direction = &way;
                sub_BB6C0(&shot);
            } else {
                end.x = dir.x + from.x;
                end.y = dir.y + from.y;
                end.z = dir.z + from.z;
            }
            for (i = 0; i < 10; i++) {
                sub_12B840(&from, &end, (1.0f / dword_4E8CEC) * 3.0f);
                casingSetScale(0.4f);
            }
        }
        break;
    }
    if (scriptTargetGone(chr))
        sub_17570(chr, 16);
}

/* script: runs at its target and strikes; whoever it runs into is hurt */
void sub_280FA0(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    chr->unk030.x = prop->pos.x;
    chr->unk030.y = prop->pos.y;
    chr->unk030.z = prop->pos.z;
    chr->target = sub_15A540(prop, g_players[0].prop, 0);
    if ((modelIsPlaying(prop, 295) || modelIsPlaying(prop, 302)) && chr->moveHitChr && chr->lastChrHit < g_numPlayers) {
        Damage hit;
        sub_B91F0(&hit);
        hit.target = g_chrs[chr->lastChrHit].prop;
        hit.weapon = prop;
        hit.attacker = prop;
        hit.amount = 0.5f;
        hit.unk14 = 0;
        hit.type = 0;
        sub_BB6C0(&hit);
    }
    switch (chr->state) {
    case 0:
        dword_53A3C8[chr->type48].unk24 = chr->size * 0.7f;
        dword_53A3C8[chr->type48].unk28 = chr->size * 1.4f;
        scriptSetState(chr, 1);
        sub_9E720(prop, sub_BC4D0);
        scriptWait(chr, 0.3f);
        sub_158DB0(prop, 0);
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);
        dword_7B0C7C->target = prop;
        break;
    case 1:
        sub_158DB0(prop, 0);
        if (!modelIsPlaying(prop, 300))
            sub_5F460(prop, 300, 0.33f, 1.1f);
        if (chr->unkAF4 < 12.25f) {
            scriptSetState(chr, 2);
            scriptWait(chr, 0.5f);
        } else if ((sub_59DD0(prop->obj) && randomFloat() < 0.25f) || chr->unkB30 > chr->unk9E0) {
            if (randomFloat() > 0.5f)
                scriptSetState(chr, 3);
            else
                scriptSetState(chr, 2);
        }
        break;
    case 2:
        sub_158DB0(prop, 0);
        if ((sub_59DB0(prop, 297) || sub_59DB0(prop, 296) || sub_59DB0(prop, 295)) && randomFloat() > 0.5f) {
            scriptWait(chr, 0.25f);
            scriptSetState(chr, 1);
            break;
        }
        if (sub_59DD0(prop->obj)) {
            float r;
            if (chr->moveHitChr) {
                scriptWait(chr, 0.2f);
                scriptSetState(chr, 3);
                break;
            }
            r = randomFloat();
            if (r < 0.33f)
                sub_5F460(prop, 297, 0.333f, 1.3f);
            else if (r < 0.66f)
                sub_5F460(prop, 296, 0.333f, 1.3f);
            else
                sub_5F460(prop, 295, 0.333f, 1.3f);
        }
        if (modelIsPlaying(prop, 297))
            sub_160F80(prop, 1, 0);
        else if (modelIsPlaying(prop, 296))
            sub_160F80(prop, 0, 0);
        break;
    case 3:
        sub_158DB0(prop, 0);
        if (!modelIsPlaying(prop, 301))
            sub_5F460(prop, 301, 0.33f, 1.2f);
        else if (sub_59DD0(prop->obj)) {
            scriptWait(chr, 0.2f);
            scriptSetState(chr, 4);
        }
        break;
    case 4:
        if (!modelIsPlaying(prop, 302))
            sub_5F460(prop, 302, 0.33f, 1.4f);
        if (chr->moveHitChr) {
            scriptWait(chr, 0.2f);
            scriptSetState(chr, 3);
        } else if ((chr->flags2C & 0x40) || chr->unkB30 > chr->unk9E0) {
            scriptWait(chr, 0.25f);
            scriptSetState(chr, 1);
        }
        break;
    }
    if (scriptTargetGone(chr))
        sub_17570(chr, 16);
}

#define RANDOM() (syncRand() * 2.3283064e-10f)     /* 0 to 1 */

/* script: stands at the height 23 and throws three projectiles at the player, then turns away. */
void sub_2816D0(Prop *prop)
{
    Chr *chr = prop->chr;
    int i;
    scriptUpdate(chr);
    chr->unk030.x = prop->pos.x;
    chr->unk030.y = prop->pos.y;
    chr->unk030.z = prop->pos.z;
    prop->pos.y = 23.0f;
    prop->flags &= ~0x60;
    switch (chr->state) {
    case 0:
        sub_9E720(prop, sub_BC470);
        sub_5F460(prop, 305, 0.0f, 1.0f);
        scriptWait(chr, 1.0f);
        scriptSetState(chr, 4);
        prop->obj->shownParts = 1;
        sub_121BF0(&chr->fx);
        sub_158DB0(prop, 0);
        break;
    case 1:
        sub_158DB0(prop, 0);
        prop->obj->shownParts = 2;
        if (chr->unkB30 > chr->unk9E0) {
            if (sub_59DD0(prop->obj)) {
                if (!modelIsPlaying(prop, 305))
                    sub_5F460(prop, 305, 0.0f, 1.0f);
                else {
                    scriptWait(chr, 3.0f);
                    scriptSetState(chr, 4);
                }
            }
        } else {
            if (animStateNearEnd(prop->obj, 1.0f)) {
                for (i = 0; i < 4; i++)
                    sub_10EB90(dword_78B1F0[i], 1.0f);
            }
            if (!modelIsPlaying(prop, 307) && !modelIsPlaying(prop, 303) && !modelIsPlaying(prop, 310))
                sub_5F460(prop, 307, 0.0f, 1.0f);
            else if (sub_59DD0(prop->obj)) {
                float choice = RANDOM();
                if (choice < 0.5f)
                    sub_5F460(prop, 303, 0.0f, 1.0f);
                else
                    sub_5F460(prop, 310, 0.0f, 1.0f);
                scriptWait(chr, 2.5f);
                scriptSetState(chr, 3);
            }
        }
        break;
    case 2:
        sub_158DB0(prop, 0);
        prop->obj->shownParts = 1;
        for (i = 0; i < 4; i++)
            sub_10EB90(dword_78B1F0[i], 0.0f);
        if (chr->unkB30 > chr->unk9E0) {
            if (sub_59DD0(prop->obj)) {
                if (!modelIsPlaying(prop, 309))
                    sub_5F460(prop, 309, 0.0f, 1.0f);
                else {
                    scriptWait(chr, 5.0f);
                    scriptSetState(chr, 1);
                }
            }
        } else if (!modelIsPlaying(prop, 306) && !modelIsPlaying(prop, 311) && !modelIsPlaying(prop, 304))
            sub_5F460(prop, 306, 0.0f, 1.0f);
        else if (sub_59DD0(prop->obj)) {
            if (randomFloat() > 0.25f)
                sub_5F460(prop, 311, 0.0f, 1.0f);
            else
                sub_5F460(prop, 304, 0.0f, 1.0f);
        }
        break;
    case 3:
        if (chr->unkB30 > chr->unk9E0) {
            Vec3 dir, way, off;
            sub_158DB0(prop, 0);
            dir.x = dword_7B0C7C->unk0A8 - prop->pos.x;
            dir.y = dword_7B0C7C->unk0AC - prop->pos.y;
            dir.z = dword_7B0C7C->unk0B0 - prop->pos.z;
            normalize(&dir);
            sub_21910(1377, 1.5f, sub_A5A60(prop));
            for (i = 0; i < 3; i++) {
                randomVec(&off);
                way.x = off.x * 0.2f + dir.x;
                way.y = off.y * 0.2f + dir.y;
                way.z = off.z * 0.2f + dir.z;
                sub_EA9C0(43, &prop->pos, &way, 0.1f, prop, chr, 2, 0, prop->roomNum, 0, 16, 0.0f);
            }
            scriptWait(chr, 3.0f);
            scriptSetState(chr, 4);
        } else {
            prop->unk0C4 += 16.0f - (chr->unk9E0 - chr->unkB30) * 3.0f;
            prop->heading = prop->unk0C4;
        }
        break;
    case 4:
        sub_158DB0(prop, 0);
        prop->obj->shownParts = 1;
        for (i = 0; i < 4; i++)
            sub_10EB90(dword_78B1F0[i], 0.0f);
        if (!modelIsPlaying(prop, 308))
            sub_5F460(prop, 308, 0.0f, 1.0f);
        if (chr->unkB30 > chr->unk9E0 && sub_59DD0(prop->obj)) {
            if (randomFloat() > 0.5f) {
                scriptWait(chr, 5.0f);
                scriptSetState(chr, 1);
            } else {
                scriptWait(chr, 2.0f);
                scriptSetState(chr, 2);
            }
        }
        break;
    }
    if (scriptTargetGone(chr))
        sub_17570(chr, 16);
}
