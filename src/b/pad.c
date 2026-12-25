/* 0x0425A0-0x043B60: the controllers. g_pads holds the 4 physical ones, g_simPads 16 per-player copies used instead when
   dword_76B0FC is set. Their input can be recorded and played back: the state of that is dword_6B98A4. */
#include <string.h>
#include "actors.h"
#include "game.h"
#include "draw.h"
#include "maths.h"
#include "net.h"
#include "profile.h"
#include "system.h"
#include "text.h"
#include "pad.h"
#include "panels.h"
#include "rules.h"
#include "uicalls.h"
#include "menucalls.h"
#include "frontvars.h"

extern Pad g_pads[4], g_simPads[16];
extern int g_numPads, g_padsDisabled;
extern int dword_6B9898;
static int dword_6B98A0, dword_6B98A8, dword_6B98AC, dword_6B98B4;
static float dword_6B98B0;                      /* seconds until the recording starts or stops */
static char *dword_6B94C0, *dword_6B989C;       /* place in the recording, and its start */
extern int dword_79E6F0, dword_797E80;
extern int dword_7E7220[4], dword_7E7230[4], dword_7E7250[4];   /* buttons down, frames left, and buttons pressed, by controller */

void debugNull();
int  log2Ceil(unsigned int n);
extern int dword_6B9890, dword_6B9894;
void sub_69EA0(int), sub_69ED0(void);
void sub_1CCE70(int pressed, int buttons), sub_1CCF80(void);

void sub_42510(void)
{
    switch (dword_6B98A4) {
    case 4:
    case 5:
        dword_6B98A4 = 3;
    case 1:
    case 2:
    case 3:
        dword_6B94C0 = dword_6B989C;
        dword_6B98AC = 0;
        randSeed(1);
        break;
    }
    if (dword_6B98A4 == 3) {
        PlayerSettings *src = sub_69620(frontVars.profile);
        sub_69E60()->settings = *src;
    }
    dword_6B98B4 = 0;
}

void sub_425A0(void)
{
    if (!(g_gameFlags & 0x800000) && (dword_6B98A4 == 3 || dword_6B98A4 == 5)) {
        sub_69EA0(dword_6B94C0 - dword_6B989C);
        dword_6B98A4 = 4;
    }
}

void sub_425E0(void)
{
    if (!(g_gameFlags & 0x800000) && (dword_6B98A4 == 3 || dword_6B98A4 == 5)) {
        dword_6B98B0 = 3.0f;
        dword_6B98A4 = 5;
    }
}

int sub_42620(void) { return dword_6B98A4 != 5 && dword_6B98A4 != 2; }

void sub_42640(void)
{
    if (!(g_gameFlags & 0x800000) && (dword_6B98A4 == 3 || dword_6B98A4 == 5)) {
        sub_69EA0(dword_6B94C0 - dword_6B989C);
        dword_6B98A4 = 4;
    }
    dword_6B98B4 = 1;
}

int sub_42690(void) { return dword_6B98B4; }

int padSetDisabled(int disabled)
{
    int old = g_padsDisabled;
    g_padsDisabled = disabled;
    return old;
}

int padFindPlayer(int pad)
{
    int i;
    for (i = 0; i < 4; i++)
        if (g_padMap[i] == pad)
            return i;
    return -1;
}

int padGetMapping(int player) { return g_padMap[player]; }

void padReset(Pad *pad)
{
    int i;

    pad->unk08 = 0;
    pad->unk0C = 0;
    pad->buttons = 0;
    pad->buttonsPressed = 0;
    for (i = 0; i < 7; i++)
        pad->axis[i] = 128;
}

int padIsPresent(int pad) { return g_pads[pad].present; }

int padUpdateMapping(void)
{
    int i;
    int count = 0;

    if (g_padsDisabled)
        return count;
    for (i = 0; i < 4; i++) {
        if (g_pads[i].present) {
            if (count < 4)
                g_padMap[count] = i;
            count++;
        }
    }
    g_numPads = count;
    return count;
}

int padGetButtons(int player)
{
    if (g_padsDisabled)
        return 0;
    if (dword_76B0FC)
        return g_simPads[player].buttons;
    return g_pads[g_padMap[player]].buttons;
}

