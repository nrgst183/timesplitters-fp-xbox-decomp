#ifndef STORAGE_H
#define STORAGE_H
/* saves on the hard disk and on memory units, src/a/card.c. Results: 0 or an error */
#include "types.h"

int   sub_25280(int device, char *path, char *file, void *dst, int size, int flags);         /* read (guess) */
int   sub_25710(void *data, unsigned int size, int *length, int flags);
void  sub_25860(void);
int   sub_26320(char *file, char *name, int size, int crc, int serial, int device, char *path);     /* the device that holds the save, its folder in path (guess) */
int   sub_263E0(int device, char *file, char *name, void *data, unsigned int size, int flags);      /* write (guess) */
int   sub_26740(int device, char *file, char *name, int crc, void *data, unsigned int size, int flags);
#endif
