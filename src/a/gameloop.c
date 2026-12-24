/* 0x03C230-0x03C917: the start of the game and a frame */
#include <string.h>
#include "actors.h"
#include "game.h"
#include "draw.h"
#include "maths.h"
#include "text.h"
#include "system.h"
#include "net.h"
#include "level.h"
#include "model.h"
#include "loadList.h"
#include "pak.h"
#include "loading.h"
#include "matchvars.h"
#include "drawcalls.h"
#include "gamecalls.h"

void debugNull();

extern int dword_4C0450, dword_6B7A24;          /* size and place of the memory for the game */
extern int dword_74CF68;                        /* the command line */
extern char **dword_74CF6C;
static int dword_6B7A20;                        /* the switch found last */
extern int dword_7EB2E0;                        /* somebody else draws the picture */
extern void (*dword_7EB2E4)(void);

int  sub_1B5300(int count, char **arguments);
void sub_3D6A0(int first);

void sub_23930(void), sineTableInit(void), memInit(int base, int size), sub_194D0(void), sub_626E0(void), sub_55D20(void), padInit(void);
void sub_45630(void), sub_459A0(void), texTableInit(void), sub_F8AA0(void), sub_3535B0(void), sub_1CD110(void), sub_3F6B0(void);
void playerSlotsInit(void), sub_2D2520(void), propInitHandlers(void), sub_B2C90(void), sub_B3A00(void), sub_249880(void), sub_C3510(void);
void sub_AE8B0(void), sub_AEA20(void), sub_D9210(void), sub_B2FA0(void), sub_BEE40(void), sub_1B5260(void), sub_1829D0(void), sub_1B6B40(void);
void loadTipsInit(void);

void sub_3559A0(void), sub_35EA30(void), dbSwap(void), sub_1CE2E0(void), sub_1CE650(void), sub_356E20(void), sub_D8C00(void);
void sub_1CE420(void), sub_17CD0(void), sub_1CE960(void), sub_C8120(void), sub_C84A0(void), sub_C9DE0(void), sub_C8500(void);
void sub_1CEF70(void);

/* the place of a switch on the command line, 0 when it is not there */
int sub_3C230(char *name)
{
    int i;

    if (strlen(name)) {
        for (i = 1; i < dword_74CF68; i++) {
            if (strcmp(name, dword_74CF6C[i]) == 0) {
                dword_6B7A20 = i;
                return i;
            }
        }
    }
    dword_6B7A20 = 0;
    return 0;
}

/* starts the first level */
void sub_3C2D0(void)
{
    memset(&dword_7EB300, 0, sizeof(dword_7EB300));
    sub_1B5300(dword_74CF68, dword_74CF6C);
    sub_658D0(&dword_7EB300);
    if (dword_7EB300.stage != 103) {
        g_language = 0;
        sub_3DD20();
    }
    debugNull();
    sub_3D6A0(1);
}

/* everything that is made ready once */
void sub_3C330(void)
{
    sub_23930();
    debugNull();
    debugNull();
    sineTableInit();
    sub_153240(&unk_7A5900);
    memInit(dword_6B7A24, dword_4C0450);
    sub_194D0();
    sub_626E0();
    sub_55D20();
    padInit();
    sub_45630();
    sub_459A0();
    debugNull();
    texTableInit();
    sub_F8AA0();
    debugNull();
    sub_3535B0();
    sub_1CD110();
    sub_3F6B0();
    playerSlotsInit();
    sub_2D2520();
    propInitHandlers();
    sub_B2C90();
    sub_B3A00();
    sub_249880();
    sub_C3510();
    sub_AE8B0();
    sub_AEA20();
    sub_D9210();
    sub_B2FA0();
    sub_BEE40();
    sub_1B5260();
    sub_1829D0();
    sub_1B6B40();
    loadTipsInit();
    randSeed(1);
}

