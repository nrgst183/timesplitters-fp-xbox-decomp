/* flags: /GS */
/* System Link: a small theater server in every console. Our own side asks it as it would ask the real one; the other consoles are found by the calls each of them sends out (advert.c) and are asked in the same language */
#include <stdio.h>
#include <stdlib.h>
#include "fesl/lantheater.h"
#include "fesl/servicehub.h"
#include "fesl/xboxsession.h"
#include "fesl/platform.h"
#include "fesl/advert.h"
#define SOURCE FESL_SOURCE("gamebrowser\\lantheateremulator.cpp")

#define QUESTION 0xC0000000     /* FeslBuffer.flags: this is a question */
#define LOBBY    -2             /* the only lobby there is */

/* an answer goes back to where the question came from */
static inline void beginAnswer(FeslBuffer *question, FeslBuffer *answer)
{
    answer->kind = question->kind;
    copyNumber(question, answer);
    answer->address = question->address;
}

/* our own side is told that a player is gone */
static inline void beginKick(FeslBuffer *message, LanPlayer *player)
{
    message->kind = 'KICK';
    message->sub_3ABE80("PID", player->id);
}

LanGame::~LanGame()
{
    if (mGdatBuffer)
        sub_3ABBE0()->release(mGdatBuffer, 0);
    mGdatBuffer = 0;
    id = 0;
    if (address.ip) {
        IN_ADDR in;
        in.s_addr = htonl(address.ip);
        XNetUnregisterInAddr(in);
        XNetUnregisterKey(&key);
    }
}

LanPlayer::LanPlayer()
{
    id = 0;
    timeout = -1;
}

HostedLanGame::HostedLanGame(int max)
{
    char number[33];

    nextPlayer = 1;
    maxPlayers = max;
    players = (LanPlayer **)sub_3ABBE0()->alloc(maxPlayers * sizeof(LanPlayer *), 0);
    for (int i = 0; i < maxPlayers; i++)
        players[i] = 0;
    sprintf(number, "%032x", sub_3ABD20()->now() * rand() * maxPlayers);
    memset(ugid, 0, sizeof(ugid));
    strncpy(ugid, number, 8);
    strcat(ugid, "-");
    strncat(ugid, number + 8, 4);
    strcat(ugid, "-");
    strncat(ugid, number + 12, 4);
    strcat(ugid, "-");
    strncat(ugid, number + 16, 4);
    strcat(ugid, "-");
    strncat(ugid, number + 20, 12);
    ugid[36] = 0;
}

/* nothing to do; the original has one empty function for this and three other places (0x3C4720) */
void LanTheaterEmulator::failed(int)
{
}

/* everything to 0 */
void LanTheaterEmulator::sub_3C44C0()
{
    browser = 0;
    theater = 0;
    advert = 0;
    shared = 0;
    lastGame = 0;
    mHostedLanGame = 0;
    listAt = 0;
    listQuestion = 0;
    found = false;
    createQuestion = 0;
    enterQuestion = 0;
    for (int i = 0; i < 16; i++)
        mLanGames[i] = 0;
    userName[0] = 0;
}

/* forgets the games of the others; the first is our own while we have one */
void LanTheaterEmulator::sub_3C4530()
{
    for (int i = 0; i < 16; i++) {
        if (mLanGames[i] && (i != 0 || !mHostedLanGame)) {
            delete mLanGames[i];
            mLanGames[i] = 0;
        }
    }
}

/* our name */
void LanTheaterEmulator::sub_3C4570(const char *name)
{
    strncpy(userName, name, sizeof(userName));
}

/* opens our game and calls it out: its port, and on a secured net our address and key */
void LanTheaterEmulator::sub_3C4590(int question, const char *name, int port, int maxPlayers, const char *ugid)
{
    char note[256];

    FESL_ASSERT(!mLanGames[0], 465);
    mLanGames[0] = new LanGame(++lastGame);
    mHostedLanGame = new HostedLanGame(maxPlayers);
    strncpy(mHostedLanGame->name, name, sizeof(mHostedLanGame->name));
    if (ugid && strlen(ugid))
        sub_3A9CB0(mHostedLanGame->ugid, sizeof(mHostedLanGame->ugid), ugid);
    sprintf(note, "%d", port);
    if (sub_3B59D0('secu', 0, 0))
        sub_3C0A70(note + strlen(note), note + sizeof(note) - 1);
    sub_3C7510(advert, browser->getHub()->sub_3AADF0(), name, note);
    createQuestion = question;
}

