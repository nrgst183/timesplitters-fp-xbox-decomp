/* Lines and small callbacks of the online screens (0x1A0610-0x1A26FF): the functions that add a line, and what happens when it is chosen. */
#include <stdio.h>
#include <string.h>
#include "panels.h"
#include "front.h"
#include "text.h"
#include "net.h"
#include "game.h"
#include "draw.h"
#include "sound.h"
#include "maths.h"
#include "editor.h"
#include "uicalls.h"
#include "menu.h"
#include "menucalls.h"
#include "netcalls.h"

extern MenuDef off_523870[];
extern int dword_7509E8, dword_75233C;
extern MenuDef off_4E8EA0[], off_4E92A0[], off_4E9574[];
int __stdcall XNetGetEthernetLinkStatus(void);
void sub_2D39B0(Menu *menu);
void sub_32070(void);
void sub_372B0(Menu *menu);

extern int   dword_75231C, dword_756E78;
/* screen definitions */
extern MenuDef off_4E92B0[], off_5246BC[];

extern __int64 dword_4E9278[5];                 /* sessions that were left(?), the oldest is replaced */
extern int   dword_756F08;
extern char word_4787EC[], unk_47E058[], off_47791C[];
extern float dword_74FDF8, dword_750A34;
extern int   dword_750918, dword_756ECC, dword_756ED0;
extern int   unk_7538A0[];
extern char  unk_7991C9[];                      /* names in records of 1080 bytes */

int   sub_35DE70(void);
int   sub_38F80(void);
int   sub_2D840(void *lobby, OnlineId *id, char *name);
int   sub_2D8D0(void *lobby, OnlineId *id, char *name);
void  sub_35F2A0(int a, int player);
void  sub_35F300(int *count, void *out);
void  sub_197C30(void);
void  sub_19A2F0(Menu *, MenuItem *, Rect *), sub_19E970(Menu *, MenuItem *, Rect *), sub_19F4A0(Menu *), sub_19E120(Menu *), sub_19E180(Menu *);
void  sub_19E280(Menu *), sub_19E290(Menu *), sub_19E2A0(Menu *), sub_19E4E0(Menu *);
void  sub_19B850(Menu *, MenuItem *, Rect *), sub_1A19A0(Menu *, MenuItem *, Rect *);
void  sub_1A1E90(Menu *);
void  sub_2EC2F0(Menu *menu);
void  sub_37910(int player, __int64 id, int, int);
void  sub_3BF10(Xuid *id, void *entry, int);
void  sub_3BAC0(Xuid *id, void *entry);
void  sub_19DA60(Menu *menu);
void  sub_19D930(Menu *menu, MenuItem *item, Rect *rect);
void  sub_19F200(Menu *menu, MenuItem *item, Rect *rect);
void  sub_1A0AA0(Menu *menu);
void  sub_1A1080(Menu *menu);
void  sub_1A1190(Menu *menu);
void  sub_2D0700(Menu *menu);

void sub_196990(Menu *menu);
void sub_1A0D60(Menu *menu);
void sub_1A1230(Menu *menu, MenuItem *item, Rect *rect);
void sub_1A1510(Menu *menu, MenuItem *item, Rect *rect);

/* the user number at the start of an OnlineId, compared as one value */
#define ID64(id) (*(__int64 *)(id))

static __inline void menuSound(int id)
{
    SoundRequest sound;
    sub_45390(&sound);
    sound.id = id;
    sub_45820(&sound);
}

void sub_1A0610(Menu *menu)
{
    if (!sub_35DE70())
        sub_71C70(sub_71630(), 1);
}

void sub_1A0630(Menu *menu)
{
    sub_37910(menu->player, sub_1B2930(), dword_75231C, 0);
}

void sub_1A0650(Menu *menu)
{
    if (sub_379B0(menu->player))
        frontGoto(menu, 123);
}

