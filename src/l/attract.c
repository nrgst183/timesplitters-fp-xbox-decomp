#include <stdio.h>
#include <string.h>
#include "front.h"
#include "texture.h"
#include "draw.h"
#include "menu.h"
#include "net.h"
#include "sound.h"
#include "text.h"
#include "profile.h"
#include "level.h"
#include "system.h"
#include "pak.h"
#include "game.h"
#include "editor.h"
#include "screen.h"
#include "maths.h"
#include "dirBrowser.h"
#include "title.h"
#include "panels.h"
#include "loading.h"
#include "uicalls.h"
#include "animcalls.h"
#include "menucalls.h"
#include "gamecalls.h"


extern char byte_75FCF8[], byte_78A700[];
extern float flt_78AEEC;
extern int dword_761400;
extern MenuDef off_4E92C4[], off_523940[], off_5244E8[], off_5244F8[], off_524548[], off_524558[];
void sub_3A710(char *);
void sub_19E2F0(Menu *menu);
void sub_2C3240(int left, int right, int y, float alpha);
void sub_2EDB60(float x, float y, float width, char *text, float alpha);
void sub_2CFFD0(Menu *menu, MenuItem *item, Rect *r);
void sub_2D02A0(Menu *menu);
void sub_2D02D0(Menu *menu);
void sub_2D0380(Menu *menu);
void sub_2D03B0(Menu *menu);
void sub_2D0A60(Menu *menu);
void sub_2DB480(char *path);
void sub_2DB4F0(void);
void sub_32B090(Menu *menu, void *done, void *cancel, int a);
void sub_2DA0E0(int texture);
extern Vec3  dword_7B0D00, dword_7B0D0C;                /* place and direction of the view, src/c/view.c */
extern float dword_7B0D18, dword_7B0D1C;
extern float dword_78AE04, dword_78ADF8;                /* seconds; a value that goes from 0 to 1 in 33 seconds */
extern int   dword_5246E0;

/* title sequence, loading picture and other small screens */


extern float dword_761408;
extern float dword_78ADFC;          /* and its time */
extern int   dword_5246F8;          /* loading picture */
extern int dword_7613FC, dword_7613F8, dword_7613E0;
extern char  unk_78A080[];
extern int   unk_75F7F0;
extern MenuDef off_5246E8[], off_524518[], off_524498[];
extern int   dword_78A120;
extern float dword_78AEB4;
extern MenuDef off_4E9494[], off_523920[], off_524508[], off_524528[], off_524538[];
void  sub_1B2820(char own);
void sub_2D0680(Menu *menu), sub_2D06A0(Menu *menu), sub_2D06C0(Menu *menu), sub_2D0F20(Menu *menu), sub_2D0880(Menu *menu), sub_2D08A0(Menu *menu), sub_2D0980(Menu *menu);

void menuApplyPendingFlags(Menu *);
void  sub_2DA440(void), sub_2D8630(char *, int, int), sub_2D8880(void);
void  debugNull();
void sub_2DB4B0(void), sub_2DB4D0(void);
void sub_71B60(int, float, float);
void  sub_2CF240(void), sub_2CEAC0(Menu *menu, MenuItem *item, Rect *rect);
void  sub_2DA7A0(void);
void  sub_2BEA80(void);         /* start the attract mode */
void sub_19A910(Menu *menu);

