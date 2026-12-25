#ifndef EFFECTS_H
#define EFFECTS_H
/* Live particle emitters, light and model effects, and screen overlays. */
#include "types.h"
#include "actors.h"

/* The two names below are the wrong way round: Emitter.def points to a ParticleDef (position, how long and how much
   it releases), whose field "id" is the address of the EmitterDef that holds life time, colours and size. */
typedef struct ParticleDef {            /* 0x84 bytes, how particles are released */
    int   unk00;            /* 7: never switched by the clock */
    int   unk04;            /* first Emitter.flags */
    Vec3  pos;              /* 08 */
    Vec3  rot;              /* 14 */
    float unk20;
    float unk24;
    float unk28;
    float unk2C;
    float unk30;
    float duration;         /* 34 */
    float unk38;
    float unk3C;
    float unk40;
    float unk44;
    float unk48;
    int   id;               /* 4C an EmitterDef * */
    float *unk50;           /* 50 a record with floats at 0x0C and 0x2C, sub_10D890 */
    union {                 /* 54 */
        int   unk54;        /* bit of the clock's flags, -1 = none (sub_6F3E0) */
        void (*place)(struct Emitter *e, Vec3 *out, Vec3 *origin);  /* when unk00 is 7, sub_10C660 */
    };
    Vec3  scale;            /* 58 */
    float unk64[3];         /* 64 angles, sub_10C660 */
    float unk70;
    float unk74;
    float unk78;
    float unk7C;
    float unk80;
} ParticleDef;

typedef struct EmitterKey {            /* key pair in EmitterDef */
    float time;
    float value;
} EmitterKey;

typedef struct EmitterDef {            /* 0xCC bytes, how one kind of particle looks */
    int   unk00;
    float unk04;
    float unk08;
    int   shape;            /* 0C */
    int   unk10;
    int   unk14;            /* 14 0 or 1: sub_19D70(1) or (2) before drawing, sub_111FC0 */
    int   unk18;
    float unk1C;
    int   unk20;
    int   unk24;
    float unk28;
    int   unk2C;
    int   unk30;
    int   numKeys;          /* 34 */
    EmitterKey keys[5];     /* 38 */
    float unk60;
    float unk64;
    float unk68;
    float unk6C;
    float unk70;
    float unk74;
    float unk78;
    float unk7C;
    float unk80;
    float unk84;
    float unk88;
    float unk8C;
    float unk90;
    float unk94;
    float unk98;
    union {
        struct { float unk9C, scale; } s;
        Vec3 corners[4];    /* 9C */
    } u;
} EmitterDef;

typedef struct Particle {   /* 52 bytes; a line (shape 2) takes two of them */
    Vec3  pos;
    Vec3  vel;              /* 0C */
    float unk18;
    float spin, spinSpeed;  /* 1C */
    float life, age;        /* 24 */
    int   colour;           /* 2C added to the colour of the EmitterDef */
    float random;           /* 30 mixes the two sizes */
} Particle;
ASSERT_SIZE(Particle, 52);

typedef struct SpinParticle {   /* 88 bytes, shapes 5 and 6 */
    Particle p;
    Vec3  axis;             /* 34 */
    Vec3  up;               /* 40 */
    Vec3  turn;             /* 4C how it turns */
} SpinParticle;
ASSERT_SIZE(SpinParticle, 88);

typedef struct FieldDef {            /* 0x38 bytes */
    Vec3  pos;
    float unk0C;
    float unk10;
    int   unk14;
    int   unk18;
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
    float unk2C;
    int   unk30;
    int   unk34;
} FieldDef;
ASSERT_SIZE(ParticleDef, 0x84);
ASSERT_SIZE(EmitterDef, 0xCC);
ASSERT_SIZE(FieldDef, 0x38);

