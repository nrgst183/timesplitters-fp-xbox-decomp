/* flags: /Ob1 */
/* Menus of the map maker for tiles and items, and what the tiles know about each other.
   /Ob1: 0x316D80 calls the small 0x316D50 in the original; without the flag it is inlined. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "game.h"
#include "text.h"
#include "maths.h"
#include "menu.h"
#include "texture.h"
#include "draw.h"
#include "actors.h"
#include "model.h"
#include "weapons.h"
#include "preview.h"
#include "maptiles.h"
#include "effects.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "mapcalls.h"


extern MenuGroup unk_52DDD4;

void  sub_3159D0(Menu *menu);

extern MenuGroup dword_52DC40[17];      /* for a story map */
extern MenuGroup dword_52DD10[9];       /* for a multiplayer map */
extern MenuGroup unk_52DD80[6];
extern MenuGroup dword_52DAC0[8];       /* of tiles, for a story map */
extern MenuGroup dword_52DB20[3];       /* for a multiplayer map */
extern int unk_52DDF0[];
extern MenuDef unk_52DE1C[1];
extern int       dword_52DA70[];
/* 24 bytes for each ItemDef.category */

int   sub_331A80(MapTile *tile);
void  sub_316FE0(Menu *menu);
float sub_32D3A0(int type, char table), sub_32D120(int item);
void  sub_309080(void), sub_3090D0(void), sub_309120(float cellW, float cellH);
PropLight dword_778CE0;          /* light of the item in the preview */

/* the item in the preview, and a second part of it */
#define PREVIEW_PROP  FIELD(Prop *, dword_7844A8, 0x4150)
#define PREVIEW_PROP2 FIELD(Prop *, dword_7844A8, 0x4154)

/* the preview fills the right half of the screen between these two lines */
#define PREVIEW_TOP    ((dword_7BA188 * 6.5f) + dword_7BA184)
#define PREVIEW_HEIGHT (((dword_7BA188 * 93.5f) + dword_7BA184) - PREVIEW_TOP - 2.0f)
#define PREVIEW_WIDTH  (dword_4E8CF0 / 2 - 1)
#define PREVIEW_X      (dword_4E8CF0 - PREVIEW_WIDTH / 2 + 3)
#define PREVIEW_Y      ((int)(PREVIEW_HEIGHT * 0.5f + PREVIEW_TOP + 4.0f))

MenuGroup *sub_315D10(void) { return (MenuGroup *)unk_52DDF0; }

/* picture of an item */
__inline int sub_315D20(int item)
{
    if (word_524F58[item].flags & 0x400)
        return texGetId(word_524F58[item].model);
    return sub_81C10(word_524F58[item].model);
}

/* menu with ten choices, texts 3411 to 3420 */
void sub_315B30(Menu *menu)
{
    sub_75B70(0x8800, 0, 40.0f, sub_3159D0, sub_361710);
    sub_71B10(2, 6.0f, 1, 1);
    sub_71C50(0x20000);
    menu->unk218 = 1;
    sub_79D60(sub_3D7B0(3411), 0, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3412), 1, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3413), 2, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3414), 3, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3415), 4, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3416), 5, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3417), 6, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3418), 7, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3419), 8, 0, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(3420), 9, 0, 0.0f, 0, 0);
    sub_77320(dword_7BB1E8, menuTop());
}

/* how many items of the first kind in a group that the loaded map has any of; 0 = it has none of the group */
int sub_315D60(int group)
{
    int result = 0;
    int i;

    for (i = 0; i < dword_52DC40[group].count; i++) {
        result = sub_32A650(g_mapData, dword_52DC40[group].items[i]);
        if (result)
            break;
    }
    return result;
}

static int sub_315DB0(MenuGroup *groups, int count, int item)
{
    int result = 1;
    int i, j;

    for (i = 0; i < count; i++) {
        MenuGroup *group = &groups[i];

        for (j = 0; j < group->count; j++)
            if (item == group->items[j])
                return result + j;
        result += group->count;
    }
    return result;
}

