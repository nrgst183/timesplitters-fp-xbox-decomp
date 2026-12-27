/* flags: /GS */
/* a game in the list of a lobby, and the game we have opened ourselves (the original's name of the file is not known) */
#include <string.h>
#include "fesl/gamebrowser.h"
#include "fesl/gamebrowserpinger.h"

int GameImpl::playerOrderCount;
PlayerOrder *GameImpl::playerOrderRules;

/* nothing is known of it */
void GameImpl::sub_3BD9F0()
{
    browser = 0;
    nameText = 0;
    hostNameText = 0;
    versionText = 0;
    values = 0;
    details = 0;
    pool.sub_3BB980();
    detailPool.sub_3BB980();
    playersReceived = 0;
    pingTime = -1;
    maxPlayerCount = 0;
    playerCount = 0;
    joiningCount = 0;
    waitingCount = 0;
    hasPassword = false;
    isFavorite = false;
    favoriteCount = 0;
    hostUserId = 0;
    ugidText = 0;
    mode = 0;
}

char *GameImpl::name()
{
    return nameText;
}

char *GameImpl::ugid()
{
    return ugidText;
}

char *GameImpl::hostName()
{
    return hostNameText;
}

char *GameImpl::version()
{
    return versionText;
}

FeslAddress *GameImpl::address()
{
    return (FeslAddress *)host;
}

int GameImpl::maxPlayers()
{
    return maxPlayerCount;
}

int GameImpl::numPlayers()
{
    return playerCount;
}

int GameImpl::numJoining()
{
    return joiningCount;
}

int GameImpl::numWaiting()
{
    return waitingCount;
}

bool GameImpl::password()
{
    return hasPassword;
}

bool GameImpl::favorite()
{
    return isFavorite;
}

int GameImpl::numFavorites()
{
    return favoriteCount;
}

__int64 GameImpl::hostUser()
{
    return hostUserId;
}

int GameImpl::ping()
{
    return pingTime;
}

void GameImpl::askPing()
{
    pingTime = -2;
    browser->pinger->sub_3BFC40(host, lobbyId, number);
}

int GameImpl::joinMode()
{
    return mode;
}

/* a setting; 0 when it is not known */
char *GameImpl::get(const char *name)
{
    if (values) {
        int i = browser->sub_3B3900(&browser->gameKeys, name);
        if (i != -1)
            return values[i];
    }
    return 0;
}

char *GameImpl::status(const char *name)
{
    if (details) {
        int i = browser->sub_3B3900(&browser->detailKeys, name);
        if (i != -1)
            return details[i];
    }
    return 0;
}

void GameImpl::askPlayers()
{
    clearPlayers();
    browser->sub_3B30C0(lobbyId.value, number.value);
}

int GameImpl::numReceived()
{
    return playersReceived;
}

/* which of two players comes first. That the name of a rule is read through a member is a guess; it fits the order at 0x3BDC61 (the table of the object before the name) */
int GameImpl::comparePlayers(NetMatchPlayer *a, NetMatchPlayer *b)
{
    int order = 0;

    for (int i = 0; i < playerOrderCount; i++) {
        PlayerOrder *rule = &playerOrderRules[i];
        char *textA = 0, *textB = 0;

        order = 0;
        switch (rule->what) {
        case 0:
            textA = a->name();
            textB = b->name();
            break;
        case 5:
            if (rule->getName()) {
                textA = a->get(rule->getName());
                textB = b->get(rule->getName());
            }
            break;
        }
        switch (rule->what) {
        case 0:
        case 5:
            if (textA && textB)
                order = strcmp(textA, textB);
            break;
        }
        if (order > 0)
            return rule->ascending ? 1 : -1;
        if (order < 0)
            return rule->ascending ? -1 : 1;
    }
    return order;
}

void HostedGameImpl::setClosed(int closed)
{
    notOpen = closed;
}

void HostedGameImpl::setUgid(const char *text)
{
    sub_3A9CB0(ugidText, sizeof(ugidText), text);
}

char *HostedGameImpl::ugid()
{
    return ugidText;
}

void HostedGameImpl::setSecret(const char *text)
{
    sub_3A9CB0(secretText, sizeof(secretText), text);
}

