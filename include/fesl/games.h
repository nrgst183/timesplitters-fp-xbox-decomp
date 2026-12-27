#ifndef FESL_GAMES_H
#define FESL_GAMES_H
/* regions, lobbies, games and players: the insides of what the game sees as NetRegion, NetLobby, NetMatch, NetMatchPlayer, NetSettingsList and NetHostedPlayer (matches.h).
   Sizes and offsets are checked here; the names of the fields come from the values that fill them or are ours */
#include "util.h"
#include "matches.h"
#include "gamerecords.h"
class GameBrowserImpl;

/* puts pointers in order, quicksort */
template <class T, class Order> void feslSort(T **items, int low, int high, Order order)
{
    int i = low, j = high;
    T *middle = items[(low + high) / 2];

    do {
        while (i < high && order(items[i], middle) < 0)
            i++;
        while (j > low && order(items[j], middle) > 0)
            j--;
        if (i <= j) {
            if (i != j) {
                T *other = items[i];
                items[i] = items[j];
                items[j] = other;
            }
            i++;
            j--;
        }
    } while (i <= j);
    if (low < j)
        feslSort(items, low, j, order);
    if (high <= i)
        return;
    feslSort(items, i, high, order);
}

/* the same with an order of its own */
template <class T> class FeslList : public FeslArray<T> {
public:
    FeslList() { sorted = 0; }
    ~FeslList() { clear(); }
    T *operator[](int i) { return i >= count ? 0 : sorted[i]; }
    void clear()
    {
        if (sorted) {
            sub_3ABBE0()->release(sorted, 0);
            sorted = 0;
        }
        FeslArray<T>::clear();
    }
    void resize(int newCount)                                       /* 0x3BE600, 0x3BF630, 0x3B4430, 0x3B4480 */
    {
        FeslArray<T>::resize(newCount);
        sorted = (T **)sub_3ABBE0()->alloc(newCount * sizeof(T *), 0);
        for (int i = 0; i < newCount; i++)
            sorted[i] = &items[i];
    }
    T *find(int number)                                                 /* 0x3BF230 for GameImpl */
    {
        for (int i = 0; i < count; i++)
            if (sorted[i]->number.value == number)
                return sorted[i];
        return 0;
    }
    template <class Order> void sort(Order order)
    {
        if (count > 1)
            feslSort(sorted, 0, count - 1, order);
    }
    T **sorted;                                                     /* 0x08 */
};

/* one rule for putting a list in order */
struct PlayerOrder {
    int   what;                                                     /* 0x00 0 = the name, 5 = a value */
    bool  ascending;                                                /* 0x04 */
    const char *name;                                               /* 0x08 of the value */
    const char *getName() { return name; }                          /* this name is ours */
};
struct GameOrder {
    int   what;                                                     /* 0x00 0 = the name, 1 = favorite, 2 = places, 3 = players, 4 = ping, 5 = a setting, 6 = one of the details */
    bool  ascending;                                                /* 0x04 */
    const char *name;                                               /* 0x08 of the value */
};

/* a region of the server, table 0x4B62D4 */
class RegionImpl : public NetRegion {
public:
    RegionImpl();                                                   /* 0x3BFA40 */
    virtual ~RegionImpl();                                          /* 0x3BFA90 */
    virtual char *name() { return nameText.mBuffer; }               /* 0x3B32F0, folded */
    virtual char *locale();                                         /* 0x3BFA30 */
    virtual EngineId id() { return number; }                        /* 0x3BEF50, folded */
    void sub_3BF9F0(RegionRecord *record, GameBrowserImpl *games);
    GameBrowserImpl *browser;                                       /* 0x04 */
    EngineId number;                                                /* 0x08 RID */
    FeslString nameText;                                            /* 0x0C NAME */
    FeslString localeText;                                          /* 0x14 LOCALE */
};
ASSERT_SIZE(RegionImpl, 0x1C);

