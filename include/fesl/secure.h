#ifndef FESL_SECURE_H
#define FESL_SECURE_H
/* secure.c, rsa.c: a connection by SSL 2.0, and the check of single packets by a key from outside. C */
#include "platform.h"
#include "md5.h"

/* what an authority of certificates or the owner of one is called */
typedef struct FeslCertName {
    char country[32];           /* 0x00 */
    char state[32];             /* 0x20 */
    char city[32];              /* 0x40 */
    char company[32];           /* 0x60 */
    char unit[32];              /* 0x80 */
    char common[32];            /* 0xA0 */
} FeslCertName;
ASSERT_SIZE(FeslCertName, 0xC0);

typedef struct FeslCert {       /* filled by 0x3C2410 */
    int   unk00;
    FeslCertName issuer;        /* 0x004 */
    FeslCertName subject;       /* 0x0C4 */
    char  from[32];             /* 0x184 the time it holds, as text */
    char  until[32];            /* 0x1A4 */
    int   serialSize;           /* 0x1C4 */
    unsigned char serial[32];   /* 0x1C8 */
    int   signKind;             /* 0x1E8 8 = MD5, 9 = SHA-1, with RSA */
    int   signSize;             /* 0x1EC */
    unsigned char sign[128];    /* 0x1F0 */
    int   keyKind;              /* 0x270 7 = RSA */
    char  unk274[0x40];
    int   keySize;              /* 0x2B4 */
    unsigned char key[256];     /* 0x2B8 */
    int   modulusSize;          /* 0x3B8 */
    unsigned char modulus[129];     /* 0x3BC with a leading 0 */
    int   exponentSize;         /* 0x440 */
    unsigned char exponent[129];    /* 0x444 */
} FeslCert;
ASSERT_SIZE(FeslCert, 0x4C8);

/* an authority that is believed */
typedef struct FeslAuthority {
    const char *country;        /* 0x00 0 = the end of the list */
    const char *state;          /* 0x04 */
    const char *city;           /* 0x08 */
    const char *company;        /* 0x0C */
    const char *unit;           /* 0x10 not compared */
    const char *common;         /* 0x14 */
    const unsigned char *modulus;   /* 0x18 */
    int   modulusSize;          /* 0x1C */
    unsigned char exponent[4];  /* 0x20 */
} FeslAuthority;
ASSERT_SIZE(FeslAuthority, 0x24);

typedef struct FeslSsl {        /* made by 0x3C1E50 */
    int   outDone;              /* 0x0000 the record that is sent: from here */
    int   outEnd;               /* 0x0004 to here, 0 = none */
    unsigned char out[0x4000];  /* 0x0008 */
    unsigned int outCount;           /* 0x4008 the number of the next record */
    int   inDone;               /* 0x400C the record that comes */
    int   inSize;               /* 0x4010 */
    int   inPlace;              /* 0x4014 what of it has been handed out */
    unsigned char in[0x4000];   /* 0x4018 */
    unsigned int inCount;            /* 0x8018 */
    unsigned char *inData;      /* 0x801C its text, 0 = none */
    unsigned char cipher[3];    /* 0x8020 the kind; the third byte is the length of the key in bits */
    int   masterSize;           /* 0x8024 */
    unsigned char master[128];  /* 0x8028 */
    int   readSize;             /* 0x80A8 0 = not yet in cipher */
    unsigned char readKey[128]; /* 0x80AC */
    int   writeSize;            /* 0x812C */
    unsigned char writeKey[128];    /* 0x8130 */
    int   blockSize;            /* 0x81B0 */
    int   challengeSize;        /* 0x81B4 */
    unsigned char challenge[24];    /* 0x81B8 */
    int   connectionSize;       /* 0x81D0 the name the server gives this connection */
    unsigned char connection[32];   /* 0x81D4 */
    FeslCert cert;              /* 0x81F4 */
    FeslRc4 read;               /* 0x86BC */
    FeslRc4 write;              /* 0x87BE */
} FeslSsl;
ASSERT_SIZE(FeslSsl, 0x88C0);

