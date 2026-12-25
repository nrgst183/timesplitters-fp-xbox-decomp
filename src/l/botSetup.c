#include <string.h>
#include "front.h"
#include "level.h"
#include "profile.h"
#include "menu.h"
#include "net.h"
#include "game.h"
#include "modes.h"
#include "panels.h"
#include "rules.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "frontvars.h"

void sub_71E00(void);

extern MenuDef off_523840[1];

/* which bot set, stage and rules a multiplayer game uses; the source depends on the kind of game (frontVars.kind) */



typedef struct { char unk00[2]; char unk02; char unk03[65]; } NetRules;

extern IdSet unk_761388;               /* received from the host */
extern unsigned char byte_5246DC;
extern MenuDef off_4E9A14[1], off_4E9A24[1], off_5238E0[1], off_523800[1];
extern MenuDef off_524578[1];
extern MenuDef off_523920[1], off_5237F0[1];

void   sub_2D2260(Menu *menu), sub_71E10(void);
extern int dword_7613E0;
void  sub_2CD1A0(Menu *menu), sub_2D67F0(Menu *menu), sub_2CC830(Menu *menu), sub_2CC810(Menu *menu), sub_2CC850(Menu *menu, MenuItem *item, Rect *rect), sub_2CAD20(Menu *menu), sub_2CAD80(Menu *menu, MenuItem *item, Rect *rect);
IdSet *sub_2BFF90(void);
int    sub_43850(int);
void   sub_2D4690(void), sub_2C71C0(Menu *, void *), sub_2CA1A0(Menu *menu);
extern MenuDef off_4E99C4[1], off_4E99D4[1];

void sub_2D2120(Menu *menu)
{
    if (menu->column == 2)
        sub_74910(menu, 0, 0);
    else
        sub_74910(menu, 0, 1);
}

/* screen: how many players, 1 to 4 */
void sub_2D2350(Menu *menu)
{
    sub_75B70(0x8000, 0, 40.0f, sub_2D2260, 0);
    sub_71E10();
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x32200);
    menu->unk218 = 3;
    sub_79D60(sub_3D7B0(1056), 1, 0, 0.0f, 0, 0);
    sub_71C70(sub_71630(), 1);
    sub_79D60(sub_3D7B0(1057), 2, 0, 0.0f, 0, 0);
    sub_71C70(sub_71630(), 1);
    sub_79D60(sub_3D7B0(1058), 3, 0, 0.0f, 0, 0);
    sub_71C70(sub_71630(), 1);
    sub_79D60(sub_3D7B0(1059), 4, 0, 0.0f, 0, 0);
    sub_71C70(sub_71630(), 1);
    sub_771D0(dword_7BB1E8);
    sub_77110(menu, dword_5236C4);
    menu->players = 0xF;
    dword_7613E0 = 0;
}

/* -1, or 0..1 when no pad has been touched for 45 seconds */
int sub_2D2490(void)
{
    int i;

    if (45 * dword_4E8CEC > 0) {
        for (i = 0; i < dword_5236C4; i++) {
            if (sub_43850(i)) {
                frontVars.idle = 45 * dword_4E8CEC;
                break;
            }
        }
        if (frontVars.idle-- == 0) {
            frontVars.idle = 45 * dword_4E8CEC;
            frontVars.back = 1;
            byte_5246DC++;
            if (byte_5246DC > 1)
                byte_5246DC = 1;
            return byte_5246DC;
        }
    }
    return -1;
}

void *sub_2D28F0(void)
{
    void *screen = 0;

    if (sub_35E970() == 1)
        screen = off_4E9A14;
    else if (sub_35E970() == 2)
        screen = off_4E9A24;
    else if (sub_35E970() == 3)
        screen = off_4E9A24;
    return screen;
}

void sub_2D2B90(void)
{
    if (onlineIsLive() && frontVars.kind == 7)
        sub_3A970(0, 0x20000, 0);
}

void sub_2D2BC0(int flags)
{
    frontVars.changed |= flags;
}

void sub_2D38C0(void)
{
    int old = frontVars.kind;

    frontVars.changed &= ~0x20000;
    if (dword_79094C == 101)
        frontVars.back = frontVars.kind;
    else if (netIsActive())
        frontVars.kind = 11;
    else
        frontVars.kind = dword_79094C == 106 ? 21 : 5;
    if (!netIsActive() || netIsHost()) {
        sub_2D2C70();
        if (frontVars.kind == 12 || frontVars.kind == 13 || frontVars.kind == 11) {
            frontVars.setup.unk02 = 0;
            if (netIsHost()) {
                unsigned char n = sub_352640() + 1;
                if (n == 0)
                    n = 1;
                sub_352650(n);
            }
            sub_356490((unsigned char *)&frontVars.setup);
        }
    }
    sub_658D0(&frontVars.setup);
    if (netIsActive())
        frontVars.kind = old;
}