void sub_2CF120(void)
{
    sub_75B70(0x100, sub_3D7B0(657), 70.0f, 0, sub_361710);
    sub_71BE0(1, 2.0f, 2.0f);
    sub_795B0(3.0f);
    sub_79D60(0, dword_7613F8, 0x8004, 20.0f, 0, sub_2CEAC0);
    sub_795F0();
    sub_79710(1);
    sub_78050(42.0f, 0);
    sub_795F0();
    sub_79D60(sub_3D7B0(unk_521A18[dword_7613F8].name), -1, 0x4C04, 0, 0, 0)->font = 21;
    sub_795F0();
    sub_781A0();
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_2CF210(Menu *menu)
{
    dword_7613F8 = menu->item;
    sub_79B70(dword_7613E4, off_524498);
}

void sub_2CF450(Menu *menu)
{
    dword_7613F8 = menu->item;
}

void sub_2CF470(Menu *menu)
{
    sub_75B70(0xA000, sub_3D7B0(1038), 94.8f, sub_2CF210, 0);
    sub_71B60(1, 1.5f, 1.5f);
    sub_71C50(0x30000);
    sub_2CF240();
    sub_795B0(0.3f);
    menu->item = dword_7613F8;
    sub_74460(menu, menu->item, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

Menu *sub_2CF4F0(void)
{
    return dword_7613E4;
}

void sub_2CF500(Menu *menu)
{
    sub_75B70(0x20000, "", 45.0f, 0, 0);
    sub_75400(menu);
    sub_79D60("", -1, 0x4000, 77.0f, 0, 0);
    menu->unk60 = 12.0f;
    menu->unk64 = -100.0f;
}

void sub_2CF560(void)
{
    dword_78A120 = sub_2DB880((float *)&dword_78AEB4);
}

/* progress bar in the middle of an item */
void sub_2CF580(Menu *menu, MenuItem *item, Rect *r)
{
    if (dword_78A120 == 2) {
        int x = (int)((r->x1 - r->x0 - 100.0f) * 0.5f + r->x0);
        int y = (int)((r->y1 - r->y0 - 20.0f) * 0.5f + r->y0);
        sub_1EFB0(x, y, (int)(x + dword_78AEB4 * 100.0f), y + 20, 0x1836607F);
        sub_1B090(x, y, x + 100, y, 0x7F7F7F7F);
        sub_1B090(x, y, x, y + 20, 0x7F7F7F7F);
        sub_1B090(x, y + 20, x + 100, y + 20, 0x7F7F7F7F);
        sub_1B090(x + 100, y, x + 100, y + 20, 0x7F7F7F7F);
    }
}

void sub_2CF650(Menu *menu)
{
    sub_75B70(0x20000, 0, 30.0f, 0, 0);
    sub_71B10(1, 1.5f, 1, 1);
    sub_79D60("", -1, 0x29000, 16.0f, 0, sub_2CF580);
    sub_7D480(0x20000, 0.0f);
    menu->unk60 = 60.0f;
    menu->unk64 = 60.0f;
    sub_75E70();
}

void sub_2CF720(void)
{
    if (!sub_2DB730())
        sub_79B70(dword_7613E4, off_524568);
}

/* icons of a map in the directory browser: what it holds */
static struct { int on, icon; } dword_75FAF8[10];

/* two rows of five icons, returns where they end */
static float sub_2CF980(float height, float x0, float y, int flags, int holds, int known, int shade, int on, int off)
{
    float half = height * 0.5f;
    float width = ((half * 0.75f) * dword_7BA030) * dword_7BA038;
    float gap = (dword_7BA038 * 0.2f) * dword_4C0460;
    float x = x0;
    Rect  box;
    int   i;

    if (known) {
        dword_75FAF8[0].on = flags & 2;
        dword_75FAF8[0].icon = texGetId(679);
        dword_75FAF8[1].on = flags & 4;
        dword_75FAF8[1].icon = texGetId(680);
        dword_75FAF8[2].on = holds & 8;
        dword_75FAF8[2].icon = texGetId(309);
        dword_75FAF8[3].on = holds & 0x10;
        dword_75FAF8[3].icon = texGetId(310);
        dword_75FAF8[4].on = holds & 0x10000;
        dword_75FAF8[4].icon = texGetId(316);
        dword_75FAF8[5].on = holds & 0x20;
        dword_75FAF8[5].icon = texGetId(313);
        dword_75FAF8[6].on = holds & 0x40;
        dword_75FAF8[6].icon = texGetId(312);
        dword_75FAF8[7].on = holds & 0x800;
        dword_75FAF8[7].icon = texGetId(315);
        dword_75FAF8[8].on = holds & 0x8000;
        dword_75FAF8[8].icon = texGetId(319);
        dword_75FAF8[9].on = holds & 4;
        dword_75FAF8[9].icon = texGetId(325);
    } else {
        dword_75FAF8[0].on = 0;
        dword_75FAF8[0].icon = texGetId(679);
        dword_75FAF8[1].on = 0;
        dword_75FAF8[1].icon = texGetId(680);
        dword_75FAF8[2].on = 0;
        dword_75FAF8[2].icon = texGetId(309);
        dword_75FAF8[3].on = 0;
        dword_75FAF8[3].icon = texGetId(310);
        dword_75FAF8[4].on = 0;
        dword_75FAF8[4].icon = texGetId(316);
        dword_75FAF8[5].on = 0;
        dword_75FAF8[5].icon = texGetId(313);
        dword_75FAF8[6].on = 0;
        dword_75FAF8[6].icon = texGetId(312);
        dword_75FAF8[7].on = 0;
        dword_75FAF8[7].icon = texGetId(315);
        dword_75FAF8[8].on = 0;
        dword_75FAF8[8].icon = texGetId(319);
        dword_75FAF8[9].on = 0;
        dword_75FAF8[9].icon = texGetId(325);
    }
    box.y0 = y;
    y += half;
    box.y1 = y;
    for (i = 0; i < 5; i++) {
        box.x0 = x + gap;
        x += width;
        box.x1 = x - gap;
        sub_2BF2C0(&box, dword_75FAF8[i].icon, shade, dword_75FAF8[i].on ? on : off);
    }
    x = x0;
    box.y0 = y;
    box.y1 += half;
    for (; i < 10; i++) {
        box.x0 = x + gap;
        x += width;
        box.x1 = x - gap;
        sub_2BF2C0(&box, dword_75FAF8[i].icon, shade, dword_75FAF8[i].on ? on : off);
    }
    return width * 5.0f + x0;
}

/* name, author and rating (guess) of a map, returns where its text begins */
static float sub_2CFD00(int off, DirEntry *entry, Rect *r, int colour, int shadow, int unused, int shade)
{
    float y = r->y0;
    int   flags = entry->flags, holds = entry->unk40;
    float x, width;
    char *text;
    int  *dark = &unused;       /* whatever took the address is compiled out, but the argument is still passed */

    x = sub_2CF980(r->y1 - r->y0, r->x0, y, flags, holds, 1, shade, colourScaleAlpha(colour, flt_78AEEC * flt_78AEEC), off);
    textSetFont(3);
    width = r->x1 - x - dword_7BA038;
    y = (r->y1 + r->y0) * 0.5f - flt_7E7264 * 2.0f;
    sub_40A40(entry->name, width, 0, 1);
    sub_41E30(x, y, entry->name, colour, shadow);
    textSetScale(1.0f, 1.0f, 1.0f);
    y += flt_7E7264;
    textSetFont(18);
    text = strFormat("%s : %s", sub_3D7B0(93), (char *)entry + 0x48);
    sub_40A40(text, width, 0, 1);
    sub_41E30(x, y, text, colour, shadow);
    textSetScale(1.0f, 1.0f, 1.0f);
    y += flt_7E7264;
    sub_3D7F0(text, sub_3D7B0(94), "fd", F32(entry, 0x168) + 1.0f, S32(entry, 0x16C));
    sub_40A40(text, width, 0, 1);
    sub_41E30(x, y, text, colour, shadow);
    textSetScale(1.0f, 1.0f, 1.0f);
    return x;
}

/* the same for a directory: only the name */
static float sub_2CFEF0(Rect *r, int off, int shade, int colour, DirEntry *entry, int shadow)
{
    float y = r->y0;
    float x, width;

    x = sub_2CF980(r->y1 - r->y0, r->x0, y, 0, 0, 0, shade, colourScaleAlpha(colour, flt_78AEEC * flt_78AEEC), off);
    width = r->x1 - x - dword_7BA038;
    textSetFont(3);
    y = ((r->y1 + r->y0) * 0.5f) - flt_7E7264 * 2.0f;
    sub_40A40(entry->name, width, 0, 1);
    sub_41E30(x, y, entry->name, colour, shadow);
    textSetScale(1.0f, 1.0f, 1.0f);
    return x;
}

/* the selected entry of the directory browser */
void sub_2CFFD0(Menu *menu, MenuItem *item, Rect *r)
{
    int   colour = colourScaleAlpha(0x7878787F, menu->alpha);
    int   shadow = colourScaleAlpha(0x1E1E1E7F, menu->alpha);
    int   off = colourScaleAlpha(0x2828287F, flt_78AEEC * flt_78AEEC * menu->alpha);
    int   dark = colourScaleAlpha(0x0505057F, flt_78AEEC * flt_78AEEC * menu->alpha);
    int   shade = ((int)(menu->alpha * 64.0f) & 0xFF) | 0x7F7F7F00;
    float x;
    DirLevel *level;
    int   i;

    if (!sub_2DB450()) {
        level = sub_2DB830();
        i = sub_2DB870();
        if (level->entry[i].type == 0) {
            x = sub_2CFEF0(r, off, shade, colour, &level->entry[i], shadow);
            if (flt_78AEEC > 0.0f) {
                flt_78AEEC -= 0.02f;
                if (flt_78AEEC < 0.0f)
                    flt_78AEEC = 0.0f;
            }
        } else {
            x = sub_2CFD00(off, &level->entry[i], r, colour, shadow, dark, shade);
            if (flt_78AEEC < 1.0f) {
                flt_78AEEC += 0.02f;
                if (flt_78AEEC > 1.0f)
                    flt_78AEEC = 1.0f;
            }
        }
        sub_2EDB60(x, r->y1 - flt_7E7264 * 2.0f, r->x1 - x, (char *)&level->entry[i] + 0x68, flt_78AEEC * flt_78AEEC * menu->alpha);
    } else
        flt_78AEEC = 0.0f;
}

void sub_2D01C0(Menu *menu)
{
    sub_75B70(0, 0, 92.0f, 0, 0);
    sub_79D60(0, -1, 4, 23.0f, 0, sub_2CFFD0);
    sub_2ED7B0();
    flt_78AEEC = 0.0f;
    sub_77140(dword_7BB1E8);
    menu->unk64 = 59.0f;
    sub_75E70();
}

void sub_2D0220(Menu *menu)
{
    sub_75B70(0x40000000, sub_3D7B0(6926), 0.0f, 0, 0);
    sub_78E50(menu, off_5244E8, 2);
    sub_78E50(menu, off_5244F8, 2);
    sub_77400(menu, off_5244E8);
    sub_75E70();
}

void sub_2D0280(Menu *menu)
{
    sub_79B70(dword_7613E4, off_4E9494);
}

void sub_2D02A0(Menu *menu)
{
    MapHeader *map = sub_32A5B0(g_mapData, 0xC77668);

    strncpy(byte_783F00, map->name, 32);
    sub_7A7A0(menu);
}

void sub_2D02D0(Menu *menu)
{
    MapHeader *map = sub_32A5B0(g_mapData, 0xC77668);

    strncpy(map->name, byte_783F00, 32);
    sub_79B70(dword_7613E4, off_524548);
}

void sub_2D0310(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(651), 0.0f, 0, 0);
    sub_71E20();
    sub_7D090(menu, byte_783F00, 32, 50.0f, 0, 0, sub_2D02D0, sub_2D02A0);
}

void sub_2D0360(Menu *menu)
{
    sub_79B70(dword_7613E4, off_524528);
}

void sub_2D0380(Menu *menu)
{
    MapHeader *map = sub_32A5B0(g_mapData, 0xC77668);

    strncpy(byte_783E00, map->text, 224);
    sub_7A7A0(menu);
}

void sub_2D03B0(Menu *menu)
{
    MapHeader *map = sub_32A5B0(g_mapData, 0xC77668);

    strncpy(map->text, byte_783E00, 224);
    sub_79B70(dword_7613E4, off_524548);
}

void sub_2D03F0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(652), 0.0f, 0, 0);
    sub_71E20();
    sub_7D090(menu, byte_783E00, 224, 50.0f, 0, 0, sub_2D03B0, sub_2D0380);
}

