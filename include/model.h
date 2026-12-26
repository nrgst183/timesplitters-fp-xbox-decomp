#ifndef MODEL_H
#define MODEL_H
/* Render instances of models, the model table and animation slots. */
#include "types.h"

typedef void (*PropHandler)(struct Prop *, int);

/* what is playing on a render instance; the second slot is blended in */
typedef struct TrackKey { Vec3 pos; Quat rot; int unk1C; } TrackKey;    /* 32 bytes, a place on a track of an animation: b/anim.c */

/* the keys of one part of an animation, 32 bytes */
typedef struct Track {
    int   unk00, kind;
    int   unk08;
    int   numKeys;              /* 0x0C */
    int  *keyFrames;            /* 0x10 the same as in the header, sub_57F30 */
    union { TrackKey *keys; void *data; };      /* 0x14 */
    int   unk18[2];
} Track;
ASSERT_SIZE(Track, 32);

/* an animation in the list of an archive, 24 bytes, sub_5B980 */
typedef struct AnimEntry { char *name; int unk04; __int64 flags; unsigned short anim; short unk12; int unk14; } AnimEntry;
ASSERT_SIZE(AnimEntry, 24);

typedef struct AnimHeader {     /* reached through g_animHeaders[index] */
    int   unk00[2];
    unsigned int flags;         /* 0x08 1 packed, 2 stream, 4 loaded, 8 has keyAngles, 0x10 rotations without w */
    int   unk0C;                /* 0x0C number of frames(?), sub_2A0D10 */
    int   numKeys;              /* 0x10 */
    int   numParts;             /* 0x14 */
    float numFrames;            /* 0x18 */
    int  *keyFrames;            /* 0x1C frame of each key, sub_584A0 */
    int   unk20;
    int   numTracks;            /* 0x24 */
    Track *tracks;              /* 0x28 */
    float *keyAngles;           /* 0x2C angle of each key, sub_58690 */
} AnimHeader;


/* one part in one frame, filled by sub_59320 */
typedef struct AnimFrame { Vec3 pos; Quat rot; } AnimFrame;

/* places of up to 20 parts at the last tick, 248 bytes, sub_57040 */
typedef struct PartPoints {
    Vec3  pos[20];
    int   count;                /* 0xF0 */
    unsigned int prop;          /* 0xF4 id */
} PartPoints;
ASSERT_SIZE(PartPoints, 248);

/* events of an animation: frame numbers with flags */
typedef struct AnimEvents {
    char  pad00[6];
    short count;                /* 0x06 */
    struct { unsigned short frame, flags; } event[1];   /* 0x08 */
} AnimEvents;

typedef struct AnimSlot {       /* 88 bytes */
    int   anim;                 /* 0x00 animation number */
    int   index;                /* 0x04 index into g_animHeaders */
    float frame;                /* 0x08 */
    float frame2;               /* 0x0C */
    Vec3  pos;                  /* 0x10 place of the first part, sub_5AAA0 */
    Vec3  prevPos;              /* 0x1C the one before */
    Vec3  moved;                /* 0x28 the difference */
    float unk34;                /* 0x34 */
    float unk38;                /* 0x38 */
    Vec3  unk3C;                /* 0x3C added movement, sub_58760 */
    float unk48;                /* 0x48 added turn */
    float unk4C;
    int   unk50;                /* 0x50 not 0: it ends with the last frame, animSlotIsFinished */
    int   flags;                /* 0x54 0x100, 0x200, 0x400, 0x800 for the two before unk4C */
} AnimSlot;
ASSERT_SIZE(AnimSlot, 88);

/* Render instance of an object (prop->obj). b/anim.c called it AnimState, g/lipSync.c Model. The real size is unknown. */
/* parts of an ObjInst that sub_9F5E0 copies as a whole; what is in them is unknown */
typedef struct ObjSix { int v[6]; } ObjSix;
typedef struct ObjThree { char v[3]; } ObjThree;

/* the change from one animation to another, sub_5A360 and sub_5C5B0; the Player has one at 0xE88 */
typedef struct ObjBlend { int unk00[3]; float blend; float part; float unk14; } ObjBlend;    /* 0x10 time by the length of it, 0 to 1 */

typedef struct ObjBuffers { int b[6]; } ObjBuffers;     /* 24 bytes, three for each part, made by sub_94510 */

