/* The picture of the controller with its labels in the menus: lines run from the labels to the buttons. */
#include <string.h>
#include "menu.h"
#include "menulook.h"
#include "game.h"
#include "text.h"
#include "draw.h"
#include "texture.h"
#include "screen.h"
#include "maths.h"
#include "pauseMenu.h"
#include "panels.h"
#include "curves.h"
#include "uicalls.h"
#include "drawstate.h"
#include "drawcalls.h"

typedef struct Point { float x, y; } Point;

#define NUM_STEPS 25            /* points of each of the two curves that the labels stand on */

Point dword_789660[NUM_STEPS * 2];        /* one curve behind the other */
extern float dword_789648;                  /* how far a line moves in a tick */
extern int   dword_789644, dword_78964C;
extern unsigned int dword_789650, dword_789818;
extern int   dword_78981C;
extern int   dword_789800, dword_789804, dword_789808, dword_78980C, dword_789810, dword_789814;  /* rows of the headings */

static float flt_761410;                    /* sum of the heights of the lines that were drawn; nothing reads it here */
void  sub_2E2D00(PadPicture *picture, Menu *menu, int first, int count, int *selected, int section, char **labels, char **values,
                 unsigned int colour, float *marks, float x, float y, float top, char *title, int more, float alpha);
void  sub_2E0A20(PadPicture *picture, Menu *menu, int first, int count, int *selected, int section, char **labels, char **values,
                 unsigned int colour, float *marks, int side, int more, int front, float alpha);
void  sub_2DCFD0(PadPicture *picture, float x, float y, int choice, float alpha), sub_2DEDC0(PadPicture *picture, float x, float y, float alpha);

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* a colour of four parts from 0 to 255, the first in the top byte. The two functions with the lines write the step out: 0x2DCFD0 does not match with
   this function, 0x2DEDC0 does either way */
static __inline unsigned int packColour(float first, float second, float third, float fourth)
{
    unsigned int a = (unsigned int)first;
    unsigned int b = (unsigned int)second & 0xFF;
    unsigned int c = (unsigned int)third & 0xFF;
    unsigned int d = (unsigned int)fourth & 0xFF;

    return (((((a << 8) | b) << 8) | c) << 8) | d;
}

/* a line four pixels thick with soft edges: slanting from (x0, y0), then level to (x1, y1). bend: the variable for the x where it turns */
#define SLANT_LINE_BEND(bend, x0, y0, x1, y1, slope, colour) { \
        bend = absFloat(y1 - y0) * slope + x0; \
        \
        sub_1B090((int)(x0), (int)(y0 + 2.0f), (int)(bend), (int)(y1 + 2.0f), colour & 0xFF); \
        sub_1B090((int)(bend), (int)(y1 + 2.0f), (int)(x1), (int)(y1 + 2.0f), colour & 0xFF); \
        sub_1B090((int)(x0), (int)(y0 - 1.0f), (int)(bend), (int)(y1 - 1.0f), colour & 0xFF); \
        sub_1B090((int)(bend), (int)(y1 - 1.0f), (int)(x1), (int)(y1 - 1.0f), colour & 0xFF); \
        sub_1B090((int)(x0), (int)(y0), (int)(bend), (int)(y1), colour); \
        sub_1B090((int)(bend), (int)(y1), (int)(x1), (int)(y1), colour); \
        sub_1B090((int)(x0), (int)(y0 + 1.0f), (int)(bend), (int)(y1 + 1.0f), colour); \
        sub_1B090((int)(bend), (int)(y1 + 1.0f), (int)(x1), (int)(y1 + 1.0f), colour); \
    }

/* the same with a variable of its own for each line: 0x2DEDC0 matches only so, 0x2DCFD0 only with one for all */
#define SLANT_LINE(x0, y0, x1, y1, slope, colour) { \
        float bend; \
        \
        SLANT_LINE_BEND(bend, x0, y0, x1, y1, slope, colour) \
    }

#define STEEP dword_4C0460 * 0.9f

/* the lines from the buttons to the five sections of the front end; the first section has a line for each trigger. choice: the label that is
   chosen, -1 none; the line of its section is drawn once more, brighter. */
