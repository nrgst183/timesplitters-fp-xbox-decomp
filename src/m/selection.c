/* What is selected in the map maker, for the help and the editor's menus. */
#include "editor.h"
#include "text.h"
#include "menuadd.h"
#include "menu.h"
#include "mapcalls.h"

extern MenuDef off_52DE4C[1];

typedef struct SelectionKind {
    char *(*name)(void);
    int   (*item)(void);        /* number in word_524F58, -1 = none */
} SelectionKind;

extern SelectionKind off_52DE2C[4];     /* 0 item, 1 zone, 2 object, 3 tile */
int dword_783B8C;

void  sub_319090(Menu *menu);
void sub_325C90(void), sub_325D60(void), sub_325F60(void);
int  sub_321E10(int group), sub_321E60(void), sub_321EF0(int objective), sub_321F20(int objective);
int sub_322200(void);
char *sub_322260(void);
void sub_321E80(Menu *menu);

char *sub_317B40(void)
{
    MapItem *item = dword_7844A8->selItem;

    return sub_3D7B0(word_524F58[item->type].text);
}

int sub_317B70(void) { return dword_7844A8->selItem->type; }

char *sub_317B80(void)
{
    char *result = 0;

    switch (dword_7844A8->list[0].entry[dword_7844A8->selZone].kind) {
    case 0:
        result = sub_3D7B0(word_524F58[70].text);
        break;
    case 1:
        result = sub_3D7B0(word_524F58[71].text);
        break;
    }
    return result;
}

int sub_317BD0(void)
{
    int result = -1;

    switch (dword_7844A8->list[0].entry[dword_7844A8->selZone].kind) {
    case 0:
        result = 70;
        break;
    case 1:
        result = 71;
        break;
    }
    return result;
}

char *sub_317C00(void)
{
    int i = dword_7844A8->selObject;

    if (i > dword_7844A8->numObjects)
        i >>= 16;
    return dword_7844A8->objects[i].name;
}

int sub_317C30(void) { return 56; }

char *sub_317C40(void)
{
    MapTile *tile = dword_7844A8->selTile;

    return sub_3D7B0(dword_529510[tile->type].unk08);
}

static __inline int selectionKind(void)
{
    int kind = -1;

    if (dword_7844A8->selItem)
        kind = 0;
    else if (dword_7844A8->selZone > -1 && dword_7844A8->screen == 1)
        kind = 1;
    else if (dword_7844A8->selObject > -1 && dword_7844A8->screen == 3)
        kind = 2;
    return kind;
}

int sub_317C70(void)
{
    int kind = selectionKind();
    int result = -1;

    if (kind != -1)
        result = off_52DE2C[kind].item();
    return result;
}

char *sub_317CD0(void)
{
    int kind = selectionKind();
    char *result = 0;

    if (kind != -1)
        result = off_52DE2C[kind].name();
    return result;
}

void sub_317D30(void) { sub_79B70(dword_7842A8, off_52EA58); }

void sub_317D50(Menu *menu)
{
    sub_325C90();
    sub_325D60();
    sub_2FB3C0(menu);
}

int sub_317D60(void) { return dword_783B8C; }

