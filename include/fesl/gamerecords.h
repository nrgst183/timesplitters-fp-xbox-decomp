#ifndef FESL_GAMERECORDS_H
#define FESL_GAMERECORDS_H
/* the messages of the theater server about games and lobbies, read: each constructor takes the values out of the message. The names of the classes are ours; in front of each field the
   name of the value. Bodies: gamebrowser.cpp (0x3B1C80 to 0x3B1F30) and theaterservice.cpp (0x3B8330 to 0x3B86B0) */
#include "../fesl.h"

/* which game a message is about */
struct GameIds {
    GameIds(FeslBuffer *message);                                   /* 0x3B8330 */
    int   lobby;                                                    /* 0x00 LID */
    int   game;                                                     /* 0x04 GID */
};

/* GDAT: a game */
struct GameRecord : public GameIds {
    GameRecord(FeslBuffer *message);                                /* 0x3B8360 */
    char *sub_3B8570();                                             /* the host's address of Xbox Live; 0 when there is none */
    bool  sub_3B8580(const char *name, char *out, unsigned int size);        /* a setting, B-NAME */
    FeslBuffer *message;                                            /* 0x008 */
    int   numPlayers;                                               /* 0x00C AP */
    int   numJoining;                                               /* 0x010 JP */
    int   numWaiting;                                               /* 0x014 QP */
    int   maxPlayers;                                               /* 0x018 MP */
    int   port;                                                     /* 0x01C P */
    int   numFavorites;                                             /* 0x020 NF */
    bool  favorite;                                                 /* 0x024 F */
    bool  password;                                                 /* 0x025 PW */
    char  name[128];                                                /* 0x026 N */
    char  hostName[128];                                            /* 0x0A6 HN */
    __int64 hostUser;                                               /* 0x128 HU */
    char  version[64];                                              /* 0x130 V */
    char  ip[32];                                                   /* 0x170 I */
    char  live[32];                                                 /* 0x190 I again when PL is XBOX, else empty */
    int   joinMode;                                                 /* 0x1B0 J: W = 1, C = 2, others 0 */
};
ASSERT_OFFSET(GameRecord, live, 0x190);
ASSERT_SIZE(GameRecord, 0x1B8);

/* GDET: more about a game */
struct GameDetailRecord : public GameIds {
    GameDetailRecord(FeslBuffer *message);                          /* 0x3B85F0 */
    bool  sub_3B8640(const char *name, char *out, unsigned int size);        /* a value, D-NAME */
    FeslBuffer *message;                                            /* 0x08 */
    char  ugid[37];                                                 /* 0x0C UGID */
};
ASSERT_SIZE(GameDetailRecord, 0x34);

/* PDAT: a player of a game */
struct PlayerRecord : public GameIds {
    PlayerRecord(FeslBuffer *message);                              /* 0x3B1DF0 */
    bool  sub_3B86B0(const char *name, char *out, unsigned int size);        /* a value, P-NAME */
    FeslBuffer *message;                                            /* 0x08 */
    int   id;                                                       /* 0x0C PID */
    char  name[128];                                                /* 0x10 NAME */
    __int64 user;                                                   /* 0x90 UID */
};
ASSERT_SIZE(PlayerRecord, 0x98);

/* RDAT: a region */
struct RegionRecord {
    RegionRecord(FeslBuffer *message);                              /* 0x3B1C80 */
    int   id;                                                       /* 0x00 RID */
    int   numGames;                                                 /* 0x04 NUM-GAMES */
    int   numPlayers;                                               /* 0x08 NUM-PLAYERS */
    char  name[128];                                                /* 0x0C NAME */
    char  locale[8];                                                /* 0x8C LOCALE */
};
ASSERT_SIZE(RegionRecord, 0x94);

/* LDAT: a lobby */
struct LobbyRecord {
    LobbyRecord(FeslBuffer *message);                               /* 0x3B1CF0 */
    int   id;                                                       /* 0x00 LID */
    int   passing;                                                  /* 0x04 PASSING */
    int   favoriteGames;                                            /* 0x08 FAVORITE-GAMES */
    int   favoritePlayers;                                          /* 0x0C FAVORITE-PLAYERS */
    int   maxGames;                                                 /* 0x10 MAX-GAMES */
    int   numGames;                                                 /* 0x14 NUM-GAMES */
    char  name[128];                                                /* 0x18 NAME */
    char  locale[8];                                                /* 0x98 LOCALE */
};
ASSERT_SIZE(LobbyRecord, 0xA0);

/* GLST: how many games follow */
struct GameListRecord {
    GameListRecord(FeslBuffer *message);                            /* 0x3B1D90 */
    int   numGames;                                                 /* 0x00 NUM-GAMES */
    int   lobby;                                                    /* 0x04 LID */
    int   lobbyMaxGames;                                            /* 0x08 LOBBY-MAX-GAMES */
    int   lobbyNumGames;                                            /* 0x0C LOBBY-NUM-GAMES */
};
ASSERT_SIZE(GameListRecord, 0x10);

/* EGRQ: somebody wants to come into our game */
struct EntrantRecord {
    EntrantRecord(FeslBuffer *message);                             /* 0x3B1F30 */
    int   id;                                                       /* 0x00 PID */
    int   unk04;
    __int64 user;                                                   /* 0x08 UID */
    int   port;                                                     /* 0x10 PORT */
    char  name[128];                                                /* 0x14 NAME */
    char  ip[32];                                                   /* 0x94 IP */
    char  ticket[128];                                              /* 0xB4 TICKET */
};
ASSERT_SIZE(EntrantRecord, 0x138);

/* CGAM: our game is open */
struct CreateRecord : public GameIds {
    CreateRecord(FeslBuffer *message);                              /* 0x3B1E50 */
    int   maxPlayers;                                               /* 0x08 MAX-PLAYERS */
    char  ugid[37];                                                 /* 0x0C UGID */
    char  secret[128];                                              /* 0x31 SECRET */
    int   lobbyId;                                                  /* 0xB4 LID, the same once more */
    int   gameId;                                                   /* 0xB8 GID */
};
ASSERT_SIZE(CreateRecord, 0xBC);

/* the answer to EGAM: we are not in, or have to wait */
struct RefusalRecord : public GameIds {
    RefusalRecord(FeslBuffer *message);                             /* 0x3B1ED0 */
    char  reason[256];                                              /* 0x008 REASON */
    int   queuePlace;                                               /* 0x108 QPOS */
    int   queueLength;                                              /* 0x10C QLEN */
};
ASSERT_SIZE(RefusalRecord, 0x110);

/* QLEN: how it stands with the queue */
struct QueueRecord : public GameIds {
    QueueRecord(FeslBuffer *message) : GameIds(message)
    {
        queuePlace = message->sub_3ABEB0("QPOS", 0);
        queueLength = message->sub_3ABEB0("QLEN", 0);
    }
    int   queuePlace;                                               /* 0x08 QPOS */
    int   queueLength;                                              /* 0x0C QLEN */
};
ASSERT_SIZE(QueueRecord, 0x10);

/* GREM: we are not in a game any more */
struct RemovalRecord : public GameIds {
    RemovalRecord(FeslBuffer *message) : GameIds(message)
    {
        kind = message->sub_3ABEB0("TYPE", 0);
        message->sub_3AC030("REASON", reason, sizeof(reason));
    }
    int   kind;                                                     /* 0x008 TYPE */
    char  reason[256];                                              /* 0x00C REASON */
};
ASSERT_SIZE(RemovalRecord, 0x10C);
#endif
