/* flags: /GS */
/* clans, which the library calls clubs: the questions to the server and what it says of them */
#include <stdio.h>
#include "fesl/servicehub.h"
#include "fesl/service.h"
#include "fesl/clanentry.h"

/* tables 0x4B4664, 0x4B544C at 4 */
class ClubServiceImpl : public FeslClans, public HubUser, public FeslHeap {
public:
    ClubServiceImpl(ServiceHubImpl *newHub) : HubUser(newHub) {}
    virtual FeslSender *sender();                                   /* 0x3B1670, folded */
    virtual const ServiceTag *tag(FeslBuffer *message);             /* 0x3B05B0 */
    virtual void create(FeslBuffer *question, const char *name, const char *description, int access, int state, NetPair *values, int numValues);     /* 0x3AFE20 */
    virtual void add(FeslBuffer *question, __int64 clan, __int64 user, NetPair *values, int numValues);     /* 0x3AFF30 */
    virtual void setState(FeslBuffer *question, __int64 clan, __int64 user, int state);     /* 0x3B0030 */
    virtual void remove(FeslBuffer *question, __int64 clan, __int64 user);                  /* 0x3B00A0 */
    virtual void change(FeslBuffer *question, __int64 clan, __int64 user, NetPair *values, int numValues);  /* 0x3B0100 */
    virtual void changeClan(FeslBuffer *question, __int64 clan, const char *name, const char *description, int access, int state, __int64 owner,
        NetPair *values, int numValues, const char **removed, int numRemoved);              /* 0x3B0200 */
    virtual void destroy(FeslBuffer *question, __int64 clan);       /* 0x3B0400 */
    virtual void find(FeslBuffer *question, bool byName, const char *name, __int64 user, int state, int perChunk);  /* 0x3B0450 */
    virtual void clan(FeslBuffer *question, __int64 clan);          /* 0x3B0500 */
    virtual void members(FeslBuffer *question, __int64 clan, int state);    /* 0x3B0550 */
};
ASSERT_SIZE(ClubServiceImpl, 12);

static const char *service = "club";

static ServiceTag addClub(service, "AddClub");
static ServiceTag addMember(service, "AddMember");
static ServiceTag changeMemberState(service, "ChangeMemberState");
static ServiceTag removeMember(service, "RemoveMember");
static ServiceTag updateMember(service, "UpdateMember");
static ServiceTag updateClub(service, "UpdateClub");
static ServiceTag removeClub(service, "RemoveClub");
static ServiceTag listClubs(service, "ListClubs");
static ServiceTag getClub(service, "GetClub");
static ServiceTag getMembers(service, "GetMembers");
static ServiceTag transactionException(service, "TransactionException");

static ServiceTag *tags[] = {
    &addClub, &addMember, &changeMemberState, &removeMember, &updateMember, &updateClub, &removeClub, &listClubs, &getClub, &getMembers, &transactionException, 0
};

bool ClanEntry::sub_3AFB80(FeslBuffer *answer, int i)
{
    char key[64];

    sprintf(key, "Clubs.%d.ClubId", i);
    id = answer->sub_3ABEE0(key, 0);
    if (!id)
        return false;
    sprintf(key, "Clubs.%d.Name", i);
    answer->sub_3AC030(key, name, sizeof(name));
    sprintf(key, "Clubs.%d.Description", i);
    answer->sub_3AC030(key, description, sizeof(description) - 1);
    sprintf(key, "Clubs.%d.Access", i);
    access = answer->sub_3ABEB0(key, 0);
    sprintf(key, "Clubs.%d.State", i);
    state = answer->sub_3ABEB0(key, 0);
    sprintf(key, "Clubs.%d.UserState", i);
    userState = answer->sub_3ABEB0(key, 0);
    return true;
}

bool ClanList::next(ClanEntry *out)
{
    if (!out->sub_3AFB80(message, index))
        return false;
    index++;
    return true;
}

bool MemberEntry::sub_3AFCF0(FeslBuffer *answer, int i)
{
    char key[64];

    message = answer;
    index = i;
    sprintf(key, "Members.%d.Name", i);
    if (!message->sub_3AC030(key, name, 64))
        return false;
    sprintf(key, "Members.%d.UserId", index);
    id = message->sub_3ABEE0(key, 0);
    sprintf(key, "Members.%d.State", index);
    state = message->sub_3ABEB0(key, 0);
    unk58[0] = 0;
    return true;
}

bool MemberList::next(MemberEntry *out)
{
    if (!out->sub_3AFCF0(message, index))
        return false;
    index++;
    return true;
}

static inline void begin(FeslBuffer *question, const char *transaction)
{
    question->sub_3AC070();
    question->kind = 'club';
    question->sub_3ABFC0("TXN", transaction);
}

