/* flags: /GS */
/* the greeting to the server and what the server asks of us */
#include <stdio.h>
#include "fesl/connectservice.h"
#include "fesl/naming.h"
#include "fesl/md5.h"
#include "fesl/tagfield.h"
#include "fesl/platform.h"
#define SOURCE FESL_SOURCE("connectservice.cpp")

/* why the library closes */
#define CLOSED_BY_SERVER (-204)
#define CLOSED_NO_NET (-205)
#define CLOSED_REASON_4 (-207)

static const char *service = "fsys";
static const char *sdkVersion = "1.4.3";

static ServiceTag helloTag(service, "Hello");
static ServiceTag pingTag(service, "Ping");
static ServiceTag goodbyeTag(service, "Goodbye");
static ServiceTag suicideTag(service, "Suicide");
static ServiceTag memCheckTag(service, "MemCheck");

static ServiceTag *tags[] = { &helloTag, &pingTag, &goodbyeTag, &suicideTag, &memCheckTag, 0 };

/* between which addresses the server may have the memory looked at */
static unsigned int memoryBegin = 0;
static unsigned int memoryEnd = 0x2000000;

static void sub_3B18F0(OnlineResult *answer, int arg);
static void sub_3B1B80(OnlineMessage *message, int arg);
static void sub_3B1BF0(OnlineMessage *message, int arg);
static void sub_3B1C50(OnlineMessage *message, int arg);

/* what the server answers to Hello */
struct HelloAnswer {
    HelloAnswer(OnlineResult *answer);
    OnlineResult *message;                                          /* 0x000 */
    char theaterIp[64];                                             /* 0x004 */
    char messengerIp[64];                                           /* 0x044 */
    char addressRemapping[1024];                                    /* 0x084 */
    int  theaterPort;                                               /* 0x484 */
    int  messengerPort;                                             /* 0x488 */
    int  activityTimeoutSecs;                                       /* 0x48C */
};

HelloAnswer::HelloAnswer(OnlineResult *answer)
{
    message = answer;
    theaterPort = message->sub_3ABEB0("theaterPort", 0);
    messengerPort = message->sub_3ABEB0("messengerPort", 0);
    message->sub_3AC030("theaterIp", theaterIp, sizeof(theaterIp));
    message->sub_3AC030("messengerIp", messengerIp, sizeof(messengerIp));
    message->sub_3AC030("addressRemapping", addressRemapping, sizeof(addressRemapping));
    activityTimeoutSecs = message->sub_3ABEB0("activityTimeoutSecs", 200);
}

struct MemoryPiece { unsigned int address, size; };

/* the MD5 of several pieces of memory as text; pieces outside of the limits are left out, an empty one ends the list */
static void sub_3B1110(MemoryPiece *pieces, int count, char *out, int size)
{
    FeslMd5 md5;

    if (count > 0) {
        sub_3BC270(&md5);
        for (int i = 0; i < count; i++) {
            unsigned int begin = pieces[i].address;
            unsigned int end = pieces[i].size + begin;

            if (!begin || !end)
                break;
            if (begin >= memoryBegin && end < memoryEnd && begin < end)
                sub_3BC2A0(&md5, (void *)begin, end - begin);
        }
        sub_3BC300(&md5, (unsigned char *)out, size);
    } else {
        *out = 0;
    }
}

/* the server's question for our memory and what we answer. The original does not look whether the server names more than 32 pieces */
struct MemoryCheck {
    MemoryCheck(OnlineMessage *question);
    OnlineMessage *message;                                         /* 0x000 */
    char result[512];                                               /* 0x004 */
    int  salt;                                                      /* 0x204 */
};

