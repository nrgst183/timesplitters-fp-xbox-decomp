/* Screens with the settings of a map: its weapon and character sets, the modes it can be played in. */
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "game.h"
#include "system.h"
#include "text.h"
#include "menu.h"
#include "maths.h"
#include "draw.h"
#include "menuadd.h"
#include "sound.h"
#include "actors.h"
#include "net.h"
#include "chrcalls.h"
#include "loading.h"
#include "maptiles.h"
#include "panels.h"
#include "rules.h"
#include "soundcalls.h"
#include "mapcalls.h"
#include "menucalls.h"
#include "netcalls.h"


extern MenuDef off_52D4B4[];
int sub_2BE710(int index);
int sub_2BE720(int index);
static float flt_762D70;                        /* seconds since the message was shown */

int sub_3265A0(int type);

/* chunk of the map file with id MAP_CHUNK_HEADER */
extern WeaponSet    dword_762DC0;
extern IdSet unk_762E68;

void *sub_3365F0(void);

int sub_3127D0(void)
{
    return sub_3265A0(0) != 0;
}

int sub_3127F0(void)
{
    return sub_3265A0(1) != 0;
}

/* has the weapon set been changed since the map was saved? */
int weaponSetChanged(void)
{
    int i, changed = 0;
    SavedWeapons *saved = &sub_32A5B0(sub_3365F0(), MAP_CHUNK_HEADER)->weapons;
    Editor *editor = dword_7844A8;
    WeaponSet *set = &editor->weapons;

    if (saved->count != set->count) {
        changed = 1;
    } else {
        for (i = 0; i < 10; i++) {
            if (saved->slot[i].weapon != set->slot[i].weapon ||
                saved->slot[i].ammo != set->slot[i].ammo) {
                changed = 1;
                break;
            }
        }
    }
    return changed;
}

int characterSetChanged(void)
{
    int i, changed = 0;
    SavedIds *saved = &sub_32A5B0(sub_3365F0(), MAP_CHUNK_HEADER)->characters;
    Editor *editor = dword_7844A8;
    IdSet *set = &editor->characters;

    if (saved->count != set->count) {
        changed = 1;
    } else {
        for (i = 0; i < 15; i++) {
            if (saved->item[i] != set->item[i]) {
                changed = 1;
                break;
            }
        }
    }
    return changed;
}

WeaponSet *weaponSetGet(void)
{
    SavedWeapons *saved;
    int i;

    if (dword_79094C == EDITOR_LEVEL)
        return &dword_7844A8->weapons;
    memset(&dword_762DC0, 0, sizeof(dword_762DC0));
    saved = &sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->weapons;
    dword_762DC0.count = saved->count;
    for (i = 0; i < dword_762DC0.count; i++) {
        dword_762DC0.slot[i].weapon = saved->slot[i].weapon;
        dword_762DC0.slot[i].ammo = saved->slot[i].ammo;
    }
    return &dword_762DC0;
}

int sub_3129D0(void) { return dword_784024; }

void sub_3129E0(Menu *menu)
{
    int i;

    sub_71630()->optionTextX = 6.9f;
    sub_7D4A0(0x30C00, 0.0f);
    for (i = 0; i < 18; i++) {
        if (sub_1CD2A0(i)) {
            int shown = 1;

            if (i < 2)
                shown = 0;
            if (i >= 12 && i - 12 != 5)
                shown = 0;
            if (shown)
                menuAddOptionValue(sub_2BE710(i), i);
        }
    }
    menuBindValue(&dword_784024);
}

IdSet *characterSetGet(void)
{
    IdSet *set;
    SavedIds *saved;
    int i;

    if (dword_79094C == EDITOR_LEVEL) {
        set = &dword_7844A8->characters;
    } else {
        set = &unk_762E68;
        memset(set, 0, sizeof(*set));
        saved = &sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->characters;
        set->count = saved->count;
        for (i = 0; i < set->count; i++)
            set->item[i] = saved->item[i];
    }
    return set;
}

int sub_312AD0(void) { return dword_784028; }

void characterSetPut(int i, int chr)
{
    characterSetGet()->item[i] = chr;
}

/* what can be set up before a map is played or tested, 36 bytes */
typedef struct SetupMode {
    int   mode;                 /* 0x00 index into dword_4D1F78 */
    int (*check)(void);         /* 0x04 */
    int   notReady;             /* 0x08 text, -1 = none */
    int   question;             /* 0x0C text */
    int   help;                 /* 0x10 */
    int   helpOff;              /* 0x14 */
    int   flags;                /* 0x18 4 = the text takes the name of the mode */
    unsigned char gameModes;    /* 0x1C one bit for each Editor.gameMode */
    int  *screen;               /* 0x20 */
} SetupMode;
ASSERT_SIZE(SetupMode, 36);

typedef struct ByteText { unsigned char value; int text; } ByteText;
typedef struct WeaponChoice { int weapon; int unk04; int unk08; int unk0C[3]; int ammo; } WeaponChoice;  /* 28 bytes */


