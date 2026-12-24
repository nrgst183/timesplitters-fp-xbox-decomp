/* frames with round corners, lines that fade out and other small pieces of the menus */
#include <string.h>
#include "front.h"
#include "menu.h"
#include "text.h"
#include "texture.h"
#include "draw.h"
#include "screen.h"
#include "game.h"
#include "maths.h"
#include "title.h"
#include "uicalls.h"
#include "icons.h"
#include "net.h"
#include "panels.h"
#include "netcalls.h"

#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))

extern float  dword_55F990, dword_55F994;       /* scale of the texture coordinates */

struct Cond;
char *sub_1CD5D0(struct Cond *cond, char *dst), *sub_35F8F0(void);

static __forceinline void putPlace(float x, float y, float z)
{
    *g_vtxOut++ = x;
    *g_vtxOut++ = y;
    *g_vtxOut++ = z;
}

static __forceinline void putCoord(float u, float v)
{
    *g_vtxOut++ = u;
    *g_vtxOut++ = v;
}

#define PUT_VERTEX(p, colour, u, v) \
    putPlace(p->x, p->y, p->z); \
    *(unsigned int *)g_vtxOut++ = colour; \
    putCoord((float)u * dword_55F990, (float)v * dword_55F994)

/* four corners of a piece of a picture */
void sub_2D7240(Vec3 *p0, unsigned int colour0, short u0, short v0, Vec3 *p1, unsigned int colour1, short u1, short v1,
                Vec3 *p2, unsigned int colour2, short u2, short v2, Vec3 *p3, unsigned int colour3, short u3, short v3)
{
    PUT_VERTEX(p0, colour0, u0, v0);
    PUT_VERTEX(p1, colour1, u1, v1);
    PUT_VERTEX(p2, colour2, u2, v2);
    PUT_VERTEX(p3, colour3, u3, v3);
}

/* the 16 points of a frame: the corners a to d, each with its two neighbours on the edge and the one inside */
#define FRAME_POINTS() \
    int left = x0 + radius; \
    int top = y0 + radius; \
    int right = x1 - radius; \
    int bottom = y1 - radius; \
    Vec3 a = { (float)x0, (float)y0, 0.0f }; \
    Vec3 aRight = { (float)left, (float)y0, 0.0f }; \
    Vec3 aDown = { (float)x0, (float)top, 0.0f }; \
    Vec3 aIn = { (float)left, (float)top, 0.0f }; \
    Vec3 b = { (float)x1, (float)y0, 0.0f }; \
    Vec3 bLeft = { (float)right, (float)y0, 0.0f }; \
    Vec3 bDown = { (float)x1, (float)top, 0.0f }; \
    Vec3 bIn = { (float)right, (float)top, 0.0f }; \
    Vec3 c = { (float)x0, (float)y1, 0.0f }; \
    Vec3 cRight = { (float)left, (float)y1, 0.0f }; \
    Vec3 cUp = { (float)x0, (float)bottom, 0.0f }; \
    Vec3 cIn = { (float)left, (float)bottom, 0.0f }; \
    Vec3 d = { (float)x1, (float)y1, 0.0f }; \
    Vec3 dLeft = { (float)right, (float)y1, 0.0f }; \
    Vec3 dUp = { (float)x1, (float)bottom, 0.0f }; \
    Vec3 dIn = { (float)right, (float)bottom, 0.0f }

/* a frame, light at the left top and the right bottom: the points of each corner have the colour of the corner */
void sub_2D76B0(int x0, int y0, int x1, int y1, int radius, float alpha)
{
    unsigned int fade = (unsigned int)(alpha * 127.0f) << 24;
    unsigned int aColour = fade | 0x7F7F7F;
    unsigned int bColour = fade | 0x282828;
    unsigned int cColour = fade | 0x282828;
    unsigned int dColour = fade | 0x7F7F7F;
    int texture;
    short w, h;
    FRAME_POINTS();

    sub_19D70(1);
    sub_19650(0);
    sub_1ED60(1);
    texture = texGetId(15);
    w = g_texTable->info[texture].width << 4;
    h = g_texTable->info[texture].height << 4;
    sub_1D0B0(0x92, 2, 16, texture);
    sub_2D7240(&a, aColour, w, 0, &aRight, aColour, 0, 0, &aIn, aColour, 0, h, &aDown, aColour, w, h);
    sub_2D7240(&bDown, bColour, w, h, &b, bColour, w, 0, &bLeft, bColour, 0, 0, &bIn, bColour, 0, h);
    sub_2D7240(&cUp, cColour, w, h, &cIn, cColour, 0, h, &cRight, cColour, 0, 0, &c, cColour, w, 0);
    sub_2D7240(&dIn, dColour, 0, h, &dUp, dColour, w, h, &d, dColour, w, 0, &dLeft, dColour, 0, 0);
    sub_1D380();
    texture = texGetId(18);
    w = g_texTable->info[texture].width << 4;
    h = g_texTable->info[texture].height << 4;
    sub_1D0B0(0x92, 2, 16, texture);
    sub_2D7240(&aRight, aColour, 0, 0, &bLeft, bColour, w, 0, &bIn, bColour, w, h, &aIn, aColour, 0, h);
    sub_2D7240(&cIn, cColour, 0, h, &dIn, dColour, w, h, &dLeft, dColour, w, 0, &cRight, cColour, 0, 0);
    sub_2D7240(&aDown, aColour, w, 0, &aIn, aColour, w, h, &cIn, cColour, 0, h, &cUp, cColour, 0, 0);
    sub_2D7240(&bIn, bColour, w, h, &bDown, bColour, w, 0, &dUp, dColour, 0, 0, &dIn, dColour, 0, h);
    sub_1D380();
}

