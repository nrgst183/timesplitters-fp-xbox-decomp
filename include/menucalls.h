#ifndef MENUCALLS_H
#define MENUCALLS_H
#include "types.h"
#include "menu.h"
/* menus and screens, for the screens of other areas. A header of its own, so that the number of declarations in the large ones stays */

/* src/b/menu.c */
MenuItem *menuFindItemNth(Menu *page, int id, int n);
void *sub_70330(int load);
void sub_70F90(float a, float b, float c, float d);
void sub_70FD0(float a, float b, float c, float d);
char *sub_71700(char *text, int flags, float width);
MenuOption *menuGetOption(MenuItem *item, int index);
void sub_72560(Menu *menu, float *box);
void sub_73380(Menu *menu, MenuItem *item);
float sub_744F0(int font, char *text, float width);
int menuPageIsFocused(Menu *page);
float sub_74BC0(void);
int sub_75580(Menu *page, int id);
void sub_755D0(MenuItem *item);
void sub_756A0(MenuItem *item);
void sub_772E0(Menu *page, float a);
Menu *sub_79D20(MenuDef *def, int a, int b);

/* src/b/small.c */
void sub_70F20(Menu *menu, void *onClose);
int sub_73DE0(Menu *menu);             /* may its cursor move? */
void sub_5FEB0(void *p);
int sub_64D40(void);
int sub_65210(void);
char *sub_66470(int i);
void sub_665A0(void);
void sub_665B0(void);
void sub_71010(void);
void sub_71730(void *p, int a);
void sub_71E40(int a);
int sub_74830(void);

/* src/f/mapSave.c */
int sub_190520(void);
int sub_190AC0(int device);

/* src/f/misc18.c */
void sub_18A950(void);

/* src/f/onlineLobby.c */
void sub_19AB60(int a1, int a2);

/* src/f/onlineStart.c */
void sub_195CD0(Menu *menu);
void sub_196080(Menu *menu);

/* src/f/saveData.c */
int sub_193BB0(Menu *menu, void *screen);

/* src/g/frontNetwork.c */
void sub_1CBC30(void);
void sub_1CC440(Menu *arg);

/* src/h/shared_online.c */
void sub_35EA20(int value);

/* no source yet */
void sub_361A20(Menu *menu);

/* src/l/attract.c */
void sub_2D74F0(void);
void sub_2D7AE0(Menu *menu);
void sub_2D8060(Menu *menu);

/* src/l/botSetup.c */
void sub_2D2BC0(int flags);
int sub_2D2BE0(int unused, int rules);
int sub_2D3B00(int i);
void sub_2D5F10(Menu *menu);
void *sub_2D6490(void);

/* src/l/dirBrowser.c */
int sub_2DB450(void);
void sub_2DB510(int i);
void sub_2DB850(int i);

/* src/l/dirDraw.c */
int sub_2DCBC0(int x, int y, int width, int margin, int height, float alpha);

/* src/l/mapSelect.c */
void sub_2FAFA0(void);

/* src/l/padPicture.c */
struct PadPicture;
void sub_2E0500(struct PadPicture *picture, float x, float y, int wide, int unused, int kind);
void sub_2E4290(struct PadPicture *picture, Menu *menu, int focused, int front, float x, float y, float middle, float bottom, float top);
void sub_2E42F0(float x, float y, float alpha);

/* src/l/panelDraw.c */
void sub_2D7F90(int x0, int y0, int x1, int y1, int size, float alpha);
void sub_2D91F0(Menu *menu);

/* src/l/pauseMenu.c */
float sub_2E44A0(void);
void sub_2E4620(Menu *menu);
int sub_2E68C0(int player);
void sub_2E68E0(int player);
int sub_2E7EB0(int player);
void sub_2EC250(void);
void sub_2EC850(int text);
void sub_2ED7B0(void);
int sub_2F2EF0(void);

/* src/l/registerScreen.c */
void sub_2D0970(Menu *menu);

/* src/l/setupMenu.c */
int sub_2BE270(int weapon);
int sub_2BE650(int weapon, int variant);
int sub_2BE890(void);
int sub_2BE8D0(void);
int sub_2BE950(void);
void sub_2BF260(Rect *r, int tex, unsigned int colour);
void sub_2BF2C0(Rect *r, int tex, unsigned int plateColour, unsigned int colour);
void sub_2BFBF0(void);
int sub_2BFF30(void);
void sub_2C8900(void);
void sub_2D2C70(void);
#endif
