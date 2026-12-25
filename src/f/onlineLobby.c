#include <math.h>
#include <stdio.h>
#include <string.h>
#include "padbutton.h"
#include "front.h"

#include "net.h"
#include "menu.h"
#include "profile.h"
#include "text.h"
#include "font.h"
#include "game.h"
#include "system.h"
#include "draw.h"
#include "editor.h"
#include "texture.h"
#include "maths.h"
#include "dirBrowser.h"
#include "../h/online.h"
#include "panels.h"
#include "uicalls.h"
#include "menucalls.h"
#include "netcalls.h"
#include "frontvars.h"

extern int dword_756E60;
extern MenuDef off_4E9214[1], off_4E9464[1], off_5245A8[1];
void sub_37570(void);

extern int dword_752338, dword_74FDFC;
extern float dword_756EEC, dword_756EF0;
extern char *dword_797818;
extern int dword_4E8E90, dword_756EC0, dword_756EC4, dword_75233C, dword_756ED4;
static int dword_756EB8;                       /* state of the ranking, sub_19ABE0 */
extern MenuDef off_4E8EA0[1], off_524508[1], off_4E9224[1];
extern char  byte_752320[];
extern Xuid dword_74FA70;

#define MIN(a, b) ((a) > (b) ? (b) : (a))

/* a statistic on the player's screen */
typedef struct StatLine { int stat; StatValue value; int unk08; int loaded; } StatLine;

extern StatRow dword_79E700[];                  /* rows of the ranking shown; a name at the start */
extern StatRow unk_797820[];
extern StatRow unk_7538A0[];                  /* the player's own rows */
extern StatLine dword_4E8EC0[52];
static float dword_756EE4;
extern int   dword_756EDC;                      /* number of tries */
extern float dword_750A34;                      /* 0 to 1, how far a line of the list of friends is open (guess) */
extern int   dword_750918, dword_756E54;
extern char  byte_797D80[];
extern float dword_756ED8;                      /* seconds until the rows are fetched again */
extern float dword_4E8EBC;
extern char  byte_4E8EB0, byte_756EE0, byte_756EE1;
extern int   dword_4E8EB4, dword_4E8EB8, dword_7509F8, dword_7509E8, dword_74FE2C, dword_756EBC;
extern unsigned int dword_756EE8;
extern int   unk_752308[];

void sub_2DB6B0(int entry);
int   sub_36800(int stat);
void  sub_35EFD0(__int64 *xuid);
int   sub_35EAB0(int stat);
void  sub_64F20(char *dst, int time);
int   sub_35F010(OnlineId *id);
void  sub_35F090(int stat);
int   sub_315D60(int group);
void  sub_251F0(char **data, int *size);
void  sub_335B0(SharedMap *upload);
int   sub_32640(int *error, __int64 *id);
void  sub_19DAB0(Menu *);
void  sub_31F40(int, int);
char *sub_375D0(int *status);
void  sub_19D770(Menu *);
void  sub_19D760(Menu *);
char *sub_35FCC0(int points);

/* sine from the table; as a macro its value stays in SSE, from an inline function it is an x87 one */
#define SINE(angle) dword_7A38A0[(int)((angle) * 325.94931f + 0.5f) & 0x7FF]
void  sub_32700(__int64 *, int);
int   sub_32770(int *);
int   sub_38940(int, void *, int *);
void  sub_3B9D0(int, char *name);
int   sub_3B150(int *, Xuid *);
void  sub_3C050(char *, int);
void  sub_3C030(OnlineId *);
void  sub_378F0(int player, __int64 who, int reason, int);
void  sub_3BBD0(Xuid *);
void  sub_3BE70(Xuid *);
void sub_3591D0(void);

void sub_19A0A0(Menu *menu)
{
    dword_4E8E68 = menu->list->id;
    if (menu->list->id >= 0) {
        frontVars.setup.mode = dword_4D1F78[menu->list->id].mode;
        frontVars.setup.rules = menu->list->id;
        dword_7613F0 = 0;
    } else
        dword_7613F0 = 1;
    frontGoto(menu, 48);
}

void sub_19A110(Menu *menu)
{
    dword_7613F0 = 0;
    frontGoto(menu, 49);
}

void sub_19A280(Menu *menu)
{
    frontVars.setup.stage = 48;
    sub_79B70(dword_7613E4, off_5238B0);
}

void sub_19A2A0(Menu *menu)
{
    frontVars.kind = 12;
    dword_7BB1E8->flags |= 0x4000;
    sub_2C9F00(menu, 1, sub_19A0A0);
}

void sub_19A2D0(Menu *menu)
{
    if (sub_35910()) {
        sub_7A7A0(menu);
    } else {
        frontGoto(menu, 62);
    }
}

/* one row of the player's own statistics: place, name and value */
void sub_19A2F0(Menu *menu, MenuItem *item, Rect *rect)
{
    int   row = item->id;
    int   spacing = (int)g_fonts[0].unk1C;
    int   top = (int)rect->y0, bottom = (int)rect->y1, left = (int)rect->x0, right = (int)rect->x1;
    int   colour, glow;
    int   numberEnd, x, end, from, to;
    float limit, height;

    sub_75F60(menu, item, &colour, &glow);
    sub_19D70(1);
    textSetFont(3);
    sub_3FA70(1);
    g_fonts[0].unk1C = 17.0f;
    if (unk_7538A0[row].unk78)
        sprintf(byte_797D80, "%d", unk_7538A0[row].unk78);
    else
        sprintf(byte_797D80, "-");
    x = (int)(dword_7BA038 * 2.0f + (float)left);
    numberEnd = (int)(dword_7BA038 * 10.0f + (float)x);
    dword_7E7260 = 2;
    sub_40AD0(byte_797D80, (float)(numberEnd - x), 0);
    height = (float)(bottom + top);
    sub_41E30((float)numberEnd, (float)(int)((height - flt_7E7264) * 0.5f), byte_797D80, colour, glow);
    textSetScale(1.0f, 1.0f, 1.0f);
    g_fonts[0].unk1C = (float)spacing;
    sub_3FA70(0);
    sub_3FA70(1);
    g_fonts[0].unk1C = 17.0f;
    if (sub_35EAE0(dword_4E8E8C) == 0)
        sprintf(byte_797D80, "%d", unk_7538A0[row].value.i);
    else if (sub_35EAE0(dword_4E8E8C) == 1)
        sprintf(byte_797D80, "%.02f", unk_7538A0[row].value.f);
    else if (sub_35EAE0(dword_4E8E8C) == 2)
        sprintf(byte_797D80, "%.02f%%", unk_7538A0[row].value.f * 100.0f);
    else if (sub_35EAE0(dword_4E8E8C) == 3)
        sub_64F20(byte_797D80, (int)((float)dword_4E8CEC * unk_7538A0[row].value.f));
    else if (sub_35EAE0(dword_4E8E8C) == 4)
        sub_64F20(byte_797D80, unk_7538A0[row].value.i);
    dword_7E7260 = 2;
    end = (int)((float)right - dword_7BA038 * 5.0f);
    limit = dword_7BA038 * 15.0f;
    x = (int)((float)end - MIN(limit, textWidth(byte_797D80)));
    sub_40AD0(byte_797D80, (float)(end - x), 0);
    sub_41E30((float)end, (float)(int)((height - flt_7E7264) * 0.5f), byte_797D80, colour, glow);
    textSetScale(1.0f, 1.0f, 1.0f);
    g_fonts[0].unk1C = (float)spacing;
    sub_3FA70(0);
    from = (int)((float)numberEnd + dword_7BA038 * 2.0f);
    to = (int)((float)x - dword_7BA038 * 2.0f);
    dword_7E7260 = 0;
    sub_40AD0(unk_7538A0[row].name, (float)(to - from), 0);
    sub_41E30((float)from, (float)(int)((height - flt_7E7264) * 0.5f), unk_7538A0[row].name, colour, glow);
    textSetScale(1.0f, 1.0f, 1.0f);
}

