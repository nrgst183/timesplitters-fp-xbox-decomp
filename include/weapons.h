#ifndef WEAPONS_H
#define WEAPONS_H
/* First-person guns, the weapon table and damage. */
#include "actors.h"
#include "level.h"

typedef struct WeaponAnim { short id, kind; short unk04, unk06; float unk08; } WeaponAnim;      /* 12 bytes, found by sub_1B6350; unk04, unk06, unk08: for sub_1BA020 */
typedef struct ShotSound { int sound, sound2; float range; } ShotSound;      /* 12 bytes, sub_1B6FF0 */
/* one of the two ways to fire a weapon, 124 bytes; sub_1B5660 takes the first when flags is negative */
typedef struct WeaponMode {
    int   flags;                /* 0x00 */
    int   unk04;                /* 0x04 sub_1B75E0 */
    int   unk08;
    float unk0C;                /* 0x0C seconds, added to the two below: sub_1B9340 */
    float interval, burstInterval;      /* 0x10 seconds between shots in two kinds of shooting (the names are guesses): sub_1B7ED0, sub_1B9340 */
    int   unk18;
    float unk1C;                /* 0x1C */
    float unk20;                /* 0x20 factor of the spread */
    int   rounds, rounds2;      /* 0x24 that a shot needs, sub_1B6C90 */
    int   unk2C;
    float unk30;
    ShotSound shot[2];          /* 0x34 [1] in some modes with several players: sub_1B6FF0 */
    int   sound;                /* 0x4C sub_1B9DC0 */
    float soundDelay;           /* 0x50 */
    int   unk54;                /* 0x54 -1 none */
    float unk58, unk5C;         /* 0x58 spread of what flies out at a shot (half circles), and its speed: sub_F7070 */
    int   unk60;                /* 0x60 -1 none; for the damage, f/gun.c */
    int   shake;                /* 0x64 index into dword_4ED3C0 */
    int   unk68;                /* 0x68 -1 none, for sub_DFEC0 */
    float unk6C;
    int   *emitters, *emitters2;        /* 0x70 of the first-person gun and of the other, end with -1 */
    float unk78;                /* 0x78 random part of the pitch, sub_1B6FF0 */
} WeaponMode;
ASSERT_SIZE(WeaponMode, 124);
ASSERT_OFFSET(WeaponMode, sound, 0x4C);

typedef struct WeaponDef {      /* 668 bytes, array at off_4F9BAC */
    int   unk00;                /* 0x00 -1: sub_1B7CC0 */
    int   unk04[2];
    int   unk0C;                /* 0x0C returned by sub_12F50 */
    int   unk10;
    int   ammo;                 /* 0x14 ammo type, 0 = none */
    int   clipSize;             /* 0x18 0 or 1: fires from the carried rounds, sub_1B6D10 */
    int   ammo2;                /* 0x1C 0 = the same as ammo */
    int   clipSize2;            /* 0x20 */
    short storyRounds, storyRounds2;    /* 0x24 given with it in story mode, sub_1BF000 */
    short clip, clip2;          /* 0x28, 0x2A */
    int   unk2C;
    int   pickupSound;          /* 0x30 sub_1BFCA0 */
    float unk34, unk38;         /* 0x34 sub_1B9950, sub_1B9980 */
    Vec3  unk3C;                /* 0x3C place of the gun through the scope, and usual (guess) */
    Vec3  unk48;                /* 0x48 its angles */
    int   unk54;                /* 0x54 9: its textures are in group 0x40000, sub_1B5C70 */
    int   unk58;                /* 0x58 in place of unk54 while sub_1B5840 holds, -1: none */
    float viewScale[3];         /* 0x5C factors of the angles of the view, sub_1B7D00 */
    WeaponMode mode[2];         /* 0x68 */
    char  pad160[8];
    float unk168, unk16C;       /* 0x168 part of an animation, from and to */
    float unk170;               /* 0x170 compared with Gun.unkF0, sub_1B8160 */
    char  pad174[0x1C];
    WeaponAnim *anims;          /* 0x190 */
    int   numAnims;             /* 0x194 */
    Vec3  unk198, unk1A4, unk1B0, unk1BC;       /* 0x198 places of the gun, the case of sub_1C1F90 decides */
    float unk1C8, unk1CC, unk1D0, unk1D4, unk1D8, unk1DC, unk1E0;       /* 0x1C8 how far it moves with the view */
    int   unk1E4[2];            /* 0x1E4 attachment points (part << 16 | point), -1 = none, by the third argument of sub_1BB2F0 */
    int   unk1EC, unk1F0;       /* 0x1EC the same, for Gun.unk10 and unk20: sub_1C0110 */
    char  pad1F4[4];
    int   unk1F8;               /* 0x1F8 returned by sub_1B7E80 when > 0 */
    float unk1FC, unk200, unk204, unk208;       /* 0x1FC */
    char  pad20C[8];
    int   unk214[2];            /* 0x214 an attachment point of the hand(?), sub_1BB2F0 */
    char  pad21C[0x20];
    int   points[4];            /* 0x23C part << 16 | point, -1 = none: sub_1B7260. The number of entries is what fits */
    int   unk24C, unk250;       /* 0x24C sub_1B98F0, sub_1B9920 */
    char  pad254[0x40];
    int (*handler)();           /* 0x294 event handler, called with four arguments by sub_1B56A0 */
    float unk298;               /* 0x298 seconds, HeldGun.unk110 */
} WeaponDef;
ASSERT_SIZE(WeaponDef, 668);
ASSERT_OFFSET(WeaponDef, clip, 0x28);
ASSERT_OFFSET(WeaponDef, mode, 0x68);
ASSERT_OFFSET(WeaponDef, unk170, 0x170);
ASSERT_OFFSET(WeaponDef, anims, 0x190);
ASSERT_OFFSET(WeaponDef, points, 0x23C);
ASSERT_OFFSET(WeaponDef, handler, 0x294);

