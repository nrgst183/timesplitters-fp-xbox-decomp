/* how far away other players and the servers are, asked through the online service, in C (the original's name of the file is not known) */
#include "fesl/platform.h"
#include <xonline.h>
#include "fesl/ping.h"

typedef struct FeslPing {               /* 0x184 bytes */
    struct FeslPing *next;              /* 0x000 */
    int   time;                         /* 0x004 */
    int   id;                           /* 0x008 */
    int   lost;                         /* 0x00C */
    XUID  user;                         /* 0x010 */
    XNQOS *qos;                         /* 0x01C */
    XONLINE_PEER_SESSION_RESULTS session;   /* 0x020 */
    XONLINETASK_HANDLE task;            /* 0x074 */
    int   state;                        /* 0x078 */
    int   service;                      /* 0x07C */
    int   size;                         /* 0x080 */
    char  data[256];                    /* 0x084 given back with the answer */
} FeslPing;
ASSERT_SIZE(FeslPing, 0x184);
enum { PING_NEW, PING_SESSION, PING_ASKED, PING_DONE, PING_FAILED };

static char g_hexDigits[16] = "0123456789abcdef";               /* 0x54D798 */

/* the number of a user out of its text; the first character is not looked at */
int sub_3C3DA0(void *out, unsigned int size, const char *text)
{
    unsigned __int64 value;
    unsigned char c;

    if (size < sizeof(value))
        return 0;
    value = 0;
    while ((c = *++text) != 0) {
        value <<= 4;
        value |= (unsigned char)(c - (c >= '0' && c < '0' + 10 ? '0' : 'a' - 10));
    }
    *(unsigned __int64 *)out = value;
    return 1;
}

int sub_3C3E00(char *out, const void *user)
{
    unsigned __int64 value;
    int i;

    if (user == 0 || ((unsigned int)user & 3) != 0)
        return 0;
    value = *(const unsigned __int64 *)user;
    memset(out, 0, 20);
    for (i = 16; i >= 1; i--) {
        out[i] = g_hexDigits[value & 15];
        value >>= 4;
    }
    out[0] = '$';
    return 1;
}

static FeslPing *sub_3C3E60(FeslPings *pings, int service, const char *data, int size)
{
    FeslPing *ping = sub_3ABC20(sizeof(*ping));
    FeslPing **link;

    if (ping == 0)
        return 0;
    memset(ping, 0, sizeof(*ping));
    ping->service = service;
    ping->id = pings->nextId;
    pings->nextId++;
    if (size < 0)
        size = strlen(data) + 1;
    if (size > (int)sizeof(ping->data))
        size = sizeof(ping->data);
    if (size != 0)
        memcpy(ping->data, data, size);
    ping->size = size;
    for (link = &pings->first; *link; link = &(*link)->next)
        ;
    *link = ping;
    return ping;
}

static void sub_3C3F00(FeslPings *pings, FeslPing *ping)
{
    FeslPing **link;

    for (link = &pings->first; *link; link = &(*link)->next) {
        if (*link == ping) {
            if ((*link)->qos)
                XNetQosRelease((*link)->qos);
            *link = (*link)->next;
            sub_3ABC50(ping);
            break;
        }
    }
}

/* a player: first the session he is in, then the way there */
static void sub_3C3F40(FeslPing *ping)
{
    XUID own;
    HRESULT result;
    const XNADDR *address;
    const XNKID *id;
    const XNKEY *key;

    if (ping->state == PING_NEW) {
        sub_3B59D0(FESL_TAG('x', 'u', 'i', 'd'), &own, sizeof(own));
        if (ping->user.qwUserID != own.qwUserID) {
            ping->state = XOnlineGetUserSession(0, ping->user, 0, &ping->task, &ping->session) == 0 ? PING_SESSION : PING_FAILED;
        } else {
            ping->time = 1;
            ping->state = PING_DONE;
        }
    }
    if (ping->state == PING_SESSION) {
        result = XOnlineTaskContinue(ping->task);
        if (result == XONLINETASK_S_SUCCESS) {
            address = &ping->session.xnaddr;
            id = &ping->session.xkid;
            key = &ping->session.xnkey;
            ping->state = XNetQosLookup(1, &address, &id, &key, 0, 0, 0, 1, 0, 0, 0, &ping->qos) == 0 ? PING_ASKED : PING_FAILED;
        } else if (result != XONLINETASK_S_RUNNING && result != XONLINETASK_S_RESULTS_AVAIL) {
            ping->time = 0;
            ping->state = PING_DONE;
        }
        if (ping->state != PING_SESSION) {
            XOnlineTaskClose(ping->task);
            ping->task = 0;
        }
    }
}

