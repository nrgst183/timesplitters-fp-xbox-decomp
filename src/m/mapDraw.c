/* The map on the screen of the map maker: its place and scale, the squares and texts drawn on it. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "texture.h"
#include "random.h"
#include "padbutton.h"
#include "editor.h"
#include "text.h"
#include "draw.h"
#include "game.h"
#include "menu.h"
#include "maths.h"
#include "menustyle.h"
#include "maptiles.h"
#include "menulook.h"
#include "icons.h"
#include "drawcalls.h"
#include "uicalls.h"
#include "mapview.h"
#include "mapcalls.h"

extern float dword_783F2C, dword_783F28;        /* pixels for each cell; dword_783DD4 and dword_783F20 are the inverse */
extern float dword_783DC0, dword_783DCC;        /* the cells at the right and lower edge */
extern float dword_783CC4, dword_783EE4, dword_783DE8, dword_783CD4;    /* what the tiles take up */
extern float dword_783CD0, dword_783F24;        /* its size */
extern float dword_783DC8, dword_783DD0;
static struct { float cellW, cellH, inverseW, inverseH; } dword_762D58; /* kept while a tile is drawn in a menu */

/* a cell of the map to a place on the screen; the cast is a guess, only sub_30B560 shows it:
   without the cast and its brackets a few instructions round 0x30B679 and 0x30B768 stand at other places */
#define SCREEN_X(x) (((float)(((x) - dword_783DD8) * dword_783F2C)) + dword_783EE0)
#define SCREEN_Y(y) (((float)(((y) - dword_783CC0) * dword_783F28)) + dword_783DC4)

#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))

/* the four buttons in the corner of the screen */
typedef void (*TagPlace)(int *x, int *y, char *text, int at, int mode);
typedef struct ButtonLayout {   /* 32 bytes, by Editor.unk00228 */
    int   y, x, menuX;          /* 0x00 percent of the screen; menuX when the menu is on the other side */
    void (*draw)(Menu *menu, int y, int x, int textX, int mode);
    TagPlace place[4];          /* 0x10 for each button */
} ButtonLayout;
ASSERT_SIZE(ButtonLayout, 32);
extern ButtonLayout dword_52CEF8[2];
extern unsigned char byte_7BA034, byte_7BA17C;
/* places of the cursor, kept when the editor goes to another screen, 16 bytes */
static struct { int used, icon; float x, y; } dword_762CD8[8];

#define CURSOR (dword_7BA260[dword_7BA9E0])
#define CURSOR_X ((CURSOR.cursorX - dword_783EE0) * dword_783DD4 + dword_783DD8)
#define CURSOR_Y ((CURSOR.cursorY - dword_783DC4) * dword_783F20 + dword_783CC0)

void  sub_81980(int x, int y, int icon, int lit);
int   sub_31D3E0(int i);
int   sub_331C70(ItemPos pos);
void  sub_314FA0(int help);
void  sub_3157C0(void), sub_315870(void);
void  sub_1361F0(int x, int y, int width, int height, int, int, int, int colour);
int   sub_2FDF10(void);
MapItem *sub_2F82E0(void);
void  sub_32F740(Menu *menu), sub_336570(int i), sub_335790(void), sub_3357B0(char *text, int, int type, int);
extern int dword_52CEC8[3][4];                  /* colours of the lines of the grid */
extern int dword_52CDF0[];                      /* text ids for TileLight.unk04 */

/* a filled rectangle in cells of the map, at least a pixel wide and high */
static __forceinline void mapRect(float x0, float y0, float x1, float y1, int colour)
{
    float left = SCREEN_X(x0);
    float top = SCREEN_Y(y0);
    float right = SCREEN_X(x1);
    float bottom = SCREEN_Y(y1);

    if (bottom - top < 1.0f)
        bottom = top + 1.0f;
    if (right - left < 1.0f)
        right = left + 1.0f;
    sub_1A2E0(left, top, right, bottom, colour);
}

void sub_308B10(float x0, float y0, float x1, float y1, int colour) { mapRect(x0, y0, x1, y1, colour); }

/* between two parts of a colour */
#define MIX(a, b, t) ((int)(a) * (1.0f - (t)) + (int)(b) * (t))

/* any four corners in cells of the map, a colour for each */
void sub_308C00(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3,
                unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3)
{
    Vec3 a, b, c, d;

    a.x = SCREEN_X(x0);
    a.y = 0.0f;
    a.z = SCREEN_Y(y0);
    b.x = SCREEN_X(x1);
    b.y = 0.0f;
    b.z = SCREEN_Y(y1);
    c.x = SCREEN_X(x2);
    c.y = 0.0f;
    c.z = SCREEN_Y(y2);
    d.x = SCREEN_X(x3);
    d.y = 0.0f;
    d.z = SCREEN_Y(y3);
    sub_1A990(a.x, a.z, b.x, b.z, c.x, c.z, d.x, d.z,
              SWAP_COLOUR(c0), SWAP_COLOUR(c1), SWAP_COLOUR(c2), SWAP_COLOUR(c3));
}

/* how much of the grid the tiles take up */
void sub_308DD0(void)
{
    MapTile *tile;

    dword_783CC4 = 3.4028235e38f;
    dword_783EE4 = 3.4028235e38f;
    dword_783DE8 = -3.4028235e38f;
    dword_783CD4 = -3.4028235e38f;
    for (tile = dword_78400C; tile; tile = tile->next) {
        TileShape *shape = tile->shape[tile->rot];
        float right = shape->width + tile->x;
        float bottom = shape->depth + tile->y;

        if (tile->x < dword_783EE4)
            dword_783EE4 = tile->x;
        if (right > dword_783CD4)
            dword_783CD4 = right;
        if (tile->y < dword_783CC4)
            dword_783CC4 = tile->y;
        if (bottom > dword_783DE8)
            dword_783DE8 = bottom;
    }
    dword_783CD0 = dword_783CD4 - dword_783EE4;
    dword_783F24 = dword_783DE8 - dword_783CC4;
    dword_783DC8 = 4.0f;
    dword_783DD0 = 4.0f;
}

/* the edges of the view and its scale */
void sub_308EB0(void)
{
    dword_783DDC = (float)dword_783CCC / (float)dword_783DE4 * dword_783DE0;
    dword_783DC0 = dword_783DD8 + dword_783DE0;
    dword_783DCC = dword_783CC0 + dword_783DDC;
    dword_783F2C = (float)dword_783DE4 / dword_783DE0;
    dword_783F28 = (float)dword_783CCC / dword_783DDC;
    dword_783DD4 = 1.0f / dword_783F2C;
    dword_783F20 = 1.0f / dword_783F28;
}

/* shows the middle of the map, 16 cells wide */
void sub_308F40(void)
{
    float x, y;

    sub_308DD0();
    dword_783DE0 = 16.0f;
    dword_783DDC = (float)dword_783CCC / (float)dword_783DE4 * dword_783DE0;
    x = dword_783EE4 + dword_783CD4;
    if (x == 0.0f)
        x = 20.0f;
    else
        x *= 0.5f;
    y = dword_783CC4 + dword_783DE8;
    if (y == 0.0f)
        y = 20.0f;
    else
        y *= 0.5f;
    dword_783DD8 = x - dword_783DE0 * 0.5f;
    dword_783CC0 = y - dword_783DDC * 0.5f;
    sub_308EB0();
}

/* the window is the whole view */
void sub_309050(void)
{
    dword_783EE0 = dword_7E71C8->x0;
    dword_783DC4 = dword_7E71C8->y0;
    dword_783DE4 = dword_7E71C8->width;
    dword_783CCC = dword_7E71C8->height;
    sub_308F40();
}

void sub_309080(void)
{
    dword_762D58.cellW = dword_783F2C;
    dword_762D58.cellH = dword_783F28;
    dword_762D58.inverseW = dword_783DD4;
    dword_762D58.inverseH = dword_783F20;
}

void sub_3090D0(void)
{
    dword_783F2C = dword_762D58.cellW;
    dword_783F28 = dword_762D58.cellH;
    dword_783DD4 = dword_762D58.inverseW;
    dword_783F20 = dword_762D58.inverseH;
}

void sub_309120(float cellW, float cellH)
{
    dword_783F2C = cellW;
    dword_783F28 = cellH;
    dword_783DD4 = 1.0f / cellW;
    dword_783F20 = 1.0f / cellH;
}

/* moves the map */
void sub_309160(float x, float y)
{
    dword_783DD8 += x;
    dword_783CC0 += y;
    dword_783DC0 = dword_783DE0 + dword_783DD8;
    dword_783DCC = dword_783DDC + dword_783CC0;
}

/* the number of an item, or a star for -1, beside it when the cells are large enough */
void sub_3091C0(MapItem *item, float x, float y)
{
    int font = textSetFont(18);
    int number = item->number;
    char text[128];

    if (number) {
        if (dword_783F2C > dword_4E8CF0 * (1.0f / 30.0f)) {
            float left = SCREEN_X(x + 0.3f) - 4.0f;
            float top = SCREEN_Y(y - 0.55f);

            if (number == -1) {
                sub_31EB40(left, top, 1.0f);
            } else {
                sprintf(text, "%d", number);
                sub_41E30(left, top, text, 0x7F7F7F80, 0x0F0F0F40);
            }
        }
        textSetFont(font);
    }
}

/* another place of an object: a small sign with its number */
static void sub_3092E0(MapTile *tile, ItemPos pos, unsigned int colour, char *text)
{
    int floor = (int)(dword_7844A8->floor - tile->z);

    if ((unsigned int)floor < (unsigned int)tile->shape[tile->rot]->height) {
        float x, y;
        int font, left, top, width, height;

        if (sub_331C70(pos)) {
            x = pos.x + tile->x;
            y = pos.y + tile->y;
            if (pos.z != floor)
                return;
        } else {
            x = (int)CURSOR_X + 0.5f;
            y = (int)CURSOR_Y + 0.5f;
        }
        font = textSetFont(18);
        left = (int)SCREEN_X(x + 0.5f - 0.25f);
        top = (int)SCREEN_Y(y + 0.5f - 0.25f);
        width = (int)(dword_783F2C * 0.5f);
        height = (int)(dword_783F28 * 0.5f);
        sub_1ED50(sub_81C10(49));
        sub_1B7B0((float)left, (float)top, (float)(left + width), (float)(top + height), 0, 0, 256, 256, colour);
        if (dword_783F2C > dword_4E8CF0 * (1.0f / 30.0f) && text) {
            sub_41E30(SCREEN_X(x - 0.1f) + 4.0f, SCREEN_Y(y + 1.0f) - flt_7E7264, text, 0x7F7F7F80, 0x0F0F0F40);
        } else if (colour == 0x1020407F && dword_783F2C > dword_4E8CF0 * (1.0f / 30.0f)) {
            int mark = texGetId(3);
            float markX = SCREEN_X(x - 0.5f);
            float markY = SCREEN_Y(y - 0.5f);
            float w = (dword_783F2C * 0.5f) * 0.5f;
            float h = (dword_783F2C * 0.5f) * 0.5f;

            w += markX;
            h += markY;
            sub_1ED50(mark);
            sub_1B7B0(markX, markY, w, h, 0, 0,
                      g_texTable->info[mark].width << 4, g_texTable->info[mark].height << 4, 0x5064787F);
        }
        textSetFont(font);
    }
}

