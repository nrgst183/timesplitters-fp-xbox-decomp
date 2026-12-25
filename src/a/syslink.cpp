/* 0x02D840-0x02E1CF: matches on the local network (system link). The host answers every request with the settings of its match; the packets go to everybody, port 1001. Also: is somebody in a lobby? */
#include <string.h>
#include <stdio.h>
#include <xtl.h>

extern "C" {
#include "net.h"
#include "game.h"
#include "pool.h"
#include "frontvars.h"

#pragma pack(push, 1)
/* what the host says of its match, 120 bytes */
typedef struct LinkMatch {
    int  kind;                  /* 0x00 -6 */
    int  stage;                 /* 0x04 */
    int  rules;                 /* 0x08 (guess) */
    int  mode;                  /* 0x0C (guess) */
    int  open;                  /* 0x10 free places */
    char name[30];              /* 0x14 */
    Xuid id;                    /* 0x32 */
    XNADDR address;             /* 0x3A of the host */
    XNKID session;              /* 0x5E */
    XNKEY key;                  /* 0x66 */
    char pad76[2];
} LinkMatch;
/* 24 bytes */
typedef struct LinkRequest {
    int  kind;                  /* 0x00 0xABCD0123 */
    Xuid from;                  /* 0x04 */
    Xuid to;                    /* 0x0C id of the match */
    char what;                  /* 0x14 1: join, 2: it is still there, 0: is it? */
    char pad15[3];
} LinkRequest;
/* 72 bytes */
typedef struct LinkAnswer { int kind; Xuid to; XNADDR address; XNKID session; XNKEY key; } LinkAnswer;
#pragma pack(pop)

/* a match that was found, 84 bytes */
typedef struct LinkHost {
    Xuid id;                    /* 0x00 */
    char name[52];              /* 0x08 */
    int  inUse;                 /* 0x3C */
    int  age;                   /* 0x40 ticks since it was last heard of */
    int  stage;                 /* 0x44 as in LinkMatch */
    int  mode;                  /* 0x48 */
    int  open;                  /* 0x4C */
    int  rules;                 /* 0x50 */
} LinkHost;

extern LinkHost dword_665538[8];
extern Pool dword_665894;
extern LinkRequest dword_665520;
extern LinkMatch dword_6657F8;
extern LinkAnswer dword_6658B8;
extern XNKID dword_6657D8;
extern XNKEY dword_6657E0;
extern XNADDR unk_665870;                       /* of this machine */
extern SOCKET dword_6657F0;
extern SOCKADDR_IN dword_6658A4;                /* everybody */
extern int dword_665904, dword_665908;          /* being opened and closed: 1, done: 2 */
extern int dword_665910, dword_665914;          /* 1: looks for matches; ticks since the last request */
extern int dword_665918;

int  sub_356320(void);
int  netIsClient(void);
char *sub_69720(int i);
void sub_2E280(void);
void sub_2E8E0(void);
void sub_2E510(void);

/* 1 when somebody is in the lobby, by id or by name */
int sub_2D840(Lobby *lobby, OnlineId *id, char *name)
{
    int i, count = lobby->count;

    for (i = 0; i < count; i++) {
        LobbyMember *member = &lobby->members[i];
        if (id) {
            if (id->unk00[0] == lobby->members[i].id.unk00[0] && id->unk00[1] == lobby->members[i].id.unk00[1])
                return 1;
        } else if (name) {
            if (strcmp(name, member->name) == 0)
                return 1;
        }
    }
    return 0;
}

/* the same, for members of kind 0 and 4 */
int sub_2D8D0(Lobby *lobby, OnlineId *id, char *name)
{
    int i, count = lobby->count;

    for (i = 0; i < count; i++) {
        if (id) {
            if (id->unk00[0] == lobby->members[i].id.unk00[0] && id->unk00[1] == lobby->members[i].id.unk00[1]
                && (lobby->members[i].kind == 0 || lobby->members[i].kind == 4))
                return 1;
        } else if (name) {
            if (strcmp(name, lobby->members[i].name) == 0 && (lobby->members[i].kind == 0 || lobby->members[i].kind == 4))
                return 1;
        }
    }
    return 0;
}

/* notes a match, unless it is known */
void sub_2D980(char *name, Xuid *id, int stage, int mode, int open, int rules)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (dword_665538[i].inUse && memcmp(id, &dword_665538[i].id, sizeof(Xuid)) == 0)
            return;
    }
    if ((unsigned int)poolNumFree(&dword_665894) > 0) {
        LinkHost *host = (LinkHost *)poolAlloc(&dword_665894);
        host->stage = stage;
        host->mode = mode;
        host->open = open;
        host->inUse = 1;
        host->age = 0;
        host->rules = rules;
        strncpy(host->name, name, 50);
        host->id = *id;
    }
}