/* a player of a game in the list, table 0x4B614C */
class PlayerImpl : public NetMatchPlayer {
public:
    PlayerImpl();                                                   /* 0x3BEB10 */
    virtual ~PlayerImpl();                                          /* 0x3BECC0 */
    virtual char *name() { return nameText; }                       /* 0x3BE4D0, folded */
    virtual EngineId id() { return number; }                        /* 0x3BEF50, folded */
    virtual __int64 user();                                         /* 0x3BEA80 */
    virtual char *get(const char *name);                            /* 0x3BEA90 */
    void sub_3BEB60(PlayerRecord *record);                          /* counts the texts */
    void sub_3BED00(PlayerRecord *record, GameBrowserImpl *games);
    GameBrowserImpl *browser;                                       /* 0x04 */
    EngineId number;                                                /* 0x08 PID */
    __int64 userId;                                                 /* 0x10 UID */
    StringPool pool;                                                /* 0x18 */
    char *nameText;                                                 /* 0x24 NAME */
    char **values;                                                  /* 0x28 one for each name in playerKeys, 0 = not given */
};
ASSERT_SIZE(PlayerImpl, 0x30);

/* a place in our own game, table 0x4B6160 */
class HostedPlayerImpl : public NetHostedPlayer {
public:
    HostedPlayerImpl();                                             /* 0x3BEDF0 */
    virtual ~HostedPlayerImpl();                                    /* 0x3BEE90 */
    virtual char *name() { return nameText.mBuffer; }               /* 0x3BDA50, folded */
    virtual EngineId id() { return playerId; }                      /* 0x3BEF50, folded */
    virtual __int64 user();                                         /* 0x3BEB00 */
    virtual int   index() { return place; }                         /* 0x3B3300, folded */
    virtual char *get(const char *name);                            /* 0x3BEC20 */
    virtual int   set(const char *name, const char *value);         /* 0x3BEC60 */
    virtual int   GetState() { return playerState; }                   /* 0x3B32F0, folded */
    virtual char *ticket() { return ticketText.mBuffer; }           /* 0x3BDA80, folded */
    void sub_3BEAC0();                                              /* nobody any more */
    void sub_3BEAD0(int newState);
    void sub_3BEE30(EntrantRecord *record, GameBrowserImpl *games); /* somebody wants to have it */
    GameBrowserImpl *browser;                                       /* 0x04 */
    EngineId playerId;                                              /* 0x08 PID */
    int   playerState;                                              /* 0x0C 0 = free, 1 = HostedPlayerStateRequestingApproval, 2, 3 = HostedPlayerStatePendingActive, 4 = in the game */
    int   place;                                                    /* 0x10 */
    __int64 userId;                                                 /* 0x18 UID */
    FeslArray<FeslString> values;                                   /* 0x20 one for each name in playerKeys */
    FeslString nameText;                                            /* 0x28 NAME */
    FeslString ticketText;                                          /* 0x30 TICKET */
};
ASSERT_SIZE(HostedPlayerImpl, 0x38);

