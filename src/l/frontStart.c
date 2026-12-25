/* the start of the menus: values at the first start, texts of the lists of sets, and the screen that each kind of game goes back to */
#include <stdio.h>
#include <string.h>
#include "front.h"
#include "frontvars.h"
#include "actors.h"
#include "draw.h"
#include "editor.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "menu.h"
#include "modes.h"
#include "net.h"
#include "profile.h"
#include "sound.h"
#include "system.h"
#include "text.h"
#include "texture.h"
#include "setup.h"
#include "blocks.h"
#include "menulook.h"
#include "loading.h"
#include "nearby.h"
#include "rules.h"
#include "uicalls.h"
#include "matchvars.h"
#include "mapcalls.h"
#include "menucalls.h"
#include "netcalls.h"

extern int dword_5236BC, dword_5236C0;
extern int dword_7613D4, dword_7613E0, dword_761400;
extern volatile int dword_7613D8;
extern float dword_75FB4C;
extern char  dword_75FEA8[6][64];               /* names of the player's own sets */
extern int   dword_789E80[122];                 /* the screen the front end starts with: shorter than a Menu, other variables follow */
extern PropLight dword_7B6930;
extern MenuDef off_523840[1], off_4E92C4[1], off_523940[1], off_523910[1], off_4E97E4[1], off_4E9944[1], off_4E98B4[1], off_4E9574[1], off_4E99C4[1], off_4E99D4[1];
extern Prop *dword_75FCBC, *dword_7613EC;
extern MenuDef off_5238E0[1], off_5238A0[1], off_523850[1], off_524588[1], off_524578[1];
extern MenuDef off_5238F0[1], off_523900[1];

void debugNull(), sub_64E50(void), sub_191BA0(Menu *menu), sub_1957C0(void);
void sub_2FE200(void), sub_1979F0(void), sub_2DB420(int a), sub_81470(void), sub_3AAC0(int a);
void sub_2D9650(void);
int padGetMapping(int player);
int sub_3533E0(void), sub_2CB1E0(void), sub_2CB550(void);
void *sub_2D28F0(void);
void  padSetMapping(int player, int mapping);

/* a line of the main menu was chosen */
void sub_2D0A60(Menu *menu)
{
    playSound(3358);
    dword_761400 = menu->item;
    switch (dword_761400) {
    case 0:
        sub_79B70(dword_7613E4, off_5238E0);
        break;
    case 1:
        sub_79B70(dword_7613E4, off_5238A0);
        break;
    case 2:
        if (sub_32030()) {
            sub_79B70(dword_7613E4, off_523850);
        } else {
            frontVars.kind = 7;
            sub_79B70(dword_7613E4, off_523840);
        }
        break;
    case 3:
        frontVars.kind = 13;
        sub_1957C0();
        if (*(int *)g_mapData == 0xC77667)
            sub_79B70(dword_7613E4, off_524588);
        else
            sub_79B70(dword_7613E4, off_4E92C4);
        break;
    case 4:
        sub_79B70(dword_7613E4, off_523830);
        break;
    case 5:
        sub_79B70(dword_7613E4, off_523940);
        break;
    case 6:
        sub_79B70(dword_7613E4, off_523910);
        break;
    case 7:
        sub_79B70(dword_7613E4, off_524578);
        break;
    }
}

/* a width of the design as wide as it is on this screen */
static __inline float pixels(float x)
{
    return dword_4C0460 * x;
}

/* a field of the form: red while it is filled in wrongly */
void sub_2D1040(Menu *menu, MenuItem *item, Rect *rect)
{
    int bad = dword_7899C0.bad & (1 << item->id);

    sub_1EFB0((int)(rect->x1 - pixels(250.0f)), (int)(rect->y0 + 2.0f), (int)(rect->x1 - pixels(10.0f)), (int)(rect->y1 - 2.0f), 0x283C6440);
    sub_40A40(dword_7899C0.text[item->id], pixels(250.0f) - pixels(10.0f) - pixels(10.0f), 0, 1);
    if (bad) {
        sub_41E30(rect->x1 - ((dword_4C0460 * 10.0f) + dword_4C0460 * 5.0f) - textWidth(dword_7899C0.text[item->id]), rect->y0, dword_7899C0.text[item->id],
                  colourScaleAlpha(0x7F323264, menu->alpha), colourScaleAlpha(0x140A0A64, menu->alpha));
    } else {
        sub_41DC0(rect->x1 - ((dword_4C0460 * 10.0f) + dword_4C0460 * 5.0f) - textWidth(dword_7899C0.text[item->id]), rect->y0, dword_7899C0.text[item->id],
                  ((unsigned int)(menu->alpha * 100.0f) & 0xFF) | 0x64646400);
    }
    textSetScale(1.0f, 1.0f, 1.0f);
}

