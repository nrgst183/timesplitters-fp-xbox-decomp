/* 0x064CD0-0x069587: game/game.c (name from an assertion string): mode switching and rule helpers */
#include <string.h>
#include <stdio.h>
#include "chrcalls.h"          /* first: 0x65040 depends on it */
#include "rooms.h"
#include "types.h"
#include "effects.h"
#include "weapons.h"
#include "profile.h"
#include "level.h"
#include "system.h"
#include "text.h"
#include "game.h"
#include "draw.h"
#include "sound.h"
#include "maths.h"
#include "actors.h"
#include "net.h"
#include "menu.h"
#include "texture.h"
#include "modes.h"
#include "loading.h"
#include "nearby.h"
#include "panels.h"
#include "rules.h"
#include "soundcalls.h"
#include "uicalls.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "netcalls.h"
#include "worldcalls.h"
#include "matchvars.h"
#include "chrFlags.h"
#include "frontvars.h"

extern int dword_6B7AAC, dword_4C0A2C;
extern int dword_6F1198, dword_6F11A8, dword_4D2880;
extern float dword_4D2884[5], dword_4D2898[3];
extern char *off_4D2800[][5];                               /* endings of 1st, 2nd, 3rd, 4th and the rest; by language, then 5 more */
extern unsigned int dword_4D28CC[], dword_4D28E0[], dword_4D28F4[];
extern char *off_4D2788[][5];                               /* the same for sub_656A0 */
extern char off_478870[];
extern float dword_6F119C, dword_6F1190, dword_6F11AC;
extern int dword_6F11A0, dword_6F1194, dword_7DE3E0;
extern int dword_4D2878, dword_4D287C, dword_7DE31C, dword_7DE328;
extern char byte_7DE401;                       /* start of the settings in use, a GameSetup */
extern unsigned char byte_7DE478[16];                       /* by the numbers 1-16 in byte_7DE404 */
extern unsigned char byte_7DE404[];
extern int dword_7DE488;
extern int dword_4D1934;
extern CameraDef unk_4D1A00, unk_4D2908;


void sub_1CE180(void), sub_356920(void);
void sub_125F50(ChrFx *, float);
void  debugNull();
int sub_35DE70(void), sub_357690(void);
void sub_1CD590(int scene), sub_1CD1E0(void), sub_42510(void), sub_5FED0(int);
void sub_455D0(void), sub_15BDC0(void);
void sub_2E7010(int player), sub_64090(void), sub_640B0(void);
void sub_231A20(void);
void sub_227B50(void), sub_25F010(void), sub_45FD0(void);

void sub_239820(void), sub_23A040(void);
int sub_231310(void), sub_22CB50(void), sub_22CB60(void), sub_2BE600(int weapon, int variant);
ModeGoal *sub_230570(int mode);
void sub_173E0(int ticks, int i, TimeCheck *out);
Prop *sub_64240(Chr *except);
void sub_225C70(void), sub_231760(void), sub_61F30(void), sub_228870(void);
char *sub_227C30(int a);
extern int dword_6D60E8;
extern float flt_7DE48C;
extern int dword_7DE4A0;                                    /* number in dword_7A3580 of a player with a bit in dword_7A2BC8, -1 none */

int sub_64CE0(void)
{
    if (g_gameFlags & 0x20000000)
        return 0;
    return dword_79094C < 101 || dword_79094C > 107;
}

int sub_64D10(void)
{
    return byte_7DE455 == 10 && dword_79094C != 100 && dword_79094C != 56 && !(g_gameFlags & 0x40);
}

int sub_64D60(int id)
{
    int i;
    for (i = 0; i < 13; i++)
        if (id == word_4D1AC0[i].id)
            return i;
    return -1;
}

LevelInfo *sub_64D90(int id)
{
    int i = sub_64D60(id);
    if (i >= 0)
        return &word_4D1AC0[i];
    return 0;
}

int sub_64E20(int id)
{
    int i;
    for (i = 0; i < 17; i++)
        if (dword_4D2388[i].id == id)
            return i;
    return -1;
}

int sub_64E70(int a, int b)
{
    if (a == 11 || a == 12)
        return b >= 12 && (b <= 13 || b == 20);
    return 0;
}

int sub_64EA0(int a)
{
    switch (a) {
    case 7:
    case 9:
        return 2;
    case 12:
        return 3;
    case 3: case 4: case 5: case 6: case 8: case 10:
    case 15: case 16: case 17: case 18: case 19:
        return 1;
    default:
        return 1;
    }
}

void sub_64EF0(char *dst, int i) { strcpy(dst, sub_3D7B0(i + 2859)); }

/* counts bits in one column of the unlock table */
int sub_66280(int player, int row, int column)
{
    int i, count = 0;
    for (i = 0; i < 13; i++)
        if (sub_69900(player)->levels[row][column] & (1 << i))
            count++;
    return count;
}

int sub_660C0(int player)
{
    int i, j, count = 0;
    Score (*row)[3] = &sub_69900(player)->best[7];
    for (i = 0; i < 9; i++)
        for (j = 0; j < 3; j++)
            if (row[i][j].value)
                count++;
    return count;
}

int sub_66100(int player)
{
    int i, j, count = 0;
    Score (*row)[3] = sub_69900(player)->best;
    for (i = 0; i < 7; i++)
        for (j = 0; j < 3; j++)
            if (row[i][j].value)
                count++;
    return count;
}

extern int dword_4D28A8[4];

/* models and textures of the medals */
void sub_663F0(void)
{
    int i;
    for (i = 0; i < 4; i++)
        sub_A5E40(dword_4D28A8[i]);
    for (i = 3; i < 20; i++)
        texLoad(dword_4D1F78[i].texture);
}

unsigned int sub_66430(void)
{
    if (dword_7DE45C & 0x800000)
        return 4;
    if (dword_7DE45C & 0x400000)
        return 3;
    if (dword_7DE45C & 0x200000)
        return 2;
    return ((unsigned int)dword_7DE45C >> 20) & 1;
}

/* colour tables with the alpha byte scaled */
int sub_664A0(int i, float alpha) { return (dword_4D28CC[i] & 0xFFFFFF00) | (unsigned int)((dword_4D28CC[i] & 0xFF) * alpha); }
int sub_664E0(int i, float alpha) { return (dword_4D28E0[i] & 0xFFFFFF00) | (unsigned int)((dword_4D28E0[i] & 0xFF) * alpha); }
int sub_66520(int i, float alpha) { return (dword_4D28F4[i] & 0xFFFFFF00) | (unsigned int)((dword_4D28F4[i] & 0xFF) * alpha); }

/* the choice of sub_687A0: looking up and down the other way round, on or off */
void sub_665D0(void)
{
    char *text[2];
    int x = (int)(dword_7E71C8->x0 + dword_7E71C8->width * 0.55f);
    int y = (int)(dword_7E71C8->y0 + dword_7E71C8->height * 0.1f);
    int width = (int)(dword_7E71C8->width * 0.4f);
    int border = (int)(dword_7E71C8->height * 0.03f);
    int height, i, texture, w, h;

    text[0] = "Inverse Look ON";
    text[1] = "Inverse Look OFF";
    textSetFont(22);
    height = (int)((int)(flt_7E7264 * 2.0f) + border * 2.0f);
    sub_19D70(1);
    sub_19650(0);
    sub_1EFB0(x, y, x + width, y + height, 40);
    for (i = 0; i < 2; i++) {
        int colour, shadow, half;

        if (dword_6F11A0 == i) {
            colour = 0x7F7F7F7F;
            shadow = 0x28002F;
        } else {
            colour = 0x7F7F7F50;
            shadow = 30;
        }
        half = (int)textWidth(text[i]);
        sub_41E30((float)(int)(width * 0.5f + x - half * 0.5f), (float)(int)(i * flt_7E7264 + (float)(y + border)),
                  text[i], colour, shadow);
    }
    texture = texGetId(5);
    w = g_texTable->info[texture].width;
    h = g_texTable->info[texture].height;
    sub_1ED50(texture);
    sub_1F090(0, dword_4E8CF4 - 295, 1024, dword_4E8CF4 + 217, 0, 0, w * 16, h * 16, 0x7F7F7F7F);
}

