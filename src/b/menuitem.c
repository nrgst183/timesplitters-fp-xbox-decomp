/* 0x07B360-0x07D7CF: items of the menus by kind. A file of its own: with these functions in menu.c the compiler knows which registers they leave
   alone, and sub_78980 there and sub_7B4B0 here no longer match.
   0x7D390, 0x7D560 and 0x7D6D0 stand here for their addresses: 0x7F8B0 calls 0x7BB90 at 0x7F9AF with values in eax and esi, so the two were compiled together, and
   these lie between them (what is compiled together is taken to lie in one piece) */
#include <math.h>
#include <string.h>
#include "types.h"
#include "menu.h"
#include "menuitem.h"
#include "draw.h"
#include "text.h"
#include "game.h"
#include "maths.h"
#include "random.h"
#include "sound.h"
#include "texture.h"
#include "uicalls.h"
#include "system.h"
#include "menucalls.h"

typedef struct ItemKind { void *draw; int (*test)(MenuItem *item); } ItemKind;       /* by MenuItem.unkB4 */
extern ItemKind dword_4D8D88[];

void sub_7B340(MenuItem *item) { item->flags2 |= 8; }
int sub_7B350(MenuItem *item) { return item->flags2 & 8; }

/* can an item be used: its kind has a function, and all the more its test succeeds */
int sub_7B360(MenuItem *item, int test)
{
    ItemKind *kind = &dword_4D8D88[item->unkB4];
    if (test) {
        if (kind->draw && kind->test && kind->test(item))
            return 1;
        return 0;
    }
    return kind->draw != 0;
}

int sub_7B3B0(MenuItem *item) { return (int)dword_4D8D88[item->unkB4].draw; }

/* side at which the options of an item stand, as sub_71650 for the item */
void sub_7B3D0(MenuItem *item)
{
    item->kind = dword_7BB1E8->style->unk08;
    if (item->flags & 0x20000)
        item->flagsB8 |= 0x20000;
    if (item->flagsB8 & 0x4000)
        item->kind = 0;
    else if (item->flagsB8 & 0x8000)
        item->kind = 1;
    else if (item->flagsB8 & 0x10000)
        item->kind = 2;
    item->flagsB8 &= ~0x1C000;
    item->optionMargin = dword_7BB1E8->marginLeft;
    if (item->kind == 1)
        item->optionMargin = item->width - dword_7BB1E8->marginRight;
}

float sub_7B4B0(MenuItem *item)
{
    if ((menuGetOption(item, 0) && menuGetOption(item, 0)->unk04) || (menuGetOption(item, 1) && menuGetOption(item, 1)->unk04)) {
        float width = sub_744F0(item->unkBC, 0, item->scale);
        return width + 5.0f;
    }
    return 5.0f;
}

/* the answer is not used */
void sub_7BD10(Menu *menu, Menu *page)
{
    if (page == (Menu *)menu->unk19C[0])
        menuGetFocused(dword_7BA260[dword_7BA9E0].root);
}

float sub_7B480(void *p) { return sub_744F0(S32(p, 188), PTR(p, 72), F32(p, 68)) + 1.0f; }

void sub_7CDE0(void *p)
{
    void (*callback)(int);
    sub_78D80(p);
    callback = (void (*)(int))PTR(p, 464);
    if (callback)
        callback(S32(p, 44));
}

void sub_7D2B0(void *p) { sub_75430((MenuItem *)PTR(PTR(p, 408), 140), S32(PTR(p, 408), 208)); }

void sub_7D4A0(int a, float b)
{
    sub_7D390(dword_7BB1D8, 2, a, b);
    dword_7BB1D8->flags |= 0x100800;
}

void sub_7BD40(void *p)
{
    Menu *page;
    MenuItem *item;
    if ((S32(p, 396) == -1 || S32(p, 396) > -1) && S32(p, 404) == -1) {
        page = (Menu *)PTR(p, 44);
        item = (MenuItem *)PTR(page, 412);
        S32(page, 412) = 0;
        if (S32(p, 396) > -1)
            sub_75430(item, S32(p, 396));
        sub_78D80(p);
    }
}

/* what is typed on the keyboard screens, one for each player, and how much fits */
extern struct { char unk00[256]; } unk_7018B8[4];
extern int dword_7BA240;
extern float dword_7BA244;                                  /* width it may have, 0 = any: a guess */
extern MenuDef off_4D8D78[1], off_4D94D4[1];
extern char *off_4D8DD0[41], *off_4D8EA0[41], *off_4D8F70[41], *unk_4D9040[41], *unk_4D9110[41], *off_4D91E0[29], *off_4D9278[29], *off_4D9310[29], *off_4D93A8[29], *off_4D9440[29];  /* four rows of 10 or 7; the last is 0, its item, 40 or 28, is the space */
void  sub_722B0(Menu *menu, MenuItem *item), sub_7C6D0(Menu *menu, MenuItem *item, Rect *r), sub_7CE10(Menu *menu, MenuItem *item, Rect *r), sub_7DB20(Menu *menu), sub_7DA20(), sub_7DD10(Menu *menu, float height);
float *sub_79640(float height);

/* place of the options of an item in the menu, in percent of the screen */
void sub_7B520(MenuItem *item, Rect *r)
{
    Menu *menu = item->row;
    float x = (menu->unkA8 - dword_7BA180) * dword_7BA18C + item->optionX;
    float y;
    r->x0 = x;
    r->x1 = item->optionWidth + x;
    if (item->kind == 6 || item->kind == 7) {
        if (menu->flags & 0x800) {
            r->x1 = menu->unk214 - 2.0f;
            r->x0 = 10.0f;
        } else if (menu->flags & 0x400) {
            r->x0 = menu->unk214 + 2.0f;
            r->x1 = 90.0f;
        }
    }
    y = item->optionY + item->row->unk80;
    if (item->flags & 0x40)
        y = item->row->unk6C - item->row->scrollNow + y;
    r->y0 = y;
    r->y1 = item->optionHeight + y;
}

/* the four texts to begin with */
void sub_7D030(char *a, char *b, char *c, char *d)
{
    strcpy(unk_7018B8[0].unk00, a);
    strcpy(unk_7018B8[1].unk00, b);
    strcpy(unk_7018B8[2].unk00, c);
    strcpy(unk_7018B8[3].unk00, d);
}

/* opens the keyboard for a text of at most `max` characters; flags as in 0x228 of the menu: 2 and 4 capitals, 0x80 numbers(?) */
Menu *sub_7D090(Menu *parent, char *text, int max, float width, int *value, int flags, void *done, void *cancel)
{
    Menu *menu;
    dword_7BA240 = 255;
    if (max <= 255)
        dword_7BA240 = max;
    dword_7BA244 = width;
    menu = sub_78E50(parent, off_4D8D78, 2);
    sub_773B0(parent, menu);
    menu->unk220[2] = flags;
    menu->unk220[1] = (int)text;
    menu->unk220[0] = (int)unk_7018B8[parent->player].unk00;
    strncpy((char *)menu->unk220[0], text, 255);
    ((char *)menu->unk220[0])[255] = 0;
    menu->unk220[3] = sub_40650((char *)menu->unk220[0]);
    if (max > 255)
        max = 255;
    menu->unk220[4] = max;
    menu->textRoom = width;
    menu->unk220[5] = (int)value;
    menu->unk1CC[0] = (int)done;
    menu->unk1CC[1] = (int)cancel;
    if (value && *value)
        menu->unk220[2] |= 0x10;
    if (dword_7BB1E0 && S32(dword_7BB1E0, 4)) {
        menu->unk220[2] = (menu->unk220[2] ^ 2) & ~8;
        sub_746D0(menu);
    }
    return menu;
}

/* the item just added gets options of its own way of drawing, without a text for them */
void sub_7D4F0(int flags, float height)
{
    sub_7D390(dword_7BB1D8, 4, flags, height);
    textSetFont(dword_7BB1D8->font);
    if (dword_7BB1D8->text)
        dword_7BB1D8->scale -= flt_7E7264 * dword_7BA030 - 1.0f;
    menuAddOption(0);
    menuAddOption(0);
}

/* a number between two limits, in steps */
void sub_7D5E0(int flags, float height, int *setting, int a, int b, int c, int d, int e)
{
    sub_7D390(dword_7BB1D8, 6, flags | 0x200000, height);
    dword_7BB1D8->setting = setting;
    dword_7BB1D8->unk8C[2] = e;
    dword_7BB1D8->unkA0 = a;
    dword_7BB1D8->unk9C = b;
    dword_7BB1D8->unkA8 = c;
    dword_7BB1D8->unkAC = d;
    dword_7BB1D8->flags |= 0x1100000;
    menuBindBool(setting);
}

