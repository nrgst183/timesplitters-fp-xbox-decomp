#include "maths.h"
#include "game.h"
#include "level.h"
#include "modes.h"
#include "texture.h"
#include "text.h"
#include "draw.h"
#include "editor.h"
#include "loading.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "pak.h"
#include "chrcalls.h"
#include "drawcalls.h"
#include "animcalls.h"
#include "screen.h"
#include "icons.h"
#include "menu.h"
#include "uicalls.h"
#include "mapcalls.h"
#include "profile.h"
#include "rules.h"
#include "panels.h"
#include "worldcalls.h"
#include "sound.h"
#include "model.h"
#include "frontvars.h"

static int dword_74A9A8;                        /* the tip that comes next */
void sub_1550F0(int text);

extern int dword_7497E8[24];
extern float dword_74A990;
extern volatile float dword_749848;     /* progress shown so far, written by the loading thread */
extern int dword_4E7958, dword_4E795C, dword_4E7960, dword_4E7964, dword_4E7968;
extern int dword_4E7A94, dword_74A998, dword_74A9AC, dword_74A9B0;
extern int dword_7497D8;
extern int dword_7497E0, dword_749888;

void sub_156890(void);
int __stdcall WaitForSingleObject(int, unsigned int);
int __stdcall WaitForSingleObjectEx(int, unsigned int, int);
int __stdcall CloseHandle(int);
int __stdcall SetThreadPriorityBoost(int, int);
int __stdcall SetThreadPriority(int, int);
int __stdcall GetExitCodeThread(int, unsigned long *);
__declspec(noreturn) void __stdcall ExitThread(unsigned long);
int __stdcall SwitchToThread(void);
#ifndef MIN
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#endif

int __stdcall CreateThread(void *, unsigned long, void *, void *, unsigned long, unsigned long *);

#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* shuffle the loading tips */
void loadTipsShuffle(void)
{
    int i;
    for (i = 0; i < 24; i++) {
        int j = (int)(sub_153BD0() * 23.0f + 0.5f);
        int t = dword_7497E8[i];
        dword_7497E8[i] = dword_7497E8[j];
        dword_7497E8[j] = t;
    }
}

/* loading progress never goes backwards */
void loadProgressSet(float progress)
{
    if (progress > 1.0f)
        progress = 1.0f;
    if (dword_74A990 > progress)
        return;
    dword_74A990 = progress;
}

void sub_1553E0(int a, int b, int c, int d)
{
    dword_4E7958 = a;
    dword_4E795C = b;
    dword_4E7960 = c;
    dword_4E7964 = d;
}

void loadStageSet(int stage)
{
    dword_4E7968 = stage;
    dword_74A990 = 0.0f;
}

void loadTipsInit(void)
{
    int i;
    for (i = 0; i < 24; i++)
        dword_7497E8[i] = i + 5770;
}

/* stop the loading screen thread */
void loadThreadStop(void)
{
    if (dword_74A9AC) {
        dword_74A9B0 = 1;
        dword_74A9AC = 0;
        WaitForSingleObject(dword_7497E0, 0xFFFFFFFF);
        CloseHandle(dword_7497E0);
        SetThreadPriorityBoost(dword_749888, 0);
    }
}

/* the next tip of the loading screen */
void sub_1555A0(int shuffle)
{
    if (!dword_74A9A8 || shuffle)
        loadTipsShuffle();
    sub_1550F0(dword_7497E8[dword_74A9A8]);
    dword_74A9A8 = (dword_74A9A8 + 1) % 24;
}

/* wait for the bar to fill, then stop the thread */
void loadScreenFinish(void)
{
    if (!dword_4E7A94) {
        dword_4E7968 = 10;
        dword_74A990 = 1.0f;
        while (!dword_74A998 && dword_749848 < 1.0f)
            ;
        dword_4E7A94 = 1;
        loadThreadStop();
    }
}

/* loading screen thread */
unsigned long __stdcall sub_156CB0(void *param)
{
    unsigned long code;
    int now;
    for (;;) {
        do
            now = sub_22030();
        while (now == dword_7497D8);
        dword_7497D8 = now;
        dword_7497A8++;
        sub_156890();
        WaitForSingleObjectEx(dword_749888, 8, 0);
        if (dword_74A9B0) {
            GetExitCodeThread(dword_7497E0, &code);
            ExitThread(code);
        }
    }
}