/* moves and draws everything once */
void sub_3C440(void)
{
    int i, old;
    float depth;

    if (g_gameFlags & 0x20000000) {
        dword_7B0C7C = 0;
        dword_7B0CC0 = g_views;
    } else {
        dword_7B0C7C = &g_players[sub_356800(0)];
        dword_7B0CC0 = dword_7B0C7C->view;
    }
    sub_55D80(&dword_7E7180);
    sub_3559A0();
    sub_35EA30();
    sub_62B60();
    sub_61910();
    for (i = 0; i < sub_1CDAE0(); i++)
        sub_42B60(sub_356800(i), 0);
    dbSwap();
    debugNull();
    debugNull();
    if (dword_7EB2E0) {
        dword_7EB2E0 = 0;
        dword_7EB2E4 = 0;
    }
    sub_1CE2E0();
    for (i = 0; i < g_numViews; i++)
        g_views[i].flags &= ~0x20;
    for (i = 0; i < g_numViews; i++) {
        dword_7B0C7C = 0;
        dword_7B0CC0 = &g_views[i];
        if ((g_gameFlags & 0x20000000) || ((dword_7B0CC0->flags & 1) && !(dword_7B0CC0->flags & 2)))
            sub_1CE650();
    }
    if (!(g_gameFlags & 0x20000000)) {
        for (i = 0; i < g_numPlayers; i++) {
            dword_7B0C7C = &g_players[i];
            dword_7B0CC0 = dword_7B0C7C->view;
            sub_356E20();
        }
        dword_7B0C7C = &g_players[sub_356800(0)];
        dword_7B0CC0 = dword_7B0C7C->view;
        sub_D8C00();
    }
    sub_1CE420();
    if (!dword_7EB2E4) {
        sub_17CD0();
        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
        sub_19650(1);
        sub_19D70(14);
        sub_1ED60(2);
        sub_1A0D0(31, 0, 0, dword_4E8CF0, dword_4E8CF4, 0);
        sub_1ED60(1);
        sub_55D80(&dword_7E7180);
        sub_56050(0, 0, dword_4E8CF0, dword_4E8CF4);
        depth = dword_4D1920 + 8355841.0f;
        sub_55E70(depth, 0.0f - depth, 256.0f);
        sub_56080();
        sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
        sub_1CE960();
        sub_1ED60(1);
        for (i = 0; i < g_numViews; i++) {
            dword_7B0C7C = 0;
            dword_7B0CC0 = &g_views[i];
            if ((dword_7B0CC0->flags & 0x20) && !(dword_7B0CC0->flags & 2) && (dword_7B0CC0->flags & 8))
                sub_C8120();
        }
        sub_1EDE0(-6, -1);
        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
        sub_19D70(1);
        if (!(g_gameFlags & 0x20000000)) {
            for (i = 0; i < sub_1CDAE0(); i++) {
                if (dword_79094C == 101)
                    dword_7B0C7C = &g_players[0];
                else
                    dword_7B0C7C = &g_players[sub_356800(i)];
                dword_7B0CC0 = dword_7B0C7C->view;
                sub_C8120();
                textSetFont(21);
            }
        }
        for (i = 0; i < g_numViews; i++) {
            dword_7B0C7C = 0;
            dword_7B0CC0 = &g_views[i];
            if ((dword_7B0CC0->flags & 0x20) && !(dword_7B0CC0->flags & 2) && !(dword_7B0CC0->flags & 8))
                sub_C8120();
        }
        old = sub_23270(0);
        debugNull();
        if (!(g_gameFlags & 0x20000000)) {
            for (i = 0; i < sub_1CDAE0(); i++) {
                dword_7B0C7C = &g_players[sub_356800(i)];
                dword_7B0CC0 = dword_7B0C7C->view;
                sub_C84A0();
            }
        } else {
            sub_C84A0();
        }
        sub_C9DE0();
        if (!(g_gameFlags & 0x20000000)) {
            for (i = 0; i < sub_1CDAE0(); i++) {
                dword_7B0C7C = &g_players[sub_356800(i)];
                dword_7B0CC0 = dword_7B0C7C->view;
                sub_C8500();
            }
        } else {
            dword_7B0CC0 = g_views;
            sub_C8500();
        }
        sub_55D80(&dword_7E7180);
        sub_56080();
        sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
        sub_1CEF70();
        sub_23270(old);
        sub_42FD0();
    } else {
        sub_17CD0();
        dword_7EB2E4();
        sub_42FD0();
    }
    debugNull();
}