/* menu for the settings of an objective's timer or counter: item 67 */
void sub_317D70(Menu *menu)
{
    MapItem *item = dword_7844A8->selItem;
    int objective = -1;
    int *settings;
    char *name;
    int newId, nextId, group;
    void (*newScreen)(Menu *), (*next)(Menu *);

    if (item && item->type == 67)
        settings = item->unk18;
    else
        settings = (int *)sub_322260();
    if (item && item->type == 67) {
        dword_783B8C = (int)item;
        if (item->type == 67 && !sub_321E10(item->variant))
            sub_325F60();
    }
    group = sub_322200();
    if (group != -1) {
        EditorObjective *o;

        objective = sub_322190(group);
        if (objective <= -1 || (o = &dword_7844A8->objectives[objective], name = dword_7844A8->actions[o->results[0]].name, o->numResults < 1))
            name = sub_3D7B0(2837);
    } else {
        name = sub_3D7B0(2837);
    }
    if (sub_321F20(objective) && sub_321E60()) {
        newId = 0;
        newScreen = sub_326280;
    } else if (!sub_321E60()) {
        newId = -1;
        newScreen = sub_321E80;
    } else {
        newId = -1;
        newScreen = (void (*)(Menu *))sub_317D30;
    }
    if (sub_321EF0(objective) && dword_7844A8->objectives[objective].conditions.count == 1) {
        nextId = 2;
        next = sub_326280;
    } else {
        nextId = -1;
        next = sub_317D50;
    }
    sub_75B70(0xA400, 0, 50.0f, 0, next);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_79DE0(sub_3D7B0(2846), -1, 0, 0, 0);
    sub_7D4A0(0x800, 0.0f);
    sub_716D0(134);
    menuAddOptionValue((int)sub_3D7B0(2847), 0);
    menuAddOptionValue((int)sub_3D7B0(2848), 1);
    menuBindValue(&settings[0]);
    sub_783D0();
    sub_79DE0(sub_3D7B0(2843), -1, 0, 0, 0);
    sub_7D4A0(0x800, 0.0f);
    sub_716D0(133);
    menuAddOptionValue((int)sub_3D7B0(2844), 0);
    menuAddOptionValue((int)sub_3D7B0(2845), 1);
    menuBindValue(&settings[1]);
    sub_783D0();
    sub_79DE0(sub_3D7B0(2841), -1, settings[2] == 0, 0, 0);
    sub_7D5E0(0, 0.0f, &settings[4], 0, 60, 1, 0, 32);
    sub_716D0(131);
    sub_79D60(sub_3D7B0(2839), -1, 0x800, 0.0f, 0, 0);
    sub_716D0(132);
    sub_7D4F0(0, 0.0f);
    menuBindBool(&settings[2]);
    sub_783D0();
    sub_79DE0(sub_3D7B0(2842), -1, settings[3] == 0, 0, 0);
    sub_7D5E0(0, 0.0f, &settings[5], 0, 60, 1, 0, 32);
    sub_716D0(131);
    sub_79D60(sub_3D7B0(2840), -1, 0x800, 0.0f, 0, 0);
    sub_716D0(132);
    sub_7D4F0(0, 0.0f);
    menuBindBool(&settings[3]);
    sub_783D0();
    sub_79460(sub_3D7B0(2838), -1, 0, 0, 0);
    sub_79D60(name, -1, 0x100800, 0.0f, 0, 0);
    sub_716D0(128);
    sub_783D0();
    sub_79D60(sub_3D7B0(2849), newId, 0x800, 0.0f, newScreen, 0);
    sub_716D0(129);
    sub_79D60(sub_3D7B0(2595), 1, sub_321F20(objective) ? 0x800 : 1, 0.0f, sub_326280, 0);
    sub_716D0(130);
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), nextId, 0x800, 2.0f, next, 0);
    sub_781A0();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
    sub_75E70();
}

void sub_318280(Menu *menu)
{
    if (dword_7844A8->selItem->type != 67)
        sub_2FB3C0(menu);
    else
        sub_79B70(dword_7842A8, off_52DE4C);
}

/* a path node was changed: with a wait it is of kind 54, without one of kind 53 */
void sub_3182B0(Menu *menu)
{
    MapItem old = *dword_7844A8->selItem;
    MapItem *item = dword_7844A8->selItem;

    if (!item->setting[7])
        item->setting[5] &= ~8;
    else
        item->setting[5] |= 8;
    if (dword_7844A8->selItem->type != 55)
        dword_7844A8->selItem->type = item->setting[6] ? 54 : 53;
    if (dword_7844A8->selItem->type != old.type && dword_7844A8->selItem->type == 54)
        sub_2FB930(5);
    if (sub_71880(menu, 0))
        sub_78980(menu);
}

