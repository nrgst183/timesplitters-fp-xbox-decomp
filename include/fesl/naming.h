#ifndef FESL_NAMING_H
#define FESL_NAMING_H
/* naming.cpp: the addresses of names, up to four searches at a time */
#include "servicehub.h"
#include "lookup.h"

typedef void (*NamingCallback)(int arg, int port, unsigned int address);    /* address 0 = not found (guess) */

/* table 0x4B5268 */
class Naming {
public:
    virtual ~Naming() {}                                            /* 0x3B7730 */
    virtual int  resolve(const char *name, int port, NamingCallback callback, int arg) = 0;     /* 0x04 0, or -1 when there is no place */
    virtual int  resolveService(const char *service, const char *locale, const char *part, int port, NamingCallback callback, int arg) = 0;    /* 0x08 SERVICE.fesl.PART.ea.com */
    virtual int  resolve90(const char *service, const char *locale, NamingCallback callback, int arg) = 0;     /* 0x0C the name and port at 0x90, whatever is given */
    virtual int  resolve50(const char *service, const char *locale, NamingCallback callback, int arg) = 0;          /* 0x10 those at 0x50 (the game browser) */
    virtual void set50(const char *name, int port) = 0;           /* 0x14 */
    virtual void set90(const char *name, int port) = 0;      /* 0x18 */
    virtual const char *name90() = 0;                            /* 0x1C */
    virtual int  port90() = 0;                               /* 0x20 */
};

/* tables 0x4B5290, 0x4B528C at 4 */
class NamingImpl : public Naming, public FeslIdler, public FeslHeap {
public:
    NamingImpl(ServiceHubImpl *newHub);                             /* 0x3B73C0 */
    virtual int  resolve(const char *name, int port, NamingCallback callback, int arg);     /* 0x3B7440 */
    virtual int  resolveService(const char *service, const char *locale, const char *part, int port, NamingCallback callback, int arg);    /* 0x3B7560 */
    virtual int  resolve90(const char *service, const char *locale, NamingCallback callback, int arg);     /* 0x3B7670 */
    virtual int  resolve50(const char *service, const char *locale, NamingCallback callback, int arg);          /* 0x3B7690 */
    virtual void set50(const char *name, int port);               /* 0x3B76B0 */
    virtual void set90(const char *name, int port);          /* 0x3B76E0 */
    virtual const char *name90();                                /* 0x3B7710 */
    virtual int  port90();                                   /* 0x3B7720 */
    virtual void idle(unsigned int now);                            /* 0x3B74E0 */
    struct Lookup {
        Lookup() { clear(); }
        void clear() { callback = 0; arg = 0; port = 0; lookup = 0; }
        NamingCallback callback;
        int   arg, port;
        FeslLookup *lookup;
    };
    int freeLookup();                                               /* only inlined */
    Lookup lookups[4];                                              /* 0x08 */
    int   numLookups;                                               /* 0x48 */
    ServiceHubImpl *hub;                                            /* 0x4C */
    char  name50[64];                                               /* 0x50 */
    char  name90Text[64];                                           /* 0x90 */
    int   portD0;                                                /* 0xD0 */
    int   portD4;                                           /* 0xD4 */
};
ASSERT_SIZE(NamingImpl, 0xD8);

Naming *sub_3B7750(ServiceHubImpl *hub);                            /* a new one */
#endif
