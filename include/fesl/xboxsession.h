#ifndef FESL_XBOXSESSION_H
#define FESL_XBOXSESSION_H
/* xboxsession.cpp: the key and address of the game on a secured net */
#include "base.h"

/* the way to a machine is open, or not */
typedef void XboxSessionCall(void *arg, IN_ADDR *address, int error);

/* what makes a game reachable */
struct XboxSessionInfo {
    char   unk00[24];           /* 0x00 */
    XNADDR address;             /* 0x18 of the host */
    XNKID  id;                  /* 0x3C */
    XNKEY  key;                 /* 0x44 */
};
ASSERT_SIZE(XboxSessionInfo, 0x54);

/* table 0x4B6214: a destructor and five places without a body */
class XboxSessionBase {
public:
    virtual ~XboxSessionBase() {}                                   /* 0x3BF9D0 */
    virtual bool connect(FeslAddressBase *address, int user, XboxSessionCall *call, void *arg) = 0;    /* 0x04 */
    virtual int  disconnect() = 0;                                  /* 0x08 */
    virtual IN_ADDR *address() = 0;                                 /* 0x0C */
    virtual XboxSessionInfo *info() = 0;                            /* 0x10 */
    virtual void set(const XboxSessionInfo *what) = 0;              /* 0x14 */
};

/* tables 0x4B62AC, 0x4B62A8 at 4; the one object is at 0x54D720 */
class XboxSession : public XboxSessionBase, public FeslIdler {
public:
    virtual bool connect(FeslAddressBase *address, int user, XboxSessionCall *call, void *arg);        /* 0x3BF7C0 */
    virtual int  disconnect();                                      /* 0x3BF970 */
    virtual IN_ADDR *address();                                     /* 0x3BF780 */
    virtual XboxSessionInfo *info();                                /* 0x3BF790 */
    virtual void set(const XboxSessionInfo *what);                  /* 0x3BF7A0 */
    virtual void idle(unsigned int now);                            /* 0x3BF8A0 */
    IN_ADDR hostAddress;                                            /* 0x08 0 = none */
    bool  asking;                                                   /* 0x0C */
    void *task;                                                     /* 0x10 of the question for the session of a user */
    XboxSessionInfo session;                                        /* 0x14 */
    XboxSessionCall *call;                                          /* 0x68 */
    void *arg;                                                      /* 0x6C */
};
ASSERT_SIZE(XboxSession, 0x70);
XboxSession *sub_3BF9C0();
#endif
