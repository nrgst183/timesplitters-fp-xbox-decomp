#include <string.h>
#include "front.h"
#include "menu.h"
#include "text.h"
#include "editor.h"
#include "maths.h"
#include "game.h"
#include "draw.h"
#include "frontvars.h"
#include <stdio.h>

/* registration form: text fields, e-mail addresses and date of birth */


/* menu page of the on-screen keyboard */
typedef struct KeyboardPage {
    char  pad000[0x224];
    char *text;                 /* 0x224 */
    int   flags;                /* 0x228 */
    int   length;               /* 0x22C */
    int   maxLength;            /* 0x230 */
} KeyboardPage;

static void *dword_75F7F8;      /* screen to return to */
extern MenuDef off_52466C[1], off_52464C[1], off_52463C[1];
void  sub_2D1BA0(Menu *menu), sub_2D1B80(Menu *menu);

int   menuGetSelected(Menu *, int id);
void  debugNull();
void  sub_2D1040();                 /* draw an item */
void  sub_2D1330(Menu *menu), sub_2D69B0(Menu *menu), sub_2D1B40(Menu *menu), sub_2D1D60(Menu *menu);
extern char  unk_5245B8[][3], unk_524618[][3];         /* numbers of the days and names of the months, "01" and so on */
char  byte_78A0C8[16];

/* a width of the design as wide as it is on this screen */
#define PIXELS(x) (dword_4C0460 * (x))

void sub_2D0700(Menu *menu)
{
    if (*(int *)g_mapData == 0xC77667 && dword_762CBC == 0) {
        dword_762CBC = 0;
        frontGoto(menu, 225);
    } else {
        dword_762CBC = 1;
        frontVars.kind = 8;
        sub_79B70(dword_7613E4, off_5236DC);
    }
}

void sub_2D0970(Menu *menu)
{
    sub_79C00(dword_7613E4);
}

/* a field of the form whose letters are hidden */
void sub_2D1210(Menu *menu, MenuItem *item, Rect *rect)
{
    int  length = strlen(dword_7899C0.text[item->id]);
    char stars[12];
    int  i;

    sub_1EFB0((int)(rect->x1 - PIXELS(250.0f)), (int)(rect->y0 + 2.0f), (int)(rect->x1 - PIXELS(10.0f)), (int)(rect->y1 - 2.0f), 0x283C6440);
    for (i = 0; i < length; i++)
        stars[i] = '*';
    stars[i] = 0;
    sub_41DC0(rect->x1 - textWidth(stars) - ((dword_4C0460 * 10.0f) + dword_4C0460 * 5.0f), rect->y0, stars,
              ((unsigned int)(menu->alpha * 100.0f) & 0xFF) | 0x64646400);
}

void sub_2D1330(Menu *menu)
{
    if (!(menu->flags & 0x10000000)) {
        playSound(3358);
        menu->flags |= 0x10000000;
    }
}

/* one part of the date of birth. */
static void sub_2D1370(Menu *menu, MenuItem *item, int part, char *text, float x, float y, float bottom, int active, int bad)
{
    int colour, shadow;

    sub_1EFB0((int)x, (int)(y + 2.0f), (int)(PIXELS(50.0f) + x), (int)(bottom - 2.0f), 0x283C6440);
    x += (PIXELS(50.0f) - textWidth(text)) * 0.5f;
    if (dword_7899C0.part == part && active) {
        sub_75F60(menu, item, &colour, &shadow);
        sub_41E30(x, y, text, colour, shadow);
    } else if (bad) {
        sub_41E30(x, y, text, colourScaleAlpha(0x7F323264, menu->alpha), colourScaleAlpha(0x140A0A64, menu->alpha));
    } else {
        sub_41DC0(x, y, text, ((unsigned int)(menu->alpha * 100.0f) & 0xFF) | 0x64646400);
    }
}

/* the date of birth: day and month, in either order, and the year */
void sub_2D14C0(Menu *menu, MenuItem *item, Rect *rect)
{
    int   x[3];
    float right = (float)(int)rect->x1;
    int   active = ((unsigned int)menu->flags >> 28) & 1;

    x[0] = (int)(right - PIXELS(250.0f));
    x[1] = (int)(((rect->x1 - PIXELS(10.0f)) + (rect->x1 - PIXELS(250.0f))) * 0.5f - (PIXELS(50.0f)) * 0.5f);
    x[2] = (int)(right - PIXELS(50.0f) - PIXELS(10.0f));
    sprintf(byte_78A0C8, "%d", dword_7899C0.years[dword_7899C0.selected[2]]);
    sub_2D1370(menu, item, dword_74CF60 != 0, unk_5245B8[dword_7899C0.selected[dword_74CF60 != 0]], (float)x[dword_74CF60 != 0], rect->y0, rect->y1, active, dword_7899C0.bad & 0x20);
    sub_2D1370(menu, item, dword_74CF60 == 0, unk_524618[dword_7899C0.selected[dword_74CF60 == 0]], (float)x[dword_74CF60 == 0], rect->y0, rect->y1, active, 0);
    sub_2D1370(menu, item, 2, byte_78A0C8, (float)x[2], rect->y0, rect->y1, active, 0);
}

