/* STAND-IN, NOT A RECONSTRUCTION. Takes the place of the network library FESL 1.4 in a local build (tools/link.py): it is always "no connection, not signed in";
   only the accounts on the console are real.
   Written from what the callers in src/ do with each answer, not from the library's code; it matches nothing, is never compared and counts for nothing.
   Where an answer follows the original library, its address stands beside it. Every pointer that src/ follows without asking leads to an object whose functions do nothing. */
#include <string.h>
#include <xtl.h>
#include <xonline.h>
#include "../../src/a/engine.h"

#define CLOSED (-205)                                           /* the library's own status when it is closed by the game: 0x3AA8DA. No case of sub_37600, so it is silent */

/* ---- objects made before main (src/n/globals.cpp), all fields 0 ---- */
FeslAddressBase::FeslAddressBase() { memset((char *)this + 4, 0, 12); }                 /* 16 bytes: FeslAddress in engine.h */
FeslAddressBase::~FeslAddressBase() {}
FeslSocket::~FeslSocket() {}
void NetSocket::setListener(FeslListener *who) { listener = who; }     /* 0x3B06E0, a store and nothing else */
FeslBuffer::FeslBuffer() { memset(data, 0, sizeof(data)); }
FeslBuffer::FeslBuffer(char *buffer, int size) { memset(data, 0, sizeof(data)); if (buffer) *buffer = 0; }
void FeslBuffer::sub_3AC070() {}
FeslId::FeslId() { id = 0; }
FeslId::~FeslId() {}                                            /* empty in the original as well, folded into 0x389B0 */
OnlineObject::OnlineObject() { data = new char[256]; if (data) memset(data, 0, 256); }     /* an account: +4 its options, +8 its name; 256 bytes as in the original, 0x3AB9F0 */
OnlineObject::~OnlineObject() {}
char *OnlineObject::sub_3ABA20() { return data ? (char *)data + 8 : ""; }                  /* 0x3ABA20 */
int   OnlineObject::sub_3ABA30(char *) { return 0; }

/* ---- signing in ---- */
void FeslId::sub_3ABA60(const char *) {}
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

void FeslSender::v00() {}  void FeslSender::v04() {}  void FeslSender::v0C() {}
void FeslSender::send(FeslBuffer *question, OnlineCallback callback, int arg, int) { if (callback) callback((OnlineResult *)question, arg); }
void FeslSender::listen(const char *, OnlineCallback, int) {}
static FeslSender sender_;

/* ---- the services ---- */
#define NONE(c, f) void c::f() {}
NONE(FeslAccounts, v00) NONE(FeslAccounts, v08) NONE(FeslAccounts, v0C) NONE(FeslAccounts, v10) NONE(FeslAccounts, v14) NONE(FeslAccounts, v18) NONE(FeslAccounts, v1C)
NONE(FeslAccounts, v20) NONE(FeslAccounts, v24) NONE(FeslAccounts, v2C) NONE(FeslAccounts, v30) NONE(FeslAccounts, v34) NONE(FeslAccounts, v38) NONE(FeslAccounts, v3C)
NONE(FeslAccounts, v40) NONE(FeslAccounts, v44) NONE(FeslAccounts, v48) NONE(FeslAccounts, v4C)
FeslSender *FeslAccounts::sender() { return &sender_; }
void FeslAccounts::terms(FeslBuffer *) {}
void FeslAccounts::login(FeslBuffer *) {}
void FeslAccounts::add(FeslBuffer *, bool, bool) {}
static void *listener_;                                         /* the game's object at 0x4C02CC; the first place of its table is 0x37600 */
void FeslAccounts::sub_3AE450(FeslStateListener *who, int) { listener_ = who; }

void FeslBlobs::v00(int) {}
NONE(FeslBlobs, v08) NONE(FeslBlobs, v14) NONE(FeslBlobs, v18) NONE(FeslBlobs, v20)
FeslSender *FeslBlobs::sender() { return &sender_; }
void FeslBlobs::add(FeslBuffer *, BlobOwner *, int, void *, int, BlobInfo *) {}
void FeslBlobs::remove(FeslBuffer *, __int64) {}
void FeslBlobs::rate(FeslBuffer *, __int64, int) {}
void FeslBlobs::fetch(FeslBuffer *, __int64) {}
void FeslBlobs::v28(FeslBuffer *, int, int, int, int, int, int, BlobQuery *) {}
void FeslBlobs::v2C(FeslBuffer *, int, int, int, int, int, int, BlobQuery *) {}
void FeslBlobs::v30(FeslBuffer *, int, int, int, int, int, int, BlobQuery *) {}

