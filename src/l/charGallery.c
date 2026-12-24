/* the gallery of the characters: a table of small pictures, and the page of one of them */
#include <math.h>
#include "front.h"
#include "menu.h"
#include "text.h"
#include "texture.h"
#include "draw.h"
#include "game.h"
#include "net.h"
#include "maths.h"
#include "profile.h"
#include "panels.h"
#include "screen.h"
#include "icons.h"
#include "rules.h"

#define NUM_CHARACTERS (sizeof(unk_521A18) / sizeof(unk_521A18[0]))
#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 0x200) & 0x7FF]
#define ALPHA(value) (((unsigned int)(value) << 24) | 0x7F7F7F)

extern int   dword_7613F8;                      /* the character that is chosen */
extern float dword_78AE04;                      /* time of the wave of light over the pictures (guess) */


static __inline int isUnlocked(int group, int id)
{
    return sub_1CD980(id, group);
}

/* the chosen one: larger than its place */
static void sub_2CE580(Menu *menu, MenuItem *item, Rect *rect)
{
    unsigned int colour = ALPHA(menu->alpha * 127.0f);
    float x0 = rect->x0;
    int index = item->id;
    float x1 = rect->x1;
    int texture, width, height;

    if (isUnlocked(unk_521A18[index].group, unk_521A18[index].id) && unk_521A18[index].value != -1) {
        texture = texGetId(unk_521A18[index].value);
    } else {
        sub_2D76B0((int)(x0 - 4.0f), (int)(rect->y0 - 4.0f), (int)(x1 + 4.0f), (int)(rect->y1 + 4.0f), 10, menu->alpha);
        texture = texGetId(unk_521A18[index].unk10);
        colour = ALPHA(menu->alpha * 96.0f);
    }
    width = g_texTable->info[texture].width;
    height = g_texTable->info[texture].height;
    sub_19D70(1);
    sub_1ED50(texture);
    sub_1BA70(x0 - 5.0f, rect->y0 - 5.0f, x1 + 5.0f, rect->y1 + 5.0f, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
}

/* one of the others: a wave of light runs over the table. The fourth corner uses the width where the height is meant */
static void sub_2CE710(Menu *menu, MenuItem *item, Rect *rect)
{
    float x0 = rect->x0;
    float x1 = rect->x1;
    unsigned int colour = ALPHA(menu->alpha * 127.0f);
    float scale = dword_74CF64 ? 1.14f : 1.0f;
    int index = item->id;
    int texture, width, height;
    float light, halfWidth, halfHeight, stepY, size, x, y;
    unsigned int corner[4];

    if (isUnlocked(unk_521A18[index].group, unk_521A18[index].id) && unk_521A18[index].value != -1) {
        texture = texGetId(unk_521A18[index].value);
    } else {
        sub_2D76B0((int)(rect->x0 + 2.0f), (int)(rect->y0 + 2.0f), (int)(rect->x1 - 2.0f), (int)(rect->y1 - 2.0f), 8, menu->alpha);
        texture = texGetId(unk_521A18[index].unk10);
    }
    light = menu->alpha * 78.0f;
    width = g_texTable->info[texture].width;
    height = g_texTable->info[texture].height;
    halfWidth = (float)(width >> 1);
    stepY = (float)height + 1.0f;
    size = scale * 0.45f;
    x = ((((float)width) + 1.0f) * (float)(index % 5) + halfWidth) * 0.45f + (x0 + 5.0f) - halfWidth * 0.45f;
    halfHeight = (float)(height >> 1);
    y = ((((float)index) * 0.19607842f) * stepY * scale + halfHeight) * 0.45f + (rect->y0 + 5.0f) - halfHeight * size;
    corner[0] = ((unsigned int)((SINE(dword_78AE04 * x * 0.016f) * menu->alpha * 24.0f) + light) << 24) | (colour & 0xFFFFFF);
    corner[1] = ((unsigned int)(COSINE(dword_78AE04 * y * 0.016f) * menu->alpha * 24.0f + light) << 24) | (colour & 0xFFFFFF);
    corner[2] = ((unsigned int)(SINE((((float)width) * 0.45f + x) * dword_78AE04 * 0.016f) * menu->alpha * 24.0f + light) << 24) | (colour & 0xFFFFFF);
    corner[3] = ((unsigned int)(COSINE((((float)width) * size + y) * dword_78AE04 * 0.016f) * menu->alpha * 24.0f + light) << 24) | (colour & 0xFFFFFF);
    sub_19D70(1);
    sub_1ED50(texture);
    sub_1BA70(x0, rect->y0, x1, rect->y1, 0, 0, width << 4, height << 4, corner[0], corner[1], corner[2], corner[3]);
}

/* the page of one character: its picture, and its name between lines */
void sub_2CEAC0(Menu *menu, MenuItem *item, Rect *rect)
{
    float left = rect->x0 + 30.0f;
    float right = (rect->y1 - rect->y0) * dword_4C0460 * 0.8333333f + left;
    unsigned int colour = ALPHA(menu->alpha * 127.0f);
    int index = item->id;
    int width, height, half, texture, w, h;

    textSetFont(9);
    width = (int)textWidth(sub_3D7B0(sub_2BE300(index)));
    height = (int)textHeight(sub_3D7B0(sub_2BE300(index)));
    half = (int)((float)width * 0.5f);
    if ((float)width > rect->x1 - rect->x0 - 40.0f - (right - left)) {
        textSetFont(6);
        width = (int)textWidth(sub_3D7B0(sub_2BE300(index)));
        height = (int)textHeight(sub_3D7B0(sub_2BE300(index)));
        half = (int)((float)width * 0.5f);
    }
    texture = texGetId(unk_521A18[index].value);
    w = g_texTable->info[texture].width;
    h = g_texTable->info[texture].height;
    sub_19D70(1);
    sub_1ED50(texture);
    sub_1BA70(left, rect->y0, right, rect->y1, 0, 0, w << 4, h << 4, colour, colour, colour, colour);
    sub_2D8100(rect->x1 - 40.0f - (float)width, rect->y0, rect->x1 - 20.0f - (float)half, 0.0f, menu->alpha * 0.5f, 0);
    sub_2D8100(rect->x1 - 20.0f - (float)half, rect->y0, rect->x1, menu->alpha * 0.5f, 0.0f, 0);
    sub_2D8100(rect->x1 - 40.0f - (float)width, (float)height + rect->y0 + 4.0f, rect->x1 - 20.0f - (float)half, 0.0f, menu->alpha * 0.5f, 0);
    sub_2D8100(rect->x1 - 20.0f - (float)half, (float)height + rect->y0 + 4.0f, rect->x1, menu->alpha * 0.5f, 0.0f, 0);
    sub_41DC0(rect->x1 - 20.0f - (float)width, rect->y0 + 2.0f, sub_3D7B0(sub_2BE300(dword_7613F8)),
              ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00);
}

/* draws the table: the name of the chosen character above it, the chosen one last */
void sub_2CEE60(Menu *menu)
{
    float height = dword_7BA188 * 6.8f;
    float time = (1.0f / dword_4E8CEC) * dword_7497A8;
    float light = ((SINE(time * 6.2831855f) + 1.0f) * 0.15f + 0.5f) * menu->alpha;
    float step = dword_7BA038 * (6.8f * 0.75f + 1.0f);
    MenuItem *item = menu->items;
    MenuItem *chosen = 0;
    float room = menu->unkB0 - step * 8.0f;
    Rect rect;

    textSetFont(9);
    if (sub_1CD980(unk_521A18[dword_7613F8].id, unk_521A18[dword_7613F8].group)) {
        sub_40AD0(sub_3D7B0(sub_2BE300(dword_7613F8)), room, 0);
        sub_41E30((menu->unkB0 - textWidth(sub_3D7B0(sub_2BE300(dword_7613F8)))) * 0.5f + menu->unkA8, height * 0.35f + menu->unkAC,
                  sub_3D7B0(sub_2BE300(dword_7613F8)), colourScaleAlpha(0x7F7F7F7F, light), colourScaleAlpha(0x5235A50, light));
        textSetScale(1.0f, 1.0f, 1.0f);
    } else {
        sub_41E30((menu->unkB0 - textWidth(sub_3D7B0(1144))) * 0.5f + menu->unkA8, height * 0.35f + menu->unkAC,
                  sub_3D7B0(1144), colourScaleAlpha(0x28283250, light), colourScaleAlpha(0xA0A1E40, light));
    }
    for (; item; item = item->next) {
        if (item->id != dword_7613F8 && item->id >= 0 && item->id < NUM_CHARACTERS) {
            sub_71E90(menu, item, &rect);
            sub_2CE710(menu, item, &rect);
        } else if (item->id >= 0 && item->id < NUM_CHARACTERS) {
            chosen = item;
        }
    }
    menuFindItem(menu, dword_7613F8);
    if (chosen) {
        sub_71E90(menu, chosen, &rect);
        sub_2CE580(menu, chosen, &rect);
    }
}

#define ADD_CHARACTER() { \
        sub_792B0(byte_4766D8, n, !sub_1CD980(unk_521A18[n].id, unk_521A18[n].group) | 0x100000, 6.8f * 0.75f, 6.8f, 0, 0); \
        if (!sub_1CD980(unk_521A18[n].id, unk_521A18[n].group)) \
            sub_71740(sub_71630(), (int)&unk_521A18[n].cond); \
        n++; \
    }
#define ADD_GAP() sub_792B0(byte_4766D8, -1, 0x100004, 6.8f * 0.75f, 6.8f, 0, 0)

/* fills the table: nine rows of 18, with a gap in the first and the corners of the last left out */
void sub_2CF240(void)
{
    int n = 0;
    int i, row;

    sub_78320(0, 1, 0);
    for (i = 0; i < 18; i++) {
        if (i >= 4 && i <= 13) {
            ADD_GAP();
        } else {
            ADD_CHARACTER();
        }
    }
    sub_78380();
    for (row = 0; row < 7; row++) {
        sub_78320(0, 1, 0);
        for (i = 0; i < 18; i++)
            ADD_CHARACTER();
        sub_78380();
    }
    sub_78320(0, 1, 0);
    for (i = 0; i < 18; i++) {
        if (i > 0 && i < 17) {
            ADD_CHARACTER();
        } else {
            ADD_GAP();
        }
    }
    sub_78380();
}