typedef struct Emitter {    /* 0xF8 bytes */
    struct Emitter **handle;    /* cleared when the emitter is freed */
    unsigned int flags;         /* 04 */
    unsigned int flags2;        /* 08 */
    ParticleDef *def;           /* 0C */
    unsigned char unk10;        /* 10 on or off, sub_284720 */
    unsigned char unk11;
    unsigned char active;       /* 12 */
    unsigned char unk13;
    Vec3  pos;                  /* 14 */
    float unk20[3];             /* 20 a position */
    Vec3  rot;                  /* 2C */
    float age;                  /* 38 sub_110D30 */
    int   unk3C;
    void *particles;            /* 40 */
    int   unk44;
    int   unk48;
    int   unk4C;
    int   state;                /* 50 */
    float unk54;                /* 54 part of a particle that is left over, sub_10D890 */
    float time;                 /* 58 */
    float unk5C;
    float length;               /* 60 */
    float unk64;
    float unk68;
    float unk6C;
    float unk70;
    float unk74;
    int   playerMask;           /* 78 */
    int   visibleMask;          /* 7C */
    int   unk80;
    float groundY;              /* 84 */
    void *owner;                /* 88 */
    int   part;                 /* 8C of the owner's model, sub_111DF0 */
    char  visible[4];           /* 90 for each view, sub_110D30 */
    int   unk94;
    Vec3  unk98;
    float unkA4[2];
    float radius;               /* AC */
    Vec3  boxMin;               /* B0 */
    Vec3  boxMax;               /* BC */
    Vec3  worldMin;             /* C8 */
    Vec3  worldMax;             /* D4 */
    int   numRooms;             /* E0 */
    unsigned char rooms[12];    /* E4 */
    struct Emitter *prev;       /* F0 */
    struct Emitter *next;       /* F4 */
} Emitter;
typedef struct Fx {
    int   type;             /* -1 when unused */
    int   subType;          /* 04 */
    unsigned int flags;     /* 08 */
    float unk0C;
    float unk10;
    struct Fx **handle;     /* 14, cleared when freed */
    void *data;             /* 18 */
    int   time;             /* 1C */
    Vec3  pos;              /* 20 */
    float unk2C;
    float coneAngle;        /* 30 */
    int   playerMask;       /* 34 */
    float brightness;       /* 38 */
    Vec3  colour;           /* 3C */
    Vec3  unk48;            /* 48 sub_1006D0 */
    Vec3  unk54;            /* 54 start direction(?), sub_100260 */
    struct Fx *prev;        /* 60 */
    struct Fx *next;        /* 64 */
    Vec3  localMin;         /* 68 sub_FFF70 */
    Vec3  localMax;
    Vec3  worldMin;         /* 80 sub_FFC50 */
    Vec3  worldMax;
    int   numRooms;         /* 98 */
    int   rooms[12];        /* 9C */
    struct FxLight *unkCC;      /* CC the first of a chain, sub_10A760 */
} Fx;

typedef struct FxLight {    /* a chain of these hangs on some effects; only what sub_10A760 uses is known */
    char  pad00[0x40];
    struct FxLight *next;   /* 40 */
    unsigned int flags;     /* 44 like those of Fx */
    int   numRooms;         /* 48 */
    int   rooms[1];         /* 4C length not known */
} FxLight;

