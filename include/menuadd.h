#ifndef MENUADD_H
#define MENUADD_H
#include "menu.h"
/* lines of a menu being built, src/b/menu.c, menuitem.c and small.c. Not in menu.h, which every menu sees */
void sub_70F50(void *p, float a, float b, float c, float d);
void sub_71E00(void);
void sub_7D4D0(int a, float b);
void sub_7D680(int flags, float height, short a, int text, int text2);
void menuAddOnOff(void);
void menuBindPercent(float *setting, MenuItem *item);
#endif
