#ifndef A_PRIMS_H
#define A_PRIMS_H
#include "types.h"
#include "draw.h"
/* shared by tex.c (texture table, vertex memory) and prims.c (state of the drawing, polygons) */

#define NOT_NEGATIVE(x) ((x) < 0 ? 0 : (x))
#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))

/* values for the push buffer */
#define PUT(x) (*g_vtxOut = (x), g_vtxOut++)
#define PUT_COLOUR(c) (*(unsigned int *)g_vtxOut = (c), g_vtxOut++)
#define SCREEN_Z 0.001f

#define LOWER(a, b) ((a) < (b) ? (a) : (b))

typedef struct { int left, top, right, bottom; } ClipRect;

/* one input of a vertex shader */
typedef struct {
    int stream;
    int offset;
    int type;                   /* 0x08 D3DVSDT: 2 none, 0x16 packed normal, 0x22, 0x32 two and three floats, 0x25 packed vector, 0x40 colour */
    int unk0C;
} VtxInput;

extern VtxInput dword_55FB90[16];       /* of the shader in use */
extern int dword_5608C8;

extern int dword_55F998[];

/* vertices that are kept for later instead of being drawn, 28 bytes */
typedef struct {
    void *data;                 /* 0x00 */
    int   size;                 /* 0x04 */
    int   state;                /* 0x08 for sub_18EA0 */
    int   format;               /* 0x0C */
    int   primitive;            /* 0x10 */
    int   unk14;
    int   texture;              /* 0x18 */
} VtxRecord;

/* the state of the drawing, one record of 0x17C bytes: sub_194D0 clears it as a whole, and in the original no store to a field moves in front of that.
   It stands here and not in include/ because only src/a uses it; other areas go through the functions of tex.c and prims.c */
typedef struct {
    Mtx   camera;               /* 0x00 */
    Mtx   unk40;
    Mtx   both;                 /* 0x80 the product of the two, sub_19610 */
    int   texture[4];           /* 0xC0 in each stage, -1 = none */
    int   changed;              /* 0xD0 1: `both` has to be worked out again */
    unsigned int width, height; /* 0xD4 of the target */
    int   unkDC, unkE0, unkE4, unkE8;
    int   unkEC;
    void *unkF0, *unkF4;        /* the screen and its depth buffer, while something else is the target */
    int   unkF8, unkFC;
    int   unk100, unk104;
    int   unk108, unk10C, unk110, unk114;
    int   unk118;
    int   unk11C, unk120;
    float unk124;
    int   unk128;
    Vec4  unk12C, unk13C;
    float unk14C, unk150, unk154, unk158, unk15C;
    float unk160;
    int   unk164, unk168;
    int   keep;                 /* 0x16C 1 while vertices are kept */
    float *unk170;
    VtxRecord *kept;            /* 0x174 */
    int   unk178;
} DrawState;

extern DrawState unk_55FA00;

extern float      dword_55F990, dword_55F994;       /* scale of the texture coordinates */
Mtx *sub_19610(void);
void sub_22520(Mtx *m, int slot);
unsigned int sub_19CC0(unsigned int colour);

/* turn the four bytes round. A signed number: with an unsigned one the compiler combines the shifts */
static __inline int swapBytes(int c)
{
    return (((((c << 8 | (c >> 8 & 0xFF)) << 8) | (c >> 16 & 0xFF)) << 8) | (c >> 24 & 0xFF));
}

/* the memory that primitives are written to */
typedef struct {
    int   buffer;
    int   used;
    int   fence;                /* 0x08 */
    int   numFences;            /* 0x0C */
    int   stream;               /* 0x10 handle in dword_54F168 */
} VtxStore;
extern VtxStore dword_54F128[3];
extern int dword_55F988, dword_55F98C;
extern int  dword_55F96C, dword_55F970;
extern short word_54F968[];
extern short *dword_55F978;
extern int  dword_4B85D0, dword_4B85D4, dword_4B85D8, dword_4B85DC, dword_4B85E0, dword_4B85E4;
extern char byte_563910;

#ifndef _XTL_
void __stdcall D3DDevice_SelectVertexShaderDirect(void *decl, int address);
void __stdcall D3DResource_Release(void *resource);
void *__stdcall D3DTexture_GetSurfaceLevel2(void *texture, int level);
#endif
#endif