/* start the loading screen thread */
void loadThreadStart(void)
{
    if (!dword_74A9AC) {
        dword_749888 = -2;
        dword_74A9B0 = 0;
        dword_74A9AC = 1;
        SetThreadPriorityBoost(dword_749888, 1);
        dword_7497E0 = CreateThread(0, 0, sub_156CB0, 0, 0, 0);
        SetThreadPriority(dword_749888, 0);
        SetThreadPriority(dword_7497E0, 2);
        SwitchToThread();
    }
}

void loadScreenBegin(void)
{
    if (dword_7DE340.stage != 106 && !(dword_7DE340.flags & 0x100000)) {
        dword_4E7A94 = 0;
        loadThreadStart();
    }
}

static union {              /* 0x74984C, 60 bytes: how far each of the fifteen pairs of blocks of the bar has come in, 0 to 1 */
    float shown[15];
    int   bits[15];         /* cleared as whole numbers, sub_155040 */
} dword_74984C;
extern float dword_7A388C, dword_7A3890;
extern int dword_74A99C, dword_74A9A0, dword_74A9A4, dword_74A994;
extern Mtx *dword_749A94, *dword_749A98;
extern char dword_749890[];
extern float dword_7497DC;
int   sub_64D60(int id);

void sub_155040(void)
{
    int i;
    for (i = 0; i < 14; i++)
        dword_74984C.bits[i] = 0;
    dword_7A3890 = 0.0f;
    dword_7A388C = 0.0f;
    dword_74984C.bits[14] = 0;
}

/* texture that is shown while the level loads */
int sub_155430(void)
{
    if (dword_7DE340.flags & 0x8000040)
        return gameModeGetDef(frontVars.challenge)->unk8C;
    if (dword_7DE340.flags & 0x80000000)
        return word_4D1AC0[sub_64D60(sub_257A40(dword_51FC30[frontVars.unk1C].stage))].texture;
    if (dword_7DE340.mode == 10 && dword_7DE340.stage == 56)
        return 419;
    else {
        switch (dword_7DE340.stage) {
        case 103:
            return 420;
        case 102:
            return 702;
        case 107:
            return 398;
        case 101:
            return 419;
        case 100: {
            MapHeader *header = sub_32A5B0(g_mapData, 0xC77668);
            return header ? S32(stageGet(U16(header, 10)), 0x50) : 702;
        }
        default:
            if (dword_7DE340.mode == 10)
                return word_4D1AC0[frontVars.mission].texture;
            return dword_4D2388[frontVars.unk2C].unk0C[1];
        }
    }
}

__forceinline int twoPictures(void)
{
    return dword_74A998 || dword_74A99C;
}

extern float dword_74A9B4;                      /* angle of the picture that turns */
extern char  dword_74A890[];                    /* the tip */

#define SINE(x) dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) >> 16) | ((c) & 0xFF0000)) >> 8))
#define NOW (dword_7497A8 * 2)

static __inline void pushVertex(float x, float y, float z, unsigned int colour, float u, float v)
{
    *g_vtxOut = x;
    g_vtxOut++;
    *g_vtxOut = y;
    g_vtxOut++;
    *g_vtxOut = z;
    g_vtxOut++;
    *(unsigned int *)g_vtxOut = colour;
    g_vtxOut++;
    *g_vtxOut = u;
    g_vtxOut++;
    *g_vtxOut = v;
    g_vtxOut++;
}

static __inline float clamp(float x, float lo, float hi)
{
    float result;

    if (x > hi) {
        result = hi;
    } else {
        result = x;
        if (x < lo)
            result = lo;
    }
    return result;
}

/* the loading screen. light: of the picture, progress: 0 to 1, shade: how dark all of it gets at the end, 0 to 1. The upper edge of the bar has dword_7BA184
   taken off once more than the lower one, as in the original. */
