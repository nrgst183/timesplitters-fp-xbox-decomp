#ifndef NET_H
#define NET_H
/* Clients, players, packets and settings of a network game. */
#include "types.h"
#include "profile.h"

#define MAX_CLIENTS 16

typedef struct OnlineId { int unk00[4]; unsigned int flags; int unk14; } OnlineId;     /* 24 bytes, copied whole; flags 0x10000, 0x80000 */
typedef struct Xuid { int lo, hi; } Xuid;       /* 8-byte id passed around by address */

/* one entry of the list of friends, filled by sub_38830; the size is a guess */
typedef struct FriendInfo {         /* 0x88 */
    int   unk00;
    char  name[56];                 /* 0x04 the length is a guess */
    int   flags;                    /* 0x3C 1 and 2, 4: we asked him, 8: invites us, 0x10: asks us, 0x20: can be joined (guesses). 0x40 another picture of a loudspeaker, 0x400 another text: h/onlineMenu.c */
    char  unk40[32];                /* 0x40 the name of the game he plays */
    OnlineId id;                    /* 0x60 */
    int   unk78[3];                 /* 0x78 title, then the address of his match */
    unsigned short unk84, unk86;    /* 0x84 ticks since the invitation, since he asked (guesses) */
} FriendInfo;

/* 416 bytes, 20 at g_friends (a/online.cpp) */
typedef struct Friend {
    unsigned char index;
    unsigned char unk001;           /* 0x001 sub_1A20A0 */
    char  name[33];                 /* 0x002 for sub_2FA00; the length is a guess */
    char  pad023[0x16];
    char  game[33];                 /* 0x039 text of the game he plays: a guess, sub_19F4A0 */
    char  map[5];                   /* 0x05A two hexadecimal numbers of a map; the length is a guess */
    char  pad05F[0xC4];
    char  text[92];                 /* 0x123 text of its line; the length is what fits */
    unsigned char flags;            /* 0x17F 1 = in use, 4 = seen */
    OnlineId id;                    /* 0x180 */
    int   unk198;
    int   time;                     /* 0x19C of the message */
} Friend;
ASSERT_SIZE(Friend, 416);
ASSERT_OFFSET(Friend, text, 0x123);
ASSERT_OFFSET(Friend, flags, 0x17F);

typedef struct LobbyMember {        /* 64 bytes */
    OnlineId id;
    int   kind;                     /* 0x18 */
    char  name[36];                 /* 0x1C */
} LobbyMember;
ASSERT_SIZE(LobbyMember, 64);

/* the lobby or clan shown in the online menus, 1080 bytes: the step in sub_19E120 and sub_1A23B0; the name is a guess */
typedef struct Lobby {
    Xuid  id;                       /* 0x00 */
    Xuid  leader;                   /* 0x08 compared with the player's own id in sub_1A2470 */
    int   unk10[4];
    char  tag[9];                   /* 0x20 */
    char  name[11];                 /* 0x29 */
    int   count;                    /* 0x34 */
    LobbyMember members[16];        /* 0x38 */
} Lobby;
ASSERT_OFFSET(Lobby, members, 0x38);

typedef struct NetPad {             /* 6 bytes, copied whole */
    unsigned short buttons;
    unsigned char sticks[4];        /* 0x80 is centred */
} NetPad;

/* one entry per player in the match, local or remote */
typedef struct NetPlayer {          /* 0x124 */
    PlayerSlot *player;             /* 0x000 its profile, sub_3561D0 */
    struct NetClient *client;       /* 0x004 machine the player is on */
    char  name[30];                 /* 0x008 */
    char  pad026[10];
    char  clan[9];                  /* 0x030 */
    char  pad039[3];
    int   index;                    /* 0x03C */
    int   guest;                    /* 0x040 guest number on a Live account */
    int   unk044;
    int   team;                     /* 0x048 copied to and from Chr.team; -1? shown in frontNetwork.c */
    int   flags;                    /* 0x04C bit 0: in use */
    int   settings[31];             /* 0x050 last settings sent, packet 15 */
    unsigned short controls[22];    /* 0x0CC last button masks sent (Player.controls), packet 41 */
    NetPad pad;                     /* 0x0F8 last pad state sent */
    char  pad0FE[2];
    int   padChanged;               /* 0x100 */
    union { unsigned char unk104, character; };     /* 0x104 that the player has chosen, and its variant; unk: old names in setupMenu.c and frontOnline.c */
    union { unsigned char unk105, variant; };
    char  pad106[2];
    int   unk108;                   /* 0x108 match clock of the last state received */
    int   padTime;                  /* 0x10C match clock when the pad was last sent */
    int   unk110;                   /* 0x110 sub_356620 */
    int   unk114;                   /* 0x114 match clock of the last time the host sent him back, -1 when a match is set up */
    float unk118;
    int   unk11C;                   /* 0x11C 1 when there are no teams, sub_2EDCE0 */
    int   unk120;
} NetPlayer;

