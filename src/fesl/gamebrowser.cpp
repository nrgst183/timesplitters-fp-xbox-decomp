/* flags: /GS */
/* the lobbies and games of a server or of System Link, and our own game: questions, answers and what is told to the game. */
#include "fesl/gamebrowserpinger.h"
#include "fesl/gamebrowserdemangler.h"
#include "fesl/lantheater.h"
#include "fesl/theaterservice.h"
#include "fesl/xboxsession.h"
#include <stdio.h>

#define SOURCE FESL_SOURCE("gamebrowser\\gamebrowser.cpp")
#define WRONG_STATE (-105)
#define LOST_CONNECTION (-208)                                      /* (guess) the server has ended it */
#define ASKED_ALREADY (-304)
#define TOO_MANY_REQUESTS (-306)
#define LAN_LOBBY (-2)                                              /* the only one of System Link */

enum {
    GameBrowserStateConnectingNetwork = 1,
    GameBrowserStateConnectingProtocol,
    STATE_READY,
    GameBrowserStateLoggingIn,
    STATE_SIGNED_IN
};
enum { HostedPlayerStateRequestingApproval = 1, STATE_APPROVED, HostedPlayerStatePendingActive, STATE_ACTIVE };
enum { REQUEST_NONE, REQUEST_ASKED, REQUEST_QUEUED = 3, REQUEST_TRIED, REQUEST_IN };

/* RDAT */
RegionRecord::RegionRecord(FeslBuffer *message)
{
    id = message->sub_3ABEB0("RID", 0);
    message->sub_3AC030("NAME", name, sizeof(name));
    message->sub_3AC030("LOCALE", locale, sizeof(locale));
    numGames = message->sub_3ABEB0("NUM-GAMES", 0);
    numPlayers = message->sub_3ABEB0("NUM-PLAYERS", 0);
}

/* LDAT */
LobbyRecord::LobbyRecord(FeslBuffer *message)
{
    id = message->sub_3ABEB0("LID", 0);
    message->sub_3AC030("NAME", name, sizeof(name));
    passing = message->sub_3ABEB0("PASSING", 0);
    favoriteGames = message->sub_3ABEB0("FAVORITE-GAMES", 0);
    favoritePlayers = message->sub_3ABEB0("FAVORITE-PLAYERS", 0);
    message->sub_3AC030("LOCALE", locale, sizeof(locale));
    maxGames = message->sub_3ABEB0("MAX-GAMES", 0);
    numGames = message->sub_3ABEB0("NUM-GAMES", 0);
}

/* GLST */
GameListRecord::GameListRecord(FeslBuffer *message)
{
    numGames = message->sub_3ABEB0("NUM-GAMES", 0);
    lobby = message->sub_3ABEB0("LID", 0);
    lobbyMaxGames = message->sub_3ABEB0("LOBBY-MAX-GAMES", 0);
    lobbyNumGames = message->sub_3ABEB0("LOBBY-NUM-GAMES", 0);
}

/* PDAT */
PlayerRecord::PlayerRecord(FeslBuffer *from) : GameIds(from), message(from), id(from->sub_3ABEB0("PID", 0))
{
    message->sub_3AC030("NAME", name, sizeof(name));
    user = message->sub_3ABEE0("UID", 0);
}

/* CGAM */
CreateRecord::CreateRecord(FeslBuffer *message) : GameIds(message)
{
    maxPlayers = message->sub_3ABEB0("MAX-PLAYERS", 0);
    lobbyId = message->sub_3ABEB0("LID", 0);
    gameId = message->sub_3ABEB0("GID", 0);
    message->sub_3AC030("SECRET", secret, sizeof(secret));
    message->sub_3AC030("UGID", ugid, sizeof(ugid));
}

/* the answer to EGAM */
RefusalRecord::RefusalRecord(FeslBuffer *message) : GameIds(message)
{
    if (!message->sub_3AC030("REASON", reason, sizeof(reason)))
        reason[0] = 0;
    queuePlace = message->sub_3ABEB0("QPOS", 0);
    queueLength = message->sub_3ABEB0("QLEN", 0);
}

/* EGRQ */
EntrantRecord::EntrantRecord(FeslBuffer *message)
{
    message->sub_3AC030("NAME", name, sizeof(name));
    user = message->sub_3ABEE0("UID", 0);
    message->sub_3AC030("IP", ip, sizeof(ip));
    id = message->sub_3ABEB0("PID", 0);
    message->sub_3AC030("TICKET", ticket, sizeof(ticket));
    port = message->sub_3ABEB0("PORT", 0);
}

/* why we were not let in: a word, of which the first letter counts, or a number */
void EntryRequestImpl::sub_3B1FC0(const char *text)
{
    switch (text[0]) {
    case 'f': reasonCode = -200; break;
    case 'r': reasonCode = -201; break;
    case 'c': reasonCode = -202; break;
    case 't': reasonCode = -203; break;
    default: sscanf(text, "%d", &reasonCode); break;
    }
}

