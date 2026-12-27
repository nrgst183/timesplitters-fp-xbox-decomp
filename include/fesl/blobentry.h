#ifndef FESL_BLOBENTRY_H
#define FESL_BLOBENTRY_H
/* what the server says of one map or replay; the game reads it as well (src/a/servermaps.cpp). The fields have the names of the values that fill them (0x3AC700) */
#include "../types.h"
#include "../fesl.h"
#include "owner.h"

class FeslDate {                /* 12 bytes; the first of a month in 1900 when nothing is known */
public:
    FeslDate();                 /* 0x3BA7F0 */
    int sub_3BA5A0(int day);    /* takes a day of the month that is set; -1, -2 when there is none */
    int sub_3BA620(const char *text);   /* JAN-31-1900 */
    int set(int newMonth, int newDay, int newYear)      /* only inlined; -3 for a year before 1900 */
    {
        month = newMonth;
        if (newYear >= 1900) {
            year = newYear;
            return sub_3BA5A0(newDay);
        }
        return -3;
    }
    int month, day, year;       /* the month from 1 */
};

class BlobEntry {
public:
    BlobEntry();                /* 0x3ACBA0 */
    bool pair(char *name, int nameSize, char *value, int valueSize);    /* the next one; false at the end */
    OnlineMessage *message;     /* 0x000 where the pairs are read from */
    __int64 id;                 /* 0x008 blobId */
    BlobOwner owner;            /* 0x010 ownerId, ownerType */
    int   type;                 /* 0x020 */
    int   formatType;           /* 0x024 */
    __int64 iconId;             /* 0x028 */
    FeslDate createDate;        /* 0x030 */
    FeslDate updateDate;        /* 0x03C */
    char  author[32];           /* 0x048 creator */
    char  name[32];             /* 0x068 */
    int   downloadCount;        /* 0x088 */
    float rating;               /* 0x08C */
    int   reviewCount;          /* 0x090 */
    char  version[32];          /* 0x094 */
    char  shortDescription[80]; /* 0x0B4 */
    char  text[255];            /* 0x104 longDescription */
    char  locale[33];           /* 0x203 the length is a guess, 32 are read */
    int   unk224;               /* 0x224 */
    int   index;                /* 0x228 its number in the message */
};
ASSERT_SIZE(BlobEntry, 0x230);
ASSERT_OFFSET(BlobEntry, unk224, 0x224);

/* a list of maps, read one after the other */
class BlobList {
public:
    BlobList(OnlineMessage *m); /* 0x3AC6D0 */
    bool next(BlobEntry *entry);        /* 0x3AC700 */
    OnlineMessage *message;     /* 0x00 */
    int  index;                 /* 0x04 */
    bool more;                  /* 0x08 nextChunkFlag */
};
ASSERT_SIZE(BlobList, 12);
#endif
