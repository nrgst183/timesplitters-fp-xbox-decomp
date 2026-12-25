#ifndef WIDGET_H
#define WIDGET_H
#include "types.h"
#include "actors.h"

/* What a screen shows instead of its items while it is in use: a game, a list of cameras... ScreenState.type */
typedef struct WidgetClass {
    int   unk00;
    void (*start)(struct ScreenState *);            /* 0x04 */
    void (*update)(struct ScreenState *, int event);/* 0x08 */
    void (*refresh)(struct ScreenState *);          /* 0x0C */
    int  (*stop)(struct ScreenState *);             /* 0x10 0: it ends, sub_370D80 */
    int   result;                   /* 0x14 */
} WidgetClass;

typedef struct ScreenSaver {        /* what a screen shows when nobody touched it for 2000 ticks: a guess */
    void (*load)(void);             /* 0x00 sub_36C9D0 */
    void (*reset)(void);            /* 0x04 */
    void (*idle)(void);             /* 0x08 */
    void (*draw)(void);             /* 0x0C */
} ScreenSaver;

typedef struct ScreenStyle {
    int   shade;                    /* 0x00 colour laid over everything, 0 = none: sub_36E130 */
    int   background;               /* 0x04 texture, -1 = none */
    int   backgroundColour;         /* 0x08 one byte, used for all three colours */
    int   unk0C;
    int   unk10;                    /* 0x10 colour of the texts */
    int   lineColour;               /* 0x14 of the frame, sub_36F010 */
    int   fill;                     /* 0x18 colour of an item, 0 = none */
    unsigned int titleTop, titleBottom;    /* 0x1C colours of the title line */
    int   titleColour;              /* 0x24 of its text */
    int   unk28;                    /* 0x28 a colour, its alpha is replaced: sub_36D640 */
    int   buttonColour;             /* 0x2C of the text on an icon, sub_3705C0 */
    int   titleHeight;              /* 0x30 what an item reaches above its y0 (guess) */
    int   flags;                    /* 0x34 1: the texts stand in the middle, sub_36D0A0 */
    unsigned int colour;            /* 0x38 alpha of an icon */
    int   litColour;                /* 0x3C the same under the pointer */
    int   frameKind;                /* 0x40 0 with a title line, 1 sub_36E020, else none */
    int   sound;                    /* 0x44 while the texts are typed, sub_36E460 */
    ScreenSaver *unk48;             /* 0x48 */
    void (*unk4C)(struct ScreenState *);    /* 0x4C draws the picture beside the pointer? sub_3708F0 */
    int   opening;                  /* 0x50 1-3: how an item opens */
    float delay;                    /* 0x54 seconds */
    int   underEffect;              /* 0x58 1-3: how the icon under the pointer is shown, sub_36D740 */
    float underFade;                /* 0x5C */
    int   frame;                    /* 0x60 index into dword_547798, 0 = lines: sub_36F010 */
} ScreenStyle;

/* one window of a screen */
typedef struct ScreenItem {         /* 0x4C */
    float x0, y0, x1, y1;           /* 0x00 */
    int   unk10;
    unsigned int flags;             /* 0x14 */
    int   order;                    /* 0x18 the highest one is in front */
    struct ScreenIcon *icons;       /* 0x1C */
    int   numIcons;                 /* 0x20 */
    void (*draw)(struct ScreenState *, struct ScreenItem *);    /* 0x24 */
    void (*update)(struct ScreenState *, struct ScreenItem *, int event, Vec3 *pos);    /* 0x28 */
    void (*closed)(void);           /* 0x2C */
    int   dragged;                  /* 0x30 */
    float dragX, dragY;             /* 0x34 where the pointer was */
    float homeX0, homeY0, homeX1, homeY1;   /* 0x3C as made */
} ScreenItem;

/* where the camera of a player goes who uses the screen, 196 bytes */
typedef struct ScreenCamera {
    int   name;                     /* 0x00 of the Prop */
    CameraDef camera;               /* 0x04 */
} ScreenCamera;
ASSERT_SIZE(ScreenCamera, 196);

typedef struct ScreenSet {
    ScreenStyle *style;
    int   unk04, unk08;
    ScreenItem *items;              /* 0x0C */
    int   numItems;                 /* 0x10 */
    int  (*unk14)(struct Prop *, int);  /* 0x14 an icon was clicked: its unk0C */
    int  (*visible)(struct Prop *); /* 0x18 is it drawn? sub_3708F0 */
    int  (*init)(struct ScreenState *, Vec3 *pos);      /* 0x1C */
    int  (*enter)(struct Prop *, struct Prop *user);    /* 0x20 may he use it? */
    struct ScreenCamera *cameras;   /* 0x24 */
    int   numCameras;               /* 0x28 */
    void (*load)(void);             /* 0x2C sub_36C9D0 */
    int  (*start)(void);            /* 0x30 */
} ScreenSet;