/* the first place: its picture */
static void sub_3096A0(MapTile *tile, int texture, ItemPos pos, unsigned int colour, char *text)
{
    int floor = (int)(dword_7844A8->floor - tile->z);

    if ((unsigned int)floor < (unsigned int)tile->shape[tile->rot]->height) {
        float x, y;
        int font, left, top, width, height;

        if (sub_331C70(pos)) {
            x = pos.x + tile->x;
            y = pos.y + tile->y;
            if (pos.z != floor)
                return;
        } else {
            x = (int)CURSOR_X + 0.5f;
            y = (int)CURSOR_Y + 0.5f;
        }
        font = textSetFont(18);
        left = (int)SCREEN_X(x + 0.5f - 0.375f);
        top = (int)SCREEN_Y(y + 0.5f - 0.375f);
        width = (int)(dword_783F2C * 0.75f);
        height = (int)(dword_783F28 * 0.75f);
        sub_1ED50(texture);
        sub_1B7B0((float)left, (float)top, (float)(left + width), (float)(top + height), 0, 0,
                  g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, colour);
        if (dword_783F2C > dword_4E8CF0 * (1.0f / 30.0f) && text) {
            sub_41E30(SCREEN_X(x - 0.1f) + 4.0f, SCREEN_Y(y + 1.0f) - flt_7E7264, text, 0x7F7F7F80, 0x0F0F0F40);
        } else if (colour == 0x1020407F && dword_783F2C > dword_4E8CF0 * (1.0f / 30.0f)) {
            int mark = texGetId(3);
            float markX = SCREEN_X(x - 0.5f);
            float markY = SCREEN_Y(y - 0.5f);
            float w = (dword_783F2C * 0.5f) * 0.5f;
            float h = (dword_783F2C * 0.5f) * 0.5f;

            w += markX;
            h += markY;
            sub_1ED50(mark);
            sub_1B7B0(markX, markY, w, h, 0, 0,
                      g_texTable->info[mark].width << 4, g_texTable->info[mark].height << 4, 0x5064787F);
        }
        textSetFont(font);
    }
}

/* the objects of the missions with all their places, or only the first one of each */
void sub_309A80(int firstOnly)
{
    int font = textSetFont(18);
    int i, j;

    for (i = 0; i < dword_7844A8->numObjects; i++) {
        EditorObject *object = &dword_7844A8->objects[i];
        int texture = sub_315D20(sub_31D3E0(i));

        for (j = 0; j < object->numTargets; j++) {
            ObjectTarget *target = &object->target[j];
            unsigned int colour = dword_52CE00[dword_7844A8->objects[i].type];
            int number;

            if (dword_7844A8->curObject >= 0 && i != dword_7844A8->curObject)
                colour = (colour & 0xFFFFFF00) | 0x3F;
            else if (dword_7844A8->screen != 3)
                colour = (colour & 0xFFFFFF00) | 0x28;
            if (dword_7844A8->curObject >= 0 && dword_7844A8->curObject != i)
                number = 0;
            else if (i == dword_7844A8->curObject && dword_7844A8->curSlot <= j)
                number = j + 2;
            else
                number = j + 1;
            if (number) {
                if (j)
                    sub_3092E0(target->tile, target->pos, colour, strFormat("%d", number));
                else if (object->numTargets > 1)
                    sub_3096A0(target->tile, texture, target->pos, colour, strFormat("%d", number));
                else
                    sub_3096A0(target->tile, texture, target->pos, colour, 0);
            } else {
                if (j)
                    sub_3092E0(target->tile, target->pos, colour, 0);
                else
                    sub_3096A0(target->tile, texture, target->pos, colour, 0);
            }
            if (firstOnly)
                break;
        }
        if (i == dword_7844A8->curObject && dword_7844A8->selTile && dword_7844A8->screen != 4) {
            unsigned int colour = (dword_52CE00[dword_7844A8->objects[i].type] & 0xFFFFFF00) | byte_7BA034;

            if (dword_7844A8->curSlot == 0)
                sub_3096A0(dword_7844A8->selTile, texture, dword_7844A8->selPos, colour, 0);
            else
                sub_3092E0(dword_7844A8->selTile, dword_7844A8->selPos, colour, strFormat("%d", dword_7844A8->curSlot + 1));
        }
    }
    textSetFont(font);
}

#define LINE 0.05f

/* the places of a group of kind 3 as squares with a border */
static void sub_309D20(int index, EditorGroup *group)
{
    int count = group->tiles3.count;
    unsigned int colour = dword_52CE00[index % 50];
    int i;

    for (i = 0; i < count; i++) {
        ItemPos *pos = sub_320FA0(group, i);

        if ((int)group->tiles3.tile[i].tile->z + pos->z == dword_7844A8->floor) {
            float x0 = pos->x + group->tiles3.tile[i].tile->x + LINE;
            float y0 = pos->y + group->tiles3.tile[i].tile->y + LINE;

            colour = (colour & 0xFFFFFF00) | 0xF;
            mapRect(x0, y0, x0 + 0.9f, y0 + 0.9f, colour);
            colour = (colour & 0xFFFFFF00) | 0x2D;
            mapRect(x0, y0, x0 + 0.9f, y0 + LINE, colour);
            mapRect(x0 + 0.9f - LINE, y0, x0 + 0.9f, y0 + 0.9f, colour);
            mapRect(x0, y0 + 0.9f - LINE, x0 + 0.9f, y0 + 0.9f, colour);
            mapRect(x0, y0, x0 + LINE, y0 + 0.9f, colour);
        }
    }
}

/* those of the group that is being edited, or of all */
void sub_30A250(void)
{
    if (dword_7844A8->state == 7) {
        int index = dword_7844A8->editAction->group;

        sub_309D20(index, &dword_7844A8->groups[index]);
    } else {
        int i;

        for (i = 0; i < dword_7844A8->numGroups; i++) {
            EditorGroup *group = &dword_7844A8->groups[i];

            if (group->kind == 3)
                sub_309D20(i, group);
        }
    }
}

/* the colour of a light as it is now: between its two colours, by a wave, a blinking or a flicker. */
unsigned int sub_30A2D0(TileLight *light)
{
    unsigned int colour = dword_783A80.c[light->colour];
    unsigned int other = dword_783A80.c[(unsigned char)light->flags];
    float chance = 0.0f;
    float phase, speed, delay;
    int kind;

    if (light->unk04 == 0) {
        kind = 0;
        phase = 1.0f;
        speed = 0.5f;
    } else {
        switch (light->unk04) {
        case 0:
            kind = 0;
            phase = 1.0f;
            speed = 0.5f;
            break;
        case 1:
            kind = 3;
            phase = 0.7f;
            chance = 0.7f;
            speed = light->unk0C;
            break;
        case 2:
            kind = 2;
            phase = light->unk10;
            speed = light->unk0C;
            break;
        case 3:
            kind = 1;
            phase = light->unk10;
            speed = light->unk0C;
            break;
        default:
            kind = 0;
            phase = 1.0f;
            speed = 0.5f;
            break;
        }
    }
    delay = (float)(dword_4E7944 * (int)((1.0f - speed) * 10.0f));
    if (kind) {
        if (kind == 2 || kind == 1 || kind == 3) {
            float period = dword_4E8CEC / speed;

            phase = dword_7497B0 % (int)period / period + phase;
            while (phase >= 1.0f)
                phase -= 1.0f;
        }
        switch (kind) {
        case 3:
            if (light->unk08 <= dword_7497B0) {
                phase = chance > syncRand() * 2.3283064e-10f ? 1.0f : 0.0f;
                light->unk08 = (int)(dword_7497B0 + delay);
                break;
            }
            if (!(phase >= 0.5f))
                phase = 0.0f;
            else
                phase = 1.0f;
            break;
        case 2:
            if (phase >= 0.5f)
                phase = 1.0f;
            else
                phase = 0.0f;
            break;
        default:
            phase = 1.0f;
            break;
        case 1:
            phase = ((float)sin(phase * 6.2831855f) + 1.0f) * 0.5f;
            break;
        }
    }
    return ((((((unsigned int)(MIX(other >> 24, colour >> 24, phase)) << 8)
        | (unsigned int)(MIX(other >> 16 & 0xFF, colour >> 16 & 0xFF, phase))) << 8)
        | (unsigned int)(MIX(other >> 8 & 0xFF, colour >> 8 & 0xFF, phase))) << 8) | 0x80;
}

/* where the text of a tag goes, by the side of the tag: to the right of it */
void sub_30ACB0(int *x, int *y, char *text, int at, int mode)
{
    float width = dword_7E7260 == 1 ? textWidth(text) * 0.5f : 0.0f;

    *x = (int)((dword_7BA188 * 0.2f) + (at + 24) + width);
    *y = (int)((22.0f - textHeight(text)) * 0.5f + *y);
}

/* below it */
void sub_30AD30(int *x, int *y, char *text, int at, int mode)
{
    *y = (int)(dword_7BA188 * 0.2f + *y + 22.0f);
    *x = (int)((dword_7BA038 * 5.0f) * 0.5f + at);
}

/* above it */
void sub_30AD90(int *x, int *y, char *text, int at, int mode)
{
    *y = (int)((float)*y - (textHeight(text) + dword_7BA188 * 0.2f));
    *x = (int)((dword_7BA038 * 5.0f) * 0.5f + at);
}

/* to the left of it */
void sub_30ADF0(int *x, int *y, char *text, int at, int mode)
{
    float width = dword_7E7260 == 1 ? textWidth(text) * 0.5f : textWidth(text);

    *x = (int)(at - width - dword_7BA188 * 0.2f);
    *y = (int)((22.0f - textHeight(text)) * 0.5f + *y);
}

/* ends at the right edge when the menu is on the other side */
void sub_30AE70(int *x, int *y, char *text, int at, int mode)
{
    if (mode == 2)
        *x = (int)((float)*x - textWidth(text));
}

static __inline int buttonOn(MenuButton *button)
{
    int on = 0;

    if (button)
        on = button->unk08 == 0;
    return on;
}

/* one of the four buttons with its text.
   NONMATCHING: registers: the original keeps the text on the stack and the flag for the scale in ebp.
   Differential test, 6% of the code reached: INCOMPLETE with seeds 1 and 77, none different; DIFFERENT with 5303 in one run of 128 (126), a limit of the tester: made-up code behind 0x81980 writes into the frame of its caller, where only the original keeps the text */
static void sub_30AEA0(Menu *menu, int button, int y, int x, int textX, int mode)
{
    int scaled = 0;
    int i, k;

    for (i = 0; i < 4; i++) {
        if (dword_4C8478[i].button == button) {
            char *text = 0;
            int lit = 0;

            for (k = 0; k < 4; k++) {
                if (menu->button[k].button == i) {
                    text = menu->button[k].text;
                    lit = buttonOn(&menu->button[k]);
                }
            }
            sub_81980(x, y, button, text && lit);
            if (text && lit) {
                int at = textX;
                int layout = dword_7844A8->unk00228;
                int align = dword_7E7260;
                int font = textSetFont(18);
                int old = sub_3FA80(0);
                int right = 0;
                float width;
                char line[64];

                switch (button) {
                case 1:
                case 2:
                    right = (int)(dword_7BA038 * 25.0f + dword_7BA180);
                    break;
                case 0:
                case 3:
                    right = (int)(dword_7BA038 * 15.0f + dword_7BA180);
                    break;
                }
                memset(line, 0, sizeof(line));
                width = (float)right;
                dword_7E7260 = 1;
                sub_40C10(text, width, line);
                if (textWidth(line) > width) {
                    sub_40AD0(line, width, 0);
                    scaled = 1;
                }
                textHeight(line);
                sub_3FA80(old);
                if (dword_52CEF8[layout].place[button])
                    dword_52CEF8[layout].place[button](&at, &y, line, x, mode);
                sub_41E30((float)at, (float)y, line, 0x64646480, 0x80);
                if (scaled)
                    textSetScale(1.0f, 1.0f, 1.0f);
                textSetFont(font);
                dword_7E7260 = align;
            }
            return;
        }
    }
}

