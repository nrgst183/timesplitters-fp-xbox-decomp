/* 0x031AA0-0x0323D8: the accounts of the machine and signing in, "d:/build/game/online/fesl_account_xb.cpp" */
#include <string.h>
#include <xtl.h>
#include <xonline.h>
#include "engine.h"

extern "C" {
#include "net.h"
#include "accounts.h"
#include "game.h"
#include "system.h"

int  sub_37270(char *where, OnlineResult *r, char *text);
int  sub_373C0(void);
void sub_35E250(int player, OnlineId *id);
int  sub_35E790(void);
void sub_35E760(void);
void saveCloseAll(void);
void sub_25860(void);

static int dword_689108;                        /* ticks spent looking for accounts (guess) */
static int dword_68910C, dword_689114, dword_689118;    /* step of signing in; 0x689114: a message has been read (guess); an account was added */
static int dword_689110;                        /* ticks spent signing in */
static int dword_688F38[4];                     /* account of each player */
extern int dword_4BFC84;                        /* number of accounts */
extern OnlineObject dword_689120[16];           /* the accounts */
extern FeslId data_68C5D8;
extern FeslBuffer data_68C5A4;
extern FeslCore *dword_68C530;
extern NetSocket dword_687F00;
extern __int64 data_68C5E8;                     /* our number */
extern char byte_68C5F8[64];                    /* and key (guess) */
extern char g_friendNames[4][50];
extern char g_playerName[];
extern NameRec dword_689048[16];
}

/* the answer to signing in */
class LoginAnswer {
public:
    LoginAnswer(OnlineMessage *m);
    OnlineMessage *message;     /* 0x00 */
    char key[64];               /* 0x04 lkey */
    __int64 user;               /* 0x48 userId */
};

extern "C" {

void sub_31AA0(void) { dword_689108 = 0; }

}

LoginAnswer::LoginAnswer(OnlineMessage *m)
{
    message = m;
    message->sub_3AC030("lkey", key, 64);
    user = message->sub_3ABEE0("userId", 0);
}

