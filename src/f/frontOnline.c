#include <math.h>
#include <stdio.h>
#include <string.h>
#include "front.h"
#include "net.h"
#include "maths.h"
#include "draw.h"
#include "profile.h"
#include "menu.h"
#include "system.h"
#include "text.h"
#include "game.h"
#include "dirBrowser.h"
#include "level.h"
#include "editor.h"
#include "texture.h"
#include "panels.h"
#include "uicalls.h"
#include "rules.h"
#include "menucalls.h"
#include "netcalls.h"
#include "frontvars.h"

extern int dword_756EA8;
void sub_35690(int a);

extern int dword_756EAC, dword_4E8E70, dword_756EA4, dword_752318, dword_4E8E78;
extern int dword_7973CC;
extern int dword_4E8E6C, unk_750B20[];

extern GameSettings unk_797EA0;                 /* limits of the game that is looked for, one more than chosen; 0 = no matter */

#define MIN(a, b) ((a) > (b) ? (b) : (a))

/* a game that was found: its settings and the answer to a ping; the first fields only */
typedef struct FoundGame {
    NetSettings settings;
    int   known;                /* 0x0CC the players are known (guess) */
    int   numNames;             /* 0x0D0 */
    char  name[16][42];         /* 0x0D4 */
    char  score[16][100];       /* 0x374 */
    int   place[16];            /* 0x9B4 */
    int   order[16];            /* 0x9F4 */
    int   unkA34;
    int   ping;                 /* 0xA38 ms (guess) */
    int   pingState;            /* 0xA3C -1 waiting (guess), 0 answered, 1 no answer (guess) */
} FoundGame;

FoundGame *sub_35500(void);
char *sub_195810(char *text, char *dst);
void  sub_1CC5F0(Menu *menu);
int   sub_363A0(void);
int   sub_352BA0(void);
int   sub_354B0(void);
void  sub_35420(int);
int   sub_36350(void *found, int max);
void  sub_389B0(Menu *);
int   sub_3619B0(void);
void  sub_196DE0(Menu *menu);
int   sub_2BE980(float value);
void sub_34EC0(void);

void sub_196FB0(Menu *menu)
{
    int status = 0;

    if (!sub_3529F0()) {
        status = sub_363A0();
        if (status == 2 && sub_352BA0())
            frontGoto(menu, 137);
    }
    if (!dword_756EAC && (sub_3529F0() || status == -1)) {
        sub_356BB0("d:/build/game/front/data/frontOnline.c", 2091, 1);
        dword_756EAC = 1;
    }
    if (dword_756EAC) {
        if (!sub_3565B0() && dword_756EAC < dword_4E8CEC * 15) {
            dword_756EAC++;
            return;
        }
        dword_756EAC = 0;
        if (sub_359210() == 1)
            frontGoto(menu, 159);
        else if (sub_359210() == 3)
            frontGoto(menu, 143);
        else
            frontGoto(menu, 158);
    }
}

void sub_1970A0(Menu *menu) { sub_34EC0(); }

void sub_1970B0(Menu *menu) { sub_34EA0(); }

/* search for a game with the limits that were chosen; -1 = no matter */
void sub_196DE0(Menu *menu)
{
    int mode = dword_7613F0 ? 11 : frontVars.setup.mode;
    GameLimits *limits = &unk_797EA0.types[mode];

    memset(&dword_7990C0, 0xFF, sizeof(dword_7990C0));
    if (dword_4E8E6C >= 0)
        dword_7990C0.stage = S32(&dword_4D2388[dword_4E8E6C], 8);
    if (dword_4E8E68 >= 0)
        dword_7990C0.rules = dword_4E8E68;
    dword_7990C0.flag1 = limits->unk04 - 1;
    dword_7990C0.unk60 = limits->unk10 - 1;
    dword_7990C0.flag18 = S32(&unk_797EA0, 0x14) - 1;
    dword_7990C0.flag19 = S32(&unk_797EA0, 0x10) - 1;
    dword_7990C0.flag12 = S32(&unk_797EA0, 0x08) - 1;
    switch (S32(&unk_797EA0, 0x18)) {
    case 0:
        dword_7990C0.flag4 = -1;
        break;
    case 1:
        dword_7990C0.flag4 = 1;
        break;
    case 2:
    case 3:
        dword_7990C0.flag4 = 0;
        break;
    }
    switch (S32(&unk_797EA0, 0x18)) {
    case 0:
        dword_7990C0.flag5 = -1;
        break;
    case 1:
    case 2:
        dword_7990C0.flag5 = 0;
        break;
    case 3:
        dword_7990C0.flag5 = 1;
        break;
    }
    dword_7990C0.flag10 = S32(&unk_797EA0, 0x04) - 1;
    dword_7990C0.flag2 = S32(&unk_797EA0, 0x1C) - 1;
    dword_7990C0.flag3 = S32(&unk_797EA0, 0x20) - 1;
    dword_7990C0.unk20 = limits->unk0C - 1;
    dword_7990C0.unk24 = limits->unk08 - 1;
    dword_7990C0.flag0 = limits->unk00 - 1;
    dword_7990C0.isFull = 0;
    dword_7613F0 = 0;
    frontGoto(menu, 47);
}

