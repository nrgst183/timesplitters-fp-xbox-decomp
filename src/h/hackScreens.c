/* the screens of the computer terminals: what their items show and do. widget.c runs them */
#include "widget.h"
#include "sound.h"
#include "text.h"
#include "game.h"
#include "actors.h"
#include "menu.h"
#include "draw.h"
#include "level.h"
#include "texture.h"
#include "random.h"
#include "propcalls.h"
#include "uicalls.h"
#include <stdio.h>
#include <string.h>

struct PathNode *pathGetNode(int node);

extern int dword_76D288;

extern ScreenKind unk_548090, unk_5480A8, unk_5480C0, unk_5480D8, unk_5480F0, unk_548790, unk_5487A8, unk_5487C0, unk_5487D8;
extern ScreenKind unk_548E40, unk_548E5C, unk_76C8B4;
extern float dword_76D084;
static float dword_76D178;                                   /* seconds until the big gun can be used, -1 now, -2 not again */
extern int dword_75CCBC, dword_76D264, dword_76D284, dword_76D300;
extern ScreenCameraPos unk_548DD0[4];                       /* the name -1 is the last of each list */
void sub_36E460(ScreenState *screen, ScreenKind *kind, int *texts, Vec3 *pos, int atOnce);
void sub_37A730(int unused);

typedef struct TerminalChoice { int unk00, value; } TerminalChoice;

/* place of an item in whole numbers */
typedef struct ScreenRect { int x0, x1, y0, y1; } ScreenRect;

extern int   dword_76D080, dword_76D268, dword_76D310, dword_76CA38;
extern TextBox unk_773240, unk_7734C0, unk_773380, unk_773560, unk_7732E0, unk_772C40, unk_772CE0;
extern TextBox unk_773420, unk_772B60;
extern ScreenToggle dword_773000, unk_7730C0, unk_772E60, unk_772E00, dword_773060, unk_772EC0;    /* first computer: seven lines */
extern ScreenButton unk_772DC0;
extern ScreenToggle unk_7731E0, unk_773120, unk_773180, unk_772FA0, unk_772F20;     /* second one: five lines */
extern ScreenItem unk_76CA40[], unk_76D180[], unk_76D318[];
extern ScreenIcon unk_76C8D0[3], unk_76D128[3], unk_76C950[3], unk_76C9E8[3], unk_76D2A0[4];
extern ScreenIcon unk_76D0F0[2], dword_76D090[4], unk_76C9A0[3], unk_76C918[2];
extern ScreenMessage byte_548074, unk_548CD0[2];
static ScreenRect dword_548024 = { 64, 192, 64, 110 }, dword_548D04 = { 64, 192, 64, 110 };
extern int   dword_76C948;              /* text that is typed */
static int   dword_76D088, dword_76D30C;    /* it is complete */
extern int   dword_76CA30;              /* tick at which the recording began */
extern TextLog dword_547F20[3];         /* the logs; dword_76CA38 is 1 to 3 */
extern float dword_54878C;              /* seconds until the picture blinks */
extern float dword_54808C, dword_76D170, dword_76D07C;
extern int   dword_76C998, dword_76D120, dword_76D08C, dword_76D26C, dword_76D270, dword_76D274;
static int   dword_76D278;
extern ScreenCameraPos unk_5481F0[2], unk_548260[2], unk_548180[4], unk_548228[2], unk_548700[2];
extern TextLog dword_547EC8;
extern Prop *dword_76CA34;
extern ScreenButton unk_772C00, unk_772D80;
extern TerminalChoice unk_548CC0[2];
static ScreenItem *dword_76D290;        /* the item with the map(?) */
static ScreenState *dword_76D5C4;
static int   dword_76D28C, dword_548E58 = -10;
static float flt_76D294, flt_76D298, flt_76D304, flt_76D308, dword_76D27C, dword_76D280;    /* speed, how it changes, and the place */
extern ScreenCameraPos unk_548658[6];

void sub_212480(void);
void sub_364F30(float, float, float, float);
int  sub_21D80(int sound, float range, float volume, float unk08, Vec3 *pos);
int  sub_377810(ScreenState *screen);
void sub_264720(Prop *p);
void sub_264740(Prop *p);
void sub_362CC0(void);
void sub_362D00(int);
void debugNull();
int  sub_370EA0(int n, ScreenState *screen);
extern ScreenCameraPos unk_548738[3];

/* init of the ScreenSet at 0x547ABC: a kind of screen without texts */
void sub_372070(ScreenState *screen, Vec3 *pos)
{
    sub_36E460(screen, &unk_76C8B4, 0, pos, 1);
}

/* the item with a text that is typed, and a line that blinks when it is complete */
void sub_372090(ScreenState *screen, ScreenItem *item)
{
    sub_36E020(dword_548024.x0 + 15, dword_548024.y0 + 35, dword_548024.x0 + 120, dword_548024.y0 + 20);
    sub_36D520(screen, (float)(dword_548024.x0 + 17), (float)(dword_548024.y0 + 20));
    if (dword_76D088) {
        int old = textSetFont(26);

        if (dword_7DE318 & 0x20)
            sub_42190((float)(dword_548024.x0 + 15), (float)(dword_548024.y0 + 45), sub_3D7B0(4498), 0, 0);
        else
            sub_42190((float)(dword_548024.x0 + 15), (float)(dword_548024.y0 + 45), sub_3D7B0(4498), 0x7F17177F, 127);
        textSetFont(old);
    }
}

void sub_372190(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    int length = strlen(sub_3D7B0(dword_76C948));

    dword_548024.x0 = (int)item->x0;
    dword_548024.x1 = (int)item->x1;
    dword_548024.y0 = (int)item->y0;
    dword_548024.y1 = (int)item->y1;
    sub_36D3C0(screen, dword_76C948, pos);
    dword_76D088 = screen->numShown >= length;
}

/* a recording that is played: its time, or points while it is loaded */
void sub_372210(ScreenState *screen, ScreenItem *item)
{
    char text[100];
    int old = textSetFont(27);

    if (dword_76D080 >= 0) {
        int seconds = (dword_7DE318 - dword_76CA30) / dword_4E8CEC;

        if (seconds > 0) {
            seconds--;
            sprintf(text, "%s %d:%s%d", sub_3D7B0(4828), seconds / 60, seconds % 60 < 10 ? "0" : "", seconds % 60);
        } else {
            int i;

            strcpy(text, sub_3D7B0(4829));
            for (i = 0; i < ((dword_7DE318 >> 1) & 3); i++)
            {
                strcpy(&text[strlen(text)], ".");
            }
        }
    } else
        sprintf(text, "%s %s", sub_3D7B0(4828), sub_3D7B0(4830));
    sub_41DC0(item->x0 + 5.0f, item->y0 + 10.0f, text, 0x80808080);
    textSetFont(old);
}


void sub_372350(void)
{
    if (dword_76D080 >= 0) {
        sub_45460(dword_76D080);
        dword_76D080 = -1;
    }
}

void sub_372370(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    if (dword_76D080 >= 0 && !sub_45540(dword_76D080))
        dword_76D080 = -1;
}

void sub_3723A0(ScreenState *screen, ScreenItem *item)
{
    int old = textSetFont(27);
    char text[255] = "0 new messages in inbox";

    sub_41DC0(unk_773420.x0, unk_773420.y0, text, 0x80787800);
    sub_376F40(&unk_773420, screen);
    textSetFont(old);
}

void sub_372440(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    sub_377560(&unk_773420, item->x0 + 10.0f, item->y0 + 5.0f, item->x1 - 10.0f, item->y1 - 5.0f);
    sub_3772E0(&unk_773420, screen, event, &unk_773240);
}


void sub_3724C0(ScreenState *screen, ScreenItem *item)
{
    sub_376CB0(&unk_773240);
}

void sub_3724D0(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    sub_377560(&unk_773240, item->x0 + 10.0f, item->y0 + 5.0f, item->x1 - 10.0f, item->y1 - 5.0f);
    sub_376C80(&unk_773240, screen, event);
}

