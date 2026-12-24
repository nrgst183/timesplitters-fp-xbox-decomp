/* 0x055000-0x07FFFF: accessors and other one-liners whose systems are not identified yet */
#include <string.h>
#include "types.h"
#include "level.h"
#include "menu.h"
#include "profile.h"
#include "actors.h"
#include "editor.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "text.h"
#include "draw.h"
#include "game.h"
#include "model.h"
#include "pak.h"
#include "menuadd.h"
#include "animcalls.h"
#include "rules.h"
#include "uicalls.h"
#include "matchvars.h"

extern char *off_4D19DC[];
extern int dword_7018AC;
extern int dword_4D28A4[];
extern int dword_4D28B8[];
extern struct { char unk00[256]; } unk_7018B8[4];

void sub_5FDC0(void *, int);
int sub_66170(int, int);
int sub_66280(int, int, int);
void sub_1B6130(void);
void sub_22CE60(void);
void sub_BDAB0(void);

void sub_55D80(Camera *a) { dword_7E71C8 = a; }
void sub_55EA0(void) { memcpy(&dword_6D6058, dword_7E71C8, sizeof(dword_6D6058)); }

void sub_58660(void *p) { F32(p, 264) = 0; }
void sub_58670(void *p, float a) { F32(p, 264) = a; }
void sub_58C50(void *p, int a, int b) { S32(p, 156) = a; S32(p, 160) = b; }

void sub_59BF0(Mtx *a) { dword_6D6E18 = a; }
void sub_59CB0(void) { dword_6D77F0--; dword_6D77F4 = 0; }
Mtx *sub_59CD0(void) { return &unk_6D6188[dword_6D77F0 + dword_6D77F4]; }
float sub_59D50(void *p) { return F32(PTR(g_animHeaders, S32(PTR(p, 4), 216) * 4), 24); }
int  sub_59D70(Prop *prop, int anim) { return prop->obj->slot[0].anim == anim; }
int  sub_59D90(void *p, int a) { return S32(PTR(p, 4), 300) == a; }
int  sub_59DB0(void *p, int a)
{
    if (S32(PTR(p, 4), 212) == a)
        return S32(PTR(p, 4), 292);
    return 0;
}

void sub_5A120(void) { dword_6D781C = 0; }
int  sub_5A130(char *name) { return pakOpen(name, 1, 1) >= 0; }
void sub_5FEB0(void *p) { sub_5FDC0(p, 1); }

char *sub_613C0(char *name) { return off_4D19DC[0]; }
int  sub_61430(Prop *a) { return animExists(modelGetAnimSlot(a)->anim) != 0; }

PlayerResult *sub_63EA0(int i) { return &unk_6F0B08[i]; }
void sub_64090(void) { memset(unk_6F0B08, 0, sizeof(unk_6F0B08)); dword_6F1188 = 0; }
void sub_640B0(void) { dword_6F118C = 0; }

int sub_64160(int player)
{
    player--;
    if (player >= 0 && player < 4)
        return dword_7DE500[player];
    return 0;
}

void sub_64180(int player, int a)
{
    player--;
    if (player >= 0 && player < 4)
        dword_7DE500[player] = a;
}

int  sub_646A0(Chr *chr) { return chr->score; }
int  sub_64CD0(void) { return dword_7613DC; }
int  sub_64D40(void) { return (g_gameFlags & 0x800000) && (g_gameFlags & 0x40); }

void sub_64E50(void)
{
    sub_BDAB0();
    sub_1B6130();
    sub_22CE60();
    sub_12C730();
    sub_2FE270();
}

int sub_65210(void)
{
    if (byte_7DE455 == 10)
        return 0;
    return g_gameFlags & 0x8000;
}

int  sub_65250(void) { return byte_7DE455 != 10 && !(g_gameFlags & 0x40); }
int  sub_65F20(void) { return dword_6F11B4 == 1 || dword_6F11B4 == 2; }
int  sub_66140(void) { return 27; }
int  sub_66150(void) { return 21; }
int  sub_66160(void) { return 13; }
int  sub_66200(int a) { return sub_66170(a, 0); }
int  sub_66210(int a) { return sub_66170(a, 1); }
int  sub_662D0(int a, int b) { return sub_66280(a, 0, b); }
int  sub_662F0(int a, int b) { return sub_66280(a, 1, b); }
char *sub_66470(int i) { return sub_3D7B0(dword_4D28B8[i]); }
int  sub_66490(int i) { return dword_4D28A4[i]; }
int  sub_66560(void) { return dword_7DE314; }
int  sub_66570(void) { return dword_7DE310; }
void sub_66580(int a) { dword_7DE310 = dword_7DE314; dword_7DE314 = a; }
void sub_665A0(void) { dword_6F11BC = 1; }
void sub_665B0(void) { dword_6F11BC = 0; }
int  sub_665C0(void) { return dword_6F11BC == 0; }
PlayerSettings *sub_69620(int i) { return &g_playerSlots[i].settings; }
Progress *sub_69630(void) { return dword_6F1E0C; }
int  sub_696D0(int i) { return g_playerSlots[i].info != 0; }
ReplayHeader *sub_69E60(void) { return dword_6F1E10; }
void *sub_69E70(void) { return dword_6F1E10 + 1; }
void sub_69E80(int unused) { sub_431F0(1, dword_6F1E10->setup.unk00, dword_6F1E10->size); }





