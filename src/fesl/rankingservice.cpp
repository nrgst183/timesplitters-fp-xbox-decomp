/* flags: /GS */
/* statistics and rankings: sending them, asking for them and reading the answers */
#include <stdio.h>
#include "fesl/servicehub.h"
#include "fesl/service.h"
#include "fesl/statentry.h"

/* tables 0x4B3FC8, 0x4B544C at 4 */
class RankingServiceImpl : public FeslStats, public HubUser, public FeslHeap {
public:
    RankingServiceImpl(ServiceHubImpl *newHub) : HubUser(newHub) {}
    virtual FeslSender *sender();                                   /* 0x3B1670, folded */
    virtual const ServiceTag *tag(FeslBuffer *message);             /* 0x3AE320 */
    virtual void sessionId(FeslBuffer *question, int numReporters); /* 0x3ADC60 */
    virtual void startReport(FeslBuffer *question, const char *session);    /* 0x3ADCA0 */
    virtual void endReport(FeslBuffer *question, const char *session);      /* 0x3ADCE0 */
    virtual void addGameInfo(FeslBuffer *question, const char *session, const char *name, const char *value);       /* 0x3ADD20 */
    virtual void put(FeslBuffer *question, const char *session, StatUpload *uploads, int count);    /* 0x3ADD80 */
    virtual void get(FeslBuffer *question, BlobOwner *owner, const char **names, int count, int period, int periodsPast);   /* 0x3ADFB0 */
    virtual void ask(FeslBuffer *question, BlobOwner *owner, const char **names, int count, int period, int periodsPast);   /* 0x3AE0D0 */
    virtual void top(FeslBuffer *question, const char *by, int kind, int first, int last, int period, int periodsPast);     /* 0x3AE130 */
    virtual void rank(FeslBuffer *question, const char *by, int kind, int first, int last, int period, int periodsPast, const char **names, int count);     /* 0x3AE1D0 */
    virtual void dates(FeslBuffer *question, const char *by, int period);   /* 0x3AE2D0 */
    void sub_3AE010(FeslBuffer *question, BlobOwner *owner, const char **names, int count, int period, int periodsPast);
};
ASSERT_SIZE(RankingServiceImpl, 12);

static const char *service = "rank";

static ServiceTag getSessionId(service, "GetSessionId");
static ServiceTag startReportTag(service, "StartReport");
static ServiceTag endReportTag(service, "EndReport");
static ServiceTag addGameInfoTag(service, "AddGameInfo");
static ServiceTag updateStats(service, "UpdateStats");
static ServiceTag getStats(service, "GetStats");
static ServiceTag getRankedStats(service, "GetRankedStats");
static ServiceTag getTopN(service, "GetTopN");
static ServiceTag getTopNAndStats(service, "GetTopNAndStats");
static ServiceTag getDateRange(service, "GetDateRange");
static ServiceTag transactionException(service, "TransactionException");

static ServiceTag *tags[] = {
    &getSessionId, &startReportTag, &endReportTag, &addGameInfoTag, &updateStats, &getStats, &getRankedStats, &getTopN, &getTopNAndStats, &getDateRange, &transactionException, 0
};

bool StatReader::next(StatEntry *entry)
{
    char key[64];
    char text[64];
    float value;

    entry->clear();
    sprintf(key, "stats.%d.key", index);
    if (!message->sub_3AC030(key, entry->key, sizeof(entry->key)))
        return false;
    sprintf(key, "stats.%d.value", index);
    message->sub_3AC030(key, text, sizeof(text));
    sscanf(text, "%f", &value);
    entry->value = value;
    sprintf(key, "stats.%d.rank", index);
    entry->rank = message->sub_3ABEB0(key, 0);
    sprintf(key, "stats.%d.text", index);
    message->sub_3AC030(key, entry->text, sizeof(entry->text) - 1);
    index++;
    return true;
}

bool RankReader::nextRanked(StatEntry *entry)
{
    char key[64];
    char text[64];
    float value;

    entry->clear();
    sprintf(key, "stats.%d.value", index);
    if (!message->sub_3AC030(key, text, sizeof(text)))
        return false;
    sscanf(text, "%f", &value);
    entry->value = value;
    sprintf(key, "stats.%d.rank", index);
    entry->rank = message->sub_3ABEB0(key, 0);
    sprintf(key, "stats.%d.owner", index);
    entry->owner.id = message->sub_3ABEE0(key, 0);
    sprintf(key, "stats.%d.name", index);
    message->sub_3AC030(key, entry->name, sizeof(entry->name));
    sprintf(key, "stats.%d.text", index);
    message->sub_3AC030(key, entry->text, sizeof(entry->text) - 1);
    index++;
    added = 0;
    return true;
}

/* one more value of the player that nextRanked gave last */
bool RankReader::nextAdded(StatEntry *entry)
{
    char key[64];
    char text[64];
    float value;

    entry->clear();
    int i = index - 1;
    sprintf(key, "stats.%d.addStats.%d.value", i, added);
    if (!message->sub_3AC030(key, text, sizeof(text)))
        return false;
    sscanf(text, "%f", &value);
    entry->value = value;
    sprintf(key, "stats.%d.addStats.%d.key", i, added);
    message->sub_3AC030(key, entry->key, sizeof(entry->key));
    sprintf(key, "stats.%d.addStats.%d.text", i, added);
    message->sub_3AC030(key, entry->text, sizeof(entry->text) - 1);
    added++;
    return true;
}