void sub_2D0440(Menu *menu)
{
    sub_79B70(dword_7613E4, off_524538);
}

/* name and description of a map */
void sub_2D0460(Menu *menu)
{
    MapHeader *map;

    sub_75B70(0x8000, sub_3D7B0(6925), 60.0f, 0, sub_2D06A0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(650), -1, 0x30006, 0.0f, 0, 0);
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(651), -1, 0x30000, 0.0f, sub_2D0360, 0);
    sub_79D60(sub_3D7B0(652), -1, 0x30000, 0.0f, sub_2D0440, 0);
    map = sub_32A5B0(g_mapData, 0xC77668);
    strncpy(byte_783F00, map->name, 32);
    strncpy(byte_783E00, map->text, 224);
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(653), -1, 0x30002, 0.0f, sub_2D0280, 0);
    sub_771D0(dword_7BB1E8);
    sub_77140(dword_7BB1E8);
}

void sub_2D05A0(Menu *menu)
{
    sub_2DB220(1);
    sub_2DB480(byte_78A700);
    sub_79B70(dword_7613E4, off_524508);
}

void sub_2D05D0(Menu *menu)
{
    dword_7613FC = 1;
    sub_2DB4D0();
    sub_2DB220(1);
    sub_2DB4B0();
    sub_79B70(dword_7613E4, off_524518);
}

