/* flags: /Ob1 */
/* Help of the map maker: the explanations of what is under the cursor or highlighted in a menu, and the screens with the
   controls and the lessons.
   /Ob1: 0x314E00 and 0x314FA0 call 0x314B70 in the original; without the flag it is inlined into them. */
#include "editor.h"
#include "menu.h"
#include "text.h"
#include "menu.h"
#include "lesson.h"
#include "menucalls.h"

extern MenuDef off_52D9F4[1];

#define NUM_HELP 272
#define NUM_ITEMS 80

typedef struct PadPicture PadPicture;
typedef struct HelpHandlers { void (*here)(void); void (*back)(void); } HelpHandlers;

extern int dword_52D9A0[10], dword_52D9C8[10];

extern char byte_47602C[];             /* "" */
extern HelpHandlers off_52D520[2];      /* 0 on the map, 1 in a menu */
extern int dword_52D530[NUM_HELP];      /* texts */
extern MenuDef off_52D980[1], off_52D990[1];
int dword_783B94;                /* an explanation is shown */

#define FOCUSED() menuGetFocused(dword_7BA260[dword_7BA9E0].root)

void  sub_74A60(int button, int);
int   sub_317C70(void);
char *sub_317CD0(void);
extern char unk_783BA0[];
void sub_3155F0(Menu *menu);

/* a row of the menu: a button and what it does */
#define HELP_ROW(button, text) { sub_79D60(button, -1, 0, 0.0f, 0, 0); sub_7D480(0, 0.0f); menuAddOption((int)(text)); }

/* the controls */
void sub_314650(Menu *menu)
{
    sub_71B10(1, 0.0f, 1, 1);
    sub_780E0(78.0f, 0);
    sub_71C50(0x100);
    HELP_ROW(sub_3D7B0(6485), sub_3D7B0(3379))
    HELP_ROW(sub_3D7B0(6483), sub_3D7B0(3378))
    HELP_ROW(sub_3D7B0(6486), sub_3D7B0(3377))
    HELP_ROW(sub_3D7B0(6484), sub_3D7B0(3376))
    HELP_ROW(sub_3D7B0(6493), sub_3D7B0(3382))
    HELP_ROW(sub_3D7B0(6494), sub_3D7B0(3383))
    HELP_ROW("\x0b" "S", sub_3D7B0(6706))
    HELP_ROW(byte_47602C, byte_47602C)
    HELP_ROW(sub_3D7B0(6498), sub_3D7B0(3103))
    HELP_ROW("\x0b" "A", sub_3D7B0(3384))
    HELP_ROW(byte_47602C, byte_47602C)
    HELP_ROW(sub_3D7B0(6082), sub_3D7B0(3388))
    HELP_ROW(sub_3D7B0(6085), sub_3D7B0(3389))
    HELP_ROW(sub_3D7B0(6495), sub_3D7B0(3381))
    HELP_ROW(sub_3D7B0(6496), sub_3D7B0(3380))
    HELP_ROW("\x0b" "D", sub_3D7B0(3387))
    HELP_ROW(byte_47602C, byte_47602C)
    HELP_ROW(sub_3D7B0(6497), sub_3D7B0(3103))
    sub_781A0();
}

void sub_314A30(Menu *menu)
{
    if (menu->buttons & 0xFFFF)
        menu->onSelect(menu);
}

void sub_314A50(Menu *menu)
{
    float x = menu->unkB0 * 0.44f + menu->unkA8;
    float y = menu->unkB4 * 0.55f + menu->unkAC;

    sub_2E42F0(x, y, menu->alpha);
    sub_2E4290((PadPicture *)unk_783BA0, menu, 0, 1, x, y, 0.0f, 0.0f, 0.0f);
}

static __forceinline int inMenu(void)
{
    return (dword_7844A8->flags2 & 0x4044088) || FOCUSED() != dword_7842A8;
}

static void sub_314AC0(Menu *menu)
{
    dword_784010 = 16;
    sub_74990(menu, 1, sub_3D7B0(2728), 0, 0);
    sub_74990(menu, 0, sub_3D7B0(2730), 2, 0);
    sub_74910(menu, 2, 1);
    sub_74910(menu, 3, 1);
}

static void sub_314B20(void)
{
    dword_784010 = 16;
    sub_74A30(1, sub_3D7B0(2728), 0, 0);
    sub_74A30(0, sub_3D7B0(2730), 2, 0);
}

