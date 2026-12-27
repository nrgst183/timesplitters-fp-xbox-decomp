/* STAND-IN, NOT A RECONSTRUCTION. Takes the place of the network library FESL 1.4 in a local build (tools/link.py): it is always "no connection, not signed in";
   only the accounts on the console are real.
   Written from what the callers in src/ do with each answer, not from the library's code; it matches nothing, is never compared and counts for nothing.
   Where an answer follows the original library, its address stands beside it. Every pointer that src/ follows without asking leads to an object whose functions do nothing. */
#include <string.h>
#include <xtl.h>
#include <xonline.h>
#include "../../src/a/engine.h"
#include "fesl/blobentry.h"

#define CLOSED (-205)                                           /* the library's own status when it is closed by the game: 0x3AA8DA. No case of sub_37600, so it is silent */

/* ---- objects made before main (src/n/globals.cpp), all fields 0 ---- */
FeslAddressBase::FeslAddressBase() { ip = 0; port = 0; type = 0; }
FeslAddressBase::~FeslAddressBase() {}
FeslSocket::~FeslSocket() {}
void NetSocket::setListener(FeslListener *who) { listener = who; }     /* 0x3B06E0, a store and nothing else */
FeslBuffer::FeslBuffer() { text = 0; size = 0; pieces = 0; kind = 0; flags = 0; error = 0; question = 0; state = 0; plain = false; }
FeslBuffer::FeslBuffer(char *buffer, int) { text = 0; size = 0; pieces = 0; kind = 0; flags = 0; error = 0; question = 0; state = 0; plain = false; if (buffer) *buffer = 0; }
void FeslBuffer::sub_3AC070() {}
FeslId::FeslId() { id = 0; }
FeslId::~FeslId() {}                                            /* empty in the original as well, folded into 0x389B0 */
OnlineObject::OnlineObject() { data = new char[256]; if (data) memset(data, 0, 256); }     /* an account: +4 its options, +8 its name; 256 bytes as in the original, 0x3AB9F0 */
OnlineObject::~OnlineObject() {}
char *OnlineObject::sub_3ABA20() { return data ? (char *)data + 8 : ""; }                  /* 0x3ABA20 */
void  OnlineObject::sub_3ABA30(char *) {}

/* ---- signing in ---- */
int  FeslId::sub_3ABA60(const char *) { return 0; }
void FeslId::sub_3ABA70(int) {}
void FeslId::sub_3ABA90(int) {}
void FeslId::sub_3ABB50() {}
/* the accounts on the console and its memory units, asked of the XDK, which needs no network for it. The answers are the original's (0x3ABAA0, 0x3B5670): how many there are, 0 as well;
   -1 nothing was put in or pulled out since the last count; -2 a memory unit is still being looked at; -3 they cannot be read. The original keeps XOnline running from the start of the
   library to its end; here it runs only for the question, as in sub_32030, so that nothing else of the offline program changes */
static FeslCore *running_;                                      /* 0 until the library is started, as in the original (0x771C58) */
static bool asked_, count_;                                     /* the memory units were asked for before; the accounts have to be counted (again) */
int FeslId::sub_3ABAA0(int, OnlineObject *out, int max)
{
    static XONLINE_USER users[XONLINE_MAX_STORED_ONLINE_USERS];
    DWORD in, gone, n = 0;
    HRESULT result;

    if (max <= 0 || !out || !running_)
        return -3;
    if (!asked_) {
        XGetDevices(XDEVICE_TYPE_MEMORY_UNIT);
        asked_ = true;
    } else if (XGetDeviceChanges(XDEVICE_TYPE_MEMORY_UNIT, &in, &gone)) {
        count_ = true;
    }
    if (!count_)
        return -1;
    if (XGetDeviceEnumerationStatus() == XDEVICE_ENUMERATION_BUSY)
        return -2;
    result = XOnlineStartup(0);
    if (FAILED(result))
        return -3;
    result = XOnlineGetUsers(users, &n);
    XOnlineCleanup();
    if (FAILED(result))
        return -3;
    for (int i = 0; i < (int)n && i < max; i++) {
        char *account = (char *)out[i].data;
        if (!account)
            continue;
        memset(account, 0, 256);
        *(DWORD *)(account + 4) = users[i].dwUserOptions;
        strcpy(account + 8, users[i].szGamertag);
    }
    count_ = false;
    return n;
}
int  FeslId::sub_3ABB30(OnlineObject *, const char *) { return -1; }    /* no connection: 0x3B57C8; sub_31CC0 then gives text 177 and nothing is asked any more */
int  FeslId::sub_3ABB60(int, int, int) { return 0; }                    /* 'open', 'conn', 'onln': not open, no step, not on line */

