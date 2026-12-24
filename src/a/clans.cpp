/* 0x03B150-0x03C221: clans: making one, its members and their state */
#include <string.h>
#include "fesl.h"

/* the fields that were wrong */
class ErrorReader {
public:
    ErrorReader(OnlineMessage *m) { index = 0; message = m; }
    bool next(char *name, int *code, int size);
    OnlineMessage *message;
    int index;
};

/* a clan */
class ClanMessage {
public:
    ClanMessage(OnlineMessage *m);
    OnlineMessage *message;     /* 0x00 */
    __int64 id;                 /* 0x08 ClubId */
    __int64 owner;              /* 0x10 Owner */
    int  access;                /* 0x18 Access */
    int  state;                 /* 0x1C State */
    int  members;               /* 0x20 MemberCount */
    int  index;                 /* 0x24 */
    char name[64];              /* 0x28 Name: our short name */
    char description[256];      /* 0x68 Description: our long one */
};

/* an entry of a list of clans; filled in by the library */
struct ClanEntry {
    int  unk00[2];
    __int64 id;                 /* 0x08 */
    char name[64];              /* 0x10 */
    char description[256];      /* 0x50 */
    int  unk150[4];
};

/* reads the clans out of an answer */
class ClanList {
public:
    ClanList(OnlineMessage *m) { message = m; more = m->sub_3ABF70("nextChunkFlag", false); index = 0; }
    bool next(ClanEntry *out);
    OnlineMessage *message;     /* 0x00 */
    int  index;                 /* 0x04 */
    bool more;                  /* 0x08 */
};

/* a member of a clan; filled in by the library */
struct MemberEntry {
    int  unk00;
    char name[68];              /* 0x04 the length is a guess */
    __int64 id;                 /* 0x48 */
    int  state;                 /* 0x50 1 to 5 */
    int  unk54[3];
};

class MemberList {
public:
    MemberList(OnlineMessage *m) { message = m; index = 0; }
    bool next(MemberEntry *out);
    OnlineMessage *message;     /* 0x00 */
    int  index;                 /* 0x04 */
};

extern "C" {
#include "net.h"
#include "maths.h"

int  sub_37270(char *where, OnlineResult *r, char *text);
char *utf8ToLatin1(unsigned char *src, char *dst);
void sub_3B690(OnlineResult *r, int);

typedef union { Lobby lobby; char all[0x438]; } Clan;
extern FeslCore *dword_68C530;
extern FeslBuffer data_68C5A4;
extern __int64 data_68C5E8;
/* for each question: 1 = answered, and the error */
extern int dword_6971C4, dword_6971C8;          /* a clan is made; its number */
static __int64 data_6971D0;
extern int dword_6971D8, dword_6971DC;          /* deleted */
extern int dword_6971E0, dword_6971E4;          /* a member is gone */
extern int dword_6971E8, dword_6971EC;          /* a member is added */
extern int dword_6971F0, dword_6971F4;          /* the state of a member */
extern int dword_6971F8, dword_6971FC;
static int dword_697200;
static int dword_69720C, dword_697210, dword_697214, dword_697218;      /* clans of a player: how many are wanted, how many there are */
static Clan unk_68E240[32];
extern int dword_6971B0, dword_68DE00, dword_68DE04, dword_6971B8, dword_6971BC;
extern char unk_696940[0x438], unk_68DE08[0x438];
void sub_3B380(void);
void sub_3B790(OnlineResult *r, int);
void sub_3B8C0(OnlineResult *r, int);
int  sub_2D8D0(Lobby *lobby, OnlineId *id, char *name);
extern Clan dword_696D78;                       /* the one that is fetched */
extern int dword_697204, dword_697208;          /* its members are there */
static int dword_6971C0;                        /* after adding a member: the step of fetching the clan again */
}