void sub_2DA20(void)
{
    XNetStartupParams params;
    WSADATA wsa;
    BOOL broadcast = 1;
    unsigned long on = 1;
    SOCKADDR_IN own;

    memset(&params, 0, sizeof(params));
    params.cfgSizeOfStruct = sizeof(params);
    if (XNetStartup(&params) == 0 && WSAStartup(MAKEWORD(2, 2), &wsa) == 0) {
        dword_6657F0 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        setsockopt(dword_6657F0, SOL_SOCKET, SO_BROADCAST, (char *)&broadcast, sizeof(broadcast));
        dword_6658A4.sin_family = AF_INET;
        dword_6658A4.sin_addr.s_addr = INADDR_BROADCAST;
        dword_6658A4.sin_port = htons(1001);
        own.sin_family = AF_INET;
        own.sin_addr.s_addr = INADDR_ANY;
        own.sin_port = htons(1001);
        bind(dword_6657F0, (SOCKADDR *)&own, sizeof(own));
        ioctlsocket(dword_6657F0, FIONBIO, &on);
        sub_2E8E0();
        dword_665904 = 1;
    }
}

/* prepares the packets of this machine; 0 as long as it has no address */
int sub_2DB20(void)
{
    if (XNetGetTitleXnAddr(&unk_665870)) {
        XNetCreateKey(&dword_6657D8, &dword_6657E0);
        XNetRegisterKey(&dword_6657D8, &dword_6657E0);
        dword_665520.kind = 0xABCD0123;
        XNetRandom((BYTE *)&dword_665520.from, sizeof(dword_665520.from));
        dword_6657F8.kind = -6;
        sprintf(dword_6657F8.name, "%s", sub_69720(0));
        XNetRandom((BYTE *)&dword_6657F8.id, sizeof(dword_6657F8.id));
        dword_6657F8.address = unk_665870;
        dword_6657F8.session = dword_6657D8;
        dword_6657F8.key = dword_6657E0;
        dword_6658B8.kind = -2;
        dword_6658B8.address = unk_665870;
        dword_6658B8.session = dword_6657D8;
        dword_6658B8.key = dword_6657E0;
        dword_665904 = 2;
        return 1;
    }
    return 0;
}

int sub_2DC70(void)
{
    if (dword_665904 == 2 || dword_665908 == 2) {
        XNetUnregisterKey(&dword_6657D8);
        closesocket(dword_6657F0);
        dword_665904 = 0;
        dword_665908 = 0;
        XNetCleanup();
        WSACleanup();
        sub_2E280();
    }
    return 1;
}

static int sub_2DCC0(void *data, int size)
{
    if (dword_665904 == 2)
        return sendto(dword_6657F0, (char *)data, size, 0, (SOCKADDR *)&dword_6658A4, sizeof(dword_6658A4));
    return 0;
}

/* starts to look for matches */
void sub_2DCF0(void)
{
    int kind = -5;

    poolReset(&dword_665894);
    memset(dword_665538, 0, sizeof(dword_665538));
    poolInit(&dword_665894, sizeof(LinkHost), dword_665538, 8);
    sub_2DCC0(&kind, sizeof(kind));
    dword_665910 = 1;
}

/* the matches that were found, for the menu; how many.
   Which access goes through the index and which through host is not visible in the original; this mixture is a guess that fits. The index everywhere differs in
   30 of 103 instructions, host everywhere in 15 */
