#ifndef ONLINE_H
#define ONLINE_H
#include <string.h>
#include "net.h"


typedef struct OnlineFriend {       /* 0x78, somebody met online */
    OnlineId id;
    union {                         /* 0x18 */
        unsigned char valid;
        char name[50];
    };
    char  text[0x2A];               /* 0x4A of its line; the length is what fits */
    unsigned char flags;            /* 0x74 1 guest (guess), sub_361D40 */
} OnlineFriend;

/* statistic the game reports to the leaderboards */
typedef union StatValue { int i; float f; } StatValue;

typedef struct StatDef {            /* 0x2C */
    int   name;                     /* string id */
    unsigned char type;             /* 0x04 StatType */
    unsigned char unk05, unk06, unk07;
    char  batch;                    /* 0x08 upload batch the pending value belongs to */
    char  pad09[3];
    StatValue value;    /* 0x0C */
    char  text[25];                 /* 0x10 */
} StatDef;

typedef struct StatRow {            /* 0x88 */
    char  name[0x38];               /* 0x00 the length is what fits */
    OnlineId id;                    /* 0x38 */
    __int64 xuid;                   /* 0x50 */
    char  text[0x1C];               /* 0x58 */
    int   stat;                     /* 0x74 index into the stat table */
    int   unk78;
    StatValue value;    /* 0x7C */
    unsigned char type, unk81;      /* 0x80 */
    char  pad82[6];
} StatRow;

typedef struct StatBatch {          /* 0xAA8 */
    StatRow rows[20];
    volatile unsigned char count;   /* 0xAA0 volatile (guess): the original reads it again where it is known, sub_35ECC0 */
    unsigned char used;             /* 0xAA1 */
    unsigned char id;               /* 0xAA2 1-based */
    unsigned char ready;            /* 0xAA3 waiting for upload */
    char  padAA4[4];
} StatBatch;

#define MAX_STATS   350
#define MAX_BATCHES 20

typedef struct RankName { int minimum, name; } RankName;

extern OnlineId     dword_76B250[4], dword_76BA30[16];
extern int          dword_76B210[16];
extern OnlineFriend dword_76B2B0[16];
extern StatDef      dword_541EB0[MAX_STATS];
extern int          dword_76BBB0, dword_76BBB4, dword_76BBB8, dword_76BBC8, dword_76BBCC, dword_76BBD0, dword_76BBD4, dword_76BBD8;
extern int          dword_76B1C0, dword_76B1C4, dword_76B208;
extern unsigned char byte_76BD68;
extern StatBatch   *dword_76BD78;
extern int          dword_545D70[4], dword_545D80, dword_545D6C;
extern struct { int name, minimum; } dword_545D1C[];
extern char         byte_76BEC0[4][55];

void  sub_376A0(void);
void  sub_3A5F0(void);
void  sub_38760(void);
int   sub_3AFD0(void);
void  sub_389B0(void);
void  debugNull(int);
void  sub_2FFD0(void);
void  sub_366B0(void);
void  sub_370E0(void);
void  sub_372F0(void);
void  sub_300D0(void);
void  sub_3AAC0(int);
void  sub_35FBA0(void);
void  sub_35E980(void);
void  sub_36C00(int, StatRow *);
int   sub_36820(int, StatRow *rows, int, int *count);
extern Lobby dword_7991A0[];        /* the list that sub_3BD10 fills, dword_7973D0 of them */
int   sub_35F110(int *outCount, int max, StatRow *out);
void  onlineStatSet(int player, int stat, int value, __int64 *session);
int   sub_35DE70(void);
int   sub_35E550(void);
void  sub_35E6D0(void);
void  sub_35EA70(void);

#endif
