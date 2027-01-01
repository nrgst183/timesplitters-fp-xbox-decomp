/* The menu each player can open during a game: its pages, the controller settings, the questions, and the screens reached from it.
   One file in the original: the static variables and the inlining only fit that way. */
#include "sqrt.h"
#include <stdio.h>
#include <string.h>
#include <float.h>
#include "front.h"
#include "menu.h"
#include "menulook.h"
#include "actors.h"
#include "game.h"
#include "level.h"
#include "profile.h"
#include "maths.h"
#include "random.h"
#include "system.h"
#include "pauseMenu.h"
#include "text.h"
#include "modes.h"
#include "net.h"
#include "weapons.h"
#include "texture.h"
#include "draw.h"
#include "panels.h"
#include "screen.h"
#include "uicalls.h"
#include "menuadd.h"
#include "sound.h"
#include "nearby.h"
#include "rules.h"
#include "hits.h"
#include "drawstate.h"
#include "matchvars.h"
#include "drawcalls.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "netcalls.h"
#include "worldcalls.h"
#include "vertexPut.h"
#include "frontvars.h"

extern MenuDef off_524A00[1];

void sub_64EF0(char *dst, int i);

typedef struct PausePage { int unk00; void *def; int (*available)(void); } PausePage;

static int       dword_761BB8;          /* player that stopped the game, -1 = none */
static int       dword_761C64;
extern char      unk_761418[4][0x1E8];
extern PausePage dword_5247C0[12];
extern MenuDef unk_524A90[1];
extern MenuDef off_4E97F4[1], off_524700[1], off_524740[1], off_524750[1];
static float     dword_524868 = 60.0f;          /* degrees, the angle of view */
extern float     unk_762A0C[], unk_52485C[], unk_524850[];
extern int dword_789640;

void  sub_CB100(int);
int   sub_42620(void), sub_42690(void);
void  sub_2F2CE0(void);

#define NUM_BUTTONS 22          /* entries of a ControlMap; 14 and up are the sticks */
#define LAST_ROW    17          /* ids of the rows of the layout end here */

/* where a use of the sticks stands in the lists of the layout screen */
typedef struct StickChoice {
    int   option[2];            /* 0x00 one for each stick mode, -1 = not offered */
    int   mode;                 /* 0x08 2 = both */
} StickChoice;
ASSERT_SIZE(StickChoice, 12);

#define CURRENT   (dword_7BA260[dword_7BA9E0])
#define CONTROLS  (CURRENT.controls)
extern int   dword_524870[NUM_BUTTONS];     /* name of each use of a button */
extern int   dword_5248D8[7];               /* order of the uses in the lists */
extern StickChoice dword_5248F8[NUM_BUTTONS];
static int   dword_761BF0[NUM_BUTTONS];     /* number of a use in the lists, -1 = not in them */
extern int   dword_4DD4C0[7];               /* names of the layouts */
extern int   dword_7894F8, dword_789500;
extern PadPicture unk_789520;
extern MenuDef off_524A10[1], off_524A30[1], off_5248C8[1];

Menu *sub_2CF4F0(void);
void  sub_CF2D0(Player *player);
int   sub_715D0(void *menu);
void sub_715C0(void), sub_782C0(void), sub_71E60(void);
Menu *sub_7A420(Menu *menu, char *text, MenuCallback ok, MenuCallback cancel, float height, int font);
void sub_2CBD20(void), sub_2CBE00(Menu *menu);
int   sub_2CBCE0(void), sub_2CBDA0(void);

extern int dword_789640, dword_7894F4;
extern int   dword_761C58, dword_7625F4, dword_761C7C;
static int   dword_761C68[4];               /* how far each text of sub_2ED7F0 has run */
static int   dword_761BDC[4];               /* which of the three it is */
extern int   dword_762A20, dword_762A24;
static int   dword_762A08;
extern int   dword_762A04;
Menu *sub_78FB0(int player, MenuDef *def, int a, int b);
int   sub_403D0(char *text, int style, float width);
static int   dword_524AA0 = 600;            /* ticks until the menu closes by itself */
extern int   dword_524AA4;                  /* text of that screen */
extern int   dword_524B18;
static int   dword_762A18;
extern int   dword_762A1C;    /* texts of the question */
extern MenuCallback dword_761C5C, dword_761C60;     /* yes and no */
extern int   dword_761C78;                  /* first line of the results */
static TabArrows dword_7629F8;              /* the arrows of the results: right = down */
extern MenuDef unk_524A50[1];
extern MenuDef off_52377C[1], off_524700[1], off_524740[1], off_524790[1], off_5247A0[1], off_5247B0[1], off_524A60[1], off_524A70[1], off_524A80[1], off_524AA8[1], off_524AB8[1], off_524AC8[1], off_524AD8[1], off_524AE8[1], off_524AF8[1], off_524B08[1], off_524B1C[1], off_524B2C[1], off_524B3C[1], off_524B4C[1], off_524B5C[1], off_524B6C[1], off_524B7C[1], off_524B8C[1], off_524BA0[];

int   sub_358E50(void);
void  sub_359160(void);
void  sub_42640(void);
int   sub_746C0(void);
char *sub_2272A0(void);
void  sub_2C71C0(Menu *, void *);
void sub_2E6F50(void);
int   sub_2E49F0(void), sub_2E4A30(void), sub_2E4740(void);
void  sub_2E9EA0(Menu *menu);
float sub_2EC940(Menu *menu, MenuItem *item, Rect *rect, int), sub_2ED1B0(Menu *menu, Rect *rect, int);
void  sub_2EDDC0(Menu *menu);
void  sub_2EE580(Menu *menu, float x, float y, float width, int, float alpha);
void  sub_2F2C60(void);

/* a sheet of points that a picture is drawn on */
typedef struct GridPoint { Vec3 pos; float u, v; } GridPoint;          /* 20 bytes */
typedef struct Grid { int cols, rows; GridPoint *points; } Grid;

extern MenuDef off_524710[1], off_524720[1];
extern int dword_761BCC[];
static GridPoint unk_761C80[11 * 11];         /* the sheet behind the menu */
static char  byte_7625F8[1024];             /* line of the results being built */
unsigned int sub_66430(void);
void sub_65810(char *dst, int place, int player, int team, int other);
void  sub_22D410(char **a, char **b), sub_22D460(char **a, char **b, char **c);
int   sub_238D20(int row, int column), sub_238D50(int row);
float sub_2F5B30(Menu *menu, MenuItem *item, Rect *rect, int);
int   sub_227A70(int type, int all);
Objective *sub_227AD0(int index, int type, int waitingToo);
char *sub_227FB0(int type), *sub_227310(unsigned short *p);
void  sub_227360(Objective *obj, int *progress, int *goal);
extern int dword_6D6154;
void sub_2F3460(float open);
unsigned int sub_154F30(unsigned int a, unsigned int b);
void  sub_20860(int texture, int target, int x0, int y0, int x1, int y1, int, int, int, unsigned int colour);
void  sub_389B0(int);                       /* empty */
void  sub_20760(int to, int from, int, int, int, int, int, int, int, int, int, unsigned int);
void  sub_20800(int texture, int target, int, int, int, int, int, int, int, unsigned int);
float sub_2E4FF0(float x, float y, int draw, float alpha);
void sub_2F4140(void);
void sub_2F3CA0(Menu *menu);


int sub_2E4470(int player)
{
    return byte_7DE455 == 10 && g_numPlayers > 1 && (sub_CB0F0() || (g_gameFlags & 0x200));
}

/* the menu of the current player goes away, with a flash */
static __inline void hideMenu(float flash)
{
    PauseMenu *pause = dword_761C48[dword_7BA9E0];

    sub_79B70(dword_761BBC[dword_7BA9E0], 0);
    pause->unk00C = flash;
    pause->flags |= 8;
}


float sub_2E44A0(void)
{
    if (sub_C63D0() != 9 && dword_7DE30C == 9) {
        if (sub_64D10())
            return 1.0f;
        return 0.3f;
    }
    return 0.0f;
}

/* the player sits at this machine and has the flag 0x40000 */
static __inline int isLocalPlayer(PlayerResult *result)
{
    if ((result->unk00 < g_numPlayers || netIsActive()) && g_players[result->unk00].controller >= 0 && (g_players[result->unk00].flags & 0x40000))
        return 1;
    return 0;
}

/* guess: the player's view has the bigger part of a divided screen */
static __inline int hasLargeView(int player)
{
    return player == 0 || (player == 1 && sub_1CDAE0() == 4);
}

/* part of the view that is free above the menu of a player */
float sub_2E44E0(int player)
{
    if (sub_1CDAE0() > 1 && dword_761C64) {
        if (hasLargeView(player))
            return dword_7E71C8->height * 0.27f;
        return dword_7E71C8->height * 0.12f;
    }
    return dword_7E71C8->height * 0.17f;
}

/* the same below it */
float sub_2E4540(int player)
{
    if (sub_1CDAE0() > 1 && dword_761C64) {
        if (hasLargeView(player))
            return dword_7E71C8->height * 0.1f;
        return dword_7E71C8->height * 0.25f;
    }
    return dword_7E71C8->height * 0.135f;
}

void sub_2E45A0(Menu *menu)
{
    float top, bottom;

    if (menu->flags & 0x40000000)
        top = 0.0f;
    else
        top = sub_2E44E0(dword_7B0C7C->controller) * dword_7BA030;
    bottom = 100.0f - sub_2E4540(dword_7B0C7C->controller) * dword_7BA030 - top;
    sub_75400(menu);
    menu->unk64 = (bottom - menu->unk68) * 0.5f + top;
}

void sub_2E4620(Menu *menu)
{
    sub_2E45A0(menu);
    sub_77140(menu);
    if (sub_1CDAE0() == 3) {
        if (menu->player == 2)
            menu->unk60 -= 1.0f;
    } else if (sub_1CDAE0() == 4) {
        if (menu->player == 1 || menu->player == 3)
            menu->unk60 -= 1.0f;
    }
}

float sub_2E4670(int player)
{
    float top = sub_2E44E0(player);

    return (top - sub_2E4540(player)) * 0.25f;
}

Menu *sub_2E46A0(int player) { return dword_761BBC[player]; }

int sub_2E46B0(void)
{
    return !(dword_761C48[dword_7BA9E0]->flags & 4);
}

int sub_2E46D0(void)
{
    return (dword_761C48[dword_7BA9E0]->flags & 4) && !sub_65250();
}

int sub_2E4700(void)
{
    if (sub_65210() && (!(dword_761C48[dword_7BA9E0]->flags & 4) || !sub_65250())
            && (!(g_gameFlags & 0x4000000) || (g_gameFlags & 2)))
        return 1;
    return 0;
}

static __forceinline int mayEndGame(void)
{
    return !netIsActive() || (g_players[sub_356800(0)].flags & 0x40000) || !(dword_761C48[0]->flags & 4);
}

int sub_2E4740(void)
{
    if (!sub_65210() && (!(g_gameFlags & 0x4000000) || byte_7DE455 == 10))
        return 1;
    if ((g_gameFlags & 0x8000000) || (g_gameFlags & 0x40) || byte_7DE455 == 3)
        return mayEndGame();
    return 0;
}

int sub_2E47B0(void)
{
    return byte_7DE455 != 1 && byte_7DE455 != 10 && !sub_65250() && !(g_gameFlags & 0x40) && !(g_gameFlags & 0xC000000) && dword_7DE30C >= 8;
}

int sub_2E47F0(void)
{
    return (dword_761C48[dword_7BA9E0]->flags & 4) && sub_65250() && sub_1CDAE0() == 1 && mayEndGame();
}

int sub_2E4860(void)
{
    return (dword_761C48[dword_7BA9E0]->flags & 4) && sub_65250() && sub_1CDAE0() > 1 && mayEndGame();
}

int sub_2E48D0(void)
{
    return (dword_761C48[dword_7BA9E0]->flags & 4) && sub_65250() && mayEndGame();
}

int sub_2E4930(void)
{
    return (dword_761C48[dword_7BA9E0]->flags & 4) && sub_65250() && !netIsActive();
}

int sub_2E4960(void)
{
    return (dword_761C48[dword_7BA9E0]->flags & 4) && sub_65250() && netIsActive();
}

/* number of the page with that definition */
static int sub_2E4990(void *def)
{
    int i;

    for (i = 0; i < 12; i++)
        if (def == dword_5247C0[i].def)
            break;
    if (i >= 12)
        return -1;
    return i;
}

/* first page that is available */
int sub_2E49F0(void)
{
    int i;

    for (i = 0; i < 12; i++)
        if (dword_5247C0[i].available && dword_5247C0[i].available())
            return i;
    return 0;
}

/* last one */
int sub_2E4A30(void)
{
    int i;

    for (i = 11; i >= 0; i--)
        if (dword_5247C0[i].available && dword_5247C0[i].available())
            return i;
    return 11;
}

/* camera of the model in the menu */
void sub_2E4A70(void)
{
    PauseMenu *pause = dword_761C48[dword_7BA9E0];
    float aspect = ((float)dword_7E71C8->height / (float)sub_3C410()) / ((float)dword_7E71C8->width / (float)sub_3C400());
    float zNear = dword_4DCB08;
    float zFar = dword_4DCB0C;
    float ratio = (float)dword_7E71C8->width / (float)dword_7E71C8->height;

    pause->mtx010 = dbAlloc(64);
    matPerspective(pause->mtx014 = dbAlloc(64), ratio * aspect, dword_524868 * 0.017453292f, zNear, zFar);
    matLookAt(pause->mtx010, unk_762A0C, unk_52485C, unk_524850);
}

int sub_2E4B80(int player)
{
    if (dword_79094C > 100 || (g_gameFlags & 0x20000000))
        return 0;
    if (player >= 0 && player < 4)
        return dword_761C48[player]->flags & 1;
    return 0;
}

int sub_2E4BC0(int player)
{
    if (dword_79094C > 100 || (g_gameFlags & 0x20000000))
        return 0;
    if (player >= 0 && player < 4) {
        int flags = dword_761C48[player]->flags;
        if ((flags & 1) && !(flags & 2) && !(flags & 0x100))
            return 1;
    }
    return 0;
}

int sub_2E4C10(int player)
{
    if (player >= 0 && player < 4 && !(dword_761C48[player]->flags & 0x200)) {
        if (dword_79094C > 100 || (g_gameFlags & 0x20000000))
            return 1;
        if (!onlineIsLive() || !(g_gameFlags & 0x40) || sub_42620())
            return !(dword_761C48[player]->flags & 1);
    }
    return 0;
}

int sub_2E4C80(int player)
{
    if (player >= 0) {
        int flags = dword_761C48[player]->flags;
        if (!(flags & 1) || (flags & 0x80))
            return 1;
    }
    return 0;
}

void sub_2E4CB0(void)
{
    dword_7BA9E0 = dword_7B0C7C->controller;
    if (dword_761C48[dword_7BA9E0]->flags & 1)
        padConsumeAll(dword_7B0C7C->num);
    sub_55D80(&dword_7B0CC0->camera);
}

void sub_2E4CF0(int team, unsigned int *colour, unsigned int *alpha, float fade)
{
    *alpha = (unsigned int)(fade * 127.0f) & 0xFF;
    *colour = colourScaleAlpha(dword_4D1E38[team].colour, fade);
}

static __inline float tableSin(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

/* arrows above and below a text; each lights up after it was used */
void sub_2E4D30(TabArrows *arrows, float x, float y0, float y1, float size, float alpha)
{
    unsigned int colour = colourScaleAlpha(0x2D4B697F, alpha);
    unsigned int off = colourScaleAlpha(0x1E2D4646, alpha);

    if (arrows->flags & 1)
        sub_81B70(x - size, y0, x + size, y0 + size, off);
    else
        sub_81B70(x - size, y0, x + size, y0 + size, colour);
    if (arrows->flags & 2)
        sub_81BC0(x - size, y1, x + size, y1 + size, off);
    else
        sub_81BC0(x - size, y1, x + size, y1 + size, colour);
    if (arrows->right > 0.0f) {
        sub_81BC0(x - size, y1, x + size, y1 + size, colourScaleAlpha(0x69737F7F, arrows->right * alpha));
        arrows->right -= 0.1f;
    }
    if (arrows->left > 0.0f) {
        sub_81B70(x - size, y0, x + size, y0 + size, colourScaleAlpha(0x69737F7F, arrows->left * alpha));
        arrows->left -= 0.1f;
    }
}

/* the same at the sides */
void sub_2E4E90(TabArrows *arrows, float x, float y0, float width, float y1, float size, float alpha)
{
    unsigned int colour = colourScaleAlpha(0x2D4B697F, alpha);
    unsigned int off = colourScaleAlpha(0x1E2D4646, alpha);

    if (arrows->flags & 1)
        sub_81B20(x - size, y0, x, y1, off);
    else
        sub_81B20(x - size, y0, x, y1, colour);
    if (arrows->flags & 2)
        sub_81AD0(x + width, y0, x + width + size, y1, off);
    else
        sub_81AD0(x + width, y0, x + width + size, y1, colour);
    if (arrows->right > 0.0f) {
        sub_81AD0(x + width, y0, x + width + size, y1, colourScaleAlpha(0x69737F7F, arrows->right * alpha));
        arrows->right -= 0.1f;
    }
    if (arrows->left > 0.0f) {
        sub_81B20(x - size, y0, x, y1, colourScaleAlpha(0x69737F7F, arrows->left * alpha));
        arrows->left -= 0.1f;
    }
}

/* the names of the pages in a row, the one in use larger, or the title of the menu. Returns the width; draw 0 only measures */
float sub_2E4FF0(float x, float y, int draw, float alpha)
{
    float right = x;
    unsigned int front = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    unsigned int dim = ((unsigned int)(alpha * 80.0f) & 0xFF) | 0x40404000;
    int   large = sub_1CDAE0() <= 1 ? 11 : 9;
    Menu *menu = sub_774B0();
    int   first = 1;
    int   line, i, k;
    Menu *shown;

    textSetFont(3);
    line = (int)flt_7E7264;
    shown = sub_774B0();
    if (shown && sub_2E4990(shown->def) != -1) {
        for (i = 0; i < 12; i++) {
            if (dword_5247C0[i].available && dword_5247C0[i].available()) {
                PausePage *page = &dword_5247C0[i];
                char *name = sub_3D7B0(page->unk00);
                int   own = menu->def == page->def;
                int   last = 1;
                unsigned int colour;
                float width, top;

                for (k = i + 1; k < 12; k++) {
                    if (dword_5247C0[k].available && dword_5247C0[k].available()) {
                        last = menu->def != dword_5247C0[k].def;
                        break;
                    }
                }
                if (own) {
                    textSetFont(large);
                    colour = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
                } else {
                    textSetFont(3);
                    colour = ((unsigned int)(alpha * 80.0f) & 0xFF) | 0x40404000;
                }
                width = textWidth(name);
                top = y - flt_7E7264;
                if (first || own) {
                    if (draw)
                        sub_1B090((int)right, (int)y, (int)right, (int)(y - (float)line), dim);
                    right += 5.0f;
                }
                if (draw)
                    sub_41DC0(right, top, name, colour);
                right = width + right + 5.0f;
                if (own || last) {
                    if (draw)
                        sub_1B090((int)right, (int)y, (int)right, (int)(y - (float)line), dim);
                    right += 5.0f;
                }
                first = 0;
            }
        }
        textSetFont(3);
        if (draw && sub_2E49F0() != sub_2E4A30())
            sub_2E4E90(&dword_761C48[dword_7BA9E0]->arrows, x - 5.0f, y - flt_7E7264, right - x + 5.0f, y, flt_7E7264, alpha);
    } else if (menu && menu->title && sub_1CDAE0() == 1) {
        char *title = menu->title;
        float width;

        textSetFont(large);
        width = textWidth(title);
        if (draw)
            sub_41DC0(x, y - flt_7E7264, title, front);
        right = width + x;
    }
    return right - x;
}

/* the names of the pages, made narrower when they do not fit */
void sub_2E53C0(int top, int bottom, float alpha)
{
    float room = (float)dword_7E71C8->width * 0.7f;
    float width = sub_2E4FF0(0.0f, 0.0f, 0, alpha);

    if (width > room) {
        textScaleX(room / width);
        width = room;
    }
    sub_2E4FF0(((float)dword_7E71C8->width - width) * 0.5f + (float)dword_7E71C8->x0, (float)bottom, 1, alpha);
    textSetScale(1.0f, 1.0f, 1.0f);
}

/* a white flash while the menu comes and goes. NONMATCHING: the original reads unk00C again for each comparison; difftest INCOMPLETE */
void sub_2E5480(void)
{
    PauseMenu *pause = dword_761C48[dword_7BA9E0];

    if ((pause->flags & 8) && pause->unk00C >= 0.0f) {
        float amount = 0.0f, bright = 0.0f;
        unsigned int colour;
        float time = pause->unk00C;

        if (time < 0.3f) {
            amount = time * 3.3333333f;
            bright = amount;
        } else if (time < 0.8f) {
            amount = 1.0f - (time - 0.3f) * 2.0f;
            bright = amount * amount;
        }
        if (pause->flags & 0x20)
            colour = ((unsigned int)(bright * 127.0f) & 0xFF) | 0x6E4B2F00;
        else
            colour = ((unsigned int)(bright * 127.0f) & 0xFF) | 0x87644800;
        colour = ((colour >> 1) & 0x7F7F7F00) | (colour & 0xFF);
        sub_F9CB0((int)(amount * 20.0f + 1.0f), 0x7F7F7F10, amount * 20.0f + 2.0f);
        sub_19D70(2);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, colour);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, colour);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, colour);
    }
}

/* a small copy of the picture for the background of the menu */
void sub_2E55F0(void)
{
    PauseMenu *pause;

    dword_7BA9E0 = dword_7B0C7C->controller;
    pause = dword_761C48[dword_7BA9E0];
    if (sub_1CDAE0() > 1 && dword_7DE30C == 4)
        return;
    if ((pause->flags & 1) && (pause->flags & 0x80) && !(pause->flags & 0x100)) {
        int x0 = dword_7E71C8->x0 + dword_7E71C8->width / 2;
        int y0 = dword_7E71C8->y0 + dword_7E71C8->height / 2;
        int x1 = dword_7E71C8->x0 + dword_7E71C8->width / 2 + dword_7E71C8->width / 4;
        int y1 = dword_7E71C8->y0 + dword_7E71C8->height / 2 + dword_7E71C8->height / 4;

        sub_19D70(14);
        sub_19650(0);
        sub_20800(-6, -2, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 1, 1, 1, 0x8080807F);
        sub_20760(-2, -2, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x0 + dword_7E71C8->width / 2, dword_7E71C8->y0 + dword_7E71C8->height / 2,
                  x0, y0, x1, y1, 1, 0x8080807F);
        sub_18790(pause->unk004, -2, x0, y0, x1 - x0, y1 - y0);
        sub_1ED60(1);
    }
}

/* the health of the player beside the menu, and the flash */
void sub_2E5750(void)
{
    int hidden = 0;
    Menu *menu = sub_774B0(), *old = (Menu *)sub_746E0();
    PauseMenu *pause;

    dword_7BA9E0 = dword_7B0C7C->controller;
    pause = dword_761C48[dword_7BA9E0];
    if (menu && (menu->flags & 0x80000))
        hidden = 1;
    if (!(old && (old->flags & 0x80000)) && !hidden && (dword_7B0C7C->view->flags & 1) && (pause->flags & 1) && dword_761C64) {
        if (!(pause->flags & 0x100)) {
            float t = sub_74BC0();
            float full = menu ? menu->unk210 : 2.8f;
            float scale = full;

            if (old) {
                float root = t > 0.0f ? (float)sqrt(t) : 0.0f;

                scale = (1.0f - root) * old->unk210 + root * scale;
            }
            sub_55D80(&dword_7B0C7C->view->camera);
            sub_56080();
            sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
            sub_13AB60(dword_7B0C7C->prop->unk268, (float)dword_7E71C8->x0,
                       sub_2E4670(dword_7B0C7C->controller) + dword_7E71C8->y0, dword_4C0460 * scale, 127, 127, 127, 127);
        }
    }
    sub_2E5480();
    if (!(pause->flags & 0x100))
        pause->flags &= ~0x80;
    sub_19650(0);
}

