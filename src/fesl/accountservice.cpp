/* flags: /GS */
/* the questions about accounts (the original's name of the file is not known) */
#include <stdio.h>
#include "fesl/servicehub.h"
#include "fesl/accountservice.h"

static const char *service = "acct";

static ServiceTag loginTag(service, "Login");
static ServiceTag addAccountTag(service, "AddAccount");
static ServiceTag addSubAccountTag(service, "AddSubAccount");
static ServiceTag disableSubAccountTag(service, "DisableSubAccount");
static ServiceTag sendAccountNameTag(service, "SendAccountName");
static ServiceTag sendPasswordTag(service, "SendPassword");
static ServiceTag getCountryListTag(service, "GetCountryList");
static ServiceTag getTosTag(service, "GetTos");
static ServiceTag suggestScreenNamesTag(service, "SuggestScreenNames");
static ServiceTag suggestSubScreenNamesTag(service, "SuggestSubScreenNames");
static ServiceTag registerGameTag(service, "RegisterGame");
static ServiceTag loginSubAccountTag(service, "LoginSubAccount");
static ServiceTag updatePasswordTag(service, "UpdatePassword");
static ServiceTag getAccountTag(service, "GetAccount");
static ServiceTag getSubAccountsTag(service, "GetSubAccounts");
static ServiceTag updateAccountTag(service, "UpdateAccount");
static ServiceTag gameSpyPreAuthTag(service, "GameSpyPreAuth");
static ServiceTag xblLoginTag(service, "XBLLogin");
static ServiceTag xblAddAccountTag(service, "XBLAddAccount");
static ServiceTag transactionExceptionTag(service, "TransactionException");

static ServiceTag *tags[] = {
    &loginTag, &addAccountTag, &addSubAccountTag, &disableSubAccountTag, &sendAccountNameTag,
    &sendPasswordTag, &getCountryListTag, &getTosTag, &suggestScreenNamesTag, &suggestSubScreenNamesTag,
    &registerGameTag, &loginSubAccountTag, &updatePasswordTag, &getAccountTag, &getSubAccountsTag,
    &updateAccountTag, &gameSpyPreAuthTag, &xblLoginTag, &xblAddAccountTag, &transactionExceptionTag, 0
};

bool ErrorReader::next(char *name, int *code, int size)
{
    char field[64];

    sprintf(field, "errorContainer.%d.fieldName", index);
    if (message->sub_3AC030(field, name, size)) {
        sprintf(field, "errorContainer.%d.fieldError", index);
        *code = message->sub_3ABEB0(field, -1);
        index++;
        return true;
    }
    index = 0;
    return false;
}

/* every question begins with its name */
static inline void begin(FeslBuffer *question, const char *name)
{
    question->sub_3AC070();
    question->kind = 'acct';
    question->sub_3ABFC0("TXN", name);
}

/* a value that may be missing */
static inline void addGiven(FeslBuffer *question, const char *name, const char *value)
{
    if (value && *value)
        question->sub_3ABFC0(name, value);
}

void AccountServiceImpl::loginByName(FeslBuffer *question, const char *name, const char *password, bool wantsEncrypted, const char *encrypted)
{
    begin(question, loginTag.text);
    question->sub_3ABF30("returnEncryptedInfo", wantsEncrypted);
    if (encrypted && *encrypted) {
        question->sub_3ABFC0("encryptedInfo", encrypted);
    } else {
        question->sub_3ABFC0("name", name);
        question->sub_3ABFC0("password", password);
    }
    question->sub_3ABFC0("machineId", getHub()->unk283);
    question->sub_3ABFC0("macAddr", getHub()->unk2E3);
}

void AccountServiceImpl::addAccount(FeslBuffer *question, const char *name, const char *password, const char *email, int day, int month, int year, const char *country, const char *parentsEmail, bool mail, bool othersMail)
{
    begin(question, addAccountTag.text);
    question->sub_3ABFC0("name", name);
    question->sub_3ABFC0("password", password);
    question->sub_3ABFC0("email", email);
    question->sub_3ABE80("DOBDay", day);
    question->sub_3ABE80("DOBMonth", month);
    question->sub_3ABE80("DOBYear", year);
    question->sub_3ABFC0("countryCode", country);
    addGiven(question, "parentalEmail", parentsEmail);
    question->sub_3ABF30("eaMailFlag", mail);
    question->sub_3ABF30("thirdPartyMailFlag", othersMail);
}

void AccountServiceImpl::addSubAccount(FeslBuffer *question, const char *name)
{
    begin(question, addSubAccountTag.text);
    question->sub_3ABFC0("name", name);
}