/* a game in the list of a lobby, table 0x4B6050 */
class GameImpl : public NetMatch {
public:
    GameImpl();                                                     /* 0x3BE650 */
    virtual ~GameImpl();                                            /* 0x3BE690 */
    virtual char *name();                                           /* 0x3BDA50 */
    virtual EngineId id() { return number; }                        /* 0x3BEF50, folded */
    virtual char *ugid();                                           /* 0x3BDA60 */
    virtual char *hostName();                                       /* 0x3BDA70 */
    virtual char *version();                                        /* 0x3BDA80 */
    virtual FeslAddress *address();                                 /* 0x3BDA90 */
    virtual int   maxPlayers();                                     /* 0x3BDAA0 */
    virtual int   numPlayers();                                     /* 0x3BDAB0 */
    virtual int   numJoining();                                     /* 0x3BDAC0 */
    virtual int   numWaiting();                                     /* 0x3BDAD0 */
    virtual bool  password();                                       /* 0x3BDAE0 */
    virtual bool  favorite();                                       /* 0x3BDAF0 */
    virtual int   numFavorites();                                   /* 0x3BDB00 */
    virtual __int64 hostUser();                                     /* 0x3BDB10 */
    virtual int   ping();                                           /* 0x3BDB20 */
    virtual void  askPing();                                        /* 0x3BDB30 */
    virtual int   joinMode();                                       /* 0x3BDB50 */
    virtual char *get(const char *name);                            /* 0x3BDB60 */
    virtual char *status(const char *name);                         /* 0x3BDBA0 */
    virtual void  clearPlayers();                                   /* 0x3BE400 */
    virtual void  askPlayers();                                     /* 0x3BDBE0 */
    virtual int   numReceived();                                    /* 0x3BDC00 */
    virtual NetMatchPlayer *player(int i);                          /* 0x3BE440 */
    virtual NetMatchPlayer *memberById(int id);                     /* 0x3BE0A0 */
    virtual void  sortPlayers(int count, PlayerOrder *order);       /* 0x3BE490 */
    virtual void  sortPlayersBy(int (*order)(NetMatchPlayer *a, NetMatchPlayer *b));    /* 0x3BE460 */
    static int comparePlayers(NetMatchPlayer *a, NetMatchPlayer *b);    /* 0x3BDC10 which of two comes first */
    static int playerOrderCount;                                    /* 0x772360 the rules for it, while a list is put in order */
    static PlayerOrder *playerOrderRules;                           /* 0x772364 */
    void sub_3BD9F0();                                              /* nothing is known of it */
    void sub_3BDF30(GameRecord *record);                            /* counts the texts */
    void sub_3BE000(GameDetailRecord *record);                      /* the same for the details */
    void sub_3BE2E0(GameDetailRecord *record);
    bool sub_3BE3B0(PlayerRecord *record, int question);            /* the next player; true when it was the last */
    void sub_3BE6F0(GameRecord *record, GameBrowserImpl *games, bool listed, int question);
    GameBrowserImpl *browser;                                       /* 0x04 */
    EngineId number;                                                /* 0x08 GID */
    EngineId lobbyId;                                               /* 0x0C LID */
    StringPool pool;                                                /* 0x10 */
    StringPool detailPool;                                          /* 0x1C */
    char *nameText;                                                 /* 0x28 N */
    char *hostNameText;                                             /* 0x2C HN */
    char *versionText;                                              /* 0x30 V */
    char **values;                                                  /* 0x34 one for each name in gameKeys, 0 = not given */
    char **details;                                                 /* 0x38 one for each name in detailKeys */
    FeslList<PlayerImpl> players;                                   /* 0x3C */
    int   playersReceived;                                          /* 0x48 */
    int   question;                                                 /* 0x4C the one whose answers fill the players */
    int   pingTime;                                                 /* 0x50 -1 unknown, -2 asked, -3 no answer */
    int   maxPlayerCount;                                           /* 0x54 MP */
    int   playerCount;                                              /* 0x58 AP */
    int   joiningCount;                                             /* 0x5C JP */
    int   waitingCount;                                             /* 0x60 QP */
    FeslAddressBase *host;                                          /* 0x64 I and P; lies in the pool */
    bool  hasPassword;                                              /* 0x68 PW */
    bool  isFavorite;                                               /* 0x69 F */
    int   favoriteCount;                                            /* 0x6C NF */
    char *ugidText;                                                 /* 0x70 UGID */
    __int64 hostUserId;                                             /* 0x78 HU */
    int   mode;                                                     /* 0x80 J */
};
ASSERT_SIZE(GameImpl, 0x88);
ASSERT_OFFSET(GameImpl, host, 0x64);