ClanMessage::ClanMessage(OnlineMessage *m)
{
    message = m;
    id = message->sub_3ABEE0("ClubId", 0);
    message->sub_3AC030("Name", name, 64);
    message->sub_3AC030("Description", description, 255);
    access = message->sub_3ABEB0("Access", 0);
    state = message->sub_3ABEB0("State", 0);
    owner = message->sub_3ABEE0("Owner", 0);
    members = message->sub_3ABEB0("MemberCount", 0);
    index = 0;
}

extern "C" {

/* the clan is ours when we are a member */
static int sub_3B250(int *error, int count, LobbyMember *out)
{
    if (dword_697204) {
        *error = dword_697208;
        if (count > 16)
            count = 16;
        memcpy(out, dword_696D78.lobby.members, count * sizeof(LobbyMember));
        dword_697200 = 0;
        if (sub_2D8D0(&dword_696D78.lobby, sub_35E240(0), 0)) {
            dword_68DE00 = dword_696D78.lobby.id.lo;
            dword_68DE04 = dword_696D78.lobby.id.hi;
            dword_6971B8 = dword_696D78.lobby.id.lo;
            dword_6971BC = dword_696D78.lobby.id.hi;
            memcpy(unk_696940, &dword_696D78, 0x438);
            memcpy(unk_68DE08, &dword_696D78, 0x438);
        }
        return 2;
    }
    return 1;
}

static void sub_3BC40(Xuid *clan)
{
    dword_697204 = 0;
    dword_697208 = 0;
    dword_68C530->sub_3AA700()->v30(&data_68C5A4, *(__int64 *)clan, 0);
    dword_68C530->sub_3AA700()->sender()->send(&data_68C5A4, sub_3B790, 0, 10000);
}

int sub_3B150(int *error, Xuid *clan)
{
    if (dword_6971C4) {
        int code = dword_6971C8;
        if (code == 2009)
            *error = 91;
        else if (code == 890)
            *error = 223;
        else
            *error = code ? 92 : 0;
        *(__int64 *)clan = data_6971D0;
        return 2;
    }
    return 1;
}

int sub_3B1C0(int *error)
{
    if (dword_6971D8) {
        sub_3B380();
        *error = dword_6971DC;
        return 2;
    }
    return 1;
}

int sub_3B220(int *error)
{
    if (dword_6971E0) {
        *error = dword_6971E4;
        return 2;
    }
    return 1;
}

static int sub_3B310(int *error, Lobby *out, int *count)
{
    if (dword_69720C) {
        int n;
        *error = dword_697210;
        n = dword_697218;
        if (n > dword_697214)
            n = dword_697214;
        memcpy(out, unk_68E240, n * 0x438);
        *count = n;
        dword_697214 = 0;
        return 2;
    }
    return 1;
}

void sub_3B370(void) { dword_6971B0 = 1; }

/* no clan */
static __forceinline void clearClan(void)
{
    memset(unk_696940, 0, sizeof(unk_696940));
    memset(unk_68DE08, 0, sizeof(unk_68DE08));
    dword_68DE00 = 0;
    dword_68DE04 = 0;
    dword_6971B8 = 0;
    dword_6971BC = 0;
}

void sub_3B380(void) { clearClan(); }

/* our new clan */
void sub_3B460(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        sub_37270("AddClanCallback", r, "Problem with CLUB_TXN_ADD_CLUB");
        dword_6971C8 = r->sub_3BE4D0();
        if (dword_6971C8 == 21) {
            ErrorReader reader(r);
            int code;
            char name[36];
            int more;
            do {
                more = reader.next(name, &code, 30);
                int other = strcmp(name, "Club.ClubName");
                if (other == 0 && code == 7)
                    dword_6971C8 = 890;
            } while (more);
        }
        dword_6971C4 = 1;
    } else {
        __int64 id = r->sub_3ABEE0("ClubId", 0);
        dword_6971C8 = 0;
        data_6971D0 = id;
        dword_6971C4 = 1;
    }
}

void sub_3B540(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        sub_37270("DeleteClanCallback", r, "Problem with CLUB_TXN_REMOVE_CLUB");
        dword_6971DC = r->sub_3BE4D0();
    }
    dword_6971D8 = 1;
}