void AccountServiceImpl::disableSubAccount(FeslBuffer *question, const char *name)
{
    begin(question, disableSubAccountTag.text);
    question->sub_3ABFC0("name", name);
}

void AccountServiceImpl::sendAccountName(FeslBuffer *question, const char *email)
{
    begin(question, sendAccountNameTag.text);
    question->sub_3ABFC0("email", email);
}

void AccountServiceImpl::sendPassword(FeslBuffer *question, const char *name)
{
    begin(question, sendPasswordTag.text);
    question->sub_3ABFC0("name", name);
}

void AccountServiceImpl::countries(FeslBuffer *question)
{
    begin(question, getCountryListTag.text);
}

void AccountServiceImpl::terms(FeslBuffer *question)
{
    begin(question, getTosTag.text);
}

void AccountServiceImpl::suggestNames(FeslBuffer *question, const char *name, const char **keywords, int numKeywords, int max)
{
    char field[32];

    begin(question, suggestScreenNamesTag.text);
    question->sub_3ABFC0("name", name);
    question->sub_3ABE80("maxSuggestions", max);
    for (int i = 0; i < numKeywords; i++) {
        sprintf(field, "keywords.%d", i);
        question->sub_3ABFC0(field, keywords[i]);
    }
    question->sub_3ABE80("keywords.[]", numKeywords);
}

void AccountServiceImpl::suggestSubNames(FeslBuffer *question, const char *name, const char **keywords, int numKeywords, int max)
{
    char field[32];

    begin(question, suggestSubScreenNamesTag.text);
    question->sub_3ABFC0("name", name);
    question->sub_3ABE80("maxSuggestions", max);
    for (int i = 0; i < numKeywords; i++) {
        sprintf(field, "keywords.%d", i);
        question->sub_3ABFC0(field, keywords[i]);
    }
    question->sub_3ABE80("keywords.[]", numKeywords);
}

void AccountServiceImpl::registerGame(FeslBuffer *question, const char *code, const char *game, const char *platform, const char *name, const char *password, const char *encrypted)
{
    begin(question, registerGameTag.text);
    question->sub_3ABFC0("code", code);
    question->sub_3ABFC0("game", game);
    question->sub_3ABFC0("platform", platform);
    addGiven(question, "name", name);
    addGiven(question, "password", password);
    addGiven(question, "encryptedInfo", encrypted);
}

void AccountServiceImpl::changePassword(FeslBuffer *question, const char *password, const char *newPassword)
{
    begin(question, updatePasswordTag.text);
    question->sub_3ABFC0("password", password);
    question->sub_3ABFC0("newPassword", newPassword);
}

void AccountServiceImpl::loginSubAccount(FeslBuffer *question, const char *name)
{
    begin(question, loginSubAccountTag.text);
    question->sub_3ABFC0("name", name);
}

void AccountServiceImpl::account(FeslBuffer *question)
{
    begin(question, getAccountTag.text);
}

void AccountServiceImpl::subAccounts(FeslBuffer *question)
{
    begin(question, getSubAccountsTag.text);
}

void AccountServiceImpl::updateAccount(FeslBuffer *question, const char *email, const char *parentsEmail, const char *country, bool mail, bool othersMail)
{
    begin(question, updateAccountTag.text);
    question->sub_3ABFC0("email", email);
    question->sub_3ABFC0("parentalEmail", parentsEmail);
    question->sub_3ABFC0("countryCode", country);
    question->sub_3ABF30("eaMailFlag", mail);
    question->sub_3ABF30("thirdPartyMailFlag", othersMail);
}

void AccountServiceImpl::gameSpyPreAuth(FeslBuffer *question)
{
    begin(question, gameSpyPreAuthTag.text);
}

void AccountServiceImpl::login(FeslBuffer *question)
{
    begin(question, xblLoginTag.text);
}

void AccountServiceImpl::add(FeslBuffer *question, bool mail, bool othersMail)
{
    begin(question, xblAddAccountTag.text);
    question->sub_3ABF30("eaMailFlag", mail);
    question->sub_3ABF30("thirdPartyMailFlag", othersMail);
}

FeslSender *AccountServiceImpl::sender()
{
    return getHub()->sub_3AA780();
}

const ServiceTag *AccountServiceImpl::tag(FeslBuffer *message)
{
    char name[32];

    if (!message->sub_3AC030("TXN", name, sizeof(name)))
        return 0;
    for (ServiceTag **t = tags; *t; t++) {
        if (strcmp((*t)->text, name) == 0)
            return *t;
    }
    return 0;
}

FeslAccounts *sub_3AFB50(ServiceHubImpl *hub)
{
    return new AccountServiceImpl(hub);
}
