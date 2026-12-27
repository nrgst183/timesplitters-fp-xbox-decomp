#ifndef FESL_ADVERT_H
#define FESL_ADVERT_H
/* games made known in the local net, and the list of those that others make known. C */
#ifdef __cplusplus
extern "C" {
#endif

struct FeslAdverts;                             /* the list itself, advert.c */
/* advert.c */
int  sub_3C7B90(struct FeslAdverts *adverts, const char *kind, const char *name, const char *note, const char *address, int period);
int  sub_3C7E10(struct FeslAdverts *adverts, const char *kind, const char *name);
int  sub_3C7E80(struct FeslAdverts *adverts, const char *kind, const char *ways, char *out, int size, int all);
struct FeslAdverts *sub_3C8170(int count);
void sub_3C82E0(struct FeslAdverts *adverts);

typedef struct FeslAdvertPart {
    void (**object)(void *);                    /* 0x00 its second word is the function that ends it (guess) */
    int   unk04, unk08;
} FeslAdvertPart;

typedef struct FeslAdvertiser {                 /* 0xC0 bytes, made by 0x3C7660 */
    const char *settings;                       /* 0x00 0 = the library's own text */
    char  kind[0x60];                           /* 0x04 the last kind that was made known (guess: the length) */
    struct FeslAdverts *adverts;                       /* 0x64 */
    struct FeslAdverts *others;                        /* 0x68 ended like the first, never set in this file */
    int   unk6C[4];
    int   unk7C;
    int   unk80;                                /* 0x80 0xFE */
    int   unk84;                                /* 0x84 0x20 */
    int   unk88;                                /* 0x88 0x20 */
    int   period;                               /* 0x8C seconds between two packets */
    FeslAdvertPart parts[4];                    /* 0x90 */
} FeslAdvertiser;
ASSERT_SIZE(FeslAdvertiser, 0xC0);

/* advertiser.c */
void sub_3C74B0(FeslAdvertiser *a);
int  sub_3C7510(FeslAdvertiser *a, const char *kind, const char *name, const char *note);       /* makes a game known */
void sub_3C75F0(FeslAdvertiser *a, const char *kind, const char *name);     /* no longer */
int  sub_3C7610(FeslAdvertiser *a, const char *kind, char *out, int size);  /* the games of others, a line for each; how many */
FeslAdvertiser *sub_3C7660(void);
void sub_3C76A0(FeslAdvertiser *a);
#ifdef __cplusplus
}
#endif
#endif
