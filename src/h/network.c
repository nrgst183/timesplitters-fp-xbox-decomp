#include <math.h>
#include <stdio.h>
#include <string.h>
#include "net.h"
#include "pool.h"
#include "random.h"

static NetPending *dword_76ADF0;
static unsigned char byte_541CD8 = 1;
extern int  dword_541C60;
extern int dword_76B0A0, dword_76B0A4, dword_76B0F4, dword_76B0F8, dword_76B100;
static int dword_76B104;
extern int  dword_76B114, dword_76B118, dword_76B11C, dword_76B128;
static int  dword_76B130;
extern Pool dword_76ADE0;
static unsigned char *dword_76ADF4;     /* a long message that is put together */

/* a piece of a long message that has arrived: like NetFragment, with the sender in the place of the header */
typedef struct NetPiece {               /* 256 bytes */
    int   client;
    int   message;                      /* 0x04 */
    int   type;                         /* 0x08 */
    unsigned short size;                /* 0x0C */
    unsigned char index;                /* 0x0E */
    unsigned char count;                /* 0x0F */
    unsigned char data[240];            /* 0x10 */
} NetPiece;
ASSERT_SIZE(NetPiece, 256);
static NetPiece *dword_76ADF8;          /* 200 of them, in the pool dword_76ADE0 */
static int  dword_76B0AC;       /* packets sent */
extern int  dword_76B0B0, dword_76B0B4, dword_76B0B8, dword_76B0BC, dword_76B0C4, dword_76B0C8;     /* the same and bytes received, and all of them in the last second */
extern int  dword_76B0D8, dword_76B0DC, dword_76B0E0;   /* packets that were right, had another length, or too large a sum */
extern float dword_76B0C0, dword_76B0CC, dword_76B0D0, dword_76B0D4;    /* kilobits sent and received in the last second, all sent, and the most */
extern int  dword_778480[71], dword_7786E0[71];     /* bytes and packets sent, by type */
extern int dword_76B0A8, dword_76B124, dword_76B158;
extern char byte_76AE00[16][42];

void sub_35A3C0(void);
void sub_355F50(void);
void sub_356620(void);
void sub_356350(void);
int  sub_3535D0(void);


#include "profile.h"
#include "editor.h"
#include "actors.h"
#include "pool.h"
#include "text.h"
#include "game.h"
#include "physics.h"
#include "system.h"
#include "sound.h"
#include "panels.h"
#include "rules.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "netcalls.h"
#include "frontvars.h"

extern int  dword_76B120, dword_76B138;


typedef struct ClanTag { int a, b; } ClanTag;       /* 8 characters, copied whole */
typedef struct NetJoinName { char text[30]; } NetJoinName;


int  sub_35790(void);

void sub_310D0(void);
void sub_35E740(void);
void sub_2FE90(int client, int a);
void sub_353400(NetSettings *);
char *sub_35DE70(void);

extern int  dword_76B110, dword_76B134;
extern int  dword_76B0EC, dword_76B0F0;
void sub_3576B0(void);
void sub_359970(NetClient *client, int all);
void sub_35DB60(void);
void sub_35A120(void);
void sub_35A5C0(void);
void sub_359D30(void);
void sub_35BD70(void);
void sub_358EB0(NetPlayer *p);
void sub_358F40(NetPlayer *p);
void sub_35A480(void);
void sub_3592C0(void);
void debugNull();
void sub_359880(unsigned char *p), sub_3597A0(unsigned char *p), sub_35A0F0(unsigned char *p), sub_359DB0(unsigned char *p), sub_35AA20(unsigned char *p);
void sub_35B190(unsigned char *p), sub_35B540(unsigned char *p), sub_357E50(unsigned char *p), sub_358060(unsigned char *p), sub_35A6F0(unsigned char *p);
void sub_357D30(unsigned char *p), sub_357D70(unsigned char *p), sub_35C740(unsigned char *p), sub_359330(unsigned char *p), sub_3596F0(unsigned char *p);
void sub_358590(unsigned char *p), sub_358E60(unsigned char *p), sub_359100(unsigned char *p), sub_35D7A0(unsigned char *p), sub_357510(unsigned char *p);
void sub_35D980(NetClient *client, unsigned char *p), sub_35C4B0(NetClient *client, unsigned char *p), sub_35A270(NetClient *client, unsigned char *p);
void sub_35A670(NetClient *client, unsigned char *p), sub_3578A0(NetClient *client, unsigned char *p), sub_35A590(NetClient *client, unsigned char *p);
void sub_359F40(NetClient *client, unsigned char *p), sub_354A00(NetClient *client, unsigned char *p), sub_35DA10(NetClient *from, unsigned char *p);
void sub_356020(int client, int address, int numPlayers);
void sub_3560E0(int slot, NetClient *client);
NetPlayer *sub_356130(NetClient *client);
void sub_3561B0(NetPlayer *slot, PlayerSlot *player);
int sub_35E590(int publicOnly, int count);
void sub_2BE740(int value);
void sub_3591E0(unsigned char value);
void sub_356600(NetSession *session);
int  sub_35A770(NetClient *client, unsigned char *p, int type, int size), sub_35AB10(NetClient *client, unsigned char *p, int type, int size);
int  sub_35AFE0(NetClient *client, unsigned char *p, int type, int size), sub_35AD90(NetClient *client, unsigned char *p, int type, int size);
int  sub_3580D0(NetClient *client, unsigned char *p, int type, int size);
int  sub_355030(void *data);
void sub_3574C0(NetClient *client), sub_3550A0(NetClient *client), sub_357B70(void), sub_3592F0(void);
void sub_64C60(char *packet);
int sub_65F20(void);
void padClearSim(void), sub_1CBC90(void), sub_1CBD00(void);
void sub_354370(NetClient *client), sub_353E50(NetClient *to), sub_3528A0(unsigned char *packet);

static void netSetState(int state)
{
    dword_76B1A4 = state;
    dword_76B1A8 = 0;
}

static unsigned char readByte(unsigned char **p)
{
    return *(*p)++;
}

static __forceinline unsigned short readShort(unsigned char **p)
{
    unsigned short value = *(unsigned short *)*p;

    *p += 2;
    return value;
}

static __forceinline int readInt(unsigned char **p)
{
    int value = *(int *)*p;

    *p += 4;
    return value;
}

int sub_352640(void)
{
    return byte_541CD8;
}

void sub_352650(char value)
{
    byte_541CD8 = value;
}

void sub_352660(int value)
{
    dword_76B128 = value;
}

int sub_352670(void)
{
    return dword_76B128 == 0;
}

void sub_352680(void)
{
    int i;

    dword_541C60 = -1;
    dword_76B0A0 = 0;
    dword_76B0F8 = 0;
    dword_76B0F4 = 0;
    sub_35A3C0();
    for (i = 0; i < MAX_CLIENTS; i++)
        dword_774180[i].unk308 = -1;
    dword_76B128 = 0;
}

void sub_3526D0(void)
{
    dword_76B118 = 0;
}

