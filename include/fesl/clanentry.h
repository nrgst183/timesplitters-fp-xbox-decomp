#ifndef FESL_CLANENTRY_H
#define FESL_CLANENTRY_H
/* clubservice.cpp: what the server says of a clan and of its members; the game reads it as well (src/a/clans.cpp). The fields have the names of the values that fill them */
#include "../types.h"
#include "../fesl.h"

struct ClanEntry {
    bool sub_3AFB80(FeslBuffer *answer, int i);     /* reads Clubs.I; false when there is none */
    int  unk00[2];
    __int64 id;                 /* 0x08 ClubId */
    char name[64];              /* 0x10 */
    char description[256];      /* 0x50 */
    int  access;                /* 0x150 */
    int  state;                 /* 0x154 */
    int  userState;             /* 0x158 */
    int  unk15C;
};
ASSERT_SIZE(ClanEntry, 0x160);

/* reads the clans out of an answer */
class ClanList {
public:
    ClanList(OnlineMessage *m) { message = m; more = m->sub_3ABF70("nextChunkFlag", false); index = 0; }
    bool next(ClanEntry *out);
    OnlineMessage *message;     /* 0x00 */
    int  index;                 /* 0x04 */
    bool more;                  /* 0x08 */
};

/* a member of a clan */
struct MemberEntry {
    bool sub_3AFCF0(FeslBuffer *answer, int i);     /* reads Members.I; false when there is none */
    FeslBuffer *message;        /* 0x00 */
    char name[68];              /* 0x04 64 are read */
    __int64 id;                 /* 0x48 UserId */
    int  state;                 /* 0x50 1 to 5 */
    int  index;                 /* 0x54 its number in the answer */
    int  unk58[2];              /* 0x58 0: the next of its attributes (guess) */
};
ASSERT_SIZE(MemberEntry, 0x60);

class MemberList {
public:
    MemberList(OnlineMessage *m) { message = m; index = 0; }
    bool next(MemberEntry *out);
    OnlineMessage *message;     /* 0x00 */
    int  index;                 /* 0x04 */
};
#endif
