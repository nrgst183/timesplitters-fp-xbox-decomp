/* flags: /GX */
/* 0x0379C0-0x03B12F: what the messages of the server say, the list of friends, their icons, and the list of players we have muted. The classes read a message in their constructor;
   their names are guesses, the comments give the tags of the message */
#include <string.h>
#include <stdio.h>
#include <xtl.h>
#include "engine.h"

extern "C" {
#include "net.h"
#include "accounts.h"
#include "maths.h"
#include "game.h"
#include "draw.h"
#include "texture.h"
#include "system.h"

void *memmove(void *, const void *, unsigned int);
#define MAX_FRIENDS 101                         /* of the list, 0x35A8 bytes */

/* somebody we have muted, 40 bytes, 100 at dword_68DD18 */
typedef struct Muted {
    unsigned char flags;        /* 0x00 1: being taken out, 4 = in use */
    char pad01[7];
    char name[32];              /* 0x08 */
} Muted;

static int dword_68DDB4;
static int dword_68DD20;                        /* the number of our game */
static int dword_68DDAC, dword_68DDB0;          /* the list of friends is there; how many */
static int dword_68DDEC;                        /* its last error */
static FriendInfo *dword_68DDE4;
static int dword_68DDB8, dword_68DDBC, dword_68DDC4, dword_68DDF4;     /* a second list: there, how many, error, ticks waited */
static FriendInfo *dword_68DDC8;
static int dword_68DDCC, dword_68DDD0, dword_68DDF8;                   /* an answer: there, error, ticks waited */
static int dword_68DD1C, dword_68DD24, dword_68C684, dword_68C680;     /* muted: there, how many, error, next place */
static Muted *dword_68DD18;
extern Friend *g_friends;

char *sub_3D7B0(int text);

/* asking the server; sub_39760 gets the answers and knows them by the numbers in 0x4C02D0 */
extern struct { const char *tag; int kind; } dword_4C02D0[23];
class FriendListener : public FeslStateListener {       /* table 0x47788C */
public:
    virtual void v00(int state, int, int *status);
};
extern FriendListener dword_4C0448;
extern FeslFriends *dword_68DDF0;
extern FeslCore *dword_68C530;
extern FeslId data_68C5D8;
extern FeslBuffer data_68C5A4, data_68C53C;
static int dword_68DDA8;
static int dword_68C6C0, dword_68DDE8;
static int dword_68DDC0;
extern char byte_68C688[56], byte_68C6C4[56], byte_68C700[0x1618];
static char byte_68DD28[128];                   /* where messages are sent on to */
static int dword_68DDD4, dword_68DDD8, dword_68DDDC, dword_68DDE0;     /* that is set, its error; it is read, it is on */

void sub_39260(OnlineResult *r, int arg);
int  sub_37270(char *where, OnlineResult *r, char *text);
void sub_35EA20(int);
int  sub_35E620(void);
extern char byte_68C5F8[64];
int  sub_32080(char *name, int size, char *address, int addressSize);
void sub_3ABB0(int);
char *utf8ToLatin1(unsigned char *src, char *dst);
void sub_389C0(int player, char *name, int answer);
Muted *sub_393C0(char *name);
Muted *sub_394C0(char *name);

/* pictures in texture 677 */
typedef struct OnlineIcon { int u0, v0, u1, v1, x, y; } OnlineIcon;    /* 24 bytes */
extern OnlineIcon dword_4C0388[7];
extern OnlineIcon dword_4C0430;
}

void sub_39760(OnlineResult *r, int kind);

/* what the server knows about us */
class UserMessage {
public:
    UserMessage(OnlineMessage *m);
    OnlineMessage *message;     /* 0x000 */
    char user[128];             /* 0x004 USER */
    char title[128];            /* 0x084 TITL */
    int  number;                /* 0x104 TIID */
};

/* how many answers follow */
class SizeMessage {
public:
    SizeMessage(OnlineMessage *m);
    OnlineMessage *message;     /* 0x00 */
    int size;                   /* 0x04 SIZE */
};

/* a player who was found */
class FoundMessage {
public:
    FoundMessage(OnlineMessage *m);
    OnlineMessage *message;     /* 0x000 */
    char user[128];             /* 0x004 USER */
    char domain[128];           /* 0x084 DOMN */
    char resource[128];         /* 0x104 RSRC */
};

/* a member of a group comes, goes or changes */
class GroupMessage {
public:
    GroupMessage(OnlineMessage *m);
    int change();
    int attribute();
    OnlineMessage *message;     /* 0x000 */
    char user[132];             /* 0x004 USER */
    __int64 uid;                /* 0x088 UID */
    char group[128];            /* 0x090 GROUP; up to 256 are read */
    char chng[8];               /* 0x110 CHNG */
    char attr[8];               /* 0x118 ATTR */
};

/* what somebody is doing */
class PresenceMessage {
public:
    PresenceMessage(OnlineMessage *m);
    int show();
    OnlineMessage *message;     /* 0x000 */
    char user[128];             /* 0x004 USER */
    char domain[128];           /* 0x084 DOMN */
    char resource[128];         /* 0x104 RSRC */
    char text[8];               /* 0x184 SHOW */
    char state[128];            /* 0x18C STAT */
    char product[128];          /* 0x20C PROD */
    char session[128];          /* 0x28C SESS */
    char title[128];            /* 0x30C TITL */
    int  number;                /* 0x38C TIID */
    char extra[256];            /* 0x390 EXTR the address of his match */
    int  flags;                 /* 0x490 ATTR 1: V, 2: J, 4: P, all: A */
};

class RosterMessage {
public:
    RosterMessage(OnlineMessage *m);
    int attribute();
    OnlineMessage *message;     /* 0x000 */
    char user[132];             /* 0x004 USER */
    __int64 uid;                /* 0x088 UID */
    char domain[128];           /* 0x090 DOMN */
    char resource[128];         /* 0x110 RSRC */
    char group[256];            /* 0x190 GROUP */
    char attr[8];               /* 0x290 ATTR */
};

class InviteMessage {
public:
    InviteMessage(OnlineMessage *m);
    int kind();
    OnlineMessage *message;     /* 0x000 */
    char host[128];             /* 0x004 HOST */
    char user[128];             /* 0x084 USER */
    char type[128];             /* 0x104 TYPE */
    char session[128];          /* 0x184 SESS */
    int  title;                 /* 0x204 TIID */
    char game[256];             /* 0x208 GSTR */
};

class TextMessage {
public:
    TextMessage(OnlineMessage *m);
    OnlineMessage *message;     /* 0x000 */
    char type[8];               /* 0x004 TYPE */
    char user[128];             /* 0x00C USER */
    char domain[128];           /* 0x08C DOMN */
    char resource[128];         /* 0x10C RSRC */
    int  time;                  /* 0x18C TIME */
    char subject[32];           /* 0x190 SUBJ */
    char body[256];             /* 0x1B0 BODY */
    int  noReply;               /* 0x2B0 NOREPLY */
};

