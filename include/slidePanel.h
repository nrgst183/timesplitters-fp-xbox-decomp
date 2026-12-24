#ifndef SLIDEPANEL_H
#define SLIDEPANEL_H
#include "types.h"

/* a panel of the map maker that slides in from the edge of the screen */
typedef struct SlidePanel {
    int   state;                /* 0x00 0 away, 1 comes or is there, 2 goes */
    float fromX, fromY;         /* 0x04 */
    float toX, toY;             /* 0x0C */
    float awayX, awayY;         /* 0x14 */
    float width, height;        /* 0x1C */
    float x, y;                 /* 0x24 */
    float time, length;         /* 0x2C seconds */
    float part;                 /* 0x34 */
    float alpha;                /* 0x38 */
    int   shown;                /* 0x3C */
    int   gapLeft, gapRight;    /* 0x40 it does not reach the edge of the screen */
} SlidePanel;
ASSERT_SIZE(SlidePanel, 72);
extern SlidePanel unk_778A00[10];     /* 8: the text of undo, 9: a message */
#endif