/* a frame of one colour that is filled */
void sub_2D7B70(int x0, int y0, int x1, int y1, int radius, unsigned int colour)
{
    int texture;
    short w, h;
    FRAME_POINTS();

    texture = texGetId(16);
    w = g_texTable->info[texture].width << 4;
    h = g_texTable->info[texture].height << 4;
    sub_1D0B0(0x92, 2, 16, texture);
    sub_2D7240(&a, colour, w, 0, &aRight, colour, 0, 0, &aIn, colour, 0, h, &aDown, colour, w, h);
    sub_2D7240(&bDown, colour, w, h, &b, colour, w, 0, &bLeft, colour, 0, 0, &bIn, colour, 0, h);
    sub_2D7240(&cUp, colour, w, h, &cIn, colour, 0, h, &cRight, colour, 0, 0, &c, colour, w, 0);
    sub_2D7240(&dIn, colour, 0, h, &dUp, colour, w, h, &d, colour, w, 0, &dLeft, colour, 0, 0);
    sub_1D380();
    texture = texGetId(17);
    w = g_texTable->info[texture].width << 4;
    h = g_texTable->info[texture].height << 4;
    sub_1D0B0(0x92, 2, 20, texture);
    sub_2D7240(&aIn, colour, 0, 0, &bIn, colour, w, 0, &dIn, colour, w, h, &cIn, colour, 0, h);
    sub_2D7240(&aRight, colour, 0, 0, &bLeft, colour, w, 0, &bIn, colour, w, h, &aIn, colour, 0, h);
    sub_2D7240(&cIn, colour, 0, h, &dIn, colour, w, h, &dLeft, colour, w, 0, &cRight, colour, 0, 0);
    sub_2D7240(&aDown, colour, w, 0, &aIn, colour, w, h, &cIn, colour, 0, h, &cUp, colour, 0, 0);
    sub_2D7240(&bIn, colour, w, h, &bDown, colour, w, 0, &dUp, colour, 0, 0, &dIn, colour, 0, h);
    sub_1D380();
}

/* a dark box behind a text: what lies behind it is blurred (guess) */
void sub_2D7F90(int x0, int y0, int x1, int y1, int size, float alpha)
{
    sub_19D70(1);
    sub_1ED60(3);
    sub_2D7B70(x0, y0, x1, y1, size, (unsigned int)(alpha * 127.0f) << 24);
    sub_19D70(1);
    sub_1ED60(1);
    sub_1F790(-6, -1, 1, 0, 0);
    sub_204F0(x0, y0, x1, y1, x0 << 4, y0 << 4, x1 << 4, y1 << 4, 1, 3, 0x80808020, 0);
    sub_1A0D0(8, x0, y0, x1, y1, 0);
    sub_2D7B70(x0, y0, x1, y1, size, (unsigned int)(alpha * 64.0f) << 24);
    sub_19D70(1);
}