void sub_7D680(int flags, float height, short a, int text, int text2)
{
    dword_7BB1D8->unk9A = a;
    sub_7D390(dword_7BB1D8, 7, flags | 0x200100, height);
    menuAddOption(text);
    menuAddOption(text2);
}

/* draw only where the options of an item are */
void sub_7D8B0(Menu *menu, MenuItem *item)
{
    if (item->kind == 6 || item->kind == 7) {
        Rect r;
        sub_7B520(item, &r);
        r.x0 = r.x0 * dword_7BA038 + dword_7BA180;
        r.y0 = r.y0 * dword_7BA188 + dword_7BA184;
        r.x1 = r.x1 * dword_7BA038 + dword_7BA180;
        r.y1 = r.y1 * dword_7BA188 + dword_7BA184;
        sub_1A010((int)r.x0, (int)r.y0, (int)r.x1, (int)r.y1);
    } else {
        sub_722B0(menu, item);
    }
}

/* place of the options of an item on the screen */
void sub_7D820(MenuItem *item, Rect *r)
{
    Rect box;
    sub_7B520(item, &box);
    r->x0 = dword_7BA038 * box.x0 + dword_7BA180;
    r->y0 = dword_7BA188 * box.y0 + dword_7BA184;
    r->x1 = dword_7BA038 * box.x1 + dword_7BA180;
    r->y1 = dword_7BA188 * box.y1 + dword_7BA184;
}

#define RANDOM() (syncRand() * 2.3283064e-10f)     /* 0 to 1 */

static __inline void playKey(int sound, float pitch)
{
    SoundRequest request;
    sub_45390(&request);
    request.id = sound;
    request.unk14 = pitch;
    sub_45820(&request);
}

/* the sound of a key, one of three */
void sub_7D960(void)
{
    if (dword_79094C == 102)
        playKey(syncRand() % 3 + 5697, RANDOM() * 0.2f + 0.9f);
    else
        playKey(syncRand() % 3 + 5694, RANDOM() * 0.2f + 0.9f);
}

static __inline int oneShift(int flags) { return ((flags & 2) || (flags & 4)) && (flags & 6) != 6; }

/* fills the keyboard for a text: rows of ten keys in two halves; which letters depends on the flags at 0x228 */
void sub_7EA30(Menu *menu)
{
    int style = menuStyleSetState(6);
    int flags = menu->unk220[2];
    char **keys;
    int i, k;

    if (flags & 0x80) {
        keys = off_4D91E0;
        if (oneShift(flags))
            keys = off_4D9278;
        if (flags & 8) {
            keys = off_4D9310;
        } else if (flags & 0x1000) {
            keys = off_4D93A8;
            if (oneShift(flags))
                keys = off_4D9440;
        }
    } else {
        keys = off_4D8DD0;
        if (oneShift(flags))
            keys = off_4D8EA0;
        if (flags & 8) {
            keys = off_4D8F70;
        } else if (flags & 0x1000) {
            keys = unk_4D9040;
            if (oneShift(flags))
                keys = unk_4D9110;
        }
    }
    sub_75B70(0, 0, 45.0f, 0, sub_78D80);
    sub_71E20();
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6696), 0, 0);
    sub_74A00(3, sub_3D7B0(6698), 0, 0);
    textSetFont(sub_70EF0(menu, 0));
    sub_79D60(0, -2, 0x8004, flt_7E7264 * dword_7BA030 + 2.0f, 0, sub_7C6D0);
    sub_795B0(2.0f);
    sub_71C50(0x1030000);
    for (i = 0; i < 3; i++) {
        sub_78320(0, 1, 0);
        switch (i) {
        case 0:
        case 1:
            for (k = 0; k < 5; k++) {
                char *key = keys[i * 10 / 2 + k];
                sub_792B0(key, i * 10 / 2 + k, key ? 0 : 4, 5.0f, 5.0f, sub_7DB20, 0);
            }
            if (i == 0) {
                sub_792B0("<", 1004, 0, 7.5f, 5.0f, sub_7DA20, 0);
                sub_792B0(">", 1005, 0, 7.5f, 5.0f, sub_7DA20, 0);
            } else {
                sub_792B0(sub_3D7B0(6699), 1003, 0, 15.0f, 5.0f, sub_7DA20, 0);
            }
            break;
        case 2:
            sub_792B0(sub_3D7B0(6700), 0, 0, 25.0f, 5.0f, sub_7DA20, 0);
            sub_792B0(sub_3D7B0(6705), 1006, 0, 15.0f, 5.0f, sub_7DA20, 0);
            break;
        }
        sub_78380();
    }
    sub_75E70();
    sub_785F0(menu);
    menuStyleSetState(style);
}

/* an item with a square button at the right end: all of it, the part left of the button, and the button */
void sub_7EEC0(MenuItem *item, Rect *all, Rect *text, Rect *button)
{
    Rect r;
    float x0, y0, x1, y1;
    float size = (sub_744F0(item->unkBC, 0, item->scale) + 1.0f) * dword_7BA188;
    sub_7B520(item, &r);
    x0 = r.x0 * dword_7BA038 + dword_7BA180;
    y0 = r.y0 * dword_7BA188 + dword_7BA184;
    x1 = r.x1 * dword_7BA038 + dword_7BA180;
    y1 = r.y1 * dword_7BA188 + dword_7BA184;
    if (all) {
        all->x0 = x0;
        all->y0 = y0;
        all->x1 = x1;
        all->y1 = y1;
    }
    if (button) {
        button->x0 = x1 - size;
        button->y0 = y0;
        button->x1 = x1;
        button->y1 = y0 + size;
    }
    if (text) {
        text->x0 = x0;
        text->y0 = y0;
        text->x1 = x1 - size;
        text->y1 = y1;
    }
}

/* an item with an arrow at each end: the part between them, and the two arrows; kind 5 has no room for them */
void sub_7EFC0(MenuItem *item, Rect *middle, Rect *left, Rect *right)
{
    Rect r;
    float x0, y0, x1, y1;
    float width = item->unkB4 == 5 ? 0.0f : dword_7BA180 + dword_7BA038 * 5.0f;
    float height = dword_7BA188 * 5.0f + dword_7BA184;
    sub_7B520(item, &r);
    x0 = r.x0 * dword_7BA038 + dword_7BA180;
    y0 = r.y0 * dword_7BA188 + dword_7BA184;
    x1 = r.x1 * dword_7BA038 + dword_7BA180;
    y1 = r.y1 * dword_7BA188 + dword_7BA184;
    if (middle) {
        middle->x0 = x0 + width;
        middle->y0 = y0;
        middle->x1 = x1 - width;
        middle->y1 = y1;
    }
    if (left) {
        left->x0 = x0;
        left->y0 = y0;
        left->x1 = width * 0.9f + x0;
        left->y1 = y0 + height;
    }
    if (right) {
        right->x0 = x1 - width * 0.9f;
        right->y0 = y0;
        right->x1 = x1;
        right->y1 = y0 + height;
    }
}

/* a slider for 0 to 100: the bar, and the knob on it */
void sub_7F0E0(MenuItem *item, Rect *bar, Rect *knob)
{
    Rect r;
    float x0, y0, x1, y1;
    sub_7B520(item, &r);
    r.x0 = dword_7BA180 + r.x0 * dword_7BA038;
    r.y0 = dword_7BA184 + r.y0 * dword_7BA188;
    r.x1 = dword_7BA180 + r.x1 * dword_7BA038;
    x0 = r.x0 + 1.0f;
    y0 = r.y0 + dword_7BA188 * 0.5f;
    x1 = r.x1 - 1.0f;
    y1 = y0 + dword_7BA188 * 4.0f;
    if (bar) {
        bar->x0 = x0;
        bar->y0 = y0;
        bar->x1 = x1;
        bar->y1 = y1;
    }
    if (knob) {
        float half = (dword_7BA038 * 1.5f + dword_7BA180) * 0.5f;
        float x = ((x1 - half) - (half + x0)) * (item->current * 0.01f) + (half + x0);
        knob->x0 = x - half;
        knob->y0 = y0;
        knob->x1 = x + half;
        knob->y1 = y1;
    }
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* the width a menu has for its text */
static __inline float textRoomOf(Menu *menu)
{
    return F32(dword_7BB1E0, 0x34) - F32(dword_7BB1E0, 0x30) - 0.8f - 0.8f - (menu->style->unk1C + 0.8f) - (menu->style->unk20 + 0.8f);
}

/* fills the screen with the keyboard and the text above it, as many lines as the longest text needs */
/* FORM UNCERTAIN: that the chosen width is a variable of its own is shown by the PS2 demo of the same game and needed (with need itself 9 lines differ); how the choice is written is
   open, if and else give every byte too. The name width is ours */
void sub_7E800(Menu *menu)
{
    int style = menuStyleSetState(6);
    float line, limit, height, need, room, letter, width;
    int lines;

    sub_75B70(0, 0, 80.0f, 0, sub_7CDE0);
    sub_71E20();
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6696), 0, 0);
    sub_74A00(3, sub_3D7B0(6698), 0, 0);
    textSetFont(sub_70EF0(menu, 0));
    letter = textWidth("H");
    need = (dword_7BA240 * letter) * dword_7BA18C;
    line = flt_7E7264 * dword_7BA030;
    limit = dword_7BA244;
    if (menu->unk220[2] & 0x2000)
        menu->textRoom = textRoomOf(menu);
    if (need == 0.0f && limit == 0.0f) {
        lines = 1;
    } else {
        room = textRoomOf(menu);
        width = need == 0.0f ? limit : limit == 0.0f ? need : MIN(need, limit);
        width /= room;
        lines = (int)width;
        if (width - lines > 0.0f)
            lines++;
        if (menu->unk220[0]) {
            int n = (unsigned int)sub_40F30((char *)menu->unk220[0], dword_7BA038 * room);
            if (n > lines)
                lines = n;
        }
    }
    height = lines * line + 3.0f;
    if (height > 25.0f && dword_79094C == 102)
        menu->flags |= 0x4000000;
    sub_7DD10(menu, height);
    sub_75E70();
    sub_785F0(menu);
    menuStyleSetState(style);
}