char *HostedGameImpl::secret()
{
    return secretText;
}

EngineId HostedGameImpl::lobby()
{
    return lobbyId;
}

/* his place is free again */
void HostedGameImpl::sub_3BDDB0(HostedPlayerImpl *player)
{
    player->sub_3BEAD0(0);
}

/* counts the texts */
void GameImpl::sub_3BDF30(GameRecord *record)
{
    char value[64];

    pool.sub_3BB730(record->name);
    pool.sub_3BB730(record->hostName);
    pool.sub_3BB730(record->version);
    if (record->sub_3B8570())
        pool.sub_3BB710(sizeof(FeslXboxAddress));
    else
        pool.sub_3BB710(sizeof(FeslAddress));
    FeslArray<FeslString> *keys = &browser->gameKeys;
    int count = keys->count;
    pool.sub_3BB710(count * sizeof(char *));
    for (int i = 0; i < count; i++) {
        char *key = browser->sub_3B38E0(keys, i);
        value[0] = 0;
        if (record->sub_3B8580(key, value, sizeof(value)))
            pool.sub_3BB730(value);
    }
}

/* the same for the details */
void GameImpl::sub_3BE000(GameDetailRecord *record)
{
    char value[64];
    FeslArray<FeslString> *keys = &browser->detailKeys;
    int count = keys->count;

    detailPool.sub_3BB710(count * sizeof(char *));
    for (int i = 0; i < count; i++) {
        char *key = browser->sub_3B38E0(keys, i);
        value[0] = 0;
        if (record->sub_3B8640(key, value, sizeof(value)))
            detailPool.sub_3BB730(value);
    }
    detailPool.sub_3BB730(record->ugid);
}

NetMatchPlayer *GameImpl::memberById(int id)
{
    return players.find(id);
}

/* a setting; 0 for a name that was not agreed on */
char *HostedGameImpl::get(const char *name)
{
    int i = browser->sub_3B3900(&browser->gameKeys, name);

    if (i == -1)
        return 0;
    return values[i].mBuffer;
}

char *HostedGameImpl::status(const char *name)
{
    int i = browser->sub_3B3900(&browser->detailKeys, name);

    if (i == -1)
        return 0;
    return details[i].mBuffer;
}

int HostedGameImpl::set(const char *name, const char *value)
{
    int i = browser->sub_3B3900(&browser->gameKeys, name);

    if (i == -1)
        return -301;
    values[i].sub_3BB690(value);
    return 0;
}

int HostedGameImpl::setStatus(const char *name, const char *value)
{
    int i = browser->sub_3B3900(&browser->detailKeys, name);

    if (i == -1)
        return -301;
    details[i].sub_3BB690(value);
    return 0;
}

void GameImpl::sub_3BE2E0(GameDetailRecord *record)
{
    char value[64];

    sub_3BE000(record);
    detailPool.sub_3BB760();
    FeslArray<FeslString> *keys = &browser->detailKeys;
    int count = keys->count;
    details = (char **)detailPool.sub_3BB7A0(count * sizeof(char *), true);
    for (int i = 0; i < count; i++) {
        char *key = browser->sub_3B38E0(keys, i);
        value[0] = 0;
        if (!record->sub_3B8640(key, value, sizeof(value)))
            details[i] = 0;
        else
            details[i] = detailPool.sub_3BB800(value);
    }
    ugidText = detailPool.sub_3BB800(record->ugid);
}

/* the next player; true when it was the last */
bool GameImpl::sub_3BE3B0(PlayerRecord *record, int question)
{
    if (question != this->question)
        return false;
    PlayerImpl *player = players[playersReceived];
    playersReceived++;
    player->sub_3BED00(record, browser);
    return playersReceived >= players.count;
}

void GameImpl::clearPlayers()
{
    players.clear();
    playersReceived = 0;
    question = 0;
}

NetMatchPlayer *GameImpl::player(int i)
{
    return players[i];
}

void GameImpl::sortPlayersBy(int (*order)(NetMatchPlayer *a, NetMatchPlayer *b))
{
    if (order)
        players.sort(order);
}

