#ifndef FESL_CONNECTSERVICE_H
#define FESL_CONNECTSERVICE_H
/* connectservice.cpp: the greeting to the server and what it asks of us without being asked, "fsys" */
#include "service.h"
#include "servicehub.h"

/* table 0x4B498C */
class ConnectService : public FeslService {
public:
    virtual ~ConnectService() {}                                    /* 0x3B1450 */
    virtual void v0C() = 0;                                         /* 0x0C starts: from now on it hears the connection and the server */
    virtual void hello(FeslBuffer *question, const char *client, const char *sku, const char *locale, const char *version, const char *sdkVersion, const char *platform,
        const char *clientType) = 0;                                /* 0x10 Hello */
    virtual void suicide(FeslBuffer *question) = 0;                 /* 0x14 Suicide: the text of the original, what it does is not known */
};

/* tables 0x4B4A70, 0x4B544C at 4, 0x4B4A6C at 0x0C, 0x4B4A68 at 0x10 */
class ConnectServiceImpl : public ConnectService, public HubUser, public FeslStateListener, public FeslIdler, public FeslHeap {
public:
    ConnectServiceImpl(ServiceHubImpl *newHub);                     /* 0x3B1480 */
    virtual ~ConnectServiceImpl() { hub->sub_3AACE0(this); }        /* 0x3B1760 */
    int  state() { TransactorImpl *transactor = (TransactorImpl *)sender(); return transactor->states->get(); }
    void setState(int newState) { TransactorImpl *transactor = (TransactorImpl *)sender(); transactor->states->set(newState, 0); }
    virtual FeslSender *sender();                                   /* 0x3B1670, folded with those of the other services */
    virtual const ServiceTag *tag(FeslBuffer *message);             /* 0x3B1680 */
    virtual void v0C();                                             /* 0x3B1B20 */
    virtual void hello(FeslBuffer *question, const char *client, const char *sku, const char *locale, const char *version, const char *sdkVersion, const char *platform,
        const char *clientType);                                    /* 0x3B1540 */
    virtual void suicide(FeslBuffer *question);                     /* 0x3B1640 */
    virtual void ping(FeslBuffer *question);                        /* 0x18 0x3B1610 Ping, not in the table of ConnectService */
    virtual void v00(int state, int arg, int *status);              /* 0x3B17A0 */
    virtual void idle(unsigned int now);                            /* 0x3B14D0 */
    void sub_3B1900(OnlineResult *answer);                          /* to Hello */
    void sub_3B19E0(const char *rules);                             /* which addresses are reached by another one */
    void sub_3B1B90(OnlineMessage *question);                       /* Ping */
    void sub_3B1C00(OnlineMessage *message);                        /* Goodbye */
    void sub_3B1360(OnlineMessage *question);                       /* MemCheck */
    struct Remapping { unsigned int net, mask; int host; } remappings[8];       /* 0x14 */
    bool  greeted;                                                  /* 0x74 */
    bool  checked;                                                  /* 0x75 */
};
ASSERT_SIZE(ConnectServiceImpl, 0x78);
extern "C" ConnectService *sub_3B1C60(ServiceHubImpl *hub);         /* a new one */
#endif
