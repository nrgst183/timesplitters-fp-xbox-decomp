#ifndef FESL_BLOBQUERY_H
#define FESL_BLOBQUERY_H
/* what the game says of a map when it sends or looks for one, and the content that comes back (blobservice.cpp, src/a/servermaps.cpp) */
#include "blobentry.h"
#include "matches.h"

/* the content of one, base 64 in the message */
class BlobData {
public:
    BlobData(OnlineMessage *m); /* 0x3AC5B0 */
    bool copy(void *dst, int size);     /* 0x3AC600 */
    OnlineMessage *message;     /* 0x00 */
    __int64 id;                 /* 0x08 blobId */
    int size;                   /* 0x10 in bytes, too large by up to 2 */
};
ASSERT_SIZE(BlobData, 0x18);

/* what is said about a map when it is sent; the names of the first three functions are guesses of the game's side */
class BlobInfo {
public:
    BlobInfo();                         /* 0x3ACA80 */
    void setKind(int kind);             /* 0x3ACAB0 */
    void setAuthor(const char *text);   /* 0x3ACAC0 */
    void setName(const char *text);     /* 0x3ACAD0 */
    void setVersion(const char *text);  /* 0x3ACAE0 */
    void setText(const char *text);     /* 0x3ACAF0 */
    void setLanguage(const char *text); /* 0x3ABE70, folded */
    void setUnk(const char *text);      /* 0x3B64B0, folded: the short description */
    void setPairs(NetPair *pairs, int count);   /* 0x3ACB50 */
    int   formatType;           /* 0x00 */
    __int64 iconId;             /* 0x08 -1 = none */
    const char *creator;        /* 0x10 */
    const char *name;           /* 0x14 */
    const char *version;        /* 0x18 */
    const char *shortDescription;       /* 0x1C */
    const char *longDescription;        /* 0x20 */
    const char *locale;         /* 0x24 */
    NetPair *attributes;        /* 0x28 */
    unsigned int numAttributes; /* 0x2C */
};
ASSERT_SIZE(BlobInfo, 48);

/* one pair that must be there */
struct Filter {
    NetPair *pair;
    int unk04;                  /* its type */
    Filter() { pair = 0; unk04 = 0; }
    void set(NetPair *p) { unk04 = 0; if (p) pair = p; }
};

/* what is asked for */
class BlobQuery {
public:
    BlobQuery();                        /* 0x3ACB00 */
    void setKind(int kind);             /* 0x3B06E0, folded */
    void setOwner(BlobOwner *newOwner); /* 0x3ACAB0, folded */
    void setName(const char *text);     /* 0x3ACAE0, folded */
    void setMaxSize(int size);          /* 0x3ABE70, folded */
    void setPairs(Filter *pairs, int count);    /* 0x3ACB50, folded */
    void sub_3ACB30(bool on);
    void sub_3ACB40(bool on);
    BlobOwner *owner;           /* 0x00 */
    int   type;                 /* 0x04 -1 = any */
    FeslDate *createStart;      /* 0x08 */
    FeslDate *createEnd;        /* 0x0C */
    FeslDate *updateStart;      /* 0x10 */
    FeslDate *updateEnd;        /* 0x14 */
    const char *name;           /* 0x18 */
    bool  caseSensitive;        /* 0x1C */
    bool  wildcards;            /* 0x1D */
    int   minSize;              /* 0x20 -1 = any */
    int   maxSize;              /* 0x24 */
    Filter *filters;            /* 0x28 */
    unsigned int numFilters;    /* 0x2C */
};
ASSERT_SIZE(BlobQuery, 48);
#endif