void sub_3526E0(void)
{
    void *buffer;

    dword_76ADF0 = memDebugAlloc(MAX_PENDING * sizeof(NetPending));
    dword_76ADF8 = memDebugAlloc(0xC800);
    buffer = memDebugAlloc(0x8000);
    memset(dword_76ADF0, 0, MAX_PENDING * sizeof(NetPending));
    memset(dword_76ADF8, 0, 0xC800);
    dword_76ADF4 = buffer;
    memset(buffer, 0, 0x8000);
    sub_310D0();
    sub_35E740();
}

void sub_352750(void)
{
    if (dword_76B10C) {
        dword_76B108 = 0;
        dword_76B10C = 0;
        dword_76B0FC = 0;
    }
}

void netSetDriver(NetDriver *driver)
{
    off_541CD4 = driver;
    driver->open();
    dword_76B12C = 1;
}

int sub_352790(void)
{
    if (dword_76B10C && off_541CD4->closed()) {
        dword_76B108 = 0;
        dword_76B10C = 0;
        dword_76B118 = 0;
        dword_76B0FC = 0;
        return 1;
    }
    return dword_76B108 == 0;
}

void sub_3527E0(int count)
{
    int i;
    double state;

    sub_438B0();
    for (i = 0; i < count; i++) {
        dword_76B0FC = 0;
        sub_43A90(i, &state, 8);
        dword_76B0FC = 1;
        sub_43AF0(sub_356800(i), &state, 8);
    }
}

void sub_352850(int value)
{
    dword_76B130 = value;
    frontVars.kind = 12;
    if (dword_79094C > 100)
        sub_3629B0();
}

int sub_352880(void)
{
    return dword_76B130;
}

int sub_352890(void)
{
    return off_541CD4->unk40();
}

/* host's list of client addresses, received when joining */
void sub_3528A0(unsigned char *packet)
{
    __int64 address[32];
    int i, client;
    int count = readByte(&packet);
    int size = off_541CD4->addressSize();

    if (dword_76B138)
        return;
    if (dword_76B130 || dword_76B1A4 == 15) {
        for (i = 0; i < count; i++) {
            client = readByte(&packet);
            memcpy(address, packet, size);
            packet += size;
            if (dword_76B130 && client != dword_774028->index)
                off_541CD4->addClient(client, address);
        }
        dword_76B138 = 1;
    } else {
        dword_76B1A4 = 6;
        dword_76B1A8 = 0;
        dword_76B138 = 1;
    }
}

void sub_352970(void)
{
    if (off_541CD4)
        off_541CD4->unk1C();
}

int sub_352980(void)
{
    sub_355F50();
    return off_541CD4->unk28();
}

int sub_352990(NetSettings *found)
{
    return off_541CD4->unk2C(found);
}

void sub_3529A0(void)
{
    sub_356620();
    sub_355F50();
    dword_76B1A4 = 2;
    dword_76B1A8 = 0;
}

void sub_3529C0(int a1)
{
    sub_356620();
    dword_76B1A4 = 2;
    dword_76B1A8 = 0;
    off_541CD4->unk30(a1);
}

int sub_3529F0(void)
{
    return dword_76B1A4 == 0;
}

int sub_352A00(void)
{
    if (dword_76B1A4 == 10)
        return 1;
    if (dword_76B1A4 == 8 || dword_76B1A4 == 12) {
        sub_356350();
        dword_76B1A4 = 12;
        dword_76B1A8 = 0;
        return 1;
    }
    return 0;
}

void sub_352A40(NetClient *client)
{
    int i;

    if (dword_76B1A4 == 15)
        sub_359AA0(client);
    if (dword_76B130)
        for (i = 0; i < client->numPlayers; i++)
            sub_2FE90(client->players[i]->index, client->index);
}

/* every other client has reported in */
int sub_352A90(void)
{
    int i;
    int ready = 1;

    for (i = 0; i < MAX_CLIENTS; i++)
        if ((dword_774180[i].flags & 1) && dword_774040.client != i && !(dword_76B0A4 & (1 << i)))
            ready = 0;
    return ready;
}

int sub_352B40(int client)
{
    if ((dword_774180[client].flags & 1) && dword_774040.client != client && (dword_76B0A4 & (1 << client)))
        return 1;
    return 0;
}

void sub_352B80(int client)
{
    dword_76B0A4 &= ~(1 << client);
}

int sub_352BA0(void)
{
    return dword_76B114;
}

int sub_352BB0(void)
{
    return dword_76B118;
}

static void freePending(NetPending *pending)
{
    pending->inUse = 0;
    pending->age = 0;
    pending->retries = 0;
    pending->number = -1;
    pending->client = -1;
    memset(pending->data, 0, sizeof(pending->data));
}

void sub_355130(NetClient *client, int type, unsigned char *p, void *data, int size);

/* a piece of a long message: when all pieces are there, put them together and handle the message */
static void sub_352DF0(unsigned char *p, NetClient *client)
{
    NetPiece *piece = poolAlloc(&dword_76ADE0);

    if (piece) {
        char have[138];
        int i, message, complete, total;

        memset(piece, 0xFF, sizeof(NetPiece));
        piece->message = readInt(&p);
        piece->type = readInt(&p);
        piece->size = readShort(&p);
        piece->index = readByte(&p);
        piece->count = readByte(&p);
        piece->client = client->index;
        memcpy(piece->data, p, piece->size);
        message = piece->message;
        memset(have, 0, sizeof(have));
        for (i = 0; i < 200; i++) {
            NetPiece *other = &dword_76ADF8[i];

            if (other->message == message && other->client == client->index)
                have[other->index] = 1;
        }
        complete = 1;
        for (i = 0; i < piece->count; i++)
            if (!have[i])
                complete = 0;
        if (complete) {
            total = 0;
            *(int *)dword_76ADF4 = 0;
            for (i = 0; i < 200; i++) {
                NetPiece *other = &dword_76ADF8[i];

                if (other->message == piece->message && other->client == client->index) {
                    memcpy(dword_76ADF4 + other->index * 239, other->data, other->size);
                    total += other->size;
                    poolFree(&dword_76ADE0, other);
                }
            }
            sub_355130(client, piece->type, dword_76ADF4, dword_76ADF4, total);
        }
    }
}

/* resend reliable packets that were not acknowledged; give up after 20 tries */
void sub_352FF0(void)
{
    int i;
    NetPending *pending;

    for (i = 0; i < MAX_PENDING; i++) {
        pending = &dword_76ADF0[i];
        if (pending->inUse) {
            pending->age += dword_4E7940;
            if (pending->age > (unsigned int)(dword_4E8CEC * 3)) {
                off_541CD4->resend(pending->client, pending->data, pending->size, 0);
                pending->age = 0;
                pending->retries++;
            }
            if (pending->retries > 20) {
                if (netIsHost())
                    sub_35BEF0(&dword_774180[pending->client], 0);
                else
                    dword_76B100 = 1;
                freePending(pending);
            }
        }
    }
}

/* drop everything still queued for a client */
void sub_3530F0(int client)
{
    int i;
    NetPending *queue = dword_76ADF0;

    for (i = 0; i < MAX_PENDING; i++)
        if (queue[i].client == client)
            freePending(&queue[i]);
}

