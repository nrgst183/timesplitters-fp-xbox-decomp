#ifndef MENU_H
#define MENU_H
/* Front end: menus (screens), their items and the per-player menu state. */
#include "types.h"
#include "actors.h"
#include "text.h"
#include "menustyle.h"

/* sounds of the menus, reached through dword_7BA178 */
typedef struct MenuSounds { int select, back, unk08, error; } MenuSounds;

typedef struct MenuOption {     /* one choice of an item */
    int   unk00;
    char *unk04;                /* 0x04 text */
    int   value;                /* 0x08 */
    int   unk0C;
    struct MenuOption *next;    /* 0x10 */
} MenuOption;

/* line of a menu; 268 bytes (stride of dword_7BB1DC, sub_792B0). The earlier MenuList is this record too: Menu.list->selected was its id. */
typedef struct MenuItem {
    int   type;                 /* 0x00 0 = free */
    struct MenuItem *next;      /* 0x04 */
    int   unk08[3];
    int   id;                   /* 0x14 */
    int   unk18;
    int   font;                 /* 0x1C */
    char *text;                 /* 0x20 */
    int   unk24;
    int   flags;                /* 0x28 bit 0 hidden/disabled */
    int   flags2;               /* 0x2C bit 1 needs layout */
    int   unk30;                /* 0x30 0 left, 1 right, 2 in the middle */
    float unk34;                /* 0x34 how strongly it is marked while highlighted, 0 to 1, sub_758D0 */
    int   unk38;                /* 0x38 a function: it was selected, sub_74D30 */
    float margin;               /* 0x3C */
    float textX;                /* 0x40 */
    float scale;                /* 0x44 */
    int  *setting;              /* 0x48 */
    void *callback;             /* 0x4C sub_71CF0 */
    int   unk50[3];             /* 0x50 [0] is a function that draws it, sub_793E0 */
    float x0;                   /* 0x5C */
    float x1;                   /* 0x60 */
    float unk64;
    float y;                    /* 0x68 */
    float width;                /* 0x6C */
    float height;               /* 0x70 */
    float textHeight;           /* 0x74 */
    Rect  rect;                 /* 0x78 on the screen, sub_712A0 */
    struct Menu *row;           /* 0x88 the menu that holds it, sub_71F30, sub_71E90 */
    int   unk8C[3];             /* 0x8C [1] the colours of the menu; [2] is given its flags in f/onlineWidgets.c */
    short unk98;
    short unk9A;                /* 0x9A number of marks on a slider */
    int   unk9C;
    int   unkA0;
    float unkA4;
    int   unkA8;                /* 0xA8 step of a slider, or an int * */
    int   unkAC;                /* 0xAC a text */
    int   newRow;               /* 0xB0 */
    int   unkB4;
    int   flagsB8;              /* 0xB8 */
    int   unkBC;
    int   kind;                 /* 0xC0 */
    int   numOptions;           /* 0xC4 */
    int   current;              /* 0xC8 selected option */
    int   unkCC;                /* 0xCC */
    int   unkD0;
    int   unkD4;
    MenuOption *options;        /* 0xD8 */
    float optionMargin;         /* 0xDC */
    float optionTextX;          /* 0xE0 */
    float optionX;              /* 0xE4 */
    float optionY;              /* 0xE8 */
    float optionWidth;          /* 0xEC */
    float optionHeight;         /* 0xF0 */
    int   unkF4[4];
    float unk104;               /* 0x104 the same as 0x34 while flag 0x10 of its options is set */
    int   unk108;
} MenuItem;
ASSERT_SIZE(MenuItem, 268);
ASSERT_OFFSET(MenuItem, id, 0x14);
ASSERT_OFFSET(MenuItem, x0, 0x5C);
ASSERT_OFFSET(MenuItem, newRow, 0xB0);
ASSERT_OFFSET(MenuItem, unk9A, 0x9A);
ASSERT_OFFSET(MenuItem, unk104, 0x104);
ASSERT_OFFSET(MenuItem, optionHeight, 0xF0);

/* what a button of the pad does in a menu, 16 bytes; button -1 = free */
typedef struct MenuButton { int button; char *text; int unk08, unk0C; } MenuButton;

