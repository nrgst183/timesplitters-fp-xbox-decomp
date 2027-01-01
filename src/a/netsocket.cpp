/* flags: /GX */
/* 0x030690-0x0363A0: the socket of a match over the internet, the memory of the network library and the calls it makes when
   something has happened */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <xtl.h>
#include "engine.h"

extern "C" {
#include "net.h"
#include "game.h"
#include "maths.h"
#include "system.h"
#include "text.h"
#include "frontvars.h"

typedef struct FoundMatch FoundMatch;

int  sub_2EBC0(void);
void sub_2F110(void);
void sub_2E810(FoundMatch *match);
void sub_2F2F0(unsigned int address, int a, char *text);
void sub_30A80(void);

extern NetSocket dword_687F00;
extern int dword_688F30;
static NetEngine *dword_687E9C;
static NetLobby *dword_687EE0;
extern NetEngine *dword_68A8C0;
static int dword_687EE8, dword_687EC8, dword_687ED0, dword_687EC0, dword_687ECC, dword_687EE4;
extern int dword_68A368[];
static int dword_687EC4, dword_687ED4, dword_687ED8, dword_687EBC;
extern int dword_4E8CEC;
static NetMatch *dword_687EDC;                  /* the one we are in */

extern XNKID  dword_687E5C;
extern XNKEY  dword_687E64;
extern XNADDR dword_687E78;                     /* the host */
extern int    dword_687EA0[4];                  /* cleared with it: a sockaddr_in(?) */

/* the memory of the network library: one block, cut up */
typedef struct NetRec { int flags; char *start; int size; struct NetRec *previous, *next; } NetRec;     /* 20 bytes; 1 = record in use, 2 = free */
static char   *dword_687EB0, *dword_687EB8;     /* the block; from a multiple of 16 */
extern NetRec *dword_687EB4, *dword_687EF0, *dword_687EF4;      /* the 500 records; first and last(?) of the list */
NetRec *sub_31040(void);
void sub_31070(void);
void *memExtraAlloc(int size);
int  memExtraFree(void *block);
void sub_389B0(int);                            /* empty */
}


void NetSocket::open(int first, int tries)
{
    unsigned long on = 1;

    socket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ((struct sockaddr_in *)address)->sin_family = AF_INET;
    ((struct sockaddr_in *)address)->sin_addr.s_addr = 0;
    port = first;
    while (tries > 0) {
        ((struct sockaddr_in *)address)->sin_port = htons(first);
        bind(socket, (struct sockaddr *)address, sizeof(address));
        first++;
        tries--;
    }
    ioctlsocket(socket, FIONBIO, &on);
}

void NetSocket::close() { closesocket(socket); }
int  NetSocket::getPort() { return port; }

#define PUT32(p, v) ((p)[0] = (unsigned char)((v) >> 24), (p)[1] = (unsigned char)((v) >> 16), (p)[2] = (unsigned char)((v) >> 8), (p)[3] = (unsigned char)(v))

int NetSocket::send(NetMessage *m)
{
    struct sockaddr_in to;
    unsigned long ip = m->address->ip;
    unsigned char buf[255] = "";
    int to_port = m->address->port;

    to.sin_family = AF_INET;
    to.sin_addr.s_addr = htonl(ip);
    to.sin_port = htons(to_port);
    buf[0] = 0xFF;
    buf[1] = 0xFF;
    buf[2] = 0xFF;
    buf[3] = 0xFF;
    PUT32(buf + 4, m->size);
    PUT32(buf + 8, m->kind);
    PUT32(buf + 12, m->target);
    memcpy(buf + 16, m->data, m->size);
    return sendto(socket, (char *)buf, m->size + 16, 0, (struct sockaddr *)&to, sizeof(to));
}

/* the highest byte comes first. The body is a guess: it gives the original's code at the three uses below, one expression does not */
inline int get32(unsigned char *p)
{
    int v = p[0];

    v = (v << 8) | p[1];
    v = (v << 8) | p[2];
    v = (v << 8) | p[3];
    return v;
}

/* takes a packet apart and hands it on. NetMessage m has no buffer: the memset of length 0 in its constructor is seen in the original (0x308AD, 0x308AF) */
void NetSocket::receive(FeslAddress *from, unsigned char *p, int length)
{
    NetMessage m;

    if (length < 16)
        return;
    m.address = from;
    m.size = get32(p + 4);
    m.kind = get32(p + 8);
    m.target = get32(p + 12);
    p += 16;
    m.data = (char *)p;
    switch (m.kind) {
    case 0x47524551:            /* "GREQ" */
        onJoin(&m, joinArg);
        break;
    case 0x47524553:            /* "GRES" */
        onAnswer(&m, answerArg);
        break;
    }
}