void sub_2DCFD0(PadPicture *picture, float x, float y, int choice, float alpha)
{
    int plain = ((int)(alpha * 64.0f) & 0xFF) | 0xA2A2CA00;
    int bright = ((int)(alpha * 64.0f) & 0xFF) | 0x48486600;
    int colour;
    float bend;                 /* one for all lines: wherever it lies in the frame of the original, it is the same word */
    Point from, knot, *to;

    to = &dword_789660[dword_789800];
    from.x = dword_4C0460 * 0.0f + x;
    from.y = y - 80.0f;
    if (picture->unk0E4[0] > 0.0f) {
        colour = ((int)(picture->unk0E4[0] * alpha * 2.0f) & 0xFF) | 0xA2A2CA00;
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, colour)
        knot.x = from.x;
        knot.y = from.y;
        from.x = x - dword_4C0460 * 34.0f;
        from.y = y - 64.0f;
        if (choice > 0)
            colour = plain;
        SLANT_LINE_BEND(bend, from.x, from.y, knot.x, knot.y, STEEP, colour)
        if (choice < 1 && choice > -1)
            colour = plain;
        from.x = dword_4C0460 * 34.0f + x;
        from.y = y - 64.0f;
        SLANT_LINE_BEND(bend, from.x, from.y, knot.x, knot.y, STEEP, colour)
    } else {
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, plain)
        knot.x = from.x;
        knot.y = from.y;
        from.x = x - dword_4C0460 * 34.0f;
        from.y = y - 64.0f;
        SLANT_LINE_BEND(bend, from.x, from.y, knot.x, knot.y, STEEP, plain)
        from.x = dword_4C0460 * 34.0f + x;
        from.y = y - 64.0f;
        SLANT_LINE_BEND(bend, from.x, from.y, knot.x, knot.y, STEEP, plain)
    }
    to = &dword_789660[dword_789804];
    from.x = dword_4C0460 * 60.0f + x;
    from.y = y - 29.0f;
    if (picture->unk0E4[1] > 0.0f) {
        colour = ((int)(picture->unk0E4[1] * alpha * 2.0f) & 0xFF) | 0xA2A2CA00;
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, colour)
    } else {
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, plain)
    }
    to = &dword_789660[dword_789808];
    from.x = dword_4C0460 * 30.0f + x;
    from.y = y;
    if (picture->unk0E4[2] > 0.0f) {
        colour = ((int)(picture->unk0E4[2] * alpha * 2.0f) & 0xFF) | 0xA2A2CA00;
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, colour)
    } else {
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, plain)
    }
    to = &dword_789660[dword_78980C];
    from.x = x - dword_4C0460 * 59.0f;
    from.y = y - 31.0f;
    if (picture->unk0E4[3] > 0.0f) {
        colour = ((int)(picture->unk0E4[3] * alpha * 2.0f) & 0xFF) | 0xA2A2CA00;
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, colour)
    } else {
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, plain)
    }
    to = &dword_789660[dword_789810];
    from.x = x - dword_4C0460 * 30.0f;
    from.y = y + 14.0f;
    if (picture->unk0E4[4] > 0.0f) {
        colour = ((int)(picture->unk0E4[4] * alpha * 2.0f) & 0xFF) | 0xA2A2CA00;
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, colour)
    } else {
        SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, plain)
    }
    if (choice > -1) {
        if (choice >= 14) {
            to = &dword_789660[dword_789810];
            from.x = x - dword_4C0460 * 30.0f;
            from.y = y + 14.0f;
            SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, bright)
        } else if (choice >= 11) {
            to = &dword_789660[dword_78980C];
            from.x = x - dword_4C0460 * 59.0f;
            from.y = y - 31.0f;
            SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, bright)
        } else if (choice >= 8) {
            to = &dword_789660[dword_789808];
            from.x = dword_4C0460 * 30.0f + x;
            from.y = y;
            SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, bright)
        } else if (choice >= 2) {
            to = &dword_789660[dword_789804];
            from.x = dword_4C0460 * 60.0f + x;
            from.y = y - 29.0f;
            SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, bright)
        } else {
            to = &dword_789660[dword_789800];
            from.x = dword_4C0460 * 0.0f + x;
            from.y = y - 80.0f;
            SLANT_LINE_BEND(bend, from.x, from.y, to->x, to->y, STEEP, bright)
            knot.x = from.x;
            knot.y = from.y;
            if (choice < 1) {
                from.x = x - dword_4C0460 * 34.0f;
                from.y = y - 64.0f;
            } else {
                from.x = dword_4C0460 * 34.0f + x;
                from.y = y - 64.0f;
            }
            SLANT_LINE_BEND(bend, from.x, from.y, knot.x, knot.y, STEEP, bright)
        }
    }
}

/* the lines from the buttons to the six groups of labels in the pause menu; a group that was just used glows */
void sub_2DEDC0(PadPicture *picture, float x, float y, float alpha)
{
    int colour;
    Point from, *to;

    to = &dword_789660[dword_789800];
    from.x = x;
    from.y = y - 80.0f;
    if (picture->unk0E4[0] > 0.0f) {
        colour = ((int)(picture->unk0E4[0] * alpha * 2.0f) & 0xFF) | 0x48487F00;
        SLANT_LINE(from.x, from.y, to->x + 210.0f, to->y, 0.4f, colour)
    } else {
        colour = colourScaleAlpha(0x48484840, alpha);
        SLANT_LINE(from.x, from.y, to->x + 210.0f, to->y, 0.4f, colour)
    }
    to = &dword_789660[dword_789804];
    from.x = x;
    from.x += 60.0f;
    from.y = y - 29.0f;
    if (picture->unk0E4[1] > 0.0f) {
        colour = ((int)(picture->unk0E4[1] * alpha * 2.0f) & 0xFF) | 0x48487F00;
        SLANT_LINE(from.x, from.y, to->x, to->y, 0.4f, colour)
    } else {
        colour = colourScaleAlpha(0x48484840, alpha);
        SLANT_LINE(from.x, from.y, to->x, to->y, 0.4f, colour)
    }
    to = &dword_789660[dword_789808];
    from.x = x;
    from.x += 30.0f;
    from.y = y;
    if (picture->unk0E4[2] > 0.0f) {
        colour = ((int)(picture->unk0E4[2] * alpha * 2.0f) & 0xFF) | 0x48487F00;
        SLANT_LINE(from.x, from.y, to->x, to->y, 0.4f, colour)
    } else {
        colour = colourScaleAlpha(0x48484840, alpha);
        SLANT_LINE(from.x, from.y, to->x, to->y, 0.4f, colour)
    }
    to = &dword_789660[dword_78980C];
    from.x = x;
    from.x -= 59.0f;
    from.y = y - 31.0f;
    if (picture->unk0E4[3] > 0.0f) {
        colour = ((int)(picture->unk0E4[3] * alpha * 2.0f) & 0xFF) | 0x48487F00;
        SLANT_LINE(from.x, from.y, to->x + 210.0f, to->y, 0.4f, colour)
    } else {
        colour = colourScaleAlpha(0x48484840, alpha);
        SLANT_LINE(from.x, from.y, to->x + 210.0f, to->y, 0.4f, colour)
    }
    to = &dword_789660[dword_789810];
    from.x = x;
    from.x -= 30.0f;
    from.y = y + 14.0f;
    if (picture->unk0E4[4] > 0.0f) {
        colour = ((int)(picture->unk0E4[4] * alpha * 2.0f) & 0xFF) | 0x48487F00;
        SLANT_LINE(from.x, from.y, to->x, to->y, 0.4f, colour)
    } else {
        colour = colourScaleAlpha(0x48484840, alpha);
        SLANT_LINE(from.x, from.y, to->x, to->y, 0.4f, colour)
    }
    to = &dword_789660[dword_789814];
    from.x = x;
    from.x -= 69.0f;
    from.y = y;
    if (picture->unk0E4[5] > 0.0f) {
        colour = ((int)(picture->unk0E4[5] * alpha * 2.0f) & 0xFF) | 0x48487F00;
        SLANT_LINE(from.x, from.y, to->x, to->y, 0.4f, colour)
    } else {
        colour = colourScaleAlpha(0x48484840, alpha);
        SLANT_LINE(from.x, from.y, to->x, to->y, 0.4f, colour)
    }
}

