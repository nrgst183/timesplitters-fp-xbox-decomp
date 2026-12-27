#ifndef FESL_CONN_H
#define FESL_CONN_H
/* connection.cpp: the connection of the library to a server of its own, over one FeslStream (secure or not) */
#include "base.h"

/* table 0x4B478C; made by sub_3B0970, table 0x4B31D4 is that of its base PacketConn alone */
class FeslConn : public PacketConn, public FeslHeap {
public:
    virtual ~FeslConn();                                            /* 0x3B0930 */
    virtual void setReceiver(PacketReceiver *who);                  /* 0x3B06E0, folded with others of the library and the game */
    virtual int  idle(unsigned int now);                            /* 0x3B07D0 */
    virtual int  send(FeslPacket *packet);                          /* 0x3B0790 */
    virtual int  sub_3B06F0(FeslAddress *where, bool secure);        /* 0x10 begins to connect */
    virtual void sub_3B0750();                                      /* 0x14 ends it, whoever wants to know is told */
    virtual void sub_3B0780(bool watch);                             /* 0x18 whether silence of the other side counts too */
    FeslConn();                                                     /* used only inside sub_3B0970 */
    static FeslConn *sub_3B0970();                                   /* the only way this library makes one */

    PacketReceiver *who;                                             /* 0x04 */
    struct FeslStream *stream;                                          /* 0x08 */
    unsigned int    waitStart;                                       /* 0x0C since when nothing came after connecting; 0 = nothing waited for */
    unsigned int    lastReceived;                                    /* 0x10 */
    bool            connected;                                       /* 0x14 */
    bool            watch;                                           /* 0x15 whether lastReceived counts, see sub_3B0780 */
};
ASSERT_SIZE(FeslConn, 0x18);
#endif