/* remember a reliable packet until it is acknowledged. The search ends by a flag: the original tests the count on top only (0x353170, 0x35319D), as with a condition of two parts. pending is read behind the search only if found is set, so never without a value, in the original too: 0x353176 leaves without reading it, 0x35319F is reached from 0x353189 only (warning C4701 is harmless) */
void sub_353160(NetClient *client, unsigned short number, void *data, unsigned short size)
{
    int slot = dword_76B120;
    int i = 0, found = 0;
    NetPending *pending;

    while (!found && i < MAX_PENDING) {
        pending = &dword_76ADF0[slot];
        if (!pending->inUse)
            found = 1;
        else {
            slot = (slot + 1) % MAX_PENDING;
            i++;
        }
    }
    if (found) {
        pending->inUse = 1;
        pending->size = size;
        pending->number = number;
        pending->age = 0;
        pending->retries = 0;
        pending->client = client->index;
        memcpy(pending->data, data, sizeof(pending->data));
        dword_76B120 = slot;
    }
}

/* how the players of a client are set up: two settings and the team of each, and whether they are ready (guess) */
static void sub_353200(unsigned char *p)
{
    int count = readByte(&p);
    unsigned char value = readByte(&p);
    NetClient *client = &dword_774180[readByte(&p)];

    client->unk2FA[0] = value;
    if (client->numPlayers == count && (client->flags & 2)) {
        NetPlayer **player = client->players;
        int i;

        if (!*player)
            return;
        for (i = 0; i < count; i++, player++) {
            PlayerSlot *slot = playerSlotGet((*player)->index);

            if (slot) {
                slot->settings.character = readByte(&p);
                slot->settings.variant = (signed char)readByte(&p);
                (*player)->character = slot->settings.character;
                (*player)->variant = slot->settings.variant;
                (*player)->team = readByte(&p);
            }
        }
        if (*p)
            client->flags |= 0x20;
        else
            client->flags &= ~0x20;
    }
}

/* did this packet arrive before? */
static int sub_3532B0(NetClient *client, unsigned short number)
{
    int i, k;

    for (i = 0; i < 10; i++)
        for (k = 0; k < 32; k++)
            if (client->received[i][k] == number)
                return 1;
    return 0;
}

/* packets that arrived: they need not be sent again */
static void sub_3532F0(unsigned char *p, NetClient *client)
{
    int count = readByte(&p);

    for (; count > 0; count--) {
        int number = readShort(&p);
        int i;

        for (i = 0; i < MAX_PENDING; i++) {
            NetPending *pending = &dword_76ADF0[i];

            if (pending->inUse && pending->number == number && pending->client == client->index) {
                freePending(pending);
                break;
            }
        }
    }
}

int sub_353390(void)
{
    dword_76B108 = 1;
    if (dword_76B1A4 == 0) {
        dword_76B1A4 = 1;
        dword_76B1A8 = 0;
    }
    return off_541CD4->unk34();
}

void sub_3533C0(void)
{
    dword_76B11C = 0;
}

int sub_3533D0(void)
{
    return dword_76B11C;
}

int sub_3533E0(void)
{
    return dword_76B11C != 0;
}

/* the next number for a reliable packet; 0 is never used */
static unsigned short nextNumber(NetClient *client)
{
    unsigned short number = client->unk036++;
    if (!number)
        number = client->unk036++;
    return number;
}

/* Sends one packet to one client; the data must leave room for the header. */
int netSendPacket(NetClient *client, int type, void *data, int size, int reliable, int checked)
{
    if (dword_76B108) {
        unsigned short number = 0;
        unsigned char *p = data;
        unsigned char position, value;
        unsigned char length;

        if (client == dword_774028)
            return 0;
        if (checked && dword_6B7AA8 && dword_7DE30C > 8)
            return 0;
        dword_76B0A8 += size;
        dword_76B0AC++;
        dword_7786E0[type]++;
        dword_778480[type] += size;
        *p++ = type;
        length = size - 4;
        position = 0;
        if (!length) {
            value = byte_541CD8 & 0xF;
        } else {
            position = (int)(randomFloat() * 14.0f + 0.5f) % length & 0xF;
            value = (((unsigned char *)data)[position + 4] ^ byte_541CD8) & 0xF;
        }
        if (checked)
            *p++ = (value & 0xF) | (position << 4);
        else
            *p++ = 0;
        if (reliable)
            number = nextNumber(client);
        *(unsigned short *)p = number;
        if (reliable)
            sub_353160(client, number, data, size);
        return off_541CD4->resend(client->unk004, data, size, reliable);
    }
    return 0;
}

int netIsActive(void)
{
    return dword_76B108;
}

void sub_353400(NetSettings *s)
{
    GameLimits *type;

    sub_69640();
    if (s->stage != byte_7DE454)
        s->stage = byte_7DE454;
    if (s->rules != byte_7DE456)
        s->rules = byte_7DE456;
    s->flag0 = g_gameFlags & 1;
    s->flag1 = (g_gameFlags >> 1) & 1;
    s->flag2 = (g_gameFlags >> 2) & 1;
    s->flag3 = (g_gameFlags >> 3) & 1;
    s->flag10 = (g_gameFlags >> 10) & 1;
    s->flag12 = (g_gameFlags >> 12) & 1;
    s->flag18 = (g_gameFlags >> 18) & 1;
    s->flag19 = (g_gameFlags >> 19) & 1;
    s->flag24 = (g_gameFlags >> 24) & 1;
    s->flag4 = (g_gameFlags >> 4) & 1;
    s->flag5 = (g_gameFlags >> 5) & 1;
    type = &sub_69640()->types[byte_7DE455];
    s->unk24 = type->unk08;
    s->unk20 = type->unk0C;
    s->unk60 = dword_7DE474 != 0;
    s->publicSlots = sub_35E670();
    s->privateSlots = sub_35E690();
    s->filledSlots = sub_35E660();
    s->numPlayers = 16 - sub_356290();
    s->isFull = s->publicSlots == 0;
}

void sub_353530(void)
{
    __int64 old[26];

    memcpy(old, &dword_79E620, sizeof(dword_79E620));
    sub_353400(&dword_79E620);
    if (memcmp(old, &dword_79E620, sizeof(dword_79E620))) {
        if (dword_76B130)
            sub_349E0(&dword_79E620);
        else if (frontVars.kind == 13)
            sub_30B20(&dword_79E620);
    }
}

void sub_3535B0(void) { sub_3526E0(); }

void sub_3535C0(void)
{
    dword_76B0A4 = 0;
    sub_352680();
}

int sub_3535D0(void)
{
    dword_76B100 = 0;
    dword_76B104 = 1;
    memset(&dword_76ADE0, 0, sizeof(dword_76ADE0));
    memset(dword_76ADF8, 0, 0xC800);
    poolInit(&dword_76ADE0, 256, dword_76ADF8, 200);
    memset(dword_76ADF0, 0, MAX_PENDING * sizeof(NetPending));
    memset(dword_778480, 0, sizeof(dword_778480));
    memset(dword_7786E0, 0, sizeof(dword_7786E0));
    return off_541CD4->unk08();
}

