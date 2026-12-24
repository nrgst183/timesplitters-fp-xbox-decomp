/* Maps shared through the server: the list, the one chosen and its download (0x1B2820-0x1B2FEF). */
#include <stdio.h>
#include <string.h>
#include "front.h"
#include "serverMaps.h"
#include "text.h"
#include "net.h"
#include "dirBrowser.h"
#include "menucalls.h"
#include "netcalls.h"

static int       dword_756F10;                  /* the map that was chosen */
static SharedMap unk_756F18[32];
static int       dword_759D18;                  /* number of maps */
static SharedMap unk_759D20;
static MapQuery  dword_759E90;
static char      byte_759EB4;                   /* not from the server but from the player's own list (guess) */
static DirLevel *dword_759EB8;
static int       dword_759EBC;
static void     *dword_759EC0;                  /* where the download goes */
static int       dword_759EC4;                  /* a download is under way */
static int       dword_759EC8;                  /* the statistic that is shown */
DirListing dword_791D60;                  /* the listing that is built */

/* statistics by group */
extern int dword_4EA058[13], dword_4EA090[21], dword_4EA0E8[27], dword_4EA154[10], dword_4EA17C[15], dword_4EA1B8[14], dword_4EA1F0[10],
           dword_4EA218[7], dword_4EA234[10], dword_4EA25C[6], dword_4EA278[50], dword_4EA340[16], dword_4EA380[27];

/* two numbers of an entry, in the place of DirEntry.number */
#define STAT(entry)   ((entry)->stat)
#define FOLDER(entry) ((entry)->folder)

__int64 sub_37380(void);
void  sub_32F40(void *dst);
int   sub_32860(int *error, int *out);

void sub_1B2820(char own)
{
    byte_759EB4 = own;
}

int sub_1B2830(int i)
{
    if (i < dword_759D18 && i >= 0) {
        dword_756F10 = i;
        return 0;
    }
    return 1;
}

/* the map is the player's own */
int sub_1B2850(void)
{
    if (sub_37380() == unk_756F18[dword_756F10].owner)
        return 1;
    return 0;
}

int sub_1B2880(__int64 id)
{
    dword_756F10 = 0;
    unk_756F18[0].owner = 0;
    dword_759D18 = 1;
    unk_756F18[0].id = id;
    return 0;
}

__int64 sub_1B28C0(void)
{
    return unk_756F18[dword_756F10].owner;
}

/* begin the download of the map that was chosen; 1 = not possible */
int sub_1B28E0(void *dst)
{
    if (byte_759EB4 || dword_756F10 < 0 || dword_756F10 >= dword_759D18)
        return 1;
    sub_32EA0(&unk_756F18[dword_756F10].id, 0);
    dword_759EC0 = dst;
    dword_759EC4 = 1;
    return 0;
}

__int64 sub_1B2930(void)
{
    return unk_756F18[dword_756F10].id;
}

char *sub_1B2950(void)
{
    return unk_756F18[dword_756F10].name;
}

/* the same for an entry of a listing */
int sub_1B2970(DirEntry *entry, void *dst)
{
    if (!byte_759EB4) {
        if (!(entry->flags & 1)) {
            sub_32EA0(&entry->number, 0);
            dword_759EC0 = dst;
            dword_759EC4 = 1;
            return 0;
        }
        return 1;
    }
    return 0;
}

/* 0 = done or nothing to do, 1 = failed, 2 = going on */
int sub_1B29B0(float *progress)
{
    int error, size;

    if (dword_759EC4) {
        switch (sub_32F10(&size, &error)) {
        case -1:
            dword_759EC4 = 0;
            return 1;
        case 2:
            sub_35EAF0();
            sub_35EC20(0, 289, 1);
            sub_35ECC0();
            dword_759EC4 = 0;
            sub_32F40(dword_759EC0);
            break;
        default:
            *progress = 0.5f;
            return 2;
        }
    }
    return 0;
}

