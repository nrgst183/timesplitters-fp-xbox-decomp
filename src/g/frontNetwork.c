#include <stdio.h>
#include <string.h>
#include "front.h"
#include "net.h"
#include "menu.h"
#include "system.h"
#include "text.h"
#include "editor.h"
#include "game.h"
#include "profile.h"
#include "rules.h"
#include "netcalls.h"
#include "panels.h"
#include "texture.h"
#include "draw.h"
#include "frontvars.h"


void  sub_2BECE0(Menu *menu, MenuItem *item, Rect *rect, int texture);

extern MenuDef off_4E9954[1], off_4E9974[1];

/* system-link and online menus; the original file is front/data/frontNetwork.c */
#define FILE_NAME "d:/build/game/front/data/frontNetwork.c"

extern MenuDef off_4E9594[1], off_4E99C4[1];
extern int   dword_75AC74;                          /* time the search started, -1 when idle */
extern int   dword_75AC70;                          /* frames left before giving up */
extern int   dword_75AE78;                          /* sign-in message already shown */
extern int dword_761380;
extern int   dword_4FCB08;                          /* countdown to match start in frames, -1 when off */
extern int   dword_4FCB0C;

int   __stdcall XNetGetEthernetLinkStatus(void);
void  sub_3529C0(int);
int   sub_352A00(void);
int   sub_356390(void);
int   sub_356990(void);
void  sub_3591D0(void);
void  sub_2C42F0(void);
void  sub_74F00(int);
void  sub_1CBDA0(Menu *, MenuItem *, Rect *);
void sub_3533C0(void);

void sub_1CB950(void *arg)
{
    netSetDriver(&off_541D50);
}

void sub_1CB960(Menu *menu)
{
    if (sub_353660()) {
        frontVars.back = frontVars.kind = 13;
        sub_352980();
        frontGoto(menu, 52);
    }
}

void sub_1CB990(void *arg)
{
    netSetDriver(&off_541DC0);
}

void sub_1CB9A0(Menu *menu)
{
    if (sub_353660()) {
        frontVars.back = frontVars.kind = 12;
        sub_352980();
        frontGoto(menu, 44);
    }
}

void sub_1CB9D0(Menu *menu)
{
    if (sub_353660()) {
        frontVars.back = frontVars.kind = 11;
        sub_352980();
        frontGoto(menu, 43);
    }
}

void sub_1CBA00(Menu *menu)
{
    if (sub_353660()) {
        frontVars.back = frontVars.kind = 13;
        sub_352980();
        frontGoto(menu, 51);
    }
}

void sub_1CBA30(Menu *menu)
{
    if (sub_356390())
        sub_79B70(dword_7613E4, off_4E99C4);
}

void sub_1CBA50(void)
{
    sub_3569D0("New Game");
    sub_3629B0();
    sub_79B70(dword_7613E4, off_4E9594);
}

void sub_1CBA80(void)
{
    sub_3569D0("New Game");
    sub_3629B0();
    sub_79B70(dword_7613E4, off_4E99C4);
}

void sub_1CBAB0(Menu *menu)
{
    dword_75AC74 = dword_7497A8;
    sub_352980();
}

/* wait for sessions; give up after three seconds */
void sub_1CBAC0(Menu *menu)
{
    int found = sub_352990(unk_790960);

    if (dword_75AC74 == -1) {
        dword_75AC74 = dword_7497A8;
        sub_352980();
    }
    if (found) {
        frontGoto(menu, 53);
        dword_75AC74 = -1;
    }
    if (dword_7497A8 - dword_75AC74 > dword_4E8CEC * 3) {
        frontGoto(menu, 184);
        dword_75AC74 = -1;
    }
}

void sub_1CBB40(Menu *menu)
{
    if (netIsHost()) {
        sub_79B70(dword_7613E4, off_4E9954);
    } else {
        sub_79B70(dword_7613E4, off_4E9974);
    }
}

void sub_1CBB80(Menu *menu)
{
    sub_356BB0(FILE_NAME, 288, 1);
}

void sub_1CBBA0(Menu *menu)
{
    dword_75AC70 = dword_4E8CEC * 60;
}

void sub_1CBBB0(Menu *menu)
{
    if (sub_352A00())
        frontGoto(menu, 56);
    if (sub_3529F0() || !dword_75AC70)
        frontGoto(menu, 157);
    if (dword_75AC70)
        dword_75AC70--;
}

void sub_1CBC00(Menu *menu)
{
    menu->title = "";
}

