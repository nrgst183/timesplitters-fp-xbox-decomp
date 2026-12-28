/* multiplayer setup menus: the characters and weapons that can be chosen (150 entries), option values to list positions, rules about what is
   allowed, the bots, the screen where the players choose their characters, the sound settings.
   0x2BE260 to 0x2BE850 were src/k/mpitems.c: 0x2C0310 keeps ecx and edx over the call of 0x2BE270.
   0x2BEA80 to 0x2BF7A0 were src/k/mpdraw.c: they lie between functions of this file.
   0x2BF810 to 0x2BFF90 were src/k/mpmodels.c: 0x2CB700 matches only with the turning model and its size as static variables of one file.
   0x2BE890 to 0x2BEA50 were src/k/mpmenu.c: 0x2C1490 keeps edx over the call of 0x2BEA00, so the original had them in one file.
   0x2CB1E0 to 0x2CB550, 0x2CBAF0 to 0x2CBBA0 and 0x2D6550 to 0x2D67F0 were src/l/unlockScreens.c, 0x2D6E10 was in src/l/frontStart.c: they use the same static model */
#include <string.h>
#include <math.h>
#include "front.h"
#include "editor.h"
#include "menu.h"
#include "actors.h"
#include "profile.h"
#include "text.h"
#include "menustyle.h"
#include "model.h"
#include "effects.h"
#include "weapons.h"
#include "physics.h"
#include "propparts.h"
#include "game.h"
#include "modes.h"
#include "net.h"
#include "level.h"
#include "system.h"
#include "sound.h"
#include "panels.h"
#include "draw.h"
#include "texture.h"
#include "maths.h"
#include "chrtype.h"
#include "setup.h"
#include "blocks.h"
#include "screen.h"
#include "icons.h"
#include "menuadd.h"
#include "menulook.h"
#include "animcalls.h"
#include "chrcalls.h"
#include "drawcalls.h"
#include "loading.h"
#include "maptiles.h"
#include "rules.h"
#include "soundcalls.h"
#include "uicalls.h"
#include "drawstate.h"
#include "matchvars.h"
#include "gamecalls.h"
#include "mapcalls.h"
#include "menucalls.h"
#include "worldcalls.h"
#include "netcalls.h"
#include "frontvars.h"

int sub_32A620(void);

static float dword_75F7FC;
extern MenuDef off_5236EC[1], off_5236FC[1];
void  sub_312B00(Menu *menu), characterSetPut(int index, int weapon);
IdSet *characterSetGet(void);
extern int dword_5236C8[];
extern MenuDef off_5246CC[1];
extern float dword_76004C;
int  sub_664A0(int player, float alpha);

extern MenuDef off_523810[1];

extern MenuDef off_523800[1];
extern MenuDef off_4E9C84[1], off_52370C[1];

extern MenuDef off_52371C[1], off_52373C[1], off_523820[1], off_523840[1], off_523880[1], off_52374C[1], off_52372C[1];
extern Cond unk_523638, unk_52364C;
int sub_1CD8F0(Cond *cond);
void memSetDebug(int on);
void sub_1CC050(Menu *menu);
void sub_2BF830(Menu *menu);
void sub_2C8400(Menu *menu);
void sub_2CA330(Menu *menu);
void sub_2CA8B0(Menu *menu);
void sub_2D3D30();
void sub_2D4040(Menu *menu);
void sub_32AFE0(Menu *menu, void *done, void *cancel, int a);






extern WeaponSet dword_75FB58;
extern int dword_7613D4, dword_5236BC, dword_5236C0;
extern volatile int dword_7613D8;
extern MenuDef off_523870[1], off_5238C0[1], off_5238D0[1], off_52376C[1];
extern char unk_75F800[160], unk_760050[0x1210];

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

int sub_2BFEC0(int);
void  sub_45C60(void);
Menu *sub_2E46A0(int player);
int   sub_71640(void);
void  debugNull();
void  sub_81D40(int x0, int y0, int x1, int y1, unsigned int colour, unsigned char left, unsigned char right);
void sub_30210(int, int, int), sub_46260(float), sub_70D50(void);
int   sub_70D90(void);
extern int dword_78A0E0[4];
void  sub_2C3AC0(Menu *menu), sub_2C3BF0(Menu *menu), sub_2C3D30(Menu *menu);

extern const int    dword_49F544[11], dword_49F570[7];
extern const float  flt_49F58C[3];
extern int          dword_523680[12];


void sub_347BB0(int player), sub_46C80(void);
void sub_347CF0(int, float alpha, int player, Prop *prop, Prop *weapon);
MpItem *sub_2BE590(int weapon, int variant);
extern int   dword_5237C4[7];                   /* the lines of the third list: pictures, */
extern short word_5201D8[7];                    /* texts, */
extern char *off_52378C[7][2];                  /* and what stands at the right */
void  sub_2C00F0(BotSlot *slots);
#define SETUP_UNK94 frontVars.setup.unk94
void sub_2CB210(void), debugNull();
extern int dword_5246E4;                        /* the recorded game that is shown next, 1 to 5 */
int sub_22D790(ModeDef *def);
int   sub_22D7C0(ModeDef *def, Menu *menu, int unused, float *box, int y, int draw);
extern int dword_5236B0;
extern char off_47DBBC[];
#define NUM_MP_ITEMS 150
#define TEX_WIDTH(t)  (g_texTable->info[t].width)
#define TEX_HEIGHT(t) (g_texTable->info[t].height)
#define RGBA(r, g, b, a) (((r) << 24) | ((g) << 16) | ((b) << 8) | ((a) & 0xFF))
#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))
#define CLAMP01(x) MAX(0.0f, MIN(1.0f, x))

/* the characters that can be chosen on the setup screen, in groups */
typedef struct {
    int   chr[NUM_MP_ITEMS];    /* 0x000 */
    int   picture[NUM_MP_ITEMS];        /* 0x258 */
    signed char variant[NUM_MP_ITEMS];  /* 0x4B0 */
    int   teams[4];             /* 0x548 the lines of the list of teams, -1 = none */
    int   lines[7];             /* 0x558 those of the third list */
    int   count;                /* 0x574 */
    int   groups;               /* 0x578 */
    unsigned char first[64];    /* 0x57C first of each group, */
    unsigned char size[64];     /* 0x5BC and how many */
} ChrList;
ASSERT_OFFSET(ChrList, teams, 0x548);
ASSERT_SIZE(ChrList, 0x5FC);

extern ChrList dword_78A720;
extern Prop *dword_75FCBC, *dword_7613EC;
extern int  dword_761380, dword_760028, dword_78AEB8, dword_78AEE8;
extern unsigned char byte_7BA034, byte_75FBFC[4][2];
extern Camera unk_789D60[];
extern float unk_75F6F0[4][16];
extern PropLight unk_7B67E0[4];

/* the animations of the characters of the setup screen, 20 bytes, by MpItem.unk28[1]; and those of their weapons */
typedef struct { int anim[3]; int weapon; unsigned char flags, pad[3]; } ChrPose;       /* start, wait, chosen (guess); index into the next or -1; 1: no change at the start */
extern ChrPose dword_5210F0[97];
extern int  dword_78AEB0, dword_75FB48;
extern MenuDef off_5237F0[1];

/* is it one of the three game types whose prop turns on the screen? */
#define SHOWS_PROP() (frontVars.kind == 7 && (frontVars.challenge == 6 || frontVars.challenge == 7 || frontVars.challenge == 8))

/* the line of the bots, or of the weapons in the map maker, that is chosen */
#define CURRENT_SET() (dword_79094C == 102 ? sub_3129D0() : sub_69640()->weaponSet)

/* how many slots there are */
#define NUM_SLOTS() (dword_79094C == 102 ? 10 : sub_2BEA00(frontVars.unk2C) - dword_5236C4)

void  sub_314210(BotSlot *slots);
void  sub_3141B0(BotSlot *slots);
extern int dword_78A068, dword_78AEAC;
extern MenuDef off_5237E0[1];
int   viewFolded35DE60(int stage), stageFolded35DE60(int stage);
int sub_66490(int medal);
extern PropLight dword_7B6930;
static float dword_75FB4C, dword_75FB50;
static Prop *dword_760048;
extern char off_47DB38[];
void  sub_2C7710(void);
int sub_1CDA70(int id, int set), sub_1CD900(int rules), sub_2FDA20(int mode), sub_22DF10(int *def, int players), stageUnk54(int stage);
void sub_1CC190(void);
extern float dword_7E728C;
extern char  word_478220[];

extern IdSet unk_75FC78;
extern int        dword_7613CC, dword_523660[], dword_523670[];


int sub_2BE260(void)
{
    return NUM_MP_ITEMS;
}

int sub_2BE270(int weapon)
{
    switch (weapon) {
    case 10:
    case 11:
    case 36:
    case 99:
        return 1;
    }
    return 0;
}

/* text id of an entry's name; some weapons have one name per variant */
int sub_2BE300(int index)
{
    if (index >= 0 && index < sizeof(unk_521A18) / sizeof(unk_521A18[0])) {
        switch (unk_521A18[index].id) {
        case 10:
            switch (unk_521A18[index].group) {
            case 0: return 3615;
            case 1: return 3616;
            case 2: return 3617;
            case 3: return 3614;
            }
            break;
        case 99:
            switch (unk_521A18[index].group) {
            case 0: return 3623;
            case 1: return 3624;
            }
            break;
        case 36:
            switch (unk_521A18[index].group) {
            case 0: return 3618;
            case 1: return 3516;
            }
            break;
        case 11:
            switch (unk_521A18[index].group) {
            case 0: return 3487;
            case 1: return 3488;
            case 2: return 3489;
            }
            break;
        }
        return dword_53A3C8[unk_521A18[index].id].name;
    }
    return 0;
}

MpItem *sub_2BE590(int weapon, int variant)
{
    int i;

    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++)
        if (unk_521A18[i].id == weapon && (variant < 0 || unk_521A18[i].group == variant))
            return &unk_521A18[i];
    return 0;
}

Cond *sub_2BE5E0(int weapon, int variant)
{
    MpItem *item = sub_2BE590(weapon, variant);
    if (item)
        return &item->cond;
    return 0;
}

int sub_2BE600(int weapon, int variant)
{
    int i;

    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++)
        if (unk_521A18[i].id == weapon
            && (variant < 0 || unk_521A18[i].group == variant || unk_521A18[i].group == -1))
            return i;
    return -1;
}

int sub_2BE650(int weapon, int variant)
{
    return sub_2BE300(sub_2BE600(weapon, variant));
}

int sub_2BE670(int index)
{
    return unk_521A18[index].value;
}

int sub_2BE690(int weapon, int variant)
{
    int i;

    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++) {
        if (unk_521A18[i].id == weapon) {
            if (sub_2BE270(weapon)) {
                if (variant == unk_521A18[i].group)
                    return unk_521A18[i].value;
            } else {
                return unk_521A18[i].value;
            }
        }
    }
    return -1;
}

char *sub_2BE6F0(int index)
{
    return sub_3D7B0(dword_537210[index].text);
}

int sub_2BE710(int index) { return dword_75FC08[index]; }

int sub_2BE720(int index) { return dword_75FD48[index]; }

int sub_2BE730(void)
{
    return sub_69640()->itemSet;
}

void sub_2BE740(int value)
{
    sub_69640()->itemSet = value;
}

int sub_2BE750(void)
{
    if (dword_79094C == 100 && !(sub_32A5B0(g_mapData, 0xC77668)->flags & 0x8000))
        return 0;
    return 1;
}

static void sub_2BE780(IdSet *dst, SavedIds *src)
{
    int i;

    dst->id = 0;
    dst->count = src->count;
    for (i = 0; i < src->count; i++)
        dst->item[i] = src->item[i];
}

IdSet *sub_2BE7C0(void)
{
    MapHeader *data = sub_32A5B0(g_mapData, 0xC77668);
    int set;

    if (data) {
        set = data->itemSet;
        memset(&unk_75FC78, 0, sizeof(unk_75FC78));
        if (set >= 10)
            sub_2BE780(&unk_75FC78, &data->characters);
        else
            unk_75FC78 = unk_518BF8[set + 12];
        if (byte_7DE455 == 10)
            unk_75FC78.item[unk_75FC78.count++] = 56;
        return &unk_75FC78;
    }
    return &unk_518BF8[9];
}

int sub_2BE850(int *out)
{
    int i = dword_7613CC;
    int value = dword_523660[i];

    if (out)
        *out = dword_523670[i];
    dword_7613CC = (i + 1) % 4;
    return value;
}

/* finds the character in the list of all: its group and its place in it */
static void sub_2BE460(ChrPreview *p)
{
    int group = 0;
    int i;

    for (i = 0; i < dword_78A720.count; i++) {
        if (dword_78A720.chr[i] == p->chr && (p->variant < 0 || dword_78A720.variant[i] == p->variant)) {
            p->group = group;
            p->place[group] = i - dword_78A720.first[group];
            return;
        }
        if (i - dword_78A720.first[group] == dword_78A720.size[group] - 1)
            group++;
    }
}

int sub_2BE890(void)
{
    int value, i;

    switch (frontVars.setup.mode) {
    case 2:
        value = frontVars.setup.unk68;
        break;
    case 9:
        value = frontVars.setup.unk64;
        break;
    default:
        return 0;
    }
    for (i = 0; i < 11; i++)
        if (dword_49F544[i] == value)
            return i;
    return -1;
}

/* time limit; tries the other video rate too (50 or 60 ticks a second) */
int sub_2BE8D0(void)
{
    int i, rate;

    for (i = 0; i < 7; i++)
        if (dword_49F570[i] == frontVars.setup.unk60 / (60 * dword_4E8CEC))
            return i;
    rate = dword_4E8CEC == 60 ? 50 : 60;
    for (i = 0; i < 7; i++)
        if (dword_49F570[i] == frontVars.setup.unk60 / (60 * rate))
            return i;
    return -1;
}

int sub_2BE950(void)
{
    int i;

    for (i = 0; i < 12; i++)
        if (dword_523680[i] == frontVars.setup.unk74)
            return i;
    return -1;
}

int sub_2BE980(float value)
{
    int i;

    for (i = 0; i < 3; i++)
        if (value == flt_49F58C[i])
            return i;
    return 0;
}

int sub_2BE9B0(void)
{
    int *slot = &sub_69640()->types[frontVars.setup.mode].unk00;
    int kind = dword_4D1F78[frontVars.setup.rules].unk0C;

    if (kind == 1 || (kind == 2 && *slot))
        if (dword_79094C == 101 || netIsActive())
            return 1;
    return 0;
}

int sub_2BEA00(int index)
{
    int column = 0;

    if (frontVars.kind == 5 && frontVars.setup.rules == 16)
        column = 1;
    switch (frontVars.kind) {
    case 11:
        column = 2;
        break;
    case 13:
        column = 3;
        break;
    }
    return dword_4D2388[index].unk14[column];
}

int sub_2BEA50(int chr)
{
    if (frontVars.setup.rules == 19 && sub_D6C90(chr))
        return 0;
    return 1;
}

/* keeps the bots of the current set in the settings */
void sub_2BFFD0(void)
{
    GameSettings *settings = sub_69640();
    int i;

    if (dword_79094C == 102) {
        sub_314210(dword_75FD90);
        return;
    }
    for (i = 0; i < 10; i++) {
        if (i < NUM_SLOTS() && settings->weaponSet >= 12) {
            settings->weaponSets[settings->weaponSet - 12].slot[i].weapon = dword_75FD90[i].chr;
            settings->bots[settings->weaponSet].variant[i] = dword_75FD90[i].unk18;
        }
        if (!settings->unk010)
            settings->bots[settings->weaponSet].strength[i] = dword_75FD90[i].unk08;
        settings->bots[settings->weaponSet].on[i] = dword_75FD90[i].on;
        settings->bots[settings->weaponSet].team[i] = dword_75FD90[i].team;
    }
}

void sub_2BEA80(void)
{
    sub_79B70(dword_7613E4, off_5246CC);
}

int sub_2BEAA0(void)
{
    return (int)sub_79B70(dword_7613E4, off_5236DC);
}

/* a picture that fades in from the left; a locked one is dark, can be another picture and gets a lock */
void sub_2BEAC0(Menu *menu, MenuItem *item, Rect *rect, int texture, int lockedTexture)
{
    unsigned int fade = (unsigned int)(menu->alpha * 127.0f) & 0xFF;
    unsigned int light = fade | 0x7F7F7F00;
    unsigned int dim = fade | 0x1E232800;
    int shown = (item->flags & 1) && lockedTexture >= 0 ? lockedTexture : texture;
    float x = (rect->x1 - rect->x0) * 0.1682f + rect->x0;
    float u = (float)g_texTable->info[shown].width * (0.1682f * 16.0f);
    unsigned int colour = item->flags & 1 ? dim : light;
    unsigned int clear = colour & 0xFFFFFF00;

    sub_1ED60(2);
    sub_1ED50(shown);
    sub_19D70(1);
    sub_1BA70(rect->x0, rect->y0, x, rect->y1, 0, 0, (int)u, g_texTable->info[shown].height << 4,
              SWAP_COLOUR(clear), SWAP_COLOUR(colour), SWAP_COLOUR(clear), SWAP_COLOUR(colour));
    sub_1B7B0(x, rect->y0, rect->x1, rect->y1, (int)u, 0, g_texTable->info[shown].width << 4, g_texTable->info[shown].height << 4, colour);
    sub_1ED60(1);
    if (item->flags & 1) {
        int lock = texGetId(327);

        sub_1ED50(lock);
        sub_1F090((int)rect->x0, (int)rect->y0, (int)((rect->x1 - rect->x0) * 0.35f + rect->x0), (int)((rect->y1 - rect->y0) * 0.5f + rect->y0), 0, 0,
                  g_texTable->info[lock].width << 4, g_texTable->info[lock].height << 4, light);
    }
}

/* a picture in the middle of a place, which grows and shrinks once a second while its line is highlighted; a locked one gets a lock */
void sub_2BECE0(Menu *menu, MenuItem *item, Rect *rect, int texture)
{
    float time = (1.0f / dword_4E8CEC) * dword_7497A8;
    int x = (int)((float)(int)((rect->x1 - rect->x0) * 0.5f) + rect->x0);
    int half = (int)((rect->y1 - rect->y0) * 0.5f);
    int y = (int)(rect->y0 + (float)half);
    int height = (int)((float)half * 0.95f);
    int width = (int)((float)height * 1.3333334f);
    unsigned int fade = (unsigned int)(menu->alpha * 127.0f) & 0xFF;
    unsigned int light = fade | 0x7F7F7F00;
    unsigned int dim = fade | 0x5A5A5A00;
    float scale = 0.9f;
    int locked = item && (item->flags & 1);

    if (item && sub_757E0(item))
        scale = (SINE(time * 6.2831855f) + 1.0f) * 0.05f + 0.9f;
    sub_1ED60(2);
    sub_1ED50(texture);
    sub_19D70(1);
    sub_1F090((int)((float)x - (float)width * scale), (int)((float)y - (float)height * scale), (int)((float)x + (float)width * scale), (int)((float)y + (float)height * scale), 0, 0,
              g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, locked ? dim : light);
    sub_1ED60(1);
    if (item && (item->flags & 1)) {
        int left = x - width;
        int lock = texGetId(327);

        sub_1ED50(lock);
        sub_1F090((int)((float)dword_7E71C8->height * 0.015f + (float)left), (int)((float)dword_7E71C8->height * 0.03f + rect->y0),
                  (int)((float)dword_7E71C8->width * 0.125f + (float)left), (int)((float)dword_7E71C8->height * 0.15f + rect->y0), 0, 0,
                  g_texTable->info[lock].width << 4, g_texTable->info[lock].height << 4, light);
    }
}

/* the same at the right end of a line */
void sub_2BEFB0(Menu *menu, MenuItem *item, Rect *rect, int texture)
{
    float time = (1.0f / dword_4E8CEC) * dword_7497A8;
    int width = (int)(dword_7BA038 * 8.0f);
    int x = (int)(rect->x1 - (float)width - dword_7BA038 * 2.0f);
    int half = (int)((rect->y1 - rect->y0) * 0.5f);
    int y = (int)((float)half + rect->y0);
    int height = (int)((float)half * 0.85f);
    float scale = 0.9f;
    unsigned int fade = (unsigned int)(menu->alpha * 127.0f) & 0xFF;
    unsigned int light = fade | 0x7F7F7F00;
    unsigned int dim = fade | 0x5A5A5A00;

    if (sub_757E0(item))
        scale = (SINE(time * 6.2831855f) + 1.0f) * 0.05f + 0.9f;
    sub_1ED60(2);
    sub_1ED50(texture);
    sub_19D70(1);
    sub_1F090((int)((float)x - (float)width * scale), (int)((float)y - (float)height * scale), (int)((float)x + (float)width * scale), (int)((float)y + (float)height * scale), 0, 0,
              g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, item->flags & 1 ? dim : light);
    sub_1ED60(1);
    if (item->flags & 1) {
        int left = x - width;
        int lock = texGetId(327);

        sub_1ED50(lock);
        sub_1F090((int)((float)dword_7E71C8->height * 0.015f + (float)left), (int)((float)dword_7E71C8->height * 0.03f + rect->y0),
                  (int)((float)dword_7E71C8->width * 0.125f + (float)left), (int)((float)dword_7E71C8->height * 0.15f + rect->y0), 0, 0,
                  g_texTable->info[lock].width << 4, g_texTable->info[lock].height << 4, light);
    }
}

#pragma warning(push)
#pragma warning(disable: 4244)     /* float to int */
/* picture stretched over a rectangle */
void sub_2BF260(Rect *r, int tex, unsigned int colour)
{
    sub_1ED50(tex);
    sub_19D70(1);
    sub_1F090(r->x0, r->y0, r->x1, r->y1, 0, 0, TEX_WIDTH(tex) * 16, TEX_HEIGHT(tex) * 16, colour);
}

/* the same with a background plate */
void sub_2BF2C0(Rect *r, int tex, unsigned int plateColour, unsigned int colour)
{
    int plate = texGetId(308);

    sub_1ED60(1);
    sub_19650(0);
    sub_1ED50(plate);
    sub_19D70(2);
    sub_1F090(r->x0, r->y0, r->x1, r->y1, 0, 0, TEX_WIDTH(plate) * 16, TEX_HEIGHT(plate) * 16, plateColour);
    sub_19D70(1);
    if (tex > -1) {
        sub_1ED50(tex);
        sub_1F090(r->x0, r->y0, r->x1, r->y1, 0, 0, TEX_WIDTH(tex) * 16, TEX_HEIGHT(tex) * 16, colour);
    }
}

void sub_2BF3A0(Menu *page, MenuItem *item, Rect *r, int tex)
{
    unsigned int colour = RGBA(127, 127, 127, (int)(page->alpha * 127.0f));
    unsigned int dimColour = RGBA(90, 90, 90, (int)(page->alpha * 127.0f));
    unsigned int plate = RGBA(127, 127, 127, (int)(page->alpha * 64.0f));
    unsigned int dimPlate = RGBA(90, 90, 90, (int)(page->alpha * 64.0f));

    sub_757E0(item);
    if (item->flags & 1)
        sub_2BF2C0(r, tex, dimPlate, dimColour);
    else
        sub_2BF2C0(r, tex, plate, colour);
    if (frontVars.kind == 9 && sub_1CD900(item->id))
        return;
    if (item->flags & 1) {
        int lock = texGetId(327);
        sub_1ED50(lock);
        sub_1F090(r->x0, r->y0, (r->x1 - r->x0) * 0.5f + r->x0, (r->y1 - r->y0) * 0.5f + r->y0,
                  0, 0, TEX_WIDTH(lock) * 16, TEX_HEIGHT(lock) * 16, colour);
    }
}

/* controller number, 1 to 4 */
void sub_2BF4E0(int player, int x, int y, int w, int h, float alpha)
{
    int tex;

    if (player > 0) {
        if (player >= 4)
            player = 4;
        tex = texGetId(dword_5236C8[player]);
        sub_19D70(1);
        sub_1ED50(tex);
        sub_1F090(x, y, x + w, y + h, 0, 0, TEX_WIDTH(tex) * 16, TEX_HEIGHT(tex) * 16,
                  RGBA(127, 127, 127, (int)(alpha * 127.0f)));
    }
}

void sub_2BF580(int player, int x, int y, int w, int h, int a, int b, int c, int d)
{
    int tex;

    if (player > 0) {
        if (player >= 4)
            player = 4;
        tex = texGetId(dword_5236C8[player]);
        sub_19D70(1);
        sub_1ED50(tex);
        sub_1C7F0(x, y, x + w, y + h, 0, 0, TEX_WIDTH(tex) * 16, TEX_HEIGHT(tex) * 16,
                  0x7F7F7F7F, 0x7F7F7F7F, 0x7F7F7F7F, 0x7F7F7F7F, a, b, c, d);
    }
}

/* controller number with a glow behind it */
void sub_2BF650(int player, int x, int y, int w, int h, float alpha)
{
    int tex = texGetId(654);
    float scale = 0.6f;
    unsigned int colour;
    int size;
    int cx = x + w / 2;
    int cy = y + h / 2;

    if (player)
        scale = 2.0f;
    size = dword_4C0460 * (h * scale);
    colour = RGBA(127, 127, 127, (int)(alpha * 50.0f));
    if (player >= 4)
        player = 4;
    if (player > 0)
        colour = sub_664A0(player, alpha);
    sub_2BF4E0(player, x, y, w, h, alpha);
    sub_19D70(2);
    sub_1ED50(tex);
    sub_1F090(cx - size, cy - size, cx + size, cy + size, 0, 0, TEX_WIDTH(tex) * 16, TEX_HEIGHT(tex) * 16, colour);
}

void sub_2BF770(Menu *menu)
{
    menu->flags |= 0x40;
    menu->title = sub_3D7B0(3661);
    dword_76004C = 0.0f;
}

void sub_2BF7A0(void)
{
    sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
    sub_2D8E20(0, 0, 0, 0, 0);
    if (frontVars.kind == 1)
        sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, RGBA(0, 0, 0, (int)(dword_76004C * 127.0f)));
}

#pragma warning(pop)

void sub_2BF810(Menu *menu, char *item)
{
    sub_69640()->itemSet = *(int *)(item + 0xC8);
}

void sub_2BF830(Menu *menu)
{
    int i, set;

    if (dword_79094C == 102) {
        sub_312B00(menu);
        return;
    }
    set = sub_69640()->itemSet;
    if (frontVars.kind != 9 && (set == 15 || set == 9))
        sub_69640()->itemSet = 0;
    sub_7D480(0x30400, 0.0f);
    for (i = 0; i < 16; i++) {
        menuAddOption(dword_75FD48[i]);
        if (frontVars.kind != 9 && (i == 15 || i == 9))
            sub_71CD0((void *)sub_71640(), 1);
    }
    sub_71630()->flags |= 0x4000000;
    sub_71CF0(sub_71630(), sub_2BF810);
    sub_75430(sub_71630(), sub_69640()->itemSet);
}

void sub_2BF910(Menu *menu)
{
    Menu *list;
    int slot, set;

    if (menu->list->flags & 1)
        return;
    list = menuFindChild(menu->parent, (int)off_5236EC);
    slot = list->column - 2;
    if (dword_79094C == 102) {
        characterSetPut(slot, menu->item);
    } else {
        set = sub_69640()->itemSet - 10;
        sub_69640()->sets[set].item[slot] = menu->item;
    }
    if (list->item < 5) {
        list->item++;
        sub_74460(list, list->item, 0);
    }
    sub_77400(menu->parent, off_5236EC);
}

void sub_2BF9C0(Menu *menu)
{
    if (sub_74760(menu)) {
        menu->flags &= ~0x100;
        if (dword_78AEB0 != menu->item) {
            dword_78AEB0 = menu->item;
            dword_75F7FC = 1.0f;
        }
    } else {
        menu->flags |= 0x100;
    }
    if (padGetButtons(0) & 0x120) {
        if (dword_7BA16C) {
            int id = dword_7BA178->select;
            SoundRequest sound;
            sub_45390(&sound);
            sound.id = id;
            sub_45820(&sound);
        }
        sub_77400(menu->parent, off_5236EC);
    }
}

