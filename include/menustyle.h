#ifndef MENUSTYLE_H
#define MENUSTYLE_H
#include "types.h"

/* Menu look definitions. Four kinds of record are created by the front-end set-up code,
   each kind kept in its own linked list and looked up by id. */

typedef struct BoxStyle {           /* 0x98 */
    int   colour[5][2];             /* 0x00 */
    int   unk28[5];                 /* 0x28 */
    int   unk3C[5];                 /* 0x3C */
    int   unk50[4];                 /* 0x50 */
    int   unk60[5];                 /* 0x60 */
    int   unk74[3];                 /* 0x74 */
    float unk80;                    /* 0x80 */
    int   unk84[2];                 /* 0x84 */
    float unk8C;
    int   id;                       /* 0x90 */
    struct BoxStyle *next;          /* 0x94 */
} BoxStyle;

struct Menu;
struct MenuItem;
typedef struct ItemStyle {          /* 0xE4; Menu.style, sub_78AB0 takes the current one */
    int   flags;                    /* 0x00, 0x40 set by itemStyleSetScroll */
    int   unk04, unk08;             /* 0x08 MenuItem.kind */
    float unk0C[4];                 /* 0x0C margins of the items: left, top, right, bottom */
    float unk1C, unk20;             /* 0x1C margins of the text, Menu.marginLeft and marginRight */
    float unk24, unk28;             /* 0x24 Menu.unk74 and unk78 */
    float unk2C, unk30;             /* 0x30 height of an empty line */
    float unk34;                    /* 0x34 seconds */
    float openTime, closeTime;      /* 0x38 seconds */
    float unk40;                    /* 0x40 how far open a menu must be to take buttons */
    int   font, font2;              /* 0x44 sub_1A0AE0, sub_1A1230 */
    int   unk4C, unk50, unk54, unk58;
    float unk5C, unk60, unk64;      /* 0x5C Menu.scrollTime, unk94, unk98 */
    float unk68, unk6C;
    int   unk70;
    float unk74, unk78;             /* 0x74 left and right of the scroll bar */
    float unk7C, unk80;             /* 0x7C top and bottom of the room for a menu */
    char  pad84[0x1C];
    int   unkA0;
    int (*allowed)(struct Menu *);  /* 0xA4 may the cursor move */
    void (*unkA8)();                /* 0xA8 for button 0x40 */
    void (*drawBar)(struct Menu *); /* 0xAC in place of sub_727F0 */
    int   unkB0, unkB4, unkB8;      /* 0xB0 Menu.unk168 */
    int   unkBC;                    /* 0xBC Menu.unk1E0 */
    void (*leave)(void);            /* 0xC0 Menu.unk1E4, sub_19C8C0 */
    void (*drawBack)(struct Menu *);        /* 0xC4 in place of the four colours */
    void (*drawnItem)(struct MenuItem *);   /* 0xC8 behind each item */
    void (*drawnAll)(struct Menu *);        /* 0xCC behind all of them */
    void (*drawPicture)();          /* 0xD0 (menu, part, on, share) puts the picture on the screen */
    void (*unkD4)();                /* 0xD4 */
    void (*drawItem)();             /* 0xD8 (menu, item, place) in place of sub_72B70 */
    int   id;                       /* 0xDC */
    struct ItemStyle *next;         /* 0xE0 */
} ItemStyle;
ASSERT_SIZE(ItemStyle, 0xE4);
ASSERT_OFFSET(ItemStyle, font, 0x44);
ASSERT_OFFSET(ItemStyle, leave, 0xC0);
ASSERT_OFFSET(ItemStyle, drawItem, 0xD8);

typedef struct FrameStyle {         /* 0x18 */
    float unk00, unk04, unk08, unk0C;
    int   id;                       /* 0x10 */
    struct FrameStyle *next;        /* 0x14 */
} FrameStyle;

typedef struct MenuStyleSet {          /* 0x50 */
    int   itemStyle[8];             /* 0x00 ItemStyle id per state */
    int   boxStyle[8];              /* 0x20 BoxStyle id per state */
    int   frameStyle;               /* 0x40 */
    int   unk44;
    int   id;                       /* 0x48 */
    struct MenuStyleSet *next;         /* 0x4C */
} MenuStyleSet;

#define ALIGN16(n) (((n) + 15) & ~15)
#endif