/* day not in the chosen month? */
int sub_2D1640(void)
{
    int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int month = dword_7899C0.selected[dword_74CF60 == 0];

    if (month == 1) {
        int day = dword_7899C0.selected[dword_74CF60 != 0] + 1;
        if (day < 29)
            return 0;
        if (day == 29)
            return dword_7899C0.years[dword_7899C0.selected[2]] % 4 != 0;
        return 1;
    }
    return dword_7899C0.selected[dword_74CF60 != 0] + 1 > days[month];
}

/* not an e-mail address? */
static int sub_2D1700(int field)
{
    int bad = 1;
    char *p = dword_7899C0.text[field];

    if (strlen(dword_7899C0.text[field]) < 5)
        return 1;
    while (*p && bad == 1) {
        if (*p == '@')
            bad = 0;
        p++;
    }
    if (!bad) {
        bad = 1;
        while (*p && bad == 1) {
            if (*p == '.')
                bad = 0;
            p++;
        }
    }
    return bad;
}

static __forceinline int youngerThan(int age)
{
    int years = dword_7899C0.today.year - dword_7899C0.years[dword_7899C0.selected[2]];

    if (years > age)
        return 0;
    if (years == age) {
        int months = dword_7899C0.today.month - dword_7899C0.selected[dword_74CF60 == 0] - 1;
        if (months > 0)
            return 0;
        if (months == 0)
            return dword_7899C0.selected[dword_74CF60 != 0] + 1 < dword_7899C0.today.day;
    }
    return 1;
}

static __forceinline int atLeast(int age)
{
    int years = dword_7899C0.today.year - dword_7899C0.years[dword_7899C0.selected[2]];

    if (years > age)
        return 1;
    if (years == age) {
        int months = dword_7899C0.today.month - dword_7899C0.selected[dword_74CF60 == 0] - 1;
        if (months > 0)
            return 1;
        if (months == 0 && dword_7899C0.selected[dword_74CF60 != 0] + 1 >= dword_7899C0.today.day)
            return 1;
    }
    return 0;
}

void sub_2D1770(Menu *menu)
{
    dword_7899C0.adultAge = 18;
    dword_7899C0.childAge = 13;
    dword_7899C0.bad = 0;
    dword_7899C0.bad |= sub_2D1640() << 5;
    dword_7899C0.bad |= youngerThan(dword_7899C0.adultAge) << 4;
    dword_7899C0.bad |= sub_2D1700(3) << 3;
    if ((dword_7899C0.bad & 0x10) && atLeast(dword_7899C0.childAge)) {
        menuFindItem(menu, 4)->flags &= ~1;
        dword_7899C0.bad |= sub_2D1700(4) << 6;
        if (!(dword_7899C0.bad & 0x40))
            dword_7899C0.bad &= ~0x10;
    } else {
        menuFindItem(menu, 4)->flags |= 1;
    }
    if (dword_7899C0.bad > 0)
        menuFindItem(menu, 9)->flags |= 1;
    else
        menuFindItem(menu, 9)->flags &= ~1;
}

static __forceinline void moveSound(void)
{
    if (dword_7BA16C)
        playSound(dword_7BA178->unk08);
}

static __forceinline void selectSound(void)
{
    if (dword_7BA16C)
        playSound(dword_7BA178->select);
}