void sub_19A840(Menu *menu)
{
    int first = menuGetSelectedValue(menu, 468);
    int second = menuGetSelectedValue(menu, 469);

    dword_752338 = first == 32;
    dword_74FDFC = second == 34;
    sub_79B70(dword_7613E4, off_5245A8);
}

void sub_19A890(Menu *menu)
{
    sub_31F40(dword_752338, dword_74FDFC);
    dword_74FE24 = 4.0f;
}

void sub_19A8C0(Menu *menu)
{
    sub_71BE0(1, 2.0f, 8.0f);
    sub_79D60(dword_797818, 0, 0x484, 0, 0, 0);
    menu->unkA0 = 0.0f;
    menu->unkA4 = 0.0f;
}

void sub_19A9B0(Menu *menu)
{
    int failed = 0;

    dword_797818 = sub_375D0(&failed);
    if (failed)
        frontGoto(menu, 177);
    else if (dword_797818)
        frontGoto(menu, 154);
}

void sub_19AA00(Menu *menu)
{
    sub_37570();
}

void sub_19AA10(Menu *menu)
{
    switch (menu->list->id) {
    case 0:
        sub_2CA880();
        sub_79B70(dword_7613E4, off_5238B0);
        break;
    case 1:
        frontGoto(menu, 145);
        break;
    case 2:
        sub_79B70(dword_7613E4, off_4E9614);
        break;
    }
}

void sub_19AA70(Menu *menu)
{
    if (netIsHost())
        sub_79D60(sub_3D7B0(7140), 0, 0x33000, 0, sub_19AA10, 0);
    if (onlineIsLive()) {
        if (netIsHost())
            sub_79D60(sub_3D7B0(7028), 1, 0x33000, 0, sub_19AA10, 0);
        sub_79D60(sub_3D7B0(6895), 2, 0x33000, 0, sub_19AA10, 0);
    }
}

/* an entry of the directory browser was chosen */
void sub_19AB00(Menu *menu)
{
    DirLevel *list = sub_2DB830();

    if (list->entry[menu->item].type == 0)
        sub_2DB510(menu->item);
    else
        sub_2DB6B0(menu->item);
}

void sub_19AB30(Menu *menu)
{
    menu->item = sub_2DB870();
    if (!sub_2DB730())
        sub_7A7A0(sub_71AA0(menu, 1));
}

void sub_19AB60(int a1, int a2)
{
    dword_4E8E8C = a1;
    dword_4E8E90 = 1;
    dword_756EC0 = 1;
    dword_756EC4 = 0;
    dword_75233C = a2;
    dword_756ED4 = -1;
    frontGoto(0, 111);
}

void sub_19ABB0(Menu *menu)
{
    dword_756EB8 = 1;
    sub_36F30(0, dword_4E8E90, dword_4E8E90 + 9, dword_4E8E8C);
}

/* state of a ranking: 1 the rows are fetched, 2 shown, 3 and 4 the player's own place is looked up, 5 he has none, 6 failed */
void sub_19ABE0(Menu *menu)
{
    int     count;
    StatRow own;

    switch (dword_756EB8) {
    case 1: {
        int status;

        dword_756EBC = 10;
        status = sub_36820(0, dword_79E700, 0, &dword_756EBC);
        if (status == 0) {
            dword_756EB8 = 2;
            sub_78980(menu);
            if (dword_756EBC > 0) {
                if (dword_756ED4 == -2)
                    sub_77110(menu, dword_756EBC - 1);
                else if (dword_756ED4 == -1)
                    sub_77110(menu, 0);
                else
                    sub_77110(menu, dword_756ED4);
                dword_756EC0 = dword_4E8E90;
                dword_756EC4 = dword_756EBC;
            } else {
                dword_4E8E90 = dword_756EC0;
                dword_756EBC = dword_756EC4;
            }
            sub_746D0(menu);
            frontGoto(menu, 113);
        } else if (status == 1) {
            dword_756EB8 = 1;
        } else {
            dword_756EB8 = 6;
            dword_4E8E90 = dword_756EC0;
            dword_756EBC = dword_756EC4;
        }
        break;
    }
    case 3:
        if (sub_35EF20(dword_4E8E8C)) {
            __int64 *xuid = (__int64 *)sub_35DE70();

            if (sub_35EAB0(dword_4E8E8C) && xuid)
                sub_35EFD0(xuid);
            else
                sub_35EF70(sub_35E240(0));
            sub_35F0F0();
            dword_756EDC = 0;
            dword_756EB8 = 4;
        } else {
            count = 0;
            sub_35F110(&count, 10, unk_797820);
            if (++dword_756EDC > 10) {
                dword_756EDC = 0;
                frontGoto(menu, 113);
                dword_756EB8 = 2;
            }
        }
        break;
    case 4:
        if (sub_35F110(&count, 1, &own)) {
            if (count == 1) {
                if (own.unk78) {
                    dword_4E8E90 = (own.unk78 - 1) / 10 * 10 + 1;
                    if (dword_4E8E90 <= 1)
                        dword_4E8E90 = 1;
                    dword_756ED4 = (own.unk78 - 1) % 10;
                    sub_36F30(0, dword_4E8E90, dword_4E8E90 + 9, dword_4E8E8C);
                    dword_756EB8 = 1;
                    dword_756EDC = 0;
                } else {
                    dword_756ED8 = 2.0f;
                    dword_756EB8 = 5;
                    dword_756EDC = 0;
                }
            } else if (++dword_756EDC > 10) {
                dword_756EDC = 0;
                frontGoto(menu, 113);
                dword_756EB8 = 2;
            }
        }
        break;
    case 5:
        dword_756ED8 -= (1.0f / dword_4E8CEC) * dword_4E7948;
        if (dword_756ED8 < 0.0f) {
            dword_756ED8 = 0.0f;
            sub_36F30(0, dword_4E8E90, dword_4E8E90 + 9, dword_4E8E8C);
            dword_756EB8 = 1;
        }
        break;
    case 6:
        frontGoto(menu, 113);
        dword_756EB8 = 2;
        break;
    }
}

/* a row of a ranking was chosen: play back its replay, or show the player */
void sub_19B770(Menu *menu)
{
    int row = menu->list->id;

    if (sub_36800(dword_4E8E8C)) {
        unsigned int hi, lo;
        int frames, order;

        if (dword_79E700[row].text[0]
                && sscanf(dword_79E700[row].text, "%08x%08x:%02d:%d", &hi, &lo, &frames, &order) == 4
                && frames == dword_4E8CEC && order == dword_74CF60 + 1) {
            dword_4E8E98 = ((unsigned __int64)hi << 32) | lo;
            frontGoto(menu, 160);
        }
    } else {
        sub_195770(&dword_79E700[row].id, (char *)&dword_79E700[row]);
        frontGoto(menu, 79);
    }
}

