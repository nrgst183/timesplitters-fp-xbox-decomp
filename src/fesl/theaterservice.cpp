/* flags: /GS */
/* the questions to the server that knows the lobbies and games */
#include <stdio.h>
#include "fesl/servicehub.h"
#include "fesl/theaterservice.h"
#include "fesl/platform.h"

extern "C" int dword_77218C = 0;                                        /* our address inside, when it is given and not to be asked for */

static const char *service = "thtr";
static const char *protocol = "2";

static ServiceTag connTag(service, 'CONN');
static ServiceTag userTag(service, 'USER');
static ServiceTag rlstTag(service, 'RLST');
ServiceTag rdatTag(service, 'RDAT');
static ServiceTag llstTag(service, 'LLST');
ServiceTag ldatTag(service, 'LDAT');
static ServiceTag glstTag(service, 'GLST');
ServiceTag gdatTag(service, 'GDAT');
ServiceTag gdetTag(service, 'GDET');
ServiceTag pdatTag(service, 'PDAT');
static ServiceTag cgamTag(service, 'CGAM');
static ServiceTag ugamTag(service, 'UGAM');
static ServiceTag ugdeTag(service, 'UGDE');
static ServiceTag uplaTag(service, 'UPLA');
static ServiceTag ubraTag(service, 'UBRA');
static ServiceTag egamTag(service, 'EGAM');
ServiceTag egegTag(service, 'EGEG');
static ServiceTag ecnlTag(service, 'ECNL');
ServiceTag egrqTag(service, 'EGRQ');
static ServiceTag egrsTag(service, 'EGRS');
ServiceTag qlenTag(service, 'QLEN');
static ServiceTag pentTag(service, 'PENT');
static ServiceTag plvtTag(service, 'PLVT');
static ServiceTag rgamTag(service, 'RGAM');
ServiceTag pingTag(service, 'PING');
static ServiceTag homgTag(service, 'HOMG');
static ServiceTag hmrqTag(service, 'HMRQ');
ServiceTag kickTag(service, 'KICK');
ServiceTag gremTag(service, 'GREM');
static ServiceTag kgamTag(service, 'KGAM');
static ServiceTag abusTag(service, 'ABUS');
ServiceTag discTag(service, 'DISC');
static ServiceTag resvTag(service, 'RESV');
static ServiceTag keepTag(service, 'KEEP');
static ServiceTag hgamTag(service, 'HGAM');

static ServiceTag *tags[] = {
    &connTag, &userTag, &rlstTag, &rdatTag, &llstTag, &ldatTag, &glstTag, &gdatTag, &gdetTag, &pdatTag, &cgamTag, &ugamTag,
    &ugdeTag, &uplaTag, &ubraTag, &egamTag, &egegTag, &ecnlTag, &egrqTag, &egrsTag, &qlenTag, &pentTag, &plvtTag, &rgamTag,
    &pingTag, &homgTag, &hmrqTag, &kickTag, &gremTag, &kgamTag, &abusTag, &discTag, &resvTag, &keepTag, &hgamTag, 0
};

/* what the server says of games */
GameIds::GameIds(FeslBuffer *message)
{
    lobby = message->sub_3ABEB0("LID", 0);
    game = message->sub_3ABEB0("GID", 0);
}

GameRecord::GameRecord(FeslBuffer *newMessage) : GameIds(newMessage)
{
    char mode[10];

    message = newMessage;
    message->sub_3AC030("N", name, sizeof(name));
    maxPlayers = message->sub_3ABEB0("MP", 0);
    message->sub_3AC030("I", ip, sizeof(ip));
    port = message->sub_3ABEB0("P", 0);
    password = message->sub_3ABF70("PW", false);
    numPlayers = message->sub_3ABEB0("AP", 0);
    numJoining = message->sub_3ABEB0("JP", 0);
    numWaiting = message->sub_3ABEB0("QP", 0);
    message->sub_3AC030("HN", hostName, sizeof(hostName));
    hostUser = message->sub_3ABEE0("HU", 0);
    message->sub_3AC030("V", version, sizeof(version));
    favorite = message->sub_3ABF70("F", false);
    numFavorites = message->sub_3ABEB0("NF", 0);
    newMessage->sub_3AC030("PL", live, sizeof(live));
    if (strcmp(live, "XBOX") == 0)
        strncpy(live, ip, sizeof(live));
    else
        live[0] = 0;
    newMessage->sub_3AC030("J", mode, sizeof(mode));
    switch (mode[0]) {
    case 'O': joinMode = 0; break;
    case 'W': joinMode = 1; break;
    case 'C': joinMode = 2; break;
    default: joinMode = 0; break;
    }
}

char *GameRecord::sub_3B8570()
{
    return live[0] ? live : 0;
}