void sub_2D0600(Menu *menu)
{
    if (dword_7613FC == 1) {
        dword_7613FC = 0;
        sub_2DB4F0();
    }
    sub_7A7A0(menu);
}

void sub_2D0620(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6928), 0.0f, 0, 0);
    sub_7D090(menu, byte_78A700, 31, 50.0f, 0, 0, sub_2D05A0, sub_361710)->unk224[1] ^= 2;
}

void sub_2D0680(Menu *menu)
{
    byte_78A700[0] = 0;
    sub_79B70(dword_7613E4, off_524558);
}

void sub_2D06A0(Menu *menu)
{
    sub_32B090(dword_7613E4, off_524548, off_524568, 0);
}

void sub_2D06C0(Menu *menu)
{
    sub_2DB220(0);
    sub_79B70(dword_7613E4, off_524508);
}

void sub_2D06E0(Menu *menu)
{
    dword_78AD2C = 8;
    sub_79B70(dword_7613E4, off_5236DC);
}

/* screen: register now, later or read more (guess) */
void sub_2D0760(Menu *menu)
{
    sub_1B2820(0);
    sub_75B70(0xA000, sub_3D7B0(6924), 40.0f, 0, 0);
    menu->unk218 = 9;
    sub_71C50(0x30200);
    sub_71B10(1, 2.0f, 1, 1);
    sub_79D60(sub_3D7B0(6924), 0, 0x32404, 0.0f, 0, 0);
    sub_79710(0);
    if (sub_31FE0() == 0)
        sub_79D60(sub_3D7B0(6925), -1, 0x32000, 0.0f, sub_2D06A0, 0);
    sub_79D60(sub_3D7B0(6926), -1, 0x32000, 0.0f, sub_2D06C0, 0);
    sub_79D60(sub_3D7B0(6928), -1, 0x32000, 0.0f, sub_2D0680, 0);
    dword_78A120 = 0;
    dword_78AEB4 = 0.0f;
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_2D0880(Menu *menu)
{
    dword_78AD2C = 10;
    sub_79B70(dword_7613E4, off_5236DC);
}

void sub_2D08A0(Menu *menu)
{
    sub_79B70(dword_7613E4, off_523920);
}

void sub_2D08C0(Menu *menu)
{
    sub_75B70(0x800A000, sub_3D7B0(1034), 45.0f, 0, 0);
    menu->unk218 = 9;
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x32200);
    sub_79D60(sub_3D7B0(1039), -1, 0, 0.0f, sub_2D08A0, 0);
    sub_79D60(sub_3D7B0(1040), -1, 0, 0.0f, sub_2D0880, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_2D0980(Menu *menu)
{
    sub_79C00(dword_7613E4);
    sub_79B70(dword_7613E4, off_4E92C4);
}

void sub_2D09A0(Menu *menu)
{
    sub_71B10(1, 2.0f, 1, 1);
    sub_75B70(0x8000, 0, 65.0f, 0, 0);
    sub_79D60(sub_3D7B0(90), -1, 0x30804, 0.0f, 0, 0);
    sub_79710(1);
    sub_79D60(sub_3D7B0(6041), 0, 0x32000, 0.0f, sub_2D0980, 0);
    sub_79D60(sub_3D7B0(6042), 1, 0x32000, 0.0f, sub_2D0970, 0);
    sub_77110(menu, 1);
    sub_771D0(dword_7BB1E8);
}

/* the main menu */
void sub_2D0BE0(Menu *menu)
{
    float gap;

    sub_2C3300();
    sub_75B70(0, sub_3D7B0(870), 47.0f, sub_2D0A60, sub_2BEA80);
    if (g_language == 4 || g_language == 1)
        gap = 2.0f;
    else
        gap = 2.5f;
    sub_71B10(1, gap, 1, 1);
    sub_71C50(0x32200);
    menu->unk218 = 9;
    sub_79D60(sub_3D7B0(dword_5236C4 == 2 ? 1031 : 1030), 0, 0x30000, 0.0f, 0, 0);
    if (dword_5236C4 > 2) {
        sub_71730(sub_71630(), (int)sub_3D7B0(5806));
        sub_71C70(sub_71630(), 1);
    } else
        sub_71730(sub_71630(), (int)sub_3D7B0(5794));
    sub_79D60(sub_3D7B0(1028), 1, 0x30000, 0.0f, 0, 0);
    sub_71730(sub_71630(), (int)sub_3D7B0(5795));
    sub_79D60(sub_3D7B0(1035), 2, 0x30000, 0.0f, 0, 0);
    if (dword_5236C4 > 1) {
        sub_71730(sub_71630(), (int)sub_3D7B0(5807));
        sub_71C70(sub_71630(), 1);
    } else
        sub_71730(sub_71630(), (int)sub_3D7B0(5796));
    sub_79D60(sub_3D7B0(92), 3, 0x30800, 0.0f, 0, 0);
    sub_71730(sub_71630(), (int)sub_3D7B0(5798));
    sub_79D60(sub_3D7B0(875), 4, 0x30000, 0.0f, 0, 0);
    sub_71730(sub_71630(), (int)sub_3D7B0(5799));
    sub_79D60(sub_3D7B0(986), 5, 0x30000, 0.0f, 0, 0);
    sub_71730(sub_71630(), (int)sub_3D7B0(5800));
    sub_79D60(sub_3D7B0(1033), 6, 0x30000, 0.0f, 0, 0);
    sub_71730(sub_71630(), (int)sub_3D7B0(5801));
    sub_79D60(sub_3D7B0(1034), 7, 0x30000, 0.0f, 0, 0);
    sub_71730(sub_71630(), (int)sub_3D7B0(5803));
    if (dword_761400 >= 0 && dword_761400 <= 7)
        sub_77110(menu, dword_761400);
    sub_771D0(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(3752), 0, 0);
}

void sub_2D0F20(Menu *menu)
{
    frontGoto(menu, 213);
}

void sub_2D0F40(Menu *menu) { sub_19A910(menu); }

void sub_2D0F50(Menu *menu)
{
    sub_71B10(1, 2.0f, 1, 1);
    sub_75B70(0, sub_3D7B0(55), 81.0f, 0, 0);
    sub_71BE0(1, 2.0f, 5.0f);
    sub_780E0(44.0f, 0);
    sub_79D60(sub_3D7B0(54), -1, 0xC84, 0.0f, 0, 0);
    sub_781A0();
    sub_78540();
    sub_79D60(sub_3D7B0(6920), 0, 0x32400, 0.0f, sub_2D0F20, 0);
    sub_79D60(sub_3D7B0(6923), 1, 0x32400, 0.0f, sub_361710, 0);
    menu->unkA0 = 0.0f;
    menu->unkA4 = 0.0f;
    sub_771D0(dword_7BB1E8);
}

void sub_2D2100(Menu *menu)
{
    sub_79C00(dword_7613E4);
    sub_79C00(dword_7613E4);
}

void sub_2D2150(Menu *menu)
{
    frontGoto(menu, 81);
}

int *sub_2D2160(void)
{
    return &unk_75F7F0;
}

void sub_2D2170(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(304), 0.0f, 0, 0);
    sub_7D090(menu, (char *)&unk_75F7F0, 8, 50.0f, 0, 0, sub_2D2150, sub_19E2F0);
    sub_75E70();
}

void sub_2D21C0(Menu *menu)
{
    sub_3A710(byte_75FCF8);
    frontGoto(menu, 61);
}

void sub_2D21E0(Menu *menu)
{
    frontGoto(menu, 60);
}

void sub_2D21F0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(311), 0.0f, 0, 0);
    sub_7D090(menu, byte_75FCF8, 15, 50.0f, 0, 0, sub_2D21C0, sub_2D21E0)->unk224[1] |= 0x810;
    sub_75E70();
}

