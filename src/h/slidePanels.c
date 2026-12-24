/* the panels of the map maker that slide in from the edges of the screen, and the icons at its top; 0x334EB0 - 0x335D08. Names are guesses */
#include <math.h>
#include <string.h>
#include "editor.h"
#include "draw.h"
#include "maths.h"
#include "texture.h"
#include "game.h"
#include "slidePanel.h"
#include "menu.h"
#include "uicalls.h"
#include "mapcalls.h"


#define MESSAGE 9               /* the last one shows a text and fades */

static char  byte_765B20[128];      /* text of the message */
static float dword_765BA0;
static int   dword_765BA4;          /* its kind, -1 none */
static int   dword_765BF8;
static struct { float x0, y0, x1, y1; } dword_765BA8[5], dword_765BFC, dword_765C10;    /* the icons, and the arrows on both sides of them */
static int   dword_765C0C;          /* they have been drawn */
float sub_311BA0(int);
extern int   dword_52EAE4[5];         /* pictures of the icons */
extern float dword_52EAF8[5], dword_52EB0C[5];     /* their widths, and the sizes they are drawn in */

#define SINE(angle) dword_7A38A0[(int)((angle) * 325.94931f + 0.5f) & 0x7FF]

void  sub_335D10(int panel, float x, float y, float width, float height, float alpha, int gapLeft, int gapRight, char *title);
void  sub_819F0(int x0, int y0, int x1, int y1, int cell, int alpha);
void  sub_319FC0(float x0, float y0, float x1, float y1);
char *sub_3365D0(void);
char *sub_3365E0(void);

static __inline void panelPlace(int i, float fromX, float fromY, float toX, float toY, float awayX, float awayY, float width, float height)
{
    SlidePanel *p = &unk_778A00[i];
    p->state = 0;
    p->fromX = fromX;
    p->fromY = fromY;
    p->toX = toX;
    p->toY = toY;
    p->awayX = awayX;
    p->awayY = awayY;
    p->width = width;
    p->height = height;
    p->gapLeft = 0;
    p->gapRight = 0;
    p->shown = 0;
    p->time = 0.0f;
    p->length = 1.0f;
}

#define UNITS(n) ((n) * dword_7BA038)                   /* a width that follows the size of the text */
#define FROM_RIGHT(width) (dword_4E8CF0 - width)

/* where the panels come from, where they stay and where they go, all of them away */
void sub_334EB0(void)
{
    float height = dword_7BA188 * 6.0f;
    float top = (float)sub_22B90() + dword_7BA188 * 0.1f;
    float bottom = (float)(dword_4E8CF4 - sub_22B90()) - dword_7BA188 * 6.0f;
    float width0 = dword_7BA038 * 60.0f + dword_7BA180;
    float width1 = dword_7BA038 * 60.0f + dword_7BA180;
    float width2 = dword_7BA038 * 55.0f + dword_7BA180;
    float width9 = dword_7BA038 * 55.0f + dword_7BA180;
    float width7 = dword_7BA038 * 20.0f;
    float width4 = dword_7BA038 * 20.0f + dword_7BA180;
    float width5 = dword_7BA038 * 75.0f + dword_7BA180;
    float width3 = dword_7BA038 * 40.0f + dword_7BA180;

    panelPlace(0, dword_4E8CF0, top, FROM_RIGHT(width0), top, FROM_RIGHT(width0), 0.0f - height, width0, height);
    panelPlace(1, dword_4E8CF0, bottom, FROM_RIGHT(width1), bottom, FROM_RIGHT(width1), dword_4E8CF4, width1, height);
    panelPlace(2, 0.0f - width2, top, 0.0f, top, 0.0f, 0.0f - height, width2, height);
    panelPlace(3, dword_4E8CF0, top, FROM_RIGHT(width3), top, FROM_RIGHT(width3), 0.0f - height, width3, height);
    panelPlace(4, dword_4E8CF0, top, FROM_RIGHT(width4), top, FROM_RIGHT(width4), 0.0f - height, width4, height);
    panelPlace(5, 0.0f - width5, bottom, 0.0f, bottom, 0.0f, dword_4E8CF4, width5, height);
    panelPlace(MESSAGE, 0.0f, bottom, 0.0f, bottom, 0.0f, bottom, width9, height);
    panelPlace(6, dword_4E8CF0, top, FROM_RIGHT(width4), top, FROM_RIGHT(width4), 0.0f - height, width4, height);
    panelPlace(7, 0.0f - width7, bottom - dword_7BA038 * 2.0f, 0.0f, bottom - dword_7BA038 * 2.0f, 0.0f, 0.0f - height, width7, height);
    panelPlace(8, FROM_RIGHT(UNITS(sub_311BA0(g_language))), -1.0f, 0.0f, -1.0f, FROM_RIGHT(UNITS(sub_311BA0(g_language))), 0.0f - height, -1.0f, height);
    dword_765C0C = 0;
    dword_765BA0 = 0.0f;
}

