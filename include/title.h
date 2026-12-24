#ifndef TITLE_H
#define TITLE_H
/* the state of the title sequence, src/l/attract.c and src/l/panelDraw.c */
#include "types.h"

typedef struct { float x, y, z, u, v; } SpinPoint;

/* the logo, filled by sub_2BD970 and drawn by sub_2BDA00 (src/k/shapes2B.c); the names are guesses */
typedef struct Logo {
    float halfWidth, halfHeight;
    Vec3  pos;                  /* 0x08 */
    int   texture, texture2;    /* 0x14 */
    float wipe;                 /* 0x1C how far the one picture has wiped over the other */
    float unk20;
} Logo;
ASSERT_SIZE(Logo, 36);
void sub_2BD970(Logo *logo);
void sub_2BDA00(Logo *logo, float wide, float deep, float time);

/* a band round the camera, 40 bytes */
typedef struct SpinBand {
    SpinPoint **rows;           /* 0x00 */
    float radius;               /* 0x04 */
    float height, bottom;       /* 0x08 */
    float angle, speed;         /* 0x10 degrees, degrees in a tick */
    int   texture;              /* 0x18 */
    int   numRows, numColumns;  /* 0x1C */
    unsigned int colour;        /* 0x24 */
} SpinBand;
ASSERT_SIZE(SpinBand, 40);

typedef struct { int first, second; } SpinPictures;

/* a panel that goes round and changes its picture behind the camera (guess), 68 bytes */
typedef struct SpinPanel {
    SpinPoint **rows;           /* 0x00 */
    float radius;               /* 0x04 */
    float height, bottom;       /* 0x08 */
    float width, left;          /* 0x10 degrees */
    float unk18, unk1C;
    float angle, speed;         /* 0x20 */
    int   numColumns, numRows;  /* 0x28 */
    int   texture[2];           /* 0x30 */
    int   shown;                /* 0x38 which of the two */
    int   seen;                 /* 0x3C 1 once the angle has been above 0 */
    int   unk40;
} SpinPanel;
ASSERT_SIZE(SpinPanel, 68);

/* the text that runs along the bottom, sub_2D8880 */
typedef struct HelpLine {
    float x;                    /* 0x00 where it begins */
    float alpha;                /* 0x04 0 to 1 */
    float lines;                /* 0x08 how strong the two lines under it are */
    char  text[512];
    char  buffer[512];          /* 0x20C */
} HelpLine;

typedef struct AttractState {
    float view[16];             /* 0x000 */
    float both[16];             /* 0x040 view and projection */
    float projection[16];       /* 0x080 */
    float unk0C0;
    float time;                 /* 0x0C4 seconds */
    SpinBand band[6];           /* 0x0C8 */
    SpinPanel panel;            /* 0x1B8 */
    SpinPanel panels[2][8];     /* 0x1FC */
    float tick;                 /* 0x63C its length */
    int   picture;              /* 0x640 */
    float fade;                 /* 0x644 */
    float lineY;                /* 0x648 height of the line at the bottom, percent (guess) */
    float barY;                 /* 0x64C percent, where the bar with the buttons ends (guess); set to 85 */
    float unk650;               /* 0x650 how far the bar is out, 0 to 0.1375 */
    Logo  logo;                 /* 0x654 */
    HelpLine help;              /* 0x678 */
    float hidden;               /* 0xA84 0 to 1 */
    int   unkA88[2];
} AttractState;
ASSERT_SIZE(AttractState, 2704);
ASSERT_OFFSET(AttractState, unk650, 0x650);
ASSERT_OFFSET(AttractState, hidden, 0xA84);
extern AttractState *dword_789834;
#endif