static __inline float tableCos(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[((int)(x + 0.5f) + 0x200) & 0x7FF];
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* a point of the screen as if on the inside of a barrel */
void sub_2E5900(Vec3 *out, float x, float y, float t)
{
    float turn = (1.0f - x - 0.5f) * 0.59690261f;
    float angle = (1.0f - y - 0.5f) * 1.7278761f;

    out->x = (absf(tableCos(angle) * 3.0f) + 1.0f) * tableSin(turn) * (1.0f - t);
    out->y = ((x - 0.5f) * (x - 0.5f) + 1.0f) * tableSin(angle) * 0.9f;
    out->z = ((tableCos(turn) + tableCos(angle)) * 0.5f) * ((1.0f - t) * 1.4f);
}

void sub_2E5A30(Grid *grid, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, int unused)
{
    int i, j;

    for (j = 0; j <= grid->rows; j++) {
        float part = (float)j / (float)grid->rows;
        float y = (y1 - y0) * part + y0;
        float v = (v1 - v0) * part + v0;

        for (i = 0; i <= grid->cols; i++) {
            GridPoint *p = &grid->points[(grid->cols + 1) * j + i];
            float across = (float)i / (float)grid->cols;
            Vec3 pos;

            sub_2E5900(&pos, (x1 - x0) * across + x0, y, 0.0f);
            p->pos.x = pos.x;
            p->pos.y = pos.y;
            p->pos.z = pos.z;
            p->u = (u1 - u0) * across + u0;
            p->v = v;
        }
    }
}

/* only the places in the texture */
void sub_2E5B80(Grid *grid, float u0, float v0, float u1, float v1)
{
    int i, j;

    for (j = 0; j <= grid->rows; j++) {
        float v = (float)j / (float)grid->rows * (v1 - v0) + v0;

        for (i = 0; i <= grid->cols; i++) {
            GridPoint *p = &grid->points[(grid->cols + 1) * j + i];

            p->u = (float)i / (float)grid->cols * (u1 - u0) + u0;
            p->v = v;
        }
    }
}

/* flattens it: 0 is flat, 1 leaves it alone */
void sub_2E5C20(Grid *grid, float amount)
{
    float width = -0.8f;
    float top = (float)dword_4E8CF4 / (float)dword_4E8CF0 * 0.8f;
    float height = -top;
    float left = 0.4f;
    float dx, dy;
    int i, j;

    top *= 0.5f;
    if (sub_3C420()) {
        width = -1.0666667f;
        left = 0.53333336f;
    }
    dx = width / (float)grid->cols;
    dy = height / (float)grid->rows;
    for (j = 0; j <= grid->rows; j++) {
        for (i = 0; i <= grid->cols; i++) {
            GridPoint *p = &grid->points[(grid->cols + 1) * j + i];
            float x = (float)i * dx + left;
            float y = (float)j * dy + top;

            p->pos.x = (p->pos.x - x) * amount + x;
            p->pos.y = (p->pos.y - y) * amount + y;
            p->pos.z = (p->pos.z - 0.5f) * amount + 0.5f;
        }
    }
}

static __inline void putPoint(GridPoint *p, unsigned int colour)
{
    putPos(p->pos.x, p->pos.y, p->pos.z);
    *(unsigned int *)g_vtxOut = colour; g_vtxOut++;
    putUV(p->u, p->v);
}

void sub_2E5D70(Grid *grid, int texture, unsigned int colour)
{
    int i, j;

    for (j = 0; j < grid->rows; j++) {
        sub_1CD90(2, 145, 0, grid->cols * 2 + 2, texture);
        for (i = 0; i <= grid->cols; i++) {
            GridPoint *a = &grid->points[(grid->cols + 1) * j + i];
            GridPoint *b = &grid->points[(grid->cols + 1) * (j + 1) + i];

            putPoint(a, colour);
            putPoint(b, colour);
        }
        sub_1D380();
    }
}

/* four bytes of a colour, the alpha first */
#define PACK(a, r, g, b) (((((((unsigned int)(a) << 8) | ((unsigned int)(r) & 0xFF)) << 8) | ((unsigned int)(g) & 0xFF)) << 8) | ((unsigned int)(b) & 0xFF))

/* a part of one and a part of the other */
static __inline float mix(float a, float ka, float b, float kb)
{
    return a * ka + b * kb;
}

/* lines that run over the sheet: each of them brightens the part behind it and shifts the picture there. lines: how far each has got.
   FORM UNCERTAIN: retail does not show which values had names. `visible`, `lit` and `place` are guesses, looked for because three steps without code were missing; an unread value in place of `visible` does not match,
   another named value in place of `place` was not tried. mix (name and shape a guess) stands at all ten mixtures; written out they do not match */
void sub_2E5F20(Grid *grid, int texture, unsigned int colour, unsigned int glow, float *lines, float length, float push, float steps)
{
    float glow0 = (float)(glow >> 24);
    float glow1 = (float)((glow >> 16) & 0xFF);
    float glow2 = (float)((glow >> 8) & 0xFF);
    float glow3 = (float)(glow & 0xFF);
    int   i, j, k;

    for (i = 0; i < grid->cols; i++) {
        float front = lines[i];
        float back = front - length;

        for (j = 0; j < grid->rows; j++) {
            float step = 1.0f / (float)grid->rows;
            float y = (float)j * step;
            int visible;

            visible = front > y && (float)(j + 1) * step > back;
            if (visible) {
                GridPoint *a = &grid->points[(grid->cols + 1) * j + i];
                GridPoint *b = &grid->points[(grid->cols + 1) * (j + 1) + i];
                GridPoint *a1 = &grid->points[(grid->cols + 1) * j + i + 1];
                GridPoint *b1 = &grid->points[(grid->cols + 1) * (j + 1) + i + 1];

                sub_1CD90(2, 145, 0, (int)((steps + 1.0f) * 2.0f), texture);
                for (k = 0; (float)k <= steps; k++) {
                    unsigned int mixed = colour;
                    float shift = 0.0f;
                    float part = 1.0f / steps * (float)k;
                    float place = part * step + y;
                    float at = (place - back) / (front - back);
                    float light = at * at;
                    int lit;
                    Vec3 p, q;
                    float u0, v0, u1, v1;

                    lit = at > 0.0f && at < 1.0f;
                    if (lit) {
                        mixed = sub_154F30(colour, PACK(light * glow0, light * glow1, light * glow2, light * glow3));
                        shift = light * push;
                    }
                    p.x = mix(b->pos.x, part, a->pos.x, 1.0f - part);
                    p.y = mix(b->pos.y, part, a->pos.y, 1.0f - part);
                    p.z = mix(b->pos.z, part, a->pos.z, 1.0f - part);
                    q.x = mix(b1->pos.x, part, a1->pos.x, 1.0f - part);
                    q.y = mix(b1->pos.y, part, a1->pos.y, 1.0f - part);
                    q.z = mix(b1->pos.z, part, a1->pos.z, 1.0f - part);
                    u0 = mix(b->u, part, a->u, 1.0f - part) + shift;
                    u1 = mix(b1->u, part, a1->u, 1.0f - part) + shift;
                    v0 = mix(b->v, part, a->v, 1.0f - part);
                    v1 = mix(b1->v, part, a1->v, 1.0f - part);
                    putPos(p.x, p.y, p.z);
                    *(unsigned int *)g_vtxOut = mixed; g_vtxOut++;
                    putUV(u0, v0);
                    putPos(q.x, q.y, q.z);
                    *(unsigned int *)g_vtxOut = mixed; g_vtxOut++;
                    putUV(u1, v1);
                }
                sub_1D380();
            }
        }
    }
}

/* makes a size swell and shrink */
float sub_2E6430(float size)
{
    float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;

    return ((tableSin(seconds * 6.2831855f) + 1.0f) * 0.15f + 0.5f) * size;
}

void sub_2E64A0(void)
{
    PauseMenu *pause = dword_761C48[dword_7BA9E0];
    float dt = 1.0f / (float)dword_4E8CEC;
    int i;

    dt *= dword_4E7948;
    for (i = 0; i < 40; i++) {
        pause->time[i] += dt;
        if (pause->time[i] >= pause->period[i]) {
            pause->unk070[i] = randomFloat();
            pause->time[i] = 0.0f;
            pause->period[i] = (randomFloat() + 1.0f) * 0.2f;
        }
    }
}

/* preload the pictures and sounds */
void sub_2E6560(void)
{
    if (sub_65250()) {
        texLoad(dword_4D2388[sub_64E20(dword_79094C)].unk0C[0]);
        if (!(g_gameFlags & 0x100000))
            texLoad(dword_4D1F78[byte_7DE456].texture);
        texLoad(308);
    }
    sub_45590(3366);
    sub_45590(3367);
}

/* the menus of all players on this console, as a level starts */
void sub_2E65E0(void)
{
    int i, j;

    dword_762A08 = 0;
    dword_761BB8 = -1;
    dword_761C64 = 1;
    dword_762A04 = 0;
    sub_74F70();
    for (i = 0; i < sub_1CDAE0(); i++) {
        Player *player = &g_players[sub_356800(i)];
        PauseMenu *pause = dword_761C48[i];
        int right, down;

        sub_70C30(unk_761418[i], 0);
        dword_761BBC[i] = sub_78FB0(i, 0, (int)unk_761418[i], 0);
        dword_761BBC[i]->flags |= 0x800000;
        memset(pause, 0, 0x3C8);
        pause->unk004 = -1;
        if (((g_gameFlags & 0x40) && gameModeGet() == 19) || ((sub_65250() || (byte_7DE455 == 10 && g_numPlayers > 1)) && i == 0)) {
            right = 0;
            down = 0;
        } else {
            right = player->view->unk254;
            down = player->view->unk258;
        }
        sub_18680(256 >> right, 256 >> down, &pause->unk004);
        for (j = 0; j < 10; j++) {
            if (syncRand() & 1)
                pause->unk018[j] = randomFloat() * 1.15f;
            else
                pause->unk018[j] = -randomFloat();
            pause->unk040[j] = (randomFloat() + 1.0f) * 0.5f;
        }
        pause->unk068 = 0.0f;
        pause->unk06C = 0.0f;
        pause->arrows.left = 0.0f;
        pause->arrows.right = 0.0f;
        pause->arrows.flags = 0;
        for (j = 0; j < 40; j++) {
            pause->unk070[j] = randomFloat();
            pause->time[j] = 0.0f;
            pause->period[j] = (randomFloat() + 1.0f) * 0.2f;
        }
    }
    for (; i < 4; i++) {
        dword_761BBC[i] = 0;
        dword_761C48[i] = 0;
    }
}

static void sub_2E6870(int player)
{
    if (player >= 0 && player < 4) {
        PauseMenu *pause = dword_761C48[player];

        sub_78720(dword_761BBC[player]);
        dword_7BA9E0 = player;
        pause->flags &= 0xA7;
        if (dword_7DE30C == 8)
            pause->flags |= 4;
    }
}

int sub_2E68C0(int player)
{
    if (player >= 0 && player < 4)
        return dword_761C48[player]->flags & 1;
    return 0;
}

void sub_2E68E0(int player)
{
    if (player >= 0 && player < 4) {
        PauseMenu *pause = dword_761C48[player];

        pause->flags = 1;
        pause->unk008 = 0.0f;
        pause->unk250 = 0.0f;
        if (byte_7DE455 == 10 && g_numPlayers > 1 && (sub_CB0F0() || (g_gameFlags & 0x200)) && player == 0) {
            int old = sub_CB0F0();
            sub_CB240();
            sub_CB100(old);
        }
        if (sub_1CDAE0() > 1)
            pause->unk008 = 2.0f;
        sub_2E6870(player);
        pause->flags |= 0x80;
    }
}

void sub_2E6980(int player)
{
    if (player >= 0 && player < 4) {
        PauseMenu *pause = dword_761C48[player];

        if ((g_gameFlags & 0x40) && dword_7DE470 == 19)
            sub_56050(0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
        sub_2E68E0(player);
        pause->unk008 = 2.0f;
        pause->flags |= 0x100;
        if (sub_2E4700() && byte_7DE455 != 3)
            sub_79B70(dword_761BBC[player], off_524750);
        else if (sub_2E4740())
            sub_79B70(dword_761BBC[player], off_524740);
        else
            sub_79B70(dword_761BBC[player], off_524700);
        pause->flags |= 0x10;
    }
}

static void sub_2E6A70(int player)
{
    if (player >= 0 && player < 4) {
        PauseMenu *pause = dword_761C48[player];

        dword_789640 &= ~(1 << player);
        dword_7894FC &= ~(1 << player);
        pause->flags &= ~0x20;
        pause->flags |= 0x12;
        if (!(pause->flags & 4))
            sub_79B70(dword_761BBC[player], unk_524A90);
    }
}

/* opens the menu of a player; -1: of all */
void sub_2E6AD0(int player)
{
    int i;

    if (player >= 0 && player < 4) {
        PauseMenu *pause = dword_761C48[player];

        if ((g_gameFlags & 0x40) && dword_7DE470 == 19)
            sub_56050(0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
        if (onlineIsLive() && (g_gameFlags & 0x40))
            sub_42640();
        if (netIsActive()) {
            playSound(3434);
            sub_2E68E0(player);
            pause->unk008 = 0.0f;
            sub_79B70(dword_761BBC[player], off_524700);
            pause->flags |= 0x10;
        } else {
            playSound(3434);
            dword_761BB8 = player;
            for (i = 0; i < sub_1CDAE0(); i++) {
                if (!(dword_761C48[i]->flags & 1)) {
                    sub_2E68E0(i);
                    if (i != player)
                        sub_2E6A70(i);
                }
            }
            dword_789640 &= ~(1 << player);
            dword_7894FC &= ~(1 << player);
            pause->flags |= 0x20;
            pause->unk008 = 0.0f;
            if (sub_1CDAE0() > 1)
                pause->unk008 = 2.0f;
            sub_79B70(dword_761BBC[player], off_524700);
            gameSetPaused(1);
        }
    } else {
        playSound(3434);
        dword_761BB8 = sub_1CDAE0() - 1;
        for (i = 0; i < sub_1CDAE0(); i++) {
            PauseMenu *pause = dword_761C48[i];

            if (!(pause->flags & 1) || (pause->flags & 2))
                sub_2E68E0(i);
            pause->flags |= 0x20;
            pause->unk008 = 0.0f;
            if (sub_1CDAE0() > 1)
                pause->unk008 = 2.0f;
            sub_79B70(dword_761BBC[i], off_524700);
            gameSetPaused(1);
        }
        dword_789640 = 0;
        dword_7894FC = 0;
    }
}

static void sub_2E6D10(int player)
{
    if (player >= 0 && player < 4) {
        dword_761C48[player]->flags &= ~0x1A7;
        sub_78720(dword_761BBC[player]);
    }
}

/* closes the menu of a player */
void sub_2E6D40(int player)
{
    if (player >= 0 && player < 4) {
        PauseMenu *pause = dword_761C48[player];

        if (sub_2E68C0(dword_7B0C7C->controller) && (g_gameFlags & 0x40) && dword_7DE470 == 19)
            sub_56050(0, 0, (dword_4E8CF0 - 1) / 2, dword_4E8CF4 - 1);
        if (dword_761BB8 < 0 && !(pause->flags & 4)) {
            sub_2E6D10(player);
            dword_761C64 = 1;
            if (sub_2E4470(player) && 1 << player == sub_CB0F0())
                sub_CB110(&g_players[player]);
        } else if (!(pause->flags & 2)) {
            playSound(3434);
            sub_2E6870(player);
            sub_2E6A70(player);
        } else if (!(pause->flags & 8)) {
            sub_21780(3434);
            pause->flags &= ~2;
            pause->flags |= 0x20;
            sub_2E6870(player);
            sub_79B70(dword_761BBC[player], off_524700);
        }
        padConsumeAll(sub_356800(player));
    }
}

/* once every menu is closed the game goes on */
void sub_2E6E90(void)
{
    int i, count;

    if (dword_761BB8 >= 0 || dword_7DE30C == 8) {
        for (i = 0; i < sub_1CDAE0(); i++) {
            PauseMenu *pause = dword_761C48[i];
            if (dword_7DE30C == 7 && (pause->flags & 4))
                continue;
            if (pause->flags & 0x20)
                break;
        }
        if (i == sub_1CDAE0() && dword_761BB8 >= 0) {
            count = 0;
            dword_761BB8 = -1;
            for (i = 0; i < sub_1CDAE0(); i++) {
                int flags = dword_761C48[i]->flags;
                if (!(flags & 4)) {
                    if (flags & 2)
                        sub_2E6D40(i);
                    count++;
                }
            }
            if (count)
                gameSetPaused(0);
        }
    }
}

void sub_2E6F50(void)
{
    int i;

    for (i = 0; i < sub_1CDAE0(); i++)
        dword_761C48[i]->flags |= 0x40;
}

/* score of a player: kills of players of other teams, less the own mistakes */
int sub_2E6F80(PlayerResult *result)
{
    int i, total = 0;

    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        if (dword_7DE4C0[i] >= 0) {
            PlayerResult *other = sub_63EA0(dword_7DE4C0[i]);
            if (other && other->team != result->team)
                total += result->kills[other->unk00];
        }
    }
    if (g_gameFlags & 0x20)
        total -= result->kills[result->unk00];
    else if (g_gameFlags & 0x10)
        total -= result->unk4E;
    return total;
}

void sub_2E7010(int player)
{
    sub_2E6870(player);
    sub_70C30(unk_761418[player], 0);
}

/* the score of a player as a text: 0 it is a number, 1 a time or "-", -1 it has words */
int sub_2E7080(int player, int unused, int score, int lives, char *text, int kind)
{
    int result = 0;

    if ((byte_7DE455 == 1 && kind != 1 && kind != 2) || byte_7DE456 == 12) {
        result = 1;
        if (byte_7DE456 == 12) {
            if (!(dword_7A2BC8 & (1 << player))) {
                sub_64FC0(text, 0);
            } else if (score == -1000) {
                sprintf(text, sub_3D7B0(5843));
                result = -1;
            } else {
                sub_64FC0(text, score + 1000);
            }
        } else {
            sub_64FC0(text, score);
        }
    } else if (dword_7DE474) {
        if (lives > 0) {
            if (lives == 1) {
                sprintf(text, "%d ", lives);
                strcat(text, sub_3D7B0(1734));
                result = -1;
            } else {
                sprintf(text, "%d ", lives);
                strcat(text, sub_3D7B0(1733));
                result = -1;
            }
        } else if (score == 0x80000001) {
            sprintf(text, "-");
            result = 1;
        } else {
            sub_64FC0(text, score);
            result = 1;
        }
    } else if (byte_7DE455 == 5) {
        sub_64FC0(text, -score);
        result = 1;
    } else if (score == 0x80000001) {
        sprintf(text, "-");
        result = 1;
    } else {
        sprintf(text, "%d", score);
    }
    return result;
}

/* members of a team */
static int sub_2E7270(int team)
{
    int i, count = 0;

    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        if (dword_7DE4C0[i] >= 0) {
            Chr *chr = &g_chrs[dword_7DE4C0[i]];
            if (chr && sub_3568C0(chr->index) && chr->team == team)
                count++;
        }
    }
    return count;
}


/* the table of the players: number, score and name, or one line for each team. Returns its height; draw 0 only measures.
   kind is that of sub_2E7080 */
static float sub_2E72E0(Menu *menu, MenuItem *item, Rect *rect, int draw, int kind)
{
    char text[128];
    char count[8];
    float edge = sub_1CDAE0() == 1 ? (dword_74CF64 != 0) * 2 + 15 : (dword_74CF64 != 0) + 8;
    float x = rect->x0;
    float nameX = dword_4C0460 * 30.0f + rect->x0;
    float scoreX = rect->x1 - dword_4C0460 * 15.0f;
    float y = dword_7BA188 * 0.5f + rect->y0;
    Chr *own = dword_7B0C7C->prop->chr;
    float left = 0.0f;
    int teams;
    int font, lineHeight, i;
    unsigned int colour, shadow;

    if (sub_1CDAE0() == 1)
        font = 8;
    else
        font = sub_1CDAE0() == 2 ? 3 : 15;
    textSetFont(font);
    sub_1CDAE0();
    lineHeight = (int)(flt_7E7264 + 1.0f);
    sub_19D70(1);
    for (teams = 0, i = 0; i < g_numPlayers + dword_7A2958; i++) {
        if (dword_7DE4C0[i] >= 0) {
            Chr *chr = &g_chrs[dword_7DE4C0[i]];

            if (chr && sub_3568C0(chr->index)) {
                unsigned int alpha = (unsigned int)(menu->alpha * 127.0f);
                unsigned int half = (unsigned int)(menu->alpha * 64.0f);
                int marked;

                if (byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48))
                    continue;
                if (byte_7DE455 == 3) {
                    sub_2E4CF0(chr->team - 1, &colour, &shadow, menu->alpha);
                } else if (g_gameFlags & 1) {
                    if (teams & (1 << chr->team))
                        continue;
                    teams |= 1 << chr->team;
                    sub_2E4CF0(chr->team - 1, &colour, &shadow, menu->alpha);
                } else if (chr->index == own->index) {
                    if (kind != 1 && kind != 2 && chr->rank >= 0) {
                        colour = (alpha & 0xFF) | 0x40787800;
                        shadow = (alpha & 0xFF) | 0x5000;
                    } else {
                        colour = (alpha & 0xFF) | 0x7F1E1E00;
                        shadow = half & 0xFF;
                    }
                } else {
                    colour = (alpha & 0xFF) | 0x7F7F7F00;
                    shadow = half & 0xFF;
                }
                if (sub_1CDAE0() == 1)
                    textSetFont(8);
                sprintf(text, "%d", chr->rank);
                if (draw)
                    sub_42010(x, y, 0, text, colour, shadow, menu->unkAC - edge, menu->unkAC, menu->unkB4 + menu->unkAC,
                              menu->unkB4 + menu->unkAC + edge);
                if (byte_7DE455 == 1 && chr->unk080)
                    marked = sub_2E7080(chr->index, chr->rank, chr->unkA64, chr->lives, text, kind);
                else
                    marked = sub_2E7080(chr->index, chr->rank, chr->time, chr->lives, text, kind);
                if (marked > 0)
                    sub_3FA70(1);
                if (draw) {
                    left = scoreX - textWidth(text);
                    sub_42010(left, y, 0, text, colour, shadow, menu->unkAC - edge, menu->unkAC, menu->unkB4 + menu->unkAC,
                              menu->unkB4 + menu->unkAC + edge);
                }
                if (marked > 0)
                    sub_3FA70(0);
                if (byte_7DE455 != 3 && (g_gameFlags & 1) && !kind) {
                    sprintf(count, " (%d)", sub_2E7270(chr->team));
                    sub_64EF0(text, chr->team);
                    strcat(text, count);
                } else {
                    sprintf(text, "%s", (char *)chr->name);
                }
                textSetFont(font);
                if (draw) {
                    sub_40A40(text, left - (dword_7BA038 * 2.0f + nameX), 0, 1);
                    sub_42010(nameX, y, 0, text, colour, shadow, menu->unkAC - edge, menu->unkAC, menu->unkB4 + menu->unkAC,
                              menu->unkB4 + menu->unkAC + edge);
                    textSetScale(1.0f, 1.0f, 1.0f);
                }
                y += lineHeight;
            }
        }
    }
    y = (y - rect->y0) * dword_7BA030;      /* from here on the height of the list */
    if (draw && item && y != item->textHeight)
        sub_746D0(menu);
    return y;
}

/* draws the table as an item of a menu */
void sub_2EC900(Menu *menu, MenuItem *item, Rect *rect)
{
    if (sub_746C0() != 3 && sub_746C0() != 4 && sub_746C0() != 6)
        sub_2E72E0(menu, item, rect, 1, 0);
}

/* marks the uses that no button has; returns their number */
int sub_2E7940(int *missing)
{
    int i, count = 0;

    for (i = 0; i < NUM_BUTTONS; i++)
        missing[i] = 0;
    for (i = 0; i < 6; i++) {
        if (!CURRENT.map.button[i]) {
            missing[i] = 1;
            count++;
        }
    }
    for (i = 13; i < 18; i++) {
        if (!CURRENT.map.button[i]) {
            count++;
            missing[i] = 1;
        }
    }
    return count;
}

/* keep the edited settings */
void sub_2E7AD0(int inGame)
{
    if (CONTROLS.layout == 0)
        CONTROLS.custom = CURRENT.map;
    if (inGame) {
        *dword_7B0C7C->settings = CONTROLS;
        sub_CF2D0(dword_7B0C7C);
    } else {
        PlayerSettings *saved = sub_69620(frontVars.profile);

        *saved = CONTROLS;
        frontVars.changed |= 0x10000;
    }
}

void sub_2E7B70(Menu *menu)
{
    if (dword_79094C <= 100) {
        sub_2E7AD0(1);
        sub_79B70(dword_761BBC[dword_7BA9E0], off_524A40);
    } else {
        dword_78963C = 1;
        sub_2E7AD0(0);
        sub_79C00(sub_2CF4F0());
        sub_79C00(sub_2CF4F0());
    }
}

void sub_2E7C20(Menu *menu)
{
    if (dword_79094C <= 100) {
        sub_79B70(dword_761BBC[dword_7BA9E0], off_524A40);
    } else {
        dword_78963C = 0;
        sub_79C00(sub_2CF4F0());
        sub_79C00(sub_2CF4F0());
    }
}

void sub_2E7C70(Menu *menu)
{
    if (dword_79094C <= 100)
        sub_79C00(dword_761BBC[dword_7BA9E0]);
    else
        sub_79C00(sub_2CF4F0());
}

/* list of the uses without a button */
void sub_2E7CA0(Menu *menu)
{
    int missing[NUM_BUTTONS];
    int count = sub_2E7940(missing);
    int i;

    sub_71C50(0x30504);
    if (count <= (sub_1CDAE0() == 1 ? 6 : 4)) {
        sub_79D60(sub_3D7B0(6159), -1, 0x800, 0.0f, 0, 0);
        sub_795B0(2.0f);
        for (i = 0; i < NUM_BUTTONS; i++) {
            if (missing[i]) {
                char *text = sub_3D7B0(dword_524870[i]);
                sub_79D60(text, -1, 0, 0.0f, 0, 0);
            }
        }
    } else {
        sub_79D60(sub_3D7B0(6160), -1, 0x800, 0.0f, 0, 0);
    }
}

/* keep the layout? */
void sub_2E7D50(Menu *menu)
{
    sub_71B10(1, 2.0f, 1, 1);
    sub_79D60(sub_3D7B0(6123), -1, 0x32C04, 0.0f, 0, 0);
    sub_78540();
    sub_79D60(sub_3D7B0(6041), 0, 0x32C00, 0.0f, sub_2E7B70, 0);
    sub_79D60(sub_3D7B0(6042), 1, 0x32C00, 0.0f, sub_2E7C20, 0);
    sub_77110(menu, 1);
}

void sub_2E7DF0(void)
{
    if (CONTROLS.layout == 0) {
        sub_258870(&CONTROLS.custom);
        CURRENT.map = CONTROLS.custom;
    } else {
        sub_2588B0(CONTROLS.layout, &CURRENT.map);
    }
}

/* takes a use away from every other row */
void sub_2E7E50(Menu *menu, int use, int id)
{
    MenuItem *item = menu->items;

    if (id < LAST_ROW) {
        for (; item->id < LAST_ROW; item = item->next) {
            if (item->unkCC == use && item->id != id) {
                item->current = 0;
                item->unkCC = 0;
                item->flagsB8 &= ~0x10;
            }
        }
    }
}

/* is the part of the screen of this player a quarter? */
int sub_2E7EB0(int player)
{
    return dword_79094C <= 100 && sub_1CDAE0() > 2
         ? (sub_1CDAE0() == 4 ? 1 : (player == 1 || player == 2) ? 1 : 0)
         : 0;
}

int sub_2E7EF0(void)
{
    if (dword_79094C <= 100 && sub_1CDAE0() > 1)
        return 1;
    return 0;
}

static __inline int isDivided(void)
{
    if (sub_1CDAE0() > 1)
        return 1;
    return 0;
}

/* the uses a button can have */
static void sub_2E7F10(MenuItem *item)
{
    MenuOption *option;
    int i;

    sub_71750(item);
    option = menuGetOption(item, 0);
    option->unk04 = sub_3D7B0(6040);
    option->unk0C |= 8;
    option->value = 0;
    for (i = 0; i < 7; i++)
        sub_71750(item);
    for (i = 0; i < 6; i++) {
        if (dword_761BF0[i] != -1) {
            option = menuGetOption(item, dword_761BF0[i]);
            option->unk04 = sub_3D7B0(dword_524870[i]);
            option->value = i + 2;
        }
    }
    if (dword_761BF0[13] != -1) {
        option = menuGetOption(item, dword_761BF0[13]);
        option->unk04 = sub_3D7B0(dword_524870[13]);
        option->value = 15;
    }
}

/* the uses a direction of a stick can have */
static void sub_2E7FD0(MenuItem *item, int stick, int mode)
{
    MenuOption *option;
    int i;

    sub_7D480(0, 0.0f);
    for (i = 0; i < 5; i++) {
        int *added = sub_71750(item);
        sub_71CD0(added, 1);
    }
    option = menuGetOption(item, 0);
    option->unk04 = sub_3D7B0(6040);
    option->unk0C |= 8;
    option->value = 0;
    for (i = 14; i < NUM_BUTTONS; i++) {
        if (dword_5248F8[i].option[stick] != -1 && (dword_5248F8[i].mode == 2 || dword_5248F8[i].mode == mode)) {
            option = menuGetOption(item, dword_5248F8[i].option[stick]);
            option->unk04 = sub_3D7B0(dword_524870[i]);
            option->unk0C &= ~9;
            option->value = i + 2;
        }
    }
}

/* row `id` shows the use that has this button */
static void sub_2E80A0(Menu *menu, int id, int button)
{
    MenuItem *item = menuFindItem(menu, id);
    int i;

    if (item) {
        item->current = 0;
        item->unkCC = 0;
        for (i = 0; i < 14; i++) {
            if (CURRENT.map.button[i] == button && dword_761BF0[i] != -1) {
                item->current = dword_761BF0[i];
                item->unkCC = i + 2;
                item->flagsB8 &= ~0x10;
            }
        }
    }
}

static void sub_2E8150(Menu *menu, int id, int stick, int button)
{
    MenuItem *item = menuFindItem(menu, id);
    int i;

    if (item && sub_715D0(menu) == stick) {
        item->current = 0;
        item->unkCC = 0;
        for (i = 14; i < NUM_BUTTONS; i++) {
            if (CURRENT.map.button[i] == button && dword_5248F8[i].option[stick] != -1) {
                item->current = dword_5248F8[i].option[stick];
                item->unkCC = i + 2;
                item->flagsB8 &= ~0x10;
            }
        }
    }
}

/* a row for two buttons that have the same use */
static void sub_2E83A0(Menu *menu, int stick, int id, int button1, int button2)
{
    int option1 = -1, option2 = -1;
    MenuItem *item = menuFindItem(menu, id);
    int i;

    if (item && sub_715D0(menu) == stick) {
        item->current = 0;
        item->unkCC = 0;
        for (i = 0; i < 14; i++) {
            if (CURRENT.map.button[i] == button1 && dword_5248F8[i].option[stick] != -1)
                option1 = dword_5248F8[i].option[stick];
            if (CURRENT.map.button[i] == button2 && dword_5248F8[i].option[stick] != -1)
                option2 = dword_5248F8[i].option[stick];
        }
        if (option1 == option2 && option1 != -1) {
            item->current = option1;
            item->flagsB8 &= ~0x10;
        }
    }
}

/* marks the rows with the same use as the one highlighted */
void sub_2E8490(Menu *menu)
{
    int use = menu->list->unkCC;
    int id = menu->item;
    MenuItem *item = menu->items;

    if (use == 0) {
        for (; item->id < LAST_ROW; item = item->next)
            if (item->id > 2)
                item->flagsB8 &= ~0x10;
    } else if (id < LAST_ROW) {
        for (; item->id < LAST_ROW; item = item->next) {
            if (item->unkCC == use && item->id > 2 && item->id != id && id != -1)
                item->flagsB8 |= 0x10;
            else
                item->flagsB8 &= ~0x10;
        }
    }
}

/* fills the rows from the layout */
static void sub_2E8520(Menu *menu)
{
    sub_2E80A0(menu, 5, 0x8000);
    sub_2E80A0(menu, 3, 0x400);
    sub_2E80A0(menu, 16, 0x1000);
    sub_2E80A0(menu, 6, 0x4000);
    sub_2E80A0(menu, 4, 0x800);
    sub_2E80A0(menu, 13, 0x2000);
    sub_2E80A0(menu, 7, 0x10);
    sub_2E80A0(menu, 8, 0x40);
    sub_2E80A0(menu, 9, 0x20);
    sub_2E80A0(menu, 10, 0x80);
    sub_2E8150(menu, 11, 0, 4);
    sub_2E8150(menu, 12, 0, 3);
    sub_2E8150(menu, 14, 0, 2);
    sub_2E8150(menu, 15, 0, 1);
    sub_2E83A0(menu, 0, 17, 4, 8);
    sub_2E83A0(menu, 0, 18, 1, 2);
    sub_2E8150(menu, 11, 1, 4);
    sub_2E8150(menu, 12, 1, 3);
    sub_2E8150(menu, 14, 1, 2);
    sub_2E8150(menu, 15, 1, 1);
    sub_2E83A0(menu, 1, 17, 4, 8);
    sub_2E83A0(menu, 1, 18, 1, 2);
}

