/* flags: /Ob1 */
/* /Ob1: sub_78980, sub_78E50, sub_78FF0 and others call small functions of this file that /O2 alone would inline (sub_715E0, sub_775A0, sub_719A0,
   menuGetOption); those that are inlined in the original are marked __inline here. */
/* 0x070330-0x07D680: front end menus. Pages hold a linked list of items (+376), items a linked list of
   options (+216); g_menuTop/dword_7BB1E8 are the item being built and the active page. */
#include <string.h>
#include "padbutton.h"
#include "types.h"
#include "menu.h"
#include "draw.h"
#include "text.h"
#include "game.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "net.h"
#include "texture.h"
#include "uicalls.h"
#include "icons.h"
#include "menuadd.h"
#include "menulook.h"
#include "loading.h"
#include "rules.h"
#include "drawcalls.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "worldcalls.h"

extern MenuItem *dword_7BB200;
extern int       dword_7BA248;

void  sub_7D6D0(MenuOption *option);
float sub_801C0(MenuItem *);
extern char byte_7BAA00[2000];
void  sub_76EF0(Menu *page, MenuItem *item);
int   sub_76810(Menu *, int, int);
void  sub_78780(Menu *, int);
float *sub_78FF0(int, float, float, int);
float sub_74580(Menu *);
void sub_72340(float *, int, int);

extern int dword_6F73D8, dword_6F73DC, dword_6F73E4;
/* used by this file alone in the original; sub_74F70 shows it: the values it gives them wait behind a store through dword_7BB1DC */
static int dword_7018B0;
static int dword_4D8D74 = -1;                               /* a sound handle, -1 none */
static int dword_6F73EC;                                    /* number of the menu under construction, -1 none */
extern void *dword_6F73B4;
extern int dword_6FEBA8;
extern char unk_6FE928[5][128];                             /* the menus under construction; dword_7BB1E0 is the one in work */
static int dword_6FE920;                                    /* length of dword_7BB1DC */
extern MenuItem *dword_7BB1DC;
extern void *dword_7BB1D0;
extern MenuOption unk_6F73F0[1500];
int sub_229C0(void);
void sub_80B60(void), sub_7D820(MenuItem *item, Rect *r);
extern MenuItem *dword_7BB1D4;                              /* group of items being built */
static __inline void menuFlushItem(void);
static void sub_75B00(Menu *menu);
void sub_73110(Menu *menu, MenuItem *item, Rect *r);
void  menuFreePage(Menu *page), menuFreeItems(Menu *page);
int   sub_7B360(MenuItem *item, int test), sub_7B3B0(MenuItem *item);
void sub_79790();

static int sub_719A0(Menu *menu, MenuItem *item);
static __inline void menuSetFocus(Menu *menu, Menu *child);
void  menuSetScroll(void *p, float a);
static void sub_734E0(Menu *menu);
static void sub_775A0(Menu *menu, int all);
static int sub_75920(Menu *menu);
extern Menu unk_6FEBE8[20];                                 /* the menus that are open; id 0 = free */
extern int dword_7018AC;                                    /* pad that takes the menus with flag 0x1000000 */

int   sub_70C90(int *list, int value), sub_80430(int style), menuStyleGetState(void);
void sub_774E0(Menu *menu), sub_797F0();

MenuItem *sub_71A40(Menu *p, int a);
void sub_731B0(Menu *menu), sub_73750(Menu *menu), sub_73870(Menu *menu);
static void sub_71F30(Menu *menu);
void sub_800A0(Menu *menu, MenuItem *item), sub_7BD10(Menu *menu, Menu *page);
void sub_3DE30(void);
extern int dword_7BB1F0[4];                                 /* by player: when the buttons were read last, dword_7497B0 */

void *sub_70330(int load)
{
    if (!dword_6F73B4 && load) {
        dword_6F73B0 = 1;
        dword_6F73B4 = sub_6F960();
        dword_6F73B0 = 0;
    }
    return dword_6F73B4;
}

/* the language of the texts, from the setting of the console */
int sub_70360(void)
{
    dword_6F73DC = 0;
    g_language = 0;
    if (!dword_74CF60) {
        switch (sub_229C0()) {
        case 1:
            g_language = 1;
            break;
        case 2:
            g_language = 3;
            break;
        case 3:
            g_language = 2;
            break;
        case 4:
            g_language = 4;
            break;
        default:
            dword_6F73E4 = 0;
        case 0:
        case 5:
            g_language = 0;
            break;
        }
    }
    dword_6F73DC = 0;
    dword_6F73D8 = (dword_6F73E4 == 0) * 2 + 1;
    return dword_6F73D8;
}

void sub_70400(void) { sub_3DE30(); }

/* a picture that fills the view, with a dark bar above and below */
void sub_70660(void)
{
    int texture = texGetId(794);
    sub_1ED50(texture);
    sub_19D70(1);
    sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0, 0,
              g_texTable->info[texture].width, g_texTable->info[texture].height, 0x12287F);
    sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, (int)(dword_7E71C8->height * 0.15f), 0x7F);
    sub_1EFB0(dword_7E71C8->x0, (int)(dword_7E71C8->height * 0.88f), dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0x7F);
}

/* list of values: their number, the values (from 0x04) and a second value for each (from 0xF8) */
void sub_70C50(int *list)
{
    int i;
    for (i = 0; i < list[0]; i++) {
        F32(list, 0xF8 + i * 4) = 0.0f;
        S32(list, 0xF8 + i * 4) = 0;
    }
}

__inline int sub_70C90(int *list, int value)
{
    int i;
    if (list) {
        for (i = 0; i < list[0]; i++)
            if (list[1 + i] == value)
                return i;
    }
    return -1;
}

void sub_70CC0(int *list, void *def)
{
    list[1 + list[0]] = S32(def, 4);
    switch (list[61]) {
    case 0:
        list[62 + list[0]] = S32(def, 0x184);
        break;
    case 1:
        list[62 + list[0]] = S32(def, 0x88);
        break;
    }
    list[0]++;
}

/* let the sound of the menu fade out */
void sub_70D50(void)
{
    if (!dword_7018B0) {
        int handle = dword_4D8D74;
        sub_46570(&handle, 1.0f, 0.05f, 0);
        dword_7018B0 = 1;
    }
}

int sub_70D90(void) { return dword_4D8D74 < 0 || !sub_45540(dword_4D8D74); }

/* memory for the items and options of the menus */
void sub_70DB0(int a)
{
    dword_6FEBA8 = a;
    dword_6FE920 = dword_79094C == 102 ? 920 : dword_79094C == 101 ? 650 : 200;
    dword_7BB1DC = memAlloc((dword_6FE920 * sizeof(MenuItem) + 15) & ~15, 1);
    dword_7BB1D0 = memAlloc((dword_6FE920 * 24 + 15) & ~15, 1);
    sub_80B60();
}

/* begin the items of a menu; up to five menus can be under construction */
void sub_70E40(Menu *menu)
{
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    int n;

    dword_6F73EC++;
    if (dword_6F73EC >= 5) {
        dword_6F73EC--;
        return;
    }
    screenSetRect(player->colourB[0], player->colourB[1], player->colourB[2], player->colourB[3]);
    n = dword_6F73EC;
    dword_7BB1E0 = unk_6FE928[n];
    memset(dword_7BB1E0, 0, 128);
    FIELD(Menu *, dword_7BB1E0, 0) = menu;
    S32(dword_7BB1E0, 8) = 0;
    S32(dword_7BB1E0, 4) = 1;
    dword_7BB1E8 = menu;
    if (n > 0) {
        char *before = unk_6FE928[n - 1];
        S32(dword_7BB1E0, 0x6C) = (S32(before, 0x6C) + S32(before, 0x70)) % dword_6FE920;
    }
}

int sub_70EF0(void *p, int flags)
{
    if (flags & 0x100)
        return S32(PTR(p, 28), 76);
    if (flags & 0x200)
        return S32(PTR(p, 28), 68);
    return S32(PTR(p, 28), 72);
}

void sub_70F50(void *p, float a, float b, float c, float d)
{
    F32(PTR(p, 28), 52) = a;
    F32(PTR(p, 28), 56) = b;
    F32(PTR(p, 28), 60) = c;
    F32(PTR(p, 28), 64) = d;
}

void sub_70F90(float a, float b, float c, float d)
{
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    player->colourA[0] = a;
    player->colourA[1] = b;
    player->colourA[2] = c;
    player->colourA[3] = d;
}

void sub_70FD0(float a, float b, float c, float d)
{
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    player->colourB[0] = a;
    player->colourB[1] = b;
    player->colourB[2] = c;
    player->colourB[3] = d;
}

/* the cursor on the screen from its place in the menu, kept inside MenuPlayer.rect (floats); flag 2: it was moved back */
void sub_71050(MenuPlayer *player)
{
    player->cursorX = (dword_7BA038 * player->menuX) + dword_7BA180;
    player->cursorY = (dword_7BA188 * player->menuY) + dword_7BA184;
    if (player->limits.x0 > player->cursorX) {
        player->unk00 |= 2;
        player->cursorX = player->limits.x0;
        player->menuX = (player->cursorX - dword_7BA180) * dword_7BA18C;
    }
    if (player->cursorX > player->limits.x1) {
        player->unk00 |= 2;
        player->cursorX = player->limits.x1;
        player->menuX = (player->cursorX - dword_7BA180) * dword_7BA18C;
    }
    if (player->limits.y0 > player->cursorY) {
        player->unk00 |= 2;
        player->cursorY = player->limits.y0;
        player->menuY = (player->cursorY - dword_7BA184) * dword_7BA030;
    }
    if (player->cursorY > player->limits.y1) {
        player->unk00 |= 2;
        player->cursorY = player->limits.y1;
        player->menuY = (player->cursorY - dword_7BA184) * dword_7BA030;
    }
}

void sub_71140(float x, float y)
{
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    player->menuX = (x - dword_7BA180) * dword_7BA18C;
    player->menuY = (y - dword_7BA184) * dword_7BA030;
    sub_71050(player);
}

/* where the cursor is in a rectangle, 0 to 1 */
static __inline void menuKeepCursor(Menu *menu, Rect *r)
{
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    float v[2];
    v[0] = (player->cursorX - r->x0) / (r->x1 - r->x0);
    v[1] = (player->cursorY - r->y0) / (r->y1 - r->y0);
    menu->cursor[0] = v[0];
    menu->cursor[1] = v[1];
}

void sub_71190(Menu *menu, Rect *r) { menuKeepCursor(menu, r); }

static __inline int menuCursorIn(Rect *r)
{
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    return player->cursorX >= r->x0 && player->cursorX < r->x1 &&
           player->cursorY >= r->y0 && player->cursorY < r->y1;
}

int menuCursorInRect(Rect *r) { return menuCursorIn(r); }

int sub_71240(Menu *menu, int id, Rect *r)
{
    if (menu->unk190[1] == -1 || menu->unk190[1] == id)
        return menuCursorIn(r);
    return 0;
}

/* is the cursor on an item */
int sub_712A0(Menu *menu, MenuItem *item)
{
    Rect r;
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    Rect *box = &item->rect;
    if (item->flags & 4)
        return 0;
    if (player->cursorX >= box->x0 && player->cursorX < box->x1 && player->cursorY >= box->y0 && player->cursorY < box->y1)
        return 1;
    if (item->unkB4) {
        sub_7D820(item, &r);
        if (menuCursorIn(&r))
            return 1;
    }
    return 0;
}

/* the item under the cursor that is farthest to the left, and of these the highest */
MenuItem *sub_71360(Menu *menu)
{
    MenuItem *item, *found = 0;
    float x = 3.4028235e38f, y = 3.4028235e38f;

    for (item = menu->items; item; item = item->next) {
        if (sub_712A0(menu, item)) {
            if (!found || x - 0.001f > item->rect.x0 || (x + 0.001f >= item->rect.x0 && y - 0.001f > item->rect.y0)) {
                found = item;
                x = item->rect.x0;
                y = item->rect.y0;
            }
        }
    }
    return found;
}

void sub_71590(Rect *rect)
{
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    player->limits.x0 = rect->x0;
    player->limits.y0 = rect->y0;
    player->limits.x1 = rect->x1;
    player->limits.y1 = rect->y1;
}

/* a free item */
MenuItem *sub_715E0(void)
{
    int i;
    for (i = 0; i < dword_6FE920; i++) {
        MenuItem *item = &dword_7BB1DC[i];
        if (item->type == 0) {
            memset(item, 0, sizeof(*item));
            item->type = 4;
            item->id = -1;
            return item;
        }
    }
    return 0;
}

/* side at which an item stands: that of the menu unless its flags say otherwise */
void sub_71650(MenuItem *item)
{
    item->unk30 = dword_7BB1E8->style->unk04;
    if (item->flags & 0x1C000) {
        if (item->flags & 0x4000)
            item->unk30 = 0;
        else if (item->flags & 0x8000)
            item->unk30 = 1;
        else if (item->flags & 0x10000)
            item->unk30 = 2;
        item->flags &= ~0x1C000;
    }
    item->margin = dword_7BB1E8->marginLeft;
    if (item->unk30 == 1)
        item->margin = item->width - dword_7BB1E8->marginRight;
}

void sub_716D0(int a)
{
    MenuItem *item;
    if (dword_7BB1E8) {
        item = dword_7BB1E8->items;
        while (item->next)
            item = item->next;
        item->unk18 = a;
    }
}

char *sub_71700(char *text, int flags, float width)
{
    char *s = text;
    if (flags & 0x2000)
        s = textToUpper(text);
    return textWrap(s, width);
}

/* a free option */
static __inline MenuOption *menuNewOption(void)
{
    int i;
    for (i = 0; i < 1500; i++) {
        MenuOption *option = &unk_6F73F0[i];
        if (option->unk00 == 0) {
            memset(option, 0, sizeof(*option));
            option->unk00 = 6;
            option->value = -1;
            return option;
        }
    }
    return 0;
}

/* add an option at the end of an item's list */
int *sub_71750(void *p)
{
    MenuItem *item = p;
    MenuOption *last = item->options, *option;

    while (last && last->next)
        last = last->next;
    option = menuNewOption();
    if (option) {
        dword_7BB1E4 = option;
        if (last) {
            last->next = option;
            item->numOptions++;
        } else {
            item->options = option;
            item->numOptions++;
        }
        return (int *)option;
    }
    return 0;
}

__inline int *menuAddOption(int text)
{
    int *option = sub_71750(dword_7BB1D8);
    option[1] = text;
    sub_7D6D0((MenuOption *)option);
    return option;
}

MenuOption *menuAddOptionValue(int text, int value)
{
    MenuOption *option = (MenuOption *)sub_71750(dword_7BB1D8);
    option->unk04 = (char *)text;
    option->value = value;
    sub_7D6D0(option);
    return option;
}

void menuAddOnOff(void)
{
    menuAddOption((int)sub_3D7B0(6199));
    menuAddOption((int)sub_3D7B0(6198));
}

MenuOption *menuGetOption(MenuItem *item, int index)
{
    MenuOption *option;
    int i;
    if (item) {
        option = item->options;
        for (i = index; i > 0; i--)
            if (option)
                option = option->next;
        return option;
    }
    return 0;
}

MenuOption *menuFindOption(MenuItem *item, int value)
{
    MenuOption *option;
    if (!item)
        return 0;
    for (option = item->options; option; option = option->next)
        if (option->value == value)
            return option;
    return 0;
}

__inline MenuItem *menuFindItem(Menu *page, int id)
{
    MenuItem *item;
    for (item = page->items; item; item = item->next)
        if (item->id == id)
            return item;
    return 0;
}

/* nth item with this id */
__inline MenuItem *menuFindItemNth(Menu *page, int id, int n)
{
    MenuItem *item;
    for (item = page->items; item; item = item->next) {
        if (item->id == id) {
            if (n == 0)
                return item;
            n--;
        }
    }
    return 0;
}

void menuSetItemHidden(Menu *page, int id, int hidden)
{
    MenuItem *item = menuFindItem(page, id);
    if (item) {
        item->flags &= ~1;
        if (hidden)
            item->flags |= 1;
    }
}

void menuFreeItems(Menu *page)
{
    MenuItem *item;
    MenuOption *option;
    for (item = page->items; item; item = item->next) {
        item->type = 0;
        for (option = item->options; option; option = option->next)
            option->unk00 = 0;
    }
    page->items = 0;
    page->unk17C[0] = 0;
    page->unk17C[1] = 0;
}

/* has a menu an item that was changed; which: against the first (0) or the second (1) of the kept choices */
int sub_71880(Menu *menu, int which)
{
    MenuItem *item;
    for (item = menu->items; item; item = item->next) {
        if (item->flags2 & 8)
            return 1;
        if (item->numOptions > 0) {
            int current = item->current;
            int kept = -1;
            switch (which) {
            case 0:
                kept = item->unkD0;
                break;
            case 1:
                kept = item->unkD4;
                break;
            }
            if (current != kept)
                return 1;
        }
    }
    return 0;
}

static __inline int menuCanSelect(MenuItem *item) { return item->type == 4 || item->type == 7 || item->type == 8; }

/* the item in this row and column among those that can be selected */
MenuItem *sub_719D0(Menu *menu, int row, int column)
{
    MenuItem *item = menu->items;
    int i;
    if (row == -1)
        return 0;
    for (; item; item = (MenuItem *)item->unk08[0]) {
        if (row <= 0 && menuCanSelect(item))
            break;
        if (menuCanSelect(item))
            row--;
    }
    for (i = 0; i < column; i++)
        if (item && item->unk08[1])
            item = (MenuItem *)item->unk08[1];
    return item;
}

/* the highlighted item; while the menu is being built the one that will be */
MenuItem *sub_71A60(Menu *menu)
{
    if (dword_7BB1E0 && !S32(dword_7BB1E0, 4) && dword_7BB1E8 == menu) {
        MenuItem *item = menuFindItemNth(menu, S32(dword_7BB1E0, 0x5C), S32(dword_7BB1E0, 0x60));
        if (item)
            return item;
    }
    return menu->list;
}

Menu *sub_71AA0(Menu *menu, int id)
{
    while (menu) {
        if (menu->id == id)
            break;
        menu = menu->parent;
    }
    return menu;
}

void sub_71B10(int a, float b, int first, int second)
{
    if (first) {
        S32(dword_7BB1E0, 72) = a;
        F32(dword_7BB1E0, 80) = b;
    }
    if (second) {
        S32(dword_7BB1E0, 76) = a;
        F32(dword_7BB1E0, 84) = b;
    }
}

/* left and right end of the lines of the menu being built; own: these, otherwise those of its style */
__inline void sub_71B60(int own, float left, float right)
{
    if (own) {
        F32(dword_7BB1E0, 0x30) = 0.0f > left ? 0.0f : left;
        F32(dword_7BB1E0, 0x34) = right > dword_7BB1E8->width ? dword_7BB1E8->width : right;
    } else {
        F32(dword_7BB1E0, 0x30) = dword_7BB1E8->style->unk0C[0];
        F32(dword_7BB1E0, 0x34) = dword_7BB1E8->width - dword_7BB1E8->style->unk0C[2];
    }
}

/* the margins of its items, in the same way */
/* NONMATCHING: scratch registers from the second store on; differential test: SAME */
void sub_71BE0(int own, float left, float right)
{
    if (own) {
        dword_7BB1E8->marginLeft = 0.0f > left ? 0.0f : left;
        dword_7BB1E8->marginRight = 0.0f > right ? 0.0f : right;
    } else {
        dword_7BB1E8->marginLeft = dword_7BB1E8->style->unk1C;
        dword_7BB1E8->marginRight = dword_7BB1E8->style->unk20;
    }
}

/* how far a menu is open, 0 to 1 */
void sub_71D00(Menu *menu)
{
    menu->unk1B8 = 0.0f;
    switch (menu->state) {
    case 2:
        if (menu->style->openTime > 0.0f)
            menu->unk1B8 = menu->stateTime / menu->style->openTime;
        break;
    case 4:
    case 5:
        if (menu->style->closeTime > 0.0f)
            menu->unk1B8 = 1.0f - menu->stateTime / menu->style->closeTime;
        break;
    case 3:
        menu->unk1B8 = 1.0f;
        break;
    }
}

void sub_71DA0(Menu *p)
{
    p->state = 2;
    p->unk1B8 = 0;
    F32(p, 436) = 0;
    p->alpha = 0;
    F32(p, 248) = 0;
}

void sub_71E60(void)
{
    int tmp = dword_7BB1E8->unk1E0;
    dword_7BB1E8->unk1E0 = dword_7BB1E8->unk1E4;
    dword_7BB1E8->unk1E4 = tmp;
}