void sub_3B580(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        sub_37270("RemoveUserCallback", r, "Problem with CLUB_TXN_REMOVE_MEMBER");
        dword_6971E4 = r->sub_3BE4D0();
    }
    dword_6971E0 = 1;
}

void sub_3B5C0(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        sub_37270("AddMemberGeneralCallback", r, "Problem with CLUB_TXN_ADD_MEMBER");
        dword_6971EC = r->sub_3BE4D0();
        if (dword_6971EC == 2012 || dword_6971EC == 2006) {
            dword_6971EC = 888;
            dword_6971E8 = 1;
        } else {
            dword_6971E8 = 1;
            if (dword_6971EC == 2014)
                dword_6971EC = 889;
        }
    } else {
        dword_6971EC = 0;
        dword_6971E8 = 1;
    }
}

void sub_3B650(OnlineResult *r)
{
    if (r->sub_3ABE60()) {
        sub_37270("ChangeMemberStateGeneralCallback", r, "Problem with CLUB_TXN_CHANGE_MEMBER_STATE");
        dword_6971F4 = r->sub_3BE4D0();
    }
    dword_6971F0 = 1;
}

/* the clan that was asked for */
void sub_3B690(OnlineResult *r, int)
{
    char text[20];

    if (r->sub_3ABE60()) {
        sub_37270("ClanGetClanInfoCallback", r, "Problem with CLUB_TXN_GET_CLUB");
        dword_6971FC = r->sub_3BE4D0();
        dword_6971F8 = 1;
        if (dword_6971FC == 2006)
            dword_6971FC = 888;
    } else {
        ClanMessage m(r);
        *(__int64 *)&dword_696D78.lobby.id = m.id;
        *(__int64 *)&dword_696D78.lobby.leader = m.owner;
        strncpy(text, m.name, 16);
        text[16] = 0;
        utf8ToLatin1((unsigned char *)text, dword_696D78.lobby.tag);
        strncpy(text, m.description, 16);
        text[16] = 0;
        utf8ToLatin1((unsigned char *)text, dword_696D78.lobby.name);
        dword_696D78.lobby.count = m.members;
        dword_6971F8 = 1;
    }
}

/* its members */
void sub_3B790(OnlineResult *r, int)
{
    if (r->sub_3ABE60()) {
        sub_37270("ClanGetClanMembersCallback", r, "Problem with CLUB_TXN_GET_MEMBERS");
        dword_697208 = r->sub_3BE4D0();
        if (dword_697208 == 2012 || dword_697208 == 2006) {
            dword_697208 = 888;
            dword_697204 = 1;
            return;
        }
    } else {
        MemberList list(r);
        MemberEntry m;
        int n = 0;

        while (list.next(&m)) {
            if (n >= 16)
                break;
            *(__int64 *)&dword_696D78.lobby.members[n].id = m.id;
            strncpy(dword_696D78.lobby.members[n].name, m.name, 30);
            switch (m.state) {
            case 1: dword_696D78.lobby.members[n].kind = 0; break;
            case 2: dword_696D78.lobby.members[n].kind = 1; break;
            case 3: dword_696D78.lobby.members[n].kind = 2; break;
            case 4: dword_696D78.lobby.members[n].kind = 4; break;
            case 5: dword_696D78.lobby.members[n].kind = 3; break;
            }
            n++;
        }
        dword_696D78.lobby.count = n;
    }
    dword_697204 = 1;
}

/* the clans that were found */
void sub_3B8C0(OnlineResult *r, int)
{
    if (r->sub_3ABE60()) {
        sub_37270("ListClubsGeneralCallback", r, "Problem with CLUB_TXN_LIST_CLUBS");
        dword_697210 = r->sub_3BE4D0();
        dword_69720C = 1;
    } else {
        ClanList list(r);
        ClanEntry m;
        char text[20];
        int n = 0;

        while (list.next(&m)) {
            if (n >= dword_697214)
                break;
            *(__int64 *)&unk_68E240[n].lobby.id = m.id;
            strncpy(text, m.name, 16);
            text[16] = 0;
            utf8ToLatin1((unsigned char *)text, unk_68E240[n].lobby.tag);
            strncpy(text, m.description, 16);
            utf8ToLatin1((unsigned char *)text, unk_68E240[n].lobby.name);
            n++;
        }
        dword_697218 = n;
        dword_69720C = 1;
    }
}

