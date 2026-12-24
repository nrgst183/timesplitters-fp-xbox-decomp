/* button codes entered on the pad and the message they show */
#include "sound.h"
#include "draw.h"
#include "text.h"
#include "maths.h"
#include "game.h"
#include "menu.h"
#include "menucalls.h"


/* 48 bytes; the action follows the buttons */
typedef struct ButtonCode {
    unsigned short buttons[20];
    int   length;               /* 0x28 */
    void (*action)(void);       /* 0x2C */
} ButtonCode;

extern ButtonCode g_buttonCodes[7];
extern unsigned short g_padHistory[20];
extern int   dword_75AEF0;                      /* next entry of g_padHistory */
extern int dword_75AF00;
extern signed char byte_75AEF8[8];              /* debug switches: 1..5 unlock one kind of item */
extern char  byte_75AE88[64];                   /* message shown at the top of the screen */

char *strncpy(char *, const char *, unsigned int);
void *memset(void *, int, unsigned int);

void sub_1CCE60(Menu *menu)
{
    sub_1CBC30();
}

/* remember pad presses for the button codes */
void sub_1CCE70(int pressed, int buttons)
{
    if (pressed & 0x30FF) {
        g_padHistory[dword_75AEF0] = buttons & 0xFCFF;
        dword_75AEF0 = (dword_75AEF0 + 1) % 20;
    }
}

int sub_1CCEB0(int kind)
{
    return byte_75AEF8[kind];
}

void sub_1CCEC0(void)
{
    if (dword_75AF00 > 0) {
        dword_75AF00--;
        sub_19D70(1);
        textSetFont(3);
        sub_42130(20.0f, 20.0f, byte_75AE88, 0x7F7F7F7F, 0x7F);
    }
}

void sub_1CCF00(void)
{
    SoundRequest sound;
    char *text;

    g_allUnlocked = 1 - g_allUnlocked;
    sub_45390(&sound);
    sound.id = g_allUnlocked ? 3345 : 3347;
    sub_45820(&sound);
    sub_1CD200(g_allUnlocked);
    text = strFormat("UNLOCK FEATURES: %d", g_allUnlocked);
    strncpy(byte_75AE88, text, 63);
    byte_75AE88[63] = 0;
    dword_75AF00 = 120;
}

void sub_1CCF80(void)
{
    int i, j, pos, match;
    ButtonCode *code = g_buttonCodes;

    for (i = 0; i < 7; i++, code++) {
        pos = (dword_75AEF0 - code->length + 20) % 20;
        match = 1;
        for (j = 0; j < code->length && match; j++) {
            if (g_padHistory[pos] != code->buttons[j])
                match = 0;
            pos = (pos + 1) % 20;
        }
        if (match) {
            code->action();
            memset(g_padHistory, 0, sizeof(g_padHistory));
        }
    }
}