/* the rectangle of an item on the screen */
__inline void sub_71E90(Menu *menu, MenuItem *item, Rect *r)
{
    float y;
    r->x0 = item->unk64 * dword_7BA038 + menu->unkA8;
    y = item->row->unk80 + item->y;
    if (item->flags & 0x40)
        y = item->row->unk6C - item->row->scrollNow + y;
    r->y0 = dword_7BA188 * y + dword_7BA184;
    r->x1 = item->width * dword_7BA038 + r->x0;
    r->y1 = item->height * dword_7BA188 + r->y0;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* draw only inside an item */
void sub_722B0(Menu *menu, MenuItem *item)
{
    float bottom = MIN(menu->unkF0, item->rect.y1 + 3.0f);
    if (item->flags & 0x2000000)
        sub_1A010((int)item->rect.x0, (int)(item->rect.y0 - 4.0f), (int)(item->rect.x1 - 1.0f), (int)(bottom - 1.0f));
    else
        sub_1A010((int)item->rect.x0, (int)item->rect.y0, (int)(item->rect.x1 - 1.0f), (int)(bottom - 1.0f));
}

int sub_72510(float *a, int b)
{
    int old1 = sub_1ED60(3);
    int old2 = sub_19D70(14);
    int old3 = sub_19650(0);
    sub_72340(a, b, 0);
    sub_1ED60(old1);
    sub_19D70(old2);
    return sub_19650(old3);
}

#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))

/* the frame of a box: from one colour of the menu's style to another, and dark inside */
void sub_72560(Menu *menu, float *box)
{
    float alpha = menu->alpha;
    unsigned int top = sub_154E90(colourScaleAlpha(S32(PTR(menu, 0x20), 0x84), alpha), 1.4f);
    unsigned int bottom = sub_154E90(colourScaleAlpha(S32(PTR(menu, 0x20), 0x88), alpha), 1.4f);
    int shade;
    bottom = SWAP_COLOUR(bottom);
    top = SWAP_COLOUR(top);
    sub_1A6F0(box[0], box[1], box[2], box[3], top, top, bottom, bottom);
    shade = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0xF0F0F00;
    sub_1A2E0(box[0] + 2.0f, box[1] + 2.0f, box[2] - 2.0f, box[3] - 2.0f, shade);
}

/* an arrow(?) in one of four directions */
void sub_72690(int direction, float x0, float y0, float x1, float y1, int colour)
{
    switch (direction) {
    case 0:
        sub_81B70(x0, y0, x1, y1, colour);
        break;
    case 1:
        sub_81BC0(x0, y0, x1, y1, colour);
        break;
    case 2:
        sub_81B20(x0, y0, x1, y1, colour);
        break;
    case 3:
        sub_81AD0(x0, y0, x1, y1, colour);
        break;
    }
}

#define VISIBLE_HEIGHT(menu) ((menu)->unk70 - (menu)->unk6C)

/* scroll a menu so that this part of it (0 to 1) is in the middle */
void sub_736F0(Menu *menu, float part)
{
    float most = menu->height - VISIBLE_HEIGHT(menu);
    menu->scroll = part * menu->height - VISIBLE_HEIGHT(menu) * 0.5f;
    if (menu->scroll < 0.0f)
        menu->scroll = 0.0f;
    if (menu->scroll > most)
        menu->scroll = most;
}

void sub_73C80(void)
{
    int i;
    float *f = dword_7BA260[dword_7BA9E0].unk7C;
    for (i = 0; i < 13; i++)
        f[i] = -0.2f;
}

int sub_73E10(void *p, int i) { return S32(p, 296 + i * 16) != -1 && S32(p, 304 + i * 16) != 2; }

void sub_74460(Menu *page, int id, int n) { sub_76EF0(page, menuFindItemNth(page, id, n)); }

Menu *menuFindChild(Menu *page, int id)
{
    Menu *child;
    for (child = page->children; child; child = child->sibling)
        if (S32(child, 4) == id)
            return child;
    return 0;
}


static __inline int hasFocus(Menu *page)
{
    Menu *parent = page->parent;
    if (!parent)
        return 1;
    if (!menuPageIsFocused(page->parent))
        return 0;
    if (parent->focus != page && page->id != 3)
        return 0;
    return 1;
}

int menuPageIsFocused(Menu *page) { return hasFocus(page); }

/* the menu itself or the nearest parent with that id */
static __inline Menu *menuFindUp(Menu *menu, int id)
{
    while (menu && menu->id != id)
        menu = menu->parent;
    return menu;
}

/* top of a menu of this height that stands in the middle of the free part of the screen */
float sub_745E0(Menu *menu, float y, float height)
{
    float top, bottom;
    Menu *page = menuFindUp(menu, 1);
    if (page && (page->flags & 0x40000000))
        top = 0.0f;
    else
        top = menu->style->unk7C;
    if (page && (page->flags & 0x4000000))
        bottom = 0.0f;
    else
        bottom = 100.0f - menu->style->unk80;
    return (height - bottom - top - menu->unk68) * 0.5f + top + y;
}

/* the open page of the player's menu */
int *sub_746E0(void)
{
    Menu *menu = dword_7BA260[dword_7BA9E0].root;
    if (menu) {
        for (menu = menu->children; menu; menu = menu->sibling)
            if (menu->id == 1 && menu->state == 4)
                return (int *)menu;
    }
    return 0;
}

/* does the menu get input: its parents have the focus, and nothing is open over it */
int sub_74760(Menu *menu)
{
    Menu *child;
    if (!hasFocus(menu))
        return 0;
    for (child = menu->children; child; child = child->sibling)
        if ((menu->focus == child || child->id == 3) && child->state != 4 && child->state != 5)
            return 0;
    return 1;
}

int sub_747C0(Menu *menu)
{
    Menu *child;
    if (hasFocus(menu)) {
        for (child = menu->children; child; child = child->sibling)
            if (((menu->focus == child && !menu->unk19C[0]) || child->id == 3) && child->state != 4 && child->state != 5)
                return 0;
        return 1;
    }
    return 0;
}

/* takes a button out of the line at the bottom; it has four entries of 16 bytes: button, text and two numbers */
void sub_748B0(int button)
{
    Menu *menu = dword_7BA260[dword_7BA9E0].root;
    if (S32(menu, 0x128) == button)
        S32(menu, 0x128) = -1;
    if (S32(menu, 0x138) == button)
        S32(menu, 0x138) = -1;
    if (S32(menu, 0x148) == button)
        S32(menu, 0x148) = -1;
    if (S32(menu, 0x158) == button)
        S32(menu, 0x158) = -1;
}

void sub_74910(void *p, int key, int value)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (S32(p, 296 + i * 16) == key) {
            int *slot = &S32(p, 296 + i * 16);
            if (slot)
                slot[2] = value;
            return;
        }
    }
}

static __inline int *menuFindButton(Menu *menu, int button)
{
    int i;
    for (i = 0; i < 4; i++)
        if (S32(menu, 0x128 + i * 16) == button)
            return &S32(menu, 0x128 + i * 16);
    return 0;
}

/* another text for a button */
void sub_74950(Menu *menu, int button, char *text)
{
    int *entry = menuFindButton(menu, button);
    if (entry)
        entry[1] = (int)text;
}

/* set the text of a button, or add the button */
void sub_74990(Menu *menu, int button, char *text, int a, int b)
{
    int i;
    for (i = 0; S32(menu, 0x128 + i * 16) != -1 && S32(menu, 0x128 + i * 16) != button; ) {
        i++;
        if (i >= 4)
            return;
    }
    S32(menu, 0x128 + i * 16) = button;
    S32(menu, 0x12C + i * 16) = (int)text;
    S32(menu, 0x130 + i * 16) = a;
    S32(menu, 0x134 + i * 16) = b;
}

__inline void sub_74A00(int a, char *b, int c, int d) { sub_74990(dword_7BB1E8, a, b, c, d); }
void sub_74A30(int a, char *b, int c, int d) { sub_74990(dword_7BA260[dword_7BA9E0].root, a, b, c, d); }

void sub_74A60(int button, int a)
{
    int *entry = menuFindButton(dword_7BA260[dword_7BA9E0].root, button);
    if (entry)
        entry[2] = a;
}

/* choose the option with this value in an item; the item must exist */
void sub_74AB0(Menu *menu, int id, int value)
{
    MenuItem *item = menuFindItem(menu, id);
    MenuOption *option;
    int i = 0;
    for (option = item->options; option; option = option->next) {
        if (option->value == value) {
            item->unkCC = value;
            item->current = i;
            break;
        }
        i++;
    }
}

static __inline void menuPutOffFlags(Menu *menu)
{
    menu->flagsPending = menu->flags & 0x20002;
    menu->flags &= ~menu->flagsPending;
}

/* flags 2 and 0x20000 of the menu and what is open in it are put off until menuApplyPendingFlags */
void sub_74B10(Menu *menu)
{
    Menu *child = menu->children;
    if (child) {
        menuPutOffFlags(child);
        while ((child = child->sibling))
            menuPutOffFlags(child);
    }
    menuPutOffFlags(menu);
}

void menuApplyPendingFlags(Menu *page)
{
    Menu *child = page->children;
    if (child) {
        child->flags |= child->flagsPending;
        while ((child = child->sibling) != 0)
            child->flags |= child->flagsPending;
    }
    page->flags |= page->flagsPending;
}

float sub_74BC0(void)
{
    float *page = (float *)sub_746E0();
    float result = 1.0f;
    if (page)
        result = 1.0f - page[110];
    return result;
}

/* height of the item's label, word wrapped when flag 0x2000 is set */
static __forceinline float menuItemTextHeight(MenuItem *item)
{
    char *text = item->text;
    if (text) {
        if (item->flags & 0x2000) {
            float width = dword_7BA038 * item->scale;
            text = textToUpper(item->text);
            text = textWrap(text, width);
            strncpy(byte_7BAA00, text, sizeof(byte_7BAA00));
            text = byte_7BAA00;
        }
        return sub_744F0(item->font, text, item->scale);
    }
    return 0.0f;
}

/* FORM UNCERTAIN: it, a second name for item in one statement below, is a plain copy without a role that is known; that the original had one is a guess;
   kept as a named exception of the maintainer against the general rule (docs/STANDARDS.md); replaced as soon as a plainer text matches; no precedent.
   The match needs it: of 18 natural texts without it none gives the bytes, most differ in the same eight from 0x753CB on */
static void menuLayoutItems(MenuItem *item)
{
    float x;
    int sideBySide;

    if (!item)
        return;
    for (x = item->x0; item; item = item->next) {
        sideBySide = (item->kind == 3 || item->kind == 4 || item->kind == 5) && item->unkB4;
        item->flags2 &= ~2;
        item->unk64 = x;
        if (item->width == 0.0f)
            item->width = item->x1 - x;
        item->optionWidth = item->width;
        x += item->width;
        if (item->flags & 0x400) {
            MenuItem *it = item;
            it->textHeight += menuItemTextHeight(it);
        }
        if (item->flags & 0x40)
            item->y = dword_7BB1E8->height;
        else
            item->y = dword_7BB1E8->unk68;
        item->optionX = item->unk64;
        if (item->flagsB8 & 0x400)
            item->optionHeight += sub_801C0(item);
        if (sideBySide) {
            item->height += item->optionHeight + item->textHeight;
            item->optionY = item->textHeight + item->y;
        } else {
            item->height += item->textHeight > item->optionHeight ? item->textHeight : item->optionHeight;
            item->optionY = item->y;
        }
        if (item->flags & 0x20000)
            item->textX = (item->textHeight - menuItemTextHeight(item)) * 0.5f;
        if (item->flagsB8 & 0x20000)
            item->optionTextX = (item->textHeight - menuItemTextHeight(item)) * 0.5f;
        if (item->newRow) {
            x = item->x0;
            if (item->flags & 0x40)
                dword_7BB1E8->height += item->height;
            else
                dword_7BB1E8->unk68 += item->height;
        }
    }
}

/* lay out the item being built, or else the selected one, if the page is the one being built and the item asks for it (flags2 bit 1) */
__inline void sub_75400(Menu *page)
{
    MenuItem *item;
    if (page && dword_7BB1E8 == page) {
        item = dword_7BB200 ? dword_7BB200 : dword_7BB1D8;
        if (item && (item->flags2 & 2))
            menuLayoutItems(item);
    }
}

void menuSelectByValue(MenuItem *item, int value)
{
    MenuOption *option;
    int i;
    if (item) {
        i = 0;
        for (option = item->options; option; option = option->next) {
            if (option->value == value) {
                sub_75430(item, i);
                return;
            }
            i++;
        }
    }
}

int sub_75580(Menu *page, int id)
{
    MenuItem *item = menuFindItem(page, id);
    if (item)
        return (item->flags2 & 8) || (item->numOptions > 0 && item->current != item->unkD0);
    return 0;
}

int menuGetSelected(Menu *page, int id)
{
    MenuItem *item = menuFindItem(page, id);
    if (!item)
        return 0;
    return item->current;
}

__inline MenuOption *menuGetCurrentOption(MenuItem *item)
{
    MenuOption *option;
    int i;
    if (item && !(item->flagsB8 & 0x200000)) {
        i = item->current;
        option = item->options;
        for (; i > 0; i--)
            if (option)
                option = option->next;
        return option;
    }
    return 0;
}

int sub_757E0(void *item)
{
    Menu *page;
    if (item) {
        page = (Menu *)PTR(item, 136);
        if (sub_74760(page) && page->list == item)
            return 1;
    }
    return 0;
}

int sub_75820(void *item)
{
    Menu *page;
    if (item) {
        page = (Menu *)PTR(item, 136);
        if (sub_747C0(page) && page->list == item)
            return 1;
    }
    return 0;
}

__inline void menuFreePage(Menu *page)
{
    Menu *child;
    void (*onClose)(Menu *);
    for (child = page->children; child; child = child->sibling)
        menuFreePage(child);
    onClose = (void (*)(Menu *))PTR(page, 476);
    if (onClose)
        onClose(page);
    menuFreeItems(page);
    page->id = 0;
}

void sub_770E0(Menu *menu, int row) { sub_76EF0(menu, sub_719D0(menu, row, menu->unk188)); }

void sub_77110(Menu *page, int id) { sub_76EF0(page, menuFindItem(page, id)); }

/* put a menu of this size in the middle of an area */
void sub_77250(Menu *menu, float x, float y, float width, float height)
{
    if (menu && dword_7BB1E8 == menu)
        menuFlushItem();
    menu->unk60 = (width - menu->width) * 0.5f + x;
    if (dword_7BB1E8 == menu)
        menuFlushItem();
    menu->unk64 = sub_745E0(menu, y, height);
}

void sub_772E0(Menu *page, float a)
{
    sub_75400(page);
    page->unk60 = a;
}

void sub_77320(Menu *page, float a)
{
    sub_75400(page);
    page->unk64 = a;
}

void sub_77360(Menu *page, float a, float b)
{
    sub_75400(page);
    page->unk60 = a;
    page->unk64 = b;
}

/* take a page out of the list of its parent */
void sub_758B0(Menu *page)
{
    Menu *parent = page->parent, *last = 0;
    Menu *child = parent ? parent->children : 0;

    menuFreePage(page);
    for (; child; child = child->sibling) {
        if (child == page) {
            if (last)
                last->sibling = child->sibling;
            else
                parent->children = child->sibling;
        }
        last = child;
    }
    if (parent && parent->focus == page)
        parent->focus = 0;
}

/* open a menu that is closed or closing */
static __inline void sub_75B00(Menu *menu)
{
    if (menu->state == 0) {
        menu->flags2 |= 1;
        menu->unkF8 = 0.0f;
        menu->alpha = dword_7BA260[dword_7BA9E0].unkF8 ? 1.0f : 0.0f;
        sub_75980(menu, 1);
    } else if (menu->state == 4 || menu->state == 5) {
        sub_75980(menu, 2);
    }
}

/* gives the focus to a menu that is open in another one */
static __inline void menuSetFocus(Menu *menu, Menu *child)
{
    if (!dword_7BB1E0 || S32(dword_7BB1E0, 4)) {
        if (!menu) {
            sub_75B00(child);
        } else {
            menu->focus = 0;
            menu->unk174 = 0;
            if (child && child->parent == menu) {
                menu->focus = child;
                menu->unk174 = (int)child->def;
                sub_75B00(child);
            }
        }
    }
}

void sub_773B0(Menu *menu, Menu *child) { menuSetFocus(menu, child); }

static __inline Menu *menuFindByDef(Menu *menu, void *def)
{
    Menu *child;
    for (child = menu->children; child; child = child->sibling)
        if (child->def == def)
            return child;
    return 0;
}

/* the same for the one with this definition */
void sub_77400(Menu *menu, void *def)
{
    Menu *child = menuFindByDef(menu, def);
    if (!dword_7BB1E0 || S32(dword_7BB1E0, 4)) {
        menu->focus = 0;
        menu->unk174 = 0;
        if (child && child->parent == menu) {
            menu->focus = child;
            menu->unk174 = (int)child->def;
            sub_75B00(child);
        }
    }
}

/* deepest focused page */
Menu *menuGetFocused(Menu *page)
{
    while (page && hasFocus(page) && page->focus)
        page = page->focus;
    return page;
}

void sub_78320(int a, int b, int c)
{
    menuFlushItem();
    dword_7BB200 = 0;
    S32(dword_7BB1E0, 0x14) = 1;
    S32(dword_7BB1E0, 0x18) = a;
    S32(dword_7BB1E0, 0x1C) = b;
    S32(dword_7BB1E0, 0x24) = c;
}

/* the end of a group of items: its height becomes that from its first item to the last */
/* NONMATCHING: operand order of one sum; differential test: INCOMPLETE (instruction limit) */
void sub_783D0(void)
{
    float height;
    MenuItem *group;
    Menu *menu;
    menuFlushItem();
    dword_7BB1D4->unk50[2] = dword_7BA248;
    dword_7BB1D4->height = F32(PTR(dword_7BB1D4, 0x58), 0x70) + F32(PTR(dword_7BB1D4, 0x58), 0x68) - F32(PTR(dword_7BB1D4, 0x54), 0x68) + dword_7BB1D4->height;
    height = frameStyleGetCurrent()->unk0C;
    group = dword_7BB1D4;
    menu = dword_7BB1E8;
    if (group->flags & 0x40)
        menu->height += height;
    else
        menu->unk68 = height + menu->unk68;
    group->height += height;
    dword_7BB1D4 = 0;
    F32(dword_7BB1E0, 0x30) = dword_7BB1E8->style->unk0C[0];
    F32(dword_7BB1E0, 0x34) = dword_7BB1E8->width - dword_7BB1E8->style->unk0C[2];
}

/* an empty line of this height, drawn in the way the style asks for */
MenuItem *sub_784A0(float height)
{
    MenuItem *item;
    menuFlushItem();
    item = (MenuItem *)sub_78FF0(9, 0.0f, height, 4);
    if (S32(dword_7BB1E8->style, S32(dword_7BB1E8->style, 0xA0) * 4 + 0xB4)) {
        menuFlushItem();
        item->unk50[0] = S32(dword_7BB1E8->style, S32(dword_7BB1E8->style, 0xA0) * 4 + 0xB4);
    } else {
        item->unk50[0] = (int)sub_73110;
    }
    return item;
}

/* ends the menu under construction and goes back to the one before */
void sub_77680(void)
{
    Menu *menu = dword_7BB1E8;
    sub_75E70();
    if (!S32(dword_7BB1E0, 8) && S32(dword_7BB1E0, 4)) {
        if (!dword_7BA260[menu->player].unk10[0] || (menu->flags & 0x40000))
            sub_76EF0(menu, menu->items);
    }
    if (S32(dword_7BB1E0, 4))
        sub_75B00(menu);
    dword_6F73EC--;
    if (dword_6F73EC < 0) {
        dword_7BB1E0 = 0;
        dword_7BB1E8 = 0;
    } else {
        dword_7BB1E0 = unk_6FE928[dword_6F73EC];
        dword_7BB1E8 = FIELD(Menu *, dword_7BB1E0, 0);
    }
}

/* puts the cursor on the highlighted item */
void sub_77720(void)
{
    Menu *menu = menuGetFocused(dword_7BA260[dword_7BA9E0].root);
    Rect r;
    MenuItem *item = menu->list;
    if (!item) {
        sub_76EF0(menu, menu->items);
        item = menu->list;
    }
    if (item && dword_7BA260[menu->player].unk10[0] && !(menu->flags & 0x40000)) {
        sub_71E90(menu, item, &r);
        sub_71140((r.x1 - r.x0) * 0.5f + r.x0, (r.y1 - r.y0) * 0.5f + r.y0);
    }
}

/* the items that follow go into the part of the menu that scrolls(?) */
void sub_78050(float a, int b)
{
    if (!S32(dword_7BB1E0, 0x38)) {
        menuFlushItem();
        S32(dword_7BB1E0, 0x38) = 1;
        F32(dword_7BB1E0, 0x3C) = a;
        S32(dword_7BB1E0, 0x40) = b;
        S32(dword_7BB1E0, 0x44) = 0;
        dword_7BB1E8->unk6C = dword_7BB1E8->unk68;
        dword_7BB1E8->unkA0 = 0.0f;
        dword_7BB1E8->unkA4 = 0.0f;
    }
}

void sub_780E0(float a, int b)
{
    if (!S32(dword_7BB1E0, 0x38)) {
        menuFlushItem();
        S32(dword_7BB1E0, 0x38) = 2;
        F32(dword_7BB1E0, 0x3C) = a;
        S32(dword_7BB1E0, 0x40) = b;
        S32(dword_7BB1E0, 0x44) = 0;
        dword_7BB1E8->unk6C = dword_7BB1E8->unk68;
        dword_7BB1E8->unkA0 = 0.0f;
        dword_7BB1E8->unkA4 = 0.0f;
    }
}

void sub_78170(float a, int b, float c, float d) { sub_77F60(1, a, b, 1, c, d); }