void ClubServiceImpl::create(FeslBuffer *question, const char *name, const char *description, int access, int state, NetPair *values, int numValues)
{
    begin(question, addClub.text);
    question->sub_3ABFC0("name", name);
    question->sub_3ABFC0("description", description);
    question->sub_3ABE80("access", access);
    question->sub_3ABE80("state", state);
    question->sub_3ABE80("attributes.[]", numValues);
    for (unsigned int i = 0; i < (unsigned int)numValues; i++) {
        char key[64] = "";
        sprintf(key, "attributes.%d.key", i);
        question->sub_3ABFC0(key, values[i].name);
        sprintf(key, "attributes.%d.value", i);
        question->sub_3ABFC0(key, values[i].value);
    }
}

void ClubServiceImpl::add(FeslBuffer *question, __int64 clan, __int64 user, NetPair *values, int numValues)
{
    begin(question, addMember.text);
    question->sub_3AC400("clubId", clan);
    question->sub_3AC400("userId", user);
    question->sub_3ABE80("attributes.[]", numValues);
    for (unsigned int i = 0; i < (unsigned int)numValues; i++) {
        char key[64] = "";
        sprintf(key, "attributes.%d.key", i);
        question->sub_3ABFC0(key, values[i].name);
        sprintf(key, "attributes.%d.value", i);
        question->sub_3ABFC0(key, values[i].value);
    }
}

void ClubServiceImpl::setState(FeslBuffer *question, __int64 clan, __int64 user, int state)
{
    begin(question, changeMemberState.text);
    question->sub_3AC400("clubId", clan);
    question->sub_3AC400("userId", user);
    question->sub_3ABE80("state", state);
}

void ClubServiceImpl::remove(FeslBuffer *question, __int64 clan, __int64 user)
{
    begin(question, removeMember.text);
    question->sub_3AC400("clubId", clan);
    question->sub_3AC400("userId", user);
}

void ClubServiceImpl::change(FeslBuffer *question, __int64 clan, __int64 user, NetPair *values, int numValues)
{
    begin(question, updateMember.text);
    question->sub_3AC400("clubId", clan);
    question->sub_3AC400("userId", user);
    question->sub_3ABE80("attributes.[]", numValues);
    for (unsigned int i = 0; i < (unsigned int)numValues; i++) {
        char key[64] = "";
        sprintf(key, "attributes.%d.key", i);
        question->sub_3ABFC0(key, values[i].name);
        sprintf(key, "attributes.%d.value", i);
        question->sub_3ABFC0(key, values[i].value);
    }
}

/* only what is given is changed */
void ClubServiceImpl::changeClan(FeslBuffer *question, __int64 clan, const char *name, const char *description, int access, int state, __int64 owner,
    NetPair *values, int numValues, const char **removed, int numRemoved)
{
    begin(question, updateClub.text);
    question->sub_3AC400("clubId", clan);
    if (name && strlen(name))
        question->sub_3ABFC0("name", name);
    if (description && strlen(description))
        question->sub_3ABFC0("description", description);
    if (access)
        question->sub_3ABE80("access", access);
    if (state)
        question->sub_3ABE80("state", state);
    if (owner)
        question->sub_3AC400("owner", owner);
    if ((unsigned int)numValues > 0)
        question->sub_3ABE80("attributes.[]", numValues);
    for (unsigned int i = 0; i < (unsigned int)numValues; i++) {
        char key[64] = "";
        sprintf(key, "attributes.%d.key", i);
        question->sub_3ABFC0(key, values[i].name);
        sprintf(key, "attributes.%d.value", i);
        question->sub_3ABFC0(key, values[i].value);
    }
    if ((unsigned int)numRemoved > 0)
        question->sub_3ABE80("removeKeys.[]", numRemoved);
    for (unsigned int j = 0; j < (unsigned int)numRemoved; j++) {
        char key[64] = "";
        sprintf(key, "removeKeys.%d", j);
        question->sub_3ABFC0(key, removed[j]);
    }
}

void ClubServiceImpl::destroy(FeslBuffer *question, __int64 clan)
{
    begin(question, removeClub.text);
    question->sub_3AC400("clubId", clan);
}

void ClubServiceImpl::find(FeslBuffer *question, bool byName, const char *name, __int64 user, int state, int perChunk)
{
    begin(question, listClubs.text);
    question->sub_3ABF30("memberOnly", byName);
    if (name && strlen(name))
        question->sub_3ABFC0("lookupString", name);
    question->sub_3ABE80("chunkSize", perChunk);
    if (user)
        question->sub_3AC400("userId", user);
    if (state)
        question->sub_3ABE80("state", state);
}

void ClubServiceImpl::clan(FeslBuffer *question, __int64 clan)
{
    begin(question, getClub.text);
    question->sub_3AC400("clubId", clan);
}

void ClubServiceImpl::members(FeslBuffer *question, __int64 clan, int state)
{
    begin(question, getMembers.text);
    question->sub_3AC400("clubId", clan);
    if (state)
        question->sub_3ABE80("state", state);
}

FeslSender *ClubServiceImpl::sender()
{
    return getHub()->sub_3AA780();
}

const ServiceTag *ClubServiceImpl::tag(FeslBuffer *message)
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

extern "C" FeslClans *sub_3B06A0(ServiceHubImpl *hub)
{
    return new ClubServiceImpl(hub);
}
