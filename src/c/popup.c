#include <string.h>
#include <stdio.h>
#include "menu.h"
#include "text.h"
#include "game.h"
#include "net.h"
#include "texture.h"
#include "system.h"
#include "menucalls.h"

/* Pop-up message boxes in the multiplayer front end, one slot per player. */


typedef void (*PopupFn)(Menu *);

typedef struct Popup {          /* 0x224 */
    int       state;            /* 0x000 0 none, 1 question, 2 timed message, 3 timed with accept */
    Menu *item;             /* 0x004 */
    char      text[0x200];      /* 0x008 */
    int       param;            /* 0x208 */
    float     timer;            /* 0x20C seconds */
    int       savedFlags;       /* 0x210 */
    PopupFn   onChoice[4];      /* 0x214 accept, cancel */
} Popup;

extern Popup g_popups[4];

typedef struct PopupModeText { int text[5]; } PopupModeText;
extern PopupModeText dword_4D9690[5];

extern char byte_702840[0x200];

int popupIsOpen(void) { return g_popups[dword_7BA9E0].state != 0; }

void popupAccept(Menu *item)
{
    Popup *p;
    sub_74B10(item);
    p = &g_popups[item->player];
    p->state = 0;
    if (p->onChoice[0])
        p->onChoice[0](item);
}

void popupCancel(Menu *item)
{
    Popup *p;
    sub_74B10(item);
    p = &g_popups[item->player];
    p->state = 0;
    if (p->onChoice[1])
        p->onChoice[1](item);
}

void popupClose(Menu *item)
{
    Popup *p = &g_popups[item->player];
    int choice = 0;
    p->state = 0;
    p->item->parent->flags |= p->savedFlags;
    sub_71DA0(p->item->parent);
    if (p->item->item >= 0)
        choice = p->item->item;
    if (p->onChoice[choice])
        p->onChoice[choice](item);
}

Popup *popupAlloc(Menu *item, char *text)
{
    Popup *p = &g_popups[item->player];
    memset(p, 0, sizeof(Popup));
    strncpy(p->text, text, sizeof(p->text) - 1);
    p->text[sizeof(p->text) - 1] = 0;
    p->savedFlags = item->flags & 0x20002;
    return p;
}

void popupMessage(Menu *item, int param, char *text, PopupFn done)
{
    Popup *p;
    if (dword_7B9790) {
        p = popupAlloc(item, text);
        p->state = 1;
        p->param = param;
        p->onChoice[0] = done;
        item->flags &= ~0x20002;
        p->item = sub_7A270(item, p->text, popupAccept);
    } else
        done(item);
}

void popupQuestion(Menu *item, int param, char *text, PopupFn yes, PopupFn no)
{
    Popup *p = popupAlloc(item, text);
    if (dword_7B9790) {
        p->state = 1;
        p->param = param;
        p->onChoice[0] = yes;
        p->onChoice[1] = no;
        item->flags &= ~0x20002;
        p->item = sub_7A080(item, p->text, popupAccept, popupCancel);
        if (p->item)
            sub_77110(p->item, 1);
    } else
        yes(item);
}

void sub_82650(Menu *menu, int param, char *text, PopupFn yes, PopupFn no) { popupQuestion(menu, param, text, yes, no); }

void popupTimed(Menu *item, int param, char *text, PopupFn done, float seconds)
{
    Popup *p;
    if (dword_7B9790) {
        p = popupAlloc(item, text);
        p->state = 2;
        p->param = param;
        p->timer = seconds;
        p->onChoice[0] = done;
        item->flags &= ~0x20002;
        p->item = sub_7A610(item, p->text, 0);
    } else if (done)
        done(item);
}

void popupTick(int player)
{
    Popup *p = &g_popups[player];
    if (p->state == 2) {
        p->timer -= dword_4E7948 * (1.0f / dword_4E8CEC);
        if (p->timer <= 0.0f) {
            sub_78D80(p->item);
            sub_73C80();
            popupClose(p->item);
        }
    } else if (p->state == 3) {
        p->timer -= dword_4E7948 * (1.0f / dword_4E8CEC);
        if (p->timer <= 0.0f) {
            sub_78D80(p->item);
            sub_73C80();
            popupAccept(p->item);
        }
    }
}

char *sub_82800(int i) { return i == -1 ? byte_4766D8 : sub_24EB0(i); }

char *sub_82820(void) { return dword_7B979C == -1 ? byte_4766D8 : sub_24EB0(dword_7B979C); }

int sub_82840(void)
{
    int i, n = 0;
    for (i = 0; i < 11; i++)
        if (sub_190AC0(i))
            n++;
    return n;
}

#define MODE_TEXT(k, i) \
    if (dword_7B9798 >= 0 && dword_7B9798 < 5) \
        return sub_3D7B0(dword_4D9690[k].text[i]); \
    return byte_4766D8

char *sub_82860(void) { MODE_TEXT(dword_7B9794, 0); }
char *sub_82890(void) { MODE_TEXT(dword_7B9798, 1); }
char *sub_828C0(void) { MODE_TEXT(dword_7B9798, 2); }
char *sub_828F0(void) { MODE_TEXT(dword_7B9798, 3); }
char *sub_82920(void) { MODE_TEXT(dword_7B9798, 4); }