/* === numbers and the drawing of the items that have options, 0x7B620 to 0x7F8B0 === */
void sub_71190(Menu *menu, Rect *r), sub_72690(int direction, float x0, float y0, float x1, float y1, int colour);
int sub_75820(void *item), sub_75F40(void *menu);
void  sub_7EEC0(MenuItem *item, Rect *all, Rect *text, Rect *button), sub_7EFC0(MenuItem *item, Rect *middle, Rect *left, Rect *right);
void  sub_7F0E0(MenuItem *item, Rect *bar, Rect *knob);
extern char byte_7BA1C0[128];

#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))

/* the text of an option: in the colour of the item, dimmed or lit up */
static void sub_7B620(Menu *menu, MenuItem *item, MenuOption *option, float x, float y, float width)
{
    unsigned int colour, alpha;
    int shadow;
    char *text;

    textSetFont(item->unkBC);
    sub_75F60(menu, item, (int *)&colour, &shadow);
    if (!sub_75F40(menu)) {
        if (!sub_757E0(item) && (option->unk0C & 8))
            colour = (unsigned int)(menu->alpha * 64.0f) | (colour & ~0xFF);
        if (item->flagsB8 & 0x10) {
            float lit = item->unk104;
            unsigned int grey = (unsigned int)(127.0f - 96.0f * lit) & 0xFF;
            unsigned int red = (unsigned int)(127.0f - lit * 32.0f);
            alpha = (unsigned int)(menu->alpha * 127.0f);
            colour = (((((red << 8) | grey) << 8) | grey) << 8) | (alpha & 0xFF);
        }
    }
    if (option->unk04) {
        if (item->flags & 0x4000000) {
            text = sub_71700(option->unk04, item->flagsB8, 0.0f);
            sub_40A40(text, width, 0, 1);
        } else {
            text = textWrap(sub_71700(option->unk04, item->flagsB8, 0.0f), width);
        }
        if (sub_757E0(item))
            sub_41E30(x, y, text, colour, shadow);
        else
            sub_41DC0(x, y, text, colour);
        if (item->flags & 0x4000000)
            textSetScale(1.0f, 1.0f, 1.0f);
    }
}

/* an item with one option shown between two arrows */
static void sub_7B7B0(MenuItem *item, Menu *menu, Rect *r)
{
    float alpha = menu->alpha;
    int blocked = sub_75F40(menu);
    int left = 0, right = 0;
    MenuOption *option = menuGetCurrentOption(item);
    char *text;
    float size, x, y, width, total, x0, x1, start, bottom;
    unsigned int leftColour, rightColour;

    textSetFont(item->unkBC);
    text = sub_71700(option->unk04, item->flagsB8, 0.0f);
    size = flt_7E7264 - 4.0f;
    if (!blocked && sub_757E0(item)) {
        left = (menu->unkC8 & 4) ? 2 : 1;
        right = (menu->unkC8 & 8) ? 2 : 1;
    } else if (blocked || (item->flags & 1)) {
        left = 3;
        right = 3;
    }
    leftColour = colourScaleAlpha(sub_70D10(item, left), alpha);
    rightColour = colourScaleAlpha(sub_70D10(item, right), alpha);
    x = item->optionMargin * dword_7BA038 + r->x0;
    y = item->optionTextX * dword_7BA188 + r->y0;
    if (item->flags & 0x4000000)
        sub_40A40(text, (r->x1 - r->x0) - (size + 4.0f) * 2.0f, 0, 1);
    width = textWidth(text);
    total = size * 2.0f + width + 8.0f;
    if (item->kind == 1 || item->kind == 4)
        x = x - total;
    if (item->kind == 2) {
        float half = width * 0.5f;
        x = (r->x1 + r->x0) * 0.5f;
        x0 = x - half - size - 4.0f;
        x1 = half + x + 4.0f;
        start = x - half;
    } else {
        x0 = x;
        x1 = total + x - size;
        start = x + size + 4.0f;
    }
    bottom = y + size + 2.0f;
    if (!(item->flagsB8 & 0x400000)) {
        float top = y + 2.0f;
        sub_81AD0(x1, top, x1 + size, bottom, rightColour);
        sub_81B20(x0, top, x0 + size, bottom, leftColour);
    }
    sub_7B620(menu, item, option, start, y, 0.0f);
    if (item->flags & 0x4000000)
        textSetScale(1.0f, 1.0f, 1.0f);
}

/* the box of a button: from one colour of the style to another, lighter for the item that is in use */
static void sub_7BAA0(MenuItem *item, Menu *menu, Rect *r)
{
    float alpha = menu->alpha;
    float light = sub_75820(item) ? F32(menu->colours, 0x8C) : 1.0f;
    unsigned int top = sub_154E90(colourScaleAlpha(S32(menu->colours, 0x84), alpha), light);
    unsigned int bottom = sub_154E90(colourScaleAlpha(S32(menu->colours, 0x88), alpha), light);
    bottom = SWAP_COLOUR(bottom);
    top = SWAP_COLOUR(top);
    sub_1A6F0(r->x0, r->y0, r->x1, r->y1, top, top, bottom, bottom);
}

/* the box to tick */
static void sub_7BB90(Menu *menu, MenuItem *item, Rect *r, int on)
{
    Rect box;
    float size, halfX = dword_7BA038 * 0.5f, halfY = dword_7BA188 * 0.5f;

    textSetFont(item->font);
    size = flt_7E7264 * dword_7BA030 - 1.0f;
    box.x0 = r->x0 + halfX;
    box.y0 = r->y0 + halfY;
    box.x1 = dword_7BA038 * size + r->x0 + halfX;
    box.y1 = dword_7BA188 * size + r->y0 + halfY;
    sub_72560(menu, (float *)&box);
    if (on) {
        int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
        sub_1A2E0(box.x0 + 5.0f, box.y0 + 5.0f, box.x1 - 5.0f, box.y1 - 5.0f, colour);
    }
}

void sub_7BCD0(Menu *menu, MenuItem *item, Rect *r) { sub_7BB90(menu, item, r, S32(PTR(item, 0x8C), 0xC8) == item->unkD0); }

static __inline int powerOfTen(int n)
{
    int value = 1;
    for (; n > 0; n--)
        value *= 10;
    return value;
}

/* how many characters a number has at most; flags 0x20: minutes and seconds */
static int sub_7BE30(int n, int flags, int spare)
{
    int digits = 1;
    if (flags & 0x20) {
        digits = 3;
        if (n >= 600)
            digits = 4;
    } else {
        while (powerOfTen(digits) <= n)
            digits++;
        if (spare)
            digits++;
    }
    return digits;
}

/* writes a number, in the usual way or as minutes and seconds (flags 0x20; 0x40 with an m between them), and a text behind it. widest: nines
   instead, as many as the largest number needs, to see how wide it gets */
