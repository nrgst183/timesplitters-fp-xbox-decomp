/* packets over one connection to the server, in C (the original's name of the file is not known) */
#include "fesl/stream.h"

#define HEAD_SIZE 12
#define PACKET_MOST 0x8000

static unsigned int g_streamStart;              /* 0x772334 when the first one was made; nobody reads it but its maker */

/* room for size bytes in what waits to be sent, with more behind them if memory has to be got; how much there is now, 0 = no memory */
static int sub_3BA930(FeslStream *s, int size, int more)
{
    int at, step;
    char *place;

    if (s->out == 0) {
        s->outSize = 0;
        s->outDone = 0;
        s->outRoom = size;
        s->out = sub_3ABC20(size);
        return s->outRoom - s->outSize;
    }
    /* the packets that are gone make room, one that is half sent stays whole */
    step = 0;
    for (at = 0; at < s->outDone; at += step)
        step = NET_GET((unsigned char *)s->out + at + 8);
    if (at > s->outDone)
        at -= step;
    if (at > 0) {
        memcpy(s->out, s->out + at, s->outSize - at);
        s->outSize -= at;
        s->outDone -= at;
    }
    if (size > s->outRoom - s->outSize) {
        place = sub_3ABC20(s->outSize + size + more);
        if (place == 0)
            return 0;
        memcpy(place, s->out, s->outSize);
        sub_3ABC50(s->out);
        s->out = place;
        s->outRoom = s->outSize + size + more;
    }
    return s->outRoom - s->outSize;
}

/* a packet to ourselves: -1 and -1 = connected, -1 and 0xFEFEFEFE = the connection is gone */
#define PUT_NEWS(s, kind, code) \
    { \
        unsigned char *bytes; \
        if ((s)->packet) \
            sub_3ABC50((s)->packet); \
        (s)->inSize = HEAD_SIZE; \
        (s)->inDone = HEAD_SIZE; \
        bytes = sub_3ABC20(HEAD_SIZE + 1); \
        (s)->packet = (char *)bytes; \
        NET_SET(bytes, kind); \
        NET_SET(bytes + 4, code); \
        bytes[8] = bytes[9] = bytes[10] = 0; \
        bytes[11] = HEAD_SIZE; \
    }

FeslStream *sub_3BAA30(int size)
{
    FeslStream *s;

    if (g_streamStart == 0)
        g_streamStart = sub_3C0CC0();
    s = sub_3ABC20(sizeof(*s));
    if (s) {
        memset(s, 0, sizeof(*s));
        s->secure = 0;
        s->state = STREAM_NEW;
        s->hasTicket = 0;
    }
    return s;
}

void sub_3BAA80(FeslStream *s)
{
    if (s->secure)
        sub_3C30A0(s->secure);
    if (s->packet)
        sub_3ABC50(s->packet);
    if (s->out)
        sub_3ABC50(s->out);
    sub_3ABC50(s);
}

int sub_3BAAC0(FeslStream *s)
{
    if (s->secure) {
        sub_3C30A0(s->secure);
        s->secure = 0;
    }
    if (s->out) {
        sub_3ABC50(s->out);
        s->out = 0;
    }
    s->state = STREAM_CLOSED;
    return 0;
}

void sub_3BAB00(FeslStream *s, int on)
{
    s->ssl = on == 1;
}