void GameBrowserImpl::setPort(int newPort)
{
    port = newPort;
    outerPort = 0;
}

/* USER */
void GameBrowserImpl::sub_3B2070(FeslBuffer *answer)
{
    int error = 0;

    FESL_ASSERT(mState == GameBrowserStateLoggingIn, 0x17B);
    if (answer->sub_3ABE60()) {
        error = answer->sub_3BE4D0();
        mState = STATE_READY;
    } else {
        mState = STATE_SIGNED_IN;
    }
    listener->v08(error);
}

static void sub_3B20E0(FeslBuffer *answer, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B2070(answer);
}

bool GameBrowserImpl::online()
{
    return internet && mState >= STATE_READY;
}

bool GameBrowserImpl::signedIn()
{
    return internet && mState >= STATE_SIGNED_IN;
}

bool GameBrowserImpl::localOnline()
{
    return systemLink && mState >= STATE_READY;
}

bool GameBrowserImpl::localSignedIn()
{
    return systemLink && mState >= STATE_SIGNED_IN;
}

int GameBrowserImpl::numRegions()
{
    return regionsReceived;
}

/* ECNL */
static void sub_3B2180(FeslBuffer *answer, int arg)
{
    GameBrowserImpl *browser = (GameBrowserImpl *)arg;
    GameIds ids(answer);
    int lobby = ids.lobby;
    int game = ids.game;

    browser->listener->v30(lobby, game, answer->sub_3BE4D0());
}

/* CGAM, HGAM: our game is open */
void GameBrowserImpl::sub_3B21D0(FeslBuffer *answer)
{
    if (answer->sub_3ABE60()) {
        int error = answer->sub_3BE4D0();
        listener->v34(error);
        return;
    }
    CreateRecord record(answer);
    FESL_ASSERT(!mHostedGame, 0x33B);
    mHostedGame = new HostedGameImpl(&record, this);
    mHostedGame->setUgid(record.ugid);
    mHostedGame->setSecret(record.secret);
    listener->v34(0);
    if (enterOwn)
        join(mHostedGame->lobby().value, mHostedGame->id().value);
    if (mHostedGame->lobby().value != LAN_LOBBY)
        demangler->sub_3BD390(record.ugid, record.secret, 0);
}

static void sub_3B2320(FeslBuffer *answer, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B21D0(answer);
}

/* KEEP */
static void sub_3B2330(FeslBuffer *answer, int arg)
{
    if (answer->sub_3ABE60()) {
        int error = answer->sub_3BE4D0();
        ((GameBrowserImpl *)arg)->listener->v4C(error);
    } else {
        ((GameBrowserImpl *)arg)->listener->v4C(0);
    }
}

/* RESV */
static void sub_3B2370(FeslBuffer *answer, int arg)
{
    if (answer->sub_3ABE60()) {
        int error = answer->sub_3BE4D0();
        ((GameBrowserImpl *)arg)->listener->v48(error);
    } else {
        ((GameBrowserImpl *)arg)->listener->v48(0);
    }
}

void GameBrowserImpl::create(EngineId region, int lobby, char *name, char *password, NetPair *settings, int numSettings, int maxPlayers, bool enter, BlobOwner *reserved, int numReserved,
    int timeout, const char *ugid, const char *secret)
{
    enterOwn = enter;
    FeslBuffer message(question, sizeof(question));
    theater->create(&message, region.value, lobby, enterOwn, name, getPort(), port, maxPlayers, password, settings, numSettings, reserved, numReserved, timeout, ugid, secret);
    transactor->send(&message, sub_3B2320, (int)this, milliseconds);
}

/* our word on somebody who wants to come in */
void GameBrowserImpl::answer(int player, bool letIn, int reason)
{
    HostedPlayerImpl *hp = (HostedPlayerImpl *)mHostedGame->playerById(player);

    if (!hp) {
        FESL_ASSERT(hp, 0x407);
        return;
    }
    FESL_ASSERT(hp->GetState() == HostedPlayerStateRequestingApproval, 0x40B);
    if (letIn)
        hp->sub_3BEAD0(STATE_APPROVED);
    else
        hp->sub_3BEAC0();
    FeslBuffer message(question, sizeof(question));
    theater->answerEntry(&message, letIn, player, reason);
    transactor->send(&message, 0, (int)this, milliseconds);
}

