#ifndef FESL_MESSENGERSERVICE_H
#define FESL_MESSENGERSERVICE_H
/* messengerservice.cpp: the questions to the server of friends and messages, "msgr"; what the game sees of it is FeslFriends (fesl.h) */
#include "service.h"

/* 12 bytes, table 0x4B41D8 */
class MessengerServiceImpl : public FeslFriends, public HubUser, public FeslHeap {
public:
    MessengerServiceImpl(ServiceHubImpl *newHub) : HubUser(newHub) {}
    virtual FeslSender *sender();                                   /* 0x3AF1B0 */
    virtual const ServiceTag *tag(FeslBuffer *message);             /* 0x3AF1C0 */
    virtual void loginName(FeslBuffer *question, const char *user, const char *password, const char *product, const char *version, const char *game, const char *resource);
    virtual void login(FeslBuffer *question, const char *session, const char *product, const char *version, const char *game, const char *resource);
    virtual void leave(FeslBuffer *question);
    virtual void find(FeslBuffer *question, const char *name, const char *domain, const char *resource, bool distinct, int max);
    virtual void addPresence(FeslBuffer *question, const char *name);
    virtual void removePresence(FeslBuffer *question, const char *name);
    virtual void show(FeslBuffer *question, const char *resource, int state, const char *text, const char *product, int flags, const char *session, const char *game, int titleId, const char *extra);
    virtual void add(FeslBuffer *question, int list, const char *name, const char *group, const char *source, bool presence, int attribute);
    virtual void ask(FeslBuffer *question, const char *name, const char *group, const char *source, bool presence);
    virtual void answer(FeslBuffer *question, const char *name, int answer, bool presence);
    virtual void change(FeslBuffer *question, const char *name, const char *group, const char *source);
    virtual void tickle(FeslBuffer *question, const char *name);
    virtual void take(FeslBuffer *question, int list, const char *name, const char *group, const char *source, bool presence);
    virtual void remove(FeslBuffer *question, const char *name, const char *group, const char *source);
    virtual void list(FeslBuffer *question, int list, const char *group, const char *source, bool presence, bool pending);
    virtual void invite(FeslBuffer *question, const char *to, const char *session, int title, const char *text);
    virtual void answerInvite(FeslBuffer *question, const char *to, int answer);
    virtual void cancelInvite(FeslBuffer *question, const char *to, const char *session);
    virtual void send(FeslBuffer *question, int kind, const char *to, const char *subject, const char *body, int seconds);
    virtual void message(FeslBuffer *question, int kind, const char *to, const char *subject, const char *body, int seconds);
    virtual void setMail(FeslBuffer *question, const char *address, bool on);
    virtual void getMail(FeslBuffer *question);
    virtual void pong(FeslBuffer *question, char *text, int size);
    virtual void v68(const char *name);
};
ASSERT_SIZE(MessengerServiceImpl, 12);

/* the game listens with these: its table 0x4C02D0. The name of the last is ours, the theater service has a pingTag too */
extern ServiceTag authTag, uschTag, userTag, psetTag, pgetTag, raddTag, radmTag, rrspTag, rdelTag, rnotTag, rgetTag, rostTag, ginvTag, grspTag, grvkTag, gnotTag,
    sendTag, recvTag, epstTag, epgtTag, admnTag, messengerPingTag;
extern "C" FeslFriends *sub_3AF230(ServiceHubImpl *hub);            /* a new one */
#endif
