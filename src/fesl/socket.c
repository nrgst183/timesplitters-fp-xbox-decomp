/* sockets, names and addresses of the net, in C (the original's name of the file is not known) */
#include "fesl/platform.h"

static FeslNetSocket *g_sockets;                   /* 0x77233C */
static FeslNetSocket *g_deadSockets;               /* 0x772340 closed, freed by the thread */
static FeslAddressMap *g_addressMap;            /* 0x772344 */
static unsigned int g_nameServer;               /* 0x772348 a name that is no number gets this address (guess: a server on this console) */

/* the address that is used for this one; out is filled when it is another */
static const struct sockaddr *sub_3BC3E0(const struct sockaddr *in, struct sockaddr *out)
{
    FeslAddressMap *map = g_addressMap;
    unsigned int address;

    if (map) {
        address = NET_GET(SOCKADDR_BYTES(in, 4));
        for (; map->other; map++) {
            if (map->address == (address & map->mask)) {
                *out = *in;
                NET_SET(SOCKADDR_BYTES(out, 4), map->other);
                in = out;
                break;
            }
        }
    }
    return in;
}

/* what the library says for a result of the sockets: 0 when it is only to be tried again; -2 = no connection, -5 = not reachable, -6 = refused */
static int sub_3BC460(int result)
{
    if (result < 0) {
        int error = WSAGetLastError();

        if (error == WSAEWOULDBLOCK || error == WSAECONNRESET)
            result = 0;
        else if (error == WSAENETUNREACH || error == WSAEHOSTUNREACH)
            result = -5;
        else if (error == WSAENOTCONN)
            result = -2;
        else if (error == WSAECONNREFUSED)
            result = -6;
        else
            result = -7;
    }
    return result;
}

/* the thread's call: tells the owners of sockets that their time has come, frees the closed ones */
static void sub_3BC4B0(void *list)
{
    unsigned int now = sub_3C0CC0();
    FeslNetSocket *s;

    sub_3C0D70(0);
    for (s = *(FeslNetSocket **)list; s; s = s->next) {
        if (s->wait && s->call && s->last != -1 && now - s->last > s->wait) {
            s->last = -1;
            s->call(s, 0, s->arg);
            now = sub_3C0CC0();
            s->last = now;
        }
    }
    while ((s = g_deadSockets) != 0) {
        g_deadSockets = s->nextDead;
        sub_3ABC50(s);
    }
    sub_3C0E00(0);
}

int sub_3BC550(int priority)
{
    sub_3C1020(priority);
    sub_3C0E30(sub_3BC4B0, &g_sockets);
    g_addressMap = 0;
    g_nameServer = 0;
    return 0;
}

FeslNetSocket *sub_3BC580(int family, int type, int protocol)
{
    unsigned long on = 1;
    SOCKET handle = socket(family, type, protocol);
    FeslNetSocket *s;

    if (handle == INVALID_SOCKET)
        return 0;
    s = sub_3ABC20(sizeof(*s));
    memset(s, 0, sizeof(*s));
    s->socket = handle;
    ioctlsocket(handle, FIONBIO, &on);
    if (type == SOCK_DGRAM)
        setsockopt(handle, SOL_SOCKET, SO_BROADCAST, (char *)&on, sizeof(on));
    s->family = family;
    s->type = type;
    s->protocol = protocol;
    sub_3C0D70(0);
    s->next = g_sockets;
    g_sockets = s;
    sub_3C0E00(0);
    return s;
}

int sub_3BC630(FeslNetSocket *s)
{
    char found = 0;
    FeslNetSocket **link;

    sub_3C0D70(0);
    for (link = &g_sockets; *link; link = &(*link)->next) {
        if (*link == s) {
            *link = s->next;
            found = 1;
            break;
        }
    }
    sub_3C0E00(0);
    if (!found)
        return -1;
    sub_3C0EC0();
    shutdown(s->socket, SD_BOTH);
    closesocket(s->socket);
    s->socket = INVALID_SOCKET;
    s->opened = 0;
    sub_3C0D70(0);
    s->nextDead = g_deadSockets;
    g_deadSockets = s;
    sub_3C0E00(0);
    return 0;
}

