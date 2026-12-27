/* the connection of this console to the net and to the online service, in C (the original's name of the file is not known) */
#include <stdlib.h>
#include "fesl/platform.h"
#include <xonline.h>

typedef struct FeslNet {
    char  unk00[8];
    DWORD units;                        /* 0x008 the memory units there are, -1 = not asked yet */
    int   changed;                      /* 0x00C 1 = the accounts are to be read again */
    XONLINE_USER users[XONLINE_MAX_STORED_ONLINE_USERS];    /* 0x010 */
    XONLINETASK_HANDLE task;            /* 0x710 the logon */
    DWORD services[4];                  /* 0x714 */
    XONLINE_SERVICE_INFO info[4];       /* 0x724 */
    DWORD serviceCount;                 /* 0x754 */
    XNQOS *qos;                         /* 0x758 */
    XNADDR address;                     /* 0x75C */
    XUID  user;                         /* 0x780 */
    XNKID id;                           /* 0x78C */
    XNKEY key;                          /* 0x794 */
    int   state;                        /* 0x7A4 0 = nothing to do, 1 = waits for the address, 2 = logon, 3 = way to the server, 4 = session */
    DWORD addressStatus;                /* 0x7A8 */
    int   status;                       /* 0x7AC what is told outside: + there, ~ on the way, - failed */
    int   unk7B0;
    int   bitsUp;                       /* 0x7B4 */
    int   bitsDown;                     /* 0x7B8 */
    int   roundTrip;                    /* 0x7BC */
    FeslAddressMap map[2];              /* 0x7C0 every address goes to the service */
    BYTE  systemLink;                   /* 0x7D8 */
    BYTE  hasKey;                       /* 0x7D9 */
    BYTE  secure;                       /* 0x7DA */
    BYTE  ready;                        /* 0x7DB has an address */
    BYTE  online;                       /* 0x7DC */
    BYTE  toldMessage;                  /* 0x7DD the user knows that a message waits */
    BYTE  askQuality;                   /* 0x7DE */
    char  unk7DF;
} FeslNet;
ASSERT_SIZE(FeslNet, 0x7E0);

static FeslNet *g_net;                                                  /* 0x7720E4 */

static int sub_3B4F50(FeslNet *net, int keys, int insecure)
{
    XNetStartupParams start;
    WSADATA data;

    memset(&start, 0, sizeof(start));
    start.cfgSizeOfStruct = sizeof(start);
    start.cfgKeyRegMax = (BYTE)keys;
    if (insecure == 1) {
        start.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
        net->secure = 0;
    }
    if (XNetStartup(&start) != 0)
        return E_FAIL;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0 ? 0 : E_FAIL;
}

static int sub_3B4FD0(FeslNet *net, DWORD address)
{
    if ((net->systemLink && XNetGetEthernetLinkStatus())) {
        net->ready = 1;
        return FESL_TAG('+', 'i', 's', 'p');
    }
    if (address == XNET_GET_XNADDR_PENDING)
        return FESL_TAG('~', 'i', 'n', 'i');
    if (address & XNET_GET_XNADDR_NONE)
        return FESL_TAG('-', 'i', 'n', 'i');
    if (address & XNET_GET_XNADDR_TROUBLESHOOT)
        return FESL_TAG('-', 't', 'r', 'b');
    if (address & (XNET_GET_XNADDR_GATEWAY | XNET_GET_XNADDR_DNS)) {
        net->ready = 1;
        return FESL_TAG('+', 'i', 's', 'p');
    }
    if (address & XNET_GET_XNADDR_ETHERNET)
        return FESL_TAG('~', 'e', 't', 'h');
    if (address & XNET_GET_XNADDR_DNS)
        return FESL_TAG('~', 'd', 'n', 's');
    if (address & XNET_GET_XNADDR_STATIC)
        return FESL_TAG('~', 's', 't', 'a');
    if (address & XNET_GET_XNADDR_DHCP)
        return FESL_TAG('~', 'd', 'h', 'p');
    if (address & XNET_GET_XNADDR_PPPOE)
        return FESL_TAG('~', 'p', 'p', 'p');
    return FESL_TAG('?', '?', '-', '?');
}