static void sub_7BE80(int max, char *out, int size, int n, int flags, char *text, int widest)
{
    int i, pos = 0, value = 0;

    if (!widest)
        value = n;
    if (flags & 0x20) {
        int minutes, seconds, count = sub_7BE30(max, flags, widest);
        minutes = 0;
        seconds = 0;
        if (!widest) {
            seconds = n % 60;
            n -= seconds;
            minutes = n / 60;
        }
        for (i = 0; i < count - 2; i++) {
            if (pos >= size - 1)
                break;
            if (widest) {
                out[pos] = '9';
            } else {
                int unit = powerOfTen(count - 3 - i);
                int part = minutes - minutes % unit;
                minutes -= part;
                out[pos] = part / unit + '0';
            }
            pos++;
        }
        if (pos < size - 1) {
            if (flags & 0x40) {
                out[pos] = 'm';
                pos++;
                out[pos] = ' ';
            } else {
                out[pos] = ':';
            }
            pos++;
        }
        for (; i < count; i++) {
            if (pos >= size - 1)
                break;
            if (widest) {
                out[pos] = '9';
            } else {
                int unit = powerOfTen(count - i - 1);
                int part = seconds - seconds % unit;
                seconds -= part;
                out[pos] = part / unit + '0';
            }
            pos++;
        }
    } else {
        int started, count;
        if (!widest)
            max = n;
        count = sub_7BE30(max, flags, widest);
        started = 0;
        for (i = 0; i < count; i++) {
            if (pos >= size - 1)
                break;
            if (widest) {
                out[pos] = '9';
                pos++;
            } else {
                int unit = powerOfTen(count - i - 1);
                int part = value - value % unit;
                int digit = part / unit;
                value -= part;
                if (digit || started || unit == 1) {
                    out[pos] = digit + '0';
                    started = 1;
                    pos++;
                }
            }
        }
    }
    if (text) {
        if (pos < size - 1) {
            out[pos] = ' ';
            pos++;
        }
        strncpy(out + pos, text, size - pos - 1);
        out[size - 1] = 0;
    } else {
        out[pos] = 0;
    }
}

void sub_7C0E0(char *out, int size, int n, char *text, int flags) { sub_7BE80(n, out, size, n, flags, text, 0); }

/* opens the keyboard for a number up to `max` */
Menu *sub_7D1B0(Menu *parent, int *value, int unused, int max, int flags)
{
    Menu *menu = sub_78E50(parent, off_4D94D4, 2);
    sub_773B0(parent, menu);
    menu->unk220[2] = flags;
    menu->unk220[1] = (int)value;
    menu->unk220[6] = unused;
    menu->unk220[5] = max;
    menu->unk220[0] = (int)unk_7018B8[parent->player].unk00;
    menu->unk220[4] = sub_7BE30(max, flags, 1) > 256 ? 256 : sub_7BE30(max, flags, 1);
    menu->textRoom = 0.0f;
    sub_7BE80(max, (char *)menu->unk220[0], 256, *value, flags, 0, 0);
    menu->unk220[3] = (flags & 0x20) ? 0 : sub_40650((char *)menu->unk220[0]);
    return menu;
}

/* width of an item that shows a number */
float sub_7D7D0(MenuItem *item)
{
    float width;
    sub_7BE80(item->unk9C, byte_7BA1C0, 128, *item->setting, item->unk8C[2], (char *)item->unkAC, 1);
    width = sub_744F0(item->unkBC, byte_7BA1C0, item->scale);
    return width + 1.0f;
}

/* an item with a list that opens: the option chosen, and an arrow */
static void sub_7F200(Menu *menu, MenuItem *item)
{
    unsigned int alpha = (unsigned int)(menu->alpha * 127.0f) & 0xFF;
    float x = 0.0f, width;
    MenuOption *option = menuGetCurrentOption(item);
    Rect all, inside, button;
    char *text;

    sub_7EEC0(item, &all, &inside, &button);
    if (item->kind == 1) {
        width = inside.x1 - inside.x0 - dword_7BA038 * 2.0f;
    } else {
        x = item->optionMargin * dword_7BA038 + inside.x0;
        width = inside.x1 - x;
    }
    textSetFont(item->unkBC);
    text = sub_71700(option->unk04, item->flagsB8, width);
    sub_7BAA0(item, menu, &all);
    sub_72690(item != (MenuItem *)menu->unk19C[0], button.x0 + 2.0f, button.y0, button.x1 - 2.0f, button.y1, alpha);
    {
        float textW = textWidth(text);
        if (item->kind == 1)
            x = inside.x1 - textW - dword_7BA038 * 2.0f;
    }
    sub_7B620(menu, item, option, x, item->optionTextX * dword_7BA188 + all.y0 + 0.5f, width);
}


/* a text or a number (kind 6, with an arrow on each side) in a box */
static void sub_7F3B0(Menu *menu, MenuItem *item, Rect *r)
{
    Rect middle, left, right;
    char *text;

    sub_7EFC0(item, &middle, &left, &right);
    if (item->unkB4 == 6) {
        unsigned int alpha = (unsigned int)(menu->alpha * 127.0f) & 0xFF;
        sub_7BAA0(item, menu, &left);
        sub_7BAA0(item, menu, &right);
        sub_72690(2, left.x0, left.y0, left.x1, left.y1, alpha);
        sub_72690(3, right.x0, right.y0, right.x1, right.y1, alpha);
    }
    sub_72560(menu, (float *)&middle);
    if (item->unkB4 == 6) {
        sub_7BE80(item->unk9C, byte_7BA1C0, 128, *item->setting, item->unk8C[2], (char *)item->unkAC, 0);
        text = byte_7BA1C0;
    } else {
        text = (char *)item->setting;
    }
    if (*text) {
        int colour, shadow;
        float x, y, width = item->scale * dword_7BA038 + dword_7BA180;
        x = item->optionMargin * dword_7BA038 + middle.x0;
        if (item->kind == 1) {
            dword_7E7260 = 2;
            x = middle.x1 - menu->style->unk20 * dword_7BA038;
        }
        y = item->optionTextX * dword_7BA188 + r->y0 + 0.5f;
        sub_75F60(menu, item, &colour, &shadow);
        textSetFont(item->font);
        text = textWrap(text, width);
        if (sub_757E0(item))
            sub_41E30(x, y, text, colour, shadow);
        else
            sub_41DC0(x, y, text, colour);
        dword_7E7260 = 0;
    }
}

/* a slider: the bar and its marks twice, first the shadow one point aside, then the knob, and the texts of its two ends */
static void sub_7F5B0(MenuItem *item, Menu *menu, Rect *r)
{
    unsigned int dark = sub_70D30(menu, 0), light = sub_70D30(menu, 1);
    unsigned int grey = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    float y = dword_7BA188 * 5.0f + r->y0;
    MenuOption *low = menuGetOption(item, 0), *high = menuGetOption(item, 1);
    Rect bar, knob;
    float middle;
    int pass;

    sub_7F0E0(item, &bar, &knob);
    middle = (bar.y0 + bar.y1) * 0.5f;
    for (pass = 1; pass >= 0; pass--) {
        float offset = (float)pass;
        unsigned int colour = pass ? light : dark;
        sub_1EFB0((int)(bar.x0 + offset), (int)(bar.y0 + offset), (int)(bar.x0 + 1.0f + offset), (int)(bar.y1 + offset), colour);
        sub_1EFB0((int)(bar.x1 - 1.0f + offset), (int)(bar.y0 + offset), (int)(bar.x1 + offset), (int)(bar.y1 + offset), colour);
        sub_1B090((int)(bar.x0 + offset), (int)(middle + offset), (int)(bar.x1 + offset), (int)(middle + offset), colour);
        if (item->unk9A) {
            float step = (bar.x1 - bar.x0) / (float)item->unk9A;
            float x = step + bar.x0;
            int i;
            for (i = 0; i < item->unk9A; ) {
                sub_1B090((int)x, (int)(middle - 5.0f), (int)x, (int)(middle + 5.0f), grey);
                i++;
                x += i ? step : 0.0f;
            }
        }
    }
    sub_1EFB0((int)knob.x0, (int)knob.y0, (int)knob.x1, (int)knob.y1, menuCursorInRect(&knob) ? grey : dark);
    textSetFont(item->unkBC);
    if (low->unk04)
        sub_7B620(menu, item, low, r->x0, y, 0.0f);
    if (high->unk04) {
        char *text = sub_71700((char *)high->unk04, item->flagsB8, 0.0f);
        sub_7B620(menu, item, high, r->x1 - textWidth(text), y, 0.0f);
    }
}

/* draws the options of an item, by its kind */
void sub_7F8B0(Menu *menu, MenuItem *item)
{
    Rect r;

    sub_7D820(item, &r);
    sub_19D70(1);
    sub_19650(0);
    switch (item->unkB4) {
    case 1:
        sub_7B7B0(item, menu, &r);
        break;
    case 2:
        sub_7F200(menu, item);
        break;
    case 5:
    case 6:
        sub_7F3B0(menu, item, &r);
        break;
    case 4:
        sub_7BB90(menu, item, &r, item->current == 1);
        break;
    case 7:
        sub_7F5B0(item, menu, &r);
        break;
    }
}