static void sub_2E86A0(void)
{
    int i;

    for (i = 0; i < 6; i++)
        CURRENT.map.button[i] = 0;
    for (i = 13; i < 14; i++)
        CURRENT.map.button[i] = 0;
    for (i = 14; i < NUM_BUTTONS; i++)
        if (dword_5248F8[i].option[0] != -1)
            CURRENT.map.button[i] = 0;
}

static __inline void setButton(Menu *menu, int id, int button)
{
    int current = menuFindItem(menu, id)->current;
    int i;

    for (i = 0; i < 14; i++) {
        if (dword_761BF0[i] == current) {
            CURRENT.map.button[i] = button;
            break;
        }
    }
}

static void sub_2E8760(Menu *menu, int id, int stick, int button)
{
    int current = menuFindItem(menu, id)->current;
    int i;

    for (i = 14; i < NUM_BUTTONS; i++) {
        if (dword_5248F8[i].option[stick] == current) {
            CURRENT.map.button[i] = button;
            break;
        }
    }
}

static void sub_2E87B0(Menu *menu, int id, int stick, int button1, int button2)
{
    int count = 0;

    if (sub_715D0(menu) == stick && menuFindItem(menu, id)) {
        int current = menuFindItem(menu, id)->current;
        int i;

        for (i = 0; i < 14; i++) {
            if (dword_5248F8[i].option[stick] == current) {
                if (count == 0) {
                    CURRENT.map.button[i] = button1;
                    count++;
                } else {
                    CURRENT.map.button[i] = button2;
                    count++;
                }
            }
        }
    }
}

/* makes the layout from the rows */
static void sub_2E8840(Menu *menu)
{
    sub_2E86A0();
    setButton(menu, 5, 0x8000);
    setButton(menu, 16, 0x1000);
    setButton(menu, 13, 0x2000);
    setButton(menu, 3, 0x400);
    setButton(menu, 6, 0x4000);
    setButton(menu, 4, 0x800);
    setButton(menu, 7, 0x10);
    setButton(menu, 8, 0x40);
    setButton(menu, 9, 0x20);
    setButton(menu, 10, 0x80);
    sub_2E8760(menu, 11, sub_715D0(menu), 4);
    sub_2E8760(menu, 12, sub_715D0(menu), 3);
    sub_2E8760(menu, 14, sub_715D0(menu), 2);
    sub_2E8760(menu, 15, sub_715D0(menu), 1);
    sub_2E87B0(menu, 17, sub_715D0(menu), 4, 8);
    sub_2E87B0(menu, 18, sub_715D0(menu), 1, 2);
}

/* another layout was chosen: the own one is kept first */
void sub_2E8B70(Menu *menu, MenuItem *item)
{
    Menu *rows = CURRENT.unk1DC;

    if (sub_74760(menu)) {
        if (CONTROLS.layout == 0) {
            sub_2E8840(rows);
            CONTROLS.custom = CURRENT.map;
        }
        CONTROLS.layout = item->current;
        dword_7894F8 = 0;
        sub_2E7DF0();
        sub_2E8520(rows);
    }
}

void sub_2E8C00(void)
{
    int i, j;

    for (i = 0; i < NUM_BUTTONS; i++) {
        dword_761BF0[i] = -1;
        for (j = 0; j < sizeof(dword_5248D8) / sizeof(dword_5248D8[0]); j++) {
            if (i == dword_5248D8[j]) {
                dword_761BF0[i] = j + 1;
                break;
            }
        }
    }
}

/* choose the own layout */
void sub_2E8C50(Menu *menu)
{
    CONTROLS.layout = 0;
    sub_75430(menu->items, 0);
}

/* chooses the own layout: the first time without asking, which sets flag 0x100; when the flag is set it asks before */
void sub_2E8C80(Menu *menu)
{
    if (CONTROLS.unk02 & 0x100) {
        if (sub_2E7EB0(menu->player)) {
            Menu *box = sub_7A420(menu, sub_3D7B0(6074), sub_2E8C50, 0, 80.0f, 18);

            sub_2E4620(box);
            box->unk64 -= 5.0f;
        } else {
            sub_7A080(menu, sub_3D7B0(6074), sub_2E8C50, 0);
        }
    } else {
        CONTROLS.unk02 |= 0x100;
        CONTROLS.layout = 0;
        sub_75430(menu->items, 0);
    }
}

/* the rows can only be changed in the own layout */
void sub_2E8D60(Menu *menu)
{
    MenuItem *item;
    int i;

    if (CONTROLS.layout == 0) {
        for (i = 2; i < 19; i++) {
            item = menuFindItem(menu, i);
            if (item)
                item->flags &= ~5;
        }
    } else {
        for (i = 2; i < 19; i++) {
            item = menuFindItem(menu, i);
            if (item)
                item->flags |= 5;
        }
    }
}

void sub_2E8DC0(Menu *menu)
{
    if (CONTROLS.layout == 0) {
        if (CURRENT.lastItem > 2 && CURRENT.lastItem != menu->item) {
            MenuItem *item = menuFindItem(menu, CURRENT.lastItem);
            sub_2E7E50(menu, item->unkCC, CURRENT.lastItem);
        } else
            sub_2E8490(menu);
        CURRENT.lastItem = menu->item;
    }
}

static __inline void addButton(int text, int id)
{
    sub_79D60(sub_3D7B0(text), id, 0, 0.2f, 0, 0);
    sub_7D480(0, 0.0f);
    sub_2E7F10(sub_71630());
    sub_71630();
}

static __inline void addStick(int text, int id, int mode)
{
    sub_79D60(sub_3D7B0(text), id, 0, 0.0f, 0, 0);
    sub_2E7FD0(sub_71630(), 0, mode);
}

/* the rows of the layout screen */
void sub_2E8E40(Menu *menu)
{
    CURRENT.lastItem = 0;
    sub_71B10(1, 0.0f, 1, 1);
    if (dword_79094C <= 100 && sub_1CDAE0() > 1)
        sub_780E0(73.0f, 0);
    else
        sub_780E0(76.0f, 0);
    sub_71C50(0x2100);
    sub_715C0();
    addButton(6495, 3);
    addButton(6496, 4);
    addButton(6493, 5);
    addButton(6494, 6);
    addButton(6485, 7);
    addButton(6483, 8);
    addButton(6486, 9);
    addButton(6484, 10);
    addStick(6502, 11, 1);
    addStick(6503, 12, 0);
    addButton(6504, 13);
    addStick(6499, 14, 1);
    addStick(6500, 15, 0);
    addButton(6501, 16);
    sub_79D60("\vB", 17, 4, 0.0f, 0, 0);
    sub_7D480(0, 0.0f);
    menuAddOption((int)sub_3D7B0(6112));
    sub_79D60("\vA", 18, 4, 0.0f, 0, 0);
    sub_7D480(0, 0.0f);
    menuAddOption((int)sub_3D7B0(6102));
    sub_782C0();
    sub_781A0();
    sub_2E8520(menu);
}

void sub_2E9250(Menu *menu)
{
    MenuItem *item = menuFindItem(menu, CURRENT.lastItem);

    sub_2E7E50(menu, item->unkCC, CURRENT.lastItem);
    sub_77400(menu->parent, off_524A10);
}

/* the layout screen */
void sub_2E92A0(Menu *menu)
{
    CURRENT.unk1DC = menu;
    if (dword_79094C <= 100)
        sub_2E0500(&dword_761C48[dword_7BA9E0]->picture, -40.0f, 25.0f, 0, 0, isDivided());
    else
        sub_2E0500(&unk_789520, -40.0f, 20.0f, 0, 1, 0);
    sub_75B70(0, sub_3D7B0(6052), 92.0f, 0, sub_2E9250);
    sub_70F40(menu);
    sub_2E8E40(menu);
    if (dword_79094C <= 100) {
        if (sub_1CDAE0() > 1) {
            sub_2E4620(menu);
            menu->unk64 -= 6.5f;
        } else {
            sub_771D0(dword_7BB1E8);
            menu->unk64 -= 5.5f;
        }
    } else {
        sub_771D0(dword_7BB1E8);
    }
    sub_74A00(0, sub_3D7B0(6694), 1, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
}

/* left and right go to the next group of rows when the screen is divided */
void sub_2E93E0(Menu *menu)
{
    PadPicture *picture;

    if (dword_79094C <= 100)
        picture = &dword_761C48[dword_7BA9E0]->picture;
    else
        picture = &unk_789520;
    if (picture->left > 0)
        picture->left--;
    if (picture->right > 0)
        picture->right--;
    if (menu->item > -1)
        dword_789500 = menu->item;
    sub_2E8DC0(menu);
    if (dword_79094C <= 100 && sub_1CDAE0() > 1 && menuGetFocused(CURRENT.root) != menu && picture->show) {
        if (padGetButtons(sub_356800(menu->player)) & 0x400) {
            if (dword_789500 < 5)
                menu->item = 17;
            else if (dword_789500 < 11)
                menu->item = 3;
            else if (dword_789500 < 14)
                menu->item = 7;
            else
                menu->item = dword_789500 < 17 ? 11 : 14;
            dword_789500 = menu->item;
            picture->left = 8;
        } else if (padGetButtons(sub_356800(menu->player)) & 0x800) {
            if (dword_789500 < 5)
                menu->item = 5;
            else if (dword_789500 < 11)
                menu->item = 11;
            else if (dword_789500 < 14)
                menu->item = 14;
            else
                menu->item = dword_789500 < 17 ? 17 : 3;
            dword_789500 = menu->item;
            picture->right = 8;
        }
    }
}

/* the arrows on both sides of the picture of the controller, with the names of the pages beside it. */
static void sub_2E9590(Menu *menu, float x0, float y, float x1, float alpha)
{
    PadPicture *picture = dword_79094C <= 100 ? &dword_761C48[dword_7BA9E0]->picture : &unk_789520;
    int left = 3, right = 3;
    unsigned int colour = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    int leftColour, rightColour;

    x0 += 3.0f;
    x1 -= 3.0f;
    textSetFont(21);
    if (menuGetFocused(CURRENT.root) != menu) {
        if (picture->left > 0) {
            left = 2;
            right = 1;
        } else {
            left = 1;
            right = picture->right > 0 ? 2 : 1;
        }
    } else {
        colour = ((unsigned int)(alpha * 64.0f) & 0xFF) | 0x40404000;
    }
    leftColour = colourScaleAlpha(sub_70D10(menu->items, left), alpha);
    rightColour = colourScaleAlpha(sub_70D10(menu->items, right), alpha);
    sub_81B20(x0, y, dword_4C0460 * 16.0f + x0, dword_4C0460 * 16.0f + y, leftColour);
    sub_81AD0(x1 - dword_4C0460 * 16.0f, y, x1, dword_4C0460 * 16.0f + y, rightColour);
    sub_41DC0(dword_4C0460 * 16.0f + x0, y, sub_3D7B0(6495), colour);
    sub_41DC0(x1 - dword_4C0460 * 16.0f - textWidth(sub_3D7B0(6496)), y, sub_3D7B0(6496), colour);
}

/* the page with the picture of the controller */
void sub_2E97C0(Menu *menu)
{
    float x0 = menu->unkA8;
    float y0 = menu->unkAC;
    float x = menu->unkB0 * 0.225f + x0;
    float y = menu->unkB4 * 0.57f + y0;
    float middle = menu->unkB0 * 0.5f + x0;
    float bottom = menu->unkB4 * 0.45f + y0;
    float top = bottom - 20.0f;

    if (dword_79094C <= 100) {
        if (sub_1CDAE0() <= 1) {
            sub_2E42F0(x, y, menu->alpha * 0.85f);
        } else {
            top -= dword_7BA188 * 6.3f;
            bottom -= dword_7BA188 * 6.3f;
            sub_2E9590(menu, x0, top, menu->unkB0 + x0, menu->alpha);
        }
    } else {
        sub_2E42F0(x, y, menu->alpha);
    }
    if (menuGetFocused(CURRENT.root) == menu) {
        if (dword_79094C <= 100)
            sub_2E4290(&dword_761C48[dword_7BA9E0]->picture, menu, 1, 0, x, y, middle, bottom, top);
        else
            sub_2E4290(&unk_789520, menu, 1, 0, x, y, middle, bottom, top);
    } else {
        if (dword_79094C <= 100)
            sub_2E4290(&dword_761C48[dword_7BA9E0]->picture, menu, 0, 0, x, y, middle, bottom, top);
        else
            sub_2E4290(&unk_789520, menu, 0, 0, x, y, middle, bottom, top);
    }
}

void sub_2E99E0(Menu *menu)
{
    CONTROLS.layout = 0;
    sub_75430(menu->items, 0);
    sub_77400(menu->parent, off_524A00);
}

void sub_2E9A20(Menu *menu)
{
    sub_75B70(0x40000000, 0, 0.0f, 0, 0);
    sub_78E50(menu, off_524A00, 2);
    sub_78E50(menu, off_524A10, 2);
    sub_77400(menu, off_524A10);
    dword_78963C = 0;
    sub_75E70();
    menu->unk210 = 1.5f;
}

/* fills the options from the settings */
static void sub_2E9A80(Menu *menu)
{
    int flags = (unsigned short)CONTROLS.unk02;

    menuFindItem(menu, 1)->current = CONTROLS.unk74;
    menuFindItem(menu, 5)->current = !(flags & 2);
    menuFindItem(menu, 7)->current = !(flags & 4);
    menuFindItem(menu, 4)->current = (flags & 8) != 0;
    menuFindItem(menu, 3)->current = flags & 1;
    menuFindItem(menu, 2)->current = (flags & 0x80) != 0;
    menuFindItem(menu, 6)->current = CONTROLS.unk68;
    if (flags & 0x10) {
        switch (flags & 0x60) {
        case 0x60:
            menuFindItem(menu, 8)->current = 3;
            break;
        case 0x40:
            menuFindItem(menu, 8)->current = 1;
            break;
        case 0x20:
            menuFindItem(menu, 8)->current = 2;
            break;
        }
    } else {
        menuFindItem(menu, 8)->current = 0;
    }
}

/* and back */
static void sub_2E9BC0(Menu *menu)
{
    CONTROLS.unk02 &= ~2;
    if (menuFindItem(menu, 5)->current == 0)
        CONTROLS.unk02 |= 2;
    CONTROLS.unk02 &= ~4;
    if (menuFindItem(menu, 7)->current == 0)
        CONTROLS.unk02 |= 4;
    CONTROLS.unk02 &= ~8;
    if (menuFindItem(menu, 4)->current == 1)
        CONTROLS.unk02 |= 8;
    CONTROLS.unk02 &= ~1;
    if (menuFindItem(menu, 3)->current == 1)
        CONTROLS.unk02 |= 1;
    CONTROLS.unk02 &= ~0x80;
    if (menuFindItem(menu, 2)->current)
        CONTROLS.unk02 |= 0x80;
    CONTROLS.unk68 = menuFindItem(menu, 6)->current;
    CONTROLS.unk02 &= ~0x60;
    if (menuFindItem(menu, 8)->current == 0) {
        CONTROLS.unk02 &= ~0x10;
    } else {
        CONTROLS.unk02 |= 0x10;
        switch (menuFindItem(menu, 8)->current) {
        case 1:
            CONTROLS.unk02 |= 0x40;
            break;
        case 2:
            CONTROLS.unk02 |= 0x20;
            break;
        case 3:
            CONTROLS.unk02 |= 0x60;
            break;
        }
    }
    CONTROLS.unk74 = menuFindItem(menu, 1)->current;
}

/* use the settings and close the question and the options */
void sub_2E9DF0(Menu *menu)
{
    *dword_7B0C7C->settings = CONTROLS;
    sub_CF2D0(dword_7B0C7C);
    sub_79C00(dword_761BBC[dword_7BA9E0]);
    sub_79C00(dword_761BBC[dword_7BA9E0]);
}

void sub_2E9E50(Menu *menu)
{
    *dword_7B0C7C->settings = CONTROLS;
    sub_CF2D0(dword_7B0C7C);
    sub_79C00(dword_761BBC[dword_7BA9E0]);
}

void sub_2E9EA0(Menu *menu)
{
    sub_79C00(dword_761BBC[dword_7BA9E0]);
}

/* keep the changes? */
void sub_2E9EC0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6052), 65.0f, 0, 0);
    sub_71B10(1, 2.0f, 1, 1);
    sub_79D60(sub_3D7B0(6123), -1, 0x32C04, 0.0f, 0, 0);
    sub_78540();
    sub_79D60(sub_3D7B0(6041), 0, 0x32400, 0.0f, dword_79094C <= 100 ? sub_2E9DF0 : sub_2CBE00, 0);
    sub_79D60(sub_3D7B0(6042), 1, 0x32400, 0.0f, dword_79094C <= 100 ? sub_2E9EA0 : sub_2D0970, 0);
    sub_77110(menu, 1);
    sub_771D0(dword_7BB1E8);
    sub_71E60();
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
}

/* leaves the options; asks when something was changed */
void sub_2E9FC0(Menu *menu)
{
    if (dword_79094C <= 100) {
        if (memcmp(dword_7B0C7C->settings, &CONTROLS, sizeof(PlayerSettings)) != 0) {
            sub_79B70(dword_761BBC[dword_7BA9E0], off_524A30);
        } else {
            sub_79C00(dword_761BBC[dword_7BA9E0]);
            sub_79B70(dword_761BBC[dword_7BA9E0], off_524700);
        }
    } else if (sub_2CBDA0() || sub_2CBCE0()) {
        sub_79B70(sub_2CF4F0(), off_524A30);
    } else if (dword_78963C) {
        sub_2CBD20();
    } else {
        sub_79C00(sub_2CF4F0());
    }
}

/* an arrow behind the row that opens another screen */
void sub_2EA080(Menu *menu, MenuItem *item, Rect *rect)
{
    float scale = dword_79094C <= 100 ? 2.0f : 1.5f;
    int width, height;
    int colour, colour2;

    if (sub_2E7EB0(menu->player)) {
        scale = 1.5f;
        textSetFont(1);
    } else {
        textSetFont(3);
    }
    width = (int)textWidth("\v2");
    height = (int)textHeight("\v2");
    sub_75F60(menu, item, &colour, &colour2);
    if (menu->list == item)
        sub_41E30(rect->x1 - width * scale, (rect->y1 - rect->y0 - height) * 0.6f + rect->y0, "\v2", colour, colour2);
    else
        sub_41DC0(rect->x1 - width * scale, (rect->y1 - rect->y0 - height) * 0.6f + rect->y0, "\v2",
                  ((int)(menu->alpha * 127.0f) & 0xFF) | 0x28282800);
}

void sub_2CBD80(void);

/* to the layout screen */
void sub_2EA210(Menu *menu)
{
    if (dword_79094C <= 100) {
        dword_7894F8 = 0;
        sub_2E7DF0();
        sub_2E8C00();
        sub_79B70(dword_761BBC[menu->player], off_524A20);
    } else {
        sub_2CBD80();
    }
}


/* bar of the option with a value from 0 to 1 */
void sub_2EA250(Menu *menu, MenuItem *item, Rect *rect)
{
    float value = CONTROLS.unk78;
    float alpha, height, width;
    unsigned int colour, colour2, colour3;

    if (menu->item == item->id)
        alpha = sub_2E6430(menu->alpha);
    else
        alpha = menu->alpha;
    colour = colourScaleAlpha(0x11193C7F, alpha);
    colour2 = colourScaleAlpha(0x11193C7F, alpha);
    colour3 = colourScaleAlpha(0x69737F7F, alpha);
    height = textHeight(item->text);
    textSetFont(item->font);
    width = rect->x1 - rect->x0 - textWidth(item->text) - 25.0f;
    width = width > 200.0f ? 200.0f : width;
    sub_814B0(value, (int)(rect->x1 - width - 5.0f), (int)((rect->y1 - rect->y0 - height) * 0.5f + rect->y0), (int)width,
              (int)height, colour, colour2, colour3, 0);
}

/* the options */
void sub_2EA3F0(Menu *menu)
{
    int small = sub_2E7EB0(menu->player);
    int divided = sub_2E7EF0();
    int flags = divided ? 0x100 : 0x400;
    int font;
    MenuItem *item;

    if (divided) {
        font = small ? 15 : 18;
    } else {
        font = 3;
        sub_71C50(0x2000);
    }
    if (divided) {
        item = sub_79D60(sub_3D7B0(6051), 0, 0x24500, 0.0f, sub_2EA210, sub_2EA080);
        sub_71B10(1, 0.0f, 1, 1);
    } else {
        sub_71B10(1, 1.0f, 1, 1);
        item = sub_79D60(sub_3D7B0(6051), 0, flags | 0x24000, 0.0f, sub_2EA210, sub_2EA080);
    }
    sub_7D480(flags | 0x400000, 0.0f);
    menuAddOption((int)sub_3D7B0(dword_4DD4C0[CONTROLS.layout]));
    item->font = font;
    item->unkBC = font;
    item = sub_79D60(sub_3D7B0(6153), 1, flags | 0x20000, 0.0f, 0, 0);
    item->font = font;
    sub_7D480(flags, 0.0f);
    menuAddOption((int)sub_3D7B0(6154));
    menuAddOption((int)sub_3D7B0(6155));
    menuAddOption((int)sub_3D7B0(6156));
    item->unkBC = font;
    item = sub_79D60(sub_3D7B0(6134), 3, flags | 0x20000, 0.0f, 0, 0);
    item->font = font;
    sub_7D480(flags, 0.0f);
    menuAddOnOff();
    item->unkBC = font;
    item = sub_79D60(sub_3D7B0(6146), 2, flags | 0x20000, 0.0f, 0, 0);
    item->font = font;
    sub_7D480(flags, 0.0f);
    menuAddOnOff();
    item->unkBC = font;
    item = sub_79D60(sub_3D7B0(6137), 4, flags | 0x20000, 0.0f, 0, 0);
    item->font = font;
    sub_7D480(flags, 0.0f);
    menuAddOnOff();
    item->unkBC = font;
    item = sub_79D60(sub_3D7B0(6135), 5, flags | 0x20000, 0.0f, 0, 0);
    sub_7D480(flags, 0.0f);
    menuAddOption((int)sub_3D7B0(6125));
    menuAddOption((int)sub_3D7B0(6126));
    item->unkBC = font;
    item->font = font;
    item = sub_79D60(sub_3D7B0(6095), 7, flags | 0x20000, 0.0f, 0, 0);
    item->font = font;
    sub_7D480(flags, 0.0f);
    menuAddOption((int)sub_3D7B0(6125));
    menuAddOption((int)sub_3D7B0(6126));
    item->unkBC = font;
    item = sub_79D60(sub_3D7B0(6147), 6, flags | 0x20000, 0.0f, 0, 0);
    item->font = font;
    sub_7D480(flags, 0.0f);
    menuAddOption((int)sub_3D7B0(6138));
    menuAddOption((int)sub_3D7B0(6139));
    menuAddOption((int)sub_3D7B0(6140));
    menuAddOption((int)sub_3D7B0(6141));
    menuAddOption((int)sub_3D7B0(6142));
    item->unkBC = font;
    if (small && g_language != 3)
        sub_71630()->kind = 4;
    item = sub_79D60(sub_3D7B0(6149), 8, flags | 0x20000, 0.0f, 0, 0);
    item->font = font;
    sub_7D480(flags, 0.0f);
    menuAddOption((int)sub_3D7B0(6850));
    menuAddOption((int)sub_3D7B0(6143));
    menuAddOption((int)sub_3D7B0(6144));
    menuAddOption((int)sub_3D7B0(6145));
    item->unkBC = font;
    item = sub_79D60(sub_3D7B0(6157), 9, flags, 0.0f, 0, sub_2EA250);
    item->font = font;
    item->unkBC = font;
    sub_79710(1);
    if (dword_79094C > 100)
        sub_795F0();
    sub_79D60(sub_3D7B0(6920), 10, flags | 0x10000, 0.0f, dword_79094C <= 100 ? sub_2E9E50 : sub_2CBE00, 0);
    sub_79D60(sub_3D7B0(6923), 11, flags | 0x10000, 0.0f, dword_79094C <= 100 ? sub_2E9EA0 : sub_2D0970, 0);
    sub_2E9A80(menu);
}

void sub_2EA8E0(Menu *menu)
{
    int small = sub_2E7EB0(menu->player);
    int divided = sub_2E7EF0();

    if (small) {
        sub_75B70(0x40003000, sub_3D7B0(6052), 98.0f, 0, sub_2E9FC0);
    } else if (divided) {
        float height = g_language == 1 ? 88.0f : 80.0f;
        sub_75B70(0x40002000, sub_3D7B0(6052), height, 0, sub_2E9FC0);
    } else {
        float height = g_language == 1 ? 92.0f : 80.0f;
        sub_75B70(0x2000, sub_3D7B0(6052), height, 0, sub_2E9FC0);
    }
    if (divided)
        sub_78050(60.0f, 0);
    sub_2EA3F0(menu);
    if (divided)
        sub_781A0();
    if (dword_79094C <= 100) {
        sub_2E4620(menu);
        if (sub_1CDAE0() > 1 && (menu->player == 0 || (menu->player == 1 && sub_1CDAE0() == 4)))
            menu->unk64 += 5.0f;
    } else {
        sub_771D0(dword_7BB1E8);
    }
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    if (small)
        menu->unk210 = 1.5f;
    else
        menu->unk210 = divided ? 1.3f : 1.2f;
}

void sub_2EAB30(Menu *menu)
{
    sub_2E9BC0(menu);
    if (menu->item == 9) {
        float old = CONTROLS.unk78;

        sub_74910(menu, 0, 1);
        if (menu->buttons & 0x40000) {
            if (CONTROLS.unk78 > 0.0f) {
                CONTROLS.unk78 -= 0.05f;
                if (CONTROLS.unk78 < 0.0f)
                    CONTROLS.unk78 = 0.0f;
            }
        } else if (menu->buttons & 0x80000) {
            if (CONTROLS.unk78 < 1.0f) {
                CONTROLS.unk78 += 0.05f;
                if (CONTROLS.unk78 > 0.9999f)
                    CONTROLS.unk78 = 1.0f;
            }
        }
        if (old != CONTROLS.unk78 && dword_7BA16C)
            playSound(dword_7BA178->unk08);
    } else if (menu->item == 0) {
        sub_74950(menu, 0, sub_3D7B0(6124));
        sub_74910(menu, 0, 0);
    } else if (menu->item == 10 || menu->item == 11) {
        sub_74950(menu, 0, sub_3D7B0(6694));
        sub_74910(menu, 0, 0);
    } else {
        sub_74950(menu, 0, sub_3D7B0(6694));
        sub_74910(menu, 0, 1);
    }
}

/* the page with the best weapons of a player: up to three lines, and the one he used most (guess) */
void sub_2EACB0(Menu *menu)
{
    int gap = (int)((dword_7E71C8->smallY ? 16 : 28) * dword_4C0464);
    int step = (int)((dword_7E71C8->smallY ? 15 : 26) * dword_4C0464);
    int y = (int)((dword_7E71C8->smallY ? 13 : 3) * dword_4C0464);
    int width = dword_4E8CF0;
    int font = sub_1CDAE0() == 1 ? 10 : (sub_1CDAE0() == 2 ? 3 : 18);
    int x, i, weapon;
    char *text;

    sub_19D70(1);
    if (sub_1CDAE0() > 2)
        step += 2;
    textSetFont(font);
    y = (int)(y + menu->unkAC);
    x = (int)(menu->unkB0 * 0.5f + menu->unkA8);
    text = sub_3D7B0(6171);
    sub_41E30(x - textWidth(text) * 0.5f, (float)y, text, 0x40787880, 0x5080);
    y += gap;
    for (i = 0; i < 3; i++) {
        if (sub_238D20(dword_7B0C7C->num, i)) {
            text = strFormat("%s", sub_238D20(dword_7B0C7C->num, i));
            sub_403D0(text, font, (float)width);
            sub_41E30(x - textWidth(text) * 0.5f, (float)y, text, 0x7F7F7F80, 0x50);
            y += step;
        }
    }
    y += gap;
    text = sub_3D7B0(6164);
    textSetFont(font);
    sub_41E30(x - textWidth(text) * 0.5f, (float)y, text, 0x40787880, 0x5080);
    y += gap;
    weapon = (int)statGet(45, dword_7B0C7C->num);
    if (weapon) {
        if (weapon == 70)
            text = sub_3D7B0(5921);
        else
            text = strFormat("%s", sub_3D7B0(dword_4FB190[weapon].name));
    } else {
        text = sub_3D7B0(6166);
    }
    sub_403D0(text, font, (float)width);
    sub_41E30(x - textWidth(text) * 0.5f, (float)y, text, 0x7F7F7F80, 0x50);
}