typedef struct ObjInst {
    struct Prop *prop;          /* 0x000 the prop it belongs to */
    struct ObjModel *model;     /* 0x004 */
    struct ObjModel *unk008;    /* 0x008 another model */
    struct ObjModel *unk00C;    /* 0x00C model while the other one is shown, sub_8F950 */
    float *mtx;                 /* 0x010 one 4x4 matrix per part */
    float *unk014;              /* 0x014 matrices */
    float *mtx018;              /* 0x018 */
    char  pad01C[0x4];
    int   unk020[4];            /* 0x020 */
    int   shownParts;           /* 0x030 one bit per part, set = shown (sub_8F5E0) */
    union { int lamp[2]; struct { int unk034, unk038; }; };     /* 0x034 the two lamps that light it now, -1 none */
    union { ObjSix unk03C; Vec3 lampPos[2]; };      /* 0x03C they go over to a new one slowly */
    union { ObjSix unk054; Vec3 lampColour[2]; };   /* 0x054 */
    Vec3  ambient;              /* 0x06C */
    int   unk078;               /* 0x078 a block of 128 bytes with the light for this frame, src/c/proplight.c */
    short unk07C;               /* 0x07C */
    unsigned char plain[3];     /* 0x07E the plain light on it, a colour */
    char  pad081[3];
    unsigned char added[3];     /* 0x084 added to it */
    unsigned char unk087;       /* 0x087 */
    struct Skeleton *skeleton;  /* 0x088 */
    struct Bones *bones;        /* 0x08C */
    struct Bones *ownBones;     /* 0x090 of a character */
    struct Bones *modelBones;   /* 0x094 of the model */
    PartPoints *partPoints;     /* 0x098 0 = not kept, sub_57040 */
    int   unk09C;               /* 0x09C a bit for each part that the aiming animation holds */
    int   unk0A0, unk0A4;       /* 0x0A0 two aiming animations */
    int   unk0A8;               /* 0x0A8 0 one of them, 1 blending in, 2 blending out */
    float unk0AC, unk0B0, unk0B4; /* 0x0AC sub_5FED0 */
    float unk0B8, unk0BC;       /* 0x0B8 pitch and yaw of the arms(?), degrees */
    float unk0C0, unk0C4;       /* 0x0C0 -999 when a fade starts, sub_58A40 */
    float unk0C8;               /* 0x0C8 length of the fade */
    float unk0CC;               /* 0x0CC its time */
    int   unk0D0;               /* 0x0D0 */
    AnimSlot slot[2];           /* 0x0D4, 0x12C */
    int   unk184[2];
    union {                     /* 0x18C */
        ObjBlend blending;
        struct {
            int   unk18C[3];
            float blend;        /* 0x198 > 0 while slot[1] is active */
            float blendPart;    /* 0x19C 0 to 1 */
            float unk1A0;       /* 0x1A0 */
        };
    };
    int   unk1A4;               /* 0x1A4 bit 0: j/chr27.c */
    float unk1A8, unk1AC;       /* 0x1A8 sub_5C1C0 */
    char  pad1B0[4];
    float unk1B4;               /* 0x1B4 */
    ObjBuffers *buffers;        /* 0x1B8 */
    ObjSix unk1BC, unk1D4;      /* 0x1BC */
    struct ObjPartTex *partTex; /* 0x1EC 16-byte records */
    struct ObjPartAnim *partAnim; /* 0x1F0 48-byte records */
    char  pad1F4[2];
    unsigned short unk1F6;      /* 0x1F6 */
    signed char unk1F8, unk1F9; /* 0x1F8 -1 none */
    unsigned char unk1FA;
    union { struct { unsigned char unk1FB, unk1FC, unk1FD; }; ObjThree all1FB; };
} ObjInst;
ASSERT_OFFSET(ObjInst, bones, 0x8C);
ASSERT_OFFSET(ObjInst, slot, 0xD4);
ASSERT_OFFSET(ObjInst, blend, 0x198);
ASSERT_OFFSET(ObjInst, unk1F6, 0x1F6);