/* a port below 8000 is not possible with the console's own protocol for voice and data: such a socket is made anew with it */
int sub_3BC6D0(FeslNetSocket *s, struct sockaddr *name, int size)
{
    if (s->type == SOCK_DGRAM && ((SOCKADDR_BYTES(name, 2)[0] << 8) | SOCKADDR_BYTES(name, 2)[1]) < 8000) {
        unsigned long on = 1;

        shutdown(s->socket, SD_BOTH);
        closesocket(s->socket);
        s->protocol = IPPROTO_VDP;
        s->socket = socket(s->family, s->type, IPPROTO_VDP);
        if (s->socket == INVALID_SOCKET)
            return -7;
        ioctlsocket(s->socket, FIONBIO, &on);
        if (s->type == SOCK_DGRAM)
            setsockopt(s->socket, SOL_SOCKET, SO_BROADCAST, (char *)&on, sizeof(on));
    }
    return sub_3BC460(bind(s->socket, name, size));
}

int sub_3BC7D0(FeslNetSocket *s, struct sockaddr *name, int size)
{
    struct sockaddr other;

    s->opened = 0;
    return sub_3BC460(connect(s->socket, sub_3BC3E0(name, &other), size));
}

FeslNetSocket *sub_3BC860(FeslNetSocket *s, struct sockaddr *name, int *size)
{
    FeslNetSocket *made = 0;
    unsigned long on = 1;
    SOCKET handle;

    if (s->socket == INVALID_SOCKET)
        return 0;
    if (name && *size < sizeof(*name))
        return 0;
    if (s->family == AF_INET) {
        handle = accept(s->socket, name, size);
        if (handle != INVALID_SOCKET) {
            ioctlsocket(handle, FIONBIO, &on);
            made = sub_3ABC20(sizeof(*made));
            memset(made, 0, sizeof(*made));
            made->socket = handle;
            made->family = s->family;
            made->type = s->type;
            made->protocol = s->protocol;
            made->opened = 1;
            sub_3C0D70(0);
            made->next = g_sockets;
            g_sockets = made;
            sub_3C0E00(0);
        }
    }
    return made;
}

/* the console's own protocol has two bytes in front, the size of what is encrypted: 0 */
int sub_3BC920(FeslNetSocket *s, const char *data, int size, int flags, const struct sockaddr *to, int toSize)
{
    char packet[1600];
    struct sockaddr other;
    int result;

    if (s->type == SOCK_DGRAM && s->protocol == IPPROTO_VDP) {
        if (size > sizeof(packet) - 2)
            return size;
        packet[0] = 0;
        packet[1] = 0;
        memcpy(packet + 2, data, size);
        data = packet;
        size += 2;
    }
    if (s->type == 3)                           /* raw sockets, which this console has not */
        return 0;
    if (to == 0)
        result = send(s->socket, data, size, 0);
    else
        result = sendto(s->socket, data, size, 0, sub_3BC3E0(to, &other), toSize);
    if (s->type == SOCK_DGRAM && s->protocol == IPPROTO_VDP && result > 2)
        result -= 2;
    return sub_3BC460(result);
}

/* NONMATCHING: 364 against 372 bytes: the original keeps ebx for the first way alone and calls sub_3BC460 in each of the two, ours joins the calls */
int sub_3BCA00(FeslNetSocket *s, char *data, int size, int flags, struct sockaddr *from, int *fromSize)
{
    int result;

    if (s->type == SOCK_DGRAM && s->protocol == IPPROTO_VDP) {
        char packet[1600];
        int got;

        if (from == 0) {
            got = recv(s->socket, packet, sizeof(packet), 0);
        } else {
            got = recvfrom(s->socket, packet, sizeof(packet), 0, from, fromSize);
            if (got > 0)
                NET_SET(SOCKADDR_BYTES(from, 8), sub_3C0CC0());
        }
        if (got > 2) {
            got -= 2;
            if (got > size)
                got = size;
            memcpy(data, packet + 2, got);
        }
        result = got == 0 ? -1 : sub_3BC460(got);
    } else {
        if (from == 0) {
            result = recv(s->socket, data, size, 0);
        } else {
            result = recvfrom(s->socket, data, size, 0, from, fromSize);
            if (result > 0)
                NET_SET(SOCKADDR_BYTES(from, 8), sub_3C0CC0());
        }
        result = result == 0 ? -1 : sub_3BC460(result);
    }
    if (flags & 0x20) {
        if (result == -1)
            result = 0;
        else if (result == 0)
            result = -1;
    }
    return result;
}