/* the points of both curves, one for each row */
void sub_2E01A0(float x, float y, int wide)
{
    float a[2], b[2], c[2], d[2], now[2];
    float t = 0.0f;
    int   i;

    if (!wide) {
        a[0] = x + 380.0f;
        b[0] = dword_4C0460 * 10.0f + a[0];
        c[0] = b[0] - dword_4C0460 * 190.0f;
        d[0] = c[0] - dword_4C0460 * 20.0f;
        a[1] = (dword_4C0464 * -20.0f) + y;
        b[1] = c[1] = d[1] = dword_4C0464 * 400.0f + y;
    } else {
        a[0] = x + 395.0f;
        b[0] = dword_4C0460 * 25.0f + a[0];
        c[0] = b[0] - dword_4C0460 * 175.0f;
        d[0] = c[0] - dword_4C0460 * 5.0f;
        a[1] = (dword_4C0464 * -20.0f) + y;
        b[1] = c[1] = d[1] = dword_4C0464 * 400.0f + y;
    }
    for (i = 0; i < NUM_STEPS; i++) {
        sub_1543A0(now, t, a, b, c, d);
        while ((dword_4C0464 * 18.0f) * (float)i + a[1] > now[1] && t < 1.0f) {
            t += 0.001f;
            sub_1543A0(now, t, a, b, c, d);
        }
        dword_789660[i].x = now[0];
        dword_789660[i].y = now[1];
    }
    a[0] = -10.0f;
    a[1] = dword_4C0464 * 500.0f;
    b[0] = -10.0f;
    b[1] = dword_4C0464 * 200.0f;
    c[0] = 40.0f;
    c[1] = (dword_4C0464 * -20.0f) + (dword_4C0464 * 80.0f);
    d[0] = 120.0f;
    d[1] = (dword_4C0464 * -20.0f) + (dword_4C0464 * 80.0f);
    t = 0.0f;
    for (i = NUM_STEPS; i < NUM_STEPS * 2; i++) {
        sub_1543A0(now, t, a, b, c, d);
        while (now[1] > a[1] - (dword_4C0464 * 18.0f) * (float)(i - NUM_STEPS) && t < 1.0f) {
            t += 0.001f;
            sub_1543A0(now, t, a, b, c, d);
        }
        dword_789660[i].x = now[0];
        dword_789660[i].y = now[1];
    }
}

/* sets the picture up. wide: all lines at once; screen: who shows it (guess), 0 and 1 the layout screen, 2 the help of the editor;
   kind 1 = no lines, sub_2E3520 moves them.
   FORM UNCERTAIN, accepted by the maintainer for this function alone (docs/STANDARDS.md); refused three times before. Shown: the original loads `screen` (0x2E050F) and does nothing with it, and its callers give 0, 1 and 2:
   it was asked about. That there were three arms and what stood in them is a guess: with the stores to dword_789818 and dword_789650 in them the bytes are the same. Two arms, a switch, or a value nobody reads do not match. */
void sub_2E0500(PadPicture *picture, float x, float y, int wide, int screen, int kind)
{
    int i, row;

    picture->unk0FC = 0.0f;
    picture->unk10C = kind;
    picture->section = 0;
    picture->lastSection = 0;
    picture->left = 0;
    picture->right = 0;
    picture->show = 0;
    picture->unk100 = 0;
    picture->unk108 = 40;
    picture->unk104 = 1;
    dword_789818 = 0x40181010;
    dword_789650 = 0x403C1818;
    /* two parts of the colour of the lines, for each screen; that the three were the same, and that it was these two, is a guess */
    if (screen == 0) {
        dword_789644 = 40;
        dword_78964C = 40;
    } else if (screen == 1) {
        dword_789644 = 40;
        dword_78964C = 40;
    } else {
        dword_789644 = 40;
        dword_78964C = 40;
    }
    dword_78981C = 60;
    dword_789648 = (1.0f / dword_4E8CEC) * 22.0f;
    for (i = 0; i < 6; i++)
        picture->unk0E4[i] = 10.0f;
    if (wide) {
        for (i = 0; i < 19; i++) {
            float bend = (float)i * 0.21052632f + 1.0f;

            picture->line[i].unk08 = 1;
            picture->line[i].now = bend * bend + (float)(i * 2) - 35.0f;
        }
        row = 5;
        dword_789804 = 6;
        for (i = 0; i < 6; i++)
            picture->line[i].target = row++;
        dword_789808 = row + 2;
        row++;
        for (; i < 9; i++)
            picture->line[i].target = row++;
        dword_789810 = row + 2;
        row++;
        for (; i < 11; i++)
            picture->line[i].target = row++;
        dword_789814 = row + 2;
        row++;
        for (; i < 13; i++)
            picture->line[i].target = row++;
        row = 47;
        dword_789800 = 47;
        for (; i < 15; i++) {
            float bend = (float)i * 0.21052632f + 1.0f;

            picture->line[i].now = 40.0f - (bend * bend + (float)(i * 2));
            picture->line[i].unk08 = 26;
            picture->line[i].target = row--;
        }
        dword_78980C = row - 1;
        row--;
        for (; i < 18; i++) {
            float bend = (float)i * 0.21052632f + 1.0f;

            picture->line[i].now = 40.0f - (bend * bend + (float)(i * 2));
            picture->line[i].unk08 = 26;
            picture->line[i].target = row--;
        }
    } else if (kind == 1) {
        for (i = 0; i < 19; i++) {
            picture->line[i].unk08 = 1;
            picture->line[i].now = -1.0f;
            picture->line[i].target = -1;
        }
    } else {
        for (i = 0; i < 19; i++) {
            float bend = (float)i * 0.21052632f + 1.0f;

            picture->line[i].unk08 = 1;
            picture->line[i].now = bend * bend + (float)(i * 2) - 60.0f;
        }
        row = 2;
        dword_789800 = 3;
        for (i = 0; i < 2; i++)
            picture->line[i].target = row++;
        dword_789804 = row + 2;
        row++;
        for (; i < 8; i++)
            picture->line[i].target = row++;
        dword_789808 = row + 2;
        row++;
        for (; i < 11; i++)
            picture->line[i].target = row++;
        dword_78980C = row + 2;
        row++;
        for (; i < 14; i++)
            picture->line[i].target = row++;
        dword_789810 = row + 2;
        row++;
        for (; i < 16; i++)
            picture->line[i].target = row++;
    }
    sub_2E01A0(x, y, wide);
}

