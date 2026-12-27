/* flags: /GS */
/* a connection of the library to one of its own servers (hub, messenger, theater) */
#include "fesl/conn.h"
#include "fesl/hubsingle.h"
#include "fesl/stream.h"

PacketConn::~PacketConn()
{
}

void FeslConn::setReceiver(PacketReceiver *who)
{
    this->who = who;
}

/* NONMATCHING: 364 bytes for 348: the constructor of FeslPacket (0x3AA1D0) is called there and inlined here, as in
   ariesudp.cpp; the registers follow from it, 0 in ebx among them */
int FeslConn::idle(unsigned int now)
{
    if (!stream)
        return -202;
    sub_3BAB20(stream);
    char *text;
    FeslPacket packet;
    int size = sub_3BB160(stream, &packet.kind, (int *)&packet.flags, &text);
    if (size >= 0) {
        waitStart = 0;
        if (packet.kind == -1) {
            if (packet.flags == -1) {
                if (!connected) {
                    connected = true;
                    who->connected();
                }
            } else if (packet.flags == 0xFEFEFEFE) {
                if (connected) {
                    who->broken();
                    connected = false;
                }
            }
        } else if (connected) {
            packet.data = text;
            packet.mSize = size;
            who->receive(&packet);
        }
        sub_3BB220(stream, &packet.kind, (int *)&packet.flags, 0, 0);
        lastReceived = now;
    }
    if (waitStart && now - waitStart > 16000) {
        who->failed(-201);
        sub_3B0750();
    }
    if (connected && watch) {
        if (HubSingle::Instance()->sub_3AA630() > 0
            && now - lastReceived > HubSingle::Instance()->sub_3AA630() * 1000) {
            who->failed(-206);
            sub_3B0750();
        }
    }
    return 0;
}

int FeslConn::send(FeslPacket *packet)
{
    if (!connected)
        return -205;
    return sub_3BB040(stream, packet->kind, packet->flags, packet->data, packet->mSize);
}

/* begins a connection to where */
int FeslConn::sub_3B06F0(FeslAddress *where, bool secure)
{
    int result;

    if (!stream)
        return -202;
    waitStart = sub_3ABD20()->now();
    result = sub_3BB290(stream, "fesl.ea.com", where->GetIp(), where->GetPort());
    if (secure)
        sub_3BAB00(stream, 1);
    return result;
}

/* ends it: nobody waits for anything any more, and who wants to know is told */
void FeslConn::sub_3B0750()
{
    waitStart = 0;
    lastReceived = 0;
    if (connected) {
        connected = false;
        who->broken();
    }
    sub_3BAAC0(stream);
}

/* whether silence of the other side is noticed while connected: from then on every tick of it counts */
void FeslConn::sub_3B0780(bool watch)
{
    this->watch = watch;
}

FeslConn::~FeslConn()
{
    sub_3BAA80(stream);
    stream = 0;
    who = 0;
}

FeslConn::FeslConn() : stream(sub_3BAA30(4096))
{
    who = 0;
    waitStart = 0;
    lastReceived = 0;
    connected = false;
    watch = false;
}

/* a connection of its own, 0 when there is no memory for it */
FeslConn *FeslConn::sub_3B0970()
{
    return new FeslConn;
}
