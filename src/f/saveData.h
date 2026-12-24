#ifndef SAVEDATA_H
#define SAVEDATA_H
/* shared by mapSave.c and saveData.c */
#include "storage.h"

/* one saved profile found on a storage unit */
typedef struct SaveEntry {
    char  path[0x104];
    char  name[0x40];       /* 0x104 */
    int   date;             /* 0x144 copied to SavedMap.date, sub_190720 */
    int   device;           /* 0x148 */
    unsigned int size;      /* 0x14C */
} SaveEntry;

void  sub_25E40(int device, char *name, void *callback, int arg);
void  sub_25FF0(int device, char *name, void *callback, int arg);
int   mapTitlePrefix(char *title, int *prefixLen);
#endif