/* one step of a panel */
static void sub_335500(int i)
{
    SlidePanel *p = &unk_778A00[i];
    float dt = (1.0f / dword_4E8CEC) * dword_4E7948;
    if (i == MESSAGE) {
        if (p->state == 1) {
            p->time += dt;
            if (p->time > p->length)
                p->time = p->length;
        } else {
            p->time -= dt;
            if (p->time < 0.0f) {
                p->time = 0.0f;
                p->state = 0;
            }
        }
        p->x = p->toX;
        p->y = p->toY;
        p->alpha = p->time / p->length;
    } else {
        p->time += dt;
        if (p->time >= p->length) {
            p->time = p->length;
            if (p->state == 2) {
                p->state = 0;
                p->part = 0.0f;
                goto edges;
            }
        }
        if (p->state == 1) {
            float s;
            if (p->time <= 0.0f)
                p->part = 0.0f;
            else
                p->part = p->time / p->length;
            s = (float)sqrt(p->part);
            p->alpha = (p->part + 1.0f) * 0.5f;
            p->x = (p->toX - p->fromX) * s + p->fromX;
            p->y = (p->toY - p->fromY) * s + p->fromY;
        } else if (p->state == 2) {
            float s;
            p->part = 1.0f - p->time / p->length;
            s = (float)sqrt(p->part);
            p->x = (p->toX - p->awayX) * s + p->awayX;
            p->y = (p->toY - p->awayY) * s + p->awayY;
            p->alpha = s * 0.7f;
        }
    }
edges:
    p->gapLeft = p->toX > 0.0f;
    p->gapRight = p->width + p->toX < dword_4E8CF0;
}

static __forceinline int panelStep(int i)
{
    SlidePanel *p = &unk_778A00[i];
    if (p->state) {
        sub_335500(i);
        if (p->state && (p->state != 1 || p->time >= 0.0f))
            return 1;
    }
    return 0;
}

void sub_3356A0(void)
{
    int i;
    for (i = 0; i < 10; i++)
        unk_778A00[i].shown = panelStep(i);
}

/* a panel comes */
void sub_3356F0(int panel)
{
    SlidePanel *p = &unk_778A00[panel];
    if (p->state == 0) {
        p->time = -0.15f;
        p->length = 0.3f;
        p->part = 0.0f;
        p->state = 1;
    } else {
        if (p->state == 2) {
            if (p->part < 0.3f) {
                p->time = 0.0f;
                p->length = 0.3f;
                p->part = 0.0f;
            } else {
                p->time = 0.3f;
                p->length = 0.3f;
                p->part = 1.0f;
            }
        }
        p->state = 1;
    }
    sub_335500(panel);
}

void sub_335790(void)
{
    unk_778A00[MESSAGE].state = 0;
    unk_778A00[MESSAGE].time = 0.0f;
}

/* shows a message, or lets it fade when there is no text */
void sub_3357B0(char *text, int a, int type, int b)
{
    if (text) {
        unk_778A00[MESSAGE].state = 1;
        unk_778A00[MESSAGE].length = 0.5f;
        strncpy(byte_765B20, text, 127);
        dword_765BF8 = b;
        dword_765BA4 = type;
        if (type == -1)
            unk_778A00[MESSAGE].width = dword_7BA038 * 55.0f + dword_7BA180;
        else
            unk_778A00[MESSAGE].width = dword_7BA038 * 60.0f + dword_7BA180;
    } else
        unk_778A00[MESSAGE].state = 2;
}

/* a panel goes */
void sub_335840(int panel)
{
    SlidePanel *p = &unk_778A00[panel];
    if (p->state == 1) {
        p->time = 0.0f;
        p->length = 0.15f;
        p->part = 1.0f;
        p->state = 2;
    }
}

/* the icon at a place of the screen, -1 none */
int sub_335890(float x, float y)
{
    int count = (dword_7844A8->gameMode != 0) * 2 + 3;
    int i;
    if (dword_765C0C)
        for (i = 0; i < count; i++)
            if (x >= dword_765BA8[i].x0 && x <= dword_765BA8[i].x1 && y >= dword_765BA8[i].y0 && y <= dword_765BA8[i].y1)
                return i;
    return -1;
}

