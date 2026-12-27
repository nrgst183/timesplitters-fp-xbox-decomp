#ifndef FESL_H
#define FESL_H
/* What the online code sees of the FESL library, and the class of the game that derives from it. */

enum { AddressIp, AddressXuid };    /* AddressXuid and GetType stand in the text of an assert (0x4B5F74), AddressIp is ours */

/* the base of an address; the destructors the compiler makes for FeslAddress and FeslBuffer only jump to its own, and the linker folded them at 0x30680 (config/aliases.csv has the proof) */
class FeslAddressBase {         /* of the library, table 0x4B3170 */
public:
    FeslAddressBase();          /* 0x3A9D20 */
    virtual ~FeslAddressBase(); /* 0x3A9D40 */
    void sub_3A9DE0(char *out, unsigned int size);  /* as text */
    int GetType() { return type; }
    unsigned long GetIp() { return ip; }        /* this function and the next are a guess that fits 0x3B06F0, their names are ours, after GetType */
    int GetPort() { return port; }
    unsigned long ip;           /* 0x04 in the byte order of the machine */
    int  port;                  /* 0x08 */
    int  type;                  /* 0x0C AddressIp = ip and port, AddressXuid = an address of Xbox Live */
};
typedef char FeslAddressBase_size[sizeof(FeslAddressBase) == 16 ? 1 : -1];

class FeslAddress : public FeslAddressBase {    /* 16 bytes, table 0x4766C8 */
public:
    FeslAddress() { type = 0; }
    void sub_3A9D50(const char *text, int newPort);     /* from "1.2.3.4" */
};

/* a message, a question or the answer to one: whom it is for or from, and named values as text */
class FeslBuffer {              /* 0x34 bytes; the address is a member: the object has no table but that of FeslAddress */
public:
    FeslBuffer();
    FeslBuffer(char *buffer, int size);
    void sub_3AC070();          /* empties it (guess) */
    void sub_3ABE80(const char *tag, int value);            /* adds a number */
    void sub_3ABFC0(const char *tag, const char *value);    /* adds a text */
    bool sub_3ABE60();                                      /* carries an error */
    int  sub_3BE4D0();                                      /* the error */
    int     sub_3ABEB0(char *tag, int other);               /* the value of a name, OTHER when there is none */
    __int64 sub_3ABEE0(char *tag, __int64 other);
    bool    sub_3ABF70(char *tag, bool other);
    bool    sub_3AC030(char *tag, char *out, int size);     /* a text; false when there is none */
    void sub_3ABE70(int newError);
    void sub_3ABF30(const char *tag, bool value);           /* adds 0 or 1 */
    void sub_3ABFF0(const char *tag, const void *data, int length);     /* adds bytes */
    void sub_3AC400(const char *tag, __int64 value);
    void sub_3AC460(const char *tag, const char *value, int length);    /* adds a text of any length */
    FeslAddress address;        /* 0x00 */
    char *text;                 /* 0x10 all values */
    unsigned int size;          /* 0x14 of the room for them */
    void *pieces;               /* 0x18 (guess) */
    int   kind;                 /* 0x1C four letters: 'LDAT', 'GDAT' .. */
    unsigned int flags;         /* 0x20 */
    int   error;                /* 0x24 */
    int   question;             /* 0x28 its number */
    int   state;                /* 0x2C in which state of the connection it may go */
    bool  plain;                /* 0x30 (guess) */
};
typedef char FeslBuffer_size[sizeof(FeslBuffer) == 52 ? 1 : -1];
typedef FeslBuffer OnlineMessage, OnlineResult;     /* the game's names for one that has come */

typedef void (*OnlineCallback)(OnlineResult *r, int arg);

/* sends what has been put into a buffer; table 0x4B47BC, the library's own class behind it is TransactorImpl (fesl/transactor.h) */
class FeslSender {
public:
    virtual ~FeslSender();                                                          /* 0x3B64F0 */
    virtual void block(FeslBuffer *question, FeslBuffer *answer, int milliseconds) = 0;    /* 0x04 waits for the answer (3B7140) */
    virtual void send(FeslBuffer *question, OnlineCallback callback, int arg, int milliseconds) = 0;     /* 0x08 */
    virtual int  reply(FeslBuffer *answer) = 0;                                     /* 0x0C an answer to a question of the server (3B7350) */
    virtual void listen(const class ServiceTag *tag, OnlineCallback callback, int arg) = 0;    /* 0x10 for what the server says without being asked */
    virtual void giveUp(int question) = 0;                                          /* 0x14 */
};