/* search for maps with a text in their name */
int sub_1B2A40(char *text, DirLevel *out)
{
    if (!byte_759EB4) {
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(565));
        out->count = 0;
        dword_759E90.unk00 = 0;
        dword_759E90.unk14 = 10000;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.max08 = 0x7FFFFFFF;
        dword_759E90.unk0C = 0;
        dword_759E90.unk04 = 0;
        dword_759E90.unk18 = 0;
        dword_759E90.unk1C = 0;
        memset(&unk_759D20, 0, sizeof(unk_759D20));
        if (strlen(text) < 30) {
            strcpy(unk_759D20.name, "*");
            strcat(unk_759D20.name, text);
            strcat(unk_759D20.name, "*");
        } else
            strncpy(unk_759D20.name, text, 32);
        dword_759E90.pattern = &unk_759D20;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
    }
    return 0;
}

/* has the list arrived? 0 = done, 1 = failed, 2 = not yet */
int sub_1B2B80(float *progress)
{
    int count, error;
    int more, i;
    char text[512];

    if (!byte_759EB4 && dword_759EBC) {
        more = 0;
        switch (sub_32860(&error, &count)) {
        case -1:
            dword_759EB8->count = 1;
            dword_759EB8->entry[0].type = 1;
            strcpy(dword_759EB8->entry[0].name, sub_3D7B0(7221));
            dword_759EB8->entry[0].flags = 1;
            dword_759EB8->entry[0].unk40 = 0;
            dword_759EBC = 0;
            return 1;
        case 2:
            if (count >= 32) {
                more = 1;
                count = 30;
            }
            dword_759EB8->count = count;
            dword_759D18 = count;
            if (count) {
                for (i = 0; i < count; i++) {
                    dword_759EB8->entry[i].type = 1;
                    strncpy(text, unk_756F18[i].name, 50);
                    utf8ToLatin1((unsigned char *)text, dword_759EB8->entry[i].name);
                    strncpy(text, unk_756F18[i].author, 32);
                    utf8ToLatin1((unsigned char *)text, dword_759EB8->entry[i].author);
                    strncpy(text, unk_756F18[i].text, 255);
                    utf8ToLatin1((unsigned char *)text, dword_759EB8->entry[i].text);
                    dword_759EB8->entry[i].number = unk_756F18[i].id;
                    dword_759EB8->entry[i].rating = unk_756F18[i].rating;
                    dword_759EB8->entry[i].votes = unk_756F18[i].unk144;
                    dword_759EB8->entry[i].flags = 0;
                    dword_759EB8->entry[i].flags |= (unk_756F18[i].flags & 1) << 1;
                    dword_759EB8->entry[i].flags |= (unk_756F18[i].flags & 2) << 1;
                    dword_759EB8->entry[i].flags |= (unk_756F18[i].flags & 4) << 1;
                    dword_759EB8->entry[i].unk40 = 0;
                    if (unk_756F18[i].unk148 & 1)
                        dword_759EB8->entry[i].unk40 |= 0x40;
                    if (unk_756F18[i].unk148 & 2)
                        dword_759EB8->entry[i].unk40 |= 0x20;
                    if (unk_756F18[i].unk148 & 4)
                        dword_759EB8->entry[i].unk40 |= 8;
                    if (unk_756F18[i].unk148 & 8)
                        dword_759EB8->entry[i].unk40 |= 0x8000;
                    if (unk_756F18[i].unk148 & 0x10)
                        dword_759EB8->entry[i].unk40 |= 0x10000;
                    if (unk_756F18[i].unk148 & 0x20)
                        dword_759EB8->entry[i].unk40 |= 0x20000;
                    if (unk_756F18[i].unk148 & 0x40)
                        dword_759EB8->entry[i].unk40 |= 0x800;
                    if (unk_756F18[i].unk148 & 0x200)
                        dword_759EB8->entry[i].unk40 |= 4;
                    if (unk_756F18[i].flags & 4)
                        dword_759EB8->entry[i].unk40 |= 0x10;
                }
                if (more == 1) {
                    dword_759EB8->count = count + 1;
                    dword_759EB8->entry[count].type = 2;
                    strcpy(dword_759EB8->entry[i].name, "...");
                }
            } else {
                dword_759EB8->count = 1;
                dword_759EB8->entry[0].type = 1;
                strcpy(dword_759EB8->entry[0].name, sub_3D7B0(7221));
                dword_759EB8->entry[0].author[0] = 0;
                dword_759EB8->entry[0].flags = 1;
                dword_759EB8->entry[0].unk40 = 0;
            }
            dword_759EBC = 0;
            break;
        default:
            *progress = 0.5f;
            return 2;
        }
    }
    *progress = 1.0f;
    return 0;
}