typedef struct Skeleton { int unk00; int type; int anim; } Skeleton;    /* 12 bytes: the step in sub_97A00 and sub_5A0E0. type: its own number, anim: the number of an animation; type 124 has a jaw */
typedef struct Bones {          /* size unknown; indices of special parts */
    int  *parts;                /* 0x00 part numbers, sub_57040 */
    int  *unk04;                /* 0x04 by part */
    float unk08;                /* 0x08 height of the first part, sub_976E0 */
    union {                     /* 0x0C */
        int   part[19];         /* numbers of special parts, sub_9F5A0 */
        struct {
            int   unk0C[3];     /* 0x0C base, spine, chest: the first three parts (sub_8FB20); spine and chest are guesses */
            int   neck;         /* 0x18 */
            int   unk1C[4];
            int   hand[2];      /* 0x2C matrix of each hand, sub_1BB2F0; which one is left is not shown */
            int   unk34[7];
            int   unk50;        /* 0x50 */
            int   head;         /* 0x54 the hat hangs on it, sub_C30A0. Names: TS2 demo (A), sub_8FB20 */
        };
    };
    int   jaw;                  /* 0x58 */
    int  *nodes;                /* 0x5C matrix by joint number, sub_351260 */
    Mtx  *single[6];            /* 0x60 sub_97A00 */
    Mtx  *mtx;                  /* 0x78 sub_583E0 */
} Bones;

typedef struct ObjPartTex  { union { int a, texture; }; int b, c; union { int d, flags; }; } ObjPartTex;    /* the same as TexRef (texture.h) */
typedef struct ObjPartAnim { int texture; char pad04[0xC]; int startTime; int value; char pad18[0x18]; } ObjPartAnim;

/* A material slot holds either a texture index or, with the matching flag set, an animated texture. */
typedef struct TexAnim {
    int   numFrames;            /* 0x00 */
    int   lastTime;             /* 0x04 */
    int   lastTex;              /* 0x08 */
    float period;               /* 0x0C */
    struct { float time; int tex; } frame[1];   /* 0x10 */
} TexAnim;

typedef union TexSlot { int tex; TexAnim *anim; } TexSlot;

typedef struct Material {       /* 48 bytes */
    TexSlot slot[4];            /* 0x00 */
    int     unk10;
    void   *unk14;              /* 0x14 */
    unsigned char unk18;        /* 0x18 1: cloth, sub_128320 */
    unsigned char flagKind;     /* 0x19 1-4, index of Stage.flagStyle + 1 */
    unsigned char unk1A;        /* 0x1A bit 1 switches the material, sub_21C040 */
    char    pad1B;
    int     flags;              /* 0x1C 8, 0x10, 0x20, 0x40: slot 0..3 is animated */
    int     unk20[4];           /* 0x20 */
} Material;
ASSERT_SIZE(Material, 48);

/* start of a loaded model, also of a room; the size is unknown. Its parts, 200 bytes each (RoomMesh), lie just before it: part i is at
   (RoomMesh *)model + i - numParts */
typedef struct ObjModel {
    int   numParts;             /* 0x00 */
    int   numMatrices;          /* 0x04 of ObjInst.mtx, sub_A0C50 */
    int   unk08;
    int   flags;                /* 0x0C 0x10: positions packed as shorts, sub_1154E0 */
    ObjPartTex *partTex;        /* 0x10 ends with a negative a */
    struct Material *materials; /* 0x14 */
    char  pad18[0x18];
    float scale;                /* 0x30 0 = 1, sub_8E5F0 */
    struct { int index; char *data; } *streamed;        /* 0x34 textures of a room that was streamed in, by partTex; ends with -1 */
    Vec3  origin;               /* 0x38 of the packed positions, sub_1154E0 */
    int  *bonesRoom;            /* 0x44 room for the bones that the file brings, its size first: sub_97A00 */
} ObjModel;
typedef struct PartPoint { Vec3 pos; float unk0C[3]; } PartPoint;       /* 24 bytes, attachment point of a part */

/* 48 bytes, array at dword_791D4C, indexed by word_78B860[model] */
typedef struct ModelInfo {
    int   kind;                 /* 0x00 same bits as Prop.kind */
    void *header;               /* 0x04 loaded model file */
    void *header2;              /* 0x08 the same of tex1, sub_A6880 */
    char  pad0C[4];
    char *tex0, *tex1;          /* 0x10 file names */
    char  pad18[0x4];
    int   unk1C;                /* 0x1C index into dword_7E3960 (Skeleton); -1: new props get no callback 2, sub_A6EC0 */
    Bones *unk20;               /* 0x20 cleared on loading, sub_9F490 */
    int   unk24;                /* 0x24 > 0: spreads Prop.handlerTime, sub_A6880 */
    int   flags;                /* 0x28 */
    PropHandler created;        /* 0x2C called for a new prop, sub_A6EC0 */
} ModelInfo;
ASSERT_SIZE(ModelInfo, 48);
ASSERT_OFFSET(ModelInfo, flags, 0x28);

void objSetPartTex(ObjInst *obj, int part, int texture);

int materialGetTexAt(int index, Material *materials, ObjPartTex *unused);