/* who is told when the state of a connection changes. The library calls the first place of the table with the object in ecx, for each of up to eight listeners (0x3C1150).
   That the game has a class for each is also said by names of the PS2 version (docs/REFERENCES.md, a hint only); the names here are ours. */
class FeslStateListener {
public:
    virtual void v00(int state, int arg, int *status) = 0;      /* arg: what was given with the listener; status: the error, 0 = none */
};

class AccountListener : public FeslStateListener {      /* 0x4C02CC, table 0x477664 */
public:
    virtual void v00(int state, int, int *status);              /* 0x37600 */
};

/* the services of the server; each writes a question into a buffer and its sender sends it. Behind the place in the table stands the name the question has for the server;
   the names of the classes and functions are ours. Table 0x4B3978 */
class FeslService {
public:
    virtual ~FeslService();                                         /* 0x3AE440 */
    virtual FeslSender *sender() = 0;                               /* 0x04 */
    virtual const ServiceTag *tag(FeslBuffer *message) = 0;         /* 0x08 which kind of message it is; 0 when the service does not know it */
    void sub_3AE450(FeslStateListener *who, int arg);               /* who wants to know the state of its connection */
};

/* accounts and the people behind them; table 0x4B42A0 */
class FeslAccounts : public FeslService {
public:
    virtual ~FeslAccounts() {}                                              /* 0x3AF300 */
    virtual void loginByName(FeslBuffer *question, const char *name, const char *password, bool wantsEncrypted, const char *encrypted) = 0;/* 0x0C Login */
    virtual void addAccount(FeslBuffer *question, const char *name, const char *password, const char *email, int day, int month, int year, const char *country, const char *parentsEmail, bool mail, bool othersMail) = 0;/* 0x10 AddAccount */
    virtual void addSubAccount(FeslBuffer *question, const char *name) = 0; /* 0x14 AddSubAccount */
    virtual void disableSubAccount(FeslBuffer *question, const char *name) = 0;/* 0x18 DisableSubAccount */
    virtual void sendAccountName(FeslBuffer *question, const char *email) = 0;/* 0x1C SendAccountName */
    virtual void sendPassword(FeslBuffer *question, const char *name) = 0;  /* 0x20 SendPassword */
    virtual void countries(FeslBuffer *question) = 0;                       /* 0x24 GetCountryList */
    virtual void terms(FeslBuffer *question) = 0;                           /* 0x28 GetTos: the text of the terms of use */
    virtual void suggestNames(FeslBuffer *question, const char *name, const char **keywords, int numKeywords, int max) = 0;/* 0x2C SuggestScreenNames */
    virtual void suggestSubNames(FeslBuffer *question, const char *name, const char **keywords, int numKeywords, int max) = 0;/* 0x30 SuggestSubScreenNames */
    virtual void registerGame(FeslBuffer *question, const char *code, const char *game, const char *platform, const char *name, const char *password, const char *encrypted) = 0;/* 0x34 RegisterGame */
    virtual void changePassword(FeslBuffer *question, const char *password, const char *newPassword) = 0;/* 0x38 UpdatePassword */
    virtual void loginSubAccount(FeslBuffer *question, const char *name) = 0;/* 0x3C LoginSubAccount */
    virtual void account(FeslBuffer *question) = 0;                         /* 0x40 GetAccount */
    virtual void subAccounts(FeslBuffer *question) = 0;                     /* 0x44 GetSubAccounts */
    virtual void updateAccount(FeslBuffer *question, const char *email, const char *parentsEmail, const char *country, bool mail, bool othersMail) = 0;/* 0x48 UpdateAccount */
    virtual void gameSpyPreAuth(FeslBuffer *question) = 0;                  /* 0x4C GameSpyPreAuth */
    virtual void login(FeslBuffer *question) = 0;                           /* 0x50 XBLLogin */
    virtual void add(FeslBuffer *question, bool mail, bool othersMail) = 0; /* 0x54 XBLAddAccount */
};