extern SetupMode dword_52D1D8[15];
extern ByteText  dword_52D1A8[4];
extern IdSet     unk_518F6C[9];
extern int       dword_52D148;          /* game mode chosen, not yet set */
static int       dword_762F74;
extern char byte_762D78[];
static char      byte_762EB0[128];
extern unsigned char byte_783CBC;
extern MenuDef unk_52D4A4[], unk_52D4C4[];
extern MenuDef off_52371C[];

extern MenuDef unk_52D494[], unk_52D474[], unk_52D484[], unk_52D510[];
extern float dword_52D43C[][2];         /* widths of two menus, by language: the main menu and that of sub_314420 */

void sub_337600(char *map, int mode);
void sub_32B1D0(void), sub_32B240(void), sub_338020(void);
void  sub_311AA0(Menu *menu);
int   sub_336840(void), sub_336850(void), sub_2FA030(MapTile *tile);
int sub_70E30(void);
void  sub_312240(Menu *menu, MenuItem *item);
void  sub_2FC0A0(void);
int   sub_2FDB40(void), sub_300630(void);
void  sub_1921B0(Menu *, int, int, int);
char *sub_2BE6F0(int index);
void  sub_31B560(Menu *, int, void *, int);
Menu *sub_31A540(Menu *);
extern unsigned char byte_762DBC;       /* a number of players - 1? */
extern unsigned int dword_784074, dword_784078;
void  sub_313A80(Menu *);
void  sub_330DF0(int, int);
void  sub_3370D0(Menu *menu);
void  lightSetAll(Menu *item);
int   sub_314FF0(void);
extern MenuDef off_52D464[];
extern char byte_762DB8;
extern int dword_762EAC, dword_762F30;

static __inline void playSound(int sound)
{
    SoundRequest request;

    sub_45390(&request);
    request.id = sound;
    sub_45820(&request);
}

/* open the menus of the map maker */
void sub_311930(void)
{
    sub_79860(dword_7842A8, off_52D464, -1);
    dword_7844A8->flags2 |= 8;
    if (dword_7BA16C)
        playSound(dword_7BA178->select);
    sub_3356F0(0);
    sub_335840(2);
    sub_335840(3);
    sub_335840(4);
    sub_30CD40(-1, 0);
}

/* leave the menus of the map maker and go back to the map */
void sub_3119B0(Menu *menu)
{
    if (menu)
        sub_79860(menu->parent, 0, -1);
    dword_7844A8->flags2 &= ~8;
    sub_335840(0);
    sub_335840(1);
    sub_335840(5);
    sub_335840(8);
    sub_3356F0(2);
    sub_3356F0(3);
    if (!dword_7844A8->gameMode)
        sub_3356F0(4);
    sub_30CD40(0, -1);
    sub_73C80();
    padConsume(0, 0x100);
    padConsume(1, 0x100);
    padConsume(2, 0x100);
    padConsume(3, 0x100);
    dword_7844A8->flags |= 0x4000;
}

int sub_311A80(int i) { return i == 2; }

int sub_311A90(int i) { return i == 3; }

void sub_311AA0(Menu *menu)
{
    sub_2FEBF0(1);
    sub_3006C0(g_mapData, 5);
    sub_309050();
    sub_336640(1);
    sub_3119B0(menu);
    sub_300580();
    dword_78407C = 0;
}

/* the main menu while it is open: undo and redo show what they would change */
void sub_311AE0(Menu *menu)
{
    int focused = menu == menuGetFocused(dword_7BA260[dword_7BA9E0].root);

    if (((menu->item == 2 && sub_336840()) || (menu->item == 3 && sub_336850())) && focused)
        sub_3370D0(menu);
    else
        sub_335840(8);
    if ((menu->buttons & 0x100000) && !menuCursorInRect((Rect *)&menu->unkE4) && sub_314FF0() && !(dword_7844A8->flags & 0x2000))
        menu->onSelect(menu);
    sub_78980(menu);
}

float sub_311BA0(int language) { return dword_52D43C[language][0]; }

void *sub_311BB0(void) { return off_52D464; }

/* free the models of the items */
void sub_311BC0(void)
{
    int i;

    for (i = 0; i < 29; i++) {
        if (dword_7844A8->unk04068[i]) {
            propFree((Prop *)dword_7844A8->unk04068[i]);
            dword_7844A8->unk04068[i] = 0;
        }
    }
}

