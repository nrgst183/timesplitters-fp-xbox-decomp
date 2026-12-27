#ifndef FESL_GAMEBROWSER_H
#define FESL_GAMEBROWSER_H
/* gamebrowser.cpp and the games and lobbies: the insides of what the game sees as NetEngine, NetLobby, NetMatch and NetSettingsList (src/a/engine.h).
   Sizes and offsets are checked here; the names of the fields come from the values that fill them or are ours. Behind each function stands its address; a body that serves
   several classes (folded by the linker) has one address. */
#include "transactor.h"
#include "games.h"

/* a request to be let into a game, up to four at a time, table 0x4B4ED8 */
class EntryRequestImpl : public NetJoin {
public:
    EntryRequestImpl();                                             /* 0x3B3220 */
    virtual ~EntryRequestImpl() { clear(); }                        /* 0x3B3AB0, 0x3B3390 */
    virtual EngineId matchId();                                     /* 0x3B32D0 */
    virtual EngineId lobbyId();                                     /* 0x3B32E0 */
    virtual int state();                                            /* 0x3B32C0 */
    virtual int queueLength();                                      /* 0x3B32F0 */
    virtual int queuePlace();                                       /* 0x3B3300 */
    virtual EngineId playerId();                                    /* 0x3B3310 */
    virtual char *ticket();                                         /* 0x3B3320 */
    virtual FeslAddress *address();                                 /* 0x3B3330 */
    virtual int reason();                                           /* 0x3B3350 */
    virtual char *ugid();                                           /* 0x3B3340 */
    virtual struct FoundMatch *found();                             /* 0x3B3360 */
    void clear()                                                    /* only inlined */
    {
        requestState = 0;
        waitLength = 0;
        waitPlace = 0;
        ownGame = false;
        triedInner = false;
        playerNumber = 0;
        ticketText.sub_3BB690("");
        gameNumber = 0;
        lobbyNumber = 0;
        ugidText[0] = 0;
    }
    void sub_3B1FC0(const char *text);                              /* the reason, as the server gives it */
    GameBrowserImpl *browser;                                       /* 0x04 */
    int   requestState;                                             /* 0x08 0 none, 1 asked, 3 in the queue, 4 the address is tried, 5 let in */
    int   waitLength;                                               /* 0x0C QLEN: 0x3B3CE0 and 0x3B3850 put the length first */
    int   waitPlace;                                                /* 0x10 QPOS */
    EngineId playerNumber;                                          /* 0x14 PID */
    FeslString ticketText;                                          /* 0x18 TICKET */
    EngineId gameNumber;                                            /* 0x20 GID */
    EngineId lobbyNumber;                                           /* 0x24 LID */
    FeslAddress outer;                                              /* 0x28 IP, PORT */
    FeslAddress inner;                                              /* 0x38 INT-IP, INT-PORT */
    FeslXboxAddress live;                                           /* 0x48 */
    FeslAddressBase *host;                                          /* 0x74 one of the three */
    int   reasonCode;                                               /* 0x78 REASON */
    char  ugidText[37];                                             /* 0x7C UGID */
    struct XboxSessionInfo *foundMatch;                             /* 0xA4 its key and address on the secured net */
    unsigned char ownGame : 1;                                      /* 0xA8 */
    unsigned char triedInner : 1;
};
ASSERT_SIZE(EntryRequestImpl, 0xAC);
ASSERT_OFFSET(EntryRequestImpl, host, 0x74);

/* told that an address has been tried or a key has come, table 0x4B4D80 */
class DemanglerListener {
public:
    virtual void done(int error, EntryRequestImpl *request) = 0;    /* 0x00 */
    virtual void outside(int error, FeslAddress *address, int arg) = 0; /* 0x04 */
};