/* what makes a menu, 16 bytes, copied to Menu.unk08; each is called with the menu. All names but the first are guesses. Without a tag and in front of
   Menu: 0x85920 and 0x328D20 depend on the number of declarations */
struct Menu;
typedef struct {
    void (*fill)(struct Menu *);        /* 0x00 puts the items in */
    void (*update)(struct Menu *);      /* 0x04 each frame */
    void (*draw)(struct Menu *);        /* 0x08 in the pass of the menu */
    void (*drawOver)(struct Menu *);    /* 0x0C on the whole screen */
} MenuDef;

/* Menu screen on the front-end stack; 572 bytes, 20 at unk_6FEBE8 (sub_78E50 clears one of them). dword_7613E4 is the root, dword_7BB1E8 the one being built.
   Earlier names: MenuPage, and MenuItem in c/popup.c and m/editor.h. */
typedef struct Menu {
    int   id;                   /* 0x000 */
    MenuDef *def;               /* 0x004 */
    int   unk08[5];
    ItemStyle *style;           /* 0x01C */
    unsigned int *colours;      /* 0x020 the BoxStyle, read as its colours */
    int   unk24[2];
    struct Menu *parent;        /* 0x02C */
    struct Menu *sibling;       /* 0x030 */
    int   unk34;
    int   player;               /* 0x038 */
    int   players;              /* 0x03C bit mask of pads that may use the menu */
    int   flags;                /* 0x040 */
    int   flags2;               /* 0x044 */
    int   flagsPending;         /* 0x048 */
    int   unk4C;
    float width;                /* 0x050 */
    float unk54, unk58;         /* 0x054 heights, see sub_75B70 */
    float height;               /* 0x05C visible height */
    float unk60;                /* 0x060 */
    float unk64;                /* 0x064 */
    float unk68;                /* 0x068 */
    float unk6C, unk70;
    float unk74, unk78;         /* 0x074 from ItemStyle.unk24 */
    float unk7C, unk80;         /* 0x07C place on the screen, 0 while it is drawn into a picture */
    float scrollNow;            /* 0x084 moves towards scroll */
    float scroll;               /* 0x088 */
    float scrollTime;           /* 0x08C seconds for it, ItemStyle.unk5C */
    float scrollSpeed;          /* 0x090 */
    float unk94;                /* 0x094 speed for short ways, ItemStyle.unk60 */
    float unk98;                /* 0x098 one step of scrolling, ItemStyle.unk64 */
    int   unk9C;
    float unkA0, unkA4;         /* 0x0A0 */
    float unkA8, unkAC, unkB0, unkB4;
    float unkB8, unkBC;         /* 0x0B8 unk74 and unk78 in pixels */
    float unkC0;                /* 0x0C0 scrollNow in pixels */
    int   buttons;              /* 0x0C4 */
    int   unkC8;
    float unkCC, unkD0, unkD4, unkD8;   /* 0x0CC copies of unkA8 to unkB4: left, top, width, height */
    float unkDC, unkE0;         /* 0x0DC copies of unkB8 and unkBC */
    float unkE4, unkE8;         /* 0x0E4 left and top of what sub_2D7AE0 draws */
    float unkEC, unkF0;         /* 0x0EC right and bottom */
    float alpha;                /* 0x0F4 */
    float unkF8;                /* 0x0F8 how far it is open, sub_75980 */
    int   unkFC[2];
    float unk104;               /* 0x104 1.0 at first */
    int   unk108[6];
    float marginLeft, marginRight;      /* 0x120 */
    MenuButton button[4];       /* 0x128 */
    int   unk168;
    struct Menu *children;      /* 0x16C */
    struct Menu *focus;         /* 0x170 */
    int   unk174;
    MenuItem *items;            /* 0x178 */
    int   unk17C[2];
    int   column;               /* 0x184 */
    int   unk188;
    int   item;                 /* 0x18C id of the highlighted item, -1 = none; the choice made in a message box */
    int   unk190[2];
    MenuItem *list;             /* 0x198 highlighted item */
    int   unk19C[1];
    float cursor[2];            /* 0x1A0 */
    int   unk1A8[2];
    int   state;                /* 0x1B0 */
    float stateTime;            /* 0x1B4 seconds in state */
    float unk1B8;               /* 0x1B8 fade or open amount */
    void (*unk1BC)();           /* 0x1BC called for a choice, sub_75B70 */
    int (*onSelect)(struct Menu *); /* 0x1C0 */
    void (*previous)(struct Menu *);    /* 0x1C4 to the page before, sub_2F2F50 */
    void (*next)(struct Menu *);        /* 0x1C8 to the next one, sub_2F2FA0 */
    int   unk1CC[4];            /* 0x1CC functions of a message box: yes, no; or values of its choices */
    void (*onClose)();          /* 0x1DC called when it closes */
    int   unk1E0, unk1E4;       /* 0x1E0 functions, ItemStyle.unkBC and leave */
    int   userData;             /* 0x1E8 */
    int   unk1EC[4];
    float unk1FC;               /* 0x1FC 1.0 at first */
    float unk200;               /* 0x200 (1 - unk1FC) * width */
    char *title;                /* 0x204 */
    int   unk208, unk20C;       /* 0x208 copied from the parent */
    float unk210;               /* 0x210 1.0 at first */
    float unk214;               /* 0x214 */
    int   unk218;               /* 0x218 1 or 5, set by the functions that fill a screen; sub_315720 adds 0x10 */
    int   unk21C;               /* 0x21C sub_78980 */
    union {                     /* 0x220 */
        int   unk220[7];
        struct { char *text; int unk224[2]; int textLength, unk230[2]; float textRoom; };  /* the text field and its length, sub_193BF0; 0x238: width for the text of the field, 0 = no limit */
    };
} Menu;
ASSERT_SIZE(Menu, 572);
ASSERT_OFFSET(Menu, parent, 0x2C);
ASSERT_OFFSET(Menu, height, 0x5C);
ASSERT_OFFSET(Menu, style, 0x1C);
ASSERT_OFFSET(Menu, button, 0x128);
ASSERT_OFFSET(Menu, stateTime, 0x1B4);
ASSERT_OFFSET(Menu, onClose, 0x1DC);
ASSERT_OFFSET(Menu, scroll, 0x88);
ASSERT_OFFSET(Menu, buttons, 0xC4);
ASSERT_OFFSET(Menu, alpha, 0xF4);
ASSERT_OFFSET(Menu, children, 0x16C);
ASSERT_OFFSET(Menu, item, 0x18C);
ASSERT_OFFSET(Menu, list, 0x198);
ASSERT_OFFSET(Menu, onSelect, 0x1C0);
ASSERT_OFFSET(Menu, userData, 0x1E8);
ASSERT_OFFSET(Menu, title, 0x204);
ASSERT_OFFSET(Menu, unk218, 0x218);
ASSERT_OFFSET(Menu, scrollSpeed, 0x90);
ASSERT_OFFSET(Menu, unkE0, 0xE0);
ASSERT_OFFSET(Menu, unk104, 0x104);
ASSERT_OFFSET(Menu, unk1E4, 0x1E4);
ASSERT_OFFSET(Menu, textRoom, 0x238);