/* ---- a question gets an error for an answer at once, so that nobody waits; none is asked before signing in ---- */
bool    OnlineResult::sub_3ABE60() { return true; }
int     OnlineResult::sub_3BE4D0() { return CLOSED; }
bool    OnlineMessage::sub_3AC030(char *, char *out, int size) { if (size > 0) *out = 0; return false; }
int     OnlineMessage::sub_3ABEB0(char *, int other) { return other; }
__int64 OnlineMessage::sub_3ABEE0(char *, __int64 other) { return other; }
bool    OnlineMessage::sub_3ABF70(char *, bool other) { return other; }

FeslSender::~FeslSender() {}
class OfflineSender : public FeslSender {
public:
    virtual void block(FeslBuffer *, FeslBuffer *, int) {}
    virtual void send(FeslBuffer *question, OnlineCallback callback, int arg, int) { question->error = CLOSED; if (callback) callback((OnlineResult *)question, arg); }   /* 0x24: where the library's own readers look for it */
    virtual int  reply(FeslBuffer *) { return CLOSED; }
    virtual void listen(const ServiceTag *, OnlineCallback, int) {}
    virtual void giveUp(int) {}
};
/* made at the first call: the list of what runs before main holds the original's functions and none of the stand-in's (tools/linkaudit.py) */
static FeslSender *offlineSender(void) { static OfflineSender one; return &one; }

/* ---- the services ---- */
FeslService::~FeslService() {}

class OfflineAccounts : public FeslAccounts {
public:
    virtual FeslSender *sender() { return offlineSender(); }
    virtual const ServiceTag *tag(FeslBuffer *) { return 0; }
    virtual void loginByName(FeslBuffer *, const char *, const char *, bool, const char *) {}
    virtual void addAccount(FeslBuffer *, const char *, const char *, const char *, int, int, int, const char *, const char *, bool, bool) {}
    virtual void addSubAccount(FeslBuffer *, const char *) {}
    virtual void disableSubAccount(FeslBuffer *, const char *) {}
    virtual void sendAccountName(FeslBuffer *, const char *) {}
    virtual void sendPassword(FeslBuffer *, const char *) {}
    virtual void countries(FeslBuffer *) {}
    virtual void terms(FeslBuffer *) {}
    virtual void suggestNames(FeslBuffer *, const char *, const char **, int, int) {}
    virtual void suggestSubNames(FeslBuffer *, const char *, const char **, int, int) {}
    virtual void registerGame(FeslBuffer *, const char *, const char *, const char *, const char *, const char *, const char *) {}
    virtual void changePassword(FeslBuffer *, const char *, const char *) {}
    virtual void loginSubAccount(FeslBuffer *, const char *) {}
    virtual void account(FeslBuffer *) {}
    virtual void subAccounts(FeslBuffer *) {}
    virtual void updateAccount(FeslBuffer *, const char *, const char *, const char *, bool, bool) {}
    virtual void gameSpyPreAuth(FeslBuffer *) {}
    virtual void login(FeslBuffer *) {}
    virtual void add(FeslBuffer *, bool, bool) {}
};

class OfflineBlobs : public FeslBlobs {
public:
    virtual FeslSender *sender() { return offlineSender(); }
    virtual const ServiceTag *tag(FeslBuffer *) { return 0; }
    virtual void add(FeslBuffer *, struct BlobOwner *, int, void *, int, class BlobInfo *) {}
    virtual void remove(FeslBuffer *, __int64) {}
    virtual void change(FeslBuffer *, __int64, bool, const char **, int, BlobInfo *) {}
    virtual void replace(FeslBuffer *, __int64, void *, int, const char *) {}
    virtual void rate(FeslBuffer *, __int64, int) {}
    virtual void info(FeslBuffer *, __int64) {}
    virtual void fetch(FeslBuffer *, __int64) {}
    virtual void search(FeslBuffer *, int, int, int, int, int, int, class BlobQuery *) {}
    virtual void topRatings(FeslBuffer *, int, int, int, int, int, int, BlobQuery *) {}
    virtual void topDownloads(FeslBuffer *, int, int, int, int, int, int, BlobQuery *) {}
};