int padGetPressed(int player)
{
    if (g_padsDisabled)
        return 0;
    if (dword_76B0FC)
        return g_simPads[player].buttonsPressed;
    return g_pads[g_padMap[player]].buttonsPressed;
}

void padConsume(int player, int buttons)
{
    Pad *pad;

    if (dword_76B0FC)
        pad = &g_simPads[player];
    else
        pad = &g_pads[g_padMap[player]];
    pad->consumed |= buttons;
    pad->buttons &= ~buttons;
}

unsigned char padGetAxis(int player, int axis)
{
    Pad *pad;

    if (dword_76B0FC)
        pad = &g_simPads[player];
    else
        pad = &g_pads[g_padMap[player]];
    if (g_padsDisabled)
        return 128;
    return pad->axis[axis];
}

int sub_42BF0(int player)
{
    Pad *pad;

    if (g_padsDisabled)
        return 0;
    if (dword_76B0FC)
        pad = &g_simPads[player];
    else
        pad = &g_pads[g_padMap[player]];
    return pad->unk34;
}

int padGetButtonsRaw(int pad)
{
    if (g_padsDisabled)
        return 0;
    return g_pads[pad].buttons;
}

void padSetAxis(int player, int axis, unsigned char value)
{
    Pad *pad;

    if (dword_76B0FC)
        pad = &g_simPads[player];
    else
        pad = &g_pads[g_padMap[player]];
    if (!g_padsDisabled)
        pad->axis[axis] = value;
}

void padClearSim(void)
{
    int i;
    for (i = 0; i < 16; i++) {
        g_simPads[i].buttons = 0;
        g_simPads[i].buttonsPressed = 0;
        g_simPads[i].consumed = 0;
    }
}

void padSetMapping(int player, int pad) { g_padMap[player] = pad; }

int sub_42F90(void)
{
    if (g_gameFlags & 0xE0000200)
        return 0;
    if (dword_79094C <= 100 && g_players && (int)g_players->state == 256)
        return 0;
    return 1;
}

/* buttons not yet consumed; uses the word at 0x0C (previous state?) */
int sub_42760(int player)
{
    if (g_padsDisabled)
        return 0;
    if (dword_76B0FC)
        return g_simPads[player].unk0C & ~g_simPads[player].consumed;
    return g_pads[g_padMap[player]].unk0C & ~g_pads[g_padMap[player]].consumed;
}

/* swallow everything until released, sticks centred */
void padConsumeAll(int player)
{
    Pad *pad = dword_76B0FC ? &g_simPads[player] : &g_pads[g_padMap[player]];

    padConsume(player, 0xFFFF);
    pad->axis[0] = 128;
    pad->axis[1] = 128;
    pad->axis[2] = 128;
    pad->axis[3] = 128;
    pad->axis[4] = 128;
    pad->axis[5] = 128;
    pad->axis[6] = 128;
}

void sub_42920(int player, float a)
{
    Pad *pad;

    if (g_padsDisabled)
        return;
    if (dword_76B0FC)
        pad = &g_simPads[player];
    else
        pad = &g_pads[g_padMap[player]];
    pad->unk00 = a;
}

void padInit(void)
{
    int i;
    sub_18FEB0();
    for (i = 0; i < 4; i++)
        g_pads[i].unk00 = 0.25f;
    for (i = 0; i < 16; i++)
        g_simPads[i].unk00 = 0.25f;
}

static __inline void padCentre(int *axis)
{
    axis[0] = 128;
    axis[1] = 128;
    axis[2] = 128;
    axis[3] = 128;
    axis[4] = 128;
    axis[5] = 128;
    axis[6] = 128;
}

void sub_428D0(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        g_pads[i].consumed |= 0xFFFF;
        g_pads[i].buttons &= ~0xFFFF;
        {
            int j;
            for (j = 0; j < 7; j++)
                g_pads[i].axis[j] = 128;
        }
    }
}

static __inline float deadZone(float value, float dead)
{
    if (dead > 0) {
        if (value < 0.0f - dead)
            value = value + dead;
        else if (value > dead)
            value = value - dead;
        else
            return 0;
        value = value / (1.0f - dead);
    }
    return value;
}

