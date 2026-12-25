/* what a profile has achieved: its cheats, medals and best times */
#include <stdio.h>
#include <string.h>
#include "front.h"
#include "menu.h"
#include "text.h"
#include "texture.h"
#include "draw.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "profile.h"
#include "panels.h"
#include "screen.h"
#include "icons.h"
#include "rules.h"
#include "uicalls.h"
#include "gamecalls.h"
#include "matchvars.h"
#include "frontvars.h"

#define NUM_MEDALS 59
#define FADE(value) ((unsigned int)(value) & 0xFF)

/* a line of the page with the statistics, 136 bytes */
typedef struct {
    int   name;                 /* 0x00 text */
    int   medal;                /* 0x04 drawn with it when it has been won, -1 = none */
    char  text[128];            /* 0x08 the value; empty in front of a heading */
} ProfileLine;
ASSERT_SIZE(ProfileLine, 136);

extern ProfileLine unk_523950[21];

int   sub_1CD0C0(int cheat), sub_2CE120(void);
int   statConvertDistance(float metres, float *out);
int   sub_662D0(int player, int medal), sub_662F0(int player, int medal);
int   sub_66100(int player), sub_660C0(int player), sub_66200(int player), sub_66210(int player);
int   sub_66140(void), sub_66150(void), sub_66160(void);
float sub_66310(int player);

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

/* the two signs behind a cheat: switched on for ... (guess) */
void sub_2CC5D0(Menu *menu)
{
    int id = sub_71A60(menu)->id;
    unsigned int colour = FADE(menu->alpha * 127.0f) | 0x64646400;
    int y = (int)(dword_7BA188 * 82.0f + dword_7BA184);
    int bottom = y + 24;
    int left, right, texture;
    char *text;

    sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
    textSetFont(21);
    right = dword_4E8CF0 - 25;
    left = right - 20;
    texture = texGetId(sub_1CD0C0(id) & 2 ? 346 : 347);
    sub_1ED50(texture);
    sub_1F090(left, y, right, bottom, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4,
              FADE(menu->alpha * 127.0f) | 0x7F7F7F00);
    text = sub_3D7B0(1032);
    left -= 5;
    left = (int)((float)left - textWidth(text));
    sub_41DC0((float)left, (float)y, text, colour);
    right = left - 16;
    left = right - 20;
    texture = texGetId(sub_1CD0C0(id) & 4 ? 346 : 347);
    sub_1ED50(texture);
    sub_1F090(left, y, right, bottom, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4,
              FADE(menu->alpha * 127.0f) | 0x7F7F7F00);
    text = sub_3D7B0(1027);
    left -= 5;
    left = (int)((float)left - textWidth(text));
    sub_41DC0((float)left, (float)y, text, colour);
}