int sub_2DD60(NetSettings *found)
{
    int i, n, open;

    if (dword_665910 == 1)
        dword_665914 += dword_4E7944;
    if (dword_665914 > dword_4E8CEC) {
        int kind = -5;
        sub_2DCC0(&kind, sizeof(kind));
        dword_665910 = 1;
        dword_665914 = 0;
    }
    for (i = 0, n = 0; i < 8; i++) {
        if (dword_665538[i].inUse) {
            LinkHost *host = &dword_665538[i];

            dword_665538[i].age++;
            if (dword_665538[i].age > dword_4E8CEC * 10) {
                host->inUse = 0;
                dword_665538[i].id.lo = 0;
                poolFree(&dword_665894, host);
            } else {
                if (dword_665538[i].age > dword_4E8CEC * 3) {
                    dword_665520.what = 0;
                    dword_665520.to = dword_665538[i].id;
                    sub_2DCC0(&dword_665520, sizeof(dword_665520));
                }
                found[n].id = i;
                strncpy(found[n].name, host->name, 30);
                open = host->open;
                found[n].numPlayers = open;
                found[n].publicSlots = 16 - open;
                found[n].rules = host->stage;
                found[n].stage = host->mode;
                n++;
            }
        }
    }
    return poolNumUsed(&dword_665894);
}

/* asks to join a match */
void sub_2DEC0(int i)
{
    dword_665910 = 0;
    dword_665520.what = 1;
    dword_665520.to = dword_665538[i].id;
    sub_2DCC0(&dword_665520, sizeof(dword_665520));
}

void sub_2DF20(void) { sub_2E510(); }

/* tells everybody of our match */
void sub_2DF30(void)
{
    sprintf(dword_6657F8.name, "%s", sub_69720(dword_774028->players[0]->index));
    dword_6657F8.stage = frontVars.setup.rules;
    dword_6657F8.mode = frontVars.setup.stage;
    dword_6657F8.rules = frontVars.setup.numUnk04;
    dword_6657F8.open = 16 - sub_356290();
    sub_2DCC0(&dword_6657F8, sizeof(dword_6657F8));
}

static __inline int receive(void *data, int size)
{
    int got = recv(dword_6657F0, (char *)data, size, 0);
    if (got >= 0)
        return got;
    WSAGetLastError();
    return 0;
}

/* takes a packet; 1 when there was one */
int sub_2DFC0(void)
{
    union { int kind; LinkMatch match; LinkRequest request; char data[264]; } packet;
    int got, i;

    if (dword_665904 == 2) {
        got = receive(&packet, sizeof(packet));
        if (got >= 4) {
            switch (packet.kind) {
            case -5:
                if (netIsHost() && sub_356290() && sub_356320())
                    sub_2DF30();
                break;
            case (int)0xABCD0123:
                if (netIsHost() && memcmp(&packet.request.to, &dword_6657F8.id, sizeof(Xuid)) == 0) {
                    if (packet.request.what == 1) {
                        dword_6658B8.to = packet.request.from;
                        sub_2DCC0(&dword_6658B8, sizeof(dword_6658B8));
                    } else {
                        packet.request.what = 2;
                        sub_2DCC0(&packet, sizeof(LinkRequest));
                    }
                } else if (!netIsHost() && packet.request.what == 2) {
                    for (i = 0; i < 8; i++) {
                        if (dword_665538[i].inUse && memcmp(&packet.request.to, &dword_665538[i].id, sizeof(Xuid)) == 0)
                            dword_665538[i].age = 0;
                    }
                }
                break;
            case -6:
                if (netIsClient())
                    sub_2D980(packet.match.name, &packet.match.id, packet.match.stage, packet.match.mode, packet.match.open, packet.match.rules);
                break;
            case -2:
                if (netIsClient() && !(dword_774180[dword_774040.client].flags & 1) && memcmp(&dword_665520.from, &packet.request.from, sizeof(Xuid)) == 0)
                    dword_665918 = 0;
                break;
            }
        }
        return got > 0;
    }
    return 0;
}

}