void sub_667B0(void)
{
    int slot;
    if (byte_7DE455 == 10 && dword_79094C != 100) {
        sub_9DA10();
        slot = sub_61EE0(0);
        if (slot != -1)
            sub_61E90(slot, 1);
    }
}

void gameSetMode(int mode)
{
    if (mode != dword_7DE30C) {
        dword_7DE30C = mode;
        dword_7DE300 = 0.0f;
    }
}

void sub_65F40(void)
{
    gameSetMode(2);
    sub_99280();
    sub_6D0B0();
    sub_1CE180();
    if (dword_6F11B4 == 1) {
        sub_356920();
        dword_6F11B4 = 0;
        gameSetMode(11);
        return;
    }
    if (dword_6F11B4 == 2) {
        sub_356BB0("d:/build/game/game/game.c", 3697, 1);
        if (sub_352790()) {
            dword_6F11B4 = 0;
            gameSetMode(11);
            return;
        }
    }
    dword_6F11B4 = 0;
}

float sub_65270(void)
{
    if (g_gameFlags & 0x40)
        return 1.6f;
    if (byte_7DE455 == 10)
        return (dword_7DE45C & 0x10000) ? 4.0f : 1.75f;
    return 3.0f;
}

int sub_64DD0(int second, int id)
{
    LevelInfo *entry = sub_64D90(id);
    if (entry) {
        if (!second)
            return entry->unk0C[0];
        return entry->unk0C[1];
    }
    return 0;
}

void sub_65420(void)
{
    dword_6F11B4 = netIsActive() ? 2 : 0;
    dword_6B7AA8 = 0;
    sub_5A120();
    if (dword_7DE30C != 9 && dword_7DE30C != 10 && dword_7DE30C != 11)
        gameSetMode(9);
}

/* time as h:mm:ss.t; the text for no time is written twice */
void sub_64F20(char *dst, int time)
{
    int frames, seconds, minutes;

    if (!time)
        sprintf(dst, "%s", sub_3D7B0(3731));
    dst[0] = 0;
    frames = time % 60;
    seconds = time / 60 % 60;
    minutes = time / 60 / 60;
    if (!time)
        sprintf(dst, "%s", sub_3D7B0(3731));
    else
        sprintf(dst, "%d:%02d:%02d.%d", minutes / 60, minutes % 60, seconds, frames * 100 / 600);
}

void sub_64FC0(char *dst, int time)
{
    int frames = time % dword_4E8CEC;
    int seconds = time / dword_4E8CEC;
    int minutes = seconds / 60;
    int tenths;

    seconds %= 60;
    tenths = frames * 100 / (dword_4E8CEC * 10);
    if (minutes > 99)
        minutes = 99;
    if (!time)
        sprintf(dst, "%s", sub_3D7B0(3731));
    else
        sprintf(dst, "%d:%02d.%d", minutes, seconds, tenths);
}

/* time in words, "1 h 2 ...", or h:mm:ss.t in one language */
void sub_65040(char *dst, int time)
{
    int compact = g_language == 3;
    int frames, seconds, minutes, hours, tenths;

    if (!time)
        sprintf(dst, "%s", sub_3D7B0(3731));
    frames = time % dword_4E8CEC;
    seconds = time / dword_4E8CEC;
    minutes = seconds / 60;
    seconds %= 60;
    hours = minutes / 60;
    tenths = frames * 100 / (dword_4E8CEC * 10);
    if (hours > 99)
        hours = 99;
    dst[0] = 0;
    if (compact) {
        if (hours > 0)
            sprintf(dst, "%d:%02d:%02d.%d", hours, minutes % 60, seconds, tenths);
        else
            sprintf(dst, "%d:%02d.%d", minutes % 60, seconds, tenths);
    } else {
        if (hours > 0)
            strcat(dst, strFormat("%d h", hours));
        if (hours || minutes > 0)
            strcat(dst, strFormat(" %d %s", minutes % 60, sub_3D7B0(5872)));
        if (seconds || tenths)
            strcat(dst, strFormat(" %d.%d %s", seconds, tenths, sub_3D7B0(5873)));
    }
}

int sub_652C0(int a, int b)
{
    if (a == 58 || a == 25 || a == 59)
        return 1;
    switch (b) {
    case 113:
    case 118: case 119: case 120: case 121: case 122: case 123: case 124: case 125: case 126: case 127:
    case 128: case 129: case 130: case 131: case 132: case 133: case 134: case 135: case 136: case 137:
    case 138: case 139: case 140: case 141: case 142: case 143: case 144: case 145: case 146: case 147:
    case 148: case 149: case 150: case 151: case 152: case 153: case 154:
    case 156: case 160: case 163:
        return 1;
    }
    return 0;
}

/* marks a challenge as won with this medal and the lower ones */
void sub_65340(int player, int challenge, int medals)
{
    int i, word = challenge >> 5, bit = challenge % 32;
    if (challenge >= 0 && challenge < 128) {
        medals--;
        for (i = 0; i <= medals; i++)
            sub_69900(player)->challenges[i][word] |= 1 << bit;
    }
}

void sub_653B0(int a)
{
    dword_6B7AA8 = 1;
    dword_7DE304 = (dword_7DE304 != 0) + 1;
    if (dword_7DE30C != 9 && dword_7DE30C != 10 && dword_7DE30C != 11)
        gameSetMode(9);
    dword_6B7AAC = a;
    if (!a && !(g_gameFlags & 0x20100000)) {
        sub_25EEC0();
        sub_227C50();
    }
}

void sub_65470(void)
{
    dword_6F11B4 = netIsActive() != 0;
    dword_6B7AA8 = 0;
    if (sub_69E60() && (dword_7DE45C & 0x10000))
        sub_69E60()->size = 0;
    sub_5A120();
    if (dword_7DE30C != 9 && dword_7DE30C != 10 && dword_7DE30C != 11)
        gameSetMode(9);
}

/* a slowly recovering value of one character */
void sub_654E0(void)
{
    Chr *chr = &g_chrs[byte_7DE498];
    if (chr->prop->maxHealth > chr->prop->armour && dword_7DE318 - chr->prop->unk1D4 > dword_4E8CEC * 5) {
        chr->prop->armour += 0.003f;
        chr->prop->armour = chr->prop->health > chr->prop->maxHealth ? chr->prop->maxHealth : chr->prop->armour;
    }
    chr->armour = chr->prop->armour;
}

/* a point every 15 seconds for whoever holds one of the props */
void sub_65590(void)
{
    int i;
    if (dword_7DE30C == 5)
        return;
    dword_6F11A8 -= dword_4E7944;
    if (dword_6F11A8 <= 0) {
        dword_6F11A8 += dword_4E8CEC * 15;
        for (i = 0; i < dword_74C394; i++) {
            Pickup *base = dword_7A2C60[i].prop->pickup;
            if (base->holder)
                sub_64460(base->holder->chr, 1);
        }
    }
}

/* the first place is shared by players of different teams */
int sub_65600(void)
{
    int i, count = 0, team = -1, same = 1;
    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        if (sub_3568C0(i) && g_chrs[i].rank == 1) {
            count++;
            if (count == 1)
                team = g_chrs[i].team;
            else if (g_chrs[i].team != team)
                same = 0;
        }
    }
    return count > 1 && !same;
}

/* does another player have the same place but not the same team(?) */
int sub_657A0(int player, int place, int team)
{
    int i;
    for (i = 0; i < g_numPlayers + dword_7A2958; i++)
        if (player != i && sub_63EA0(i)->place == place && sub_63EA0(i)->team != team)
            return 1;
    return 0;
}