/* what a profile has reached in the challenges: medals in two rows, stars and how much of all is done */
void sub_2CC850(Menu *menu, MenuItem *item, Rect *rect)
{
    float *margins = (float *)menu->unk24[0];
    int   left = (int)(margins[0] * dword_7BA038 + rect->x0);
    int   right = (int)(rect->x1 - margins[2] * dword_7BA038);
    int   y = (int)(rect->y0 + dword_7BA188);
    float done = sub_66310(frontVars.profile);
    int   line = (int)flt_7E7264;
    unsigned int light = colourScaleAlpha(0x7878787F, menu->alpha);
    unsigned int dim = colourScaleAlpha(0x2828287F, menu->alpha);
    int   medals[2][3];
    char  title[32];
    char *text;
    int   x, first, row;      /* first: where the columns begin, then where the star is drawn */

    medals[0][0] = sub_662D0(frontVars.profile, 0);
    medals[0][1] = sub_662D0(frontVars.profile, 1);
    medals[0][2] = sub_662D0(frontVars.profile, 2);
    medals[1][0] = sub_662F0(frontVars.profile, 0);
    medals[1][1] = sub_662F0(frontVars.profile, 1);
    medals[1][2] = sub_662F0(frontVars.profile, 2);
    textWidth(sub_3D7B0(982));
    strcpy(title, sub_3D7B0(1027));
    strcat(title, ":");
    sub_41DC0((float)left, (float)y, title, light);
    first = (int)(textWidth(title) + (float)left);

    x = (int)(((float)right - (dword_7BA038 * 15.0f) - (float)first) * 0.2f + (float)first - (textWidth(sub_3D7B0(981)) * 0.5f));
    sub_41DC0((float)x, (float)y, sub_3D7B0(981), medals[0][0] || medals[1][0] ? light : dim);
    text = strFormat("%d", medals[0][0]);
    x = (int)(textWidth(sub_3D7B0(981)) + (float)x);
    sub_41DC0((float)x - textWidth(text), (float)(y + line), text, medals[0][0] ? light : dim);
    text = strFormat("%d", medals[1][0]);
    sub_41DC0((float)x - textWidth(text), (float)(y + line * 2), text, medals[1][0] ? light : dim);

    x = (int)(((float)right - (dword_7BA038 * 15.0f) - (float)first) * 0.55f + (float)first - (textWidth(sub_3D7B0(982)) * 0.5f));
    sub_41DC0((float)x, (float)y, sub_3D7B0(982), medals[0][1] || medals[1][1] ? light : dim);
    text = strFormat("%d", medals[0][1]);
    x = (int)(textWidth(sub_3D7B0(982)) + (float)x);
    sub_41DC0((float)x - textWidth(text), (float)(y + line), text, medals[0][1] ? light : dim);
    text = strFormat("%d", medals[1][1]);
    sub_41DC0((float)x - textWidth(text), (float)(y + line * 2), text, medals[1][1] ? light : dim);

    x = (int)(((float)right - (dword_7BA038 * 15.0f) - (float)first) * 0.95f + (float)first - (textWidth(sub_3D7B0(983)) * 0.5f));
    sub_41DC0((float)x, (float)y, sub_3D7B0(983), medals[0][2] || medals[1][2] ? light : dim);
    text = strFormat("%d", medals[0][2]);
    x = (int)(textWidth(sub_3D7B0(983)) + (float)x);
    sub_41DC0((float)x - textWidth(text), (float)(y + line), text, medals[0][2] ? light : dim);
    text = strFormat("%d", medals[1][2]);
    sub_41DC0((float)x - textWidth(text), (float)(y + line * 2), text, medals[1][2] ? light : dim);

    row = y + line;
    first = (int)(textWidth(sub_3D7B0(1027)) + (float)left - (float)iconGetWidth(22));
    iconDraw((float)(first + 3), (float)(row + 5), 22, (unsigned int)(menu->alpha * 64.0f) & 0xFF);
    iconDraw((float)first, (float)(row + 4), 22, light);
    text = strFormat("%d/%d", sub_66200(frontVars.profile), sub_66160());
    sub_41DC0((float)right - textWidth(text), (float)row, text, light);

    row += line;
    iconDraw((float)(first + 3), (float)(row + 5), 22, (unsigned int)(menu->alpha * 64.0f) & 0xFF);
    iconDraw((float)first, (float)(row + 4), 22, light);
    first -= 14;
    iconDraw((float)(first + 3), (float)(row + 5), 22, (unsigned int)(menu->alpha * 64.0f) & 0xFF);
    iconDraw((float)first, (float)(row + 4), 22, light);
    text = strFormat("%d/%d", sub_66210(frontVars.profile), sub_66160());
    sub_41DC0((float)right - textWidth(text), (float)row, text, light);

    row += line;
    sub_41DC0((float)right - (dword_7BA038 * 15.0f) - textWidth(sub_3D7B0(1025)), (float)row, sub_3D7B0(1025), light);
    text = strFormat("%d/%d", sub_66100(frontVars.profile), sub_66150());
    sub_41DC0((float)right - textWidth(text), (float)row, text, light);

    row += line;
    sub_41DC0((float)right - (dword_7BA038 * 15.0f) - textWidth(sub_3D7B0(1026)), (float)row, sub_3D7B0(1026), light);
    text = strFormat("%d/%d", sub_660C0(frontVars.profile), sub_66140());
    sub_41DC0((float)right - textWidth(text), (float)row, text, light);

    row += line;
    sub_41DC0((float)right - (dword_7BA038 * 15.0f) - textWidth(sub_3D7B0(1024)), (float)row, sub_3D7B0(1024), light);
    text = strFormat("%.1f %%", done);
    sub_41DC0((float)right - textWidth(text), (float)row, text, light);
}