/* one entry per machine in the session, indexed by client number */
typedef struct NetClient {          /* 0x30C */
    int   index;                    /* 0x000 */
    int   unk004;
    unsigned char sendSeq;          /* 0x008 starts at 1 */
    unsigned char unk009;
    NetPlayer *players[4];          /* 0x00C local players on that machine */
    int   state;                    /* 0x01C */
    int   numPlayers;               /* 0x020 */
    int   unk024, unk028, unk02C, unk030;
    unsigned char flags;            /* 0x034 bit 0: in use */
    unsigned char unk035;
    unsigned short unk036;
    unsigned short received[10][32];    /* 0x038 recently seen packet numbers, per channel */
    unsigned short newNumbers[32];  /* 0x2B8 reliable packets that arrived since the last answer */
    unsigned short numNew;          /* 0x2F8 */
    unsigned char unk2FA[2];
    int   unk2FC[2];
    unsigned short unk304;
    int   unk308;                   /* 0x308 -1 when unused */
} NetClient;

/* reliable packet waiting for its acknowledgement */
typedef struct NetPending {         /* 0x114 */
    int   client;                   /* 0x000 -1 when free */
    unsigned short number;          /* 0x004 */
    unsigned char data[255];        /* 0x006 */
    unsigned short size;            /* 0x106 */
    unsigned int age;               /* 0x108 frames since last sent */
    unsigned char retries;          /* 0x10C */
    unsigned int inUse:1;           /* 0x110 */
} NetPending;

/* advertised match settings; also a match found on the network (0x790960). sub_30B20 publishes levelNum, gameType and
   numPlayers from it, sub_30C20 fills the matches found from the same names; sub_2DD60 does it for system link. */
typedef struct NetSettings {        /* 0xCC */
    int   id;                       /* 0x00 for NetDriver.unk30 */
    int   privateSlots;             /* 0x04 */
    int   publicSlots;              /* 0x08 */
    int   filledSlots;              /* 0x0C */
    int   isFull;                   /* 0x10 */
    int   stage;                    /* 0x14 */
    int   rules;                    /* 0x18 game type */
    int   unk1C, unk20, unk24;
    int   flag0, flag1, flag2, flag3;   /* 0x28 */
    int   flag4, flag5;             /* 0x38 */
    int   flag10, flag12;           /* 0x40 */
    int   unk48;
    int   flag18, flag19;           /* 0x4C */
    int   numPlayers;               /* 0x54 */
    int   flag24;                   /* 0x58 */
    int   unk5C, unk60;
    int   unk64[12];
    char  pad94[2];
    char  name[30];                 /* 0x96 of the host */
    int   unkB4[6];
} NetSettings;
ASSERT_SIZE(NetSettings, 204);
ASSERT_OFFSET(NetSettings, numPlayers, 0x54);
ASSERT_OFFSET(NetSettings, name, 0x96);

#define MAX_PENDING 2048

/* 112 bytes; transport backend: system link or Live, chosen by netSetDriver */
typedef struct NetDriver {
    int   (*open)(void);        /* 0x00 */
    int   (*opened)(void);      /* 0x04 */
    int   (*unk08)(void);
    int   (*ready)(void);       /* 0x0C */
    int   (*close)(void);       /* 0x10 */
    int   (*closed)(void);      /* 0x14 */
    int   (*unk18)(void);
    int   (*unk1C)(void);
    int   (*receive)(int *client, void *data, int *size);   /* 0x20 the next packet, 0 = none */
    int   (*resend)(int client, void *data, int size, int); /* 0x24 */
    int   (*unk28)(void);
    int   (*unk2C)(NetSettings *found);     /* number of matches found */
    int   (*unk30)(int id);     /* join one */
    int   (*unk34)(void);
    int   (*unk38)(void);
    int   (*unk3C)(void);
    int   (*unk40)(void);
    int   (*unk44)(void);
    int   (*unk48)(void);
    int   (*addressSize)(void); /* 0x4C */
    void *(*getAddress)(int client);    /* 0x50 */
    int   (*unk54)(void);
    int   (*addClient)(int client, void *address);  /* 0x58 */
    int   (*unk5C)(void);
    int   (*unk60)(void);
    int   (*unk64)(void);
    int   (*unk68)(int client, void *data, int size);   /* sub_35E0A0; 0 for the first driver */
    int   unk6C;                /* 1 in the last driver only */
} NetDriver;