/* PENT */
void GameBrowserImpl::sub_3B2540(FeslBuffer *answer)
{
    if (mHostedGame) {
        int player = answer->sub_3ABEB0("PID", 0);
        HostedPlayerImpl *hp = (HostedPlayerImpl *)mHostedGame->playerById(player);

        if (!hp) {
            FESL_ASSERT(hp, 0x42B);
            return;
        }
        FESL_ASSERT(hp->GetState() == HostedPlayerStatePendingActive, 0x42F);
        if (!answer->sub_3ABE60())
            hp->sub_3BEAD0(STATE_ACTIVE);
        listener->v40(player, answer->sub_3BE4D0());
        if (answer->sub_3ABE60()) {
            listener->v44(player);
            mHostedGame->sub_3BDDB0(hp);
        }
    }
}

static void sub_3B2620(FeslBuffer *answer, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B2540(answer);
}

/* somebody has come with his ticket */
void GameBrowserImpl::arrived(int player, char *ticket)
{
    HostedPlayerImpl *hp = (HostedPlayerImpl *)mHostedGame->playerById(player);

    if (!hp) {
        listener->v40(player, -301);
        return;
    }
    if (hp->GetState() != STATE_APPROVED) {
        listener->v40(player, -303);
        return;
    }
    if (strcmp(ticket, hp->ticket()) != 0) {
        listener->v40(player, -302);
        return;
    }
    hp->sub_3BEAD0(HostedPlayerStatePendingActive);
    FeslBuffer message(question, sizeof(question));
    theater->entered(&message, player, 0, 0);
    transactor->send(&message, sub_3B2620, (int)this, milliseconds);
}

void GameBrowserImpl::left(EngineId player)
{
    HostedPlayerImpl *hp = (HostedPlayerImpl *)mHostedGame->playerById(player.value);

    if (!hp) {
        FESL_ASSERT(hp, 0x486);
        return;
    }
    FeslBuffer message(question, sizeof(question));
    theater->left(&message, player.value);
    transactor->send(&message, 0, (int)this, milliseconds);
    mHostedGame->sub_3BDDB0(hp);
    listener->v44(player.value);
}

/* the same about the host: the player with the number 0 */
void GameBrowserImpl::reportHost(int lobby, int game, int kind, const char *text)
{
    EngineId nobody;

    nobody.value = 0;
    report(lobby, game, nobody, kind, text);
}

void GameBrowserImpl::report(int lobby, int game, EngineId player, int kind, const char *text)
{
    FeslBuffer message(question, sizeof(question));

    theater->abuse(&message, lobby, game, player.value, kind, text);
    transactor->send(&message, 0, (int)this, milliseconds);
}

void GameBrowserImpl::reserve(__int64 *players, int numPlayers, int action, int seconds)
{
    FeslBuffer message(question, sizeof(question));

    theater->reserve(&message, players, numPlayers, action, seconds);
    transactor->send(&message, sub_3B2370, (int)this, milliseconds);
}

void GameBrowserImpl::keep(int seconds)
{
    FeslBuffer message(question, sizeof(question));

    theater->keep(&message, seconds);
    transactor->send(&message, sub_3B2330, (int)this, milliseconds);
}

/* we go on with a game whose host has gone */
void GameBrowserImpl::takeOver(const char *ugid, const char *secret)
{
    FeslBuffer message(question, sizeof(question));

    theater->hosted(&message, ugid, secret, getPort(), port);
    transactor->send(&message, sub_3B2320, (int)this, milliseconds);
}

NetSettingsList *GameBrowserImpl::settings()
{
    return mHostedGame;
}

/* CONN: the server speaks with us */
void GameBrowserImpl::sub_3B29E0(FeslBuffer *answer)
{
    int error = 0;

    FESL_ASSERT(mState == GameBrowserStateConnectingProtocol, 0x505);
    if (answer->sub_3ABE60()) {
        error = answer->sub_3BE4D0();
    } else {
        mState = STATE_READY;
        if (internet)
            demangler->sub_3BD390(0, 0, 0);
    }
    listener->v00(error);
}

static void sub_3B2A60(FeslBuffer *answer, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B29E0(answer);
}

/* the connection stands or has broken */
void GameBrowserImpl::v00(int state, int arg, int *status)
{
    if (state == 3) {
        FESL_ASSERT(mState == GameBrowserStateConnectingNetwork, 0x52E);
        mState = GameBrowserStateConnectingProtocol;
        FeslBuffer message(question, sizeof(question));
        theater->connect(&message, hub->sub_3AADF0(), hub->sub_3AAE50(), "XBOX", hub->sub_3AAE40());
        transactor->send(&message, sub_3B2A60, (int)this, milliseconds);
    } else if (state == 0) {
        int error = -1;

        if (status)
            error = *status;
        if (mState == GameBrowserStateConnectingNetwork) {
            mState = 0;
            listener->v00(error);
        } else {
            mState = 0;
            listener->v04(error);
        }
    }
}

/* how others see us */
void GameBrowserImpl::outside(int error, FeslAddress *address, int arg)
{
    if (error == 0 && address)
        outerPort = address->port;
}