/* a line that fades from one end to the other, with a glow round it */
void sub_2D8100(float x0, float y, float x1, float alpha0, float alpha1, int blue)
{
    unsigned int base = blue ? 0x325A7F7F : 0x4B697F32;
    unsigned int from = colourScaleAlpha(base, alpha0);
    unsigned int to = colourScaleAlpha(base, alpha1);
    unsigned int glowFrom = colourScaleAlpha(0xA2D5632, alpha0);
    unsigned int glowTo = colourScaleAlpha(0xA2D5632, alpha1);
    float size = dword_7BA188 * 2.0f;
    int texture, w, h;

    sub_19D70(2);
    texture = texGetId(1);
    w = g_texTable->info[texture].width << 4;
    h = g_texTable->info[texture].height << 4;
    sub_1ED50(texture);
    sub_1BA70(x0, y - size, x1, size + y, 0, 0, w, h, SWAP_COLOUR(glowFrom), SWAP_COLOUR(glowTo), SWAP_COLOUR(glowFrom), SWAP_COLOUR(glowTo));
    sub_19D70(1);
    texture = texGetId(0);
    w = g_texTable->info[texture].width << 4;
    h = g_texTable->info[texture].height << 4;
    sub_1ED50(texture);
    sub_1BA70(x0, y, x1, y + 2.0f, 0, 0, w, h, SWAP_COLOUR(from), SWAP_COLOUR(to), SWAP_COLOUR(from), SWAP_COLOUR(to));
}

/* a line between two others, brightest in the middle */
void sub_2D82F0(Menu *menu, MenuItem *item, Rect *rect)
{
    float x = (rect->x0 + rect->x1) * 0.5f;
    float y = (rect->y1 + rect->y0) * 0.5f;
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    unsigned int clear = colour & 0xFFFFFF00;
    int texture, w, h;

    sub_19D70(1);
    texture = texGetId(0);
    w = g_texTable->info[texture].width << 4;
    h = g_texTable->info[texture].height << 4;
    sub_1ED50(texture);
    sub_1BA70(rect->x0, y, x, y + 2.0f, 0, 0, w, h, SWAP_COLOUR(clear), SWAP_COLOUR(colour), SWAP_COLOUR(clear), SWAP_COLOUR(colour));
    sub_1BA70(x, y, rect->x1, y + 2.0f, 0, 0, w, h, SWAP_COLOUR(colour), SWAP_COLOUR(clear), SWAP_COLOUR(colour), SWAP_COLOUR(clear));
}

/* a text above a line, made smaller when there is no room for it; not shown if it would be smaller than 0.7 */
void sub_2D8470(char *text, unsigned int alpha, float y, float width)
{
    char line[512];

    if (text) {
        float x = dword_7BA038 * 7.0f + dword_7BA180;
        unsigned int colour = (alpha & 0xFF) | 0x64646400;
        float top;

        textSetFont(9);
        textSetScale(1.0f, 1.0f, 1.0f);
        strncpy(line, text, sizeof(line) - 1);
        if (width > 0.0f) {
            int old = sub_3FA80(0);
            float scale = sub_409D0(line, width - x, 0);

            if (scale < 0.7f)
                line[0] = 0;
            else
                textSetScale(scale, scale, 1.0f);
            sub_3FA80(old);
        }
        top = y - dword_7BA188 * 1.5f - textHeight(line);
        sub_19D70(1);
        sub_19650(0);
        sub_41DC0(x, top, line, colour);
        textSetScale(1.0f, 1.0f, 1.0f);
    }
}

/* the bar at the bottom with the sign of the game and a text */
void sub_2D8630(char *text, int alpha, int unused)
{
    int texture = texGetId((g_language == 4) + 7);
    int w = g_texTable->info[texture].width << 4;
    int h = g_texTable->info[texture].height << 4;
    float lineLight = ((1.0f - dword_789834->hidden) * dword_789834->fade) * 0.9f;
    float light = (1.0f - dword_789834->hidden) * dword_789834->fade;
    float y = (dword_7BA184 + dword_7BA188 * dword_789834->lineY);
    unsigned int shade = (unsigned int)(dword_789834->fade * 127.0f) & 0xFF;
    float left, top, right, bottom, start, end;

    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_19D70(1);
    sub_1A2E0(0.0f, 0.0f, (float)dword_4E8CF0, y, shade);
    right = (dword_7BA038 * 97.5f) + dword_7BA180;
    top = (1.5f - (1.0f - dword_789834->fade) * 15.0f) * dword_7BA188 + dword_7BA184;
    left = right - dword_7BA038 * 50.0f;
    bottom = dword_7BA188 * 19.5f + top;
    end = dword_7BA038 * 2.0f + left;
    start = end - dword_7BA038 * 3.0f;
    sub_2D8100(0.0f, y, start, 0.0f, lineLight, 1);
    sub_2D8100(start, y, end, lineLight, 0.0f, 1);
    sub_19D70(1);
    sub_1ED50(texture);
    sub_1B7B0(left, top, right, bottom, 0, 0, w, h, ((unsigned int)(light * 127.0f) & 0xFF) | 0x7F7F7F00);
    sub_2D8470(text, (unsigned int)((unsigned int)alpha * dword_789834->fade), y, start);
}

