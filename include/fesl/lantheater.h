#ifndef FESL_LANTHEATER_H
#define FESL_LANTHEATER_H
/* System Link: stands in the place of the connection to the theater server and answers as the server would */
#include "transactor.h"
#include "gamebrowser.h"

/* an answer has the number of its question, if there is one */
inline void copyNumber(FeslBuffer *question, FeslBuffer *answer)
{
    int number = question->sub_3ABEB0("TID", -1);

    if (number != -1)
        answer->sub_3ABE80("TID", number);
}

/* lantheateremulator.cpp: a game on the cable. The address is a member and no base: the original deletes the object by a direct call */
class LanGame : public FeslHeap {
public:
    LanGame(int number) { id = number; mGdatBuffer = 0; }
    ~LanGame();                                                     /* 0x3C42D0 */
    void sub_3C4770(FeslBuffer *answer);                            /* what the host says of it */
    void sub_3C6150(FeslBuffer *message);                           /* a message is for its host */
    FeslAddress address;                                            /* 0x00 of the host */
    int   id;                                                       /* 0x10 GID */
    char *mGdatBuffer;                                              /* 0x14 the text of the host's GDAT */
    unsigned int gdatSize;                                          /* 0x18 */
    unsigned int seen;                                              /* 0x1C when it came */
    XNKID key;                                                      /* 0x20 */
};
ASSERT_SIZE(LanGame, 0x28);

/* a player in our own game */
class LanPlayer : public FeslHeap {
public:
    LanPlayer();                                                    /* 0x3C4320 */
    FeslAddress address;                                            /* 0x00 */
    int   id;                                                       /* 0x10 PID */
    int   game;                                                     /* 0x14 GID */
    char  ip[32];                                                   /* 0x18 his address as he gave it */
    int   timeout;                                                  /* 0x38 until when he has to be in the game; -1 when he is */
};
ASSERT_SIZE(LanPlayer, 0x3C);

/* our own game, as its players see it */
class HostedLanGame : public FeslHeap {
public:
    HostedLanGame(int max);                                         /* 0x3C4350 */
    ~HostedLanGame();                                               /* 0x3C4F50 */
    LanPlayer *playerById(int number)                               /* only inlined */
    {
        for (int i = 0; i < maxPlayers; i++) {
            LanPlayer *player = players[i];
            if (player && player->id == number)
                return player;
        }
        return 0;
    }
    LanPlayer *sub_3C4730(FeslAddress *from);                       /* the player with this address */
    bool sub_3C4EF0(int number);                                    /* takes a player out; false when there is none */
    int newPlayer() { return nextPlayer++; }                        /* only inlined */
    int   nextPlayer;                                               /* 0x00 */
    int   maxPlayers;                                               /* 0x04 */
    LanPlayer **players;                                            /* 0x08 */
    char  name[128];                                                /* 0x0C */
    char  ugid[37];                                                 /* 0x8C */
};
ASSERT_SIZE(HostedLanGame, 0xB4);