void sub_2BFA70(void)
{
    int flags = 0x20900 | (dword_79094C == 102 ? 0 : 0x2000);
    int i, weapon;

    sub_75B70(dword_79094C == 102 ? 0 : 0x20000, 0, 40.0f, 0, 0);
    sub_79D60(sub_3D7B0(3719), -1, 0x30004, 6.6f, 0, 0);
    sub_79710(0);
    sub_71B10(1, 1.8f, 1, 1);
    sub_780E0(67.5f, 0);
    for (i = 1; i < 70; i++) {
        weapon = dword_4FC888[i];
        if (sub_1CD9D0(weapon)) {
            sub_79D60(sub_3D7B0(dword_4FB190[weapon].name), weapon, flags, 0.0f, sub_2BF910, 0);
            if (sub_64E70(frontVars.setup.rules, weapon))
                sub_71C70(sub_71630(), 1);
        }
    }
    sub_781A0();
    sub_772E0(dword_7BB1E8, 51.0f);
    if (dword_79094C == 102)
        sub_77320(dword_7BB1E8, 7.5f);
    else
        sub_77320(dword_7BB1E8, 5.0f);
    sub_74A00(0, sub_3D7B0(3722), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_75E70();
}

void sub_2BFBF0(void)
{
    if (dword_79094C != 102) {
        if (dword_760048) {
            propFree(dword_760048);
            dword_760048 = 0;
        }
        dword_75FB4C = 0.0f;
    }
}

/* shows the selected weapon's model, growing and turning */
void sub_2BFC30(Menu *menu)
{
    int model = -1;
    float dt;

    if (dword_79094C == 102)
        return;
    dt = 1.0f / dword_4E8CEC;
    dword_75F7FC -= dt * dword_4E794C;
    if (dword_75F7FC < 0.0f)
        dword_75F7FC = 0.0f;
    if (dword_75F7FC <= 0.0f && !sub_71DE0(menu) && dword_78AEB0 >= 0) {
        model = dword_4FB190[dword_78AEB0].model;
        if (model != -1 && (!dword_760048 || dword_760048->modelNum != model)) {
            sub_2BFBF0();
            blockLoadModel(0, 0, model);
            if (blockIsLoaded(0, 0)) {
                Vec3 pos = { 0.0f, 0.0f, 0.0f };
                Vec3 rot = { 0.0f, 0.0f, 0.0f };

                sub_2BFBF0();
                rot.x = dword_4FB190[dword_78AEB0].rot.x;
                rot.y = dword_4FB190[dword_78AEB0].rot.y;
                rot.z = dword_4FB190[dword_78AEB0].rot.z;
                dword_760048 = propCreate(model, &pos, &rot, 0, 0);
                dword_760048->flags |= 0x40000000;
                dword_760048->light = &dword_7B6930;
                dword_75FB50 = dword_4FB190[dword_78AEB0].scale;
                dword_75FB4C = 0.0f;
            }
        }
    }
    if (dword_760048) {
        dt = 1.0f / dword_4E8CEC;
        dword_75FB4C += dt * dword_4E7948;
        if (dword_75FB4C > 1.0f)
            dword_75FB4C = 1.0f;
        if (dword_75FB4C > 0.001f)
            dword_760048->pos.z = 1.0f / (dword_75FB4C * dword_75FB50);
        dword_760048->heading += dword_4E7948 * 2.0f;
        dword_760048->unk0C4 += dword_4E7948 * 2.0f;
        if (dword_760048->heading > 360.0f) {
            dword_760048->unk0C4 -= 360.0f;
            dword_760048->heading -= 360.0f;
        }
    }
    if (model == -1)
        sub_2BFBF0();
}

int sub_2BFEC0(int index)
{
    if (frontVars.setup.rules == 19 && index >= 9 - sub_69640()->unk00C)
        return 1;
    return 0;
}

/* the set of the map maker, or one of the player's own */
static WeaponSet *sub_2BFEF0(int set)
{
    if (dword_79094C == 102 || (frontVars.kind == 9 && set == 17))
        return weaponSetGet();
    return &sub_69640()->weaponSets[set - 12];
}

/* current weapon set */
int sub_2BFF30(void)
{
    if (dword_79094C == 102)
        return sub_312AD0();
    if (dword_79094C != 100 || frontVars.kind == 9 || frontVars.kind == 12 || frontVars.kind == 13 || frontVars.kind == 11)
        return sub_69640()->itemSet;
    return sub_32A5B0(g_mapData, 0xC77668)->itemSet;
}

IdSet *sub_2BFF90(void)
{
    int set = sub_2BFF30();

    if (dword_79094C == 102 || (frontVars.kind == 9 && set == 15))
        return characterSetGet();
    return &sub_69640()->sets[set - 10];
}

WeaponSet *sub_2C0210(void)
{
    MapHeader *level = sub_32A5B0(g_mapData, 0xC77668);
    int set = level->weaponSet;
    int i;

    if (set >= 12) {
        memset(&dword_75FB58, 0, sizeof(dword_75FB58));
        dword_75FB58.count = level->weapons.count;
        for (i = 0; i < dword_75FB58.count; i++) {
            dword_75FB58.slot[i].weapon = level->weapons.slot[i].weapon;
            dword_75FB58.slot[i].ammo = level->weapons.slot[i].ammo;
        }
        return &dword_75FB58;
    }
    return &WEAPON_SETS[set];
}

/* fills the slots from the settings of the player */
void sub_2C00F0(BotSlot *slots)
{
    GameSettings *settings;
    int i;

    if (dword_79094C == 102) {
        sub_3141B0(slots);
        return;
    }
    settings = sub_69640();
    for (i = 0; i < 10; i++) {
        if (i < NUM_SLOTS()) {
            if (settings->weaponSet >= 12 && frontVars.kind != 9) {
                dword_75FD90[i].chr = settings->weaponSets[settings->weaponSet - 12].slot[i].weapon;
                dword_75FD90[i].unk18 = settings->bots[settings->weaponSet].variant[i];
            }
            if (!settings->unk010)
                dword_75FD90[i].unk08 = settings->bots[settings->weaponSet].strength[i];
            dword_75FD90[i].on = settings->bots[settings->weaponSet].on[i];
            dword_75FD90[i].team = settings->bots[settings->weaponSet].team[i];
        }
    }
}

/* does the map bring characters of its own? */
static __inline int mapHasChrs(void)
{
    return frontVars.kind == 9 || (frontVars.kind > 10 && frontVars.kind <= 13 && frontVars.setup.stage == 100);
}

/* a set of characters by its number: 0 none, 1 that of the level, from 12 on the player's own */
WeaponSet *sub_2C0290(int set)
{
    WeaponSet *result = 0;

    if (set) {
        if (set == 1) {
            if (mapHasChrs()) {
                result = sub_2C0210();
            } else {
                LevelSetup *level = sub_6A7B0(frontVars.setup.stage);

                if (!level)
                    level = sub_6A7B0(48);
                result = (WeaponSet *)&dword_53D2D0[level->chrSet];
            }
        } else if (set < 12) {
            result = &WEAPON_SETS[set];
        } else {
            result = sub_2BFEF0(set);
        }
    }
    return result;
}

/* takes the bots of a set; those that the kind of game leaves no room for go */
static void sub_2C0310(int set)
{
    WeaponSet *from = sub_2C0290(set);
    int i;

    if (set > 0) {
        for (i = 0; i < 10; i++) {
            if (from->slot[i].weapon > -1) {
                if (sub_2BE270(from->slot[i].weapon))
                    dword_75FD90[i].unk18 = from->slot[i].ammo;
                else
                    dword_75FD90[i].unk18 = -1;
                dword_75FD90[i].player = -1;
                dword_75FD90[i].chr = from->slot[i].weapon;
            } else {
                dword_75FD90[i].player = -1;
                dword_75FD90[i].chr = -1;
            }
        }
    } else {
        for (i = 0; i < 10; i++) {
            dword_75FD90[i].player = -1;
            dword_75FD90[i].chr = -1;
        }
    }
    if (dword_79094C != 102)
        for (i = sub_2BEA00(frontVars.unk2C) - dword_5236C4; i < 10; i++) {
            dword_75FD90[i].player = 0;
            dword_75FD90[i].chr = -1;
        }
    sub_2C00F0(dword_75FD90);
}

static __inline int numTeams(void)
{
    if (frontVars.setup.rules == 4)
        return 4;
    return 2;
}

static __inline float tableSin(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

/* a frame that glows once a second */
static void sub_2BE4D0(int x0, int x1, int y0, int y1)
{
    int light = (int)((tableSin((dword_7497A8 % 60) * (6.2831855f / 60.0f)) * 0.5f + 1.0f) * 110.0f);
    int colour = (((((light << 8) | (light & 0xFF)) << 8) | (light & 0xFF)) << 8) | 0x7F;

    sub_1B090(x0, y0, x1, y0, colour);
    sub_1B090(x0, y1, x1, y1, colour);
    sub_1B090(x0, y0, x0, y1, colour);
    sub_1B090(x1, y0, x1, y1, colour);
}

/* the set of bots follows the line of the menu; a slot without a bot has no lines to change it */
void sub_2C0490(Menu *menu)
{
    Menu *list;
    int i, k;

    if (menuPageIsFocused(menu)) {
        list = menuFindChild(menu, (int)off_52372C);
        sub_69640()->weaponSet = dword_79094C == 102 ? sub_3129D0() : menuFindItem(list, -2)->current;
        dword_78A068 = sub_69640()->weaponSet;
        if (dword_78A068 != dword_78AEAC) {
            sub_2C0310(CURRENT_SET());
            CURRENT_SET();
            for (i = 0; i < 10; i++)
                dword_75FD90[i].unk14 = sub_2BE600(dword_75FD90[i].chr, dword_75FD90[i].unk18);
        }
        dword_78AEAC = dword_78A068;
        for (i = 0; i < 10; i++) {
            for (k = 1; k < 4; k++) {
                MenuItem *item = menuFindItemNth(list, i, k);

                if (item) {
                    item->flags &= ~4;
                    if (dword_75FD90[i].chr < 0 || (frontVars.setup.rules == 19 && sub_D6C90(dword_75FD90[i].chr)))
                        item->flags |= 4;
                }
            }
        }
        sub_2BFFD0();
    }
}

/* is it the line of the cursor? then it gets the glowing frame */
#define FRAME_FOCUSED() \
    if (sub_74760(menu) && sub_71A60(menu) == item) \
        sub_2BE4D0((int)rect->x0, (int)(rect->x1 - 2.0f), (int)rect->y0, (int)rect->y1)

/* a picture inside a part of the screen */
static void sub_2C05D0(Rect *rect, float alpha)
{
    int left, top, right, bottom;

    sub_19FC0(&left, &top, &right, &bottom);
    sub_1A010((int)rect->x0, (int)rect->y0, (int)rect->x1, (int)rect->y1);
    sub_2BF260(rect, texGetId(320), ((unsigned int)(alpha * 100.0f) & 0xFF) | 0x64646400);
    sub_1A010(left, top, right, bottom);
}

/* a slot with the name of its character; those that the mode keeps for itself have a fixed one */
void sub_2C0660(Menu *menu, MenuItem *item, Rect *rect)
{
    int i = item->id;
    int x0 = (int)(rect->x0 + 17.0f);
    int x1 = (int)(rect->x1 - 2.0f);
    int y0 = (int)(rect->y0 + 2.0f);
    int y1 = (int)(rect->y1 - 2.0f);
    unsigned int back = 0x23374B00;
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x6E6E6E00;
    unsigned int shadow = ((unsigned int)(menu->alpha * 64.0f) & 0xFF) | 0x2000;
    int fixed = 0;
    int offset;
    char *text;

    if (dword_79094C != 102)
        fixed = frontVars.setup.rules == 19 && i >= 9 - sub_69640()->unk00C;
    textSetFont(menu->style->unk4C);
    offset = (int)((rect->y1 - rect->y0 - flt_7E7264) * 0.5f);
    sub_19D70(1);
    if (dword_79094C != 102) {
        if (!sub_69640()->weaponSet || i >= NUM_SLOTS())
            back = 0x1E1E1E00;
        else if (fixed)
            back = 0x7F642D00;
        else if (frontVars.setup.rules == 19 && sub_D6C90(dword_75FD90[i].chr))
            back = 0x1E1E1E00;
        else if (dword_75FD90[i].chr >= 0 && sub_2BE9B0())
            back = dword_4D1E38[dword_75FD90[i].team % numTeams()].colour;
    }
    sub_81D40(x0, y0, x1, y1, back, 5, (unsigned char)(menu->alpha * 90.0f));
    if ((dword_75FD90[i].chr >= 0 && i < NUM_SLOTS()) || fixed) {
        if (fixed)
            text = sub_3D7B0(dword_53A3C8[93].name);
        else
            text = sub_3D7B0(sub_2BE300(dword_75FD90[i].unk14));
        if (dword_79094C != 102)
            text = textToUpper(text);
        sub_40A40(text, x1 - (rect->x0 + 12.0f), 0, 1);
        sub_41E30(rect->x0 + 10.0f, offset + rect->y0, text, colour, shadow);
        if (fixed) {
            Rect sign;

            sign.x0 = (menu->unkB0 + menu->unkA8 - rect->x1) * 0.5f + rect->x1 - dword_7BA038 * 2.5f;
            sign.y0 = rect->y0;
            sign.x1 = dword_7BA038 * 5.0f + sign.x0;
            sign.y1 = rect->y1;
            sub_2C05D0(&sign, menu->alpha);
        }
        textSetScale(1.0f, 1.0f, 1.0f);
    }
    if (sub_71A60(menu) == item)
        sub_2BE4D0((int)rect->x0, (int)(rect->x1 - 2.0f), (int)rect->y0, (int)rect->y1);
}

/* the colour or the sign of the team of a slot */
void sub_2C0A70(Menu *menu, MenuItem *item, Rect *rect)
{
    int i = item->id;

    sub_19D70(1);
    if (dword_75FD90[i].chr >= 0 && i < NUM_SLOTS()) {
        int x0 = (int)(rect->x0 + 4.0f);
        int x1 = (int)(rect->x1 - 4.0f);
        int y0 = (int)(rect->y0 + 2.0f);
        int y1 = (int)(rect->y1 - 2.0f);
        int team = dword_75FD90[i].team % numTeams();

        if (dword_4D1E38[team].unk08 == -1) {
            sub_81E40(x0, y0, x1, y1, dword_4D1E38[team].colour, (unsigned char)(menu->alpha * 127.0f), (unsigned char)(menu->alpha * 64.0f));
        } else {
            int texture = texGetId(dword_4D1E38[team].unk08);
            unsigned int colour = colourScaleAlpha(dword_4D1E38[team].colour, menu->alpha);

            sub_1ED50(texture);
            sub_1F090(x0, y0, x1, y1, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, colour);
        }
        FRAME_FOCUSED();
    }
}

void sub_2C0C50(Menu *menu)
{
    MenuItem *item = menu->list;

    if (dword_75FD90[item->id].chr >= 0 && dword_75FD90[item->id].player == -1)
        dword_75FD90[item->id].team = (dword_75FD90[item->id].team + 1) % numTeams();
}

/* y, one line further down when dword_74CF64 is set */
#define DOWN(y) ((dword_74CF64 != 0) + (y))
#define PIP(x, y) iconDraw(rect->x0 + (x), DOWN(y) + rect->y0, 17, colour)

/* how strong a bot is, 0 to 4, as the eyes of a die: one to five */
static void sub_2C0CA0(Menu *menu, int strength, Rect *rect)
{
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x60606000;

    switch (strength) {
    case 0:
        PIP(7.0f, 5);
        break;
    case 1:
        PIP(3.0f, 5);
        PIP(13.0f, 5);
        break;
    case 2:
        PIP(2.0f, 1);
        PIP(7.0f, 6);
        PIP(14.0f, 10);
        break;
    case 3:
        PIP(2.0f, 1);
        PIP(2.0f, 10);
        PIP(13.0f, 1);
        PIP(13.0f, 10);
        break;
    case 4:
        PIP(2.0f, 1);
        PIP(2.0f, 11);
        PIP(13.0f, 1);
        PIP(13.0f, 11);
        PIP(7.0f, 6);
        break;
    }
}

/* the strength of the bot of a slot */
void sub_2C1040(Menu *menu, MenuItem *item, Rect *rect)
{
    int i = item->id;

    sub_19D70(1);
    if (dword_75FD90[i].chr >= 0 && dword_75FD90[item->id].player == -1 && sub_2BEA50(dword_75FD90[i].chr)) {
        int strength;

        if (sub_69640()->unk010 && frontVars.setup.mode != 5)
            strength = (15 - dword_53A3C8[dword_75FD90[i].chr].unk14) / 3;
        else
            strength = dword_75FD90[i].unk08;
        sub_2C0CA0(menu, strength, rect);
        FRAME_FOCUSED();
    }
}

void sub_2C1130(Menu *menu)
{
    if (dword_75FD90[menu->item].chr >= 0)
        dword_75FD90[menu->item].unk08 = (dword_75FD90[menu->item].unk08 + 1) % 5;
}

/* a box: does the bot of the slot take part? */
void sub_2C1170(Menu *menu, MenuItem *item, Rect *rect)
{
    int i = item->id;

    sub_19D70(1);
    if (dword_75FD90[i].chr >= 0 && dword_75FD90[i].player == -1 && sub_2BEA50(dword_75FD90[i].chr)) {
        int number = dword_75FD90[i].on ? 346 : 347;
        int texture = texGetId(number);
        int inset = dword_75FD90[i].on ? 0 : 2;
        int x0 = (int)(((float)inset + rect->x0) + 2.0f);
        int x1 = (int)((rect->x1 - 2.0f) - (float)inset);
        int y0 = (int)(((float)DOWN(3) + (float)inset) + rect->y0);
        int y1 = (int)((rect->y1 - (float)DOWN(3)) - (float)inset);

        sub_1ED50(texture);
        sub_1F090(x0, y0, x1, y1, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4,
                  dword_75FD90[i].on ? ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00
                                     : ((unsigned int)(menu->alpha * 100.0f) & 0xFF) | 0x5A5A5A00);
        FRAME_FOCUSED();
    }
}

void sub_2C1330(Menu *menu)
{
    MenuItem *item = menu->list;

    if (dword_75FD90[item->id].chr >= 0 && dword_75FD90[item->id].player == -1)
        dword_75FD90[item->id].on ^= 1;
}

int sub_2C1370(void)
{
    int i, count = 0;

    for (i = 0; i < 10; i++)
        if (dword_75FD90[i].on && dword_75FD90[i].chr >= 0)
            count++;
    return count;
}

void sub_2C1450(Menu *menu)
{
    if (menuPageIsFocused(menu)) {
        if (dword_79094C == 102)
            dword_7844A8->flags &= ~0x100;
        sub_7A7A0(menu->parent);
    }
}

static __inline int slotAllowed(int i)
{
    if (frontVars.setup.rules == 19 && i >= 9 - sub_69640()->unk00C)
        return 0;
    return 1;
}

/* sets from 12 on are the map's or the profile's own */
static __forceinline int isOwnSet(int set)
{
    if (frontVars.kind == 9 && set == 17)
        return 0;
    return set >= 12;
}

/* may the bots carry the weapons of the map or the profile? */
static __forceinline int ownWeapons(void)
{
    return isOwnSet(CURRENT_SET());
}

/* a slot was chosen: the screen with the characters */
/* playSound of sound.h; the plain inline function stays a call in a file of this size */
static __forceinline void playMenuSound(int sound)
{
    SoundRequest request;

    sub_45390(&request);
    request.id = sound;
    sub_45820(&request);
}

void sub_2C1490(Menu *menu)
{
    int i = menu->column - 2;

    if (i >= 0 && i < (dword_79094C == 102 ? 10 : sub_2BEA00(frontVars.unk2C) - dword_5236C4) && ownWeapons() && !sub_2BFEC0(i)) {
        sub_77400(menu->parent, off_52374C);
        if (dword_7BA16C)
            playMenuSound(dword_7BA178->back);
    } else {
        if (dword_7BA16C)
            playMenuSound(dword_7BA178->error);
    }
}

/* the state of button 0: 1 at place 2 of the line where sub_2BE9B0 says so, else at place 1 (name guessed) */
static __forceinline void setFirstButton(Menu *menu)
{
    if (sub_2BE9B0()) {
        if (menu->unk188 == 2) {
            sub_74910(menu, 0, 1);
            return;
        }
    } else {
        if (menu->unk188 == 1) {
            sub_74910(menu, 0, 1);
            return;
        }
    }
    sub_74910(menu, 0, 0);
}

/* what the buttons do on the list of the bots or weapons: a line can be emptied, and the picture beside it follows the cursor */
void sub_2C1570(Menu *menu)
{
    int slot = menu->column - 2;
    int own = isOwnSet(dword_79094C == 102 ? sub_3129D0() : menuFindItem(menu, -2)->current);
    int item, chr, variant;

    if (menu->flags & 0x200000) {
        sub_74910(menu, 3, 2);
        sub_74910(menu, 0, 2);
    } else if (menu->item == -2) {
        sub_74910(menu, 0, 1);
        sub_74910(menu, 3, 1);
    } else if (own) {
        if (sub_2BFEC0(menu->item)) {
            sub_74910(menu, 0, 1);
            sub_74910(menu, 3, 1);
        } else {
            sub_74910(menu, 0, 0);
            if (dword_75FD90[menu->item].chr >= 0)
                sub_74910(menu, 3, 0);
            else
                sub_74910(menu, 3, 1);
        }
    } else if (dword_79094C == 101 && menu->unk188 > 0) {
        sub_74910(menu, 3, 1);
        setFirstButton(menu);
    } else {
        sub_74910(menu, 0, 1);
        sub_74910(menu, 3, 1);
    }
    if (menu->column > 0 && (menu->unk188 > 0 || (own && (menu->unk188 != 0 || slot < NUM_SLOTS()))) && own && (menu->buttons & 0x800000)) {
        if (dword_75FD90[slot].chr >= 0) {
            dword_75FD90[slot].chr = -1;
            dword_75FD90[slot].unk14 = -1;
            if (dword_7BA16C)
                playMenuSound(dword_7BA178->back);
        } else {
            if (dword_7BA16C)
                playMenuSound(dword_7BA178->error);
        }
    }
    if (dword_79094C == 102 && sub_74760(menu))
        menu->flags2 |= 0x20;
    item = menu->item;
    if (item == -2) {
        variant = dword_75FD90[0].unk18;
        chr = dword_75FD90[0].chr;
    } else if (frontVars.setup.rules == 19 && item >= 9 - sub_69640()->unk00C) {
        dword_78AEA8 = sub_2BE600(93, -1);
        return;
    } else if (slot > -1) {
        variant = dword_75FD90[slot].unk18;
        chr = dword_75FD90[slot].chr;
    } else {
        return;
    }
    if (sub_2BE600(chr, variant) > -1)
        dword_78AEA8 = sub_2BE600(chr, variant);
}

/* the weapon sets as the options of a line */
void sub_2C1830(Menu *menu)
{
    int i, set;

    if (dword_79094C == 102) {
        sub_3129E0(menu);
        return;
    }
    set = sub_69640()->weaponSet;
    if (frontVars.kind != 9 && (set == 17 || set == 11))
        sub_69640()->weaponSet = 1;
    sub_7D480(0x32400, 0.0f);
    sub_71630()->optionTextX = 6.9f;
    for (i = 0; i < 18; i++) {
        menuAddOption(dword_75FC08[i]);
        if (!sub_1CD2A0(i) || (frontVars.kind != 9 && (i == 17 || i == 11)))
            sub_71CD0((void *)sub_71640(), 1);
    }
    sub_71630()->flags |= 0x4000000;
    sub_71CF0(sub_71630(), debugNull);
    sub_75430(sub_71630(), sub_69640()->weaponSet);
}

void sub_2C1920(Menu *menu)
{
    menu->parent->flags &= ~0x200000;
    sub_78D80(menu);
}

void sub_2C1940(Menu *menu)
{
    int style = menuStyleSetState(5);
    Menu *m = sub_78E50(menu, 0, 2);

    sub_70E40(m);
    sub_75B70(0, 0, 60.0f, 0, sub_2C1920);
    sub_79D60(sub_3D7B0(39), -1, 0x30C04, 0, 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    m->userData = menu->item;
    sub_77680();
    sub_771D0(m);
    sub_773B0(menu, m);
    menuStyleSetState(style);
    sub_73C80();
    menu->flags |= 0x200000;
}

/* a character was chosen for the slot */
void sub_2C1C90(Menu *menu)
{
    if (!(menu->list->flags & 1)) {
        Menu *slots = menuFindChild(menu->parent, (int)off_52372C);
        int chr = unk_521A18[menu->item].id;
        int i = slots->column - 2;

        if (dword_75FD90[i].unk14 != menu->item) {
            if (dword_75FD90[i].chr < 0) {
                int k;

                for (k = i - 1; k >= 0; k--)
                    if (dword_75FD90[k].chr >= 0)
                        break;
                if (k >= 0)
                    dword_75FD90[i].unk08 = dword_75FD90[k].unk08;
                else
                    dword_75FD90[i].unk08 = 2;
            }
            dword_75FD90[i].chr = chr;
            dword_75FD90[i].unk14 = menu->item;
            dword_75FD90[i].unk18 = unk_521A18[menu->item].group;
            dword_75FD90[i].on = 1;
            if (dword_7BA16C)
                playSound(dword_7BA178->back);
        }
        if (slots->item < 9 && slotAllowed(slots->item + 1)) {
            slots->item++;
            sub_74460(slots, slots->item, 0);
        }
        sub_77400(menu->parent, off_52372C);
    }
}

/* the characters for a slot */
void sub_2C1EA0(Menu *menu)
{
    int flags = (dword_79094C == 102 ? 0 : 0x2000) | 0x20900;
    int i;

    sub_75B70(0, 0, 40.0f, 0, 0);
    sub_79D60(sub_3D7B0(3724), -1, 0x30004, 6.6f, 0, 0);
    sub_79710(0);
    sub_71B10(1, 1.8f, 1, 1);
    sub_780E0(64.0f, 0);
    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++) {
        int chr = unk_521A18[i].id;

        if (sub_1CD980(chr, unk_521A18[i].group)) {
            sub_79D60(sub_3D7B0(sub_2BE300(i)), i, flags, 0.0f, sub_2C1C90, 0);
            sub_71C70(sub_71630(), !sub_2BEA50(chr));
        }
    }
    sub_781A0();
    sub_77360(dword_7BB1E8, 53.0f, 9.2f);
    sub_74A00(0, sub_3D7B0(945), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
}

/* the slots for the bots: character, team, strength and whether each takes part */
void sub_2C19F0(Menu *menu)
{
    int i;

    sub_75B70(0x10, 0, 45.0f, 0, sub_2C1450);
    sub_71BE0(1, 5.0f, 5.0f);
    sub_79D60(sub_3D7B0(3723), -1, 0x4032404, 0.0f, 0, 0);
    sub_79D60("", -2, 0x8030C00, 0.0f, 0, 0);
    sub_2C1830(menu);
    sub_79710(0);
    for (i = 0; i < 10; i++) {
        sub_78320(0, 1, 4);
        if (dword_79094C == 102) {
            sub_792B0(0, i, 0, 40.0f, 4.0f, sub_2C1490, sub_2C0660);
        } else {
            sub_792B0(0, i, 0, sub_2BE9B0() ? 26.0f : 30.0f, 4.0f, sub_2C1490, sub_2C0660);
            if (sub_2BE9B0())
                sub_792B0(0, i, 0, 5.0f, 4.0f, sub_2C0C50, sub_2C0A70);
            if (frontVars.setup.rules != 19 || i < 9 - sub_69640()->unk00C) {
                sub_792B0(0, i, 0, 5.0f, 4.0f, sub_69640()->unk010 && frontVars.setup.mode != 5 ? sub_2C1940 : sub_2C1130, sub_2C1040);
                sub_792B0(0, i, 0, 5.0f, 4.0f, sub_2C1330, sub_2C1170);
            }
        }
        sub_78380();
    }
    sub_77140(dword_7BB1E8);
    sub_77360(dword_7BB1E8, 5.0f, 9.2f);
    sub_74A00(0, sub_3D7B0(3720), 1, 0);
    sub_74A00(3, sub_3D7B0(946), 1, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
}

void sub_2C1E10(Menu *menu)
{
    if (sub_74760(menu)) {
        dword_78AEA8 = menu->item;
        menu->flags &= ~0x100;
    } else {
        menu->flags |= 0x100;
    }
    if (padGetButtons(0) & 0x120) {
        if (dword_7BA16C)
            playSound(dword_7BA178->select);
        sub_77400(menu->parent, off_52372C);
    }
}


/* the four values of a character, 0 to 8: one for its size, the opposite of that, and two from its flags */
static __forceinline void chrValues(int chr, int *value)
{
    float size = flt_53C4F8[chr].unk00;

    if (size == 9.0f)
        value[0] = 8;
    else if (size == 8.5f)
        value[0] = 6;
    else if (size == 8.0f)
        value[0] = 5;
    else if (size == 7.5f)
        value[0] = 4;
    else
        value[0] = 2;
    size = flt_53C4F8[chr].unk00;
    if (size == 9.0f)
        value[1] = 2;
    else if (size == 8.5f)
        value[1] = 4;
    else if (size == 8.0f)
        value[1] = 5;
    else if (size == 7.5f)
        value[1] = 6;
    else
        value[1] = 8;
    if (flt_53C4F8[chr].flags & 0x10)
        value[2] = 8;
    else if (flt_53C4F8[chr].flags & 0x20)
        value[2] = 2;
    else
        value[2] = 5;
    if (flt_53C4F8[chr].flags & 2)
        value[3] = 8;
    else if (flt_53C4F8[chr].flags & 4)
        value[3] = 6;
    else if (flt_53C4F8[chr].flags & 8)
        value[3] = 2;
    else
        value[3] = 5;
}

/* the four bars of a character beside its picture, to the right (side 1) or to the left of the middle */
static void sub_2C2000(int chr, float x0, float y0, float x1, float y1, float alpha, int side)
{
    unsigned int colour = ((unsigned int)(CLAMP01(alpha) * 127.0f) & 0xFF) | 0x7F7F7F00;
    unsigned int shadow = (unsigned int)(CLAMP01(alpha) * 127.0f) & 0xFF;
    unsigned int front = ((unsigned int)(CLAMP01(alpha) * 127.0f) << 24) | 0x7F7F7F;
    unsigned int back = ((unsigned int)(CLAMP01(alpha) * 32.0f) << 24) | 0x7F7F7F;
    int texture = texGetId(345);
    int u1 = g_texTable->info[texture].width << 4;
    int v1 = g_texTable->info[texture].height << 4;
    int blend = sub_19650(0);
    int filter = sub_19D70(1);
    int font = textSetFont(19);
    float middle = (x1 - x0) * 0.5f + x0;
    float height = y1 - y0;
    float step = height * 0.25f;
    float bar = height * 0.2f;
    float y = step * 0.5f + y0;
    float half = (x1 - x0) * 0.5f;
    float ratio = height / half;
    float scale = 1.0f;
    float textX;
    char *names[4];
    int value[4];
    int i;

    if (!(step / flt_7E7264 > 1.0f))
        scale = step / flt_7E7264;
    if (side)
        textX = (x1 - x0) * 0.0125f + middle;
    else
        textX = middle - (x1 - x0) * 0.0125f;
    if (ratio < 2.0f) {
        half = (ratio * 0.5f) * half;
        if (side) {
            middle = half + x0;
            textX = (x1 - x0) * 0.0125f + middle;
        } else {
            middle = x1 - half;
            textX = middle - (x1 - x0) * 0.0125f;
        }
    }
    textSetScale(scale, scale, 1.0f);
    names[0] = sub_3D7B0(1076);
    names[1] = sub_3D7B0(1075);
    names[2] = sub_3D7B0(1077);
    names[3] = sub_3D7B0(1078);
    chrValues(chr, value);
    for (i = 0; i < 4; i++) {
        float part = value[i] * 0.125f;
        int u = (int)(u1 * part);
        float end, full, x, top, bottom;

        if (side) {
            end = middle - part * half;
            full = middle - half;
            x = textX;
        } else {
            end = part * half + middle;
            full = middle + half;
            x = textX - textWidth(names[i]);
        }
        sub_1ED50(texture);
        bottom = bar * 0.5f + y;
        top = y - bar * 0.5f;
        sub_1BA70(middle, top, full, bottom, 0, 0, u1, v1, back, back, back, back);
        sub_1BA70(middle, top, end, bottom, 0, 0, u, v1, front, front, front, front);
        sub_41E30(x, y - textHeight(names[i]) * 0.5f, names[i], colour, shadow);
        y += step;
    }
    sub_19650(blend);
    sub_19D70(filter);
    textSetScale(1.0f, 1.0f, 1.0f);
    textSetFont(font);
}

/* the four bars of a character with their names in front, in the list of the characters */
void sub_2C2640(int chr, int x0, int x1, int y, int height, unsigned int alpha, int large)
{
    int texture = texGetId(345);
    int step = large ? 20 : 12;
    int barHeight = large ? 12 : 8;
    int left = (int)(((float)x1 - 68.0f) + 8.0f);
    float width = ((float)x1 - 68.0f) - x0;
    int v1 = g_texTable->info[texture].height << 4;
    int u1 = g_texTable->info[texture].width << 4;
    char *names[4];
    int value[4];
    int i;

    y = (int)((height - step * 3 - barHeight) * 0.5f + y);
    textSetFont(large ? 18 : 15);
    names[0] = sub_3D7B0(1076);
    names[1] = sub_3D7B0(1075);
    names[2] = sub_3D7B0(1077);
    names[3] = sub_3D7B0(1078);
    chrValues(chr, value);
    for (i = 0; i < 4; i++) {
        float part = value[i] * 0.125f;
        int bottom = y + barHeight;
        int x;

        sub_1ED50(texture);
        sub_1F090(left, (int)(bottom - flt_7E7264), (int)(part * 56.0f + left), bottom, 0, 0, (int)(u1 * part), v1, (alpha & 0xFF) | 0x7F7F7F00);
        sub_40A40(names[i], width, 0, 1);
        x = (int)(((float)x1 - 68.0f) - textWidth(names[i]));
        sub_41DC0((float)x, y - dword_7BA188 * 0.3f, names[i], (alpha & 0xFF) | 0x64646400);
        textSetScale(1.0f, 1.0f, 1.0f);
        y += step;
    }
}

/* the picture of a character at the left of its line, with the strength of the bot; returns its right edge */
static float sub_2C29C0(Menu *menu, int index, Rect *rect)
{
    float x0 = dword_7BA038 * 1.5f + rect->x0;
    float y0 = rect->y0 + dword_7BA188;
    float y1 = rect->y1 - dword_7BA188;
    float x1 = (y1 - y0) * 0.71428573f + x0;
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) << 24) | 0x7F7F7F;
    int texture = texGetId(unk_521A18[index].value);
    int width = g_texTable->info[texture].width;
    int height = g_texTable->info[texture].height;

    sub_19D70(1);
    sub_1ED50(texture);
    sub_1BA70(x0, y0, x1, y1, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    if (sub_69640()->unk010 && frontVars.setup.mode != 5) {
        Rect sign;

        sign.x0 = x1 - 15.0f;
        sign.y0 = y0;
        sign.x1 = x1 + 5.0f;
        sign.y1 = y0 + 20.0f;
        sub_2C0CA0(menu, (15 - dword_53A3C8[unk_521A18[index].id].unk14) / 3, &sign);
    }
    return x1;
}

/* a line of the list of the characters */
void sub_2C2B40(Menu *menu, MenuItem *item, Rect *rect)
{
    float x = sub_2C29C0(menu, dword_78AEA8, rect);

    sub_2C2640(unk_521A18[dword_78AEA8].id, (int)x, (int)(rect->x1 - dword_7BA038), (int)rect->y0, (int)(rect->y1 - rect->y0),
               (unsigned int)(menu->alpha * 127.0f), 1);
}

#define BOT_ALLOWED(i) (frontVars.setup.rules != 19 || ((i) < 9 - sub_69640()->unk00C && sub_2BEA50(dword_75FD90[i].chr)))

void sub_2C2BC0(Menu *menu)
{
    dword_78AEA8 = 0;
    sub_75B70(16, 0, 45.0f, 0, 0);
    sub_793E0(0, 18.0f, sub_2C2B40);
    sub_772E0(dword_7BB1E8, 5.0f);
    sub_77320(dword_7BB1E8, 62.7f);
    sub_75E70();
}

void sub_2C2C20(Menu *menu)
{
    sub_75B70(0x40000000, sub_3D7B0(877), 0.0f, 0, 0);
    sub_78E50(menu, off_52374C, 2);
    if (dword_79094C != 102)
        sub_78E50(menu, off_52373C, 2);
    sub_78E50(menu, off_52372C, 2);
    sub_77400(menu, off_52372C);
    dword_78A068 = 0;
    dword_78AEAC = 0;
}

/* the bots that take part, of one team (from 1) or of all (0) */
static int sub_2C2CA0(int team)
{
    int count = 0;
    int i;

    for (i = 0; i < 10; i++) {
        BotSlot *bot = &dword_75FD90[i];

        if ((frontVars.setup.rules != 19 || (i < 9 - sub_69640()->unk00C && (frontVars.setup.rules != 19 || !sub_D6C90(bot->chr)))) && bot->on && bot->chr >= 0) {
            int teams = numTeams();

            if (!team || bot->team % teams + 1 == team)
                count++;
        }
    }
    return count;
}

/* the figures of the players of a team from left to right; y below 0: only counts them */
static void sub_2C2D30(int team, int *x, int y, int coloured, float alpha)
{
    int i;

    for (i = dword_5236C4 - 1; i >= 0; i--) {
        if ((!sub_2BE9B0() || dword_78A0E0[i] + 1 == team) && dword_75FCF4[i] >= 4) {
            int next;

            if (y >= 0) {
                unsigned int colour = sub_2BE9B0() && coloured ? dword_4D1E38[team - 1].colour : 0x7F7F7F7F;
                int icon = (sub_350D70(S32(sub_69620(i), 0x60), 1) != 0) + 22;

                iconDraw(dword_4C0460 * 15.0f + *x, (float)(y + 1), icon, (unsigned int)(alpha * 64.0f) & 0xFF);
                iconDraw(dword_4C0460 * 12.0f + *x, (float)y, icon, (colour & 0xFFFFFF00) | (unsigned int)((colour & 0xFF) * alpha));
                next = (int)((g_language != 1 ? 12 : 10) * dword_4C0460 + *x);
            } else {
                next = *x + 1;
            }
            *x = next;
        }
    }
}

/* those of the bots from right to left */
static void sub_2C2F00(int *x, int team, int y, int coloured, float alpha)
{
    int i;

    for (i = 9; i >= 0; i--) {
        BotSlot *bot = &dword_75FD90[i];
        int own = bot->team % numTeams();

        if ((!sub_2BE9B0() || own + 1 == team) && (frontVars.setup.rules != 19 || (i < 9 - sub_69640()->unk00C && (frontVars.setup.rules != 19 || !sub_D6C90(bot->chr)))) && bot->on && bot->chr >= 0) {
            if (y >= 0) {
                unsigned int colour = sub_2BE9B0() && coloured ? dword_4D1E38[team - 1].colour : 0x7F7F7F7F;
                int icon = (sub_350D70(bot->chr, 1) != 0) + 22;

                iconDraw((dword_4C0460 * -13.0f) + *x, (float)(y + 1), icon, (unsigned int)(alpha * 64.0f) & 0xFF);
                iconDraw(*x - dword_4C0460 * 12.0f, (float)y, icon, (colour & 0xFFFFFF00) | (unsigned int)((colour & 0xFF) * alpha));
                *x = (int)(*x - (g_language != 1 ? 12 : 10) * dword_4C0460);
            } else {
                (*x)++;
            }
        }
    }
}

/* all bots, and a text whether there are any */
static void sub_2C3120(int x, int y, float alpha)
{
    sub_19D70(1);
    if (sub_2C2CA0(0)) {
        if (!sub_2BE9B0()) {
            sub_2C2F00(&x, 0, y, 0, alpha);
        } else {
            int teams = numTeams();
            int i;

            for (i = teams - 1; i >= 0; i--)
                sub_2C2F00(&x, i + 1, y, 1, alpha);
        }
    }
    if (g_language != 1) {
        char *text = sub_2C2CA0(0) ? sub_3D7B0(1142) : sub_3D7B0(1143);

        textSetFont(21);
        sub_41E30(x - textWidth(text) - 32.0f, (float)(y - 2), text, ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x64646400, ((unsigned int)(alpha * 30.0f) & 0xFF) | 0x0A0A1E00);
    }
}

/* the players at the left, the bots at the right */
void sub_2C3240(int left, int right, int y, float alpha)
{
    int players = left;
    int bots = right;

    sub_19D70(1);
    if (!sub_2BE9B0()) {
        sub_2C2F00(&bots, 0, y, 0, alpha);
        sub_2C2D30(0, &players, y, 0, alpha);
    } else {
        int teams = numTeams();
        int i;

        for (i = teams - 1; i >= 0; i--) {
            sub_2C2F00(&bots, i + 1, y, 1, alpha);
            sub_2C2D30(i + 1, &players, y, 1, alpha);
        }
    }
}

/* music choices: working copy from the saved settings */
void sub_2C3300(void)
{
    dword_7613D0 = sub_69640()->music[0];
    dword_7613D4 = 0;
    dword_5236B4 = sub_69640()->music[1];
    dword_5236B8 = sub_69640()->music[2];
    dword_5236BC = sub_69640()->music[3];
    dword_5236C0 = sub_69640()->music[4];
    dword_7613D8 = sub_69640()->music[6];
    dword_7613DC = sub_69640()->music[7];
    sub_45C60();
}

int sub_2C3390(void)
{
    if (sub_69640()->music[3] != dword_5236BC || sub_69640()->music[1] != dword_5236B4
            || sub_69640()->music[2] != dword_5236B8 || sub_69640()->music[6] != dword_7613D8
            || sub_69640()->music[4] != dword_5236C0 || sub_69640()->music[7] != dword_7613DC)
        return 1;
    return 0;
}

/* the picture in front of a line of the sound settings: of the music, the effects or the balance? */
void sub_2C3410(Menu *menu, MenuItem *item, Rect *rect)
{
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) << 24) | 0x7F7F7F;
    int picture;
    float x, y, y1;
    int texture;

    sub_19D70(1);
    if (item->id == 0)
        picture = 344;
    else if (item->id == 2)
        picture = 336;
    else if (item->id == 4)
        picture = 337;
    else
        return;
    x = rect->x0 + 5.0f;
    y = rect->y0 + 5.0f;
    y1 = rect->y0 + 20.0f;
    texture = texGetId(picture);
    sub_1ED50(texture);
    sub_1BA70(x, y, x + 16.0f, y1, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4,
              colour, colour, colour, colour);
}

/* the bar of a volume */
void sub_2C3500(Menu *menu, MenuItem *item, Rect *rect)
{
    float value = (item->id == 1 ? dword_5236BC : dword_5236C0) * 0.0625f;
    float alpha;
    unsigned int frame, colour0, colour1;

    if (item->flags & 1)
        alpha = 0.31f;
    else if (menu->item == item->id)
        alpha = sub_2E6430(1.0f);
    else
        alpha = 1.0f;
    alpha *= menu->alpha;
    frame = colourScaleAlpha(0x11193C7F, alpha);
    colour0 = colourScaleAlpha(0x11193C7F, alpha);
    colour1 = colourScaleAlpha(0x69737F7F, alpha);
    sub_814B0(value, (int)(rect->x0 + 45.0f), (int)((rect->y1 - rect->y0) * 0.5f + rect->y0), (int)(rect->x1 - rect->x0 - 65.0f), 20,
              frame, colour0, colour1, 0);
    sub_2C3410(menu, item, rect);
}

/* a lower one, for wide screens? */
void sub_2C3610(Menu *menu, MenuItem *item, Rect *rect)
{
    float value = (item->id == 1 ? dword_5236BC : dword_5236C0) * 0.0625f;
    float alpha;
    unsigned int frame, colour0, colour1;

    if (item->flags & 1)
        alpha = 0.31f;
    else if (menu->item == item->id)
        alpha = sub_2E6430(1.0f);
    else
        alpha = 1.0f;
    alpha *= menu->alpha;
    frame = colourScaleAlpha(0x11193C7F, alpha);
    colour0 = colourScaleAlpha(0x11193C7F, alpha);
    colour1 = colourScaleAlpha(0x69737F7F, alpha);
    sub_814B0(value, (int)(rect->x0 + 45.0f), (int)((rect->y1 - rect->y0) * 0.65f + rect->y0), (int)(rect->x1 - rect->x0 - 65.0f), 10,
              frame, colour0, colour1, 0);
    sub_2C3410(menu, item, rect);
}

/* one step of the sound settings: what is changed is heard at once */
void sub_2C3720(Menu *menu)
{
    int changed = 0;
    int on;
    MenuItem *item;

    if (!menuPageIsFocused(menu))
        return;
    on = menuFindItem(menu, 0)->current;
    if (dword_5236B4 != on)
        changed = 1;
    dword_5236B4 = on;
    if (changed)
        sub_45C60();
    dword_5236B8 = menuFindItem(menu, 2)->current;
    item = menuFindItem(menu, 1);
    item->flags &= ~1;
    if (!dword_5236B4)
        item->flags |= 1;
    item = menuFindItem(menu, 3);
    item->flags &= ~1;
    if (!dword_5236B8)
        item->flags |= 1;
    item = sub_71A60(menu);
    if (item) {
        if (item->id == 4) {
            int old = dword_7613D8;

            if (menu->buttons & 0x40000)
                dword_7613D8 = MAX(dword_7613D8 - 1, -64);
            else if (menu->buttons & 0x80000)
                dword_7613D8 = MIN(dword_7613D8 + 1, 64);
            if (old != dword_7613D8 && dword_7BA16C) {
                int sound = dword_7BA178->unk08;
                SoundRequest request;

                sub_45390(&request);
                request.id = sound;
                sub_45820(&request);
            }
        } else if (item->id == 1 && !(item->flags & 1)) {
            int old = dword_5236BC;

            if (menu->buttons & 0x40000)
                dword_5236BC = MAX(dword_5236BC - 1, 0);
            else if (menu->buttons & 0x80000)
                dword_5236BC = MIN(dword_5236BC + 1, 16);
            if (old != dword_5236BC) {
                sub_45C60();
                if (dword_7BA16C)
                    sub_21780(dword_7BA178->unk08);
            }
        } else if (item->id == 3 && !(item->flags & 1)) {
            int old = dword_5236C0;

            if (menu->buttons & 0x40000)
                dword_5236C0 = MAX(dword_5236C0 - 1, 0);
            else if (menu->buttons & 0x80000)
                dword_5236C0 = MIN(dword_5236C0 + 1, 16);
            if (old != dword_5236C0) {
                if (dword_7BA16C)
                    sub_21780(dword_7BA178->unk08);
            }
        } else if (item->id == 5) {
            dword_7613DC = item->current;
        }
    }
    if (menu->item == 6 || menu->item == 7)
        sub_74910(menu, 0, 0);
    else
        sub_74910(menu, 0, 1);
    menuFindItem(menu, 0)->current = dword_5236B4;
    menuFindItem(menu, 2)->current = dword_5236B8;
    menuFindItem(menu, 5)->current = dword_7613DC;
}

/* keeps them and closes both screens */
void sub_2C39B0(Menu *menu)
{
    sub_69640()->music[3] = dword_5236BC;
    sub_69640()->music[1] = dword_5236B4;
    sub_69640()->music[2] = dword_5236B8;
    sub_69640()->music[6] = dword_7613D8;
    sub_69640()->music[4] = dword_5236C0;
    sub_69640()->music[7] = dword_7613DC;
    frontVars.changed |= 0x10000;
    if (dword_79094C <= 100) {
        if (dword_7BA16C)
            playSound(dword_7BA178->back);
        sub_79C00(sub_2E46A0(menu->player));
        sub_79C00(sub_2E46A0(menu->player));
        dword_7894FC = 0;
    } else {
        sub_79C00(dword_7613E4);
        sub_79C00(dword_7613E4);
    }
}

void sub_2C3AC0(Menu *menu)
{
    sub_69640()->music[3] = dword_5236BC;
    sub_69640()->music[1] = dword_5236B4;
    sub_69640()->music[2] = dword_5236B8;
    sub_69640()->music[6] = dword_7613D8;
    sub_69640()->music[4] = dword_5236C0;
    sub_69640()->music[7] = dword_7613DC;
    frontVars.changed |= 0x10000;
    if (dword_79094C <= 100) {
        sub_79C00(sub_2E46A0(menu->player));
        dword_7894FC = 0;
    } else {
        sub_79C00(dword_7613E4);
    }
}

void sub_2C3B80(Menu *menu)
{
    if (dword_79094C <= 100) {
        if (dword_7BA16C)
            playSound(dword_7BA178->back);
        sub_79C00(sub_2E46A0(menu->player));
    } else {
        sub_79C00(dword_7613E4);
    }
}

void sub_2C3BF0(Menu *menu)
{
    sub_2C3300();
    sub_45C60();
    if (dword_79094C <= 100) {
        sub_79C00(sub_2E46A0(menu->player));
        dword_7894FC = 0;
    } else {
        sub_79C00(dword_7613E4);
    }
}

void sub_2C3C40(Menu *menu)
{
    sub_71B10(1, 2.0f, 1, 1);
    sub_75B70(0x8000, sub_3D7B0(6190), 65.0f, 0, 0);
    sub_71E40(menu->unk1E4);
    sub_79D60(sub_3D7B0(6123), -1, 0x32C04, 0.0f, 0, 0);
    sub_79710(1);
    sub_79D60(sub_3D7B0(6041), 0, 0x32C00, 0.0f, sub_2C39B0, 0);
    sub_79D60(sub_3D7B0(6042), 1, 0x32C00, 0.0f, sub_2C3B80, 0);
    sub_77110(menu, 1);
    if (dword_79094C <= 100)
        sub_2E4620(menu);
    else
        sub_771D0(dword_7BB1E8);
}

void sub_2C3D30(Menu *menu)
{
    if (sub_2C3390()) {
        if (dword_79094C <= 100) {
            if (dword_7BA16C)
                playSound(dword_7BA178->back);
            sub_79B70(sub_2E46A0(menu->player), off_52376C);
        } else {
            sub_79B70(dword_7613E4, off_52376C);
        }
    } else {
        if (dword_79094C <= 100) {
            if (dword_7BA16C)
                playSound(dword_7BA178->back);
            sub_79C00(sub_2E46A0(menu->player));
            dword_7894FC = 0;
        } else {
            sub_79C00(dword_7613E4);
        }
    }
}

/* the screen of the sound settings */
void sub_2C3E20(Menu *menu)
{
    int shared = sub_2E7EB0(menu->player) != 0;
    int small = sub_2E7EF0() != 0;
    int flags = small ? 0x100 : 0;
    float height = small ? 7.5f : 6.0f;

    if (dword_79094C <= 100) {
        if (shared)
            sub_75B70(0, sub_3D7B0(6190), 95.0f, 0, sub_2C3D30);
        else
            sub_75B70(0, sub_3D7B0(6190), g_language == 4 ? 60.0f : 54.0f, 0, sub_2C3D30);
    } else
        sub_75B70(0x8000000, sub_3D7B0(6190), 54.0f, 0, sub_2C3D30);
    if (!small)
        sub_71C50(0x2000);
    sub_71E00();
    if (shared)
        sub_71BE0(1, 12.0f, 2.0f);
    else
        sub_71BE0(1, 7.0f, 2.0f);
    if (small)
        sub_78050(58.0f, 0);
    sub_79D60(sub_3D7B0(6193), 0, flags | 0x20000, height, 0, sub_2C3410);
    sub_7D480(flags | 0x20000, 0.0f);
    menuAddOnOff();
    sub_79D60(sub_3D7B0(6194), 1, flags, height * 2.0f, 0, small ? sub_2C3610 : sub_2C3500)->textX = 2.0f;
    sub_79D60(sub_3D7B0(6195), 2, flags | 0x20000, height, 0, sub_2C3410);
    sub_7D480(flags | 0x20000, 0.0f);
    menuAddOnOff();
    sub_79D60(sub_3D7B0(6196), 3, flags, height * 2.0f, 0, small ? sub_2C3610 : sub_2C3500)->textX = 2.0f;
    sub_79D60(sub_3D7B0(6664), 5, flags | 0x20000, height, 0, 0);
    sub_7D480(flags | 0x20000, 0.0f);
    menuAddOnOff();
    sub_79710(0);
    sub_79D60(sub_3D7B0(6920), 6, flags | 0x30000, height, sub_2C3AC0, 0);
    sub_79D60(sub_3D7B0(6923), 7, flags | 0x30000, height, sub_2C3BF0, 0);
    sub_74A00(0, sub_3D7B0(6694), 1, 0);
    if (small)
        sub_781A0();
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    if (dword_79094C > 100) {
        sub_74A00(2, sub_3D7B0(986), 0, 0);
        sub_771D0(dword_7BB1E8);
    } else {
        sub_2E4620(menu);
        if (!small || shared)
            menu->unk210 = 1.25f;
    }
    menuFindItem(menu, 0)->current = dword_5236B4;
    menuFindItem(menu, 2)->current = dword_5236B8;
    menuFindItem(menu, 5)->current = dword_7613DC;
}

/* a frame round the part of the screen of a menu that is open */
void sub_2C4190(Menu *menu)
{
    if (menu->item == 4) {
        int x0 = dword_7E71C8->x0 + 5;
        int y0 = dword_7E71C8->y0 + 5;
        int x1 = dword_7E71C8->x1 - 5;
        int y1 = dword_7E71C8->y1 - 5;
        int colour = byte_7BA034 | 0x7F7F7F00;

        sub_1B090(x0, y0, x1, y0, colour);
        sub_1B090(x0, y1, x1, y1, colour);
        sub_1B090(x0, y0, x0, y1 - 1, colour);
        sub_1B090(x1, y0, x1, y1 - 1, colour);
    }
}

/* frees the character of a player and its weapon */
static void sub_2C4210(int player)
{
    Prop *prop = dword_78A140[player].prop;

    if (prop && prop->kind == 8 && !(prop->flags & 0x80000000) && prop->data != (void *)-1 && prop->data) {
        Chr *chr = prop->chr;
        Prop *held = chr->hat;
        int i;

        if (prop->chr->type48 == 160)
            sub_11D920(&chr->fx);
        sub_15BCC0(prop);
        sub_22FF0();
        sub_232A0();
        for (i = 0; i < 4; i++) {
            debugNull();
            sub_232A0();
            sub_23300();
        }
        if (held) {
            propFree(held);
            prop->chr->hat = 0;
        }
        propFree(prop);
        dword_78A140[player].prop = 0;
    }
    dword_78A140[player].unk158 = -2;
    if (dword_78A140[player].weapon) {
        propFree(dword_78A140[player].weapon);
        dword_78A140[player].weapon = 0;
    }
}

static __forceinline void freeAll(void)
{
    int i;

    dword_761380 = 0;
    sub_46C80();
    for (i = 0; i < 4; i++)
        sub_2C4210(i);
}

void sub_2C42F0(void)
{
    freeAll();
}

/* another character for a player */
static void sub_2C4310(int player, int chr, int variant, int a)
{
    ChrPreview *p = &dword_78A140[player];

    if (p->chr != chr || dword_78A140[player].variant != variant) {
        dword_78A140[player].unk124 = 1.0f;
        p->chr = chr;
        dword_78A140[player].variant = variant;
        dword_78A140[player].unk150 = a;
        if (dword_760028 == player)
            dword_760028 = -1;
    }
    sub_2BE460(p);
}

/* have the blocks delivered the model of the character that is chosen, and is it the one that stands there? */
static int sub_2C4370(int player)
{
    ChrPreview *p = &dword_78A140[player];

    return p->prop && dword_53A3C8[p->chr].model == p->prop->modelNum && p->variant == p->unk158;
}

/* the model of a character is taken from the blocks of a player */
static void sub_2C43B0(int player, int model)
{
    ChrPreview *p = &dword_78A140[player];
    int block;

    if (model != -1) {
        block = blockFindModel(0, p->first, p->count, model);
        if (block >= 0 && blockIsLoaded(0, block)) {
            ModelInfo *info = &dword_791D4C[word_78B860[model]];

            info->header = blockGetHeader(0, block);
        }
    }
}

/* the part of the screen that belongs to a menu */
static void sub_2C4420(Menu *menu, Rect *rect)
{
    rect->x0 = dword_7BA038 * menu->unk60 + dword_7BA180;
    rect->y0 = menu->unk64 * dword_7BA188;
    rect->x1 = (dword_7BA038 * menu->unk60 + dword_7BA180) + menu->unkB0;
    rect->y1 = menu->unk64 * dword_7BA188 + menu->unkB4;
    if (sub_3C420()) {
        if (dword_5236C4 == 1) {
            rect->x0 = 0.0f;
            rect->x1 = (float)dword_4E8CF0;
        } else if (menu->player == 0 || menu->player == 2) {
            rect->x0 = 0.0f;
        } else {
            rect->x1 = (float)dword_4E8CF0;
        }
    }
}

#define ASPECT (((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458))

/* the camera that looks at the character */
static void sub_2C44D0(Menu *menu)
{
    int player = menu->player;
    Rect rect;
    float up[3], eye[3], target[3];
    float eyeY, targetY;

    sub_2C4420(menu, &rect);
    if (dword_5236C4 > 2) {
        eye[0] = player & 1 ? -0.25f : 0.25f;
        eyeY = 1.0f;
        eye[2] = 2.5f;
        target[0] = player & 1 ? -0.25f : 0.25f;
        targetY = 1.1f;
        target[2] = 0.0f;
    } else if (dword_5236C4 > 1) {
        eye[0] = player & 1 ? -0.25f : 0.25f;
        eyeY = 1.3f;
        eye[2] = 2.5f;
        target[0] = player & 1 ? -0.25f : 0.25f;
        targetY = 1.25f;
        target[2] = 1.9f;
    } else {
        eye[0] = 0.0f;
        eyeY = 1.3f;
        eye[2] = 2.5f;
        target[0] = 0.0f;
        targetY = 1.25f;
        target[2] = 1.9f;
    }
    up[0] = 0.0f;
    up[1] = 1.0f;
    up[2] = 0.0f;
    eye[1] = (1.0f - menu->unk1B8) * 1.5f + eyeY;
    target[1] = (1.0f - menu->unk1B8) * 1.5f + targetY;
    sub_55EA0();
    sub_55D80(&unk_789D60[player]);
    sub_55E70(8388608.0f, -32767.0f, 0.0f);
    sub_56050((int)rect.x0, (int)rect.y0, (int)rect.x1, (int)rect.y1);
    sub_56080();
    matLookAt(dword_7B0CC0->mtx208, eye, target, up);
    matPerspective(dword_7B0CC0->mtx204, ASPECT * dword_7E71C8->width / dword_7E71C8->height, 60.0f * 0.017453292f, dword_4DCB08, dword_4DCB0C);
    matMul(dword_7B0CC0->mtx20C, dword_7B0CC0->mtx208, dword_7B0CC0->mtx204);
    sub_1C5D0((Mtx *)dword_7B0CC0->mtx204);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    dword_7B0CC0->unk268 = (viewGetFov(dword_7B0CC0) / dword_7B0CC0->fov) * ((float)dword_7E71C8->height / (float)dword_4E8CF4);
}

/* draws the character */
static void sub_2C4770(Menu *menu)
{
    float *old = dword_7B0CC0->mtx208;
    int blend = sub_19650(4);
    int filter = sub_19D70(1);
    int index = sub_1ED60(1);
    int player = menu->player;
    float alpha = (1.0f - dword_78A140[player].unk128) * dword_78A140[player].unk12C * menu->unk1B8;
    Prop *weapon = 0;
    Prop *prop, *ground;

    dword_7B0CC0->mtx208 = unk_75F6F0[player];
    sub_2C44D0(menu);
    if (SHOWS_PROP()) {
        prop = dword_75FCBC;
    } else {
        prop = dword_78A140[player].prop;
        weapon = dword_78A140[player].weapon;
    }
    if (prop) {
        prop->room |= 1;
        sub_A1DC0(prop);
        sub_A1B80(prop);
    }
    if (weapon) {
        weapon->room |= 1;
        sub_A1DC0(weapon);
        sub_A1B80(weapon);
    }
    ground = dword_7613EC;
    if (ground) {
        ground->room |= 1;
        ground->unk014 &= ~(1 << dword_7B0CC0->num);
        sub_A1DC0(ground);
        sub_A1B80(dword_7613EC);
        sub_19650(4);
        sub_19D70(1);
        objDrawAllPasses(dword_7613EC->obj);
    }
    if (alpha >= 1.0f) {
        if (prop) {
            sub_19650(4);
            objDrawAllPasses(prop->obj);
        }
        if (weapon) {
            sub_19650(4);
            objDrawAllPasses(weapon->obj);
        }
    } else {
        sub_347BB0(player);
    }
    if (dword_78A140[player].prop) {
        Chr *chr = dword_78A140[player].prop->chr;

        if (chr->type48 == 160 && (chr->fx.flags & 4)) {
            int i;

            sub_19D70(1);
            sub_19650(11);
            for (i = 0; i < 4; i++)
                if (emitterValid(chr->fx.emitters[i]))
                    sub_111FC0(chr->fx.emitters[i]);
        }
    }
    sub_55EC0();
    sub_56080();
    dword_7B0CC0->mtx208 = old;
    sub_19650(blend);
    sub_19D70(filter);
    sub_1ED60(index);
}

/* draws a prop in a part of the screen */
static void sub_2C49B0(int x0, int y0, int x1, int y1, Prop *prop)
{
    if (prop) {
        sub_55EA0();
        sub_55D80(&unk_789D60[dword_7BA9E0]);
        sub_55E70(8388608.0f, -32767.0f, 0.0f);
        sub_56050(x0, y0, x1, y1);
        sub_56080();
        sub_1A010(x0, y0, x1, y1);
        matPerspective(dword_7B0CC0->mtx204, ASPECT * dword_7E71C8->width / dword_7E71C8->height, 60.0f * 0.017453292f, dword_4DCB08, dword_4DCB0C);
        matMul(dword_7B0CC0->mtx20C, dword_7B0CC0->mtx208, dword_7B0CC0->mtx204);
        sub_1C5D0((Mtx *)dword_7B0CC0->mtx204);
        dword_7B0CC0->unk268 = (viewGetFov(dword_7B0CC0) / dword_7B0CC0->fov) * ((float)dword_7E71C8->height / (float)dword_4E8CF4);
        prop->room |= 1;
        sub_A1DC0(prop);
        sub_A1B80(prop);
        sub_19650(4);
        objDrawAllPasses(prop->obj);
        sub_55EC0();
        sub_56080();
    }
}

static void sub_2C4B10(void)
{
    freeAll();
    if (frontVars.kind != 12 && frontVars.kind != 13 && frontVars.kind != 11)
        sub_79B70(dword_7613E4, off_5236DC);
    else
        sub_79C00(dword_7613E4);
}

/* the picture of the prop of the special game types, while a player has not yet chosen */
void sub_2C4B70(Menu *menu)
{
    if (dword_75FCF4[menu->player] == 2) {
        float y = (float)sub_22B90() + menu->unk64 * dword_7BA188;
        float width = (float)dword_4E8CF0 / (float)dword_4E8CF4 * (float)dword_78AEB8 * 0.75f;
        float height = (float)dword_78AEB8;
        int colour = ((int)(menu->unk1B8 * 127.0f) << 24) | 0x7F7F7F;
        int texture = texGetId(641);
        int u1 = g_texTable->info[texture].width << 4;
        int v1 = g_texTable->info[texture].height << 4;
        float x0, x1;
        Rect rect;

        sub_2C4420(menu, &rect);
        if (dword_5236C4 == 1) {
            x0 = (float)sub_22B40() + rect.x0 + 18.0f;
            x1 = x0 + width;
        } else if (dword_7BA9E0 & 1) {
            x0 = rect.x0 + 18.0f;
            x1 = x0 + width;
        } else {
            x1 = rect.x1 - 18.0f;
            x0 = x1 - width;
        }
        sub_19D70(1);
        sub_1ED50(texture);
        sub_1BA70(x0 - 6.0f, y - 6.0f, x1 + 6.0f, height + y + 6.0f, 0, 0, u1, v1, colour, colour, colour, colour);
    }
}

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}
/* how many groups are on the screen */
#define SHOWN_GROUPS() (dword_5236C4 > 2 ? 3 : (dword_5236C4 > 1) + 5)

