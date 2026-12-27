#ifndef FESL_TRANSACTOR_H
#define FESL_TRANSACTOR_H
/* transactor.cpp: questions, their answers and what the server says without being asked */
#include "util.h"
#include "servicetag.h"

/* a long message as it comes, piece after piece, 12 bytes; each piece is base 64 */
class PieceCollector : public FeslHeap {
public:
    PieceCollector() { used = 0; size = 0; data = 0; }
    ~PieceCollector() { sub_3ABBE0()->release(data, 1); used = 0; size = 0; data = 0; }
    unsigned int size;                                              /* 0x00 of the whole message */
    unsigned int used;                                              /* 0x04 */
    char *data;                                                     /* 0x08 */
};

enum { PENDING_FREE, PENDING_WAITS, PENDING_DONE };

/* a question whose answer has not come */
class PendingQuestion {
public:
    PendingQuestion() { reset(); }
    ~PendingQuestion() { clear(); }
    void reset() { state = PENDING_FREE; question = 0; answer = 0; callback = 0; arg = 0; timeout = 0; pieces = 0; }
    void clear() { delete pieces; reset(); }
    int   question;                                                 /* 0x00 its number, 0 = this place is free */
    int   state;                                                    /* 0x04 */
    FeslBuffer *answer;                                             /* 0x08 where the answer goes when somebody waits for it (0x3B7140) */
    OnlineCallback callback;                                        /* 0x0C else who is told (0x3B7240) */
    int   arg;                                                      /* 0x10 */
    unsigned int timeout;                                           /* 0x14 when we give up */
    PieceCollector *pieces;                                         /* 0x18 */
};
ASSERT_SIZE(PendingQuestion, 0x1C);

/* who is told of messages nobody asked for */
class MessageHandler {
public:
    MessageHandler() : used(false) { callback = 0; arg = 0; }
    bool  used;                                                     /* 0x00 */
    ServiceTag tag;                                                 /* 0x04 */
    OnlineCallback callback;                                        /* 0x10 */
    int   arg;                                                      /* 0x14 */
};
ASSERT_SIZE(MessageHandler, 0x18);

/* tables 0x4B5174, 0x4B5164 at 4, 0x4B5160 at 8 */
class TransactorImpl : public FeslSender, public PacketReceiver, public FeslIdler, public FeslHeap {
public:
    TransactorImpl(class ServiceHubImpl *newHub);                   /* 0x3B68F0 */
    virtual ~TransactorImpl();                                      /* 0x3B69C0 */
    virtual void block(FeslBuffer *question, FeslBuffer *answer, int milliseconds);
    virtual void send(FeslBuffer *question, OnlineCallback callback, int arg, int milliseconds);
    virtual int  reply(FeslBuffer *answer);
    virtual void listen(const ServiceTag *tag, OnlineCallback callback, int arg);
    virtual void giveUp(int question);
    virtual void connected();                                       /* 0x3B60D0 */
    virtual void broken();                                          /* 0x3B6100 */
    virtual void failed(int error);                                 /* 0x3B6130 */
    virtual void receive(FeslPacket *packet);                       /* 0x3B6A70 */
    virtual void idle(unsigned int now);                            /* 0x3B70B0 */
    MessageHandler *sub_3B6400();                                   /* a free place for one */
    MessageHandler *sub_3B6460(const ServiceTag *tag);              /* the one for a kind of message, or 0 */
    void sub_3B64B0(PacketConn *to);                                /* folded with setListener of the matches */
    void sub_3B64C0(PendingQuestion *p, int milliseconds);          /* how long we wait */
    bool sub_3B6500(FeslBuffer *message);                           /* a message nobody asked for; false when nobody wants it */
    void sub_3B65F0(FeslBuffer *message, PendingQuestion *p);       /* a piece of an answer */
    int  sub_3B6790(FeslBuffer *message);                           /* puts it into the queue */
    PendingQuestion *sub_3B6860();                                  /* a new question; 0 when 32 wait */
    void sub_3B68A0(PendingQuestion *p);                            /* it is settled */
    int  sub_3B6D40(FeslBuffer *message);                           /* a long one, in pieces, into the queue */
    void sub_3B6EE0(PendingQuestion *p, int error);                 /* no answer will come */
    void sub_3B6FB0(unsigned int now);                              /* gives up what has waited too long */
    int  sub_3B7030(FeslBuffer *message, const char *direction);    /* sends it, or puts it into the queue */
    PendingQuestion *find(int question)
    {
        for (int i = 0; i < 32; i++) {
            PendingQuestion *p = &pending[i];

            if (p->question == question)
                return p;
        }
        return 0;
    }
    /* a message waits for its state of the connection */
    bool mayGo(FeslBuffer *message)
    {
        int state = message->state;

        return state == states->get();
    }
    int   lastQuestion;                                             /* 0x00C */
    int   numHandlers;                                              /* 0x010 */
    int   inCallback;                                               /* 0x014 */
    unsigned int nextTimeout;                                       /* 0x018 the first of all, 0 = none */
    PacketConn *conn;                                               /* 0x01C */
    class ServiceHubImpl *hub;                                      /* 0x020 */
    class Protocol *protocol;                                       /* 0x024 */
    PendingQuestion pending[32];                                    /* 0x028 */
    MessageHandler handlers[32];                                    /* 0x3A8 */
    StateMachine *states;                                           /* 0x6A8 */
    PacketQueue queue;                                              /* 0x6AC of FeslBuffers, each with its text behind it */
};
ASSERT_SIZE(TransactorImpl, 0x6B8);

void sub_3B6170(FeslPacket *packet, const char *direction);         /* writes it into the log */
int  sub_3B6350(FeslBuffer *message, const char *direction, PacketConn *conn);  /* the same, and sends it */
#endif