MemoryCheck::MemoryCheck(OnlineMessage *question)
{
    message = question;
    result[0] = 0;
    salt = message->sub_3ABEB0("salt", 0);
    int type = message->sub_3ABEB0("type", 0);
    int count = message->sub_3ABEB0("memcheck.[]", 0);

    if (count > 0) {
        MemoryPiece pieces[32];

        for (int i = 0; i < count; i++) {
            char addressName[32], sizeName[32], address[32];

            sprintf(addressName, "memcheck.%d.addr", i);
            sprintf(sizeName, "memcheck.%d.len", i);
            if (message->sub_3AC030(addressName, address, sizeof(address)))
                sscanf(address, "0x%x", &pieces[i].address);
            else
                pieces[i].address = 0;
            pieces[i].size = message->sub_3ABEB0(sizeName, 0);
        }
        if (type == 0)
            sub_3B1110(pieces, count, result, 33);

        char first[16];
        unsigned int value = 0;

        memset(first, 0, sizeof(first));
        strncpy(first, result, 8);
        sscanf(first, "%x", &value);
        value ^= salt;
        sprintf(first, "%08x", value);
        strncpy(result, first, 8);
    }
}

/* every question begins with its name */
static inline void begin(FeslBuffer *question, const char *name)
{
    question->sub_3AC070();
    question->kind = 'fsys';
    question->sub_3ABFC0("TXN", name);
}

void ConnectServiceImpl::sub_3B1360(OnlineMessage *question)
{
    if (!question->sub_3ABE60()) {
        MemoryCheck check(question);
        char text[256];
        FeslBuffer answer(text, sizeof(text));

        begin(&answer, "MemCheck");
        answer.sub_3ABFC0("result", check.result);
        answer.state = 3;
        sender()->reply(&answer);
        if (greeted && !checked)
            setState(4);
        checked = true;
    }
}

ConnectServiceImpl::ConnectServiceImpl(ServiceHubImpl *newHub) : HubUser(newHub)
{
    newHub->sub_3AACA0(this);
    checked = false;
    greeted = false;
}

/* closes the library when the net is lost or somebody else has signed in with our account */
void ConnectServiceImpl::idle(unsigned int now)
{
    if (state()) {
        int net = sub_3B59D0('conn', 0, 0);

        if (net == '-lst')
            getHub()->sub_3AAB20(CLOSED_NO_NET);
        else if (net == '-dup')
            getHub()->sub_3AAB20(CLOSED_BY_SERVER);
    }
}

void ConnectServiceImpl::hello(FeslBuffer *question, const char *client, const char *sku, const char *locale, const char *version, const char *sdkVersion, const char *platform,
    const char *clientType)
{
    begin(question, helloTag.text);
    question->sub_3ABFC0("clientString", client);
    question->sub_3ABFC0("sku", sku);
    question->sub_3ABFC0("locale", locale);
    question->sub_3ABFC0("clientPlatform", platform);
    question->sub_3ABFC0("clientVersion", version);
    question->sub_3ABFC0("SDKVersion", sdkVersion);
    question->sub_3ABFC0("protocolVersion", "2.0");
    question->sub_3ABE80("fragmentSize", 2048);
    question->state = 3;
    if (clientType)
        question->sub_3ABFC0("clientType", clientType);
}

void ConnectServiceImpl::ping(FeslBuffer *question)
{
    begin(question, pingTag.text);
}

void ConnectServiceImpl::suicide(FeslBuffer *question)
{
    begin(question, suicideTag.text);
}

const ServiceTag *ConnectServiceImpl::tag(FeslBuffer *message)
{
    char name[32];

    if (!message->sub_3AC030("TXN", name, sizeof(name)))
        return 0;
    for (ServiceTag **t = tags; *t; t++) {
        if (strcmp((*t)->text, name) == 0)
            return *t;
    }
    return 0;
}

/* the connection stands: says who we are */
void ConnectServiceImpl::v00(int state, int arg, int *status)
{
    if (state == 3) {
        char text[256];
        FeslBuffer question(text, sizeof(text));
        ServiceHubImpl *hub = getHub();
        XNADDR address;
        ULONGLONG machine;

        greeted = false;
        checked = false;
        hello(&question, hub->sub_3AADF0(), hub->sub_3AAE30(), hub->sub_3AAE40(), hub->sub_3AAE50(), sdkVersion, hub->sub_3AAE10(),
            *hub->sub_3AAE00() == 0 ? 0 : hub->sub_3AAE00());
        sender()->send(&question, sub_3B18F0, (int)this, 10000);

        DWORD dwValue = XNetGetTitleXnAddr(&address);
        FESL_ASSERT(dwValue != XNET_GET_XNADDR_PENDING, 118);
        if (XNetXnAddrToMachineId(&address, &machine) == 0) {
            char name[32];
            sprintf(name, "%08x%08x", (unsigned int)(machine >> 32), (unsigned int)machine);
            hub->sub_3AAC00(name);
        }
    }
}