/* maps and replays; table 0x4B3984 */
class FeslBlobs : public FeslService {
public:
    virtual ~FeslBlobs() {}                                                 /* 0x3ACB70 */
    virtual void add(FeslBuffer *question, struct BlobOwner *owner, int kind, void *data, int size, class BlobInfo *info) = 0;/* 0x0C AddBlob */
    virtual void remove(FeslBuffer *question, __int64 id) = 0;              /* 0x10 RemoveBlob */
    virtual void change(FeslBuffer *question, __int64 id, bool resetDownloads, const char **removed, int numRemoved, BlobInfo *info) = 0;/* 0x14 UpdateBlobInfo */
    virtual void replace(FeslBuffer *question, __int64 id, void *data, int size, const char *version) = 0;/* 0x18 UpdateBlobContent */
    virtual void rate(FeslBuffer *question, __int64 id, int rating) = 0;    /* 0x1C UpdateBlobRating */
    virtual void info(FeslBuffer *question, __int64 id) = 0;                /* 0x20 GetBlobInfo */
    virtual void fetch(FeslBuffer *question, __int64 id) = 0;               /* 0x24 GetBlobContent */
    virtual void search(FeslBuffer *question, int ratingMin, int ratingMax, int downloadsMin, int downloadsMax, int max, int perChunk, class BlobQuery *query) = 0;/* 0x28 ListBlobInfo */
    virtual void topRatings(FeslBuffer *question, int ratingMin, int ratingMax, int count, int period, int periodsPast, int perChunk, BlobQuery *query) = 0;/* 0x2C */
    virtual void topDownloads(FeslBuffer *question, int downloadsMin, int downloadsMax, int count, int period, int periodsPast, int perChunk, BlobQuery *query) = 0;/* 0x30 */
};

/* statistics and rankings; table 0x4B3ED4 */
class FeslStats : public FeslService {
public:
    virtual ~FeslStats() {}                                                 /* 0x3ADC30 */
    virtual void sessionId(FeslBuffer *question, int numReporters) = 0;     /* 0x0C GetSessionId */
    virtual void startReport(FeslBuffer *question, const char *session) = 0;/* 0x10 StartReport */
    virtual void endReport(FeslBuffer *question, const char *session) = 0;  /* 0x14 EndReport */
    virtual void addGameInfo(FeslBuffer *question, const char *session, const char *name, const char *value) = 0;/* 0x18 AddGameInfo */
    virtual void put(FeslBuffer *question, const char *session, struct StatUpload *uploads, int count) = 0;/* 0x1C UpdateStats */
    virtual void get(FeslBuffer *question, struct BlobOwner *owner, const char **names, int count, int period, int periodsPast) = 0;/* 0x20 GetStats */
    virtual void ask(FeslBuffer *question, BlobOwner *owner, const char **names, int count, int period, int periodsPast) = 0;/* 0x24 GetRankedStats */
    virtual void top(FeslBuffer *question, const char *by, int kind, int first, int last, int period, int periodsPast) = 0;/* 0x28 GetTopN */
    virtual void rank(FeslBuffer *question, const char *by, int kind, int first, int last, int period, int periodsPast, const char **names, int count) = 0;/* 0x2C GetTopNAndStats */
    virtual void dates(FeslBuffer *question, const char *by, int period) = 0;/* 0x30 GetDateRange */
};