NONE(FeslStats, v00) NONE(FeslStats, v08) NONE(FeslStats, v0C) NONE(FeslStats, v10) NONE(FeslStats, v14) NONE(FeslStats, v18) NONE(FeslStats, v20) NONE(FeslStats, v28)
FeslSender *FeslStats::sender() { return &sender_; }
void FeslStats::put(FeslBuffer *, int, StatUpload *, int) {}
void FeslStats::ask(FeslBuffer *, BlobOwner *, const char **, int, int, int) {}
void FeslStats::rank(FeslBuffer *, const char *, int, int, int, int, int, const char **, int) {}

NONE(FeslFriends, v00) NONE(FeslFriends, v08) NONE(FeslFriends, v0C) NONE(FeslFriends, v1C) NONE(FeslFriends, v20) NONE(FeslFriends, v34) NONE(FeslFriends, v38)
NONE(FeslFriends, v54) NONE(FeslFriends, v5C) NONE(FeslFriends, v60)
FeslSender *FeslFriends::sender() { return &sender_; }
void FeslFriends::login(FeslBuffer *, const char *, const char *, const char *, const char *, const char *) {}
void FeslFriends::leave(FeslBuffer *) {}
void FeslFriends::sub_3AE450(FeslStateListener *, int) {}
void FeslFriends::v18(FeslBuffer *, const char *, int, int, int, int) {}
void FeslFriends::show(FeslBuffer *, int, int, const char *, const char *, int, int, const char *, int, const char *) {}
void FeslFriends::add(FeslBuffer *, int, const char *, int, int, int, int) {}
void FeslFriends::ask(FeslBuffer *, const char *, int, int, int) {}
void FeslFriends::answer(FeslBuffer *, const char *, int, int) {}
void FeslFriends::take(FeslBuffer *, int, const char *, int, int, int) {}
void FeslFriends::remove(FeslBuffer *, const char *, int, int) {}
void FeslFriends::list(FeslBuffer *, int, int, int, int, int) {}
void FeslFriends::invite(FeslBuffer *, const char *, int, int, const char *) {}
void FeslFriends::answerInvite(FeslBuffer *, const char *, int) {}
void FeslFriends::cancelInvite(FeslBuffer *, const char *, const char *) {}
void FeslFriends::message(FeslBuffer *, int, const char *, const char *, const char *, int) {}
void FeslFriends::pong(FeslBuffer *, const char *, int) {}

NONE(FeslFeedback, v00) NONE(FeslFeedback, v08)
FeslSender *FeslFeedback::sender() { return &sender_; }
void FeslFeedback::byName(FeslBuffer *, int, char **, int, __int64, int, int, int, int, int) {}
void FeslFeedback::byNumber(FeslBuffer *, int, __int64 *, int, __int64, int, int, int, int, int) {}

NONE(FeslClans, v00) NONE(FeslClans, v08) NONE(FeslClans, v1C) NONE(FeslClans, v20)
FeslSender *FeslClans::sender() { return &sender_; }
void FeslClans::create(FeslBuffer *, const char *, const char *, int, int, int, int) {}
void FeslClans::add(FeslBuffer *, __int64, __int64, int, int) {}
void FeslClans::setState(FeslBuffer *, __int64, __int64, int) {}
void FeslClans::remove(FeslBuffer *, __int64, __int64) {}
void FeslClans::destroy(FeslBuffer *, __int64) {}
void FeslClans::find(FeslBuffer *, bool, const char *, __int64, int, int) {}
void FeslClans::v2C(FeslBuffer *, __int64) {}
void FeslClans::v30(FeslBuffer *, __int64, int) {}

NONE(FeslPages, v00) NONE(FeslPages, v08)
FeslSender *FeslPages::sender() { return &sender_; }
void FeslPages::more(FeslBuffer *) {}
void FeslPages::end(FeslBuffer *) {}

/* ---- matches: no room, no match, and no callback, so the driver of src/h/network.c stays at "not opened yet" ---- */
NONE(NetEngine, v00) NONE(NetEngine, v28) NONE(NetEngine, v2C) NONE(NetEngine, v30) NONE(NetEngine, v34) NONE(NetEngine, v38) NONE(NetEngine, v3C) NONE(NetEngine, v40) NONE(NetEngine, v44)
NONE(NetEngine, publish) NONE(NetEngine, v6C)
void NetEngine::v04(EngineListener *) {}
void NetEngine::v08(int) {}
void NetEngine::v0C(int *, int) {}
void NetEngine::v10(int *, int) {}
void NetEngine::v14(int *, int) {}
void NetEngine::v18(int, int, NetSocket *) {}
void NetEngine::v1C(char *, char *) {}
bool NetEngine::v20() { return false; }
bool NetEngine::v24() { return false; }
void NetEngine::v48(int, int, int, int, int, int, int, int, int, int, int, int) {}
int  NetEngine::numLobbies() { return 0; }
NetLobby *NetEngine::lobby(int) { return 0; }
NetLobby *NetEngine::lobbyById(int) { return 0; }
void NetEngine::join(int, int) {}
void NetEngine::leave(int, int) {}
NetSettingsList *NetEngine::settings() { return 0; }
void NetEngine::create(EngineId, int, char *, char *, int, int, int, int, int, int, int, int, int) {}
void NetEngine::v70(int, int, int) {}
void NetEngine::v74(int, char *) {}
void NetEngine::v78(EngineId) {}