class AddressMessage {
public:
    AddressMessage(OnlineMessage *m);
    OnlineMessage *message;     /* 0x00 */
    char address[64];           /* 0x04 ADDR */
    bool on() { return enabled[0] == 'T'; }
    char enabled[8];            /* 0x44 ENAB */
};

class AdminMessage {
public:
    AdminMessage(OnlineMessage *m);
    int kind();
    OnlineMessage *message;     /* 0x00 */
    char type[128];             /* 0x04 TYPE */
    int  seconds;               /* 0x84 SECS */
};

extern "C" {

/* the text for an answer of the server (guess); set: which list of numbers */
char *sub_379C0(int code, int set)
{
    if (set == 0) {
        switch (code) {
        case 0: return sub_3D7B0(7205);
        case 1: return sub_3D7B0(7206);
        case 2: return sub_3D7B0(7208);
        case 3: return sub_3D7B0(7207);
        case 4: return sub_3D7B0(7209);
        case 5: return sub_3D7B0(7210);
        case 6: return sub_3D7B0(7211);
        case 7: return sub_3D7B0(7212);
        case 8: return sub_3D7B0(7213);
        case 9: return sub_3D7B0(7214);
        }
    } else if (set == 1) {
        if (code == 10)
            return sub_3D7B0(7215);
    } else if (set == 2) {
        if (code == 11)
            return sub_3D7B0(7307);
    }
    return 0;
}

}

UserMessage::UserMessage(OnlineMessage *m)
{
    message = m;
    message->sub_3AC030("USER", user, 128);
    if (!message->sub_3AC030("TITL", title, 128))
        title[0] = 0;
    number = message->sub_3ABEB0("TIID", 0);
}

SizeMessage::SizeMessage(OnlineMessage *m)
{
    message = m;
    size = message->sub_3ABEB0("SIZE", 0);
}

FoundMessage::FoundMessage(OnlineMessage *m)
{
    message = m;
    message->sub_3AC030("USER", user, 128);
    if (!message->sub_3AC030("DOMN", domain, 128))
        strcat(domain, "messaging.ea.com");
    if (!message->sub_3AC030("RSRC", resource, 128))
        resource[0] = 0;
}

PresenceMessage::PresenceMessage(OnlineMessage *m)
{
    char attr[16];

    message = m;
    message->sub_3AC030("USER", user, 128);
    if (!message->sub_3AC030("DOMN", domain, 128))
        strcat(domain, "messaging.ea.com");
    if (!message->sub_3AC030("RSRC", resource, 128))
        resource[0] = 0;
    message->sub_3AC030("SHOW", text, 8);
    message->sub_3AC030("STAT", state, 128);
    if (!message->sub_3AC030("PROD", product, 128))
        product[0] = 0;
    if (!message->sub_3AC030("SESS", session, 128))
        session[0] = 0;
    if (!message->sub_3AC030("TITL", title, 128))
        title[0] = 0;
    number = message->sub_3ABEB0("TIID", 0);
    if (!message->sub_3AC030("EXTR", extra, 256))
        extra[0] = 0;
    flags = 0;
    if (message->sub_3AC030("ATTR", attr, 16)) {
        if (strchr(attr, 'V'))
            flags |= 1;
        if (strchr(attr, 'J'))
            flags |= 2;
        if (strchr(attr, 'P'))
            flags |= 4;
        if (strchr(attr, 'A'))
            flags |= 7;
    }
}

int PresenceMessage::show()
{
    if (strcmp("DISC", text) == 0)
        return 1;
    if (strcmp("CHAT", text) == 0)
        return 2;
    if (strcmp("AWAY", text) == 0)
        return 3;
    if (strcmp("XA", text) == 0)
        return 4;
    if (strcmp("DND", text) == 0)
        return 5;
    return strcmp("GAME", text) == 0 ? 6 : 0;
}

GroupMessage::GroupMessage(OnlineMessage *m)
{
    message = m;
    message->sub_3AC030("USER", user, 128);
    uid = message->sub_3ABEE0("UID", 0);
    if (!message->sub_3AC030("GROUP", group, 256))
        group[0] = 0;
    message->sub_3AC030("CHNG", chng, 8);
    if (!message->sub_3AC030("ATTR", attr, 8))
        attr[0] = 0;
}

int GroupMessage::change()
{
    if (!chng[0])
        return 0;
    if (strchr(chng, 'A'))
        return 1;
    if (strchr(chng, 'D'))
        return 2;
    return strchr(chng, 'X') ? 3 : 0;
}

int GroupMessage::attribute()
{
    if (!attr[0])
        return 0;
    if (strchr(attr, 'S'))
        return 4;
    if (strchr(attr, 'R'))
        return 5;
    return strchr(attr, 'T') ? 6 : 0;
}

RosterMessage::RosterMessage(OnlineMessage *m)
{
    message = m;
    message->sub_3AC030("USER", user, 128);
    uid = message->sub_3ABEE0("UID", 0);
    if (!message->sub_3AC030("DOMN", domain, 128))
        strcat(domain, "messaging.ea.com");
    if (!message->sub_3AC030("RSRC", resource, 128))
        resource[0] = 0;
    if (!message->sub_3AC030("GROUP", group, 256))
        group[0] = 0;
    if (!message->sub_3AC030("ATTR", attr, 8))
        group[0] = 0;           /* not attr: as in the original */
}

int RosterMessage::attribute()
{
    if (!attr[0])
        return 0;
    if (strchr(attr, 'A'))
        return 1;
    if (strchr(attr, 'M'))
        return 2;
    if (strchr(attr, 'I'))
        return 3;
    if (strchr(attr, 'S'))
        return 4;
    if (strchr(attr, 'R'))
        return 5;
    return strchr(attr, 'T') ? 6 : 0;
}

InviteMessage::InviteMessage(OnlineMessage *m)
{
    message = m;
    message->sub_3AC030("HOST", host, 128);
    message->sub_3AC030("USER", user, 128);
    message->sub_3AC030("TYPE", type, 8);
    message->sub_3AC030("SESS", session, 128);
    title = message->sub_3ABEB0("TIID", 0);
    if (!message->sub_3AC030("GSTR", game, 256))
        game[0] = 0;
}

int InviteMessage::kind()
{
    if (!type[0])
        return 0;
    if (strchr(type, 'I'))
        return 1;
    if (strchr(type, 'R'))
        return 2;
    if (strchr(type, 'A'))
        return 3;
    return strchr(type, 'D') ? 4 : 0;
}

TextMessage::TextMessage(OnlineMessage *m)
{
    message = m;
    message->sub_3AC030("TYPE", type, 8);
    message->sub_3AC030("USER", user, 128);
    if (!message->sub_3AC030("DOMN", domain, 128))
        strcat(domain, "messaging.ea.com");
    if (!message->sub_3AC030("RSRC", resource, 128))
        resource[0] = 0;
    time = message->sub_3ABEB0("TIME", 1);
    message->sub_3AC030("SUBJ", subject, 32);
    message->sub_3AC030("BODY", body, 256);
    noReply = message->sub_3ABEB0("NOREPLY", 1);
}

AddressMessage::AddressMessage(OnlineMessage *m)
{
    message = m;
    message->sub_3AC030("ADDR", address, 64);
    message->sub_3AC030("ENAB", enabled, 8);
}

