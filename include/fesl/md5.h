#ifndef FESL_MD5_H
#define FESL_MD5_H
/* md5.c, sha1.c, rc4.c: MD5, SHA-1 and RC4 of the library. C */
#ifdef __cplusplus
extern "C" {
#endif
typedef struct FeslMd5 {
    unsigned int size;          /* 0x00 bytes so far */
    unsigned int state[4];      /* 0x04 */
    unsigned char block[64];    /* 0x14 */
} FeslMd5;                      /* 0x54 bytes */

typedef struct FeslSha1 {
    unsigned int size;          /* 0x00 bytes in whole blocks */
    unsigned int rest;          /* 0x04 bytes in block */
    unsigned int state[5];      /* 0x08 */
    unsigned char block[64];    /* 0x1C */
} FeslSha1;                     /* 0x5C bytes */

typedef struct FeslRc4 {
    unsigned char x;            /* 0x000 */
    unsigned char y;            /* 0x001 */
    unsigned char table[256];   /* 0x002 */
} FeslRc4;                      /* 0x102 bytes */

void sub_3BC270(FeslMd5 *md5);                                      /* begins */
void sub_3BC2A0(FeslMd5 *md5, const void *data, int size);          /* size less than 0: a text */
void sub_3BC300(FeslMd5 *md5, unsigned char *out, int size);                 /* ends; from a size of 33 on out is a text */

void sub_3C6B30(FeslSha1 *sha);
void sub_3C6B70(FeslSha1 *sha, const unsigned char *data, unsigned int size);
void sub_3C6C30(FeslSha1 *sha, void *out, unsigned int size);

void sub_3C6730(FeslRc4 *rc4, const unsigned char *key, int keySize, int rounds);   /* sets the key; the table is mixed at least once */
void sub_3C6890(FeslRc4 *rc4, unsigned char *data, int size);       /* the same for both ways */
#ifdef __cplusplus
}
#endif
#endif
