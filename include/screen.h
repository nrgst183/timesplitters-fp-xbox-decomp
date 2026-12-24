#ifndef SCREEN_H
#define SCREEN_H
/* drawing on the screen, called from several areas */
/* a corner of a triangle strip in one colour each */
typedef struct Corner { unsigned int colour; int x, y; } Corner;
void sub_1B100(int *corners, int count, int textured);      /* Corner, or with textured five words: colour, x, y, u, v */
void sub_1F790(int a, int b, int c, int d, int e);
void sub_1C140(float z, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, int u0, int v0, int u1, int v1, int u2, int v2, int u3, int v3,
               unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3);
void sub_1A260(int left, int top, unsigned int right, unsigned int bottom);
void sub_1C7F0(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, unsigned int, unsigned int, unsigned int, unsigned int, int, int, int, int);
int  sub_1D0B0(int format, int effect, int count, int texture);     /* always 1 */
void sub_345E00(int, int, int, int, int, int);
void sub_FDD80(int x0, int y0, int x1, int y1, unsigned int colour);
void matLookAt(float *m, float *eye, float *target, float *up);

void sub_242E0(float *left, float *top, float *right, float *bottom);
struct Camera *sub_240B0(struct Camera *view, int always);
#endif