void sub_65810(char *dst, int place, int player, int team, int other)
{
    int set = g_language;
    if (!set && other)
        set = 5;
    if (sub_657A0(player, place, team)) {
        if (place < 4)
            sprintf(dst, "%s=", off_4D2800[set][place]);
        else
            sprintf(dst, "%d%s=", place, off_4D2800[set][4]);
    } else {
        if (place < 4)
            sprintf(dst, "%s", off_4D2800[set][place]);
        else
            sprintf(dst, "%d%s", place, off_4D2800[set][4]);
    }
}

void sub_658D0(GameSetup *setup)
{
    dword_7DE340 = *setup;
    if (setup->stage == 103 || dword_79094C == 103) {
        dword_4C0A2C = 666;
    } else {
        sub_459E0();
        dword_6F1198 = 5;
        gameSetMode(12);
        dword_6B7AA8 = 0;
    }
}

/* start the next recorded or stored game(?), or go back to the menus */
void sub_65C70(void)
{
    GameSetup setup;
    if (dword_7DE30C != 12) {
        sub_6F4B0(0, 0);
        memset(&setup, 0, sizeof(setup));
        if (dword_7DE340.flags & 0x80000000) {
            setup.stage = 101;
            setup.mode = 0;
        } else {
            frontVars.missionStep++;
            sub_65940(&setup);
        }
        sub_658D0(&setup);
        sub_459E0();
        dword_6F1198 = 5;
        gameSetMode(12);
    }
}

void sub_65D20(void)
{
    int i;
    dword_7DE340.flags &= ~0x40000000;
    g_gameFlags &= ~0x40000000;
    sub_C6390(0);
    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].view) {
            sub_125F50(&g_players[i].prop->chr->fx, 0.0f);
            sub_C63F0(g_players[i].view, 0);
            sub_CBCF0(g_players[i].view, 0, g_players[i].prop);
            g_players[i].view->unk2A8 = g_players[i].prop;
        }
    }
    if (g_numPlayers == 2) {
        sub_25A570(0, &g_players[0].view->camera);
        if (g_players[1].view) {
            sub_25A570(1, &g_players[1].view->camera);
            g_players[1].view->flags |= 1;
        }
    }
}

void sub_65E30(void)
{
    char text[100];
    if (dword_4D2880 >= 0) {
        int seconds = dword_4D2880 / dword_4E8CEC;
        unsigned char step = (unsigned char)((dword_4E8CEC - dword_4D2880 % dword_4E8CEC) * 1.2f);
        unsigned char alpha = 180 - step;
        int x = dword_4E8CF0 / 2;
        unsigned char shade;
        sprintf(text, "GAME RESTARTS IN %d...", seconds);
        sub_19D70(1);
        textSetFont(9);
        x = (int)((float)x - textWidth(text) * 0.5f);
        shade = (unsigned char)(127.0f - (step / 72.0f) * 32.0f);
        sub_41E30((float)x, 150.0f, text, ((0x4F4F00 | shade) << 8) | alpha, 0x0F0F0F00 | alpha);
    }
}

/* was a start button pressed by anybody */
int sub_65FE0(void)
{
    int i;
    if (!sub_2D2250()) {
        for (i = 0; i < 4; i++)
            if (padIsPresent(i) && (padGetButtonsRaw(i) & 0x280))
                return 1;
    } else {
        for (i = 0; i < dword_5236C4; i++)
            if ((padGetButtons(i) & 0x200) || (padGetButtons(i) & 0x80) || ((g_gameFlags & 0x200) && (padGetButtons(i) & 0x100)))
                return 1;
    }
    return 0;
}

int sub_66070(int player, int value)
{
    int i, j, count = 0;
    Score *score = sub_69900(player)->best[0];
    for (i = 0; i < 8; i++)
        for (j = 0; j < 6; j++)
            if (score[i * 6 + j].value == value)
                count++;
    return count;
}

/* levels finished at any difficulty */
int sub_66170(int player, int row)
{
    int i, j, count = 0;
    for (i = 0; i < 13; i++) {
        int best = -1;
        for (j = 0; j < 3; j++)
            if (sub_69900(player)->levels[row][j] & (1 << i))
                best = j;
        if (best != -1)
            count++;
    }
    return count;
}

/* levels finished at one difficulty, in either mode */
int sub_66220(int player, int difficulty)
{
    int i, count = 0;
    for (i = 0; i < 13; i++)
        if ((sub_69900(player)->levels[0][difficulty] & (1 << i)) || (sub_69900(player)->levels[1][difficulty] & (1 << i)))
            count++;
    return count;
}

/* percentage of the game that is complete */
float sub_66310(int player)
{
    int i;
    float medals = 0.0f, levels = 0.0f, total, part;
    for (i = 1; i < 5; i++) {
        part = sub_66070(player, i) / 48.0f;
        medals += dword_4D2884[i] * part;
    }
    medals *= 60.0f;
    for (i = 0; i < 3; i++) {
        part = sub_66220(player, i) / 13.0f;
        levels += dword_4D2898[i] * part;
    }
    total = levels * 40.0f + medals;
    if (total < 0.0f)
        total = 0.0f;
    else if (total > 100.0f)
        total = 100.0f;
    return total;
}

/* the place of a player, "=" when it is shared; kind 1: "1st=", 0: the text for a draw */
void sub_656A0(char *dst, int place, int other, int kind)
{
    int set = g_language;
    if (place == 1 && sub_65600()) {
        switch (kind) {
        case 0:
            sprintf(dst, "%s", sub_3D7B0(5819));
            break;
        case 1:
            sprintf(dst, "%s=", off_4D2788[set][1]);
            break;
        case 2:
            sprintf(dst, "%s", off_4D2788[set][1]);
            break;
        default:
            sprintf(dst, "%s", off_4D2788[set][1]);
            break;
        }
    } else {
        if (!g_language && other)
            set = 5;
        if (place >= 0 && place <= 3)
            sprintf(dst, "%s", off_4D2788[set][place]);
        else if (place == 0x80000001)
            sprintf(dst, off_478870);
        else
            sprintf(dst, "%d%s", place, off_4D2788[set][4]);
    }
}