/* the button for the help in the middle of the others: what is done under the cursor and when it is pressed */
static void sub_30B150(void (*hover)(void), float x0, float y0, float x1, float y1, void (*press)(void))
{
    int texture = texGetId(1020);

    if (!(dword_7844A8->flags & 0x400)) {
        Rect rect;
        int hit;

        sub_1ED50(texture);
        rect.x0 = x0;
        rect.y0 = y0;
        rect.x1 = x1;
        rect.y1 = y1;
        hit = menuCursorInRect(&rect);
        if (hit)
            dword_7844A8->flags |= 0x200;
        else
            dword_7844A8->flags &= ~0x200;
        sub_1B7B0(x0, y0, x1, y1, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4,
                  hit ? 0x7F7F7F7F : 0x6464647F);
        if (hit) {
            if (hover)
                hover();
            if (press && (menuGetFocused(CURSOR.root)->buttons & 0x10))
                press();
        }
    }
}

/* the buttons as a cross */
void sub_30B280(Menu *menu, int y, int x, int textX, int mode)
{
    int w = (int)(dword_7BA038 * 4.5f);
    int h = (int)(dword_7BA188 * (36.0f / 7.0f));
    int middle, row;
    int right[2], bottom[2];        /* x and y of these two buttons */

    right[0] = x + w * 2;
    middle = x + w;
    row = y + h;
    right[1] = row;
    bottom[0] = middle;
    bottom[1] = y + h * 2;
    sub_30B150(sub_3157C0, (float)middle, (float)row, w * 2.0f + x, h * 2.0f + y, sub_315870);
    sub_30AEA0(menu, 2, y, middle, textX, mode);
    sub_30AEA0(menu, 0, right[1], right[0], textX, mode);
    sub_30AEA0(menu, 3, row, x, textX, mode);
    sub_30AEA0(menu, 1, bottom[1], bottom[0], textX, mode);
}

/* the buttons in a column */
void sub_30B3A0(Menu *menu, int y, int x, int textX, int mode)
{
    y = (int)((dword_7BA188 * 5.3f) + y);
    sub_30AEA0(menu, 2, y, x, textX, mode);
    y = (int)((dword_7BA188 * 5.3f) + y);
    sub_30AEA0(menu, 0, y, x, textX, mode);
    y = (int)((dword_7BA188 * 5.3f) + y);
    sub_30AEA0(menu, 3, y, x, textX, mode);
    y = (int)((dword_7BA188 * 5.3f) + y);
    sub_30AEA0(menu, 1, y, x, textX, mode);
}

void sub_30B480(Menu *menu)
{
    int mode = 2;
    int font = textSetFont(18);
    Menu *top = sub_774B0();
    int x, y, textX, layout;

    if ((top->flags & 0x800) || (top->unk218 & 2) || (dword_7844A8->flags & 0x100))
        mode = 0;
    layout = dword_7844A8->unk00228;
    y = (int)(dword_52CEF8[layout].y * dword_7BA188 + dword_7BA184);
    if (!mode) {
        x = (int)(dword_52CEF8[layout].x * dword_7BA038 + dword_7BA180);
        textX = (int)(dword_7BA038 * 9.4f + dword_7BA180);
    } else {
        x = (int)(dword_52CEF8[layout].menuX * dword_7BA038 + dword_7BA180);
        textX = (int)(dword_7BA038 * 92.0f + dword_7BA180);
    }
    if (!(top->unk218 & 0x10))
        dword_52CEF8[layout].draw(menu, y, x, textX, mode);
    textSetFont(font);
}

#define MAP_LINE(x0, y0, x1, y1, colour) sub_1AFA0(SCREEN_X(x0), SCREEN_Y(y0), SCREEN_X(x1), SCREEN_Y(y1), colour)

/* the frame that is drawn with the cursor to select tiles */
void sub_30B560(void)
{
    unsigned int colour = byte_7BA034 | 0x7F7F0000;
    float x = CURSOR_X;
    float y = CURSOR_Y;

    MAP_LINE(dword_7844A8->cursorX, dword_7844A8->cursorY, x, dword_7844A8->cursorY, colour);
    MAP_LINE(dword_7844A8->cursorX, dword_7844A8->cursorY, dword_7844A8->cursorX, y, colour);
    MAP_LINE(x, dword_7844A8->cursorY, x, y, colour);
    MAP_LINE(dword_7844A8->cursorX, y, x, y, colour);
}

/* the floors at the right edge: the shown one, the one with the held tiles and those where they do not fit */
void sub_30BE60(void)
{
    float x = (dword_4E8CF0 - sub_22B40()) - (dword_7BA038 * 7.5f);
    float top = sub_22B90() + (dword_7BA188 * 8.0f);
    float y = (((dword_7BA188 * 2.2f) * 5.0f) + (dword_7BA188 * 2.6f)) + top;
    float y0 = ((dword_7BA188 * 2.6f) + (dword_7BA188 * 2.2f)) + top;
    float y1 = (dword_7BA188 * 6.6f) + y;
    float width = dword_7BA038 * 6.25f;

    if (dword_7844A8->gameMode) {
        Rect rect;
        int i;

        for (i = 0; i < 5; i++) {
            int floor = i - 2;
            int icon = 11;
            unsigned int colour;
            int texture;

            if ((dword_7844A8->flags2 & 0x400) && floor == dword_7844A8->unk0026C) {
                colour = byte_7BA17C | 0x64323200;
            } else if (floor == dword_7844A8->floor) {
                colour = byte_7BA034 | 0x3C7800;
            } else if (floor == dword_7844A8->unk00268) {
                colour = 0x1E1E1E64;
            } else {
                colour = 0x3232327F;
                icon = 10;
            }
            texture = sub_81C10(icon);
            sub_1ED50(texture);
            sub_1B7B0(x, y, x + width, dword_7BA188 * 7.1f + y, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, colour);
            y -= dword_7BA188 * 2.2f;
        }
        rect.x0 = x;
        rect.y0 = y0;
        rect.x1 = x + width;
        rect.y1 = y1;
        if (menuCursorInRect(&rect)) {
            switch (dword_7844A8->helpState) {
            case 1:
                sub_314FA0(62);
                break;
            }
        }
        if ((!(dword_7844A8->flags2 & 0x4044088) && menuGetFocused(CURSOR.root) == dword_7842A8) || dword_7844A8->helpState == 1) {
            float w = dword_7BA038 * 1.5f, h = dword_7BA188 * 0.6f;

            sub_41DC0(w + x, h + top, sub_3D7B0(6496), 0x7F7F7F7F);
            sub_41DC0(w + x, h + y1, sub_3D7B0(6495), 0x7F7F7F7F);
        }
    }
}

/* how much of the memory for the map is used, 0-1 */
static float sub_30C180(void)
{
    float used = sub_2FDF10() * 0.00003054741f;
    float file = (unsigned int)sub_2FE0C0(g_mapData) * 0.00003054741f;
    float result = file;

    if (file != 0.0f)
        result = (file - used) * (used + 1.0f);
    return result;
}

/* the bar that shows it */
static void sub_30C210(float x, float y)
{
    int font = textSetFont(18);
    char *text = sub_3D7B0(2687);
    float used = sub_30C180();
    float left, least;
    unsigned int colour, colour2;
    int right, bottom;
    Rect rect;

    least = dword_7844A8->used;
    used = 1.0f - (used > least ? used : least);
    left = textWidth(text) + x + 6.0f;
    right = (int)(left + 80.0f - 1.0f);
    bottom = (int)(y + 16.0f - 1.0f);
    colour = 0x6E6E6E7F;
    colour2 = 0x3746557F;
    if (dword_7844A8->flags2 & 0x410000) {
        colour = 0x80500080;
        if (dword_7497B0 & 0x20) {
            colour = 0x80800080;
            colour2 = 0x64645064;
        }
    }
    sub_1EFB0((int)left, (int)y, right, bottom, 0x0F0F0F64);
    sub_814B0(used, (int)left, (int)y, 80, 16, colour2, colour, colour, 0);
    sub_41E30(x, y, text, dword_7844A8->heldUsed + dword_7844A8->used <= 1.0f ? 0x3746557F : colour, 0x80);
    textSetFont(font);
    rect.x0 = x;
    rect.y0 = y;
    rect.x1 = (float)right;
    rect.y1 = (float)bottom;
    if (menuCursorInRect(&rect)) {
        switch (dword_7844A8->helpState) {
        case 1:
            sub_314FA0(61);
            break;
        }
    }
}

void sub_30C3C0(void)
{
    if (!(dword_7844A8->flags2 & 0x44088) || (sub_774B0() && (sub_774B0()->unk218 & 8)))
        sub_30C210(sub_22B40() + (dword_7BA038 * 5.0f), sub_22B90() + (dword_7BA188 * 8.0f));
}

static __inline void add(Vec3 *v, float x, float y)
{
    v->x += x;
    v->y = 0.0f;
    v->z += y;
}

/* a rectangle turned round a corner of the map */
static void sub_30B7C0(float x, float y, float x0, float y0, float x1, float y1, float angle, unsigned int colour)
{
    Mtx mtx;
    Vec3 a, b, c, d;

    sub_153240(&mtx);
    if (x1 > x0) {
        a.x = x0;
        b.x = x1;
        c.x = x0;
        d.x = x1;
    } else {
        a.x = x1;
        b.x = x0;
        c.x = x1;
        d.x = x0;
    }
    if (y0 > y1) {
        a.z = y0;
        b.z = y0;
        c.z = y1;
        d.z = y1;
    } else {
        a.z = y1;
        b.z = y1;
        c.z = y0;
        d.z = y0;
    }
    a.y = 0.0f;
    b.y = 0.0f;
    c.y = 0.0f;
    d.y = 0.0f;
    sub_153440(&mtx, angle);
    matTransformPoint(&mtx, &a);
    matTransformPoint(&mtx, &b);
    matTransformPoint(&mtx, &c);
    matTransformPoint(&mtx, &d);
    add(&a, x, y);
    add(&b, x, y);
    add(&c, x, y);
    add(&d, x, y);
    sub_308C00(a.x, a.z, b.x, b.z, c.x, c.z, d.x, d.z, colour, colour, colour, colour);
}

#define EDGE (1.0f / 16.0f)

/* is any of the tile in the window? */
static __forceinline int tileInView(MapTile *tile, TileShape *shape)
{
    return dword_783DD8 + dword_783DE0 > tile->x && dword_783CC0 + dword_783DDC > tile->y
        && shape->width + tile->x >= dword_783DD8 && shape->depth + tile->y >= dword_783CC0;
}