/* alpha of a card on the side that lies d away from its place */
static __forceinline int cardAlpha(float full, float width, float d, float edge)
{
    return (int)((full - 1.0f / width * d * full) * edge);
}

/* the pictures from which a player chooses: the characters by group, the lines of a list, or the teams.
   FORM UNCERTAIN: y has a value before line is set, and nothing reads it: every case sets y anew. Shown: in line + y at the end of the first loop line is loaded first and y added to it (0x2C505A, 0x2C5063).
   That it was a start value of 0 is a guess. Not the same bytes: a start value for x0, x1, i or bottom, up to eight unread locals, y set in two statements in that case, one to three steps without code */
void sub_2C4D20(Menu *menu)
{
    float time = (1.0f / dword_4E8CEC) * dword_7497A8;
    float across = (float)dword_4E8CF0 / (float)dword_4E8CF4 * (float)dword_78AEB8;
    float width = across * 0.75f;
    float column = across * 0.85f;
    float height = (float)dword_78AEB8;
    float step = (float)(dword_78AEB8 + 8);
    float x0, x1;
    float y = 0.0f;
    float bottom;
    int i;
    Rect rect;

    sub_2C4420(menu, &rect);
    if (dword_5236C4 == 1) {
        x0 = (float)sub_22B40() + rect.x0 + 18.0f;
        x1 = x0 + width;
    } else if (dword_7BA9E0 & 1) {
        x0 = rect.x0 + 18.0f;
        x1 = x0 + width;
    } else {
        x1 = rect.x1 - 18.0f;
        x0 = x1 - width;
    }
    sub_19D70(1);
    switch (dword_75FCF4[menu->player]) {
    case 4: {
        float grow = (SINE(time * 6.2831855f) + 1.0f) * 3.0f;
        float line = (float)dword_78AEB8 * 0.75f + 8.0f;

        y = (float)sub_22B90() + menu->unk64 * dword_7BA188 + 8.0f;
        bottom = (float)dword_78AEB8 * 0.75f + y;
        for (i = 0; i < numTeams(); i++) {
            int texture = texGetId(dword_4D1E38[i].unk08);

            sub_1ED50(texture);
            if (dword_78A140[menu->player].team == i) {
                unsigned int c = colourScaleAlpha(dword_4D1E38[i].colour, menu->unk1B8);

                c = SWAP_COLOUR(c);
                sub_1BA70(x0 - grow, y - grow, grow + x1, bottom + grow, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, c, c, c, c);
            } else {
                unsigned int c = colourScaleAlpha(sub_154E90(dword_4D1E38[i].colour, 0.8f), menu->unk1B8);

                sub_1F090((int)x0, (int)y, (int)x1, (int)bottom, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, c);
            }
            y = line + y;
            bottom = line + bottom;
        }
        break;
    }
    case 3: {
        float line = (float)(dword_78AEB8 + 8) * (dword_5236C4 == 1 ? 0.7f : 0.4f);
        float size;

        if (dword_5236C4 != 1 && !(dword_7BA9E0 & 1))
            x0 = x0 - (x1 - x0);
        else
            x1 = (x1 - x0) + x1;
        y = (float)sub_22B90() + menu->unk64 * dword_7BA188 + (dword_7BA188 * 2.0f) + 8.0f;
        bottom = (float)dword_78AEB8 * (dword_5236C4 == 1 ? 0.7f : 0.4f) + y;
        size = x1 - x0;
        for (i = 0; i < 7; i++) {
            int texture = texGetId(dword_5237C4[i]);
            int u1 = g_texTable->info[texture].width << 4;
            int v1 = g_texTable->info[texture].height << 4;
            int font = dword_5236C4 >= 2 ? 15 : 11;
            int font2 = dword_5236C4 < 2 ? 10 : 15;
            float right = (dword_5236C4 < 2 ? 0.43f : 0.28f) * size + x0;
            float left = (dword_5236C4 < 2 ? 0.45f : 0.3f) * size + x0;
            char *text = sub_3D7B0(word_5201D8[i]);
            char *before = off_52378C[i][0];
            char *number = off_52378C[i][1];
            unsigned int colour;
            float sum;

            sub_1ED50(texture);
            sub_19D70(1);
            if (dword_78A140[menu->player].line == i) {
                unsigned int alpha = (unsigned int)(menu->unk1B8 * 127.0f) & 0xFF;
                unsigned int c = alpha | 0x7F7F7F00;

                colour = alpha | 0x64646400;
                sub_1BA70(x0, y, x1, bottom, 0, 0, u1, v1, c, c, c, c);
            } else {
                unsigned int c = ((unsigned int)(menu->unk1B8 * 64.0f) & 0xFF) | 0x7F7F7F00;

                colour = ((unsigned int)(menu->unk1B8 * 48.0f) & 0xFF) | 0x64646400;
                sub_1C7F0(x0, y, x1, bottom, 0, 0, u1, v1, c, c, c, c, (int)(y + 5.0f), (int)(y + 30.0f), (int)(bottom - 30.0f), (int)(bottom - 5.0f));
            }
            textSetFont(font);
            sum = bottom + y;
            sub_41DC0(right - textWidth(number), (sum - textHeight(number)) * 0.5f, number, colour);
            textSetFont(font2);
            if (before)
                sub_41DC0(right - textWidth(number) - textWidth(before), (sum - textHeight(before)) * 0.5f, before, colour);
            textSetFont(15);
            sub_41DC0(left, (sum - (dword_5236C4 < 2 ? 0.0f : textHeight(text))) * 0.5f, text, colour);
            y = line + y;
            bottom = line + bottom;
        }
        break;
    }
    case 2: {
        ChrPreview *p = &dword_78A140[menu->player];
        int colour = ((int)(menu->unk1B8 * 127.0f) << 24) | 0x7F7F7F;
        float away;
        int first = (int)floor(p->unk14C) - 1;
        int last = MIN(dword_78A720.groups, MIN(dword_78A720.groups, SHOWN_GROUPS()) + first + 3);

        away = ((float)floor(p->unk14C) - p->unk14C) * step - step;
        y = sub_22B90() + dword_7BA188 * menu->unk64 + away;
        for (; first < 0; first++)
            y += step;
        for (i = first; i < last; i++, y += step) {
            float near = MAX(0.0f, 1.0f - absFloat(p->unk148 - (float)i));
            int texture = texGetId(dword_78A720.picture[dword_78A720.first[i] + p->place[i]]);
            int u1 = g_texTable->info[texture].width << 4;
            int v1 = g_texTable->info[texture].height << 4;

            sub_1ED50(texture);
            if (near > 0.00001f) {
                float grow = near * 6.0f;

                if (dword_78A720.size[i] > 1) {
                    float x = x0 - column;
                    float full = menu->unk1B8 * 127.0f;
                    float edge = 1.0f;
                    int k, count;

                    if (absFloat(p->unk144 - (float)p->place[p->group]) < 0.00001f) {
                        count = 3;
                        k = p->place[i] - 1;
                        edge = near;
                    } else {
                        count = 4;
                        k = (int)(((float)floor(p->unk144)) - 1.0f);
                        x = (((float)floor(p->unk144)) - p->unk144) * column + x;
                    }
                    for (count--; count >= 0; count--) {
                        float d0 = MIN(absFloat(x - x0), absFloat(x - x1));
                        float d1 = MIN(absFloat(x + width - x0), absFloat(x + width - x1));
                        float size = 1.0f - (d1 + d0) * 0.5f / (width * 0.75f);
                        int n, left, right;

                        size = MAX(0.0f, size) * grow;
                        n = k < 0 ? k + dword_78A720.size[i] : k >= dword_78A720.size[i] ? k - dword_78A720.size[i] : k;
                        left = (MAX(0, cardAlpha(full, width, d0, count == 1 ? 1.0f : edge)) << 24) | (colour & 0xFFFFFF);
                        right = (MAX(0, cardAlpha(full, width, d1, count == 1 ? 1.0f : edge)) << 24) | (colour & 0xFFFFFF);
                        texture = texGetId(dword_78A720.picture[dword_78A720.first[i] + n]);
                        u1 = g_texTable->info[texture].width << 4;
                        v1 = g_texTable->info[texture].height << 4;
                        sub_1ED50(texture);
                        sub_1BA70(x - size, y - size, size + x + width, y + height + size, 0, 0, u1, v1, left, right, left, right);
                        x += column;
                        k++;
                    }
                } else {
                    sub_1BA70(x0 - grow, y - grow, grow + x1, grow + y + height, 0, 0, u1, v1, colour, colour, colour, colour);
                }
            } else {
                sub_1BA70(x0, y, x1, y + height, 0, 0, u1, v1, colour, colour, colour, colour);
            }
        }
        break;
    }
    }
}