/* the text for the highlighted line, which runs along the bottom of the screen */
void sub_2D8880(void)
{
    float height = dword_789834->lineY * dword_7BA188;
    float half = dword_7BA188 * 0.5f;
    float right = (dword_7BA038 * 97.5f) + dword_7BA180;
    float left = right - dword_7BA038 * 50.0f;
    float end = dword_7BA038 * 2.0f + left;
    float start = end - dword_7BA038 * 3.0f;
    float from = (dword_7BA038 * 10.0f + dword_7BA180) + end;
    Menu *menu = menuGetFocused(dword_7BA260[dword_7BA9E0].root);
    char *text = 0;
    float bottom;

    textSetFont(18);
    bottom = half * 2.0f + flt_7E7264 + height;
    if (menu && menu->list) {
        if (menu->list->flags2 & 1)
            text = sub_1CD5D0((struct Cond *)menu->list->unk24, dword_789834->help.buffer);
        else if (menu->list->flags & 0x800000)
            text = sub_35F8F0();
        else
            text = (char *)menu->list->unk24;
    }
    if (text && strcmp(text, dword_789834->help.text) == 0) {
        if (from >= dword_789834->help.x) {
            dword_789834->help.alpha += (1.0f / (float)dword_4E8CEC) * dword_4E7948;
            if (dword_789834->help.alpha > 1.0f)
                dword_789834->help.alpha = 1.0f;
        }
    } else {
        dword_789834->help.alpha -= (1.0f / (float)dword_4E8CEC) * dword_4E7948 * 1.5f;
        if (dword_789834->help.alpha <= 0.0f) {
            dword_789834->help.alpha = 0.0f;
            if (text) {
                strncpy(dword_789834->help.text, text, 511);
                dword_789834->help.text[511] = 0;
                if (menu->list->flags & 0x800000)
                    dword_789834->help.x = dword_7BA038 * 100.0f + dword_7BA180 + from;
                else
                    dword_789834->help.x = from;
            } else
                dword_789834->help.text[0] = 0;
        }
    }
    if (text && from > dword_789834->help.x) {
        dword_789834->help.lines += (1.0f / (float)dword_4E8CEC) * dword_4E7948;
        if (dword_789834->help.lines > 1.0f)
            dword_789834->help.lines = 1.0f;
    } else {
        dword_789834->help.lines -= (1.0f / (float)dword_4E8CEC) * dword_4E7948;
        if (dword_789834->help.lines < 0.0f)
            dword_789834->help.lines = 0.0f;
    }
    if (dword_789834->help.lines > 0.0f) {
        sub_2D8100(0.0f, bottom, start, 0.0f, dword_789834->fade * dword_789834->help.lines * 0.9f, 1);
        sub_2D8100(start, bottom, end, dword_789834->help.lines * dword_789834->fade * 0.9f, 0.0f, 1);
    }
    if (dword_789834->help.text[0]) {
        unsigned int colour;
        float width = textWidth(dword_789834->help.text);
        float y = (bottom - height - textHeight(dword_789834->help.text)) * 0.5f + height;

        sub_1A010(0, (int)height, (int)end, (int)bottom);
        dword_789834->help.x -= dword_4E7948 * 1.5f;
        if (-width > dword_789834->help.x) {
            if (menu->list && (menu->list->flags & 0x800000))
                sub_35F830();
            dword_789834->help.x = from;
        }
        colour = colourScaleAlpha(0x64646464, dword_789834->help.alpha * dword_789834->fade);
        sub_41DC0(dword_789834->help.x, y, dword_789834->help.text, colour);
    } else {
        dword_789834->help.lines -= (1.0f / (float)dword_4E8CEC) * dword_4E7948;
        if (dword_789834->help.lines < 0.0f)
            dword_789834->help.lines = 0.0f;
    }
}

/* the bar at the bottom with what the buttons do: texts of 128 characters beside each other, made narrower when there is no room for them.
   shown: how far the bar is out, 0 = it moves by itself */