/* place of an item in its menu */
int sub_315E10(int item)
{
    int result = 0;

    switch (dword_7844A8->gameMode) {
    case 0:
        result = sub_315DB0(dword_52DD10, 9, item);
        break;
    case 1:
        result = sub_315DB0(dword_52DC40, 17, item);
        break;
    }
    return result;
}

/* a square in the menu with a picture, and how many of the thing there are */
void sub_315E50(float alpha, int selected, float *rect, int texture, unsigned int colour, int back, int count)
{
    float w = rect[2] - rect[0];
    float h = rect[3] - rect[1];
    float innerW = w * 0.7f;
    float innerH = h * 0.7f;
    int edge = colourScaleAlpha(0x3C50643F, alpha);
    float x = (w - innerW) * 0.5f + rect[0];
    float y = (h - innerH) * 0.5f + rect[1];
    float x1, y1;
    int label, bottom;

    if (selected == 2)
        sub_1A2E0(rect[0], rect[1], w * 0.975f + rect[0], rect[3], colourScaleAlpha(back, alpha));
    else
        sub_1A2E0(x, y, x + innerW, y + innerH, colourScaleAlpha(back, alpha));
    if (selected > 0)
        label = colourScaleAlpha(0x0A28787F, alpha);
    else
        label = colourScaleAlpha(0x05143C7F, alpha);
    colourScaleAlpha(0x1414147F, alpha);
    y1 = y + innerH;
    bottom = (int)y1;
    x1 = x + innerW;
    sub_81EC0((int)x, (int)y, (int)x1, bottom, 0, edge);
    sub_1ED50(texture);
    sub_1F090((int)x, (int)y, (int)x1, bottom, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4,
        colourScaleAlpha(colour, alpha));
    if (count) {
        char *text = strFormat("%d", count);
        int font;
        float right;

        sub_1EFB0((int)(x1 - 14.0f), (int)(y1 - 14.0f), (int)(x1 - 1.0f), (int)(y1 - 1.0f), label);
        font = textSetFont(15);
        right = x1 - 4.0f;
        right -= textWidth(text);
        sub_41DC0(right, y1 - 14.0f, text, colourScaleAlpha(0x7F7F7F80, alpha));
        textSetFont(font);
    }
}

void sub_316110(Menu *menu, MenuItem *item, float *rect)
{
    int type = item->id;
    unsigned int colour = word_524F58[type].unk04;
    float hsv[3];

    if (!sub_757E0(item)) {
        sub_154BC0(colour, hsv);
        hsv[2] *= 0.5f;
        colour = sub_154B50(hsv);
    }
    sub_315E50(menu->alpha, sub_757E0(item), rect, sub_315D20(type), colour, 0x0A0A0A20, mapCountItemsOf(type));
    if (item->flags & 1)
        sub_1A2E0(rect[0], rect[1], rect[2], rect[3], colourScaleAlpha(0x32323248, menu->alpha));
}

/* number of items of a type on a tile; -1 counts all of them, and the objects that use the tile */
int sub_316200(MapTile *tile, int type)
{
    MapItem *item;
    int i, j, count = 0;

    for (item = tile->items; item; item = item->next) {
        if (type != -1)
            count += item->type == type;
        else
            count++;
    }
    for (i = 0; i < dword_7844A8->numObjects; i++)
        for (j = 0; j < 8; j++)
            if (dword_7844A8->objects[i].target[j].tile == tile && type == -1)
                count++;
    return count;
}

int sub_3162B0(MapTile *tile)
{
    int i;

    for (i = 0; i < dword_52DAC0[4].count; i++)
        if (tile->type == dword_52DA70[i])
            return 1;
    return 0;
}

/* The tile at the other end of a link up or down. `ok` is volatile because the original stores it on the stack and never reads
   it back, which this compiler does for nothing else; what it was for is not known. */
