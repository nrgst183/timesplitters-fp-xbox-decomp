/* calls the setup, update and draw functions of every system in order,
   depending on the kind of level; levels 101-107 are menus and special modes */
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "menu.h"
#include "effects.h"
#include "level.h"
#include "texture.h"
#include "sound.h"
#include "system.h"
#include "maths.h"
#include "text.h"
#include "panels.h"
#include "uicalls.h"
#include "net.h"
#include "loading.h"
#include "nearby.h"
#include "rules.h"
#include "soundcalls.h"
#include "matchvars.h"
#include "animcalls.h"
#include "chrcalls.h"
#include "drawcalls.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "worldcalls.h"
#include "propcalls.h"


extern int   dword_4FCE6C, dword_75AF10;        /* last result of sub_1CEB00 */


void sub_5FC90(int);
void dbInit(int);
int sub_24A150(void);
void sub_1F6660(int, int);
void sub_6EE00(void), sub_352680(void), pakResetCache(void), sub_18340(void), sub_17680(void);
void sub_165490(void), levelTimerReset(void), sub_8DBB0(void), sub_A5AF0(void), sub_46210(void);
void sub_464A0(void), sub_2573E0(void), sub_46B80(void), sub_DB520(void), sub_164960(void);
void sub_1CB240(void), sub_1252B0(void);
void sub_8C8C0(void), sub_C6150(void), sub_55F50(void), sub_45970(void), sub_165840(void);
void igcsReset(void), sub_349560(void), sub_3535C0(void), pakOpenLevel(void), sub_158080(void);
void sub_187D40(void), sub_62FF0(void), sub_17730(void), texInit(void);
void sub_11C9F0(void), poolAllocAll(void), popupReset(void), sub_8DBF0(void), sub_A5C00(void);
void sub_C61D0(void), sub_56040(void), sub_45930(void), sub_165390(void), sub_16C430(void);
void sub_379680(void), sub_126240(void), sub_D6960(void), sub_15E7C0(void), sub_351950(void);
void sub_36CDB0(void), sub_2FE420(void), sub_389B0(void), sub_18200(void);
void sub_175D0(void), sub_2D2710(void), sub_2FE230(void), sub_70400(void), sub_1271D0(void);
void sub_11D3F0(void), cloudsLoad(void), sub_119960(void), sub_AC8A0(void), sub_CF230(void);
void sub_85920(void), sub_9A140(void), sub_1B60F0(void), sub_158BC0(void), sub_351210(void);
void sub_2E6560(void), sub_148310(void), sub_97FB0(void), sub_6C920(void);
void sub_5FC60(void), chrsClear(void), sub_276120(void), statsClear(void);
void sub_404E0(void), sub_3796A0(void), sub_A9090(void);
void sub_127210(void), sub_11B310(void), sparksReset(void);
void sub_9DD60(void), sub_148400(void), sub_1B61F0(void), puffFreeAll(void);
void slotsClear(void), sub_FD840(void);
void sub_B75E0(void), sub_1121E0(void), sub_98DD0(void), sub_2498C0(void);
void sub_188870(void), sub_81470(void);
void sub_405B0(void), sub_56EC0(void), sub_11D3C0(void), sub_D3B00(void), sub_17790(void);
void sub_FECA0(void), fxInit(void), sub_188900(void), sub_346240(void), sub_347B80(void);
void sub_3DB80(void), sub_2D6E10(void), sub_459B0(void), sub_8BC10(void), sub_E8EB0(void);
int  sub_70360(void);
void sub_302A60(void), sub_341630(void), sub_1280D0(void), sub_98E40(void);
void weatherInit(void), sub_126AA0(void), puffInit(void), statsAlloc(void), sub_A92A0(void);
void roomLightsInit(void), sub_9DEB0(void), sub_450E0(void), pickupsInit(void), sub_148660(void);
void sub_112310(void), sub_1B6250(void), sub_2F4300(void), sub_36C740(void), sub_24A180(void);
void sub_2287E0(void), actionsAlloc(void), sub_158BA0(void), sub_D1C80(void);
void sub_2D2B90(void), blockShutdown(void), sub_2FE430(void), fxFreeAll(void), slotsFree(void);
void pathReset(void), sub_45160(void), roomLightsShutdown(void), sub_86240(void), sub_2F4370(void);
void trackedShutdown(void), weatherShutdown(void), sub_352750(void), sub_11CB20(void);
void sub_158D90(void), flagsShutdown(void), pickupsFree(void), chrsFree(void), sub_9E5C0(void);
void sub_3495D0(void), sub_F8B00(void), sub_177D0(void), sub_45640(void), sub_227B30(void);
void sub_233FB0(void), pakCloseFiles(void), heapShutdown(void), sub_3DF70(void), sub_89B90(void);
void sub_1CE6A0(void), sub_2E4CB0(void), sub_D5EB0(void);
void sub_D1F80(void), sub_F7690(void), sub_14B090(void);
int  sub_A0D90(void);
void sub_34B700(void), sub_A4CE0(void), sub_13BE10(void), sub_C9CE0(void), sub_FED20(void);
void sub_14FF20(void), sub_6EEA0(void);
void emptyViewStart(int), sub_10A760(void), sub_1154E0(void), sub_116410(void), sub_11B4A0(void);
void sub_11BBC0(void), weatherDraw(void), sub_11CB30(void), sub_126560(void), sparksTick(void), sub_126DE0(void);
void sub_127500(void), flagsDraw(void), sub_13A110(void), sub_14CC40(void), sub_14D1F0(void), sub_153C00(int save);
void levelTimerUpdate(void), sub_158C80(void), sub_15BB50(void), sub_15E830(void), sub_164E00(void), sub_1651C0(void);
void sub_165540(void), sub_17810(void), sub_185EB0(void), sub_187580(void), sub_189AA0(void), sub_1B8C40(void);
void sub_1B9120(void), sub_1D1310(void), sub_1D1960(void), sub_1DA990(void), sub_1ECB00(void), sub_1FB170(void);
void sub_24A1A0(void), sub_259930(void), sub_28D710(void), sub_292650(void), sub_29CCB0(void), sub_29CE00(void);
void sub_2D2930(void), sub_2D2AE0(void), sub_2E6980(int player), sub_2E6AD0(int player), sub_2E6E90(void);
void sub_2FB4C0(void), sub_306460(void), sub_3111F0(void), sub_341650(void), sub_341690(void), sub_344400(void);
void sub_3456D0(void), sub_346200(void), sub_347CC0(void), sub_3492D0(void), sub_3493D0(void);
void sub_36B610(void), sub_3F050(void), sub_44AC0(void), sub_458B0(void), sub_459F0(void), sub_46350(void), sub_46610(void);
void sub_68830(void), sub_6F150(void), sub_70410(void), sub_70720(void), popupTickAll(void);
void sub_897D0(void), bgTick(void), sub_99990(void), sub_99EE0(void);
void sub_9FF10(void), sub_A0130(void), sub_A1EA0(void), sub_A7670(void), sub_A7870(void), sub_BED40(void);
void sub_C9C20(void), sub_DB810(void), sub_DC7B0(void), sub_DC960(void), sub_DC9E0(void), sub_F6D50(void), sub_F7B10(void);
void sub_F89E0(void), sub_F8A30(void), sub_FE000(void), sub_FE990(void), sub_FECB0(void);
int sub_11CE80(void), sub_1B90F0(void), sub_2E4BC0(int player);
int sub_2E4C80(int player), sub_3443F0(void), sub_3567C0(void), sub_42F90(void);
/* the many calls of sub_389B0 were different empty functions that the linker folded into one */
void emptyMode104(void);