class OfflineStats : public FeslStats {
public:
    virtual FeslSender *sender() { return offlineSender(); }
    virtual const ServiceTag *tag(FeslBuffer *) { return 0; }
    virtual void sessionId(FeslBuffer *, int) {}
    virtual void startReport(FeslBuffer *, const char *) {}
    virtual void endReport(FeslBuffer *, const char *) {}
    virtual void addGameInfo(FeslBuffer *, const char *, const char *, const char *) {}
    virtual void put(FeslBuffer *, const char *, struct StatUpload *, int) {}
    virtual void get(FeslBuffer *, struct BlobOwner *, const char **, int, int, int) {}
    virtual void ask(FeslBuffer *, BlobOwner *, const char **, int, int, int) {}
    virtual void top(FeslBuffer *, const char *, int, int, int, int, int) {}
    virtual void rank(FeslBuffer *, const char *, int, int, int, int, int, const char **, int) {}
    virtual void dates(FeslBuffer *, const char *, int) {}
};

class OfflineFriends : public FeslFriends {
public:
    virtual FeslSender *sender() { return offlineSender(); }
    virtual const ServiceTag *tag(FeslBuffer *) { return 0; }
    virtual void loginName(FeslBuffer *, const char *, const char *, const char *, const char *, const char *, const char *) {}
    virtual void login(FeslBuffer *, const char *, const char *, const char *, const char *, const char *) {}
    virtual void leave(FeslBuffer *) {}
    virtual void find(FeslBuffer *, const char *, const char *, const char *, bool, int) {}
    virtual void addPresence(FeslBuffer *, const char *) {}
    virtual void removePresence(FeslBuffer *, const char *) {}
    virtual void show(FeslBuffer *, const char *, int, const char *, const char *, int, const char *, const char *, int, const char *) {}
    virtual void add(FeslBuffer *, int, const char *, const char *, const char *, bool, int) {}
    virtual void ask(FeslBuffer *, const char *, const char *, const char *, bool) {}
    virtual void answer(FeslBuffer *, const char *, int, bool) {}
    virtual void change(FeslBuffer *, const char *, const char *, const char *) {}
    virtual void tickle(FeslBuffer *, const char *) {}
    virtual void take(FeslBuffer *, int, const char *, const char *, const char *, bool) {}
    virtual void remove(FeslBuffer *, const char *, const char *, const char *) {}
    virtual void list(FeslBuffer *, int, const char *, const char *, bool, bool) {}
    virtual void invite(FeslBuffer *, const char *, const char *, int, const char *) {}
    virtual void answerInvite(FeslBuffer *, const char *, int) {}
    virtual void cancelInvite(FeslBuffer *, const char *, const char *) {}
    virtual void send(FeslBuffer *, int, const char *, const char *, const char *, int) {}
    virtual void message(FeslBuffer *, int, const char *, const char *, const char *, int) {}
    virtual void setMail(FeslBuffer *, const char *, bool) {}
    virtual void getMail(FeslBuffer *) {}
    virtual void pong(FeslBuffer *, char *, int) {}
    virtual void v68(const char *) {}
};

class OfflineFeedback : public FeslFeedback {
public:
    virtual FeslSender *sender() { return offlineSender(); }
    virtual const ServiceTag *tag(FeslBuffer *) { return 0; }
    virtual void byName(FeslBuffer *, int, char **, int, __int64, const char *, int, struct ChatLine *, int, const char *) {}
    virtual void byNumber(FeslBuffer *, int, __int64 *, int, __int64, const char *, int, ChatLine *, int, const char *) {}
    virtual void reputation(FeslBuffer *, __int64 *, int) {}
};

class OfflineClans : public FeslClans {
public:
    virtual FeslSender *sender() { return offlineSender(); }
    virtual const ServiceTag *tag(FeslBuffer *) { return 0; }
    virtual void create(FeslBuffer *, const char *, const char *, int, int, struct NetPair *, int) {}
    virtual void add(FeslBuffer *, __int64, __int64, NetPair *, int) {}
    virtual void setState(FeslBuffer *, __int64, __int64, int) {}
    virtual void remove(FeslBuffer *, __int64, __int64) {}
    virtual void change(FeslBuffer *, __int64, __int64, NetPair *, int) {}
    virtual void changeClan(FeslBuffer *, __int64, const char *, const char *, int, int, __int64, NetPair *, int, const char **, int) {}
    virtual void destroy(FeslBuffer *, __int64) {}
    virtual void find(FeslBuffer *, bool, const char *, __int64, int, int) {}
    virtual void clan(FeslBuffer *, __int64) {}
    virtual void members(FeslBuffer *, __int64, int) {}
};

class OfflinePages : public FeslPages {
public:
    virtual FeslSender *sender() { return offlineSender(); }
    virtual const ServiceTag *tag(FeslBuffer *) { return 0; }
    virtual void more(FeslBuffer *) {}
    virtual void end(FeslBuffer *) {}
};