/* a stick, -1 to 1, 0 inside the dead zone Pad.unk00 */
float sub_42970(int player, int axis)
{
    Pad *pad;
    float value, dead;

    if (g_padsDisabled)
        return 0;
    if (dword_76B0FC)
        pad = &g_simPads[player];
    else
        pad = &g_pads[g_padMap[player]];
    dead = pad->unk00;
    if (pad->axis[axis] < 128)
        value = (pad->axis[axis] - 128) * 0.0078125f;
    else
        value = (pad->axis[axis] - 128) * 0.00787401572f;
    return deadZone(value, dead);
}

/* two buttons as a stick */
float sub_42A70(int player, int more, int less)
{
    float up = 0, down = 0;

    if (g_padsDisabled)
        return 0;
    if (sub_42760(player) & more)
        up = 1.0f;
    if (sub_42760(player) & less)
        down = 1.0f;
    return up - down;
}

float sub_42AE0(int player, int axis, int more, int less)
{
    float value = sub_42A70(player, more, less) + sub_42970(player, axis);

    if (g_padsDisabled)
        return 0;
    if (value > 1.0f)
        return 1.0f;
    if (value < -1.0f)
        return -1.0f;
    return value;
}

/* rumble */
void sub_42B60(int player, int amount)
{
    Pad *pad;

    if (g_padsDisabled)
        return;
    if (dword_7DE30C != 7)
        amount = 0;
    if (netIsActive()) {
        if (g_players[player].controller < 0)
            return;
        if (sub_2E4B80(g_players[player].controller))
            amount = 0;
    }
    if (dword_76B0FC)
        pad = &g_simPads[player];
    else
        pad = &g_pads[g_padMap[player]];
    pad->unk34 = amount > 127 ? 127 : amount;
}

int sub_431C0(int player) { return (word_7E7240 & (1 << g_padMap[player])) != 0; }

/* the name of a button for a text: a picture (behind the letter 11) or a word */
void sub_42D10(int button, char *text)
{
    switch (button) {
    case 1: strcpy(text, "\vA"); break;
    case 2: strcpy(text, "\vA"); break;
    case 4: strcpy(text, "\vO"); break;
    case 8: strcpy(text, "\vN"); break;
    case 12: strcpy(text, "\vB"); break;
    case 16: strcpy(text, "\v4"); break;
    case 32: strcpy(text, "\v1"); break;
    case 64: strcpy(text, "\v3"); break;
    case 128: strcpy(text, "\v2"); break;
    case 512: strcpy(text, "START"); break;
    case 256: strcpy(text, "\v5"); break;
    case 1024: strcpy(text, sub_3D7B0(6495)); break;
    case 2048: strcpy(text, sub_3D7B0(6496)); break;
    case 4096: strcpy(text, sub_3D7B0(6497)); break;
    default: strcpy(text, "NA"); break;
    case 0x8000: strcpy(text, "\v6"); break;
    case 0x4000: strcpy(text, "\v7"); break;
    case 0x2000: strcpy(text, sub_3D7B0(6498)); break;
    }
}

/* darkens the picture and says which controllers are missing */
void sub_42FD0(void)
{
    char text[256];
    int x, y, blend, filter, align, style, first, height, player, lines, more;
    unsigned int missing;

    if (!sub_2D2250()) {
        word_7E7240 = 0;
        return;
    }
    if (!word_7E7240 && !dword_6B9890 && !dword_6B9894)
        return;
    if (g_gameFlags & 0xE0000200)
        return;
    if (dword_79094C <= 100 && g_players && S32(g_players, 0x114) == 256)
        return;
    first = log2Ceil((~word_7E7240 + 1) & word_7E7240);
    x = dword_4E8CF0 / 2;
    y = dword_4E8CF4 / 2;
    style = textSetFont(21);
    height = (int)flt_7E7264;
    filter = sub_19D70(1);
    blend = sub_19650(0);
    align = dword_7E7260;
    sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, 95);
    player = first + 1;
    dword_7E7260 = 1;
    sub_3D7F0(text, sub_3D7B0(6513), "d", player);
    lines = (int)textHeight(text);
    more = (popCount(word_7E7240) - 1) * height;
    y -= ((lines + height) >> 1) + more;
    missing = word_7E7240 >> first;
    do {
        if (missing & 1) {
            sub_3D7F0(text, sub_3D7B0(6513), "d", player);
            sub_42490(&x, &y, text, 0x7F7F7F7F);
            x = dword_4E8CF0 >> 1;
            y += height * 2;
        }
        missing >>= 1;
        player++;
    } while (missing);
    sub_19650(blend);
    sub_19D70(filter);
    textSetFont(style);
    dword_7E7260 = align;
}