void sub_1CDAF0(void)
{
    sub_6EE00();
    sub_352680();
    pakResetCache();
    sub_18340();
    sub_17680();
    sub_165490();
    levelTimerReset();
    sub_8DBB0();
    sub_A5AF0();
    sub_46210();
    sub_464A0();
    sub_2573E0();
    sub_46B80();
    sub_DB520();
    sub_164960();
    sub_164BF0();
    sub_1CB240();
    sub_182E40();
    sub_1252B0();
    sub_36CD30();
    sub_8C8C0();
    sub_C6150();
    sub_55F50();
    sub_45970();
    sub_165840();
    igcsReset();
    sub_349560();
}

void sub_1CDB80(void)
{
    sub_3535C0();
    pakOpenLevel();
    sub_6EE00();
    sub_158080();
    sub_187D40();
    sub_5A120();
    sub_5FC90(0);
    sub_62FF0();
    sub_17730();
    texInit();
    sub_11C9F0();
    sub_46210();
    sub_464A0();
    sub_2573E0();
    sub_46B80();
    sub_DB520();
    sub_164960();
    sub_1CB240();
    poolAllocAll();
    popupReset();
    sub_165490();
    sub_8DBF0();
    sub_A5C00();
    sub_C61D0();
    sub_56040();
    sub_45930();
    sub_165390();
    sub_16C430();
    sub_379680();
    sub_126240();
    sub_D6960();
    sub_15E7C0();
    sub_351950();
    sub_8C8C0();
    igcsReset();
    sub_36CDB0();
    if (dword_79094C == 100)
        sub_2FE420();
}