/* === the keyboard for a text or a number, and what happens when an item is chosen, 0x7BDB0 to 0x800A0 === */
float sub_744A0(int font, char *text, float scale);
void sub_7BD90(void *p), menuScrollToEnd(Menu *menu);
void sub_389B0(void);

/* width of the widest option of an item */
static float sub_7BDB0(MenuItem *item)
{
    float widest = 0.0f;
    int i;
    for (i = 0; i < item->numOptions; i++) {
        MenuOption *option = menuGetOption(item, i);
        float width = sub_744A0(item->unkBC, option->unk04, 60.0f);
        if (width > widest)
            widest = width;
    }
    return widest;
}

/* reads the number in a text, all that is not a digit is skipped; flags 0x20: minutes and seconds */
static int sub_7C110(char *text, int least, int most, int flags)
{
    int value = 0, i = 0, n = 0;
    while (text[i])
        i++;
    for (i--; i >= 0; i--) {
        int digit = text[i] - '0';
        if (digit >= 0 && digit < 10) {
            if (flags & 0x20) {
                if (n < 2)
                    value += powerOfTen(n) * digit;
                else
                    value += powerOfTen(n - 2) * digit * 60;
            } else {
                value += powerOfTen(n) * digit;
            }
            n++;
        }
    }
    if (value < least)
        value = least;
    if (value > most)
        value = most;
    return value;
}

#define TEXT(menu)   ((menu)->text)
#define CURSOR(menu) ((menu)->textLength)
#define IS_DIGIT(c)  ((c) >= '0' && (c) < '0' + 10)

/* capital letters on or off(?) */
static void sub_7C2E0(Menu *menu)
{
    menu->unk220[2] = (menu->unk220[2] ^ 2) & ~8;
    sub_746D0(menu);
}

/* the cursor to the left; in a time over the colon, and round */
static void sub_7C300(Menu *menu)
{
    if (menu->unk220[2] & 0x20) {
        do {
            CURSOR(menu) = (sub_40650(TEXT(menu)) + CURSOR(menu) - 1) % sub_40650(TEXT(menu));
        } while (!IS_DIGIT(TEXT(menu)[CURSOR(menu)]));
    } else if (CURSOR(menu) > 0) {
        CURSOR(menu)--;
    }
    menu->unk220[2] &= ~0x12;
    if (!(menu->unk220[2] & 0x100))
        sub_746D0(menu);
}

/* the same to the right */
static void sub_7C390(Menu *menu)
{
    if (menu->unk220[2] & 0x20) {
        do {
            CURSOR(menu) = (CURSOR(menu) + 1) % sub_40650(TEXT(menu));
        } while (!IS_DIGIT(TEXT(menu)[CURSOR(menu)]));
    } else if (CURSOR(menu) < sub_40650(TEXT(menu))) {
        CURSOR(menu)++;
    }
    menu->unk220[2] &= ~0x12;
    if (!(menu->unk220[2] & 0x100))
        sub_746D0(menu);
}

/* takes away the character before the cursor, or all of a text that was not touched yet (flag 0x10); in a time it becomes a 0 */
static void sub_7C410(Menu *menu)
{
    if (menu->unk220[2] & 0x20) {
        TEXT(menu)[CURSOR(menu)] = '0';
        sub_7C300(menu);
    } else {
        char *text = TEXT(menu);
        if (strlen(text)) {
            if (menu->unk220[2] & 0x10) {
                CURSOR(menu) = 0;
                *text = 0;
                menu->unk220[2] &= ~0x10;
            } else {
                int length = strlen(text);
                if (CURSOR(menu) > 0) {
                    CURSOR(menu)--;
                    menu->unk220[2] &= ~2;
                }
                memcpy(&TEXT(menu)[CURSOR(menu)], &TEXT(menu)[CURSOR(menu) + 1], length - CURSOR(menu));
            }
        }
    }
    if (!(menu->unk220[2] & 0x100))
        sub_746D0(menu);
}

/* is there nothing but spaces in a text */
static int sub_7C4D0(char *text)
{
    while (*text) {
        if (*text != ' ')
            return 0;
        text++;
    }
    return 1;
}

/* the keyboard is left with what was typed */
void sub_7C4F0(Menu *menu)
{
    MenuItem *item = menu->parent->list;
    void (*done)(Menu *);
    int changed;

    if (menu->def == off_4D94D4) {
        int old = *(int *)menu->unk220[1];
        *(int *)menu->unk220[1] = sub_7C110(TEXT(menu), menu->unk220[6], menu->unk220[5], menu->unk220[2]);
        changed = *(int *)menu->unk220[1] != old;
    } else {
        if (sub_7C4D0(TEXT(menu)))
            return;
        changed = strcmp((char *)menu->unk220[1], TEXT(menu)) != 0;
        if (changed && menu->unk220[5])
            *(int *)menu->unk220[5] = 0;
        memcpy((char *)menu->unk220[1], TEXT(menu), strlen(TEXT(menu)) + 1);
    }
    if (menu->unk220[2] & 0x100) {
        done = (void (*)(Menu *))menu->unk1CC[0];
        if (done)
            done(menu);
    } else {
        if (item) {
            if (changed)
                item->flags2 |= 8;
            else
                item->flags2 &= ~8;
        }
        sub_78D80(menu);
        sub_746D0(menu->parent);
        done = (void (*)(Menu *))menu->unk1CC[0];
        if (done)
            done(menu->parent);
    }
}

/* one tick of the keyboard: the cursor, a character taken away, capitals; and nothing can be entered while the text is empty or too short */
void sub_7CCA0(Menu *menu)
{
    if (!sub_71DE0(menu)) {
        if (dword_7BA260[menu->player].unk10[0] && !(menu->flags & 0x40000)) {
            if (padGetButtons(menu->player) & 1)
                sub_7C300(menu);
            if (padGetButtons(menu->player) & 2)
                sub_7C390(menu);
        }
        if (menu->buttons & 0x800000)
            sub_7C410(menu);
        if (padGetButtons(menu->player) & 0x8000) {
            sub_7C2E0(menu);
        }
        if (menu->def == off_4D8D78) {
            if ((TEXT(menu) && (menu->unk220[2] & 0x800) && strlen(TEXT(menu)) < 3) || (TEXT(menu) && sub_7C4D0(TEXT(menu)))) {
                sub_74910(menu, 3, 1);
                menuFindItem(menu, 0)->flags |= 1;
            } else {
                sub_74910(menu, 3, 0);
                menuFindItem(menu, 0)->flags &= ~1;
            }
        }
    }
    if (menu->item == -1)
        menu->item = 0;
}

/* opens the list of the options of the highlighted item, beside it or above it when there is no room below */
static void sub_7FA00(Menu *menu)
{
    Menu *box = sub_78E50(menu, 0, 2);
    MenuItem *item = menu->list, *current;
    MenuOption *option = item->options;
    Rect r;
    float x, width, y;
    int kind, style, flags, given, lines, i;

    sub_744F0(item->unkBC, 0, item->scale);
    sub_7D820(item, &r);
    width = (r.x1 - r.x0) * dword_7BA18C;
    x = r.x0;
    if (!(item->flags & 0x8000000)) {
        float widest = sub_7BDB0(item) + 6.0f;
        if (widest > width) {
            float edge = dword_7BA038 * 40.0f + dword_7BA180;
            if (r.x0 > edge) {
                float more = widest - width;
                x = r.x0 - more * dword_7BA038;
            }
            width = widest;
        }
    }
    menu->unk19C[0] = (int)item;
    sub_70E40(box);
    kind = (menu->flags & 0x800) ? 4 : 3;
    style = menuStyleSetState(kind);
    sub_75B70(0x8000, 0, width, sub_7BD40, sub_7BD90);
    box->flags2 |= 0x10;
    flags = (menu->list->flags & 0x300) | 0x20400;
    sub_71BE0(1, 1.0f, 3.0f);
    given = menu->list->flags;
    if (given & 0x4000000)
        flags |= 0x4000000;
    if (given & 0x800)
        flags |= 0x800;
    lines = item->numOptions;
    if (item->flags & 0x8000000) {
        if (lines > 9)
            lines = 7;
    } else if (lines > 9) {
        lines = 8;
    }
    sub_78050(0.0f, lines);
    for (i = 0; i < item->numOptions; i++) {
        sub_79D60(option->unk04, i, flags, 0.0f, 0, 0)->font = menu->list->font;
        option = option->next;
    }
    sub_781A0();
    sub_77680();
    {
        float height = box->unk68, bottom = menu->unk70 + menu->unk64;
        y = (r.y1 - dword_7BA184) * dword_7BA030;
        if (y + height - bottom > 0.0f && y > 50.0f) {
            float top = (r.y0 - dword_7BA184) * dword_7BA030;
            y = top - height;
        }
    }
    sub_77360(box, (x - dword_7BA180) * dword_7BA18C, y);
    sub_773B0(menu, box);
    menuStyleSetState(style);
    current = menuFindItem(box, item->current);
    sub_73380(box, current);
    menuScrollToEnd(box);
}

