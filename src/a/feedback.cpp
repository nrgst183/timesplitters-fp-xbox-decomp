/* 0x037440-0x0379AF: the terms of use, and complaints about players */
#include <string.h>
#include <xtl.h>
#include <xonline.h>
#include "fesl.h"

extern "C" {
#include "net.h"
#include "text.h"
#include "system.h"

static int dword_68C678;                        /* 1 = the terms are there, -1 = error */
static char *dword_68C5E0;                      /* the terms, 0x20000 bytes */
static int dword_68C67C;                        /* a complaint: 1 = sent, 2 = answered */
static int dword_68C5E4, dword_68C5F4, dword_68C5F0;
extern int dword_68C534;
extern struct Menu *dword_7613E4;
extern FeslCore *dword_68C530;
extern FeslBuffer data_68C5A4;
extern __int64 data_68C5E8;

int  sub_37270(char *where, OnlineResult *r, char *text);
void sub_31C30(void);
int  sub_31FC0(char *code);
int  sub_31CC0(void);
void frontGoto(struct Menu *menu, int transition);
void sub_35EA20(int);
int  textSetFont(int style);
void sub_40C10(char *text, float width, char *out);
extern float dword_7BA038;                      /* width of a unit of the menus */
void sub_389B0(void);                           /* empty */
int sub_31E70(void);
int sub_32150(void);

int  sub_37350(void) { dword_68C5E4 = 0; dword_68C5F4 = 1; return sub_31CC0(); }

int sub_37370(void) { return sub_32150(); }
__int64 sub_37380(void) { return data_68C5E8; }

int sub_37390(int) { return sub_31E70(); }

char *sub_373A0(int slot) { return sub_31EF0(slot); }
int sub_373B0(void) { return dword_68C5F4; }
int sub_373C0(void) { return dword_68C5E4; }
int sub_373D0(void) { return dword_68C5E4 == 2; }
/* restarts the console with the program that fetches the new version; does not come back when that works */
void sub_373E0(void) { XOnlineTitleUpdate(0); }

/* hands over the code that a player entered; always 1 */
int sub_373F0(char *code, int player) { return sub_31FC0(code); }

int sub_37400(int a) { return a > 0; }

void sub_37410(void)
{
    dword_68C5E0 = (char *)memDebugAlloc(0x20000);
    memset(dword_68C5E0, 0, 0x20000);
}

/* the terms are here: from UTF-8 to our letters, and broken into lines */
void sub_37440(OnlineResult *r, int)
{
    char *text, *from, *to;

    if (r->sub_3ABE60()) {
        r->sub_3BE4D0();
        dword_68C678 = -1;
        return;
    }
    text = (char *)memAlloc(0x20000, 0);
    r->sub_3AC030("tos", text, 0x20000);
    from = text;
    to = dword_68C5E0;
    while (*from) {
        unsigned char c = *from;
        if (c < 0x80) {
            if (c != 13)
                *to++ = c;
        } else if (c == 0xC2) {
            *to++ = *++from;
        } else if (c == 0xC3) {
            *to++ = *++from + 0x40;
        } else {
            unsigned char high = c >> 4;
            if (high == 12 || high == 13)
                from++;
            else if (high == 14)
                from += 2;
            else if ((c & 15) < 8)
                from += 3;
            else if ((c & 15) < 12)
                from += 4;
            else
                from += 5;
        }
        from++;
    }
    memcpy(text, dword_68C5E0, strlen(r->text));
    textSetFont(21);
    sub_40C10(text, dword_7BA038 * 85.0f, dword_68C5E0);
    memFree(text);
    dword_68C678 = 1;
}

/* ask for the terms of use */
void sub_37570(void)
{
    FeslAccounts *accounts = dword_68C530->sub_3AA640();

    dword_68C678 = 0;
    accounts->terms(&data_68C5A4);
    if (((OnlineResult *)&data_68C5A4)->sub_3ABE60())
        ((OnlineResult *)&data_68C5A4)->sub_3BE4D0();
    accounts->sender()->send(&data_68C5A4, sub_37440, 0, 30000);
}

int sub_375D0(int *failed)
{
    if (dword_68C678 == 1)
        return (int)dword_68C5E0;
    if (dword_68C678 == -1)
        *failed = 1;
    return 0;
}

/* what became of signing in(?); status: the error of the library, 0 = none */
void AccountListener::v00(int event, int, int *status)      /* 0x037600 */
{
    if (event == 0) {
        dword_68C534 = 1;
        if (status) {
            switch (*status) {
            case -204:
                sub_35EA20(1);
                break;
            case -203:
            case -202:
            case -201:
                frontGoto(dword_7613E4, 177);
                break;
            }
        } else if (dword_68C5F0) {
            dword_68C5E4 = -1;
            sub_35EA20(2);
        }
    }
    if (event == 4)
        dword_68C5E4 = 2;
    dword_68C5F0 = event;
}

void sub_376A0(void)
{
    sub_389B0();
    dword_68C5F4 = 0;
    dword_68C5E4 = 0;
    sub_31C30();
}

/* the reason as the server knows it */
static int sub_376C0(int reason)
{
    switch (reason) {
    case 0: return 10;
    case 1: return 21;
    case 2: return 14;
    case 4: return 20;
    case 5: return 12;
    case 6: return 11;
    case 7: return 13;
    case 8: return 60;
    case 9: return 50;
    case 10: return 14;
    case 11: return 10;
    }
    return 1;
}

void sub_37740(OnlineResult *r)
{
    sub_37270("SendFeedback", r, "Failed to send feedback");
    dword_68C67C = 2;
}

/* complain about a player: his name (0), how he plays (1) or what he says (2): guesses */
static void sub_37770(int kind, __int64 who, int reason)
{
    int code;

    dword_68C67C = 1;
    switch (kind) {
    case 0: code = 1; break;
    case 1: code = 2; break;
    case 2: code = 3; break;
    default: return;
    }
    dword_68C530->sub_3AA680()->byNumber(&data_68C5A4, code, &who, 1, data_68C5E8, 0, sub_376C0(reason), 0, 0, 0);
    sub_37270("SendFeedback", (OnlineResult *)&data_68C5A4, "Error in input SendFeedback transaction");
    dword_68C530->sub_3AA680()->sender()->send(&data_68C5A4, (OnlineCallback)sub_37740, 0, 10000);
}

static void sub_37820(int kind, char *name, int reason)
{
    dword_68C67C = 1;
    if (kind != 0)
        return;
    dword_68C530->sub_3AA680()->byName(&data_68C5A4, 1, &name, 1, data_68C5E8, 0, sub_376C0(reason), 0, 0, 0);
    sub_37270("SendFeedback", (OnlineResult *)&data_68C5A4, "Error in input SendFeedback transaction");
    dword_68C530->sub_3AA680()->sender()->send(&data_68C5A4, (OnlineCallback)sub_37740, 0, 10000);
}

void sub_378B0(int, OnlineId id, int reason, char *name)
{
    if (name)
        sub_37820(0, name, reason);
    else
        sub_37770(0, *(__int64 *)id.unk00, reason);
}

void sub_378F0(int, __int64 who, int reason, int) { sub_37770(1, who, reason); }
void sub_37910(int, __int64 who, int reason, int) { sub_37770(2, who, reason); }
int sub_379B0(void) { return dword_68C67C == 2; }

}
