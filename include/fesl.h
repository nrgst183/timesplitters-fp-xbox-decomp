#ifndef FESL_H
#define FESL_H
/* What the online code sees of the FESL library, and the class of the game that derives from it. */

class OnlineMessage {           /* a message with named values; the size is unknown */
public:
    bool    sub_3AC030(char *tag, char *out, int size);     /* a text; false when there is none */
    int     sub_3ABEB0(char *tag, int other);
    __int64 sub_3ABEE0(char *tag, __int64 other);
    bool    sub_3ABF70(char *tag, bool other);
    int     unk00[4];
    char   *text;                                           /* 0x10 all of it (guess) */
    int     size;                                           /* 0x14 of the text (guess) */
};

class OnlineResult : public OnlineMessage {     /* the answer to a question */
public:
    bool sub_3ABE60();          /* succeeded or carries an error */
    int  sub_3BE4D0();          /* error code */
};

typedef void (*OnlineCallback)(OnlineResult *r, int arg);

/* sends what has been put into a buffer */
class FeslSender {
public:
    virtual void v00(); virtual void v04();
    virtual void send(class FeslBuffer *question, OnlineCallback callback, int arg, int milliseconds);     /* 0x08 */
    virtual void v0C();
    virtual void listen(const char *tag, OnlineCallback callback, int arg);     /* 0x10 */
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

/* the services of the server; each writes a question into a buffer. The names are guesses. */
class FeslAccounts {
public:
    virtual void v00();
    virtual FeslSender *sender();                               /* 0x04 */
    virtual void v08(); virtual void v0C(); virtual void v10(); virtual void v14(); virtual void v18(); virtual void v1C();
    virtual void v20(); virtual void v24();
    virtual void terms(FeslBuffer *question);                   /* 0x28 the text of the terms of use */
    virtual void v2C(); virtual void v30(); virtual void v34();
    virtual void v38(); virtual void v3C(); virtual void v40(); virtual void v44(); virtual void v48(); virtual void v4C();
    void sub_3AE450(FeslStateListener *who, int arg);
    virtual void login(FeslBuffer *question);                   /* 0x50 */
    virtual void add(FeslBuffer *question, bool, bool);         /* 0x54 */
};

/* maps and replays */
class FeslBlobs {
public:
    virtual void v00(int);                                      /* a destructor (guess) */
    virtual FeslSender *sender();                               /* 0x04 */
    virtual void v08();
    virtual void add(FeslBuffer *question, struct BlobOwner *owner, int kind, void *data, int size, class BlobInfo *info);  /* 0x0C */
    virtual void remove(FeslBuffer *question, __int64 id);      /* 0x10 */
    virtual void v14(); virtual void v18();
    virtual void rate(FeslBuffer *question, __int64 id, int rating);            /* 0x1C */
    virtual void v20();
    virtual void fetch(FeslBuffer *question, __int64 id);       /* 0x24 */
    virtual void v28(FeslBuffer *question, int, int, int, int, int, int, class BlobQuery *query);
    virtual void v2C(FeslBuffer *question, int, int, int, int order, int, int, BlobQuery *query);
    virtual void v30(FeslBuffer *question, int, int, int, int order, int, int, BlobQuery *query);
};

/* statistics and rankings */
class FeslStats {
public:
    virtual void v00();
    virtual FeslSender *sender();                               /* 0x04 */
    virtual void v08(); virtual void v0C(); virtual void v10(); virtual void v14(); virtual void v18();
    virtual void put(FeslBuffer *question, int, struct StatUpload *uploads, int count);     /* 0x1C */
    virtual void v20();
    virtual void ask(FeslBuffer *question, struct BlobOwner *owner, const char **names, int count, int, int);   /* 0x24 */
    virtual void v28();
    virtual void rank(FeslBuffer *question, const char *by, int kind, int first, int last, int, int, const char **names, int count);     /* 0x2C */
};

/* friends, what we do and messages to others */
class FeslFriends {
public:
    virtual void v00();
    virtual FeslSender *sender();                               /* 0x04 */
    virtual void v08(); virtual void v0C();
    virtual void login(FeslBuffer *question, const char *session, const char *product, const char *version, const char *game, const char *resource);    /* 0x10 */
    virtual void leave(FeslBuffer *question);                   /* 0x14 */
    void sub_3AE450(FeslStateListener *who, int arg);
    virtual void v18(FeslBuffer *question, const char *name, int, int, int, int);
    virtual void v1C(); virtual void v20();
    virtual void show(FeslBuffer *question, int, int state, const char *text, const char *address, int flags, int, const char *game, int, const char *);    /* 0x24 */
    virtual void add(FeslBuffer *question, int list, const char *name, int, int, int, int);     /* 0x28 */
    virtual void ask(FeslBuffer *question, const char *name, int, int, int);    /* 0x2C */
    virtual void answer(FeslBuffer *question, const char *name, int answer, int);   /* 0x30 */
    virtual void v34(); virtual void v38();
    virtual void take(FeslBuffer *question, int list, const char *name, int, int, int);         /* 0x3C out of a list */
    virtual void remove(FeslBuffer *question, const char *name, int, int);      /* 0x40 */
    virtual void list(FeslBuffer *question, int list, int, int, int, int);      /* 0x44 */
    virtual void invite(FeslBuffer *question, const char *to, int, int, const char *text);      /* 0x48 */
    virtual void answerInvite(FeslBuffer *question, const char *to, int answer);    /* 0x4C */
    virtual void cancelInvite(FeslBuffer *question, const char *to, const char *text);  /* 0x50 */
    virtual void v54();
    virtual void message(FeslBuffer *question, int kind, const char *to, const char *subject, const char *body, int);    /* 0x58 */
    virtual void v5C(); virtual void v60();
    virtual void pong(FeslBuffer *question, const char *text, int size);        /* 0x64 */
};

/* complaints about players */
class FeslFeedback {
public:
    virtual void v00();
    virtual FeslSender *sender();                               /* 0x04 */
    virtual void v08();
    virtual void byName(FeslBuffer *question, int kind, char **who, int count, __int64 from, int, int reason, int, int, int);      /* 0x0C */
    virtual void byNumber(FeslBuffer *question, int kind, __int64 *who, int count, __int64 from, int, int reason, int, int, int);  /* 0x10 */
};

/* clans */
class FeslClans {
public:
    virtual void v00();
    virtual FeslSender *sender();                               /* 0x04 */
    virtual void v08();
    virtual void create(FeslBuffer *question, const char *name, const char *tag, int, int, int, int);    /* 0x0C */
    virtual void add(FeslBuffer *question, __int64 clan, __int64 user, int, int);    /* 0x10 a member */
    virtual void setState(FeslBuffer *question, __int64 clan, __int64 user, int state);     /* 0x14 */
    virtual void remove(FeslBuffer *question, __int64 clan, __int64 user);      /* 0x18 */
    virtual void v1C(); virtual void v20();
    virtual void destroy(FeslBuffer *question, __int64 clan);   /* 0x24 */
    virtual void find(FeslBuffer *question, bool byName, const char *name, __int64 user, int, int max);  /* 0x28 */
    virtual void v2C(FeslBuffer *question, __int64 clan);
    virtual void v30(FeslBuffer *question, __int64 clan, int);
};

/* the lists of maps, page after page (guess) */
class FeslPages {
public:
    virtual void v00();
    virtual FeslSender *sender();                               /* 0x04 */
    virtual void v08();
    virtual void more(FeslBuffer *question);                    /* 0x0C */
    virtual void end(FeslBuffer *question);                     /* 0x10 */
};

class OnlineObject {            /* 4 bytes, 16 at 0x689120: an account(?) */
public:
    OnlineObject();
    ~OnlineObject();
    char *sub_3ABA20();         /* its name */
    int   sub_3ABA30(char *code);
    int   sub_3AA5F0();
    void *data;                 /* 0x00 */
};
typedef char OnlineObject_size[sizeof(OnlineObject) == 4 ? 1 : -1];

/* the running library, at 0x687E74 and 0x68C530; size unknown, only used by pointer, the name is a guess */
class FeslCore {
public:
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
    int  sub_3AADE0();                  /* does what is waiting (guess) */
    int   unk00;
    void *unk04;
};

class FeslId {                  /* FESL, at 0x68C5D8; what the functions do is a guess */
public:
    FeslId();
    ~FeslId();
    void sub_3ABA60(const char *options);
    void sub_3ABA70(int);
    void sub_3ABA90(int);
    void sub_3ABB50();
    int  sub_3ABAA0(int, OnlineObject *out, int max);           /* the accounts; how many, negative = an error */
    int  sub_3ABB30(OnlineObject *account, const char *service);
    int  sub_3ABB60(int command, int, int);                     /* commands and answers are four letters */
    __int64 id;
};
typedef char FeslId_size[sizeof(FeslId) == 8 ? 1 : -1];

class FeslAddress;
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

/* the base of an address and of a buffer; both destructors made by the compiler only jump to its own, and the linker folded them at 0x30680 (config/aliases.csv has the proof) */
class FeslAddressBase {         /* of the library, table 0x4B3170 */
public:
    FeslAddressBase();          /* 0x3A9D20 */
    virtual ~FeslAddressBase(); /* 0x3A9D40 */
};

class FeslBuffer : public FeslAddressBase {     /* FESL, 0x34 bytes, the table of FeslAddress, 0x4766C8 */
public:
    FeslBuffer();
    FeslBuffer(char *buffer, int size);
    void sub_3AC070();          /* empties it (guess) */
    int data[12];
};
typedef char FeslBuffer_size[sizeof(FeslBuffer) == 52 ? 1 : -1];

typedef struct NetAddr { int a, b; } NetAddr;
#endif