/* the small server: answers our own side and speaks to the other consoles; the places it has are those of a receiver of packets and a destructor behind them. Table 0x4B69B8 */
class LanTheaterEmulator : public PacketReceiver, public FeslHeap {
public:
    LanTheaterEmulator(class LanTheater *owner, GameBrowserImpl *games);    /* 0x3C47F0 */
    virtual void connected();
    virtual void broken();
    virtual void failed(int error);
    virtual void receive(FeslPacket *packet);                       /* 0x3C5FF0 */
    virtual ~LanTheaterEmulator();                                  /* 0x3C61A0 */
    void sub_3C44C0();                                              /* everything to 0 */
    void sub_3C4530();                                              /* forgets the games, but not our own */
    void sub_3C4570(const char *name);                              /* our name */
    void sub_3C4590(int question, const char *name, int port, int maxPlayers, const char *ugid);    /* opens our game */
    LanGame *sub_3C4830(FeslBuffer *message);                       /* the game a message names */
    LanGame *sub_3C4870(XNKID *key);
    LanGame *sub_3C48D0(FeslAddress *host);                         /* a new one, or the one of this host; 0 when there is no room */
    void sub_3C4970(int question, int player);                      /* he has come in */
    void sub_3C4A40(FeslBuffer *answer, int game, const char *address);     /* GDAT */
    void sub_3C4BB0(FeslBuffer *answer, int game);                  /* GDET */
    void sub_3C4C80(FeslBuffer *answer, int game, NetHostedPlayer *player);  /* PDAT */
    void sub_3C4D80(unsigned int now);                              /* the list of the games for our own side */
    void sub_3C4FB0(int question);                                  /* closes our game */
    bool sub_3C51B0();                                              /* asks every console whose call was heard; false when there was none */
    void sub_3C5540(FeslBuffer *question);                          /* we leave a game */
    void sub_3C55B0(int question, bool allowed, int player, int reason);    /* our answer to one who wants to come in */
    void sub_3C5770(int question, int player);                      /* he has left */
    void sub_3C57B0(FeslBuffer *question);                          /* another console: EGAM */
    void sub_3C5A80(FeslBuffer *question);                          /* ECNL */
    void sub_3C5BF0(FeslBuffer *question);                          /* GLST */
    void sub_3C5D30(FeslBuffer *question);                          /* GDAT */
    void sub_3C62D0(FeslBuffer *question);                          /* our own side: GLST */
    void sub_3C6340(FeslBuffer *question);                          /* GDAT */
    void sub_3C6410(FeslBuffer *question);                          /* EGAM */
    int  sub_3C64E0(unsigned int now);                              /* at every idle */
    class LanTheater *theater;                                      /* 0x004 */
    GameBrowserImpl *browser;                                       /* 0x008 */
    struct FeslAdvertiser *advert;                                  /* 0x00C */
    class SharedConn *shared;                                       /* 0x010 */
    int   lastGame;                                                 /* 0x014 */
    LanGame *mLanGames[16];                                         /* 0x018 */
    HostedLanGame *mHostedLanGame;                                  /* 0x058 */
    unsigned int listAt;                                            /* 0x05C */
    unsigned int searchAt;                                          /* 0x060 */
    int   listQuestion;                                             /* 0x064 */
    char  favorites[256];                                           /* 0x068 */
    bool  found;                                                    /* 0x168 */
    int   createQuestion;                                           /* 0x16C */
    int   enterQuestion;                                            /* 0x170 */
    char  userName[32];                                             /* 0x174 */
};
ASSERT_SIZE(LanTheaterEmulator, 0x194);

/* tables 0x4B6394, 0x4B6384 at 4 */
class LanTheater : public PacketConn, public PacketReceiver, public FeslHeap {
public:
    LanTheater(bool server, GameBrowserImpl *games);                /* 0x3C00B0 */
    virtual ~LanTheater();                                          /* 0x3C0120 */
    virtual void setReceiver(PacketReceiver *who);                  /* 0x3C4720, folded: does nothing */
    virtual int  idle(unsigned int now);                            /* 0x3BFEB0 */
    virtual int  send(FeslPacket *packet);                          /* 0x3C0540 */
    virtual void connected();                                       /* 0x3BFEC0 */
    virtual void broken();                                          /* 0x3BFED0 */
    virtual void failed(int error);                                 /* 0x3B77E0, folded */
    virtual void receive(FeslPacket *packet);                       /* 0x3BFEE0 */
    void sub_3B7C40(FeslBuffer *message);                           /* to our own side, as if it had come from the server */
    void sub_3BFE70(TransactorImpl *questions);                     /* takes the place of its connection */
    void sub_3BFEF0(FeslBuffer *question);                          /* CGAM */
    void sub_3BFFA0(FeslBuffer *question);                          /* RGAM */
    void sub_3BFFC0(FeslBuffer *question);                          /* EGRS */
    void sub_3C0030(FeslBuffer *question);                          /* PENT */
    void sub_3C0070(FeslBuffer *question);                          /* PLVT */
    void sub_3C0180(int question);                                  /* the only lobby there is */
    void sub_3C0210(FeslBuffer *question);                          /* CONN */
    void sub_3C02B0(FeslBuffer *question);                          /* USER */
    void sub_3C0370(FeslBuffer *question);                          /* RLST */
    void sub_3C0400(FeslBuffer *question);                          /* LLST */
    void sub_3C04A0(int kind, FeslBuffer *question);                /* what needs no more than an answer */
    void sub_3C0890(int kind, int question, int flags);             /* an answer without values, flags: the error in four letters or 0 */
    void sub_3C0900(int question, int game, int maxPlayers, const char *ugid);      /* our game is open */
    bool  alsoServer;                                               /* 0x08 there is a real server as well */
    bool  attached;                                                 /* 0x09 */
    GameBrowserImpl *browser;                                       /* 0x0C */
    TransactorImpl *transactor;                                     /* 0x10 */
    PacketConn *server;                                             /* 0x14 the connection whose place it takes */
    LanTheaterEmulator *emulator;                                   /* 0x18 */
};
ASSERT_SIZE(LanTheater, 0x1C);
#endif