void sub_197150(Menu *menu)
{
    if (dword_7DE318 - dword_752318 > dword_4E8CEC) {
        sub_35420(dword_4E8E70);
        frontGoto(menu, 135);
        dword_752318 = dword_7DE318;
    }
}

void sub_197190(Menu *menu)
{
    sub_34ED0();
    frontGoto(menu, 129);
}

void sub_1971B0(Menu *menu)
{
    if (dword_4E8E70 < dword_756EA4 - 1) {
        dword_4E8E70++;
        sub_35420(dword_4E8E70);
        frontGoto(menu, 135);
    }
}

void sub_1971E0(Menu *menu)
{
    if (dword_4E8E70 > 0) {
        dword_4E8E70--;
        sub_35420(dword_4E8E70);
        frontGoto(menu, 135);
    }
}

void sub_197210(Menu *menu)
{
    dword_752318 = 0;
    dword_756EA8 = dword_4E8E70;
    sub_3529A0();
    sub_35690(dword_756EA8);
    dword_756EAC = 0;
    frontGoto(menu, 136);
}

void sub_197260(Menu *menu)
{
    menu->flags |= 0x40000000;
}

void sub_197270(Menu *menu)
{
    if (dword_774028 && dword_774028->unk2FA[0])
        sub_74950(menu, 0, sub_3D7B0(1174));
    else
        sub_74950(menu, 0, sub_3D7B0(6844));
}

/* a line of the list of games: name of the map between two arrows, kind of game, pictures, players and places */
void sub_1972C0(Menu *menu, MenuItem *item, int rules, int stage, int players, int slots, char *text, char *name, Rect *rect, float alpha)
{
    float pad = dword_7BA038 * 12.0f;
    float side = dword_7BA038 * 17.0f;
    float left = rect->x0 + pad + 10.0f;
    float right = rect->x1 - side - 10.0f;
    unsigned int colour = colourScaleAlpha(0x7878787F, alpha);
    unsigned int glow = colourScaleAlpha(0x1E1E1E7F, alpha);
    ModeInfo *mode = &dword_4D1F78[rules];
    int   more = 0;
    int   limit = sub_64EA0(frontVars.setup.rules);
    int   y, at;
    float width;
    Rect  box;
    char  line[128];

    if (limit > players)
        more = 1;
    sub_19D70(1);
    textSetFont(9);
    y = (int)(rect->y0 + dword_7BA188);
    if (name) {
        float bright = sub_2E6430(alpha);
        unsigned int lit = colourScaleAlpha(0x7F7F7F7F, bright);
        unsigned int litGlow = colourScaleAlpha(0x05235A50, bright);
        float mid = (right + left) * 0.5f;
        float height = flt_7E7264;
        float size;
        int   x;

        sprintf(line, "%d/%d %s", dword_4E8E70 + 1, dword_756EA4, name);
        size = textWidth(line);
        x = (int)(mid - size * 0.5f);
        sub_41E30((float)x, (float)y, line, lit, litGlow);
        x = (int)((float)x - dword_7BA038 * 5.0f);
        if (dword_4E8E70 >= 1)
            sub_81B20((float)x - height, (float)y + height, (float)x, (float)y, lit);
        else
            sub_81B20((float)x - height, (float)y + height, (float)x, (float)y, colourScaleAlpha(0x1E283237, alpha));
        x = (int)(dword_7BA038 * 5.0f + size * 0.5f + mid);
        if (dword_4E8E70 < dword_756EA4 - 1)
            sub_81AD0((float)x, (float)y + height, (float)x + height, (float)y, lit);
        else
            sub_81AD0((float)x, (float)y + height, (float)x + height, (float)y, colourScaleAlpha(0x1E283237, alpha));
        y = (int)(flt_7E7264 * 1.05f + (float)y);
    }
    sprintf(line, "%s", textToUpper(sub_3D7B0(mode->name)));
    width = right - left;
    at = (int)((width - textWidth(line)) * 0.5f + left);
    sub_41E30((float)at, (float)y, line, colour, glow);
    box.x0 = right;
    box.x1 = right + side;
    box.y1 = rect->y1 + dword_7BA188;
    box.y0 = box.y1 - dword_7BA188 * 14.0f;
    sub_2BEAC0(menu, item, &box, texGetId(dword_4D2388[sub_64E20(stage)].unk0C[0]), 0);
    textSetFont(3);
    sub_3D7F0(line, textToUpper(sub_3D7B0(7074)), "dd", players, slots);
    at = (int)((width - textWidth(line)) * 0.5f + left);
    sub_41E30((float)at, (float)(int)(flt_7E7264 * 1.1f + (float)y), line, colour, glow);
    box.x1 = left;
    box.x0 = left - pad;
    box.y1 = rect->y1 + dword_7BA188;
    box.y0 = box.y1 - pad;
    if (mode->texture != -1)
        sub_2BF3A0(menu, item, &box, texGetId(mode->texture));
    y = (int)(rect->y1 - flt_7E7264 + dword_7BA188 * 0.5f);
    sub_3D7F0(line, sub_3D7B0(6208), "d", limit);
    sub_2ED7F0(left, (float)y, width, text, sub_3D7B0(7216), line, dword_7BA038 * 8.0f, 0, more, alpha);
}