void sub_1CBC10(Menu *menu)
{
    menu->title = sub_3D7B0(6880);
}

void sub_1CBC30(void)
{
    if (dword_761380)
        sub_2C42F0();
    dword_75AE78 = 0;
    sub_356BB0(FILE_NAME, 367, 1);
    if (sub_352790()) {
        if (onlineIsLive())
            frontGoto(0, 126);
        else
            frontGoto(0, 141);
    }
}

void sub_1CBC90(void)
{
    if (dword_75AE78)
        return;
    if (!onlineIsLive()) {
        frontGoto(menuGetFocused(dword_7BA260[dword_7BA9E0].root)->parent, 185);
        dword_75AE78 = 1;
    } else
        sub_35BEF0(&dword_774180[dword_774040.client], 0);
}

void sub_1CBD00(void)
{
    if (dword_75AE78)
        return;
    frontGoto(menuGetFocused(dword_7BA260[dword_7BA9E0].root)->parent, 187);
    dword_75AE78 = 1;
}

/* join the highlighted session */
void sub_1CBD40(Menu *menu)
{
    NetSettings *session = &unk_790960[menu->list->id];

    frontGoto(menu, 55);
    sub_3529C0(session->id);
    frontVars.setup.stage = session->stage;
    frontVars.setup.rules = session->rules;
    frontVars.setup.mode = *(unsigned char *)&dword_4D1F78[session->rules].mode;
}

/* one line of the list of games: the host, the kind of game, how many players, and two pictures */
void sub_1CBDA0(Menu *menu, MenuItem *item, Rect *rect)
{
    int colour = 0x61616100 | ((int)(menu->alpha * 97.0f) & 0xFF);
    NetSettings *session = &unk_790960[item->id];
    int x, y;
    Rect picture;
    char text[64];

    sub_19D70(1);
    textSetFont(21);
    x = (int)(rect->x0 + 10.0f);
    y = (int)(rect->y0 + 5.0f);
    sub_42490(&x, &y, session->name, colour);
    textSetFont(18);
    sprintf(text, "%s", sub_3D7B0(dword_4D1F78[session->rules].name));
    x = (int)(rect->x0 + 10.0f);
    y = (int)(y + 20.0f);
    sub_42490(&x, &y, text, colour);
    sub_3D7F0(text, sub_3D7B0(6713), "dd", session->publicSlots, session->numPlayers);
    x = (int)(rect->x0 + 10.0f);
    y = (int)(y + 55.0f);
    sub_40A40(text, rect->x1 - 210.0f - x, 0, 0);
    sub_42490(&x, &y, text, colour);
    textSetScale(1.0f, 1.0f, 1.0f);
    picture.x0 = rect->x1 - 110.0f;
    picture.y0 = rect->y0 + 5.0f;
    picture.x1 = rect->x1 - 30.0f;
    picture.y1 = rect->y1 - 5.0f;
    sub_2BECE0(menu, item, &picture, texGetId(dword_4D2388[sub_64E20(session->stage)].unk0C[0]));
    picture.x0 -= 100.0f;
    picture.y0 = rect->y0 + 5.0f;
    picture.x1 = picture.x0 + 80.0f;
    picture.y1 = rect->y1 - 5.0f;
    if (item->id < 20) {
        int texture = dword_4D1F78[session->rules].texture;
        if (texture != -1)
            sub_2BF3A0(menu, item, &picture, texGetId(texture));
    }
}

void sub_1CC050(Menu *menu)
{
    if (XNetGetEthernetLinkStatus())
        frontGoto(menu, 1);
    else
        frontGoto(menu, 228);
}

void sub_1CC080(Menu *menu)
{
    sub_79D60(sub_3D7B0(6818), -1, 0x32200, 0, sub_1CC050, 0);
}

/* list of the sessions found */
void sub_1CC0B0(Menu *menu)
{
    int i, count;

    sub_79D60(sub_3D7B0(6873), -1, 0x32200, 7.5f, sub_1CBA50, 0);
    if (menu->state == 3) {
        count = sub_352990(unk_790960);
        for (i = 0; i < count; i++)
            sub_79D60(0, i, 0x20000, 20.0f, sub_1CBD40, sub_1CBDA0);
    }
}

void sub_1CC130(void)
{
    dword_4FCB08 = -1;
}

void sub_1CC140(void)
{
    if (dword_774028 && dword_774028->unk2FA[0]) {
        sub_74F00(3356);
        sub_359EB0(0, 0);
    } else {
        sub_74F00(3350);
        sub_359EB0(0, 1);
    }
}

