/* a screen with seven sliders and switches that sends power to what it stands for (type unk_548F70). It starts up, waits, and shows how
   the settings are used one by one. All names are guesses */
#include "widget.h"
#include "draw.h"
#include "game.h"
#include "text.h"
#include "sound.h"
#include "texture.h"
#include "level.h"
#include <stdio.h>
#include <string.h>
#include "actors.h"

typedef struct PowerLine {          /* 24 bytes */
    int   text;                     /* 0x00 */
    float level;                    /* 0x04 0 to 1 */
    int   unk08;
    unsigned char on;               /* 0x0C */
    void (*use)(float level, Prop *target);     /* 0x10 */
    int   sound;                    /* 0x14 -1 = none */
} PowerLine;
ASSERT_SIZE(PowerLine, 24);

typedef struct PowerLink { int screen, target; } PowerLink;     /* names of Props; screen 0 ends the list */

extern PowerLine unk_548EB0[7];
extern PowerLink dword_548F58[3];
extern WidgetClass off_548F70;
extern TextLog unk_548F90;
extern ScreenItem unk_548FE8, unk_549038, unk_549088, unk_5490D8;
extern const int unk_4A1394[12];        /* a wave */
extern const float dword_4A1384[4];       /* how much of a state passes in a tick */
extern int   dword_548EA8;          /* slider that is held, -1 = none */
static unsigned char byte_76D5CC;
static int   dword_76D5C8;          /* one bit for each line that was used */

void sub_213C20(float a, int b);

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

static __inline int soundAt(int id, float volume, float range, Vec3 *pos)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.hasPos = 1;
    sound.range = range;
    sound.id = id;
    sound.volume = volume;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    return sub_45820(&sound);
}

/* the next state, with its sound */
static void sub_3775F0(ScreenState *screen, int state, int id)
{
    Prop *prop = screen->prop;

    screen->power.state = state;
    screen->power.time = 0.0f;
    sub_46570(&screen->power.sound, 1.1f, 0.1f, sub_A5A60(prop));
    screen->power.sound = soundAt(id, 1.1f, 10.0f, sub_A5A60(prop));
    screen->power.loop = (off_4CA9B4[id * 20 + 8] & 0x10) ? id : -1;
}

void sub_3776B0(ScreenState *screen)
{
    memset(&screen->power, 0, sizeof(screen->power));
    screen->power.sound = -1;
    screen->power.loop = -1;
    sub_3775F0(screen, 0, 1486);
    screen->power.time = 0.0f;
    memset(unk_548F90.texts, 0, sizeof(unk_548F90.texts));
    unk_548F90.texts[0] = 4801;
    dword_548F58[0].target = 'ZPD4';
    dword_548F58[1].target = 'ZPD5';
}

/* the screen works on something else from now on */
void sub_377730(int target, int other)
{
    int i;

    for (i = 0; dword_548F58[i].screen; i++)
        if (dword_548F58[i].target == target) {
            dword_548F58[i].target = other;
            return;
        }
}

static void sub_377770(int line, Vec3 *pos)
{
    SoundRequest sound;
    int id;

    if (unk_548EB0[line].sound == 1513) {
        if (!sub_350C60())
            goto play;
        return;
    }
    if (unk_548EB0[line].sound == -1)
        return;
play:
    id = unk_548EB0[line].sound;
    sub_45390(&sound);
    sound.hasPos = 1;
    sound.id = id;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    sub_45820(&sound);
}

int sub_3777F0(ScreenState *screen)
{
    sub_45460(screen->power.sound);
    return 0;
}

int sub_377810(ScreenState *screen)
{
    return sub_370D30(&off_548F70, screen);
}

/* the slider under the pointer, -1 = none
   The original works the lower edge out in front of the first jump (0x377858); a plain local or y + 10 in the condition is worked out behind it, the field of a record is not.
   The record is a guess: an array of two matches as well; a plain local, a counter and four inline helpers do not */
static int sub_377830(ScreenState *screen)
{
    int i, y;

    for (i = 0, y = 28; y < 224; i++, y += 28) {
        struct { int top, bottom; } bar;

        bar.top = y;
        bar.bottom = y + 10;
        if (screen->x >= 13.0f && screen->x <= 140.0f && screen->y >= bar.top && screen->y <= bar.bottom)
            return i;
    }
    return -1;
}

/* the switch under the pointer */
static int sub_377890(ScreenState *screen)
{
    int i, y;

    for (i = 0, y = 28; y < 224; i++, y += 28)
        if (screen->x >= 144.0f && screen->x <= 176.0f && screen->y >= y && screen->y <= y + 20)
            return i;
    return -1;
}