/* the tiles: first those that end below the other floor, then the ones that stand on the shown one */
void sub_310100(void)
{
    MapTile *tile;
    int floor = dword_7844A8->floor;
    int plain = dword_7844A8->screen == 0 || dword_7844A8->screen == 2 || (dword_7844A8->state == 6 && dword_7844A8->screen == 4);

    dword_7844A8->floor = dword_7844A8->unk00268;
    for (tile = dword_78400C; tile; tile = tile->next) {
        if (floor - (unsigned int)tile->z == tile->shape[0]->height) {
            TileShape *shape = tile->shape[tile->rot];

            if (tileInView(tile, shape))
                sub_30DE40(tile->x, tile->y, shape, 6, tile, 1.0f, 1);
        }
    }
    dword_7844A8->floor = floor;
    dword_7844A8->flags2 |= 0x800000;
    for (tile = dword_78400C; tile; tile = tile->next) {
        if (dword_7844A8->floor - (unsigned int)tile->z < (unsigned int)tile->shape[0]->height) {
            TileShape *shape = tile->shape[tile->rot];

            if (tileInView(tile, shape)) {
                int flags = 0;

                if (tile == dword_7844A8->selTile)
                    flags = plain ? 1 : 7;
                if (tile->flags & 0xA)
                    flags |= 4;
                sub_30DE40(tile->x, tile->y, shape, flags, tile, 1.0f, 1);
            }
        }
    }
    if (dword_7844A8->screen == 4)
        sub_30A250();
    dword_7844A8->flags2 &= ~0x800000;
}

/* the entries of the first list (doors?) as bars in the edge of a cell or across its corner */
void sub_310310(void)
{
    int i;

    for (i = 0; i < dword_7844A8->list[0].total; i++) {
        PlacedEntry *e = &dword_7844A8->list[0].entry[i];
        float left = e->x;
        float top = e->y;
        unsigned char dir = e->unk06;
        float w, h;
        unsigned int colour;

        w = !(dir & 1) ? 0.125f : 0.5f;
        h = !(dir & 1) ? 0.5f : 0.125f;
        if (e->z != dword_7844A8->floor)
            continue;
        switch (e->kind) {
        case 0:
            if (e->unk08 & 1)
                colour = 0x781E1E80;
            else if (e->unk08 & 2)
                colour = 0x32326E80;
            else if (e->unk08 & 4)
                colour = 0x6E6E3280;
            else
                colour = e->unk08 & 8 ? 0x326E3280 : 0x784B1E80;
            break;
        case 1:
            colour = 0x50507880;
            break;
        default:
            continue;
        }
        if (dir >= 11 && dir <= 14) {
            float x = e->x;
            float y = e->y;
            short atX, atY;
            float angle;

            if (dir == 13 || dir == 11) {
                sub_308C00(x - EDGE, y, x + EDGE, y - EDGE, x + 1.0f, y + (1.0f + EDGE), x + (1.0f + EDGE), y + 1.0f - EDGE,
                           0x5A5A5A80, 0x5A5A5A80, 0x5A5A5A80, 0x5A5A5A80);
                sub_308B10(x, y - EDGE, x + EDGE, y + EDGE, 0x5A5A5A80);
                sub_308B10(x + 1.0f, y + 1.0f - EDGE, x + (1.0f + EDGE), y + (1.0f + EDGE), 0x5A5A5A80);
                atX = (int)(dword_7844A8->list[0].entry[i].x + 1.0f);
                atY = (int)(dword_7844A8->list[0].entry[i].y + 1.0f);
                angle = 2.3561945f;
            } else {
                sub_308C00(x + 1.0f, y - EDGE, x + (1.0f + EDGE), y + EDGE, x - EDGE, y + 1.0f, x + EDGE, y + (1.0f + EDGE),
                           0x5A5A5A80, 0x5A5A5A80, 0x5A5A5A80, 0x5A5A5A80);
                sub_308B10(x + 1.0f - EDGE, y, x + (1.0f + EDGE), y + EDGE, 0x5A5A5A80);
                sub_308B10(x, y + 1.0f - EDGE, x + EDGE, y + (1.0f + EDGE), 0x5A5A5A80);
                atX = dword_7844A8->list[0].entry[i].x;
                atY = (int)(dword_7844A8->list[0].entry[i].y + 1.0f);
                angle = 0.7853982f;
            }
            sub_30B7C0((float)atX, (float)atY, 0.5f, -EDGE, (1.414f - 0.5f), 0.09375f, angle, colour);
        } else {
            if (dir & 1) {
                left += 0.25f;
                top -= EDGE;
            } else {
                left -= EDGE;
                top += 0.25f;
            }
            mapRect(left, top, left + w, top + h, colour);
            if (dword_7844A8->list[0].entry[i].unk06 & 1) {
                sub_308B10(left - 0.25f, top, left, top + h, 0x5A5A5A80);
                sub_308B10(left + w, top, left + w + 0.25f, top + h, 0x5A5A5A80);
            } else {
                sub_308B10(left, top - 0.25f, left + w, top, 0x5A5A5A80);
                sub_308B10(left, top + h, left + w, top + h + 0.25f, 0x5A5A5A80);
            }
        }
    }
}

static __forceinline float cellOf(float v)
{
    if (v < 0.0f)
        v -= 1.0f;
    return (float)(int)v;
}

/* the held tiles under the cursor */
void sub_3108D0(void)
{
    Editor *editor = dword_7844A8;

    if (editor->held) {
        int flags = ((dword_7844A8->flags2 & 0x410004) != 4) + 2;
        float x = (editor->heldX - dword_783EE0) * dword_783DD4 + dword_783DD8;
        float y = (editor->heldY - dword_783DC4) * dword_783F20 + dword_783CC0;
        MapTile *tile;

        tile = dword_7844A8->held;
        while (tile) {
            MapTile copy = *tile;
            float cellX = cellOf(tile->x + x);
            float cellY = cellOf(tile->y + y);

            copy.z = dword_7844A8->floor + tile->z;
            sub_30DE40(cellX, cellY, tile->shape[tile->rot], flags, &copy, 1.0f, 1);
            tile = tile->next;
        }
    }
}

/* the dark bars above and below while the map maker opens */
void sub_30CB90(void)
{
    if (dword_7844AC > 0.0f) {
        unsigned int alpha = (int)(dword_7844AC * 127.0f) & 0xFF;
        unsigned int light = alpha | 0x7F7F7F00;
        unsigned int dark = alpha | 0x20202000;
        int top = (int)(dword_7BA188 * 6.5f + dword_7BA184);
        int bottom = (int)(dword_7BA188 * 93.5f + dword_7BA184);

        sub_19D70(1);
        sub_19650(0);
        sub_1EFB0(0, top, dword_4E8CF0, top + 6, alpha);
        sub_1EFB0(0, top + 1, dword_4E8CF0, top + 5, dark);
        sub_1B090(0, top + 2, dword_4E8CF0, top + 2, light);
        sub_1EFB0(0, bottom, dword_4E8CF0, bottom + 6, alpha);
        sub_1EFB0(0, bottom + 1, dword_4E8CF0, bottom + 5, dark);
        sub_1B090(0, bottom + 2, dword_4E8CF0, bottom + 2, light);
        sub_1EFB0(0, top + 6, dword_4E8CF0, bottom, alpha);
    }
}

void sub_30CCD0(int x, int y, int width, int height)
{
    sub_1361F0(x, y, width, height, (int)(dword_7BA188 * 8.0f), (int)(dword_7BA188 * 8.0f), 0, 0x7F);
    sub_1361F0(x, y, width, height, (int)(dword_7BA188 * 8.0f), (int)(dword_7BA188 * 8.0f), 1, 0x695A9156);
}

/* keeps the place and the picture of the cursor and goes back to other ones; -1 none, both -1: all are where the cursor is */
void sub_30CD40(int keep, int restore)
{
    int i;

    if (keep == -1 && restore == -1) {
        for (i = 0; i < 8; i++) {
            dword_762CD8[i].used = 0;
            dword_762CD8[i].icon = 16;
            dword_762CD8[i].x = CURSOR.cursorX;
            dword_762CD8[i].y = CURSOR.cursorY;
        }
        dword_784010 = 16;
        return;
    }
    if (keep >= 0 && keep < 8) {
        dword_762CD8[keep].icon = dword_784010;
        dword_762CD8[keep].x = CURSOR.cursorX;
        dword_762CD8[keep].y = CURSOR.cursorY;
        dword_762CD8[keep].used = 1;
    }
    if (restore >= 0 && restore < 8 && dword_762CD8[restore].used) {
        if (restore)
            sub_71140(dword_762CD8[restore].x, dword_762CD8[restore].y);
        dword_784010 = dword_762CD8[restore].icon;
    }
}

/* the cursor */
void sub_30CF60(void)
{
    unsigned int colour = byte_7BA034 | 0x7F7F7F00;
    int x = (int)(CURSOR.menuX * dword_7BA038 + dword_7BA180);
    int y = (int)(CURSOR.menuY * dword_7BA188 + dword_7BA184);

    switch (dword_784010) {
    case 0:
    case 2:
        x -= 8;
        y -= 6;
        break;
    case 1:
        y -= 3;
        x -= 6;
        colour = byte_7BA034 | 0x7F3F0000;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        y -= 4;
        x -= 8;
        break;
    case 7:
        x -= 5;
        y -= 3;
        break;
    case 8:
        x -= 6;
        y -= 3;
        colour = byte_7BA034 | 0x7F7F00;
        break;
    case 9:
        colour = byte_7BA034 | 0x7F7F00;
        break;
    case 16:
        x -= 2;
        break;
    }
    iconDraw((float)(dword_7E71C8->x0 + x), (float)(dword_7E71C8->y0 + y), dword_784010, colour);
    if (dword_784010 == 15)
        iconDraw((float)(dword_7E71C8->x0 + x), (float)(dword_7E71C8->y0 + y), 50, sub_30A2D0(&dword_783A60));
    if (dword_7844A8->helpState == 1)
        sub_41E30((float)(dword_7E71C8->x0 + x) + dword_7BA038 * 2.0f, (float)(dword_7E71C8->y0 + y), sub_3D7B0(2712), 0x64646480, 0x80);
}

#define PUSH_FLOAT(v) (*g_vtxOut = (v), g_vtxOut++)
#define PUSH_INT(v)   (*(unsigned int *)g_vtxOut = (v), g_vtxOut++)
#define TO_ARGB(c)    (((c) >> 8) | ((c) << 24))

/* a slanted rectangle, one colour above and one below */
void sub_30D120(Rect *rect, float round, unsigned int colour, unsigned int colour2)
{
    if (rect->y0 >= 0.0f && rect->y0 <= dword_4E8CF4 && rect->y1 >= 0.0f && rect->y1 <= dword_4E8CF4) {
        sub_1CD90(2, 146, 3, 4, texGetId(0));
        pushFloat3(rect->x0 + round, rect->y0, 0.0f);
        PUSH_INT(TO_ARGB(colour)); PUSH_FLOAT(0.0f); PUSH_FLOAT(0.0f);
        pushFloat3(rect->x1 + round, rect->y0, 0.0f);
        PUSH_INT(TO_ARGB(colour)); PUSH_FLOAT(0.0f); PUSH_FLOAT(0.0f);
        pushFloat3(rect->x0 - round, rect->y1, 0.0f);
        PUSH_INT(TO_ARGB(colour2)); PUSH_FLOAT(0.0f); PUSH_FLOAT(0.0f);
        pushFloat3(rect->x1 - round, rect->y1, 0.0f);
        PUSH_INT(TO_ARGB(colour2)); PUSH_FLOAT(0.0f); PUSH_FLOAT(0.0f);
        sub_1D380();
    }
}