/* poll driver startup; 1 once the network is running */
int sub_353660(void)
{
    switch (dword_76B12C) {
    case 1:
        if (off_541CD4->opened()) {
            sub_3535D0();
            dword_76B12C = 2;
        }
        break;
    case 2:
        if (off_541CD4->ready()) {
            dword_76B104 = 0;
            dword_76B108 = 1;
            return 1;
        }
        break;
    }
    return 0;
}

void sub_3536B0(void)
{
    if (dword_76B108 && !dword_76B10C) {
        dword_76B100 = 0;
        dword_76B10C = 1;
        poolReset(&dword_76ADE0);
        off_541CD4->close();
    }
}

char *sub_3536F0(int slot)
{
    NetPlayer *s;

    if (dword_76B108) {
        s = &unk_777240[slot];
        if (dword_76B130 && s->guest > 0)
            return byte_4766D8;
        if (s->clan[0])
            return s->clan;
        if (dword_76B130 && (sub_3560C0(s) || (!s->client && slot < 4)))
            return sub_35DE70();
    }
    return 0;
}

/* host: send to every client but one; client: send to the host */
void sub_353990(NetClient *except, int type, void *data, int size, int reliable, int playingOnly)
{
    int i;
    __int64 packet[32];

    if (dword_76B108) {
        if (netIsHost()) {
            for (i = 0; i < MAX_CLIENTS; i++) {
                if (dword_774180[i].numPlayers > 0 && &dword_774180[i] != except && dword_774180[i].state != 9
                    && (dword_774180[i].state == 5 || dword_774180[i].state == 6 || dword_774180[i].state == 7
                        || dword_774180[i].state == 8 || !playingOnly)
                    && (dword_774180[i].state != 4 || reliable)) {
                    memcpy(packet, data, size);
                    netSendPacket(&dword_774180[i], type, packet, size, reliable, playingOnly);
                }
            }
        } else {
            netSendPacket(&dword_774180[dword_774040.client], type, data, size, reliable, playingOnly);
        }
    }
}

void netSendToAll(NetClient *except, int type, void *data, int size, int reliable)
{
    sub_353990(except, type, data, size, reliable, 0);
}

char *netPlayerName(int slot)
{
    PlayerSlot *player;

    if (dword_76B108) {
        NetPlayer *p = &unk_777240[slot];
        if (p->name[0])
            return p->name;
        if (dword_76B130 && (sub_3560C0(p) || (!p->client && slot < 4)))
            return sub_373A0(slot);
    }
    if (onlineIsLive() && ((!dword_76B108 && slot < g_numPlayers) || sub_3560C0(&unk_777240[slot])
                           || (netIsClient() && dword_774028 && dword_774028->state == 1)))
        return sub_373A0(slot);
    player = playerSlotGet(slot);
    if (player)
        return player->info->name;
    return 0;
}

/* tells a client which reliable packets have arrived since the last time, and keeps their numbers */
static void sub_353AC0(NetClient *client)
{
    if (client->numNew) {
        __int64 packet[32];
        unsigned char *p = (unsigned char *)packet + 4;
        int i;

        *p++ = (unsigned char)client->numNew;
        for (i = 0; i < client->numNew; i++) {
            *(unsigned short *)p = client->newNumbers[i];
            p += 2;
        }
        netSendPacket(client, 61, packet, p - (unsigned char *)packet, 0, 0);
        memcpy(client->received[1], client->received[0], sizeof(client->received) - sizeof(client->received[0]));
        memcpy(client->received[0], client->newNumbers, sizeof(client->newNumbers));
        memset(client->newNumbers, 0, sizeof(client->newNumbers));
        client->numNew = 0;
    }
}

/* the same for all */
void sub_353BD0(void)
{
    int i;

    for (i = 0; i < MAX_CLIENTS; i++)
        sub_353AC0(&dword_774180[i]);
    dword_76B0F8 = 0;
}

/* player name as shown in the lobby */
char *netPlayerLabel(int slot)
{
    char *name = sub_3536F0(slot);
    NetPlayer *s = &unk_777240[slot];
    int guest;

    if (!sub_3568C0(slot) && !dword_76B158)
        return byte_4766D8;
    guest = s->guest;
    if (onlineIsLive()) {
        if (guest > 0) {
            sprintf(byte_76AE00[slot], "%s %d : %s", sub_3D7B0(43), guest, netPlayerName(slot));
            return byte_76AE00[slot];
        }
        if (name) {
            sprintf(byte_76AE00[slot], "[%s] %s", name, netPlayerName(slot));
            return byte_76AE00[slot];
        }
    }
    sprintf(byte_76AE00[slot], "%s", netPlayerName(slot));
    return byte_76AE00[slot];
}

static __forceinline void writeFrom(unsigned char **p, void *from, int size)
{
    memcpy(*p, from, size);
    *p += size;
}

/* tell a machine that a client joined, with its players */
void sub_353CE0(NetClient *to, int client, int count, NetJoinName *names, ClanTag *clan, unsigned char *slots, OnlineId *ids)
{
    unsigned char packet[256];
    unsigned char *p = packet + sizeof(NetHeader);
    int i;
    int size = off_541CD4->addressSize();

    *p++ = client;
    *p++ = byte_541CD8;
    if (netIsHost())
        *p++ = 0;
    else
        *p++ = sub_35790();
    *p++ = count;
    if (!sub_31FE0())
        *p++ = sub_2FB00(0);
    else
        *p++ = 0;
    for (i = 0; i < count; i++) {
        writeFrom(&p, &names[i], sizeof(NetJoinName));
        if (dword_76B130) {
            if (clan && i == 0)
                writeFrom(&p, clan, sizeof(ClanTag));
            if (i == 0)
                writeFrom(&p, ids, sizeof(OnlineId));
        }
        *p++ = slots[i];
    }
    memcpy(p, off_541CD4->getAddress(client), size);
    p += size;
    netSendPacket(to, 43, packet, p - packet, 1, 0);
}

/* introduce everyone already in the session to a new client */
void sub_353E50(NetClient *to)
{
    int i, j;
    NetJoinName names[4];
    OnlineId ids[4];
    unsigned char slots[4];
    char clan[9];

    if (to->state == 6 || to->state == 5 || to->state == 7)
        return;
    dword_774180[to->index].state = 3;
    for (i = 0; i < MAX_CLIENTS; i++) {
        NetClient *from = &dword_774180[i];
        if ((dword_774180[from->index].flags & 1) && (dword_774180[from->index].flags & 2) && i != to->index) {
            memset(clan, 0, sizeof(clan));
            strncpy(clan, from->players[0]->clan, 8);
            for (j = 0; j < from->numPlayers; j++) {
                strncpy(names[j].text, from->players[j]->name, 30);
                slots[j] = from->players[j]->index;
                if (dword_76B130)
                    ids[j] = *sub_35E220(from->players[j]->index);
            }
            sub_353CE0(to, from->index, from->numPlayers, names, (ClanTag *)clan, slots, ids);
        }
    }
    sub_352A40(to);
}