/* NONMATCHING: 357 against 414 bytes: the original has sub_3BC460 inlined behind the last getpeername, ours calls it; all the rest is the same */
int sub_3BCB80(FeslNetSocket *s, int what, void *data, int size)
{
    struct fd_set written, failed;
    struct timeval wait;
    struct sockaddr peer;

    if (data)
        memset(data, 0, size);
    if (s->socket == INVALID_SOCKET)
        return -7;
    if (what == FESL_TAG('c', 'o', 'n', 'n')) {
        getpeername(s->socket, data, &size);
        return 0;
    }
    if (what == FESL_TAG('b', 'i', 'n', 'd')) {
        getsockname(s->socket, data, &size);
        return 0;
    }
    if (what == FESL_TAG('p', 'e', 'e', 'r')) {
        getpeername(s->socket, data, &size);
        return 0;
    }
    if (what == FESL_TAG('s', 't', 'a', 't')) {
        if (s->opened == 0) {
            written.fd_count = 1;
            written.fd_array[0] = s->socket;
            failed.fd_count = 1;
            failed.fd_array[0] = s->socket;
            wait.tv_sec = wait.tv_usec = 0;
            if (select(1, 0, &written, &failed, &wait) != 0) {
                if (failed.fd_count > 0)
                    s->opened = -1;
                if (written.fd_count > 0)
                    s->opened = 1;
            }
        }
        if (s->opened > 0) {
            size = sizeof(peer);
            if (sub_3BC460(getpeername(s->socket, &peer, &size)) == -2)
                s->opened = -1;
        }
        return s->opened > 0;
    }
    return -1;
}

/* the original's code of this one function is not optimized: every argument is read from the stack at each use */
#pragma optimize("", off)
int sub_3BCD20(FeslNetSocket *s, int mask, int wait, void *arg, FeslNetSocketCall *call)
{
    s->wait = wait;
    s->mask = mask;
    s->arg = arg;
    s->call = call;
    return 0;
}
#pragma optimize("", on)

int sub_3BCD50(int what, int value, void *data, void *other)
{
    if (what == FESL_TAG('x', 'm', 'a', 'p'))
        g_addressMap = data;
    else if (what == FESL_TAG('x', 'd', 'n', 's'))
        g_nameServer = value;
    return -1;
}

static int sub_3BCD80(FeslLookup *lookup)
{
    XNDNS *dns = lookup->dns;

    if (WaitForSingleObject(lookup->event, 0) == WAIT_OBJECT_0) {
        if (dns->iStatus == 0) {
            lookup->done = 1;
            if (dns->cina > 0)
                lookup->address = NET_GET((unsigned char *)&dns->aina[0]);
        } else if (dns->iStatus != WSAEINPROGRESS) {
            lookup->done = -1;
        }
    }
    return lookup->done;
}

static void sub_3BCDE0(FeslLookup *lookup)
{
    if (lookup->dns)
        XNetDnsRelease(lookup->dns);
    WSACloseEvent(lookup->event);
    sub_3ABC50(lookup);
}

FeslLookup *sub_3BCE10(const char *name, int wait)
{
    FeslLookup *lookup;
    const char *text;
    int i, number;

    if (wait < 0)
        return 0;
    lookup = sub_3ABC20(sizeof(*lookup));
    memset(lookup, 0, sizeof(*lookup));
    lookup->poll = sub_3BCD80;
    lookup->free = sub_3BCDE0;
    for (text = name; *text && (*text == '.' || (*text >= '0' && *text <= '9')); text++)
        ;
    if (*text == 0) {
        text = name;
        for (i = 0; i < 4; i++) {
            for (number = 0; *text >= '0' && *text <= '9'; text++)
                number = number * 10 + (*text & 15);
            if (*text != (i < 3 ? '.' : 0) || number > 255) {
                lookup->done = -2;
                lookup->address = 0;
                break;
            }
            text++;
            lookup->address = (lookup->address << 8) | number;
            lookup->done = 1;
        }
        return lookup;
    }
    if (g_nameServer) {
        lookup->address = g_nameServer;
        lookup->done = 1;
        return lookup;
    }
    memcpy(lookup->name, name, sizeof(lookup->name));
    lookup->name[sizeof(lookup->name) - 1] = 0;
    lookup->event = WSACreateEvent();
    lookup->dns = 0;
    if (XNetDnsLookup(lookup->name, lookup->event, &lookup->dns) != 0) {
        if (lookup->dns)
            XNetDnsRelease(lookup->dns);
        WSACloseEvent(lookup->event);
        sub_3ABC50(lookup);
        return 0;
    }
    return lookup;
}

