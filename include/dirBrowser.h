#ifndef DIRBROWSER_H
#define DIRBROWSER_H
/* listings of the directory browser, l/dirBrowser.c */

typedef struct DirEntry {       /* 368 bytes */
    int   type;                 /* 0x00 0 = directory */
    char  name[52];
    union {                     /* 0x38 */
        __int64 number;         /* on the server, sub_1B2970 */
        struct { unsigned short stat, folder; };        /* of listings built here: a statistic, and the folder it opens: sub_1B2FF0 */
    };
    int   unk40;
    int   flags;                /* 0x44 */
    char  author[32];           /* 0x48 */
    char  text[256];            /* 0x68 */
    float rating;               /* 0x168 from 0 (these four are guesses) */
    int   votes;                /* 0x16C */
} DirEntry;
ASSERT_SIZE(DirEntry, 368);

/* a listing as sub_1B2EA0 copies it (0x159A words) */
typedef struct DirListing {     /* 0x5668 bytes */
    char  path[32];
    int   count;                /* 0x20 */
    int   unk24;
    DirEntry entry[60];         /* 0x28 */
} DirListing;
ASSERT_SIZE(DirListing, 0x5668);

typedef struct DirLevel {       /* 0x5670 bytes */
    char  path[32];
    int   count;                /* 0x20 */
    int   unk24;
    DirEntry entry[60];         /* 0x28 */
    int   selected;             /* 0x5668 */
    int   unk566C;
} DirLevel;
ASSERT_SIZE(DirLevel, 0x5670);

/* directory browser: a stack of listings that slide in and out */
typedef struct DirBrowser {     /* 0x3B828 bytes */
    DirLevel level[11];         /* the last one is read ahead */
    int   depth;                /* 0x3B6D0 */
    int   current;              /* 0x3B6D4 */
    int   ready;                /* 0x3B6D8 */
    int   x;                    /* 0x3B6DC left side of the boxes */
    float y;                    /* 0x3B6E0 where the next line is drawn */
    float lastY;                /* 0x3B6E4 */
    int   searching;            /* 0x3B6E8 the selected line has not been drawn yet */
    int   scroll;               /* 0x3B6EC how far the lines have moved up */
    float scrollSpeed;          /* 0x3B6F0 */
    int   endY;                 /* 0x3B6F4 */
    int   topY;                 /* 0x3B6F8 of the innermost listing */
    int   selectedY;            /* 0x3B6FC */
    int   shift;                /* 0x3B700 how far the lines have moved to the left */
    int   right;                /* 0x3B704 moves with x (guess) */
    int   saved;                /* 0x3B708 */
    float slide;                /* 0x3B70C 0..1 */
    float slideSpeed;           /* 0x3B710 */
    float slideDir;             /* 0x3B714 */
    float entrySlide[60];       /* 0x3B718 */
    int   busy;                 /* 0x3B808 */
    int   readAhead;            /* 0x3B80C */
    int   refresh;              /* 0x3B810 */
    int   top, left;            /* 0x3B814 */
    float width;                /* 0x3B81C */
    float alpha;                /* 0x3B820 */
    int   unk3B824;
} DirBrowser;
extern DirBrowser *dword_789820, *dword_789824;             /* saved and current */

int   sub_1B5130(void);                                     /* f/sharedMaps.c, both always 0 */
int   sub_1B5140(DirLevel *out);
DirLevel *sub_2DB830(void);                                 /* the one shown */
int sub_2DB880(float *progress);
#endif
