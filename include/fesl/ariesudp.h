#ifndef FESL_ARIESUDP_H
#define FESL_ARIESUDP_H
/* ariesudp.cpp: one UDP socket for two receivers. A packet has 12 bytes of head (kind, flags, size of all), then the text; its value TYPE says for which of the two it is */
#include "servicehub.h"

/* tables 0x4B320C, 0x4B3200 at 4 */
class AriesUdp : public SharedConn, public FeslListener, public FeslHeap {
public:
    AriesUdp() { clear(); }                                         /* inlined in 0x3AA250 */
    virtual ~AriesUdp() { clear(); }                                /* 0x3AA220 */
    virtual void setReceiver(PacketReceiver *who);                  /* 0x3A9F10 */
    virtual int  idle(unsigned int now);                            /* 0x3B60B0, folded: 0 */
    virtual int  send(FeslPacket *packet);                          /* 0x3A9F20 */
    virtual void setReceiver(PacketReceiver *who, int place);       /* 0x3A9ED0 */
    virtual void setSocket(FeslSocket *newSocket);                  /* 0x3ACAC0, folded */
    virtual FeslListener *listener();                               /* 0x3AA0A0 */
    virtual bool wants(FeslAddress *from, char *data, int length);  /* 0x3B6090, folded: false */
    virtual bool take(FeslAddress *from, char *data, int length);   /* 0x3AA0C0 */
    void clear()                                                    /* only inlined */
    {
        receivers[0] = 0;
        receivers[1] = 0;
        socket = 0;
        plainIp = 0;
    }
    PacketReceiver *receivers[2];                                   /* 0x08 the network emulator, the demangler */
    FeslSocket *socket;                                             /* 0x10 */
    unsigned long plainIp;                                          /* 0x14 where the last plain packet went (never read here) */
};
ASSERT_SIZE(AriesUdp, 0x18);

SharedConn *sub_3AA250();                                           /* a new one */
#endif
