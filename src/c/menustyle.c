#include <string.h>
#include "menustyle.h"
#include "system.h"
#include "menulook.h"

static BoxStyle   *g_boxStyles, *g_boxStyleLast, *g_editBoxStyle;
BoxStyle *g_curBoxStyle;
static ItemStyle  *g_itemStyles, *g_itemStyleLast, *g_editItemStyle;
ItemStyle *g_curItemStyle;
static FrameStyle *g_frameStyles, *g_frameStyleLast, *g_editFrameStyle;
FrameStyle *g_curFrameStyle;
static MenuStyleSet  *g_menuStyles, *g_menuStyleLast, *g_editMenuStyle;
MenuStyleSet *g_curMenuStyle;
extern int         g_curMenuState;

void menuStyleClearEdit(void)
{
    g_editMenuStyle = 0;
    g_editItemStyle = 0;
    g_editFrameStyle = 0;
    g_editBoxStyle = 0;
}

ItemStyle *itemStyleFind(int id)
{
    ItemStyle *s = g_itemStyles;
    while (id != s->id)
        s = s->next;
    return s;
}

BoxStyle *boxStyleFind(int id)
{
    BoxStyle *s = g_boxStyles;
    while (id != s->id)
        s = s->next;
    return s;
}

MenuStyleSet *menuStyleGetCurrent(void) { return g_curMenuStyle; }

ItemStyle *itemStyleGetCurrent(void) { return g_curItemStyle; }

int itemStyleSelect(int id)
{
    int old = -1;
    ItemStyle *s;
    if (g_curItemStyle)
        old = g_curItemStyle->id;
    s = g_itemStyles;
    while (id != s->id)
        s = s->next;
    g_curItemStyle = s;
    return old;
}

FrameStyle *frameStyleGetCurrent(void) { return g_curFrameStyle; }

BoxStyle *boxStyleGetCurrent(void) { return g_curBoxStyle; }

int boxStyleSelect(int id)
{
    int old = -1;
    BoxStyle *s;
    if (g_curBoxStyle)
        old = g_curBoxStyle->id;
    s = g_boxStyles;
    while (id != s->id)
        s = s->next;
    g_curBoxStyle = s;
    return old;
}

int menuStyleSetState(int state)
{
    int old = g_curMenuState;
    FrameStyle *f;
    int frame;
    g_curMenuState = state;
    itemStyleSelect(g_curMenuStyle->itemStyle[state]);
    boxStyleSelect(g_curMenuStyle->boxStyle[state]);
    frame = g_curMenuStyle->frameStyle;
    f = g_frameStyles;
    while (frame != f->id)
        f = f->next;
    g_curFrameStyle = f;
    return old;
}

int menuStyleGetState(void) { return g_curMenuState; }

MenuStyleSet *menuStyleCreate(int id, int copyFrom)
{
    MenuStyleSet *s, *src;
    s = memAlloc(ALIGN16(sizeof(MenuStyleSet)), 1);
    memset(s, 0, sizeof(MenuStyleSet));
    g_editMenuStyle = s;
    if (id >= 0) {
        for (src = g_menuStyles; copyFrom != src->id; src = src->next)
            ;
        *s = *src;
    }
    s->id = id;
    if (g_menuStyles)
        g_menuStyleLast->next = s;
    else
        g_menuStyles = s;
    g_menuStyleLast = s;
    return s;
}

void menuStyleSetIds(int state, int itemStyle, int boxStyle)
{
    int i, first = state, last = state + 1;
    if (state == -1) {
        first = 0;
        last = 8;
    }
    for (i = first; i < last; i++) {
        g_editMenuStyle->itemStyle[i] = itemStyle;
        g_editMenuStyle->boxStyle[i] = boxStyle;
    }
}

void menuStyleSetFrame(int frameStyle) { g_editMenuStyle->frameStyle = frameStyle; }

ItemStyle *itemStyleCreate(int id, int copyFrom)
{
    ItemStyle *s, *src;
    s = memAlloc(ALIGN16(sizeof(ItemStyle)), 1);
    memset(s, 0, sizeof(ItemStyle));
    g_editItemStyle = s;
    if (id >= 0) {
        for (src = g_itemStyles; copyFrom != src->id; src = src->next)
            ;
        *s = *src;
    }
    s->id = id;
    if (g_itemStyles)
        g_itemStyleLast->next = s;
    else
        g_itemStyles = s;
    g_itemStyleLast = s;
    return s;
}