/* the setting holds the index of the chosen option: 0 or 1 for a switch, but 0x7D5E0 uses it for a range of numbers too */
void menuBindBool(int *setting)
{
    dword_7BB1D8->flags2 |= 0x40;
    dword_7BB1D8->setting = setting;
    sub_75430(dword_7BB1D8, *setting);
}

void menuBindValue(int *setting)
{
    dword_7BB1D8->flags2 |= 0x140;
    dword_7BB1D8->setting = setting;
    menuSelectByValue(dword_7BB1D8, *setting);
}

void menuBindPercent(float *setting, MenuItem *item)
{
    item->flags2 |= 0x80;
    item->setting = (int *)setting;
    sub_75430(item, (int)(*setting * 100.0f));
}

/* closes and frees everything that is open in a menu */
void sub_78720(Menu *menu)
{
    Menu *page;
    for (page = menu->children; page; page = page->sibling) {
        sub_758B0(page);
        menuFreePage(page);
    }
}

void sub_78950(Menu *page, int a)
{
    dword_6F73E8 = a;
    sub_76810(page, a, 0);
    sub_78780(page, a);
}

__inline Menu *sub_78FB0(int player, MenuDef *def, int a, int b)
{
    Menu *page = sub_78E50(0, def, 1);
    page->player = player;
    dword_7BA260[player].root = page;
    dword_7BA260[player].unk04 = a;
    dword_7BA260[player].unk08 = b;
    return page;
}

/* sub_784A0 with a way of drawing of its own */
MenuItem *sub_79680(float height, int style)
{
    MenuItem *item;
    menuFlushItem();
    item = (MenuItem *)sub_78FF0(9, 0.0f, height, 4);
    if (S32(dword_7BB1E8->style, style * 4 + 0xB4)) {
        menuFlushItem();
        item->unk50[0] = S32(dword_7BB1E8->style, style * 4 + 0xB4);
    } else {
        item->unk50[0] = (int)sub_73110;
    }
    return item;
}

void sub_79730(Menu *menu)
{
    int i;
    sub_78D80(menu);
    for (i = 0; i < 13; i++)
        dword_7BA260[dword_7BA9E0].unk7C[i] = -0.2f;
    if (menu->unk1CC[0])
        ((void (*)(Menu *))menu->unk1CC[0])(menu->parent);
}

/* yes: the question is closed first, then the answer goes to the page behind it */
void sub_79790(Menu *menu)
{
    int i;
    sub_78D80(menu);
    for (i = 0; i < 13; i++)
        dword_7BA260[dword_7BA9E0].unk7C[i] = -0.2f;
    if (menu->unk1CC[1])
        ((void (*)(Menu *))menu->unk1CC[1])(menu->parent);
}

/* the same with the function of the highlighted item */
void sub_797F0(Menu *menu)
{
    int i;
    sub_78D80(menu);
    for (i = 0; i < 13; i++)
        dword_7BA260[dword_7BA9E0].unk7C[i] = -0.2f;
    if (menu->unk1CC[menu->item])
        ((void (*)(Menu *))menu->unk1CC[menu->item])(menu->parent);
}

/* open a page; the open one is kept in the list of those to go back to, which is cut when the new one is in it */
Menu *sub_79B70(Menu *menu, void *def)
{
    if (menu) {
        int *list, i;
        dword_7BA9E0 = menu->player;
        list = (int *)dword_7BA260[dword_7BA9E0].unk04;
        if (menu->focus && menu->focus->def && menu->focus->state != 4 && menu->focus->state != 5)
            sub_70CC0(list, menu->focus);
        for (i = 0; i < list[0]; i++) {
            if (list[1 + i] == (int)def) {
                list[0] = i;
                break;
            }
        }
    }
    return sub_79860(menu, def, -1);
}

Menu *sub_79D20(MenuDef *def, int a, int b) { return sub_78FB0(0, def, a, b); }

MenuItem *sub_79DB0(char *text, int id, int flags, float height, void *callback, void *draw) { return sub_792B0(text, id, flags, 0.0f, height, callback, draw); }

static __inline void menuForgetAxes(void)
{
    int i;
    for (i = 0; i < 13; i++)
        dword_7BA260[dword_7BA9E0].unk7C[i] = -0.2f;
}

/* a box with a question, and yes and no */
Menu *sub_7A080(Menu *menu, char *text, MenuCallback yes, MenuCallback no)
{
    int style = menuStyleSetState(5);
    Menu *box = sub_78E50(menu, 0, 2);

    sub_70E40(box);
    sub_75B70(0x8000, "", 60.0f, 0, sub_79790);
    box->unk1CC[0] = (int)yes;
    box->unk1CC[1] = (int)no;
    sub_78050(80.0f, 0);
    menuFlushItem();
    sub_792B0(text, -1, 0x20C04, 0.0f, 2.0f, 0, 0);
    sub_79680(dword_7BB1E8->style->unk30, 0);
    text = sub_3D7B0(6041);
    menuFlushItem();
    sub_792B0(text, 0, 0x30400, 0.0f, 1.0f, sub_79730, 0);
    text = sub_3D7B0(6042);
    menuFlushItem();
    sub_792B0(text, 1, 0x30400, 0.0f, 1.0f, sub_79790, 0);
    sub_781A0();
    sub_77680();
    sub_785F0(box);
    menuSetFocus(menu, box);
    menuStyleSetState(style);
    menuForgetAxes();
    return box;
}

/* a box with a text and one choice */
Menu *sub_7A270(Menu *menu, char *text, MenuCallback ok)
{
    int style = menuStyleSetState(5);
    Menu *box = sub_78E50(menu, 0, 2);

    sub_70E40(box);
    sub_75B70(0, "", 60.0f, 0, 0);
    sub_78050(80.0f, 0);
    menuFlushItem();
    sub_792B0(text, -1, 0x20C04, 0.0f, 2.0f, 0, 0);
    sub_79680(dword_7BB1E8->style->unk30, 0);
    text = sub_3D7B0(864);
    menuFlushItem();
    sub_792B0(text, 0, 0x30400, 0.0f, 1.0f, sub_79730, 0);
    sub_781A0();
    text = sub_3D7B0(6694);
    sub_74990(dword_7BB1E8, 0, text, 0, 0);
    sub_77680();
    box->unk1CC[0] = (int)ok;
    sub_785F0(box);
    menuSetFocus(menu, box);
    menuStyleSetState(style);
    menuForgetAxes();
    return box;
}

/* a box with a question, and yes and no; height is that of the box */
Menu *sub_7A420(Menu *menu, char *text, MenuCallback yes, MenuCallback no, float height, int font)
{
    int style = menuStyleSetState(5);
    Menu *box = sub_78E50(menu, 0, 2);

    sub_70E40(box);
    sub_75B70(0x8000, "", height, 0, sub_79790);
    box->unk1CC[0] = (int)yes;
    box->unk1CC[1] = (int)no;
    sub_78050(80.0f, 0);
    menuFlushItem();
    sub_792B0(text, -1, 0x20C04, 0.0f, 2.0f, 0, 0)->font = font;
    sub_79680(dword_7BB1E8->style->unk30, 0);
    text = sub_3D7B0(6041);
    menuFlushItem();
    sub_792B0(text, 0, 0x30400, 0.0f, 1.0f, sub_79730, 0)->font = font;
    text = sub_3D7B0(6042);
    menuFlushItem();
    sub_792B0(text, 1, 0x30400, 0.0f, 1.0f, sub_79790, 0)->font = font;
    sub_781A0();
    sub_77680();
    sub_785F0(box);
    menuSetFocus(menu, box);
    menuStyleSetState(style);
    menuForgetAxes();
    return box;
}

/* a box with a text and a second line, without a choice */
Menu *sub_7A610(Menu *menu, char *text, char *title)
{
    int style = menuStyleSetState(5);
    Menu *box = sub_78E50(menu, 0, 2);

    sub_70E40(box);
    sub_75B70(0, "", 60.0f, 0, 0);
    sub_78050(80.0f, 0);
    menuFlushItem();
    sub_792B0(text, -1, 0x30C04, 0.0f, 2.0f, 0, 0);
    if (title) {
        sub_79680(dword_7BB1E8->style->unk30, 1);
        menuFlushItem();
        sub_792B0(title, -1, 0x30404, 0.0f, 1.0f, 0, 0);
    }
    sub_781A0();
    sub_77680();
    sub_785F0(box);
    menuSetFocus(menu, box);
    menuStyleSetState(style);
    menuForgetAxes();
    return box;
}

/* finish the item being edited, whatever page it is on */
static __inline void menuFlushItem(void)
{
    MenuItem *item = dword_7BB200 ? dword_7BB200 : dword_7BB1D8;
    if (item && (item->flags2 & 2))
        menuLayoutItems(item);
}

void sub_77190(Menu *page)
{
    sub_75400(page);
    page->unk64 = sub_74580(page);
}

float *sub_795B0(float a)
{
    menuFlushItem();
    return sub_78FF0(10, 0.0f, a, 4);
}

float *sub_795F0(void)
{
    float a = F32(PTR(dword_7BB1E8, 28), 44);
    menuFlushItem();
    return sub_78FF0(10, 0.0f, a, 4);
}

float *sub_79640(float a)
{
    menuFlushItem();
    return sub_78FF0(10, 0.0f, a, 68);
}

__inline MenuItem *sub_79D60(char *text, int id, int flags, float height, void *callback, void *draw)
{
    menuFlushItem();
    return sub_792B0(text, id, flags, 0.0f, height, callback, draw);
}

void sub_77140(Menu *page)
{
    sub_75400(page);
    page->unk60 = (100.0f - F32(page, 80)) * 0.5f;
}

void sub_782C0(void)
{
    menuFlushItem();
    if (S32(dword_7BB1E8, 492))
        S32(dword_7BB1E8, 496) = dword_7BA248;
    S32(dword_7BB1E0, 16) = 0;
}

void sub_78380(void)
{
    S32(dword_7BB1E0, 20) = 0;
    dword_7BB1D8->newRow = 1;
    menuFlushItem();
    dword_7BB200 = 0;
    dword_7BB1E8->unk17C[1]++;
}

int menuGetSelectedValue(Menu *page, int id)
{
    return menuGetCurrentOption(menuFindItem(page, id))->value;
}

void sub_74860(void *p, int a)
{
    if (S32(p, 296) == a) S32(p, 296) = -1;
    if (S32(p, 312) == a) S32(p, 312) = -1;
    if (S32(p, 328) == a) S32(p, 328) = -1;
    if (S32(p, 344) == a) S32(p, 344) = -1;
}

void menuScrollToEnd(Menu *menu)
{
    menu->scrollNow = menu->scroll;
    menu->unkC0 = menu->scrollNow * dword_7BA188;
}

void menuSetScroll(void *p, float a)
{
    float max = F32(p, 92) - (F32(p, 112) - F32(p, 108));
    F32(p, 136) = a;
    if (F32(p, 136) < 0.0f)
        F32(p, 136) = 0.0f;
    if (F32(p, 136) > max)
        F32(p, 136) = max;
}

Menu *sub_774B0(void)
{
    Menu *page;
    for (page = menuGetFocused(dword_7BA260[dword_7BA9E0].root); page; page = page->parent)
        if (page->id == 1)
            break;
    return page;
}


/* where the parts of a scroll bar are; each may be left out: all of it, the track, the thumb and the two arrows */
void sub_71400(Menu *menu, Rect *all, Rect *track, Rect *thumb, Rect *up, Rect *down)
{
    int side = S32(menu->style, 0x70) ? 2 : 0;
    float left = menu->style->unk74, right = menu->style->unk78;
    float lower = menu->unk70, upper = menu->unk6C;
    Rect r;
    float width, arrow, first, last, top, bottom, length;

    r.x0 = left * dword_7BA038 + (&menu->unkE4)[side];
    r.x1 = right * dword_7BA038 + (&menu->unkE4)[side];
    r.y1 = lower * dword_7BA188 + menu->unkAC;
    r.y0 = upper * dword_7BA188 + menu->unkAC;
    if (all) {
        all->x0 = r.x0;
        all->y0 = r.y0;
        all->x1 = r.x1;
        all->y1 = r.y1;
    }
    width = r.x1 - r.x0;
    arrow = width * 1.15f;
    first = menu->scrollNow * (1.0f / menu->height);
    last = (menu->unk70 - menu->unk6C + menu->scrollNow) * (1.0f / menu->height);
    top = width + r.y0;
    bottom = r.y1 - width;
    length = bottom - top;
    if (track) {
        track->x0 = r.x0;
        track->y0 = top;
        track->x1 = r.x1;
        track->y1 = bottom;
    }
    if (thumb) {
        thumb->x0 = r.x0;
        thumb->y0 = length * first + top;
        thumb->x1 = r.x1;
        thumb->y1 = length * last + top;
    }
    if (up) {
        up->x0 = r.x0;
        up->y0 = r.y0;
        up->x1 = r.x1;
        up->y1 = arrow + r.y0;
    }
    if (down) {
        down->x0 = r.x0;
        down->y0 = r.y1 - arrow;
        down->x1 = r.x1;
        down->y1 = r.y1;
    }
}

/* how many items with the same id stand before this one */
static int sub_719A0(Menu *menu, MenuItem *item)
{
    MenuItem *p = menu->items;
    int n = 0;
    while (p && p != item) {
        if (p->id == item->id)
            n++;
        p = p->next;
    }
    return n;
}

/* scroll so far that an item can be seen, with something of the items around it */
void sub_73380(Menu *menu, MenuItem *item)
{
    float before = 0.0f;
    float itemHeight, y, visible, space;
    MenuItem *p;

    if (!menu || !item)
        return;
    itemHeight = item->height;
    y = item->y;
    visible = menu->unk70 - menu->unk6C;
    space = itemHeight;
    for (p = menu->items; p && p != item; p = (MenuItem *)p->unk08[0]) {
        if (p->flags & 0x40) {
            if (!(p->flags & 4))
                break;
            before = p->height + before;
        }
    }
    if (!(item->flags & 0x40))
        return;
    if (menu->height > visible) {
        float top;
        if (itemHeight > visible * (1.0f / 3.0f))
            space = visible * (1.0f / 3.0f);
        if (item->height > space)
            space = item->height;
        top = y - space - before;
        if (menu->scroll >= top) {
            float margin;
            menu->scroll = top;
            margin = menu->style->unk30 * dword_7BA188;
            if (margin > top) {
                menu->scroll = 0.0f;
            } else {
                float end = menu->height - visible;
                if (top > end - margin)
                    menu->scroll = end;
            }
        } else {
            float bottom = y + (space + itemHeight) - visible;
            if (bottom > dword_7BA188 * menu->style->unk30 + menu->scroll) {
                float end = menu->height - visible;
                menu->scroll = bottom;
                if (bottom > end - dword_7BA188 * menu->style->unk30)
                    menu->scroll = end;
            }
        }
    } else {
        menu->scrollNow = 0.0f;
        menu->scroll = 0.0f;
    }
}

/* the same for the highlighted item, at once */
static void sub_734E0(Menu *menu)
{
    if (menu->list) {
        sub_73380(menu, menu->list);
        menu->list->unk34 = 1.0f;
        menu->scrollNow = menu->scroll;
        menu->unkC0 = menu->scrollNow * dword_7BA188;
    }
}

/* a sound of the menus; the one before fades out */
void sub_74F00(int sound)
{
    SoundRequest request;
    int handle;
    sub_45390(&request);
    request.id = sound;
    handle = sub_45820(&request);
    if (handle >= 0) {
        if (!dword_7018B0) {
            sound = dword_4D8D74;
            sub_46570(&sound, 1.0f, 0.05f, 0);
        }
        dword_4D8D74 = handle;
        dword_7018B0 = 0;
    }
}

/* must a menu wait: is a menu of the first kind that is open beside it still closing */
static int sub_75920(Menu *menu)
{
    Menu *root = menu->parent;
    if (root) {
        while (root->parent)
            root = root->parent;
    }
    if ((sub_80430((int)menu) & 0x1000) && root) {
        Menu *p;
        for (p = root->children; p; p = p->sibling)
            if (p->id == 1 && p->state == 4)
                return 1;
    }
    return 0;
}

/* 1 waits, 2 opens, 3 is open, 4 closes, 5 closes without a sound */
__inline void sub_75980(Menu *menu, int state)
{
    if (menu->state == state)
        return;
    menu->stateTime = 0.0f;
    switch (state) {
    case 1:
        if (menu->style->unk34 <= 0.0f && !sub_75920(menu)) {
            sub_75980(menu, 2);
            return;
        }
        break;
    case 2:
        if (menu->style->openTime <= 0.0f) {
            sub_75980(menu, 3);
            return;
        }
        if (menu->state == 4 || menu->state == 5)
            menu->stateTime = menu->style->openTime * menu->unk1B8;
        if (dword_79094C == 101 && !(menu->flags & 0x40))
            sub_74F00(3371);
        break;
    case 3:
        menu->unkF8 = 1.0f;
        menu->alpha = 1.0f;
        break;
    case 4:
        if (dword_79094C == 101 && !(menu->flags & 0x40))
            sub_74F00(3370);
    case 5:
        if (menu->state == 1 || menu->state == 2)
            menu->stateTime = (1.0f - menu->unk1B8) * menu->style->closeTime;
        menu->unk190[1] = -1;
        break;
    }
    menu->state = state;
    sub_71D00(menu);
}

/* begins a menu: flags for it, its title and height, what is called every tick and for a choice */
void sub_75B70(int flags, char *text, float height, void *callback, void *draw)
{
    int state = menuStyleGetState();
    S32(dword_7BB1E0, 0x20) = 1;
    dword_7BB1E8->width = height;
    F32(dword_7BB1E0, 0x34) = height;
    dword_7BB1E8->unk54 = height;
    dword_7BB1E8->unk58 = height;
    dword_7BB1E8->flags |= flags;
    dword_7BB1E8->title = text;
    dword_7BB1E8->unk1BC = (void (*)())callback;
    dword_7BB1E8->onSelect = (int (*)(Menu *))draw;
    if (dword_7BB1E8->flags & 0x400)
        menuStyleSetState(1);
    else if (dword_7BB1E8->flags & 0x800)
        menuStyleSetState(2);
    dword_7BB1E8->unk08[4] = (int)menuStyleGetCurrent();
    dword_7BB1E8->style = itemStyleGetCurrent();
    dword_7BB1E8->colours = (unsigned int *)boxStyleGetCurrent();
    dword_7BB1E8->unk24[0] = (int)frameStyleGetCurrent();
    menuStyleSetState(state);
    if (dword_7BB1E8->flags & 0x8000000) {
        if (sub_80430((int)dword_7BB1E8) & 0x4000)
            dword_7BB1E8->flags |= 0x8000000;
        else
            dword_7BB1E8->flags &= ~0x8000000;
    }
    if ((flags & 0x8000) && dword_7BB1E8->button[0].button == -1) {
        sub_74A00(0, sub_3D7B0(6694), 0, 0);
        if ((flags & 0x2000) || dword_7BB1E8->onSelect)
            sub_74A00(1, sub_3D7B0(6695), 0, 0);
        if (dword_7BB1E8->flags & 0x8000000)
            sub_74A00(2, sub_3D7B0(986), 0, 0);
    }
    dword_7BB1E8->unk74 = dword_7BB1E8->style->unk24;
    dword_7BB1E8->unk78 = dword_7BB1E8->style->unk28;
    dword_7BB1E8->scrollTime = dword_7BB1E8->style->unk5C;
    dword_7BB1E8->unk94 = dword_7BB1E8->style->unk60;
    dword_7BB1E8->unk98 = dword_7BB1E8->style->unk64;
    dword_7BB1E8->unk168 = dword_7BB1E8->style->unkB0;
    dword_7BB1E8->unk1E0 = dword_7BB1E8->style->unkBC;
    dword_7BB1E8->unk1E4 = S32(dword_7BB1E8->style, 0xC0);
    dword_7BB1E8->marginLeft = dword_7BB1E8->style->unk1C;
    dword_7BB1E8->marginRight = dword_7BB1E8->style->unk20;
    F32(dword_7BB1E0, 0x30) = dword_7BB1E8->style->unk0C[0];
    F32(dword_7BB1E0, 0x34) = dword_7BB1E8->width - dword_7BB1E8->style->unk0C[2];
    dword_7BB1E8->unk68 = dword_7BB1E8->style->unk0C[1] + dword_7BB1E8->unk68;
    if (dword_7BB1E8->flags & 0x400)
        dword_7BB1E8->unk214 = dword_7BB1E8->width;
    if (dword_7BB1E8->flags & 0x800) {
        dword_7BB1E8->unk214 = 100.0f - dword_7BB1E8->width;
        dword_7BB1E8->unk60 = dword_7BB1E8->unk214;
    }
}

