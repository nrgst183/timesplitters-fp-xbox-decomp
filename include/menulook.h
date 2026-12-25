#ifndef MENULOOK_H
#define MENULOOK_H
/* builds the looks of menustyle.h, src/c/menustyle.c. Not in menustyle.h, which every menu sees */
#include "menustyle.h"

MenuStyleSet *menuStyleGetCurrent(void);
ItemStyle *itemStyleGetCurrent(void);
FrameStyle *frameStyleGetCurrent(void);
BoxStyle *boxStyleGetCurrent(void);
ItemStyle *itemStyleFind(int id);
BoxStyle *boxStyleFind(int id);
ItemStyle *itemStyleCreate(int id, int copyFrom);
MenuStyleSet *menuStyleCreate(int id, int copyFrom);
FrameStyle *frameStyleCreate(int id, int copyFrom);
BoxStyle *boxStyleCreate(int id, int copyFrom);
void menuStyleSetIds(int state, int itemStyle, int boxStyle);
void menuStyleSetFrame(int frameStyle);
void menuStyleClearEdit(void);
int menuStyleSelect(int id);
void frameStyleSet(float a, float b, float c, float d);
void sub_805A0(int a);
void sub_805B0(int a, int b);
void sub_805D0(float a, float b, float c, float d);
void sub_80610(float a, float b);
void sub_80630(float a, float b);
void sub_80650(float a, float b);
void sub_80670(float a, float b, float c, float d);
void sub_806B0(float a, float b, float c, float d, float e);
void sub_806F0(int a, float b, float c, int d);
void sub_80730(int a, int b, int c, int d, int e, int f);
void sub_80780(int a);
void sub_807A0(int a);
void sub_807C0(int a, int b);
void sub_807E0(int a);
void sub_809D0(int i, int a, int b);
void sub_809F0(int i, int a);
void sub_80A10(int i, int a);
void sub_80A30(int a, int b, int c, int d);
void sub_80A60(int a, int b, int c, int d, int e, float f);
void sub_80AA0(int a, int b, float c);
void sub_80AD0(int a, int b, int c);
void sub_80B30(int a, int b, int c);
#endif