void sub_372550(ScreenState *screen, ScreenItem *item)
{
    sub_376960(&dword_547EC8, screen);
}


void sub_372570(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    dword_547EC8.x0 = (int)item->x0;
    dword_547EC8.x1 = (int)item->x1;
    dword_547EC8.y0 = (int)item->y0;
    dword_547EC8.y1 = (int)item->y1;
}

void sub_3725A0(ScreenState *screen, ScreenItem *item)
{
    sub_376CB0(&unk_7734C0);
}

void sub_3725B0(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    sub_377560(&unk_7734C0, item->x0 + 5.0f, item->y0 + 5.0f, item->x1, item->y1 - 5.0f);
    sub_376C80(&unk_7734C0, screen, event);
}


void sub_372610(ScreenState *screen, ScreenItem *item)
{
    if (item == sub_36CEE0(screen, 11))
        sub_376CB0(&unk_773380);
    else
        sub_376CB0(&unk_773560);
}

void sub_372650(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    if (item == sub_36CEE0(screen, 11)) {
        sub_377560(&unk_773380, item->x0 + 5.0f, item->y0 + 5.0f, item->x1, item->y1 - 5.0f);
        sub_376C80(&unk_773380, screen, event);
    } else {
        sub_377560(&unk_773560, item->x0 + 5.0f, item->y0 + 5.0f, item->x1, item->y1 - 5.0f);
        sub_376C80(&unk_773560, screen, event);
    }
}


void sub_372700(ScreenState *screen, ScreenItem *item)
{
    sub_376CB0(&unk_7732E0);
}

void sub_372710(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    Prop *prop = screen->prop;

    if (!sub_350C60())
        if (sub_468A0(&prop->sound228, sub_A5A60(prop), 5665, 1.0f, 6.0f, 1.0f, 0))
            prop->flags018 |= 0x40;
}

void sub_372760(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    sub_377560(&unk_7732E0, item->x0 + 5.0f, item->y0 + 5.0f, item->x1, item->y1 - 5.0f);
    sub_376C80(&unk_7732E0, screen, event);
}

void sub_3727C0(ScreenState *screen, ScreenItem *item)
{
    sub_376960(&dword_547F20[dword_76CA38 - 1], screen);
}

void sub_3727E0(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    dword_547F20[dword_76CA38 - 1].x0 = (int)item->x0;
    dword_547F20[dword_76CA38 - 1].x1 = (int)item->x1;
    dword_547F20[dword_76CA38 - 1].y0 = (int)item->y0;
    dword_547F20[dword_76CA38 - 1].y1 = (int)item->y1;
}

/* a picture that blinks, with a text above */
void sub_372820(ScreenState *screen, ScreenItem *item)
{
    int old = textSetFont(27);
    int id;
    float x;

    dword_54808C -= (1.0f / dword_4E8CEC) * dword_4E794C;
    if (dword_54808C <= 0.0f) {
        dword_54808C = 0.5f;
        dword_76D170 = (float)(dword_76D170 == 1.0f ? 0 : 1);
    }
    if (dword_76D170 == 1.0f)
        id = texGetId(871);
    else
        id = texGetId(872);
    sub_1ED50(id);
    sub_1B7B0(item->x0, item->y0, item->x1, item->y1, 0, g_texTable->info[id].height << 4, g_texTable->info[id].width << 4, 0, 0x7F7F7F7F);
    x = textWidth(sub_3D7B0(4770));
    x = (item->x1 - item->x0 - x) * 0.5f;
    sub_41DC0(item->x0 + x, item->y0 + 10.0f, sub_3D7B0(4770), 0x80808080);
    textSetFont(old);
}

void sub_372CD0(ScreenState *screen)
{
    sub_36CB50(unk_76CA40, screen, 7, 64.0f, 96.0f, 192.0f, 192.0f, 4772, 0, 0);
    sub_36CC10(sub_36CEE0(screen, 7), sub_372090, sub_372190, 0);
    sub_36CC30(sub_36CEE0(screen, 7), 3);
}

void sub_372D40(void)
{
    dword_76C948 = (int)((syncRand() * 2.3283064e-10f) * 2.0f + 0.5f) + 4492;
}

void sub_372D80(ScreenState *screen)
{
    ScreenItem *item;

    sub_36CB50(unk_76CA40, screen, 20, 10.0f, 15.0f, 248.0f, 248.0f, 4771, 0, 0);
    item = sub_36CEE0(screen, 20);
    sub_36CC30(item, 1);
    sub_36CC10(item, sub_372820, sub_372710, 0);
    sub_36CB50(unk_76CA40, screen, 17, 10.0f, 15.0f, 248.0f, 248.0f, 4753, 0, 0);
    item = sub_36CEE0(screen, 17);
    sub_36CC10(item, sub_372700, sub_372760, 0);
    memset(&unk_7732E0, 0, sizeof(TextBox));
    sub_376A50(&unk_7732E0, item, (int)(item->x0 + 5.0f), (int)(item->y0 + 5.0f), (int)item->x1, (int)(item->y1 - 5.0f), 4754, 26, 15);
    memset(&unk_773420, 0, sizeof(TextBox));
    memset(&unk_773240, 0, sizeof(TextBox));
    sub_36CB50(unk_76CA40, screen, 18, 5.0f, 20.0f, 250.0f, 100.0f, 4479, 0, 0);
    item = sub_36CEE0(screen, 18);
    sub_36CC10(item, sub_3723A0, sub_372440, 0);
    sub_376DA0(&unk_773420, item, (int)(item->x0 + 10.0f), (int)(item->y0 + 5.0f), (int)(item->x1 - 10.0f), (int)(item->y1 - 5.0f), 26, 15, 19);
    byte_548074.flags = byte_548074.unk00;
    sub_3775D0(&unk_773420, &byte_548074);
    sub_36CB50(unk_76CA40, screen, 19, 5.0f, 20.0f, 250.0f, 100.0f, 4479, 0, 0);
    item = sub_36CEE0(screen, 19);
    sub_36CC10(item, sub_3724C0, sub_3724D0, 0);
    sub_376A50(&unk_773240, item, (int)(item->x0 + 10.0f), (int)(item->y0 + 5.0f), (int)(item->x1 - 10.0f), (int)(item->y1 - 5.0f), 0, 26, 15);
    sub_36CC40(&unk_76C918[0], 25.0f, 25.0f, 879, 4479, 2);
    sub_36CC40(&unk_76C918[1], 65.0f, 25.0f, 882, 4753, 2);
    sub_36CB50(unk_76CA40, screen, 16, 16.0f, 32.0f, 140.0f, 100.0f, 4759, unk_76C918, 2);
    sub_36CC30(sub_36CEE0(screen, 16), 3);
}