/* menu for a camera, items 54 and 55 (guess): what it does and where it looks */
void sub_318350(Menu *menu)
{
    int *setting = dword_7844A8->selItem->setting;

    setting[7] = (setting[5] & 8) != 0;
    setting[6] = dword_7844A8->selItem->type == 54;
    setting[5] &= ~8;
    sub_75B70(0x8400, 0, 50.0f, 0, sub_2FB3C0);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);

    sub_79DE0(sub_3D7B0(2814), -1, 0, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(138);
    menuAddOptionValue((int)sub_3D7B0(2536), 4);
    menuAddOptionValue((int)sub_3D7B0(2537), 132);
    menuBindValue(&setting[5]);
    sub_783D0();

    sub_79DE0(sub_3D7B0(2540), -1, 0, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(139);
    menuAddOptionValue((int)sub_3D7B0(2542), 0);
    menuAddOptionValue((int)sub_3D7B0(1838), 1);
    menuAddOptionValue((int)sub_3D7B0(1839), 2);
    menuAddOptionValue((int)sub_3D7B0(1840), 3);
    menuAddOptionValue((int)sub_3D7B0(1841), 4);
    menuBindValue(&setting[3]);
    sub_783D0();

    sub_79DE0(sub_3D7B0(2541), -1, 0, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(140);
    menuAddOptionValue((int)sub_3D7B0(2542), 0);
    menuAddOptionValue((int)sub_3D7B0(1842), 1);
    menuAddOptionValue((int)sub_3D7B0(1843), 2);
    menuBindValue(&setting[4]);
    sub_783D0();

    if (dword_7844A8->selItem->type != 55) {
        sub_79DE0(sub_3D7B0(2830), -1, 0, 0, 0);
        sub_7D4A0(0, 0.0f);
        sub_716D0(141);
        menuAddOptionValue((int)sub_3D7B0(2850), 42);
        menuAddOptionValue((int)sub_3D7B0(2851), 64);
        menuAddOptionValue((int)sub_3D7B0(2852), 52);
        menuAddOptionValue((int)sub_3D7B0(2853), 16);
        menuAddOptionValue((int)sub_3D7B0(5980), 58);
        menuAddOptionValue((int)sub_3D7B0(5988), 4);
        menuAddOptionValue((int)sub_3D7B0(5993), 38);
        menuAddOptionValue((int)sub_3D7B0(5992), 11);
        menuBindValue(&setting[2]);
        sub_783D0();

        sub_79DE0(sub_3D7B0(2947), -1, 0, 0, 0);
        sub_7D4D0(0, 0.0f);
        menuAddOption((int)sub_3D7B0(2543));
        sub_716D0(142);
        menuAddOption((int)sub_3D7B0(2544));
        sub_716D0(143);
        menuBindBool(&setting[6]);
        sub_783D0();
    }

    sub_79D60(sub_3D7B0(2538), -1, 0x800, 0.0f, 0, 0);
    sub_7D4F0(0, 0.0f);
    sub_716D0(144);
    menuBindBool(&setting[7]);

    sub_79DE0(sub_3D7B0(2826), -1, 0, 0, 0);
    sub_7D680(0, 0.0f, 0, (int)sub_3D7B0(2504), (int)sub_3D7B0(2505));
    sub_716D0(145);
    menuBindPercent((float *)&setting[0], sub_71630());
    sub_783D0();

    sub_79DE0(sub_3D7B0(2827), -1, 0, 0, 0);
    sub_7D680(0, 0.0f, 0, (int)sub_3D7B0(2828), (int)sub_3D7B0(2829));
    sub_716D0(146);
    menuBindPercent((float *)&setting[1], sub_71630());
    sub_783D0();

    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_2FB3C0, 0);
    sub_781A0();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
    sub_75E70();
}

/* number of the only bit that is set, from 1; 0 when there is none */
static __inline int lowestBit(int n)
{
    int i = 0;

    if (n) {
        for (; n >= 1 << i; i++)
            if (n == 1 << i)
                return i + 1;
    }
    return 0;
}

/* menu for the settings of items 50 to 52: an angle and a choice by item */
void sub_3188C0(Menu *menu)
{
    int *setting = dword_7844A8->selItem->setting;

    sub_75B70(0x8400, 0, 50.0f, 0, sub_2FB3C0);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_79DE0(sub_3D7B0(2827), -1, 0, 0, 0);
    sub_7D680(0, 0.0f, 0, (int)sub_3D7B0(2828), (int)sub_3D7B0(2829));
    sub_716D0(147);
    menuBindPercent((float *)&setting[0], sub_71630());
    sub_783D0();
    sub_79DE0(sub_3D7B0(2830), -1, 0x8000800, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(148);
    if (dword_7844A8->selItem->type == 50) {
        menuAddOptionValue((int)sub_3D7B0(2850), 42);
        menuAddOptionValue((int)sub_3D7B0(2851), 64);
        menuAddOptionValue((int)sub_3D7B0(2852), 52);
    } else if (dword_7844A8->selItem->type == 51) {
        menuAddOptionValue((int)sub_3D7B0(2853), 16);
        menuAddOptionValue((int)sub_3D7B0(5980), 58);
        menuAddOptionValue((int)sub_3D7B0(2854), 22);
        menuAddOptionValue((int)sub_3D7B0(5982), 24);
        menuAddOptionValue((int)sub_3D7B0(5988), 4);
    } else if (dword_7844A8->selItem->type == 52) {
        menuAddOptionValue((int)sub_3D7B0(2857), 13);
    }
    menuBindValue(&setting[1]);
    sub_783D0();
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_2FB3C0, 0);
    sub_75E70();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
}

/* read the settings of the selected zone into those of the new item */
static void sub_318B60(int *setting)
{
    PlacedEntry *entry = &dword_7844A8->list[0].entry[dword_7844A8->selZone];

    setting[1] = (entry->unk09 & 2) ? 2 : 1;
    setting[4] = (entry->unk09 & 4) != 0;
    setting[3] = (entry->unk09 & 8) != 0;
    setting[2] = lowestBit(entry->unk08);
}

/* the settings of the new item go into the selected entry of the first list */
void sub_318AF0(Menu *menu)
{
    int *setting = dword_7844A8->newItem.setting;
    PlacedEntry *entry = &dword_7844A8->list[0].entry[dword_7844A8->selZone];

    if (sub_71880(menu, 0)) {
        entry->unk08 = setting[2] > 0 ? 1 << (setting[2] - 1) : 0;
        setting[3] = setting[3] ? 8 : 0;
        setting[4] = setting[4] ? 4 : 0;
        entry->unk09 = setting[1] | setting[4] | setting[3];
    }
}

/* menu for the settings of a zone (guess) */
void sub_318BE0(Menu *menu)
{
    int *setting = dword_7844A8->newItem.setting;
    int i;

    sub_318B60(setting);
    sub_75B70(0x8400, 0, 50.0f, 0, sub_2FB3C0);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);

    sub_79DE0(sub_3D7B0(2814), -1, 0, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(149);
    menuAddOptionValue((int)sub_3D7B0(6413), 2);
    menuAddOptionValue((int)sub_3D7B0(6414), 1);
    menuBindValue(&setting[1]);
    sub_783D0();

    sub_79DE0(sub_3D7B0(2689), -1, 0, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(150);
    menuAddOptionValue((int)sub_3D7B0(2692), 0);
    for (i = 1; i < 5; i++)
        menuAddOptionValue((int)sub_3D7B0(i + 2692), i);
    menuBindValue(&setting[2]);
    sub_783D0();

    sub_79D60(sub_3D7B0(2697), -1, 0x800, 0.0f, 0, 0);
    sub_7D4F0(0, 0.0f);
    sub_716D0(151);
    menuBindBool(&setting[3]);

    sub_79D60(sub_3D7B0(2698), -1, 0x800, 0.0f, 0, 0);
    sub_7D4F0(0, 0.0f);
    sub_716D0(152);
    menuBindBool(&setting[4]);

    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_2FB3C0, 0);
    sub_75E70();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
}

/* menu for two settings of the selected item */
void sub_318EA0(Menu *menu)
{
    int *setting = dword_7844A8->selItem->setting;

    sub_75B70(0x8400, 0, 50.0f, 0, sub_2FB3C0);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_79DE0(sub_3D7B0(2858), 1, 0, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(153);
    menuAddOptionValue((int)sub_3D7B0(2859), 0);
    menuAddOptionValue((int)sub_3D7B0(2860), 1);
    menuAddOptionValue((int)sub_3D7B0(2861), 2);
    menuAddOptionValue((int)sub_3D7B0(2862), 3);
    menuAddOptionValue((int)sub_3D7B0(2863), 4);
    menuBindValue(&setting[1]);
    sub_783D0();
    sub_79DE0(sub_3D7B0(2865), 2, 0, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(155);
    menuAddOptionValue((int)sub_3D7B0(2866), -1);
    menuAddOptionValue((int)sub_3D7B0(2867), 0);
    menuAddOptionValue((int)sub_3D7B0(2868), 1);
    menuBindValue(&setting[2]);
    sub_783D0();
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_2FB3C0, 0);
    sub_75E70();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
}

void sub_319090(Menu *menu)
{
    int *setting = dword_7844A8->selItem->setting;

    *setting = *setting == -1 ? 1 : *setting;
    sub_78980(menu);
}

/* menu for a number from 1 to 8 of the selected item, or for making one (guess) */
void sub_3190C0(Menu *menu)
{
    int *setting = dword_7844A8->selItem->setting;

    sub_75B70(0x8400, 0, 50.0f, 0, sub_2FB3C0);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    if (setting[0] != -1) {
        sub_79DE0(sub_3D7B0(2870), -1, 0, 0, 0);
        sub_7D5E0(0, 0.0f, &setting[0], 1, 8, 1, 0, 0);
        sub_716D0(156);
        sub_783D0();
    } else {
        sub_79D60(sub_3D7B0(2872), -1, 0x800, 0.0f, sub_319090, 0);
        sub_716D0(157);
    }
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_2FB3C0, 0);
    sub_75E70();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
}

/* menu for a number from 1 to 8 of the selected item */
void sub_3191F0(Menu *menu)
{
    int *setting = dword_7844A8->selItem->setting;

    sub_75B70(0x8400, 0, 50.0f, 0, sub_2FB3C0);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_79DE0(sub_3D7B0(2869), -1, 0x800, 0, 0);
    sub_7D5E0(0, 0.0f, &setting[0], 1, 8, 1, 0, 0);
    sub_716D0(158);
    sub_783D0();
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_2FB3C0, 0);
    sub_75E70();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
}

void sub_3192E0(Menu *menu)
{
    if (sub_71880(menu, 0))
        sub_78980(menu);
}

/* menu for the time of the selected item, 1 to 300, and whether it has one */
void sub_319300(Menu *menu)
{
    int *setting = dword_7844A8->selItem->setting;

    sub_75B70(0x8400, 0, 50.0f, 0, sub_2FB3C0);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_79DE0(sub_3D7B0(2875), -1, setting[0] != 0, 0, 0);
    sub_7D5E0(0, 0.0f, &setting[1], 1, 300, 1, 0, 0x20);
    sub_716D0(159);
    sub_783D0();
    sub_79D60(sub_3D7B0(2874), -1, 0x800, 0.0f, 0, 0);
    sub_7D4F0(0, 0.0f);
    sub_716D0(160);
    menuBindBool(&setting[0]);
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_2FB3C0, 0);
    sub_75E70();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
}