/* the number of the service */
static DWORD sub_3B5070(const char *service)
{
    if (service == 0)
        return 0;
    if (strstr(service, "dev"))
        return 0x45410000;
    if (strstr(service, "prod"))
        return 0x45410004;
    return strtol(service, 0, 16);
}

static int sub_3B50C0(FeslNet *net)
{
    unsigned int i;

    for (i = 0; i < net->serviceCount; i++) {
        memset(&net->info[i], 0, sizeof(net->info[i]));
        XOnlineGetServiceInfo(net->services[i], &net->info[i]);
    }
    if (net->info[0].dwServiceID != 0) {
        memset(net->map, 0, sizeof(net->map));
        net->map[0].address = 0;
        net->map[0].mask = 0;
        net->map[0].other = sub_3BD320(net->info[0].serviceIP.s_addr);
        sub_3BCD50(FESL_TAG('x', 'm', 'a', 'p'), 0, net->map, 0);
        sub_3BCD50(FESL_TAG('x', 'd', 'n', 's'), 0x7F000001, 0, 0);     /* 127.0.0.1 */
        return 0;
    }
    return -1;
}

static int sub_3B5180(FeslNet *net)
{
    XONLINE_USER *users = XOnlineGetLogonUsers();
    HRESULT result;

    if (users == 0)
        return FESL_TAG('-', 'a', 'c', 't');
    result = users[0].hr;
    if (result == XONLINE_S_LOGON_USER_HAS_MESSAGE) {
        if (net->toldMessage != 1) {
            net->toldMessage = 1;
            return FESL_TAG('-', 'm', 's', 'g');
        }
        result = S_OK;
    }
    if (result == S_OK) {
        net->user = users[0].xuid;
        net->online = 1;
        return FESL_TAG('+', 'x', 'b', 'l');
    }
    return result == XONLINE_E_LOGON_USER_ACCOUNT_REQUIRES_MANAGEMENT ? FESL_TAG('-', 'a', 'c', 't') : FESL_TAG('-', 'x', 'b', 'l');
}

static int sub_3B51F0(FeslNet *net)
{
    HRESULT result;
    int status;

    if (net->task == 0)
        return 0;
    if (!(XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE))
        return FESL_TAG('-', 's', 'v', 'c');
    result = XOnlineTaskContinue(net->task);
    if (result == XONLINETASK_S_RUNNING)
        return FESL_TAG('~', 'x', 'b', 'l');
    if (result == XONLINE_S_LOGON_CONNECTION_ESTABLISHED) {
        status = sub_3B5180(net);
        if (status == FESL_TAG('+', 'x', 'b', 'l')) {
            if (net->secure == 1 && sub_3B50C0(net) < 0)
                return FESL_TAG('-', 's', 'v', 'c');
            return FESL_TAG('+', 'x', 'b', 'l');
        }
        return status;
    }
    result = XOnlineLogonTaskGetResults(net->task);
    if (result == XONLINE_E_LOGON_CANNOT_ACCESS_SERVICE)
        return FESL_TAG('-', 's', 'v', 'c');
    if (result == XONLINE_E_LOGON_CONNECTION_LOST)
        return FESL_TAG('-', 'l', 's', 't');
    if (result == XONLINE_E_LOGON_INVALID_USER)
        return FESL_TAG('-', 'i', 'n', 'v');
    if (result == XONLINE_E_LOGON_SERVERS_TOO_BUSY)
        return FESL_TAG('-', 'b', 's', 'y');
    if (result == XONLINE_E_LOGON_UPDATE_REQUIRED)
        return FESL_TAG('-', 'u', 'p', 'd');
    if (result == XONLINE_E_LOGON_KICKED_BY_DUPLICATE_LOGON)
        return FESL_TAG('-', 'd', 'u', 'p');
    return FESL_TAG('-', 'x', 'b', 'l');
}

