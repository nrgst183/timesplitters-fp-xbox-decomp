/* 0x3C920-0x3D2F8: switches of the command line; each gets the text behind its name and returns 1 */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "system.h"
#include "game.h"
#include "modes.h"
#include "profile.h"
#include "chrcalls.h"
#include "rules.h"
#include "matchvars.h"
#include "menucalls.h"

extern int dword_6B7A88, dword_6B7A90;

int  sub_6F450(char *p);
void debugNull();

int sub_3C920(char *arg)
{
    dword_7EB300.stage = atoi(arg);
    return 1;
}

int sub_3C940(char *arg)
{
    dword_7EB300.flags |= 0x20000000;
    dword_7EB300.cutscene = sub_6F450(arg);
    return 1;
}

int sub_3C970(char *arg)
{
    char n = atoi(arg);
    dword_7EB300.unk00 = n;
    dword_7EB300.unk01 = n;
    return 1;
}

int sub_3C990(char *arg)
{
    dword_7EB300.unk02 = atoi(arg);
    return 1;
}

/* the kind of game, or the challenge that belongs to the stage */
int sub_3C9B0(char *arg)
{
    if (strcmp(arg, "story") == 0) {
        dword_7EB300.mode = 10;
    } else if (strcmp(arg, "deathmatch") == 0 || strcmp(arg, "dm") == 0) {
        dword_7EB300.mode = 9;
    } else if (strcmp(arg, "ctf") == 0 || strcmp(arg, "ctb") == 0) {
        dword_7EB300.mode = 2;
    } else if (strcmp(arg, "flametag") == 0) {
        dword_7EB300.mode = 5;
    } else if (strcmp(arg, "virus") == 0) {
        dword_7EB300.mode = 5;
        dword_7EB300.rules = 12;
    } else if (strcmp(arg, "bagtag") == 0) {
        dword_7EB300.mode = 1;
    } else if (strcmp(arg, "assault") == 0) {
        dword_7EB300.mode = 3;
    } else if (strcmp(arg, "zones") == 0) {
        dword_7EB300.mode = 6;
    } else if (strcmp(arg, "escort") == 0) {
        dword_7EB300.mode = 7;
    } else if (strcmp(arg, "vampire") == 0) {
        dword_7EB300.mode = 9;
        dword_7EB300.rules = 9;
        dword_7EB300.unk8C = 1.0f;
    } else if (strcmp(arg, "thief") == 0) {
        dword_7EB300.mode = 9;
        dword_7EB300.rules = 10;
    } else if (strcmp(arg, "shrink") == 0) {
        dword_7EB300.mode = 9;
        dword_7EB300.rules = 8;
    } else if (strcmp(arg, "ogre") == 0 || strcmp(arg, "gladiator") == 0) {
        dword_7EB300.mode = 9;
        dword_7EB300.rules = 18;
    } else if (strcmp(arg, "monkeyassistant") == 0) {
        dword_7EB300.mode = 9;
        dword_7EB300.rules = 19;
    } else if (strcmp(arg, "elimination") == 0) {
        dword_7EB300.mode = 9;
        dword_7EB300.rules = 7;
        dword_7EB300.unk64 = 0;
        dword_7EB300.unk74 = 10;
    } else if (strcmp(arg, "challenge") == 0) {
        int teams[17];
        int stage = dword_7EB300.stage;
        int id, i;
        ModeDef *def;

        switch (stage) {
        case 63: stage = 64; break;
        case 64: stage = 63; break;
        case 69: stage = 71; break;
        case 70: stage = 69; break;
        case 71: stage = 70; break;
        }
        id = stage - 60;
        def = gameModeGetDef(id);
        dword_7EB300.flags = 0;
        dword_7EB300.unk01 = dword_7EB300.unk00;
        dword_7EB300.challenge = id;
        dword_7EB300.rules = def->kind;
        dword_7EB300.mode = dword_4D1F78[dword_7EB300.rules].mode;
        dword_7EB300.difficulty = def->difficulty;
        dword_7EB300.flags = def->gameFlags | 0x40;
        dword_7EB300.unk60 = dword_4E8CEC * def->seconds;
        dword_7EB300.unk68 = def->unk94;
        dword_7EB300.unk64 = def->unk98;
        dword_7EB300.unk74 = def->unk9C;
        dword_7EB300.unk8C = 1.0f;
        if (def->kind == 2) {
            if (def->items[0].id >= 0) {
                dword_7EB300.chr[0] = def->items[0].id;
                dword_7EB300.unk44[0] = def->items[0].unk08[1];
            } else {
                dword_7EB300.chr[0] = sub_64DD0(0, dword_7EB300.stage);
            }
            return 1;
        }
        dword_7EB300.flags |= sub_2D2BE0(dword_7EB300.mode, dword_7EB300.rules) | 0x80000;
        memset(teams, 0, sizeof(teams));
        for (i = 0; i < 11; i++) {
            if (def->items[i].id < 0)
                break;
            dword_7EB300.chr[i] = def->items[i].id;
            dword_7EB300.unk44[i] = def->items[i].unk08[1];
            dword_7EB300.team[i] = def->items[i].unk08[0];
            dword_7EB300.unk34[i] = sub_1B5630(dword_7EB300.chr[i]);
            if (def->gameFlags & 1)
                teams[def->items[i].unk08[0]] = 1;
        }
        dword_7EB300.unk02 = i - 1;
        dword_7EB300.numUnk04 = 0;
        if (def->gameFlags & 1) {
            for (i = 1; i < 17; i++) {
                if (teams[i])
                    dword_7EB300.unk04[dword_7EB300.numUnk04++] = i;
            }
        }
    }
    return 1;
}