/* index of an item of the multiplayer lists, -1 = there is none */
static __inline int itemIndex(int id)
{
    int i;

    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++)
        if (unk_521A18[i].id == id)
            return i;
    return -1;
}

/* one line of the page: its text */
static __inline void setText(int row, char *text)
{
    char *to = unk_523950[row].text;

    strcpy(to, text);
}

static __inline void setNumber(int row, int number)
{
    char *to = unk_523950[row].text;

    sprintf(to, "%d", number);
}

/* " 3 hours" */
static __inline void addPart(char *time, int number, int unit)
{
    char *part = strFormat(" %d %s", number, sub_3D7B0(unit));

    strcat(time, part);
}

static __inline int itemsOf(Progress *progress, int id)
{
    return progress->items[itemIndex(id)];
}

/* writes the lines of the page with the statistics. */
void sub_2CD1D0(int player)
{
    int   best = -1;
    unsigned int most = 1;
    Progress *progress = sub_69900(player);
    StatTotals *totals = &sub_69900(player)->totals;
    char *text;
    int   sum, i;
    float distance;

    setText(0, strFormat("%d", sub_69900(player)->unk000));
    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++) {
        if ((unsigned int)sub_69900(player)->items[i] >= most) {
            most = sub_69900(player)->items[i];
            best = i;
        }
    }
    if (best < 0)
        text = sub_3D7B0(991);
    else
        text = sub_3D7B0(sub_2BE300(best));
    setText(15, text);

    sum = itemsOf(progress, 93);
    sum += itemsOf(progress, 94);
    sum += itemsOf(progress, 95);
    sum += itemsOf(progress, 155);
    switch (sum) {
    case 0:
        setText(16, sub_3D7B0(6139));
        break;
    case 1:
        sprintf(unk_523950[16].text, "1 %s", sub_3D7B0(g_language == 3 ? 0 : 6161));
        break;
    default:
        sprintf(unk_523950[16].text, "%d %s", sum, sub_3D7B0(g_language == 3 ? 0 : 6162));
        break;
    }

    for (i = 0; i < 3; i++) {
        int   seconds, minutes, hours, days;
        char  time[256];

        switch (i) {
        case 0:
            seconds = (int)totals->unk0C;
            break;
        case 1:
            seconds = (int)totals->unk298;
            break;
        case 2:
            seconds = (int)totals->unk2A0;
            break;
        default:
            seconds = 0;
            break;
        }
        time[0] = 0;
        minutes = seconds / 60;
        hours = minutes / 60;
        days = hours / 24;
        if (seconds < 1) {
            if (i != 1)
                text = sub_3D7B0(994);
            else
                text = time;
        } else {
            if (days > 0)
                addPart(time, days, 995);
            if (hours > 0)
                addPart(time, hours % 24, 996);
            if (minutes > 0)
                addPart(time, minutes % 60, 997);
            addPart(time, seconds % 60, 998);
            text = time;
        }
        switch (i) {
        case 0:
            setText(1, text);
            break;
        case 1:
            setText(2, text);
            break;
        }
    }

    setNumber(8, totals->unk20);
    if (totals->unk20)
        sprintf(unk_523950[9].text, "%d %s", (int)((float)totals->unk24 / (float)totals->unk20 * 100.0f), sub_3D7B0(1015));
    else
        setText(9, sub_3D7B0(1011));
    statConvertDistance(totals->unk294, &distance);
    sprintf(unk_523950[3].text, "%.1f %s", distance, sub_3D7B0(1019));
    if (totals->unk0C > 0.0f) {
        float played = totals->unk0C * 0.00027777778f;

        sprintf(unk_523950[4].text, "%.1f %s", distance / played, sub_3D7B0(1022));
    } else
        setText(4, sub_3D7B0(1011));
    setNumber(5, totals->games);
    setNumber(6, totals->unk10);
    setNumber(7, totals->unk14);
    setNumber(17, totals->unk18);
    setNumber(18, totals->unk1C);
    setNumber(10, totals->unk38 + totals->unk3C);
    setNumber(11, totals->unk44);
    setNumber(12, totals->unk48);
    setNumber(13, totals->unk28C);
    setNumber(20, totals->unk284);
    unk_523950[14].text[0] = 0;
    unk_523950[19].text[0] = 0;
}