/* highlights an item, or the next one that can be chosen; 0: none. While the menu is being built, the item asked for before instead */
void sub_76EF0(Menu *menu, MenuItem *item)
{
    if (item) {
        MenuItem *p = menu->items;
        int row = 0, column = 0;
        if (dword_7BB1E0 && !S32(dword_7BB1E0, 4) && S32(dword_7BB1E0, 0x60) >= 0 && !S32(dword_7BB1E0, 0xC)) {
            S32(dword_7BB1E0, 0xC) = 1;
            sub_74460(menu, S32(dword_7BB1E0, 0x5C), S32(dword_7BB1E0, 0x60));
            S32(dword_7BB1E0, 0xC) = 0;
            return;
        }
        while (p) {
            if (p == item) {
                if (dword_7BB1E0)
                    S32(dword_7BB1E0, 8) = 1;
                menu->column = row;
                menu->unk188 = column;
                if (row >= menu->unk17C[1])
                    menu->column = menu->unk17C[1] - 1;
                if (sub_719D0(menu, menu->column, column)->flags & 4) {
                    sub_76EF0(menu, item->next);
                    return;
                }
                menu->list = sub_719D0(menu, menu->column, column);
                menu->item = menu->list->id;
                menu->unk190[0] = sub_719A0(menu, menu->list);
                if (!dword_7BA260[menu->player].unk10[0] || (menu->flags & 0x40000))
                    sub_73380(menu, menu->list);
                if (dword_7BB1E0 && S32(dword_7BB1E0, 4))
                    sub_734E0(menu);
                menu->unkC0 = menu->scrollNow * dword_7BA188;
                return;
            }
            if (p->unk08[1]) {
                column++;
                p = (MenuItem *)p->unk08[1];
            } else {
                if (menuCanSelect(p))
                    row++;
                p = p->next;
                column = 0;
            }
        }
    } else if (dword_7BB1E0) {
        S32(dword_7BB1E0, 8) = 1;
    }
    if (dword_7BB1E0) {
        menu->scrollNow = 0.0f;
        menu->unkC0 = 0.0f;
        menu->scroll = 0.0f;
    }
    menu->column = -1;
    menu->list = 0;
    menu->item = -1;
    menu->unk190[0] = -1;
}

/* the state of a menu before it is filled */
static void sub_775A0(Menu *menu, int all)
{
    menu->players = 1 << dword_7BA9E0;
    menu->height = 0.0f;
    menu->unk6C = 0.0f;
    menu->unk70 = 0.0f;
    menu->unk68 = 0.0f;
    menu->scrollNow = 0.0f;
    menu->scroll = 0.0f;
    menu->flags = 0x2000002;
    menu->flags2 = 0;
    menu->unk188 = 0;
    sub_76EF0(menu, 0);
    menu->unk1BC = 0;
    menu->onSelect = 0;
    menu->previous = 0;
    menu->next = 0;
    menu->unk190[1] = -1;
    menu->unk4C = -6;
    menu->unk210 = 1.0f;
    if (all) {
        menu->unk218 = 0;
        menu->userData = -1;
        menu->unk1CC[0] = 0;
        menu->unk1CC[1] = 0;
        menu->unk1CC[2] = 0;
        menu->unk1CC[3] = 0;
    }
    menu->button[0].button = -1;
    menu->button[1].button = -1;
    menu->button[2].button = -1;
    menu->button[3].button = -1;
}

/* what is kept of an item while its menu is built again, 24 bytes */
typedef struct KeptItem {
    int   id, nth;              /* nth: how many with the same id stand before it */
    int   current;              /* 0x08 MenuItem.current */
    int   unk0C, unk10;         /* 0x0C MenuItem.unkD0 and unkD4; or what sub_7B3B0 returned */
    float unk14;                /* 0x14 MenuItem.unk34 */
} KeptItem;
ASSERT_SIZE(KeptItem, 24);

/* fills a menu again and gives its items the values they had */
void sub_78980(Menu *menu)
{
    int unnamed = 0;
    MenuItem *item, *p;
    float max;
    int i;

    sub_70E40(menu);
    item = menu->items;
    S32(dword_7BB1E0, 4) = 0;
    S32(dword_7BB1E0, 0x58) = menu->flags2;
    S32(dword_7BB1E0, 0x74) = menu->buttons;
    S32(dword_7BB1E0, 0x78) = menu->unkC8;
    S32(dword_7BB1E0, 0x5C) = menu->item;
    S32(dword_7BB1E0, 0x60) = menu->unk190[0];
    F32(dword_7BB1E0, 0x64) = menu->scrollNow;
    F32(dword_7BB1E0, 0x68) = menu->scroll;
    S32(dword_7BB1E0, 0x7C) = menu->unk21C;
    if (menu->list) {
        F32(dword_7BB1E0, 0x64) -= menu->list->y;
        F32(dword_7BB1E0, 0x68) -= menu->list->y;
    }
    for (; item; item = item->next) {
        int own = sub_7B360(item, 1);
        KeptItem *kept = &((KeptItem *)dword_7BB1D0)[S32(dword_7BB1E0, 0x6C) + S32(dword_7BB1E0, 0x70)];
        if (own) {
            kept->unk0C = (int)sub_7B3B0(item);
        } else if (item->options) {
            kept->current = item->current;
            kept->unk0C = item->unkD0;
            kept->unk10 = item->unkD4;
        }
        kept->id = item->id;
        kept->unk14 = item->unk34;
        if (item->id == -1) {
            kept->nth = unnamed;
        } else {
            p = menu->items;
            kept->nth = 0;
            for (; p && p != item; p = p->next)
                if (p->id == item->id)
                    kept->nth++;
        }
        S32(dword_7BB1E0, 0x70)++;
        if (item->id == -1)
            unnamed++;
    }
    menuFreeItems(menu);
    sub_775A0(menu, 0);
    if (menu->unk08[0]) {
        ((MenuCallback)menu->unk08[0])(menu);
        sub_75E70();
    }
    menu->flags2 |= S32(dword_7BB1E0, 0x58);
    menu->buttons |= S32(dword_7BB1E0, 0x74);
    menu->unkC8 |= S32(dword_7BB1E0, 0x78);
    for (i = 0; i < S32(dword_7BB1E0, 0x70); i++) {
        KeptItem *kept = &((KeptItem *)dword_7BB1D0)[S32(dword_7BB1E0, 0x6C)];
        item = menuFindItemNth(menu, kept->id, kept->nth);
        if (item) {
            item->unk34 = kept->unk14;
            if (item->options && kept->current < item->numOptions) {
                if (sub_7B360(item, 0) && kept->unk0C) {
                    ((void (*)(MenuItem *))kept->unk0C)(item);
                } else {
                    item->unkD0 = kept->unk0C;
                    item->unkD4 = kept->unk10;
                    sub_75430(item, kept->current);
                }
            }
        }
        S32(dword_7BB1E0, 0x6C)++;
        if (S32(dword_7BB1E0, 0x6C) > dword_6FE920)
            S32(dword_7BB1E0, 0x6C) = 0;
    }
    if (S32(dword_7BB1E0, 0x60) >= 0) {
        if (S32(dword_7BB1E0, 0x7C) == menu->unk21C) {
            int id = S32(dword_7BB1E0, 0x5C);
            sub_76EF0(menu, menuFindItemNth(menu, id, S32(dword_7BB1E0, 0x60)));
            if (menu->list) {
                menu->scrollNow = F32(dword_7BB1E0, 0x64) + menu->list->y;
                menu->scroll = F32(dword_7BB1E0, 0x68) + menu->list->y;
            }
        }
    } else {
        menu->scrollNow = F32(dword_7BB1E0, 0x64);
        menu->scroll = F32(dword_7BB1E0, 0x68);
    }
    max = menu->height - (menu->unk70 - menu->unk6C);
    if (menu->scrollNow < 0.0f)
        menu->scrollNow = 0.0f;
    if (menu->scroll < 0.0f)
        menu->scroll = 0.0f;
    if (menu->scrollNow > max)
        menu->scrollNow = max < 0.0f ? 0.0f : max;
    if (menu->scroll > max)
        menu->scroll = max < 0.0f ? 0.0f : max;
    sub_77680();
}

static __inline Menu *menuAlloc(void)
{
    int i;
    for (i = 0; i < 20; i++) {
        Menu *menu = &unk_6FEBE8[i];
        if (menu->id == 0) {
            memset(menu, 0, sizeof(*menu));
            return menu;
        }
    }
    return 0;
}

/* makes a menu inside another one, from a definition whose first word fills it; while one is being built, that one again */
Menu *sub_78E50(Menu *parent, MenuDef *def, int id)
{
    Menu *menu;
    if (dword_7BB1E0 && !S32(dword_7BB1E0, 4)) {
        menu = menuFindByDef(parent, def);
        if (menu)
            sub_78980(menu);
        return menu;
    }
    menu = menuAlloc();
    menu->id = id;
    menu->parent = parent;
    menu->player = dword_7BA9E0;
    menu->state = 0;
    menu->unk1FC = 1.0f;
    if (parent) {
        menu->unk208 = parent->unk208;
        menu->unk20C = parent->unk20C;
        if (parent->children) {
            Menu *last = parent->children;
            while (last->sibling)
                last = last->sibling;
            last->sibling = menu;
        } else {
            parent->children = menu;
        }
    }
    if (def) {
        menu->def = def;
        *(MenuDef *)menu->unk08 = *def;
    }
    sub_775A0(menu, 1);
    sub_70E40(menu);
    if (menu->unk08[0])
        ((MenuCallback)menu->unk08[0])(menu);
    else if (!menu->parent)
        sub_75B70(0, 0, 0.0f, 0, 0);
    sub_77680();
    return menu;
}

/* adds an item of a type to the menu being built */
float *sub_78FF0(int type, float width, float height, int flags)
{
    MenuItem *item;

    if (type == 4 || type == 7 || type == 8) {
        if (dword_7BB1E8->flags & 0x4000) {
            for (item = dword_7BB1E8->items; item; item = item->next) {
                if (menuCanSelect(item) && (!S32(dword_7BB1E0, 0x14) || !dword_7BB200)) {
                    sub_784A0(dword_7BB1E8->style->unk30);
                    break;
                }
            }
        }
        S32(dword_7BB1E0, 0x44)++;
    }
    item = sub_715E0();
    dword_7BB1E8->unk17C[0]++;
    item->type = type;
    if (!S32(dword_7BB1E0, 0x14) && (type == 4 || type == 7 || type == 8))
        dword_7BB1E8->unk17C[1]++;
    if (dword_7BB1D4 && !dword_7BB1D4->unk50[1])
        dword_7BB1D4->unk50[1] = (int)item;
    dword_7BB1D8 = item;
    dword_7BA248 = (int)item;
    item->unk18 = -1;
    item->row = dword_7BB1E8;
    item->unk8C[1] = (int)dword_7BB1E8->colours;
    item->flags = flags;
    item->flags2 |= 2;
    item->font = flags & 0x100 ? dword_7BB1E8->style->unk4C
               : flags & 0x200 ? dword_7BB1E8->style->font : dword_7BB1E8->style->font2;
    item->current = 0;
    item->unkD0 = -1;
    item->unkB4 = 0;
    item->x0 = F32(dword_7BB1E0, 0x30);
    item->x1 = F32(dword_7BB1E0, 0x34);
    if (S32(dword_7BB1E0, 0x38))
        item->flags |= 0x40;
    if (!dword_7BB200) {
        MenuItem *row, *last;
        item->unk08[2] = 1;
        row = dword_7BB1E8->items;
        if (row) {
            last = dword_7BB1E8->items;
            while (last->next) {
                last = last->next;
                if (last->unk08[2])
                    row = last;
            }
            last->next = item;
            row->unk08[0] = (int)item;
        } else {
            dword_7BB1E8->items = item;
        }
        if (S32(dword_7BB1E0, 0x14)) {
            dword_7BB200 = item;
            dword_7BB200->flags2 |= 0x10;
            item->width = width;
        } else {
            item->flags |= 0xC0000;
            item->newRow = 1;
            item->width = item->x1 - item->x0;
        }
    } else {
        MenuItem *last = dword_7BB200;
        while (last->unk08[1])
            last = (MenuItem *)last->unk08[1];
        dword_7BB200->unk08[2]++;
        item->next = last->next;
        item->unk08[0] = last->unk08[0];
        last->next = item;
        last->unk08[1] = (int)item;
        if (width == 0.0f)
            item->width = 0.0f;
        else
            item->width = width;
        item->flags2 |= 0x10;
    }
    item->textHeight = height;
    if (dword_7BB1D4)
        item->flags &= ~0xC0000;
    if (item->flags & 0x800)
        item->scale = item->width - dword_7BB1E8->marginRight - dword_7BB1E8->marginLeft;
    sub_71650(item);
    if (S32(dword_7BB1E0, 0x10)) {
        dword_7BB1E8->unk1EC[0] = (int)item;
        S32(dword_7BB1E0, 0x10) = 0;
    }
    S32(item, 0x108) = 0;
    return (float *)item;
}

/* adds a line of text that can be chosen: flags as for the menu being built, height of its own */
MenuItem *sub_792B0(char *text, int id, int flags, float width, float height, void *callback, void *draw)
{
    MenuItem *item;
    flags |= S32(dword_7BB1E0, 0x28);
    if (S32(dword_7BB1E0, 0x48) == 2) {
        height += F32(dword_7BB1E0, 0x50);
    } else if (S32(dword_7BB1E0, 0x48) == 1) {
        flags |= 0x400;
        height += F32(dword_7BB1E0, 0x50);
    }
    if (S32(dword_7BB1E0, 0x14) && dword_7BB200 && S32(dword_7BB1E0, 0x24) && dword_7BB200->unk08[2] >= S32(dword_7BB1E0, 0x24)) {
        sub_78380();
        sub_78320(S32(dword_7BB1E0, 0x18), S32(dword_7BB1E0, 0x1C), S32(dword_7BB1E0, 0x24));
    }
    if (S32(dword_7BB1E0, 0x14) && !dword_7BB200) {
        float right = F32(dword_7BB1E0, 0x34);
        F32(dword_7BB1E0, 0x34) = F32(dword_7BB1E0, 0x30) + width;
        item = (MenuItem *)sub_78FF0(7, width, height, flags);
        F32(dword_7BB1E0, 0x34) = right;
    } else {
        if (S32(dword_7BB1E0, 0x14) && S32(dword_7BB1E0, 0x18))
            width = dword_7BB200->width;
        item = (MenuItem *)sub_78FF0(7, width, height, flags);
    }
    item->text = text;
    item->id = id;
    item->unk38 = (int)callback;
    item->unk50[0] = (int)draw;
    item->unk24 = 0;
    textSetFont(item->font);
    return item;
}

static __inline void menuCutList(int *list, void *def)
{
    int i;
    for (i = 0; i < list[0]; i++) {
        if (list[1 + i] == (int)def) {
            list[0] = i;
            break;
        }
    }
}

/* opens the menu of a definition inside another one and closes the others; item: the one to highlight, -1 the one of the last time */
Menu *sub_79860(Menu *parent, void *def, int item)
{
    int *kept = (int *)dword_7BA260[dword_7BA9E0].unk08;
    int *back = (int *)dword_7BA260[dword_7BA9E0].unk04;
    Menu *menu = 0;
    Menu *p;

    if (parent) {
        for (p = parent->children; p; p = p->sibling) {
            if (p->id == 3 && dword_7BA9E0 != p->player)
                continue;
            if (p->def == def) {
                menu = p;
                continue;
            }
            if (p->def && p->state != 4 && p->state != 5) {
                int i = sub_70C90(kept, (int)p->def);
                if (i >= 0) {
                    switch (kept[61]) {
                    case 1:
                        F32(kept, 0xF8 + i * 4) = p->scroll;
                        break;
                    case 0:
                        kept[62 + i] = p->column;
                        break;
                    }
                }
            }
            sub_75980(p, 4);
            sub_774E0(p);
        }
    }
    if (def) {
        if (!menu) {
            int kind = 0;
            float scroll = 0.0f;
            if (parent->flags & 0x200000)
                menu = sub_78E50(parent, def, 3);
            else
                menu = sub_78E50(parent, def, 1);
            sub_773B0(parent, menu);
            if (kept) {
                int i = sub_70C90(kept, (int)def);
                if (i >= 0) {
                    kind = kept[61];
                    switch (kind) {
                    case 1:
                        scroll = F32(kept, 0xF8 + i * 4);
                        break;
                    case 0:
                        item = kept[62 + i];
                        break;
                    }
                }
            }
            if (menu) {
                if (item != -1 && kind == 0) {
                    sub_770E0(menu, item);
                    sub_734E0(menu);
                } else if (kind == 1) {
                    menuSetScroll(menu, scroll);
                    menu->scrollNow = menu->scroll;
                    menu->unkC0 = menu->scrollNow * dword_7BA188;
                }
            }
        }
        if (back) {
            menuCutList(back, def);
        }
    }
    menuForgetAxes();
    menuSetFocus(parent, menu);
    if (menu && (menu->flags & 0x1000000) && dword_79094C == 101) {
        int pad = dword_7018AC;
        menu->player = pad;
        menu->players = 1 << pad;
    }
    return menu;
}