void sub_372990(ScreenState *screen)
{
    ScreenItem *item;

    sub_36CC40(&unk_76D0F0[0], 25.0f, 25.0f, 884, 4757, 2);
    sub_36CC40(&unk_76D0F0[1], 65.0f, 25.0f, 888, 4768, 2);
    sub_36CB50(unk_76CA40, screen, 1, 20.0f, 120.0f, 180.0f, 170.0f, 4769, unk_76D0F0, 2);
    sub_36CC40(&dword_76D090[0], 25.0f, 25.0f, 885, 4825, 2);
    sub_36CC40(&dword_76D090[1], 65.0f, 25.0f, 890, 4762, 2);
    sub_36CC40(&dword_76D090[2], 25.0f, 65.0f, 886, 4826, 2);
    sub_36CC40(&dword_76D090[3], 65.0f, 65.0f, 887, 4745, 2);
    sub_36CB50(unk_76CA40, screen, 2, 100.0f, 40.0f, 250.0f, 128.0f, 4760, dword_76D090, 4);
    sub_36CB50(unk_76CA40, screen, 3, 10.0f, 170.0f, 200.0f, 230.0f, 4825, 0, 0);
    sub_36CC10(sub_36CEE0(screen, 3), sub_372550, sub_372570, 0);
    sub_36CB50(unk_76CA40, screen, 5, 10.0f, 170.0f, 200.0f, 230.0f, 4745, 0, 0);
    item = sub_36CEE0(screen, 5);
    sub_36CC10(item, sub_3725A0, sub_3725B0, 0);
    memset(&unk_7734C0, 0, sizeof(TextBox));
    sub_376A50(&unk_7734C0, item, (int)(item->x0 + 5.0f), (int)(item->y0 + 5.0f), (int)item->x1, (int)(item->y1 - 5.0f), 4746, 26, 15);
    sub_36CB50(unk_76CA40, screen, 4, 15.0f, 70.0f, 241.0f, 105.0f, 4826, 0, 0);
    sub_36CC10(sub_36CEE0(screen, 4), sub_372210, sub_372370, sub_372350);
    sub_36CB50(unk_76CA40, screen, 6, 125.0f, 52.0f, 225.0f, 120.0f, 4766, 0, 0);
    sub_36CC40(&unk_76C9A0[0], 25.0f, 25.0f, 889, 4769, 2);
    sub_36CC40(&unk_76C9A0[1], 65.0f, 25.0f, 883, 4760, 2);
    sub_36CC40(&unk_76C9A0[2], 105.0f, 25.0f, 877, 4766, 2);
    sub_36CB50(unk_76CA40, screen, 0, 16.0f, 32.0f, 150.0f, 90.0f, 4759, unk_76C9A0, 3);
    sub_36CC30(sub_36CEE0(screen, 0), 3);
}


void sub_373080(ScreenState *screen)
{
    ScreenItem *item;

    sub_36CC40(&unk_76C8D0[0], 25.0f, 25.0f, 887, 4779, 2);
    sub_36CC40(&unk_76C8D0[1], 65.0f, 25.0f, 887, 4783, 2);
    sub_36CC40(&unk_76C8D0[2], 105.0f, 25.0f, 887, 4787, 2);
    sub_36CB50(unk_76CA40, screen, 9, 10.0f, 170.0f, 200.0f, 230.0f, 4778, unk_76C8D0, 3);
    sub_36CB50(unk_76CA40, screen, 10, 22.0f, 110.0f, 240.0f, 230.0f, 4779, 0, 0);
    sub_36CC10(sub_36CEE0(screen, 10), sub_3727C0, sub_3727E0, 0);
    sub_36CB50(unk_76CA40, screen, 11, 22.0f, 110.0f, 240.0f, 230.0f, 4751, 0, 0);
    item = sub_36CEE0(screen, 11);
    sub_36CC10(item, sub_372610, sub_372650, 0);
    memset(&unk_773380, 0, sizeof(TextBox));
    sub_376A50(&unk_773380, item, (int)(item->x0 + 5.0f), (int)(item->y0 + 5.0f), (int)item->x1, (int)(item->y1 - 5.0f), 4752, 26, 15);
    sub_36CC40(&unk_76D128[0], 25.0f, 25.0f, 891, 4778, 2);
    sub_36CC40(&unk_76D128[2], 65.0f, 25.0f, 881, 4751, 2);
    sub_36CC40(&unk_76D128[1], 105.0f, 25.0f, 880, 4776, 2);
    sub_36CB50(unk_76CA40, screen, 8, 16.0f, 32.0f, 180.0f, 100.0f, 4775, unk_76D128, 3);
    sub_36CC30(sub_36CEE0(screen, 8), 3);
}

void sub_3732B0(ScreenState *screen)
{
    ScreenItem *item;

    sub_36CC40(&unk_76C950[0], 25.0f, 25.0f, 887, 4780, 2);
    sub_36CC40(&unk_76C950[1], 65.0f, 25.0f, 887, 4784, 2);
    sub_36CC40(&unk_76C950[2], 105.0f, 25.0f, 887, 4788, 2);
    sub_36CB50(unk_76CA40, screen, 13, 10.0f, 170.0f, 200.0f, 230.0f, 4778, unk_76C950, 3);
    sub_36CB50(unk_76CA40, screen, 14, 22.0f, 110.0f, 240.0f, 230.0f, 4779, 0, 0);
    sub_36CC10(sub_36CEE0(screen, 14), sub_3727C0, sub_3727E0, 0);
    sub_36CB50(unk_76CA40, screen, 15, 22.0f, 110.0f, 240.0f, 230.0f, 4751, 0, 0);
    item = sub_36CEE0(screen, 15);
    sub_36CC10(item, sub_372610, sub_372650, 0);
    memset(&unk_773560, 0, sizeof(TextBox));
    sub_376A50(&unk_773560, item, (int)(item->x0 + 5.0f), (int)(item->y0 + 5.0f), (int)item->x1, (int)(item->y1 - 5.0f), 4752, 26, 15);
    sub_36CC40(&unk_76C9E8[0], 25.0f, 25.0f, 891, 4777, 2);
    sub_36CC40(&unk_76C9E8[2], 65.0f, 25.0f, 881, 4750, 2);
    sub_36CC40(&unk_76C9E8[1], 105.0f, 25.0f, 880, 4776, 2);
    sub_36CB50(unk_76CA40, screen, 12, 16.0f, 32.0f, 180.0f, 100.0f, 4775, unk_76C9E8, 3);
    sub_36CC30(sub_36CEE0(screen, 12), 3);
}

void sub_3734E0(Prop *screen)
{
    dword_76CA34 = screen;
    screen->screen->unk20 = 0;
}

void sub_373500(void)
{
    dword_76CA34 = 0;
}

void sub_373510(void)
{
    if (dword_7DE30C == 7) {
        sub_212480();
        dword_7DE45C |= 0x10000;
        sub_67450(0);
    }
}

int sub_373540(int buttons)
{
    SoundRequest sound;

    if (!buttons) {
        sub_45390(&sound);
        sound.id = 1382;
        return sub_45820(&sound);
    }
    if (buttons & 1) {
        sub_45390(&sound);
        sound.id = 1380;
        return sub_45820(&sound);
    }
    sub_45390(&sound);
    sound.id = 1381;
    return sub_45820(&sound);
}

/* an icon was clicked: the number is that of its text */
void sub_373650(Prop *prop, int icon)
{
    ScreenState *screen = prop->screen;

    switch (icon) {
    case 4745:
        sub_370530(screen, 5);
        break;
    case 4479:
        sub_370530(screen, 18);
        break;
    case 4750:
        sub_370530(screen, 15);
        break;
    case 4753:
        sub_2274C0(0, 2.0f);
        sub_370530(screen, 17);
        dword_76C998 = 1;
        break;
    case 4751:
        sub_370530(screen, 11);
        break;
    case 4757:
        propDataClearFlags(sub_B2350('SCD1'), 2);
        sub_B2270(sub_B2350('SCD1'), 1);
        sub_2274C0(10, 0.0f);
        if (dword_7B0C7C)
            sub_12D350(dword_7B0C7C->controller, 2, sub_3D7B0(4758), 0.0f);
        sub_371780(unk_5481F0, screen);
        break;
    case 4769:
        sub_370530(screen, 1);
        break;
    case 4760:
        sub_370530(screen, 2);
        break;
    case 4766:
        sub_370530(screen, 6);
        break;
    case 4768:
        sub_371780(unk_548180, prop->screen);
        break;
    case 4762:
        sub_371780(unk_548260, prop->screen);
        break;
    case 4776:
        sub_377810(prop->screen);
        break;
    case 4825:
        sub_370530(screen, 3);
        break;
    case 4826:
        if (sub_370530(screen, 4)) {
            dword_76D080 = sub_21D80(sub_461C0(4827), 12.5f, 1.3f, 0.0f, &prop->pos);
            dword_76CA30 = dword_7DE318 - dword_4E8CEC;
        }
        break;
    case 4778:
        sub_370530(screen, 9);
        break;
    case 4777:
        sub_370530(screen, 13);
        break;
    case 4779:
        sub_36CEE0(screen, 10)->unk10 = 4779;
        sub_370530(screen, 10);
        dword_76CA38 = 1;
        break;
    case 4783:
        sub_36CEE0(screen, 10)->unk10 = 4783;
        sub_370530(screen, 10);
        dword_76CA38 = 2;
        break;
    case 4787:
        sub_36CEE0(screen, 10)->unk10 = 4787;
        sub_370530(screen, 10);
        dword_76CA38 = 3;
        break;
    case 4780:
        sub_36CEE0(screen, 14)->unk10 = 4779;
        sub_370530(screen, 14);
        dword_76CA38 = 1;
        break;
    case 4784:
        sub_36CEE0(screen, 14)->unk10 = 4783;
        sub_370530(screen, 14);
        dword_76CA38 = 2;
        break;
    case 4788:
        sub_36CEE0(screen, 14)->unk10 = 4787;
        sub_370530(screen, 14);
        dword_76CA38 = 3;
        break;
    }
}