void sub_1555E0(float light, float progress, float shade)
{
    float top = dword_7BA188 * 15.0f + dword_7BA184;
    float bottom = dword_7BA188 * 88.0f + dword_7BA184;
    int texture = dword_74A9A0;
    int noise = !twoPictures() ? texGetId(0) : 0;
    int width = g_texTable->info[texture].width << 4;
    int height = g_texTable->info[texture].height << 4;
    float stepX = dword_4E8CF0 * 0.015625f;
    float stepY = (bottom - top) * 0.015873017f;
    float vMost = sub_56120(texture, (float)g_texTable->info[texture].height);
    unsigned int alpha = (unsigned int)(light * 127.0f);
    float done = 0.0f;
    int part, k, n;

    for (part = 0; part < 15; part++)
        done += dword_74984C.shown[part] * 0.06666667f;

    if (!dword_74A998 && !dword_74A99C) {
        int i;
        float turn = (NOW % 520) * 0.0019230769f;
        float pulse = (SINE(turn * 6.2831855f) + 1.0f) * 0.5f + 1.0f;
        float strength = clamp((1.0f - done * 0.5f) * (pulse - 0.5f), 0.0f, 1.0f);
        unsigned int colour;
        float row[64];
        float limit, left, wide, cell, y0, y1;

        if (pulse > 1.0f)
            pulse = 1.0f;

        /* the picture, waving */
        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
        sub_19D70(1);
        sub_1ED60(1);
        sub_565D0();
        sub_1CD90(2, 146, 0, 128, texture);
        colour = (alpha & 0xFF) | 0x7F7F7F00;
        for (n = 0; n < 64; n++) {
            float at = n * stepX;
            float u = n * 0.015873017f;
            float first = (NOW % 180) * 0.0055555557f, second = (NOW % 270) * 0.0037037036f;
            float upper = (SINE(first * 6.2831855f + u * 2.0f + 0.3f) + 1.0f) * strength * vMost * 0.1f;
            float lower = (1.0f - (SINE(second * 6.2831855f + u * 1.2f + 0.1f) + 1.0f) * strength * 0.1f) * vMost;

            pushVertex(at, top, 0.0f, SWAP_COLOUR(colour), u, upper);
            pushVertex(at, bottom, 0.0f, SWAP_COLOUR(colour), u, lower);
        }
        sub_1D380();
        sub_1F790(-6, -1, 1, 0, 0);

        /* five waves of darkness that run over it */
        {
            int period[5];
            float amount[5], phase[5];

            for (i = 0; i < 64; i++) {
                period[0] = dword_4E8CEC * 5;
                period[1] = dword_4E8CEC * 7;
                period[2] = dword_4E8CEC * 2;
                period[3] = dword_4E8CEC * 3;
                period[4] = dword_4E8CEC * 8;
                amount[0] = 0.5f;
                amount[1] = 0.7f;
                amount[2] = 0.2f;
                amount[3] = 0.25f;
                amount[4] = 0.33f;
                row[i] = 0.2f;
                for (k = 0; k < 5; k++) {
                    float wave;

                    phase[k] = (NOW % period[k]) / (float)period[k];
                    wave = SINE(((SINE(phase[k] * 6.2831855f) + 1.0f) * 0.5f + i * 0.015873017f) * 6.2831855f) * amount[k];
                    if (wave > 0.0f) {
                        row[i] += wave * 0.3f;
                        if (row[i] > 1.0f)
                            row[i] = 1.0f;
                    }
                }
                row[i] = row[i] * pulse;
            }
        }

        if (pulse > 0.5f) {
            int toV, fromV, to, from;

            sub_1ED60(3);
            sub_565D0();
            sub_1CD90(2, 146, 0, 128, noise);
            for (i = 0; i < 64; i++) {
                unsigned int dark = (unsigned int)(row[i] * 127.0f) & 0xFF;
                float line = i * stepY + top;

                pushVertex(0.0f, line, 0.0f, SWAP_COLOUR(dark), 0.0f, 0.0f);
                pushVertex((float)dword_4E8CF0, line, 0.0f, SWAP_COLOUR(dark), 1.0f, 0.0f);
            }
            sub_1D380();
            sub_1ED60(1);
            sub_19D70(2);
            sub_1F790(-6, -1, 1, 0, 0);
            toV = (int)(bottom * 16.0f);
            fromV = (int)(top * 16.0f);
            to = (int)bottom;
            from = (int)top;
            sub_204F0(0, from, dword_4E8CF0, to, 0, fromV, dword_4E8CF0 << 4, toV, 1, 0, 0x80808020, 0.0f);
            sub_19D70(1);
            limit = pulse * 3.0f;
            for (n = 0; n < limit; n++) {
                int spread = n * 2 + 1, offset = n * 3;

                sub_1F790(-6, -1, 1, 0, 0);
                sub_204F0(0, from, dword_4E8CF0, to, 0, fromV, dword_4E8CF0 << 4, toV, (int)(spread * pulse), (int)(offset * pulse),
                          ((int)(MAX((1.0f - done * 4.0f / (4 - n)) * 60.0f, 0.0f) + 6.0f) & 0xFF) | 0x80808000, 0.0f);
            }
        }
        k = (int)((0.75f - pulse) * 127.0f);
        if (k > 0) {
            sub_1ED50(texture);
            sub_1F090(0, (int)top, dword_4E8CF0, (int)bottom, 0, 0, width, height, (k & 0xFF) | 0x7F7F7F00);
        }

        /* "Loading" with none to three dots over it, and the tip under it */
        {
            char text[32], *title;
            float x, y;

            sub_19D70(1);
            sub_1EFB0(0, 0, dword_4E8CF0, (int)top, alpha & 0xFF);
            title = textToUpper(sub_3D7B0(3659));
            x = dword_7BA038 * 7.0f + dword_7BA180;
            strcpy(text, title);
            switch (((dword_7497A8 & 0x18) * 2) >> 4) {
            case 1:
                strcat(text, ".\n");
                break;
            case 2:
                strcat(text, "..\n");
                break;
            case 3:
                strcat(text, "...\n");
                break;
            }
            textSetFont(9);
            y = top - dword_7BA188 * 1.5f - textHeight(text);
            y = MAX(y, sub_22B90() + textHeight(text) * 0.5f);
            sub_41DC0(x, y, text, 0x6464647F);
            sub_1EFB0(0, (int)bottom, dword_4E8CF0, dword_4E8CF4, alpha & 0xFF);
        }
        if (!(dword_7DE340.flags & 0xA0000000)) {
            float x, y;

            x = dword_7497DC;
            y = bottom - dword_7BA188 * 4.0f + textHeight(dword_74A890);
            y = MIN((float)(dword_4E8CF4 - sub_22B90()) - textHeight(dword_74A890), y);
            textSetFont(4);
            sub_41DC0(x, y, dword_74A890, 0x3C3C3C7F);
            dword_7497DC -= (1.0f / dword_4E8CEC) * dword_4E8CF0 * dword_4E7948 * 0.3f;
            if (textWidth(dword_74A890) + dword_7497DC < 0.0f)
                dword_7497DC = (float)(int)((float)dword_4E8CF0 * 1.15f);
        }

        /* the bar: thirty blocks from both sides to the middle */
        y1 = bottom - (dword_7BA188 * 1.5f + dword_7BA184);
        y0 = y1 - (dword_7BA188 * 1.5f + dword_7BA184);
        left = dword_7BA038 * 10.0f + dword_7BA180;
        wide = dword_7BA038 * 90.0f + dword_7BA180 - left;
        cell = wide * 0.033333335f;
        for (i = 0; i < 15; i++) {
            if (progress > i * 0.06666667f) {
                dword_74984C.shown[i] += (1.0f / dword_4E8CEC) * dword_4E7948 * 3.0f;
                if (dword_74984C.shown[i] > 1.0f)
                    dword_74984C.shown[i] = 1.0f;
            }
        }
        for (i = 0; i < 30; i++) {
            float gap = cell * ((1.0f - 0.8f) * 0.5f);
            float x0 = (i * 0.033333335f) * wide + gap + left;
            float x1 = cell * 0.8f + x0;
            int block = i;
            unsigned int fill;

            if (i >= 15)
                block = 29 - i;
            fill = colourScaleAlpha(80, 1.0f - dword_74984C.shown[block]);
            if (dword_74984C.shown[block] < 1.0f)
                sub_1EFB0((int)x0, (int)y0, (int)x1, (int)y1, fill);
        }
    } else {
        if (dword_74A99C) {
            char text[2000];
            char *message, *wrapped;
            int room, w, h, x, y;

            sub_1ED50(texture);
            sub_1F090(0, 0, dword_4E8CF0, dword_4E8CF4, 0, 0, width, height, (alpha & 0xFF) | 0x7F7F7F00);
            room = (int)((float)((256 - sub_22B40()) * 2) - 10.0f);
            message = dword_74CF60 == 0 ? strFormat("%s\n\n\n", sub_3D7B0(3665)) : "\n\n\n";
            sprintf(text, "%s%s\n\n%s", message, sub_3D7B0(3662), sub_3D7B0(3663));
            textSetFont(15);
            wrapped = textWrap(text, (float)room);
            textSizeInt(&w, &h, wrapped);
            x = dword_7E71C8->cx - w / 2;
            y = dword_7E71C8->y1 - h - sub_22B90() - 33;
            sub_19D70(1);
            sub_42130((float)x, (float)y, wrapped, 0x6E6E6E7F, 0x7F);
        }

        /* the second picture turns in the corner */
        if (twoPictures()) {
            unsigned int colour = (alpha & 0xFF) | 0x7F7F7F00;
            float x = (float)(dword_4E8CF0 - sub_22B40()) - 50.0f;
            float y = (float)(dword_4E8CF4 - sub_22B90()) - 50.0f;
            int w = g_texTable->info[dword_74A9A4].width << 4;
            int h = g_texTable->info[dword_74A9A4].height << 4;
            float m[16];
            Vec3 a, b, c, d;

            sub_153490(m, dword_74A9B4);
            dword_74A9B4 += (1.0f / dword_4E8CEC) * 6.2831855f;
            a.x = -15.0f;
            a.y = -15.0f;
            a.z = 0.0f;
            b.x = 15.0f;
            b.y = -15.0f;
            b.z = 0.0f;
            c.x = -15.0f;
            c.y = 15.0f;
            c.z = 0.0f;
            d.x = 15.0f;
            d.y = 15.0f;
            d.z = 0.0f;
            matRotateVec(m, &a);
            matRotateVec(m, &b);
            matRotateVec(m, &c);
            matRotateVec(m, &d);
            sub_1ED50(dword_74A9A4);
            sub_1C140(0.0f, a.x + x, a.y + y, b.x + x, b.y + y, c.x + x, c.y + y, d.x + x, d.y + y,
                      0, 0, w, 0, 0, h, w, h, colour, colour, colour, colour);
        }
    }

    sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
    sub_19650(1);
    sub_19D70(1);
    sub_1ED60(1);
    sub_1EFB0(0, (int)(!twoPictures() ? top : 0.0f), dword_4E8CF0, dword_4E8CF4, (int)(shade * 127.0f) & 0xFF);
}