/* EGRQ: somebody wants to come in */
void GameBrowserImpl::sub_3B2B80(FeslBuffer *message)
{
    if (!mHostedGame)
        return;
    EntrantRecord record(message);
    HostedPlayerImpl *mPlayer = mHostedGame->sub_3BE550();
    if (!mPlayer) {
        FESL_ASSERT(mPlayer, 0x59E);
        return;
    }
    mPlayer->sub_3BEE30(&record, this);
    int player = mPlayer->id().value;
    listener->v3C(player);
}

/* KICK: a player has to go */
void GameBrowserImpl::sub_3B2C30(FeslBuffer *message)
{
    if (mHostedGame) {
        int player = message->sub_3ABEB0("PID", 0);
        HostedPlayerImpl *hp = (HostedPlayerImpl *)mHostedGame->playerById(player);

        if (!hp) {
            FESL_ASSERT(hp, 0x623);
            return;
        }
        mHostedGame->sub_3BDDB0(hp);
        listener->v44(player);
    }
}

/* PING: the server wants to know if we are still there */
void GameBrowserImpl::sub_3B2CA0(FeslBuffer *)
{
    FeslBuffer message(question, sizeof(question));

    theater->ping(&message);
    transactor->send(&message, 0, 0, milliseconds);
}

/* GDAT: a game, one of a list or by itself */
void GameBrowserImpl::sub_3B2CF0(FeslBuffer *message, bool listed)
{
    GameRecord record(message);
    int lobbyNumber = record.lobby;
    bool last = false;
    int game = record.game;

    if (message->sub_3ABE60())
        listener->v1C(lobbyNumber, game, message->sub_3BE4D0());
    LobbyImpl *lobby = (LobbyImpl *)lobbyById(lobbyNumber);
    if (lobby) {
        int question = message->question;
        last = lobby->sub_3BF4E0(&record, listed, question);
    }
    listener->v1C(lobbyNumber, game, 0);
    if (last)
        listener->v14(lobbyNumber, 0);
}

/* GLST: so many games follow */
void GameBrowserImpl::sub_3B2DC0(FeslBuffer *answer)
{
    GameListRecord record(answer);
    int lobbyNumber = record.lobby;

    if (answer->sub_3ABE60()) {
        listener->v14(lobbyNumber, answer->sub_3BE4D0());
        return;
    }
    LobbyImpl *lobby = (LobbyImpl *)lobbyById(lobbyNumber);
    if (lobby)
        lobby->sub_3BF730(&record, answer->question);
    if (record.numGames == 0)
        listener->v14(lobbyNumber, 0);
}

static void sub_3B2E40(FeslBuffer *answer, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B2DC0(answer);
}

/* asks for the games of a lobby */
void GameBrowserImpl::sub_3B2E50(int lobby, bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, int numSettings, const char *favoritePlayers, const char *favoriteMatches,
    __int64 *players, int numPlayers, const char **matches, int numMatches, int max, int after)
{
    FeslBuffer message(question, sizeof(question));
    char playerText[256];
    char matchText[256];

    matchText[0] = 0;
    playerText[0] = 0;
    sub_3BB410(players, numPlayers, playerText, sizeof(playerText), ';');
    sub_3BB540(matches, numMatches, matchText, sizeof(matchText), ';');
    theater->games(&message, lobby, favorites, notFull, notPrivate, minSize, settings, numSettings, favoritePlayers, favoriteMatches, after, max, playerText, matchText);
    transactor->send(&message, sub_3B2E40, (int)this, milliseconds);
}

/* the answer to GDAT */
static void sub_3B2F80(FeslBuffer *answer, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B2CF0(answer, false);
}

/* GDET: more about a game */
void GameBrowserImpl::sub_3B2FA0(FeslBuffer *message)
{
    GameDetailRecord record(message);
    int lobbyNumber = record.lobby;
    int game = record.game;

    if (!message->sub_3ABE60()) {
        LobbyImpl *lobby = (LobbyImpl *)lobbyById(lobbyNumber);
        if (lobby)
            lobby->sub_3BF3A0(&record);
        listener->v24(lobbyNumber, game);
    }
}

/* PDAT: a player of a game */
void GameBrowserImpl::sub_3B3010(FeslBuffer *message)
{
    PlayerRecord record(message);
    int lobbyNumber = record.lobby;
    bool last = false;
    int game = record.game;
    int player = record.id;

    if (!message->sub_3ABE60()) {
        LobbyImpl *lobby = (LobbyImpl *)lobbyById(lobbyNumber);
        if (lobby) {
            int question = message->question;
            last = lobby->sub_3BF3F0(&record, question);
        }
        listener->v28(lobbyNumber, game, player);
        if (last)
            listener->v18(lobbyNumber, game);
    }
}

