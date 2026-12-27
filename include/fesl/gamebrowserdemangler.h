#ifndef FESL_GAMEBROWSERDEMANGLER_H
#define FESL_GAMEBROWSERDEMANGLER_H
/* gamebrowserdemangler.cpp: finds out at which address another machine can be reached, and how we are seen from outside */
#include "gamebrowser.h"
#include "servicehub.h"

/* an address that is tried */
struct DemanglerProbe {
    DemanglerProbe() { clear(); }
    void clear() { id = 0; unk04 = 0; request = 0; unk20 = 0; unk08 = false; }
    int   id;                                                       /* 0x00 TID, 0 = free */
    int   unk04;
    bool  unk08;
    EntryRequestImpl *request;                                      /* 0x0C whom it is for */
    FeslAddress address;                                            /* 0x10 */
    int   unk20;
};
ASSERT_SIZE(DemanglerProbe, 0x24);

/* tables 0x4B5F10, 0x4B5F0C at 4 */
class Demangler : public PacketReceiver, public FeslIdler, public FeslHeap {
public:
    Demangler(GameBrowserImpl *browser);                            /* 0x3BD4A0 */
    virtual void connected();                                       /* 0x0389B0, folded: does nothing, as the next two */
    virtual void broken();
    virtual void failed(int error);                                 /* 0x3C4720 */
    virtual void receive(FeslPacket *packet);                       /* 0x3BD900 */
    virtual ~Demangler();                                           /* 0x3BD760 with the delete */
    virtual void idle(unsigned int now);                            /* 0x3BD6B0 */
    void setListener(DemanglerListener *who) { listener = who; }    /* only inlined */
    int  sub_3BD390(const char *ugid, const char *secret, int arg);                             /* how others see us: nothing has to be asked */
    void sub_3BD3B0(FeslBuffer *message);                           /* ECHO: how others see us */
    DemanglerProbe *sub_3BD460(int id);                             /* the probe with this number; 0 for a free one */
    int  sub_3BD610(FeslAddressBase *address, int, EntryRequestImpl *request);  /* opens the way to a machine */
    void sub_3BD7C0(bool question, FeslAddress *to, int id);        /* PROB */
    void sub_3BD870(FeslBuffer *message);                           /* PROB: the answer to ours */
    GameBrowserImpl *browser;                                       /* 0x008 */
    DemanglerListener *listener;                                    /* 0x00C */
    SharedConn *conn;                                               /* 0x010 */
    bool  connecting;                                               /* 0x014 the secured way to a machine is being opened */
    int   unk18;
    char  unk1C[37];
    char  unk41[131];
    int   unkC4;
    int   echoQuestion;                                             /* 0x0C8 0 = none */
    int   unkCC;
    int   echoArg;                                                  /* 0x0D0 for the listener */
    DemanglerProbe probes[8];                                       /* 0x0D4 */
    int   mNumProbes;                                               /* 0x1F4 */
};
ASSERT_SIZE(Demangler, 0x1F8);
ASSERT_OFFSET(Demangler, unkC4, 0xC4);
#endif