void sub_3BAB20(FeslStream *s)
{
    struct sockaddr_in address;
    FeslSecure *made;
    int size;

    if (s->state == STREAM_OPEN && s->secure == 0) {
        PUT_NEWS(s, -1, 0xFEFEFEFE);
        s->state = STREAM_CLOSED;
    }
    if (s->state == STREAM_CLOSED && s->out) {
        s->state = STREAM_CONNECT;
        s->retry = 0;
    }
    if (s->state == STREAM_ACCEPT) {
        size = sizeof(address);
        made = sub_3C30C0(s->secure, 0, (struct sockaddr *)&address, &size);
        if (made == 0)
            return;
        sub_3C30A0(s->secure);
        s->secure = made;
        s->state = STREAM_OPEN;
        s->outDone = 0;
        PUT_NEWS(s, -1, -1);
    }
    if (s->state == STREAM_CONNECT) {
        if (sub_3C0CC0() > s->retry) {
            if (s->secure)
                sub_3C30A0(s->secure);
            s->secure = sub_3C3070();
            if (s->secure == 0)
                return;
            if (sub_3C3150(s->secure, s->ssl != 0, s->host, sub_3BD320(s->remote.sin_addr.s_addr), sub_3BD300(s->remote.sin_port)) < 0)
                return;
            s->retry = sub_3C0CC0() + 30000;
            sub_3C3BD0(&s->crypt, 0);
        }
        if (s->secure == 0)
            return;
        sub_3C32F0(s->secure);
        if (sub_3C3B40(s->secure, FESL_TAG('s', 't', 'a', 't'), 0, 0) <= 0)
            return;
        if (s->remote.sin_addr.s_addr == 0)
            sub_3C3B40(s->secure, FESL_TAG('p', 'e', 'e', 'r'), &s->remote, sizeof(s->remote));
        if (sub_3C3B40(s->secure, FESL_TAG('b', 'i', 'n', 'd'), &address, sizeof(address)) == 0) {
            s->localAddress = sub_3BD320(address.sin_addr.s_addr);
            s->localPort = sub_3BD300(address.sin_port);
        }
        s->state = STREAM_OPEN;
        s->outDone = 0;
        PUT_NEWS(s, -1, -1);
    }
    if (s->secure == 0)
        return;
    sub_3C32F0(s->secure);
    if (s->out && s->outDone != s->outSize) {
        size = sub_3C39B0(s->secure, s->out + s->outDone, s->outSize - s->outDone);
        if (size < 0) {
            sub_3C30A0(s->secure);
            s->secure = 0;
            return;
        }
        if (size > 0)
            s->outDone += size;
        if (s->outDone == s->outSize) {
            sub_3ABC50(s->out);
            s->out = 0;
        }
    }
    if (s->packet == 0) {
        if (s->inSize == s->inDone) {
            s->inSize = HEAD_SIZE;
            s->inDone = 0;
        }
        size = sub_3C3A30(s->secure, s->head + s->inDone, s->inSize - s->inDone);
        if (size < 0) {
            sub_3C30A0(s->secure);
            s->secure = 0;
            return;
        }
        if (size > 0)
            s->inDone += size;
        if (s->inDone == s->inSize) {
            unsigned char *head = (unsigned char *)s->head;

            sub_3C3C20(&s->crypt, head, HEAD_SIZE);
            s->inSize = NET_GET(head + 8);
            if (s->inSize < HEAD_SIZE || s->inSize > PACKET_MOST) {
                sub_3C30A0(s->secure);
                s->secure = 0;
                return;
            }
            s->packet = sub_3ABC20(s->inSize + 1);
            if (s->packet == 0) {
                sub_3C30A0(s->secure);
                s->secure = 0;
                return;
            }
            memcpy(s->packet, head, s->inDone);
            if (s->inDone == s->inSize && s->out && s->outDone == s->outSize) {
                sub_3ABC50(s->out);
                s->out = 0;
            }
        }
    }
    if (s->packet && s->inDone < s->inSize) {
        size = sub_3C3A30(s->secure, s->packet + s->inDone, s->inSize - s->inDone);
        if (size < 0) {
            sub_3C30A0(s->secure);
            s->secure = 0;
            return;
        }
        if (size > 0)
            s->inDone += size;
        if (s->inDone == s->inSize) {
            sub_3C3C20(&s->crypt, (unsigned char *)s->packet + HEAD_SIZE, s->inDone - HEAD_SIZE);
            if (sub_3C3C50(&s->crypt, (unsigned char *)s->packet, s->inSize) < 0) {
                sub_3C30A0(s->secure);
                s->secure = 0;
                return;
            }
            s->inSize = s->inDone = sub_3C3CD0(&s->crypt, s->inSize);
        }
        if (s->inDone == s->inSize && s->out && s->outDone == s->outSize) {
            sub_3ABC50(s->out);
            s->out = 0;
        }
    }
}

