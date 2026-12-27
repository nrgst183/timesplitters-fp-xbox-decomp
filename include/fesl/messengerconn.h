#ifndef FESL_MESSENGERCONN_H
#define FESL_MESSENGERCONN_H
/* messengerconn.cpp: stands in the place of the connection to the server of messages and lets the friends of Xbox Live come in with those of the server.
   The names of the class and the functions are ours */
#include <xtl.h>
#include <xonline.h>
#include "transactor.h"
#include "friends.h"

/* 0x1C bytes, tables 0x4B5344, 0x4B5334 at 4 */
class MessengerConn : public PacketConn, public PacketReceiver {
public:
    MessengerConn(FeslFriends *newService);                         /* 0x3B7B20 */
    virtual ~MessengerConn();                                       /* 0x3B7B80 */
    virtual void setReceiver(PacketReceiver *who);                  /* 0x3C4720, folded: does nothing */
    virtual int  idle(unsigned int now);                            /* 0x3B77B0 */
    virtual int  send(FeslPacket *packet);                          /* 0x3B7EA0 */
    virtual void connected();                                       /* 0x3B8250 */
    virtual void broken();                                          /* 0x3B7C00 */
    virtual void failed(int error);                                 /* 0x3B77E0 */
    virtual void receive(FeslPacket *packet);                       /* 0x3B77F0 */
    void attach(TransactorImpl *questions)                          /* only inlined: takes the place of its connection */
    {
        attached = true;
        transactor = questions;
        server = questions->conn;
        questions->sub_3B64B0(this);
        server->setReceiver(this);
    }
    void sub_3B7860();                                              /* ends the friends of Xbox Live */
    int  sub_3B7890(const char *name, int what);                    /* to a friend or one who wants to be: 'E' yes, 'J' no, 'B' never, 'I' asks, 'R' takes him out */
    int  sub_3B78B0(const char *name, int what);                    /* to one who is invited to a game: 'E' yes, 'J' no, 'R' never, 'I' invites, 'V' takes it back */
    void sub_3B78D0(int count, int known, FeslFriendChange *changes);   /* what has changed goes to the server */
    void sub_3B7A20(const char *users);                             /* the muted players, too */
    void sub_3B7AA0(const char *name);
    void sub_3B7C40(FeslBuffer *message);                           /* to our own side, as if it had come from the server */
    void sub_3B7CF0(FeslBuffer *question);                          /* an answer without values */
    void sub_3B7D90(FeslBuffer *question);                          /* the same with the error -103 */
    void sub_3B7E60();                                              /* starts the friends of Xbox Live */
    bool  attached;                                                 /* 0x08 */
    bool  signedOn;                                                 /* 0x09 the server has let us in */
    FeslFriends *service;                                           /* 0x0C */
    TransactorImpl *transactor;                                     /* 0x10 */
    PacketConn *server;                                             /* 0x14 the connection whose place it takes */
    FeslFriendsC *friends;                                          /* 0x18 */
};
ASSERT_SIZE(MessengerConn, 0x1C);
#endif