enum {
    SECURE_NONE, SECURE_LOOKUP, SECURE_CONNECT, SECURE_WAIT,
    SECURE_HELLO = 10, SECURE_CERT, SECURE_KEY, SECURE_VERIFY, SECURE_FINISH, SECURE_FINISHED, SECURE_OPEN,
    SECURE_PLAIN = 20,          /* open without SSL */
    SECURE_NO_ADDRESS = 0x1001, SECURE_NO_SERVER, SECURE_BAD_CERT
};

typedef struct FeslSecure {     /* made by 0x3C3070 */
    FeslNetSocket *socket;         /* 0x000 */
    FeslLookup *lookup;         /* 0x004 */
    char  name[256];            /* 0x008 */
    struct sockaddr address;    /* 0x108 */
    int   state;                /* 0x118 */
    int   closed;               /* 0x11C */
    FeslSsl *ssl;               /* 0x120 0 = a plain connection */
} FeslSecure;
ASSERT_SIZE(FeslSecure, 0x124);

FeslSecure *sub_3C3070(void);
void sub_3C30A0(FeslSecure *c);
FeslSecure *sub_3C30C0(FeslSecure *c, int ssl, struct sockaddr *address, int *size);    /* accepts, only without SSL */
int  sub_3C3150(FeslSecure *c, int ssl, const char *name, unsigned int address, int port);
void sub_3C32F0(FeslSecure *c);                                     /* goes on with it */
int  sub_3C39B0(FeslSecure *c, const char *data, int size);         /* sends; size less than 0: a text */
int  sub_3C3A30(FeslSecure *c, char *data, int size);               /* receives */
int  sub_3C3B40(FeslSecure *c, int what, void *data, int size);

/* the key the server's ticket brought, and the text to show him */
typedef struct FeslTicket {
    char key[32];               /* 0x00 */
    char text[52];              /* 0x20 */
} FeslTicket;
ASSERT_SIZE(FeslTicket, 0x54);

typedef struct FeslCrypt {
    int   on;                   /* 0x000 */
    int   used;                 /* 0x004 something has come in cipher */
    FeslRc4 read;               /* 0x008 */
    FeslRc4 write;              /* 0x10A */
} FeslCrypt;
ASSERT_SIZE(FeslCrypt, 0x20C);

int  sub_3C3B90(const FeslTicket *ticket, char *key, char *text);
int  sub_3C3BD0(FeslCrypt *crypt, const char *key);                 /* begins, without a key all packets are plain */
void sub_3C3C20(FeslCrypt *crypt, unsigned char *data, int size);
int  sub_3C3C50(FeslCrypt *crypt, const unsigned char *packet, int size);   /* the last 8 bytes against the rest; less than 0 = wrong */
int  sub_3C3CD0(FeslCrypt *crypt, int size);                        /* the length without them */
int  sub_3C3D00(FeslCrypt *crypt, int size);                        /* and with them */
int  sub_3C3D20(FeslCrypt *crypt, unsigned char *packet, int size); /* writes them */
void sub_3C3D80(FeslCrypt *crypt, unsigned char *packet, int size);

/* rsa.c */
typedef struct FeslRsa {
    unsigned char data[0x400];  /* 0x000 */
    int   modulusSize;          /* 0x400 */
    unsigned char modulus[129];     /* 0x404 */
    int   exponentSize;         /* 0x488 */
    unsigned char exponent[0x8C];   /* 0x48C */
} FeslRsa;
ASSERT_SIZE(FeslRsa, 0x518);

void sub_3C7360(FeslRsa *rsa, const unsigned char *modulus, int modulusSize, const unsigned char *exponent, int exponentSize);
void sub_3C73C0(FeslRsa *rsa, const unsigned char *data, int size); /* data to be put into cipher, filled up by chance */
void sub_3C7460(FeslRsa *rsa, const unsigned char *data, int size); /* data as it is */
void sub_3C7480(FeslRsa *rsa);
#endif
