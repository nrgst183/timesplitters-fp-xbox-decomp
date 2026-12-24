/* 0x0323E0-0x033DA1: maps and replays on the server */
#include <string.h>
#include <xtl.h>
#include "engine.h"

extern "C" {
#include "net.h"
#include "game.h"
#include "maths.h"
#include "text.h"
#include "system.h"
#include "../f/serverMaps.h"

int  sub_37270(char *where, OnlineResult *r, char *text);
__int64 sub_1B28C0(void);
void sub_389B0(OnlineResult *r, int arg);       /* empty */

/* the state of each question (1 = sent, 2 = answered, -1 = error), its error and its answer */
static int dword_689184, dword_68919C;          /* a map is added */
static __int64 data_6891C0;
static int dword_689188, dword_6891A4;          /* a replay */
static __int64 data_689168;
static int dword_689180, dword_6891B4;          /* removed */
static int dword_68918C, dword_68917C;          /* rated */
static int dword_689178, dword_6891AC, dword_689160;    /* fetched; its size */
static int dword_689174;                        /* where it is kept, 0x9000 bytes */
static int dword_6891A8, dword_6891C8, dword_6891B8;    /* a list; its length */
static int dword_689170, dword_6891B0;          /* looked for by name */
static __int64 data_689190;
static int dword_6891BC;                        /* the next page is asked for: the last two maps stay */
static SharedMap *dword_689198;                 /* the list and its length */
static int dword_6891CC;
static int dword_6891A0;                        /* kind of list */
extern FeslCore *dword_68C530;
extern FeslBuffer data_68C53C, data_68C570;
extern __int64 data_68C5E8;                     /* our number */
}


/* the names of the kinds of game */
extern "C" {
extern const char byte_476890[] = "bagtag";
extern const char byte_476898[] = "ctf";
extern const char byte_47689C[] = "deathmatch";
extern const char byte_4768A8[] = "zones";
extern const char byte_4768B0[] = "assault";
extern const char byte_4768B8[] = "escort";
extern const char byte_4768C0[] = "flametag";
extern const char byte_4768CC[] = "story";
extern const char byte_4768D4[] = "mmtest";
extern const char byte_4768DC[] = "platform";
extern const char byte_4768E8[] = "1";
extern const char byte_4768EC[] = "0";
}

/* one pair that must be there */
struct Filter {
    NetPair *pair;
    int unk04;
    Filter() { pair = 0; unk04 = 0; }
    void set(NetPair *p) { unk04 = 0; if (p) pair = p; }
};

/* what is said about a map when it is sent */
class BlobInfo {                /* 48 bytes */
public:
    BlobInfo();
    void setKind(int kind);
    void setAuthor(const char *text);
    void setName(const char *text);
    void setVersion(const char *text);
    void setText(const char *text);
    void setLanguage(const char *text);
    void setUnk(const char *text);
    void setPairs(NetPair *pairs, int count);
    int data[12];
};

/* what is asked for */
class BlobQuery {               /* 48 bytes */
public:
    BlobQuery();
    void setKind(int kind);
    void setOwner(BlobOwner *owner);
    void setName(const char *text);
    void setMaxSize(int size);
    void setPairs(Filter *pairs, int count);
    void sub_3ACB30(int);
    void sub_3ACB40(int);
    int data[12];
};

/* a map in an answer; the size is a guess */
class BlobEntry {
public:
    BlobEntry();
    bool pair(char *name, int nameSize, char *value, int valueSize);    /* the next one; false at the end */
    int   unk00[2];
    __int64 id;                 /* 0x008 */
    __int64 owner;              /* 0x010 */
    char  pad18[0x30];
    char  author[32];           /* 0x048 */
    char  name[36];             /* 0x068 */
    float rating;               /* 0x08C */
    int   unk90;
    char  pad94[0x70];
    char  text[300];            /* 0x104 */
};

class BlobList {
public:
    BlobList(OnlineMessage *m);
    bool next(BlobEntry *entry);
    int data[3];
};

class BlobData {
public:
    BlobData(OnlineMessage *m);
    void copy(void *dst, int size);
    int data[4];
    int size;                   /* 0x10 */
    int unk14;
};