/* after the message of icon 4753 was closed: opens a door, moves the prop ZLFT and counts down to a message */
void sub_373A00(ScreenState *screen, int event, Vec3 *pos)
{
    if (dword_76C998 && !sub_36E400(screen, 17) && !dword_76D120) {
        Prop *lift;
        void *data;

        sub_227650(3, 6.5f);
        sub_371780(unk_548228, screen);
        propDataClearFlags(sub_B2350('LTD1'), 2);
        sub_B2270(sub_B2350('LTD1'), 1);
        lift = propFindByName('ZLFT');
        lift->pos.x = -9.101978f;
        lift->pos.y = -32.182873f;
        lift->pos.z = 98.6495f;
        data = lift->data;
        S32(data, 0x38) = 0;
        S32(data, 8) = 4;
        dword_76D120 = 1;
        unk_5480C0.flags |= 1;
    }
    if (dword_76C998 && dword_76D120)
        dword_76D07C -= (1.0f / dword_4E8CEC) * dword_4E794C;
    if (dword_76D07C < 0.0f && !dword_76D08C) {
        sub_164310(4703, 256, 0);
        dword_76D08C = 1;
    }
}

void sub_373B60(ScreenState *screen, Vec3 *pos)
{
    switch (screen->setup->unk00) {
    case 'Lcp1':
        sub_36E460(screen, &unk_548090, 0, pos, 1);
        break;
    case 'Lcp2':
        sub_36E460(screen, &unk_5480A8, 0, pos, 1);
        break;
    case 'LCP3':
        sub_36E460(screen, &unk_5480C0, 0, pos, 1);
        break;
    case 'LCP4':
        sub_36E460(screen, &unk_5480D8, 0, pos, 1);
        if (byte_7DE455 == 10 && g_numPlayers > 1) {
            unk_547AF0[3].camera.pos.x = 23.52f;
            unk_547AF0[3].camera.pos.y = -34.72f;
            unk_547AF0[3].camera.pos.z = 79.96f;
            unk_547AF0[3].camera.rot.x = 0.9f;
            unk_547AF0[3].camera.rot.y = -0.23f;
            unk_547AF0[3].camera.rot.z = 0.36f;
        } else {
            unk_547AF0[3].camera.pos.x = 23.54f;
            unk_547AF0[3].camera.pos.y = -34.81f;
            unk_547AF0[3].camera.pos.z = 80.06f;
            unk_547AF0[3].camera.rot.x = 0.95f;
            unk_547AF0[3].camera.rot.y = -0.04f;
            unk_547AF0[3].camera.rot.z = 0.35f;
        }
        break;
    case 'LCP5':
        sub_36E460(screen, &unk_5480F0, 0, pos, 1);
        break;
    }
}

/* may he use the screen: 'LCP3' only from one path node, the others when nobody else does */
int sub_3739B0(Prop *screen, Prop *user)
{
    Chr *chr;

    if (screen->setup->unk00 != 'LCP3')
        return dword_76CA34 != screen;
    chr = user->chr;
    return sub_9A4C0(chr->node) == 1441;
}

/* 'LCP3' runs: when the time is over the bomb(?) goes off in 120 seconds */
void sub_3735C0(ScreenState *screen)
{
    if (screen->setup->unk00 == 'LCP3') {
        dword_76D084 -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_76D084 <= 0.0f) {
            dword_76D084 = 0.0f;
            sub_370D80(screen, 0);
            sub_370530(screen, 20);
            sub_462B0(3);
            sub_1446A0(120.0f, sub_373510, (void (*)(int))sub_373540);
            unk_5480C0.flags &= ~1;
        }
    }
}

void sub_373CF0(void)
{
    dword_76CA38 = 0;
    dword_76D120 = 0;
    dword_76CA34 = 0;
    dword_76C998 = 0;
    dword_76D08C = 0;
    dword_76D084 = 5.0f;
    dword_76D07C = 5.5f;
    unk_5480C0.flags &= ~1;
}

void sub_373D40(void)
{
    memset(unk_76CA40, 0, sizeof(ScreenItem));
    texLoad(871);
    texLoad(872);
    texLoad(873);
    texLoad(879);
    texLoad(877);
    texLoad(879);
    texLoad(880);
    texLoad(881);
    texLoad(882);
    texLoad(883);
    texLoad(884);
    texLoad(885);
    texLoad(886);
    texLoad(887);
    texLoad(888);
    texLoad(889);
    texLoad(890);
    texLoad(891);
}

/* the first computer: seven lines, and a picture that blinks instead of the sixth button when its line is off */
void sub_373FE0(ScreenState *screen, ScreenItem *item)
{
    int old = textSetFont(27);
    int colour = sub_36CF90();
    char *text = sub_3D7B0(4244);
    int width = (int)textWidth(text);
    int w = (int)(dword_773000.x1 - dword_773000.x0);

    textHeight(text);
    text = sub_3D7B0(4243);
    sub_40A40(text, (item->x1 - item->x0) * 0.5f, 0, 1);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 20.0f, text, colour);
    textSetScale(1.0f, 1.0f, 1.0f);
    text = sub_3D7B0(4244);
    sub_41DC0((w - width) * 0.5f + dword_773000.x0, item->y0 + 20.0f, text, colour);
    textSetFont(26);
    text = sub_3D7B0(4245);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 45.0f, text, colour);
    sub_36EA10(&dword_773000);
    sub_36ED00(&unk_772DC0);
    text = sub_3D7B0(4247);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 91.0f, text, colour);
    sub_36EA10(&unk_7730C0);
    text = sub_3D7B0(4248);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 114.0f, text, colour);
    sub_36EA10(&unk_772E60);
    text = sub_3D7B0(4249);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 137.0f, text, colour);
    sub_36EA10(&unk_772E00);
    text = sub_3D7B0(4250);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 160.0f, text, colour);
    sub_36EA10(&dword_773060);
    text = sub_3D7B0(4251);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 183.0f, text, colour);
    sub_36EA10(&unk_772EC0);
    textSetFont(old);
    if (!dword_773060.on && unk_772E00.on) {
        int id = texGetId(876);

        dword_54878C -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_54878C <= 0.0f)
            dword_54878C = 1.0f;
        else if (dword_54878C <= 0.5f) {
            sub_1ED50(id);
            sub_1B7B0(dword_773060.x0, dword_773060.y0, dword_773060.x1, dword_773060.y1, 0, g_texTable->info[id].height << 4,
                g_texTable->info[id].width << 4, 0, 0x7F7F7F7F);
        }
    }
}

/* the lines move with their item */
void sub_374390(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    float dx = item->x0 - item->homeX0;
    float dy = item->y0 - item->homeY0;

    sub_36E920(&dword_773000, dx, dy);
    sub_36EC40(&unk_772DC0, dx, dy);
    sub_36E920(&unk_7730C0, dx, dy);
    sub_36E920(&unk_772E60, dx, dy);
    sub_36E920(&unk_772E00, dx, dy);
    sub_36E920(&dword_773060, dx, dy);
    sub_36E920(&unk_772EC0, dx, dy);
}