AdminMessage::AdminMessage(OnlineMessage *m)
{
    message = m;
    message->sub_3AC030("TYPE", type, 8);
    seconds = message->sub_3ABEB0("SECS", 0);
}

int AdminMessage::kind()
{
    if (strcmp("BOOT", type) == 0)
        return 1;
    if (strcmp("GAG", type) == 0)
        return 2;
    if (strcmp("UNGAG", type) == 0)
        return 3;
    return strcmp("DUPL", type) == 0 ? 4 : 0;
}

extern "C" {

Friend *sub_38460(void)
{
    int i;
    for (i = 0; i < 20; i++) {
        if (!(g_friends[i].flags & 1)) {
            Friend *f = &g_friends[i];
            f->index = i;
            f->flags = 1;
            f->unk198 = 0;
            return f;
        }
    }
    return 0;
}

void sub_384B0(int *addr, char *text)
{
    if (addr && text)
        sprintf(text, "%d;%d", addr[0], addr[1]);
}

void sub_384E0(char *text, int *a, int *b)
{
    if (text) {
        if (sscanf(text, "%d;%d", a, b) <= 1) {
            *b = 0;
            *a = 0;
        }
    }
}

/* the friend with a name, which can have an address behind it; index: his place */
FriendInfo *sub_38520(char *name, int *index)
{
    char own[56], *at;
    int i;

    if (name) {
        strncpy(own, name, 55);
        at = strchr(own, '@');
        if (at)
            *at = 0;
        for (i = 0; i < dword_68DDB0; i++) {
            if (strcmp(own, dword_68DDE4[i].name) == 0) {
                *index = i;
                return &dword_68DDE4[i];
            }
        }
    }
    return 0;
}

/* the friend with a name; his place is not wanted */
static inline FriendInfo *findFriend(char *name)
{
    int index;

    return sub_38520(name, &index);
}

/* the next name of a list with semicolons, from place *pos on */
int sub_385D0(char *text, int *pos, char *name)
{
    char *end, *at;

    if (!text[*pos])
        return 0;
    end = strchr(&text[*pos], ';');
    if (!end) {
        strncpy(name, &text[*pos], 55);
        *pos += strlen(name);
        at = strchr(name, '@');
        if (at)
            *at = 0;
    } else {
        strncpy(name, &text[*pos], end - &text[*pos]);
        *pos = end - text + 1;
        at = strchr(name, '@');
        if (at)
            *at = 0;
    }
    return 1;
}

/* takes a friend out of the list */
void sub_38670(int i)
{
    if (i >= 0 && i < dword_68DDB0) {
        if (i != dword_68DDB0 - 1)
            memmove(&dword_68DDE4[i], &dword_68DDE4[i + 1], (dword_68DDB0 - i - 1) * sizeof(FriendInfo));
        else
            memset(&dword_68DDE4[i], 0, sizeof(FriendInfo));
        dword_68DDB0--;
    }
}

void sub_386E0(void)
{
    dword_68DDE4 = (FriendInfo *)memDebugAlloc(MAX_FRIENDS * sizeof(FriendInfo));
    memset(dword_68DDE4, 0, MAX_FRIENDS * sizeof(FriendInfo));
    dword_68DDC8 = (FriendInfo *)memDebugAlloc(20 * sizeof(FriendInfo));
    memset(dword_68DDC8, 0, 20 * sizeof(FriendInfo));
    dword_68DD18 = (Muted *)memDebugAlloc(100 * sizeof(Muted));
    memset(dword_68DDC8, 0, 100 * sizeof(Muted));       /* not dword_68DD18, and too much: as in the original */
    g_friends = (Friend *)memDebugAlloc(20 * sizeof(Friend));
    memset(g_friends, 0, 20 * sizeof(Friend));
}

int sub_387D0(void)
{
    if (dword_68DDAC && dword_68DDB0)
        return dword_68DDB0;
    return -1;
}

/* letters our font does not have */
static char *sub_387F0(char *text, int size)
{
    unsigned char *p = (unsigned char *)text;

    while (*p && size) {
        if (*p >= 0x7B && *p <= 0x7E)
            *p += 25;
        else if (*p >= 0x7F && *p <= 0xA0)
            *p = ' ';
        p++;
        size--;
    }
    return text;
}

int sub_38830(int player, void *out, void *error, int i)
{
    if (dword_68DDAC) {
        *(int *)error = dword_68DDEC;
        if (!dword_68DDB0)
            return -1;
        if (out) {
            *(FriendInfo *)out = dword_68DDE4[i];
            sub_387F0((char *)out + 64, 32);
        }
        return 1;
    }
    return 0;
}

/* the whole list; how many */
int sub_38890(int player, FriendInfo *out, int *error)
{
    int i;

    if (dword_68DDAC) {
        *error = dword_68DDEC;
        if (!dword_68DDB0)
            return -1;
        if (out) {
            memcpy(out, dword_68DDE4, dword_68DDB0 * sizeof(FriendInfo));
            i = dword_68DDB0;
            while (i--)
                sub_387F0((char *)&out[i] + 64, 32);
        }
        return dword_68DDB0;
    }
    return 0;
}

int sub_38940(int player, void *out, int *error)
{
    if (dword_68DDB8) {
        *error = dword_68DDC4;
        if (dword_68DDBC) {
            memcpy(out, dword_68DDC8, dword_68DDBC * sizeof(FriendInfo));
            return dword_68DDBC;
        }
        return -1;
    }
    if (++dword_68DDF4 > dword_4E8CEC * 30) {
        dword_68DDC4 = 1;
        return -1;
    }
    return 0;
}

/* empty; the linker put every empty function of the game at this address (debugNull, emptyMode104, paneBroken) */
void sub_389B0(void) {}

/* answers an invitation: 0 no, 1 yes, 2 (guesses) */
void sub_389C0(int player, char *name, int answer)
{
    int code, index;

    if (!name)
        return;
    strncpy(byte_68C6C4, name, 55);
    strcat(byte_68C6C4, "@messaging.ea.com/");
    strcat(byte_68C6C4, "XBL");
    switch (answer) {
    case 0: code = 1; break;
    case 1: code = 0; break;
    case 2: code = 2; break;
    default: code = 1; break;
    }
    FriendInfo *m = sub_38520(name, &index);
    if (m)
        m->flags &= ~8;
    dword_68DDF0->answerInvite(&data_68C5A4, byte_68C6C4, code);
    dword_68DDF0->sender()->send(&data_68C5A4, 0, 0, 10000);
}

/* takes an invitation back */
void sub_38AB0(int player, char *name)
{
    int index;

    strncpy(byte_68C700, name, sizeof(byte_68C700));
    strcat(byte_68C700, "@messaging.ea.com/");
    strcat(byte_68C700, "XBL");
    dword_68DDF0->cancelInvite(&data_68C5A4, byte_68C700, " ");
    sub_37270("CancelGameInvite", (OnlineResult *)&data_68C5A4, "Error Input CancelGameInvite");
    dword_68DDF0->sender()->send(&data_68C5A4, 0, 0, 10000);
    FriendInfo *m = sub_38520(name, &index);
    if (m)
        m->flags &= ~2;
}

int sub_38B90(int, char *name)
{
    FriendInfo *m = findFriend(name);
    if (!m)
        return 0;
    return m->unk78[0] == dword_68DD20;
}

int sub_38BC0(int, char *name)
{
    FriendInfo *m = findFriend(name);
    if (m && m->unk78[1] && m->unk78[2])
        return 1;
    return 0;
}

char *sub_38C00(int, char *name)
{
    FriendInfo *m = findFriend(name);
    if (!m)
        return 0;
    return (char *)m + 64;
}

void sub_38C20(int, char *name, int *addr)
{
    FriendInfo *m = findFriend(name);
    if (m) {
        addr[0] = m->unk78[1];
        addr[1] = m->unk78[2];
    }
}

void sub_38C50(int player, int i, OnlineId *id)
{
    if (dword_68DDAC)
        *id = dword_68DDE4[i].id;
    else
        memset(id, 0, sizeof(*id));
}

int  sub_38D00(int player) { return dword_68DDB4 == 1; }

/* joins the match of a friend who plays this game (guess) */
void sub_38CB0(int player, char *name)
{
    FriendInfo *m = findFriend(name);
    if (m && m->unk78[0] == dword_68DD20) {
        int lobby = m->unk78[1], match = m->unk78[2];
        dword_68C530->sub_3AA740()->join(lobby, match);
    }
}

/* does somebody invite us? fresh: only in the last ten seconds */
int sub_38D10(int player, int fresh)
{
    int i;

    if (!dword_68DDAC)
        return 0;
    for (i = 0; i < dword_68DDB0; i++) {
        if ((dword_68DDE4[i].flags & 8) && (!fresh || U16(&dword_68DDE4[i], 0x84) < dword_4E8CEC * 10))
            return 1;
    }
    return 0;
}

int sub_38E40(int *error)
{
    if (dword_68DDCC) {
        *error = dword_68DDD0;
        return dword_68DDD0 ? -1 : 2;
    }
    if (++dword_68DDF8 > dword_4E8CEC * 30) {
        *error = 185;
        return -1;
    }
    return 1;
}

/* is there a message? fresh: from the last ten seconds, unseen: not read yet */
int sub_38E90(int fresh, int unseen)
{
    int i;

    if (sub_31FE0())
        return 0;
    for (i = 0; i < 20; i++) {
        Friend *f = &g_friends[i];
        if (f->flags & 1) {
            int isFresh = fresh && f->unk198 < dword_4E8CEC * 10;
            int isUnseen = unseen && !(f->flags & 4);
            if (fresh && unseen) {
                if (isFresh && isUnseen)
                    return 1;
            } else if (isFresh || isUnseen) {
                return 1;
            }
        }
    }
    return 0;
}

void sub_38F30(int i) { memset(&g_friends[i], 0, sizeof(Friend)); }
void sub_38F50(Friend *out, int i) { *out = g_friends[i]; }

/* the messages there are */
int sub_38F80(void)
{
    int i, n = 0;

    for (i = 0; i < 20; i++) {
        if (g_friends[i].flags & 1)
            n++;
    }
    return n;
}

/* n-th friend in use */
Friend *sub_38FD0(int n)
{
    int i, count = 0;
    for (i = 0; i < 20; i++) {
        if (g_friends[i].flags & 1) {
            if (count == n)
                return &g_friends[i];
            count++;
        }
    }
    return 0;
}

void sub_39010(int x, int y, unsigned int colour)
{
    sub_1ED50(texGetId(677));
    sub_19D70(1);
    sub_1F090(x, y, x + (int)((dword_4C0430.u1 - dword_4C0430.u0) * dword_4C0460), y + dword_4C0430.v1 - dword_4C0430.v0,
              dword_4C0430.u0 << 4, dword_4C0430.v0 << 4, dword_4C0430.u1 << 4, dword_4C0430.v1 << 4, colour);
}

void sub_39090(int icon, int x, int y, unsigned int colour)
{
    int texture = texGetId(677);
    OnlineIcon *p = &dword_4C0388[icon];

    int left = x + p->x, top = y + p->y;

    sub_1ED50(texture);
    sub_19D70(1);
    sub_1F090(left, top, left + (int)((p->u1 - p->u0) * dword_4C0460), top + p->v1 - p->v0, p->u0 << 4, p->v0 << 4, p->u1 << 4, p->v1 << 4, colour);
}

/* an icon in the middle of a line, no higher than nine tenths of it */
void sub_39130(int icon, int x, int top, int bottom, int colour)
{
    int texture = texGetId(677);
    OnlineIcon *p = &dword_4C0388[icon];
    int height = p->v1 - p->v0;
    int left = p->x + x;
    int width = p->u1 - p->u0;
    int room = (int)((bottom - top) * 0.9f);
    int y;

    height = height > room ? room : height;
    y = top - (int)((room - height) * -0.5f);
    width = width > height ? height : width;
    width = (int)(width * dword_4C0460);
    sub_1ED50(texture);
    sub_19D70(1);
    sub_1F090(left, y, left + width, y + height, p->u0 << 4, p->v0 << 4, p->u1 << 4, p->v1 << 4, colour);
}

int sub_39210(int player, Muted *out, int *error)
{
    if (dword_68DD1C) {
        *error = dword_68C684;
        if (!dword_68DD24)
            return -1;
        if (out)
            memcpy(out, dword_68DD18, dword_68DD24 * sizeof(Muted));
        return dword_68DD24;
    }
    return 0;
}

Muted *sub_393C0(char *name)
{
    int i;

    if (!name)
        return 0;
    for (i = 0; i < 100; i++) {
        if (strcmp(name, dword_68DD18[i].name) == 0 && (dword_68DD18[i].flags & 4))
            return &dword_68DD18[i];
    }
    return 0;
}

/* notes a muted player: in a free place, or over the oldest */

/* src/a/friendlist.cpp */
int sub_394A0(int player, OnlineId *id, char *name)
{
    if (sub_393C0(name) || !name)
        return 1;
    return 0;
}

Muted *sub_394C0(char *name)
{
    Muted *m = sub_393C0(name);
    char *at;
    int i;

    if (m)
        return m;
    m = &dword_68DD18[dword_68C680];
    if (m->flags & 4) {
        for (i = 0; i < 100; i++) {
            if (!(dword_68DD18[i].flags & 4)) {
                m = &dword_68DD18[i];
                break;
            }
        }
    }
    strncpy(m->name, name, 32);
    m->flags |= 4;
    at = strchr(m->name, '@');
    if (at)
        *at = 0;
    dword_68C680 = (dword_68C680 + 1) % 100;
    return m;
}

/* is that player a friend? the search ends at the first who asks us */
int sub_39550(int player, Xuid *id)
{
    int i;

    if (dword_68DDAC) {
        for (i = 0; i < dword_68DDB0; i++) {
            if (dword_68DDE4[i].flags & 0x10)
                break;
            if (dword_68DDE4[i].id.unk00[0] == id->lo && dword_68DDE4[i].id.unk00[1] == id->hi)
                return 1;
        }
    }
    return 0;
}

int sub_395A0(int player, char *name)
{
    int i;

    if (dword_68DDAC) {
        for (i = 0; i < dword_68DDB0; i++) {
            if (strcmp(dword_68DDE4[i].name, name) == 0)
                return dword_68DDE4[i].flags & 4;
        }
    }
    return 0;
}

int sub_39630(int player, char *name)
{
    int i;

    if (dword_68DDAC) {
        for (i = 0; i < dword_68DDB0; i++) {
            if (strcmp(dword_68DDE4[i].name, name) == 0)
                return 1;
        }
    }
    return 0;
}

/* does somebody ask to be a friend? */
int sub_396B0(int player, int fresh)
{
    int i;

    if (dword_68DDAC) {
        for (i = 0; i < dword_68DDB0; i++) {
            if ((dword_68DDE4[i].flags & 0x10) && (!fresh || U16(&dword_68DDE4[i], 0x86) < dword_4E8CEC * 10))
                return 1;
        }
    }
    return 0;
}

void sub_39720(int i) { g_friends[i].flags |= 4; }

void FriendListener::v00(int state, int, int *)        /* 0x039740 */
{
    if (state == 3)
        dword_68DDA8 = 2;
}

}