/* the answer to "leave the session?" (guess): remember the session, or go back */
void sub_1A0680(Menu *menu, int answer)
{
    switch (answer) {
    case 0: {
        __int64 id = sub_1B2930();
        dword_4E9278[dword_756F08++] = id;
        if (dword_756F08 >= 5)
            dword_756F08 = 0;
        frontGoto(menu, 122);
        break;
    }
    case 1:
        sub_7A7A0(menu);
        break;
    }
}

void sub_1A06E0(Menu *menu)
{
    char text[512];

    dword_75231C = menu->list->id;
    sub_3D7F0(text, sub_3D7B0(7308), "ss", sub_379C0(menu->list->id, 2), sub_1B2950());
    sub_3615A0(menu->player, text, sub_3D7B0(6820), sub_3D7B0(6789), sub_1A0680);
}

void sub_1A0780(Menu *menu)
{
    frontGoto(menu, 124);
}

void sub_1A0790(Menu *menu)
{
    __int64 id = sub_1B2930();
    int i;

    for (i = 0; i < 5; i++)
        if (dword_4E9278[i] == id)
            break;
    if (i < 5) {
        sub_79D60(sub_3D7B0(6745), -1, 0x32C04, 2.0f, 0, 0);
    } else {
        sub_79D60(sub_3D7B0(7305), -1, 0x33C06, 0.0f, 0, 0);
        sub_78540();
        sub_79D60(sub_379C0(11, 2), 11, 0x32000, 0.0f, sub_1A06E0, 0);
        sub_78540();
        sub_79D60(sub_3D7B0(7041), -1, 0x33002, 0.0f, sub_1A0780, 0);
        sub_74A00(0, sub_3D7B0(6810), 0, 0);
    }
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
}

/* write a message to everybody else in the lobby */
void sub_1A08B0(Menu *menu) { sub_2EC2F0(menu); }

void sub_1A08C0(Menu *menu)
{
    OnlineId *own = sub_35E240(0);
    int i;

    if (dword_7973E0.count == 1) {
        frontGoto(menu, 95);
        return;
    }
    memset(byte_752388, 0, sizeof(byte_752388));
    for (i = 0; i < dword_7973E0.count; i++) {
        LobbyMember *member = &dword_7973E0.members[i];
        if (ID64(&member->id) != ID64(own))
            sprintf(byte_752388, "%s@messaging.ea.com/%s,", member->name, off_4777DC);
    }
    byte_752388[strlen(byte_752388)] = 0;
    sprintf(dword_750A0C, sub_3D7B0(86));
    sub_3D7F0(byte_750A38, sub_3D7B0(87), "s", sub_35DE70());
    dword_756EFC = 1;
    dword_750A30 = 95;
    dword_750A04 = 0;
    frontGoto(menu, 167);
}