/* is the statistic one of a list? */
int sub_1B2FD0(int stat)
{
    int i;

    for (i = 0; i < sizeof(dword_4EA380) / sizeof(dword_4EA380[0]); i++)
        if (stat == dword_4EA380[i])
            return 1;
    return 0;
}

/* the top of the listing of statistics */
void sub_1B2EA0(DirLevel *out)
{
    dword_791D60.count = 9;
    sprintf(dword_791D60.path, sub_3D7B0(566));
    dword_791D60.entry[0].type = 0;
    sprintf(dword_791D60.entry[0].name, sub_3D7B0(7263));
    dword_791D60.entry[1].type = 0;
    sprintf(dword_791D60.entry[1].name, sub_3D7B0(567));
    dword_791D60.entry[2].type = 0;
    sprintf(dword_791D60.entry[2].name, sub_3D7B0(568));
    dword_791D60.entry[3].type = 0;
    sprintf(dword_791D60.entry[3].name, sub_3D7B0(569));
    dword_791D60.entry[4].type = 0;
    sprintf(dword_791D60.entry[4].name, sub_3D7B0(570));
    dword_791D60.entry[5].type = 0;
    sprintf(dword_791D60.entry[5].name, sub_3D7B0(571));
    dword_791D60.entry[6].type = 0;
    sprintf(dword_791D60.entry[6].name, sub_3D7B0(572));
    dword_791D60.entry[7].type = 0;
    sprintf(dword_791D60.entry[7].name, sub_3D7B0(573));
    dword_791D60.entry[8].type = 0;
    sprintf(dword_791D60.entry[8].name, sub_3D7B0(574));
    memcpy(out, &dword_791D60, 0x5668);
}

/* a group of statistics as a listing */
#define LIST_STATS(table, base) {                                                               \
        dword_791D60.count = sizeof(table) / sizeof(table[0]);                                  \
        for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {                                \
            dword_791D60.entry[i].type = 0;                                                     \
            strncpy(dword_791D60.entry[i].name, sub_35EA90(table[i]), 50);                      \
            STAT(&dword_791D60.entry[i]) = (base);                                              \
        }                                                                                       \
    }

/* open an entry of the listing of statistics; 1 when it was a statistic, which is shown then
   NONMATCHING: only registers, 78 instructions: the pointer into the listing is in edi, not ebp, and `kind` the other way round. Each branch copies its listing out and returns by itself:
   that gives the shared ending its place. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (18, 21 and 30% run, none different).
   Own runs with valid records (no verdict): 400 runs, all calls, arguments and the listing the same, 99% run */