bool GameRecord::sub_3B8580(const char *name, char *out, unsigned int size)
{
    if (name && size > 0) {
        char key[64];
        sprintf(key, "B-%s", name);
        return message->sub_3AC030(key, out, size);
    }
    return false;
}

GameDetailRecord::GameDetailRecord(FeslBuffer *newMessage) : GameIds(newMessage)
{
    message = newMessage;
    ugid[0] = 0;
    message->sub_3AC030("UGID", ugid, sizeof(ugid));
}

bool GameDetailRecord::sub_3B8640(const char *name, char *out, unsigned int size)
{
    if (name && size > 0) {
        char key[64];
        sprintf(key, "D-%s", name);
        return message->sub_3AC030(key, out, size);
    }
    return false;
}

bool PlayerRecord::sub_3B86B0(const char *name, char *out, unsigned int size)
{
    if (name && size > 0) {
        char key[64];
        sprintf(key, "P-%s", name);
        return message->sub_3AC030(key, out, size);
    }
    return false;
}

EnterRecord::EnterRecord(FeslBuffer *message) : GameIds(message)
{
    player = message->sub_3ABEB0("PID", 0);
    message->sub_3AC030("TICKET", ticket, sizeof(ticket));
    message->sub_3AC030("REASON", reason, sizeof(reason));
    message->sub_3AC030("I", ip, sizeof(ip));
    message->sub_3AC030("PL", platform, sizeof(platform));
    _strlwr(platform);
    message->sub_3AC030("UGID", ugid, sizeof(ugid));
    port = message->sub_3ABEB0("P", 0);
    live[0] = 0;
    if (strcmp(platform, "xbox") == 0) {
        strncpy(live, ip, sizeof(live));
        innerIp[0] = 0;
        innerPort = 0;
    } else {
        message->sub_3AC030("INT-IP", innerIp, sizeof(innerIp));
        innerPort = message->sub_3ABEB0("INT-PORT", 0);
    }
}

/* every question of this service needs a connection that is signed on */
static inline void begin(FeslBuffer *question, int kind)
{
    question->sub_3AC070();
    question->kind = kind;
    question->state = 3;
}

void TheaterServiceImpl::connect(FeslBuffer *question, const char *product, const char *version, const char *platform, const char *locale)
{
    begin(question, 'CONN');
    question->sub_3ABFC0("PROT", protocol);
    question->sub_3ABFC0("PROD", product);
    question->sub_3ABFC0("VERS", version);
    if (platform && strlen(platform))
        question->sub_3ABFC0("PLAT", platform);
    question->sub_3ABFC0("LOCALE", locale);
}

void TheaterServiceImpl::login(FeslBuffer *question, const char *console, const char *mac, const char *sku, const char *key, const char *name)
{
    begin(question, 'USER');
    question->sub_3ABFC0("CID", console);
    question->sub_3ABFC0("MAC", mac);
    question->sub_3ABFC0("SKU", sku);
    question->sub_3ABFC0("LKEY", key);
    question->sub_3ABFC0("NAME", name);
}

void TheaterServiceImpl::regions(FeslBuffer *question)
{
    begin(question, 'RLST');
}

void TheaterServiceImpl::lobbies(FeslBuffer *question, bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, unsigned int numSettings,
    const char *players, const char *games, const char *playerUsers, const char *gameUsers)
{
    begin(question, 'LLST');
    question->sub_3ABF30("FILTER-FAV-ONLY", favorites);
    question->sub_3ABF30("FILTER-NOT-FULL", notFull);
    question->sub_3ABF30("FILTER-NOT-PRIVATE", notPrivate);
    question->sub_3ABE80("FILTER-MIN-SIZE", minSize);
    for (unsigned int i = 0; i < numSettings; i++) {
        char name[64] = "";
        sprintf(name, "FILTER-ATTR-%s", settings[i].name);
        question->sub_3ABFC0(name, settings[i].value);
    }
    question->sub_3ABFC0("FAV-PLAYER", players);
    question->sub_3ABFC0("FAV-GAME", games);
    question->sub_3ABFC0("FAV-PLAYER-UID", playerUsers);
    question->sub_3ABFC0("FAV-GAME-UID", gameUsers);
}