void sub_805A0(int a) { g_editItemStyle->flags = a; }

void sub_805B0(int a, int b)
{
    ItemStyle *s = g_editItemStyle;
    s->unk04 = a;
    s->unk08 = b;
}

void sub_805D0(float a, float b, float c, float d)
{
    ItemStyle *s = g_editItemStyle;
    s->unk0C[0] = a;
    s->unk0C[1] = b;
    s->unk0C[2] = c;
    s->unk0C[3] = d;
}

void sub_80610(float a, float b)
{
    ItemStyle *s = g_editItemStyle;
    s->unk1C = a;
    s->unk20 = b;
}

void sub_80630(float a, float b)
{
    ItemStyle *s = g_editItemStyle;
    s->unk24 = a;
    s->unk28 = b;
}

void sub_80650(float a, float b)
{
    ItemStyle *s = g_editItemStyle;
    s->unk2C = a;
    s->unk30 = b;
}

void sub_80670(float a, float b, float c, float d)
{
    ItemStyle *s = g_editItemStyle;
    s->unk34 = a;
    s->openTime = b;
    s->closeTime = c;
    s->unk40 = d;
}

void sub_806B0(float a, float b, float c, float d, float e)
{
    ItemStyle *s = g_editItemStyle;
    s->unk5C = a;
    s->unk60 = b;
    s->unk64 = c;
    s->unk68 = d;
    s->unk6C = e;
}

void sub_806F0(int a, float b, float c, int d)
{
    ItemStyle *s = g_editItemStyle;
    s->flags |= 0x40;
    s->unk70 = a;
    s->unk74 = b;
    s->unk78 = c;
    s->drawBar = (void (*)(struct Menu *))d;
}

void sub_80730(int a, int b, int c, int d, int e, int f)
{
    ItemStyle *s = g_editItemStyle;
    s->unkD4 = (void (*)())a;
    s->drawBack = (void (*)(struct Menu *))b;
    s->drawnItem = (void (*)(struct MenuItem *))c;
    s->drawnAll = (void (*)(struct Menu *))d;
    s->drawPicture = (void (*)())e;
    s->drawItem = (void (*)())f;
}

void sub_80780(int a) { g_editItemStyle->allowed = (int (*)(struct Menu *))a; }
void sub_807A0(int a) { g_editItemStyle->unkB0 = a; }

void sub_807C0(int a, int b)
{
    ItemStyle *s = g_editItemStyle;
    s->unkB4 = a;
    s->unkB8 = b;
}

void sub_807E0(int a) { g_editItemStyle->unkA0 = a; }
void sub_80800(int a) { g_editItemStyle->unkA8 = (void (*)())a; }
void sub_80820(float a) { g_editItemStyle->unk7C = a; }
void sub_80840(float a) { g_editItemStyle->unk80 = a; }

FrameStyle *frameStyleCreate(int id, int copyFrom)
{
    FrameStyle *s, *src;
    s = memAlloc(ALIGN16(sizeof(FrameStyle)), 1);
    memset(s, 0, sizeof(FrameStyle));
    g_editFrameStyle = s;
    if (id >= 0) {
        for (src = g_frameStyles; copyFrom != src->id; src = src->next)
            ;
        *s = *src;
    }
    s->id = id;
    if (g_frameStyles)
        g_frameStyleLast->next = s;
    else
        g_frameStyles = s;
    g_frameStyleLast = s;
    return s;
}

void frameStyleSet(float a, float b, float c, float d)
{
    FrameStyle *s = g_editFrameStyle;
    s->unk00 = a;
    s->unk04 = b;
    s->unk08 = c;
    s->unk0C = d;
}

BoxStyle *boxStyleCreate(int id, int copyFrom)
{
    BoxStyle *s, *src;
    s = memAlloc(ALIGN16(sizeof(BoxStyle)), 1);
    memset(s, 0, sizeof(BoxStyle));
    g_editBoxStyle = s;
    if (id >= 0) {
        for (src = g_boxStyles; copyFrom != src->id; src = src->next)
            ;
        *s = *src;
    }
    s->id = id;
    if (g_boxStyles)
        g_boxStyleLast->next = s;
    else
        g_boxStyles = s;
    g_boxStyleLast = s;
    return s;
}