/* send a message of any size as a series of packets */
int netSendMessage(NetClient *client, int type, void *data, int size, int reliable)
{
    __int64 buffer[32];
    NetFragment *packet = (NetFragment *)buffer;
    unsigned char *p, *src;
    int left = size;
    int index = 0;
    int count = (int)ceil(size * (1.0f / 239.0f));
    int part;

    src = data;
    while (left) {
        part = left;
        if (part >= 239)
            part = 239;
        memset(packet, 0, 255);
        packet->message = dword_76B124;
        packet->type = type;
        packet->index = index;
        packet->count = count;
        packet->size = part;
        memcpy(packet->data, src, part);
        p = packet->data + part;
        if (client)
            netSendPacket(client, 46, packet, p - (unsigned char *)packet, reliable, 0);
        else
            sub_353990(dword_774028, 46, packet, p - (unsigned char *)packet, reliable, 0);
        left -= part;
        src += part;
        index++;
    }
    return ++dword_76B124;
}

int sub_354110(int a1, char *a2, int a3, int a4)
{
    return netSendPacket(&dword_774180[dword_774040.client], a1, a2, a3, a4, 0);
}

/* tell the others about our local players and headset */
void sub_354150(void)
{
    int i;
    unsigned char packet[256];
    unsigned char *p = packet + sizeof(NetHeader);

    *p++ = dword_774028->numPlayers;
    *p++ = dword_774028->unk2FA[0];
    *p++ = dword_774028->index;
    for (i = 0; i < dword_774028->numPlayers; i++) {
        *p++ = dword_774028->players[i]->character;
        *p++ = dword_774028->players[i]->variant;
        *p++ = dword_774028->players[i]->team;
    }
    if (sub_2FB00(0) && !sub_31FE0()) {
        dword_774028->flags |= 0x20;
        *p++ = 1;
    } else {
        dword_774028->flags &= ~0x20;
        *p++ = 0;
    }
    if (netIsClient())
        netSendPacket(&dword_774180[dword_774040.client], 58, packet, p - packet, 1, 0);
    else
        sub_353990(dword_774028, 58, packet, p - packet, 1, 0);
}

/* bring a client up to date with the match rules */
static void sub_354240(NetClient *client)
{
    int i;

    dword_774040.unk0E8 = sub_2BE730();
    memcpy(&dword_774040.bots, sub_2D3A30(0), sizeof(dword_774040.bots));
    sub_2D39E0(&dword_774040.bots);
    dword_774040.unk134 = dword_7613D0;
    frontVars.setup.unk99 = byte_541CD8;
    if (onlineIsLive()) {
        frontVars.setup.slots[0] = sub_35E670();
        frontVars.setup.slots[1] = sub_35E690();
        frontVars.setup.slots[2] = sub_35E660();
    }
    memcpy(dword_774040.rules, &frontVars.setup, sizeof(dword_774040.rules));
    dword_774040.talking = 0;
    for (i = 0; i < MAX_CLIENTS; i++)
        if (dword_774180[i].flags & 0x20)
            dword_774040.talking |= 1 << i;
    if (client->state >= 3)
        netSendMessage(client, 44, &dword_774040, 320, 1);
}

/* give a client the network addresses of all the others */
void sub_354370(NetClient *client)
{
    unsigned char packet[1024];
    unsigned char *p = packet;
    int i, sent, size, count;

    if (!netIsHost())
        return;
    count = 0;
    size = off_541CD4->addressSize();
    sent = 0;
    for (i = 0; i < MAX_CLIENTS; i++)
        if ((dword_774180[i].flags & 2) && dword_774180[i].index != dword_774028->index)
            count++;
    *p++ = count;
    for (i = 0; sent < count; i++) {
        if ((dword_774180[i].flags & 2) && dword_774180[i].index != dword_774028->index) {
            void *address = off_541CD4->getAddress(i);
            *p++ = i;
            memcpy(p, address, size);
            p += size;
            sent++;
        }
    }
    netSendMessage(client, 57, packet, p - packet, 1);
}

/* as netSetState, with the two stores the other way round */
static __inline void netStep(int state)
{
    dword_76B1A8 = 0;
    dword_76B1A4 = state;
}

/* one step of the state machine of a network game. */
void sub_3544B0(void)
{
    dword_76B1A8 += dword_4E7940;
    switch (dword_76B1A4) {
    case 0:
        dword_76B100 = 0;
        break;
    case 1:
        netStep(11);
        dword_76B110 = 0;
        break;
    case 2:
        if (off_541CD4->unk3C())
            netSetState(3);
        dword_76B110 = 0;
        break;
    case 3: {
        void (*close)(void) = off_541CD4->unk64;

        if (close) {
            char packet[256];

            dword_76B138 = 0;
            close();
            sub_354110(56, packet, 4, 1);
            netStep(4);
        } else {
            netStep(6);
        }
        break;
    }
    case 4:
        if (dword_76B138) {
            off_541CD4->unk5C();
            netStep(5);
        }
        break;
    case 5: {
        int result = off_541CD4->unk60();

        if (result) {
            if (result == 1) {
                off_541CD4->unk64();
                netStep(6);
            } else if (result == 2) {
                off_541CD4->unk64();
                sub_356BB0("d:/build/game/net/network.c", 1433, 1);
            }
        }
        break;
    }
    case 6: {
        OnlineId ids[4];
        unsigned char slots[4];
        NetJoinName names[4];
        char clan[9];
        int i;

        dword_76B110 = 0;
        memset(slots, 0, sizeof(slots));
        memset(names, 0, sizeof(names));
        if (sub_35DE70())
            strncpy(clan, sub_35DE70(), 9);
        else
            memset(clan, 0, sizeof(clan));
        for (i = 0; i < dword_774028->numPlayers; i++) {
            /* a guess: the original reads dword_76B130 here and does nothing with it; perhaps the two names were different once */
            strncpy(names[i].text, dword_76B130 ? netPlayerName(i) : netPlayerName(i), 30);
            if (dword_76B130)
                ids[i] = *sub_35E240(i);
            else
                memset(&ids[i], 0, sizeof(ids[i]));
        }
        sub_353CE0(&dword_774180[dword_774040.client], dword_774028->index, dword_774028->numPlayers, names, (ClanTag *)clan, slots, ids);
        netStep(7);
        break;
    }
    case 7: case 9: case 10: case 13:
        dword_76B110 = 0;
        break;
    case 8:
        dword_76B110 = 0;
        sub_356350();
        netStep(12);
        break;
    case 11:
        dword_76B110 = 0;
        if (dword_76B1A8 > dword_4E8CEC * 1.5f) {
            int i;

            dword_76B1A8 = 0;
            for (i = 0; i < MAX_CLIENTS; i++)
                sub_354240(&dword_774180[i]);
            sub_354150();
            sub_344E0();
        }
        break;
    case 12:
        dword_76B110 = 0;
        if (dword_76B1A8 > dword_4E8CEC * 2) {
            dword_76B1A8 = 0;
            sub_354150();
        }
        break;
    case 14:
        dword_76B110 = 1;
        break;
    case 15:
        dword_76B110 = 1;
        dword_76B134 += dword_4E7940;
        if (netIsHost() && dword_76B134 > dword_4E8CEC && dword_7DE30C != 9) {
            dword_76B134 = 0;
            sub_3576B0();
            sub_359970(dword_774028, 1);
        }
        if (dword_76B0F0 > dword_76B0EC) {
            int i;

            dword_76B0EC = dword_76B0F0;
            if (netIsHost()) {
                sub_353530();
                sub_35DB60();
                if (byte_7DE456 == 12)
                    sub_35A120();
                else if (byte_7DE456 == 18)
                    sub_35A5C0();
                else if (byte_7DE455 == 3)
                    sub_359D30();
            } else {
                sub_35BD70();
            }
            if (dword_774028) {
                for (i = 0; i < dword_774028->numPlayers; i++) {
                    sub_358EB0(dword_774028->players[i]);
                    sub_358F40(dword_774028->players[i]);
                }
            }
        }
        if (dword_76B0F0 > dword_76B0F4 + 10) {
            dword_76B0F4 = dword_76B0F0;
            sub_35A480();
        }
        debugNull();
        break;
    case 16:
        if (netIsHost())
            sub_3592C0();
        netStep(17);
        dword_76B110 = 0;
        break;
    case 17:
        if (netIsHost())
            netStep(11);
        else
            netStep(12);
        break;
    }
}