/* the name of the ranking between the two arrows (guess) */
void sub_19B850(Menu *menu, MenuItem *item, Rect *rect)
{
    float left = rect->x0;
    int midX = (int)((rect->x0 + rect->x1) * 0.5f);
    int midY = (int)((rect->y1 + rect->y0) * 0.5f);
    float inset = dword_7BA038 * 3.0f;
    float width = (rect->x1 - inset) - (left + inset);
    int x, y;
    int colour, glow;
    char *text;

    textSetFont(menu->style->font);
    y = (int)((float)midY - flt_7E7264 * 0.5f);
    sub_1B2FD0(dword_4E8E8C);
    text = textToUpper(sub_35EA90(dword_4E8E8C));
    textSetFont(menu->style->font);
    sub_75F60(menu, item, &colour, &glow);
    sub_40A40(text, width, 0, 1);
    x = (float)midX - textWidth(text) * 0.5f;
    sub_41E30((float)x, (float)y, text, colour, glow);
    textSetScale(1.0f, 1.0f, 1.0f);
}

/* one row of a ranking: place, name and value; a mark if a replay can be played. Without rows a message in the fifth line */
void sub_19AF20(Menu *menu, MenuItem *item, Rect *rect)
{
    int   row = item->id;
    int   spacing = (int)g_fonts[0].unk1C;
    int   left = (int)rect->x0, top = (int)rect->y0, bottom = (int)rect->y1, right = (int)rect->x1;
    float leftF = (float)left;
    int   place = (int)((float)left + dword_7BA038);
    int   start = (int)(sub_36800(dword_4E8E8C) ? dword_7BA038 * 3.0f + (float)place : (float)place);
    int   colour, glow;

    sub_75F60(menu, item, &colour, &glow);
    sub_19D70(1);
    textSetFont(3);
    if (dword_756EB8 == 2) {
        int   numberEnd, x, end, from, to;
        float numberLimit, valueLimit, height;
        char *name;

        if (row >= dword_756EBC)
            return;
        {
            unsigned int hi, lo;
            int   frames, order;

            if (dword_79E700[row].text[0]
                    && sscanf(dword_79E700[row].text, "%08x%08x:%02d:%d", &hi, &lo, &frames, &order) == 4
                    && frames == dword_4E8CEC && order == dword_74CF60 + 1) {
                int mid = place + (start - place) / 2;
                int half = (int)(textWidth("\v2") * 0.5f);
                int high = (int)textHeight("\v2");

                if (menu->list == item) {
                    sub_74910(menu, 0, 0);
                    sub_41E30((float)(mid - half), (rect->y1 - rect->y0 - (float)high) * 0.2f + rect->y0, "\v2", colour, glow);
                } else
                    sub_41DC0((float)(mid - half), (rect->y1 - rect->y0 - (float)high) * 0.2f + rect->y0, "\v2",
                              ((int)(menu->alpha * 127.0f) & 0xFF) | 0x28282800);
            }
        }
        sub_3FA70(1);
        g_fonts[0].unk1C = 17.0f;
        dword_7E7260 = 2;
        sprintf(byte_797D80, "%d", dword_4E8E90 + dword_756EBC - 1);
        x = (int)((float)start + dword_7BA038);
        numberLimit = dword_7BA038 * 10.0f;
        numberEnd = (int)((float)x + MIN(numberLimit, textWidth(byte_797D80)));
        sub_40AD0(byte_797D80, (float)(numberEnd - x), 0);
        sprintf(byte_797D80, "%d", dword_79E700[row].unk78);
        height = (float)(bottom + top);
        sub_41E30((float)numberEnd, (float)(int)((height - flt_7E7264) * 0.5f), byte_797D80, colour, glow);
        textSetScale(1.0f, 1.0f, 1.0f);
        g_fonts[0].unk1C = (float)spacing;
        sub_3FA70(0);
        sub_3FA70(1);
        g_fonts[0].unk1C = 17.0f;
        if (sub_35EAE0(dword_4E8E8C) == 0)
            sprintf(byte_797D80, "%d", dword_79E700[row].value.i);
        else if (sub_35EAE0(dword_4E8E8C) == 1)
            sprintf(byte_797D80, "%.02f", dword_79E700[row].value.f);
        else if (sub_35EAE0(dword_4E8E8C) == 2) {
            if (dword_79E700[row].value.f > 1.0f)
                dword_79E700[row].value.f = 1.0f;
            else if (dword_79E700[row].value.f < 0.0f)
                dword_79E700[row].value.f = 0.0f;
            sprintf(byte_797D80, "%.02f%%", dword_79E700[row].value.f * 100.0f);
        } else if (sub_35EAE0(dword_4E8E8C) == 3)
            sub_64F20(byte_797D80, (int)(dword_79E700[row].value.f * 60.0f));
        else if (sub_35EAE0(dword_4E8E8C) == 4)
            sub_64F20(byte_797D80, dword_79E700[row].value.i);
        valueLimit = dword_7BA038 * 20.0f;
        dword_7E7260 = 2;
        end = (int)((float)right - dword_7BA038 * 2.0f);
        x = (int)((float)end - MIN(valueLimit, textWidth(byte_797D80)));
        sub_40AD0(byte_797D80, (float)(end - x), 0);
        sub_41E30((float)end, (float)(int)((height - flt_7E7264) * 0.5f), byte_797D80, colour, glow);
        textSetScale(1.0f, 1.0f, 1.0f);
        g_fonts[0].unk1C = (float)spacing;
        sub_3FA70(0);
        from = (int)(dword_7BA038 * 2.0f + (float)numberEnd);
        to = (int)((float)x - dword_7BA038 * 2.0f);
        dword_7E7260 = 0;
        name = sub_1B2FD0(dword_4E8E8C) ? (char *)latin1ToUtf8((unsigned char *)dword_79E700[row].name) : dword_79E700[row].name;
        sub_40AD0(name, (float)(to - from), 0);
        sub_41E30((float)from, (float)(int)((height - flt_7E7264) * 0.5f), name, colour, glow);
        textSetScale(1.0f, 1.0f, 1.0f);
    } else if (dword_756EB8 == 5) {
        menu->list = 0;
        if (row == 4) {
            char *text = sub_3D7B0(6226);
            float inset = dword_7BA038 * 4.0f;
            float mid = (((float)right - inset) + (leftF + inset)) * 0.5f;
            int   x = (int)(mid - textWidth(text) * 0.5f);

            sub_41E30((float)x, (float)(int)(((float)(bottom + top) - flt_7E7264) * 0.5f), text, colour, glow);
        }
    } else {
        menu->list = 0;
        if (row == 4) {
            char *text = sub_3D7B0(7027);
            char *dots[4] = { "", ".", "..", "..." };
            char  line[64];
            float inset, mid;
            int   x;

            sprintf(line, "%s%s", text, dots[(dword_7DE318 >> 4) & 3]);
            inset = dword_7BA038 * 4.0f;
            mid = (((float)right - inset) + (leftF + inset)) * 0.5f;
            x = (int)(mid - textWidth(text) * 0.5f);
            sub_41E30((float)x, (float)(int)(((float)(bottom + top) - flt_7E7264) * 0.5f), line, colour, glow);
        }
    }
}

/* places of the texts: w1, h1 and w2, h2 are the sizes of the two that share a column (guess) */
#define WIDER(a, b) ((a) > (b) ? (a) : (b))
#define KEYS_Y (menu->unkB4 * 0.5f + menu->unkAC - (float)(h1 / 2))
#define KEYS_LEFT (menu->unkA8 - (float)(WIDER(w1, w2) / 2) - left)
#define KEYS_RIGHT (((float)(WIDER(w1, w2) / 2) + menu->unkB0) + menu->unkA8 + right)