int sub_3BB040(FeslStream *s, int kind, int flags, const char *data, int size)
{
    int total;
    char *packet;

    sub_3BAB20(s);
    if (size < 0)
        size = strlen(data) + 1;
    total = sub_3C3D00(&s->crypt, size + HEAD_SIZE);
    if (sub_3BA930(s, total, PACKET_MOST) < total)
        return -1;
    packet = s->out + s->outSize;
    if (size > 0)
        memcpy(packet + HEAD_SIZE, data, size);
    s->outSize += total;
    NET_PUT(packet + 8, total);
    NET_PUT(packet, kind);
    NET_PUT(packet + 4, flags);
    sub_3C3D20(&s->crypt, (unsigned char *)packet, total);
    sub_3C3D80(&s->crypt, (unsigned char *)packet, total);
    if (kind == FESL_TAG('@', 't', 'i', 'c'))
        s->hasTicket = 0;
    sub_3BAB20(s);
    return 0;
}

/* the packet that has come, it stays; the length of its text, -1 = none. The text gets a 0 at its end */
int sub_3BB160(FeslStream *s, int *kind, int *code, char **text)
{
    int size;
    char *packet, *from;
    if (s->packet == 0 || s->inDone != s->inSize) {
        if (kind == 0 && code == 0 && text == 0)
            return -1;
        sub_3BAB20(s);
        if (s->packet == 0 || s->inDone != s->inSize)
            return -1;
    }
    size = s->inSize - HEAD_SIZE;
    from = s->packet + HEAD_SIZE;
    packet = s->packet;
    if (size < 1)
        from = "";
    else
        from[size] = 0;
    if (kind)
        *kind = NET_GET((unsigned char *)packet);
    if (code)
        *code = NET_GET((unsigned char *)packet + 4);
    if (text)
        *text = from;
    return size;
}

/* takes the packet that has come; its length without the head, or less than 0 */
int sub_3BB220(FeslStream *s, int *kind, int *code, char *out, int max)
{
    int size = sub_3BB160(s, kind, code, 0);

    if (size >= 0) {
        if (max > size)
            max = size;
        if (out)
            memcpy(out, s->packet + 12, max);
        sub_3ABC50(s->packet);
        s->packet = 0;
    }
    return size;
}

int sub_3BB290(FeslStream *s, const char *host, unsigned long ip, int port)
{
    char key[32];
    char text[52];

    if (s->secure)
        return -1;
    if (s->packet) {
        sub_3ABC50(s->packet);
        s->packet = 0;
    }
    memset(&s->remote, 0, sizeof(s->remote));
    s->remote.sin_family = AF_INET;
    s->remote.sin_addr.s_addr = sub_3BD2D0(ip);
    s->remote.sin_port = sub_3BD2B0((unsigned short)port);
    if (host) {
        strncpy(s->host, host, sizeof(s->host) - 1);
        s->host[sizeof(s->host) - 1] = 0;
    } else {
        memset(s->host, 0, sizeof(s->host));
    }
    s->state = STREAM_CONNECT;
    s->retry = 0;
    s->ssl = 0;
    if (s->hasTicket) {
        if (sub_3C3B90(&s->ticket, key, text) > 0) {
            sub_3BB040(s, FESL_TAG('?', 't', 'i', 'c'), 0, text, sizeof(text));
            sub_3C3BD0(&s->crypt, key);
        } else {
            s->hasTicket = 0;
        }
    }
    return 0;
}