static void sub_3C4050(FeslPing *ping)
{
    IN_ADDR address;
    DWORD service;

    if (ping->state == PING_NEW) {
        address.s_addr = sub_3BD320(sub_3B59D0(FESL_TAG('h', 'o', 's', 't'), 0, 0));
        service = sub_3B59D0(FESL_TAG('s', 'e', 'r', 'v'), 0, 0);
        ping->state = XNetQosLookup(0, 0, 0, 0, 1, &address, &service, 1, 0, 0, 0, &ping->qos) == 0 ? PING_ASKED : PING_FAILED;
    }
}

/* goes on with all of them; the first that is through */
static FeslPing *sub_3C40C0(FeslPings *pings)
{
    FeslPing *ping;

    for (ping = pings->first; ping; ping = ping->next) {
        if (sub_3B59D0(FESL_TAG('o', 'n', 'l', 'n'), 0, 0) != 1)
            ping->state = PING_FAILED;
        if (ping->state < PING_ASKED) {
            if (ping->service == 0)
                sub_3C3F40(ping);
            if (ping->service == 1)
                sub_3C4050(ping);
        }
        if (ping->state == PING_ASKED) {
            if (ping->qos->axnqosinfo[0].bFlags & XNET_XNQOSINFO_COMPLETE) {
                ping->time = ping->qos->axnqosinfo[0].wRttMedInMsecs;
                if (ping->time == 0)
                    ping->time = 1;
                else if (ping->time == 0xFFFF)
                    ping->time = 0;
                ping->state = PING_DONE;
                ping->lost = ping->qos->axnqosinfo[0].cProbesXmit - ping->qos->axnqosinfo[0].cProbesRecv;
            }
        }
        if (ping->state == PING_DONE || ping->state == PING_FAILED)
            return ping;
    }
    return 0;
}

FeslPings *sub_3C4170(void)
{
    FeslPings *pings = sub_3ABC20(sizeof(*pings));

    if (pings == 0)
        return 0;
    memset(pings, 0, sizeof(*pings));
    pings->nextId = 1;
    return pings;
}

void sub_3C4190(FeslPings *pings)
{
    while (pings->first)
        sub_3C3F00(pings, pings->first);
    sub_3ABC50(pings);
}

int sub_3C41F0(FeslPings *pings, const char *user, const char *data, int size)
{
    FeslPing *ping = sub_3C3E60(pings, 0, data, size);

    if (ping == 0)
        return 0;
    sub_3C3DA0(&ping->user, sizeof(ping->user), user);
    return ping->id;
}

int sub_3C4230(FeslPings *pings, char *data, int *size, FeslPingInfo *info)
{
    FeslPing *ping = sub_3C40C0(pings);
    int time;

    if (ping == 0)
        return 0;
    if (info) {
        memset(info, 0, sizeof(*info));
        info->time = ping->time;
        info->id = ping->id;
        info->service = ping->service == 1;
        info->lost = ping->lost;
        sub_3C3E00(info->user, &ping->user);
    }
    if (size) {
        if (*size > ping->size)
            *size = ping->size;
        if (*size)
            memcpy(data, ping->data, *size);
    }
    time = ping->time;
    sub_3C3F00(pings, ping);
    return time;
}