extern "C" {

/* look for accounts, for a second: 1 = go on, 2 = there are some, 0 = none */
int sub_31B40(void)
{
    int n;

    if (dword_689108 < dword_4E8CEC) {
        dword_689108++;
        return 1;
    }
    n = data_68C5D8.sub_3ABAA0(0, dword_689120, 16);
    if (n >= 0) {
        dword_4BFC84 = n;
        return 2;
    }
    if (dword_4BFC84 >= 0)
        return 2;
    dword_4BFC84 = -1;
    return 0;
}

/* the names for a list; "GamerTag" when there is no account */
NameRec *sub_31BA0(int *count)
{
    int i;

    *count = dword_4BFC84;
    memset(dword_689048, 0, sizeof(dword_689048));
    for (i = 0; i < 16; i++) {
        NameRec *rec = &dword_689048[i];
        if (i < dword_4BFC84) {
            rec->index = i;
            rec->name = dword_689120[i].sub_3ABA20();
            rec->used = 1;
        } else if (i == 0) {
            rec->index = 0;
            rec->name = "GamerTag";
            rec->used = 1;
        } else {
            rec->used = 0;
        }
    }
    return dword_689048;
}

char *sub_31C20(void) { return g_friendNames[0]; }
void sub_31C30(void)
{
    memset(g_friendNames, 0, sizeof(g_friendNames));
}
void  sub_31C50(int i, int name) { strncpy(g_friendNames[i], dword_689048[name].name, 50); }

/* 1 when no player has taken this name */
int sub_31C80(int name)
{
    char *text = dword_689048[name].name;
    int i;

    for (i = 0; i < 4; i++)
        if (strncmp(g_friendNames[i], text, 50) == 0)
            return 0;
    return 1;
}

/* start to sign in; 0 or the text of an error */
int sub_31CC0(void)
{
    int i, j, result;
    OnlineObject *account;

    memset(dword_688F38, 0, sizeof(dword_688F38));
    for (i = 0; i < 4; i++) {
        for (j = 0; j < dword_4BFC84; j++) {
            if (strncmp(g_friendNames[i], dword_689048[j].name, 50) == 0) {
                dword_688F38[i] = j;
                break;
            }
        }
    }
    account = &dword_689120[dword_688F38[0]];
    strncpy(g_playerName, account->sub_3ABA20(), 50);
    data_68C5D8.sub_3ABA70(12);
    result = data_68C5D8.sub_3ABB30(account, "0x45410004");
    if (result == 0)
        return 74;
    if (result < 0)
        return 177;
    dword_689110 = 0;
    dword_68910C = 0;
    dword_689114 = 0;
    return 0;
}

/* the server has answered */
void sub_31DA0(OnlineResult *r, int)
{
    if (r->sub_3BE4D0() == 101) {
        dword_68910C = 6;
        return;
    }
    if (dword_68910C == 7)
        return;
    if (sub_37270("XBLLogin", r, "Error in XBLLogin for account.")) {
        dword_68910C = 7;
        return;
    }
    dword_68910C = 14;
    LoginAnswer answer(r);
    struct { __int64 user; XUID xuid; } id;
    strcpy(byte_68C5F8, answer.key);
    data_68C5E8 = answer.user;
    id.user = answer.user;
    id.xuid = XOnlineGetLogonUsers()->xuid;
    sub_35E250(0, (OnlineId *)&id);
}

/* text for the step */
int sub_31E70(void)
{
    switch (dword_68910C) {
    case 5:  return 180;
    case 8:  return 150;
    case 9:  return 178;
    case 10: return 181;
    case 11: return 149;
    case 12: return 179;
    case 13: return 182;
    case 6:  return 155;
    case 7:  return 177;
    case 15: return 75;
    }
    return 0;
}

char *sub_31EF0(int player) { return g_playerName; }

void sub_31F00(OnlineResult *r)
{
    if (sub_37270("Login", r, "Error in Login for account."))
        dword_68910C = 7;
    else
        dword_689118 = 1;
}

void sub_31F40(int a, int b)
{
    FeslAccounts *accounts = dword_68C530->sub_3AA640();

    dword_689118 = 0;
    accounts->add(&data_68C5A4, a != 0, b != 0);
    sub_37270("XBLAddAccount", (OnlineResult *)&data_68C5A4, "Error in XBLAddAccount Input Transaction.");
    accounts->sender()->send(&data_68C5A4, (OnlineCallback)sub_31F00, 0, 10000);
    dword_68910C = 2;
}

/* gives the account the code that was entered */
int sub_31FC0(char *code)
{
    dword_689120[dword_688F38[0]].sub_3ABA30(code);
    return 1;
}

/* number of accounts on the machine */
int sub_32030(void)
{
    XONLINE_USER users[XONLINE_MAX_STORED_ONLINE_USERS];
    DWORD count = 0;

    saveCloseAll();
    XOnlineStartup(0);
    XOnlineGetUsers(users, &count);
    XOnlineCleanup();
    sub_25860();
    sub_25980();
    return count;
}

void sub_32070(void) { dword_689114 = 1; }

/* an invitation that was accepted before the game was started: who sent it, and the text with it */
int sub_32080(char *name, int nameSize, char *text, int textSize)
{
    XONLINE_ACCEPTED_GAMEINVITE invite;
    int result = 0;
    HRESULT hresult = XOnlineFriendsGetAcceptedGameInvite(&invite);

    if (hresult == S_OK) {
        result = 1;
        if (name)
            strncpy(name, invite.InvitingFriend.szGamertag, nameSize);
        if (text) {
            int size = invite.InvitingFriend.StateDataSize;
            if (textSize < size)
                size = textSize;
            strncpy(text, (char *)invite.InvitingFriend.StateData, size);
            if (size < 32 && size < textSize)
                text[size] = 0;
        }
    } else {
        if (hresult != S_FALSE)
            sub_3AA340()->failed("hresult == S_FALSE", "d:/build/game/online/fesl_account_xb.cpp", 819);
        if (name)
            *name = 0;
    }
    return result;
}

#define SECONDS(n) (dword_4E8CEC * (n))

/* one step of signing in: 1 = go on, 2 = done, sub_31E70 says how */
int sub_32150(void)
{
    switch ((unsigned int)data_68C5D8.sub_3ABB60('conn', 0, 0)) {
    case '-lst': dword_68910C = 8; break;
    case '-inv': dword_68910C = 9; break;
    case '-bsy': dword_68910C = 10; break;
    case '-dup': dword_68910C = 11; break;
    case '-act': dword_68910C = 12; break;
    case '-msg':
        if (!dword_689114)
            dword_68910C = 13;
        break;
    case '-svc': dword_68910C = 7; break;
    case '-upd': dword_68910C = 5; break;
    }
    if (++dword_689110 > SECONDS(30))
        dword_68910C = 7;
    switch (dword_68910C) {
    case 0:
        if (data_68C5D8.sub_3ABB60('onln', 0, 0)) {
            dword_68C530->sub_3AAC20("fesl-test");
            dword_68C530->sub_3AB480(18070);
            dword_68910C = 1;
            break;
        }
        dword_687F00.sub_313D0();
        dword_68C530->sub_3AADE0();
        if (dword_689110 > SECONDS(10))
            dword_68910C = 7;
        break;
    case 1: {
        int state = sub_373C0();
        if (state == 2) {
            dword_68910C = 3;
            break;
        }
        if (state == -1 || dword_689110 > SECONDS(30))
            dword_68910C = 7;
        break;
    }
    case 2:
        if (dword_689118)
            dword_68910C = 3;
        break;
    case 3: {
        FeslAccounts *accounts = dword_68C530->sub_3AA640();
        accounts->login(&data_68C5A4);
        accounts->sender()->send(&data_68C5A4, sub_31DA0, 0, 10000);
        dword_68910C = 4;
        break;
    }
    case 4:
        if (dword_689110 > SECONDS(30))
            dword_68910C = 7;
        break;
    case 14:
        sub_35E760();
        dword_68910C = 15;
        break;
    case 15: {
        int state = sub_35E790();
        if (state == 2)
            return 2;
        if (state != -1)
            return 1;
        dword_68910C = 7;
        return 1;
    }
    case 5: return 2;
    case 6: return 2;
    case 7: return 2;
    case 8: return 2;
    case 9: return 2;
    case 10: return 2;
    case 11: return 2;
    case 12: return 2;
    case 13: return 2;
    }
    return 1;
}

}