void sub_2D39B0(Menu *menu)
{
    if (dword_5236C4 <= 1) {
        frontVars.kind = 7;
        sub_79860(dword_7613E4, off_523840, -1);
    }
}

void sub_2D39E0(IdSet *bots)
{
    int set = sub_2BFF30();

    if (netIsActive())
        unk_761388 = *bots;
    else if (set != 0 && set >= 10)
        *sub_2BFF90() = *bots;
}

IdSet *sub_2D3A30(int local)
{
    int set = sub_2BFF30();

    if (netIsActive() && (netIsClient() || dword_79094C <= 100) && !local)
        return &unk_761388;
    if (frontVars.kind == 6) {
        ModeDef *def = gameModeGetDef(frontVars.challenge);
        if (def->botSet != -1)
            return &unk_518BF8[def->botSet];
        return &def->bots;
    }
    if (set != 0) {
        if (frontVars.kind == 9 && byte_7DE455 == 10)
            return sub_2BE7C0();
        if (set < 10)
            return &unk_518BF8[set + 12];
        return sub_2BFF90();
    }
    if (frontVars.kind == 9 || (frontVars.kind == 11 || frontVars.kind == 13 || frontVars.kind == 12) && frontVars.setup.stage == 100)
        return sub_2BE7C0();
    return &unk_518BF8[sub_6A7B0(frontVars.setup.stage)->botSet];
}

int sub_2D3B00(int i)
{
    IdSet *bots = sub_2D3A30(0);

    if (i < 6) {
        if (bots->item[i] != -1 || dword_79094C > 100)
            return bots->item[i];
    }
    return 0;
}

/* a game over the network (guess) */
static __inline int isNetKind(void)
{
    if (frontVars.kind == 11 || frontVars.kind == 13 || frontVars.kind == 12)
        return 1;
    return 0;
}

/* on from the choice of the sets: over the network to the screen of the host or of a guest (guess) */
void sub_2D5E20(void)
{
    MenuDef *next;

    if (!isNetKind()) {
        sub_2D4690();
        return;
    }
    next = netIsHost() ? off_4E99C4 : off_4E99D4;
    sub_2D2C70();
    sub_79B70(dword_7613E4, next);
}

/* screen: which set, as sub_2C78F0 fills it (guess) */
void sub_2D5E70(Menu *menu)
{
    int flags = 0x4001A000;

    menu->title = sub_3D7B0(1033);
    menu->unk218 = 0x20;
    if (frontVars.kind != 12 && frontVars.kind != 13 && frontVars.kind != 11)
        flags = 0x4801A000;
    sub_75B70(flags, 0, 80.0f, 0, 0);
    sub_71E00();
    sub_71B10(1, 1.0f, 1, 1);
    sub_2C78F0(menu, 0, sub_2D5E20);
    sub_771D0(dword_7BB1E8);
    sub_2C71C0(menu, sub_69640());
}

void sub_2D5F10(Menu *menu)
{
    *(int *)dword_75FCF4 = 0x1010101;
    sub_2D4690();
    sub_79B70(dword_7613E4, off_5237F0);
}

/* a kind of game was chosen: stage 27 is for the rules 16 and 17, 38 for all others */
void sub_2D6190(Menu *menu)
{
    MenuItem *item = menu->list;

    if (item->id < 20) {
        frontVars.setup.rules = item->id;
        frontVars.setup.mode = dword_4D1F78[frontVars.setup.rules].mode;
        if (frontVars.setup.stage == 38 || frontVars.setup.stage == 27)
            frontVars.setup.stage = item->id == 16 || item->id == 17 ? 27 : 38;
        if (!isNetKind()) {
            if (frontVars.kind == 9) {
                if (frontVars.setup.rules == 2)
                    sub_2D4690();
                else
                    sub_79B70(dword_7613E4, off_523800);
            } else {
                sub_79B70(dword_7613E4, off_5238B0);
            }
        } else {
            sub_79B70(dword_7613E4, off_523800);
        }
    }
}