typedef struct MenuPlayer {     /* 480 bytes, array at dword_7BA260 */
    int   unk00;
    int   unk04, unk08;
    Menu *root;                 /* 0x0C open menu; dword_7BA26C is this field of the first entry */
    int   unk10[2];
    float menuX, menuY;         /* 0x18 the cursor in the menu */
    float cursorX, cursorY;     /* 0x20 */
    float speedX, speedY;       /* 0x28 of the cursor, 0.625 to 2.25 */
    float stickX, stickY;       /* 0x30 */
    float slowUp, slowDown;     /* 0x38 how much the cursor is slowed in each direction, 0 to 1 */
    float slowLeft, slowRight;  /* 0x40 */
    Rect  limits;               /* 0x48 the cursor stays inside */
    float colourA[4];           /* 0x58 */
    float colourB[4];           /* 0x68 */
    int   unk78;
    float unk7C[13];            /* 0x7C */
    int   unkB0[13];            /* 0xB0 for each button: it repeats */
    float unkE4[2];             /* 0xE4 how far the left and the right column are open, percent of the screen: sub_7A7B0 */
    float unkEC[2];             /* 0xEC their alpha */
    void (*unkF4)();            /* 0xF4 */
    int   unkF8;                /* 0xF8 how the menus are drawn into a picture: 0 not, 1 to 3, sub_76810 */
    int   unkFC;                /* 0xFC they are drawn at 0, 0 of the picture */
    int   unk100;
    PlayerSettings controls;    /* 0x104 working copy while they are edited */
    ControlMap map;             /* 0x180 the layout being edited, sub_2E7AD0 */
    int   lastItem;             /* 0x1D8 highlighted before */
    Menu *unk1DC;               /* 0x1DC */
} MenuPlayer;
ASSERT_SIZE(MenuPlayer, 480);
ASSERT_OFFSET(MenuPlayer, colourA, 0x58);
ASSERT_OFFSET(MenuPlayer, slowRight, 0x44);
ASSERT_OFFSET(MenuPlayer, unkF8, 0xF8);
ASSERT_OFFSET(MenuPlayer, controls, 0x104);

