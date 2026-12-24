#ifndef TEXTURE_H
#define TEXTURE_H
#include "types.h"

typedef struct TexInfo {        /* 52 bytes; earlier name: Texture */
    char  pad00[0x18];
    unsigned int flags;         /* 0x18 */
    int   file;                 /* 0x1C number of the texture file, -1 = none: sub_18130 */
    unsigned char unk20, unk21; /* 0x20 how it repeats across and down(?) */
    unsigned char format;       /* 0x22 0-7 */
    unsigned char unk23;
    unsigned short unk24;       /* 0x24 width before rounding? (a/tex.c) */
    unsigned short width;       /* 0x26 */
    unsigned short unk28;       /* 0x28 height before rounding? */
    unsigned short height;      /* 0x2A */
    float unk2C, unk30;         /* 0x2C from 0x1C and 0x20 of the file */
} TexInfo;
ASSERT_SIZE(TexInfo, 52);
ASSERT_OFFSET(TexInfo, width, 0x26);

typedef struct TexBank {        /* g_texTable points to it */
    TexInfo *info;              /* 0x00 */
    unsigned char *usage;       /* 0x04 */
    int   unk08;
    int   count;                /* 0x0C */
} TexBank;
ASSERT_SIZE(TexBank, 16);

typedef struct TexRef {         /* 16 bytes, array at dword_708780 */
    int   tex;                  /* 0x00 */
    int   unk04[2];
    int   flags;                /* 0x0C */
} TexRef;
ASSERT_SIZE(TexRef, 16);

/* start of a texture file, 128 bytes; the pixels follow */
typedef struct XbtHeader {
    int   width, height;        /* 0x00 of the memory */
    int   realWidth, realHeight; /* 0x08 */
    int   numMipmaps;           /* 0x10 */
    int   format;               /* 0x14 0-7 */
    int   unk18;
    float unk1C, unk20;
    int   index;                /* 0x24 in the texture table, once it is there */
    int   unk28[22];
} XbtHeader;
ASSERT_SIZE(XbtHeader, 128);

extern TexBank *g_texTable;

int texGetId(int index);
char *texGetName(int index);
void sub_81220(void);
void texLoadGroup(int mask);

void texLoad(int index);
extern char byte_4B9074;
extern int dword_4D9658;
extern int dword_4E0D6C;
extern unsigned int dword_55FAD4;                           /* size of the target */
extern unsigned int dword_55FAD8;
extern int dword_55FB18;
extern int dword_55FB1C;
extern int dword_55FB20;
extern float dword_55FB24;
extern int dword_55FB28;
extern TexInfo unk_563120[];
extern int dword_6652E0[];
extern int dword_665408;
extern int dword_7B9790;
extern int dword_7B9794;
extern int dword_7B9798;
extern int dword_7B979C;
extern int dword_7BA040[];
int sub_81C10(int i);
char sub_185D0(int width, int height, int *out);
void sub_81AD0(float x0, float y0, float x1, float y1, int colour);
void sub_81B20(float x0, float y0, float x1, float y1, int colour);
void sub_81B70(float x0, float y0, float x1, float y1, int colour);
void sub_81BC0(float x0, float y0, float x1, float y1, int colour);
#endif
