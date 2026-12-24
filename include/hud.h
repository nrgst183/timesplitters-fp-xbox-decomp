#ifndef HUD_H
#define HUD_H

typedef struct HudFade {
    int   item;
    float time;
    float unk08;
    int   state;            /* 0C */
    float level;            /* 10 0-1, sub_12DD80 */
} HudFade;

typedef struct HudMessage {     /* 364 bytes */
    int   type;                 /* 0x000 0 = none */
    char  text[320];            /* 0x004 */
    float time;                 /* 0x144 */
    float unk148;
    union { float slide; int unk14C; };         /* 0x14C seconds for coming in and for going out */
    float unk150, unk154;       /* 0x150 */
    int   count;                /* 0x158 */
    union {
        int unk15C[3];          /* 0x15C */
        struct { int sound, handle; struct Objective *objective; };
    };
    union { int speaker, unk168; };             /* 0x168 Chr.index of who speaks, -2 without one */
} HudMessage;

/* First-person weapon view and HUD of one player; 6012 bytes, four at dword_7A6160. Was Hud (d) and WeaponView (e). */
typedef struct Hud {
    int   weapon;               /* 0x0000 */
    union {
        int unk0004[8];
        struct {
            union { int unk04; float shown; };      /* 0x0004 how strongly it is drawn, 0 to 1 */
            int flags;          /* 0x0008 1 a bar is shown, 2 the arrow */
            float health;       /* 0x000C */
            int unk10[3];
            int unk1C;          /* 0x001C ticks */
            int healthTicks;    /* 0x0020 so long the health is still shown */
        };
    };
    int   unk0024;              /* 0x0024 */
    int   unk0028;              /* 0x0028 */
    union { int unk002C; float unk002Cf; };     /* 0x002C seconds */
    int   nextMessage;          /* 0x0030 ring index */
    int   unk0034;
    HudMessage messages[16];    /* 0x0038 */
    union {
        int unk16F8[6];
        struct {
            float needle[2];    /* 0x16F8 the level shown, 0 to 1 */
            float needleGoal[2]; /* 0x1700 where it goes */
            int closing;        /* 0x1708 the view closes and opens (guess) */
            float closed;       /* 0x170C 0 to 1 */
        };
    };
    int   unk1710;              /* 0x1710 1: see sub_12DF90 */
    union {
        int unk1714[10];
        struct {
            int unk1714_[2];
            float barLevel[2];  /* 0x171C of the large and of the small bar */
            float barChange[2]; /* 0x1724 the last change */
            float barTime[2];   /* 0x172C its time */
            float arrowAngle;   /* 0x1734 direction of the arrow */
            float arrowShown;   /* 0x1738 0 to 1 */
        };
    };
    float unk173C;              /* 0x173C */
    int   unk1740;              /* 0x1740 */
    void (*unk1744)(void);      /* 0x1744 called once when the clock has run out: sub_1446E0 */
    void (*unk1748)(int seconds);       /* 0x1748 each second */
    union { int unk174C; unsigned char rows[2]; };      /* 0x174C drawn on the left and on the right */
    int   raised;               /* 0x1750 */
    float unk1754;              /* 0x1754 */
    float unk1758;              /* 0x1758 sub_12DBA0 */
    float unk175C;              /* 0x175C */
    float unk1760;              /* 0x1760 */
    float unk1764;              /* 0x1764 */
    HudFade fade;               /* 0x1768 cleared as a whole, 20 bytes */
} Hud;
typedef char Hud_size[sizeof(Hud) == 6012 ? 1 : -1];
typedef char Hud_fade_offset[(int)&((Hud *)0)->fade == 0x1768 ? 1 : -1];
typedef char Hud_unk173C_offset[(int)&((Hud *)0)->unk173C == 0x173C ? 1 : -1];

extern Hud g_huds[4];
void sub_1405B0(int player, int button, int text);
void sub_FA3B0(int, int, int, int, int texture, int colour);
#endif