/* the two arrows of a heading; returns the colour of the one in use */
int sub_2E08C0(Menu *menu, int active, float x, float y, int gap, float width, float alpha)
{
    int left = 0, right = 0;
    int leftColour, rightColour;

    if (active) {
        left = (menu->unkC8 & 4) ? 2 : 1;
        right = (menu->unkC8 & 8) ? 2 : 1;
    }
    leftColour = colourScaleAlpha(sub_70D10(menu->items, left), alpha);
    rightColour = colourScaleAlpha(sub_70D10(menu->items, right), alpha);
    sub_81AD0(width - dword_4C0460 * 5.0f - dword_4C0460 * 16.0f + x, y, width - dword_4C0460 * 5.0f + x, dword_4C0460 * 16.0f + y, rightColour);
    sub_81B20(width - dword_4C0460 * 5.0f - (dword_4C0460 * 16.0f) * 2.0f + x - (float)gap, y,
              width - dword_4C0460 * 5.0f - dword_4C0460 * 16.0f + x - (float)gap, dword_4C0460 * 16.0f + y, leftColour);
    return left == 2 ? leftColour : rightColour;
}

#define PACK(a, r, g, b) (((((((unsigned int)(a) << 8) | ((unsigned int)(r) & 0xFF)) << 8) | ((unsigned int)(g) & 0xFF)) << 8) | ((unsigned int)(b) & 0xFF))
#define FAINT  PACK(alpha * 5.0f, dword_78981C, dword_78964C, dword_789644)
#define STRONG PACK((127 - (unsigned int)(grow * 4.0f)) * alpha, dword_78981C, dword_78964C, dword_789644)
#define ROW_X dword_789660[row].x
#define ROW_Y dword_789660[row].y

/* a frame that fades to the outside round the lines of a section; row: that of the first line, next: what leads to the row below the last */
#define FRAME(first_, next) { \
        sub_1A990(ROW_X - grow, ROW_Y - grow, ROW_X, ROW_Y - grow, ROW_X - grow, ROW_Y, ROW_X, ROW_Y, FAINT, FAINT, FAINT, STRONG); \
        sub_1A990(ROW_X, ROW_Y - grow, width + ROW_X, ROW_Y - grow, ROW_X, ROW_Y, width + ROW_X, ROW_Y, FAINT, FAINT, STRONG, STRONG); \
        sub_1A990(width + ROW_X, ROW_Y - grow, grow + ROW_X + width, ROW_Y - grow, width + ROW_X, ROW_Y, grow + ROW_X + width, ROW_Y, \
                  FAINT, FAINT, STRONG, FAINT); \
        for (i = 0; i < count; i++) { \
            row = (first_)[i].unk08; \
            sub_1A990(ROW_X - grow, ROW_Y, ROW_X, ROW_Y, dword_789660[row + 1].x - grow, dword_789660[row + 1].y, \
                      dword_789660[row + 1].x, dword_789660[row + 1].y, FAINT, STRONG, FAINT, STRONG); \
            sub_1A990(ROW_X + width, ROW_Y, ROW_X + grow + width, ROW_Y, width + dword_789660[row + 1].x, dword_789660[row + 1].y, \
                      grow + width + dword_789660[row + 1].x, dword_789660[row + 1].y, STRONG, FAINT, STRONG, FAINT); \
        } \
        next; \
        sub_1A990(ROW_X - grow, grow + ROW_Y, ROW_X, grow + ROW_Y, ROW_X - grow, ROW_Y, ROW_X, ROW_Y, FAINT, FAINT, FAINT, STRONG); \
        sub_1A990(ROW_X, grow + ROW_Y, width + ROW_X, grow + ROW_Y, ROW_X, ROW_Y, width + ROW_X, ROW_Y, FAINT, FAINT, STRONG, STRONG); \
        sub_1A990(width + ROW_X, grow + ROW_Y, grow + ROW_X + width, grow + ROW_Y, width + ROW_X, ROW_Y, grow + ROW_X + width, ROW_Y, \
                  FAINT, FAINT, STRONG, FAINT); \
    }

/* one section of the older picture: a panel for each line on its way along the curves, with label and value. While one is chosen (selected
   not -1) the chosen one shines; otherwise the last section of the front end changes between two texts.
   NONMATCHING: five instructions in front of the first loop stand in another order (13 of 1,979), nothing else. Constants, calls and
   stores compared; differential test, seeds 1, 77 and 5303: INCOMPLETE (memory and instruction limit) */