void sub_1CDC50(void)
{
    sub_389B0();
    sub_81220();
    sub_18200();
    sub_389B0();
    switch (dword_79094C) {
    case 101:
        sub_389B0();
        sub_175D0();
        sub_2D2710();
        sub_97FB0();
        break;
    case 102:
        sub_2FE230();
        sub_389B0();
        sub_97FB0();
        break;
    case 103:
        sub_70400();
        sub_97FB0();
        break;
    case 104:
        emptyMode104();
        sub_97FB0();
        break;
    case 106:
    case 107:
        sub_81220();
        sub_97FB0();
        break;
    default:
        sub_389B0();
        sub_1271D0();
        sub_11D3F0();
        sub_389B0();
        cloudsLoad();
        sub_119960();
        sub_389B0();
        sub_AC8A0();
        sub_175D0();
        sub_CF230();
        sub_85920();
        sub_9A140();
        sub_1B60F0();
        sub_389B0();
        sub_158BC0();
        sub_351210();
        sub_2E6560();
        sub_389B0();
        sub_22CD30();
        sub_148310();
        sub_97FB0();
        break;
    case 105:
        sub_97FB0();
        break;
    }
    sub_6C920();
}

void sub_1CDD60(void)
{
    dbInit(3);
    sub_5FC60();
    chrsClear();
    sub_15E4F0();
    sub_276120();
    sub_351950();
    statsClear();
    sub_404E0();
    sub_FEEA0();
    sub_3796A0();
    sub_11D240();
    sub_389B0();
    sub_A9090();
    sub_127210();
    sub_89700();
    sub_11B310();
    sparksReset();
    sub_115D00();
    sub_9DD60();
    sub_BEE60();
    sub_148400();
    sub_1B61F0();
    puffFreeAll();
    sub_E8D00();
    slotsClear();
    sub_D2FD0();
    sub_FD840();
    sub_2E65E0();
    sub_459D0();
    sub_B75E0();
    sub_1121E0();
    sub_98DD0();
    if (sub_24A150())
        sub_2498C0();
    sub_228180();
    sub_235630();
    sub_CEDE0();
    sub_188870();
}