/* friends, what we do and messages to others; "msgr". Behind the place in the table stands the name of the question; what list 1 (B) and 2 (I) are is a guess: buddies and ignored. Table 0x4B4168 */
class FeslFriends : public FeslService {
public:
    virtual ~FeslFriends() {}
    virtual void loginName(FeslBuffer *question, const char *user, const char *password, const char *product, const char *version, const char *game, const char *resource) = 0;     /* 0x0C AUTH */
    virtual void login(FeslBuffer *question, const char *session, const char *product, const char *version, const char *game, const char *resource) = 0;    /* 0x10 AUTH */
    virtual void leave(FeslBuffer *question) = 0;               /* 0x14 DISC */
    virtual void find(FeslBuffer *question, const char *name, const char *domain, const char *resource, bool distinct, int max) = 0;    /* 0x18 USCH */
    virtual void addPresence(FeslBuffer *question, const char *name) = 0;       /* 0x1C PADD */
    virtual void removePresence(FeslBuffer *question, const char *name) = 0;    /* 0x20 PDEL */
    virtual void show(FeslBuffer *question, const char *resource, int state, const char *text, const char *product, int flags, const char *session, const char *game, int titleId, const char *extra) = 0;    /* 0x24 PSET */
    virtual void add(FeslBuffer *question, int list, const char *name, const char *group, const char *source, bool presence, int attribute) = 0;    /* 0x28 RADD */
    virtual void ask(FeslBuffer *question, const char *name, const char *group, const char *source, bool presence) = 0;     /* 0x2C RADM */
    virtual void answer(FeslBuffer *question, const char *name, int answer, bool presence) = 0;     /* 0x30 RRSP 0 yes, 1 no, 2 block */
    virtual void change(FeslBuffer *question, const char *name, const char *group, const char *source) = 0;     /* 0x34 MLST */
    virtual void tickle(FeslBuffer *question, const char *name) = 0;            /* 0x38 TCKL */
    virtual void take(FeslBuffer *question, int list, const char *name, const char *group, const char *source, bool presence) = 0;      /* 0x3C RDEL out of a list */
    virtual void remove(FeslBuffer *question, const char *name, const char *group, const char *source) = 0;     /* 0x40 RDEM */
    virtual void list(FeslBuffer *question, int list, const char *group, const char *source, bool presence, bool pending) = 0;  /* 0x44 RGET */
    virtual void invite(FeslBuffer *question, const char *to, const char *session, int title, const char *text) = 0;    /* 0x48 GINV */
    virtual void answerInvite(FeslBuffer *question, const char *to, int answer) = 0;    /* 0x4C GRSP */
    virtual void cancelInvite(FeslBuffer *question, const char *to, const char *session) = 0;       /* 0x50 GRVK */
    virtual void send(FeslBuffer *question, int kind, const char *to, const char *subject, const char *body, int seconds) = 0;     /* 0x54 SEND */
    virtual void message(FeslBuffer *question, int kind, const char *to, const char *subject, const char *body, int seconds) = 0;  /* 0x58 BRDC */
    virtual void setMail(FeslBuffer *question, const char *address, bool on) = 0;       /* 0x5C EPST */
    virtual void getMail(FeslBuffer *question) = 0;             /* 0x60 EPGT */
    virtual void pong(FeslBuffer *question, char *text, int size) = 0;          /* 0x64 PING */
    virtual void v68(const char *name) = 0;                     /* 0x68 */
};

/* complaints about players */
class FeslFeedback : public FeslService {
public:
    virtual ~FeslFeedback() {}                                              /* 0x3B0BD0 */
    virtual void byName(FeslBuffer *question, int kind, char **who, int count, __int64 from, const char *text, int reason, struct ChatLine *chat, int numChat, const char *details) = 0;/* 0x0C SendFeedback */
    virtual void byNumber(FeslBuffer *question, int kind, __int64 *who, int count, __int64 from, const char *text, int reason, ChatLine *chat, int numChat, const char *details) = 0;/* 0x10 SendFeedback */
    virtual void reputation(FeslBuffer *question, __int64 *users, int count) = 0;/* 0x14 GetReputationScore */
};

/* clans (the library calls them clubs); table 0x4B45F8 */
class FeslClans : public FeslService {
public:
    virtual ~FeslClans() {}                                                 /* 0x3AFDC0 */
    virtual void create(FeslBuffer *question, const char *name, const char *description, int access, int state, struct NetPair *values, int numValues) = 0;/* 0x0C AddClub */
    virtual void add(FeslBuffer *question, __int64 clan, __int64 user, NetPair *values, int numValues) = 0;/* 0x10 AddMember */
    virtual void setState(FeslBuffer *question, __int64 clan, __int64 user, int state) = 0;/* 0x14 ChangeMemberState */
    virtual void remove(FeslBuffer *question, __int64 clan, __int64 user) = 0;/* 0x18 RemoveMember */
    virtual void change(FeslBuffer *question, __int64 clan, __int64 user, NetPair *values, int numValues) = 0;/* 0x1C UpdateMember */
    virtual void changeClan(FeslBuffer *question, __int64 clan, const char *name, const char *description, int access, int state, __int64 owner, NetPair *values, int numValues, const char **removed, int numRemoved) = 0;/* 0x20 UpdateClub */
    virtual void destroy(FeslBuffer *question, __int64 clan) = 0;           /* 0x24 RemoveClub */
    virtual void find(FeslBuffer *question, bool byName, const char *name, __int64 user, int state, int perChunk) = 0;/* 0x28 ListClubs */
    virtual void clan(FeslBuffer *question, __int64 clan) = 0;              /* 0x2C GetClub */
    virtual void members(FeslBuffer *question, __int64 clan, int state) = 0;/* 0x30 GetMembers */
};

/* long answers come in pieces: the next one, or no more */
class FeslPages : public FeslService {
public:
    virtual ~FeslPages() {}                                                 /* 0x3B0A20 */
    virtual void more(FeslBuffer *question) = 0;                            /* 0x0C GetNextChunk */
    virtual void end(FeslBuffer *question) = 0;                             /* 0x10 ExpireAllChunks */
};

