#ifndef FESL_ACCOUNTSERVICE_H
#define FESL_ACCOUNTSERVICE_H
/* accountservice.cpp: the questions about accounts, "acct" */
#include "service.h"

/* tables 0x4B4338, 0x4B544C at 4 */
class AccountServiceImpl : public FeslAccounts, public HubUser, public FeslHeap {
public:
    AccountServiceImpl(ServiceHubImpl *newHub) : HubUser(newHub) {}
    virtual FeslSender *sender();                                   /* 0x3B1670, folded with those of the other services */
    virtual const ServiceTag *tag(FeslBuffer *message);             /* 0x3AFA60 */
    virtual void loginByName(FeslBuffer *question, const char *name, const char *password, bool wantsEncrypted, const char *encrypted);   /* 0x3AF330 */
    virtual void addAccount(FeslBuffer *question, const char *name, const char *password, const char *email, int day, int month, int year, const char *country, const char *parentsEmail, bool mail, bool othersMail);   /* 0x3AF3E0 */
    virtual void addSubAccount(FeslBuffer *question, const char *name);   /* 0x3AF4C0 */
    virtual void disableSubAccount(FeslBuffer *question, const char *name);   /* 0x3AF500 */
    virtual void sendAccountName(FeslBuffer *question, const char *email);   /* 0x3AF540 */
    virtual void sendPassword(FeslBuffer *question, const char *name);   /* 0x3AF580 */
    virtual void countries(FeslBuffer *question);   /* 0x3AF5C0 */
    virtual void terms(FeslBuffer *question);   /* 0x3AF5F0 */
    virtual void suggestNames(FeslBuffer *question, const char *name, const char **keywords, int numKeywords, int max);   /* 0x3AF620 */
    virtual void suggestSubNames(FeslBuffer *question, const char *name, const char **keywords, int numKeywords, int max);   /* 0x3AF6D0 */
    virtual void registerGame(FeslBuffer *question, const char *code, const char *game, const char *platform, const char *name, const char *password, const char *encrypted);   /* 0x3AF780 */
    virtual void changePassword(FeslBuffer *question, const char *password, const char *newPassword);   /* 0x3AF830 */
    virtual void loginSubAccount(FeslBuffer *question, const char *name);   /* 0x3AF880 */
    virtual void account(FeslBuffer *question);   /* 0x3AF8C0 */
    virtual void subAccounts(FeslBuffer *question);   /* 0x3AF8F0 */
    virtual void updateAccount(FeslBuffer *question, const char *email, const char *parentsEmail, const char *country, bool mail, bool othersMail);   /* 0x3AF920 */
    virtual void gameSpyPreAuth(FeslBuffer *question);   /* 0x3AF9B0 */
    virtual void login(FeslBuffer *question);   /* 0x3AF9E0 */
    virtual void add(FeslBuffer *question, bool mail, bool othersMail);   /* 0x3AFA10 */
};
ASSERT_SIZE(AccountServiceImpl, 12);

/* what was wrong with the fields of a question, one after the other */
class ErrorReader {
public:
    ErrorReader(OnlineMessage *m) { index = 0; message = m; }
    bool next(char *name, int *code, int size);                     /* 0x3AF260 */
    OnlineMessage *message;
    int index;
};
#endif
