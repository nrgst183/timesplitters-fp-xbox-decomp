#ifndef FESL_THEATERSERVICE_H
#define FESL_THEATERSERVICE_H
/* theaterservice.cpp: the questions to the server that knows the lobbies and games, "thtr". What the letters mean is a guess from the values;
   TheaterService::CreateGame stands in a text of the original */
#include "service.h"
#include "matches.h"
#include "owner.h"
#include "gamerecords.h"

/* EGEG: we are let into a game, or not */
struct EnterRecord : public GameIds {
    EnterRecord(FeslBuffer *message);                               /* 0x3B8720 */
    int   player;                                                   /* 0x008 PID */
    int   port;                                                     /* 0x00C P */
    int   innerPort;                                                /* 0x010 INT-PORT */
    char  ticket[128];                                              /* 0x014 TICKET */
    char  reason[256];                                              /* 0x094 REASON */
    char  ip[32];                                                   /* 0x194 I */
    char  innerIp[32];                                              /* 0x1B4 INT-IP */
    char  live[32];                                                 /* 0x1D4 I again when PL is xbox: an address of Xbox Live */
    char  platform[16];                                             /* 0x1F4 PL */
    char  ugid[37];                                                 /* 0x204 UGID */
};
ASSERT_SIZE(EnterRecord, 0x22C);

/* table 0x4B5390 */
class TheaterService : public FeslService {
public:
    virtual ~TheaterService() {}
    virtual void connect(FeslBuffer *question, const char *product, const char *version, const char *platform, const char *locale) = 0;     /* 0x0C CONN */
    virtual void login(FeslBuffer *question, const char *console, const char *mac, const char *sku, const char *key, const char *name) = 0; /* 0x10 USER */
    virtual void regions(FeslBuffer *question) = 0;                 /* 0x14 RLST */
    virtual void lobbies(FeslBuffer *question, bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, unsigned int numSettings,
        const char *players, const char *games, const char *playerUsers, const char *gameUsers) = 0;            /* 0x18 LLST */
    virtual void games(FeslBuffer *question, int lobby, bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, unsigned int numSettings,
        const char *players, const char *games, int after, int count, const char *playerUsers, const char *gameUsers) = 0;      /* 0x1C GLST */
    virtual void game(FeslBuffer *question, int lobby, int game) = 0;                           /* 0x20 GDAT */
    virtual void create(FeslBuffer *question, int region, int lobby, bool reserveHost, const char *name, int port, int innerPort, int maxPlayers, const char *password,
        NetPair *settings, unsigned int numSettings, BlobOwner *reserved, unsigned int numReserved, int timeout, const char *ugid, const char *secret) = 0;     /* 0x24 CGAM */
    virtual void setGame(FeslBuffer *question, const char *name, NetPair *settings, int numSettings, int join) = 0;     /* 0x28 UGAM */
    virtual void setDetails(FeslBuffer *question, NetPair *settings, int numSettings) = 0;      /* 0x2C UGDE */
    virtual void setPlayer(FeslBuffer *question, int player, NetPair *settings, int numSettings) = 0;       /* 0x30 UPLA */
    virtual void bracket(FeslBuffer *question, bool start) = 0;     /* 0x34 UBRA the changes between a start and an end belong together (guess) */
    virtual void enter(FeslBuffer *question, int lobby, int game, int port) = 0;                /* 0x38 EGAM */
    virtual void cancel(FeslBuffer *question, int lobby, int game) = 0;                         /* 0x3C ECNL */
    virtual void answerEntry(FeslBuffer *question, bool allowed, int player, int reason) = 0;   /* 0x40 EGRS */
    virtual void entered(FeslBuffer *question, int player, NetPair *settings, int numSettings) = 0;         /* 0x44 PENT */
    virtual void left(FeslBuffer *question, int player) = 0;        /* 0x48 PLVT */
    virtual void remove(FeslBuffer *question) = 0;                  /* 0x4C RGAM */
    virtual void ping(FeslBuffer *question) = 0;                    /* 0x50 PING */
    virtual void abuse(FeslBuffer *question, int lobby, int game, int player, int type, const char *reason) = 0;    /* 0x54 ABUS */
    virtual void reserve(FeslBuffer *question, __int64 *users, unsigned int count, int action, int timeout) = 0;    /* 0x58 RESV */
    virtual void keep(FeslBuffer *question, int timeout) = 0;       /* 0x5C KEEP */
    virtual void hosted(FeslBuffer *question, const char *ugid, const char *secret, int port, int innerPort) = 0;   /* 0x60 HGAM */
};