/* how hard the game is */
int sub_3CEE0(char *arg)
{
    if (strcmp(arg, "easy") == 0) {
        dword_7EB300.difficulty = 0;
        return 1;
    }
    if (strcmp(arg, "normal") == 0) {
        dword_7EB300.difficulty = 1;
        return 1;
    }
    if (strcmp(arg, "hard") == 0) {
        dword_7EB300.difficulty = 2;
        return 1;
    }
    return 1;
}

/* the characters of the players, numbers with a space between them */
int sub_3CF50(char *arg)
{
    int i = 0, n = -1;

    sscanf(arg, "%d", &n);
    while (arg) {
        if (n == -1 || i >= dword_7EB300.unk00)
            break;
        dword_7EB300.chr[i++] = n;
        arg = strchr(arg, ' ');
        if (!arg)
            break;
        arg++;
        sscanf(arg, "%d", &n);
    }
    return 1;
}

/* those of the others */
int sub_3CFD0(char *arg)
{
    int i = dword_7EB300.unk00, n = -1;

    sscanf(arg, "%d", &n);
    while (arg) {
        if (n == -1 || i >= dword_7EB300.unk02 + dword_7EB300.unk00)
            break;
        dword_7EB300.chr[i++] = n;
        arg = strchr(arg, ' ');
        if (!arg)
            break;
        arg++;
        sscanf(arg, "%d", &n);
    }
    return 1;
}

/* the team of each, from 0; only five are noted here, sixteen are read below */
int sub_3D060(char *arg)
{
    int i = 0, n = -1;
    int teams[5];

    sscanf(arg, "%d", &n);
    memset(teams, 0, sizeof(teams));
    dword_7EB300.flags |= 1;
    dword_7EB300.numUnk04 = 0;
    while (arg) {
        if (n == -1)
            break;
        dword_7EB300.team[i] = n + 1;
        teams[n] = 1;
        i++;
        arg = strchr(arg, ' ');
        if (!arg)
            break;
        arg++;
        sscanf(arg, "%d", &n);
    }
    for (i = 0; i < 16; i++) {
        if (teams[i])
            dword_7EB300.unk04[dword_7EB300.numUnk04++] = i + 1;
    }
    if (dword_7EB300.numUnk04)
        dword_7EB300.flags |= 1;
    return 1;
}

int sub_3D140(char *arg)
{
    dword_6B7A88 = atoi(arg);
    if (dword_6B7A88 < 1)
        debugNull(-1);
    return 1;
}

/* in seconds */
int sub_3D170(char *arg)
{
    int n = atoi(arg);
    dword_7EB300.unk60 = dword_4E8CEC * n;
    return 1;
}

int sub_3D1A0(char *arg)
{
    dword_7EB300.unk74 = atoi(arg);
    return 1;
}

int sub_3D1C0(char *arg)
{
    dword_7EB300.unk68 = atoi(arg);
    return 1;
}

int sub_3D1E0(char *arg)
{
    dword_7EB300.unk64 = atoi(arg);
    return 1;
}

int sub_3D200(char *arg)
{
    dword_7EB300.flags |= 0x800000;
    dword_7EB300.unk9F = atoi(arg);
    dword_7EB300.difficulty = 1;
    return 1;
}

/* the names of the players */
int sub_3D230(char *arg)
{
    char name[32];
    int i = 0;

    sscanf(arg, "%s", name);
    while (arg) {
        if (i >= dword_7EB300.unk00)
            break;
        sub_69D90(i++, name, 0);
        arg = strchr(arg, ' ');
        if (!arg)
            break;
        arg++;
        sscanf(arg, "%s", name);
    }
    sub_69A60(1);
    return 1;
}

int sub_3D2E0(char *arg)
{
    dword_6B7A90 = atoi(arg);
    return 1;
}