typedef struct ScreenKind {
    void (*start)(struct ScreenState *, Vec3 *pos);     /* 0x00 */
    void (*update)(struct ScreenState *, int event, Vec3 *pos);     /* 0x04 */
    void (*draw)(struct ScreenState *, int *pointer);   /* 0x08 below the items */
    void (*drawLast)(struct ScreenState *, int *pointer);   /* 0x0C above them */
    void (*entered)(struct Prop *); /* 0x10 */
    int   flags;                    /* 0x14 1: its items cannot be closed, 4: no pointer */
} ScreenKind;

/* something on a screen that can be dragged with the pointer; the names are guesses */
typedef struct ScreenIcon {
    float x, y;
    int   unk08;                    /* 0x08 texture; below 0: a button with a text, half as wide as -unk08 */
    int   unk0C;                    /* 0x0C also a picture for the pointer, sub_36D5A0 */
    int   unk10;                    /* 0x10 1: can be clicked, 2 and up: can be dragged */
    int   alpha;                    /* 0x14 */
} ScreenIcon;

/* what the Prop of such a screen points to with its data; 344 bytes, 8 of them at dword_76C270. Earlier name of a part of it: Widget */
typedef struct ScreenState {
    struct Prop *prop;              /* 0x00 */
    int   sound;                    /* 0x04 handle */
    float lineTime;                 /* 0x08 part of the time for a line of texts */
    int   target;                   /* 0x0C texture it is drawn to, sub_3708F0 */
    struct PropSetup *setup;        /* 0x10 */
    struct Player *player;          /* 0x14 who uses it, sub_36EEC0 */
    unsigned short pressed;         /* 0x18 the button at the last tick */
    unsigned short flags;           /* 0x1A 1: unk20 stands still */
    int   heldTime;                 /* 0x1C ticks the button is down, at most 20 */
    int   unk20;                    /* 0x20 ticks */
    int  *texts;                    /* 0x24 a count, then text numbers */
    ScreenIcon *held;               /* 0x28 */
    ScreenIcon *under;              /* 0x2C the one under the pointer */
    struct ScreenKind *kind;        /* 0x30 */
    int   line;                     /* 0x34 of texts */
    float x, y;                     /* 0x38 pointer */
    int   text;                     /* 0x40 the text being typed, -1 = none */
    int   numShown;                 /* 0x44 its letters on the screen */
    float typed;                    /* 0x48 the same with a fraction, 5 more */
    int   unk4C;
    int   delay;                    /* 0x50 */
    float underTime;                /* 0x54 1 when the pointer reaches an icon, then falls */
    struct ScreenStep *step;        /* 0x58 what the pointer does by itself */
    float stepTime;                 /* 0x5C seconds in this step */
    int   picture;                  /* 0x60 beside the pointer */
    int   pictureAlpha;             /* 0x64 0 to 127 */
    int   unk68[2];
    struct WidgetClass *type;       /* 0x70 */
    union {                         /* 0x74 of the class in type, cleared by sub_370D30 */
        int   unk74[16];
        struct {                    /* cameras, class unk_547978 */
            struct ScreenCameraPos *views;  /* 0x74 */
            struct Unit *current;   /* 0x78 */
            float unk7C;            /* 0x7C 1 and up: no picture, sub_371410 */
            int   unk80;
            int   index;            /* 0x84 */
            int   numViews;         /* 0x88 */
            int   action;           /* 0x8C CameraPanel.icons[].action under the pointer, -1 = none */
            float time;             /* 0x90 seconds */
            float fov;              /* 0x94 5 to 60: a guess */
            int   held;             /* 0x98 0 the pointer turns it, 2 and 3 zoom */
            float dx, dy;           /* 0x9C how far the pointer went */
            float startX, startY;   /* 0xA4 */
            int   unkAC;
            int   sound;            /* 0xB0 handle */
        } view;
        struct {                    /* power, class off_548F70: h/powerScreen.c */
            int   state;            /* 0x74 0 and 1 starting, 2 it can be used, 3 the settings are used */
            float time;             /* 0x78 0 to 1 in this state */
            unsigned char trace[11];    /* 0x7C brightness of the wave */
            unsigned char point;    /* 0x87 its bright part */
            unsigned char lamp;     /* 0x88 */
            int   sound;            /* 0x8C handle */
            int   loop;             /* 0x90 a sound that goes on, -1 = none */
        } power;
    };
    int   items[30];                /* 0xB4 indices into ScreenSet.items */
    int   list[10];                 /* 0x12C the same in the order they were made */
    int   numItems;                 /* 0x154 */
} ScreenState;

