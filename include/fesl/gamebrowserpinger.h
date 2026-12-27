#ifndef FESL_GAMEBROWSERPINGER_H
#define FESL_GAMEBROWSERPINGER_H
/* gamebrowserpinger.cpp: how far away the games of the lists are */
#include "gamebrowser.h"
#include "servicehub.h"
extern "C" {
#include "ping.h"
}

/* which game was asked: goes with the question and comes back with the answer */
struct PingedGame {
    PingedGame() { lobby = 0; game = 0; }
    int lobby;
    int game;
};

/* 16 bytes; no function of the original makes one */
class PendingQueue : public FeslHeap {
public:
    int unk00[4];
};

/* table 0x4B6374 */
class Pinger : public FeslIdler, public FeslHeap {
public:
    Pinger(GameBrowserImpl *browser);                               /* 0x3BFBE0 */
    virtual void idle(unsigned int now);                            /* 0x3BFD10 */
    virtual ~Pinger();                                              /* 0x3BFAD0 */
    void sub_3BFC20();                                              /* begins */
    void sub_3BFB40();                                              /* ends */
    void sub_3BFB90(int count);                                     /* so many questions are on their way now */
    void sub_3BFC40(FeslAddressBase *address, const EngineId &lobby, const EngineId &game);    /* asks a game */
    GameBrowserImpl *browser;                                       /* 0x04 */
    FeslPings *mProtoPingRef;                                         /* 0x08 */
    PendingQueue *mPendingQueue;                                    /* 0x0C */
    int   mNumPendingRequests;                                      /* 0x10 */
};
ASSERT_SIZE(Pinger, 0x14);
#endif
