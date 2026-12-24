#ifndef ACCOUNTS_H
#define ACCOUNTS_H
#include "net.h"
/* the accounts of the machine and the players that are muted, for other areas. A header of its own, so that the number of declarations in the large ones stays */

/* src/a/account.cpp */
typedef struct NameRec { int index; char *name; int used; } NameRec;    /* 12 bytes: an account in the list of names */
NameRec *sub_31BA0(int *count);

/* src/a/friendlist.cpp */
int sub_394A0(int player, OnlineId *id, char *name);

/* src/a/result.cpp */
NameRec *sub_37320(int *count);
#endif
