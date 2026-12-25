#include <string.h>
#include "front.h"
#include "menu.h"
#include "net.h"
#include "game.h"
#include "system.h"
#include "maths.h"
#include "text.h"
#include "draw.h"
#include "storage.h"
#include "uicalls.h"
#include "menucalls.h"
#include "netcalls.h"
#include "frontvars.h"

void sub_37300(Menu *menu);
void sub_373E0(void);

extern unsigned int dword_756E58;
extern int   dword_756E5C, dword_7509F0, dword_7509F4, dword_74FE34, dword_750A08;
extern int dword_756E7C;
extern int dword_756E64[4], dword_756E50;
extern int   dword_756E74;
extern int dword_756EA0;
extern MenuDef off_4E8E58[1];

static float dword_752334, dword_750B10;        /* the stick at the last tick */
extern int   dword_756E48;                      /* there was a pass code at the last tick (guess) */
extern int   dword_756E80[4];                   /* buttons of the pass code pressed so far, by player */
extern char  dword_756E90[4][4];                /* and which */

MenuOption *menuFindOption(MenuItem *item, int value);
int   sub_373F0(char *code, int player);
char *sub_31C20(void);
void  saveCloseAll(void);
void  sub_35E710(void);
void  sub_37330(int player, int name);
int   sub_35E950(void);
void  sub_34E20(int);
void  sub_34DB0(void *);
int   sub_34F10(void);
int   sub_34E80(void);

void  sub_2FAD0(int, int);
void  sub_2F9E0(int);
void  sub_2EFCD0(int player);
int   sub_37400(int player);
void  sub_34BF0(NetSettings *);
int   sub_34CC0(void);

int   sub_2B8F0(void);
int   sub_2F9D0(void);
char *sub_2FAA0(int i);
int   sub_2FAC0(int i);
void sub_372A0(void);

/* the choices of the page, as they were and as they are now (guess) */
extern int dword_752380, dword_7509EC, dword_750B08;
extern int dword_74FE20, dword_750B04, dword_752314;

void sub_1957C0(void)
{
    dword_756E58 = 0;
}

void sub_1957D0(Menu *menu)
{
    dword_756E58 = (dword_756E58 & ~0xF) | menu->column;
}

void sub_1957F0(Menu *menu)
{
    sub_770E0(menu, dword_756E58 & 0xF);
}

void sub_195A40(Menu *menu)
{
    MenuItem *item = menuFindItem(menu, 555);
    int profile = sub_74830();

    if (item->unkCC == 1)
        sub_3AAF0(profile, 0);
    else if (item->unkCC == 0)
        sub_3AAF0(profile, 1);
    item = menuFindItem(menu, 556);
    sub_2FAD0(profile, item->unkCC - 1);
    item = menuFindItem(menu, 557);
    sub_2F9E0(item->unkCC);
    if (dword_79094C == 101) {
        dword_756E5C = 0;
        frontGoto(menu, 57);
    } else
        sub_2EFCD0(menu->player);
}

void sub_195AF0(Menu *menu)
{
    dword_756E5C = 0;
    sub_79C00(dword_7613E4);
    sub_79C00(dword_7613E4);
}

/* go on; the choices are kept, and nothing is asked when none of them changed */
void sub_195B20(Menu *menu)
{
    if (dword_79094C == 101) {
        dword_752380 = dword_7509F4;
        dword_7509EC = dword_74FE34;
        dword_750B08 = dword_750A08;
        if (dword_74FE20 == dword_7509F4 && dword_750B04 == dword_74FE34 && dword_752314 == dword_750A08) {
            dword_756E5C = 0;
            sub_79C00(dword_7613E4);
        } else
            frontGoto(menu, 214);
    } else
        sub_2EFCD0(menu->player);
}

void sub_195C60(Menu *menu)
{
    dword_756E5C = 2;
    sub_7A7A0(menu);
}

/* the line for a pass code can be chosen only when there is one (guess) */
void sub_195BA0(Menu *menu)
{
    MenuItem *item = menuFindItem(menu, 557);
    MenuOption *option = menuFindOption(item, 0);
    int has = sub_2FB00(menu->player);

    sub_71CD0(option, has == 0);
    if (!has) {
        menuFindItem(menu, 557);
        sub_74AB0(menu, 557, 1);
    }
    if (!dword_756E48 && has) {
        menuFindItem(menu, 557);
        sub_74AB0(menu, 557, 0);
    }
    item = menu->list;
    dword_756E48 = has;
    if (item && item->id != 57 && item->id != 58)
        sub_74910(menu, 0, 1);
    else
        sub_74910(menu, 0, 0);
}

void sub_195C70(Menu *menu, MenuItem *item)
{
    dword_7509F4 = item->unkCC;
}

