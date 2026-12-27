#ifndef FESL_STATENTRY_H
#define FESL_STATENTRY_H
/* rankingservice.cpp: statistics as they are sent and as the server gives them; the game uses them as well (src/a/stats.cpp) */
#include "../types.h"
#include "../fesl.h"
#include "owner.h"

struct StatEntry {              /* 0x158 */
    BlobOwner owner;            /* 0x000 .owner */
    char  name[32];             /* 0x010 .name */
    char  key[32];              /* 0x030 .key */
    float value;                /* 0x050 .value */
    char  text[256];            /* 0x054 .text */
    int   rank;                 /* 0x154 .rank */
    StatEntry() { clear(); }
    void clear() { name[0] = 0; key[0] = 0; value = 0.0f; text[0] = 0; rank = 0; }
};

/* reads the statistics in an answer, "stats.%d.value" and so on */
class StatReader {
public:
    StatReader(OnlineMessage *m) { message = m; index = 0; }
    bool next(StatEntry *entry);
    OnlineMessage *message;
    int  index;
};

/* the same for the answer with a ranking */
class RankReader {
public:
    RankReader(OnlineMessage *m) { message = m; index = 0; added = 0; }
    bool nextRanked(StatEntry *entry);
    bool nextAdded(StatEntry *entry);                           /* one more of the same player, "stats.%d.addStats.%d.value" */
    OnlineMessage *message;
    int  index, added;
};

struct StatSlot {               /* 16 bytes; cleared with memset before each query at 0x36870 */
    int   kind;
    const char *name;
    union { float f; int i; } value;
    char *text;
    StatSlot() { kind = 0; name = 0; value.f = 0.0f; text = 0; }
};
struct StatUpload { BlobOwner owner; int count; StatSlot *slots; StatUpload() { count = 0; slots = 0; } };
#endif