/* somebody could not be muted: when the list is full, take the oldest out and try again */
extern "C" void sub_39260(OnlineResult *r, int arg)
{
    if (r->sub_3ABE60()) {
        if (r->sub_3BE4D0() == 'full') {
            dword_68DDF0->take(&data_68C5A4, 2, dword_68DD18[(dword_68C680 + 1) % 100].name, 0, 0, 0);
            dword_68DDF0->sender()->send(&data_68C5A4, 0, 0, 10000);
            dword_68DDF0->add(&data_68C5A4, 2, ((Muted *)arg)->name, 0, 0, 0, 1);
            dword_68DDF0->sender()->send(&data_68C5A4, 0, 0, 10000);
        } else {
            sub_37270("AddRoster", r, "Could not add user to blocked list");
        }
    } else {
        ((Muted *)arg)->flags &= ~2;
        dword_68DD24++;
        if (dword_68DD24 > 100)
            dword_68DD24 = 100;
    }
}

/* where the match of a friend is */
static inline void setMatch(FriendInfo *f, int *lobby, int *match)
{
    int a = *lobby;
    if (a) {
        int b = *match;
        if (b) {
            f->unk78[1] = a;
            f->unk78[2] = b;
        }
    }
}

/* the answers of the server; kind: what was asked, 0x4C02D0 */
void sub_39760(OnlineResult *r, int kind)
{
    sub_37270("MessengerCallback", r, strFormat("Messenger Service Error %d", kind));
    switch (kind) {
    case 0:
        if (r->sub_3ABE60()) {
            sub_37270("Authenticate", r, "Problem with MESSENGER_TXN_AUTHENTICATE");
            r->sub_3BE4D0();
            dword_68DDA8 = 2;
        } else {
            dword_68DDA8 = 4;
            UserMessage m(r);
            dword_68DD20 = m.number;
        }
        break;
    case 7:                     /* an invitation */
        if (r->sub_3ABE60()) {
            sub_37270("GameInviteNoticeAsynch", r, "Problem with MESSENGER_TXN_GAME_INVITE_NOTICE");
            r->sub_3BE4D0();
        } else {
            InviteMessage m(r);
            FriendInfo *f;
            switch (m.kind()) {
            case 1:
                f = findFriend(m.host);
                if (f) {
                    NetAddr where, *own;
                    int a, b;               /* the address of the match */

                    f->flags |= 8;
                    f->unk84 = 0;
                    a = 0;
                    b = 0;
                    sub_384E0(m.game, &a, &b);
                    setMatch(f, &a, &b);
                    own = sub_358D0();
                    sub_38C20(0, f->name, &where.a);
                    if (sub_38B90(0, f->name) && memcmp(own, &where, sizeof(where)) == 0)
                        sub_389C0(0, f->name, 0);
                }
                break;
            case 2:
                f = findFriend(m.host);
                if (f)
                    f->flags &= ~8;
                break;
            case 3:
                f = findFriend(m.user);
                if (f)
                    f->flags = (f->flags & ~2) | 0x100;
                break;
            case 4:
                f = findFriend(m.user);
                if (f)
                    f->flags = (f->flags & ~2) | 0x200;
                break;
            }
        }
        break;
    case 17:
        if (r->sub_3ABE60()) {
            sub_37270("CancelGameInvite", r, "Problem with MESSENGER_TXN_CANCEL_GAME_INVITE");
            r->sub_3BE4D0();
        } else {
            char name[56];
            int  index = 0;
            while (sub_385D0(byte_68C700, &index, name)) {
                FriendInfo *f = findFriend(name);
                if (f)
                    f->flags &= ~2;
            }
        }
        break;
    case 15:
        if (r->sub_3ABE60()) {
            sub_37270("GameInviteRequest", r, "Problem with MESSENGER_TXN_GAME_INVITE_REQUEST");
            r->sub_3BE4D0();
        } else {
            char name[56];
            int  index = 0;
            while (sub_385D0(byte_68C700, &index, name)) {
                FriendInfo *f = findFriend(name);
                if (f)
                    f->flags |= 2;
            }
        }
        break;
    case 13:
        if (r->sub_3ABE60()) {
            sub_37270("DelRoster", r, "Problem with MESSENGER_TXN_DEL_ROSTER");
            r->sub_3BE4D0();
        } else {
            int place = -1;
            FriendInfo *f = sub_38520(byte_68C688, &place);
            if (f && (f->flags & 4)) {
                sub_38670(place);
                byte_68C688[0] = 0;
            }
        }
        break;
    case 20:
        if (r->sub_3ABE60()) {
            sub_37270("SetEmailForwarding", r, "Problem with MESSENGER_TXN_SET_EMAIL_FORWARDING");
            dword_68DDD8 = r->sub_3BE4D0();
        }
        dword_68DDD4 = 1;
        break;
    case 19:
        if (r->sub_3ABE60()) {
            sub_37270("GetEmailForwarding", r, "Problem with MESSENGER_TXN_GET_EMAIL_FORWARDING");
            r->sub_3BE4D0();
        } else {
            AddressMessage m(r);
            strncpy(byte_68DD28, m.address, 128);
            bool on;
            if (m.enabled[0] == 'T')
                on = true;
            else
                on = false;
            dword_68DDE0 = on;
            dword_68DDDC = 1;
        }
        break;
    case 16:
        if (r->sub_3ABE60()) {
            sub_37270("GameInviteResponse", r, "Problem with MESSENGER_TXN_GAME_INVITE_RESPONSE");
            r->sub_3BE4D0();
        } else {
            FriendInfo *f = findFriend(byte_68C6C4);
            if (f)
                f->flags &= ~2;
        }
        break;
    case 14:
        if (r->sub_3ABE60()) {
            sub_37270("AddRosterResponse", r, "Problem with MESSENGER_TXN_ADD_ROSTER_RESPONSE");
            r->sub_3BE4D0();
        }
        break;
    case 12:
        if (r->sub_3ABE60()) {
            sub_37270("AddRosterRequest", r, "Problem with MESSENGER_TXN_ADD_ROSTER_REQUEST");
            r->sub_3BE4D0();
        }
        break;
    case 10:                    /* a player who was found */
        if (r->sub_3ABE60()) {
            dword_68DDC4 = r->sub_3BE4D0();
            sub_37270("FindUserAsynch", r, "Something wrong with CALLBACK_USER");
            dword_68DDB8 = 1;
        } else {
            FoundMessage m(r);
            strncpy(dword_68DDC8[dword_68DDC0].name, m.user, 55);
            dword_68DDC8[dword_68DDC0].flags = 0;
            dword_68DDC0++;
            if (dword_68DDC0 == dword_68DDBC)
                dword_68DDB8 = 1;
        }
        break;
    case 2:                     /* one of the list: of friends or of the muted */
        if (r->sub_3ABE60()) {
            dword_68DDEC = r->sub_3BE4D0();
            sub_37270("GetRoster", r, "Something wrong with CALLBACK_ROSTER");
            dword_68DDAC = 1;
        } else if (dword_68C6C0) {
            RosterMessage m(r);
            sub_394C0(m.user);
            if (dword_68C680 == dword_68DD24 || dword_68C680 == 0)
                dword_68DD1C = 1;
        } else {
            RosterMessage m(r);
            char *at;
            strncpy(dword_68DDE4[dword_68DDE8].name, m.user, 55);
            at = strchr(dword_68DDE4[dword_68DDE8].name, '@');
            if (at)
                *at = 0;
            dword_68DDE4[dword_68DDE8].flags = 0;
            *(__int64 *)&dword_68DDE4[dword_68DDE8].id = m.uid;
            dword_68DDE4[dword_68DDE8].unk78[1] = 0;
            dword_68DDE4[dword_68DDE8].unk78[2] = 0;
            switch (m.attribute()) {
            case 4:
                dword_68DDE4[dword_68DDE8].flags |= 4;
                break;
            case 5:
                dword_68DDE4[dword_68DDE8].flags |= 0x10;
                dword_68DDE4[dword_68DDE8].unk86 = 0;
                break;
            case 6:
                dword_68DDE4[dword_68DDE8].flags |= 0x80;
                break;
            case 2:
                dword_68DDE4[dword_68DDE8].flags |= 0x40;
                break;
            }
            dword_68DDE8++;
            if (dword_68DDE8 == dword_68DDB0)
                dword_68DDAC = 1;
        }
        break;
    case 18:
        if (r->sub_3ABE60()) {
            sub_37270("SetPresence", r, "Problem with MESSENGER_TXN_SET_PRESENCE");
            r->sub_3BE4D0();
        }
        break;
    case 1: {                   /* what a friend is doing */
        PresenceMessage m(r);
        int a, b;                   /* the address of his match */
        FriendInfo *f = findFriend(m.user);
        if (f) {
            int show, flags;
            f->unk78[0] = m.number;
            strncpy((char *)f->unk40, m.title, 32);
            a = 0;
            b = 0;
            sub_384E0(m.extra, &a, &b);
            if (!(f->flags & 8) || (a && b)) {
                f->unk78[1] = a;
                f->unk78[2] = b;
            }
            if (a && b)
                f->flags |= 0x20;
            show = m.show();
            f->flags &= ~0x414;
            if (show == 2)
                f->flags |= 1;
            else if (show == 3)
                f->flags |= 0x801;
            else if (show == 4)
                f->flags |= 0x1001;
            else if (show == 5)
                f->flags |= 0x2001;
            else if (show == 6)
                f->flags |= 0x401;
            else if (show == 1)
                f->flags &= ~1;
            flags = m.flags;
            if (flags & 1)
                f->flags |= 0x40;
            else
                f->flags &= ~0x40;
            if (!(flags & 2))
                f->flags &= ~0x20;
            if (f->unk78[0] != dword_68DD20 && (flags & 2))
                f->flags |= 0x20;
        }
        break;
    }
    case 22:
        if (r->sub_3ABE60()) {
            sub_37270("Send", r, "Problem with MESSENGER_TXN_SEND");
            dword_68DDD0 = r->sub_3BE4D0();
            if (dword_68DDD0 == -102) {
                dword_68DDD0 = 0;
                dword_68DDCC = 1;
                break;
            }
            if (dword_68DDD0 == 'full')
                dword_68DDD0 = 999;
        }
        dword_68DDCC = 1;
        break;
    case 3:                     /* a message for us */
        if (r->sub_3ABE60()) {
            sub_37270("Receive Asynch", r, "Problem with MESSENGER_TXN_RECEIVE");
            r->sub_3BE4D0();
        } else {
            TextMessage m(r);
            char name[128], *at;
            strncpy(name, m.user, 55);
            at = strchr(name, '@');
            if (at)
                *at = 0;
            if (!sub_394A0(0, 0, name)) {
                Friend *f = sub_38460();
                if (f) {
                    char subject[65], body[400];
                    strncpy(subject, m.subject, 32);
                    subject[64] = 0;
                    utf8ToLatin1((unsigned char *)subject, f->game);
                    if (f->game[0] == '>') {        /* one of ours */
                        f->unk001 = 0;
                        sprintf(f->game, "%s", sub_3D7B0(7223));
                    } else {
                        f->unk001 = 1;
                    }
                    strncpy(body, m.body, 400);
                    f->map[400] = 0;                /* not body: as in the original, behind the record */
                    utf8ToLatin1((unsigned char *)body, f->map);
                    strcpy(f->name, name);
                    sprintf(f->text, "%s : %s", f->name, f->game);
                    sprintf(f->text + 30, "...");
                    if (m.noReply == 1)
                        f->flags |= 2;
                    f->time = m.time;
                }
            }
        }
        break;
    case 4:
        if (r->sub_3ABE60()) {
            sub_37270("Ping", r, "Problem with MESSENGER_TXN_PING");
            r->sub_3BE4D0();
        } else {
            char data[1024];
            FeslBuffer answer(data, sizeof(data));
            int size = r->size;
            char *text = r->text;
            dword_68DDF0->pong(&answer, text, size);
            dword_68DDF0->sender()->send(&answer, 0, 0, 10000);
        }
        break;
    case 5: {
        AdminMessage m(r);
        if (m.kind() == 4)
            sub_35EA20(1);
        break;
    }
    case 6: {                   /* the list of friends changes */
        GroupMessage m(r);
        int place = -1;
        FriendInfo *f = sub_38520(m.user, &place);
        if (f && m.change() == 2) {
            sub_38670(place);
        } else if (m.change() != 2) {
            if (dword_68DDB0 < MAX_FRIENDS && !f) {
                char *at;
                strncpy(dword_68DDE4[dword_68DDB0].name, m.user, 55);
                at = strchr(dword_68DDE4[dword_68DDB0].name, '@');
                if (at)
                    *at = 0;
                dword_68DDE4[dword_68DDB0].flags = 0;
                *(__int64 *)&dword_68DDE4[dword_68DDB0].id = m.uid;
                f = &dword_68DDE4[dword_68DDB0];
                dword_68DDB0++;
            }
            if (f) {
                if (*(__int64 *)&f->id == 0)
                    *(__int64 *)&f->id = m.uid;
                if (m.attribute() == 4) {
                    f->flags |= 4;
                } else if (m.attribute() == 5) {
                    f->flags |= 0x10;
                    f->unk86 = 0;
                } else if (m.attribute() == 6) {
                    f->flags &= ~0x14;
                    f->flags |= 0x80;
                } else {
                    f->flags &= ~0x14;
                }
            }
        }
        break;
    }
    case 21:
        if (r->sub_3ABE60()) {
            dword_68DDC4 = r->sub_3BE4D0();
            sub_37270("FindUsers", r, "Could not get MESSENGER_TXN_FIND_USERS");
            dword_68DDB8 = 1;
        } else {
            SizeMessage m(r);
            dword_68DDBC = m.size;
            dword_68DDC0 = 0;
            if (dword_68DDBC == 0)
                dword_68DDB8 = 1;
        }
        break;
    case 9:                     /* the list of the muted comes */
        if (sub_37270("GetRoster", r, "Could not get MESSENGER_ROSTER_BUDDY (response)")) {
            dword_68C684 = r->sub_3BE4D0();
            dword_68DDAC = 1;
        } else {
            SizeMessage m(r);
            dword_68DD24 = m.size;
            dword_68C680 = 0;
            if (dword_68DD24 == 0) {
                dword_68DD1C = 1;
                dword_68C6C0 = 0;
            }
        }
        break;
    case 8:                     /* the list of friends comes */
        if (sub_37270("GetRoster", r, "Could not get MESSENGER_ROSTER_BUDDY (response)")) {
            dword_68DDEC = r->sub_3BE4D0();
            dword_68DDAC = 1;
        } else {
            SizeMessage m(r);
            dword_68DDB0 = m.size;
            dword_68DDE8 = 0;
            if (dword_68DDB0 == 0)
                dword_68DDAC = 1;
        }
        break;
    }
}

