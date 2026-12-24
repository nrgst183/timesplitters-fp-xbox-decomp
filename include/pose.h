#ifndef POSE_H
#define POSE_H
/* models of cut-scenes that are no props, bent by the animation: src/c/csplay.c, src/b/csanim.c. All names are guesses. */
#include "model.h"
#include "texture.h"

/* part of a skeleton, 20 bytes; -1 = none */
typedef struct BoneLink { int unk00, parent, child, next, unk10; } BoneLink;
ASSERT_SIZE(BoneLink, 20);

typedef struct SkinVertex { float x, y, z; int unk0C; } SkinVertex;
typedef struct SkinNormal { float x, y, z; int matrix; } SkinNormal;     /* matrix: register of its matrix, once sub_98120 has seen it */

/* triangles with one material, 20 bytes */
typedef struct SkinDraw {
    int   material;             /* 0x00 for materialGetTexAt */
    int   unk04;
    int   numVertices;          /* 0x08 */
    void *indices;              /* 0x0C */
    int   numIndices;           /* 0x10 */
} SkinDraw;

/* 24 bytes */
typedef struct SkinGroup {
    int   pass;                 /* 0x00 */
    SkinDraw *draws;            /* 0x04 */
    int   numDraws;             /* 0x08 */
    int  *list;                 /* 0x0C pairs: number of the part, weight */
    int   numMatrices;          /* 0x10 */
    int   firstMatrix;          /* 0x14 in Pose.skinMtx */
} SkinGroup;
ASSERT_SIZE(SkinGroup, 24);

typedef struct Skin {
    SkinVertex *vertices;       /* 0x00 */
    void *coords;               /* 0x04 8 bytes each */
    SkinNormal *normals;        /* 0x08 */
    int   flags;                /* 0x0C 0x100: made for its first pose already */
    SkinGroup *groups;          /* 0x10 */
    BoneLink *links;            /* 0x14 */
    int   numGroups;            /* 0x18 */
    int   numParts;             /* 0x1C */
    int   numWeights;           /* 0x20 */
    TexRef *textures;           /* 0x24 the last one -1 */
    Material *materials;        /* 0x28 */
    Mtx   *rest;                /* 0x2C */
} Skin;

typedef struct PoseLight { Vec4 dir, colour; } PoseLight;

typedef struct Pose {           /* 232 bytes, 60 at 0x70AAF8 */
    Skin  *skin;                /* 0x00 */
    Mtx   *mtx;                 /* 0x04 of the parts */
    Mtx   *skinMtx;             /* 0x08 */
    int   unk0C;
    union {
        AnimSlot slot;          /* 0x10 */
        struct {
            int  unk10[4];
            Vec3 pos;           /* 0x20 of the first part */
            Vec3 last;          /* 0x2C the same before */
            Vec3 move;          /* 0x38 the difference */
        };
    };
    Vec3  place;                /* 0x68 */
    float heading;              /* 0x74 degrees */
    Vec3  ambient;              /* 0x78 */
    PoseLight light[3];         /* 0x84 */
    signed char filter, blend;  /* 0xE4 -1 none */
    unsigned char unkE6;
    unsigned char filterArg;    /* 0xE7 */
} Pose;
ASSERT_SIZE(Pose, 232);
ASSERT_OFFSET(Pose, light, 0x84);
Skin *sub_97FC0(char *name);
Pose *sub_984D0(Skin *skin);                                 /* 0 is allowed: sub_6F960 */
void sub_98120(Pose *pose, char *name, int first);
#endif