/* the arrow at a place of the screen: -1 the left one, 1 the right one */
int sub_335900(float x, float y)
{
    if (dword_765C0C) {
        if (x >= dword_765BFC.x0 && x <= dword_765BFC.x1 && y >= dword_765BFC.y0 && y <= dword_765BFC.y1)
            return -1;
        if (x >= dword_765C10.x0 && x <= dword_765C10.x1 && y >= dword_765C10.y0 && y <= dword_765C10.y1)
            return 1;
    }
    return 0;
}

/* a wave between 0 and 1 */
static __inline float wave(float angle)
{
    return ((SINE((angle)) + 1.0f) * 0.5f);
}

/* The icons at the top of the screen with an arrow on both sides; the one of the present screen glows */
void sub_335980(float x, float y, float alpha)
{
    int count = (dword_7844A8->gameMode != 0) * 2 + 3;
    float size = dword_7BA038 * 6.0f;
    float middle = size * 0.5f + y;
    float width = dword_7BA038 * 4.0f;
    float height = dword_7BA038 * 3.5f;
    unsigned int light = alpha * 127.0f;
    unsigned int colour = (light & 0xFF) | 0x7D6EA500;
    float top, bottom;
    int i;
    sub_19D70(1);
    top = middle - height * 0.5f;
    dword_765BFC.y0 = top;
    dword_765BFC.x0 = x;
    dword_765BFC.x1 = width + x;
    bottom = height * 0.5f + middle;
    dword_765BFC.y1 = bottom;
    sub_81CE0(x, top, width + x, bottom, 20, colour);
    x += width;
    dword_765C0C = 1;
    for (i = 0; i < count; i++) {
        int id = texGetId(dword_52EAE4[i]);
        int w = g_texTable->info[id].width << 4, h = g_texTable->info[id].height << 4;
        int c = (light & 0xFF) | 0x7D6EA500;
        float scale = 0.95f;
        float wide, high, at, x0, y0, x1, y1;
        if (i == dword_7844A8->screen) {
            float phase = (dword_7DE318 % 60) * 0.016666668f;
            float glow = wave((phase * 6.2831855f)) * 0.9f;
            c = sub_154D50(c, (light & 0xFF) | 0xB4AAB400, glow);
            scale = 1.14f;
        }
        wide = dword_52EB0C[i] * scale * size;
        high = dword_52EB0C[i] * scale * size;
        at = dword_52EAF8[i] * size * 0.5f + x;
        x0 = at - wide * 0.5f;
        x1 = wide * 0.5f + at;
        y0 = middle - high * 0.5f;
        y1 = high * 0.5f + middle;
        dword_765BA8[i].x0 = x0;
        dword_765BA8[i].y0 = y0;
        dword_765BA8[i].x1 = x1;
        dword_765BA8[i].y1 = y1;
        sub_1ED50(id);
        sub_1F090((int)x0, (int)y0, (int)x1, (int)y1, 0, 0, w, h, c);
        x += dword_52EAF8[i] * size;
    }
    x += dword_7BA038;
    dword_765C10.x0 = x;
    dword_765C10.y0 = top;
    dword_765C10.x1 = width + x;
    dword_765C10.y1 = bottom;
    sub_81CE0(x, top, width + x, bottom, 21, colour);
}

#define TEX_W(id) (g_texTable->info[id].width << 4)
#define TEX_H(id) (g_texTable->info[id].height << 4)