void sub_2EAF60(Menu *menu)
{
    hideMenu(0.0f);
    sub_2E6F50();
    sub_65470();
}

void sub_2EAFC0(Menu *menu)
{
    if (!sub_71DE0(menu)) {
        hideMenu(0.0f);
        sub_2E6F50();
        sub_65470();
    }
}

void sub_2EB030(void)
{
    hideMenu(0.8f);
    sub_2E6F50();
    sub_46280(-1);
    sub_65470();
}

void sub_2EB0A0(Menu *menu)
{
    sub_79B70(dword_761BBC[dword_7BA9E0], unk_524A50);
}

void sub_2EB0C0(Menu *menu)
{
    hideMenu(0.0f);
    sub_2E6F50();
    sub_359160();
    sub_653B0(0);
}

void sub_2EB130(Menu *menu)
{
    if (netIsHost())
        sub_2EB0C0(menu);
}

void sub_2EB140(Menu *menu)
{
    sub_359EB0(1, 0);
    sub_79C00(dword_761BBC[dword_7BA9E0]);
}

void sub_2EB170(Menu *menu)
{
    sub_75B70(0, 0, 90.0f, 0, sub_2EB140);
    sub_71B10(1, 1.0f, 1, 1);
    sub_79D60(sub_3D7B0(3725), -1, 0x10204, 0.0f, 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
}

void sub_2EB1F0(void)
{
    if (netIsClient()) {
        sub_79B70(dword_761BBC[dword_7BA9E0], off_524A60);
        sub_359EB0(1, 1);
    } else {
        hideMenu(0.0f);
        sub_2E6F50();
        sub_359160();
        sub_653B0(0);
    }
}

void sub_2EB280(Menu *menu)
{
    sub_2EB1F0();
}

void sub_2EB290(Menu *menu)
{
    hideMenu(0.0f);
    sub_2E6F50();
    sub_359160();
    sub_653B0(sub_25EE60(dword_7B0C7C->num));
}

static __inline float twice(float x)
{
    return x * 2.0f;
}

/* a font by the number of players on the screen */
static __inline int fontFor(int few, int many)
{
    if (sub_1CDAE0() <= 2)
        return few;
    return many;
}

/* no place is shown in these games (guess) */
static __inline int hidesPlace(void)
{
    if (byte_7DE455 == 10) {
        if (dword_79094C == 100)
            return 1;
    } else if (byte_7DE455 == 3 || byte_7DE455 == 7) {
        return 1;
    }
    return 0;
}

/* what a player has won: the name of the challenge, his place, and the medal with its name. Returns the height; draw 0 only measures. */
static float sub_2EB310(Menu *menu, Rect *rect, int draw)
{
    char  buffer[256];
    int   bigFont = fontFor(11, 7);
    int   smallFont = fontFor(4, 3);
    int   font = bigFont;
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x6E6E6E00;
    unsigned int shadow = (unsigned int)(menu->alpha * 127.0f) & 0xFF;
    int   done = 0;
    int   replay = dword_79094C == 100 && (dword_7DE45C & 0x1000000);
    char *line = 0;
    char *name = 0;
    char *title = 0;
    float left = rect->x0;
    float width = rect->x1 - rect->x0;
    int   iconWidth = (int)(dword_7BA038 * 8.0f);
    int   iconHeight = (int)(dword_7BA188 * 10.0f);
    float gap = dword_7BA038 * 2.0f;
    float textX = gap * 2.0f + (float)iconWidth + rect->x0;
    int   medal;
    float x, y;
    char *text;

    sub_19D70(1);
    if ((!(g_gameFlags & 0x40) && !(g_gameFlags & 0x8000000) && !replay) || !(dword_7DE45C & 0x1008000))
        medal = 0;
    else
        medal = 1;
    y = dword_7BA188 * 2.0f + rect->y0;
    if (sub_65210() && !hidesPlace()) {
        sub_656A0(buffer, g_chrs[sub_356800(dword_7BA9E0)].rank, 1, 0);
        name = buffer;
    }
    if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
        font = smallFont;
        if (dword_7DE45C & 0x10000)
            sub_22D460(&line, &name, &line);
        else if (dword_7DE45C & 0x8000)
            sub_22D410(&title, &name);
    }
    if (byte_7DE455 == 10 || (g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
        if ((g_gameFlags & 0x10000000) && (dword_7DE45C & 0x8000)) {
            textSetFont(11);
            title = sub_3D7B0(6182);
        } else if (dword_7DE45C & 0x20000) {
            title = sub_3D7B0(6170);
        } else if (dword_7DE45C & 0x10000) {
            title = sub_3D7B0(3736);
        } else if (dword_7DE45C & 0x8000) {
            if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
                if (dword_7DE45C & 0x40000)
                    title = sub_3D7B0(3738);
                else if (dword_7DE45C & 0x80000)
                    title = sub_3D7B0(3735);
            } else {
                title = sub_3D7B0(6169);
            }
        }
    }
    if (title && (name || line)) {
        unsigned int front = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
        unsigned int back = ((unsigned int)(menu->alpha * 30.0f) & 0xFF) | 0x7F141400;

        textSetFont(4);
        if (medal)
            x = textX;
        else
            x = (width - textWidth(textToUpper(title))) * 0.5f + left;
        if (draw)
            sub_41E30(x, y, textToUpper(title), front, back);
        y = textHeight(title) + dword_7BA188 + y;
        done = 1;
    }
    if (line) {
        unsigned int front = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
        unsigned int back = ((unsigned int)(menu->alpha * 20.0f) & 0xFF) | 0x46466E00;

        textSetFont(4);
        if (medal)
            x = textX;
        else
            x = (width - textWidth(line)) * 0.5f + left;
        if (draw)
            sub_41E30(x, y, line, front, back);
        y = textHeight(line) + dword_7BA188 + y;
    }
    if (name || (title && !done)) {
        text = name ? name : title;
        textSetFont(font);
        if (medal)
            x = textX;
        else
            x = (width - textWidth(text)) * 0.5f + left;
        if (draw)
            sub_41E30(x, y, text, colour, shadow);
        y = textHeight(text) + dword_7BA188 + y;
    }
    if (medal) {
        float top = dword_7BA188 * 2.0f + rect->y0;
        int   kind = sub_66430();
        float height;
        char *label;

        if (g_language == 4)
            label = textToUpper(strFormat("%s %s", sub_3D7B0(5737), sub_66470(kind)));
        else
            label = textToUpper(strFormat("%s %s", sub_66470(kind), sub_3D7B0(5737)));
        textSetFont(3);
        height = textHeight(label) + dword_7BA188;
        if (draw) {
            if ((float)iconHeight + top > height + y)
                y = (float)iconHeight + top - height;
            sub_41E30(textX, y, label, colour, shadow);
            y = height + dword_7BA188 + y;
            sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
            sub_2BF650(kind, (int)(dword_7BA038 * 2.0f + left), (int)top, iconWidth, iconHeight, menu->alpha);
        } else {
            y = height + dword_7BA188 + y;
            if ((float)iconHeight + top > y)
                y = (float)iconHeight + top;
        }
    }
    return y - rect->y0;
}

void sub_2EB9C0(Menu *menu, MenuItem *item, Rect *rect)
{
    sub_2EB310(menu, rect, 1);
}

/* a question with yes and no */
void sub_2EB9E0(Menu *menu)
{
    sub_71B10(1, 2.0f, 1, 1);
    sub_75B70(0xA000, 0, 65.0f, 0, dword_761C60);
    menu->previous = 0;
    menu->next = 0;
    sub_79D60(sub_3D7B0(dword_762A18), -1, 0x32804, 0.0f, 0, 0);
    sub_79710(1);
    if (dword_762A1C) {
        sub_79D60(sub_3D7B0(dword_762A1C), -1, 0x30904, 0.0f, 0, 0);
        sub_79710(1);
    }
    sub_79D60(sub_3D7B0(6041), 0, 0x32000, 0.0f, dword_761C5C, 0);
    sub_79D60(sub_3D7B0(6042), 1, 0x32000, 0.0f, dword_761C60, 0);
    sub_77110(menu, 1);
    sub_771D0(dword_7BB1E8);
    if (sub_2E7EB0(menu->player))
        menu->unk210 = 1.3f;
}

void sub_2EBB10(int text, int text2, MenuCallback yes, MenuCallback no, int flags)
{
    dword_789640 |= 1 << dword_7BA9E0;
    dword_762A18 = text;
    dword_762A1C = text2 < 0 ? 0 : text2;
    dword_761C5C = yes;
    dword_761C60 = no;
    sub_79B70(dword_761BBC[dword_7BA9E0], off_524A70)->flags |= flags;
}

void sub_2EBB80(Menu *menu)
{
    hideMenu(0.0f);
}

void sub_2EBBB0(Menu *menu)
{
    dword_789640 = 0;
    sub_7A7A0(menu);
}

void sub_2EBBC0(Menu *menu)
{
    hideMenu(0.0f);
    sub_2E6F50();
    sub_668F0();
    sub_653B0(0);
    dword_789640 = 0;
}

void sub_2EBC30(Menu *menu)
{
    if (byte_7DE455 == 10)
        sub_2EBB10(6056, 6062, sub_2EBBC0, sub_2EBBB0, 0);
    else
        sub_2EBB10(6053, 0, sub_2EBBC0, sub_2EBBB0, 0);
}

void sub_2EBCD0(Menu *menu)
{
    hideMenu(0.0f);
    sub_2E6F50();
    sub_668F0();
    sub_653B0(sub_25EE60(dword_7B0C7C->num));
    dword_789640 = 0;
}

void sub_2EBD50(Menu *menu)
{
    sub_2EBB10(6055, 6062, sub_2EBCD0, sub_2EBBB0, 0);
}

/* leave the game */
void sub_2EBDB0(void)
{
    PauseMenu *pause = dword_761C48[dword_7BA9E0];

    if (dword_7DE30C == 7 && netIsActive() && netIsHost() && onlineIsLive()) {
        sub_35EAF0();
        sub_35EC20(0, 64, 1);
        sub_35ECC0();
    }
    sub_79B70(dword_761BBC[dword_7BA9E0], 0);
    pause->unk00C = 0.0f;
    pause->flags |= 8;
    sub_2E6F50();
    sub_668F0();
    sub_65420();
    dword_789640 = 0;
}

void sub_2EBE60(Menu *menu)
{
    switch (menu->item) {
    case 64:
        sub_2EBDB0();
        break;
    case 65:
        sub_2EBBB0(menu);
        break;
    }
}

void sub_2EBE90(Menu *menu)
{
    int small = sub_2E7EB0(menu->player);

    sub_75B70(0x2000, 0, 82.0f, sub_2EBE60, 0);
    sub_71B10(1, 2.5f, 1, 1);
    if (small)
        sub_79D60(sub_3D7B0(6782), 62, 0x33D04, 0.0f, 0, 0);
    else
        sub_79D60(sub_3D7B0(6782), 62, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    if (small)
        sub_79D60(sub_3D7B0(6820), 64, 0x33100, 0.0f, 0, 0);
    else
        sub_79D60(sub_3D7B0(6820), 64, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    if (small)
        sub_79D60(sub_3D7B0(6789), 65, 0x33100, 0.0f, 0, 0);
    else
        sub_79D60(sub_3D7B0(6789), 65, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_77110(menu, 65);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
    menu->flags |= 0x80200;
}

void sub_2EC030(Menu *menu)
{
    dword_762A20 = 0;
    sub_79B70(dword_761BBC[dword_7BA9E0], off_524A80);
}

void sub_2EC060(Menu *menu)
{
    dword_762A20 = 1;
    sub_79B70(dword_761BBC[dword_7BA9E0], off_524A80);
}

void sub_2EC090(Menu *menu)
{
    hideMenu(0.0f);
    sub_2E6F50();
    sub_668F0();
    sub_65470();
}

void sub_2EC0F0(Menu *menu)
{
    if (g_gameFlags & 0x4000000)
        sub_2EBB10(6060, 0, sub_2EC090, sub_2EBBB0, 0);
    else if (byte_7DE455 == 10)
        sub_2EBB10(6059, 6062, sub_2EC090, sub_2EBBB0, 0);
    else
        sub_2EBB10(6059, 0, sub_2EC090, sub_2EBBB0, 0);
}

/* to the controller settings */
void sub_2EC1A0(Menu *menu)
{
    dword_7BA260[dword_7BA9E0].controls = *dword_7B0C7C->settings;
    dword_78963C = 0;
    sub_79B70(dword_761BBC[menu->player], off_524A40);
}

/* to the music and sound settings */
void sub_2EC1F0(Menu *menu)
{
    dword_7894FC |= 1 << dword_7BA9E0;
    sub_2C3300();
    sub_79B70(dword_761BBC[dword_7BA9E0], off_52377C);
}

void sub_2EC230(Menu *menu)
{
    sub_79B70(dword_761BBC[menu->player], off_524AE8);
}

void sub_2EC250(void)
{
    if (sub_358E50()) {
        dword_761C48[0]->flags |= 4;
        sub_79B70(dword_761BBC[0], off_5247B0);
    } else {
        dword_761C48[0]->flags |= 0x400;
        sub_79B70(dword_761BBC[0], off_524AD8);
    }
}

void sub_2EC2A0(Menu *menu)
{
    if (onlineIsLive() && (g_gameFlags & 0x40))
        sub_42640();
    if (netIsActive())
        sub_79B70(dword_761BBC[menu->player], off_524B5C);
    else
        sub_79B70(dword_761BBC[menu->player], off_524B6C);
}

void sub_2EC2F0(Menu *menu)
{
    sub_3A680(menu->player);
    sub_79B70(dword_761BBC[menu->player], off_524B4C);
}

void sub_2EC320(Menu *menu)
{
    sub_79B70(dword_761BBC[menu->player], off_524B1C);
}

/* every player takes the chosen team; what they were is killed */
void sub_2EC340(Menu *menu)
{
    Damage hit;
    int i;

    for (i = 0; i < sub_1CDAE0(); i++) {
        int player = sub_356800(i);
        Prop *prop;

        byte_7DE424[player] = menu->list->id;
        prop = g_players[player].prop;
        prop->chr->unk090 = 0;
        sub_B91F0(&hit);
        hit.target = prop;
        hit.weapon = prop;
        hit.attacker = prop;
        hit.unk48 = 0;
        sub_BABA0(&hit);
    }
    sub_2E6D40(menu->player);
}

/* fewer teams in this kind of game? */
static __inline int hasTwoTeams(void)
{
    if (byte_7DE455 == 9 && byte_7DE456 == 4)
        return 0;
    return 1;
}

void sub_2EC3D0(Menu *menu)
{
    sub_79D60(sub_3D7B0(2860), 1, 0, 0.0f, sub_2EC340, 0);
    sub_79D60(sub_3D7B0(2861), 2, 0, 0.0f, sub_2EC340, 0);
    sub_79D60(sub_3D7B0(2862), 3, hasTwoTeams(), 0.0f, sub_2EC340, 0);
    sub_79D60(sub_3D7B0(2863), 4, hasTwoTeams(), 0.0f, sub_2EC340, 0);
}

/* what a player sees who waits for the others */
void sub_2EC4A0(Menu *menu)
{
    int   font = textSetFont(fontFor(11, 9));
    int   line = (int)(flt_7E7264 * 1.1f);
    int   y = (int)((float)dword_7E71C8->y1 - sub_2E4540(dword_7B0C7C->controller) - dword_7E71C8->height * 0.46f);
    char *text;

    sub_19D70(1);
    text = sub_3D7B0(6167);
    sub_41E30((float)dword_7E71C8->cx - textWidth(text) * 0.5f, (float)y, text, 0x64646480, 0x40);
    textSetFont(sub_1CDAE0() > 2 ? 21 : 18);
    text = textWrap(sub_3D7B0(6070), (float)dword_7E71C8->width * 0.75f);
    dword_7E7260 = 1;
    sub_41E30((float)dword_7E71C8->cx, (float)(y + line), text, 0x64646480, 0x40);
    dword_7E7260 = 0;
    textSetFont(font);
}

void sub_2EC5F0(Menu *menu)
{
    if (padGetButtons(menu->player) & 0x200) {
        dword_761C48[menu->player]->flags = (dword_761C48[menu->player]->flags & ~2) | 0x20;
        if (menu->player > dword_761BB8)
            dword_761BB8 = menu->player;
        sub_79B70(dword_761BBC[menu->player], off_524700);
    }
}

void sub_2EC650(void)
{
    PauseMenu *pause = dword_761C48[0];

    pause->unk00C = 0.0f;
    pause->flags |= 8;
    sub_2E6F50();
    sub_65470();
}

/* the message of sub_2EC850 and the seconds that are left */
void sub_2EC690(Menu *menu)
{
    int   font = textSetFont(fontFor(11, 9));
    char *text = sub_3D7B0(dword_524AA4);
    char  left[100];

    sub_40AD0(text, menu->unkB0 * 0.7f, 0);
    sub_41E30((float)dword_7E71C8->cx - textWidth(text) * 0.5f, (float)(dword_7E71C8->cy - 20), text, 0x40787880, 0x5080);
    sub_3D7F0(left, sub_3D7B0(6175), "d", dword_524AA0 / dword_4E8CEC);
    sub_40AD0(left, menu->unkB0 * 0.7f, 0);
    sub_41E30((float)dword_7E71C8->cx - textWidth(left) * 0.5f, (float)(dword_7E71C8->cy + 30), left, 0x40787880, 0x5080);
    textSetScale(1.0f, 1.0f, 1.0f);
    textSetFont(font);
}

/* counts down to the end of the game */
void sub_2EC7F0(Menu *menu)
{
    PauseMenu *pause = dword_761C48[dword_7BA9E0];

    dword_524AA0--;
    if (dword_524AA0 <= 0) {
        if (!(pause->flags & 4)) {
            pause->unk00C = 0.0f;
            pause->flags |= 8;
            sub_2E6F50();
            sub_2E6D40(dword_7B0C7C->controller);
        }
        if (!dword_762A24) {
            dword_762A24 = 1;
            sub_65420();
        }
    }
}

/* the host has left, or the like: every player gets the message */
void sub_2EC850(int text)
{
    int i;

    dword_524AA4 = text;
    for (i = 0; i < sub_1CDAE0(); i++) {
        PauseMenu *pause = dword_761C48[i];
        Player *player = &g_players[sub_356800(i)];

        if (!(pause->flags & 0x200) || i <= 0) {
            if (player->view) {
                if (i > 0)
                    player->view->flags |= 1;
                else
                    sub_25A570(0, &player->view->camera);
            }
            sub_665B0();
            sub_2E68E0(i);
            pause->flags = (pause->flags & ~0x20) | 0x12;
            sub_79B70(dword_761BBC[i], off_524AA8);
        }
    }
}

/* one line of the statistics of a mode: a name at the left, a value at the right */
#define STAT_LINE(textId, value) { \
        char *text; \
\
        y = (float)line; \
\
        sub_41E30((float)left, y, strFormat("%s:", sub_3D7B0(textId)), front, back); \
        text = value; \
        sub_41E30((float)right - textWidth(text), y, text, front, back); \
    }

/* what a player has reached in the mode of the game, by its kind; returns the line below. draw 0 = only measure */
float sub_2EC940(Menu *menu, MenuItem *item, Rect *rect, int draw)
{
    unsigned int back = ((unsigned int)(menu->alpha * 17.5f) & 0xFF) | 0x5A144600;
    unsigned int front = ((unsigned int)(menu->alpha * 63.5f) & 0xFF) | 0x64646400;
    int   kind = dword_7DE470;
    int   won = sub_230630() >= 0;
    int   left, line, right;
    char  buffer[200];
    float y;

    sub_3D7B0(won ? 5714 : 5712);
    sub_19D70(1);
    textSetFont(22);
    left = (int)(rect->x0 + 20.0f);
    line = (int)(rect->y0 + 15.0f);
    right = (int)(rect->x1 - 20.0f);
    if (kind == 0 || kind == 2) {
        if (draw)
            STAT_LINE(1743, strFormat("%d", (unsigned int)challengeStatGet(0, dword_7B0C7C->num)))
        line += 40;
    }
    if (kind == 0 || kind == 1) {
        if (draw)
            STAT_LINE(1746, strFormat("%d", (unsigned int)challengeStatGet(3, dword_7B0C7C->num)))
        line += 40;
        if (draw && challengeStatGet(3, dword_7B0C7C->num) != 0.0f)
            STAT_LINE(1747, strFormat("%.2f%s", challengeStatGet(4, dword_7B0C7C->num) / challengeStatGet(3, dword_7B0C7C->num) * 100.0f, sub_3D7B0(1015)))
        line += 40;
    }
    if (kind == 2) {
        if (draw)
            STAT_LINE(1744, strFormat("%d", (unsigned int)challengeStatGet(1, dword_7B0C7C->num)))
        line += 40;
        if (draw)
            STAT_LINE(1745, strFormat("x%d", (unsigned int)challengeStatGet(2, dword_7B0C7C->num)))
        line += 40;
    } else if (kind == 6 || kind == 7 || kind == 8) {
        if (draw)
            STAT_LINE(1748, strFormat("%.2f %s", challengeStatGet(5, dword_7B0C7C->num), sub_3D7B0(6104)))
        line += 40;
        if (draw)
            STAT_LINE(1749, strFormat("%.2f %s", challengeStatGet(6, dword_7B0C7C->num), sub_3D7B0(6104)))
        line += 40;
        if (draw)
            STAT_LINE(1750, (sub_65040(buffer, (unsigned int)challengeStatGet(7, dword_7B0C7C->num)), strFormat("%s", buffer)))
        line += 40;
        if (draw)
            STAT_LINE(1751, (sub_65040(buffer, (unsigned int)challengeStatGet(8, dword_7B0C7C->num)), strFormat("%s", buffer)))
        line += 40;
        if (draw)
            STAT_LINE(1753, strFormat("%d", (unsigned int)challengeStatGet(9, dword_7B0C7C->num)))
        line += 40;
        if (draw) {
            int ticks = (unsigned int)challengeStatGet(10, dword_7B0C7C->num);
            char *text;

            y = (float)line;
            sub_41E30((float)left, y, strFormat("%s:", sub_3D7B0(1752)), front, back);
            if (ticks) {
                int seconds = ticks / dword_4E8CEC;
                int tenths = (int)((float)ticks / (float)dword_4E8CEC * 10.0f);

                text = strFormat("%02d:%02d:%01d", seconds / 60 % 60, seconds % 60, tenths % 10);
            } else {
                text = strFormat("--:--:--");
            }
            sub_41E30((float)right - textWidth(text), y, text, front, back);
        }
    }
    line += 40;
    return (float)line;
}

void sub_2ED190(Menu *menu, MenuItem *item, Rect *rect)
{
    sub_2EC940(menu, item, rect, 1);
}

/* the results of a challenge: the time, the best one, and the three medals with what they ask for; returns the line below */
float sub_2ED1B0(Menu *menu, Rect *rect, int draw)
{
    unsigned int back = ((unsigned int)(menu->alpha * 17.5f) & 0xFF) | 0x5A144600;
    unsigned int front = ((unsigned int)(menu->alpha * 63.5f) & 0xFF) | 0x64646400;
    int   flags = gameModeGetCurrentDef()->flags;
    int   won = sub_230630() >= 0;
    int   time = won ? sub_230630() : sub_2305B0();
    char *text = sub_3D7B0(won ? 5714 : 5712);
    char  buffer[256];
    float y;
    char *label, *value;
    int   left, line, right, width, valueWidth, i;

    sub_19D70(1);
    textSetFont(22);
    left = (int)(rect->x0 + 20.0f);
    line = (int)(rect->y0 + 15.0f);
    right = (int)(rect->x1 - 20.0f);
    if (!(flags & 0x10)) {
        if (draw) {
            y = (float)line;
            sub_41E30((float)left, y, text, front, back);
            sub_65040(buffer, time);
            sub_41E30((float)right - textWidth(buffer), y, buffer, front, back);
        }
        line = (int)((float)line + 33.0f);
    }
    sub_22D110(&label, &value, 0);
    if (draw && label)
        sub_41E30((float)left, (float)line, strFormat("%s:", label), front, back);
    if (value) {
        if (draw)
            sub_41E30((float)right - textWidth(value), (float)line, value, front, back);
        line += 50;
    }
    textSetFont(21);
    if (draw) {
        text = sub_3D7B0(984);
        sub_41E30((float)(left + 32), (float)line, text, front, back);
    }
    width = (int)textWidth(text);
    valueWidth = (int)textWidth(sub_69930(0, dword_7DE470)->unk00 ? sub_231FB0(dword_7DE470) : sub_3D7B0(985));
    for (i = 3; i > 0; i--) {
        text = sub_66470(i);
        width = (int)((float)width > textWidth(text) + 10.0f ? (float)width : textWidth(text) + 10.0f);
        text = sub_2306B0(dword_7DE470, i);
        valueWidth = (int)((float)valueWidth > textWidth(text) ? (float)valueWidth : textWidth(text));
    }
    if (right - valueWidth - width - left < 0)
        textSetFont(20);
    text = sub_69930(0, dword_7DE470)->unk00 ? sub_231FB0(dword_7DE470) : sub_3D7B0(985);
    if (draw) {
        sub_41E30((float)right - textWidth(text), (float)line, text, front, back);
        sub_2BF650(sub_69930(0, dword_7DE470)->value, left, line, 22, 22, menu->alpha * 0.5f);
    }
    line += 29;
    for (i = 3; i > 0; i--) {
        sub_19D70(1);
        if (draw) {
            y = (float)line;
            sub_41E30((float)(left + 32), y, strFormat("%s:", sub_66470(i)), front, back);
            text = sub_2306B0(dword_7DE470, i);
            sub_41E30((float)right - textWidth(text), y, text, sub_664E0(i, menu->alpha), sub_66520(i, menu->alpha * 0.5f));
            sub_2BF650(i, left, line, 22, 22, menu->alpha * 0.5f);
        }
        line += 22;
    }
    return (float)line;
}

void sub_2ED710(Menu *menu)
{
    Rect rect;

    if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
        rect.x0 = menu->unkA8;
        rect.y0 = menu->unkAC;
        rect.x1 = menu->unkB0 + menu->unkA8;
        rect.y1 = menu->unkB4 + menu->unkAC;
        sub_2ED1B0(menu, &rect, 1);
    }
}

void sub_2ED790(Menu *menu)
{
    sub_79B70(dword_761BBC[0], off_524790);
}

void sub_2ED7B0(void)
{
    int i;

    dword_761C58 = 0;
    dword_7625F4 = 0;
    dword_761C7C = 1;
    for (i = 0; i < 4; i++)
        dword_761C68[i] = 0;
    for (i = 0; i < 4; i++)
        dword_761BDC[i] = 0;
}

float sub_42320(char *text, float width, int lines);
extern unsigned char byte_7DE478[16];

/* three texts that run from right to left between two lines, one after the other; when four are on the way the first comes again.
   second and third: whether these two are shown */
void sub_2ED7F0(float x, float y, float width, char *text, char *label, char *value, float pad, int second, int third, float alpha)
{
    float middle = width * 0.5f + x;
    float widths[4];
    char *texts[3];
    float height, right;
    int   clip[4];
    int   i;

    textSetFont(21);
    widths[0] = textWidth(text);
    widths[1] = textWidth(label);
    widths[2] = textWidth(value);
    texts[0] = text;
    texts[1] = label;
    texts[2] = value;
    height = flt_7E7264;
    sub_2D8100(x, y, middle, 0.0f, alpha, 0);
    right = x + width;
    sub_2D8100(middle, y, right, alpha, 0.0f, 0);
    sub_19FC0(&clip[0], &clip[1], &clip[2], &clip[3]);
    sub_1A010((int)x, (int)y, (int)right, (int)(height + y));
    if (dword_761C7C < 4 && (float)dword_761C68[dword_7625F4] > widths[dword_7625F4] * 0.5f) {
        dword_7625F4++;
        dword_761C7C++;
        if (third == 1 && (dword_761BDC[dword_7625F4 - 1] == 1 || (!second && dword_761BDC[dword_7625F4 - 1] == 0)))
            dword_761BDC[dword_7625F4] = 2;
        else if (second == 1 && dword_761BDC[dword_7625F4 - 1] == 0)
            dword_761BDC[dword_7625F4] = 1;
        else
            dword_761BDC[dword_7625F4] = 0;
        dword_761C68[dword_7625F4] = (int)((float)dword_761C68[dword_7625F4 - 1]
                - ((widths[dword_761BDC[dword_7625F4 - 1]] + widths[dword_761BDC[dword_7625F4]]) * 0.5f + pad * 2.0f));
    }
    for (i = 0; i < dword_761C7C; i++) {
        dword_761C68[i]++;
        if (dword_761C7C == 4 && (float)dword_761C68[i] > widths[dword_761BDC[i]] * 0.5f + width + pad) {
            if (third == 1 && (dword_761BDC[dword_7625F4] == 1 || (!second && dword_761BDC[dword_7625F4] == 0)))
                dword_761BDC[i] = 2;
            else if (second == 1 && dword_761BDC[dword_7625F4] == 0)
                dword_761BDC[i] = 1;
            else
                dword_761BDC[i] = 0;
            dword_761C68[i] = (int)((float)dword_761C68[dword_7625F4]
                    - ((widths[dword_761BDC[dword_7625F4]] + widths[dword_761BDC[i]]) * 0.5f + pad * 2.0f));
            dword_7625F4 = i;
        }
        sub_41DC0(right - (widths[dword_761BDC[i]] * 0.5f + (float)dword_761C68[i]), y, texts[dword_761BDC[i]], colourScaleAlpha(0x64646464, alpha));
    }
    sub_1A010(clip[0], clip[1], clip[2], clip[3]);
}

/* a text that runs from right to left between two lines */
void sub_2EDB60(float x, float y, float width, char *text, float alpha)
{
    float middle = width * 0.5f + x;
    float height;
    int   clip[4];

    textSetFont(21);
    dword_761C58++;
    if ((float)dword_761C58 > textWidth(text) + width)
        dword_761C58 = 0;
    height = flt_7E7264;
    sub_2D8100(x, y, middle, 0.0f, alpha, 0);
    sub_2D8100(middle, y, x + width, alpha, 0.0f, 0);
    sub_19FC0(&clip[0], &clip[1], &clip[2], &clip[3]);
    sub_1A010((int)x, (int)y, (int)(x + width), (int)(height + y));
    sub_41DC0(x + width - (float)dword_761C58, y, text, colourScaleAlpha(0x64646464, alpha));
    sub_1A010(clip[0], clip[1], clip[2], clip[3]);
    sub_2D8100(x, height + y, middle, 0.0f, alpha, 0);
    sub_2D8100(middle, height + y, x + width, alpha, 0.0f, 0);
}

/* the lobby starts again. NONMATCHING: registers of the two values of the flag; difftest SAME */
void sub_2EDCE0(void)
{
    int teams = g_gameFlags & 1;
    int none = teams == 0;
    int i;

    dword_7894F4 = 0;
    dword_761C64 = 0;
    for (i = 0; i < 16; i++) {
        if (teams)
            unk_777240[i].team = 1;
        else
            unk_777240[i].team = i + 1;
        unk_777240[i].unk118 = 1.0f;
        unk_777240[i].unk11C = none;
    }
    sub_2ED7B0();
}

int sub_2EDD90(void)
{
    if (dword_7894F4 == 2) {
        dword_761C64 = 1;
        dword_761C48[0]->flags &= ~0x400;
        return 1;
    }
    return 0;
}

/* the team a player has chosen goes to its character, and the player is ready */
static __forceinline void takeTeam(NetPlayer *player)
{
    Chr *chr = g_players[player->index].prop->chr;

    chr->team = player->team;
    byte_7DE424[chr->index] = chr->team;
    player->flags |= 2;
    sub_35DB10(&g_players[player->index]);
}

static __inline void leaveTeam(NetPlayer *player)
{
    player->flags &= ~2;
    g_players[player->index].unk1504 = 0x7FFFFFFF;
}

/* players of this machine that choose for themselves */
static __inline int numChoosing(void)
{
    return sub_352880() ? 1 : dword_774028->numPlayers;
}

static __inline void setArrows(TabArrows *arrows, int first, int last)
{
    arrows->flags = 0;
    if (first)
        arrows->flags |= 1;
    if (last)
        arrows->flags |= 2;
}

static __inline int allChosen(void)
{
    int i, count = numChoosing();

    for (i = 0; i < count; i++)
        if (!dword_774028->players[i]->unk11C)
            return 0;
    return 1;
}

/* before a game with teams: every player picks a team with left and right and confirms it. dword_7894F4: 0 they choose, 1 all have, 2 go */
void sub_2EDDC0(Menu *menu)
{
    int count = numChoosing();
    int i, j;

    if (g_gameFlags & 1) {
        for (i = 0; i < count; i++) {
            NetPlayer *player = dword_774028->players[i];

            if (!player->unk11C) {
                if (padGetButtons(player->index) & 1) {
                    player->team--;
                    if (player->team < 1)
                        player->team = byte_7DE403;
                    dword_761C48[player->guest]->arrows.left = 1.0f;
                    if (dword_7BA16C)
                        playSound(dword_7BA178->select);
                } else if (padGetButtons(player->index) & 2) {
                    player->team++;
                    if (player->team > byte_7DE403)
                        player->team = 1;
                    dword_761C48[player->guest]->arrows.right = 1.0f;
                    if (dword_7BA16C)
                        playSound(dword_7BA178->select);
                }
                if (padGetButtons(player->index) & 0x80) {
                    if (sub_352880()) {
                        for (j = 0; j < dword_774028->numPlayers; j++)
                            takeTeam(dword_774028->players[j]);
                    } else {
                        takeTeam(player);
                    }
                    player->unk11C = 1;
                    playSound(3366);
                }
            } else if (dword_7894F4 != 2) {
                if (padGetButtons(player->index) & 0x120) {
                    if (sub_352880()) {
                        for (j = 0; j < dword_774028->numPlayers; j++)
                            leaveTeam(dword_774028->players[j]);
                    } else {
                        leaveTeam(player);
                    }
                    player->unk11C = 0;
                    playSound(3367);
                }
            }
        }
        if (count == 1) {
            for (i = 1; i < dword_774028->numPlayers; i++) {
                NetPlayer *player = dword_774028->players[i];

                player->team = dword_774028->players[0]->team;
                player->unk11C = dword_774028->players[0]->unk11C;
                setArrows(&dword_761C48[player->guest]->arrows, 1, 1);
                dword_761C48[player->guest]->arrows.left = 0.0f;
                dword_761C48[player->guest]->arrows.right = 0.0f;
            }
        }
    }
    if (dword_7894F4 == 0) {
        if (!(g_gameFlags & 1)) {
            for (i = 0; i < dword_774028->numPlayers; i++) {
                NetPlayer *player = dword_774028->players[i];

                player->flags |= 2;
                sub_35DB10(&g_players[player->index]);
            }
        }
        if (allChosen())
            dword_7894F4 = 1;
    } else if (dword_7894F4 == 1) {
        if (allChosen()) {
            if ((g_gameFlags & 1) && (padGetButtons(dword_774028->players[0]->index) & 0x80) && dword_7894F4 != 2) {
                playSound(3366);
                dword_7894F4 = 2;
            }
        } else {
            dword_7894F4 = 0;
        }
    }
}

#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))
#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]

/* a bar that is brightest at part of its width */
void sub_2EE2E0(float x, float y, float part, float width, unsigned int colour, float alpha)
{
    unsigned int clear = SWAP_COLOUR(colourScaleAlpha(colour, 0.0f));
    unsigned int full = SWAP_COLOUR(colourScaleAlpha(colour, alpha));
    float height = dword_7BA188 * 2.0f;
    float middle = (part * width) + x;
    int   texture, u, v;

    sub_19D70(2);
    texture = texGetId(1);
    u = g_texTable->info[texture].width << 4;
    v = g_texTable->info[texture].height << 4;
    sub_1ED50(texture);
    sub_1BA70(x, y, middle, height + y, 0, 0, u, v, clear, full, clear, full);
    sub_1BA70(middle, y, x + width, height + y, 0, 0, u, v, full, clear, full, clear);
}

/* an empty line of the lobby: two bars whose bright places move */
void sub_2EE450(float x, float y, float width, float height, int team, float alpha)
{
    int kind = dword_4D1E38[team].colour;
    unsigned int colour = colourScaleAlpha(kind, (1.0f + (SINE(((float)(dword_7497B0 >> 2) + y) * 0.1f) + 1.0f)) * 0.5f);
    float part = (SINE(((float)(dword_7497B0 >> 1) + y) * 0.1f) + 1.0f) * 0.3f + 0.2f;

    alpha *= 0.5f;
    y += 3.0f;
    sub_2EE2E0(x, y, part, width, colour, alpha);
    sub_2EE2E0(x, y, 1.0f - part, width, colour, alpha);
}

/* the players in the lobby, one line each */
void sub_2EE580(Menu *menu, float x, float y, float width, int unused, float alpha)
{
    float centre = width * 0.5f + x;
    float top = y;
    float turn = (1.0f / dword_4E8CEC) * (float)dword_7497A8 * 6.2831855f;
    float pulse = ((SINE(turn) + 1.0f) * 0.15f + 0.5f) * alpha;
    float line;
    int   count, i;

    if (sub_352880())
        count = 1;
    else
        count = dword_774028->numPlayers;
    textSetFont(18);
    line = flt_7E7264 * 1.1f;
    for (i = 0; i < 16; i++) {
        NetPlayer *player = &unk_777240[i];

        if (player->flags & 1) {
            char *label = netPlayerLabel(i);
            unsigned int colour, shadow;

            if ((player->flags & 2) || (player->client && player->client->index == dword_774028->index)) {
                int team = player->team - 1;

                shadow = (unsigned int)(alpha * 127.0f) & 0xFF;
                colour = colourScaleAlpha(dword_4D1E38[team].colour, alpha);
            } else {
                shadow = colourScaleAlpha(0x1414147F, alpha);
                colour = sub_154D50(shadow, ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x46464600, 0.2f);
            }
            if (player->client && player->client->index == dword_774028->index && !player->unk11C) {
                if (count == 1) {
                    if (player->guest == 0)
                        sub_2E4E90(&dword_761C48[player->guest]->arrows, x, top, width, line + top, dword_4C0460 * 16.0f, pulse);
                    else
                        sub_2E4E90(&dword_761C48[player->guest]->arrows, x, top, width, line + top, dword_4C0460 * 16.0f, alpha);
                } else {
                    sub_2E4E90(&dword_761C48[player->guest]->arrows, x, top, width, line + top, dword_4C0460 * 16.0f, pulse);
                }
                sub_40A40(label, width, 0, 1);
                sub_41E30(centre - textWidth(label) * 0.5f, top, label, colourScaleAlpha(colour, pulse), colourScaleAlpha(shadow, pulse));
                textSetScale(1.0f, 1.0f, 1.0f);
            } else {
                sub_40A40(label, width, 0, 1);
                sub_41E30(centre - textWidth(label) * 0.5f, top, label, colour, shadow);
                textSetScale(1.0f, 1.0f, 1.0f);
            }
        } else {
            sub_2EE450(x, top + 1.0f, width, line - 1.0f, 1, 0.8f);
        }
        top += line;
    }
}

void sub_2EE930(Menu *menu)
{
    sub_2EDDC0(menu);
    if (dword_7DE30C == 7 || dword_7DE30C == 5) {
        dword_761C48[0]->flags |= 8;
        sub_2E6F50();
        sub_2E6D40(0);
    }
}


/* a picture in a frame; its left part fades in */
void sub_2EE990(Rect *rect, int texture, float alpha)
{
    unsigned int colour = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    unsigned int clear;                         /* the same without alpha, as SWAP_COLOUR gives it */
    float x = (rect->x1 - rect->x0) * 0.8318f + rect->x0;
    float u = (float)g_texTable->info[texture].width * 13.3088f;

    clear = (((colour & 0xFF00) << 8) | (((colour & 0xFF0000) | (colour >> 16)) >> 8));
    sub_1ED50(texture);
    sub_19D70(1);
    sub_1BA70(rect->x0, rect->y0, x, rect->y1, 0, 0, (int)u, g_texTable->info[texture].height << 4,
              clear, SWAP_COLOUR(colour), clear, SWAP_COLOUR(colour));
    sub_1F090((int)x, (int)rect->y0, (int)rect->x1, (int)rect->y1, (int)u, 0, g_texTable->info[texture].width << 4,
              g_texTable->info[texture].height << 4, colour);
}

/* the rules of the game: time, points, the players of each team and their points */
void sub_2EEAB0(Menu *menu, MenuItem *item, float x, float y, float right, float alpha)
{
    char  text[16];
    unsigned int colour = colourScaleAlpha(0x7878787F, alpha);
    unsigned int shadow = colourScaleAlpha(0x1E1E1E7F, alpha);
    unsigned int titleColour = colourScaleAlpha(0x7F7F7F7F, alpha);
    unsigned int titleShadow = colourScaleAlpha(0x05235A50, alpha);
    int   seconds = dword_7DE460 / dword_4E8CEC;
    int   minutes = seconds / 60;
    int   best = 0;
    int   i;

    if ((float)dword_7DE460 > 0.0f || byte_7DE455 == 3 || dword_7DE464 > 0) {
        textSetFont(3);
        sub_41E30(x, y, sub_3D7B0(6202), titleColour, titleShadow);
        y += flt_7E7264;
        textSetFont(18);
        if ((float)dword_7DE460 > 0.0f) {
            seconds -= minutes * 60;
            sub_41E30(x + 20.0f, y, sub_3D7B0(6204), colour, shadow);
            if (seconds < 10)
                sprintf(text, "%d.0%d", minutes, seconds);
            else
                sprintf(text, "%d.%d", minutes, seconds);
            sub_41E30(right - textWidth(text), y, text, colour, shadow);
            y += flt_7E7264;
        }
        if (byte_7DE455 == 3) {
            int done = 0;

            for (i = 0; i < dword_74C3B0->count; i++)
                if (sub_2273C0(dword_74C3B0->sections[i].objective))
                    done++;
            sprintf(text, "%d/%d", done, dword_74C3B0->count);
            sub_41E30(right - textWidth(text), y, text, colour, shadow);
            y += flt_7E7264;
        }
        if (dword_7DE464 > 0) {
            char seen[32];

            memset(seen, 0, sizeof(seen));
            for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
                int score = -1;

                if (!netIsActive() || (unk_777240[i].flags & 2)) {
                    if (g_gameFlags & 1) {
                        int team = g_chrs[i].team;

                        if (!seen[team]) {
                            seen[team] = 1;
                            score = sub_64160(team);
                        }
                    } else {
                        score = sub_641C0(i);
                    }
                    if (score > best)
                        best = score;
                    if (score >= dword_7DE464) {
                        sub_67450(1);
                        break;
                    }
                }
            }
            sub_41E30(x + 20.0f, y, sub_3D7B0(6203), colour, shadow);
            sprintf(text, "%d/%d", best, dword_7DE464);
            sub_41E30(right - textWidth(text), y, text, colour, shadow);
            y += flt_7E7264;
        }
    }
    {
        int count[4];

        for (i = 0; i < 4; i++)
            count[i] = 0;
        for (i = 0; i < 16; i++)
            if ((unk_777240[i].flags & 1) && (unk_777240[i].flags & 2))
                count[unk_777240[i].team - 1]++;
        textSetFont(3);
        sub_41E30(x, y, sub_3D7B0(6205), titleColour, titleShadow);
        y += flt_7E7264;
        textSetFont(18);
        for (i = 0; i < 4; i++) {
            if (byte_7DE478[i] == 1) {
                char number[64];

                sub_41E30(x + 20.0f, y, sub_3D7B0(i + 6398), colour, shadow);
                sprintf(number, "%d", count[i]);
                sub_41E30(right - textWidth(number), y, number, colour, shadow);
                y += flt_7E7264;
            }
        }
    }
    if (byte_7DE455 != 3) {
        textSetFont(3);
        sub_41E30(x, y, sub_3D7B0(6206), titleColour, titleShadow);
        y += flt_7E7264;
        textSetFont(18);
        for (i = 0; i < 4; i++) {
            if (byte_7DE478[i] == 1) {
                sub_41E30(x + 20.0f, y, sub_3D7B0(i + 6398), colour, shadow);
                sprintf(text, "%d", sub_64160(i + 1));
                sub_41E30(right - textWidth(text), y, text, colour, shadow);
                y += flt_7E7264;
            }
        }
    }
}