MapTile *sub_3162E0(MapTile *tile, int kind)
{
    float step = kind == 6 ? -1.0f : 1.0f;
    TileShape *shape = tile->shape[tile->rot];
    int i;

    for (i = 0; i < shape->numLinks; i++) {
        TileLink *link = &shape->links[i];

        if (link->kind == kind) {
            MapTile *other = mapTileAt(tile->x, tile->y, link->level + tile->z + step);

            if (other) {
                volatile int ok;

                switch (kind) {
                case 5:
                    ok = !sub_331A80(other);
                    if (ok) {
                        MapTile *next = sub_3162E0(other, 5);
                        
                        if (next)
                            return next;
                        return other;
                    }
                    break;
                case 6:
                    ok = sub_331A80(other) != 0;
                    if (ok)
                        return other;
                    break;
                }
            }
        }
    }
    return 0;
}

/* finds a tile that a link of this kind can join to */
MapTile *sub_3163D0(MapTile *tile, int kind)
{
    MapTile *other = dword_78400C;
    int result = 0;
    int i;

    if (tile == other)
        other = other->next;
    for (; other; other = other->next) {
        TileShape *shape = other->shape[other->rot];

        for (i = 0; i < shape->numLinks; i++) {
            TileLink *link = &shape->links[i];

            if (link->kind == kind) {
                MapTile *held;

                for (held = dword_7844A8->held; held; held = held->next) {
                    if (tile == held) {
                        dword_7844A8->flags2 |= 0x10;
                        break;
                    }
                }
                result = sub_2F8780(tile, (int)other->x, (int)other->y, (int)(link->level + other->z), link->kind, link->side);
                if (abs((int)(other->z - dword_7844A8->floor)) > 1)
                    result = -1;
                if (dword_7844A8->flags2 & 0x10)
                    dword_7844A8->flags2 &= ~0x10;
            }
        }
        if (result != -1)
            return other;
    }
    return 0;
}

/* a tile chosen in the menu is held at the cursor */
void sub_316500(Menu *menu)
{
    if (menu->item > -1) {
        TileShape *shape = dword_783F40[menu->item];
        float x = -shape->width * 0.5f, y = -shape->depth * 0.5f;

        dword_7844A8->held = mapTileCreate(menu->item, x, y, 0, 0,
            S32(S32(dword_7844A8->unk04068[dword_529510[menu->item].unk10 - 1], 4), 0x30) - sub_311C00(menu->item));
        sub_2F79E0(5500);
        sub_2FB090(menu);
    }
}

/* draws a tile of the menu on a grid of at least 3 x 3 cells */
void sub_3165C0(Menu *menu, MenuItem *item, float *rect)
{
    int type = item->id;
    float w = rect[2] - rect[0];
    float h = rect[3] - rect[1];
    float innerW = w * 0.85f;
    float innerH = h * 0.85f;
    float cellW = innerW * 0.33333334f;
    float cellH = innerH * 0.33333334f;
    int selected = sub_757E0(item);
    MapTile *tiles = dword_78400C;
    float x, y;
    int cols, rows, i; float mx, my;
    unsigned int colour;
    MapTile tile;

    dword_78400C = 0;                   /* no tile of the map is a neighbour of this one */
    x = (w - innerW) * 0.5f + rect[0];
    y = (h - innerH) * 0.5f + rect[1];
    sub_1A2E0(x, y, x + innerW, y + innerH, colourScaleAlpha(0x0A0A0A20, menu->alpha));
    cols = dword_783F40[type]->width <= 3 ? 3 : dword_783F40[type]->width;
    rows = dword_783F40[type]->depth <= 3 ? 3 : dword_783F40[type]->depth;
    colour = colourScaleAlpha(0x3C50643F, menu->alpha);
    { float at, end; at = x;
    end = rows * cellH + y;
    for (i = 0; i <= cols; i++) {
        sub_1AFA0(at, y, at, end, colour);
        at += cellW;
    }
    }{ float at, end; end = cols * cellW + x;
    at = y;
    for (i = 0; i <= rows; i++) {
        sub_1AFA0(x, at, end, at, colour);
        at += cellH;
    }
    }
    sub_309080();
    sub_309120(cellW, cellH);
    mx = ((x - dword_783EE0) * dword_783DD4) + dword_783DD8;
    my = ((y - dword_783DC4) * dword_783F20) + dword_783CC0;
    tile.z = (float)dword_7844A8->floor;
    sub_30DE40(mx, my, dword_783F40[type], selected ? 8 : 10, &tile, menu->alpha, 0);
    if (dword_783F40[type]->height == 2 && !selected) {
        tile.z = (float)(dword_7844A8->floor - 1);
        sub_30DE40(mx, my, dword_783F40[type], 9, &tile, menu->alpha, 0);
    }
    if (item->flags & 1)
        sub_1A2E0(rect[0], rect[1], rect[2], rect[3], colourScaleAlpha(0x32323248, menu->alpha));
    sub_3090D0();
    dword_78400C = tiles;
}