/* our own address towards another one */
int sub_3BCF50(struct sockaddr *local, int size, const struct sockaddr *remote, int remoteSize)
{
    XNADDR own;

    if (size != remoteSize)
        return -1;
    if (remote->sa_family == AF_INET) {
        memcpy(local, remote, size);
        NET_SET(SOCKADDR_BYTES(local, 4), 0);
        if (XNetGetTitleXnAddr(&own) & (XNET_GET_XNADDR_GATEWAY | XNET_GET_XNADDR_DNS)) {
            NET_SET(SOCKADDR_BYTES(local, 4), NET_GET((unsigned char *)&own.ina));
            return 0;
        }
        return -2;
    }
    memset(local, 0, size);
    return -3;
}

void sub_3BD010(void)
{
    sub_3C0E60(sub_3BC4B0, &g_sockets);
    sub_3C0EC0();
    while (g_sockets)
        sub_3BC630(g_sockets);
    sub_3BC4B0(&g_sockets);
    sub_3C10B0();
    WSACleanup();
}

unsigned int sub_3BD060(void)
{
    struct sockaddr local, remote;

    memset(&remote, 0, sizeof(remote));
    remote.sa_family = AF_INET;
    SOCKADDR_BYTES(&remote, 2)[1] = 79;
    SOCKADDR_BYTES(&remote, 2)[0] = 0;
    NET_SET(SOCKADDR_BYTES(&remote, 4), 0xC0A80101);        /* 192.168.1.1 */
    memset(&local, 0, sizeof(local));
    sub_3BCF50(&local, sizeof(local), &remote, sizeof(remote));
    return NET_GET(SOCKADDR_BYTES(&local, 4));
}

int sub_3BD0F0(struct sockaddr *address, const char *text)
{
    unsigned char *bytes = SOCKADDR_BYTES(address, 4);
    int i;

    for (i = 0; i < 4; i++, text++) {
        bytes[i] = 0;
        while (*text >= '0' && *text <= '9') {
            bytes[i] = bytes[i] * 10 + (*text & 15);
            text++;
        }
        if (*text != (i < 3 ? '.' : 0)) {
            bytes[0] = bytes[1] = 0;
            bytes[2] = bytes[3] = 0;
            return -1;
        }
    }
    return 0;
}

/* a byte in digits */
#define PUT_NUMBER(to, byte) \
    { \
        int number = (byte); \
        if (number > 99) { \
            *(to)++ = (char)('0' + number / 100); \
            number %= 100; \
            *(to)++ = (char)('0' + number / 10); \
            number %= 10; \
        } \
        if (number > 9) { \
            *(to)++ = (char)('0' + number / 10); \
            number %= 10; \
        } \
        *(to)++ = (char)('0' + number); \
    }

char *sub_3BD170(const struct sockaddr *address, char *out, int size)
{
    char *to = out;

    if (size <= 0)
        return 0;
    if (size < 16) {
        *to = 0;
        return 0;
    }
    PUT_NUMBER(to, SOCKADDR_BYTES(address, 4)[0]);
    *to++ = '.';
    PUT_NUMBER(to, SOCKADDR_BYTES(address, 4)[1]);
    *to++ = '.';
    PUT_NUMBER(to, SOCKADDR_BYTES(address, 4)[2]);
    *to++ = '.';
    PUT_NUMBER(to, SOCKADDR_BYTES(address, 4)[3]);
    *to++ = 0;
    return out;
}

unsigned short sub_3BD2B0(unsigned short value)
{
    unsigned char *bytes = (unsigned char *)&value;

    return (bytes[0] << 8) | bytes[1];
}

unsigned int sub_3BD2D0(unsigned int value)
{
    return NET_GET((unsigned char *)&value);
}

unsigned short sub_3BD300(unsigned short value)
{
    unsigned char bytes[2];

    bytes[1] = (unsigned char)value;
    bytes[0] = (unsigned char)(value >> 8);
    return *(unsigned short *)bytes;
}

unsigned int sub_3BD320(unsigned int value)
{
    unsigned char bytes[4];

    NET_SET(bytes, value);
    return *(unsigned int *)bytes;
}

unsigned int sub_3BD350(const char *text)
{
    struct sockaddr address;

    sub_3BD0F0(&address, text);
    return NET_GET(SOCKADDR_BYTES(&address, 4));
}
