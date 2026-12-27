#ifndef FESL_PING_H
#define FESL_PING_H
/* how far away other players and the servers are. C */
#ifdef __cplusplus
extern "C" {
#endif

typedef struct FeslPings {      /* 8 bytes, made by 0x3C4170 */
    struct FeslPing *first;     /* 0x00 */
    int   nextId;               /* 0x04 */
} FeslPings;

typedef struct FeslPingInfo {   /* 0x2C bytes, filled by 0x3C4230 */
    char  user[24];             /* 0x00 '$' and 16 digits (guess: the length) */
    int   time;                 /* 0x18 milliseconds, 0 = not reached */
    int   id;                   /* 0x1C */
    int   unk20;
    int   service;              /* 0x24 1 = a server, 0 = a player */
    int   lost;                 /* 0x28 packets without an answer */
} FeslPingInfo;

int  sub_3C3DA0(void *out, unsigned int size, const char *text);    /* the number of a user (XUID) out of its text; 0 = no room */
int  sub_3C3E00(char *out, const void *user);                       /* and back */
FeslPings *sub_3C4170(void);
void sub_3C4190(FeslPings *pings);
int  sub_3C41F0(FeslPings *pings, const char *user, const char *data, int size);     /* asks for a player; its number, 0 = no memory */
int  sub_3C4230(FeslPings *pings, char *data, int *size, FeslPingInfo *info);        /* the next answer, 0 = none */
#ifdef __cplusplus
}
#endif
#endif
