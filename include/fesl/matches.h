#ifndef FESL_MATCHES_H
#define FESL_MATCHES_H
/* FESL: rooms, matches and players as the game sees them; the classes behind them are the library's own.
   The names of the functions are guesses from the callers in the game; vXX is the place in the table */
#include "address.h"

class EngineId {                /* 4 bytes, returned by value */
public:
    EngineId() {}
    EngineId(int v) { value = v; }
    ~EngineId() {}
    int value;
};

/* a region of the server, table 0x4B62C4 */
class NetRegion {
public:
    virtual ~NetRegion() {}
    virtual char *name() = 0;                                   /* 0x04 */
    virtual char *locale() = 0;                                 /* 0x08 */
    virtual EngineId id() = 0;                                  /* 0x0C */
};

/* a player of a match in the list, table 0x4B6100 */
class NetMatchPlayer {
public:
    virtual ~NetMatchPlayer() {}
    virtual char *name() = 0;                                   /* 0x04 */
    virtual EngineId id() = 0;                                  /* 0x08 */
    virtual __int64 user() = 0;                                 /* 0x0C */
    virtual char *get(const char *name) = 0;                    /* 0x10 */
};

/* a place in the match we have opened ourselves, table 0x4B6114 */
class NetHostedPlayer {
public:
    virtual ~NetHostedPlayer() {}
    virtual char *name() = 0;                                   /* 0x04 */
    virtual EngineId id() = 0;                                  /* 0x08 */
    virtual __int64 user() = 0;                                 /* 0x0C */
    virtual int   index() = 0;                                  /* 0x10 */
    virtual char *get(const char *name) = 0;                    /* 0x14 */
    virtual int   set(const char *name, const char *value) = 0; /* 0x18 0, or -301 for a name that was not agreed on */
    virtual int   GetState() = 0;                               /* 0x1C the name stands in the original's asserts */
    virtual char *ticket() = 0;                                 /* 0x20 */
};

/* the match we have opened ourselves: its settings, name and value as text, and its players */
class NetSettingsList {
public:
    virtual ~NetSettingsList() {}
    virtual char *get(const char *name) = 0;                    /* 0x04 */
    virtual char *status(const char *name) = 0;                 /* 0x08 */
    virtual int   set(const char *name, const char *value) = 0; /* 0x0C as in NetHostedPlayer */
    virtual int   setStatus(const char *name, const char *value) = 0;   /* 0x10 for those who look at the match */
    virtual void  setClosed(int closed) = 0;                    /* 0x14 */
    virtual int   closed() = 0;                                 /* 0x18 */
    virtual char *ugid() = 0;                                   /* 0x1C */
    virtual char *secret() = 0;                                 /* 0x20 */
    virtual EngineId lobby() = 0;                               /* 0x24 */
    virtual EngineId id() = 0;                                  /* 0x28 */
    virtual int   numPlayers() = 0;                             /* 0x2C */
    virtual NetHostedPlayer *player(int i) = 0;                 /* 0x30 */
    virtual NetHostedPlayer *playerById(int id) = 0;            /* 0x34 */
};

struct NetPair { const char *name, *value; };

/* what came of joining a match */
class NetJoin {
public:
    virtual ~NetJoin() {}
    virtual EngineId matchId() = 0;                             /* 0x04 */
    virtual EngineId lobbyId() = 0;                             /* 0x08 */
    virtual int   state() = 0;                                  /* 0x0C 5 = we are in */
    virtual int   queueLength() = 0;                            /* 0x10 QLEN */
    virtual int   queuePlace() = 0;                             /* 0x14 QPOS */
    virtual EngineId playerId() = 0;                            /* 0x18 */
    virtual char *ticket() = 0;                                 /* 0x1C */
    virtual FeslAddress *address() = 0;                         /* 0x20 */
    virtual int   reason() = 0;                                 /* 0x24 why we were not let in */
    virtual char *ugid() = 0;                                   /* 0x28 */
    virtual struct FoundMatch *found() = 0;                     /* 0x2C */
};