/* tables 0x4B4F30, 0x4B4F28 at 4, 0x4B4F20 at 8 */
class GameBrowserImpl : public NetEngine, public FeslStateListener, public DemanglerListener, public FeslHeap {
public:
    virtual ~GameBrowserImpl();                                     /* 0x3B4F20 */
    virtual void setListener(EngineListener *who);                  /* 0x3B64B0 */
    virtual void setPort(int port);                                 /* 0x3B2050 */
    virtual void setMatchNames(const char **names, int count);      /* 0x3B47C0 */
    virtual void setStatusNames(const char **names, int count);     /* 0x3B4860 */
    virtual void setPlayerNames(const char **names, int count);     /* 0x3B4900 */
    virtual void start(bool newInternet, bool local, NetSocket *socket); /* 0x3B49C0 */
    virtual void login(char *name, char *password);                 /* 0x3B34B0 */
    virtual bool online();                                          /* 0x3B20F0 */
    virtual bool signedIn();                                        /* 0x3B2110 */
    virtual bool localOnline();                                     /* 0x3B2130 */
    virtual bool localSignedIn();                                   /* 0x3B2150 */
    virtual void clearRegions();                                    /* 0x3B3C20 */
    virtual void askRegions();                                      /* 0x3B4C20 */
    virtual int numRegions();                                       /* 0x3B2170 */
    virtual NetRegion *region(int i);                               /* 0x3B3C60 */
    virtual NetRegion *regionById(int id);                          /* 0x3B3550 */
    virtual void clearLobbies();                                    /* 0x3B3C80 */
    virtual void askLobbies(bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, int numSettings, const char *favoritePlayers, const char *favoriteMatches, __int64 *players, int numPlayers, const char **matches, int numMatches); /* 0x3B4D00 */
    virtual int numLobbies();                                       /* 0x3BDAB0 */
    virtual NetLobby *lobby(int i);                                 /* 0x3B3CC0 */
    virtual NetLobby *lobbyById(int id);                            /* 0x3B3590 */
    virtual void join(int lobby, int match);                        /* 0x3B3DD0 */
    virtual void leave(int lobby, int match);                       /* 0x3B3F40 */
    virtual NetSettingsList *settings();                            /* 0x3B29D0 */
    virtual void create(EngineId region, int lobby, char *name, char *password, NetPair *settings, int numSettings, int maxPlayers, bool enter, struct BlobOwner *reserved, int numReserved,
        int timeout, const char *ugid, const char *secret); /* 0x3B23B0 */
    virtual void publish();                                         /* 0x3B35D0 */
    virtual void close();                                           /* 0x3B4EA0 */
    virtual void answer(int player, bool letIn, int reason);         /* 0x3B2460 */
    virtual void arrived(int player, char *ticket);                 /* 0x3B2630 */
    virtual void left(EngineId player);                             /* 0x3B2740 */
    virtual void reportHost(int lobby, int match, int kind, const char *text); /* 0x3B27F0 */
    virtual void report(int lobby, int match, EngineId player, int kind, const char *text); /* 0x3B2820 */
    virtual void reserve(__int64 *players, int numPlayers, int action, int seconds); /* 0x3B2890 */
    virtual void keep(int seconds);                                 /* 0x3B2900 */
    virtual void takeOver(const char *ugid, const char *secret);    /* 0x3B2960 */
    virtual void v00(int state, int arg, int *status);              /* 0x3B2A70, of FeslStateListener */
    virtual void done(int error, EntryRequestImpl *request);        /* 0x3B40C0 */
    virtual void outside(int error, FeslAddress *address, int arg); /* 0x3B2B60 */
    GameBrowserImpl(class ServiceHubImpl *newHub);                  /* 0x3B44D0 */
    void sub_3B2070(FeslBuffer *answer);                            /* USER */
    void sub_3B21D0(FeslBuffer *answer);                            /* CGAM, HGAM */
    void sub_3B2540(FeslBuffer *answer);                            /* PENT */
    void sub_3B29E0(FeslBuffer *answer);                            /* CONN */
    void sub_3B2B80(FeslBuffer *message);                           /* EGRQ: somebody wants to come in */
    void sub_3B2C30(FeslBuffer *message);                           /* KICK: a player has to go */
    void sub_3B2CA0(FeslBuffer *message);                           /* PING */
    void sub_3B2CF0(FeslBuffer *message, bool listed);              /* GDAT, listed: belongs to a list we have asked for */
    void sub_3B2DC0(FeslBuffer *answer);                            /* GLST */
    void sub_3B2E50(int lobby, bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, int numSettings, const char *favoritePlayers, const char *favoriteMatches,
        __int64 *players, int numPlayers, const char **matches, int numMatches, int max, int after);        /* asks for the games of a lobby */
    void sub_3B2FA0(FeslBuffer *message);                           /* GDET */
    void sub_3B3010(FeslBuffer *message);                           /* PDAT */
    void sub_3B30C0(int lobby, int game);                           /* asks for the players of a game */
    EntryRequestImpl *sub_3B3120(int lobby, int game);              /* our request for this game */
    void sub_3B3850(FeslBuffer *message);                           /* QLEN */
    char *sub_3B38E0(FeslArray<FeslString> *names, int i);          /* a name */
    int  sub_3B3900(FeslArray<FeslString> *names, const char *name);        /* its number; -1 when it was not agreed on */
    void sub_3B3970(EntryRequestImpl *request);                     /* it is over */
    void sub_3B3AD0(FeslBuffer *message);                           /* RDAT */
    void sub_3B3B60(FeslBuffer *message);                           /* LDAT */
    void sub_3B3CE0(FeslBuffer *answer, EntryRequestImpl *request); /* EGAM */
    void sub_3B3FE0(int lobby, int game);                           /* we are not in this game any more */
    void sub_3B4040(FeslBuffer *message);                           /* GREM */
    void sub_3B41F0(FeslBuffer *message);                           /* EGEG */
    void sub_3B4BA0(FeslBuffer *answer);                            /* RLST */
    void sub_3B4C80(FeslBuffer *answer);                            /* LLST */
    void sub_3B4E20(FeslBuffer *answer);                            /* RGAM */
    EntryRequestImpl *freeRequest()                                 /* only inlined */
    {
        for (EntryRequestImpl *request = requests; request < requests + 4; request++) {
            if (request->requestState == 0) {
                request->browser = this;
                return request;
            }
        }
        return 0;
    }
    class ServiceHubImpl *getHub() { return hub; }                  /* only inlined */
    int getPort() { return outerPort ? outerPort : port; }          /* only inlined */
    class ServiceHubImpl *hub;                                      /* 0x00C */
    class TheaterService *theater;                                  /* 0x010 */
    TransactorImpl *transactor;                                     /* 0x014 */
    class LanTheater *lan;                                          /* 0x018 */
    EngineListener *listener;                                       /* 0x01C */
    class Pinger *pinger;                                           /* 0x020 */
    class Demangler *demangler;                                     /* 0x024 */
    int   port;                                                     /* 0x028 */
    int   outerPort;                                                /* 0x02C as seen from outside, 0 = the same */
    int   mState;                                                   /* 0x030 1 = GameBrowserStateConnectingNetwork, 2 = GameBrowserStateConnectingProtocol, 3 ready, 4 = GameBrowserStateLoggingIn, 5 signed in */
    bool  internet;                                                 /* 0x034 */
    bool  systemLink;                                               /* 0x035 */
    bool  enterOwn;                                                 /* 0x036 */
    FeslList<RegionImpl> regions;                                   /* 0x038 */
    int   regionsReceived;                                          /* 0x044 */
    int   regionsQuestion;                                          /* 0x048 */
    FeslList<LobbyImpl> lobbies;                                    /* 0x04C */
    int   lobbiesReceived;                                          /* 0x058 */
    int   lobbiesQuestion;                                          /* 0x05C */
    EntryRequestImpl requests[4];                                   /* 0x060 */
    FeslArray<FeslString> gameKeys;                                 /* 0x310 */
    FeslArray<FeslString> detailKeys;                               /* 0x318 */
    FeslArray<FeslString> playerKeys;                               /* 0x320 */
    FeslArray<NetPair> gameValues;                                  /* 0x328 */
    FeslArray<NetPair> detailValues;                                /* 0x330 */
    FeslArray<NetPair> playerValues;                                /* 0x338 */
    HostedGameImpl *mHostedGame;                                    /* 0x340 */
    char  question[1024];                                           /* 0x344 */
    int   milliseconds;                                             /* 0x744 10,000 */
};
ASSERT_SIZE(GameBrowserImpl, 0x748);
ASSERT_OFFSET(GameBrowserImpl, mHostedGame, 0x340);
GameBrowserImpl *sub_3B4EF0(class ServiceHubImpl *hub);             /* a new one */
#endif