static void sub_314B70(Menu *menu, int button, int enabled)
{
    if (menu && inMenu())
        sub_74910(menu, button, enabled);
    else
        sub_74A60(button, enabled);
}

void sub_314BD0(Menu *menu, int force)
{
    if (menu && menu->list) {
        int help = menu->list->unk18;

        if (help > -1 && help < NUM_HELP)
            sub_74910(menu, 0, 0);
    } else if (force) {
        sub_314B70(menu, 0, 0);
    }
}

static void sub_314C20(void)
{
    if (inMenu()) {
        Menu *menu = FOCUSED();

        sub_74860(menu, 0);
        sub_74860(menu, 1);
        sub_78980(menu);
    }
}

static void sub_314C90(void)
{
    Menu *menu = FOCUSED();

    if (!inMenu())
        sub_314B20();
    if (inMenu() && menu->def) {
        sub_314AC0(menu);
        if (menu->list) {
            int help = menu->list->unk18;

            if (help > -1 && help < NUM_HELP)
                sub_74910(menu, 0, 0);
        }
    }
}

int sub_314D60(void) { return dword_783B94; }

static void sub_314D70(int help)
{
    Menu *menu = FOCUSED();

    if (!dword_783B94) {
        dword_783B94 = 1;
        sub_7A270(menu, sub_3D7B0(dword_52D530[help]), 0);
    }
}

void sub_314DD0(void)
{
    int item = sub_317C70();

    if (item > -1 && item < NUM_ITEMS) {
        int help = word_524F58[item].help;

        if (help > -1 && help < NUM_HELP)
            sub_314D70(help);
    }
}

void sub_314E00(void)
{
    if (sub_317CD0()) {
        sub_314B70(0, 0, 0);
        sub_3356F0(7);
    } else {
        sub_335840(7);
    }
}

/* the menu whose highlighted item is explained */
static Menu *sub_314E30(void)
{
    Menu *menu = FOCUSED();

    while (menu->parent) {
        if (menu->list || menu->parent == dword_7BA260[dword_7BA9E0].root)
            return menu;
        menu = menu->parent;
    }
    return menu;
}

void sub_314E90(void)
{
    MenuItem *item = sub_314E30()->list;

    if (item) {
        int help = item->unk18;

        if (help > -1 && help < NUM_HELP)
            sub_314D70(help);
    }
}

void sub_314EC0(void) { FOCUSED(); }

void sub_314EE0(void) { off_52D520[inMenu()].back(); }

void sub_314F30(void) { off_52D520[inMenu()].here(); }

int sub_314F80(int help)
{
    sub_314D70(help);
    return 1;
}

void sub_314FA0(int help)
{
    sub_314B70(0, 0, 0);
    if (FOCUSED()->buttons & 0x10)
        sub_314D70(help);
}

int sub_314FE0(Menu *menu) { return menu->def == 0; }

int sub_314FF0(void)
{
    return !(dword_7844A8->flags & 0x200) && dword_7844A8->helpState != 1;
}

void sub_315020(Menu *menu)
{
    switch (menu->item) {
    case 0:
        sub_79B70(dword_7842A8, off_52D980);
        break;
    case 1:
        sub_79B70(dword_7842A8, off_52D990);
        break;
    }
}

void sub_315060(Menu *menu)
{
    sub_75B70(0x8800, 0, 40.0f, sub_315020, sub_361710);
    sub_71B10(2, 6.0f, 1, 1);
    sub_71C50(0x20000);
    menu->unk218 = 1;
    sub_79D60(sub_3D7B0(3390), 0, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3391), 1, 0, 0.0f, 0, 0);
    sub_77320(dword_7BB1E8, menuTop());
}

void sub_389B0(void);                   /* does nothing */

void sub_315140(Menu *menu)
{
    sub_75B70(0x8800, 0, 40.0f, sub_389B0, sub_361710);
    sub_71B10(2, 6.0f, 1, 1);
    sub_71C50(0x20000);
    menu->unk218 = 1;
    sub_79D60(sub_3D7B0(3392), 0, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3393), 1, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3394), 2, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3395), 3, 0, 0.0f, 0, 0);
    sub_77320(dword_7BB1E8, menuTop());
}