/* a pointer that moves by itself, sub_371FD0 */
typedef struct ScreenStep {         /* 12 bytes */
    unsigned char type;             /* 0x00 0 wait, 1 move, 2 press, the rest: end */
    union { float time; struct { float x, y; } pos; };    /* 0x04 */
} ScreenStep;

/* a view of the camera screens, 28 bytes; the last one has name -1 */
typedef struct ScreenCameraPos {
    int   name;                     /* 0x00 of the Prop */
    int   text;                     /* 0x04 */
    int   unk08[3];
    int   unk14;                    /* 0x14 31: any Prop, else a Unit */
    int   flags;                    /* 0x18 2: nothing can be changed, 4: it cannot be switched(?) */
} ScreenCameraPos;
ASSERT_SIZE(ScreenCameraPos, 28);

/* clickable text or picture, 64 bytes. Fields from sub_36ED00, which draws it, and sub_36ECA0, which tests the pointer. */
typedef struct ScreenButton {
    union { struct { float x0, y0, x1, y1; }; float rect[4]; };                 /* 0x00 */
    union { struct { float homeX0, homeY0, homeX1, homeY1; }; float home[4]; }; /* 0x10 as made */
    int   text;                     /* 0x20 text number */
    int   texture;                  /* 0x24 0 = none */
    void (*callback)(struct ScreenState *);     /* 0x28 */
    int   active;                   /* 0x2C */
    int   unk30[4];
} ScreenButton;
ASSERT_SIZE(ScreenButton, 64);

/* the same with two states, each with its text and picture; 96 bytes. Drawn by sub_36EA10 */
typedef struct ScreenToggle {
    union { struct { float x0, y0, x1, y1; }; float rect[4]; };                 /* 0x00 */
    int   unk10[4];
    union { struct { float homeX0, homeY0, homeX1, homeY1; }; float home[4]; }; /* 0x20 as made */
    int   unk30[4];
    int   textOn, textOff;          /* 0x40 */
    int   textureOn, textureOff;    /* 0x48 0 = none */
    void (*turnOn)(struct ScreenState *);   /* 0x50 clicked while it is off */
    void (*turnOff)(struct ScreenState *);  /* 0x54 clicked while it is on */
    int   on;                       /* 0x58 */
    int   active;                   /* 0x5C can be clicked */
} ScreenToggle;
ASSERT_SIZE(ScreenToggle, 96);

typedef struct ScrollBar {          /* the names are guesses */
    int   x0, y0, x1, y1;
    int   unk10;
    float first, last;              /* 0x14 line on top at both ends; last -1 = everything fits */
    float pos;                      /* 0x1C 0 to 1 */
    int   size;                     /* 0x20 */
    float grip;                     /* 0x24 where it is held, -1 = not */
} ScrollBar;

typedef struct ScreenMessage {      /* a line of a list of messages; 24 bytes */
    unsigned char unk00;            /* 0x00 first value of flags */
    char  pad01[3];
    int   from, subject;            /* 0x04 text numbers; the names are guesses */
    int   text;                     /* 0x0C */
    int   unk10;
    unsigned char flags;            /* 0x14 1: not shown, 8: with a picture */
} ScreenMessage;
ASSERT_SIZE(ScreenMessage, 24);

/* a text, or a list of messages, with a scroll bar; 144 bytes, cleared as such by sub_372D80 */
typedef struct TextBox {
    ScrollBar bar;                  /* 0x00 */
    float x0, y0, x1, y1;           /* 0x28 */
    int   text;                     /* 0x38 */
    ScreenMessage *messages[15];    /* 0x3C length uncertain */
    int   numMessages;              /* 0x78 */
    int   numLines;                 /* 0x7C that fit */
    int   font;                     /* 0x80 */
    int   barWidth;                 /* 0x84 */
    int   opens;                    /* 0x88 item opened by a message, sub_3772E0 */
    ScreenItem *item;               /* 0x8C it stands on */
} TextBox;
ASSERT_SIZE(TextBox, 144);

/* a list of texts, newest first, that fills an item; 84 bytes */
typedef struct TextLog {
    unsigned int colour;            /* 0x00 */
    int   x0, x1, y0, y1;           /* 0x04 */
    int   texts[16];                /* 0x14 0 = none */
} TextLog;
ASSERT_SIZE(TextLog, 84);

