#ifndef LOADLIST_H
#define LOADLIST_H
/* files waiting to be loaded, b/loadlist.c */
#include "types.h"

/* one file; 24 bytes, 750 at unk_6D7C88 */
typedef struct LoadFile {
    unsigned short kind;        /* 0x00 */
    short flags;                /* 0x02 4: set while dword_6D7C5C is, 8 and 0x10: loading failed */
    struct LoadFile *next;      /* 0x04 */
    int   key;                  /* 0x08 place on the disc */
    char *name;                 /* 0x0C */
    void *data;                 /* 0x10 */
    int   size;                 /* 0x14 */
} LoadFile;
ASSERT_SIZE(LoadFile, 24);

/* one texture; 28 bytes, at unk_6DC2E0 */
typedef struct LoadTexture {
    short kind;                 /* 0x00 */
    int   id;                   /* 0x04 */
    char *name;                 /* 0x08 */
    int   key;                  /* 0x0C */
    int   unk10;                /* 0x10 */
    int  *unk14;                /* 0x14 */
    struct LoadTexture *next;   /* 0x18 */
} LoadTexture;
ASSERT_SIZE(LoadTexture, 28);

/* a cut-scene file, 24 bytes */
typedef struct CsPak {
    int   id;                   /* 0x00 'EMPY' = no file */
    char *name;                 /* 0x04 */
    void (*loaded)(void);       /* 0x08 */
    int   triggers;             /* 0x0C one bit for each place that starts it */
    int   unk10;
    int   size;                 /* 0x14 */
} CsPak;
ASSERT_SIZE(CsPak, 24);

LoadFile *sub_630C0(char *name);                            /* the file of that name, or 0 */
LoadFile *sub_63290(char *name);
void sub_63A40(char *name, void *data);                     /* add a model */
void sub_63B40(char *name, void *data);                     /* add a texture */

extern LoadFile unk_6D7C88[750];
extern LoadTexture unk_6DC2E0[];
void sub_616D0(int which, CsPak *list, int count);
void sub_61720(CsPak *a, CsPak *b);
void *sub_62F50(char *name, int memType, int *outSize);
#endif