/* a wave on a grid; the point that runs along it leaves a trace */
static void sub_3778F0(int x, int y, ScreenState *screen)
{
    int i;

    sub_1B090(x, y - 16, x, y + 16, 0x17FF1710);
    sub_1B090(x + 44, y - 16, x + 44, y + 16, 0x17FF1710);
    sub_1B090(x, y - 16, x + 44, y - 16, 0x17FF1720);
    sub_1B090(x, y - 8, x + 44, y - 8, 0x17FF1720);
    sub_1B090(x, y, x + 44, y, 0x17FF1720);
    sub_1B090(x, y + 8, x + 44, y + 8, 0x17FF1720);
    sub_1B090(x, y + 16, x + 44, y + 16, 0x17FF1720);
    for (i = 0; i < 11; i++)
        sub_1B090(x + i * 4, y + unk_4A1394[i] * 4, x + i * 4 + 4, y + unk_4A1394[i + 1] * 4, screen->power.trace[i] | 0x17FF1700);
}

static void sub_3779C0(ScreenState *screen)
{
    int i;

    byte_76D5CC++;
    if (byte_76D5CC == 6) {
        byte_76D5CC = 0;
        screen->power.point++;
        if (screen->power.point == 11)
            screen->power.point = 0;
        for (i = 0; i < 11; i++) {
            if (i == screen->power.point)
                screen->power.trace[i] = 127;
            else if (screen->power.trace[i] > 32)
                screen->power.trace[i] -= 32;
            else
                screen->power.trace[i] = 0;
        }
        if (screen->power.point == 4)
            screen->power.lamp = 255;
        else if (screen->power.lamp > 32)
            screen->power.lamp -= 32;
        else
            screen->power.lamp = 0;
    }
}

/* colour of the small bar of a switch: brighter when it is on */
static __inline int switchColour(int on)
{
    if (on)
        return 0x17FF177F;
    return 0x17FF1717;
}

/* small bars for the switches and the sliders */
static void sub_377A60(int x, int y)
{
    int i;

    for (i = 0; i < 7; i++) {
        float heat;
        unsigned int colour;

        sub_1EFB0(x + 2, y + 2 + i * 8, x + 18, y + 2 + i * 8 + 4, switchColour(unk_548EB0[i].on));
        heat = unk_548EB0[i].level * 230.0f;
        colour = ((((unsigned char)(heat + 23.0f) << 8) | (unsigned char)(255.0f - heat)) << 16) | (unsigned char)(unk_548EB0[i].level * 200.0f) | 0x1700;
        sub_1EFB0(x + 26, y + 2 + i * 8, x + 42, y + 2 + i * 8 + 4, colour);
    }
}

void sub_377B30(void)
{
    int old = textSetFont(26);
    int i;

    for (i = 0; i < 7; i++) {
        struct { int top, bottom; } bar; /* a guess, as in 0x377830 */
        char *text;
        int id;

        bar.top = (i + 1) * 28;
        bar.bottom = bar.top + 10;
        sub_36E870(13, bar.top, 140, bar.bottom, unk_548EB0[i].level, 127);
        text = sub_3D7B0(unk_548EB0[i].text);
        sub_42190(10.0f, (float)bar.bottom, text, 0x7F7F7F7F, 255);
        id = texGetId(907);
        sub_1ED50(id);
        sub_1F090(144, bar.top, 164, bar.bottom + 10, 0, g_texTable->info[id].height << 4, g_texTable->info[id].width << 4, 0, unk_548EB0[i].on ? 0x7F7F7F7F : 0x7F7F7F20);
    }
    textSetFont(old);
}

/* what the screen stands for, while flag 42 of its character is set */
static __forceinline Prop *powerTarget(ScreenState *screen)
{
    int i;

    for (i = 0; dword_548F58[i].screen; i++)
        if (dword_548F58[i].screen == screen->setup->unk00) {
            Prop *prop = propFindByName(dword_548F58[i].target);

            if (prop && sub_17510(prop->chr, 0x40000000000))
                return prop;
            break;
        }
    return 0;
}