/* 12 bytes, table 0x4B5450 */
class TheaterServiceImpl : public TheaterService, public HubUser, public FeslHeap {
public:
    TheaterServiceImpl(ServiceHubImpl *newHub) : HubUser(newHub) {}
    virtual FeslSender *sender();                                   /* 0x3B96F0 */
    virtual const ServiceTag *tag(FeslBuffer *message);             /* 0x3B9700 */
    virtual void connect(FeslBuffer *question, const char *product, const char *version, const char *platform, const char *locale);          /* 0x3B8890 */
    virtual void login(FeslBuffer *question, const char *console, const char *mac, const char *sku, const char *key, const char *name);
    virtual void regions(FeslBuffer *question);                     /* 0x3B89B0 */
    virtual void lobbies(FeslBuffer *question, bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, unsigned int numSettings,
        const char *players, const char *games, const char *playerUsers, const char *gameUsers);
    virtual void games(FeslBuffer *question, int lobby, bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, unsigned int numSettings,
        const char *players, const char *games, int after, int count, const char *playerUsers, const char *gameUsers);
    virtual void game(FeslBuffer *question, int lobby, int game);   /* 0x3B8C50 */
    virtual void create(FeslBuffer *question, int region, int lobby, bool reserveHost, const char *name, int port, int innerPort, int maxPlayers, const char *password,
        NetPair *settings, unsigned int numSettings, BlobOwner *reserved, unsigned int numReserved, int timeout, const char *ugid, const char *secret);
    virtual void setGame(FeslBuffer *question, const char *name, NetPair *settings, int numSettings, int join);
    virtual void setDetails(FeslBuffer *question, NetPair *settings, int numSettings);
    virtual void setPlayer(FeslBuffer *question, int player, NetPair *settings, int numSettings);
    virtual void bracket(FeslBuffer *question, bool start);         /* 0x3B9200 */
    virtual void enter(FeslBuffer *question, int lobby, int game, int port);
    virtual void cancel(FeslBuffer *question, int lobby, int game);
    virtual void answerEntry(FeslBuffer *question, bool allowed, int player, int reason);
    virtual void entered(FeslBuffer *question, int player, NetPair *settings, int numSettings);
    virtual void left(FeslBuffer *question, int player);            /* 0x3B9410 */
    virtual void remove(FeslBuffer *question);                      /* 0x3B9440 */
    virtual void ping(FeslBuffer *question);                        /* 0x3B9460 */
    virtual void abuse(FeslBuffer *question, int lobby, int game, int player, int type, const char *reason);
    virtual void reserve(FeslBuffer *question, __int64 *users, unsigned int count, int action, int timeout);
    virtual void keep(FeslBuffer *question, int timeout);           /* 0x3B9630 */
    virtual void hosted(FeslBuffer *question, const char *ugid, const char *secret, int port, int innerPort);
};
ASSERT_SIZE(TheaterServiceImpl, 12);

extern "C" TheaterService *sub_3B9770(ServiceHubImpl *hub);         /* a new one */

/* what the server says without being asked: the browser listens for these */
extern ServiceTag rdatTag, ldatTag, gdatTag, gdetTag, pdatTag, egegTag, egrqTag, qlenTag, pingTag, kickTag, gremTag, discTag;
#endif
