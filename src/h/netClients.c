#include <string.h>
#include "net.h"
#include "actors.h"
#include "editor.h"
#include "game.h"
#include "profile.h"
#include "sound.h"
#include "rules.h"
#include "gamecalls.h"
#include "netcalls.h"
#include "frontvars.h"

void debugNull(int);
void sub_2F940(void);
int  sub_36620(int);
int  sub_34D60(void);


extern int dword_76B14C, dword_76B154, dword_76B144;
extern int  dword_76B148;
void sub_356D90(void);
extern int  dword_7787FC, dword_76B13C;
char *sub_35DE70(void);
void sub_35E190(void);
int  sub_353390(void);
extern int dword_76B158;
void sub_359E30(int kind, char value, int client);
void sub_359270(void), sub_35830(void), sub_2F9A0(void), sub_34D10(void), sub_3536B0(void);

int netIsHost(void)
{
    if (dword_79094C == 101)
        return dword_76B140 == 1;
    if (!netIsActive())
        return 1;
    return netIsActive() && dword_76B140 == 1;
}

int netIsClient(void)
{
    if (dword_79094C == 101)
        return dword_76B140 == 2;
    return netIsActive() && dword_76B140 == 2;
}

void sub_355F50(void)
{
    dword_76B140 = 2;
}

/* free client number for a machine bringing the given number of players, or -1 */
int sub_355FE0(int players)
{
    int i;

    if (!onlineIsLive() && players > sub_35E670())
        return -1;
    for (i = 0; i < MAX_CLIENTS; i++)
        if (!(dword_774180[i].flags & 1))
            return i;
    return -1;
}

void sub_356020(int client, int address, int numPlayers)
{
    if (client >= 0 && client < MAX_CLIENTS) {
        dword_774180[client].flags |= 1;
        dword_774180[client].index = client;
        dword_774180[client].unk004 = address;
        dword_774180[client].numPlayers = numPlayers;
        dword_774180[client].sendSeq = 1;
        dword_774180[client].unk009 = 0;
        dword_774180[client].unk036 = 0;
    }
}

/* local player number for a player slot, or -1 */
int sub_356080(int slot)
{
    int i;

    if (netIsActive()) {
        for (i = 0; i < dword_774028->numPlayers; i++)
            if (dword_774028->players[i]->index == slot)
                return i;
        return -1;
    }
    return slot;
}

/* player is on this machine */
int sub_3560C0(NetPlayer *player)
{
    if (player && player->client && player->client == dword_774028)
        return 1;
    return 0;
}

static void claimSlot(int slot, NetClient *client)
{
    unk_777240[slot].client = client;
    unk_777240[slot].index = slot;
    unk_777240[slot].unk044 = slot;
    unk_777240[slot].flags |= 1;
    unk_777240[slot].unk120 = 0;
    unk_777240[slot].unk108 = -1;
}

void sub_3560E0(int slot, NetClient *client)
{
    debugNull(-1);
    claimSlot(slot, client);
}

NetPlayer *sub_356130(NetClient *client)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (!unk_777240[i].client) {
            debugNull(-1);
            claimSlot(i, client);
            return &unk_777240[i];
        }
    }
    return 0;
}

void sub_3561B0(NetPlayer *slot, PlayerSlot *player)
{
    if (slot && player) {
        slot->player = player;
        dword_774040.numPlayers++;
    }
}

void sub_3561D0(NetPlayer *player)
{
    int local = sub_3560C0(player);

    player->client = 0;
    if ((player->flags & 1) && !local) {
        playerSlotRelease(player->player);
        dword_774040.numPlayers--;
    }
    memset(player->name, 0, sizeof(player->name));
    memset(player->clan, 0, sizeof(player->clan));
    player->flags = 0;
    player->player = 0;
    player->index = 0;
    player->unk118 = 0.0f;
    memset(&player->pad, 0xFF, sizeof(player->pad));
    memset(player->settings, 0xFF, sizeof(player->settings));
    memset(player->controls, 0xFF, sizeof(player->controls));
    player->unk108 = -1;
}

/* open player slots */
int sub_356290(void)
{
    int i;
    int used = 0;

    for (i = 0; i < 16; i++)
        if (unk_777240[i].flags & 1)
            used++;
    return 16 - used < 0 ? 0 : 16 - used;
}

int sub_3562E0(void)
{
    int i;
    int count = 0;

    for (i = 0; i < MAX_CLIENTS; i++)
        if (dword_774180[i].flags & 1)
            count++;
    return count;
}

int sub_356320(void)
{
    return 16 - sub_3562E0() > 0 ? 16 - sub_3562E0() : 0;
}

void sub_356350(void)
{
    if (!dword_76B14C) {
        if (onlineIsLive())
            sub_3A970(0, 0x420, sub_358D0());
        dword_76B14C = 1;
        if (sub_352880())
            sub_2F940();
    }
}

