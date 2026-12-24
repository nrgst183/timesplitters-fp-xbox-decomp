#ifndef L_PAUSEMENU_H
#define L_PAUSEMENU_H
/* The menu each player can open during a game: state shared by the files that build and draw it. */
#include "menu.h"
#include "draw.h"

/* a button that shows two arrows for a few frames after it was used, 12 bytes; a guess */
typedef struct TabArrows {
    float left, right;          /* 0x00 1.0 when used, then it fades */
    int   flags;                /* 0x08 1 at the first page, 2 at the last */
} TabArrows;
ASSERT_SIZE(TabArrows, 12);

/* picture of the controller with its labels, 284 bytes; one in every PauseMenu and one at 0x789520 for the front end */
typedef struct PadLine { float now; int target; int unk08; } PadLine;       /* a line from a label to a button, 12 bytes; now moves to target */

typedef struct PadPicture {
    PadLine line[19];           /* 0x000 */
    float unk0E4[6];            /* 0x0E4 */
    float unk0FC;
    int   unk100, unk104, unk108;
    int   unk10C;               /* 0x10C which of the two pictures, sub_2E4290 */
    int   section, lastSection; /* 0x110 group of labels that is lit, and the one before */
    unsigned char left, right;  /* 0x118 frames for which the arrows stay lit */
    char  show;                 /* 0x11A every line has arrived */
    char  pad11B;
} PadPicture;
ASSERT_SIZE(PadPicture, 284);
ASSERT_OFFSET(PadPicture, left, 0x118);

/* 976 bytes, sub_2F4300 */
typedef struct PauseMenu {
    int   flags;                /* 0x000 1 open, 2 shown, 4, 8, 0x10, 0x20 wants to close, 0x40, 0x80, 0x100, 0x200 */
    int   unk004;               /* 0x004 texture, -1 = none */
    float unk008;               /* 0x008 */
    float unk00C;               /* 0x00C 0 to 1, a flash */
    float *mtx010, *mtx014;     /* 0x010 */
    float unk018[10];           /* 0x018 run from below 0 to 1.15, then start again: sub_2F2FF0 */
    float unk040[10];           /* 0x040 their speeds */
    float unk068, unk06C;       /* 0x068 */
    float unk070[40];           /* 0x070 random 0-1 */
    float time[40];             /* 0x110 */
    float period[40];           /* 0x1B0 */
    float unk250;               /* 0x250 */
    float top, bottom;          /* 0x254 lines between which the menu is drawn */
    TabArrows arrows;           /* 0x25C */
    PadPicture picture;         /* 0x268 */
    Camera camera;              /* 0x384 */
    int   unk3C8[2];
} PauseMenu;
ASSERT_SIZE(PauseMenu, 976);
ASSERT_OFFSET(PauseMenu, time, 0x110);
ASSERT_OFFSET(PauseMenu, unk250, 0x250);
ASSERT_OFFSET(PauseMenu, picture, 0x268);
ASSERT_OFFSET(PauseMenu, camera, 0x384);

extern PauseMenu *dword_761C48[4];
extern Menu     *dword_761BBC[4];       /* their menus */

void  sub_2E45A0(Menu *menu);

/* the body of sub_2E4620, inlined in the screens that follow it */
static __inline void placeMenu(Menu *menu)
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
#endif
