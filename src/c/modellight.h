#ifndef MODELLIGHT_H
#define MODELLIGHT_H
/* the lamps of the models, proplight.c and material.c */

/* the lamps of the models on screen, 36 bytes each */
typedef struct ModelLight {
    Vec3  pos;                  /* 0x00 in the world */
    float range;
    union {                     /* 0x10 */
        int unk10;
        struct { unsigned char flags; signed char dir[3]; };    /* flags 2: it has a direction, 8: it moved in this tick (sub_8C690); 127 = 1 */
    };
    struct MeshGlow *def;               /* 0x14 */
    int   unk18;
    ObjInst *obj;               /* 0x1C */
    int   part;                 /* 0x20 the matrix in obj */
} ModelLight;
ASSERT_SIZE(ModelLight, 36);
extern ModelLight dword_7B69A0[325];
#define MODEL_LIGHTS ((ModelLight *)dword_7B69A0)

/* a lamp as one prop sees it, 52 bytes */
typedef struct NearLight {
    int   room;
    int   light;                /* 0x04 index into MODEL_LIGHTS, -1: none */
    Vec3  colour;               /* 0x08 */
    Vec3  dir;                  /* 0x14 from the prop to it */
    Vec3  pos;                  /* 0x20 */
    float distance;             /* 0x2C */
    float score;                /* 0x30 the brightest and nearest have most */
} NearLight;
ASSERT_SIZE(NearLight, 52);

void sub_8CBC0(NearLight **list, NearLight **entry);
void sub_8CC20(NearLight **list, Vec3 *pos, int room, int count, int unused);
void sub_E8ED0(ObjInst *o, int number, Vec3 *pos, int room, NearLight **out);      /* the same for the lights of projectiles, */
void sub_1099E0(ObjInst *o, int number, Vec3 *pos, int room, NearLight **out);     /* and of effects */
#endif
