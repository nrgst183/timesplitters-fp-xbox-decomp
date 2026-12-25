#include "widget.h"
#include "model.h"
#include "draw.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "actors.h"
#include "menu.h"
#include "level.h"
#include "random.h"
#include "game.h"
#include "text.h"
#include "weapons.h"
#include "texture.h"
#include "rooms.h"
#include "net.h"

#include <string.h>
#include <math.h>
#include "hud.h"
#include "uicalls.h"
#include "worldcalls.h"

void sub_370DD0(struct CameraPanel *panel);

static int dword_76C26C;                    /* next texture */

static ScreenSet *dword_76C274;


static Prop *dword_76C27C[2];             /* the screen each player is using, by Player.controller */
static int  dword_76C284;
static ScreenState *dword_76C270;    /* 8 of them */

void sub_371820(void);
void sub_36C440(void);

void sub_36CC10(ScreenItem *item, void (*draw)(ScreenState *, ScreenItem *), void (*update)(ScreenState *, ScreenItem *, int, Vec3 *), void (*closed)(void))
{
    item->draw = draw;
    item->update = update;
    item->closed = closed;
}

void sub_36CC30(ScreenItem *item, unsigned int flags)
{
    item->flags = flags;
}

void sub_36CC40(ScreenIcon *icon, float x, float y, int unk08, int unk0C, int unk10)
{
    icon->x = x;
    icon->y = y;
    icon->unk08 = unk08;
    icon->unk0C = unk0C;
    icon->unk10 = unk10;
    icon->alpha = dword_76C274->style->colour;
}

void sub_36CDB0(void)
{
    if (dword_79094C == 6 || dword_79094C == 17 || dword_79094C == 22) {
        dword_76C270 = memAlloc(0xAC0, 1);
        sub_371820();
    }
    sub_36CD30();
}

void sub_36CEA0(int value)
{
    dword_76C284 = value;
}

int sub_36CEB0(ScreenState *screen)
{
    int i;

    if (screen)
        for (i = 0; i < 2; i++)
            if (dword_76C27C[i] && dword_76C27C[i]->screen == screen)
                return 1;
    return 0;
}

ScreenItem *sub_36CEE0(ScreenState *screen, int item)
{
    return &dword_76C274->items[screen->items[item]];
}

Prop *sub_36CF00(Player *player)
{
    return dword_76C27C[player->controller];
}

void sub_36CF70(ScreenItem *item)
{
    item->flags &= ~2;
    if (item->closed)
        item->closed();
}

int sub_36CF90(void)
{
    return dword_76C274->style->unk10;
}

ScreenSet *sub_36CFA0(void)
{
    return dword_76C274;
}

void sub_36CFB0(void)
{
    sub_1A010(0, 0, 255, 255);
}

int sub_36D380(void)
{
    SoundRequest sound;
    int id = syncRand() % 3 + 5483;

    sub_45390(&sound);
    sound.id = id;
    return sub_45820(&sound);
}

int sub_36DBD0(ScreenState *screen)
{
    return screen->unk20 > 2000 && dword_76C274->style->unk48;
}

int sub_36E400(ScreenState *screen, int item)
{
    return (dword_76C274->items[screen->items[item]].flags >> 1) & 1;
}

void sub_36E430(void)
{
    dword_76C26C = 0;
}

void sub_36E440(ScreenState *screen)
{
    screen->delay = (int)((float)dword_4E8CEC * dword_76C274->style->delay);
}

float sub_36E5D0(ScrollBar *bar)
{
    return (1.0f - bar->pos) * bar->first + bar->pos * bar->last;
}

void sub_36E7B0(ScreenState *screen)
{
    screen->unk20 = 0;
}

void sub_36E7C0(ScreenState *screen, int *result)
{
    sub_1EFB0(0, 0, 256, 256, 255);
    *result = -1;
}

void sub_36E970(ScreenToggle *toggle, int on, int active)
{
    toggle->on = on;
    toggle->active = active;
}

void sub_36EC90(ScreenButton *button, int active)
{
    button->active = active;
}

static ScreenItem *dword_76C290;            /* the item that is made, drawn or in front */
static int  dword_76C254;                   /* screens in use */
static int  dword_76C25C[3];                /* textures drawn to */
static int *dword_76C278;                   /* the texts whose place is known, sub_36D0A0 */
static int  dword_76C294;                   /* ticks until the item just opened is open */
static ScreenItem *dword_76C28C;            /* that item */
static ScreenState *dword_76C298;           /* and its screen */
static int  dword_547808 = -1000;
void debugNull();

/* a new item on a screen */
void sub_36CB50(ScreenItem *items, ScreenState *screen, int n, float x0, float y0, float x1, float y1, int unk10, ScreenIcon *icons, int numIcons)
{
    ScreenItem *item = &items[dword_76C274->numItems];

    item->unk10 = unk10;
    item->x0 = x0; item->x1 = x1; item->y0 = y0; item->y1 = y1;
    item->homeX0 = x0; item->homeX1 = x1; item->homeY0 = y0; item->homeY1 = y1;
    item->flags = 0;
    item->order = dword_76C274->numItems;
    item->icons = icons;
    item->numIcons = numIcons;
    item->draw = 0;
    item->update = 0;
    item->closed = 0;
    screen->items[n] = dword_76C274->numItems;
    screen->list[screen->numItems] = dword_76C274->numItems;
    screen->numItems++;
    dword_76C274->numItems++;
    dword_76C290 = item;
}

/* the item of a screen that is in front */
ScreenItem *sub_36CC80(ScreenState *screen)
{
    int best = -1;
    int found = -1;
    int i;

    for (i = 0; i < screen->numItems; i++)
        if (dword_76C274->items[screen->list[i]].order > best) {
            best = dword_76C274->items[screen->list[i]].order;
            found = screen->list[i];
        }
    return &dword_76C274->items[found];
}

/* the first screen a test accepts */
ScreenState *sub_36CCD0(int (*test)(ScreenState *, int), int value)
{
    int i;

    for (i = 0; i < dword_76C254; i++)
        if (test(&dword_76C270[i], value))
            return &dword_76C270[i];
    return 0;
}

/* no screen is in use yet */
void sub_36CD30(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);

    dword_76C284 = -1;
    dword_76C254 = 0;
    dword_76C274 = setup ? FIELD(ScreenSet *, setup, 0x118) : 0;
    if (dword_79094C == 6 || dword_79094C == 17 || dword_79094C == 22) {
        memset(dword_76C270, 0, 0xAC0);
        if (dword_76C274) {
            dword_76C274->numItems = 0;
            if (dword_76C274->style->unk48 && dword_76C274->style->unk48->reset)
                dword_76C274->style->unk48->reset();
        }
    }
}

void sub_36CDF0(void)
{
    int i;

    dword_547808 = -1000;
    debugNull();
    dword_76C278 = 0;
    dword_76C25C[0] = -1;
    dword_76C25C[1] = -1;
    dword_76C25C[2] = -1;
    dword_76C27C[0] = 0;
    dword_76C27C[1] = 0;
    dword_76C294 = 0;
    dword_76C28C = 0;
    dword_76C298 = 0;
    dword_76C26C = 0;
    if (dword_76C284 < 0)
        dword_76C284 = 0;
    for (i = 0; i < dword_76C284; i++)
        sub_185D0(256, 256, &dword_76C25C[i]);
    if (dword_76C274 && dword_76C274->start)
        dword_76C274->start();
}

/* a player leaves a screen */
void sub_36CF10(Prop *prop)
{
    if (prop) {
        ScreenState *screen = prop->screen;

        dword_76C27C[screen->player->controller] = 0;
        playerSetState(screen->player, 2);
        sub_CBCF0(screen->player->view, 0, screen->player->prop);
        sub_1B6650(screen->player->prop->chr);
    }
}