int sub_355030(void *data)
{
    char packet[256];

    if (sub_32010()) {
        memcpy(g_mapData, data, 0x8000);
        dword_78CC00.unk00 = *(int *)sub_32A5B0(g_mapData, 0xC77668);
    }
    return netSendPacket(&dword_774180[dword_774040.client], 49, packet, 4, 1, 0);
}

void sub_3550A0(NetClient *client)
{
    if (dword_76B1A4 != 15) {
        dword_76B0A4 |= 1 << client->index;
        return;
    }
    if (client->state != 5 && client->state != 6 && client->state != 7) {
        dword_774180[client->index].state = 4;
        client->unk035 = 0;
        byte_7DE499 = byte_541CD8;
        dword_7DE340.unk99 = byte_541CD8;
        frontVars.setup.unk99 = byte_541CD8;
        memcpy(dword_774040.rules, &dword_7DE340, sizeof(dword_774040.rules));
        netSendMessage(client, 59, &dword_774040, 320, 1);
    }
}

static __forceinline void readInto(unsigned char **p, void *to, int size)
{
    memcpy(to, *p, size);
    *p += size;
}

/* a machine that joins, with its players: the host takes it in and tells the others, a client writes down what it is told */
void sub_354A00(NetClient *client, unsigned char *p)
{
    unsigned char packet[256];
    char address[128];
    NetJoinName names[4];
    OnlineId ids[4];
    char clan[4][16];
    unsigned char slots[4];
    int from = readByte(&p);
    unsigned char state = readByte(&p);
    int private = readByte(&p);
    int count = readByte(&p);
    int guest = readByte(&p);
    int size = off_541CD4->addressSize();
    int i;

    if (netIsClient())
        byte_541CD8 = state;
    for (i = 0; i < count; i++) {
        readInto(&p, &names[i], sizeof(NetJoinName));
        if (dword_76B130) {
            if (i == 0) {
                readInto(&p, clan[i], sizeof(ClanTag));
            } else {
                sprintf(clan[i], sub_3D7B0(44));
            }
        } else {
            clan[i][0] = 0;
        }
        if (dword_76B130 && i == 0) {
            readInto(&p, &ids[i], sizeof(OnlineId));
        }
        slots[i] = readByte(&p);
        if (i != 0)
            netIsClient();
    }
    memcpy(address, p, size);
    if (netIsHost()) {
        if (dword_76B1A4 == 11 || dword_76B1A4 == 15) {
            int room = sub_356290();

            if (dword_774180[client->index].flags & 2)
                return;
            if (count > room || (dword_76B130 && !sub_35E590(1 - private, count))) {
                sub_35BEF0(client, 1);
                return;
            }
            client->numPlayers = count;
            dword_774180[client->index].state = 2;
            for (i = 0; i < count; i++) {
                NetPlayer *player = sub_356130(client);

                player->guest = i;
                client->players[i] = player;
                client->players[i]->flags |= 1;
                sub_3561B0(player, sub_69D90(player->index, names[i].text, 0));
                strncpy(player->name, player->player->info->name, 30);
                strncpy(player->clan, clan[i], 8);
                slots[i] = player->index;
                if (sub_356DE0()) {
                    Player *p = &g_players[player->index];

                    if (p && p->prop)
                        p->prop->life = 0;
                }
                frontVars.setup.unk00++;
                if (dword_76B130) {
                    int kind = sub_35E5C0(1 - private);

                    if (kind == 0)
                        player->flags &= ~4;
                    else if (kind == 1)
                        player->flags |= 4;
                    sub_35E1D0(player->index, &ids[i]);
                }
            }
            client->flags |= (guest ? 0x20 : 0) | 2;
            for (i = 0; i < MAX_CLIENTS; i++) {
                NetClient *to = &dword_774180[i];

                if ((dword_774180[to->index].flags & 1) && to != dword_774028)
                    sub_353CE0(to, from, count, names, (ClanTag *)clan, slots, ids);
            }
        }
    } else {
        NetClient *machine;

        if (from == dword_774028->index && dword_76B1A4 == 7) {
            dword_774180[dword_774028->index].state = 3;
            netSetState(8);
            dword_76B114 = 0;
        }
        if (dword_774028->state != 3 && dword_774028->state != 5)
            return;
        machine = &dword_774180[from];
        if (!(dword_774180[from].flags & 1))
            sub_356020(from, from, count);
        else if (machine != dword_774028 && machine->numPlayers != count)
            machine->numPlayers = count;
        if (machine != dword_774028 && off_541CD4->addClient)
            off_541CD4->addClient(machine->index, address);
        if (!(dword_774180[machine->index].flags & 2)) {
            for (i = count - 1; i >= 0; i--) {
                NetPlayer *player = &unk_777240[slots[i]];

                sub_3560E0(slots[i], machine);
                player->guest = i;
                if (dword_76B130) {
                    if (from == dword_774028->index)
                        sub_35E1D0(player->index, sub_35E240(i));
                    else
                        sub_35E1D0(player->index, &ids[i]);
                }
                machine->players[i] = player;
                machine->players[i]->flags |= 1;
                machine->flags |= (guest ? 0x20 : 0) | 2;
                if (from == dword_774028->index) {
                    PlayerSettings *settings = sub_69620(i);

                    player->character = U8(settings, 0x60);
                    player->variant = U8(settings, 0x64);
                    playerSlotMove(player->index, i);
                } else {
                    sub_3561B0(player, sub_69D90(player->index, names[i].text, 0));
                }
                player->player = playerSlotGet(player->index);
                strncpy(player->name, names[i].text, 30);
                strncpy(player->clan, clan[i], 8);
            }
        }
        if (from == dword_774028->index) {
            sub_354150();
            p = packet + sizeof(NetHeader);
            netSendPacket(client, 47, packet, p - packet, 1, 0);
        }
        sub_352A40(machine);
    }
}