void sub_3B9D0(int, char *name)
{
    char *text;

    dword_6971C4 = 0;
    dword_6971C8 = 0;
    data_6971D0 = 0;
    text = (char *)latin1ToUtf8((unsigned char *)name);
    dword_68C530->sub_3AA700()->create(&data_68C5A4, text, text, 2, 1, 0, 0);
    dword_68C530->sub_3AA700()->sender()->send(&data_68C5A4, (OnlineCallback)sub_3B460, 0, 10000);
}

/* somebody leaves a clan */
/* deletes a clan */
void sub_3BA50(Xuid *clan)
{
    dword_6971D8 = 0;
    dword_6971DC = 0;
    dword_68C530->sub_3AA700()->destroy(&data_68C5A4, *(__int64 *)clan);
    dword_68C530->sub_3AA700()->sender()->send(&data_68C5A4, (OnlineCallback)sub_3B540, 0, 10000);
}

void sub_3BAC0(Xuid *clan, Xuid *user)
{
    OnlineId *own;

    dword_6971E0 = 0;
    dword_6971E4 = 0;
    own = sub_35E240(0);
    if (own->unk00[0] == user->lo && own->unk00[1] == user->hi) {
        sub_3B380();
    } else {
        sub_35E240(0);          /* four calls for nothing */
        sub_35E240(0);
        sub_35E240(0);
        sub_35E240(0);
    }
    dword_68C530->sub_3AA700()->remove(&data_68C5A4, *(__int64 *)clan, *(__int64 *)user);
    dword_68C530->sub_3AA700()->sender()->send(&data_68C5A4, (OnlineCallback)sub_3B580, 0, 10000);
}

int sub_3BBA0(int *error)
{
    if (dword_6971F0) {
        *error = dword_6971F4;
        return 2;
    }
    return 1;
}

void sub_3BBD0(Xuid *clan)
{
    dword_697200 = 0;
    dword_6971F8 = 0;
    dword_6971FC = 0;
    dword_68C530->sub_3AA700()->v2C(&data_68C5A4, *(__int64 *)clan);
    dword_68C530->sub_3AA700()->sender()->send(&data_68C5A4, sub_3B690, 0, 10000);
}

/* the clan of a player; 0 when he has none */
int sub_3BCA0(int *error, Xuid *out)
{
    union { Lobby lobby; char all[0x438]; } clan;
    int count = 1;
    int state = sub_3B310(error, &clan.lobby, &count);

    if (state == 2 && *error == 0) {
        if (count == 0) {
            out->lo = 0;
            out->hi = 0;
        } else {
            *out = clan.lobby.id;
        }
    }
    return state;
}

int sub_3BD10(int *error, Lobby *out, int *count) { return sub_3B310(error, out, count); }

static void sub_3BD30(Xuid *clan, Xuid *user, int state)
{
    __int64 id;

    dword_6971F0 = 0;
    dword_6971F4 = 0;
    if (user)
        id = *(__int64 *)user;
    else
        id = data_68C5E8;
    dword_68C530->sub_3AA700()->setState(&data_68C5A4, *(__int64 *)clan, id, state);
    dword_68C530->sub_3AA700()->sender()->send(&data_68C5A4, (OnlineCallback)sub_3B650, 0, 10000);
}

/* we join a clan (guess) */
void sub_3BE70(Xuid *clan)
{
    __int64 user = data_68C5E8;

    dword_6971E8 = 0;
    dword_6971EC = 0;
    dword_68C530->sub_3AA700()->add(&data_68C5A4, *(__int64 *)clan, user, 0, 0);
    dword_68C530->sub_3AA700()->sender()->send(&data_68C5A4, (OnlineCallback)sub_3B5C0, 0, 10000);
    dword_6971B8 = clan->lo;
    dword_6971BC = clan->hi;
    dword_6971C0 = 0;
}