/* the tile under the cursor of the menu is shown in the preview */
void sub_316920(Menu *menu)
{
    if (!sub_71DE0(menu)) {
        int type = menu->item;

        if (type > -1) {
            dword_778D34->on = 1;
            dword_778D34->distance = sub_32D3A0(type, 2);
            dword_778D34->flags = 4;
            dword_778D34->flags |= 0x50;
            sub_32F360(0);
            if (type != dword_778D34->shape) {
                sub_2F79E0(5502);
                dword_778D34->shape = type;
                sub_32D1A0(PREVIEW_X, PREVIEW_Y, 180, (int)PREVIEW_HEIGHT);
                sub_32D260(PREVIEW_X, PREVIEW_Y, PREVIEW_WIDTH, (int)PREVIEW_HEIGHT, dword_4E8CEC / 8);
                sub_32CFE0(type);
                dword_778D34->prop = (Prop *)dword_7844A8->unk04068[dword_529510[type].unk10 - 1];
                dword_778D34->prop->obj->shownParts = sub_311C00(type);
                dword_778D34->prop->obj->shownParts |= 0x2000000;
            }
            sub_32D320();
        }
    }
}

void sub_316B30(Menu *menu)
{
    if (sub_74760(menu))
        sub_32DBA0();
}

/* menu: the groups of tiles, those of a story map or those of a multiplayer map (guess) */
/* NONMATCHING: the number of groups is worked out in eax and copied to esi, ours has it in esi at once.
   difftest INCOMPLETE (seeds 1, 77, 5303: no conclusive run, instruction limit) */
