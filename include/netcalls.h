#ifndef NETCALLS_H
#define NETCALLS_H
#include "types.h"
#include "actors.h"
#include "menu.h"
#include "net.h"
/* the network and the online menus, for other areas. A header of its own, so that the number of declarations in the large ones stays */

/* src/h/netClients.c */
void sub_3563C0(NetClient *client);
void sub_3567F0(int value);

/* src/h/network.c */
void sub_3529A0(void);
int sub_3533D0(void);
void sub_355F60(NetClient *client);

/* src/h/networkGame.c */
int sub_356DE0(void);
int sub_357D20(void);
int sub_3591C0(void);
void sub_359AA0(NetClient *client);
void sub_35A090(Player *player);
int sub_35CE80(Player *player);
int sub_35CF80(Chr *chr);

/* src/h/networkState.c */
void sub_35DB10(Player *player);

/* src/h/onlineIds.c */
void sub_35E1D0(int client, OnlineId *id);

/* src/h/onlineMenu.c */
void sub_361410(Menu *menu);
void sub_361870(Menu *menu);
void sub_361D40(Menu *menu);

/* src/h/onlineSlots.c */
int sub_35E5C0(int publicOnly);
int sub_35E630(void);

/* src/h/onlineStats.c */
int sub_35EAE0(int stat);
int sub_35EF20(int stat);
void sub_35EF70(OnlineId *id);
void sub_35F0F0(void);
void sub_35F830(void);

/* src/f/onlineWidgets.c */
void sub_1A0D80(Menu *menu, MenuItem *item, Rect *rect);

/* the network library's side: src/a/account.cpp, netsocket.cpp, servermaps.cpp, friendlist.cpp */
int sub_32030(void);
int sub_32F10(int *out, int *error);
void sub_344E0(void);
void sub_35920(void);
int sub_35970(void);
void sub_370C0(void);
int sub_38D00(int player);
void sub_3AAF0(int a, int on);
#endif