extern "C" {
#define ASK(kind_) dword_68DDF0->sender()->send(&data_68C5A4, sub_39760, dword_4C02D0[kind_].kind, 10000)

void sub_3A5F0(void)
{
    int i;

    dword_68C530->sub_3AB2B0()->sub_3AE450(&dword_4C0448, 0);
    dword_68DDA8 = 1;
    dword_68C530->sub_3AB510();
    dword_68DDF0 = dword_68C530->sub_3AB2B0();
    for (i = 0; i < 15; i++)
        dword_68DDF0->sender()->listen(dword_4C02D0[i].tag, sub_39760, dword_4C02D0[i].kind);
    dword_68C530->sub_3AADE0();
}

/* the list of friends */
void sub_3A680(int)
{
    if (dword_68DDAC)
        return;
    dword_68C6C0 = 0;
    dword_68DDAC = 0;
    dword_68DDE8 = 0;
    dword_68DDB0 = 0;
    dword_68DDEC = 0;
    data_68C5A4.sub_3AC070();
    dword_68DDF0->list(&data_68C5A4, 1, 0, 0, 1, 1);
    sub_37270("GetRoster", (OnlineResult *)&data_68C5A4, "Error getting roster (ft1)");
    ASK(8);
}

/* look for players by name */
void sub_3A710(char *name)
{
    dword_68DDB8 = 0;
    dword_68DDC0 = 0;
    dword_68DDBC = 0;
    dword_68DDC4 = 0;
    dword_68DDF4 = 0;
    dword_68DDF0->v18(&data_68C5A4, name, 0, 0, 1, 20);
    ASK(21);
}

/* ask somebody to be a friend */
void sub_3A770(int, char *name)
{
    dword_68DDF0->ask(&data_68C5A4, name, 0, 0, 1);
    if (data_68C5D8.sub_3ABB60('conn', 0, 0) != '-lst')
        ASK(12);
}

/* no longer a friend */
void sub_3A7D0(int, char *name)
{
    dword_68DDF0->remove(&data_68C5A4, name, 0, 0);
    ASK(13);
    strncpy(byte_68C688, name, 55);
}

/* answer somebody who asked: 1 = no, 2 = never again (guess) */
void sub_3A830(int, char *name, int answer)
{
    int code;

    switch (answer) {
    case 0: code = 1; break;
    case 1: code = 0; break;
    case 2: code = 2; break;
    default: code = 1; break;
    }
    dword_68DDF0->answer(&data_68C5A4, name, code, 1);
    ASK(14);
}

/* invite somebody into our match */
void sub_3A890(int, char *name)
{
    char text[32];
    NetAddr *where;

    strncpy(byte_68C700, name, sizeof(byte_68C700));
    strcat(byte_68C700, "@messaging.ea.com/");
    strcat(byte_68C700, "XBL");
    where = sub_358D0();
    if (where)
        sprintf(text, "%d;%d", where->a, where->b);
    dword_68DDF0->invite(&data_68C5A4, byte_68C700, 0, 0, text);
    ASK(15);
}

/* a message, or an invitation into the clan (kind 1) */
void sub_3AB20(int kind, char *to, char *subject, char *body, int a)
{
    dword_68DDCC = 0;
    dword_68DDD0 = 0;
    dword_68DDF8 = 0;
    switch (kind) {
    default:
        dword_68DDF0->message(&data_68C53C, 1, to, ">RECC", body, a);
        break;
    case 1:
        dword_68DDF0->message(&data_68C53C, 1, to, subject, body, a);
        break;
    }
    dword_68DDF0->sender()->send(&data_68C53C, sub_39760, dword_4C02D0[22].kind, 10000);
    sub_37270("Broadcast", (OnlineResult *)&data_68C5A4, "Broadcast message sending.");
}

/* tells the server what we do: on the first bit; address: the NetAddr of our match, or 0 */
void sub_3A970(int player, int state, struct NetAddr *address)
{
    NetAddr *where = (NetAddr *)address;
    char text[32];
    int show, flags = 0;

    state |= dword_68DDB4;
    if (!(state & 1)) {
        show = 1;
    } else if (state & 0x20000) {
        show = 6;
    } else if (!(state & 0x400) && (!where || !where->a || !where->b)) {
        show = 2;
        dword_68DDB4 = 1;
    } else {
        dword_68DDB4 = 1;
        show = 6;
    }
    if (sub_2FB00(player) && !sub_31FE0())
        flags = 1;
    if (state & 0x4000)
        flags += 4;
    if (where && where->a && where->b && show != 1) {
        sub_384B0(&where->a, text);
        if (sub_35E620() > 0)
            flags += 2;
    } else {
        text[0] = 0;
    }
    if (text[0])
        dword_68C530->sub_3AB2B0()->show(&data_68C5A4, 0, show, "en=Playing TimeSplitters FP", text, flags, 0, "TimeSplitters FP", dword_68DD20, text);
    else
        dword_68C530->sub_3AB2B0()->show(&data_68C5A4, 0, show, "en=Playing TimeSplitters FP", 0, flags, 0, "TimeSplitters FP", dword_68DD20, 0);
    ASK(18);
}

void sub_3AAC0(int a)
{
    if (dword_68C530 && dword_68DDF0)
        sub_3A970(a, dword_68DDB4, sub_358D0());
}

void sub_3AAF0(int a, int on)
{
    dword_68DDB4 = on != 0;
    sub_3A970(a, dword_68DDB4, sub_358D0());
}

/* the steps of signing in, one with each call: 1 = go on, 2 = done, 0 = an invitation was taken over */
/* NONMATCHING: registers in the loop of case 9, 29 of 217 instructions; differential test: INCOMPLETE with seeds 1, 77 and 5303
   (32% executed, nothing different, instruction limit with two of them) */
int sub_3ACB0(void)
{
    int error;
    char name[52], address[64];

    switch (dword_68DDA8) {
    case 2:
        sprintf(name, "/");
        strcat(name, "XBL/TSFP-CONSOLE-2005");
        dword_68DD20 = 0;
        dword_68DDF0->login(&data_68C5A4, byte_68C5F8, "Messenger", "2.0", "tsfp", name);
        sub_37270("Authenticate", (OnlineResult *)&data_68C5A4, "Error Authenticate (input transaction)");
        ASK(0);
        dword_68DDA8 = 3;
        return 1;
    case 4:
        sub_3A970(0, 1, 0);
        dword_68DDA8 = 5;
        break;
    case 5:
        dword_68DDA8 = 6;
        sub_3A680(0);
        return 1;
    case 6:
        if (dword_68DDAC) {
            if (dword_68DDEC) {
                dword_68DDAC = 0;
                dword_68DDEC = 0;
                dword_68DDA8 = 5;
            } else {
                dword_68DDA8 = 7;
                return 1;
            }
        }
        break;
    case 7:
        sub_3ABB0(0);
        dword_68DDA8 = 8;
        return 1;
    case 8:
        if (sub_39210(0, dword_68DD18, &error)) {
            dword_68DDA8 = error == 0 ? 9 : 7;
            return 1;
        }
        break;
    case 9:
        if (sub_32080(name, 32, address, 63)) {
            if (dword_68DDAC) {
                for (int i = 0; i < dword_68DDB0; i++) {
                    if (strcmp(dword_68DDE4[i].name, name) == 0) {
                        if (!dword_68DDE4[i].unk78[1] || !dword_68DDE4[i].unk78[2]) {
                            int a = 0, b = 0;
                            sub_384E0(address, &a, &b);
                            dword_68DDE4[i].unk78[1] = a;
                            dword_68DDE4[i].unk78[2] = b;
                        }
                        dword_68DDE4[i].flags |= 8;
                        dword_68DDE4[i].unk84 = 0;
                    }
                }
            }
            return 0;
        }
        dword_68DDA8 = 10;
        /* fall through */
    case 10:
        return 2;
    }
    return 1;
}

/* the list of the muted */
void sub_3ABB0(int)
{
    if (dword_68DD1C)
        return;
    dword_68DD1C = 0;
    dword_68C6C0 = 1;
    dword_68C680 = 0;
    dword_68DD24 = 0;
    dword_68C684 = 0;
    data_68C5A4.sub_3AC070();
    dword_68DDF0->list(&data_68C5A4, 2, 0, 0, 0, 0);
    sub_37270("GetRoster_BLOCK", (OnlineResult *)&data_68C5A4, "Error getting ignore roster (ft1)");
    ASK(9);
}

/* mute somebody */
void sub_3AC50(int, OnlineId, char *name)
{
    Muted *entry;

    if (sub_393C0(name))
        return;
    dword_68DDF0->add(&data_68C5A4, 2, name, 0, 0, 0, 1);
    entry = sub_394C0(name);
    entry->flags |= 2;
    dword_68DDF0->sender()->send(&data_68C5A4, sub_39260, (int)entry, 10000);
}

/* signing in goes on; when that is done, invitations run out (guess) */
int sub_3AFD0(void)
{
    int i;

    if (sub_3ACB0() != 2)
        return 0;
    Friend *f = g_friends;
    for (i = 0; i < 20; i++)
        if (f[i].flags & 1)
            f[i].unk198++;
    if (dword_68DDAC) {
        for (i = 0; i < dword_68DDB0; i++) {
            if (dword_68DDE4[i].flags & 8)
                dword_68DDE4[i].unk84++;
            if (dword_68DDE4[i].flags & 0x10)
                dword_68DDE4[i].unk86++;
            if (dword_68DDE4[i].flags & 0x300) {
                dword_68DDE4[i].flags &= ~0x300;
                strncpy(byte_68C700, dword_68DDE4[i].name, sizeof(byte_68C700));
                dword_68DDF0->cancelInvite(&data_68C5A4, byte_68C700, 0);
                sub_37270("CancelGameInvite", (OnlineResult *)&data_68C5A4, "Error Input CancelGameInvite");
                dword_68DDF0->sender()->send(&data_68C5A4, 0, 0, 10000);
            }
        }
    }
    return 0;
}

void sub_3B110(char *name)
{
    OnlineId id;
    memset(&id, 0, sizeof(id));
    sub_3AC50(0, id, name);
}

/* sign out */
void sub_38760(void)
{
    dword_68DDAC = 0;
    dword_68DDF0->leave(&data_68C5A4);
    dword_68DDF0->sender()->send(&data_68C5A4, 0, 0, 10000);
    memset(g_friends, 0, 20 * sizeof(Friend));
    dword_68DDF0 = 0;
    memset(dword_68DDE4, 0, MAX_FRIENDS * sizeof(FriendInfo));
    dword_68DDB0 = 0;
}

/* we are in a match now: forget the invitations into it */
void sub_38D80(void)
{
    NetAddr where;
    NetAddr *own = sub_358D0();
    int i;

    for (i = 0; i < dword_68DDB0; i++) {
        FriendInfo *f = &dword_68DDE4[i];
        FriendInfo *g = findFriend(f->name);
        if (g) {
            where.a = g->unk78[1];
            where.b = g->unk78[2];
        }
        if (f->flags & 8) {
            g = findFriend(f->name);
            if (g && g->unk78[0] == dword_68DD20 && memcmp(own, &where, sizeof(where)) == 0)
                sub_389C0(0, f->name, 0);
        }
    }
}

/* somebody is no longer muted */
void sub_39360(OnlineResult *r, int arg)
{
    if (r->sub_3ABE60()) {
        sub_37270("DelMutelist", r, "Problem with MESSENGER_TXN_DEL_ROSTER");
        r->sub_3BE4D0();
        ((Muted *)arg)->flags &= ~1;
    } else {
        memset((Muted *)arg, 0, sizeof(Muted));
    }
}

void sub_39440(int, OnlineId, char *name)
{
    Muted *entry = sub_393C0(name);

    if (entry) {
        dword_68DDF0->take(&data_68C5A4, 2, name, 0, 0, 0);
        dword_68DDF0->sender()->send(&data_68C5A4, sub_39360, (int)entry, 10000);
    }
}

}