typedef struct NetCheck { unsigned char value:4, position:4; } NetCheck;

/* Packet types. Bodies start right after NetHeader. "entity" is netWriteEntity's form: byte 0 none;
   1, player; 2, int shared id; 3, item list index (255 unknown). "f24" is a float without its lowest byte.
   Layouts come from the matching senders and handlers in networkGame.c and network.c.
    1  byte new checksum value                      7  byte client, byte reason
   10  byte client: loaded                         11  (empty)
   15  byte player, 31 ints settings
   16/17  damage: byte flags, entity target, [4: entity attacker], f24 amount, char, char,
          [8: 3 f24 position], [0x10: 3 f24 direction], [0x20: entity weapon], [0x40: byte], f24, byte, byte, short
          (16 is announced by the host, 17 asked for by a client; so are 18/19, 20/21, 28/29 and 30/31)
   23  byte player, f24 amount, entity             24  byte player
   25  byte player, byte target player or 255, byte part, byte, f24 id, 3 f24 (the x value is sent three times)
   26  byte player or 255, byte part, f24 id       27  entity
   28/29  byte flags (1: ask), byte player, byte team, short, short, int random seed
   33  byte count, then sub_357160's record per player (sent 10 at a time)
   34  byte count, then byte index, byte state, byte player or 255
   35  byte player, short                          36  byte player, short
   37  byte players, byte stage, int clock, int limit (both 1/60 s), [stage 8: byte], per player: byte player, byte rank,
       int time, int lives; then byte teams, int score each
   38  (empty) asks for 37                         39  int bit per player
   40  entity                                      41  byte player, 22 shorts ammunition
   43  a machine joined                            46  NetFragment
   50  (empty) finished                            54  byte player, entity
   55  byte count, shorts                          57  client addresses
   58  local players and headset                   60  byte player, byte kind (2)
   62  (empty) everyone is ready                   63  byte kind, byte value, byte client, int frame
   64  byte player, int, int                       67  byte count, then byte id, byte kind, [1: short], [2: byte player]
   68  byte count, then per object: byte id, byte moving, 3 f24, 4 floats, 3 f24
   69  0x250 bytes: 16 x 36 byte player names, 16 bytes
   70  byte count, byte state per projectile */

/* every packet starts with this */
typedef struct NetHeader {
    unsigned char type;
    unsigned char check;            /* position << 4 | low bits of the checked byte */
    unsigned short number;          /* 0 for unreliable packets */
} NetHeader;

/* piece of a message that does not fit one packet */
typedef struct NetFragment {        /* 0xFF used */
    NetHeader header;
    int   message;                  /* 0x04 */
    int   type;                     /* 0x08 packet type of the whole message */
    unsigned short size;            /* 0x0C */
    unsigned char index;            /* 0x0E */
    unsigned char count;            /* 0x0F */
    unsigned char data[239];        /* 0x10 */
} NetFragment;

/* state sent to clients when they join */
typedef struct NetSession {         /* 0x140 */
    int   client;                   /* 0x000 the host's client number */
    int   rules[40];                /* 0x004 */
    IdSet bots;                     /* 0x0A4 sub_2D39E0, sub_2D3A30 */
    int   unk0E8;
    char  name[0x3C];               /* 0x0EC given to sub_3569D0, at most 50 */
    int   numPlayers;               /* 0x128 */
    char  pad12C[8];
    int   unk134;
    int   unk138;
    unsigned short talking;         /* 0x13C bit per client */
} NetSession;

extern NetSession dword_774040;     /* .client is the host */
extern NetClient  dword_774180[MAX_CLIENTS];
extern NetPlayer  unk_777240[16];
extern NetDriver *off_541CD4;           /* the one in use */
extern NetDriver off_541D50, off_541DC0, off_541E30;
extern int   dword_774024;      /* session type: 0 none, 1 Live */
extern NetClient *dword_774028; /* our own machine */
extern int   dword_76B140;      /* 1 host, 2 client */
extern int   dword_76B108;      /* network running */
extern int   dword_76B10C;      /* shutdown in progress */
extern int   dword_76B12C;      /* startup stage */
extern int   dword_76B1A4;      /* session state */
extern int   dword_76B1A8;
extern int   dword_76BBBC, dword_76BBC0, dword_76BBC4;     /* public, filled, private slots */
int netSendPacket(NetClient *client, int type, void *data, int size, int reliable, int checked);
int sub_326E0(int *error);
void sub_352650(char value);
void netSetDriver(NetDriver *driver);
int sub_352980(void);
int sub_356490(unsigned char *rules);
unsigned char sub_359210(void);
void sub_359EB0(int kind, char value);
void sub_35BEF0(NetClient *client, int reason);
int sub_35FD40(int player);
char *sub_35FD50(int player);
int sub_37350(void);
int sub_38830(int player, void *, void *, int);
struct NetAddr;
void sub_3A970(int, int, struct NetAddr *address);