void sub_1A09C0(Menu *menu)
{
    sub_75B70(0x800A000, sub_3D7B0(295), 60.0f, 0, 0);
    menu->unk218 = 9;
    sub_71B10(1, 2.0f, 1, 1);
    sub_79D60(sub_3D7B0(296), -1, 0x804, 0.0f, 0, 0);
    sub_79D60(sub_3D7B0(6807), -1, 0x28000, 0.0f, sub_361710, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1A0A60(Menu *menu)
{
    if (XNetGetEthernetLinkStatus())
        sub_79B70(dword_7613E4, off_4E9574);
    else
        sub_79B70(dword_7613E4, off_4E92A0);
}

void sub_1A0AA0(Menu *menu)
{
    frontGoto(menu, 65);
}

void sub_1A0AB0(Menu *menu)
{
    if (!sub_31FE0())
        sub_79D60(0, -1, 0x801000, 5.0f, sub_1A0AA0, sub_19F200);
}

#define tableSin(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]

/* the line of the online game with an icon for each invitation that waits (guess) */
void sub_1A0AE0(Menu *menu, MenuItem *item, Rect *rect)
{
    char *text = sub_3D7B0(6772);
    float midX = (rect->x1 + rect->x0) * 0.5f;
    float midY = (rect->y1 + rect->y0) * 0.5f;
    unsigned int *colours = menu->colours;
    unsigned int colour = colours[0], glow;
    int lit = 0;
    int x = 0, y = 0;
    int left;

    if (item == menu->list) {
        float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
        float pulse = (tableSin(seconds * 6.2831855f) + 1.0f) * 0.3f + 0.4f;
        float alpha = menu->alpha;

        lit = 1;
        colour = colourScaleAlpha(colours[2], alpha * pulse);
        glow = colourScaleAlpha(colours[3], alpha * pulse);
    } else {
        colour = colourScaleAlpha(colour, menu->alpha);
        glow = 0;
    }
    left = (int)(rect->x0 + 10.0f);
    if (sub_396B0(0, 0)) {
        sub_39090(1, left, (int)(rect->y0 + 5.0f), colour);
        left += 20;
    }
    if (sub_38D10(0, 0))
        sub_39090(3, left, (int)(rect->y0 + 5.0f), colour);
    sub_19D70(1);
    textSetFont(menu->style->font);
    x = midX - textWidth(text) * 0.5f;
    y = midY - textHeight(text) * 0.5f;
    text = textToUpper(text);
    if (lit)
        sub_41E30((float)x, (float)y, text, colour, glow);
    else
        sub_42490(&x, &y, text, colour);
}

void sub_1A0D30(Menu *menu)
{
    sub_79D60(0, -1, 0x801000, 5.0f, sub_196990, sub_1A0AE0);
}

void sub_1A0D60(Menu *menu)
{
    if (dword_79094C == 101)
        sub_79B70(dword_7613E4, off_4E9614);
}

void sub_1A0D80(Menu *menu, MenuItem *item, Rect *rect)
{
    char *text = sub_3D7B0(6895);
    float midX = (rect->x1 + rect->x0) * 0.5f;
    float midY = (rect->y0 + rect->y1) * 0.5f;
    unsigned int *colours = menu->colours;
    unsigned int colour = colours[0], glow;
    int lit = 0;
    int x = 0, y = 0;
    int left;

    if (item == menu->list) {
        float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
        float pulse = (tableSin(seconds * 6.2831855f) + 1.0f) * 0.3f + 0.4f;
        float alpha = menu->alpha;

        lit = 1;
        colour = colourScaleAlpha(colours[2], alpha * pulse);
        glow = colourScaleAlpha(colours[3], alpha * pulse);
    } else {
        colour = colourScaleAlpha(colour, menu->alpha);
        glow = 0;
    }
    left = (int)(rect->x0 + 10.0f);
    if (sub_396B0(0, 0)) {
        sub_39130(1, left, (int)rect->y0, (int)rect->y1, colour);
        left += 20;
    }
    if (sub_38D10(0, 0))
        sub_39130(3, left, (int)rect->y0, (int)rect->y1, colour);
    sub_19D70(1);
    textSetFont(sub_2E7EF0() ? menu->style->font2 : menu->style->font);
    x = midX - textWidth(text) * 0.5f;
    y = midY - textHeight(text) * 0.5f;
    text = textToUpper(text);
    if (lit)
        sub_41E30((float)x, (float)y, text, colour, glow);
    else
        sub_42490(&x, &y, text, colour);
}

void sub_1A0FD0(Menu *menu)
{
    sub_79D60(0, -1, 0x801000, 5.0f, sub_1A0D60, sub_1A0D80);
}

/* the line that says why there is nothing to join (guess), by the state of the connection */
void sub_1A1000(Menu *menu)
{
    if (dword_74CF60 == 1) {
        sub_79D60(sub_3D7B0(3664), -1, 0x32E04, 0.0f, 0, 0);
        sub_79D60(sub_3D7B0(3667), -1, 0x32E04, 0.0f, 0, 0);
    } else if (dword_74CF60 == 0) {
        sub_79D60(sub_3D7B0(3665), -1, 0x32E04, 0.0f, 0, 0);
    } else {
        sub_70F30(menu);
        return;
    }
    dword_74FE24 = 0.0f;
}

void sub_1A1080(Menu *menu)
{
    sub_79B70(dword_7613E4, off_5246BC);
}

void sub_1A10A0(Menu *menu)
{
    if (!netIsActive())
        sub_79D60(sub_3D7B0(7099), -1, 0x833200, 0.0f, sub_1A1080, 0);
}

void sub_1A10D0(Menu *menu)
{
    sub_75B70(0xA000, 0, 67.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(15), 469, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 471, 0x32000, 0.0f, sub_2D39B0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A1190(Menu *menu)
{
    sub_79B70(dword_7613E4, off_4E92B0);
}

void sub_1A11B0(Menu *menu)
{
    sub_79D60(sub_3D7B0(7293), -1, (dword_5236C4 > 1) | 0x833200, 0.0f, sub_1A1190, 0);
}

void sub_1A11F0(Menu *menu)
{
    sub_79D60(sub_3D7B0(875), -1, (dword_5236C4 > 1) | 0x833200, 0.0f, sub_2D0700, 0);
}

/* heading of the friends list with the place in it (guess) */
void sub_1A1230(Menu *menu, MenuItem *item, Rect *rect)
{
    char *text = sub_3D7B0(7155);
    float middle = (rect->y1 + rect->y0) * 0.5f;
    unsigned int colour = *menu->colours;
    int x = 0, y = 0;
    char place[20];

    colour = colourScaleAlpha(colour, menu->alpha);
    sub_19D70(1);
    textSetFont(menu->style->font);
    x = rect->x0 + 20.0f;
    text = textToUpper(text);
    y = middle - textHeight(text) * 0.5f;
    sub_42490(&x, &y, text, colour);
    if (menu->column > 0)
        sprintf(place, "%d/%d", 1 - menu->column + sub_38F80(), sub_38F80());
    else
        sprintf(place, "%d/%d", 0, sub_38F80());
    y = middle - textHeight(place) * 0.5f;
    x = rect->x1 - 20.0f - textWidth(place);
    sub_42490(&x, &y, place, colour);
}

void sub_1A1390(Menu *menu)
{
    sub_79D60(0, -1, 0x32204, 5.0f, 0, sub_1A1230);
}

void sub_1A13B0(Menu *menu)
{
    if (netIsActive()) {
        frontGoto(menu, 84);
    } else {
        frontGoto(menu, 83);
    }
}

void sub_1A13E0(Menu *menu)
{
    dword_74FE28 = off_4E9824;
    if (!sub_32010())
        frontGoto(menu, 216);
    else
        sub_79B70(dword_7613E4, off_524568);
}

void sub_1A1420(Menu *menu)
{
    GameSetup setup;
    memset(&setup, 0, sizeof(setup));
    setup.unk00 = 1;
    setup.unk01 = 1;
    setup.stage = 107;
    setup.mode = 9;
    setup.rules = 3;
    setup.difficulty = 1;
    setup.flags = 0;
    setup.unk60 = 0;
    setup.unk64 = 0;
    setup.unk68 = 0;
    dword_78AD20 = 19;
    dword_756E78 = 0;
    sub_658D0(&setup);
}

void sub_1A1490(Menu *menu)
{
    GameSetup setup;
    memset(&setup, 0, sizeof(setup));
    setup.unk00 = dword_5236C4;
    setup.unk01 = dword_5236C4;
    setup.stage = 101;
    setup.mode = 9;
    setup.rules = 3;
    setup.difficulty = dword_78AD58.difficulty;
    setup.flags = 0;
    setup.unk60 = 0;
    setup.unk64 = 0;
    setup.unk68 = 0;
    dword_78AD20 = 17;
    dword_756E78 = 1;
    sub_658D0(&setup);
}

void sub_1A1510(Menu *menu, MenuItem *item, Rect *rect)
{
    float x = 0.0f, y = 0.0f;
    char *dots[4] = { byte_4766D8, word_4787EC, unk_47E058, off_47791C };
    char text[128];
    int step = (dword_7DE318 >> 4) & 3;
    unsigned int colour = *menu->colours;

    colour = colourScaleAlpha(colour, menu->alpha);
    sprintf(text, "%s%s", "Downloading Patch", dots[step]);
    textSetFont(menu->style->font);
    x = (rect->x1 + rect->x0) * 0.5f - textWidth("Downloading Patch") * 0.5f;
    y = (rect->y1 + rect->y0) * 0.5f - (textHeight(text) * 0.5f);
    sub_41CD0(&x, &y, text, colour);
}

void sub_1A1610(Menu *menu)
{
    sub_79D60(0, -1, 0x32204, 15.0f, 0, sub_1A1510);
}

void sub_1A1630(Menu *menu)
{
    sub_77110(menu, 58);
}

void sub_1A1640(Menu *menu)
{
    sub_77110(menu, 71);
}

void sub_1A1650(Menu *menu)
{
    sub_77110(menu, 79);
}

void sub_1A1660(Menu *menu)
{
    sub_77110(menu, 109);
}

void sub_1A1670(Menu *menu)
{
    sub_77110(menu, 173);
}

void sub_1A1690(Menu *menu)
{
    sub_77110(menu, 207);
}

void sub_1A16B0(Menu *menu)
{
    sub_77110(menu, 212);
}

void sub_1A16D0(Menu *menu)
{
    sub_77110(menu, 219);
}

void sub_1A16F0(Menu *menu)
{
    sub_77110(menu, 245);
}

void sub_1A1710(Menu *menu)
{
    sub_77110(menu, 250);
}

void sub_1A1730(Menu *menu)
{
    sub_77110(menu, 355);
}

void sub_1A1750(Menu *menu)
{
    sub_77110(menu, 475);
}

void sub_1A1770(Menu *menu)
{
    sub_77110(menu, 521);
}

void sub_1A1790(Menu *menu)
{
    sub_77110(menu, 526);
}

void sub_1A17B0(Menu *menu)
{
    sub_77110(menu, 531);
}

void sub_1A17D0(Menu *menu)
{
    sub_77110(menu, 65);
}

void sub_1A17E0(Menu *menu)
{
    sub_32070();
    frontGoto(menu, 70);
}

void sub_1A1800(Menu *menu)
{
    if (*(int *)g_mapData == 0xC77667 && dword_762CBC)
        sub_79D60(sub_3D7B0(5), -1, 0x22C04, 0.0f, 0, 0);
}

void sub_1A1840(Menu *menu)
{
    sub_79B70(dword_7613E4, dword_74FE28);
}

void sub_1A1860(Menu *menu)
{
    frontGoto(menu, 69);
}

void sub_1A1870(Menu *menu)
{
    sub_372B0(menu);
}

void sub_1A1880(Menu *menu)
{
    sub_75B70(0x2000, 0, 60.0f, 0, sub_361710);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(49), -1, 0x32C04, 0.0f, 0, 0);
    sub_78540();
    sub_79D60(sub_3D7B0(862), 0, 0x32C00, 0.0f, sub_1A1870, 0);
    sub_79D60(sub_3D7B0(863), 1, 0x32C00, 0.0f, sub_361710, 0);
    sub_77110(menu, 1);
    sub_795B0(1.0f);
    sub_771D0(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_75E70();
}

void sub_1A1980(Menu *menu)
{
    dword_74FDF8 = 0.0f;
    sub_2ED7B0();
    sub_197C30();
}

void sub_1A19A0(Menu *menu, MenuItem *item, Rect *rect)
{
    sub_19B850(menu, item, rect);
}

/* the lines of the statistics: asked for, waited for, shown */
void sub_1A19B0(Menu *menu)
{
    switch (dword_756EC8) {
    case 0:
        sub_79D60(sub_3D7B0(6722), 0, 0x20004, 2.0f, 0, 0);
        sub_35F2A0(dword_756ECC, dword_4E8E8C);
        dword_756EC8 = 1;
        break;
    case 1:
        sub_79D60(0, 0, 0x30004, 5.0f, 0, sub_1A19A0);
        sub_78540();
        sub_35F300(&dword_756ED0, unk_7538A0);
        if (dword_756ED0 != -1) {
            int i;
            sub_780E0(50.0f, 0);
            for (i = 0; i < dword_756ED0; i++)
                sub_79D60(0, i, 0x10000, 3.0f, 0, sub_19A2F0);
            sub_781A0();
        } else {
            sub_780E0(50.0f, 0);
            sub_79D60(sub_3D7B0(6733), -1, 0x30004, 2.0f, 0, 0);
            sub_781A0();
        }
        sub_74A00(3, sub_3D7B0(81), 0, 0);
        sub_74A00(1, sub_3D7B0(6759), 0, 0);
        break;
    }
}

void sub_1A1B10(Menu *menu)
{
    if (!dword_75233C) {
        dword_7509E8 = 2;
        sub_79B70(dword_7613E4, off_4E8EA0);
    } else {
        sub_79B70(dword_7613E4, off_523870);
    }
}

void sub_1A1B50(Menu *menu)
{
    int i;
    for (i = 1; i <= 5; i++)
        sub_79D60(0, i, 0x11000, 2.5f, sub_19DA60, sub_19D930);
    sub_77110(menu, dword_4E9210);
}

/* an entry of the list of players met was chosen (guess) */
void sub_1A1BA0(Menu *menu)
{
    int n = (short)dword_750B0C;
    char *name;
    MenuOption *option;

    dword_74FA78 = unk_74FE78[n].id;
    name = unk_74FE78[n].name;
    strncpy(byte_752344, name, 55);
    if (menu->list && (option = menuGetCurrentOption(menu->list))) {
        if (dword_79094C > 100)
            menuSound(3358);
        if (option->value == 3)
            frontGoto(menu, 79);
        else if (option->value == 5) {
            if (!(unk_74FE78[n].flags & 4)) {
                sub_3A770(menu->player, name);
                unk_74FE78[n].flags |= 4;
            }
        }
    }
}

/* a member of the lobby was chosen */
void sub_1A1CA0(Menu *menu)
{
    LobbyMember *member = &dword_7973E0.members[(short)dword_750B0C];
    char *name;
    OnlineId *id = &member->id;
    MenuOption *option;

    dword_74FA78 = *id;
    name = member->name;
    strncpy(byte_752344, name, 55);
    if (menu->list && (option = menuGetCurrentOption(menu->list))) {
        if (dword_79094C > 100)
            menuSound(3358);
        if (option->value == 0)
            frontGoto(menu, 103);
        else if (option->value == 1)
            frontGoto(menu, 101);
        else if (option->value == 2) {
            dword_74FDF4 = 0;
            frontGoto(menu, 97);
        } else if (option->value == 3)
            frontGoto(menu, 79);
        else if (option->value == 4) {
            sub_19F800(name, 85);
            frontGoto(menu, 171);
        }
    }
}

/* the highlighted line of a list grows, the one before shrinks */
void sub_1A1DE0(Menu *menu)
{
    int item;

    if (dword_750A34 < 0.95f)
        dword_750A34 += (1.0f - dword_750A34) * 0.14285715f;
    if (dword_750A34 > 0.95f)
        dword_750A34 = 0.95f;
    if (menu->item == -1) {
        int line = (short)dword_750B0C;
        if (line == -1)
            line = menu->unk17C[1] - 2;
        sub_770E0(menu, line + 1);
    }
    item = menu->item;
    if (dword_750B0C != item) {
        dword_750918 = dword_750B0C;
        dword_750B0C = item;
        dword_750A34 = 0.0f;
    }
    if (menu->scroll < 0.0f)
        menu->scroll = 0.0f;
}

/* the same for a message to the whole lobby, opened from its list */
void sub_1A1E90(Menu *menu)
{
    OnlineId *own = sub_35E240(0);
    int i;

    memset(byte_752388, 0, sizeof(byte_752388));
    for (i = 0; i < dword_7973E0.count; i++) {
        LobbyMember *member = &dword_7973E0.members[i];
        if (ID64(&member->id) != ID64(own))
            sprintf(byte_752388, "%s@messaging.ea.com/%s", member->name, off_4777DC);
    }
    byte_752388[strlen(byte_752388)] = 0;
    dword_756EFC = 1;
    dword_750A30 = 85;
    dword_750A04 = 0;
    frontGoto(menu, 171);
}

/* the friend(?) of the highlighted line */
void sub_1A1F50(Menu *menu)
{
    sub_3BF10(&dword_750B18, &dword_7973E0.members[(short)dword_750B0C].id, 1);
}

void sub_1A1F70(Menu *menu)
{
    sub_3BAC0(&dword_750B18, &dword_7973E0.members[(short)dword_750B0C].id);
}

void sub_1A1F90(Menu *menu)
{
    if (dword_74FDF4)
        sub_3BAC0(&dword_750B18, sub_35E240(0));
    else
        sub_3BAC0(&dword_750B18, &dword_7973E0.members[(short)dword_750B0C].id);
}

/* a line of a list; 1 when it is the highlighted one */
int sub_1A1FD0(char *text, int id, int flags, void (*callback)(Menu *))
{
    if (id == dword_750B0C) {
        sub_79D60(text, id, 0x31020, dword_750A34 * 3.5f + 3.0f, callback, sub_19E970)->unk8C[2] = flags;
        sub_7D480(0x20400, 0.0f);
        return 1;
    }
    if (id == dword_750918) {
        sub_79D60(text, id, 0x31020, 6.5f - dword_750A34 * 4.0f, callback, sub_19E970)->unk8C[2] = flags;
        sub_7D480(0x20400, 0.0f);
        return 0;
    }
    sub_79D60(text, id, 0x31020, 3.0f, callback, sub_19E970)->unk8C[2] = flags;
    sub_7D480(0x20400, 0.0f);
    return 0;
}

/* a friend and what can be done with the highlighted one */
void sub_1A20A0(Menu *menu, Friend *friend)
{
    int shown;

    if (!(friend->flags & 4))
        shown = sub_1A1FD0(friend->text, friend->index, 8, sub_19F4A0);
    else
        shown = sub_1A1FD0(friend->text, friend->index, 0, sub_19F4A0);
    if (shown) {
        if (!friend->unk001)
            menuAddOptionValue((int)sub_3D7B0(7059), 7);
        else
            menuAddOptionValue((int)sub_3D7B0(7060), 8);
        if (sub_2FA00(0, 0, friend->name))
            menuAddOptionValue((int)sub_3D7B0(7610), 11);
        else
            menuAddOptionValue((int)sub_3D7B0(7061), 9);
        menuAddOptionValue((int)sub_3D7B0(6752), 10);
        menuAddOptionValue((int)sub_3D7B0(7062), 6);
    }
}

void sub_1A2170(Menu *menu)
{
    int count = sub_38F80();
    int i;

    sub_780E0(50.0f, 0);
    if (count == 0) {
        sub_74A00(0, sub_3D7B0(6810), 1, 0);
        sub_79D60(sub_3D7B0(7058), -1, 0x31004, 3.0f, 0, 0);
    } else
        sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    for (i = count - 1; i >= 0; i--) {
        Friend *friend = sub_38FD0(i);
        if (friend && !(friend->flags & 4))
            sub_1A20A0(menu, friend);
    }
    for (i = count - 1; i >= 0; i--) {
        Friend *friend = sub_38FD0(i);
        if (friend && (friend->flags & 4))
            sub_1A20A0(menu, friend);
    }
    sub_781A0();
    sub_71E20();
}

void sub_1A2270(Menu *menu)
{
    int i;

    sub_79D60(sub_3D7B0(7069), -1, 0x31006, 0.0f, 0, 0);
    sub_78540();
    sub_780E0(50.0f, 0);
    for (i = 0; i < dword_75232C; i++) {
        int flags = 0;
        if (unk_74FE78[i].flags & 4)
            flags = 4;
        if (sub_1A1FD0(unk_74FE78[i].name, i, flags, sub_1A1BA0)) {
            if (!(unk_74FE78[i].flags & 4) && !sub_39630(0, unk_74FE78[i].name) && strcmp(unk_74FE78[i].name, sub_31EF0(0)) != 0)
                menuAddOptionValue((int)sub_3D7B0(7031), 5);
        }
    }
    sub_781A0();
    sub_71E20();
}

void sub_1A2370(Menu *menu)
{
    sub_1A1DE0(menu);
    if (menuGetCurrentOption(menu->list))
        sub_74910(menu, 0, 0);
    else
        sub_74910(menu, 0, 1);
}

void sub_1A23B0(Menu *menu)
{
    int i;

    sub_79D60(sub_3D7B0(7036), -1, 0x31006, 0.0f, 0, 0);
    sub_78540();
    sub_780E0(36.0f, 0);
    for (i = 0; i < dword_7973D0; i++)
        if (sub_1A1FD0(unk_7991C9 + i * 1080, i, 0, sub_19E120))
            menuAddOptionValue((int)sub_3D7B0(7037), 5);
    sub_781A0();
    sub_78540();
    sub_79D60(sub_3D7B0(7038), -2, 0x30002, 0.0f, sub_19E180, 0);
}

/* the lobby: its members and what the host and the others can do (guess) */
void sub_1A2470(Menu *menu)
{
    int i;
    OnlineId *own = sub_35E240(0);
    int host = ID64(&dword_7973E0.leader) == ID64(own);
    int member = sub_2D840(&dword_7973E0, own, 0);
    int canInvite = sub_2D8D0(&dword_7973E0, own, 0);

    sub_79D60(dword_7973E0.name, -1, 0x31006, 0.0f, 0, 0);
    sub_78540();
    sub_780E0(40.0f, 0);
    for (i = 0; i < dword_7973E0.count; i++) {
        LobbyMember *m = &dword_7973E0.members[i];
        int self = ID64(own) == ID64(&m->id);
        int shown;
        if (ID64(&dword_7973E0.leader) == ID64(&m->id))
            shown = sub_1A1FD0(m->name, i, 512, sub_1A1CA0);
        else
            shown = sub_1A1FD0(m->name, i, 0, sub_1A1CA0);
        if (shown) {
            if (host) {
                if (m->kind == 1) {
                    menuAddOptionValue((int)sub_3D7B0(7042), 0);
                    menuAddOptionValue((int)sub_3D7B0(7043), 1);
                } else if (!self)
                    menuAddOptionValue((int)sub_3D7B0(7044), 2);
            }
            if (canInvite && !self)
                menuAddOptionValue((int)sub_3D7B0(7029), 4);
            menuAddOptionValue((int)sub_3D7B0(7035), 3);
        }
    }
    sub_781A0();
    sub_78540();
    if (host) {
        if (!netIsActive())
            sub_79D60(sub_3D7B0(7045), -2, 0x30002, 0.0f, sub_19E290, 0);
        if (!sub_31FE0() && canInvite)
            sub_79D60(sub_3D7B0(7046), -2, 0x30002, 0.0f, sub_1A1E90, 0);
    } else if (member)
        sub_79D60(sub_3D7B0(7047), -2, 0x30002, 0.0f, sub_19E2A0, 0);
    if (member) {
        if (!canInvite)
            sub_79D60(sub_3D7B0(7048), -2, 0x30006, 0.0f, 0, 0);
    } else {
        if (!netIsActive())
            sub_79D60(sub_3D7B0(7049), -2, 0x30002, 0.0f, sub_19E280, 0);
        sub_79D60(sub_3D7B0(7050), -2, 0x30002, 0.0f, sub_19E4E0, 0);
    }
    sub_71E20();
}