static inline void begin(FeslBuffer *question, const char *transaction)
{
    question->sub_3AC070();
    question->kind = 'rank';
    question->sub_3ABFC0("TXN", transaction);
}

void RankingServiceImpl::sessionId(FeslBuffer *question, int numReporters)
{
    begin(question, getSessionId.text);
    question->sub_3ABE80("numberOfReporters", numReporters);
}

void RankingServiceImpl::startReport(FeslBuffer *question, const char *session)
{
    begin(question, startReportTag.text);
    question->sub_3ABFC0("sessionId", session);
}

void RankingServiceImpl::endReport(FeslBuffer *question, const char *session)
{
    begin(question, endReportTag.text);
    question->sub_3ABFC0("sessionId", session);
}

void RankingServiceImpl::addGameInfo(FeslBuffer *question, const char *session, const char *name, const char *value)
{
    begin(question, addGameInfoTag.text);
    question->sub_3ABFC0("sessionId", session);
    question->sub_3ABFC0("key", name);
    question->sub_3ABFC0("value", value);
}

/* the values of several owners in one question */
void RankingServiceImpl::put(FeslBuffer *question, const char *session, StatUpload *uploads, int count)
{
    char key[64];
    char value[64];

    begin(question, updateStats.text);
    question->sub_3ABFC0("gsid", session);
    for (int i = 0; i < count; i++) {
        BlobOwner owner = uploads[i].owner;
        if (owner.id) {
            sprintf(key, "u.%d.o", i);
            question->sub_3AC400(key, owner.id);
            sprintf(key, "u.%d.ot", i);
            question->sub_3ABE80(key, owner.kind);
        }
        for (int j = 0; j < uploads[i].count; j++) {
            sprintf(key, "u.%d.s.%d.ut", i, j);
            question->sub_3ABE80(key, uploads[i].slots[j].kind);
            sprintf(key, "u.%d.s.%d.k", i, j);
            question->sub_3ABFC0(key, uploads[i].slots[j].name);
            sprintf(key, "u.%d.s.%d.v", i, j);
            sprintf(value, "%.4f", uploads[i].slots[j].value.f);
            question->sub_3ABFC0(key, value);
            sprintf(key, "u.%d.s.%d.t", i, j);
            question->sub_3ABFC0(key, uploads[i].slots[j].text);
        }
        sprintf(key, "u.%d.s.[]", i);
        question->sub_3ABE80(key, uploads[i].count);
    }
    question->sub_3ABE80("u.[]", count);
}

void RankingServiceImpl::get(FeslBuffer *question, BlobOwner *owner, const char **names, int count, int period, int periodsPast)
{
    begin(question, getStats.text);
    sub_3AE010(question, owner, names, count, period, periodsPast);
}

void RankingServiceImpl::sub_3AE010(FeslBuffer *question, BlobOwner *owner, const char **names, int count, int period, int periodsPast)
{
    char key[32];

    if (owner) {
        question->sub_3AC400("owner", owner->id);
        question->sub_3ABE80("ownerType", owner->kind);
    }
    question->sub_3ABE80("periodId", period);
    question->sub_3ABE80("periodPast", periodsPast);
    for (int i = 0; i < count; i++) {
        sprintf(key, "keys.%d", i);
        question->sub_3ABFC0(key, names[i]);
    }
    question->sub_3ABE80("keys.[]", count);
}

void RankingServiceImpl::ask(FeslBuffer *question, BlobOwner *owner, const char **names, int count, int period, int periodsPast)
{
    begin(question, getRankedStats.text);
    sub_3AE010(question, owner, names, count, period, periodsPast);
}

void RankingServiceImpl::top(FeslBuffer *question, const char *by, int kind, int first, int last, int period, int periodsPast)
{
    begin(question, getTopN.text);
    question->sub_3ABFC0("key", by);
    question->sub_3ABE80("ownerType", kind);
    question->sub_3ABE80("minRank", first);
    question->sub_3ABE80("maxRank", last);
    question->sub_3ABE80("periodId", period);
    question->sub_3ABE80("periodPast", periodsPast);
}

void RankingServiceImpl::rank(FeslBuffer *question, const char *by, int kind, int first, int last, int period, int periodsPast, const char **names, int count)
{
    char key[32];

    begin(question, getTopNAndStats.text);
    question->sub_3ABFC0("key", by);
    question->sub_3ABE80("ownerType", kind);
    question->sub_3ABE80("minRank", first);
    question->sub_3ABE80("maxRank", last);
    question->sub_3ABE80("periodId", period);
    question->sub_3ABE80("periodPast", periodsPast);
    for (int i = 0; i < count; i++) {
        sprintf(key, "keys.%d", i);
        question->sub_3ABFC0(key, names[i]);
    }
    question->sub_3ABE80("keys.[]", count);
}

void RankingServiceImpl::dates(FeslBuffer *question, const char *by, int period)
{
    begin(question, getDateRange.text);
    question->sub_3ABFC0("key", by);
    question->sub_3ABE80("periodId", period);
}

FeslSender *RankingServiceImpl::sender()
{
    return getHub()->sub_3AA780();
}

const ServiceTag *RankingServiceImpl::tag(FeslBuffer *message)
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

extern "C" FeslStats *sub_3AE410(ServiceHubImpl *hub)
{
    return new RankingServiceImpl(hub);
}