/* the keys that turn 50 and 500 places of a ranking, each with an arrow, left and right of the list */
static void sub_19B9A0(Menu *menu)
{
    int   align = dword_7E7260;
    unsigned int glow = (unsigned char)(menu->unk1B8 * 127.0f);
    unsigned int colour = glow | 0x7F7F7F00;
    float width = dword_7BA038 * 4.0f;
    float height = dword_7BA188 * 5.0f;
    float above = dword_7BA188 * 2.0f;
    float below = dword_7BA188 * 2.0f;
    float left = dword_7BA038 * 1.75f;
    float right = dword_7BA038 * 1.5f;
    float up = dword_7BA188 * 6.0f;
    float down = dword_7BA188 * 5.0f;
    int   w1, h1, w2, h2;
    char  text[8];

    dword_7E7260 = 1;
    textSetFont(3);

    sprintf(text, "500");
    textSizeInt(&w1, &h1, text);
    sprintf(text, "\v6");
    textSizeInt(&w2, &h2, text);
    sub_41E30(KEYS_LEFT, KEYS_Y - up, text, colour, glow);
    sub_81B70(KEYS_LEFT - width * 0.5f + 3.0f, KEYS_Y - up - above - height * 0.5f,
              KEYS_LEFT + width * 0.5f + 3.0f, KEYS_Y - up - above + height * 0.5f, colour);
    sprintf(text, "500");
    textSizeInt(&w2, &h2, text);
    sub_41E30(KEYS_LEFT, KEYS_Y, text, colour, glow);
    sprintf(text, "\v7");
    textSizeInt(&w2, &h2, text);
    sub_41E30(KEYS_LEFT, KEYS_Y + down, text, colour, glow);
    sub_81BC0(KEYS_LEFT - width * 0.5f + 3.0f, KEYS_Y + (float)h2 + down + below - height * 0.5f,
              KEYS_LEFT + width * 0.5f + 3.0f, KEYS_Y + (float)h2 + down + below + height * 0.5f, colour);

    sprintf(text, "50");
    textSizeInt(&w1, &h1, text);
    sprintf(text, "\vG");
    textSizeInt(&w2, &h2, text);
    sub_41E30(KEYS_RIGHT, KEYS_Y - up, text, colour, glow);
    sub_81B70(KEYS_RIGHT - width * 0.5f + 3.0f, KEYS_Y - up - above - height * 0.5f,
              KEYS_RIGHT + width * 0.5f + 3.0f, KEYS_Y - up - above + height * 0.5f, colour);
    sprintf(text, "50");
    textSizeInt(&w2, &h2, text);
    sub_41E30(KEYS_RIGHT, KEYS_Y, text, colour, glow);
    sprintf(text, "\vI");
    textSizeInt(&w2, &h2, text);
    sub_41E30(KEYS_RIGHT, KEYS_Y + down, text, colour, glow);
    sub_81BC0(KEYS_RIGHT - width * 0.5f + 3.0f, KEYS_Y + (float)h2 + down + below - height * 0.5f,
              KEYS_RIGHT + width * 0.5f + 3.0f, KEYS_Y + (float)h2 + down + below + height * 0.5f, colour);
    dword_7E7260 = align;
}

void sub_19C220(Menu *menu) { sub_19B9A0(menu); }

/* the screen of a ranking */
void sub_19C230(Menu *menu)
{
    int i;

    sub_79D60(0, -1, 0x30004, 5.0f, 0, sub_19B850);
    sub_78540();
    sub_780E0(52.0f, 0);
    for (i = 0; i < dword_756EBC; i++)
        sub_79D60(0, i, 0x10000, 2.5f, sub_19B770, sub_19AF20);
    sub_781A0();
    sub_77110(menu, 0);
    if (sub_36800(dword_4E8E8C))
        sub_74A00(0, sub_3D7B0(7292), 1, 0);
    else
        sub_74A00(0, sub_3D7B0(6812), 0, 0);
    if (!sub_35EAB0(dword_4E8E8C))
        sub_74A00(3, sub_3D7B0(6772), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    if (!sub_35EAB0(dword_4E8E8C) || sub_35DE70())
        sub_74A00(2, sub_3D7B0(6916), 0, 0);
}

void sub_19C370(int count, int a2)
{
    int old = dword_4E8E90;

    dword_4E8E90 -= count;
    if (dword_4E8E90 <= 1)
        dword_4E8E90 = 1;
    if (dword_4E8E90 != old) {
        dword_756EB8 = 1;
        sub_36F30(0, dword_4E8E90, dword_4E8E90 + 9, dword_4E8E8C);
        dword_756ED4 = a2;
    }
}

void sub_19C3C0(int count, int a2)
{
    dword_4E8E90 += count;
    dword_756EB8 = 1;
    sub_36F30(0, dword_4E8E90, dword_4E8E90 + 9, dword_4E8E8C);
    dword_756ED4 = a2;
}

/* buttons of a ranking: other places of the list, the player's own place */
void sub_19C400(Menu *menu)
{
    sub_19ABE0(menu);
    if (dword_756EB8 != 2)
        return;
    if (menu->buttons & 0x800000) {
        if (!sub_1B2FD0(dword_4E8E8C)) {
            dword_756EC8 = 0;
            frontGoto(menu, 77);
        }
        return;
    }
    if ((menu->buttons & 0x400000) && (!sub_35EAB0(dword_4E8E8C) || sub_35DE70()))
        dword_756EB8 = 3;
    else if (menu->item == 0 && (menu->buttons & 0x10000))
        sub_19C370(10, -2);
    else if (menu->item == 9 && (menu->buttons & 0x20000) && dword_756EBC == 10)
        sub_19C3C0(10, -1);
    else if (menu->buttons & 0x4000000)
        sub_19C370(500, -1);
    else if (menu->buttons & 0x2000000)
        sub_19C3C0(500, -2);
    else if (menu->buttons & 0x10000000)
        sub_19C370(50, -1);
    else if (menu->buttons & 0x8000000)
        sub_19C3C0(50, -2);
    if (sub_36800(dword_4E8E8C))
        sub_74910(menu, 0, 1);
}

/* the directory browser: which entry is highlighted, and the list itself */
void sub_19C540(Menu *menu)
{
    int down = 0, up = 0;
    int more;

    if (dword_7509E8 == 2)
        menu->item = sub_2DB870();
    else if (dword_7509E8 == 3) {
        menu->item = 0;
        sub_2DB850(0);
    } else if (dword_7509E8 == 4)
        menu->item = sub_2DB870();
    else
        sub_2DB850(menu->item);
    dword_7509E8 = sub_2DB880((float *)unk_752308);
    if (dword_7509E8 == 3)
        menu->item = 0;
    else if (dword_7509E8 == 4)
        menu->item = sub_2DB870();
    sub_1A010((int)(menu->unkA8 + 5.0f), (int)(menu->unkAC + 5.0f), (int)(menu->unkB0 + menu->unkA8 - 5.0f), (int)(menu->unkAC + menu->unkB4 - 8.0f));
    more = sub_2DCBC0((int)menu->unkA8, (int)menu->unkAC, (int)menu->unkB0, 400, (int)menu->unkB4, menu->alpha);
    if (more) {
        if (more & 1)
            up = 1;
        if (more & 2)
            down = 1;
        sub_73E40(menu, &menu->unkE4, up, down);
    }
}

void sub_19C760(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C && (padGetButtons(menu->player) & dword_4C8478[2].mask)) {
        sub_195770(sub_35E240(0), sub_373A0(0));
        frontGoto(menu, 79);
    }
}

