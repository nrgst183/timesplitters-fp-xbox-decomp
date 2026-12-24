/* draws the lines of the directory browser, in two sizes: a mark on the line at the side, and the box that opens beside it */
#include "front.h"
#include "menu.h"
#include "text.h"
#include "texture.h"
#include "draw.h"
#include "maths.h"
#include "screen.h"
#include "game.h"
#include "dirBrowser.h"
#include "panels.h"
#include "uicalls.h"


extern int dword_76140C;                /* when an error was shown (guess) */


/* the sign at the end of a line that is still growing */
void sub_2DBDA0(int x, int y, unsigned int colour)
{
    int texture = texGetId(653);
    int w = g_texTable->info[texture].width << 4;
    int h = g_texTable->info[texture].height << 4;

    sub_1ED50(texture);
    sub_1F090(x - 15, y - 15, x + 15, y + 15, 0, 0, w, h,
              (((((((colour >> 24) & 0xFF) << 8) | ((colour >> 16) & 0xFF)) << 8) | ((colour >> 8) & 0xFF)) << 8) | ((unsigned int)(dword_789824->alpha * 127.0f) & 0xFF));
}

/* a line of the list. open: 0 to 0.5 the line grows out of the one at the side, 0.5 to 1 the box opens */
void sub_2DBE40(int x, int y, char *text, int selected, float open)
{
    float side = (float)dword_789824->x - dword_4C0460 * 20.0f;
    float middle = (float)(y + 7);
    unsigned int line = colourScaleAlpha(0x7F7F7F7F, dword_789824->alpha);
    float pulse = sub_2E6430(dword_789824->alpha);
    unsigned int light, shadow, back;

    if (selected) {
        light = colourScaleAlpha(0x7F7F7F7F, pulse);
        shadow = colourScaleAlpha(0x05235A50, pulse);
        back = colourScaleAlpha(0x2F3C503C, pulse);
    } else {
        light = colourScaleAlpha(0x7878787F, dword_789824->alpha);
        shadow = colourScaleAlpha(0x1E1E1E7F, dword_789824->alpha);
        back = colourScaleAlpha(0x46231400, dword_789824->alpha);
    }
    if (open < 0.5f) {
        sub_1B090((int)side, y + 11, (int)(((dword_4C0460 * 20.0f) * open) * 2.0f + side), y + 11, line);
        sub_2DBDA0((int)(((dword_4C0460 * 20.0f) * open) * 2.0f + side), y + 11, back);
    } else {
        int left = x - 2;
        int right = (int)(dword_789824->width + (float)x);
        int top = (int)(middle - open * 9.0f);
        int bottom = (int)((open - 0.5f) * 18.0f + middle);

        sub_1EFB0(left, top, right, bottom, back);
        if (open > 0.95f) {
            textSetFont(3);
            sub_40A40(text, dword_4C0460 * 400.0f, 0, 1);
            sub_41E30((float)x, (float)y, text, light, shadow);
            textSetScale(1.0f, 1.0f, 1.0f);
        }
        sub_1B090((int)side, y + 11, (int)(dword_4C0460 * 20.0f + side), y + 11, line);
        if (selected) {
            float half = pulse * 0.5f;
            int   centre = left - (int)((float)(right - left) * -0.5f);

            sub_2D8100((float)left, (float)top, (float)centre, 0.0f, half, 0);
            sub_2D8100((float)centre, (float)top, (float)right, half, 0.0f, 0);
            sub_2D8100((float)left, (float)bottom, (float)centre, 0.0f, half, 0);
            sub_2D8100((float)centre, (float)bottom, (float)right, half, 0.0f, 0);
        }
    }
    y--;
    sub_1EFB0((int)(side - 2.0f), y + 9, (int)(side + 2.0f), y + 13, colourScaleAlpha(0x7F7F7F7F, dword_789824->alpha));
}

/* the same for another kind of line (guess): other colours, and no mark on the line at the side */
void sub_2DC1F0(int x, int y, char *text, int selected, float open)
{
    float side = (float)dword_789824->x - dword_4C0460 * 20.0f;
    float middle = (float)(y + 7);
    unsigned int line = colourScaleAlpha(0x7F7F7F7F, dword_789824->alpha);
    float pulse = sub_2E6430(dword_789824->alpha);
    unsigned int light, shadow, back;

    if (selected) {
        light = colourScaleAlpha(0x7F7F7F7F, pulse);
        shadow = colourScaleAlpha(0x05235A50, pulse);
        back = colourScaleAlpha(0x2F3C503C, pulse);
    } else {
        light = colourScaleAlpha(0x7878787F, dword_789824->alpha);
        shadow = colourScaleAlpha(0x1E1E1E7F, dword_789824->alpha);
        back = colourScaleAlpha(0x3250500F, dword_789824->alpha);
    }
    if (open < 0.5f) {
        sub_1B090((int)side, y + 11, (int)(((dword_4C0460 * 20.0f) * open) * 2.0f + side), y + 11, line);
        sub_2DBDA0((int)(((dword_4C0460 * 20.0f) * open) * 2.0f + side), y + 11, back);
    } else {
        int left = x - 2;
        int right = (int)(dword_789824->width + (float)x);
        int top = (int)(middle - open * 9.0f);
        float reach = (open - 0.5f) * 18.0f;
        int   bottom = (int)(reach + middle);

        sub_1EFB0(left, (int)(middle - reach), right, bottom, back);
        textSetFont(3);
        if (open > 0.95f) {
            sub_40A40(text, dword_4C0460 * 400.0f, 0, 1);
            sub_41E30((float)x, (float)y, text, light, shadow);
            textSetScale(1.0f, 1.0f, 1.0f);
        }
        sub_1B090((int)side, y + 11, (int)(dword_4C0460 * 20.0f + side), y + 11, line);
        if (selected) {
            float half = pulse * 0.5f;
            int   centre = left - (int)((float)(right - left) * -0.5f);

            sub_2D8100((float)left, (float)top, (float)centre, 0.0f, half, 0);
            sub_2D8100((float)centre, (float)top, (float)right, half, 0.0f, 0);
            sub_2D8100((float)left, (float)bottom, (float)centre, 0.0f, half, 0);
            sub_2D8100((float)centre, (float)bottom, (float)right, half, 0.0f, 0);
        }
    }
}