/* a panel with its edges and what stands on it. Panel -1 shows the text that is passed */
void sub_335D10(int panel, float x, float y, float width, float height, float alpha, int gapLeft, int gapRight, char *title)
{
    SlidePanel *p = &unk_778A00[panel];
    unsigned int light = (unsigned int)(alpha * 128.0f);
    unsigned int colour = colourScaleAlpha(0x7F7F7F7F, alpha);
    unsigned int back = colourScaleAlpha(0x645F877F, alpha);
    int shadow = light & 0xFF;

    sub_19D70(1);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    if (panel != 7) {
        float edge = dword_7BA038 * 3.9f + dword_7BA180;
        int left = texGetId(1013);
        int middle = texGetId(1015);
        int right = texGetId(1014);
        float at, room;
        y += 2.0f;
        at = x;
        room = width;
        if (gapLeft) {
            at = x + edge;
            room = width - edge;
            sub_1ED50(left);
            sub_1F090((int)x, (int)y, (int)at, (int)(y + height), 0, 0, TEX_W(left), TEX_H(left), back);
        }
        if (gapRight) {
            room -= edge;
            sub_1ED50(right);
            sub_1F090((int)(x + width - edge), (int)y, (int)(x + width), (int)(y + height), 0, 0, TEX_W(right), TEX_H(right), back);
        }
        sub_1ED50(middle);
        sub_1F090((int)at, (int)y, (int)(room + at), (int)(y + height), 0, 0, TEX_W(middle), TEX_H(middle), back);
        y -= 2.0f;
    }
    textSetFont(5);
    switch (panel) {
    case -1:
        if (title)
            sub_42130(dword_7BA038 * 5.0f + x, height * 0.2f + y, title, colour, shadow);
        break;
    case 0: {
        Menu *menu = sub_774B0();
        char *text = sub_3D7B0(875);
        float margin;
        if ((menu->unk218 & 4) && menu->title && (menu->flags & 0x800))
            text = menu->title;
        margin = textWidth(text) > width ? dword_7BA038 : dword_7BA038 * 5.0f;
        sub_40A40(text, width - margin * 2.0f, 0, 1);
        sub_42130(margin + x, height * 0.2f + y, text, colour, shadow);
        textSetScale(1.0f, 1.0f, 1.0f);
        break;
    }
    case 2: {
        Menu *menu = sub_774B0();
        if ((menu->unk218 & 4) && menu->title && (menu->flags & 0x400))
            sub_42130(dword_7BA038 * 5.0f + x, height * 0.2f + y, menu->title, colour, shadow);
        else {
            char *text = sub_3D7B0(dword_52CD78[dword_7844A8->screen].name);
            sub_42130(dword_7BA038 * 5.0f + x, height * 0.2f + y, text, colour, shadow);
        }
        break;
    }
    case MESSAGE: {
        float left = dword_7BA038 * 5.0f;
        float right = p->width + x - dword_7BA038;
        float picture = dword_7BA038 * 8.64f;
        float button = dword_7BA038 * 4.0f;
        float room = p->width - left * 1.7f;
        if (dword_765BF8) {
            char text[8];
            float line = height * 0.2f + y;
            float end = right - button;
            sub_319FC0(end, line, right, height * 0.9f + y);
            sub_42D10(12, text);
            end -= button;
            sub_41DC0(end, line, text, colour);
            room = end - left * 1.5f;
        } else if (dword_765BA4 >= 0) {
            float rect[4];
            unsigned int look = word_524F58[dword_765BA4].unk04;
            float end = right - picture;
            rect[0] = end;
            rect[2] = right;
            rect[1] = (height - dword_7BA188 * 10.799999f) * 0.5f + y;
            rect[3] = dword_7BA188 * 10.799999f + rect[1];
            sub_315E50(alpha, 2, rect, sub_315D20(dword_765BA4), look, 127, 0);
            room = end - left * 1.5f;
        }
        sub_40AD0(byte_765B20, room, 0);
        sub_42130(left + x, height * 0.2f + y, byte_765B20, colour, shadow);
        textSetScale(1.0f, 1.0f, 1.0f);
        break;
    }
    case 4: {
        char *text = sub_3D7B0(2734);
        int line = (int)(height * 0.3f + y);
        sub_819F0((int)(dword_7BA038 * 2.0f + x), line - 5, (int)(dword_7BA038 * 5.1f + x), line + 17, 5, light);
        sub_41DC0(dword_7BA038 * 5.1f + x, line, text, colour);
        break;
    }
    case 6: {
        char *text = sub_3D7B0(2744);
        int line = (int)(height * 0.3f + y);
        sub_819F0((int)(dword_7BA038 * 2.0f + x), line - 5, (int)(dword_7BA038 * 5.1f + x), line + 17, 4, light);
        sub_41DC0(dword_7BA038 * 5.1f + x, line, text, colour);
        break;
    }
    case 8: {                       /* what can be undone or done again, see sub_3370D0 */
        void *def = sub_311BB0();
        Menu *focused = menuGetFocused(dword_7BA260[dword_7BA9E0].root);
        char *text = 0;
        Menu *menu = focused->def == def ? focused : focused->parent;
        if (menu && menu->list) {
            if (sub_311A80(menu->item))
                text = sub_3365D0();
            if (sub_311A90(menu->item))
                text = sub_3365E0();
            if (text)
                sub_41DC0(dword_7BA038 * 1.2f + x, dword_7BA188 * 1.2f + y, text, colour);
        }
        break;
    }
    }
}

/* draws a panel when it is shown; the third holds the icons */
void sub_336570(int i)
{
    SlidePanel *p = &unk_778A00[i];
    if (p->shown) {
        if (i == 3)
            sub_335980(p->x, p->y, p->alpha);
        else
            sub_335D10(i, p->x, p->y, p->width, p->height, p->alpha, p->gapLeft, p->gapRight, 0);
    }
}