/* its left and right edge */
void sub_30D300(Rect *rect, float round, float border, unsigned int colour)
{
    if (rect->y0 >= 0.0f && rect->y0 <= dword_4E8CF4 && rect->y1 >= 0.0f && rect->y1 <= dword_4E8CF4) {
        sub_1B090((int)(rect->x0 + round - border), (int)(rect->y0 + 1.0f), (int)(rect->x0 - round - border), (int)(rect->y1 + 1.0f), colour);
        sub_1B090((int)(rect->x1 + round + border + 1.0f), (int)(rect->y0 + 1.0f), (int)(rect->x1 - round + border + 1.0f), (int)(rect->y1 + 1.0f), colour);
    }
}

#define ON_SCREEN(y) ((y) >= 0.0f && (y) <= dword_4E8CF4)

/* cuts a span off at the edges of the screen; 0 = it is outside */
int sub_30D410(float *y0, float *y1)
{
    int result = 0;

    if (*y0 >= 0.0f && *y0 <= dword_4E8CF4 && *y1 >= 0.0f && *y1 <= dword_4E8CF4) {
        result = 1;
    } else if (*y0 < 0.0f && *y1 > dword_4E8CF4) {
        *y0 = 0.0f;
        *y1 = (float)dword_4E8CF4;
        result = 1;
    } else if (*y0 >= 0.0f && *y0 <= dword_4E8CF4 && !ON_SCREEN(*y1)) {
        *y1 = (float)dword_4E8CF4;
        result = 1;
    } else if (*y1 >= 0.0f && *y1 <= dword_4E8CF4 && !ON_SCREEN(*y0)) {
        *y0 = 0.0f;
        result = 1;
    }
    return result;
}

/* a frame round the corner of a cell, for the entries across a corner */
static void sub_30B9B0(int dir, unsigned int colour, ItemPos pos)
{
    float angle = dir == 12 || dir == 14 ? 0.7853982f : 2.3561945f;

    sub_30B7C0(pos.x, pos.y, 0.0f, -0.125f, (1.414f - EDGE), -EDGE, angle, colour);
    sub_30B7C0(pos.x, pos.y, (1.414f - EDGE), -0.125f, 1.414f, EDGE, angle, colour);
    sub_30B7C0(pos.x, pos.y, EDGE, EDGE, 1.414f, 0.125f, angle, colour);
    sub_30B7C0(pos.x, pos.y, 0.0f, -EDGE, EDGE, 0.125f, angle, colour);
}

/* a frame round the place of an entry in the edge of a cell */
static void sub_30BA90(ItemPos pos, int dir, unsigned int colour)
{
    float x, y, w, h;
    float x0, y0, x1, y1;

    switch (dir) {
    case 1:
    case 3:
    case 7:
    case 9:
        x = pos.x + EDGE;
        y = pos.y - EDGE;
        w = 0.875f;
        h = 0.125f;
        break;
    case 2:
    case 4:
    case 8:
    case 10:
        x = pos.x - EDGE;
        y = pos.y + EDGE;
        w = 0.125f;
        h = 0.875f;
        break;
    case 11:
    case 12:
    case 13:
    case 14:
        sub_30B9B0(dir, colour, pos);
        return;
    default:
        x = 0.0f;
        y = 0.0f;
        w = 0.0f;
        h = 0.0f;
        break;
    }
    x1 = w + x;
    y0 = y - EDGE;
    x0 = x - EDGE;
    sub_308B10(x0, y0, x1, y, colour);
    y1 = h + y;
    sub_308B10(x1, y0, x1 + EDGE, y1, colour);
    sub_308B10(x, y1, x1 + EDGE, y1 + EDGE, colour);
    sub_308B10(x0, y, x, y1 + EDGE, colour);
}

#define ARROW 0.45f

/* the arrow that shows one of eight directions, beside a cell */
static void sub_30BC50(int dir, int lit, float x, float y)
{
    if (dword_783F2C >= dword_4E8CF0 * 0.02f) {
        int icon = sub_81C10(dir + 55);
        float away, size, left, top, w, h;
        int alpha;

        if (lit) {
            away = 1.0f;
            size = 1.0f;
        } else {
            size = 0.6f;
            away = 0.75f;
        }
        size *= 0.75f;
        alpha = lit ? byte_7BA034 : 127;
        x += 0.5f;
        y += 0.5f;
        switch (dir) {
        case 0:
            y += away * ARROW;
            break;
        case 1:
            x -= away * ARROW;
            y += away * ARROW;
            break;
        case 2:
            x -= away * ARROW;
            break;
        case 3:
            x -= away * ARROW;
            y -= away * ARROW;
            break;
        case 4:
            y -= away * ARROW;
            break;
        case 5:
            x += away * ARROW;
            y -= away * ARROW;
            break;
        case 6:
            x += away * ARROW;
            break;
        case 7:
            x += away * ARROW;
            y += away * ARROW;
            break;
        }
        left = SCREEN_X(x - size * 0.5f);
        top = SCREEN_Y(y - size * 0.5f);
        w = dword_783F2C * size;
        h = dword_783F28 * size;
        sub_1ED50(icon);
        sub_1B7B0(left, top, left + w, top + h, 0, 0, 512, 512, (alpha & 0xFF) | 0x7F7F7F00);
    }
}

#define DEGREE 0.017453292f

/* the part of a circle that an item covers: its range to both sides of its direction */
static void sub_30D4D0(MapItem *item, float x, float y, unsigned int colour)
{
    Mtx mtx;
    int more = 1;
    float dir = item->unk08 * -45.0f;
    unsigned int dim = (colour & 0xFFFFFF00) | 0x1E;
    float start, end, angle;

    if (item->type == 53 || item->type == 54 || item->type == 55) {
        float low = item->settingF[1] * -180.0f;
        float high = item->settingF[1] * 180.0f;

        floatRangeWiden(&low, &high);
        start = (low + dir) * DEGREE;
        end = (high + dir) * DEGREE;
    } else {
        float half = item->settingF[0] * 180.0f;

        start = (dir - half) * DEGREE;
        end = (half + dir) * DEGREE;
    }
    angle = start;
    do {
        float next = angle + DEGREE;
        Vec3 a, b;

        if (next > end) {
            next = end;
            more = 0;
        }
        a.x = 0.0f;
        b.x = 0.0f;
        a.z = 1.2f;
        b.z = 1.2f;
        a.y = 0.0f;
        b.y = 0.0f;
        sub_153240(&mtx);
        sub_153440(&mtx, angle);
        matTransformPoint(&mtx, &a);
        sub_153240(&mtx);
        sub_153440(&mtx, next);
        matTransformPoint(&mtx, &b);
        add(&a, x, y);
        add(&b, x, y);
        sub_308C00(x, y, x, y, a.x, a.z, b.x, b.z, colour, colour, dim, dim);
        angle = next;
    } while (more);
    sub_30B7C0(x, y, 0.0f, -0.015f, 1.2f, 0.015f, start + 4.712389f, 0x7F7F7F80);
    sub_30B7C0(x, y, 0.0f, -0.015f, 1.2f, 0.015f, end + 4.712389f, 0x7F7F7F80);
}

#define SMALL (dword_4E8CF0 * 0.02f)            /* cells below this have no pictures */
#define LARGE (dword_4E8CF0 * (1.0f / 38.0f))   /* above it only pictures, a dot fades between them */

/* an item on the map: a dot when the cells are small, else its picture, range, mark and number */
static void sub_30D7B0(unsigned int colour, float cellX, float cellY, MapItem *item, unsigned int mark)
{
    int type = item->type;
    ItemDef *def = &word_524F58[type];
    float x = cellX + 0.5f;
    float y = cellY + 0.5f;
    int range = dword_7844A8->screen != 4 || dword_7844A8->newItem.type != -1;

    if (LARGE > dword_783F2C) {
        int texture = texGetId(3);
        float w = dword_783F2C * 0.75f;
        float h = dword_783F28 * 0.75f;
        float left = SCREEN_X(x - 0.375f);
        float top = SCREEN_Y(y - 0.375f);

        if (dword_783F2C >= SMALL)
            colour = (colour & 0xFFFFFF00) | (unsigned char)(0x80 - (unsigned char)(((dword_783F2C - SMALL) * (1.0f / 256.0f))
                / ((LARGE - SMALL) * (1.0f / 256.0f)) * 128.0f));
        sub_1ED50(texture);
        sub_1B7B0(left, top, left + w, top + h, 0, 0,
                  g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, colour);
    }
    if (dword_783F2C >= SMALL) {
        float w = dword_783F2C * 0.75f;
        float h = dword_783F28 * 0.75f;
        float left = SCREEN_X(x - 0.375f);
        float top = SCREEN_Y(y - 0.375f);
        int texture = sub_315D20(type);

        if (LARGE > dword_783F2C)
            colour = (colour & 0xFFFFFF00) | (0x80 - (colour & 0xFF));
        if (type == 69) {
            left = SCREEN_X(x - 0.25f);
            top = SCREEN_Y(y - 0.25f);
            w = dword_783F2C * 0.5f;
            h = dword_783F28 * 0.5f;
            sub_1ED50(sub_81C10(49));
            sub_1B7B0(left, top, left + w, top + h, 0, 0, 256, 256, colour);
        } else {
            sub_1ED50(texture);
            sub_1B7B0(left, top, left + w, top + h, 0, 0,
                      g_texTable->info[texture].width << 4, g_texTable->info[texture].width << 4, colour);
            if ((type == 53 || type == 54 || type == 50 || type == 51 || type == 52 || type == 55)
                && dword_7844A8->selItem == item && range)
                sub_30D4D0(item, x, y, colour);
        }
        if (mark) {
            int font = textSetFont(18);

            if (dword_783F2C > dword_4E8CF0 * (1.0f / 30.0f)) {
                int texture = texGetId(3);
                float markX = SCREEN_X(x - 0.5f);
                float markY = SCREEN_Y(y - 0.5f);
                float w = (dword_783F2C * 0.5f) * 0.5f;
                float h = (dword_783F2C * 0.5f) * 0.5f;

                w += markX;
                h += markY;
                sub_1ED50(texture);
                sub_1B7B0(markX, markY, w, h, 0, 0,
                          g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, mark);
            }
            textSetFont(font);
        }
        if (def->category == 1)
            sub_3091C0(item, x, y);
    }
}

/* the items of a tile on the shown floor */
void sub_30DD40(MapTile *tile)
{
    TileShape *shape = tile->shape[tile->rot];

    if ((unsigned int)(dword_7844A8->floor - tile->z) < (unsigned int)shape->height) {
        MapItem *item;

        for (item = tile->items; item; item = item->next) {
            ItemPos pos;

            pos.x = item->pos.x + (int)tile->x;
            pos.y = item->pos.y + (int)tile->y;
            pos.z = item->pos.z + (int)tile->z;
            if (pos.z == dword_7844A8->floor) {
                unsigned int colour = word_524F58[item->type].unk04;
                unsigned int mark = item->variant < 0 ? 0 : 0x5064787F;

                if ((dword_7844A8->screen == 4 && dword_7844A8->state != 2) || dword_7844A8->screen == 3) {
                    colour = (colour & 0xFFFFFF00) | 0x28;
                    if (mark)
                        mark = (mark & 0xFFFFFF00) | 0x28;
                }
                sub_30D7B0(colour, pos.x, pos.y, item, mark);
            }
        }
        sub_309A80(1);
    }
}