typedef struct AmmoLook {       /* how the rounds of a weapon are shown, 32 bytes */
    int   kind;                 /* 0x00 1 and 5: only the number, 2 a picture, 4 rows of pictures */
    int   texture, texture2;
    unsigned int colour, colour2;
    float scale;                /* 0x14 */
    int   width;                /* 0x18 0 = worked out */
    int  *parts;                /* 0x1C */
} AmmoLook;

typedef struct AmmoDef {        /* 224 bytes */
    int   max;                  /* 0x00 rounds; seconds when flags & 1, sub_1B58E0 */
    int   picture;              /* 0x04 of the ammunition, -1 none */
    unsigned char flags;        /* 0x08 */
    AmmoLook looks[4];          /* 0x0C */
    int   text;                 /* 0x8C sub_2FE7A0 */
    int   model;                /* 0x90 sub_2FE800 */
    int   model2;               /* 0x94 -1 none, sub_1B6070 */
    char  pad98[0x48];
} AmmoDef;
ASSERT_SIZE(AmmoDef, 224);

/* part of a gun shown or hidden, remembered by sub_1B5750; 16 bytes */
typedef struct PartChange {
    unsigned int prop;          /* 0x00 id, 0 = free */
    int   part;
    int   shown;
    int   tick;                 /* 0x0C */
} PartChange;
ASSERT_SIZE(PartChange, 16);

/* how a weapon is shown in the menus, 84 bytes, 70 at 0x4FB190 */
typedef struct WeaponInfo {
    int   name;                 /* 0x00 text */
    int   unk04;
    int   model;                /* 0x08 -1 = none */
    int   unk0C;
    float scale;                /* 0x10 */
    Vec3  rot;                  /* 0x14 */
    char  pad20[0x30];
    void (*firstPickup)(int controller); /* 0x50 called when it is picked up for the first time in story mode, sub_1BFCA0 */
} WeaponInfo;
ASSERT_SIZE(WeaponInfo, 84);
ASSERT_OFFSET(WeaponInfo, rot, 0x14);

/* what can be picked up or carried, 60 bytes, 70 at 0x4FA128 (sub_1B6B40 walks them up to 0x4FB190) */
typedef struct ItemInfo {
    int   flags;                /* 0x00 4, 8, 0x10, 0x80: sub_1B66B0 */
    int   unk04, unk08;
    int   weapons[2];           /* 0x0C index into off_4F9BAC, -1 = none */
    int   mode;                 /* 0x14 Gun.mode at the start */
    char *animFile;             /* 0x18 archive with its animations, sub_1C8540 */
    Cond  cond;                 /* 0x1C */
    float unk30, unk34;         /* 0x30 sub_1B9AD0, sub_1B9AB0 */
    int   group;                /* 0x38 a number: an item without flags 4 and 8 starts a new group, sub_1B6B40 */
} ItemInfo;
ASSERT_SIZE(ItemInfo, 60);
ASSERT_OFFSET(ItemInfo, weapons, 0x0C);
ASSERT_OFFSET(ItemInfo, cond, 0x1C);