/* loads the pictures of the loading screen and sets it up */
void sub_156A80(void)
{
    char  picture[128], second[128];
    void *file = 0, *file2 = 0;

    dword_74A998 = dword_79094C == 0;
    dword_74A99C = dword_79094C == 103;
    dword_749A94 = &unk_7A5900;
    dword_749A98 = &unk_7A5900;
    dword_7B0CC0 = (PlayerView *)dword_749890;
    if (!(dword_7DE340.flags & 0x100000)) {
        int pak = pakOpen("pak/loadbar.pak", 0, 1);
        sprintf(picture, "assets/ts/textures/xbox/%s.xbt", texGetName(sub_155430()));
        file = pakLoadFile(picture, 0, 0);
        if (twoPictures()) {
            sprintf(second, "assets/ts/textures/xbox/%s.xbt", texGetName(420));
            file2 = pakLoadFile(second, 0, 0);
        }
        if (file)
            sub_18A30(file, 0, &dword_74A9A0);
        else
            dword_74A9A0 = texGetId(822);
        if (twoPictures()) {
            if (file2)
                sub_18A30(file2, 0, &dword_74A9A4);
            else
                dword_74A9A4 = texGetId(822);
        } else
            dword_74A9A4 = -1;
        if (pak != -1)
            pakClose(pak);
    }
    dword_749848 = 0.0f;
    sub_155040();
    if ((dword_7DE340.flags & 0xA0000000) || dword_7DE340.stage == 101)
        dword_74A994 = 1;
    else
        dword_74A994 = dword_7DE340.mode == 10 ? 0 : 2;
    dword_7497DC = (float)(int)((float)dword_4E8CF0 * 1.15f);
    dword_4E7948 = 1.0f;
    dword_4E7940 = 1;
    if (!dword_74A9A8)
        loadTipsShuffle();
    sub_1550F0(dword_7497E8[dword_74A9A8]);
    dword_74A9A8 = (dword_74A9A8 + 1) % 24;
    dword_4E7968 = 0;
    dword_74A990 = 0.0f;
}