/* the part of the setup screen of one player: his character, its name and the bars */
void sub_2C5C70(Menu *menu)
{
    int chr = dword_78A140[menu->player].chr;
    int special = SHOWS_PROP();
    Rect rect;
    float width;
    unsigned int colour, shadow;
    char *text;

    sub_2C4420(menu, &rect);
    sub_1A010((int)rect.x0, (int)rect.y0, (int)rect.x1, (int)rect.y1);
    sub_1A260((int)rect.x0, (int)rect.y0, (int)rect.x1 + 1, (int)rect.y1 + 1);
    if (chr >= 0) {
        colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
        shadow = (unsigned int)(menu->alpha * 64.0f) & 0xFF;
        text = sub_3D7B0(6163);
        if (special) {
            if (!dword_75FCBC || (dword_75FCBC->flags & 0x80000000))
                return;
            text = sub_3D7B0(2699);
            sub_2C4770(menu);
            sub_1A010((int)rect.x0, (int)rect.y0, (int)rect.x1, (int)rect.y1);
            sub_2C4B70(menu);
        } else {
            if (frontVars.kind == 7 || frontVars.kind == 6 || sub_2BEA50(chr))
            {
                MpItem *item = sub_2BE590(dword_78A140[menu->player].chr, dword_78A140[menu->player].variant);

                text = sub_3D7B0(sub_2BE300(item - unk_521A18));
            }
            sub_2C4770(menu);
            sub_1A010((int)rect.x0, (int)rect.y0, (int)rect.x1, (int)rect.y1);
            sub_2C4D20(menu);
        }
        textSetFont(dword_5236C4 > 1 ? 4 : 9);
        if (dword_5236C4 != 1 && !(dword_7BA9E0 & 1)) {
            width = rect.x1 - rect.x0;
            sub_40AD0(text, (width - (float)sub_22B40()) * 0.7f, 0);
            sub_41E30((float)sub_22B40() + rect.x0, (float)sub_22B90() + rect.y0, text, colour, shadow);
            textSetScale(1.0f, 1.0f, 1.0f);
        } else {
            width = rect.x1 - rect.x0;
            sub_40AD0(text, (width - (float)sub_22B40()) * 0.7f, 0);
            sub_41E30(rect.x1 - sub_22B40() - textWidth(text), (float)sub_22B90() + rect.y0, text, colour, shadow);
            textSetScale(1.0f, 1.0f, 1.0f);
        }
        if ((dword_5236C4 == 1 && dword_75FCF4[dword_7BA9E0] == 5) || (dword_5236C4 > 1 && dword_75FCF4[dword_7BA9E0] == 6)) {
            int light = (int)(SINE((1.0f / dword_4E8CEC) * dword_7497A8 * 6.2831855f) * 64.0f + 127.0f);
            int alpha = (int)(menu->alpha * 127.0f);
            char *ready = sub_3D7B0(1173);
            unsigned int colour1, shadow1;

            textSetFont(9);
            colour1 = (light << 24) | ((((light >> 1) + 64) & 0xFF) << 16) | 0x7F00 | (alpha & 0xFF);
            shadow1 = (((((light >> 2) & 0xFF) << 8) | ((light >> 1) & 0xFF)) << 8) | (alpha & 0xFF);
            if (dword_5236C4 != 1 && !(dword_7BA9E0 & 1)) {
                sub_40AD0(ready, (width - (float)sub_22B40()) * 0.75f, 0);
                sub_41E30(rect.x1 - sub_22B40() / 4 - textWidth(ready), (float)sub_22B90() + rect.y0, ready, colour1, shadow1);
                textSetScale(1.0f, 1.0f, 1.0f);
            } else {
                sub_40AD0(ready, (width - (float)sub_22B40()) * 0.75f, 0);
                sub_41E30((float)(sub_22B40() / (dword_5236C4 != 1 ? 4 : 1)) + rect.x0, (float)sub_22B90() + rect.y0, ready, colour1, shadow1);
                textSetScale(1.0f, 1.0f, 1.0f);
            }
        }
        if (sub_69640()->unk010 && frontVars.setup.mode != 5 && dword_75FCF4[dword_7BA9E0] == 2 && frontVars.kind != 7 && frontVars.kind != 6) {
            int side = !(dword_7BA9E0 & 1) && dword_5236C4 != 1;
            float open = dword_78A140[menu->player].bars;
            float half = width * 0.5f;
            float shift = side ? 0.0f - half : half;

            if (dword_5236C4 == 1) {
                open = 1.0f;
            } else if (open < 1.0f) {
                float y = rect.y1 - (float)sub_22B90() * 0.25f;
                int font = textSetFont(19);
                int alpha = (int)(CLAMP01((1.0f - open) * menu->alpha) * 127.0f) & 0xFF;
                unsigned int colour1 = alpha | 0x64646400;
                char hint[256];
                float x;

                sub_42D10(16, hint);
                strcat(hint, strFormat(off_47DBBC, sub_3D7B0(1214)));
                sub_40A40(hint, (width - (float)sub_22B40()) * 0.7f, 0, 1);
                if (side)
                    x = (float)sub_22B40() + shift * open + rect.x0;
                else
                    x = rect.x1 - sub_22B40() + shift * open - textWidth(hint);
                sub_41E30(x, y - textHeight(hint), hint, colour1, alpha);
                textSetScale(1.0f, 1.0f, 1.0f);
                textSetFont(font);
            }
            if (open > 0.0f) {
                float x0, y0, x1, y1;

                shift = (1.0f - open) * shift;
                x0 = (float)sub_22B40() + shift + rect.x0;
                y0 = (float)sub_22B90() + rect.y0;
                x1 = rect.x1 - (float)sub_22B40() + shift;
                y1 = rect.y1 - (float)sub_22B90() * 0.25f;
                switch (dword_5236C4) {
                case 1:
                    y0 = (y1 - y0) * 0.75f + y0;
                    break;
                case 2:
                    y0 = (y1 - y0) * 0.825f + y0;
                    break;
                default:
                    y0 = (y1 - y0) * 0.65f + y0;
                    break;
                }
                sub_2C2000(chr, x0, y0, x1, y1, (dword_5236C4 == 1 ? menu->alpha * 0.9f : menu->alpha * 0.75f) * open, side);
            }
        }
        if (special) {
            if (dword_75FCF4[dword_7BA9E0] == 6) {
                float *at = bodyGet(dword_75FCBC->body)->unk000;
                float force[3];

                force[0] = at[0] * -100.0f;
                force[1] = at[1] * -100.0f;
                force[2] = at[2] * -100.0f;
                sub_16C630(dword_75FCBC->body, force);
            } else {
                float matrix[16];
                float angle = dword_75FCBC->timer + dword_4E794C;

                dword_75FCBC->timer = angle;
                angle = sub_153F90(angle, -180.0f, 180.0f);
                dword_75FCBC->timer = angle;
                sub_153440(matrix, angle * 0.017453292f);
                sub_165D80(dword_75FCBC->body, matrix, 0);
            }
        }
    }
    sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
}

/* the part of one player: called once for each */
void sub_2C6680(Menu *menu)
{
    PlayerSettings *settings = sub_69620(sub_356870(dword_78AEE8));
    float height, width;

    height = itemStyleGetCurrent()->unk80 * (dword_5236C4 <= 2 ? 1.0f : 0.5f);
    width = dword_5236C4 == 1 ? 100.0f : 50.0f;
    dword_78A140[dword_78AEE8].group = 0;
    memset(dword_78A140[dword_78AEE8].place, 0, sizeof(dword_78A140[dword_78AEE8].place));
    if (frontVars.kind == 7 || frontVars.kind == 6) {
        ModeDef *def = gameModeGetDef(frontVars.challenge);

        sub_2C4310(dword_78AEE8, def->items->id, -1, 1);
    }
    else if (frontVars.kind == 9 && frontVars.setup.rules == 2)
        sub_2C4310(dword_78AEE8, 12, -1, 1);
    else
        sub_2C4310(dword_78AEE8, S32(settings, 0x60), S32(settings, 0x64), 1);
    if (!dword_7613EC) {
        Vec3 zero;
        Prop *prop;
        int flags;

        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        prop = propCreate(67, &zero, &zero, 0, 0);
        flags = prop->flags | 0x40000000;
        dword_7613EC = prop;
        prop->light = unk_7B67E0;
        prop->flags = flags;
    }
    {
        dword_78A140[dword_78AEE8].unk144 = (float)dword_78A140[dword_78AEE8].place[dword_78A140[dword_78AEE8].group];
        dword_78A140[dword_78AEE8].unk148 = (float)dword_78A140[dword_78AEE8].group;
        if (dword_78A140[dword_78AEE8].group < MIN(dword_78A720.groups, SHOWN_GROUPS()))
            dword_78A140[dword_78AEE8].unk14C = 0.0f;
        else if (dword_78A140[dword_78AEE8].group >= dword_78A720.groups - MIN(dword_78A720.groups, SHOWN_GROUPS()))
            dword_78A140[dword_78AEE8].unk14C = (float)(dword_78A720.groups - MIN(dword_78A720.groups, SHOWN_GROUPS()));
        else
            dword_78A140[dword_78AEE8].unk14C = dword_78A140[dword_78AEE8].unk148 - 1.0f;
        dword_78A140[dword_78AEE8].team = 0;
        dword_78A140[dword_78AEE8].line = 3;
        dword_78A140[dword_78AEE8].bars = 0.0f;
        dword_78A140[dword_78AEE8].unk128 = 0.0f;
        dword_78A140[dword_78AEE8].unk12C = 0.0f;
        dword_78A140[dword_78AEE8].unk120 = 1;
        dword_78A140[dword_78AEE8].unk130 = 1;
        dword_78A140[dword_78AEE8].unk134 = 0;
        dword_78A140[dword_78AEE8].unk138 = 0;
        dword_78A140[dword_78AEE8].unk13C = 0;
        dword_78A140[dword_78AEE8].weapon = 0;
        dword_78A140[dword_78AEE8].repeat[0] = -50;
        dword_78A140[dword_78AEE8].repeat[1] = -50;
        dword_78A140[dword_78AEE8].repeat[2] = -50;
        dword_78A140[dword_78AEE8].repeat[3] = -50;
        dword_78A140[dword_78AEE8].unk118 = 0;
    }
    byte_75FBFC[dword_78AEE8][0] = 2;
    dword_75FCF4[dword_78AEE8] = 1;
    byte_75FBFC[dword_78AEE8][1] = 2;
    sub_75B70(0, 0, width, 0, 0);
    sub_79D60(" ", -1, 0, height, 0, 0);
    menu->unk68 = 0.0f;
    sub_77360(dword_7BB1E8, dword_7BA9E0 == 1 || dword_7BA9E0 == 3 ? width : 0.0f, dword_7BA9E0 > 1 ? height : 0.0f);
    menu->player = dword_78AEE8;
    dword_78AEE8++;
}

/* the frame of the setup screen: draws nothing itself, waits until all are ready or somebody goes back */
void sub_2C6A30(Menu *menu)
{
    int ready = 1;
    int i;

    dword_790958 = sub_1CD080() & sub_1CD070();
    sub_347CD0();
    for (i = 0; i < dword_5236C4; i++) {
        float alpha = (1.0f - dword_78A140[i].unk128) * dword_78A140[i].unk12C * menu->unk1B8;
        Prop *weapon = 0;
        Prop *prop;

        if (SHOWS_PROP()) {
            prop = dword_75FCBC;
        } else {
            prop = dword_78A140[i].prop;
            weapon = dword_78A140[i].weapon;
        }
        sub_347CF0(1, alpha, i, prop, weapon);
    }
    for (i = 0; i < dword_5236C4; i++)
        if (dword_75FCF4[i] != 6 || dword_78A140[i].unk13C != 5 || sub_45540(dword_78A140[i].prop->sound22C))
            ready = 0;
    if (ready && !sub_71DE0(menu)) {
        sub_2C4B10();
    } else if ((padGetButtons(0) & 0x120) && dword_75FCF4[0] == 2) {
        freeAll();
        sub_7A7A0(menu);
    }
    if (netIsActive())
        sub_1CC440(menu);
}

static __forceinline int chrAllowed(int i)
{
    return sub_1CD980(unk_521A18[i].id, unk_521A18[i].group) && sub_2BEA50(unk_521A18[i].id);
}

void sub_2C6B90(Menu *menu)
{
    sub_56050(0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_56080();
    if (dword_5236C4 > 1) {
        int x = dword_4E8CF0 / 2;

        sub_1EFB0(x - 2, 0, x + 2, dword_4E8CF4, (int)(menu->unk1B8 * 127.0f) & 0xFF);
    }
    if (dword_5236C4 > 2) {
        int y = (int)((menu->style->unk80 * dword_7BA188 + dword_7BA184) * 0.5f);

        sub_1EFB0(0, y - 2, dword_4E8CF0, y + 2, (int)(menu->unk1B8 * 127.0f) & 0xFF);
    }
}

/* fills the lists of the screen where the players choose their characters and makes a part of the screen for each player */
void sub_2C6C80(Menu *menu)
{
    int style = menuStyleSelect(1);
    int state = menuStyleSetState(0);
    int i;

    dword_78AEE8 = 0;
    dword_78AEB8 = (int)(((dword_5236C4 > 2 ? 0.68f : dword_5236C4 > 1 ? 0.8f : 0.96f) * 16.0f) * 4.3f);
    dword_78A720.count = 0;
    dword_78A720.groups = 0;
    sub_69A60(dword_5236C4);
    if (frontVars.kind == 7 || frontVars.kind == 6 || (frontVars.kind == 9 && frontVars.setup.rules == 2)) {
        for (i = 0; i < dword_5236C4; i++) {
            int chr = frontVars.kind == 7 || frontVars.kind == 6 ? gameModeGetDef(frontVars.challenge)->items->id : 12;

            dword_78A720.chr[i] = chr;
            dword_78A720.picture[i] = sub_2BE590(chr, -1)->value;
            dword_78A720.variant[i] = -1;
            dword_78A720.count = 1;
            dword_78A720.groups = 1;
            dword_78A720.first[i] = 0;
            dword_78A720.size[i] = 1;
        }
    } else {
        int group = -1;

        for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++) {
            if (unk_521A18[i].unk00) {
                int k = i;

                while (!chrAllowed(k)) {
                    k++;
                    if (k >= sizeof(unk_521A18) / sizeof(unk_521A18[0]) || unk_521A18[k].unk00)
                        goto next;
                }
                group++;
                dword_78A720.first[group] = dword_78A720.count;
                dword_78A720.size[group] = 0;
                do {
                    if (chrAllowed(k)) {
                        dword_78A720.chr[dword_78A720.count] = unk_521A18[k].id;
                        dword_78A720.picture[dword_78A720.count] = unk_521A18[k].value;
                        dword_78A720.variant[dword_78A720.count] = unk_521A18[k].group;
                        dword_78A720.count++;
                        dword_78A720.size[group]++;
                    }
                    k++;
                } while (k < sizeof(unk_521A18) / sizeof(unk_521A18[0]) && !unk_521A18[k].unk00);
            }
        next:;
        }
        dword_78A720.groups = group + 1;
    }
    for (i = 0; i < 4; i++) {
        if (numTeams() > i)
            dword_78A720.teams[i] = i;
        else
            dword_78A720.teams[i] = -1;
    }
    dword_78A720.lines[0] = 0;
    dword_78A720.lines[1] = 1;
    dword_78A720.lines[2] = 2;
    dword_78A720.lines[3] = 3;
    dword_78A720.lines[4] = 4;
    dword_78A720.lines[5] = 5;
    dword_78A720.lines[6] = 6;
    sub_75B70(0x40008000, sub_3D7B0(878), 0.0f, 0, 0);
    for (i = 0; i < dword_5236C4; i++) {
        dword_7BA9E0 = i;
        sub_78E50(menu, off_5237E0, 2);
    }
    sub_75E70();
    dword_7BA9E0 = 0;
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    menuStyleSelect(style);
    menuStyleSetState(state);
}