/* the number of players was chosen: those without a profile get an empty one */
void sub_2D2260(Menu *menu)
{
    int i;

    playSound(3358);
    frontVars.titleState = -1;
    dword_5236C4 = menu->item;
    sub_3567F0(dword_5236C4);
    dword_7613E0 = 1;
    frontVars.profile = 0;
    i = padUpdateMapping();
    while (i) {
        i--;
        if (padGetButtons(i) & 0x80)
            goto found;
    }
    i--;
found:
    padSetMapping(0, padGetMapping(i));
    for (i = 0; i < dword_5236C4; i++) {
        if (!sub_696D0(i)) {
            char *name = strFormat("%s %d", sub_3D7B0(924), i + 1);

            sub_69D90(i, name, 0);
        }
    }
    sub_69A60(1);
    sub_191BA0(dword_7613E4);
}

/* everything that the menus keep, as it is when the game starts; and which challenge opens which */
void sub_2D2520(void)
{
    int i, k;

    dword_5236C4 = 1;
    sub_70C30(dword_789E80, 0);
    memset(&frontVars, 0, sizeof(frontVars));
    frontVars.back = 0;
    frontVars.kind = 0;
    frontVars.mission = 0;
    frontVars.challenge = 0;
    frontVars.challengeSet = 0;
    frontVars.unk2C = 0;
    frontVars.setup.stage = dword_4D2388[0].id;
    frontVars.missionStep = 1;
    dword_7613D0 = 0;
    dword_7613D4 = 0;
    dword_5236B4 = 1;
    dword_5236B8 = 1;
    dword_5236BC = 11;
    dword_5236C0 = 16;
    dword_7613D8 = 0;
    dword_7613DC = 0;
    for (i = 0; i < 10; i++) {
        dword_75FD90[i].team = 0;
        dword_75FD90[i].unk08 = 0;
        dword_75FD90[i].on = 0;
    }
    frontVars.unkD8 = 0.0f;
    frontVars.profile = 0;
    frontVars.unk140 = 0;
    debugNull();
    for (i = 0; i < 16; i++) {
        ChallengeSet *set = sub_22E070(i);

        for (k = 0; k < set->count; k++) {
            ModeDef *def = gameModeGetDef(set->ids[k]);

            memset(&def->cond, 0, sizeof(def->cond));
            if (k == 0) {
                def->cond.type = 1;
            } else {
                def->cond.type = 5;
                def->cond.index = set->ids[k - 1];
                def->cond.difficulty = -1;
            }
        }
    }
}

/* loads what the menus need */
void sub_2D2710(void)
{
    int i;

    if (gameFlag20() && (g_gameFlags & 0x200000)) {
        dword_6D7C5C = 1;
        sub_64E50();
        dword_6D7C5C = 0;
    }
    sub_81220();
    for (i = 0; i < 25; i++)
        sub_A5E40(unk_521888[i].model);
    sub_A5E40(67);
    sub_A5E40(901);
    sub_32A500();
}

/* the texts of the lists of weapon and character sets */
void sub_2D2780(void)
{
    int i;

    if (byte_7DE455 == 10)
        return;
    for (i = 0; i < 6; i++) {
        if (i == 5)
            sprintf(dword_75FEA8[i], "%s %s", sub_3D7B0(1060), sub_3D7B0(875));
        else
            sprintf(dword_75FEA8[i], "%s %d", sub_3D7B0(1060), i + 1);
    }
    dword_75FC08[0] = (int)sub_3D7B0(861);
    dword_75FC08[1] = (int)sub_3D7B0(1062);
    for (i = 0; i < 10; i++)
        dword_75FC08[i + 2] = (int)sub_3D7B0(word_53EBCC[i]);
    for (i = 0; i < 6; i++)
        dword_75FC08[i + 12] = (int)dword_75FEA8[i];
    dword_75FD48[0] = (int)sub_3D7B0(1062);
    for (i = 0; i < 9; i++)
        dword_75FD48[i + 1] = (int)sub_3D7B0(unk_518BF8[i + 13].id);
    for (i = 0; i < 6; i++)
        dword_75FD48[i + 10] = (int)dword_75FEA8[i];
}