/* the texts of a screen go on by themselves, at the speed of their length */
static void sub_36D000(ScreenState *screen, Vec3 *pos)
{
    if (screen->texts && screen->texts[0]) {
        if (screen->line >= screen->texts[0])
            sub_46570(&screen->sound, 1.0f, 0.05f, pos);
        else {
            screen->lineTime += dword_4E794C * 0.2f / (strlen(sub_3D7B0(screen->texts[screen->line + 1])) + 1);
            if (screen->lineTime >= 1.0f) {
                screen->line++;
                screen->lineTime = 0.0f;
            }
        }
    }
}

static __inline int pictureOf(ScreenIcon *icon)
{
    if (icon && icon->unk08 >= 0)
        return icon->unk0C;
    return 0;
}

/* the picture beside the pointer comes and goes */
static void sub_36D5A0(ScreenState *screen)
{
    int picture;

    picture = pictureOf(screen->under);
    if (picture && !screen->picture)
            screen->picture = picture;
    if (screen->picture) {
        if (screen->picture == picture) {
            screen->pictureAlpha = (int)(screen->pictureAlpha + dword_4E794C * 16.0f);
            if (screen->pictureAlpha >= 127.0f)
                screen->pictureAlpha = 127;
        } else {
            screen->pictureAlpha = (int)(screen->pictureAlpha - dword_4E794C * 16.0f);
            if (screen->pictureAlpha < 0.0f) {
                screen->picture = 0;
                screen->pictureAlpha = 0;
            }
        }
    }
}

/* a picture around a point */
void sub_36D640(int x, int y, int texture, int alpha, float size)
{
    int id = texGetId(texture);

    sub_1ED50(id);
    sub_1B7B0(x - size, y - size, x + size, y + size, 0, g_texTable->info[id].height << 4, g_texTable->info[id].width << 4, 0,
        (dword_76C274->style->unk28 & 0xFFFFFF00) | alpha);
}

void sub_36D6E0(int x, int y, int texture, int colour, int size)
{
    int id = texGetId(texture);

    sub_1ED50(id);
    sub_1F090(x - size, y - size, x + size, y + size, 0, g_texTable->info[id].height << 4, g_texTable->info[id].width << 4, 0, colour);
}

/* the item in front when the pointer is on it */
ScreenItem *sub_36D9B0(ScreenState *screen)
{
    ScreenItem *item = dword_76C290;

    if (screen->x >= item->x0 && screen->x <= item->x1 && screen->y >= item->y0 - dword_76C274->style->titleHeight && screen->y <= item->y1)
        return item;
    return 0;
}