int sub_1B2FF0(DirEntry *entry, DirLevel *out)
{
    char *name = entry->name;
    unsigned int i;

    if (strcmp(name, sub_3D7B0(7263)) == 0) {
        dword_759EC8 = dword_4EA218[0];
        sub_19AB60(dword_759EC8, 0);
        return 1;
    }
    if (strcmp(name, sub_3D7B0(567)) == 0) {
        dword_791D60.count = 3;
        sprintf(dword_791D60.path, sub_3D7B0(567));
        dword_791D60.entry[0].type = 0;
        sprintf(dword_791D60.entry[0].name, sub_3D7B0(981));
        dword_791D60.entry[1].type = 0;
        sprintf(dword_791D60.entry[1].name, sub_3D7B0(982));
        dword_791D60.entry[2].type = 0;
        sprintf(dword_791D60.entry[2].name, sub_3D7B0(983));
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(981)) == 0 || strcmp(name, sub_3D7B0(982)) == 0 || strcmp(name, sub_3D7B0(983)) == 0) {
        int kind = 0;

        if (strcmp(name, sub_3D7B0(981)) == 0)
            kind = 0;
        else if (strcmp(name, sub_3D7B0(982)) == 0)
            kind = 1;
        else if (strcmp(name, sub_3D7B0(983)) == 0)
            kind = 2;
        LIST_STATS(dword_4EA058, dword_4EA058[i] + kind)
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(568)) == 0) {
        LIST_STATS(dword_4EA090, dword_4EA090[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(569)) == 0) {
        LIST_STATS(dword_4EA0E8, dword_4EA0E8[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(570)) == 0) {
        LIST_STATS(dword_4EA1F0, dword_4EA1F0[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(571)) == 0) {
        dword_791D60.count = 3;
        sprintf(dword_791D60.path, sub_3D7B0(571));
        dword_791D60.entry[0].type = 0;
        sprintf(dword_791D60.entry[0].name, sub_3D7B0(81));
        dword_791D60.entry[1].type = 0;
        sprintf(dword_791D60.entry[1].name, sub_3D7B0(82));
        dword_791D60.entry[2].type = 0;
        sprintf(dword_791D60.entry[2].name, sub_3D7B0(83));
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(81)) == 0) {
        LIST_STATS(dword_4EA154, dword_4EA154[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(82)) == 0) {
        LIST_STATS(dword_4EA17C, dword_4EA17C[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(83)) == 0) {
        LIST_STATS(dword_4EA1B8, dword_4EA1B8[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(572)) == 0) {
        dword_791D60.count = 3;
        sprintf(dword_791D60.path, sub_3D7B0(567));
        dword_791D60.entry[0].type = 0;
        sprintf(dword_791D60.entry[0].name, sub_3D7B0(80));
        dword_791D60.entry[1].type = 0;
        sprintf(dword_791D60.entry[1].name, sub_3D7B0(78));
        dword_791D60.entry[2].type = 0;
        sprintf(dword_791D60.entry[2].name, sub_3D7B0(79));
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(80)) == 0) {
        LIST_STATS(dword_4EA218, dword_4EA218[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(79)) == 0) {
        LIST_STATS(dword_4EA25C, dword_4EA25C[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(78)) == 0) {
        LIST_STATS(dword_4EA234, dword_4EA234[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(573)) == 0) {
        LIST_STATS(dword_4EA278, dword_4EA278[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(574)) == 0) {
        dword_791D60.count = 2;
        sprintf(dword_791D60.path, sub_3D7B0(574));
        dword_791D60.entry[0].type = 0;
        sprintf(dword_791D60.entry[0].name, sub_3D7B0(77));
        dword_791D60.entry[1].type = 0;
        sprintf(dword_791D60.entry[1].name, sub_3D7B0(76));
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(77)) == 0 || strcmp(name, sub_3D7B0(76)) == 0) {
        int first = 0;

        if (strcmp(name, sub_3D7B0(77)) == 0)
            first = 1;
        LIST_STATS(dword_4EA340, (first ? 257 : 273) + i)
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else if (strcmp(name, sub_3D7B0(564)) == 0) {
        LIST_STATS(dword_4EA380, dword_4EA380[i])
        memcpy(out, &dword_791D60, 0x5668);
        return 0;
    } else {
        if (STAT(entry)) {
            dword_759EC8 = STAT(entry);
            sub_19AB60(dword_759EC8, 0);
        } else {
            sub_19AB60(dword_759EC8, 0);
        }
        return 1;
    }
}

/* fill the query: which kind of search, how many, and two switches (guesses) */
#define SEARCH_ALL(kind, number, a, b)          \
        dword_759E90.unk00 = kind;              \
        dword_759E90.unk14 = number;            \
        dword_759E90.max10 = 0x7FFFFFFF;        \
        dword_759E90.max08 = 0x7FFFFFFF;        \
        dword_759E90.unk0C = 0;                 \
        dword_759E90.unk04 = 0;                 \
        dword_759E90.unk18 = a;                 \
        dword_759E90.unk1C = b;
#define SEARCH(kind, number, a, b)              \
        SEARCH_ALL(kind, number, a, b)          \
        memset(&unk_759D20, 0, sizeof(unk_759D20));

/* one more entry of a listing: the folder it opens */
#define dirAdd(dir, i, text, folder)                            \
        (dir)->entry[i].type = 0;                               \
        strcpy((dir)->entry[i].name, sub_3D7B0(text));          \
        FOLDER(&(dir)->entry[i]) = folder;

/* the top of the listing of shared maps */
static void sub_1B3C80(DirLevel *out)
{
    strcpy(out->path, sub_3D7B0(575));
    out->count = 7;
    dirAdd(out, 0, 576, 1);
    dirAdd(out, 1, 577, 2);
    dirAdd(out, 2, 578, 3);
    dirAdd(out, 3, 579, 4);
    dirAdd(out, 4, 580, 5);
    dirAdd(out, 5, 581, 6);
    dirAdd(out, 6, 582, 7);
}

/* open an entry of the listing of shared maps: another list, or a search */
static int sub_1B3DF0(DirLevel *out, DirEntry *entry)
{
    if (entry->type == 2) {
        sub_33800(unk_756F18, 32);
        dword_759EB8 = out;
        out->count = 0;
        dword_759EBC = 1;
        return 0;
    }
    if (FOLDER(entry) >= 56) {
        FriendInfo info;
        int status;

        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(581));
        out->count = 0;
        SEARCH(5, 10000, 0, 0)
        strcpy(unk_759D20.author, entry->name);
        sub_38830(0, &info, &status, FOLDER(entry) - 56);
        unk_759D20.owner = FIELD(__int64, &info, 0x60);
        dword_759E90.pattern = &unk_759D20;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    }
    switch (FOLDER(entry)) {
    case 1:
        strcpy(out->path, sub_3D7B0(583));
        out->count = 3;
        dirAdd(out, 0, 584, 15);
        dirAdd(out, 1, 585, 16);
        dirAdd(out, 2, 586, 17);
        dword_759EBC = 0;
        return 0;
    case 2:
        strcpy(out->path, sub_3D7B0(583));
        out->count = 2;
        dirAdd(out, 0, 587, 8);
        dirAdd(out, 1, 588, 9);
        dword_759EBC = 0;
        return 0;
    case 3:
        strcpy(out->path, sub_3D7B0(583));
        out->count = 5;
        dirAdd(out, 0, 589, 10);
        dirAdd(out, 1, 590, 11);
        dirAdd(out, 2, 591, 12);
        dirAdd(out, 3, 592, 13);
        dirAdd(out, 4, 593, 14);
        dword_759EBC = 0;
        return 0;
    case 4:
        strcpy(out->path, sub_3D7B0(583));
        out->count = 2;
        dirAdd(out, 0, 594, 18);
        dirAdd(out, 1, 595, 19);
        dword_759EBC = 0;
        return 0;
    case 6:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(581));
        out->count = 0;
        SEARCH(1, 10000, 0, 0)
        dword_759E90.pattern = &unk_759D20;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 7: {
        int count = sub_387D0(0);
        int i;

        if (count < 1) {
            out->count = 1;
            out->entry[0].type = 1;
            strcpy(out->entry[0].name, sub_3D7B0(7221));
            out->entry[0].author[0] = 0;
            out->entry[0].unk40 = 0;
            out->entry[0].flags = 1;
            dword_759EBC = 0;
            return 0;
        } else {
            out->count = count;
            for (i = 0; i < count; i++) {
                FriendInfo info;
                int status;

                sub_38830(0, &info, &status, i);
                out->entry[i].type = 0;
                strcpy(out->entry[i].name, info.name);
                FOLDER(&out->entry[i]) = i + 56;
            }
        }
        dword_759EBC = 0;
        return 0;
    }
    case 5:
        strcpy(out->path, sub_3D7B0(596));
        out->count = 36;
        dirAdd(out, 0, 597, 20);
        dirAdd(out, 1, 598, 21);
        dirAdd(out, 2, 599, 22);
        dirAdd(out, 3, 600, 23);
        dirAdd(out, 4, 601, 24);
        dirAdd(out, 5, 602, 25);
        dirAdd(out, 6, 603, 26);
        dirAdd(out, 7, 604, 27);
        dirAdd(out, 8, 605, 28);
        dirAdd(out, 9, 606, 29);
        dirAdd(out, 10, 607, 30);
        dirAdd(out, 11, 608, 31);
        dirAdd(out, 12, 609, 32);
        dirAdd(out, 13, 610, 33);
        dirAdd(out, 14, 611, 34);
        dirAdd(out, 15, 612, 35);
        dirAdd(out, 16, 613, 36);
        dirAdd(out, 17, 614, 37);
        dirAdd(out, 18, 615, 38);
        dirAdd(out, 19, 616, 39);
        dirAdd(out, 20, 617, 40);
        dirAdd(out, 21, 618, 41);
        dirAdd(out, 22, 619, 42);
        dirAdd(out, 23, 620, 43);
        dirAdd(out, 24, 621, 44);
        dirAdd(out, 25, 622, 45);
        dirAdd(out, 26, 66, 46);
        dirAdd(out, 27, 67, 47);
        dirAdd(out, 28, 68, 48);
        dirAdd(out, 29, 69, 49);
        dirAdd(out, 30, 70, 50);
        dirAdd(out, 31, 71, 51);
        dirAdd(out, 32, 72, 52);
        dirAdd(out, 33, 73, 53);
        dirAdd(out, 34, 74, 54);
        dirAdd(out, 35, 75, 55);
        dword_759EBC = 0;
        return 0;
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
    case 47:
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(565));
        out->count = 0;
        SEARCH(0, 10000, 0, 0)
        if (FOLDER(entry) < 46)
            unk_759D20.name[0] = FOLDER(entry) - 20 + 'a';
        else
            unk_759D20.name[0] = FOLDER(entry) - 46 + '0';
        strcat(unk_759D20.name, "*");
        dword_759E90.pattern = &unk_759D20;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 15:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(584));
        out->count = 0;
        SEARCH_ALL(2, 10000, 1, 0)
        dword_759E90.pattern = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 16:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(585));
        out->count = 0;
        dword_759E90.unk00 = 2;
        dword_759E90.unk14 = 10000;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.unk04 = 0;
        dword_759E90.max08 = 0x7FFFFFFF;
        dword_759E90.unk18 = 2;
        dword_759E90.pattern = 0;
        dword_759E90.unk0C = 0;
        dword_759E90.unk1C = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 17:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(586));
        out->count = 0;
        SEARCH_ALL(2, 10000, 2, 1)
        dword_759E90.pattern = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 19:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(595));
        out->count = 0;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.max08 = 0x7FFFFFFF;
        dword_759E90.unk00 = 0;
        dword_759E90.unk0C = 0;
        dword_759E90.unk04 = 0;
        dword_759E90.unk18 = 0;
        dword_759E90.unk1C = 0;
        memset(&unk_759D20, 0, sizeof(unk_759D20));
        dword_759E90.unk14 = 10000;
        unk_759D20.flags |= 2;
        dword_759E90.pattern = &unk_759D20;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 18:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(594));
        out->count = 0;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.max08 = 0x7FFFFFFF;
        dword_759E90.unk00 = 0;
        dword_759E90.unk0C = 0;
        dword_759E90.unk04 = 0;
        dword_759E90.unk18 = 0;
        dword_759E90.unk1C = 0;
        memset(&unk_759D20, 0, sizeof(unk_759D20));
        dword_759E90.unk14 = 10000;
        unk_759D20.flags |= 1;
        dword_759E90.pattern = &unk_759D20;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 10:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(589));
        out->count = 0;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.max08 = 0x7FFFFFFF;
        memset(&unk_759D20, 0, sizeof(unk_759D20));
        dword_759E90.unk00 = 0;
        dword_759E90.unk14 = 10000;
        dword_759E90.unk04 = 0;
        dword_759E90.unk18 = 0;
        unk_759D20.unk148 = 16;
        dword_759E90.pattern = &unk_759D20;
        dword_759E90.unk0C = 0;
        dword_759E90.unk1C = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 11:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(590));
        out->count = 0;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.max08 = 0x7FFFFFFF;
        memset(&unk_759D20, 0, sizeof(unk_759D20));
        dword_759E90.unk00 = 0;
        dword_759E90.unk14 = 10000;
        dword_759E90.unk04 = 0;
        dword_759E90.unk18 = 0;
        unk_759D20.unk148 = 512;
        dword_759E90.pattern = &unk_759D20;
        dword_759E90.unk0C = 0;
        dword_759E90.unk1C = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 12:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(590));
        out->count = 0;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.max08 = 0x7FFFFFFF;
        memset(&unk_759D20, 0, sizeof(unk_759D20));
        dword_759E90.unk00 = 0;
        dword_759E90.unk14 = 10000;
        dword_759E90.unk04 = 0;
        dword_759E90.unk18 = 0;
        unk_759D20.unk148 = 2;
        dword_759E90.pattern = &unk_759D20;
        dword_759E90.unk0C = 0;
        dword_759E90.unk1C = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 13:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(590));
        out->count = 0;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.max08 = 0x7FFFFFFF;
        memset(&unk_759D20, 0, sizeof(unk_759D20));
        dword_759E90.unk00 = 0;
        dword_759E90.unk14 = 10000;
        dword_759E90.unk04 = 0;
        dword_759E90.unk18 = 0;
        unk_759D20.unk148 = 8;
        dword_759E90.pattern = &unk_759D20;
        dword_759E90.unk0C = 0;
        dword_759E90.unk1C = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 14:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(593));
        out->count = 0;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.max08 = 0x7FFFFFFF;
        memset(&unk_759D20, 0, sizeof(unk_759D20));
        dword_759E90.unk00 = 0;
        dword_759E90.unk14 = 10000;
        dword_759E90.unk04 = 0;
        dword_759E90.unk18 = 0;
        unk_759D20.unk148 = 4;
        dword_759E90.pattern = &unk_759D20;
        dword_759E90.unk0C = 0;
        dword_759E90.unk1C = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 9:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(588));
        out->count = 0;
        dword_759E90.unk00 = 3;
        dword_759E90.unk14 = 20;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.unk18 = 4;
        dword_759E90.pattern = 0;
        dword_759E90.unk0C = 0;
        dword_759E90.unk1C = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    case 8:
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(587));
        out->count = 0;
        dword_759E90.unk14 = 20;
        dword_759E90.max10 = 0x7FFFFFFF;
        dword_759E90.unk00 = 2;
        dword_759E90.unk18 = 4;
        dword_759E90.pattern = 0;
        dword_759E90.unk0C = 0;
        dword_759E90.unk1C = 0;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
        return 0;
    default:
        strcpy(out->path, "Nothing doing.");
        out->count = 0;
        dword_759EBC = 0;
        return 0;
    }
}

int sub_1B5130(void)
{
    sub_327E0();
    return 0;
}

/* all shared maps */
int sub_1B5140(DirLevel *out)
{
    if (!byte_759EB4) {
        dword_759EB8 = out;
        strcpy(out->path, sub_3D7B0(565));
        out->count = 0;
        SEARCH(4, 10000, 0, 0)
        dword_759E90.pattern = &unk_759D20;
        dword_759EBC = 1;
        sub_33880(&dword_759E90, unk_756F18, 32);
    }
    return 0;
}

/* fill a listing: the top (entry 0) or what is behind an entry; 1 when it was a statistic */
int sub_1B5200(DirEntry *entry, DirLevel *out)
{
    if (!entry) {
        if (byte_759EB4)
            sub_1B2EA0(out);
        else
            sub_1B3C80(out);
        return 0;
    }
    if (byte_759EB4) {
        if (sub_1B2FF0(entry, out) == 1)
            return 1;
    } else {
        sub_1B3DF0(out, entry);
    }
    return 0;
}