int sub_2D2250(void)
{
    return dword_7613E0;
}

/* one picture of the menus in front of the title sequence */
void sub_2D2930(void)
{
    float dt = (1.0f / (float)dword_4E8CEC) * dword_4E7948;
    float width = (float)dword_4E8CF0 * dword_4C0460;
    float left = ((float)dword_4E8CF0 - width) * 0.5f;
    int   i;

    for (i = 0; i < dword_5236C4; i++) {
        dword_7BA9E0 = i;
        sub_70FD0(left, 0.0f, left + width, (float)dword_4E8CF4);
        sub_70F90(left, 0.0f, left + width, (float)dword_4E8CF4);
    }
    dword_7BA9E0 = 0;
    dword_7B0D00.x = 0.0f;
    dword_7B0D00.y = 0.0f;
    dword_7B0D00.z = 0.0f;
    dword_7B0D0C.x = 0.0f;
    dword_7B0D0C.y = 0.0f;
    dword_7B0D0C.z = 1.0f;
    dword_7B0D18 = 0.0f;
    dword_7B0D1C = 0.0f;
    dword_78AE04 += dt;
    dword_78ADF8 += dt * 0.03f;
    if (dword_78ADF8 > 1.0f)
        dword_78ADF8 -= 1.0f;
    if (dword_79094C == 101 || dword_79094C == 106 || dword_79094C == 107) {
        if (dword_79094C != 107)
            sub_2DA0E0(dword_5246E0);
        sub_56F30();
    }
    sub_7A7B0(dword_7613E4);
    sub_55D80((Camera *)unk_78A080);
    sub_56050(0, 0, dword_4E8CF0, dword_4E8CF4);
}