void GameImpl::sortPlayers(int count, PlayerOrder *order)
{
    if (count > 0 && order) {
        playerOrderCount = count;
        playerOrderRules = order;
        players.sort(comparePlayers);
    }
}

int HostedGameImpl::numPlayers()
{
    return players.count;
}

NetHostedPlayer *HostedGameImpl::player(int i)
{
    return players[i];
}

NetHostedPlayer *HostedGameImpl::playerById(int id)
{
    for (int i = 0; i < players.count; i++) {
        HostedPlayerImpl *player = players[i];
        if (player->id().value == id)
            return player;
    }
    return 0;
}

/* a free place; 0 when the game is full */
HostedPlayerImpl *HostedGameImpl::sub_3BE550()
{
    for (int i = 0; i < players.count; i++) {
        HostedPlayerImpl *player = players[i];
        if (player->GetState() == 0) {
            player->place = i;
            return player;
        }
    }
    return 0;
}

/* how many are in the game, how many on their way */
void HostedGameImpl::sub_3BE590(int *active, int *joining)
{
    int numActive = 0, numJoining = 0;

    for (int i = 0; i < players.count; i++) {
        int state = players[i]->GetState();
        if (state) {
            if (state == 4)
                numActive++;
            else
                numJoining++;
        }
    }
    *active = numActive;
    *joining = numJoining;
}

GameImpl::GameImpl() : number(0), lobbyId(0)
{
    sub_3BD9F0();
}

GameImpl::~GameImpl()
{
    sub_3BD9F0();
}

/* LISTED: it comes in the list of a lobby and its players are not asked for */
void GameImpl::sub_3BE6F0(GameRecord *record, GameBrowserImpl *games, bool listed, int question)
{
    char value[64];

    browser = games;
    lobbyId.value = record->lobby;
    number.value = record->game;
    sub_3BDF30(record);
    pool.sub_3BB760();
    nameText = pool.sub_3BB800(record->name);
    hostNameText = pool.sub_3BB800(record->hostName);
    versionText = pool.sub_3BB800(record->version);
    mode = record->joinMode;
    char *live = record->sub_3B8570();
    if (live) {
        host = (FeslAddressBase *)pool.sub_3BB7A0(sizeof(FeslXboxAddress), true);
        FeslXboxAddress *address = new (host) FeslXboxAddress;
        host = address;
        address->sub_3A9DB0(live, record->port);
    } else {
        host = (FeslAddressBase *)pool.sub_3BB7A0(sizeof(FeslAddress), true);
        FeslAddress *address = new (host) FeslAddress;
        host = address;
        address->sub_3A9D50(record->ip, record->port);
    }
    FeslArray<FeslString> *keys = &browser->gameKeys;
    int count = keys->count;
    values = (char **)pool.sub_3BB7A0(count * sizeof(char *), true);
    for (int i = 0; i < count; i++) {
        char *key = browser->sub_3B38E0(keys, i);
        value[0] = 0;
        if (!record->sub_3B8580(key, value, sizeof(value)))
            values[i] = 0;
        else
            values[i] = pool.sub_3BB800(value);
    }
    maxPlayerCount = record->maxPlayers;
    playerCount = record->numPlayers;
    joiningCount = record->numJoining;
    waitingCount = record->numWaiting;
    hasPassword = record->password;
    isFavorite = record->favorite;
    favoriteCount = record->numFavorites;
    hostUserId = record->hostUser;
    if (!listed) {
        players.resize(playerCount);
        playersReceived = 0;
        this->question = question;
    }
}

HostedGameImpl::HostedGameImpl(CreateRecord *record, GameBrowserImpl *games) : gameId(0), lobbyId(0)
{
    unk2C = 0;
    ugidText[0] = 0;
    secretText[0] = 0;
    notOpen = 0;
    browser = games;
    gameId.value = record->gameId;
    lobbyId.value = record->lobbyId;
    players.resize(record->maxPlayers);
    values.resize(browser->gameKeys.count);
    details.resize(browser->detailKeys.count);
}

HostedGameImpl::~HostedGameImpl()
{
    browser = 0;
    unk2C = 0;
    ugidText[0] = 0;
    secretText[0] = 0;
    notOpen = 0;
}