void sub_19C7C0(Menu *menu)
{
    sub_1B2820(1);
    sub_2DB220(0);
    sub_79B70(dword_7613E4, off_4E8EA0);
}

/* begin the screen of the player's own statistics */
void sub_19C7F0(Menu *menu)
{
    int players = menu->players;
    int i;

    dword_756EE4 = -30.0f;
    dword_4E8EBC = 0.0f;
    byte_4E8EB0 = 0;
    byte_756EE0 = 0;
    byte_756EE1 = 0;
    dword_4E8EB4 = players;
    dword_4E8EB8 = -1;
    dword_756EE8 = 0;
    for (i = 0; i < sizeof(dword_4E8EC0) / sizeof(dword_4E8EC0[0]); i++) {
        dword_4E8EC0[i].value.i = 0;
        dword_4E8EC0[i].unk08 = 0;
        dword_4E8EC0[i].loaded = 0;
    }
    dword_7509F8 = 0;
    if (players & 1)
        dword_4E8EB8 = 0;
    if (players & 2)
        dword_4E8EB8 = 1;
    if (players & 4)
        dword_4E8EB8 = 2;
    if (players & 8)
        dword_4E8EB8 = 3;
    sub_71E20();
    sub_70F40(menu);
    menu->unk210 = 2.5f;
}

/* fetch the statistics ten at a time */
void sub_19C8C0(Menu *menu)
{
    int missing = 0;
    int i;

    for (i = 0; i < sizeof(dword_4E8EC0) / sizeof(dword_4E8EC0[0]); i++)
        if (!dword_4E8EC0[i].loaded)
            missing = 1;
    if (missing) {
        int count = 0;

        if (sub_35F110(&count, 10, unk_797820)) {
            if (dword_756EE8) {
                for (i = 0; i < count; i++) {
                    dword_4E8EC0[i + dword_7509F8].value = unk_797820[i].value;
                    dword_4E8EC0[i + dword_7509F8].unk08 = unk_797820[i].unk78;
                    dword_4E8EC0[i + dword_7509F8].loaded = 1;
                }
            }
            if (dword_756EE8 < 52 && sub_35F010(&dword_74FA78)) {
                dword_7509F8 = dword_756EE8;
                for (i = 0; i < 10; i++) {
                    if (dword_756EE8 < 52) {
                        sub_35F090(dword_4E8EC0[dword_756EE8].stat);
                        dword_756EE8++;
                    }
                }
                sub_35F0F0();
            }
        }
    }
    if (padGetButtons(dword_4E8EB8) & 0x120) {
        void (*leave)(void) = menu->style->leave;
        if (leave)
            leave();
        sub_7A7A0(sub_71AA0(menu, 1));
    }
}

/* top of the screen of a player: his name, points and place among all, and a picture at the right.
   `bottom` is not used; its caller works top + 75 out in ecx for this call (19D47C) and keeps it for the next one */
static void sub_19CA10(Menu *menu, int top, int left, int right, int bottom)
{
    /* the original converts the opacity alone, not the product: the lines are fully clear until the menu is quite open */
    unsigned int colour = ((unsigned char)menu->alpha * 127 & 0xFF) | 0x6F6F6F00;
    int   picture = texGetId(sub_2BE690(0, 0));
    unsigned int white = (unsigned char)(menu->alpha * 127.0f) | 0x7F7F7F00;
    float indent = dword_4C0460 * 25.0f;
    float room, below, size, midX, midY;
    char  name[256];
    char *text;

    sub_19D70(1);
    room = (dword_74CF64 ? 1.0f : 0.95f) * 35.0f + 20.0f;
    strcpy(name, byte_752344);
    textSetFont(22);
    text = textWrap(name, (float)(right - left) - room - 25.0f - 39.0f);
    sub_41DC0((float)left + indent + 39.0f, (float)(top + 10), text, colour);
    below = textHeight(text);
    if (dword_4E8EC0[0].loaded) {
        sub_41DC0((float)left + indent + 39.0f, (float)(top + 10) + below, sub_35FCC0(dword_4E8EC0[0].value.i), colour);
        below += flt_7E7264;
    }
    if (sub_39630(0, byte_752344)) {
        FriendInfo info;
        int status;

        sub_38830(0, &info, &status, dword_756E54);
        if (info.flags & 1)
            sub_39090(0, left + 10, top + 10, colour);
    }
    textSetFont(18);
    if (!dword_4E8EC0[0].loaded) {
        char *dots[4] = { "", ".", "..", "..." };
        char line[128];
        int phase = (dword_7DE318 >> 4) & 3;

        sprintf(line, "%s%s", sub_3D7B0(41), dots[phase]);
        sub_41DC0((float)left + indent + 39.0f, (float)(top + 10) + below, line, colour);
    } else {
        char line[128];

        if (dword_4E8EC0[0].unk08) {
            sub_3D7F0(line, sub_3D7B0(7033), "d", dword_4E8EC0[0].unk08);
            sub_41DC0((float)left + indent + 39.0f, (float)(top + 10) + below, line, colour);
        } else {
            sprintf(line, sub_3D7B0(40));
            sub_41DC0((float)left + indent + 39.0f, (float)(top + 10) + below, line, colour);
        }
    }
    size = (dword_74CF64 ? 1.0f : 0.95f) * dword_4C0460 * 35.0f;
    midX = (float)right - dword_4C0460 * 50.0f;
    midY = (float)(top + 45);
    sub_1ED50(picture);
    sub_1F090((int)(midX - size * 0.9f), (int)(midY - 31.5f), (int)(size * 0.9f + midX), (int)(midY + 31.5f), 0, 0,
              g_texTable->info[picture].width * 16, g_texTable->info[picture].height * 16, white);
}

/* the statistics of the player in a list that scrolls with the right stick, a medal for each and an arrow above and below
   The two counters are a guess, as in 0x57C40: line is the place on the page, i the entry of the table (entry 0 is the head), always line + 1.
   The original keeps a height, a pointer and a count apart; one counter with dword_4E8EC0[line + 1] joins the height with the count (24 instructions differ) */