/* a click on a box with a text or a number: opens the keyboard, or one more or less with the arrows */
static void sub_7FD20(Menu *menu)
{
    MenuItem *item = sub_71A60(menu);
    Rect middle, left, right;

    sub_7EFC0(item, &middle, &left, &right);
    if (menuCursorInRect(&middle)) {
        if (item->unkB4 == 6)
            sub_7D1B0(menu, item->setting, item->unkA0, item->unk9C, item->unk8C[2]);
        else
            sub_7D090(menu, (char *)item->setting, item->unk98, item->unkA4, (int *)item->unkA8, item->unk8C[2], sub_389B0, 0);
    } else if (item->unkB4 == 6) {
        if (menuCursorInRect(&left))
            sub_756A0(item);
        else if (menuCursorInRect(&right))
            sub_755D0(item);
    }
}

/* an item was chosen: what its kind of options does */
void sub_800A0(Menu *menu, MenuItem *item)
{
    switch (item->unkB4) {
    case 2:
        sub_7FA00(menu);
        break;
    case 4:
        sub_75430(menu->list, 1 - menu->list->current);
        break;
    case 5:
    case 6:
        sub_7FD20(menu);
        break;
    }
}

/* === the keys, 0x7C1B0 to 0x7E420 === */
/* the characters of each keyboard, one for each of its keys: 41 or 29. Keys without one have a 0, so these are no strings: the space, the last, stands behind some */
extern char unk_4D8E74[], unk_4D8F44[], unk_4D9014[], unk_4D90E4[], unk_4D91B4[], unk_4D9254[], unk_4D92EC[], unk_4D9384[], unk_4D941C[], unk_4D94B4[];

/* the keys for the flags at 0x228 of the menu, and all their characters in one text */
static char **sub_7C1B0(int flags, char **chars)
{
    char **keys;
    if (flags & 0x80) {
        keys = off_4D91E0;
        if (chars)
            *chars = unk_4D9254;
        if (oneShift(flags)) {
            keys = off_4D9278;
            if (chars)
                *chars = unk_4D92EC;
        }
        if (flags & 8) {
            keys = off_4D9310;
            if (chars)
                *chars = unk_4D9384;
        } else if (flags & 0x1000) {
            keys = off_4D93A8;
            if (chars)
                *chars = unk_4D941C;
            if (oneShift(flags)) {
                keys = off_4D9440;
                if (chars)
                    *chars = unk_4D94B4;
            }
        }
    } else {
        keys = off_4D8DD0;
        if (chars)
            *chars = unk_4D8E74;
        if (oneShift(flags)) {
            keys = off_4D8EA0;
            if (chars)
                *chars = unk_4D8F44;
        }
        if (flags & 8) {
            keys = off_4D8F70;
            if (chars)
                *chars = unk_4D9014;
        } else if (flags & 0x1000) {
            keys = unk_4D9040;
            if (chars)
                *chars = unk_4D90E4;
            if (oneShift(flags)) {
                keys = unk_4D9110;
                if (chars)
                    *chars = unk_4D91B4;
            }
        }
    }
    return keys;
}

/* all of the text is taken away; in a time every digit becomes a 0 */
static void sub_7C660(Menu *menu)
{
    if (menu->unk220[2] & 0x20) {
        int start = CURSOR(menu);
        do {
            TEXT(menu)[CURSOR(menu)] = '0';
            sub_7C390(menu);
        } while (CURSOR(menu) != start);
    } else {
        CURSOR(menu) = 0;
        TEXT(menu)[0] = 0;
    }
    menu->unk220[2] &= ~0x12;
    sub_746D0(menu);
}

/* the keys that are not characters */
void sub_7DA20(Menu *menu)
{
    sub_7D960();
    switch (menu->item) {
    case 0:
        sub_7C4F0(menu);
        break;
    case 1000:
        sub_7C2E0(menu);
        break;
    case 1001:
        menu->unk220[2] = (menu->unk220[2] ^ 4) & ~10;
        sub_746D0(menu);
        break;
    case 1002:
        if (menu->unk220[2] & 8) {
            menu->unk220[2] &= ~8;
            if (!(menu->unk220[2] & 0x4000))
                menu->unk220[2] |= 0x1000;
        } else if (menu->unk220[2] & 0x1000) {
            menu->unk220[2] &= ~0x1000;
        } else {
            menu->unk220[2] |= 8;
        }
        sub_746D0(menu);
        break;
    case 1003:
        sub_7C410(menu);
        break;
    case 1004:
        sub_7C300(menu);
        break;
    case 1005:
        sub_7C390(menu);
        break;
    case 1006:
        sub_7C660(menu);
        break;
    }
}

/* a key was pressed: its character goes into the text at the cursor, if there is room for it */
void sub_7DB20(Menu *menu)
{
    int most = menu->unk220[4];
    char *chars, key;

    sub_7C1B0(menu->unk220[2], &chars);
    key = chars[menu->item];
    sub_7D960();
    if (menu->unk220[2] & 0x20) {
        char *text = TEXT(menu);
        if (CURSOR(menu) == (int)strlen(text) - 2 && key >= '5')
            key = '5';
        text[CURSOR(menu)] = key;
        sub_7C390(menu);
    } else {
        int length, rest, i;
        if (menu->unk220[2] & 0x10) {
            CURSOR(menu) = 0;
            *TEXT(menu) = 0;
        } else if (menu->def == off_4D94D4) {
            int other = 0;
            for (i = 0; i < CURSOR(menu); i++)
                if (*TEXT(menu) != '0')
                    other = 1;
            if (!other) {
                while (CURSOR(menu))
                    sub_7C410(menu);
            }
        }
        length = strlen(TEXT(menu));
        rest = length - CURSOR(menu);
        if (length < most) {
            for (i = rest; i >= 0; i--) {
                TEXT(menu)[CURSOR(menu) + i + 1] = TEXT(menu)[CURSOR(menu) + i];
            }
            TEXT(menu)[CURSOR(menu)] = key;
            if (menu->textRoom > 0.0f) {
                textSetFont(menuFindItem(menu, -2)->font);
                if (textWidth(TEXT(menu)) > dword_7BA038 * menu->textRoom) {
                    memcpy(&TEXT(menu)[CURSOR(menu)], &TEXT(menu)[CURSOR(menu) + 1], rest + 1);
                    return;
                }
            }
            CURSOR(menu)++;
            menu->unk220[2] &= ~2;
            sub_7D960();
        }
    }
    menu->unk220[2] &= ~0x10;
    sub_746D0(menu);
}

/* is a key a digit or a letter without an accent; the others are off when flag 0x4000 is set */
static __inline int keyIsPlain(char c)
{
    return (c >= '0' && c < '9' + 1) || (c >= 'A' && c < 'Z' + 1) || (c >= 'a' && c < 'z' + 1);
}

/* the keyboard: five rows, each with a button in front of its keys, the last one only buttons */
void sub_7DD10(Menu *menu, float height)
{
    char **keys = sub_7C1B0(menu->unk220[2], 0);
    int row, i;

    sub_79D60(0, -2, 0x4004, height, 0, sub_7C6D0);
    sub_795B0(2.0f);
    sub_71C50(0x1130000);
    sub_71630()->unk30 = 2;
    for (row = 0; row < 5; row++) {
        sub_78320(0, 1, 0);
        switch (row) {
        case 0:
            sub_792B0(sub_3D7B0(6700), 0, 0, 20.0f, 5.0f, sub_7DA20, sub_7CE10);
            break;
        case 1:
            sub_792B0(sub_3D7B0(6701), 1000, (menu->unk220[2] & 2) << 12, 20.0f, 5.0f, sub_7DA20, sub_7CE10);
            break;
        case 2:
            sub_792B0(sub_3D7B0(6702), 1001, (menu->unk220[2] & 4) << 11, 20.0f, 5.0f, sub_7DA20, sub_7CE10);
            break;
        case 3:
            sub_792B0(sub_3D7B0(6703), 1002, 0, 20.0f, 5.0f, sub_7DA20, sub_7CE10);
            break;
        case 4:
            sub_792B0("<", 1004, 0, 10.0f, 5.0f, sub_7DA20, sub_7CE10);
            sub_792B0(">", 1005, 0, 10.0f, 5.0f, sub_7DA20, sub_7CE10);
            sub_792B0(sub_3D7B0(6704), 40, 0, 30.0f, 5.0f, sub_7DB20, sub_7CE10);
            sub_792B0(sub_3D7B0(6699), 1003, 0, 20.0f, 5.0f, sub_7DA20, sub_7CE10);
            break;
        }
        if (row < 4) {
            for (i = 0; i < 10; i++) {
                char *key = keys[row * 10 + i];
                int plain = 0, off;
                if (key)
                    plain = keyIsPlain(*key);
                off = (menu->unk220[2] & 0x4000) && !plain ? 5 : 0;
                sub_792B0(key, row * 10 + i, (key ? 0 : 4) | off | 0x2000000, 5.0f, 5.0f, sub_7DB20, sub_7CE10);
            }
        }
        sub_78380();
    }
}

