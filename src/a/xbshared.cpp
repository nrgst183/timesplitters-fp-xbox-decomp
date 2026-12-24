/* 0x02E280-0x02F32C: the socket of a match, "d:/build/game/net/xbShared.cpp" */
#include <string.h>
#include <xtl.h>

extern "C" {
#include "net.h"
#include "game.h"
#include "system.h"

extern int dword_666040[MAX_CLIENTS];           /* the machine has an address */
extern XNADDR dword_665930[MAX_CLIENTS];
extern int dword_665FC0[MAX_CLIENTS];           /* its connection is to be measured */
extern SOCKADDR_IN dword_666488[MAX_CLIENTS];
extern SOCKADDR_IN dword_665FB0;                /* our own port */
extern XNKID dword_666588;                      /* the session */
extern XNKEY dword_6865FC;
extern XNADDR dword_686658;
extern XNQOS *dword_666080;
extern int dword_68667C;                        /* connections that are measured */
extern int dword_686648;                        /* the key is registered */
extern int dword_686640, dword_686644;          /* the socket is open; 0x686644: (unknown) */
extern SOCKET dword_665900;

/* what the host sends to itself: 256 packets round robin */
extern int dword_666088[256];                   /* size, -1 = free */
extern int dword_665BB0[256];                   /* sender */
extern char dword_6665E8[256][512];
extern int dword_68664C, dword_686650;          /* next to read, next to write */

/* the parts of XSESSION_INFO that count; a copy of a found match */
typedef struct FoundMatch { int unk00[15]; XNKID id; XNKEY key; } FoundMatch;     /* 84 bytes */
extern FoundMatch dword_666590;

#pragma pack(push, 1)
typedef struct Datagram { unsigned short size; char data[1022]; } Datagram;     /* size: of the encrypted part */
#pragma pack(pop)
typedef struct DatagramIn { unsigned short size; char data[510]; } DatagramIn;  /* one that arrives */
extern Datagram word_686680;
extern DatagramIn dword_686A80;
extern struct { int magic; char data[1020]; } dword_686C80;

/* the request to join, sent again by sub_2F110, and the answers to it */
typedef struct Beacon { int kind, unk04, unk08, players, unk10; char text[32]; } Beacon;     /* 52 bytes */

extern int dword_665928;                        /* ticks until it is sent again */
extern int dword_666000[MAX_CLIENTS];           /* something came from it (guess) */
extern float dword_665B70[MAX_CLIENTS];         /* time since then (guess) */
extern int dword_4BFC28, dword_686654;          /* a frame; packets of others since then */
extern int dword_76B13C, dword_7787FC;

int  sub_355FE0(int players);
void sub_356020(int client, int address, int numPlayers);
void sub_33E10(int id, char *text, int player);
int  sub_32000(OnlineId *id);
void sub_2FDE0(char *data, int player, int size);
int  sub_2E4B0(IN_ADDR *address);

void sub_2E280(void)
{
    int i;

    if (dword_686648) {
        XNetQosListen(&dword_666588, 0, 0, 0, 16);
        XNetUnregisterKey(&dword_666588);
        dword_686648 = 0;
    }
    memset(dword_666088, 0xFF, sizeof(dword_666088));
    for (i = 0; i < MAX_CLIENTS; i++) {
        dword_666040[i] = 0;
        dword_666488[i].sin_addr.s_addr = 0;
    }
    closesocket(dword_665900);
    dword_68664C = 0;
    dword_686650 = 0;
    dword_686640 = 0;
    dword_686644 = 0;
}

/* a machine that cannot be reached: after 50 times it is taken out, or we leave */
int sub_2E390(int player)
{
    if (WSAGetLastError() != WSAEHOSTUNREACH)
        return 0;
    if (++dword_774180[player].unk304 > 50) {
        if (netIsHost()) {
            sub_35BEF0(&dword_774180[player], 0);
            return 1;
        }
        if (dword_686644) {
            sub_35BEF0(&dword_774180[player], 0);
            return 1;
        }
        sub_356BB0("d:/build/game/net/xbShared.cpp", 462, 1);
    }
    return 1;
}

/* the next packet from ourselves */
int sub_2E420(int *player, void *data, int *size)
{
    if (dword_666088[dword_68664C] != -1) {
        memcpy(data, dword_6665E8[dword_68664C], dword_666088[dword_68664C]);
        *player = dword_665BB0[dword_68664C];
        *size = dword_666088[dword_68664C];
        dword_666088[dword_68664C] = -1;
        dword_68664C = (dword_68664C + 1) & 255;
        return 1;
    }
    return 0;
}

/* the machine with an address, or -1 */
int sub_2E4B0(IN_ADDR *address)
{
    int i;

    for (i = 0; i < MAX_CLIENTS; i++) {
        if (dword_666040[i]) {
            int difference = memcmp(address, &dword_666488[i].sin_addr, sizeof(IN_ADDR));
            if (difference == 0)
                return i;
        }
    }
    return -1;
}

/* is the network cable plugged in? */
int sub_2E500(void) { return XNetGetEthernetLinkStatus() != 0; }

XNADDR *sub_2E530(int player)
{
    if (dword_666040[player]) {
        XNetInAddrToXnAddr(dword_666488[player].sin_addr, &dword_665930[player], 0);
        return &dword_665930[player];
    }
    return &dword_686658;
}

void sub_2E570(int player, XNADDR *address)
{
    dword_665930[player] = *address;
    dword_666488[player].sin_family = AF_INET;
    dword_666488[player].sin_port = htons(1000);
    XNetXnAddrToInAddr(&dword_665930[player], &dword_666588, &dword_666488[player].sin_addr);
    dword_666040[player] = 1;
}

/* the same, and its connection will be measured */
void sub_2E5D0(int player, XNADDR *address)
{
    if (onlineIsLive() || player) {
        dword_665930[player] = *address;
        dword_665FC0[player] = 1;
        dword_666488[player].sin_family = AF_INET;
        dword_666488[player].sin_port = htons(1000);
        XNetXnAddrToInAddr(&dword_665930[player], &dword_666588, &dword_666488[player].sin_addr);
        dword_666040[player] = 1;
    }
}

/* starts measuring */
int sub_2E650(void)
{
    const XNADDR *addresses[MAX_CLIENTS];
    const XNKID *ids[MAX_CLIENTS];
    const XNKEY *keys[MAX_CLIENTS];
    int i, n = 0;

    for (i = 0; i < MAX_CLIENTS; i++) {
        if (dword_665FC0[i]) {
            addresses[n] = &dword_665930[i];
            ids[n] = &dword_666588;
            keys[n] = &dword_6865FC;
            n++;
        }
    }
    dword_68667C = n;
    return XNetQosLookup(n, addresses, ids, keys, 0, 0, 0, 8, 0, 0, 0, &dword_666080);
}

/* 0: still measuring, 1: all can be reached, 2: not all */
int sub_2E720(void)
{
    int i, n = 0;

    if (dword_666080->cxnqosPending > 0)
        return 0;
    for (i = 0; i < dword_68667C; i++) {
        if (dword_666080->axnqosinfo[i].cProbesRecv)
            n++;
    }
    if (n == dword_68667C) {
        n = 0;
        for (i = 0; n < dword_68667C; i++) {
            if (dword_665FC0[i]) {
                dword_666488[i].sin_port = htons(1000);
                XNetXnAddrToInAddr(&dword_665930[i], &dword_666588, &dword_666488[i].sin_addr);
                dword_666040[i] = 1;
                n++;
            }
        }
        dword_68667C = 0;
        return 1;
    }
    dword_68667C = 0;
    return 2;
}

int sub_2E7E0(void)
{
    memset(dword_665930, 0, sizeof(dword_665930));
    memset(dword_665FC0, 0, sizeof(dword_665FC0));
    return XNetQosRelease(dword_666080);
}

void sub_2E810(FoundMatch *match)
{
    if (match) {
        dword_666590 = *match;
        dword_666588 = match->id;
        dword_6865FC = match->key;
    }
}

void sub_2E870(void)
{
    int i;

    if (!onlineIsLive() && dword_774028) {
        XNetRegisterKey(&dword_666588, &dword_6865FC);
        dword_686648 = 1;
        for (i = 0; i < MAX_CLIENTS; i++) {
            if (i != dword_774028->index && dword_666040[i])
                XNetXnAddrToInAddr(&dword_665930[i], &dword_666588, &dword_666488[i].sin_addr);
        }
    }
}

void sub_2E8E0(void)
{
    unsigned long on = 1;

    if (dword_686640)
        sub_2E280();
    dword_665900 = socket(AF_INET, SOCK_DGRAM, IPPROTO_VDP);
    dword_665FB0.sin_family = AF_INET;
    dword_665FB0.sin_addr.s_addr = 0;
    dword_665FB0.sin_port = htons(1000);
    bind(dword_665900, (SOCKADDR *)&dword_665FB0, sizeof(dword_665FB0));
    ioctlsocket(dword_665900, FIONBIO, &on);
    memset(dword_666088, 0xFF, sizeof(dword_666088));
    dword_686640 = 1;
}

/* sends data (encrypted) and behind it voice (not encrypted) */
int sub_2E980(void *data, int size, SOCKADDR_IN *to, void *voice, int voiceSize)
{
    int total, sent;

    memcpy(word_686680.data, data, size);
    word_686680.size = size;
    if (voice)
        memcpy(word_686680.data + size, voice, voiceSize);
    else
        voiceSize = 0;
    total = size + voiceSize + 2;
    sent = sendto(dword_665900, (char *)&word_686680, total, 0, (SOCKADDR *)to, sizeof(*to));
    if (sent != total && WSAGetLastError() != WSAEWOULDBLOCK && size > 0)
        sub_2E390(sub_2E4B0(&to->sin_addr));
    return sent;
}

/* takes a packet: its size, 0 when there is none, -1 when only voice came */
int sub_2EA20(void *data, int size, SOCKADDR_IN *from)
{
    int length = sizeof(*from);
    int got = recvfrom(dword_665900, (char *)&dword_686A80, 512, 0, (SOCKADDR *)from, &length);

    if (got >= 0) {
        int n = dword_686A80.size;
        memcpy(data, dword_686A80.data, n > size ? n : size);
        got -= 2;
        if (got > n) {
            int voice = got - n;
            sub_2FDE0(dword_686A80.data + n, sub_2E4B0(&from->sin_addr), voice);
            got -= voice;
            if (got <= 4)
                return -1;
        }
        if (n >= 0)
            return n;
    }
    if (WSAGetLastError() != WSAEWOULDBLOCK)
        sub_2E390(sub_2E4B0(&from->sin_addr));
    return 0;
}

/* takes one packet and does what it says, or keeps it for sub_2F000; false when there was none */
int sub_2EBC0(void)
{
    SOCKADDR_IN from;
    int magic;
    Beacon reply;
    union { Beacon m; char data[300]; } packet;
    int size, known, client;

    if (dword_7497A8 != dword_4BFC28)
        dword_686654 = 0;
    if (dword_686640) {
        size = sub_2EA20(&packet, sizeof(packet), &from);
        if (size < 4 || size > 512)
            return size == -1;
        known = sub_2E4B0(&from.sin_addr);
        if (known != -1) {
            dword_666000[known] = 1;
            dword_665B70[known] = 0.0f;
        }
        switch (packet.m.kind) {
        case 0x98525928:
            if (known != -1) {
                magic = 0x11112234;
                sub_2E980(&magic, sizeof(magic), &dword_666488[known], 0, 0);
            }
            break;
        case 0xDEADB33F:
            if (dword_666088[dword_686650] == -1 && known != -1) {
                dword_686654++;
                if (dword_7DE30C == 7 || dword_686654 < 256) {
                    dword_665BB0[dword_686650] = known;
                    dword_666088[dword_686650] = size - 4;
                    memcpy(dword_6665E8[dword_686650], &packet.m.unk04, size - 4);
                    dword_686650 = (dword_686650 + 1) & 255;
                }
            }
            break;
        case -12:
            dword_666488[dword_774040.client] = from;
            dword_666040[dword_774040.client] = 1;
            dword_686644 = 1;
            dword_665928 = 0;
            dword_76B13C = 0;
            dword_7787FC = 6;
            break;
        case -11:
            client = packet.m.unk04;
            reply.kind = -12;
            if (packet.m.unk10 != -1)
                sub_33E10(packet.m.unk10, packet.m.text, client);
            from.sin_port = htons(1000);
            memset(&dword_666488[0], 0, sizeof(dword_666488[0]));
            dword_666488[client] = from;
            dword_666040[client] = 1;
            dword_665B70[client] = 0.0f;
            dword_666000[client] = 1;
            dword_774180[client].flags |= 0x40;
            sub_2E980(&reply, sizeof(reply), &from, 0, 0);
            break;
        case -10:
            dword_665928 = 0;
            sub_356BB0("d:/build/game/net/xbShared.cpp", 782, 1);
            break;
        case -9:
            client = packet.m.unk04;
            dword_665928 = 0;
            if (dword_774180[dword_774040.client].state < 3) {
                int host = packet.m.unk08;
                memset(&dword_666488[0], 0, sizeof(dword_666488[0]));
                dword_666488[host] = from;
                dword_774040.client = host;
                dword_686644 = 1;
                sub_356020(host, host, packet.m.players);
                dword_774180[dword_774040.client].state = 3;
                sub_356020(client, client, dword_5236C4);
                dword_774180[client].state = 1;
                dword_774028 = &dword_774180[client];
                dword_666040[dword_774040.client] = 1;
            }
            break;
        case -8:
            if (known == -1) {
                client = sub_355FE0(packet.m.players);
                if (client >= 0) {
                    sub_356020(client, client, packet.m.players);
                    dword_774180[client].state = 1;
                }
            } else {
                client = known;
            }
            if (client >= 0) {
                reply.kind = -9;
                reply.unk04 = client;
                reply.unk08 = dword_774040.client;
                reply.players = dword_5236C4;
                if (packet.m.unk10 != -1)
                    sub_33E10(packet.m.unk10, packet.m.text, client);
                from.sin_port = htons(1000);
                dword_666488[client] = from;
                dword_666040[client] = 1;
                dword_665B70[client] = 0.0f;
                dword_666000[client] = 1;
                sub_2E980(&reply, sizeof(reply), &from, 0, 0);
            } else {
                reply.kind = -10;
                from.sin_port = htons(1000);
                sub_2E980(&reply, sizeof(reply), &from, 0, 0);
            }
            break;
        }
        return 1;
    }
    return 0;
}

/* sends a packet to a machine; the host's own ones do not go through the network */
int sub_2EAF0(int player, void *data, int size)
{
    if (dword_666040[player]) {
        if (netIsHost() && player == dword_774040.client) {
            if (dword_666088[dword_686650] == -1) {
                dword_665BB0[dword_686650] = dword_774040.client;
                dword_666088[dword_686650] = size;
                memcpy(dword_6665E8[dword_686650], data, size);
                dword_686650 = (dword_686650 + 1) & 255;
                return size;
            }
        } else {
            memcpy(dword_686C80.data, data, size);
            dword_686C80.magic = 0xDEADB33F;
            return sub_2E980(&dword_686C80, size + 4, &dword_666488[player], 0, 0);
        }
    }
    return 0;
}

/* sends voice to a machine whose first player we listen to(?) */
void sub_2F0B0(int player, void *data, int size)
{
    if (dword_666040[player] && !sub_32000(sub_35E220(dword_774180[player].players[0]->index)))
        sub_2E980(0, 0, &dword_666488[player], data, size);
}

extern Beacon dword_68660C;
extern SOCKADDR_IN dword_6865EC;
extern IN_ADDR dword_6865E8;                    /* address of the host */

#define BEACON_SIZE (sizeof(short) + sizeof(Beacon))    /* 54 bytes */

/* sends the record again, every two seconds */
void sub_2F110(void)
{
    if (dword_665928 > 0) {
        dword_665928--;
        if (dword_665928 == 0) {
            *(Beacon *)word_686680.data = dword_68660C;
            word_686680.size = sizeof(Beacon);
            if (sendto(dword_665900, (char *)&word_686680, BEACON_SIZE, 0, (struct sockaddr *)&dword_6865EC, sizeof(dword_6865EC)) != BEACON_SIZE
                && WSAGetLastError() != 10035)
                sub_2E390(sub_2E4B0(&dword_6865EC.sin_addr));
            dword_665928 = dword_4E8CEC * 2;
        }
    }
}

void sub_2F190(int a, char *text)
{
    memset(&dword_68660C, 0, sizeof(dword_68660C));
    memset(&dword_6865EC, 0, sizeof(dword_6865EC));
    dword_68660C.kind = -8;
    dword_68660C.players = dword_5236C4;
    if (text) {
        dword_68660C.unk10 = a;
        strcpy(dword_68660C.text, text);
    } else {
        dword_68660C.unk10 = -1;
        memset(dword_68660C.text, 0, sizeof(dword_68660C.text));
    }
    dword_6865EC.sin_family = AF_INET;
    dword_6865EC.sin_addr = dword_6865E8;
    dword_6865EC.sin_port = htons(1000);
    dword_666488[0] = dword_6865EC;
    dword_665928 = dword_4E8CEC * 2;
    *(Beacon *)word_686680.data = dword_68660C;
    word_686680.size = sizeof(Beacon);
    if (sendto(dword_665900, (char *)&word_686680, sizeof(Beacon) + 2, 0, (SOCKADDR *)&dword_6865EC, sizeof(dword_6865EC)) != sizeof(Beacon) + 2 && WSAGetLastError() != WSAEWOULDBLOCK)
        sub_2E390(sub_2E4B0(&dword_6865EC.sin_addr));
}

/* address: the first number in the highest byte */
void sub_2F2F0(unsigned int address, int a, char *text)
{
    dword_6865E8.S_un.S_un_b.s_b1 = (unsigned char)(address >> 24);
    dword_6865E8.S_un.S_un_b.s_b2 = (unsigned char)(address >> 16);
    dword_6865E8.S_un.S_un_b.s_b3 = (unsigned char)(address >> 8);
    dword_6865E8.S_un.S_un_b.s_b4 = (unsigned char)address;
    sub_2F190(a, text);
}

}