/* the next game of the attract mode or of the story: menu, cut-scene before a level, the level, cut-scene after it */
void sub_65940(GameSetup *setup)
{
    int i, scene;

    setup->unk00 = 1;
    setup->unk01 = 1;
    setup->mode = 0;
    if (frontVars.missionStep == 2) {
        if (g_gameFlags & 0x800000) {
            setup->stage = 101;
        } else if (g_gameFlags & 0x4000000) {
            setup->stage = 102;
        } else if (dword_79094C == 104) {
            setup->stage = 101;
        } else if (dword_79094C == 106) {
            scene = word_4D1AC0[frontVars.mission].endScene;
            if (scene == -1) {
                frontVars.mission++;
                frontVars.missionStep = 0;
            } else {
                sub_1CD590(scene);
                if (sub_35DE70()) {
                    debugNull(word_4D1AC0[frontVars.mission].endScene, 0);
                    frontVars.mission++;
                    if (frontVars.mission < 13)
                        frontVars.missionStep = 0;
                    else
                        frontVars.missionStep = 3;
                } else {
                    setup->unk00 = 1;
                    setup->unk01 = 1;
                    setup->unk02 = 0;
                    U8(setup, 0x9B) = scene;
                    setup->mode = 10;
                    setup->rules = 2;
                    setup->difficulty = 0;
                    setup->flags = 0x20000000;
                    setup->stage = dword_51FC30[(unsigned char)scene].stage;
                    for (i = 0; i < setup->unk00; i++)
                        setup->chr[i] = sub_64DD0(i, setup->stage);
                }
            }
        } else if (sub_64D10() && (dword_7DE45C & 0x8000)) {
            setup->unk00 = dword_5236C4;
            setup->unk01 = dword_5236C4;
            setup->stage = 106;
            setup->mode = 9;
            setup->rules = 3;
            setup->difficulty = frontVars.setup.difficulty;
            setup->flags = 0;
            setup->unk60 = 0;
            setup->unk64 = 0;
            setup->unk68 = 0;
            for (i = 0; i < setup->unk00; i++)
                setup->chr[i] = sub_64DD0(i, setup->stage);
        } else {
            setup->stage = 101;
        }
    }
    if (frontVars.missionStep == 3) {
        if (frontVars.mission < 12) {
            frontVars.missionStep = 0;
            frontVars.mission++;
        } else {
            setup->stage = 56;
            setup->mode = 10;
            setup->rules = 2;
            setup->difficulty = 0;
        }
    }
    if (frontVars.missionStep == 0) {
        if (!sub_35DE70() && (scene = word_4D1AC0[frontVars.mission].introScene) != -1) {
            sub_1CD590(scene);
            setup->unk00 = 1;
            setup->unk01 = 1;
            setup->unk02 = 0;
            U8(setup, 0x9B) = scene;
            setup->mode = 10;
            setup->rules = 2;
            setup->difficulty = 0;
            setup->flags = 0x20000000;
            setup->stage = dword_51FC30[(unsigned char)scene].stage;
            for (i = 0; i < setup->unk00; i++)
                setup->chr[i] = sub_64DD0(i, setup->stage);
        } else {
            scene = word_4D1AC0[frontVars.mission].introScene;
            if (scene != -1)
                sub_1CD590(scene);
            frontVars.missionStep = 1;
        }
    }
    if (frontVars.missionStep == 1) {
        setup->unk00 = dword_5236C4;
        setup->unk01 = dword_5236C4;
        setup->stage = word_4D1AC0[frontVars.mission].id;
        setup->mode = 10;
        setup->rules = 2;
        setup->difficulty = frontVars.difficulty;
        setup->flags = 0x80008;
        setup->unk60 = 0;
        setup->unk64 = 0;
        setup->unk68 = 0;
        for (i = 0; i < setup->unk00; i++)
            setup->chr[i] = sub_64DD0(i, setup->stage);
    }
}

/* time slows down when(?) a player dies, and recovers */
void sub_667F0(void)
{
    if (g_gameFlags & 0x800) {
        dword_6F119C += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_6F119C >= dword_6F1190) {
            g_gameFlags &= ~0x800;
            dword_7DE4A4 = 1.0f;
            if (sub_C6140() && sub_C6140()->unk218 != 27)
                sub_5FED0(0);
        } else {
            float t = dword_6F119C / dword_6F1190;
            dword_7DE4A4 = t * t * 0.8f + 0.2f;
        }
    }
}

void sub_668A0(float seconds)
{
    dword_6F119C = 0.0f;
    dword_6F1190 = seconds;
    if (!(g_gameFlags & 0x800))
        sub_5FED0(1);
    g_gameFlags |= 0x800;
    dword_7DE4A4 = 0.2f;
}

/* the end of a game: what goes into the profiles of the players */
/* NONMATCHING: the best time is compared from memory, the original holds it in a register; 8 of 405 instructions; differential test: INCOMPLETE (at most 16% of the code executed) */
void sub_668F0(void)
{
    int i, j, saved;

    sub_239820();
    if (g_gameFlags & 0x4000000)
        return;
    if (!(g_gameFlags & 0x800000)) {
        if (byte_7DE455 == 10 && dword_79094C == 56)
            return;
        sub_2D2BC0(0x10000);
        if (dword_7DE30C == 8 && byte_7DE455 != 10 && !(g_gameFlags & 0x40) && !(g_gameFlags & 0x8000000))
            sub_23A040();
        if (!(sub_1CD040() & dword_790954 & dword_790958) && sub_64D10() && (dword_7DE45C & 0x8000)) {
            for (i = 0; i < g_numPlayers; i++) {
                if (sub_3568C0(i)) {
                    int many = g_numPlayers > 1;
                    int level = sub_64D60(dword_79094C);
                    int difficulty = byte_7DE457;
                    if (level >= 0 && level < 13) {
                        if (!many) {
                            TimeCheck *times = sub_69980(i, level);
                            float seconds = (1.0f / dword_4E8CEC) * dword_7DE328;
                            float best;
                            if (times->best[difficulty] > seconds)
                                times->best[difficulty] = seconds;
                            else if (times->best[difficulty] < 1.1920929e-7f)
                                times->best[difficulty] = seconds;
                            best = sub_17440(difficulty, times);
                            if (best > seconds || best < 1.1920929e-7f) {
                                sub_173E0(dword_7DE328, difficulty, times);
                                times->changed = 1 << difficulty;
                            }
                        }
                        for (j = 0; j <= difficulty; j++)
                            sub_69900(i)->levels[many][j] |= 1 << level;
                        sub_69900(i)->totals.unk08++;
                    }
                }
            }
        }
        for (i = 0; i < g_numPlayers; i++) {
            if (((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) && sub_3568C0(i) && dword_7DE470 >= 0 && dword_7DE470 < 48) {
                Score *score = sub_69930(i, dword_7DE470);
                if (dword_7DE45C & 0x8000) {
                    int won = sub_231310();
                    sub_65340(i, dword_7DE470, sub_66430());
                    if (won == 1 || won == 2 || won == 3) {
                        ModeGoal *goal = sub_230530(dword_7DE470);
                        if (won == 1 || won == 3) {
                            score->unk04 = sub_22CB50();
                            if (goal->unk02 == 2) {
                                if (dword_4E8CEC != 60)
                                    score->unk04 = (int)(score->unk04 * 960.0f);
                                else
                                    score->unk04 = (int)(score->unk04 * 800.0f);
                            }
                        }
                        if (won == 2 || won == 3) {
                            goal = sub_230570(dword_7DE470);
                            score->unk08 = sub_22CB60();
                            if (goal->unk02 == 2) {
                                if (dword_4E8CEC != 60)
                                    score->unk08 = (int)(score->unk08 * 960.0f);
                                else
                                    score->unk08 = (int)(score->unk08 * 800.0f);
                            }
                            score->unk10 = 1;
                        }
                        if (goal->unk02 == 2)
                            dword_7DE45C |= 0x80000;
                        else
                            dword_7DE45C |= 0x40000;
                        score->flags |= 1;
                        score->value = sub_66430();
                    }
                    score->unk00++;
                }
            }
        }
        for (i = 0; i < g_numPlayers; i++) {
            int chr, skin, n;

            if (g_players[i].controller < 0 || !sub_3568C0(i) || byte_7DE455 == 10 || (g_gameFlags & 0x40) || (g_gameFlags & 0x8000000))
                continue;
            chr = byte_7DE414[i];
            skin = byte_7DE444[i];
            n = sub_2BE600(chr, skin);
            if (n >= 0 && n < 160)
                sub_69900(i)->items[n]++;
            if (!sub_652C0(dword_79094C, chr))
                continue;
            sub_69900(i)->totals.seconds += (1.0f / dword_4E8CEC) * dword_7DE318;
        }
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].controller >= 0 && !(g_gameFlags & 0x4000000) && !(byte_7DE455 == 10 && dword_79094C == 56)) {
                sub_69900(i)->totals.games++;
                sub_238670(&sub_69900(i)->totals, i);
                if (dword_79094C != 100 && (byte_7DE455 == 10 || (g_gameFlags & 0x40)) && !(g_gameFlags & 0x40))
                    sub_69900(i)->totals.unk04++;
            }
        }
    }
    if (byte_7DE455 == 10 && dword_79094C == 56)
        return;
    saved = g_gameFlags & 0x800000;
    if (saved)
        g_gameFlags &= ~0x800000;
    sub_69A60(dword_5236C4);
    if (saved)
        g_gameFlags |= 0x800000;
}