static void sub_19CDC0(Menu *menu, int top, int left, int right, int bottom)
{
    unsigned int *colours = menu->colours;
    unsigned int colour = colourScaleAlpha(colours[0], menu->alpha);
    unsigned int glow = colourScaleAlpha(colours[1], menu->alpha);
    int   clipX0, clipY0, clipX1, clipY1;
    int   first, last;
    float base;
    int   limits[4];
    int   i, line;

    sub_19D70(1);
    first = top + 40;
    sub_81DC0(left, top, right, first, 0x1F4F1F3F, 0, 31);
    last = bottom - 40;
    sub_81DC0(left, last, right, bottom, 0x1F4F1F3F, 31, 0);
    sub_19FC0(&clipX0, &clipY0, &clipX1, &clipY1);
    sub_1A010(left, top, right, bottom);
    sub_1EFB0(left, first, right, last, 0x1F4F1F1F);
    base = (float)top - dword_756EE4;
    limits[0] = 10;
    limits[1] = 20;
    limits[2] = 40;
    limits[3] = 80;
    for (line = 0, i = 1; line < 51; line++, i++) {
        int y = (int)((float)(line * 35) + base);

        if (top - 35 <= y && y <= bottom) {
            int medal;

            for (medal = 0; medal < 4; medal++)
                if (dword_4E8EC0[i].value.i < limits[medal])
                    break;
            sub_2BF580(medal, left + 20, y, 32, 32, top, first, last, bottom);
            sub_42010((float)(left + 60), (float)y, (float)(right - left), strFormat(sub_35EA90(dword_4E8EC0[i].stat)), colour, glow,
                      (float)top, (float)first, (float)last, (float)bottom);
            sub_42010((float)(right - 70), (float)y, (float)(right - left), strFormat("%d", dword_4E8EC0[i].value.i), colour, glow,
                      (float)top, (float)first, (float)last, (float)bottom);
        }
    }
    sub_1A010(clipX0, clipY0, clipX1, clipY1);
    if (!byte_4E8EB0) {
        float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
        float pulse = (SINE(seconds * 6.2831855f) + 1.0f) * 0.3f + 0.4f;
        float alpha = menu->alpha;
        float old = dword_756EE4;
        float stick;
        unsigned int up, down;

        if (dword_756EE4 > -30.0f) {
            up = colourScaleAlpha(0x7F7F7F7F, alpha * pulse);
            stick = sub_42970(dword_4E8EB8, 2);
            if ((sub_42760(dword_4E8EB8) & 4) || stick > 0.3f) {
                up = colourScaleAlpha(0x7F7F7F7F, 1.0f);
                dword_4E8EBC -= (sub_42760(dword_4E8EB8) & 4) ? 0.1f : stick * 2.0f;
                if (!(dword_4E8EBC > -3.0f))
                    dword_4E8EBC = -3.0f;
                dword_756EE4 += dword_4E8EBC;
            }
        } else
            up = colourScaleAlpha(0x7F7F7F7F, 0.25f);
        if (dword_756EE4 < 1520.0f) {
            down = colourScaleAlpha(0x7F7F7F7F, alpha * pulse);
            stick = sub_42970(dword_4E8EB8, 2);
            if ((sub_42760(dword_4E8EB8) & 8) || stick < -0.3f) {
                down = colourScaleAlpha(0x7F7F7F7F, 1.0f);
                dword_4E8EBC += (sub_42760(dword_4E8EB8) & 8) ? 0.1f : stick * -2.0f;
                if (!(dword_4E8EBC < 3.0f))
                    dword_4E8EBC = 3.0f;
                dword_756EE4 += dword_4E8EBC;
            }
        } else
            down = colourScaleAlpha(0x7F7F7F7F, 0.25f);
        if (old == dword_756EE4) {
            dword_4E8EBC *= 0.8f;
            dword_756EE4 += dword_4E8EBC;
        }
        if (!(dword_756EE4 > -30.0f))
            dword_756EE4 = -30.0f;
        else if (!(dword_756EE4 < 1520.0f))
            dword_756EE4 = 1520.0f;
        sub_81B70((float)(right - 40), (float)(top + 8), (float)(right - 8), (float)first, up);
        sub_81BC0((float)(right - 40), (float)last, (float)(right - 8), (float)(bottom - 8), down);
    } else {
        unsigned int down = colourScaleAlpha(0x7F7F7F7F, 0.5f);
        unsigned int up = colourScaleAlpha(0x7F7F7F7F, 0.5f);

        sub_81B70((float)(right - 40), (float)(top + 8), (float)(right - 8), (float)first, down);
        sub_81BC0((float)(right - 40), (float)last, (float)(right - 8), (float)(bottom - 8), up);
    }
}

void sub_19D430(Menu *menu)
{
    int left = (int)menu->unkA8, top = (int)menu->unkAC;
    int right = (int)((float)left + menu->unkB0);
    int bottom = (int)((float)top + menu->unkB4);
    int listTop;

    sub_19D70(1);
    textSetFont(22);
    listTop = top + 75;
    sub_19CA10(menu, top, left, right, listTop);
    sub_19CDC0(menu, listTop, left, right, bottom);
}

void sub_19D4B0(Menu *menu)
{
    dword_756EEC = 200.0f;
    dword_756EF0 = 0.0f;
    sub_35F830();
}

void sub_19D4D0(Menu *menu) { sub_3591D0(); }

void sub_19D4E0(Menu *menu)
{
    if (dword_756E60) {
        frontGoto(menu, 162);
    } else {
        frontGoto(menu, 161);
    }
}

/* send the map to the server */
void sub_19D510(Menu *menu)
{
    SharedMap upload;
    char *preview;
    int previewSize;
    int a, b, c;
    char *data;
    MapHeader *map = sub_32A5B0(g_mapData, 0xC77668);

    strncpy(map->name, byte_783F00, 32);
    strncpy(map->text, byte_783E00, 224);
    strncpy(upload.author, sub_373A0(0), 32);
    strncpy(upload.name, map->name, 32);
    strncpy(upload.text, map->text, 255);
    upload.unk148 = *(int *)map;
    a = sub_315D60(11);
    b = sub_315D60(12);
    c = sub_315D60(1);
    upload.flags |= (a != 0) | (b ? 2 : 0) | (c ? 4 : 0);
    sub_251F0(&preview, &previewSize);
    data = memAlloc(previewSize + 0x800A, 0);
    memcpy(data, g_mapData, 0x8000);
    memcpy(data + 0x8000, preview, previewSize);
    upload.data = data;
    upload.size = previewSize + 0x800A;
    dword_74FE2C = 0;
    sub_335B0(&upload);
    memFree(data);
}

/* wait for the upload, then for its confirmation */
void sub_19D670(Menu *menu)
{
    int error;
    __int64 id;

    switch (dword_74FE2C) {
    case 0:
        switch (sub_32640(&error, &id)) {
        case -1:
            switch (error) {
            case 21:
                frontGoto(menu, 229);
                break;
            case 7007:
                frontGoto(menu, 38);
                break;
            default:
                frontGoto(menu, 37);
                break;
            }
            break;
        case 2:
            sub_32700(&id, 2);
            dword_74FE2C = 1;
            break;
        }
        break;
    case 1:
        switch (sub_32770(&error)) {
        case -1:
            frontGoto(menu, 37);
            break;
        case 2:
            sub_35EAF0();
            sub_35EC20(0, 290, 1);
            sub_35ECC0();
            frontGoto(menu, 36);
            break;
        }
        break;
    }
}

void sub_19D760(Menu *menu)
{
    frontGoto(menu, 30);
}

void sub_19D770(Menu *menu)
{
    sub_79B70(dword_7613E4, off_4E9464);
}

void sub_19D790(Menu *menu)
{
    sub_79D60(sub_3D7B0(636), -1, (sub_1B2850() != 0) | 0x33000, 0, sub_19D770, 0);
    sub_795F0();
}

void sub_19D7D0(Menu *menu)
{
    sub_79D60(sub_3D7B0(7034), -1, (sub_1B2850() == 0) | 0x33000, 0, sub_19D760, 0);
    sub_795F0();
}

void sub_19D810(Menu *menu)
{
    sub_75B70(0, "", 10.0f, 0, 0);
    sub_70F30(menu);
    sub_75E70();
    sub_352660(0);
}

void sub_19D850(void)
{
    sub_79B70(dword_7613E4, dword_79E6EC);
}

void sub_19D870(Menu *menu)
{
    dword_79E6EC = off_524508;
    frontGoto(menu, 29);
}

