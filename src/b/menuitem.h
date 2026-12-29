/* what menu.c and menuitem.c call of each other. Not in menu.h: two more declarations there change sub_15E4F0, sub_1A2470 and sub_30D7B0, which do not use them */
#ifndef MENUITEM_H
#define MENUITEM_H
#include "menu.h"

MenuItem *sub_79DB0(char *text, int id, int flags, float height, void *callback, void *draw);    /* menu.c */
void sub_7D6D0(MenuOption *option);                                                             /* menuitem.c */

#endif