/* draws a listing and, below its selected line, those inside it */
void sub_2DC560(int level)
{
    float last = 0.0f;
    unsigned int line = colourScaleAlpha(0x7F7F7F7F, dword_789824->alpha);
    int   i;

    if (level < dword_789824->depth) {
        dword_789824->x = (int)((dword_4C0460 * 20.0f) * 2.0f + (float)dword_789824->x);
        dword_789824->right = (int)((dword_4C0460 * 20.0f) * 2.0f + (float)dword_789824->right);
        for (i = 0; i < dword_789824->level[level].count; i++) {
            dword_789824->y += 23.0f;
            if (dword_789824->searching)
                dword_789824->selectedY += 23;
            if (i == dword_789824->level[level].selected) {
                int from;

                if (level == 0 && i == dword_789824->level[0].count - 1)
                    dword_789824->lastY = dword_789824->y;
                from = (int)(dword_789824->y + 18.0f);
                sub_2DBE40(dword_789824->x, (int)dword_789824->y, dword_789824->level[level].entry[i].name, 0, 1.0f);
                sub_2DC560(level + 1);
                if (dword_789824->level[level + 1].selected == dword_789824->level[level + 1].count - 1 && level != dword_789824->depth - 1)
                    sub_1B090((int)((float)dword_789824->x + dword_4C0460 * 20.0f), from, (int)((float)dword_789824->x + dword_4C0460 * 20.0f),
                              dword_789824->level[level + 1].selected * 23 + from + 16, line);
                else
                    sub_1B090((int)((float)dword_789824->x + dword_4C0460 * 20.0f), from, (int)((float)dword_789824->x + dword_4C0460 * 20.0f),
                              (int)(dword_789824->y + 11.0f), line);
            } else if (dword_789824->level[level].entry[i].type == 0)
                sub_2DBE40(dword_789824->x, (int)dword_789824->y, dword_789824->level[level].entry[i].name, 0, 1.0f);
            else
                sub_2DC1F0(dword_789824->x, (int)dword_789824->y, dword_789824->level[level].entry[i].name, 0, 1.0f);
        }
        dword_789824->x = (int)((float)dword_789824->x - (dword_4C0460 * 20.0f) * 2.0f);
    } else if (level == dword_789824->depth) {
        float step;
        int   top;

        dword_789824->x = (int)((dword_4C0460 * 20.0f) * 2.0f + (float)dword_789824->x);
        dword_789824->right = (int)((dword_4C0460 * 20.0f) * 2.0f + (float)dword_789824->right);
        if (dword_789824->slide < 0.5f)
            step = dword_789824->slide * 46.0f;
        else
            step = 23.0f;
        top = (int)dword_789824->y;
        dword_789824->topY = top;
        dword_789824->y += (float)dword_789824->level[level].count * step;
        for (i = 0; i < dword_789824->level[level].count; i++) {
            last = (float)(top + (i + 1) * 23);
            if (dword_789824->y >= last) {
                if (dword_789824->slideDir == 1.0f) {
                    if (dword_789824->entrySlide[i] < 1.0f)
                        dword_789824->entrySlide[i] += dword_4E7948 * 0.1f;
                } else {
                    if (dword_789824->entrySlide[i] > 0.0f)
                        dword_789824->entrySlide[i] -= dword_4E7948 * 0.1f;
                }
                if (dword_789824->current == i) {
                    sub_2E6430(dword_789824->alpha);
                    if (dword_7DE318 - dword_76140C < dword_4E8CEC / 2)
                        sub_2E6430(dword_789824->alpha);
                    dword_789824->searching = 0;
                    if (dword_789824->slideDir == -1.0f)
                        dword_789824->selectedY = (int)((float)(i + 1) * dword_789824->slide + (float)dword_789824->selectedY);
                    else
                        dword_789824->selectedY = dword_789824->selectedY + (i + 1) * 23;
                    if (dword_789824->level[level].entry[i].type == 0)
                        sub_2DBE40(dword_789824->x, (int)last, dword_789824->level[level].entry[i].name, 1, dword_789824->entrySlide[i]);
                    else
                        sub_2DC1F0(dword_789824->x, (int)last, dword_789824->level[level].entry[i].name, 1, dword_789824->entrySlide[i]);
                } else if (dword_789824->level[level].entry[i].type == 0)
                    sub_2DBE40(dword_789824->x, (int)last, dword_789824->level[level].entry[i].name, 0, dword_789824->entrySlide[i]);
                else
                    sub_2DC1F0(dword_789824->x, (int)last, dword_789824->level[level].entry[i].name, 0, dword_789824->entrySlide[i]);
            }
        }
        if (level == 0)
            dword_789824->lastY = dword_789824->y;
        if (last > dword_789824->y)
            sub_2DBDA0((int)((float)dword_789824->x - dword_4C0460 * 20.0f), (int)(dword_789824->y + 11.0f),
                       ((unsigned int)(dword_789824->alpha * 127.0f) & 0xFF) | 0x7F7F7F00);
        dword_789824->endY = (int)last;
        dword_789824->x = (int)((float)dword_789824->x - (dword_4C0460 * 20.0f) * 2.0f);
    }
}