/* The parts of the model of a tile to be shown: 12 bits per level for the openings in its sides, the others for its kind */
int sub_311C00(int type)
{
    unsigned int parts = 0;
    int i, n, k;

    for (i = 0; i < dword_529510[type].numLinks; i++) {
        TileLink *link = &dword_529510[type].links[i];

        if (link->kind == 5) {
            parts |= 0x2000000;
        } else if (link->kind == 6) {
            parts |= 0x1000000;
        } else if (link->unk05 == 2) {
            switch (link->kind) {
            case 1:
                parts |= 1 << (link->unk01 + link->level * 12);
                break;
            case 2:
                parts |= 1 << (link->unk02 + link->level * 12 + 3);
                break;
            case 3:
                parts |= 1 << (dword_529510[type].width - link->side + link->level * 12 - link->unk01 + 6);
                break;
            case 4:
                parts |= 1 << (dword_529510[type].depth - link->unk02 - link->side + link->level * 12 + 9);
                break;
            }
        } else if (link->unk05 == 3) {
            switch (link->kind) {
            case 1:
                for (k = 0; k < link->side; k++)
                    parts |= 1 << (link->unk01 + link->level * 12 + k);
                break;
            case 2:
                for (k = 0; k < link->side; k++)
                    parts |= 1 << (link->unk02 + link->level * 12 + 3 + k);
                break;
            case 3:
                for (k = 0; k < link->side; k++)
                    parts |= 1 << (dword_529510[type].width + link->level * 12 - link->unk01 + link->side + 4 - k);
                break;
            case 4:
                for (k = 0; k < link->side; k++)
                    parts |= 1 << (dword_529510[type].depth - link->unk02 + link->side + link->level * 12 + 7 - k);
                break;
            }
        }
    }
    for (n = 0; n < dword_529510[type].numParts; n++) {
        if (dword_529510[type].part[n].unk00 == 0) {
            switch (dword_529510[type].part[n].kind) {
            case 0: parts |= 0x4000000; break;
            case 1: parts |= 0x8000000; break;
            case 2: parts |= 0x10000000; break;
            case 3: parts |= 0x20000000; break;
            case 4: parts |= 0x40000000; break;
            case 5: parts |= 0x80000000; break;
            }
        } else if (dword_529510[type].part[n].kind == 1) {
            parts |= 0x8000000;
        }
    }
    return parts;
}

/* make the model of an item again, in the tile set of the map */
static void sub_311E90(int i)
{
    Vec3 pos = { 0.0f, 0.0f, 0.0f };
    Vec3 rot = { 0.0f, 0.0f, 0.0f };

    if (dword_7844A8->unk04068[i]) {
        propFree((Prop *)dword_7844A8->unk04068[i]);
        dword_7844A8->unk04068[i] = 0;
    }
    switch (dword_784020) {
    case 0: dword_7844A8->unk04068[i] = (int)propCreate(i + 1980, &pos, &rot, 0, 0); break;
    case 1: dword_7844A8->unk04068[i] = (int)propCreate(i + 2009, &pos, &rot, 0, 0); break;
    case 2: dword_7844A8->unk04068[i] = (int)propCreate(i + 2038, &pos, &rot, 0, 0); break;
    case 3: dword_7844A8->unk04068[i] = (int)propCreate(i + 2067, &pos, &rot, 0, 0); break;
    case 4: dword_7844A8->unk04068[i] = (int)propCreate(i + 2096, &pos, &rot, 0, 0); break;
    case 5: dword_7844A8->unk04068[i] = (int)propCreate(i + 2125, &pos, &rot, 0, 0); break;
    }
    if (dword_784020 == 3)
        FIELD(int, ((Prop *)dword_7844A8->unk04068[i])->obj, 0x30) |= sub_311C00(i);
}

void sub_311FB0(int i)
{
    sub_311E90(i);
}

void sub_311FC0(void)
{
    int i;

    sub_45AB0();
    sub_311BC0();
    sub_338180(dword_784020, 1);
    sub_45AF0();
    for (i = 0; i < 29; i++) {
        sub_311E90(i);
        if (dword_784020 == 3)
            FIELD(int, ((Prop *)dword_7844A8->unk04068[i])->obj, 0x30) |= sub_311C00(i);
    }
}

/* the 29 example objects of the editor are made again */
void sub_312030(void)
{
    Vec3 pos = { 0.0f, 0.0f, 0.0f };
    Vec3 rot = { 0.0f, 0.0f, 0.0f };
    int i;

    for (i = 0; i < 29; i++) {
        if (dword_7844A8->unk040DC[i]) {
            propFree((Prop *)dword_7844A8->unk040DC[i]);
            dword_7844A8->unk040DC[i] = 0;
        }
        dword_7844A8->unk040DC[i] = (int)propCreate(i + 1980, &pos, &rot, 0, 0);
    }
    for (i = 0; i < 45; i++)
        sub_330DF0(i, 1);
}

/* another tile set: its light colour, its music and its models */
void sub_3120E0(void)
{
    dword_78402C = dword_52CF38[dword_784020].unk0D;
    lightSetAll(0);
    byte_762DB8 = 0;
    dword_762EAC = dword_762F30;
    sub_311FC0();
    padConsumeAll(0);
}

void sub_312120(Menu *menu)
{
    sub_2FEBF0(1);
    dword_7844A8->gameMode = dword_52D148;
    showHelp(27);
    sub_7A7A0(menu);
}

void sub_312170(Menu *menu)
{
    if (sub_71880(menu, 1))
        showHelp(27);
    if (dword_7844A8->gameMode == dword_52D148) {
        sub_7A7A0(menu);
    } else if (dword_52D148 == 1) {
        dword_7844A8->gameMode = dword_52D148;
        showHelp(27);
        sub_7A7A0(menu);
    } else {
        sub_2F79E0(5493);
        sub_7A080(menu, sub_3D7B0(2785), sub_312120, sub_361710);
    }
}

void sub_312240(Menu *menu, MenuItem *item)
{
    int player = sub_74830();

    if (!item->current)
        sub_3AAF0(player, 0);
    else
        sub_3AAF0(player, 1);
}