void sub_2D2AE0(void)
{
    float z;

    sub_19D70(1);
    sub_55D80((Camera *)unk_78A080);
    sub_56050(0, 0, dword_4E8CF0, dword_4E8CF4);
    z = dword_4D1920 + 8355841.0f;
    sub_55E70(z, 0.0f - z, 256.0f);
    sub_56080();
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    if (dword_79094C == 101 || dword_79094C == 106 || dword_79094C == 107)
        sub_2DA7A0();
    debugNull();
    sub_78950(dword_7613E4, 0);
}

int sub_2D74B0(int buttons)
{
    int i;

    for (i = 0; i < 4; i++)
        if (padIsPresent(i) && (buttons & padGetButtonsRaw(i)))
            return 1;
    return 0;
}

void sub_2D74F0(void)
{
    dword_761408 = 0.0f;
    dword_78AE00 = 0;
    dword_78ADFC = 0.0f;
    sub_2BD970(&dword_789834->logo);
}

void sub_2D7520(Menu *menu)
{
    dword_761408 += dword_4E7948 * (1.0f / dword_4E8CEC);
    if (!sub_71DE0(menu) && dword_761408 > 0.25f)
        sub_2BEA80();
}

void sub_2D7580(Menu *menu)
{
    sub_75B70(0, 0, 70.0f, 0, 0);
    menu->flags = (menu->flags & ~2) | 0x40;
}