void sub_431F0(int mode, int a, int size)
{
    dword_6B98A4 = mode;
    dword_6B98A8 = a;
    dword_6B989C = sub_69E70();
    dword_6B98A0 = size;
    sub_42510();
}

/* one byte or word of a stream */
static __inline unsigned char readByte(char **at)
{
    unsigned char value = *(unsigned char *)*at;
    *at += 1;
    return value;
}

static __inline unsigned short readWord(char **at)
{
    unsigned short value = *(unsigned short *)*at;
    *at += 2;
    return value;
}

#define READ_BYTE(to) to = readByte(&dword_6B94C0)
#define READ_WORD(to) to = readWord(&dword_6B94C0)
#define WRITE_BYTE(value) *dword_6B94C0 = (char)(value); dword_6B94C0 += 1
#define WRITE_WORD(value) *(short *)dword_6B94C0 = (short)(value); dword_6B94C0 += 2

/* plays back or records one frame; dword_6B98A4: 1 playing, 2 about to stop, 3 recording, 4 stopped, 5 about to end the recording */
void sub_43220(void)
{
    int i, j, ended = 0;

    if (((sub_42760(0) | sub_42760(1) | sub_42760(2) | sub_42760(3)) & 0x280 || sub_190520()) && !dword_6B98AC) {
        if (dword_6B98A4 == 1 || dword_6B98A4 == 2) {
            dword_6B98B0 = 0;
            dword_6B98A4 = 2;
            ended = 1;
        }
    }
    if (dword_6B98A8 && dword_6B98A4 == 1)
        dword_6B9898 = 0;
    if (onlineIsLive() && (g_gameFlags & 0x40) && sub_190520())
        sub_42640();
    for (i = 0; i < dword_6B98A8; i++) {
        int pad = g_padMap[i];

        switch (dword_6B98A4) {
        case 5:
            dword_6B98B0 -= (1.0f / dword_4E8CEC) * (dword_4E7948 > 1.0f ? dword_4E7948 : 1.0f);
            if (dword_6B98B0 < 0)
                sub_425A0();
            break;
        case 2:
            dword_6B98B0 -= (1.0f / dword_4E8CEC) * (dword_4E7948 > 1.0f ? dword_4E7948 : 1.0f);
            padReset(&g_pads[pad]);
            dword_4E7948 = 1.0f;
            ended = 1;
            dword_4E7940 = 1;
            dword_4E7944 = 0;
            dword_4E794C = 0;
            g_pads[pad].present = 1;
            if (dword_6B98B0 < 0 && !dword_6B98AC) {
                dword_4C0458 = dword_79E6F0;
                dword_4C045C = dword_797E80;
                dword_6B98AC = 1;
                for (j = 0; j < dword_6B98A8; j++)
                    debugNull(j);
                sub_69ED0();
                randSeed(dateNow());
            }
            break;
        case 1:
            if (!dword_6B98AC && dword_6B94C0 < dword_6B989C + dword_6B98A0) {
                int before;

                READ_BYTE(dword_4E7940);
                dword_4E7948 = (float)dword_4E7940;
                READ_BYTE(dword_4E7944);
                dword_4E794C = (float)dword_4E7944;
                READ_WORD(dword_7DE318);
                READ_WORD(dword_7497B0);
                before = g_pads[pad].unk08;
                READ_WORD(g_pads[pad].unk0C);
                g_pads[pad].buttons = g_pads[pad].unk0C & ~before;
                g_pads[pad].buttonsPressed = before & ~g_pads[pad].unk0C;
                READ_BYTE(g_pads[pad].axis[1]);
                READ_BYTE(g_pads[pad].axis[2]);
                READ_BYTE(g_pads[pad].axis[3]);
                READ_BYTE(g_pads[pad].axis[4]);
                READ_BYTE(g_pads[pad].axis[5]);
                READ_BYTE(g_pads[pad].axis[6]);
            } else {
                padReset(&g_pads[pad]);
                dword_4E7948 = 1.0f;
                ended = 1;
                dword_4E7940 = 1;
                dword_4E7944 = 0;
                dword_4E794C = 0;
                g_pads[pad].present = 1;
            }
            if (ended && !dword_6B98AC) {
                dword_6B98B0 = 3.0f;
                dword_6B98A4 = 2;
            }
            break;
        case 3:
            WRITE_BYTE(dword_4E7940);
            WRITE_BYTE(dword_4E7944);
            WRITE_WORD(dword_7DE318);
            WRITE_WORD(dword_7497B0);
            WRITE_WORD(g_pads[pad].unk0C);
            WRITE_BYTE(g_pads[pad].axis[1]);
            WRITE_BYTE(g_pads[pad].axis[2]);
            WRITE_BYTE(g_pads[pad].axis[3]);
            WRITE_BYTE(g_pads[pad].axis[4]);
            WRITE_BYTE(g_pads[pad].axis[5]);
            WRITE_BYTE(g_pads[pad].axis[6]);
            if (dword_6B94C0 + 14 >= dword_6B989C + dword_6B98A0)
                dword_6B98A4 = 4;
            break;
        }
    }
}