void sub_19D890(Menu *menu)
{
    if (sub_1B28E0(sub_69E60()))
        frontGoto(menu, 34);
}

/* the map has arrived */
void sub_19D8C0(Menu *menu)
{
    float progress;

    switch (sub_1B29B0(&progress)) {
    case 0: {
        MapHeader *map = sub_32A5B0(g_mapData, 0xC77668);
        char *name = map ? map->name : 0;

        sub_352660(1);
        sub_32B120(dword_7613E4, off_4E9200, off_4E9200, name);
        sub_32A370(1);
        break;
    }
    case 1:
        frontGoto(menu, 34);
        break;
    }
}

/* a line of one to five stars */
void sub_19D930(Menu *menu, MenuItem *item, Rect *rect)
{
    int tex = texGetId(681);
    float size = rect->y1 - rect->y0;
    float x = (rect->x1 + rect->x0) * 0.5f - (item->id * size) * 0.5f;
    float y = rect->y0;
    int colour = ((menu->list == item ? 0x7F : 0x20) & 0xFF) | 0x7F7F7F00;
    int i;

    sub_1ED50(tex);
    sub_19D70(1);
    for (i = 0; i < item->id; i++) {
        sub_1F090((int)x, (int)y, (int)(x + size), (int)(y + size), 0, 0, g_texTable->info[tex].width * 16, g_texTable->info[tex].height * 16, colour);
        x += size;
    }
}

void sub_19DA60(Menu *menu)
{
    __int64 id = sub_1B2930();

    sub_32700(&id, menu->list->id);
    dword_4E9210 = menu->list->id;
    frontGoto(menu, 28);
}

void sub_19DB60(Menu *menu)
{
    sub_79B70(dword_7613E4, off_524508);
}

void sub_19DB80(void)
{
    Menu *screen = sub_79B70(dword_7613E4, off_524508);
    sub_2DB220(0);
    sub_746D0(screen);
}

void sub_19DBB0(Menu *menu)
{
    sub_3A680(dword_4E8E54);
    frontGoto(menu, 26);
}

/* the line of a friend: only his name */
void sub_19DBD0(Menu *menu, MenuItem *item, Rect *rect)
{
    float x = 0.0f, y = 0.0f;
    unsigned int colour = *menu->colours;
    int status;
    FriendInfo info;

    sub_38830(menu->player, &info, &status, item->id);
    colour = colourScaleAlpha(colour, menu->alpha);
    textSetFont(menu->style->font);
    x = (rect->x1 + rect->x0) * 0.5f - textWidth(info.name) * 0.5f;
    y = (rect->y1 + rect->y0) * 0.5f - (textHeight(info.name) * 0.5f);
    sub_41CD0(&x, &y, info.name, colour);
}

void sub_19DCB0(Menu *menu)
{
    int count = sub_387D0(menu->player);
    int i;

    if (count == 0) {
        sub_780E0(50.0f, 0);
        sub_79D60(sub_3D7B0(6732), 0, 6, 4.0f, 0, 0);
        sub_781A0();
        return;
    }
    if (count == -1) {
        sub_780E0(50.0f, 0);
        sub_79D60(sub_3D7B0(6733), 0, 6, 4.0f, 0, 0);
        sub_781A0();
        return;
    }
        sub_780E0(50.0f, 0);
        for (i = 0; i < count; i++) {
            int status;
            FriendInfo info;
            if (sub_38830(menu->player, &info, &status, i) == 1)
                sub_79D60(0, i, 0x31000, 4.0f, sub_19DAB0, sub_19DBD0);
        }
        sub_781A0();
}

void sub_19DDA0(Menu *menu)
{
    int result;

    switch (sub_32770(&result)) {
    case 2:
        sub_79B70(dword_7613E4, off_524508);
        break;
    case -1:
        frontGoto(menu, 35);
        break;
    }
}

void sub_19DDE0(Menu *menu)
{
    __int64 id = sub_1B2930();
    sub_32670(&id);
}

void sub_19DE00(Menu *menu)
{
    int result;

    switch (sub_326E0(&result)) {
    case 2:
        frontGoto(menu, 31);
        break;
    case -1:
        frontGoto(menu, 32);
        break;
    }
}

void sub_19DE40(Menu *menu)
{
    dword_756EF4 = 0;
    dword_756EF8 = 0;
}

void sub_19DF20(Menu *menu)
{
    int result;
    int status = sub_38940(0, unk_74FE78, &result);

    if (status == -1)
        frontGoto(menu, 59);
    else if (status) {
        dword_75232C = status;
        frontGoto(menu, 58);
    }
}

void sub_19DF70(Menu *menu)
{
    int *b = sub_2D2160();
    sub_3B9D0((int)sub_2D2160(), (char *)b);
}

void sub_19DF90(Menu *menu)
{
    int next;
    Xuid id;

    if (sub_3B150(&next, &id) == 2) {
        if (next == 0) {
            dword_750B18 = id;
            frontGoto(menu, 80);
        } else
            frontGoto(menu, next);
    }
}

void sub_19DFF0(Menu *menu)
{
    char pattern[12];

    dword_7973D0 = 20;
    sprintf(pattern, "*%s*", byte_752320);
    sub_3C050(pattern, 20);
}

void sub_19E030(Menu *menu)
{
    frontGoto(menu, 90);
}

void sub_19E040(Menu *menu)
{
    frontGoto(menu, 110);
}

void sub_19E050(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7130), 0.0f, 0, 0);
    sub_71E20();
    sub_7D090(menu, byte_752320, 8, 0.0f, 0, 0, sub_19E030, sub_19E040)->unk224[1] |= 0x10;
    menu->unk224[1] |= 0x10;
    sub_75E70();
}

void sub_19E180(Menu *menu)
{
    sub_79B70(dword_7613E4, off_4E9214);
}

void sub_19E1A0(Menu *menu)
{
    sub_3C030(sub_35E240(0));
}

void sub_19E280(Menu *menu)
{
    frontGoto(menu, 106);
}

void sub_19E290(Menu *menu)
{
    frontGoto(menu, 99);
}

void sub_19E2A0(Menu *menu)
{
    dword_74FDF4 = 1;
    frontGoto(menu, 96);
}

void sub_19E2C0(Menu *menu)
{
    sub_378F0(menu->player, *(__int64 *)&dword_7973E0.id, dword_750A00, 0);
}

void sub_19E2F0(Menu *menu)
{
    frontGoto(menu, 120);
}

void sub_19E300(Menu *menu)
{
    sub_75B70(0x8000, sub_3D7B0(6746), 50.0f, sub_19E2F0, 0);
    sub_795B0(2.0f);
    sub_79D60(sub_3D7B0(6748), -1, 0x30C04, 0, 0, 0);
    sub_795B0(2.0f);
    sub_771D0(dword_7BB1E8);
}

void sub_19E370(Menu *menu)
{
    if (sub_379B0(menu->player))
        sub_79B70(dword_7613E4, off_4E9224);
}

void sub_19E3A0(Menu *menu, int choice)
{
    switch (choice) {
    case 0:
        frontGoto(menu, 119);
        break;
    case 1:
        sub_7A7A0(menu);
        break;
    }
}

void sub_19E4E0(Menu *menu)
{
    frontGoto(menu, 121);
}

void sub_19E4F0(Menu *menu)
{
    Xuid id = dword_750B18;
    sub_3BBD0(&id);
}