extern "C" {

void sub_323E0(void)
{
    dword_689174 = (int)memDebugAlloc(0x9000);
    memset((void *)dword_689174, 0, 0x9000);
}

/* a map has arrived */
void sub_32410(OnlineResult *r, void *dst)
{
    if (r->sub_3ABE60()) {
        dword_689178 = -1;
        dword_6891AC = r->sub_3BE4D0();
        return;
    }
    BlobData data(r);
    dword_689160 = data.size;
    if (dst)
        data.copy(dst, data.size);
    else
        data.copy((void *)dword_689174, data.size);
    dword_689178 = 2;
}

void sub_32480(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        dword_68918C = -1;
        dword_68917C = r->sub_3BE4D0();
    } else {
        dword_68918C = 2;
    }
}

void sub_324C0(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        dword_689180 = -1;
        dword_6891B4 = r->sub_3BE4D0();
    } else {
        dword_689180 = 2;
    }
}

void sub_32500(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        dword_689184 = -1;
        dword_68919C = r->sub_3BE4D0();
    } else {
        data_6891C0 = r->sub_3ABEE0("blobId", 0);
        dword_689184 = 2;
    }
}

inline void setPair(NetPair *pair, const char *name, int on)
{
    pair->name = name;
    if (on)
        pair->value = byte_4768E8;
    else
        pair->value = byte_4768EC;
}

/* the kinds of game that a map is for, as pairs of name and "1" or "0" */
void sub_32550(NetPair *pairs, int kinds)
{
    setPair(&pairs[0], byte_476890, kinds & 1);
    setPair(&pairs[1], byte_476898, kinds & 2);
    setPair(&pairs[2], byte_47689C, kinds & 4);
    setPair(&pairs[3], byte_4768A8, kinds & 8);
    setPair(&pairs[4], byte_4768B0, kinds & 0x10);
    setPair(&pairs[5], byte_4768B8, kinds & 0x20);
    setPair(&pairs[6], byte_4768C0, kinds & 0x40);
    setPair(&pairs[7], byte_4768CC, kinds & 0x200);
    setPair(&pairs[8], byte_4768D4, kinds & 0x100);
    pairs[9].name = byte_4768DC;
    pairs[9].value = "XBOX";
}

int sub_32640(int *error, __int64 *id)
{
    int status = dword_689184;
    if (status == -1)
        *error = dword_68919C;
    *id = data_6891C0;
    return status;
}

void sub_32670(__int64 *id)
{
    dword_689180 = 1;
    dword_6891B4 = 0;
    dword_68C530->sub_3AA5B0()->remove(&data_68C53C, *id);
    dword_68C530->sub_3AA5B0()->sender()->send(&data_68C53C, (OnlineCallback)sub_324C0, 0, 10000);
}

int sub_326E0(int *error)
{
    int status = dword_689180;
    if (status == -1)
        *error = dword_6891B4;
    return status;
}

void sub_32700(__int64 *id, int rating)
{
    dword_68918C = 1;
    dword_68917C = 0;
    dword_68C530->sub_3AA5B0()->rate(&data_68C53C, *id, rating);
    dword_68C530->sub_3AA5B0()->sender()->send(&data_68C53C, (OnlineCallback)sub_32480, 0, 10000);
}

int sub_32770(int *error)
{
    int status = dword_68918C;
    if (status == -1)
        *error = dword_68917C;
    return status;
}

static int sub_32790(int order)
{
    switch (order) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 4: return 4;
    case 5: return 5;
    case 6: return 6;
    }
    return 0;
}

void sub_327E0(void)
{
    dword_68C530->sub_3AA5F0()->end(&data_68C570);
    dword_68C530->sub_3AA5F0()->sender()->send(&data_68C570, sub_389B0, 0, 10000);
}

int sub_32860(int *error, int *out)
{
    int status = dword_6891A8;
    if (status == -1)
        *error = dword_6891C8;
    else if (status == 2)
        *out = dword_6891B8;
    return status;
}