void sub_2D75B0(void)
{
    dword_78ADFC += dword_4E7948 * (1.0f / dword_4E8CEC);
    switch (dword_78AE00) {
    case 0:
        sub_74B10(dword_7613E4);
        if (sub_2D74B0(0x280)) {
            dword_78AE00 = 2;
            sub_79860(dword_7613E4, off_5246E8, -1);
        } else if (dword_78ADFC >= 5.75f) {
            sub_21780(3368);
            dword_78AE00 = 1;
            sub_79860(dword_7613E4, off_5246E8, -1);
        }
        break;
    case 1:
        if (sub_2D74B0(0x280) || dword_78ADFC >= 6.2f) {
            sub_428D0();
            dword_78AE00 = 2;
        }
    case 2:
        menuApplyPendingFlags(dword_7613E4);
        break;
    }
}

void sub_2D7AE0(Menu *menu)
{
    int x = (int)menu->unkE4;
    int y = (int)menu->unkE8;
    int x1 = (int)(menu->unkEC - 2.0f);
    int y1 = (int)(menu->unkF0 - 2.0f);
    float radius = menu->unkB4 < 64.0f ? menu->unkB4 * 0.5f : 32.0f;

    sub_2D76B0(x, y, x1, y1, (int)radius, menu->alpha);
}