int   sub_2BE260(void);
int   sub_2CE120(void);
float sub_66310(int player);

/* the text of a tip: some name a kind of game, a level or a character, or a number that is worked out */
void sub_1550F0(int text)
{
    int i, count;

    switch (text) {
    case 5770: {
        int mode = 19;

        for (i = 0; i < 50; i++) {
            int kind = (int)(sub_153BD0() * 18.0f + 0.5f) + 1;

            if (dword_4D1F78[kind].unk00 && kind != 2 && kind != 17) {
                mode = kind;
                break;
            }
        }
        sub_3D7F0(dword_74A890, sub_3D7B0(text), "s", sub_3D7B0(dword_4D1F78[mode].name));
        break;
    }
    case 5775:
        sprintf(dword_74A890, sub_3D7B0(text), sub_2BE260());
        break;
    case 5776:
        count = 0;
        for (i = 2; i < 20; i++)
            if (dword_4D1F78[i].unk00)
                count++;
        sprintf(dword_74A890, sub_3D7B0(text), count);
        break;
    case 5777: {
        int stage = 48;

        for (i = 0; i < 50; i++) {
            int level = (int)(sub_153BD0() * 82.0f + 0.5f) + 1;

            if (sub_6A7B0(level) && (sub_6A7B0(level)->unk00 & 0x10) && sub_64E20(level) != -1) {
                stage = level;
                break;
            }
        }
        sub_3D7F0(dword_74A890, sub_3D7B0(text), "s", sub_3D7B0(dword_4D2388[sub_64E20(stage)].name));
        break;
    }
    case 5779: {
        float part = sub_66310(0);

        if (part <= 99.9f)
            sub_3D7F0(dword_74A890, sub_3D7B0(text), "s", strFormat("%.1f%%", part));
        else
            sub_1555A0(1);
        break;
    }
    case 5780:
        sub_3D7F0(dword_74A890, sub_3D7B0(text), "s", sub_3D7B0(dword_4D2388[(int)(sub_153BD0() * 15.0f + 0.5f)].name));
        break;
    case 5781:
        sprintf(dword_74A890, sub_3D7B0(text), sub_2CE120());
        break;
    case 5782: {
        float last = (float)(sub_2BE260() - 1);

        sub_3D7F0(dword_74A890, sub_3D7B0(text), "s", sub_3D7B0(sub_2BE300((int)(sub_153BD0() * last + 0.5f))));
        break;
    }
    case 5771: case 5772: case 5773: case 5774: case 5778: case 5783: case 5784: case 5785: case 5786: case 5787:
    case 5788: case 5789: case 5790: case 5791: case 5792: case 5793:
        strcpy(dword_74A890, sub_3D7B0(text));
        break;
    }
}