void sub_1CDE30(void)
{
    PlayerView *view;

    sub_81470();
    if (dword_79094C == 103)
        sub_405B0();
    sub_56EC0();
    switch (dword_79094C) {
    case 101:
        sub_389B0();
        sub_3E820(1);
        sub_11D3C0();
        sub_D3B00();
        sub_17790();
        sub_FECA0();
        fxInit();
        sub_188900();
        sub_346240();
        sub_347B80();
        sub_3DB80();
        sub_2D6E10();
        sub_459B0();
        sub_8BC10();
        sub_E8EB0();
        break;
    case 102:
        sub_389B0();
        sub_3E820(3);
        sub_D3B00();
        sub_3DB80();
        sub_459B0();
        sub_E8EB0();
        fxInit();
        sub_188900();
        sub_302A60();
        break;
    case 103:
        sub_3E820(1);
        sub_D3B00();
        sub_459B0();
        sub_70360();
        sub_3DB80();
        break;
    case 104:
        sub_3E820(3);
        sub_D3B00();
        sub_3DB80();
        sub_341630();
        sub_459B0();
        break;
    case 105:
        sub_3E820(3);
        sub_D3B00();
        sub_30280("attract1", 1);
        break;
    case 106:
    case 107:
        sub_3E820(1);
        sub_D3B00();
        sub_3DB80();
        sub_2D6E10();
        break;
    default:
        if (!dword_7DE304) {
            sub_3E820(2);
            view = sub_CCA10(0);
            sub_C63F0(view, 16);
            dword_7B0CC0 = view;
            sub_55E40(&view->camera, dword_4D1920 + 8355841.0f, 0.0f - (dword_4D1920 + 8355841.0f), 256.0f);
            sub_55D90(&view->camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
            sub_5A120();
            sub_5FC90(1);
            sub_11D3C0();
            sub_17790();
            sub_459B0();
            fxInit();
            sub_346240();
            sub_347B80();
            sub_1280D0();
            sub_8BC10();
            sub_98E40();
            sub_115D00();
            weatherInit();
            sub_126AA0();
            puffInit();
            sub_E8EB0();
            sub_B75E0();
            sub_FECA0();
            sub_188900();
            sub_3DB80();
        } else {
            sub_3E820(3);
            sub_5FC90(0);
            statsAlloc();
            fxInit();
            sub_349560();
            sub_346240();
            sub_347B80();
            sub_11D3C0();
            sub_17790();
            puffInit();
            sub_A92A0();
            sub_1280D0();
            sub_8BC10();
            weatherInit();
            sub_126AA0();
            roomLightsInit();
            sub_9DEB0();
            sub_450E0();
            sub_389B0();
            pickupsInit();
            sub_148660();
            sub_112310();
            sub_1B6250();
            sub_E8EB0();
            slotsClear();
            sub_D3B00();
            sub_3DB80();
            sub_FECA0();
            sub_2F4300();
            sub_459B0();
            sub_B75E0();
            sub_98E40();
            sub_36C740();
            if (sub_24A150())
                sub_24A180();
            sub_2287E0();
            actionsAlloc();
            sub_CEDE0();
            sub_188900();
            sub_341630();
            sub_158BA0();
        }
        break;
    }
    sub_389B0();
}

void sub_1CE180(void)
{
    switch (dword_79094C) {
    case 101:
        sub_459E0();
        sub_D1C80();
        sub_2D2B90();
        blockShutdown();
        break;
    case 102:
        sub_459E0();
        sub_D1C80();
        sub_2FE430();
        fxFreeAll();
        break;
    case 103:
        sub_459E0();
        sub_D1C80();
        break;
    case 105:
        sub_D1C80();
        break;
    case 104:
        sub_459E0();
        sub_D1C80();
        sub_389B0();
        break;
    case 106:
    case 107:
        sub_D1C80();
        sub_2D2B90();
        break;
    default:
        blockShutdown();
        sub_459E0();
        slotsFree();
        sub_389B0();
        sub_D1C80();
        sub_389B0();
        sub_389B0();
        sub_389B0();
        sub_389B0();
        pathReset();
        sub_45160();
        roomLightsShutdown();
        sub_86240();
        sub_2F4370();
        trackedShutdown();
        weatherShutdown();
        sub_389B0();
        if (!dword_6B7AA8)
            sub_352750();
        break;
    }
    sub_61E60();
    sub_11CB20();
    sub_158D90();
    sub_389B0();
    flagsShutdown();
    pickupsFree();
    chrsFree();
    sub_9E5C0();
    sub_389B0();
    sub_3495D0();
    fxFreeAll();
    sub_F8B00();
    sub_389B0();
    sub_177D0();
    sub_45640();
    sub_389B0();
    sub_227B30();
    sub_233FB0();
    sub_389B0();
    pakCloseFiles();
    heapShutdown();
    sub_3DF70();
}

/* the updates that run once in every frame of the game, before those of the players */
void sub_1CE2E0(void)
{
    sub_153C00(dword_4E7944);
    sub_FE000();
    sub_3F050();
    sub_C7950();
    sub_68830();
    switch (dword_79094C) {
    case 101:
        sub_A0130();
        sub_A7670();
        sub_2D2930();
        sub_46350();
        sub_46610();
        break;
    case 102:
        sub_A0130();
        sub_A7670();
        sub_2FB4C0();
        sub_46350();
        break;
    case 103:
    case 105:
        break;
    case 104:
        sub_A0130();
        sub_A7670();
        break;
    case 106:
    case 107:
        sub_2D2930();
        break;
    default:
        sub_116410();
        if (g_gameFlags & 0x20000000) {
            sub_347CD0();
            sub_9E4B0();
            sub_897D0();
            sub_A0130();
            sub_A7670();
            sub_99990();
            sub_DC7B0();
        } else {
            sub_347CD0();
            sub_9E4B0();
            sub_11CB30();
            sub_897D0();
            sub_1D1960();
            sub_C9C20();
            sub_187580();
            sub_46350();
            sub_46610();
            sub_164E00();
            sub_1651C0();
            sub_A0130();
            sub_158C80();
            sub_A7670();
            sub_15E830();
            sub_DC7B0();
            sub_1154E0();
            sub_F6D50();
            sub_3493D0();
            sub_F7B10();
            sub_259930();
            sub_389B0();
            if (g_gameFlags & 0x200)
                sub_99EE0();
        }
        break;
    }
}

/* and those behind them */
void sub_1CE420(void)
{
    popupTickAll();
    switch (dword_79094C) {
    case 101:
        sub_55D80(&dword_7B0CC0->camera);
        sub_389B0();
        sub_A7870();
        sub_458B0();
        sub_459F0();
        sub_56F30();
        sub_389B0();
        levelTimerUpdate();
        sub_10A760();
        break;
    case 103:
        sub_55D80(&dword_7B0CC0->camera);
        sub_458B0();
        sub_459F0();
        sub_70410();
        break;
    case 102:
        sub_55D80(&dword_7B0CC0->camera);
        sub_306460();
        sub_CCAB0();
        sub_389B0();
        sub_A7870();
        sub_458B0();
        sub_459F0();
        sub_56F30();
        sub_389B0();
        levelTimerUpdate();
        sub_10A760();
        break;
    case 104:
        sub_55D80(&dword_7B0CC0->camera);
        sub_341650();
        sub_389B0();
        sub_A7870();
        sub_458B0();
        sub_459F0();
        break;
    case 105:
        sub_CCAB0();
        break;
    case 106:
    case 107:
        sub_55D80(&dword_7B0CC0->camera);
        break;
    default:
        sub_55D80(&dword_7B0CC0->camera);
        bgTick();
        if (g_gameFlags & 0x20000000) {
            sub_DC960();
            sub_127500();
            sub_10A760();
            sub_11BBC0();
            sub_389B0();
            sub_A7870();
            sub_458B0();
            sub_F7B10();
            sub_459F0();
            sub_165540();
            levelTimerUpdate();
        } else {
            sub_127500();
            sub_10A760();
            sub_BED40();
            sub_11BBC0();
            sparksTick();
            sub_389B0();
            sub_A7870();
            sub_1B8C40();
            sub_15BB50();
            sub_DC960();
            sub_389B0();
            sub_3456D0();
            sub_458B0();
            sub_459F0();
            sub_165540();
            levelTimerUpdate();
            sub_389B0();
            sub_9DA10();
            sub_44AC0();
            sub_2E6E90();
            if (byte_7DE455 == 10 && dword_79094C == 56)
                sub_341650();
            if (byte_7DE455 != 10) {
                int loaded = 0;

                if (netIsActive() && netIsClient())
                    loaded = 1;
                sub_64810(loaded);
            }
        }
        break;
    }
}

void sub_1CE650(void)
{
    sub_55D80(&dword_7B0CC0->camera);
    switch (dword_79094C) {
    case 101:
    case 103:
    case 104:
    case 106:
    case 107:
        sub_CCAB0();
        break;
    case 102:
    case 105:
        break;
    default:
        sub_CCAB0();
        sub_89B90();
        break;
    }
}

/* the pause menu of the player being processed: opened with START, or by a pad that is missing */
void sub_1CE6A0(void)
{
    int online, i;

    if (sub_190520() && sub_42F90())
        online = 1;
    else
        online = 0;
    if (g_gameFlags & 0x200)
        return;
    if (byte_7DE455 == 10 && dword_79094C == 56) {
        if (padGetButtons(dword_7B0C7C->num))
            sub_65470();
        return;
    }
    if ((dword_7DE30C == 7 || dword_7DE30C == 5) && !(g_gameFlags & 0x60000000) && !dword_6D60A8) {
        if (online && !sub_2E4BC0(dword_7B0C7C->controller) ||
            (padGetButtons(dword_7B0C7C->num) & 0x200) && !sub_2E4B80(dword_7B0C7C->controller)) {
            if (dword_7B0C7C->prop->health > 0.0f || byte_7DE455 != 10) {
                if (online) {
                    if (!netIsActive()) {
                        for (i = 0; i < sub_3567C0(); i++)
                            sub_2E6D40(i);
                        sub_2E6AD0(-1);
                    }
                } else {
                    sub_2E6AD0(dword_7B0C7C->controller);
                }
                padConsume(dword_7B0C7C->num, 0x200);
            }
        } else if ((padGetButtons(dword_7B0C7C->num) & 0x100) && !sub_CB0F0() && !sub_2E4B80(dword_7B0C7C->controller)) {
            sub_2E6980(dword_7B0C7C->controller);
            padConsume(dword_7B0C7C->num, 0x100);
        }
    }
}

void sub_1CE850(void)
{
    if (dword_7B0C7C->controller >= 0) {
        sub_55D80(&dword_7B0CC0->camera);
        switch (dword_79094C) {
        case 101:
            sub_CCAB0();
            break;
        case 102:
            break;
        case 103:
            sub_CCAB0();
            break;
        case 104:
            sub_CCAB0();
            break;
        case 105:
            break;
        case 106:
            sub_CCAB0();
            break;
        case 107:
            sub_CCAB0();
            break;
        default:
            sub_1CE6A0();
            sub_2F2FF0();
            sub_2E4CB0();
            sub_389B0();
            sub_D5EB0();
            sub_D1F80();
            sub_A0D90();
            sub_CCAB0();
            sub_1C4400();
            sub_F7690();
            if (dword_7B0CC0 && (dword_7B0CC0->flags & 2))
                sub_14B090();
            if (dword_7B0C7C->view)
                sub_89B90();
            break;
        }
    } else {
        switch (dword_79094C) {
        case 101:
        case 102:
        case 103:
        case 104:
        case 106:
        case 107:
            break;
        default:
            if (dword_7B0C7C->flags & 0x2000)
                padConsumeAll(dword_7B0C7C->num);
            sub_D5EB0();
            sub_A0D90();
            sub_1C4400();
            break;
        }
    }
}

void sub_1CE960(void)
{
    if (sub_64CE0()) {
        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
        sub_389B0();
        sub_34B700();
        sub_A4CE0();
        sub_13BE10();
        sub_C9CE0();
    }
}

void sub_1CE9A0(void)
{
    if (dword_79094C <= 100)
        sub_FED20();
    if (dword_79094C <= 100) {
        if (!(g_gameFlags & 0x20000000) && (dword_7B0CC0->flags & 2))
            sub_14FF20();
        if (dword_79094C <= 100 && (g_gameFlags & 0x200))
            sub_6EEA0();
    }
}

/* per-level calls of 0x1F6660 while arg is 0: always in level 11, in parts of the cutscene in levels 33 and 34;
   level 17 calls an empty function */
void sub_1CE9F0(int arg)
{
    Clock *pos;
    int frame;

    switch (dword_79094C) {
    case 33:
        pos = sub_98DA0();
        if (pos && !arg) {
            frame = pos->frame;
            if ((frame >= 331 && frame <= 420) || (frame >= 681 && frame <= 2120)) {
                sub_1F6660(0, 0);
                sub_1F6660(2, 0);
                sub_1F6660(1, 0);
            }
        }
        break;
    case 34:
        pos = sub_98DA0();
        if (pos && !arg) {
            frame = pos->frame;
            if ((frame >= 0 && frame <= 421) || (frame >= 926 && frame <= 1045)
                || (frame >= 1124 && frame <= 1320) || (frame >= 1753 && frame <= 1803)
                || (frame >= 2527 && frame <= 2709)) {
                sub_1F6660(0, 0);
                sub_1F6660(2, 0);
                sub_1F6660(1, 0);
            }
        }
        break;
    case 11:
        if (!arg) {
            sub_1F6660(0, 0);
            sub_1F6660(2, 0);
            sub_1F6660(1, 0);
        }
        break;
    case 17:
        sub_389B0();
        break;
    }
}

/* is this level a cutscene? the last answer is remembered */
int sub_1CEB00(int level)
{
    if (level == dword_4FCE6C)
        goto done;
    dword_4FCE6C = level;
    switch (level) {
    case 8:
    case 16:
    case 19:
    case 23:
    case 24:
    case 30:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 40:
    case 41:
    case 43:
    case 44:
    case 45:
    case 47:
    case 57:
    case 82:
        dword_75AF10 = 1;
        break;
    default:
        dword_75AF10 = 0;
        break;
    }
done:
    return dword_75AF10;
}

int sub_1CEBA0(void)
{
    return dword_79094C == 101 || dword_79094C == 102;
}

/* draw everything that one view shows */
void sub_1CEBC0(void)
{
    int old = sub_23270(0);

    if (!dword_7B0CC0->num)
        sub_81480();
    switch (dword_79094C) {
    case 101:
        sub_55D80(&dword_7B0CC0->camera);
        sub_56080();
        emptyViewStart(1);
        sub_2D2AE0();
        sub_F8ED0(10, 1);
        break;
    case 103:
        sub_70720();
        break;
    case 102:
        sub_55D80(&dword_7B0CC0->camera);
        sub_56080();
        emptyViewStart(1);
        sub_3111F0();
        break;
    case 104:
        sub_55D80(&dword_7B0CC0->camera);
        sub_56080();
        emptyViewStart(1);
        sub_341690();
        break;
    case 106:
    case 107:
        sub_55D80(&dword_7B0CC0->camera);
        sub_56080();
        emptyViewStart(1);
        sub_2D2AE0();
        break;
    case 105:
        break;
    default:
        sub_23270(old);
        sub_9FF10();
        sub_A1EA0();
        sub_55D80(&dword_7B0CC0->camera);
        sub_56080();
        emptyViewStart(1);
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        if (g_gameFlags & 0x20000000) {
            if (sub_3443F0())
                sub_344400();
            else
                sub_86C40();
            if (sub_11CE80())
                sub_389B0();
            if (dword_79094C != 37 && dword_79094C != 36)
                sub_347CC0();
            sub_17810();
            sub_10ADF0();
            if (dword_79094C == 37 || dword_79094C == 36)
                sub_347CC0();
            sub_346200();
            sub_F8A30();
            weatherDraw();
            sub_126DE0();
            sub_11B4A0();
            sub_389B0();
            sub_FE990();
            sub_6F150();
        } else if (!(dword_7B0CC0->flags & 2) || sub_2E4C80(dword_7B0C7C->controller)) {
            sub_389B0();
            sub_23270(old);
            sub_1D1310();
            sub_13A110();
            if (sub_3443F0())
                sub_344400();
            else
                sub_86C40();
            sub_389B0();
            sub_185EB0();
            flagsDraw();
            if (sub_24A150())
                sub_24A1A0();
            if (dword_79094C == 11) {
                sub_1ECB00();
            } else if (dword_79094C == 1) {
                sub_36B610();
                sub_DB810();
                sub_1DA990();
                sub_29CE00();
            } else if (dword_79094C == 17) {
                sub_DB810();
                sub_29CE00();
            } else if (dword_79094C == 14) {
                sub_189AA0();
                sub_28D710();
                sub_292650();
            } else if (dword_79094C == 18) {
                sub_1FB170();
            }
            sub_23270(0);
            sub_DC9E0();
            sub_10ADF0();
            sub_346200();
            sub_F8A30();
            sub_126560();
            if (dword_79094C == 81)
                sub_29CCB0();
            if (!(dword_7B0CC0->flags & 8))
                sub_17810();
            weatherDraw();
            sub_126DE0();
            sub_347CC0();
            if (!(dword_7B0CC0->flags & 8)) {
                sub_3492D0();
                sub_FECB0();
            }
            if (sub_1B90F0()) {
                sub_14CC40();
                sub_F89E0();
                sub_1B9120();
            }
            sub_11B4A0();
            if (dword_7B0CC0->flags & 2)
                sub_2E55F0();
            if (!(dword_7B0CC0->flags & 8))
                sub_FE990();
            sub_14D1F0();
            if (byte_7DE455 == 10 && dword_79094C == 56)
                sub_341690();
            sub_22FF0();
        }
        break;
    }
    sub_23270(old);
}

static int   dword_75AF08, dword_75AF0C;        /* the sound of a new message (left) and of the other icon was played */
extern int   dword_75AF04;                      /* show the use of the memory */
void sub_65E30(void), sub_665D0(void), sub_14D480(void), sub_1CC190(void), sub_1CC1D0(void), sub_1CCEC0(void), sub_3E640(void), dbDrawStats(void);

#define MIN(a, b) ((a) > (b) ? (b) : (a))
/* goes up and down once a second, 0.1 to 0.7 */
#define PULSE(seconds) ((dword_7A38A0[(int)(((seconds) * 6.2831855f) * 325.94931f + 0.5f) & 0x7FF] + 1.0f) * 0.3f + 0.4f)

static __forceinline void darken(float amount)
{
    sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
    sub_19650(1);
    sub_19D70(1);
    sub_1ED60(1);
    sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, (int)(amount * 127.0f) & 0xFF);
}

