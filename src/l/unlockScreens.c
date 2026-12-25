#include <string.h>
#include "front.h"
#include "profile.h"
#include "menu.h"
#include "level.h"
#include "weapons.h"
#include "modes.h"
#include "game.h"
#include "menuadd.h"
#include "actors.h"
#include "panels.h"
#include "rules.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "frontvars.h"

extern int off_524478[];
void sub_2CD1D0(int player);

/* end-of-game list of newly unlocked things: the unlock state is recorded before the game
   and compared afterwards. At most ten lines are shown. */

extern int   dword_75FD88;                  /* first line shown */
extern int   dword_761260;
extern int   dword_75FD08[16], dword_75F8A0[], dword_761268[70], dword_75FC50[10], dword_76002C[7], dword_75FCC0[13];
extern int   dword_78AEC0[10], dword_78AE80[10];    /* caption and name of each line */
extern float dword_7613F4;

void  sub_2CB590(Menu *menu, MenuItem *item, Rect *rect);
extern float dword_75FB4C;

int sub_2CB1E0(void)
{
    return sub_69930(0, frontVars.challenge)->value > dword_761260;
}

void sub_2CB210(void)
{
    int i;

    dword_75FD88 = 0;
    dword_761260 = sub_69930(0, frontVars.challenge)->value;
    for (i = 0; i < 16; i++)
        dword_75FD08[i] = sub_1CD9F0(i);
    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++)
        dword_75F8A0[i] = sub_1CD980(unk_521A18[i].id, unk_521A18[i].group);
    for (i = 0; i < 70; i++)
        dword_761268[i] = sub_1CD9D0(i);
    for (i = 0; i < 10; i++)
        dword_75FC50[i] = sub_1CD2A0(i + 1);
    for (i = 0; i < 7; i++)
        dword_76002C[i] = sub_1CDA20(i);
    for (i = 0; i < 13; i++)
        dword_75FCC0[i] = sub_1CD940(i);
}

