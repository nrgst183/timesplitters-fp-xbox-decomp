#ifndef PAK_H
#define PAK_H

#define MAX_PAKS 30

/* 16-byte directory entry; the directory sits at PakHeader.dirOffset */
typedef struct PakEntry {
    unsigned int hash;      /* crc32 of the file name */
    unsigned int offset;
    unsigned int size;
    unsigned int packedSize; /* 0x0C bytes in the archive when packed, else 0 (pakFileRead) */
} PakEntry;

/* start of a .pak; the directory is the last dirSize bytes of the file */
typedef struct PakHeader {
    char         magic[4];  /* "P5CK" */
    unsigned int dirOffset;
    unsigned int dirSize;
} PakHeader;

typedef struct PakFile {
    int       file;         /* 0x00 file handle, -1 when fully in memory */
    int       unk04;
    int       numEntries;   /* 0x08 */
    char     *data;         /* 0x0C whole archive, when in memory */
    PakEntry *entries;      /* 0x10 */
    char     *name;         /* 0x14 */
    int       memType;      /* 0x18 -1 = free slot */
} PakFile;

unsigned int crc32String(char *str);

int pakOpen(char *name, int inMemory, int memType);
void pakClose(int slot);
void sub_62B60(void);
void *pakGetFile(char *name, int *outSize);
int pakFileSize(char *name);
int pakFileRead(char *name, void *dst, int size);
int pakGetSortKey(char *name, int offset, char *srcFile, int srcLine);

int pakOpenMemory(char *data, int size, int memType);
int fileLoadInto(char *name, void *dst, int size);
unsigned int crc32(unsigned char *data, int len);

void *pakLoadFile(char *name, int, int *size);
#endif