/* Prop.data of kind 0x80: things that swing, leak and burst when they are shot; 352 bytes, 30 at dword_72F730. The names are guesses. */
typedef struct BreakData {
    int  *unk00;                /* 0x000 */
    void (*unk04)(int *);       /* 0x004 called with unk00 when the prop is freed */
    float *unk08;               /* 0x008 a speed */
    char  pad00C[4];
    float unk10;                /* 0x010 rate or scale */
    float unk14, unk18, unk1C;  /* 0x014 1.0 at first */
    char  pad020[0x80];
    int   nextLeak;             /* 0x0A0 the emitter that is used next, 0 to 7 */
    float unkA4;                /* 0x0A4 amount that ran out so far */
    float unkA8;                /* 0x0A8 limit of unkA4 */
    int   leakKind;             /* 0x0AC what comes out: index of unk_7313F0, 5 has another sound */
    Vec3  unk0B0;               /* 0x0B0 an axis for matFromAxisAngle, sub_1DDE30 */
    Vec3  unk0BC;               /* 0x0BC a direction, sub_AB530 */
    union { float hitSensitivity; int leakByte; };  /* 0x0C8 how strongly a hit moves it: sub_1DDE30 (name: TS2 demo (A)); for what leaks a number for its emitters, sub_10E780 */
    float windSensitivity;      /* 0x0CC how strongly the wind moves it: sub_1DDF10. Name: TS2 demo (A) */
    float gravity;              /* 0x0D0 */
    float damping;              /* 0x0D4 */
    float limit;                /* 0x0D8 largest angle, 0 = none */
    float unk0DC;               /* 0x0DC */
    float angle;                /* 0x0E0 degrees */
    float speed;                /* 0x0E4 */
    float unk0E8, unk0EC;       /* 0x0E8 degrees about x and z, and their speeds: sub_1F08C0 */
    float unk0F0, unk0F4;
    char  pad0F8[4];
    int   sound;                /* 0x0FC */
    struct Fx *fx[10];          /* 0x100 */
    Emitter *emitters[10];      /* 0x128 */
    int   unk150;               /* 0x150 tick */
    int   flags;                /* 0x154 */
    int   unk158;               /* 0x158 -1 at first */
    int   unk15C;
} BreakData;
ASSERT_SIZE(BreakData, 352);

typedef struct Flash {          /* 52 bytes */
    int   type;
    float time;
    float duration;
    Vec3  dir;
    Vec3  unk18;                /* 0x18 a direction, sub_FA540 */
    float unk24;
    float x, y;                 /* 0x28 the middle on the screen, type 4: sub_FBA60 */
    float unk30;                /* 0x30 the third value of worldToScreen */
} Flash;

/* full-screen overlay of one player (damage flashes, fades, scope position); 472 bytes, array at 0x73AE08 */
typedef struct Overlay {
    float lowerScale;           /* 0x000 lowered copies, sub_F8B10: the names are guesses */
    int   lowerCount, lowerAlpha;       /* 0x004 */
    float unk00C;               /* 0x00C strength of sub_F8F70 */
    int   unk010;               /* 0x010 */
    int   alpha;                /* 0x014 */
    int   unk018;
    int   red, green, blue;     /* 0x01C a colour with its alpha: sub_110D30 */
    int   colourAlpha;          /* 0x028 */
    int   addRed, addGreen, addBlue;    /* 0x02C a second colour. Were x and y, wrong */
    int   unk038[4];            /* 0x038 cleared each tick, sub_FE000 */
    int   unk48;                /* 0x048 sub_119F30 */
    int   unk04C, unk050;       /* 0x04C 0, sub_FD840 */
    int   cellWidth, cellHeight;        /* 0x054 of the heat, dword_7AD29C and dword_7AF31C */
    int   unk05C, unk060;       /* 0x05C two alphas, sub_FE990 */
    int   left, right, top, bottom;     /* 0x064 of an area that is distorted, sub_F9B10 */
    int   unk074, unk078;       /* 0x074 number and colour of sub_F9CB0 */
    float unk07C;               /* 0x07C its step */
    int   glow, glow084;        /* 0x080 on, and a number */
    float glowStrength;         /* 0x088 0 to 1 */
    int   glowColour;           /* 0x08C */
    int   unk090, unk094;       /* 0x090 switches of sub_FE610 and sub_F9E70 */
    int   unk098, unk09C, unk0A0;       /* 0x098 alphas */
    Flash flashes[5];           /* 0x0A4 */
    int   unk1A8;
    float unk1AC;
    int   unk1B0;
    float unk1B4;
    float unk1B8;
    float unk1BC;               /* 0x1BC share of the health that was lost, sub_FD520 */
    int   unk1C0;
    int   unk1C4[5];
} Overlay;
ASSERT_SIZE(Overlay, 472);

/* a vertex of a prop, 20 bytes, sub_3416F0 */
typedef struct MeshPlace { struct Prop *prop; int part; Vec3 pos; } MeshPlace;