void sub_2E0A20(PadPicture *picture, Menu *menu, int first, int count, int *selected, int section, char **labels, char **values,
                unsigned int colour, float *marks, int side, int more, int front, float alpha)
{
    float width, inset, arrow;
    int row;
    float grow;
    Point p[3];
    PadLine *line;
    int left, right, i;

    flt_761410 = 0.0f;
    dword_789818 &= 0xFFFFFF;
    dword_789818 |= (unsigned int)(alpha * 64.0f) << 24;
    dword_789650 &= 0xFFFFFF;
    dword_789650 |= (unsigned int)(alpha * 64.0f) << 24;
    if (front) {
        width = 210.0f;
        inset = dword_4C0460 * 5.0f;
        arrow = dword_7BA038 * 0.5f;
    } else {
        width = dword_4C0460 * 250.0f;
        inset = (dword_4C0460 * 5.0f) * dword_4C0460;
        arrow = dword_4C0460 * 16.0f;
    }
    if (side > 0) {
        left = 0;
        right = 2;
    } else {
        right = 0;
        left = 2;
    }
    if (*selected > -1) {
        float swell = sub_2E6430(alpha);
        unsigned int glow = colourScaleAlpha(0x1E35271F, swell);

        colour = colourScaleAlpha(0x7F7F7F60, alpha);
        for (i = 0; i < count; i++, first++) {
            unsigned int dark = colourScaleAlpha(0x40181010, alpha);
            unsigned int light = colourScaleAlpha(0x40301818, alpha);
            int row, size;
        float now;

            row = picture->line[first].unk08;
            line = &picture->line[first];
            now = line->now;
            p[0].x = (dword_789660[row + 1].x - dword_789660[row].x) * now + dword_789660[row].x;
            p[2].x = (dword_789660[row + 2].x - dword_789660[row + 1].x) * now + dword_789660[row + 1].x;
            p[0].y = (dword_789660[row + 1].y - dword_789660[row].y) * now + dword_789660[row].y;
            p[2].y = (dword_789660[row + 2].y - dword_789660[row + 1].y) * now + dword_789660[row + 1].y;
            p[1].x = (p[2].x + p[0].x) * 0.565f - (dword_789660[row - 1].x + dword_789660[row + 2].x) * 0.065f;
            p[1].y = (p[2].y - p[0].y) * 0.5f + p[0].y;
            sub_1A990(p[0].x, p[0].y, (width * 0.5f) + p[0].x, p[0].y, p[1].x, p[1].y, (width * 0.5f) + p[1].x, p[1].y, dark, light, dark, light);
            sub_1A990(p[1].x, p[1].y, (width * 0.5f) + p[1].x, p[1].y, p[2].x, p[2].y, (width * 0.5f) + p[2].x, p[2].y, dark, light, dark, light);
            sub_1A990((width * 0.5f) + p[0].x, p[0].y, p[0].x + width, p[0].y, (width * 0.5f) + p[1].x, p[1].y, p[1].x + width, p[1].y, light, dark, light, dark);
            sub_1A990((width * 0.5f) + p[1].x, p[1].y, p[1].x + width, p[1].y, (width * 0.5f) + p[2].x, p[2].y, p[2].x + width, p[2].y, light, dark, light, dark);
            if (i == *selected) {
                float fade;

                if (picture->unk104 == 1) {
                    if ((picture->unk108 += 2) > 127)
                        picture->unk104 = -1;
                } else {
                    if ((picture->unk108 -= 2) < 80)
                        picture->unk104 = -picture->unk104;
                }
                sub_1A990(p[0].x, p[0].y, p[0].x + width, p[0].y, p[2].x, p[2].y, p[2].x + width, p[2].y, glow, glow, glow, glow);
                fade = alpha * 0.5f;
                sub_2D8100(p[0].x, p[0].y, p[0].x + 125.0f, 0.0f, fade, 0);
                sub_2D8100(p[0].x + 125.0f, p[0].y, p[0].x + 250.0f, fade, 0.0f, 0);
                sub_2D8100(p[2].x, p[2].y, p[2].x + 125.0f, 0.0f, fade, 0);
                sub_2D8100(p[2].x + 125.0f, p[2].y, p[2].x + 250.0f, fade, 0.0f, 0);
            }
            if (i == *selected)
                sub_41E30(p[left].x + inset, p[left].y, labels[i], colourScaleAlpha(0x7F7F7F7F, swell), colourScaleAlpha(0x05235A50, swell));
            else
                sub_41DC0(p[left].x + inset, p[left].y, labels[i], colour);
            size = (int)textWidth(labels[i]);
            sub_40A40(values[i], width - (dword_7BA038 * 1.5f + (float)size + arrow * 2.0f), 0, 1);
            size = (int)textWidth(values[i]);
            if (more)
                sub_2E08C0(menu, i == *selected, p[2].x, p[0].y, size, width, alpha);
            if (i == *selected) {
                sub_41E30(width - dword_4C0460 * 5.0f - arrow + p[right].x - (float)size, p[left].y, values[i],
                          colourScaleAlpha(0x7F7F7F7F, swell), colourScaleAlpha(0x05235A50, swell));
            } else if (marks[i] > 0.0f) {
                unsigned int rest = (unsigned int)(127.0f - marks[i] * 96.0f) & 0xFF;
                unsigned int red = (unsigned int)(127.0f - marks[i] * 32.0f);

                sub_41DC0(width - dword_4C0460 * 5.0f - arrow + p[right].x - (float)size, p[left].y, values[i],
                          (((((red << 8) | rest) << 8) | rest) << 8) | ((unsigned int)(alpha * 127.0f) & 0xFF));
            } else {
                sub_41DC0(width - dword_4C0460 * 5.0f - arrow + p[right].x - (float)size, p[left].y, values[i], colour);
            }
            flt_761410 += p[left].y;
            textSetScale(1.0f, 1.0f, 1.0f);
            if (row < line->target) {
                line->now += dword_789648 * dword_4E7948;
                if (line->now > 1.0f) {
                    line->now -= 1.0f;
                    if (++line->unk08 == line->target)
                        line->now = 0.0f;
                }
            }
        }
        line = &picture->line[first - count];
        if (line->unk08 == line->target) {
            grow = picture->unk0E4[section];
            row = line->unk08;

            if (grow < 28.0f) {
                FRAME(line, row++)
                picture->unk0E4[section] += dword_789648 * dword_4E7948 * 2.0f;
            }
        }
        *selected = -1;
        return;
    }
    for (i = 0; i < count; i++, first++) {
        int row, size;
        float now;

        line = &picture->line[first];
        row = line->unk08;
        now = line->now;
        p[0].x = (dword_789660[row + 1].x - dword_789660[row].x) * now + dword_789660[row].x;
        p[2].x = (dword_789660[row + 2].x - dword_789660[row + 1].x) * now + dword_789660[row + 1].x;
        p[0].y = (dword_789660[row + 1].y - dword_789660[row].y) * now + dword_789660[row].y;
        p[2].y = (dword_789660[row + 2].y - dword_789660[row + 1].y) * now + dword_789660[row + 1].y;
        p[1].x = (p[2].x + p[0].x) * 0.565f - (dword_789660[row - 1].x + dword_789660[row + 2].x) * 0.065f;
        p[1].y = (p[2].y - p[0].y) * 0.5f + p[0].y;
        sub_1A990(p[0].x, p[0].y, (width * 0.5f) + p[0].x, p[0].y, p[1].x, p[1].y, (width * 0.5f) + p[1].x, p[1].y, dword_789818, dword_789650, dword_789818, dword_789650);
        sub_1A990(p[1].x, p[1].y, (width * 0.5f) + p[1].x, p[1].y, p[2].x, p[2].y, (width * 0.5f) + p[2].x, p[2].y, dword_789818, dword_789650, dword_789818, dword_789650);
        sub_1A990((width * 0.5f) + p[0].x, p[0].y, p[0].x + width, p[0].y, (width * 0.5f) + p[1].x, p[1].y, p[1].x + width, p[1].y, dword_789650, dword_789818, dword_789650, dword_789818);
        sub_1A990((width * 0.5f) + p[1].x, p[1].y, p[1].x + width, p[1].y, (width * 0.5f) + p[2].x, p[2].y, p[2].x + width, p[2].y, dword_789650, dword_789818, dword_789650, dword_789818);
        if (front == 0 && section == 4 && line->target == row) {
            char letter[3];
            int text, other;
            float t;

            if (i == 0) {
                if (picture->unk100 == 0) {
                    strcpy(letter, "\vB");
                    text = 6112;
                    other = 6103;
                } else {
                    strcpy(letter, "\vO");
                    text = 6103;
                    other = 6112;
                }
                t = picture->unk0FC;
            } else {
                if ((picture->unk100 == 0 && picture->unk0FC > 0.2f) || (picture->unk100 == 1 && picture->unk0FC <= 0.2f)) {
                    strcpy(letter, "\vA");
                    text = 6102;
                    other = 6099;
                } else {
                    strcpy(letter, "\vN");
                    text = 6099;
                    other = 6102;
                }
                if (picture->unk0FC > 0.2f)
                    t = picture->unk0FC - 0.2f;
                else
                    t = 1.0f;
            }
            if (t < 1.0f) {
                float come = t * t;
                float gone = (1.0f - t) * (1.0f - t);

                sub_40A40(sub_3D7B0(text), (width - dword_7BA038 * 10.0f) * come, 0, 1);
                size = (int)textWidth(sub_3D7B0(text));
                sub_41DC0(width - dword_4C0460 * 5.0f - arrow + p[left].x - (float)size, p[left].y, sub_3D7B0(text), colourScaleAlpha(colour, come));
                textSetScale(1.0f, 1.0f, 1.0f);
                sub_40A40(sub_3D7B0(other), (width - dword_7BA038 * 10.0f) * gone, 0, 1);
                size = (int)textWidth(sub_3D7B0(other));
                sub_41DC0(width - dword_4C0460 * 5.0f - arrow + p[left].x - (float)size, p[left].y, sub_3D7B0(other), colourScaleAlpha(colour, gone));
                textSetScale(1.0f, 1.0f, 1.0f);
            } else {
                sub_40A40(sub_3D7B0(text), width - dword_7BA038 * 10.0f, 0, 1);
                size = (int)textWidth(sub_3D7B0(text));
                sub_41DC0(width - dword_4C0460 * 5.0f - arrow + p[left].x - (float)size, p[left].y, sub_3D7B0(text), colour);
                textSetScale(1.0f, 1.0f, 1.0f);
            }
            sub_41DC0(p[left].x + inset, p[left].y, letter, colour);
        } else {
            sub_41DC0(p[left].x + inset, p[left].y, labels[i], colour);
            size = (int)textWidth(labels[i]);
            sub_40A40(values[i], width - (float)size - dword_7BA038 * 5.0f, 0, 1);
            size = (int)textWidth(values[i]);
            if (marks[i] > 0.0f) {
                unsigned int rest = (unsigned int)(127.0f - marks[i] * 96.0f) & 0xFF;
                unsigned int red = (unsigned int)(127.0f - marks[i] * 32.0f);

                sub_41DC0(width - dword_4C0460 * 5.0f - arrow + p[left].x - (float)size, p[left].y, values[i],
                          (((((red << 8) | rest) << 8) | rest) << 8) | 0x7F);
            } else {
                sub_41DC0(width - dword_4C0460 * 5.0f - arrow + p[left].x - (float)size, p[left].y, values[i], colour);
            }
            flt_761410 += p[left].y;
            textSetScale(1.0f, 1.0f, 1.0f);
        }
        if (row < line->target) {
            line->now += dword_789648 * dword_4E7948;
            if (line->now > 1.0f) {
                line->now -= 1.0f;
                if (++line->unk08 == line->target)
                    line->now = 0.0f;
            }
        }
    }
    if (side > 0)
        first -= count;
    else
        first--;
    line = &picture->line[first];
    if (line->unk08 == line->target) {
        grow = picture->unk0E4[section];

        if (grow > 0.0f) {
            if (side > 0) {
                row = line->unk08;
            } else {
                first += 1 - count;
                line = &picture->line[first];
                row = picture->line[first].unk08 + 1;
            }
            FRAME(line, if (side > 0) row++)
            picture->unk0E4[section] += dword_789648 * dword_4E7948 * 2.0f;
            if (picture->unk0E4[section] > 28.0f)
                picture->unk0E4[section] = 0.0f;
        }
    }
}