int sub_356390(void)
{
    return off_541CD4->unk38();
}

/* send the shared 32K buffer to a client */
void sub_3563A0(NetClient *client)
{
    netSendMessage(client, 48, g_mapData, 0x8000, 1);
}

/* host: tell everyone to load the next match */
/* sends the state of the match to a machine that joins */
void sub_3563C0(NetClient *client)
{
    if (dword_76B1A4 == 15 && (dword_7DE30C == 4 || dword_7DE30C == 5 || dword_7DE30C == 6 || dword_7DE30C == 7 || dword_7DE30C == 8)) {
        dword_774180[client->index].state = 4;
        client->unk035 = 0;
        byte_7DE499 = sub_352640();
        dword_7DE340.unk99 = sub_352640();
        frontVars.setup.unk99 = sub_352640();
        memcpy(dword_774040.rules, &dword_7DE340, sizeof(dword_774040.rules));
        if (U8(&dword_774040, 0x58) == 100)
            netSendMessage(client, 48, g_mapData, 0x8000, 1);
        else {
            int old = dword_774040.unk138;
            dword_774040.unk138 = 1;
            netSendMessage(client, 59, &dword_774040, sizeof(dword_774040), 1);
            dword_774040.unk138 = old;
        }
    }
}

int sub_356490(unsigned char *rules)
{
    int i;

    dword_76B1A4 = 10;
    dword_76B1A8 = 0;
    dword_774040.unk134 = dword_7613D0;
    dword_774040.unk0E8 = sub_2BE730();
    dword_774040.unk138 = dword_79094C != 101;
    memcpy(&dword_774040.bots, sub_2D3A30(1), sizeof(dword_774040.bots));
    sub_2D39E0(&dword_774040.bots);
    rules[153] = sub_352640();
    memcpy(dword_774040.rules, rules, sizeof(dword_774040.rules));
    for (i = 0; i < MAX_CLIENTS; i++) {
        if (dword_774180[i].state == 3 || dword_774180[i].state == 6 || dword_774180[i].state == 7 || dword_774180[i].state == 4) {
            dword_774180[i].state = 4;
            dword_774180[i].unk035 = 0;
        }
    }
    return netSendMessage(0, 45, &dword_774040, 320, 1);
}

void sub_356560(void)
{
    if (sub_352880() && dword_76B150) {
        while (!sub_36620(1))
            ;
        if (dword_76B154)
            while (!sub_34D60())
                ;
    }
    dword_76B150 = 0;
}

int sub_3565B0(void)
{
    if (sub_352880() && dword_76B150) {
        if (!sub_36620(0))
            return 0;
        if (dword_76B154 && !sub_34D60())
            return 0;
    }
    dword_76B150 = 0;
    dword_76B154 = 0;
    return 1;
}

void sub_356600(NetSession *session)
{
    dword_774040 = *session;
}

static __inline void clearClient(NetClient *client, int i)
{
    client->flags &= ~0x11;
    client->sendSeq = 1;
    client->unk009 = 0;
    client->unk028 = 0;
    client->unk030 = 0;
    client->unk02C = 0;
    client->unk304 = 0;
    client->unk308 = -1;
}

/* no session, no players and no other machines
   NONMATCHING: the stores of the unrolled second loop are in another order; differential test SAME */
void sub_356620(void)
{
    int i;

    memset(&dword_774040, 0, sizeof(dword_774040));
    for (i = 0; i < 16; i++) {
        NetPlayer *player = &unk_777240[i];
        sub_3561D0(player);
        player->index = i;
        memset(&player->pad, 0xFF, sizeof(player->pad));
        memset(player->settings, 0xFF, sizeof(player->settings));
        memset(player->controls, 0xFF, sizeof(player->controls));
        player->unk108 = -1;
        player->unk118 = 0.0f;
        player->padTime = 0;
        player->unk110 = 0;
    }
    for (i = 0; i < MAX_CLIENTS; i++) {
        clearClient(&dword_774180[i], i);
        { NetClient *c = &dword_774180[i]; c->index = i; c->state = 0; }
    }
    dword_76B148 = 0;
    sub_356D90();
}

int sub_3567C0(void)
{
    if (netIsActive() && dword_774028 && dword_774028->numPlayers < g_numPlayers)
        return dword_774028->numPlayers;
    if (g_numPlayers > 4)
        return dword_5236C4;
    return g_numPlayers;
}

void sub_3567F0(int value)
{
    dword_76B144 = value;
}

/* player slot of a local player */
int sub_356800(int local)
{
    if (dword_79094C == 101)
        return local;
    if (netIsActive() && !dword_774028)
        return local;
    if (netIsActive() && !dword_774028->players[local])
        return local;
    else if (netIsActive() && dword_774028->numPlayers <= g_numPlayers)
        return dword_774028->players[local]->index;
    else
        return local;
}