/* one of the three lines from a TextOverlay to something in the room, 104 bytes, sub_341A40 */
typedef struct OverlayRay {
    Vec3  start;                    /* 0x00 from the middle of the overlay */
    Vec3  near[2], far[2];          /* 0x0C points between, moved at random */
    Vec3  end;                      /* 0x3C */
    float time, duration;           /* 0x48 seconds until it goes to another place */
    MeshPlace place;                /* 0x50 */
    int   unk64;                    /* 0x64 sub_157CC0 at the last tick */
} OverlayRay;
ASSERT_SIZE(OverlayRay, 104);

/* text shown in the world, 608 bytes; found by its handle */
typedef struct TextOverlay {            /* 0x260 */
    int   id;                       /* 0x000 -1 when free */
    int   state;                    /* 0x004 1 fade in, 2 shown, 3 fade out */
    float time;                     /* 0x008 */
    float duration;                 /* 0x00C */
    int   room;                     /* 0x010 sub_342F60 */
    Vec3  unk014;                   /* 0x014 places */
    Vec3  unk020;                   /* 0x020 the one it is moved by */
    Vec3  unk02C, unk038;
    float turn;                     /* 0x044 degrees */
    Vec3  up, side, front;          /* 0x048 its axes, sub_343550 */
    float unk06C, unk070;
    int   prevTexture, texture;     /* 0x074 -1 none: sub_341980 */
    int   prevColour, colour;       /* 0x07C */
    float mix;                      /* 0x084 how far the two are mixed */
    float mixTime;                  /* 0x088 seconds */
    float unk08C, unk090;           /* 0x08C go round between 0 and 1 */
    float shown;                    /* 0x094 goes to 1 while there is a picture, to 0 without */
    float unk098, unk09C;           /* 0x098 size, 0x09C alpha */
    OverlayRay ray[3];              /* 0x0A0 */
    int   preset;                   /* 0x1D8 */
    int   unk1DC;                   /* 0x1DC 1 while any of these is not 0, 0x343070 */
    unsigned char visible[6][20];   /* 0x1E0 by view and point of the overlay, 0 to 255: sub_342F60 */
    int   sound;                    /* 0x258 */
    float unk25C;
} TextOverlay;
ASSERT_SIZE(TextOverlay, 608);
ASSERT_OFFSET(TextOverlay, unk098, 0x98);
ASSERT_OFFSET(TextOverlay, preset, 0x1D8);

ASSERT_OFFSET(Overlay, addBlue, 0x34);
ASSERT_OFFSET(Overlay, unk1A8, 0x1A8);
ASSERT_SIZE(Emitter, 248);
ASSERT_OFFSET(Emitter, active, 0x12);
ASSERT_OFFSET(Emitter, owner, 0x88);
ASSERT_SIZE(Fx, 208);
ASSERT_OFFSET(Fx, handle, 0x14);

typedef struct ModelSurface {   /* 10 bytes, a list for each part and group ends with a negative last */
    short material;
    unsigned char count;    /* 02 vertices, sub_1F48A0 */
    signed char last;       /* 03 < 0: behind the last one */
    short unk04;
    unsigned short first;   /* 06 first vertex, vtxReadPos4 */
    short unk08;
} ModelSurface;

typedef struct ClothStyle {     /* 32 bytes, at 0x4E8D98 by FlagStyle.texture */
    int   unk00;
    int   texture;          /* 04 */
    float unk08, unk0C;
    float unk10[4];
} ClothStyle;
ASSERT_SIZE(ClothStyle, 32);

typedef struct FlagStyle {  /* 52 bytes */
    int   flags;            /* 00 */
    int   texture;          /* 04 one cloth for each; index of its ClothStyle */
    float unk08[2];         /* 08 direction of the wind in the picture (guess, like the next three): sub_127500 */
    float unk10, unk14, unk18;      /* 10 a speed, strength, friction */
    int   unk1C;
    float unk20, unk24;     /* 20 how opaque, how much it shines: sub_127830 */
    float unk28, unk2C, unk30;      /* 28 sub_194B00 */
} FlagStyle;
ASSERT_SIZE(FlagStyle, 52);