/* tells every player his place */
void sub_66E90(void)
{
    int i;
    for (i = 0; i < g_numPlayers; i++) {
        char text[128];
        Player *player = &g_players[i];
        if (player->controller >= 0) {
            sub_656A0(text, g_chrs[player->num].rank, 1, 0);
            sub_12D350(player->controller, 4, text, 0.0f);
        }
    }
}

/* the game is over: results, saving, music */
void sub_66FC0(void)
{
    SoundRequest request;
    int i;

    sub_63EB0();
    gameSetMode(8);
    sub_668F0();
    for (i = 0; i < sub_1CDAE0(); i++) {
        if (sub_2E4B80(i)) {
            sub_2E6D40(i);
            if (netIsActive())
                sub_2E7010(i);
        }
    }
    dword_6F11B8 = dword_7DE318;
    sub_455D0();
    sub_15BDC0();
    sub_45390(&request);
    request.id = 3434;
    sub_45820(&request);
    if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
        if (dword_7DE45C & 0x8000)
            sub_45A00(2, 0);
        else
            sub_45A00(1, 0);
    } else if (dword_7DE45C & 0x10000) {
        sub_45A00(1, 0);
    } else if (byte_7DE455 != 10 || dword_79094C == 100 || dword_79094C == 56) {
        sub_45A00(2, 0);
    }
}

/* clear the state of a game that is about to start, and take over its settings */
void sub_670C0(void)
{
    unsigned char *setup = (unsigned char *)&byte_7DE400;
    int i;

    dword_4D2878 = 3;
    dword_4D287C = -1;
    dword_6F11A4 = 0;
    dword_7DE318 = 0;
    dword_7497B0 = 0;
    dword_7DE31C = 0;
    gameSetMode(2);
    dword_6F11A8 = 0;
    dword_6F11AC = 0.0f;
    dword_6F11B0 = 0;
    dword_7DE308 = 0;
    dword_7DE324 = 0;
    dword_7DE320 = 0;
    dword_7DE314 = -1;
    dword_7DE310 = -1;
    gameSetPaused(0);
    dword_4D2880 = -1;
    memcpy(&byte_7DE400, &dword_7DE340, sizeof(GameSetup));
    dword_7DE4A4 = 1.0f;
    for (i = 0; i < 4; i++)
        sub_64180(i + 1, 0);
    sub_64090();
    sub_640B0();
    switch (byte_7DE454) {
    case 101:
    case 102:
    case 104:
    case 105:
    case 106:
    case 107:
        byte_7DE400 = 1;
        byte_7DE401 = 1;
        byte_7DE402 = 0;
        byte_7DE455 = 0;
        break;
    }
    switch (byte_7DE455) {
    case 2:
        g_gameFlags |= 1;
        break;
    }
    dword_79094C = byte_7DE454;
    g_numPlayers = byte_7DE400;
    if (dword_79094C != 101 && dword_79094C != 102 && dword_79094C != 100)
        sub_3567F0(byte_7DE401);
    dword_7DE45C = 0;
    memset(byte_7DE478, 0, sizeof(byte_7DE478));
    for (i = 0; i < setup[3]; i++)
        setup[setup[4 + i] + 0x77] = 1;
    dword_7DE488 = 0;
    sub_42510();
}

/* start the game in dword_7DE340, or the recorded one */
void sub_67280(void)
{
    ReplayHeader *replay;

    if (dword_7DE340.flags & 0x800000) {
        sub_69E80(dword_7DE340.unk9F);
        replay = sub_69E60();
        dword_7DE340 = replay->setup;
        dword_7DE340.flags = (dword_7DE340.flags & ~0x60000000) | 0x800000;
        memcpy(&byte_7DE400, &dword_7DE340, sizeof(GameSetup));
        sub_69A60(0);
    } else {
        memcpy(&byte_7DE400, &dword_7DE340, sizeof(GameSetup));
        if (S32(&byte_7DE400, 0x58) & 0x40) {
            replay = sub_69E60();
            replay->setup = FIELD(GameSetup, &byte_7DE400, 0);
            sub_431F0(3, g_numPlayers, 0x31EC0);
        } else {
            sub_431F0(0, 0, 0);
        }
    }
    byte_7DE49A = syncRand() % 3;
    if (sub_1CEB00(byte_7DE454)) {
        g_gameFlags |= 0x20000000;
        byte_7DE49B = 0;
    }
    dword_7DE304 = g_gameFlags & 0x20000000 ? 0 : 2;
    dword_7DE328 = 0;
    dword_7DE314 = -1;
    dword_7DE310 = -1;
    dword_6B7AAC = 0;
    sub_670C0();
    sub_1CD1E0();
}


/* the camera of the level that shows the start of a game, for every player */
void sub_673B0(void)
{
    int i, found = -1;
    for (i = 0; i < dword_733104; i++) {
        if (dword_733100[i].flags & 0x4000) {
            found = i;
            break;
        }
    }
    if (found > -1) {
        unk_4D1A00.unkA8 = dword_733100[found].unkA8;
        unk_4D1A00.unkAC = dword_733100[found].unkAC;
        sub_C6390(1);
        for (i = 0; i < g_numPlayers; i++)
            sub_CB450(g_players[i].view, &unk_4D1A00, 0);
    } else {
        sub_65D20();
    }
}

/* the end of a game; places: show them */
void sub_67450(int places)
{
    if (!netIsClient() || sub_357690()) {
        if (places && byte_7DE455 != 3 && byte_7DE455 != 7) {
            dword_6F11A4 = 1;
            sub_66E90();
        }
        if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
            gameSetMode(8);
            sub_231A20();
        } else {
            sub_66FC0();
        }
    }
}

/* the modes that are decided by points: the end when somebody has enough, and what is said shortly before */
/* NONMATCHING: 4 instructions: the address of a character is made with add for lea (0x67683), and in the last loop the two halves of the number of characters are loaded in the other order (0x678D5);
   differential test: INCOMPLETE with seeds 1, 77 and 5303 (8, 4 and 4 conclusive runs, none different; 30, 39 and 28% of the code executed) */