typedef struct GunDef { char pad00[84]; } GunDef;      /* array at dword_4DDAE8, by Pickup.type */

/* One hit, passed to the damage code and to the hit functions of props (Prop.onHit); 92 bytes.
   Earlier names: ShotDef, HitInfo, Impact, Trigger (g). */
typedef struct Damage {
    Prop *target;               /* 0x00 */
    Prop *weapon;               /* 0x04 */
    Prop *attacker;             /* 0x08 */
    Prop *unk0C;                /* 0x0C sub_203250 */
    struct Chr *unk10;          /* 0x10 from 0x104 of a projectile */
    int   unk14;                /* 0x14 */
    int   type;                 /* 0x18 index into DamageType, -1 = none */
    int   unk1C;
    float amount;               /* 0x20 */
    int   unk24;                /* 0x24 -1 when unused */
    Vec3 *position;             /* 0x28 */
    Vec3 *unk2C;                /* 0x2C normal of the surface */
    Vec3 *direction;            /* 0x30 */
    float unk34;
    int   *unk38;               /* 0x38 [1] is the part that was hit, sub_2214E0 */
    int   unk3C;
    int   unk40, unk44;
    int   unk48;
    float unk4C, unk50;         /* 0x4C for sub_120220 when both > 0 */
    float unk54, unk58;         /* 0x54 an explosion: distance or reach, and strength; sub_BB850 */
} Damage;
ASSERT_SIZE(Damage, 92);
ASSERT_OFFSET(Damage, type, 0x18);
ASSERT_OFFSET(Damage, unk48, 0x48);

/* a way to do damage and, for most, the projectile that does it; 64 bytes, 54 at dword_4DEB28 (sub_DC960 and sub_DC9E0 use
   that address as the base). Was SkinDef; j/propsound.c saw only the flags, at off_4DEB54. */
typedef struct DamageType {
    int   pool;                 /* 0x00 0-3, which list of projectiles: sub_DC4A0 */
    int   unk04[3];             /* 0x04 given out by sub_DCA40; the table holds floats from 0 to 1 */
    float unk10, unk14;         /* 0x10 for Player.unkFBC, unkFC0 */
    int   unk18;                /* 0x18 surface of the mark it leaves, 1-4 */
    unsigned int colour;        /* 0x1C of the mark, sub_114880 */
    float size;                 /* 0x20 */
    unsigned int colour2;       /* 0x24 for another setting of the game */
    float size2;                /* 0x28 */
    int   flags;                /* 0x2C */
    void (*unk30)();            /* 0x30 functions, compared with 0xE1650 and 0xF2B80 by 0xF4830 */
    void (*unk34)();            /* 0x34 */
    void (*update)(struct Projectile *); /* 0x38 each tick, sub_DC960 */
    void (*draw)(struct Projectile *);    /* 0x3C sub_DC9E0 */
} DamageType;
ASSERT_SIZE(DamageType, 64);
ASSERT_OFFSET(DamageType, flags, 0x2C);
ASSERT_OFFSET(DamageType, update, 0x38);

/* how many projectiles of each type an owner has */
typedef struct ProjectileCounts { int type18, type16, type17, type19, type14, type32, type33; } ProjectileCounts;

void sub_257760(Damage *hit);
void sub_172170(Damage *hit);
void sub_1711D0(Damage *hit, int);

void sub_AD510(int type, Vec3 *pos, Vec3 *dir, int count, float, int);  /* break off pieces */
void sub_BA230(Damage *hit);
void sub_27C2F0(Damage *hit);

void sub_B3B00(HeldGun *gun);

/* what a character without a player may fire now: the answer of sub_1B9340, 48 bytes (names guessed) */
typedef struct FireChoice {
    int   first[2], first2[2];  /* 0x00 by mode */
    int   second[2], second2[2]; /* 0x10 */
    int   unk20;                /* 0x20 waited long enough for something */
    int   empty[2];             /* 0x24 no rounds for the mode */
    int   allEmpty;             /* 0x2C */
} FireChoice;
ASSERT_SIZE(FireChoice, 48);
void sub_1B9340(int flags, Chr *chr, FireChoice *out);
int  sub_1BB5C0(Prop *prop, int hand, int mode, int looped);
void sub_1BE870(Prop *prop, int hand);
int *sub_1B5660(WeaponDef *def, int mode);
void sub_1B9CF0(Chr *chr, int item);
int  sub_1BA8F0(Chr *chr, int item, int wrap);
int  sub_1BA9B0(Chr *chr, int item, int wrap);
int  sub_1C0080(Chr *chr, int item);
void sub_C2090(Prop *item, Chr *chr, HeldGun *gun);

