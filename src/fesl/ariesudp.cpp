/* flags: /GS */
/* one UDP socket for several receivers */
#include "fesl/ariesudp.h"
#include "fesl/netbytes.h"
#define SOURCE FESL_SOURCE("ariesudp.cpp")

#define MAX_UDP_PACKET_LEN 512
#define HEAD 12                 /* kind, flags, size: four bytes each, the highest first */

FeslSocket::~FeslSocket()
{
}

void AriesUdp::setReceiver(PacketReceiver *who, int place)
{
    if (place >= 0 && place < 2)
        receivers[place] = who;
    else
        FESL_ASSERT(false, 76);
}

void AriesUdp::setReceiver(PacketReceiver *who)
{
    setReceiver(who, 0);
}

/* NONMATCHING: 368 of 372 bytes, from 0x3A9FF8 on: this, the ip and the socket in ecx, edx, esi there, in edx, esi, ecx here; everything before is the same */
/* a packet without an address is for ourselves */
int AriesUdp::send(FeslPacket *packet)
{
    unsigned char data[MAX_UDP_PACKET_LEN];
    unsigned int size = packet->mSize + HEAD;
    unsigned int pos = HEAD;

    if (size >= MAX_UDP_PACKET_LEN)
        return -1;
    NET_PUT(data, packet->kind);
    NET_PUT(data + 4, packet->flags);
    NET_PUT(data + 8, size);
    memcpy(data + pos, packet->data, packet->mSize);
    pos += packet->mSize;
    FESL_ASSERT(pos < MAX_UDP_PACKET_LEN, 121);
    if (!packet->address.ip) {
        take(&packet->address, (char *)data, pos);
        return 0;
    }
    if (!socket) {
        sub_3AA340()->v04("Error: no shared socket registered.");
        return -1;
    }
    if (packet->plain)
        plainIp = packet->address.ip;
    socket->sendTo(&packet->address, (char *)data, pos, packet->plain);
    return 0;
}

FeslListener *AriesUdp::listener()
{
    return this;
}

/* NONMATCHING: 300 bytes for 269: the constructor of FeslPacket is called there (0x3AA1D0) and inlined here, the registers follow from it */
/* a packet from the socket goes to the receiver it names */
bool AriesUdp::take(FeslAddress *from, char *data, int length)
{
    FeslPacket fap;

    fap.address = *from;
    unsigned char *head = (unsigned char *)data;
    fap.kind = NET_GET(head);
    fap.flags = NET_GET(head + 4);
    fap.mSize = NET_GET(head + 8);
    fap.data = data + HEAD;
    FESL_ASSERT(length >= (int)fap.mSize, 176);
    fap.mSize -= HEAD;
    FeslBuffer message;
    message.text = fap.data;
    int place = message.sub_3ABEB0("TYPE", 0);
    if (place >= 0 && place < 2) {
        PacketReceiver *who = receivers[place];
        if (who)
            who->receive(&fap);
    }
    return true;
}

SharedConn *sub_3AA250()
{
    return new AriesUdp;
}