#define WIDEST(text) \
    width = textWidth(text); \
    if (width > widest) \
        widest = width

#define DRAW_TIME(label_, seconds_) \
    strcpy(label, sub_3D7B0(label_)); \
    strcat(label, ":"); \
    sub_42130(column - textWidth(label) - dword_7BA038, y, label, bright, fade); \
    sub_65040(value, (int)(dword_4E8CEC * (seconds_))); \
    if (!value[0]) \
        strcpy(value, sub_3D7B0(3731)); \
    sub_40AD0(value, rect->x1 - right, 0); \
    sub_42130(right, y, value, dim, fade); \
    textSetScale(1.0f, 1.0f, 1.0f)

/* the statistics and the times of the levels; returns the width of the widest line and sets the height of the menu. The times are drawn
   even when only the width is wanted. */
static float sub_2CD7D0(Menu *menu, Rect *rect, int draw)
{
    int middle = (int)((rect->x0 + rect->x1) * 0.5f);
    float y = rect->y0 - menu->scrollNow * dword_7BA188;
    float top = y;
    float widest = 0.0f;
    int step = (int)(dword_7BA188 * 4.0f);
    int first = 0;
    unsigned int fade = FADE(menu->alpha * 127.0f);
    unsigned int bright = FADE(menu->alpha * 127.0f) | 0x64647F00;
    unsigned int dim = FADE(menu->alpha * 127.0f) | 0x32327F00;
    float width, column, right;
    char *text;
    int i, x;

    if (draw) {
        sub_1A010((int)rect->x0, (int)(rect->y0 + 4.0f), (int)rect->x1, (int)(rect->y1 + 1.0f));
        sub_19D70(1);
    }
    y += (float)step;
    if (sub_69900(frontVars.profile)->unk000 < 1)
        first = 1;
    for (i = first; i < 21; i++) {
        textSetFont(21);
        if (!unk_523950[i].text[0]) {
            if (i != 2) {
                y += (float)step;
                text = textToUpper(sub_3D7B0(unk_523950[i].name));
                WIDEST(text);
                if (draw)
                    sub_42130((float)middle - width * 0.5f, y, text, bright, fade);
                y += flt_7E7264 * 1.5f;
            }
        } else {
            text = sub_3D7B0(unk_523950[i].name);
            WIDEST(text);
            if (draw)
                sub_42130((float)middle - width * 0.5f, y, text, bright, fade);
            y += flt_7E7264 * 1.1f;
            textSetFont(18);
            WIDEST(unk_523950[i].text);
            x = (int)((float)middle - width * 0.5f);
            if (draw) {
                if (unk_523950[i].medal >= 0 && sub_69900(frontVars.profile)->totals.medals[unk_523950[i].medal]) {
                    sub_2BF650(3, x - 32, (int)y, (int)(dword_4C0460 * 16.0f), 16, menu->alpha);
                    sub_19D70(1);
                    sub_42130((float)x, y, unk_523950[i].text, sub_664E0(3, menu->alpha), fade);
                } else {
                    sub_42130((float)x, y, unk_523950[i].text, dim, fade);
                }
            }
            y += flt_7E7264 * 1.25f;
        }
    }
    column = (rect->x1 - rect->x0) * 0.4f + rect->x0;
    right = dword_7BA038 + column;
    for (i = 0; i < 13; i++) {
        if (levelFinished(i, 0, 1, 0)) {
            TimeCheck *times = sub_69980(frontVars.profile, i);
            char label[128], value[32];

            text = textToUpper(sub_3D7B0(word_4D1AC0[i].nameId));
            WIDEST(text);
            if (draw)
                sub_42130((float)middle - width * 0.5f, y, text, bright, fade);
            y += flt_7E7264 * 1.2f;
            DRAW_TIME(981, times->best[0]);
            y += flt_7E7264;
            DRAW_TIME(982, times->best[1]);
            y += flt_7E7264;
            DRAW_TIME(983, times->best[2]);
            y += flt_7E7264 * 1.5f;
        }
    }
    menu->height = absFloat(y - top) * dword_7BA030;
    return widest;
}