NONE(FeslListener, v00)
bool FeslListener::wants(FeslAddress *, char *, int) { return false; }  /* no packet is the library's */
void FeslListener::take(FeslAddress *, char *, int) {}

static FeslAccounts accounts_;  static FeslBlobs blobs_;  static FeslStats stats_;  static FeslFriends friends_;  static FeslFeedback feedback_;
static FeslClans clans_;        static FeslPages pages_;  static NetEngine engine_; static FeslListener packets_;

/* ---- the library itself ---- */
FeslAccounts *FeslCore::sub_3AA640() { return &accounts_; }
FeslBlobs    *FeslCore::sub_3AA5B0() { return &blobs_; }
FeslPages    *FeslCore::sub_3AA5F0() { return &pages_; }
FeslStats    *FeslCore::sub_3AA6C0() { return &stats_; }
FeslFeedback *FeslCore::sub_3AA680() { return &feedback_; }
FeslClans    *FeslCore::sub_3AA700() { return &clans_; }
FeslFriends  *FeslCore::sub_3AB2B0() { return &friends_; }
NetEngine    *FeslCore::sub_3AA740() { return &engine_; }
FeslListener *FeslCore::sub_3AAC70() { return &packets_; }
void FeslCore::sub_3AB510() {}
void FeslCore::sub_3AAC20(const char *) {}
void FeslCore::sub_3AB480(int) {}
int  FeslCore::sub_3AADE0() { return 0; }
/* closing tells the game's listener event 0 (0x3AA86A): sub_371D0 waits for it without an end once somebody has tried to sign in */
void FeslCore::sub_3AAB10()
{
    int status = CLOSED;
    if (listener_)
        (*(void (__stdcall **)(int, int, int *))*(void **)listener_)(0, 0, &status);
}

static FeslCore core_;
extern "C" {
void __stdcall sub_3C4720(int) {}                               /* does nothing in the original either (ret 4); stands in the tables of functions at 0x476710 and 0x476AE0 */
FeslCore *sub_3AB990(void) { return running_; }
void sub_3AB8F0(const char *, const char *, char *, const char *, int, int) { running_ = &core_; asked_ = false; count_ = true; }
void sub_3AB9A0(void) { running_ = 0; listener_ = 0; }
void sub_3ABC80(void) {}
void sub_3ABD10(void *(*)(unsigned int, int), void (*)(void *)) {}
}

void FeslLog::listen(int, void (*)(int)) {}
void FeslLog::v04() {}
void FeslLog::print(int, const char *, ...) {}
void FeslLog::failed(const char *, const char *, int) {}
void FeslClock::v00() {}

void FeslClock::wait(int milliseconds) { Sleep(milliseconds); }
static FeslLog log_;
static FeslClock clock_;
extern "C" FeslLog *sub_3AA340(void) { return &log_; }          /* asked for before the library runs as well: src/a/account.cpp, sub_32080 */
extern "C" FeslClock *sub_3ABD20(void) { return &clock_; }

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
    void sub_3ACB30(int); void sub_3ACB40(int); int data[12]; };
BlobQuery::BlobQuery() { memset(data, 0, sizeof(data)); }
void BlobQuery::setKind(int) {}
void BlobQuery::setOwner(BlobOwner *) {}
void BlobQuery::setName(const char *) {}
void BlobQuery::setMaxSize(int) {}
void BlobQuery::setPairs(Filter *, int) {}
void BlobQuery::sub_3ACB30(int) {}
void BlobQuery::sub_3ACB40(int) {}

class BlobEntry { public: BlobEntry(); bool pair(char *, int, char *, int); };
BlobEntry::BlobEntry() {}                                       /* its fields are read only after next() was true */
bool BlobEntry::pair(char *, int, char *, int) { return false; }
class BlobList { public: BlobList(OnlineMessage *); bool next(BlobEntry *); int data[3]; };
BlobList::BlobList(OnlineMessage *) { memset(data, 0, sizeof(data)); }
bool BlobList::next(BlobEntry *) { return false; }
class BlobData { public: BlobData(OnlineMessage *); void copy(void *, int); int data[6]; };     /* the fifth is the size */
BlobData::BlobData(OnlineMessage *) { memset(data, 0, sizeof(data)); }
void BlobData::copy(void *, int) {}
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