/* the player with this address */
LanPlayer *HostedLanGame::sub_3C4730(FeslAddress *from)
{
    for (int i = 0; i < maxPlayers; i++) {
        LanPlayer *player = players[i];
        if (player && player->address.ip == from->ip && player->address.port == from->port)
            return player;
    }
    return 0;
}

/* keeps what the host says of his game */
void LanGame::sub_3C4770(FeslBuffer *answer)
{
    if (mGdatBuffer)
        sub_3ABBE0()->release(mGdatBuffer, 0);
    gdatSize = answer->size;
    mGdatBuffer = (char *)sub_3ABBE0()->alloc(gdatSize, 0);
    FESL_ASSERT(mGdatBuffer, 1378);
    strcpy(mGdatBuffer, answer->text);
    seen = sub_3ABD20()->now();
}

LanTheaterEmulator::LanTheaterEmulator(LanTheater *owner, GameBrowserImpl *games)
{
    sub_3C44C0();
    browser = games;
    theater = owner;
    advert = sub_3C7660();
    shared = games->hub->mSharedConn;
    shared->setReceiver(this);
}

/* the game a message names */
LanGame *LanTheaterEmulator::sub_3C4830(FeslBuffer *message)
{
    int number = message->sub_3ABEB0("GID", 0);

    for (int i = 0; i < 16; i++) {
        LanGame *game = mLanGames[i];
        if (game && game->id == number)
            return game;
    }
    return 0;
}

LanGame *LanTheaterEmulator::sub_3C4870(XNKID *key)
{
    for (int i = 0; i < 16; i++) {
        LanGame *game = mLanGames[i];
        if (game) {
            XNKID have = game->key;
            if (!memcmp(&have, key, sizeof(have)))
                return game;
        }
    }
    return 0;
}

/* the game of this host: the one we know, or a new one in the last free place; 0 when there is none */
LanGame *LanTheaterEmulator::sub_3C48D0(FeslAddress *host)
{
    int place = -1;

    for (int i = 0; i < 16; i++) {
        LanGame *known = mLanGames[i];
        if (!known)
            place = i;
        else if (known->address.ip == host->ip)
            return known;
    }
    if (place == -1)
        return 0;
    LanGame *game = new LanGame(++lastGame);
    game->address = *host;
    mLanGames[place] = game;
    return game;
}

/* PENT, our own side: he has come in and may stay */
void LanTheaterEmulator::sub_3C4970(int question, int number)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));
    LanPlayer *player = mHostedLanGame->playerById(number);

    int error = player ? 0 : 'ntfn';

    if (player)
        player->timeout = -1;
    message.flags = error;
    message.kind = 'PENT';
    message.sub_3ABE80("TID", question);
    message.sub_3ABE80("PID", number);
    theater->sub_3B7C40(&message);
}

/* NONMATCHING: 359 of 361 bytes. The compiler keeps hosted on the stack and keys in a register over the loop, the original the other way round; calls, values and order are the same */
/* GDAT: our game for the list of the others */
void LanTheaterEmulator::sub_3C4A40(FeslBuffer *answer, int game, const char *address)
{
    char tag[64];
    int active, joining;
    HostedGameImpl *hosted = browser->mHostedGame;

    answer->sub_3ABE80("LID", LOBBY);
    answer->sub_3ABE80("GID", game);
    answer->sub_3ABFC0("V", browser->hub->sub_3AAE50());
    answer->sub_3ABFC0("N", mHostedLanGame->name);
    answer->sub_3ABE80("MP", mHostedLanGame->maxPlayers);
    answer->sub_3ABFC0("I", address);
    answer->sub_3ABE80("P", browser->getPort());
    answer->sub_3ABFC0("HN", userName);
    hosted->sub_3BE590(&active, &joining);
    answer->sub_3ABE80("AP", active);
    answer->sub_3ABE80("JP", joining);
    FeslArray<FeslString> &keys = browser->gameKeys;
    int count = keys.count;
    for (int i = 0; i < count; i++) {
        const char *key = keys[i].mBuffer;
        sprintf(tag, "B-%.60s", key);
        answer->sub_3ABFC0(tag, hosted->get(key));
    }
}