/* the state of the session has come from the host: while joining (45, 59) the game goes on from here */
void sub_352BC0(NetClient *client, unsigned char *p, int type)
{
    NetSession session;
    int i;

    if (dword_76B1A4 == 16 || dword_76B1A4 == 18 || dword_76B1A4 == 10)
        return;
    memcpy(&session, p, sizeof(session));
    if (dword_76B1A4 == 7 || dword_76B1A4 == 12 || dword_76B1A4 == 8 || dword_76B1A4 == 6 || session.unk138) {
        memcpy(&dword_774040, &session, sizeof(session));
        if ((session.unk138 || type == 45 || type == 59) && ((GameSetup *)dword_774040.rules)->stage == 100 && !sub_32010()) {
            sub_3591E0(3);
            sub_356BB0("d:/build/game/net/network.c", 2857, 1);
            return;
        }
        dword_76B114 = 1;
        sub_356600(&dword_774040);
        memcpy(&frontVars.setup, dword_774040.rules, sizeof(GameSetup));
        frontVars.unk2C = sub_64E20(((GameSetup *)dword_774040.rules)->stage);
        dword_7613D0 = dword_774040.unk134;
        if (onlineIsLive())
            sub_35E6A0(FIELD(char, &frontVars.setup, 0x9C), FIELD(char, &frontVars.setup, 0x9D), FIELD(char, &frontVars.setup, 0x9E));   /* slots[]; with the
                field the compiler reads all three in one load, the original does not */
        sub_2BE740(dword_774040.unk0E8);
        sub_2D39E0(&dword_774040.bots);
        byte_541CD8 = frontVars.setup.unk99;
        for (i = 0; i < MAX_CLIENTS; i++) {
            if ((unsigned short)(dword_774040.talking & (1 << i)))
                dword_774180[i].flags |= 0x20;
            else
                dword_774180[i].flags &= ~0x20;
        }
        for (i = 0; i < 16; i++)
            unk_777240[i].unk108 = -1;
        if (session.unk138 && ((GameSetup *)dword_774040.rules)->unk99 != byte_7DE499) {
            memcpy(&frontVars.setup, dword_774040.rules, sizeof(GameSetup));
            sub_2D38C0();
        } else if ((type == 45 || type == 59) && dword_76B1A4 != 15) {
            if (type == 59)
                dword_76B118 = 1;
            memcpy(&frontVars.setup, dword_774040.rules, sizeof(GameSetup));
        } else {
            return;
        }
        dword_76B1A4 = 10;
        dword_76B1A8 = 0;
    }
}

/* handles a packet: the first group only while a match is running (dword_76B110) */
void sub_355130(NetClient *client, int type, unsigned char *p, void *data, int size)
{
    if (!(dword_774180[client->index].flags & 1))
        return;
    if (dword_76B110) {
        switch (type) {
        case 70:
            sub_359880(p);
            return;
        case 67:
            sub_3597A0(p);
            return;
        case 13:
            sub_35D980(client, p);
            return;
        case 68:
            sub_35C4B0(client, p);
            return;
        case 64:
            sub_35A0F0(p);
            return;
        case 55:
            sub_359DB0(p);
            return;
        case 54:
            if (netIsHost())
                netSendToAll(client, type, data, size, 1);
            sub_35AA20(p);
            return;
        case 16:
        case 17:
            if (sub_35A770(client, p, type, size))
                netSendToAll(client, 16, data, size, 1);
            return;
        case 18:
        case 19:
            if (sub_35AB10(client, p, type, size))
                netSendToAll(client, 18, data, size, 1);
            return;
        case 20:
        case 21:
            if (sub_35AFE0(client, p, type, size))
                netSendToAll(client, 20, data, size, 1);
            return;
        case 22:
            sub_35B190(p);
            return;
        case 27:
            sub_35B540(p);
            return;
        case 28:
        case 29:
            if (sub_35AD90(client, p, type, size))
                netSendToAll(client, 28, data, size, 1);
            return;
        case 30:
        case 31:
            if (sub_3580D0(client, p, type, size))
                netSendToAll(client, 30, data, size, 1);
            return;
        case 25:
            sub_357E50(p);
            return;
        case 26:
            sub_358060(p);
            return;
        case 23:
            sub_35A6F0(p);
            return;
        case 24:
            sub_357D30(p);
            return;
        case 35:
            sub_357D70(p);
            return;
        case 36:
            sub_35C740(p);
            return;
        case 1:
            sub_359330(p);
            return;
        case 39:
            sub_35A270(client, p);
            return;
        case 40:
            sub_35A670(client, p);
            return;
        case 38:
            sub_3576B0();
            return;
        case 37:
            sub_3578A0(client, p);
            return;
        case 33:
            sub_35A590(client, p);
            return;
        case 42:
            debugNull(p);
            return;
        case 34:
            sub_3596F0(p);
            return;
        case 60:
            sub_358590(p);
            return;
        case 15:
            if (netIsHost())
                netSendToAll(client, type, data, size, 1);
            sub_358E60(p);
            return;
        case 41:
            if (netIsHost())
                netSendToAll(client, type, data, size, 1);
            sub_359100(p);
            return;
        case 8:
        case 32:
            return;
        }
    }
    switch (type) {
    case 49:
        sub_3550A0(client);
        break;
    case 14:
        sub_35D7A0(p);
        break;
    case 63:
        sub_359F40(client, p);
        if (netIsHost())
            netSendToAll(client, 63, data, size, 1);
        break;
    case 53:
        debugNull(*p);
        break;
    case 61:
        sub_3532F0(p, client);
        break;
    case 10:
        sub_357510(p);
        if (netIsHost())
            netSendToAll(client, 10, data, size, 1);
        break;
    case 62:
        sub_357B70();
        break;
    case 50:
        sub_3574C0(client);
        break;
    case 69:
        sub_64C60((char *)p);
        break;
    case 43:
        sub_354A00(client, p);
        break;
    case 58:
        sub_353200(p);
        if (netIsHost())
            netSendToAll(client, 58, data, size, 1);
        break;
    case 44:
    case 45:
    case 59:
        sub_352BC0(client, p, type);
        break;
    case 48:
        sub_355030(p);
        break;
    case 57:
        sub_3528A0(p);
        break;
    case 56:
        sub_354370(client);
        break;
    case 46:
        sub_352DF0(p, client);
        break;
    case 6:
        if (netIsHost())
            netSendToAll(client, 6, data, size, 1);
        break;
    case 47:
        sub_353E50(client);
        break;
    case 7:
        sub_35DA10(client, p);
        break;
    case 0:
        sub_35BEF0(client, 0);
        break;
    case 1:
    case 66:
        return;
    case 11:
        sub_3592F0();
        break;
    }
}