typedef void (*MenuCallback)(Menu *menu);

typedef struct Date { int day, month, year; } Date;

/* text entry form, at least 912 bytes at 0x7899C0; also used by the online messages */
typedef struct RegisterForm {
    char  text[5][64];          /* 0x000 */
    int   maxLength[10];        /* 0x140 */
    int   selected[3];          /* 0x168 day/month (either order) and year */
    int   numChoices[3];        /* 0x174 for selected */
    int   field;                /* 0x180 being edited */
    int   field2;
    int   part;                 /* 0x188 of the date that is being changed, 0 to 2 */
    Date  today;               /* 0x18C */
    int   years[120];           /* 0x198 years offered */
    int   adultAge, childAge;   /* 0x378 */
    unsigned char bad;          /* 0x380 one bit for each field that is not acceptable */
    struct KeyboardPage *page;         /* 0x384 */
    int   unk388, unk38C;
} RegisterForm;
ASSERT_OFFSET(RegisterForm, maxLength, 0x140);
ASSERT_OFFSET(RegisterForm, page, 0x384);

extern Menu *dword_7613E4;                                  /* root menu */
extern Menu *dword_7BB1E8;                                  /* menu being built */
extern MenuItem *dword_7BB1D8;                              /* item being built */
extern MenuPlayer dword_7BA260[4];
extern int dword_7BA9E0;                                    /* current menu player */
void frontGoto(Menu *menu, int transition);
Menu *sub_79B70(Menu *menu, void *def);                     /* push a screen definition */
Menu *sub_79860(Menu *menu, void *def, int);
int sub_79C00(Menu *menu);                                  /* pop a screen */
int sub_7A7A0(Menu *menu);                                  /* go back */
void sub_361710(Menu *menu);                                /* the same as a callback: a jump to sub_7A7A0 */
MenuItem *sub_79D60(char *text, int id, int flags, float height, void *callback, void *draw);
void sub_75B70(int flags, char *text, float height, void *callback, void *draw);/* begin a screen */
void sub_75E70(void);                                       /* end it */
MenuItem *menuFindItem(Menu *menu, int id);
void sub_75430(MenuItem *item, int option);
int sub_757E0(void *item);
void sub_746D0(void *menu);
void sub_74860(void *menu, int id);
void sub_74910(void *menu, int id, int enabled);
void sub_74A00(int button, char *text, int, int);
void sub_74A30(int button, char *text, int, int);
void sub_71B10(int, float, int first, int second);
int sub_71880(Menu *menu, int);
int sub_71DE0(void *menu);
void sub_73C80(void);
void sub_77110(Menu *menu, int id);
void sub_771D0(Menu *menu);
void sub_77400(Menu *menu, void *def);
Menu *menuGetFocused(Menu *menu);
void sub_77F60(int, float, int, int, float, float);
int sub_78540(void);
void sub_78950(Menu *menu, int);
void sub_78980(Menu *menu);
void sub_78D80(Menu *menu);
float *sub_795B0(float height);
float *sub_795F0(void);
int sub_79710(int);
MenuItem *sub_71630(void);                   /* the item being built */
void sub_7D390(MenuItem *item, int, int, float);
void sub_7D480(int, float);
Menu *sub_7A080(Menu *menu, char *text, MenuCallback ok, MenuCallback cancel);
Menu *sub_7A270(Menu *menu, char *text, MenuCallback ok);
Menu *sub_7A610(Menu *menu, char *text, char *title);
void sub_2D8E20(char *text, unsigned int *colour, float width, int count, float);