/* ---- matches: no room, no match, and no callback, so the driver of src/h/network.c stays at "not opened yet" ---- */
class OfflineEngine : public NetEngine {
public:
    virtual void setListener(EngineListener *) {}
    virtual void setPort(int) {}
    virtual void setMatchNames(const char **, int) {}
    virtual void setStatusNames(const char **, int) {}
    virtual void setPlayerNames(const char **, int) {}
    virtual void start(bool, bool, NetSocket *) {}
    virtual void login(char *, char *) {}
    virtual bool online() { return false; }
    virtual bool signedIn() { return false; }
    virtual bool localOnline() { return false; }
    virtual bool localSignedIn() { return false; }
    virtual void clearRegions() {}
    virtual void askRegions() {}
    virtual int  numRegions() { return 0; }
    virtual NetRegion *region(int) { return 0; }
    virtual NetRegion *regionById(int) { return 0; }
    virtual void clearLobbies() {}
    virtual void askLobbies(bool, bool, bool, int, NetPair *, int, const char *, const char *, __int64 *, int, const char **, int) {}
    virtual int  numLobbies() { return 0; }
    virtual NetLobby *lobby(int) { return 0; }
    virtual NetLobby *lobbyById(int) { return 0; }
    virtual void join(int, int) {}
    virtual void leave(int, int) {}
    virtual NetSettingsList *settings() { return 0; }
    virtual void create(EngineId, int, char *, char *, NetPair *, int, int, bool, struct BlobOwner *, int, int, const char *, const char *) {}
    virtual void publish() {}
    virtual void close() {}
    virtual void answer(int, bool, int) {}
    virtual void arrived(int, char *) {}
    virtual void left(EngineId) {}
    virtual void reportHost(int, int, int, const char *) {}
    virtual void report(int, int, EngineId, int, const char *) {}
    virtual void reserve(__int64 *, int, int, int) {}
    virtual void keep(int) {}
    virtual void takeOver(const char *, const char *) {}
};

class OfflineListener : public FeslListener {
public:
    virtual bool wants(FeslAddress *, char *, int) { return false; }    /* no packet is the library's */
    virtual bool take(FeslAddress *, char *, int) { return false; }
};

/* as offlineSender() */
static OfflineAccounts *accounts(void) { static OfflineAccounts one; return &one; }
static OfflineBlobs *blobs(void) { static OfflineBlobs one; return &one; }
static OfflineStats *stats(void) { static OfflineStats one; return &one; }
static OfflineFriends *friends(void) { static OfflineFriends one; return &one; }
static OfflineFeedback *feedback(void) { static OfflineFeedback one; return &one; }
static OfflineClans *clans(void) { static OfflineClans one; return &one; }
static OfflinePages *pages(void) { static OfflinePages one; return &one; }
static OfflineListener *packets(void) { static OfflineListener one; return &one; }
static NetEngine *engine(void) { static OfflineEngine one; return &one; }        /* as offlineSender() */

static void *listener_;                                         /* the game's object at 0x4C02CC; the first place of its table is 0x37600 */
void FeslService::sub_3AE450(FeslStateListener *who, int) { if (this == accounts()) listener_ = who; }     /* who listens to the friends is never told anything */

/* ---- the library itself ---- */
FeslAccounts *FeslCore::sub_3AA640() { return accounts(); }
FeslBlobs    *FeslCore::sub_3AA5B0() { return blobs(); }
FeslPages    *FeslCore::sub_3AA5F0() { return pages(); }
FeslStats    *FeslCore::sub_3AA6C0() { return stats(); }
FeslFeedback *FeslCore::sub_3AA680() { return feedback(); }
FeslClans    *FeslCore::sub_3AA700() { return clans(); }
FeslFriends  *FeslCore::sub_3AB2B0() { return friends(); }
NetEngine    *FeslCore::sub_3AA740() { return engine(); }
FeslListener *FeslCore::sub_3AAC70() { return packets(); }
void FeslCore::sub_3AB510() {}
void FeslCore::sub_3AAC20(const char *) {}
void FeslCore::sub_3AB480(int) {}
void FeslCore::sub_3AADE0() {}
/* closing tells the game's listener event 0 (0x3AA86A): sub_371D0 waits for it without an end once somebody has tried to sign in */
void FeslCore::sub_3AAB10()
{
    int status = CLOSED;
    if (listener_)
        (*(void (__stdcall **)(int, int, int *))*(void **)listener_)(0, 0, &status);
}