void sub_2D8E20(char *text, unsigned int *colour, float width, int count, float shown)
{
    float room = (float)dword_7E71C8->width * 0.85f;
    float scale = 1.0f;
    float inset = 0.0f;
    int   row[4], place[4];
    int   i, x, y;
    int   at;                                   /* where the next text begins */
    float limit, left, top;

    if (onlineIsLive()) {
        int first = sub_38D10(0, 1);
        int second = sub_396B0(0, 1);

        if (first || sub_38E90(1, 1))
            inset = 32.0f;
        if (second)
            inset += 32.0f;
    }
    limit = room - inset;
    if (width > limit) {
        float gaps = (float)((count - 1) * 20);

        scale = (limit - gaps) / (width - gaps);
        textSetScale(scale, 1.0f, 1.0f);
        width = scale * width;
    }
    x = (int)(((float)dword_7E71C8->width - width) * 0.5f);
    left = (float)dword_7E71C8->width * 0.075f + inset;
    if (left > (float)x)
        x = (int)(dword_7BA038 * 1.5f + left);
    textSetFont(21);
    at = x;
    for (i = 0; i < count; i++) {
        row[i] = 0;
        place[i] = at;
        at = (int)((float)(int)textWidth(text + i * 128) + (float)at + scale * 20.0f);
    }
    dword_789834->barY = 85.0f;
    if (shown == 0.0f) {
        if (dword_789834->unk650 < 0.1375f) {
            dword_789834->unk650 += 0.01f;
            if (dword_789834->unk650 > 0.1375f)
                dword_789834->unk650 = 0.1375f;
        }
        y = (int)((1.0f - dword_789834->unk650) * (float)dword_7E71C8->height);
    } else {
        y = (int)((1.0f - shown) * (float)dword_7E71C8->height);
    }
    sub_19D70(1);
    sub_19650(0);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    top = (float)y;
    sub_1EFB0(dword_7E71C8->x0, (int)top, dword_7E71C8->x1, dword_7E71C8->y1, 0x7F);
    sub_2D8100((float)dword_7E71C8->x0, top, (float)dword_7E71C8->cx, 0.0f, 1.0f, 1);
    sub_2D8100((float)dword_7E71C8->cx, top, (float)dword_7E71C8->x1, 1.0f, 0.0f, 1);
    for (i = 0; i < count; i++)
        sub_41DC0((float)place[i], (float)(int)(((float)row[i] * (float)dword_7E71C8->height) * 0.07f + (float)dword_7E71C8->height * 0.024f + (float)y),
                  text + i * 128, colour[i]);
    textSetScale(1.0f, 1.0f, 1.0f);
}

/* what the buttons do in this menu, for the bar at the bottom */
void sub_2D91F0(Menu *menu)
{
    char  text[4][128];
    unsigned int colour[4];
    float width = 0.0f;
    int   count = 0;
    int   i;

    textSetFont(21);
    for (i = 0; i < 4; i++) {
        if (menu->button[i].button != -1 && sub_73E10(menu, i)) {
            sub_40370(text[count], menu->button[i].text, menu->button[i].button);
            width += textWidth(text[count]);
            if (sub_76510(menu, i))
                colour[count] = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
            else
                colour[count] = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x28282800;
            if (count > 0)
                width += 20.0f;
            count++;
        }
    }
    sub_2D8E20(text[0], colour, width, count, 0.0f);
}

/* the box behind a menu: at the top or the bottom of its room it is cut off, and it has two lines */
void sub_2D9390(Menu *menu, MenuItem *item, Rect *rect)
{
    float middle = (rect->x1 - rect->x0) * 0.5f + rect->x0;
    float light = sub_2E6430(menu->alpha);
    unsigned int colour = colourScaleAlpha(0x2F3C503C, light);
    int left, top, right, bottom;
    Rect box;

    sub_19D70(2);
    sub_19FC0(&left, &top, &right, &bottom);
    box.x0 = rect->x0;
    box.y0 = rect->y0;
    box.x1 = rect->x1;
    box.y1 = rect->y1;
    if (menu->style->unk0C[1] * dword_7BA188 + menu->unkE8 >= rect->y0) {
        box.y0 = menu->unkE8 + 4.0f;
        top = (int)menu->unkE8;
        goto cut;
    } else if (rect->y1 >= menu->unkF0 - menu->style->unk0C[3] * dword_7BA188) {
        box.y1 = menu->unkF0 - 4.0f;
        bottom = (int)menu->unkF0;
    cut:
        sub_1A010(left, top, right, bottom);
    }
    sub_1EFB0((int)box.x0, (int)box.y0, (int)box.x1, (int)box.y1, colour);
    sub_2D8100(box.x0, box.y0, middle, 0.0f, menu->alpha * 0.5f, 0);
    sub_2D8100(middle, box.y0, box.x1, menu->alpha * 0.5f, 0.0f, 0);
    sub_2D8100(box.x0, box.y1, middle, 0.0f, menu->alpha * 0.5f, 0);
    sub_2D8100(middle, box.y1, box.x1, menu->alpha * 0.5f, 0.0f, 0);
}