void sub_316B50(Menu *menu)
{
    int count = dword_7844A8->gameMode ? 8 : 3;
    int i, j;

    sub_75B70(0x840C, 0, 50.0f, 0, sub_2FB090);
    sub_71B10(0, 0.0f, 1, 1);
    sub_71C50(0x28000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    for (i = 0; i < count; i++) {
        MenuGroup *group = dword_7844A8->gameMode ? &dword_52DAC0[i] : &dword_52DB20[i];

        sub_79460(sub_3D7B0(group->text), -1, 0, 0, 0);
        sub_78320(1, 1, 4);
        for (j = 0; j < group->count; j++)
            sub_792B0(0, group->items[j], 0, 9.6f, 12.0f, sub_316500, sub_3165C0);
        sub_78380();
        sub_783D0();
        sub_795B0(0.0f);
    }
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
}

/* another item of the same type on the map */
static MapItem *sub_316D10(MapItem *item)
{
    MapTile *tile;
    MapItem *other;

    for (tile = dword_78400C; tile; tile = tile->next)
        for (other = tile->items; other; other = other->next)
            if (other->type == item->type && other != item)
                return other;
    return 0;
}

/* the other one of a pair gets the opposite third value */
static void sub_316D50(int *from, int *to)
{
    to[0] = from[0];
    to[1] = from[1];
    if (from[2] != -1) {
        if (from[2])
            to[2] = from[2] == 1 ? 0 : -1;
        else
            to[2] = 1;
    } else {
        to[2] = -1;
    }
}

#define NEW_ITEM(type, offset) FIELD(type, &dword_7844A8->newItem, offset)

/* first settings of the item that is to be placed */
void sub_316D80(void)
{
    switch (word_524F58[dword_7844A8->newItem.type].category) {
    case 27:
    case 28:
        NEW_ITEM(float, 0x18) = 0.1f;
        NEW_ITEM(float, 0x1C) = 0.25f;
        NEW_ITEM(int, 0x24) = 0;
        NEW_ITEM(int, 0x28) = 0;
        NEW_ITEM(int, 0x20) = 42;
        NEW_ITEM(int, 0x2C) = 12;
        NEW_ITEM(int, 0x34) = 1;
        NEW_ITEM(char, 0x38) = 0;
        break;
    case 29:
        NEW_ITEM(float, 0x18) = 0.5f;
        switch (dword_7844A8->newItem.type) {
        case 50:
            NEW_ITEM(int, 0x1C) = 42;
            break;
        case 51:
            NEW_ITEM(int, 0x1C) = 16;
            break;
        case 52:
            NEW_ITEM(int, 0x1C) = 13;
            break;
        default:
            NEW_ITEM(int, 0x1C) = 35;
            break;
        }
        NEW_ITEM(int, 0x20) = 0;
        break;
    case 34:
        NEW_ITEM(int, 0x20) = 0;
        break;
    case 14:
    case 15:
    case 16:
    case 17:
        {
            Editor *e;
            MapItem *other;

            NEW_ITEM(int, 0x1C) = -1;
            NEW_ITEM(int, 0x18) = -1;
            NEW_ITEM(int, 0x20) = -1;
            e = dword_7844A8;
            other = sub_316D10(&e->newItem);
            if (other)
                sub_316D50(other->unk18, e->newItem.unk18);
        }
        break;
    case 1:
    case 2:
        NEW_ITEM(int, 0x18) = 1;
        break;
    case 8:
    case 9:
    case 19:
    case 20:
        NEW_ITEM(int, 0x18) = 0;
        NEW_ITEM(int, 0x1C) = 25;
        break;
    case 21:
        NEW_ITEM(int, 0x18) = 0;
        NEW_ITEM(int, 0x1C) = 60;
        break;
    case 24:
    case 25:
        if (dword_7844A8->newItem.type == 67) {
            NEW_ITEM(int, 0x18) = 0;
            NEW_ITEM(int, 0x20) = 0;
            NEW_ITEM(int, 0x24) = 0;
            NEW_ITEM(int, 0x28) = 3;
            NEW_ITEM(int, 0x2C) = 3;
            NEW_ITEM(int, 0x1C) = 0;
        }
        break;
    }
}

void sub_316FE0(Menu *menu)
{
    if (menu->item > -1) {
        dword_7844A8->newItem.type = menu->item;
        dword_7844A8->newItem.unk08 = 0;
        dword_7844A8->newItem.variant = -1;
        sub_316D80();
        sub_2FB090(menu);
    }
}

/* red, green and blue of a colour, 0-1 */
static void sub_317030(unsigned int colour, float *rgb)
{
    rgb[0] = (colour >> 24) * (1.0f / 255.0f);
    rgb[1] = ((colour >> 16) & 0xFF) * (1.0f / 255.0f);
    rgb[2] = ((colour >> 8) & 0xFF) * (1.0f / 255.0f);
}

/* shows an item in the preview; any other number takes it away */
void sub_3170A0(int item)
{
    if (item > -1 && item < 80) {
        float scale = 1.0f;
        int i;

        dword_778D34->on = 1;
        dword_778D34->shape = -1;
        dword_778D34->distance = 3.0f;
        dword_778D34->tile = 0;
        dword_778D34->prop = PREVIEW_PROP;
        dword_778D34->flags = 0x244;
        if (PREVIEW_PROP && sub_2FE840(item) != PREVIEW_PROP->modelNum)
            dword_778D34->prop = 0;
        if (PREVIEW_PROP && PREVIEW_PROP->modelNum != 1953)
            sub_32F360(0);
        if (item != dword_778D34->item) {
            sub_2F79E0(5502);
            dword_778D34->item = item;
            if (PREVIEW_PROP) {
                if (PREVIEW_PROP->modelNum == 1953) {
                    struct Fx *fx = (struct Fx *)PREVIEW_PROP->data;

                    if (fx) {
                        fxFree(fx);
                        S32(fx, 0x14) = 0;
                    }
                }
                propFree(PREVIEW_PROP);
                PREVIEW_PROP = 0;
            }
            if (PREVIEW_PROP2) {
                propFree(PREVIEW_PROP2);
                PREVIEW_PROP2 = 0;
            }
            sub_32D1A0(PREVIEW_X, PREVIEW_Y, 180, (int)PREVIEW_HEIGHT);
            sub_32D260(PREVIEW_X, PREVIEW_Y, PREVIEW_WIDTH, (int)PREVIEW_HEIGHT, dword_4E8CEC / 8);
        }
        if (!PREVIEW_PROP && sub_2FE840(item) != -1) {
            Vec3 pos = { 0.0f, 0.0f, 0.0f };
            Vec3 rot = { 0.0f, 0.0f, 0.0f };
            float rgb[3];
            float r, g, b;
            int model = sub_2FE840(item);

            PREVIEW_PROP = sub_A6EC0(1, model, &pos, &rot, 0, 0);
            sub_966E0(PREVIEW_PROP->obj, 1, 0.0f);
            if (word_524F58[dword_778D34->item].flags & 6)
                sub_317030(0x7F7F7F7F, rgb);
            else
                sub_317030(word_524F58[dword_778D34->item].unk04, rgb);
            r = rgb[0];
            g = rgb[1];
            b = rgb[2];
            PREVIEW_PROP->light = &dword_778CE0;
            memset(&dword_778CE0, 0, sizeof(dword_778CE0));
            r *= 2.0f;
            g *= 2.0f;
            b *= 2.0f;
            dword_778CE0.yaw[0] = 103.0f * (3.1415927f / 180.0f);
            dword_778CE0.yaw[1] = 0.0f;
            dword_778CE0.yaw[2] = 0.0f;
            dword_778CE0.pitch[0] = -133.0f * (3.1415927f / 180.0f);
            dword_778CE0.strength[0] = 8.0f;
            dword_778CE0.pitch[1] = 0.0f;
            dword_778CE0.pitch[2] = 0.0f;
            dword_778CE0.ambient.x = r * 0.4f;
            dword_778CE0.ambient.y = g * 0.4f;
            dword_778CE0.ambient.z = b * 0.4f;
            r = r * 0.75f + 0.35f;
            if (r > 1.0f)
                r = 1.0f;
            dword_778CE0.colour[0].x = r;
            g = g * 0.75f + 0.35f;
            if (g > 1.0f)
                g = 1.0f;
            dword_778CE0.colour[0].y = g;
            b = b * 0.75f + 0.35f;
            if (b > 1.0f)
                b = 1.0f;
            dword_778CE0.colour[0].z = b;
            dword_778CE0.colour[1].x = 0.0f;
            dword_778CE0.colour[1].y = 0.0f;
            dword_778CE0.colour[1].z = 0.0f;
            dword_778CE0.colour[2].x = 0.0f;
            dword_778CE0.colour[2].y = 0.0f;
            dword_778CE0.colour[2].z = 0.0f;
            if (item == 70 || item == 71) {
                model = word_524F58[item].variant[dword_784020].unk04;
                PREVIEW_PROP2 = sub_A6EC0(1, model, &pos, &rot, 0, 0);
                sub_966E0(PREVIEW_PROP2->obj, 1, 0.0f);
                PREVIEW_PROP2->light = &dword_778CE0;
            }
        }
        if (PREVIEW_PROP && !(PREVIEW_PROP->flags & 0x100)) {
            float size;

            if ((unsigned int)(item - 17) < 6)
                scale = sub_2FE780(item - 17)->scale;
            size = sub_32D120(item) * scale;
            for (i = 0; i < PREVIEW_PROP->obj->model->numMatrices; i++)
                sub_153600(&PREVIEW_PROP->obj->mtx[i * 16], size, size, size);
        }
        if (PREVIEW_PROP2 && !(PREVIEW_PROP2->flags & 0x100)) {
            scale = sub_32D120(item) * scale;
            for (i = 0; i < PREVIEW_PROP2->obj->model->numMatrices; i++)
                sub_153600(&PREVIEW_PROP2->obj->mtx[i * 16], scale, scale, scale);
        }
        sub_32D320();
    } else {
        if (PREVIEW_PROP) {
            if (PREVIEW_PROP->modelNum == 1953 && PREVIEW_PROP->data)
                fxFree((struct Fx *)PREVIEW_PROP->data);
            propFree(PREVIEW_PROP);
            PREVIEW_PROP = 0;
            if (PREVIEW_PROP2) {
                propFree(PREVIEW_PROP2);
                PREVIEW_PROP2 = 0;
            }
        }
    }
}

void sub_317750(Menu *menu)
{
    if (!sub_71DE0(menu)) {
        int item = menu->item;

        if (item > -1)
            sub_3170A0(item);
    }
}

/* has the tile set anything of this group? */
static int sub_317780(MenuGroup *group)
{
    int i, result = 0;

    for (i = 0; i < group->count; i++) {
        int item = group->items[i];

        if ((!word_524F58[item].flags & 4) || word_524F58[item].variant[dword_784020].unk00 != -1) {
            result = 1;
            break;
        }
    }
    return result;
}

void sub_3177F0(MenuGroup *group, void *callback)
{
    int i;

    if (sub_317780(group)) {
        sub_79460(sub_3D7B0(group->text), -1, 0, 0, 0);
        sub_78320(1, 1, (dword_7844A8->screen != 4) + 4);
        for (i = 0; i < group->count; i++) {
            int type = group->items[i];
            ItemDef *def = &word_524F58[type];
            void *own = (void *)dword_524BE0[def->category].unk0C;

            int (*available)(void) = dword_524BE0[def->category].allowed;

            if (!available || !available() || !own)
                own = callback;
            if (def->variant[dword_784020].unk00 != -1) {
                sub_792B0(0, type, 0, 9.6f * 0.9f, 12.0f * 0.9f, own, sub_316110);
                sub_716D0(def->help);
            }
        }
        sub_78380();
        sub_783D0();
        sub_795B0(0.0f);
    }
}

void sub_317900(int story, void *callback)
{
    switch (story) {
    case 1:
        sub_3177F0(&dword_52DC40[13], callback);
        sub_3177F0(&dword_52DC40[3], callback);
        sub_3177F0(&dword_52DC40[4], callback);
        sub_3177F0(&dword_52DC40[5], callback);
        break;
    case 0:
        sub_3177F0(&unk_52DDD4, callback);
        sub_3177F0(&dword_52DC40[10], callback);
        break;
    }
}

void sub_317970(int story, void *callback)
{
    switch (story) {
    case 1:
        sub_3177F0(&dword_52DC40[3], callback);
        sub_3177F0(&dword_52DC40[4], callback);
        sub_3177F0(&dword_52DC40[5], callback);
        break;
    case 0:
        sub_3177F0(&unk_52DDD4, callback);
        sub_3177F0(&dword_52DC40[10], callback);
        break;
    }
}

/* the menu with the items */
void sub_3179D0(Menu *menu)
{
    int i;

    sub_75B70(0x840C, 0, 60.0f * 0.91f, 0, sub_2FB090);
    sub_71B10(0, 0.0f, 1, 1);
    sub_71C50(0x28000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    if (menu->def == unk_52DE1C) {
        for (i = 0; i < 6; i++)
            sub_3177F0(&unk_52DD80[i], sub_316FE0);
    } else if (dword_7844A8->gameMode) {
        for (i = 0; i < 17; i++)
            sub_3177F0(&dword_52DC40[i], sub_316FE0);
    } else {
        for (i = 0; i < 9; i++)
            sub_3177F0(&dword_52DD10[i], sub_316FE0);
    }
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
}

void sub_318E00(Menu *menu)
{
    if (sub_75580(menu, 0) || sub_75580(menu, 1) || sub_75580(menu, 2)) {
        MapItem *item = dword_7844A8->selItem;
        MapItem *other = sub_316D10(item);

        if (other) {
            other->setting[0] = item->setting[0];
            other->setting[1] = item->setting[1];
            if (item->setting[2] != -1) {
                if (item->setting[2])
                    other->setting[2] = item->setting[2] == 1 ? 0 : -1;
                else
                    other->setting[2] = 1;
            } else {
                other->setting[2] = -1;
            }
        }
        sub_78980(menu);
    }
}