/* the pages of a lesson, linked in a ring */
void sub_315260(void)
{
    int i;

    dword_783B90->unk00 = 0;
    for (i = 0; i < 10; i++) {
        dword_783B90->page[i].title = dword_52D9A0[i];
        dword_783B90->page[i].text = dword_52D9C8[i];
        dword_783B90->page[i].id = i;
        dword_783B90->page[i].unk0C = -1;
        dword_783B90->page[i].link = "link";
    }
    for (i = 0; i < 9; i++)
        dword_783B90->page[i].next = dword_783B90->page[i + 1].id;
    dword_783B90->page[9].next = dword_783B90->page[0].id;
}

/* to the page of help that follows */
void sub_3155F0(Menu *menu)
{
    int next = dword_783B90->page[dword_783B90->unk00].unk0C;

    if (next != -1) {
        dword_783B90->unk00 = next;
        sub_78980(sub_79B70(dword_7842A8, off_52D9F4));
    } else {
        sub_7A7A0(menu);
    }
}

/* screen: a message by number */
void sub_315630(Menu *menu)
{
    int title = dword_783B90->page[dword_783B90->unk00].title;

    sub_75B70(0x8800, 0, 40.0f, 0, sub_361710);
    sub_71B10(2, 6.0f, 1, 1);
    sub_71C50(0x20000);
    menu->unk218 = 1;
    sub_79D60(sub_3D7B0(title), -1, 2308, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3431), -1, 256, 0.0f, sub_3155F0, 0);
    sub_77320(dword_7BB1E8, menuTop());
}

void sub_315720(Menu *menu)
{
    sub_2E0500((PadPicture *)unk_783BA0, 20.0f, 40.0f, 1, 2, 0);
    sub_75B70(0, 0, 95.0f, 0, sub_361710);
    sub_70F40(menu);
    sub_71E20();
    sub_314650(menu);
    sub_771D0(dword_7BB1E8);
    menu->unk218 |= 0x10;
    menu->unk64 -= 1.5f;
}

void sub_3157A0(void)
{
    dword_7844A8->helpState = 0;
    sub_314C20();
    sub_335840(7);
}

void sub_3157C0(void)
{
    Menu *menu = FOCUSED();

    if (!dword_783B94 && !(dword_7844A8->flags & 2)) {
        if (menu && inMenu())
            sub_74990(menu, 0, sub_3D7B0(2729), 0, 0);
        else
            sub_74A30(0, sub_3D7B0(2729), 0, 0);
    }
}

void sub_315870(void)
{
    if (!dword_783B94 && !(dword_7844A8->flags & 2)) {
        switch (dword_7844A8->helpState) {
        case 1:
            dword_7844A8->helpState = 0;
            sub_314C20();
            sub_335840(7);
            break;
        default:
            dword_7844A8->helpState = 1;
            break;
        }
        sub_73C80();
    }
}

/* what to do: 0 explain, 1 leave, 2 the explanation was closed, -1 nothing, -2 one is shown */
int sub_3158C0(void)
{
    Menu *menu = FOCUSED();

    if (menu && dword_783B94 && menu->state == 4)
        return 2;
    if (dword_783B94)
        return -2;
    if (FOCUSED()->buttons & 0x10)
        return 0;
    if (FOCUSED()->buttons & 0x20)
        return 1;
    return -1;
}

void sub_315960(void)
{
    switch (sub_3158C0()) {
    case 0:
        sub_314F30();
        break;
    case 1:
        dword_7844A8->helpState = 0;
        sub_314C20();
        sub_335840(7);
        break;
    case 2:
        dword_783B94 = 0;
        break;
    case -1:
        sub_314EE0();
        break;
    }
}

void sub_3159C0(void)
{
    sub_314C90();
    sub_315960();
}

/* one of the ten pages of help */
void sub_3159D0(Menu *menu)
{
    sub_315260();
    switch (menu->item) {
    case 0:
        dword_783B90->unk00 = 0;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    case 1:
        dword_783B90->unk00 = 1;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    case 2:
        dword_783B90->unk00 = 2;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    case 3:
        dword_783B90->unk00 = 3;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    case 4:
        dword_783B90->unk00 = 4;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    case 5:
        dword_783B90->unk00 = 5;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    case 6:
        dword_783B90->unk00 = 6;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    case 7:
        dword_783B90->unk00 = 7;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    case 8:
        dword_783B90->unk00 = 8;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    case 9:
        dword_783B90->unk00 = 9;
        sub_79B70(dword_7842A8, off_52D9F4);
        break;
    }
}