/* the settings of a new profile */
void sub_2C7010(GameSettings *settings)
{
    int i, k;

    for (i = 0; i < 6; i++) {
        settings->sets[i].id = 0;
        for (k = 0; k < 20; k++)
            settings->weaponSets[i].slot[k].weapon = -1;
    }
    for (i = 0; i < 18; i++) {
        for (k = 0; k < 10; k++) {
            if (k < 3)
                settings->bots[i].team[k] = 0;
            else if (k < 7)
                settings->bots[i].team[k] = 1;
            else
                settings->bots[i].team[k] = (k - 7) % 2;
            settings->bots[i].strength[k] = 2;
            settings->bots[i].on[k] = k < 6;
        }
    }
    settings->music[0] = 0;
    settings->music[1] = 1;
    settings->music[2] = 1;
    settings->music[3] = 11;
    settings->music[4] = 16;
    settings->music[6] = 0;
    settings->music[7] = 0;
    settings->itemSet = 0;
    settings->weaponSet = 1;
    settings->unk000[0] = 0;
    settings->unk000[1] = 1;
    settings->unk000[2] = 1;
    settings->unk00C = 2;
    settings->unk010 = 1;
    settings->unk014 = 1;
    settings->unk01C = 0;
    settings->unk020 = 1;
    settings->unk018 = 2;
    settings->unk6AC = 1;
    for (i = 0; i < 11; i++) {
        GameLimits *type = &settings->types[i];

        memset(type, 0, sizeof(*type));
        type->unk00 = 0;
        type->unk04 = 1;
        type->unk10 = 4;
        switch (i) {
        case 2:
            type->unk0C = 2;
            type->unk08 = 3;
            break;
        case 9:
            type->unk0C = 5;
            type->unk08 = 3;
            break;
        case 3:
            type->unk08 = 3;
            break;
        case 1:
        case 5:
            type->unk08 = 1;
            break;
        case 6:
            type->unk0C = 4;
            type->unk08 = 2;
            break;
        }
    }
}

/* the options of the rules screen and the fields of the settings that they set, both ways; the number is the id of the line */
#define SHOW(id, value) \
    item = menuFindItem(menu, id); \
    if (item) \
        item->current = value

void sub_2C71C0(Menu *menu, GameSettings *settings)
{
    GameLimits *type = &settings->types[dword_7613F0 ? 11 : frontVars.setup.mode];
    MenuItem *item, *first, *second, *seventh;

    SHOW(16, settings->itemSet);
    SHOW(17, settings->weaponSet);
    SHOW(14, dword_7613D4);
    SHOW(15, dword_5236B0);
    SHOW(0, settings->unk000[0]);
    SHOW(1, settings->unk000[1]);
    SHOW(2, settings->unk000[2]);
    first = menuFindItem(menu, 3);
    if (first)
        first->current = type->unk00;
    second = menuFindItem(menu, 4);
    if (second)
        second->current = settings->unk020;
    SHOW(5, type->unk04);
    SHOW(6, type->unk08);
    seventh = menuFindItem(menu, 7);
    if (seventh)
        seventh->current = type->unk0C;
    SHOW(8, settings->unk018);
    SHOW(9, settings->unk01C);
    SHOW(11, settings->unk00C);
    SHOW(10, type->unk10);
    SHOW(12, settings->unk010);
    SHOW(18, settings->unk6AC);
    SHOW(13, settings->unk014);
    item = menuFindItem(menu, 10);
    if (item && seventh) {
        seventh->flags &= ~1;
        if (item->current != 11)
            seventh->flags |= 1;
    }
    if (first && second) {
        second->flags &= ~1;
        if (!first->current)
            second->flags |= 1;
    }
}

#define READ(id, value) \
    item = menuFindItem(menu, id); \
    if (item) \
        value = item->current

void sub_2C7430(Menu *menu, int weapons, GameSettings *settings)
{
    GameLimits *type = &settings->types[dword_7613F0 ? 11 : frontVars.setup.mode];
    MenuItem *item;

    READ(16, settings->itemSet);
    READ(17, settings->weaponSet);
    item = menuFindItem(menu, 14);
    if (item) {
        dword_7613D4 = item->current;
        dword_7613D0 = dword_7613D4;
        settings->music[0] = dword_7613D4;
    }
    READ(15, dword_5236B0);
    READ(0, settings->unk000[0]);
    READ(1, settings->unk000[1]);
    READ(2, settings->unk000[2]);
    READ(3, type->unk00);
    READ(4, settings->unk020);
    READ(5, type->unk04);
    READ(6, type->unk08);
    READ(7, type->unk0C);
    READ(8, settings->unk018);
    READ(9, settings->unk01C);
    READ(11, settings->unk00C);
    READ(10, type->unk10);
    READ(12, settings->unk010);
    READ(13, settings->unk014);
    READ(18, settings->unk6AC);
    sub_2C71C0(menu, settings);
    if (weapons)
        sub_2C0310(dword_79094C == 102 ? sub_3129D0() : sub_69640()->weaponSet);
    if (menu->list && menu->list->id != 19 && menu->list->id != 17 && menu->list->id != 16)
        sub_74910(menu, 0, 1);
    else
        sub_74910(menu, 0, 0);
}

/* the line that starts the game is shut while there are too few players and bots */
void sub_2C76B0(Menu *menu)
{
    int players = dword_5236C4;

    sub_2C7430(menu, 1, sub_69640());
    if (!netIsActive() && sub_64EA0(frontVars.setup.rules) > sub_2C1370() + players)
        sub_71C70(menuFindItem(menu, 19), 1);
    else
        sub_71C70(menuFindItem(menu, 19), 0);
}

void sub_2C7710(void)
{
    sub_79B70(dword_7613E4, off_52371C);
}

void sub_2C7730(void)
{
    sub_79B70(dword_7613E4, off_52375C);
}

char *sub_2C7750(int i)
{
    if (i == 0)
        return sub_3D7B0(861);
    return sub_3D7B0(i + 884);
}

char *sub_2C7780(int i)
{
    if (i == 0)
        return sub_3D7B0(861);
    return sub_3D7B0(i + 894);
}

/* the arrow at the right end of a line that opens another screen */
void sub_2C77B0(Menu *menu, MenuItem *item, Rect *rect)
{
    int width, height;
    int colour, shadow;

    textSetFont(menu->style->font2);
    width = (int)textWidth(word_478220);
    height = (int)textHeight(word_478220);
    sub_75F60(menu, item, &colour, &shadow);
    if (menu->list == item)
        sub_41E30(rect->x1 - (float)width * 1.5f, (rect->y1 - rect->y0 - (float)height) * 0.6f + rect->y0, word_478220, colour, shadow);
    else
        sub_41DC0(rect->x1 - (float)width * 1.5f, (rect->y1 - rect->y0 - (float)height) * 0.6f + rect->y0, word_478220,
                  ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x28282800);
}

/* a line with a setting; for a search (all) its first choice is that it does not matter */
#define ADD_SETTING(text, id) \
        sub_79D60(sub_3D7B0(text), id, 0, 0.0f, 0, 0); \
        sub_7D480(0, 0.0f); \
        if (all) \
            menuAddOption((int)sub_3D7B0(6848))
#define IS_WIDE_LANGUAGE() (g_language == 4 || g_language == 3)

static __inline float arrowWidth(Menu *menu)
{
    textSetFont(menu->style->font2);
    return textWidth(word_478220) * dword_7BA18C;
}

/* the two item sets that get a mark outside screen 9 (name guessed) */
static __inline int isSpecialItemSet(int set)
{
    if (set == 15)
        return 1;
    if (set == 9)
        return 1;
    return 0;
}

/* the lines of the rules screen, those that the kind of game needs. Also used to search for a game */
void sub_2C78F0(Menu *menu, int all, void *callback)
{
    int rules = frontVars.setup.rules;
    int mode = frontVars.setup.mode;
    char *name = sub_3D7B0(dword_7613F0 ? 0 : dword_4D1F78[rules].name);
    int players = netIsActive() ? sub_356940() : dword_5236C4;
    int i;

    if (!dword_7613F0 && !(frontVars.kind == 9 && IS_WIDE_LANGUAGE())) {
        sub_79D60(name, -1, 0x22604, 2.0f, 0, 0);
        sub_79710(0);
    }
    sub_71BE0(1, 5.0f, 3.0f);
    sub_71C50(0x22100);
    if (rules == 19 && !dword_7613F0) {
        ADD_SETTING(966, 11);
        for (i = 0; i < 5; i++)
            menuAddOption((int)sub_3D7B0(i + 879));
    }
    if ((mode == 9 || mode == 2) && rules != 7 && rules != 9 && !dword_7613F0) {
        ADD_SETTING(884, 7);
        for (i = 0; i < 11; i++)
            menuAddOption((int)sub_2C7750(i));
    }
    if (rules == 9 && !all) {
        ADD_SETTING(857, 18);
        menuAddOption((int)sub_3D7B0(860));
        menuAddOption((int)sub_3D7B0(859));
        menuAddOption((int)sub_3D7B0(858));
    }
    if (mode == 9 && rules != 7 && rules != 18 && rules != 9 && rules != 10 && !dword_7613F0) {
        ADD_SETTING(963, 8);
        menuAddOption((int)sub_3D7B0(920));
        menuAddOption((int)sub_3D7B0(921));
        menuAddOption((int)sub_3D7B0(922));
    }
    if ((mode == 9 || mode == 6 || mode == 1 || mode == 2 || mode == 3) && rules != 14 && rules != 13 && !dword_7613F0) {
        ADD_SETTING(964, 9);
        menuAddOption((int)sub_3D7B0(863));
        menuAddOption((int)sub_3D7B0(862));
    }
    if ((rules == 7 || rules == 9) && !dword_7613F0) {
        ADD_SETTING(901, 10);
        for (i = 0; i < 12; i++) {
            menuAddOption((int)sub_3D7B0(i + 902));
            if (rules == 7 && i == 11)
                sub_71CD0((void *)sub_71640(), 1);
        }
    }
    ADD_SETTING(956, 6);
    for (i = 0; i < 7; i++)
        menuAddOption((int)sub_2C7780(i));
    if ((mode == 1 || mode == 2) && !dword_7613F0) {
        ADD_SETTING(957, 2);
        menuAddOnOff();
    }
    if (dword_4D1F78[rules].unk0C == 2 && !dword_7613F0) {
        ADD_SETTING(958, 3);
        menuAddOnOff();
    }
    if ((dword_4D1F78[rules].unk0C == 1 || dword_4D1F78[rules].unk0C == 2) && !dword_7613F0) {
        ADD_SETTING(959, 4);
        menuAddOnOff();
    }
    ADD_SETTING(960, 1);
    menuAddOnOff();
    ADD_SETTING(961, 5);
    menuAddOnOff();
    if (frontVars.kind != 12 && frontVars.kind != 13 && frontVars.kind != 11 && mode != 5) {
        ADD_SETTING(962, 0);
        menuAddOnOff();
    }
    if (mode != 5) {
        ADD_SETTING(954, 12);
        menuAddOnOff();
    }
    ADD_SETTING(955, 13);
    menuAddOnOff();
    if (!all) {
        ADD_SETTING(965, 15);
        menuAddOnOff();
        ADD_SETTING(6193, 14);
        for (i = 0; i < 58; i++)
            menuAddOption((int)sub_3D7B0(dword_537210[i].text));
    }
    sub_71BE0(0, 0.0f, 0.0f);
    if ((frontVars.kind == 9 || frontVars.kind == 12) && IS_WIDE_LANGUAGE())
        sub_71C50(0x22400);
    else
        sub_71C50(0x22600);
    sub_79710(1);
    if (!all) {
        int set;

        if (dword_79094C <= 100)
            sub_79D60(sub_3D7B0(951), 16, 0, 0.0f, 0, 0);
        else
            sub_79D60(sub_3D7B0(951), 16, 0, 0.0f, sub_2C7710, sub_2C77B0);
        set = sub_69640()->itemSet;
        if (frontVars.kind != 9 && isSpecialItemSet(set))
            sub_69640()->itemSet = 0;
        sub_7D480(0, 0.0f);
        if (dword_79094C > 100)
            sub_71630()->optionMargin -= arrowWidth(menu);
        for (i = 0; i < 16; i++) {
            menuAddOption(sub_2BE720(i));
            if (frontVars.kind != 9 && isSpecialItemSet(i))
                sub_71CD0((void *)sub_71640(), 1);
        }
        if ((frontVars.kind == 9 || frontVars.kind == 12) && IS_WIDE_LANGUAGE())
            sub_71630()->kind = 4;
    }
    if (frontVars.kind != 12 && frontVars.kind != 13 && frontVars.kind != 11) {
        int set;

        sub_79D60(sub_3D7B0(952), 17, 0, 0.0f, sub_2C7730, sub_2C77B0);
        set = sub_69640()->weaponSet;
        if (frontVars.kind != 9 && (set == 17 || set == 11))
            sub_69640()->weaponSet = 1;
        sub_7D480(0, 0.0f);
        sub_71630()->optionMargin -= arrowWidth(menu);
        if (all)
            menuAddOption((int)sub_3D7B0(6848));
        for (i = 0; i < 18; i++) {
            menuAddOption(sub_2BE710(i));
            if (!sub_1CD2A0(i) || (frontVars.kind != 9 && (i == 17 || i == 11)))
                sub_71CD0((void *)sub_71640(), 1);
        }
        if (frontVars.kind == 9 && IS_WIDE_LANGUAGE())
            sub_71630()->kind = 4;
    }
    sub_79710(1);
    sub_71C50(0x22600);
    sub_79D60(sub_3D7B0(953), 19, 0, 0.0f, callback, 0);
    if (!netIsActive() && !onlineIsLive()) {
        int count = sub_2C1370() + players;

        if (sub_64EA0(rules) > count && !all) {
            sub_71C70(sub_71630(), 1);
            sub_77110(menu, 17);
            return;
        }
    }
    sub_77110(menu, 19);
}

/* below the menu of a game that is set up here: the bots */
void sub_2C8370(Menu *menu)
{
    if (!sub_71DE0(menu)) {
        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
        if (frontVars.kind != 12 && frontVars.kind != 13 && frontVars.kind != 11)
            sub_2C3120((int)(dword_7BA038 * 93.0f + dword_7BA180), (int)(dword_7BA188 * 82.5f + dword_7BA184), menu->alpha);
    }
}

/* the picture at the right end of a line, a little larger than the line; `height` is that of the line */
#define DRAW_LINE_PICTURE(texture) { \
        int left, top, right, bottom; \
        Rect picture; \
        sub_19FC0(&left, &top, &right, &bottom); \
        sub_1A010(left, top, right, (int)(bottom + 3.0f)); \
        picture.x0 = (rect->x1 - dword_7BA038 * 5.0f) - dword_4C0460 * height * 1.3333334f; \
        picture.y0 = height * 0.075f + rect->y0; \
        picture.x1 = rect->x1 - dword_7BA038 * 5.0f; \
        picture.y1 = rect->y1 + 3.0f; \
        sub_2BEAC0(menu, item, &picture, texGetId(texture), -1); \
    }

/* play the edited map */
void sub_2C8400(Menu *menu)
{
    dword_78CC00.unk00 = *(int *)sub_32A5B0(g_mapData, 0xC77668);
    frontVars.kind = 9;
    frontVars.unk2C = 16;
    frontVars.setup.stage = dword_4D2388[16].id;
    sub_79B70(dword_7613E4, off_523890);
}

/* a stage of the campaign: its picture */
void sub_2C8450(Menu *menu, MenuItem *item, Rect *rect)
{
    int texture = stageUnk54(item->id);
    float height = rect->y1 - rect->y0;
    int left, top, right, bottom;
    Rect picture;

    sub_19FC0(&left, &top, &right, &bottom);
    sub_1A010(left, top, right, (int)(bottom + 3.0f));
    picture.x0 = (rect->x1 - dword_7BA038 * 5.0f) - dword_4C0460 * height * 1.3333334f;
    picture.y0 = height * 0.075f + rect->y0;
    picture.x1 = rect->x1 - dword_7BA038 * 5.0f;
    picture.y1 = rect->y1 + 3.0f;
    if (texture != -1)
        sub_2BEAC0(menu, item, &picture, texGetId(texture), -1);
}

void sub_2C8560(Menu *menu)
{
    MapHeader *map = sub_32A5B0(g_mapData, 0xC77668);

    sub_75B70(0xA00C, sub_3D7B0(987), 75.0f, sub_2C8400, 0);
    sub_79D60(map->name, map->tileSet, 0x20804, 19.0f, 0, sub_2C8450);
    sub_71630()->scale = 40.0f;
    sub_79710(1);
    sub_795F0();
    sub_79D60(map->text2, -1, 0x20D04, 3.0f, 0, 0);
    sub_795F0();
    sub_75E70();
    sub_771D0(dword_7BB1E8);
}

void sub_2C8610(Menu *menu)
{
    memSetDebug(0);
    frontVars.kind = 8;
    sub_79B70(dword_7613E4, off_5236DC);
}

void sub_2C8640(Menu *menu)
{
    memSetDebug(0);
    frontVars.kind = 8;
    sub_79860(dword_7613E4, off_5236DC, -1);
}

