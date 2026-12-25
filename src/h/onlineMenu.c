#include "online.h"
#include "menu.h"
#include "net.h"
#include "accounts.h"
#include "text.h"
#include "sound.h"
#include "draw.h"
#include "game.h"
#include "uicalls.h"
#include "system.h"
#include "maths.h"
#include "level.h"
#include "panels.h"
#include "texture.h"
#include "menucalls.h"
#include "netcalls.h"
#include "frontvars.h"
#include <math.h>
#include <string.h>
void  sub_361610(Menu *menu);

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

char *sub_35FCC0(int points)
{
    int i;

    for (i = 1; i < 10; i++)
        if (points < dword_545D1C[i].minimum)
            return sub_3D7B0(dword_545D1C[i].name);
    return sub_3D7B0(dword_545D6C);
}

int sub_35FD40(int player)
{
    return dword_545D70[player];
}

char *sub_35FD50(int player)
{
    if (dword_545D70[player] == -1)
        return 0;
    return byte_76BEC0[player];
}


int sub_35FD70(Menu *menu)
{
    if (dword_79094C == 101)
        return dword_545D80;
    return menu->player;
}

void sub_35FD90(Menu *menu)
{
    if (dword_545D80 != -1) {
        debugNull(sub_35FD70(menu));
        dword_545D70[sub_35FD70(menu)] = -1;
    }
}


/* the player an invitation or a report is about, one for each pad */
typedef struct ReportTarget {       /* 80 bytes */
    int   reason;                   /* 0x00 */
    int   unk04;
    OnlineId id;                    /* 0x08 */
    char  name[40];                 /* 0x20 */
    int   unk48, unk4C;             /* 0x48 menu to go back to */
} ReportTarget;
ASSERT_SIZE(ReportTarget, 80);

extern ReportTarget dword_773EE0[4];
extern int dword_76C0A4;                    /* last choice in the menu of a friend */
extern int dword_76BEB0, dword_76BEB8;       /* the line highlighted before, and now */
extern float dword_76C0AC;
extern void (*dword_76BEB4)(Menu *, int);    /* the message box: what to call, texts of the buttons, text */
extern char *dword_76C0A0, *dword_76C0A8;
extern char byte_76BFA0[256];
extern char byte_76BDB0[256];
extern int dword_756E54;
extern MenuDef off_545D84;

void  sub_3A7D0(int player, char *name);
void  sub_3A830(int player, char *name, int);
void  sub_3A890(int player, char *name);
void  sub_38AB0(int player, char *name);
void  sub_389C0(int player, char *name, int);
int   sub_38B90(int player, char *name);
char *sub_38C00(int player, char *name);
void  sub_38C20(int player, char *name, int *addr);
void  sub_38C50(int player, int friendIndex, OnlineId *id);
void  sub_38CB0(int player, char *name);
void  sub_357A0(int player, struct NetAddr *addr);
void  sub_35950(int player, struct NetAddr *addr);
void  sub_2F0440(Menu *menu);
void  sub_2F0500(Menu *menu);
int   sub_38BC0(int player, char *name);
void  sub_2EBB10(int text, int, void (*)(Menu *), void (*)(Menu *), int flags);
Menu *sub_2EFCF0(int player, MenuDef *def);
void  sub_2EFE80(Menu *menu);
void  sub_2EFD10(void);
void  sub_378B0(int player, OnlineId id, int reason, char *name);
short sub_19E960(void);
OnlineFriend *sub_35E1B0(int i);
void  sub_2FA10(int player, OnlineId id, int muted, char *name);

#define PLAYER(menu) sub_35FD70(menu)

/* confirms the request of a friend */
static void sub_35FDE0(Menu *menu)
{
    sub_3A830(PLAYER(menu), sub_35FD50(PLAYER(menu)), 1);
    dword_545D70[PLAYER(menu)] = -1;
}

void sub_35FE40(Menu *menu, int choice)
{
    switch (choice) {
    case 0:
        sub_3A830(PLAYER(menu), sub_35FD50(PLAYER(menu)), 0);
        dword_545D70[PLAYER(menu)] = -1;
        break;
    case 1:
        dword_545D70[PLAYER(menu)] = -1;
        break;
    }
    sub_7A7A0(menu);
}