void sub_195C90(Menu *menu, MenuItem *item)
{
    dword_74FE34 = item->unkCC;
}

void sub_195CB0(Menu *menu, MenuItem *item)
{
    dword_750A08 = item->unkCC;
}

/* page with three choices (555 to 557) and two ways to go on */
void sub_195CD0(Menu *menu)
{
    int i, profile;

    sub_79D60(sub_3D7B0(6896), 51, 0x31006, 0, 0, 0);
    sub_7D480(0, 0);
    sub_78540();
    sub_79D60(sub_3D7B0(6723), 556, 0x25000, 0, 0, 0);
    sub_7D480(0, 0);
    for (i = 0; i < sub_2B8F0(); i++)
        menuAddOptionValue(sub_2FAA0(i), i + 1);
    sub_71CF0(sub_71630(), sub_195C70);
    sub_79D60(sub_3D7B0(6724), 555, 0x25000, 0, 0, 0);
    sub_7D480(0, 0);
    menuAddOptionValue((int)sub_3D7B0(6820), 0);
    menuAddOptionValue((int)sub_3D7B0(6789), 1);
    sub_71CF0(sub_71630(), sub_195C90);
    sub_79D60(sub_3D7B0(6725), 557, 0x25000, 0, 0, 0);
    sub_7D480(0, 0);
    menuAddOptionValue((int)sub_3D7B0(6726), 0);
    menuAddOptionValue((int)sub_3D7B0(6728), 1);
    sub_71CF0(sub_71630(), sub_195CB0);
    sub_78540();
    sub_79D60(sub_3D7B0(6729), 57, 0x31000, 0, sub_195A40, 0);
    sub_7D480(0, 0);
    sub_79D60(sub_3D7B0(6923), 58, 0x31000, 0, sub_195B20, 0);
    sub_7D480(0, 0);
    profile = sub_74830();
    if (sub_38D00(profile))
        sub_74AB0(menu, 555, 0);
    else
        sub_74AB0(menu, 555, 1);
    sub_74AB0(menu, 556, sub_2FAC0(profile) + 1);
    sub_74AB0(menu, 557, sub_2F9D0());
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    if (dword_756E5C == 2) {
        sub_74AB0(menu, 556, dword_752380);
        sub_74AB0(menu, 555, dword_7509EC);
        sub_74AB0(menu, 557, dword_750B08);
        dword_7509F4 = dword_752380;
        dword_74FE34 = dword_7509EC;
        dword_750A08 = dword_750B08;
        dword_756E5C = 1;
    } else if (dword_756E5C == 0) {
        sub_195BA0(menu);
        dword_7509F4 = menuGetSelectedValue(menu, 556);
        dword_74FE34 = menuGetSelectedValue(menu, 555);
        dword_750A08 = menuGetSelectedValue(menu, 557);
        dword_74FE20 = dword_7509F4;
        dword_750B04 = dword_74FE34;
        dword_752314 = dword_750A08;
        dword_756E5C = 1;
    }
}

void sub_196000(Menu *menu)
{

    char *text = sub_373A0(sub_74830());
    sub_79D60(text, -1, 0x31006, 0, 0, 0);
    dword_756E5C = 0;
}

void sub_196030(Menu *menu)
{
    saveCloseAll();
    dword_7509F0 = 1;
    sub_35E710();
}

void sub_196050(Menu *menu)
{
    frontGoto(menu, 68);
}

void sub_196060(Menu *menu)
{
    if (sub_37310() == 2)
        frontGoto(menu, 67);
}

void sub_196080(Menu *menu)
{
    memset(dword_756E64, 0, sizeof(dword_756E64));
    memset(byte_750A38, 0, sizeof(byte_750A38));
    memset(dword_750A0C, 0, sizeof(dword_750A0C));
    dword_756E50 = 1;
    dword_756E74 = 0;
    if (dword_7509F0) {
        sub_25860();
        sub_25980();
        dword_7509F0 = 0;
    }
}

void sub_196110(Menu *menu)
{
    if (dword_756E50) {
        dword_756E50 = 0;
        sub_35E900();
    }
    if (sub_35E950()) {
        dword_762CBC = 0;
        if (sub_35E970() == 3)
            frontGoto(menu, 152);
        else
            sub_2C8900();
    }
}

void sub_196160(void)
{
    sub_373E0();
}

void sub_196170(Menu *menu)
{
    dword_756E7C = dword_4E8CEC;
    dword_74FE24 = 0.0f;
}

void sub_196190(Menu *menu) { sub_372A0(); }

void sub_1961A0(void)
{
    sub_196080(0);
    frontGoto(0, 151);
}

extern int dword_756E4C;
int   sub_37370(void);
int   sub_37390(int);