class OnlineObject {            /* 4 bytes, 16 at 0x689120: an account(?) */
public:
    OnlineObject();
    ~OnlineObject();
    char *sub_3ABA20();         /* its name */
    void  sub_3ABA30(char *code);
    int   sub_3AA5F0();
    void *data;                 /* 0x00 */
};
typedef char OnlineObject_size[sizeof(OnlineObject) == 4 ? 1 : -1];

/* the running library, at 0x687E74 and 0x68C530: the base of ServiceHubImpl (fesl/servicehub.h), table 0x4B3398; the name is a guess */
class FeslCore {
public:
    virtual ~FeslCore() {}
    FeslAccounts *sub_3AA640();         /* these three make the service at the first call */
    FeslBlobs *sub_3AA5B0();
    FeslPages *sub_3AA5F0();
    class FeslStats *sub_3AA6C0();
    class FeslFeedback *sub_3AA680();
    class FeslClans *sub_3AA700();
    class FeslFriends *sub_3AB2B0();
    void sub_3AB510();
    class NetEngine *sub_3AA740();      /* the matches */
    void sub_3AAB10();
    class FeslListener *sub_3AAC70();   /* who gets the packets that are not ours */
    void sub_3AAC20(const char *name);
    void sub_3AB480(int port);
    void sub_3AADE0();                  /* does what is waiting */
    class ServiceHubImpl *impl;         /* 0x04 the object itself */
};

class FeslId {                  /* FESL, at 0x68C5D8; what the functions do is a guess */
public:
    FeslId();
    ~FeslId();
    int  sub_3ABA60(const char *options);
    void sub_3ABA70(int);
    void sub_3ABA90(int);
    void sub_3ABB50();
    int  sub_3ABAA0(int, OnlineObject *out, int max);           /* the accounts; how many, negative = an error */
    int  sub_3ABB30(OnlineObject *account, const char *service);
    int  sub_3ABB60(int command, int, int);                     /* commands and answers are four letters */
    __int64 id;
};
typedef char FeslId_size[sizeof(FeslId) == 8 ? 1 : -1];

struct NetMessage;                 /* one of our own to another machine, src/a/netsocket.cpp */

/* the socket of the library; it has the first three places of the table at 0x4766CC, the last two empty. The names of the functions are guesses. */
class FeslSocket {
public:
    FeslSocket() {}
    virtual ~FeslSocket();                                                          /* 0x3A9E70 */
    virtual int error() = 0;
    virtual int sendTo(FeslAddress *to, char *data, int size, int unused) = 0;
    class FeslListener *listener;   /* 0x0004 */
};

/* UDP socket at 0x687F00, table at 0x4766F0. 4144 bytes: the last word is the socket (recvfrom in sub_313D0), the next global is at 0x688F30.
   The names of the functions are guesses. */
class NetSocket : public FeslSocket {
public:
    NetSocket();
    ~NetSocket();
    virtual int  error();                                                           /* 0x31310 */
    virtual int  sendTo(FeslAddress *to, char *data, int size, int unused);         /* 0x31320 */
    virtual void setListener(class FeslListener *who);                               /* 0x3B06E0, folded with another of the library */
    virtual void open(int port, int tries);                                         /* 0x306D0 */
    virtual void close();                                                           /* 0x30760 */
    virtual int  getPort();                                                         /* 0x30770 */
    virtual int  send(struct NetMessage *m);                                           /* 0x30780 */
    void  receive(FeslAddress *from, unsigned char *data, int size);                /* 0x30890 */
    void  ask(struct NetMessage *m, FeslAddress *to, int what, char *text);            /* 0x33DB0 */
    int   sub_313D0();
    char  buffer[4096];         /* 0x0008 */
    int   port;                 /* 0x1008 */
    void  (*onJoin)(struct NetMessage *m, int arg);        /* 0x100C 0x30EE0 */
    int   joinArg;              /* 0x1010 */
    void  (*onAnswer)(struct NetMessage *m, int arg);      /* 0x1014 0x30E30 */
    int   answerArg;            /* 0x1018 */
    int   address[4];           /* 0x101C a sockaddr_in */
    int   socket;               /* 0x102C */
};
typedef char NetSocket_size[sizeof(NetSocket) == 4144 ? 1 : -1];

typedef struct NetAddr { int a, b; } NetAddr;
#endif