extern "C" {

/* a player has left. EngineId as the type of the parameter of left is a guess */
void sub_30990(int player)
{
    if (player == dword_774040.client)
        dword_687EE8 = 1;
    if (netIsHost()) {
        if (sub_352880() && dword_68A8C0) {
            if (dword_68A8C0->settings()) {
                EngineId id;

                id.value = dword_68A368[player];
                dword_68A8C0->left(id);
            }
        } else if (dword_687E9C) {
            if (dword_687E9C->settings()) {
                EngineId id;

                id.value = dword_68A368[player];
                dword_687E9C->left(id);
            }
        }
    }
}

int sub_30A10(void) { return dword_687EC0; }

void sub_30A20(void)
{
    dword_687EE8 = 0;
    dword_687E9C->login(byte_4766D8, byte_4766D8);
    dword_687E9C->askLobbies(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

int sub_30A70(void) { return dword_687ECC; }

/* the first room that can be entered */
void sub_30A80(void)
{
    int n = dword_687E9C->numLobbies();
    int i;

    for (i = 0; i < n; i++) {
        NetLobby *lobby = dword_687E9C->lobby(i);
        if (!lobby->online()) {
            dword_687EE0 = lobby;
            sub_3AA340()->print(0, "!!! Using lobby %s\n", lobby->name());
            break;
        }
    }
    dword_687EC8 = 0;
    if (dword_687EE0)
        dword_687EE0->search(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0);
}

void sub_30B20(NetSettings *match)
{
    char text[52];
    NetSettingsList *list = dword_687E9C->settings();

    if (list) {
        sprintf(text, "%d", match->stage);
        list->set("levelNum", text);
        sprintf(text, "%d", match->rules);
        list->set("gameType", text);
        sprintf(text, "%d", match->numPlayers);
        list->set("numPlayers", text);
        dword_687E9C->publish();
    }
}

void sub_30BD0(void)
{
    if (dword_687EE0 && dword_688F30 < 0) {
        dword_688F30 = dword_4E8CEC * 4;
        dword_687EE0->search(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0);
    }
}

#define SEARCH() (dword_687EE0->search(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0), dword_688F30 = dword_4E8CEC * 4)

/* the matches in the room; how many */
int sub_30C20(NetSettings *found)
{
    int i, n;

    if (!dword_687EE0) {
        sub_30A80();
        return 0;
    }
    if (dword_688F30 < 0 && dword_687EE0->numMatches() <= 0)
        SEARCH();
    if (dword_687EC8) {
        n = dword_687EE0->numMatches();
        for (i = 0; i < n; i++) {
            NetMatch *match;
            found[i].id = i;
            match = dword_687EE0->match(i);
            if (match->get("signon"))
                strncpy(found[i].name, match->get("signon"), 30);
            if (match->get("numPlayers"))
                found[i].numPlayers = atoi(match->get("numPlayers"));
            found[i].publicSlots = 16 - found[i].numPlayers;
            if (match->get("gameType"))
                found[i].rules = atoi(match->get("gameType"));
            if (match->get("levelNum"))
                found[i].stage = atoi(match->get("levelNum"));
        }
        if (dword_688F30 < 0 && i <= 0) {
            dword_687EE0->clear();
            SEARCH();
        }
        return i;
    }
    if (dword_688F30 < 0) {
        dword_687EE0->clear();
        SEARCH();
    }
    return 0;
}

/* the host has answered */
void sub_30E30(NetMessage *m, int)
{
    memset(dword_687EA0, 0, sizeof(dword_687EA0));
    memset(&dword_687E78, 0, sizeof(dword_687E78));
    dword_687E5C = ((JoinInfo *)m->data)->id;
    dword_687E64 = ((JoinInfo *)m->data)->key;
    dword_687E78 = ((JoinInfo *)m->data)->address;
}

/* somebody asks to join */
void sub_30EE0(NetMessage *m, int)
{
    char buffer[256];
    NetMessage answer(buffer, sizeof(buffer));
    JoinInfo *info = (JoinInfo *)buffer;

    XNetGetTitleXnAddr(&dword_687E78);
    info->id = dword_687E5C;
    info->key = dword_687E64;
    info->address = dword_687E78;
    answer.kind = 0x47524553;
    answer.address = m->address;
    answer.target = 0x424C4148;
    answer.size = sizeof(JoinInfo);
    dword_687F00.send(&answer);
}

/* open a match with a made-up name */
void sub_30F90(void)
{
    char name[10];
    int i;

    dword_687EC4 = 1;
    dword_687F00.onJoin = sub_30EE0;
    dword_687F00.joinArg = 0;
    EngineId none;
    none.value = 0;
    randSeed(dword_7497A8);
    for (i = 0; i < 9; i++)
        name[i] = syncRand() % 26 + 'a';
    name[9] = 0;
    dword_687E9C->create(none, dword_687EE0->id().value, name, byte_4766D8, 0, 0, 16, 1, 0, 0, 0, 0, 0);
}

int sub_31030(void) { return dword_687ED0; }

NetRec *sub_31040(void)
{
    int i;
    for (i = 0; i < 500; i++)
        if (!(dword_687EB4[i].flags & 1))
            return &dword_687EB4[i];
    return 0;
}

void sub_31070(void)
{
    NetRec *r = sub_31040();

    r->flags = 3;
    r->start = dword_687EB8;
    r->size = 0xD4800;
    r->previous = 0;
    r->next = 0;
    dword_687EF0 = r;
    dword_687EF4 = r;
}

void sub_310D0(void)
{
    dword_687EB0 = (char *)memDebugAlloc(0xD4820);
    dword_687EB4 = (NetRec *)memDebugAlloc(500 * sizeof(NetRec));
    memset(dword_687EB4, 0, 500 * sizeof(NetRec));
    dword_687EB8 = (char *)(((int)dword_687EB0 + 15) & ~15);
    sub_31070();
}

/* the largest free piece; not used in this build */
void sub_31120(void)
{
    NetRec *r;
    int largest = 0;

    for (r = dword_687EF0; r; r = r->next)
        if (r->flags & 2 && r->size > largest)
            largest = r->size;
}

static inline NetRec *findSize(int size)
{
    NetRec *r;
    for (r = dword_687EF0; r; r = r->next)
        if (r->flags & 2 && r->size == size)
            return r;
    return 0;
}

static inline NetRec *findLarger(int size)
{
    NetRec *r;
    for (r = dword_687EF0; r; r = r->next)
        if (r->flags & 2 && r->size > size)
            return r;
    return 0;
}

void *sub_31150(unsigned int size, int kind)
{
    int need;
    NetRec *r;

    if (size < 1024)
        need = (size + 15) & ~15;
    else
        need = (size + 63) & ~63;
    if (g_gameFlags & 0x40 && (kind == 1 || kind == 2 || size > 0x16800))
        return memExtraAlloc(size);
    if (!size) {
        sub_389B0(-1);
        return 0;
    }
    r = findSize(need);
    if (r) {
        r->flags &= ~2;
        sub_31120();
        return r->start;
    }
    r = findLarger(need);
    if (r) {
        int rest = r->size - need;
        r->flags &= ~2;
        if (rest > 1024) {
            NetRec *n = sub_31040();
            n->flags |= 3;
            n->next = r->next;
            n->previous = r;
            r->next = n;
            r->size = need;
            n->size = rest;
            n->start = r->start + need;
        }
        sub_31120();
        return r->start;
    }
    return 0;
}

void sub_31230(void *p)
{
    NetRec *r;

    if (g_gameFlags & 0x40 && memExtraFree(p))
        return;
    for (r = dword_687EF0; r; r = r->next) {
        if (r->start == p) {
            r->flags |= 2;
            break;
        }
    }
    for (r = dword_687EF0; r; r = r->next) {
        NetRec *n = r->next;
        if (!n)
            break;
        if (r->flags & 2 && n->flags & 2) {
            r->size += n->size;
            r->next = n->next;
            n->flags = 0;
            n->start = 0;
            n->size = 0;
            n->previous = 0;
            n->next = 0;
        }
    }
    sub_31120();
}

}

NetSocket::NetSocket()
{
    listener = 0;
    port = 0;
}
NetSocket::~NetSocket() { closesocket(socket); }
int NetSocket::error() { return -1; }

int NetSocket::sendTo(FeslAddress *to, char *data, int size, int)
{
    struct sockaddr_in a;
    unsigned long ip = to->ip;
    int port = to->port;

    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(ip);
    a.sin_port = htons(port);
    int port2 = to->port;
    a.sin_family = AF_INET;
    a.sin_addr.S_un.S_un_b.s_b1 = (unsigned char)(ip >> 24);
    a.sin_addr.S_un.S_un_b.s_b2 = (unsigned char)(ip >> 16);
    a.sin_addr.S_un.S_un_b.s_b3 = (unsigned char)(ip >> 8);
    a.sin_addr.S_un.S_un_b.s_b4 = (unsigned char)ip;
    a.sin_port = htons(port2);       /* set twice */
    return sendto(socket, data, size, 0, (struct sockaddr *)&a, sizeof(a));
}

/* take one packet and hand it on: to the library when it wants it, to us when it starts with 0xFFFFFFFF */
int NetSocket::sub_313D0()
{
    int fromSize = sizeof(struct sockaddr_in);
    FeslAddress from;
    struct sockaddr_in a;
    char *data = buffer;
    int n = recvfrom(socket, data, sizeof(buffer), 0, (struct sockaddr *)&a, &fromSize);

    if (n >= 0) {
        from.ip = ntohl(a.sin_addr.s_addr);
        from.port = ntohs(a.sin_port);
        if (listener->wants(&from, data, n))
            listener->take(&from, data, n);
        else if (n > 4 && data[0] == -1 && data[1] == -1 && data[2] == -1 && data[3] == -1)
            receive(&from, (unsigned char *)data, n);
        else
            listener->take(&from, data, n);
    } else {
        WSAGetLastError();
    }
    return 0;
}

extern "C" {
extern FeslId data_68C5D8;
extern int dword_68C534, dword_756F0C, dword_79094C;
extern AccountListener dword_4C02CC;
extern int dword_68C120, dword_74CF60, g_language;
extern FeslBuffer data_68C53C;
static int dword_68C124;                        /* the cable is in (guess) */
void sub_2E280(void);
int  sub_2E500(void);
void sub_2E870(void);
void frontGoto(struct Menu *menu, int transition);
int  sub_352670(void);
void sub_35EA20(int);
int  sub_373B0(void);
int  sub_373D0(void);
void sub_31AA0(void);
FeslCore *sub_3AB990(void);
void sub_3AB8F0(const char *, const char *, char *, const char *, int, int);
void sub_3AB9A0(void);
void sub_3ABC80(void);
void sub_3ABD10(void *(*alloc)(unsigned int, int), void (*release)(void *));
}

/* The two listeners of the game. A place without a body in this file does nothing; the linker kept one such function for each number of parameters (0x3C4720 one, 0x31780 two,
   0x31550 three), so the table of the original does not say more. The objects and their tables come with the data of the original (config/data_pointers.csv).
   That these are classes is shown by the library: it calls the places with the object in ecx. Names of the PS2 version say the same (docs/REFERENCES.md, a hint); these are ours. */
class LanListener : public EngineListener {      /* matches in the local network: 0x4BFC80, table 0x476710 */
public:
    virtual void v00(int); virtual void v04(int); virtual void v08(int); virtual void v0C(int); virtual void v10(int);
    virtual void v14(int, int count); virtual void v18(int, int); virtual void v1C(int, int count, int error); virtual void v20(int, int);
    virtual void v24(int room, int id); virtual void v28(int room, int id, int who); virtual void v2C(NetJoin *match, int error); virtual void v30(int, int, int);
    virtual void v34(int error); virtual void v38(int); virtual void v3C(int id); virtual void v40(int, int); virtual void v44(int); virtual void v48(int); virtual void v4C(int);
};
class OnlineListener : public EngineListener {      /* matches over the internet: 0x4BFCFC, table 0x476AE0 */
public:
    virtual void v00(int); virtual void v04(int); virtual void v08(int); virtual void v0C(int); virtual void v10(int);
    virtual void v14(int, int count); virtual void v18(int, int); virtual void v1C(int, int count, int error); virtual void v20(int, int);
    virtual void v24(int room, int id); virtual void v28(int room, int id, int who); virtual void v2C(NetJoin *match, int error); virtual void v30(int, int, int);
    virtual void v34(int error); virtual void v38(int); virtual void v3C(int id); virtual void v40(int, int); virtual void v44(int); virtual void v48(int); virtual void v4C(int);
};

extern "C" {

void LanListener::v00(int) { dword_687EC0 = 1; }      /* 0x031510 */
void LanListener::v08(int) { dword_687ECC = 1; }      /* 0x031520 */
void LanListener::v14(int, int) { dword_687EC8 = 1; dword_688F30 = -1; }      /* 0x031530 */
void LanListener::v1C(int, int, int) { }      /* 0x031550 */

}

void LanListener::v2C(NetJoin *match, int error)      /* 0x031560 */
{
    if (error) {
        dword_76B1A4 = 0;
        dword_687EDC = 0;
        return;
    }
    if (match->state() == 5) {
        dword_687ED4 = 1;
        dword_687EDC = dword_687EE0->matchById(match->matchId().value);
        NetSettingsList *list = dword_687E9C->settings();
        if (list == 0) {
            FeslAddress *host;
            sub_2E810(match->found());
            host = match->address();
            FeslAddress a;
            if (host && !host->type) {
                a.ip = host->ip;
                a.port = host->port;
                unsigned long ip = a.ip;
                int id = match->playerId().value;
                sub_2F2F0(ip, id, match->ticket());
            }
        }
    }
}

extern "C" {

void LanListener::v30(int, int, int) { dword_687EE4 = 1; }      /* 0x031680 */

void LanListener::v34(int)      /* 0x031690 */
{
    char text[52];
    NetSettingsList *list = dword_687E9C->settings();

    list->set("signon", netPlayerName(0));
    sprintf(text, "%d", frontVars.setup.stage);
    list->set("levelNum", text);
    sprintf(text, "%d", frontVars.setup.rules);
    list->set("gameType", text);
    sprintf(text, "%d", dword_5236C4);
    list->set("numPlayers", text);
    dword_687E9C->publish();
    dword_687ED0 = 1;
}

void LanListener::v3C(int id) { dword_687E9C->answer(id, 1, 0); }      /* 0x031760 */

void LanListener::v40(int, int) { }      /* 0x031780 */

extern FeslCore *dword_687E74;
extern const char *dword_4BFC70[4];
extern LanListener dword_4BFC80;
void sub_2E8E0(void);

/* start the library, and the matches in the local network */
void sub_31790(void)
{
    dword_687EBC = 0;
    dword_687EC0 = 0;
    dword_687EC4 = 0;
    dword_687EC8 = 0;
    dword_687ECC = 0;
    sub_3ABD10(sub_31150, sub_31230);
    data_68C5D8.sub_3ABA60("-syslink -maxkey=16");
    sub_3AB8F0("tsfp", "1234567", "en_US", "1.0", 1, 0);
    dword_687E74 = sub_3AB990();
    dword_687E9C = dword_687E74->sub_3AA740();
    sub_3AA340()->listen(0, sub_389B0);
    dword_687E9C->setMatchNames(dword_4BFC70, 4);
    dword_687E9C->setListener(&dword_4BFC80);
    dword_687F00.open(3000, 1);
    dword_687E9C->setPort(dword_687F00.port);
    dword_687F00.listener = dword_687E74->sub_3AAC70();
    dword_687E9C->start(0, 1, &dword_687F00);
    sub_2E8E0();
    dword_687EBC = 1;
}

/* leave the room and close everything down */
void sub_318A0(void)
{
    if (dword_687EE0 && dword_687EDC) {
        dword_687EE4 = 0;
        dword_687E9C->leave(dword_687EE0->id().value, dword_687EDC->id().value);
        while (!dword_687EE4) {
            dword_687E74->sub_3AADE0();
            dword_687F00.sub_313D0();
            sub_3ABD20()->wait(100);
        }
    }
    dword_687EE8 = 0;
    dword_687EE4 = 0;
    dword_687EBC = 0;
    dword_687EC0 = 0;
    dword_687EC4 = 0;
    dword_687EC8 = 0;
    dword_687ECC = 0;
    dword_687EE0 = 0;
    dword_687EDC = 0;
    dword_687E9C = 0;
    sub_3AA340()->listen(0, 0);
    dword_687F00.listener = 0;
    closesocket(dword_687F00.socket);
    dword_687E74->sub_3AAB10();
    sub_3AB9A0();
    sub_2E280();
    XNetCleanup();
    data_68C5D8.sub_3ABA90(0);
    sub_3ABC80();
    sub_3ABC80();
}

void sub_319C0(void)
{
    if (dword_687EBC) {
        dword_687E74->sub_3AADE0();
        dword_687F00.sub_313D0();
        while (sub_2EBC0())
            ;
        sub_2F110();
    }
}

void sub_319F0(int i)
{
    dword_687F00.onAnswer = sub_30E30;
    dword_687F00.answerArg = 0;
    dword_687ED8 = 0;
    dword_687EDC = dword_687EE0->match(i);
    NetLobby *lobby = dword_687EE0;
    dword_687E9C->join(lobby->id().value, dword_687EDC->id().value);
}

}

/* 0x034920-0x0363A0: matches over the internet: opening one, looking for one and joining it. The engine calls the functions with __stdcall */

extern "C" {
extern int dword_7613F0;

void sub_1CBD00(void);
void sub_2E810(FoundMatch *match);
void sub_2E8E0(void);
void sub_2F2F0(unsigned int address, int a, char *text);
void sub_352850(int);
int  sub_352890(void);
void sub_3529A0(void);
void sub_359200(unsigned char value);
void sub_35E190(void);
void sub_35E570(void);
void sub_35E6A0(int, int, int);
void sub_370E0(void);
void sub_389B0(int);                            /* empty */
int  sub_39550(int player, Xuid *id);
void sub_3AAC0(int a);


/* a match with its players, 0xA40 bytes */
typedef struct MatchInfo {
    NetSettings settings;
    int   unkCC;                /* 0x0CC 1 when the players are there */
    int   numPlayers;           /* 0x0D0 */
    char  names[16][42];        /* 0x0D4 the lengths are a guess */
    char  scores[16][100];      /* 0x374 */
    int   rank[16];             /* 0x9B4 */
    int   order[16];            /* 0x9F4 the best first */
    int   startFrame;           /* 0xA34 */
    int   currentFrame;         /* 0xA38 */
    int   state;                /* 0xA3C */
} MatchInfo;
ASSERT_SIZE(MatchInfo, 0xA40);

extern FeslCore *dword_68C530;
static NetLobby *dword_68A904;                  /* the room */
static NetMatch *dword_68A900;                  /* the match */
extern char byte_68C5F8[64];
extern int dword_4E8CEC;
extern const char *dword_4BFC88[], *dword_4BFCE4[], *dword_4BFCF0[];    /* the names of a match, of its status, of a player */
extern OnlineListener dword_4BFCFC;
static unsigned short word_68A920;              /* ticks waited */
static int dword_6891E4, dword_6891E8, dword_6891EC;
static int dword_6891F0;
static NetSettings data_6891F8;
static int dword_68A3AC, dword_68A3B0, dword_68A3B4, dword_68A3B8;
static int dword_68A3A8;
static NetPair dword_68A4C0[25];                   /* what is said about our match */
static char dword_68A3C0[25][10];               /* and the numbers of it as text */
static int dword_6891E0, dword_68A928;
static int dword_68A588;
extern int dword_7DE30C, dword_7DE318;
extern NetDriver dword_541CE0;
int  sub_2E7080(int player, int unused, int score, int lives, char *text, int kind);
char *sub_3536F0(int slot);
int  sub_352A00(void);
void sub_38D80(void);
static NetAddr dword_68A58C, dword_68A614;
static int dword_68A598[16];                    /* rank of each player */
static char dword_68A620[16][42], dword_6892C8[16][100];
extern XNADDR dword_68A5D8;                     /* as in netsocket.cpp */
extern int dword_68A604[4];
extern XNKID dword_689908;
extern XNKEY dword_68A350;
static int dword_68A5FC;
extern int dword_68A600;
extern MatchInfo dword_689910;
static int dword_68A8C4, dword_68A8C8, dword_68A8E4, dword_68A8E8;
static int dword_68A8CC, dword_68A8D0, dword_68A8D4, dword_68A8D8, dword_68A8DC, dword_68A8E0;
static int dword_68A8EC, dword_68A8F0, dword_68A8F4, dword_68A8F8, dword_68A8FC, dword_68A90C, dword_68A914, dword_68A918;
static int dword_68A908, dword_68A910;
static int dword_68A91C, dword_68A924, dword_68A92C, dword_68A930, dword_68A934, dword_68A938, dword_68A93C, dword_68A940, dword_68A944, dword_68A948;
extern int dword_68A94C, dword_68A950;

void sub_357A0(int, NetAddr *where);

/* what a machine is told about a player who has come */
void sub_33E10(int id, char *text, int player)
{
    NetSettingsList *list;

    if (!dword_68A8C0 && !dword_687E9C)
        return;
    if (dword_68A8C0)
        list = dword_68A8C0->settings();
    else
        list = dword_687E9C->settings();
    if (text && list) {
        dword_68A368[player] = id;
        if (dword_68A8C0)
            dword_68A8C0->arrived(id, text);
        else
            dword_687E9C->arrived(id, text);
    }
}

#define ADD(value_, name_) \
    if ((value_) >= 0) { \
        sprintf(dword_68A3C0[dword_68A924], "%d", value_); \
        dword_68A4C0[dword_68A924].name = name_; \
        dword_68A4C0[dword_68A924].value = dword_68A3C0[dword_68A924]; \
        dword_68A924++; \
    }

/* the settings of a match as text */
static void sub_33E70(NetSettings *match, char *name)
{
    memset(dword_68A4C0, 0, sizeof(dword_68A4C0));
    memset(dword_68A3C0, 0, sizeof(dword_68A3C0));
    dword_68A924 = 0;
    if (name) {
        dword_68A4C0[0].name = "signon";
        dword_68A924 = 1;
        dword_68A4C0[0].value = name;
    }
    ADD(match->isFull, "privatematch")
    ADD(match->stage, "levelnum")
    ADD(match->publicSlots, "publicslots")
    ADD(match->privateSlots, "friendslots")
    ADD(match->filledSlots, "filledslots")
    ADD(match->rules, "gametype")
    ADD(match->flag1, "displayradar")
    ADD(match->unk20, "scorelimit")
    ADD(match->unk24, "timelimit")
    ADD(match->flag0, "teamplay")
    ADD(match->flag2, "oneshotkills")
    ADD(match->flag3, "friendlyfire")
    ADD(match->flag4, "scorelosses")
    ADD(match->flag5, "scoresuicides")
    ADD(match->flag10, "spawnwithgun")
    ADD(match->flag12, "nobagshoot")
    ADD(match->unk48, "autorespawn")
    ADD(match->flag18, "powerups")
    ADD(match->flag19, "characterability")
    ADD(match->flag24, "handicaps")
    ADD(match->unk60, "numlives")
    ADD(match->numPlayers, "numplayers")
}

inline float absBits(float x) { int i = *(int *)&x & 0x7FFFFFFF; return *(float *)&i; }

/* tell the server how our match goes, every ten seconds: the ranks, the scores and the clan of each player */
void sub_344E0(void)
{
    char rank[16], score[24], line[100];
    NetSettingsList *list;
    int i, c, k;
    float waited;

    if (!dword_68A8C0)
        return;
    waited = absBits((float)(dword_7497A8 - dword_68A928));
    if (!(waited > (float)(dword_4E8CEC * 10)))
        return;
    list = dword_68A8C0->settings();
    if (!list)
        return;
    dword_68A928 = dword_7497A8;
    if (dword_79094C <= 100) {
        sprintf(line, "%d", dword_7DE318);
        list->setStatus("currentframe", line);
        sprintf(line, "%d", 0);
        list->setStatus("startframe", line);
        if (dword_7DE30C < 7)
            sprintf(line, "0");
        if (dword_7DE30C == 8)
            sprintf(line, "1");
        list->setStatus("netstate", line);
    }
    for (i = 0; i < 16; i++) {
        NetHostedPlayer *member = list->player(i);
        int id;
        if (!member)
            continue;
        id = member->id().value;
        if (id <= 0)
            continue;
        for (c = 0; c < MAX_CLIENTS; c++) {
            char *name, *own;
            if (!(dword_774180[c].flags & 1) || !dword_774180[c].players[0])
                continue;
            name = netPlayerName(dword_774180[c].players[0]->index);
            own = member->name();
            if (!name || !own || strcmp(name, own) != 0)
                continue;
            line[0] = 0;
            for (k = 0; k < dword_774180[c].numPlayers; k++) {
                if (dword_774180[c].players[k]) {
                    int slot = dword_774180[c].players[k]->index;
                    memset(rank, 0, sizeof(rank));
                    if (byte_7DE456 == 16)
                        sprintf(rank, "%d ", g_chrs[slot].team);
                    else
                        sprintf(rank, "%d ", g_chrs[slot].rank);
                    strcat(line, rank);
                }
            }
            line[99] = 0;
            member->set("rank", line);
            line[0] = 0;
            for (k = 0; k < dword_774180[c].numPlayers; k++) {
                if (dword_774180[c].players[k]) {
                    int slot = dword_774180[c].players[k]->index;
                    char *space;
                    memset(score, 0, 16);
                    sub_2E7080(slot, g_chrs[slot].rank, g_chrs[slot].time, g_chrs[slot].lives, score, 0);
                    do {
                        space = strchr(score, ' ');
                        if (space)
                            *space = '_';
                    } while (space);
                    strcat(line, score);
                    strcat(line, " ");
                }
            }
            line[99] = 0;
            member->set("score", line);
            line[0] = 0;
            if (dword_774180[c].players[0] && sub_3536F0(dword_774180[c].players[0]->index))
                sprintf(line, "%s", sub_3536F0(dword_774180[c].players[0]->index));
            line[99] = 0;
            member->set("clan", line);
        }
    }
    dword_68A8C0->publish();
}

/* make the engine for the matches */
void sub_34920(void)
{
    dword_68A3B4 = 1;
    dword_68A8C0 = dword_68C530->sub_3AA740();
    dword_68A8C0->setPort(dword_687F00.port);
    dword_68A8C0->setListener(&dword_4BFCFC);
    dword_68A924 = 23;
    dword_68A8C0->setMatchNames(dword_4BFC88, 23);
    dword_68A8C0->setPlayerNames(dword_4BFCF0, 3);
    dword_68A8C0->setStatusNames(dword_4BFCE4, 3);
    dword_68A8C0->start(1, 0, &dword_687F00);
    dword_68A92C = 0;
    dword_68A8EC = 0;
    dword_68A91C = 0;
    dword_68A8C4 = 0;
    dword_6891E8 = 0;
    dword_68A8F8 = 0;
}

/* tell the server about our match */
void sub_349E0(NetSettings *match)
{
    if (dword_68A8C8 && dword_68A8C0) {
        NetSettingsList *list;
        int i;
        dword_6891E0 = match->isFull;
        sub_33E70(match, dword_774028 && dword_774028->players[0] ? dword_774028->players[0]->name : netPlayerName(0));
        list = dword_68A8C0->settings();
        if (list) {
            for (i = 0; i < dword_68A924; i++)
                list->set(dword_68A4C0[i].name, dword_68A4C0[i].value);
            dword_68A8C0->publish();
        }
    }
}

/* somebody asks to join; sub_30EE0 again */
void sub_34A90(NetMessage *m, int)
{
    char buffer[256];
    NetMessage answer(buffer, sizeof(buffer));
    JoinInfo *info = (JoinInfo *)buffer;

    XNetGetTitleXnAddr(&dword_68A5D8);
    info->id = dword_689908;
    info->key = dword_68A350;
    info->address = dword_68A5D8;
    answer.kind = 0x47524553;
    answer.address = m->address;
    answer.target = 0x424C4148;
    answer.size = sizeof(JoinInfo);
    dword_687F00.send(&answer);
}

/* one of the rooms that can be entered, by chance */
void sub_34B40(void)
{
    int found = 0, i, n, open, target;
    NetLobby *lobby;

    if (!dword_68A8C0)
        return;
    n = dword_68A8C0->numLobbies();
    open = 0;
    if (n > 0) {
        i = 0;
        target = syncRand() % n;
        do {
            lobby = dword_68A8C0->lobby(i);
            if (lobby->online())
                open++;
            if (open > target) {
                dword_68A904 = lobby;
                sub_3AA340()->print(0, "!!! Using lobby %s\n", lobby->name());
                found = 1;
            }
            i = (i + 1) % n;
        } while (!found);
    } else {
        dword_68A904 = 0;
    }
}

/* open a match */
void sub_34BF0(NetSettings *settings)
{
    char name[50];

    if (!dword_68A8C0)
        return;
    sub_35E570();
    word_68A920 = 0;
    strncpy(name, netPlayerName(0), 50);
    dword_68A8C8 = 0;
    dword_68A8CC = 0;
    dword_6891E8 = 0;
    sub_2E8E0();
    name[31] = 0;
    data_6891F8 = *settings;
    sub_34B40();
    EngineId none;
    none.value = 0;
    dword_687F00.onJoin = sub_34A90;
    dword_687F00.joinArg = 0;
    if (!dword_68A904) {
        sub_1CBD00();
        return;
    }
    dword_68A8C0->create(none, dword_68A904->id().value, name, byte_4766D8, 0, 0, 16, 1, 0, 0, 0, 0, 0);
}

int sub_34CC0(void)
{
    if (++word_68A920 > dword_4E8CEC * 14)
        return -1;
    if (dword_68A8C8 && dword_68A8CC)
        return 2;
    return 1;
}

void sub_34D10(void)
{
    if (!dword_68A8C0)
        return;
    if (dword_68A8C0->settings()) {
        if (!dword_68A8C8)
            return;
        dword_68A8D0 = 0;
        if (sub_352890()) {
            dword_68A8C0->close();
            return;
        }
    }
    dword_68A8D0 = 1;
}

/* wait until the match is closed: 1 = done */
int sub_34D60(void)
{
    sub_370E0();
    sub_3ABD20()->wait(100);
    if (dword_68A8D0) {
        dword_68A8CC = 0;
        dword_68A8C8 = 0;
        return 1;
    }
    if (!dword_68A8C8) {
        dword_68A8CC = 0;
        return 1;
    }
    return 0;
}

/* looks for matches again, those with these settings (guess) */
void sub_34DB0(NetSettings *match)
{
    if (dword_68A8C0) {
        dword_68A8C0->numLobbies();
        dword_68A3A8 = dword_4E8CEC * 14;
        dword_68A588 = 1;
        dword_6891F0 = 0;
        dword_68A8DC = 0;
        dword_68A908 = 0;
        if (dword_68A904)
            dword_68A904->clear();
        sub_33E70(match, 0);
        dword_68A8D4 = 1;
    }
}

void sub_34E20(void)
{
    if (dword_68A8C0) {
        dword_68A8C0->numLobbies();
        dword_68A3A8 = dword_4E8CEC * 14;
        dword_68A588 = 0;
        dword_6891F0 = 0;
        if (dword_68A904)
            dword_68A904->clear();
        dword_68A8DC = 0;
        dword_68A908 = 0;
        dword_68A8D4 = 1;
    }
}

int  sub_34E80(void) { return dword_68A8D8 ? dword_68A908 : 0; }

void sub_34EA0(void) { dword_68A8D4 = 0; dword_68A8D8 = 0; dword_68A8DC = 0; }

void sub_34EC0(void) { dword_68A8D4 = 0; }

void sub_34ED0(void)
{
    int state = dword_68A908;
    dword_68A8D8 = 0;
    dword_68A8DC = 0;
    if (state == 10) {
        dword_68A934 = dword_68A600 + 1;
        dword_6891F0 = 1;
    } else {
        dword_6891F0 = 3;
    }
    dword_68A908 = 0;
}

/* look for matches, room after room: 0 = go on, 2 = done, -1 = given up */
int sub_34F10(void)
{
    int n;

    if (!dword_68A8C0)
        return -1;
    if (--dword_68A3A8 < 0)
        return -1;
    switch (dword_6891F0) {
    case 0:
        n = dword_68A8C0->numLobbies();
        dword_68A3B0 = syncRand() % n;
        dword_6891E4 = 0;
        dword_68A934 = 0;
        dword_6891F0 = 1;
        dword_68A8D8 = 0;
        break;
    case 1: {
        NetLobby *lobby = dword_68A8C0->lobby(dword_68A3B0);
        if (lobby && lobby->online()) {
            dword_68A930 = 1;
            dword_68A904 = lobby;
            dword_68A5FC = lobby->id().value;
            if (dword_68A588) {
                dword_68A904->search(0, 0, 0, 0, dword_68A4C0, dword_68A924, 0, 0, 0, 0, 0, 0, 10, dword_68A934);
            } else {
                memset(dword_68A4C0, 0, sizeof(dword_68A4C0));
                dword_68A924 = 1;
                dword_68A4C0[0].name = "privatematch";
                dword_68A4C0[0].value = "0";
                dword_68A904->search(0, 0, 0, 0, dword_68A4C0, dword_68A924, 0, 0, 0, 0, 0, 0, 10, dword_68A934);
            }
            dword_6891F0 = 2;
        } else {
            dword_6891F0 = 3;
        }
        break;
    }
    case 2:
        if (dword_68A8D8)
            dword_6891F0 = (dword_68A908 != 0) + 3;
        break;
    case 3:
        n = dword_68A8C0->numLobbies();
        dword_68A934 = 0;
        dword_6891E4++;
        dword_68A8D8 = 0;
        if (dword_6891E4 < n) {
            dword_68A3B0 = (dword_68A3B0 + 1) % n;
            dword_68A934 = 0;
            dword_6891F0 = 1;
        } else {
            dword_68A908 = 0;
            dword_68A8D8 = 1;
            dword_6891F0 = 4;
        }
        break;
    case 4:
        return 2;
    }
    return 0;
}

inline int number(NetMatch *match, const char *name)
{
    char *text = match->get(name);
    return text ? atoi(text) : 0;
}

/* what is known about a match */
static void sub_35120(NetSettings *found, NetMatch *match)
{
    char *text;

    if (!match) {
        memset(found, 0, sizeof(*found));
        return;
    }
    found->rules = number(match, "gametype");
    found->stage = number(match, "levelnum");
    found->publicSlots = number(match, "publicslots");
    found->privateSlots = number(match, "friendslots");
    found->filledSlots = number(match, "filledslots");
    sprintf((char *)found->unk64, "myFirstGame");
    text = match->get("signon");
    if (text)
        strcpy(found->name, text);
    found->flag1 = number(match, "displayradar");
    found->unk20 = number(match, "scorelimit");
    found->unk24 = number(match, "timelimit");
    found->flag0 = number(match, "teamplay");
    found->flag2 = number(match, "oneshotkills");
    found->flag3 = number(match, "friendlyfire");
    found->flag4 = number(match, "scorelosses");
    found->flag5 = number(match, "scoresuicides");
    found->flag10 = number(match, "spawnwithgun");
    found->flag12 = number(match, "nobagshoot");
    found->unk48 = number(match, "autorespawn");
    found->flag18 = number(match, "powerups");
    found->flag19 = number(match, "characterability");
    found->flag24 = number(match, "handicaps");
    found->unk60 = number(match, "numlives");
    found->privateSlots = 0;
    found->numPlayers = number(match, "numplayers");
}

/* ask for all about a match that was found; sub_354B0 says when it is there */
void sub_35420(int i)
{
    if (dword_68A8D8 && dword_68A904) {
        NetMatch *match = dword_68A904->match(i);
        memset(&dword_689910, 0, sizeof(dword_689910));
        if (match) {
            sub_35120(&dword_689910.settings, match);
            match->clearPlayers();
            match->askPlayers();
            dword_68A8DC = 1;
            dword_68A8E8 = 0;
        } else {
            dword_68A8DC = 1;
            dword_68A8E8 = 1;
        }
        dword_68A90C = 0;
        dword_68A8E0 = 0;
        dword_68A8E4 = 0;
        dword_68A938 = 0;
    }
}

int sub_354B0(void)
{
    if (dword_68A8E0 && dword_68A8E4)
        return 2;
    if (!dword_68A8E8 && dword_68A938 <= dword_4E8CEC * 14) {
        dword_68A938++;
        return 1;
    }
    return -1;
}

/* the match with its players, the best first */
MatchInfo *sub_35500(void)
{
    int rank[16];
    int i, j, n = dword_68A90C;

    if (n) {
        memcpy(rank, dword_68A598, sizeof(rank));
        memcpy(dword_689910.names, dword_68A620, sizeof(dword_689910.names));
        memcpy(dword_689910.scores, dword_6892C8, sizeof(dword_689910.scores));
        memcpy(dword_689910.rank, dword_68A598, sizeof(dword_689910.rank));
        for (i = 0; i < n; i++) {
            int best = -1, least = 0x7FFFFFFF;
            for (j = 0; j < n; j++) {
                if (rank[j] < least) {
                    least = dword_68A598[j];
                    best = j;
                }
            }
            if (least < 0x7FFFFFFF) {
                dword_689910.order[i] = best;
                rank[best] = 0x7FFFFFFF;
            }
        }
        dword_689910.numPlayers = n;
        dword_689910.unkCC = 1;
        dword_689910.state = dword_68A918;
        dword_689910.startFrame = dword_68A910;
        dword_689910.currentFrame = dword_68A914;
    }
    return &dword_689910;
}

/* the host has answered; sub_30E30 again */
void sub_355E0(NetMessage *m, int)
{
    memset(dword_68A604, 0, sizeof(dword_68A604));
    memset(&dword_68A5D8, 0, sizeof(dword_68A5D8));
    dword_689908 = ((JoinInfo *)m->data)->id;
    dword_68A350 = ((JoinInfo *)m->data)->key;
    dword_68A5D8 = ((JoinInfo *)m->data)->address;
}

/* join a match that was found */
void sub_35690(int i)
{
    if (!dword_68A8C0 || !dword_68A904)
        return;
    sub_2E8E0();
    dword_687F00.onAnswer = sub_355E0;
    dword_687F00.answerArg = 0;
    dword_68A3AC = 5;
    dword_68A940 = 0;
    dword_68A950 = dword_68A904->id().value;
    dword_68A900 = dword_68A904->match(i);
    dword_68A94C = dword_68A900->id().value;
    dword_68A8F0 = 0;
    dword_68A8F4 = 0;
    dword_68A8CC = 0;
    dword_68A8D4 = 0;
    dword_6891E8 = 0;
    dword_68A944 = 1;
    dword_68A8C0->join(dword_68A904->id().value, dword_68A900->id().value);
    dword_68A93C = 0;
    sub_35E190();
}

int sub_35790(void) { return dword_68A940; }

/* join the match of a friend */
void sub_357A0(int, NetAddr *where)
{
    if (!dword_68A8C0)
        return;
    if (!where)
        return;
    sub_2E8E0();
    dword_68A950 = where->a;
    dword_68A94C = where->b;
    dword_68A3AC = 1;
    dword_68A940 = 1;
    dword_68A904 = dword_68A8C0->lobbyById(dword_68A950);
    dword_6891E8 = 0;
    dword_68A944 = 1;
    if (dword_68A904) {
        dword_687F00.onAnswer = sub_355E0;
        dword_687F00.answerArg = 0;
        dword_68A93C = 0;
        sub_35E190();
    }
}

/* leave the match */
void sub_35830(void)
{
    if (!dword_68A8C0 || dword_68A8F4)
        return;
    if (sub_352890() && dword_68A900 && dword_68A904) {
        dword_68A8C0->leave(dword_68A904->id().value, dword_68A900->id().value);
        dword_6891EC = 30;
    } else {
        dword_68A8F4 = 1;
    }
    dword_68A950 = 0;
    dword_68A94C = 0;
    sub_3AAC0(0);
}

/* the match we are in, or would be */
NetAddr *sub_358D0(void)
{
    if (dword_68A950 && dword_68A94C) {
        dword_68A614.b = dword_68A94C;
        dword_68A614.a = dword_68A950;
    } else {
        memset(&dword_68A614, 0, sizeof(dword_68A614));
    }
    return &dword_68A614;
}

int sub_35910(void) { return off_541CD4->unk3C() | dword_68A8CC; }

void sub_35920(void)
{
    sub_3529A0();
    sub_357A0(0, &dword_68A58C);
    dword_68A8C4 = 0;
    memset(&dword_68A58C, 0, sizeof(dword_68A58C));
}

void sub_35950(int, NetAddr *addr)
{
    dword_68A8C4 = 1;
    dword_68A58C = *addr;
}

int sub_35970(void) { return dword_68A8C4; }

void sub_35980(void)
{
    if (dword_6891E8)
        dword_68A8F8 = 1;
    else
        dword_68A948 = 1;
}

void OnlineListener::v00(int)      /* 0x0359A0 */
{
    if (dword_68A8C0 && dword_68A8C0->online())
        dword_68A3B8 = 2;
    else
        dword_68A3B8 = -1;
}

void OnlineListener::v08(int)      /* 0x0359D0 */
{
    if (dword_68A8C0 && dword_68A8C0->signedIn())
        dword_68A8EC = 1;
}

void OnlineListener::v10(int) { dword_68A91C = 0; dword_68A3B4 = 2; }      /* 0x0359F0 */

void OnlineListener::v14(int, int) { dword_68A8D8 = 1; }      /* 0x035A10 */

void OnlineListener::v1C(int, int count, int error)      /* 0x035A20 */
{
    if (error == 'ngam') {
        dword_68A8E8 = 1;
        return;
    }
    if (error) {
        dword_68A8E8 = 1;
        return;
    }
    if (!dword_68A8DC) {
        if (dword_68A8D8) {
            dword_68A908 = 0;
            dword_68A8D8 = 0;
        }
        dword_68A600 = count;
        dword_68A908++;
    }
}

/* how far a match is, has arrived */
void OnlineListener::v24(int room, int id)      /* 0x035A70 */
{
    NetLobby *lobby = dword_68A8C0->lobbyById(room);

    if (lobby) {
        NetMatch *match = lobby->matchById(id);
        if (match) {
            char *text = match->status("netstate");
            if (text)
                dword_68A918 = atoi(text);
            else
                dword_68A918 = -1;
            text = match->status("startframe");
            if (text)
                dword_68A910 = atoi(text);
            else
                dword_68A910 = -1;
            text = match->status("currentframe");
            if (text)
                dword_68A914 = atoi(text);
            else
                dword_68A914 = -1;
            dword_68A8E4 = 1;
        }
    }
}

static __inline void clearPlayer(int i)
{
    memset(dword_68A620[i], 0, 4);
    memset(dword_6892C8[i], 0, 4);
    dword_68A598[i] = 0;
}

/* a member of a match in the list: his name, score and rank, up to four of them for the players on one machine */
void OnlineListener::v28(int room, int id, int who)      /* 0x035B40 */
{
    NetMatchPlayer *member = dword_68A8C0->lobbyById(room)->matchById(id)->memberById(who);

    if (member) {
        char words[4][25];
        int rank[4];
        int i, n;
        char *text = member->get("score");
        char *clan;

        if (text) {
            strncpy(dword_6892C8[dword_68A90C], text, 100);
            n = sscanf(dword_6892C8[dword_68A90C], "%s %s %s %s", words[0], words[1], words[2], words[3]);
            for (i = 0; i < n; i++) {
                int k = dword_68A90C + i;
                clearPlayer(k);
                strcpy(dword_6892C8[k], words[i]);
                for (;;) {
                    char *p = dword_6892C8[dword_68A90C + i];
                    p = p ? strchr(p, '_') : 0;
                    if (!p)
                        break;
                    *p = ' ';
                }
            }
        } else {
            n = 1;
            clearPlayer(dword_68A90C);
        }
        text = member->get("rank");
        if (text) {
            int got = sscanf(text, "%d %d %d %d ", &rank[0], &rank[1], &rank[2], &rank[3]);
            for (i = 0; i < n; i++) {
                if (i > got) {
                    dword_68A598[dword_68A90C + i] = 0;
                } else {
                    int r = rank[i];
                    dword_68A598[dword_68A90C + i] = r < 0 ? 0 : r;
                }
            }
        }
        clan = member->get("clan");
        if (clan) {
            int got = sscanf(clan, "%s", words[0]);
            for (i = 0; i < n; i++) {
                if (i == 0) {
                    if (got <= 0)
                        sprintf(dword_68A620[dword_68A90C], "%s", member->name());
                    else if (strlen(clan))
                        sprintf(dword_68A620[dword_68A90C], "[%s] %s", clan, member->name());
                    else
                        sprintf(dword_68A620[dword_68A90C], "%s", member->name());
                } else {
                    sprintf(dword_68A620[dword_68A90C + i], "%s %d : %s", sub_3D7B0(43), i, member->name());
                }
            }
        } else {
            for (i = 0; i < n; i++)
                sprintf(dword_68A620[dword_68A90C + i], "%s", member->name());
        }
        dword_68A90C += n;
    }
    dword_68A8E0 = 1;
}

void OnlineListener::v30(int, int, int) { dword_68A8F4 = 1; dword_68A8FC = 1; dword_68A94C = 0; }      /* 0x035E40 */

/* our match is open */
void OnlineListener::v34(int error)      /* 0x035E60 */
{
    if (error == 0) {
        NetSettingsList *list = dword_68A8C0->settings();
        dword_68A8C8 = 1;
        list->set("signon", sub_373A0(0));
        list->set("levelnum", "42");
        list->set("privatematch", "0");
        list->set("gametype", "3");
        list->set("numplayers", "1");
        dword_68A8C0->publish();
        dword_68A94C = list->id().value;
        dword_68A900 = dword_68A904->matchById(list->id().value);
        sub_35E6A0(16, 0, -1);
    } else {
        word_68A920 = dword_4E8CEC * 14;
    }
}

void OnlineListener::v38(int) { dword_68A8D0 = 1; }      /* 0x035F50 */

/* somebody wants to come in */
void OnlineListener::v3C(int id)      /* 0x035F60 */
{
    NetSettingsList *list = dword_68A8C0->settings();

    if (!list)
        return;
    if (sub_35E670() <= 0) {
        if (sub_35E690() > 0) {
            OnlineId who;               /* only the number is set */
            *(__int64 *)who.unk00 = list->playerById(id)->user();
            if (sub_39550(0, (Xuid *)who.unk00)) {
                dword_68A8C0->answer(id, 1, 0);
                return;
            }
            dword_68A8C0->answer(id, 0, -1001);
        } else {
            dword_68A8C0->answer(id, 0, -1001);
        }
    }
    dword_68A8C0->answer(id, 1, 0);
}

}

/* we have come into a match, or not */
/* NONMATCHING: 2 lines: the stack words of the results of playerId (0x360AF) and lobbyId (0x361B0) are exchanged. That the found match is noted by a question of its own in front of the two arms is a guess:
   the original shows no second question, its ground is the turn of the scratch registers alone (0x36084, 0x36172), and how they are dealt out is inferred; the sister 0x31560 has the joined form.
   Guesses: that the second result of sub_358D0 is asked about (sub_3A890 does so in the original, 0x3A909; here the question leaves no instruction, and why only the second is not known), and that each arm
   calls sub_35980 for itself (shown is only that the range -203 to -201 is compared, 0x361FF, though nothing of its own happens there). The question at both uses does not match either (24 lines, 11 without registers).
   differential test INCOMPLETE: no run with seeds 1 and 77 comes to an end; with 5303 one run differs, a limit of the tester, inside made-up code only; 100 made-up valid records the same, all instructions, 8 of 8 planted mistakes seen */
void OnlineListener::v2C(NetJoin *match, int error)      /* 0x036010 */
{
    if (error == 0 && match->state()) {
        if (match->state() == 5) {
            NetSettingsList *list = dword_68A8C0->settings();
            sub_352850(1);
            if (!list)
                sub_2E810(match->found());
            if (list) {
                dword_68A8CC = 1;
                sub_35E6A0(16, 0, -1);
                dword_68A94C = match->matchId().value;
                dword_68A950 = list->lobby().value;
                dword_68A8C0->arrived(match->playerId().value, match->ticket());
            } else {
                FeslAddress *host = match->address();
                FeslAddress a;
                if (host) {
                    int id = match->playerId().value;
                    unsigned long ip = host->ip;
                    sub_2F2F0(ip, id, match->ticket());
                }
            }
        }
        return;
    }
    int id = match->matchId().value;
    if (id != sub_358D0()->b)
        return;
    id = match->lobbyId().value;
    NetAddr *own = sub_358D0();
    if (own && id == own->a) {
        dword_68A900 = 0;
        dword_68A904 = 0;
        if (error == 'jden') {
            switch (match->reason()) {
            case -203:
            case -202:
            case -201:
                sub_35980();
                break;
            case -200:
            case -1001:
                sub_359200(1);
                sub_35980();
                break;
            default:
                sub_35980();
                break;
            }
        } else {
            sub_35980();
        }
    }
}

/* a question for another machine */
void NetSocket::ask(NetMessage *m, FeslAddress *to, int what, char *text)
{
    m->address = to;
    m->kind = 0x47524551;
    m->target = what;
    strncpy(m->data, text, strlen(text));
    m->size = strlen(text) + 1;
}

extern "C" {

/* 2 = the engine is there, -1 = it will not come */
int sub_36240(void)
{
    if (dword_68A3B4 == 2)
        return 2;
    if (!dword_68A8C0)
        return -1;
    if (dword_68A3B8 == 2) {
        if (!dword_68A92C) {
            dword_68A92C = 1;
            dword_68A8C0->login(byte_4766D8, byte_68C5F8);
        }
    } else if (dword_68A3B8 == -1) {
        return -1;
    }
    if (dword_68A8EC && !dword_68A91C) {
        dword_68A8C0->askLobbies(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        dword_68A91C = 1;
    }
    dword_687F00.sub_313D0();
    dword_68C530->sub_3AADE0();
    return dword_68A3B4;
}

void sub_362F0(void)
{
    sub_389B0(-1);
    dword_68A8D4 = 0;
    dword_68A8D8 = 0;
    dword_68A8DC = 0;
    dword_68A3B8 = 0;
    dword_68A8C4 = 0;
    dword_68A8C8 = 0;
    dword_6891E8 = 0;
    dword_68A8CC = 0;
    dword_68A904 = 0;
    dword_68A900 = 0;
    dword_68A8C0 = 0;
    dword_68A950 = 0;
    dword_68A94C = 0;
    dword_7613F0 = 0;
}

/* the matches that were found; how many */
int sub_36350(NetSettings *found, int max)
{
    int i, n;

    if (dword_68A8D8) {
        n = dword_68A908;
        for (i = 0; i < n; i++)
            sub_35120(&found[i], dword_68A904->match(i));
        return n;
    }
    return 0;
}

/* one step of joining: 1 = go on, 2 = we are in, -1 = failed */
int sub_363A0(void)
{
    dword_68A93C++;
    if (!dword_68A904 || dword_68A93C > dword_4E8CEC * 14) {
        sub_35980();
        return -1;
    }
    if (!dword_68A8C0)
        return -1;
    sub_2EBC0();
    switch (dword_68A3AC) {
    case 1:
        if (!dword_68A904) {
            dword_76B1A4 = 0;
            return -1;
        }
        dword_68A904->search(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0);
        dword_68A8D8 = 0;
        dword_68A3AC = 2;
        return 1;
    case 2:
        if (dword_68A8D8) {
            dword_68A900 = dword_68A904->matchById(dword_68A94C);
            if (dword_68A900) {
                dword_68A8F0 = 0;
                dword_68A8CC = 0;
                dword_68A8D4 = 0;
                dword_68A3AC = 4;
                dword_68A8F4 = 0;
                dword_68A8C0->join(dword_68A904->id().value, dword_68A900->id().value);
                return 1;
            }
            dword_76B1A4 = 0;
        }
        return 1;
    case 4:
        dword_68A3AC = 5;
        return 1;
    case 5:
        netSetDriver(&dword_541CE0);
        dword_68A3AC = 6;
        return 1;
    case 6:
        if (sub_353660())
            dword_68A3AC = 7;
        return 1;
    }
    int in;
    if (dword_68A8CC) {
        NetMatch *match = dword_68A900;
        dword_68A8CC = 0;
        if (match) {
            char text[2];
            text[0] = 'a';
            text[1] = 0;
            char buffer[256];
            NetMessage m(buffer, sizeof(buffer));
            dword_687F00.ask(&m, match->address(), 'chat', text);
            dword_687F00.send(&m);
        }
    }
    in = 0;
    if (sub_352A00()) {
        in = 1;
        sub_38D80();
    }
    return (in != 0) + 1;
}

/* wait until the match is left: 1 = done */
int sub_36620(int wait)
{
    if (wait) {
        dword_68C530->sub_3AADE0();
        dword_687F00.sub_313D0();
        sub_3ABD20()->wait(50);
    }
    if (--dword_6891EC <= 0)
        dword_68A8F4 = 1;
    if (dword_68A8F4) {
        dword_68A900 = 0;
        if (!dword_6891E8)
            dword_68A904 = 0;
    }
    if (dword_6891EC > 0)
        dword_68A8F4 = 0;
    return dword_68A8F4;
}

void OnlineListener::v04(int) { sub_362F0(); }      /* 0x0366A0 */

void sub_36FC0(void)
{
    dword_68C120 = (int)memDebugAlloc(0x4B000);
    memset((void *)dword_68C120, 0, 0x4B000);
    data_68C53C.text = (char *)dword_68C120;
    data_68C53C.size = 0x4B000;
}

char *sub_37000(void)
{
    if (dword_74CF60 == 1)
        return "en_US";
    switch (g_language) {
    case 1: return "fr_FR";
    case 2: return "de";
    case 3: return "it";
    case 4: return "es";
    }
    return "en_UK";
}

/* start the library */
void sub_37050(void)
{
    sub_3ABD10(sub_31150, sub_31230);
    sub_3AB8F0("tsfp", "1234567", sub_37000(), "1.0", 0, 0);
    dword_68C530 = sub_3AB990();
    dword_687F00.listener = dword_68C530->sub_3AAC70();
    dword_687F00.open(3000, 1);
    dword_68C124 = 1;
}

void sub_370C0(void)
{
    dword_68C530->sub_3AADE0();
    dword_687F00.sub_313D0();
}

/* each frame while we are signed in: let the library work, and leave when the cable is pulled out or the line is lost */
void sub_370E0(void)
{
    if (!dword_68C530)
        return;
    dword_68A8FC = 0;
    dword_68C530->sub_3AADE0();
    if (dword_68A8FC)
        sub_2E870();
    dword_687F00.sub_313D0();
    if (dword_79094C == 101 && sub_373B0() && !(frontVars.changed & 1)) {
        int cable = sub_2E500();
        if (sub_352670()) {
            if (!cable) {
                if (dword_68C124) {
                    dword_756F0C = 0;
                    dword_68C124 = 0;
                    if (!sub_373D0())
                        frontGoto(0, 177);
                    else
                        frontGoto(0, 150);
                }
                return;
            }
        } else if (!cable) {
            return;
        }
        dword_68C124 = 1;
    } else if (dword_79094C == 102) {
        int cable = sub_2E500();
        int before = dword_68C124;
        if (!cable) {
            if (before) {
                dword_68C124 = 0;
                sub_35EA20(3);
            }
        } else {
            dword_68C124 = 1;
        }
    }
}

/* sign out */
void sub_371D0(void)
{
    if (sub_373B0()) {
        FeslBlobs *blobs = dword_68C530->sub_3AA5B0();
        if (blobs)
            delete blobs;
        dword_68C530->sub_3AAB10();
        while (!dword_68C534) {
            sub_370E0();
            sub_3ABD20()->wait(100);
        }
    }
    closesocket(dword_687F00.socket);
    if (data_68C5D8.sub_3ABB60('open', 0, 0)) {
        data_68C5D8.sub_3ABB50();
        data_68C5D8.sub_3ABA90(0);
    }
    sub_3AB9A0();
    sub_3ABC80();
    dword_68C530 = 0;
}

void sub_372C0(void)
{
    dword_68C530->sub_3AA640()->sub_3AE450(&dword_4C02CC, 0);
    sub_3AA340()->listen(0, sub_389B0);
    sub_31AA0();
}

}