extern Mtx unk_6D6188[];                                    /* stack of matrices, dword_6D77F0 is the top */
extern Mtx *dword_6D6E18;                                   /* matrices of the parts being worked on */
extern AnimHeader **g_animHeaders;                          /* by index */
extern short g_animIndex[];                                 /* animation number -> index, < 0 when missing */
extern __int64 g_animFlags[];                               /* by index */
extern float dword_4D1994;                                  /* frame rate of the animations */
float sub_8E5F0(ObjModel *model);                           /* its scale */
ObjPartAnim *sub_94410(ObjInst *obj);                       /* copy the model's list for this instance */

void sub_966E0(ObjInst *obj, int anim, float);              /* start an animation at once */
ObjPartTex *objMakePartTex(ObjInst *obj);

int sub_12EC0(struct ModelInfo *model);                     /* flag 0x2000000 of a model, in story mode */
AnimEvents *animExists(int anim);                           /* its events; 0 when the animation is not loaded */
void animSlotGetFrames(AnimSlot *slot, int *frame, int *frame2);
AnimSlot *modelGetAnimSlot(struct Prop *prop);              /* the slot being blended in, or the main one */
int sub_59D70(struct Prop *prop, int anim);                 /* is that the animation of the main slot? */
int sub_59E00(struct Prop *prop, unsigned __int64 flags);
int sub_59F90(struct Prop *prop, unsigned __int64 flags);

struct Prop;
void sub_57F30(char *name, int a, int b);
void sub_58670(void *p, float a);
void sub_59320(void *header, int part, int frame, AnimFrame *out, float scale);
int modelIsPlaying(struct Prop *model, int anim);
int sub_59DB0(void *p, int a);
void sub_5A070(ObjInst *obj, float speed);
void sub_5A120(void);
void sub_5BA00(ObjInst *state);
char *sub_613C0(char *name);                                /* it does not read the name */
void sub_5A0E0(int i, int a, char *name, int unused, int keep);
void sub_5B980(char *folder, const AnimEntry *list, int count);
void sub_5EFD0(struct Prop *prop, int anim, float time, float speed);
void sub_5BC20(struct Prop *prop, int anim, float, float, float);
void sub_5C1C0(ObjInst *obj, int which, float seconds);
void sub_5C2F0(void);
void *sub_96410(char *name, int model);
void *sub_97C00(struct Prop *p, ModelInfo *def);

void sub_56080(void);
int sub_59DD0(ObjInst *obj);
void sub_5CEF0(struct Prop *prop);                     /* handler */

void sub_55E70(float a, float b, float c);

extern ModelInfo *dword_791D4C;                             /* by word_78B860[model] */
extern short word_78B860[];                                 /* model number -> index into dword_791D4C, < 0 when missing */
extern int dword_4D1940;
extern int dword_6D612C;
extern int dword_6D77F0;
extern int dword_6D77F4;
extern int dword_6D780C;                                    /* address of the animation when it is not streamed */
extern int dword_6D781C;
extern Mtx unk_7A5900;
float animSlotGetProgress(ObjInst *state);
void sub_942B0(ObjInst *obj, short bits);
void sub_2A7F30(float *mtx, float);
void objSetFade(ObjInst *obj, float alpha, char r, char g, char b);

void vtxReadPos(float *out, struct ObjModel *model, void *vertices, void *strip, int index);
void sub_12D80(float *out, void *in, float *origin, int packed, int index);

int sub_21760(AnimSlot *slot);
void sub_59110(void *anim, int track, int frame, TrackKey *out, float unused);  /* sub_CCAB0 passes 1.0 as the last */
int sub_61630(struct Prop *prop, unsigned short flags, int n);

void sub_96A40(ObjInst *o, int part, int pass, int kinds);
int sub_968C0(ObjInst *o, int part, int pass, int kind, int *count, int *count2, int *size);
void sub_18FDC0(ObjModel *model, short kind, short how, int need, int without);
/* the matrix number of a position has the same record in both formats of vtxUnpackPos4, and the original asks all the same (0x903D0, chr.c) */
#define MATRIX_NUMBER(model, extra) ((model)->flags & 0x10 ? *(int *)(extra) : *(int *)(extra))
/* the step to the next number, as far in both; what is left of the question stands in 0xD9760 (D9CBA, D9D21, D9DFE: a test without a jump) */
#define NEXT_NUMBER(model, extra) if ((model)->flags & 0x10) (extra) += 16; else (extra) += 16
#endif