/* a box with a list of choices; values: a number for each, kept with the menu */
Menu *sub_79E40(Menu *parent, char *text, char **choices, int *values, int userData, int count)
{
    int style = menuStyleSetState(5);
    Menu *box = sub_78E50(parent, 0, 2);
    int i;

    sub_70E40(box);
    sub_75B70(0x8000, "", 60.0f, 0, sub_797F0);
    sub_78050(80.0f, 0);
    sub_79D60(text, -1, 0x20C04, 2.0f, 0, 0);
    sub_79680(dword_7BB1E8->style->unk30, 0);
    for (i = 0; i < count; i++) {
        sub_79D60(choices[i], i, 0x30C00, 1.0f, sub_797F0, 0);
        box->unk1CC[i] = values[i];
    }
    box->userData = userData;
    sub_781A0();
    sub_77680();
    sub_785F0(box);
    menuSetFocus(parent, box);
    menuStyleSetState(style);
    menuForgetAxes();
    return box;
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* where a menu and its items are on the screen: the rectangle of the menu is cut to the camera and to its own window, those of the items to that of the
   menu. Items from MenuItem unk1EC[0] to unk1EC[1] are moved aside by unk200. Flag 2 of flags2: nothing of the menu is seen, 0x20 of an item: the same */
static void sub_71F30(Menu *menu)
{
    MenuItem *item;

    menu->unkE4 = MAX(dword_7E71C8->x0, MAX(menu->unkCC, menu->unkA8));
    menu->unkE8 = MAX(dword_7E71C8->y0, MAX(menu->unkD0, menu->unkAC));
    menu->unkEC = MIN(dword_7E71C8->x1, MIN(menu->unkD4 + menu->unkCC, menu->unkB0 + menu->unkA8));
    menu->unkF0 = MIN(dword_7E71C8->y1, MIN(menu->unkD8 + menu->unkD0, menu->unkB4 + menu->unkAC));
    menu->flags2 &= ~2;
    if (menu->unkEC > menu->unkE4 + 1.0f && menu->unkF0 > menu->unkE8 + 1.0f) {
        int moved = 0;
        for (item = menu->items; item; item = item->next) {
            Rect r;
            sub_71E90(menu, item, &r);
            if (item == (MenuItem *)menu->unk1EC[0])
                moved = 1;
            if (moved) {
                float shift = menu->unk200 * dword_7BA038;
                r.x0 += shift;
                r.x1 += shift;
            }
            item->rect.x0 = MAX(menu->unkE4, r.x0);
            item->rect.y0 = MAX(menu->unkE8, r.y0);
            item->rect.x1 = MIN(menu->unkEC, r.x1);
            item->rect.y1 = MIN(menu->unkF0, r.y1);
            if (item->flags & 0x40) {
                int above = (int)((menu->unk6C - menu->unkA0) * dword_7BA188);
                int below = (int)((menu->unkA4 + menu->unk70) * dword_7BA188);
                if (above + menu->unkAC + 1.0f > item->rect.y0)
                    item->rect.y0 = above + menu->unkAC + 1.0f;
                if (item->rect.y1 > below + menu->unkAC)
                    item->rect.y1 = below + menu->unkAC;
            }
            item->flags2 &= ~0x20;
            if (item->type == 9) {
                if (!(item->rect.x1 > item->rect.x0 - 1.0f && item->rect.y1 > item->rect.y0 - 1.0f))
                    item->flags2 |= 0x20;
            } else {
                if (!(item->rect.x1 > item->rect.x0 + 1.0f && item->rect.y1 > item->rect.y0 + 1.0f))
                    item->flags2 |= 0x20;
            }
            if (item == (MenuItem *)menu->unk1EC[1])
                moved = 0;
        }
    } else {
        menu->flags2 |= 2;
        for (item = menu->items; item; item = item->next)
            item->flags2 |= 0x20;
    }
}

/* where a menu is to scroll to, within its height */
static __inline void menuScrollTo(Menu *menu, float to)
{
    float most = menu->height - VISIBLE_HEIGHT(menu);
    menu->scroll = to;
    if (menu->scroll < 0.0f)
        menu->scroll = 0.0f;
    if (menu->scroll > most)
        menu->scroll = most;
}

/* the same at once */
static __inline void menuScrollNow(Menu *menu, float to)
{
    menuScrollTo(menu, to);
    menu->scrollNow = menu->scroll;
    menu->unkC0 = menu->scrollNow * dword_7BA188;
    sub_71F30(menu);
}

/* the other stick scrolls a menu and the first one in it */
static void sub_735B0(Menu *menu)
{
    float stick = sub_42970(dword_7BA9E0, 4);
    if (stick > 0.1f || stick < -0.1f) {
        menuScrollNow(menu, menu->scrollNow - stick * 3.0f);
        if (menu->children)
            menuScrollNow(menu->children, menu->children->scrollNow - stick * 3.0f);
    }
}

/* the buttons that scroll a menu, or a click on its arrows (items -3 and -4) */
void sub_73750(Menu *menu)
{
    int click = dword_7BA260[menu->player].unk10[0] && !(menu->flags & 0x40000) && (menu->unkC8 & 0x10);
    if (menu->scroll == menu->scrollNow) {
        if (((menu->unkC8 & 2) && (menu->flags & 8)) || (menu->item == -4 && click))
            menuScrollTo(menu, menu->scrollNow + menu->unk98);
        if (((menu->unkC8 & 1) && (menu->flags & 8)) || (menu->item == -3 && click))
            menuScrollTo(menu, menu->scrollNow - menu->unk98);
    }
}

extern int dword_6FEBB0[13];                                /* buttons of the pad for each of the 13 of a menu */

static __forceinline float absf(float f)
{
    int bits = *(int *)&f & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* the length of a tick in seconds */
#define TICK_SECONDS ((1.0f / dword_4E8CEC) * dword_4E7948)

static __forceinline int menuRepeatBit(int k) { return 1 << (k + 16); }

static __forceinline int menuIsDirection(int k) { return k == 0 || k == 1 || k == 2 || k == 3; }

/* the speed of the cursor while the stick is held: it grows up to a limit */
static __forceinline float cursorFaster(float speed)
{
    float faster = speed + 0.0256f;

    return faster > 2.25f ? 2.25f : faster;
}

/* a held button repeats: its time starts again, and the menu gets the bit for repeated buttons if it asks for them */
static __inline void menuRepeat(Menu *menu, MenuPlayer *player, int k, int repeats, int repeat)
{
    player->unk7C[k] = 0.0f;
    if (repeats)
        menu->buttons |= repeat;
}

/* reads the pads that may use the menu: moves the cursor, or takes the stick for the first four buttons. MenuPlayer.unk7C is how long each button has been
   held (below 0: not to be read yet), unkB0 whether it repeats */
void sub_73870(Menu *menu)
{
    float elapsed = TICK_SECONDS;
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    int held = 0, i;
    int stick[4];

    player->unk00 &= ~2;
    for (i = 0; i < 4; i++) {
        if (menu->players & (1 << i)) {
            int pad = sub_356800(i);
            float x = sub_42970(pad, 1);
            float y = sub_42970(pad, 2);
            int buttons = sub_42760(pad);
            int first = 0, k;       /* the first button to look at: the stick moves the cursor instead */
            if (dword_7BA260[menu->player].unk10[0] && !(menu->flags & 0x40000)) {
                float scaleX = 1.0f, scaleY = dword_7BA188 / dword_7BA038;
                if (x >= 0.1f)
                    scaleX = 1.0f - player->slowRight;
                else if (x <= 0.1f)
                    scaleX = 1.0f - player->slowLeft;
                if (y >= 0.1f)
                    scaleY = (1.0f - player->slowUp) * scaleY;
                else if (y <= 0.1f)
                    scaleY = (1.0f - player->slowDown) * scaleY;
                if (absf(x) >= 0.1f) {
                    player->speedX = cursorFaster(player->speedX);
                } else {
                    player->speedX = 0.625f;
                }
                if (absf(y) >= 0.1f) {
                    player->speedY = cursorFaster(player->speedY);
                } else {
                    player->speedY = 0.625f;
                }
                player->menuX += player->speedX * dword_4E7948 * scaleX * x;
                player->menuY -= ((player->speedY * dword_4E7948) * scaleY) * y;
                player->stickX = x;
                player->stickY = 0.0f - y;
                sub_71050(player);
                first = 4;
            } else {
                stick[0] = y > 0.3f;
                stick[1] = y < -0.3f;
                stick[2] = x < -0.3f;
                stick[3] = x > 0.3f;
            }
            for (k = first; k < 13; k++) {
                int bit = 1 << k, repeat = menuRepeatBit(k);
                int before = player->unk78 & bit;
                int repeats = k < 4 || !(menu->style->flags & 0x800);
                int direction = menuIsDirection(k);
                if (player->unk7C[k] < 0.0f) {
                    float time = elapsed + player->unk7C[k];

                    if (time > 0.0f)
                        time = 0.0f;
                    player->unk7C[k] = time;
                    player->unkB0[k] = 0;
                    if ((dword_6FEBB0[k] & buttons) || (k < 4 && stick[k]))
                        held |= bit;
                } else if ((dword_6FEBB0[k] & buttons) || (k < 4 && stick[k])) {
                    held |= bit;
                    menu->unkC8 |= bit;
                    if (!before)
                        menu->buttons |= bit | repeat;
                    player->unk7C[k] = elapsed + player->unk7C[k];
                    if (!player->unkB0[k]) {
                        if (player->unk7C[k] >= (direction ? 0.37f : 0.65f)) {
                            player->unkB0[k] = 1;
                            menuRepeat(menu, player, k, repeats, repeat);
                        }
                    } else if (player->unk7C[k] >= 0.1f) {
                        menuRepeat(menu, player, k, repeats, repeat);
                    }
                } else {
                    player->unk7C[k] = 0.0f;
                    player->unkB0[k] = 0;
                    if (before)
                        menu->unkC8 |= repeat;
                }
            }
        }
    }
    player->unk78 = held;
}

/* how strongly an item is marked: MenuItem 0x34 while it is the highlighted one, 0x104 while flag 0x10 of its options is set. */
static void sub_76400(MenuItem *item)
{
    if (item && sub_74760(item->row) && item->row->list == item) {
        item->unk34 += TICK_SECONDS;
        if (item->unk34 > 1.0f)
            item->unk34 = 1.0f;
    } else {
        item->unk34 -= TICK_SECONDS;
        if (item->unk34 < 0.0f)
            item->unk34 = 0.0f;
    }
    if (item->flagsB8 & 0x10) {
        item->unk104 += TICK_SECONDS;
        if (item->unk104 > 1.0f)
            item->unk104 = 1.0f;
    } else {
        item->unk104 -= TICK_SECONDS;
        if (item->unk104 < 0.0f)
            item->unk104 = 0.0f;
    }
}

/* the places of a menu and of its window on the screen, from those in the menu */
static void sub_73CC0(Menu *menu)
{
    menu->unk7C = 0.0f;
    menu->unk80 = 0.0f;
    if (!dword_7BA260[dword_7BA9E0].unkFC) {
        menu->unk7C = menu->unk60;
        menu->unk80 = menu->unk64;
    }
    menu->unkA8 = dword_7BA038 * menu->unk7C + dword_7BA180;
    menu->unkAC = menu->unk80 * dword_7BA188 + dword_7BA184;
    menu->unkB0 = menu->width * dword_7BA038;
    menu->unkB4 = menu->unk68 * dword_7BA188;
    menu->unkB8 = menu->unk74 * dword_7BA038;
    menu->unkBC = menu->unk78 * dword_7BA188;
    menu->unkCC = menu->unkA8;
    menu->unkD0 = menu->unkAC;
    menu->unkD4 = menu->unkB0;
    menu->unkD8 = menu->unkB4;
    menu->unkDC = menu->unkB8;
    menu->unkE0 = menu->unkBC;
    menu->unk104 = 1.0f;
}

/* the end of a menu: the last items are laid out, and the styles taken that are in use now */
void sub_75E70(void)
{
    if (!S32(dword_7BB1E0, 0x20)) {
        dword_7BB1E8->unk08[4] = (int)menuStyleGetCurrent();
        dword_7BB1E8->style = itemStyleGetCurrent();
        dword_7BB1E8->colours = (unsigned int *)boxStyleGetCurrent();
        dword_7BB1E8->unk24[0] = (int)frameStyleGetCurrent();
    }
    if (S32(dword_7BB1E0, 0x20) == 1) {
        menuFlushItem();
        dword_7BB1E8->unk68 += dword_7BB1E8->style->unk0C[3];
    }
    S32(dword_7BB1E0, 0x20) = 2;
    screenSetRect(dword_7BA260[dword_7BA9E0].colourB[0], dword_7BA260[dword_7BA9E0].colourB[1], dword_7BA260[dword_7BA9E0].colourB[2],
              dword_7BA260[dword_7BA9E0].colourB[3]);
    sub_73CC0(dword_7BB1E8);
}

/* moves a menu towards the place it is to scroll to: in the time of unk8C[0], when that is more than 10 away */
void sub_731B0(Menu *menu)
{
    if (!(menu->flags2 & 0xC)) {
        float way, distance, dt;
        menu->scrollSpeed = menu->unk94;
        way = menu->scroll - menu->scrollNow;
        distance = absf(way);
        if (!(menu->flags & 4) && distance > 10.0f && VISIBLE_HEIGHT(menu) != menu->height) {
            if (menu->scroll > menu->scrollNow) {
                if (menu->scrollTime != 0.0f) {
                    dt = 1.0f / dword_4E8CEC;
                    menu->scrollSpeed = (dt / menu->scrollTime) * way;
                }
            } else {
                if (menu->scrollTime != 0.0f) {
                    dt = 1.0f / dword_4E8CEC;
                    menu->scrollSpeed = (dt / menu->scrollTime) * (menu->scrollNow - menu->scroll);
                }
            }
        }
    }
    if (menu->scrollNow != menu->scroll) {
        if (menu->scrollNow > menu->scroll) {
            menu->scrollNow -= menu->scrollSpeed * dword_4E7948;
            if (menu->scroll > menu->scrollNow)
                menu->scrollNow = menu->scroll;
        } else if (menu->scroll > menu->scrollNow) {
            menu->scrollNow += menu->scrollSpeed * dword_4E7948;
            if (menu->scrollNow > menu->scroll)
                menu->scrollNow = menu->scroll;
        }
    }
    menu->unkC0 = menu->scrollNow * dword_7BA188;
}

static __forceinline void menuPlaySound(int sound)
{
    SoundRequest request;
    sub_45390(&request);
    request.id = sound;
    sub_45820(&request);
}

/* the next option of an item that is not off, or the next value of a slider (flag 0x200000); flag 8 of flags2: it is not the one of before */
void sub_755D0(MenuItem *item)
{
    int next;
    if (item->flags & 1)
        return;
    if (item->flagsB8 & 0x200000) {
        next = item->current + item->unkA8;
        if (next <= item->unk9C) {
            if (dword_7BA16C)
                menuPlaySound(dword_7BA178->unk08);
            sub_75430(item, next);
        }
    } else if (item->numOptions > 0) {
        next = item->current;
        do {
            next++;
            if (next >= item->numOptions)
                next = 0;
        } while (item->current != next && (item->options[next].unk0C & 1));
        if (dword_7BA16C)
            menuPlaySound(dword_7BA178->unk08);
        sub_75430(item, next);
    }
    if (item->current != item->unkD4)
        item->flags2 |= 8;
    else
        item->flags2 &= ~8;
}

void sub_80080(MenuItem *item);

#define THUMB_SIZE(menu, size) ((size) * dword_7BA188 * 0.5f)

/* the track of the scroll bar */
static __inline void menuBar(Menu *menu, Rect *r)
{
    int side = menu->style->unk70 ? 2 : 0;
    float width;
    r->x0 = menu->style->unk74 * dword_7BA038 + (&menu->unkE4)[side];
    r->x1 = menu->style->unk78 * dword_7BA038 + (&menu->unkE4)[side];
    r->y0 = menu->unk6C * dword_7BA188 + menu->unkAC;
    r->y1 = menu->unk70 * dword_7BA188 + menu->unkAC;
    width = r->x1 - r->x0;
    r->y0 = width + r->y0;
    r->y1 = r->y1 - width;
}

/* one tick of a menu with the cursor: the scroll bar, the edges above and below that scroll it, and the item under it.
   MenuPlayer 0x38 to 0x44 slow the cursor down in the four directions */
/* NONMATCHING: 10 of 441 instructions where the place of the cursor on the thumb is worked out (77956 to 7798F), ours is three shorter; two orders are turned there: the original has the
   difference first in the product (7797E) and the word on the stack first in the last sum (77989, 7798F), ours the quotient and the bar's sum: only which of two NaNs stays could differ. Differential test INCOMPLETE: 50, 66 and 69 runs the same with the seeds 1, 77 and 5303,
   none different, 35 to 40%; on valid records 600 of 600 the same, all but one instruction */
static void sub_777E0(Menu *menu)
{
    int part = -1;                                          /* -2 thumb, -3 and -4 the arrows, -5 the track, -1 none */
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    MenuItem *item;
    Rect all, up, thumb, track, down;

    sub_71400(menu, &all, &track, &thumb, &up, &down);
    player->slowUp = 0.0f;
    player->slowDown = 0.0f;
    player->slowLeft = 0.0f;
    player->slowRight = 0.0f;
    if (!(menu->unkC8 & 0x10))
        menu->unk190[1] = -1;
    if ((menu->unkC8 & 0x10) && menu->unk190[1] == -2) {
        float within = (thumb.y1 - thumb.y0) * menu->cursor[1];
        menuScrollNow(menu, player->stickY * 3.0f + menu->scrollNow);
        {
            Rect bar;
            menuBar(menu, &bar);
            player->cursorY = within + ((bar.y1 - bar.y0) * (menu->scrollNow / menu->height) + bar.y0);
        }
        player->menuY = (player->cursorY - dword_7BA184) * dword_7BA030;
        sub_71050(player);
        player->slowUp = 1.0f;
        player->slowDown = 1.0f;
        player->slowLeft = 1.0f;
        player->slowRight = 1.0f;
        part = -2;
        player->speedX = 0.0f;
        player->speedY = 0.0f;
    } else if (menuCursorIn(&all)) {
        int held = menu->unk190[1];
        if ((held == -1 || held == -3) && menuCursorIn(&up)) {
            part = -3;
            menuKeepCursor(menu, &up);
        } else if (sub_71240(menu, -4, &down)) {
            part = -4;
            menuKeepCursor(menu, &up);                      /* the upper one, too */
        } else if (menuCursorInRect(&track)) {
            if (sub_71240(menu, -2, &thumb) || held == -2) {
                part = -2;
                menu->unk190[1] = -1;
                if (menu->buttons & 0x10) {
                    menu->unk190[1] = part;
                    sub_71190(menu, &thumb);
                }
            } else {
                part = -5;
                sub_71190(menu, &track);
                if (menu->buttons & 0x10) {
                    sub_736F0(menu, menu->cursor[1]);
                    menu->scrollNow = menu->scroll;
                    menu->unkC0 = menu->scrollNow * dword_7BA188;
                    sub_71F30(menu);
                    part = -2;
                }
            }
        }
        menu->flags2 &= ~0xC;
    } else if (menu->height > VISIBLE_HEIGHT(menu)) {
        float elapsed = (1.0f / dword_4E8CEC) * dword_4E7948;
        Rect over, under;
        int above, below;

        over.x0 = menu->unkA8;
        over.y0 = menu->unkAC - THUMB_SIZE(menu, menu->unkA0);
        over.x1 = menu->unkB0 + menu->unkA8;
        over.y1 = THUMB_SIZE(menu, menu->unkA0) + menu->unkAC;
        under.x0 = menu->unkA8;
        under.y0 = menu->unkB4 + menu->unkAC - THUMB_SIZE(menu, menu->unkA4);
        under.x1 = menu->unkB0 + menu->unkA8;
        under.y1 = THUMB_SIZE(menu, menu->unkA4) + menu->unkB4 + menu->unkAC;
        above = sub_71240(menu, -1, &over) && menu->unkA0 > 0.0f;
        below = sub_71240(menu, -1, &under) && menu->unkA4 > 0.0f;
        if (above)
            player->slowUp = 1.0f;
        if (below)
            player->slowDown = 1.0f;
        if (above && player->stickY < 0.0f) {
            float push = absf(player->stickY), speed;
            if (!(menu->flags2 & 4))
                menu->scrollSpeed = 0.5f;
            speed = push * elapsed * 3.0f + menu->scrollSpeed;
            if (speed > 1.5f)
                speed = 1.5f;
            menu->scrollSpeed = speed;
            menuSetScroll(menu, menu->scrollNow - speed);
            menu->flags2 |= 4;
            player->speedY = 0.0f;
            player->slowLeft = push;
            player->slowRight = push;
        } else if (below && player->stickY > 0.0f) {
            float push = absf(player->stickY), speed;
            if (!(menu->flags2 & 8))
                menu->scrollSpeed = 0.5f;
            speed = push * elapsed * 3.0f + menu->scrollSpeed;
            if (speed > 1.5f)
                speed = 1.5f;
            menu->scrollSpeed = speed;
            menuSetScroll(menu, menu->scrollNow + speed);
            menu->flags2 |= 8;
            player->speedY = 0.0f;
            player->slowLeft = push;
            player->slowRight = push;
        } else if (menu->flags2 & 0xC) {
            float speed = menu->scrollSpeed - elapsed * 12.0f;
            if (speed < 0.0f)
                speed = 0.0f;
            menu->scrollSpeed = speed;
            if (menu->flags2 & 4)
                menuSetScroll(menu, menu->scrollNow - speed);
            else
                menuSetScroll(menu, menu->scrollNow + speed);
            if (menu->scrollSpeed < 0.1f)
                menu->flags2 &= ~0xC;
        }
    }
    if (part != -1 && (menu->unk190[1] == -1 || menu->unk190[1] == part)) {
        sub_76EF0(menu, 0);
        menu->item = part;
        menu->unk190[0] = -1;
        return;
    }
    item = sub_71360(menu);
    if (item) {
        int (*allowed)(Menu *) = menu->style->allowed;
        if (!allowed || allowed(menu)) {
            if (item->unkB4)
                sub_80080(item);
            menuKeepCursor(menu, &item->rect);
        }
    }
    sub_76EF0(menu, item);
}

/* closes a menu that is open in another one, and gives the focus back to that */
void sub_78D80(Menu *menu)
{
    if (menu->parent) {
        if (menu->state != 4)
            sub_75980(menu, 4);
        sub_773B0(menu->parent->parent, menu->parent);
        menu = menu->parent;
        if (dword_7BA260[menu->player].unk10[0] && !(menu->flags & 0x40000))
            sub_777E0(menu);
    }
}

/* chooses an option of an item (its number; with flag 0x200000 the value itself) and writes it to where flags2 says: 0x40 the number or, with 0x100, the
   value of the option, 0x80 per cent as a float, 4 a function */
void sub_75430(MenuItem *item, int option)
{
    int value, old, i;
    MenuOption *p;
    void (*changed)(Menu *, MenuItem *);

    if (!item)
        return;
    old = item->current;
    item->current = option;
    if (!(item->flagsB8 & 0x200000)) {
        p = item->options;
        for (i = 0; i < option; i++)
            if (p)
                p = p->next;
        value = p->value;
    } else {
        value = -1;
    }
    item->unkCC = value;
    if (item->unkD0 != -1 && old != option) {
        Menu *menu = item->row;

        item->unkD0 = old;
        if (menu->state != 4 && menu->state != 5) {
            if (item->flags2 & 0x40)
                *item->setting = (item->flags2 & 0x100) ? value : option;
            if (item->flags2 & 0x80)
                *(float *)item->setting = item->current * 0.01f;
            if (item->flags2 & 4)
                ((void (*)(int))item->setting)(item->current);
        }
        changed = (void (*)(Menu *, MenuItem *))item->callback;
        if (changed)
            changed(item->row, item);
    } else if (item->unkD0 == -1) {
        if (option != -1) {
            changed = (void (*)(Menu *, MenuItem *))item->callback;
            if (changed)
                changed(item->row, item);
        }
        item->unkD0 = item->unkD4 = item->current;
    }
}

/* top of a menu that stands in the middle between the margins of its style */
float sub_74580(Menu *menu)
{
    Menu *page = menuFindUp(menu, 1);
    float top;
    if (page && (page->flags & 0x40000000))
        top = 0.0f;
    else
        top = menu->style->unk7C;
    return (menu->style->unk80 - top - menu->unk68) * 0.5f + top;
}

/* can a button of the line at the bottom be used */
int sub_76510(Menu *menu, int i)
{
    MenuItem *item = menu->list;
    if (!sub_74760(menu) && !(menu->flags & 0x200000) && !(menu->focus && (menu->focus->flags2 & 0x10)))
        return 0;
    if (!menu->button[i].button && item) {
        if (item->flags & 1)
            return 0;
        if (!item->unk38 && !menu->unk1BC && (menu->flags & 0x10000))
            return 0;
    }
    return menu->button[i].unk08 == 0;
}

/* the bars at the sides, MenuPlayer 0xE4 and 0xEC: left and right */
#define BAR_PLACE(side) (p->unkE4[side])
#define BAR_SHOWN(side) (p->unkEC[side])

/* one tick of a menu: how it opens and closes, the buttons and what they do, and the menus inside it. The meaning of the four values
   from 0xE4 of MenuPlayer is a guess: how far the bars left and right of a menu are out, and how strongly they show */
void sub_7A7B0(Menu *menu)
{
    int player;
    MenuPlayer *p;
    Menu *child;
    MenuItem *item;
    float open, elapsed = 1.0f / dword_4E8CEC * dword_4E7948, dt = 1.0f / dword_4E8CEC;
    int refill = 0, modal = 0, oldColumn, oldPlace;
    void (*fn)();

    player = dword_7BA9E0 = menu->player;
    p = &dword_7BA260[player];
    if (menu->flags & 0x400000) {
        Menu *focus = menuGetFocused(menu);
        if (focus && focus->parent == menu)
            modal = 1;
    }
    if (!menu->parent) {
        int flags;
        Menu *screen;
        screen = menuFindUp(menuGetFocused(dword_7BA260[player].root), 1);
        flags = 0;
        if (screen && (screen->flags & 0xC00)) {
            int side;
            float value, way;
            flags = screen->flags;
            side = !(flags & 0x400);
            way = screen->unk214 - BAR_PLACE(side);
            if ((side == 0 && BAR_PLACE(0) == 0.0f) || (side == 1 && BAR_PLACE(1) == 100.0f)) {
                BAR_PLACE(side) = screen->unk214;
            } else {
                if (way >= 0.0f) {
                    value = dt * 200.0f + BAR_PLACE(side);
                    if (value > screen->unk214)
                        value = screen->unk214;
                } else {
                    value = BAR_PLACE(side) - dt * 200.0f;
                    if (screen->unk214 > value)
                        value = screen->unk214;
                }
                BAR_PLACE(side) = value;
            }
            value = dt * 10.0f + BAR_SHOWN(side);
            if (value > 1.0f)
                value = 1.0f;
            BAR_SHOWN(side) = value;
        }
        if (!(flags & 0x400)) {
            float value = BAR_PLACE(0) - dt * 10.0f;
            if (0.0f > value)
                value = 0.0f;
            BAR_PLACE(0) = value;
            value = BAR_SHOWN(0) - (dt * 5.0f);
            if (0.0f > value)
                value = 0.0f;
            BAR_SHOWN(0) = value;
            if (value < 0.001f)
                BAR_PLACE(0) = 0.0f;
        }
        if (!(flags & 0x800)) {
            float value = dt * 10.0f + BAR_PLACE(1);
            if (value > 100.0f)
                value = 100.0f;
            BAR_PLACE(1) = value;
            value = BAR_SHOWN(1) - dt * 5.0f;
            if (0.0f > value)
                value = 0.0f;
            BAR_SHOWN(1) = value;
            if (value < 0.001f)
                BAR_PLACE(1) = 100.0f;
        }
    }
    menu->buttons = 0;
    menu->unkC8 = 0;
    if (sub_74760(menu) || modal) {
        if (dword_7BB1F0[menu->player] < dword_7497B0) {
            sub_73870(menu);
            dword_7BB1F0[menu->player] = dword_7497B0;
        } else if (!modal && menu->parent && (menu->parent->flags & 0x400000)) {
            menu->buttons = menu->parent->buttons;
            menu->unkC8 = menu->parent->unkC8;
        }
    }
    oldColumn = menu->column;
    oldPlace = menu->unk188;
    screenSetRect(dword_7BA260[player].colourB[0], dword_7BA260[player].colourB[1], dword_7BA260[player].colourB[2], dword_7BA260[player].colourB[3]);
    if ((menu->flags & 0x20000) || (menu->flags2 & 0x20)) {
        menu->flags2 &= ~0x20;
        refill = 1;
    }
    if (menu->unk1EC[2] == menu->unk1EC[3]) {
        float value = elapsed * 3.0f + menu->unk1FC;
        if (value > 1.0f)
            value = 1.0f;
        menu->unk1FC = value;
    } else {
        menu->unk1FC = (menu->unk1FC - (elapsed * 3.0f));
        if (menu->unk1FC <= 0.0f) {
            menu->unk1FC = 0.0f;
            menu->unk1EC[2] = menu->unk1EC[3];
            sub_78980(menu);
            refill = 0;
        }
        padConsumeAll(menu->player);
    }
    menu->unk200 = (1.0f - menu->unk1FC) * menu->width;
    if (refill && menu->state != 4 && menu->state != 5)
        sub_78980(menu);
    sub_73CC0(menu);
    menu->stateTime += elapsed;
    if (menu->state == 4 || menu->state == 5) {
        F32(menu, 0x1A8) += elapsed;
        if (menu->stateTime >= menu->style->closeTime)
            menu->stateTime = menu->style->closeTime;
        sub_71D00(menu);
        open = menu->unk1B8;
        menu->unkF8 = open;
        if (dword_7BA260[dword_7BA9E0].unkF8)
            open = 1.0f;
        menu->alpha = open;
    }
    if (menu->state == 1) {
        if (sub_75920(menu))
            menu->stateTime = 0.0f;
        else if (menu->stateTime >= menu->style->unk34)
            sub_75980(menu, 2);
        sub_71D00(menu);
    }
    if (menu->state == 2) {
        if (menu->stateTime >= menu->style->openTime)
            sub_75980(menu, 3);
        sub_71D00(menu);
        open = menu->unk1B8;
        menu->unkF8 = open;
        menu->alpha = dword_7BA260[dword_7BA9E0].unkF8 ? 1.0f : open;
    }
    if (menu->style->unk40 > menu->unk1B8 && sub_74760(menu))
        padConsume(menu->player, 288);
    fn = (void (*)())menu->style->unkD4;
    if (fn)
        fn(menu);
    fn = (void (*)())menu->unk08[1];
    if (fn && ((menu->state != 4 && menu->state != 5 && menu->state != 1) || (menu->flags & 0x100000)))
        fn(menu);
    if ((menu->flags & 2) && (menu->flags2 & 1)) {
        sub_731B0(menu);
        sub_71F30(menu);
        if (menu->state != 4 && menu->state != 5 && !(dword_7BA260[player].unk00 & 1)) {
            sub_73750(menu);
            if (sub_74760(menu) || modal) {
                int done = 0;
                if (!dword_7BA260[menu->player].unk10[0] || (menu->flags & 0x40000)) {
                    if (menu->list && !(menu->flags & 0x10000000)) {
                        int buttons = menu->buttons;
                        int row, count;
                        if ((buttons & 0x10000) && !(menu->unkC8 & 2)) {
                            int n = menu->unk17C[1];
                            do {
                                menu->column = (n + menu->column - 1) % n;
                                menu->list = sub_71A40(menu, menu->column);
                            } while (menu->list->flags & 4);
                        } else if ((buttons & 0x20000) && !(menu->unkC8 & 1)) {
                            int n = menu->unk17C[1];
                            do {
                                menu->column = (menu->column + 1) % n;
                                menu->list = sub_71A40(menu, menu->column);
                            } while (menu->list->flags & 4);
                        }
                        row = menu->column;
                        count = sub_719D0(menu, row, 0)->unk08[2];
                        if (menu->unk188 > count) {
                            menu->unk188 = count - 1;
                            menu->list = sub_71A40(menu, row);
                        }
                        if (buttons & 0x40000) {
                            do {
                                menu->unk188 = (menu->unk188 + count - 1) % count;
                                menu->list = sub_71A40(menu, row);
                            } while (menu->list->flags & 4);
                        }
                        if (buttons & 0x80000) {
                            do {
                                menu->unk188 = (menu->unk188 + 1) % count;
                                menu->list = sub_71A40(menu, row);
                            } while (menu->list->flags & 4);
                        }
                        menu->item = menu->list->id;
                        menu->unk190[0] = sub_719A0(menu, menu->list);
                        if ((row != oldColumn || menu->unk188 != oldPlace) && !dword_7018B4 && dword_7BA16C)
                            sub_21780(dword_7BA178->select);
                        if (menu->list->unkB4 == 1 && !(menu->list->flagsB8 & 0x400000)) {
                            if (menu->buttons & 0x40000)
                                sub_756A0(menu->list);
                            if (menu->buttons & 0x80000)
                                sub_755D0(menu->list);
                        }
                    }
                } else {
                    sub_777E0(menu);
                }
                if (sub_80430((int)menu) & 0x2000)
                    sub_735B0(menu);
                if (menu->list && !(menu->flags & 8) && (!dword_7BA260[menu->player].unk10[0] || (menu->flags & 0x40000)))
                    sub_73380(menu, menu->list);
                if (menu->unk1B8 >= menu->style->unk40) {
                    int any = (sub_80430((int)menu) & 0x10) && (menu->buttons & 0x1000000);
                    int ok = (menu->buttons & 0x10) || any;
                    int second = (menu->buttons & 0x100000) || any;
                    if (ok || second) {
                        item = menu->list;
                        if (sub_73DE0(menu)) {
                            if (item && ((item->flags & 0x1000000) || ok)) {
                                if (!(item->flags & 5)) {
                                    int did = 0;
                                    fn = (void (*)())item->unk38;
                                    if (fn) {
                                        did = 1;
                                        done = 1;
                                        fn(menu);
                                    }
                                    fn = (void (*)())menu->unk1E0;
                                    if (fn && S32(item, 0x108) != 1) {
                                        fn();
                                        did |= 2;
                                    }
                                    if (item->unkB4)
                                        sub_800A0(menu, item);
                                    if (did && dword_79094C <= 100)
                                        sub_21780(3366);
                                } else if (dword_79094C == 101) {
                                    sub_21780(3372);
                                }
                            }
                            if (ok) {
                                fn = menu->unk1BC;
                                if (fn && (!item || !(item->flags & 1) || item->unk38) && !done) {
                                    fn(menu);
                                    done = 1;
                                    if (dword_79094C <= 100)
                                        sub_21780(3366);
                                    fn = (void (*)())menu->unk1E0;
                                    if (fn)
                                        fn();
                                }
                            }
                        }
                    }
                    if ((menu->buttons & 0x20) && !done && sub_73DE0(menu)) {
                        int did = 0;
                        if (menu->onSelect) {
                            int (*back)(Menu *) = menu->onSelect;
                            menu->item = menu->userData;
                            back(menu);
                            did = 1;
                        } else if (menu->flags & 0x2000) {
                            sub_79C00(sub_71AA0(menu, 1)->parent);
                            did = 2;
                        }
                        fn = (void (*)())menu->unk1E4;
                        if (fn) {
                            fn();
                            did |= 4;
                        }
                        if (did && dword_79094C <= 100)
                            sub_21780(3367);
                    }
                    if ((menu->unkC8 & 4) && menu->previous)
                        menu->previous(menu);
                    if ((menu->unkC8 & 8) && menu->next)
                        menu->next(menu);
                    if ((menu->flags & 0x8000000) && (menu->buttons & 0x40)) {
                        fn = (void (*)())menu->style->unkA8;
                        if (fn)
                            fn();
                    }
                }
            }
        }
        for (item = menu->items; item; item = item->next) {
            sub_76400(item);
            if (item->options) {
                switch (item->unkB4) {
                case 2:
                    sub_7BD10(menu, (Menu *)item);
                    break;
                }
            }
        }
    }
    for (child = menu->children; child; child = child->sibling)
        sub_7A7B0(child);
    if (menu->state == 4 && menu->unk1B8 <= 0.0f)
        sub_758B0(menu);
    dword_7BA9E0 = menu->player;
    dword_7018B4 = 0;
}

typedef struct ItemPlace { Rect all, inside; } ItemPlace;    /* an item on the screen, and what is left inside the margins of its style */

void sub_72B70(Menu *menu, MenuItem *item, Rect *r), sub_727F0(Menu *menu);
void sub_74030(Menu *menu, MenuItem *item, ItemPlace *place), sub_76150(Menu *menu, MenuItem *item, Rect *r), sub_73FC0(Menu *menu, float *box);
void sub_7D8B0(Menu *menu, MenuItem *item), sub_7F8B0(Menu *menu, MenuItem *item);
extern int dword_6FEBAC, dword_701898[];

#define IS_TEXT(item) ((item)->type == 4 || (item)->type == 7 || (item)->type == 8)

/* for a menu that is drawn into a picture first: the part of the picture that is used, its corners as shares of the picture, and where it goes on the
   screen */
static void sub_742D0(Rect *on, Rect *part, Menu *menu, Rect *share)
{
    if (dword_7BA260[dword_7BA9E0].unkFC) {
        part->x0 = menu->unkE4;
        part->y0 = menu->unkE8;
        part->x1 = menu->unkEC;
        part->y1 = menu->unkF0;
    } else {
        part->x0 = 0.0f;
        part->y0 = 0.0f;
        part->x1 = (float)(unsigned int)texGetWidth(menu->unk4C);
        part->y1 = (float)(unsigned int)texGetHeight(menu->unk4C);
    }
    on->x0 = (menu->unk60 * dword_7BA038) + dword_7BA180;
    on->y0 = (dword_7BA188 * menu->unk64) + dword_7BA184;
    on->x1 = (menu->width + menu->unk60) * dword_7BA038 + dword_7BA180;
    on->y1 = (menu->unk68 + menu->unk64) * dword_7BA188 + dword_7BA184;
    share->x0 = sub_560E0(menu->unk4C, part->x0 + 1.0f);
    share->y0 = sub_56120(menu->unk4C, part->y0 + 1.0f);
    share->x1 = sub_560E0(menu->unk4C, part->x1 - 2.0f);
    share->y1 = sub_56120(menu->unk4C, part->y1 - 2.0f);
}

/* draws a menu and those in it. pass 1 draws only the bars at the sides, pass 2 all but them; depth counts the menus around it */
int sub_76810(Menu *menu, int pass, int depth)
{
    Rect part, on, share;
    MenuPlayer *player;
    MenuItem *item;
    Menu *child;
    void (*draw)();
    int result, owner = menu->player;

    dword_6F73E8 = pass;
    dword_7BA9E0 = owner;
    sub_1ED60(2);
    if ((pass != 1 && pass != 2) || (pass == 1 && (menu->flags & 0xC00)) || (pass == 2 && !(menu->flags & 0xC00))) {
        sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
        if ((menu->flags & 2) && (menu->flags2 & 1) && !(menu->flags2 & 2) && menu->unkEC > menu->unkE4 + 1.0f && menu->unkF0 > menu->unkE8 + 1.0f) {
            int kind = dword_7BA260[dword_7BA9E0].unkF8;
            if (kind == 1)
                menu->unk4C = dword_6FEBAC;
            else if (kind == 3)
                menu->unk4C = -2;
            else if (kind == 2)
                menu->unk4C = dword_701898[depth];
            sub_742D0(&on, &part, menu, &share);
            kind = dword_7BA260[dword_7BA9E0].unkF8;
            if (kind == 1 || kind == 3 || kind == 2) {
                int filter = sub_19D70(14);
                sub_1A010((int)part.x0, (int)part.y0, (int)part.x1, (int)part.y1);
                sub_1EDE0(menu->unk4C, -1);
                sub_1A0D0(15, (int)part.x0, (int)part.y0, (int)part.x1, (int)part.y1, 0);
                sub_19D70(filter);
            }
            dword_7BA9E0 = menu->player;
            player = &dword_7BA260[dword_7BA9E0];
            screenSetRect(player->colourB[0], player->colourB[1], player->colourB[2], player->colourB[3]);
            sub_1A010((int)menu->unkE4, (int)menu->unkE8, (int)menu->unkEC, (int)menu->unkF0);
            draw = (void (*)())menu->style->drawBack;
            if (draw) {
                draw(menu);
            } else if (!(sub_80430((int)menu) & 0x200)) {
                float alpha = menu->alpha;
                unsigned int colour[4], c0, c1, c2, c3;     /* c0 to c3: with red and blue exchanged */
                int i;
                for (i = 0; i < 4; i++)
                    colour[i] = colourScaleAlpha(menu->colours[20 + i], alpha);
                c0 = SWAP_COLOUR(colour[0]);
                c1 = SWAP_COLOUR(colour[1]);
                c2 = SWAP_COLOUR(colour[2]);
                c3 = SWAP_COLOUR(colour[3]);
                sub_1A6F0(menu->unkE4, menu->unkE8, menu->unkEC, menu->unkF0, c0, c1, c2, c3);
            }
            draw = (void (*)())menu->unk08[2];
            if (draw)
                draw(menu);
            if (menu->flags & 0x2000000) {
                for (item = menu->items; item; item = item->next) {
                    if (!(item->flags2 & 0x20)) {
                        ItemPlace place;
                        sub_722B0(menu, item);
                        sub_71E90(menu, item, &place.all);
                        if (sub_757E0(item) && !(item->flags & 0x100000)) {
                            draw = (void (*)())menu->style->drawItem;
                            if (draw)
                                draw(menu, item, &place);
                            else
                                sub_72B70(menu, item, &place.all);
                        }
                        sub_722B0(menu, item);
                        sub_19D70(1);
                        if (item->type == 5) {
                            float *margin = (float *)menu->unk24[0];
                            place.inside.x0 = (dword_7BA038 * margin[0]) + place.all.x0;
                            place.inside.y0 = (margin[1] * dword_7BA188) + place.all.y0;
                            place.inside.x1 = place.all.x1 - (margin[2] * dword_7BA038);
                            place.inside.y1 = place.all.y1 - (margin[3] * dword_7BA188);
                            if (!item->unk50[0])
                                sub_74030(menu, item, &place);
                        }
                        draw = (void (*)())item->unk50[0];
                        if (draw)
                            draw(menu, item, &place);
                        sub_722B0(menu, item);
                        if (IS_TEXT(item) && item->text && dword_6F73E8 != 3 && dword_6F73E8 != 4 && dword_6F73E8 != 6)
                            sub_76150(menu, item, &place.all);
                        draw = (void (*)())menu->style->drawnItem;
                        if (draw)
                            draw(item);
                    }
                }
                if (dword_6F73E8 != 3 && dword_6F73E8 != 4 && dword_6F73E8 != 6 && menu->height > VISIBLE_HEIGHT(menu)) {
                    if (sub_80430((int)menu) & 0x20) {
                        sub_73FC0(menu, &menu->unkE4);
                    } else if (sub_80430((int)menu) & 0x40) {
                        draw = (void (*)())menu->style->drawBar;
                        if (draw)
                            draw(menu);
                        else
                            sub_727F0(menu);
                    }
                }
                for (item = menu->items; item; item = item->next) {
                    if (!(item->flags2 & 0x20) && !(item->flags & 0x20) && IS_TEXT(item) && (item->numOptions > 0 || item->unkB4 == 5 || item->unkB4 == 6) &&
                        dword_6F73E8 != 3 && dword_6F73E8 != 4 && dword_6F73E8 != 6) {
                        sub_7D8B0(menu, item);
                        sub_7F8B0(menu, item);
                    }
                }
            }
            sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
            draw = (void (*)())menu->style->drawnAll;
            if (draw)
                draw(menu);
            kind = dword_7BA260[dword_7BA9E0].unkF8;
            if (kind && kind != 2) {
                sub_1EDE0(-6, -1);
                sub_1ED50(menu->unk4C);
                draw = (void (*)())menu->style->drawPicture;
                if (draw)
                    draw(menu, &part, &on, &share);
                else
                    sub_1F090((int)on.x0, (int)on.y0, (int)on.x1, (int)on.y1, (int)(part.x0 * 16.0f), (int)(part.y0 * 16.0f), (int)(part.x1 * 16.0f),
                              (int)(part.y1 * 16.0f), 0x7F7F7F7F);
            }
        }
    }
    child = menu->children;
    if (child) {
        depth++;
        do {
            sub_76810(child, pass, depth++);
            child = child->sibling;
        } while (child);
    }
    result = sub_1ED60(1);
    dword_7BA9E0 = menu->player;
    return result;
}

/* the size of a picture in sixteenths, for drawing all of it */
#define TEX_WIDTH(texture)  (g_texTable->info[texture].width * 16)
#define TEX_HEIGHT(texture) (g_texTable->info[texture].height * 16)

static __inline float sineOf(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[(int)(angle + 0.5f) & 0x7FF];
}

void  sub_822E0(float x0, float y0, float x1, float y1, int colour), sub_82340(float x0, float y0, float x1, float y1, int colourA, int colourB);
void  sub_7D2B0(void *p), sub_7BCD0(Menu *menu, MenuItem *item, Rect *r), sub_7B3D0(MenuItem *item);

/* the previous option of an item, see sub_755D0 */
void sub_756A0(MenuItem *item)
{
    int next;
    if (item->flags & 1)
        return;
    if (item->flagsB8 & 0x200000) {
        next = item->current - item->unkA8;
        if (next >= item->unkA0) {
            if (dword_7BA16C)
                menuPlaySound(dword_7BA178->unk08);
            sub_75430(item, next);
        }
    } else if (item->numOptions > 0) {
        next = item->current;
        do {
            next--;
            if (next < 0)
                next = item->numOptions - 1;
        } while (item->current != next && (item->options[next].unk0C & 1));
        if (dword_7BA16C)
            menuPlaySound(dword_7BA178->unk08);
        sub_75430(item, next);
    }
    if (item->current != item->unkD4)
        item->flags2 |= 8;
    else
        item->flags2 &= ~8;
}

/* a line across the menu: a dark one and a light one below it */
void sub_73110(Menu *menu, MenuItem *item, Rect *r)
{
    int dark = colourScaleAlpha(menu->colours[15], menu->alpha);
    int light = colourScaleAlpha(menu->colours[16], menu->alpha);
    float x0 = r->x0, x1 = r->x1;
    float y = (r->y1 - r->y0) * 0.5f + r->y0;
    sub_1B090((int)x0, (int)y, (int)x1, (int)y, dark);
    sub_1B090((int)x0, (int)(y + 1.0f), (int)x1, (int)(y + 1.0f), light);
}

/* a frame round a group of items, open at the top where its title stands */
void sub_74030(Menu *menu, MenuItem *item, ItemPlace *place)
{
    int dark = colourScaleAlpha(menu->colours[15], menu->alpha);
    int light = colourScaleAlpha(menu->colours[16], menu->alpha);
    char *text = item->text;
    Rect *inside = &place->inside;
    float x0, y0, x1, y1, x, y, left, right, width, height;

    if (item->flags & 0x2000)
        text = textToUpper(text);
    text = textWrap(text, 0.0f);
    x0 = (inside->x0 - place->all.x0) * 0.5f + place->all.x0;
    y0 = (inside->y0 - place->all.y0) * 0.5f + place->all.y0;
    x1 = (place->all.x1 - inside->x1) * 0.5f + inside->x1;
    y1 = (place->all.y1 - inside->y1) * 0.5f + inside->y1;
    textSetFont(17);
    sub_3FCF0(&width, &height, text, 0);
    y = y0 - height * 0.5f;
    if (item->unk30 == 1)
        x = place->inside.x1 - width;
    else
        x = place->inside.x0;
    left = x - 5.0f;
    right = x + width + 5.0f;
    sub_41E30(x, y, text, dark, light);
    dark = colourScaleAlpha(sub_154C50(dark, 0xC08107F, 0.7f), 0.7f);
    sub_1B090((int)(x0 + 1.0f), (int)(y1 - 1.0f), (int)(x0 + 1.0f), (int)(y0 + 1.0f), light);
    sub_1B090((int)(x0 + 1.0f), (int)(y0 + 1.0f), (int)left, (int)(y0 + 1.0f), light);
    sub_1B090((int)right, (int)(y0 + 1.0f), (int)(x1 - 1.0f), (int)(y0 + 1.0f), light);
    sub_1B090((int)x1, (int)y0, (int)x1, (int)y1, light);
    sub_1B090((int)x1, (int)y1, (int)x0, (int)y1, light);
    sub_1B090((int)x0, (int)(y1 - 1.0f), (int)x0, (int)y0, dark);
    sub_1B090((int)x0, (int)y0, (int)left, (int)y0, dark);
    sub_1B090((int)right, (int)y0, (int)x1, (int)y0, dark);
    sub_1B090((int)(x1 - 1.0f), (int)(y0 + 1.0f), (int)(x1 - 1.0f), (int)(y1 - 1.0f), dark);
    sub_1B090((int)(x1 - 1.0f), (int)(y1 - 1.0f), (int)x0, (int)(y1 - 1.0f), dark);
}

/* arrows at the right edge: there is more above or below */
void sub_73E40(Menu *menu, float *box, int up, int down)
{
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    int texture = texGetId(708);
    int width = TEX_WIDTH(texture);
    int height = TEX_HEIGHT(texture);
    Rect r;
    int x;

    sub_1A010((int)box[0], (int)box[1], (int)(box[2] - 1.0f), (int)(box[3] - 1.0f));
    r.y0 = menu->unk6C * dword_7BA188 + menu->unkAC;
    r.x1 = box[2];
    r.y1 = menu->unk70 * dword_7BA188 + menu->unkAC;
    x = (int)(r.x1 - 14.0f - 10.0f);
    sub_19D70(1);
    sub_19650(0);
    sub_1ED50(texture);
    if (up)
        sub_1F090(x, (int)r.y0, x + 14, (int)(r.y0 + 20.0f), 0, 0, width, height, colour);
    if (down)
        sub_1F090(x, (int)(r.y1 - 10.0f), x + 14, (int)(r.y1 - 30.0f), 0, 0, width, height, colour);
}

void sub_73FC0(Menu *menu, float *box)
{
    if (!(menu->flags & 0x100)) {
        int up = 0, down = 0;
        if (menu->scrollNow > 0.5f)
            up = 1;
        if (menu->height - (menu->unk70 - menu->unk6C) - menu->scrollNow > 0.5f)
            down = 1;
        if (up | down)
            sub_73E40(menu, box, up, down);
    }
}

/* the text of an item */
void sub_76150(Menu *menu, MenuItem *item, Rect *r)
{
    int colour, shadow;
    float width, x, y, limit;
    char *text;

    if (item->flags & 0x20)
        return;
    width = item->scale;
    sub_75F60(menu, item, &colour, &shadow);
    sub_19D70(1);
    sub_19650(0);
    textSetFont(item->font);
    x = item->margin * dword_7BA038 + r->x0;
    if (item->unk30 == 1) {
        dword_7E7260 = 2;
    } else if (item->unk30 == 2) {
        float margin = menu->marginLeft;
        if (item->scale == 0.0f) {
            width = item->width;
            margin = 0.0f;
        }
        item->margin = width * 0.5f;
        x = (item->margin + margin) * dword_7BA038 + r->x0;
        dword_7E7260 = 1;
    }
    y = item->textX * dword_7BA188 + r->y0;
    limit = dword_7BA038 * width;
    text = item->text;
    if (item->flags & 0x4000000) {
        limit = item->width - menu->marginRight - menu->marginLeft;
        if (item->flags & 0x2000)
            text = textToUpper(text);
        text = textWrap(text, 0.0f);
        sub_40A40(text, dword_7BA038 * limit, 0, 1);
    } else {
        if (item->flags & 0x2000)
            text = textToUpper(text);
        text = textWrap(text, limit);
    }
    if (sub_74760(item->row) && item->row->list == item && !(item->flags & 0x80))
        sub_41E30(x, y, text, colour, shadow);
    else if (item->flags & 0x80)
        sub_41D20(x, y, 0, text, colour, menu->unkAC - menu->unkA0 * dword_7BA188, menu->unkAC, menu->unkB4 + menu->unkAC,
                  menu->unkA4 * dword_7BA188 + menu->unkB4 + menu->unkAC);
    else
        sub_41DC0(x, y, text, colour);
    if (item->flags & 0x4000000)
        textSetScale(1.0f, 1.0f, 1.0f);
    dword_7E7260 = 0;
}

/* the thumb of the scroll bar */
static void sub_72740(Rect *r, unsigned int top, unsigned int bottom)
{
    int texture = texGetId(1011);
    int width = TEX_WIDTH(texture);
    int height = TEX_HEIGHT(texture);
    sub_1ED50(texture);
    bottom = SWAP_COLOUR(bottom);
    top = SWAP_COLOUR(top);
    sub_1F7B0(r->x0, r->y0, r->x1, r->y1, 0.0f, 0, 0, width, height, top, top, bottom, bottom);
}

/* the scroll bar of a menu: its colours go from one at the top to another below, brighter where the cursor is */
void sub_727F0(Menu *menu)
{
    int blank = texGetId(0);
    float alpha = menu->alpha;
    float scale = 1.0f / menu->height;
    float first = menu->scrollNow * scale;
    float last = (menu->unk70 - menu->unk6C + menu->scrollNow) * scale;
    unsigned int top = !menu->style->unk70 ? menu->colours[24] : menu->colours[25];
    unsigned int bottom = !menu->style->unk70 ? menu->colours[26] : menu->colours[27];
    unsigned int thumbTop, thumbBottom;
    int texture, width, height;
    Rect all, track, thumb, up, down;

    top = colourScaleAlpha(top, alpha);
    bottom = colourScaleAlpha(bottom, alpha);
    thumbTop = sub_154D50(top, bottom, 1.0f - first);
    thumbBottom = sub_154D50(top, bottom, 1.0f - last);
    if (menu->item == -2 || menu->unk190[1] == -2) {
        thumbTop = sub_154E90(thumbTop, F32(menu->colours, 0x80));
        thumbBottom = sub_154E90(thumbBottom, F32(menu->colours, 0x80));
    }
    sub_71400(menu, &all, &track, &thumb, &up, &down);
    sub_1A010((int)all.x0, (int)all.y0, (int)all.x1, (int)all.y1);
    sub_19D70(1);
    sub_1ED50(blank);
    if (menu->item == -3 || menu->item == -4) {
        top = sub_154E90(top, F32(menu->colours, 0x80));
        bottom = sub_154E90(bottom, F32(menu->colours, 0x80));
    }
    texture = texGetId(1008);
    width = TEX_WIDTH(texture);
    height = TEX_HEIGHT(texture);
    sub_1ED50(texture);
    bottom = SWAP_COLOUR(bottom);
    top = SWAP_COLOUR(top);
    sub_1F7B0(all.x0, (up.y1 - all.y0) * 0.5f + all.y0, all.x1, (all.y1 - down.y0) * 0.5f + down.y0, 0.0f, 0, 0, width, height, top, top, bottom,
              bottom);
    texture = texGetId(1009);
    width = TEX_WIDTH(texture);
    height = TEX_HEIGHT(texture);
    sub_1ED50(texture);
    sub_1F7B0(up.x0, up.y0, up.x1 + 1.0f, up.y1, 0.0f, 0, 0, width, height, top, top, top, top);
    texture = texGetId(1010);
    width = TEX_WIDTH(texture);
    height = TEX_HEIGHT(texture);
    sub_1ED50(texture);
    sub_1F7B0(down.x0, down.y0, down.x1 + 1.0f, down.y1, 0.0f, 0, 0, width, height, bottom, bottom, bottom, bottom);
    sub_72740(&thumb, thumbTop, thumbBottom);
}

#define EDGE(alpha, colour) (((alpha) & 0xFF) | (colour))


/* behind an item: a colour that brightens and darkens. With flag 0x400 or 0x800 of the menu it reaches to the left or the right edge of the screen, with
   lines round it, and the options have a darker part of their own */
/* NONMATCHING: the height of the picture is multiplied by 16 and stored earlier than in the original, and one scratch register differs: 12 of 415 instructions, 6 without registers
   and places, 1 byte shorter. pulse gets the alpha of the menu in each arm: the original multiplies between the test and its jump (0x72C1D) and stores it in the first arm only (0x72C48). Differential test INCOMPLETE with seeds 1, 77 and 5303 (nothing executed); on made-up valid records 1,000 runs the same, all of the code (evidence, not a verdict) */
void sub_72B70(Menu *menu, MenuItem *item, Rect *r)
{
    float time = (1.0f / dword_4E8CEC) * dword_7497A8;
    int blank = texGetId(0);
    int width = TEX_WIDTH(blank);
    int height = TEX_HEIGHT(blank);
    float pulse = (sineOf(time * 6.2831855f) + 1.0f) * 0.15f + 0.5f;

    if (menu->flags & 0xC00) {
        unsigned int back = menu->colours[29], above = menu->colours[30], below = menu->colours[31];
        float x0, x1, from, to;
        int left, right, clipLeft, clipTop, clipRight, clipBottom;

        pulse *= menu->alpha;
        if (menu->flags & 0x400) {
            x0 = 0.0f;
            x1 = menu->unk214 * dword_7BA038 + dword_7BA180;
            from = x1;
            to = r->x1;
            left = 127;
            right = 0;
        } else {
            x0 = menu->unk214 * dword_7BA038 + dword_7BA180;
            x1 = (float)dword_7E71C8->x1;
            from = r->x0;
            to = x0;
            left = 0;
            right = 127;
        }
        sub_19FC0(&clipLeft, &clipTop, &clipRight, &clipBottom);
        sub_1A010((int)((item->flags & 0x40000) ? x0 : clipLeft), clipTop, (int)((item->flags & 0x80000) ? x1 : clipRight), clipBottom);
        sub_72510((float *)menu, (int)(pulse * menu->alpha * 127.0f));
        sub_19D70(8);
        back = SWAP_COLOUR(back);
        sub_1F7B0(x0, r->y0, x1, r->y1 - 1.0f, 0.0f, 0, 0, width, height, back, back, back, back);
        sub_19D70(6);
        if (!item->numOptions || (menu->flags & 0x400))
            sub_1B090((int)x0, (int)r->y0, (int)x0, (int)r->y1, above);
        if (!item->numOptions || (menu->flags & 0x800))
            sub_1B090((int)x1, (int)r->y0, (int)x1, (int)r->y1, below);
        sub_822E0(x0, r->y0, x1, r->y0 + 1.0f, SWAP_COLOUR(above));
        sub_822E0(x0, r->y1 - 2.0f, x1, r->y1, SWAP_COLOUR(below));
        if (item->numOptions > 0) {
            unsigned int leftBack = EDGE(left, 0x28282D00), rightBack = EDGE(right, 0x28282D00);
            unsigned int leftTop = EDGE(left, 0x41414100), rightTop = EDGE(right, 0x41414100);
            unsigned int leftBottom = EDGE(left, 0x14141400), rightBottom = EDGE(right, 0x14141400);
            sub_19D70(1);
            sub_1ED50(blank);
            rightBack = SWAP_COLOUR(rightBack);
            leftBack = SWAP_COLOUR(leftBack);
            sub_1F7B0(from, r->y0, to, r->y1 - 1.0f, 0.0f, 0, 0, width, height, leftBack, rightBack, leftBack, rightBack);
            sub_82340(from, r->y0, to, r->y0 + 1.0f, SWAP_COLOUR(leftTop), SWAP_COLOUR(rightTop));
            sub_82340(from, r->y1 - 2.0f, to, r->y1, SWAP_COLOUR(leftBottom), SWAP_COLOUR(rightBottom));
        }
    } else {
        int colour = menu->colours[29];

        pulse *= menu->alpha;
        sub_72510((float *)menu, (int)(pulse * menu->alpha * 127.0f));
        sub_19D70(8);
        sub_1EFB0((int)r->x0, (int)r->y0, (int)r->x1, (int)r->y1, colour);
    }
}

/* a rectangle of the menu, made larger by `more`, with round corners */
void sub_72340(float *box, int colour, int more)
{
    Menu *menu = (Menu *)box;
    int x0 = (int)(menu->unkCC - more);
    int y0 = (int)(menu->unkD0 - more);
    int x1 = (int)(menu->unkCC + (menu->unkD4 + more));
    int y1 = (int)((menu->unkD8 + menu->unkD0) + more);
    int left = (int)(x0 + menu->unkDC);
    int right = (int)(x1 - menu->unkDC);
    int top = (int)(y0 + menu->unkE0);
    int bottom = (int)(y1 - menu->unkE0);
    int texture = texGetId(284);
    int width = TEX_WIDTH(texture);
    int height = TEX_HEIGHT(texture);
    sub_1ED50(texture);
    sub_1EFB0(left, y0, right, y1, colour);
    sub_1EFB0(x0, top, left, bottom, colour);
    sub_1EFB0(right, top, x1, bottom, colour);
    sub_1F090(x0, y0, left, top, 0, 0, width, height, colour);
    sub_1F090(right, y0, x1, top, width, 0, 0, height, colour);
    sub_1F090(x0, bottom, left, y1, 0, height, width, 0, colour);
    sub_1F090(right, bottom, x1, y1, width, height, 0, 0, colour);
}

/* width of a text that is wrapped at this width, in units of the menu */
float sub_744A0(int font, char *text, float width)
{
    int old = textSetFont(font);
    float used = textWidth(textWrap(text, dword_7BA038 * width));
    textSetFont(old);
    return dword_7BA18C * used;
}

static __inline float larger(float a, float b)
{
    float result = b;

    if (a > b)
        result = a;
    return result;
}

/* its height, from the number of lines, at least one */
/* NONMATCHING: the original loads the 1 in front of the test for a text, 3 of 35 instructions; differential test: INCOMPLETE (instruction limit in 8 runs),
   215, 221 and 239 runs the same, none different, with seeds 1, 77 and 5303, all of the code executed */
float sub_744F0(int font, char *text, float width)
{
    int old = textSetFont(font);
    float height;

    height = (text ? larger(1.0f, sub_40F30(text, dword_7BA038 * width)) : 1.0f) * flt_7E7264;
    textSetFont(old);
    return dword_7BA030 * height;
}

/* fills a list of values, see sub_70C50 */
void sub_74BF0(int *list, int kind, int *values, int count)
{
    int i;
    list[61] = kind;
    list[0] = count;
    for (i = 0; i < count; i++)
        list[1 + i] = values[i];
    for (i = 0; i < list[0]; i++) {
        F32(list, 0xF8 + i * 4) = 0.0f;
        list[62 + i] = 0;
    }
}

/* puts a menu in the middle of the screen */
void sub_771D0(Menu *menu)
{
    sub_75400(menu);
    menu->unk60 = (100.0f - menu->width) * 0.5f;
    sub_75400(menu);
    menu->unk64 = sub_74580(menu);
}

/* closes everything that is open in a menu without a sound */
static __inline void menuCloseSilently(Menu *menu)
{
    if (menu->state == 5)
        return;
    menu->stateTime = 0.0f;
    if (menu->state == 1 || menu->state == 2)
        menu->stateTime = (1.0f - menu->unk1B8) * menu->style->closeTime;
    menu->unk190[1] = -1;
    menu->state = 5;
    menu->unk1B8 = 0.0f;
    if (menu->style->closeTime > 0.0f)
        menu->unk1B8 = 1.0f - menu->stateTime / menu->style->closeTime;
}

void sub_774E0(Menu *menu)
{
    Menu *child;
    if (!menu)
        return;
    for (child = menu->children; child; child = child->sibling) {
        menuCloseSilently(child);
        sub_774E0(child);
    }
}

/* the items that follow go into a part of the menu that scrolls: 1 of a height of its own, or of `lines` lines */
void sub_77F60(int kind, float height, int lines, int own, float above, float below)
{
    if (!S32(dword_7BB1E0, 0x38)) {
        menuFlushItem();
        S32(dword_7BB1E0, 0x38) = kind;
        F32(dword_7BB1E0, 0x3C) = height;
        S32(dword_7BB1E0, 0x40) = lines;
        S32(dword_7BB1E0, 0x44) = 0;
        dword_7BB1E8->unk6C = dword_7BB1E8->unk68;
        dword_7BB1E8->unkA0 = above;
        dword_7BB1E8->unkA4 = below;
        if (own) {
            dword_7BB1E8->unkA0 = dword_7BB1E8->style->unk68;
            dword_7BB1E8->unkA4 = dword_7BB1E8->style->unk6C;
            if (above > 0.0f)
                dword_7BB1E8->unkA0 = above;
            if (below > 0.0f)
                dword_7BB1E8->unkA4 = below;
        }
    }
}

/* the end of the part that scrolls */
/* NONMATCHING: 11 of 79 instructions: two xmm registers are exchanged (0 and the height of a line), and the original loads the number at 0x44 before it compares.
   The same in 1,000 own runs on made-up valid records: a check with scratch tools, no verdict; differential test: INCOMPLETE with seeds 1, 77 and 5303 (instruction limit) */
void sub_781A0(void)
{
    int kind;
    menuFlushItem();
    kind = S32(dword_7BB1E0, 0x38);
    if (!kind)
        return;
    if (F32(dword_7BB1E0, 0x3C) > 0.0f) {
        dword_7BB1E8->unk68 += kind == 1 ? MIN(dword_7BB1E8->height, F32(dword_7BB1E0, 0x3C)) : F32(dword_7BB1E0, 0x3C);
    } else {
        MenuItem *item;
        float line = 0.0f;
        for (item = dword_7BB1E8->items; item; item = item->next) {
            if (IS_TEXT(item)) {
                line = item->height;
                break;
            }
        }
        dword_7BB1E8->unk68 += kind == 1 ? MIN(dword_7BB1E8->height, S32(dword_7BB1E0, 0x40) * line) : S32(dword_7BB1E0, 0x40) * line;
        if ((dword_7BB1E8->flags & 0x4000) && S32(dword_7BB1E0, 0x44) <= S32(dword_7BB1E0, 0x40)) {
            dword_7BB1E8->unk68 += MAX(0.0f, dword_7BB1E8->style->unk30 * S32(dword_7BB1E0, 0x40));
        }
    }
    dword_7BB1E8->unk70 = dword_7BB1E8->unk68;
    S32(dword_7BB1E0, 0x38) = 0;
}

/* puts a message box in the middle; with style flag 0x400 a little higher, but not above 7.5 */
void sub_785F0(Menu *menu)
{
    if (sub_80430((int)menu) & 0x400) {
        float y = 38.75f - menu->unk68 * 0.5f;
        if (y < 7.5f)
            y = 7.5f;
        sub_75400(menu);
        menu->unk60 = (100.0f - menu->width) * 0.5f;
        sub_75400(menu);
        menu->unk64 = y;
    } else {
        sub_771D0(menu);
    }
}

/* the item keeps to the margins of the menu */
static __inline void menuItemInset(MenuItem *item)
{
    item->unk64 += dword_7BB1E8->marginLeft;
    item->width -= dword_7BB1E8->marginRight + dword_7BB1E8->marginLeft;
}

/* an item that a function draws */
MenuItem *sub_793E0(int inset, float height, void *draw)
{
    MenuItem *item;
    menuFlushItem();
    item = (MenuItem *)sub_78FF0(8, 0.0f, height, 4);
    item->unk50[0] = (int)draw;
    if (inset)
        menuItemInset(item);
    return item;
}


/* begins a group of items with a frame and a title round it */
MenuItem *sub_79460(char *text, int id, int flags, int inset, int draw)
{
    MenuItem *item, *group;
    Menu *menu;
    float left, right, height;
    menuFlushItem();
    item = (MenuItem *)sub_78FF0(5, 0.0f, 0.0f, flags | 4);
    item->text = text;
    item->id = id;
    item->unk50[0] = draw;
    if (inset)
        menuItemInset(item);
    dword_7BB1D4 = item;
    menuFlushItem();
    left = (F32(dword_7BB1E0, 0x30) + F32(dword_7BB1E8->unk24[0], 0));
    right = (F32(dword_7BB1E0, 0x34) - F32(dword_7BB1E8->unk24[0], 8));
    sub_71B60(1, left, right);
    menu = dword_7BB1E8;
    height = F32(menu->unk24[0], 4);
    group = dword_7BB1D4;
    if (group->flags & 0x40)
        menu->height = (menu->height + height);
    else
        menu->unk68 = (menu->unk68 + height);
    group->height = height + group->height;
    return item;
}

/* the same with one line that can be chosen */
MenuItem *sub_79DE0(char *text, int id, int flags, void *callback, void *draw)
{
    sub_79460(text, -1, flags, (int)callback, (int)draw);
    menuFlushItem();
    return sub_792B0(0, id, flags, 0.0f, 0.0f, 0, 0);
}

/* back to the menu before, with the scroll place or the item it had */
int sub_79C00(Menu *menu)
{
    int *back = (int *)dword_7BA260[dword_7BA9E0].unk04;
    int item = -1;
    int kind = 0;
    void *def = 0;
    float scroll = 0.0f;
    Menu *page;

    if (dword_79094C == 101 && !(menu->flags & 0x1000000)) {
        dword_7BA9E0 = 0;
        back = (int *)dword_7BA260[0].unk04;
    }
    if (menu && back[0]) {
        kind = back[61];
        back[0]--;
        def = (void *)back[1 + back[0]];
        switch (kind) {
        case 0:
            item = back[62 + back[0]];
            break;
        case 1:
            scroll = F32(back, 0xF8 + back[0] * 4);
            break;
        }
    }
    page = sub_79860(menu, def, item);
    if (kind == 1) {
        menuScrollTo(page, scroll);
        page->scrollNow = page->scroll;
        page->unkC0 = page->scrollNow * dword_7BA188;
    }
    padConsume(dword_7BA9E0, 288);
    return (int)page;
}

/* the options of an item: how they are shown, their flags and their height */
void sub_7D390(MenuItem *item, int kind, int flags, float height)
{
    int all = S32(dword_7BB1E0, 0x28);
    if (flags & 0x1C000)
        all &= ~0x1C000;
    if (flags & 0x300)
        all &= ~0x300;
    all |= flags;
    item->unkB4 = kind;
    item->flagsB8 = all;
    if (item->flagsB8 & 0x100)
        item->unkBC = dword_7BB1E8->style->unk58;
    else if (item->flagsB8 & 0x200)
        item->unkBC = dword_7BB1E8->style->unk50;
    else
        item->unkBC = dword_7BB1E8->style->unk54;
    if (kind == 3) {
        item->flags |= 4;
    } else if (S32(dword_7BB1E0, 0x4C) == 2) {
        height += F32(dword_7BB1E0, 0x54);
    } else if (S32(dword_7BB1E0, 0x4C) == 1) {
        item->flagsB8 |= 0x400;
        height += F32(dword_7BB1E0, 0x54);
    }
    item->optionHeight = height;
    sub_7B3D0(item);
}

/* a field for text in the item just added */
void sub_7D560(int flags, int height, char *buffer, int size, float width, int a, int b)
{
    sub_7D390(dword_7BB1D8, 5, flags, *(float *)&height);
    dword_7BB1D8->setting = (int *)buffer;
    dword_7BB1D8->unk98 = size;
    dword_7BB1D8->unkA4 = width;
    dword_7BB1D8->unk8C[2] = b;
    dword_7BB1D8->unkA8 = a;
    dword_7BB1D8->flags |= 0x100000;
}

/* an option that is shown as a line of its own below the item(?) */
void sub_7D6D0(MenuOption *option)
{
    MenuItem *owner = dword_7BB1D8;
    if (owner->unkB4 == 3) {
        MenuItem *item;
        float height = sub_744F0(owner->unkBC, (char *)option->unk04, owner->scale);
        int kind = S32(dword_7BB1E0, 0x48);
        int extra = (int)F32(dword_7BB1E0, 0x50);
        sub_71B10(0, 0.0f, 1, 0);
        if (owner->row->flags & 0x400)
            item = sub_79DB0((char *)option->unk04, -1, 0x4000, height, sub_7D2B0, sub_7BCD0);
        else
            item = sub_79DB0((char *)option->unk04, -1, 0, height, sub_7D2B0, sub_7BCD0);
        item->unk8C[0] = (int)owner;
        textSetFont(item->font);
        item->margin = flt_7E7264 * dword_7BA030 - 1.0f + 1.0f;
        item->unkD0 = ((MenuItem *)item->unk8C[0])->numOptions - 1;
        sub_71B10(kind, (float)extra, 1, 0);
        dword_7BB1D8 = owner;
    }
}

static __inline int menuFade(int colour, float alpha) { return colourScaleAlpha(colour, alpha); }

/* the colours of the text of an item and of its shadow: of one that is off, of the highlighted one, which brightens and darkens, and of all others */
void sub_75F60(Menu *menu, MenuItem *item, int *colour, int *shadow)
{
    int dim = !(menu->flags & 0x30) && !sub_747C0(menu);
    float alpha = menu->alpha;
    int first, second;

    if (!dim && (item->flags & 1)) {
        int kind = 3;
        if (sub_74760(item->row) && item->row->list == item)
            kind = 4;
        first = menuFade(((int *)item->unk8C[1])[kind * 2], alpha);
        second = menuFade(((int *)item->unk8C[1])[kind * 2 + 1], alpha);
    } else if (item && sub_74760(item->row) && item->row->list == item) {
        float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
        float pulse = (sineOf(seconds * 6.2831855f) + 1.0f) * 0.3f + 0.4f;
        first = menuFade(((int *)item->unk8C[1])[2], alpha * pulse);
        second = menuFade(((int *)item->unk8C[1])[3], alpha * pulse);
    } else if (!dim && !(item->flags & 8)) {
        first = menuFade(((int *)item->unk8C[1])[0], alpha);
        second = menuFade(((int *)item->unk8C[1])[1], alpha);
    } else {
        first = menuFade(((int *)item->unk8C[1])[0], alpha);
        second = menuFade(((int *)item->unk8C[1])[1], alpha);
        first = sub_154C50(first, 0, 0.5f);
        second = sub_154C50(second, 0, 0.5f);
    }
    if (colour)
        *colour = first;
    if (shadow)
        *shadow = second;
}

/* the line of buttons at the bottom of the screen, two lines if they do not fit */
void sub_765A0(Menu *menu)
{
    int left = (int)(dword_7E71C8->width * 0.078f);
    int x = left, lines = 1, i, y, width;
    float top, share;
    int line[4], place[4];
    char text[4][255];

    textSetFont(21);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    for (i = 0; i < 4; i++) {
        if (menu->button[i].button != -1) {
            sub_40370(text[i], menu->button[i].text, menu->button[i].button);
            width = (unsigned int)textWidth(text[i]);
            if (x + width > dword_4E8CF0 - 10) {
                lines++;
                x = left;
            }
            place[i] = x;
            line[i] = lines - 1;
            x += width + 20;
        }
    }
    share = lines > 1 ? 0.16f : 0.12f;
    y = (int)(dword_7E71C8->height * (1.0f - share));
    sub_19D70(1);
    sub_1ED50(texGetId(0));
    top = (float)y;
    sub_1B7B0((float)dword_7E71C8->x0, top, (float)dword_7E71C8->x1, (float)dword_7E71C8->y1, 0, 0, 64, 64, 0x7F);
    sub_1B090(dword_7E71C8->x0, (int)(top + 3.0f), dword_7E71C8->x1, (int)(top + 3.0f), 0x7F7F7F7F);
    sub_19D70(1);
    sub_19650(0);
    for (i = 0; i < 4; i++) {
        if (menu->button[i].button != -1 && menu->button[i].unk08 != 2) {
            unsigned int colour;
            y = (int)((line[i] * 0.07f + 0.024f) * dword_7E71C8->height + top);
            if (sub_76510(menu, i))
                colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
            else
                colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x28282800;
            sub_41DC0((float)place[i], (float)y, text[i], colour);
        }
    }
}

/* draws what stands outside of the menus: the line of buttons and what the player's own function draws. pass as in sub_76810 */
void sub_78780(Menu *menu, int pass)
{
    Menu *child;
    void (*draw)();

    dword_7BA9E0 = menu->player;
    child = menu->children;
    dword_6F73E8 = pass;
    for (; child; child = child->sibling)
        sub_78780(child, pass);
    if ((pass != 1 && pass != 2) || (pass == 1 && (menu->flags & 0xC00)) || (pass == 2 && !(menu->flags & 0xC00))) {
        sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
        draw = (void (*)())menu->unk08[3];
        if (draw)
            draw(menu);
        if ((sub_80430((int)menu) & 0x100) || (menu->button[0].button != -1 && (menu->flags & 2) && (menu->flags2 & 1))) {
            int one = dword_756F0C;
            int show = 0;
            if ((sub_80430((int)menu) & 0x80) || one)
                show = menuGetFocused(dword_7BA260[dword_7BA9E0].root) == menu;
            else if (menuPageIsFocused(menu) || (menu->flags & 0x200000))
                show = 1;
            if (!(menu->flags & 0x4000000) && show) {
                draw = (void (*)())menu->unk168;
                if (draw)
                    draw(menu);
                else
                    sub_765A0(menu);
            }
        }
    }
    if (dword_7BA260[menu->player].unk10[0] && !(menu->flags & 0x40000) && sub_74760(menu)) {
        draw = dword_7BA260[dword_7BA9E0].unkF4;
        if (draw) {
            for (child = menu->parent; child; child = child->parent) {
                if (!dword_7BA260[child->player].unk10[0] || (child->flags & 0x40000))
                    break;
            }
            if (!child)
                draw();
        }
    }
    dword_7BA9E0 = menu->player;
}

extern int dword_6F73E0;                                    /* the highlighted one of the five */
extern unsigned char byte_7BA034;                           /* brightness that goes up and down(?) */
extern char *off_4D8D38[5], *off_4D8D4C[5];                 /* legal texts and names of the languages */
extern int dword_4D8D60[5];                                 /* their flags */
void sub_1B52B0(GameSetup *setup);

/* one tick of the first screens: 1 the choice of a language, 0 and 2 wait for the text of the publisher, 3 plays the films (the publisher's by language,
   always the English one outside the region RESTOFWORLD, dword_74CF60; then "frd"), 5 is ready */
void sub_70410(void)
{
    sub_45B30(100.0f);
    sub_1553E0(60, 250, 392, 15);
    loadProgressSet(0);
    if (g_language != -1)
        sub_3DD20();
    if (dword_6F73D8 == 1) {
        int buttons = padGetButtons(3);
        buttons |= padGetButtons(2);
        buttons |= padGetButtons(1);
        buttons |= padGetButtons(0);
        if (buttons & 4) {
            dword_6F73DC = 0;
            if (dword_6F73E0 > 0)
                dword_6F73E0--;
            else
                dword_6F73E0 = 4;
        } else if (buttons & 8) {
            dword_6F73DC = 0;
            if (dword_6F73E0 < 4)
                dword_6F73E0++;
            else
                dword_6F73E0 = 0;
        } else if (buttons & 0x280) {
            dword_6F73DC = 0;
            g_language = dword_6F73E0;
            sub_3DD20();
            dword_6F73D8 = 3;
        } else {
            dword_6F73DC++;
            if (dword_6F73DC > dword_4E8CEC * 15) {
                dword_6F73DC = 0;
                dword_6F73D8 = 3;
            }
        }
        padUpdateMapping();
    } else if (dword_6F73D8 == 2) {
        dword_6F73DC++;
        if (dword_6F73DC > dword_4E8CEC * 3) {
            dword_6F73DC = 0;
            dword_6F73D8 = 3;
        }
        return;
    } else if (dword_6F73D8 == 0) {
    } else if (dword_6F73D8 == 3) {
        if (!dword_74CF60) {
            switch (g_language) {
            case 1:
                sub_30280("eag_f", 0);
                break;
            case 3:
                sub_30280("eag_i", 0);
                break;
            case 4:
                sub_30280("eag_s", 0);
                break;
            case 2:
                sub_30280("eag_e", 0);
                break;
            default:
                sub_30280("eag_e", 0);
                break;
            }
            sub_30280("frd", 0);
            dword_6F73D8 = 5;
        } else {
            sub_30280("eag_e", 0);
            sub_30280("frd", 0);
            dword_6F73D8 = 5;
        }
    }
    if (dword_6F73D8 == 5) {
        dword_6F73DC++;
        if (dword_6F73DC == 10) {
            GameSetup setup;
            int i;
            sub_1B52B0(&setup);
            for (i = 0; i < setup.unk00; i++)
                setup.chr[i] = sub_64DD0(i, setup.stage);
            sub_658D0(&setup);
        }
    }
}

#define PULSE ((byte_7BA034 << 15) | 0x8080)

/* draws them: the names and flags of the languages, or the legal text(s) of the publisher */
void sub_70720(void)
{
    sub_55D80(&dword_7B0CC0->camera);
    sub_56080();
    sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, 0x7F);
    if (dword_6F73D8 == 1) {
        int font = textSetFont(11);
        int lineHeight = (int)flt_7E7264;
        int gap = (int)(dword_7E71C8->height * 0.05f);
        int start = dword_7E71C8->cy - (lineHeight * 5 + gap * 4) / 2;
        unsigned int colour, shadow;
        unsigned char dark;
        int i;

        sub_70660();
        sub_19D70(1);
        sub_81480();
        colour = (byte_7BA034 << 24) | 0x787880;
        dark = (byte_7BA034 + 40) >> 1;
        shadow = (dark << 8) | 0x80;
        for (i = 0; i < 5; i++) {
            int x = (int)(dword_7E71C8->width * 0.425f);
            int textX = (int)((float)x - textWidth(off_4D8D4C[i]) * 0.5f);
            int textY = start + i * (gap + lineHeight);
            int texture = texGetId(dword_4D8D60[i]);
            int width = TEX_WIDTH(texture);
            int height = TEX_HEIGHT(texture);
            int left = (int)(dword_7E71C8->width * 0.63f);
            int top = textY - 5;
            int right = (int)(dword_7E71C8->width * 0.75f);
            int bottom = (int)(dword_7E71C8->height * 0.09f + top);
            if (i == dword_6F73E0) {
                sub_81E40(x, textY + 20, x - 128, textY, PULSE, 128, 0);
                sub_81E40(x, textY + 20, x - 128, textY + 40, PULSE, 128, 0);
                sub_81E40(x, textY + 20, x + 128, textY, PULSE, 128, 0);
                sub_81E40(x, textY + 20, x + 128, textY + 40, PULSE, 128, 0);
                sub_41E30((float)textX, (float)textY, off_4D8D4C[i], colour, shadow);
            } else {
                sub_42490(&textX, &textY, off_4D8D4C[i], 0x50505080);
            }
            sub_1ED50(texture);
            sub_1F090(left, top, right, bottom, 0, 0, width, height, 0x7F7F7F7F);
        }
        textSetFont(font);
    } else if (dword_6F73D8 == 0) {
        if (dword_6F73DC > dword_4E8CEC) {
            int count = (!dword_74CF60 && dword_6F73E4) ? 5 : 1;
            int height = 0;
            float width = dword_4E8CF0 * 0.9f;
            int i, y;
            char *text;

            textSetFont(18);
            sub_70660();
            dword_7E7260 = 1;
            for (i = 0; i < count; i++) {
                if (i == 0 && dword_74CF60)
                    text = sub_3D7B0(6632);
                else if (i == 0 && !dword_6F73E4)
                    text = off_4D8D38[g_language];
                else
                    text = off_4D8D38[i];
                height = (int)(height + textHeight(textWrap(text, width)));
                if (i != count - 1)
                    height = (int)(dword_7E71C8->height * 0.05f + height);
            }
            y = (dword_4E8CF4 - height) / 2;
            for (i = 0; i < count; i++) {
                float top;
                if (i == 0 && dword_74CF60)
                    text = sub_3D7B0(6632);
                else if (i == 0 && !dword_6F73E4)
                    text = off_4D8D38[g_language];
                else
                    text = off_4D8D38[i];
                text = textWrap(text, width);
                top = (float)y;
                sub_41DC0((float)(dword_4E8CF0 / 2), top, text, 0x7F7F7F7F);
                y = (int)(textHeight(text) + top);
                y = (int)(dword_7E71C8->height * 0.05f + y);
            }
            dword_7E7260 = 0;
        }
    }
}

extern int dword_6FEBB0[13];

/* sub_71050, written out where it is used below */
static __forceinline void menuPlaceCursor(MenuPlayer *player)
{
    player->cursorX = player->menuX * dword_7BA038 + dword_7BA180;
    player->cursorY = player->menuY * dword_7BA188 + dword_7BA184;
    if (player->limits.x0 > player->cursorX) {
        player->unk00 |= 2;
        player->cursorX = player->limits.x0;
        player->menuX = (player->cursorX - dword_7BA180) * dword_7BA18C;
    }
    if (player->cursorX > player->limits.x1) {
        player->unk00 |= 2;
        player->cursorX = player->limits.x1;
        player->menuX = (player->cursorX - dword_7BA180) * dword_7BA18C;
    }
    if (player->limits.y0 > player->cursorY) {
        player->unk00 |= 2;
        player->cursorY = player->limits.y0;
        player->menuY = (player->cursorY - dword_7BA184) * dword_7BA030;
    }
    if (player->cursorY > player->limits.y1) {
        player->unk00 |= 2;
        player->cursorY = player->limits.y1;
        player->menuY = (player->cursorY - dword_7BA184) * dword_7BA030;
    }
}

/* the players' cursors in the middle of the screen, nothing drawn into a picture */
void sub_74C50(void)
{
    Rect view;
    int i;

    view.x0 = 0.0f;
    view.y0 = 0.0f;
    view.x1 = ((float)dword_4E8CF0);
    view.y1 = ((float)dword_4E8CF4);

    for (i = 0; i < 4; i++) {
        dword_7BA260[i].unkF8 = 0;
        dword_7BA260[i].unkFC = 0;
        dword_7BA260[i].colourA[0] = 0.0f;
        dword_7BA260[i].colourA[1] = 0.0f;
        dword_7BA260[i].colourA[2] = (float)dword_4E8CF0;
        dword_7BA260[i].colourA[3] = (float)dword_4E8CF4;
        dword_7BA260[i].colourB[0] = dword_7BA260[i].colourA[0];
        dword_7BA260[i].colourB[1] = dword_7BA260[i].colourA[1];
        dword_7BA260[i].colourB[2] = dword_7BA260[i].colourA[2];
        dword_7BA260[i].colourB[3] = dword_7BA260[i].colourA[3];
        dword_7BA9E0 = i;
        screenSetRect(dword_7BA260[dword_7BA9E0].colourB[0], dword_7BA260[dword_7BA9E0].colourB[1], dword_7BA260[dword_7BA9E0].colourB[2], dword_7BA260[dword_7BA9E0].colourB[3]);
        dword_7BA260[dword_7BA9E0].unkE4[1] = 100.0f;
        dword_7BA260[dword_7BA9E0].menuX = 50.0f;
        dword_7BA260[dword_7BA9E0].menuY = 50.0f;
        dword_7BA260[dword_7BA9E0].limits.x0 = view.x0;
        dword_7BA260[dword_7BA9E0].limits.y0 = view.y0;
        dword_7BA260[dword_7BA9E0].limits.x1 = view.x1;
        dword_7BA260[dword_7BA9E0].limits.y1 = view.y1;
        menuPlaceCursor(&dword_7BA260[dword_7BA9E0]);
    }
    dword_7BA9E0 = 0;
    screenSetRect(dword_7BA260[0].colourB[0], dword_7BA260[0].colourB[1], dword_7BA260[0].colourB[2], dword_7BA260[0].colourB[3]);
}

/* everything of the menus as at the start */
void sub_74F70(void)
{
    int i;

    dword_4D8D74 = -1;
    dword_7018B0 = 0;
    dword_6F73EC = -1;
    memset(unk_6FEBE8, 0, sizeof(unk_6FEBE8));
    dword_7BB1D8 = 0;
    dword_7BA248 = 0;
    dword_7BB200 = 0;
    dword_7BB1E4 = 0;
    i = 0;
    memset(dword_7BB1DC, 0, dword_6FE920 * sizeof(MenuItem));
    memset(unk_6F73F0, 0, sizeof(unk_6F73F0));
    memset(dword_7BA260, 0, sizeof(dword_7BA260));
    dword_7BB1E0 = 0;
    dword_7BB1E8 = 0;
    dword_7BB1D4 = 0;
    memset(dword_7BB1F0, -1, sizeof(dword_7BB1F0));
    do {
        dword_7BA9E0 = i;
        i++;
    } while (i < 4);
    sub_74C50();
    dword_6FEBB0[0] = 4;
    dword_6FEBB0[1] = 8;
    dword_6FEBB0[2] = 1;
    dword_6FEBB0[3] = 2;
    dword_6FEBB0[4] = dword_4C8478[0].mask;
    dword_6FEBB0[5] = dword_4C8478[1].mask;
    dword_6FEBB0[6] = dword_4C8478[2].mask;
    dword_6FEBB0[8] = 0x200;
    dword_6FEBB0[7] = dword_4C8478[3].mask;
    dword_6FEBB0[9] = 0x4000;
    dword_6FEBB0[10] = 0x8000;
    dword_6FEBB0[11] = 0x800;
    dword_6FEBB0[12] = 0x400;
    if (dword_6FEBA8 & 2) {
        for (i = 4; i >= 0; i--)
            dword_701898[i] = -1;
        dword_6FEBAC = dword_4E0D6C;
    }
}