/* how characters without a player use a weapon, 36 bytes, by weapon (guess) */
typedef struct WeaponReach {
    int   kind;
    int   story, other;         /* 0x04 shots in a row in story mode and otherwise */
    float wait[6];              /* 0x0C */
} WeaponReach;
ASSERT_SIZE(WeaponReach, 36);
extern WeaponReach dword_4ECA78[66];

/* pictures of an item, 20 bytes */
typedef struct ItemPicture {
    int   texture, texture2;    /* 0x00 the second is the glow */
    float width, height;        /* 0x08 it is drawn with in the row of weapons, parts of its box */
    int   unk10;
} ItemPicture;
ASSERT_SIZE(ItemPicture, 20);
extern ItemPicture dword_4F9BB0[70];
extern ItemInfo dword_4FA128[70];
extern WeaponDef *off_4F9BAC;                               /* 66 of them, at 0x4EEF74 */
extern AmmoDef dword_4EA3F8[44];
extern PartChange dword_759EE0[20];
extern DamageType dword_4DEB28[54];
extern WeaponInfo dword_4FB190[70];
void sub_B91F0(Damage *hit);
void sub_BB6C0(Damage *hit);
struct Projectile *sub_EA9C0(int type, Vec3 *pos, Vec3 *dir, float seconds, Prop *prop, Chr *chr, int, int, int room, int flags, int, float);/* fire a projectile; its prop comes from chr when there is one */
void sub_1B8530(HeldGun *held, Vec3 *pos, int aside);
int sub_1BA220(Chr *chr, int ammo, int count);
void sub_1BA300(Chr *chr, HeldGun *held, Gun *gun, int ammo, int rounds, int clipSize);
int sub_1BADD0(Chr *chr, int item);
int sub_1BAE40(Chr *chr, int item);
void sub_1BFE60(Chr *chr, int weapon, short *ammo);
void sub_1B9B80(Gun *gun, HeldGun *held, int mode);
extern int dword_4FC888[70];                                /* items in the order of the weapon menu (guess) */
int sub_1B56A0(int event, int weapon, Gun *gun, HeldGun *held, int);/* call the event handler of a weapon */
int sub_12F70(int event, Gun *gun, HeldGun *held, int);     /* the same for the weapon of gun, or of held */
void sub_AE8E0(int type, Vec3 *pos, Vec3 *dir, int, float); /* sub_AD510 with 0 */
int projectileCountTargeting(Chr *chr);
void projectileCountOwned(Prop *owner, ProjectileCounts *counts);
void projectileCountOwnedPart(Prop *owner, int part, ProjectileCounts *counts); /* those tied to one part of the owner */

void sub_AD910(Damage *);
void sub_AE240(Prop *p, float seconds, int flags);
void sub_BABA0(Damage *hit);
void sub_BD090(Prop *prop);
void sub_D5480(Damage *hit);

void sub_BD190(Damage *hit);

void sub_BD650(Damage *hit);
void sub_12A590(Prop *prop, Damage *hit, float force, Vec3 *box);
void sub_1BB2F0(Player *unused, Gun *gun, int which);

extern GunDef dword_4DDAE8[31];                             /* by Pickup.type; the count is what fits, 52 bytes of something else are left, as in dword_4DAD48; no loop shows it */
extern int dword_4FC9A0[47];                                /* animation frames at which a charge ticks: a guess */
extern float dword_759ED0;
extern int dword_759ED8;
extern int dword_791D50[4];                                 /* render target of the scope picture per player, -1 = none */
void sub_DC550(struct Projectile *p);
void sub_E10E0(struct Projectile *p, float a);
int sub_1BA410(Chr *chr, int item, int a);
void sub_1BFAA0(Chr *chr, int item);

int sub_1B2FD0(int stat);
int sub_1B99B0(int item);
int sub_1B99F0(int item);
void sub_1B7D00(Player *player, int weapon);
int sub_1B9300(int weapon, int mode);
int sub_1B98F0(int weapon);
int sub_1B9920(int weapon);
#endif