/* screen: the options of the map maker */
void sub_312270(Menu *menu)
{
    int player = sub_74830();

    sub_75B70(0xA800, 0, 45.0f, 0, sub_312170);
    S32(menu, 0x204) = (int)sub_3D7B0(2779);
    menu->unk218 = 5;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_79460(sub_3D7B0(2817), -1, 0, 0, 0);
    sub_79D60(sub_3D7B0(6675), -1, 0x904, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(2784), -1, 0x904, 0.0f, 0, 0);
    sub_79D60(0, -1, 0, 0.0f, 0, 0);
    sub_7D4D0(0, 0.0f);
    menuAddOption((int)sub_3D7B0(2815));
    sub_716D0(58);
    menuAddOption((int)sub_3D7B0(2816));
    sub_716D0(59);
    if (sub_70E30())
        dword_52D148 = dword_7844A8->gameMode;
    menuBindBool(&dword_52D148);
    sub_783D0();
    sub_79DE0(sub_3D7B0(2741), -1, 0, 0, 0);
    sub_7D680(0, 0.0f, 0, 0, 0);
    sub_716D0(60);
    menuBindPercent(&dword_7844A8->unk0022C, sub_71630());
    sub_783D0();
    sub_79DE0(sub_3D7B0(2742), -1, 0, 0, 0);
    sub_79D60(sub_3D7B0(2747), -1, 0x8800, 0.0f, 0, 0);
    sub_7D4F0(0, 0.0f);
    menuBindBool(&dword_7844A8->unk00230);
    sub_79D60(sub_3D7B0(2743), -1, 0x8800, 0.0f, 0, 0);
    sub_7D4F0(0, 0.0f);
    menuBindBool(&dword_7844A8->soundOn);
    sub_783D0();
    if (onlineIsLive()) {
        sub_79DE0(sub_3D7B0(6818), -1, 0, 0, 0);
        sub_79D60(sub_3D7B0(6724), -1, 0x8800, 0.0f, 0, 0);
        sub_7D4F0(0, 0.0f);
        sub_71CF0(sub_71630(), sub_312240);
        if (sub_38D00(player))
            sub_71630()->current = 1;
        sub_783D0();
    }
    sub_77320(dword_7BB1E8, menuTop());
}

void sub_312570(Menu *menu)
{
    if (sub_71880(menu, 0))
        sub_46270(dword_7844A8->unk00230 == 0);
}

/* the outline of a mode that cannot be chosen */
void sub_312610(Menu *menu, MenuItem *item, float *rect)
{
    float w = rect[2] - rect[0];
    float h = rect[3] - rect[1];
    float innerW = w * 0.7f;
    float innerH = h * 0.7f;
    float at[2];

    at[0] = (w - innerW) * 0.5f + rect[0];
    at[1] = (h - innerH) * 0.5f + rect[1];
    sub_81EC0((int)at[0], (int)at[1], (int)(at[0] + innerW), (int)(at[1] + innerH), 0, colourScaleAlpha(0x3C50643F, menu->alpha));
}

/* says why a mode cannot be chosen */
void sub_3126D0(Menu *menu)
{
    SetupMode *setup = &dword_52D1D8[menu->item];

    if (setup->notReady != -1) {
        int state = dword_762F34[menu->item];
        ModeInfo *mode = &dword_4D1F78[setup->mode];

        memset(byte_762EB0, 0, sizeof(byte_762EB0));
        sub_2F79E0(5493);
        if (state)
            sprintf(byte_762EB0, sub_3D7B0(2798), sub_3D7B0(mode->name), sub_3D7B0(2773));
        else if (setup->flags & 4)
            sprintf(byte_762EB0, sub_3D7B0(setup->notReady), sub_3D7B0(mode->name));
        else
            strcpy(byte_762EB0, sub_3D7B0(setup->notReady));
        sub_7A270(menu, byte_762EB0, 0);
    }
}

void sub_3128F0(Menu *menu)
{
    sub_2D2780();
    dword_7844A8->flags |= 0x100;
    sub_335840(0);
    switch (menu->item) {
    case 0:
        sub_79B70(menu->parent, off_52375C);
        break;
    case 1:
        sub_79B70(menu->parent, off_52371C);
        break;
    }
}

void sub_312B00(Menu *unused)
{
    int i;

    sub_7D4A0(0x30C00, 0.0f);
    for (i = 0; i < 16; i++) {
        int shown = 1;

        if (i < 1)
            shown = 0;
        if (i >= 10 && i - 10 != 5)
            shown = 0;
        if (shown)
            menuAddOptionValue(sub_2BE720(i), i);
    }
    menuBindValue(&dword_784028);
}

void sub_312B60(Menu *menu)
{
    if (menu->list) {
        dword_7844A8->gameMode = menu->item;
        dword_52D148 = dword_7844A8->gameMode;
        dword_7844A8->flags2 &= ~0x40000;
        dword_7844A8->flags &= ~0x400;
        sub_311930();
        sub_300580();
    }
}