/* screen: the kinds of game (guess) */
void sub_2D6250(Menu *menu)
{
    int flags = 0xC000;

    if (frontVars.kind != 11 && frontVars.kind != 13 && frontVars.kind != 12)
        flags = 0x800C000;
    sub_75B70(flags, 0, 72.0f, 0, sub_2CA1A0);
    menu->title = sub_3D7B0(869);
    menu->unk218 = 0x21;
    sub_71BE0(1, 4.0f, 9.0f);
    sub_78050(0.0f, 3);
    sub_2C9F00(menu, 0, sub_2D6190);
    sub_781A0();
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

static __inline int isOpen(int level, int together)
{
    if (level == 0)
        return 1;
    return sub_1CD890(level, 1, together) != 0;
}

/* screen: how difficult; what is not open yet is dimmed */
void sub_2D62F0(Menu *menu)
{
    int together = dword_5236C4 > 1;

    sub_75B70(0x800A000, 0, 42.0f, sub_2CAD20, 0);
    menu->title = sub_3D7B0(1064);
    menu->unk218 = 0x50;
    sub_71B10(1, 2.3f, 1, 1);
    sub_71BE0(1, 9.0f, 0.0f);
    sub_71C50(0x22200);
    sub_79D60(sub_3D7B0(981), 0, 0, 0.0f, 0, sub_2CAD80);
    sub_71C70(sub_71630(), !sub_1CD890(frontVars.mission, 0, together));
    sub_79D60(sub_3D7B0(982), 1, 0, 0.0f, 0, sub_2CAD80);
    sub_71C70(sub_71630(), !sub_1CD890(frontVars.mission, 1, together));
    sub_79D60(sub_3D7B0(983), 2, 0, 0.0f, 0, sub_2CAD80);
    sub_71C70(sub_71630(), !sub_1CD890(frontVars.mission, 2, together));
    sub_771D0(dword_7BB1E8);
    sub_770E0(menu, isOpen(frontVars.mission, dword_5236C4 > 1));
}

/* screen to return to after a game */
void *sub_2D6490(void)
{
    if (onlineIsLive()) {
        if (sub_35E970() == 1)
            return off_4E9A14;
        if (sub_35E970() == 2 || sub_35E970() == 3)
            return off_4E9A24;
    }
    switch (frontVars.back) {
    case 15:
        return off_524598;
    case 4:
        return off_5238E0;
    case 9:
        if (frontVars.setup.rules == 2)
            return off_523890;
    case 5:
        return off_523800;
    case 6:
    case 7:
        return off_523860;
    case 8:
        return off_523830;
    case 14:
        return off_523920;
    case 10:
    case 16:
        return off_524578;
    }
    return 0;
}

/* screen: whose cheats (guess), and what to do with them */
void sub_2D6810(Menu *menu)
{
    int i;

    sub_75B70(0x8000, sub_3D7B0(986), 75.0f, 0, sub_2CD1A0);
    menu->unk218 = 8;
    sub_71B10(1, 1.3f, 1, 1);
    sub_71C50(0x22200);
    if (dword_5236C4 > 1) {
        sub_79D60(sub_3D7B0(924), 0, 0, 0.0f, 0, 0);
        sub_7D480(0, 0.0f);
        for (i = 0; i < dword_5236C4; i++)
            menuAddOption((int)sub_69720(i));
        sub_75430(sub_71630(), frontVars.profile);
    } else {
        sub_79D60(sub_3D7B0(924), 0, 4, 0.0f, 0, 0);
        sub_7D480(0x400000, 0.0f);
        menuAddOption((int)sub_69720(0));
    }
    sub_79710(0);
    sub_79D60(sub_3D7B0(1037), -1, 0, 0.0f, sub_2D67F0, 0);
    sub_79D60(sub_3D7B0(1036), -1, 0, 0.0f, sub_2CC830, 0);
    sub_79D60(sub_3D7B0(1038), -1, 0, 0.0f, sub_2CC810, 0);
    sub_79710(0);
    sub_793E0(0, 30.0f, sub_2CC850);
    sub_771D0(dword_7BB1E8);
}

/* number of players: 1 to 4 pads */
void sub_2D6D50(Menu *menu)
{
    int pads = padUpdateMapping();
    int i;

    for (i = 0; i < 4; i++) {
        MenuItem *item = menuFindItem(menu, i + 1);
        sub_71C70(item, i >= pads || frontVars.titleState == 0);
        if (i >= pads && i != 0) {
            item->flags |= 4;
            if (item == sub_71A60(menu))
                sub_77110(menu, 1);
        } else {
            item->flags &= ~4;
        }
    }
    if (!sub_71DE0(menu)) {
        if (sub_2D2490() > 0) {
            frontVars.kind = 1;
            sub_79B70(dword_7613E4, off_5236DC);
        }
    }
}