/* the guns on the roof on and off */
void sub_374410(ScreenState *screen)
{
    Prop *list[7];
    int count = propGroupList('ROOF', list, 7);
    int i;

    for (i = 0; i < count; i++)
        sub_243AE0(list[i]->unit);
    sub_36E970(&dword_773000, 1, 1);
    sub_36EC90(&unk_772DC0, 1);
}

void sub_374470(ScreenState *screen)
{
    Prop *list[7];
    int count = propGroupList('ROOF', list, 7);
    int i;

    for (i = 0; i < count; i++)
        sub_243AB0(list[i]->unit);
    sub_36E970(&dword_773000, 0, 1);
    sub_36EC90(&unk_772DC0, 0);
}


void sub_3744D0(ScreenState *screen)
{
    sub_371780(unk_548658, screen);
    if (!dword_76D268) {
        sub_164310(4276, 256, 0);
        dword_76D268 = 1;
    }
}

void sub_374510(ScreenState *screen)
{
    Prop *list[4];
    int count = propGroupList('G101', list, 4);
    int i;

    for (i = 0; i < count; i++) {
        Unit *unit = list[i]->unit;

        if (sub_243040(unit->prop) && unit->state != 9)
            unit->state = 1;
    }
    sub_36E970(&unk_7730C0, 1, 1);
}

void sub_374580(ScreenState *screen)
{
    Prop *list[4];
    int count = propGroupList('G101', list, 4);
    int i;

    for (i = 0; i < count; i++) {
        Unit *unit = list[i]->unit;

        unit->state = 8;
    }
    sub_36E970(&unk_7730C0, 0, 1);
}

/* the beams of five groups; those whose source (models 1250 and 1251) is broken stay as they are */
void sub_3745D0(ScreenState *screen)
{
    Prop *list[5];
    int group, count, i, j;

    for (group = 0; group < 5; group++) {
        count = propGroupList('LAS1' + group, list, 5);
        for (i = 0; i < count; i++)
            if ((list[i]->modelNum == 1250 || list[i]->modelNum == 1251) && list[i]->health > 0.0f)
                for (j = 0; j < count; j++)
                    if (list[j]->modelNum == 1249) {
                        void *beam = list[j]->data;

                        if (beam) {
                            S32(beam, 4) = 0;
                            list[j]->flags018 |= 0x40;
                        }
                    }
    }
    sub_36E970(&unk_772E60, 1, 1);
}

void sub_3746A0(ScreenState *screen)
{
    Prop *list[5];
    int group, count, i, j;

    for (group = 0; group < 5; group++) {
        count = propGroupList('LAS1' + group, list, 5);
        for (i = 0; i < count; i++)
            if ((list[i]->modelNum == 1250 || list[i]->modelNum == 1251) && list[i]->health > 0.0f)
                for (j = 0; j < count; j++)
                    if (list[j]->modelNum == 1249) {
                        void *beam = list[j]->data;

                        if (beam) {
                            S32(beam, 4) = 2;
                            list[j]->flags018 |= 0x40;
                            F32(beam, 0xC) = 0.0f;
                        }
                    }
    }
    sub_36E970(&unk_772E60, 0, 1);
}

void sub_374840(ScreenState *screen)
{
    int i;

    sub_36E970(&unk_772E00, 1, 1);
    sub_36E970(&dword_773060, 1, 1);
    for (i = g_numPlayers; i < dword_74C37C; i++)
        if (dword_7A3580[i]->flags10 & 0x400000000000)
            sub_264720(dword_7A3580[i]->prop);
}

void sub_3748A0(ScreenState *screen)
{
    int i;

    sub_36E970(&unk_772E00, 0, 1);
    for (i = g_numPlayers; i < dword_74C37C; i++)
        if (dword_7A3580[i]->flags10 & 0x400000000000)
            sub_264740(dword_7A3580[i]->prop);
}


void sub_374900(ScreenState *screen)
{
    dword_772F80 = 0;
    sub_36E970(&dword_773060, 1, 1);
}

void sub_374920(ScreenState *screen)
{
    dword_772F80 = 0;
    if (!dword_76D270) {
        sub_164310(4284, 256, 0);
        dword_76D270 = 1;
    }
    sub_36E970(&dword_773060, 0, 1);
}

void sub_374970(ScreenState *screen)
{
    if (!dword_76D26C) {
        propDataClearFlags(sub_B2350('0001'), 2);
        sub_B2270(sub_B2350('0001'), 1);
        sub_371780(unk_548700, screen);
        sub_164310(4277, 256, 0);
        dword_76D26C = 1;
    }
    sub_36E970(&unk_772EC0, 1, 0);
}


void sub_3749F0(ScreenState *screen)
{
    sub_B2330(sub_B2350('0001'));
    propDataSetFlags(sub_B2350('0001'), 2);
    sub_36E970(&unk_772EC0, 0, 1);
}

void sub_374A30(ScreenState *screen, ScreenItem *item)
{
    int old = textSetFont(27);
    int colour = sub_36CF90();
    char *text;

    textSetFont(26);
    text = sub_3D7B0(4259);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 28.0f, text, colour);
    sub_36EA10(&unk_7731E0);
    text = sub_3D7B0(4261);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 51.0f, text, colour);
    sub_36EA10(&unk_773120);
    text = sub_3D7B0(4257);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 94.0f, text, colour);
    sub_36EA10(&unk_773180);
    text = sub_3D7B0(4258);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 117.0f, text, colour);
    sub_36EA10(&unk_772FA0);
    text = sub_3D7B0(4260);
    sub_41DC0(item->x0 + 20.0f, item->y0 + 140.0f, text, colour);
    sub_36EA10(&unk_772F20);
    textSetFont(old);
}

void sub_374BC0(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    float dx = item->x0 - item->homeX0;
    float dy = item->y0 - item->homeY0;

    sub_36E920(&unk_773180, dx, dy);
    sub_36E920(&unk_772FA0, dx, dy);
    sub_36E920(&unk_7731E0, dx, dy);
    sub_36E920(&unk_772F20, dx, dy);
    sub_36E920(&unk_773120, dx, dy);
}


void sub_374C30(ScreenState *screen)
{
    Prop *object = sub_B2350('CDWD');

    propDataSetFlags(object, 0x4000);
    propDataClearFlags(object, 2);
    sub_B2270(object, 1);
}

void sub_374C60(ScreenState *screen)
{
    int i;

    sub_36E970(&unk_773120, 1, 1);
    for (i = g_numPlayers; i < dword_74C37C; i++)
        if (dword_7A3580[i]->flags10 & 0x400000000000)
            sub_264720(dword_7A3580[i]->prop);
}

void sub_374CC0(ScreenState *screen)
{
    int i;

    sub_36E970(&unk_773120, 0, 1);
    for (i = g_numPlayers; i < dword_74C37C; i++)
        if (dword_7A3580[i]->flags10 & 0x400000000000)
            sub_264740(dword_7A3580[i]->prop);
}

void sub_374D20(ScreenState *screen)
{
    ScreenItem *item;
    float rect[4];

    sub_36CB50(unk_76D180, screen, 0, 10.0f, 25.0f, 240.0f, 250.0f, 4242, 0, 0);
    item = sub_36CEE0(screen, 0);
    sub_36CC30(item, 7);
    sub_36CC10(item, sub_373FE0, sub_374390, 0);
    rect[0] = 130.0f;
    rect[1] = 65.0f;
    rect[2] = 220.0f;
    rect[3] = 85.0f;
    sub_36E8C0(&dword_773000, rect, 4252, 4253, sub_374410, sub_374470, 874, 875);
    sub_36E970(&dword_773000, 1, 1);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36EBE0(&unk_772DC0, rect, 4246, sub_3744D0, 875);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_7730C0, rect, 4252, 4253, sub_374510, sub_374580, 874, 875);
    sub_36E970(&unk_7730C0, 1, 1);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_772E60, rect, 4252, 4253, sub_3745D0, sub_3746A0, 874, 875);
    sub_36E970(&unk_772E60, 1, 1);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_772E00, rect, 4252, 4253, sub_374840, sub_3748A0, 874, 875);
    sub_36E970(&unk_772E00, 1, 1);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&dword_773060, rect, 4252, 4253, sub_374900, sub_374920, 874, 875);
    sub_36E970(&dword_773060, 1, 1);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_772EC0, rect, 4254, 4255, sub_374970, sub_3749F0, 874, 875);
    sub_36E970(&unk_772EC0, 0, 1);
    dword_772F80 = 1;
}