/* asks for the kind of game of a new map */
void sub_312BC0(void)
{
    int old = menuStyleSetState(5);
    Menu *menu = sub_78E50(dword_7842A8, 0, 2);

    sub_70E40(menu);
    sub_75B70(0x8000, 0, 40.0f, sub_312B60, 0);
    sub_79D60(sub_3D7B0(2818), -1, 0x20C04, 2.0f, 0, 0);
    sub_79710(0);
    sub_79D60(sub_3D7B0(2815), 0, 0x30400, 1.0f, 0, 0);
    sub_79D60(sub_3D7B0(2816), 1, 0x30400, 1.0f, 0, 0);
    sub_77680();
    sub_785F0(menu);
    sub_773B0(dword_7842A8, menu);
    menuStyleSetState(old);
    sub_73C80();
}

void sub_312CA0(Menu *menu)
{
    if (!sub_71DE0(menu)) {
        dword_762F74 = 1;
        sub_79B70(menu->parent, 0);
        dword_7844A8->flags &= ~0x8000;
        if (*(int *)g_mapData != 0xC77667) {
            dword_7844A8->flags2 |= 0x40000;
            sub_312BC0();
        } else {
            dword_7844A8->flags &= ~0x400;
            sub_311930();
            sub_300580();
        }
    }
}

void sub_312D20(Menu *menu)
{
    if (!sub_71DE0(menu)) {
        flt_762D70 = 0.0f;
        sub_79860(menu->parent, off_52D4B4, -1);
    }
}

void sub_312D60(void)
{
    if (!dword_762F74) {
        dword_7844A8->flags |= 0x8000;
        dword_7844A8->flags |= 0x400;
        sub_1921B0(dword_7842A8, (int)unk_52D4A4, (int)unk_52D4C4, 0);
    } else if (*(int *)g_mapData != 0xC77667) {
        dword_7844A8->flags |= 0x400;
        dword_7844A8->flags2 |= 0x40000;
        sub_312BC0();
    } else {
        sub_311930();
        sub_300580();
    }
}

void sub_312DF0(Menu *menu)
{
    GameSetup setup;

    sub_3006C0(g_mapData, 3);
    sub_336640(0);
    memset(&setup, 0, sizeof(setup));
    setup.stage = 101;
    sub_658D0(&setup);
    dword_78407C = 0;
    dword_762F74 = 0;
}

/* main menu of the map maker: the item that was chosen */
void sub_312E50(Menu *menu)
{
    switch (menu->item) {
    case 1:
        sub_79B70(dword_7842A8, unk_52D494);
        break;
    case 4:
        sub_79B70(dword_7842A8, unk_52D474);
        break;
    case 7:
        sub_2F79E0(5493);
        sub_7A080(menu, sub_3D7B0(2785), sub_311AA0, 0);
        break;
    case 2:
        sub_337760(g_mapData);
        sub_337600(g_mapData, 1);
        sub_3119B0(menu);
        sub_300580();
        break;
    case 3:
        sub_337760(g_mapData);
        sub_337600(g_mapData, 2);
        sub_3119B0(menu);
        sub_300580();
        break;
    case 6:
        sub_308F40();
    case 0:
        sub_3119B0(menu);
        break;
    case 5:
        sub_79B70(dword_7842A8, unk_52D484);
        break;
    case 8:
        dword_7844A8->flags |= 0x400;
        sub_32B1D0();
        break;
    case 9:
        dword_7844A8->flags |= 0x400;
        if (sub_3C230(byte_4766D8))
            sub_338020();
        else
            sub_32B240();
        break;
    case 10:
        sub_79B70(dword_7842A8, unk_52D510);
        break;
    case 11:
        if (dword_78407C) {
            sub_2F79E0(5493);
            sub_7A080(menu, sub_3D7B0(2810), sub_312DF0, 0);
        } else {
            sub_312DF0(menu);
        }
        break;
    }
}

/* main menu of the map maker */
void sub_313010(Menu *menu)
{
    dword_7844A8->flags &= ~0x400;
    sub_75B70(0x8800, 0, dword_52D43C[g_language][0], sub_312E50, sub_3119B0);
    sub_71B10(2, 6.0f, 1, 1);
    sub_71C50(0x20200);
    menu->unk218 = 1;
    sub_79D60(sub_3D7B0(2823), 0, 0, 0.0f, 0, 0);
    sub_716D0(0);
    sub_79D60(sub_3D7B0(2774), 1, 0, 0.0f, 0, 0);
    sub_716D0(1);
    sub_79D60(sub_3D7B0(2775), 2, sub_336840() == 0, 0.0f, 0, 0);
    sub_716D0(2);
    sub_79D60(sub_3D7B0(2776), 3, sub_336850() == 0, 0.0f, 0, 0);
    sub_716D0(3);
    sub_79D60(sub_3D7B0(2773), 4, 0, 0.0f, 0, 0);
    sub_716D0(4);
    sub_79D60(sub_3D7B0(2779), 5, 0, 0.0f, 0, 0);
    sub_716D0(5);
    sub_79D60(sub_3D7B0(2777), 6, 0, 0.0f, 0, 0);
    sub_716D0(6);
    sub_79D60(sub_3D7B0(2778), 7, 0, 0.0f, 0, 0);
    sub_716D0(7);
    sub_79D60(sub_3D7B0(2780), 8, 0, 0.0f, 0, 0);
    sub_716D0(8);
    sub_79D60(sub_3D7B0(2781), 9, 0, 0.0f, 0, 0);
    sub_716D0(9);
    sub_79D60(sub_3D7B0(6052), 10, 0, 0.0f, 0, 0);
    sub_716D0(10);
    sub_79D60(sub_3D7B0(2783), 11, 0, 0.0f, 0, 0);
    sub_716D0(11);
    if (!sub_2FA030(dword_78400C))
        sub_71C90(menu, 1, 1);
    sub_77320(dword_7BB1E8, menuTop());
}

