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

extern int dword_55FAD0;
extern Mtx unk_55FA00, unk_55FA40, unk_55FA80;
extern int dword_55FAF8, dword_55FB10, dword_55FB04, dword_55FAFC;
extern int dword_55FADC, dword_55FAE0, dword_55FAE4, dword_55FAE8;
extern int dword_55F998[], dword_55FB00, dword_55FB08, dword_55FB0C;
extern int dword_55FAC0[4];             /* texture in each stage, -1 = none */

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

extern int        dword_55FB6C;         /* 1 while they are kept */
extern float     *dword_55FB70;
extern VtxRecord *dword_55FB74;
extern int        dword_55FB78;
extern int        dword_55FB64, dword_55FB68;
extern float      dword_55F990, dword_55F994;       /* scale of the texture coordinates */
extern int dword_55FAEC;
extern void *dword_55FAF0, *dword_55FAF4;
extern float dword_55FB4C, dword_55FB50, dword_55FB54, dword_55FB58, dword_55FB5C;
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