/* the text of a message about a memory card; name: of the file, where the message has one */
char *sub_82950(int message, char *name)
{
    int op, device;
    switch (message) {
    case 0:
        sub_24950(dword_7B979C, 4, byte_702840, dword_7B9798, 0, 0);
        return byte_702840;
    case 1:
        sub_24950(dword_7B979C, 4, byte_702840, dword_7B9798, 0, 0);
        return byte_702840;
    case 2:
        sub_24950(dword_7B979C, 4, byte_702840, dword_7B9798, 0, 0);
        return byte_702840;
    case 4:
        sub_24950(dword_7B979C, 8, byte_702840, 1, 0, 0);
        return byte_702840;
    case 5:
        strncpy(byte_702840, sub_3D7B0(3695), sizeof(byte_702840));
        return byte_702840;
    case 6:
    case 7:
        sub_24950(dword_7B979C, 3, byte_702840, 2, 0, 0);
        return byte_702840;
    case 8:
        sprintf(byte_702840, sub_3D7B0(3697));
        return byte_702840;
    case 10:
        strncpy(byte_702840, sub_3D7B0(3698), sizeof(byte_702840));
        return byte_702840;
    case 11:
        strncpy(byte_702840, sub_3D7B0(3700), sizeof(byte_702840));
        return byte_702840;
    case 13:
        sub_24950(dword_7B979C, 11, byte_702840, 3, 0, 0);
        return byte_702840;
    case 14:
        strncpy(byte_702840, sub_3D7B0(3702), sizeof(byte_702840));
        return byte_702840;
    case 12:
        strncpy(byte_702840, sub_3D7B0(3699), sizeof(byte_702840));
        return byte_702840;
    case 21:
        op = dword_7B9798;
        device = dword_7B979C;
        sub_24950(device, 7, byte_702840, op, 0, sub_3D7B0(6541));
        return byte_702840;
    case 22:
        sub_3D7F0(byte_702840, sub_3D7B0(3704), "s", sub_82820());
        return byte_702840;
    case 25:
        strncpy(byte_702840, sub_3D7B0(2760), sizeof(byte_702840));
        return byte_702840;
    case 26:
        op = dword_7B9798;
        device = dword_7B979C;
        sub_24950(device, 7, byte_702840, op, name, sub_3D7B0(6542));
        return byte_702840;
    case 27:
        op = dword_7B9798;
        device = dword_7B979C;
        sub_24950(device, 7, byte_702840, op, name, sub_3D7B0(6542));
        return byte_702840;
    case 37:
        sub_3D7F0(byte_702840, sub_3D7B0(932), "s", sub_82820());
        return byte_702840;
    case 31:
        sub_3D7F0(byte_702840, sub_3D7B0(933), "s", sub_82820());
        return byte_702840;
    case 32:
        sub_3D7F0(byte_702840, sub_3D7B0(973), "sd", sub_82820(), 50);
        return byte_702840;
    case 17:
        sub_3D7F0(byte_702840, sub_3D7B0(938), "s", sub_82820());
        return byte_702840;
    case 18:
        sub_3D7F0(byte_702840, sub_3D7B0(937), "s", sub_82820());
        return byte_702840;
    case 16:
        sub_24950(dword_7B979C, 6, byte_702840, 3, 0, 0);
        return byte_702840;
    case 15:
        sub_24950(dword_7B979C, 6, byte_702840, 3, 0, 0);
        return byte_702840;
    case 9:
        sub_3D7F0(byte_702840, sub_3D7B0(941), "s", sub_82820());
        return byte_702840;
    case 3:
        strncpy(byte_702840, sub_3D7B0(3748), sizeof(byte_702840));
        return byte_702840;
    case 19:
        sub_3D7F0(byte_702840, sub_3D7B0(3687), "s", sub_82820());
        return byte_702840;
    case 20:
        strncpy(byte_702840, sub_3D7B0(6674), sizeof(byte_702840));
        return byte_702840;
    case 28:
        sub_3D7F0(byte_702840, sub_3D7B0(2761), "s", sub_82820());
        return byte_702840;
    case 39:
        sub_3D7F0(byte_702840, sub_3D7B0(934), "ss", name, sub_82820());
        return byte_702840;
    case 40:
        sub_3D7F0(byte_702840, sub_3D7B0(2766), "ss", name, sub_82820());
        return byte_702840;
    case 41:
        sub_3D7F0(byte_702840, sub_3D7B0(2765), "s", name, sub_82820());
        return byte_702840;
    case 42:
        sub_3D7F0(byte_702840, sub_3D7B0(2770), "ss", name, sub_82820());
        return byte_702840;
    case 43:
        sub_24950(dword_7B979C, 3, byte_702840, dword_7B9798, 0, 0);
        return byte_702840;
    case 44:
        strncpy(byte_702840, sub_828C0(), sizeof(byte_702840));
        return byte_702840;
    case 45:
        sub_3D7F0(byte_702840, sub_828F0(), "s", sub_82820());
        return byte_702840;
    case 46:
        sub_3D7F0(byte_702840, sub_82920(), "s", sub_82820());
        return byte_702840;
    case 23:
        sub_24950(dword_7B979C, 6, byte_702840, dword_7B9798, 0, 0);
        return byte_702840;
    case 24:
        sub_24950(dword_7B979C, 6, byte_702840, dword_7B9798, 0, 0);
        return byte_702840;
    case 38:
        return byte_702840;
    default:
        strncpy(byte_702840, sub_3D7B0(3707), sizeof(byte_702840));
        return byte_702840;
    }
}

void popupReset(void)
{
    int i;
    dword_7B9790 = 1;
    dword_4D9658 = 1;
    if (dword_79094C == 101 || dword_79094C == 102 || dword_79094C == 106 || dword_79094C == 107)
        for (i = 0; i < 4; i++)
            g_popups[i].state = 0;
}

void popupTickAll(void)
{
    int i;
    if (dword_79094C == 101 || dword_79094C == 102 || dword_79094C == 106 || dword_79094C == 107)
        for (i = 0; i < 4; i++)
            popupTick(i);
}