void sub_809D0(int i, int a, int b)
{
    BoxStyle *s = g_editBoxStyle;
    s->colour[i][0] = a;
    s->colour[i][1] = b;
}

void sub_809F0(int i, int a) { g_editBoxStyle->unk28[i] = a; }
void sub_80A10(int i, int a) { g_editBoxStyle->unk3C[i] = a; }

void sub_80A30(int a, int b, int c, int d)
{
    BoxStyle *s = g_editBoxStyle;
    s->unk50[0] = a;
    s->unk50[1] = b;
    s->unk50[2] = c;
    s->unk50[3] = d;
}

void sub_80A60(int a, int b, int c, int d, int e, float f)
{
    BoxStyle *s = g_editBoxStyle;
    s->unk60[0] = a;
    s->unk60[1] = b;
    s->unk60[2] = c;
    s->unk60[3] = d;
    s->unk60[4] = e;
    s->unk80 = f;
}

void sub_80AA0(int a, int b, float c)
{
    BoxStyle *s = g_editBoxStyle;
    s->unk84[0] = a;
    s->unk84[1] = b;
    s->unk8C = c;
}

void sub_80AD0(int a, int b, int c)
{
    BoxStyle *s = g_editBoxStyle;
    s->unk74[0] = a;
    s->unk74[1] = b;
    s->unk74[2] = c;
}

int menuStyleSelect(int id)
{
    int old = -1;
    MenuStyleSet *s;
    if (g_curMenuStyle)
        old = g_curMenuStyle->id;
    s = g_menuStyles;
    while (id != s->id)
        s = s->next;
    g_curMenuStyle = s;
    menuStyleSetState(g_curMenuState);
    return old;
}

void sub_80B30(int a, int b, int c)
{
    ItemStyle *s = g_editItemStyle;
    s->unk4C = a;
    s->font2 = b;
    s->font = c;
    s->unk58 = a;
    s->unk54 = b;
    s->unk50 = c;
}

/* empties the four lists and makes the style with number -1 of each, the one that is used without another */
void sub_80B60(void)
{
    menuStyleClearEdit();
    g_menuStyles = 0;
    g_menuStyleLast = 0;
    g_itemStyles = 0;
    g_itemStyleLast = 0;
    g_frameStyles = 0;
    g_frameStyleLast = 0;
    g_boxStyles = 0;
    g_boxStyleLast = 0;

    itemStyleCreate(-1, 0);
    sub_805B0(0, 1);
    sub_80610(2.0f, 2.0f);
    sub_80650(2.0f, 2.0f);
    sub_80670(0.0f, 0.0f, 0.0f, 1.0f);
    sub_80B30(18, 21, 22);
    sub_806B0(0.2f, 4.0f, 4.0f, 2.0f, 2.0f);
    sub_806F0(1, -2.5f, 0.0f, 0);

    frameStyleCreate(-1, 0);
    frameStyleSet(2.0f, 2.0f, 2.0f, 2.0f);
    sub_80820(0.0f);
    sub_80840(100.0f);

    boxStyleCreate(-1, 0);
    sub_809D0(0, 0x6E6E6E7F, 0x1414147F);
    sub_809D0(1, 0x0078787F, 0x0000507F);
    sub_809D0(2, 0x7F7F7F7F, 0x00000040);
    sub_809D0(3, 0x46464650, 0x00000040);
    sub_809D0(4, 0x46464650, 0x00000040);
    sub_809F0(0, 0x1E2D4646);
    sub_809F0(1, 0x2D4B697F);
    sub_809F0(2, 0x69737F7F);
    sub_809F0(3, 0x1E283237);
    sub_80AD0(0x1E235A00, 0, 0);
    sub_807E0(0);

    menuStyleCreate(-1, 0);
    menuStyleSetIds(-1, -1, -1);
    menuStyleSetFrame(-1);

    menuStyleClearEdit();
    g_curMenuState = 0;
    menuStyleSelect(-1);
}
