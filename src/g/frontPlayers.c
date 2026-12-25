#include <string.h>
#include "front.h"
#include "menu.h"
#include "system.h"
#include "text.h"
#include "net.h"
#include "maths.h"
#include "game.h"
#include "rules.h"
#include "uicalls.h"
#include "netcalls.h"
#include "frontvars.h"

/* player and spectator limits of a network game, and texts that name a pad button */

extern int   g_slotsReset;                  /* next update takes the limits from the session */
extern int   g_lastPrivate, g_lastPublic;   /* values shown last time, -1 at start */
extern MenuDef off_4FCB14[1];
extern char  g_buttonText[];                /* text built by the functions below */

void  sub_30BD0(void);

/* menu item 316: 0..14 means 2..16 players */
static int playersFromItem(int item)
{
    int n = -1;
    switch (item) {
    case 0:  n = 2;  break;
    case 1:  n = 3;  break;
    case 2:  n = 4;  break;
    case 3:  n = 5;  break;
    case 4:  n = 6;  break;
    case 5:  n = 7;  break;
    case 6:  n = 8;  break;
    case 7:  n = 9;  break;
    case 8:  n = 10; break;
    case 9:  n = 11; break;
    case 10: n = 12; break;
    case 11: n = 13; break;
    case 12: n = 14; break;
    case 13: n = 15; break;
    case 14: n = 16; break;
    }
    return n;
}

/* menu item 317: 15..30 means 0..15 private slots */
static int privateFromItem(int item)
{
    int n = -1;
    switch (item) {
    case 15: n = 0;  break;
    case 16: n = 1;  break;
    case 17: n = 2;  break;
    case 18: n = 3;  break;
    case 19: n = 4;  break;
    case 20: n = 5;  break;
    case 21: n = 6;  break;
    case 22: n = 7;  break;
    case 23: n = 8;  break;
    case 24: n = 9;  break;
    case 25: n = 10; break;
    case 26: n = 11; break;
    case 27: n = 12; break;
    case 28: n = 13; break;
    case 29: n = 14; break;
    case 30: n = 15; break;
    }
    return n;
}

void sub_1CC820(Menu *menu)
{
    sub_77110(menu, -1);
    sub_30BD0();
}

void sub_1CC840(Menu *menu)
{
    int item = menuGetSelectedValue(menu, 317);
    int players = playersFromItem(menuGetSelectedValue(menu, 316));
    int priv = privateFromItem(item);

    sub_35E6A0(players - priv - sub_35E660(), priv, -1);
    sub_7A7A0(menu);
    g_slotsReset = 1;
    sub_199CE0();
}

void sub_1CC8B0(void)
{
    sub_79C00(dword_7613E4);
    sub_79C00(dword_7613E4);
    g_slotsReset = 1;
}

/* "discard changes?" screen */
void sub_1CC8E0(Menu *menu)
{
    sub_71B10(1, 2.0f, 1, 1);
    sub_75B70(0xA000, sub_3D7B0(51), 65.0f, 0, 0);
    sub_79D60(sub_3D7B0(52), -1, 0x32804, 0, 0, 0);
    sub_79710(1);
    sub_79D60(sub_3D7B0(6041), 0, 0x32000, 0, sub_1CC8B0, 0);
    sub_79D60(sub_3D7B0(6042), 1, 0x32000, 0, sub_361710, 0);
    sub_77110(menu, 1);
    sub_771D0(dword_7BB1E8);
}

void sub_1CC9B0(Menu *menu)
{
    g_slotsReset = 1;
    sub_7A7A0(menu);
}

/* leave the screen, asking first when something was changed */
void sub_1CC9C0(Menu *menu)
{
    int item = menuGetSelectedValue(menu, 317);
    int players = playersFromItem(menuGetSelectedValue(menu, 316));
    int priv = privateFromItem(item);

    if (sub_35E690() == priv && sub_35E630() == players) {
        g_slotsReset = 1;
        sub_7A7A0(menu);
    } else
        sub_79B70(dword_7613E4, off_4FCB14);
}

void sub_1CCA40(Menu *menu)
{
    if (g_slotsReset == 1) {
        int players = sub_35E630();
        int priv = sub_35E690();
        sub_74AB0(menu, 316, players - 2);
        sub_74AB0(menu, 317, priv + 15);
        g_slotsReset = 0;
    } else {
        sub_74AB0(menu, 316, g_lastPublic - 2);
        sub_74AB0(menu, 317, g_lastPrivate + 15);
    }
}

/* keep both limits consistent with the number of players already in the game */
void sub_1CCAC0(Menu *menu)
{
    int priv = menuGetSelectedValue(menu, 317);
    int players = menuGetSelectedValue(menu, 316);
    int used = sub_35E660();

    players = playersFromItem(players);
    priv = privateFromItem(priv);
    if (players < used) {
        if (g_lastPublic == 16)
            sub_74AB0(menu, 316, used - 2);
        else
            sub_74AB0(menu, 316, 14);
    }
    if (priv > players - used) {
        if (g_lastPrivate != priv) {
            if (players < 16)
                sub_74AB0(menu, 316, used + priv - 2);
            else if (g_lastPrivate)
                sub_74AB0(menu, 317, 15);
            else
                sub_74AB0(menu, 317, players - used + 15);
        } else
            sub_74AB0(menu, 317, players - used + 15);
    }
    if (menu->item == 317 || menu->item == 316)
        sub_74910(menu, 0, 1);
    else
        sub_74910(menu, 0, 0);
    g_lastPrivate = priv;
    g_lastPublic = players;
}

void sub_1CCBA0(Menu *menu)
{
    if (frontVars.kind == 12)
        sub_79B70(dword_7613E4, off_4E9994);
    else if (netIsHost()) {
        sub_2CA880();
        sub_79B70(dword_7613E4, off_5238B0);
    }
}

void sub_1CCBE0(Menu *menu)
{
    if (frontVars.kind == 12 || !netIsClient())
        sub_74A00(3, sub_3D7B0(305), 0, 0);
}

static __inline char *slotName(void)
{
    if (g_language == 1)
        return returnOne(0) == 4 ? "1-A" : "N\xB0" "1";
    else
        return returnOne(0) == 4 ? "1-A" : "1";
}

void sub_1CCC10(Menu *menu)
{
    sub_3D7F0(g_buttonText, sub_3D7B0(6892), "s", slotName());
    sub_79D60(g_buttonText, -1, 0x30E04, 0, 0, 0);
}

void sub_1CCC90(Menu *menu)
{
    sub_3D7F0(g_buttonText, sub_3D7B0(300), "s", slotName());
    sub_79D60(g_buttonText, -1, 0x30E04, 0, 0, 0);
}

void sub_1CCD10(Menu *menu)
{
    sub_3D7F0(g_buttonText, sub_3D7B0(3692), "s", strFormat("%s %s", sub_3D7B0(3685), slotName()));
    sub_79D60(g_buttonText, -1, 0x30E04, 0, 0, 0);
}

void sub_1CCDB0(Menu *menu)
{
    sub_3D7F0(g_buttonText, sub_3D7B0(6847), "s", slotName());
    sub_79D60(g_buttonText, -1, 0x30E04, 0, 0, 0);
}

void sub_1CCE30(Menu *menu)
{
    if (onlineIsLive())
        sub_35E900();
    sub_79B70(dword_7613E4, dword_4E94E4);
}