/* does an entry of the other tile (sub_2F8780) or a wall (sub_2F8140) leave this side of the link open? */
#define WALL(x, y, side) (sub_2F8140(x, y, z) & (side))
#define ENTRY(x, y, length) sub_2F8780(dword_7844A8->hoverTile, x, y, (int)(link->level + tile->z), link->kind, length)

/* does the editor show the tile as a shape with its light? A test of its own: the original loads the screen again for it (guess) */
static __inline int showsLight(void)
{
    return dword_7844A8->screen == 2 || (dword_7844A8->screen == 4 && dword_7844A8->state == 6);
}

/* does the screen of the editor show the items? A function of its own is a guess: the original makes the value of the whole test, and the part
   for screen 3 is reached with screen 4 too */
static __inline int showsItems(void)
{
    return dword_7844A8->screen == 1 || (dword_7844A8->screen == 4 && dword_7844A8->state != 6) || dword_7844A8->screen == 3;
}

/* a tile: its floor, its walls, its items and its light.
   mode: 0 plain, 1 selected, 2 held, 3 held and does not fit, 4 and 5 marked, 6 the floor below, 8 to 10 in a menu.
   The name frame for the grey of the light's edge is a guess: with the number in the call the first of the two last rectangles is written in, in the original both are calls.
   The links count with a variable of their own, n, and the far corner stands in both calls: with a shared one or with locals for the corner two loads of case 3 are exchanged */
void sub_30DE40(float x, float y, TileShape *shape, int mode, MapTile *tile, float alpha, int links)
{
    unsigned int bright, shade, dark;
    int layer;
    int i, j;
    float cellY;
    float cellX;

    switch (mode) {
    case 1:
        bright = colourScaleAlpha(byte_7BA034 | 0x54545400, alpha);
        shade = colourScaleAlpha(byte_7BA034 | 0x32323200, alpha);
        dark = colourScaleAlpha(byte_7BA034 | 0x1E1E1E00, alpha);
        break;
    case 2:
        bright = colourScaleAlpha(byte_7BA17C | 0x503C5A00, alpha);
        shade = colourScaleAlpha(byte_7BA17C | 0x3C324600, alpha);
        dark = colourScaleAlpha(byte_7BA17C | 0x0F0F0F00, alpha);
        break;
    case 3:
        bright = colourScaleAlpha(byte_7BA17C | 0x7F323200, alpha);
        shade = colourScaleAlpha(byte_7BA17C | 0x3C141400, alpha);
        dark = colourScaleAlpha(byte_7BA17C | 0x28000000, alpha);
        break;
    case 4:
        bright = colourScaleAlpha(byte_7BA17C | 0x7F7F00, alpha);
        shade = colourScaleAlpha(byte_7BA17C | 0x3F3F00, alpha);
        dark = colourScaleAlpha(byte_7BA17C | 0x2B2B00, alpha);
        break;
    case 5:
        bright = colourScaleAlpha(byte_7BA034 | 0x647F7F00, alpha);
        shade = colourScaleAlpha(byte_7BA034 | 0x3F3F00, alpha);
        dark = colourScaleAlpha(byte_7BA034 | 0x2B2B00, alpha);
        break;
    case 6:
        bright = colourScaleAlpha(0x3232325A, alpha);
        shade = colourScaleAlpha(0x1414145A, alpha);
        dark = colourScaleAlpha(0x3C, alpha);
        break;
    case 7:
        bright = colourScaleAlpha(0x507F5040, alpha);
        shade = colourScaleAlpha(0x1E321E40, alpha);
        dark = colourScaleAlpha(0x0A1E0A40, alpha);
        break;
    case 8:
        bright = colourScaleAlpha(0x40404064, alpha);
        shade = colourScaleAlpha(0x1E1E1E2D, alpha);
        dark = colourScaleAlpha(0x0F0F0F2D, alpha);
        break;
    case 9:
        bright = colourScaleAlpha(0x5A5A5A78, alpha);
        shade = colourScaleAlpha(0x3C3C3C5A, alpha);
        dark = colourScaleAlpha(1, alpha);
        break;
    default:
        bright = colourScaleAlpha(0x5A5A5A80, alpha);
        shade = colourScaleAlpha(0x2828285A, alpha);
        dark = colourScaleAlpha(0x1414145A, alpha);
        break;
    }
    layer = dword_7844A8->floor - (int)tile->z;
    if ((unsigned int)layer >= (unsigned int)shape->height)
        layer = shape->height - 1;
    for (j = 0; j < shape->depth; j++) {
        cellY = j + y;
        for (i = 0; i < shape->width; i++) {
            short kind = shape->cells[layer][j * shape->width + i];

            if (kind) {
                cellX = i + x;

                if (dword_78400C && !sub_334730(tile, layer)) {
                    sub_308B10(cellX, cellY, cellX + 1.0f, cellY + 1.0f, dark);
                } else if (!(kind & 0x500)) {
                    if (!(kind & 0xA00)) {
                        if (kind & 0x80)
                            sub_308B10(cellX, cellY, cellX + 1.0f, cellY + 1.0f, bright);
                        else if (kind & 0x1000)
                            sub_308B10(cellX, cellY, cellX + 1.0f, cellY + 1.0f, dark);
                        else
                            sub_308B10(cellX, cellY, cellX + 1.0f, cellY + 1.0f, shade);
                    } else {
                        float at;

                        sub_308B10(cellX, cellY, cellX + 1.0f, cellY + 1.0f, dark);
                        for (at = 0.0f; at < 1.0f; at += 0.1f)
                            sub_308B10(cellX, at + cellY, cellX + 1.0f, cellY + LINE + at, shade);
                    }
                } else {
                    float at;

                    sub_308B10(cellX, cellY, cellX + 1.0f, cellY + 1.0f, dark);
                    for (at = 0.0f; at < 1.0f; at += 0.1f)
                        sub_308B10(at + cellX, cellY, cellX + LINE + at, cellY + 1.0f, shade);
                }
            }
        }
    }
    for (j = 0; j < shape->depth; j++) {
        cellY = j + y;
        for (i = 0; i < shape->width; i++) {
            int cell = shape->cells[layer][j * shape->width + i];

            if (cell) {
                char sides = 0;
                cellX = i + x;

                if (!(cell & 1) && (j == 0 || !shape->cells[layer][(j - 1) * shape->width + i])) {
                    sub_308B10(cellX, cellY, cellX + 1.0f, cellY + 0.125f, bright);
                    sides = 3;
                }
                if (!(cell & 2) && (i == shape->width - 1 || !shape->cells[layer][j * shape->width + i + 1])) {
                    sub_308B10(cellX + 1.0f - 0.125f, (sides & 2 ? 0.125f : 0.0f) + cellY, cellX + 1.0f, cellY + 1.0f, bright);
                    sides |= 10;
                }
                if (!(cell & 4) && (j == shape->depth - 1 || !shape->cells[layer][(j + 1) * shape->width + i])) {
                    sub_308B10(cellX, cellY + 1.0f - 0.125f, cellX + 1.0f - (sides & 8 ? 0.125f : 0.0f), cellY + 1.0f, bright);
                    sides |= 12;
                }
                if (!(cell & 8) && (i == 0 || !shape->cells[layer][j * shape->width + i - 1]))
                    sub_308B10(cellX, (sides & 1 ? 0.125f : 0.0f) + cellY, cellX + 0.125f, cellY + 1.0f - (sides & 4 ? 0.125f : 0.0f), bright);
                if (cell & 0x10000)
                    sub_308B10(cellX, cellY - EDGE, cellX + 1.0f, cellY + EDGE, bright);
                if (cell & 0x20000)
                    sub_308B10(cellX + 1.0f - EDGE, cellY, cellX + (1.0f + EDGE), cellY + 1.0f, bright);
                if (cell & 0x40000)
                    sub_308B10(cellX, cellY + 1.0f - EDGE, cellX + 1.0f, cellY + (1.0f + EDGE), bright);
                if (cell & 0x80000)
                    sub_308B10(cellX - EDGE, cellY, cellX + EDGE, cellY + 1.0f, bright);
                if (cell & 0x100000) {
                    sub_308C00(cellX - EDGE, cellY, cellX + EDGE, cellY - EDGE, cellX + 1.0f, cellY + (1.0f + EDGE),
                               cellX + (1.0f + EDGE), cellY + 1.0f - EDGE, bright, bright, bright, bright);
                    sub_308B10(cellX, cellY - EDGE, cellX + EDGE, cellY + EDGE, bright);
                    sub_308B10(cellX + 1.0f, cellY + 1.0f - EDGE, cellX + (1.0f + EDGE), cellY + (1.0f + EDGE), bright);
                }
                if (cell & 0x200000) {
                    sub_308C00(cellX + 1.0f, cellY - EDGE, cellX + (1.0f + EDGE), cellY + EDGE, cellX - EDGE, cellY + 1.0f,
                               cellX + EDGE, cellY + (1.0f + EDGE), bright, bright, bright, bright);
                    sub_308B10(cellX + 1.0f - EDGE, cellY, cellX + (1.0f + EDGE), cellY + EDGE, bright);
                    sub_308B10(cellX, cellY + 1.0f - EDGE, cellX + EDGE, cellY + (1.0f + EDGE), bright);
                }
            }
        }
    }
    if (links) {
        int n;

        for (n = 0; n < shape->numLinks; n++) {
            TileLink *link = &shape->links[n];
            float half = alpha * 0.5f;

            if ((unsigned int)(dword_7844A8->floor - tile->z) == link->level && link->unk05 != 2) {
                float linkX = link->unk01 + x;
                float linkY = link->unk02 + y;
                float z = (float)dword_7844A8->floor;
                int atX = (int)linkX;
                int atY = (int)linkY;
                unsigned int colour;

                if (mode == 9)
                    colour = colourScaleAlpha(0x645F7F5A, half);
                else if (mode == 8)
                    colour = colourScaleAlpha(0x645F7F78, half);
                else if (mode == 6)
                    colour = colourScaleAlpha(0x645F7F32, half);
                else
                    colour = colourScaleAlpha(0x645F7F64, half);
                if (link->unk05 == 1 && link->side > 1) {
                    switch (link->kind) {
                    case 1:
                        if (!WALL(linkX, linkY - 1.0f, 4) || ENTRY(atX, atY, link->side) < 0) {
                            int k;

                            for (k = 0; k < link->side; k++) {
                                linkX = link->unk01 + k + x;

                                if (!WALL(linkX, linkY - 1.0f, 4) || ENTRY((int)linkX, atY, 1) < 0)
                                    sub_308B10(linkX, linkY, linkX + 1.0f, linkY + EDGE, colour);
                            }
                        }
                        break;
                    case 2:
                        if (!WALL(linkX, linkY, 8) || ENTRY(atX, atY, link->side) < 0) {
                            int k;

                            for (k = 0; k < link->side; k++) {
                                linkY = link->unk02 + k + y;

                                if (!WALL(linkX, linkY, 8) || ENTRY(atX, (int)linkY, 1) < 0)
                                    sub_308B10(linkX - EDGE, linkY, linkX, linkY + 1.0f, colour);
                            }
                        }
                        break;
                    case 3:
                        if (!WALL(linkX, linkY, 1) || ENTRY(atX, atY, link->side) < 0) {
                            int k;

                            for (k = 0; k < link->side; k++) {
                                linkX = link->side + link->unk01 - k - 1 + x;

                                if (!WALL(linkX, linkY, 1) || ENTRY((int)linkX, atY, 1) < 0)
                                    sub_308B10(linkX, linkY - EDGE, linkX + 1.0f, linkY, colour);
                            }
                        }
                        break;
                    case 4:
                        if (!WALL(linkX - 1.0f, linkY, 2) || ENTRY(atX, atY, link->side) < 0) {
                            int k;

                            for (k = 0; k < link->side; k++) {
                                linkY = link->side - k + link->unk02 - 1 + y;

                                if (!WALL(linkX - 1.0f, linkY, 2) || ENTRY(atX, (int)linkY, 1) < 0)
                                    sub_308B10(linkX, linkY, linkX + EDGE, linkY + 1.0f, colour);
                            }
                        }
                        break;
                    }
                } else {
                    switch (link->kind) {
                    case 1:
                        if (!WALL(linkX, linkY - 1.0f, 4) || ENTRY(atX, atY, link->side) == -1)
                            sub_308B10(linkX, linkY, link->side + linkX, linkY + EDGE, colour);
                        break;
                    case 2:
                        if (!WALL(linkX, linkY, 8) || ENTRY(atX, atY, link->side) == -1)
                            sub_308B10(linkX - EDGE, linkY, linkX, link->side + linkY, colour);
                        break;
                    case 3:
                        if (!WALL(linkX, linkY, 1) || ENTRY(atX, atY, link->side) == -1)
                            sub_308B10(linkX, linkY - EDGE, link->side + linkX, linkY, colour);
                        break;
                    case 4:
                        if (!WALL(linkX - 1.0f, linkY, 2) || ENTRY(atX, atY, link->side) == -1)
                            sub_308B10(linkX, linkY, linkX + EDGE, link->side + linkY, colour);
                        break;
                    }
                }
            }
        }
    }
    if (mode != 8 && mode != 9 && mode != 10 && mode != 6) {
        if (showsItems()) {
            sub_30DD40(tile);
        } else if (showsLight()) {
            float x0 = shape->width * 0.5f + x - 0.25f;
            float y0 = shape->depth * 0.5f + y - 0.25f;
            unsigned int colour = sub_30A2D0(&tile->light);
            unsigned int frame = 0x78787880;

            sub_308B10(x0, y0, x0 + 0.5f, y0 + 0.5f, frame);
            sub_308B10(x0 + EDGE, y0 + EDGE, x0 + 0.5f - EDGE, y0 + 0.5f - EDGE, colour);
        }
    }
}