/* the game being set up in the same form */
void sub_197890(Menu *menu, MenuItem *item, Rect *rect)
{
    char text[64];

    sub_1972C0(menu, item, frontVars.setup.rules, frontVars.setup.stage, dword_774040.numPlayers, sub_35E630(), sub_195810(sub_3D7B0(3725), text), 0, rect, menu->alpha);
}

/* the picture of a weapon or character, or a box when there is none (kind -1) */
static void sub_197900(int kind, int variant, int x, int y, float width, float height, float alpha)
{
    int texture;

    sub_19D70(1);
    if (kind > -1)
        texture = texGetId(sub_2BE690(kind, variant));
    else {
        sub_19D70(1);
        sub_2D76B0(x + 2, y + 2, (int)((float)x + width - 2.0f), (int)((float)y + height - 2.0f), 8, alpha);
        texture = texGetId(478);
    }
    sub_1ED50(texture);
    sub_1F090(x, y, (int)((float)x + width), (int)((float)y + height), 0, 0, g_texTable->info[texture].width * 16, g_texTable->info[texture].height * 16,
              ((int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00);
}

/* waves behind the description of a game: two heights of a grid of 32 rows with 64 points, and what is drawn */
#define WAVE_ROWS 32
#define WAVE_POINTS 64
extern float **dword_7973C8, **dword_79E600, **dword_7973D4;
extern float dword_74FDF8;                      /* seconds since the waves started */
static int   dword_7509FC;                      /* 0 the waves fade in, 1 they fade out (guess) */

void sub_1979F0(void)
{
    int i, j;

    dword_7973C8 = memAlloc(WAVE_ROWS * sizeof(float *), 1);
    dword_79E600 = memAlloc(WAVE_ROWS * sizeof(float *), 1);
    dword_7973D4 = memAlloc(WAVE_ROWS * sizeof(float *), 1);
    for (i = 0; i < WAVE_ROWS; i++) {
        dword_7973C8[i] = memAlloc(WAVE_POINTS * sizeof(float), 1);
        dword_79E600[i] = memAlloc(WAVE_POINTS * sizeof(float), 1);
        dword_7973D4[i] = memAlloc(WAVE_POINTS * sizeof(float), 1);
    }
    for (i = 0; i < WAVE_ROWS; i++) {
        for (j = 0; j < WAVE_POINTS; j++) {
            dword_7973C8[i][j] = 0.0f;
            dword_79E600[i][j] = 0.0f;
            dword_7973D4[i][j] = 0.0f;
        }
    }
    dword_7509FC = 0;
}

/* the waves are at full strength at once */
void sub_197C30(void)
{
    int i, j;

    for (i = 0; i < WAVE_ROWS; i++) {
        for (j = 0; j < WAVE_POINTS; j++) {
            dword_7973C8[i][j] = 0.0f;
            dword_79E600[i][j] = 0.0f;
            dword_7973D4[i][j] = 1.0f;
        }
    }
    dword_7509FC = 1;
}

static void sub_197DE0(void)
{
    int i, j;

    for (i = 0; i < WAVE_ROWS; i++) {
        for (j = 0; j < WAVE_POINTS; j++) {
            dword_7973C8[i][j] = 0.0f;
            dword_79E600[i][j] = 0.0f;
        }
    }
}

static __inline float waveBefore(int row, int point) { return dword_79E600[row][point]; }

static void sub_197F10(int brighter)
{
    int i, j;

    for (i = 0; i < WAVE_ROWS; i++) {
        for (j = 0; j < WAVE_POINTS; j++) {
            float old = dword_79E600[i][j];

            dword_79E600[i][j] = dword_7973C8[i][j];
            dword_7973C8[i][j] = -old;
        }
    }
    for (i = 1; i < WAVE_ROWS - 1; i++) {
        for (j = 1; j < WAVE_POINTS - 1; j++) {
            float height = (waveBefore(i + 1, j) + waveBefore(i - 1, j) + waveBefore(i, j - 1) + waveBefore(i, j + 1)) * 0.5f + dword_7973C8[i][j];

            dword_7973C8[i][j] = height - height * 0.015f;
        }
    }
    if (brighter == 1) {
        for (i = 1; i < WAVE_ROWS - 1; i++) {
            for (j = 1; j < WAVE_POINTS - 1; j++) {
                if (dword_7973C8[i][j] > 0.0f) {
                    dword_7973D4[i][j] += dword_7973C8[i][j] * 0.76f;
                    if (dword_7973D4[i][j] > 1.0f)
                        dword_7973D4[i][j] = 1.0f;
                }
            }
        }
    } else {
        for (i = 1; i < WAVE_ROWS - 1; i++) {
            for (j = 1; j < WAVE_POINTS - 1; j++) {
                if (dword_7973C8[i][j] < 0.0f) {
                    dword_7973D4[i][j] += dword_7973C8[i][j] * 0.76f;
                    if (dword_7973D4[i][j] < 0.0f)
                        dword_7973D4[i][j] = 0.0f;
                }
            }
        }
    }
    if (syncRand() * 2.3283064e-10f < 0.05f) {
        dword_7973C8[16][32] = -1.0f;
        dword_7973C8[14][32] = -1.0f;
        dword_7973C8[16][33] = -1.0f;
        dword_7973C8[15][32] = -1.0f;
        dword_7973C8[16][31] = -1.0f;
        dword_7973C8[17][33] = -1.0f;
        dword_7973C8[17][32] = -1.0f;
        dword_7973C8[16][31] = -1.0f;
        dword_7973C8[14][30] = -1.0f;
    }
}

#define GREY(v) (((((((v) << 8) | ((v) & 0xFF)) << 8) | ((v) & 0xFF)) << 8) | ((v) & 0xFF))

/* draw the waves in rect */
void sub_198470(Rect *rect, int inverse)
{
    int   left = (int)rect->x0, top = (int)rect->y0;
    float stepX = (rect->x1 - rect->x0) * (1.0f / WAVE_POINTS);
    float stepY = (rect->y1 - rect->y0) * (1.0f / WAVE_ROWS);
    int   i, j;

    for (i = 0; i < WAVE_ROWS - 2; i += 2) {
        for (j = 0; j < WAVE_POINTS - 2; j += 2) {
            int c0, c1, c2, c3;

            if (!inverse) {
                c0 = (int)(dword_7973D4[i][j] * 127.0f);
                c1 = (int)(dword_7973D4[i + 2][j] * 127.0f);
                c2 = (int)(dword_7973D4[i][j + 2] * 127.0f);
                c3 = (int)(dword_7973D4[i + 2][j + 2] * 127.0f);
            } else {
                c0 = (int)((1.0f - dword_7973D4[i][j]) * 127.0f);
                c1 = (int)((1.0f - dword_7973D4[i + 2][j]) * 127.0f);
                c2 = (int)((1.0f - dword_7973D4[i][j + 2]) * 127.0f);
                c3 = (int)((1.0f - dword_7973D4[i + 2][j + 2]) * 127.0f);
            }
            sub_1A6F0((float)j * stepX + (float)left, (float)i * stepY + (float)top,
                      (float)(j + 2) * stepX + (float)left, (float)(i + 2) * stepY + (float)top,
                      GREY(c0), GREY(c1), GREY(c2), GREY(c3));
        }
    }
}

/* a line of the description: what it is, and on or off at the right */
static void sub_1970C0(char *label, int on, float x, float right, float *y, unsigned int colour)
{
    char  text[64];
    float top = *y;
    float at;

    sub_41DC0(x, top, label, colour);
    sprintf(text, "%s", on ? sub_3D7B0(6198) : sub_3D7B0(6199));
    at = right - textWidth(text);
    sub_41DC0(at, top, text, colour);
    *y += flt_7E7264;
}

/* the description of a game: kind, limits and options */
void sub_1986A0(float y, Rect *rect, int rules, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15,
                int a16, int a17, float alpha)
{
    char  text[64];
    int   colour = ((int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    float top = y;
    int   mode = dword_4D1F78[rules].mode;
    float left, right, at;

    dword_74FDF8 += (1.0f / dword_4E8CEC) * dword_4E7948;
    if (dword_74FDF8 > 6.0f) {
        dword_74FDF8 = 0.0f;
        dword_7509FC++;
        sub_197DE0();
        if (dword_7509FC > 1)
            dword_7509FC = 0;
    }
    if (dword_7509FC == 0)
        sub_197F10(1);
    else
        sub_197F10(0);
    sub_1A0D0(8, (int)rect->x0, (int)rect->y0, (int)rect->x1, (int)rect->y1, 0);
    sub_1ED60(3);
    sub_19D70(1);
    right = rect->x1 - 80.0f;
    left = rect->x0 + 70.0f;
    textSetFont(3);
    if ((mode == 9 || mode == 2) && rules != 7 && rules != 9 && a4 >= 0) {
        sprintf(text, sub_3D7B0(884));
        sub_41DC0(left, y, text, colour);
        sprintf(text, "%s", sub_2C7750(a4));
        at = right - textWidth(text);
        sub_41DC0(at, y, text, colour);
        y += flt_7E7264;
    }
    sprintf(text, sub_3D7B0(956));
    sub_41DC0(left, y, text, colour);
    sprintf(text, "%s", sub_2C7780(a5));
    at = right - textWidth(text);
    sub_41DC0(at, y, text, colour);
    y += flt_7E7264;
    sprintf(text, sub_3D7B0(963));
    sub_41DC0(left, y, text, colour);
    if (a6)
        sprintf(text, "%s", sub_3D7B0(920));
    else if (a7)
        sprintf(text, "%s", sub_3D7B0(922));
    else
        sprintf(text, "%s", sub_3D7B0(921));
    sub_40A40(text, (right - left) * 0.5f, 0, 1);
    at = right - textWidth(text);
    sub_41DC0(at, y, text, colour);
    textSetScale(1.0f, 1.0f, 1.0f);
    y += flt_7E7264;
    sub_1970C0(sub_3D7B0(955), a8, left, right, &y, colour);
    if (mode != 5)
        sub_1970C0(sub_3D7B0(954), a9, left, right, &y, colour);
    sub_1ED60(1);
    sub_19D70(8);
    rect->x0 = left - dword_7BA038 * 5.0f;
    rect->y0 = top - dword_7BA188 * 5.0f;
    rect->x1 = right + dword_7BA038 * 5.0f;
    rect->y1 += dword_7BA188 * 5.0f;
    sub_198470(rect, 0);
    sub_1A0D0(8, (int)rect->x0, (int)rect->y0, (int)rect->x1, (int)rect->y1, 0);
    sub_1ED60(3);
    sub_19D70(1);
    y = top;
    sub_1970C0(sub_3D7B0(961), a10, left, right, &y, colour);
    if (rules == 9 && a11 != -1) {
        sprintf(text, sub_3D7B0(857));
        sub_41DC0(left, y, text, colour);
        sprintf(text, sub_3D7B0(860 - a11));
        at = right - textWidth(text);
        sub_41DC0(at, y, text, colour);
        y += flt_7E7264;
    }
    if ((rules == 9 || rules == 7) && a12 >= 0) {
        sprintf(text, sub_3D7B0(901));
        sub_41DC0(left, y, text, colour);
        sprintf(text, sub_3D7B0(a12 + 902));
        at = right - textWidth(text);
        sub_41DC0(at, y, text, colour);
        y += flt_7E7264;
    }
    if (dword_4D1F78[rules].unk0C == 2)
        sub_1970C0(sub_3D7B0(958), a13, left, right, &y, colour);
    if ((mode == 9 || mode == 6 || mode == 1 || mode == 2 || mode == 3) && rules != 14 && rules != 13)
        sub_1970C0(sub_3D7B0(964), a14, left, right, &y, colour);
    if (dword_4D1F78[rules].unk0C == 1 || dword_4D1F78[rules].unk0C == 2)
        sub_1970C0(sub_3D7B0(959), a15, left, right, &y, colour);
    if (mode == 9 || mode == 1 || mode == 2)
        sub_1970C0(sub_3D7B0(960), a16, left, right, &y, colour);
    if (mode == 1 || mode == 2)
        sub_1970C0(sub_3D7B0(957), a17, left, right, &y, colour);
    sub_1ED60(1);
    sub_19D70(8);
    sub_198470(rect, 1);
}

/* the pictures of two neighbouring lines stand side by side */
#define RIGHT_ONE(i) (((unsigned int)(i) >> 1) & 1)
#define PICTURE_X (int)((RIGHT_ONE(i) ? 0.0f : width) + x)
#define PICTURE_Y (int)(y - height * 0.25f)

/* the 16 places of the game and who holds them, with the description of the game below */
void sub_198E20(Menu *menu, MenuItem *item, Rect *rect)
{
    int   mid = (int)((rect->x1 + rect->x0) * 0.5f);
    int   top = (int)(rect->y0 + 10.0f);
    int   below = (int)(flt_7E7264 * 8.0f + dword_7BA188 * 4.0f + (float)top);
    float alpha = menu->alpha;
    char *name = 0;
    unsigned char shade = (unsigned char)(menu->alpha * 127.0f);
    float line, width, height, room;
    int   i;

    sub_69640();
    line = flt_7E7264;
    height = line * 2.0f;
    width = ((height * 0.675f) * dword_7BA030) * dword_7BA038;
    room = (float)mid - rect->x0 - width * 2.0f - 10.0f - 10.0f - 5.0f;
    for (i = 0; i < 16; i++) {
        float x = (i & 1) ? (float)mid : rect->x0 + 10.0f;
        float y = (float)(i >> 1) * line + (float)(top + 5);
        NetPlayer *player = &unk_777240[i];

        if (player->name[0]) {
            int voice = sub_2FB90(i, -1);

            name = netPlayerLabel(i);
            textSetFont(20);
            if (sub_2FA00(0, sub_35E220(i), netPlayerName(i))) {
                int iconY = (int)(y - height * 0.25f + height * 0.5f - 15.0f);

                sub_39090(5, (int)((RIGHT_ONE(i) ? 0.0f : width) + x - 3.0f), iconY, shade | 0x4F4F4F00);
                sub_197900(player->unk104, (char)player->unk105, PICTURE_X, PICTURE_Y, width, height, menu->alpha * 0.25f);
            } else if (voice) {
                sub_197900(player->unk104, (char)player->unk105, PICTURE_X, PICTURE_Y, width, height, menu->alpha * 0.25f);
                sub_39010(PICTURE_X, (int)y, shade | 0x6F6F6F00);
            } else if (player->client && (dword_774180[player->client->index].flags & 0x20)) {
                sub_197900(player->unk104, (char)player->unk105, PICTURE_X, PICTURE_Y, width, height, menu->alpha * 0.5f);
                sub_39010(PICTURE_X, (int)y, shade | 0x4F4F4F00);
            } else if (player->client && player->client->index == dword_774028->index)
                sub_197900(player->unk104, (char)player->unk105, PICTURE_X, PICTURE_Y, width, height, alpha);
            else
                sub_197900(player->unk104, (char)player->unk105, PICTURE_X, PICTURE_Y, width, height, menu->alpha);
        } else if (sub_352880()) {
            if (i - sub_35E660() < sub_35E670()) {
                name = " ";
                textSetFont(20);
                sub_19D70(1);
                sub_2EE450(width * 2.0f + 5.0f + x, y, room, line - 2.0f, 1, menu->alpha * 0.8f);
            } else if (i - sub_35E670() - sub_35E660() < sub_35E690()) {
                name = sub_3D7B0(6719);
                textSetFont(20);
            } else
                name = "";
            sub_197900(-1, 0, PICTURE_X, PICTURE_Y, width, height, menu->alpha * 0.3f);
        } else if (i < sub_35E670()) {
            sub_197900(-1, 0, PICTURE_X, PICTURE_Y, width, height, menu->alpha * 0.3f);
            name = " ";
            sub_2EE450(width * 2.0f + 5.0f + x, y, room, line - 2.0f, 1, menu->alpha * 0.8f);
        }
        sub_40A40(name, room, 0, 1);
        if (player->client && player->client->unk2FA[0])
            sub_41E30(width * 2.0f + 5.0f + x, y, name, shade | 0x2F7F2F00, shade | 0x0F0F0F00);
        else if (player->client && player->client->index == dword_774028->index)
            sub_41E30(width * 2.0f + 5.0f + x, y, name, colourScaleAlpha(0x7F7F7F7F, alpha), colourScaleAlpha(0x05235A50, alpha));
        else
            sub_41E30(width * 2.0f + 5.0f + x, y, name, colourScaleAlpha(0x7878787F, menu->alpha), colourScaleAlpha(0x1E1E1E7F, menu->alpha));
        textSetScale(1.0f, 1.0f, 1.0f);
    }
    sub_1986A0((float)below, rect, frontVars.setup.rules, sub_2BE890(), sub_2BE8D0(), frontVars.setup.flags & 0x10, frontVars.setup.flags & 0x20,
               frontVars.setup.flags & 0x40000, frontVars.setup.flags & 0x80000, frontVars.setup.flags & 2, sub_2BE980(FIELD(float, &frontVars.setup, 0x8C)), sub_2BE950(),
               frontVars.setup.flags & 1, frontVars.setup.flags & 4, frontVars.setup.flags & 8, frontVars.setup.flags & 0x400, !(frontVars.setup.flags & 0x1000), menu->alpha);
}

/* a game found on the network: how old the answer is, and its line */
void sub_199660(Menu *menu, MenuItem *item, Rect *rect)
{
    char age[52];
    char text[64];
    FoundGame *game = sub_35500();

    if (game->pingState == -1)
        sub_195810(sub_3D7B0(6715), text);
    else if (game->pingState == 0) {
        sub_65040(age, (float)floor(game->ping * (1.0f / 60.0f)) * 60.0f);
        sub_3D7F0(text, sub_3D7B0(6716), "s", age);
    } else if (game->pingState == 1)
        strcpy(text, sub_3D7B0(6717));
    sub_1972C0(menu, item, game->settings.rules, game->settings.stage, game->settings.numPlayers,
        MIN(game->settings.publicSlots + game->settings.numPlayers, 16), text, game->settings.name, rect, menu->alpha);
}

/* who plays in the game that was found, and its description below */
void sub_199770(Menu *menu, MenuItem *item, Rect *rect)
{
    int   mid = (int)((rect->x0 + rect->x1) * 0.5f);
    int   colour = ((int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    int   top = (int)(rect->y0 + dword_7BA188);
    int   below = (int)(flt_7E7264 * 8.0f + dword_7BA188 * 2.0f + (float)top);
    int   gap = (int)(dword_7BA038 * 2.0f);
    int   indent = (int)(dword_7BA038 * 3.0f);
    int   last = (int)(dword_7BA038 * 10.0f);
    int   width = (int)((float)mid - ((float)last + (float)indent + (float)gap + rect->x0));
    FoundGame *game = sub_35500();
    char  text[64];
    int   x, y, i, rules;

    sub_19D70(1);
    textSetFont(20);
    if (game->known) {
        for (i = 0; i < 16; i++) {
            int size = 0;

            x = (int)((i & 1) ? (float)(gap + mid) : (float)gap + rect->x0);
            y = top + (i >> 1) * 18 + 5;
            if (i < game->numNames) {
                int who = game->order[i];

                if (game->pingState != -1 && game->settings.rules != 16 && game->place[who] > 0) {
                    sprintf(text, "%d.", game->place[who]);
                    sub_41DC0((float)x, (float)y, text, colour);
                }
                x += indent;
                if (game->settings.rules != 16) {
                    sprintf(text, "%s", game->score[who]);
                    size = (int)(textWidth(text) + 5.0f);
                }
                sprintf(text, "%s", game->name[who]);
                sub_40A40(text, (float)width, 0, 0);
                sub_41DC0((float)x, (float)y, text, colour);
                textSetScale(1.0f, 1.0f, 1.0f);
                if (game->pingState != -1 && game->settings.rules != 16) {
                    sprintf(text, "%s", game->score[who]);
                    x = (int)(((i & 1) ? rect->x1 : (float)mid) - (float)size);
                    sub_41DC0((float)x, (float)y, text, colour);
                }
            } else if (i < game->settings.filledSlots + game->settings.publicSlots) {
                x += indent;
                sub_2EE450((float)x, (float)y, (float)width, 16.0f, 1, menu->alpha * 0.8f);
            }
        }
    } else {
        char *title = sub_3D7B0(6714);
        char *dots[4] = { "", ".", "..", "..." };

        sprintf(text, "%s%s", title, dots[(dword_7DE318 >> 4) & 3]);
        x = (int)(rect->x0 + 30.0f);
        y = (int)((float)top + 5.0f);
        sub_42490(&x, &y, text, colour);
    }
    rules = game->settings.rules;
    y = below;
    sub_1986A0((float)y, rect, rules, game->settings.unk20, game->settings.unk24, game->settings.flag4, game->settings.flag5,
               game->settings.flag18, game->settings.flag19, game->settings.flag1, -1, game->settings.unk60, game->settings.flag0, game->settings.flag2,
               game->settings.flag3, game->settings.flag10, game->settings.flag12, menu->alpha);
}

void sub_199C30(Menu *menu)
{
    int status = sub_354B0();
    if (status == 2)
        frontGoto(menu, 132);
    else if (status == -1) {
        sub_34EA0();
        frontGoto(menu, 134);
    }
}

void sub_199C70(void)
{
    dword_4E8E70 = -1;
}

void sub_199C80(Menu *menu)
{
    dword_756EA4 = sub_36350(unk_750B20, 30);
    if (dword_756EA4 > 0) {
        dword_4E8E70 = 0;
        sub_35420(0);
        frontGoto(menu, 135);
    }
}

void sub_199CC0(void)
{
    sub_35DAF0(dword_4E8E78, 2);
}

/* tell the others when the settings of the game changed */
void sub_199CE0(void)
{
    if (frontVars.kind != 11 && (netIsActive() || sub_352880())) {
        GameSettings *game = sub_69640();
        GameLimits *limits = &game->types[frontVars.setup.mode];
        NetSettings old = dword_79E620;

        if (dword_79E620.stage != frontVars.setup.stage)
            dword_79E620.stage = frontVars.setup.stage;
        if (dword_79E620.rules != frontVars.setup.rules)
            dword_79E620.rules = frontVars.setup.rules;
        dword_79E620.flag0 = limits->unk00 != 0;
        dword_79E620.flag1 = limits->unk04 != 0;
        dword_79E620.flag2 = S32(game, 0x1C) != 0;
        dword_79E620.flag3 = S32(game, 0x20) != 0;
        dword_79E620.flag10 = S32(game, 0x04) != 0;
        dword_79E620.flag12 = S32(game, 0x08) != 0;
        dword_79E620.flag18 = S32(game, 0x14) != 0;
        dword_79E620.flag19 = S32(game, 0x10) != 0;
        dword_79E620.flag24 = S32(game, 0) != 0;
        dword_79E620.flag4 = S32(game, 0x18) == 0;
        dword_79E620.flag5 = S32(game, 0x18) == 2;
        dword_79E620.unk24 = limits->unk08;
        dword_79E620.unk20 = limits->unk0C;
        dword_79E620.unk60 = limits->unk10;
        dword_79E620.publicSlots = sub_35E670();
        dword_79E620.privateSlots = sub_35E690();
        dword_79E620.filledSlots = sub_35E660();
        dword_79E620.isFull = dword_79E620.publicSlots == 0;
        dword_79E620.numPlayers = 16 - sub_356290();
        if (memcmp(&old, &dword_79E620, sizeof(old)) != 0) {
            if (sub_352880())
                sub_349E0(&dword_79E620);
            else
                sub_30B20(&dword_79E620);
        }
    }
}

void sub_199EB0(Menu *menu)
{
    sub_199CE0();
    if (sub_64EA0(frontVars.setup.rules) > dword_774040.numPlayers)
        sub_74910(menu, 0, 1);
    else
        sub_74910(menu, 0, 0);
}

void sub_199F00(Menu *menu)
{
    memset(&dword_79E620, 0, sizeof(dword_79E620));
}

void sub_199F20(Menu *menu)
{
    if (sub_3533D0())
        sub_1CC5F0(menu);
    else
        frontGoto(menu, 8);
}

void sub_199F40(Menu *menu)
{
    sub_389B0(menu);
    if (menu->list->id < 4)
        sub_74910(menu, 3, 0);
    else
        sub_74910(menu, 3, 1);
}

void sub_199F80(Menu *menu)
{
    if (menu->list->id < 4) {
        dword_7973CC = menu->list->id;
        frontGoto(menu, 23);
    }
}

void sub_199FB0(Menu *menu)
{
    frontGoto(menu, 156);
}

void sub_199FD0(Menu *menu)
{
    if (sub_379B0(menu->player))
        frontGoto(menu, sub_3619B0());
}

void sub_19A000(Menu *menu)
{
    memset(&unk_797EA0, 0, sizeof(unk_797EA0));
    sub_2C78F0(menu, 1, sub_196DE0);
}

void sub_19A030(Menu *menu)
{
    sub_2C7430(menu, 0, &unk_797EA0);
}

void sub_19A050(Menu *menu)
{
    dword_4E8E6C = menu->list->id;
    frontGoto(menu, 46);
}

void sub_19A070(Menu *menu)
{
    dword_7BB1E8->flags |= 0x4000;
    sub_2CA650(menu, 1, sub_19A050);
}

/* to the choice of a game type, if the map allows any
   FORM UNCERTAIN: the question on the kind of game and stage 100 has two equal arms. Shown: both variables are loaded again at the end of the loop (0x19A21B, 0x19A231), where only the next pass reads them. sub_2C9F00 walks the same list
   and asks the same at the same place, with different arms; that this is its copy, cut down, is a guess. Without the question our compiler loads both at each use; with the kinds alone it loads stage at each use (control).
   So both were asked about here; what exactly was asked (100, or kind 9 as in sub_2C9F00) is not known */
void sub_19A130(Menu *menu)
{
    int allowed = 0;
    int i;

    for (i = 2; i < 22; i++) {
        if (!dword_4D1F78[i].unk00)
            continue;
        if (frontVars.kind == 11 || frontVars.kind == 13 || frontVars.kind == 12) {
            LevelSetup *setup;

            if (frontVars.setup.stage == 100) {
                dword_78CC00.unk00 = *(int *)sub_32A5B0(g_mapData, 0xC77668);
                frontVars.unk2C = 16;
                frontVars.setup.stage = dword_4D2388[16].id;
            }
            if (i != 3 && i != 4 && i != 16 && i != 10 && i != 18 && i != 5 && i != 17 && i != 15 && i != 7 && i != 8 && i != 12 && i != 9 && i != 6)
                continue;
            setup = sub_6A7B0(frontVars.setup.stage);
            if (setup && !(setup->unk00 & dword_4D1F78[i].flags))
                continue;
        }
        if ((frontVars.kind == 11 || frontVars.kind == 13 || frontVars.kind == 12) && frontVars.setup.stage == 100) {
            if (i >= 20)
                continue;
        } else if (i >= 20) {
            continue;
        }
        allowed++;
    }
    if (allowed > 0)
        sub_79B70(dword_7613E4, off_523890);
    else
        frontGoto(menu, 211);
}
