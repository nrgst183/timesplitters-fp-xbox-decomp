/* flags: /GS */
/* finds out at which address another machine can be reached, and how we are seen from outside */
#include "fesl/gamebrowserdemangler.h"
#include "fesl/xboxsession.h"

#define SOURCE FESL_SOURCE("gamebrowser\\gamebrowserdemangler.cpp")

/* the system has begun to open the way to a machine, or cannot */
static void __cdecl sub_3BD560(void *arg, IN_ADDR *address, int error)
{
    Demangler *demangler = (Demangler *)arg;

    if (error) {
        FESL_ASSERT(false, 0x4A);
        demangler->listener->done(error, demangler->sub_3BD460(0)->request);
    } else {
        XNetConnect(*address);
        demangler->sub_3BD460(0)->address.ip = address->s_addr;
        demangler->connecting = true;
    }
}

/* nothing to do; the original has one empty function for this and three other places (0x3C4720) */
void Demangler::failed(int)
{
}

/* how others see us: nothing has to be asked */
int Demangler::sub_3BD390(const char *, const char *, int arg)
{
    listener->outside(0, 0, arg);
    return 0;
}

/* ECHO: how others see us */
void Demangler::sub_3BD3B0(FeslBuffer *message)
{
    if (message->sub_3ABEB0("TID", 0) == echoQuestion) {
        echoQuestion = 0;
        FeslAddress address;
        char text[32];
        message->sub_3AC030("ADDR", text, sizeof(text));
        address.sub_3A9D50(text, message->sub_3ABEB0("PORT", 0));
        listener->outside(0, &address, echoArg);
    }
}

DemanglerProbe *Demangler::sub_3BD460(int id)
{
    for (int i = 0; i < 8; i++)
        if (probes[i].id == id)
            return &probes[i];
    return 0;
}

Demangler::Demangler(GameBrowserImpl *browser_)
{
    browser = browser_;
    listener = 0;
    connecting = false;
    conn = browser_->hub->mSharedConn;
    conn->setReceiver(this, 1);
    unk1C[0] = 0;
    unk41[0] = 0;
    unk18 = 1;
    echoQuestion = 0;
    unkC4 = 0;
    unkCC = 0;
    mNumProbes = 0;
    browser_->hub->sub_3AACA0(this);
}

/* opens the way to a machine */
int Demangler::sub_3BD610(FeslAddressBase *addr, int, EntryRequestImpl *request)
{
    FESL_ASSERT(addr->GetType() == AddressXuid, 0x5B);
    sub_3BD460(0)->request = request;
    if (!sub_3BF9C0()->connect(addr, 0, sub_3BD560, this)) {
        FESL_ASSERT(false, 0x60);
        listener->done(-305, request);
    }
    return 0;
}

/* is it open */
void Demangler::idle(unsigned int now)
{
    if (connecting) {
        IN_ADDR address;

        address.s_addr = sub_3BD460(0)->address.ip;
        if (XNetGetConnectStatus(address) == XNET_CONNECT_STATUS_CONNECTED) {
            listener->done(0, sub_3BD460(0)->request);
            connecting = false;
        } else if (XNetGetConnectStatus(address) == XNET_CONNECT_STATUS_LOST) {
            listener->done(-305, sub_3BD460(0)->request);
            connecting = false;
        }
    }
}

Demangler::~Demangler()
{
    browser = 0;
    listener = 0;
    conn = 0;
}

/* PROB: a question, or the answer to one */
void Demangler::sub_3BD7C0(bool question, FeslAddress *to, int id)
{
    char values[32];
    FeslBuffer message(values, sizeof(values));

    message.address = *to;
    message.kind = 'PROB';
    message.flags = question ? 0xC0000000 : 0;
    message.sub_3ABE80("TID", id);
    message.sub_3ABE80("TYPE", 1);
    sub_3B6350(&message, "->D", conn);
}

/* PROB: the answer to ours */
void Demangler::sub_3BD870(FeslBuffer *message)
{
    DemanglerProbe *probe = sub_3BD460(message->sub_3ABEB0("TID", 0));

    if (probe) {
        listener->done(0, probe->request);
        probe->clear();
        mNumProbes--;
        FESL_ASSERT(mNumProbes >= 0, 0x173);
    }
}

void Demangler::receive(FeslPacket *packet)
{
    bool question = (packet->flags & 0x80000000) && (packet->flags & 0x40000000);

    sub_3B6170(packet, "<-D");
    FeslBuffer message;
    message.text = packet->data;
    message.size = packet->mSize;
    message.flags = packet->flags;
    message.kind = packet->kind;
    message.address = packet->address;
    switch (message.kind) {
    case 'ECHO':
        sub_3BD3B0(&message);
        break;
    case 'PROB':
        if (question)
            sub_3BD7C0(false, &message.address, message.sub_3ABEB0("TID", 0));
        else
            sub_3BD870(&message);
        break;
    }
}