/* what the second byte of a packet stands for: its low half, and from which byte of the data the rest comes */
static __inline unsigned char packetKey(unsigned char *packet, unsigned char size)
{
    if ((unsigned char)(size - 4) == 0)
        return packet[1] & 0xF;
    return (packet[4 + (packet[1] >> 4)] ^ packet[1]) & 0xF;
}

/* all packets that have arrived */
static void sub_3557D0(void)
{
    unsigned char packet[256];
    int from, size;

    if (dword_76B108) {
        while (off_541CD4->receive(&from, packet, &size)) {
            int length = size;
            NetClient *client = &dword_774180[from];

            if (!sub_65F20()) {
                int type = packet[0];
                int number = *(unsigned short *)&packet[2];
                int sum = 0;
                int i;
                unsigned char key;

                for (i = 0; i < size - 4; i++)
                    sum += packet[4 + i];
                key = packetKey(packet, length);
                if (packet[1] && key != (byte_541CD8 & 0xF)) {
                    if (netIsHost()) {
                        client->unk035++;
                        if (client->unk035 >= 60) {
                            client->unk035 = 0;
                            sub_3563C0(client);
                        }
                    }
                } else {
                    if (sum != (sum & 0xFFFF))
                        dword_76B0E0++;
                    dword_76B0C4 += size;
                    if (length != size)
                        dword_76B0DC++;
                    else {
                        dword_76B0D8++;
                        if (number) {
                            int known = sub_3532B0(client, number);

                            client->newNumbers[client->numNew++] = number;
                            if (client->numNew == 32)
                                sub_353AC0(client);
                            if (known)
                                continue;
                        }
                        if (dword_774180[client->index].flags & 1) {
                            client->unk308 = dword_7497A8;
                            sub_355130(client, type, &packet[4], packet, size);
                        }
                    }
                }
            }
        }
    }
}

/* the network, once in each frame */
void sub_3559A0(void)
{
    int i, k;

    if (dword_76B108) {
        dword_76B0F0 = dword_7497A8 / (dword_4E8CEC / 8);
        off_541CD4->unk1C();
        padClearSim();
        sub_3557D0();
        if (dword_774028)
            sub_3527E0(dword_774028->numPlayers);
        else
            sub_438B0();
        if (onlineIsLive() && dword_774028) {
            if (sub_2FB00(0) && !sub_31FE0())
                dword_774028->flags |= 0x20;
            else
                dword_774028->flags &= ~0x20;
        }
        if (dword_7DE30C != 9 && dword_76B1A4 == 15 && dword_774180[dword_774040.client].numPlayers == 0)
            dword_76B100 = 1;
        if (netIsClient() && dword_7497A8 - dword_774180[dword_774040.client].unk308 > dword_4E8CEC * 30
                && dword_774180[dword_774040.client].unk308 > -1 && dword_76B1A4 > 2)
            dword_76B100 = 1;
        else if (onlineIsLive() && dword_774180[dword_774040.client].unk308 == -1)
            dword_774180[dword_774040.client].unk308 = dword_7497A8;
        if (netIsHost() && (dword_7DE30C == 7 || dword_7DE30C == 4 || dword_7DE30C == 6 || dword_7DE30C == 5)) {
            for (i = 0; i < MAX_CLIENTS; i++) {
                NetClient *client = &dword_774180[i];

                if (dword_774028 && (client->flags & 1) && i != dword_774028->index) {
                    int limit = dword_4E8CEC * 30;

                    if (client->state == 4)
                        limit = dword_4E8CEC * 60;
                    if (dword_7497A8 - client->unk308 > limit && client->unk308 > -1)
                        sub_35BEF0(client, 0);
                }
            }
        }
        if (!dword_76B128 && (!off_541CD4->unk40() || dword_76B100)) {
            if (dword_79094C == 101) {
                if (dword_76B100)
                    sub_1CBC90();
                else
                    sub_1CBD00();
            } else {
                if (dword_76B11C != 1) {
                    if (!off_541CD4->unk40()) {
                        sub_2EC850(6174);
                        sub_35EA20(3);
                    } else {
                        sub_2EC850(6173);
                        sub_35EA20(0);
                    }
                }
                dword_76B11C = 1;
            }
        }
        if (dword_541C60 == -1) {
            dword_541C60 = dword_7497A8;
            if (dword_76B130 && dword_79094C != 101) {
                sub_35EAF0();
                sub_35EC20(0, 142, 1);
                sub_35ECC0();
                sub_35EAF0();
                sub_35EC20(0, 292, 1);
                sub_35ECC0();
            }
        }
        if ((dword_7497A8 - dword_541C60) / 60 > dword_76B0A0) {
            dword_76B0A0 = (dword_7497A8 - dword_541C60) / 60;
            dword_76B0BC = dword_76B0A8;
            dword_76B0B0 = dword_76B0AC;
            dword_76B0AC = 0;
            dword_76B0B8 = dword_76B0B4;
            dword_76B0B4 = 0;
            dword_76B0C0 = dword_76B0A8 * (1.0f / 128.0f);
            dword_76B0A8 = 0;
            dword_76B0C8 = dword_76B0C4;
            dword_76B0CC = dword_76B0C4 * (1.0f / 128.0f);
            dword_76B0C4 = 0;
            dword_76B0D0 = dword_76B0C0 + dword_76B0D0;
            if (dword_76B0C0 > dword_76B0D4)
                dword_76B0D4 = dword_76B0C0;
            dword_76B0D4 -= 0.1f;
        }
        sub_352FF0();
        if (dword_76B0F8 > dword_4E8CEC / 3)
            sub_353BD0();
        dword_76B0F8 += dword_4E7940;
        sub_3544B0();
        if (!dword_76B108) {
            dword_76B108 = 0;
            dword_76B10C = 0;
            dword_76B0FC = 0;
        }
        if (dword_79094C <= 100) {
            for (i = 0; i < 16; i++) {
                if (sub_3568C0(i)) {
                    int found = 0;

                    for (k = 0; k < dword_74C37C; k++)
                        if (dword_7A3580[k]->index == g_chrs[i].index)
                            found = 1;
                    if (!found)
                        sub_15BCA0(g_chrs[i].prop);
                }
            }
            for (i = 0; i < dword_74C37C; i++) {
                Chr *chr = dword_7A3580[i];
                int found = 0;

                for (k = 0; k < 16; k++)
                    if (g_chrs[k].index == chr->index)
                        found = 1;
                if (!found)
                    sub_15BCC0(chr->prop);
            }
        }
    } else
        sub_438B0();
}

void sub_355F60(NetClient *client)
{
    int i;

    sub_3530F0(client->index);
    dword_774180[client->index].state = 0;
    client->unk028 = 0;
    client->unk030 = 0;
    client->unk02C = 0;
    client->numPlayers = 0;
    client->unk024 = 0;
    client->flags = 0;
    client->sendSeq = 1;
    client->unk009 = 0;
    client->unk036 = 0;
    client->numNew = 0;
    memset(client->newNumbers, 0, sizeof(client->newNumbers));
    memset(client->received, 0, sizeof(client->received));
    client->unk304 = 0;
    client->unk308 = -1;
    for (i = 0; i < 4; i++)
        client->players[i] = 0;
}