/* GDET: its details. The original asks for them among the settings (0x3BE100), as for GDAT, and not among the details (0x3BE140) */
void LanTheaterEmulator::sub_3C4BB0(FeslBuffer *answer, int game)
{
    char tag[64];
    HostedGameImpl *hosted = browser->mHostedGame;

    answer->sub_3ABE80("LID", LOBBY);
    answer->sub_3ABE80("GID", game);
    FeslArray<FeslString> &keys = browser->detailKeys;
    int count = keys.count;
    for (int i = 0; i < count; i++) {
        const char *key = keys[i].mBuffer;
        sprintf(tag, "D-%.60s", key);
        answer->sub_3ABFC0(tag, hosted->get(key));
    }
    answer->sub_3ABFC0("UGID", hosted->ugid());
}

/* PDAT: a player of our game */
void LanTheaterEmulator::sub_3C4C80(FeslBuffer *answer, int game, NetHostedPlayer *player)
{
    char tag[64];
    EngineId number = player->id();

    answer->sub_3ABE80("LID", LOBBY);
    answer->sub_3ABE80("GID", game);
    answer->sub_3ABE80("PID", number.value);
    answer->sub_3ABFC0("NAME", player->name());
    answer->sub_3ABE80("UID", 0);
    FeslArray<FeslString> &keys = browser->playerKeys;
    int count = keys.count;
    for (int i = 0; i < count; i++) {
        const char *key = keys[i].mBuffer;
        sprintf(tag, "P-%.60s", key);
        answer->sub_3ABFC0(tag, player->get(key));
    }
}

/* the list is ready: every host that has answered within three seconds */
void LanTheaterEmulator::sub_3C4D80(unsigned int now)
{
    char values[64];
    int i, count = 0;

    for (i = 0; i < 16; i++) {
        if (mLanGames[i] && now - mLanGames[i]->seen < 3000)
            count++;
    }
    FeslBuffer list(values, sizeof(values));
    list.kind = 'GLST';
    list.sub_3ABE80("TID", listQuestion);
    list.sub_3ABE80("LID", LOBBY);
    list.sub_3ABE80("NUM-GAMES", count);
    theater->sub_3B7C40(&list);

    FeslBuffer game;
    game.kind = 'GDAT';
    for (i = 0; i < 16; i++) {
        if (mLanGames[i] && now - mLanGames[i]->seen < 3000) {
            game.text = mLanGames[i]->mGdatBuffer;
            game.size = mLanGames[i]->gdatSize;
            theater->sub_3B7C40(&game);
        }
    }
    listAt = 0;
    listQuestion = 0;
    found = false;
}

/* takes a player out; false when there is none with this number */
bool HostedLanGame::sub_3C4EF0(int number)
{
    for (int i = 0; i < maxPlayers; i++) {
        LanPlayer *player = players[i];
        if (player && player->id == number) {
            delete player;
            players[i] = 0;
            return true;
        }
    }
    return false;
}

HostedLanGame::~HostedLanGame()
{
    for (int i = 0; i < maxPlayers; i++) {
        delete players[i];
        players[i] = 0;
    }
    sub_3ABBE0()->release(players, 0);
    players = 0;
}

/* RGAM: closes our game and tells everybody in it */
void LanTheaterEmulator::sub_3C4FB0(int question)
{
    char values[64];
    HostedGameImpl *hosted = browser->mHostedGame;

    for (int i = 0; i < hosted->numPlayers(); i++) {
        NetHostedPlayer *player = hosted->player(i);
        if (!player->GetState())
            continue;
        LanPlayer *hlp = mHostedLanGame->playerById(player->id().value);
        FESL_ASSERT(hlp, 516);
        if (!hlp)
            continue;
        FeslBuffer message(values, sizeof(values));
        message.kind = 'GREM';
        message.sub_3ABE80("LID", LOBBY);
        message.sub_3ABE80("GID", hlp->game);
        message.address = hlp->address;
        sub_3B6350(&message, "->L", shared);
    }
    const char *service = browser->hub->sub_3AADF0();
    sub_3C75F0(advert, service, mHostedLanGame->name);
    delete mLanGames[0];
    mLanGames[0] = 0;
    delete mHostedLanGame;
    mHostedLanGame = 0;
    theater->sub_3C0890('RGAM', question, 0);
}

/* cuts a text at the first SEPARATOR: what stands behind it, 0 when there is none */
static inline char *cut(char *text, char separator)
{
    char *end = strchr(text, separator);

    if (!end)
        return 0;
    *end = 0;
    return end + 1;
}