void sub_70C30(void *menu, int a) { ((int *)menu)[0] = 0; ((int *)menu)[61] = a; }
int  sub_70D10(void *p, int i) { return S32(PTR(p, 144), i * 4 + 40); }
int  sub_70D30(void *p, int i) { return colourScaleAlpha(S32(PTR(p, 32), i * 4 + 60), F32(p, 244)); }
int  sub_70E30(void) { return S32(dword_7BB1E0, 4); }
void sub_70F20(Menu *menu, void *onClose) { menu->onClose = onClose; }
void sub_70F30(Menu *menu) { menu->flags &= ~2; }
void sub_70F40(Menu *menu) { menu->flags &= ~0x2000000; }
void sub_71010(void) { dword_7BA260[dword_7BA9E0].unk10[0] = 1; }
void sub_71030(void) { dword_7BA260[dword_7BA9E0].unk10[0] = 0; }
void sub_715C0(void) { S32(dword_7BB1E0, 16) = 1; }
int  sub_715D0(void *p) { return S32(p, 500); }
MenuItem *sub_71630(void) { return dword_7BB1D8; }
int  sub_71640(void) { return (int)dword_7BB1E4; }
void sub_71730(void *p, int a) { S32(p, 36) = a; }
void sub_71740(void *p, int a) { S32(p, 44) |= 1; S32(p, 36) = a; }
MenuItem *sub_71A40(Menu *p, int a) { return sub_719D0(p, a, S32(p, 392)); }

void sub_71C50(int a) { S32(dword_7BB1E0, 40) = a; }
float sub_71C60(void) { return F32(dword_7BB1E0, 52) - F32(dword_7BB1E0, 48); }

void sub_71C70(MenuItem *item, int on)
{
    item->flags &= ~1;
    if (on)
        item->flags |= 1;
}

void sub_71CD0(void *p, int on)
{
    S32(p, 12) &= ~1;
    if (on)
        S32(p, 12) |= 1;
}

void sub_71CF0(MenuItem *item, void *callback) { item->callback = callback; }
int  sub_71DE0(void *p) { return S32(p, 432) == 4 || S32(p, 432) == 5; }
void sub_71E00(void) { S32(dword_7BB1E8, 480) = 0; }
void sub_71E10(void) { S32(dword_7BB1E8, 484) = 0; }
void sub_71E20(void) { S32(dword_7BB1E8, 480) = 0; S32(dword_7BB1E8, 484) = 0; }
void sub_71E40(int a) { S32(dword_7BB1E8, 480) = a; }

int sub_73DE0(Menu *menu)
{
    int (*allowed)(Menu *) = menu->style->allowed;
    if (!allowed)
        return 1;
    return allowed(menu);
}

void sub_73E00(void) { dword_7018B4 = 1; }
void sub_746A0(Menu *menu) { F32(menu, 0x84) = 0; F32(menu, 0xC0) = 0; menu->scroll = 0; }
int  sub_746C0(void) { return dword_6F73E8; }
void sub_746D0(void *p) { S32(p, 68) |= 0x20; }
int  sub_74830(void) { return dword_7018AC; }
void sub_74840(Menu *p) { S32(p, 296) = -1; S32(p, 312) = -1; S32(p, 328) = -1; S32(p, 344) = -1; }
int  sub_75F40(void *p) { return !(S32(p, 64) & 0x30) && !sub_747C0(p); }
int  sub_78540(void) { return (int)sub_784A0(F32(PTR(dword_7BB1E8, 28), 48)); }
int  sub_79710(int a) { return (int)sub_79680(F32(PTR(dword_7BB1E8, 28), 48), a); }
int  sub_7A7A0(Menu *menu) { return sub_79C00(menu->parent); }
void sub_7BD90(void *p) { S32(PTR(p, 44), 412) = 0; sub_78D80(p); }

void sub_7D010(void)
{
    int i;
    for (i = 0; i < 4; i++)
        unk_7018B8[i].unk00[0] = 0;
}

void  sub_7D480(int a, float b) { sub_7D390(dword_7BB1D8, 1, a, b); }
void  sub_7D4D0(int a, float b) { sub_7D390(dword_7BB1D8, 3, a, b); }