extern int dword_79094C;            /* current stage */

ASSERT_SIZE(ScreenItem, 0x4C);
ASSERT_SIZE(ScreenIcon, 24);
ASSERT_OFFSET(ScreenState, step, 0x58);
ASSERT_OFFSET(ScreenState, items, 0xB4);
ASSERT_OFFSET(ScreenState, numItems, 0x154);
ASSERT_OFFSET(ScreenStyle, underFade, 0x5C);
ASSERT_OFFSET(ScreenSet, start, 0x30);
ASSERT_OFFSET(TextBox, item, 0x8C);

ScreenItem *sub_36CEE0(ScreenState *screen, int item);
void sub_36CB50(ScreenItem *items, ScreenState *screen, int n, float x0, float y0, float x1, float y1, int unk10, ScreenIcon *icons, int numIcons);
void sub_36CC10(ScreenItem *item, void (*draw)(ScreenState *, ScreenItem *), void (*update)(ScreenState *, ScreenItem *, int, Vec3 *), void (*closed)(void));
void sub_36CC30(ScreenItem *item, unsigned int flags);
void sub_36CC40(ScreenIcon *icon, float x, float y, int unk08, int unk0C, int unk10);
void sub_36CF70(ScreenItem *item);
int  sub_36CEB0(ScreenState *screen);
int  sub_36CF90(void);
ScreenSet *sub_36CFA0(void);
int  sub_36D3C0(ScreenState *screen, int text, Vec3 *pos);
void sub_36D520(ScreenState *screen, float x, float y);
int  sub_36DBD0(ScreenState *screen);
void sub_36E020(int x0, int y0, int x1, int y1);
void sub_36E090(int x0, int y0, int x1, int y1, int alpha);
void sub_36D640(int x, int y, int texture, int alpha, float size);
int  sub_36E400(ScreenState *screen, int item);
void sub_36E440(ScreenState *screen);
void sub_36E560(ScrollBar *bar);
float sub_36E5D0(ScrollBar *bar);
int  sub_36E5F0(ScreenState *screen, ScrollBar *bar, int event);
void sub_36E870(int x0, int y0, int x1, int y1, float part, int alpha);
void sub_36E8C0(ScreenToggle *toggle, float *rect, int textOn, int textOff, void (*turnOn)(ScreenState *), void (*turnOff)(ScreenState *), int textureOn, int textureOff);
void sub_36E920(ScreenToggle *toggle, float dx, float dy);
void sub_36E970(ScreenToggle *toggle, int on, int active);
void sub_36E990(ScreenToggle *toggle, ScreenState *screen, int event);
void sub_36EA10(ScreenToggle *toggle);
void sub_36EBE0(ScreenButton *button, float *rect, int text, void (*callback)(ScreenState *), int texture);
void sub_36EC40(ScreenButton *button, float dx, float dy);
void sub_36EC90(ScreenButton *button, int active);
void sub_36ECA0(ScreenButton *button, ScreenState *screen, int event);
void sub_36ED00(ScreenButton *button);
int  sub_370530(ScreenState *screen, int n);
int  sub_370CD0(ScreenState *screen, int *result);
int  sub_370D00(ScreenState *screen, int event);
int  sub_370D30(WidgetClass *type, ScreenState *screen);
void sub_370D80(ScreenState *screen, int all);
void sub_376960(TextLog *log, ScreenState *screen);
void sub_376A20(TextLog *log, int text);
void sub_376A50(TextBox *box, ScreenItem *item, int x0, int y0, int x1, int y1, int text, int font, int barWidth);
void sub_376BA0(TextBox *box, int text);
void sub_376C80(TextBox *box, ScreenState *screen, int event);
void sub_376CB0(TextBox *box);
void sub_376DA0(TextBox *box, ScreenItem *item, int x0, int y0, int x1, int y1, int font, int barWidth, int opens);
void sub_376F40(TextBox *box, ScreenState *screen);
void sub_3772E0(TextBox *box, ScreenState *screen, int event, TextBox *shows);
void sub_377560(TextBox *box, float x0, float y0, float x1, float y1);
void sub_3775D0(TextBox *box, ScreenMessage *message);
int  sub_371780(struct ScreenCameraPos *views, ScreenState *screen);
int  sub_36F010(ScreenState *screen, ScreenItem *item, float open);
/* the four screens that LevelSetup.screens leads to, and their lists */
extern ScreenSet unk_547ABC, unk_548298, unk_5487F0, unk_548E74;
extern ScreenItem unk_547A70[1];
extern ScreenCamera unk_547AF0[5], unk_5482D0[4], unk_548828[6];
#endif