void sub_377E70(ScreenState *screen, int event)
{
    Prop *prop = screen->prop;
    int i;

    sub_3779C0(screen);
    switch (screen->power.state) {
    case 0:
        if (absf(0.2f - screen->power.time) < 0.003f)
            sub_376A20(&unk_548F90, 4802);
        else if (absf(0.4f - screen->power.time) < 0.003f)
            sub_376A20(&unk_548F90, 4803);
        else if (absf(0.6f - screen->power.time) < 0.003f)
            sub_376A20(&unk_548F90, 4804);
        else if (absf(0.8f - screen->power.time) < 0.003f)
            sub_376A20(&unk_548F90, 4805);
    case 1:
    case 3:
        if (screen->power.time < 1.0f) {
            screen->power.time += dword_4A1384[screen->power.state];
            if (screen->power.state == 3) {
                prop->flags018 |= 0x40;
                for (i = 0; i < 7; i++)
                    if (screen->power.time > i * 0.14285715f && !(dword_76D5C8 & (1 << i))) {
                        dword_76D5C8 |= 1 << i;
                        if (unk_548EB0[i].on && unk_548EB0[i].use) {
                            Prop *target = powerTarget(screen);

                            if (target) {
                                unk_548EB0[i].use(unk_548EB0[i].level, target);
                                sub_377770(i, sub_A5A60(target));
                            }
                        } else
                            screen->power.time += 0.14285715f;
                    }
            }
        } else
            switch (screen->power.state) {
            case 3: {
                Prop *target = powerTarget(screen);

                if (target)
                    sub_213C20(0.0f, (int)target);
            }
            case 1:
                sub_3775F0(screen, 2, 1487);
                break;
            case 0:
                sub_3775F0(screen, 1, 1485);
                break;
            }
        break;
    case 2:
        if (event == 3) {
            int line = sub_377830(screen);

            if (line != -1) {
                unk_548EB0[line].level = (screen->x - 13.0f) * 0.0078740157f;
                dword_548EA8 = line;
            } else {
                line = sub_377890(screen);
                if (line != -1)
                    unk_548EB0[line].on ^= 1;
                else if (screen->x >= 13.0f && screen->x <= 240.0f && screen->y >= 220.0f && screen->y <= 240.0f) {
                    sub_3775F0(screen, 3, 1484);
                    dword_76D5C8 = 0;
                    sub_36CF10(sub_36CF00(screen->player));
                }
            }
        } else if (event == 1)
            dword_548EA8 = -1;
        else if (event == 2 && dword_548EA8 != -1) {
            float level = (screen->x - 13.0f) * 0.0078740157f;

            if (level < 0.0f)
                level = 0.0f;
            else if (level > 1.0f)
                level = 1.0f;
            unk_548EB0[dword_548EA8].level = level;
        }
        break;
    }
    if (screen->power.loop != -1)
        if (sub_468A0(&screen->power.sound, sub_A5A60(prop), screen->power.loop, 1.1f, 10.0f, 1.0f, 0))
            prop->flags018 |= 0x40;
}

/* the frame on the right, and the sum of all levels that are on */
void sub_377C20(void)
{
    char buffer[256];
    int old = textSetFont(26);
    char *text;
    float width, sum;
    int i;

    sub_36E020(168, 28, 240, 206);
    sub_36E090(13, 220, 240, 240, 64);
    text = sub_3D7B0(4806);
    width = textWidth(text);
    sub_42190((227.0f - width) * 0.5f + 13.0f, 225.0f, text, 0x7F17177F, 255);
    text = sub_3D7B0(4807);
    sub_42190(171.0f, 90.0f, text, 0x7F007F, 255);
    text = sub_3D7B0(4808);
    sub_40A40(text, 67.0f, 0, 1);
    sub_42190(171.0f, 104.0f, text, 0x7F007F, 255);
    textSetScale(1.0f, 1.0f, 1.0f);
    text = sub_3D7B0(4809);
    sum = 0.0f;
    for (i = 0; i < 7; i++)
        if (unk_548EB0[i].on)
            sum += unk_548EB0[i].level;
    sprintf(buffer, "%s:%2.2f", text, sum);
    sub_40A40(buffer, 67.0f, 0, 0);
    sub_42190(171.0f, 194.0f, buffer, 0x7F007F, 255);
    textSetScale(1.0f, 1.0f, 1.0f);
    textSetFont(old);
}

void sub_3782B0(ScreenState *screen)
{
    switch (screen->power.state) {
    case 0:
        if (sub_36F010(screen, &unk_548FE8, -1.0f))
            sub_376960(&unk_548F90, screen);
        break;
    case 1:
        if (sub_36F010(screen, &unk_549038, -1.0f))
            sub_36E870(64, 128, 192, 138, screen->power.time, 127);
        break;
    case 2:
    case 3:
        if (sub_36F010(screen, &unk_549088, -1.0f)) {
            sub_377B30();
            sub_377C20();
            sub_3778F0(172, 54, screen);
            sub_1EFB0(172, 78, (int)(screen->power.lamp * 0.15686275f + 172.0f), 82, screen->power.lamp | 0x17FF1700);
            sub_377A60(172, 128);
        }
        if (screen->power.state == 3 && sub_36F010(screen, &unk_5490D8, -1.0f))
            sub_36E870(64, 128, 168, 138, screen->power.time, 127);
        break;
    }
}