void sub_375040(ScreenState *screen, int event, Vec3 *pos)
{
    int need = 0;
    int have = sub_25F370('RSEC', &need);

    if (need && have == need) {
        sub_36E970(&unk_772E00, 0, 0);
        sub_36E970(&dword_773060, 0, 0);
    } else if (!unk_772E00.on)
        sub_36E970(&dword_773060, 0, 0);
    sub_36E990(&dword_773000, screen, event);
    sub_36ECA0(&unk_772DC0, screen, event);
    sub_36E990(&unk_7730C0, screen, event);
    sub_36E990(&unk_772E60, screen, event);
    sub_36E990(&unk_772E00, screen, event);
    sub_36E990(&dword_773060, screen, event);
    sub_36E990(&unk_772EC0, screen, event);
}

void sub_375110(ScreenState *screen)
{
    ScreenItem *item;
    float rect[4];

    sub_36CB50(unk_76D180, screen, 1, 10.0f, 25.0f, 240.0f, 250.0f, 4256, 0, 0);
    item = sub_36CEE0(screen, 1);
    sub_36CC30(item, 7);
    sub_36CC10(item, sub_374A30, sub_374BC0, 0);
    rect[0] = 140.0f;
    rect[1] = 50.0f;
    rect[2] = 220.0f;
    rect[3] = 70.0f;
    sub_36E8C0(&unk_7731E0, rect, 4268, 4269, sub_374C30, 0, 874, 875);
    sub_36E970(&unk_7731E0, 0, 1);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_773120, rect, 4252, 4253, sub_374C60, sub_374CC0, 874, 875);
    sub_36E970(&unk_773120, 1, 1);
    rect[1] += 43.0f;
    rect[3] += 43.0f;
    sub_36E8C0(&unk_773180, rect, 4262, 4263, 0, 0, 0, 0);
    sub_36E970(&unk_773180, 0, 0);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_772FA0, rect, 4264, 4265, 0, 0, 0, 0);
    sub_36E970(&unk_772FA0, 1, 0);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_772F20, rect, 4266, 4269, 0, 0, 0, 0);
    sub_36E970(&unk_772F20, 0, 1);
}

void sub_375350(ScreenState *screen)
{
    ScreenItem *item;
    float rect[4];

    dword_76D274 = 0;
    sub_36CB50(unk_76D180, screen, 2, 10.0f, 25.0f, 240.0f, 250.0f, 4256, 0, 0);
    item = sub_36CEE0(screen, 2);
    sub_36CC30(item, 7);
    sub_36CC10(item, sub_374A30, sub_374BC0, 0);
    rect[0] = 140.0f;
    rect[1] = 50.0f;
    rect[2] = 220.0f;
    rect[3] = 70.0f;
    sub_36E8C0(&unk_7731E0, rect, 4268, 4269, sub_374C30, 0, 874, 875);
    sub_36E970(&unk_7731E0, 0, 1);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_773120, rect, 4252, 4253, sub_374C60, sub_374CC0, 874, 875);
    sub_36E970(&unk_773120, 1, 1);
    rect[1] += 43.0f;
    rect[3] += 43.0f;
    sub_36E8C0(&unk_773180, rect, 4262, 4263, 0, 0, 0, 0);
    sub_36E970(&unk_773180, 0, 0);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_772FA0, rect, 4264, 4265, 0, 0, 0, 0);
    sub_36E970(&unk_772FA0, 1, 0);
    rect[1] += 23.0f;
    rect[3] += 23.0f;
    sub_36E8C0(&unk_772F20, rect, 4266, 4269, 0, 0, 0, 0);
    sub_36E970(&unk_772F20, 0, 1);
}

/* does the character stand for one of the four character ids of the level? */
static __inline int chrIsOf(Chr *chr, int id)
{
    return chr && chr->def && chr->def->team == id;
}

void sub_3755A0(ScreenState *screen, int event, Vec3 *pos)
{
    Door *door = sub_B2350('0012')->door;
    int guard = 0;
    int found = 0;
    int i;

    if (dword_78DB94)
        sub_36E970(&unk_772F20, 1, 0);
    else
        sub_36E970(&unk_772F20, 0, 0);
    if (door->flags & 2)
        sub_36E970(&unk_772FA0, 1, 0);
    else
        sub_36E970(&unk_772FA0, 0, 0);
    sub_36E990(&unk_7731E0, screen, event);
    sub_36E990(&unk_773120, screen, event);
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        found = chrIsOf(dword_7A3580[i], 'TPCB');
        if (chrIsOf(dword_7A3580[i], 'CR01'))
            guard = 1;
    }
    if (!guard)
        sub_36E970(&unk_773120, 0, 0);
    if (!found)
        sub_36E970(&unk_7731E0, 0, 1);
    else
        sub_36E970(&unk_7731E0, 1, 0);
    if (!dword_76D274 && !sub_36DBD0(screen)) {
        sub_164310(4379, 256, 0);
        dword_76D274 = 1;
    }
}

/* the screen NFC4 is switched off, and the characters with flag 4 go */
void sub_3757E0(void)
{
    Prop *prop = propFindByName('NFC4');
    int i;

    if (prop->screen->type)
        sub_370D80(prop->screen, 0);
    sub_36CF10(prop);
    prop->flags &= ~4;
    for (i = g_numPlayers; i < g_numPlayers + dword_7A2958; i++)
        if (g_chrs[i].prop && (g_chrs[i].flags2C & 4))
            sub_15C3D0(g_chrs[i].prop);
}


void sub_375870(ScreenState *screen, Vec3 *pos)
{
    if (screen->setup->model == 1265) {
        sub_36E460(screen, &unk_548790, 0, pos, 1);
        return;
    }
    switch (screen->setup->unk00) {
    case 'NF1C':
        sub_36E460(screen, &unk_548790, 0, pos, 1);
        break;
    case 'NFC2':
        sub_36E460(screen, &unk_5487A8, 0, pos, 1);
        break;
    case 'NFC3':
        sub_36E460(screen, &unk_5487C0, 0, pos, 1);
        break;
    case 'NFC4':
        sub_36E460(screen, &unk_5487D8, 0, pos, 1);
        break;
    }
}

/* the screen of the big gun: 'NFC4' counts down, then the player takes hold of the gun, or lets it go when objective 2 is done */
void sub_373E10(ScreenState *screen)
{
    if (screen->setup->unk00 == 'NFC4' && dword_76D178 != -1.0f && dword_76D178 != -2.0f) {
        dword_76D178 -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_76D178 <= 0.0f) {
            debugNull();
            sub_370EA0(screen->view.index + 1, screen);
            sub_243AE0(screen->view.current);
            dword_76D178 = -1.0f;
        } else if (dword_76D178 < 2.0f) {
            sub_243AB0(screen->view.current);
        }
    }
    if (dword_76D178 == -1.0f) {
        if (sub_2273C0(2)) {
            Chr *chr = screen->player->prop->chr;
            Unit *gun = propDataByName('AGUN');

            dword_76D178 = -2.0f;
            playerSetState(screen->player, 0x2000);
            chr->unkC14 = 0;
            gun->unkD8 = 0;
            gun->unkDC = 0.0f;
            gun->prop->flags &= ~0x4000000;
        } else if (dword_76D178 == -1.0f) {
            Unit *gun = propDataByName('AGUN');

            if (sub_36CF00(screen->player)) {
                Chr *chr = screen->player->prop->chr;

                playerSetState(screen->player, 0x80);
                screen->player->flags |= 0x80;
                chr->unkC14 = gun->prop;
                gun->unkD8 = screen->player->prop;
                gun->unkDC = 0.0f;
                gun->prop->flags |= 0x4000000;
            }
        }
    }
}

