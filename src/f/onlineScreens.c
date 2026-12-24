#include <stdio.h>
#include <string.h>
#include "front.h"
#include "menu.h"
#include "text.h"
#include "dirBrowser.h"
#include "net.h"
#include "accounts.h"
#include "game.h"
#include "maths.h"
#include "system.h"
#include "weapons.h"
#include "pak.h"
#include "profile.h"
#include "draw.h"
#include "uicalls.h"
#include "netcalls.h"


extern char *off_4E8E28[], *off_4E8E40[];
extern char  byte_47602C[];
extern int   dword_79E6F0, dword_797E80;       /* the aspect ratio before the recording */


void  sub_12C8D0(int, int, char *src, char *dst);

void  sub_19AB00(Menu *);
void  sub_19AB30(Menu *);
void  sub_196C00(void);
void  sub_196C40(void);
void  sub_196C60(void);
void  sub_196330(Menu *);
int   sub_37340(int);
void  sub_69EB0(void);

void sub_195770(OnlineId *id, char *name)
{
    dword_74FA78.unk00[0] = id->unk00[0];
    dword_74FA78.unk00[1] = id->unk00[1];
    dword_74FA78.unk00[2] = id->unk00[2];
    dword_74FA78.unk00[3] = id->unk00[3];
    dword_74FA78.flags = id->flags;
    dword_74FA78.unk14 = id->unk14;
    strncpy(byte_752344, name, 55);
}

char *sub_195810(char *text, char *dst)
{
    char *before = off_4E8E28[(dword_7497A8 >> 4) & 3];
    char *after = off_4E8E40[-((dword_7497A8 >> 4) & 3)];

    strcpy(dst, before);
    strcat(dst, text);
    strcat(dst, after);
    return dst;
}

void sub_196380(Menu *menu)
{
    int     count = 0;
    int     shown, ready, i;
    NameRec *list;

    sub_37310();
    shown = 0;
    ready = 0;
    dword_76B150 = 0;
    list = sub_37320(&count);
    if (count == 0) {
        sub_79D60(byte_47602C, 0, 0x30004, 0, 0, 0);
        return;
    }
    for (i = 0; i < count; i++) {
        if (list[i].used) {
            int flags = sub_37340(i) ? 0 : 5;
            sub_79D60(list[i].name, list[i].index, flags | 0x30000, 0, sub_196330, 0);
            shown++;
            if (sub_37340(i))
                ready++;
        }
    }
    if (ready == 0 && shown > 0)
        sub_77110(menu, 0);
}

void sub_196C80(void)
{
    sub_75B70(0, sub_3D7B0(6839), 60.0f, 0, sub_196C00);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6840), -1, 0x32C04, 0, 0, 0);
    sub_78540();
    sub_79D60(sub_3D7B0(6842), -1, 0x32C00, 0, sub_196C40, 0);
    sub_79D60(sub_3D7B0(6843), -1, 0x32C00, 0, sub_196C60, 0);
    sub_795B0(1.0f);
    sub_771D0(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_75E70();
}

void sub_19C690(Menu *menu)
{
    DirLevel *list = sub_2DB830();
    int i;

    sub_75B70(0x28000, sub_3D7B0(7068), 90.0f, sub_19AB00, sub_19AB30);
    sub_71E20();
    sub_780E0(60.0f, 0);
    for (i = 0; i < list->count; i++)
        sub_79D60(list->entry[i].name, i, 0x4000, 5.0f, 0, 0);
    sub_781A0();
    sub_70F40(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(2, sub_3D7B0(1037), 0, 0);
    sub_75E70();
}

void sub_1958B0(Menu *menu)
{
    char text[128];
    unsigned int colour;

    if (!dword_756F0C) {
        colour = ((int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
        sub_195810(menu->title, text);
        textSetFont(21);
        sub_2D8E20(text, &colour, textWidth(text), 1, sub_2D8440(1));
    }
}

void sub_195940(Menu *menu)
{
    char lines[2][128];
    unsigned int colours[2];
    float width;

    sub_40370(lines[0], sub_3D7B0(6810), 0);
    width = textWidth(lines[0]);
    colours[0] = ((int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
    sub_12C8D0(0, 1, strFormat("  %s", sub_3D7B0(6707)), lines[1]);
    width = textWidth(lines[1]) + (width + 20.0f);
    colours[1] = ((int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
    textSetFont(21);
    sub_2D8E20(lines[0], colours, width, 2, sub_2D8440(1));
}

void sub_19A730(Menu *menu)
{
    float move = 0.0f;
    float limit = menu->height - (menu->unk70 - menu->unk6C);
    int i;

    for (i = 0; i < 4; i++) {
        if (menu->players & (1 << i)) {
            float axis = sub_42970(i, 2);
            if (axis == 0.0f) {
                if (sub_42760(i) & 4)
                    move = 1.0f;
                else if (sub_42760(i) & 8)
                    move = -1.0f;
                else
                    move = 0.0f;
            } else
                move = axis;
        }
    }
    menu->scroll -= move;
    if (menu->scroll < 0.0f)
        menu->scroll = 0.0f;
    if (menu->scroll > limit)
        menu->scroll = limit;
    if (!sub_1B2FD0(dword_4E8E8C) && (menu->buttons & 0x800000))
        frontGoto(menu, 78);
}

void sub_19A910(Menu *menu)
{
    float limit = menu->height - (menu->unk70 - menu->unk6C);
    float move = 0.0f;
    int i;

    for (i = 0; i < 4; i++)
        if (menu->players & (1 << i))
            move = sub_42970(i, 4);
    menu->scroll -= move;
    if (menu->scroll < 0.0f)
        menu->scroll = 0.0f;
    if (menu->scroll > limit)
        menu->scroll = limit;
}

/* the recording that was downloaded: it is played back when its three checksums are right and it was made with the same order of dates (guess) */
void sub_19FBC0(Menu *menu)
{
    int size, error;
    unsigned int all, start, rest;
    int length;
    int status = sub_32F10(&size, &error);

    if (status == 2) {
        length = sub_69E60()->size + 308;
        all = crc32((unsigned char *)&sub_69E60()->size, length);
        start = crc32((unsigned char *)&sub_69E60()->size, 308);
        rest = crc32((unsigned char *)(sub_69E60() + 1), sub_69E60()->size);
        if (all == sub_69E60()->crcAll && start == sub_69E60()->crcStart && rest == sub_69E60()->crcData) {
            if (sub_69E60()->dateOrder != dword_74CF60 + 1) {
                frontGoto(menu, 212);
            } else {
                dword_79E6F0 = dword_4C0458;
                dword_797E80 = dword_4C045C;
                dword_4C0458 = sub_69E60()->aspectX;
                dword_4C045C = sub_69E60()->aspectY;
                sub_69EB0();
            }
        } else
            frontGoto(menu, 212);
    } else if (status == -1)
        frontGoto(menu, 212);
}