/* the reverse of sub_32550, for one pair */
void sub_32890(char *name, char *value, int *kinds, SharedMap *map)
{
    if (strcmp(name, byte_476890) == 0 && strcmp(value, byte_4768E8) == 0)
        *kinds |= 1;
    else if (strcmp(name, byte_476898) == 0 && strcmp(value, byte_4768E8) == 0)
        *kinds |= 2;
    else if (strcmp(name, byte_47689C) == 0 && strcmp(value, byte_4768E8) == 0)
        *kinds |= 4;
    else if (strcmp(name, byte_4768A8) == 0 && strcmp(value, byte_4768E8) == 0)
        *kinds |= 8;
    else if (strcmp(name, byte_4768B0) == 0 && strcmp(value, byte_4768E8) == 0)
        *kinds |= 0x10;
    else if (strcmp(name, byte_4768B8) == 0 && strcmp(value, byte_4768E8) == 0)
        *kinds |= 0x20;
    else if (strcmp(name, byte_4768C0) == 0 && strcmp(value, byte_4768E8) == 0)
        *kinds |= 0x40;
    else if (strcmp(name, byte_4768CC) == 0 && strcmp(value, byte_4768E8) == 0)
        *kinds |= 0x200;
    else if (strcmp(name, byte_4768D4) == 0 && strcmp(value, byte_4768E8) == 0)
        *kinds |= 0x100;
    else if (strcmp(name, "CARS") == 0 && strcmp(value, byte_4768E8) == 0)
        map->flags |= 1;
    else if (strcmp(name, "CATS") == 0 && strcmp(value, byte_4768E8) == 0)
        map->flags |= 2;
    else if (strcmp(name, "TEAMS") == 0 && strcmp(value, byte_4768E8) == 0)
        map->flags |= 4;
}

int sub_32E20(BlobEntry *entry, SharedMap *map)
{
    int kinds = 0;
    char value[28], name[28];

    while (entry->pair(name, 28, value, 28))
        sub_32890(name, value, &kinds, map);
    return kinds;
}

void sub_32EA0(__int64 *id, void *dst)
{
    dword_689178 = 1;
    dword_6891AC = 0;
    dword_689160 = 0;
    dword_68C530->sub_3AA5B0()->fetch(&data_68C53C, *id);
    dword_68C530->sub_3AA5B0()->sender()->send(&data_68C53C, (OnlineCallback)sub_32410, (int)dst, 60000);
}

int sub_32F10(int *out, int *error)
{
    int status = dword_689178;
    if (status == -1)
        *error = dword_6891AC;
    else if (status == 2)
        *out = dword_689160;
    return status;
}
void sub_32F40(void *dst) { memcpy(dst, (void *)dword_689174, 0x8000); }

void sub_32F60(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        dword_689188 = -1;
        dword_6891A4 = r->sub_3BE4D0();
    } else {
        data_689168 = r->sub_3ABEE0("blobId", 0);
        dword_689188 = 2;
    }
}

int sub_32FB0(int *error, __int64 *id)
{
    int status = dword_689188;
    if (status == -1)
        *error = dword_6891A4;
    *id = data_689168;
    return status;
}

void sub_32FE0(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        dword_689170 = -1;
        dword_6891B0 = r->sub_3BE4D0();
        return;
    }
    BlobList list(r);
    BlobEntry entry;
    if (list.next(&entry)) {
        data_689190 = entry.id;
    } else {
        data_689190 = 0;
    }
    dword_689170 = 2;
}

int sub_33080(__int64 *id, int *error)
{
    switch (dword_689170) {
    case 2:
        *error = 0;
        *id = data_689190;
        return 2;
    case 1:
        *error = 0;
        break;
    case -1:
        *error = dword_6891B0;
        return -1;
    }
    return 1;
}