/* how far the lines stand in from the listing */
#define INDENT (dword_4C0460 * 20.0f)

/* moves the listings so that the selected line is in sight, and draws them. Returns bit 0: there is more above, bit 1: below */
int sub_2DCBC0(int x, int y, int width, int margin, int height, float alpha)
{
    int   room = x - margin + width;
    unsigned int line = colourScaleAlpha(0x7F7F7F7F, dword_789824->alpha);
    int   more = 0;
    float low, first;
    int   lines, to, from, side;

    dword_789824->alpha = alpha;
    dword_789824->width = (float)(x + width);
    low = (float)height * 0.7f;
    lines = (int)low;
    textSetFont(3);
    if (dword_789824->right > room)
        dword_789824->right -= room;
    else
        dword_789824->right = 0;
    to = dword_789824->selectedY - lines;
    if ((float)to + dword_789824->y - (float)y < low || (float)dword_789824->scroll < 0.0f)
        to = 0;
    if (dword_789824->scroll < to && !dword_789824->searching) {
        if (dword_789824->scrollSpeed < 12.0f)
            dword_789824->scrollSpeed += 2.0f;
        dword_789824->scroll += (int)dword_789824->scrollSpeed;
        if (dword_789824->scroll >= to) {
            dword_789824->scrollSpeed = 0.0f;
            dword_789824->scroll = to;
        }
    } else {
        from = (int)((float)dword_789824->selectedY - (float)height * 0.3f);
        if ((float)to + dword_789824->y - (float)y < low || (float)dword_789824->scroll < 0.0f || (float)from < 0.0f)
            from = 0;
        if (dword_789824->scroll > from) {
            if ((float)dword_789824->scroll + 12.0f < (float)from) {
                if (dword_789824->scrollSpeed > 1.0f) {
                    dword_789824->scrollSpeed -= 2.0f;
                    if (dword_789824->scrollSpeed < 1.0f)
                        dword_789824->scrollSpeed = 1.0f;
                }
            } else if (dword_789824->scrollSpeed < 12.0f)
                dword_789824->scrollSpeed += 2.0f;
            dword_789824->scroll -= (int)dword_789824->scrollSpeed;
            if (dword_789824->scroll <= from) {
                dword_789824->scrollSpeed = 0.0f;
                dword_789824->scroll = from;
            }
        }
    }
    if (dword_789824->shift < dword_789824->right) {
        dword_789824->shift += 2;
        if (dword_789824->shift > dword_789824->right)
            dword_789824->shift = dword_789824->right;
    } else if (dword_789824->shift > dword_789824->right) {
        dword_789824->shift -= 2;
        if (dword_789824->shift < dword_789824->right)
            dword_789824->shift = dword_789824->right;
    }
    dword_789824->left = x;
    dword_789824->top = y;
    dword_789824->y = (float)(dword_789824->top - dword_789824->scroll);
    dword_789824->x = dword_789824->left - dword_789824->shift;
    first = dword_789824->y + 34.5f;
    dword_789824->selectedY = 0;
    dword_789824->right = 0;
    dword_789824->searching = 1;
    sub_2DC560(0);
    if (dword_789824->level[0].selected == dword_789824->level[0].count - 1 && (dword_789824->depth != 0 || dword_789824->busy != 1)) {
        side = (int)((INDENT) + (float)dword_789824->x);
        sub_1B090(side, (int)first, side, (int)(dword_789824->lastY + 11.0f), line);
    } else {
        side = (int)((INDENT) + (float)dword_789824->x);
        sub_1B090(side, (int)first, side, (int)(dword_789824->y + 11.0f), line);
    }
    if (dword_789824->topY < dword_789824->top - 23)
        more = 1;
    if (dword_789824->endY > y + height)
        more |= 2;
    return more;
}