int sub_356870(int local)
{
    if (netIsActive() && !dword_774028)
        return local;
    if (netIsActive() && !dword_774028->players[local])
        return local;
    if (netIsActive())
        return dword_774028->players[local]->index;
    return local;
}

/* player slot is taken and its game object exists */
int sub_3568C0(int slot)
{
    if (netIsActive()) {
        if (slot >= 16)
            return 0;
        if (!(unk_777240[slot].flags & 1))
            return 0;
        if (dword_79094C != 101) {
            if (!g_chrs)
                return 0;
            if (!&g_chrs[slot] || !g_chrs[slot].prop)
                return 0;
            if (dword_7DE30C == 2)
                return 1;
        }
    }
    return 1;
}

void sub_356920(void)
{
    dword_76B1A4 = 16;
    dword_76B1A8 = 0;
}

/* players in the match */
int sub_356940(void)
{
    int i;
    int count = 0;

    if (netIsActive()) {
        for (i = 0; i < 16; i++)
            if (unk_777240[i].flags & 1)
                count++;
        return count;
    }
    return sub_1CDAE0();
}

int sub_356990(void)
{
    return netIsClient() && dword_76B1A4 == 10;
}

/* begins a match on this machine: it is the host, with the players that are signed in here */
void sub_3569D0(char *name)
{
    int client, i;

    dword_7787FC = 0;
    dword_76B13C = 0;
    sub_35E6A0(16, 0, -1);
    sub_356620();
    client = sub_355FE0(dword_76B144);
    memset(&dword_774040, 0, sizeof(dword_774040));
    sub_35E190();
    dword_76B140 = 1;
    strncpy(dword_774040.name, name, 50);
    sub_356020(client, client, dword_76B144);
    dword_774028 = &dword_774180[client];
    dword_774028->numPlayers = dword_76B144;
    U8(&frontVars.setup, 0) = 0;
    for (i = 0; i < dword_774028->numPlayers; i++) {
        NetPlayer *player = sub_356130(dword_774028);
        PlayerSettings *settings = sub_69620(i);
        PlayerSlot *slot;
        char *text;

        dword_774028->players[i] = player;
        player->guest = i;
        text = sub_69720(i);
        strncpy(player->name, sub_352880() ? sub_373A0(i) : text, 30);
        if (sub_35DE70())
            strncpy(player->clan, sub_35DE70(), 8);
        else
            memset(player->clan, 0, sizeof(player->clan));
        player->character = settings->character;
        player->variant = settings->variant;
        slot = playerSlotGet(i);
        if (slot) {
            player->player = slot;
            dword_774040.numPlayers++;
        }
        U8(&frontVars.setup, 0)++;
        if (sub_352880()) {
            sub_35E1D0(player->index, sub_35E240(i));
            sub_35E5C0(1);
        }
    }
    dword_774028->flags |= 2;
    sub_353390();
    sub_356350();
}

/* leaves the session: tells the others, throws them out and forgets everybody. wait: until the network has stopped */
void sub_356BB0(char *file, int line, int wait)
{
    int i;

    sub_352880();
    if (dword_76B158)
        return;
    dword_76B158 = 1;
    memset(g_mapData, 0, 0x7FE0);
    if (dword_774028) {
        sub_359E30(0, 0, dword_774028->index);
        sub_359E30(1, 0, dword_774028->index);
    }
    dword_7787FC = 0;
    dword_76B13C = 0;
    sub_359270();
    for (i = 0; i < MAX_CLIENTS; i++)
        if (&dword_774180[i] != dword_774028 && (dword_774180[i].flags & 1))
            sub_35BEF0(&dword_774180[i], 0);
    dword_76B14C = 0;
    if (sub_352880()) {
        int none[2];                /* a NetAddr, which only C++ files have (fesl.h) */

        sub_34EA0();
        sub_35830();
        none[0] = 0;
        none[1] = 0;
        sub_3A970(0, 0, (struct NetAddr *)none);
        sub_2F9A0();
        if (netIsHost()) {
            sub_34D10();
            dword_76B154 = 1;
        } else {
            dword_76B154 = 0;
        }
    }
    if (wait) {
        sub_3536B0();
        while (!sub_352790())
            ;
    }
    dword_76B1A4 = 0;
    dword_76B1A8 = 0;
    sub_356620();
    if (dword_774028) {
        int count = dword_774028->numPlayers;

        if (dword_774180[dword_774028->index].flags & 2)
            for (i = 0; i < count; i++)
                if (i != dword_774028->players[i]->index)
                    playerSlotMove(i, dword_774028->players[i]->index);
        sub_355F60(dword_774028);
    }
    for (i = 0; i < MAX_CLIENTS; i++)
        sub_355F60(&dword_774180[i]);
    dword_76B150 = 1;
    dword_774028 = 0;
    dword_76B158 = 0;
    frontVars.setup.stage = 0;
    frontVars.setup.rules = 0;
}