void sub_674C0(void)
{
    SoundRequest request;
    int best = 0x80000000;
    int i, left;
    char *text;

    if (byte_7DE456 == 19) {
        dword_6F11AC += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_6F11B0) {
            Chr *chr = dword_7DE324->chr;
            if ((chr->flags24 & 8) || sub_174E0(chr, 1) || dword_6F11AC > 45.0f) {
                dword_6F11B0 = 0;
                if (dword_6F11AC < 15.0f) {
                    dword_7DE324 = sub_64240(0);
                    if (dword_7DE324 && dword_7DE324 != dword_7DE308)
                        dword_6F11B0 = 1;
                }
                if (!dword_6F11B0) {
                    for (i = g_numPlayers; i < g_numPlayers + dword_7A2958; i++) {
                        chr = &g_chrs[i];
                        if (sub_D6C90(chr->type48) && !(chr->flags24 & 8) && !sub_174E0(chr, 0x10003))
                            sub_17570(chr, 0x10000);
                    }
                    dword_6F11AC = 0.0f;
                }
            }
        } else if (dword_6F11AC > 15.0f) {
            dword_6F11B0 = 1;
            for (i = g_numPlayers; i < g_numPlayers + dword_7A2958; i++) {
                Chr *chr = &g_chrs[i];
                if (sub_D6C90(chr->type48)) {
                    if (!sub_174E0(chr, 0x10000)) {
                        dword_6F11B0 = 0;
                        break;
                    }
                }
            }
            if (dword_6F11B0) {
                dword_7DE308 = sub_64350(0);
                if (!dword_7DE308) {
                    dword_6F11B0 = 0;
                } else {
                    dword_7DE324 = sub_64240(dword_7DE308->chr);
                    if (!dword_7DE324)
                        dword_6F11B0 = 0;
                    else
                        dword_6F11AC = 0.0f;
                }
            }
        }
    }
    if (!(dword_7DE45C & 0x4000) && !dword_7DE474 && !(g_gameFlags & 0x800000)) {
        for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
            Chr *chr;

            if (!sub_3568C0(i))
                continue;
            chr = &g_chrs[i];
            if (sub_640C0(chr) > 0) {
                char *before = g_language == 4 ? "\xA1" : "";
                char *after = g_language == 1 ? " " : "";
                text = strFormat("%s\n%s%s%s!", sub_3D7B0(3734), before, (char *)g_chrs[i].name, after);
                for (i = 0; i < sub_1CDAE0(); i++)
                    sub_12D350(i, 3, text, 0.0f);
                dword_7DE45C |= 0x4000;
                sub_164A30(3);
                break;
            }
        }
    }
    if (dword_7DE464 > 0) {
        char done[16];
        memset(done, 0, sizeof(done));
        for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
            int score = -1;
            if (!netIsActive() || (unk_777240[i].flags & 2)) {
                if (g_gameFlags & 1) {
                    int team = g_chrs[i].team;
                    if (!done[team]) {
                        done[team] = 1;
                        score = sub_64160(team);
                    }
                } else if (netIsHost()) {
                    score = sub_641C0(i);
                } else {
                    score = g_chrs[i].time;
                }
                if (score > best)
                    best = score;
                if (score >= dword_7DE464) {
                    sub_67450(1);
                    break;
                }
            }
        }
    }
    if (dword_7DE474) {
        int count = 0;
        for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
            if (sub_3568C0(i) && g_chrs[i].score > 0) {
                g_chrs[i].unkA64 = dword_7DE318;
                count++;
            }
        }
        if (count <= 1)
            sub_67450(1);
    }
    if (byte_7DE456 == 13 && dword_7DE318 % dword_4E8CEC == 0) {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];
            if (chr) {
                chr->prop->health += 0.05f;
                chr->prop->health = chr->prop->health > chr->prop->maxHealth ? chr->prop->maxHealth : chr->prop->health;
            }
        }
    }
    if (byte_7DE456 == 9 && dword_7DE30C == 7) {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];
            if (chr && chr->prop->health > 0.0f) {
                chr->unkA88 -= ((1.0f / flt_7DE48C) / (dword_4E8CEC * 20.0f)) * dword_4E7944;
                if (chr->unkA88 <= 0.0f) {
                    sub_BD090(chr->prop);
                    chr->unkA88 = 1.0f;
                }
            }
        }
    }
    if (byte_7DE456 == 10)
        return;
    if (best == 0x80000000 || best >= dword_7DE464)
        return;
    left = dword_7DE464 - best;
    if (left > 3)
        dword_7DE45C &= ~0x800;
    if (left > 2)
        dword_7DE45C &= ~0x1000;
    if (left > 1)
        dword_7DE45C &= ~0x2000;
    text = 0;
    if (left == 3) {
        if (!(dword_7DE45C & 0x800)) {
            sub_45390(&request);
            request.id = 3402;
            sub_45820(&request);
            sub_164A30(2);
            dword_7DE45C |= 0x800;
            text = sub_3D7B0(5874);
        }
    } else if (left == 2) {
        if (!(dword_7DE45C & 0x1000)) {
            sub_45390(&request);
            request.id = 3401;
            sub_45820(&request);
            sub_164A30(1);
            dword_7DE45C |= 0x1000;
            text = sub_3D7B0(5875);
        }
    } else if (left == 1) {
        if (!(dword_7DE45C & 0x2000)) {
            dword_7DE45C |= 0x2000;
            sub_164A30(0);
        }
    }
    if (text) {
        for (i = 0; i < sub_1CDAE0(); i++)
            sub_12D350(i, 3, text, 0.0f);
    }
}

/* the mode in which one player has something the others want: tells everybody when it changes hands, and counts his time */
void sub_67CD0(void)
{
    int i, holder = -1;
    for (i = 0; i < dword_74C37C; i++) {
        if (dword_7A3580[i] && dword_7A3580[i]->unk080) {
            holder = dword_7A3580[i]->index;
            break;
        }
    }
    if (holder != dword_7DE3E0) {
        char *text;
        dword_7DE3E0 = holder;
        if (holder < 0)
            return;
        text = strFormat("%s %s", (char *)g_chrs[dword_7DE3E0].name, sub_3D7B0(5876));
        if (dword_7DE3E0 < g_numPlayers && g_players[dword_7DE3E0].controller >= 0)
            sub_12D350(g_players[dword_7DE3E0].controller, 3, sub_3D7B0(5877), 0.0f);
        for (i = 0; i < sub_1CDAE0(); i++)
            if (i != g_players[dword_7DE3E0].controller)
                sub_CF4D0((int *)&g_players[sub_356800(i)], text);
    }
    if (dword_7DE3E0 >= 0) {
        g_chrs[dword_7DE3E0].unkA64 += dword_4E7944;
        if (dword_7DE3E0 < g_numPlayers && g_players[dword_7DE3E0].controller >= 0)
            sub_12E3B0(g_players[dword_7DE3E0].controller, dword_4E8CEC * 4 + 64);
    }
}

/* has a team the points it needs */
void sub_67E60(void)
{
    int i;
    if (dword_7DE468) {
        for (i = 0; i < 2; i++) {
            if (sub_64160(i + 1) == dword_7DE468) {
                sub_67450(1);
                break;
            }
        }
    }
}

/* the mode with one player who is faster the longer it lasts (bits in dword_7A2BC8); ends when one of the others is left */
void sub_67F00(void)
{
    int i, last = -1, others = 0;

    dword_7DE4A0 = -1;
    dword_7A36C0 += dword_4E794C / dword_4E8CEC;
    for (i = 0; i < dword_74C37C; i++) {
        if (dword_7A3580[i]) {
            if (!(dword_7A2BC8 & (1 << dword_7A3580[i]->index))) {
                others++;
            } else {
                last = i;
                dword_7DE4A0 = last;
            }
        }
    }
    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (chr) {
            if (!(dword_7A2BC8 & (1 << chr->index))) {
                if (byte_7DE456 == 12)
                    chr->unkA64 = dword_7DE318;
                if (!(chr->fx.flags & 0x1000)) {
                    float speed = sub_350CF0(chr->type48);
                    chr->unkB14 = speed;
                    chr->unkAD0 = speed;
                    chr->unkB2C = speed * 360.0f / (dword_4E8CEC * 4.712389f);
                    if (chr->index < g_numPlayers)
                        sub_CF370(&g_players[chr->index], speed);
                }
            } else {
                if (!(chr->fx.flags & 0x1000)) {
                    float speed;
                    float factor = (float)dword_7DE318 / (dword_4E8CEC * 120) * 0.2f + 1.0f;
                    if (factor > 1.25f)
                        factor = 1.25f;
                    speed = sub_350CF0(chr->type48) * factor;
                    chr->unkB14 = speed;
                    chr->unkAD0 = speed;
                    chr->unkB2C = speed * 360.0f / (dword_4E8CEC * 4.712389f);
                    if (chr->index < g_numPlayers)
                        sub_CF370(&g_players[chr->index], sub_350CF0(chr->type48) * 1.1f);
                }
            }
        }
    }
    if (byte_7DE456 == 11 && dword_7A3580[dword_7DE4A0])
        dword_7A3580[dword_7DE4A0]->unkA64 -= dword_4E7944;
    if (others <= 1 && byte_7DE456 == 12 && dword_7DE4A0 >= 0 && !(g_gameFlags & 0x8000000) && dword_7DE318 > dword_4E8CEC * 5)
        sub_67450(0);
}