/* asks for the players of a game */
void GameBrowserImpl::sub_3B30C0(int lobby, int game)
{
    FeslBuffer message(question, sizeof(question));

    theater->game(&message, lobby, game);
    transactor->send(&message, sub_3B2F80, (int)this, milliseconds);
}

/* our request for this game */
EntryRequestImpl *GameBrowserImpl::sub_3B3120(int lobby, int game)
{
    for (EntryRequestImpl *request = requests; request < requests + 4; request++)
        if (request->requestState && request->lobbyNumber.value == lobby && request->gameNumber.value == game)
            return request;
    return 0;
}

EntryRequestImpl::EntryRequestImpl() : playerNumber(0), gameNumber(0), lobbyNumber(0)
{
    clear();
}

int EntryRequestImpl::state()
{
    return requestState;
}

EngineId EntryRequestImpl::matchId()
{
    return gameNumber;
}

EngineId EntryRequestImpl::lobbyId()
{
    return lobbyNumber;
}

int EntryRequestImpl::queueLength()
{
    return waitLength;
}

int EntryRequestImpl::queuePlace()
{
    return waitPlace;
}

EngineId EntryRequestImpl::playerId()
{
    return playerNumber;
}

char *EntryRequestImpl::ticket()
{
    return ticketText.mBuffer;
}

FeslAddress *EntryRequestImpl::address()
{
    return (FeslAddress *)host;
}

char *EntryRequestImpl::ugid()
{
    return ugidText;
}

int EntryRequestImpl::reason()
{
    return reasonCode;
}

FoundMatch *EntryRequestImpl::found()
{
    return (FoundMatch *)foundMatch;
}

/* what the server says without being asked */
static void sub_3B3420(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B2CF0(message, true);
}

static void sub_3B3440(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B2FA0(message);
}

static void sub_3B3450(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B3010(message);
}

static void sub_3B3460(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B2B80(message);
}

static void sub_3B3470(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B2C30(message);
}

static void sub_3B3480(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B2CA0(message);
}

static void sub_3B3490(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->hub->sub_3AAB20(LOST_CONNECTION);
}

void GameBrowserImpl::login(char *name, char *password)
{
    if (mState != STATE_READY) {
        listener->v08(WRONG_STATE);
        return;
    }
    mState = GameBrowserStateLoggingIn;
    FeslBuffer message(question, sizeof(question));
    const char *mac = hub->unk2E3;
    const char *console = hub->unk283;
    theater->login(&message, console, mac, hub->sub_3AAE30(), password, name);
    transactor->send(&message, sub_3B20E0, (int)this, milliseconds);
}

NetRegion *GameBrowserImpl::regionById(int id)
{
    return regions.find(id);
}

NetLobby *GameBrowserImpl::lobbyById(int id)
{
    return lobbies.find(id);
}

/* tells the server all about our game */
void GameBrowserImpl::publish()
{
    FeslBuffer message(question, sizeof(question));
    int i;

    theater->bracket(&message, true);
    transactor->send(&message, 0, (int)this, milliseconds);

    int count = gameKeys.count;
    NetPair *values = gameValues.items;
    for (i = 0; i < count; i++) {
        NetPair &value = gameValues[i];

        value.name = sub_3B38E0(&gameKeys, i);
        value.value = mHostedGame->get(value.name);
    }
    theater->setGame(&message, 0, values, count, mHostedGame->closed());
    transactor->send(&message, 0, (int)this, milliseconds);

    count = detailKeys.count;
    values = detailValues.items;
    for (i = 0; i < count; i++) {
        NetPair &value = detailValues[i];

        value.name = sub_3B38E0(&detailKeys, i);
        value.value = mHostedGame->status(value.name);
    }
    theater->setDetails(&message, values, count);
    transactor->send(&message, 0, (int)this, milliseconds);

    values = playerValues.items;
    count = playerKeys.count;
    int numPlayers = mHostedGame->numPlayers();
    for (int p = 0; p < numPlayers; p++) {
        NetHostedPlayer *player = mHostedGame->player(p);

        if (player->GetState() == STATE_ACTIVE) {
            EngineId id = player->id();

            for (i = 0; i < count; i++) {
                NetPair &value = playerValues[i];

                value.name = sub_3B38E0(&playerKeys, i);
                value.value = player->get(value.name);
            }
            theater->setPlayer(&message, id.value, values, count);
            transactor->send(&message, 0, (int)this, milliseconds);
        }
    }
    theater->bracket(&message, false);
    transactor->send(&message, 0, (int)this, milliseconds);
}

/* QLEN: how it stands with the queue we wait in */
void GameBrowserImpl::sub_3B3850(FeslBuffer *message)
{
    QueueRecord record(message);
    EntryRequestImpl *peri = sub_3B3120(record.lobby, record.game);

    if (!peri) {
        FESL_ASSERT(peri, 1548);
        return;
    }
    peri->waitLength = record.queueLength;
    peri->waitPlace = record.queuePlace;
    listener->v2C(peri, 0);
}