/* moves every line towards its place; 1 when all are there */
int sub_2E28A0(PadPicture *picture)
{
    int i, done = 1;

    for (i = 0; i < 19; i++) {
        float target = (float)picture->line[i].target;

        if (picture->line[i].now > target) {
            picture->line[i].now -= dword_789648 * dword_4E7948 * 0.1f;
            if (picture->line[i].now < target)
                picture->line[i].now = target;
            done = 0;
        } else if (picture->line[i].now < target) {
            picture->line[i].now += dword_789648 * dword_4E7948 * 0.1f;
            if (picture->line[i].now > target)
                picture->line[i].now = target;
            done = 0;
        }
    }
    return done;
}

/* when another section is lit: the next line of the new one comes in, the next of the old one leaves */
void sub_2E2C10(PadPicture *picture, int section, int first, int count, int current, int last, int focused)
{
    int line = first;
    int next = section + 1;
    int i;

    if (focused) {
        if (next > 3)
            next = 0;
    } else if (next > 4) {
        next = 0;
    }
    if (current == section) {
        for (i = 0; i < count; i++, line++) {
            if (picture->line[line].target) {
                if (last == next) {
                    picture->line[line].now = 1.0f;
                    picture->line[line].target = 0;
                } else {
                    picture->line[line].now = -1.0f;
                    picture->line[line].target = 0;
                }
                return;
            }
        }
    } else if (last == section) {
        for (i = 0; i < count; i++, line++) {
            if (!picture->line[line].target) {
                if (current == next)
                    picture->line[line].target = 1;
                else
                    picture->line[line].target = -1;
                return;
            }
        }
    }
}

static __inline char *currentText(MenuItem *item)
{
    MenuOption *option = item->options;
    int i;

    for (i = item->current; i > 0; i--)
        option = option->next;
    return option->unk04;
}

/* texts of the items of one section */
#define SECTION(number, count) \
    for (i = 0; i < count; i++) { \
        values[i] = currentText(item); \
        labels[i] = item->text; \
        if (item->flagsB8 & 0x10) \
            marks[i] = item->unk104; \
        else \
            marks[i] = 0.0f; \
        if (current == item->id) { \
            lit = number; \
            if (focused) \
                selected = i; \
        } \
        item = item->next; \
    }