static void sub_3B52D0(void *arg, unsigned int now)
{
    FeslNet *net = arg;
    DWORD way;

    net->addressStatus = XNetGetTitleXnAddr(&net->address);
    switch (net->state) {
    case 1:
        net->status = sub_3B4FD0(net, net->addressStatus);
        if (net->systemLink == 1 && net->status == FESL_TAG('+', 'i', 's', 'p') && !net->hasKey) {
            XNetCreateKey(&net->id, &net->key);
            XNetRegisterKey(&net->id, &net->key);
            net->hasKey = 1;
        }
        break;
    case 2:
        if ((net->status & 0xFF000000) != FESL_TAG('-', 0, 0, 0))
            net->status = sub_3B51F0(net);
        if (net->status == FESL_TAG('+', 'x', 'b', 'l')) {
            if (net->secure) {
                if (XNetConnect(net->info[0].serviceIP) != 0) {
                    net->status = FESL_TAG('-', 'g', 'a', 't');
                    net->state = 0;
                }
                net->state = 3;                 /* the original does so after a failure too */
            } else {
                net->state = 4;
            }
        }
        break;
    case 3:
        way = XNetGetConnectStatus(net->info[0].serviceIP);
        if (way == XNET_CONNECT_STATUS_CONNECTED)
            net->state = 4;
        else if (way != XNET_CONNECT_STATUS_IDLE && way != XNET_CONNECT_STATUS_PENDING && way == XNET_CONNECT_STATUS_LOST)    /* the last test alone would do; the original makes all three (0x3B53DF to 0x3B53F0) */
            net->state = 0;
        break;
    case 4:
        if (XOnlineGetSession(&net->address, &net->id, &net->key) == 0 && XNetRegisterKey(&net->id, &net->key) == 0
            && XNetQosListen(&net->id, 0, 0, 0, XNET_QOS_LISTEN_ENABLE) == 0)
            net->status = FESL_TAG('+', 'o', 'n', 'l');
        net->state = 0;
        /* and on */
    case 0:
        if (net->online && net->task) {
            if (XOnlineTaskContinue(net->task) != XONLINE_S_LOGON_CONNECTION_ESTABLISHED) {
                net->status = XOnlineLogonTaskGetResults(net->task) == XONLINE_E_LOGON_KICKED_BY_DUPLICATE_LOGON ? FESL_TAG('-', 'd', 'u', 'p') : FESL_TAG('-', 'l', 's', 't');
                net->online = 0;
            } else if (net->qos) {
                if (net->qos->axnqosinfo[0].bFlags & (XNET_XNQOSINFO_COMPLETE | XNET_XNQOSINFO_DATA_RECEIVED)) {
                    net->bitsDown = net->qos->axnqosinfo[0].dwDnBitsPerSec;
                    net->bitsUp = net->qos->axnqosinfo[0].dwUpBitsPerSec;
                    net->roundTrip = net->qos->axnqosinfo[0].wRttMedInMsecs;
                }
                if (net->qos->axnqosinfo[0].bFlags & XNET_XNQOSINFO_COMPLETE) {
                    XNetQosRelease(net->qos);
                    net->qos = 0;
                }
            } else if (net->askQuality == 1) {
                XNetQosServiceLookup(0, 0, &net->qos);
                net->askQuality = 0;
            }
        }
        break;
    }
}