void sub_1961C0(Menu *menu)
{
    float dt = 1.0f / dword_4E8CEC;

    dword_74FE24 += dt * dword_4E794C;
    if (dword_756E7C > 0) {
        dword_756E7C--;
        return;
    }
    if (dword_756E7C == 0) {
        dword_756E4C = sub_37350();
        dword_756E7C = -1;
        return;
    }
    if (dword_756E4C == 0) {
        int status = sub_37370();
        if (status == 2) {
            int next = sub_37390(0);
            if (dword_7509F0) {
                sub_25860();
                sub_25980();
                dword_7509F0 = 0;
            }
            if (next == 75 && dword_774020) {
                frontVars.changed |= 0x10000;
                if (!sub_1922D0(dword_7613E4, off_4E9824, 0) && dword_74FE24 >= 4.0f)
                    frontGoto(menu, next);
            } else if (dword_74FE24 >= 4.0f)
                frontGoto(menu, next);
        } else if (status == -1)
            frontGoto(menu, 202);
    } else if (dword_756E4C == 74) {
        if (!dword_756E74)
            frontGoto(menu, 72);
        else
            frontGoto(menu, 74);
    } else
        frontGoto(menu, dword_756E4C);
}

void sub_196330(Menu *menu)
{
    if (menu->state == 3) {
        sub_37330(menu->player, menu->item);
        frontGoto(menu, 70);
    }
}

void sub_196360(Menu *menu)
{
    if (!menu->list)
        sub_77110(menu, 178);
}

void sub_196450(Menu *menu)
{
    sub_37300(menu);
}

/* the left stick as steps of a direction pad */
void sub_196460(int *x, int *y)
{
    float value = sub_42970(0, 1);

    if (value > 0.5f && dword_752334 < 0.5f)
        *x = 1;
    else if (value < -0.5f && dword_752334 > -0.5f)
        *x = -1;
    else
        *x = 0;
    dword_752334 = value;
    value = sub_42970(0, 2);
    if (value > 0.5f && dword_750B10 < 0.5f)
        *y = 1;
    else if (value < -0.5f && dword_750B10 > -0.5f)
        *y = -1;
    else
        *y = 0;
    dword_750B10 = value;
}

/* enter a pass code of four buttons */
void sub_196570(Menu *menu)
{
    int player = menu->player;

    if (returnOne(player)) {
        int done = 0, back = 0;
        int x, y;

        sub_196460(&x, &y);
        if (padGetButtons(player) || x || y) {
            char button = 0;
            char pressed = 0;

            if (padGetButtons(player) & 0x80)
                done = 1;
            if (padGetButtons(player) & 0x120)
                back = 1;
            if (!done && !back) {
                if (padGetButtons(player) & 0x400) {
                    pressed = 1;
                    button = 9;
                }
                if (padGetButtons(player) & 0x800) {
                    pressed = 1;
                    button = 10;
                }
                if (padGetButtons(player) & 0x10) {
                    pressed = 1;
                    button = 5;
                }
                if (padGetButtons(player) & 0x40) {
                    pressed = 1;
                    button = 6;
                }
                if ((padGetButtons(player) & 1) || x == -1) {
                    pressed = 1;
                    button = 3;
                }
                if ((padGetButtons(player) & 2) || x == 1) {
                    pressed = 1;
                    button = 4;
                }
                if ((padGetButtons(player) & 4) || y == 1) {
                    pressed = 1;
                    button = 1;
                }
                if ((padGetButtons(player) & 8) || y == -1) {
                    pressed = 1;
                    button = 2;
                }
                if (pressed)
                    dword_756E90[player][dword_756E80[player]++] = button;
            }
        }
        if (dword_756E80[player] == 4 || done) {
            if (sub_373F0(dword_756E90[player], player)) {
                dword_756E74 = 1;
                frontGoto(menu, 70);
                *(int *)dword_756E90[player] = 0;
                dword_756E80[player] = 0;
            }
        }
        if (back) {
            *(int *)dword_756E90[player] = 0;
            dword_756E80[player] = 0;
            frontGoto(menu, 74);
        }
    } else
        frontGoto(menu, 73);
}

void sub_196770(Menu *menu)
{
    dword_756E74 = 0;
    memset(dword_756E64, 0, sizeof(dword_756E64));
    sub_35E900();
    frontGoto(0, 76);
}

#define MID_X(r) (((r)->x1 + (r)->x0) * 0.5f)
#define MID_Y(r) (((r)->y1 + (r)->y0) * 0.5f)