extern float dword_4E7970[3][11];               /* where each stage begins, 0 to 1, for each of three kinds of loading (guess) */
extern float dword_4E79F8[3][11];               /* seconds in which a stage goes on by itself, 0 = it does not */
extern float dword_4E7A7C[3], dword_4E7A88[3];  /* how long the screen takes to fade, and from where on */
void sub_389B0();

/* one picture of the loading screen */
void sub_156890(void)
{
    float span = dword_4E7968 + 1 < 11 ? dword_4E7970[dword_74A994][dword_4E7968 + 1] - dword_4E7970[dword_74A994][dword_4E7968] : 0.0f;
    float progress = dword_74A990 * span + dword_4E7970[dword_74A994][dword_4E7968];
    float shown, shade;

    if (progress >= dword_4E7A88[dword_74A994])
        dword_749848 += 1.0f / dword_4E8CEC / dword_4E7A7C[dword_74A994] * dword_4E7948;
    shown = dword_749848;
    shade = MAX(0.0f, MIN(shown, 1.0f));
    if (dword_4E79F8[dword_74A994][dword_4E7968] > 0.0f)
        loadProgressSet((1.0f / dword_4E8CEC) * (1.0f / dword_4E79F8[dword_74A994][dword_4E7968]) * dword_4E7948 + dword_74A990);
    if (!dword_4E7A94) {
        sub_22FF0();
        sub_389B0();
        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
        sub_19650(1);
        sub_19D70(14);
        sub_1ED60(2);
        sub_1A0D0(31, 0, 0, dword_4E8CF0, dword_4E8CF4, 0);
        screenSetRect(0.0f, 0.0f, (float)dword_4E8CF0, (float)dword_4E8CF4);
        sub_56080();
        if ((dword_74A998 || texGetId(0) >= 0) && dword_7DE340.stage)
            sub_1555E0(1.0f, progress, shade);
        sub_232A0();
        sub_23300();
    }
}