/* one section of the list: its title while the first line comes in, then a panel for each line with its label and value. */
void sub_2E2D00(PadPicture *picture, Menu *menu, int first, int count, int *selected, int section, char **labels, char **values,
                unsigned int colour, float *marks, float x, float y, float top, char *title, int more, float alpha)
{
    float width = dword_4C0460 * 250.0f;
    float swell = sub_2E6430(alpha);
    unsigned int glow = colourScaleAlpha(0x3C35271F, swell);
    PadLine *line;
    float dist;
    int i;

    colour = colourScaleAlpha(0x7F7F7F60, alpha);
    line = &picture->line[first];
    dist = absFloat(line->now);
    if (dist < 1.0f) {
        int back = packColour(0x1E, 0x2D, 0x46, (alpha * 32.0f) * (1.0f - dist));
        int front = packColour(0x7F, 0x7F, 0x7F, (alpha * 64.0f) * (1.0f - dist));

        sub_40A40(title, width - (dword_4C0460 * 16.0f) * 3.0f, 0, 1);
        dist = (dist * dist) * 10.0f;
        sub_41E30(x - textWidth(title) * 0.5f + dist, top, title, front, back);
        sub_41E30(x - textWidth(title) * 0.5f - dist, top, title, front, back);
        textSetScale(1.0f, 1.0f, 1.0f);
    }
    for (i = 0; i < count; i++, first++) {
        unsigned int dark = packColour(alpha * 64.0f, 0x18, 0x10, 0x10);
        unsigned int light = packColour(alpha * 64.0f, 0x30, 0x18, 0x18);
        Point p[3];
        int size;

        p[0].x = picture->line[first].now * width * 2.0f + x - (width * 0.5f);
        p[2].x = picture->line[first].now * width * 2.0f + x - (width * 0.5f);
        p[2].y = (float)(i + 1) * (dword_4C0464 * 18.0f) + y;
        p[0].y = (float)i * (dword_4C0464 * 18.0f) + y;
        p[1].x = (p[0].x + p[2].x) * 0.5f;
        p[1].y = (p[2].y - p[0].y) * 0.5f + p[0].y;
        sub_1A990(p[0].x, p[0].y, (width * 0.5f) + p[0].x, p[0].y, p[1].x, p[1].y, (width * 0.5f) + p[1].x, p[1].y, dark, light, dark, light);
        sub_1A990(p[1].x, p[1].y, p[1].x + (width * 0.5f), p[1].y, p[2].x, p[2].y, p[2].x + (width * 0.5f), p[2].y, dark, light, dark, light);
        sub_1A990(p[0].x + (width * 0.5f), p[0].y, p[0].x + width, p[0].y, (width * 0.5f) + p[1].x, p[1].y, p[1].x + width, p[1].y, light, dark, light, dark);
        sub_1A990((width * 0.5f) + p[1].x, p[1].y, p[1].x + width, p[1].y, (width * 0.5f) + p[2].x, p[2].y, p[2].x + width, p[2].y, light, dark, light, dark);
        if (i == *selected) {
            float fade;

            colour = colourScaleAlpha(0x7F7F7F60, alpha);
            if (picture->unk104 == 1) {
                if (++picture->unk108 > 127)
                    picture->unk104 = -1;
            } else {
                if (--picture->unk108 < 70)
                    picture->unk104 = -picture->unk104;
            }
            sub_1A990(p[0].x, p[0].y, p[0].x + width, p[0].y, p[2].x, p[2].y, p[2].x + width, p[2].y, glow, glow, glow, glow);
            fade = alpha * 0.5f;
            sub_2D8100(p[0].x, p[0].y, (width * 0.5f) + p[0].x, 0.0f, fade, 0);
            sub_2D8100((width * 0.5f) + p[0].x, p[0].y, p[0].x + width, fade, 0.0f, 0);
            sub_2D8100(p[2].x, p[2].y, (width * 0.5f) + p[2].x, 0.0f, fade, 0);
            sub_2D8100((width * 0.5f) + p[2].x, p[2].y, p[2].x + width, fade, 0.0f, 0);
        }
        if (i == *selected)
            sub_41E30(dword_4C0460 * 5.0f + p[0].x, p[0].y, labels[i], colourScaleAlpha(0x7F7F7F7F, swell), colourScaleAlpha(0x05235A50, swell));
        else
            sub_41DC0(dword_4C0460 * 5.0f + p[0].x, p[0].y, labels[i], colour);
        size = (int)textWidth(labels[i]);
        sub_40A40(values[i], width - ((dword_4C0460 * 16.0f) * 3.0f + dword_4C0460 * 5.0f + (float)size), 0, 1);
        size = (int)textWidth(values[i]);
        if (more)
            sub_2E08C0(menu, *selected == i, p[2].x, p[0].y, size, width, alpha);
        if (i == *selected) {
            sub_41E30(width - dword_4C0460 * 5.0f - dword_4C0460 * 16.0f + p[2].x - (float)size, p[0].y, values[i],
                      colourScaleAlpha(0x7F7F7F7F, swell), colourScaleAlpha(0x05235A50, swell));
        } else if (marks[i] > 0.0f) {
            sub_41DC0(width - dword_4C0460 * 5.0f - dword_4C0460 * 16.0f + p[2].x - (float)size, p[0].y, values[i],
                      packColour(127.0f - marks[i] * 32.0f, 127.0f - marks[i] * 96.0f, 127.0f - marks[i] * 96.0f, alpha * 127.0f));
        } else {
            sub_41DC0(width - dword_4C0460 * 5.0f - dword_4C0460 * 16.0f + p[2].x - (float)size, p[0].y, values[i], colour);
        }
        textSetScale(1.0f, 1.0f, 1.0f);
    }
}