/* a name of an agreed list */
char *GameBrowserImpl::sub_3B38E0(FeslArray<FeslString> *names, int i)
{
    return (*names)[i].mBuffer;
}

int GameBrowserImpl::sub_3B3900(FeslArray<FeslString> *names, const char *name)
{
    for (int i = 0; i < names->count; i++)
        if (strcmp(name, sub_3B38E0(names, i)) == 0)
            return i;
    return -1;
}

void GameBrowserImpl::sub_3B3970(EntryRequestImpl *request)
{
    request->clear();
    sub_3BF9C0()->disconnect();
}

/* RDAT: the next region of the list */
void GameBrowserImpl::sub_3B3AD0(FeslBuffer *message)
{
    if (message->sub_3ABE60() || message->question != regionsQuestion)
        return;
    RegionRecord record(message);
    regions[regionsReceived++]->sub_3BF9F0(&record, this);
    if (regionsReceived >= regions.count)
        listener->v0C(0);
}

/* LDAT: the next lobby of the list */
void GameBrowserImpl::sub_3B3B60(FeslBuffer *message)
{
    if (message->sub_3ABE60() || message->question != lobbiesQuestion)
        return;
    LobbyRecord record(message);
    lobbies[lobbiesReceived++]->sub_3BEEE0(&record, this);
    if (lobbiesReceived >= lobbies.count)
        listener->v10(0);
}

static void sub_3B3BF0(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B3AD0(message);
}

static void sub_3B3C00(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B3B60(message);
}

static void sub_3B3C10(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B3850(message);
}

void GameBrowserImpl::clearRegions()
{
    regions.clear();
    regionsReceived = 0;
    regionsQuestion = 0;
}

NetRegion *GameBrowserImpl::region(int i)
{
    return regions[i];
}

void GameBrowserImpl::clearLobbies()
{
    lobbies.clear();
    lobbiesReceived = 0;
    lobbiesQuestion = 0;
}

NetLobby *GameBrowserImpl::lobby(int i)
{
    return lobbies[i];
}

/* the answer to EGAM. That we are let in comes later, as EGEG */
void GameBrowserImpl::sub_3B3CE0(FeslBuffer *answer, EntryRequestImpl *request)
{
    RefusalRecord record(answer);
    int error = 0;

    if (answer->sub_3ABE60()) {
        error = answer->sub_3BE4D0();
        if (error == 'queu') {
            error = 0;
            request->waitPlace = record.queuePlace;
            request->waitLength = record.queueLength;
            request->requestState = REQUEST_QUEUED;
        } else {
            request->requestState = REQUEST_NONE;
            request->sub_3B1FC0(record.reason);
        }
    } else if (request->ownGame) {
        enterOwn = false;
    }
    listener->v2C(request, error);
    if (request->requestState == REQUEST_NONE)
        sub_3B3970(request);
}

static void sub_3B3DB0(FeslBuffer *answer, int arg)
{
    EntryRequestImpl *request = (EntryRequestImpl *)arg;

    request->browser->sub_3B3CE0(answer, request);
}

/* asks to be let into a game */
void GameBrowserImpl::join(int lobby, int match)
{
    EntryRequestImpl *request = freeRequest();

    if (!request) {
        listener->v2C(0, TOO_MANY_REQUESTS);
        return;
    }
    bool own = false;
    if (mHostedGame) {
        if (mHostedGame->lobby().value == lobby) {
            if (mHostedGame->id().value == match)
                own = true;
        }
    }
    request->clear();
    if (sub_3B3120(lobby, match)) {
        listener->v2C(0, ASKED_ALREADY);
        return;
    }
    request->lobbyNumber = lobby;
    request->gameNumber = match;
    request->requestState = REQUEST_ASKED;
    request->ownGame = own;
    listener->v2C(request, 0);
    FeslBuffer message(question, sizeof(question));
    theater->enter(&message, lobby, match, getPort());
    transactor->send(&message, sub_3B3DB0, (int)request, milliseconds);
}

/* gives up a request */
void GameBrowserImpl::leave(int lobby, int match)
{
    EntryRequestImpl *peri = sub_3B3120(lobby, match);

    if (!peri) {
        FESL_ASSERT(peri, 798);
        return;
    }
    sub_3B3970(peri);
    FeslBuffer message(question, sizeof(question));
    theater->cancel(&message, lobby, match);
    transactor->send(&message, sub_3B2180, (int)this, milliseconds);
}

/* we are not in this game any more */
void GameBrowserImpl::sub_3B3FE0(int lobby, int game)
{
    for (int i = 0; i < 4; i++) {
        EntryRequestImpl *request = &requests[i];

        if (request->requestState != REQUEST_NONE && request->gameNumber.value == game && request->lobbyNumber.value == lobby) {
            listener->v30(lobby, game, 0);
            sub_3B3970(request);
            return;
        }
    }
}