void sub_2D8060(Menu *menu)
{
    float alpha = menu->alpha;
    int x0 = (int)menu->unkE4;
    int y0 = (int)menu->unkE8;
    int x1 = (int)(menu->unkEC - 2.0f);
    int y1 = (int)(menu->unkF0 - 2.0f);
    float size;

    if (menu->unkB4 < 70.4f)
        size = menu->unkB4 * 0.5f - 1.0f;
    else
        size = 32.0f;
    sub_2D7F90(x0, y0, x1, y1, (int)size, alpha);
}

float sub_2D8440(int players)
{
    return players > 1 ? 0.18f : 0.1375f;
}

void sub_2D85D0(Menu *menu)
{
    float width = 1.5f - (1.0f - dword_789834->fade) * 15.0f + 19.5f;

    if (width > menu->unk64)
        sub_77320(dword_7BB1E8, width);
}

void sub_2D9300(Menu *menu)
{
    sub_2D91F0(menu);
    if (!sub_71DE0(menu) && dword_78AD2C == 5)
        sub_2C3240(20, dword_4E8CF0 - 20, (int)((1.0f - dword_789834->unk650 + 0.024f) * dword_4E8CF4), menu->alpha);
}

void sub_2D9370(Menu *menu)
{
    sub_79B70(dword_7613E4, off_523940);
}

/* picture behind the loading bar */
void sub_2D95B0(void)
{
    char name[128];
    XbtHeader *file;

    pakOpen("pak/loadbar.pak", 0, 1);
    sprintf(name, "assets/ts/textures/xbox/%s.xbt", texGetName(dword_79094C == 107 ? 398 : word_4D1AC0[dword_78AD48].texture));
    file = (XbtHeader *)pakLoadFile(name, 0, 0);
    if (file)
        sub_18A30(file, 0, &dword_5246F8);
    else
        dword_5246F8 = texGetId(822);
}

void sub_2DA720(void)
{
    sub_19650(0);
    sub_19D70(14);
    sub_1ED50(dword_5246F8);
    sub_1F090(0, 0, dword_4E8CF0, dword_4E8CF4, 0, 0, g_texTable->info[dword_5246F8].width << 4,
        g_texTable->info[dword_5246F8].height << 4, 0x7F7F7F7F);
    sub_FDD80(0, 0, dword_4E8CF0, dword_4E8CF4, 0x2828647F);
}

void sub_2DA7A0(void)
{
    Menu *menu = sub_774B0();
    char *title = 0;

    if (menu)
        title = menu->title;
    if (dword_79094C == 106 || dword_79094C == 107) {
        sub_2DA720();
    } else {
        sub_2DA440();
        sub_2D8630(textToUpper(title), 0x7F, -1);
    }
    sub_2D8880();
    if (dword_79094C != 107)
        if (dword_78AE00 == 0 || dword_78AE00 == 1)
            sub_2BDA00(&dword_789834->logo, 1.0f, 0.0f, dword_78ADFC);
}
