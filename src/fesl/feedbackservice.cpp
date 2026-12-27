/* flags: /GS */
/* complaints about players and what others think of them */
#include <stdio.h>
#include "fesl/servicehub.h"
#include "fesl/service.h"

/* a line of the chat that goes with a complaint */
struct ChatLine {
    __int64 user;               /* 0x000 */
    char  text[512];            /* 0x008 */
};
ASSERT_SIZE(ChatLine, 0x208);

/* tables 0x4B484C, 0x4B544C at 4 */
class FeedbackServiceImpl : public FeslFeedback, public HubUser, public FeslHeap {
public:
    FeedbackServiceImpl(ServiceHubImpl *newHub) : HubUser(newHub) {}
    virtual FeslSender *sender();                                   /* 0x3B1670, folded */
    virtual const ServiceTag *tag(FeslBuffer *message);             /* 0x3B0C90 */
    virtual void byName(FeslBuffer *question, int kind, char **who, int count, __int64 from, const char *text, int reason, ChatLine *chat, int numChat, const char *details);     /* 0x3B0F10 */
    virtual void byNumber(FeslBuffer *question, int kind, __int64 *who, int count, __int64 from, const char *text, int reason, ChatLine *chat, int numChat, const char *details); /* 0x3B0D50 */
    virtual void reputation(FeslBuffer *question, __int64 *users, int count);       /* 0x3B0C00 */
    void sub_3B0E00(FeslBuffer *question, __int64 *who, int count);
    void sub_3B0E70(FeslBuffer *question, ChatLine *chat, int count);
};
ASSERT_SIZE(FeedbackServiceImpl, 12);

static const char *service = "fdbk";

static ServiceTag sendFeedback(service, "SendFeedback");
static ServiceTag getReputationScore(service, "GetReputationScore");

static ServiceTag *tags[] = { &sendFeedback, &getReputationScore, 0 };

static inline void begin(FeslBuffer *question, const char *transaction)
{
    question->sub_3AC070();
    question->kind = 'fdbk';
    question->sub_3ABFC0("TXN", transaction);
}

void FeedbackServiceImpl::reputation(FeslBuffer *question, __int64 *users, int count)
{
    char key[16];

    begin(question, getReputationScore.text);
    for (int i = 0; i < count; i++) {
        sprintf(key, "users.%d", i);
        question->sub_3AC400(key, users[i]);
    }
    question->sub_3ABE80("users.[]", count);
}

const ServiceTag *FeedbackServiceImpl::tag(FeslBuffer *message)
{
    char transaction[32];

    if (!message->sub_3AC030("TXN", transaction, sizeof(transaction)))
        return 0;
    for (ServiceTag **t = tags; *t; t++) {
        if (!strcmp((*t)->text, transaction))
            return *t;
    }
    return 0;
}

void FeedbackServiceImpl::byNumber(FeslBuffer *question, int kind, __int64 *who, int count, __int64 from, const char *text, int reason, ChatLine *chat, int numChat, const char *details)
{
    begin(question, sendFeedback.text);
    sub_3B0E00(question, who, count);
    question->sub_3ABE80("targetType", kind);
    question->sub_3AC400("originatorUserId", from);
    question->sub_3ABFC0("message", text);
    question->sub_3ABE80("feedbackType", reason);
    sub_3B0E70(question, chat, numChat);
    question->sub_3ABFC0("extraFeedbackDetail", details);
}

/* the original sends the lower half of a number only */
void FeedbackServiceImpl::sub_3B0E00(FeslBuffer *question, __int64 *who, int count)
{
    char key[32];

    for (int i = 0; i < count; i++) {
        sprintf(key, "targetIds.%d", i);
        question->sub_3ABE80(key, (int)who[i]);
    }
    question->sub_3ABE80("targetIds.[]", count);
}

void FeedbackServiceImpl::sub_3B0E70(FeslBuffer *question, ChatLine *chat, int count)
{
    char key[32];

    for (int i = 0; i < count; i++) {
        sprintf(key, "chatLog.%d.userId", i);
        question->sub_3AC400(key, chat[i].user);
        sprintf(key, "chatLog.%d.chat", i);
        question->sub_3ABFC0(key, chat[i].text);
    }
    question->sub_3ABE80("chatLog.[]", count);
}

void FeedbackServiceImpl::byName(FeslBuffer *question, int kind, char **who, int count, __int64 from, const char *text, int reason, ChatLine *chat, int numChat, const char *details)
{
    char key[64];

    begin(question, sendFeedback.text);
    for (int i = 0; i < count; i++) {
        sprintf(key, "targetNames.%d", i);
        question->sub_3ABFC0(key, who[i]);
    }
    question->sub_3ABE80("targetNames.[]", count);
    question->sub_3ABE80("targetType", kind);
    question->sub_3AC400("originatorUserId", from);
    question->sub_3ABFC0("message", text);
    question->sub_3ABE80("feedbackType", reason);
    sub_3B0E70(question, chat, numChat);
    question->sub_3ABFC0("extraFeedbackDetail", details);
}

FeslSender *FeedbackServiceImpl::sender()
{
    return getHub()->sub_3AA780();
}

extern "C" FeslFeedback *sub_3B1050(ServiceHubImpl *hub)
{
    return new FeedbackServiceImpl(hub);
}