/* GREM */
void GameBrowserImpl::sub_3B4040(FeslBuffer *message)
{
    RemovalRecord record(message);

    sub_3B3FE0(record.lobby, record.game);
}

/* the way to the host has been tried */
void GameBrowserImpl::done(int error, EntryRequestImpl *request)
{
    if (!request || request->requestState != REQUEST_TRIED)
        return;
    if (error) {
        sub_3AA340()->print(0, "probe err %d\n", error);
        if (request->address()->type == 0 && !request->triedInner && request->inner.ip) {
            request->triedInner = true;
            demangler->sub_3BD610(&request->inner, 1, request);
            return;
        }
        leave(request->lobbyId().value, request->matchId().value);
        request->requestState = REQUEST_NONE;
        listener->v2C(request, error);
        sub_3B3970(request);
        return;
    }
    if (request->triedInner)
        request->host = &request->inner;
    request->requestState = REQUEST_IN;
    request->foundMatch = sub_3BF9C0()->info();
    if (request->host->type == 1)
        request->host->ip = ntohl(sub_3BF9C0()->address()->s_addr);
    listener->v2C(request, 0);
}

/* EGEG: we are let in, or not */
void GameBrowserImpl::sub_3B41F0(FeslBuffer *message)
{
    EnterRecord record(message);
    EntryRequestImpl *peri = sub_3B3120(record.lobby, record.game);

    if (!peri) {
        FESL_ASSERT(peri, 1476);
        return;
    }
    if (strlen(record.ticket) == 0) {
        peri->requestState = REQUEST_NONE;
        peri->sub_3B1FC0(record.reason);
        listener->v2C(peri, 'jden');
        sub_3B3970(peri);
        return;
    }
    bool probe = !peri->ownGame && record.lobby != LAN_LOBBY;
    peri->requestState = REQUEST_TRIED;
    peri->playerNumber = record.player;
    peri->ticketText.sub_3BB690(record.ticket);
    sub_3A9CB0(peri->ugidText, sizeof(peri->ugidText), record.ugid);
    if (record.live[0]) {
        peri->live.sub_3A9DB0(record.live, record.port);
        peri->host = &peri->live;
    } else {
        peri->inner.sub_3A9D50(record.innerIp, record.innerPort);
        peri->outer.sub_3A9D50(record.ip, record.port);
        peri->host = &peri->outer;
    }
    if (record.lobby == LAN_LOBBY)
        peri->foundMatch = sub_3BF9C0()->info();
    if (!probe) {
        peri->requestState = REQUEST_IN;
        listener->v2C(peri, 0);
        return;
    }
    listener->v2C(peri, 0);
    demangler->sub_3BD610(peri->host, 1, peri);
}

GameBrowserImpl::GameBrowserImpl(ServiceHubImpl *newHub)
{
    hub = newHub;
    theater = hub->sub_3AB380();
    transactor = 0;
    lan = 0;
    listener = 0;
    pinger = 0;
    lobbiesReceived = 0;
    outerPort = 0;
    port = 0;
    mHostedGame = 0;
    enterOwn = false;
    regionsQuestion = 0;
    lobbiesQuestion = 0;
    demangler = 0;
    mState = 0;
    milliseconds = 10000;
}

GameBrowserImpl::~GameBrowserImpl()
{
    if (pinger) {
        pinger->sub_3BFB40();
        delete pinger;
        pinger = 0;
    }
    transactor = 0;
    theater = 0;
    hub = 0;
    delete mHostedGame;
    mHostedGame = 0;
    delete lan;
    lan = 0;
    delete demangler;
    demangler = 0;
}

void GameBrowserImpl::setMatchNames(const char **names, int count)
{
    gameKeys.resize(count);
    gameValues.resize(count);
    for (int i = 0; i < count; i++)
        gameKeys[i].sub_3BB690(names[i]);
}

void GameBrowserImpl::setStatusNames(const char **names, int count)
{
    detailKeys.resize(count);
    detailValues.resize(count);
    for (int i = 0; i < count; i++)
        detailKeys[i].sub_3BB690(names[i]);
}

void GameBrowserImpl::setPlayerNames(const char **names, int count)
{
    playerKeys.resize(count);
    playerValues.resize(count);
    for (int i = 0; i < count; i++)
        playerKeys[i].sub_3BB690(names[i]);
}

static void sub_3B49A0(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B41F0(message);
}

static void sub_3B49B0(FeslBuffer *message, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B4040(message);
}