static void sub_2CDFD0(Menu *menu, MenuItem *item, Rect *rect)
{
    sub_2CD7D0(menu, rect, 1);
}

/* the page with the statistics of a profile, as wide as its widest line */
void sub_2CDFF0(Menu *menu)
{
    Rect rect;
    float width;

    rect.x0 = rect.y0 = rect.x1 = rect.y1 = 0.0f;
    width = sub_2CD7D0(menu, &rect, 0) * dword_7BA18C + 15.0f;
    sub_75B70(0x200C, sub_3D7B0(866), width, 0, 0);
    menu->unk218 = 8;
    sub_79D60(sub_69720(frontVars.profile), -1, 0x4604, 2.0f, 0, 0);
    sub_79710(1);
    menu->unk6C = menu->unk68 + 2.0f;
    sub_793E0(1, 50.0f, sub_2CDFD0);
    menu->unk70 = menu->unk6C + 50.0f;
    sub_771D0(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 2, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
}

/* how many medals have been won, at the right */
void sub_2CE160(Menu *menu, MenuItem *item, Rect *rect)
{
    unsigned int colour = FADE(menu->alpha * 127.0f) | 0x64646400;
    int right = (int)(rect->x1 - dword_7BA038 * 5.0f);
    int count = sub_2CE120();
    char text[32];

    textSetFont(menu->style->font);
    sub_19D70(1);
    if (count == NUM_MEDALS)
        sprintf(text, "%i/%i", count, NUM_MEDALS);
    else
        sprintf(text, "%i", count);
    sub_41DC0((float)right - textWidth(text), item->textX * dword_7BA188 + rect->y0, text, colour);
}

/* the names of the medals */
void sub_2CE250(Menu *menu, MenuItem *item, Rect *rect)
{
    int x = (int)(dword_7BA038 * 5.0f + rect->x0);
    float y = rect->y0 - menu->scrollNow * dword_7BA188;
    float top = y;
    int step = (int)(dword_7BA188 * 5.0f);
    unsigned int shadow = FADE(menu->alpha * 127.0f);
    unsigned int colour = shadow | 0x64646400;
    int i, count;

    textSetFont(21);
    sub_19D70(1);
    y += 5.0f;
    sub_1A010((int)rect->x0, (int)(rect->y0 + 4.0f), (int)rect->x1, (int)(rect->y1 + 1.0f));
    count = 0;
    for (i = 0; i < NUM_MEDALS; i++) {
        if (sub_69900(frontVars.profile)->totals.medals[i]) {
            sub_42130((float)x, y, sub_3D7B0(word_513DE8[i]), colour, shadow);
            count++;
            y += (float)step;
        }
    }
    if (!count) {
        char *text = textToUpper(sub_3D7B0(1208));
        float middle = (rect->x1 - rect->x0) * 0.5f + rect->x0;

        y = (float)step + rect->y0;
        textSetFont(menu->style->font);
        sub_42130(middle - textWidth(text) * 0.5f, y, text, colour, shadow);
        menu->scrollNow = 0.0f;
    } else {
        menu->height = absFloat(y - top) * dword_7BA030;
    }
}