int sub_3B5530(const char *options)
{
    FeslNet *net = g_net;
    char systemLink = 0;
    unsigned char insecure = 0;
    int keys = 4;
    const char *text;

    if (options == 0)
        options = "";
    if (strstr(options, "-syslink"))
        systemLink = 1;
    if (strstr(options, "-coop"))
        insecure = 1;
    if (strstr(options, "-nosecure"))
        insecure = 1;
    text = strstr(options, "-maxkey=");
    if (text)
        keys = strtol(text + 8, 0, 10);
    if (net)
        return -1;
    net = sub_3ABC20(sizeof(*net));
    if (net == 0)
        return -2;
    memset(net, 0, sizeof(*net));
    sub_3BC550(2);
    net->secure = 1;
    net->systemLink = systemLink;
    if (sub_3B4F50(net, keys, insecure) != 0)
        return -3;
    if (!net->systemLink)
        XOnlineStartup(0);
    net->state = 1;
    net->units = -1;
    net->changed = 1;
    net->serviceCount = 1;
    sub_3B5DD0(sub_3B52D0, net);
    g_net = net;
    return 0;
}

/* the accounts on this console: how many there are; -1 = no change, -2 = the memory units are being read, -3 = failed. The first argument is not used */
/* NONMATCHING: 263 against 267 bytes: the original keeps the result in ebp on all ways, ours in a word of the frame */
int sub_3B5670(int unused, FeslSavedUser *users, int count)
{
    FeslNet *net = g_net;
    int result;
    DWORD inserted, removed, found;
    int i;

    if (net->units == -1)
        net->units = XGetDevices(XDEVICE_TYPE_MEMORY_UNIT);
    else if (XGetDeviceChanges(XDEVICE_TYPE_MEMORY_UNIT, &inserted, &removed))
        net->changed = 1;
    if (net->changed == 1) {
        if (XGetDeviceEnumerationStatus() == XDEVICE_ENUMERATION_BUSY)
            return -2;
        if (SUCCEEDED(XOnlineGetUsers(net->users, &found))) {
            memset(users, 0, count * sizeof(*users));
            result = found;
            for (i = 0; i < result && i < count; i++) {
                users[i].options = net->users[i].dwUserOptions;
                strcpy(users[i].name, net->users[i].szGamertag);
            }
            net->changed = 0;
        } else {
            result = -3;
        }
    } else {
        result = -1;
    }
    return result;
}

int sub_3B5780(const FeslSavedUser *user, const char *service)
{
    FeslNet *net = g_net;
    XONLINE_USER users[XONLINE_MAX_STORED_ONLINE_USERS];
    int i;

    net->bitsDown = net->bitsUp = net->roundTrip - 1;
    net->status = 0;
    net->askQuality = 1;
    if (!net->ready)
        return -1;
    net->services[0] = sub_3B5070(service);
    if (net->services[0] == 0)
        return -2;
    memset(users, 0, sizeof(users));
    for (i = 0; i < XONLINE_MAX_STORED_ONLINE_USERS; i++) {
        if (strcmp(user->name, net->users[i].szGamertag) == 0) {
            users[0] = net->users[i];
            break;
        }
    }
    if (i == XONLINE_MAX_STORED_ONLINE_USERS)
        return -3;
    if ((users[0].dwUserOptions & XONLINE_USER_OPTION_REQUIRE_PASSCODE) && memcmp(users[0].passcode, user->passcode, sizeof(users[0].passcode)) != 0)
        return 0;
    if (net->task) {
        XOnlineTaskClose(net->task);
        net->task = 0;
    }
    if (strstr(service, "-silent") == 0) {
        if (XOnlineLogon(users, net->services, net->serviceCount, 0, &net->task) != 0)
            return -4;
    } else {
        if (XOnlineSilentLogon(net->services, net->serviceCount, 0, &net->task) != 0)
            return -5;
    }
    net->state = 2;
    return 1;
}

int sub_3B5930(void)
{
    FeslNet *net = g_net;

    if (net->task) {
        XOnlineTaskClose(net->task);
        net->task = 0;
    }
    if (net->qos) {
        XNetQosRelease(net->qos);
        net->qos = 0;
    }
    XNetUnregisterKey(&net->id);
    g_net->state = 0;
    return 0;
}