/* can the icon that is held be dropped here? */
static int sub_36DA00(ScreenState *screen)
{
    ScreenIcon *held = screen->held;
    int result = 0;

    if (held->unk10 >= 2 && screen->x >= dword_76C290->x0 && screen->x <= dword_76C290->x1
            && screen->y >= dword_76C290->y0 - dword_76C274->style->titleHeight && screen->y <= dword_76C290->y1 && held->unk10 >= 3) {
        result = 1;
        if (screen->under && held != screen->under)
            result = 0;
    }
    return result;
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* the pointer over a rectangle with a border */
void sub_36E020(int x0, int y0, int x1, int y1)
{
    sub_1EFB0(x0 + 1, y0 + 1, x1 - 1, y1 - 1, 20);
    sub_1B090(x0, y0, x1, y0, 0x50);
    sub_1B090(x0 + 1, y1, x1 + 1, y1, 0xFFFFFF3C);
    sub_1B090(x0, y0 + 1, x0, y1, 0x50);
    sub_1B090(x1, y0 + 1, x1, y1, 0xFFFFFF3C);
}

/* the same standing out */
void sub_36E090(int x0, int y0, int x1, int y1, int alpha)
{
    sub_1EFB0(x0 + 1, y0 + 1, x1 - 1, y1 - 1, alpha | 0xFFFFFF00);
    alpha += 60;
    sub_1B090(x0, y0, x1, y0, alpha | 0xFFFFFF00);
    sub_1B090(x0 + 1, y1, x1 + 1, y1, alpha & 0xFF);
    sub_1B090(x0, y0 + 1, x0, y1, alpha | 0xFFFFFF00);
    sub_1B090(x1, y0 + 1, x1, y1, alpha & 0xFF);
}

/* brings an item to the front */
int sub_36E3A0(ScreenState *screen, int n)
{
    ScreenItem *item = &dword_76C274->items[n];
    int order = item->order;
    int i;

    for (i = 0; i < dword_76C274->numItems; i++)
        if (dword_76C274->items[i].order > order)
            dword_76C274->items[i].order--;
    item->order = dword_76C274->numItems - 1;
    dword_76C290 = item;
    return item->order;
}

void sub_36E560(ScrollBar *bar)
{
    int y = (int)((1.0f - bar->pos) * bar->y0 + bar->y1 * bar->pos);

    sub_36E020(bar->x0, bar->y0, bar->x1, bar->y1 + bar->size);
    sub_36E090(bar->x0 + 2, y + 2, bar->x1 - 2, y + bar->size - 2, 70);
}

/* a bar that is filled in part */
void sub_36E870(int x0, int y0, int x1, int y1, float part, int alpha)
{
    sub_36E020(x0, y0, x1, y1);
    sub_36E090(x0 + 1, y0 + 1, x0 + (int)((x1 - x0) * part), y1 - 1, alpha);
}

/* the front item that can be used comes to the front of all */
void sub_36EE40(ScreenState *screen)
{
    unsigned int found = -1;
    int best = -1;
    int i;

    for (i = 0; i < screen->numItems; i++)
        if (dword_76C274->items[screen->list[i]].order > best && (dword_76C274->items[screen->list[i]].flags & 2)) {
            best = dword_76C274->items[screen->list[i]].order;
            found = screen->list[i];
        }
    if (best != -1)
        sub_36E3A0(screen, found);
}

/* opens an item; 1 when it was closed */
int sub_370530(ScreenState *screen, int n)
{
    ScreenItem *item = &dword_76C274->items[screen->items[n]];
    int flags = item->flags;

    screen->delay = (int)((float)dword_4E8CEC * dword_76C274->style->delay);
    item->flags |= 2;
    sub_36E3A0(screen, screen->items[n]);
    if (flags & 2)
        return 0;
    dword_76C294 = (int)((float)dword_4E8CEC * dword_76C274->style->delay);
    dword_76C298 = screen;
    dword_76C28C = item;
    return 1;
}

/* sound of pressing (1) or letting go of the button on a screen, by the model of the screen */
static int sub_36C8B0(int pressed, int model)
{
    switch (model) {
    case 489:
    case 490:
        return pressed ? 1483 : -1;
    case 917:
    case 929:
    case 1252:
    case 1258:
    case 1259:
    case 1275:
        return pressed ? 5479 : 5480;
    }
    return -1;
}

void sub_36C910(int model)
{
    sub_45590(sub_36C8B0(0, model));
    sub_45590(sub_36C8B0(1, model));
}

typedef struct ScreenFrame {
    int   fillAll;                  /* 0x00 the middle is drawn first, under the edges */
    int   titleLeft, titleRight, titleMiddle;   /* 0x04 */
    int   closeButton;              /* 0x10 */
    int   topLeft, topRight, bottomLeft, bottomRight;   /* 0x14 */
    int   top, bottom, left, right; /* 0x24 */
    int   middle;                   /* 0x34 */
} ScreenFrame;
ASSERT_SIZE(ScreenFrame, 56);
extern ScreenFrame dword_547798[2];

/* load the textures and sounds that the screens of the level need */
void sub_36C9D0(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i;

    dword_76C274 = setup ? FIELD(ScreenSet *, setup, 0x118) : 0;
    if (dword_76C274) {
        if (dword_76C274->load)
            dword_76C274->load();
        if (dword_76C274->style->frame) {
            ScreenFrame *frame = &dword_547798[dword_76C274->style->frame];

            texLoad(frame->titleLeft);
            texLoad(frame->titleRight);
            texLoad(frame->titleMiddle);
            texLoad(frame->closeButton);
            texLoad(frame->topLeft);
            texLoad(frame->topRight);
            texLoad(frame->bottomLeft);
            texLoad(frame->bottomRight);
            texLoad(frame->top);
            texLoad(frame->bottom);
            texLoad(frame->left);
            texLoad(frame->right);
            texLoad(frame->middle);
        }
        if (dword_76C274->style->background != -1)
            texLoad(dword_76C274->style->background);
        if (dword_76C274->style->unk0C != -1)
            texLoad(dword_76C274->style->unk0C);
        if (dword_76C274->style->unk48 && dword_76C274->style->unk48->load)
            dword_76C274->style->unk48->load();
        texLoad(907);
        texLoad(904);
        texLoad(905);
        texLoad(906);
        for (i = 0; i < 3; i++)
            sub_45590(5483 + i);
    }
    sub_370DD0(dword_76C274 ? dword_76C274->unk04 : 0);
}

/* is the item one of those the screen shows */
static __inline int isListed(ScreenState *screen, int item)
{
    int i;

    for (i = 0; i < screen->numItems; i++)
        if (screen->list[i] == item)
            return 1;
    return 0;
}

/* moves, closes and brings to the front the items under the pointer; event: 1 let go, 2 held, 3 pressed */
static void sub_36FD30(ScreenState *screen, int event)
{
    ScreenSet *set = dword_76C274;
    int raised = 0;
    int order, i;

    for (order = set->numItems - 1; order >= 0; order--) {
        for (i = 0; i < set->numItems; i++) {
            if (set->items[i].order == order && (set->items[i].flags & 2) && isListed(screen, i)) {
                ScreenItem *item = &set->items[i];

                switch (event) {
                case 1:
                    if (item->dragged)
                        item->dragged = 0;
                    break;
                case 2:
                    if (item->dragged) {
                        float dx = screen->x - item->dragX;
                        float dy = screen->y - item->dragY;
                        float x0 = item->x0 + dx;

                        if (x0 >= 0.0f) {
                            float x1 = item->x1 + dx;

                            if (x1 < 256.0f) {
                                float y0 = item->y0 + dy;

                                if (y0 > set->style->titleHeight) {
                                    float y1 = item->y1 + dy;

                                    if (y1 < 256.0f) {
                                        item->x0 = x0;
                                        item->x1 = x1;
                                        item->y0 = y0;
                                        item->y1 = y1;
                                    }
                                }
                            }
                        }
                        item->dragX = screen->x;
                        item->dragY = screen->y;
                    }
                    return;
                case 3: {
                    int height = set->style->titleHeight;
                    float right;

                    if (screen->x > item->x0 && screen->x < item->x1 && screen->y > item->y0 - height && screen->y < item->y1) {
                        sub_36E3A0(screen, i);
                        raised = 1;
                    }
                    right = item->x1 - 2.0f;
                    if (screen->x > right - height && screen->x < right && screen->y > item->y0 - set->style->titleHeight + 2.0f
                            && screen->y < item->y0 - 2.0f && !(item->flags & 1) && !(screen->kind->flags & 1)) {
                        sub_36CF70(item);
                        sub_36E440(screen);
                        sub_36EE40(screen);
                        return;
                    }
                    if (screen->x > item->x0 && screen->x < item->x1 && screen->y > item->y0 - set->style->titleHeight && screen->y < item->y0) {
                        item->dragX = screen->x;
                        item->dragY = screen->y;
                        item->dragged = 1;
                        return;
                    }
                    break;
                }
                }
            }
            if (raised)
                return;
        }
    }
}

/* clicks and drags the icons of a screen */
static void sub_36DA80(Prop *prop, int event)
{
    ScreenState *screen = prop->screen;

    switch (event) {
    case 3:
        screen->held = screen->under;
        break;
    case 2:
        if (screen->held && screen->held->unk10 >= 1) {
            screen->heldTime += dword_4E7944;
            if (screen->heldTime > 20)
                screen->heldTime = 20;
        }
        break;
    case 1:
        if (screen->held) {
            if (screen->heldTime < 20 && screen->held == screen->under) {
                if (dword_76C274->unk14)
                    dword_76C274->unk14(prop, screen->held->unk0C);
            } else if (screen->held->unk10 >= 2) {
                ScreenItem *item = sub_36D9B0(screen);

                if (sub_36DA00(screen)) {
                    screen->held->x = screen->x;
                    screen->held->y = screen->y;
                    if (screen->held->x < item->x0 + 18.0f)
                        screen->held->x = item->x0 + 18.0f;
                    if (screen->held->x > item->x1 - 18.0f)
                        screen->held->x = item->x1 - 18.0f;
                    if (screen->held->y < item->y0 + 18.0f)
                        screen->held->y = item->y0 + 18.0f;
                    if (screen->held->y > item->y1 - 18.0f)
                        screen->held->y = item->y1 - 18.0f;
                }
            }
            screen->held = 0;
        }
    case 0:
        screen->heldTime = 0;
        break;
    }
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

int  sub_371FD0(Prop *prop, int *pressed);
static int dword_76C288;                    /* wait until the button is let go */

/* one tick of a screen: pointer, button, items */
void sub_3700D0(Prop *prop)
{
    ScreenState *screen = prop->screen;
    Player *player = screen->player;
    int down = player && sub_42760(player->num) == player->controls.button[2];
    int event, i, j;

    if (dword_4E7944) {
        int pressed = 0;

        if (player && player->state != 0x80 && player->state != 0x8000 && !(screen->kind->flags & 4)) {
            if (!sub_371FD0(prop, &pressed) && prop == dword_76C27C[player->controller]) {
                float dx = sub_42970(player->num, 1);
                float dy = sub_42970(player->num, 2);

                if (!(absf(dx) < 0.01f) || !(absf(dy) < 0.01f)) {
                    screen->x += (dword_4E794C * dx) * 6.0f;
                    screen->y -= (dword_4E794C * dy) * 6.0f;
                    screen->unk20 = 0;
                }
                if (screen->x < 4.0f)
                    screen->x = 4.0f;
                if (screen->x > 251.0f)
                    screen->x = 251.0f;
                if (screen->y < 4.0f)
                    screen->y = 4.0f;
                if (screen->y > 251.0f)
                    screen->y = 251.0f;
                pressed = down;
                if (dword_76C288) {
                    if (!down)
                        dword_76C288 = 0;
                    pressed = 0;
                }
            }
        }
        if (screen->pressed != pressed) {
            SoundRequest sound;
            int id = sub_36C8B0(pressed, prop->modelNum);

            sub_45390(&sound);
            sound.hasPos = 1;
            sound.id = id;
            sound.pos.x = prop->pos.x;
            sound.pos.y = prop->pos.y;
            sound.pos.z = prop->pos.z;
            sub_45820(&sound);
            event = pressed ? 3 : 1;
            screen->pressed = pressed;
        } else
            event = pressed ? 2 : 0;
        if (screen->unk20 > 2000 && dword_76C274->style->unk48) {
            void (*idle)(void) = dword_76C274->style->unk48->idle;

            if (idle && dword_547808 != dword_7DE318) {
                dword_547808 = dword_7DE318;
                idle();
            }
        }
        if (event) {
            if (screen->unk20 > 2000 && dword_76C274->style->unk48) {
                event = 0;
                if (prop == dword_76C27C[player->controller])
                    dword_76C288 = 1;
            }
            screen->unk20 = 0;
        }
        if (screen->kind->update)
            screen->kind->update(screen, event, &prop->pos);
        if (!screen->type || !sub_370D00(screen, event)) {
            for (i = 0; i < dword_76C274->numItems; i++) {
                if (dword_76C274->items[i].flags & 2)
                    for (j = 0; j < screen->numItems; j++)
                        if (screen->list[j] == i) {
                            if (dword_76C274->items[i].update)
                                dword_76C274->items[i].update(screen, &dword_76C274->items[i], event, &prop->pos);
                            break;
                        }
            }
            sub_36FD30(screen, event);
            sub_36D5A0(screen);
            sub_36D000(screen, &prop->pos);
            sub_36DA80(prop, event);
        }
    } else
        dword_76C288 = down;
    if (screen->unk20 < 0x7FFFFFFF - 100 && !(screen->flags & 1))
        screen->unk20 += dword_4E7944;
}

/* the button that closes: the open part of a menu, or the item in front, or the screen */
void sub_36EF80(void)
{
    Prop *prop = dword_76C27C[dword_7B0C7C->controller];
    ScreenState *screen = prop->screen;
    Player *player = screen->player;
    int buttons;

    buttons = padGetButtons(player->num);
    if (player->controls.button[3] == buttons && !(screen->kind->flags & 1)) {
        if (!(screen->kind->flags & 2) && prop->screen->type)
            sub_370D80(prop->screen, 0);
        else if (!(dword_76C290->flags & 1)) {
            dword_76C290->flags &= ~2;
            if (dword_76C290->closed)
                dword_76C290->closed();
            sub_36EE40(prop->screen);
        } else
            sub_36CF10(prop);
    }
}

static void sub_36E7F0(Prop *user, Prop *prop);

/* somebody sits down at a screen, when nobody is there */
void sub_36EEC0(Prop *prop, Prop *user)
{
    ScreenState *screen = prop->screen;
    Player *player;

    if (sub_36CEB0(screen))
        return;
    if (dword_76C274->enter && !dword_76C274->enter(prop, user))
        return;
    player = user->player;
    if (player->state == 2) {
        dword_76C288 = 1;
        playerSetState(player, 0x2000);
        screen->player = user->player;
        sub_36E7F0(user, prop);
        dword_76C27C[user->player->controller] = prop;
        if (screen->kind->entered)
            screen->kind->entered(prop);
        sub_1B6600(user->player->prop->chr);
        sub_36EE40(prop->screen);
    }
}

/* types and removes the text of a screen, letter by letter; 1 when it has been there for a while. pos is not used */
int sub_36D3C0(ScreenState *screen, int text, Vec3 *pos)
{
    int done = 0;
    int numTexts = screen->texts ? screen->texts[0] : 0;

    if (screen->line >= numTexts && screen->text != -1) {
        int length = strlen(sub_3D7B0(screen->text));
        int shown = (int)screen->typed - 5;

        if (shown < 0)
            shown = 0;
        else if (shown > length + 1)
            shown = length + 1;
        if (sub_36CEB0(screen) && !(dword_76C274->style->unk48 && screen->unk20 > 2000)) {
            if (shown != screen->numShown) {
                sub_36D380();
                screen->numShown = shown;
                screen->unk20 = 0;
            } else if (shown == 0)
                screen->text = text;
            else if (screen->typed > length + 10)
                done = 1;
            if (screen->text == text) {
                float amount = (syncRand() * 2.3283064e-10f) * dword_4E794C;

                screen->typed += amount * 0.2f;
            } else {
                float amount = (syncRand() * 2.3283064e-10f) * dword_4E794C;

                screen->typed -= amount * 0.2f;
            }
        }
    } else {
        screen->numShown = 0;
        screen->text = text;
    }
    return done;
}

/* the text that is typed, with a line behind it */
void sub_36D520(ScreenState *screen, float x, float y)
{
    char text[52];
    int old = textSetFont(27);

    if (screen->text >= 0) {
        int shown = screen->numShown;

        strcpy(text, sub_3D7B0(screen->text));
        text[shown + 1] = 0;
        text[shown] = '_';
        sub_41DC0(x, y, text, dword_76C274->style->unk10);
    }
    textSetFont(old);
}

/* the icon under the pointer, drawn in a special way; 1 when it is to be drawn as the others */
static int sub_36D740(int n, ScreenIcon *icon, ScreenState *screen)
{
    ScreenItem *item = &dword_76C274->items[n];
    float part = screen->underTime * 1.2f - 0.2f;

    if (part < 0.0f)
        return 1;
    switch (dword_76C274->style->underEffect) {
    case 0:
        return 1;
    case 1:
        sub_36D640((int)(item->x0 + icon->x), (int)(item->y0 + icon->y), icon->unk08, icon->alpha, 16.0f);
        sub_36D640((int)(item->x0 + icon->x), (int)(item->y0 + icon->y), icon->unk08, (int)(part * 127.0f), (1.0f - part) * 8.0f + 16.0f);
        return 0;
    case 3: {
        int alpha, old;

        sub_36D640((int)(item->x0 + icon->x), (int)(item->y0 + icon->y), icon->unk08, icon->alpha, 16.0f);
        old = sub_19D70(2);
        alpha = (int)(part * 80.0f);
        sub_36D640((int)(item->x0 + icon->x + 1.0f), (int)(item->y0 + icon->y), icon->unk08, alpha, 16.0f);
        sub_36D640((int)(item->x0 + icon->x - 1.0f), (int)(item->y0 + icon->y), icon->unk08, alpha, 16.0f);
        sub_36D640((int)(item->x0 + icon->x), (int)(item->y0 + icon->y + 1.0f), icon->unk08, alpha, 16.0f);
        sub_36D640((int)(item->x0 + icon->x), (int)(item->y0 + icon->y - 1.0f), icon->unk08, alpha, 16.0f);
        sub_19D70(old);
        return 0;
    }
    case 2:
        sub_36D640((int)(item->x0 + icon->x), (int)(item->y0 + icon->y), icon->unk08, icon->alpha, 16.0f - part * 4.0f);
        return 0;
    }
    return 1;
}

/* finds the icon under the pointer, in the item in front */
static void sub_36DC00(Prop *prop)
{
    ScreenState *screen = prop->screen;
    int numItems = screen->numItems;
    int x = (int)screen->x;
    int y = (int)screen->y;
    int overHeld = 0;
    ScreenIcon *old = screen->under;
    int i;

    if (numItems) {
        ScreenItem *item = sub_36CC80(screen);

        screen->under = 0;
        for (i = 0; i < item->numIcons; i++) {
            ScreenIcon *icon = &item->icons[i];
            float half = (float)(icon->unk08 < 0 ? 2 - icon->unk08 : 16);

            if (x >= item->icons[i].x + item->x0 - half && x < item->icons[i].x + item->x0 + half
                    && y >= item->icons[i].y + item->y0 - 16.0f && y < item->icons[i].y + item->y0 + 16.0f) {
                if (icon == screen->held)
                    overHeld = 1;
                else
                    screen->under = icon;
                if (dword_4E7944) {
                    item->icons[i].alpha += dword_76C274->style->litColour;
                    item->icons[i].alpha /= 2;
                }
            } else if (dword_4E7944) {
                item->icons[i].alpha += dword_76C274->style->colour;
                item->icons[i].alpha /= 2;
            }
        }
        if (overHeld && !screen->under)
            screen->under = screen->held;
        if (old != screen->under)
            screen->underTime = 1.0f;
        else
            for (i = 0; i < dword_4E7944; i++)
                screen->underTime *= dword_76C274->style->underFade;
    }
}

static float dword_76C29C;                  /* where the lines that run over a screen start */

/* the pointer, what is dragged, and the lines over the whole screen */
void sub_36E130(int pointer, ScreenState *screen, int oldBlend)
{
    int texture, width, height, y;

    if (screen->held && screen->heldTime >= 20) {
        sub_36D640((int)screen->x, (int)screen->y, screen->held->unk08, 40, 16.0f);
        if (!sub_36DA00(screen))
            sub_36D640((int)screen->x, (int)screen->y, 906, 128, 16.0f);
    }
    if (screen->player && screen->player->state != 0x80 && screen->player->state != 0x8000 && !(screen->kind->flags & 4) && pointer != -1) {
        int id = texGetId(pointer);

        sub_1ED50(id);
        sub_1F090((int)(screen->x - 2.0f), (int)(screen->y - 2.0f), (int)(screen->x + 14.0f), (int)(screen->y + 14.0f),
            0, g_texTable->info[id].height << 4, g_texTable->info[id].width << 4, 0, dword_76C274->style->unk28);
    }
    if (dword_76C274 && dword_76C274->style->shade) {
        sub_19D70(1);
        sub_1EFB0(0, 0, 256, 256, dword_76C274->style->shade);
    }
    texture = texGetId(291);
    width = g_texTable->info[texture].width;
    height = g_texTable->info[texture].height;
    sub_19D70(11);
    sub_1ED50(texture);
    for (y = (int)dword_76C29C; y < 255; y += height * 2)
        sub_1F090(0, y, 256, y + height * 2, 0, 0, width * 16, height * 16, (dword_7DE318 / 3) & 1 ? 5 : 8);
    dword_76C29C -= dword_4E7944;
    height *= 2;
    if (dword_76C29C <= -height)
        dword_76C29C += height;
    sub_1EDE0(-6, -1);
    sub_1ED60(1);
    sub_19650(oldBlend);
}

/* another kind of screen: its texts are typed from the start, or stand there at once */
void sub_36E460(ScreenState *screen, ScreenKind *kind, int *texts, Vec3 *pos, int atOnce)
{
    screen->texts = texts;
    screen->line = 0;
    screen->picture = 0;
    screen->pictureAlpha = 0;
    screen->under = 0;
    screen->kind = kind;
    screen->lineTime = 0.0f;
    screen->typed = 0.0f;
    screen->text = -1;
    screen->delay = (int)((float)dword_4E8CEC * dword_76C274->style->delay);
    sub_46570(&screen->sound, 1.0f, 0.2f, pos);
    if (kind->start)
        kind->start(screen, pos);
    if (screen->texts) {
        if (atOnce)
            screen->line = screen->texts[0];
        else {
            SoundRequest sound;
            int id = dword_76C274->style->sound;

            sub_45390(&sound);
            sound.hasPos = 1;
            sound.id = id;
            sound.pos.x = pos->x;
            sound.pos.y = pos->y;
            sound.pos.z = pos->z;
            screen->sound = sub_45820(&sound);
        }
    }
}

static __inline float clampf(float x, float lo, float hi)
{
    return MAX(lo, MIN(hi, x));
}

/* the pointer on a scroll bar; 1 when it is used, or when it is on a bar that cannot move */
int sub_36E5F0(ScreenState *screen, ScrollBar *bar, int event)
{
    if (bar->first >= bar->last) {
        if (screen->x >= bar->x0 && screen->y >= bar->y0 && screen->x <= bar->x1 && screen->y <= bar->y1 + bar->size)
            return 1;
        return 0;
    }
    switch (event) {
    case 3:
        if (screen->x >= bar->x0 && screen->y >= bar->y0 && screen->x <= bar->x1 && screen->y <= bar->y1 + bar->size) {
            bar->grip = screen->y - ((1.0f - bar->pos) * bar->y0 + bar->y1 * bar->pos);
            if (bar->grip < 0.0f) {
                bar->pos -= 0.01f;
                bar->grip = -1.0f;
            }
            if (bar->grip > bar->size) {
                bar->pos += 0.01f;
                bar->grip = -1.0f;
            }
            return 1;
        }
        break;
    case 2:
        if (bar->grip >= -0.5f) {
            bar->pos = (clampf(screen->y - bar->grip, (float)bar->y0, (float)bar->y1) - bar->y0) / (bar->y1 - bar->y0);
            return 1;
        }
        break;
    }
    bar->grip = -1.0f;
    return 0;
}

/* the camera of a player who starts to use a screen */
static void sub_36E7F0(Prop *user, Prop *prop)
{
    int i;

    for (i = 0; i < dword_76C274->numCameras; i++)
        if (dword_76C274->cameras[i].name == prop->name) {
            CameraDef *camera = &dword_76C274->cameras[i].camera;

            sub_CB450(user->player->view, camera, user);
            F32(camera, 0x20) = camera->pos.x;
            F32(camera, 0x24) = camera->pos.y;
            F32(camera, 0x28) = camera->pos.z;
            F32(camera, 0x50) = camera->rot.x;
            F32(camera, 0x54) = camera->rot.y;
            F32(camera, 0x58) = camera->rot.z;
            break;
        }
}

void sub_36E8C0(ScreenToggle *toggle, float *rect, int textOn, int textOff, void (*turnOn)(ScreenState *), void (*turnOff)(ScreenState *), int textureOn, int textureOff)
{
    int i;

    toggle->x0 = rect[0];
    toggle->x1 = rect[2];
    toggle->y0 = rect[1];
    toggle->y1 = rect[3];
    for (i = 0; i < 4; i++)
        toggle->home[i] = toggle->rect[i];
    toggle->textOn = textOn;
    toggle->textOff = textOff;
    toggle->turnOn = turnOn;
    toggle->turnOff = turnOff;
    toggle->textureOn = textureOn;
    toggle->textureOff = textureOff;
}

void sub_36E920(ScreenToggle *toggle, float dx, float dy)
{
    toggle->x0 = toggle->homeX0 + dx;
    toggle->x1 = toggle->homeX1 + dx;
    toggle->y0 = toggle->homeY0 + dy;
    toggle->y1 = toggle->homeY1 + dy;
}

void sub_36E990(ScreenToggle *toggle, ScreenState *screen, int event)
{
    if (!screen->type && event == 3 && toggle->active) {
        if (screen->x >= toggle->x0 && screen->y >= toggle->y0 && screen->x <= toggle->x1 && screen->y <= toggle->y1) {
            if (!toggle->on && toggle->turnOn)
                toggle->turnOn(screen);
            else if (toggle->on && toggle->turnOff)
                toggle->turnOff(screen);
        }
    }
}

void sub_36EA10(ScreenToggle *toggle)
{
    char *text;

    if (toggle->textureOn && toggle->textureOff) {
        int id, colour, width, height, w, h;

        text = toggle->on ? sub_3D7B0(toggle->textOn) : sub_3D7B0(toggle->textOff);
        id = toggle->on ? texGetId(toggle->textureOn) : texGetId(toggle->textureOff);
        colour = toggle->active ? 0x7F7F7F80 : 0x3C3C3C3C;
        width = (int)textWidth(text);
        w = (int)(toggle->x1 - toggle->x0);
        height = (int)textHeight(text);
        h = (int)(toggle->y1 - toggle->y0);
        sub_1ED50(id);
        sub_1B7B0(toggle->x0, toggle->y0, toggle->x1, toggle->y1, 0, g_texTable->info[id].height << 4, g_texTable->info[id].width << 4, 0, colour);
        sub_41DC0((w - width) * 0.5f + toggle->x0, (h - height) * 0.5f + toggle->y0, text, colour);
    } else {
        int width, height, w, h;

        text = toggle->on ? sub_3D7B0(toggle->textOn) : sub_3D7B0(toggle->textOff);
        width = (int)textWidth(text);
        w = (int)(toggle->x1 - toggle->x0);
        height = (int)textHeight(text);
        h = (int)(toggle->y1 - toggle->y0);
        sub_41DC0((w - width) * 0.5f + toggle->x0, (h - height) * 0.5f + toggle->y0, text, 0x7F7F7F80);
    }
}

void sub_36EBE0(ScreenButton *button, float *rect, int text, void (*callback)(ScreenState *), int texture)
{
    int i;

    button->x0 = rect[0];
    button->y0 = rect[1];
    button->x1 = rect[2];
    button->y1 = rect[3];
    button->texture = texGetId(texture);
    for (i = 0; i < 4; i++)
        button->home[i] = button->rect[i];
    button->text = text;
    button->callback = callback;
    button->active = 1;
}

void sub_36EC40(ScreenButton *button, float dx, float dy)
{
    button->x0 = button->homeX0 + dx;
    button->y0 = button->homeY0 + dy;
    button->x1 = button->homeX1 + dx;
    button->y1 = button->homeY1 + dy;
}

void sub_36ECA0(ScreenButton *button, ScreenState *screen, int event)
{
    if (!screen->type && event == 3 && button->active) {
        if (screen->x >= button->x0 && screen->y >= button->y0 && screen->x <= button->x1 && screen->y <= button->y1)
            if (button->callback)
                button->callback(screen);
    }
}

void sub_36ED00(ScreenButton *button)
{
    char *text = sub_3D7B0(button->text);
    int width = (int)textWidth(text);
    int w = (int)(button->x1 - button->x0);
    int height = (int)textHeight(text);
    int h = (int)(button->y1 - button->y0);
    float margin[2];
    int colour;

    if (button->texture) {
        int colour = button->active ? 0x7F7F7F80 : 0x7F7F7F28;

        sub_1ED50(button->texture);
        sub_1B7B0(button->x0, button->y0, button->x1, button->y1, 0, g_texTable->info[button->texture].height << 4,
            g_texTable->info[button->texture].width << 4, 0, colour);
    } else
        sub_36E090((int)button->x0, (int)button->y0, (int)button->x1, (int)button->y1, 70);
    margin[0] = (w - width) * 0.5f;
    margin[1] = (h - height) * 0.5f;
    if (button->active)
        colour = 0x7F7F7F80;
    else
        colour = 0x7F7F7F28;
    sub_41DC0(button->x0 + margin[0], button->y0 + margin[1], text, colour);
}

/* the button in the corner of an item that closes it */
void sub_36FFF0(ScreenState *screen, int event, ScreenItem *item)
{
    if (event == 3) {
        float right = item->x1 - 2.0f;
        float height = (float)dword_76C274->style->titleHeight;

        if (screen->x > right - height && screen->x < right && screen->y > item->y0 - height + 2.0f && screen->y < item->y0 - 2.0f
                && !(item->flags & 1) && !(screen->kind->flags & 1)) {
            if (screen->type)
                sub_370D80(screen, 0);
            else {
                sub_36CF70(item);
                sub_36E440(screen);
            }
            sub_36EE40(screen);
        }
    }
}

/* tells a player who uses the screen, or who looks at one that he could use, which button to press */
static void sub_36DDA0(Prop *prop)
{
    ScreenState *screen = prop->screen;
    Player *user = screen->player;
    int i;

    if (dword_4E7944 <= 0)
        return;
    if (user && sub_36CEB0(screen) && !(screen->kind->flags & 1)) {
        sub_1405B0(user->controller, user->controls.button[3], 5681);
        return;
    }
    if (!(prop->flags & 4) || (prop->flags & 0x80000000))
        return;
    for (i = sub_1CDAE0() - 1; i >= 0; i--) {
        Player *player = g_chrs[sub_356800(i)].prop->player;

        if ((!dword_76C274->enter || dword_76C274->enter(prop, player->prop)) && player->state == 2) {
            Prop *who = player->prop;
            float m[4][4];
            Vec3 eye, dir;
            Vec3 at;
            float distance;

            sub_153440(m, player->yaw * 0.017453292f);
            eye.x = player->unk0B4.x;
            eye.y = player->unk0B4.y;
            eye.z = player->unk0B4.z;
            at.x = prop->centre.x + prop->pos.x;
            at.y = prop->centre.y + prop->pos.y;
            at.z = prop->centre.z + prop->pos.z;
            dir.x = at.x - eye.x;
            dir.y = at.y - eye.y;
            dir.z = at.z - eye.z;
            distance = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
            if (distance <= prop->useDistanceSq) {
                float inv = 1.0f / MAX(0.00001f, (float)sqrt(distance));
                Vec3 part;      /* a guess, each value is read once: the original finishes x, y and z one after the other before it adds them (0x36DF56 to 0x36DF7E), but it does not show a vector.
                                   An array float part[3] gives every byte as well; three floats give 626 bytes for 629 and 7 other instructions; without the brackets below the products are grouped otherwise */

                part.x = (inv * dir.x) * m[2][0];
                part.y = (inv * dir.y) * m[2][1];
                part.z = (inv * dir.z) * m[2][2];
                if (part.x + part.y + part.z >= prop->useCosine) {
                    int whoFlags = who->flags;
                    int propFlags = prop->flags;
                    Prop *hit;

                    who->flags &= ~0x20;
                    prop->flags &= ~0x20;
                    hit = sub_88C60(who->roomNum, &eye, &dir, 0, 0, 0, 0, 0x2111070, 0, 0);
                    who->flags = whoFlags;
                    prop->flags = propFlags;
                    if (!hit)
                        sub_1405B0(player->controller, g_players[player->controller].controls.button[2], 6096);
                }
            }
        }
    }
}

/* the handler of a Prop with a screen, once in a tick */
void sub_370490(Prop *prop)
{
    ScreenState *screen = prop->screen;

    screen->delay -= dword_4E7944;
    if (screen->delay <= 0)
        screen->delay = 0;
    sub_3700D0(prop);
    sub_36DC00(prop);
    if (screen->player && !modelIsPlaying(screen->player->prop, 37))
        sub_5F460(screen->player->prop, 37, 0.33f, 1.0f);
    if (dword_76C294 > 0) {
        dword_76C294 -= dword_4E7944;
        if (dword_76C294 <= 0) {
            dword_76C294 = 0;
            dword_76C28C = 0;
            dword_76C298 = 0;
        }
    }
    sub_36DDA0(prop);
}

static int  dword_76C258, dword_76C268;     /* where the texts begin, */
static int  dword_76C250, dword_76C24C, dword_76C248, dword_76C244;     /* and a frame around them: left, right, top, bottom */

/* the texts of a screen, the last one as far as it is typed. After the texts stand the least width [11] and height [12] */
static void sub_36D0A0(ScreenState *screen)
{
    char text[256];
    int x, i, end, length, line;

    if (!screen->texts)
        return;
    if (dword_76C278 != screen->texts) {
        if (dword_76C274->style->flags & 1) {
            int height = (int)((flt_7E7264 + 2.0f) * screen->texts[0] - 2.0f);
            int width = 0;

            for (i = 0; i < screen->texts[0]; i++) {
                int w = (int)textWidth(sub_3D7B0(screen->texts[i + 1]));

                if (w > width)
                    width = w;
            }
            if (height < screen->texts[12])
                height = screen->texts[12];
            if (width < screen->texts[11])
                width = screen->texts[11];
            dword_76C258 = (256 - width) / 2;
            dword_76C268 = (256 - height) / 2;
            dword_76C250 = dword_76C258 - 6;
            dword_76C24C = (width + 256) / 2 + 6;
            dword_76C248 = dword_76C268 - 6;
            dword_76C244 = (height + 256) / 2 + 6;
        } else {
            dword_76C258 = 4;
            dword_76C268 = 4;
        }
        dword_76C278 = screen->texts;
    }
    x = dword_76C258;
    line = dword_76C268;
    for (i = 0; i < screen->line; i++) {
        sub_41DC0((float)x, (float)line, sub_3D7B0(screen->texts[i + 1]), dword_76C274->style->unk10);
        line = (int)((float)line + flt_7E7264 + 2.0f);
    }
    if (screen->line < screen->texts[0]) {
        end = x;
        length = (int)(strlen(sub_3D7B0(screen->texts[screen->line + 1])) * screen->lineTime);
        strncpy(text, sub_3D7B0(screen->texts[screen->line + 1]), length);
        text[length] = 0;
        for (i = 0; i < length - 1; i++)
            if (text[i] != ' ' && text[i] != 0) {
                end = (int)(textWidth(text) + x);
                break;
            }
        sub_41DC0((float)x, (float)line, text, dword_76C274->style->unk10);
        if (dword_7DE318 & 8) {
            line = (int)((float)line + flt_7E7264 + 2.0f);
            line = (int)((float)line - flt_7E7264);
            sub_1EFB0(end, line, end + 6, (int)((float)line + flt_7E7264), dword_76C274->style->unk10);
        }
    }
}

/* an item with its icons */
void sub_3705C0(ScreenState *screen, int n)
{
    ScreenItem *item = &dword_76C274->items[n];
    float open;
    int i;

    if (item == dword_76C28C && screen == dword_76C298 && dword_76C274->style->delay > 0.0f)
        open = 1.0f - dword_76C294 / (dword_4E8CEC * dword_76C274->style->delay);
    else
        open = 1.0f;
    if (item->x0 == 0.0f || sub_36F010(screen, item, open)) {
        for (i = 0; i < item->numIcons; i++) {
            ScreenIcon *icon = &item->icons[i];

            if (item->icons[i].unk08 >= 0) {
                if (icon != screen->under || sub_36D740(n, icon, screen))
                    sub_36D640((int)(item->icons[i].x + item->x0), (int)(item->icons[i].y + item->y0), item->icons[i].unk08, item->icons[i].alpha, 16.0f);
            } else {
                char *text = sub_3D7B0(icon->unk0C);
                float x;

                if (screen->held == &item->icons[i] && screen->held == screen->under && screen->pressed) {
                    float y = item->icons[i].y + item->y0;

                    sub_36E020((int)(item->icons[i].unk08 + item->x0 + item->icons[i].x), (int)(y - 14.0f),
                        (int)((item->icons[i].x + item->x0) - item->icons[i].unk08), (int)(y + 14.0f));
                } else
                    sub_36E090((int)(item->icons[i].x + item->icons[i].unk08 + item->x0), (int)(item->icons[i].y + item->y0 - 14.0f),
                        (int)(item->icons[i].x + item->x0 - item->icons[i].unk08), (int)(item->icons[i].y + item->y0 + 14.0f), item->icons[i].alpha);
                x = item->icons[i].x + item->x0;
                sub_41DC0(x - textWidth(text) * 0.5f, item->icons[i].y + item->y0 - 11.0f, text, dword_76C274->style->buttonColour);
            }
        }
        if (item->draw)
            item->draw(screen, item);
    }
    sub_1A010(0, 0, 255, 255);
}

/* the open items of a screen, the one in front last */
void sub_370850(ScreenState *screen, ScreenKind *kind)
{
    int order, i, j;

    for (order = 0; order < dword_76C274->numItems; order++)
        for (i = 0; i < dword_76C274->numItems; i++) {
            ScreenItem *item = &dword_76C274->items[i];

            if (item->order == order && (item->flags & 2))
                for (j = 0; j < screen->numItems; j++)
                    if (screen->list[j] == i) {
                        sub_3705C0(screen, i);
                        break;
                    }
        }
}

/* draws a screen into the texture of its Prop; the second argument is not used */
void sub_3708F0(Prop *prop, int unused)
{
    ScreenState *screen = prop->screen;
    ScreenKind *kind;
    int pointer, oldBlend, oldFont, n, target;

    if (dword_76C274->visible && !dword_76C274->visible(prop))
        return;
    kind = screen->kind;
    oldBlend = sub_19650(0);
    pointer = 904;
    oldFont = textSetFont(28);
    sub_1A010(0, 0, 255, 255);
    n = dword_76C26C;
    if (n >= dword_76C284)
        n = 0;
    target = dword_76C25C[n];
    dword_76C26C = n + 1;
    screen->target = target;
    sub_1EDE0(target, -1);
    objSetPartTex(prop->obj, screen->setup->node, screen->target);
    sub_1ED60(2);
    sub_19D70(1);
    sub_1EFB0(0, 0, 256, 256, 128);
    sub_1ED60(1);
    if (dword_76C274->style->unk48 && screen->unk20 > 2000) {
        if (dword_76C274->style->unk48->draw)
            dword_76C274->style->unk48->draw();
        pointer = -1;
    } else {
        if (dword_76C274->style->background >= 0) {
            int id = texGetId(dword_76C274->style->background);
            int grey = dword_76C274->style->backgroundColour;

            sub_1ED50(id);
            sub_1F090(0, 0, 256, 256, 0, g_texTable->info[id].height << 4, g_texTable->info[id].width << 4, 0,
                (((((grey << 8) | (grey & 0xFF)) << 8) | (grey & 0xFF)) << 8) | 0x7F);
        }
        if (screen->type) {
            sub_370CD0(screen, &pointer);
            sub_1A010(0, 0, 255, 255);
        } else {
            sub_36D0A0(screen);
            if (kind->draw)
                kind->draw(screen, &pointer);
            sub_370850(screen, kind);
            sub_1A010(0, 0, 255, 255);
            if (dword_76C274->style->unk4C && screen->picture && screen->pictureAlpha > 0.0f)
                dword_76C274->style->unk4C(screen);
            if (kind->drawLast)
                kind->drawLast(screen, &pointer);
        }
    }
    sub_36E130(pointer, screen, oldBlend);
    textSetFont(oldFont);
}

/* makes a Prop a screen */
void sub_370B20(Prop *prop, PropSetup *setup)
{
    ScreenState *screen;

    prop->screen = &dword_76C270[dword_76C254++];
    memset(prop->screen, 0, sizeof(ScreenState));
    screen = prop->screen;
    screen->setup = setup;
    screen->sound = -1;
    prop->setup = setup;
    sub_A5CE0(prop, 8, sub_3708F0);
    sub_A5CE0(prop, 4, sub_370490);
    prop->flags |= 4;
    sub_A5CE0(prop, 0, sub_36EEC0);
    screen->prop = prop;
    screen->x = randomFloat() * 200.0f + 25.0f;
    screen->y = randomFloat() * 200.0f + 25.0f;
    screen->unk20 = 2001;
    dword_76C274->init(prop->screen, &prop->pos);
    screen->unk68[0] = 0;
}

/* the picture beside the pointer has a text */
void sub_370C20(ScreenState *screen)
{
    int old = textSetFont(26);
    char *text = sub_3D7B0(screen->picture);
    int width = (int)textWidth(text);
    int x = (int)(screen->x - width / 2);

    if (x < 3)
        x = 3;
    else if (x > 253 - width)
        x = 253 - width;
    sub_42190((float)x, screen->y + 20.0f, text, 0x80787800, (int)(screen->pictureAlpha * 2.0f));
    textSetFont(old);
}

/* textures around an item, 56 bytes; ScreenStyle.frame says which */

/* clip to a box, or to nothing when it is empty */
static int sub_36CFD0(int x0, int x1, int y0, int y1)
{
    if (x0 <= x1 && y0 <= y1) {
        sub_1A010(x0, y0, x1, y1);
        return 1;
    }
    sub_1A010(0, 0, 0, 0);
    return 1;
}

/* the frame, the title line and the background of an item. open: 1 to 0 while it opens, below -0.5: after the time of the screen */
int sub_36F010(ScreenState *screen, ScreenItem *item, float open)
{
    float x0 = item->x0, x1 = item->x1, y0 = item->y0, y1 = item->y1;
    float halfX = (x1 - x0) * 0.5f, halfY = (y1 - y0) * 0.5f;
    unsigned int topColour = SWAP_BYTES(dword_76C274->style->titleTop);
    unsigned int bottomColour = SWAP_BYTES(dword_76C274->style->titleBottom);

    if (open < -0.5f)
        open = screen->delay / (dword_4E8CEC * dword_76C274->style->delay);
    else
        open = 1.0f - open;
    switch (dword_76C274->style->opening) {
    case 1:
        halfX *= open;
        x0 += halfX;
        x1 -= halfX;
        halfY *= open;
        y0 += halfY;
        y1 -= halfY;
        break;
    case 2: {
        float partX = open > 0.5f ? (open - 0.5f) * 2.0f : 0.0f;
        float partY = open > 0.5f ? 1.0f : open * 2.0f;

        partX *= halfX;
        x0 += partX;
        x1 -= partX;
        partY *= halfY;
        y0 += partY;
        y1 -= partY;
        break;
    }
    case 3:
        if (open < 0.4f)
            y1 -= ((halfY * 2.0f) * open) * 2.5f;
        else {
            y1 = y0;
            if (open < 0.6f || open > 0.8f)
                bottomColour = topColour = 0x7F7F7F7F;
        }
        break;
    }
    switch (dword_76C274->style->frameKind) {
    case 0: {
        float height = (float)dword_76C274->style->titleHeight;

        if (dword_76C274->style->frame) {
            ScreenFrame *frame = &dword_547798[dword_76C274->style->frame];
            float left, right;
            int id = texGetId(frame->titleLeft);
            int h = g_texTable->info[id].height, w = g_texTable->info[id].width;

            sub_1ED50(id);
            left = height + x0;
            sub_1B7B0(x0, y0 - height, left, y0, 0, h << 4, w << 4, 0, dword_76C274->style->titleTop);
            id = texGetId(frame->titleMiddle);
            sub_1ED50(id);
            right = x1 - height;
            sub_1B7B0(left, y0 - height, right, y0, 0, g_texTable->info[id].height << 4, g_texTable->info[id].width << 4, 0, dword_76C274->style->titleTop);
            id = texGetId(frame->titleRight);
            sub_1ED50(id);
            sub_1B7B0(right, y0 - height, x1, y0, 0, g_texTable->info[id].height << 4, g_texTable->info[id].width << 4, 0, dword_76C274->style->titleTop);
            id = texGetId(frame->closeButton);
            h = g_texTable->info[id].height;
            w = g_texTable->info[id].width;
            if (!(item->flags & 1) && !(screen->kind->flags & 1)) {
                sub_1ED50(id);
                sub_1B7B0(right, y0 - height, x1, y0, 0, h << 4, w << 4, 0, dword_76C274->style->titleTop);
            }
            if (item->unk10 && sub_36CFD0((int)left, (int)(x1 - 1.0f), (int)(y0 - height), (int)y0)) {
                char line[256];
                int old = textSetFont(26);
                char *text = sub_3D7B0(item->unk10);
                float tall = textHeight(text);
                float margin = (height - tall) * 0.5f;

                sub_40B60(text, line, x1 - x0 - 20.0f);
                sub_41DC0(left + 2.0f, y0 - height + margin, line, dword_76C274->style->titleColour);
                textSetFont(old);
            }
        } else {
            if (dword_76C274->style->titleTop)
                sub_1A6F0(x0, y0 - dword_76C274->style->titleHeight, x1, y0, topColour, bottomColour, topColour, bottomColour);
            sub_1B090((int)x0, (int)y0, (int)x1, (int)y0, dword_76C274->style->lineColour);
            sub_1B090((int)x0, (int)(y0 - height), (int)x1, (int)(y0 - height), dword_76C274->style->lineColour);
            sub_1B090((int)x0, (int)y1, (int)(x1 + 1.0f), (int)y1, dword_76C274->style->lineColour);
            sub_1B090((int)x0, (int)(y0 - height), (int)x0, (int)y1, dword_76C274->style->lineColour);
            sub_1B090((int)x1, (int)(y0 - height), (int)x1, (int)(y1 + 1.0f), dword_76C274->style->lineColour);
            if (!(item->flags & 1) && !(screen->kind->flags & 1))
                sub_36D640((int)(x1 - 2.0f - height * 0.5f), (int)(y0 - 2.0f - height * 0.5f), 907, 127, height * 0.5f - 2.0f);
            if (item->unk10 && sub_36CFD0((int)(x0 + 1.0f), (int)(x1 - 1.0f), (int)(y0 - height), (int)y0)) {
                char line[256];
                char *text = sub_3D7B0(item->unk10);
                int old = textSetFont(26);

                sub_40B60(text, line, x1 - x0 - 20.0f);
                sub_41DC0(x0 + 2.0f, y0 - height + 2.0f, line, dword_76C274->style->titleColour);
                textSetFont(old);
            }
        }
        break;
    }
    case 1:
        sub_36E020((int)x0, (int)y0, (int)x1, (int)y1);
        break;
    }
    sub_36CFD0((int)(x0 + 1.0f), (int)(x1 - 1.0f), (int)(y0 + 1.0f), (int)(y1 - 1.0f));
    if (dword_76C274->style->fill) {
        if (dword_76C274->style->unk0C != -1)
            sub_36D6E0(128, 128, dword_76C274->style->unk0C, dword_76C274->style->fill, 128);
        else if (dword_76C274->style->frame && dword_547798[dword_76C274->style->frame].topLeft) {
            ScreenFrame *frame = &dword_547798[dword_76C274->style->frame];
            float leftWidth, topHeight, rightWidth, bottomHeight;
            int id, h, w;

            if (frame->fillAll) {
                id = texGetId(frame->middle);
                h = g_texTable->info[id].height;
                w = g_texTable->info[id].width;
                sub_1ED50(id);
                sub_1B7B0(x0, y0, x1, y1, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            }
            id = texGetId(frame->topLeft);
            h = g_texTable->info[id].height;
            w = g_texTable->info[id].width;
            topHeight = (float)h;
            leftWidth = (float)w;
            sub_1ED50(id);
            sub_1B7B0(x0, y0, w + x0, h + y0, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            id = texGetId(frame->top);
            h = g_texTable->info[id].height;
            w = g_texTable->info[id].width;
            sub_1ED50(id);
            sub_1B7B0(w + x0, y0, x1 - w, h + y0, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            id = texGetId(frame->topRight);
            h = g_texTable->info[id].height;
            w = g_texTable->info[id].width;
            sub_1ED50(id);
            sub_1B7B0(x1 - w, y0, x1, h + y0, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            id = texGetId(frame->left);
            h = g_texTable->info[id].height;
            w = g_texTable->info[id].width;
            sub_1ED50(id);
            sub_1B7B0(x0, h + y0, w + x0, y1 - h, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            id = texGetId(frame->bottomLeft);
            h = g_texTable->info[id].height;
            w = g_texTable->info[id].width;
            sub_1ED50(id);
            sub_1B7B0(x0, y1 - h, w + x0, y1, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            id = texGetId(frame->bottom);
            h = g_texTable->info[id].height;
            w = g_texTable->info[id].width;
            sub_1ED50(id);
            sub_1B7B0(w + x0, y1 - h, x1 - w, y1, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            id = texGetId(frame->bottomRight);
            h = g_texTable->info[id].height;
            w = g_texTable->info[id].width;
            bottomHeight = (float)h;
            rightWidth = (float)w;
            sub_1ED50(id);
            sub_1B7B0(x1 - w, y1 - h, x1, y1, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            id = texGetId(frame->right);
            h = g_texTable->info[id].height;
            w = g_texTable->info[id].width;
            sub_1ED50(id);
            sub_1B7B0(x1 - w, h + y0, x1, y1 - h, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            if (!frame->fillAll) {
                id = texGetId(frame->middle);
                h = g_texTable->info[id].height;
                w = g_texTable->info[id].width;
                sub_1ED50(id);
                sub_1B7B0(leftWidth + x0, topHeight + y0, x1 - rightWidth, y1 - bottomHeight, 0, h << 4, w << 4, 0, dword_76C274->style->fill);
            }
        } else
            sub_1EFB0((int)x0, (int)y0, (int)x1, (int)y1, dword_76C274->style->fill);
    }
    return 1;
}