/* every tick of a game: the time that is left, and the rules of the mode */
void sub_681C0(void)
{
    SoundRequest request;
    int i;

    if (byte_7DE455 != 10 || (g_gameFlags & 0x40)) {
        int loaded = 0;
        if (netIsActive() && netIsClient())
            loaded = 1;
        if (byte_7DE455 != 10)
            sub_64810(loaded);
        if (dword_79094C == 52)
            sub_225C70();
        if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
            for (i = 0; i < g_numPlayers; i++) {
                dword_7B0C7C = &g_players[i];
                if (dword_7B0C7C->controller > -1) {
                    sub_231760();
                    sub_231A20();
                    if (dword_7DE45C & 0x18000)
                        return;
                }
            }
        }
        if (dword_7DE460 > 0) {
            char *text = 0;
            int seconds = dword_7DE460 / dword_4E8CEC;
            if (seconds < 60 && !(dword_7DE45C & 1)) {
                sub_45390(&request);
                request.id = 3401;
                sub_45820(&request);
                text = sub_3D7B0(3732);
                dword_7DE45C |= 1;
            } else {
                for (i = 9; i >= 0; i--) {
                    if (seconds < i + 1 && !(dword_7DE45C & (2 << i))) {
                        sub_45390(&request);
                        request.id = 3402;
                        sub_45820(&request);
                        if (i + 1 == 10)
                            text = sub_3D7B0(3733);
                        else
                            text = 0;
                        dword_7DE45C |= 2 << i;
                        break;
                    }
                }
            }
            if (text) {
                for (i = 0; i < sub_1CDAE0(); i++)
                    sub_12D350(i, 3, text, 0.0f);
            }
            if (dword_7DE30C != 5)
                dword_7DE460 -= dword_4E7944;
            if (dword_7DE460 <= 0) {
                sub_45390(&request);
                request.id = 3400;
                sub_45820(&request);
                for (i = 0; i < sub_1CDAE0(); i++)
                    sub_12D350(i, 4, sub_227C30(5879), 0.0f);
                sub_67450(0);
                sub_164A30(8);
            }
        }
    }
    if ((g_gameFlags & 0x10000000) && !(g_gameFlags & 0x60000000) && dword_7DE340.unk60 > 0 && !dword_6D60E8) {
        dword_7DE460 -= dword_4E7944;
        if (dword_7DE460 <= 0) {
            sub_45390(&request);
            request.id = 3400;
            sub_45820(&request);
            for (i = 0; i < sub_1CDAE0(); i++)
                sub_12D350(i, 4, sub_3D7B0(5880), 0.0f);
            dword_7DE45C |= 0x10000;
            sub_67450(0);
        }
    }
    switch (byte_7DE455) {
    case 10:
        sub_61F30();
        break;
    case 9:
        sub_674C0();
        break;
    case 1:
        sub_67CD0();
        break;
    case 2:
        sub_67E60();
        break;
    case 7:
        sub_654E0();
        break;
    case 5:
        sub_67F00();
        break;
    case 6:
        sub_65590();
        break;
    }
    sub_2382A0();
    sub_228870();
}

/* the level is loaded */
void sub_68610(void)
{
    if (dword_7DE30C == 3)
        return;
    if (dword_79094C <= 100) {
        if (g_gameFlags & 0x20000000) {
            sub_667B0();
            gameSetMode(7);
        } else {
            gameSetMode(4);
        }
    } else {
        gameSetMode(1);
    }
    switch (byte_7DE455) {
    case 1:
        dword_7DE3E0 = -1;
        break;
    }
    dword_6F1194 = 0;
    if (dword_79094C <= 100)
        sub_227B50();
    if (!(g_gameFlags & 0x20000000) && dword_79094C <= 100 && dword_6B7AAC)
        sub_25F010();
    debugNull();
    if (dword_79094C <= 100 && !(g_gameFlags & 0x20000000) && (byte_7DE455 == 10 || (g_gameFlags & 0x40)) && !dword_6B7AAC) {
        g_gameFlags |= 0x40000000;
        sub_673B0();
    }
    sub_45FD0();
    debugNull();
}

void sub_68720(void)
{
    g_chrs[0].prop->flags |= 1;
    sub_C6390(0);
    gameSetMode(4);
    sub_68610();
    sub_69620(0)->unk02 &= ~1;
    if (!dword_6F11A0)
        sub_69620(0)->unk02 |= 1;
    dword_4D1934 = 1;
}

/* the view before a game of one player(?): two buttons change a setting, start begins */
void sub_687A0(void)
{
    Prop *prop = g_chrs[0].prop;
    sub_C6390(1);
    sub_CB450(g_players[0].view, &unk_4D2908, 0);
    g_players[0].view->room = 1;
    prop->flags &= ~1;
    dword_4D1934 = 0;
    if ((padGetButtons(0) & 8) || (padGetButtons(0) & 4))
        dword_6F11A0 = 1 - dword_6F11A0;
    if (padGetButtons(0) & 0x80)
        sub_68720();
    padConsumeAll(0);
}

void sub_98DB0(int), sub_3526D0(void), sub_2F2D30(void);
void sub_2EB030(void), sub_2F43D0(int player), sub_212490(void), sub_359E70(int kind);
void sub_2EB1F0(void);
int sub_357BD0(void), sub_358E40(void), sub_352BB0(void), sub_2EDD90(void), sub_164B60(void);
int sub_2E4C10(int player);