static FeslCore *core(void) { static FeslCore one; return &one; }    /* the same */
extern "C" {
void __stdcall sub_3C4720(int) {}                               /* does nothing in the original either (ret 4); stands in the tables of functions at 0x476710 and 0x476AE0 */
FeslCore *sub_3AB990(void) { return running_; }
void sub_3AB8F0(const char *, const char *, char *, const char *, int, int) { running_ = core(); asked_ = false; count_ = true; }
void sub_3AB9A0(void) { running_ = 0; listener_ = 0; }
void sub_3ABC80(void) {}
void sub_3ABD10(void *(*)(unsigned int, int), void (*)(void *)) {}
}

class OfflineLog : public FeslLog {
public:
    virtual void listen(int, void (*)(int)) {}
    virtual void v04(const char *) {}
    virtual void print(int, const char *, ...) {}
    virtual int  failed(const char *, const char *, int) { return 0; }
    virtual int  error(int, const char *, const char *, int) { return 0; }
};
FeslClock::FeslClock() {}
FeslClock::~FeslClock() {}
class OfflineClock : public FeslClock {
public:
    virtual void wait(int milliseconds) { Sleep(milliseconds); }
    virtual unsigned int now() { return GetTickCount(); }
    virtual void lock() {}
    virtual void unlock() {}
};
extern "C" FeslLog *sub_3AA340(void) { static OfflineLog one; return &one; }          /* asked for before the library runs as well: src/a/account.cpp, sub_32080 */
extern "C" FeslClock *sub_3ABD20(void) { static OfflineClock one; return &one; }

/* ---- readers of answers, declared in the .cpp files of src/a that use them; here only as much as their names need. No answer ever has an entry ---- */
class BlobInfo { public: BlobInfo(); void setKind(int); void setAuthor(const char *); void setName(const char *); void setVersion(const char *); void setText(const char *);
    void setLanguage(const char *); void setUnk(const char *); void setPairs(NetPair *, int); int data[12]; };
BlobInfo::BlobInfo() { memset(data, 0, sizeof(data)); }
void BlobInfo::setKind(int) {}
void BlobInfo::setAuthor(const char *) {}
void BlobInfo::setName(const char *) {}
void BlobInfo::setVersion(const char *) {}
void BlobInfo::setText(const char *) {}
void BlobInfo::setLanguage(const char *) {}
void BlobInfo::setUnk(const char *) {}
void BlobInfo::setPairs(NetPair *, int) {}

class BlobQuery { public: BlobQuery(); void setKind(int); void setOwner(BlobOwner *); void setName(const char *); void setMaxSize(int); void setPairs(struct Filter *, int);
    void sub_3ACB30(bool); void sub_3ACB40(bool); int data[12]; };
BlobQuery::BlobQuery() { memset(data, 0, sizeof(data)); }
void BlobQuery::setKind(int) {}
void BlobQuery::setOwner(BlobOwner *) {}
void BlobQuery::setName(const char *) {}
void BlobQuery::setMaxSize(int) {}
void BlobQuery::setPairs(Filter *, int) {}
void BlobQuery::sub_3ACB30(bool) {}
void BlobQuery::sub_3ACB40(bool) {}

FeslDate::FeslDate() { month = 1; day = 0; year = 1900; }
BlobEntry::BlobEntry() {}                                       /* its fields are read only after next() was true */
bool BlobEntry::pair(char *, int, char *, int) { return false; }
BlobList::BlobList(OnlineMessage *) { message = 0; index = 0; more = false; }
bool BlobList::next(BlobEntry *) { return false; }
class BlobData { public: BlobData(OnlineMessage *); bool copy(void *, int); int data[6]; };     /* the fifth is the size */
BlobData::BlobData(OnlineMessage *) { memset(data, 0, sizeof(data)); }
bool BlobData::copy(void *, int) { return false; }
class StatReader { public: bool next(struct StatEntry *); };
bool StatReader::next(StatEntry *) { return false; }
class RankReader { public: bool nextRanked(StatEntry *); bool nextAdded(StatEntry *); };
bool RankReader::nextRanked(StatEntry *) { return false; }
bool RankReader::nextAdded(StatEntry *) { return false; }
class ErrorReader { public: bool next(char *, int *, int); };
bool ErrorReader::next(char *, int *, int) { return false; }
class ClanList { public: bool next(struct ClanEntry *); };
bool ClanList::next(ClanEntry *) { return false; }
class MemberList { public: bool next(struct MemberEntry *); };
bool MemberList::next(MemberEntry *) { return false; }