int sub_2CB300(int line)
{
    int i, count = 0;

    for (i = 0; i < 16; i++) {
        if (dword_75FD08[i] != sub_1CD9F0(i) && line < 10) {
            dword_78AEC0[line] = 3727;
            dword_78AE80[line] = dword_4D2388[i].name;
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB360(int line)
{
    int i, count = 0;

    for (i = 0; i < 10; i++) {
        if (dword_75FC50[i] != sub_1CD2A0(i + 1) && line < 10) {
            dword_78AEC0[line] = 3730;
            dword_78AE80[line] = word_53EBCC[i];
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB3C0(int line)
{
    int i, count = 0;

    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++) {
        if (dword_75F8A0[i] != sub_1CD980(unk_521A18[i].id, unk_521A18[i].group) && line < 10) {
            dword_78AEC0[line] = 3728;
            dword_78AE80[line] = sub_2BE300(i);
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB430(int line)
{
    int i, count = 0;

    for (i = 0; i < 7; i++) {
        if (dword_76002C[i] != sub_1CDA20(i) && line < 10) {
            dword_78AEC0[line] = 3729;
            dword_78AE80[line] = sub_22E070(i)->nameId;
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB490(int line)
{
    int i, count = 0;

    for (i = 0; i < 13; i++) {
        if (dword_75FCC0[i] != sub_1CD940(i) && line < 10) {
            dword_78AEC0[line] = 3726;
            dword_78AE80[line] = dword_4FCC80[i].nameId;
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB4F0(int line)
{
    int i, count = 0;

    for (i = 0; i < 70; i++) {
        if (dword_761268[i] != sub_1CD9D0(i) && line < 10) {
            dword_78AEC0[line] = 6662;
            dword_78AE80[line] = dword_4FB190[i].name;
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB550(void)
{
    int count = sub_2CB300(0);

    count += sub_2CB360(count);
    count += sub_2CB3C0(count);
    count += sub_2CB430(count);
    count += sub_2CB490(count);
    count += sub_2CB4F0(count);
    return count;
}

/* next three lines, or leave */
void sub_2CBAF0(Menu *menu)
{
    dword_75FD88 += 3;
    if (dword_75FD88 >= sub_2CB550())
        sub_79B70(dword_7613E4, off_5236DC);
    else
        sub_78980(menu);
}

void sub_2CBB60(Menu *menu)
{
    dword_7613F4 += dword_4E7948 * (1.0f / dword_4E8CEC);
    if (dword_7613F4 > 5.0f)
        sub_2CBAF0(menu);
}

/* screen: what was unlocked, three lines at a time */
void sub_2CBBA0(Menu *menu)
{
    int count = sub_2CB550();
    int i;

    dword_7613F4 = 0.0f;
    sub_75B70(0x100000, sub_3D7B0(5739), 54.6f, sub_2CBAF0, 0);
    menu->unk218 = 1;
    sub_71C50(0x10C04);
    sub_795B0(3.0f);
    for (i = 0; i < 3; i++) {
        if (dword_75FD88 + i < count) {
            sub_79D60(sub_3D7B0(dword_78AEC0[dword_75FD88 + i]), -1, 0x22000, 0.5f, 0, 0);
            sub_79D60(sub_3D7B0(dword_78AE80[dword_75FD88 + i]), -1, 0x20000, 0.5f, 0, 0);
            sub_795B0(0.5f);
        }
    }
    sub_795B0(3.0f);
    sub_771D0(dword_7BB1E8);
    sub_70F50(menu, 0.0f, 0.6f, 0.25f, 0.25f);
}

void sub_2D6550(Menu *menu)
{
    dword_75FD88 += 3;
    if (dword_75FD88 >= sub_2CB550())
        sub_79B70(dword_7613E4, sub_2D6490());
    else
        sub_78980(menu);
}

/* what a challenge or a game has unlocked, with the medal of the challenge */
void sub_2D65C0(Menu *menu)
{
    int count = sub_2CB550();
    int i;

    sub_75B70(0x100000, sub_3D7B0((count != 0) + 5738), 54.6f, sub_2D6550, 0);
    menu->unk218 = 1;
    sub_71C50(0x10C04);
    if (frontVars.back == 4) {
        sub_795B0(3.0f);
    } else {
        ModeDef *def = gameModeGetDef(frontVars.challenge);

        sub_71BE0(1, 1.0f, 1.0f);
        sub_79D60(sub_3D7B0(def->nameId), -1, 0x2000, 1.0f, 0, 0);
        sub_793E0(0, 6.0f, sub_2CB590);
        if (count)
            sub_78540();
    }
    for (i = 0; i < 3; i++) {
        if (dword_75FD88 + i < count) {
            sub_79D60(sub_3D7B0(dword_78AEC0[dword_75FD88 + i]), -1, 0x22000, 0.5f, 0, 0);
            sub_79D60(sub_3D7B0(dword_78AE80[dword_75FD88 + i]), -1, 0x20000, 0.5f, 0, 0);
            sub_795B0(0.5f);
        }
    }
    if (frontVars.back == 4)
        sub_795B0(3.0f);
    sub_74A00(0, sub_3D7B0(856), 0, 0);
    if (frontVars.back != 4) {
        sub_772E0(dword_7BB1E8, 40.0f);
        sub_77190(dword_7BB1E8);
    } else {
        sub_771D0(dword_7BB1E8);
    }
    if (dword_79094C != 102) {
        if (dword_760048) {
            propFree(dword_760048);
            dword_760048 = 0;
        }
        dword_75FB4C = 0.0f;
    }
    sub_70F20(menu, sub_2BFBF0);
}

void sub_2D67F0(Menu *menu)
{
    sub_2CD1D0(frontVars.profile);
    sub_79B70(dword_7613E4, off_524478);
}