static __inline int lineKind(int v)
{
    v %= 4;
    if (v == 2 || v == -2)
        return 2;
    return v != 0;
}

/* the lines of the grid; what lies outside the map is dark */
void sub_30A550(void)
{
    float right, bottom, x, y, x0, y0, atX, atY;
    unsigned int colours[3];
    int i, w, h, shade;

    sub_19D70(1);
    sub_19650(0);
    sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, 0x07060C7F);
    sub_19D70(2);
    x0 = (float)(int)dword_783DD8;
    right = dword_783DD8 + dword_783DE0;
    y0 = (float)(int)dword_783CC0;
    bottom = dword_783CC0 + dword_783DDC;
    w = (int)(right - x0);
    h = (int)(bottom - y0);
    shade = ((w * dword_783CCC + (dword_783DE4 - w) * h) << 8) / (dword_783DE4 * dword_783CCC * 2);
    for (i = 0; i < 3; i++)
        colours[i] = ((dword_52CEC8[i][0] - shade) << 24) | (((dword_52CEC8[i][1] - shade) & 0xFF) << 16)
            | (((dword_52CEC8[i][2] - shade) & 0xFF) << 8) | (unsigned char)(dword_52CEC8[i][3] * dword_7844A8->unk0022C);
    atX = dword_783DD8;
    atY = dword_783CC0;
    for (x = x0; x < right; x += 1.0f) {
        int kind = lineKind((int)x);
        int at = (int)SCREEN_X(x);
        
        sub_1B090(at, (int)SCREEN_Y(atY), at, (int)SCREEN_Y(dword_783DDC + atY), colours[kind]);
    }
    for (y = y0; y < bottom; y += 1.0f)
        sub_1B090((int)SCREEN_X(atX), (int)SCREEN_Y(y), (int)SCREEN_X(dword_783DE0 + atX), (int)SCREEN_Y(y), colours[lineKind((int)y)]);
    sub_19D70(1);
    if ((unsigned int)(0.0f - dword_783DD8) < dword_783DE0)
        mapRect(dword_783DD8, dword_783CC0, 0.0f, dword_783CC0 + dword_783DDC, 0x80);
    if ((unsigned int)(MAP_W - dword_783DD8) < dword_783DE0)
        mapRect(MAP_W, dword_783CC0, dword_783DD8 + dword_783DE0, dword_783CC0 + dword_783DDC, 0x80);
    if ((unsigned int)(0.0f - dword_783CC0) < dword_783DDC)
        mapRect(dword_783DD8, dword_783CC0, dword_783DD8 + dword_783DE0, 0.0f, 0x80);
    if ((unsigned int)(MAP_D - dword_783CC0) < dword_783DDC)
        mapRect(dword_783DD8, MAP_D, dword_783DD8 + dword_783DE0, dword_783CC0 + dword_783DDC, 0x80);
}

/* the column behind the menu at the left (0) or right side, open as far as the menu player has it. */
static void sub_30C440(int style, int side, int box, int split)
{
    ItemStyle *item = itemStyleFind(style);
    BoxStyle *look = boxStyleFind(box);
    int texture = texGetId(0);
    int u = g_texTable->info[texture].width << 4;
    int v = g_texTable->info[texture].height << 4;
    float alpha = CURSOR.unkEC[side];
    float open = CURSOR.unkE4[side];
    unsigned int colour[4];
    unsigned int back;
    Menu *menu;
    float x0, x1, y0, y1, height, topPart, bottomPart, end;
    int whole;

    colour[0] = colourScaleAlpha(look->unk50[0], alpha);
    colour[1] = colourScaleAlpha(look->unk50[1], alpha);
    colour[2] = colourScaleAlpha(look->unk50[2], alpha);
    colour[3] = colourScaleAlpha(look->unk50[3], alpha);
    back = colourScaleAlpha(look->unk3C[3], alpha);
    back = SWAP_COLOUR(back);
    menu = sub_774B0();
    sub_1ED50(texture);
    sub_19650(0);
    sub_19D70(1);
    if (side == 0) {
        x0 = 0.0f;
        x1 = dword_7BA038 * open + dword_7BA180;
    } else {
        x0 = dword_7BA038 * open + dword_7BA180;
        x1 = (float)dword_4E8CF0;
    }
    sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
    topPart = item->unk0C[1] * dword_7BA188;
    bottomPart = item->unk0C[3] * dword_7BA188;
    y0 = menu->unkAC;
    y1 = menu->unkB4 + y0;
    height = y1 - y0 > 1.0f ? y1 - y0 : 1.0f;
    whole = y1 >= dword_7BA188 * 93.5f + dword_7BA184;
    if (!split && whole && (menu->unk218 & 1))
        end = dword_7BA188 * 100.0f + dword_7BA184;
    else
        end = y1;
    if (!split) {
        sub_1F7B0(x0, y0, x1, end, 1.0f, 0, 0, u, v, back, back, back, back);
        sub_1F7B0(x0, y0, x1, end, 1.0f, 0, 0, u, v, SWAP_COLOUR(colour[0]), SWAP_COLOUR(colour[1]), SWAP_COLOUR(colour[2]), SWAP_COLOUR(colour[3]));
    } else {
        float inverse = 1.0f / height;
        float share = inverse * topPart;
        float share2 = 1.0f - inverse * bottomPart;
        unsigned int a, b, c, d;

        a = sub_154D50(colour[2], colour[0], 0.0f);
        b = sub_154D50(colour[3], colour[1], 0.0f);
        c = colourScaleAlpha(sub_154D50(colour[2], colour[0], share), 0.3f);
        d = colourScaleAlpha(sub_154D50(colour[3], colour[1], share), 0.3f);
        sub_1F7B0(x0, y0, x1, y0 + topPart, 1.0f, 0, 0, u, v, SWAP_COLOUR(a), SWAP_COLOUR(b), SWAP_COLOUR(c), SWAP_COLOUR(d));
        a = colourScaleAlpha(sub_154D50(colour[2], colour[0], share2), 0.3f);
        b = colourScaleAlpha(sub_154D50(colour[3], colour[1], share2), 0.3f);
        c = sub_154D50(colour[2], colour[0], 1.0f);
        d = sub_154D50(colour[3], colour[1], 1.0f);
        sub_1F7B0(x0, y1 - bottomPart, x1, y1, 1.0f, 0, 0, u, v, SWAP_COLOUR(a), SWAP_COLOUR(b), SWAP_COLOUR(c), SWAP_COLOUR(d));
    }
    if (!split && !whole) {
        unsigned int shadow = colourScaleAlpha(0x1818217F, alpha);
        unsigned int light = SWAP_COLOUR(colourScaleAlpha(0x7F7F7F1E, alpha));
        float top = y1 + 1.0f;
        float bottom = y1 + 5.0f;
        int line = texGetId(1);
        int lineU = g_texTable->info[line].width << 4;
        int lineV = g_texTable->info[line].height << 4;

        sub_1EFB0((int)x0, (int)top, (int)x1, (int)bottom, shadow);
        sub_19D70(2);
        sub_1ED50(line);
        sub_1F7B0(x0, top, x1, bottom, 0.0f, 0, 0, lineU, lineV, light, light, light, light);
    }
}

/* both columns, when they are open */
static void sub_30CB30(int split)
{
    if (CURSOR.unkE4[0] > 0.001f)
        sub_30C440(1, 0, 0, split);
    if (CURSOR.unkE4[1] < 99.999f)
        sub_30C440(2, 1, 0, split);
}