/* the screen of the big gun is left alone: he takes hold of the gun, or the gun is switched off; the enemies that are not in rooms of kind 15 go */
void sub_3756E0(Prop *prop)
{
    ScreenState *screen = prop->screen;
    int i;

    if (dword_76D178 == -1.0f) {
        Unit *gun = propDataByName('AGUN');
        Chr *chr = screen->player->prop->chr;

        playerSetState(screen->player, 0x80);
        screen->player->flags |= 0x80;
        chr->unkC14 = gun->prop;
        gun->unkD8 = screen->player->prop;
        gun->unkDC = 0.0f;
        gun->prop->flags |= 0x4000000;
    } else {
        sub_371780(unk_548738, screen);
        sub_243AE0(screen->view.current);
        sub_2274C0(7, 0.0f);
    }
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];

        if (sub_9C590(sub_9D4A0(pathGetNode(chr->node))) != 15 && sub_15C390(chr->prop))
            i--;
    }
}

void sub_375900(void)
{
    dword_76D264 = 0;
    dword_76D178 = 17.0f;
    dword_76D268 = 0;
    dword_76D26C = 0;
    dword_76D270 = 0;
}

void sub_375930(void)
{
    memset(unk_76D180, 0, sizeof(ScreenItem));
    texLoad(874);
    texLoad(875);
    texLoad(876);
}

/* the player leaves his screen, and the next of the objectives 11, 7 and 9 is done */
void sub_3764D0(void)
{
    if (dword_7B0C7C && dword_7B0C7C->state == 0x2000)
        sub_36CF10(sub_36CF00(dword_7B0C7C));
    if (!sub_2273C0(11)) {
        sub_2274C0(11, 0.0f);
        sub_362D00(2);
    } else {
        if (!sub_2273C0(7))
            sub_2274C0(7, 0.0f);
        else
            sub_2274C0(9, 0.0f);
        sub_362D00(5);
    }
}

void sub_375970(ScreenState *screen, ScreenItem *item)
{
    int old;

    sub_376CB0(&unk_772C40);
    old = textSetFont(26);
    sub_36ED00(&unk_772D80);
    sub_36ED00(&unk_772C00);
    textSetFont(old);
}

void sub_3759B0(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    float dx = item->x0 - item->homeX0;
    float dy = item->y0 - item->homeY0;

    sub_377560(&unk_772C40, item->x0 + 20.0f, item->y0 + 20.0f, item->x1 - 20.0f, item->y1 - 35.0f - 5.0f);
    sub_36EC40(&unk_772D80, dx, dy);
    sub_36EC40(&unk_772C00, dx, dy);
    sub_376C80(&unk_772C40, screen, event);
}


void sub_375A60(ScreenState *screen)
{
    if (--dword_76D310 < 0)
        dword_76D310 = 1;
    sub_376BA0(&unk_772C40, unk_548CC0[dword_76D310].value);
}

void sub_375A90(ScreenState *screen)
{
    if (++dword_76D310 > 1)
        dword_76D310 = 0;
    sub_376BA0(&unk_772C40, unk_548CC0[dword_76D310].value);
}

void sub_375AC0(ScreenState *screen, ScreenItem *item)
{
    int old = textSetFont(27);
    char text[255] = "0 new messages in inbox";

    sub_41DC0(unk_772B60.x0, unk_772B60.y0, text, 0x80787800);
    sub_376F40(&unk_772B60, screen);
    textSetFont(old);
}

void sub_375B60(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    sub_377560(&unk_772B60, item->x0 + 20.0f, item->y0 + 15.0f, item->x1 - 25.0f, item->y1 - 20.0f);
    sub_3772E0(&unk_772B60, screen, event, &unk_772CE0);
}


void sub_375BE0(ScreenState *screen, ScreenItem *item)
{
    sub_376CB0(&unk_772CE0);
}

void sub_375BF0(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    sub_377560(&unk_772CE0, item->x0 + 20.0f, item->y0 + 15.0f, item->x1 - 25.0f, item->y1 - 20.0f);
    sub_376C80(&unk_772CE0, screen, event);
}

/* the same as sub_372090 for the next kind of screen */
void sub_375C70(ScreenState *screen, ScreenItem *item)
{
    sub_36E020(dword_548D04.x0 + 15, dword_548D04.y0 + 35, dword_548D04.x0 + 120, dword_548D04.y0 + 20);
    sub_36D520(screen, (float)(dword_548D04.x0 + 17), (float)(dword_548D04.y0 + 20));
    if (dword_76D30C) {
        int old = textSetFont(26);

        if (dword_7DE318 & 0x20)
            sub_42190((float)(dword_548D04.x0 + 15), (float)(dword_548D04.y0 + 45), sub_3D7B0(4498), 0, 0);
        else
            sub_42190((float)(dword_548D04.x0 + 15), (float)(dword_548D04.y0 + 45), sub_3D7B0(4498), 0x7F17177F, 127);
        textSetFont(old);
    }
}


void sub_375D70(Prop *prop, int event)
{
    ScreenState *screen = FIELD(ScreenState *, prop, 0x7C);

    switch (event) {
    case 4751:
        sub_370530(screen, 1);
        break;
    case 4487:
        sub_371780(unk_548DD0, screen);
        dword_7B0C7C = screen->player;
        sub_37A730(0);
        dword_76D284 = 1;
        break;
    case 4479:
        sub_370530(screen, 2);
        break;
    }
}

void sub_375DE0(ScreenState *screen)
{
    ScreenItem *item;
    ScreenMessage *message;
    int i;

    memset(&unk_772C40, 0, sizeof(TextBox));
    memset(&unk_772B60, 0, sizeof(TextBox));
    memset(&unk_772CE0, 0, sizeof(TextBox));
    sub_36CB50(unk_76D318, screen, 1, 5.0f, 20.0f, 200.0f, 162.0f, 4769, 0, 0);
    item = sub_36CEE0(screen, 1);
    sub_36CC10(item, sub_375970, sub_3759B0, 0);
    sub_376A50(&unk_772C40, item, (int)(item->x0 + 79.0f), (int)(item->y0 + 5.0f), (int)(item->x1 - 10.0f), (int)(item->y1 - 30.0f - 5.0f),
        unk_548CC0[dword_76D310].value, 26, 15);
    {                                               /* two buttons beside each other */
        float rect[4];

        rect[0] = item->x0 + 20.0f;
        rect[1] = item->y1 - 5.0f - 35.0f;
        rect[2] = item->x0 + 80.0f;
        rect[3] = item->y1 - 20.0f;
        sub_36EBE0(&unk_772C00, rect, 4476, sub_375A60, 875);
        rect[0] += 60.0f;
        rect[2] += 50.0f;
        sub_36EBE0(&unk_772D80, rect, 4475, sub_375A90, 875);
    }
    sub_36CB50(unk_76D318, screen, 2, 5.0f, 20.0f, 250.0f, 150.0f, 4479, 0, 0);
    item = sub_36CEE0(screen, 2);
    sub_36CC10(item, sub_375AC0, sub_375B60, 0);
    sub_376DA0(&unk_772B60, item, (int)(item->x0 + 10.0f), (int)(item->y0 + 5.0f), (int)(item->x1 - 10.0f), (int)(item->y1 - 5.0f), 26, 15, 3);
    message = unk_548CD0;
    for (i = 0; i < 2; i++, message++) {
        message->flags = message->unk00;
        sub_3775D0(&unk_772B60, message);
    }
    sub_36CB50(unk_76D318, screen, 3, 5.0f, 20.0f, 250.0f, 150.0f, 4479, 0, 0);
    item = sub_36CEE0(screen, 3);
    sub_36CC10(item, sub_375BE0, sub_375BF0, 0);
    sub_376A50(&unk_772CE0, item, (int)(item->x0 + 10.0f), (int)(item->y0 + 5.0f), (int)(item->x1 - 10.0f), (int)(item->y1 - 5.0f), 0, 26, 15);
    sub_36CC40(&unk_76D2A0[0], 55.0f, 35.0f, 903, 4751, 2);
    sub_36CC40(&unk_76D2A0[1], 95.0f, 35.0f, 900, 4479, 2);
    sub_36CC40(&unk_76D2A0[2], 135.0f, 35.0f, 901, 4766, 2);
    sub_36CC40(&unk_76D2A0[3], 55.0f, 75.0f, 902, 4487, 2);
    sub_36CB50(unk_76D318, screen, 0, 16.0f, 32.0f, 190.0f, 190.0f, 4759, unk_76D2A0, 4);
    sub_36CC30(sub_36CEE0(screen, 0), 3);
}