/* NONMATCHING: 914 of 899 bytes. In the original ip has a register over the round and note is on the stack, here it is the other way round; the rest follows from it */
/* asks every host whose call was heard: name, note and address in a line, with tabs between them; false when there was none */
bool LanTheaterEmulator::sub_3C51B0()
{
    char heard[4096];
    char values[128];
    int count = sub_3C7610(advert, browser->hub->sub_3AADF0(), heard, sizeof(heard));
    int asked = 0;
    FeslBuffer message(values, sizeof(values));

    message.kind = 'GLST';
    message.flags = QUESTION;
    message.sub_3ABE80("TID", listQuestion);
    char *line = heard;
    for (int i = 0; i < count; i++) {
        char *note = cut(line, '\t');
        char *protocol = cut(note, '\t');
        line = cut(protocol, '\n');
        char *ip = cut(protocol, ':');
        cut(ip, ':');
        if (strcmp("UDP", protocol))
            continue;

        FeslAddress host;
        XNKID id;
        XNKEY key;
        XNADDR address;
        int port;
        XboxSessionInfo session;

        sscanf(note, "%d", &port);
        memset(&session, 0, sizeof(session));
        if (sub_3B59D0('secu', 0, 0)) {
            IN_ADDR in;
            char *secret = strchr(note, '$');
            if (!secret)
                continue;
            int length = strlen(secret);
            sub_3C0B20(secret, &length, 0, &address, &id, &key);
            if (sub_3C4870(&id))
                continue;
            XNetRegisterKey(&id, &key);
            XNetXnAddrToInAddr(&address, &id, &in);
            host.ip = htonl(in.s_addr);
            host.port = port;
            session.key = key;
            session.id = id;
            session.address = address;
            sub_3BF9C0()->set(&session);
        } else {
            host.sub_3A9D50(ip, port);
        }
        LanGame *game = sub_3C48D0(&host);
        if (!game) {
            FESL_ASSERT(false, 674);
        } else {
            game->key = id;
            message.address = game->address;
            message.sub_3ABFC0("I", ip);
            message.sub_3ABE80("GID", game->id);
            message.sub_3ABFC0("FAV-GAME-UID", favorites);
            sub_3B6350(&message, "->L", shared);
            asked++;
        }
    }
    return asked > 0;
}

/* ECNL, our own side: we leave a game. Without the game the original answers and goes on with its address all the same */
void LanTheaterEmulator::sub_3C5540(FeslBuffer *question)
{
    LanGame *game = sub_3C4830(question);

    if (!game)
        theater->sub_3C0890('ECNL', question->sub_3ABEB0("TID", 0), 'ngam');
    question->flags = QUESTION;
    question->address = game->address;
    sub_3B6350(question, "->L", shared);
}

/* EGRS, our own side: our answer to one who wants to come in */
void LanTheaterEmulator::sub_3C55B0(int question, bool allowed, int number, int reason)
{
    char values[128];
    FeslBuffer message(values, sizeof(values));
    LanPlayer *lanPlayer = mHostedLanGame->playerById(number);

    FESL_ASSERT(lanPlayer, 764);
    message.kind = 'EGEG';
    message.address = lanPlayer->address;
    message.sub_3ABE80("LID", LOBBY);
    message.sub_3ABE80("GID", lanPlayer->game);
    if (allowed) {
        message.sub_3ABE80("PID", lanPlayer->id);
        message.sub_3ABFC0("TICKET", "ticket");
        message.sub_3ABFC0("I", lanPlayer->ip);
        message.sub_3ABE80("P", browser->getPort());
        message.sub_3ABFC0("PL", "IP-LAN");
        message.sub_3ABFC0("UGID", browser->settings()->ugid());
        lanPlayer->timeout = sub_3ABD20()->now() + 5000;
    } else {
        message.flags = 'jden';
        message.sub_3ABE80("REASON", reason);
    }
    sub_3B6350(&message, "->L", shared);
}

/* PLVT, our own side: he has left */
void LanTheaterEmulator::sub_3C5770(int question, int number)
{
    theater->sub_3C0890('PLVT', question, mHostedLanGame->sub_3C4EF0(number) ? 0 : 'ntfn');
}