/* a match in the list of a room; the letters are the names of the values in the server's message */
class NetMatch {
public:
    virtual ~NetMatch() {}
    virtual char *name() = 0;                                   /* 0x04 N */
    virtual EngineId id() = 0;                                  /* 0x08 GID */
    virtual char *ugid() = 0;                                   /* 0x0C */
    virtual char *hostName() = 0;                               /* 0x10 HN */
    virtual char *version() = 0;                                /* 0x14 V (guess) */
    virtual FeslAddress *address() = 0;                         /* 0x18 I and P */
    virtual int   maxPlayers() = 0;                             /* 0x1C MP */
    virtual int   numPlayers() = 0;                             /* 0x20 AP */
    virtual int   numJoining() = 0;                             /* 0x24 JP (guess) */
    virtual int   numWaiting() = 0;                             /* 0x28 QP (guess) */
    virtual bool  password() = 0;                               /* 0x2C PW */
    virtual bool  favorite() = 0;                               /* 0x30 F (guess) */
    virtual int   numFavorites() = 0;                           /* 0x34 NF (guess) */
    virtual __int64 hostUser() = 0;                             /* 0x38 HU */
    virtual int   ping() = 0;                                   /* 0x3C -1 = not known, -2 = asked, -3 = no answer */
    virtual void  askPing() = 0;                                /* 0x40 */
    virtual int   joinMode() = 0;                               /* 0x44 J: W = 1, C = 2, others 0 (guess) */
    virtual char *get(const char *name) = 0;                    /* 0x48 */
    virtual char *status(const char *name) = 0;                 /* 0x4C */
    virtual void  clearPlayers() = 0;                           /* 0x50 */
    virtual void  askPlayers() = 0;                             /* 0x54 */
    virtual int   numReceived() = 0;                            /* 0x58 players the list has */
    virtual NetMatchPlayer *player(int i) = 0;                       /* 0x5C */
    virtual NetMatchPlayer *memberById(int id) = 0;                  /* 0x60 */
    virtual void  sortPlayers(int count, struct PlayerOrder *order) = 0;    /* 0x64 */
    virtual void  sortPlayersBy(int (*order)(NetMatchPlayer *a, NetMatchPlayer *b)) = 0;    /* 0x68 */
};

/* a room of the server */
class NetLobby {
public:
    virtual ~NetLobby() {}
    virtual char *name() = 0;                                   /* 0x04 */
    virtual char *locale() = 0;                                 /* 0x08 */
    virtual bool  online() = 0;                                 /* 0x0C false for the one of System Link (number -2) */
    virtual EngineId id() = 0;                                  /* 0x10 */
    virtual int   passing() = 0;                                /* 0x14 the values of the server's message from here on: PASSING */
    virtual int   favoriteGames() = 0;                          /* 0x18 FAVORITE-GAMES */
    virtual int   favoritePlayers() = 0;                        /* 0x1C FAVORITE-PLAYERS */
    virtual int   maxGames() = 0;                               /* 0x20 MAX-GAMES */
    virtual int   numGames() = 0;                               /* 0x24 NUM-GAMES */
    virtual void  clear() = 0;                                  /* 0x28 */
    virtual void  search(bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, int numSettings, const char *favoritePlayers, const char *favoriteMatches, __int64 *players, int numPlayers,
        const char **matches, int numMatches, int max, int after) = 0;  /* 0x2C asks for the matches: NetEngine::askLobbies, at most so many, behind this one */
    virtual int   numMatches() = 0;                             /* 0x30 */
    virtual NetMatch *match(int i) = 0;                         /* 0x34 */
    virtual NetMatch *matchById(int id) = 0;                    /* 0x38 */
    virtual void  sortMatches(int count, struct GameOrder *order) = 0;      /* 0x3C */
    virtual void  sortMatchesBy(int (*order)(NetMatch *a, NetMatch *b)) = 0;    /* 0x40 */
};

/* who is told what happens to the matches: the engine keeps it at 0x1C and calls it through its table of 20 functions with the object in ecx (18 of the 20 places were found in the
   library). The parameters are read from the functions of the game, what the places mean is a guess from them. */