extern MenuSounds *dword_7BA178;
extern RegisterForm dword_7899C0;
extern MenuDef off_5236DC[];                                    /* screen definitions */
extern MenuDef off_524598[];
extern MenuDef dword_4E94E4[];
void sub_71DA0(Menu *menu);
void sub_35FD90(Menu *menu);
extern float dword_7BA030, dword_7BA184, dword_7BA188;      /* screen scale */
int sub_22B90(void);
void sub_78170(float, int, float, float);
void sub_716D0(int text);                                   /* help line of the item just added */
MenuOption *menuAddOptionValue(int text, int value);        /* add an option */
void sub_71C50(int);
float sub_71C60(void);
void sub_77320(Menu *menu, float height);
void sub_781A0(void);
void sub_78320(int, int, int);                              /* begin a row */
void sub_78380(void);                                       /* end it */
void sub_783D0(void);                                       /* end of an item */
void menuBindBool(int *setting);                            /* where the choice is stored */
void menuBindValue(int *setting);
MenuItem *sub_792B0(char *text, int id, int flags, float width, float height, void *callback, void *draw);
MenuItem *sub_79DE0(char *text, int id, int flags, void *callback, void *draw);
MenuItem *sub_79460(char *text, int, int, int, int);
void sub_7D4A0(int, float);
void sub_7D4F0(int, float);
void sub_7D560(int, int, char *buffer, int size, float, int, int);

/* height of the heading of a screen; the text above it included */
static __inline float menuTop(void)
{
    return ((float)sub_22B90() + (dword_7BA188 * 0.1f) + (dword_7BA188 * 6.0f) - dword_7BA184) * dword_7BA030;
}

void sub_70F30(Menu *menu);
void sub_70F40(Menu *menu);
Menu *sub_71AA0(Menu *menu, int id);                        /* the menu itself or the nearest parent with that id */
void sub_71C70(MenuItem *item, int on);
void sub_71CF0(MenuItem *item, void *callback);
void sub_746A0(Menu *menu);
int sub_747C0(Menu *menu);
void sub_74840(Menu *menu);

struct IdSet;
struct MapTile;
void sub_70E40(Menu *);
int *sub_71750(void *item);
Menu *sub_71BE0(int, float, float);
void sub_74460(Menu *page, int id, int n);
int sub_74760(Menu *menu);
void sub_74950(Menu *menu, int item, char *text);
void sub_74990(Menu *, int button, char *text, int, int);
void sub_74B10(Menu *item);
void sub_75400(Menu *page);
void sub_75F60(Menu *, MenuItem *, int *, int *);
void sub_77140(Menu *page);
void sub_77190(Menu *page);
void sub_773B0(Menu *, Menu *);
Menu *sub_774B0(void);
void sub_77680(void);
void sub_78050(float, int);
void sub_780E0(float, int);
void sub_7D010(void);
int menuStyleSetState(int state);
void sub_17F2F0(void);
void sub_182E40(void);
int sub_1922D0(Menu *, void *, int);
void sub_199CE0(void);
void sub_1BA130(Chr *chr, int item);
void sub_2BC150(int, int);
void sub_2BD1F0(int, int);
void sub_2BD480(int numU, int numV, float radius, void *sphere);
int sub_2BE730(void);
struct IdSet *sub_2BE7C0(void);
struct GameSettings;
void sub_2C7430(Menu *, int, struct GameSettings *);
void sub_2C78F0(Menu *, int, void *);
void sub_2C9F00(Menu *, int, void *);
void sub_2CA650(Menu *, int, void *);
void sub_2CA880(void);
void sub_2DB220(int);
int sub_2DB730(void);
void sub_2E6D40(int player);
void sub_2F79E0(int sound);
void sub_2F8BD0(struct MapTile *tile);

