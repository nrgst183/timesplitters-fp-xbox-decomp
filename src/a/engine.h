#ifndef A_ENGINE_H
#define A_ENGINE_H
/* Objects of the network library that the game calls through their tables; only the places of the functions are known,
   and what they do is a guess from the callers. */
#include "fesl.h"

class FeslAddress : public FeslAddressBase {    /* 16 bytes, table 0x4766C8 */
public:
    FeslAddress() { unk0C = 0; }
    unsigned long ip;           /* 0x04 in the byte order of the machine */
    int   port;                 /* 0x08 */
    int   unk0C;
};

/* who gets the packets of a socket */
class FeslListener {
public:
    virtual void v00();
    virtual bool wants(FeslAddress *from, char *data, int size);        /* 0x04 */
    virtual void take(FeslAddress *from, char *data, int size);         /* 0x08 */
};

class EngineId {                /* 4 bytes, returned by value */
public:
    EngineId() {}
    ~EngineId() {}
    int value;
};

/* who something belongs to: 1 = a player, 2 = a clan (guesses) */
struct BlobOwner { __int64 id; int kind; BlobOwner() { id = 0; kind = 0; } BlobOwner(__int64 user, int k) { id = user; kind = k; } };

/* a player in a match */
class NetMember {
public:
    virtual void v00();
    virtual char *name();                                       /* 0x04 */
    virtual EngineId v08();
    virtual __int64 user();                                     /* 0x0C */
    virtual char *get(const char *name);                        /* 0x10 */
    virtual void v14();
    virtual void set(const char *name, const char *value);      /* 0x18 */
};

/* settings of a match, name and value as text */
class NetSettingsList {
public:
    virtual void v00(); virtual void v04(); virtual void v08();
    virtual void set(const char *name, const char *value);      /* 0x0C */
    virtual void setStatus(const char *name, const char *value);        /* 0x10 for those who look at the match */
    virtual void v14(); virtual void v18(); virtual void v1C(); virtual void v20();
    virtual EngineId lobby();                                   /* 0x24 */
    virtual EngineId id();                                      /* 0x28 */
    virtual void v2C();
    virtual NetMember *player(int i);                           /* 0x30 */
    virtual NetMember *playerById(int id);                      /* 0x34 */
};

struct NetPair { const char *name, *value; };

/* one of our own to another machine; it goes out behind four bytes of 0xFF, all numbers with the high byte first */
struct NetMessage {                /* 20 bytes */
    int   kind, target;         /* "GRES", "HALB" for the answer to a player who joins */
    char *data;
    unsigned int size;
    FeslAddress *address;
    NetMessage(char *buffer = 0, unsigned int length = 0)
    {
        kind = 0;
        target = 0;
        data = buffer;
        size = length;
        memset(buffer, 0, length);
    }
};

/* what the host tells a machine that wants to join, 60 bytes */
struct JoinInfo { XNKID id; XNKEY key; XNADDR address; };

/* what came of joining a match */
class NetJoin {
public:
    virtual void  v00();
    virtual EngineId id();                                      /* 0x04 */
    virtual EngineId v08();
    virtual int   v0C();                                        /* 5 = we are in (guess) */
    virtual void  v10(); virtual void v14();
    virtual EngineId v18();
    virtual char *v1C();
    virtual FeslAddress *address();                             /* 0x20 */
    virtual int   v24();                                        /* why we were not let in (guess) */
    virtual void  v28();
    virtual struct FoundMatch *v2C();
};

/* a match in the list of a room */
class NetMatch {
public:
    virtual void  v00(); virtual void v04();
    virtual EngineId id();                                      /* 0x08 */
    virtual void  v0C(); virtual void v10(); virtual void v14();
    virtual FeslAddress *address();                             /* 0x18 */
    virtual void  v1C(); virtual void v20(); virtual void v24(); virtual void v28(); virtual void v2C(); virtual void v30();
    virtual void  v34(); virtual void v38(); virtual void v3C(); virtual void v40(); virtual void v44();
    virtual char *get(const char *name);                        /* 0x48 */
    virtual char *status(const char *name);                     /* 0x4C */
    virtual void askSettings();                                 /* 0x50 these two: a guess */
    virtual void askPlayers();                                  /* 0x54 */
    virtual void v58(); virtual void v5C();
    virtual NetMember *memberById(int id);                      /* 0x60 */
};

/* a room of the server */
class NetLobby {
public:
    virtual void  v00();
    virtual char *name();                                       /* 0x04 */
    virtual void  v08();
    virtual bool  v0C();                                        /* cannot be entered (guess) */
    virtual EngineId id();                                      /* 0x10 */
    virtual void  v14(); virtual void v18(); virtual void v1C();
    virtual void  v20(); virtual void v24();
    virtual void  clear();                                      /* 0x28 */
    virtual void  v2C(int, int, int, int, NetPair *settings, int numSettings, int, int, int, int, int, int, int, int);
    virtual int   numMatches();                                 /* 0x30 */
    virtual NetMatch *match(int i);                             /* 0x34 */
    virtual NetMatch *matchById(int id);                        /* 0x38 */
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

class NetEngine {
public:
    virtual void v00(); virtual void v04(EngineListener *who); virtual void v08(int port); virtual void v0C(int *, int);
    virtual void v10(int *, int); virtual void v14(int *, int); virtual void v18(int, int, NetSocket *);
    virtual void v1C(char *, char *);
    virtual bool v20(); virtual bool v24(); virtual void v28(); virtual void v2C();
    virtual void v30(); virtual void v34(); virtual void v38(); virtual void v3C();
    virtual void v40(); virtual void v44();
    virtual void v48(int, int, int, int, int, int, int, int, int, int, int, int);
    virtual int  numLobbies();                                  /* 0x4C */
    virtual NetLobby *lobby(int i);                             /* 0x50 */
    virtual NetLobby *lobbyById(int id);                        /* 0x54 */
    virtual void join(int lobby, int match);                    /* 0x58 */
    virtual void leave(int lobby, int match);                   /* 0x5C */
    virtual NetSettingsList *settings();                        /* 0x60 */
    virtual void create(EngineId owner, int lobby, char *name, char *password, int, int, int players, int, int, int, int, int, int);  /* 0x64 */
    virtual void publish();                                     /* 0x68 */
    virtual void v6C();
    virtual void v70(int id, int, int);
    virtual void v74(int id, char *text); virtual void v78(EngineId player);
};

/* messages for the developers; one object, given by sub_3AA340 */
class FeslLog {
public:
    virtual void listen(int, void (*callback)(int)); virtual void v04();
    virtual void print(int level, const char *format, ...);    /* 0x08 */
    virtual void failed(const char *test, const char *file, int line);     /* 0x0C */
};
extern "C" FeslLog *sub_3AA340(void);

class FeslClock {
public:
    virtual void v00(); virtual void wait(int milliseconds);   /* 0x04 */
};
extern "C" FeslClock *sub_3ABD20(void);
#endif