/* a page of a list has arrived. When it is not the first the last two maps of the page before stand in front */
void sub_330E0(OnlineResult *r, int kind)
{
    int i;

    dword_6891B8 = 0;
    if (r->sub_3ABE60()) {
        if (dword_6891BC == 1) {
            dword_689198[0] = dword_689198[dword_6891CC - 2];
            dword_689198[1] = dword_689198[dword_6891CC - 1];
            dword_6891BC = 0;
            dword_6891B8 += 2;
            dword_6891A8 = 2;
            return;
        }
        dword_6891A8 = -1;
        dword_6891C8 = r->sub_3BE4D0();
        return;
    }
    i = 0;
    if (dword_6891BC == 1) {
        dword_689198[0] = dword_689198[dword_6891CC - 2];
        dword_689198[1] = dword_689198[dword_6891CC - 1];
        i = 2;
        dword_6891BC = 0;
        dword_6891B8 += 2;
    }
    switch (kind) {
    case 0:
    case 1:
    case 4:
    case 5: {
        BlobList list(r);
        for (; i < dword_6891CC; i++) {
            BlobEntry entry;
            if (!list.next(&entry))
                break;
            strncpy(dword_689198[i].author, entry.author, 32);
            strncpy(dword_689198[i].name, entry.name, 32);
            strncpy(dword_689198[i].text, entry.text, 255);
            dword_689198[i].id = entry.id;
            dword_689198[i].owner = entry.owner;
            dword_689198[i].rating = entry.rating;
            dword_689198[i].unk144 = entry.unk90;
            dword_689198[i].unk148 = sub_32E20(&entry, &dword_689198[i]);
            dword_6891B8++;
        }
        break;
    }
    case 2: {
        BlobList list(r);
        for (; i < dword_6891CC; i++) {
            BlobEntry entry;
            if (!list.next(&entry))
                break;
            strncpy(dword_689198[i].author, entry.author, 32);
            strncpy(dword_689198[i].name, entry.name, 32);
            strncpy(dword_689198[i].text, entry.text, 255);
            dword_689198[i].id = entry.id;
            dword_689198[i].owner = entry.owner;
            dword_689198[i].rating = entry.rating;
            dword_689198[i].unk144 = entry.unk90;
            dword_689198[i].unk148 = sub_32E20(&entry, &dword_689198[i]);
            dword_6891B8++;
        }
        break;
    }
    case 3: {
        BlobList list(r);
        for (; i < dword_6891CC; i++) {
            BlobEntry entry;
            if (!list.next(&entry))
                break;
            strncpy(dword_689198[i].author, entry.author, 32);
            strncpy(dword_689198[i].name, entry.name, 32);
            strncpy(dword_689198[i].text, entry.text, 255);
            dword_689198[i].id = entry.id;
            dword_689198[i].owner = entry.owner;
            dword_689198[i].rating = entry.rating;
            dword_689198[i].unk144 = entry.unk90;
            dword_689198[i].unk148 = sub_32E20(&entry, &dword_689198[i]);
            dword_6891B8++;
        }
        break;
    }
    }
    dword_6891A8 = 2;
}

inline void choose(NetPair *p, const char *name, SharedMap *map, int bit) { p->name = name; p->value = map->flags & bit ? byte_4768E8 : byte_4768EC; }
/* send a map */
void sub_335B0(SharedMap *map)
{
    char *player = netPlayerName(0);
    BlobOwner owner(data_68C5E8, 1);
    NetPair pairs[13];
    char author[64], name[64], text[512];

    dword_689184 = 1;
    dword_68919C = 0;
    data_6891C0 = 0;
    BlobInfo info;
    info.setKind(6);
    strcpy(author, (char *)latin1ToUtf8((unsigned char *)player));
    info.setAuthor(author);
    strcpy(name, (char *)latin1ToUtf8((unsigned char *)map->name));
    info.setName(name);
    if (strncmp(map->text, byte_4766D8, 1) == 0)
        strcpy(map->text, sub_3D7B0(861));
    strcpy(text, (char *)latin1ToUtf8((unsigned char *)map->text));
    info.setText(text);
    info.setLanguage("en_US");
    info.setUnk("Blah");
    info.setVersion("3.0");
    sub_32550(pairs, map->unk148);
    choose(&pairs[10], "CARS", map, 1);
    choose(&pairs[11], "CATS", map, 2);
    choose(&pairs[12], "TEAMS", map, 4);
    info.setPairs(pairs, 13);
    dword_68C530->sub_3AA5B0()->add(&data_68C53C, &owner, 2, map->data, map->size, &info);
    dword_68C530->sub_3AA5B0()->sender()->send(&data_68C53C, (OnlineCallback)sub_32500, 0, 10000);
}

/* the next page of the list */
void sub_33800(SharedMap *out, int max)
{
    dword_6891BC = 1;
    dword_6891A8 = 1;
    dword_6891B8 = 0;
    dword_689198 = out;
    dword_6891CC = max;
    dword_68C530->sub_3AA5F0()->more(&data_68C53C);
    dword_68C530->sub_3AA5F0()->sender()->send(&data_68C53C, sub_330E0, dword_6891A0, 10000);
}

static struct { __int64 id; int kind; } data_6891D0;     /* a BlobOwner, but without a constructor */