/* the keys while the date is changed, and the names of the buttons */
void sub_2D1910(Menu *menu)
{
    if (menu->flags & 0x10000000) {
        if (menu->buttons & 0x10000) {
            moveSound();
            dword_7899C0.selected[dword_7899C0.part]++;
            if (dword_7899C0.selected[dword_7899C0.part] >= dword_7899C0.numChoices[dword_7899C0.part])
                dword_7899C0.selected[dword_7899C0.part] = 0;
        } else if (menu->buttons & 0x20000) {
            moveSound();
            dword_7899C0.selected[dword_7899C0.part]--;
            if (dword_7899C0.selected[dword_7899C0.part] < 0)
                dword_7899C0.selected[dword_7899C0.part] = dword_7899C0.numChoices[dword_7899C0.part] - 1;
        } else if (menu->buttons & 0x40000) {
            selectSound();
            dword_7899C0.part--;
            if (dword_7899C0.part < 0)
                dword_7899C0.part = 2;
        } else if (menu->buttons & 0x80000) {
            selectSound();
            dword_7899C0.part++;
            if (dword_7899C0.part > 2)
                dword_7899C0.part = 0;
        }
    }
    sub_2D1770(menu);
    if (menu->item == 0 || menu->item == 1 || menu->item == 3 || (menu->item == 5 && !(menu->flags & 0x10000000))
            || (menu->item == 4 && !(menuFindItem(menu, 4)->flags & 1))) {
        sub_74950(menu, 0, sub_3D7B0(865));
        sub_74910(menu, 0, 0);
    } else if (menu->item == 9) {
        sub_74950(menu, 0, sub_3D7B0(6694));
        sub_74910(menu, 0, 0);
    } else {
        sub_74950(menu, 0, sub_3D7B0(865));
        sub_74910(menu, 0, 1);
    }
    if (menu->flags & 0x10000000)
        sub_74950(menu, 1, sub_3D7B0(6695));
    else
        sub_74950(menu, 1, sub_3D7B0(6695));
}

void sub_2D1B40(Menu *menu)
{
    dword_7899C0.unk388 = 1 - menuGetSelected(menu, 7);
    dword_7899C0.unk38C = 1 - menuGetSelected(menu, 8);
    frontGoto(menu, 210);
}

void sub_2D1B80(Menu *menu)
{
    sub_7D010();
    sub_77400(menu->parent, dword_75F7F8);
}

void sub_2D1BA0(Menu *menu)
{
    if (dword_7BA16C)
        playSound(dword_7BA178->select);
    sub_7D010();
    sub_77400(menu->parent, dword_75F7F8);
}