void sub_19E5E0(Menu *menu)
{
    dword_750B18 = dword_74FA70;
    sub_3BE70(&dword_74FA70);
}

/* a line of the list of friends with its icons, and under the highlighted one the choices between two arrows (guess)
   The two dim marks beside the choices: the original converts with ftol2 and then keeps 8 bits, which `(unsigned short)` gives and `(int)` does not (the type is a guess) */
void sub_19E970(Menu *menu, MenuItem *item, Rect *rect)
{
    int   icon = -1, second = -1;
    unsigned int grey = ((int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    int   left = (int)rect->x0;
    int   textX = left + 107;
    int   top = (int)rect->y0 + 5;
    int   x = (int)(rect->x0 + 15.0f);
    int   flags = item->unk8C[2];
    int   right = (int)(rect->x1 - 20.0f);
    int   iconY = (int)((rect->y0 + rect->y1) * 0.5f - 17.0f);
    unsigned int *colours = menu->colours;
    unsigned int tint = grey;
    unsigned int colour, glow = 0;
    int   lit = 0, open;
    float fade, from, to, y, width, mid;
    char *title;
    MenuOption *option;

    if (item->id == dword_750B0C)
        sub_1EFB0(left, (int)rect->y0, (int)rect->x1, (int)rect->y1, ((unsigned char)(dword_750A34 * menu->alpha * 63.0f)) | 0x4F1F1F00);
    if (item == menu->list) {
        float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
        float pulse = (SINE(seconds * 6.2831855f) + 1.0f) * 0.3f + 0.4f;
        float alpha = menu->alpha;

        lit = 1;
        colour = colourScaleAlpha(colours[2], alpha * pulse);
        glow = colourScaleAlpha(colours[3], alpha * pulse);
    } else
        colour = colourScaleAlpha(colours[2], menu->alpha);
    if (flags & 1)
        icon = 0;
    if (flags & 2)
        icon = 1;
    if (flags & 4)
        icon = 2;
    if (flags & 8)
        icon = 3;
    if (flags & 0x10)
        icon = 4;
    if (flags & 0x20)
        second = 5;
    if (flags & 0x40)
        second = 6;
    if (flags & 0x80)
        second = 7;
    if (icon < 0 && second != 5)
        x = (int)rect->x0;
    else {
        if (flags & 0x100)
            tint = ((int)(menu->alpha * 127.0f) & 0xFF) | 0x5F5F1F00;
        if (second >= 0) {
            sub_39090(second, x, iconY, tint);
            x += 44;
        }
        sub_39090(icon, x, iconY, grey);
        x += 33;
    }
    sub_19D70(1);
    textSetFont(21);
    title = sub_3D7B0(7052);
    width = textWidth(title);
    if (flags & 0x200) {
        sub_40A40(item->text, (float)(right - x) - width - 20.0f, 0, 1);
        mid = ((float)right - width - 10.0f + (float)x) * 0.5f;
        textX = (int)(mid - textWidth(item->text) * 0.5f);
    } else {
        sub_40A40(item->text, (float)(right - x) - 20.0f, 0, 1);
        mid = (float)(right + x) * 0.5f;
        textX = (int)(mid - textWidth(item->text) * 0.5f);
    }
    if (lit) {
        char *label = sub_3D7B0(7052);

        sub_41E30((float)textX, (float)top, item->text, colour, glow);
        if (flags & 0x200)
            sub_41E30((float)right - textWidth(label) - 15.0f, (float)top, label, colour, glow);
    } else {
        sub_42490(&textX, &top, item->text, colour);
        if (flags & 0x200)
            sub_41E30((float)right - textWidth(title) - 15.0f, (float)top, title, colour, glow);
    }
    textSetScale(1.0f, 1.0f, 1.0f);
    top = (int)((float)top + 25.0f);
    open = 0;
    fade = 0.0f;
    option = menuGetCurrentOption(item);
    from = 0.0f;
    to = 0.0f;
    y = (float)top;
    if (dword_750A34 > 0.5f && dword_750B0C == item->id) {
        unsigned int shade;

        fade = (dword_750A34 - 0.5f) * 2.0f;
        shade = colourScaleAlpha(grey, fade);
        if (option) {
            open = 1;
            textX = (int)((float)(right + x) * 0.5f);
            sub_40A40(option->unk04, (float)right - ((float)x + 20.0f), 0, 1);
            mid = (float)textX;
            textX = (int)(mid - textWidth(option->unk04) * 0.5f);
            from = (float)textX;
            sub_42490(&textX, &top, option->unk04, shade);
            to = (float)textX;
        }
    } else if (dword_750A34 < 0.5f && dword_750918 == item->id) {
        unsigned int shade;

        fade = (0.5f - dword_750A34) * 2.0f;
        shade = colourScaleAlpha(grey, fade);
        if (option) {
            open = 1;
            textX = (int)((float)(right + x) * 0.5f);
            sub_40A40(option->unk04, (float)right - ((float)x + 20.0f), 0, 1);
            mid = (float)textX;
            textX = (int)(mid - textWidth(option->unk04) * 0.5f);
            from = (float)textX;
            sub_42490(&textX, &top, option->unk04, shade);
            to = (float)textX;
        }
    }
    if (item->numOptions > 1 && item->id == menu->item && dword_750B0C == item->id && open) {
        int   size = (int)(flt_7E7264 - 4.0f);
        float arrowX = from - 4.0f - size;
        float bottom = size + y + 2.0f;

        tint = colourScaleAlpha(grey, ((float)sin((1.0f / dword_4E8CEC) * dword_7497A8 * 6.2831855f) * 0.35f + 0.65f) * fade);
        if (item->numOptions > 1)
            sub_81B20(arrowX, y + 2.0f, size + arrowX, bottom, tint);
        else
            sub_81B20(arrowX, y + 2.0f, size + arrowX, bottom, ((unsigned short)(menu->alpha * 127.0f) & 0xFF) | 0x28282800);
        if (item->numOptions > 1)
            sub_81AD0(to + 4.0f, y + 2.0f, size + to + 4.0f, bottom, tint);
        else
            sub_81AD0(to + 4.0f, y + 2.0f, size + to + 4.0f, bottom, ((unsigned short)(menu->alpha * 127.0f) & 0xFF) | 0x28282800);
    }
    textSetScale(1.0f, 1.0f, 1.0f);
}

/* the line of the online menu with the text 7053, with an icon when something waits */
void sub_19F200(Menu *menu, MenuItem *item, Rect *rect)
{
    char *text = sub_3D7B0(7053);
    float midX = (rect->x1 + rect->x0) * 0.5f;
    float midY = (rect->y1 + rect->y0) * 0.5f;
    unsigned int *colours = menu->colours;
    unsigned int colour = colours[0], glow;
    int lit = 0;
    int x = 0, y = 0;

    if (item == menu->list) {
        float seconds = (1.0f / dword_4E8CEC) * dword_7497A8;
        float pulse = (SINE(seconds * 6.2831855f) + 1.0f) * 0.3f + 0.4f;
        float alpha = menu->alpha;

        lit = 1;
        colour = colourScaleAlpha(colours[2], alpha * pulse);
        glow = colourScaleAlpha(colours[3], alpha * pulse);
    } else {
        colour = colourScaleAlpha(colour, menu->alpha);
        glow = 0;
    }
    if (sub_38E90(0, 1))
        sub_39130(3, (int)(rect->x0 + 10.0f), (int)rect->y0, (int)rect->y1, colour);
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