/* ask for a list. 1: our own maps, 4 and 5: those of somebody else */
void sub_33880(MapQuery *query, SharedMap *out, int max)
{
    int count = 0;
    int order = sub_32790(query->unk18);

    dword_6891A8 = 1;
    dword_6891B8 = 0;
    dword_6891BC = 0;
    BlobQuery ask;
    ask.setKind(2);
    dword_689198 = out;
    dword_6891CC = max;
    if (query->pattern) {
        NetPair pairs[13];
        int i;

        sub_32550(pairs, query->pattern->unk148);
        Filter chosen[13];
        choose(&pairs[10], "CARS", query->pattern, 1);
        choose(&pairs[11], "CATS", query->pattern, 2);
        choose(&pairs[12], "TEAMS", query->pattern, 4);
        for (i = 0; i < 13; i++)
            if (strcmp(pairs[i].value, "1") == 0) {
                chosen[count].set(&pairs[i]);
                count++;
            }
        if (count)
            ask.setPairs(chosen, count);
        if (query->pattern->name[0]) {
            ask.setName(query->pattern->name);
            ask.sub_3ACB30(0);
            ask.sub_3ACB40(1);
        }
    }
    switch (query->unk00) {
    case 1:
    case 4:
    case 5:
        if (query->unk00 == 4)
            data_6891D0.id = sub_1B28C0();
        else if (query->unk00 == 5)
            data_6891D0.id = query->pattern->owner;
        else
            data_6891D0.id = data_68C5E8;
        data_6891D0.kind = 1;
        ask.setOwner((BlobOwner *)&data_6891D0);
    case 0:
        dword_68C530->sub_3AA5B0()->v28(&data_68C53C, query->unk04, query->max08, query->unk0C, query->max10, query->unk14, 32, &ask);
        dword_68C530->sub_3AA5B0()->sender()->send(&data_68C53C, sub_330E0, query->unk00, 60000);
        dword_6891A0 = query->unk00;
        break;
    case 3:
        dword_68C530->sub_3AA5B0()->v2C(&data_68C53C, query->unk04, query->max08, query->unk14, order, query->unk1C, 32, &ask);
        dword_68C530->sub_3AA5B0()->sender()->send(&data_68C53C, sub_330E0, query->unk00, 10000);
        dword_6891A0 = query->unk00;
        break;
    case 2:
        dword_68C530->sub_3AA5B0()->v30(&data_68C53C, query->unk0C, query->max10, query->unk14, order, query->unk1C, 32, &ask);
        dword_68C530->sub_3AA5B0()->sender()->send(&data_68C53C, sub_330E0, query->unk00, 60000);
        dword_6891A0 = query->unk00;
        break;
    }
}

/* send a replay */
void sub_33BA0(SharedMap *map)
{
    char *player = netPlayerName(0);
    BlobOwner owner(data_68C5E8, 1);

    dword_689188 = 1;
    dword_6891A4 = 0;
    data_689168 = 0;
    BlobInfo info;
    info.setKind(7);
    info.setAuthor(player);
    info.setName(map->name);
    info.setText("Blah Blah");
    info.setLanguage("en_US");
    info.setUnk("Blah");
    info.setVersion("3.0");
    dword_68C530->sub_3AA5B0()->add(&data_68C53C, &owner, 3, map->data, map->size, &info);
    sub_37270("AddBlob", (OnlineResult *)&data_68C53C, "Problem adding replay (input txn)");
    dword_68C530->sub_3AA5B0()->sender()->send(&data_68C53C, (OnlineCallback)sub_32F60, 0, 60000);
}

/* look for one of our replays by its name */
void sub_33CD0(char *name)
{
    BlobQuery query;
    BlobOwner owner;

    dword_689170 = 1;
    dword_6891B0 = 0;
    query.setKind(3);
    query.setName(name);
    query.setMaxSize(0x64000);
    owner.id = data_68C5E8;
    owner.kind = 1;
    query.setOwner(&owner);
    dword_68C530->sub_3AA5B0()->v28(&data_68C53C, -1, -1, -1, -1, 1, 1, &query);
    dword_68C530->sub_3AA5B0()->sender()->send(&data_68C53C, (OnlineCallback)sub_32FE0, 0, 10000);
}

}