/* the map with everything on it, and what is about to be placed */
void sub_310A20(void)
{
    int shown = dword_7844A8->screen != 4;
    unsigned int colour;

    sub_19D70(0);
    sub_30A550();
    sub_19D70(1);
    sub_310100();
    sub_310310();
    if (dword_7844A8->flags2 & 0x44088)
        return;
    if (dword_7844A8->screen == 3)
        sub_309A80(0);
    if ((dword_7844A8->screen == 1 || dword_7844A8->screen == 3 || (dword_7844A8->screen == 4 && dword_7844A8->state != 6))
        && dword_7844A8->selTile) {
        float x = dword_7844A8->x;
        float y = dword_7844A8->y;
        int filter = sub_19D70(2);

        if (!(dword_7844A8->flags2 & 4))
            colour = byte_7BA17C | 0xFE000001;
        else
            colour = byte_7BA034 | 0xFE0000;
        colour >>= 1;
        if (!(dword_7844A8->screen == 1 && ((dword_7844A8->newItem.type > -1 && sub_2F7DA0(dword_7844A8->newItem.type)) || dword_7844A8->selZone > -1))
            && !(dword_7844A8->screen == 4 && (dword_7844A8->state == 3 || dword_7844A8->state == 5)))
            sub_308B10(x, y, x + 1.0f, y + 1.0f, colour);
        sub_19D70(filter);
        if (dword_7844A8->screen == 1 || dword_7844A8->screen == 4) {
            if (dword_7844A8->newItem.type >= 0 && !sub_2F7DA0(dword_7844A8->newItem.type)) {
                MapItem *item = &dword_7844A8->newItem;
                ItemDef *def = &word_524F58[item->type];

                if (dword_7844A8->flags2 & 4)
                    colour = byte_7BA034 | 0x407F4000;
                else
                    colour = byte_7BA17C | 0x7F404000;
                if (item->variant >= 0)
                    sub_30D7B0(colour, x, y, item, 0x5064787F);
                else
                    sub_30D7B0(colour, x, y, item, 0);
                if ((def->flags & 1) && (dword_7844A8->flags2 & 4))
                    sub_30BC50(item->unk08, 1, x, y);
            } else if (dword_7844A8->selItem && !sub_2F7DA0(dword_7844A8->selItem->type)) {
                if ((word_524F58[dword_7844A8->selItem->type].flags & 1) && shown)
                    sub_30BC50(dword_7844A8->selItem->unk08, 0, x, y);
            }
        }
        if (dword_7844A8->screen == 3) {
            if (dword_7844A8->curObject >= 0) {
                EditorObject *object = &dword_7844A8->objects[dword_7844A8->curObject];

                if ((object->kind == 0 || object->kind == 2 || object->kind == 4) && (dword_7844A8->flags2 & 4))
                    sub_30BC50(object->direction, 1, x, y);
            } else if (dword_7844A8->selObject >= 0) {
                EditorObject *object = &dword_7844A8->objects[dword_7844A8->selObject >> 16];

                if (object->kind == 0 || object->kind == 2 || object->kind == 4)
                    sub_30BC50(object->direction, 0, x, y);
            }
        }
    }
    if ((dword_7844A8->screen == 1 || dword_7844A8->screen == 4) && sub_2F7DA0(dword_7844A8->newItem.type) && dword_7844A8->selTile) {
        TileShape *shape = dword_7844A8->selTile->shape[dword_7844A8->selTile->rot];
        int i, k;

        colour = (((byte_7BA034 + 32) & 0xFF) << 16) | 0x20002050;
        for (i = 0; i < shape->numLinks; i++) {
            TileLink *link = &shape->links[i];

            if (dword_7844A8->selTile->z + link->level == dword_7844A8->floor) {
                ItemPos pos;

                pos.x = (int)(link->unk01 + dword_7844A8->selTile->x);
                pos.y = (int)(link->unk02 + dword_7844A8->selTile->y);
                pos.z = (int)(dword_7844A8->selTile->z + link->level);
                if (link->unk05 == 1) {
                    for (k = 0; k < link->side; k++) {
                        int across;

                        switch (link->kind) {
                        case 1:
                        case 3:
                            across = 1;
                            pos.x = (int)(pos.x + (k ? 1.0f : 0.0f));
                            break;
                        default:
                            across = 0;
                            pos.y = (int)(pos.y + (k ? 1.0f : 0.0f));
                            break;
                        }
                        if (sub_3344E0(pos, across))
                            sub_30BA90(pos, link->kind, colour);
                    }
                } else {
                    int across;

                    switch (link->kind) {
                    case 1:
                    case 3:
                        across = 1;
                        break;
                    default:
                        across = 0;
                        break;
                    }
                    if (sub_3344E0(pos, across))
                        sub_30BA90(pos, link->kind, colour);
                }
            }
        }
    }
    if ((dword_7844A8->screen == 1 || (dword_7844A8->screen == 4 && (dword_7844A8->state == 3 || dword_7844A8->state == 5))
         || (dword_7844A8->screen == 4 && sub_2F7DA0(dword_7844A8->newItem.type)))
        && dword_7844A8->linkTile && dword_7844A8->link > -1) {
        MapTile *tile = dword_7844A8->linkTile;
        TileLink *link = &tile->shape[tile->rot]->links[dword_7844A8->link];
        float x;
        float y;
        ItemPos pos;
        int across;

        colour = (((byte_7BA17C + 32) & 0xFF) << 16) | 0x80002050;
        across = 0;
        x = link->unk01 + tile->x;
        y = link->unk02 + tile->y;
        if (link->kind <= 7) {
            if (link->kind & 1) {
                x = (float)(int)CURSOR_X;
                across = 1;
            } else {
                y = (float)(int)CURSOR_Y;
            }
        }
        pos.x = (int)x;
        pos.y = (int)y;
        pos.z = dword_7844A8->floor;
        if (sub_3344E0(pos, across))
            sub_30BA90(pos, link->kind, colour);
    } else if ((dword_7844A8->screen == 1 || (dword_7844A8->screen == 4 && (dword_7844A8->state == 3 || dword_7844A8->state == 5)))
        && dword_7844A8->selZone > -1) {
        ItemPos pos;

        colour = (((byte_7BA17C + 32) & 0xFF) << 16) | 0x80002050;
        pos.x = dword_7844A8->list[0].entry[dword_7844A8->selZone].x;
        pos.y = dword_7844A8->list[0].entry[dword_7844A8->selZone].y;
        pos.z = dword_7844A8->list[0].entry[dword_7844A8->selZone].z;
        if (dword_7844A8->list[0].entry[dword_7844A8->selZone].unk06 >= 11) {
            pos.y++;
            if (dword_7844A8->list[0].entry[dword_7844A8->selZone].unk06 == 11 || dword_7844A8->list[0].entry[dword_7844A8->selZone].unk06 == 13)
                pos.x++;
            sub_30BA90(pos, dword_7844A8->list[0].entry[dword_7844A8->selZone].unk06, colour);
        } else {
            if (dword_7844A8->list[0].entry[dword_7844A8->selZone].unk06 & 1)
                sub_30BA90(pos, 1, colour);
            else
                sub_30BA90(pos, 2, colour);
        }
    }
    if (dword_7844A8->flags2 & 0x20)
        sub_30B560();
    else
        sub_3108D0();
}

static __inline int lightMoves(TileLight *light)
{
    return light->unk04 == 3 || light->unk04 == 2;
}

/* the whole screen of the map maker: the map, the line of text about what is under the cursor, the menus and the cursor */
void sub_3111F0(void)
{
    int blend = sub_19650(0);

    sub_19D70(1);
    if (dword_7844A8->flags2 & 0x2000000) {
        Menu *menu = menuGetFocused(CURSOR.root);

        sub_19D70(0);
        sub_30A550();
        sub_19D70(1);
        sub_32DBA0();
        sub_30BE60();
        sub_32F740(menu);
        sub_30B480(menu);
        return;
    }
    sub_310A20();
    if (!(dword_7844A8->flags & 0x8000)) {
        sub_336570(8);
        if (!(dword_7844A8->flags2 & 0x44088) || (sub_774B0() && (sub_774B0()->unk218 & 8)))
            sub_30BE60();
        if (((dword_7844A8->flags2 & 0x4044088) || menuGetFocused(CURSOR.root) != dword_7842A8) && !(dword_7844A8->flags2 & 0x4000000)) {
            sub_335790();
        } else {
            char *text = 0;
            char *extra = 0;
            int placed = 0;
            MapItem *item = 0;
            int type = -1;
            int high = 0;
            ItemDef *def;

            if (dword_7844A8->screen != 1 && dword_7844A8->screen != 4) {
                if (dword_7844A8->screen == 2 && dword_7844A8->selTile) {
                    if (lightMoves(&dword_7844A8->selTile->light) && !(dword_7844A8->flags2 & 0x4000000))
                        high = 1;
                    text = strFormat("%s %s", sub_3D7B0(2688), sub_3D7B0(dword_52CDF0[dword_7844A8->selTile->light.unk04]));
                }
            } else {
                item = sub_2F82E0();
                if (dword_7844A8->flags2 & 0x4000000)
                    item = dword_7844A8->selItem;
                if (dword_7844A8->selZone > -1) {
                    PlacedEntry *e = &dword_7844A8->list[0].entry[dword_7844A8->selZone];
                    int kind = sub_2F8020(e->kind);

                    def = &word_524F58[kind];
                    type = kind;
                    placed = 1;
                    if (e->id != -1 && !sub_31DBC0(e->id))
                        text = dword_7844A8->groups[e->id].name;
                    else
                        text = sub_3D7B0(def->text);
                } else if (dword_7844A8->selTile && item) {
                    def = &word_524F58[item->type];
                    type = item->type;
                    if (def->flags & 0x1000)
                        extra = sub_303350(item->type);
                    if (item->variant != -1 && !sub_31DBC0(item->variant))
                        text = dword_7844A8->groups[item->variant].name;
                    else
                        text = sub_3D7B0(def->text);
                }
            }
            if (text && item && !placed && dword_7844A8->screen != 2) {
                if (word_524F58[item->type].flags & 0x1000)
                    extra = sub_303350(item->type);
                if (extra)
                    text = strFormat("%s (%s)", text, extra);
            }
            if (!(dword_7844A8->flags2 & 0x4000000)) {
                sub_30C3C0();
                if (dword_7844A8->screen == 0 && !(dword_7844A8->flags2 & 0x2000000)) {
                    float marginX = dword_7BA038;
                    float marginY = dword_7BA188;
                    float x0 = (sub_22B40() + dword_7BA038 * 5.0f) - marginX;
                    float y0 = (((dword_4E8CF4 - sub_22B90()) - dword_7BA188 * 8.0f) - ((dword_7BA038 * 22.0f) * dword_4E8CF4) / dword_4E8CF0) - marginY;
                    float x1 = ((sub_22B40() + dword_7BA038 * 5.0f) + dword_7BA038 * 22.0f) + marginX;
                    float y1 = ((((dword_4E8CF4 - sub_22B90()) - dword_7BA188 * 8.0f) - ((dword_7BA038 * 22.0f) * dword_4E8CF4) / dword_4E8CF0) + ((dword_7BA038 * 22.0f) * dword_4E8CF4) / dword_4E8CF0) + marginY;

                    if (dword_7844A8->selTile) {
                        int number = (unsigned char)dword_529510[dword_7844A8->selTile->type].unk04;

                        sub_30CCD0((int)x0, (int)y0, (int)x1, (int)y1);
                        sub_32DBA0();
                        text = strFormat("%d.%s", number, sub_3D7B0(dword_7844A8->selTile->shape[0]->unk08));
                    } else if (dword_7844A8->held && !dword_7844A8->held->next) {
                        int number = (unsigned char)dword_529510[dword_7844A8->held->type].unk04;

                        sub_30CCD0((int)x0, (int)y0, (int)x1, (int)y1);
                        sub_32DBA0();
                        text = strFormat("%d.%s", number, sub_3D7B0(dword_7844A8->held->shape[0]->unk08));
                    }
                }
            }
            sub_3357B0(text, 0, type, high);
        }
        sub_30C3C0();
        sub_30CB90();
    }
    sub_19650(0);
    sub_30CB30(0);
    sub_78950(dword_7842A8, 1);
    sub_19D70(1);
    sub_19650(0);
    sub_30CB30(1);
    sub_78950(dword_7842A8, 2);
    sub_336570(0);
    sub_336570(2);
    sub_336570(3);
    sub_336570(7);
    sub_336570(9);
    if (dword_7BA260[sub_774B0()->player].unk10[0] && !(sub_774B0()->flags & 0x40000))
        sub_30CF60();
    sub_19650(blend);
}
