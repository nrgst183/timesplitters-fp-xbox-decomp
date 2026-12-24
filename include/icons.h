#ifndef ICONS_H
#define ICONS_H
/* drawing for screens of several areas: src/a/tex.c, src/b/menu.c, src/c/texture.c, src/e/loadbar.c. */
struct Menu;
struct MenuItem;
struct Rect;
void  sub_204F0(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1, int width, int height, int colour, float z);
void  sub_71140(float x, float y);
void  sub_71E90(struct Menu *menu, struct MenuItem *item, struct Rect *rect);
void  iconDraw(float x, float y, int icon, unsigned int colour);
int   iconGetWidth(int icon), iconGetHeight(int icon);
void  sub_154890(float *rgb, float *hsv);
void  sub_154990(float *hsv, float *rgb);
int   sub_154C50(unsigned int a, unsigned int b, float t);
#endif
