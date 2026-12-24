/* The cloth of a flag as strips of triangles: made in src/d/misc12.c, drawn in src/f/ripple.c. */
#ifndef CLOTH_H
#define CLOTH_H
#include "types.h"
#include "effects.h"

typedef struct ClothMesh {      /* 17004 bytes */
    struct { float x, y, z; int unk0C; } point[500];        /* unk0C 0x8000 for the first two of a strip */
    struct { float u, v; } uv[500];         /* 0x1F40 */
    float shine[500];                       /* 0x2EE0 not read when it is drawn */
    unsigned int colour[500];               /* 0x36B0 */
    int   strip[250];                       /* 0x3E80 number of points */
    int   numStrips;                        /* 0x4268 */
} ClothMesh;
ASSERT_SIZE(ClothMesh, 17004);

void sub_194DB0(Flag *flag, ClothMesh *mesh);

#endif