/* what is drawn once over the whole picture: messages of the network, the fading of the picture, the text while a level is skipped */
void sub_1CEF70(void)
{
    if (dword_7DE30C == 3)
        sub_665D0();
    sub_1CCEC0();
    if (dword_79094C == 101 && onlineIsLive()) {
        int waiting = sub_38D10(0, 1);

        if (!waiting)
            waiting = sub_38E90(1, 1);
        if (waiting) {
            float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
            float alpha = PULSE(seconds);
            unsigned int colour = colourScaleAlpha(0x7F7F7F7F, alpha);
            int y = (int)((1.0f - sub_2D8440(1)) * dword_7E71C8->height);

            sub_39090(3, (int)(dword_7E71C8->width * 0.075f), y + 5, colour);
            if (!dword_75AF08) {
                sub_218D0(5700, 1.1f);
                dword_75AF08 = 1;
            }
        } else {
            dword_75AF08 = 0;
        }
        if (sub_396B0(0, 1)) {
            int y = (int)((1.0f - sub_2D8440(1)) * dword_7E71C8->height);
            float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
            float alpha = PULSE(seconds);

            sub_39090(1, (int)(dword_7E71C8->width * 0.075f + (waiting ? 32 : 0)), y + 5, colourScaleAlpha(0x7F7F7F7F, alpha));
            if (!dword_75AF0C) {
                sub_218D0(5701, 1.1f);
                dword_75AF0C = 1;
            }
        } else {
            dword_75AF0C = 0;
        }
    } else {
        dword_75AF08 = 0;
        dword_75AF0C = 0;
    }
    if (dword_79094C == 101) {
        sub_1CC190();
        sub_1CC1D0();
    } else if (dword_79094C <= 100 && dword_7DE30C == 8) {
        sub_65E30();
    }
    if (dword_79094C != 101) {
        float dark = 1.0f;

        if (onlineIsLive()) {
            int waiting = sub_38D10(0, 1);

            if (waiting || (waiting = sub_38E90(1, 1))) {
                float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
                float alpha = PULSE(seconds);
                unsigned int colour = colourScaleAlpha(0x7F7F7F7F, alpha);

                if (sub_3567C0() == 1 && sub_2E4B80(0)) {
                    int y = (int)((1.0f - sub_2D8440(1)) * dword_7E71C8->height) + 5;

                    sub_39090(3, (int)(dword_7E71C8->width * 0.075f + (waiting ? 32 : 0)), y, colour);
                } else
                    sub_39090(3, (int)((dword_4E8CF0 - 16) * 0.5f), 75, colour);
            }
        }
        switch (dword_7DE30C) {
        case 8:
            sub_14D480();
            if (!(dword_7DE45C & 0x8000) || !sub_64D10())
                break;
            dark = dword_7DE300 / sub_65270();
        case 9:
        case 11:
        case 12:
            if (!(dword_7DE45C & 0x8000) || !sub_64D10()) {
                if (sub_2E44A0() == 0.0f)
                    dark = 1.0f;
                else
                    dark = dword_7DE300 / sub_2E44A0();
            }
        case 2:
            darken(dark);
            if (dark > 0.9f) {
                float y = dword_7BA188 * 15.0f + dword_7BA184;
                char *text = textToUpper(sub_3D7B0(3661));
                float x = dword_7BA038 * 7.0f + dword_7BA180;

                textSetFont(9);
                dark = y - dword_7BA188 * 1.5f - textHeight(text);
                if (!(dark > sub_22B90() + textHeight(text) * 0.5f))
                    dark = sub_22B90() + textHeight(text) * 0.5f;
                sub_41DC0(x, dark, text, 0x6464647F);
            }
            break;
        case 4:
        case 6:
        case 10:
            break;
        case 5:                                 /* the same as the rest: the original has it as a case of its own */
            sub_14D480();
            break;
        default:
            sub_14D480();
            break;
        }
        if (sub_64D10() && dword_7497B0 < dword_4E8CEC / 2) {
            float left = 1.0f - (float)dword_7497B0 / (float)(dword_4E8CEC / 2);

            dark = MIN(left, 1.0f) < 0.0f ? 0.0f : MIN(left, 1.0f);
            darken(dark);
        }
    }
    if (dword_75AF04) {
        sub_3E640();
        dbDrawStats();
    }
}
