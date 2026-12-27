#ifndef FESL_SERVICEHUB_H
#define FESL_SERVICEHUB_H
/* servicehub.cpp: the library itself, which makes each service when it is asked for first */
#include "transactor.h"
#include "conn.h"
#include "matches.h"

/* one UDP socket for several receivers, table 0x4B320C; the class behind it is AriesUdp */
class SharedConn : public PacketConn {
public:
    virtual ~SharedConn() {}
    virtual void setReceiver(PacketReceiver *who, int place) = 0;   /* 0x10 */
    virtual void setSocket(FeslSocket *newSocket) = 0;              /* 0x14 */
    virtual FeslListener *listener() = 0;                           /* 0x18 who gets the packets of that socket */
    using PacketConn::setReceiver;
};

SharedConn *sub_3AA250();                                           /* a new one: ariesudp.cpp */

/* what mDemangler points to: never made in this program, only that its destructor stands first is seen (0x3AA8D0). Not the Demangler of the game browser, whose table begins with connected */
class HubDemangler {
public:
    virtual ~HubDemangler();
};

/* table 0x4B3574. mRecordService and unk358 are never made either: that they are services is a guess */
class ServiceHubImpl : public FeslCore, public FeslHeap {
public:
    ServiceHubImpl(const char *newClient, const char *newKey, char *newLocale, const char *newVersion, int newFlags, int new303);   /* 0x3AB5A0 */
    virtual ~ServiceHubImpl();                                      /* 0x3AAE80 */
    void sub_3AA8D0();                                              /* ends everything */
    static ServiceHubImpl *gInstance;                               /* 0x771C58, hubsingle.cpp */
    void sub_3AA7B0(int port, unsigned int address);                /* the server of the services is found, or is not (address 0) */
    void sub_3AA850(int *status);                                   /* ends all three connections */
    void sub_3AAB20(int error);                                     /* the same with an error of its own */
    void sub_3AAB40(int port, unsigned int address);                /* as sub_3AA7B0 for the messenger */
    void sub_3AABA0(int port, unsigned int address);                /* and for the theater */
    void sub_3AAC00(const char *text);                              /* sets unk283 */
    void sub_3AAC40(FeslSocket *socket);                            /* the socket that several receivers share */
    TransactorImpl *sub_3AA780();                                   /* of the services */
    TransactorImpl *sub_3AA790();                                   /* of the messenger */
    TransactorImpl *sub_3AA7A0();                                   /* of the theater */
    unsigned int sub_3AA630();                                      /* seconds without a packet after which a connection counts as lost, 0 = never */
    void sub_3AACA0(FeslIdler *who);                                /* wants work at every idle */
    void sub_3AACE0(FeslIdler *who);                                /* no more */
    void sub_3AAD30();                                              /* one step of work for everybody */
    const char *sub_3AADF0();                                       /* client */
    const char *sub_3AAE00();                                       /* unk303 */
    const char *sub_3AAE10();                                       /* platform, XBOX when none is set */
    const char *sub_3AAE30();                                       /* clientKey */
    const char *sub_3AAE40();                                       /* locale */
    const char *sub_3AAE50();                                       /* version */
    void sub_3AB130();                                              /* makes the connection of the services */
    void sub_3AB1E0();                                              /* makes the messenger when it is not there */
    void sub_3AB2D0();                                              /* makes the theater when it is not there */
    class TheaterService *sub_3AB380();                             /* the theater */
    void sub_3AB3C0(int port);                                      /* connects the services */
    void sub_3AB4B0();                                              /* connects the messenger */
    void sub_3AB540();                                              /* connects the theater */
    void needSharedConn()                                           /* only inlined */
    {
        if (!mSharedConn)
            mSharedConn = sub_3AA250();
    }
    int   flags;                                                    /* 0x008 */
    class Naming *mFeslNaming;                                      /* 0x00C */
    FeslIdler *idlers[8];                                           /* 0x010 */
    char  client[32];                                               /* 0x030 */
    char  clientKey[32];                                            /* 0x050 */
    char  locale[16];                                               /* 0x070 */
    char  version[16];                                              /* 0x080 */
    char  unk90[16];                                                /* 0x090 */
    char  unkA0[65];                                                /* 0x0A0 */
    char  unkE1[256];                                               /* 0x0E1 */
    char  platform[32];                                             /* 0x1E1 */
    char  unk201[65];                                               /* 0x201 */
    char  unk242[65];                                               /* 0x242 */
    char  unk283[96];                                               /* 0x283 */
    char  unk2E3[32];                                               /* 0x2E3 */
    char  unk303[33];                                               /* 0x303 */
    int   unk324;                                                   /* 0x324 the three ports (guess) */
    int   unk328;
    int   unk32C;
    unsigned int lastIdle;                                          /* 0x330 */
    int   unk334;                                                   /* 0x334 seconds without a sign of life */
    bool  unk338;                                                   /* 0x338 */
    FeslAccounts *mAccountService;                                  /* 0x33C */
    FeslStats    *mRankingService;                                  /* 0x340 */
    FeslService  *mRecordService;                                   /* 0x344 */
    FeslClans    *mClubService;                                     /* 0x348 */
    class ConnectService *mConnectService;                          /* 0x34C */
    FeslFeedback *feedbackService;                                  /* 0x350 */
    FeslBlobs    *blobService;                                      /* 0x354 */
    FeslService  *unk358;                                           /* 0x358 */
    FeslPages    *chunkService;                                     /* 0x35C */
    class FeslConn *mFeslConn;                                      /* 0x360 */
    TransactorImpl *mFeslConnTransactor;                            /* 0x364 */
    FeslAddress   feslAddress;                                      /* 0x368 */
    FeslConn     *mMessengerConn;                                   /* 0x378 */
    TransactorImpl *mMessengerConnTransactor;                       /* 0x37C */
    FeslAddress   messengerAddress;                                 /* 0x380 */
    FeslFriends  *mMessengerService;                                /* 0x390 */
    class MessengerConn *messenger;                                 /* 0x394 */
    FeslConn     *mTheaterConn;                                     /* 0x398 */
    TransactorImpl *mTheaterConnTransactor;                         /* 0x39C */
    FeslAddress   theaterAddress;                                   /* 0x3A0 */
    class TheaterService *mTheaterService;                          /* 0x3B0 */
    class SharedConn *mSharedConn;                                  /* 0x3B4 */
    NetEngine    *mGameBrowser;                                     /* 0x3B8 */
    HubDemangler *mDemangler;                                        /* 0x3BC */
    bool  unk3C0;                                                   /* 0x3C0 */
};
ASSERT_SIZE(ServiceHubImpl, 0x3C4);
ASSERT_OFFSET(ServiceHubImpl, unk324, 0x324);
ASSERT_OFFSET(ServiceHubImpl, mFeslConn, 0x360);
ASSERT_OFFSET(ServiceHubImpl, mGameBrowser, 0x3B8);
/* the services are made by these, each in its own file; the game browser by sub_3B4EF0 (gamebrowser.h) */
extern "C" {
FeslBlobs    *sub_3AD860(ServiceHubImpl *hub);
FeslStats    *sub_3AE410(ServiceHubImpl *hub);
FeslAccounts *sub_3AFB50(ServiceHubImpl *hub);
FeslClans    *sub_3B06A0(ServiceHubImpl *hub);
FeslPages    *sub_3B0BA0(ServiceHubImpl *hub);
FeslFeedback *sub_3B1050(ServiceHubImpl *hub);
}
#endif