typedef struct Cloth {      /* 252 bytes, 5 of them: ripples drawn into textures, sub_194A10 to sub_1956A0 */
    int   texture;          /* 00 -1 when free */
    int   unk04[6];
    ClothStyle *style;      /* 1C */
    int  *targets;          /* 20 four textures that are drawn to */
    int   front, back, unk2C, unk30;        /* 24 which of them */
    struct { float x, y, size; } drop[16];  /* 34 */
    int   numDrops;         /* F4 */
    int   unkF8;
} Cloth;
ASSERT_SIZE(Cloth, 252);
ASSERT_OFFSET(Cloth, numDrops, 0xF4);

typedef struct FlagSheet {  /* 40 bytes, a flat cloth that lies on no prop */
    float width, height;
    int   columns, rows;    /* 08 */
    float scaleU, scaleV;   /* 10 */
    unsigned int colour[4]; /* 18 of its corners: this side left and right, the far side left and right */
} FlagSheet;
ASSERT_SIZE(FlagSheet, 40);

typedef struct Flag {       /* 192 bytes, 10 of them */
    FlagStyle *style;
    FlagSheet *sheet;
    Vec3  pos;              /* 08 when it belongs to no prop */
    int   unk14[3];
    int   unk20;
    int   flags;            /* 24 */
    Prop *prop;             /* 28 */
    int   numSurfaces;      /* 2C where the cloth is on the prop */
    ModelSurface *surface[10];  /* 30 */
    int  *group[10];        /* 58 */
    struct SurfaceIndices *strip[10];       /* 80 */
    float unkA8, unkAC, unkB0, unkB4, unkB8;
    Cloth *cloth;           /* BC */
} Flag;
ASSERT_SIZE(Flag, 192);

extern FlagStyle unk_515EC0[6];
void sub_194A10(int n, Cloth *cloth);
void sub_194A60(void);
void sub_194B00(int n, Cloth *cloth);
void sub_1956A0(Cloth *cloth);

int sub_111AE0(Emitter **handle, ParticleDef *def, int flags, Vec3 *pos, Vec3 *rot);   /* flags are added to Emitter.flags; 0 when no emitter
                                                                               is free or it was dropped at once */
void fxSetConeAngle(Fx *fx, float angle);
void sub_1252C0(ChrFx *fx, float amount, Prop *attacker);
void sub_126260(ChrFx *fx, Prop *attacker);
void sub_124C90(ChrFx *fx);
void sub_121B20(ChrFx *fx);
void sub_341A10(TextOverlay *overlay, float seconds);       /* fade out */
void sub_3445E0(TextOverlay *overlay, float seconds);       /* fade in */

extern Emitter *dword_7AD288;                               /* a dummy, used when a prop has no emitter */
extern Emitter *g_lastEmitter;
extern int g_numLabels;
struct Puff *puffAdd(int type, int room, Vec3 *pos, Vec3 *vel, float scale, float, float);
struct Puff *puffAddInRoom(int type, Prop *prop, Vec3 *pos, Vec3 *vel, float scale, float a6, float a7);   /* one of the rooms of the prop */
void sub_13BF40(Vec3 *pos, unsigned short points);                            /* show points at a place */

struct Projectile *sub_EFBD0(int type, int a, Vec3 *pos, Vec3 *dir, Prop *b, Prop *c, float d, int e);
int emitterValid(Emitter *e);
void emitterRelease(Emitter *e);

void fxFree(Fx *fx);
void flagRemove(struct Flag *flag);
Flag *sub_128440(int n, int model, FlagSheet *sheet, Vec3 *pos, Vec3 *rot);
struct Flag *sub_128320(Prop *prop);                        /* one for a prop with a cloth surface */

