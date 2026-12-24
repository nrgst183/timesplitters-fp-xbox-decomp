#ifndef PANELS_H
#define PANELS_H
/* pieces of screens that the menus in several files draw: headings, bars, icons, boxes of a player (guesses from the callers) */
#include "types.h"
#include "menu.h"

struct Objective;
extern unsigned char dword_75FCF4[4];
int sub_2BE9B0(void);
void sub_3129E0(Menu *menu);
char *sub_2C7750(int kind);
char *sub_2C7780(int limit);
void sub_2EE450(float x, float y, float width, float height, int, float alpha);
void sub_39010(int x, int y, unsigned int colour);
void sub_39090(int icon, int x, int y, unsigned int colour);
void sub_39130(int icon, int x, int y0, int y1, unsigned int colour);
void sub_2BEAC0(Menu *menu, MenuItem *item, Rect *rect, int texture, int);
void sub_2BF3A0(Menu *menu, MenuItem *item, Rect *rect, int texture);
void sub_2BF580(int player, int x, int y, int w, int h, int a, int b, int c, int d);
void sub_2ED7F0(float x, float y, float width, char *text, char *label, char *value, float pad, int, int more, float alpha);
void sub_42010(float x, float y, float width, char *text, unsigned int colour, unsigned int shadow, float, float, float, float);
void sub_81DC0(int x0, int y0, int x1, int y1, unsigned int colour, unsigned char top, unsigned char bottom);
void sub_2D76B0(int x0, int y0, int x1, int y1, int radius, float alpha);
void sub_2D8100(float x0, float y, float x1, float alpha0, float alpha1, int blue);     /* a line that fades from one end to the other */
void sub_2D82F0(Menu *menu, MenuItem *item, Rect *rect);
void sub_2D9390(Menu *menu, MenuItem *item, Rect *rect);
void sub_2BF650(int medal, int x, int y, int w, int h, float alpha);
void sub_71740(void *item, int cond);

void sub_2E55F0(void);
void sub_2E5750(void);
void sub_2F2FF0(void);
void sub_2F38E0(void);
float sub_2F45F0(struct Objective *objective, Menu *menu, int left, int y, int right, int bottom, int alpha, int draw);

int sub_2D2250(void);
void sub_2D38C0(void);
int sub_2DB870(void);
int sub_2BE300(int index);
int sub_2BE690(int weapon, int variant);
struct WeaponSet *sub_2C0290(int set);
void sub_2C3300(void);
#endif