void sub_3BF10(Xuid *clan, Xuid *user, int member) { sub_3BD30(clan, user, member == 0 ? 5 : 1); }

/* a clan with its members: 1 = wait, 2 = there */
int sub_3BF40(int *error, Lobby *out)
{
    if (dword_697200) {
        int state = sub_3B250(error, dword_696D78.lobby.count, out->members);
        if (state == 2 && sub_2D8D0(&dword_696D78.lobby, sub_35E240(0), 0)) {
            dword_68DE00 = out->id.lo;
            dword_68DE04 = out->id.hi;
            dword_6971B8 = out->id.lo;
            dword_6971BC = out->id.hi;
            memcpy(unk_696940, &dword_696D78, 0x438);
            memcpy(unk_68DE08, &dword_696D78, 0x438);
        }
        return state;
    }
    if (dword_6971F8) {
        int code = dword_6971FC;
        *error = code;
        memcpy(out, &dword_696D78, 0x438);
        if (code == 0) {
            sub_3BC40(&dword_696D78.lobby.id);
            dword_697200 = 1;
        } else {
            return 2;
        }
    }
    return 1;
}

/* look for clans, by name or those of a player */
static void sub_3BDB0(char *name, int byName, Xuid *user, int max)
{
    __int64 id;

    dword_69720C = 0;
    dword_697218 = 0;
    dword_697210 = 0;
    dword_697214 = max;
    if (max > 32)
        dword_697214 = 32;
    if (user)
        id = *(__int64 *)user;
    else
        id = data_68C5E8;
    dword_68C530->sub_3AA700()->find(&data_68C5A4, byName != 0, (char *)latin1ToUtf8((unsigned char *)name), id, 0, dword_697214);
    dword_68C530->sub_3AA700()->sender()->send(&data_68C5A4, sub_3B8C0, 0, 10000);
}

/* looks for the clan of a player */
void sub_3C030(OnlineId *id) { sub_3BDB0(0, 1, (Xuid *)id, 1); }

void sub_3C050(char *name, int max) { sub_3BDB0(name, 0, 0, max); }

/* fetches our own clan, one step with each call: 1 = done */
int sub_3C070(void)
{
    int error;

    switch (dword_6971B0) {
    case 1:
        sub_3B380();
        sub_3BDB0(0, 1, (Xuid *)sub_35E240(0), 1);
        dword_6971B0 = 2;
        break;
    case 2:
        if (sub_3BCA0(&error, (Xuid *)&dword_6971B8) == 2 && error == 0)
            dword_6971B0 = 3;
        break;
    case 3:
        if (dword_6971B8 || dword_6971BC) {
            sub_3BBD0((Xuid *)&dword_6971B8);
            dword_6971B0 = 4;
        } else {
            dword_6971B0 = 5;
        }
        break;
    case 4:
        if (sub_3BF40(&error, (Lobby *)unk_68DE08) == 2 && error == 0)
            dword_6971B0 = 5;
        break;
    case 5:
        return 1;
    }
    return 0;
}

/* a member was added: when that is done, fetch the clan again. 1 = wait, 2 = done, -1 = an error */
int sub_3C150(int *error)
{
    int code;

    switch (dword_6971C0) {
    case 0:
        if (dword_6971E8) {
            code = dword_6971EC;
            *error = code;
            if (code == 0) {
                dword_6971C0 = 1;
            } else {
                clearClan();
                return -1;
            }
        }
        break;
    case 1:
        sub_3BBD0((Xuid *)&dword_6971B8);
        dword_6971C0 = 2;
        break;
    case 2:
        code = 0;
        if (sub_3BF40(&code, (Lobby *)unk_68DE08) == 2) {
            if (code == 0) {
                *error = 0;
                return 2;
            }
            *error = code;
            return -1;
        }
        break;
    }
    return 1;
}

}