/* the same in a narrow menu; the first button is off while the text is empty */
void sub_7E070(Menu *menu)
{
    char **keys = sub_7C1B0(menu->unk220[2], 0);
    int row, i;

    sub_79D60(0, -2, 0x44, 7.0f, 0, sub_7C6D0);
    sub_71C50(0x1130040);
    sub_71630()->unk30 = 2;
    for (row = 0; row < 5; row++) {
        sub_78320(0, 1, 0);
        switch (row) {
        case 0:
            sub_792B0(sub_3D7B0(6700), 0, 0, 15.0f, 4.3f, sub_7DA20, sub_7CE10);
            sub_71C70(sub_71630(), TEXT(menu) && sub_7C4D0(TEXT(menu)));
            break;
        case 1:
            sub_792B0(sub_3D7B0(6701), 1000, (menu->unk220[2] & 2) << 12, 15.0f, 4.3f, sub_7DA20, sub_7CE10);
            break;
        case 2:
            sub_792B0(sub_3D7B0(6702), 1001, (menu->unk220[2] & 4) << 11, 15.0f, 4.3f, sub_7DA20, sub_7CE10);
            break;
        case 3:
            sub_792B0(sub_3D7B0(6703), 1002, 0, 15.0f, 4.3f, sub_7DA20, sub_7CE10);
            break;
        case 4:
            sub_792B0("<", 1004, 0, 7.5f, 4.3f, sub_7DA20, sub_7CE10);
            sub_792B0(">", 1005, 0, 7.5f, 4.3f, sub_7DA20, sub_7CE10);
            sub_792B0(sub_3D7B0(6704), 40, 0, 30.0f, 4.3f, sub_7DB20, sub_7CE10);
            sub_792B0(sub_3D7B0(6699), 1003, 0, 15.0f, 4.3f, sub_7DA20, sub_7CE10);
            break;
        }
        if (row < 4) {
            for (i = 0; i < 10; i++) {
                char *key = keys[row * 10 + i];
                int plain = 0, off;
                if (key)
                    plain = keyIsPlain(*key);
                off = (menu->unk220[2] & 0x4000) && !plain ? 5 : 0;
                sub_792B0(key, row * 10 + i, (key ? 0 : 4) | off | 0x2000000, 3.9f, 4.3f, sub_7DB20, sub_7CE10);
            }
        }
        sub_78380();
    }
}

/* the same with seven keys in a row; low: with less room around the text */
void sub_7E420(Menu *menu, int low)
{
    char **keys = sub_7C1B0(menu->unk220[2], 0);
    float before, height, after;
    int row, i;

    if (low) {
        before = 0.0f;
        height = 6.0f;
        after = 1.0f;
    } else {
        before = 0.7f;
        height = 7.0f;
        after = 1.5f;
    }
    sub_79640(before);
    sub_79D60(0, -2, 0x4044, height, 0, sub_7C6D0);
    sub_71C50(0x1130040);
    sub_71630()->unk30 = 2;
    sub_71630()->font = 21;
    sub_79640(after);
    for (row = 0; row < 5; row++) {
        sub_78320(0, 1, 0);
        switch (row) {
        case 0:
            sub_792B0(sub_3D7B0(6700), 0, 0, 16.0f, 4.3f, sub_7DA20, sub_7CE10);
            sub_71C70(sub_71630(), TEXT(menu) && sub_7C4D0(TEXT(menu)));
            break;
        case 1:
            sub_792B0(sub_3D7B0(6701), 1000, (menu->unk220[2] & 2) << 12, 16.0f, 4.3f, sub_7DA20, sub_7CE10);
            break;
        case 2:
            sub_792B0(sub_3D7B0(6702), 1001, (menu->unk220[2] & 4) << 11, 16.0f, 4.3f, sub_7DA20, sub_7CE10);
            break;
        case 3:
            sub_792B0(sub_3D7B0(6703), 1002, 0, 16.0f, 4.3f, sub_7DA20, sub_7CE10);
            break;
        case 4:
            sub_792B0(sub_3D7B0(6699), 1003, 0, 16.0f, 4.3f, sub_7DA20, sub_7CE10);
            sub_792B0(sub_3D7B0(6704), 28, 0, 25.0f, 4.3f, sub_7DB20, sub_7CE10);
            break;
        }
        if (row < 4) {
            for (i = 0; i < 7; i++) {
                char *key = keys[row * 7 + i];
                int plain = 0, off;
                if (key)
                    plain = keyIsPlain(*key);
                off = (menu->unk220[2] & 0x4000) && !plain ? 5 : 0;
                sub_792B0(key, row * 7 + i, (key ? 0 : 4) | off | 0x2000000, 3.6f, 4.3f, sub_7DB20, sub_7CE10);
            }
        }
        sub_78380();
    }
}

/* === drawing the keyboard, and the sliders, 0x7C6D0 to 0x7FE00 === */
float textWidthFont1(char *text);
int sub_3FA90(int v);
void  sub_71050(MenuPlayer *player);

/* draws the field with the text and the cursor in it; flag 0x10: the whole text is marked, 0x20: the character at the cursor is */
void sub_7C6D0(Menu *menu, MenuItem *item, Rect *r)
{
    float line = flt_7E7264;
    float left, right, width, start, x, y, top, bottom, height, w, h;
    int colour, shadow, cursorColour, length, i, column = 0, drawn = 0;
    char one[2];
    char *text;
    Rect box, inner;

    box.x0 = dword_7BA038 * 0.8f + r->x0;
    box.y0 = r->y0;
    box.x1 = r->x1 - dword_7BA038 * 0.8f;
    box.y1 = r->y1;
    left = (menu->style->unk1C + 0.8f) * dword_7BA038;
    right = (menu->style->unk20 + 0.8f) * dword_7BA038;
    textSetFont(item->font);
    inner.x0 = dword_7BA038 * 0.8f + r->x0;
    inner.x1 = r->x1 - dword_7BA038 * 0.8f;
    width = inner.x1 - inner.x0;
    width = width - (menu->style->unk1C + 0.8f) * dword_7BA038 - (menu->style->unk20 + 0.8f) * dword_7BA038;
    if (menu->unk220[2] & 0x400)
        sub_40A40(TEXT(menu), width * 0.94f, 0, 1);
    y = item->textX * dword_7BA188 + r->y0;
    if (menu->textRoom > 0.0f && width > menu->textRoom && item->unk30 == 2) {
        float middle = (box.x1 - box.x0) * 0.5f + box.x0;
        float half = dword_7BA038 * menu->textRoom * 0.5f;
        box.x0 = middle - (half + left);
        box.x1 = (half + right) + middle;
    }
    sub_75F60(menu, item, &colour, &shadow);
    cursorColour = colour;
    sub_72560(menu, (float *)&box);
    if (menu->unk220[2] & 0x20)
        sub_3FA70(1);
    sub_3FA90(1);
    text = textWrap(TEXT(menu), width);
    sub_3FA90(0);
    length = sub_40650(text);
    start = left + box.x0;
    if (item->unk30 == 1)
        start = box.x1 - right;
    x = start;
    if (item->unk30 == 1)
        x = x - textWidthFont1(text);
    else if (item->unk30 == 2)
        x = ((box.x1 - box.x0) - textWidthFont1(text)) * 0.5f + box.x0;
    y += 6.5f;
    top = y - 1.0f;
    bottom = y + line + 1.0f;
    height = line;
    if (menu->unk220[2] & 0x10) {
        unsigned int above = ((unsigned int)(menu->alpha * 127.0f) << 24) | 0x14146E;
        unsigned int below = ((unsigned int)(menu->alpha * 48.0f) << 24) | 0x14146E;
        sub_3FCF0(&w, &h, text, 0);
        sub_1A6F0(x, y, w + x, h + y + 2.0f, above, above, below, below);
    }
    for (i = 0; i < length + 1; i++) {
        if (column == CURSOR(menu) && !drawn) {
            if ((menu->unk220[2] & 0x20) && i <= length) {
                one[0] = text[i];
                one[1] = 0;
                sub_3FCF0(&w, &h, one, 0);
                sub_1A2E0(x, y - 2.0f, w + x, flt_7E7264 + y, cursorColour);
            } else if (sub_74760(menu)) {
                unsigned int c = colourScaleAlpha(cursorColour, dword_7497A8 % 60 > 40 ? 0.0f : 1.0f);
                float at = i == length + 1 ? x + 3.0f : x + 1.0f;
                sub_1AFA0(at, top, at, bottom, c);
            }
            drawn = 1;
        }
        if (i <= length) {
            float before = height;
            one[0] = text[i];
            one[1] = 0;
            sub_41CD0(&x, &y, one, colour);
            if (text[i] == '\n') {
                x = start;
                if (item->unk30 == 1)
                    x = x - textWidthFont1(text);
                else if (item->unk30 == 2)
                    x = ((box.x1 - box.x0) - textWidthFont1(text)) * 0.5f + box.x0;
                height += line;
                top += height - before;
                bottom += height - before;
            } else {
                column++;
            }
        }
    }
    textSetScale(1.0f, 1.0f, 1.0f);
    sub_3FA70(0);
}