/* a lobby, table 0x4B61D0 */
class LobbyImpl : public NetLobby {
public:
    LobbyImpl();                                                    /* 0x3BF680 */
    virtual ~LobbyImpl();                                           /* 0x3BF6D0 */
    virtual char *name() { return nameText.mBuffer; }               /* 0x3B32F0, folded */
    virtual char *locale() { return localeText.mBuffer; }           /* 0x3BFA30, folded */
    virtual bool  online();                                         /* 0x3BEF40 */
    virtual EngineId id();                                          /* 0x3BEF50 */
    virtual int   passing() { return passingCount; }                /* 0x3BDA80, folded */
    virtual int   favoriteGames();                                  /* 0x3BEF60 */
    virtual int   favoritePlayers();                                /* 0x3BEF70 */
    virtual int   maxGames();                                       /* 0x3BEF80 */
    virtual int   numGames();                                       /* 0x3BEF90 */
    virtual void  clear();                                          /* 0x3BF560 */
    virtual void  search(bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, int numSettings, const char *favoritePlayers, const char *favoriteMatches, __int64 *players, int numPlayers,
        const char **matches, int numMatches, int max, int after);  /* 0x3BEFA0 */
    virtual int   numMatches() { return gamesReceived; }            /* 0x3BDA50, folded */
    virtual NetMatch *match(int i);                                 /* 0x3BF5A0 */
    virtual NetMatch *matchById(int id);                            /* 0x3BF450 */
    virtual void  sortMatches(int count, GameOrder *order);         /* 0x3BF5F0 */
    virtual void  sortMatchesBy(int (*order)(NetMatch *a, NetMatch *b));    /* 0x3BF5C0 */
    static int compareGames(NetMatch *a, NetMatch *b);              /* 0x3BF000 which of two comes first */
    static int gameOrderCount;                                      /* 0x772368 the rules for it, while a list is put in order */
    static GameOrder *gameOrderRules;                               /* 0x77236C */
    GameImpl *game(EngineId id) { return games.find(id.value); }     /* only inlined */
    void sub_3BEEE0(LobbyRecord *record, GameBrowserImpl *browser);
    void sub_3BF3A0(GameDetailRecord *record);
    bool sub_3BF3F0(PlayerRecord *record, int question);            /* true when it was the last of the game */
    bool sub_3BF4E0(GameRecord *record, bool listed, int question); /* the next game of the list, true when it was the last; or news of one we have */
    void sub_3BF730(GameListRecord *record, int question);          /* so many games follow */
    GameBrowserImpl *browser;                                       /* 0x04 */
    EngineId number;                                                /* 0x08 LID */
    FeslString nameText;                                            /* 0x0C NAME */
    FeslString localeText;                                          /* 0x14 LOCALE */
    FeslList<GameImpl> games;                                       /* 0x1C */
    int   gamesReceived;                                            /* 0x28 */
    int   question;                                                 /* 0x2C */
    int   passingCount;                                             /* 0x30 PASSING */
    int   favoriteGameCount;                                        /* 0x34 FAVORITE-GAMES */
    int   favoritePlayerCount;                                      /* 0x38 FAVORITE-PLAYERS */
    int   maxGameCount;                                             /* 0x3C MAX-GAMES */
    int   gameCount;                                                /* 0x40 NUM-GAMES */
};
ASSERT_SIZE(LobbyImpl, 0x44);

/* our own game, table 0x4B60C0 */
class HostedGameImpl : public NetSettingsList, public FeslHeap {
public:
    HostedGameImpl(CreateRecord *record, GameBrowserImpl *games);   /* 0x3BE940 */
    virtual ~HostedGameImpl();                                      /* 0x3BE9D0 */
    virtual char *get(const char *name);                            /* 0x3BE100 */
    virtual char *status(const char *name);                         /* 0x3BE140 */
    virtual int   set(const char *name, const char *value);         /* 0x3BE180 */
    virtual int   setStatus(const char *name, const char *value);   /* 0x3BE1E0 */
    virtual void  setClosed(int closed);                            /* 0x3BDD30 */
    virtual int   closed() { return notOpen; }                      /* 0x3BDA80, folded */
    virtual char *ugid();                                           /* 0x3BDD60 */
    virtual char *secret();                                         /* 0x3BDD90 */
    virtual EngineId lobby();                                       /* 0x3BDDA0 */
    virtual EngineId id() { return gameId; }                        /* 0x3BEF50, folded */
    virtual int   numPlayers();                                     /* 0x3BE4D0 */
    virtual NetHostedPlayer *player(int i);                         /* 0x3BE4E0 */
    virtual NetHostedPlayer *playerById(int id);                    /* 0x3BE500 */
    virtual void  setUgid(const char *text);                        /* 0x3BDD40 */
    virtual void  setSecret(const char *text);                      /* 0x3BDD70 */
    void sub_3BDDB0(HostedPlayerImpl *player);                      /* his place is free again */
    HostedPlayerImpl *sub_3BE550();                                 /* a free place; 0 when the game is full */
    void sub_3BE590(int *active, int *joining);                     /* how many are in the game, how many on their way */
    GameBrowserImpl *browser;                                       /* 0x04 */
    EngineId gameId;                                                /* 0x08 GID */
    EngineId lobbyId;                                               /* 0x0C LID */
    FeslArray<FeslString> values;                                   /* 0x10 one for each name in gameKeys */
    FeslArray<FeslString> details;                                  /* 0x18 one for each name in detailKeys */
    FeslList<HostedPlayerImpl> players;                             /* 0x20 MAX-PLAYERS of them */
    int   unk2C;
    int   notOpen;                                                  /* 0x30 */
    char  ugidText[37];                                             /* 0x34 UGID */
    char  secretText[128];                                          /* 0x59 SECRET */
};
ASSERT_SIZE(HostedGameImpl, 0xDC);
#endif
