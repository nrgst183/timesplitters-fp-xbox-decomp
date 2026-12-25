/* flags: /Ob1 */
/* The part of a screen that is in use by its type (ScreenState.type). Not in the file of widget.c: sub_3700D0 calls sub_370D00 instead of having it inline. */
#include "widget.h"
#include "actors.h"
#include "draw.h"
#include "sound.h"
#include "texture.h"
#include "game.h"
#include "text.h"
#include "hud.h"
#include "level.h"
#include <string.h>
#include "nearby.h"
#include "propcalls.h"

/* what a player sees on the screens with cameras: icons at the lower edge */
typedef struct CameraPanel {
    int   title;                    /* 0x00 text */
    struct { int texture, action; } icons[6];   /* 0x04 texture -1 = no more; action 0 before, 1 on or off, 2 and 3 zoom, 4 next */
    void (*tick)(ScreenState *, Unit *current, int off);        /* 0x34 */
    int   states[15];               /* 0x38 text for each Unit.state */
    int   off;                      /* 0x74 text without a picture */
} CameraPanel;

static int dword_76C47C;            /* name of the Prop with the camera */
extern Unit dword_76C2A0;           /* made up for a Prop that is none */
static CameraPanel *dword_76C480;
extern WidgetClass unk_547978;
extern ScreenItem unk_547998;       /* the frame around the picture */
void sub_36FFF0(ScreenState *screen, int event, ScreenItem *item);
void sub_148210(Player *player, int width, int height);
void sub_C9CC0(float);
int  sub_36D380(void);

void sub_370E20(void);

int sub_370CD0(ScreenState *screen, int *result)
{
    if (screen && screen->type) {
        screen->type->refresh(screen);
        *result = screen->type->result;
        return 1;
    }
    return 0;
}

int sub_370D00(ScreenState *screen, int event)
{
    if (screen->type) {
        screen->unk20 = 0;
        screen->type->update(screen, event);
        return 1;
    }
    return 0;
}

/* starts the part of a screen that is of a type; 0: nothing */
int sub_370D30(WidgetClass *type, ScreenState *screen)
{
    if (screen) {
        memset(screen->unk74, 0, sizeof(screen->unk74));
        screen->type = type;
        if (type) {
            sub_36E440(screen);
            if (screen->type->start)
                screen->type->start(screen);
            return 1;
        }
    }
    return 0;
}

/* ends it, or only the innermost part of it when all is 0 */
void sub_370D80(ScreenState *screen, int all)
{
    if (screen->type) {
        if (!all)
            sub_36D380();
        do {
            if (!screen->type->stop || !screen->type->stop(screen)) {
                screen->type = 0;
                break;
            }
        } while (screen->type && all);
    }
}

void sub_370DD0(CameraPanel *panel)
{
    int i;

    dword_76C480 = panel;
    if (panel) {
        for (i = 0; i < 6; i++) {
            if (dword_76C480->icons[i].texture == -1)
                break;
            texLoad(dword_76C480->icons[i].texture);
        }
        sub_45590(865);
        sub_45590(866);
    }
}

void sub_370E20(void)
{
    int blend = sub_19650(0);
    int filter = sub_19D70(14);
    int unk = sub_1ED60(3);

    sub_1EFB0(0, 0, 256, 256, 127);
    sub_19650(blend);
    sub_19D70(filter);
    sub_1ED60(unk);
    if (dword_79094C == 6)
        sub_C9B60(sub_C9B50());
}