/* the layout of the controller as five lists of labels round the picture */
void sub_2E3520(PadPicture *picture, Menu *menu, int focused, float x, float y, float top)
{
    int   current = menu->item;
    int   selected = -1;
    int   lit = -1;
    unsigned int colour;
    MenuItem *item;
    char *labels[6], *values[6];
    float marks[6];
    int   i, section, last;

    sub_19D70(1);
    if (focused) {
        selected = -2;
        colour = colourScaleAlpha(0x60606060, menu->alpha);
    } else {
        colour = colourScaleAlpha(0x30303040, menu->alpha);
    }
    textSetFont(18);
    item = menu->items;
    picture->show = sub_2E28A0(picture);
    SECTION(0, 2)
    sub_2E2D00(picture, menu, 0, 2, &selected, 0, labels, values, colour, marks, x, y, top, sub_3D7B0(6550), 1, menu->alpha);
    SECTION(1, 6)
    sub_2E2D00(picture, menu, 2, 6, &selected, 1, labels, values, colour, marks, x, y, top, sub_3D7B0(6551), 1, menu->alpha);
    SECTION(2, 3)
    sub_2E2D00(picture, menu, 8, 3, &selected, 2, labels, values, colour, marks, x, y, top, sub_3D7B0(6548), 1, menu->alpha);
    SECTION(3, 3)
    sub_2E2D00(picture, menu, 11, 3, &selected, 3, labels, values, colour, marks, x, y, top, sub_3D7B0(6547), 1, menu->alpha);
    SECTION(4, 2)
    sub_2E2D00(picture, menu, 14, 2, &selected, 4, labels, values, colour, marks, x, y, top, sub_3D7B0(6549), 0, menu->alpha);
    if (lit != -1 && picture->section != lit) {
        picture->lastSection = picture->section;
        picture->section = lit;
    }
    section = picture->section;
    last = picture->lastSection;
    sub_2E2C10(picture, 0, 0, 2, section, last, focused);
    sub_2E2C10(picture, 1, 2, 6, section, last, focused);
    sub_2E2C10(picture, 2, 8, 3, section, last, focused);
    sub_2E2C10(picture, 3, 11, 3, section, last, focused);
    sub_2E2C10(picture, 4, 14, 2, section, last, focused);
}

/* texts of the items of one section of the older picture; also: what else happens at the highlighted one */
#define COLLECT(count, also) \
    for (i = 0; i < count; i++) { \
        values[i] = currentText(item); \
        labels[i] = item->text; \
        if (item->flagsB8 & 0x10) \
            marks[i] = item->unk104; \
        else \
            marks[i] = 0.0f; \
        if (focused && current == item->id) { \
            selected = i; \
            also \
        } \
        item = item->next; \
    }

/* the layout as six lists (front 1, the pause menu) or as five round the picture */
void sub_2E3A10(PadPicture *picture, Menu *menu, int focused, int front, float x, float y)
{
    int   current = menu->item;
    int   selected = -1;
    int   choice = -1;
    unsigned int colour;
    MenuItem *item;
    char *labels[6], *values[6];
    float marks[6];
    int   i;

    if (focused) {
        selected = -2;
        colour = colourScaleAlpha(0x60606060, menu->alpha);
    } else {
        colour = colourScaleAlpha(0x30303040, menu->alpha);
    }
    textSetFont(18);
    item = menu->items;
    if (front == 1) {
        colour = colourScaleAlpha(0x60606060, menu->alpha);
        COLLECT(6, )
        sub_2E0A20(picture, menu, 0, 6, &selected, 1, labels, values, colour, marks, 1, 1, 1, menu->alpha);
        COLLECT(3, )
        sub_2E0A20(picture, menu, 6, 3, &selected, 2, labels, values, colour, marks, 1, 1, 1, menu->alpha);
        COLLECT(2, )
        sub_2E0A20(picture, menu, 9, 2, &selected, 5, labels, values, colour, marks, 1, 1, 1, menu->alpha);
        COLLECT(2, )
        sub_2E0A20(picture, menu, 11, 2, &selected, 4, labels, values, colour, marks, 1, 1, 1, menu->alpha);
        COLLECT(2, )
        sub_2E0A20(picture, menu, 13, 2, &selected, 0, labels, values, colour, marks, -1, 1, 1, menu->alpha);
        COLLECT(3, )
        sub_2E0A20(picture, menu, 15, 3, &selected, 3, labels, values, colour, marks, -1, 1, 1, menu->alpha);
        sub_2DEDC0(picture, x, y, menu->alpha);
    } else {
        picture->unk0FC += (1.0f / dword_4E8CEC) * dword_4E7948 * 2.0f;
        if (picture->unk0FC > 10.0f) {
            picture->unk0FC = 0.0f;
            picture->unk100++;
            if (picture->unk100 > 1)
                picture->unk100 = 0;
        }
        if (dword_789648 == (1.0f / dword_4E8CEC) * 22.0f)
            colour = colourScaleAlpha(0x60606060, menu->alpha);
        COLLECT(2, choice = i;)
        sub_2E0A20(picture, menu, 0, 2, &selected, 0, labels, values, colour, marks, 1, 1, front, menu->alpha);
        COLLECT(6, choice = i + 2;)
        sub_2E0A20(picture, menu, 2, 6, &selected, 1, labels, values, colour, marks, 1, 1, front, menu->alpha);
        COLLECT(3, choice = i + 8;)
        sub_2E0A20(picture, menu, 8, 3, &selected, 2, labels, values, colour, marks, 1, 1, front, menu->alpha);
        COLLECT(3, choice = i + 11;)
        sub_2E0A20(picture, menu, 11, 3, &selected, 3, labels, values, colour, marks, 1, 1, front, menu->alpha);
        COLLECT(2, choice = i + 14;)
        sub_2E0A20(picture, menu, 14, 2, &selected, 4, labels, values, colour, marks, 1, 0, front, menu->alpha);
        sub_2DCFD0(picture, x, y, choice, menu->alpha);
    }
}

void sub_2E4290(PadPicture *picture, Menu *menu, int focused, int front, float x, float y, float middle, float bottom, float top)
{
    if (picture->unk10C)
        sub_2E3520(picture, menu, focused, middle, bottom, top);
    else
        sub_2E3A10(picture, menu, focused, front, x, y);
}

/* the controller itself, with a glow behind it */
void sub_2E42F0(float x, float y, float alpha)
{
    int texture = texGetId(676);
    int width = (int)(dword_4C0460 * 229.0f);
    int glow = (int)((float)width * 1.05f);

    sub_19D70(1);
    sub_1ED50(texture);
    sub_1B7B0(x - (float)(glow / 2), y - 76.0f, (float)(glow / 2) + x, y + 76.0f, 0, 0, g_texTable->info[texture].width << 4,
              g_texTable->info[texture].height << 4, ((int)(alpha * 127.0f) & 0xFF) | 0x2D4B6900);
    texture = texGetId(675);
    sub_1ED50(texture);
    sub_1B7B0(x - (float)(width / 2), y - 72.0f, (float)(width / 2) + x, y + 72.0f, 0, 0, g_texTable->info[texture].width << 4,
              g_texTable->info[texture].height << 4, ((int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00);
}