int sub_2EF160(void)
{
    GameLimits *limits = &sub_69640()->types[byte_7DE455];
    int kind = dword_4D1F78[byte_7DE456].unk0C;

    if (kind == 1 || (kind == 2 && limits->unk00))
        return 1;
    return 0;
}

/* the lobby: the kind of game, the level and the rules. */
void sub_2EF1A0(Menu *menu, MenuItem *item, Rect *rect)
{
    int   top = (int)(dword_7BA188 * 2.0f + rect->y0);
    int   old = sub_3FA80(0);
    unsigned int colour = colourScaleAlpha(0x7878787F, menu->alpha);
    unsigned int shadow = colourScaleAlpha(0x1E1E1E7F, menu->alpha);
    char  text[64];
    Rect  box;
    char *lines;
    float x, y, right, scale;

    sub_19D70(1);
    sub_19650(0);
    textSetFont(9);
    sprintf(text, "%s", textToUpper(sub_3D7B0(dword_4D1F78[byte_7DE456].name)));
    scale = sub_42320(text, 190.0f, 2);
    lines = textWrap(text, 190.0f);
    textSetScale(scale, scale, 1.0f);
    box.x0 = rect->x1 - 150.0f;
    box.y0 = rect->y0 + 15.0f;
    box.x1 = rect->x1 - 10.0f;
    box.y1 = textHeight(lines) + rect->y0 + 50.0f;
    sub_2EE990(&box, texGetId(dword_4D2388[sub_64E20(dword_79094C)].unk0C[0]), menu->alpha);
    y = (float)top;
    x = (float)(int)(dword_7BA038 * 42.0f + rect->x0);
    sub_41E30(x, y, lines, colour, shadow);
    textSetScale(1.0f, 1.0f, 1.0f);
    top = (int)(textHeight(lines) + y);
    textSetFont(3);
    sub_40A40(sub_3D7B0(dword_4D2388[sub_64E20(dword_79094C)].name), 190.0f, 0, 0);
    y = (float)top;
    sub_41E30(x, y, sub_3D7B0(dword_4D2388[sub_64E20(dword_79094C)].name), colour, shadow);
    textSetScale(1.0f, 1.0f, 1.0f);
    top = (int)(flt_7E7264 * 1.2f + y);
    sub_2EDB60(x, (float)top, rect->x1 - rect->x0 - dword_7BA038 * 42.0f, sub_3D7B0(dword_4D1F78[byte_7DE456].unk1A), menu->alpha);
    box.x0 = rect->x1 - 100.0f - 10.0f;
    box.y0 = rect->y1 - 110.0f;
    box.x1 = right = rect->x1 - 10.0f;
    box.y1 = rect->y1 - 10.0f;
    sub_2EEAB0(menu, item, x, (float)(int)(flt_7E7264 * 1.2f + (float)top), right, menu->alpha);
    sub_2BF2C0(&box, texGetId(dword_4D1F78[byte_7DE456].texture), ((unsigned int)(menu->alpha * 48.0f) & 0xFF) | 0x204000,
               ((unsigned int)(menu->alpha * 64.0f) & 0xFF) | 0x40404000);
    if (sub_2EF160()) {
        int left, line;
        unsigned int front, back;

        textSetFont(9);
        line = (int)(rect->y1 - flt_7E7264);
        left = (int)(rect->x1 - 10.0f - textWidth(sub_3D7B0(6774)));
        if (dword_7894F4 == 1) {
            front = colourScaleAlpha(0x7F7F7F7F, sub_2E6430(menu->alpha));
            back = colourScaleAlpha(0x05235A50, sub_2E6430(menu->alpha));
        } else {
            front = colourScaleAlpha(0x2828287F, menu->alpha);
            back = colourScaleAlpha(0x0505057F, menu->alpha);
        }
        sub_41E30((float)left, (float)line, sub_3D7B0(6774), front, back);
    }
    sub_3FA80(old);
}

void sub_2EF6C0(Menu *menu)
{
    sub_75B70(0x40000200, 0, 85.0f, 0, 0);
    sub_71B10(1, 1.0f, 1, 1);
    sub_793E0(0, 73.0f, sub_2EF1A0);
    sub_2E4620(menu);
    menu->unk210 = 1.5f;
}

void sub_2EF760(Menu *menu, MenuItem *item, Rect *rect)
{
    float margin = dword_4C0460 * 16.0f;

    sub_2EE580(menu, rect->x0 + 10.0f, rect->y0, rect->x1 - rect->x0 - margin * 2.0f, 1, menu->alpha);
}

void sub_2EF7C0(Menu *menu)
{
    int busy = 0;
    int i;

    if (sub_2EF160()) {
        for (i = 0; i < dword_774028->numPlayers; i++)
            if (dword_774028->players[i]->unk11C == 1)
                busy = 1;
        if (busy)
            sub_74910(menu, 1, 0);
        else
            sub_74910(menu, 1, 1);
        sub_74910(menu, 0, 0);
    }
}

void sub_2EF850(Menu *menu)
{
    MenuItem *item;

    sub_75B70(0x40000200, 0, 40.0f, 0, 0);
    if (sub_2EF160())
        item = sub_79D60(sub_3D7B0(6845), -1, 0x32404, 0.0f, 0, 0);
    else
        item = sub_79D60(sub_3D7B0(1201), -1, 0x32404, 0.0f, 0, 0);
    item->font = 3;
    sub_78540();
    sub_793E0(0, 61.0f, sub_2EF760);
    menu->unk60 = 10.0f;
    sub_2E45A0(menu);
    sub_2EDCE0();
    menu->unk210 = 1.5f;
    sub_75E70();
    if (sub_2EF160()) {
        sub_74A00(0, sub_3D7B0(6694), 0, 0);
        sub_74A00(1, sub_3D7B0(6695), 1, 0);
    }
}

void sub_2EF990(Menu *menu)
{
    sub_75B70(0x40000200, 0, 0.0f, 0, 0);
    sub_78E50(menu, off_524AB8, 2);
    sub_78E50(menu, off_524AC8, 2);
    sub_77400(menu, off_524AC8);
    sub_75E70();
    sub_2EDCE0();
    menu->unk210 = 1.5f;
}

/* the next game: a map was chosen */
void sub_2EF9F0(Menu *menu)
{
    int stage = menu->item;

    frontVars.setup = *(GameSetup *)&byte_7DE400;
    frontVars.setup.stage = dword_4D2388[stage].id;
    frontVars.unk2C = stage;
    sub_79B70(dword_761BBC[menu->player], off_524AF8);
}

