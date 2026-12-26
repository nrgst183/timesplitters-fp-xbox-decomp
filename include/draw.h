#ifndef DRAW_H
#define DRAW_H
#include "types.h"
/* drawing and render state */

/* view rectangle and projection, 68 bytes (sub_55EB0 copies as much, and the next variable follows dword_7E7180 after it), inside every
   PlayerView; dword_7E71C8 is the one in use */
typedef struct Camera {
    int   x0, x1;               /* 0x00 */
    int   cx;                   /* 0x08 centre */
    int   width;                /* 0x0C */
    int   halfWidth;            /* 0x10 */
    int   y0, y1;               /* 0x14 */
    int   cy;                   /* 0x1C */
    int   height;               /* 0x20 */
    int   halfHeight;           /* 0x24 */
    float scaleX, scaleY;       /* 0x28 size divided by that of the screen, sub_55D90 */
    int   smallX, smallY;       /* 0x30 at most half the screen */
    float unk38, unk3C, unk40;  /* 0x38 depth: set by sub_55E40 */
} Camera;
ASSERT_SIZE(Camera, 68);
ASSERT_OFFSET(Camera, y0, 0x14);
ASSERT_OFFSET(Camera, scaleX, 0x28);
ASSERT_OFFSET(Camera, unk38, 0x38);

/* a colour with its four bytes in the other order */
#define SWAP_BYTES(c) (((((((c) << 8) | (((c) >> 8) & 0xFF)) << 8) | (((c) >> 16) & 0xFF)) << 8) | (((c) >> 24) & 0xFF))

int sub_19650(int blend);                                   /* these return the old state */
int sub_19D70(int filter);
int sub_1ED60(int index);
void sub_1ED50(int texture);
void sub_1EFB0(int x0, int y0, int x1, int y1, int colour);
void sub_1F090(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1, int colour);
void sub_1F7B0(float x0, float y0, float x1, float y1, float z, int u0, int v0, int u1, int v1, int c0, int c1, int c2, int c3);
void sub_1C5D0(Mtx *m);
void sub_1C6F0(Mtx *m);
void sub_55D90(Camera *camera, int x0, int y0, int x1, int y1);
void sub_56050(int x0, int y0, int x1, int y1);



extern Camera *dword_7E71C8;                                /* in use */
extern Camera dword_7E7180;                                 /* the whole screen */
extern Camera dword_6D6058;                                 /* kept by sub_55EA0 */
void sub_55D80(Camera *camera);                             /* use it */
void sub_55E40(Camera *camera, float, float, float);
void *sub_3D6E0(int n);                                     /* n free buffers of 4096 bytes in a row, from 0x7E72E0 */
extern float *g_vtxOut;                                     /* push buffer */

void sub_18950(int texture);
void texRelease(int texture);
void sub_18EA0(int primitive, int format, int state, int count);
int sub_19640(void);
int sub_19D50(void);
void sub_1A010(int left, int top, int right, int bottom);
void sub_1B7B0(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, int colour);
void sub_1C720(int texture);
int sub_1CD90(int kind, int format, int effect, int count, int texture);
void sub_1D380(void);
int sub_1DB90(int a, int texture, float width, float length);
void sub_1EDE0(int target, int unused);
int sub_56E90(void);

void sub_1A0D0(int mask, int left, int top, int right, int bottom, unsigned int colour);

void sub_18680(int width, int height, int *out);
void sub_81CE0(float x0, float y0, float x1, float y1, int picture, unsigned int colour);   /* whole picture dword_7BA040[picture] */
void sub_1B090(int x0, int y0, int x1, int y1, int colour);

extern int dword_4E8CF0;                                    /* screen width */
extern int dword_4E8CF4;                                    /* screen height */
extern unsigned int dword_4C0458;                           /* aspect ratio of the screen, 16 to 9 */
extern unsigned int dword_4C045C;
extern float dword_4C0460;
extern float dword_4D1920;
extern float dword_4DCB08;                                  /* near and far plane */
extern float dword_4DCB0C;
extern float dword_7BA038;                                  /* scale of the screen for menus and text */
#ifdef __cplusplus
bool sub_3C420(void);                                       /* it sets eax, all 27 callers read al only */
#else
unsigned char sub_3C420(void);
#endif
extern Vec4 dword_665308[10];                               /* constants for the shaders, handed over together (40 numbers); 0x665318 and the others behind it are parts of it */
extern Vec4 dword_665318;                                   /* [1] and [2] once more, used by nobody: without these two lines sub_15E4F0 and sub_328D20 have other code */
extern Vec4 dword_665328;
extern float dword_665478;
void sub_1A2E0(float x0, float y0, float x1, float y1, int colour);
void sub_1A6F0(float x0, float y0, float x1, float y1, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3);

void sub_81EC0(int x0, int y0, int x1, int y1, int fill, unsigned int colour);

void sub_1FB40(float x0, float y0, float x1, float y1, float z, int u0, int v0, int u1, int v1, unsigned int, unsigned int, unsigned int, unsigned int);
void sub_1BA70(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, unsigned int, unsigned int, unsigned int, unsigned int);
void sub_1AFA0(float x0, float y0, float x1, float y1, unsigned int colour);
void sub_30D120(Rect *rect, float round, unsigned int colour, unsigned int colour2);
void sub_30D300(Rect *rect, float round, float border, unsigned int colour);
int sub_30D410(float *y0, float *y1);
int sub_1D3E0(int, int texture, float width, float height, float, float, int, int);
void sub_1D5F0(float x, float y, float z, unsigned int colour, float size, float, float);
int sub_22AC0(int, int, int);
void sub_19D40(unsigned int);
void sub_12B960(unsigned int colour);
void sub_2A8E00(Vec3 *offset, float *matrix, int colour, int count);
int worldToScreen(float *pos, float *out, int noClamp);
void sub_1AC50(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3);
int worldToScreenF(float *pos, float *x, float *y, float *depth, int noClamp);        /* 1 outside the screen, 2 behind the view */
#endif