/* the background of a key: brighter towards the middle of the keyboard, and lit up when it is the highlighted one */
void sub_7CE10(Menu *menu, MenuItem *item, Rect *r)
{
    float x = menu->unkA8, scale = 1.0f / menu->unkB0;
    float a = (r->x0 - x) * scale, b = (r->x1 - x) * scale;
    float left, right;

    a = a > 0.5f ? 1.0f - (a - 0.5f) * 2.0f : a * 2.0f;
    b = b > 0.5f ? 1.0f - (b - 0.5f) * 2.0f : b * 2.0f;
    left = a > 0.0f ? (float)sqrt(a) : 0.0f;
    right = b > 0.0f ? (float)sqrt(b) : 0.0f;
    sub_19D70(1);
    sub_1ED50(texGetId(0));
    sub_1BA70(r->x0, r->y0, r->x1, r->y1, 0, 0, 512, 512, ((unsigned int)(left * 127.0f) << 24) | 0x322828, ((unsigned int)(right * 127.0f) << 24) | 0x1E1414,
              ((unsigned int)(left * 70.0f) << 24) | 0xF0A0A, ((unsigned int)(right * 70.0f) << 24) | 0xF0A0A);
    if (sub_757E0(item)) {
        unsigned int above, below;
        if (dword_79094C == 102) {
            unsigned int alpha = (unsigned int)(menu->alpha * 127.0f) << 24;
            above = alpha | 0x40;
            below = alpha | 0x18;
        } else {
            above = ((unsigned int)(menu->alpha * 80.0f) << 24) | 0x200000;
            below = ((unsigned int)(menu->alpha * 64.0f) << 24) | 0xC0000;
        }
        sub_19D70(2);
        sub_1BA70(r->x0, r->y0, r->x1, r->y1, 0, 0, 512, 512, above, above, below, below);
    }
}

/* fills a menu with a keyboard for a text: kind 0 and 1 the small one, 2 the narrow one, else the large one */
Menu *sub_7ED30(Menu *menu, char *text, int length, float width, int value, int flags, void *done, int kind)
{
    textSetFont(sub_70EF0(menu, 0));
    textWidth("H");
    menu->unk220[2] |= 0x100;
    if (kind == 0) {
        menu->unk220[2] |= 0x80;
        sub_7E420(menu, 1);
    } else if (kind == 1) {
        menu->unk220[2] |= 0x80;
        sub_7E420(menu, 0);
    } else if (kind == 2) {
        sub_7E070(menu);
    } else {
        sub_7DD10(menu, 10.0f);
    }
    menu->unk220[2] |= flags;
    menu->unk220[1] = (int)text;
    menu->unk220[0] = (int)unk_7018B8[menu->player].unk00;
    if (flags & 0x200) {
        strncpy(TEXT(menu), text, 255);
        CURSOR(menu) = strlen(TEXT(menu));
    } else {
        TEXT(menu)[255] = 0;
    }
    if (length > 255)
        length = 255;
    menu->unk220[4] = length;
    menu->textRoom = width;
    menu->unk220[5] = value;
    menu->unk1CC[0] = (int)done;
    if (dword_7BB1E0 && S32(dword_7BB1E0, 4)) {
        menu->unk220[2] = (menu->unk220[2] ^ 2) & ~8;
        sub_746D0(menu);
    } else if (flags & 0x8000) {
        menu->unk220[2] = (menu->unk220[2] & ~0x100C) | 2;
        sub_746D0(menu);
    }
    return menu;
}

/* the mark of a slider that is nearest to the cursor, into Menu.cursor */
static void sub_7D2E0(MenuPlayer *player, MenuItem *item, Rect *bar, Menu *menu)
{
    int marks = item->unk9A, i;
    float width = bar->x1 - bar->x0, step = width / marks;
    float x = bar->x0 + step, cursor = player->cursorX;

    i = 0;
    while (i < marks) {
        float next = x + step;
        if (x > cursor) {
            if (cursor - bar->x0 < x - cursor)
                x = bar->x0;
            menu->cursor[0] = (x - bar->x0) / width;
            return;
        }
        if (next >= cursor) {
            if (!(cursor - x < next - cursor))
                x = next;
            menu->cursor[0] = (x - bar->x0) / width;
            return;
        }
        i++;
        x += i ? step : 0.0f;
    }
}

/* to the nearest whole number */
static __forceinline int nearest(float f)
{
    int up = (int)ceil(f), down = (int)floor(f);
    return up - f < f - down ? up : down;
}

/* one tick of a slider with the cursor on it */
void sub_7FE00(MenuItem *item)
{
    Menu *menu = item->row;
    MenuPlayer *player = &dword_7BA260[dword_7BA9E0];
    Rect bar, knob;

    sub_7F0E0(item, &bar, &knob);
    if ((menu->unkC8 & 0x100000) && item->unk9A) {
        sub_7D2E0(player, item, &bar, menu);
        sub_75430(item, nearest(menu->cursor[0] * 100.0f));
        sub_71190(menu, &knob);
    } else if ((menu->unkC8 & 0x10) && menu->unk190[1] == -6) {
        float width = knob.x1 - knob.x0;
        float within = width * menu->cursor[0];
        sub_75430(item, (int)((item->current * 0.01f + player->stickX * 0.02f) * 100.0f));
        sub_7F0E0(item, 0, &knob);
        player->cursorX = knob.x0 + within;
        if (player->stickX != 0.0f)
            player->menuX = (player->cursorX - dword_7BA180) * dword_7BA18C;
        sub_71050(player);
        player->slowUp = 1.0f;
        player->slowDown = 1.0f;
        player->slowLeft = 1.0f;
        player->slowRight = 1.0f;
        player->speedX = 0.0f;
        player->speedY = 0.0f;
        return;
    }
    if (menuCursorInRect(&bar) && (menu->buttons & 0x10)) {
        if (item->unk9A)
            sub_7D2E0(player, item, &bar, menu);
        else
            sub_71190(menu, &bar);
        sub_75430(item, nearest(menu->cursor[0] * 100.0f));
        menu->unk190[1] = -6;
        sub_71190(menu, &knob);
    }
}

/* one tick of an item with options under the cursor */
void sub_80080(MenuItem *item)
{
    if (item->unkB4 == 7)
        sub_7FE00(item);
}

/* height of the text of an item with a list, wrapped to the room it has */
float sub_80110(MenuItem *item)
{
    MenuOption *option = menuGetCurrentOption(item);
    char *text = option ? option->unk04 : 0;
    Rect all, inside, button;
    float room, taken, height;

    sub_7EEC0(item, &all, &inside, &button);
    if (item->kind == 1) {
        room = inside.x1 - inside.x0 - dword_7BA038 * 2.0f;
    } else {
        taken = item->optionMargin * dword_7BA038 + inside.x0;
        room = inside.x1 - taken;
    }
    height = sub_744F0(item->unkBC, text, dword_7BA18C * room);
    return height + 1.0f;
}

/* height of the options of an item, by its kind */
float sub_801C0(MenuItem *item)
{
    MenuOption *option;
    if (item->unkB4) {
        option = menuGetCurrentOption(item);
        switch (item->unkB4) {
        case 1:
            return sub_744F0(item->unkBC, 0, item->scale);
        case 4:
            return sub_744F0(item->unkBC, option ? option->unk04 : 0, item->scale);
        case 2:
            return sub_80110(item);
        case 5:
            return sub_7B480(item);
        case 6:
            return sub_7D7D0(item);
        case 7:
            return sub_7B4B0(item);
        }
    }
    return 0.0f;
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