/* EGAM from another console: somebody wants to come in. He gets a place and our own side is asked */
void LanTheaterEmulator::sub_3C57B0(FeslBuffer *question)
{
    char values[64];
    char name[32];
    char ip[32];
    FeslBuffer message(values, sizeof(values));

    beginAnswer(question, &message);
    HostedGameImpl *hosted = browser->mHostedGame;
    if (!hosted) {
        message.flags = 'ngam';
        sub_3B6350(&message, "->L", shared);
        return;
    }
    HostedPlayerImpl *place = hosted->sub_3BE550();
    if (!place) {
        sub_3AA340()->v04("lan game full\n");
        message.flags = 'jden';
        message.sub_3ABFC0("REASON", "f");
        sub_3B6350(&message, "->L", shared);
        return;
    }
    if (hosted->closed()) {
        sub_3AA340()->v04("lan game closed\n");
        message.flags = 'jden';
        message.sub_3ABFC0("REASON", "c");
        sub_3B6350(&message, "->L", shared);
        return;
    }
    int pindex = place->index();
    FESL_ASSERT(mHostedLanGame, 871);
    LanPlayer **players = mHostedLanGame->players;
    FESL_ASSERT(!players[pindex], 873);
    LanPlayer *player = new LanPlayer;
    players[pindex] = player;
    player->address = question->address;
    player->id = mHostedLanGame->newPlayer();
    player->game = question->sub_3ABEB0("GID", 0);
    sub_3B6350(&message, "->L", shared);

    question->sub_3AC030("NAME", name, sizeof(name));
    question->sub_3AC030("IP", ip, sizeof(ip));
    strncpy(player->ip, ip, sizeof(player->ip));
    FeslBuffer request(values, sizeof(values));
    request.kind = 'EGRQ';
    request.sub_3ABFC0("NAME", name);
    request.sub_3ABE80("PID", player->id);
    request.sub_3ABFC0("TICKET", "ticket");
    theater->sub_3B7C40(&request);
}

/* ECNL from another console: he leaves */
void LanTheaterEmulator::sub_3C5A80(FeslBuffer *question)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));

    beginAnswer(question, &message);
    message.sub_3ABE80("LID", LOBBY);
    message.sub_3ABE80("GID", question->sub_3ABEB0("GID", 0));
    if (!browser->mHostedGame || !mHostedLanGame) {
        message.flags = 'ngam';
        sub_3B6350(&message, "->L", shared);
        return;
    }
    LanPlayer *player = mHostedLanGame->sub_3C4730(&question->address);
    if (!player) {
        message.flags = 'nigm';
        sub_3B6350(&message, "->L", shared);
        return;
    }
    sub_3B6350(&message, "->L", shared);
    FeslBuffer kick(values, sizeof(values));
    beginKick(&kick, player);
    theater->sub_3B7C40(&kick);
}

/* GLST from another console: our game, when he asks for all or for this one */
void LanTheaterEmulator::sub_3C5BF0(FeslBuffer *question)
{
    char values[512];
    char wanted[256];
    char ip[32];
    FeslBuffer message(values, sizeof(values));

    beginAnswer(question, &message);
    question->sub_3AC030("FAV-GAME-UID", wanted, sizeof(wanted));
    if (browser->mHostedGame && (!strlen(wanted) || strstr(wanted, mHostedLanGame->ugid))) {
        question->sub_3AC030("I", ip, sizeof(ip));
        sub_3C4A40(&message, question->sub_3ABEB0("GID", 0), ip);
    } else {
        message.flags = 'ngam';
    }
    sub_3B6350(&message, "->L", shared);
}

/* GDAT from another console: our game, its details and its players */
void LanTheaterEmulator::sub_3C5D30(FeslBuffer *question)
{
    char values[512];
    char ip[32];
    FeslBuffer message(values, sizeof(values));

    beginAnswer(question, &message);
    if (!browser->mHostedGame) {
        message.flags = 'ngam';
        sub_3B6350(&message, "->L", shared);
        return;
    }
    int game = question->sub_3ABEB0("GID", 0);
    question->sub_3AC030("I", ip, sizeof(ip));
    sub_3C4A40(&message, game, ip);
    sub_3B6350(&message, "->L", shared);

    FeslBuffer details(values, sizeof(values));
    beginAnswer(question, &details);
    details.kind = 'GDET';
    sub_3C4BB0(&details, game);
    sub_3B6350(&details, "->L", shared);

    HostedGameImpl *hosted = browser->mHostedGame;
    for (int i = 0; i < hosted->numPlayers(); i++) {
        NetHostedPlayer *player = hosted->player(i);
        if (player->GetState() == 4) {
            FeslBuffer data(values, sizeof(values));
            beginAnswer(question, &data);
            data.kind = 'PDAT';
            sub_3C4C80(&data, game, player);
            sub_3B6350(&data, "->L", shared);
        }
    }
}