/* draws the question for the pass code with one mark for each button pressed */
void sub_1967B0(Menu *menu, MenuItem *item, Rect *rect)
{
    char text[256];

    if (sub_74760(menu)) {
        unsigned int *colours = menu->colours;
        int old = dword_7E7260;
        float alpha = menu->alpha;
        float x = MID_X(rect);
        float middle, y, markX;
        unsigned int colour = colourScaleAlpha(colours[2], alpha);
        unsigned int glow = colourScaleAlpha(colours[3], alpha);
        char *wrapped;
        int width, i;

        sub_3D7F0(text, sub_3D7B0(6708), "s", sub_31C20());
        sub_19D70(1);
        textSetFont(21);
        dword_7E7260 = 1;
        wrapped = textWrap(text, rect->x1 - ((dword_7BA038 * 5.0f) + rect->x0));
        middle = MID_Y(rect);
        y = middle - (textHeight(wrapped) + flt_7E7264);
        sub_41E30(x, y, wrapped, colour, glow);
        dword_7E7260 = 0;
        textSetFont(13);
        width = textWidth("? ");
        markX = x - width * 2;
        y = MID_Y(rect);
        for (i = 0; i < dword_756E80[menu->player]; i++) {
            sub_41E30(markX, y, "? ", colour, glow);
            markX += width;
        }
        dword_7E7260 = old;
    }
}

void sub_196990(Menu *menu)
{
    int i;

    dword_4E8E54 = menu->player;
    if (dword_4E8E54 == -1) {
        if (!sub_37400(-1))
            dword_4E8E54 = menu->player;
        else {
            for (i = 0; i < 4; i++) {
                if (!sub_37400(i)) {
                    dword_4E8E54 = i;
                    break;
                }
            }
        }
    }
    sub_3A680(dword_4E8E54);
    frontGoto(menu, 114);
}

void sub_196A00(Menu *menu)
{
    sub_362690(menu, menu->player);
}

void sub_196A20(Menu *menu)
{
    char buf[136];
    int out;

    if (sub_74760(menu)) {
        MenuItem *list = menu->list;
        if (list) {
            sub_38830(menu->player, buf, &out, list->id);
            if (list->id < 0) {
                sub_35FD50(menu->player);
                sub_35FD40(menu->player);
            }
        }
    }
}

void sub_196A90(Menu *menu)
{
    sub_35FD90(menu);
    frontGoto(dword_7613E4, 148);
}

void sub_196AB0(Menu *menu)
{
    sub_3629B0();
    netSetDriver(&off_541E30);
    dword_756EA0 = 0;
}

void sub_196AD0(Menu *menu)
{
    int status;

    if (!dword_756EA0 && sub_353660()) {
        memset(&dword_79E620, 0, sizeof(dword_79E620));
        dword_79E620.stage = frontVars.setup.stage;
        dword_79E620.rules = frontVars.setup.rules;
        dword_79E620.privateSlots = 0;
        dword_79E620.publicSlots = 16 - dword_5236C4;
        dword_79E620.filledSlots = 0;
        sub_34BF0(&dword_79E620);
        dword_756EA0 = 1;
        return;
    }
    if (dword_756EA0) {
        status = sub_34CC0();
        if (status == 2) {
            frontGoto(menu, 146);
            sub_3569D0("Default name");
        } else if (status == -1)
            frontGoto(menu, 190);
    }
}

void sub_196BA0(Menu *menu)
{
    sub_34E20(48);
}

void sub_196BB0(Menu *menu)
{
    int status = sub_34F10();
    if (status == 2) {
        if (sub_34E80())
            frontGoto(menu, 128);
        else {
            sub_34EA0();
            frontGoto(menu, 131);
        }
    } else if (status == -1)
        sub_35EA20(2);
}

void sub_196C00(void)
{
    if (dword_756E58 & 1)
        sub_79B70(dword_7613E4, off_4E9554);
    else
        sub_79B70(dword_7613E4, off_4E98D4);
}

void sub_196C40(void)
{
    sub_79B70(dword_7613E4, off_4E99E4);
}

void sub_196C60(void)
{
    sub_79B70(dword_7613E4, off_4E9824);
}

void sub_196D80(Menu *menu)
{
    int status = sub_34F10();
    if (status == 2) {
        if (sub_34E80())
            frontGoto(menu, 128);
        else {
            sub_79B70(dword_7613E4, off_4E8E58);
            sub_34EA0();
        }
    } else if (status == -1)
        sub_35EA20(2);
}

void sub_196F50(Menu *menu)
{
    sub_34DB0(&dword_7990C0);
}

void sub_196F60(Menu *menu)
{
    int status = sub_34F10();
    if (status == 2) {
        if (sub_34E80())
            frontGoto(menu, 130);
        else {
            sub_34EA0();
            frontGoto(menu, 131);
        }
    } else if (status == -1)
        sub_35EA20(2);
}