/* the menus begin: after a game with the screen that led to it */
void sub_2D6E10(void)
{
    void *screen = 0;

    dword_7BA16C = 1;
    dword_75FCBC = 0;
    sub_3567F0(dword_5236C4);
    sub_70DB0(0);
    sub_74F70();
    if (dword_79094C == 101) {
        sub_2D2780();
        if (!g_mapData)
            sub_2FE200();
        sub_32A860();
        if (onlineIsLive() && frontVars.back != 8)
            memset(g_mapData, 0, 0x7FE0);
    }
    sub_2D9650();
    sub_1979F0();
    sub_2DB420(0);
    dword_7613EC = 0;
    dword_761404 = 1;
    menuStyleSelect(0);
    dword_7613E4 = sub_79D20(0, (int)dword_789E80, 0);
    debugNull();
    sub_81470();
    textSetFont(21);
    *(short *)&frontVars.changed = 0;
    dword_760048 = 0;
    if (dword_79094C != 102)
        dword_75FB4C = 0.0f;
    blockInitPool(0, 4, 0xB4000);
    memset(dword_78A140, 0, 4 * sizeof(dword_78A140[0]));
    memset(&dword_7B6930, 0, sizeof(dword_7B6930));
    dword_7B6930.yaw[0] = 0.43931f;
    dword_7B6930.yaw[1] = 2.988966f;
    dword_7B6930.yaw[2] = 0.0f;
    dword_7B6930.pitch[0] = 3.697669f;
    dword_7B6930.pitch[1] = 4.181758f;
    dword_7B6930.pitch[2] = 0.0f;
    dword_7B6930.strength[0] = 2.0f;
    dword_7B6930.strength[1] = 2.0f;
    dword_7B6930.strength[2] = 2.0f;
    dword_7B6930.ambient.x = 0.15f;
    dword_7B6930.ambient.y = 0.2f;
    dword_7B6930.ambient.z = 0.25f;
    dword_7894FC = 0;
    dword_7B6930.colour[0].x = 1.0f;
    dword_7B6930.colour[0].y = 1.0f;
    dword_7B6930.colour[0].z = 0.7f;
    dword_7B6930.colour[1].x = 0.0f;
    dword_7B6930.colour[1].y = 0.4f;
    dword_7B6930.colour[1].z = 1.0f;
    switch (frontVars.back) {
    case 0:
    case 1:
        sub_2D74F0();
        break;
    case 7:
        if (onlineIsLive())
            sub_3AAC0(0);
    case 6:
        if (sub_2CB1E0() || sub_2CB550())
            screen = off_5238F0;
        else
            screen = sub_2D6490();
        break;
    case 5:
    case 10:
    case 14:
    case 16:
        if (onlineIsLive()) {
            screen = sub_2D28F0();
            if (!screen) {
                if (frontVars.back == 16)
                    frontVars.kind = 7;
                screen = off_4E97E4;
            }
        } else {
            screen = sub_2D6490();
        }
        break;
    case 12:
        screen = sub_2D28F0();
        if (!screen) {
            if (sub_35970()) {
                sub_35920();
                screen = off_4E9944;
            } else if (sub_3591C0()) {
                screen = off_4E98B4;
            } else if (!netIsActive()) {
                screen = off_4E9824;
            }
        }
        break;
    case 11:
    case 13:
        if (sub_3533E0())
            screen = off_4E92C4;
        else if (!netIsActive())
            screen = off_4E9574;
        else if (netIsHost())
            screen = off_4E99C4;
        else
            screen = off_4E99D4;
        break;
    case 17:
        screen = off_4E92C4;
        break;
    case 9:
        dword_78CC00.unk00 = *(int *)sub_32A5B0(g_mapData, 0xC77668);
        screen = sub_2D6490();
        break;
    case 8:
        if (onlineIsLive()) {
            screen = sub_2D28F0();
            if (!screen)
                screen = off_4E9824;
            frontVars.kind = 12;
        } else {
            screen = sub_2D6490();
        }
        break;
    case 2:
        screen = off_524598;
        break;
    case 3:
    case 4:
        if (dword_79094C == 106)
            screen = sub_2CB550() ? off_523900 : off_5236DC;
        else
            screen = sub_2CB550() ? off_5238F0 : off_5238E0;
        break;
    case 15:
        screen = sub_2D6490();
        break;
    }
    if (screen && !sub_193BB0(dword_7613E4, screen))
        sub_79B70(dword_7613E4, screen);
    frontVars.waveTime = 0.0f;
    frontVars.idle = dword_4E8CEC * 45;
    sub_C6390(8);
}
