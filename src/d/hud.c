/* The HUD of each player: messages, marks, bars, the pictures drawn over the view, the weapon view and the lists of button hints (0x12C7B0-0x14FF20).
   0x177C bytes for each player at 0x7A6160. */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "maths.h"
#include "projectile.h"
#include "actors.h"
#include "hud.h"
#include "game.h"
#include "texture.h"
#include "draw.h"
#include "effects.h"
#include "text.h"
#include "sound.h"
#include "sqrt.h"
#include "physics.h"
#include "level.h"
#include "net.h"
#include "system.h"
#include "weapons.h"
#include "model.h"
#include "racestate.h"
#include "random.h"
#include "uicalls.h"
#include "cpu.h"
#include "paths.h"
#include "scenes.h"
#include "icons.h"
#include "loading.h"
#include "spawn.h"
#include "nearby.h"
#include "panels.h"
#include "menu.h"
#include "sections.h"
#include "chrcalls.h"
#include "drawcalls.h"
#include "rules.h"
#include "drawstate.h"
#include "matchvars.h"
#include "animcalls.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "screen.h"
#include "modes.h"
#include "profile.h"
#include "propcalls.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define SINE_INDEX(angle) ((int)((angle) * 325.94931f + 0.5f))
#define TICK ((1.0f / (float)dword_4E8CEC) * dword_4E794C)
#define SCREEN_MIDDLE() (((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) >> 1) + dword_7E71C8->x0 + dword_7A6140)
#define SCREEN_CENTRE() (((dword_7E71C8->y1 - dword_7E71C8->y0 - dword_7A614C - dword_7A6144) >> 1) + dword_7E71C8->y0 + dword_7A6144)
#define WIDE() (sub_3C420() ? 1.333f : 1.0f)
#define USED_UP() (1.0f - (!prop ? part : prop->health / prop->maxHealth))
#define CLAMP_UNIT(x) MAX(0.0f, MIN(x, 1.0f))
#define SQUARE(a) ((a) * (a))
#define ROOT(a) ((float)sqrt(a))
#define SWAP_COLOUR(c) ((((c) >> 16 | ((c) & 0xFF0000)) >> 8) | ((((c) & 0xFF00) | (c) << 16) << 8))
/* where the hints of a player start, in their part of the screen */
#define HUD_LIST_PLACE(list, player) \
    sub_147180(list, \
               (int)((float)(dword_7E71C8->x0 + dword_7A6140) + (dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140) * dword_4E68F4 * 0.05f), \
               (int)((float)(dword_7E71C8->y0 + (player == 0 ? 0 : dword_4E8CF4 / 2) + dword_7A6144) + dword_4E68F8 * 32.0f), 200, player)
#define SLIDE(m) (*(float *)&(m)->unk14C)       /* seconds for coming in and for going out; a float */
#define SCREEN_WIDTH() (dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140)
/* the middle of a part of the screen, between its edges */
#define SCREEN_MIDDLE_X() (SCREEN_WIDTH() * 0.5f + (dword_7E71C8->x0 + dword_7A6140))
/* height of the bar at the top of a part of the screen (guess) */
#define TOP_BAR() (sub_1CDAE0() > 1 ? (int)((dword_7490A4 / 2 + 6) * dword_4E68F8) : 0)
/* where the current player aims on the screen */
#define SIGHT_X() ((float)(dword_7E71C8->x0 - (int)((int)(dword_7E71C8->halfWidth * -0.8f) * dword_7B0C7C->unkF6C) + dword_7E71C8->halfWidth))
#define SIGHT_Y() ((float)(dword_7E71C8->y0 - (int)((int)(dword_7E71C8->halfHeight * -0.8f) * dword_7B0C7C->unkF70) + dword_7E71C8->halfHeight))
#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 512) & 0x7FF]
#define TEXTURE(t) (g_texTable->info[t])
#define AMMO_LOOKS(ammo) (dword_4EA3F8[ammo].looks)
#define LINE_HEIGHT() ((int)((sub_1CDAE0() <= 2 ? 28 : 16) * dword_4E68F8))

typedef struct SightDef {   /* 28 bytes, one for each weapon */
    void (*update)(Hud *hud);   /* 0x00 once a tick */
    void (*draw)(Hud *hud, float x, float y);       /* 0x04 over the view */
    void (*drawAim)(Hud *hud, float x, float y);    /* 0x08 where he aims */
    int   texture;          /* 0x0C -1 none */
    float size;             /* 0x10 */
    int   colour;           /* 0x14 */
    int   filter;           /* 0x18 */
} SightDef;

typedef struct SpinSlot { float a, b, c; int d; } SpinSlot;

typedef struct HudItem {
    int id;                 /* text id, -1 = unused */
    int a, b;
    int link[3];
    int numLinks;           /* 0x18 */
} HudItem;                  /* 0x1C */

typedef struct HudList {
    HudItem items[8];
    int   count;            /* 0xE0 */
    int   x, y, width;      /* 0xE4 */
    int   unkF0;
    int   unkF4;
    int   unkF8;
    float unkFC, unk100, unk104;
    float unk108[3];        /* 0x108 copied from the player */
} HudList;                  /* 0x114 */

typedef struct {
    short points;
    short ticks;
    Vec3  pos;
    float age;
} Points;

typedef struct {            /* a round on its way out of the picture, 40 bytes; 8 for each player */
    float left, time;       /* 00 seconds */
    float moveX, moveY;     /* 08 */
    int   x, y;             /* 10 */
    int   width, height;    /* 18 */
    int   texture;          /* 20 */
    int   part;             /* 24 how much of the texture is one round */
} FlyingRound;

/* health of a prop as the HUD shows it (Prop.unk268, sub_13A2C0), 0x144 bytes; "message" is an old guess. State of 20 steps, filled by
   sub_12C830. Was also PartState. */
typedef struct Message {
    int   healthy[20];          /* 000 health of the prop is above a limit */
    int   shielded[20];         /* 050 the same for the armour of a character */
    float unk0A0[20], unk0F0[20];
    float unk140;
} Message;

typedef struct { int texture; int flags; } AmmoBox;     /* by AmmoLook.kind; flags: 1 the rounds, 2 the clip as a number */

extern AmmoBox dword_4E7348[];                  /* from kind 10 on */
int sub_1B6C50(Gun *gun, HeldGun *held);
int sub_22DC60(int *times, int count);
void sub_12FF90(float x0, float y0, float x1, float y1, float bar, float bar2, float fade, float, float alpha, int, int, int);
void sub_12CC70(float x0, float y0, float x1, float y1, float alpha, int);
extern int dword_4E72E0[13][2];
extern int dword_7490AC[14];  /* limit for each type of message */
extern struct { float angle, time; } flt_7A5DA0[];
extern int dword_7A6140, dword_7A6144, dword_7A6148;  /* margins of the HUD on the screen */
extern float dword_4E68F4, dword_4E68F8;  /* scale of the HUD */
extern int dword_4E7278;         /* a font */
extern int dword_4E727C[5], dword_4E7290[5], dword_4E72A4[5], dword_4E72B8[5], dword_4E72CC[5];     /* fonts by the number of views, five for each use */
char *sub_406A0(char *text, int n);
extern int dword_7A5D90[4];
extern int dword_4E73A8[18];
void sub_14B3E0(int *, float);
extern int dword_7A614C;
PlayerView *sub_22C340(void);
extern int dword_4C0A48[7612];              /* by text id, all 3463 + 4149 of a/gametext.c: the id of another text, 0 for most */
extern int dword_4E7390[3], dword_4E739C[3];
extern int dword_7490A4;
extern int dword_6B7AAC;
void sub_389B0();                       /* empty; called with and without an argument */
extern float flt_745198;
void sub_138590(void);
void sub_141120(void);
void sub_13A400(Chr *chr, int a, int b, int c);
void sub_13F410(float level);
void sub_13FC50(void);
void sub_13FF70(void);
void sub_144B50(void);
int sub_D0160(Player *player, Prop *prop);
void sub_344EA0(void);
void sub_349570(void);
void sub_344B10(void);
extern float dword_4E68F0, flt_745930, flt_747850, flt_7A6150;
extern float dword_748000[4];
extern int g_numMessages, dword_4E7274;
extern float flt_747854[10];
extern void *dword_7451A0[], *dword_746EBC[];
extern SightDef unk_4E6900[41];
int sub_22DE00(void);
int sub_22DE90(void);
void sub_22DFA0(Vec3 *pos, float *heading, int unused);
int sub_221C40(void);
void sub_134EA0(void);
void sub_349730(void);
void sub_344BF0(void);
extern int dword_74519C;  /* path node of the goal, -1 none */
extern float dword_4E73F0[5];  /* weight of the next nodes for the direction of the arrow */
void sub_130700(float x0, float y0, float x1, float y1, float bar, float bar2, float fade, float alpha, int, char *text, int picture, int);
float sub_251800(void);
int sub_338400(void);
void sub_12F230(unsigned int colour);
int sub_133AB0(void);
int sub_22DF30(int **p);
int sub_143D20(Hud *hud);
void sub_1446E0(void);
void sub_141E30(void);
void sub_34BAE0(void);
void sub_13C560(void);
float sub_20C8D0(void);
int sub_1B6740(Gun *gun);
extern int dword_4D1934, dword_749100;
extern int dword_749104;  /* ticks, for a text that blinks */
int sub_12E3F0(float x, float y, char *label, char *value, float alpha, int digits, unsigned int colour);
int sub_231510(void);
int sub_22B950(void);
int sub_22B960(void);
int sub_22BDC0(void);
int sub_3383F0(void);
float sub_B7EB0(KeyedProp *k);
extern SpinSlot dword_746ED0[4][18];
HudList dword_7A5940[4];
extern unsigned char byte_7BA034;
void sub_2147E0(void);
void sub_344E20(void);
void sub_338410(int *numRight, int *numLeft, char (*left)[32], char (*right)[32], int *times, int *points);
int sub_33EC80(int i);
int sub_33ECA0(int i);
extern int dword_7E71D0, dword_7E71DC;  /* the middle of the screen */
extern Message g_messages[17];
extern int dword_6D6130;
typedef struct BarPiece {       /* a piece of the curved bars at the sides of the view; the last one is the end of the piece before it */
    float limit;                /* share of the full health or armour from which on it is lit */
    float y;                    /* where it begins, 0 above, 1 below */
    int   red, green, blue;
} BarPiece;
extern BarPiece dword_4E6D80[21], dword_4E6F28[21];         /* of the health and of the armour */

/* a needle: its goal is kept in 0-1, the level goes there */
#define NEEDLE(hud, i, up, down) \
    if (hud->needleGoal[i] < 0.0f) \
        hud->needleGoal[i] = 0.0f; \
    if (hud->needleGoal[i] > 1.0f) \
        hud->needleGoal[i] = 1.0f; \
    if (hud->needleGoal[i] > hud->needle[i]) { \
        hud->needle[i] += dword_4E794C * (up); \
        if (hud->needle[i] > hud->needleGoal[i]) \
            hud->needle[i] = hud->needleGoal[i]; \
    } else if (hud->needle[i] > hud->needleGoal[i]) { \
        hud->needle[i] -= dword_4E794C * (down); \
        if (hud->needleGoal[i] > hud->needle[i]) \
            hud->needle[i] = hud->needleGoal[i]; \
    }
extern int dword_7DE3E0;
typedef struct { unsigned short unk00, first, second; } SideTexts;      /* texts of both sides (guess) */
void sub_13E430(int x, int y, int width, int height, float alpha);
void sub_13DD40(int x, int y, int width, int height, float alpha);
void sub_13E090(int x, int y, int width, int height, float alpha);
void sub_13E760(int x, int y, int width, int height, float alpha);
void sub_13EA80(int x, int y, int width, int height, float alpha);
void sub_13ECC0(int x, int y, int width, int height, float alpha);
void sub_131090(float x0, float y0, float x1, float y1, float alpha);
int sub_2273E0(int objective);
int sub_142D10(Vec3 *pos, Prop *prop, int texture, unsigned int colour, float size, float age, int fresh);
#define PART_WIDTH() (dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140)
#define PART_HEIGHT() (dword_7E71C8->y1 - dword_7E71C8->y0 - dword_7A6144 - dword_7A614C)
/* left and upper edge of the part of the screen (the names are ours) */
#define PART_LEFT() ((float)(dword_7E71C8->x0 + dword_7A6140))
#define PART_TOP() ((float)(dword_7E71C8->y0 + dword_7A6144))
/* a place in the part of the screen, in percent */
#define PART_X(p) ((float)PART_WIDTH() * (p) * 0.01f + (float)(dword_7E71C8->x0 + dword_7A6140))
#define PART_Y(p) ((float)PART_HEIGHT() * (p) * 0.01f + (float)(dword_7E71C8->y0 + dword_7A6144))
#define MOST_WEAPONS() (sub_1CDAE0() != 1 ? 20 : 10)      /* in the row of weapons, two lines */
extern int dword_6F11A8;

static int dword_7451B0[480];
static float flt_747880[480];
static int dword_748010[480];
static float dword_748790[480];
static Points word_748F10[20];
static FlyingRound dword_747350[4][8];
static int dword_7490A8;
static Prop *dword_7490E4;
static int dword_7490E8;
static float dword_7490EC;
static int dword_7490F0;
static int dword_7490F4;
static int dword_7490FC;        /* ticks, for a text that blinks */
static unsigned char byte_749108;
static int dword_74910C;
static int dword_749110;
static int dword_749114;
static int dword_749118;
static int dword_74911C;
static int dword_749120;
static int dword_749124;
static int dword_749128;
static int dword_74912C;
static int dword_749130;
static int dword_749134;
static int dword_749138;
static int dword_74913C;
static int dword_749140;
static int dword_749144;

void sub_1358A0(float x, float y);
static int sub_148830(void);

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float squareSum(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

static __inline void advance(float *time, float seconds)
{
    *time += seconds;
}

static __inline float signOf(float x)
{
    int bits = (*(int *)&x & 0x80000000) | 0x3F800000;
    return *(float *)&bits;
}

static __inline float clampFloat(float x, float lo, float hi)
{
    if (!(x > hi) && lo > x)
        return lo;
    return x > hi ? hi : x;
}

/* smaller in the quarter views and the lower halves of a split screen (guess) */
__inline float splitScale(void)
{
    int views = sub_1CDAE0();
    if (views == 4 || (views == 3 && dword_7B0C7C && dword_7B0C7C->controller > 0))
        return sub_3C420() ? 0.933f : 0.8f;
    return 1.0f;
}

static HudMessage *hudNextMessage(Hud *h)
{
    HudMessage *m = &h->messages[h->nextMessage++];
    if (h->nextMessage >= 16)
        h->nextMessage = 0;
    return m;
}

/* a time with tenths of a second; second: which of the two clocks */
__forceinline void clockLine(int *y, int second, float alpha)
{
    int   ticks = second ? sub_230630() : sub_2305B0();
    float seconds = (float)ticks / (float)dword_4E8CEC;
    int   tenths = (int)(seconds * 10.0f);
    char *text = strFormat("%02d:%02d.%01d", ticks / dword_4E8CEC / 60 % 60, ticks / dword_4E8CEC % 60, tenths % 10);
    char *label = sub_3D7B0(second ? 5713 : 5711);

    *y += sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140), (float)*y, label, text, alpha, 1, 0x7F7F7F60);
}

__forceinline void hudListTitle(HudList *list, int id)
{
    HudItem *item = &list->items[list->count];
    item->id = id;
    item->a = 3;
    item->b = 1;
    list->count++;
}

__forceinline void hudListLine(HudList *list, int id)
{
    HudItem *item = &list->items[list->count];
    item->id = id;
    item->a = 18;
    item->b = 0;
    list->count++;
}

__forceinline void hudListButton(HudList *list, int id, int link)
{
    HudItem *item = &list->items[list->count];
    item->id = id;
    item->a = 18;
    item->b = 0;
    item = &list->items[list->count];
    item->link[0] = link;
    item->numLinks = -1;
    list->count++;
}

__forceinline void hudListLink(HudList *list, int link)
{
    HudItem *item = &list->items[list->count];
    item->link[item->numLinks] = link;
    item->numLinks++;
}

__forceinline void hudListText(HudList *list, int id)
{
    HudItem *item = &list->items[list->count];
    item->id = id;
    item->a = 18;
    item->b = 0;
}

__forceinline void hudListHeading(HudList *list, int id)
{
    HudItem *item = &list->items[list->count];
    item->id = id;
    item->a = 18;
    item->b = 1;
    list->count++;
}

/* name of a button with a text behind it; the order depends on the language */
__forceinline void buttonFormat(char *out, char *glyph, char *name, char *text)
{
    if (!text)
        text = "";
    if (g_language == 0)
        sprintf(out, "%s %s %s", name, glyph, text);
    else if (g_language == 2)
        sprintf(out, "%s %s - %s", glyph, name, text);
    else
        sprintf(out, "%s %s   %s", glyph, name, text);
}

/* the sight in the middle of a view */
__forceinline void drawSight(int cx, int cy)
{
    int   texture = texGetId(281);
    int   colour = dword_4E739C[2];

    sub_19D70(dword_4E7390[2]);
    sub_1ED50(texture);
    sub_1B7B0((float)cx - 11.0f, (float)cy - 11.0f, dword_4E68F4 * 11.0f + (float)cx, dword_4E68F8 * 11.0f + (float)cy, 0, 0,
              g_texTable->info[texture].width * 16, g_texTable->info[texture].height * 16, colour);
    sub_1358A0((float)cx, (float)cy);
}

/* the same text comes in from both sides and goes out again */
__forceinline void slideText(HudMessage *m, unsigned int colour, unsigned int shadow)
{
    int   w, h, x, y, start;
    float t;
    char *text = m->text;

    textSizeInt(&w, &h, text);
    x = ((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) >> 1) - (w >> 1) + dword_7E71C8->x0 + dword_7A6140;
    y = sub_148830();
    if (SLIDE(m) > m->time)
        t = m->time / SLIDE(m) * 0.5f;
    else if (m->time >= SLIDE(m) + m->unk148)
        t = ((m->time - (SLIDE(m) + m->unk148)) / SLIDE(m) + 1.0f) * 0.5f;
    else
        t = 0.5f;
    start = dword_7E71C8->x0 - dword_7E71C8->x1 + dword_7A6148 + dword_7A6140 + x;
    sub_41E30((float)(int)((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) * t * 2.0f + (float)start),
              (float)y, text, colour, shadow);
    start = dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148 + x;
    sub_41E30((float)(int)((float)start - (dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) * t * 2.0f), (float)y, text, colour, shadow);
}

/* an eighth of the brightness, the same alpha */
__forceinline unsigned int darkColour(unsigned int colour)
{
    unsigned char *b = (unsigned char *)&colour;
    return ((b[2] * 32 << 8) & 0xFF0000) | (b[1] * 32 & 0xFF00) | ((colour >> 24) * 32 << 16 & 0xFF000000) | (colour & 0xFF);
}

__forceinline void countMessage(HudMessage *m, int *counts)
{
    if (m->time >= 0.0f && m->type != 8)
        counts[m->type] += m->count;
}

__inline int teamGame(void)
{
    switch (byte_7DE455) {
    case 1:
    case 2:
    case 3:
    case 6:
        return 1;
    }
    switch (byte_7DE456) {
    case 5:
    case 6:
    case 7:
    case 9:
    case 11:
    case 12:
    case 15:
    case 18:
        return 1;
    }
    return 0;
}

/* the first target of the player, -1 none, and its mark of kind 3 */
__forceinline int aimedAt(AimPoint **found)
{
    int i, k;

    for (i = 0; i < 6; i++)
        if (dword_7B0C7C->side[i].prop) {
            for (k = 0; k < dword_7B0C7C->side[i].count; k++) {
                AimPoint *p = &dword_7B0C7C->side[i].item[k];
                if (p->kind == 3) {
                    *found = p;
                    break;
                }
            }
            return i;
        }
    return -1;
}

/* how much of the texts is seen: less while the big display comes in (Hud.raised) */
static __inline float sub_12C7B0(void)
{
    float alpha = 1.0f;
    Hud  *hud = &g_huds[dword_7B0C7C->controller];

    if (hud->raised) {
        float level = hud->unk1758 * 2.0f;
        alpha = 1.0f - MIN(level, 1.0f);
    }
    return alpha;
}

Message *messageAlloc(void)
{
    if (g_numMessages < 17)
        return &g_messages[g_numMessages++];
    return 0;
}

void sub_12C830(Message *s, Prop *prop)
{
    int i;

    s->unk140 = 0.0f;
    for (i = 0; i < 20; i++) {
        s->healthy[i] = prop->health >= dword_4E6D80[i].limit * prop->maxHealth;
        s->unk0A0[i] = 0.0f;
        s->shielded[i] = 0;
        s->unk0F0[i] = 0.0f;
        if (prop->kind == 8)
            s->shielded[i] = prop->chr->armour >= dword_4E6F28[i].limit * prop->chr->maxArmour;
    }
}

/* text of a controller button with its symbol */
void sub_12C8D0(int right, int button, char *text, char *dst)
{
    char *side = right ? sub_3D7B0(5644) : sub_3D7B0(5645);
    char *symbol = "";

    if (!text)
        text = symbol;
    switch (button) {
    case 0: symbol = right ? "\013P" : "\013R"; break;
    case 1: symbol = right ? "\013Q" : "\013S"; break;
    case 2: symbol = right ? "\013L" : "\013M"; break;
    case 3: symbol = right ? "\013D" : "\013E"; break;
    }
    if (g_language == 0)
        sprintf(dst, "%s %s %s", side, symbol, text);
    else if (g_language == 2)
        sprintf(dst, "%s %s - %s", symbol, side, text);
    else
        sprintf(dst, "%s %s   %s", symbol, side, text);
}

static void sub_12C9C0(int button, char *text, char *out)
{
    char name[52];

    if (!text)
        text = "";
    switch (button) {
    case 0x1000:
        buttonFormat(out, "\vL", sub_3D7B0(5644), text);
        break;
    case 0x2000:
        buttonFormat(out, "\vM", sub_3D7B0(5645), text);
        break;
    default:
        sub_42D10(button, name);
        sprintf(out, "%s %s", name, text);
        break;
    }
}

int sub_12CAD0(void)
{
    if (sub_64CD0() && dword_7B0C7C && dword_7B0C7C->controller >= 0) {
        int shown = 1;
        if (byte_7DE455 == 10 && g_numPlayers > 1) {
            shown = g_players && g_players[1].view && (g_players[1].view->flags & 1);
            if (dword_7B0C7C->controller == 0)
                return !shown;
            return shown != 0;
        }
        return shown;
    }
    return 0;
}

int sub_12CB40(void)
{
    Stage *level;
    switch (dword_79094C) {
    case 53:
    case 68:
    case 77:
    case 80:
        return 1;
    case 100:
        level = stageGetCurrent();
        if (level && level->setA == 64)
            return 1;
        break;
    }
    return 0;
}

/* colour of a sight with this alpha */
static int sub_12CBB0(int alpha)
{
    int own = 0;

    if (dword_7B0C7C && dword_7B0C7C->controller >= 0) {
        int weapon = g_huds[dword_7B0C7C->controller].weapon;
        if (weapon >= 5 && weapon <= 6)
            own = 1;
    }
    if (sub_12CB40() && !own)
        return (unsigned char)(unsigned int)MIN(alpha * 1.5f, 127.0f);
    return (alpha & 0xFF) | 0x7F7F7F00;
}

/* sub_12CBB0 with the bytes in the order of a vertex colour */
static int sub_12CC30(int alpha)
{
    return SWAP_COLOUR((unsigned int)sub_12CBB0(alpha));
}

/* the dark ground of a box. flags: 2 what is behind it is drawn over it again, out of focus (guess), 1 with another filter */
void sub_12CC70(float x0, float y0, float x1, float y1, float alpha, int flags)
{
    if (flags) {
        unsigned int a = (unsigned int)(alpha * 72.0f) & 0xFF;
        int   filter = 0, address = 0;

        int   texture = texGetId(239);
        int   u = TEXTURE(texture).width * 16;
        int   v = TEXTURE(texture).height * 16;
        float w = x1 - x0, h = y1 - y0;
 float border = MIN(MIN(h, w) * 0.5f, 32.0f);
        float left = x0 - dword_4E68F4 * 8.0f;
        float right = dword_4E68F4 * 8.0f + x1;
        float right2 = right - border;
        float top2 = border + y0;
        float left2 = left + border;
        float bottom2 = y1 - border;

        if (flags & 2) {
            filter = sub_19D70(flags & 1 ? 1 : 14);
            address = sub_1ED60(flags & 1 ? 2 : 3);
        }
        sub_1ED50(texture);
        sub_1F090((int)left, (int)y0, (int)left2, (int)top2, 0, 0, u, v, a);
        sub_1F090((int)right, (int)y0, (int)right2, (int)top2, 0, 0, u, v, a);
        sub_1F090((int)left, (int)y1, (int)left2, (int)bottom2, 0, 0, u, v, a);
        sub_1F090((int)right, (int)y1, (int)right2, (int)bottom2, 0, 0, u, v, a);
        sub_1F090((int)left2, (int)y0, (int)right2, (int)top2, u, 0, u, v, a);
        sub_1F090((int)left2, (int)y1, (int)right2, (int)bottom2, u, 0, u, v, a);
        sub_1F090((int)left, (int)top2, (int)left2, (int)bottom2, 0, v, u, v, a);
        sub_1F090((int)right, (int)top2, (int)right2, (int)bottom2, 0, v, u, v, a);
        sub_1F090((int)left2, (int)top2, (int)right2, (int)bottom2, u, v, u, v, a);
        if (flags & 2) {
            int l = (int)MAX((float)dword_7E71C8->x0, MIN(x0, (float)dword_7E71C8->x1));
            int r = (int)MAX((float)dword_7E71C8->x0, MIN(x1, (float)dword_7E71C8->x1));
            int t = (int)MAX((float)dword_7E71C8->y0, MIN(y0, (float)dword_7E71C8->y1));
            int b = (int)MAX((float)dword_7E71C8->y0, MIN(y1, (float)dword_7E71C8->y1));

            sub_19D70(6);
            sub_1ED60(address);
            sub_1ED50(-6);
            if (r > l && b > t)
                sub_204F0(l, t, r, b, l * 16, t * 16, r * 16, b * 16, 1, 3, ((int)(alpha * 32.0f) & 0xFF) | 0x80808000, 0);
            sub_19D70(filter);
        }
    }
}

/* text for a thing that is held down until it goes on, by its model */
static int sub_12D070(KeyedProp *keyed)
{
    if (dword_79094C == 100)
        return keyed->on ? 5698 : 5697;
    if (byte_7DE455 == 3)
        switch (keyed->prop->modelNum) {
        case 0xBF:
            return 4617;
        case 0x90:
            return 4620;
        case 0x8F:
            return 4619;
        case 0xC1:
            return 4616;
        case 0x4D5:
            return 4618;
        case 0xC2:
            return 4615;
        }
    return 5697;
}

/* the seconds it has to be held */
static float sub_12D0F0(KeyedProp *keyed, int *held)
{
    float seconds;

    if (dword_79094C == 100 && ((keyed->on && (keyed->flags & 0x20000)) || (!keyed->on && (keyed->flags & 0x10000))))
        seconds = sub_B7EB0(keyed);
    else
        seconds = keyed->holdOn;
    *held = seconds > 0.0f ? 1 : 0;
    return seconds;
}

/* selects the largest of five fonts in which the text fits the screen */
static int hudChooseFont(int *fonts, char *text)
{
    int i = sub_1CDAE0() - 1;
    float width;

    do {
        textSetFont(fonts[i]);
        i++;
        if (i >= 5)
            break;
        width = textWidth(text);
        /* Camera: 0x00 and 0x04 are the left and right side, 0x14 and 0x18 top and bottom, whatever the fields are called */
    } while (width > dword_7E71C8->x1 - (int)((sub_1CDAE0() == 1 ? 56 : 48) * dword_4E68F4) * 2 - dword_7A6148 - dword_7A6140 - dword_7E71C8->x0);
    return fonts[i - 1];
}

void sub_12D1E0(void)
{
    int i;

    for (i = 0; i < 14; i++)
        dword_7490AC[i] = 0;
    dword_7490AC[1] = 1;
    dword_7490AC[2] = sub_1CDAE0() <= 2 ? 3 : 1;
    dword_7490AC[3] = 1;
    dword_7490AC[4] = 1;
    dword_7490AC[11] = 1;
    dword_7490AC[5] = 1;
    dword_7490AC[13] = 1;
    dword_7490AC[6] = sub_1CDAE0() <= 2;
    dword_7490AC[7] = 1;
    dword_7490AC[8] = 1;
    dword_7490AC[9] = 1;
    dword_7490AC[10] = 1;
    dword_7490AC[12] = 1;
}

/* remove the messages of type 9 with this number */
void sub_12D2A0(int a)
{
    int i, j;

    for (i = 0; i < sub_1CDAE0(); i++)
        for (j = 0; j < 16; j++) {
            HudMessage *m = &g_huds[i].messages[j];
            if (m->type == 9 && m->unk168 == a)
                m->type = 0;
        }
}

/* a new message; the same text again while it is still there is dropped */
char *sub_12D350(int player, int kind, char *text, float seconds)
{
    HudMessage *m = 0;
    Hud *hud = &g_huds[player];

    if (player >= 0 && player < 4 && text && kind > 0 && kind < 14) {
        if (kind != 6) {
            int i;

            for (i = 15; i >= 0; i--) {
                HudMessage *old = &hud->messages[(hud->nextMessage + i) % 16];

                if (old->type == kind) {
                    if (!strcmp(old->text, text))
                        return 0;
                    break;
                }
            }
        }
        m = &hud->messages[hud->nextMessage++];
        if (hud->nextMessage >= 16)
            hud->nextMessage = 0;
        strncpy(m->text, text, sizeof(m->text));
        m->unk15C[0] = -1;
        m->unk168 = -1;
        m->unk15C[1] = -1;
        m->type = kind;
        m->unk15C[2] = 0;
        m->text[319] = 0;
        m->time = 0.0f - seconds;
        m->count = 1;
        switch (kind) {
        case 1:
            m->unk148 = 1.0f;
            m->unk150 = 2.0f;
            m->unk154 = 1.0f;
            break;
        case 2:
            m->unk148 = 1.5f;
            m->unk150 = 2.5f;
            m->unk154 = 2.0f;
            m->count = (int)sub_40F30(m->text, 0.0f);
            break;
        case 7:
            m->unk148 = sub_40650(m->text) * 0.05f + 3.0f;
            m->unk150 = m->unk148 + 1.0f;
            m->unk154 = m->unk148 + 1.0f;
            hud->unk1710 = 0;
            break;
        case 8:
            m->unk148 = 15.0f;
            m->unk150 = m->unk154 = 15.0f;
            break;
        case 9: {
            float more = (int)(strlen(text) - 20) * 0.03846154f;

            if (more < 0.0f)
                more = 0.0f;
            m->unk148 = more + 2.0f;
            m->unk150 = more + 2.0f;
            m->unk154 = more + 1.0f;
            break;
        }
        case 3:
            m->unk148 = 2.0f;
            m->slide = 0.5f;
            m->unk150 = m->unk154 = 3.0f;
            break;
        case 5:
        case 13:
            m->unk148 = 0.7f;
            m->slide = 0.15f;
            m->unk150 = m->unk154 = 1.0f;
            break;
        case 4:
        case 11:
            m->unk148 = 0.8f;
            m->slide = 0.4f;
            m->unk150 = m->unk154 = 1.6f;
            break;
        }
    }
    return (char *)m;
}

void sub_12D6B0(int player, char *text, int a, float delay, int unused)
{
    if (player >= 0 && player < 4) {
        HudMessage *m = hudNextMessage(&g_huds[player]);
        if (m) {
            strncpy(m->text, text, 320);
            m->type = 10;
            m->time = 0.0f - delay;
            m->unk148 = 2.0f;
            m->unk150 = 2.5f;
            m->unk154 = 2.0f;
            m->count = 1;
            m->unk168 = a;
        }
    }
}

void sub_12D760(int player, char *text, int a, float delay, int unused)
{
    if (player >= 0 && player < 4) {
        HudMessage *m = hudNextMessage(&g_huds[player]);
        if (m) {
            strncpy(m->text, text, 320);
            m->type = 12;
            m->time = 0.0f - delay;
            m->unk148 = 2.0f;
            m->unk150 = 2.5f;
            m->unk154 = 2.0f;
            m->count = 1;
            m->unk168 = a;
        }
    }
}

/* remove the messages of a type; -1: all but types 4, 5 and 13 */
void sub_12D810(int player, int type)
{
    int i;

    if (player >= 0 && player < 4) {
        Hud *h = &g_huds[player];
        for (i = 0; i < 16; i++) {
            HudMessage *m = &h->messages[i];
            if (m->type == type || (type == -1 && m->type != 4 && m->type != 5 && m->type != 13))
                m->type = 0;
        }
    }
}

void sub_12D8E0(HudMessage *m)
{
    float alpha = 1.0f;
    int x, y;

    sub_19D70(1);
    if (m->time > m->unk148)
        alpha = 1.0f - (m->time - m->unk148) / (m->unk150 - m->unk148);
    hudChooseFont(dword_4E72CC, m->text);
    x = dword_7E71C8->x0 + dword_7A6140;
    y = (int)((float)dword_7E71C8->y1 - dword_7490EC * 70.0f + 5.0f);
    sub_42490(&x, &y, m->text, (unsigned int)(alpha * 127.0f) | 0x64646400);
}

/* a message that is typed letter by letter */
void sub_12D9C0(HudMessage *m)
{
    Hud *h = &g_huds[dword_7B0C7C->controller];
    float alpha = 1.0f;
    char text[512];
    char *line;
    int n, x, y;
    unsigned int a;

    sub_19D70(1);
    strcpy(text, m->text);
    if (h->unk1710 == 2)
        n = sub_40650(text);
    else
        n = (int)(m->time * 20.0f);
    if (n > strlen(text))
        n = strlen(text);
    *sub_406A0(text, n) = 0;
    if (m->time > m->unk148)
        alpha = 1.0f - (m->time - m->unk148) / (m->unk150 - m->unk148);
    a = (unsigned int)(alpha * 127.0f);
    hudChooseFont(dword_4E72A4, m->text);
    x = dword_7E71C8->x0 + dword_7A6140 + 20;
    y = (int)((sub_1CDAE0() == 1 ? 80 : 40) * dword_4E68F8 + (float)(dword_7E71C8->y0 + dword_7A6144));
    x = (int)(x * dword_4E68F4);
    line = textWrap(text, (float)(dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140 - 40));
    sub_41E30((float)x, (float)y, line,
        a | 0x64646400, a | 0x1E1E1E00);
}

/* name of the player in the colour of the team */
void sub_12DBA0(int *y)
{
    int font = textSetFont(dword_4E7278);
    Hud *h = &g_huds[dword_7B0C7C->controller];
    float width = dword_4E68F4 * 64.0f;
    float alpha, scale, w, x;
    Chr *chr;
    unsigned int colour;
    char name[256];

    if (h->raised) {
        alpha = h->unk1758 * 2.0f;
        if (alpha > 1.0f)
            alpha = 1.0f;
        alpha = 1.0f - alpha;
    } else
        alpha = 1.0f;
    chr = dword_7B0C7C->prop->chr;
    colour = dword_4D1E38[chr->team - 1].colour;
    sub_19D70(1);
    sprintf(name, "%s", (char *)chr->name);
    w = textWidth(name);
    textSetFont(19);
    scale = width / w * 0.85f;
    if (scale < 0.7f) {
        sub_40A40(name, w * 0.7f, 0, 1);
        x = (float)(dword_7E71C8->x0 + dword_7A6140);
    } else {
        sub_40A40(name, scale * w, 0, 1);
        x = (float)((width - textWidth(name)) * 0.5f + (double)(dword_7E71C8->x0 + dword_7A6140));
    }
    sub_41DC0(x, (float)*y, name, (colour & 0xFFFFFF00) | (unsigned int)(alpha * 48.0f));
    *y = (int)(textHeight(name) + *y);
    textSetScale(1.0f, 1.0f, 1.0f);
    textSetFont(font);
}

/* fades the picture of an item in and out */
void sub_12DD80(int player)
{
    HudFade *f;
    Section *section;

    if (player < 0)
        return;
    f = &g_huds[player].fade;
    if (f->item) {
        f->time += (1.0f / (float)dword_4E8CEC) * dword_4E7948;
        f->level = 1.0f;
        if (f->state == 0) {
            f->level = f->time / f->unk08;
            if (f->time > f->unk08) {
                f->state = 1;
                f->time = 0.0f;
                f->level = 1.0f;
            }
        } else if (f->state == 2) {
            f->level = 1.0f - f->time / f->unk08;
            if (f->time > f->unk08)
                memset(f, 0, sizeof(*f));
        }
    }
    if (!f->item) {
        section = sub_232150();
        if (section && !(dword_7DE30C & 8)) {
            f->item = (int)&dword_78CECC[section->objective];
            f->time = 0.0f;
            f->unk08 = 2.0f;
            f->state = 0;
        }
    }
}

void sub_12DE80(int player, int item)
{
    if (player >= 0) {
        HudFade *f = &g_huds[player].fade;
        if (f->item == item) {
            f->time = 0.0f;
            f->state = 2;
            f->unk08 = 2.0f;
        }
    }
}

/* do ammo types a and b share a carrying limit? */
int sub_12DEC0(int a, int b)
{
    int i;
    for (i = 12; i >= 0; i--)
        if ((dword_4E72E0[i][0] == a || dword_4E72E0[i][1] == a) && (dword_4E72E0[i][0] == b || dword_4E72E0[i][1] == b))
            return 1;
    return 0;
}

/* is there no room for this message among those counted by type? */
int sub_12DF00(HudMessage *m, int *counts)
{
    int type = m->type;
    int i;

    if (counts[type] + m->count > dword_7490AC[type])
        return 1;
    for (i = 1; i < 14; i++)
        if (counts[i] && i != type && sub_12DEC0(i, type))
            return 1;
    return 0;
}

static void sub_12DF60(HudMessage *m, int *counts)
{
    if (m->time >= 0.0f && m->type != 8)
        counts[m->type] += m->count;
}

int sub_12DF90(int player)
{
    if (player >= 0 && g_huds[player].unk1710 == 1)
        return 0;
    return 1;
}

/* who has the last life but one is told to everybody */
void sub_12DFB0(Chr *chr)
{
    if (byte_7DE455 == 9 && byte_7DE456 != 10 && dword_7DE464 > 0) {
        int left;

        if (g_gameFlags & 1)
            left = dword_7DE464 - sub_64160(chr->team);
        else if (netIsHost())
            left = dword_7DE464 - sub_641C0(chr->index);
        else
            left = dword_7DE464 - S32(&g_chrs[chr->index], 0xA6C);
        if ((byte_7DE456 != 18 || chr->prop == dword_7DE320) && left == 1) {
            SoundRequest request;
            char *text;
            int i;

            if (g_gameFlags & 1)
                text = strFormat("%s\n%s", sub_3D7B0(chr->team + 2859), sub_3D7B0(6407));
            else
                text = strFormat("%s\n%s", FIELD(char *, chr, 0x70), sub_3D7B0(6408));
            for (i = 0; i < sub_1CDAE0(); i++)
                sub_12D350(i, 3, text, 0.0f);
            sub_45390(&request);
            request.id = 3402;
            sub_45820(&request);
        }
    }
}

/* what the overlay shows more of while he looks through a unit: by its state or its health, and by the zoom (guess) */
void sub_12E100(void)
{
    Chr *chr = dword_7B0C7C->prop->chr;

    if (chr->unkC14) {
        Prop *prop = chr->unkC14;
        Unit *unit = prop->unit;
        float level = unit->unkDC;

        if (unit->state == 1) {
            overlayCurrent()->unk05C = 127;
        } else if (sub_242EE0(prop)) {
            overlayCurrent()->unk05C += 80;
        } else {
            overlayCurrent()->unk05C += 20;
            if (level < 1.0f)
                overlayCurrent()->unk05C += (int)((1.0f - level) * 100.0f);
        }
        if (!prop->modelNum) {
            float zoom = (dword_7B0C7C->view->fov - viewGetFov(dword_7B0CC0)) / (dword_7B0C7C->view->narrowestFov - viewGetFov(dword_7B0CC0));

            overlayCurrent()->addBlue += zoom * 127.0f;
            overlayCurrent()->unk018 += zoom * 30.0f;
            overlayCurrent()->alpha += zoom * 37.0f;
            overlayCurrent()->unk05C += zoom * 10.0f;
        }
    }
}

void sub_12E270(void)
{
    S32(overlayCurrent(), 0x2C) += 5;
    S32(overlayCurrent(), 0x30) += 25;
    S32(overlayCurrent(), 0x34) += 10;
}

void sub_12E2B0(float *size)
{
    float half = size[1] * 0.5f;

    F32(overlayCurrent(), 0x0C) = half;
}

/* the same for another kind of view: greener, by the zoom alone (guess) */
void sub_12E2E0(void)
{
    float zoom = (dword_7B0C7C->view->fov - viewGetFov(dword_7B0CC0)) / (dword_7B0C7C->view->narrowestFov - viewGetFov(dword_7B0CC0));

    overlayCurrent()->blue += zoom * 127.0f;
    overlayCurrent()->green += zoom * 30.0f;
    overlayCurrent()->colourAlpha += zoom * 60.0f;
    overlayCurrent()->unk018 += zoom * 40.0f;
    overlayCurrent()->unk05C += zoom * 20.0f;
}

void sub_12E3B0(int player, int a)
{
    if (player >= 0 && player < 4) {
        Hud *h = &g_huds[player];
        h->unk0028 = a;
        if (h->unk0024 == 0)
            h->unk0024 = 1;
        else if (h->unk0024 >= a - 32)
            h->unk0024 = a - h->unk0024;
    }
}

/* a box with a label over it and a value in it; returns the height that it takes. digits: every digit gets the same width */
int sub_12E3F0(float x, float y, char *label, char *value, float alpha, int digits, unsigned int colour)
{
    float sx = dword_4E68F4, sy = dword_4E68F8;
    int   used = (int)(sy * 42.0f);
    int   font = textSetFont(dword_4E7278);
    int   texture = texGetId(219);
    int   width = TEXTURE(texture).width;
    int   height = TEXTURE(texture).height;
    float left = width * sx + x;
    float right2 = (64.0f - width) * sx + x;
    float wide = sx * 64.0f;
    float right = wide + x;
    float edge = wide + x;
    float top = y - sy * 6.0f;
    float top2 = (height - 6.0f) * sy + y;
    float bottom2 = (36.0f - height) * sy + y;
    float bottom = sy * 36.0f + y;
    int   a = (int)(alpha * 48.0f);
    unsigned int frame = SWAP_COLOUR((unsigned int)sub_12CBB0(a));
    float title = top - flt_7E7264 + sy * 10.0f;
    float limit = (float)(dword_7E71C8->y0 + dword_7A6144);

    if (limit > title) {
        float down = limit - title;

        if (down > 0.0f) {
            y += down;
            top += down;
            top2 += down;
            bottom2 += down;
            bottom += down;
            used += (int)down;
        }
    }
    sub_12CC70(x, y, right, sy * 30.0f + y, alpha, 2);
    sub_1ED50(texture);
    sub_1BA70(x, top, left, top2, 0, 0, width << 4, height << 4, frame, frame, frame, frame);
    sub_1BA70(edge, top, right2, top2, 0, 0, width << 4, height << 4, frame, frame, frame, frame);
    sub_1BA70(x, bottom, left, bottom2, 0, 0, width << 4, height << 4, frame, frame, frame, frame);
    sub_1BA70(edge, bottom, right2, bottom2, 0, 0, width << 4, height << 4, frame, frame, frame, frame);
    if (!label)
        sub_1BA70(left, top, right2, top2, width << 4, 0, width << 4, height << 4, frame, frame, frame, frame);
    sub_1BA70(left, bottom, right2, bottom2, width << 4, 0, width << 4, height << 4, frame, frame, frame, frame);
    if (label) {
        float w = textWidth(label);
float atX, atY;
        float scale = (right2 - left) / w * 0.85f;

        if (scale < 0.7f) {
            w *= 0.7f;
            if (w > wide) {
                sub_40A40(label, w, 0, 1);
                atX = x;
            } else {
                sub_40A40(label, w, 0, 1);
                atX = (right2 + left - textWidth(label)) * 0.5f;
            }
        } else {
            sub_40A40(label, scale * w, 0, 1);
            atX = (right2 + left - textWidth(label)) * 0.5f;
        }
        atY = top - flt_7E7264 + sy * 10.0f;
        if (sub_12CB40())
            sub_42190(atX, atY, label, ((int)(alpha * 96.0f) & 0xFF) | 0x7F7F7F00, (int)(alpha * 96.0f));
        else
            sub_41E30(atX, atY, label, ((unsigned int)(alpha * 96.0f) & 0xFF) | 0x7F7F7F00, (unsigned int)(alpha * 64.0f) & 0xFF);
        textSetScale(1.0f, 1.0f, 1.0f);
    }
    if (value) {
float atX, atY;
        if (digits)
            sub_3FA70(1);
        atX = (right2 + left - textWidth(value)) * 0.5f;
        atY = (bottom2 + top2 - flt_7E7264) * 0.5f;
        if (sub_12CB40())
            sub_42190(atX, atY, value, (unsigned int)((colour & 0xFF) * alpha) | (colour & 0xFFFFFF00), (int)(alpha * 96.0f));
        else
            sub_41E30(atX, atY, value, (unsigned int)((colour & 0xFF) * alpha) | (colour & 0xFFFFFF00), (unsigned int)(alpha * 64.0f) & 0xFF);
        if (digits)
            sub_3FA70(0);
    }
    textSetFont(font);
    return used;
}

/* Lines at the top left: each draws a label with its value (sub_12E3F0) and moves y down. */
/* time of a character */
static void sub_12E9F0(Chr *chr, int *y, int x, float alpha)
{
    int          time = chr->time;
    unsigned int colour = time < 0 ? 0x7F000060 : 0x7F7F7F60;
    char         text[256];

    if (byte_7DE455 == 10 && dword_79094C == 100)
        sprintf(text, "%d", sub_3383F0());
    else
        sprintf(text, "%d", time);
    *y += sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140 + x), (float)*y, sub_3D7B0(5710), text, alpha, 1, colour);
}

static void sub_12EAB0(int *y, Chr *chr, int x, float alpha)
{
    int   ticks = 0;
    char *label = 0;
    char  text[256];

    switch (byte_7DE455) {
    case 3:
        if (dword_7DE30C == 8)
            ticks = dword_6F11B8 - dword_4E8CEC * 3;
        else
            ticks = dword_7DE318 - dword_4E8CEC * 3;
        label = sub_3D7B0(5627);
        if (ticks < 0)
            ticks = 0;
        break;
    case 1:
        ticks = sub_641C0(S32(chr, 8));
        label = sub_3D7B0(5709);
        if (ticks < 0)
            ticks = 0;
        break;
    }
    sub_64FC0(text, ticks);
    *y += sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140 + x), (float)*y, label, text, alpha, 1, 0x7F7F7F60);
}

static void sub_12EBA0(Chr *chr, int *y, int x, float alpha)
{
    char text[256];

    sprintf(text, "%d", chr->score);
    *y += sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140 + x), (float)*y, sub_3D7B0(5626), text, alpha, 1, 0x7F7F7F60);
}

static void sub_12EC20(Chr *chr, int *y, int x, float alpha)
{
    char text[8];

    sub_656A0(text, chr->rank, 0, 1);
    *y += sub_12E3F0((float)(dword_7A6140 + dword_7E71C8->x0 + x), (float)*y, sub_3D7B0(5715), text, alpha, 0, 0x7F7F7F60);
}

static void sub_12ECA0(int *y, float alpha)
{
    char *label, *value;

    sub_22D110(&label, &value, 1);
    if (label)
        *y += sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140), (float)*y, label, value, alpha, 0, 0x7F7F7F60);
}

/* the same as clockLine, which the compiler wrote into the other call */
/* NONMATCHING: 4 of 72 instructions: the tenths are made into a whole number only after the division by 60, not before it.
   A static with register arguments: no differential test of its own. */
static void sub_12ED10(int *y, int second, float alpha)
{
    int   ticks = second ? sub_230630() : sub_2305B0();
    float seconds = (float)ticks / (float)dword_4E8CEC;
    char *text = strFormat("%02d:%02d.%01d", ticks / dword_4E8CEC / 60 % 60, ticks / dword_4E8CEC % 60, (int)(seconds * 10.0f) % 10);
    char *label = sub_3D7B0(second ? 5713 : 5711);

    *y += sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140), (float)*y, label, text, alpha, 1, 0x7F7F7F60);
}

/* a label with a picture in it */
static void sub_12EDE0(int *y, float alpha)
{
    float w = dword_4E68F4 * 16.0f;
    float h = dword_4E68F8 * 16.0f;
    float x0 = (64.0f - w) * dword_4E68F4 * 0.5f + (float)(dword_7E71C8->x0 + dword_7A6140);
    float y0 = (30.0f - h) * dword_4E68F8 * 0.5f + (float)*y;
    int   picture = sub_231510();

    if (picture) {
        *y += sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140), (float)*y, sub_3D7B0(1714), 0, alpha, 0, 0x7F7F7F60);
        sub_2BF4E0(picture, (int)x0, (int)y0, (int)w, (int)h, alpha);
    }
}

static void sub_12EF00(int *y, float alpha)
{
    int a = sub_22B960();
    int b = sub_22B950();

    sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140) + dword_4E68F4 * 72.0f, (float)(dword_7E71C8->y0 + dword_7A6144), sub_3D7B0(1729),
               strFormat("%d", a), alpha, 0, 0x7F7F7F60);
    *y += sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140), (float)*y, sub_3D7B0(1727), strFormat("%d", b), alpha, 0, 0x7F7F7F60);
}

static void sub_12EFF0(int *y, float alpha)
{
    *y += sub_12E3F0((float)(dword_7E71C8->x0 + dword_7A6140), (float)*y, sub_3D7B0(1726), strFormat("%d", sub_22BDC0()), alpha, 0, 0x7F7F7F60);
}

/* NONMATCHING: 11 of 118 instructions, 454 of 461 bytes: the original loads at.z and adds the step to it, ours adds at.z to the step, and two more
   instructions stand a few places away. That the place is a Vec3 is a guess: the frame of the original has 0x18 bytes, and the words behind d that nothing uses fit one of which only z
   got a place in memory; with two floats 31 instructions differ and the frame has 0x10. vec() and add3() for the two steps of at give the same code.
   difftest INCOMPLETE (seeds 1, 77, 5303: no conclusive run); 300 runs on made-up records: all the same.
   the mark of a ball or a pin on the picture of the lane */
void sub_12F060(float x, int colour, Vec3 *pos)
{
    int   texture;
    int   width, height;
    float dist, angle, across, down;
    Vec3  d, at;

    at.z = (float)(dword_7E71C8->y0 + dword_7A6144) + dword_4E68F8 * 340.45f;
    at.x = x;
    texture = texGetId(267);
    sub_1ED50(texture);
    width = TEXTURE(texture).width / 2u;
    height = TEXTURE(texture).height / 2u;
    d.x = pos->x;
    d.y = pos->y;
    d.z = pos->z;
    d.x -= dword_7B0C7C->unk0A8;
    d.y -= dword_7B0C7C->unk0AC;
    d.z -= dword_7B0C7C->unk0B0;
    angle = (float)atan2(d.x * -0.93f - d.z * -0.36f, d.x * -0.36f - d.z * 0.93f);
    dist = (float)sqrt(d.x * d.x + d.y * d.y + d.z * d.z) / 44.0f;
    dist *= 128.0f;
    across = (SINE(angle) * dist) * dword_4E68F4;
    down = (COSINE(angle) * dist) * dword_4E68F8;
    across = 0.0f - across;
    down = 0.0f - down;
    at.x += across;
    at.z += down;
    sub_1F090((int)(at.x - (float)(width / 2)), (int)(at.z - (float)(height / 2)), (int)(at.x + (float)(width / 2)), (int)(at.z + (float)(height / 2)),
              0, 0, width * 32, height * 32, colour);
}

/* the picture of the lane with the balls and the pins on it */
void sub_12F230(unsigned int colour)
{
    float sx = dword_4E68F4 * 0.5f, sy = dword_4E68F8 * 0.5f;
    int   texture, width, height, i;
    float x0, y0, x1, y1, y2, y3, h, x2, x3;

    sub_19D70(1);
    texture = texGetId(224);
    width = TEXTURE(texture).width;
    height = TEXTURE(texture).height;
    x1 = ((float)(dword_7E71C8->x1 - dword_7A6148) - (width + 30) * sx * 2.0f) + (width * sx * 2.0f + 20.0f);
    x0 = (float)(dword_7E71C8->x1 - dword_7A6148) - (width + 30) * sx * 2.0f;
    y0 = (float)(dword_7E71C8->y0 + dword_7A6144) + dword_4E68F8 * 10.0f;
    y1 = height * dword_4E68F8 * sy + y0;
    h = height * dword_4E68F8 * sy;
    y2 = dword_4E68F8 * 330.0f + y1;
    y3 = h + y2;
    sub_12CC70(x0, y0, x1, y3, 1.0f, 2);
    sub_1ED50(texture);
    sub_1BA70(x0, y0, x1, y1, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x0, y1, x1, y2, 0, height << 4, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x0, y2, x1, y3, 0, height << 4, width << 4, 0, colour, colour, colour, colour);
    texture = texGetId(266);
    width = TEXTURE(texture).width;
    height = TEXTURE(texture).height;
    sub_1A010((int)(x0 + 5.0f), (int)(y0 + 5.0f), (int)(x1 - 5.0f), (int)(y3 - 5.0f));
    x0 = (float)(dword_7E71C8->x1 - dword_7A6148) - (width + 20.0f) * sx * 2.0f;
    x1 = width * sx + x0;
    x3 = width * sx + x0;
    x2 = width * 2 * sx + x0;
    y0 = (float)(dword_7E71C8->y0 + dword_7A6144) + sy * 30.0f;
    y1 = height * sy + y0;
    y2 = height * sy + y0;
    y3 = height * 2 * sy + y0;
    sub_1ED50(texture);
    sub_1BA70(x1, y0, x0, y1, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x3, y0, x2, y1, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x1, y3, x0, y2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x3, y3, x2, y2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    for (i = 0; i <= dword_75CC98->laps; i++)
        if (i < 3 && dword_75CC98->balls[i])
            sub_12F060(x1 + 2.3f, 0x7F7F, &dword_75CC98->balls[i]->pos);
    for (i = 0; i < dword_75CC98->numPins; i++)
        if (dword_75CC98->props44[i])
            sub_12F060(x1 + 2.3f, 0x7F, &dword_75CC98->props44[i]->pos);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
}

/* four pictures in a row for what has been done to the player (ChrFx of his character); the more of it, the more colour */
static void sub_12F670(float alpha, int *y)
{
    ChrFx *fx = &dword_7B0C7C->prop->chr->fx;
    int    a = (int)(alpha * 127.0f);
    int    quarter = a >> 2;
    float  w = (dword_4E68F4 * 64.0f) * 0.25f;
    float  h = (w / dword_4E68F4) * dword_4E68F8;
    float  x0 = (float)(dword_7E71C8->x0 + dword_7A6140);
    float  y0 = (float)*y;
    unsigned int grey = quarter << 24 | 0x7F7F7F;

    {
        float level = fx->flags & 0x10 ? CLAMP_UNIT(1.0f - chrFadeAlpha(fx)) : 0.0f;
        int texture = texGetId(240);
        int u = g_texTable->info[texture].width * 16;
        int v = g_texTable->info[texture].height * 16;
        unsigned int colour = sub_154D50(a << 24 | 0x5060, grey, level);
        sub_1ED50(texture);
        sub_1BA70(x0, y0, x0 + w, y0 + h, 0, 0, u, v, colour, colour, colour, colour);
        x0 += w;
    }
    {
        float level = fx->flags & 0x1000 ? CLAMP_UNIT(fx->unk0AC * 0.05f) : 0.0f;
        int texture = texGetId(241);
        int u = g_texTable->info[texture].width * 16;
        int v = g_texTable->info[texture].height * 16;
        unsigned int colour = sub_154D50(a << 24 | 0x604000, grey, level);
        sub_1ED50(texture);
        sub_1BA70(x0, y0, x0 + w, y0 + h, 0, 0, u, v, colour, colour, colour, colour);
        x0 += w;
    }
    {
        float level = fx->flags & 0x400 ? CLAMP_UNIT(fx->unk0A8 * 0.033333335f) : 0.0f;
        int texture = texGetId(242);
        int u = g_texTable->info[texture].width * 16;
        int v = g_texTable->info[texture].height * 16;
        unsigned int colour = sub_154D50(a << 24 | 0x6010, grey, level);
        sub_1ED50(texture);
        sub_1BA70(x0, y0, x0 + w, y0 + h, 0, 0, u, v, colour, colour, colour, colour);
        x0 += w;
    }
    {
        float level = fx->flags & 0x800 ? CLAMP_UNIT(fx->unk0B0 * 0.033333335f) : 0.0f;
        int texture = texGetId(243);
        int u = g_texTable->info[texture].width * 16;
        int v = g_texTable->info[texture].height * 16;
        unsigned int colour = sub_154D50(a << 24 | 0x1060, grey, level);
        sub_1ED50(texture);
        sub_1BA70(x0, y0, x0 + w, y0 + h, 0, 0, u, v, colour, colour, colour, colour);
        x0 += w;
    }
    *y = (int)((float)*y + h);
}

/* the flag that he carries */
void sub_12FAE0(int *y, float alpha)
{
    Chr *chr = dword_7B0C7C->prop->chr;

    if (chr->unk080) {
        int x = (int)((float)(dword_7E71C8->x0 + dword_7A6140) + dword_4E68F4 * 32.0f);
        int top = *y;
        unsigned int a = (unsigned int)(byte_7BA034 * alpha);
        int colour = (g_gameFlags & 1) ? dword_4D1E38[S32(chr->unk080->data, 0x1C) - 1].colour : 0x7F7F7F80;
        int texture = texGetId(222);
        int width = TEXTURE(texture).width;
        int height = TEXTURE(texture).height;
        int w = (int)(width * dword_4E68F4);
        int h = (int)(height * dword_4E68F8);

        x += w / -2;
        if (alpha > 0.0f) {
            sub_1ED50(texture);
            sub_1F090(x, top, x + w, top + h, 0, 0, width << 4, height << 4, a | (colour & 0xFFFFFF00));
        }
        *y += h + (4 >> dword_7E71C8->smallY);
    }
}

void sub_12FC40(int *y, float alpha)
{
    Player *player = dword_7B0C7C;
    Prop *prop = player->prop;
    unsigned int a = (unsigned int)(alpha * 127.0f);

    if (dword_7B0C7C->state != 16 && dword_6F11B0) {
        int colour, texture, width, height, size, h, x, half;

        if (prop == dword_7DE308) {
            colour = 0x7F7F7F00 | (a & 0xFF);
        } else if (prop == dword_7DE324) {
            unsigned int c = 27 - (unsigned int)((SINE(dword_7DE318 * 0.12f) + 1.0f) * -50.0f);

            colour = ((((0x7F00 | c) << 8) | c) << 8) | a;
        } else {
            return;
        }
        texture = texGetId(482);
        width = TEXTURE(texture).width;
        height = TEXTURE(texture).height;
        size = sub_1CDAE0() > 2 ? 30 : 40;
        half = size >> 1;
        h = (int)((int)((float)height / width * size) * dword_4E68F8);
        x = (int)((float)(dword_7A6140 + dword_7E71C8->x0) + dword_4E68F4 * 32.0f);
        sub_1ED50(texture);
        sub_1F090(x - half, *y, x + half, *y + h, 0, 0, width << 4, height << 4, colour);
        *y += h + (4 >> dword_7E71C8->smallY);
    }
}

#define MINE_PICTURE(count, ammo) \
    picture = dword_4EA3F8[ammo].picture; \
    if ((count) > 0 && picture != -1) { \
        c = 27 - (unsigned int)((SINE(dword_7DE318 * 0.12f) + 1.0f) * -50.0f); \
        texture = texGetId(picture); \
        width = TEXTURE(texture).width; \
        height = TEXTURE(texture).height; \
        h = (int)((int)((float)height / width * size) * dword_4E68F8); \
        size = (int)(size * dword_4E68F4); \
        sub_1ED50(texture); \
        sub_1F090(x - half, top, x + half, top + h, 0, 0, width << 4, height << 4, ((((0x7F00 | c) << 8) | c) << 8) | a); \
        top += h + (4 >> dword_7E71C8->smallY); \
    }

/* one picture below the other for each kind of mine (guess) the player has laid */
void sub_14B3E0(int *y, float alpha)
{
    ProjectileCounts counts;
    int top, x, size, half, picture, texture, width, height, h;
    unsigned int a, c;

    projectileCountOwned(dword_7B0C7C->prop, &counts);
    size = sub_1CDAE0() <= 2 ? 32 : 24;
    half = size >> 1;
    x = (int)((float)(dword_7E71C8->x0 + dword_7A6140) + dword_4E68F4 * 32.0f);
    top = *y;
    a = (unsigned int)(alpha * 127.0f);
    MINE_PICTURE(counts.type18, 27)
    MINE_PICTURE(counts.type16, 25)
    MINE_PICTURE(counts.type17, 26)
    MINE_PICTURE(counts.type19, 28)
    *y = top;
}

/* a small flag for each team whose flag he has (guess) */
void sub_12FE00(int *y, float alpha)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    int x = dword_7A6140 + dword_7E71C8->x0;
    int top = *y;
    int width = 0, height = 0, w = 0, h = 0;
    int i;

    if (U8(chr, 0xA5C) & 0x1E) {
        int texture = texGetId(258);

        width = TEXTURE(texture).width;
        height = TEXTURE(texture).height;
        w = (int)(width * dword_4E68F4);
        h = (int)(height * dword_4E68F8);
        sub_1ED50(texture);
        x += (int)((sub_1CDAE0() == 1 ? 56 : 48) * dword_4E68F4) / 2 - w / 2;
    }
    for (i = 0; i < 5; i++) {
        if (S32(chr, 0xA5C) & (2 << i)) {
            sub_1F090(x, top, x + w / 2, top + h / 2, 0, 0, width << 4, height << 4, (dword_4D1E38[i].colour & 0xFFFFFF00) | (int)(alpha * 127.0f));
            x += 26;
        }
    }
    *y += h + (4 >> dword_7E71C8->smallY);
}

/* a bar with its two ends. bar: how much is full, bar2: how much it was, below 0 only the bar; fade: 0-1 for the part that is lost, start: where it begins, 0-1 */
void sub_12FF90(float x0, float y0, float x1, float y1, float bar, float bar2, float fade, float start, float alpha, int own, int black, int white)
{
    float sx = dword_4E68F4, sy = dword_4E68F8;
    int   texture = texGetId(217);
    int   width = TEXTURE(texture).width;
    int   height = TEXTURE(texture).height;
    float span = x1 - x0;
    float mid = (y0 + y1) * 0.5f;
    float left = (x0 + x1) * 0.5f - span * 0.5f;
    float left2 = width * sx + left;       /* left to left2: the piece that is drawn, first an end, then the bar */
    float right = left + span;
    float right2 = right - width * sx;
    float top = mid - (height >> 1) * sy;
    float bottom = (height >> 1) * sy + mid;
    float from = sx * 10.0f + left;
    float to = right - sx * 9.0f;
    unsigned int colour;

    if (black)
        colour = (unsigned int)(alpha * 48.0f) << 24;
    else if (white)
        colour = (unsigned int)(alpha * 48.0f) << 24 | 0x7F7F7F;
    else
        colour = sub_12CC30((int)(alpha * 48.0f));
    sub_1ED50(texture);
    sub_1BA70(left, top, left2, bottom, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(right, top, right2, bottom, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(left2, top, right2, bottom, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
    texture = texGetId(218);
    height = TEXTURE(texture).height;
    width = TEXTURE(texture).width;
    left = (to - from) * start + from;
    left2 = (to - from) * bar + left;
    top = mid - (height >> 1) * sy;
    bottom = (height >> 1) * sy + mid;
    sub_1ED50(texture);
    if (own)
        colour = own;
    if (bar2 < 0.0f) {
        sub_1BA70(left, top, left2, bottom, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
    } else {
        float size = absf(absf(bar) - bar2);
        float wave = (SINE((fade * 2.0f - 0.5f) * 3.1415927f) + 1.0f) * 0.5f;
        unsigned int lost;
        int   a = (MIN((int)((wave * 79.0f + 48.0f) * alpha), 127) < 0 ? 0 : MIN((int)((wave * 79.0f + 48.0f) * alpha), 127));
        int   b = (MIN((int)(wave * alpha * 127.0f), 127) < 0 ? 0 : MIN((int)(wave * alpha * 127.0f), 127));
        lost = b << 24 | 0x60;
        if (black)
            colour = a << 24;
        else if (white)
            colour = a << 24 | 0x7F7F7F;
        else
            colour = sub_12CC30(a);
        sub_1BA70(left, top, left2, bottom, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
        left = (bar + start) * (to - from) + from;
        sub_1BA70(left, top, (to - from) * (bar >= 0.0f ? size : 0.0f - size) + left, bottom, width << 4, 0, width << 4, height << 4, lost, lost, lost, lost);
    }
}

/* the frame of a bar with its two ends, the bar, and a title over it */
void sub_130400(float x0, float y0, float x1, float y1, float bar, float bar2, float fade, float alpha, int unk, char *text)
{
    float sx = dword_4E68F4, sy = dword_4E68F8;
    int texture = texGetId(219);
    int width = TEXTURE(texture).width * 2;
    int height = TEXTURE(texture).height;
    float left = width * sx + x0;
    float right = x1 - width * sx;
    float top = y0 - sy * 6.0f;
    float top2 = (height - 6.0f) * sy + y0;
    float bottom2 = y1 - (height - 6.0f) * sy;
    float bottom = sy * 6.0f + y1;
    int a = (int)(alpha * 48.0f);
    unsigned int colour = SWAP_COLOUR((unsigned int)sub_12CBB0(a));

    sub_12CC70(x0, y0, x1, y1, alpha, 3);
    sub_1ED50(texture);
    sub_1BA70(x0, top, left, top2, width << 4, 0, 0, height << 4, colour, colour, colour, colour);
    sub_1BA70(x1, top, right, top2, width << 4, 0, 0, height << 4, colour, colour, colour, colour);
    sub_1BA70(x0, bottom, left, bottom2, width << 4, 0, 0, height << 4, colour, colour, colour, colour);
    sub_1BA70(x1, bottom, right, bottom2, width << 4, 0, 0, height << 4, colour, colour, colour, colour);
    sub_12FF90(x0, y0, x1, y1, bar, bar2, fade, 0.0f, alpha, unk, 0, 0);
    if (text) {
        int font = textSetFont(2);

        y1 = top2 - textHeight(text);
        sub_40A40(text, right - left, 0, 1);
        x0 = (x0 + x1 - textWidth(text)) * 0.5f;
        sub_41E30(x0, y1, text, ((unsigned int)(alpha * 96.0f) & 0xFF) | 0x7F7F7F00, (unsigned int)(alpha * 64.0f) & 0xFF);
        textSetScale(1.0f, 1.0f, 1.0f);
        textSetFont(font);
    }
}

/* a bar with its frame open to one side, a picture (-1 none) and a text over it. mirrored: from right to left */
void sub_130700(float x0, float y0, float x1, float y1, float bar, float bar2, float fade, float alpha, int own, char *text, int picture, int mirrored)
{
    float sx = dword_4E68F4, sy = dword_4E68F8;
    int   font = textSetFont(1);
    int   texture = texGetId(219);
    int   width = TEXTURE(texture).width * 2;
    int   height = TEXTURE(texture).height;
    float left = width * sx + x0;
    float outer = x0;
    float right = x1 - width * sx;
    float outer2 = x1;
    float top = y0 - sy * 6.0f;
    float top2 = (height - 6.0f) * sy + y0;
    float bottom2 = y1 - (height - 6.0f) * sy;
    float bottom = sy * 6.0f + y1;
    unsigned int colour = own;

    if (!own)
        colour = (unsigned int)(alpha * 48.0f) << 24 | 0x7F7F7F;
    if (text) {
        float margin = sx * 4.0f;
        float grow = (textWidth(text) - ((right - x0) - margin)) / 2.0f;
        float down = (float)(dword_7E71C8->y0 + dword_7A6144) - (top2 - flt_7E7264);

        if (grow > 0.0f) {
            int   cut = 0;
            float over = 0.0f;
            float edge = x0 - grow;
            float limit = (float)(dword_7E71C8->x0 + dword_7A6140);

            if (limit > edge) {
                over = MAX(over, limit - edge);
                cut = 1;
            }
            if (grow + x1 > limit) {
                over = MAX(over, grow + x1 - (float)(dword_7E71C8->x1 - dword_7A6148));
                cut = 1;
            }
            if (cut) {
                grow -= over;
                if (grow < 0.0f)
                    grow = 0.0f;
            }
            x1 += grow;
            x0 -= grow;
            outer -= grow;
            left -= grow;
            right += grow;
            outer2 += grow;
            if (cut)
                sub_40A40(text, right - outer - margin, 0, 1);
        }
        if (down > 0.0f) {
            y0 += down;
            y1 += down;
            top += down;
            top2 += down;
            bottom2 += down;
            bottom += down;
        }
    }
    sub_12CC70(x0, y0, x1, y1, alpha, 3);
    sub_1ED50(texture);
    if (mirrored) {
        sub_1BA70(outer2, top, right, top2, width << 4, 0, 0, height << 4, colour, colour, colour, colour);
        sub_1BA70(outer2, bottom, right, bottom2, width << 4, 0, 0, height << 4, colour, colour, colour, colour);
        sub_12FF90(x0, y0, sx * 6.0f + right, y1, 0.0f - bar, bar2, fade, 1.0f, alpha, own, 0, 1);
    } else {
        sub_1BA70(outer, top, left, top2, width << 4, 0, 0, height << 4, colour, colour, colour, colour);
        sub_1BA70(outer, bottom, left, bottom2, width << 4, 0, 0, height << 4, colour, colour, colour, colour);
        sub_12FF90(left - sx * 6.0f, y0, x1, y1, bar, bar2, fade, 0.0f, alpha, own, 0, 1);
    }
    if (picture != -1) {
        int   icon = texGetId(picture);
        int   w = TEXTURE(icon).width;
        int   h = TEXTURE(icon).height;
        float from, to;

        from = mirrored ? x1 - w * sx : x0;
        to = mirrored ? x1 : w * sx + x0;
        sub_1ED50(icon);
        sub_1BA70(from, (y0 + y1) * 0.5f - (h >> 1) * sy, to, (y0 + y1) * 0.5f + (h >> 1) * sy, 0, 0, w << 4, h << 4, colour, colour, colour, colour);
    }
    if (text) {
        float atX, atY;

        if (mirrored)
            atX = right - textWidth(text) - sx * 4.0f;
        else
            atX = sx * 4.0f + left;
        atY = top2 - textHeight(text);
        sub_41E30(atX, atY, text, ((unsigned int)(alpha * 96.0f) & 0xFF) | 0x7F7F7F00, (unsigned int)(alpha * 64.0f) & 0xFF);
    }
    textSetScale(1.0f, 1.0f, 1.0f);
    textSetFont(font);
}

/* the three best times at the upper right; 0 when the mode has none */
int sub_130D20(void)
{
    int times[3];
    int font, texture, width, height, i;
    float sx, sy, x0, y0, x1, y1, y2, line, line2, high, left, right;
    unsigned int colour;

    if (sub_22DC60(times, 3)) {
        font = textSetFont(dword_4E7278);
        sx = dword_4E68F4;
        sy = dword_4E68F8;
        x1 = (float)(dword_7E71C8->x1 - dword_7A6148);
        y0 = (float)(dword_7E71C8->y0 + dword_7A6144) + dword_4E68F8 * 30.0f;
        line = sy * 16.0f;
        line2 = sy * 16.0f;
        texture = texGetId(224);
        width = TEXTURE(texture).width;
        height = TEXTURE(texture).height;
        x0 = x1 - width * sx;
        high = height * sy;
        y1 = high + y0;
        y2 = line * 3.0f - line2 * 2.0f + y1;
        colour = SWAP_COLOUR((unsigned int)sub_12CBB0(48));
        sub_1ED50(texture);
        sub_1BA70(x0, y0, x1, y1, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
        sub_1BA70(x0, y1, x1, y2, 0, height << 4, width << 4, height << 4, colour, colour, colour, colour);
        sub_1BA70(x0, y2, x1, height * sy + y2, 0, height << 4, width << 4, 0, colour, colour, colour, colour);
        left = sx * 16.0f + x0;
        i = 0;
        right = x1 - sx * 16.0f;
        for (; i < 3; i++) {
            float y = i * line + y1 - line2;
            char *text;

            if (times[i]) {
                int tenths = (int)((float)times[i] / (float)dword_4E8CEC * 10.0f);
                int seconds = times[i] / dword_4E8CEC;
                int minutes = seconds / 60;

                text = strFormat("%02d:%02d.%01d", minutes % 60, seconds % 60, tenths % 10);
            } else {
                text = strFormat("--:--.-");
            }
            sub_3FA70(1);
            sub_41E30(left, y, text, 0x7F7F7F60, 32);
            sub_3FA70(0);
            text = strFormat(sub_3D7B0(6684));
            sub_41E30(right - textWidth(text) - sx * 8.0f, y, text, 0x7F7F7F60, 32);
            text = strFormat("%01d", i + 1);
            sub_41E30(right - textWidth(text) * 0.5f, y, text, 0x7F7F7F60, 32);
        }
        textSetFont(font);
        return 1;
    }
    return 0;
}

/* a frame with a shadow under it */
void sub_131090(float x0, float y0, float x1, float y1, float alpha)
{
    float sx = dword_4E68F4 * 0.65f, sy = dword_4E68F8 * 0.65f;
    int   texture = texGetId(219);
    int   width = TEXTURE(texture).width;
    int   height = TEXTURE(texture).height;
    float left = width * sx + x0;
    float right = x1 - width * sx;
    float top = y0 - sy * 6.0f;
    float top2 = (height - 6.0f) * sy + y0;
    float bottom2 = (6.0f - height) * sy + y1;
    float bottom = sy * 6.0f + y1;
    unsigned int colour = (unsigned int)(alpha * 32.0f) << 24 | 0x7F7F7F;
    unsigned int shadow = (unsigned int)(alpha * 96.0f) << 24;

    sub_1ED50(texGetId(248));
    sub_1BA70(x0, top, left, top2, 0, 0, width << 4, height << 4, shadow, shadow, shadow, shadow);
    sub_1BA70(x1, top, right, top2, 0, 0, width << 4, height << 4, shadow, shadow, shadow, shadow);
    sub_1BA70(x0, bottom, left, bottom2, 0, 0, width << 4, height << 4, shadow, shadow, shadow, shadow);
    sub_1BA70(x1, bottom, right, bottom2, 0, 0, width << 4, height << 4, shadow, shadow, shadow, shadow);
    sub_1BA70(left, top, right, top2, width << 4, 0, width << 4, height << 4, shadow, shadow, shadow, shadow);
    sub_1BA70(left, bottom, right, bottom2, width << 4, 0, width << 4, height << 4, shadow, shadow, shadow, shadow);
    sub_1BA70(x0, top2, left, bottom2, 0, height << 4, width << 4, height << 4, shadow, shadow, shadow, shadow);
    sub_1BA70(x1, top2, right, bottom2, 0, height << 4, width << 4, height << 4, shadow, shadow, shadow, shadow);
    sub_1BA70(left, top2, right, bottom2, width << 4, height << 4, width << 4, height << 4, shadow, shadow, shadow, shadow);
    sub_1ED50(texture);
    sub_1BA70(x0, top, left, top2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x1, top, right, top2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x0, bottom, left, bottom2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x1, bottom, right, bottom2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(left, top, right, top2, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(left, bottom, right, bottom2, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x0, top2, left, bottom2, 0, height << 4, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x1, top2, right, bottom2, 0, height << 4, width << 4, height << 4, colour, colour, colour, colour);
}

static void sub_131450(int x, int y, int from, int width, int height, int texture, int part, float time)
{
    if (dword_7B0C7C->controller) {
        FlyingRound *r = &dword_747350[dword_7B0C7C->controller][dword_7490A8];

        dword_7490A8 = (dword_7490A8 + 1) % 8;
        r->x = x - dword_7E71C8->x0 - dword_7A6140;
        r->y = y - dword_7E71C8->y0 - dword_7A6144;
        r->moveX = ((float)x - (float)from) * 0.07f;
        r->moveY = 8.0f;
        r->width = width;
        r->height = height;
        r->texture = texture;
        r->part = part;
        r->time = time;
        r->left = time;
    }
}

void sub_131510(void)
{
    if (dword_7B0C7C->controller >= 0) {
        int i;

        for (i = 0; i < 8; i++) {
            FlyingRound *r = &dword_747350[dword_7B0C7C->controller][i];

            if (!(r->left <= 0.0f)) {
                float t = (r->time - r->left) / r->time;
                int x = (int)(r->moveX * t) + r->x + dword_7E71C8->x0 + dword_7A6140;
                int y = (int)(r->moveY * t) + dword_7E71C8->y0 + r->y + dword_7A6144;
                int shrink = (int)(t * -8.0f);
                int w = (int)(((r->width - shrink) >> 1) * dword_4E68F4);
                int h = (int)(((r->height - shrink) >> 1) * dword_4E68F8);

                sub_19D70(2);
                sub_1ED50(r->texture);
                sub_1F090(x - w, y - h, x + w, y + h, 0, 0, r->part << 4, TEXTURE(r->texture).height << 4,
                          ((int)((1.0f - t) * 80.0f) & 0xFF) | 0x64646400);
                r->left -= (1.0f / dword_4E8CEC) * dword_4E794C;
            }
        }
    }
}

/* how wide a number is */
int sub_1316A0(int number)
{
    return (int)(unsigned int)(textWidth("0") * ((number / 1000 != 0) + (number / 100 != 0) + (number / 10 != 0) + 1));
}

/* how wide the picture of the rounds is; the kinds of the record as in its drawing */
int sub_131710(int ammo, AmmoLook *look, int count)
{
    float scale = look->scale * dword_4E68F0;

    switch (look->kind) {
    case 0:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        return 0;
    case 1:
        return sub_1316A0(sub_1B58E0(ammo));
    case 5:
        return (int)(unsigned int)textWidth("00");
    case 2:
    case 6:
    case 8:
    case 9:
        if (look->texture != -1)
            return (int)(TEXTURE(texGetId(look->texture)).width * scale);
        break;
    case 3:
        return (int)(sub_1B58E0(ammo) / 30 * scale) + 16;
    case 4: {
        int *parts = look->parts;
        int i = -1;

        if (parts) {
            int first = parts[0];
            int rows, columns;

            do {
                i++;
                for (rows = first << i; rows > 1; rows--)
                    if (rows <= count && count % rows == 0)
                        break;
                columns = count / rows;
            } while (columns > 1 && columns > (first << i) >> 2);
            if (sub_1CDAE0() > 2 && columns > 1)
                return sub_1316A0(count);
            return (int)(TEXTURE(texGetId(look->texture)).width / first * rows * scale);
        }
        break;
    }
    }
    return 0;
}

/* and how high */
int sub_1318C0(int ammo, AmmoLook *look)
{
    float scale = dword_4E68F0 * dword_4E68F8;
    char buffer[16];

    switch (look->kind) {
    case 1:
    case 5:
        sprintf(buffer, "%d", sub_1B58E0(ammo));
        return (int)(unsigned int)textHeight(buffer);
    case 2:
    case 6:
    case 8:
    case 9:
        if (look->texture != -1)
            return (int)(TEXTURE(texGetId(look->texture)).height * look->scale * scale);
        break;
    case 3:
        if (look->texture != -1)
            return (int)(TEXTURE(texGetId(look->texture)).height * scale * 0.6f);
        break;
    case 4:
        if (sub_1CDAE0() >= 2)
        {
            sprintf(buffer, "%d", sub_1B58E0(ammo));
            return (int)(unsigned int)textHeight(buffer);
        }
        if (look->texture != -1)
            return (int)(TEXTURE(texGetId(look->texture)).height * scale * 0.8f);
        break;
    case 0:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        return 0;
    }
    return 0;
}

/* a number beside the picture: left of it, or right-aligned */
void sub_131A20(int ammo, AmmoLook *look, int x, int y, int width, int number, int leftSide, float alpha)
{
    unsigned int shadow = (unsigned int)(alpha * 100.0f) & 0xFF;
    unsigned int back = (unsigned int)(alpha * 64.0f) & 0xFF;
    unsigned int colour;
    char *text;
    int left, halfHeight;
    int px, py;

    sub_19D70(1);
    if (look->colour != 0)
        colour = (unsigned int)((look->colour & 0xFF) * alpha) | (look->colour & 0xFFFFFF00);
    else
        colour = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
    text = strFormat("%d", number);
    width /= 2;
    halfHeight = sub_1318C0(ammo, look) / 2;
    if (leftSide)
        left = x - width;
    else
        left = (int)(unsigned int)((float)(x + width) - textWidth(text));
    y -= halfHeight;
    px = left;
    py = y;
    sub_42490(&px, &py, text, back);
    px = left;
    py = y;
    sub_41E30((float)left, (float)y, text, colour, shadow);
}

/* the picture, or the second one */
void sub_131B80(int ammo, AmmoLook *look, int x, int y, int second, float alpha)
{
    int texture;
    unsigned int colour;

    if (second) {
        texture = look->texture2;
        colour = look->colour2;
    } else {
        texture = look->texture;
        colour = look->colour;
    }
    if (texture != -1) {
        int id = texGetId(texture);
        int w = sub_131710(ammo, look, 0) / 2;
        int h = sub_1318C0(ammo, look) / 2;

        colour = colour ? (colour & 0xFFFFFF00) | (unsigned int)(alpha * 127.0f) : ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
        sub_1ED50(id);
        sub_1F090(x - w, y - h, x + w, y + h, 0, 0, TEXTURE(id).width << 4, TEXTURE(id).height << 4, colour);
    }
}

/* a bar with rounded ends that shows a part of the second picture over the first */
/* FORM UNCERTAIN: the original keeps w - end in [esp+2C], which a name fits as well as the repeated expression; with a local of ours, in two notations, every byte comes out too.
   Needed is x0 in front of x1 in the right arm (0x131D26). Found by trying many texts; the left sum is that of 0x131EC0 */
void sub_131C60(int ammo, AmmoLook *look, int x, int y, float part, int fromRight, float alpha)
{
    float scale = dword_4E68F0;

    if (look->texture != -1 && look->texture2 != -1) {
        int id = texGetId(look->texture2);
        int w = sub_131710(ammo, look, 0) / 2;
        int h = sub_1318C0(ammo, look) / 2;
        int height = TEXTURE(id).height;
        int width = TEXTURE(id).width;
        int end = (int)(scale * 8.0f);
        unsigned int colour = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
        int u1 = 8, u0 = 8;
        int x0, x1, v1;

        if (fromRight) {
            x0 = (int)(x + (w - end) - (w - end) * 2 * part);
            x1 = x + (w - end);
            u0 = (int)((width - 16) * part) + 8;
        } else {
            x0 = x - (w - end);
            x1 = (int)((w - end) * 2 * part + (x - (w - end)));
            u1 = (int)((width - 16) * part) + 8;
        }
        sub_19D70(1);
        sub_1ED50(id);
        v1 = height << 4;
        sub_1F090(x0, y - h, x1, y + h, u0 << 4, 0, u1 << 4, v1, colour);
        sub_1ED50(texGetId(look->texture));
        sub_1F090(x - w, y - h, x - (w - end), y + h, 0, 0, 128, v1, colour);
        sub_1F090(x + (w - end), y - h, x + w, y + h, (width - 8) << 4, 0, width << 4, v1, colour);
        sub_1F090(x - (w - end), y - h, x + (w - end), y + h, 128, 0, (width - 8) << 4, v1, colour);
    }
}

/* the part of the second picture that is left, over the first */
void sub_131EC0(int ammo, AmmoLook *look, int x, int y, float part, int unused, float alpha)
{
    if (look->texture2 != -1) {
        int id = texGetId(look->texture2);
        int w = sub_131710(ammo, look, 0) / 2;
        int h = sub_1318C0(ammo, look) / 2;

        sub_19D70(1);
        sub_1ED50(id);
        sub_1F090(x - w, y - h, (int)(w * 2 * part + (x - w)), y + h, 0, 0, (int)(TEXTURE(id).width * part) << 4, TEXTURE(id).height << 4,
                  ((int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00);
        sub_131B80(ammo, look, x, y, 0, alpha);
    }
}

/* rows of pictures, one for each round: those that are left, those that fly away, those that are gone */
void sub_131FC0(int ammo, AmmoLook *look, int x, int y, int count, int max, int flying, int fromRight, float alpha)
{
    if (look->texture != -1 && look->parts) {
        int first = look->parts[0];
        int i;
        int rows, columns, texture, width, height, part, half, h, halfHeight, odd, few;
        int x1, shown, left, drawn, x0;
        unsigned int colour, empty, low;
        float scale;

        i = -1;
        do {
            i++;
            for (rows = first << i; rows > 1; rows--)
                if (rows <= max && max % rows == 0)
                    break;
            columns = max / rows;
        } while (columns > 1 && columns > (first << i) >> 2);
        if (sub_1CDAE0() > 1 && columns > 1) {
            sub_131A20(ammo, look, x, y, sub_131710(ammo, look, max), count, 1 - fromRight, alpha);
            return;
        }
        colour = look->colour ? (unsigned int)((look->colour & 0xFF) * alpha) | (look->colour & 0xFFFFFF00) : ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
        empty = look->colour2 ? (unsigned int)((look->colour2 & 0xFF) * alpha) | (look->colour2 & 0xFFFFFF00) : ((unsigned int)(alpha * 31.0f) & 0xFF) | 0x7F7F7F00;
        few = count - 1 <= max >> 2;
        low = colour;
        if (few) {
            float mix = (SINE((1.0f / dword_4E8CEC) * dword_7DE318 * 12.566371f) + 1.0f) * 0.5f;

            low = sub_154D50(colour, ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F2F2F00, mix);
        }
        scale = look->scale * dword_4E68F0;
        texture = texGetId(look->texture);
        width = TEXTURE(texture).width;
        height = TEXTURE(texture).height;
        part = width / first;
        half = (int)(rows * part * scale * 0.5f);
        h = (int)(height * scale);
        halfHeight = h >> 1;
        odd = columns & 1;
        y += (h + 1) * ((columns - odd) >> 1) - (1 - odd) * halfHeight;
        sub_19D70(1);
        sub_1ED50(texture);
        first <<= i;
        width <<= i;
        shown = 0;
        left = 0;
        drawn = 0;
        while (shown < count) {
            left = count - shown;
            if (left >= rows) {
                sub_1F090(x - half, y - halfHeight, x + half, y + halfHeight, (first - rows) * part * 16, 0, width * 16, height * 16, colour);
                y += -1 - h;
                shown += rows;
            } else {
                drawn = (int)((float)left * part * scale);
                shown += left;
                if (fromRight) {
                    x1 = x + half;
                    x0 = x1 - drawn;
                } else {
                    x0 = x - half;
                    x1 = x0 + drawn;
                }
                if (few)
                    sub_1F090(x0, y - halfHeight, x1, y + halfHeight, (first - left) * part * 16, 0, width * 16, height * 16, low);
                else
                    sub_1F090(x0, y - halfHeight, x1, y + halfHeight, (first - left) * part * 16, 0, width * 16, height * 16, colour);
            }
        }
        if (flying) {
            int n = left + flying;

            while (flying--) {
                float size = part * scale;
                int top, at;

                n--;
                top = y - n / (rows + 1) * h;
                at = (int)((n % rows + 0.5f) * size);

                if (fromRight)
                    at = x + half - at;
                else
                    at = x - half + at;
                sub_131450(at, top, x, (int)size, halfHeight * 2, texture, part, 0.4f);
            }
        }
        if (left < rows) {
            left = rows - left;
            shown += left;
            drawn = 2 * half - drawn;
            if (fromRight) {
                x0 = x - half;
                x1 = x0 + drawn;
            } else {
                x1 = x + half;
                x0 = x1 - drawn;
            }
            sub_1F090(x0, y - halfHeight, x1, y + halfHeight, (first - left) * part * 16, 0, width * 16, height * 16, empty);
            y += -1 - h;
        }
        while (shown < max) {
            sub_1F090(x - half, y - halfHeight, x + half, y + halfHeight, (first - rows) * part * 16, 0, width * 16, height * 16, empty);
            y += -1 - h;
            shown += rows;
        }
    }
}

/* a weapon's rounds as a box: what is loaded in a field that fills or empties, the rest as a number, the picture of the ammunition */
static void sub_1325D0(int clip, int ammo, AmmoLook *look, float x, int row, int rounds, int loaded, int fromRight, float alpha, Gun *gun, HeldGun *held)
{
    AmmoBox *box = &dword_4E7348[look->kind - 10];
    int blend = sub_19650(0);
    int filter = sub_19D70(1);
    int address = sub_1ED60(1);
    int font = textSetFont(dword_4E7278);
    int players = sub_1CDAE0();
    float size = players == 4 || (players == 3 && dword_7B0C7C && dword_7B0C7C->controller > 0) ? (sub_3C420() ? 0.933f : 0.8f) : 1.0f;
    float sx = (fromRight ? -1.0f : 1.0f) * dword_4E68F4 * size;
    float sy = dword_4E68F8 * size;
    float base = (float)(dword_7E71C8->y1 - dword_7A614C) - row * sy * 49.0f;
    float mid = base - sy * 22.5f;
    float pulse = (SINE((1.0f / dword_4E8CEC) * dword_7DE318 * 6.2831855f) + 1.0f) * 0.5f;
    int low = 0;
    int column, number;

    if (clip > 1) {
        if (clip < 4)
            low = loaded <= 1;
        else if (clip < 8)
            low = loaded <= 2;
        else if (clip <= 16)
            low = loaded <= 4;
        else
            low = loaded <= 8;
    }
    if (box->texture != -1) {
        float part, strength, level;
        int texture;
        int height;
        float x1;
        unsigned int colour;
        int width;
        unsigned int none, back;
        int full, rest, soft, glow;

        texture = texGetId(box->texture);
        width = TEXTURE(texture).width;
        height = TEXTURE(texture).height;
        x1 = width * sx + x;
        part = 0.0f;
        strength = alpha;
        none = SWAP_COLOUR((unsigned int)sub_12CBB0(0));
        back = SWAP_COLOUR((unsigned int)sub_12CBB0((int)(alpha * 24.0f)));
        switch (look->kind) {
        case 13:
            part = (float)rounds / sub_1B58E0(ammo);
            break;
        case 16:
            strength = (gun ? (float)sqrt(gun->unkBC) : 1.0f) * alpha;
            part = held->charge;
            break;
        case 14:
        case 15:
            part = held->charge * 1.1111112f;
            break;
        }
        glow = (int)(MIN(part * 10.0f, 1.0f) * strength * 64.0f);
        colour = SWAP_COLOUR((unsigned int)sub_12CBB0(glow));
        full = (int)(MIN(MAX(0.0f, part), 1.0f) * 45.0f);
        rest = height - full;
        soft = rest;
        if (rest >= 8)
            soft = 8;
        sub_1ED50(texture);
        level = base - full * sy;
        sub_1BA70(x, base, x1, level, 0, height << 4, width << 4, rest * 16, colour, colour, colour, colour);
        sub_1BA70(x, level, x1, base - (full + soft) * sy, 0, rest * 16, width << 4, (height - soft - full) << 4, colour, colour, none, none);
        sub_1ED50(texGetId(200));
        sub_1BA70(x, base - height * sy, x1, base, 0, 0, width << 4, height << 4, back, back, back, back);
        column = 36;
        number = 68;
    } else {
        float x2;
        float top;
        float bottom;
        float bottom2;
        int height;
        float x1;
        float top2;
        int texture;
        int width;
        unsigned int colour;

        texture = texGetId(219);
        width = TEXTURE(texture).width;
        height = TEXTURE(texture).height;
        x1 = width * sx + x;
        top = mid - sy * 28.5f;
        bottom = sy * 28.5f + mid;
        top2 = height * sy + top;
        bottom2 = bottom - height * sy;
        colour = SWAP_COLOUR((unsigned int)sub_12CBB0((int)(alpha * 48.0f)));
        if (low)
            colour = sub_154D50(colour, ((unsigned int)(alpha * 96.0f) << 24) | 0x7F, pulse);
        sub_1ED50(texture);
        sub_1BA70(x, top, x1, top2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
        sub_1BA70(x, bottom, x1, bottom2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
        if (!(box->flags & 2))
            sub_1BA70(x, top2, x1, bottom2, 0, height << 4, width << 4, height << 4, colour, colour, colour, colour);
        if (width < 16) {
            x2 = (16 - width) * sx + x1;
            sub_1BA70(x1, top, x2, top2, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
            sub_1BA70(x1, bottom, x2, bottom2, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
        }
        if (look->kind == 17) {
            float part = CLAMP_UNIT(held ? held->charge : 0.0f);
            float side;
            float inner = top2 - sy * 6.0f;
            float inner2 = sy * 6.0f + bottom2;

            sub_19650(0);
            sub_19D70(14);
            sub_1ED60(3);
            sub_1ED50(texGetId(0));
            side = sx * 16.0f + x;
            sub_1BA70(x, inner, side, inner2, 0, 0, 0, 0, 0, 0, 0, 0);
            sub_1ED50(texGetId(248));
            sub_1BA70(x, top, x1, top2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
            sub_1BA70(x, bottom, x1, bottom2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
            sub_1BA70(x, top2, x1, bottom2, 0, height << 4, width << 4, height << 4, colour, colour, colour, colour);
            if (width < 16) {
                x2 = (16 - width) * sx + x1;
                sub_1BA70(x1, top, x2, top2, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
                sub_1BA70(x1, bottom, x2, bottom2, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
            }
            sub_1ED60(1);
            sub_19D70(6);
            sub_1ED50(texGetId(0));
            sub_1BA70(x, inner, side, inner2, 0, 0, 0, 0, 0x7F000000, 0x7F000000, 0x7F000000, 0x7F000000);
            colour = ((unsigned char)MAX(0, MIN((unsigned char)(((SINE((1.0f / dword_4E8CEC) * dword_7DE318 * 4.0f) + 1.0f) * 0.5f) * 64.0f), 127)) << 8) | 0x7F00007F;
            sub_1BA70(x, inner2 - (inner2 - inner) * part, side, inner2, 0, 0, 0, 0, colour, colour, colour, colour);
            sub_19D70(1);
        }
        column = 20;
        number = 52;
    }
    if (box->flags & 2) {
        char *text;
        float back;

        if (look->kind == 18) {
            if (gun->mode == 1 && gun->anim != 7 && gun->anim != 25)
                text = strFormat("1");
            else
                text = strFormat("0");
        } else {
            text = strFormat("%d", loaded);
        }
        back = fromRight ? textWidth(text) : 0.0f;
        sub_41E30(x - back, mid - flt_7E7264 * 0.5f, text, ((unsigned int)(alpha * 96.0f) & 0xFF) | 0x7F7F7F00, (unsigned int)(alpha * 64.0f) & 0xFF);
    }
    {
    float top2;
    int texture;
    int height;
    float x2;
    int width;
    float top;
    float x1;
    float bottom;
    unsigned int colour;
    float bottom2;
    texture = texGetId(219);
    width = TEXTURE(texture).width;
    height = TEXTURE(texture).height;
    x1 = (column + 38) * sx + x;
    x2 = (column - width + 38) * sx + x;
    top = mid - sy * 28.5f;
    bottom = sy * 28.5f + mid;
    top2 = height * sy + top;
    bottom2 = bottom - height * sy;
    colour = SWAP_COLOUR((unsigned int)sub_12CBB0((int)(alpha * 48.0f)));
    sub_1ED50(texture);
    sub_1BA70(x1, top, x2, top2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    sub_1BA70(x1, bottom, x2, bottom2, 0, 0, width << 4, height << 4, colour, colour, colour, colour);
    if (!(box->flags & 1))
        sub_1BA70(x1, top2, x2, bottom2, 0, height << 4, width << 4, height << 4, colour, colour, colour, colour);
    if (width < 38) {
        float x3 = x2 - (38 - width) * sx;

        sub_1BA70(x2, top, x3, top2, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
        sub_1BA70(x2, bottom, x3, bottom2, width << 4, 0, width << 4, height << 4, colour, colour, colour, colour);
    }
    if (box->flags & 1) {
        char *text = strFormat("%d", rounds);
        float back = fromRight ? textWidth(text) : 0.0f;

        sub_41E30(number * sx + x - back, mid - flt_7E7264 * 0.5f, text, ((unsigned int)(alpha * 96.0f) & 0xFF) | 0x7F7F7F00,
                  (unsigned int)(alpha * 64.0f) & 0xFF);
    }
    }
    if (dword_4EA3F8[ammo].picture != -1) {
        int width;
        int texture;
        int height;
        unsigned int colour;

        texture = texGetId(dword_4EA3F8[ammo].picture);
        width = TEXTURE(texture).width;
        height = TEXTURE(texture).height;
        colour = SWAP_COLOUR((unsigned int)sub_12CBB0((int)(alpha * 96.0f)));
        sub_1ED50(texture);
        sub_1BA70((column + width) * sx + x, mid - (height >> 1) * sy, column * sx + x, (height >> 1) * sy + mid, 0, 0, width * 16, height * 16,
                  colour, colour, colour, colour);
    }
    sub_19650(blend);
    sub_19D70(filter);
    sub_1ED60(address);
    textSetFont(font);
}

/* the rounds of the weapon in one hand: up to four pictures beside each other for each of its two kinds of ammunition */
static void sub_1334D0(Chr *chr, Unit *unit, Gun *gun, HeldGun *held, int side)
{
    if (dword_7B0C7C->controller >= 0) {
        Hud *hud = &g_huds[dword_7B0C7C->controller];
        int fromRight = side == 1;
        int numberWidth = 0;
        Chr *own = dword_7B0C7C->prop->chr;

        if (held->weapon != -1) {
            float alpha = sub_1B5880(gun) ? 1.0f : *(float *)&hud->unk04;
            float scale = dword_4E68F0;
            int x = fromRight ? dword_7E71C8->x1 - dword_7A6148 : dword_7E71C8->x0 + dword_7A6140;
            WeaponDef *def = &off_4F9BAC[held->weapon];
            int y, second;

            if (sub_1CDAE0() <= 2)
                textSetFont(4);
            else
                textSetFont(1);
            y = dword_7E71C8->y1 - LINE_HEIGHT() / 2 - dword_7A614C;
            if (side == 2 && sub_1B6C50(dword_7B0C7C->gun, own->gun))
                y -= LINE_HEIGHT();
            for (second = 0; second < 2; second++) {
                int ammo = !second ? def->ammo : def->ammo2;

                if (ammo > 0 && ammo < 44) {
                    int shoots = 0;
                    int clip, rounds, i, at;

                    if (gun && gun->fireMode == second && gun->unk68)
                        shoots = 1;
                    clip = !second ? def->clipSize : def->clipSize2;
                    if (chr)
                        rounds = chr->ammo[ammo];
                    else if (unit)
                        rounds = unit->rounds[ammo];
                    else
                        rounds = 0;
                    at = x;
                    for (i = 0; i < 4; i++) {
                        AmmoLook *look = &AMMO_LOOKS(ammo)[i];
                        int width, step;

                        if (!look->kind)
                            break;
                        if ((g_gameFlags & 0x100) && look->kind != 6 && look->kind != 8)
                            continue;
                        width = look->width ? (int)(look->width * scale) : sub_131710(ammo, look, clip);
                        if (look->kind == 1) {
                            if (!second)
                                numberWidth = width;
                            else
                                width = numberWidth;
                        }
                        step = width / 2 + 2;
                        if (fromRight)
                            step = -step;
                        at += step;
                        switch (look->kind) {
                        case 1:
                            sub_131A20(ammo, look, at, y, width, rounds, fromRight, alpha);
                            break;
                        case 2:
                            sub_19D70(1);
                            sub_131B80(ammo, look, at, y, 0, alpha);
                            break;
                        case 3:
                            sub_131C60(ammo, look, at, y, (float)rounds / sub_1B58E0(ammo), fromRight, alpha);
                            break;
                        case 4:
                            sub_131FC0(ammo, look, at, y, held->ammo[ammo], clip, shoots, fromRight, alpha);
                            break;
                        case 5:
                            sub_131A20(ammo, look, at, y, width, held->ammo[ammo], 1 - fromRight, alpha);
                            break;
                        case 6:
                        case 8:
                            sub_131EC0(ammo, look, at, y, MIN(held->charge * 1.1111112f, 1.0f), fromRight, alpha);
                            break;
                        case 9:
                            sub_131EC0(ammo, look, at, y, held->charge, fromRight, (float)sqrt(gun->unkBC) * alpha);
                            break;
                        case 10:
                        case 11:
                        case 12:
                        case 13:
                        case 14:
                        case 15:
                        case 16:
                        case 17:
                        case 18:
                            sub_1325D0(clip, ammo, look, (float)x, ((unsigned char *)&hud->unk174C)[fromRight], rounds, held->ammo[ammo], fromRight, alpha,
                                       gun, held);
                            ((unsigned char *)&hud->unk174C)[fromRight]++;
                            break;
                        }
                        at += step;
                    }
                    if (!fromRight)
                        break;
                    y -= LINE_HEIGHT();
                }
            }
            sub_131510();
        }
    }
}

typedef struct Blip { float angle, distance; int colour, texture; } Blip;       /* a mark on the radar; distance 1: at the edge */
extern Blip unk_7A5DC0[];
static int dword_7490F8;        /* number of marks */

/* one mark more on the radar */
static void sub_1339E0(Vec3 *pos, int colour, int texture)
{
    float heading = dword_7B0C7C->yaw * 0.017453292f;
    float x = pos->x - dword_7B0C7C->unk0A8;
    Blip *blip = &unk_7A5DC0[dword_7490F8];
    float z = 0.0f - (pos->z - dword_7B0C7C->unk0B0);

    if ((g_gameFlags & 0x40) && dword_7DE470 == 15)
        blip->distance = (float)sqrt(z * z + x * x) * 0.05f;
    else
        blip->distance = (float)sqrt(z * z + x * x) * 0.02f;
    blip->angle = (float)atan2(z, x) - heading;
    blip->colour = colour;
    blip->texture = texture;
    dword_7490F8++;
}

#define RADAR_COLOUR() sub_12CBB0(63)
#define IS_SHOWN(prop) ((prop) && ((prop)->flags & 1))
#define BLINK(colour) ((dword_7497B0 & 0x10) ? (colour) : 0)

static __inline Prop *propOf(unsigned int *id)
{
    if (*id) {
        Prop *prop = &g_props[*id >> 22];
        if (prop->id == *id)
            return prop;
        *id = 0;
    }
    return 0;
}

static __inline void scale3(Vec3 *v, float x, float y, float z)
{
    v->x *= x;
    v->y *= y;
    v->z *= z;
}

static __inline void add3(Vec3 *v, float x, float y, float z)
{
    v->x += x;
    v->y += y;
    v->z += z;
}

static __inline void vmul(Vec3 *v, Vec3 *s)
{
    v->x *= s->x;
    v->y *= s->y;
    v->z *= s->z;
}

static __inline void vadd(Vec3 *v, Vec3 *s)
{
    v->x += s->x;
    v->y += s->y;
    v->z += s->z;
}

static __inline Vec3 *vec(Vec3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
    return v;
}

static __inline void vsum(Vec3 *o, Vec3 *v, Vec3 *s)
{
    o->x = v->x + s->x;
    o->y = v->y + s->y;
    o->z = v->z + s->z;
}

static __inline float wrap360(float a)
{
    return a - ((float)floor(a / 360.0f)) * 360.0f;
}

#define TURN(from, to) (mathWrapDiff(from, to, 0.0f, 360.0f))    /* degrees, the short way round */

/* the radar in the upper right corner: marks for the others and for what the mode is about, the arrow to the target. The result is half its height, nobody reads it */
/* NONMATCHING: 59 of 1,155 instructions, 25 without registers and stack slots, size the same. That the corners are float[3] is a lead from the symbols of TimeSplitters 2, another game of the same engine; the original's frame does not tell it from Vec3.
   Left: operand orders of products and sums; difftest INCOMPLETE (seeds 1, 77, 5303: 3, 5 and 2 runs the same,
   none different, limits hit, 1% executed); 1,000 made-up records, 99% of the code, none different. TURN at the arrow is a guess: this file names the step in sub_1353B0; with the call written out
   here 36 instead of 34 differed in an earlier text (1344de: a copy of a register stands too early then). halfX and halfY are guesses: the original has the middle first in x + halfX (134ab4, 134c79), and that comes only where halfX
   is set in front of x. halfY is worked out at the head like halfX, beside high with the same value; that it was set there is a guess, shown is only the order of the two sums (134aa1, 134c66). The disc works its half width out again, as the original does (134228) */
int sub_133AB0(void)
{
    Hud  *hud;
    Chr  *chr;
    Prop *list[60];
    Prop *target;
    int   i, flash, texture;
    float size, x, y, high, goal, turn, s, c;
    float a[3], b[3], d[3], e[3];
    float angle, halfX, halfY;

    if (dword_7B0C7C->controller >= 0) {
    hud = &g_huds[dword_7B0C7C->controller];
    chr = dword_7B0C7C->prop->chr;
    flash = (int)(clampFloat(SINE((1.0f / (float)dword_4E8CEC) * (float)dword_7DE318 * 9.424778f) * 0.5f + 0.5f, 0.0f, 1.0f) * 127.0f);
    dword_7490F8 = 0;
    sub_19D70(1);
    for (i = 0; i < dword_7A2958 + g_numPlayers; i++) {
        Chr  *other;
        Prop *prop;
        if (i >= 52)
            break;
        other = &g_chrs[i];
        prop = other->prop;
        if (prop && sub_3568C0(i) && i != dword_7B0C7C->num && (byte_7DE455 == 10 ? other->flags10 : other->flags18)
            && !sub_174E0(other, 1) && !sub_17540(other, 0x10000) && sub_22DF30((int **)other) && (!dword_7DE474 || g_chrs[i].score)
            && (!netIsActive() || !unk_777240[i].client || (dword_774180[unk_777240[i].client->index].flags & 0x10))) {
            int colour;
            if (byte_7DE456 == 18) {
                if (g_chrs[i].prop == dword_7DE320)
                    colour = dword_4D1E38[1].colour;
                else
                    colour = dword_4D1E38[0].colour;
            } else if ((g_gameFlags & 0x40) && dword_7DE470 == 15) {
                unsigned int part = (unsigned int)((other->unk9E0 * 0.6666667f) * 127.0f);
                unsigned int green = part & 0xFF;
                unsigned int red = 127 - part;
                colour = red << 24 | green << 16 | 0x64;
            } else if (g_gameFlags & 1)
                colour = g_chrs[i].colour;
            else
                colour = dword_4D1E38[0].colour;
            sub_1339E0(&prop->pos, colour, texGetId(254));
        }
    }
    {
        PlacedProp *p;
        for (p = dword_7A20C0; p; p = p->next) {
            if (sub_179F70(p->prop, 0))
                sub_1339E0(&p->prop->pos, (flash & 0xFF) | 0x60306000, texGetId(254));
            else
                sub_1339E0(&p->prop->pos, 0x6030607F, texGetId(254));
        }
    }
    if (byte_7DE455 == 1) {
        int j;
        for (j = 0; j < 6; j++) {
            Prop *prop;
            int   colour;
            if (i >= 52)
                break;
            prop = dword_7A2BE0[j].prop;
            colour = BLINK(0x7F7F7F7F);
            if (IS_SHOWN(prop))
                sub_1339E0(&prop->pos, colour, texGetId(255));
        }
    } else if (byte_7DE455 == 2) {
        if (52 - i >= 4 && byte_7DE403 >= 2) {
            int       colour2 = (dword_4D1E38[1].colour & 0xFFFFFF00) | flash;
            int       colour1 = (dword_4D1E38[0].colour & 0xFFFFFF00) | flash;
            PathNode *node1 = pathGetNode(sub_2744C0(1));
            PathNode *node2 = pathGetNode(sub_2744C0(2));
            Prop     *flag2 = sub_2744E0(2);
            Prop     *flag1 = sub_2744E0(1);
            if (node1)
                sub_1339E0(&node1->pos, 0x7F, texGetId(255));
            if (node2)
                sub_1339E0(&node2->pos, 0x7F, texGetId(255));
            if (IS_SHOWN(flag2))
                sub_1339E0(&flag2->pos, colour2, texGetId(255));
            if (IS_SHOWN(flag1))
                sub_1339E0(&flag1->pos, colour1, texGetId(255));
        }
    }
    if (byte_7DE455 == 6) {
        int j;
        for (j = 0; j < dword_74C394; j++) {
            Prop *prop;
            if (i >= 52)
                break;
            prop = dword_7A2C60[j].prop;
            if (prop) {
                int colour;
                if (prop->pickup->team == 1)
                    colour = BLINK(0x7F1E1E5A);
                else if (prop->pickup->team == 2)
                    colour = BLINK(0x1E1E7F5A);
                else
                    colour = BLINK(0x1E7F1E5A);
                sub_1339E0(&prop->pos, colour, texGetId(255));
            }
        }
    }
    if (g_gameFlags & 0x40) {
        if (dword_7DE470 == 10) {
            int j, n = propGroupList('APOT', list, 60);
            for (j = 0; j < n; j++)
                if (list[j]->obj->shownParts == 2 && IS_SHOWN(list[j]))
                    sub_1339E0(&list[j]->pos, 0x7F1E1E5A, texGetId(255));
        }
        if (dword_7DE470 == 11) {
            int j, n = propGroupList('BTTL', list, 60);
            for (j = 0; j < n; j++)
                if (IS_SHOWN(list[j])) {
                    int colour = absf(list[j]->pos.y - dword_7B0C7C->unk0AC) < 1.5f ? 0x1E7F1E5A : 0x1E7F1E28;
                    sub_1339E0(&list[j]->pos, colour, texGetId(254));
                }
        }
        if (dword_7DE470 == 20) {
            int j, n = propGroupList('PLNE', list, 60);
            for (j = 0; j < n; j++)
                if (IS_SHOWN(list[j]))
                    sub_1339E0(&list[j]->pos, 0x1E1E7F5A, texGetId(255));
        }
    }
    size = dword_7E71C8->smallX ? 30.0f : 35.0f;
    halfX = size * dword_4E68F4;
    halfY = size * dword_4E68F8;
    high = size * dword_4E68F8;
    x = (float)(dword_7E71C8->x1 - dword_7A6148) - halfX;
    y = (float)(dword_7E71C8->y0 + dword_7A6144) + halfY;
    texture = texGetId(250);
    sub_1ED50(texture);
    {
        int colour = RADAR_COLOUR();
        TexInfo *info = &TEXTURE(texture);

        sub_1B7B0(x - size * dword_4E68F4, y - high, size * dword_4E68F4 + x, y + high, 0, 0, info->width << 4, info->height << 4, colour);
    }
    target = propOf(&chr->unk090);
    goal = 0.0f;
    if (target && target->kind == 8 && target != chr->prop) {
        Chr *his = target->chr;
        Vec3 way;
        if (!(his->flags24 & 8)) {
        way.x = his->neckPos.x - chr->neckPos.x;
        way.z = his->neckPos.z - chr->neckPos.z;
        if (way.x * way.x + way.z * way.z < 2500.0f)
            goal = dword_7B0C7C->yaw - (float)atan2(way.x, way.z) * 57.295776f;
        }
    }
    turn = wrap360(dword_748000[dword_7B0C7C->controller]);
    goal = wrap360(goal - 45.0f);
    angle = wrap360(TURN(turn, goal) * (TICK * 8.0f) + turn);
    dword_748000[dword_7B0C7C->controller] = angle;
    c = COSINE(angle * 0.017453292f) * size * 1.3f;
    s = SINE(angle * 0.017453292f) * size * 1.3f;
    texture = texGetId(252);
    sub_1ED50(texture);
    a[0] = c * dword_4E68F4 + x;
    a[1] = s * dword_4E68F8 + y;
    a[2] = 1.0f;
    b[0] = s * dword_4E68F4 + x;
    b[1] = y - c * dword_4E68F8;
    b[2] = 1.0f;
    d[0] = x - s * dword_4E68F4;
    d[1] = c * dword_4E68F8 + y;
    d[2] = 1.0f;
    e[0] = x - c * dword_4E68F4;
    e[1] = y - s * dword_4E68F8;
    e[2] = 1.0f;
    sub_167B0(TEXTURE(texture).width, TEXTURE(texture).height, sub_12CC30(63), (Vec3 *)a, (Vec3 *)b, (Vec3 *)d, (Vec3 *)e);
    sub_1ED50(texGetId(254));
    sub_1F090((int)(x - 2.0f), (int)(y - 2.0f), (int)(x + 2.0f), (int)(y + 2.0f), 0, 0, 80, 80, 0x7F7F7F80);
    sub_19D70(1);
    for (i = 0; i < dword_7490F8; i++) {
        unsigned int colour = unk_7A5DC0[i].colour;
        if (colour) {
            float alpha = 1.0f;
            colour = (colour & 0xFFFFFF00) | (unsigned int)((colour & 0xFF) * alpha);
            if (unk_7A5DC0[i].distance >= 1.0f) {
                float length = dword_4E68F0 * 8.0f;
                float m[16];
                Vec3  at;
                sub_153490(m, 6.2831855f - unk_7A5DC0[i].angle + 1.5707964f);
                a[0] = -4.0f;
                a[1] = length + size;
                a[2] = 1.0f;
                b[0] = 4.0f;
                b[1] = length + size;
                b[2] = 1.0f;
                d[0] = -4.0f;
                d[1] = size;
                d[2] = 1.0f;
                e[0] = 4.0f;
                e[1] = size;
                e[2] = 1.0f;
                matRotateVec(m, (Vec3 *)a);
                matRotateVec(m, (Vec3 *)b);
                matRotateVec(m, (Vec3 *)d);
                matRotateVec(m, (Vec3 *)e);
                a[0] *= dword_4E68F4;
                b[0] *= dword_4E68F4;
                d[0] *= dword_4E68F4;
                e[0] *= dword_4E68F4;
                a[1] *= dword_4E68F8;
                b[1] *= dword_4E68F8;
                d[1] *= dword_4E68F8;
                e[1] *= dword_4E68F8;
                vec(&at, x, y, 0.0f);
                vadd((Vec3 *)a, &at);
                vadd((Vec3 *)b, &at);
                vadd((Vec3 *)d, &at);
                vadd((Vec3 *)e, &at);
                texture = texGetId(253);
                sub_1ED50(texture);
                sub_167B0(TEXTURE(texture).width, TEXTURE(texture).height, SWAP_COLOUR(colour), (Vec3 *)a, (Vec3 *)b, (Vec3 *)d, (Vec3 *)e);
            } else {
                float atX = x - ((COSINE(unk_7A5DC0[i].angle) * unk_7A5DC0[i].distance) * size) * dword_4E68F4;
                float atY = ((SINE(unk_7A5DC0[i].angle) * unk_7A5DC0[i].distance) * size) * dword_4E68F8 + y;
                sub_1ED50(unk_7A5DC0[i].texture);
                halfY = dword_4E68F8 * 2.5f;
                halfX = dword_4E68F4 * 2.5f;
                sub_1B7B0(atX - halfX, atY - halfY, atX + halfX, atY + halfY, 0, 0, 80, 80, colour);
            }
        }
    }
    if (hud->unk002Cf > 0.01f) {
        unsigned int colour = sub_12CBB0(80);
        float part = hud->unk002Cf * 0.71428573f;
        float alpha, radius;
        if (part > 1.0f)
            part = 1.0f;
        radius = SINE(part * 1.5707964f) * size;
        alpha = SINE(part * 3.1415927f);
        texture = texGetId(251);
        sub_1ED50(texture);
        halfY = radius * dword_4E68F8;
        halfX = radius * dword_4E68F4;
        sub_1B7B0(x - halfX, y - halfY, x + halfX, y + halfY, 0, 0,
                  TEXTURE(texture).width << 4, TEXTURE(texture).height << 4, (colour & 0xFFFFFF00) | (unsigned int)((colour & 0xFF) * alpha));
        if (hud->unk002Cf >= 1.4f)
            hud->unk002Cf = -0.5f;
    }
    return (int)high;
    }
    return 0;
}

void sub_134CE0(void)
{
    int i;
    for (i = 0; i < dword_4E8CF4; i++) {
        flt_747880[i] = sub_153BD0() * 1.5f;
        dword_748010[i] = localRand() % 5;
        dword_748790[i] = (float)i;
    }
}

/* lines that run down the picture: the strength of each line of the screen */
void sub_134D30(void)
{
    int n = dword_4E8CF4;
    int i;

    for (i = 0; i < n; i++)
        dword_7451B0[i] = 0;
    for (i = 0; i < n; i++) {
        dword_7451B0[(int)dword_748790[i]] += dword_748010[i];
        dword_748790[i] += flt_747880[i];
        if (dword_748790[i] >= n)
            dword_748790[i] -= n;
    }
}

void sub_134DC0(void)
{
    int y;

    for (y = dword_7E71C8->y0; y < dword_7E71C8->y1; y++) {
        int c = MIN(dword_7451B0[y], 127);
        int half = (int)(c * 0.5f);

        if (y - 1 >= dword_7E71C8->y0)
            sub_1EFB0(dword_7E71C8->x0, y - 1, dword_7E71C8->x1 + 1, y, half & 0xFF);
        sub_1EFB0(dword_7E71C8->x0, y, dword_7E71C8->x1 + 1, y + 1, c & 0xFF);
        if (y + 1 < dword_7E71C8->y1)
            sub_1EFB0(dword_7E71C8->x0, y + 1, dword_7E71C8->x1 + 1, y + 2, half & 0xFF);
    }
}

/* two needles of the weapon in his hand: 9 his health and that of a second prop, 10 and 8 chance (8 with where he aims).
   level goes slowly to goal */
void sub_134EA0(void)
{
    if (dword_7B0C7C->controller >= 0) {
        Hud *hud = &g_huds[dword_7B0C7C->controller];
        Chr *chr = dword_7B0C7C->prop->chr;
        int  i;

        if (hud->weapon == 9) {
            hud->needleGoal[0] = dword_7B0C7C->prop->health / dword_7B0C7C->prop->maxHealth;
            hud->needleGoal[1] = 0.0f;
            if (dword_7B0C7C->target)
                hud->needleGoal[1] = dword_7B0C7C->target->health / dword_7B0C7C->target->maxHealth;
            NEEDLE(hud, 0, 0.01f, 0.0012f)
            NEEDLE(hud, 1, 0.01f, 0.0012f)
        } else if (hud->weapon == 10 && dword_4E7944) {
            for (i = 0; i < 2; i++) {
                float speed = i == 0 ? 0.05f : 0.025f;

                if (chr->unkC14 && chr->unkC14->health > 0.0f) {
                    if (hud->needleGoal[i] == hud->needle[i])
                        hud->needleGoal[i] = syncRand() * 2.3283064e-10f;
                } else {
                    hud->needleGoal[i] = 0.0f;
                }
                NEEDLE(hud, i, speed, speed)
            }
        } else if (hud->weapon == 8 && dword_4E7944) {
            float aim[2], up;

            up = dword_7B0C7C->unkF70 * 3.0f;

            aim[0] = dword_7B0C7C->unkF6C * 3.0f;
            aim[1] = 0.0f - up;
            for (i = 0; i < 2; i++) {
                float speed = i == 0 ? 0.05f : 0.025f;

                if (hud->needleGoal[i] == hud->needle[i])
                    hud->needleGoal[i] = (syncRand() * 2.3283064e-10f - 0.5f) * 0.3f + aim[i] * 0.8f + 0.5f;
                NEEDLE(hud, i, speed, speed)
            }
        }
    }
}

/* the mark of where the unit he sits in aims, and its rounds */
void sub_1353B0(void)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    int w = (int)(dword_4E68F4 * 15.0f);
    int h = (int)(dword_4E68F8 * 15.0f);

    if (chr && chr->unkC14) {
        Unit *unit = chr->unkC14->unit;

        if (unit) {
            WeaponDef *def = &off_4F9BAC[unit->gun->weapon];
            int ammo, y, texture, cx, cy, x;
            float pitch, a;
            Camera *view;
            char buffer[128];

            textSetFont(21);
            ammo = def->ammo;
            y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - flt_7E7264 - 12.0f);
            if (ammo > 0 && ammo < 44) {
                int width = sub_1316A0(sub_1B58E0(ammo));

                sprintf(buffer, "%d", unit->rounds[ammo]);
                sub_41DC0((float)(dword_7E71C8->x1 - dword_7A6148 - width - 40), (float)y, buffer, 0x7F7F7F80);
            }
            texture = texGetId(281);
            cx = ((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) >> 1) + dword_7E71C8->x0 + dword_7A6140;
            cy = ((dword_7E71C8->y1 - dword_7E71C8->y0 - dword_7A6144 - dword_7A614C) >> 1) + dword_7E71C8->y0 + dword_7A6144;
            sub_153CD0(&dword_7B0C7C->view->unk334, 0, &pitch);
            a = TURN(unit->unk24, pitch);
            x = (int)(((a * 0.017453292f) * 0.63661975f) * dword_7E71C8->width + cx);
            view = dword_7E71C8;
            y = (int)(cy - ((TURN(unit->unk1C, 0.0f - dword_7B0C7C->pitch) * 0.017453292f) * 0.48228768f) * view->height);
            sub_19D70(2);
            sub_1ED50(texture);
            sub_1F090(x - w, y - h, x + w, y + h, 0, 0, TEXTURE(texture).width << 4, TEXTURE(texture).height << 4, 0x192332DC);
        }
    }
}

/* which buttons do what in the unit he sits in */
void sub_135620(void)
{
    Prop *prop = dword_7B0C7C->prop->chr->unkC14;
    Unit *unit = prop->unit;
    float alpha = 1.0f;
    int more = sub_243040(prop);
    char *first, *second = 0;
    unsigned int colour, shadow;
    char buffer[256];

    if (unit->unkDC < 2.0f)
        alpha = unit->unkDC * 0.5f;
    colour = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x64646400;
    shadow = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x1E1E1E00;
    if (unit->flags & 4) {
        if (unit->state == 1) {
            first = sub_3D7B0(5634);
            if (more)
                second = sub_3D7B0(5635);
        } else {
            first = sub_3D7B0(5634);
            if (more)
                second = sub_3D7B0(5636);
        }
    } else {
        if (unit->state == 1) {
            first = sub_3D7B0(5631);
            if (more)
                second = sub_3D7B0(5632);
        } else {
            first = sub_3D7B0(5631);
            if (more)
                second = sub_3D7B0(5633);
        }
    }
    if (first) {
        int x = dword_7E71C8->x0 + dword_7A6140;
        int y;

        if (sub_1CDAE0() <= 2)
            textSetFont(dword_4E7278);
        else
            textSetFont(dword_4E7278);
        y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - flt_7E7264 * 2.2f);
        sub_42D10(S32(dword_7B0C7C, 0x20), buffer);
        strcat(buffer, first + 2);
        sub_41E30((float)x, (float)y, buffer, colour, shadow);
        if (second) {
            y = (int)(flt_7E7264 * 1.1f + (float)y);
            sub_42D10(S32(dword_7B0C7C, 0x24), buffer);
            strcat(buffer, second + 2);
            sub_41E30((float)x, (float)y, buffer, colour, shadow);
        }
    }
}

/* how far the scope is drawn in: a mark that turns, and a scale on both sides */
void sub_1358A0(float x, float y)
{
    float zoom;
    int end, notch, mark, endWidth, endHeight, markWidth, markHeight;
    float size, sx, sy, cx, cy, top, bottom, sine, cosine, ax, ay, bx, by;
    unsigned int colour;

    if (!dword_7B0C7C || !dword_7B0C7C->view || !(dword_7B0C7C->flags & 0x20))
        return;
    zoom = 0.0f;
    if (dword_7B0C7C->prop) {
        Chr *chr = dword_7B0C7C->prop->chr;

        if (chr) {
            int weapon = chr->gun[1].weapon;

            if (weapon >= 0 && weapon < 66 && off_4F9BAC[weapon].viewScale[1] - off_4F9BAC[weapon].viewScale[2] > 0.00001f) {
                zoom = (dword_7B0C7C->view->fov - dword_7B0C7C->view->widestFov) / (dword_7B0C7C->view->narrowestFov - dword_7B0C7C->view->widestFov);
                zoom = zoom > 1.0f ? 1.0f : zoom < 0.0f ? 0.0f : zoom > 1.0f ? 1.0f : zoom;
            }
        }
    }
    end = texGetId(211);
    notch = texGetId(212);
    mark = texGetId(210);
    size = sub_1CDAE0() < 3 || (sub_1CDAE0() == 3 && !dword_7B0C7C->controller) ? 1.0f : 0.5f;
    sx = dword_4E68F4 * size;
    sy = dword_4E68F8 * size;
    cx = dword_7B0C7C->settings->unk74 == 2 ? x : (float)(((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) >> 1) + dword_7E71C8->x0 + dword_7A6140);
    cy = dword_7B0C7C->settings->unk74 == 2 ? y : (float)(((dword_7E71C8->y1 - dword_7E71C8->y0 - dword_7A6144 - dword_7A614C) >> 1) + dword_7E71C8->y0 + dword_7A6144);
    endWidth = TEXTURE(end).width;
    endHeight = TEXTURE(end).height;
    markWidth = TEXTURE(mark).width;
    markHeight = TEXTURE(mark).height;
    top = cy - endHeight / 2 * sy;
    bottom = endHeight * sy + top;
    colour = sub_12CC30(48);
    if (dword_7B0C7C->settings->unk74 == 2 && zoom > 0.00001f) {
        float inner, outer, wide, rise, above, below;

        colour = sub_12CC30((int)(ROOT(SINE(zoom * 1.5707964f)) * 48.0f));
        inner = cx - sx * 160.0f;
        wide = endWidth * sx;
        outer = inner - wide;
        sub_1ED50(end);
        sub_1BA70(outer, top, inner, bottom, 0, 0, endWidth << 4, endHeight << 4, colour, colour, colour, colour);
        inner = sx * 8.0f + outer;
        sub_1ED50(notch);
        rise = ((1.0f - zoom) * 18.0f) * sy;
        above = cy - rise;
        sub_1BA70(outer, above - sy * 8.0f, inner, above, 128, 0, 0, 128, colour, colour, colour, colour);
        below = rise + cy;
        sub_1BA70(outer, below, inner, sy * 8.0f + below, 128, 128, 0, 0, colour, colour, colour, colour);
        inner = sx * 160.0f + cx;
        outer = wide + inner;
        sub_1ED50(end);
        sub_1BA70(outer, top, inner, bottom, 0, 0, endWidth << 4, endHeight << 4, colour, colour, colour, colour);
        inner = outer - sx * 8.0f;
        sub_1ED50(notch);
        above = cy - rise;
        sub_1BA70(outer, above - sy * 8.0f, inner, above, 128, 0, 0, 128, colour, colour, colour, colour);
        below = rise + cy;
        sub_1BA70(outer, below, inner, sy * 8.0f + below, 128, 128, 0, 0, colour, colour, colour, colour);
    }
    size = size * 64.0f;
    sine = SINE((zoom + 1.0f) * 0.78539819f) * size;
    cosine = COSINE((zoom + 1.0f) * 0.78539819f) * size;
    ax = ((0.0f - sine) + (0.0f - cosine)) * dword_4E68F4;
    ay = ((0.0f - cosine) - (0.0f - sine)) * dword_4E68F8;
    bx = ((0.0f - sine) + cosine) * dword_4E68F4;
    by = ((0.0f - cosine) - sine) * dword_4E68F8;
    colour = sub_12CC30(16);
    sub_1ED50(mark);
    sub_1C140(0.0f, ax + x, ay + y, bx + x, by + y, x - bx, y - by, x - ax, y - ay, 0, 0, markWidth << 4, 0, 0, markHeight << 4,
              markWidth << 4, markHeight << 4, colour, colour, colour, colour);
}

/* the picture of a round scope: black round it, four quarters of the circle, and the cross */
void sub_135F30(Hud *hud, float x, float y)
{
    float ratio = sub_1CDAE0() == 2 ? 0.48f : 0.5f;
    int   wide = (int)(dword_7E71C8->height * ratio);
    int   high = (int)(dword_7E71C8->height * ratio);
    int   left = (int)(x - wide * dword_4E68F4);
    int   top = (int)(y - high * dword_4E68F8);
    int   right = (int)(wide * dword_4E68F4 + x);
    int   bottom = (int)(high * dword_4E68F8 + y);
    int   texture = texGetId(268);
    int   u = TEXTURE(texture).width * 16;
    int   v = TEXTURE(texture).height * 16;

    sub_19D70(1);
    sub_19650(12);
    sub_1ED50(texture);
    sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, left + 1, dword_7E71C8->y1 + 1, 127);
    sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, top + 1, 127);
    sub_1EFB0(right, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 127);
    sub_1EFB0(dword_7E71C8->x0, bottom, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 127);
    sub_1F090(left, top, (int)(x + 2.0f), (int)(y + 2.0f), 0, 0, u, v, 127);
    sub_1F090(left, (int)y, (int)(x + 2.0f), bottom, 0, v, u, 0, 127);
    sub_1F090((int)x, top, right, (int)(y + 2.0f), u, 0, 0, v, 127);
    sub_1F090((int)x, (int)y, right, bottom, u, v, 0, 0, 127);
    texture = texGetId(271);
    u = TEXTURE(texture).width * 16;
    v = TEXTURE(texture).height * 16;
    sub_1ED50(texture);
    sub_1C140(1.0f, x - 2.0f, (float)top, x + 2.0f, (float)top, x - 2.0f, (float)bottom, x + 2.0f, (float)bottom,
              0, 0, 0, v, u, 0, u, v, 0x64000000, 0x64000000, 0x64000000, 0x64000000);
    sub_1F090(left, (int)(y - 2.0f), right, (int)(y + 3.0f), 0, 0, u, v, 100);
}

/* a frame of pictures: corners, edges and, unless hollow, the middle */
void sub_1361F0(int x0, int y0, int x1, int y1, int w, int h, int hollow, unsigned int colour)
{
    int left = x0 + w, top = y0 + h, right = x1 - w, bottom = y1 - h;
    unsigned int swapped = (((colour & 0xFF00) | (colour << 16)) << 8) | (((colour & 0xFF0000) | (colour >> 16)) >> 8);
    int corner, edge;
    int width, height;

    if (hollow) {
        corner = texGetId(15);
        edge = texGetId(18);
    } else {
        int middle;

        corner = texGetId(16);
        edge = texGetId(19);
        middle = texGetId(17);
        width = TEXTURE(middle).width << 4;
        height = TEXTURE(middle).height << 4;
        sub_1ED50(middle);
        sub_1F090(left, top, right, bottom, 0, 0, width, height, colour);
    }
    width = TEXTURE(edge).width << 4;
    height = TEXTURE(edge).height << 4;
    sub_1ED50(edge);
    sub_1F090(left, y0, right, top, 0, 0, width, height, colour);
    sub_1F090(left, bottom, right, y1, 0, height, width, 0, colour);
    sub_1C140(0.0f, (float)x0, (float)bottom, (float)x0, (float)top, (float)left, (float)bottom, (float)left, (float)top,
              0, 0, width, 0, 0, height, width, height, swapped, swapped, swapped, swapped);
    sub_1C140(0.0f, (float)x1, (float)bottom, (float)x1, (float)top, (float)right, (float)bottom, (float)right, (float)top,
              0, 0, width, 0, 0, height, width, height, swapped, swapped, swapped, swapped);
    width = TEXTURE(corner).width << 4;
    height = TEXTURE(corner).height << 4;
    sub_1ED50(corner);
    sub_1F090(right, y0, x1, top, 0, 0, width, height, colour);
    sub_1F090(x0, y0, left, top, width, 0, 0, height, colour);
    sub_1F090(right, bottom, x1, y1, 0, height, width, 0, colour);
    sub_1F090(x0, bottom, left, y1, width, height, 0, 0, colour);
}

/* one whole number by another, as a float */
#define RATIO(a, b) (((float)(a)) / ((float)(b)))

/* the same in the thermal scope (guess): the view is drawn darker, and the mark turns */
void sub_1364A0(Hud *hud, float x, float y)
{
    int blend = sub_19650(0);
    int filter = sub_19D70(14);
    int address = sub_1ED60(3);
    int lens = texGetId(214);
    int width = TEXTURE(lens).width;
    int height = TEXTURE(lens).height;
    int mark = texGetId(213);
    int markWidth = TEXTURE(mark).width;
    int markHeight = TEXTURE(mark).height;
    float screen = RATIO(dword_4E8CF0, dword_4E8CF4);
    float shape = RATIO(dword_4C045C, dword_4C0458) * 1.3333334f;
    float cx = (float)(((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) >> 1) + dword_7E71C8->x0 + dword_7A6140);
    float y0 = (float)dword_7E71C8->y0;
    float y1 = (float)(dword_7E71C8->y1 + 1);
    float top = (float)(dword_7E71C8->y0 + dword_7A6144);
    float bottom = (float)(dword_7E71C8->y1 - dword_7A614C);
    float x0 = (float)dword_7E71C8->x0;
    float x1 = (float)(dword_7E71C8->x1 + 1);
    int midY = (((dword_7E71C8->y1 - dword_7E71C8->y0 - dword_7A614C - dword_7A6144) >> 1) + dword_7E71C8->y0 + dword_7A6144);
    float left = cx - (bottom - top) * (shape * screen * 1.3333334f) * 0.5f;
    float right = (bottom - top) * (shape * screen * 1.3333334f) * 0.5f + cx;
    float dx, dy, cy;
    float angle, size, sine, cosine, ax, ay, bx, by, xa, ya, xb, yb, xc, yc, xd, yd;
    unsigned int colour;

    dx = x - cx;
    cx = dx + cx;
    left = dx + left;
    right = dx + right;
    cy = (float)midY;
    dy = y - cy;
    cy = dy + cy;
    top = dy + top;
    bottom = dy + bottom;
    sub_1ED50(texGetId(0));
    if (top > y0)
        sub_1F090(dword_7E71C8->x0, (int)y0, dword_7E71C8->x1, (int)top, 0, 0, 0, 0, 64);
    if (y1 > bottom)
        sub_1F090(dword_7E71C8->x0, (int)bottom, dword_7E71C8->x1, (int)y1, 0, 0, 0, 0, 64);
    if (left > x0)
        sub_1F090((int)x0, (int)y0, (int)left, (int)y1, 0, 0, 0, 0, 64);
    if (x1 > right)
        sub_1F090((int)right, (int)y0, (int)x1, (int)y1, 0, 0, 0, 0, 64);
    sub_1ED50(lens);
    sub_1F090((int)left, (int)top, (int)cx, (int)cy, 0, height << 4, width << 4, 0, 64);
    sub_1F090((int)right, (int)top, (int)cx, (int)cy, 0, height << 4, width << 4, 0, 64);
    sub_1F090((int)left, (int)bottom, (int)cx, (int)cy, 0, height << 4, width << 4, 0, 64);
    sub_1F090((int)right, (int)bottom, (int)cx, (int)cy, 0, height << 4, width << 4, 0, 64);
    sub_19D70(6);
    sub_1ED60(1);
    sub_1EFB0((int)x0, (int)y0, (int)x1, (int)y1, 64);
    if (sub_12CB40()) {
        colour = 0x2020207F;
        sub_19D70(3);
        sub_1C720(lens);
        dword_665408 = 0;
        sub_2A2D0(37);
        sub_2A310(0);
    } else {
        colour = 0x1010107F;
        sub_19D70(24);
    }
    sub_1F090((int)left, (int)top, (int)cx, (int)cy, 0, height << 4, width << 4, 0, colour);
    sub_1F090((int)right, (int)top, (int)cx, (int)cy, 0, height << 4, width << 4, 0, colour);
    sub_1F090((int)left, (int)bottom, (int)cx, (int)cy, 0, height << 4, width << 4, 0, colour);
    sub_1F090((int)right, (int)bottom, (int)cx, (int)cy, 0, height << 4, width << 4, 0, colour);
    if (sub_12CB40()) {
        sub_2A320();
        sub_2A2D0(-1);
    }
    size = (bottom - top) * 0.3f;
    angle = dword_7DE318 * 0.031415928f;
    sine = SINE(angle) * size;
    cosine = COSINE(angle) * size;
    ax = ((0.0f - sine) + (0.0f - cosine)) * dword_4E68F4;
    ay = ((0.0f - cosine) - (0.0f - sine)) * dword_4E68F8;
    bx = ((0.0f - sine) + cosine) * dword_4E68F4;
    by = ((0.0f - cosine) - sine) * dword_4E68F8;
    xa = ax + cx;
    ya = ay + cy;
    xb = bx + cx;
    yb = by + cy;
    xc = cx - bx;
    yc = cy - by;
    xd = cx - ax;
    yd = cy - ay;
    if (sub_12CB40()) {
        colour = 0x7F404040;
        sub_1C720(mark);
        dword_665408 = 0;
        sub_2A2D0(37);
        sub_2A310(0);
    } else {
        colour = 0x7F202020;
        sub_1ED50(mark);
    }
    sub_1C140(0.0f, xa, ya, xb, yb, xc, yc, xd, yd, 0, 0, markWidth << 4, 0, 0, markHeight << 4,
              markWidth << 4, markHeight << 4, colour, colour, colour, colour);
    if (sub_12CB40()) {
        sub_2A320();
        sub_2A2D0(-1);
    }
    sub_19650(blend);
    sub_19D70(filter);
    sub_1ED60(address);
}

/* view through a scope: dark beside the picture, which is one quarter drawn four times */
void sub_136B40(Hud *hud, float x, float y)
{
    int blend = sub_19650(0);
    int filter = sub_19D70(1);
    int lens = texGetId(216);
    int width = TEXTURE(lens).width;
    int height = TEXTURE(lens).height;
    int mark = texGetId(215);
    float screen = RATIO(dword_4E8CF0, dword_4E8CF4);
    float shape = RATIO(dword_4C045C, dword_4C0458) * 1.3333334f;
    float cx = (float)(((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) >> 1) + dword_7E71C8->x0 + dword_7A6140);
    float y0 = (float)dword_7E71C8->y0;
    float y1 = (float)(dword_7E71C8->y1 + 1);
    float top = (float)(dword_7E71C8->y0 + dword_7A6144);
    float bottom = (float)(dword_7E71C8->y1 - dword_7A614C);
    float x0 = (float)dword_7E71C8->x0;
    float x1 = (float)(dword_7E71C8->x1 + 1);
    int midY = (((dword_7E71C8->y1 - dword_7E71C8->y0 - dword_7A614C - dword_7A6144) >> 1) + dword_7E71C8->y0 + dword_7A6144);
    float left = cx - (bottom - top) * (shape * screen) * 0.5f;
    float right = (bottom - top) * (shape * screen) * 0.5f + cx;
    float dx, dy, cy;
    float w, h;

    dx = x - cx;
    cx = dx + cx;
    left = dx + left;
    right = dx + right;
    cy = (float)midY;
    dy = y - cy;
    cy = dy + cy;
    top = dy + top;
    bottom = dy + bottom;
    sub_1ED50(texGetId(0));
    if (top > y0)
        sub_1F090(dword_7E71C8->x0, (int)y0, dword_7E71C8->x1, (int)top, 0, 0, 0, 0, 127);
    if (y1 > bottom)
        sub_1F090(dword_7E71C8->x0, (int)bottom, dword_7E71C8->x1, (int)y1, 0, 0, 0, 0, 127);
    if (left > x0)
        sub_1F090((int)x0, (int)y0, (int)left, (int)y1, 0, 0, 0, 0, 127);
    if (x1 > right)
        sub_1F090((int)right, (int)y0, (int)x1, (int)y1, 0, 0, 0, 0, 127);
    sub_19D70(1);
    sub_1ED50(lens);
    sub_1F090((int)left, (int)top, (int)cx, (int)cy, 0, height << 4, width << 4, 0, 127);
    sub_1F090((int)right, (int)top, (int)cx, (int)cy, 0, height << 4, width << 4, 0, 127);
    sub_1F090((int)left, (int)bottom, (int)cx, (int)cy, 0, height << 4, width << 4, 0, 127);
    sub_1F090((int)right, (int)bottom, (int)cx, (int)cy, 0, height << 4, width << 4, 0, 127);
    sub_1ED50(mark);
    h = (bottom - top) * dword_4E68F8 * 0.3f;
    w = (bottom - top) * dword_4E68F4 * 0.3f;
    sub_1F090((int)(cx - w), (int)(h + cy), (int)(w + cx), (int)(cy - h), 0, height << 4, width << 4, 0, 127);
    sub_19650(blend);
    sub_19D70(filter);
}

/* the mark of a unit without a model in the middle of its sight (guess) */
void sub_136F30(Hud *unused, float x, float y)
{
    Prop *prop = dword_7B0C7C->prop->chr->unkC14;

    if (prop && !prop->modelNum) {
        int texture = texGetId(281);
        sub_1ED50(texture);
        sub_19D70(2);
        sub_1B7B0(x - dword_4E68F4 * 15.0f, y - dword_4E68F8 * 15.0f, x + dword_4E68F4 * 15.0f, y + dword_4E68F8 * 15.0f, 0, 0, TEXTURE(texture).width << 4, TEXTURE(texture).height << 4, 0x4B141464);
    }
}

/* a round hole in the middle of the view, dark beside it */
void sub_137010(float size, unsigned int colour)
{
    int c = colour & 0xFF;
    int cx = dword_7E71C8->cx;
    int rx = (int)(dword_7E71C8->height * size);
    int ry = (int)(dword_7E71C8->height * size);
    int cy = dword_7E71C8->cy;
    int x0 = (int)((float)cx - (float)rx * dword_4E68F4);
    int y0 = (int)((float)cy - (float)ry * dword_4E68F8);
    int x1 = (int)((float)cx + (float)rx * dword_4E68F4);
    int y1 = (int)((float)cy + (float)ry * dword_4E68F8);
    int texture = texGetId(661);
    int width = TEXTURE(texture).width << 4;
    int height = TEXTURE(texture).height << 4;

    sub_19D70(1);
    sub_19650(0);
    sub_1ED50(texture);
    sub_1F090(x0, y0, cx, cy, 0, 0, width, height, c);
    sub_1F090(x0, cy, cx, y1, 0, height, width, 0, c);
    sub_1F090(cx, y0, x1, cy, width, 0, 0, height, c);
    sub_1F090(cx, cy, x1, y1, width, height, 0, 0, c);
    if (x0 > dword_7E71C8->x0)
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, x0, dword_7E71C8->y1, c);
    if (x1 < dword_7E71C8->x1)
        sub_1EFB0(x1, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, c);
}

/* which buttons do what while he looks through a hole */
void sub_1371A0(void)
{
    int left = dword_7A6140 + dword_7E71C8->x0 + 10;
    int lines = (dword_79094C == 22) + 3;
    char buffer[256];
    char *text;
    int x, y;

    sub_137010(0.69f, 127);
    textSetFont(dword_4E7278);
    text = sub_3D7B0(5639);
    x = left;
    y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - lines * flt_7E7264 * 1.3f);
    sub_42D10(S32(dword_7B0C7C, 0x24), buffer);
    sub_42490(&x, &y, buffer, 0x64646480);
    strcpy(buffer, text);
    x = left + 25;
    sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
    text = sub_3D7B0(5640);
    x = left;
    y = (int)(flt_7E7264 * 1.3f + (float)y);
    sub_42D10(S32(dword_7B0C7C, 0x20), buffer);
    sub_42490(&x, &y, buffer, 0x64646480);
    strcpy(buffer, text);
    x = left + 25;
    sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
    text = sub_3D7B0(5641);
    x = left;
    y = (int)(flt_7E7264 * 1.3f + (float)y);
    buttonFormat(buffer, "\vD", sub_3D7B0(5644), text);
    sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
    if (dword_79094C == 22) {
        text = sub_3D7B0(5649);
        x = left;
        y = (int)(flt_7E7264 * 1.3f + (float)y);
        buttonFormat(buffer, "\vS", sub_3D7B0(5645), text);
        sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
    }
}

void sub_1374E0(void)
{
    int left = dword_7A6140 + dword_7E71C8->x0 + 10;
    char buffer[256];
    char *text;
    int x, y;

    textSetFont(dword_4E7278);
    text = sub_3D7B0(5681);
    x = left;
    y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - flt_7E7264 * 3.3f);
    sub_42D10(S32(dword_7B0C7C, 0x24), buffer);
    sub_42490(&x, &y, buffer, 0x64646480);
    strcpy(buffer, text);
    x = left + 25;
    sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
    text = sub_3D7B0(5682);
    x = left;
    y = (int)(flt_7E7264 * 1.1f + (float)y);
    strcpy(buffer, "\vT");
    sub_42490(&x, &y, buffer, 0x64646480);
    strcpy(buffer, text);
    x = left + 25;
    sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
    text = sub_3D7B0(5683);
    x = left;
    y = (int)(flt_7E7264 * 1.1f + (float)y);
    sub_42D10(S32(dword_7B0C7C, 0x20), buffer);
    sub_42490(&x, &y, buffer, 0x64646480);
    strcpy(buffer, text);
    x = left + 25;
    sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
}

void sub_137720(void)
{
    int left = dword_7A6140 + dword_7E71C8->x0 + 10;
    char buffer[256];
    char *text;
    int x, y;

    sub_2147E0();
    sub_137010(0.69f, 127);
    textSetFont(dword_4E7278);
    text = sub_3D7B0(5684);
    x = left;
    y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - flt_7E7264 * 1.1f);
    sub_42D10(S32(dword_7B0C7C, 0x24), buffer);
    sub_42490(&x, &y, buffer, 0x64646480);
    strcpy(buffer, text);
    x = left + 25;
    sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
}

void sub_137820(void)
{
    int left = dword_7A6140 + dword_7E71C8->x0 + 10;
    char buffer[256];
    char *text;
    int x, y;

    textSetFont(dword_4E7278);
    text = sub_3D7B0(5681);
    x = left;
    y = (int)((float)(dword_7E71C8->y0 + dword_7A6144) + flt_7E7264 * 1.2f);
    sub_42D10(2048, buffer);
    sub_42490(&x, &y, buffer, 0x64646480);
    strcpy(buffer, text);
    x = (int)((float)(left + 25) + 5.0f);
    sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
    text = sub_3D7B0(4022);
    x = left;
    y = (int)(flt_7E7264 * 1.2f + (float)y);
    sub_42D10(128, buffer);
    sub_42490(&x, &y, buffer, 0x64646480);
    strcpy(buffer, text);
    x = (int)((float)(left + 25) + 5.0f);
    sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
    sub_42D10(16, buffer);
    x = left + 139;
    y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - flt_7E7264 * 1.5f);
    sub_42490(&x, &y, buffer, 0x64646480);
    sub_42D10(64, buffer);
    x = left + 286;
    y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - flt_7E7264 * 1.5f);
    sub_42490(&x, &y, buffer, 0x64646480);
    sub_42D10(32, buffer);
    x = left + 433;
    y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - flt_7E7264 * 1.5f);
    sub_42490(&x, &y, buffer, 0x64646480);
}

/* the text that blinks at the upper right, and the buttons for it */
void sub_137AE0(void)
{
    int left = dword_7A6140 + dword_7E71C8->x0 + 10;
    Prop *prop = sub_248910(dword_7B0C7C->prop);
    int texture = texGetId(260);
    int width = TEXTURE(texture).width << 4;
    int height = TEXTURE(texture).height << 4;
    int font = textSetFont(dword_4E7278);
    char buffer[256];
    char *text;
    int x, y;

    if (prop) {
        void *data = prop->data;

        text = sub_64D40() ? sub_3D7B0(5731) : sub_3D7B0(5718);
        x = (int)((float)(dword_7E71C8->x1 - dword_7A6148 - 10) - textWidth(text) - 10.0f - 16.0f);
        y = dword_7E71C8->y0 + dword_7A6144 + 10;
        sub_19D70(1);
        sub_1ED50(texture);
        sub_1F090(x, y, x + 16, y + 16, 0, 0, width, height, 0x7F7F7F7F);
        dword_7490FC = (dword_7490FC + dword_4E7944) % (dword_4E8CEC * 2);
        if (dword_7490FC < dword_4E8CEC) {
            x = (int)((float)(dword_7E71C8->x1 - dword_7A6148 - 10) - textWidth(text));
            y = dword_7E71C8->y0 + dword_7A6144 + 10;
            sub_41E30((float)x, (float)y, text, 0x64646480, 0x1E1E1E80);
        }
        if (!sub_64D40()) {
            text = sub_3D7B0(5717);
            x = left;
            y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - flt_7E7264 * 1.1f);
            sub_42D10(32, buffer);
            sub_42490(&x, &y, buffer, 0x64646480);
            strcpy(buffer, text);
            x = left + 25;
            sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
            if (!(U8(data, 0x24) & 1)) {
                text = sub_3D7B0(5719);
                x = left;
                y = (int)((float)y - flt_7E7264 * 1.1f);
                sub_42D10(64, buffer);
                sub_42490(&x, &y, buffer, 0x64646480);
                strcpy(buffer, text);
                x = left + 25;
                sub_41E30((float)x, (float)y, buffer, 0x64646480, 0x1E1E1E80);
            }
            textSetFont(font);
        }
    }
}

/* the view through a unit: a round hole, or all of it darker when sub_242EE0 says so; its name at the top (guess) */
void sub_137E30(void)
{
    Prop *prop = dword_7B0C7C->prop->chr->unkC14;
    Unit *unit = prop->unit;

    if (sub_242EE0(prop))
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 127);
    else
        sub_137010(0.59f, 127);
    textSetFont(sub_1CDAE0() <= 2 ? 7 : 3);
    sub_41DC0((float)(dword_7E71C8->x0 + dword_7A6140) + 10.0f, (float)(dword_7E71C8->y0 + dword_7A6144) + 10.0f, sub_3D7B0(unit->unk14), 0x64645064);
    sub_135620();
}

/* sight with a frame round a quarter of the view: the rest is drawn darker, a cross follows the aim */
void sub_137F00(Hud *hud, float x, float y)
{
    unsigned int frame = ((unsigned int)(hud->shown * 127.0f) & 0xFF) | 0x7F7F7F00;
    unsigned int line = ((unsigned int)((dword_7B0C7C->unkF5C * 50 + 30) * hud->shown) & 0xFF) | 0x7F7F7F00;
    unsigned int mark = ((unsigned int)((dword_7B0C7C->unkF5C * 20 + 12) * hud->shown) & 0xFF) | 0x7F7F7F00;
    int width = (int)((float)dword_7E71C8->width * 0.26f);
    int height = (int)((float)dword_7E71C8->width / (float)dword_7E71C8->height * (float)dword_7E71C8->height * 0.26f);
    int width2 = (int)((float)width * 0.7f);
    int height2 = (int)((float)height * 0.7f);
    int left = dword_7E71C8->cx - width;
    int top = dword_7E71C8->cy - height;
    int right = dword_7E71C8->cx + width;
    int bottom = dword_7E71C8->cy + height;
    int left2 = dword_7E71C8->cx - width2;
    int top2 = dword_7E71C8->cy - height2;
    int right2 = width2 + dword_7E71C8->cx;
    int bottom2 = height2 + dword_7E71C8->cy;
    int aimX = dword_7E71C8->x0 - (int)((int)(dword_7E71C8->halfWidth * -0.4f) * dword_7B0C7C->unkF6C) + dword_7E71C8->halfWidth;
    int aimY = dword_7E71C8->y0 - (int)((int)(dword_7E71C8->halfHeight * -0.4f) * dword_7B0C7C->unkF70) + dword_7E71C8->halfHeight;
    int size = (int)(dword_7E71C8->halfHeight * 0.07f);
    int aimLeft = aimX - size;
    int aimTop = aimY - size;
    int aimRight = size + aimX;
    int aimBottom = size + aimY;
    int texture = texGetId(283);
    int u = TEXTURE(texture).width << 4;
    int v = TEXTURE(texture).height << 4;
    int i;

    sub_19D70(1);
    sub_1ED50(texture);
    for (i = 0; i < 2; i++) {
        unsigned int alpha, outside, inside;
        if (i == 0) {
            alpha = (unsigned int)(hud->shown * 30.0f) & 0xFF;
            outside = SWAP_COLOUR(alpha);
            inside = SWAP_COLOUR(alpha);
        } else {
            unsigned int alpha2;
            sub_1ED60(3);
            alpha2 = (unsigned int)(hud->shown * 110.0f) & 0xFF;
            alpha = (unsigned int)(hud->shown * 43.0f) & 0xFF;
            outside = SWAP_COLOUR(alpha2);
            inside = SWAP_COLOUR(alpha);
        }
        sub_1A6F0((float)dword_7E71C8->x0, (float)dword_7E71C8->y0, (float)left, (float)top, outside, outside, outside, inside);
        sub_1A6F0((float)right, (float)dword_7E71C8->y0, (float)dword_7E71C8->x1, (float)top, outside, outside, inside, outside);
        sub_1A6F0((float)dword_7E71C8->x0, (float)top, (float)left, (float)bottom, outside, inside, outside, inside);
        sub_1A6F0((float)left, (float)dword_7E71C8->y0, (float)right, (float)top, outside, outside, inside, inside);
        sub_1A6F0((float)right, (float)top, (float)dword_7E71C8->x1, (float)bottom, inside, outside, inside, outside);
        sub_1A6F0((float)left, (float)bottom, (float)right, (float)dword_7E71C8->y1, inside, inside, outside, outside);
        sub_1A6F0((float)dword_7E71C8->x0, (float)bottom, (float)left, (float)dword_7E71C8->y1, outside, inside, outside, outside);
        sub_1A6F0((float)right, (float)bottom, (float)dword_7E71C8->x1, (float)dword_7E71C8->y1, inside, outside, outside, outside);
        sub_1F090(left, top, left + 25, top + 25, 2, 2, u, v, alpha);
        sub_1F090(left, bottom - 25, left + 25, bottom, 2, v, u, 2, alpha);
        sub_1F090(right - 25, top, right, top + 25, u, 2, 2, v, alpha);
        sub_1F090(right - 25, bottom - 25, right, bottom, u, v, 2, 2, alpha);
        sub_1ED60(1);
    }
    sub_1ED50(-5);
    sub_1ED60(2);
    sub_19D70(6);
    sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, (dword_7E71C8->x0 + 4) << 4, (dword_7E71C8->y0 + 2) << 4,
              (dword_7E71C8->x1 - 4) << 4, (dword_7E71C8->y1 - 2) << 4, 0x7F7F7F00);
    sub_1ED60(1);
    sub_19D70(1);
    sub_1B090(left2, top, right2, top, frame);
    sub_1B090(left2, bottom, right2, bottom, frame);
    sub_1B090(left, top2, left, bottom2, frame);
    sub_1B090(right, top2, right, bottom2, frame);
    texture = texGetId(285);
    u = TEXTURE(texture).width << 4;
    v = TEXTURE(texture).height << 4;
    sub_1ED50(texture);
    sub_1F090(aimLeft, aimTop, aimRight, aimBottom, 0, 0, u, v, mark);
    sub_1B090(aimX, top, aimX, aimTop, line);
    sub_1B090(aimX, aimBottom, aimX, bottom, line);
    sub_1B090(left, aimY, aimLeft, aimY, line);
    sub_1B090(aimRight, aimY, right, aimY, line);
}

/* the marks on the things at the sides of the sight, for one weapon: as sub_140CF0, and two hands that turn in it */
void sub_138590(void)
{
    Hud *hud;
    int  i, j;

    if (dword_7B0C7C->controller < 0)
        return;
    hud = &g_huds[dword_7B0C7C->controller];
    for (i = 0; i < 6; i++) {
        if (dword_7B0C7C->side[i].prop) {
            float level = dword_7B0C7C->side[i].shown * hud->shown;
            float alpha = level < 1.0f ? level : 1.0f;
            unsigned int shade = (unsigned int)(alpha * 80.0f);
            for (j = 0; j < dword_7B0C7C->side[i].count; j++) {
                AimPoint *p = &dword_7B0C7C->side[i].item[j];
                if (p->kind == 0) {
                    unsigned int colour = (shade & 0xFF) | 0x143C1400;
                    float x0 = p->screen.x - (p->width * dword_4E68F4);
                    float x1 = p->screen.x + (p->width * dword_4E68F4);
                    float y0 = p->screen.y - (p->height * dword_4E68F8);
                    float y1 = p->screen.y + (p->height * dword_4E68F8);
                    int   texture, u, v;
                    sub_19D70(1);
                    texture = texGetId(288);
                    u = g_texTable->info[texture].width * 16;
                    v = g_texTable->info[texture].height * 16;
                    sub_1ED50(texture);
                    sub_1F090((int)x0, (int)y0, (int)p->screen.x, (int)y1, 0, 0, u, v, colour);
                    sub_1F090((int)p->screen.x, (int)y0, (int)x1, (int)y1, u, 0, 0, v, colour);
                } else {

                    float        size = 2.0f;
                    float        shown = alpha * 0.6f;
                    float        angle = 3.1415927f;
                    float        z = p->screen.z;
                    unsigned int colour = 0;
                    int          time = dword_7DE318 + dword_7B0C7C->side[i].prop->unk088 * 19;
                    float        s, c, turn, turn2;
                    Vec3         a, b, d, e, v1, v2;
                    float        m[16];
                    int          texture, hand;      /* the picture of the mark, and of the hand that is drawn */
                    sub_19D70(2);
                    if (p->kind == 3) {
                        float t = MIN(dword_7B0C7C->side[i].held, 1.0f);
                        float part = MIN(t, 0.5f) * 2.0f;
                        size = (1.0f - part) * 2.0f + 1.8f;
                        shown = part * 0.7f;
                        if ((t > 0.68f && t < 0.74f) || (t > 0.8f && t < 0.86f) || (t > 0.92f && t < 0.98f))
                            shown = 0.0f;
                        angle = t * 6.2831855f + 3.1415927f;
                    }
                    if (p->screen.z < 0.4f) {
                        if (!(p->screen.z >= 0.1f))
                            continue;
                        shown = ((p->screen.z - 0.1f) * 3.3333333f) * shown;
                    }
                    {
                        unsigned int shade = (unsigned int)(shown * 127.0f);
                        if (p->kind == 1)
                            colour = shade << 24 | 0x286428;
                        else if (p->kind == 2)
                            colour = shade << 24 | 0xA2864;
                        else if (p->kind == 3)
                            colour = shade << 24 | 0x64;
                    }
                    c = dword_7A38A0[(SINE_INDEX(angle) + 0x200) & 0x7FF] * p->width * size;
                    s = ((dword_7A38A0[SINE_INDEX(angle) & 0x7FF] * p->height) * size);
                    a.x = (p->screen.x + (dword_4E68F4 * c));
                    a.y = p->screen.y + (dword_4E68F8 * s);
                    a.z = z;
                    b.x = p->screen.x + dword_4E68F4 * s;
                    b.y = p->screen.y - dword_4E68F8 * c;
                    b.z = z;
                    d.x = p->screen.x - dword_4E68F4 * s;
                    d.y = p->screen.y + dword_4E68F8 * c;
                    d.z = z;
                    e.x = p->screen.x - dword_4E68F4 * c;
                    e.y = p->screen.y - dword_4E68F8 * s;
                    e.z = z;
                    texture = texGetId(287);
                    sub_1ED50(texture);
                    sub_167B0(g_texTable->info[texture].width, g_texTable->info[texture].height, colour, &a, &b, &d, &e);
                    if (hud->weapon == 9)
                        continue;
                    v2.x = 0.0f;
                    v2.y = 0.0f;
                    v2.z = p->height * size * -0.35f;
                    v1.x = p->width * size * -0.7f;
                    v1.y = 0.0f;
                    v1.z = 0.0f;
                    if (time % 180 < 60)
                        turn = ((time % 60) * 0.016666668f) * 6.2831855f;
                    else
                        turn = 0.0f;
                    turn2 = p->screen.z * 25.132742f;
                    sub_153440(m, turn);
                    matRotateVec(m, &v1);
                    matRotateVec(m, &v2);
                    hand = texGetId(289);
                    sub_1ED50(hand);
                    a.x = (v1.x + v2.x) * dword_4E68F4 + p->screen.x;
                    a.y = (v1.z + v2.z) * dword_4E68F8 + p->screen.y;
                    a.z = z;
                    b.x = v2.x * dword_4E68F4 + p->screen.x;
                    b.y = v2.z * dword_4E68F8 + p->screen.y;
                    b.z = z;
                    d.x = v1.x * dword_4E68F4 + p->screen.x;
                    d.y = v1.z * dword_4E68F8 + p->screen.y;
                    d.z = z;
                    e.x = p->screen.x;
                    e.y = p->screen.y;
                    e.z = z;
                    sub_167B0(g_texTable->info[hand].width, g_texTable->info[hand].height, colour, &a, &b, &d, &e);
                    a.x = p->screen.x - (v2.x - v1.x) * dword_4E68F4;
                    a.y = p->screen.y - (v2.z - v1.z) * dword_4E68F8;
                    a.z = z;
                    b.x = p->screen.x - v2.x * dword_4E68F4;
                    b.y = p->screen.y - v2.z * dword_4E68F8;
                    b.z = z;
                    d.x = p->screen.x - v1.x * dword_4E68F4;
                    d.y = p->screen.y - v1.z * dword_4E68F8;
                    d.z = z;
                    e.x = p->screen.x;
                    e.y = p->screen.y;
                    e.z = z;
                    sub_167B0(g_texTable->info[hand].width, g_texTable->info[hand].height, colour, &a, &b, &d, &e);
                    v2.x = 0.0f;
                    v2.y = 0.0f;
                    v2.z = p->height * size * -0.15f;
                    v1.x = p->width * size * -0.5f;
                    v1.y = 0.0f;
                    v1.z = 0.0f;
                    sub_153440(m, turn2);
                    matRotateVec(m, &v1);
                    matRotateVec(m, &v2);
                    hand = texGetId(290);
                    sub_1ED50(hand);
                    a.x = v1.x * dword_4E68F4 * 0.6f + p->screen.x + v2.x;
                    a.y = v1.z * dword_4E68F8 * 0.6f + p->screen.y + v2.z;
                    a.z = z;
                    b.x = v1.x * dword_4E68F4 * 0.6f + p->screen.x;
                    b.y = v1.z * dword_4E68F8 * 0.6f + p->screen.y;
                    b.z = z;
                    d.x = v2.x * dword_4E68F4 + p->screen.x + v1.x;
                    d.y = v2.z * dword_4E68F8 + p->screen.y + v1.z;
                    d.z = z;
                    e.x = p->screen.x + v1.x * dword_4E68F4;
                    e.y = v1.z * dword_4E68F8 + p->screen.y;
                    e.z = z;
                    sub_167B0(g_texTable->info[hand].width, g_texTable->info[hand].height, colour, &a, &b, &d, &e);
                }
            }
        }
    }
}

/* four dark strips round the middle */
void sub_138F70(void)
{
    int h = (int)(dword_7E71C8->height * 0.15f);
    int x0 = dword_7E71C8->x0;
    int x1 = dword_7E71C8->x1;
    int y0 = dword_7E71C8->y0 + h;
    int y1 = dword_7E71C8->y1 - h;

    sub_19D70(1);
    sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, y0, 127);
    sub_1EFB0(dword_7E71C8->x0, y1, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 127);
    sub_1EFB0(dword_7E71C8->x0, y0, x0, y1, 127);
    sub_1EFB0(x1, y0, dword_7E71C8->x1 + 1, y1, 127);
}

/* what belongs to the weapon in his hand: over the view, and where he aims */
void sub_139010(void)
{
    if (dword_7B0C7C->controller >= 0) {
        Hud *hud = &g_huds[dword_7B0C7C->controller];
        SightDef *sight = &unk_4E6900[hud->weapon];
        int state = dword_7B0C7C->state;
        int x = dword_7E71C8->halfWidth + dword_7E71C8->x0;
        int y = dword_7E71C8->halfHeight + dword_7E71C8->y0;

        sub_19650(12);
        if (sight->draw)
            sight->draw(hud, (float)x, (float)y);
        if ((dword_7B0CC0->flags & 4) || state == 128 || state == 64 || state == 256 || state == 1024 || state == 0x8000) {
            if (dword_7B0C7C->unkF5C || state == 0x8000 || (dword_7B0C7C->flags & 0x40)) {
                if (sight->drawAim)
                    sight->drawAim(hud, (float)(x - (int)((int)(dword_7E71C8->halfWidth * -0.8f) * dword_7B0C7C->unkF6C)),
                                               (float)(y - (int)((int)(dword_7E71C8->halfHeight * -0.8f) * dword_7B0C7C->unkF70)));
            }
        }
    }
}

int sub_139160(void)
{
    if (dword_7B0C7C->controller >= 0) {
        Hud *h = &g_huds[dword_7B0C7C->controller];
        if (!(dword_7B0C7C->flags & 0x40) && h->weapon != 12 && h->weapon != 17)
            return 1;
    }
    return 0;
}

/* the text under the picture of a moving camera */
void sub_1391A0(void)
{
    if (dword_7B0CC0->unk26C && dword_7B0CC0->unk26C[42]) {
        int id = S32(dword_7B0CC0->unk26C[42], dword_7B0CC0->unkFB8 * 20 + 12);

        if (id) {
            char *text = sub_3D7B0(id);

            if (text) {
                float bottom;
                int x, y;

                textSetFont(21);
                x = 22;
                bottom = (float)dword_4E8CF4;
                y = (int)(unsigned int)(bottom - textHeight(text) - 20.0f);
                x += 30;
                y -= 30;
                sub_19650(0);
                sub_19D70(1);
                sub_42490(&x, &y, text, 64);
                x = 20;
                bottom = (float)dword_4E8CF4;
                y = (int)(unsigned int)(bottom - textHeight(text) - 22.0f);
                x += 30;
                y -= 30;
                sub_41E30((float)x, (float)y, text, 0x7F7F7F7F, 64);
            }
        }
    }
}

/* the names of the players on each side with the time and the points of each */
void sub_1392C0(void)
{
    char left[8][32], right[8][32];
    int numLeft = 0, numRight = 0;
    int times[8], points[8];
    int offset;
    int i;

    sub_338410(&numRight, &numLeft, left, right, times, points);
    offset = 0;
    for (i = 0; i < numLeft; i++) {
        int y = (int)((sub_1CDAE0() != 1 ? 34 : 40) * dword_4E68F8) + dword_7E71C8->y0 + dword_7A6144 + offset;
        int x = dword_7E71C8->x0 + dword_7A6140;

        times[i] /= dword_4E8CEC;
        if (sub_33EC80(i)) {
            char *text;
            float top;

            textSetFont(3);
            text = strFormat("%02d:%02d", times[i] / 60, times[i] % 60);
            top = (float)y;
            sub_41DC0((float)x, top, text, 0x4000007F);
            sub_41DC0((float)(x + 70), top, left[i], 0x7F7F7F7F);
            offset = (int)(unsigned int)(textHeight(text) + offset);
        }
    }
    offset = 0;
    for (i = 0; i < numRight; i++) {
        int y = (int)((sub_1CDAE0() != 1 ? 34 : 40) * dword_4E68F8) + dword_7E71C8->y0 + dword_7A6144 + offset;
        int x = dword_7E71C8->x1 - dword_7A6148;

        if (sub_33ECA0(i)) {
            char *text;
            float top;

            textSetFont(3);
            top = (float)y;
            sub_41DC0((float)(x - 45) - textWidth(right[i]), top, right[i], 0x7F7F7F7F);
            text = strFormat(" %d", points[i]);
            sub_41DC0((float)x - textWidth(text), top, text, 0x4000007F);
            offset = (int)(unsigned int)(textHeight(text) + offset);
        }
    }
}

void letterboxStart(int time, int off)
{
    if (byte_7DE455 != 10 || g_numPlayers <= 1 || (g_gameFlags & 0x200) || off) {
        dword_7490E8 = off;
        dword_7490EC = 1.0f;
        dword_7490F4 = time;
        dword_7490F0 = 0;
    }
}

void letterboxEnd(int time, int off)
{
    if (byte_7DE455 != 10 || g_numPlayers <= 1 || (g_gameFlags & 0x200) || off) {
        dword_7490E8 = off;
        dword_7490F0 = 1;
        dword_7490F4 = time;
    }
}

void letterboxStop(void)
{
    dword_7490F0 = -1;
}

/* something that comes into view, stays for a while and goes (dword_7490F0 1 and -1) */
void sub_1395C0(void)
{
    if (dword_7490F0 == 1) {
        if (dword_7490EC < 1.0f) {
            dword_7490EC += (0.6f / dword_4E8CEC) * dword_4E794C;
            if (dword_7490EC > 1.0f) {
                dword_7490F0 = 0;
                dword_7490EC = 1.0f;
            }
        }
    } else if (dword_7490F0 == 0) {
        if (dword_7490F4 >= 0) {
            dword_7490F4 -= dword_4E7944;
            if (dword_7490F4 <= 0) {
                dword_7490F4 = 0;
                dword_7490F0 = -1;
            }
        }
    } else if (dword_7490F0 == -1) {
        if (dword_7490EC > 0.0f) {
            dword_7490EC -= (0.6f / dword_4E8CEC) * dword_4E794C;
            if (dword_7490EC < 0.0f) {
                dword_7490F0 = 0;
                dword_7490EC = 0.0f;
            }
        }
    }
}

void letterboxDraw(void)
{
    int h;
    if (!dword_7490E8 && dword_7490EC > 0.0f) {
        h = (int)(dword_7490EC * 70.0f);
        sub_19650(0);
        sub_19D70(1);
        sub_1ED60(1);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y1 - h, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 128);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y0 + h + 1, 128);
    }
}

/* large bar at the bottom: how much of the prop is used up; what was added last fades (Hud 0x171C level, 0x1724 change, 0x172C time) */
static void sub_139740(Prop *prop, Hud *hud, char *text, float part, int *shown)
{
    float x0, y0, x1, y1, level, change, bar, bar2;

    if (byte_7DE455 == 10 && g_numPlayers > 1 && sub_64CD0() && dword_7B0C7C->controller == 1)
        return;
    x0 = (float)SCREEN_MIDDLE() - WIDE() * dword_4E68F4 * 104.0f;
    x1 = (float)SCREEN_MIDDLE() + WIDE() * dword_4E68F4 * 104.0f;
    y0 = (float)(dword_7E71C8->y1 - dword_7A614C) - dword_4E68F8 * splitScale() * 45.0f;
    y1 = (float)(dword_7E71C8->y1 - dword_7A614C);
    level = CLAMP_UNIT(USED_UP());
    change = level > F32(hud, 0x171C) ? level - F32(hud, 0x171C) : 0.0f;
    if (F32(hud, 0x172C) > 0.0f) {
        if (change > 0.0f) {
            float sum = F32(hud, 0x1724) + change;
            float time = (F32(hud, 0x1724) * F32(hud, 0x172C) + change) / sum;
            F32(hud, 0x1724) = sum;
            F32(hud, 0x172C) = time;
        }
        bar = clampFloat(1.0f - (level - F32(hud, 0x1724) * F32(hud, 0x172C)), 0.0f, 1.0f);
        bar2 = clampFloat(1.0f - (level - F32(hud, 0x1724)), 0.0f, 1.0f);
    } else {
        if (change > 0.0f) {
            F32(hud, 0x1724) = change;
            F32(hud, 0x172C) = 1.0f;
        }
        bar = clampFloat(1.0f - (level - F32(hud, 0x1724) * F32(hud, 0x172C)), 0.0f, 1.0f);
        bar2 = -1.0f;
    }
    F32(hud, 0x171C) = level;
    sub_130400(x0, y0, x1, y1, bar, bar2, F32(hud, 0x172C), 1.0f, 0, text);
    *shown = 1;
}

/* the same as a small bar at the top, with a picture (Hud 0x1720, 0x1728, 0x1730) */
static void sub_139AD0(Hud *hud, Prop *prop, char *text, float part, int picture)
{
    float x0, y0, x1, y1, level, change, bar, bar2, alpha;
    Hud  *own;

    x0 = (float)SCREEN_MIDDLE() - WIDE() * dword_4E68F4 * 50.0f;
    x1 = (float)SCREEN_MIDDLE() + WIDE() * dword_4E68F4 * 50.0f;
    y0 = (float)(dword_7E71C8->y0 + dword_7A6144);
    y1 = dword_4E68F8 * 40.0f + y0;
    level = CLAMP_UNIT(USED_UP());
    change = level > F32(hud, 0x1720) ? level - F32(hud, 0x1720) : 0.0f;
    if (F32(hud, 0x1730) > 0.0f) {
        if (change > 0.0f) {
            float sum = F32(hud, 0x1728) + change;
            float time = (F32(hud, 0x1728) * F32(hud, 0x1730) + change) / sum;
            F32(hud, 0x1728) = sum;
            F32(hud, 0x1730) = time;
        }
        bar = clampFloat(1.0f - (level - F32(hud, 0x1728) * F32(hud, 0x1730)), 0.0f, 1.0f);
        bar2 = clampFloat(1.0f - (level - F32(hud, 0x1728)), 0.0f, 1.0f);
    } else {
        if (change > 0.0f) {
            F32(hud, 0x1728) = change;
            F32(hud, 0x1730) = 1.0f;
        }
        bar = clampFloat(1.0f - (level - F32(hud, 0x1728) * F32(hud, 0x1730)), 0.0f, 1.0f);
        bar2 = -1.0f;
    }
    F32(hud, 0x1720) = level;
    own = &g_huds[dword_7B0C7C->controller];
    if (own->raised) {
        alpha = own->unk1758 * 2.0f;
        if (alpha > 1.0f)
            alpha = 1.0f;
        alpha = 1.0f - alpha;
    } else
        alpha = 1.0f;
    sub_130700(x0, y0, x1, y1, bar, bar2, F32(hud, 0x1730), alpha, 0, text, picture, 0);
}

/* the same in six steps */
static void sub_139E20(Hud *hud, Prop *prop, char *text, float part, int picture)
{
    float x0, y0, x1, y1, level, bar2, bar, alpha;
    int   steps, before;
    Hud  *own;

    x0 = (float)SCREEN_MIDDLE() - WIDE() * dword_4E68F4 * 50.0f;
    x1 = (float)SCREEN_MIDDLE() + WIDE() * dword_4E68F4 * 50.0f;
    y0 = (float)(dword_7E71C8->y0 + dword_7A6144);
    y1 = dword_4E68F8 * 40.0f + y0;
    level = CLAMP_UNIT(USED_UP());
    steps = (int)(level * 6.0f);
    before = (int)(F32(hud, 0x1720) * 6.0f);
    bar = clampFloat((6.0f - (float)steps) * 0.16666667f, 0.0f, 1.0f);
    bar2 = -1.0f;
    if (steps > before)
        F32(hud, 0x1730) = 1.0f;
    if (F32(hud, 0x1730) > 0.0f) {
        bar2 = clampFloat(bar + 0.16666667f, 0.0f, 1.0f);
        bar = clampFloat(F32(hud, 0x1730) * 0.16666667f + bar, 0.0f, 1.0f);
    }
    F32(hud, 0x1720) = level;
    own = &g_huds[dword_7B0C7C->controller];
    if (own->raised) {
        alpha = own->unk1758 * 2.0f;
        if (alpha > 1.0f)
            alpha = 1.0f;
        alpha = 1.0f - alpha;
    } else
        alpha = 1.0f;
    sub_130700(x0, y0, x1, y1, bar, bar2, F32(hud, 0x1730), alpha, 0, text, picture, 0);
}

void sub_13A110(void)
{
    if (dword_7B0C7C && dword_7B0C7C->controller >= 0 && g_huds[dword_7B0C7C->controller].weapon == 17)
        sub_344E20();
}

/* 1: the steps that the HUD shows are not those of the prop any more */
int sub_13A140(Message *s, Prop *prop)
{
    int i;

    for (i = 0; i < 20; i++) {
        int healthy = prop->health >= dword_4E6D80[i].limit * prop->maxHealth;
        int shielded = 0;

        if (prop->kind == 8)
            shielded = prop->chr->armour >= dword_4E6F28[i].limit * prop->chr->maxArmour;
        if (s->healthy[i] != healthy || s->shielded[i] != shielded)
            return 1;
    }
    return 0;
}

/* a player was hit */
void sub_13A1D0(int controller, float amount)
{
    if (controller >= 0) {
        Hud *hud = &g_huds[controller];
        Prop *prop = g_players[sub_356800(controller)].prop;
        Message *s = prop->unk268;

        hud->healthTicks += (int)(dword_4E8CEC * 2 * amount * 0.5f);
        if (hud->healthTicks > dword_4E8CEC * 2)
            hud->healthTicks = dword_4E8CEC * 2;
        if (!sub_13A140(s, prop) || (dword_6D612C && dword_6D6130))
            s->unk140 = 2.0f;
    }
}

void sub_13A270(Player *player)
{
    if (player->controller >= 0) {
        g_huds[player->controller].healthTicks = (int)(dword_4E8CEC * 2 * 0.0f);
        if (player->prop->unk268)
            sub_12C830(player->prop->unk268, player->prop);
    }
}

void sub_13A2C0(Message *s, Prop *prop)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E7948;
    int i;

    if (s->unk140 > 0.0f)
        s->unk140 -= dt;
    for (i = 0; i < 20; i++) {
        int healthy = prop->health >= dword_4E6D80[i].limit * prop->maxHealth;
        int shielded = 0;

        if (prop->kind == 8)
            shielded = prop->chr->armour >= dword_4E6F28[i].limit * prop->chr->maxArmour;
        if (s->healthy[i] != healthy) {
            s->unk140 = 2.0f;
            s->healthy[i] = healthy;
            s->unk0A0[i] = 0.7f;
        }
        if (s->shielded[i] != shielded) {
            s->unk140 = 2.0f;
            s->shielded[i] = shielded;
            s->unk0F0[i] = 0.7f;
        }
    }
    for (i = 0; i < 20; i++) {
        if (s->unk0A0[i] > 0.0f) {
            s->unk0A0[i] -= dt;
            if (s->unk0A0[i] < 0.0f)
                s->unk0A0[i] = 0.0f;
        }
        if (s->unk0F0[i] > 0.0f) {
            s->unk0F0[i] -= dt;
            if (s->unk0F0[i] < 0.0f)
                s->unk0F0[i] = 0.0f;
        }
    }
}

/* length 1; a vector that is almost 0 stays as it is */
static __inline void unit3(Vec3 *v)
{
    float length = v->x * v->x + v->y * v->y + v->z * v->z;
    if (length > 0.0000001f) {
        float inverse = divSqrt(1.0f, length);
        v->x = inverse * v->x;
        v->y = inverse * v->y;
        v->z = inverse * v->z;
    }
}

#define HEAD_HEIGHT(prop) ((prop)->obj->mtx[(prop)->obj->bones->neck * 16 + 13] + (prop)->pos.y)

/* the bar with his health over the head of a character, turned to the viewer: a dark ground and the bar on it */
void sub_13A400(Chr *chr, int a, int b, int c)
{
    Prop *prop = chr->prop;

    if (prop->room & (1 << dword_7B0CC0->num)) {
        float fade = chrFadeAlpha(&chr->fx);
        Vec3  p1, p2, p3, p4, shift, ahead, way;
        Vec3  q1, q2, q3, q4;
        float m[16];
        float angle, part;
        unsigned int colour1, colour2;

        shift.x = -0.05f;
        shift.y = 0.0f;
        shift.z = 0.17f;
        p1.x = -0.51f;
        p1.y = 0.01f;
        p1.z = 0.0f;
        p2.x = 0.51f;
        p2.y = 0.01f;
        p2.z = 0.0f;
        p3.x = -0.51f;
        p3.y = -0.01f;
        p3.z = 0.0f;
        p4.x = 0.51f;
        p4.y = -0.01f;
        p4.z = 0.0f;
        ahead.x = 0.0f;
        ahead.y = 0.0f;
        ahead.z = 1.0f;
        way.x = prop->pos.x - dword_7B0CC0->unk27C.x;
        way.y = 0.0f;
        way.z = prop->pos.z - dword_7B0CC0->unk27C.z;
        unit3(&ahead);
        unit3(&way);
        angle = way.z * ahead.z + way.x * ahead.x;
        /* the original compares the z of the viewer with the result of a test */
        if (dword_7B0CC0->unk27C.x > prop->pos.x && dword_7B0CC0->unk27C.z > !prop->pos.z)
            angle = -((float)acos(angle) * 57.295776f);
        else
            angle = (float)acos(angle) * 57.295776f;
        sub_153440(m, angle * 0.017453292f);
        matRotateVec(m, &p1);
        matRotateVec(m, &p2);
        matRotateVec(m, &p3);
        matRotateVec(m, &p4);
        matRotateVec(m, &shift);
        q1.x = p1.x + shift.x + prop->pos.x;
        q1.y = HEAD_HEIGHT(prop) + p1.y + 0.6f;
        q1.z = (p1.z + shift.z) + prop->pos.z;
        q2.x = p2.x + shift.x + prop->pos.x;
        q2.y = HEAD_HEIGHT(prop) + p2.y + 0.6f;
        q2.z = (p2.z + shift.z) + prop->pos.z;
        q3.x = p3.x + shift.x + prop->pos.x;
        q3.y = HEAD_HEIGHT(prop) + p3.y + 0.6f - 0.2f;
        q3.z = (p3.z + shift.z) + prop->pos.z;
        q4.x = p4.x + shift.x + prop->pos.x;
        q4.y = HEAD_HEIGHT(prop) + p4.y + 0.6f - 0.2f;
        q4.z = (p4.z + shift.z) + prop->pos.z;
        sub_19650(2);
        sub_389B0(0);
        sub_1AC50(&q1, &q2, &q3, &q4, (unsigned int)(fade * 60.0f) << 24, (unsigned int)(fade * 60.0f) << 24, (unsigned int)(fade * 60.0f) << 24, (unsigned int)(fade * 60.0f) << 24);
        part = 1.0f - (1.0f / prop->maxHealth) * prop->health - 0.5f;
        p1.x = part;
        p1.y = 0.0f;
        p1.z = 0.0f;
        p2.x = 0.5f;
        p2.y = 0.0f;
        p2.z = 0.0f;
        p3.x = part;
        p3.y = 0.0f;
        p3.z = 0.0f;
        p4.x = 0.5f;
        p4.y = 0.0f;
        p4.z = 0.0f;
        matRotateVec(m, &p1);
        matRotateVec(m, &p2);
        matRotateVec(m, &p3);
        matRotateVec(m, &p4);
        q1.x = p1.x + shift.x + prop->pos.x;
        q1.y = HEAD_HEIGHT(prop) + p1.y + 0.6f;
        q1.z = (p1.z + shift.z) + prop->pos.z;
        q2.x = p2.x + shift.x + prop->pos.x;
        q2.y = HEAD_HEIGHT(prop) + p2.y + 0.6f;
        q2.z = (p2.z + shift.z) + prop->pos.z;
        q3.x = p3.x + shift.x + prop->pos.x;
        q3.y = HEAD_HEIGHT(prop) + p3.y + 0.6f - 0.2f;
        q3.z = (p3.z + shift.z) + prop->pos.z;
        q4.x = p4.x + shift.x + prop->pos.x;
        q4.y = HEAD_HEIGHT(prop) + p4.y + 0.6f - 0.2f;
        q4.z = (p4.z + shift.z) + prop->pos.z;
        colour1 = ((unsigned int)((107.0f / prop->maxHealth) * prop->health + 20.0f) & 0xFF | (unsigned int)(fade * 60.0f) << 16) << 8 | 0x14007F;
        colour2 = (unsigned int)(fade * 60.0f) << 24 | 0x14147F;
        sub_1AC50(&q1, &q2, &q3, &q4, colour1, colour2, colour1, colour2);
    }
}

void sub_13AB10(int player, Vec3 *dir)
{
    flt_7A5DA0[player].time = 1.0f;
    flt_7A5DA0[player].angle = (float)atan2(dir->x, dir->z) - g_players[player].yaw * 0.017453292f;
}

#define BAR_PIECES 20

/* how bright piece i of a bar is, on or off: it takes 0.7 seconds to change, the time is what is left of that */
static __forceinline float healthLevel(struct Message *message, int i)
{
    if (message->unk0A0[i] > 0.0f) {
        float time = message->unk0A0[i] * 1.4285715f;

        if (message->healthy[i])
            return 1.0f - MIN(time, 1.0f);
        return MIN(time, 1.0f);
    }
    return message->healthy[i] ? 1.0f : 0.0f;
}

static __forceinline float shieldLevel(struct Message *message, int i)
{
    if (message->unk0F0[i] > 0.0f) {
        float time = message->unk0F0[i] * 1.4285715f;

        if (message->shielded[i])
            return 1.0f - MIN(time, 1.0f);
        return MIN(time, 1.0f);
    }
    return message->shielded[i] ? 1.0f : 0.0f;
}

/* the same for the bar of a side */
static __forceinline float pieceLevel(struct Message *message, int side, int i)
{
    if (side == 0)
        return healthLevel(message, i);
    return shieldLevel(message, i);
}

static __forceinline void barVertex(float x, float y, unsigned int colour, float u, float v)
{
    *g_vtxOut = x;
    g_vtxOut++;
    *g_vtxOut = y;
    g_vtxOut++;
    *g_vtxOut = 0.001f;
    g_vtxOut++;
    *(unsigned int *)g_vtxOut = SWAP_COLOUR(colour);
    g_vtxOut++;
    *g_vtxOut = u;
    g_vtxOut++;
    *g_vtxOut = v;
    g_vtxOut++;
}

#define BAR_COLOUR(alpha, piece) ((((((alpha) << 8 | (piece)->blue) << 8) | (piece)->green) << 8) | (piece)->red)

/* the two curved bars at the sides of the view, health on the left and armour on the right, in three layers: a glow, the bars and their light;
   and the mark that shows where a hit came from */
/* NONMATCHING: 109 of 1,140 instructions, 66 without the stack slots, 13 without registers too, 4,749 of 4,769 bytes: at the head of the loop over the sides the original loads
   message and the height of the bars, and gives the height a second place (its frame has 4 bytes more). That sine and cosine are arrays is read from the frame: each pair lies side by side,
   and nothing else uses the place of the second. Read from the frame as well: lowRed, lowGreen and lowBlue have one place each for both colours of layer 1, nextGreen and nextBlue one
   for layers 2 and 0; so each is one variable (nextRed goes with them: a guess).
   The four products by 32 stand in the order in which the original loads them.
   difftest INCOMPLETE (seeds 1, 77, 5303: instruction limit); 300 runs on made-up records, 99% of the code executed: all the same */
void sub_13AB60(struct Message *message, float x, float y, float scale, unsigned int light, unsigned int dark, unsigned int glow, unsigned int glowDark)
{
    float size = (sub_1CDAE0() <= 2 || (sub_1CDAE0() == 3 && !dword_7B0C7C->controller) ? 1.2f : 1.08f) * scale;
    float half = ((sub_1CDAE0() < 3 ? 512 : sub_1CDAE0() == 3 && !dword_7B0C7C->controller ? 512 : 300) * size) * 0.5f;
    float tall = ((sub_1CDAE0() != 1 ? 220 : 340) * scale) * 0.5f;
    float middleX = dword_7E71C8->cx + x - dword_7E71C8->x0;
    float left = middleX - half;
    float right = middleX + half;
    float middleY = dword_7E71C8->cy + y - dword_7E71C8->y0;
    float top = middleY - tall;
    float bottom = middleY + tall;
    float leftEnd = half * 0.65f + left;
    float rightEnd = right - half * 0.65f;
    int texture = 0;
    int number, picture, width, height, layer, side, i;
    float alongX, alongY, asideX, asideY;
    float flat, radius, along[2], aside[2], at[2];  /* two directions as sine and cosine; the place of the picture */
    unsigned int colour;

    if (dword_7B0C7C)
        number = dword_7B0C7C->num;
    else
        number = dword_7B0CC0->num;
    picture = texGetId(294);
    height = g_texTable->info[picture].height;
    width = g_texTable->info[picture].width;
    colour = ((unsigned char)(int)(flt_7A5DA0[number].time * 31.0f) << 24) | 0x32;
    flat = (dword_7E71C8->height * 0.4196f) / (dword_7E71C8->width * 0.3688f);
    flt_7A5DA0[number].time -= (1.0f / dword_4E8CEC) * dword_4E794C * 2.0f;
    if (gameIsPaused())
        flt_7A5DA0[number].time -= (1.0f / dword_4E8CEC) * 2.0f;
    if (flt_7A5DA0[number].time < 0.0f)
        flt_7A5DA0[number].time = 0.0f;
    along[0] = dword_7A38A0[SINE_INDEX(flt_7A5DA0[number].angle) & 0x7FF];
    along[1] = dword_7A38A0[(SINE_INDEX(flt_7A5DA0[number].angle) + 512) & 0x7FF];
    aside[0] = dword_7A38A0[SINE_INDEX(flt_7A5DA0[number].angle + 1.5707964f) & 0x7FF];
    aside[1] = dword_7A38A0[(SINE_INDEX(flt_7A5DA0[number].angle + 1.5707964f) + 512) & 0x7FF];
    radius = dword_7E71C8->width * 0.3688f - 16.0f;
    at[0] = radius * along[0] + dword_7E71C8->cx;
    at[1] = radius * along[1] * flat + dword_7E71C8->cy;
    sub_1ED60(1);
    sub_19650(0);
    sub_19D70(2);
    sub_1ED50(picture);
    asideY = aside[1] * 32.0f;
    alongY = along[1] * 32.0f;
    asideX = aside[0] * 32.0f;
    alongX = along[0] * 32.0f;
    sub_1C140(0.0f, at[0] - asideX - alongX, ((0.0f - alongY) - asideY) * flat + at[1],
              (asideX + at[0]) - alongX, (asideY - alongY) * flat + at[1],
              (at[0] - asideX) + alongX, (alongY - asideY) * flat + at[1],
              (alongX + asideX) + at[0], (alongY + asideY) * flat + at[1],
              0, 0, width << 4, 0, 0, height << 4, width << 4, height << 4, colour, colour, colour, colour);
    sub_19650(12);
    for (layer = 0; layer < 3; layer++) {
        switch (layer) {
        case 2:
            texture = texGetId(802);
            sub_19D70(2);
            break;
        case 1:
            texture = texGetId(803);
            sub_19D70(1);
            break;
        case 0:
            texture = texGetId(801);
            sub_19D70(2);
            break;
        }
        sub_1ED50(texture);
        for (side = 0; side < 2; side++) {
            int centre;                             /* the piece in the middle */
            float high = bottom - top;

            if (side == 0)
                centre = 8;
            else
                centre = 10;

            for (i = 0; i < BAR_PIECES; i++) {
                unsigned int c0 = 0, c1 = 0;
                BarPiece *piece, *next;
                float x0, x1, y0, y1, u0, u1, v0, v1;
                float level;
                int on;
                int nextRed, nextGreen, nextBlue;

                if (side == 0) {
                    on = message->healthy[i];
                    piece = &dword_4E6D80[i];
                    next = &dword_4E6D80[i + 1];
                    level = healthLevel(message, i);
                    x0 = left;
                    x1 = leftEnd;
                    u0 = 0.0f;
                    u1 = 1.0f;
                } else {
                    on = message->shielded[i];
                    piece = &dword_4E6F28[i];
                    next = &dword_4E6F28[i + 1];
                    level = shieldLevel(message, i);
                    x0 = rightEnd;
                    x1 = right;
                    u0 = 1.0f;
                    u1 = 0.0f;
                }
                y0 = (piece->y * high) + top;
                y1 = (next->y * high) + top;
                switch (layer) {
                case 2: {
                    float now = level;
                    unsigned int alpha;

                    if (i < BAR_PIECES - 1) {
                        float near = pieceLevel(message, side, i + 1) * 0.5f;

                        if (near > level)
                            now = near;
                    }
                    alpha = (unsigned int)(now * light);
                    c0 = BAR_COLOUR(alpha, piece);
                    nextRed = next->red;
                    nextGreen = next->green;
                    nextBlue = next->blue;
                    if (i < BAR_PIECES - 1) {
                        float then = pieceLevel(message, side, i + 1);

                        if (i < BAR_PIECES - 2) {
                            float near = pieceLevel(message, side, i + 2) * 0.5f;

                            if (near > then)
                                then = near;
                        }
                        alpha = (unsigned int)(then * light);
                    }
                    c1 = ((((alpha << 8 | nextBlue) << 8) | nextGreen) << 8) | nextRed;
                    break;
                }
                case 1: {
                    unsigned int alpha = on ? light : dark;
                    int red, green, blue;               /* first of this piece, then of the next */
                    int lowRed, lowGreen, lowBlue;      /* 30 of 100: a piece is never darker */

                    red = piece->red;
                    green = piece->green;
                    blue = piece->blue;
                    lowRed = (int)(red * 0.3f);
                    lowGreen = (int)(green * 0.3f);
                    lowBlue = (int)(blue * 0.3f);
                    c0 = ((((((alpha << 8) | (unsigned int)((blue - lowBlue) * level + lowBlue)) << 8) | (unsigned int)((green - lowGreen) * level + lowGreen)) << 8)
                          | (unsigned int)((red - lowRed) * level + lowRed));
                    red = next->red;
                    green = next->green;
                    blue = next->blue;
                    lowRed = (int)(red * 0.3f);
                    lowGreen = (int)(green * 0.3f);
                    lowBlue = (int)(blue * 0.3f);
                    c1 = ((((((alpha << 8) | (unsigned int)((blue - lowBlue) * level + lowBlue)) << 8) | (unsigned int)((green - lowGreen) * level + lowGreen)) << 8)
                          | (unsigned int)((red - lowRed) * level + lowRed));
                    break;
                }
                case 0: {
                    unsigned int range = glow - glowDark;
                    float now = level;
                    float strong0 = 1.0f - absf(piece->y - 0.5f) * 2.0f;
                    float strong1 = 1.0f - absf(next->y - 0.5f) * 2.0f;
                    unsigned int alpha;

                    if (i < BAR_PIECES - 1) {
                        float near = pieceLevel(message, side, i + 1) * 0.5f;

                        if (near > level)
                            now = near;
                    }
                    alpha = (unsigned int)((range * now + glowDark) * strong0);
                    c0 = (((((alpha << 8) | (unsigned int)(piece->blue * (1.0f - now) + now * 100.0f)) << 8)
                           | (unsigned int)(piece->green * (1.0f - now) + now * 24.0f)) << 8) | (unsigned int)(piece->red * (1.0f - now) + now * 64.0f);
                    nextRed = (int)(next->red * (1.0f - now) + now * 64.0f);
                    nextGreen = (int)(next->green * (1.0f - now) + now * 24.0f);
                    nextBlue = (int)(next->blue * (1.0f - now) + now * 100.0f);
                    if (i < BAR_PIECES - 1) {
                        float then = pieceLevel(message, side, i + 1);

                        if (i < BAR_PIECES - 2) {
                            float near = pieceLevel(message, side, i + 2) * 0.5f;

                            if (near > then)
                                then = near;
                        }
                        alpha = (unsigned int)((range * then + glowDark) * strong1);
                    }
                    c1 = ((((alpha << 8 | nextBlue) << 8) | nextGreen) << 8) | nextRed;
                    break;
                }
                }
                if (i < centre) {
                    v0 = 1.0f - piece->y * 2.0f;
                    v1 = 1.0f - next->y * 2.0f;
                    if (i == 0)
                        v0 -= 0.01f;
                    else if (i == centre - 1)
                        v1 += 0.01f;
                } else {
                    v0 = (piece->y - 0.5f) * 2.0f;
                    v1 = (next->y - 0.5f) * 2.0f;
                    if (i == centre)
                        v0 += 0.01f;
                }
                sub_18EA0(3, 13, 53, 6);
                barVertex(x0, y0, c0, u0, v0);
                barVertex(x1, y0, c0, u1, v0);
                barVertex(x0, y1, c1, u0, v1);
                barVertex(x1, y0, c0, u1, v0);
                barVertex(x0, y1, c1, u0, v1);
                barVertex(x1, y1, c1, u1, v1);
                sub_459D0();
                dword_6B7AB0 += 4;
                dword_6B7AB4 += 2;
                dword_6B7AB8 += 2;
            }
        }
    }
}

void sub_13BE10(void)
{
    int i;
    for (i = 0; i < sub_1CDAE0(); i++)
        ;
}

/* the view closes from above and below and opens again */
void sub_13BE30(Hud *hud)
{
    if (hud->closing) {
        float t = hud->closed * 2.0f;
        struct { float dark, rest; } h;

        if (t > 1.0f)
            t = 2.0f - t;
        h.dark = dword_7E71C8->height * t * 0.5f;
        h.rest = dword_7E71C8->height - h.dark;
        sub_19D70(1);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 0x7F7F7F00 | (int)(t * 127.0f));
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, (int)(dword_7E71C8->y0 + h.dark), 0x7F000000);
        sub_1EFB0(dword_7E71C8->x0, (int)(dword_7E71C8->y0 + h.rest), dword_7E71C8->x1, dword_7E71C8->y1, 0x7F000000);
    }
}

/* points at a place, for two seconds */
void sub_13BF40(Vec3 *pos, unsigned short points)
{
    if (byte_749108 == 20) {
        memmove(&word_748F10[1], &word_748F10[0], 0);
        byte_749108--;
    }
    word_748F10[byte_749108].points = points;
    word_748F10[byte_749108].ticks = dword_4E8CEC * 2;
    word_748F10[byte_749108].age = 0.0f;
    word_748F10[byte_749108].pos.x = pos->x;
    word_748F10[byte_749108].pos.y = pos->y;
    word_748F10[byte_749108].pos.z = pos->z;
    byte_749108++;
}

void sub_13BFC0(void)
{
    int i;

    for (i = 0; i < byte_749108; i++) {
        word_748F10[i].ticks -= dword_4E7944;
        word_748F10[i].age += (float)dword_4E7944 / (dword_4E8CEC * 2) * 3.0f;
        if (word_748F10[i].ticks <= 0) {
            memmove(&word_748F10[1], &word_748F10[0], 0);
            byte_749108--;
            i--;
        }
    }
}

/* the points that rise from a place in the world */
void sub_13C060(void)
{
    int i;

    for (i = 0; i < byte_749108; i++) {
        if (word_748F10[i].ticks) {
            Vec3 pos;
            Vec4 clip;

            pos.x = word_748F10[i].pos.x;
            pos.y = word_748F10[i].pos.y + word_748F10[i].age;
            pos.z = word_748F10[i].pos.z;
            sub_389B0(1);
            matTransformPoint(dword_7B0CC0->mtx208, &pos);
            matTransformPoint4(dword_7B0CC0->mtx204, &pos, &clip);
            if (clip.z > 0.0f - clip.w && clip.z < clip.w) {
                int width, height;
                float sx = 1.0f / clip.w * clip.x, sy = 1.0f / clip.w * clip.y;
                int x = (int)(sx * dword_7E71C8->halfWidth + dword_7E71C8->cx);
                int y = (int)(dword_7E71C8->cy - sy * dword_7E71C8->halfHeight);
                float depth = 1.0f / clip.w * clip.z;

                sub_19D70(2);
                textSetFont(3);
                textSizeInt(&width, &height, strFormat("%d", word_748F10[i].points));
                x += -(width / 2);
                y += -(height / 2);
                if (x > dword_7E71C8->x0 && x < dword_7E71C8->x1 && y > dword_7E71C8->y0 && y < dword_7E71C8->y1 && depth < 1.0f) {
                    int alpha = (int)((float)word_748F10[i].ticks / (dword_4E8CEC * 2) * 127.0f);
                    unsigned int colour, shadow;

                    if (word_748F10[i].points >= 0) {
                        colour = alpha | 0x40696900;
                        shadow = alpha | 0x5000;
                    } else {
                        colour = alpha | 0x7F7F4000;
                        shadow = alpha | 0x50000000;
                    }
                    sub_41E30((float)x, (float)y, strFormat("%d", word_748F10[i].points), colour, shadow);
                }
            }
            sub_389B0(0);
        }
    }
}

/* who is talking, at the lower right */
void sub_13C290(void)
{
    int font = textSetFont(1);

    if (netIsActive()) {
        int i, n;

        sub_19D70(1);
        if (netIsClient() && dword_7DE30C == 7 && dword_774180[dword_774040.client].unk308 + dword_4E8CEC * 5 < dword_7497A8) {
            int texture = texGetId(1022);

            sub_1ED50(texture);
            sub_1F090(32, 128, 128, 224, 0, 0, TEXTURE(texture).width << 4, TEXTURE(texture).height << 4, 0x7F7F7F7F);
        }
        for (i = 0, n = 0; i < g_numPlayers; i++) {
            if (dword_7B0C7C->controller >= 0 && sub_2FB90(i, dword_7B0C7C->controller)) {
                char *name = netPlayerLabel(i);
                unsigned int colour = 0x7F7F7F7F;
                int y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - dword_4E68F8 * 5.0f - (n * 20 + 60) * dword_4E68F8);
                int x;

                if (byte_7DE455 == 2 || byte_7DE455 == 6 || byte_7DE455 == 7 || byte_7DE455 == 3 || (byte_7DE455 == 9 && byte_7DE456 == 4)) {
                    Chr *chr = g_players[i].prop->chr;

                    if (chr)
                        colour = (dword_4D1E38[chr->team - 1].colour & 0xFFFFFF00) | 0x7F;
                }
                sub_389B0(1);
                sub_40A40(name, dword_4E68F4 * 200.0f, 0, 1);
                x = (int)((float)(dword_7E71C8->x1 - dword_7A6148) - textWidth(name));
                sub_41E30((float)x, (float)(y + 2), name, colour, 127);
                sub_39010(x - 32, y, colour);
                textSetScale(1.0f, 1.0f, 1.0f);
                n++;
            }
        }
        textSetFont(font);
    }
}

void sub_13C510(void)
{
    int i;
    if (g_gameFlags & 1)
        for (i = sub_1CDAE0() - 1; i >= 0; i--) {
            dword_7451A0[i] = memAlloc(128, 1);
            dword_746EBC[i] = memAlloc(128, 1);
        }
}

static __inline float vecLength(float x, float y, float z)
{
    return ROOT(x * x + y * y + z * z);
}

/* the colour with another alpha, the bytes the other way round */
#define SWAP_WITH_ALPHA(c, a) (((((a) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))

/* names of the others over their heads, with a frame that opens when he is near and in sight */
void sub_13C560(void)
{
    if (dword_7B0C7C && dword_7B0C7C->controller >= 0 && dword_7B0C7C->prop && (g_gameFlags & 1)) {
        float *opened = dword_7451A0[dword_7B0C7C->controller];
        float *seen = dword_746EBC[dword_7B0C7C->controller];
        int    i;

        for (i = dword_74C37C - 1; i >= 0; i--) {
            Chr  *chr = dword_7A3580[i];
            int   visible = 1;
            Prop *prop;
            char *name;
            int   dead, talks;
            Vec3  pos;
            Vec4  clip;
            float dist;

            if (!chr)
                continue;
            prop = chr->prop;
            if (!prop || (chr->index == dword_7B0C7C->num && (dword_7B0CC0->flags & 4)))
                continue;
            if (chr->team != dword_7B0C7C->prop->chr->team) {
                if ((prop->unk00C & (1 << dword_7B0CC0->num)) && prop->obj && prop->obj->bones && prop->obj->mtx) {
                    Mtx  m, bone;
                    Vec3 way;

                    sub_1534E0(&m, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
                    matMul(&bone, prop->obj->mtx + prop->obj->bones->neck * 16, &m);
                    way.x = bone.m[3][0] - dword_7B0C7C->unk0B4.x;
                    way.y = bone.m[3][1] - dword_7B0C7C->unk0B4.y;
                    way.z = bone.m[3][2] - dword_7B0C7C->unk0B4.z;
                    visible = sub_88C60(dword_7B0C7C->unkF54, &dword_7B0C7C->unk0B4, &way, 0, 0, 0, 0, 0x2010278, 1, 0) == 0;
                } else {
                    visible = 0;
                }
            }
            if (chr->index < g_numPlayers) {
                if (!sub_3568C0(chr->index)
                    || (netIsActive() && unk_777240[chr->index].client && !(dword_774180[unk_777240[chr->index].client->index].flags & 0x10)))
                    continue;
                name = netPlayerLabel(chr->index);
                dead = playerIsDead(&g_players[chr->index]);
                talks = sub_2FB90(chr->index, dword_7B0C7C->controller);
                pos.x = prop->player->unk0A8;
                pos.y = prop->player->unk0AC;
                pos.z = prop->player->unk0B0;
            } else {
                name = (char *)chr->name;
                dead = chr->prop->health > 0.0f ? 0 : 1;
                pos.x = prop->pos.x;
                pos.y = prop->pos.y;
                pos.z = prop->pos.z;
                talks = 0;
            }
            dist = vecLength(dword_7B0CC0->unk27C.x - pos.x, dword_7B0CC0->unk27C.y - pos.y, dword_7B0CC0->unk27C.z - pos.z);
            pos.y = (dead ? 0.0f : 1.0f) + pos.y + 1.0f;
            if (dist < 8.0f && opened[i] < 1.0f)
                opened[i] = MIN(TICK * 6.0f + opened[i], 1.0f);
            else if (dist >= 8.0f && opened[i] > 0.0f)
                opened[i] = MAX(0.0f, opened[i] - TICK * 6.0f);
            if (visible)
                seen[i] = MIN(TICK * 3.0f + seen[i], 1.0f);
            else
                seen[i] = MAX(0.0f, seen[i] - TICK * 3.0f);
            if (dist > 50.0f || seen[i] < 0.00001f)
                continue;
            matTransformPoint(dword_7B0CC0->mtx208, &pos);
            matTransformPoint4(dword_7B0CC0->mtx204, &pos, &clip);
            if (clip.z > 0.0f - clip.w && clip.z < clip.w) {
                int   texture = texGetId(235);
                int   width = TEXTURE(texture).width;
                int   height = TEXTURE(texture).height;
                float w = width * dword_4E68F4 * 0.4f;
                float h = height * dword_4E68F8 * 0.2f;
                float left = (float)dword_7E71C8->x0;
                float right = (float)dword_7E71C8->x1;
                float top = (float)dword_7E71C8->y0;
                float bottom = (float)dword_7E71C8->y1;
                float nameWidth = 0.0f, nameHeight = 0.0f;
                float inv = 1.0f / clip.w;
                float x = ((clip.x * inv + 1.0f) * 0.5f) * (right - left) + left;
                float y = (0.5f - clip.y * inv * 0.5f) * (bottom - top) + top;
                float depth = inv * clip.z;
                float open = 0.0f;
                float alpha, x1, x2, y1, y2;
                unsigned int colour, inner, outer;

                textSetFont(19);
                y -= flt_7E7264 * 0.5f;
                if (dist > 45.0f)
                    alpha = clampFloat((50.0f - dist) * 0.2f, 0.0f, 1.0f) * 0.25f;
                else if (dist > 20.0f)
                    alpha = 0.25f;
                else if (dist > 15.0f)
                    alpha = clampFloat((20.0f - dist) * 0.2f, 0.0f, 1.0f) * 0.75f + 0.25f;
                else
                    alpha = 1.0f;
                alpha *= seen[i];
                alpha = chrFadeAlpha(&chr->fx) * alpha;
                colour = (dword_4D1E38[chr->team - 1].colour & 0xFFFFFF00) | (unsigned int)(alpha * 96.0f);
                sub_19D70(1);
                sub_389B0(1);
                if (dead) {
                    texture = texGetId(237);
                } else if (name) {
                    open = SINE(opened[i] * 1.5707964f);
                    if (open > 0.00001f) {
                        sub_40A40(name, textWidth(name) * MAX(0.00001f, open), 0, 1);
                        sub_3FCF0(&nameWidth, &nameHeight, name, 0);
                        x -= nameWidth * 0.5f;
                        y -= nameHeight * 0.5f;
                        if (x + nameWidth > left && x < right && y + nameHeight > top && y < bottom && depth < 1.0f)
                            sub_41E30(x, y, name, colour, (unsigned int)(alpha * 64.0f) & 0xFF);
                        textSetScale(1.0f, 1.0f, 1.0f);
                    }
                }
                inner = SWAP_WITH_ALPHA(colour, (unsigned int)(alpha * 64.0f));
                outer = SWAP_WITH_ALPHA(colour, (unsigned int)((1.0f - MIN(open, 0.75f)) * alpha * 64.0f));
                if (nameHeight > 0.00001f)
                    y += nameHeight * 0.5f;
                if (x > left && (x1 = x - w) < right && (y2 = y + h) > top && (y1 = y - h) < bottom) {
                    sub_1ED50(texture);
                    sub_1BA70(x1, y1, x, y2, 0, 0, width << 4, height << 4, inner, outer, inner, outer);
                }
                if (nameWidth > 0.00001f)
                    x += nameWidth;
                if ((x2 = x + w) > left && x < right && (y2 = y + h) > top && (y1 = y - h) < bottom) {
                    if (talks)
                        texture = texGetId(238);
                    sub_1ED50(texture);
                    sub_1BA70(x2, y1, x, y2, 0, 0, width << 4, height << 4, inner, outer, inner, outer);
                }
                sub_389B0(0);
            }
        }
    }
}

/* the end of a wave: points for the rest of the time */
void sub_13D090(int points, int bonus, int limit, int time, int flags, int unused)
{
    SoundRequest sound;
    int won;

    dword_74912C = points;
    dword_749130 = won = bonus < 0 ? 0 : bonus;
    dword_749134 = 0;
    dword_749138 = limit;
    dword_74913C = time;
    dword_74910C = points + bonus;
    if (flags & 1)
        dword_74910C *= 2;
    dword_749118 = flags;
    dword_749120 = 0;
    dword_74911C = 2;
    dword_749140 = dword_4E8CEC * 2;
    sub_45390(&sound);
    sound.id = 3429;
    dword_749114 = sub_45820(&sound);
    dword_749124 = points;
    dword_749128 = won;
}

void sub_13D150(int points, int unhurt, int unused)
{
    SoundRequest sound;
    dword_74910C = points;
    dword_749118 = unhurt;
    dword_749110 = 0;
    dword_749120 = -10;
    dword_74911C = 1;
    sub_45390(&sound);
    sound.id = 3429;
    dword_749114 = sub_45820(&sound);
}

/* the points counted up after a stage; a button jumps to the end of each part */
void sub_13D1B0(void)
{
    switch (dword_74911C) {
    case 1:
        if (dword_749120 < dword_74910C)
            dword_749120 += 10;
        if (dword_749120 >= dword_74910C) {
            dword_749120 = dword_74910C;
            dword_749140 = dword_4E8CEC * 3;
            dword_74911C = 4;
            sub_45460(dword_749114);
            dword_749114 = 0;
            sub_21780(3430);
        }
        if (padGetButtons(0) & S32(dword_7B0C7C, 0x20)) {
            dword_74911C = 4;
            dword_749140 = dword_4E8CEC * 3;
            sub_45460(dword_749114);
            dword_749114 = 0;
            sub_21780(3430);
            dword_749120 = dword_74910C;
        }
        break;
    case 2:
        dword_749140 -= dword_4E7944;
        if (dword_749140 < 0) {
            if (dword_749120 < dword_74912C) {
                dword_749124 -= dword_4E7944 * 10;
                dword_749120 += dword_4E7944 * 10;
            }
            if (dword_749120 >= dword_74912C) {
                dword_749120 = dword_74912C;
                dword_749124 = 0;
                dword_749140 = dword_4E8CEC * 3;
                dword_74911C = 3;
                sub_45460(dword_749114);
                dword_749114 = 0;
                sub_21780(3430);
            }
            if (padGetButtons(0) & S32(dword_7B0C7C, 0x20)) {
                dword_74911C = 3;
                dword_749140 = dword_4E8CEC;
                sub_45460(dword_749114);
                dword_749114 = 0;
                sub_21780(3430);
                dword_749124 = 0;
                dword_749120 = dword_74912C;
            }
        }
        break;
    case 3:
        dword_749140 -= dword_4E7944;
        if (dword_749140 < 0) {
            if (dword_749120 < dword_74912C + dword_749130) {
                dword_749120 += dword_4E7944 * 10;
                dword_749128 -= dword_4E7944 * 10;
            }
            if (dword_749120 >= dword_74912C + dword_749130) {
                dword_749120 = dword_74912C + dword_749130;
                dword_749128 = 0;
                dword_749140 = dword_4E8CEC * 3;
                dword_74911C = 5;
                sub_45460(dword_749114);
                dword_749114 = 0;
                sub_21780(3430);
            }
            if (padGetButtons(0) & S32(dword_7B0C7C, 0x20)) {
                dword_74911C = 5;
                dword_749140 = dword_4E8CEC * 3;
                sub_45460(dword_749114);
                dword_749114 = 0;
                sub_21780(3430);
                dword_749128 = 0;
                dword_749120 = dword_74912C + dword_749130;
            }
        }
        break;
    case 4:
    case 5:
        dword_749140 -= dword_4E7944;
        if (dword_749140 <= 0)
            dword_74911C = 6;
        if (padGetButtons(0) & S32(dword_7B0C7C, 0x20))
            dword_74911C = 6;
        break;
    }
}

/* the points after a stage: first the sum alone, then the list with what was taken off.
   FORM UNCERTAIN: x has a value before names is set to 0, and nothing reads it. Shown: in names + x names is loaded and x added to it (0x13D899, 0x13D8A2), and names is set at the head (0x13D4EB).
   Our compiler puts the one of the two first that is first set later. That it was a start value of 0 is a guess, another value gives the same bytes.
   Not the same bytes: a start value for title, one or two unread ints, x set in two statements behind the first text, x and y at the head of the function, one to three steps without code.
   The start value of numbers is read by its first MAX. That of y is not needed for the match and stands here as the same habit (guess) */
void sub_13D4C0(void)
{
    switch (dword_74911C) {
    case 2:
    case 3:
    case 5:
        if (dword_74910C) {
            int x = 0, y = 0;
            int title, line, names = 0, numbers = 0;
            char buffer[100];

            textSetFont(9);
            textSizeInt(&title, &line, strFormat(sub_3D7B0(5638)));
            x = dword_7E71DC - title / 2;
            y = (int)((float)(dword_7E71C8->y0 + dword_7A6144) + dword_4E68F8 * 100.0f);
            sub_41E30((float)x, (float)y, strFormat(sub_3D7B0(5638)), 0x4069697F, 0x507F);
            y = (int)(line * 1.5f + (float)y);
            textSetFont(3);
            textSizeInt(&names, &line, sub_3D7B0(5725));
            names = (int)MAX(names, textWidth(sub_3D7B0(5726)));
            names = (int)MAX(names, textWidth(sub_3D7B0(5727)));
            names = (int)MAX(names, textWidth(sub_3D7B0(5728)));
            numbers = (int)MAX(numbers, textWidth(strFormat("%d", dword_749124)));
            sub_65040(buffer, dword_749138);
            numbers = (int)MAX(numbers, textWidth(strFormat("%s", buffer)));
            sub_65040(buffer, dword_74913C);
            numbers = (int)MAX(numbers, textWidth(strFormat("%s", buffer)));
            numbers = (int)MAX(numbers, textWidth(strFormat("%d", dword_749120)));
            names += 50;
            sub_41DC0((float)x, (float)y, strFormat("%s:", sub_3D7B0(5725)), 0x4069697F);
            sub_41DC0((float)(names + x), (float)y, strFormat("%d", dword_749124), 0x4069697F);
            y = (int)(line * 1.5f + (float)y);
            sub_65040(buffer, dword_749138);
            sub_41DC0((float)x, (float)y, strFormat("%s:", sub_3D7B0(5726)), 0x4069697F);
            sub_41DC0((float)(names + x), (float)y, strFormat("%s", buffer), 0x4069697F);
            y = (int)(line * 1.5f + (float)y);
            sub_65040(buffer, dword_74913C);
            sub_41DC0((float)x, (float)y, strFormat("%s:", sub_3D7B0(5727)), 0x4069697F);
            sub_41DC0((float)(names + x), (float)y, strFormat("%s", buffer), 0x4069697F);
            y = (int)(line * 1.5f + (float)y);
            sub_41DC0((float)x, (float)y, strFormat("%s:", sub_3D7B0(5728)), 0x4069697F);
            sub_41DC0((float)(names + x), (float)y, strFormat("%d", dword_749128), 0x4069697F);
            y = (int)(line * 2.5f + (float)y);
            sub_41DC0((float)x, (float)y, strFormat("%s:", sub_3D7B0(5725)), 0x4069697F);
            sub_41DC0((float)(names + x), (float)y, strFormat("%d", dword_749120), 0x4069697F);
        }
        break;
    case 1:
    case 4:
        if (dword_74910C) {
            int width, height, x, y;

            if (dword_749118 & 1) {
                sub_19D70(1);
                textSetFont(13);
                textSizeInt(&width, &height, strFormat(sub_3D7B0(5637)));
                x = dword_7E71DC - width / 2;
                y = 175 - height / 2;
                sub_41E30((float)x, (float)y, strFormat(sub_3D7B0(5637)), 0x4069697F, 0x507F);
            }
            textSetFont(9);
            textSizeInt(&width, &height, strFormat(sub_3D7B0(5638)));
            x = dword_7E71DC - width / 2;
            y = dword_7E71D0 - height / 2;
            sub_41E30((float)x, (float)y, strFormat(sub_3D7B0(5638)), 0x4069697F, 0x507F);
            sub_3FA70(1);
            y = (int)(height * 1.5f + (float)y);
            textSizeInt(&width, &height, strFormat("%d", dword_749120));
            x = dword_7E71DC - width / 2;
            sub_41E30((float)x, (float)y, strFormat("%d", dword_749120), 0x4069697F, 0x507F);
            sub_3FA70(0);
        }
        break;
    }
}

int sub_13DCD0(void)
{
    if (dword_74911C == 6) {
        dword_74911C = 0;
        return 1;
    }
    return 0;
}

int sub_13DCF0(void)
{
    if (byte_7DE455 > 0u && (byte_7DE455 <= 3 || byte_7DE455 == 6))
        return 1;
    switch (byte_7DE456) {
    case 5: case 6: case 7: case 9: case 11: case 12: case 15: case 18:
        return 1;
    }
    return 0;
}

/* the weapons of all who have a place in the round, in one or two rows; those of the players pulse */
void sub_13DD40(int x, int y, int width, int height, float alpha)
{
    int   count = 0;
    int   i, step, half, high, start, at;
    unsigned int colour;
    float grow;

    for (i = 0; i < dword_74C37C; i++)
        if (dword_7DE4C0[i] >= 0 && sub_646A0(&g_chrs[dword_7DE4C0[i]]))
            count++;
    if (count) {
        count = count < MOST_WEAPONS() ? count : MOST_WEAPONS();
        step = width / (MOST_WEAPONS() >> 1) - 2;
        if (count > MOST_WEAPONS() >> 1)
            high = height >> 1;
        else
            high = height;
        high >>= 1;
        start = (step >> 1) - (width >> 1) + x + 1;
        half = step >> 1;
        at = start;
        colour = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
        sub_19D70(1);
        grow = SINE(dword_7DE318 * 0.1f) * 1.4f;
        for (i = 0; i < dword_74C37C && i < count; i++) {
            if (dword_7DE4C0[i] >= 0) {
                int picture = sub_2BE690(g_chrs[dword_7DE4C0[i]].type48, g_chrs[dword_7DE4C0[i]].unkC0D);

                if (picture != -1) {
                    int texture = texGetId(picture);
                    int u = TEXTURE(texture).width;
                    int v = TEXTURE(texture).height;
                    int line;

                    if (count > MOST_WEAPONS() >> 1) {
                        if (i < MOST_WEAPONS() >> 1)
                            line = y - high - 1;
                        else
                            line = high - (dword_74CF64 == 0) + y;
                    } else {
                        line = y;
                    }
                    sub_1ED50(texture);
                    if (dword_7DE4C0[i] < g_numPlayers)
                        sub_1B7B0((float)(at - half) - dword_4E68F4 * grow, (float)(line - high) - dword_4E68F8 * grow,
                                  (float)(at + half) + dword_4E68F4 * grow, (float)(line + high) + dword_4E68F8 * grow, 0, 0, u << 4, v << 4, colour);
                    else
                        sub_1F090(at - half, line - high, at + half, line + high, 0, 0, u << 4, v << 4, colour);
                    if (i + 1 == MOST_WEAPONS() >> 1)
                        at = start;
                    else
                        at += step + 2;
                }
            }
        }
    }
}

/* the names of the teams the players here are in: both, to the left and right of x, or the only one, in the middle */
void sub_13E430(int x, int y, int width, int height, float alpha)
{
    SideTexts *texts = (SideTexts *)g_huds[0].fade.item;
    int   team = 0, both = 0;
    int   i;

    for (i = sub_1CDAE0() - 1; i >= 0; i--) {
        Player *player = &g_players[sub_356800(i)];
        if (team && team != player->prop->chr->team) {
            both = 1;
            break;
        }
        team = player->prop->chr->team;
    }
    if (texts && team > 0) {
        if (both) {
            char *first = sub_3D7B0(texts->first);
            char *second = sub_3D7B0(texts->second);
            int   font = textSetFont(19);
            int   left, top;
            unsigned int light;

            if (dword_79094C == 100) {
                first = sub_33C4F0(0, -1);
                second = sub_33C4F0(1, -1);
            }
            sub_40A40(first, dword_4E68F4 * 200.0f, 0, 1);
            left = (int)(unsigned int)((float)x - (textWidth(first) + dword_4E68F4 * 4.0f));
            top = (int)(unsigned int)((float)y - textHeight(first) * 0.5f);
            light = (unsigned int)(alpha * 96.0f);
            sub_41DC0((float)left, (float)top, first, (dword_4D1E38[0].colour & 0xFFFFFF00) | light);
            sub_40A40(second, dword_4E68F4 * 200.0f, 0, 1);
            left = (int)(dword_4E68F4 * 4.0f + (float)x);
            top = (int)(unsigned int)((float)y - textHeight(second) * 0.5f);
            sub_41DC0((float)left, (float)top, second, (dword_4D1E38[1].colour & 0xFFFFFF00) | light);
            textSetScale(1.0f, 1.0f, 1.0f);
            textSetFont(font);
        } else {
            char *text = sub_3D7B0(team == 1 ? texts->first : texts->second);
            int   font = textSetFont(19);
            int   left, top;

            if (dword_79094C == 100)
                text = sub_33C4F0(team != 1, -1);
            sub_40A40(text, dword_4E68F4 * 200.0f, 0, 1);
            left = (int)(unsigned int)((float)x - textWidth(text) * 0.5f);
            top = (int)(unsigned int)((float)y - textHeight(text) * 0.5f);
            sub_41DC0((float)left, (float)top, text, (dword_4D1E38[team - 1].colour & 0xFFFFFF00) | (unsigned int)(alpha * 96.0f));
            textSetScale(1.0f, 1.0f, 1.0f);
            textSetFont(font);
        }
    }
}

/* NONMATCHING: 5 of 279 instructions: count is read from the stack again where the original keeps it in a register, and the place where height is loaded;
   difftest INCOMPLETE (seeds 1, 77, 5303: 8 conclusive runs, up to 13% of the code).
   the weapons of all who are still in, in one or two rows; those of the players pulse */
void sub_13E090(int x, int y, int width, int height, float alpha)
{
    int   count = 0, shown;
    int   i, step, half, high, start, at;
    unsigned int colour;
    float grow;

    for (i = 0; i < g_numPlayers + dword_7A2958; i++)
        if (sub_3568C0(i) && !(dword_7A2BC8 & (1 << g_chrs[i].index)))
            count++;
    if (count) {
        count = count < MOST_WEAPONS() ? count : MOST_WEAPONS();
        step = width / (MOST_WEAPONS() >> 1) - 2;
        high = height;
        if (count > MOST_WEAPONS() >> 1)
            high = height >> 1;
        high >>= 1;
        start = (step >> 1) - (width >> 1) + x + 1;
        half = step >> 1;
        at = start;
        colour = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00;
        sub_19D70(1);
        grow = SINE(dword_7DE318 * 0.1f) * 1.4f;
        for (i = 0, shown = 0; i < g_numPlayers + dword_7A2958 && shown < count; i++) {
            if (sub_3568C0(i) && !(dword_7A2BC8 & (1 << g_chrs[i].index))) {
                int picture = sub_2BE690(g_chrs[i].type48, g_chrs[i].unkC0D);

                if (picture != -1) {
                    int texture = texGetId(picture);
                    int u = TEXTURE(texture).width;
                    int v = TEXTURE(texture).height;
                    int line;

                    if (count > MOST_WEAPONS() >> 1) {
                        if (shown < MOST_WEAPONS() >> 1)
                            line = y - high - 1;
                        else
                            line = high - (dword_74CF64 == 0) + y;
                    } else {
                        line = y;
                    }
                    sub_1ED50(texture);
                    if (i < g_numPlayers)
                        sub_1B7B0((float)(at - half) - dword_4E68F4 * grow, (float)(line - high) - dword_4E68F8 * grow,
                                  (float)(at + half) + dword_4E68F4 * grow, (float)(line + high) + dword_4E68F8 * grow, 0, 0, u << 4, v << 4, colour);
                    else
                        sub_1F090(at - half, line - high, at + half, line + high, 0, 0, u << 4, v << 4, colour);
                    if (shown + 1 == MOST_WEAPONS() >> 1)
                        at = start;
                    else
                        at += step + 2;
                    shown++;
                }
            }
        }
    }
}

/* the flags of the teams in a row: one that is away pulses, one that ... has a second picture over it (guess) */
void sub_13E760(int x, int y, int width, int height, float alpha)
{
    int   teams = byte_7DE403 > 2 ? byte_7DE403 : 2;
    int   texture = texGetId(220);
    int   u = TEXTURE(texture).width;
    int   v = TEXTURE(texture).height;
    int   size = width / teams - 8 < 38 ? width / teams - 8 : 38;
    int   half = size >> 1;
    int   high = (int)((int)((float)v / u * size) * dword_4E68F8) >> 1;
    int   at = half - (width >> 1) + x + 2;
    int   step = (width - (int)(size * dword_4E68F4) - 4) / (teams - 1);
    int   i;


    for (i = 0; i < teams; i++) {
        unsigned int colour = dword_4D1E38[i].colour;

        if (sub_274330(i + 1)) {
            colour = sub_154D50(colour, 0x7F7F7F80, (SINE(dword_7DE318 * 0.12f) + 1.0f) * 0.5f);
            sub_1ED50(texGetId(220));
            sub_1F090(at - half, y - high, at + half, y + high, 0, 0, u * 16, v * 16, (colour & 0xFFFFFF00) | (unsigned int)((colour & 0xFF) * alpha));
        } else if (sub_274380(i + 1)) {
            colour = (colour & 0xFFFFFF00) | (unsigned int)((colour & 0xFF) * alpha);
            sub_1ED50(texGetId(220));
            sub_1F090(at - half, y - high, at + half, y + high, 0, 0, u * 16, v * 16, colour);
            sub_1ED50(texGetId(222));
            sub_1F090(at - half, y - high, at + half, y + high, 0, 0, u * 16, v * 16, colour);
        } else {
            sub_1ED50(texGetId(220));
            sub_1F090(at - half, y - high, at + half, y + high, 0, 0, u * 16, v * 16, (colour & 0xFFFFFF00) | (unsigned int)((colour & 0xFF) * alpha));
        }
        at += step;
    }
}

/* the weapon of the one who is it, by the kind of game; x, y the middle of its place */
void sub_13EA80(int x, int y, int width, int height, float alpha)
{
    unsigned int a = (unsigned int)(alpha * 127.0f);
    int   colour = a | 0x7F7F7F00;
    int   texture = -1;
    int   i;

    switch (byte_7DE456) {
    case 6:
        if (dword_7DE3E0 < 0 || dword_7DE3E0 >= g_numPlayers + dword_7A2958 || !sub_3568C0(dword_7DE3E0))
            return;
        texture = sub_2BE690(g_chrs[dword_7DE3E0].type48, g_chrs[dword_7DE3E0].unkC0D);
        break;
    case 11: {
        unsigned int c;

        for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
            if (sub_3568C0(i) && (dword_7A2BC8 & (1 << i))) {
                texture = sub_2BE690(g_chrs[i].type48, g_chrs[i].unkC0D);
                break;
            }
        }
        c = 27 - (unsigned int)((SINE(dword_7DE318 * 0.12f) + 1.0f) * -50.0f);
        colour = ((((0x7F00 | c) << 8) | c) << 8) | a;
        break;
    }
    case 18:
        if (!dword_7DE320 || dword_7DE320->kind != 8)
            return;
        texture = sub_2BE690(dword_7DE320->chr->type48, dword_7DE320->chr->unkC0D);
        break;
    default:
        return;
    }
    if (texture != -1) {
        int icon = texGetId(texture);
        int u = TEXTURE(icon).width;
        int v = TEXTURE(icon).height;
        int w = 32;
        int h = (int)((int)((float)v / u * w) * dword_4E68F8);

        w = (int)(w * dword_4E68F4);
        w >>= 1;
        h >>= 1;
        sub_1ED50(icon);
        sub_1F090(x - w, y - h, x + w, y + h, 0, 0, u << 4, v << 4, colour);
    }
}

/* the flags of the first two teams between two ends of a bar: how long yet, a flag for each point to hold, and who has more (guess) */
void sub_13ECC0(int x, int y, int width, int height, float alpha)
{
    if (dword_74C394 > 0) {
        int   blend = sub_19650(0);
        int   filter = sub_19D70(1);
        int   frame = texGetId(217);
        int   bar = texGetId(218);
        int   flag = texGetId(234);
        int   u = TEXTURE(frame).width;
        int   v = TEXTURE(frame).height;
        int   flagWidth = TEXTURE(flag).width;
        int   flagHeight = TEXTURE(flag).height;
        int   first = sub_64160(1);
        int   second = sub_64160(2);
        unsigned int a = (unsigned int)(alpha * 90.0f);
        unsigned int colour1 = (dword_4D1E38[0].colour & 0xFFFFFF00) | a;
        unsigned int colour2 = (dword_4D1E38[1].colour & 0xFFFFFF00) | a;
        unsigned int colour, dim;
        float part, left, right, top, bottom, upper, lower, from, to, share, at, scaleY, w, h, flagX, flagY, middle;
        int   i;

        if (!first)
            part = !second ? 0.5f : 0.0f;
        else if (!second)
            part = 1.0f;
        else
            part = (float)first / (float)(first + second);
        left = (float)(x - (width >> 1) + 2);
        right = (float)((width >> 1) + x - 2);
        top = (float)(y - (height >> 1));
        bottom = (float)(y + (height >> 1));
        from = dword_4E68F4 * 10.0f + left;
        to = right - dword_4E68F4 * 9.0f;
        upper = (bottom - top) * 0.25f + top;
        lower = (bottom - top) * 0.75f + top;
        share = CLAMP_UNIT(1.0f - (float)dword_6F11A8 / (float)(dword_4E8CEC * 15));       /* of the time */
        at = (to - from) * share + from;
        w = flagWidth * dword_4E68F4;
        share = MIN((right - left) / (float)dword_74C394 / w, 1.0f);       /* of the size of a flag */
        h = flagHeight * dword_4E68F8;
        scaleY = MIN((lower - upper) / h, 1.0f);
        share = MIN(scaleY, share);
        w *= share;
        h *= share;
        flagX = (right + left) * 0.5f - (float)dword_74C394 * w * 0.5f;
        flagY = (lower + upper) * 0.5f - h * 0.5f;
        sub_1ED50(flag);
        for (i = 0; i < dword_74C394; i++) {
            struct Pickup *stand = dword_7A2C60[i].prop->pickup;
            int   u0 = flagWidth << 2, u1 = (flagWidth << 4) - u0, v0 = flagHeight << 2, v1 = (flagHeight << 4) - v0;

            if (stand->team) {
                colour = dword_4D1E38[stand->team - 1].colour;
                colour = (colour & 0xFFFFFF00) | (unsigned int)((colour & 0xFF) * alpha);
            } else {
                colour = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x64646400;
            }
            sub_1F090((int)flagX, (int)flagY, (int)(flagX + w), (int)(flagY + h), u0, v0, u1, v1, colour);
            flagX += w;
        }
        sub_1ED50(bar);
        colour = first > second ? colour1 : second > first ? colour2 : (a & 0xFF) | 0x40404000;
        colour = SWAP_COLOUR(colour);
        sub_1BA70(at, top + 0.5f, to, upper, u << 4, 0, u << 4, v << 4, colour, colour, colour, colour);
        flt_747850 += (part - flt_747850) * (1.0f / (float)dword_4E8CEC) * dword_4E794C;
        middle = (to - from) * CLAMP_UNIT(flt_747850) + from;
        colour1 = SWAP_COLOUR(colour1);
        dim = (colour1 & 0xFFFFFF) | ((colour1 >> 2) & 0x3F000000);
        sub_1BA70(from, lower + 0.5f, middle, bottom, u << 4, 0, u << 4, v << 4, colour1, dim, colour1, dim);
        colour2 = SWAP_COLOUR(colour2);
        dim = (colour2 & 0xFFFFFF) | ((colour2 >> 2) & 0x3F000000);
        sub_1BA70(middle, lower + 0.5f, to, bottom, u << 4, 0, u << 4, v << 4, dim, colour2, dim, colour2);
        from = u * dword_4E68F4 + left;
        to = right - u * dword_4E68F4;
        colour = ((colour >> 1) & 0x7F000000) | (colour & 0xFFFFFF);
        sub_1ED50(frame);
        sub_1BA70(left, top, from, upper, 0, 0, u << 4, v << 4, colour, colour, colour, colour);
        sub_1BA70(right, top, to, upper, 0, 0, u << 4, v << 4, colour, colour, colour, colour);
        sub_1BA70(left, lower, from, bottom, 0, 0, u << 4, v << 4, colour, colour, colour, colour);
        sub_1BA70(right, lower, to, bottom, 0, 0, u << 4, v << 4, colour, colour, colour, colour);
        sub_1BA70(from, top, to, upper, u << 4, 0, u << 4, v << 4, colour, colour, colour, colour);
        sub_1BA70(from, lower, to, bottom, u << 4, 0, u << 4, v << 4, colour, colour, colour, colour);
        sub_19650(blend);
        sub_19D70(filter);
    }
}

/* the display at the top of the screen for the kind of game: its size, the box behind it and the function that draws it */
void sub_13F410(float level)
{
    float wide = sub_1CDAE0() == 1 ? 150.0f : 300.0f;
    void  (*draw)(int, int, int, int, float) = 0;
    int   width, height, i, count;

    switch (byte_7DE456) {
    case 16: {
        SideTexts *texts = (SideTexts *)g_huds[0].fade.item;
        int   team = 0, both = 0;

        for (i = sub_1CDAE0() - 1; i >= 0; i--) {
            Player *player = &g_players[sub_356800(i)];
            if (team && team != player->prop->chr->team) {
                both = 1;
                break;
            }
            team = player->prop->chr->team;
        }
        if (texts && team > 0) {
            if (both) {
                char *first = sub_3D7B0(texts->first);
                char *second = sub_3D7B0(texts->second);
                int   font = textSetFont(19);
                int   w1, w2, h1, h2;

                if (dword_79094C == 100) {
                    first = sub_33C4F0(0, -1);
                    second = sub_33C4F0(1, -1);
                }
                sub_40A40(first, dword_4E68F4 * 200.0f, 0, 1);
                w1 = (int)(unsigned int)(textWidth(first) + dword_4E68F4 * 8.0f);
                h1 = (int)(unsigned int)textHeight(first);
                sub_40A40(second, dword_4E68F4 * 200.0f, 0, 1);
                w2 = (int)(unsigned int)(textWidth(second) + dword_4E68F4 * 8.0f);
                h2 = (int)(unsigned int)textHeight(second);
                textSetScale(1.0f, 1.0f, 1.0f);
                textSetFont(font);
                width = MAX(w1, w2) * 2;
                height = MAX(h1, h2);
            } else {
                char *text = sub_3D7B0(team == 1 ? texts->first : texts->second);
                int   font = textSetFont(19);

                if (dword_79094C == 100)
                    text = sub_33C4F0(team != 1, -1);
                sub_40A40(text, dword_4E68F4 * 200.0f, 0, 1);
                width = (int)(unsigned int)(textWidth(text) + dword_4E68F4 * 8.0f);
                height = (int)(unsigned int)textHeight(text);
                textSetScale(1.0f, 1.0f, 1.0f);
                textSetFont(font);
            }
            draw = sub_13E430;
        }
        break;
    }
    case 7:
        count = 0;
        for (i = 0; i < dword_74C37C; i++)
            if (dword_7DE4C0[i] >= 0 && sub_646A0(&g_chrs[dword_7DE4C0[i]]))
                count++;
        width = (int)(dword_4E68F4 * wide);
        height = (int)(dword_4E68F8 * 58.0f);
        if (count <= MOST_WEAPONS() >> 1)
            height >>= 1;
        draw = sub_13DD40;
        break;
    case 5:
        width = (int)(dword_4E68F4 * 64.0f);
        height = (int)(dword_4E68F8 * 28.0f);
        draw = sub_13E760;
        break;
    case 6:
    case 11:
    case 18:
        width = (int)(dword_4E68F4 * 36.0f);
        height = (int)(dword_4E68F8 * 32.0f);
        draw = sub_13EA80;
        break;
    case 9:
        count = 0;
        for (i = 0; i < dword_74C37C; i++)
            if (dword_7DE4C0[i] >= 0 && sub_646A0(&g_chrs[dword_7DE4C0[i]]))
                count++;
        width = (int)(dword_4E68F4 * wide);
        height = (int)(dword_4E68F8 * 58.0f);
        if (count <= MOST_WEAPONS() >> 1)
            height >>= 1;
        draw = sub_13DD40;
        break;
    case 12:
        count = 0;
        for (i = 0; i < g_numPlayers + dword_7A2958; i++)
            if (sub_3568C0(i) && !(dword_7A2BC8 & (1 << g_chrs[i].index)))
                count++;
        width = (int)(dword_4E68F4 * wide);
        height = (int)(dword_4E68F8 * 58.0f);
        if (count <= MOST_WEAPONS() >> 1)
            height >>= 1;
        draw = sub_13E090;
        break;
    case 15:
        width = (int)(dword_4E68F4 * 112.0f);
        height = (int)(dword_4E68F8 * 32.0f);
        draw = sub_13ECC0;
        break;
    }
    if (draw) {
        int   half = height >> 1;
        int   x = ((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) >> 1) + dword_7E71C8->x0;
        int   y;
        float cy, x0, y0, x1, y1;

        dword_7490A4 = height;
        x += dword_7A6140;
        y = sub_1CDAE0() == 1 ? dword_7E71C8->y0 + dword_7A6144 + half : SCREEN_CENTRE();
        if (sub_1CDAE0() == 1)
            level *= sub_12C7B0();
        cy = (float)(sub_1CDAE0() == 1 ? dword_7E71C8->y0 + dword_7A6144 + half : SCREEN_CENTRE());
        x0 = (float)(SCREEN_MIDDLE() - (width >> 1)) - dword_4E68F4 * 4.0f;
        y0 = (cy - (float)half) - dword_4E68F8 * 4.0f;
        x1 = (float)(SCREEN_MIDDLE() + (width >> 1)) + dword_4E68F4 * 4.0f;
        y1 = ((float)half + cy) + dword_4E68F8 * 4.0f;
        sub_19D70(1);
        sub_131090(x0, y0, x1, y1, level);
        sub_19D70(1);
        draw(x, y, width, height, level);
    } else {
        flt_745198 = 0.0f;
        dword_7490A4 = 0;
    }
}

/* a text with a wide soft edge and a narrow one round it */
static void sub_13FB30(int wide, int narrow, char *text, float x, float y, unsigned int colour)
{
    sub_41DC0(x - 2.0f, y - 2.0f, text, wide);
    sub_41DC0(x + 2.0f, y + 2.0f, text, wide);
    sub_41DC0(x + 2.0f, y - 2.0f, text, wide);
    sub_41DC0(x - 2.0f, y + 2.0f, text, wide);
    sub_41DC0(x - 1.0f, y - 1.0f, text, narrow);
    sub_41DC0(x + 1.0f, y + 1.0f, text, narrow);
    sub_41DC0(x + 1.0f, y - 1.0f, text, narrow);
    sub_41DC0(x - 1.0f, y + 1.0f, text, narrow);
    sub_41DC0(x, y, text, colour);
}

/* the name of the level and the text under it, for the first seconds */
void sub_13FC50(void)
{
    LevelInfo *level = sub_64D90(dword_79094C);
    float t = clampFloat((1.0f / (float)dword_4E8CEC) * dword_7DE318 * 0.2f, 0.0f, 1.0f);
    if (level && t < 1.0f) {
        char *name = sub_3D7B0(level->unk00);
        char *text = sub_3D7B0(level->nameId);
        int   blend = sub_19650(0);
        int   filter = sub_19D70(1);
        int   font = textSetFont(6);
        float high2 = textHeight(text);
        float high = textHeight(name);
        float x = (float)(dword_7E71C8->x0 + dword_7A6140);
        float y = (float)(dword_7E71C8->y1 - dword_7A614C) < ((float)(dword_7E71C8->y1 - 70) + high2) ? (float)(dword_7E71C8->y1 - dword_7A614C) : ((float)(dword_7E71C8->y1 - 70) + high2);
        float wave = (SINE((t * 2.0f - 0.5f) * 3.1415927f) + 1.0f) * 0.5f;
        float ramp = t < 0.5f ? t * 2.0f : (1.0f - t) * 2.0f;
        unsigned int colour = ((unsigned int)(CLAMP_UNIT(wave) * 127.0f) & 0xFF) | 0x7F7F7F00;
        unsigned int a = (unsigned int)(CLAMP_UNIT(wave) * 127.0f) & 0xFF;
        unsigned int b = (unsigned int)(CLAMP_UNIT(ramp) * 127.0f) & 0xFF;

        if (byte_7DE455 == 10 && g_numPlayers > 1)
            y = (float)(dword_7E71C8->y1 - dword_7A614C);
        sub_13FB30(a, b, name, x, y - high2 - high - 5.0f, colour);
        sub_13FB30(a, b, text, x, y - high2, colour);
        sub_19650(blend);
        sub_19D70(filter);
        textSetFont(font);
    }
}

/* 0 to 1 and back: held at a half in the middle */
#define FADE_IN_OUT(t) ((t) < 0.5f ? MIN(0.25f, t) * 2.0f : 1.0f - MIN(0.25f, 1.0f - (t)) * 2.0f)

/* a challenge, for the first seconds: its name and what each medal needs (guess). The widths handed to sub_40A40 are never above 0: MIN(room, 0.0f), as in the original */
void sub_13FF70(void)
{
    ModeDef *def = gameModeGetCurrentDef();
    float t = clampFloat((1.0f / (float)dword_4E8CEC) * dword_7DE318 * 0.2f, 0.0f, 1.0f);

    if (def && t < 1.0f) {
        int   blend = sub_19650(0);
        int   filter = sub_19D70(1);
        int   font = textSetFont(6);
        float middle = (float)(((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) >> 1) + dword_7E71C8->x0 + dword_7A6140);
        float half = (dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140) * 0.325f;
        float left = middle - half;
        float right = half + middle;
        float y = (float)(dword_7E71C8->y1 - dword_7A614C);
        float bottom = y;
        char *text = sub_3D7B0(def->nameId);
        float part = CLAMP_UNIT(FADE_IN_OUT(t));
        float wave = (SINE((part * 2.0f - 0.5f) * 3.1415927f) + 1.0f) * 0.5f;
        float ramp = part < 0.5f ? part * 2.0f : (1.0f - part) * 2.0f;
        unsigned int colour = ((unsigned int)(CLAMP_UNIT(wave) * 127.0f) & 0xFF) | 0x64646400;
        float high, name, room, value, wide, step;
        int   mode, i;

        textSetFont(6);
        y -= flt_7E7264;
        textSetFont(19);
        y -= flt_7E7264 * 4.0f;
        sub_1A0D0(8, (int)(left - 4.0f), (int)(y - 4.0f), (int)(right + 4.0f), (int)(bottom + 4.0f), 0);
        sub_2D7F90((int)(left - 4.0f), (int)(y - 4.0f), (int)(right + 4.0f), (int)(bottom + 4.0f), 20, ramp);
        textSetFont(6);
        sub_40A40(text, right - left, 0, 1);
        sub_41DC0(left, y, text, colour);
        y += textHeight(text);
        textSetFont(19);
        mode = dword_7DE470;
        high = flt_7E7264;
        step = (high / dword_4E68F8) * dword_4E68F4;
        name = (step * 0.25f) + step;
        room = right - (left + name);
        value = MIN(room, 0.0f) * 0.25f;
        wide = MIN(room, 0.0f) * 0.75f;
        sub_2BF650(sub_69930(0, mode)->value, (int)left, (int)y, (int)step, (int)high, wave);
        text = sub_3D7B0(984);
        sub_40A40(text, value, 0, 1);
        sub_41DC0(left + name, y, text, colour);
        text = sub_69930(0, mode)->unk00 ? sub_231FB0(mode) : sub_3D7B0(985);
        sub_40A40(text, wide, 0, 1);
        sub_41DC0(right - textWidth(text), y, text, colour);
        for (i = 3; i > 0; i--) {
            y += flt_7E7264;
            sub_2BF650(i, (int)left, (int)y, (int)step, (int)high, wave);
            text = strFormat("%s:", sub_66470(i));
            sub_40A40(text, value, 0, 1);
            sub_41DC0(left + name, y, text, colour);
            text = sub_2306B0(mode, i);
            sub_40A40(text, wide, 0, 1);
            sub_41DC0(right - textWidth(text), y, text, sub_664E0(i, wave));
        }
        textSetScale(1.0f, 1.0f, 1.0f);
        sub_19650(blend);
        sub_19D70(filter);
        textSetFont(font);
    }
}
void sub_140560(void)
{
    int i, j;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 18; j++) {
            dword_746ED0[i][j].a = 0.0f;
            dword_746ED0[i][j].b = 0.0f;
            dword_746ED0[i][j].d = -1;
            dword_746ED0[i][j].c = -1.0f;
        }
    }
}

/* a button of the display was pressed: make its symbol turn (guess) */
void sub_1405B0(int player, int button, int text)
{
    int i;

    for (i = 0; i < 18; i++) {
        if (dword_4E73A8[i] == button) {
            SpinSlot *slot = &dword_746ED0[player][i];
            if (slot->a == 0.0f || slot->d == text) {
                float step;
                slot->b = 5.0f;
                step = (1.0f / dword_4E8CEC) * slot->b;
                slot->a = slot->a > step ? slot->a : step;
                slot->d = text;
            }
            return;
        }
    }
}

/* what those hints do over time: b is the speed, c the line they are drawn on */
void sub_140630(void)
{
    float dt = 1.0f / (float)dword_4E8CEC;
    float step = dt * dword_4E794C;
    int   i;

    if (dword_7B0C7C->controller < 0)
        return;
    for (i = 0; i < 18; i++) {
        SpinSlot *slot = &dword_746ED0[dword_7B0C7C->controller][i];
        if (slot->a > 0.0f) {
            float level = step * slot->b + slot->a;
            slot->a = MAX(0.0f, MIN(level, 1.0f));
            slot->b = -4.0f;
        } else {
            slot->c = -1.0f;
            slot->b = 0.0f;
        }
    }
}

/* the hints that sub_1405B0 has turned on: the button and what it does, one line each, from the top or (7DE458 bit 0x40) from the bottom */
void sub_1409C0(void)
{
    float y = PART_TOP() + 6.0f;
    float x = PART_LEFT() + 10.0f;
    int   font = textSetFont(dword_4E7278);
    int   i;
    char  text[256];

    if (dword_7B0C7C->controller < 0)
        return;
    if (g_gameFlags & 0x40) {
        y = (float)(dword_7E71C8->y1 - dword_7A614C) - 6.0f - flt_7E7264;
        if (dword_7DE30C == 5 && dword_7DE470 != 6) {
            textSetFont(font);
            return;
        }
    }
    for (i = 0; i < 18; i++) {
        SpinSlot *slot = &dword_746ED0[dword_7B0C7C->controller][i];
        if (slot->a > 0.0f) {
            float        step = TICK * signOf(y - slot->c) * 50.0f;
            unsigned int a, colour, shadow;
            if (slot->c < 0.0f || absf(y - slot->c) <= absf(step))
                slot->c = y;
            else
                slot->c = step + slot->c;
            a = (unsigned int)(slot->a * 127.0f) & 0xFF;
            colour = a | 0x64646400;
            shadow = a | 0x1E1E1E00;
            if (dword_4E73A8[i] >= 0)
                sub_42D10(dword_4E73A8[i], text);
            else
                switch (-1 - dword_4E73A8[i]) {
                case 0:
                case 1:
                    strcpy(text, "\v9");
                    break;
                case 2:
                case 3:
                    strcpy(text, "\v9");
                    break;
                }
            y = slot->c;
            sub_41E30(x, y, text, colour, shadow);
            x = x + textWidth(text) + 10.0f;
            strcpy(text, sub_3D7B0(slot->d));
            sub_41E30(x, y, text, colour, shadow);
            textWidth(text);
            y += textHeight(text);
            x = PART_LEFT() + 10.0f;
            if (g_gameFlags & 0x40)
                y = y - (flt_7E7264 + 2.0f);
            else
                y = y + (flt_7E7264 + 2.0f);
        }
    }
    textSetFont(font);
}

/* mark on something the player aims at: kind 0 a picture and its mirror image, else a square that turns */
static void sub_140CF0(AimPoint *p, float time, float turn)
{
    float alpha;

    if (dword_7B0C7C->controller < 0)
        return;
    {
        float level = F32(&g_huds[dword_7B0C7C->controller], 4) * time;
        alpha = level < 1.0f ? level : 1.0f;
    }
    if (p->kind == 0) {
        unsigned int colour = ((unsigned int)(alpha * 80.0f) & 0xFF) | 0x143C1400;
        float x0 = p->screen.x - (p->width * dword_4E68F4);
        float x1 = p->screen.x + (p->width * dword_4E68F4);
        float y0 = p->screen.y - (p->height * dword_4E68F8);
        float y1 = p->screen.y + (p->height * dword_4E68F8);
        int   texture, u, v;
        sub_19D70(1);
        texture = texGetId(288);
        u = g_texTable->info[texture].width * 16;
        v = g_texTable->info[texture].height * 16;
        sub_1ED50(texture);
        sub_1F090((int)x0, (int)y0, (int)p->screen.x, (int)y1, 0, 0, u, v, colour);
        sub_1F090((int)p->screen.x, (int)y0, (int)x1, (int)y1, u, 0, 0, v, colour);
    } else {
        float        size = 2.0f;
        float        shown = alpha * 0.6f;
        float        angle = 3.1415927f;
        float        z = p->screen.z;
        unsigned int colour = 0;
        float        s, c;
        Vec3         a, b, d, e;
        int          texture;
        sub_19D70(2);
        if (p->kind == 3) {
            float t = MIN(turn, 1.0f);
            float part = MIN(t, 0.5f) * 2.0f;
            size = (1.0f - part) * 2.0f + 1.8f;
            shown = part * 0.7f;
            if ((t > 0.68f && t < 0.74f) || (t > 0.8f && t < 0.86f) || (t > 0.92f && t < 0.98f))
                shown = 0.0f;
            angle = t * 6.2831855f + 3.1415927f;
        }
        if (p->screen.z < 0.4f) {
            if (!(p->screen.z >= 0.1f))
                return;
            shown = ((p->screen.z - 0.1f) * 3.3333333f) * shown;
        }
        {
            unsigned int shade = (unsigned int)(shown * 127.0f);
            if (p->kind == 1)
                colour = shade << 24 | 0x286428;
            else if (p->kind == 2)
                colour = shade << 24 | 0xA2864;
            else if (p->kind == 3)
                colour = shade << 24 | 0x64;
        }
        c = dword_7A38A0[(SINE_INDEX(angle) + 0x200) & 0x7FF] * p->width * size;
        s = dword_7A38A0[SINE_INDEX(angle) & 0x7FF] * p->height * size;
        a.x = p->screen.x + dword_4E68F4 * c;
        a.y = p->screen.y + dword_4E68F8 * s;
        a.z = z;
        b.x = p->screen.x + dword_4E68F4 * s;
        b.y = p->screen.y - dword_4E68F8 * c;
        b.z = z;
        d.x = p->screen.x - dword_4E68F4 * s;
        d.y = p->screen.y + dword_4E68F8 * c;
        d.z = z;
        e.x = p->screen.x - dword_4E68F4 * c;
        e.y = p->screen.y - dword_4E68F8 * s;
        e.z = z;
        texture = texGetId(287);
        sub_1ED50(texture);
        sub_167B0(g_texTable->info[texture].width, g_texTable->info[texture].height, colour, &a, &b, &d, &e);
    }
}

/* the mark of what he aims at with a guided weapon (guess): steady while he moves it, else it breathes */
void sub_141120(void)
{
    if (dword_7B0C7C->controller >= 0) {
        Hud  *hud = &g_huds[dword_7B0C7C->controller];
        float level = 255.0f;
        int   size = dword_7B0C7C->unkF78 ? 10 : 12;
        int   texture = texGetId(286);
        int   x = dword_7E71C8->x0 + dword_7E71C8->halfWidth;
        int   y = dword_7E71C8->y0 + dword_7E71C8->halfHeight;
        int   atX = x, atY = y;

        sub_19D70(1);
        sub_1ED50(texture);
        if (dword_7B0C7C->unkF5C) {
            atX = x - (int)((int)(dword_7E71C8->halfWidth * -0.8f) * dword_7B0C7C->unkF6C);
            atY = y - (int)((int)(dword_7E71C8->halfHeight * -0.8f) * dword_7B0C7C->unkF70);
        }
        if (!dword_7B0C7C->unkF5C)
            level = ((SINE((float)(dword_7DE318 % 30) * 0.033333335f) + 1.0f) * 0.5f) * 70.0f + 80.0f;
        if (dword_7B0C7C->unkF78)
            level = ((float)(dword_7DE318 % 15) * 0.06666667f) * 155.0f + 100.0f;
        sub_1F090((int)((float)atX - (float)size * dword_4E68F4), (int)((float)atY - (float)size * dword_4E68F8),
                  (int)((float)atX + (float)size * dword_4E68F4), (int)((float)atY + (float)size * dword_4E68F8),
                  0, 0, TEXTURE(texture).width * 16, TEXTURE(texture).height * 16, ((int)(hud->shown * level) & 0xFF) | 0x3C231900);
    }
}

/* the big display (Hud.raised: 1 coming in, 2 there, 3 going out) and the things on it that move */
void sub_141340(void)
{
    Hud  *hud;
    float rate, step;

    if (dword_7B0C7C->controller < 0)
        return;
    hud = &g_huds[dword_7B0C7C->controller];
    if (!hud->raised)
        return;
    step = TICK;
    rate = 1.0f;
    if (dword_7DE30C == 8)
        hud->raised = 3;
    if (hud->raised == 1) {
        hud->unk1758 = step * 4.0f + hud->unk1758;
        hud->unk1758 = hud->unk1758 < 1.0f ? hud->unk1758 : 1.0f;
        hud->unk1754 += step;
        if (hud->unk1754 > 1.0f)
            hud->raised = 2;
    } else {
        if (hud->raised == 3)
            rate = 4.0f;
        hud->unk1758 -= rate * step;
        if (hud->unk1758 < 0.0f) {
            hud->unk1758 = 0.0f;
            hud->raised = 0;
        }
    }
    if (hud->unk1764 < 0.0f) {
        hud->unk1764 = step * 2.0f + hud->unk1764;
        hud->unk1764 = hud->unk1764 > 0.0f ? 0.0f : hud->unk1764;
    } else if (hud->unk1764 > 0.0f) {
        hud->unk1764 -= step * 2.0f;
        hud->unk1764 = hud->unk1764 < 0.0f ? 0.0f : hud->unk1764;
    }
    if (absf(hud->unk1760 - hud->unk175C) < 0.25f)
        hud->unk175C = hud->unk1760;
    else if (hud->unk1760 > hud->unk175C) {
        float part = (hud->unk1760 - hud->unk175C) * (1.0f / (float)dword_4E8CEC) * 10.0f;
        part = MIN(part, 0.75f);
        hud->unk175C = dword_4E7948 * part + hud->unk175C;
        if (hud->unk175C > hud->unk1760)
            hud->unk175C = hud->unk1760;
    } else {
        float part = (hud->unk175C - hud->unk1760) * (1.0f / (float)dword_4E8CEC) * 10.0f;
        part = MIN(part, 0.75f);
        hud->unk175C -= dword_4E7948 * part;
        if (hud->unk175C < hud->unk1760)
            hud->unk175C = hud->unk1760;
    }
}

/* picture of an item in the row of weapons, -1: not shown */
static __inline int itemPicture(Chr *chr, int item)
{
    int texture;
    if (!item || !chr->unk54C[item])
        return -1;
    texture = dword_4F9BB0[item].texture;
    if ((dword_4FA128[item].flags & 0x10) || (item == 1 && chr->unk54C[56]))
        return -1;
    if (texture == -1)
        texture = 281;
    return texture;
}

/* percent of the height in pixels; twice as much where the parts of the screen are half as high */
static float sub_141590(float percent)
{
    if ((sub_1CDAE0() == 2 || (sub_1CDAE0() == 3 && dword_7B0C7C && dword_7B0C7C->controller == 0))
        && !(byte_7DE455 == 10 && g_numPlayers > 1 && !(g_players && g_players[1].view && (g_players[1].view->flags & 1))))
        return ((float)(dword_7E71C8->y1 - dword_7E71C8->y0 - dword_7A614C - dword_7A6144) * percent * 0.01f) * 2.0f;
    return (float)(dword_7E71C8->y1 - dword_7E71C8->y0 - dword_7A614C - dword_7A6144) * percent * 0.01f;
}

/* before: whether another item of the group comes before this one (guess). Nobody reads it; the original stores that item all the same (0x1424C5), which our
   compiler does only when it is handed on */
static void sub_141650(int current, int empty, int picture, int glowPicture, float x, float y, float width, float height, float scaleX, float scaleY,
                       float alpha, float glow, float ring, float inTop, float inBottom, float outTop, float outBottom, int before, int arrow)
{
    if (dword_7B0C7C->controller >= 0) {
        Hud  *hud = &g_huds[dword_7B0C7C->controller];
        float w = (float)PART_WIDTH() * width * 0.005f;
        float h = sub_141590(height * 0.5f);
        float cx = PART_X(x) + w;
        float cy = PART_Y(y) + h;
        float x0 = cx - w * scaleX;
        float y0 = cy - h * scaleY;
        float y1 = h * scaleY + cy;
        float x1 = w * scaleX + cx;
        float a = PART_Y(inTop);
        float b = PART_Y(inBottom);
        float c = PART_Y(outTop);
        float d = PART_Y(outBottom);
        int   texture = texGetId(picture);
        int   u = TEXTURE(texture).width * 16;
        int   v = TEXTURE(texture).height * 16;
        unsigned int back = ((unsigned int)(alpha * 40.0f) & 0xFF) | 0x14141400;
        unsigned int faint = (unsigned int)(alpha * 80.0f) & 0xFF;
        unsigned int colour = faint | 0x554B4100;
        unsigned int light = 0;
        struct { int left, top, right, bottom; } old;

        if (current) {
            unsigned int r, g, b;
            back = ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x14141400;
            if (empty) {
                r = (unsigned int)(glow * 110.0f + 110.0f);
                g = (unsigned int)(glow * 20.0f + 50.0f);
                b = (unsigned int)(glow * 5.0f + 20.0f);
            } else {
                r = (unsigned int)(glow * 110.0f + 110.0f);
                g = (unsigned int)(glow * 50.0f + 100.0f);
                b = (unsigned int)(glow * 15.0f + 90.0f);
            }
            light = colour = (((r << 8 | (g & 0xFF)) << 8) | (b & 0xFF)) << 8;
            colour |= (unsigned int)(alpha * 127.0f);
        } else if (empty)
            colour = faint | 0x551E1400;
        sub_1ED50(texture);
        sub_561C0(x0, y0, x1, y1, 0, 0, u, v, back, a, b, c, d);
        if (glowPicture != -1) {
            sub_19D70(2);
            sub_1ED50(texGetId(glowPicture));
            sub_561C0(x0, y0, x1, y1, 0, 0, u, v, colour, a, b, c, d);
            if (ring > 0.0f) {
                float gw = (ring * 0.6f + 1.0f) * w * scaleX;
                float gh = (ring * 0.3f + 1.0f) * h * scaleY;
                sub_1B7B0(cx - gw, cy - gh, gw + cx, gh + cy, 0, 0, u, v, (int)((1.0f - ring) * 30.0f) | light);
            }
            sub_19D70(1);
        }
        sub_19FC0(&old.left, &old.top, &old.right, &old.bottom);
        sub_1A010(dword_7E71C8->x0 + dword_7A6140, dword_7E71C8->y0 + dword_7A6144, dword_7E71C8->x1 - dword_7A6148, dword_7E71C8->y1 - dword_7A614C);
        if (arrow && (hud->unk1764 == 0.0f || !current)) {
            float s = (float)PART_WIDTH() * 1.3f * 0.01f;
            sub_81B70(cx - s, y0 - h * (-0.15f + 0.7f), s + cx, y0 - h * -0.15f, colour);
        }
        sub_1A010(old.left, old.top, old.right, old.bottom);
    }
}

/* number of groups with an item that is shown */
static int sub_141BF0(void)
{
    Player *player = dword_7B0C7C;
    int seen[70];
    int count = 0;
    int i;
    memset(seen, 0, sizeof(seen));
    for (i = 0; i < 70; i++) {
        int item = dword_4FC888[i];
        int group = dword_4FA128[item].group;
        if (!seen[group] && itemPicture(player->prop->chr, item) != -1) {
            seen[group] = 1;
            count++;
        }
    }
    return count;
}

/* the same as sub_12C7B0 */
static __inline float hudTextLevel(void)
{
    Hud *hud = &g_huds[dword_7B0C7C->controller];
    return hud->raised ? 1.0f - MIN(hud->unk1758 * 2.0f, 1.0f) : 1.0f;
}

/* the row of weapons while the player chooses */
/* NONMATCHING: 26 of 604 instructions, every place on the stack as in the original: at 0x14224E, 0x142281 and 0x142338 the original adds with the value first, and the registers follow from it.
   Guesses, taken from the frame: that the second loop has a flag of its own (found), and that the first loop reads the character from the player at each use, as the two others do.
   x is one variable for both loops: the original has it in one word of its frame in both (0x1421A7, 0x1424B9),
   which does not prove it: x as one variable is a guess.
   100 runs on made-up valid records, 602 of the 604 instructions executed: none different; difftest INCOMPLETE (seeds 1, 77, 5303: instruction limit) */
void sub_141E30(void)
{
    Hud  *hud;
    Chr  *chr;
    float chosen;
    int   groups;
    int   seen[70];
    int   place[70];
    int   chosenPlace[70];
    int   after;
    int   found;
    int   n;
    float at;
    float start, x, y, x0, x1, y0, y1;
    struct { int left, top, right, bottom; } old;
    int   i;
    float high = 10.5f, pitch = 14.625f;        /* in percent of the screen: height of a box, distance between two groups */
    float pictureWidth = 7.5f, boxWidth = 11.25f, wideWidth = 14.25f;      /* the last one for a picture of 128 pixels, its box is as wide as the pitch */
    float margin = 0.04f;
    float gap = 0.0f;                           /* between two groups */

    if (dword_7B0C7C->controller < 0)
        return;
    hud = &g_huds[dword_7B0C7C->controller];
    chr = dword_7B0C7C->prop->chr;
    chosen = 0.0f;
    groups = sub_141BF0();
    after = 0;
    n = 0;
    memset(seen, 0, sizeof(seen));
    at = 0.0f;
    for (i = 0; i < 70; i++) {
        int item = dword_4FC888[i];
        int group = dword_4FA128[item].group;
        if (itemPicture(dword_7B0C7C->prop->chr, item) != -1) {
            if (!seen[group]) {
                chosenPlace[group] = after;
                place[group] = n;
                if (dword_4FA128[chr->unk094].group == group) {
                    chosen = at + 6.9375f;
                    at += 3.375f;
                    after = 1;
                }
                n++;
                at += high;
                if (n < groups)
                    at += gap;
            }
            seen[group]++;
        }
    }
    start = 50.0f - ((float)(groups - 1) * gap + (float)groups * pitch) * 0.5f;
    if (dword_749144 == 0)
        y = 4.0f;
    else if (dword_749144 == 1) {
        float to = 0.0f;
        if (chosen > 64.4f)
            to = chosen > -78.125f ? -78.125f : chosen - 46.0f;
        hud->unk1760 = to;
        y = 4.0f - hud->unk175C;
    } else
        y = 50.0f - chosen;
    sub_19650(0);
    sub_19D70(1);
    sub_19FC0(&old.left, &old.top, &old.right, &old.bottom);
    x0 = (float)(dword_7E71C8->x0 + dword_7A6140);
    y0 = PART_Y(y);
    x1 = (float)(dword_7E71C8->x1 - dword_7A6148);
    y1 = PART_Y(y) + sub_141590(high);
    found = 0;
    for (i = 0; i < 70; i++) {
        int item = dword_4FC888[i];
        int group = dword_4FA128[item].group;
        int picture = itemPicture(dword_7B0C7C->prop->chr, item);
        if ((unsigned char)dword_7B0C7C->itemOfGroup[group] == item && picture != -1) {
            float width = pictureWidth, box = boxWidth;

            x = (float)place[group] * pitch + start;
            if (TEXTURE(texGetId(picture)).width == 128) {
                width = wideWidth;
                box = pitch;
            }
            x = (box - width + (pitch - box)) * 0.5f + x;
            if (found)
                x1 = PART_X(x) + (float)PART_WIDTH() * width * 0.01f;
            else {
                x0 = PART_X(x);
                x1 = PART_X(x) + (float)PART_WIDTH() * width * 0.01f;
                found = 1;
            }
        }
    }
    x0 = MAX((float)(dword_7E71C8->x0 + dword_7A6140), x0 - (float)PART_WIDTH() * margin);
    x1 = (float)(dword_7E71C8->x1 - dword_7A6148) < x1 + (float)PART_WIDTH() * margin ? (float)(dword_7E71C8->x1 - dword_7A6148) : x1 + (float)PART_WIDTH() * margin;
    if (x1 - x0 > 4.0f && y1 - y0 > 4.0f) {
        sub_12CC70(x0, y0, x1, y1, 1.0f - hudTextLevel(), 3);
        sub_389B0(1);
        sub_1A010((int)x0 + 1, (int)y0 + 1, (int)x1 - 1, (int)y1 - 1);
    }
    for (i = 0; i < 70; i++) {
        int item = dword_4FC888[i];
        int group = dword_4FA128[item].group;
        int picture = itemPicture(dword_7B0C7C->prop->chr, item);
        if (picture != -1) {
            int   previous, next, moving;
            float py;

            x = (float)place[group] * pitch + start;
            previous = item;
            next = item;
            moving = 0;
            py = y;
            if (seen[group] > 1) {
                previous = sub_1BA9B0(chr, item, 1);
                next = sub_1BA8F0(chr, item, 1);
                if (dword_4FA128[chr->unk094].group == dword_4FA128[item].group
                    && ((hud->unk1764 < 0.0f && previous == chr->unk094) || (hud->unk1764 > 0.0f && next == chr->unk094)))
                    moving = 1;
            }
            if ((unsigned char)dword_7B0C7C->itemOfGroup[group] == item || moving) {
                float width = pictureWidth, box = boxWidth;
                float alpha = hud->unk1758;
                int   glowPicture = dword_4F9BB0[item].texture2;
                float glow = 0.0f, ring = 0.0f;
                float way = hud->unk1764 * hud->unk1764 * hud->unk1764;
                if (TEXTURE(texGetId(picture)).width == 128) {
                    width = wideWidth;
                    box = pitch;
                }
                x = (pitch - box) * 0.5f + x;
                if (chr->unk094 == item)
                    py = way * 13.875f + y;
                else if (moving) {
                    float rest = way < 0.0f ? way + 1.0f : way - 1.0f;
                    alpha = absf(way) * alpha;
                    py = rest * pitch + y;
                }
                if (chr->unk094 == item && hud->raised == 1) {
                    glow = MAX(0.0f, (0.5f - hud->unk1754) * 2.0f);
                    ring = MIN(hud->unk1754 * 4.0f, 1.0f);
                }
                sub_141650(chr->unk094 == item, sub_1C0080(chr, item), picture, glowPicture, (box - width) * 0.5f + x, py, width, high,
                           dword_4F9BB0[item].width, dword_4F9BB0[item].height, alpha, glow, ring, 1.0f, 4.0f, 96.0f, 99.0f, previous != item, next != item);
            }
        }
    }
    sub_1A010(old.left, old.top, old.right, old.bottom);
}

void sub_1427D0(Player *player)
{
    Hud *view;
    if (player->controller >= 0) {
        view = &g_huds[player->controller];
        if (!view->raised) {
            view->unk175C = 0.0f;
            view->unk1760 = 0.0f;
        }
        view->raised = 1;
        view->unk1754 = 0.0f;
    }
}

void sub_142820(void)
{
    if (dword_7B0C7C->controller >= 0)
        g_huds[dword_7B0C7C->controller].unk1764 = 0.0f;
    sub_1427D0(dword_7B0C7C);
}

void sub_142880(void)
{
    if (dword_7B0C7C->controller >= 0) {
        Hud *view = &g_huds[dword_7B0C7C->controller];
        float v = view->unk1764 + 1.0f;
        if (v > 1.0f)
            v = 1.0f;
        view->unk1764 = v;
    }
    sub_1427D0(dword_7B0C7C);
}

void sub_142900(void)
{
    if (dword_7B0C7C->controller >= 0) {
        Hud *view = &g_huds[dword_7B0C7C->controller];
        float v = view->unk1764 - 1.0f;
        if (v < -1.0f)
            v = -1.0f;
        view->unk1764 = v;
    }
    sub_1427D0(dword_7B0C7C);
}

void sub_142990(void)
{
    if (dword_7B0C7C->controller >= 0)
        g_huds[dword_7B0C7C->controller].raised = 3;
}

/* the arrow to the goal: follows the way there over the next nodes, with the doors open */
void sub_1429B0(Hud *hud)
{
    Chr  *chr = dword_7B0C7C->prop->chr;
    int  *node = &chr->node;
    int   before = *node;
    int   count = 0;
    int   i, next;
    float heading, sum, bearing, angle;
    Vec3  pos, to;
    Door *open[20];

    if ((g_gameFlags & 0x40) && (dword_7DE470 == 6 || dword_7DE470 == 7 || dword_7DE470 == 8)) {
        sub_22DFA0(&pos, &heading, 0);
        *node = sub_9BCF0(&pos, 0.0f);
    } else {
        pos.x = dword_7B0C7C->unk0A8;
        pos.y = dword_7B0C7C->unk0AC;
        pos.z = dword_7B0C7C->unk0B0;
        heading = dword_7B0C7C->yaw;
    }
    if (byte_7DE455 == 3)
        dword_74519C = sub_233250(*node);
    else if (g_gameFlags & 0x40)
        dword_74519C = sub_22DE00();
    else if (byte_7DE455 == 10) {
        switch (dword_79094C) {
        case 26:
            dword_74519C = sub_221C40();
            break;
        case 17:
            dword_74519C = sub_9CC40(1024);
            break;
        }
    }
    if (dword_74519C == -1)
        return;
    for (i = 0; i < dword_732A08; i++) {
        Door *door = &dword_732A04[i];
        if (door->flags & 2) {
            open[count++] = door;
            pathDisableLink(door->link);
        }
    }
    to.x = pos.x;
    to.z = pos.z;
    sum = 1.0f;
    chr->unk684 = dword_74519C;
    chr->unk9A8 = 0;
    chr->unk9AC = 0;
    for (i = 0; i < 5; i++) {
        next = sub_1596F0(dword_7B0C7C->prop, node, 0);
        if (next < 0) {
            to.x += g_pathNodes[dword_74519C].pos.x;
            to.z += g_pathNodes[dword_74519C].pos.z;
            sum = 2.0f;
            break;
        }
        {
            Vec3 at;
            at.x = g_pathNodes[next].pos.x * dword_4E73F0[i];
            at.z = g_pathNodes[next].pos.z * dword_4E73F0[i];
            sum += dword_4E73F0[i];
            to.x += at.x;
            to.z += at.z;
        }
        if (next == dword_74519C)
            break;
        *node = next;
        chr->unk9A8 = 0;
        chr->unk9AC = 0;
    }
    for (i = 0; i < count; i++)
        pathEnableLink(open[i]->link);
    *node = before;
    to.x = pos.x - 1.0f / sum * to.x;
    to.z = pos.z - 1.0f / sum * to.z;
    bearing = (float)atan2(to.z, to.x) * 57.295776f + heading + 90.0f;
    F32(hud, 0x1734) = WRAP_ANGLE(bearing);
    angle = F32(hud, 0x1734) - F32(hud, 0x1738);
    F32(hud, 0x1738) += WRAP_ANGLE(angle) * 0.25f;
}

/* the colour with its alpha times a part, 127 at most */
#define FADED(colour, part) (((colour) & 0xFFFFFF00) | MIN(127, (int)(unsigned int)(((colour) & 0xFF) * (part))))

/* like vecLength, but added in the order x, y, z: the original of 0x142D10 does so */
static __inline float distanceOf(float x, float y, float z)
{
    return ROOT((SQUARE(x) + SQUARE(y)) + SQUARE(z));
}

/* a frame round a target with its distance, direction and numbers that mean nothing; while it is new its lines come in from the sides of the screen.
   Without a prop it goes round a place. Returns whether it is drawn */
/* the numbers are kept only on the stack, as in the original: between two changes they are what was left there */
int sub_142D10(Vec3 *pos, Prop *prop, int texture, unsigned int colour, float unused, float age, int fresh)
{
    int   u = TEXTURE(texture).width * 16;
    int   v = TEXTURE(texture).height * 16;
    int   x0, y0, x1, y1, middleX, middleY;
    int   hidden;
    float distance, area, screen, width, height;
    unsigned int tint, plain;
    Vec4 at;

    sub_1ED50(texture);
    tint = FADED(colour, 1.5f - age);
    if (!prop) {
        float x, y, size;

        matTransformPoint4(dword_7B0CC0->mtx20C, pos, &at);
        if (at.x >= 0.0f - at.w && at.w >= at.x && at.y >= 0.0f - at.w && at.w >= at.y && at.z >= 0.0f - at.w && at.w >= at.z) {
            x = (float)dword_7E71C8->halfWidth * (1.0f / at.w) * at.x + (float)dword_7E71C8->cx;
            y = (float)dword_7E71C8->cy - (float)dword_7E71C8->halfHeight * (1.0f / at.w) * at.y;
            size = (1.0f / at.w) * 320.0f;
            x0 = (int)(x - size);
            x1 = (int)(size + x);
            y0 = (int)(y - size);
            y1 = (int)(size + y);
            hidden = 0;
            distance = distanceOf(pos->x - dword_7B0CC0->unk27C.x, pos->y - dword_7B0CC0->unk27C.y, pos->z - dword_7B0CC0->unk27C.z);
        } else {
            hidden = 1;
        }
    } else if (sub_A4D70(prop, &x0, &y0, &x1, &y1, 0, 0)) {
        Vec3 middle;
        middle.x = prop->centre.x + prop->pos.x;
        middle.y = prop->centre.y + prop->pos.y;
        middle.z = prop->centre.z + prop->pos.z;
        distance = distanceOf(middle.x - dword_7B0CC0->unk27C.x, middle.y - dword_7B0CC0->unk27C.y, middle.z - dword_7B0CC0->unk27C.z);
        hidden = 0;
    } else {
        hidden = 1;
    }
    if (!hidden) {
    middleX = (x0 + x1) / 2;
    middleY = (y0 + y1) / 2;
    area = (float)((x1 - x0) * (y1 - y0));
    screen = (float)(dword_4E8CF0 * dword_4E8CF4);
    if (area >= screen)
        return 1;
    if (area > screen * 0.5f) {
        float part = MIN(MAX(1.0f - (area / screen - 0.5f) * 2.0f, 0.0f), 1.0f);

        tint = FADED(tint, part);
    }
    x0 -= 30;
    x1 += 30;
    y0 -= 30;
    y1 += 30;
    width = (float)(x1 - x0);
    if (width < 64.0f) {
        float more = (64.0f - width) * 0.5f;
        x1 = (int)((float)x1 + more);
        x0 = (int)((float)x0 - more);
    }
    height = (float)(y1 - y0);
    if (height < 64.0f) {
        float more = (64.0f - height) * 0.5f;
        y1 = (int)((float)y1 + more);
        y0 = (int)((float)y0 - more);
    }
    plain = tint;
    if (fresh) {
        float part = 1.0f - (age - 0.5f) * 2.0f;

        plain = FADED(tint, part);
    }
    sub_1F090(x0, y0, x0 + 32, y0 + 32, 0, v, u, 0, plain);
    sub_1F090(x1 - 32, y0, x1, y0 + 32, u, v, 0, 0, plain);
    sub_1F090(x0, y1 - 32, x0 + 32, y1, 0, 0, u, v, plain);
    sub_1F090(x1 - 32, y1 - 32, x1, y1, u, 0, 0, v, plain);
    if (!prop || !(prop->flags & 0x800000)) {
        int   line = texGetId(296);
        int   lineU, lineV, font, heading, y, i;
        unsigned int swapped;
        float gap, scale;
        unsigned int numbers[3];

        sub_1ED50(line);
        lineU = TEXTURE(line).width * 16;
        lineV = TEXTURE(line).height * 16;
        swapped = SWAP_COLOUR(tint);
        gap = 0.0f;
        if (fresh)
            gap = age > 0.75f ? (float)((x1 - x0) / 2 - 32) : (float)((x1 - x0) / 2 - 32) * ((age - 0.5f) * 4.0f);
        sub_1F090((int)((float)(x0 + 32) + gap), y0, (int)((float)(x1 - 32) - gap), y0 + 32, 0, lineV, lineU, 0, tint);
        sub_1F090((int)((float)(x0 + 32) + gap), y1 - 32, (int)((float)(x1 - 32) - gap), y1, 0, lineV, lineU, 0, tint);
        if (fresh)
            gap = age > 0.75f ? (float)((y1 - y0) / 2 - 32) : (float)((y1 - y0) / 2 - 32) * ((age - 0.5f) * 4.0f);
        sub_1C140(0.0f, (float)x0, (float)(y0 + 32) + gap, (float)(x0 + 32), (float)(y0 + 32) + gap, (float)x0, (float)(y1 - 32) - gap,
                  (float)(x0 + 32), (float)(y1 - 32) - gap, 0, 0, 0, lineV, lineU, 0, lineU, lineV, swapped, swapped, swapped, swapped);
        sub_1C140(0.0f, (float)x1, (float)(y0 + 32) + gap, (float)(x1 - 32), (float)(y0 + 32) + gap, (float)x1, (float)(y1 - 32) - gap,
                  (float)(x1 - 32), (float)(y1 - 32) - gap, 0, 0, 0, lineV, lineU, 0, lineU, lineV, swapped, swapped, swapped, swapped);
        x0 += 16;
        x1 -= 16;
        y0 += 16;
        y1 -= 16;
        if (fresh) {
            float part = (age - 0.5f) * 2.0f;
            float left = (float)-x0 * (part * 2.0f);
            float up = (float)-y0 * (part * 2.0f);
            float right = (float)(dword_4E8CF0 - x1) * (part * 2.0f - 1.0f);
            float down = (float)(dword_4E8CF4 - y1) * (part * 2.0f - 1.0f);
            int   edge[4][2];           /* left, top, right, bottom: where a line begins and ends */

            edge[0][0] = (int)MAX(MIN((float)x0, (float)x0 + left), 0.0f);
            edge[0][1] = (int)MAX(MIN((float)x0, (float)x0 * 2.0f + left), 0.0f);
            edge[1][0] = (int)MAX(MIN((float)y0, (float)y0 + up), 0.0f);
            edge[1][1] = (int)MAX(MIN((float)y0, (float)y0 * 2.0f + up), 0.0f);
            edge[2][0] = (int)MIN((float)dword_4E8CF0, MAX((float)x1 + right, (float)x1));
            edge[2][1] = (int)MIN((float)dword_4E8CF0, MAX((float)(dword_4E8CF0 - x1) + (float)x1 + right, (float)x1));
            edge[3][0] = (int)MIN((float)dword_4E8CF4, MAX((float)y1 + down, (float)y1));
            edge[3][1] = (int)MIN((float)dword_4E8CF4, MAX((float)(dword_4E8CF4 - y1) + (float)y1 + down, (float)y1));
            sub_1F090(edge[0][0], (int)((float)middleY - 16.0f), edge[0][1], (int)((float)middleY + 16.0f), 0, 0, lineU, lineV, tint);
            sub_1F090(edge[2][0], (int)((float)middleY - 16.0f), edge[2][1], (int)((float)middleY + 16.0f), 0, 0, lineU, lineV, tint);
            sub_1C140(0.0f, (float)middleX - 16.0f, (float)edge[1][0], (float)middleX + 16.0f, (float)edge[1][0], (float)middleX - 16.0f, (float)edge[1][1],
                      (float)middleX + 16.0f, (float)edge[1][1], 0, 0, 0, lineV, lineU, 0, lineU, lineV, swapped, swapped, swapped, swapped);
            sub_1C140(0.0f, (float)middleX - 16.0f, (float)edge[3][0], (float)middleX + 16.0f, (float)edge[3][0], (float)middleX - 16.0f, (float)edge[3][1],
                      (float)middleX + 16.0f, (float)edge[3][1], 0, 0, 0, lineV, lineU, 0, lineU, lineV, swapped, swapped, swapped, swapped);
        }
        font = sub_3FA70(1);
        textSetFont(9);
        scale = (float)(x1 - x0) / 350.0f;
        textSetScale(scale, scale, scale);
        sub_41DC0((float)(x0 + 4), (float)(y0 + 4), strFormat("%3.3fm", distance), plain);
        heading = (int)(unsigned int)((float)atan2(dword_7B0CC0->unk27C.z - pos->z, dword_7B0CC0->unk27C.x - pos->x) * 57.295776f);
        if (heading < 0)
            heading += 360;
        sub_41DC0((float)(x1 - 4) - textWidth(strFormat("%03d", heading)), (float)(y0 + 4), strFormat("%03d", heading), plain);
        if (dword_7DE318 % 5 < dword_4E7944)
            for (i = 0; i < 3; i++)
                numbers[i] = syncRand();
        sub_41DC0((float)(x0 + 4), (float)(y1 - 4) - textHeight("0"), strFormat("%08X", syncRand()), plain);
        y = (int)(unsigned int)((float)(y1 - 4) - textHeight("0"));
        sub_41DC0((float)(x1 - 4) - textWidth(strFormat("%08X", numbers[0])), (float)y, strFormat("%08X", numbers[0]), plain);
        textSetScale(scale * 0.8f, scale * 0.8f, scale * 0.8f);
        y = (int)(unsigned int)((float)y - textHeight("0"));
        sub_41DC0((float)(x1 - 4) - textWidth(strFormat("%08X", numbers[1])), (float)y, strFormat("%08X", numbers[1]), plain);
        textSetScale(scale * 0.6666667f, scale * 0.6666667f, scale * 0.6666667f);
        y = (int)(unsigned int)((float)y - textHeight("0"));
        sub_41DC0((float)(x1 - 4) - textWidth(strFormat("%08X", numbers[2])), (float)y, strFormat("%08X", numbers[2]), plain);
        textSetScale(1.0f, 1.0f, 1.0f);
        sub_3FA70(font);
    }
    }
    return !hidden;
}

/* seconds of a frame, not slowed down (guess) */
static __inline float realSeconds(void)
{
    return (1.0f / (float)dword_4E8CEC) * (float)dword_4E7944;
}

/* the arrow to the goal, a model in front of the view, and in a mission of the editor the marks on the targets; returns whether the arrow is seen */
int sub_143D20(Hud *hud)
{
    int seen = 0;
    int i;

    if (!dword_7490E4) {
        Vec3 none;
        none.x = 0.0f;
        none.y = 0.0f;
        none.z = 0.0f;
        dword_7490E4 = propCreate(229, &none, &none, 0, 0);
    }
    if (dword_7490E4) {
        int   hide = 0;
        int   alpha = 64;
        Vec3  place;

        place.x = 0.0f;
        if (sub_1CDAE0() == 1) {
            place.y = -7.1f;
            place.z = -16.54f;
        } else if (sub_1CDAE0() == 2 || (sub_1CDAE0() == 3 && dword_7B0C7C->controller == 0)) {
            place.y = -2.51f;
            place.z = -8.42f;
        } else {
            place.y = -4.06f;
            place.z = -10.52f;
        }
        if (byte_7DE455 == 10) {
            float distance = SQUARE(dword_7B0C7C->unk0A8 - pathGetNode(dword_74519C)->pos.x)
                           + SQUARE(dword_7B0C7C->unk0AC - pathGetNode(dword_74519C)->pos.y)
                           + SQUARE(dword_7B0C7C->unk0B0 - pathGetNode(dword_74519C)->pos.z);

            if (dword_79094C == 17) {
                if (!sub_227400(3))
                    hide = 1;
            } else if (dword_79094C == 26) {
                if (!sub_227400(0) || (sub_227400(1) && !sub_2273C0(1) && !sub_2273E0(1)))
                    hide = 1;
            }
            if (distance < 25.0f)
                hide = 1;
            else if (distance < 100.0f) {
                alpha = MAX(1, MIN((int)(((SINE((((float)sqrt(distance) - 5.0f) * 0.2f) * 3.1415927f - 1.5707964f) + 1.0f) * 0.5f) * 64.0f), 64));
            }
            if ((byte_7DE455 == 10 && g_numPlayers > 1 && sub_64CD0() && dword_7B0C7C->controller == 1) || hide) {
                alpha = 1;
                place.y -= 999.9f;
            }
        }
        dword_7490E4->obj->buffers = 0;
        sub_A5820(dword_7490E4, 1, 0, 0, 0, 0, 0, 0, 0, alpha);
        sub_A5820(dword_7490E4, 2, 0, 0, 0, 0, 0, 0, 0, alpha);
        sub_A5820(dword_7490E4, 3, 0, 0, 0, 0, 0, 0, 0, alpha);
        sub_A5820(dword_7490E4, 4, 0, 0, 0, 0, 0, 0, 0, alpha);
        sub_A5820(dword_7490E4, 5, 0, 0, 0, 0, 0, 0, 0, alpha);
        sub_A5820(dword_7490E4, 6, 0, 0, 0, 0, 0, 0, 0, alpha);
        if (dword_7B0CC0->mtx204)
            sub_1C5D0((Mtx *)dword_7B0CC0->mtx204);
        sub_389B0(1);
        dword_7490E4->heading = 180.0f - hud->arrowShown;
        dword_7490E4->pos.x = place.x;
        dword_7490E4->pos.y = place.y;
        dword_7490E4->flags |= 0x1000;
        dword_7490E4->unk032 = 1;
        dword_7490E4->unk031 = 1;
        dword_7490E4->pos.z = place.z;
        dword_7490E4->room |= 1;
        dword_7490E4->unk014 &= ~(1 << dword_7B0CC0->num);
        sub_A1DC0(dword_7490E4);
        sub_19650(0);
        sub_19D70(1);
        sub_8F950(dword_7490E4->obj, 0, 0);
        sub_8F950(dword_7490E4->obj, 1, 0);
        sub_8F950(dword_7490E4->obj, 2, 0);
        sub_389B0(0);
        if (alpha == 0 || (unsigned int)alpha > 1)
            seen = 1;
    }
    if (byte_7DE455 == 3) {
        int texture;
        float part;
        Section *section;

        section = sub_232150();
        texture = texGetId(295);

        if (section->done != section->shown)
            for (i = 0; i < 10; i++)
                flt_747854[i] = 0.0f;
        sub_19D70(2);
        if (section->unk98) {
            part = 1.0f - (flt_747854[0] - (float)(int)flt_747854[0]) * 0.5f;
            if ((int)flt_747854[0] % 2)
                part = 1.5f - part;
            flt_747854[0] += realSeconds();
            if (!sub_142D10(&section->unk9C, 0, texture, 0x3E18642F, 20.0f, part, flt_747854[0] < 1.0f))
                flt_747854[0] = 0.0f;
        } else {
            Prop *props[10];
            Vec3  points[10];
            int   count = sub_232F40(0, points, props, 10);

            for (i = 0; i < count; i++) {
                Prop *hit;

                if (props[i] && (props[i]->flags & 0x800000))
                    flt_747854[i] = 0.0f;
                part = 1.0f - (flt_747854[i] - (float)(int)flt_747854[i]) * 0.5f;
                if ((int)flt_747854[i] % 2)
                    part = 1.5f - part;
                flt_747854[i] += realSeconds();
                if (!props[i] || !(props[i]->flags & 0x800000)) {
                    int  room;
                    Vec3 way;

                    sub_86F20(&points[i], &room, 1);
                    way.x = dword_7B0CC0->unk27C.x - points[i].x;
                    way.y = dword_7B0CC0->unk27C.y - points[i].y;
                    way.z = dword_7B0CC0->unk27C.z - points[i].z;
                    hit = sub_88C60(room, &points[i], &way, 0, 0, 0, 0, -7, 0, 0);
                    if (hit) {
                        Prop *prop = props[i];
                        if (prop) {
                            Vec3 middle, side;
                            int  k;

                            middle.x = prop->centre.x + prop->pos.x;
                            middle.y = prop->centre.y + prop->pos.y;
                            middle.z = prop->centre.z + prop->pos.z;
                            for (k = 0; k < 4; k++) {
                                side.x = middle.x;
                                side.y = middle.y;
                                side.z = middle.z;
                                if (k == 0)
                                    side.x = prop->unk1C0.x + middle.x;
                                else if (k == 1)
                                    side.x = middle.x - prop->unk1C0.x;
                                else if (k == 2)
                                    side.z = prop->unk1C0.z + middle.z;
                                else if (k == 3)
                                    side.z = middle.z - prop->unk1C0.z;
                                way.x = dword_7B0CC0->unk27C.x - side.x;
                                way.y = dword_7B0CC0->unk27C.y - side.y;
                                way.z = dword_7B0CC0->unk27C.z - side.z;
                                hit = sub_88C60(prop->roomNum, &side, &way, 0, 0, 0, 0, -7, 0, 0);
                                if (!hit)
                                    break;
                            }
                        }
                    }
                    if ((props[i] && props[i]->modelNum == 143 && dword_7B0CC0->unk27C.x < -18.2f) || hit
                        || !sub_142D10(&points[i], props[i], texture, 0x3E18642F, 20.0f, part, flt_747854[i] < 1.0f))
                        flt_747854[i] = 0.0f;
                }
            }
        }
    }
    return seen;
}

void sub_1446A0(float a, void (*b)(void), void (*c)(int seconds))
{
    Hud *view = &g_huds[dword_7B0C7C->controller];
    view->unk1740 = (int)a;
    view->unk173C = a;
    view->unk1744 = b;
    view->unk1748 = c;
}

/* a clock that runs out: the digits that change are drawn twice, the last ten seconds large */
void sub_1446E0(void)
{
    Hud *hud = &g_huds[dword_7B0C7C->controller];

    if (hud->unk173C > 0.0f) {
        float time = hud->unk173C;
        int   seconds = (int)time;
        int   old = sub_3FA70(1);
        float glow = COSINE(time * 6.0f) * 0.15f + 0.85f;
        float part, rest;
        int   x, y, i, first;
        unsigned int colour;
        char  now[8];
        char  next[8];

        if (hud->unk1740 != seconds) {
            hud->unk1740 = seconds;
            if (hud->unk1748)
                hud->unk1748(seconds);
        }
        hud->unk173C -= (1.0f / (float)dword_4E8CEC) * (float)dword_4E7944;
        if (hud->unk173C < 0.0f)
            hud->unk173C = 0.0f;
        part = time - (float)seconds;
        if (part < 0.4f && (float)seconds <= 20.0f) {
            float fade = 1.0f - (1.0f - part) * 2.5f;
            textSetScale(fade * 0.1f + 1.0f, fade * 0.1f + 1.0f, 1.0f);
        }
        sprintf(now, "%02d:%02d", seconds / 60, seconds % 60);
        textSetFont(12);
        x = (int)((float)(dword_4E8CF0 / 2) - textWidth(now) * 0.5f);
        y = 20;
        first = 0;
        rest = 1.0f - part;
        if (rest <= 0.4f)
            sprintf(next, "%02d:%02d", (seconds - 1) / 60, (seconds - 1) % 60);
        else
            sprintf(next, "%s", now);
        if ((float)seconds < 10.0f) {
            float last = (float)seconds * 0.1f;
            float fade = 1.0f - rest * 2.5f;
            float large;
            textSetScale(1.0f, 1.0f, 1.0f);
            first = 3;
            large = (float)dword_4E8CF0 * 0.5f / textWidth("00") * (1.0f - last) + last;
            textSetScale((fade * 0.1f + 1.0f) * large, (fade * 0.1f + 1.0f) * large, 1.0f);
            x = (int)((float)(dword_4E8CF0 / 2) - textWidth("00") * 0.5f);
            glow = COSINE(time * 24.0f) * 0.15f + 0.85f;
        }
        for (i = first; i < 5; i++) {
            char digit[2];
            digit[0] = now[i];
            digit[1] = 0;
            colour = ((unsigned int)(glow * 127.0f) & 0xFF) | 0x640A0A00;
            if (next[i] != now[i]) {
                int x2 = x;
                int filter;
                sub_42490(&x2, &y, digit, colour);
                filter = sub_19D70(2);
                sub_42490(&x, &y, digit, ((unsigned int)((1.0f - rest * 2.5f) * glow * 127.0f) & 0xFF) | 0x32323200);
                sub_19D70(filter);
            } else
                sub_42490(&x, &y, digit, colour);
        }
        textSetScale(1.0f, 1.0f, 1.0f);
        sub_3FA70(old);
    } else if (hud->unk1744) {
        hud->unk1744();
        hud->unk1744 = 0;
    }
}

/* 1.333 on a wide screen */
__forceinline float wideFactor(void)
{
    int   on = sub_3C420();
    float wide = on ? 1.333f : 1.0f;

    return wide;
}

/* the sight in the middle of the view */
__forceinline void duelSight(int texture, unsigned int colour)
{
    float   size = 15.0f;               /* half of the sight */
    Camera *camera = dword_7E71C8;
    int     x = camera->x0 + camera->halfWidth;
    int     y = camera->y0 + camera->halfHeight;
    int     u, v;

    sub_1ED50(texture);
    u = TEXTURE(texture).width * 16;
    v = TEXTURE(texture).height * 16;
    sub_1F090((int)((float)x - size * dword_4E68F4), (int)((float)y - size * dword_4E68F8), (int)(size * dword_4E68F4 + (float)x),
              (int)(size * dword_4E68F8 + (float)y), 0, 0, u, v, colour);
}

/* the bar at the bottom of the view, on the left or on the right side */
__forceinline void duelBar(float part, int text, int side)
{
    float   wide = wideFactor();
    Camera *camera = dword_7E71C8;
    int     bottom = camera->y1 - dword_7A614C;
    float   y1 = (float)bottom;

    if (!side) {
        int   left = camera->x0 + dword_7A6140;
        float x0 = (float)left;

        sub_130700(x0, y1 - dword_4E68F8 * 40.0f, wide * dword_4E68F4 * 120.0f + x0, y1, part, -1.0f, -1.0f, 1.0f, 0, sub_3D7B0(text), 223, 0);
    } else {
        int   right = camera->x1 - dword_7A6148;
        float x1 = (float)right;

        sub_130700(x1 - wide * dword_4E68F4 * 120.0f, y1 - dword_4E68F8 * 40.0f, x1, y1, part, -1.0f, -1.0f, 1.0f, 0, sub_3D7B0(text), 223, 1);
    }
}

/* one side of a duel: the sight and the health of its prop */
__forceinline void duelView(Prop *prop, int texture, int text, int side)
{
    duelSight(texture, 0x30000030);
    duelBar(clampFloat(prop->health / prop->maxHealth, 0.0f, 1.0f), text, side);
}

/* a mark in the middle of the view and a bar for the health of a prop, for both sides of a duel (guess) */
void sub_144B50(void)
{
    PlayerView *view = sub_22C340();
    Prop *first = propFindByName('SPRG');
    Prop *second = propFindByName('SPR2');

    if (view) {
        Camera     *camera;
        PlayerView *old;
        int   texture;

        dword_7E71C8 = &dword_7B0C7C->view->camera;
        texture = texGetId(281);
        duelView(first, texture, 1739, 0);
        camera = dword_7E71C8;
        old = dword_7B0CC0;
        dword_7E71C8 = &view->camera;
        dword_7B0CC0 = view;
        duelView(second, texture, 1740, 1);
        dword_7E71C8 = camera;
        dword_7B0CC0 = old;
    }
}

int sub_147080(int index, int player)
{
    if (index < 14)
        return g_players[player].controls.button[index];
    else {
        int buttons[14] = { 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x8000, 0x400, 0x4000, 0x800, 0xC, 0 };
        return buttons[index - 15];
    }
}

void sub_147120(HudList *list)
{
    int i;
    int *p;
    list->unkFC = 0.0f;
    list->unk100 = 0.0f;
    list->unk104 = 0.0f;
    list->unkF8 = 0;
    list->count = 0;
    p = &list->items[0].link[0];
    for (i = 8; i; i--) {
        p[3] = 0;
        p[-3] = -1;
        p[0] = -1;
        p += 7;
    }
}

void sub_147180(HudList *list, int x, int y, int width, int player)
{
    list->x = x;
    list->y = y;
    list->width = width;
    list->unkF4 = 1;
    list->unk108[0] = g_players[player].unk0C0;
    list->unk108[1] = g_players[player].unk0C4;
    list->unk108[2] = g_players[player].unk0C8;
    sub_147120(list);
}

void sub_147200(HudList *list, int id, int link, int a)
{
    HudItem *item = &list->items[list->count];
    item->id = id;
    item->a = a;
    item->b = 0;
    item = &list->items[list->count];
    item->link[0] = link;
    item->numLinks = -1;
    list->count++;
}

void sub_147250(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        dword_7A5940[i].x = 0;
        dword_7A5940[i].y = 0;
        dword_7A5940[i].width = 0;
        dword_7A5940[i].unkF0 = 0;
        dword_7A5940[i].unkF4 = 0;
        sub_147120(&dword_7A5940[i]);
    }
}

void sub_147290(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        dword_7A5D90[i] = 0;
        if (byte_7DE455 == 10 && g_numPlayers > 1)
            dword_7A5D90[i] = 0xFFFF;
    }
}

void sub_147300(int player)
{
    if (player >= 0 && dword_7A5940[player].unkF4)
        dword_7A5940[player].unkF8 = 3;
}

/* width of the list: that of its longest line */
void sub_147330(HudList *list, int player)
{
    int  i;
    int  width;
    int  most;
    char second[64], first[64], third[64], text[384];

    if (player < 0)
        return;
    most = 0;
    for (i = 0; i < list->count; i++) {
        switch (list->items[i].numLinks) {
        case 0:
            strcpy(text, sub_3D7B0(list->items[i].id));
            break;
        case 1:
            sub_12C9C0(sub_147080(list->items[i].link[0], player), 0, first);
            sub_3D7F0(text, sub_3D7B0(list->items[i].id), "s", first);
            break;
        case 2:
            sub_12C9C0(sub_147080(list->items[i].link[0], player), 0, first);
            sub_12C9C0(sub_147080(list->items[i].link[1], player), 0, second);
            sub_3D7F0(text, sub_3D7B0(list->items[i].id), "ss", first, second);
            break;
        case 3:
            sub_12C9C0(sub_147080(list->items[i].link[0], player), 0, first);
            sub_12C9C0(sub_147080(list->items[i].link[1], player), 0, second);
            sub_12C9C0(sub_147080(list->items[i].numLinks, player), 0, third);     /* so in the original: one place past link[2] */
            sub_3D7F0(text, sub_3D7B0(list->items[i].id), "sss", first, second, third);
            break;
        }
        textSetFont(list->items[i].a);
        if (list->items[i].numLinks > -1)
            width = (int)textWidth(text);
        else {
            int button = sub_147080(list->items[i].link[0], player);
            sub_42D10(button, first);
            if (button == 0x1000) {
                buttonFormat(second, "\vL", sub_3D7B0(5644), "");
                width = (int)(textWidth(second) + textWidth(sub_3D7B0(list->items[i].id)) + dword_4C0460 * 40.0f);
            } else if (button == 0x2000) {
                buttonFormat(second, "\vM", sub_3D7B0(5645), "");
                width = (int)(textWidth(second) + textWidth(sub_3D7B0(list->items[i].id)) + dword_4C0460 * 40.0f);
            } else {
                width = (int)(textWidth(sub_3D7B0(list->items[i].id)) + dword_4C0460 * 40.0f);
                sub_42D10(sub_147080(list->items[i].link[0], player), first);
                width = (int)(width + textWidth(first));
            }
        }
        if (width > most) {
            most = width;
            if ((float)most > dword_4C0460 * 260.0f)
                most = (int)(dword_4C0460 * 260.0f);
        }
    }
    list->width = (int)((float)most + 10.0f);
}

/* draws the list of button hints of a player and takes it on: state 0 it comes in, 1 it stays until he has moved or 6 seconds are over, 2 and 3 it goes */
void sub_1476F0(int player)
{
    HudList *list;
    char     first[64], second[64], third[64], line[384];
    int      y, i;
    float    alpha;
    unsigned int shadow, colour;

    if (player < 0 || !dword_7A5940[player].unkF4)
        return;
    list = &dword_7A5940[player];
    y = list->y;
    alpha = MIN(sub_12C7B0(), list->unkFC);
    sub_1A0D0(8, list->x - 10, y - 5, list->x + list->width + 10, list->unkF0 + y + 5, 0);
    sub_2D7F90(list->x - 10, y - 5, list->x + list->width + 10, list->unkF0 + y + 5, 20, alpha);
    shadow = (unsigned int)(alpha * 100.0f) & 0xFF;
    colour = shadow | 0x64646400;
    for (i = 0; i < list->count; i++) {
        switch (list->items[i].numLinks) {
        case 0:
            strcpy(line, sub_3D7B0(list->items[i].id));
            break;
        case 1:
            sub_12C9C0(sub_147080(list->items[i].link[0], player), 0, first);
            sub_3D7F0(line, sub_3D7B0(list->items[i].id), "s", first);
            break;
        case 2:
            sub_12C9C0(sub_147080(list->items[i].link[0], player), 0, first);
            sub_12C9C0(sub_147080(list->items[i].link[1], player), 0, second);
            sub_3D7F0(line, sub_3D7B0(list->items[i].id), "ss", first, second);
            break;
        case 3:
            sub_12C9C0(sub_147080(list->items[i].link[0], player), 0, first);
            sub_12C9C0(sub_147080(list->items[i].link[1], player), 0, second);
            sub_12C9C0(sub_147080(list->items[i].numLinks, player), 0, third);     /* so in the original: one place past link[2] */
            sub_3D7F0(line, sub_3D7B0(list->items[i].id), "sss", first, second, third);
            break;
        }
        textSetFont(list->items[i].a);
        if (list->items[i].numLinks > -1) {
            char *text = textWrap(line, (float)list->width);
            if (list->items[i].b) {
                sub_41E30((float)list->x, (float)y, text, colour, shadow);
                y = (int)(textHeight(text) + (float)y + 8.0f);
            } else {
                sub_41DC0((float)list->x, (float)y, text, colour);
                y = (int)(textHeight(text) + (float)y + 5.0f);
            }
        } else {
            int   button = sub_147080(list->items[i].link[0], player);
            float width;
            char *text;
            sub_42D10(button, first);
            if (button == 0x1000) {
                width = textWidth(sub_3D7B0(5644));
                buttonFormat(second, "\vL", sub_3D7B0(5644), "");
                sub_41DC0((float)list->x, (float)y, second, colour);
                strcat(line, sub_3D7B0(list->items[i].id));
                text = textWrap(sub_3D7B0(list->items[i].id), (float)list->width - (dword_4C0460 * 40.0f + width));
                sub_41DC0(dword_4C0460 * 40.0f + (float)list->x + width, (float)y, text, colour);
            } else if (button == 0x2000) {
                width = textWidth(sub_3D7B0(5645));
                buttonFormat(second, "\vM", sub_3D7B0(5645), "");
                sub_41DC0((float)list->x, (float)y, second, colour);
                strcat(line, sub_3D7B0(list->items[i].id));
                text = textWrap(sub_3D7B0(list->items[i].id), (float)list->width - (dword_4C0460 * 40.0f + width));
                sub_41DC0(dword_4C0460 * 40.0f + (float)list->x + width, (float)y, text, colour);
            } else {
                sub_41DC0((float)list->x, (float)y, first, colour);
                text = textWrap(sub_3D7B0(list->items[i].id), (float)list->width - dword_4C0460 * 40.0f);
                sub_41DC0(dword_4C0460 * 40.0f + (float)list->x, (float)y, text, colour);
            }
            y = (int)(textHeight(text) + (float)y + 5.0f);
        }
    }
    list->unkF0 = y - list->y;
    if (list->unkF8 == 0) {
        if (list->unk100 < 0.1f)
            list->unk100 += (1.0f / (float)dword_4E8CEC) * dword_4E7948;
        else {
            list->unkFC += dword_4E7948 * 0.075f;
            if (list->unkFC > 1.0f) {
                list->unkF8 = 1;
                list->unkFC = 1.0f;
                list->unk100 = 0.0f;
            }
        }
    } else if (list->unkF8 == 1) {
        float limit = 6.0f;
        list->unk100 += (1.0f / (float)dword_4E8CEC) * dword_4E7948;
        if (g_gameFlags & 0x40)
            limit = 3.0f;
        else {
            float x = g_players[player].unk0C0 - list->unk108[0];
            float y = g_players[player].unk0C4 - list->unk108[1];
            float z = g_players[player].unk0C8 - list->unk108[2];
            list->unk104 = (z * z + y * y + x * x) + F32(&g_players[player], 0x16C) * 2.0f + list->unk104;
        }
        if (list->unk100 > limit) {
            list->unk100 = 0.0f;
            list->unkF8 = 2;
        }
    } else if (list->unkF8 == 2) {
        float limit = 8.0f;
        list->unk100 += (1.0f / (float)dword_4E8CEC) * dword_4E7948;
        if (g_gameFlags & 0x40)
            limit = 1.0f;
        if (list->unk100 > limit)
            list->unkF8 = 3;
        else {
            float x = g_players[player].unk0C0 - list->unk108[0];
            float y = g_players[player].unk0C4 - list->unk108[1];
            float z = g_players[player].unk0C8 - list->unk108[2];
            list->unk104 = (z * z + y * y + x * x) + F32(&g_players[player], 0x16C) * 2.0f + list->unk104;
            if (list->unk104 > 16.0f)
                list->unkF8 = 3;
        }
    } else {
        list->unkFC -= dword_4E7948 * 0.02f;
        if (list->unkFC <= 0.0f)
            list->unkF4 = 0;
    }
}

void sub_148060(void)
{
    if ((S32(dword_7B0C7C->settings, 0x74) || dword_7B0C7C->unkF5C) && dword_7B0C7C->controller >= 0) {
        Hud      *hud = &g_huds[dword_7B0C7C->controller];
        SightDef *def = &unk_4E6900[hud->weapon];
        float x = SIGHT_X();
        float y = SIGHT_Y();
        if (hud && def->texture != -1) {
            int   texture = texGetId(def->texture);
            float size = def->size;
            int   filter = def->filter;
            int   colour = def->colour;
            if (sub_12CB40()) {
                filter = 1;
                colour = sub_12CBB0(32);
            }
            sub_19D70(filter);
            sub_1ED50(texture);
            sub_1B7B0(x - dword_4E68F4 * size, y - dword_4E68F8 * size, dword_4E68F4 * size + x, dword_4E68F8 * size + y, 0, 0,
                      g_texTable->info[texture].width * 16, g_texTable->info[texture].height * 16, colour);
            sub_1358A0(x, y);
        }
    }
}

void sub_148210(Player *player, int width, int height)
{
    if (player->view && player->controller >= 0) {
        Hud * volatile hud = &g_huds[player->controller];   /* stored and never read in the original as well */
        width >>= 1;
        height >>= 1;
        drawSight(width, height);
    }
}

void sub_148310(void)
{
    int i;

    if (byte_7DE456 == 19)
        texLoad(0x1E2);
    else if (byte_7DE456 == 9)
        texLoad(0xAD);
    else if (byte_7DE455 == 6) {
        texLoad(0xAD);
        texLoad(0xF5);
    } else if (byte_7DE455 == 2) {
        texLoad(0xF6);
        texLoad(0xF7);
    }
    if (sub_13DCF0() || byte_7DE455 == 9) {
        if (!(g_gameFlags & 0x100000)) {
            for (i = 0; i < byte_7DE402 + byte_7DE400; i++) {
                int texture = sub_2BE690(byte_7DE414[i], byte_7DE444[i]);
                if (texture != -1)
                    texLoad(texture);
            }
        }
        texLoad(0xF8);
    }
}

void sub_148400(void)
{
    int i;

    switch (sub_1CDAE0()) {
    case 1:
        dword_4E68F0 = 1.0f;
        break;
    case 2:
        dword_4E68F0 = 0.8f;
        break;
    default:
        dword_4E68F0 = 0.7f;
        break;
    }
    dword_4E68F4 = (float)dword_4E8CF0 * 0.001953125f;
    dword_4E68F8 = ((float)dword_4C0458 / (float)dword_4C045C * 0.75f) * dword_4C0464;
    dword_4E68F4 *= sub_3C420() ? 0.75f : 1.0f;
    dword_4E68F8 *= sub_3C420() ? 0.75f : 1.0f;
    g_numMessages = 0;
    memset(g_huds, 0, sizeof(g_huds));
    memset(flt_7A5DA0, 0, 4 * sizeof(flt_7A5DA0[0]));
    memset(dword_747350, 0, sizeof(dword_747350));
    dword_7490A8 = 0;
    memset(dword_748000, 0, sizeof(dword_748000));
    flt_745930 = 0.0f;
    flt_747850 = 0.5f;
    flt_7A6150 = 0.0f;
    dword_7490E8 = 0;
    dword_7490EC = 0.0f;
    dword_7490F0 = 0;
    sub_12D1E0();
    sub_147290();
    sub_134CE0();
    sub_349570();
    dword_7490E4 = 0;
    byte_749108 = 0;
    dword_74910C = 0;
    dword_749118 = 0;
    dword_74911C = 0;
    dword_749120 = 0;
    sub_140560();
    sub_147250();
    for (i = 0; i < 10; i++)
        flt_747854[i] = 0.0f;
    sub_344B10();
    if (g_gameFlags & 1) {
        for (i = sub_1CDAE0() - 1; i >= 0; i--) {
            memset(dword_7451A0[i], 0, 128);
            memset(dword_746EBC[i], 0, 128);
        }
    }
    dword_4E7274 = -1;
}

void sub_148660(void)
{
    sub_389B0();
    sub_13C510();
    sub_147250();
    sub_148400();
}

static int sub_148680(void)
{
    int font = textSetFont(dword_4E72A4[sub_1CDAE0() - 1]);
    int y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - flt_7E7264);
    if (byte_7DE455 != 10 || g_numPlayers <= 1 || !sub_12CAD0()) {
        float scale = splitScale();
        y = (int)((float)y - dword_4E68F8 * scale * 45.0f - dword_4E68F8 * 6.0f);
    }
    textSetFont(font);
    return y;
}

static int sub_148760(int lines)
{
    int font = textSetFont(dword_4E72B8[sub_1CDAE0() - 1]);
    int y;
    if (sub_1CDAE0() > 1)
        y = (int)((float)(sub_148680() - (int)(dword_4E68F8 * 4.0f)) - (float)lines * flt_7E7264);
    else {
        int old = textSetFont(dword_4E7290[sub_1CDAE0() - 1]);
        y = (int)((float)(sub_148680() - (int)(dword_4E68F8 * 4.0f)) - flt_7E7264);
        textSetFont(old);
        y = (int)((float)(y - (int)(dword_4E68F8 * 4.0f)) - (float)lines * flt_7E7264);
    }
    textSetFont(font);
    return y;
}

static int sub_148830(void)
{
    int font = textSetFont(dword_4E727C[sub_1CDAE0() - 1]);
    int y = (int)((float)(sub_148760(3) - (int)(dword_4E68F8 * 4.0f)) - flt_7E7264);
    if (y < dword_7E71C8->y0 + (int)((sub_1CDAE0() == 1 ? 40 : 34) * dword_4E68F8) - (int)(dword_4E68F8 * -4.0f) + dword_7A6144)
        y = (int)((float)(dword_7E71C8->y0 + ((dword_7E71C8->y1 - dword_7E71C8->y0 - dword_7A614C - dword_7A6144) >> 1) + dword_7A6144) - flt_7E7264 * 0.5f);
    textSetFont(font);
    return y;
}

int sub_148910(int lines)
{
    int   font = textSetFont(dword_4E72A4[sub_1CDAE0() - 1]);
    float scale = splitScale();
    int   y = (int)((float)(dword_7E71C8->y1 - dword_7A614C) - dword_4E68F8 * scale * 45.0f - (float)lines * flt_7E7264);
    if (sub_1CDAE0() > 1)
        y = (int)(dword_4E68F8 * 2.0f + (float)y);
    else
        y = (int)((float)y - dword_4E68F8 * 6.0f);
    textSetFont(font);
    return y;
}

void sub_148A10(unsigned int a, int b, char *text, float d, int e)
{
    char *line = sub_12D350(a, b, text, d);
    if (line)
        *(int *)(line + 348) = e;
}

void sub_148A40(int player, int kind, int id, float seconds)
{
    char *bar = g_language == 1 ? "|" : "";
    char *text = strFormat("%s%s: %s", sub_3D7B0(dword_4C0A48[id]), bar, sub_3D7B0(id));
    sub_12D350(player, kind, text, seconds);
}

/* shows a text of one to four lines one line after the other, each for its part of the seconds */
char *sub_148A90(int player, int number, int kind, int id, int lines, float delay, float seconds, int unk160)
{
    char *bar = g_language == 1 ? "|" : "";
    char *last = 0;
    char *text, *end;
    int   length, n;
    char  line[2048];

    if (lines == 1)
        text = strFormat("%s%s: %s\n%s", sub_3D7B0(dword_4C0A48[id]), bar, sub_3D7B0(id), sub_3D7B0(id + 1));
    else if (lines == 2)
        text = strFormat("%s%s: %s\n%s\n%s", sub_3D7B0(dword_4C0A48[id]), bar, sub_3D7B0(id), sub_3D7B0(id + 1), sub_3D7B0(id + 2));
    else if (lines == 3)
        text = strFormat("%s%s: %s\n%s\n%s\n%s", sub_3D7B0(dword_4C0A48[id]), bar, sub_3D7B0(id), sub_3D7B0(id + 1), sub_3D7B0(id + 2),
                         sub_3D7B0(id + 3));
    else
        text = strFormat("%s%s: %s", sub_3D7B0(dword_4C0A48[id]), bar, sub_3D7B0(id));
    end = strchr(text, '\n');
    length = strlen(text);
    if (end && strlen(end + 1)) {
        do {
            float part;

            n = MIN(end - text, 2047);
            part = (float)n / (float)length * seconds;
            strncpy(line, text, n);
            line[n] = 0;
            last = sub_12D350(player, kind, line, delay);
            if (last) {
                HudMessage *m = (HudMessage *)last;
                m->unk148 = m->unk150 = m->unk154 = MAX(1.25f, part + 0.35f);
                m->unk168 = number;
            }
            text += n + 1;
            end = strchr(text, '\n');
        } while (end);
    }
    n = strlen(text);
    if (n > 0) {
        float part = (float)n / (float)length * seconds;

        last = sub_12D350(player, kind, text, delay);
        if (last) {
            HudMessage *m = (HudMessage *)last;
            m->unk148 = m->unk150 = m->unk154 = MAX(1.25f, part + 0.35f);
            m->unk168 = number;
            if (unk160 >= 0) {
                m->unk15C[1] = unk160;
                m->unk148 = m->unk150 = m->unk154 = 0.01f;
            }
        }
    }
    return last;
}

void sub_148DC0(int player, Objective *objective, float delay)
{
    Hud *hud = &g_huds[player];

    if (sub_1CDAE0() == 2 && player == 1) {
        if (sub_64CD0() && byte_7DE455 == 10)
            return;
    } else if (player < 0 || player >= 4)
        return;
    if (objective) {
        HudMessage  *m = &hud->messages[hud->nextMessage++];
        SoundRequest sound;
        int          ticks;
        if (hud->nextMessage >= 16)
            hud->nextMessage = 0;
        m->time = 0.0f - delay;
        m->unk148 = 3.0f;
        m->unk150 = 5.0f;
        m->unk154 = 3.5f;
        m->text[0] = 0;
        m->unk15C[2] = (int)objective;
        m->type = 6;
        m->count = 1;
        ticks = (int)((float)dword_4E8CEC * delay);
        sub_45390(&sound);
        sound.id = 3436;
        sound.delay = ticks;
        sub_45820(&sound);
    }
}

/* 0x1490E0 and 0x149310 use the same inline function for the text that slides in */
void sub_148EE0(HudMessage *m)
{
    unsigned int colour = 0x4069697F;
    unsigned int shadow = 0x507F;

    if (sub_12CB40()) {
        colour = 0x40;
        shadow = 0x7F7F7F7F;
        sub_19D70(1);
    } else
        sub_19D70(2);
    hudChooseFont(dword_4E727C, m->text);
    slideText(m, colour, shadow);
}

void sub_1490E0(HudMessage *m)
{
    PlayerView *view = sub_22C340();

    if (view) {
        Camera whole;
        Camera *camera = dword_7E71C8;
        PlayerView *before = dword_7B0CC0;
        dword_7B0CC0 = view;
        sub_55D90(&whole, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
        dword_7E71C8 = &whole;
        hudChooseFont(dword_4E727C, m->text);
        sub_19D70(2);
        slideText(m, 0x4069697F, 0x507F);
        dword_7E71C8 = camera;
        dword_7B0CC0 = before;
    }
}

void sub_149310(HudMessage *m)
{
    Camera *camera = 0;
    PlayerView *before = 0;
    Camera whole;
    PlayerView *view = sub_22C340();
    unsigned int colour = 0x4069697F;
    unsigned int shadow = 0x507F;

    if (sub_12CB40()) {
        colour = 0x40;
        shadow = 0x7F7F7F7F;
        sub_19D70(1);
    } else
        sub_19D70(2);
    if (view) {
        camera = dword_7E71C8;
        before = dword_7B0CC0;
        dword_7B0CC0 = view;
        sub_55D90(&whole, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
        dword_7E71C8 = &whole;
    }
    hudChooseFont(dword_4E727C, m->text);
    slideText(m, colour, shadow);
    if (view) {
        dword_7E71C8 = camera;
        dword_7B0CC0 = before;
    }
}

void sub_149590(HudMessage *m)
{
    float alpha = 1.0f;
    int   i;
    int   lines = 1;
    unsigned int a;
    int   x, y, font;
    float middle;

    for (i = 0; m->text[i]; i++)
        if (m->text[i] == '\n')
            lines++;
    sub_19D70(1);
    if (m->time > m->unk148)
        alpha = 1.0f - (m->time - m->unk148) / (m->unk150 - m->unk148);
    a = (unsigned int)(alpha * 127.0f);
    hudChooseFont(dword_4E7290, m->text);
    middle = (float)(((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6140 - dword_7A6148) >> 1) + dword_7E71C8->x0 + dword_7A6140);
    x = (int)(middle - textWidth(m->text) * 0.5f);
    font = textSetFont(dword_4E7290[sub_1CDAE0() - 1]);
    y = (int)((float)(sub_148680() - (int)(dword_4E68F8 * 4.0f)) - (float)lines * flt_7E7264);
    textSetFont(font);
    sub_41E30((float)x, (float)y, m->text, a | 0x40646400, a | 0x5000);
}

void sub_149710(HudMessage *m)
{
    float x, y;
    char *text;

    sub_19D70(1);
    if (byte_7DE455 == 10 && g_numPlayers > 1 && sub_64CD0())
        textSetFont(18);
    else
        textSetFont(21);
    dword_7E7260 = 1;
    text = textWrap(m->text, (dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140) * 0.6f + (float)(dword_7E71C8->x0 + dword_7A6140));
    x = (float)(((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140) >> 1) + dword_7E71C8->x0 + dword_7A6140);
    y = (float)sub_148680();
    y -= textHeight(text);
    sub_42130(x, y, text, 0x5F5F5FFF, 0x0F0F0F7F);
    dword_7E7260 = 0;
}

void sub_149810(HudMessage *m, float above)
{
    Hud  *hud = &g_huds[dword_7B0C7C->controller];
    float alpha = 1.0f;
    int   small = sub_1CDAE0() == 4 || (sub_1CDAE0() == 3 && dword_7B0C7C && dword_7B0C7C->controller > 0);
    unsigned int a, colour, shadow;
    int   x, y;
    float middle;

    sub_19D70(1);
    if (m->time > m->unk148)
        alpha = 1.0f - (m->time - m->unk148) / (m->unk150 - m->unk148);
    if (hud->unk0004[1] & 3)
        alpha = MAX(0.0f, MIN(1.0f - above, 1.0f)) * alpha;
    a = (unsigned int)(alpha * 127.0f);
    colour = a | 0x64646400;
    shadow = a | 0x1E1E1E00;
    hudChooseFont(dword_4E72A4, m->text);
    y = (int)((float)sub_148680() + flt_7E7264 * above);
    if (small)
        sub_40A40(m->text, (dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140) * 0.39999998f, 0, 1);
    middle = (float)(((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140) >> 1) + dword_7E71C8->x0 + dword_7A6140);
    x = (int)(middle - textWidth(m->text) * 0.5f);
    if (textWidth(m->text) < dword_7E71C8->width)
        sub_41E30((float)x, (float)y, m->text, colour, shadow);
    if (small)
        textSetScale(1.0f, 1.0f, 1.0f);
}

void sub_149A40(HudMessage *m)
{
    float alpha = 1.0f;
    unsigned int a;
    int   y;

    if (m->time > m->unk148) {
        float t = (m->time - m->unk148) / (m->unk150 - m->unk148);
        alpha = 1.0f - t * t;
    }
    a = (unsigned int)(alpha * 127.0f);
    if (sub_1CDAE0() >= 2 || (byte_7DE455 == 10 && sub_1CDAE0() == 1 && sub_64CD0()))
        y = sub_148830();
    else
        y = sub_148760(1);
    if (dword_4E8CF0 != 512)
        sub_2F45F0((Objective *)m->unk15C[2], 0, 85, y, dword_4E8CF0 - 85, y, a, 1);
    else
        sub_2F45F0((Objective *)m->unk15C[2], 0, 85, y, 429, y, a, 1);
}

/* a message with the name of a character behind it, in the colour of his team; on two lines when it is too long */
void sub_149B30(HudMessage *m)
{
    Camera     *camera = 0;
    PlayerView *before = 0;
    PlayerView *view = sub_22C340();
    float       alpha = 1.0f;
    int         small = sub_1CDAE0() == 4 || (sub_1CDAE0() == 3 && dword_7B0C7C && dword_7B0C7C->controller > 0);
    Chr        *chr = &g_chrs[m->unk168];
    int         separate = 0, two;
    unsigned int a, colour, shadow;
    float       x, y;
    char        text[256], name[256];

    if (m->type == 12) {
        if (!view)
            return;
        camera = dword_7E71C8;
        before = dword_7B0CC0;
        dword_7E71C8 = &view->camera;
        dword_7B0CC0 = view;
    }
    sub_19D70(1);
    if (m->time > m->unk148) {
        float t = (m->time - m->unk148) / (m->unk150 - m->unk148);
        alpha = 1.0f - t * t;
    }
    a = (unsigned int)(alpha * 127.0f) & 0xFF;
    colour = a | 0x7F7F7F00;
    shadow = a | 0x1E1E1E00;
    textSetFont(dword_4E7278);
    strcpy(text, m->text);
    if (textWidth(text) + textWidth((char *)chr->name) > SCREEN_WIDTH() * 0.45f) {
        two = 1;
        separate = 1;
        strcpy(name, (char *)chr->name);
    } else {
        two = 0;
        if (g_gameFlags & 1) {
            separate = 1;
            strcat(text, " ");
            strcpy(name, (char *)chr->name);
        } else {
            strcat(text, " ");
            strcat(text, (char *)chr->name);
        }
    }
    y = (float)sub_148910(two ? 2 : 1);
    if (separate) {
        if (!two) {
            unsigned int plain = dword_4D1E38[chr->team - 1].colour;
            unsigned int team = colourScaleAlpha(plain, alpha);
            float        middle = SCREEN_MIDDLE_X();
            x = middle - (textWidth(text) + textWidth(name)) * 0.5f;
            sub_41E30(x, y, text, colour, shadow);
            x = textWidth(text) + x;
            sub_41E30(x, y, name, team, darkColour(team));
        } else {
            char *line;
            float width, middle;
            if (small)
                sub_40A40(text, (float)SCREEN_WIDTH() * 0.45f, 0, 1);
            middle = SCREEN_MIDDLE_X();
            x = middle - textWidth(text) * 0.5f;
            sub_41E30(x, y, text, colour, shadow);
            y = flt_7E7264 + y;
            if (small)
                textSetScale(1.0f, 1.0f, 1.0f);
            width = textWidth(name);
            if (small) {
                if (((float)SCREEN_WIDTH() * 0.45f) / width < 0.6f) {
                    textScaleX(0.6f);
                    line = textWrap(name, (float)SCREEN_WIDTH() * 0.45f);
                    x = (float)SCREEN_WIDTH() * 0.5f + (float)(dword_7E71C8->x0 + dword_7A6140);
                    dword_7E7260 = 1;
                } else {
                    line = name;
                    x = (float)(dword_7E71C8->x0 + dword_7A6140) + (float)SCREEN_WIDTH() * 0.5f - width * 0.5f;
                    sub_40A40(name, (float)SCREEN_WIDTH() * 0.45f, 0, 1);
                }
            } else {
                line = name;
                x = (float)SCREEN_WIDTH() * 0.5f + (float)(dword_7E71C8->x0 + dword_7A6140) - width * 0.5f;
            }
            if (g_gameFlags & 1) {
                unsigned int plain = dword_4D1E38[chr->team - 1].colour;
            unsigned int team = colourScaleAlpha(plain, alpha);
                sub_41E30(x, y, line, team, darkColour(team));
            } else
                sub_41E30(x, y, line, colour, shadow);
            if (small) {
                textSetScale(1.0f, 1.0f, 1.0f);
                dword_7E7260 = 0;
            }
        }
    } else {
        float middle = SCREEN_MIDDLE_X();
        x = middle - textWidth(text) * 0.5f;
        sub_41E30(x, y, text, colour, shadow);
    }
    if (m->type == 12) {
        dword_7E71C8 = camera;
        dword_7B0CC0 = before;
    }
}

void sub_14A280(HudMessage *m)
{
    int   font = textSetFont(dword_4E72B8[sub_1CDAE0() - 1]);
    char *text = textWrap(m->text, (float)(dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140));
    int   lines, y, slide;
    unsigned int pos;
    int   i;

    sub_19D70(1);
    lines = 1;
    for (i = 0; text[i]; i++)
        if (text[i] == '\n')
            lines++;
    y = sub_148760(lines);
    if (SLIDE(m) > m->time)
        slide = (int)((1.0f - dword_7A38A0[(int)((m->time / SLIDE(m) * 1.5707964f) * 325.94931f + 0.5f) & 0x7FF])
                      * (dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140));
    else if (m->time - (m->unk148 + SLIDE(m)) >= 0.0f)
        slide = (int)(0.0f - (1.0f - dword_7A38A0[((int)(((m->time - (m->unk148 + SLIDE(m))) / SLIDE(m) * 1.5707964f) * 325.94931f + 0.5f) + 512) & 0x7FF])
                      * (dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140));
    else
        slide = 0;
    pos = 0;
    do {
        char *end = strchr(text, '\n');         /* always the first one, as in the original */
        unsigned int colour, shadow;
        char *line;
        if (sub_12CB40()) {
            colour = 0x40;
            shadow = 0x7F7F7F7F;
        } else {
            colour = 0x7F7F7F7F;
            shadow = 0x160A3240;
        }
        if (end)
            *end = 0;
        if (text[pos] == '~') {
            colour = 0x40787880;
            shadow = 0x5080;
            pos++;
        } else if (text[pos] == '`') {
            y = (int)(flt_7E7264 * 0.5f + (float)y);
            pos++;
        }
        line = &text[pos];
        if (*line) {
            float middle = (float)(((dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140) >> 1) + dword_7E71C8->x0 + dword_7A6140);
            int   x = (int)(middle - textWidth(line) * 0.5f + slide);
            sub_41E30((float)x, (float)y, line, colour, shadow);
        }
        pos += strlen(line) + 1;
        y = (int)((float)y + flt_7E7264);
        if (end)
            *end = '\n';
    } while (pos < strlen(text));
    textSetFont(font);
}

/* the time of the messages of the current player; ends those that are over, or that others of the type push out */
void sub_14A5A0(void)
{
    Hud         *hud;
    float        step;
    int          shown[14], all[14];
    int          i;
    SoundRequest sound;

    if (dword_7B0C7C->controller < 0)
        return;
    hud = &g_huds[dword_7B0C7C->controller];
    step = (1.0f / (float)dword_4E8CEC) * dword_4E794C;
    if (!dword_4E7944)
        return;
    for (i = 0; i < 14; i++) {
        all[i] = 0;
        shown[i] = 0;
    }
    for (i = 0; i < 16; i++) {
        HudMessage *m = &hud->messages[(hud->nextMessage + i) % 16];
        if (m->type) {
            if (m->time >= 0.0f)
                all[m->type] += m->count;
            if (sub_12DF00(m, shown)) {
                if (m->time < 0.0f) {
                    m->time = (m->time + step);
                    if (m->time > 0.0f)
                        m->time = 0.0f;
                }
            } else if (m->unk15C[1] >= 0 && sub_45540(m->unk15C[1]))
                m->time = 0.0f;
            else {
                m->time = (m->time + step);
                if (m->time > 0.0f && m->unk15C[0] > -1) {
                    int id = m->unk15C[0];
                    sub_45390(&sound);
                    sound.id = id;
                    sub_45820(&sound);
                    m->unk15C[0] = -1;
                }
            }
            if (m->time >= 0.0f && m->type != 8)
                shown[m->type] += m->count;
        }
    }
    for (i = 0; i < 16; i++) {
        HudMessage *m = &hud->messages[(i + hud->nextMessage) % 16];
        if (m->type) {
            all[m->type] -= m->count;
            if (m->time >= m->unk150 || (m->time >= m->unk154 && all[m->type] + m->count > dword_7490AC[m->type]))
                m->type = 0;
        }
    }
}

/* the messages that go over the whole screen */
void sub_14AAE0(void)
{
    int     player = sub_356800(0);
    Hud    *hud = &g_huds[g_players[player].controller];
    int     i;

    sub_19D70(1);
    if (!sub_2F2EF0()) {
        int counts[14];
        for (i = 0; i < 14; i++)
            counts[i] = 0;
        if (g_players[player].controller >= 0) {
            for (i = 0; i < 16; i++) {
                HudMessage *m = &hud->messages[(hud->nextMessage + i) % 16];
                int type = m->type;
                if (type && m->time >= 0.0f && !sub_12DF00(m, counts)) {
                    switch (type) {
                    case 11:
                        sub_149310(m);
                        countMessage(m, counts);
                        break;
                    case 12:
                        sub_149B30(m);
                        countMessage(m, counts);
                        break;
                    case 6:
                        sub_149A40(m);
                        countMessage(m, counts);
                        continue;
                    case 13:
                        sub_1490E0(m);
                        countMessage(m, counts);
                        break;
                    }
                }
            }
        }
    }
}

/* the messages of the current player; only: those of type 9 */
void sub_14AC80(int only)
{
    if (dword_7B0C7C->controller >= 0) {
        Hud  *hud = &g_huds[dword_7B0C7C->controller];
        float above = 0.0f;

        sub_19D70(1);
        if (dword_7B0C7C->controller >= 0) {
            int counts[14];
            int i;
            for (i = 0; i < 14; i++)
                counts[i] = 0;
            for (i = 0; i < 16; i++) {
                HudMessage *m = &hud->messages[(hud->nextMessage + i) % 16];
                int type = m->type;
                if (type && m->time >= 0.0f && !sub_12DF00(m, counts) && (!only || type == 9)) {
                    switch (type) {
                    case 1:
                        sub_149590(m);
                        sub_12DF60(m, counts);
                        break;
                    case 2: {
                        float hold = m->unk150 * 0.9f;
                        sub_149810(m, above);
                        sub_12DF60(m, counts);
                        if (m->time >= hold)
                            above += (1.0f - (m->time - hold) / (m->unk150 - hold)) * (float)m->count;
                        else
                            above += (float)m->count;
                        break;
                    }
                    case 7:
                        if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[2]) {
                            padConsumeAll(dword_7B0C7C->num);
                            hud->unk1710++;
                        }
                        sub_12D9C0(m);
                        sub_12DF60(m, counts);
                        if (hud->unk1710 == 3) {
                            m->type = 0;
                            hud->unk1710 = 0;
                        }
                        break;
                    case 9:
                        if (sub_12CAD0())
                            sub_149710(m);
                        sub_12DF60(m, counts);
                        break;
                    case 8:
                        sub_12D8E0(m);
                        sub_12DF60(m, counts);
                        break;
                    case 3:
                        sub_14A280(m);
                        sub_12DF60(m, counts);
                        break;
                    case 4:
                    case 5:
                        sub_148EE0(m);
                        sub_12DF60(m, counts);
                        break;
                    case 10:
                        sub_149B30(m);
                        sub_12DF60(m, counts);
                        break;
                    }
                }
            }
        }
    }
}

void sub_14AF00(void)
{
    int   controller = dword_7B0C7C ? dword_7B0C7C->controller : 0;
    int   upper, y0, y1;
    int   views = sub_1CDAE0();
    float left, top, right, bottom;

    if ((views == 4 && controller < 2) || (views < 4 && controller == 0))
        upper = 1;
    else
        upper = 0;
    sub_242E0(&left, &top, &right, &bottom);
    if (sub_13DCF0()) {
        y0 = (int)(upper ? top : MAX(top, (float)TOP_BAR()));
        y1 = (int)(upper ? MAX(0.0f - bottom, (float)TOP_BAR()) : 0.0f - bottom);
    } else {
        y0 = (int)top;
        y1 = (int)(0.0f - bottom);
    }
    dword_7A6144 = y0;
    dword_7A6140 = (int)left;
    dword_7A6148 = (int)(0.0f - right);
    dword_7A614C = y1;
}

/* the HUD of the current player, once a tick */
void sub_14B090(void)
{
    Hud      *hud;
    SightDef *def;
    float     step;
    int       i, found;

    if (dword_7B0C7C->controller < 0)
        return;
    hud = &g_huds[dword_7B0C7C->controller];
    step = TICK;
    sub_25C120(dword_7B0C7C);
    hud->weapon = dword_7B0C7C->unk14F8;
    hud->shown = dword_7B0C7C->unk14FC;
    ((char *)&hud->unk174C)[0] = 0;
    ((char *)&hud->unk174C)[1] = 0;
    def = &unk_4E6900[hud->weapon];
    sub_1395C0();
    if (dword_7B0C7C->controller == 0) {
        found = 0;
        for (i = 0; i < sub_1CDAE0(); i++)
            if (g_huds[i].weapon == 10 && g_chrs[i].unkC14 && S32(g_chrs[i].unkC14->data, 0x10) == 1)
                found = 1;
        if (found)
            sub_134D30();
        flt_745930 += 0.6f;
        while (flt_745930 >= 360.0f)
            flt_745930 -= 360.0f;
    }
    if (def->update)
        def->update(hud);
    if (hud->weapon == 27 || hud->weapon == 38)
        F32(overlayCurrent(), 0x0C) = 0.2f;
    else if (hud->weapon == 34)
        F32(overlayCurrent(), 0x0C) = 0.6f;
    else if (hud->weapon == 33)
        F32(overlayCurrent(), 0x0C) = 0.4f;
    else if (hud->weapon == 36)
        F32(overlayCurrent(), 0x0C) = 0.8f;
    F32(hud, 0x2C) += step;
    S32(hud, 0x20) -= dword_4E7944;
    if (S32(hud, 0x20) < 0)
        S32(hud, 0x20) = 0;
    F32(hud, 0x172C) -= step * 2.0f;
    if (F32(hud, 0x172C) < 0.0f)
        F32(hud, 0x172C) = 0.0f;
    F32(hud, 0x1730) -= step * 2.0f;
    if (F32(hud, 0x1730) < 0.0f)
        F32(hud, 0x1730) = 0.0f;
    if (hud->unk0024) {
        if (hud->unk0024 < hud->unk0028)
            hud->unk0024 += dword_4E7944;
        if (hud->unk0024 >= hud->unk0028)
            hud->unk0024 = 0;
    }
    if (hud->weapon == 15) {
        S32(overlayCurrent(), 0x94) = 1;
        hud->weapon = 15;
    } else if (hud->weapon == 17)
        sub_344BF0();
    sub_14A5A0();
    sub_134EA0();
    if (S32(hud, 0x1708)) {
        F32(hud, 0x170C) = TICK * 4.8f + F32(hud, 0x170C);
        if (F32(hud, 0x170C) >= 1.0f) {
            S32(hud, 0x1708) = 0;
            F32(hud, 0x170C) = 0.0f;
        }
    }
    sub_141340();
    sub_349730();
    sub_13BFC0();
    if (g_gameFlags & 0x40)
        sub_13D1B0();
    if (byte_7DE455 == 3) {
        sub_1429B0(hud);
        sub_12DD80(dword_7B0C7C->controller);
    }
    if (byte_7DE455 == 7 || ((g_gameFlags & 0x40) && sub_22DE90())
        || (byte_7DE455 == 10 && (dword_79094C == 26 || dword_79094C == 17)))
        sub_1429B0(hud);
    if (byte_7DE455 == 10 || (g_gameFlags & 0x40))
        sub_140630();
}

void sub_14B930(int a, float dt)
{
    sub_12FAE0(&a, dt);
    sub_14B3E0(&a, dt);
    sub_12FC40(&a, dt);
    if (dword_79094C == 100)
        sub_12FE00(&a, dt);
}

#define GUIDE_COLOUR 0x1E321E64

/* the view from a mounted gun: a frame with a ladder for the pitch and a scale for the heading, and their numbers */
void sub_14B980(void)
{
    if (sub_1CDAE0() <= 2) {
        float inset = sub_1CDAE0() == 1 ? 0.25f : 0.05f;
        int x0 = (int)(dword_7E71C8->x0 + dword_7E71C8->width * 0.25f);
        int x1 = (int)(dword_7E71C8->x1 - dword_7E71C8->width * 0.25f);
        int y0 = (int)(dword_7E71C8->y0 + dword_7E71C8->height * inset);
        int y1 = (int)(dword_7E71C8->y1 - dword_7E71C8->height * inset);
        int wide = x1 - x0;
        int high = y1 - y0;
        int tickX = (int)(dword_7E71C8->width * 0.1f);
        int tickY = (int)(dword_7E71C8->height * 0.05f);
        int down, across, i;
        float step;
        char *text;

        sub_19650(12);
        sub_19D70(1);
        sub_1EFB0(x0, y0 + 1, x1, y1, 0x14000F);
        sub_19D70(2);
        sub_1C720(-1);
        sub_1B090(x0, y0, x0, y1, GUIDE_COLOUR);
        sub_1B090(x1, y0, x1, y1, GUIDE_COLOUR);
        sub_1B090(x0, y0, x0 + tickX, y0, GUIDE_COLOUR);
        sub_1B090(x1, y0, x1 - tickX, y0, GUIDE_COLOUR);
        sub_1B090(x0, y1, x0 + tickX, y1, GUIDE_COLOUR);
        sub_1B090(x1, y1, x1 - tickX, y1, GUIDE_COLOUR);
        sub_1A010(x0, y0, x1, y1);
        sub_138590();
        sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
        sub_19D70(2);
        dword_7A6140 = x0 - dword_7E71C8->x0;
        dword_7A6144 = y0 - dword_7E71C8->y0;
        dword_7A6148 = dword_7E71C8->x1 - x1;
        dword_7A614C = dword_7E71C8->y1 - y1;
        if (dword_7B0C7C->prop->chr && dword_7B0C7C->prop->chr->unkC14 && dword_7B0C7C->prop->chr->unkC14->data)
            textSetFont(18);
        down = (int)(0.0f - (dword_7B0C7C->pitch + 20.0f) * (high * 0.005f));
        across = (int)(0.0f - (wide * (1.0f / 360.0f)) * dword_7B0C7C->yaw);
        textSetFont(15);
        step = high * (1.0f / 13.0f);
        for (i = 0; i < 26; i++) {
            int y = (int)(i * step + y0 + down);

            if (y > y0 && y < y1) {
                float part = 0.025f;
                float length, at, off;
                unsigned int colour;

                if ((unsigned int)i % 3 == 0)
                    part = 0.05f;
                length = dword_7E71C8->width * part;
                at = (float)y;
                off = (at - (float)((high >> 1) + y0)) / (float)(high >> 1);
                colour = (unsigned int)((1.0f - absf(off)) * 100.0f) | 0x1E321E00;

                text = strFormat("%.1f", i * 0.3f);
                sub_1B090(x0, y, (int)(x0 + length), y, colour);
                sub_1B090(x1, y, (int)(x1 - length), y, colour);
                sub_41DC0(x0 - textWidth(text) - 4.0f, at - flt_7E7264 * 0.5f, text, colour);
                sub_41DC0((float)(x1 + 4), at - flt_7E7264 * 0.5f, text, colour);
            }
        }
        sub_1B090(x0, dword_7E71C8->cy, x1, dword_7E71C8->cy, GUIDE_COLOUR);
        sub_1B090(dword_7E71C8->cx, dword_7E71C8->cy - tickY, dword_7E71C8->cx, dword_7E71C8->cy + tickY, GUIDE_COLOUR);
        text = strFormat("%.1f", dword_7B0C7C->yaw);
        sub_41DC0(dword_7E71C8->cx - textWidth(text) * 0.5f, dword_7E71C8->cy - tickY - textHeight(text) - 4.0f, text, GUIDE_COLOUR);
        text = strFormat("%.1f", 360.0f - dword_7B0C7C->yaw);
        sub_41DC0(dword_7E71C8->cx - textWidth(text) * 0.5f, (float)(dword_7E71C8->cy + tickY + 4), text, GUIDE_COLOUR);
        text = strFormat("%.1f", dword_7B0CC0->fov * 10.0f);
        sub_41DC0((float)(x0 + tickY + 4), (float)(y0 + 4), text, GUIDE_COLOUR);
        step = wide * 0.05f;
        for (i = 0; i < 40; i++) {
            int x = (int)(i * step + across + x0);
            float part = 0.012f;
            float length;

            if ((unsigned int)i % 5 == 0)
                part = 0.025f;
            length = dword_7E71C8->height * part;
            if (x > x0 && x < x1)
                sub_1B090(x, (int)(dword_7E71C8->cy - length), x, (int)(dword_7E71C8->cy + length), GUIDE_COLOUR);
        }
    }
}

/* the sight of the current player */
void sub_14C970(void)
{
    Hud      *hud;
    SightDef *def;
    int       kind, shown, blend;

    if (dword_7B0C7C->controller < 0)
        return;
    hud = &g_huds[dword_7B0C7C->controller];
    def = &unk_4E6900[hud->weapon];
    kind = 0;
    shown = 1;
    blend = sub_19650(12);
    sub_14AF00();
    switch (dword_7B0C7C->state) {
    case 0x20:
    case 0x40:
        if (dword_79094C == 100)
            shown = 0;
        /* fall through */
    case 0x80:
    case 0x10000:
        kind = 2;
        break;
    default:
        if (dword_7B0C7C->unkF84 && sub_D00F0(dword_7B0C7C, dword_7B0C7C->unkF84) && sub_D0160(dword_7B0C7C, dword_7B0C7C->unkF84))
            kind = 1;
        break;
    }
    if (hud->weapon == 31) {
        sub_141120();
    } else if (hud->weapon == 13) {
        sub_138590();
        sub_141120();
    } else if (hud->weapon == 39) {
        sub_148060();
    } else {
        if (S32(dword_7B0C7C->settings, 0x74) || dword_7B0C7C->unkF5C || dword_6D60D8 == 8 || hud->weapon == 17) {
            float x = SIGHT_X();
            float y = SIGHT_Y();
            if (shown && def->texture != -1) {
                int   texture = texGetId(def->texture);
                float size = def->size;
                int   filter, colour;
                if (kind) {
                    filter = dword_4E7390[kind];
                    colour = dword_4E739C[kind];
                } else {
                    filter = def->filter;
                    colour = def->colour;
                }
                if (sub_12CB40() && !kind) {
                    filter = 1;
                    colour = sub_12CBB0(32);
                }
                sub_19D70(filter);
                sub_1ED50(texture);
                sub_1B7B0(x - dword_4E68F4 * size, y - dword_4E68F8 * size, dword_4E68F4 * size + x, dword_4E68F8 * size + y, 0, 0,
                          g_texTable->info[texture].width * 16, g_texTable->info[texture].height * 16, colour);
                sub_1358A0(x, y);
            }
        }
    }
    sub_19650(blend);
}

void sub_14CC40(void)
{
    if (dword_7B0C7C->controller >= 0 && (dword_7B0CC0->flags & 4) && !(g_gameFlags & 0x200)
        && g_huds[dword_7B0C7C->controller].weapon != 17)
        sub_14C970();
}

/* the bar of what the player aims at, by its model; only in the campaign */
static void sub_14CC80(Hud *hud)
{
    int shown;

    if (dword_7B0C7C->controller < 0)
        return;
    shown = 0;
    if (!sub_2E4B80(dword_7B0C7C->controller))
    switch (byte_7DE455) {
    case 10:
        if (dword_7B0C7C->target) {
            switch (dword_7B0C7C->target->modelNum) {
            case 0x330:
            case 0x371:
                sub_139AD0(hud, dword_7B0C7C->target, sub_3D7B0(5690), 0.0f, 223);
                break;
            case 0x281: {
                float part = sub_251800();
                sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(5723), 0.0f, &shown);
                if (part >= 0.0f)
                    sub_139AD0(hud, 0, sub_3D7B0(5685), part, 223);
                break;
            }
            case 0x376:
                sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(4081), 0.0f, &shown);
                break;
            case 0x539:
                sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(5707), 0.0f, &shown);
                break;
            case 0x595:
            case 0x596: {
                Chr *chr = dword_7B0C7C->target->chr;
                if (chr->def && chr->def->type == 'PARP')
                    sub_139E20(hud, dword_7B0C7C->target, sub_3D7B0(5688), 0.0f, 227);
                else if (chr->def)
                    sub_139E20(hud, dword_7B0C7C->target, sub_3D7B0(5689), 0.0f, 227);
                break;
            }
            case 0x572:
                if (g_language == 1) {
                    char name[32];
                    strcpy(name, "Harry");
                    sub_139AD0(hud, dword_7B0C7C->target, name, 0.0f, 227);
                } else
                    sub_139AD0(hud, dword_7B0C7C->target, sub_3D7B0(3491), 0.0f, 227);
                break;
            case 0x5BE:
                sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(3532), 0.0f, &shown);
                break;
            case 0x5E9:
                if (dword_79094C == 1)
                    sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(5692), 0.0f, &shown);
                else if (dword_7B0C7C->target->state == 1) {
                    if (byte_7DE455 == 10 && g_numPlayers > 1)
                        sub_139AD0(hud, 0, sub_3D7B0(4756), 1.0f - dword_7B0C7C->target->timer * 0.0125f, 227);
                    else
                        sub_139AD0(hud, 0, sub_3D7B0(4755), 1.0f - dword_7B0C7C->target->timer * 0.0125f, 227);
                    sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(5686), 0.0f, &shown);
                }
                break;
            case 0x5FF:
                sub_139AD0(hud, dword_7B0C7C->target, sub_3D7B0(3526), 0.0f, 227);
                break;
            case 0x5CB:
                sub_139AD0(hud, dword_7B0C7C->target, sub_3D7B0(4755), 0.0f, 227);
                if (sub_2273C0(1))
                    dword_7B0C7C->target->unk268 = 0;
                break;
            case 0x5E8:
                if (dword_79094C == 14)
                    sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(5692), 0.0f, &shown);
                else
                    sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(5691), 0.0f, &shown);
                break;
            case 0x5F2:
                sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(5693), 0.0f, &shown);
                break;
            case 0x637:
                sub_139740(dword_7B0C7C->target, hud, sub_3D7B0(5691), 0.0f, &shown);
                break;
            }
        }
        sub_1476F0(dword_7B0C7C->controller);
        if (shown) {
            hud->unk0004[1] |= 1;
            return;
        }
        break;
    }
    hud->unk0004[1] &= ~1;
}

void sub_14D1F0(void)
{
    if (dword_7B0C7C && dword_7B0C7C->controller >= 0) {
        Hud *hud = &g_huds[dword_7B0C7C->controller];
        int  i;
        if (dword_79094C == 100 && byte_7DE455 == 10)
            for (i = g_numPlayers; i < dword_74C37C; i++)
                if (dword_7A3580[i]->prop->unk268 && dword_7A3580[i]->prop != dword_7B0C7C->prop)
                    sub_13A400(dword_7A3580[i], 0, 127, 110);
        if (hud->weapon == 17) {
            int   x = dword_7E71C8->x1 - dword_7A6148;
            int   y = (int)((float)(dword_7E71C8->y0 + dword_7A6144) + dword_4E68F8 * 80.0f);
            char *text = sub_3D7B0(5920);
            Hud  *own = &g_huds[dword_7B0C7C->controller];
            float alpha;
            if (own->raised) {
                alpha = own->unk1758 * 2.0f;
                if (alpha > 1.0f)
                    alpha = 1.0f;
                alpha = 1.0f - alpha;
            } else
                alpha = 1.0f;
            sub_344EA0();
            sub_14C970();
            if (!sub_64D10()) {
                textSetFont(dword_4E7278);
                sub_19D70(1);
                sub_41E30((float)x - textWidth(text), (float)y, text, colourScaleAlpha(0x6060607F, alpha), colourScaleAlpha(0x40, alpha));
            }
        }
    }
}

void sub_14D3A0(void)
{
    struct Message *health = dword_7B0C7C->prop->unk268;

    if (health && F32(health, 0x140) > 0.0f) {
        float root = mathSqrt(F32(health, 0x140) * 0.5f);
        float level = MIN(root * 1.2f, 1.0f);
        sub_13AB60(health, (float)dword_7E71C8->x0, (float)dword_7E71C8->y0, 1.0f, (unsigned int)(level * 127.0f), (unsigned int)(level * 50.0f),
                   (unsigned int)(level * 60.0f), (unsigned int)(level * 20.0f));
    }
}

void sub_14D480(void)
{
    int i, found;

    switch (dword_79094C) {
    case 101:
    case 102:
    case 103:
    case 104:
    case 106:
    case 107:
        flt_745198 = 0.0f;
        return;
    }
    dword_7A6140 = sub_22B40();
    dword_7A6144 = sub_22B90();
    dword_7A6148 = sub_22B40();
    dword_7A614C = sub_22B90();
    i = 0;
    found = 0;
    for (; i < sub_1CDAE0(); i++)
        if (sub_2E4B80(i)) {
            found = 1;
            break;
        }
    if (teamGame()) {
        if (dword_7DE30C == 7 && !found) {
            if (flt_745198 < 1.0f)
                flt_745198 += (1.0f / (float)dword_4E8CEC) * dword_4E794C * 2.0f;
        } else {
            if (flt_745198 > 0.0f)
                flt_745198 -= (1.0f / (float)dword_4E8CEC) * dword_4E7948 * 2.0f;
        }
    } else
        flt_745198 = 0.0f;
    flt_745198 = MIN(MAX(flt_745198, 0.0f), 1.0f);
    if (found)
        flt_745198 = 0.0f;
    else if (flt_745198 > 0.0f)
        sub_13F410(flt_745198);
    if ((g_gameFlags & 0x40) && dword_7DE470 == 19 && dword_7B0C7C && !sub_2E68C0(dword_7B0C7C->controller))
        sub_144B50();
    if (!sub_1CEB00(dword_79094C) && dword_7B0C7C && !gameIsPaused())
        sub_14AAE0();
    if (byte_7DE455 == 10 && !dword_6B7AAC && !sub_2F2EF0())
        sub_13FC50();
    else if ((g_gameFlags & 0x8000000) && !dword_6B7AAC && !sub_2F2EF0())
        sub_13FF70();
}

void sub_14D6E0(void)
{
    Hud      *hud = &g_huds[dword_7B0C7C->controller];
    SightDef *def = &unk_4E6900[hud->weapon];
    int       blend = sub_19650(12);

    sub_14AF00();
    if (S32(dword_7B0C7C->settings, 0x74) || dword_7B0C7C->unkF5C) {
        float x = SIGHT_X();
        float y = SIGHT_Y();
        if (def->texture != -1) {
            int   texture = texGetId(def->texture);
            float size = def->size;
            int   colour = dword_4E739C[2];
            sub_19D70(dword_4E7390[2]);
            sub_1ED50(texture);
            if (hud->weapon == 40) {
                sub_1B7B0(x - dword_4E68F4 * size, y - dword_4E68F8 * size * 0.5f, dword_4E68F4 * size + x, y, 0, 0,
                          g_texTable->info[texture].width * 16, g_texTable->info[texture].height * 16, colour);
                sub_1B7B0(x - dword_4E68F4 * size, y, dword_4E68F4 * size + x, dword_4E68F8 * size * 0.5f + y, 0,
                          g_texTable->info[texture].height * 16, g_texTable->info[texture].width * 16, 0, colour);
            } else
                sub_1B7B0(x - dword_4E68F4 * size, y - dword_4E68F8 * size, dword_4E68F4 * size + x, dword_4E68F8 * size + y, 0, 0,
                          g_texTable->info[texture].width * 16, g_texTable->info[texture].height * 16, colour);
        }
    }
    sub_19650(blend);
}

/* the marks on what the player aims at, and a line of text that says whether one of them is of kind 3 */
void sub_14D980(void)
{
    int       right = dword_7E71C8->x1 - dword_7A6148;
    int       y = (int)((float)(dword_7E71C8->y0 + dword_7A6144) + dword_4E68F8 * 80.0f);
    Hud      *own = &g_huds[dword_7B0C7C->controller];
    AimPoint *found;
    float     alpha;
    int       i, k;
    char     *text;

    if (own->raised) {
        alpha = own->unk1758 * 2.0f;
        if (alpha > 1.0f)
            alpha = 1.0f;
        alpha = 1.0f - alpha;
    } else
        alpha = 1.0f;
    found = 0;
    textSetFont(dword_4E7278);
    i = aimedAt(&found);
    if (i >= 0)
        for (k = 0; k < dword_7B0C7C->side[i].count; k++)
            sub_140CF0(&dword_7B0C7C->side[i].item[k], F32(&dword_7B0C7C->side[i], 8), F32(&dword_7B0C7C->side[i], 8));
    sub_19D70(1);
    if (found) {
        float        pulse = (dword_7A38A0[SINE_INDEX(((float)(dword_7DE318 % 30) * 0.033333335f) * 6.2831855f) & 0x7FF] + 1.0f) * 0.5f;
        unsigned int shade;
        text = sub_3D7B0(5694);
        shade = (unsigned int)(pulse * 127.0f) & 0xFF;
        sub_41E30((float)right - textWidth(text), (float)y, text, colourScaleAlpha((shade << 8 | shade) << 8 | 0x7F00007F, alpha),
                  colourScaleAlpha(0x40, alpha));
    } else {
        text = sub_3D7B0(5695);
        sub_41E30((float)right - textWidth(text), (float)y, text, colourScaleAlpha(0x6060607F, alpha), colourScaleAlpha(0x40, alpha));
    }
}

void sub_14DC00(int player)
{
    if (player >= 0 && dword_79094C == 2) {
        if (!(dword_7A5D90[player] & 0x1)) {
            HudList *list = &dword_7A5940[player];
            dword_7A5D90[player] |= 0x1;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, 5936);
            sub_147200(list, 6093, 0, 18);
            sub_147200(list, 6101, 13, 18);
            sub_147200(list, 6105, 3, 18);
            sub_147200(list, 6110, 11, 18);
            sub_147330(list, player);
        }
    }
}

void sub_14DE70(int player)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x8000)) {
            HudList *list = &dword_7A5940[player];
            dword_7A5D90[player] |= 0x8000;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, 6121);
            sub_147330(list, player);
        }
    }
}

void sub_14DF70(int player)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x1000)) {
            HudList *list = &dword_7A5940[player];
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, 5957);
            hudListLine(list, 6115);
            hudListText(list, 6117);
            hudListLink(list, 0);
            hudListLink(list, 0);
            list->count++;
            sub_147330(list, player);
        }
    }
}

void sub_14E0F0(int player)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x2000)) {
            HudList *list = &dword_7A5940[player];
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            list->count++;
            sub_147330(list, player);
        }
    }
}

void sub_14E1D0(int player)
{
    if (player >= 0 && dword_79094C == 4) {
        if (!(dword_7A5D90[player] & 0x8)) {
            HudList *list = &dword_7A5940[player];
            dword_7A5D90[player] |= 0x8;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, 5994);
            hudListHeading(list, 6120);
            sub_147200(list, 6119, 17, 18);
            sub_147330(list, player);
        }
    }
}

void sub_14E310(int player)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x10)) {
            HudList *list = &dword_7A5940[player];
            dword_7A5D90[player] |= 0x10;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, 5693);
            hudListButton(list, 5980, 26);
            hudListButton(list, 5959, 24);
            sub_147330(list, player);
        }
    }
}

void sub_14E5C0(int player)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x40)) {
            HudList *list = &dword_7A5940[player];
            dword_7A5D90[player] |= 0x40;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, 5921);
            hudListButton(list, 6093, 0);
            hudListButton(list, 6111, 4);
            hudListButton(list, 6112, 27);
            sub_147330(list, player);
        }
    }
}

void sub_14E770(int player, int title)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x100)) {
            HudList *list = &dword_7A5940[player];
            dword_7A5D90[player] |= 0x100;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, title);
            hudListButton(list, 5650, 26);
            hudListButton(list, 5651, 24);
            hudListButton(list, 5648, 21);
            hudListLine(list, 5659);
            hudListLine(list, 5658);
            sub_147330(list, player);
        }
    }
}

void sub_14E960(int player, int title)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x400)) {
            HudList *list = &dword_7A5940[player];
            dword_7A5D90[player] |= 0x400;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, title);
            hudListButton(list, 5653, 26);
            hudListButton(list, 5648, 21);
            if (g_players[player].controls.button[21] == 1)
                hudListText(list, 5662);
            else
                hudListText(list, 5663);
            list->count++;
            sub_147330(list, player);
        }
    }
}

void sub_14EB20(int player, int title)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x200)) {
            HudList *list = &dword_7A5940[player];
            dword_7A5D90[player] |= 0x200;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, title);
            hudListButton(list, 5653, 26);
            hudListLine(list, 5660);
            hudListLine(list, 5663);
            sub_147330(list, player);
        }
    }
}

void sub_14ECB0(int player, int title)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x800)) {
            HudList *list = &dword_7A5940[player];
            dword_7A5D90[player] |= 0x800;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, title);
            hudListButton(list, 5653, 26);
            if (g_players[player].controls.button[21] == 1)
                hudListText(list, 5662);
            else
                hudListText(list, 5663);
            list->count++;
            sub_147330(list, player);
        }
    }
}

void sub_14EE40(int player)
{
    if (player >= 0) {
        if (!(dword_7A5D90[player] & 0x80)) {
            HudList *list = &dword_7A5940[player];
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListLine(list, 6108);
            sub_147330(list, player);
        }
    }
}

/* hints of level 2, each shown once */
void sub_14DD50(int player)
{
    if (player >= 0 && dword_79094C == 2) {
        if (!(dword_7A5D90[player] & 4)) {
            HudList *list = &dword_7A5940[player];

            dword_7A5D90[player] |= 4;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, 5981);
            sub_147200(list, 6106, 1, 18);
            sub_147330(list, player);
        }
    }
}

void sub_14E490(int player)
{
    if (player >= 0 && dword_79094C == 2) {
        if (!(dword_7A5D90[player] & 0x20)) {
            HudList *list = &dword_7A5940[player];

            dword_7A5D90[player] |= 0x20;
            sub_147120(list);
            HUD_LIST_PLACE(list, player);
            hudListTitle(list, 5931);
            sub_147200(list, 6111, 4, 18);
            sub_147200(list, 6112, 27, 18);
            sub_147330(list, player);
        }
    }
}

void sub_14EF40(int player, int title)
{
    if (player >= 0 && !sub_64D40()) {
        HudList *list = &dword_7A5940[player];
        float y = (dword_4E68F8 * 42.0f) * 3.0f;
        Prop *mount = sub_248910(g_players[player].prop);
        if (mount) {
            MountedGun *gun = mount->mount;
            if (!(dword_7A5D90[player] & 0x4000)) {
                dword_7A5D90[player] |= 0x4000;
                sub_147120(list);
                sub_147180(list, dword_7E71C8->x0 + dword_7A6140, (int)y, 200, player);
                hudListTitle(list, title);
                sub_147200(list, 5650, 26, 18);
                sub_147200(list, 5651, 24, 18);
                if (!(gun->flags & 1))
                    sub_147200(list, 5719, 21, 18);
                sub_147200(list, 5717, 20, 18);
                hudListLine(list, 5659);
                sub_147330(list, player);
            }
        }
    }
}

/* the HUD of the current player */
void sub_14F0B0(void)
{
    Hud  *hud;
    Chr  *chr;
    float alpha;
    int   y;

    if (dword_7B0C7C->controller < 0)
        return;
    hud = &g_huds[dword_7B0C7C->controller];
    chr = dword_7B0C7C->prop->chr;
    if (dword_7490EC != 0.0f) {
        letterboxDraw();
        sub_14AC80(0);
        return;
    }
    if (g_gameFlags & 0x40000000) {
        sub_1391A0();
        sub_14AC80(1);
        return;
    }
    if (dword_7DE30C == 4 || dword_7DE30C == 6 || !dword_4D1934 || sub_C63D0() == 9 || hud->weapon == -1)
        return;
    stateSet(32, 0);
    textSetFont(sub_1CDAE0() < 3 ? 11 : 9);
    sub_19650(12);
    sub_19D70(1);
    if (S32(hud, 0x20)) {
        if (S32(hud, 0x20) > S32(hud, 0x1C))
            S32(hud, 0x1C) = S32(hud, 0x20);
    } else {
        F32(hud, 0x0C) = dword_7B0C7C->prop->health;
        S32(hud, 0x1C) = 0;
    }
    sub_14AF00();
    sub_139010();
    sub_14AF00();
    if (g_gameFlags & 0x40)
        sub_1476F0(dword_7B0C7C->controller);
    if (hud->weapon == 11)
        sub_14AC80(1);
    if (!sub_2E4B80(dword_7B0C7C->controller) && hud->weapon != 11) {
        y = dword_7E71C8->y0 + dword_7A6144;
        alpha = sub_12C7B0();
        sub_13BE30(hud);
        sub_19D70(1);
        sub_14D3A0();
        sub_19D70(1);
        sub_14CC80(hud);
        sub_14AC80(0);
        sub_19D70(1);
        if (hud->weapon == 31)
            sub_14D980();
        if (byte_7DE456 == 9) {
            float level = dword_7B0C7C->prop->chr->unkA88;
            float x0 = (float)SCREEN_MIDDLE() - dword_4E68F4 * 50.0f;
            float x1 = dword_4E68F4 * 50.0f + (float)SCREEN_MIDDLE();
            if (sub_1CDAE0() > 1) {
                float top = (float)(dword_7E71C8->y0 + dword_7A6144);
                sub_130700(x0, top, x1, dword_4E68F8 * 40.0f + top, level, -1.0f, -1.0f, alpha, 0, 0, 233, 0);
            } else {
                float bottom = (float)(dword_7E71C8->y1 - dword_7A614C);
                sub_130700(x0, bottom - dword_4E68F8 * 40.0f, x1, bottom, level, -1.0f, -1.0f, 1.0f, 0, 0, 233, 0);
            }
        }
        if (chr->hits.timer > 0.0f && sub_1CDAE0() <= 2) {
            int   minutes = (int)(chr->hits.timer * 0.016666668f);
            char *text = strFormat("%d:%02d", minutes, (int)chr->hits.timer % 60);
            float level = CLAMP_UNIT(120.0f / chr->hits.timer);
            float top = (float)(dword_7E71C8->y0 + dword_7A6144);
            float x0 = (float)SCREEN_MIDDLE() - dword_4E68F4 * 50.0f;
            float x1 = (float)SCREEN_MIDDLE() + dword_4E68F4 * 50.0f;

            sub_130700(x0, top, x1, dword_4E68F8 * 40.0f + top, level,
                       -1.0f, -1.0f, alpha, 0, text, 223, 0);
            if (!dword_749100)
                dword_749100 = sub_21780(3390);
        } else if (dword_749100) {
            sub_45460(dword_749100);
            dword_749100 = 0;
        }
        if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
            if (sub_2305B0() >= 0)
                clockLine(&y, 0, alpha);
            else if (sub_230630() >= 0)
                sub_12ED10(&y, 1, alpha);
        }
        if (byte_7DE455 == 10 && dword_79094C == 100 && dword_7B0C7C->state != 0x80 && sub_338400()) {
            int at = y;
            sub_12E9F0(chr, &at, (int)(((float)(dword_7E71C8->x1 - dword_7E71C8->x0 - dword_7A6148 - dword_7A6140) - dword_4E68F4 * 64.0f) * 0.5f), alpha);
        } else if (sub_65210() && dword_7B0C7C->state != 0x80) {
            int slide = hud->unk0024;           /* how far the line has come in (guess) */
            int whole = (int)(dword_4E68F4 * 68.0f);
            int shift;
            float part = 0.0f;

            if (slide && !dword_7DE474 && byte_7DE455 != 1 && byte_7DE456 != 12) {
                if (slide < 32) {
                    shift = whole * slide / 32;
                    part = (float)slide * 0.03125f;
                } else if (slide >= hud->unk0028 - 32) {
                    shift = (hud->unk0028 - slide) * whole / 32;
                    part = (float)(hud->unk0028 - slide) * 0.03125f;
                } else {
                    shift = whole;
                    part = 1.0f;
                }
            } else
                shift = 0;
            if (shift > 0) {
                int at = y;

                sub_12E9F0(chr, &at, shift - whole, part * alpha);
            }
            switch (byte_7DE455) {
            case 1:
            case 3:
                sub_12EAB0(&y, chr, shift, alpha);
                break;
            case 6:
                sub_12E9F0(chr, &y, shift, alpha);
                break;
            default:
                if (dword_7DE474)
                    sub_12EBA0(chr, &y, shift, alpha);
                else
                    sub_12EC20(chr, &y, shift, alpha);
                break;
            }
        }
        if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000))
            sub_12ECA0(&y, alpha);
        if (g_gameFlags & 0x40) {
            if (dword_7DE470 == 17) {
                sub_12EF00(&y, alpha);
                sub_12EFF0(&y, alpha);
                sub_12F230(sub_12CC30((int)(alpha * 48.0f)));
            }
            sub_12EDE0(&y, alpha);
            sub_130D20();
        }
        y = MAX(dword_7E71C8->y0 + dword_7A6144, y - (int)(dword_4E68F8 * 6.0f));
        if (g_gameFlags & 0x40000)
            sub_12F670(alpha, &y);
        if (byte_7DE455 == 2 || byte_7DE455 == 6 || byte_7DE455 == 7 || byte_7DE455 == 3 || (byte_7DE455 == 9 && byte_7DE456 == 4))
            sub_12DBA0(&y);
        sub_14B930(y, alpha);
        if (dword_7B0C7C->state != 0x10) {
            if ((g_gameFlags & 2) && dword_7B0C7C->state != 0x80)
                sub_133AB0();
            sub_19D70(1);
            if (hud->weapon != 10 && hud->weapon != 11 && dword_7B0C7C->state != 0x400 && dword_7B0C7C->state != 0x40 && dword_7B0C7C->state != 0x20) {
                if (dword_7B0C7C->gun[2].state) {
                    if (dword_7B0C7C->gun[2].state != 3)
                        sub_1334D0(chr, 0, &dword_7B0C7C->gun[2], &dword_7B0C7C->unkD0C, 2);
                    else
                        ++*(char *)&hud->unk174C;
                }
                if (!sub_1B6740(&dword_7B0C7C->gun[1])) {
                    if (sub_1B6C50(&dword_7B0C7C->gun[0], &chr->gun[0]))
                        sub_1334D0(chr, 0, &dword_7B0C7C->gun[0], &chr->gun[0], 0);
                    if (!(dword_7B0C7C->flags & 0x4000) && dword_7B0C7C->gun[1].state && dword_7B0C7C->gun[1].state != 3)
                        sub_1334D0(chr, 0, &dword_7B0C7C->gun[1], &chr->gun[1], 1);
                }
            } else if (dword_79094C != 100) {
                struct Unit *unit;
                if (dword_7B0C7C->state == 0x400) {
                    struct Unit **p = sub_17A190(chr);
                    unit = 0;
                    if (p)
                        unit = *p;
                } else
                    unit = (struct Unit *)chr->unkC14->data;
                if (unit)
                    sub_1334D0(0, unit, 0, unit->gun, 1);
            }
            if (dword_7B0C7C->state == 0x400)
                sub_14D6E0();
            if (byte_7DE455 == 10 || (g_gameFlags & 0x40))
                sub_1409C0();
        }
        if (!(byte_7DE455 == 3 || byte_7DE455 == 7 || ((g_gameFlags & 0x40) && sub_22DE90())
              || (byte_7DE455 == 10 && (dword_79094C == 26 || dword_79094C == 17))))
            hud->unk0004[1] &= ~2;
        else if (sub_143D20(hud))
            hud->unk0004[1] |= 2;
        else
            hud->unk0004[1] &= ~2;
        if (dword_7B0C7C->target && dword_7B0C7C->target->kind == 0x20000) {
            KeyedProp *keyed = (KeyedProp *)dword_7B0C7C->target->data;
            int        held = 0;
            int        text = sub_12D070(keyed);
            float      seconds = sub_12D0F0(keyed, &held);
            if ((keyed->mode == 4 || (keyed->on && (keyed->flags & 0x20000)) || (!keyed->on && (keyed->flags & 0x10000))) && held) {
                float level = CLAMP_UNIT(chr->unk9E0 / seconds);
                float x0 = (float)SCREEN_MIDDLE() - WIDE() * dword_4E68F4 * 50.0f;
                float x1 = (float)SCREEN_MIDDLE() + WIDE() * dword_4E68F4 * 50.0f;
                float y0 = (float)SCREEN_CENTRE();
                float y1 = dword_4E68F8 * 40.0f + (float)SCREEN_CENTRE();
                sub_19D70(1);
                sub_130700(x0, y0, x1, y1, level, -1.0f, -1.0f, alpha, 0, sub_3D7B0(text), 234, 0);
                dword_7B0C7C->target = 0;
            }
        }
    }
    if (sub_64D40() && dword_7DE470 != 6 && dword_7DE470 != 7 && dword_7DE470 != 8) {
        dword_749104 = (dword_749104 + dword_4E7944) % dword_4E8CEC;
        if (dword_749104 < dword_4E8CEC / 2) {
            float x = (float)(dword_7E71C8->x0 + dword_7A6140);
            float bottom = (float)(dword_7E71C8->y1 - dword_7A614C) - dword_4E68F8 * 50.0f;
            int   font = textSetFont(9);
            sub_41E30(x, bottom, sub_3D7B0(5731), 0x7F7F7F7F, 0x4040407F);
            textSetFont(font);
        }
    }
    switch (dword_79094C) {
    case 100:
        if (byte_7DE455 == 10)
            sub_1392C0();
        sub_1476F0(dword_7B0C7C->controller);
        break;
    case 22: {
        float level = sub_20C8D0();
        if (level > 0.0f) {
            float top = (float)(dword_7E71C8->y0 + dword_7A6144);
            float x0 = (float)SCREEN_MIDDLE() - dword_4E68F4 * 50.0f;
            float x1 = (float)SCREEN_MIDDLE() + dword_4E68F4 * 50.0f;

            sub_130700(x0, top, x1, dword_4E68F8 * 40.0f + top, level,
                       -1.0f, -1.0f, sub_12C7B0(), 0, 0, 223, 0);
        }
        break;
    }
    case 17:
        sub_1446E0();
        break;
    }
    sub_34BAE0();
    sub_13C060();
    if (g_gameFlags & 0x40)
        sub_13D4C0();
    sub_13C560();
    sub_13C290();
    if (hud->raised)
        sub_141E30();
    stateSet(32, 1);
}

void sub_14FF20(void) { sub_14F0B0(); }

/* numbers that stand in the level (guess: the distances of a shooting range), 20 bytes */
typedef struct RangeMark {
    short number;               /* 0x00 below 0: in another colour */
    Vec3  pos;                  /* 0x04 */
    int   unk10;
} RangeMark;
extern RangeMark dword_4E7408[7];

/* what is seen through the camera 'TGTC': the marks, and which button goes on while a character plays animation 37 */
static void sub_144F40(void)
{
    int left = dword_7A6140 + dword_7E71C8->x0 + 10;
    int i;

    if (dword_7B0C7C->view->cameraDef != sub_C6100('TGTC'))
        return;
    for (i = 0; i < 7; i++) {
        Vec3 pos;
        Vec4 seen;

        pos.x = dword_4E7408[i].pos.x;
        pos.y = dword_4E7408[i].pos.y;
        pos.z = dword_4E7408[i].pos.z;
        sub_389B0(1);
        matTransformPoint(dword_7B0CC0->mtx208, &pos);
        matTransformPoint4(dword_7B0CC0->mtx204, &pos, &seen);
        if (seen.z > 0.0f - seen.w && seen.w > seen.z) {
            float sx = 1.0f / seen.w * seen.x, sy = 1.0f / seen.w * seen.y;
            int   x = (int)(sx * dword_7E71C8->halfWidth + dword_7E71C8->cx);
            int   y = (int)(dword_7E71C8->cy - sy * dword_7E71C8->halfHeight);
            float depth = 1.0f / seen.w * seen.z;
            int   width, height;

            sub_19D70(1);
            textSetFont(17);
            textSizeInt(&width, &height, strFormat("%d", dword_4E7408[i].number));
            x += -(width / 2);
            y += -(height / 2);
            if (x > dword_7E71C8->x0 && x < dword_7E71C8->x1 && y > dword_7E71C8->y0 && y < dword_7E71C8->y1 && depth < 1.0f) {
                unsigned int colour = dword_4E7408[i].number >= 0 ? 0x40696964 : 0x7F0F0F64;

                sub_41E30((float)x, (float)y, strFormat("%d", dword_4E7408[i].number), colour, 80);
            }
        }
        sub_389B0(0);
    }
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        if (dword_7A3580[i]->state == 8 && !modelIsPlaying(dword_7A3580[i]->prop, 37)) {
            char  text[256];
            char *line;
            int   y;
            float wave, atX, atY;

            textSetFont(dword_4E7278);
            line = sub_3D7B0(1761);
            y = (int)((dword_7E71C8->y1 - dword_7A614C) - flt_7E7264 * 1.1f);
            sub_42D10(16, text);
            wave = (SINE(dword_7DE318 * 0.4f) + 1.0f) * 0.5f;
            wave *= 2.0f;
            atX = (float)left;
            atY = (float)y;
            sub_41DC0(atX, atY, text, 128);
            sub_41DC0(atX - wave, atY - wave, text, 0x64646480);
            strcpy(text, line);
            sub_41E30((float)(left + 25), (float)y, text, 0x64646480, 0x1E1E1E80);
            break;
        }
    }
}

/* a bar in its frame, with a title over it. bar: how much is full, start: where it begins, both 0-1 */
static void sub_1452F0(float x0, float y0, float x1, float y1, float bar, float start, float alpha, int colour, char *label)
{
    float sx = dword_4E68F4, sy = dword_4E68F8;
    int   texture = texGetId(219);
    int   width = TEXTURE(texture).width * 2;
    int   height = TEXTURE(texture).height;
    float left = width * sx + x0;
    float right = x1 - width * sx;
    float top = y0 - sy * 6.0f;
    float top2 = (height - 6.0f) * sy + y0;
    float bottom2 = y1 - (height - 6.0f) * sy;
    float bottom = sy * 6.0f + y1;
    unsigned int a = (unsigned int)(alpha * 64.0f);
    unsigned int frame = a << 24;

    sub_1ED50(texture);
    sub_1BA70(x0, top, left, top2, width << 4, 0, 0, height << 4, frame, frame, frame, frame);
    sub_1BA70(x1, top, right, top2, width << 4, 0, 0, height << 4, frame, frame, frame, frame);
    sub_1BA70(x0, bottom, left, bottom2, width << 4, 0, 0, height << 4, frame, frame, frame, frame);
    sub_1BA70(x1, bottom, right, bottom2, width << 4, 0, 0, height << 4, frame, frame, frame, frame);
    sub_12FF90(x0, y0, x1, y1, bar, -1.0f, -1.0f, start, alpha, colour, 1, 0);
    if (label) {
        int   font = textSetFont(2);
        float x = (x0 + x1 - textWidth(label)) * 0.5f;
        float y = top2 - textHeight(label);

        sub_40A40(label, right - left, 0, 1);
        sub_41E30(x, y, label, ((unsigned int)(alpha * 96.0f) & 0xFF) | 0x7F7F7F00, a & 0xFF);
        textSetScale(1.0f, 1.0f, 1.0f);
        textSetFont(font);
    }
}


/* the bar of a gun or vehicle that is aimed with (guess): how far it is turned, or raised */
void sub_145580(void)
{
    float x0 = SCREEN_MIDDLE() - dword_4E68F4 * 104.0f;
    float scale = splitScale();
    float y0 = (dword_7E71C8->y1 - dword_7A614C) - dword_4E68F8 * scale * 45.0f;
    float x1 = SCREEN_MIDDLE() + dword_4E68F4 * 104.0f;
    float y1 = (float)(dword_7E71C8->y1 - dword_7A614C);
    int   kind;
    float turn, raise;
    char  text[256];

    sub_22B410(&kind, &turn, &raise);
    sub_19D70(1);
    sub_42D10(128, text);
    if (kind == 1) {
        float part = CLAMP_UNIT((SINE(raise * 0.017453292f) + 1.0f) * 0.5f);

        strcat(text, strFormat(" %s", sub_3D7B0(5724)));
        sub_1452F0(x0, y0, x1, y1, part, 0.0f, 1.0f, 0x6000207F, text);
    }
    if (kind == 2) {
        float part = MAX(-0.5f, MIN(SINE((0.0f - turn) * 0.017453292f) * 0.5f, 0.5f));

        strcat(text, strFormat(" %s", sub_3D7B0(5652)));
        sub_1452F0(x0, y0, x1, y1, part, 0.5f, 1.0f, 0x607F4000, text);
    }
    sub_144F40();
}


/* the view of a gun or camera that is worked from afar (guess): the sight, a frame with dark edges and lines over the picture, what it is called, and
   its state or how fast it turns with the levels of two needles */
void sub_14BFF0(Hud *hud)
{
    Chr  *chr = dword_7B0C7C->prop->chr;
    Unit *unit = 0;
    Prop *seat;
    char *text;
    int   edge, edgeY, left, right, top, bottom, textY;
    int   i, k;

    if (chr->unkC14)
        unit = chr->unkC14->unit;
    if (!dword_7B0C7C->unkF5C && chr->unkC14 && !chr->unkC14->modelNum) {
        int x = dword_7E71C8->x0 + (dword_7E71C8->halfWidth - (int)((int)(dword_7E71C8->halfWidth * -0.8f) * dword_7B0C7C->unkF6C));
        int y = dword_7E71C8->y0 - (int)((int)(dword_7E71C8->halfHeight * -0.8f) * dword_7B0C7C->unkF70) + dword_7E71C8->halfHeight;
        float size = 15.0f;
        int texture = texGetId(281);

        sub_19D70(2);
        sub_1ED50(texture);
        sub_1F090((int)((float)x - size * dword_4E68F4), (int)((float)y - size * dword_4E68F8), (int)(size * dword_4E68F4 + (float)x),
                  (int)(size * dword_4E68F8 + (float)y), 0, 0, TEXTURE(texture).width * 16, TEXTURE(texture).height * 16, 0x144B1464);
    } else if (chr->unkC14 && chr->unkC14->modelNum && unit && (unit->flags & 1) && (unit->flags & 4)) {
        int   x = dword_7E71C8->halfWidth + dword_7E71C8->x0;
        int   y = dword_7E71C8->halfHeight + dword_7E71C8->y0;
        float scaleX = (float)dword_7E71C8->width / dword_4E8CF0 * dword_4E68F4;
        float scaleY = (float)dword_7E71C8->height / dword_4E8CF4 * dword_4E68F8;
        int   texture = texGetId(278);
        int   width = TEXTURE(texture).width;
        int   height = TEXTURE(texture).height;
        float halfWidth = width * scaleX * 0.25f;
        float halfHeight = height * scaleY * 0.25f;

        sub_19D70(2);
        sub_1ED50(texture);
        sub_1B7B0((float)x - halfWidth, (float)y - halfHeight, (float)x + halfWidth, (float)y + halfHeight, 0, 0, width * 16, height * 16, 0x144B1464);
    }
    seat = chr->unkC14;
    if (!seat)
        return;
    unit = seat->unit;
    edge = (int)(sub_1CDAE0() > 1 ? 0.0f : dword_7E71C8->width * 0.03f);
    edgeY = (int)(sub_1CDAE0() > 1 ? 0.0f : dword_7E71C8->height * 0.15f);
    top = dword_7E71C8->y0 + edgeY;
    bottom = dword_7E71C8->y1 - edgeY;
    left = dword_7E71C8->x0 + edge;
    right = dword_7E71C8->x1 - edge;
    textY = (int)(sub_1CDAE0() > 2 ? (float)(dword_7E71C8->y0 + dword_7A6144) + dword_4E68F8 * 16.0f
                                   : (float)(dword_7E71C8->y1 - dword_7A614C) - dword_4E68F8 * 31.0f);
    sub_19D70(1);
    if (unit->state == 1) {
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0x1E1E1E64);
        sub_134DC0();
    }
    if (edge > 0 && edgeY > 0) {
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, top + 1, 127);
        sub_1EFB0(dword_7E71C8->x0, bottom, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 127);
        sub_1EFB0(dword_7E71C8->x0, top, left + 1, bottom + 1, 127);
        sub_1EFB0(right, top, dword_7E71C8->x1 + 1, bottom + 1, 127);
        sub_1EFB0(left, top, right + 1, bottom + 1, 0x1E3C1E28);
    }
    if (sub_242EE0(seat))
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 30);
    for (i = top; i < bottom; i += 3)
        sub_1EFB0(left, i, right + 1, i + 1, 10);
    textSetFont(sub_1CDAE0() <= 2 ? 7 : 3);
    if (edge > 0 && edgeY > 0) {
        int   texture = texGetId(283);
        int   u, v;
        char *name;

        sub_1ED50(texture);
        u = TEXTURE(texture).width * 16;
        v = TEXTURE(texture).height * 16;
        sub_1F090(left - 2, top - 2, left + 40, top + 40, 0, 0, u, v, 127);
        sub_1F090(right - 38, top - 2, right + 2, top + 40, u, 0, 0, v, 127);
        sub_1F090(left - 2, bottom - 40, left + 40, bottom + 2, 0, v - 16, u, 0, 127);
        sub_1F090(right - 38, bottom - 40, right + 2, bottom + 2, u, v - 16, 0, 0, 127);
        name = sub_3D7B0(unit->unk14);
        sub_41DC0((float)(right - 20) - textWidth(name), (float)(top + 10), name, 0x144B1464);
    }
    if (sub_242EE0(seat))
        text = sub_3D7B0(5628);
    else if (unit->state == 1)
        text = sub_3D7B0(5629);
    else if (!seat->modelNum)
        text = strFormat("%.1f", absf(seat->unk0B4) * 300.0f);
    else
        text = 0;
    if (text)
        sub_41DC0((float)(right - 25) - textWidth(text), (float)textY, text, 0x144B1464);
    if (!seat->modelNum) {
        int y = (int)(dword_4E68F8 * 15.0f + (float)top);

        for (i = 0; i < 2; i++) {
            int lit = (int)(hud->needle[i] * 10.0f);
            int x = left + 25;

            for (k = 0; k < 10; k++) {
                sub_1EFB0(x, y, (int)(dword_4E68F4 * 10.0f + (float)x), (int)(dword_4E68F8 * 10.0f + (float)y), k <= lit ? 0x144B1464 : 0x280064);
                x = (int)(dword_4E68F4 * 15.0f + (float)x);
            }
            y = (int)(dword_4E68F8 * 15.0f + (float)y);
        }
    } else if (!(unit->flags & 4) && unit->state != 1 && !sub_242EE0(seat)) {
        int   texture = texGetId(3);
        char *hint = sub_3D7B0(5630);
        int   x = (int)((dword_7E71C8->x1 - dword_7A6148) - dword_4E68F4 * 20.0f - textWidth(hint));
        int   x1 = (int)((float)x - dword_4E68F4 * 10.0f);
        int   x0 = (int)((float)x1 - dword_4E68F4 * 10.0f);
        int   y0 = (int)(sub_1CDAE0() > 2 ? (float)(dword_7E71C8->y0 + dword_7A6144) + dword_4E68F8 * 17.0f
                                          : (float)(dword_7E71C8->y1 - dword_7A614C) - dword_4E68F8 * 23.0f);
        int   y1 = (int)(dword_4E68F8 * 10.0f + (float)y0);
        unsigned int colour = (dword_7DE318 % 60 < 30 ? 127 : 0) | 0x7F000000;

        sub_41DC0((float)x, (float)textY, hint, 0x144B1464);
        sub_1ED50(texture);
        sub_1F090(x0, y0, x1, y1, 0, 0, TEXTURE(texture).width * 16, TEXTURE(texture).height * 16, colour);
    }
    sub_135620();
}