void sub_3132D0(void)
{
    int i;

    for (i = 0; i < 29; i++) {
        dword_7844A8->unk04068[i] = 0;
        dword_7844A8->unk040DC[i] = 0;
    }
    sub_312030();
}

/* leaves the screen with the settings of the map */
void sub_313310(Menu *menu)
{
    sub_2FC0A0();
    dword_7844A8->flags2 &= ~0x100;
    if (sub_71880(menu, 1) || dword_7844A8->unk00208 != dword_78402C || weaponSetChanged() || characterSetChanged())
        showHelp(26);
    if (!dword_7844A8->unk00218)
        dword_7844A8->unk00220 = 0;
    else if (!dword_7844A8->unk00220)
        dword_7844A8->unk00220 = -1;
    sub_7A7A0(menu);
    sub_300580();
}

/* the settings of the map. The rows of unk00220 and unk00224 are switched off by the same setting, each by a variable of its own: a guess.
   The original works `off | 0x800` out twice (0x3137DE, 0x313896); with one variable for both rows the compiler keeps it in a register. */
void sub_3133E0(Menu *menu)
{
    int off220 = dword_7844A8->unk0021C != 0;
    int off224 = dword_7844A8->unk0021C != 0;
    int i;

    sub_3356F0(0);
    sprintf(byte_762D78, "%s %s", sub_3D7B0(1060), sub_3D7B0(875));
    sub_75B70(0x8800, 0, 55.0f, 0, sub_313310);
    menu->title = sub_3D7B0(2773);
    menu->unk218 = 5;
    sub_71B10(1, 0.0f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);

    sub_79DE0(sub_3D7B0(2745), 0, 0x800, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(44);
    for (i = 0; i < 6; i++)
        if (i == 1 || i == 2 || i == 3 || i == 4 || i == 5)
            menuAddOptionValue((int)sub_3D7B0(dword_52CF38[i].text), i);
    menuBindValue(&dword_7844A8->tileSet);
    sub_783D0();

    sub_31B560(menu, 1, sub_31A540, 2746);

    sub_79DE0(sub_3D7B0(951), 1, 0x8000800, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(47);
    for (i = 0; i < 9; i++)
        menuAddOptionValue((int)sub_3D7B0(unk_518F6C[i].id), i + 1);
    menuAddOptionValue((int)byte_762D78, 15);
    menuBindValue(&dword_784028);
    sub_79D60(sub_3D7B0(2824), 1, 0x8800, 0.0f, sub_3128F0, 0);
    sub_783D0();

    sub_79DE0(sub_3D7B0(952), 2, 0x8000800, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(48);
    for (i = 0; i < 10; i++)
        menuAddOptionValue((int)sub_3D7B0(word_53EBCC[i]), i + 2);
    menuAddOptionValue((int)byte_762D78, 17);
    menuBindValue(&dword_784024);
    sub_79D60(sub_3D7B0(2825), 0, 0x8800, 0.0f, sub_3128F0, 0);
    sub_783D0();

    sub_79DE0(sub_3D7B0(2747), 3, 0x800, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(50);
    menuAddOptionValue((int)sub_3D7B0(1062), -1);
    menuAddOptionValue((int)sub_3D7B0(6423), 0);
    for (i = 1; i < 58; i++)
        if (returnOne(i))
            menuAddOptionValue((int)sub_2BE6F0(i), i);
    menuBindValue(&dword_7844A8->unk00210);
    sub_783D0();

    sub_79DE0(sub_3D7B0(2748), 4, 0, 0, 0);
    sub_79D60(sub_3D7B0(2749), -1, 0x8800, 0.0f, 0, 0);
    sub_7D4F0(0, 0.0f);
    sub_716D0(51);
    menuBindBool(&dword_7844A8->unk00214);
    sub_783D0();

    sub_79DE0(sub_3D7B0(2750), -1, off220 | 0x800, 0, 0);
    sub_7D4A0(off220, 0.0f);
    sub_716D0(53);
    for (i = 0; i < 11; i++)
        menuAddOptionValue((int)sub_3D7B0(dword_52D150[i].text), dword_52D150[i].value);
    menuBindValue(&dword_7844A8->unk00220);
    sub_79D60(sub_3D7B0(2751), -1, 0x8800, 0.0f, 0, 0);
    sub_716D0(49);
    sub_7D4F0(0, 0.0f);
    menuBindBool(&dword_7844A8->unk0021C);
    sub_783D0();

    sub_79DE0(sub_3D7B0(2752), -1, off224 | 0x800, 0, 0);
    sub_7D4A0(off224, 0.0f);
    sub_716D0(54);
    for (i = 0; i < 4; i++)
        menuAddOptionValue((int)sub_3D7B0(dword_52D1A8[i].text), dword_52D1A8[i].value);
    menuBindValue(&dword_7844A8->unk00224);
    sub_783D0();

    sub_79DE0(sub_3D7B0(2758), -1, 0x800, 0, 0);
    for (i = 1; i < 15; i++) {
        ModeInfo *mode = &dword_4D1F78[dword_52D1D8[i].mode];

        sub_79D60(sub_3D7B0(mode->name), -1, 0x8800, 0.0f, 0, 0);
        sub_7D4F0(0, 0.0f);
        menuBindBool(&dword_762F34[i]);
    }
    sub_783D0();

    sub_79DE0(sub_3D7B0(2757), 6, 0x800, 0, 0);
    sub_7D560(0, 0, byte_783E00, 223, 0.0f, 0, 0);
    sub_716D0(55);
    sub_783D0();
    sub_79DE0(sub_3D7B0(987), 8, 0x800, 0, 0);
    sub_7D560(0, 0, byte_783CE0, 223, 0.0f, 0, 0);
    sub_716D0(56);
    sub_783D0();
    sub_781A0();
    sub_75E70();
    sub_77320(dword_7BB1E8, menuTop());
}

/* the weapons of a set, as settings of the players from 1 on; returns how many */
static int sub_3125A0(WeaponSet *set, int max, unsigned char *types, signed char *modes, char *ammo)
{
    int i, n = 0;

    for (i = 0; i < 10; i++) {
        if (set->slot[i].weapon != -1 && n < max) {
            types[n + 1] = (char)set->slot[i].weapon;
            if (sub_2BE270(set->slot[i].weapon))
                modes[n + 1] = (char)set->slot[i].ammo;
            ammo[n + 1] = sub_1B5630(set->slot[i].weapon);
            n++;
        }
    }
    return n;
}

/* starts the game that was set up */
void sub_313A80(Menu *menu)
{
    SetupMode *setupMode = &dword_52D1D8[byte_783CBC];
    int mode = setupMode->mode;
    ModeInfo *info = &dword_4D1F78[mode];
    WeaponSet *set = sub_2C0290(dword_784024);
    GameSetup setup;
    int i;

    memset(&setup, 0, sizeof(setup));
    memset(setup.unk44, -1, sizeof(setup.unk44));
    dword_7844A8->flags2 |= 0x200;
    sub_3006C0(g_mapData, 3);
    setup.flags = 0;
    if (setupMode->flags & 2)
        setup.unk00 = byte_7DE400;
    else
        setup.unk00 = byte_762DBC + 1;
    setup.unk02 = 0;
    setup.chr[0] = 12;
    if (!sub_3C230(byte_4766D8) && mode != 2 && mode) {
        setup.unk02 = set->count;
        if (setup.unk02 > 7)
            setup.unk02 = 7;
        setup.unk02 = sub_3125A0(set, setup.unk02, setup.chr, setup.unk44, setup.unk34);
        for (i = 0; i < setup.unk02; i++) {
            if (mode == 5 || mode == 15 || mode == 4)
                setup.team[i + 1] = i % 2 ? 1 : 2;
            else if (mode == 16)
                setup.team[setup.unk00 + i] = (i % 2 != 0) + 1;
            else if (mode == 17)
                setup.team[setup.unk00 + i] = i % 2 ? 1 : 2;
            else
                setup.team[i + 1] = 0;
        }
    }
    setup.stage = 100;
    setup.mode = info->mode;
    setup.rules = mode;
    setup.difficulty = 1;
    if (mode != 2) {
        setup.flags |= 0x40D0000;
        if (setup.rules)
            setup.flags |= 0x8402;
        if (setupMode->flags & 1)
            setup.unk60 = dword_7DE460;
        else
            setup.unk60 = 0;
        setup.unk64 = 0;
    } else {
        setup.flags |= 0x4080008;
    }
    switch (setup.rules) {
    case 19:
        {
            int count = 0;

            for (i = 0; i < setup.unk02; i++)
                if (sub_D6C90(setup.chr[setup.unk00 + i]))
                    count++;
            if (count < 3) {
                int first = setup.unk02 + setup.unk00;

                for (i = 0; i < 3 - count; i++) {
                    setup.chr[first + i] = 93;
                    setup.unk44[first + i] = -1;
                    setup.unk02++;
                }
            }
        }
        break;
    case 7:
        setup.unk64 = 0;
        setup.unk74 = 10;
        break;
    case 12:
        setup.mode = 5;
        setup.rules = 12;
        break;
    case 9:
        setup.unk8C = 1.0f;
        setup.flags &= ~0x10;
        setup.flags |= 0x20;
        setup.unk74 = 10;
        setup.unk64 = 0;
        break;
    case 4:
    case 5:
    case 15:
        setup.flags |= 1;
        setup.numUnk04 = 2;
        setup.unk04[0] = 1;
        setup.unk04[1] = 2;
        setup.team[0] = 1;
        break;
    case 16:
        setup.flags |= 1;
        setup.unk04[0] = 1;
        setup.unk04[1] = 2;
        setup.numUnk04 = 2;
        dword_784074 = syncRand() % 6;
        dword_784078 = syncRand() % 6;
        for (i = 0; i < setup.unk00; i++)
            setup.team[i] = dword_784034[i] + 1;
        for (i = setup.numUnk04 * 4; i < 16; i++)
            setup.team[i] = 0;
        break;
    case 17:
        setup.flags |= 0x401;
        setup.unk02 = 8 - setup.unk00;
        setup.unk04[0] = 2;
        setup.unk04[1] = 1;
        setup.numUnk04 = 2;
        for (i = 0; i < setup.unk00; i++)
            setup.team[i] = 1;
        for (i = setup.numUnk04 * 4; i < 16; i++)
            setup.team[i] = 0;
        break;
    }
    sub_658D0(&setup);
}

static void sub_313F00(Menu *menu)
{
    sub_2F79E0(5493);
    sub_7A080(menu, sub_3D7B0(dword_52D1D8[byte_783CBC].question), sub_313A80, 0);
}

void sub_313F40(Menu *menu)
{
    if (!sub_300630()) {
        sub_2F79E0(5493);
        sub_7A270(menu, sub_3D7B0(5870), 0);
        return;
    }
    if (dword_52D1D8[byte_783CBC].check && dword_52D1D8[byte_783CBC].check())
        sub_313F00(menu);
    else
        sub_313A80(menu);
}

void sub_313FA0(Menu *menu)
{
    byte_783CBC = menu->item;
    if (dword_52D1D8[byte_783CBC].screen)
        sub_79B70(dword_7842A8, dword_52D1D8[byte_783CBC].screen);
    else
        sub_313F40(menu);
}

/* screen: before a map is played: one team or two (guess) */
void sub_313FE0(Menu *menu)
{
    int n;

    dword_7DE460 = dword_4E8CEC * 300;
    n = byte_7DE400 < 1 ? 1 : byte_7DE400;
    byte_7DE400 = n;
    sub_75B70(0xA800, sub_3D7B0(2799), 40.0f, 0, 0);
    menu->unk218 = 5;
    sub_71B10(1, 0.0f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_79DE0(sub_3D7B0(2801), -1, 0x800, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(57);
    menuAddOptionValue((int)sub_3D7B0(2803), 0);
    menuAddOptionValue((int)sub_3D7B0(2804), 1);
    menuBindValue(dword_784034);
    sub_783D0();
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2809), -1, 0, 2.0f, sub_313F40, 0);
    sub_781A0();
    sub_75E70();
    sub_77320(dword_7BB1E8, menuTop());
}

typedef struct WeaponRow { int unk00[2]; int flags; int unk0C[4]; } WeaponRow;     /* 28 bytes, ten of them: sub_3141B0 (names are guesses) */

void sub_3141B0(WeaponRow *rows)
{
    WeaponSet *set = weaponSetGet();
    int i;

    for (i = 0; i < 10; i++)
        rows[i].flags = U8(set, 7 + i * 8);
}

/* the weapons chosen in the menu become the set of the map */
void sub_314210(WeaponChoice *choice)
{
    WeaponSet *set = weaponSetGet();
    int i, count = 0;

    for (i = 0; i < 10; i++) {
        set->slot[i].weapon = choice[i].weapon;
        set->slot[i].ammo = choice[i].ammo;
        count += choice[i].weapon != -1;
        U8(&set->slot[i], 3) = choice[i].unk08;
    }
    set->count = count;
}

void sub_3143C0(Menu *menu)
{
    flt_762D70 += (1.0f / (float)dword_4E8CEC) * dword_4E7948;
    if (!sub_71DE0(menu) && flt_762D70 > 2.0f)
        sub_312D60();
}

/* the modes a map can be played in */
void sub_314420(Menu *menu)
{
    int missing = sub_2FDB40();
    int i;

    sub_75B70(0xA800, 0, dword_52D43C[g_language][1], 0, 0);
    menu->unk218 = 1;
    sub_71B10(1, 1.5f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    for (i = 0; i < 15; i++) {
        SetupMode *setup = &dword_52D1D8[i];
        ModeInfo *mode = &dword_4D1F78[setup->mode];
        int bad = missing & mode->flags;

        if (setup->gameModes & (1 << dword_7844A8->gameMode)) {
            if (dword_762F34[i])
                bad = 0;
            if (bad) {
                sub_79D60(sub_3D7B0(mode->name), i, 0xC00, 0.0f, sub_313FA0, 0);
                sub_716D0(setup->help);
            } else {
                sub_78320(0, 0, 2);
                sub_792B0(sub_3D7B0(mode->name), i, 0x4000401, sub_71C60() - 5.0f, 0.0f, 0, 0);
                sub_716D0(setup->help);
                sub_792B0(sub_3D7B0(2786), i, 0x30000, 0.0f, 0.0f, sub_3126D0, sub_312610);
                sub_716D0(setup->helpOff);
                sub_78380();
            }
        }
    }
    sub_781A0();
    sub_75E70();
    sub_77320(dword_7BB1E8, menuTop());
}