class EngineListener {
public:
    virtual void v00(int) = 0; virtual void v04(int) = 0; virtual void v08(int) = 0; virtual void v0C(int) = 0; virtual void v10(int) = 0;
    virtual void v14(int, int count) = 0;                       /* the end of a list of matches */
    virtual void v18(int, int) = 0;
    virtual void v1C(int, int count, int error) = 0;            /* a match for the list */
    virtual void v20(int, int) = 0;
    virtual void v24(int room, int id) = 0;                     /* the state of a match */
    virtual void v28(int room, int id, int who) = 0;            /* a member of a match in the list */
    virtual void v2C(NetJoin *match, int error) = 0;            /* what came of joining */
    virtual void v30(int, int, int) = 0;                        /* we have left */
    virtual void v34(int error) = 0;                            /* our match is open */
    virtual void v38(int) = 0;
    virtual void v3C(int id) = 0;                               /* somebody wants to come in */
    virtual void v40(int, int) = 0; virtual void v44(int) = 0; virtual void v48(int) = 0; virtual void v4C(int) = 0;
};

/* the matches of one of the two libraries, table 0x4B4F30 */
class NetEngine {
public:
    virtual ~NetEngine() {}
    virtual void setListener(EngineListener *who) = 0;          /* 0x04 */
    virtual void setPort(int port) = 0;                         /* 0x08 */
    virtual void setMatchNames(const char **names, int count) = 0;      /* 0x0C the names a value may have: NetMatch::get, NetSettingsList::set */
    virtual void setStatusNames(const char **names, int count) = 0;     /* 0x10 NetMatch::status, NetSettingsList::setStatus */
    virtual void setPlayerNames(const char **names, int count) = 0;     /* 0x14 NetMatchPlayer::get, NetHostedPlayer::set */
    virtual void start(bool internet, bool local, NetSocket *socket) = 0; /* 0x18 */
    virtual void login(char *name, char *password) = 0;         /* 0x1C (guess) */
    virtual bool online() = 0;                                  /* 0x20 connected with the server */
    virtual bool signedIn() = 0;                                /* 0x24 and known to it */
    virtual bool localOnline() = 0;                             /* 0x28 the same two of System Link */
    virtual bool localSignedIn() = 0;                           /* 0x2C */
    virtual void clearRegions() = 0;                            /* 0x30 */
    virtual void askRegions() = 0;                              /* 0x34 */
    virtual int  numRegions() = 0;                              /* 0x38 */
    virtual NetRegion *region(int i) = 0;                       /* 0x3C */
    virtual NetRegion *regionById(int id) = 0;                  /* 0x40 */
    virtual void clearLobbies() = 0;                            /* 0x44 */
    /* asks for the lobbies: only with favourites, not full, without a password, of at least minSize, with these settings, with these players or matches as favourites */
    virtual void askLobbies(bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, int numSettings, const char *favoritePlayers, const char *favoriteMatches, __int64 *players, int numPlayers,
        const char **matches, int numMatches) = 0;              /* 0x48 */
    virtual int  numLobbies() = 0;                              /* 0x4C */
    virtual NetLobby *lobby(int i) = 0;                         /* 0x50 */
    virtual NetLobby *lobbyById(int id) = 0;                    /* 0x54 */
    virtual void join(int lobby, int match) = 0;                /* 0x58 */
    virtual void leave(int lobby, int match) = 0;               /* 0x5C */
    virtual NetSettingsList *settings() = 0;                    /* 0x60 */
    virtual void create(EngineId region, int lobby, char *name, char *password, NetPair *settings, int numSettings, int maxPlayers, bool enter, struct BlobOwner *reserved, int numReserved,
        int timeout, const char *ugid, const char *secret) = 0; /* 0x64 */
    virtual void publish() = 0;                                 /* 0x68 */
    virtual void close() = 0;                                   /* 0x6C our match is over (RGAM) */
    virtual void answer(int player, bool letIn, int reason) = 0; /* 0x70 to somebody who wants to come in */
    virtual void arrived(int player, char *ticket) = 0;         /* 0x74 */
    virtual void left(EngineId player) = 0;                     /* 0x78 */
    virtual void reportHost(int lobby, int match, int kind, const char *text) = 0;      /* 0x7C the next with the player 0 (ABUS; the meaning of the parameters is a guess) */
    virtual void report(int lobby, int match, EngineId player, int kind, const char *text) = 0;      /* 0x80 */
    virtual void reserve(__int64 *players, int numPlayers, int action, int seconds) = 0;        /* 0x84 RESV */
    virtual void keep(int seconds) = 0;                         /* 0x88 KEEP */
    virtual void takeOver(const char *ugid, const char *secret) = 0;    /* 0x8C HGAM */
};
#endif