void sub_1CC190(void)
{
    if (dword_4FCB08 >= 0) {
        dword_4FCB08--;
        if (dword_4FCB08 == 0) {
            dword_4FCB08 = -1;
            if (netIsHost())
                sub_79B70(dword_7613E4, off_5236DC);
        }
    }
}

/* the seconds until the match starts, fading within each second */
void sub_1CC1D0(void)
{
    if (dword_4FCB08 >= 0) {
        char text[100];
        int seconds = dword_4FCB08 / dword_4E8CEC;
        unsigned char part = (dword_4E8CEC - dword_4FCB08 % dword_4E8CEC) * 1.2f;
        unsigned char alpha = 180 - part;
        int x = dword_4E8CF0 / 2;

        sub_3D7F0(text, sub_3D7B0(7073), "d", seconds);
        sub_19D70(1);
        textSetFont(9);
        x = (unsigned int)(x - textWidth(text) * 0.5f);
        sub_41E30((float)x, 50.0f, text, ((0x4F4F00 | (unsigned char)(127.0f - 32.0f * (part / 72.0f))) << 8) | alpha, 0x0F0F0F00 | alpha);
    }
}

void sub_1CC2D0(Menu *menu)
{
    if (sub_64EA0(frontVars.setup.rules) <= dword_774040.numPlayers) {
        if (frontVars.setup.stage == 100)
            frontGoto(menu, 147);
        else
            sub_79B70(dword_7613E4, off_5236DC);
    }
}

void sub_1CC320(Menu *menu)
{
    frontGoto(menu, 138);
}

void sub_1CC340(Menu *menu)
{
    sub_356BB0(FILE_NAME, 970, 1);
}

void sub_1CC360(Menu *menu)
{
    sub_356BB0(FILE_NAME, 975, 1);
}

void sub_1CC380(Menu *menu)
{
    if (dword_76B1A4)
        return;
    if (frontVars.kind == 12)
        frontGoto(menu, 142);
    else
        frontGoto(menu, 139);
}

void sub_1CC3C0(Menu *menu)
{
    if (dword_76B1A4)
        return;
    if (onlineIsLive() && !sub_3565B0())
        return;
    memset(g_mapData, 0, 0x7FE0);
    if (sub_35970()) {
        sub_35920();
        frontGoto(menu, 136);
    } else if (frontVars.kind == 12)
        frontGoto(menu, 142);
    else
        frontGoto(menu, 141);
}

void sub_1CC440(Menu *arg)
{
    if (onlineIsLive() && !sub_35910()) {
        if (sub_3591C0() && sub_3565B0()) {
            sub_3591D0();
            if (frontVars.kind == 12) {
                if (sub_359210() == 2)
                    frontGoto(0, 127);
                else if (sub_359210() == 3)
                    frontGoto(0, 215);
                else
                    frontGoto(0, 224);
            } else
                frontGoto(0, 141);
            sub_35FD90(arg);
        }
    } else {
        if (!netIsHost() && sub_356990() && !dword_756F0C) {
            sub_79B70(dword_7613E4, off_5236DC);
            sub_35FD90(arg);
        }
        if (sub_352790() && (!onlineIsLive() || sub_3565B0())) {
            if (frontVars.kind == 12)
                frontGoto(0, 142);
            else
                frontGoto(0, 141);
            sub_35FD90(arg);
        }
    }
}

void sub_1CC560(void)
{
    int i;

    for (i = 0; i < dword_774028->numPlayers; i++)
        dword_774028->players[i]->team = dword_4FCB0C;
}

void sub_1CC5A0(Menu *menu)
{
    dword_4FCB0C = 2;
    sub_1CC560();
    frontGoto(0, 144);
}

void sub_1CC5C0(Menu *menu)
{
    dword_4FCB0C = 1;
    sub_1CC560();
    frontGoto(0, 144);
}

void sub_1CC5E0(Menu *menu) { sub_3533C0(); }

void sub_1CC5F0(Menu *menu)
{
    switch (sub_3533D0()) {
    case 1:
        frontGoto(menu, 187);
        break;
    case 2:
        frontGoto(menu, 193);
        break;
    case 3:
        frontGoto(menu, 195);
        break;
    case 4:
        frontGoto(menu, 195);
        break;
    case 5:
        frontGoto(menu, 194);
        break;
    case 6:
        frontGoto(menu, 196);
        break;
    case 7:
        frontGoto(menu, 197);
        break;
    case 8:
        frontGoto(menu, 4);
        break;
    }
}