void sub_2EFA40(Menu *menu)
{
    sub_75B70(0x200, 0, 45.0f, 0, sub_2E9EA0);
    sub_71B10(1, 2.0f, 1, 1);
    sub_780E0(0.0f, 5);
    sub_2CA650(menu, 0, sub_2EF9F0);
    sub_781A0();
    sub_771D0(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    menu->unk210 = 2.0f;
}

/* a kind of game was chosen */
void sub_2EFAE0(Menu *menu)
{
    frontVars.setup.rules = menu->item;
    frontVars.setup.mode = dword_4D1F78[frontVars.setup.rules].mode;
    switch (frontVars.setup.stage) {
    case 27:
    case 38:
        frontVars.setup.stage = frontVars.setup.mode != 3 ? 38 : 27;
        break;
    }
    sub_79B70(dword_761BBC[menu->player], off_524B08);
}

void sub_2EFB40(Menu *menu)
{
    sub_75B70(0x200, 0, 45.0f, 0, sub_2E9EA0);
    sub_71B10(1, 2.0f, 1, 1);
    sub_780E0(0.0f, 5);
    sub_2C9F00(menu, 0, sub_2EFAE0);
    sub_781A0();
    sub_771D0(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    menu->unk210 = 2.0f;
}

void sub_2EFBE0(Menu *menu)
{
    sub_2D38C0();
}

void sub_2EFBF0(Menu *menu)
{
    sub_75B70(0x22200, 0, 90.0f, 0, 0);
    sub_71B10(1, 1.0f, 1, 1);
    sub_2C78F0(menu, 0, sub_2EFBE0);
    sub_2C71C0(menu, sub_69640());
    sub_771D0(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    menu->unk210 = 2.0f;
}

void sub_2EFC90(Menu *menu)
{
    sub_2C7430(menu, 1, sub_69640());
}

void sub_2EFCB0(Menu *menu)
{
    sub_79C00(dword_761BBC[dword_7BA9E0]);
    dword_524B18 = -1;
}

void sub_2EFCD0(int player)
{
    sub_79C00(dword_761BBC[player]);
}

Menu *sub_2EFCF0(int player, MenuDef *def)
{
    return sub_79B70(dword_761BBC[player], def);
}

void sub_2EFD10(void)
{
    sub_79B70(dword_761BBC[dword_7BA9E0], off_524B3C);
}

void sub_2EFD30(Menu *menu)
{
    sub_75B70(0x20200, 0, 60.0f, 0, sub_2EFCB0);
    sub_71B10(1, 1.0f, 1, 1);
    sub_78050(70.0f, 0);
    sub_361D40(menu);
    sub_781A0();
    sub_771D0(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    menu->unk210 = 2.5f;
}

void sub_2EFDD0(Menu *menu)
{
    sub_361A20(menu);
}

void sub_2EFDE0(Menu *menu)
{
    if (sub_379B0(menu->player)) {
        dword_524B18 = -1;
        sub_79B70(dword_761BBC[dword_7BA9E0], off_524B1C);
    }
}

void sub_2EFE20(Menu *menu)
{
    sub_75B70(0, 0, 90.0f, 0, 0);
    sub_71B10(1, 1.0f, 1, 1);
    sub_79D60(sub_3D7B0(6874), 0, 0x10200, 0.0f, 0, 0);
    sub_771D0(dword_7BB1E8);
}

void sub_2EFE80(Menu *menu)
{
    sub_79B70(dword_761BBC[dword_7BA9E0], off_524B2C);
}

void sub_2EFEA0(Menu *menu)
{
    sub_75B70(0x20000, 0, 90.0f, 0, sub_2E9EA0);
    sub_71B10(1, 1.0f, 1, 1);
    sub_78050(70.0f, 0);
    sub_361870(menu);
    sub_781A0();
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_771D0(dword_7BB1E8);
}

void sub_2EFF30(Menu *menu)
{
    sub_35FD90(menu);
    sub_79C00(dword_761BBC[dword_7BA9E0]);
}

void sub_2EFF60(Menu *menu)
{
    sub_75B70(0x20200, 0, 60.0f, 0, sub_2EFF30);
    sub_71B10(1, 1.0f, 1, 1);
    sub_362690(menu, menu->player);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_771D0(dword_7BB1E8);
    menu->unk210 = 2.5f;
}

void sub_2EFFF0(Menu *menu)
{
    sub_361410(menu);
}

/* back to the divided screen */
void sub_2F0000(Menu *menu)
{
    int i;

    if (!(dword_761C48[0]->flags & 4)) {
        for (i = 0; i < sub_1CDAE0(); i++) {
            if (i > 0)
                g_players[sub_356800(i)].view->flags |= 1;
            else
                sub_25A570(0, &g_players[sub_356800(0)].view->camera);
        }
    }
    dword_762A08 = 0;
    dword_761C64 = 1;
    sub_79C00(dword_761BBC[dword_7BA9E0]);
}

void sub_2F00A0(Menu *menu)
{
    sub_79B70(dword_761BBC[menu->player], off_524B6C);
}

/* friends and players; the first player's view fills the screen */
void sub_2F00C0(Menu *menu)
{
    int flags = sub_2E7EF0() ? 0 : 0x200;
    int i;

    sub_746D0(menu);
    if (!dword_762A08 && sub_74BC0() == 1.0f) {
        dword_762A08 = 1;
        if (!(dword_761C48[0]->flags & 4)) {
            for (i = 0; i < sub_1CDAE0(); i++) {
                if (i > 0)
                    g_players[sub_356800(i)].view->flags &= ~1;
                else
                    sub_55D90(&g_players[sub_356800(i)].view->camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
            }
        }
    }
    sub_75B70(0x200, 0, 60.0f, 0, sub_2F0000);
    sub_71B10(1, 2.5f, 1, 1);
    sub_71C50(flags | 0x32000);
    sub_79D60(sub_3D7B0(6895), -1, 0x30204, 0.0f, 0, 0);
    sub_78540();
    sub_79D60(0, -1, 0x33200, 5.0f, sub_2EC2F0, sub_1A0AE0);
    sub_7D480(0, 0.0f);
    sub_79D60(sub_3D7B0(6876), 63, 0x33200, 0.0f, sub_2EC320, 0);
    sub_7D480(0, 0.0f);
    sub_79D60(sub_3D7B0(6896), 64, 0x33200, 0.0f, sub_2F00A0, 0);
    sub_7D480(0, 0.0f);
    sub_795F0();
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    menu->unk210 = 2.5f;
    if (sub_1CDAE0() > 1)
        dword_761C64 = 0;
}

void sub_2F0320(Menu *menu)
{
    sub_79C00(dword_761BBC[dword_7BA9E0]);
    dword_761C64 = 1;
}

void sub_2F0340(Menu *menu)
{
    sub_75B70(0x8200, 0, 90.0f, 0, sub_2F0320);
    sub_71B10(1, 1.0f, 1, 1);
    sub_195CD0(menu);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    menu->unk210 = 2.5f;
    if (sub_1CDAE0() > 1)
        dword_761C64 = 0;
}

void sub_2F03E0(Menu *menu)
{
    sub_75B70(0, 0, 90.0f, 0, 0);
    sub_71B10(1, 1.0f, 1, 1);
    sub_79D60(sub_3D7B0(6917), -1, 0x10204, 0.0f, 0, 0);
    sub_771D0(dword_7BB1E8);
}

void sub_2F0440(Menu *menu)
{
    sub_79B70(dword_761BBC[dword_7BA9E0], off_524B7C);
}

void sub_2F0460(Menu *menu)
{
    ((Menu *)sub_7A7A0(menu))->flags |= 0x80200;
}

void sub_2F0480(Menu *menu)
{
    sub_75B70(0, 0, 90.0f, 0, sub_2F0460);
    sub_71B10(1, 4.0f, 1, 1);
    sub_79D60(sub_360090(), -1, 0x10604, 0.0f, 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    menu->unk210 = 2.5f;
}

void sub_2F0500(Menu *menu)
{
    sub_79B70(dword_761BBC[dword_7BA9E0], off_524B8C);
}

/* place of one of several menus */
static void sub_2F0520(Menu *menu, int count, int corner)
{
    float size = 100.0f - sub_2E4540(0) / dword_7E71C8->height - 5.0f;
    float x, y, width, height;

    height = count < 3 ? size : size * 0.5f;
    if (count == 1)
        width = 100.0f;
    else
        width = 50.0f;
    if (count == 3)
        y = corner == 0 ? 2.5f : size * 0.5f - 5.0f;
    else if (count == 4)
        y = corner == 0 || corner == 1 ? 2.5f : size * 0.5f - 5.0f;
    else
        y = 2.5f;
    if (count == 3)
        x = corner == 2 ? 50.0f : 2.5f;
    else
        x = corner == 2 || corner == 0 ? 2.5f : 50.0f;
    sub_77250(menu, x, y, width, height);
}


/* a line of the results: place, name, kills, own mistakes and score. columns: left ends of the first two, right ends of the others */
static void sub_2F0660(float *columns, float y, PlayerResult *result, float width, int icon, unsigned int iconColour, unsigned int colour,
                       unsigned int shadow)
{
    char  text[64];
    int   kind = 0, total, i, own;

    sub_3FA70(1);
    if (icon > -1) {
        Rect box;

        box.x0 = columns[0];
        box.y0 = y;
        box.y1 = flt_7E7264 + y;
        box.x1 = box.y1 - box.y0 + columns[0];
        sub_2BF260(&box, icon, iconColour);
    } else {
        sprintf(text, "%d", result->place);
        sub_41E30(columns[0], y, text, colour, shadow);
    }
    sub_3FA70(0);
    sprintf(text, "%s", result->name24);
    sub_40A40(text, width, 0, 1);
    sub_41E30(columns[1], y, text, colour, shadow);
    textSetScale(1.0f, 1.0f, 1.0f);
    sub_3FA70(1);
    total = 0;
    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        if (dword_7DE4C0[i] >= 0) {
            PlayerResult *other = sub_63EA0(dword_7DE4C0[i]);

            if (result->team != other->team)
                total += result->kills[other->unk00];
        }
    }
    own = result->unk4E;
    sprintf(text, "%d", result->unk22 + total);
    sub_41E30(columns[2] - textWidth(text), y, text, colour, shadow);
    sprintf(text, "%d", own);
    sub_41E30(columns[3] - textWidth(text), y, text, colour, shadow);
    if (byte_7DE455 == 9 && byte_7DE456 == 4)
        sprintf(text, "%d", sub_2E6F80(result));
    else
        kind = sub_2E7080(result->unk00, result->place, result->time, result->lives, text, kind);
    if ((dword_7DE474 && result->lives) || kind == -1)
        sub_3FA70(0);
    sub_41E30(columns[4] - textWidth(text), y, text, colour, shadow);
    sub_3FA70(0);
}

/* the same against one other player: how often each killed the other */
static void sub_2F08E0(float *columns, PlayerResult *result, PlayerResult *other, float y, float width, int icon, unsigned int iconColour,
                       unsigned int colour, unsigned int shadow)
{
    char  text[64];
    int   lost, won;

    sub_3FA70(1);
    if (icon > -1) {
        Rect box;

        box.x0 = columns[0];
        box.y0 = y;
        box.y1 = flt_7E7264 + y;
        box.x1 = box.y1 - box.y0 + columns[0];
        sub_2BF260(&box, icon, iconColour);
    } else {
        sprintf(text, "%d", result->place);
        sub_41E30(columns[0], y, text, colour, shadow);
    }
    sub_3FA70(0);
    sprintf(text, "%s", result->name24);
    sub_40A40(text, width, 0, 1);
    sub_41E30(columns[1], y, text, colour, shadow);
    textSetScale(1.0f, 1.0f, 1.0f);
    lost = other->kills[result->unk00];
    won = result->kills[other->unk00];
    sub_3FA70(1);
    sprintf(text, "%d", lost);
    sub_41E30(columns[2] - textWidth(text), y, text, colour, shadow);
    sprintf(text, "%d", won);
    sub_41E30(columns[3] - textWidth(text), y, text, colour, shadow);
    sub_3FA70(0);
}

/* the points of the four teams; returns the line below them */
static float sub_2F0A70(float *columns, float y, unsigned int colour, unsigned int shadow, float alpha, int draw)
{
    char text[6];
    int  i;

    textSetFont(3);
    y += dword_7BA188;
    for (i = 0; i < 4; i++) {
        if (byte_7DE478[i] == 1) {
            if (draw) {
                unsigned int front = colourScaleAlpha(dword_4D1E38[i].colour, alpha);

                sub_41E30(columns[1], y, sub_3D7B0(i + 6398), front, (unsigned int)(alpha * 127.0f) & 0xFF);
                sprintf(text, "%d", sub_64160(i + 1));
                sub_41E30(columns[4] - textWidth(text), y, text, colour, shadow);
            }
            y += flt_7E7264;
        }
    }
    return dword_7BA188 * 2.5f + y;
}

/* room between the lines above and below a menu of the first player */
static float sub_2F0BA0(void)
{
    float top = sub_2E44E0(0);

    return dword_7E71C8->height - (sub_2E4540(0) + top);
}

/* the results of a game; returns the height. draw 0 = only measure. */
static float sub_2F0C40(Menu *menu, MenuItem *item, Rect *rect, int draw)
{
    float y = rect->y0;
    float room = sub_2F0BA0();
    int   tight = 0;
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    unsigned int shadow = (unsigned int)(menu->alpha * 64.0f) & 0xFF;
    unsigned int titleColour = colourScaleAlpha(0x7F7F7F7F, menu->alpha);
    unsigned int titleShadow = colourScaleAlpha(0x05235A50, menu->alpha);
    int   teams = sub_2EF160() != 0;
    float columns[5];
    int   titles[3];
    float widths[3];
    float gap, titleWidth, nameWidth;
    unsigned int ownColour, ownShadow;
    int   widest, i;

    if (item && item->textHeight * dword_7BA188 >= room)
        tight = 1;
    else
        y += 5.0f;
    columns[0] = rect->x0;
    columns[1] = dword_7BA038 * 5.0f + rect->x0;
    columns[4] = rect->x1 - dword_7BA038 * 2.0f;
    if (dword_761C78 > -1) {
        columns[2] = rect->x1 - dword_7BA038 * 30.0f;
        columns[3] = rect->x1 - dword_7BA038 * 2.0f;
        titles[0] = g_language == 3 ? 1828 : 2553;
        titles[1] = g_language == 3 ? 1829 : 6391;
        titles[2] = 0;
    } else {
        columns[2] = rect->x1 - dword_7BA038 * 38.0f;
        columns[3] = rect->x1 - dword_7BA038 * 20.0f;
        titles[0] = 6203;
        titles[1] = 1832;
        titles[2] = 2533;
    }
    textSetFont(9);
    gap = columns[3] - columns[2];
    titleWidth = gap - dword_7BA038 * 3.0f;
    widths[0] = textWidth(textToUpper(sub_3D7B0(titles[0])));
    widths[1] = textWidth(textToUpper(sub_3D7B0(titles[1])));
    widths[2] = textWidth(textToUpper(sub_3D7B0(titles[2])));
    nameWidth = (rect->x1 - dword_7BA038 * 38.0f - columns[1]) * 0.8f;
    if (widths[1] > widths[0])
        widest = widths[1] > widths[2] ? 1 : 2;
    else
        widest = widths[0] > widths[2] ? 0 : 2;
    if (draw) {
        float line = dword_7BA188 + y;
        float size, width;
        char *text;

        textSetFont(2);
        if (dword_761C78 != -1 && dword_7DE4C0[dword_761C78] >= 0) {
            width = columns[2] - (dword_7BA038 + titleWidth + columns[1]);

            sub_40A40(sub_63EA0(dword_7DE4C0[dword_761C78])->name24, width, 0, 1);
            sub_41E30(columns[1], line, sub_63EA0(dword_7DE4C0[dword_761C78])->name24, titleColour, titleShadow);
        } else {
            width = columns[2] - gap - columns[1] - dword_7BA038 * 2.0f;

            sub_40A40(sub_3D7B0(6207), width, 0, 1);
            sub_41E30(columns[1], line, sub_3D7B0(6207), titleColour, titleShadow);
        }
        textSetScale(1.0f, 1.0f, 1.0f);
        size = ((flt_7E7264 * 0.6f) * dword_7BA030) * dword_7BA038;
        dword_7629F8.flags = 0;
        sub_2E4D30(&dword_7629F8, size + columns[0], line - size * 0.5f, size * 0.5f + line, size, menu->alpha);
        textSetFont(9);
        sub_40A40(textToUpper(sub_3D7B0(titles[widest])), titleWidth, 0, 1);
        text = textToUpper(sub_3D7B0(titles[0]));
        sub_41E30(columns[2] - textWidth(text), y, text, titleColour, titleShadow);
        text = textToUpper(sub_3D7B0(titles[1]));
        sub_41E30(columns[3] - textWidth(text), y, text, titleColour, titleShadow);
        if (dword_761C78 == -1) {
            text = textToUpper(sub_3D7B0(titles[2]));
            sub_41E30(columns[4] - textWidth(text), y, text, titleColour, titleShadow);
        }
        textSetScale(1.0f, 1.0f, 1.0f);
    }
    y += flt_7E7264;
    y += tight ? dword_7BA188 * 0.5f : dword_7BA188;
    if (draw) {
        float foot = teams && byte_7DE455 != 3 ? sub_2F0A70(columns, rect->x1, colour, shadow, menu->alpha, 0) - rect->x1 : 0.0f;

        sub_2D8100(rect->x0, y, columns[2], 0.0f, menu->alpha * 0.8f, 0);
        sub_2D8100(columns[2], y, rect->x1, menu->alpha * 0.8f, 0.0f, 0);
        if (rect->y1 - (foot + y) > 60.0f) {
            Rect box;
            unsigned int light;

            box.x1 = columns[4];
            box.x0 = box.x1 - 60.0f;
            box.y1 = rect->y1 - foot;
            box.y0 = box.y1 - 60.0f;
            light = (unsigned int)(menu->alpha * 32.0f) & 0xFF;
            sub_2BF2C0(&box, texGetId(dword_4D1F78[byte_7DE456].texture), light | 0x325A7F00, light | 0x7F7F7F00);
        }
    }
    if (!tight)
        y += dword_7BA188;
    ownColour = colourScaleAlpha(0x7F7F7F7F, sub_2E6430(menu->alpha));
    ownShadow = colourScaleAlpha(0x05235A50, sub_2E6430(menu->alpha));
    textSetFont(18);
    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        if (dword_7DE4C0[i] >= 0) {
            Chr *chr = &g_chrs[dword_7DE4C0[i]];

            if (chr && (byte_7DE456 != 19 || chr->index < g_numPlayers || !sub_D6C90(chr->type48))) {
                if (draw) {
                    PlayerResult *result = sub_63EA0(dword_7DE4C0[i]);
                    int   own = isLocalPlayer(result);
                    unsigned int front, back;
                    float alpha;

                    if (dword_761C78 == -1) {
                        if (own) {
                            front = ownColour;
                            back = ownShadow;
                            alpha = sub_2E6430(menu->alpha);
                        } else {
                            front = colour;
                            back = shadow;
                            alpha = menu->alpha;
                        }
                        if (teams) {
                            unsigned int mark = colourScaleAlpha(dword_4D1E38[result->team - 1].colour, alpha);

                            sub_2F0660(columns, y, result, nameWidth, texGetId(dword_4D1F78[byte_7DE456].texture), mark, front, back);
                        } else
                            sub_2F0660(columns, y, result, nameWidth, -1, 0, front, back);
                    } else {
                        if (dword_761C78 == i) {
                            front = ownColour;
                            back = ownShadow;
                            alpha = sub_2E6430(menu->alpha);
                        } else {
                            front = colour;
                            back = shadow;
                            alpha = menu->alpha;
                        }
                        if (dword_7DE4C0[dword_761C78] >= 0) {
                            if (teams)
                                sub_2F08E0(columns, result, sub_63EA0(dword_7DE4C0[dword_761C78]), y, nameWidth,
                                           texGetId(dword_4D1F78[byte_7DE456].texture),
                                           colourScaleAlpha(dword_4D1E38[result->team - 1].colour, alpha), front, back);
                            else
                                sub_2F08E0(columns, result, sub_63EA0(dword_7DE4C0[dword_761C78]), y, nameWidth, -1, 0, front, back);
                        }
                    }
                }
                y += flt_7E7264;
            }
        }
    }
    if (teams && byte_7DE455 != 3) {
        if (draw) {
            sub_2D8100(rect->x0, y, columns[2], 0.0f, menu->alpha * 0.8f, 0);
            sub_2D8100(columns[2], y, rect->x1, menu->alpha * 0.8f, 0.0f, 0);
        }
        y = sub_2F0A70(columns, y, colour, shadow, menu->alpha, draw);
    }
    return y - rect->y0;
}

/* a table with a title between two lines, a name on the left and a value on the right of every row; returns the line below it */
static __inline void drawRight(float right, float y, char *text, unsigned int colour, unsigned int shadow)
{
    sub_41E30(right - textWidth(text), y, text, colour, shadow);
}

float sub_2F1780(char (*names)[128], char *title, int *own, char (*values)[128], int count, float x, float y, int centre, float alpha, int draw)
{
    unsigned int colour = colourScaleAlpha(0x7878787F, alpha);
    unsigned int shadow = colourScaleAlpha(0x1E1E1E7F, alpha);
    unsigned int titleColour = colourScaleAlpha(0x7F7F7F7F, alpha);
    unsigned int titleShadow = colourScaleAlpha(0x05235A50, alpha);
    float width = dword_7BA038 * 42.5f;
    float nameWidth = dword_7BA038 * 28.5f;
    float left = dword_7BA038 + x;
    int   i;

    textSetFont(3);
    if (draw) {
        float light = alpha * 0.5f;
        float middle = width * 0.5f + x;
        float top = y - 2.0f;
        float right;
        char *text;

        sub_2D8100(x, top, middle, 0.0f, light, 0);
        right = width + x;
        sub_2D8100(middle, top, right, light, 0.0f, 0);
        sub_2D8100(x, flt_7E7264 + y + 2.0f, middle, 0.0f, light, 0);
        sub_2D8100(middle, flt_7E7264 + y + 2.0f, right, light, 0.0f, 0);
        text = textToUpper(title);
        sub_40A40(text, width, 0, 1);
        sub_41E30((width - textWidth(text)) * 0.5f + x, y, text, titleColour, titleShadow);
        textSetScale(1.0f, 1.0f, 1.0f);
    }
    y = flt_7E7264 * 1.25f + y;
    titleColour = colourScaleAlpha(0x7F7F7F7F, sub_2E6430(alpha));
    titleShadow = colourScaleAlpha(0x05235A50, sub_2E6430(alpha));
    textSetFont(18);
    if (draw)
        sub_1ED50(texGetId(1));
    for (i = 0; i < count; i++) {
        if (names[i] && textWidth(names[i]) > 0.0f) {
            if (draw) {
                if (centre)
                    left = (width - textWidth(names[i])) * 0.5f + x;
                if (own[i]) {
                    sub_40A40(names[i], nameWidth, 0, 1);
                    sub_41E30(left, y, names[i], titleColour, titleShadow);
                    textSetScale(1.0f, 1.0f, 1.0f);
                    sub_3FA70(1);
                    drawRight(width + x, y, values[i], titleColour, titleShadow);
                    sub_3FA70(0);
                } else {
                    sub_40A40(names[i], nameWidth, 0, 1);
                    sub_41E30(left, y, names[i], colour, shadow);
                    textSetScale(1.0f, 1.0f, 1.0f);
                    sub_3FA70(1);
                    drawRight(width + x, y, values[i], colour, shadow);
                    sub_3FA70(0);
                }
            }
        } else if (draw) {
            float right = width + x;

            sub_41E30(right - textWidth(sub_3D7B0(3731)), y, sub_3D7B0(3731), colour, shadow);
        }
        y += flt_7E7264;
    }
    return y + flt_7E7264;
}

/* the five best of one statistic. kind: 0 a number, 1 with one decimal, 2 per cent, 3 a time */
static __inline int isListed(int *who, int count, int index)
{
    int k;

    for (k = 0; k < count; k++)
        if (who[k] == index)
            return 1;
    return 0;
}

float sub_2F1C80(float x, float y, int stat, int kind, float scale, int title, float alpha, int draw)
{
    float best[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    int   who[5] = { -1, -1, -1, -1, -1 };
    int   own[5];
    char  values[5][128];
    char  names[5][128];
    float limit = FLT_MAX;
    int   player = -1;
    int   i, j;
    float value;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < g_numPlayers + dword_7A2958; j++) {
            Chr *chr = &g_chrs[j];

            if (chr && (byte_7DE456 != 19 || chr->index < g_numPlayers || !sub_D6C90(chr->type48))) {
                value = statGet(stat, chr->index);

                if (value < limit && value > best[i]) {
                    player = chr->index;
                    who[i] = j;
                    best[i] = value;
                } else if (value == limit && value > best[i]) {
                    if (!isListed(who, i, j)) {
                        player = chr->index;
                        who[i] = j;
                        best[i] = value;
                    }
                }
            }
        }
        limit = best[i];
        if (who[i] > -1)
            strcpy(names[i], (char *)g_chrs[who[i]].name);
        else
            names[i][0] = 0;
        if (kind == 0) {
            sprintf(values[i], "%d", (int)best[i]);
        } else if (kind == 1) {
            sprintf(values[i], "%.1f", scale * best[i]);
        } else if (kind == 3) {
            int   minutes, rest, hundredths;

            value = best[i];
            minutes = (int)value / 60;
            rest = (int)value % 60;
            hundredths = (int)((value - (float)(int)value) * 100.0f);

            if (minutes > 99)
                minutes = 99;
            if (value == 0.0f)
                sprintf(values[i], "%s", sub_3D7B0(3731));
            else
                sprintf(values[i], "%d:%02d.%02d", minutes, rest, hundredths);
        } else {
            sprintf(values[i], "%.1f%%", scale * best[i]);
        }
        own[i] = 0;
        if (g_chrs[player].prop && g_chrs[player].prop->player && g_players[player].controller >= 0)
            own[i] = 1;
    }
    return sub_2F1780(names, sub_3D7B0(title), own, values, 5, x, y, 0, alpha, draw);
}

/* players with more than nothing in a statistic */
int sub_2F1FC0(int stat)
{
    int i, count = 0;

    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        Chr *chr = &g_chrs[i];

        if (chr && (byte_7DE456 != 19 || chr->index < g_numPlayers || !sub_D6C90(chr->type48))) {
            if (statGet(stat, chr->index) > 0.0f)
                count++;
        }
    }
    return count;
}

/* the order of the seven statistics: those that most players have first, -1 behind the last */
void sub_2F2050(int *order, int *stats)
{
    float value[7];
    float best = 0.0f;
    int   used = 0;
    int   i, pick;

    for (i = 0; i < 7; i++) {
        if (i == 6 && sub_2EF160())
            value[6] = 0.0f;
        else
            value[i] = (float)sub_2F1FC0(stats[i]) * ((float)(7 - i) * 0.1f + 1.0f);
    }
    for (i = 0; i < 7; i++) {
        pick = -1;
        if (value[0] >= 0.0f && !(used & 1)) {
            pick = 0;
            best = value[0];
        }
        if (value[1] >= best && !(used & 2)) {
            pick = 1;
            best = value[1];
        }
        if (value[2] >= best && !(used & 4)) {
            pick = 2;
            best = value[2];
        }
        if (value[3] >= best && !(used & 8)) {
            pick = 3;
            best = value[3];
        }
        if (value[4] >= best && !(used & 0x10)) {
            pick = 4;
            best = value[4];
        }
        if (value[5] >= best && !(used & 0x20)) {
            pick = 5;
            best = value[5];
        }
        if (value[6] >= best && !(used & 0x40)) {
            pick = 6;
            best = value[6];
        }
        if (best > 0.0f)
            order[i] = pick;
        else
            order[i] = -1;
        if (pick > -1)
            used |= 1 << pick;
        best = 0.0f;
    }
}

/* the tables of the best, up to four of the seven; returns the height, and the width through the pointer */
static float sub_2F2200(Rect *rect, float alpha, float *width, int draw)
{
    int   stats[7] = { 7, 23, 73, 26, 10, 13, 42 };
    int   titles[7] = { 1813, 1823, 1817, 6866, 1827, 1834, 1835 };
    int   kinds[7] = { 0, 0, 3, 0, 2, 0, 3 };
    float scales[7] = { 1.0f, 1.0f, 1.0f, 1.0f, 100.0f, 1.0f, 1.0f };
    int   order[7];
    float y = dword_7BA188 * 0.5f + rect->y0;
    float bottom = y;
    float right = dword_7BA038 * 45.5f + rect->x0;
    float left = rect->x0;
    float height;
    int   i, count = 0;

    sub_2F2050(order, stats);
    for (i = 0; i < 7; i++)
        if (order[i] > -1)
            count++;
    if (count > 3) {
        sub_2F1C80(left, y, stats[order[0]], kinds[order[0]], scales[order[0]], titles[order[0]], alpha, draw);
        y = sub_2F1C80(right, y, stats[order[1]], kinds[order[1]], scales[order[1]], titles[order[1]], alpha, draw) + dword_7BA188;
        sub_2F1C80(left, y, stats[order[2]], kinds[order[2]], scales[order[2]], titles[order[2]], alpha, draw);
        bottom = sub_2F1C80(right, y, stats[order[3]], kinds[order[3]], scales[order[3]], titles[order[3]], alpha, draw);
        height = (bottom - rect->y0 - dword_7BA184) * dword_7BA030;
        *width = 95.0f;
    } else if (count >= 2) {
        sub_2F1C80(right, y, stats[order[0]], kinds[order[0]], scales[order[0]], titles[order[0]], alpha, draw);
        bottom = sub_2F1C80(left, y, stats[order[1]], kinds[order[1]], scales[order[1]], titles[order[1]], alpha, draw);
        height = (bottom - rect->y0 - dword_7BA184) * dword_7BA030;
        *width = 95.0f;
    } else if (count == 1) {
        float table = dword_7BA038 * 42.5f;

        bottom = sub_2F1C80((rect->x1 + rect->x0 - table) * 0.5f, y, stats[order[0]], kinds[order[0]], scales[order[0]],
                            titles[order[0]], alpha, draw);
        *width = 52.5f;
        height = (bottom - rect->y0 - dword_7BA184) * dword_7BA030;
    } else {
        textSetFont(9);
        *width = textWidth(sub_3D7B0(1765));
        if (draw)
            sub_41E30((rect->x1 + rect->x0 - *width) * 0.5f, y, sub_3D7B0(1765), colourScaleAlpha(0x7F7F7F7F, alpha),
                      colourScaleAlpha(0x05235A50, alpha));
        *width = *width * dword_7BA18C + dword_7BA038 * 5.0f;
        height = (flt_7E7264 * 2.0f - dword_7BA184) * dword_7BA030;
    }
    bottom = (bottom - rect->y0 - dword_7BA184) * dword_7BA030;
    return bottom > height ? bottom : height;
}

void sub_2F26C0(Menu *menu, MenuItem *item, Rect *rect)
{
    float width;

    sub_2F2200(rect, menu->alpha, &width, 1);
}

/* what can be done during or after a game */
void sub_2F26F0(void)
{
    char *text;

    sub_71C50(0x10400);
    if (byte_7DE455 != 10 && !(g_gameFlags & 0x40) && !(g_gameFlags & 0x8000000)) {
        if (sub_65250() && netIsHost()) {
            if (!netIsActive()) {
                sub_79D60(sub_3D7B0(6046), -1, 0, 0.0f, sub_2EB0C0, 0);
                if (g_gameFlags & 0x4000000)
                    text = sub_3D7B0(6060);
                else
                    text = sub_3D7B0(6059);
                sub_79D60(text, -1, 0, 0.0f, sub_2EAF60, 0);
            } else {
                if (sub_352880())
                    sub_79D60(sub_3D7B0(6895), -1, 0, 0.0f, sub_2EC2A0, 0);
                if (dword_79094C != 100)
                    sub_79D60(sub_3D7B0(6189), -1, 0, 0.0f, sub_2EC230, 0);
                if (netIsActive())
                    sub_79D60(sub_3D7B0(6046), -1, 0, 0.0f, sub_2EB280, 0);
                sub_79D60(sub_3D7B0(6061), -1, 0, 0.0f, sub_2EC030, 0);
            }
        } else if (sub_65250()) {
            if (netIsActive()) {
                if (sub_352880())
                    sub_79D60(sub_3D7B0(6895), -1, 0, 0.0f, sub_2EC2A0, 0);
                if (netIsActive())
                    sub_79D60(sub_3D7B0(6046), -1, 0, 0.0f, sub_2EB280, 0);
                sub_79D60(sub_3D7B0(6061), -1, 0, 0.0f, sub_2EC030, 0);
            } else {
                sub_79D60(sub_3D7B0(6059), -1, 0, 0.0f, sub_2EAF60, 0);
            }
        }
    } else if (dword_7DE45C & 0x8000) {
        if (byte_7DE455 == 10 && !(g_gameFlags & 0x40) && dword_79094C != 100)
            sub_79D60(sub_3D7B0(6045), -1, 0, 0.0f, sub_2EB0A0, 0);
        else {
            if (g_gameFlags & 0x4000000)
                text = sub_3D7B0(6060);
            else
                text = sub_3D7B0(6045);
            sub_79D60(text, -1, 0, 0.0f, sub_2EAF60, 0);
        }
        sub_79D60(sub_3D7B0(6047), -1, 0, 0.0f, sub_2EB0C0, 0);
        if (sub_25EE60(0))
            sub_79D60(sub_3D7B0(6048), -1, 0, 0.0f, sub_2EB290, 0);
    } else {
        if (byte_7DE455 == 10 && sub_25EE60(dword_7B0C7C->num))
            sub_79D60(sub_3D7B0(6048), -1, 0, 0.0f, sub_2EB290, 0);
        sub_79D60(sub_3D7B0(6050), -1, 0, 0.0f, sub_2EB0C0, 0);
        sub_79D60(sub_3D7B0(6059), -1, 0, 0.0f, sub_2EAF60, 0);
    }
}

/* lines of the results, at least 1 */
int sub_2F29D0(void)
{
    int i, count = 0;

    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        if (dword_7DE4C0[i] >= 0) {
            if (byte_7DE456 != 19 || g_chrs[dword_7DE4C0[i]].index < g_numPlayers
                    || !sub_D6C90(g_chrs[dword_7DE4C0[i]].type48))
                count++;
        }
    }
    return count < 1 ? 1 : count;
}

void sub_2F2A50(Menu *menu, MenuItem *item, Rect *rect)
{
    sub_2F0C40(menu, item, rect, 1);
}

void sub_2F2A70(Menu *menu)
{
    if (netIsActive())
        sub_79B70(dword_761BBC[0], off_5247B0);
    else
        sub_79B70(dword_761BBC[0], off_5247A0);
}

/* up and down in the results */
void sub_2F2AB0(Menu *menu)
{
    if (!(menu->buttons & 0x10000) || (menu->unkC8 & 2)) {
        if ((menu->buttons & 0x20000) && !(menu->unkC8 & 1)) {
            dword_7629F8.right = 1.0f;
            do {
                dword_761C78++;
                if (dword_761C78 >= g_numPlayers + dword_7A2958) {
                    dword_761C78 = -1;
                    break;
                }
            } while (dword_7DE4C0[dword_761C78] < 0);
        }
    } else {
        dword_7629F8.left = 1.0f;
        do {
            dword_761C78--;
            if (dword_761C78 < -1)
                dword_761C78 = g_numPlayers + dword_7A2958 - 1;
        } while (dword_761C78 != -1 && dword_7DE4C0[dword_761C78] < 0);
    }
}

void sub_2F2B70(Menu *menu)
{
    if (sub_2E4740())
        sub_79B70(dword_761BBC[0], off_524740);
    else
        sub_79B70(dword_761BBC[0], off_524790);
}

/* the results of each player in a part of the screen */
void sub_2F2BB0(Menu *menu)
{
    int i;

    sub_75B70((sub_1CDAE0() > 2 ? 0x40000000 : 0) | 0x200000, 0, 0.0f, sub_2F2B70, 0);
    for (i = 0; i < sub_1CDAE0(); i++)
        sub_78E50(menu, &off_524BA0[i], 2);
    sub_77400(menu, off_524BA0);
    menu->unk210 = 2.5f;
    sub_74A00(0, sub_3D7B0(2909), 0, 0);
    sub_75E70();
    dword_761C64 = 0;
}

void sub_2F2C60(void)
{
    if (netIsActive() && !(g_players[sub_356800(0)].flags & 0x40000) && (dword_761C48[0]->flags & 4))
        sub_79B70(dword_761BBC[0], off_5247B0);
    else if (sub_1CDAE0() == 1)
        sub_79B70(dword_761BBC[0], off_524710);
    else
        sub_79B70(dword_761BBC[0], off_524720);
}

void sub_2F2CE0(void)
{
    int i;

    for (i = 0; i < sub_1CDAE0(); i++)
        dword_761BCC[i] = 0;
    dword_761C48[0]->arrows.flags = 1;
    dword_761C78 = -1;
    sub_2F2C60();
}

void sub_2F2D30(void)
{
    dword_761C48[0]->flags &= ~0x400;
}

static void *sub_2F2D40(void *def)
{
    int i = sub_2E4990(def);

    while (i > 0) {
        PausePage *page = &dword_5247C0[i - 1];

        if (page->available && page->available()) {
            if (dword_7BA16C)
                playSound(dword_7BA178->unk08);
            if (i - 1 == sub_2E49F0())
                dword_761C48[dword_7BA9E0]->arrows.flags = 1;
            else
                dword_761C48[dword_7BA9E0]->arrows.flags = 0;
            dword_761C48[dword_7BA9E0]->arrows.left = 1.0f;
            return page->def;
        }
        i = sub_2E4990(page->def);
    }
    return 0;
}

static void *sub_2F2E10(void *def)
{
    int i = sub_2E4990(def);

    while (i >= 0 && i < 11) {
        PausePage *page = &dword_5247C0[i + 1];

        if (page->available && page->available()) {
            if (dword_7BA16C)
                playSound(dword_7BA178->unk08);
            if (i + 1 == sub_2E4A30())
                dword_761C48[dword_7BA9E0]->arrows.flags = 2;
            else
                dword_761C48[dword_7BA9E0]->arrows.flags = 0;
            dword_761C48[dword_7BA9E0]->arrows.right = 1.0f;
            return page->def;
        }
        i = sub_2E4990(page->def);
    }
    return 0;
}

/* is a menu open? */
int sub_2F2EF0(void)
{
    int i;

    for (i = 0; i < sub_1CDAE0(); i++)
        if (sub_2E4B80(i))
            return 1;
    return 0;
}

/* to the page before */
void sub_2F2F50(Menu *menu)
{
    if (!(dword_789640 & (1 << dword_7BA9E0)) && !(dword_7894FC & (1 << dword_7BA9E0))) {
        if (sub_2F2D40(menu->def))
            sub_79860(dword_761BBC[dword_7BA9E0], sub_2F2D40(menu->def), -1);
    }
}

/* to the next page */
void sub_2F2FA0(Menu *menu)
{
    if (!(dword_789640 & (1 << dword_7BA9E0)) && !(dword_7894FC & (1 << dword_7BA9E0))) {
        if (sub_2F2E10(menu->def))
            sub_79860(dword_761BBC[dword_7BA9E0], sub_2F2E10(menu->def), -1);
    }
}

void sub_2F3C70(Menu *menu)
{
    if (dword_79094C > 100 || sub_1CDAE0() <= 1 || (menu->flags & 0x200))
        sub_2D7AE0(menu);
}

/* the lines under the menu that say what the buttons do, side by side */
void sub_2F3CA0(Menu *menu)
{
    float total = 0.0f, room = (float)dword_7E71C8->width * 0.85f, taken = 0.0f;
    unsigned int colour[4];
    int   line[4];
    int   x[4];
    char  text[4][128];
    int   i, left, player, count;
    PauseMenu *pause;

    if (onlineIsLive()) {
        int news = sub_38D10(0, 1);
        int more = sub_396B0(0, 1);

        if (news || sub_38E90(1, 1))
            taken = 32.0f;
        if (more)
            taken += 32.0f;
    }
    player = dword_7B0C7C->controller;
    room -= taken;
    dword_7BA9E0 = player;
    pause = dword_761C48[player];
    count = 0;
    textSetFont(21);
    for (i = 0; i < 4; i++) {
        if (menu->button[i].button != -1 && sub_73E10(menu, i)) {
            sub_40370(text[count], menu->button[i].text, menu->button[i].button);
            total += textWidth(text[count]);
            if (sub_76510(menu, i))
                colour[count] = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
            else
                colour[count] = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x28282800;
            if (count > 0)
                total += 20.0f;
            count++;
        }
    }
    player = dword_7B0C7C->controller;
    if (sub_2E7EB0(player) && dword_761C64) {
        if (total > room) {
            float scale = (room - (float)(count - 1) * 20.0f) / (total - (float)(count - 1) * 20.0f);

            textSetScale(scale, 1.0f, 1.0f);
            total *= scale;
        }
        left = (int)(((float)dword_7E71C8->width - total) * 0.5f);
        if (sub_1CDAE0() == 4) {
            if (dword_7B0C7C->controller == 1 || dword_7B0C7C->controller == 3)
                left = (int)((float)(dword_4E8CF0 / 2) - dword_7BA038 * 3.0f + (float)left);
        } else if (dword_7B0C7C->controller == 2) {
            left = (int)((float)(dword_4E8CF0 / 2) - dword_7BA038 * 3.0f + (float)left);
        }
    } else if (dword_79094C <= 100 && sub_1CDAE0() > 1 && dword_761C64) {
        left = (int)(((float)dword_4E8CF0 - total) * 0.5f);
    } else {
        left = (int)(((float)dword_7E71C8->width - total) * 0.5f);
    }
    for (i = 0; i < count; i++) {
        line[i] = 0;
        x[i] = left;
        left = (int)((float)(int)textWidth(text[i]) + (float)left + 20.0f);
    }
    if (dword_79094C <= 100 && sub_1CDAE0() > 1 && dword_761C64) {
        if (hasLargeView(dword_7B0C7C->controller))
            sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4 / 2);
        else
            sub_1A010(0, dword_4E8CF4 / 2, dword_4E8CF0, dword_4E8CF4);
    } else {
        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
    }
    sub_19D70(1);
    sub_19650(0);
    for (i = 0; i < count; i++)
        sub_41DC0((float)x[i], (float)(int)(((float)line[i] * 0.07f + 0.024f) * (float)dword_7E71C8->height + pause->bottom), text[i], colour[i]);
    textSetScale(1.0f, 1.0f, 1.0f);
}