/* is a button or a stick of this player moved? */
int sub_43850(int player)
{
    int i;

    if (g_padsDisabled)
        return 0;
    if (sub_42760(player))
        return 1;
    for (i = 0; i < 7; i++) {
        if (sub_42970(player, i) < -0.05f || sub_42970(player, i) > 0.05f)
            return 1;
    }
    return 0;
}

void sub_438B0(void)
{
    int i;

    dword_6B9898 = 0;
    sub_190340();
    if (!g_padsDisabled && dword_76B0FC) {
        for (i = 0; i < sub_1CDAE0(); i++) {
            Pad *sim = &g_simPads[sub_356800(i)];

            g_pads[g_padMap[i]].unk34 = sim->unk34;
        }
    }
    for (i = 0; i < 4; i++) {
        Pad *pad = &g_pads[i];

        g_pads[i].consumed = 0;
        sub_18FF70(pad, i);
        if (g_pads[i].present)
            sub_1CCE70(pad->buttons, pad->unk0C);
    }
    for (i = 0; i < 4; i++) {
        dword_7E7250[i] = g_pads[i].unk0C;
        dword_7E7220[i] = g_pads[i].buttons;
        if (dword_7E7230[i] > 0)
            dword_7E7230[i] = dword_7E7230[i] - dword_4E7940 < 0 ? 0 : dword_7E7230[i] - dword_4E7940;
    }
    if (!g_padsDisabled && dword_76B0FC) {
        for (i = 0; i < sub_1CDAE0(); i++) {
            Pad *sim = &g_simPads[sub_356800(i)];

            sim->unk34 = g_pads[g_padMap[i]].unk34;
        }
    }
    sub_1CCF80();
    if (dword_79094C <= 100)
        sub_43220();
}

/* the input of a player for the network: the buttons, then the sticks without their lowest bit */
void sub_43A90(int player, void *data, int size)
{
    Pad *pad;
    int i;

    if (dword_76B0FC)
        pad = &g_simPads[player];
    else
        pad = &g_pads[g_padMap[player]];
    *(short *)data = (short)pad->unk0C;
    data = (char *)data + 2;
    for (i = 0; i != size - 2; i++) {
        *(char *)data = pad->axis[i + 1] & 0xFE;
        data = (char *)data + 1;
    }
}

void sub_43AF0(int player, void *data, int size)
{
    Pad *pad;
    int i, before, now;

    if (dword_76B0FC)
        pad = &g_simPads[player];
    else
        pad = &g_pads[g_padMap[player]];
    now = readWord((char **)&data);
    before = pad->unk08;
    pad->buttons = now & ~before;
    pad->buttonsPressed = before & ~now;
    pad->unk0C = now;
    pad->unk08 = now;
    for (i = 0; i != size - 2; i++)
        pad->axis[i + 1] = readByte((char **)&data);
}
