/* 0x158CB0 - 0x15F0CD: one tick of a character that is not a player */
#include <string.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "rooms.h"
#include "model.h"
#include "sound.h"
#include "paths.h"
#include "animcalls.h"
#include "chrcalls.h"
#include "worldcalls.h"

int  sub_121BA0(ChrFx *f);
void lipSyncUpdate(Chr *chr);
void sub_D84C0(Chr *chr);
void sub_27EFB0(Prop *prop);
void sub_15C700(Prop *prop);
void sub_27FE30(Prop *prop);
void sub_275CC0(Chr *chr);

#define SQ(x) ((x) * (x))
#define TICK ((1.0f / dword_4E8CEC) * dword_4E794C)

/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

/* the sound that a character makes all the time */
static void sub_158CB0(Prop *prop)
{
    int sound = 3067;
    float volume = prop->chr->fx.flags & 4 ? 1.0f : -1.0f;
    float range = 25.0f;
    if (prop->modelNum == 1545) {
        sound = 869;
        volume = 0.6f;
        range = 15.0f;
    }
    sub_468A0(&prop->sound228, &prop->pos, sound, volume, range, 1.0f, 0);
}

/* 0x10000 in Chr.flags2C: nobody sees or hears it (guess) */
static __forceinline int isBusy(Prop *prop, Chr *chr)
{
    if ((prop->room & 0xFFFF) || (chr->flags10 & 0x60000) || (chr->flags28 & 0x4000) || chr->sound)
        return 1;
    return 0;
}

static void sub_15C6C0(Prop *prop)
{
    Chr *chr = prop->chr;
    if (isBusy(prop, chr))
        chr->flags2C &= ~0x10000;
    else
        chr->flags2C |= 0x10000;
}

static __forceinline Door *doorOf(unsigned int *id)
{
    Prop *prop = objFromId(id);
    return prop->door;
}

void sub_15EAE0(Prop *prop)
{
    Chr *chr = prop->chr;
    int numLinks = 0;
    int links[3];
    float tick;
    int i;
    if (!dword_7A2958)
        return;
    sub_1260C0(&chr->fx);
    if (dword_4E7944 < 1)
        return;
    if (!chrFlags(chr)) {
        S16(chr->prop, 0x10) = 0;
        chr->prop->flags &= ~0x60;
        strncpy(chr->nameText, "", sizeof(chr->nameText));
        return;
    }
    if (chr->flags2C & 0x100000) {
        if (byte_7DE455 != 10)
            sub_DAAE0(chr);
        sub_27E980(prop);
        return;
    }
    sub_158CB0(prop);
    lipSyncUpdate(chr);
    tick = TICK;
    sub_15C6C0(prop);
    if (!(chr->flags10 & 0x4000000) && chr->index == dword_7A3500)
        sub_D84C0(chr);
    if (byte_7DE456 == 8 && chr->index == dword_7A3500)
        sub_58C70(chr, chr->fullSize - (float)(chr->rank - 1) / (dword_7A2958 + g_numPlayers) * chr->fullSize * 0.66f);
    if (chr->target)
        chr->unkAF4 = SQ(prop->pos.x - chr->target->pos.x) + SQ(prop->pos.y - chr->target->pos.y) + SQ(prop->pos.z - chr->target->pos.z);
    else
        chr->unkAF4 = 0.0f;
    if (chr->node > -1) {
        chr->unk67C = pathGetNode(chr->node);
        if (!chr->unk67C)
            chr->node = -1;
        else
            chr->unk9B0 = SQ(prop->pos.x - chr->unk67C->pos.x) + SQ(prop->pos.y - chr->unk67C->pos.y) + SQ(prop->pos.z - chr->unk67C->pos.z);
    } else
        chr->unk67C = 0;
    if (chr->node == -1)
        chr->node = sub_9BCF0(&prop->pos, 0.0f);
    chr->unk9CC += tick;
    chr->stateTime += tick;
    chr->unkB30 += tick;
    chr->unkB34 += tick;
    chr->unkB38 += tick;
    chr->unkB44 += tick;
    chr->unkB4C += tick;
    chr->unkA94 += tick;
    if (chr->unkADC)
        chr->unkA90 = 0.0f;
    else
        chr->unkA90 += tick;
    if (chrFlags(chr) && !sub_17510(chr, 0xC000000))
        F32(chr, 0xAD8) += tick;
    if (!sub_174E0(chr, 1)) {
        if (chr->fx.flags & 4)
            statAdd(73, chr->index, TICK);
        statAdd(69, chr->index, TICK);
        sub_27EFB0(prop);
    }
    if (!(chr->flags18 & 0x40000))
        chr->flags28 &= ~8;
    if (!(chr->flags18 & 0x400000))
        chr->flags28 &= ~4;
    if (!(chr->flags18 & 0x800000))
        chr->flags28 &= ~0x10;
    if (chr->node != chr->unk684) {
        for (i = 0; i < 3; i++) {
            if (chr->unkE78[i]) {
                Door *door = doorOf(&chr->unkE78[i]);
                pathDisableLink(door->link);
                links[numLinks++] = door->link;
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            if (chr->unkE78[i]) {
                Door *door = doorOf(&chr->unkE78[i]);
                pathEnableLink(door->link);
                chr->unkE78[i] = 0;
            }
        }
    }
    chr->flags2C &= ~0x848;
    sub_1213D0(&chr->fx);
    if (!sub_121BA0(&chr->fx)) {
        while (numLinks)
            pathEnableLink(links[--numLinks]);
        return;
    }
    if (*(__int64 *)((char *)chr + 0xA08)) {
        sub_17570(chr, *(__int64 *)((char *)chr + 0xA08));
        *(__int64 *)((char *)chr + 0xA08) = 0;
    }
    if (chr->target != chr->unkA8C) {
        chr->flags2C &= ~0x80;
        chr->unkA8C = chr->target;
    }
    if (!dword_6F11B0 && byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48) && !(chr->flags24 & 8) && !sub_174E0(chr, 0x10003))
        sub_17570(chr, 0x10000);
    sub_15C700(prop);
    sub_27FE30(prop);
    if (sub_275620() && chr->index == dword_7A3500)
        sub_275CC0(chr);
    while (numLinks)
        pathEnableLink(links[--numLinks]);
}