OnlineId *sub_35E240(int player);
int sub_352990(NetSettings *found);
extern NetSettings dword_79E620;
extern NetSettings unk_790960[];                            /* matches found */
void sub_3563A0(NetClient *client);

struct Menu;
int sub_2FA00(int player, OnlineId *id, char *name);
void sub_32670(__int64 *);
void sub_34EA0(void);
void sub_34ED0(void);
int sub_35910(void);
void sub_36F30(int a1, int first, int last, int a4);
int sub_37310(void);
char *sub_373A0(int slot);
int sub_379B0();                                            /* uses no argument, but callers push one */
char *sub_379C0(int reason, int);
void sub_3A680(int player);
void sub_195770(OnlineId *id, char *name);
int sub_352640(void);
void sub_352660(int value);
int sub_352790(void);
int sub_352880(void);
int sub_3529F0(void);
char *sub_31EF0(int player);                                /* name of the player, the number is not read */
int netIsActive(void);                                      /* network game */
int sub_353660(void);
char *netPlayerName(int slot);
void sub_353990(NetClient *except, int type, void *data, int size, int reliable, int playingOnly);
int netSendMessage(NetClient *client, int type, void *data, int size, int reliable);
int netIsHost(void);                                        /* host */
int netIsClient(void);                                      /* client */
int sub_3565B0(void);
int sub_356800(int local);
int sub_3568C0(int slot);
void sub_3569D0(char *);
void sub_35DAF0(int slot, int reason);
OnlineId *sub_35E220(int client);
int sub_35E660(void);
int sub_35E670(void);
int sub_35E690(void);
void sub_35E900(void);
int onlineIsLive(void);
int sub_35E970(void);
void sub_35EAF0(void);
void sub_35EC20(int player, int stat, unsigned int value);
void sub_35ECC0(void);
char *sub_360090(void);
void sub_362690(struct Menu *menu, int player);
void sub_3629B0(void);

struct NetAddr *sub_358D0(void);
void sub_3513C0(Prop *prop, Ragdoll *r);
char *netPlayerLabel(int slot);
void sub_3615A0(int player, char *text, char *yes, char *no, void (*callback)(struct Menu *, int));

int sub_31FE0(void);
int sub_32010(void);
int sub_3560C0(NetPlayer *player);

int sub_35E2A0(Xuid *xuid);

int sub_356870(int);
extern char byte_4766D8[];
extern int dword_74FDF4;
extern float dword_74FE24;
extern int dword_750A00;
extern char dword_750A0C[33];
extern char byte_750A38[201];
extern int dword_750B0C;
extern Xuid dword_750B18;
extern int dword_756EF4;
extern int dword_756EF8;
extern int dword_76B0FC;
extern int dword_76B150;
extern Lobby dword_7973E0;
extern FriendInfo unk_74FE78[];                             /* the length is unknown */
Friend *sub_38FD0(int n);                                   /* the n-th in use */
int sub_39630(int, char *name);
void sub_3A770(int player, char *name);
extern OnlineId dword_74FA78;
extern int dword_750A04;
extern int dword_750A30;
extern int dword_75232C;
extern char byte_752344[];
extern char byte_752388[0x1518];
extern int dword_756EFC;
void sub_32EA0(__int64 *id, void *dst);                     /* fetch the replay or map with this number; dst may be 0 */
extern unsigned __int64 dword_4E8E98;                       /* number of a replay */
int sub_2FB00(int player);
void sub_30B20(NetSettings *);
void sub_349E0(NetSettings *);
int sub_387D0();
void sub_39440(int, OnlineId id, char *name);
int sub_356290(void);
extern int dword_756EC8;
extern NetSettings dword_7990C0;
int sub_356940(void);
int sub_358560(Prop *prop);
extern void *dword_79E6EC;
char *sub_35EA90(int stat);
#endif
