/* 0x0366B0-0x036FB8: statistics on the server: sending ours, asking for some of a player, and rankings */
#include <string.h>
#include <stdio.h>
#include <xtl.h>
#include "engine.h"

struct StatEntry {              /* 0x158 */
    BlobOwner owner;            /* 0x000 .owner */
    char  name[32];             /* 0x010 .name */
    char  key[32];              /* 0x030 .key */
    float value;                /* 0x050 .value */
    char  text[256];            /* 0x054 .text */
    int   rank;                 /* 0x154 .rank */
    StatEntry() { name[0] = 0; key[0] = 0; value = 0.0f; text[0] = 0; rank = 0; }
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

extern "C" {
#include "net.h"
#include "../h/online.h"

int  sub_35EAE0(int stat);                      /* 1 to 3: a number with a fraction */
int  sub_35EAB0(int stat);                      /* it belongs to the clan (guess) */

struct StatSlot { int kind; const char *name; union { float f; int i; } value; char *text; };       /* 16 bytes, as in src/n/globals.cpp */
struct StatUpload { BlobOwner owner; int count; StatSlot *slots; StatUpload() { count = 0; slots = 0; } };

static int dword_4C0278 = 1, dword_68BAA0;      /* ours are being sent */
static int dword_4C027C = 1;                    /* 1 = asked, 0 = answered */
extern const char *dword_4BFD00[350];           /* names of the statistics */
static int dword_4C02C0 = -1, dword_4C02C4 = 1; /* what the ranking is of; 1 = asked */
static StatRow dword_68A958[16];                /* the answer; how many */
static int dword_68B1D8, dword_68B1DC;          /* 0x68B1DC: the last one asked for */
static StatRow dword_68B1E0[16];                /* the ranking */
static int dword_68BB6C;
static char dword_68BAA8[16][12];               /* what was asked for */
static const char *dword_4C0280[16] = {         /* its rows, as the library wants them */
    dword_68BAA8[0], dword_68BAA8[1], dword_68BAA8[2], dword_68BAA8[3], dword_68BAA8[4], dword_68BAA8[5], dword_68BAA8[6], dword_68BAA8[7],
    dword_68BAA8[8], dword_68BAA8[9], dword_68BAA8[10], dword_68BAA8[11], dword_68BAA8[12], dword_68BAA8[13], dword_68BAA8[14], dword_68BAA8[15]
};
static int dword_68BB68;
extern StatSlot data_68BB70[25];
extern BlobOwner data_68BD00;                   /* the clan, and we */
extern struct { __int64 dword_68BD10; int dword_68BD18; } data_68BD10;
extern FeslCore *dword_68C530;
extern FeslBuffer data_68C53C, data_68C5A4;
extern __int64 data_68C5E8;

void sub_366B0(void)
{
    data_68BD10.dword_68BD18 = 1;
    data_68BD10.dword_68BD10 = data_68C5E8;
}

void sub_366E0(void) { dword_4C0278 = 0; dword_68BAA0 = 0; }
int  sub_366F0(void) { return dword_4C0278; }

/* the answer, in the order in which it was asked for */
int sub_36700(int *count, StatRow *rows)
{
    int i, j;

    if (!dword_4C027C) {
        for (i = 0; i < dword_68BB68; i++) {
            for (j = 0; j < dword_68B1D8; j++) {
                if (strcmp(dword_4BFD00[dword_68A958[j].stat], dword_68BAA8[i]) == 0) {
                    rows[i] = dword_68A958[j];
                    goto next;
                }
            }
            memset(&rows[i], 0, sizeof(rows[i]));
next:       ;
        }
        *count = count ? dword_68BB68 : 0;
    }
    return dword_4C027C;
}

int  sub_36800(int a) { return a >= 43 && a <= 65; }

int sub_36820(int, StatRow *rows, int, int *count)
{
    if (!dword_4C02C4) {
        int n = dword_68BB6C;
        if (*count < n)
            n = *count;
        memcpy(rows, dword_68B1E0, n * sizeof(StatRow));
        *count = n;
    }
    return dword_4C02C4;
}

/* send some of ours */
void sub_36870(int count, StatBatch *batch)
{
    int i, n = 0;
    StatUpload upload;

    memset(data_68BB70, 0, sizeof(data_68BB70));
    dword_4C0278 = 1;
    dword_68BAA0 = 1;
    if (sub_35EAB0(batch->rows[0].stat)) {
        __int64 *clan = (__int64 *)sub_35DE70();         /* its number (guess) */
        if (clan) {
            data_68BD00.kind = 2;
            data_68BD00.id = *clan;
            upload.owner = data_68BD00;
        } else {
            dword_4C0278 = 0;
            dword_68BAA0 = 0;
        }
    } else {
        upload.owner = *(BlobOwner *)&data_68BD10;
    }
    for (i = 0; i < count; i++) {
        StatRow *row = &batch->rows[i];
        StatSlot *slot = &data_68BB70[i];
        switch (row->unk81) {
        case 0: slot->kind = 0; break;
        case 1: slot->kind = 1; break;
        case 2: slot->kind = 2; break;
        case 3: slot->kind = 3; break;
        }
        slot->name = dword_4BFD00[row->stat];
        if (row->type == 0 || row->type == 4)
            slot->value.f = (float)row->value.i;
        else
            slot->value.i = row->value.i;
        if (row->text[0])
            slot->text = row->text;
        n++;
    }
    upload.count = n;
    upload.slots = data_68BB70;
    dword_68C530->sub_3AA6C0()->put(&data_68C53C, 0, &upload, 1);
    dword_68C530->sub_3AA6C0()->sender()->send(&data_68C53C, (OnlineCallback)sub_366E0, 0, 10000);
}

/* some statistics of a player have arrived */
void sub_36A20(OnlineResult *r, int)
{
    StatEntry entry;
    StatReader reader(r);

    dword_4C027C = 0;
    while (reader.next(&entry)) {
        int j;
        __int64 who = entry.owner.id;
        dword_68A958[dword_68B1D8].id = *(OnlineId *)&who;      /* reads 16 bytes too many, as in the original */
        dword_68A958[dword_68B1D8].unk78 = entry.rank;
        dword_68A958[dword_68B1D8].pad82[0] = 1;
        for (j = 0; j < 350; j++) {
            if (strcmp(entry.key, dword_4BFD00[j]) == 0) {
                dword_68A958[dword_68B1D8].stat = j;
                goto found;
            }
        }
        dword_68A958[dword_68B1D8].stat = 0;
found:
        if (sub_35EAE0(dword_68B1DC) == 1 || sub_35EAE0(dword_68B1DC) == 2 || sub_35EAE0(dword_68B1DC) == 3)
            dword_68A958[dword_68B1D8].value.f = entry.value;
        else
            dword_68A958[dword_68B1D8].value.i = (int)entry.value;
        strcpy(dword_68A958[dword_68B1D8].name, entry.name);
        strcpy(dword_68A958[dword_68B1D8].text, entry.text);
        dword_68B1D8++;
    }
}

/* ask for some statistics of the player in the first row */
void sub_36C00(int count, StatRow *rows)
{
    BlobOwner owner;
    int i;

    dword_4C027C = 1;
    dword_68B1D8 = 0;
    dword_68BB68 = 0;
    memset(dword_68BAA8, 0, sizeof(dword_68BAA8));
    for (i = 0; i < count; i++) {
        StatRow *row = &rows[i];
        sprintf(dword_68BAA8[i], dword_4BFD00[row->stat]);
        dword_68B1DC = row->stat;
        row->pad82[0] = 0;
        dword_68BB68++;
    }
    if (sub_35EAB0(dword_68B1DC)) {
        owner.id = rows->xuid;
        owner.kind = 2;
    } else {
        owner.id = *(__int64 *)rows->id.unk00;
        owner.kind = 1;
    }
    dword_68C530->sub_3AA6C0()->ask(&data_68C5A4, &owner, dword_4C0280, dword_68BB68, 0, 0);
    dword_68C530->sub_3AA6C0()->sender()->send(&data_68C5A4, sub_36A20, 0, 10000);
}

/* a ranking has arrived */
void sub_36D20(OnlineResult *r, int)
{
    memset(dword_68B1E0, 0, sizeof(dword_68B1E0));
    dword_68BB6C = 0;
    StatEntry entry, added;
    RankReader reader(r);

    dword_4C02C4 = 0;
    while (reader.nextRanked(&entry)) {
        __int64 who = entry.owner.id;
        dword_68B1E0[dword_68BB6C].id = *(OnlineId *)&who;      /* reads 16 bytes too many, as in the original */
        dword_68B1E0[dword_68BB6C].unk78 = entry.rank;
        if (sub_35EAE0(dword_4C02C0) == 1 || sub_35EAE0(dword_4C02C0) == 2 || sub_35EAE0(dword_4C02C0) == 3)
            dword_68B1E0[dword_68BB6C].value.f = entry.value;
        else
            dword_68B1E0[dword_68BB6C].value.i = (int)entry.value;
        strcpy(dword_68B1E0[dword_68BB6C].name, entry.name);
        while (reader.nextAdded(&added))
            strcpy(dword_68B1E0[dword_68BB6C].text, added.text);
        dword_68BB6C++;
    }
}

/* ask for the places first to last of a ranking */
void sub_36F30(int, int first, int last, int stat)
{
    int kind;

    dword_4C02C4 = 1;
    dword_4C02C0 = stat;
    kind = sub_35EAB0(stat) ? 2 : 1;
    dword_68C530->sub_3AA6C0()->rank(&data_68C5A4, dword_4BFD00[stat], kind, first, last, 0, 0, &dword_4BFD00[stat], 1);
    dword_68C530->sub_3AA6C0()->sender()->send(&data_68C5A4, sub_36D20, 0, 10000);
}

}