void TheaterServiceImpl::games(FeslBuffer *question, int lobby, bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, unsigned int numSettings,
    const char *players, const char *games, int after, int count, const char *playerUsers, const char *gameUsers)
{
    begin(question, 'GLST');
    question->sub_3ABE80("LID", lobby);
    question->sub_3ABF30("FILTER-FAV-ONLY", favorites);
    question->sub_3ABF30("FILTER-NOT-FULL", notFull);
    question->sub_3ABF30("FILTER-NOT-PRIVATE", notPrivate);
    question->sub_3ABE80("FILTER-MIN-SIZE", minSize);
    for (unsigned int i = 0; i < numSettings; i++) {
        char name[64] = "";
        sprintf(name, "FILTER-ATTR-%s", settings[i].name);
        question->sub_3ABFC0(name, settings[i].value);
    }
    question->sub_3ABFC0("FAV-PLAYER", players);
    question->sub_3ABFC0("FAV-GAME", games);
    if (after)
        question->sub_3ABE80("GID", after);
    question->sub_3ABE80("COUNT", count);
    question->sub_3ABFC0("FAV-PLAYER-UID", playerUsers);
    question->sub_3ABFC0("FAV-GAME-UID", gameUsers);
}

void TheaterServiceImpl::game(FeslBuffer *question, int lobby, int game)
{
    begin(question, 'GDAT');
    question->sub_3ABE80("LID", lobby);
    question->sub_3ABE80("GID", game);
}

/* opens our own game; the places kept free are given as "number-kind;number-kind" */
void TheaterServiceImpl::create(FeslBuffer *question, int region, int lobby, bool reserveHost, const char *name, int port, int innerPort, int maxPlayers, const char *password,
    NetPair *settings, unsigned int numSettings, BlobOwner *reserved, unsigned int numReserved, int timeout, const char *ugid, const char *secret)
{
    begin(question, 'CGAM');
    question->sub_3ABE80("RID", region);
    question->sub_3ABE80("LID", lobby);
    question->sub_3ABF30("RESERVE-HOST", reserveHost);
    question->sub_3ABFC0("NAME", name);
    question->sub_3ABE80("PORT", port);
    unsigned int address = dword_77218C;
    if (!address)
        address = sub_3B59D0('addr', 0, 0);
    sub_3AA340()->print(0, "TheaterService::CreateGame addr=%x\n", address);
    if (address) {
        char ip[64];
        sprintf(ip, "%u.%u.%u.%u", (address >> 24) & 0xFF, (address >> 16) & 0xFF, (address >> 8) & 0xFF, address & 0xFF);
        question->sub_3ABE80("INT-PORT", innerPort);
        question->sub_3ABFC0("INT-IP", ip);
    }
    question->sub_3ABE80("MAX-PLAYERS", maxPlayers);
    if (password && strlen(password))
        question->sub_3ABFC0("PASSWORD", password);
    if (ugid) {
        question->sub_3ABFC0("UGID", ugid);
        question->sub_3ABFC0("SECRET", secret);
    }
    for (unsigned int i = 0; i < numSettings; i++) {
        char key[64] = "";
        sprintf(key, "B-%s", settings[i].name);
        question->sub_3ABFC0(key, settings[i].value);
    }
    if (reserved && numReserved) {
        char *list = (char *)sub_3ABBE0()->alloc(numReserved * 35, 0);
        list[0] = 0;
        for (unsigned int i = 0; i < numReserved; i++) {
            char number[64];
            sprintf(number, "%I64d", reserved[i].id);
            strcat(list, number);
            strcat(list, "-");
            sprintf(number, "%d", reserved[i].kind);
            strcat(list, number);
            if (i < numReserved - 1)
                strcat(list, ";");
        }
        question->sub_3ABFC0("RESERVE-IDS", list);
        question->sub_3ABE80("RESERVE-TIMEOUT", timeout);
        sub_3ABBE0()->release(list, 0);
    }
}

/* what the server says of our game to all others */
void TheaterServiceImpl::setGame(FeslBuffer *question, const char *name, NetPair *settings, int numSettings, int join)
{
    begin(question, 'UGAM');
    question->sub_3ABFC0("NAME", name);
    for (int i = 0; i < numSettings; i++) {
        char key[64] = "";
        sprintf(key, "B-%s", settings[i].name);
        question->sub_3ABFC0(key, settings[i].value);
    }
    switch (join) {
    case 0: question->sub_3ABFC0("JOIN", "O"); break;
    case 1: question->sub_3ABFC0("JOIN", "W"); break;
    case 2: question->sub_3ABFC0("JOIN", "C"); break;
    }
}

/* the same, what only those see who ask for this one game */
void TheaterServiceImpl::setDetails(FeslBuffer *question, NetPair *settings, int numSettings)
{
    begin(question, 'UGDE');
    for (int i = 0; i < numSettings; i++) {
        char key[64] = "";
        sprintf(key, "D-%s", settings[i].name);
        question->sub_3ABFC0(key, settings[i].value);
    }
}

void TheaterServiceImpl::setPlayer(FeslBuffer *question, int player, NetPair *settings, int numSettings)
{
    begin(question, 'UPLA');
    question->sub_3ABE80("PID", player);
    for (int i = 0; i < numSettings; i++) {
        char key[64] = "";
        sprintf(key, "P-%s", settings[i].name);
        question->sub_3ABFC0(key, settings[i].value);
    }
}

