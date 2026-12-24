/* 0x25EAD0 - 0x25F21E, checkpoints of the story mode: what a player carried is kept in a Rec568 */
#include <string.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "system.h"
#include "text.h"
#include "menu.h"



void sub_D8B10(void);
void sub_6B8B0(void);
void sub_227C90(Rec568 *);
void sub_462E0(void);
void sub_234320(void);
int  igcsGetSeenMask(void);
void igcsSetSeenMask(int mask);
void sub_17F700(void);
void sub_17F780(void);
void sub_D8A00(void);
void sub_6BA10(void);
void sub_227D60(Rec568 *);
int  sub_B0EE0(int);
void sub_237500(void);
void sub_277600(Prop *, int);

/* keep the state of a player */
static void sub_25EAD0(Player *player, int checkpoint, int bit, Rec568 *rec)
{
    Chr *chr = player->prop->chr;
    rec->checkpoint = checkpoint;
    rec->unk04 |= bit;
    sub_12D350(0, 2, sub_3D7B0(6393), 0.0f);
    rec->armour = chr->armour;
    rec->maxArmour = chr->maxArmour;
    rec->unk10 = chr->unk094;
    rec->unk1C = chr->unk0A0;
    if (player->state == 0x100 || player->state == 0x200 || (g_gameFlags & 0x200)) {
        rec->unk10 = chr->unk09C;
        rec->secondGun = 0;
    } else
        rec->secondGun = chr->gun[1].weapon != -1;
    rec->unk18 = chr->unk098;
    rec->unk14 = chr->unk09C;
    rec->health = player->prop->health;
    rec->maxHealth = player->prop->maxHealth;
    rec->unkC8 = player->prop->unk1DC;
    rec->shield = chr->shield;
    memcpy(rec->clips[1], chr->gun[1].ammo, sizeof(rec->clips[1]));
    memcpy(rec->clips[0], chr->gun[0].ammo, sizeof(rec->clips[0]));
    memcpy(rec->ammo, chr->ammo, sizeof(rec->ammo));
    memcpy(rec->unk17C[1], chr->gun[1].unk90, sizeof(rec->unk17C[1]));
    memcpy(rec->unk17C[0], chr->gun[0].unk90, sizeof(rec->unk17C[0]));
    memcpy(rec->unk78, chr->unk54C, sizeof(rec->unk78));
}

/* and give it back, with at least 0.3 of the full health */
static void sub_25EC70(Rec568 *rec, Player *player)
{
    Chr *chr = player->prop->chr;
    int i;
    chr->armour = rec->armour;
    chr->maxArmour = rec->maxArmour;
    chr->unk098 = rec->unk18;
    chr->unk09C = rec->unk14;
    chr->unk0A0 = rec->unk1C;
    sub_1BA130(chr, rec->unk10);
    if (rec->maxHealth * 0.3f > rec->health)
        player->prop->health = rec->maxHealth * 0.3f;
    else
        player->prop->health = rec->health;
    player->prop->maxHealth = rec->maxHealth;
    player->prop->unk1DC = rec->unkC8;
    chr->shield = rec->shield;
    memcpy(chr->ammo, rec->ammo, sizeof(rec->ammo));
    memcpy(chr->gun[1].unk90, rec->unk17C[1], sizeof(rec->unk17C[1]));
    memcpy(chr->gun[0].unk90, rec->unk17C[0], sizeof(rec->unk17C[0]));
    memcpy(chr->unk54C, rec->unk78, sizeof(rec->unk78));
    memcpy(chr->gun[1].ammo, rec->clips[1], sizeof(rec->clips[1]));
    memcpy(chr->gun[0].ammo, rec->clips[0], sizeof(rec->clips[0]));
    if (rec->secondGun == 1) {
        sub_1C4400();
        memcpy(chr->gun[1].ammo, rec->clips[1], sizeof(rec->clips[1]));
        memcpy(chr->gun[0].ammo, rec->clips[0], sizeof(rec->clips[0]));
        for (i = 0; i < 44; i++)
            chr->ammo[i] += chr->gun[1].ammo[i] + chr->gun[0].ammo[i];
    }
    if (!chr->unk094)
        sub_1B6650(chr);
    if (!chr->unk094) {
        chr->unk094 = chr->unk09C;
        if (!chr->unk094)
            chr->unk094 = 1;
    }
}

void sub_25EF80(int checkpoint)
{
    Rec568 *rec = &dword_75F5D0[0];
    int bit = 1 << checkpoint;
    if (rec->unk04 & bit)
        return;
    sub_2382A0();
    sub_25EAD0(&g_players[0], checkpoint, bit, rec);
    sub_D8B10();
    sub_6B8B0();
    sub_227C90(rec);
    sub_462E0();
    sub_234320();
    rec->unk22C = igcsGetSeenMask();
    sub_17F700();
    if (g_numPlayers > 1)
        sub_25EAD0(&g_players[1], checkpoint, bit, &dword_75F5D0[1]);
}

void sub_25F010(void)
{
    Rec568 *rec = &dword_75F5D0[dword_7B0C7C->num];
    if (!rec->unk04)
        return;
    dword_75F5D4 = rec->checkpoint + 1;
    sub_25EC70(rec, &g_players[0]);
    sub_D8A00();
    sub_6BA10();
    sub_227D60(rec);
    sub_B0EE0(dword_75F5D4);
    igcsSetSeenMask(rec->unk22C);
    sub_237500();
    sub_17F780();
    if (g_numPlayers > 1) {
        int other = 0;
        if (dword_7B0C7C->num == 0)
            other = 1;
        sub_25EC70(&dword_75F5D0[other], &g_players[1]);
    }
    dword_75F5D8 = 1;
}

/* a player who comes to a checkpoint uses it */
void sub_25F0C0(void)
{
    int i, j;
    if (dword_75F5D8) {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];
            if (chr && chr->def && sub_278040(chr)) {
                sub_277600(chr->prop, dword_75F5D4);
                dword_75F5D8 = 0;
            }
        }
    }
    if (!(g_gameFlags & 0x40) && byte_7DE455 == 10 && dword_79094C != 100) {
        Rec568 *rec = &dword_75F5D0[dword_7B0C7C->num];
        if (!(dword_7DE45C & 0x10000) && sub_35DE60() && !(g_gameFlags & 0x200) && dword_7DE30C < 9) {
            for (i = 0; i < 32; i++) {
                if (rec->unk04 & (1 << i))
                    continue;
                for (j = 0; j < g_numPlayers; j++) {
                    int *point = sub_6BB90(i, j);
                    if (point) {
                        int node = point[1];
                        if (point[6] == -1) {
                            node = sub_9CC40(node);
                            if (node != -1 && dword_7B0C7C->prop->chr->node == node)
                                sub_25EF80(i);
                        } else if (sub_234290(point[6]))
                            sub_25EF80(i);
                    }
                }
            }
        }
    }
}
