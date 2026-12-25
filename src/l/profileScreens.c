#include <string.h>
#include "front.h"
#include "menu.h"
#include "profile.h"
#include "text.h"
#include "game.h"
#include "level.h"
#include "menuadd.h"
#include "panels.h"
#include "rules.h"
#include "menucalls.h"
#include "frontvars.h"

void sub_2CE160(Menu *menu, MenuItem *item, Rect *rect);
void sub_2CE250(Menu *menu, MenuItem *item, Rect *rect);

int sub_1CD560(int feature);
void sub_191DB0(Menu *menu, int a2);

/* profile editing screens; frontVars.profile is the profile's player slot */


extern MenuDef off_523910[1];
void  sub_2CBE50(void), sub_2CBEE0(Menu *menu, MenuItem *item);
int   sub_1CD120(void);
extern char byte_47602C[];
extern MenuDef off_52377C[1], off_523930[1], off_524488[1], off_5244A8[1];
void  sub_2CBFA0(Menu *menu), sub_2CBE10(Menu *menu), sub_2CBE30(Menu *menu), sub_2CBEC0(Menu *menu);

void  sub_1CD0D0(int cheat), sub_1CD0F0(int cheat);
void  sub_2E8C00(void), sub_2E7DF0(void);

int sub_2CBCE0(void)
{
    PlayerSettings *saved = sub_69620(frontVars.profile);

    return memcmp(saved, &dword_7BA260[dword_7BA9E0].controls, sizeof(PlayerSettings)) != 0;
}

void sub_2CBD20(void)
{
    *sub_69620(frontVars.profile) = dword_7BA260[dword_7BA9E0].controls;
    frontVars.changed |= 0x10000;
    sub_79B70(dword_7613E4, off_523910);
}

/* to the layout screen */
void sub_2CBD80(void)
{
    sub_2E8C00();
    sub_2E7DF0();
    sub_79B70(dword_7613E4, off_524A20);
}

/* anything changed that matters? */
int sub_2CBDA0(void)
{
    PlayerSettings *saved = sub_69620(frontVars.profile);

    if (dword_7BA260[dword_7BA9E0].controls.unk02 != saved->unk02 || dword_7BA260[dword_7BA9E0].controls.unk74 != saved->unk74
            || dword_7BA260[dword_7BA9E0].controls.unk68 != saved->unk68 || dword_7BA260[dword_7BA9E0].controls.unk78 != saved->unk78)
        return 1;
    return 0;
}

void sub_2CBE00(Menu *menu) { sub_2CBD20(); }

void sub_2CBE10(Menu *menu)
{
    sub_2C3300();
    sub_79B70(dword_7613E4, off_52377C);
}

void sub_2CBE30(Menu *menu)
{
    sub_79B70(dword_7613E4, off_523930);
}

void sub_2CBE50(void)
{
    dword_7BA260[dword_7BA9E0].controls = *sub_69620(frontVars.profile);
    dword_78963C = 0;
    playSound(3358);
    sub_79B70(dword_7613E4, off_524A40);
}

void sub_2CBEC0(Menu *menu)
{
    sub_191DB0(dword_7613E4, 0);
}

void sub_2CBEE0(Menu *menu, MenuItem *item)
{
    frontVars.profile = item->current;
}

void sub_2CBF00(Menu *menu)
{
    MenuItem *item;

    if (!sub_71DE0(menu)) {
        item = menuFindItem(menu, 1);
        if (item)
            item->text = sub_3D7B0((sub_69750(frontVars.profile) != 11) + 3750);
        item = menuFindItem(menu, 2);
        if (item)
            sub_75430(item, sub_69900(frontVars.profile)->unk004);
    }
    if (menu->item == 0)
        sub_74910(menu, 0, 1);
    else
        sub_74910(menu, 0, 0);
}

void sub_2CBFA0(Menu *menu)
{
    frontVars.profile = 0;
    sub_193BB0(dword_7613E4, off_524598);
}

/* screen: the profile: its settings, cheats, and whose it is */
void sub_2CBFC0(Menu *menu)
{
    int i;

    sub_75B70(0x8008000, sub_3D7B0(1033), 70.0f, 0, sub_2CBFA0);
    menu->unk218 = 9;
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x32200);
    sub_79D60(sub_3D7B0(6191), -1, 0, 0.0f, sub_2CBE10, 0);
    if (sub_1CD120())
        sub_79D60(sub_3D7B0(6671), -1, 0, 0.0f, sub_2CBE30, 0);
    sub_79710(0);
    sub_71C50(0x26200);
    if (dword_5236C4 > 1) {
        sub_79D60(sub_3D7B0(924), 0, 0, 0.0f, 0, 0);
        sub_7D480(0xA000, 0.0f);
        for (i = 0; i < dword_5236C4; i++)
            menuAddOption((int)sub_69720(i));
        sub_71CF0(sub_71630(), sub_2CBEE0);
        sub_75430(sub_71630(), frontVars.profile);
    }
    sub_79D60(sub_3D7B0(6052), -1, 0, 0.0f, sub_2CBE50, 0);
    sub_79D60(byte_47602C, 1, 0, 0.0f, sub_2CBEC0, 0);
    sub_771D0(dword_7BB1E8);
}

void sub_2CC140(Menu *menu)
{
    frontVars.kind = 14;
    frontVars.unk1C = menu->item;
    sub_79B70(dword_7613E4, off_5236DC);
}