void sub_2C8670(Menu *menu)
{
    sub_75B70(0xA000, sub_3D7B0(875), 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    menu->unk218 = 1;
    sub_79D60(sub_3D7B0(12), 0, 0x20C04, 2.0f, 0, 0);
    sub_795F0();
    sub_79710(0);
    sub_79D60(sub_3D7B0(10), 0, 0x20400, 0.0f, sub_1CC050, 0);
    sub_79D60(sub_3D7B0(13), 0, 0x400, 0.0f, sub_2C8640, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

/* the same after its briefing, if there is one */
void sub_2C8740(Menu *menu)
{
    int length[1];

    if ((length[0] = strlen(sub_32A5B0(g_mapData, 0xC77668)->text2)) != 0)
        sub_79B70(dword_7613E4, off_523810);
    else
        sub_2C8400(menu);
}

void sub_2C8790(Menu *menu)
{
    sub_32AFE0(dword_7613E4, 0, 0, 1);
}

/* the name of the map that is loaded, or that there is none */
void sub_2C87B0(Menu *menu, MenuItem *item, Rect *rect)
{
    unsigned int shadow = (unsigned int)(menu->alpha * 127.0f) & 0xFF;
    unsigned int colour = shadow | 0x64646400;
    float x = (rect->x1 - rect->x0) * 0.5f + rect->x0;
    float y = (rect->y1 - rect->y0) * 0.5f + rect->y0;
    char *text;

    sub_19D70(1);
    textSetFont(menu->style->font);
    dword_7E7260 = 1;
    if (*(int *)g_mapData == 0xC77667) {
        MapHeader *map = sub_32A5B0(g_mapData, 0xC77668);
        float width = rect->x1 - rect->x0 - 10.0f;

        textSetFont(menu->style->font2);
        text = textWrap(map->name, width);
        if (!*text)
            text = sub_3D7B0(978);
        sub_42130(x, y - textHeight(text) * 0.5f, text, colour, shadow);
    } else {
        text = textToUpper(sub_3D7B0(980));
        sub_42130(x, y - textHeight(text) * 0.5f, text, colour, shadow);
    }
    dword_7E7260 = 0;
}

void sub_2C8900(void)
{
    sub_79B70(dword_7613E4, off_524598);
}

void sub_2C8920(Menu *menu)
{
    sub_79B70(dword_7613E4, off_523820);
}

/* the menu of the map maker */
void sub_2C8940(Menu *menu)
{
    float size = g_language == 2 ? 70.0f : 60.0f;

    sub_75B70(0x8000, sub_3D7B0(875), size + (*(int *)g_mapData == 0xC77667 ? 10.0f : 0.0f), 0, (void *)sub_2C8900);
    sub_71C50(0x32A00);
    if (sub_32030())
        sub_79D60(sub_3D7B0(3717), 0, 0x400, 2.0f, sub_2C8920, 0);
    else
        sub_79D60(sub_3D7B0(3717), 0, 0x400, 2.0f, sub_2C8610, 0);
    sub_79D60(sub_3D7B0(976), 1, 0x400, 2.0f, sub_2C8790, 0);
    sub_79D60(sub_3D7B0(977), 2, 0x400, 2.0f, sub_2C8740, 0);
    if (*(int *)g_mapData != 0xC77667 || !sub_32A620()) {
        sub_71C70(sub_71630(), 1);
        sub_71730(sub_71630(), (int)sub_3D7B0(5809));
    }
    sub_78540();
    sub_793E0(0, *(int *)g_mapData == 0xC77667 ? 10.0f : 8.0f, sub_2C87B0);
    if (*(int *)g_mapData == 0xC77667) {
        MapHeader *header = sub_32A5B0(g_mapData, 0xC77668);

        if (header->text[0]) {
            sub_71B10(1, 4.0f, 1, 1);
            sub_79D60(header->text, -1, 0x20904, 0.0f, 0, 0);
        }
    }
    sub_771D0(dword_7BB1E8);
    menu->unk218 |= 8;
}

void sub_2C8B20(Menu *menu)
{
    frontVars.challengeSet = menu->item;
    sub_79B70(dword_7613E4, off_523860);
}

/* a group of challenges: the medals won in it and its picture */
void sub_2C8B50(Menu *menu, MenuItem *item, Rect *rect)
{
    ChallengeSet *set = sub_22E070(item->id);
    int x = (int)(dword_4C0460 * 20.0f + rect->x0);
    int y = (int)(item->height * dword_7BA188 * 0.6f + rect->y0);
    int i;

    for (i = 0; i < set->count; i++) {
        int id = set->ids[i];
        ModeDef *def = gameModeGetDef(id);

        if (def && sub_22DF10((int *)def, dword_5236C4) && !(def->flags & 0x20)) {
            sub_2BF650(sub_69930(0, id)->value, x, y, (int)(dword_4C0460 * 20.0f), 20, menu->alpha);
            x = (int)(dword_4C0460 * 25.0f + (float)x);
        }
    }
    if (item->unk34 > 0.0f && (item->flags & 1)) {
        unsigned int colour = ((unsigned int)(menu->alpha * item->unk34 * 127.0f) & 0xFF) | 0x64281E00;

        textSetFont(3);
        sub_41DC0((float)(x + 10), (float)(y + 3), sub_3D7B0(1144), colour);
    }
    sub_19D70(1);
    if (set->unk20 != -1) {
        float height = rect->y1 - rect->y0;

        DRAW_LINE_PICTURE(set->unk20);
    }
}

/* the groups of challenges that the number of players allows */
void sub_2C8E00(Menu *menu)
{
    int first = frontVars.kind == 7 ? 0 : 7;
    int last = frontVars.kind == 7 ? 7 : 16;
    int flags = onlineIsLive() ? 0 : 0x8000000;
    int i, k;

    sub_75B70(flags | 0xE000, sub_3D7B0(frontVars.kind == 7 ? 872 : 1069), 80.0f, 0, 0);
    menu->unk218 = 1;
    sub_71BE0(1, 2.0f, 30.0f);
    sub_780E0(0.0f, 3);
    for (i = first; i < last; i++) {
        ChallengeSet *set = sub_22E070(i);
        int count = 0;

        for (k = 0; k < set->count; k++) {
            int id = set->ids[k];
            ModeDef *def = gameModeGetDef(id);

            if (def && sub_22DF10((int *)def, dword_5236C4) && !(def->flags & 0x20))
                count++;
        }
        if (count && (set->type == frontVars.unk24 || frontVars.kind == 7)) {
            MenuItem *item = sub_79D60(sub_3D7B0(set->nameId), i, 0x2A00, 19.0f, sub_2C8B20, sub_2C8B50);

            textSetFont(item->font);
            item->textX = textHeight(sub_71700(item->text, item->flags, item->scale * dword_7BA038)) > flt_7E7264 ? 1.0f : 5.0f;
            if (!sub_1CDA20(i)) {
                sub_71C70(sub_71630(), 1);
                sub_71740(sub_71630(), (int)&set->cond);
            }
        }
    }
    sub_781A0();
    sub_771D0(dword_7BB1E8);
}

void sub_2C9020(Menu *menu)
{
    frontVars.kind = 7;
    sub_79860(dword_7613E4, off_523840, -1);
}

void sub_2C9040(Menu *menu)
{
    sub_75B70(0xA000, sub_3D7B0(872), 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    menu->unk218 = 1;
    sub_79D60(sub_3D7B0(7), 0, 0x20C04, 2.0f, 0, 0);
    sub_795F0();
    sub_79710(0);
    sub_79D60(sub_3D7B0(10), 0, 0x20400, 0.0f, sub_1CC050, 0);
    sub_79D60(sub_3D7B0(11), 0, 0x400, 0.0f, sub_2C9020, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_2C9110(Menu *menu)
{
    frontVars.challenge = sub_22E070(frontVars.challengeSet)->ids[menu->item];
    sub_79B70(dword_7613E4, off_523870);
}

#define DRAW_LOCKED() { \
        unsigned int red = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x64281E00; \
        textSetFont(3); \
        sub_41DC0((float)x, (float)y, sub_3D7B0(1144), red); \
    }

/* a challenge of the group: its medal, the best result or the kind of game, and its picture */
void sub_2C9150(Menu *menu, MenuItem *item, Rect *rect)
{
    int id = sub_22E070(frontVars.challengeSet)->ids[item->id];
    ModeDef *def = gameModeGetDef(id);
    int left = (int)(dword_4C0460 * 15.0f + rect->x0);
    int x = (int)(dword_4C0460 * 25.0f + (float)left);
    int y = (int)(item->height * dword_7BA188 * 0.7f + rect->y0);
    unsigned int shadow;
    unsigned int light = (unsigned int)(menu->alpha * 35.0f) & 0xFF;
    unsigned int colour;
    char *text;

    if (frontVars.kind == 7)
        shadow = light | 0x5A144600;
    else
        shadow = light | 0x14141400;
    colour = (unsigned int)(menu->alpha * 127.0f) & 0xFF;
    if (item->flags & 1)
        colour |= 0x3C3C3C00;
    else
        colour |= 0x64646400;
    sub_19D70(1);
    sub_2BF650(sub_69930(0, id)->value, left, y - 1, 20, 20, menu->alpha);
    sub_19D70(1);
    if (frontVars.kind == 7) {
        if (item->flags & 1) {
            DRAW_LOCKED();
        } else {
            textSetFont(21);
            if (sub_69930(0, id)->unk00)
                text = sub_231FB0(id);
            else
                text = sub_3D7B0(985);
            sub_41E30((float)x, (float)y, text, colour, shadow);
        }
    } else {
        ModeDef *mode = gameModeGetDef(id);

        if (item->flags & 1) {
            DRAW_LOCKED();
        } else {
            textSetFont(3);
            text = textToUpper(sub_3D7B0(dword_4D1F78[mode->kind].name));
            sub_41E30((float)x, (float)y, text, colour, shadow);
        }
    }
    if (def->picture != -1) {
        float height = rect->y1 - rect->y0;

        DRAW_LINE_PICTURE(def->picture);
    }
}

/* the challenges of the chosen group */
void sub_2C9480(Menu *menu)
{
    ChallengeSet *set = sub_22E070(frontVars.challengeSet);
    int flags = onlineIsLive() ? 0 : 0x8000000;
    char *text;
    int i;

    if (frontVars.kind == 7)
        text = sub_3D7B0(873);
    else
        text = sub_3D7B0(1070);
    sub_75B70(flags | 0xE000, text, 80.0f, 0, 0);
    menu->unk218 = 1;
    sub_71BE0(1, 2.0f, 30.0f);
    sub_780E0(0.0f, 3);
    for (i = 0; i < set->count; i++) {
        int id = set->ids[i];
        ModeDef *def = gameModeGetDef(id);

        if (def && sub_22DF10((int *)def, dword_5236C4) && !(def->flags & 0x20)) {
            sub_79D60(sub_3D7B0(def->nameId), i, 0x2A00, 19.0f, sub_2C9110, sub_2C9150)->textX = 2.0f;
            if (!sub_1CDA70(id, frontVars.challengeSet)) {
                sub_71740(sub_71630(), (int)&def->cond);
                sub_71C70(sub_71630(), 1);
            }
        }
    }
    sub_781A0();
    sub_771D0(dword_7BB1E8);
}

/* the results of a challenge: the best one and what each medal asks for */
void sub_2C95F0(Menu *menu, MenuItem *item, Rect *rect)
{
    int x = (int)(dword_7BA038 * 8.0f + rect->x0);
    int y = (int)(item->height * dword_7BA188 * 0.1f + rect->y0);
    int size = (int)(item->height * dword_7BA188 * 0.18f);
    ModeDef *def = gameModeGetDef(frontVars.challenge);
    int nameWidth = 0, goalWidth = 0;
    int right = (int)(rect->x1 - dword_7BA038 * 20.0f);
    unsigned int shadow = ((unsigned int)(menu->alpha * 35.0f) & 0xFF) | 0x5A144600;
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
    int i, start;
    char *text;

    textSetFont(18);
    sub_19D70(1);
    for (i = 3; i > 0; i--) {
        int width = (int)textWidth(sub_66470(i));

        if (width > nameWidth)
            nameWidth = width;
        width = (int)textWidth(sub_2306B0(frontVars.challenge, i));
        if (width > goalWidth)
            goalWidth = width;
    }
    sub_2BF650(sub_69930(0, frontVars.challenge)->value, (int)((float)x - (float)(size + 10) * dword_4C0460), y, (int)((float)size * dword_4C0460), size, menu->alpha);
    text = sub_3D7B0(984);
    sub_41E30((float)x, (float)y, text, colour, shadow);
    if (sub_69930(0, frontVars.challenge)->unk00)
        text = sub_231FB0(frontVars.challenge);
    else
        text = sub_3D7B0(985);
    textWidth(text);
    start = (int)((float)(nameWidth + x) + dword_7BA038 * 2.0f);
    sub_40A40(text, (float)(right - start), 0, 1);
    sub_41E30((float)right - textWidth(text), (float)y, text, colour, shadow);
    textSetScale(1.0f, 1.0f, 1.0f);
    y = (int)(item->height * dword_7BA188 * 0.25f + (float)y);
    for (i = 3; i > 0; i--) {
        sub_19D70(1);
        sub_41E30((float)x, (float)y, strFormat(off_47DB38, sub_66470(i)), colour, shadow);
        text = sub_2306B0(frontVars.challenge, i);
        sub_40A40(text, (float)(right - start), 0, 1);
        sub_41E30((float)right - textWidth(text), (float)y, text, sub_664E0(i, menu->alpha), sub_66520(i, menu->alpha));
        textSetScale(1.0f, 1.0f, 1.0f);
        sub_2BF650(i, (int)((float)x - (float)(size + 10) * dword_4C0460), y + 2, (int)((float)size * dword_4C0460), size, menu->alpha);
        y = (int)(item->height * dword_7BA188 * 0.2f + (float)y);
    }
    if (def->picture != -1)
        sub_2BEFB0(menu, item, rect, texGetId(def->picture));
}

/* what the game type asks for, as a line of the screen */
void sub_2C9A20(Menu *menu, MenuItem *item, Rect *rect)
{
    ModeDef *def = gameModeGetDef(frontVars.challenge);
    int y = (int)(item->height * dword_7BA188 * 0.1f + rect->y0);

    textSetFont(15);
    sub_19D70(1);
    sub_22D7C0(def, menu, (int)item, (float *)rect, y, 1);
}

void sub_2C9A80(Menu *menu)
{
    if (onlineIsLive())
        if (menu->buttons & 0x400000)
            sub_19AB60(frontVars.challenge + 43, 1);
}

#define IS_COOP() (frontVars.kind == 11 || frontVars.kind == 13 || frontVars.kind == 12)

void sub_2C9AB0(Menu *menu)
{
    frontVars.unk24 = menu->item;
    sub_79B70(dword_7613E4, off_523840);
}

void sub_2C9AE0(Menu *menu)
{
    sub_75B70(0x800A000, sub_3D7B0(1065), 60.0f, 0, 0);
    menu->unk218 = 1;
    sub_71C50(0x32200);
    sub_71B10(2, 7.8f, 1, 1);
    sub_79D60(sub_3D7B0(1066), 0, 0, 0.0f, sub_2C9AB0, 0);
    sub_79D60(sub_3D7B0(1067), 1, 0, 0.0f, sub_2C9AB0, 0);
    if (!sub_1CD8F0(&unk_523638)) {
        sub_71C70(sub_71630(), 1);
        sub_71740(sub_71630(), (int)&unk_523638);
    }
    sub_79D60(sub_3D7B0(1068), 2, 0, 0.0f, sub_2C9AB0, 0);
    if (!sub_1CD8F0(&unk_52364C)) {
        sub_71C70(sub_71630(), 1);
        sub_71740(sub_71630(), (int)&unk_52364C);
    }
    sub_771D0(dword_7BB1E8);
}

/* a kind of game: what it is about, and its sign */
void sub_2C9C10(Menu *menu, MenuItem *item, Rect *rect)
{
    int texture = -1;
    int text = 0;
    float half = (rect->y1 - rect->y0) * 0.5f;
    float margin = dword_7BA038 * 5.0f;
    float x = rect->x0 + dword_7BA038 * 5.0f;
    float size = half * 0.9f;
    float gap = half - size;
    float right, y;
    Rect picture;

    picture.x1 = rect->x1 - margin;
    picture.x0 = picture.x1 - ((size / dword_4C0464) * dword_4C0460) * 2.0f;
    picture.y0 = rect->y0 + gap;
    picture.y1 = rect->y1 - gap;
    right = picture.x0 - dword_7BA038 * 3.0f;
    if (item->id < 20) {
        ModeInfo *info = &dword_4D1F78[item->id];

        if (item->id != 2 || dword_5236C4 <= 1) {
            if (item->flags & 1)
                text = info->unk1C;
            else
                text = info->unk1A;
        }
        texture = info->texture;
    } else {
        text = 5863;
    }
    textSetFont(18);
    sub_19D70(1);
    y = (item->height * dword_7BA188) * (0.4f - (g_language == 3 ? 0.08f : 0.0f)) + rect->y0;
    if (item->unk34 > 0.0f) {
        float alpha = menu->alpha * item->unk34 * 127.0f;

        if (!((frontVars.kind == 9 || (IS_COOP() && frontVars.setup.stage == 100)) && sub_1CD900(item->id)) && (item->flags & 1)) {
            textSetFont(3);
            sub_41DC0(x, y, sub_3D7B0(1144), ((unsigned int)alpha & 0xFF) | 0x64281E00);
        } else if (text) {
            unsigned int colour;

            if (item->flags & 1)
                colour = ((unsigned int)alpha & 0xFF) | 0x28282800;
            else
                colour = ((unsigned int)alpha & 0xFF) | 0x64646400;
            if (g_language == 2) {
                dword_7E728C *= 0.96f;
                sub_41DC0(x, y, textWrap(sub_3D7B0(text), right - x), colour);
                dword_7E728C *= 1.0f / 0.96f;
            } else {
                sub_41DC0(x, y, textWrap(sub_3D7B0(text), right - x), colour);
            }
        }
    }
    if (texture != -1 && dword_79094C > 100)
        sub_2BF3A0(menu, item, &picture, texGetId(texture));
}

#define FITS_STAGE(stage) (!(level = sub_6A7B0(stage)) || (level->unk00 & dword_4D1F78[i].flags))

/* the kinds of game that the stage allows */
void sub_2C9F00(Menu *menu, int all, void *callback)
{
    LevelSetup *level;
    MenuItem *item;
    int i;

    if (all)
        sub_79D60(sub_3D7B0(6848), -1, 0x2200, 19.0f, callback, 0);
    if (IS_COOP() && frontVars.setup.stage == 27)
        frontVars.setup.stage = 38;
    for (i = 2; i < 22; i++) {
        int shut;

        if (!dword_4D1F78[i].unk00)
            continue;
        shut = 0;
        if (i == 17)
            continue;
        if (IS_COOP()) {
            if (frontVars.setup.stage == 100 && !all) {
                dword_78CC00.unk00 = *(int *)sub_32A5B0(g_mapData, 0xC77668);
                frontVars.unk2C = 16;
                frontVars.setup.stage = dword_4D2388[16].id;
            }
            if (i != 3 && i != 4 && i != 16 && i != 10 && i != 18 && i != 5 && i != 15 && i != 7 && i != 8 && i != 12 && i != 9 && i != 6)
                continue;
            if (frontVars.setup.stage == 53 && i == 12)
                continue;
            if (frontVars.setup.stage == 38) {
                if (!all && i != 16 && !FITS_STAGE(38))
                    continue;
            } else {
                if (!all && !FITS_STAGE(frontVars.setup.stage))
                    continue;
            }
        }
        if ((frontVars.kind == 9 || (IS_COOP() && frontVars.setup.stage == 100)) && !all) {
            if (!(dword_78CC00.unk00 & dword_4D1F78[i].flags)) {
                shut = 1;
            } else if (sub_2FDA20(i)) {
                shut = 1;
            } else if (i == 2) {
                if (dword_5236C4 > 1)
                    shut = 1;
                goto add;
            }
            if (i >= 20)
                continue;
        } else if (i == 2 || i >= 20) {
            continue;
        }
    add:
        if (!sub_1CD900(i))
            shut = 1;
        if (dword_79094C <= 100)
            item = sub_79D60(0, i, 0x32A00, 0.0f, callback, 0);
        else
            item = sub_79D60(0, i, 0x2200, (g_language == 3 ? 1.0f : 0.0f) + 19.0f, callback, sub_2C9C10);
        if (i >= 20)
            item->text = sub_3D7B0(i + 1043);
        else
            item->text = sub_3D7B0(dword_4D1F78[i].name);
        item->textX = 2.0f;
        sub_71C70(item, shut);
        if (i >= 20)
            item->flags |= 1;
    }
}

void sub_2CA1A0(Menu *menu)
{
    if ((frontVars.kind == 11 || frontVars.kind == 13 || frontVars.kind == 12) && frontVars.setup.stage == 100)
        sub_79B70(dword_7613E4, off_5238B0);
    else
        sub_7A7A0(menu);
}

void sub_2CA1E0(Menu *menu)
{
    frontVars.kind = 5;
    frontVars.setup.difficulty = 1;
    sub_79B70(dword_7613E4, off_523890);
}

void sub_2CA210(Menu *menu)
{
    frontVars.kind = 6;
    sub_79B70(dword_7613E4, off_523880);
}

void sub_2CA230(Menu *menu)
{
    sub_75B70(0x800A000, sub_3D7B0(660), 40.0f, 0, 0);
    sub_71B10(1, 2.0f, 1, 1);
    sub_79D60(sub_3D7B0(1028), 0, 0x32200, 0.0f, sub_2CA1E0, 0);
    sub_71730(sub_71630(), (int)sub_3D7B0(5804));
    sub_79D60(sub_3D7B0(1029), 1, 0x32200, 0.0f, sub_2CA210, 0);
    if (dword_5236C4 > 1) {
        sub_71730(sub_71630(), (int)sub_3D7B0(5808));
        sub_71C70(sub_71630(), 1);
    } else
        sub_71730(sub_71630(), (int)sub_3D7B0(5805));
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_2CA330(Menu *menu)
{
    int item = menu->item;

    frontVars.unk2C = item;
    frontVars.setup.stage = dword_4D2388[item].id;
    if (frontVars.kind != 11 && frontVars.kind != 13 && frontVars.kind != 12)
        sub_79B70(dword_7613E4, off_523800);
    else if (frontVars.setup.stage == 100)
        sub_32AFE0(dword_7613E4, off_4E9C84, off_5238B0, 0);
    else
        sub_79B70(dword_7613E4, off_523890);
}

/* an arcade stage: its name and its picture. The Rect for the two edges of the picture is a guess, after picture.x0 in sub_2CA9F0;
   with two plain floats 15 of 160 instructions differ (xmm0, xmm1 and xmm2 exchanged); also when the left edge is worked out from the right one in this text: 15 of 657 bytes */
void sub_2CA3B0(Menu *menu, MenuItem *item, Rect *rect)
{
    int id = item->id;
    float light = MIN(1.0f, item->unk34 * 2.0f);
    float height = rect->y1 - rect->y0;
    int x = (int)(menu->style->unk1C * dword_7BA038 + rect->x0);
    int y = (int)(height * 0.37f + rect->y0);
    unsigned int colour = ((unsigned int)(((light * 64.0f) + 64.0f) * menu->alpha) & 0xFF) | 0x64646400;
    int text = dword_4D2388[id].name;
    float width;
    float scale;
    Rect place;     /* of the picture, only its two sides */

    if (dword_4D2388[id].unk0C[0] != -1 && dword_79094C > 100) {
        if (item->id == 16)
            text = 656;
        if (dword_4D2388[id].unk04 != dword_4D2388[id].name && frontVars.kind != 12 && frontVars.kind != 13 && frontVars.kind != 11 && frontVars.setup.rules != 16)
            text = dword_4D2388[id].unk04;
        DRAW_LINE_PICTURE(dword_4D2388[id].unk0C[0]);
    }
    scale = dword_7BA038;
    place.x1 = rect->x1 - scale * 5.0f;
    place.x0 = place.x1 - dword_4C0460 * height * 1.3333334f;
    width = place.x0 - rect->x0 - menu->style->unk1C * scale * 2.0f;
    textSetFont(menu->style->font);
    sub_41DC0((float)x, (float)y, textToUpper(textWrap(sub_3D7B0(text), width)), colour);
}

/* the lines of the list of arcade stages; -100 is a stage that is no longer in the table (guess) */
void sub_2CA650(Menu *menu, int all, void *callback)
{
    int i;

    if (all)
        sub_79D60(sub_3D7B0(6848), -1, 0x2200, 19.0f, callback, 0);
    for (i = 0; i < 16; i++) {
        LevelSetup *level = sub_6A7B0(dword_4D2388[i].id);
        int several = frontVars.kind == 12 || frontVars.kind == 13 || frontVars.kind == 11;
        int allowed;
        MenuItem *item;

        if (several && (i == 11 || i == -100) && !(all && i == 11 && frontVars.setup.rules == 16))
            continue;
        if (dword_79094C <= 100 && dword_4D2388[i].id == 100)
            continue;
        if (!several && ((i == 8 && frontVars.setup.rules == 12) || (i == -100 && frontVars.setup.rules == 16)))
            continue;
        if (!(level && (level->unk00 & dword_4D1F78[frontVars.setup.rules].flags)) && !dword_7613F0 && !(several && !all))
            continue;
        allowed = 1;
        if (!dword_4D2388[i].cond.type)
            continue;
        if (frontVars.setup.rules == 16) {
            if (!dword_7613F0)
                allowed = stageFolded35DE60(i);
        } else if (frontVars.setup.rules == 17) {
            allowed = viewFolded35DE60(i);
        }
        if (dword_79094C <= 100)
            item = sub_79D60(sub_3D7B0(dword_4D2388[i].name), i, 0x32A00, 0.0f, callback, 0);
        else
            item = sub_79D60(0, i, 0x22200, 19.0f, callback, sub_2CA3B0);
        item->textX = 2.0f;
        if (!sub_1CD9F0(i) || !allowed) {
            sub_71740(sub_71630(), (int)&dword_4D2388[i].cond);
            sub_71C70(item, 1);
        }
    }
    if ((frontVars.kind == 12 || frontVars.kind == 13 || frontVars.kind == 11) && dword_79094C > 100 && (!onlineIsLive() || sub_32010()))
        sub_79D60(0, i, 0x2200, 19.0f, callback, sub_2CA3B0)->textX = 2.0f;
}

void sub_2CA880(void)
{
    memcpy(unk_75F800, &frontVars.setup, sizeof(unk_75F800));
    memcpy(unk_760050, sub_69640(), sizeof(unk_760050));
}

/* takes back the saved setup; the kind of game must fit the edited map */
static __forceinline void restoreSetup(void)
{
    frontVars.setup = *(GameSetup *)unk_75F800;
    *sub_69640() = *(GameSettings *)unk_760050;
    if (frontVars.setup.stage == 100) {
        LevelSetup *level = sub_6A7B0(100);

        if (level) {
            int modes = level->unk00;
            int i;

            if (dword_4D1F78[frontVars.setup.rules].flags & modes)
                return;
            for (i = 2; i < 22; i++) {
                if (dword_4D1F78[i].flags & modes) {
                    frontVars.setup.rules = i;
                    frontVars.setup.mode = dword_4D1F78[frontVars.setup.rules].mode;
                    return;
                }
            }
        }
        sub_3629B0();
    }
}

void sub_2CA8B0(Menu *menu)
{
    if (frontVars.kind == 12 || frontVars.kind == 13 || frontVars.kind == 11)
        restoreSetup();
    sub_7A7A0(menu);
}

void sub_2CA960(Menu *menu)
{
    int flags = 0xE000;

    if (frontVars.kind != 12 && frontVars.kind != 13 && frontVars.kind != 11)
        flags = 0x800E000;
    sub_75B70(flags, 0, 65.0f, 0, sub_2CA8B0);
    menu->title = sub_3D7B0(871);
    menu->unk218 = 0x21;
    sub_78050(0.0f, 3);
    sub_2CA650(menu, 0, sub_2CA330);
    sub_781A0();
    sub_771D0(dword_7BB1E8);
}

void sub_2CA9E0(void) { sub_1CC190(); }

/* a line of the list of the levels: name, description and picture; one that is still locked gets a hint instead (guess) */
void sub_2CA9F0(Menu *menu, MenuItem *item, Rect *rect)
{
    int level = item->id;
    float height = rect->y1 - rect->y0;
    int x = (int)(menu->style->unk1C * dword_7BA038 + rect->x0);
    int y = (int)(height * 0.55f + rect->y0);
    float alpha;
    int left, top, right, bottom;
    Rect picture;

    if (menu->def == off_5238C0)
        alpha = menu->alpha * 127.0f;
    else
        alpha = (item->unk34 * 96.0f + 32.0f) * menu->alpha;
    sub_19FC0(&left, &top, &right, &bottom);
    sub_1A010(left, top, right, (int)(bottom + 3.0f));
    picture.x0 = (rect->x1 - dword_7BA038 * 5.0f) - dword_4C0460 * height * 1.3333334f;
    picture.y0 = height * 0.075f + rect->y0;
    picture.x1 = rect->x1 - dword_7BA038 * 5.0f;
    picture.y1 = rect->y1 + 3.0f;
    sub_19D70(1);
    textSetFont(18);
    if (item->flags & 1) {
        textSetFont(3);
        sub_41DC0((float)x, (float)y, sub_3D7B0(1144), ((unsigned int)alpha & 0xFF) | 0x64281E00);
    } else {
        float width = picture.x0 - rect->x0 - dword_7BA038 * menu->style->unk1C * 2.0f;

        textSetFont(3);
        sub_41DC0((float)x, (float)y, textToUpper(textWrap(sub_3D7B0(word_4D1AC0[level].nameId), width)), ((unsigned int)alpha & 0xFF) | 0x64646400);
    }
    if (word_4D1AC0[level].unk14 != -1)
        sub_2BEAC0(menu, item, &picture, texGetId(word_4D1AC0[level].unk14), -1);
}

void sub_2CAC30(Menu *menu)
{
    menu->title = sub_3D7B0(987);
    menu->unk218 = 0x50;
    sub_75B70(0x800A00C, sub_3D7B0(987), 75.0f, sub_2BEAA0, 0);
    sub_79D60(sub_3D7B0(word_4D1AC0[frontVars.mission].unk00), frontVars.mission, 4, 19.0f, 0, sub_2CA9F0);
    sub_71630()->font = 11;
    sub_71630()->textX = 3.0f;
    sub_79710(1);
    sub_79D60(sub_3D7B0(word_4D1AC0[frontVars.mission].nameText), -1, 0x20D04, 3.0f, 0, 0);
    sub_75E70();
    sub_771D0(dword_7BB1E8);
}

void sub_2CAD20(Menu *menu)
{
    frontVars.unk108 = 0.0f;
    frontVars.difficulty = menu->item;
    playSound(3358);
    frontVars.unkFC = 0;
    frontVars.unkFD = 0;
    sub_79B70(dword_7613E4, off_5238C0);
}

/* a difficulty: its sign, and a tick when the level has been finished with it */
void sub_2CAD80(Menu *menu, MenuItem *item, Rect *rect)
{
    int several = dword_5236C4 > 1;
    int done = levelFinished(frontVars.mission, item->id, 1, several) != 0;
    int line = item->id + 1;
    float margin = (dword_7BA038 * 2.0f);
    int height = (int)((rect->y1 - rect->y0) * 0.6f);
    int width = (int)((((float)height * dword_7BA030) * dword_7BA038) * dword_4C0460);
    int x = (int)(rect->x0 + margin);
    int middle = (int)((rect->y0 + rect->y1) * 0.5f);
    int left, top, right, bottom;

    sub_19FC0(&left, &top, &right, &bottom);
    sub_1A010((int)menu->unkA8, (int)menu->unkAC, (int)(menu->unkB0 + menu->unkA8), (int)(menu->unkB4 + menu->unkAC));
    sub_2BF650(line, x, (int)((float)middle - (float)height * 0.5f), width, height, menu->alpha);
    if (done) {
        int texture = texGetId(346);

        height = (int)((rect->y1 - rect->y0) * 0.7f);
        width = (int)((((float)height * dword_7BA030) * dword_7BA038) * dword_4C0460);
        x = (int)(rect->x1 - margin);
        sub_1ED50(texture);
        sub_1F090(x - width, (int)((float)middle - (float)height * 0.5f), x, (int)((float)height * 0.5f + (float)middle), 0, 0,
                  g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x7F7F7F00);
    }
    sub_1A010(left, top, right, bottom);
}

void sub_2CAFE0(Menu *menu)
{
    frontVars.kind = 4;
    playSound(3358);
    frontVars.mission = menu->item;
    frontVars.unkE8 = 1;
    sub_79B70(dword_7613E4, off_5238D0);
}

int sub_2CB040(void)
{
    int i, tries;
    int result = 0;
    int several = dword_5236C4 > 1;

    for (tries = 0; tries < 3; tries++) {
        for (i = 0; i < 13; i++)
            if (sub_1CD890(i, 0, several))
                result = i;
        if (result < 12)
            return result;
    }
    return 0;
}

/* the list of the levels for one or several players */
void sub_2CB090(Menu *menu)
{
    int several = dword_5236C4 > 1;
    int i;

    menu->title = sub_3D7B0(871);
    menu->unk218 = 80;
    sub_75B70(0x800E000, sub_3D7B0(871), 75.0f, 0, 0);
    sub_780E0(0.0f, 3);
    sub_71BE0(1, 2.0f, 32.0f);
    for (i = 0; i < 13; i++) {
        char *name = sub_3D7B0(word_4D1AC0[i].unk00);
        MenuItem *item;

        if (!sub_1CD890(i, 0, several))
            name = "????";
        item = sub_79D60(name, i, 0, 19.0f, sub_2CAFE0, sub_2CA9F0);
        item->font = 11;
        item->textX = 3.0f;
        if (!sub_1CD890(i, 0, several)) {
            sub_71C70(sub_71630(), 1);
            sub_71730(sub_71630(), (int)sub_3D7B0(5761));
        }
    }
    sub_781A0();
    sub_770E0(menu, sub_2CB040());
    sub_771D0(dword_7BB1E8);
}

/* the best medal of the challenge, or the one above it */
void sub_2CB590(Menu *menu, MenuItem *item, Rect *rect)
{
    int medal = MIN(sub_69930(0, frontVars.challenge)->value, 4);
    char *text;
    int x, y;

    if (g_language == 4)
        text = textToUpper(strFormat("%s %s", sub_3D7B0(5737), sub_66470(medal)));
    else
        text = textToUpper(strFormat("%s %s", sub_66470(medal), sub_3D7B0(5737)));
    sub_19D70(1);
    textSetFont(7);
    x = (int)((rect->x1 - rect->x0 - textWidth(text)) * 0.5f + rect->x0);
    y = (int)((rect->y1 - rect->y0 - textHeight(text)) * 0.5f + rect->y0);
    sub_41E30((float)x, (float)y, text, sub_664E0(medal, menu->alpha), sub_66520(medal, menu->alpha));
}

void sub_2CB6C0(void)
{
    sub_19D70(1);
    if (dword_760048)
        sub_2C49B0(0, 0, dword_4E8CF0, dword_4E8CF4, dword_760048);
}

/* the cup that turns on the screen after a challenge: loads the one of the medal, grows and shrinks with the menu */
void sub_2CB700(Menu *menu)
{
    int medal = MIN(sub_69930(0, frontVars.challenge)->value, 4);
    int model = sub_66490(medal);

    if (!sub_71DE0(menu) && frontVars.back != 4 && (!dword_760048 || dword_760048->modelNum != model)) {
        blockLoadModel(0, 0, model);
        if (blockIsLoaded(0, 0)) {
            Vec3 pos = { 1.2f, -0.65f, 3.0f };
            Vec3 rot = { 0.0f, 0.0f, 0.0f };

            sub_2BFBF0();
            dword_760048 = propCreate(model, &pos, &rot, 0, 0);
            dword_760048->light = &dword_7B6930;
            dword_760048->flags |= 0x40000000;
            dword_75FB50 = 1.0f;
            sub_966E0(dword_760048->obj, 1, 0.0f);
            memset(&dword_7B6930, 0, sizeof(dword_7B6930));
            dword_7B6930.yaw[0] = 5.7f;
            dword_7B6930.yaw[1] = 4.01f;
            dword_7B6930.pitch[0] = 3.39f;
            dword_7B6930.pitch[1] = 3.49f;
            dword_7B6930.strength[0] = 5.0f;
            dword_7B6930.strength[1] = 5.0f;
            dword_7B6930.colour[0].x = 1.0f;
            dword_7B6930.colour[0].y = 1.0f;
            dword_7B6930.colour[0].z = 1.0f;
            switch (medal) {
            case 1:
                dword_7B6930.colour[1].x = 1.0f;
                dword_7B6930.colour[1].y = 0.4f;
                dword_7B6930.colour[1].z = 0.0f;
                break;
            case 2:
                dword_7B6930.colour[1].x = 0.9f;
                dword_7B6930.colour[1].y = 0.75f;
                dword_7B6930.colour[1].z = 1.0f;
                break;
            case 3:
                dword_7B6930.colour[1].x = 1.0f;
                dword_7B6930.colour[1].y = 0.75f;
                dword_7B6930.colour[1].z = 0.18f;
                break;
            case 4:
                dword_7B6930.colour[1].x = 0.3f;
                dword_7B6930.colour[1].y = 0.53f;
                dword_7B6930.colour[1].z = 1.0f;
                break;
            }
            dword_7B6930.ambient.x = dword_7B6930.colour[1].x * 0.15f;
            dword_7B6930.ambient.y = dword_7B6930.colour[1].y * 0.15f;
            dword_7B6930.ambient.z = dword_7B6930.colour[1].z * 0.15f;
        }
    }
    if (dword_760048) {
        if (dword_75FB4C > 0.0f)
            dword_760048->pos.z = 3.0f / dword_75FB4C;
        if (sub_71DE0(menu)) {
            dword_75FB4C -= (1.0f / dword_4E8CEC) * dword_4E7948 * 2.0f;
            if (dword_75FB4C <= 0.0f)
                sub_2BFBF0();
        } else {
            dword_75FB4C += (1.0f / dword_4E8CEC) * dword_4E7948;
            if (dword_75FB4C > 1.0f)
                dword_75FB4C = 1.0f;
        }
        if (dword_760048) {
            dword_760048->heading += dword_4E7948;
            if (dword_760048->heading >= 360.0f)
                dword_760048->heading -= 360.0f;
            if (!(dword_760048->flags & 0x100)) {
                float scale = dword_75FB4C > 0.0f ? (float)sqrt(dword_75FB4C) : 0.0f;
                int i;

                for (i = 0; i < dword_760048->obj->model->numMatrices; i++)
                    sub_153600(dword_760048->obj->mtx + i * 16, scale, scale, scale);
            }
        }
    }
}

int sub_2D2BE0(int unused, int rules)
{
    int flags = 0;

    if (byte_7DE455 != 10)
        flags = 0x20000;
    if (dword_4D1F78[rules].unk10 == 0)
        flags |= 0x2000000;
    return flags;
}

int sub_2D2C10(void)
{
    if (frontVars.kind == 6 || frontVars.kind == 7)
        return gameModeGetDef(frontVars.challenge)->kind;
    return frontVars.setup.rules;
}

int sub_2D2C40(void)
{
    if (frontVars.kind == 6 || frontVars.kind == 7)
        return gameModeGetDef(frontVars.challenge)->stage;
    return frontVars.setup.stage;
}

/* the characters for players without a choice of their own */
static __inline ChrSet *levelChrs(void)
{
    LevelSetup *level;

    if (mapHasChrs())
        return (ChrSet *)sub_2C0210();
    level = sub_6A7B0(frontVars.setup.stage);
    if (!level)
        level = sub_6A7B0(48);
    return &dword_53D2D0[level->chrSet];
}

static __inline int hasGoals(int mode)
{
    return mode == 9 || mode == 6 || mode == 1 || mode == 2 || mode == 3;
}

/* the strength of a player depends on his character (guess) */
static __inline int usesHandicap(void)
{
    return sub_69640()->unk010 && frontVars.setup.mode != 5;
}

/* fills in the game that is being set up, by the kind of game.
   NONMATCHING: hasGoals compares the mode as a number of four bytes, the original the byte (2d3300 to 2d3326); three fillers follow from that. Differential test: INCOMPLETE (instruction limit, 1 to 9% reached, none different), seeds 1, 77, 5303 */
void sub_2D2C70(void)
{
    int   teams[16];
    int   count, i, n;
    unsigned char rules;
    GameLimits *limits;
    ModeDef *def;

    if (netIsActive() && !netIsHost())
        return;
    limits = &sub_69640()->types[frontVars.setup.mode];
    debugNull();
    if (!netIsActive() && frontVars.kind != 1 && frontVars.kind != 14)
        sub_2CB210();
    if (frontVars.kind != 15) {
        frontVars.setup.unk00 = (char)dword_5236C4;
        frontVars.setup.unk01 = (char)dword_5236C4;
        SETUP_UNK94 = 0;
    }
    switch (frontVars.kind) {
    case 1:
        sub_69E80(dword_5246E4);
        {
            ReplayHeader *replay = sub_69E60();

            frontVars.setup = replay->setup;
        }
        frontVars.setup.unk9F = (char)dword_5246E4;
        frontVars.setup.flags |= 0x10800000;
        for (i = 0; i < frontVars.setup.unk00; i++)
            frontVars.setup.chr[i] = sub_64DD0(i, frontVars.setup.stage);
        if (++dword_5246E4 > 5)
            dword_5246E4 = 1;
        break;
    case 14:
        frontVars.setup.cutscene = (unsigned char)frontVars.unk1C;
        frontVars.setup.unk00 = 1;
        frontVars.setup.unk01 = 1;
        frontVars.setup.unk02 = 0;
        frontVars.setup.mode = 10;
        frontVars.setup.rules = 2;
        frontVars.setup.difficulty = 0;
        frontVars.setup.flags = 0xA0000000;
        frontVars.setup.stage = (char)dword_51FC30[(unsigned char)frontVars.unk1C].stage;
        for (i = 0; i < frontVars.setup.unk00; i++)
            frontVars.setup.chr[i] = sub_64DD0(i, frontVars.setup.stage);
        break;
    case 2:
        frontVars.setup.unk00 = 1;
        frontVars.setup.unk01 = 1;
        frontVars.setup.unk02 = 0;
        frontVars.setup.mode = 0;
        frontVars.setup.difficulty = 0;
        frontVars.setup.stage = 101;
        frontVars.setup.flags = 0;
        break;
    case 10:
        frontVars.setup.unk00 = 1;
        frontVars.setup.unk01 = 1;
        frontVars.setup.unk02 = 0;
        frontVars.setup.stage = 56;
        frontVars.setup.mode = 10;
        frontVars.setup.rules = 2;
        frontVars.setup.difficulty = 0;
        frontVars.setup.flags = 0;
        frontVars.setup.unk60 = 0;
        frontVars.setup.unk64 = 0;
        frontVars.setup.unk68 = 0;
        for (i = 0; i < frontVars.setup.unk00; i++)
            frontVars.setup.chr[i] = sub_64DD0(i, frontVars.setup.stage);
        break;
    case 8:
        frontVars.setup.unk00 = 1;
        frontVars.setup.unk01 = 1;
        frontVars.setup.unk02 = 0;
        frontVars.setup.mode = 0;
        frontVars.setup.difficulty = 0;
        frontVars.setup.stage = 102;
        frontVars.setup.flags = 0;
        break;
    case 4:
        frontVars.missionStep = 0;
        sub_65940(&frontVars.setup);
        break;
    case 16:
        {
            ReplayHeader *replay = sub_69E60();

            frontVars.setup = replay->setup;
        }
        frontVars.challenge = frontVars.setup.unk6C[1];
        frontVars.setup.flags |= 0x800000;
        frontVars.setup.unk9F = 1;
        break;
    case 6:
    case 7:
        def = gameModeGetDef(frontVars.challenge);
        frontVars.setup.unk00 = (char)dword_5236C4;
        frontVars.setup.unk01 = (char)dword_5236C4;
        frontVars.setup.unk6C[1] = frontVars.challenge;
        frontVars.setup.rules = sub_2D2C10();
        frontVars.setup.mode = dword_4D1F78[frontVars.setup.rules].mode;
        frontVars.setup.difficulty = def->difficulty;
        frontVars.setup.flags = (frontVars.kind == 7 ? 0x40 : 0x8000000) | def->gameFlags;
        frontVars.setup.unk60 = def->seconds * dword_4E8CEC;
        frontVars.setup.unk68 = def->unk94;
        frontVars.setup.unk64 = def->unk98;
        frontVars.setup.unk74 = def->unk9C;
        frontVars.setup.unk8C = 1.0f;
        frontVars.setup.stage = sub_2D2C40();
        dword_7613D0 = 0;
        memset(frontVars.setup.unk44, -1, sizeof(frontVars.setup.unk44));
        if (sub_2D2C10() == 2) {
            if (def->items[0].id >= 0)
                frontVars.setup.chr[0] = def->items[0].id;
            else
                frontVars.setup.chr[0] = sub_64DD0(0, frontVars.setup.stage);
        } else {
            int   used[17];

            frontVars.setup.flags |= sub_2D2BE0(frontVars.setup.mode, frontVars.setup.rules) | 0x80000;
            memset(used, 0, sizeof(used));
            for (i = 0; i < 11; i++) {
                if (def->items[i].id < 0)
                    break;
                frontVars.setup.chr[i] = def->items[i].id;
                frontVars.setup.team[i] = def->items[i].unk08[0];
                if (sub_2BE270(def->items[i].id))
                    frontVars.setup.unk44[i] = def->items[i].unk08[1];
                frontVars.setup.unk34[i] = sub_1B5630(frontVars.setup.chr[i]);
                if (def->gameFlags & 1)
                    used[def->items[i].unk08[0]] = 1;
            }
            frontVars.setup.unk02 = i - 1;
            frontVars.setup.numUnk04 = 0;
            if (def->gameFlags & 1)
                for (i = 1; i < 17; i++)
                    if (used[i])
                        frontVars.setup.unk04[frontVars.setup.numUnk04++] = i;
        }
        break;
    case 11:
    case 12:
    case 13:
        frontVars.setup.unk00 = 16;
    case 5:
    case 9:
        if (netIsActive())
            count = 16;
        else
            count = dword_5236C4;
        frontVars.setup.stage = sub_2D2C40();
        frontVars.setup.rules = sub_2D2C10();
        frontVars.setup.flags = 0;
        frontVars.setup.difficulty = 1;
        frontVars.unk2C = sub_64E20(frontVars.setup.stage);
        if (frontVars.kind == 5 && frontVars.unk2C == -100)
            SETUP_UNK94 = 1;
        if (frontVars.setup.rules != 2) {
            frontVars.setup.flags = 0x18000;
            frontVars.setup.flags |= limits->unk04 ? 2 : 0;
            if (frontVars.kind != 12 && frontVars.kind != 13 && frontVars.kind != 11 && frontVars.setup.mode != 5)
                frontVars.setup.flags |= sub_69640()->unk000[0] ? 0x1000000 : 0;
            frontVars.setup.flags |= sub_69640()->unk014 ? 0x40000 : 0;
            frontVars.setup.flags |= sub_2BE9B0() ? 1 : 0;
            if (frontVars.setup.rules != 2)
                frontVars.setup.flags |= sub_69640()->unk000[1] ? 0x400 : 0;
        }
        frontVars.setup.flags |= usesHandicap() ? 0x80000 : 0;
        frontVars.setup.unk60 = 0;
        frontVars.setup.unk64 = 0;
        frontVars.setup.unk68 = 0;
        frontVars.setup.unk60 = dword_49F570[limits->unk08] * dword_4E8CEC * 60;
        frontVars.setup.unk8C = flt_49F58C[sub_69640()->unk6AC];
        if (hasGoals(frontVars.setup.mode)) {
            if (frontVars.setup.rules != 14 && frontVars.setup.rules != 13)
                frontVars.setup.flags |= sub_69640()->unk01C ? 4 : 0;
        }
        switch (frontVars.setup.mode) {
        case 9:
            frontVars.setup.unk64 = dword_49F544[limits->unk0C];
            if (frontVars.setup.rules == 9) {
                frontVars.setup.flags &= ~0x10;
                frontVars.setup.flags |= 0x20;
            } else if (frontVars.setup.rules != 10 && frontVars.setup.rules != 7 && frontVars.setup.rules != 18) {
                if (sub_69640()->unk018 == 0)
                    frontVars.setup.flags |= 0x10;
                else if (sub_69640()->unk018 == 2)
                    frontVars.setup.flags |= 0x20;
            }
            break;
        case 2:
            frontVars.setup.unk68 = dword_49F544[limits->unk0C];
        case 1:
            if (!sub_69640()->unk000[2])
                frontVars.setup.flags |= 0x1000;
            break;
        }
        rules = frontVars.setup.rules;
        frontVars.setup.flags |= sub_2D2BE0(frontVars.setup.mode, rules);
        if (rules == 7) {
            frontVars.setup.unk74 = dword_523680[limits->unk10];
            frontVars.setup.unk64 = 0;
        } else if (rules == 9) {
            frontVars.setup.unk74 = dword_523680[limits->unk10];
            frontVars.setup.unk64 = 0;
        } else
            frontVars.setup.unk74 = 0;
        if (frontVars.setup.flags & 1)
            frontVars.setup.flags |= sub_69640()->unk020 ? 8 : 0;
        memset(teams, 0, 64);
        frontVars.setup.numUnk04 = 0;
        if (frontVars.setup.flags & 1) {
            if (netIsActive()) {
                frontVars.setup.unk04[1] = 2;
                frontVars.setup.unk04[0] = 1;
                if (frontVars.setup.rules == 4) {
                    frontVars.setup.numUnk04 = 4;
                    frontVars.setup.unk04[2] = 3;
                    frontVars.setup.unk04[3] = 4;
                } else
                    frontVars.setup.numUnk04 = 2;
            } else {
                for (i = 0; i < dword_5236C4; i++)
                    teams[dword_78A0E0[i]] = 1;
                for (i = 0; i < 4; i++)
                    if (sub_2C2CA0(i + 1))
                        teams[i] = 1;
                for (i = 0; i < 16; i++)
                    if (teams[i])
                        frontVars.setup.unk04[frontVars.setup.numUnk04++] = i + 1;
            }
        }
        memset(frontVars.setup.unk44, -1, sizeof(frontVars.setup.unk44));
        for (i = 0; i < count; i++) {
            if (sub_3568C0(i)) {
                if (frontVars.kind == 9 && frontVars.setup.rules == 2)
                    frontVars.setup.chr[i] = 12;
                else if (netIsActive()) {
                    frontVars.setup.chr[i] = unk_777240[i].unk104;
                    if (sub_2BE270(unk_777240[i].unk104))
                        frontVars.setup.unk44[i] = unk_777240[i].unk105;
                } else {
                    PlayerSettings *settings = sub_69620(i);

                    frontVars.setup.chr[i] = settings->character;
                    if (sub_2BE270(settings->character))
                        frontVars.setup.unk44[i] = settings->variant;
                }
                frontVars.setup.team[i] = frontVars.setup.flags & 1 ? dword_78A0E0[i] + 1 : 0;
                frontVars.setup.unk34[i] = 0;
            } else {
                ChrSet *set;

                set = levelChrs();
                if (set) {
                    int type;

                    n = i % set->count;
                    type = set->entry[n].type;
                    frontVars.setup.chr[i] = type;
                    if (sub_2BE270(type))
                        frontVars.setup.unk44[i] = set->entry[n].value[4];
                }
            }
        }
        if (frontVars.kind == 12 || frontVars.kind == 13 || frontVars.kind == 11) {
            frontVars.setup.unk02 = 0;
        } else {
            n = dword_5236C4;
            for (i = 0; i < 10; i++) {
                BotSlot *bot = &dword_75FD90[i];
                int on = bot->player == -1 ? bot->on : bot->player;

                if (frontVars.setup.rules == 19 && i >= 9 - sub_69640()->unk00C) {
                    frontVars.setup.team[n] = 0;
                    if (frontVars.setup.flags & 1)
                        frontVars.setup.team[n] = bot->team % numTeams() + 1;
                    frontVars.setup.chr[n] = 93;
                    frontVars.setup.unk34[n] = 8;
                    n++;
                } else if ((frontVars.setup.rules != 19 || !sub_D6C90(bot->chr)) && bot->chr >= 0 && on) {
                    frontVars.setup.team[n] = 0;
                    if (frontVars.setup.flags & 1)
                        frontVars.setup.team[n] = bot->team % numTeams() + 1;
                    frontVars.setup.chr[n] = bot->chr;
                    frontVars.setup.unk44[n] = bot->unk18;
                    frontVars.setup.unk34[n] = usesHandicap() ? (15 - dword_53A3C8[frontVars.setup.chr[n]].unk14) / 3 : bot->unk08;
                    n++;
                }
            }
            frontVars.setup.unk02 = n - dword_5236C4;
        }
        break;
    case 21:
        frontVars.missionStep = 2;
        sub_65940(&frontVars.setup);
        break;
    }
}

static __inline int canPlaceBot(int choice)
{
    if (frontVars.kind == 9 && choice == 15)
        return 0;
    return choice >= 10;
}

/* the film that runs while nobody plays; it goes back when that is over */
void sub_2D3BF0(Menu *menu)
{
    dword_76004C += dword_4E7948 * (1.0f / dword_4E8CEC);
    if (sub_70D90()) {
        sub_46260(0.02f);
        if (frontVars.kind == 1) {
            if (sub_3C420())
                sub_30210(40, (int)((1.0f - 1.3333334f / ((float)dword_4C0458 / (float)dword_4C045C)) * (dword_4E8CF0 >> 1) - 15.0f), 0);
            else
                sub_30210(40, -1, 1);
            sub_30280("attract", 1);
            sub_30210(0, 0, 1);
            sub_7A7A0(menu);
            sub_2D74F0();
        } else if (dword_7DE30C == 1) {
            sub_1553E0(60, 405, 392, 15);
            sub_2D38C0();
        }
    } else {
        sub_70D50();
        sub_46260(0.05f);
        sub_462B0(-1);
    }
}

/* a line of the bots that a player can place: its number and what stands there */
void sub_2D3D30(Menu *menu, MenuItem *item, Rect *rect)
{
    int  slot = item->id;
    int  x = (int)(rect->x0 + 5.0f);
    unsigned int plates[6] = { 0x00640A7F, 0x4664007F, 0x6464007F, 0x6432007F, 0x6400007F, 0x0000007F };
    int  weapon = sub_2D3B00(slot);
    unsigned int plate = plates[slot];
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x6E6E6E00;
    unsigned int shadow = ((unsigned int)(menu->alpha * 64.0f) & 0xFF) | 0x2000;
    char number[2];
    int  drop;

    number[0] = slot + '1';
    number[1] = 0;
    if (sub_64E70(frontVars.setup.rules, weapon)) {
        plate = 0x1E1E1E32;
        colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x3C3C3C00;
    }
    textSetFont(21);
    drop = (int)((rect->y1 - rect->y0 - flt_7E7264) * 0.5f);
    sub_19D70(1);
    sub_81D40(x + 5, (int)(rect->y0 + 2.0f), (int)(rect->x0 + 35.0f), (int)(rect->y1 - 2.0f), plate, 0, (unsigned int)(menu->alpha * 127.0f));
    sub_81D40((int)(rect->x0 + 35.0f), (int)(rect->y0 + 2.0f), (int)(rect->x1 - 2.0f), (int)(rect->y1 - 2.0f), plate, (unsigned int)(menu->alpha * 127.0f), 0);
    sub_41E30((float)(x + 5), (float)drop + rect->y0, number, colour, shadow);
    if (weapon >= 0) {
        sub_40A40(sub_3D7B0(dword_4FB190[weapon].name), rect->x1 - (float)(x + 20), 0, 1);
        sub_41E30((float)(x + 20), (float)drop + rect->y0, sub_3D7B0(dword_4FB190[weapon].name), colour, (unsigned int)(menu->alpha * 64.0f) & 0xFF);
        textSetScale(1.0f, 1.0f, 1.0f);
    }
    if (sub_71A60(menu) == item)
        sub_2BE4D0((int)rect->x0, (int)(rect->x1 - 2.0f), (int)rect->y0, (int)rect->y1);
}

void sub_2D4040(Menu *menu)
{
    int choice;

    if (dword_79094C == 102)
        choice = sub_2BFF30();
    else
        choice = menuFindItem(menu, -5)->current;
    if (canPlaceBot(choice))
        sub_77400(menu->parent, off_52370C);
}

/* the page of a bot set: shows the bot of the highlighted line, and takes a bot out of the set with the white button (guess) */
void sub_2D40A0(Menu *menu)
{
    if (sub_74760(menu)) {
        if (menu->item == -5) {
            int bot = sub_2D3B00(0);

            if (dword_78AEB0 != bot) {
                dword_75F7FC = 1.0f;
                dword_78AEB0 = bot;
            }
            sub_74910(menu, 0, 1);
            sub_74910(menu, 3, 1);
        } else {
            int bot = sub_2D3B00(menu->item);
            int choice;

            if (bot != dword_78AEB0) {
                dword_75F7FC = 1.0f;
                dword_78AEB0 = bot;
            }
            if (dword_79094C == 102)
                choice = sub_2BFF30();
            else
                choice = menuFindItem(menu, -5)->current;
            if (canPlaceBot(choice)) {
                sub_74910(menu, 0, 0);
                if (dword_78AEB0 > 0)
                    sub_74910(menu, 3, 0);
            }
        }
    }
    if (menu->buttons & 0x800000) {
        GameSettings *settings = sub_69640();
        int set = settings->itemSet - 10;
        int line = menu->column - 2;

        if (line >= 0) {
            if (dword_79094C == 102)
                characterSetPut(line, 0);
            else
                settings->sets[set].item[line] = 0;
            if (dword_7BA16C)
                playSound(dword_7BA178->error);
        }
    }
}

void sub_2D4220(Menu *menu)
{
    int i;

    sub_75B70(0x20010, 0, 40.0f, 0, sub_2C1450);
    sub_79D60(sub_3D7B0(3718), -1, 0x30404, 0.0f, 0, 0);
    sub_79D60("", -5, 0x8030C00, 0.0f, 0, 0);
    sub_2BF830(menu);
    sub_79710(0);
    for (i = 0; i < 6; i++)
        sub_79D60(0, i, 0, 4.6f, sub_2D4040, sub_2D3D30);
    sub_772E0(dword_7BB1E8, 5.0f);
    if (dword_79094C == 102)
        sub_77320(dword_7BB1E8, 7.5f);
    else
        sub_77320(dword_7BB1E8, 5.5f);
    sub_74A00(0, sub_3D7B0(3720), 1, 0);
    sub_74A00(3, sub_3D7B0(3721), 1, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_77110(menu, -5);
    sub_75E70();
}

/* the name of the weapon and its model */
void sub_2D4360(Menu *menu, MenuItem *item, Rect *rect)
{
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x6E6E6E00;
    unsigned int shadow = ((unsigned int)(menu->alpha * 64.0f) & 0xFF) | 0x2000;

    textSetFont(menu->style->unk4C);
    if (dword_78AEB0 >= 0) {
        char *text = textWrap(textToUpper(sub_3D7B0(dword_4FB190[dword_78AEB0].name)), rect->x1 - (dword_7BA038 * 3.0f + rect->x0));

        sub_41E30(dword_7BA038 * 1.5f + rect->x0, rect->y0 + 5.0f, text, colour, shadow);
    }
    if (dword_760048)
        sub_2C49B0((int)rect->x0, (int)(rect->y0 + 8.0f), (int)rect->x1, (int)rect->y1, dword_760048);
}

void sub_2D4480(Menu *menu)
{
    sub_75B70(0x20010, 0, 40.0f, 0, 0);
    sub_793E0(0, 32.0f, sub_2D4360);
    sub_772E0(dword_7BB1E8, 5.0f);
    sub_77320(dword_7BB1E8, 48.1f);
    sub_75E70();
}

void sub_2D44D0(Menu *menu)
{
    sub_75B70(0x40100000, sub_3D7B0(876), 0.0f, 0, 0);
    sub_78E50(menu, off_5236EC, 2);
    sub_78E50(menu, off_52370C, 2);
    if (dword_79094C != 102)
        sub_78E50(menu, off_5236FC, 2);
    sub_77400(menu, off_5236EC);
    sub_75E70();
    dword_75F7FC = 0.0f;
    dword_78AEB0 = 0;
    if (dword_79094C != 102) {
        if (dword_760048) {
            propFree(dword_760048);
            dword_760048 = 0;
        }
        dword_75FB4C = 0.0f;
    }
    memset(&dword_7B6930, 0, sizeof(dword_7B6930));
    dword_7B6930.yaw[0] = 0.43931f;
    dword_7B6930.yaw[1] = 2.988966f;
    dword_7B6930.yaw[2] = 0.0f;
    dword_7B6930.pitch[0] = 3.697669f;
    dword_7B6930.pitch[1] = 4.181758f;
    dword_7B6930.pitch[2] = 0.0f;
    dword_7B6930.strength[0] = 2.0f;
    dword_7B6930.strength[1] = 2.0f;
    dword_7B6930.strength[2] = 2.0f;
    dword_7B6930.ambient.x = 0.15f;
    dword_7B6930.ambient.y = 0.2f;
    dword_7B6930.ambient.z = 0.25f;
    dword_7B6930.colour[0].x = 1.0f;
    dword_7B6930.colour[0].y = 1.0f;
    dword_7B6930.colour[0].z = 0.7f;
    dword_7B6930.colour[1].x = 0.0f;
    dword_7B6930.colour[1].y = 0.4f;
    dword_7B6930.colour[1].z = 1.0f;
    sub_70F20(menu, sub_2BFBF0);
}

/* opens the screen where the players choose their characters */
void sub_2D4690(void)
{
    int i;

    freeAll();
    dword_761380 = 1;
    for (i = 0; i < 4; i++) {
        PropLight *light = &unk_7B67E0[i];

        memset(light, 0, sizeof(*light));
        light->yaw[0] = 0.43931f;
        light->yaw[1] = 2.988966f;
        light->yaw[2] = 0.0f;
        light->pitch[0] = 3.697669f;
        light->pitch[1] = 4.181758f;
        light->pitch[2] = 0.0f;
        light->strength[0] = 2.0f;
        light->strength[1] = 2.0f;
        light->strength[2] = 2.0f;
        light->ambient.x = 0.15f;
        light->ambient.y = 0.2f;
        light->ambient.z = 0.25f;
        light->colour[0].x = 1.0f;
        light->colour[0].y = 1.0f;
        light->colour[0].z = 0.7f;
        light->colour[1].x = 0.0f;
        light->colour[1].y = 0.4f;
        light->colour[1].z = 1.0f;
    }
    memset(dword_75FCF4, 1, sizeof(dword_75FCF4));
    debugNull();
    if (SHOWS_PROP()) {
        Vec3 rot, pos;

        rot.x = 0.0f;
        rot.y = 0.0f;
        rot.z = 0.0f;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        if (dword_75FCBC)
            propFree(dword_75FCBC);
        dword_75FCBC = sub_A6EC0(0x10000000, 901, &pos, &rot, 0, 0);
        S32(dword_75FCBC->data, 0x24) |= 2;
    }
    sub_79B70(dword_7613E4, off_5237F0);
    for (i = 0; i < dword_5236C4; i++) {
        int count = 4 / (dword_5236C4 == 3 ? 4 : dword_5236C4);

        dword_78A140[i].first = i * count;
        dword_78A140[i].count = count;
        dword_78A140[i].unk15C = i * count;
        dword_78A140[i].prop = 0;
        dword_78A140[i].unk158 = -2;
        dword_78A140[i].sound = -1;
    }
    dword_760028 = -1;
    dword_75FB48 = 0;
}

/* makes the character that is chosen, with its weapon */
static void sub_2D48D0(int player)
{
    int chr = dword_78A140[player].chr;
    MpItem *item = sub_2BE590(chr, dword_78A140[player].variant);
    int sound;
    Prop *prop;

    sub_2C43B0(player, dword_53A3C8[chr].model);
    dword_78A140[player].prop = sub_DAC30(dword_78A140[player].chr, dword_78A140[player].chr, player, 0.0f, 0.0f, 0.0f, 0.0f, -1, 1, dword_78A140[player].variant);
    dword_78A140[player].unk158 = dword_78A140[player].variant;
    sound = item->unk28[0];
    if (sub_350C60() && !(((SoundInfo *)off_4CA9B4)[sound].flags & 0x4000))
        sound = -1;
    if (dword_78A140[player].sound != sound) {
        sub_46C40(dword_78A140[player].sound, 0);
        dword_78A140[player].sound = sound;
        sub_46CB0(sound, 0, 1);
    }
    prop = dword_78A140[player].prop;
    dword_78A140[player].unk13C = 1;
    sub_966E0(prop->obj, dword_5210F0[item->unk28[1]].anim[0], 1.0f);
    if (dword_5210F0[item->unk28[1]].weapon != -1) {
        WeaponPose *weapon = &unk_521888[dword_5210F0[item->unk28[1]].weapon];
        Vec3 zero;

        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        dword_78A140[player].weapon = propCreate(weapon->model, &zero, &zero, 0, 0);
        dword_78A140[player].weapon->light = &unk_7B67E0[player];
        dword_78A140[player].weapon->flags |= 0x40000000;
        sub_966E0(dword_78A140[player].weapon->obj, weapon->anim[0], 1.0f);
    }
    sub_15BCA0(prop);
    prop->light = &unk_7B67E0[player];
    prop->flags |= 0x40000000;
    if (dword_75FCF4[player] == 1 || dword_75FCF4[player] == 2)
        frontVars.unk110[player] = 0.0f;
    else
        frontVars.unk110[player] = 1.0f;
    if (dword_78A140[player].prop) {
        Chr *c = dword_78A140[player].prop->chr;

        if (c->type48 == 160)
            sub_1252C0(&c->fx, 1.0f, 0);
    }
}

/* loads the model of the character that is chosen, one player after the other */
static void sub_2D4AB0(int player)
{
    ChrPreview *p = &dword_78A140[player];
    int model = dword_53A3C8[p->chr].model;

    p->unk124 -= (1.0f / dword_4E8CEC) * dword_4E794C;
    p->unk124 = MAX(0.0f, p->unk124);
    if (!sub_2C4370(player)) {
        int found = 0;
        int block = blockFindModel(0, p->first, p->count, model);

        if (block >= 0) {
            found = 1;
            if (blockIsLoaded(0, block) && p->unk134 == 1) {
                sub_2C4210(player);
                sub_2D48D0(player);
                if (dword_760028 == player)
                    dword_760028 = -1;
                p->unk12C = 0.0f;
                p->unk134 = 2;
                p->unk138 = 0;
            }
        }
        if (p->unk124 <= 0.0f && !found) {
            if (dword_760028 == -1)
                dword_760028 = player;
            if (dword_760028 == player) {
                int i;

                if (p->prop && blockGetModel(0, p->unk15C) == p->prop->modelNum)
                    sub_2C4210(player);
                for (i = 0; i < 4; i++)
                    if (blockIsLoading(0, i))
                        blockUnloadModel(0, i);
                blockLoadModel(0, p->unk15C, model);
                p->unk15C = p->first + (p->unk15C - p->first + 1) % p->count;
            }
        }
    } else if (p->unk134 == 1) {
        p->unk12C = 0.0f;
        p->unk134 = 2;
    }
    if (p->prop) {
        p->prop->unk0C4 -= (1.0f / dword_4E8CEC) * dword_4E7948 * 0.0f;
        if (p->prop->unk0C4 < 0.0f)
            p->prop->unk0C4 += 360.0f;
    }
}

/* what comes after the choice of the character or the team */
#define NEXT_STEP() \
    if (frontVars.kind == 11 || frontVars.kind == 13 || !sub_69640()->unk000[0]) \
        dword_75FCF4[player] = (dword_5236C4 > 1) + 5; \
    else \
        dword_75FCF4[player] = 3
#define GO_BACK() \
    { \
        unsigned char old = byte_75FBFC[player][0]; \
\
        dword_75FCF4[player] = byte_75FBFC[player][1]; \
        byte_75FBFC[player][1] = old; \
    }
#define ELAPSED() (dword_4E7948 * (1.0f / dword_4E8CEC) * 3.0f)

/* one tick of the part of a player: choosing the character, the team and the handicap (guess), then the animations and the fades */
void sub_2D4D00(Menu *menu)
{
    ChrPreview *p = &dword_78A140[menu->player];
    int player = menu->player;
    int chosen = 0;
    int play = 0;
    float blend = 0.333f;
    int held[4], pressed[4];
    int i;

    if (sub_71DE0(menu))
        return;
    if (p->prop && p->prop->chr->type48 == 160) {
        ChrFx *fx = &p->prop->chr->fx;

        sub_1260C0(fx);
        if (fx->flags & 4) {
            float alpha = CLAMP01((1.0f - p->unk128) * menu->unk1B8 * p->unk12C);

            switch (p->unk13C) {
            case 4:
                alpha *= modelGetAnimProgress(p->prop);
                break;
            case 5:
                break;
            default:
                alpha *= 0.0f;
                break;
            }
            if (emitterValid(fx->emitters[0]))
                sub_10EB10(fx->emitters[0], alpha * 0.3f, alpha * 0.3f);
            if (emitterValid(fx->emitters[1]))
                sub_10EB10(fx->emitters[1], alpha * 0.25f, alpha * 0.25f);
            if (emitterValid(fx->emitters[2]))
                sub_10EB10(fx->emitters[2], alpha * 0.3f, alpha * 0.3f);
            if (emitterValid(fx->emitters[3]))
                sub_10EB10(fx->emitters[3], alpha * 0.3f, alpha * 0.3f);
        }
    }
    held[0] = sub_42760(player) & 4;
    held[1] = sub_42760(player) & 8;
    held[2] = sub_42760(player) & 1;
    held[3] = sub_42760(player) & 2;
    if (!(held[0] + held[1] + held[2] + held[3])) {
        float x = sub_42970(player, 1);
        float y = sub_42970(player, 2);
        float sizeX = absFloat(x);
        float sizeY = absFloat(y);

        if (sizeX > 0.01f && sizeX > sizeY)
            held[x < 0.0f ? 2 : 3] = 1;
        else if (sizeY > 0.01f)
            held[y < 0.0f ? 1 : 0] = 1;
    }
    for (i = 0; i < 4; i++) {
        pressed[i] = 0;
        if (held[i]) {
            p->repeat[i]++;
            if (p->repeat[i] > 10) {
                pressed[i] = 1;
                p->repeat[i] = 0;
            } else if (p->repeat[i] == -39) {
                pressed[i] = 1;
            }
        } else {
            p->repeat[i] = -40;
        }
    }
    switch (dword_75FCF4[player]) {
    case 1:
        dword_75FCF4[player] = 2;
        break;
    case 2: {
        int way = 1;
        int last;
        float to, from;

        if (pressed[1]) {
            p->group++;
            if (p->group >= dword_78A720.groups) {
                p->group = 0;
                p->unk148 = 0.0f;
                p->unk14C = 0.0f;
            }
            p->unk144 = (float)p->place[p->group];
        } else if (pressed[0]) {
            way = 0;
            p->group--;
            if (p->group < 0) {
                p->group = dword_78A720.groups - 1;
                p->unk148 = (float)(dword_78A720.groups - 1);
                p->unk14C = (float)(dword_78A720.groups - MIN(dword_78A720.groups, SHOWN_GROUPS()));
            }
            p->unk144 = (float)p->place[p->group];
        } else if (pressed[3]) {
            way = 3;
            p->place[p->group]++;
            if (p->place[p->group] >= dword_78A720.size[p->group]) {
                p->place[p->group] = 0;
                p->unk144 = (float)p->place[p->group] - 1.0f;
            }
        } else if (pressed[2]) {
            way = 2;
            p->place[p->group]--;
            if (p->place[p->group] < 0) {
                p->place[p->group] = dword_78A720.size[p->group] - 1;
                p->unk144 = (float)p->place[p->group] + 1.0f;
            }
        }
        if (pressed[0] + pressed[1] + pressed[2] + pressed[3] > 0) {
            int k = dword_78A720.first[p->group] + p->place[p->group];

            sub_2C4310(player, dword_78A720.chr[k], dword_78A720.variant[k], way);
            if (!sub_2C4370(player)) {
                if (p->unk134 != 3) {
                    p->unk118 = 1;
                } else {
                    p->unk134 = 4;
                    p->unk118 = 0;
                }
            }
        } else if (p->unk118 && !(held[0] + held[1] + held[2] + held[3]) && !sub_2C4370(player)) {
            p->unk134 = 4;
            p->unk118 = 0;
        }
        if (p->unk148 > (float)p->group) {
            p->unk148 -= 0.1333f;
            if (p->unk148 < (float)p->group)
                p->unk148 = (float)p->group;
        } else if (p->unk148 < (float)p->group) {
            p->unk148 += 0.1333f;
            if (p->unk148 > (float)p->group)
                p->unk148 = (float)p->group;
        }
        if (p->unk144 > (float)p->place[p->group]) {
            p->unk144 -= 0.1333f;
            if (p->unk144 < (float)p->place[p->group])
                p->unk144 = (float)p->place[p->group];
        } else if (p->unk144 < (float)p->place[p->group]) {
            p->unk144 += 0.1333f;
            if (p->unk144 > (float)p->place[p->group])
                p->unk144 = (float)p->place[p->group];
        }
        last = MIN(p->group + 1, dword_78A720.groups - 1);
        from = (float)last - (float)(MIN(dword_78A720.groups, SHOWN_GROUPS()) - 1);
        to = (float)(p->group - 1 < 0 ? 0 : p->group - 1);
        if (p->unk14C > to) {
            p->unk14C -= 0.0666f;
            if (p->unk14C < to)
                p->unk14C = to;
        }
        if (p->unk14C < from) {
            p->unk14C += 0.0666f;
            if (p->unk14C > from)
                p->unk14C = from;
        }
        if (sub_2C4370(player) && (padGetButtons(player) & 0x80)) {
            PlayerSettings *settings = sub_69620(sub_356870(player));

            if (frontVars.kind == 7 || frontVars.kind == 6 || (frontVars.kind == 9 && frontVars.setup.rules == 2)) {
                dword_75FCF4[player] = (dword_5236C4 > 1) + 5;
            } else {
                settings->unk5C[1] = p->chr;
                settings->unk5C[2] = p->variant;
                if (netIsActive()) {
                    int index = dword_774028 && dword_774028->players[player] ? dword_774028->players[player]->index : 0;

                    unk_777240[index].unk104 = p->chr;
                    unk_777240[index].unk105 = p->variant;
                }
                if (frontVars.setup.rules == 16) {
                    dword_78A0E0[dword_7BA9E0] = 0;
                    settings->unk5C[0] = 0;
                    if (!netIsActive() && sub_2BE9B0()) {
                        dword_78A0E0[dword_7BA9E0] = -1;
                        dword_75FCF4[player] = 4;
                    } else {
                        NEXT_STEP();
                    }
                } else if (!netIsActive() && sub_2BE9B0()) {
                    dword_78A0E0[dword_7BA9E0] = -1;
                    dword_75FCF4[player] = 4;
                } else {
                    NEXT_STEP();
                }
            }
            byte_75FBFC[player][0] = byte_75FBFC[player][1];
            byte_75FBFC[player][1] = 2;
        }
        break;
    }
    case 4:
        if (pressed[1]) {
            p->team++;
            if (p->team >= numTeams())
                p->team = 0;
        } else if (pressed[0]) {
            p->team--;
            if (p->team < 0)
                p->team = numTeams() - 1;
        }
        if (padGetButtons(player) & 0x120) {
            dword_75FCF4[player] = 2;
        } else if (padGetButtons(player) & 0x80) {
            PlayerSettings *settings = sub_69620(sub_356800(player));

            dword_78A0E0[dword_7BA9E0] = p->team;
            settings->unk5C[0] = p->team;
            NEXT_STEP();
            byte_75FBFC[player][0] = byte_75FBFC[player][1];
            byte_75FBFC[player][1] = 4;
        }
        break;
    case 3:
        if (pressed[1]) {
            p->line++;
            if (p->line >= 7)
                p->line = 0;
        } else if (pressed[0]) {
            p->line--;
            if (p->line < 0)
                p->line = 6;
        } else if (padGetButtons(player) & 0x120) {
            GO_BACK();
        } else if (padGetButtons(player) & 0x80) {
            PlayerSettings *settings = sub_69620(sub_356800(player));

            dword_75FCF4[player] = (dword_5236C4 > 1) + 5;
            settings->unk6C[0] = p->line;
            byte_75FBFC[player][0] = byte_75FBFC[player][1];
            byte_75FBFC[player][1] = 3;
        }
        break;
    case 5:
        if (padGetButtons(player) & 0x120) {
            GO_BACK();
        } else if (padGetButtons(player) & 0x80) {
            dword_75FCF4[player] = 6;
            byte_75FBFC[player][0] = byte_75FBFC[player][1];
            byte_75FBFC[player][1] = 5;
            chosen = 1;
        }
        break;
    case 6:
        if (padGetButtons(player) & 0x120) {
            GO_BACK();
        } else if (padGetButtons(player) & 0x80) {
            chosen = 1;
        }
        break;
    }
    if (sub_2C4370(player)) {
        MpItem *item = sub_2BE590(p->chr, p->variant);

        switch (p->unk13C) {
        case 1:
            if (padGetButtons(player) & 0x80)
                {
                if (dword_5210F0[item->unk28[1]].flags & 1)
                    p->unk13C = 2;
                else
                    p->unk13C = 3;
            }
            break;
        case 2:
            if (sub_59DD0(p->prop->obj))
                p->unk13C = 3;
            break;
        case 3:
            p->unk13C = 4;
            play = 2;
            blend = dword_5210F0[item->unk28[1]].flags & 1 ? 0.0f : 0.333f;
            break;
        case 4:
            if (dword_75FCF4[player] == 2) {
                p->unk130 = 2;
                p->unk138 = 1;
            } else if (animSlotIsFinished(p->prop->obj)) {
                p->unk13C = 5;
                play = 3;
                blend = 0.333f;
            } else if (chosen) {
                p->unk130 = 2;
                p->unk138 = 3;
                sub_46570(&p->prop->sound22C, 1.5f, 0.15f, 0);
            }
            break;
        case 5:
            if (dword_75FCF4[player] == 2) {
                p->unk130 = 2;
                p->unk138 = 1;
            }
            break;
        }
    }
    switch (p->unk130) {
    case 2:
        if (p->unk128 <= 1.0f)
            p->unk128 += ELAPSED();
        if (p->unk128 > 1.0f) {
            p->unk128 = 1.0f;
            p->unk130 = 4;
            switch (p->unk138) {
            case 1:
                p->unk13C = 1;
                play = 1;
                blend = 0.0f;
                break;
            case 3:
                p->unk13C = 5;
                play = 3;
                blend = 0.0f;
                break;
            }
            p->unk138 = 0;
        }
        break;
    case 4:
        if (p->unk128 >= 0.0f)
            p->unk128 -= ELAPSED();
        if (p->unk128 < 0.0f) {
            p->unk128 = 0.0f;
            p->unk130 = 1;
        }
        break;
    }
    switch (p->unk134) {
    case 0:
        if (menu->state == 3) {
            p->unk12C = 0.0f;
            p->unk134 = 1;
        }
        break;
    case 2:
        if (p->unk12C <= 1.0f)
            p->unk12C += ELAPSED();
        if (p->unk12C > 1.0f) {
            p->unk12C = 1.0f;
            p->unk134 = 3;
        }
        break;
    case 4:
        if (p->unk12C >= 0.0f)
            p->unk12C -= ELAPSED();
        if (p->unk12C < 0.0f) {
            p->unk12C = 0.0f;
            p->unk134 = 1;
        }
        break;
    }
    if (dword_75FCF4[player] == 2 && (padGetButtons(player) & 0x10)) {
        if (p->unk120 == 1 || p->unk120 == 4)
            p->unk120 = 2;
        else if (p->unk120 == 3 || p->unk120 == 2)
            p->unk120 = 4;
    }
    switch (p->unk120) {
    case 2:
        if (p->bars <= 1.0f)
            p->bars += ELAPSED();
        if (p->bars > 1.0f) {
            p->bars = 1.0f;
            p->unk120 = 3;
        }
        break;
    case 4:
        if (p->bars >= 0.0f)
            p->bars -= ELAPSED();
        if (p->bars < 0.0f) {
            p->bars = 0.0f;
            p->unk120 = 1;
        }
        break;
    }
    if (sub_2C4370(player) && play) {
        MpItem *item = sub_2BE590(p->chr, p->variant);
        ChrPose *pose = &dword_5210F0[item->unk28[1]];
        Prop *prop = p->prop;

        switch (play) {
        case 1:
            sub_46570(&prop->sound22C, 1.5f, 0.15f, 0);
            sub_5F460(prop, pose->anim[0], blend, 1.0f);
            sub_46CB0(p->sound, 0, 1);
            break;
        case 2:
            sub_5F460(prop, pose->anim[1], blend, 1.0f);
            prop->sound22C = sub_46D80(p->sound, 0.0f, 1.0f, 1.5f, 0, 1);
            break;
        case 3:
            sub_5F460(prop, pose->anim[2], blend, 1.0f);
            break;
        }
        if (pose->weapon != -1) {
            WeaponPose *weapon = &unk_521888[pose->weapon];
            Prop *held = p->weapon;

            switch (play) {
            case 1:
                sub_5F460(held, weapon->anim[0], blend, 1.0f);
                break;
            case 2:
                sub_5F460(held, weapon->anim[1], blend, 1.0f);
                break;
            case 3:
                sub_5F460(held, weapon->anim[2], blend, 1.0f);
                break;
            }
        }
    }
    sub_2D4AB0(menu->player);
}

/* what one of the game types of the profile asks for, with a button that starts it
   FORM UNCERTAIN: height has a value before gap is set, and nothing reads it. Shown: in gap + height gap is loaded first and height added to it (0x2D606B, 0x2D6080);
   our compiler puts the one of the two first that is first set later. That it was a start value of 0 is a guess; height as the counter of a loop that clears box gives the same bytes.
   A start value for lines, or one or two unread ints in front of gap, do not */
void sub_2D5F40(Menu *menu)
{
    ModeDef *def = gameModeGetDef(frontVars.challenge);
    float box[4];
    int gap, height = 0, lines, flags;

    box[0] = 0.0f;
    box[1] = 0.0f;
    box[2] = 0.0f;
    box[3] = 0.0f;
    gap = (int)(dword_7BA030 * 25.0f);
    flags = onlineIsLive() ? 0 : 0x8000000;
    lines = sub_22D7C0(def, menu, 0, box, 0, 0);
    sub_75B70(flags | 0x4000A100, sub_3D7B0(frontVars.kind == 7 ? 874 : 1071), 85.0f, 0, 0);
    height = (int)(((float)lines + 10.0f) * dword_7BA030);
    menu->unk218 = 1;
    menu->unk1BC = sub_2D5F10;
    sub_71BE0(1, 1.0f, 0.0f);
    sub_79D60(sub_3D7B0(def->nameId), -1, 0x22204, 6.0f, 0, 0);
    sub_795F0();
    sub_79710(0);
    if (sub_22D790(def)) {
        sub_780E0(37.0f - ((float)(gap + height) + dword_7BB1E8->style->unk30 + dword_7BB1E8->style->unk2C), 0);
    } else {
        sub_780E0(37.0f, 0);
    }
    sub_79D60(sub_3D7B0(def->unk02), -1, 0x20D04, 3.0f, 0, 0);
    sub_781A0();
    if (sub_22D790(def)) {
        sub_79D60(sub_3D7B0(1209), -1, 0x20204, (float)gap, 0, 0);
        sub_795F0();
        sub_79710(0);
        sub_793E0(1, (float)height, sub_2C9A20);
    }
    sub_79710(0);
    sub_793E0(1, 22.0f, sub_2C95F0);
    sub_771D0(dword_7BB1E8);
    if (onlineIsLive())
        sub_74A00(2, sub_3D7B0(7296), 0, 0);
}

/* the screens before and behind a game */
extern int   dword_789E80[122];             /* the screen the front end starts with: shorter than a Menu, other variables follow */
extern MenuDef off_4E92C4[1], off_4E97E4[1], off_4E9944[1], off_4E98B4[1], off_4E9574[1], off_4E99C4[1], off_4E99D4[1], off_5238E0[1], off_5238F0[1], off_523900[1];
int   sub_2CB1E0(void), sub_2CB550(void), sub_3533E0(void);
void *sub_2D28F0(void);
void  sub_2FE200(void), sub_1979F0(void), sub_2DB420(int a), sub_81470(void), sub_3AAC0(int a), sub_2D9650(void), sub_C6390(int a);

/* the menus begin: after a game with the screen that led to it */
void sub_2D6E10(void)
{
    void *screen = 0;

    dword_7BA16C = 1;
    dword_75FCBC = 0;
    sub_3567F0(dword_5236C4);
    sub_70DB0(0);
    sub_74F70();
    if (dword_79094C == 101) {
        sub_2D2780();
        if (!g_mapData)
            sub_2FE200();
        sub_32A860();
        if (onlineIsLive() && frontVars.back != 8)
            memset(g_mapData, 0, 0x7FE0);
    }
    sub_2D9650();
    sub_1979F0();
    sub_2DB420(0);
    dword_7613EC = 0;
    dword_761404 = 1;
    menuStyleSelect(0);
    dword_7613E4 = sub_79D20(0, (int)dword_789E80, 0);
    debugNull();
    sub_81470();
    textSetFont(21);
    *(short *)&frontVars.changed = 0;
    dword_760048 = 0;
    if (dword_79094C != 102)
        dword_75FB4C = 0.0f;
    blockInitPool(0, 4, 0xB4000);
    memset(dword_78A140, 0, 4 * sizeof(dword_78A140[0]));
    memset(&dword_7B6930, 0, sizeof(dword_7B6930));
    dword_7B6930.yaw[0] = 0.43931f;
    dword_7B6930.yaw[1] = 2.988966f;
    dword_7B6930.yaw[2] = 0.0f;
    dword_7B6930.pitch[0] = 3.697669f;
    dword_7B6930.pitch[1] = 4.181758f;
    dword_7B6930.pitch[2] = 0.0f;
    dword_7B6930.strength[0] = 2.0f;
    dword_7B6930.strength[1] = 2.0f;
    dword_7B6930.strength[2] = 2.0f;
    dword_7B6930.ambient.x = 0.15f;
    dword_7B6930.ambient.y = 0.2f;
    dword_7B6930.ambient.z = 0.25f;
    dword_7894FC = 0;
    dword_7B6930.colour[0].x = 1.0f;
    dword_7B6930.colour[0].y = 1.0f;
    dword_7B6930.colour[0].z = 0.7f;
    dword_7B6930.colour[1].x = 0.0f;
    dword_7B6930.colour[1].y = 0.4f;
    dword_7B6930.colour[1].z = 1.0f;
    switch (frontVars.back) {
    case 0:
    case 1:
        sub_2D74F0();
        break;
    case 7:
        if (onlineIsLive())
            sub_3AAC0(0);
    case 6:
        if (sub_2CB1E0() || sub_2CB550())
            screen = off_5238F0;
        else
            screen = sub_2D6490();
        break;
    case 5:
    case 10:
    case 14:
    case 16:
        if (onlineIsLive()) {
            screen = sub_2D28F0();
            if (!screen) {
                if (frontVars.back == 16)
                    frontVars.kind = 7;
                screen = off_4E97E4;
            }
        } else {
            screen = sub_2D6490();
        }
        break;
    case 12:
        screen = sub_2D28F0();
        if (!screen) {
            if (sub_35970()) {
                sub_35920();
                screen = off_4E9944;
            } else if (sub_3591C0()) {
                screen = off_4E98B4;
            } else if (!netIsActive()) {
                screen = off_4E9824;
            }
        }
        break;
    case 11:
    case 13:
        if (sub_3533E0())
            screen = off_4E92C4;
        else if (!netIsActive())
            screen = off_4E9574;
        else if (netIsHost())
            screen = off_4E99C4;
        else
            screen = off_4E99D4;
        break;
    case 17:
        screen = off_4E92C4;
        break;
    case 9:
        dword_78CC00.unk00 = *(int *)sub_32A5B0(g_mapData, 0xC77668);
        screen = sub_2D6490();
        break;
    case 8:
        if (onlineIsLive()) {
            screen = sub_2D28F0();
            if (!screen)
                screen = off_4E9824;
            frontVars.kind = 12;
        } else {
            screen = sub_2D6490();
        }
        break;
    case 2:
        screen = off_524598;
        break;
    case 3:
    case 4:
        if (dword_79094C == 106)
            screen = sub_2CB550() ? off_523900 : off_5236DC;
        else
            screen = sub_2CB550() ? off_5238F0 : off_5238E0;
        break;
    case 15:
        screen = sub_2D6490();
        break;
    }
    if (screen && !sub_193BB0(dword_7613E4, screen))
        sub_79B70(dword_7613E4, screen);
    frontVars.waveTime = 0.0f;
    frontVars.idle = dword_4E8CEC * 45;
    sub_C6390(8);
}

extern int off_524478[];
void sub_2CD1D0(int player);

/* end-of-game list of newly unlocked things: the unlock state is recorded before the game
   and compared afterwards. At most ten lines are shown. */

extern int   dword_75FD88;                  /* first line shown */
extern int   dword_761260;
extern int   dword_75FD08[16], dword_75F8A0[], dword_761268[70], dword_75FC50[10], dword_76002C[7], dword_75FCC0[13];
extern int   dword_78AEC0[10], dword_78AE80[10];    /* caption and name of each line */
extern float dword_7613F4;


int sub_2CB1E0(void)
{
    return sub_69930(0, frontVars.challenge)->value > dword_761260;
}

void sub_2CB210(void)
{
    int i;

    dword_75FD88 = 0;
    dword_761260 = sub_69930(0, frontVars.challenge)->value;
    for (i = 0; i < 16; i++)
        dword_75FD08[i] = sub_1CD9F0(i);
    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++)
        dword_75F8A0[i] = sub_1CD980(unk_521A18[i].id, unk_521A18[i].group);
    for (i = 0; i < 70; i++)
        dword_761268[i] = sub_1CD9D0(i);
    for (i = 0; i < 10; i++)
        dword_75FC50[i] = sub_1CD2A0(i + 1);
    for (i = 0; i < 7; i++)
        dword_76002C[i] = sub_1CDA20(i);
    for (i = 0; i < 13; i++)
        dword_75FCC0[i] = sub_1CD940(i);
}

int sub_2CB300(int line)
{
    int i, count = 0;

    for (i = 0; i < 16; i++) {
        if (dword_75FD08[i] != sub_1CD9F0(i) && line < 10) {
            dword_78AEC0[line] = 3727;
            dword_78AE80[line] = dword_4D2388[i].name;
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB360(int line)
{
    int i, count = 0;

    for (i = 0; i < 10; i++) {
        if (dword_75FC50[i] != sub_1CD2A0(i + 1) && line < 10) {
            dword_78AEC0[line] = 3730;
            dword_78AE80[line] = word_53EBCC[i];
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB3C0(int line)
{
    int i, count = 0;

    for (i = 0; i < sizeof(unk_521A18) / sizeof(unk_521A18[0]); i++) {
        if (dword_75F8A0[i] != sub_1CD980(unk_521A18[i].id, unk_521A18[i].group) && line < 10) {
            dword_78AEC0[line] = 3728;
            dword_78AE80[line] = sub_2BE300(i);
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB430(int line)
{
    int i, count = 0;

    for (i = 0; i < 7; i++) {
        if (dword_76002C[i] != sub_1CDA20(i) && line < 10) {
            dword_78AEC0[line] = 3729;
            dword_78AE80[line] = sub_22E070(i)->nameId;
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB490(int line)
{
    int i, count = 0;

    for (i = 0; i < 13; i++) {
        if (dword_75FCC0[i] != sub_1CD940(i) && line < 10) {
            dword_78AEC0[line] = 3726;
            dword_78AE80[line] = dword_4FCC80[i].nameId;
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB4F0(int line)
{
    int i, count = 0;

    for (i = 0; i < 70; i++) {
        if (dword_761268[i] != sub_1CD9D0(i) && line < 10) {
            dword_78AEC0[line] = 6662;
            dword_78AE80[line] = dword_4FB190[i].name;
            line++;
            count++;
        }
    }
    return count;
}

int sub_2CB550(void)
{
    int count = sub_2CB300(0);

    count += sub_2CB360(count);
    count += sub_2CB3C0(count);
    count += sub_2CB430(count);
    count += sub_2CB490(count);
    count += sub_2CB4F0(count);
    return count;
}

/* next three lines, or leave */
void sub_2CBAF0(Menu *menu)
{
    dword_75FD88 += 3;
    if (dword_75FD88 >= sub_2CB550())
        sub_79B70(dword_7613E4, off_5236DC);
    else
        sub_78980(menu);
}

void sub_2CBB60(Menu *menu)
{
    dword_7613F4 += dword_4E7948 * (1.0f / dword_4E8CEC);
    if (dword_7613F4 > 5.0f)
        sub_2CBAF0(menu);
}

/* screen: what was unlocked, three lines at a time */
void sub_2CBBA0(Menu *menu)
{
    int count = sub_2CB550();
    int i;

    dword_7613F4 = 0.0f;
    sub_75B70(0x100000, sub_3D7B0(5739), 54.6f, sub_2CBAF0, 0);
    menu->unk218 = 1;
    sub_71C50(0x10C04);
    sub_795B0(3.0f);
    for (i = 0; i < 3; i++) {
        if (dword_75FD88 + i < count) {
            sub_79D60(sub_3D7B0(dword_78AEC0[dword_75FD88 + i]), -1, 0x22000, 0.5f, 0, 0);
            sub_79D60(sub_3D7B0(dword_78AE80[dword_75FD88 + i]), -1, 0x20000, 0.5f, 0, 0);
            sub_795B0(0.5f);
        }
    }
    sub_795B0(3.0f);
    sub_771D0(dword_7BB1E8);
    sub_70F50(menu, 0.0f, 0.6f, 0.25f, 0.25f);
}

void sub_2D6550(Menu *menu)
{
    dword_75FD88 += 3;
    if (dword_75FD88 >= sub_2CB550())
        sub_79B70(dword_7613E4, sub_2D6490());
    else
        sub_78980(menu);
}

/* what a challenge or a game has unlocked, with the medal of the challenge */
void sub_2D65C0(Menu *menu)
{
    int count = sub_2CB550();
    int i;

    sub_75B70(0x100000, sub_3D7B0((count != 0) + 5738), 54.6f, sub_2D6550, 0);
    menu->unk218 = 1;
    sub_71C50(0x10C04);
    if (frontVars.back == 4) {
        sub_795B0(3.0f);
    } else {
        ModeDef *def = gameModeGetDef(frontVars.challenge);

        sub_71BE0(1, 1.0f, 1.0f);
        sub_79D60(sub_3D7B0(def->nameId), -1, 0x2000, 1.0f, 0, 0);
        sub_793E0(0, 6.0f, sub_2CB590);
        if (count)
            sub_78540();
    }
    for (i = 0; i < 3; i++) {
        if (dword_75FD88 + i < count) {
            sub_79D60(sub_3D7B0(dword_78AEC0[dword_75FD88 + i]), -1, 0x22000, 0.5f, 0, 0);
            sub_79D60(sub_3D7B0(dword_78AE80[dword_75FD88 + i]), -1, 0x20000, 0.5f, 0, 0);
            sub_795B0(0.5f);
        }
    }
    if (frontVars.back == 4)
        sub_795B0(3.0f);
    sub_74A00(0, sub_3D7B0(856), 0, 0);
    if (frontVars.back != 4) {
        sub_772E0(dword_7BB1E8, 40.0f);
        sub_77190(dword_7BB1E8);
    } else {
        sub_771D0(dword_7BB1E8);
    }
    if (dword_79094C != 102) {
        if (dword_760048) {
            propFree(dword_760048);
            dword_760048 = 0;
        }
        dword_75FB4C = 0.0f;
    }
    sub_70F20(menu, sub_2BFBF0);
}

void sub_2D67F0(Menu *menu)
{
    sub_2CD1D0(frontVars.profile);
    sub_79B70(dword_7613E4, off_524478);
}