static void sub_3B18F0(OnlineResult *answer, int arg)
{
    ((ConnectServiceImpl *)arg)->sub_3B1900(answer);
}

void ConnectServiceImpl::sub_3B1900(OnlineResult *message)
{
    if (!message->sub_3ABE60()) {
        HelloAnswer answer(message);
        ServiceHubImpl *hub = getHub();
        Naming *naming = hub->mFeslNaming;

        naming->set50(answer.theaterIp, answer.theaterPort);
        naming->set90(answer.messengerIp, answer.messengerPort);
        if (!hub->unk334)
            hub->unk334 = answer.activityTimeoutSecs;
        if (checked && !greeted)
            setState(4);
        sub_3B19E0(answer.addressRemapping);
        greeted = true;
    }
}

/* up to eight times "net mask host", with commas between them */
void ConnectServiceImpl::sub_3B19E0(const char *rules)
{
    if (sub_3B59D0('secu', 0, 0)) {
        if (!rules || !strlen(rules))
            rules = "10.40.0.0 255.255.0.0 45410000,159.153.224.0 255.255.240.0 45410000";
        memset(remappings, 0, sizeof(remappings));

        int i, count;
        for (i = 0, count = 0; count < 8; i++) {
            char rule[64], net[64], mask[64], host[64];

            if (sub_3B9F50(rules, rule, sizeof(rule), "", i, ',') <= 0)
                break;
            if (sscanf(rule, "%s %s %s,", net, mask, host) == 3) {
                remappings[count].net = sub_3BD350(net);
                remappings[count].mask = sub_3BD350(mask);
                remappings[count].host = sub_3B59D0('host', 0, 0);
                count++;
            }
        }
        if (count > 0) {
            sub_3BCD50('xmap', 0, remappings, 0);
            sub_3BCD50('xdns', remappings[0].net, 0, 0);
        }
    }
}

void ConnectServiceImpl::v0C()
{
    TransactorImpl *transactor = (TransactorImpl *)sender();

    transactor->states->add(this, 0);
    transactor->listen(&pingTag, sub_3B1B80, (int)this);
    transactor->listen(&goodbyeTag, sub_3B1BF0, (int)this);
    transactor->listen(&memCheckTag, sub_3B1C50, (int)this);
}

static void sub_3B1B80(OnlineMessage *message, int arg)
{
    ((ConnectServiceImpl *)arg)->sub_3B1B90(message);
}

void ConnectServiceImpl::sub_3B1B90(OnlineMessage *question)
{
    char text[32];
    FeslBuffer answer(text, sizeof(text));

    ping(&answer);
    sender()->reply(&answer);
}

/* NONMATCHING: the compiler makes sub_3B1C00 into this one, the original calls it (15 bytes); what is done is the same */
static void sub_3B1BF0(OnlineMessage *message, int arg)
{
    ((ConnectServiceImpl *)arg)->sub_3B1C00(message);
}

void ConnectServiceImpl::sub_3B1C00(OnlineMessage *message)
{
    int reason = message->sub_3ABEB0("reason", 0);

    ServiceHubImpl *hub = ((HubUser *)this)->getHub();
    int error = CLOSED_BY_SERVER;

    if (reason == 4)
        error = CLOSED_REASON_4;
    hub->sub_3AAB20(error);
}

static void sub_3B1C50(OnlineMessage *message, int arg)
{
    ((ConnectServiceImpl *)arg)->sub_3B1360(message);
}

FeslSender *ConnectServiceImpl::sender()
{
    return getHub()->sub_3AA780();
}

ConnectService *sub_3B1C60(ServiceHubImpl *hub)
{
    return new ConnectServiceImpl(hub);
}