void sub_3761C0(ScreenState *screen, int event)
{
    sub_36ECA0(&unk_772D80, screen, event);
    sub_36ECA0(&unk_772C00, screen, event);
}

void sub_3761F0(ScreenState *screen, ScreenItem *item)
{
    if (dword_76D290)
        sub_364F30(dword_76D290->x0, dword_76D290->y0, dword_76D290->x1, dword_76D290->y1);
}

/* where the pointer is on the map, and its button; nobody at the screen: the pointer wanders by itself */
void sub_376220(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    if (dword_548E58 != dword_7DE318) {
        dword_76D290 = item;
        dword_76D5C4 = screen;
        dword_76D28C = event == 3;
        if (!sub_36CEB0(screen)) {
            if (syncRand() % dword_4E8CEC == 0) {
                flt_76D294 = (randomFloat() - 0.5f) * 260.0f;
                flt_76D298 = (randomFloat() - 0.5f) * 260.0f;
                flt_76D304 = (randomFloat() - 0.5f) * 160.0f;
                flt_76D308 = (randomFloat() - 0.5f) * 160.0f;
                dword_76D28C = 1;
            }
            flt_76D294 += ((1.0f / dword_4E8CEC) * dword_4E794C) * flt_76D304;
            flt_76D298 += ((1.0f / dword_4E8CEC) * dword_4E794C) * flt_76D308;
            dword_76D27C += ((1.0f / dword_4E8CEC) * dword_4E794C) * flt_76D294;
            dword_76D280 += ((1.0f / dword_4E8CEC) * dword_4E794C) * flt_76D298;
            if (dword_76D27C < 64.0f)
                dword_76D27C = 64.0f;
            else if (dword_76D27C > 192.0f)
                dword_76D27C = 192.0f;
            if (dword_76D280 < 64.0f)
                dword_76D280 = 64.0f;
            else if (dword_76D280 > 192.0f)
                dword_76D280 = 192.0f;
        }
        sub_364F20();
        dword_548E58 = dword_7DE318;
    }
    if (!sub_36CEB0(screen) && igcsGetCurrent() == -1) {
        screen->x = dword_76D27C;
        screen->y = dword_76D280;
    }
}

int sub_376450(void)
{
    if (dword_79094C == 22)
        return igcsGetCurrent() == -1;
    return 0;
}

/* the pointer as a part of the item, 0 to 1 */
void sub_376470(float *x, float *y, int *pressed)
{
    float px = dword_76D5C4->x;
    float py = dword_76D5C4->y;

    *pressed = dword_76D28C;
    px = (px - dword_76D290->x0) / (dword_76D290->x1 - dword_76D290->x0);
    py = (py - dword_76D290->y0) / (dword_76D290->y1 - dword_76D290->y0);
    *x = px;
    *y = py;
}

/* a text that is typed, then the item behind it is opened */
void sub_376640(ScreenState *screen, ScreenItem *item, int event, Vec3 *pos)
{
    int text = (screen->setup->unk00 != 'TOSS') + 4495;
    int length = strlen(sub_3D7B0(text));

    dword_548D04.x0 = (int)item->x0;
    dword_548D04.x1 = (int)item->x1;
    dword_548D04.y0 = (int)item->y0;
    dword_548D04.y1 = (int)item->y1;
    sub_36D3C0(screen, text, pos);
    dword_76D30C = 0;
    if (screen->numShown >= length) {
        item->flags &= ~2;
        sub_36E440(screen);
        if (screen->setup && screen->setup->unk00 == 'TOSS')
            sub_370530(screen, 4);
        else
            sub_370530(screen, 6);
    }
}

/* the two items of a screen that shows a map(?); the first screen gets 4 and 5, the second one 6 and 7 */
void sub_376710(ScreenState *screen)
{
    ScreenItem *item;
    int first = 7;
    int second;

    screen->flags |= 7;
    screen->unk20 = 0;
    if (!dword_76D278) {
        sub_362CC0();
        sub_362D00(1);
        first = 5;
        second = 4;
    } else
        second = 6;
    sub_36CB50(unk_76D318, screen, first, 50.0f, 100.0f, 200.0f, 180.0f, 4486, 0, 0);
    item = sub_36CEE0(screen, first);
    sub_36CC10(item, sub_375C70, sub_376640, 0);
    sub_36CC30(item, 3);
    sub_36CB50(unk_76D318, screen, second, 20.0f, 20.0f, 220.0f, 220.0f, 4769, 0, 0);
    item = sub_36CEE0(screen, second);
    sub_36CC10(item, sub_3761F0, sub_376220, 0);
    sub_36CC30(item, 1);
    dword_76D278 = 1;
}

/* an action of the level opens the next item of a computer, by its name: the first or the second step of the recording(?) */
void sub_376550(Action *action)
{
    ActionDef *def = action->def;

    sub_362D00(def->unk0C);
    if (def->name) {
        Prop *prop = propFindByName(def->target);

        if (prop) {
            ScreenState *screen = prop->data;

            if (screen) {
                int target = def->target, name = def->name;
                int second = target != 'TOSS' ? 7 : 5;
                int first = target != 'TOSS' ? 6 : 4;

                if (name == 'NOPW' || name == 'NOP2' || name == 'NOP3' || name == 'DONE') {
                    sub_36CEE0(screen, second)->flags &= ~2;
                    sub_370530(screen, first);
                } else if (name == 'PWRD' || name == 'PWR2' || name == 'DON2') {
                    sub_370530(screen, second);
                    sub_36CEE0(screen, first)->flags &= ~2;
                }
                screen->numShown = 0;
            }
        }
    }
}

void sub_376800(void)
{
    dword_76D288 = (int)((syncRand() * 2.3283064e-10f) * 2.0f + 0.5f) + 4492;
}

void sub_376840(ScreenState *screen, Vec3 *pos)
{
    switch (screen->setup->unk00) {
    case 'LCP1':
    case 'LCP2':
    case 'LCP3':
    case 'LCP4':
        sub_36E460(screen, &unk_548E40, 0, pos, 1);
        break;
    case 'TOS2':
    case 'TOSS':
        sub_36E460(screen, &unk_548E5C, 0, pos, 1);
        break;
    }
}

void sub_3768A0(void)
{
    dword_76D310 = 0;
    dword_76D284 = 0;
    dword_76D300 = 0;
    dword_76D278 = 0;
}

void sub_3768C0(void)
{
    int i;

    memset(unk_76D318, 0, 9 * sizeof(ScreenItem));
    texLoad(903);
    texLoad(900);
    texLoad(901);
    texLoad(902);
    texLoad(875);
    texLoad(908);
    for (i = 0; i < 2; i++)
        texLoad(unk_548CC0[i].unk00);
}

int sub_376930(ScreenState *screen)
{
    if (!dword_75CCBC && (screen->picture == 'TOSS' || screen->picture == 'TOS2'))
        return 0;
    return 1;
}