/* begins: with the server, on the cable, or both */
void GameBrowserImpl::start(bool newInternet, bool local, NetSocket *socket)
{
    if (mState != 0) {
        listener->v00(WRONG_STATE);
        return;
    }
    mState = GameBrowserStateConnectingNetwork;
    internet = newInternet;
    systemLink = local;
    hub->sub_3AAC40(socket);
    transactor = (TransactorImpl *)theater->sender();
    transactor->states->add(this, 0);
    transactor->listen(&rdatTag, sub_3B3BF0, (int)this);
    transactor->listen(&ldatTag, sub_3B3C00, (int)this);
    transactor->listen(&gdatTag, sub_3B3420, (int)this);
    transactor->listen(&gdetTag, sub_3B3440, (int)this);
    transactor->listen(&pdatTag, sub_3B3450, (int)this);
    transactor->listen(&egrqTag, sub_3B3460, (int)this);
    transactor->listen(&egegTag, sub_3B49A0, (int)this);
    transactor->listen(&qlenTag, sub_3B3C10, (int)this);
    transactor->listen(&kickTag, sub_3B3470, (int)this);
    transactor->listen(&pingTag, sub_3B3480, (int)this);
    transactor->listen(&gremTag, sub_3B49B0, (int)this);
    transactor->listen(&discTag, sub_3B3490, (int)this);
    if (local) {
        lan = new LanTheater(newInternet, this);
        lan->sub_3BFE70(transactor);
    }
    if (newInternet)
        hub->sub_3AB540();
    pinger = new Pinger(this);
    pinger->sub_3BFC20();
    demangler = new Demangler(this);
    demangler->setListener(this);
}

/* the answer to RLST: so many regions follow */
void GameBrowserImpl::sub_3B4BA0(FeslBuffer *answer)
{
    if (answer->sub_3ABE60()) {
        int error = answer->sub_3BE4D0();

        listener->v0C(error);
        return;
    }
    int count = answer->sub_3ABEB0("NUM-REGIONS", 0);
    if (count) {
        regions.resize(count);
        regionsReceived = 0;
        regionsQuestion = answer->question;
        return;
    }
    listener->v0C(0);
}

static void sub_3B4C10(FeslBuffer *answer, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B4BA0(answer);
}

void GameBrowserImpl::askRegions()
{
    clearRegions();
    FeslBuffer message(question, sizeof(question));
    theater->regions(&message);
    transactor->send(&message, sub_3B4C10, (int)this, milliseconds);
}

/* the answer to LLST: so many lobbies follow */
void GameBrowserImpl::sub_3B4C80(FeslBuffer *answer)
{
    if (answer->sub_3ABE60()) {
        int error = answer->sub_3BE4D0();

        listener->v10(error);
        return;
    }
    int count = answer->sub_3ABEB0("NUM-LOBBIES", 0);
    if (count) {
        lobbies.resize(count);
        lobbiesReceived = 0;
        lobbiesQuestion = answer->question;
        return;
    }
    listener->v10(0);
}

static void sub_3B4CF0(FeslBuffer *answer, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B4C80(answer);
}

void GameBrowserImpl::askLobbies(bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, int numSettings, const char *favoritePlayers, const char *favoriteMatches,
    __int64 *players, int numPlayers, const char **matches, int numMatches)
{
    char playerList[256];
    char matchList[256];

    clearLobbies();
    FeslBuffer message(question, sizeof(question));
    matchList[0] = 0;
    playerList[0] = 0;
    sub_3BB410(players, numPlayers, playerList, sizeof(playerList), ';');
    sub_3BB540(matches, numMatches, matchList, sizeof(matchList), ';');
    theater->lobbies(&message, favorites, notFull, notPrivate, minSize, settings, numSettings, favoritePlayers, favoriteMatches, playerList, matchList);
    transactor->send(&message, sub_3B4CF0, (int)this, milliseconds);
}

/* the answer to RGAM: our game is gone */
void GameBrowserImpl::sub_3B4E20(FeslBuffer *answer)
{
    sub_3B3FE0(mHostedGame->lobby().value, mHostedGame->id().value);
    delete mHostedGame;
    mHostedGame = 0;
    listener->v38(0);
}

static void sub_3B4E90(FeslBuffer *answer, int arg)
{
    ((GameBrowserImpl *)arg)->sub_3B4E20(answer);
}

/* closes our game */
void GameBrowserImpl::close()
{
    FeslBuffer message(question, sizeof(question));

    theater->remove(&message);
    transactor->send(&message, sub_3B4E90, (int)this, milliseconds);
}

GameBrowserImpl *sub_3B4EF0(ServiceHubImpl *hub)
{
    return new GameBrowserImpl(hub);
}

/* who is told what happens; 0x3B64B0, folded */
void GameBrowserImpl::setListener(EngineListener *who)
{
    listener = who;
}

/* how many have come */
int GameBrowserImpl::numLobbies()
{
    return lobbiesReceived;
}