/* another camera; those whose Prop is gone are left out */
int sub_370EA0(int n, ScreenState *screen)
{
    Unit *unit;
    SoundRequest sound;

    sub_C9C90();
    do {
        screen->view.index = n;
        if (n >= screen->view.numViews)
            screen->view.index = n - screen->view.numViews;
        else if (n < 0)
            screen->view.index = screen->view.numViews + n;
        if (screen->view.views[screen->view.index].unk14 == 31) {
            Prop *prop = propFindByName(screen->view.views[screen->view.index].name);

            if (!prop)
                return 0;
            unit = &dword_76C2A0;
            memset(unit, 0, sizeof(Unit));
            dword_76C2A0.prop = prop;
        } else
            unit = propDataByName(screen->view.views[screen->view.index].name);
        n++;
    } while (!unit);
    screen->view.current = unit;
    dword_76C47C = screen->view.views[screen->view.index].name;
    screen->view.fov = 60.0f;
    screen->view.unk7C = 1.1f;
    screen->view.unk80 = 0;
    sub_45390(&sound);
    sound.id = 865;
    sub_45820(&sound);
    return 1;
}

void sub_370E90(void)
{
    sub_C9C00(sub_370E20);
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

/* another camera only if there is one */
static __inline int canUse(ScreenState *screen, int action)
{
    if (action != 0 && action != 4)
        return 1;
    return screen->view.numViews > 1;
}

void sub_370FB0(ScreenState *screen)
{
    screen->view.sound = dword_76C47C = -1;
}

/* one tick of the cameras: the icons, zoom, and the picture that comes and goes */
void sub_370FD0(ScreenState *screen, int event)
{
    float zoom = 0.0f;
    int *flags = &screen->view.views[screen->view.index].flags;

    if (!(*flags & 2)) {
        CameraPanel *panel = dword_76C480;
        int i, x;

        screen->view.dx = 0.0f;
        screen->view.dy = 0.0f;
        screen->view.action = -1;
        for (i = 0, x = 46; x < 256; i++, x += 35) {
            if (panel->icons[i].texture == -1)
                break;
            if (screen->x >= x - 32 && screen->x <= x && screen->y >= 210.0f && screen->y <= 242.0f)
                screen->view.action = panel->icons[i].action;
        }
        if (event == 2) {
            screen->view.unkAC = 0;
            switch (screen->view.held) {
            case 1:
                screen->view.dx = screen->x - screen->view.startX;
                screen->view.dy = screen->y - screen->view.startY;
                screen->x = screen->view.startX;
                screen->y = screen->view.startY;
                break;
            case 2:
                zoom = (1.0f / dword_4E8CEC) * -45.0f;
                break;
            case 3:
                zoom = (1.0f / dword_4E8CEC) * 45.0f;
                break;
            }
        } else if (event == 3) {
            screen->view.held = 0;
            screen->view.startX = screen->x;
            screen->view.startY = screen->y;
            screen->view.unkAC = 0;
            if (canUse(screen, screen->view.action)) {
                switch (screen->view.action) {
                case 0:
                    sub_370EA0(screen->view.index - 1, screen);
                    break;
                case 1:
                    if (!(*flags & 4)) {
                        if (sub_242EC0(screen->view.current->prop))
                            sub_243AE0(screen->view.current);
                        else
                            sub_243AB0(screen->view.current);
                        break;
                    }
                case 4:
                    sub_370EA0(screen->view.index + 1, screen);
                    break;
                case 2:
                    screen->view.held = 2;
                    break;
                case 3:
                    screen->view.held = 3;
                    break;
                }
            }
        }
        screen->view.fov += dword_4E794C * zoom;
        if (screen->view.fov < 5.0f)
            screen->view.fov = 5.0f;
        else if (screen->view.fov > 60.0f)
            screen->view.fov = 60.0f;
    }
    screen->unk20 = 0;
    if (screen->view.current) {
        float step = (1.0f / dword_4E8CEC) * dword_4E794C * 1.25f;
        float target;

        if (sub_242EE0(screen->view.current->prop) || sub_242EC0(screen->view.current->prop))
            target = 1.0f;
        else
            target = 0.0f;
        if (sub_C9BC0()) {
            CameraDef *camera = screen->view.views[screen->view.index].unk14 == 31 ? &dword_4DCB10[9] : &dword_4DCB10[2];

            camera->flags |= 0xA00;
            sub_CC170(camera, 3.4028235e38f, screen->view.current->prop);
            sub_C9C00(sub_370E20);
            sub_C9BE0(0, 0x4000);
        }
        if (absf(screen->view.unk7C - target) <= step)
            screen->view.unk7C = target;
        else
            screen->view.unk7C += target > screen->view.unk7C ? step : 0.0f - step;
        screen->view.time += (1.0f / dword_4E8CEC) * dword_4E794C;
        sub_468A0(&screen->view.sound, 0, 866, screen->view.unk7C, 50.0f, 1.0f, 0);
    }
    if (dword_76C480->tick)
        dword_76C480->tick(screen, screen->view.current, screen->view.unk7C >= 1.0f);
    sub_C9CC0(screen->view.fov);
    sub_36FFF0(screen, event, &unk_547998);
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* what a camera in this state says */
static __forceinline char *stateText(int state)
{
    return sub_3D7B0(dword_76C480->states[state]);
}

/* draws the picture of the camera with its texts and icons */
void sub_371410(ScreenState *screen)
{
    int blend, filter, picture, old, i;
    float level;
    char *text;

    unk_547998.unk10 = dword_76C480->title;
    if (sub_36F010(screen, &unk_547998, -1.0f)) {
        blend = sub_19650(0);
        filter = sub_19D70(1);
        picture = sub_C9B50();
        if (screen->view.unk7C < 1.0f) {
            sub_19D70(14);
            sub_1ED50(picture);
            if (!screen->view.current || screen->view.current->state != 9)
                sub_1F090(0, 0, 256, 256, 0, 0, 4096, 4096, 0x7F7F7F7F);
            sub_19D70(2);
            sub_1EFB0(0, 0, 256, 256, 0x7F7F7F08);
            sub_19D70(3);
            sub_FA3B0(0, 0, 256, 256, 951, 0x606008);
            if (screen->view.current)
                text = stateText(screen->view.current->state);
            else
                text = sub_3D7B0(4491);
        } else {
            sub_1EFB0(0, 0, 256, 256, 128);
            text = sub_3D7B0(dword_76C480->off);
        }
        sub_19D70(1);
        level = MIN(1.0f, screen->view.unk7C);
        sub_FA3B0(0, 0, 256, 256, 822, 0x7F7F7F00 | ((unsigned short)(level * 127.0f) & 0xFF));
        sub_19D70(1);
        if (screen->view.current && ((screen->view.current->flags & 4) || screen->view.views[screen->view.index].unk14 == 31))
            sub_148210(screen->player, 256, 256);
        if (!(screen->view.views[screen->view.index].flags & 2)) {
            for (i = 0; i < 6; i++) {
                if (dword_76C480->icons[i].texture == -1)
                    break;
                sub_36D640(30 + i * 35, 226, dword_76C480->icons[i].texture, canUse(screen, dword_76C480->icons[i].action) ? 128 : 40, 16.0f);
            }
            old = textSetFont(26);
            sub_42190(12.0f, 24.0f, sub_3D7B0(screen->view.views[screen->view.index].text), 0x50505000, 128);
            sub_42190(12.0f, 36.0f, text, 0x50505000, 128);
            textSetFont(old);
        }
        sub_19650(blend);
        sub_19D70(filter);
    }
    sub_36CFB0();
}

int sub_371700(void)
{
    return dword_76C47C;
}

int sub_371710(ScreenState *screen)
{
    if (screen->player->state != 0x2000 && sub_36CF00(screen->player))
        playerSetState(screen->player, 0x2000);
    sub_C9C90();
    if (screen->view.sound >= 0 && sub_45540(screen->view.sound))
        sub_45460(screen->view.sound);
    return 0;
}

/* a player looks through the cameras of a list */
int sub_371780(ScreenCameraPos *views, ScreenState *screen)
{
    int count = 0;

    while (views[count].name != -1)
        count++;
    if (count) {
        Prop *terminal = sub_36CF00(screen->player);

        sub_370D30(&unk_547978, terminal->screen);
        screen->view.views = views;
        screen->view.numViews = count;
        sub_370EA0(0, screen);
        return 1;
    }
    return 0;
}