void TheaterServiceImpl::bracket(FeslBuffer *question, bool start)
{
    begin(question, 'UBRA');
    question->sub_3ABF30("START", start);
}

void TheaterServiceImpl::enter(FeslBuffer *question, int lobby, int game, int port)
{
    begin(question, 'EGAM');
    question->sub_3ABE80("LID", lobby);
    question->sub_3ABE80("GID", game);
    question->sub_3ABE80("PORT", port);
}

void TheaterServiceImpl::cancel(FeslBuffer *question, int lobby, int game)
{
    begin(question, 'ECNL');
    question->sub_3ABE80("LID", lobby);
    question->sub_3ABE80("GID", game);
}

/* our answer to one who wants to come in; the reason only when he may not */
void TheaterServiceImpl::answerEntry(FeslBuffer *question, bool allowed, int player, int reason)
{
    char text[28];

    begin(question, 'EGRS');
    question->sub_3ABF30("ALLOWED", allowed);
    question->sub_3ABE80("PID", player);
    sprintf(text, "%d", reason);
    if (!allowed)
        question->sub_3ABFC0("REASON", text);
}

void TheaterServiceImpl::entered(FeslBuffer *question, int player, NetPair *settings, int numSettings)
{
    begin(question, 'PENT');
    question->sub_3ABE80("PID", player);
    for (int i = 0; i < numSettings; i++) {
        char key[64] = "";
        sprintf(key, "P-%s", settings[i].name);
        question->sub_3ABFC0(key, settings[i].value);
    }
}

void TheaterServiceImpl::left(FeslBuffer *question, int player)
{
    begin(question, 'PLVT');
    question->sub_3ABE80("PID", player);
}

void TheaterServiceImpl::remove(FeslBuffer *question)
{
    begin(question, 'RGAM');
}

void TheaterServiceImpl::ping(FeslBuffer *question)
{
    begin(question, 'PING');
}

/* a complaint about a player or a game */
void TheaterServiceImpl::abuse(FeslBuffer *question, int lobby, int game, int player, int type, const char *reason)
{
    begin(question, 'ABUS');
    question->sub_3ABE80("LID", lobby);
    question->sub_3ABE80("GID", game);
    if (player)
        question->sub_3ABE80("PID", player);
    const char *name = 0;
    switch (type) {
    case 1: name = "Language"; break;
    case 2: name = "Harassment"; break;
    case 3: name = "Cheating"; break;
    case 4: name = "Illegal"; break;
    case 5: name = "General"; break;
    case 6: name = "Other"; break;
    }
    if (name)
        question->sub_3ABFC0("TYPE", name);
    if (reason && strlen(reason))
        question->sub_3ABFC0("REASON", reason);
}

/* keeps places free for the users, gives them back or all of them */
void TheaterServiceImpl::reserve(FeslBuffer *question, __int64 *users, unsigned int count, int action, int timeout)
{
    char list[256];

    begin(question, 'RESV');
    list[0] = 0;
    sub_3BB410(users, count, list, sizeof(list), ';');
    question->sub_3ABFC0("UIDS", list);
    question->sub_3ABE80("TIMO", timeout);
    switch (action) {
    case 0: question->sub_3ABFC0("ACTION", "HLD"); break;
    case 1: question->sub_3ABFC0("ACTION", "REL"); break;
    case 2: question->sub_3ABFC0("ACTION", "RAL"); break;
    }
}

void TheaterServiceImpl::keep(FeslBuffer *question, int timeout)
{
    begin(question, 'KEEP');
    question->sub_3ABE80("TIMO", timeout);
}

/* goes on being the host of a game that is there already */
void TheaterServiceImpl::hosted(FeslBuffer *question, const char *ugid, const char *secret, int port, int innerPort)
{
    begin(question, 'HGAM');
    question->sub_3ABFC0("SECRET", secret);
    question->sub_3ABFC0("UGID", ugid);
    question->sub_3ABE80("PORT", port);
    int address = sub_3B59D0('addr', 0, 0);
    if (address > 0) {
        question->sub_3ABE80("INT-PORT", innerPort);
        question->sub_3ABE80("INT-IP", address);
    }
}

FeslSender *TheaterServiceImpl::sender()
{
    return getHub()->sub_3AA7A0();
}

const ServiceTag *TheaterServiceImpl::tag(FeslBuffer *message)
{
    if (message->kind == -1)
        return 0;
    for (ServiceTag **t = tags; *t; t++) {
        if ((*t)->number == message->kind)
            return *t;
    }
    return 0;
}

TheaterService *sub_3B9770(ServiceHubImpl *hub)
{
    return new TheaterServiceImpl(hub);
}