void sub_DFEC0(int, int, float, int, Vec3 *pos, Vec3 *dir, int);
void sub_E0520(Prop *p);
void sub_E1100(Recoil *recoil);
Overlay *overlayCurrent(void);
void sub_FEEA0(void);
void emitterSetFlags(Emitter *e, int set, int clear);
void emitterEnable(Emitter *e);
void emitterDisable(Emitter *e);
void emitterRestart(Emitter *e);
void emitterSetPos(Emitter *e, Vec3 *pos);
void emitterSetRot(Emitter *e, Vec3 *rot);
void emitterSetRoom(Emitter *e, int room);
void emitterSetLength(Emitter *e, float length);
void emitterSetGround(Emitter *e, float y);
void sub_10E780(Emitter *e, int a);                         /* Emitter.unk13 */
void sub_10ECB0(Emitter *e, float a);                       /* Emitter.unk64 */
void sub_10EB90(Emitter *e, float a);
void ownerDisableEmitters(Prop *o);
void sub_10ECD0(Prop *owner, Emitter *e, Mtx *m, int usePart);
void sub_111510(float a, float b, float c, float d);
void sub_111680(int a1, int a2, int a3, float value, float start, float in, float out);
void sub_1117D0(int a, float b);
void sub_1117F0(float a, float b, float c, float d, float e, float f);
void sub_111860(float a, float b, float c, float d);
void sub_111840(float a, float b);
void sub_111920(float a, float b, float c, float d);
void sub_111960(float a);
void sub_115D00(void);
void sub_11D240(void);
void sub_11D920(ChrFx *fx);
void sub_12D810(int player, int type);

void fxSetBrightness(Fx *fx, float brightness);
void particleDefInit(ParticleDef *def, int id, int a3, int a4, float a5, float a6, float a7);
void emitterDefInit(EmitterDef *def, int shape, int a3, int a4, float a5, int a6, int a7, float a8);

void sub_10EB10(Emitter *e, float a, float b);

void sub_378530(int *handle, int, Vec3 *pos, Vec3 *dir, int, int, int, float, float, float, Prop *prop);

void sub_12E3B0(int player, int a);

void sub_12B840(Vec3 *pos, Vec3 *rot, float time);
extern ParticleDef dword_7AC660;
extern Vec3 dword_7AC814;
extern float dword_7AC820;
extern Vec3 dword_7AC880[213];                              /* light colour of each room, 0 to 0.5 */
void sub_10EAE0(float a, float b);
void sub_120F70(ChrFx *fx);
int sub_378510(Emitter *emitter);                           /* its definition is unk_76DB78 */
extern ParticleDef unk_78E560;
void emitterSetRooms(Emitter *e, int count, int *rooms);
void sub_F8ED0(unsigned char alpha, int);
Fx *sub_FF550(Fx **handle, Vec3 *pos, Vec3 *dir);
Fx *sub_100AA0(Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *dir, float groundY);
Fx *sub_1006D0(Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *speed, Vec3 *spread, Vec3 *dir, float groundY);
Fx *sub_101660(Fx **handle, int subType, int flags, Vec3 *pos, int playerMask);
void sub_126AC0(int active, int a2, float a3, float a4, float a5, float a6, float a7, float a8, float a9, float a10, float a11, unsigned int colour);
int sub_1128C0(int texture, int a2, int colour, int flags, float size, int a6, int a7, Vec3 *from, Vec3 *dir);
Fx *sub_100260(Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *dir, float groundY);     /* dir may be 0 */
void emitterHandleInit(Emitter **handle);
void ownerEnableEmitters(Prop *o);
void particleDefSetScale(Vec3 *scale);
void sub_1114D0(float a, float b);
void sub_1114F0(float a, float b);
void sub_111550(int field);
void sub_111710(float *times, float *values, int count);
void fieldDefInit(FieldDef *def, Vec3 *pos, float a3, int a4, int a5, int a6, float a7, float a8, float a9, float a10);
void sub_111A10(float a, int b, int c);
extern ParticleDef dword_78E260;
extern ParticleDef unk_78D200;
extern EmitterDef dword_78EC00;
extern Emitter *dword_78DF5C;
void lastEmitterSetPlayerMask(int mask);
void lastEmitterSetOwnerNoFollow(void *owner);
void lastEmitterSetOwner(void *owner);
void lastEmitterSetBounds(int room, Vec3 *box);
void sub_10E790(unsigned char a);                         /* Emitter.unk13 of the last one, its motion: h/motionKinds.c */
void sub_10EB70(float a);
void sub_1115D0(int a);
#endif
