#ifndef FESL_PLATFORM_H
#define FESL_PLATFORM_H
/* the library's ground on this console: the connection to the net, sockets, addresses, the thread and its locks. C */
#include "netbytes.h"
#include <xtl.h>
#include <string.h>
#include "../types.h"
#ifdef __cplusplus
extern "C" {
#endif

/* a name of four letters, as the settings, states and errors have it */
#define FESL_TAG(a, b, c, d) (((a) << 24) | ((b) << 16) | ((c) << 8) | (d))

/* memory: 0x3ABC20, 0x3ABC50 */
void *sub_3ABC20(int size);
void  sub_3ABC50(void *memory);

/* a lock that its owner may take again */
typedef struct FeslLock {
    DWORD owner;                /* 0x00 the thread, 0 = free */
    DWORD count;                /* 0x04 */
    LONG  taken;                /* 0x08 */
    CRITICAL_SECTION section;   /* 0x0C */
} FeslLock;
ASSERT_SIZE(FeslLock, 0x28);

/* thread.c; a lock of 0 is the library's common one */
typedef void FeslIdleCall(void *arg);
unsigned int sub_3C0CC0(void);                          /* milliseconds */
void sub_3C0CD0(FeslLock *lock);                        /* makes it */
void sub_3C0D00(FeslLock *lock);                        /* ends it */
int  sub_3C0D20(FeslLock *lock);                        /* takes it if it is free */
void sub_3C0D70(FeslLock *lock);                        /* waits for it */
void sub_3C0E00(FeslLock *lock);                        /* gives it back */
void sub_3C0E30(FeslIdleCall *call, void *arg);         /* what the thread calls again and again */
void sub_3C0E60(FeslIdleCall *call, void *arg);
void sub_3C0EC0(void);                                  /* waits until the calls are done */
void sub_3C1020(int priority);                          /* starts the thread */
void sub_3C10B0(void);

struct FeslNetSocket;
typedef int FeslNetSocketCall(struct FeslNetSocket *s, int flags, void *arg);
typedef struct FeslNetSocket {             /* made by 0x3BC580 and 0x3BC860 */
    struct FeslNetSocket *next;           /* 0x00 */
    struct FeslNetSocket *nextDead;       /* 0x04 those that wait to be freed */
    int   family;               /* 0x08 */
    int   type;                 /* 0x0C */
    int   protocol;             /* 0x10 */
    signed char opened;         /* 0x14 1 = connected, -1 = broken */
    SOCKET socket;              /* 0x18 */
    char  unk1C[0x20];
    int   mask;                 /* 0x3C set, never read (guess: what the call is to be made for) */
    unsigned int last;          /* 0x40 the last call, -1 while it runs */
    unsigned int wait;          /* 0x44 milliseconds between two calls */
    void *arg;                  /* 0x48 */
    FeslNetSocketCall *call;       /* 0x4C */
} FeslNetSocket;
ASSERT_SIZE(FeslNetSocket, 0x50);

/* an address of the original and the one that is used for it; the list ends where there is no other */
typedef struct FeslAddressMap {
    unsigned int address;       /* 0x00 */
    unsigned int mask;          /* 0x04 */
    unsigned int other;         /* 0x08 */
} FeslAddressMap;

typedef struct FeslLookup {             /* the search for the address of a name, 0x3BCE10 */
    int   done;                 /* 0x00 1 = found, less than 0 = not found */
    unsigned int address;       /* 0x04 */
    int (*poll)(struct FeslLookup *);  /* 0x08 */
    void (*free)(struct FeslLookup *); /* 0x0C */
    char  name[64];             /* 0x10 */
    XNDNS *dns;                 /* 0x50 */
    HANDLE event;               /* 0x54 */
    int   unk58;
} FeslLookup;
ASSERT_SIZE(FeslLookup, 0x5C);

/* socket.c */
int  sub_3BC550(int priority);                          /* starts the sockets */
FeslNetSocket *sub_3BC580(int family, int type, int protocol);
int  sub_3BC630(FeslNetSocket *s);                         /* closes */
int  sub_3BC6D0(FeslNetSocket *s, struct sockaddr *name, int size);           /* binds */
int  sub_3BC7D0(FeslNetSocket *s, struct sockaddr *name, int size);           /* connects */
FeslNetSocket *sub_3BC860(FeslNetSocket *s, struct sockaddr *name, int *size);   /* accepts */
int  sub_3BC920(FeslNetSocket *s, const char *data, int size, int flags, const struct sockaddr *to, int toSize);
int  sub_3BCA00(FeslNetSocket *s, char *data, int size, int flags, struct sockaddr *from, int *fromSize);
int  sub_3BCB80(FeslNetSocket *s, int what, void *data, int size);
int  sub_3BCD20(FeslNetSocket *s, int mask, int wait, void *arg, FeslNetSocketCall *call);
int  sub_3BCD50(int what, int value, void *data, void *other);
FeslLookup *sub_3BCE10(const char *name, int wait);
int  sub_3BCF50(struct sockaddr *local, int size, const struct sockaddr *remote, int remoteSize);
void sub_3BD010(void);
unsigned int sub_3BD060(void);                          /* our own address */
int  sub_3BD0F0(struct sockaddr *address, const char *text);
char *sub_3BD170(const struct sockaddr *address, char *out, int size);
unsigned short sub_3BD2B0(unsigned short value);
unsigned int sub_3BD2D0(unsigned int value);
unsigned short sub_3BD300(unsigned short value);
unsigned int sub_3BD320(unsigned int value);
unsigned int sub_3BD350(const char *text);

/* where a struct sockaddr has them: the port at 2, the address at 4, the time a packet came at 8 (the library's own use of the unused bytes) */
#define SOCKADDR_BYTES(a, place) ((unsigned char *)(a) + (place))
/* an address of the internet with nothing in it: family, port, address and the 8 unused bytes one by one (0x3C3150, 0x3C8170) */
#define SOCKADDR_CLEAR(a) \
    { \
        ((unsigned short *)(a))[0] = AF_INET; \
        ((unsigned short *)(a))[1] = 0; \
        ((unsigned int *)(a))[1] = 0; \
        ((unsigned int *)(a))[2] = 0; \
        ((unsigned int *)(a))[3] = 0; \
    }

/* netconn.c */
int  sub_3B5530(const char *options);                   /* starts the net */
typedef struct FeslSavedUser {  /* an account on this console, 256 bytes */
    int   unk00;
    DWORD options;              /* 0x04 */
    char  name[62];             /* 0x08 */
    char  passcode[62];         /* 0x46 what the user has typed (guess): 0x3ABA30 copies a text of up to 62 here, 0x3B5780 compares 4 bytes */
    char  unk84[124];
} FeslSavedUser;
ASSERT_SIZE(FeslSavedUser, 256);
int  sub_3B5670(int unused, FeslSavedUser *users, int count);       /* the accounts on this console */
int  sub_3B5780(const FeslSavedUser *user, const char *service);    /* logs on */
int  sub_3B5930(void);                                  /* signs out */
int  sub_3B5990(int what, int value, void *data, int size);
int  sub_3B59D0(int what, void *data, unsigned int size);
int  sub_3B5C50(int flags);                             /* ends it */

/* netidle.c */
const char *sub_3B5CA0(void);                           /* the number of the network adapter as a text */
typedef void FeslNetIdle(void *arg, unsigned int now);
int  sub_3B5DD0(FeslNetIdle *call, void *arg);
int  sub_3B5E20(FeslNetIdle *call, void *arg);
void sub_3B5E70(void);
void sub_3B5ED0(void);

/* dns.c */
FeslLookup *sub_3C1280(const char *name, int wait);

/* xnaddr.c: the address of a console as a text */
int  sub_3C0A70(char *out, char *end);
int  sub_3C0B20(const char *text, int *used, int open, XNADDR *address, XNKID *id, XNKEY *key);
#ifdef __cplusplus
}
#endif
#endif