/* screen: the keyboard for a field of the form */
void sub_2D1BF0(Menu *menu)
{
    sub_75B70(0, "", 60.0f, 0, sub_2D1BA0);
    sub_780E0(30.0f, 0);
    sub_7ED30(menu, dword_7899C0.text[dword_7899C0.field], dword_7899C0.maxLength[dword_7899C0.field], 70.0f, 0, 1024, sub_2D1B80, 2);
    sub_781A0();
    sub_77110(menu, 0);
    sub_77320(dword_7BB1E8, 52.0f);
    sub_77140(dword_7BB1E8);
    sub_75E70();
    sub_74A00(0, sub_3D7B0(865), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_74A00(3, sub_3D7B0(3767), 0, 0);
    dword_7899C0.page = (KeyboardPage *)menu;
}

static void sub_2D1CE0(Date *date, unsigned int time)
{
    unsigned int days = time / 86400;
    unsigned int months = days / 31;
    unsigned int years;

    date->day = days - months * 31;
    years = months / 12;
    date->month = months - years * 12;
    date->year = years;
    if (date->year < 1000)
        date->year += 2000;
}

void sub_2D1D40(void)
{
    sub_2D1CE0(&dword_7899C0.today, dateNow());
}

void sub_2D1D60(Menu *menu)
{
    playSound(3358);
    dword_7899C0.field = menu->item;
    dword_7899C0.field2 = menu->item;
    sub_7D030(dword_7899C0.text[dword_7899C0.field], dword_7899C0.text[dword_7899C0.field], dword_7899C0.text[dword_7899C0.field], dword_7899C0.text[dword_7899C0.field]);
    if (menu->item == 0)
        dword_7899C0.page->flags |= 0x4000;
    else
        dword_7899C0.page->flags &= ~0x4000;
    sub_746D0(dword_7899C0.page);
    dword_75F7F8 = off_52466C;
    sub_77400(menu->parent, off_52464C);
    dword_7899C0.page->maxLength = dword_7899C0.maxLength[dword_7899C0.field];
    dword_7899C0.page->text = dword_7899C0.text[dword_7899C0.field];
    dword_7899C0.page->length = sub_40650(dword_7899C0.page->text);
}

/* first page: two fields that must not be empty */
static __forceinline int isEmpty(char *s)
{
    if (strlen(s) > 0)
        return 0;
    return 1;
}

void sub_2D1E60(Menu *menu)
{
    dword_7899C0.bad = 0;
    dword_7899C0.bad |= isEmpty(dword_7899C0.text[0]);
    dword_7899C0.bad |= isEmpty(dword_7899C0.text[1]) << 1;
    if (menu->item == 9)
        sub_74950(menu, 0, sub_3D7B0(6694));
    else
        sub_74950(menu, 0, sub_3D7B0(865));
    if (dword_7899C0.bad > 0)
        menuFindItem(menu, 9)->flags |= 1;
    else
        menuFindItem(menu, 9)->flags &= ~1;
}

/* screen: the first part of the form (guess) */
void sub_2D1F20(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(1177), 80.0f, 0, debugNull);
    sub_79D60(sub_3D7B0(661), 0, 0x404, 0.0f, 0, 0);
    sub_79710(0);
    sub_79D60(sub_3D7B0(1178), 0, 0x400, 0.0f, sub_2D1D60, sub_2D1040);
    sub_79D60(sub_3D7B0(1179), 1, 0x400, 0.0f, sub_2D1D60, sub_2D1210);
    sub_79710(1);
    sub_79D60(sub_3D7B0(1187), 9, 0x8400, 0.0f, debugNull, 0);
    sub_77110(menu, dword_7899C0.field2);
    sub_74A00(0, sub_3D7B0(865), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_77320(dword_7BB1E8, 20.0f);
    sub_77140(dword_7BB1E8);
    sub_75E70();
}

void sub_2D2060(Menu *menu)
{
    int i;

    dword_7899C0.field = 0;
    dword_7899C0.field2 = 0;
    sub_75B70(0, sub_3D7B0(6755), 0.0f, 0, 0);
    sub_78E50(menu, off_52464C, 2);
    sub_78E50(menu, off_52466C, 2);
    sub_77400(menu, off_52466C);
    sub_75E70();
    for (i = 0; i < 5; i++)
        dword_7899C0.text[i][0] = 0;
    dword_7899C0.maxLength[0] = 16;
    dword_7899C0.maxLength[1] = 12;
    sub_7D010();
}

void sub_2D69B0(Menu *menu)
{
    playSound(3358);
    dword_7899C0.field = menu->item;
    dword_7899C0.field2 = menu->item;
    sub_7D030(dword_7899C0.text[dword_7899C0.field], dword_7899C0.text[dword_7899C0.field], dword_7899C0.text[dword_7899C0.field], dword_7899C0.text[dword_7899C0.field]);
    if (menu->item == 0)
        dword_7899C0.page->flags |= 0x4000;
    else
        dword_7899C0.page->flags &= ~0x4000;
    dword_75F7F8 = off_52463C;
    sub_77400(menu->parent, off_52464C);
    sub_746D0(dword_7899C0.page);
    dword_7899C0.page->maxLength = dword_7899C0.maxLength[dword_7899C0.field];
    dword_7899C0.page->text = dword_7899C0.text[dword_7899C0.field];
    dword_7899C0.page->length = sub_40650(dword_7899C0.page->text);
}

/* screen: the registration form */
void sub_2D6AB0(Menu *menu)
{
    sub_75B70(0, "", 95.0f, 0, debugNull);
    sub_79D60(sub_3D7B0(1177), 0, 0x2404, 0.0f, 0, 0);
    sub_79710(0);
    sub_79D60(sub_3D7B0(1178), 0, 0x400, 0.0f, sub_2D69B0, sub_2D1040);
    sub_79D60(sub_3D7B0(1179), 1, 0x400, 0.0f, sub_2D69B0, sub_2D1210);
    sub_79D60(sub_3D7B0(1181), 3, 0x400, 0.0f, sub_2D69B0, sub_2D1040);
    sub_79D60(sub_3D7B0(1182), 5, 0x400, 0.0f, sub_2D1330, sub_2D14C0);
    sub_79D60(sub_3D7B0(1183), 6, 0x400, 0.0f, 0, 0);
    sub_7D480(0, 0.0f);
    debugNull(menu);
    sub_79D60(sub_3D7B0(1184), 4, 0x400, 0.0f, sub_2D69B0, sub_2D1040);
    sub_79D60(sub_3D7B0(1185), 7, 0x400, 0.0f, 0, 0);
    sub_7D480(0, 0.0f);
    menuAddOption((int)sub_3D7B0(862));
    menuAddOption((int)sub_3D7B0(863));
    sub_75430(sub_71630(), 1);
    sub_79D60(sub_3D7B0(1186), 8, 0x400, 0.0f, 0, 0);
    sub_7D480(0, 0.0f);
    menuAddOption((int)sub_3D7B0(862));
    menuAddOption((int)sub_3D7B0(863));
    sub_75430(sub_71630(), 1);
    sub_79710(1);
    sub_79D60(sub_3D7B0(1187), 9, 0x8400, 0.0f, sub_2D1B40, 0);
    sub_77110(menu, dword_7899C0.field2);
    sub_74A00(0, sub_3D7B0(865), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_77320(dword_7BB1E8, 3.0f);
    sub_77140(dword_7BB1E8);
    sub_75E70();
}