/* the look of the menus of a game that is stopped */
void sub_2F4140(void)
{
    itemStyleCreate(0, -1);
    sub_805A0(4128);
    sub_805D0(2.5f, 2.0f, 2.5f, 2.0f);
    sub_80610(3.9f, 3.9f);
    sub_80630(0.0f, 0.0f);
    sub_80650(2.0f, 2.0f);
    sub_80670(0.0f, 0.35f, 0.35f, 0.3f);
    sub_80B30(18, 3, 4);
    sub_806B0(0.2f, 0.9f, 0.9f, 0.0f, 0.0f);
    sub_80730(0, (int)sub_2D8060, 0, (int)sub_2F3C70, 0, (int)sub_2D9390);
    sub_807C0((int)sub_2D82F0, (int)sub_2D82F0);
    sub_807E0(1);
    boxStyleCreate(0, -1);
    sub_809D0(0, 0x7878787F, 0x1E1E1E7F);
    sub_809D0(1, 0x7F7F7F7F, 0x5235A50);
    sub_809D0(2, 0x7F7F7F7F, 0x7F7F7F7F);
    sub_809D0(3, 0x2828287F, 0x2828287F);
    sub_809D0(4, 0x28283250, 0xA0A1E40);
    sub_809F0(0, 0x1E2D4646);
    sub_809F0(1, 0x2D4B697F);
    sub_809F0(2, 0x69737F7F);
    sub_809F0(3, 0x1E283237);
    sub_80A10(2, 0x120A1B7F);
    sub_80A10(3, 127);
    sub_80A10(4, 0x14383C);
    sub_80AD0(0x1E235A00, 0, 0);
    sub_807A0((int)sub_2F3CA0);
    menuStyleCreate(0, -1);
    menuStyleSetIds(-1, 0, 0);
    menuStyleClearEdit();
    menuStyleSelect(0);
}

void sub_2F4300(void)
{
    int i;

    sub_70DB0(0);
    for (i = 0; i < sub_1CDAE0(); i++)
        dword_761C48[i] = memAlloc(sizeof(PauseMenu), 1);
    sub_2F4140();
    sub_2E65E0();
    sub_2D2780();
    dword_7894FC = 0;
    dword_789640 = 0;
}

void sub_2F4370(void)
{
    int i;

    if (!(g_gameFlags & 0x20000000)) {
        for (i = 0; i < sub_1CDAE0(); i++)
            if (sub_3568C0(i))
                sub_2E6D10(i);
    }
}

static __inline void advance(float *time, float dt)
{
    *time += dt;
}

static __inline Menu *currentMenu(void)
{
    Menu *menu = sub_774B0();
    Menu *next = (Menu *)sub_746E0();

    if (next)
        return next;
    return menu;
}

/* a frame of the menu of the current player: the flash, the keys that open and close it, the camera and the moving lights */
void sub_2F2FF0(void)
{
    PauseMenu *pause = dword_761C48[dword_7B0C7C->controller];
    float dt, wide, left, right;
    Camera old;
    Menu *menu, *next;
    int   i;

    dword_7BA9E0 = dword_7B0C7C->controller;
    dt = dword_4E7948 * (1.0f / dword_4E8CEC);
    if ((pause->flags & 4) && (pause->flags & 1) && pause->unk008 >= 1.0f)
        gameSetPaused(1);
    if (pause->flags & 8) {
        pause->unk00C += dt;
        if (!(pause->flags & 0x40)) {
            if (pause->unk00C >= 0.3f && (pause->flags & 1)) {
                sub_2E6D40(dword_7B0C7C->controller);
                pause->flags |= 8;
            }
            if (pause->unk00C >= 0.8f)
                pause->flags &= ~8;
        }
    }
    if ((g_gameFlags & 0x40) && dword_7DE470 == 19)
        sub_55D90(&pause->camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
    else
        sub_55D90(&pause->camera, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    if (dword_7B0C7C->controller && dword_762A08)
        padConsumeAll(dword_7B0C7C->controller);
    sub_55E40(&pause->camera, 8388608.0f, -32767.0f, 0.0f);
    dword_7BA9E0 = dword_7B0C7C->controller;
    wide = (float)dword_7E71C8->width * dword_4C0460;
    left = ((float)dword_7E71C8->width - wide) * 0.5f + (float)dword_7E71C8->x0;
    right = left + wide;
    sub_70FD0(left, (float)dword_7E71C8->y0, right, (float)dword_7E71C8->y1);
    sub_70F90(left, (float)dword_7E71C8->y0, right, (float)dword_7E71C8->y1);
    if (pause->flags & 1) {
        if (!(pause->flags & 6) && (menu = sub_774B0()) != 0 && sub_2E4990(menu->def) != -1 && (dword_7DE30C == 7 || dword_7DE30C == 5)
                && (padGetButtons(dword_7B0C7C->num) & 0x300)) {
            if (!(padGetButtons(dword_7B0C7C->num) & 0x120) || !(pause->flags & 2))
                sub_2E6D40(dword_7BA9E0);
        } else {
            advance(&pause->unk250, dt);
            advance(&pause->unk008, dt);
            if (sub_1CDAE0() == 1) {
                float open = pause->unk008 * 3.3333333f > 1.0f ? 1.0f : pause->unk008 * 3.3333333f;

                sub_55D90(&pause->camera, dword_7E71C8->x0, 0, dword_7E71C8->x1,
                          (int)((float)dword_7E71C8->y1 - (float)sqrt(open) * (float)dword_7E71C8->height * 0.1f));
            }
            sub_55D80(&pause->camera);
            sub_240B0(&old, 0);
            sub_2E4A70();
            sub_55D80(&pause->camera);
        }
        sub_55D80(&pause->camera);
        sub_7A7B0(dword_761BBC[dword_7BA9E0]);
        for (i = 0; i < 10; i++) {
            pause->unk018[i] = pause->unk040[i] * dt + pause->unk018[i];
            if (pause->unk018[i] >= 1.15f) {
                pause->unk018[i] = -randomFloat();
                pause->unk040[i] = (randomFloat() + 1.0f) * 0.5f;
            }
        }
        sub_2E64A0();
        next = currentMenu();
        if (next) {
            float side;

            if (next->def == off_524A20)
                side = 0.51f;
            else
                side = (next->unk60 + next->width + 1.0f) * 0.01f - 0.5f;
            pause->unk06C = 1.0f - (SINE(next->unk1B8 * 3.1415927f + 1.5707964f) + 1.0f) * 0.5f;
            pause->unk068 = pause->unk06C * side;
            return;
        }
    }
    sub_2E4A70();
    pause->unk068 = 1.0f;
    pause->unk06C = 1.0f;
}

static __inline void setMatrices(PauseMenu *pause)
{
    sub_1C5D0((Mtx *)pause->mtx014);
    sub_1C6F0((Mtx *)pause->mtx010);
}

/* the picture of the game behind the menu, on a sheet that flattens while the menu opens. open: 0 to 1 */
void sub_2F3460(float open)
{
    PauseMenu *pause = dword_761C48[dword_7BA9E0];
    unsigned int colour = 0x7F605532;
    float dark = 55.0f;
    float grain;
    float u0, u1, v0, v1;
    int   width, height, texture;
    Grid  grid;

    if (pause->unk004 == -1) {
        height = 1;
        width = 1;
    } else {
        width = texGetWidth(pause->unk004);
        height = texGetHeight(pause->unk004);
    }
    u0 = sub_560E0(-2, (float)dword_7E71C8->x0);
    u1 = sub_560E0(-2, (float)dword_7E71C8->x1);
    v0 = sub_56120(-2, (float)dword_7E71C8->y0);
    v1 = sub_56120(-2, (float)dword_7E71C8->y1);
    sub_19D70(14);
    sub_19650(0);
    if (!(pause->flags & 0x100)) {
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0x7F);
        sub_1ED50(pause->unk004);
        sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x0 + width, dword_7E71C8->y0 + height, 0, 0, width << 4, height << 4,
                  0x8080807F);
        sub_20860(-6, -2, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 2, 2, 1, 0x8080807F);
    }
    sub_1EDE0(-6, -1);
    setMatrices(dword_761C48[dword_7BA9E0]);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_389B0(1);
    grid.cols = 10;
    grid.rows = 10;
    grid.points = unk_761C80;
    if (sub_3C420())
        sub_2E5A30(&grid, -0.16666667f, 0.0f, 1.1666666f, 1.0f, u0, v0, u1, v1, 0);
    else
        sub_2E5A30(&grid, 0.0f, 0.0f, 1.0f, 1.0f, u0, v0, u1, v1, 0);
    if (open < 1.0f) {
        colour = PACK(0x7F, 127.0f - open * 31.0f, 127.0f - open * 42.0f, 127.0f - open * 77.0f);
        dark = open * 55.0f;
        grain = open * 10.0f + 3.0f;
        sub_2E5C20(&grid, open);
    } else {
        grain = 13.0f;
    }
    if (!(pause->flags & 0x100)) {
        sub_19D70(14);
        sub_2E5D70(&grid, -2, colour);
        sub_2E5F20(&grid, -2, colour, 0x6E4A54, pause->unk018, 0.15f, 0.03f, 10.0f);
    }
    sub_19D70(2);
    texture = texGetId(11);
    sub_2E5B80(&grid, 0.0f, 0.0f, 10.0f, 10.0f);
    sub_2E5D70(&grid, texture, ((unsigned int)grain << 24) | 0x6F6049);
    if (!(pause->flags & 0x100)) {
        sub_19D70(10);
        texture = texGetId(12);
        sub_1ED50(texture);
        sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0, 0,
                  g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, (int)(open * 127.0f) | 0xFFFFFF00);
        sub_19D70(1);
        sub_1F790(-6, -1, 0, 0, 0);
        sub_1F090(0, 0, dword_4E8CF0, dword_4E8CF4, 0, 0, dword_4E8CF0 << 4, dword_4E8CF4 << 4, ((int)(open * 63.5f) & 0xFF) | 0x2D7F00);
        sub_19D70(1);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, ((int)dark << 24) | 0x1E1405);
    }
}

/* the menu of the current player with the dark borders above and below */
void sub_2F38E0(void)
{
    PauseMenu *pause = dword_761C48[dword_7B0C7C->controller];

    dword_7BA9E0 = dword_7B0C7C->controller;
    sub_55D80(&dword_7B0CC0->camera);
    sub_56080();
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    if ((pause->flags & 1) && (!(pause->flags & 0x80) || (pause->flags & 0x100)) && (!dword_762A08 || !dword_7B0C7C->controller)) {
        Menu *menu = sub_774B0();
        Menu *next = (Menu *)sub_746E0();
        float part = sub_74BC0();
        float to = 1.0f, from = 1.0f;
        float open = 1.0f, speed = 1.0f;
        float shade, border;

        if (next && (next->flags & 0x40000000))
            from = 0.0f;
        if (menu && (menu->flags & 0x40000000))
            to = 0.0f;
        border = (1.0f - part) * from + to * part;
        shade = border;
        if (border > 0.0f)
            border = (float)sqrt(border);
        if (pause->unk250 < 0.5f) {
            float now = pause->unk250 * 2.0f;

            if (now > 0.0f)
                now = (float)sqrt(now);
            border = now * border;
            open = now;
        }
        pause->top = sub_2E44E0(dword_7B0C7C->controller) * border + dword_7E71C8->y0;
        pause->bottom = (float)dword_7E71C8->y1 - sub_2E4540(dword_7B0C7C->controller) * open;
        if (pause->unk250 < 0.55f)
            speed = pause->unk250 * 1.8181818f;
        sub_2F3460(speed * speed);
        sub_19D70(1);
        sub_19650(0);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, (int)pause->top, 0x7F);
        sub_1EFB0(dword_7E71C8->x0, (int)pause->bottom, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0x7F);
        sub_19D70(2);
        sub_2D8100((float)dword_7E71C8->x0, pause->top, (float)dword_7E71C8->cx, 0.0f, shade, 1);
        sub_2D8100((float)dword_7E71C8->cx, pause->top, (float)dword_7E71C8->x1, shade, 0.0f, 1);
        sub_2D8100((float)dword_7E71C8->x0, pause->bottom, (float)dword_7E71C8->cx, 0.0f, 1.0f, 1);
        sub_2D8100((float)dword_7E71C8->cx, pause->bottom, (float)dword_7E71C8->x1, 1.0f, 0.0f, 1);
        sub_19D70(1);
        sub_2E53C0((int)(pause->top - (float)dword_7E71C8->height * 0.07f), (int)(pause->top - (float)dword_7E71C8->height * 0.02f), shade);
        sub_55D80(&pause->camera);
        sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
        sub_56080();
        sub_78950(dword_761BBC[dword_7BA9E0], 0);
    }
}