static void sub_35FEC0(Menu *menu)
{
    sub_3A890(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
    dword_545D70[PLAYER(menu)] = -1;
}

void sub_35FF10(Menu *menu, int choice)
{
    switch (choice) {
    case 0:
        sub_38AB0(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
        dword_545D70[PLAYER(menu)] = -1;
        break;
    case 1:
        dword_545D70[PLAYER(menu)] = -1;
        break;
    }
    sub_7A7A0(menu);
}

void sub_35FF70(Menu *menu, int choice)
{
    switch (choice) {
    case 0:
        sub_3A7D0(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
        dword_545D70[PLAYER(menu)] = -1;
        break;
    case 1:
        dword_545D70[PLAYER(menu)] = -1;
        break;
    }
    sub_7A7A0(menu);
}

void sub_35FFD0(Menu *menu, int choice)
{
    switch (choice) {
    case 0:
        sub_3A830(PLAYER(menu), byte_76BEC0[PLAYER(menu)], 2);
        dword_545D70[PLAYER(menu)] = -1;
        break;
    case 1:
        dword_545D70[PLAYER(menu)] = -1;
        break;
    }
    sub_7A7A0(menu);
}

static void sub_360040(Menu *menu)
{
    if (dword_79094C > 100)
        sub_19F800(byte_76BEC0[PLAYER(menu)], 114);
    else
        sub_19F800(byte_76BEC0[PLAYER(menu)], 172);
    frontGoto(menu, 171);
}

char *sub_360090(void)
{
    return byte_76BDB0;
}

/* joins the game of a friend */
static void sub_3600A0(Menu *menu)
{
    int addr[2];                    /* a NetAddr, which only C++ files have (fesl.h) */
    int *mine;
    char *name;

    sub_38C20(PLAYER(menu), byte_76BEC0[PLAYER(menu)], addr);
    mine = (int *)sub_358D0();
    if (sub_38B90(PLAYER(menu), byte_76BEC0[PLAYER(menu)]) && !memcmp(mine, addr, 8)) {
        dword_545D70[PLAYER(menu)] = -1;
    } else {
        debugNull(PLAYER(menu));
        if (dword_79094C != 101) {
            if (sub_38B90(PLAYER(menu), byte_76BEC0[PLAYER(menu)])) {
                sub_35950(PLAYER(menu), (struct NetAddr *)addr);
                sub_65420();
                sub_2F0440(menu);
            } else {
                name = sub_38C00(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
                sub_38CB0(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
                if (!name)
                    sub_3D7F0(byte_76BDB0, sub_3D7B0(6868), "s", "");
                else
                    sub_3D7F0(byte_76BDB0, sub_3D7B0(6868), "s", name);
                sub_2F0500(menu);
            }
        } else if (sub_35910()) {
            sub_35950(PLAYER(menu), (struct NetAddr *)addr);
            frontGoto(menu, 138);
        } else if (sub_38B90(PLAYER(menu), byte_76BEC0[PLAYER(menu)])) {
            sub_3529A0();
            sub_357A0(PLAYER(menu), (struct NetAddr *)addr);
            sub_79B70(dword_7613E4, off_4E9824);
            frontGoto(menu, 136);
        } else {
            name = sub_38C00(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
            sub_38CB0(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
            sub_3D7F0(byte_76BDB0, sub_3D7B0(6868), "s", name);
            if (!name)
                sub_3D7F0(byte_76BDB0, sub_3D7B0(6868), "s", "");
            else
                sub_38CB0(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
            frontGoto(menu, 45);
        }
        dword_545D70[PLAYER(menu)] = -1;
    }
}

static void sub_360390(Menu *menu)
{
    int player = PLAYER(menu);
    int i = dword_545D70[player];
    OnlineId id;

    sub_38C50(player, i, &id);
    sub_195770(&id, sub_35FD50(player));
    dword_756E54 = i;
    frontGoto(menu, 79);
}

/* accepts the invitation of a friend */
static void sub_360400(Menu *menu)
{
    int addr[2] = { 0, 0 };         /* a NetAddr */
    int *mine;
    char *name;

    sub_389C0(PLAYER(menu), byte_76BEC0[PLAYER(menu)], 1);
    sub_38C20(PLAYER(menu), byte_76BEC0[PLAYER(menu)], addr);
    mine = (int *)sub_358D0();
    if (sub_38B90(PLAYER(menu), byte_76BEC0[PLAYER(menu)]) && !memcmp(mine, addr, 8)) {
        dword_545D70[PLAYER(menu)] = -1;
    } else {
        debugNull(PLAYER(menu));
        if (dword_79094C != 101) {
            if (sub_38BC0(PLAYER(menu), byte_76BEC0[PLAYER(menu)])) {
                sub_35950(PLAYER(menu), (struct NetAddr *)addr);
                sub_65420();
                sub_2F0440(menu);
            } else {
                name = sub_38C00(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
                if (!name)
                    sub_3D7F0(byte_76BDB0, sub_3D7B0(6868), "s", "");
                else
                    sub_3D7F0(byte_76BDB0, sub_3D7B0(6868), "s", name);
                sub_2F0500(menu);
            }
        } else if (sub_35910() && sub_38B90(PLAYER(menu), byte_76BEC0[PLAYER(menu)])) {
            sub_35950(PLAYER(menu), (struct NetAddr *)addr);
            frontGoto(menu, 138);
        } else if (sub_38BC0(PLAYER(menu), byte_76BEC0[PLAYER(menu)])) {
            sub_3529A0();
            sub_357A0(PLAYER(menu), (struct NetAddr *)addr);
            sub_79B70(dword_7613E4, off_4E9824);
            frontGoto(menu, 136);
        } else {
            name = sub_38C00(PLAYER(menu), byte_76BEC0[PLAYER(menu)]);
            if (!name)
                sub_3D7F0(byte_76BDB0, sub_3D7B0(6868), "s", "");
            else
                sub_3D7F0(byte_76BDB0, sub_3D7B0(6868), "s", name);
            frontGoto(menu, 45);
        }
        dword_545D70[PLAYER(menu)] = -1;
    }
}

static void sub_3606C0(Menu *menu)
{
    sub_389C0(PLAYER(menu), byte_76BEC0[PLAYER(menu)], 0);
    dword_545D70[PLAYER(menu)] = -1;
}

/* keeps the list in step with the highlighted line */
void sub_361410(Menu *menu)
{
    if (menu->list && menu->list->id != dword_76BEB8) {
        int id = menu->list->id;
        dword_76BEB0 = dword_76BEB8;
        dword_76BEB8 = id;
        dword_76C0AC = 0.0f;
    } else if (menu->list)
        sub_74910(menu, 0, 0);
    else
        sub_74910(menu, 0, 1);
    if (menu->scroll < 0.0f)
        menu->scroll = 0.0f;
}

/* "signed in as ..." in the middle of a rectangle */
void sub_361470(Menu *menu, int unused, float *rect)
{
    float cx = (rect[0] + rect[2]) * 0.5f;
    float cy = (rect[3] + rect[1]) * 0.5f;
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    char text[152];
    int x, y;

    sub_3D7F0(text, sub_3D7B0(7222), "s", sub_373A0(0));
    sub_19D70(1);
    textSetFont(21);
    sub_40A40(text, rect[2] - rect[0] - 40.0f, 0, 0);
    x = (int)(cx - textWidth(text) * 0.5f);
    y = (int)(cy - textHeight(text) * 0.5f);
    sub_42490(&x, &y, text, colour);
    textSetScale(1.0f, 1.0f, 1.0f);
}

/* a message box with two buttons */
void sub_3615A0(int player, char *text, char *yes, char *no, void (*callback)(Menu *, int))
{
    Menu *menu;

    strncpy(byte_76BFA0, text, 255);
    dword_76C0A8 = yes;
    dword_76C0A0 = no;
    dword_76BEB4 = callback;
    if (dword_79094C == 101)
        menu = sub_79B70(dword_7613E4, &off_545D84);
    else
        menu = sub_2EFCF0(player, &off_545D84);
    sub_78980(menu);
}

void sub_361610(Menu *menu)
{
    dword_76BEB4(menu, menu->item);
    dword_76BEB4 = 0;
}

/* screen: a question with two answers */
void sub_361630(Menu *menu)
{
    sub_75B70(0x1000000, sub_3D7B0(6744), 60.0f, sub_361610, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(byte_76BFA0, -1, 134148, 2.0f, 0, 0);
    sub_78540();
    sub_79D60(dword_76C0A8, 0, 0x20400, 0.0f, 0, 0);
    sub_79D60(dword_76C0A0, 1, 0x20400, 0.0f, 0, 0);
    sub_77110(menu, 1);
    sub_795F0();
    sub_771D0(dword_7BB1E8);
    menu->unk210 = 2.5f;
    sub_74A00(0, sub_3D7B0(7084), 0, 0);
}

void sub_361710(Menu *menu)
{
    sub_7A7A0(menu);
}

void sub_361720(Menu *menu)
{
    menu->unk210 = 2.5f;
}

/* sends a report about a player */
void sub_361740(Menu *menu, int choice)
{
    switch (choice) {
    case 0: {
        int player = menu->player;
        ReportTarget *t = &dword_773EE0[player];
        sub_378B0(player, t->id, t->reason, t->name);
        if (dword_79094C == 101)
            frontGoto(menu, 117);
        else
            sub_2EFE80(menu);
        break;
    }
    case 1:
        sub_7A7A0(menu);
        break;
    }
}

void sub_3617D0(Menu *menu)
{
    char text[512];

    dword_773EE0[0].reason = menu->list->id;
    sub_3D7F0(text, sub_3D7B0(6747), "ss", sub_379C0(menu->list->id, 0), dword_773EE0[0].name);
    sub_3615A0(menu->player, text, sub_3D7B0(6820), sub_3D7B0(6789), sub_361740);
}

void sub_361870(Menu *menu)
{
    int i;

    for (i = 0; i < 10; i++)
        sub_79D60(sub_379C0(i, 0), i, 0x10000, 0, sub_3617D0, 0);
}

/* mutes a player, or not any longer; from 16 on a member of the last game */
static void sub_3618A0(int i)
{
    OnlineId *id;
    char *name;
    int muted;

    if (i >= 16) {
        OnlineFriend *m = sub_35E1B0(i - 16);
        id = &m->id;
        name = m->name;
        muted = sub_2FA00(0, id, name);
    } else {
        id = sub_35E220(i);
        name = netPlayerName(i);
        muted = sub_2FA00(0, id, name);
    }
    if (muted)
        sub_2FA10(0, *id, 0, name);
    else
        sub_2FA10(0, *id, 1, name);
}

/* asks a player to be a friend */
static void sub_361920(int i)
{
    if (i >= 16)
        sub_3A770(0, sub_35E1B0(i - 16)->name);
    else
        sub_3A770(0, netPlayerName(i));
}

void sub_361950(char *name, OnlineId *id, int back)
{
    strncpy(dword_773EE0[0].name, name, 40);
    dword_773EE0[0].id = *id;
    dword_773EE0[0].unk48 = back;
}

int sub_3619B0(void)
{
    return dword_773EE0[0].unk48;
}

/* opens the reasons for a report */
void sub_3619C0(Menu *menu)
{
    int i = sub_19E960();
    OnlineId *id;
    char *name;

    if (i >= 16) {
        OnlineFriend *m = sub_35E1B0(i - 16);
        id = &m->id;
        name = m->name;
    } else {
        id = sub_35E220(i);
        name = netPlayerName(i);
    }
    sub_361950(name, id, 116);
    if (dword_79094C == 101)
        frontGoto(menu, 118);
    else
        sub_2EFD10();
}

void sub_361A20(Menu *menu) { sub_1A1DE0(menu); }

static void sub_361A30(Menu *menu)
{
    if (dword_79094C <= 100)
        sub_2EBB10(6061, -1, sub_360400, sub_361710, 0x80200);
    else
        sub_360400(menu);
}

static void sub_361A60(Menu *menu)
{
    char text[256];

    sub_3D7F0(text, sub_3D7B0(91), "s", byte_76BEC0[PLAYER(menu)]);
    sub_3615A0(menu->player, text, sub_3D7B0(6820), sub_3D7B0(6789), sub_35FE40);
}

static void sub_361AE0(Menu *menu)
{
    char text[256];

    sub_3D7F0(text, sub_3D7B0(6730), "s", byte_76BEC0[PLAYER(menu)]);
    sub_3615A0(menu->player, text, sub_3D7B0(6820), sub_3D7B0(6789), sub_35FF10);
}

static void sub_361B60(Menu *menu)
{
    char text[256];

    sub_3D7F0(text, sub_3D7B0(6731), "s", byte_76BEC0[PLAYER(menu)]);
    sub_3615A0(menu->player, text, sub_3D7B0(6820), sub_3D7B0(6789), sub_35FF70);
}

static void sub_361BE0(Menu *menu)
{
    char text[256];

    sub_3D7F0(text, sub_3D7B0(7320), "s", byte_76BEC0[PLAYER(menu)]);
    sub_3615A0(menu->player, text, sub_3D7B0(6820), sub_3D7B0(6789), sub_35FFD0);
}

/* choice in the menu of a player of the last game */
void sub_361C60(Menu *menu)
{
    int i = sub_19E960();
    MenuOption *option;

    if (menu->list && (option = menuGetCurrentOption(menu->list)) != 0) {
        if (option->value == 0)
            sub_35DAF0(i, 2);
        else if (option->value == 1) {
            if (sub_387D0(0) < 100)
                sub_361920(i);
            else
                frontGoto(menu, 219);
        } else if (option->value == 5) {
            char *name;
            if (i >= 16)
                name = sub_35E1B0(i - 16)->name;
            else
                name = netPlayerName(i);
            strcpy(byte_76BEC0[0], name);
            dword_545D80 = 0;
            sub_361B60(menu);
        } else if (option->value == 2 || option->value == 3)
            sub_3618A0(i);
        else if (option->value == 4)
            sub_3619C0(menu);
    }
}

/* choice in the menu of a friend */
void sub_362190(Menu *menu)
{
    MenuOption *option = menuGetCurrentOption(menu->list);

    dword_545D70[PLAYER(menu)] = menu->list->id;
    if (!option) {
        dword_76C0A4 = 0;
        return;
    }
    if (dword_79094C > 100) {
        SoundRequest sound;
        sub_45390(&sound);
        sound.id = 3358;
        sub_45820(&sound);
    }
    switch (option->value) {
    case 1: sub_35FDE0(menu); break;
    case 2: sub_361A60(menu); break;
    case 3: sub_361BE0(menu); break;
    case 4: sub_361B60(menu); break;
    case 5: sub_35FEC0(menu); break;
    case 6: sub_361A30(menu); break;
    case 7: sub_3606C0(menu); break;
    case 8: sub_361AE0(menu); break;
    case 9: sub_3600A0(menu); break;
    case 10: sub_360040(menu); break;
    case 11: {
        OnlineId none;
        memset(&none, 0, sizeof(none));
        sub_39440(0, none, byte_76BEC0[sub_35FD70(menu)]);
        break;
    }
    case 12: sub_360390(menu); break;
    }
    dword_76C0A4 = option->value;
}

extern char byte_773E60[128];               /* lines that are in the list already; the length is a guess */


/* seconds the game has run, as an angle that goes round once a second */
#define SECOND_ANGLE (((1.0f / dword_4E8CEC) * dword_7497A8) * 6.2831855f)

#define ALPHA(value) ((unsigned int)(value) & 0xFF)

/* the same strength in grey, half as bright (guess) */
static __forceinline unsigned int dimmed(unsigned int colour)
{
    float strength = (colour & 0xFF) * (1.0f / 255.0f);

    return (unsigned char)(strength * 127.0f) | 0x4F4F4F00;
}

/* where a text begins that stands in the middle between two edges */
static __forceinline int centred(char *text, float left, float right)
{
    float middle = (left + right) * 0.5f;

    return (int)(middle - textWidth(text) * 0.5f);
}

/* what he does, below his name, one line lower when the choices stand there */
static __forceinline void drawStatus(char *text, float left, Rect *rect, int *y, MenuOption *option, MenuItem *item, unsigned int colour)
{
    float scale = sub_409D0(text, rect->x1 - left - 40.0f, 0) * 0.9f;
    int x;

    if (option && dword_76BEB8 == item->id)
        *y += 25;
    textSetScale(scale, scale, 1.0f);
    x = centred(text, left, rect->x1);
    sub_42490(&x, y, text, colour);
    textSetScale(1.0f, 1.0f, 1.0f);
}

static __forceinline void drawDimmed(char *text, float left, Rect *rect, int *y, MenuOption *option, MenuItem *item, unsigned int colour)
{
    float room = rect->x1;
    float scale;
    int x;

    colour = dimmed(colour);
    scale = sub_409D0(text, room - left - 40.0f, 0) * 0.9f;

    if (option && dword_76BEB8 == item->id)
        *y += 25;
    textSetScale(scale, scale, 1.0f);
    x = centred(text, left, rect->x1);
    sub_42490(&x, y, text, colour);
    textSetScale(1.0f, 1.0f, 1.0f);
}

/* draws the line of a friend: whether he can be heard, what is between us, his name, the choices while it is highlighted, and what he does.
   NONMATCHING: one addition of the right edge of the second mark (0x360F57) stands two loads too early, 2 instructions of the same size; differential test INCOMPLETE (no conclusive run
   with seeds 1, 77, 5303); on 800 made-up valid records the same, 99% of the code run. The two grey values beside the choices: `(unsigned short)` gives the ftol2 and the `and 0xFF` of the original (the type is a guess) */
void sub_360710(Menu *menu, MenuItem *item, Rect *rect)
{
    float strength;
    unsigned int c;
    float middle;
    int player = sub_35FD70(menu);
    MenuOption *option = menuGetCurrentOption(item);
    FriendInfo f;
    OnlineId id;
    char text[128];
    int unk, x, y, iconX, iconY, voice, state, shown;
    unsigned int colour, textColour, shadow, choiceColour;
    unsigned int *colours;
    float left, lineY, from, to;

    sub_38830(0, &f, &unk, item->id);
    state = f.flags & 1 ? 0 : -1;
    voice = f.flags & 0x40 ? 7 : 6;
    colour = ALPHA(menu->alpha * 127.0f) | 0x7F7F7F00;
    x = (int)rect->x0 + 107;
    y = (int)rect->y0 + 5;
    colours = menu->colours;
    textColour = colourScaleAlpha(colours[0], menu->alpha);
    shadow = 0;
    iconX = (int)(rect->x0 + 10.0f);
    iconY = (int)((rect->y1 - rect->y0) * 0.5f + rect->y0 - 17.0f);
    sub_19D70(1);
    if (item->id == dword_76BEB8)
        sub_1EFB0((int)rect->x0, (int)rect->y0, (int)rect->x1, (int)rect->y1, (unsigned char)(dword_76C0AC * menu->alpha * 63.0f) | 0x4F1F1F00);
    sub_38C50(player, item->id, &id);
    if (sub_2FA00(player, &id, f.name))
        voice = 5;
    if (f.flags & 8)
        state = 3;
    else if (f.flags & 0x10)
        state = 1;
    else if (f.flags & 2)
        state = 4;
    else if (f.flags & 4)
        state = 2;
    if (f.flags & 1)
        sub_39090(voice, iconX, iconY, colour);
    iconX += 44;
    if (state >= 0)
        sub_39090(state, iconX, iconY, colour);
    iconX += 44;
    if (item == menu->list) {
        float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
        float pulse = (dword_7A38A0[(int)((seconds * 6.2831855f) * 325.94931f + 0.5f) & 0x7FF] + 1.0f) * 0.3f + 0.4f;
        float alpha = menu->alpha;

        textColour = colourScaleAlpha(colours[2], alpha * pulse);
        shadow = colourScaleAlpha(colours[3], alpha * pulse);
    }
    textSetFont(21);
    if (menu->list && item->id == menu->list->id)
        strncpy(byte_76BEC0[player], f.name, 55);
    left = (float)iconX;
    sub_40A40(f.name, rect->x1 - left - 10.0f, 0, 1);
    x = (int)((left + rect->x1) * 0.5f - textWidth(f.name) * 0.5f);
    if (item == menu->list)
        sub_41E30((float)x, (float)y, f.name, textColour, shadow);
    else
        sub_42490(&x, &y, f.name, textColour);
    textSetScale(1.0f, 1.0f, 1.0f);
    y = (int)(y + 25.0f);
    shown = 0;
    choiceColour = 0;
    from = 0.0f;
    to = 0.0f;
    lineY = (float)y;
    if (dword_76C0AC > 0.5f && dword_76BEB8 == item->id) {
        strength = (dword_76C0AC - 0.5f) * 2.0f;

        choiceColour = colourScaleAlpha(colour, ((float)sin(SECOND_ANGLE) * 0.35f + 0.65f) * strength);
        c = colourScaleAlpha(choiceColour, strength);
        if (option) {
            float start = rect->x0 + 82.0f;
            float width = rect->x1 - 30.0f - (start + 15.0f);
            float half = width * 0.5f;

            x = (int)(half + (start + 30.0f));
            sub_40A40(option->unk04, width, 0, 1);
            middle = (float)x;
            x = (int)(middle - textWidth(option->unk04) * 0.5f);
            from = (float)x;
            sub_42490(&x, &y, option->unk04, c);
            textSetScale(1.0f, 1.0f, 1.0f);
            shown = 1;
            to = (float)x;
        }
    } else if (dword_76C0AC < 0.5f && dword_76BEB0 == item->id) {
        strength = (0.5f - dword_76C0AC) * 2.0f;

        choiceColour = colourScaleAlpha(colour, ((float)sin(SECOND_ANGLE) * 0.35f + 0.65f) * strength);
        c = colourScaleAlpha(choiceColour, strength);
        if (option) {
            float start = rect->x0 + 82.0f;
            float width = rect->x1 - 30.0f - (start + 15.0f);
            float half = width * 0.5f;

            x = (int)(half + (start + 30.0f));
            sub_40A40(option->unk04, width, 0, 1);
            middle = (float)x;
            x = (int)(middle - textWidth(option->unk04) * 0.5f);
            from = (float)x;
            sub_42490(&x, &y, option->unk04, c);
            textSetScale(1.0f, 1.0f, 1.0f);
            to = (float)x;
        }
    }
    if (item->id == menu->item && dword_76BEB8 == item->id && shown) {
        int   size = (int)(flt_7E7264 - 4.0f);
        float edge = from - 4.0f - size;
        float bottom = size + lineY + 2.0f;

        if (item->numOptions > 1)
            sub_81B20(edge, lineY + 2.0f, edge + size, bottom, choiceColour);
        else
            sub_81B20(edge, lineY + 2.0f, edge + size, bottom, ((unsigned short)(menu->alpha * 127.0f) & 0xFF) | 0x28282800);
        if (item->numOptions > 1)
            sub_81AD0(to + 4.0f, lineY + 2.0f, size + to + 4.0f, bottom, choiceColour);
        else
            sub_81AD0(to + 4.0f, lineY + 2.0f, size + to + 4.0f, bottom, ((unsigned short)(menu->alpha * 127.0f) & 0xFF) | 0x28282800);
    }
    if (f.flags & 0x400) {
        sub_3D7F0(text, sub_3D7B0(6712), "s", f.unk40);
        drawStatus(text, left, rect, &y, option, item, textColour);
    } else if (f.flags & 1) {
        sub_3D7F0(text, sub_3D7B0(6710), "s", f.unk40);
        drawStatus(text, left, rect, &y, option, item, textColour);
    } else if (f.flags & 0x10) {
        char *what = sub_3D7B0(7609);

        drawDimmed(what, left, rect, &y, option, item, textColour);
    } else if (f.flags & 4) {
        char *what = sub_3D7B0(7608);

        drawDimmed(what, left, rect, &y, option, item, textColour);
    } else {
        char *what = sub_3D7B0(6711);

        drawDimmed(what, left, rect, &y, option, item, textColour);
    }
}

/* the line of a friend with the choices for him */
void sub_3623A0(Menu *menu, int i, FriendInfo *f, int player)
{
    float height;
    int addr[2];                    /* a NetAddr */
    int playing, same;

    if (byte_773E60[i])
        return;
    height = dword_76C0AC * 6.0f + 4.0f;
    byte_773E60[i] = 1;
    if (dword_76BEB8 == i)
        sub_79D60(f->name, i, 0x30020, height, sub_362190, sub_360710);
    else if (dword_76BEB0 == i)
        sub_79D60(f->name, i, 0x30020, 14.0f - height, sub_362190, sub_360710);
    else
        sub_79D60(f->name, i, 0x30020, 4.0f, sub_362190, sub_360710);
    sub_7D480(0x20400, 0.0f);
    if (dword_76BEB8 != i)
        return;
    addr[0] = 0;
    addr[1] = 0;
    same = 0;
    playing = sub_38B90(menu->player, f->name);
    sub_38C20(menu->player, f->name, addr);
    if (!memcmp(addr, sub_358D0(), 8))
        same = 1;
    if ((f->flags & 0x10) || (f->flags & 4)) {
        if (f->flags & 0x10) {
            menuAddOptionValue((int)sub_3D7B0(6734), 1);
            menuAddOptionValue((int)sub_3D7B0(6735), 2);
            menuAddOptionValue((int)sub_3D7B0(6736), 3);
        }
        if (f->flags & 4)
            menuAddOptionValue((int)sub_3D7B0(6737), 4);
    } else if (!same && sub_35910() && !(f->flags & 2))
        menuAddOptionValue((int)sub_3D7B0(6738), 5);
    if (f->flags & 8) {
        if (!same || !sub_35910())
            menuAddOptionValue((int)sub_3D7B0(6740), 6);
        menuAddOptionValue((int)sub_3D7B0(6741), 7);
    }
    if (f->flags & 2)
        menuAddOptionValue((int)sub_3D7B0(6742), 8);
    if ((f->flags & 0x20) && (!same || !playing) && ((addr[0] && addr[1]) || !playing))
        menuAddOptionValue((int)sub_3D7B0(6743), 9);
    if (!sub_31FE0() && !(f->flags & 0x14) && !sub_394A0(0, &f->id, f->name))
        menuAddOptionValue((int)sub_3D7B0(7029), 10);
    if (sub_394A0(0, &f->id, f->name))
        menuAddOptionValue((int)sub_3D7B0(7610), 11);
    if (dword_79094C > 100)
        menuAddOptionValue((int)sub_3D7B0(7035), 12);
    if (!(f->flags & 0x14))
        menuAddOptionValue((int)sub_3D7B0(6739), 4);
}

#define FRIENDS(flag) \
    if (sub_38830(player, &f, &unk, i) == 1 && (f.flags & (flag))) { \
        if (first == -1) \
            first = i; \
        sub_3623A0(menu, i, &f, player); \
    }

/* the list of friends: those who invite us first, then those who ask us, those we asked, players, people online and the rest */
void sub_362690(Menu *menu, int player)
{
    int count = sub_387D0(player);
    int first = -1;
    int unk;
    FriendInfo f;
    int i;

    if (dword_79094C == 101)
        dword_545D80 = player;
    if (dword_76C0AC < 0.95f)
        dword_76C0AC += (1.0f - dword_76C0AC) * (1.0f / 7.0f);
    if (dword_76C0AC > 0.95f)
        dword_76C0AC = 0.95f;
    sub_79D60(0, -1, 0x30004, 3.0f, 0, sub_361470);
    sub_78540();
    if (count == 0) {
        sub_780E0(50.0f, 0);
        sub_79D60(sub_3D7B0(6732), 0, 0x30004, 10.0f, 0, 0);
        sub_781A0();
    } else if (count == -1) {
        sub_780E0(50.0f, 0);
        sub_79D60(sub_3D7B0(6733), 0, 0x30004, 10.0f, 0, 0);
        sub_781A0();
        return;
    } else {
        sub_780E0(50.0f, 0);
        for (i = 0; i < count; i++) {
            int result = sub_38830(player, &f, &unk, i);

            byte_773E60[i] = 0;
            if (result == 1 && (f.flags & 8)) {
                if (first == -1)
                    first = i;
                sub_3623A0(menu, i, &f, player);
            }
        }
        for (i = 0; i < count; i++)
            FRIENDS(0x10)
        for (i = 0; i < count; i++)
            FRIENDS(4)
        for (i = 0; i < count; i++)
            FRIENDS(2)
        for (i = 0; i < count; i++)
            FRIENDS(1)
        for (i = 0; i < count; i++)
            if (sub_38830(player, &f, &unk, i) == 1) {
                if (first == -1)
                    first = i;
                sub_3623A0(menu, i, &f, player);
            }
        sub_781A0();
        if (!menu->list)
            sub_77110(menu, first);
    }
}

int   sub_395A0(int, char *name);
int   sub_1A1FD0(char *text, int id, int flags, void (*callback)(Menu *));   /* a line; 1 when it is the highlighted one (guess) */

/* the players of the match and those of the last game */
void sub_361D40(Menu *menu)
{
    int any = 0;
    int i;

    if (sub_35910()) {
        for (i = 0; i < 16; i++) {

            NetPlayer *p = &unk_777240[i];
            if ((p->flags & 1) && !sub_3560C0(p)) {
                int guest = unk_777240[i].guest > 0;
                OnlineId *id = sub_35E220(i);
                int flags, chosen;

                any = 1;
                flags = sub_395A0(0, netPlayerName(i)) ? 4 : 1;
                if (!guest) {
                    if (sub_2FA00(0, id, netPlayerName(i)))
                        flags |= 0x20;
                    else if (dword_774180[unk_777240[i].client->index].flags & 0x20)
                        flags |= 0x80;
                    if (sub_2FB90(i, 0))
                        flags |= 0x100;
                }
                chosen = sub_1A1FD0(netPlayerLabel(i), i, flags, sub_361C60);
                if ((dword_79094C == 101 && chosen && memcmp(sub_35E240(menu->player), sub_35E220(i), sizeof(OnlineId)))
                        || (dword_79094C != 101 && chosen && g_players[i].controller != menu->player)) {
                    int isGuest = unk_777240[i].guest > 0;
                    int local;

                    if (dword_79094C <= 100)
                        local = g_players[i].controller >= 0;
                    else
                        local = i < dword_5236C4;
                    if (sub_352880()) {
                        if (netIsHost() && !local)
                            menuAddOptionValue((int)sub_3D7B0(6749), 0);
                        if (!isGuest) {
                            if (!sub_39630(0, netPlayerName(i)))
                                menuAddOptionValue((int)sub_3D7B0(6750), 1);
                            else if (sub_395A0(0, netPlayerName(i)))
                                menuAddOptionValue((int)sub_3D7B0(6737), 5);
                            if (sub_2FA00(0, id, netPlayerName(i)))
                                menuAddOptionValue((int)sub_3D7B0(7076), 2);
                            else
                                menuAddOptionValue((int)sub_3D7B0(6751), 2);
                        }
                        menuAddOptionValue((int)sub_3D7B0(6752), 4);
                    }
                }
            }
        }
    }
    for (i = 0; i < 16; i++) {
        OnlineFriend *f = sub_35E1B0(i);

        if (f) {
            int flags = 0;

            if (!sub_35E2A0((Xuid *)&f->id)) {
                any = 1;
                if (sub_395A0(0, f->name))
                    flags = 4;
                if (sub_2FA00(0, &f->id, f->name))
                    flags |= 0x20;
                if (sub_1A1FD0((char *)f + 0x4A, i + 16, flags, sub_361C60) && sub_352880()) {
                    if (!(U8(f, 0x74) & 1)) {
                        if (!sub_39630(0, f->name))
                            menuAddOptionValue((int)sub_3D7B0(6750), 1);
                        else if (sub_395A0(0, f->name))
                            menuAddOptionValue((int)sub_3D7B0(6737), 5);
                        if (sub_2FA00(0, &f->id, f->name))
                            menuAddOptionValue((int)sub_3D7B0(7076), 2);
                        else
                            menuAddOptionValue((int)sub_3D7B0(6751), 2);
                    }
                    menuAddOptionValue((int)sub_3D7B0(6752), 4);
                }
            }
        }
    }
    if (!any) {
        sub_74A00(0, sub_3D7B0(6810), 1, 0);
        sub_79D60(sub_3D7B0(6753), 0, 0x30004, 0.0f, 0, 0);
    } else {
        sub_74A00(0, sub_3D7B0(6810), 0, 0);
        if (!menu->list)
            sub_770E0(menu, 0);
    }
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
}

extern int dword_5476A0, dword_5476A4;      /* the stick has been let go since the last step */

/* buttons of a pad, with the left stick as the four directions; each push counts once */
int sub_362B60(int pad)
{
    int buttons = 0;

    if (absf(sub_42970(pad, 2)) > 0.7f && dword_5476A0) {
        buttons = sub_42970(pad, 2) > 0.0f ? 4 : 8;
        dword_5476A0 = 0;
    }
    if (absf(sub_42970(pad, 2)) < 0.3f && !dword_5476A0)
        dword_5476A0 = 1;
    if (absf(sub_42970(pad, 1)) > 0.7f && dword_5476A4) {
        if (sub_42970(pad, 1) > 0.0f)
            buttons |= 2;
        else
            buttons |= 1;
        dword_5476A4 = 0;
    }
    if (absf(sub_42970(pad, 1)) < 0.3f && !dword_5476A4)
        dword_5476A4 = 1;
    return padGetButtons(pad) | buttons;
}

/* a ready-made match, 20 bytes */
typedef struct QuickMatch {
    int   stage;                    /* 0x00 place in the list of arcade stages */
    unsigned char rules;            /* 0x04 kind of game */
    int   minutes;                  /* 0x08 */
    int   goal;                     /* 0x0C */
    unsigned char flags;            /* 0x10 switches of the rules, one bit each */
} QuickMatch;
extern QuickMatch dword_545D98[16];


/* sets up one of the ready-made matches by chance */
void sub_3629B0(void)
{
    int n = (int)((syncRand() * 2.3283064e-10f) * 15.0f + 0.5f);
    GameSettings *settings;
    GameLimits *limits;

    frontVars.kind = onlineIsLive() ? 12 : 13;
    frontVars.setup.rules = dword_545D98[n].rules;
    frontVars.setup.mode = dword_4D1F78[frontVars.setup.rules].mode;
    frontVars.unk2C = dword_545D98[n].stage;
    frontVars.setup.stage = dword_4D2388[frontVars.unk2C].id;
    settings = sub_69640();
    limits = &settings->types[frontVars.setup.mode];
    frontVars.setup.unk60 = dword_545D98[n].minutes * dword_4E8CEC * 60;
    frontVars.setup.unk64 = 0;
    frontVars.setup.unk68 = 0;
    frontVars.setup.unk74 = 0;
    switch (frontVars.setup.rules) {
    case 9:
        settings->unk6AC = 1;
    case 7:
        frontVars.setup.unk74 = dword_545D98[n].goal;
        limits->unk10 = sub_2BE950();
        break;
    case 3:
    case 4:
    case 8:
    case 10:
    case 18:
        frontVars.setup.unk64 = dword_545D98[n].goal;
        break;
    case 5:
        frontVars.setup.unk68 = dword_545D98[n].goal;
        break;
    }
    limits->unk0C = sub_2BE890();
    limits->unk08 = sub_2BE8D0();
    if (dword_545D98[n].flags & 1)
        limits->unk00 = 1;
    else
        limits->unk00 = 0;
    if (dword_545D98[n].flags & 2)
        limits->unk04 = 1;
    else
        limits->unk04 = 0;
    if (dword_545D98[n].flags & 4)
        settings->unk020 = 1;
    else
        settings->unk020 = 0;
    if (dword_545D98[n].flags & 8)
        settings->unk018 = 2;
    else
        settings->unk018 = 1;
    if (dword_545D98[n].flags & 0x10)
        settings->unk000[2] = 0;
    else
        settings->unk000[2] = 1;
    sub_2D2C70();
}