int sub_3B5990(int what, int value, void *data, int size)
{
    FeslNet *net = g_net;

    if (net && what == FESL_TAG('s', 'e', 'r', 'v') && net->serviceCount < 4) {
        net->services[net->serviceCount] = value;
        net->serviceCount++;
        return 0;
    }
    return -1;
}

int sub_3B59D0(int what, void *data, unsigned int size)
{
    FeslNet *net = g_net;
    int type;

    if (what == FESL_TAG('o', 'p', 'e', 'n'))
        return net != 0;
    if (net == 0)
        return -1;
    if (what == FESL_TAG('a', 'd', 'd', 'r'))
        return sub_3BD060();
    if (what == FESL_TAG('b', 'b', 'n', 'd'))
        return 1;
    if (what == FESL_TAG('b', 'p', 's', 'd'))
        return net->bitsDown;
    if (what == FESL_TAG('b', 'p', 's', 'u'))
        return net->bitsUp;
    if (what == FESL_TAG('c', 'o', 'n', 'n') || what == FESL_TAG('s', 't', 'a', 'r'))
        return net->status;
    if (what == FESL_TAG('h', 'o', 's', 't')) {
        if (net->online && net->secure)
            return sub_3BD320(net->info[0].serviceIP.s_addr);
        return 0;
    }
    if (what == FESL_TAG('m', 'a', 'c', 'x')) {
        if (net->ready == 1 && data && size >= sizeof(net->address.abEnet)) {
            memcpy(data, net->address.abEnet, sizeof(net->address.abEnet));
            return 1;
        }
        return 0;
    }
    if (what == FESL_TAG('m', 'r', 't', 't'))
        return net->roundTrip;
    if (what == FESL_TAG('o', 'n', 'l', 'n'))
        return net->online == 1;
    if (what == FESL_TAG('p', 'l', 'u', 'g'))
        return XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE;
    if (what == FESL_TAG('s', 'e', 'c', 'u'))
        return net->secure;
    if (what == FESL_TAG('s', 'e', 'r', 'v')) {
        if (net->online && net->secure) {
            if (data)
                memcpy(data, &net->info[1], size);
            return net->info[0].dwServiceID;
        }
        return 0;
    }
    if (what == FESL_TAG('s', 'l', 'n', 'k'))
        return net->systemLink;
    if (what == FESL_TAG('t', 'y', 'p', 'e')) {
        type = -1;
        if (net->ready == 1) {
            type = 0;
            if (net->addressStatus & XNET_GET_XNADDR_ETHERNET)
                type = 4;
            if (net->addressStatus & XNET_GET_XNADDR_PPPOE)
                type |= 0x10;
        }
        return type;
    }
    if (what == FESL_TAG('x', 'a', 'd', 'd') && data && size >= sizeof(net->address)) {
        memcpy(data, &net->address, sizeof(net->address));
        return 0;
    }
    if (what == FESL_TAG('x', 'k', 'e', 'y') && data && size >= sizeof(net->key)) {
        memcpy(data, &net->key, sizeof(net->key));
        return 0;
    }
    if (what == FESL_TAG('x', 'k', 'i', 'd') && data && size >= sizeof(net->id)) {
        memcpy(data, &net->id, sizeof(net->id));
        return 0;
    }
    if (what == FESL_TAG('x', 'u', 'i', 'd') && data && size >= sizeof(net->user)) {
        memcpy(data, &net->user, sizeof(net->user));
        return 0;
    }
    return -1;
}

int sub_3B5C50(int flags)
{
    sub_3B5E20(sub_3B52D0, g_net);
    sub_3B5ED0();
    if (!(flags & 2)) {
        sub_3B5930();
        XOnlineCleanup();
        XNetCleanup();
        sub_3BD010();
    }
    sub_3ABC50(g_net);
    g_net = 0;
    return 0;
}