/* end of a game: the first player gets the menu with the results, the others wait */
void sub_2F43D0(int player)
{
    if (player >= 0 && player < 4) {
        PauseMenu *pause = dword_761C48[player];

        playSound(3434);
        if ((g_gameFlags & 0x40) && dword_7DE470 == 19)
            sub_55D90(&dword_7B0CC0->camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
        if (sub_65250()) {
            if (player > 0) {
                sub_2E6D10(player);
                g_players[sub_356800(player)].view->flags &= ~1;
                pause->flags |= 0x200;
            } else {
                sub_2E68E0(player);
                sub_55D90(&g_players[sub_356800(player)].view->camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
                sub_2F2CE0();
            }
        } else {
            if (byte_7DE455 == 10 && g_numPlayers > 1) {
                dword_761C64 = 0;
                if (player > 0) {
                    sub_2E6D10(player);
                    g_players[player].view->flags &= ~1;
                    pause->flags |= 0x200;
                } else {
                    sub_2E68E0(player);
                    sub_55D90(&g_players[player].view->camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
                    sub_79B70(dword_761BBC[player], off_524730);
                }
            } else {
                if (pause->flags & 1)
                    sub_2E6D10(player);
                sub_2E68E0(player);
            }
            if (onlineIsLive() && (g_gameFlags & 0x40) && !sub_42690())
                sub_79B70(dword_761BBC[player], off_4E97F4);
            else
                sub_79B70(dword_761BBC[player], off_524730);
        }
        dword_789640 = 0;
        pause->flags |= 0x24;
        pause->unk008 = 0.0f;
    }
}

/* how far a text fades out at the ends of the window */
static __inline int edgeHeight(void)
{
    return sub_1CDAE0() == 1 ? (dword_74CF64 ? 17 : 15) : (dword_74CF64 ? 9 : 8);
}

/* a task: its text at the left and how it stands at the right. Returns the height; draw 0 only measures */
float sub_2F45F0(Objective *objective, Menu *menu, int left, int y, int right, int bottom, int alpha, int draw)
{
    unsigned int colour = (alpha & 0xFF) | 0x6E6E6E00;
    unsigned int front = 0, back = 0;
    char *state = " ";
    int   narrow;
    char  time[100];
    float width, height;
    char *text;

    if (menu)
        narrow = sub_2E7EB0(menu->player);
    else
        narrow = 0;
    if (draw)
        sub_19D70(1);
    textSetFont(sub_1CDAE0() <= 2 ? 3 : 18);
    switch (objective->state) {
    case 2:
    case 3:
        if (menu) {
            if (byte_7DE455 == 3 && dword_7DE30C >= 8) {
                if (dword_7B0C7C->prop->chr->team == 1) {
                    state = sub_3D7B0(6180);
                    front = (alpha & 0xFF) | 0x64000000;
                    back = (alpha & 0xFF);
                } else {
                    state = sub_3D7B0(6181);
                    front = (alpha & 0xFF) | 0x78787800;
                    back = (alpha & 0xFF) | 0x5000;
                }
            } else {
                state = sub_3D7B0(6176);
                front = (alpha & 0xFF) | 0x3C3C3C00;
                back = (alpha & 0xFF);
            }
            if (objective->flags & 1) {
                int progress, goal;

                sub_227360(objective, &progress, &goal);
                state = strFormat("%d/%d", progress, goal);
            }
        } else if (objective->state == 2) {
            char *first = sub_3D7B0(6177);
            int   middle;

            state = sub_3D7B0(6178);
            middle = (int)((float)right - textWidth(state) * 0.5f);
            front = (alpha & 0xFF) | 0x64640000;
            back = (alpha & 0xFF);
            if (draw)
                sub_41E30((float)(int)((float)middle - textWidth(first) * 0.5f), (float)bottom, first, front, back);
            bottom = (int)((float)bottom + flt_7E7264);
        } else {
            state = sub_3D7B0(6179);
            front = (alpha & 0xFF) | 0x64320A00;
            back = (alpha & 0xFF);
        }
        break;
    case 4:
        state = sub_3D7B0(6180);
        front = (alpha & 0xFF) | 0x64000000;
        back = (alpha & 0xFF);
        if (byte_7DE455 == 3) {
            sub_64FC0(time, objective->unk34);
            state = time;
        }
        break;
    case 5:
        state = sub_3D7B0(6181);
        front = (alpha & 0xFF) | 0x78787800;
        back = (alpha & 0xFF) | 0x5000;
        if (byte_7DE455 == 3) {
            sub_64FC0(time, objective->unk34);
            if (dword_7B0C7C->prop->chr->team == 2) {
                front = (alpha & 0xFF) | 0x64000000;
                back = (alpha & 0xFF);
            }
            state = time;
        }
        break;
    }
    if (narrow)
        width = (float)right - (dword_7BA038 * 2.0f + (float)left);
    else
        width = (float)right - textWidth(state) - dword_7BA038 * 2.0f - (float)left;
    textSetFont(sub_1CDAE0() <= 2 ? 3 : 18);
    text = textWrap(sub_227310(&objective->number), width);
    height = textHeight(text);
    if (draw) {
        if (menu)
            sub_41D20((float)left, (float)y, 0, text, colour, menu->unkAC - (float)edgeHeight(), menu->unkAC, menu->unkB4 + menu->unkAC,
                      menu->unkB4 + menu->unkAC + (float)edgeHeight());
        else
            sub_41E30((float)left, (float)y, text, colour, (alpha & 0xFF) | 0x1E1E1E00);
        if (narrow) {
            bottom = (int)((float)bottom + height);
            y = (int)((float)y + height);
        }
        if (menu)
            sub_42010((float)right - textWidth(state), (float)y, 0, state, front, back, menu->unkAC - (float)edgeHeight(), menu->unkAC,
                      menu->unkB4 + menu->unkAC, menu->unkB4 + menu->unkAC + (float)edgeHeight());
        else
            sub_41E30((float)right - textWidth(state), (float)bottom, state, front, back);
    }
    if (narrow)
        height += flt_7E7264;
    return height;
}

/* shown after the layout screen: what is missing, or whether to keep it */
void sub_2F4C80(Menu *menu)
{
    int missing[NUM_BUTTONS];
    int count = sub_2E7940(missing);

    if (sub_2E7EB0(menu->player))
        sub_75B70(0, sub_3D7B0(6052), 80.0f, 0, sub_2E7C70);
    else
        sub_75B70(0, sub_3D7B0(6052), 65.0f, 0, sub_2E7C70);
    sub_71E40(menu->unk1E4);
    if (CONTROLS.layout == 0 && count > 0)
        sub_2E7CA0(menu);
    else
        sub_2E7D50(menu);
    sub_771D0(dword_7BB1E8);
    if (CONTROLS.layout != 0 || count <= 0)
        sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
}

void sub_2F4DA0(Menu *menu)
{
    int missing[NUM_BUTTONS];

    if (CONTROLS.layout == 0)
        sub_2E8840(CURRENT.unk1DC);
    if (dword_79094C <= 100) {
        if (CONTROLS.layout == 0 && sub_2E7940(missing) > 0)
            sub_79B70(dword_761BBC[dword_7BA9E0], off_5248C8);
        else
            sub_79C00(dword_761BBC[dword_7BA9E0]);
    } else {
        if (CONTROLS.layout == 0 && sub_2E7940(missing) > 0)
            sub_79B70(sub_2CF4F0(), off_5248C8);
        else
            sub_79C00(sub_2CF4F0());
    }
}

/* the controls screen, narrower for two players and more */
void sub_2F4E80(Menu *menu)
{
    int i;

    if (dword_79094C <= 100 && sub_1CDAE0() > 1) {
        int player = menu->player;

        if (dword_79094C <= 100 && sub_1CDAE0() > 2 && (sub_1CDAE0() == 4 || player == 1 || player == 2))
            sub_75B70(0x39000, sub_3D7B0(6052), 72.0f, 0, sub_2F4DA0);
        else
            sub_75B70(0x39000, sub_3D7B0(6052), 40.0f, 0, sub_2F4DA0);
        sub_71B10(1, 0.0f, 1, 1);
        sub_79D60(0, 0, 0x6200, 0.0f, 0, 0);
        sub_7D480(0x32200, 0.0f);
        for (i = 0; i < 7; i++)
            menuAddOption((int)sub_3D7B0(dword_4DD4C0[i]));
        sub_71CF0(sub_71630(), sub_2E8B70);
        sub_75430(sub_71630(), CONTROLS.layout);
        if (CONTROLS.layout == 0)
            sub_79D60(sub_3D7B0(6073), 1, 0x32100, 0.0f, sub_2E99E0, 0);
        else
            sub_79D60(sub_3D7B0(6073), 1, 0x32100, 0.0f, sub_2E8C80, 0);
        sub_2E8D60(menu);
        sub_77140(menu);
        menu->unk64 = CURRENT.unk1DC->unk64 + 1.0f;
    } else {
        sub_75B70(0x38000, sub_3D7B0(6052), 34.0f, 0, sub_2F4DA0);
        sub_71B10(1, 0.0f, 1, 1);
        sub_79D60(" ", 0, 0x6200, 0.0f, 0, 0);
        sub_7D480(0x30200, 0.0f);
        for (i = 0; i < 7; i++)
            menuAddOption((int)sub_3D7B0(dword_4DD4C0[i]));
        sub_71CF0(sub_71630(), sub_2E8B70);
        sub_75430(sub_71630(), CONTROLS.layout);
        if (CONTROLS.layout == 0)
            sub_79D60(sub_3D7B0(6073), 1, 0x32100, 0.0f, sub_2E99E0, 0);
        else
            sub_79D60(sub_3D7B0(6073), 1, 0x32100, 0.0f, sub_2E8C80, 0);
        menu->unk60 = 24.0f - menu->width * 0.5f;
        menu->unk64 = 8.0f;
    }
}

void sub_2F5130(Menu *menu)
{
    sub_75B70(0, 0, 80.0f, 0, 0);
    menu->previous = sub_2F2F50;
    menu->unk68 = 70.0f;
    sub_771D0(dword_7BB1E8);
}

/* the message of sub_2EC850 */
void sub_2F58A0(Menu *menu)
{
    dword_524AA0 = dword_4E8CEC * 10;
    menu->previous = sub_2F2F50;
    menu->next = sub_2F2FA0;
    sub_75B70(0, 0, 80.0f, 0, 0);
    menu->unk68 = 65.0f;
    sub_771D0(dword_7BB1E8);
    menu->unk210 = 2.5f;
    dword_762A24 = 0;
}

void sub_2F5A90(Menu *menu)
{
    Rect rect = { 0.0f, 0.0f, 0.0f, 0.0f };
    float height = sub_2EC940(menu, 0, &rect, 0);

    menu->previous = sub_2F2F50;
    menu->next = sub_2F2FA0;
    sub_75B70(12, 0, 80.0f, 0, 0);
    sub_78050(50.0f, 0);
    sub_793E0(0, dword_7BA030 * height, sub_2ED190);
    sub_781A0();
    sub_771D0(dword_7BB1E8);
}

/* the first page of the menu: what may be done with the game */
void sub_2F5170(Menu *menu)
{
    Rect rect = { 0.0f, 0.0f, 62.0f, 0.0f };
    float height;

    sub_75B70(0x28000, 0, 62.0f, 0, 0);
    menu->next = sub_2F2FA0;
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x32200);
    height = sub_2EB310(menu, &rect, 0);
    sub_793E0(0, (height - dword_7BA184) * dword_7BA030, sub_2EB9C0);
    sub_78540();
    if (netIsActive() && sub_352880() && !dword_7B0C7C->controller)
        sub_79D60(sub_3D7B0(6895), -1, 0, 0.0f, sub_2EC2A0, 0);
    if (netIsActive() && netIsHost() && !menu->player && sub_65250())
        sub_79D60(sub_3D7B0(6189), -1, 0, 0.0f, sub_2EC230, 0);
    if (!dword_7BA9E0) {
        int won;

        if (sub_65250() && netIsActive())
            sub_79D60(sub_3D7B0(6046), -1, 0, 0.0f, sub_2EB280, 0);
        won = dword_7DE45C & 0x8000;
        if (won)
            dword_5247C0[sub_2E4990(off_524730)].unk00 = 6058;
        else
            dword_5247C0[sub_2E4990(off_524730)].unk00 = 6057;
        if (byte_7DE455 != 10 && !(g_gameFlags & 0x40) && !(g_gameFlags & 0x8000000)) {
            if (sub_65250() && netIsHost()) {
                if (!netIsActive()) {
                    sub_79D60(sub_3D7B0(6046), -1, 0, 0.0f, sub_2EB0C0, 0);
                    sub_79D60((g_gameFlags & 0x4000000) ? sub_3D7B0(6060) : sub_3D7B0(6044), -1, 0, 0.0f, sub_2EAF60, 0);
                } else {
                    sub_79D60(sub_3D7B0(6061), -1, 0, 0.0f, sub_2EC060, 0);
                }
            } else if (sub_65250()) {
                if (netIsActive())
                    sub_79D60(sub_3D7B0(6061), -1, 0, 0.0f, sub_2EC060, 0);
                else
                    sub_79D60(sub_3D7B0(6059), -1, 0, 0.0f, sub_2EAF60, 0);
            }
        } else if (won) {
            if (byte_7DE455 == 10 && !(g_gameFlags & 0x40) && dword_79094C != 100)
                sub_79D60(sub_3D7B0(6045), -1, 0, 0.0f, sub_2EB0A0, 0);
            else
                sub_79D60((g_gameFlags & 0x4000000) ? sub_3D7B0(6060) : sub_3D7B0(6045), -1, 0, 0.0f, sub_2EAF60, 0);
            sub_79D60(sub_3D7B0(6047), -1, 0, 0.0f, sub_2EB0C0, 0);
            if (sub_25EE60(0))
                sub_79D60(sub_3D7B0(6049), -1, 0, 0.0f, sub_2EB290, 0);
        } else {
            if (byte_7DE455 == 10 && sub_25EE60(dword_7B0C7C->num))
                sub_79D60(sub_3D7B0(6049), -1, 0, 0.0f, sub_2EB290, 0);
            sub_79D60(sub_3D7B0(6050), -1, 0, 0.0f, sub_2EB0C0, 0);
            sub_79D60(sub_3D7B0(6059), -1, 0, 0.0f, sub_2EAF60, 0);
        }
    }
    sub_771D0(dword_7BB1E8);
}

/* the menu of a player who has stopped the game */
void sub_2F5520(Menu *menu)
{
    int narrow = sub_2E7EB0(menu->player);
    int split = dword_79094C <= 100 && sub_1CDAE0() > 1;
    int flags = split ? 0 : 0x200;

    if (narrow)
        sub_75B70(0x28000, 0, 80.0f, 0, 0);
    else
        sub_75B70(0x28000, 0, 62.0f, 0, 0);
    menu->next = sub_2F2FA0;
    sub_71B10(1, 2.5f, 1, 1);
    sub_71C50(flags | 0x32000);
    sub_79D60(sub_3D7B0(6045), -1, 0, 0.0f, sub_2EBB80, 0);
    sub_79D60(sub_3D7B0(6052), -1, 0, 0.0f, sub_2EC1A0, 0);
    if (narrow)
        sub_79D60(sub_3D7B0(6192), -1, dword_7894FC > 0, 0.0f, sub_2EC1F0, 0);
    else
        sub_79D60(sub_3D7B0(6191), -1, dword_7894FC > 0, 0.0f, sub_2EC1F0, 0);
    if (netIsActive() && sub_352880()) {
        if (!menu->player)
            sub_79D60(0, -1, 0, 7.0f, sub_2EC2A0, sub_1A0D80);
    } else if (onlineIsLive()) {
        sub_79D60(sub_3D7B0(6896), -1, 0, 0.0f, sub_2EC2A0, 0);
    }
    if (!netIsActive()) {
        if (byte_7DE455 == 10)
            sub_79D60(sub_3D7B0(6056), -1, 0, 0.0f, sub_2EBC30, 0);
        else
            sub_79D60(sub_3D7B0(6053), -1, 0, 0.0f, sub_2EBC30, 0);
        sub_71C70(sub_71630(), dword_789640 > 0);
        if (byte_7DE455 == 10 && sub_25EE60(dword_7BA9E0)) {
            sub_79D60(sub_3D7B0(6055), -1, 0, 0.0f, sub_2EBD50, 0);
            sub_71C70(sub_71630(), dword_789640 > 0);
        }
    }
    if (!(g_gameFlags & 0x10000000)) {
        if (netIsActive() && !menu->player)
            sub_79D60(sub_3D7B0(6061), -1, 0, 0.0f, sub_2EC060, 0);
        if (!netIsActive()) {
            sub_79D60((g_gameFlags & 0x4000000) ? sub_3D7B0(6060) : sub_3D7B0(6059), -1, 0, 0.0f, sub_2EC0F0, 0);
            sub_71C70(sub_71630(), dword_789640 > 0);
        }
    }
    if (dword_79094C <= 100)
        placeMenu(menu);
    else
        sub_771D0(dword_7BB1E8);
    dword_761C48[menu->player]->arrows.flags = 1;
}

/* the page with the table of the players */
void sub_2F5920(Menu *menu)
{
    Rect rect = { 0.0f, 0.0f, 0.0f, 0.0f };
    float height = sub_2E72E0(menu, 0, &rect, 0, 0);
    int split = dword_79094C <= 100 && sub_1CDAE0() > 1;
    int narrow = sub_2E7EB0(menu->player);

    menu->previous = sub_2F2F50;
    menu->next = sub_2F2FA0;
    sub_75B70(12, 0, narrow ? 82.0f : 70.0f, 0, 0);
    sub_78050(split ? 50.0f : 60.0f, 0);
    sub_793E0(0, height, sub_2EC900);
    sub_781A0();
    sub_2E45A0(menu);
    sub_77140(menu);
    if (sub_1CDAE0() == 3) {
        if (menu->player == 2)
            menu->unk60 -= 1.0f;
    } else if (sub_1CDAE0() == 4) {
        if (menu->player == 1 || menu->player == 3)
            menu->unk60 -= 1.0f;
    }
}

void sub_2F5E10(Menu *menu, MenuItem *item, Rect *rect)
{
    if (sub_746C0() != 3 && sub_746C0() != 4 && sub_746C0() != 6)
        sub_2F5B30(menu, item, rect, 1);
}

void sub_2F5E50(Menu *menu)
{
    sub_2F2C60();
}

/* the page with the tasks, or with the challenge */
void sub_2F5E60(Menu *menu)
{
    Rect rect;
    int ask, player;
    float height;

    rect.x0 = 0.0f;
    rect.y0 = 0.0f;
    rect.y1 = 0.0f;
    ask = sub_2E48D0();
    player = menu->player;
    menu->previous = sub_2F2F50;
    menu->next = sub_2F2FA0;
    height = sub_2E7EB0(player) ? 90.0f : 80.0f;
    if (ask)
        sub_75B70(0x20C, 0, height, sub_2ED790, sub_2F5E50);
    else
        sub_75B70(0xC, 0, height, 0, 0);
    rect.x1 = (80.0f - menu->style->unk0C[0] - menu->style->unk0C[2]) * dword_7BA038;
    if (!(g_gameFlags & 0x40) && !(g_gameFlags & 0x8000000))
        height = sub_2F5B30(menu, 0, &rect, 0);
    else
        height = sub_2ED1B0(menu, &rect, 0);
    sub_78050(50.0f, 0);
    if (!(g_gameFlags & 0x40) && !(g_gameFlags & 0x8000000))
        sub_793E0(0, dword_7BA030 * height, sub_2F5E10);
    else
        sub_793E0(0, dword_7BA030 * height, sub_2ED710);
    sub_781A0();
    placeMenu(menu);
    if (ask) {
        sub_74A00(0, sub_3D7B0(2909), 0, 0);
        sub_74A00(1, sub_3D7B0(6695), 0, 0);
        menu->unk210 = 2.5f;
    } else {
        menu->unk210 = 1.2f;
    }
}

/* the tasks of the level, those that must be done and the others */
float sub_2F5B30(Menu *menu, MenuItem *item, Rect *rect, int draw)
{
    int left = (int)rect->x0;
    int right = (int)rect->x1;
    int y = (int)rect->y0;
    int shown = 0;
    int type, i;
    int colour, shadow;

    if (item)
        sub_75F60(menu, item, &colour, &shadow);
    for (type = 0; type <= 1; type++) {
        if (sub_227A70(type, dword_6D6154) > 0) {
            shown++;
            textSetFont(sub_1CDAE0() <= 2 ? 9 : 3);
            if (draw)
                sub_41DC0((float)left, (float)y, sub_227FB0(type), colour);
            y = (int)(flt_7E7264 * 1.25f + (float)y);
            for (i = 0; i < sub_227A70(type, dword_6D6154); i++) {
                Objective *objective = sub_227AD0(i, type, dword_6D6154);
                float height;

                textSetFont(sub_1CDAE0() <= 2 ? 3 : 18);
                height = sub_2F45F0(objective, menu, left, y, right, (int)((float)y + flt_7E7264), (int)(menu->alpha * 127.0f), draw);
                textSetFont(sub_1CDAE0() <= 2 ? 3 : 18);
                y = (int)(flt_7E7264 * 0.5f + (float)y + height);
            }
            y = (int)((float)y + flt_7E7264);
        }
    }
    if (!shown) {
        char *none = sub_3D7B0(6040);

        textSetFont(sub_1CDAE0() <= 2 ? 9 : 3);
        if (draw)
            sub_41DC0((float)left, (float)y, sub_227FB0(0), colour);
        y = (int)(flt_7E7264 * 1.25f + (float)y);
        textSetFont(sub_1CDAE0() <= 2 ? 3 : 18);
        if (draw)
            sub_41DC0((float)right - textWidth(none), (float)y, none, colour);
        y = (int)((float)y + flt_7E7264);
    }
    return (float)y - rect->y0;
}

/* what the challenge or the goal is */
void sub_2F6070(Menu *menu)
{
    sub_75B70(12, 0, 80.0f, 0, 0);
    menu->previous = sub_2F2F50;
    menu->next = sub_2F2FA0;
    sub_71B10(1, 0.0f, 1, 1);
    sub_71C50(0x20204);
    sub_78050(70.0f, 0);
    if (!(g_gameFlags & 0x40) && !(g_gameFlags & 0x8000000)) {
        sub_79D60(sub_2272A0(), -1, 0x980, 0.0f, 0, 0);
    } else {
        ModeDef *mode = gameModeGetCurrentDef();

        sub_79D60(sub_3D7B0(mode->nameId), -1, 0, 0.0f, 0, 0);
        sub_79D60(sub_3D7B0(mode->unk02), -1, 0x880, 0.0f, 0, 0);
    }
    sub_781A0();
    sub_771D0(dword_7BB1E8);
}

/* a client that has to wait for the host */
static __inline int mustWait(void)
{
    return netIsActive() && !(g_players[sub_356800(0)].flags & 0x40000) && (dword_761C48[0]->flags & 4);
}

void sub_2F6160(Menu *menu)
{
    Rect  rect = { 0.0f, 0.0f, 20.0f, 20.0f };
    float width;
    float height = sub_2F2200(&rect, menu->alpha, &width, 0);

    sub_75B70(0x820C, 0, width, 0, sub_2ED790);
    menu->previous = sub_2F2F50;
    menu->next = sub_2F2FA0;
    sub_795B0(1.0f);
    sub_793E0(0, height, sub_2F26C0);
    sub_2F26F0();
    sub_771D0(dword_7BB1E8);
    menu->unk210 = 2.5f;
}

void sub_2F6220(Menu *menu)
{
    if (mustWait())
        sub_75B70(0x20C, 0, 50.0f, 0, 0);
    else
        sub_75B70(0x820C, 0, 50.0f, 0, sub_2ED790);
    menu->previous = sub_2F2F50;
    menu->next = sub_2F2FA0;
    sub_795B0(2.0f);
    sub_2F26F0();
    sub_771D0(dword_7BB1E8);
    if (mustWait())
        sub_74A00(0, sub_3D7B0(6694), 0, 0);
    menu->unk210 = 2.5f;
}

/* a line of the results: its name; the value follows */
#define RESULT_LINE(id) \
    sub_40A40(sub_3D7B0(id), width, 0, 1); \
    sub_41E30(rect->x0, (float)y, sub_3D7B0(id), title, titleShadow); \
    textSetScale(1.0f, 1.0f, 1.0f)

/* room for one more in the line? */
static __inline int fits(char *text)
{
    return strlen(byte_7625F8) + strlen(text) < sizeof(byte_7625F8);
}

/* which of the four screens it is */
static __inline int cornerOf(Menu *menu)
{
    int i;

    for (i = 0; i < 4; i++)
        if (menu->def == &off_524BA0[i])
            return i;
    return 0;
}

/* the end of a game for one player: his place, what he has won, and the numbers. */
void sub_2F6320(Menu *menu, MenuItem *item, Rect *rect)
{
    int   shown = 0;
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    unsigned int shadow = (unsigned int)(menu->alpha * 80.0f) & 0xFF;
    int   small = sub_1CDAE0() > 2;
    int   divided = sub_1CDAE0() > 1;
    int   teams = sub_2EF160() != 0;
    int   kind = 0;
    int   mostWon = 0, mostLost = 0;
    int   y = (int)((float)(divided ? 0 : 5) + rect->y0);
    int   won = -1, lost = -1;
    float middle = (rect->x1 + rect->x0) * 0.5f;
    unsigned int title, titleShadow, front, back;
    int   local, player, height, i, weapon;
    PlayerResult *result;
    float share, width;

    local = cornerOf(menu);
    player = sub_356800(local);
    result = sub_63EA0(player);
    title = colourScaleAlpha(0x7F7F7F7F, menu->alpha);
    titleShadow = colourScaleAlpha(0x05235A50, menu->alpha);
    byte_7625F8[0] = 0;
    if (g_gameFlags & 0x8000000) {
        y = (int)(sub_2EB310(menu, rect, 1) + (float)y);
        y = (int)((float)y - 3.0f);
        textSetFont(3);
        height = (int)flt_7E7264;
    } else {
        if ((byte_7DE455 == 9 && byte_7DE456 == 4) || byte_7DE456 == 15) {
            if (result->place == 1)
                strcpy(byte_7625F8, sub_3D7B0(7202));
            else
                strcpy(byte_7625F8, sub_3D7B0(7203));
        } else if (byte_7DE456 == 16) {
            if (dword_7DE460 > 0) {
                if (result->team == 1)
                    strcpy(byte_7625F8, sub_3D7B0(7202));
                else
                    strcpy(byte_7625F8, sub_3D7B0(7203));
            } else {
                if (result->team == 1)
                    strcpy(byte_7625F8, sub_3D7B0(7203));
                else
                    strcpy(byte_7625F8, sub_3D7B0(7202));
            }
        } else if (sub_2EF160()) {
            sub_65810(byte_7625F8, result->place, player, result->team, 1);
        } else {
            sub_65810(byte_7625F8, result->place, player, -1, 1);
        }
        if (small)
            textSetFont(9);
        else
            textSetFont(12);
        sub_41E30(middle - textWidth(byte_7625F8) * 0.5f, (float)y, byte_7625F8, colour, shadow);
        y = (int)((float)y + flt_7E7264 + 2.0f);
        byte_7625F8[0] = 0;
        if (small)
            textSetFont(1);
        else if (divided)
            textSetFont(2);
        else
            textSetFont(3);
        height = (int)flt_7E7264;
        if (sub_238D50(player) > 0) {
            for (i = 0; i < 3; i++) {
                if (sub_238D20(player, i)) {
                    if (shown > 0)
                        strcat(byte_7625F8, "      ");
                    if (!fits((char *)sub_238D20(player, i)))
                        break;
                    strcat(byte_7625F8, (char *)sub_238D20(player, i));
                    shown++;
                }
            }
        } else if (!(g_gameFlags & 0x4000000)) {
            strcpy(byte_7625F8, sub_3D7B0(6172));
            strcat(byte_7625F8, "      ");
        }
        y++;
        sub_2D8100(rect->x0, (float)y, middle, 0.0f, menu->alpha * 0.5f, 0);
        sub_2D8100(middle, (float)y, rect->x1, menu->alpha * 0.5f, 0.0f, 0);
        dword_761BCC[local]++;
        if ((float)dword_761BCC[local] > textWidth(byte_7625F8) + (rect->x1 - rect->x0))
            dword_761BCC[local] = 0;
        sub_41E30(rect->x1 - (float)dword_761BCC[local], (float)y, byte_7625F8, colour, shadow);
        y += height + 1;
    }
    sub_2D8100(rect->x0, (float)y, middle, 0.0f, menu->alpha * 0.5f, 0);
    sub_2D8100(middle, (float)y, rect->x1, menu->alpha * 0.5f, 0.0f, 0);
    y = (int)((float)y + 3.0f);
    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        int other = dword_7DE4C0[i];

        if (other >= 0 && other != player) {
            PlayerResult *theirs = sub_63EA0(other);

            if (theirs) {
                if (theirs->kills[player] > mostLost) {
                    lost = other;
                    mostLost = theirs->kills[player];
                }
                if (result->kills[other] > mostWon) {
                    won = other;
                    mostWon = result->kills[other];
                }
            }
        }
    }
    share = statGet(10, player) * 100.0f;
    width = (rect->x1 - rect->x0) * 0.48f;
    if (!(g_gameFlags & 0x8000000)) {
        if (byte_7DE456 == 16) {
            int ticks;

            if (dword_7DE460 > 0)
                ticks = dword_78CECC[sub_232150()->objective].unk34;
            else
                ticks = dword_6F11B8 - dword_4E8CEC * 3;
            sub_64FC0(byte_7625F8, ticks);
            RESULT_LINE(6204);
        } else {
            sub_2E7080(result->unk00, result->place, result->time, result->lives, byte_7625F8, kind);
            if (byte_7DE455 == 1) {
                RESULT_LINE(5709);
            } else {
                RESULT_LINE(2533);
            }
        }
        sub_41E30(rect->x1 - (textWidth(byte_7625F8) + dword_7BA038 * 0.5f), (float)y, byte_7625F8, colour, shadow);
        y += height;
    }
    if (teams && won >= 0) {
        sub_2E4CF0(sub_63EA0(won)->team - 1, &front, &back, menu->alpha);
    } else {
        front = colour;
        back = shadow;
    }
    RESULT_LINE(1828);
    if (won > -1)
        sprintf(byte_7625F8, "%s", sub_63EA0(won)->name24);
    else
        sprintf(byte_7625F8, "%s", sub_3D7B0(3103));
    sub_40A40(byte_7625F8, width, 0, 1);
    sub_41E30(rect->x1 - (textWidth(byte_7625F8) + dword_7BA038 * 0.5f), (float)y, byte_7625F8, front, back);
    textSetScale(1.0f, 1.0f, 1.0f);
    y += height;
    if (teams && lost >= 0) {
        sub_2E4CF0(sub_63EA0(lost)->team - 1, &front, &back, menu->alpha);
    } else {
        front = colour;
        back = shadow;
    }
    RESULT_LINE(1829);
    if (lost > -1)
        sprintf(byte_7625F8, "%s", sub_63EA0(lost)->name24);
    else
        sprintf(byte_7625F8, "%s", sub_3D7B0(3103));
    sub_40A40(byte_7625F8, width, 0, 1);
    sub_41E30(rect->x1 - (textWidth(byte_7625F8) + dword_7BA038 * 0.5f), (float)y, byte_7625F8, front, back);
    textSetScale(1.0f, 1.0f, 1.0f);
    y += height;
    RESULT_LINE(1747);
    sprintf(byte_7625F8, "%.1f%%", share);
    sub_41E30(rect->x1 - (textWidth(byte_7625F8)), (float)y, byte_7625F8, colour, shadow);
    y += height;
    RESULT_LINE(1831);
    weapon = (int)statGet(45, player);
    if (weapon) {
        if (weapon == 70) {
            sub_40A40(sub_3D7B0(5921), width, 0, 1);
            sub_41E30(rect->x1 - textWidth(sub_3D7B0(5921)), (float)y, sub_3D7B0(5921), colour, shadow);
            textSetScale(1.0f, 1.0f, 1.0f);
        } else {
            sub_40A40(sub_3D7B0(dword_4FB190[weapon].name), width, 0, 1);
            sub_41E30(rect->x1 - textWidth(sub_3D7B0(dword_4FB190[weapon].name)), (float)y, sub_3D7B0(dword_4FB190[weapon].name), colour, shadow);
            textSetScale(1.0f, 1.0f, 1.0f);
        }
    } else {
        sub_40A40(sub_3D7B0(6166), width, 0, 1);
        sub_41E30(rect->x1 - textWidth(sub_3D7B0(6166)), (float)y, sub_3D7B0(6166), colour, shadow);
        textSetScale(1.0f, 1.0f, 1.0f);
    }
}

/* the pictures of the characters in a row, the own one larger and brighter */
void sub_2F70D0(Menu *menu, MenuItem *item, Rect *rect)
{
    int   own = sub_356800(cornerOf(menu));
    int   count = sub_2F29D0();
    float width = (rect->x1 - rect->x0) / (float)count;
    float height = width * 1.2f;
    float x = rect->x0;
    float gapX, gapY, top, bottom;
    int   i;

    if (count < 6) {
        float room = rect->x1 - x;
        float part = room * 0.14285715f;

        width = part;
        height = width * 1.2f;
        x = (room - (float)count * part) * 0.5f + rect->x0;
    }
    gapX = width * 0.06f;
    gapY = gapX * 2.0f;
    top = (rect->y1 + rect->y0 - height) * 0.5f;
    bottom = top + height;
    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        int player = dword_7DE4C0[i];

        if (player >= 0) {
            PlayerResult *result;
            int picture;

            if (byte_7DE456 == 19 && g_chrs[player].index >= g_numPlayers && sub_D6C90(g_chrs[player].type48))
                continue;
            result = sub_63EA0(player);
            picture = sub_2BE690(result->type48, result->unk66);
            if (picture > -1) {
                int texture = texGetId(picture);

                sub_1ED50(texture);
                if (result->unk00 == own)
                    sub_1F090((int)(x - gapX), (int)(top - gapY), (int)(gapX + x + width), (int)(bottom + gapY), 0, 0,
                              g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4,
                              ((int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00);
                else
                    sub_1F090((int)(gapX + x), (int)(top + gapY), (int)(x + width - gapX), (int)(bottom - gapY), 0, 0,
                              g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4,
                              ((int)(menu->alpha * 127.0f) & 0xFF) | 0x40404000);
            }
            x += width;
        }
    }
}

void sub_2F7380(Menu *menu)
{
    if (sub_2E4740())
        sub_79B70(dword_761BBC[0], off_524740);
    else
        sub_2F2C60();
}

/* the page with the results */
void sub_2F73B0(Menu *menu)
{
    Rect  rect = { 0.0f, 0.0f, 0.0f, 0.0f };
    float height = sub_2F0C40(menu, 0, &rect, 0);
    float room = sub_2F0BA0();
    int   flags = 0;

    if (height > room) {
        if (sub_2EF160()) {
            height = (height - room) * 0.71f + room;
            flags = 0x40000000;
        } else {
            height = room;
        }
    }
    menu->previous = sub_2F2F50;
    menu->next = sub_2F2FA0;
    sub_75B70(flags | 0x2020C, 0, 92.0f, sub_2F2A70, sub_2F7380);
    sub_793E0(0, dword_7BA030 * height, sub_2F2A50);
    placeMenu(menu);
    sub_74A00(0, sub_3D7B0(2909), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    if (menu->unk64 < 5.0f)
        menu->unk64 = 5.0f;
    menu->unk210 = 2.5f;
}

void sub_2F7570(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, sub_2F2B70, 0);
    menu->previous = sub_2F2F50;
    menu->next = sub_2F2FA0;
    sub_71B10(1, 2.5f, 1, 1);
    sub_793E0(0, 38.0f, sub_2F6320);
    sub_793E0(0, 14.0f, sub_2F70D0);
    sub_771D0(dword_7BB1E8);
    menu->unk210 = 2.5f;
    sub_74A00(0, sub_3D7B0(2909), 0, 0);
}

/* the results of one player in a corner of the screen */
static void sub_2F7610(Menu *menu, int corner)
{
    int many = sub_1CDAE0() > 2;

    sub_75B70(0x40000200, 0, 46.0f, sub_2F2B70, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_793E0(0, many ? 27.0f : 38.0f, sub_2F6320);
    sub_793E0(0, many ? 8.0f : 14.0f, sub_2F70D0);
    sub_2F0520(menu, sub_1CDAE0(), corner);
    menu->unk210 = 2.5f;
}

void sub_2F76D0(Menu *menu) { sub_2F7610(menu, 0); }

void sub_2F76E0(Menu *menu) { sub_2F7610(menu, 1); }

void sub_2F7700(Menu *menu) { sub_2F7610(menu, 2); }

void sub_2F7720(Menu *menu) { sub_2F7610(menu, 3); }

void sub_2F7740(Menu *menu)
{
    if (menu->children->buttons & 0x80000)
        sub_79B70(dword_761BBC[0], sub_2F2E10(menu->def));
}