int *menuAddOption(int text);
void sub_71CD0(void *p, int on);
__int64 sub_1B2930(void);

int *sub_746E0(void);
MenuOption *menuGetCurrentOption(MenuItem *item);
void sub_770E0(Menu *menu, int value);
void sub_77250(Menu *, float, float, float, float);
void sub_1A0AE0(Menu *menu, MenuItem *item, Rect *rect);
void sub_1A1DE0(Menu *menu);
void sub_1BFC00(Chr *chr, int item);
void sub_2D2780(void);
void sub_2E65E0(void);

Menu *menuFindChild(Menu *page, int id);
Menu *sub_78E50(Menu *menu, MenuDef *def, int);
int *sub_2D2160(void);

void sub_70C30(void *p, int a);
void sub_1BFCA0(Chr *chr, int item);

extern int dword_7BA16C;                                    /* menu sounds on */
MenuItem *sub_71A60(Menu *);
void sub_7D030(char *, char *, char *, char *);
int popupIsOpen(void);
float sub_2D8440(int);
extern int dword_4E8E54;
extern int dword_4E8E8C;
extern int dword_4E9210;
extern MenuDef off_4E9554[];
extern MenuDef off_4E9614[];
extern MenuDef off_4E98D4[];
extern MenuDef off_4E99E4[];
extern MenuDef off_4E9994[];
extern MenuDef off_4E9200[];
extern MenuDef off_52375C[];
extern MenuDef off_523830[];
extern MenuDef off_523860[];
extern MenuDef off_5238B0[];
extern MenuDef off_524568[];
extern MenuDef off_524730[];
extern MenuDef off_524A20[];
extern MenuDef off_524A40[];
extern short word_53EBCC[10];
extern int dword_6F73E8;
extern int dword_756F0C;
extern int dword_75FC08[18];
extern int dword_75FD48[];
extern int dword_762CBC;
extern int dword_774020;                                    /* there was something to upload */
extern int dword_7894FC;
extern int dword_78963C;
extern int dword_7973D0;
extern char *dword_7BB1E0;
extern MenuDef off_4E9824[];
void sub_71E20(void);
void sub_19F800(char *name, int nextScreen);
int sub_2E7EF0(void);
void sub_315E50(float alpha, int selected, float *rect, int texture, unsigned int colour, int, int count);
void sub_74AB0(Menu *, int id, int value);
void sub_32B120(Menu *menu, void *done, void *cancel, char *name);
void sub_364F20(void);
extern int dword_4E8E68;
extern MenuDef off_523890[];
extern MenuDef *dword_74FE28;                                   /* the screen to go to: a guess */
extern int dword_7613F0;
MenuItem *sub_784A0(float height);
MenuItem *sub_79680(float height, int style);
void sub_70CC0(int *list, void *def);
MenuItem *sub_715E0(void);
MenuItem *sub_719D0(Menu *menu, int row, int column);
void sub_71D00(Menu *menu);
void sub_78720(Menu *menu);
void sub_758B0(Menu *page);
void menuSetItemHidden(Menu *menu, int, int);
int sub_70EF0(void *menu, int flags);
int menuCursorInRect(Rect *rect);                                  /* is the cursor in it? */
void sub_2BF4E0(int player, int x, int y, int w, int h, float alpha);

extern float dword_7BA180;
extern float dword_7BA18C;
extern int dword_6F73B0;
extern int dword_7018B4;                                    /* no sound for a change of the highlighted item */
extern int dword_7BC5C0[];
MenuItem *sub_793E0(int, float height, void *draw);
void sub_75980(Menu *menu, int state);
void sub_785F0(Menu *menu);
extern MenuOption *dword_7BB1E4;
void sub_7E800(Menu *menu);                              /* these two fill the screens with a keyboard */
void sub_7EA30(Menu *menu);
Menu *sub_7ED30(Menu *menu, char *text, int length, float, int, int, void *done, int);
void sub_73E40(Menu *menu, float *box, int up, int down);
void sub_736F0(Menu *menu, float part);
void sub_7D5E0(int flags, float height, int *setting, int min, int max, int step, int text, int flags2);
int sub_70D30(void *menu, int i);

void sub_77360(Menu *page, float a, float b);
#endif