/* a packet from another console */
void LanTheaterEmulator::receive(FeslPacket *packet)
{
    bool question = (packet->flags & 0x80000000) && (packet->flags & 0x40000000);

    sub_3B6170(packet, "<-L");
    FeslBuffer message;
    message.text = packet->data;
    message.size = packet->mSize;
    message.kind = packet->kind;
    message.flags = packet->flags;
    message.address = packet->address;
    if (!question) {
        if (message.kind != 'GLST') {
            theater->receive(packet);
        } else {
            LanGame *game = sub_3C4830(&message);
            if (game)
                game->sub_3C4770(&message);
        }
    } else {
        switch (message.kind) {
        case 'GLST': sub_3C5BF0(&message); break;
        case 'GDAT': sub_3C5D30(&message); break;
        case 'EGAM': sub_3C57B0(&message); break;
        case 'ECNL': sub_3C5A80(&message); break;
        }
    }
}

/* a message is for the host of this game, and says so in its text */
void LanGame::sub_3C6150(FeslBuffer *message)
{
    char text[32];

    address.sub_3A9DE0(text, sizeof(text));
    message->address = address;
    message->sub_3ABFC0("IP", text);
}

LanTheaterEmulator::~LanTheaterEmulator()
{
    for (int i = 0; i < 16; i++)
        delete mLanGames[i];
    delete mHostedLanGame;
    shared->setReceiver(0);
    sub_3C76A0(advert);
    sub_3C44C0();
}

/* GLST, our own side: the list is given a second and a half */
void LanTheaterEmulator::sub_3C62D0(FeslBuffer *question)
{
    listQuestion = question->sub_3ABEB0("TID", 0);
    question->sub_3AC030("FAV-GAME-UID", favorites, sizeof(favorites));
    listAt = sub_3ABD20()->now() + 1500;
    searchAt = sub_3ABD20()->now() + 100;
    found = false;
    sub_3C4530();
    sub_3C51B0();
}

/* GDAT, our own side: the host is asked */
void LanTheaterEmulator::sub_3C6340(FeslBuffer *question)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));
    LanGame *game = sub_3C4830(question);

    message.kind = question->kind;
    message.flags = QUESTION;
    strncpy(message.text, question->text, message.size);
    game->sub_3C6150(&message);
    sub_3B6350(&message, "->L", shared);
}

/* EGAM, our own side: into our own game at the next idle, into another by asking its host */
void LanTheaterEmulator::sub_3C6410(FeslBuffer *question)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));
    LanGame *game = sub_3C4830(question);

    if (!game->address.ip) {
        enterQuestion = question->sub_3ABEB0("TID", 0);
    } else {
        message.kind = question->kind;
        message.flags = QUESTION;
        strncpy(message.text, question->text, message.size);
        game->sub_3C6150(&message);
        message.sub_3ABFC0("NAME", userName);
        sub_3B6350(&message, "->L", shared);
    }
}

/* what waits: the list of the games, our own game, ourselves in it, and those who were let in and never came */
int LanTheaterEmulator::sub_3C64E0(unsigned int now)
{
    char values[64];

    if (listQuestion) {
        if (!found && searchAt < now) {
            searchAt = now + 100;
            found = sub_3C51B0();
            if (found == true)
                listAt = now + 1500;
        }
        if (listAt && listAt < now)
            sub_3C4D80(now);
    }
    if (createQuestion) {
        theater->sub_3C0900(createQuestion, mLanGames[0]->id, mHostedLanGame->maxPlayers, mHostedLanGame->ugid);
        createQuestion = 0;
    }
    if (enterQuestion) {
        FeslBuffer message(values, sizeof(values));
        LanGame *lg = mLanGames[0];
        FESL_ASSERT(lg, 1270);
        if (lg) {
            message.flags = QUESTION;
            message.kind = 'EGAM';
            message.sub_3ABE80("TID", enterQuestion);
            message.sub_3ABE80("GID", lg->id);
            message.sub_3ABE80("LID", LOBBY);
            lg->sub_3C6150(&message);
            message.sub_3ABFC0("NAME", userName);
            sub_3B6350(&message, "->L", shared);
        }
        enterQuestion = 0;
    }
    if (mHostedLanGame) {
        LanPlayer **players = mHostedLanGame->players;
        for (int i = 0; i < mHostedLanGame->maxPlayers; i++) {
            if (players[i] && players[i]->timeout > 0 && (unsigned int)players[i]->timeout < now) {
                FeslBuffer message(values, sizeof(values));
                beginKick(&message, players[i]);
                theater->sub_3B7C40(&message);
                mHostedLanGame->sub_3C4EF0(players[i]->id);
            }
        }
    }
    return 0;
}
