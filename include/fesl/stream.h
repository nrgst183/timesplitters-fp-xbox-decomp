#ifndef FESL_STREAM_H
#define FESL_STREAM_H
/* packets over one connection to the server: 12 bytes of head (kind, code, size), then the text. C */
#include "platform.h"
#include "secure.h"

#ifdef __cplusplus
extern "C" {
#endif
typedef struct FeslStream {     /* made by 0x3BAA30 */
    FeslSecure *secure;         /* 0x000 the connection, 0 = none */
    struct sockaddr_in remote;  /* 0x004 */
    unsigned int localAddress;  /* 0x014 */
    int   localPort;            /* 0x018 */
    char  host[64];             /* 0x01C */
    int   state;                /* 0x05C STREAM_.. */
    unsigned int retry;         /* 0x060 when the next try begins */
    int   outSize;              /* 0x064 what waits to be sent */
    int   outDone;              /* 0x068 */
    int   outRoom;              /* 0x06C */
    char *out;                  /* 0x070 */
    int   inSize;               /* 0x074 of the packet that comes */
    int   inDone;               /* 0x078 */
    char *packet;               /* 0x07C 0 = its head is not complete */
    char  head[12];             /* 0x080 */
    short ssl;                  /* 0x08C */
    short hasTicket;            /* 0x08E */
    FeslTicket ticket;          /* 0x090 */
    FeslCrypt crypt;            /* 0x0E4 */
} FeslStream;
ASSERT_SIZE(FeslStream, 0x2F0);
enum { STREAM_NEW, STREAM_ACCEPT, STREAM_CONNECT, STREAM_OPEN, STREAM_CLOSED };

int  sub_3BB160(FeslStream *s, int *kind, int *code, char **text);
int  sub_3BB220(FeslStream *s, int *kind, int *code, char *out, int max);     /* the same, and gives what was left of it back */
FeslStream *sub_3BAA30(int size);                               /* makes one, size bytes for what waits to be sent */
void sub_3BAA80(FeslStream *s);                                 /* gives it back */
int  sub_3BAAC0(FeslStream *s);                                 /* ends the connection it has; always 0 */
void sub_3BAB00(FeslStream *s, int on);                         /* secured from now on, 1 = yes */
void sub_3BAB20(FeslStream *s);                                 /* goes a step on */
int  sub_3BB040(FeslStream *s, int kind, int flags, const char *data, int size);     /* a packet, or -205 when not connected */
int  sub_3BB290(FeslStream *s, const char *host, unsigned long ip, int port);         /* begins to connect */
#ifdef __cplusplus
}
#endif
#endif