static __inline Prop *propOfChr(Chr *chr) { return chr ? chr->prop : 0; }
/* one tick of the match, by its stage */
void sub_68830(void)
{
    int i;
    dword_7DE300 += (1.0f / dword_4E8CEC) * dword_4E7948;
    switch (dword_7DE30C) {
    case 1:
        if (dword_79094C == 104 || dword_79094C == 105) {
            sub_65470();
            return;
        }
        if ((g_gameFlags & 0x20000000) && sub_65FE0())
            sub_98DB0(0);
        dword_7DE318 += dword_4E7944;
        dword_7DE31C = dword_7DE318;
        return;
    case 3:
        sub_687A0();
        dword_7DE318 += dword_4E7944;
        dword_7DE31C = dword_7DE318;
        return;
    case 4:
        if (!sub_2E68C0(0) && netIsActive()) {
            for (i = 0; i < g_numPlayers; i++) {
                if (g_players[i].controller == 0 && g_players[i].view)
                    sub_55D90(&g_players[i].view->camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
                else if (g_players[i].view)
                    g_players[i].view->flags &= ~1;
            }
            sub_2E68E0(0);
            sub_2EC250();
        }
        if (byte_7DE455 == 10 || byte_7DE455 == 4) {
            sub_667B0();
            if ((g_gameFlags & 0x40) && sub_22DEC0()) {
                gameSetMode(5);
                dword_6F11BC = 1;
            } else {
                gameSetMode(7);
            }
            return;
        }
        for (i = 0; i < dword_74C37C; i++) {
            Chr *chr = &g_chrs[i];
            if (chr && chr->prop)
                chr->prop->flags &= ~0x61;
        }
        {
            int ready = sub_357BD0();
            if (!netIsActive() || (ready && dword_7DE300 > 5.0f) || (sub_358E40() && dword_7DE300 > 2.0f)) {
                if (netIsActive()) {
                    if (sub_352BB0()) {
                        for (i = 0; i < 16; i++) {
                            if (unk_777240[i].client && (dword_774180[unk_777240[i].client->index].flags & 0x10)) {
                                Prop *prop = propOfChr(&g_chrs[i]);
                                if (prop) {
                                    prop->flags |= 0x61;
                                    prop->life = -1;
                                }
                            }
                        }
                        sub_359AA0(dword_774028);
                        sub_3526D0();
                    }
                    gameSetMode(6);
                    return;
                }
                for (i = 0; i < dword_74C37C; i++) {
                    Chr *chr = &g_chrs[i];
                    if (chr && chr->prop)
                        chr->prop->flags |= 0x61;
                }
                sub_C6390(0);
                for (i = 0; i < g_numPlayers; i++) {
                    int controller = g_players[i].controller;
                    if (controller >= 0 && g_players[i].view) {
                        sub_125F50(&g_players[i].prop->chr->fx, 0.0f);
                        sub_C63F0(g_players[i].view, 0);
                        sub_CBCF0(g_players[i].view, 0, g_players[i].prop);
                        g_players[i].view->unk2A8 = g_players[i].prop;
                        sub_25A570(controller, &g_players[i].view->camera);
                        if (controller)
                            g_players[i].view->flags |= 1;
                    }
                }
                if ((g_gameFlags & 0x40) && !sub_22DEC0())
                    gameSetMode(7);
                else
                    gameSetMode(5);
            }
            if (!(g_gameFlags & 0x40) || sub_22DEC0())
                dword_6F11BC = 1;
        }
        return;
    case 6: {
        int team = 0, ready;
        if (g_gameFlags & 1) {
            if (sub_2EDD90())
                team = dword_774028->players[0]->team;
        } else {
            team = -1;
        }
        if (team != 0 || (dword_774180[dword_774028->index].flags & 0x10)) {
            dword_774028->flags |= 0x10;
            ready = 1;
            for (i = 0; i < dword_74C37C; i++) {
                Chr *chr = &g_chrs[i];
                if (chr) {
                    Prop *prop = chr->prop;
                    if (team > 0 && prop && prop->player && prop->player->controller >= 0) {
                        prop->flags |= 0x61;
                        chr->team = unk_777240[chr->index].team;
                        byte_7DE424[chr->index] = chr->team;
                    }
                }
            }
            sub_C6390(0);
            for (i = 0; i < g_numPlayers; i++) {
                int controller = g_players[i].controller;
                NetPlayer *net;
                if (netIsHost() && (unk_777240[i].flags & 2))
                    sub_D0CE0(&g_players[i], "d:/build/game/game/game.c", 3247);
                if (controller >= 0 && g_players[i].view) {
                    sub_125F50(&g_players[i].prop->chr->fx, 0.0f);
                    sub_C63F0(g_players[i].view, 0);
                    sub_CBCF0(g_players[i].view, 0, g_players[i].prop);
                    g_players[i].view->unk2A8 = g_players[i].prop;
                    sub_25A570(controller, &g_players[i].view->camera);
                    g_players[i].view->flags |= 1;
                    if (g_players[i].unk1504 == 0x7FFFFFFF) {
                        dword_76B1A4 = 15;
                        dword_76B1A8 = 0;
                        sub_35DB10(&g_players[i]);
                        ready = 0;
                    }
                    net = &unk_777240[i];
                    net->flags |= 2;
                }
            }
            if (ready) {
                for (i = 0; i < g_numPlayers; i++)
                    sub_D50E0(&g_players[i], 1);
                gameSetMode(5);
            }
        }
        break;
    }
    case 5: {
        char text[12];
        int waiting = 0;
        for (i = 0; i < sub_1CDAE0(); i++) {
            if (sub_2E68C0(i)) {
                waiting = 1;
                break;
            }
        }
        if (!waiting || netIsActive()) {
            if (dword_4D287C == -1)
                dword_4D287C = dword_4E8CEC;
            if (sub_358E40() && dword_4D2878 >= 0)
                dword_4D2878 = 0;
            padConsume(0, ~0x200);
            padConsume(1, ~0x200);
            padConsume(2, ~0x200);
            padConsume(3, ~0x200);
            dword_4D287C = (int)(dword_4D287C + dword_4E7948);
            if (dword_4D287C > dword_4E8CEC) {
                if (dword_4D2878 == 0)
                    sprintf(text, sub_3D7B0(953));
                else
                    sprintf(text, "%d", dword_4D2878);
                for (i = 0; i < sub_1CDAE0(); i++) {
                    if ((g_gameFlags & 0x40) && dword_7DE470 == 19)
                        sub_12D350(i, 13, text, 0.0f);
                    else
                        sub_12D350(i, 5, text, 0.0f);
                }
                sub_164A30(7 - dword_4D2878);
                dword_4D2878--;
                dword_4D287C = 0;
            }
            if (dword_4D2878 == -1) {
                dword_4D287C = dword_4E8CEC;
                dword_6F11BC = 0;
                dword_4D2878 = 3;
                sub_667B0();
                gameSetMode(7);
                sub_2F2D30();
                for (i = g_numPlayers; i < dword_74C37C; i++)
                    if (dword_7A3580[i])
                        dword_7A3580[i]->flags2C &= ~4;
                dword_6F1194 = 1;
            }
        }
        dword_7DE318 += dword_4E7944;
        dword_7DE31C = dword_7DE318;
        sub_681C0();
        return;
    }
    case 7:
        if (g_gameFlags & 0x20000000) {
            if (sub_65FE0())
                sub_98DB0(0);
            dword_7DE318 += dword_4E7944;
            dword_7DE31C = dword_7DE318;
            padConsumeAll(0);
            padConsumeAll(1);
        } else if (g_gameFlags & 0x40000000) {
            sub_65FE0();
            padConsumeAll(0);
            padConsumeAll(1);
            dword_7DE318 += dword_4E7944;
            dword_7DE31C = dword_7DE318;
            sub_681C0();
        } else if (!gameIsPaused()) {
            dword_7DE318 += dword_4E7944;
            dword_7DE31C = dword_7DE318;
            sub_667F0();
            sub_681C0();
            if (dword_6F1194 && !sub_164B60()) {
                if (!netIsActive() && byte_7DE455 == 3) {
                    int player;
                    for (player = 0; player < g_numPlayers; player++)
                        if (g_players[player].controller >= 0)
                            sub_2321C0(&g_players[player]);
                }
                dword_6F1194 = 0;
            }
        }
        if (netIsHost() && netIsActive() && onlineIsLive())
            sub_344E0();
        return;
    case 8:
        dword_7DE318 += dword_4E7944;
        if (netIsActive())
            netIsClient();
        if (dword_7DE300 > sub_65270() && (!netIsActive() || (netIsActive() && sub_357690()) || dword_7DE300 > 3.0f)) {
            if (sub_65250() || (byte_7DE455 == 10 && g_numPlayers > 1))
                sub_55D80(&g_players[sub_356800(0)].view->camera);
            sub_56050(0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
            if (sub_64D10() && (dword_7DE45C & 0x8000)) {
                sub_2EB030();
            } else {
                for (i = 0; i < sub_1CDAE0(); i++)
                    if (sub_2E4C10(i))
                        sub_2F43D0(i);
            }
        }
        if (dword_79094C == 17)
            sub_212490();
        if (dword_4D2880 >= 0 && --dword_4D2880 == 0) {
            dword_4D2880 = -1;
            if (netIsHost()) {
                sub_359E70(1);
                sub_2EB1F0();
            }
        }
        if (netIsHost() && netIsActive() && onlineIsLive())
            sub_344E0();
        return;
    case 9:
        if (dword_7DE300 > sub_2E44A0()) {
            gameSetMode(11);
            sub_1553E0(60, 405, 392, 15);
        }
        return;
    case 10:
        if (dword_7DE300 > 0.5f)
            gameSetMode(11);
        return;
    case 11:
        if (!dword_6B7AA8) {
            GameSetup setup;
            memset(&setup, 0, sizeof(setup));
            frontVars.missionStep = 2;
            sub_65940(&setup);
            sub_658D0(&setup);
        }
        sub_459E0();
        dword_6F1198 = 5;
        gameSetMode(12);
        return;
    case 12:
        for (i = 0; i < g_numPlayers; i++)
            padConsumeAll(i);
        if (dword_6F1198 > 0 && --dword_6F1198 == 0)
            dword_4C0A2C = 666;
        return;
    default:
        return;
    }
    dword_7DE318 += dword_4E7944;
    dword_7DE31C = dword_7DE318;
    sub_681C0();
}