/* the cut-scenes that are unlocked */
void sub_2CC170(Menu *menu)
{
    int i, count = 0;

    for (i = 0; i < 20; i++)
        if (sub_1CD560(i))
            count++;
    sub_75B70(0x8002000, sub_3D7B0(6665), 55.0f, 0, 0);
    menu->unk218 = 1;
    sub_71B10(1, 2.0f, 1, 1);
    if (count) {
        sub_780E0(0.0f, 9);
        for (i = 0; i < 20; i++)
            if (sub_1CD560(i))
                sub_79D60(sub_3D7B0(dword_51FC30[i].unk08[1]), i, 0x32200, 0.0f, sub_2CC140, 0);
        sub_781A0();
        sub_74A00(0, sub_3D7B0(6694), 0, 0);
    } else
        sub_79D60(sub_3D7B0(6652), -1, 0x32A04, 2.0f, 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_74A00(2, sub_3D7B0(986), 0, 0);
    sub_771D0(dword_7BB1E8);
}

/* cheats: 0 and 1 share an item with three settings, the others are on/off */
void sub_2CC2C0(Menu *menu)
{
    MenuItem *item;
    int i;

    item = menuFindItem(menu, 0);
    if (item) {
        item->current = 0;
        if ((dword_790954 & 2) && sub_1CD940(1)) {
            item->current = 1;
        } else if ((dword_790954 & 1) && sub_1CD940(0)) {
            item->current = 1;
            if (sub_1CD940(1))
                item->current = 2;
        }
    }
    for (i = 2; i < 13; i++) {
        item = menuFindItem(menu, i);
        if (item)
            item->current = (dword_790954 & (1 << i)) && sub_1CD940(i);
    }
}

void sub_2CC390(Menu *menu)
{
    MenuItem *item;
    int i;

    item = menuFindItem(menu, 0);
    sub_1CD0F0(0);
    sub_1CD0F0(1);
    if (item) {
        int value = item->current;
        if (value == 1) {
            if (sub_1CD940(value))
                sub_1CD0D0(value);
            else
                sub_1CD0D0(0);
        } else if (value == 2) {
            sub_1CD0D0(0);
        }
    }
    for (i = 2; i < 13; i++) {
        item = menuFindItem(menu, i);
        if (item) {
            if (item->current == 1)
                sub_1CD0D0(i);
            else
                sub_1CD0F0(i);
        }
    }
    sub_2CC2C0(menu);
}

/* screen: the cheats that are unlocked */
void sub_2CC420(Menu *menu)
{
    int i;

    sub_75B70(0x48002000, sub_3D7B0(6671), 70.0f, 0, 0);
    menu->unk218 = 9;
    sub_71E00();
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x22000);
    if (sub_1CD940(0) || sub_1CD940(1)) {
        sub_79D60(sub_3D7B0(6677), 0, 0, 0.0f, 0, 0);
        sub_7D480(0, 0.0f);
        menuAddOption((int)sub_3D7B0(6679));
        if (sub_1CD940(1))
            menuAddOption((int)sub_3D7B0(6678));
        if (sub_1CD940(0))
            menuAddOption((int)sub_3D7B0(6680));
    }
    for (i = 0; i < 13; i++) {
        if (sub_1CD940(i) && i != 0 && i != 1 && i != 12) {
            sub_79D60(sub_3D7B0(dword_4FCC80[i].nameId), i, 0, 0.0f, 0, 0);
            sub_7D480(0, 0.0f);
            menuAddOnOff();
        }
    }
    sub_771D0(dword_7BB1E8);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    if (dword_79094C > 100)
        sub_74A00(2, sub_3D7B0(986), 0, 0);
    sub_2CC2C0(menu);
}

void sub_2CC810(Menu *menu)
{
    sub_79B70(dword_7613E4, off_5244A8);
}

void sub_2CC830(Menu *menu)
{
    sub_79B70(dword_7613E4, off_524488);
}

void sub_2CD150(Menu *menu)
{
    if (!sub_71DE0(menu)) {
        frontVars.profile = menuFindItem(menu, 0)->current;
        if (menu->item == 0)
            sub_74910(menu, 0, 1);
        else
            sub_74910(menu, 0, 0);
    }
}

void sub_2CD1A0(Menu *unused)
{
    if (((Menu *)sub_79C00(dword_7613E4))->def != off_523910)
        frontVars.profile = 0;
}

/* medals won */
int sub_2CE120(void)
{
    int i, count = 0;

    for (i = 0; i < 59; i++)
        if (sub_69900(frontVars.profile)->totals.medals[i])
            count++;
    return count;
}

/* the medals of a profile */
void sub_2CE460(Menu *menu)
{
    float height;
    int medals = sub_2CE120();

    if (medals)
        height = ((float)medals + 1.0f) * 5.0f;
    else
        height = 15.0f;
    if (height > 50.0f) {
        height = 50.0f;
        sub_75B70(0x200C, sub_3D7B0(1205), 70.0f, 0, 0);
    } else
        sub_75B70(0x2000, sub_3D7B0(1205), 70.0f, 0, 0);
    menu->unk218 = 8;
    sub_79D60(sub_69720(frontVars.profile), -1, 0x4604, 2.0f, 0, sub_2CE160);
    sub_79710(1);
    menu->unk6C = menu->unk68;
    sub_793E0(1, height, sub_2CE250);
    menu->unk70 = menu->unk6C + height;
    sub_771D0(dword_7BB1E8);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
}
