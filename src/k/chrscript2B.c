/* 0x2B02A0 - 0x2BA085, scripts of characters, and the pick-ups and dropped things they go to */
#include "../j/chrscript.h"
#include "model.h"
#include "profile.h"
#include "sqrt.h"
#include "effects.h"
#include "rooms.h"
#include "net.h"
#include "weapons.h"
#include "random.h"
#include <string.h>
#include <float.h>
#include <math.h>
#include "cpu.h"
#include "maths.h"
#include "menu.h"
#include "physics.h"
#include "system.h"
#include "actors.h"
#include "game.h"
#include "level.h"
#include "scenes.h"
#include "paths.h"
#include "spawn.h"
#include "matchvars.h"
#include "drawcalls.h"
#include "netcalls.h"
#include "worldcalls.h"


int  sub_2B25E0(Prop *prop);
void *sub_2B2330(Prop *prop);
Prop *sub_35DE70();                    /* called with a character here, without arguments in src/b/game.c */
Chr *sub_2B9E50(void);
int  sub_C63E0(PlayerView *view);
int  sub_6A8B0(int range, Vec3 *pos);
int  sub_2B0320(Prop *prop);


/* animations to choose from at random, and the lists for one kind of character: to start with, at the right distance, too far away, too near (guesses). By ChrType.unk13 */
typedef struct AnimChoice { unsigned int count; int anims[14]; } AnimChoice;
typedef struct MoveAnims { AnimChoice start, middle, forward, back, unk0F0; } MoveAnims;
extern MoveAnims unk_520D68[3];

void sub_16E880(int body, unsigned char kind);
void sub_22AAA0(void);
int  sub_1B6890(Chr *chr, int item);
int  sub_35C7A0(Prop *entity, int value);
int  sub_1607D0(Prop *obj);
int  sub_61450(int anim, unsigned short flags);
void sub_C0F20(Prop *prop);

/* an endless list of weapons: a guess */
typedef struct WeaponRing {
    int   count;
    int   items[13];            /* 0x04 */
    int   time;                 /* 0x38 tick */
    int   current;              /* 0x3C */
} WeaponRing;
ASSERT_SIZE(WeaponRing, 64);

void sub_271910(void);
void sub_274650(void);

extern int dword_520B48[6][6];      /* path nodes of walks, a row for each, -1 ends it */
extern int dword_520BD8[6];         /* path nodes to start from */
extern int dword_520BF0[24];        /* path nodes to go to, one at a time */
extern int dword_520C50[4];         /* animations */
extern int dword_520C60[4][10];     /* path nodes of a round walk, a row for each character */
extern int dword_520A48[16][4];     /* animations of a guard by size of the weapon, 0 to 3: a guess */
extern WeaponRing dword_78AF00[6];
extern Prop *dword_7A2B20[20];
extern int dword_75F5F8[30];        /* path nodes of dropped things */
extern Prop *dword_75F670[30];      /* and their props */
extern int dword_75F6E8;            /* how many */
void sub_274620(void);
/* part of a table of 36-byte records, by weapon: 0, 1 and 2 are kinds of reach. A guess */
extern int dword_520D00[4];          /* path nodes to appear at */
extern int dword_520D10[4];          /* path nodes to go to */
void sub_2B3E90(Chr *chr, Prop *prop);

void sub_274590(void);
void sub_274210(void);
void sub_27C4A0(void);
void sub_243370(Damage *hit);

extern int dword_7A3604, dword_7A2B70[4];

void sub_9DB10(int node, int *nodes, int *numNodes, int *links, int *numLinks, int max, int without);
int  sub_6C610(Chr *a);
int  sub_6A9F0(int room);
int *sub_1B5660(WeaponDef *def, int mode);
int  sub_1B6A00(void *);
void sub_159F20(Prop *prop);
void paneBroken(Prop *prop);
void sub_1BACA0(Chr *chr);
int  sub_1BF000(Chr *chr);
#include "hits.h"
#include "chrcalls.h"
#include "racestate.h"
#include "animcalls.h"
#include "loading.h"
#include "nearby.h"
#include "propcalls.h"
#define SQ(x) ((x) * (x))

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline void playIfNot(Prop *prop, int anim, float blend, float speed)
{
    if (!modelIsPlaying(prop, anim))
        sub_5F460(prop, anim, blend, speed);
}

static __forceinline void askState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

static __forceinline void soundAt(int id, Vec3 *pos)
{
    SoundRequest s;
    sub_45390(&s);
    s.hasPos = 1;
    s.id = id;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
}

/* once its animation has flag 0x100 */
static __forceinline void lowerWeapon(Prop *prop, Chr *chr)
{
    if (g_animFlags[g_animIndex[prop->obj->slot[0].anim]] & 0x100) {
        chr->flags28 &= ~0x40000;
        if (U8(prop->obj, 0xD0) & 1)
            sub_5C1C0(prop->obj, 2, 0.4f);
    }
}

int sub_2AEFB0(int a, int b)
{
    return dword_520A48[b][a];
}

/* which of the four sets of animations: by the weapon */
static __forceinline int weaponSet(Chr *chr)
{
    int set = 0;
    if (chr->gun[1].prop && chr->gun[0].prop)
        set = 3;
    else if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1)
        set = 1;
    else if (chr->unk094 == 14 || chr->unk094 == 53 || chr->unk094 == 15)
        set = 2;
    return set;
}

/* rows of dword_520A48; the names are guesses from the states that use them */
enum { GUARD_STAND, GUARD_CROUCH_END, GUARD_CROUCH_START, GUARD_CROUCH_SHOOT, GUARD_CROUCH, GUARD_SHOOT, GUARD_SHOOT2, GUARD_BACK, GUARD_BACK_END, GUARD_BACK_START, GUARD_RUN_START, GUARD_RUN, GUARD_RUN_END, GUARD_SIDE, GUARD_SIDE2, GUARD_NEAR };
#define GUARD_ANIM(row) dword_520A48[GUARD_##row][weapon]

static __forceinline float animLength(Prop *prop)
{
    AnimHeader *header = g_animHeaders[g_animIndex[prop->obj->slot[0].anim]];
    return header ? header->numFrames : 0.0f;
}

static __forceinline void burstTime(Prop *prop, Chr *chr)
{
    chr->unkAA0 = randomRange(0.33f, animLength(prop) * 1.4f);
    if (byte_7DE457 == 0)
        chr->unkAA0 *= 1.25f;
}

/* back to shooting */
static __forceinline void toShoot(Chr *chr)
{
    scriptSetState(chr, 1);
    chr->unk9DC = 0;
}

/* a guard in the open. States: 0 begin, 1 shoots, 2 runs nearer, 3 goes back, 4 to one side, 5 crouches, 6 goes to its node, 7 waits there, 8 one animation, 9 hits with the weapon,
   10 has lost sight of its target (unk9DC: the state before), 11 waits for one that is not a player. Meanings are guesses.
   A function of its own, written into the one below: total gets its place only behind scriptUpdate, so the compiler keeps the flags read there */
static __forceinline void guardStates(Prop *prop, Chr *chr, int seen)
{
    int total = 0;
    int weapon = weaponSet(chr);
    Prop *at;
    if ((chr->def->flags & 0x800000) && chr->target && chr->target->player && chr->state != 11) {
        scriptSetState(chr, 11);
        return;
    }
    chr->flags2C |= 0x400;
    if (!seen && chr->state != 10 && chr->state != 6 && chr->state != 7 && chr->state != 5) {
        chr->unk9DC = chr->state;
        scriptWait(chr, 1.0f);
        scriptSetState(chr, 10);
    }
    sub_15D470(prop);
    at = chrIsGone(chr) ? chr->prop : chr->target;
    chr->unk030.x = at->pos.x;
    chr->unk030.y = at->pos.y;
    chr->unk030.z = at->pos.z;
    if (chr->state != 6 && (sub_2663D0(prop) || sub_2A5C30(prop)))
        return;
    if (chr->target->chr->flags24 & 8) {
        sub_17570(chr, 16);
        return;
    }
    if (chr->index == dword_7A3500 && chr->def->findTarget) {
        Prop *target = chr->def->findTarget(prop);
        if (target)
            chr->target = target;
    }
    switch (chr->state) {
    case 0:
        chr->unkB30 = 0.0f;
        scriptSetState(chr, 1);
        chr->unk9DC = 0;
        break;
    case 1: {
        int others;
        if (!modelIsPlaying(prop, GUARD_ANIM(STAND)) && !modelIsPlaying(prop, GUARD_ANIM(SHOOT)) && !modelIsPlaying(prop, GUARD_ANIM(SHOOT2))) {
            sub_5F460(prop, GUARD_ANIM(SHOOT), 0.2f, 1.0f);
            chr->unk9DC = 0;
            if (weapon == 1) {
                chr->unkB34 = 0.0f;
                burstTime(prop, chr);
            }
        } else if (weapon == 1 && chr->unkB34 > chr->unkAA0 && modelIsPlaying(prop, 1552)) {
            sub_5F460(prop, GUARD_ANIM(SHOOT), 0.0f, 1.0f);
            chr->unk9DC++;
            chr->unkB34 = 0.0f;
            if (chr->unk9DC >= 6)
                chr->unkAA0 = FLT_MAX;
            else
                burstTime(prop, chr);
        } else if (sub_59DD0(prop->obj)) {
            others = sub_25F370(chr->def->type, &total);
            if (seen && animLength(prop) < chr->unkB4C - syncRand() * 2.3283064e-10f && chr->unk9DC < 6) {
                if ((chr->unk094 == 29 || chr->unk094 == 30) && (modelIsPlaying(prop, GUARD_ANIM(SHOOT)) || modelIsPlaying(prop, GUARD_ANIM(SHOOT2)))) {
                    chr->unkB30 = 0.0f;
                    chr->unkBB0 = 0;
                }
                if (chr->unkB30 > sub_15A2D0(prop) && sub_15B670(prop)) {
                    if (!(syncRand() & 1))
                        sub_5F460(prop, GUARD_ANIM(SHOOT), 0.0f, 1.0f);
                    else
                        sub_5F460(prop, GUARD_ANIM(SHOOT2), 0.0f, 1.0f);
                    if (weapon == 1) {
                        chr->unk9DC++;
                        chr->unkB34 = 0.0f;
                        burstTime(prop, chr);
                    }
                    break;
                }
            }
            if (!modelIsPlaying(prop, GUARD_ANIM(STAND))) {
                sub_5F460(prop, GUARD_ANIM(STAND), 0.33f, 1.0f);
                chr->unkAA0 = 100.0f;
            } else if (chr->unkAF4 < 4.0f) {
                scriptWait(chr, 1.0f);
                scriptSetState(chr, 9);
                break;
            } else if ((chr->def->flags58 & 2) && !(chr->flags2C & 0x2000) && chr->unkB44 > 2.0f && total == 1 && chr->def->unk50 != -1) {
                scriptSetState(chr, 6);
                break;
            } else if ((chr->def->flags58 & 4) && chr->unkAF4 < 900.0f && chr->unkAF4 > 16.0f && total > 1 && (total - others == 1 || others == 1)) {
                sub_17570(chr, 0x2000000);
                break;
            } else if (chr->unkAF4 < 36.0f) {
                scriptWait(chr, 1.0f);
                scriptSetState(chr, 3);
                break;
            } else {
                int next = (int)(randomFloat() * 6.0f + 0.5f);
                if (chr->unkAF4 > 256.0f && next > 1) {
                    scriptSetState(chr, 2);
                    break;
                }
                switch (next) {
                case 0:
                case 1:
                    scriptSetState(chr, 2);
                    break;
                case 2:
                case 3:
                case 4:
                    scriptSetState(chr, 4);
                    break;
                case 5:
                    if (weapon == 2)
                        scriptSetState(chr, 4);
                    else {
                        scriptWait(chr, 2.5f);
                        scriptSetState(chr, 5);
                    }
                    break;
                }
            }
        }
        sub_15CD00(prop);
        break;
    }
    case 2:
        if (!modelIsPlaying(prop, GUARD_ANIM(RUN_START)) && !modelIsPlaying(prop, GUARD_ANIM(RUN)) && !modelIsPlaying(prop, GUARD_ANIM(RUN_END))) {
            if (chr->unkAF4 < 36.0f) {
                sub_5F460(prop, GUARD_ANIM(STAND), 0.0f, 1.0f);
                toShoot(chr);
                return;
            }
            sub_5F460(prop, GUARD_ANIM(RUN_START), 0.0f, 1.0f);
        } else if (sub_59DB0(prop, GUARD_ANIM(RUN_START)))
            sub_5F460(prop, GUARD_ANIM(RUN), 0.0f, 1.1f);
        else if (sub_59DB0(prop, GUARD_ANIM(RUN_END))) {
            toShoot(chr);
            return;
        }
        if (sub_59DB0(prop, GUARD_ANIM(RUN)) && (chr->unkAF4 < 36.0f || syncRand() % 3 == 1))
            sub_5F460(prop, GUARD_ANIM(RUN_END), 0.0f, 1.0f);
        sub_15CD00(prop);
        break;
    case 5:
        if ((sub_59DB0(prop, GUARD_ANIM(CROUCH)) || sub_59DB0(prop, GUARD_ANIM(CROUCH_SHOOT))) && chr->unkB30 > chr->unk9E0)
            sub_5F460(prop, GUARD_ANIM(CROUCH_END), 0.0f, 1.0f);
        if (!modelIsPlaying(prop, GUARD_ANIM(CROUCH)) && !modelIsPlaying(prop, GUARD_ANIM(CROUCH_START)) && !modelIsPlaying(prop, GUARD_ANIM(CROUCH_END)) && !modelIsPlaying(prop, GUARD_ANIM(CROUCH_SHOOT)) && !sub_59E00(prop, 8))
            sub_5F460(prop, GUARD_ANIM(CROUCH_START), 0.33f, 1.0f);
        else if (sub_59DB0(prop, GUARD_ANIM(CROUCH_START)) || sub_59DB0(prop, GUARD_ANIM(CROUCH_SHOOT)) || (sub_59DD0(prop->obj) && sub_59E00(prop, 8))) {
            if (seen && chr->unkB4C > 1.2f - syncRand() * 2.3283064e-10f && chr->unkB30 > sub_15A2D0(prop) && sub_15B670(prop))
                sub_5F460(prop, GUARD_ANIM(CROUCH_SHOOT), 0.0f, 1.0f);
            else
                sub_5F460(prop, GUARD_ANIM(CROUCH), 0.0f, 1.0f);
        } else if (sub_59DB0(prop, GUARD_ANIM(CROUCH_END))) {
            toShoot(chr);
            return;
        }
        sub_15CD00(prop);
        break;
    case 3:
        if (!modelIsPlaying(prop, GUARD_ANIM(BACK)) && !modelIsPlaying(prop, GUARD_ANIM(BACK_END)) && !modelIsPlaying(prop, GUARD_ANIM(BACK_START)))
            sub_5F460(prop, GUARD_ANIM(BACK_START), 0.33f, 1.0f);
        else if (sub_59DB0(prop, GUARD_ANIM(BACK_START)))
            sub_5F460(prop, GUARD_ANIM(BACK), 0.0f, 1.1f);
        else if (sub_59DB0(prop, GUARD_ANIM(BACK_END))) {
            toShoot(chr);
            return;
        }
        if (sub_59DB0(prop, GUARD_ANIM(BACK)) && chr->unkB30 > chr->unk9E0)
            sub_5F460(prop, GUARD_ANIM(BACK_END), 0.0f, 1.0f);
        sub_15CD00(prop);
        break;
    case 4:
        if (!modelIsPlaying(prop, GUARD_ANIM(SIDE)) && !modelIsPlaying(prop, GUARD_ANIM(SIDE2))) {
            if (!(syncRand() & 1))
                sub_5F460(prop, GUARD_ANIM(SIDE), 0.2f, 1.0f);
            else
                sub_5F460(prop, GUARD_ANIM(SIDE2), 0.2f, 1.0f);
        } else if (sub_59DD0(prop->obj)) {
            toShoot(chr);
            return;
        }
        sub_15CD00(prop);
        break;
    case 6:
        SCRIPT_GO_TO(chr, sub_9CC40(chr->def->unk50));
        if (sub_15D500(prop, chr->unk684)) {
            chr->flags2C |= 0x2000;
            scriptSetState(chr, 7);
            break;
        }
        sub_15CD00(prop);
        chr->flags28 &= ~0x60000;
        sub_5C1C0(prop->obj, 1, 0.4f);
        if (!modelIsPlaying(prop, 222) && !modelIsPlaying(prop, 221))
            sub_5F460(prop, 222, 0.33f, 1.0f);
        else if (modelIsPlaying(prop, 222) && animStateNearEnd(prop->obj, 0.33f))
            sub_5F460(prop, 221, 0.33f, 1.0f);
        break;
    case 11:
        if (!modelIsPlaying(prop, GUARD_ANIM(STAND)))
            sub_5F460(prop, GUARD_ANIM(STAND), 0.33f, 1.0f);
        if (chr->index == dword_7A3500) {
            chr->target = sub_15A540(prop, g_players[0].prop, 0);
            if (chr->target && !chr->target->player)
                toShoot(chr);
        }
        if (chr->unkACC)
            sub_159300(prop, chr->unkACC->heading, 0);
        else
            sub_159300(prop, chr->unk67C->heading, 0);
        break;
    case 7:
        if (sub_59DB0(prop, GUARD_ANIM(CROUCH)))
            sub_5F460(prop, GUARD_ANIM(CROUCH), 0.0f, 1.0f);
        if (seen) {
            scriptWait(chr, 10.0f);
            scriptSetState(chr, 5);
            break;
        }
        if (chr->unkACC)
            sub_159300(prop, chr->unkACC->heading, 0);
        else
            sub_159300(prop, chr->unk67C->heading, 0);
        break;
    case 8:
        if (!modelIsPlaying(prop, 223) && !modelIsPlaying(prop, 224))
            sub_5F460(prop, 223, 0.33f, 1.0f);
        else if (modelIsPlaying(prop, 223) && sub_59DD0(prop->obj))
            sub_5F460(prop, 224, 0.33f, 1.0f);
        break;
    case 9:
        if (!modelIsPlaying(prop, GUARD_ANIM(NEAR)))
            sub_5F460(prop, GUARD_ANIM(NEAR), 0.33f, 1.0f);
        sub_160F80(prop, 1, 0);
        if (chr->unkB30 > chr->unk9E0) {
            sub_5F460(prop, GUARD_ANIM(BACK), 0.33f, 1.0f);
            scriptSetState(chr, 3);
        }
        if (chr->unkAF4 > 4.0f)
            scriptSetState(chr, 0);
        break;
    case 10:
        if (seen) {
            scriptSetState(chr, chr->unk9DC);
        } else {
            if (chr->unkB30 > chr->unk9E0)
                sub_17570(chr, 8);
            if (!modelIsPlaying(prop, GUARD_ANIM(STAND)))
                sub_5F460(prop, GUARD_ANIM(STAND), 0.33f, 1.0f);
            sub_15CD00(prop);
        }
        break;
    default:
        break;
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

void sub_2AEFD0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    guardStates(prop, chr, seen);
}

/* stand with the weapon it has: a guess */
void sub_2B02A0(Prop *prop)
{
    Chr *chr = prop->chr;
    int set = 0;
    if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1)
        set = 1;
    else if (chr->unk094 == 14 || chr->unk094 == 53)
        set = 2;
    if (!modelIsPlaying(prop, dword_520A48[0][set]))
        sub_5F460(prop, dword_520A48[0][set], 0.33f, 1.0f);
}

/* where the target is: a path node. For a temporary node in mode 1 the original looks up the wrong number, always the same one. */
int sub_2B0320(Prop *prop)
{
    Chr *chr = prop->chr;
    int node = -1;
    if (byte_7DE455 == 1) {
        if (chr->unk080) {
            if (chr->unk684 >= 8350 && chr->unk684 < 8370)
                return g_pathTempNodes[node - 8350].index;
            return chr->unk684;
        }
    } else if (byte_7DE455 == 6) {
        if (chr->target && chr->target->kind != 8)
            chr->target = 0;
    }
    if (!chr->target)
        return chr->unk684;
    switch (chr->target->kind) {
    case 0x40:
        if (chr->target->pickup->kind == 0x80)
            return chr->target->pickup->node;
        if (byte_7DE455 == 2 || byte_7DE455 == 1) {
            if (!chr->unk080) {
                int team = 1;
                Prop *other;
                if (byte_7DE455 == 2 && chr->team == 1)
                    team = 2;
                other = sub_274510(team);
                if (other) {
                    chr->target = other;
                    return other->chr->node;
                }
                node = chr->target->pickup->node;
                if (node < 0 || (node >= 8350 && node < 8370 && !(g_pathTempNodes[node - 8350].flags & 1))) {
                    chr->unkAF0 = dword_715F3C[chr->node].unk00;
                    sub_17570(chr, 0x400000);
                    return chr->node;
                }
            } else
                return sub_1607D0(prop);
        }
        break;
    case 8:
        return chr->target->chr->node;
    case 0x200: {
        Unit *unit = chr->target->unit;
        if (unit->nodeId != -1)
            return sub_9CC40(unit->nodeId);
        return g_players[0].prop->chr->node;
    }
    case 0x2000:
        return chr->target->keyed->node;
    }
    return node;
}

/* the weapon it starts with in a game with a fixed set; one that flag 0x400 of its shots forbids is taken away: a guess */
static void sub_2B0500(Prop *prop)
{
    Chr *chr = prop->chr;
    if (!chr->unk094 && (g_gameFlags & 0x400)) {
        IdSet *set = sub_6BD30();
        if (set->count > 0 && set->item[0] > 0)
            chr->unk094 = set->item[0];
    }
    if (chr->unk094 > 0 && chr->unk094 < 70) {
        chr->unk54C[chr->unk094] = 1;
        sub_1B9CF0(chr, chr->unk094);
    }
    if (damageTypeGetFlags(sub_1B5660(&off_4F9BAC[dword_4FA128[chr->unk094].weapons[1]], 0)[1]) & 0x400)
        chr->unk094 = 0;
}

void sub_2B05A0(Prop *prop, PathNode *node, Vec3 *out)
{
    Chr *chr = prop->chr;
    Wall *wall = 0;
    PathNode *near;
    Vec3 a, b;
    int hit;
    if (!(node->flags & 0x800)) {
        out->x = node->pos.x;
        out->y = node->pos.y;
        out->z = node->pos.z;
        return;
    }
    near = sub_9CCA0(node->index);
    if (!near) {
        out->x = node->pos.x;
        out->y = node->pos.y;
        out->z = node->pos.z;
        return;
    }
    a.x = node->pos.x;
    a.y = node->pos.y;
    a.z = node->pos.z;
    b.x = near->pos.x;
    b.y = near->pos.y;
    b.z = near->pos.z;
    a.y += 0.5f;
    b.y += 0.5f;
    prop->roomNum = near->room;
    hit = sub_C5B50(chr->index, &b, &a, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 8);
    a.y -= 0.5f;
    b.y -= 0.5f;
    sub_C3E60(&a, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, &wall, 0, 1);
    if (wall && (S16(wall, 8) & 0x1804)) {
        out->x = b.x;
        out->y = b.y;
        out->z = b.z;
    } else if (hit & 2) {
        out->x = a.x;
        out->y = a.y;
        out->z = a.z;
    } else {
        out->x = node->pos.x;
        out->y = node->pos.y;
        out->z = node->pos.z;
    }
}

/* a path node to start from. In game type 19, for characters of some types: of those near dword_7DE308 the one that is farthest from all others */
static PathNode *sub_2B0770(Prop *prop)
{
    Chr *chr = prop->chr;
    PathNode *node;
    int chosen = -1;
    int i, k;
    if (byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48)) {
        if (dword_7DE308) {
            int nodes[20];
            int count, near;
            float best = -3.4028235e38f;
            sub_9DB10(dword_7DE308->chr->node, nodes, &count, 0, 0, 20, 0x1C0020);
            if (!count) {
                nodes[0] = dword_7DE308->chr->node;
                count = 1;
            }
            near = count;
            for (i = 0; i < dword_7B65C0 && count < 20; i++) {
                PathNode *pick = &g_pathPickupNodes[i];
                for (k = 0; k < near; k++) {
                    int index = pick->index;
                    if (sub_9A4C0(nodes[k]) == index)
                        nodes[count++] = sub_9CC40(index);
                }
            }
            for (i = 0; i < count; i++) {
                float least = 3.4028235e38f;
                for (k = 0; k < dword_74C37C; k++) {
                    Chr *other = dword_7A3580[k];
                    if (other != chr) {
                        float dist = SQ(other->prop->pos.x - pathGetNode(nodes[i])->pos.x) + SQ(other->prop->pos.z - pathGetNode(nodes[i])->pos.z);
                        if (least > dist)
                            least = dist;
                    }
                }
                if (least > best) {
                    best = least;
                    chosen = nodes[i];
                }
            }
        }
        if (chosen == -1)
            chosen = 0;
        node = pathGetNode(chosen);
        if (node->flags & 0x800)
            chr->node = sub_9CC40(node->index);
        else
            chr->node = chosen;
        return node;
    }
    for (i = 0; i < 10; i++) {
        int n = sub_6C610(chr);
        node = pathGetNode(n);
        if (node->flags & 0x800)
            chr->node = sub_9CC40(node->index);
        else
            chr->node = n;
        if (!sub_35DE70(chr->node))
            break;
    }
    return node;
}

/* a game with several players starts: its sections, counters and items */
void sub_2B0A80(void)
{
    if (byte_7DE455 == 3) {
        memset(dword_74C3B0, 0, sizeof(SectionList));
        if (byte_7DE402 > 0)
            memset(dword_74C3B4, 0, sizeof(Rec300List));
    }
    if (sub_275620())
        sub_274620();
    dword_7A2BC8 = 0;
    dword_7A36C0 = 0.0f;
    memset(dword_75F670, 0, sizeof(dword_75F670));
    dword_75F6E8 = 0;
}

void sub_2B0AF0(void)
{
    if (byte_7DE455 == 3)
        sub_271910();
    if (sub_275620())
        sub_274650();
}

/* the time at which one character last looked for another */
static __forceinline int lookTime(int from, int to)
{
    return sub_15BD00(from, to)->checked;
}

/* does it use its second attack now, from far away? One time in six */
static int sub_2B0B10(Chr *chr)
{
    if (chr->unk9E0 > chr->unkB34 || !chr->target || chr->unkAF4 < 100.0f || !sub_27D510(chr))
        return 0;
    return (unsigned int)(randomFloat() * 3.0f + 0.5f) == 0;
}

/* looks for one character each tick whether it sees its target and the one it has not looked for longest, and goes on to the next character */
void sub_2B0B80(void)
{
    Chr *chr = &g_chrs[dword_7A3500];
    Vec3 dir, from, at;
    Prop *hit;
    int other = 0;
    int best, time, i;
    if (!chr->prop)
        chr = 0;
    if (chr && chr->target) {
        int flags = chr->prop->flags;
        chr->prop->flags &= ~0x60u;
        from.x = chr->neckPos.x;
        from.y = chr->neckPos.y;
        from.z = chr->neckPos.z;
        switch (chr->target->kind) {
        case 8:
            other = chr->target->chr->index;
            dir.x = chr->target->pos.x - from.x;
            dir.y = chr->target->chr->neckPos.y - 0.2f - from.y;
            dir.z = chr->target->pos.z - from.z;
            hit = sub_88C60(chr->prop->roomNum, &from, &dir, 0, 0, 0, 0, 0x2010270, 1, 0);
            break;
        case 0x200:
            dir.x = chr->target->centre.x + chr->target->pos.x - from.x;
            dir.y = chr->target->centre.y + chr->target->pos.y - from.y;
            dir.z = chr->target->centre.z + chr->target->pos.z - from.z;
            hit = sub_88C60(chr->prop->roomNum, &from, &dir, 0, &at, 0, 0, 0x2000070, 0, 0);
            at.x -= from.x;
            at.y -= from.y;
            at.z -= from.z;
            if (!hit || SQ(dir.z) + SQ(dir.y) + SQ(dir.x) < SQ(at.z) + SQ(at.y) + SQ(at.x))
                hit = chr->target;
            break;
        case 1:
        case 0x80:
        case 0x8000000:
            dir.x = chr->target->centre.x + chr->target->pos.x - from.x;
            dir.y = chr->target->centre.y + chr->target->pos.y - from.y;
            dir.z = chr->target->centre.z + chr->target->pos.z - from.z;
            hit = sub_88C60(chr->prop->roomNum, &from, &dir, 0, 0, 0, 0, 0x2000070, 0, 0);
            break;
        case 0x2000:
            dir.x = chr->target->centre.x + chr->target->pos.x - from.x;
            dir.y = chr->target->pos.y + 0.25f - from.y;
            dir.z = chr->target->centre.z + chr->target->pos.z - from.z;
            hit = sub_88C60(chr->prop->roomNum, &from, &dir, 0, 0, 0, 0, 0x2000070, 0, 0);
            break;
        default:
            hit = 0;
            break;
        }
        if (hit) {
            if (hit->kind == 8)
                sub_15BD30(dword_7A3500, hit->chr->index, 1, (int)&dir);
            if (hit == chr->target)
                chr->unkADC = 1;
            else {
                chr->unkADC = 0;
                if (chr->target->kind == 8)
                    sub_15BD30(dword_7A3500, other, 0, (int)&dir);
            }
        } else {
            chr->unkADC = 0;
            if (chr->target->kind == 8)
                sub_15BD30(dword_7A3500, other, 0, (int)&dir);
            if (chr->unkB4C > 1.0f)
                chr->unkB4C = 0.0f;
        }
        chr->prop->flags = flags;
    }
    best = -1;
    time = 0xFFFFFFF;
    if (chr) {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *c = dword_7A3580[i];
            if (c->index != dword_7A3500 && c->prop != chr->target && lookTime(c->index, dword_7A3500) < time) {
                time = lookTime(c->index, dword_7A3500);
                best = c->index;
            }
        }
        if (best != -1) {
            Prop *prop = g_chrs[best].prop;
            int flags = chr->prop->flags;
            chr->prop->flags &= ~0x60u;
            from.x = chr->neckPos.x;
            from.y = chr->neckPos.y;
            from.z = chr->neckPos.z;
            dir.x = prop->pos.x - from.x;
            dir.y = prop->chr->neckPos.y - 0.2f - from.y;
            dir.z = prop->pos.z - from.z;
            hit = sub_88C60(chr->prop->roomNum, &from, &dir, 0, 0, 0, 0, 0x2010070, 1, 0);
            if (hit == prop)
                sub_15BD30(dword_7A3500, best, 1, (int)&dir);
            else if (hit && hit->kind == 8) {
                sub_15BD30(dword_7A3500, hit->chr->index, 1, (int)&dir);
                sub_15BD30(dword_7A3500, best, 0, (int)&dir);
            } else
                sub_15BD30(dword_7A3500, best, 0, (int)&dir);
            chr->prop->flags = flags;
        }
    }
    dword_7A3500++;
    if (dword_7A3500 >= dword_7A2958 + g_numPlayers)
        dword_7A3500 = g_numPlayers;
}

/* go to the pick-up at Chr 0xAF0, of kind 8 */
void sub_2B1120(Prop *prop)
{
    Chr *chr = prop->chr;
    chr->flags28 |= 0x40000;
    if (chr->flags28 & 4) {
        chr->unkAF0 = 0;
        sub_17570(chr, 16);
    } else if (chr->flags28 & 1) {
        chr->flagsAB8 = 0x400000;
        sub_17570(chr, 32);
    } else {
        Prop *item = chr->unkAF0;
        if (item && item->pickup->kind == 8) {
            if (!(item->flags & 1)) {
                chr->unkAF0 = 0;
                sub_17570(chr, 16);
            } else if (sub_15D500(prop, item->pickup->node))
                sub_17570(chr, 16);
        } else
            sub_17570(chr, 16);
    }
}

/* the same, of kind 16 */
void sub_2B11B0(Prop *prop)
{
    Chr *chr = prop->chr;
    chr->flags28 |= 0x40000;
    if (chr->flags28 & 0x10) {
        chr->unkAF0 = 0;
        sub_17570(chr, 16);
    } else if (chr->flags28 & 1) {
        chr->flagsAB8 = 0x800000;
        sub_17570(chr, 32);
    } else {
        Prop *item = chr->unkAF0;
        if (item && item->pickup->kind == 16) {
            if (!(item->flags & 1)) {
                chr->unkAF0 = 0;
                sub_17570(chr, 16);
            } else if (sub_15D500(prop, item->pickup->node))
                sub_17570(chr, 16);
        } else
            sub_17570(chr, 16);
    }
}

/* is the weapon worth going to? */
int sub_2B1240(Prop *prop, Prop *item)
{
    Chr *chr = prop->chr;
    if (item && (item->flags & 1)) {
        PathNode *node;
        Pickup *pickup;
        if (chr->unk094 == item->pickup->type && sub_1B6890(chr, chr->unk094))
            return 0;
        pickup = item->pickup;
        if (chr->node == pickup->node && chr->unk9B0 < SQ(0.45f))
            return 0;
        node = pathGetNode(pickup->node);
        if ((node->flags & 0x400800) && g_pathNodes[chr->node].id == node->index && chr->unk9B0 < SQ(0.45f))
            return 0;
        return 1;
    }
    return 0;
}

/* choose a weapon to go to, not of the given type */
Prop *sub_2B12F0(Prop *prop, int type)
{
    Chr *chr = prop->chr;
    PathNode *here = &g_pathNodes[chr->node];
    Prop *best = 0;
    int bestRank = 50;
    float bestDist = 3.4028235e38f;
    int i;
    for (i = 0; i < 3; i++) {
        Prop *item = dword_715F3C[chr->node].weapons[i];
        int itemType;
        if (item && (itemType = item->pickup->type) != type && sub_2B1240(prop, item)) {
            int rank = dword_4FA128[itemType].unk04;
            if (rank < bestRank) {
                bestRank = rank;
                bestDist = SQ(item->pos.x - prop->pos.x) + SQ(item->pos.y - prop->pos.y) + SQ(item->pos.z - prop->pos.z);
                best = item;
            } else if (rank == bestRank) {
                float dist = SQ(item->pos.x - prop->pos.x) + SQ(item->pos.y - prop->pos.y) + SQ(item->pos.z - prop->pos.z);
                if (dist < bestDist) {
                    bestDist = dist;
                    best = item;
                }
            }
        }
    }
    if (!best || sub_9D4A0(pathGetNode(best->pickup->node)) != here->index) {
        for (i = 0; i < 20; i++) {
            Prop *item = dword_7A2B20[i];
            if (item && sub_9D4A0(pathGetNode(item->pickup->node)) == here->index && item->pickup->type != type && sub_2B1240(prop, item))
                return item;
        }
    }
    return best;
}

/* not a character that takes the pick-up at its path node; the limit is for Chr 0xB04 */
static __forceinline int cannotTake(Chr *chr, Prop *item, int limit)
{
    return chr->unkB04 > limit || byte_7DE455 == 10 || !item || chr->unk044 || !sub_275BB0(chr);
}

/* 1 when it needs health and some is near; that is then at Chr 0xAF0 */
int sub_2B14C0(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *item = dword_715F3C[chr->node].unk00;
    if (cannotTake(chr, item, 10))
        return 0;
    if (prop->health > prop->maxHealth * 0.3f)
        return 0;
    if (chr->target && chr->target->kind == 8) {
        if (chr->flags18 != 4)
            return 0;
        if (prop->health + 0.2f > chr->target->health)
            return 0;
    }
    if (!(item->flags & 1))
        return 0;
    if (dword_715F3C[chr->node].distance[0] > 25.0f)
        return 0;
    chr->unkAF0 = item;
    return 1;
}

/* the same for armour */
int sub_2B15A0(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *item = dword_715F3C[chr->node].unk04;
    Prop *target;
    int no;
    no = cannotTake(chr, item, 5) || chr->armour > 0.0f || prop->health > 0.3f;
    if (no)
        return 0;
    target = chr->target;
    if (target && target->kind == 8 && sub_174E0(chr, 4) && prop->health > target->health)
        return 0;
    if (!(item->flags & 1))
        return 0;
    if (dword_715F3C[chr->node].distance[1] > 15.0f)
        return 0;
    chr->unkAF0 = item;
    return 1;
}

/* fill the lists of weapons and choose one in each */
void sub_2B1680(void)
{
    memset(dword_78AF00, 0, sizeof(dword_78AF00));
    dword_78AF00[0].count = 11;
    dword_78AF00[0].items[0] = 5;
    dword_78AF00[0].items[1] = 1;
    dword_78AF00[0].items[2] = 48;
    dword_78AF00[0].items[3] = 49;
    dword_78AF00[0].items[4] = 10;
    dword_78AF00[0].items[5] = 34;
    dword_78AF00[0].items[6] = 6;
    dword_78AF00[0].items[7] = 56;
    dword_78AF00[0].items[8] = 52;
    dword_78AF00[0].items[9] = 58;
    dword_78AF00[0].items[10] = 20;
    dword_78AF00[0].time = dword_7DE318;
    dword_78AF00[0].current = syncRand() % dword_78AF00[0].count;
    dword_78AF00[1].count = 8;
    dword_78AF00[1].items[0] = 14;
    dword_78AF00[1].items[1] = 15;
    dword_78AF00[1].items[2] = 16;
    dword_78AF00[1].items[3] = 18;
    dword_78AF00[1].items[4] = 0;
    dword_78AF00[1].items[5] = 35;
    dword_78AF00[1].items[6] = 33;
    dword_78AF00[1].items[7] = 57;
    dword_78AF00[1].time = dword_7DE318;
    dword_78AF00[1].current = syncRand() % dword_78AF00[1].count;
    dword_78AF00[2].count = 8;
    dword_78AF00[2].items[0] = 2;
    dword_78AF00[2].items[1] = 3;
    dword_78AF00[2].items[2] = 4;
    dword_78AF00[2].items[3] = 11;
    dword_78AF00[2].items[4] = 23;
    dword_78AF00[2].items[5] = 38;
    dword_78AF00[2].items[6] = 7;
    dword_78AF00[2].items[7] = 50;
    dword_78AF00[2].time = dword_7DE318;
    dword_78AF00[2].current = syncRand() % dword_78AF00[2].count;
    dword_78AF00[3].count = 6;
    dword_78AF00[3].items[0] = 40;
    dword_78AF00[3].items[1] = 41;
    dword_78AF00[3].items[2] = 42;
    dword_78AF00[3].items[3] = 43;
    dword_78AF00[3].items[4] = 44;
    dword_78AF00[3].items[5] = 45;
    dword_78AF00[3].time = dword_7DE318;
    dword_78AF00[3].current = syncRand() % dword_78AF00[3].count;
    dword_78AF00[4].count = 6;
    dword_78AF00[4].items[0] = 17;
    dword_78AF00[4].items[1] = 36;
    dword_78AF00[4].items[2] = 37;
    dword_78AF00[4].items[3] = 53;
    dword_78AF00[4].items[4] = 54;
    dword_78AF00[4].items[5] = 55;
    dword_78AF00[4].time = dword_7DE318;
    dword_78AF00[4].current = syncRand() % dword_78AF00[4].count;
}

/* sit at the gun of the unit in Chr.unkC14 (set by sub_B76B0): sub_243700 gives the place, sub_244F30 fires it */
void sub_2B18E0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 0);
    Unit *unit;
    int result;
    Vec3 pos;
    int hit[11];
    chr->flags28 |= 0x800;
    if (!chr->unkC14) {
        if (chr->unkB30 > 1.0f)
            sub_17570(chr, 16);
        return;
    }
    unit = chr->unkC14->unit;
    if (chr->state == 0) {
        chr->target = sub_27BA40(prop, 0);
        if (chr->state != 1)
            chr->nextState = 1;
    }
    if (dword_7A3500 == chr->index) {
        Prop *target = sub_27BA40(prop, 1);
        if (target)
            chr->target = target;
    }
    if (seen)
        sub_158DB0(prop, 0);
    sub_243700(chr->unkC14, prop->heading, &pos);
    result = sub_C5A50(chr->index, &prop->pos, &pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, hit, 1, 0);
    chr->unkC00 = (struct Wall *)hit[10];
    if (result & 2)
        prop->heading = sub_243920(chr->unkC14, &pos);
    prop->pos.x = pos.x;
    prop->pos.y = pos.y;
    prop->pos.z = pos.z;
    if (seen && chr->target) {
        unit->room = prop->roomNum;
        sub_244F30(chr->unkC14, unit->gun, 0, 0, 3, chr);
    }
    if (!modelIsPlaying(prop, 37))
        sub_5F460(prop, 37, 0.33f, 1.0f);
}

void sub_2B1A90(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 0);
    Prop *target = sub_27BA40(prop, 1);
    if (target)
        chr->target = target;
    if (seen) {
        sub_158DB0(prop, 1);
        chr->flags28 &= ~0x40000;
        chr->flags28 |= 2;
    } else {
        sub_159300(prop, chr->unk67C->heading, 0);
        chr->flags28 |= 0x40000;
    }
    chr->unk030.x = prop->pos.x;
    chr->unk030.y = prop->pos.y;
    chr->unk030.z = prop->pos.z;
    if (byte_7DE455 == 2 && (sub_2743A0(prop) || !chr->unk080)) {
        chr->unkAF0 = 0;
        return;
    }
    sub_27C9A0(prop);
    if (seen && (U8(prop->obj, 0xD0) & 1))
        sub_5C1C0(prop->obj, 2, 0.4f);
}

/* how many different weapons of the level it has */
int sub_2B1B60(Prop *prop)
{
    Chr *chr = prop->chr;
    int count = 0;
    IdSet *set = sub_6BD30();
    int i, j;
    for (i = 0; i < set->count; i++) {
        int item = set->item[i];
        if (chr->unk54C[item]) {
            if (i > 0) {
                for (j = 0; j < i; j++) {
                    if (set->item[j] == item)
                        break;
                }
                if (j != i)
                    continue;
            }
            count++;
        }
    }
    return count;
}

/* the nearest player whose unkA80 is more than four seconds and who is not out (guess: flag 4 of its effects), 0 none */
static Prop *sub_2B1BE0(Prop *prop)
{
    Prop *best = 0;
    float least = 3.4028235e38f;
    int i;
    for (i = 0; i < g_numPlayers; i++) {
        Chr *chr = &g_chrs[i];
        if (chr->campTime > 4.0f && !(chr->fx.flags & 4)) {
            float dist = SQ(prop->pos.x - chr->prop->pos.x) + SQ(prop->pos.y - chr->prop->pos.y) + SQ(prop->pos.z - chr->prop->pos.z);
            if (least > dist) {
                least = dist;
                best = chr->prop;
            }
        }
    }
    return best;
}

/* does another character of its team go to this prop? */
static int sub_2B1E30(Prop *prop, Prop *goal)
{
    Chr *chr = prop->chr;
    int i;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *other = dword_7A3580[i];
        if (other->team == chr->team && other != chr && other->unkAF0 == goal)
            return 1;
    }
    return 0;
}

void sub_2B1E80(Prop *prop)
{
    prop->flags |= 0x11;
    prop->obj->shownParts |= 1;
}

/* fall to the path node */
void sub_2B1E90(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0: {
        Vec3 delta;
        delta.x = 0.0f;
        delta.y = 8.0f;
        delta.z = 0.0f;
        sub_5F460(prop, 51, 0.0f, -1.0f);
        chr->flags24 |= 0x40;
        prop->roomNum = sub_888A0(&g_pathNodes[chr->node].pos, g_pathNodes[chr->node].room, &delta, 0);
        scriptSetState(chr, 1);
        break;
    }
    case 1:
        chr->unk030.x = prop->pos.x;
        chr->unk030.y = prop->pos.y;
        chr->unk030.z = prop->pos.z;
        sub_15F0D0(prop);
        if (absFloat(prop->pos.y - g_pathNodes[chr->node].pos.y) < 0.1f || !(chr->flags24 & 0x40)) {
            if (prop->pos.y > 1000.0f)
                prop->pos.y = g_pathNodes[chr->node].pos.y;
            sub_17570(chr, 16);
        }
        break;
    }
}

/* dissolves, and comes back somewhere else */
void sub_2B2050(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    chr->unk030.x = g_pathNodes[chr->node].pos.x;
    chr->unk030.y = g_pathNodes[chr->node].pos.y;
    chr->unk030.z = g_pathNodes[chr->node].pos.z;
    switch (chr->state) {
    case 0:
        if (chr->fx.flags & 4)
            sub_11D920(&chr->fx);
        if (chr->flagsAB0 & 2)
            scriptSetState(chr, 2);
        else
            scriptSetState(chr, 1);
        break;
    case 1:
        sub_15F0D0(prop);
        if (!modelIsPlaying(prop, 3068))
            sub_5F460(prop, 3068, 0.33f, 1.0f);
        prop->flags &= ~0x60;
        if (sub_59DB0(prop, 3068) || (g_animFlags[g_animIndex[prop->obj->slot[0].anim]] & 0x20)) {
            chrGlowStart(&chr->fx, 4.0f);
            scriptSetState(chr, 2);
            sub_DAAE0(chr);
        }
        break;
    case 2:
        if (chr->fx.flags & 2) {
            if (sub_59DB0(prop, 3068))
                sub_5F460(prop, 3068, 0.0f, 1.0f);
        } else {
            prop->flags &= ~1;
            S16(prop, 0x10) = 0;
            if (dword_6F11B0) {
                sub_58D30(chr);
                scriptSetState(chr, 3);
            }
        }
        break;
    case 3: {
        SoundRequest s;
        prop->flags |= 0x61;
        sub_45390(&s);
        s.id = 5477;
        sub_45820(&s);
        sub_17570(chr, 2);
        sub_DAAE0(chr);
        break;
    }
    }
}

/* the weapon at its path node, unless that is far or hidden; none while it has one of the four powers of 0x1C10, which sub_BF740 tests too */
void *sub_2B2330(Prop *prop)
{
    Chr *chr = prop->chr;
    if (chr->fx.flags & 0x1C10)
        return 0;
    if (chr->node < 0)
        return 0;
    if (!dword_715F3C[chr->node].weapon || !dword_715F3C[chr->node].weapon->prop || dword_715F3C[chr->node].distance[2] > 20.0f)
        return 0;
    return (U8(dword_715F3C[chr->node].weapon->prop, 0x28) & 1) ? dword_715F3C[chr->node].weapon : 0;
}

/* drop something at a path node, -1: the nearest one */
void sub_2B23D0(Prop *prop, int node)
{
    Vec3 *from = &prop->pos;
    if (sub_35C7A0(prop, node)) {
        Vec3 pos;
        Prop *item;
        int i;
        PathNode *n;
        if (node == -1) {
            node = sub_9C0E0(from, prop->roomNum, 0.0f);
            if (node == -1)
                return;
        }
        n = &g_pathNodes[node];
        pos.x = randomRange(-0.25f, 0.25f) + n->pos.x;
        pos.y = n->pos.y;
        pos.z = randomRange(-0.25f, 0.25f) + g_pathNodes[node].pos.z;
        item = sub_C1950(1, 0x400, 0, 0, &pos, 0, 0, 0, 0, 0);
        i = dword_75F6E8;
        dword_75F670[i] = item;
        dword_75F5F8[i] = node;
        item->pickup->node = node;
        dword_75F6E8 = i + 1;
    }
}

/* drop something, and send the enemies there. The original asks twice whether they are enemies. */
void sub_2B24E0(Prop *prop)
{
    Chr *chr = prop->chr;
    int i;
    if (dword_75F6E8 >= 30)
        return;
    sub_2B23D0(prop, chr->node);
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        if (chr->index != i && sub_15BD00(chr->index, i)->hostile && chr->index != i && sub_15BD00(chr->index, i)->hostile) {
            Chr *other = &g_chrs[i];
            if (!(other->flags24 & 8)) {
                other->unkAF0 = dword_75F670[dword_75F6E8 - 1];
                SCRIPT_GO_TO(other, chr->node);
                sub_17570(other, 0x20000);
            }
        }
    }
}

/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

/* go to something dropped in the same room; 1 when there is one */
int sub_2B25E0(Prop *prop)
{
    Chr *chr = prop->chr;
    int i;
    if (!((byte_7DE456 == 10 || chr->index == dword_7A3500) && (chrFlags(chr) & 0xC)))
        return 0;
    for (i = 0; i < dword_75F6E8; i++) {
        Prop *item = dword_75F670[i];
        if (item && item->pickup && chr->prop->roomNum == item->roomNum && chr->node != item->pickup->node) {
            chr->unkAF0 = dword_75F670[i];
            SCRIPT_GO_TO(chr, dword_75F670[i]->pickup->node);
            sub_17570(chr, 0x20000);
            return 1;
        }
    }
    return 0;
}

static __forceinline int findDropped(Prop *item)
{
    int i;
    for (i = 0; i < dword_75F6E8; i++) {
        if (dword_75F670[i] == item)
            return i;
    }
    return -1;
}

/* take something dropped out of the list; returns its path node */
int sub_2B26F0(Prop *item)
{
    int i = findDropped(item);
    int node;
    if (i == -1)
        return -1;
    node = dword_75F5F8[i];
    dword_75F670[i] = dword_75F670[dword_75F6E8 - 1];
    dword_75F5F8[i] = dword_75F5F8[dword_75F6E8 - 1];
    dword_75F6E8--;
    return node;
}

/* the game with ball and pins: its fields are known only in i/gamemode.c */
#define BALL dword_75CC98->balls[dword_75CC98->laps]
#define BALL_DIR(o) F32(dword_75CC98, 0x18 + (o))

/* the player looks at the ball that is to be rolled next. That it is a function with two returns is a guess: the original asks it three times (0x2B2F0E, 0x2B3291, 0x2B34C1) */
static __forceinline int watchesBall(Player *player)
{
    if (player->view && player->view->unk218 == 4 && player->view->unk2AC == BALL)
        return 1;
    return 0;
}

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

#define START_IF_NOT(anim, blend, speed) { \
    if (!modelIsPlaying(prop, anim)) \
        sub_5F460(prop, anim, blend, speed); \
}

/* how far a prop is from the first player. A guess: the distance stands twice with the same code (0x2B2E69, 0x2B32C7), the root as in the matching 0x22B7D0 of the same game */
static __forceinline float playerDistance(Prop *prop)
{
    float x = prop->pos.x - g_players[0].unk0A8;
    float y = prop->pos.y - g_players[0].unk0AC;
    float z = prop->pos.z - g_players[0].unk0B0;
    return mathSqrt((x * x) + (y * y) + (z * z));
}

/* the first of the two who roll the ball. That it is a function is a guess: the original asks it in states 6, 7 and 8 (0x2B2EDB, 0x2B3002, 0x2B3398); as a plain condition sums of states 7 and 8 are turned */
static __forceinline int isFirst(Chr *chr)
{
    if (chr->index == 1)
        return 1;
    return 0;
}

/* the place beside the ball where a character stands, from where it is */
#define BESIDE_BALL(x, y, z) { \
    float length; \
    y = BALL_DIR(4) + ball->pos.y; \
    z = BALL_DIR(8) + ball->pos.z; \
    x = BALL_DIR(0) + ball->pos.x; \
    length = ((y * y) + (z * z)) + (x * x); \
    if (length > 0.0000001f) { \
        float scale = divSqrt(1.0f, length); \
        x = scale * x; \
        y = scale * y; \
        z = scale * z; \
    } \
}

/* one step of 0.2, or what is left, along a direction, which is made one long in place */
#define STEP_ALONG(d, square, distance) { \
    Vec3 step; \
    if (square > 0.0000001f) { \
        float scale = divSqrt(1.0f, square); \
        d.x = scale * d.x; \
        d.y = scale * d.y; \
        d.z = scale * d.z; \
    } \
    if (distance < 0.2f) { \
        step.x = distance * d.x; \
        step.y = distance * d.y; \
        step.z = distance * d.z; \
    } else { \
        step.x = d.x * 0.2f; \
        step.y = d.y * 0.2f; \
        step.z = d.z * 0.2f; \
    } \
    prop->pos.x += step.x; \
    prop->pos.y += step.y; \
    prop->pos.z += step.z; \
}

#define ANIMATE_ITEM(a, b, c, d) { \
    item->unk134[0] = a; \
    item->unk134[1] = b; \
    item->unk134[2] = c; \
    item->unk134[3] = d; \
}

/* the script of the people in the bowling alley: 1 to 3 walk about and fall, 4 and 5 walk along a row of nodes, 6 to 9 roll the ball, 10 and 11 hold a bottle, 12 and 13 walk round, 14 puts something down.
   The names are guesses.
   NONMATCHING: 48 instructions, all of them one turn of eax, ecx and edx from 0x2B36A9 (state 9) to 0x2B3C56 (state 13), 3 without the registers (0x2B3B69: two loads change places);
   no sum turned, constants, calls and frame agree. Guesses: the three functions above, and the place beside the ball set in two steps, the ball added and then the prop taken off.
   State 9 has a number made from the index, not the question: the original has no branch there (0x2B3584 setne).
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (instruction and memory limits, no difference reported, 16-29% of the code reached). With made-up but valid
   records 1,000 runs are the same, 98% of the code run */
void sub_2B2750(Prop *prop)
{
    Chr *chr = prop->chr;
    float speed;
    Vec3 way;                   /* states 7 and 9: to the place where it goes */

    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        return;
    case 1: {
        int start = (int)((syncRand() * 2.3283064e-10f) * 4.0f + 0.5f);
        int next = (int)((syncRand() * 2.3283064e-10f) * 23.0f + 0.5f);
        int step = (int)((syncRand() * 2.3283064e-10f) * 3.0f + 0.5f);
        int id, node, i;
        prop->health = prop->maxHealth = 0.1f;
        chr->step = step;
        sub_DA280(chr, sub_9CC40(dword_520BD8[start]), 1);
        sub_1BA130(chr, 0);
        id = -1;
        while (id == -1) {
            id = dword_520BF0[next];
            node = sub_9CC40(id);
            for (i = 0; i < dword_74C37C; i++) {
                Chr *other = dword_7A3580[i];
                if (chrFlags(other) && other->unk684 == node) {
                    next = (int)((syncRand() * 2.3283064e-10f) * 23.0f + 0.5f);
                    id = -1;
                    break;
                }
            }
        }
        SCRIPT_GO_TO(chr, node);
        sub_15AB80(prop, 1);
        sub_15B1B0(prop, 1);
        sub_5F460(prop, 38, 0.0f, 2.0f);
        askState(chr, 2);
        break;
    }
    case 2:
        START_IF_NOT(38, 0.0f, 2.0f)
        if (sub_15D500(prop, chr->unk684))
            askState(chr, 3);
        chr->unk9E0 = 1.0f;
        chr->unk9DCf = 0.5f;
        sub_15F0D0(prop);
        sub_15CD00(prop);
        return;
    case 3:
        prop->flags |= 0x70;
        START_IF_NOT(dword_520C50[chr->step], 0.0f, chr->unk9E0 * 2.0f)
        chr->unk9DCf -= (1.0f / dword_4E8CEC) * dword_4E794C * 0.97087383f;
        if (chr->unk9DCf <= 0.0f) {
            chr->unk9E0 -= (1.0f / dword_4E8CEC) * dword_4E794C;
            chr->unk9DCf = 0.5f;
            sub_58670(prop->obj, chr->unk9E0 * 2.0f);
        }
        if (chr->unk9E0 <= 0.01f) {
            sub_5F460(prop, 57, 0.0f, 1.0f);
            askState(chr, 0);
            sub_22AAA0();
        }
        sub_15F0D0(prop);
        sub_15CD00(prop);
        return;
    case 4: {
        int walk = (int)((syncRand() * 2.3283064e-10f) * 5.0f + 0.5f);
        askState(chr, 5);
        chr->step = 0;
        prop->health = prop->maxHealth = 0.1f;
        SCRIPT_GO_TO(chr, sub_9CC40(dword_520B48[walk][0]));
        sub_DA280(chr, sub_9CC40(dword_520B48[walk][0]), 1);
        chr->unk9DC = walk;
        sub_1BA130(chr, 0);
        sub_15AB80(prop, 1);
        sub_15B1B0(prop, 1);
        speed = (syncRand() * 2.3283064e-10f) * 0.2f + 0.6f;
        sub_5F460(prop, 3069, 0.0f, speed);
        return;
    }
    case 5:
        sub_15F0D0(prop);
        if (sub_15D500(prop, chr->unk684)) {
            chr->step++;
            if (dword_520B48[chr->unk9DC][chr->step] == -1) {
                askState(chr, 0);
                sub_1129B0(prop);
                prop->flags &= ~0x61;
                if (prop->unk20C) {
                    sub_1129B0(prop->unk20C);
                    prop->unk20C->flags &= ~0x61;
                    prop->unk20C->parent = 0;
                    prop->unk20C->unk128 = 0;
                    prop->unk20C->node = -1;
                    prop->unk20C = 0;
                }
            } else
                SCRIPT_GO_TO(chr, sub_9CC40(dword_520B48[chr->unk9DC][chr->step]));
        } else if (sub_59DD0(prop->obj)) {
            speed = (syncRand() * 2.3283064e-10f) * 0.2f + 0.6f;
            if (prop->unk20C)
                sub_5F460(prop, 3069, 0.0f, speed);
            else
                sub_5F460(prop, 38, 0.333f, speed);
        }
        sub_15F0D0(prop);
        sub_15CD00(prop);
        return;
    case 6: {
        Player *player = g_players;
        float distance = playerDistance(prop);
        prop->maxHealth = prop->health = 0.1f;
        prop->flags = (prop->flags & ~0x60) | 1;
        prop->timer = 1.0f;
        sub_1BA130(chr, 0);
        if (isFirst(chr))
            sub_DA280(chr, sub_9CC40(1054), 1);
        else
            sub_DA280(chr, sub_9CC40(1055), 1);
        sub_5F460(prop, 37, 0.0f, 1.0f);
        if (watchesBall(player) && distance > 5.0f && distance < 90.0f)
            askState(chr, 7);
        break;
    }
    case 7: {
        Prop *ball = BALL;
        float x, y, z, square, distance;
        BESIDE_BALL(x, y, z)
        if (isFirst(chr)) {
            way.x = x * -2.0f;
            way.y = y * -2.0f;
            way.z = z * -2.0f;
            way.x -= 1.0f;
        } else {
            float back = -2.0f - (float)(chr->index - 1);
            way.x = back * x;
            way.y = back * y;
            way.z = back * z;
            way.x += 1.0f;
        }
        way.x += ball->pos.x;
        way.y += ball->pos.y;
        way.z += ball->pos.z;
        way.x -= prop->pos.x;
        way.y -= prop->pos.y;
        way.z -= prop->pos.z;
        square = (way.x * way.x) + (way.y * way.y) + (way.z * way.z);
        distance = mathSqrt(square);
        sub_158F80(prop, ball, 0);
        if (distance < 0.25f) {
            askState(chr, 8);
            START_IF_NOT(272, 0.3f, prop->timer)
            break;
        }
        STEP_ALONG(way, square, distance)
        START_IF_NOT(38, 0.0f, 0.3f)
        prop->pos.y = 0.0f;
        if (prop->timer > 1.0f) {
            prop->timer -= 0.01f;
            sub_16E880(ball->body, 25);
            dword_75F6EC = 1;
        } else {
            sub_16E880(ball->body, 24);
            dword_75F6EC = 0;
        }
        return;
    }
    case 8: {
        Prop *ball = BALL;
        int buttons = padGetButtons(dword_7B0C7C->num);
        Player *player = g_players;
        if (!sub_1679A0(ball->body) && watchesBall(player)) {
            if (playerDistance(prop) < 90.0f) {
                float x, y, z;
                Vec3 d;
                BESIDE_BALL(x, y, z)
                if (isFirst(chr)) {
                    d.x = x * -2.0f;
                    d.y = y * -2.0f;
                    d.z = z * -2.0f;
                    d.x -= 1.0f;
                    prop->heading = 90.0f;
                } else {
                    float back = -2.0f - (float)(chr->index - 1);
                    d.x = back * x;
                    d.y = back * y;
                    d.z = back * z;
                    d.x += 1.0f;
                    prop->heading = -90.0f;
                }
                d.x += ball->pos.x;
                d.y += ball->pos.y;
                d.z += ball->pos.z;
                d.x -= prop->pos.x;
                d.y -= prop->pos.y;
                d.z -= prop->pos.z;
                prop->pos.x += d.x;
                prop->pos.y += d.y;
                prop->pos.z += d.z;
                if (buttons & 0x10) {
                    prop->timer += 0.3f;
                    prop->timer = MIN(prop->timer, 2.0f);
                    START_IF_NOT(272, 0.5f, prop->timer)
                }
            } else {
                START_IF_NOT(37, 0.5f, 1.0f)
                if (!watchesBall(player)) {
                    askState(chr, 9);
                    break;
                }
            }
            sub_58670(prop->obj, prop->timer);
            if (prop->timer > 1.0f) {
                prop->timer -= 0.01f;
                sub_16E880(ball->body, 25);
                dword_75F6EC = 1;
            } else {
                sub_16E880(ball->body, 24);
                dword_75F6EC = 0;
            }
            return;
        }
        askState(chr, 9);
        return;
    }
    case 9: {
        Prop *ball = BALL;
        Vec3 lane;
        PathNode *node;
        float square, distance;
        lane.x = 67.55f;
        lane.y = 1.46f;
        lane.z = 133.47f;
        node = sub_9CCA0((chr->index != 1) + 1054);
        way.x = node->pos.x - prop->pos.x;
        way.y = node->pos.y - prop->pos.y;
        way.z = node->pos.z - prop->pos.z;
        square = (way.x * way.x) + (way.y * way.y) + (way.z * way.z);
        distance = mathSqrt(square);
        if (distance < 0.001f) {
            askState(chr, 6);
            prop->timer = 1.0f;
            return;
        }
        if (distance > 5.0f) {
            START_IF_NOT(38, 0.2f, 0.5f)
            sub_158F80(prop, ball, 0);
        } else {
            START_IF_NOT(37, 0.2f, 1.0f)
            sub_159150(prop, &lane, 0);
        }
        STEP_ALONG(way, square, distance)
        return;
    }
    case 10: {
        Prop *item = propFindByName('BTL0' + chr->index);
        if (!item)
            break;
        item->parent = prop->obj;
        item->node = prop->obj->bones->hand[1];
        prop->health = prop->maxHealth = 0.01f;
        prop->flags |= 0x61;
        sub_1BA130(chr, 0);
        switch (chr->index) {
        case 1:
            ANIMATE_ITEM(0.1f, 0.4f, 0.0f, 180.0f)
            sub_5F460(prop, 259, 0.0f, 1.0f);
            sub_DA280(chr, sub_9CC40(1062), 1);
            break;
        case 2:
            ANIMATE_ITEM(0.1f, 0.2f, 0.1f, 180.0f)
            sub_5F460(prop, 261, 0.0f, 1.0f);
            sub_DA280(chr, sub_9CC40(1016), 1);
            break;
        case 3:
            ANIMATE_ITEM(0.1f, 0.2f, 0.1f, 180.0f)
            sub_5F460(prop, 263, 0.0f, 1.0f);
            sub_DA280(chr, sub_9CC40(1060), 1);
            break;
        case 4:
            ANIMATE_ITEM(0.1f, 0.2f, 0.1f, 180.0f)
            sub_5F460(prop, 265, 0.0f, 1.0f);
            sub_DA280(chr, sub_9CC40(1027), 1);
            break;
        case 5:
            ANIMATE_ITEM(0.1f, 0.2f, 0.1f, 180.0f)
            sub_5F460(prop, 265, 0.0f, 1.0f);
            sub_DA280(chr, sub_9CC40(1038), 1);
            break;
        }
        askState(chr, 11);
        break;
    }
    case 11:
        switch (chr->index) {
        case 1:
            START_IF_NOT(259, 0.0f, 1.0f)
            break;
        case 2:
            START_IF_NOT(261, 0.0f, 1.0f)
            break;
        case 3:
            START_IF_NOT(263, 0.0f, 1.0f)
            break;
        case 4:
        case 5:
            START_IF_NOT(265, 0.0f, 1.0f)
            break;
        }
        return;
    case 12: {
        int node = -1;
        switch (chr->index) {
        case 1:
            node = 1169;
            chr->unk9DC = 1243;
            break;
        case 2:
            node = 1245;
            chr->unk9DC = 1242;
            break;
        case 3:
            node = 1142;
            chr->unk9DC = 1142;
            break;
        case 4:
            node = 1098;
            chr->unk9DC = 9024;
            break;
        }
        chr->step = 0;
        chr->nextState = 13;
        prop->health = prop->maxHealth = 0.1f;
        SCRIPT_GO_TO(chr, sub_9CC40(dword_520C60[chr->index - 1][chr->step]));
        sub_DA280(chr, sub_9CC40(node), 1);
        sub_1BA130(chr, 0);
        sub_15AB80(prop, 1);
        sub_15B1B0(prop, 1);
        speed = (syncRand() * 2.3283064e-10f) * 0.2f + 1.0f;
        sub_5F460(prop, 3069, 0.0f, speed);
        return;
    }
    case 13:
        sub_15F0D0(prop);
        if (chr->flags28 & 1) {
            scriptPutAside(chr);
            sub_17570(chr, 32);
            return;
        }
        if (sub_15D500(prop, chr->unk684)) {
            chr->step++;
            if (dword_520C60[chr->index - 1][chr->step] == -1)
                chr->step = 0;
            SCRIPT_GO_TO(chr, sub_9CC40(dword_520C60[chr->index - 1][chr->step]));
        } else if (sub_59DD0(prop->obj)) {
            speed = (syncRand() * 2.3283064e-10f) * 0.2f + 1.0f;
            if (prop->unk20C)
                sub_5F460(prop, 3069, 0.0f, speed);
            else
                sub_5F460(prop, 38, 0.333f, speed);
        }
        sub_15F0D0(prop);
        sub_15CD00(prop);
        return;
    case 14:
        if (sub_15D500(prop, chr->unk684)) {
            sub_5F460(prop, 433, 0.0f, 1.0f);
            if (prop->unk20C) {
                prop->unk20C->parent = 0;
                prop->unk20C->unk128 = 0;
                prop->unk20C->node = -1;
                prop->unk20C->pos.y = sub_C38F0(sub_87800(prop->roomNum, 1), (Wall **)sub_87840(prop->roomNum, 1), g_roomObjs[prop->roomNum]->obj->shownParts, &prop->pos, 0.0f, 0);
            }
        } else {
            sub_15F0D0(prop);
            if (chr->flags28 & 1) {
                scriptPutAside(chr);
                sub_17570(chr, 32);
                break;
            }
        }
        sub_15CD00(prop);
        return;
    }
}

void sub_2B3E90(Chr *chr, Prop *prop)
{
    Vec3 dir;
    Damage hit;
    Prop *p;
    dir.x = 0.0f;
    dir.y = -1.0f;
    dir.z = 0.0f;
    sub_EFBD0(45, 23, &prop->pos, &dir, 0, prop, 0.0f, 1);
    sub_1129B0(prop->unk20C);
    sub_DA280(chr, sub_9CC40(dword_520D00[chr->index % 4]), 1);
    prop->flags &= ~0x4000061;
    askState(chr, 1);
    p = propFindByName(chr->unk9DC);
    if (p) {
        hit.amount = 1.0f;
        hit.target = p;
        hit.weapon = prop;
        hit.type = 23;
        hit.direction = &dir;
        sub_243370(&hit);
    }
}

/* a gun nearby that nobody has taken: a guess */
Prop *sub_2B3F80(Prop *prop)
{
    int i;
    for (i = 0; i < dword_7A36C8; i++) {
        Prop *p = dword_7A3560[i];
        Unit *unit = p->unit;
        if (unit && unit->nodeId != -1) {
            PathNode *n = sub_9CCA0(unit->nodeId);
            if (unit->state == 5 && !(g_pathNodes[sub_9CC40(n->index)].flags & 0x40000000)) {
                if (SQ(p->pos.x - prop->pos.x) + SQ(p->pos.y - prop->pos.y) + SQ(p->pos.z - prop->pos.z) < 225.0f)
                    return p;
            }
        }
    }
    return 0;
}

/* wander from path node to path node */
void sub_2B4260(Prop *prop)
{
    Chr *chr = prop->chr;
    int id;
    scriptUpdate(chr);
    if (chr->unkB30 > 2.0f)
        chr->unkAD0 = chr->unkB14 * 0.9f;
    else
        chr->unkAD0 = chr->unkB14;
    chr->flags28 |= 0x40000;
    switch (chr->state) {
    case 0:
        scriptSetState(chr, 1);
        break;
    case 1:
        id = sub_6A8B0(0xE0002814, &chr->prop->pos);
        if (!id)
            id = sub_6A8B0(0xE0005028, &chr->prop->pos);
        if (!id)
            id = sub_6A8B0(0xE0006400, &chr->prop->pos);
        if (dword_7B6664 == 1)
            id = g_pathNodes[chr->node].id;
        else {
            while (id <= 0 || id == g_pathNodes[chr->node].id)
                id = g_pathNodes[syncRand() % dword_7B6664].id;
        }
        SCRIPT_GO_TO(chr, sub_9CC40(id));
        scriptSetState(chr, 2);
        break;
    case 2:
        if (sub_15D500(prop, chr->unk684)) {
            if (byte_7DE456 == 18) {
                Prop *p = dword_715F3C[chr->node].unk00;
                if (p && (p->flags & 1)) {
                    chr->unkAF0 = p;
                    sub_17570(chr, 0x400000);
                    return;
                }
            }
            scriptSetState(chr, 1);
        }
        break;
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

/* walk between two path nodes */
void sub_2B4060(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    if (chr->unk684 == -1) {
        switch (sub_9A4C0(chr->node)) {
        case 1002:
            SCRIPT_GO_TO(chr, sub_9CC40(1006));
            break;
        case 1006:
        case 1007:
            SCRIPT_GO_TO(chr, sub_9CC40(1002));
            break;
        }
    }
    if (sub_15D500(prop, chr->unk684)) {
        switch (sub_9A4C0(chr->unk684)) {
        case 1002:
            SCRIPT_GO_TO(chr, sub_9CC40(1006));
            break;
        case 1006:
            SCRIPT_GO_TO(chr, sub_9CC40(1002));
            break;
        }
    }
    sub_15B1B0(prop, 1);
    sub_1594E0(prop);
    sub_15CD00(prop);
}

/* wander; towards what is wanted in some modes */
void sub_2B4510(Prop *prop)
{
    Chr *chr = prop->chr;
    int node;
    scriptUpdate(chr);
    if (!(chr->fx.flags & 4) && !(chr->flags28 & 0x2000)) {
        sub_15B1B0(prop, 1);
        chr->flags28 &= ~0x10000000;
        sub_17570(chr, 8);
        return;
    }
    if (chr->unk044 == 1)
        playIfNot(prop, 275, 0.3f, 1.0f);
    else if (byte_7DE455 == 10)
        playIfNot(prop, 54, 0.3f, 0.8f);
    else if (chr->unkB04 < 5)
        playIfNot(prop, 38, 0.3f, 1.2f);
    else
        playIfNot(prop, 54, 0.3f, 1.2f);
    switch (chr->state) {
    case 0:
        scriptSetState(chr, 1);
        break;
    case 1:
        node = chr->node;
        if (byte_7DE455 == 2) {
            if (chr->unk080)
                node = sub_1607D0(prop);
        } else if (byte_7DE455 != 10 && chr->unkB04 <= 5) {
            if (dword_7A3604 > 0) {
                node = !chr->target || chr->target->kind != 8 || (chr->target->chr->fx.flags & 4) ? dword_7A2B70[0] :
                    chr->unkAF4 > SQ(prop->pos.x - g_pathNodes[dword_7A2B70[0]].pos.x) + SQ(prop->pos.y - g_pathNodes[dword_7A2B70[0]].pos.y)
                        + SQ(prop->pos.z - g_pathNodes[dword_7A2B70[0]].pos.z) ? dword_7A2B70[0] : chr->target->chr->node;
            } else if (chr->target && chr->target->kind == 8)
                node = chr->target->chr->node;
        }
        if (node == chr->node)
            node = syncRand() % dword_7B6664;
        SCRIPT_GO_TO(chr, node);
        scriptSetState(chr, 2);
        break;
    case 2:
        node = chr->unk684;
        sub_15B1B0(prop, 1);
        if (sub_15D500(prop, node)) {
            chr->target = 0;
            scriptSetState(chr, 1);
        }
        sub_15D470(prop);
        break;
    }
    if ((chr->flags28 & 0x2000) && chr->unkB30 > 10.0f)
        sub_17570(chr, 8);
}

#define IS_MODE(m) ((m) == 15 || (m) == 16 || (m) == 11 || (m) == 10)

/* puts a character back into the game. */
void sub_2B4C70(Prop *prop)
{
    Chr *chr = prop->chr;
    int num = chr - g_chrs;
    Vec3 from, to, place;
    if (!sub_35CF80(chr))
        return;
    if (dword_7DE474 && !chr->score) {
        prop->flags &= ~0x60;
        return;
    }
    sub_DA2A0(chr, 1);
    sub_2B0500(prop);
    chr->target = 0;
    chr->flags24 = 1;
    prop->armour = prop->health = prop->maxHealth = sub_B9A90(prop);
    chr->maxArmour = difficultyValueB();
    chr->armour = 0.0f;
    chr->unk9C0 = 0;
    chr->unkAD0 = chr->unkB14;
    if (!(byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48)) || dword_6F11B0) {
        PathNode *node;
        chr->unkB70 = 3.4028235e38f;
        node = sub_2B0770(prop);
        if (!node)
            node = sub_160B80(chr);
        sub_2B05A0(prop, node, &place);
        prop->pos.x = place.x;
        prop->pos.y = place.y;
        prop->pos.z = place.z;
        prop->unk0C4 = prop->heading = node->heading;
        sub_15AB80(prop, 1);
        from.x = prop->pos.x;
        from.y = prop->pos.y;
        from.z = prop->pos.z;
        sub_C5A50(num, &prop->pos, &from, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, &to, 0, 1, 0);
        sub_C5A50(num, &from, &to, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 1, 0);
        prop->pos.x = to.x;
        prop->pos.y = to.y;
        prop->pos.z = to.z;
        chr->neckHeight = chr->unkB70 = sub_C3E60(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0);
        chr->unkACC = node->flags & 0x800 ? node : 0;
    }
    prop->prevPos.x = prop->pos.x;
    prop->prevPos.y = prop->pos.y;
    prop->prevPos.z = prop->pos.z;
    chr->shotPos.x = prop->pos.x;
    chr->shotPos.y = prop->pos.y;
    chr->shotPos.z = prop->pos.z;
    if (chr->def && (chr->def->flags & 0x100) && chr->target)
        sub_158DB0(prop, 1);
    chr->progressPos.x = prop->pos.x;
    chr->progressPos.y = prop->pos.y;
    chr->progressPos.z = prop->pos.z;
    chr->flagsAB0 = 0;
    chr->nextState = 0;
    chr->state = 0;
    chr->unkADC = 0;
    chr->unkBAC = 0;
    chr->unkB38 = 0.0f;
    sub_9FBE0(prop);
    sub_15AB80(prop, 1);
    chr->flags28 &= ~0x100;
    if (!((g_gameFlags & 0x40) && (IS_MODE(dword_7DE470) || dword_7DE470 == 19 || dword_7DE470 == 17)))
        sub_126740(&chr->fx);
    if (byte_7DE455 == 5) {
        if (dword_7A2BC8 & (1 << chr->index))
            sub_126260(&chr->fx, 0);
        else
            sub_17570(chr, 0x800);
    } else if (chr->flags28 & 0x10000000)
        sub_126260(&chr->fx, 0);
    else
        chr->fx.flags &= ~4;
    if (byte_7DE456 != 8)
        sub_58D30(chr);
    if (byte_7DE455 != 3) {
        if (byte_7DE455 == 9 && (g_gameFlags & 0x40) && (IS_MODE(dword_7DE470) || dword_7DE470 == 17)) {
            prop->flags &= ~0x61;
            sub_17570(chr, 0x1000000);
        } else if (byte_7DE455 == 9 && (g_gameFlags & 0x40) && dword_7DE470 == 19) {
            prop->flags &= ~0x61;
            sub_17570(chr, 0x10000000);
        } else if (byte_7DE455 == 9 && byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48)) {
            if (dword_6F11B0) {
                IdSet *set = sub_6BD30();
                if (set->count > 0 && set->item[0] > 0) {
                    int n = syncRand() % set->count;
                    int item = set->item[n];
                    chr->unk094 = item;
                    chr->unk54C[item] = 1;
                    sub_1B9CF0(chr, chr->unk094);
                }
                sub_5F460(prop, 37, 0.0f, 1.0f);
                sub_17570(chr, 0x8000);
            } else {
                sub_5F460(prop, 37, 0.0f, 1.0f);
                sub_17570(chr, 0x10000);
            }
        } else {
            switch (chr->unk044) {
            case 0:
                sub_5F460(prop, 37, 0.0f, 1.0f);
                sub_17570(chr, 0x40000);
                break;
            case 1:
            case 2:
                sub_5F460(prop, 37, 0.0f, 1.0f);
                sub_17570(chr, 16);
                break;
            default:
                sub_5F460(prop, 37, 0.0f, 1.0f);
                sub_17570(chr, 0x40000);
                break;
            }
        }
    } else {
        sub_5F460(prop, 37, 0.0f, 1.0f);
        if (!chr->unk094)
            sub_17570(chr, 0x40000);
        else
            sub_17570(chr, 0x100000);
    }
    if (dword_7DE30C != 7)
        chr->flags2C |= 4;
}

#define RANDOM() (syncRand() * 2.3283064e-10f)
#define RANDOM_UP_TO(most) ((int)(unsigned int)(RANDOM() * ((float)(most)) + 0.5f))      /* 0 to most, rounded */

/* make the computer's characters, share them out, and choose who starts with the special part in two of the games. Names are guesses */
void sub_2B51E0(void)
{
    int i, who;
    if (dword_7A2958 > 0) {
        for (i = 0; i < dword_7A2958; i++) {
            dword_7A2D00[i] = sub_DAC30(byte_7DE414[g_numPlayers + i], byte_7DE414[g_numPlayers + i], g_numPlayers + i, 0.0f, 0.0f, 0.0f, 0.0f, -1, 1, byte_7DE444[g_numPlayers + i]);
            sub_D7570(dword_7A2D00[i]->chr);
            sub_15BCA0(dword_7A2D00[i]);
        }
        if (dword_7A2958 > 0) {
            if (sub_275620()) {
                sub_2B1680();
                sub_274590();
            } else if (byte_7DE455 == 3)
                sub_274210();
            if (!dword_6B7AA8)
                sub_27C4A0();
        }
    }
    if (byte_7DE455 == 5) {
        who = 0;
        if (dword_74C37C > g_numPlayers) {
            who = g_numPlayers + RANDOM_UP_TO(dword_74C37C - g_numPlayers - 1);
        } else if (netIsActive() && netIsHost()) {
            int n = sub_356940();
            who = syncRand() % n;
        } else if (!netIsActive()) {
            who = syncRand() % g_numPlayers;
            sub_126260(&g_chrs[who].fx, 0);
        }
        dword_7A2BC8 = 1 << who;
    }
    if (byte_7DE456 == 18 && !dword_7DE320) {
        Prop *p;
        if (dword_74C37C > g_numPlayers)
            p = g_chrs[g_numPlayers].prop;
        else
            p = g_players[syncRand() % g_numPlayers].prop;
        dword_7DE320 = p;
        sub_120F70(&g_chrs[p->chr->index].fx);
    }
}

/* take another weapon that suits the distance to the target: kinds 1 and 2 beyond 25, 0 and 2 below 8. A guess. */
void sub_2B53F0(Prop *prop)
{
    Chr *chr = prop->chr;
    int least = 100;
    int count = sub_2B1B60(prop);
    int best = -1;
    IdSet *set = sub_6BD30();
    int i;
    if (chr->target && count > 1 && chr->unk094) {
        if (chr->unkAF4 > 625.0f) {
            if (dword_4ECA78[chr->gun[1].weapon].kind)
                return;
            for (i = 0; i < set->count; i++) {
                ItemInfo *item = &dword_4FA128[set->item[i]];
                if (chr->unk54C[set->item[i]] && item->unk08 < least && dword_4ECA78[item->weapons[1]].kind > 0 && dword_4ECA78[item->weapons[1]].kind <= 2
                    && sub_1BA410(chr, set->item[i], 0)) {
                    best = set->item[i];
                    least = dword_4FA128[best].unk08;
                }
            }
            if (best > 0) {
                sub_5C1C0(prop->obj, 2, 0.1f);
                chr->unk094 = best;
            }
        } else if (chr->unkAF4 < 64.0f) {
            switch (dword_4ECA78[chr->gun[1].weapon].kind) {
            case 1:
                break;
            default:
                return;
            }
            for (i = 0; i < set->count; i++) {
                ItemInfo *item = &dword_4FA128[set->item[i]];
                if (chr->unk54C[set->item[i]] && item->unk08 < least) {
                    switch (dword_4ECA78[item->weapons[1]].kind) {
                    case 0:
                    case 2:
                        if (sub_1BA410(chr, set->item[i], 0)) {
                            best = set->item[i];
                            least = dword_4FA128[best].unk08;
                        }
                        break;
                    }
                }
            }
            if (best > 0) {
                sub_5C1C0(prop->obj, 2, 0.1f);
                chr->unk094 = best;
            }
        }
    }
}

/* fetches a weapon, or goes from place to place until there is one.
   A guess: the choice of the next state stands twice in state 0, for no weapon found and for one without a place; only so its 2 stays in edi, in state 1 as well (0x2B58B9, 0x2B5949).
   Which copy of a joined ending stays (0x2B5884, 0x2B59C5) depends on how the states are left: every way of state 0 by its own break, state 1 by return, state 2 with the question for no place first,
   the last state without a break. The bytes ask for this, the original does not show the words themselves;
   where the return of state 1 stands is not shown either: behind its last arm alone it gives the same bytes.
   State 4 has an arm of its own for each kind of game: the original asks for 3, 2 and 6 one by one (0x2B5B3C). */
void sub_2B55D0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 1);
    scriptAdvance(chr);
    if (!seen) {
        if (chr->unkB34 < 0.3f)
            seen = 1;
    } else
        chr->unkB34 = 0.0f;
    if (chr->flags28 & 8)
        scriptSetState(chr, 4);
    if (chr->index == dword_7A3500) {
        sub_2B4870(prop);
        if (chr->target && chr->target->kind == 8 && sub_15E120(chr, 0) && chr->unkAF4 < 900.0f) {
            if (sub_27D510(chr))
                scriptSetState(chr, 4);
            if (chr->gun[1].prop || chr->gun[0].prop) {
                if (dword_4FA128[chr->unk094].unk04 - (chr->unkB04 <= 5 ? 3 : 1) <= dword_4FA128[chr->target->chr->unk094].unk04)
                    scriptSetState(chr, 4);
                else if (prop->health > chr->target->health * 1.3f)
                    scriptSetState(chr, 4);
            }
        }
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
        return;
    }
    switch (chr->state) {
    case 0:
        chr->unkAF0 = sub_2B12F0(prop, 0);
        if (chr->unkAF0) {
            Pickup *pickup = chr->unkAF0->pickup;

            if (pickup->node >= 0) {
                SCRIPT_GO_TO(chr, pickup->node);
                scriptSetState(chr, 1);
                break;
            }
            if (!chr->unk094)
                scriptSetState(chr, 2);
            else
                scriptSetState(chr, 4);
            break;
        }
        if (!chr->unk094)
            scriptSetState(chr, 2);
        else
            scriptSetState(chr, 4);
        break;
    case 1: {
        Prop *item = chr->unkAF0;
        Pickup *pickup = chr->unkAF0->pickup;
        if (item && pickup && (item->flags & 1) && !(item->flags & 0x80000000)) {
            if (sub_15D500(prop, pickup->node)) {
                sub_15D470(prop);
                scriptSetState(chr, 0);
                break;
            }
            if (chr->index == dword_7A3500)
                sub_2B4870(prop);
            if (chr->target && sub_161730(prop, &chr->target->pos, chr->unk9BC)) {
                if (seen)
                    chr->flags28 = (chr->flags28 & ~0x40000) | 2;
            } else
                chr->flags28 |= 0x40000;
            if (chr->unk094 && (U8(prop->obj, 0xD0) & 1))
                sub_5C1C0(prop->obj, 2, 0.4f);
        } else {
            chr->unkAF0 = 0;
            scriptSetState(chr, 0);
        }
        return;
    }
    case 2: {
        int count = sub_15BE50();
        NamedObj *place;
        if (count <= 0) {
            sub_17570(chr, 16);
            break;
        }
        place = sub_15BE60(syncRand() % count);
        if (place->name >= 8000 && place->name < 8350) {
            SCRIPT_GO_TO(chr, sub_9CC40(g_pathPickupNodes[place->name - 8000].index));
        } else {
            SCRIPT_GO_TO(chr, place->name);
        }
        if (chr->unk684 >= 0) {
            sub_15B1B0(prop, 1);
            scriptSetState(chr, 3);
        }
        break;
    }
    case 3:
        if (sub_15D500(prop, chr->unk684)) {
            if (sub_2B2390()) {
                sub_17570(chr, 16);
                break;
            }
            scriptSetState(chr, 0);
        }
        break;
    case 4:
        chr->unkAF0 = 0;
        if (byte_7DE455 == 5) {
            if (dword_7A2BC8 & (1 << chr->index))
                sub_17570(chr, 0x2000);
            else
                sub_17570(chr, 0x800);
        } else if (byte_7DE455 == 3)
            sub_17570(chr, 16);
        else if (byte_7DE455 == 2)
            sub_17570(chr, 16);
        else if (byte_7DE455 == 6)
            sub_17570(chr, 0x4000);
        else
            sub_17570(chr, 16);
    }
}

/* looks for players who stand still and touches them: a guess (the state 4 waits until the player's effect has flag 4) */
void sub_2B5B90(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    sub_15B1B0(prop, 1);
    if (!modelIsPlaying(prop, 54) || sub_59DD0(prop->obj))
        sub_1594E0(prop);
    switch (chr->state) {
    case 0:
        scriptSetState(chr, 1);
        chr->target = sub_27BA40(prop, 0);
        break;
    case 1: {
        int node = -1;
        if (chr->target)
            node = sub_6A9F0(g_pathNodes[chr->target->chr->node].room);
        if (node != -1) {
            SCRIPT_GO_TO(chr, node);
        } else {
            int id = sub_6A8B0(0xE0005028, &chr->prop->pos);
            if (!id)
                id = sub_6A8B0(0xE0002814, &chr->prop->pos);
            if (!id)
                id = sub_6A8B0(0xE0006400, &chr->prop->pos);
            while (id <= 0 || id == chr->node)
                id = g_pathNodes[syncRand() % dword_7B6664].id;
            SCRIPT_GO_TO(chr, sub_9CC40(id));
        }
        scriptSetState(chr, 2);
        chr->unkB30 = 0.0f;
        break;
    }
    case 2: {
        Prop *found = sub_2B1BE0(prop);
        if (found) {
            chr->target = found;
            scriptSetState(chr, 3);
            break;
        }
        found = sub_27BA40(prop, 1);
        if (found) {
            chr->target = found;
            SCRIPT_GO_TO(chr, found->chr->node);
        } else if (!chr->target)
            chr->target = sub_27BA40(prop, 0);
        if (sub_15D500(prop, chr->unk684)) {
            if (seen && chr->target && chr->node == chr->target->chr->node)
                scriptSetState(chr, 4);
            else
                scriptSetState(chr, 1);
        } else {
            if (!seen)
                chr->unkB30 = 0.0f;
            if (chr->unkB30 > 0.5f)
                scriptSetState(chr, 1);
        }
        break;
    }
    case 3: {
        Prop *found = sub_2B1BE0(prop);
        if (found) {
            chr->target = found;
            chr->unkB30 = 0.0f;
        } else if (chr->unkB30 > 2.0f || !chr->target) {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 2);
            break;
        }
        SCRIPT_GO_TO(chr, chr->target->chr->node);
        if (sub_15D500(prop, chr->unk684)) {
            if (chr->target && chr->node == chr->target->chr->node)
                scriptSetState(chr, 4);
            else
                scriptSetState(chr, 1);
        } else if (chr->target && (chr->target->chr->fx.flags & 4))
            scriptSetState(chr, 1);
        break;
    }
    case 4:
        chr->unk030.x = chr->target->pos.x;
        chr->unk030.y = chr->target->pos.y;
        chr->unk030.z = chr->target->pos.z;
        if (chr->target->chr->fx.flags & 4)
            scriptSetState(chr, 1);
        if (chr->node != chr->target->chr->node)
            scriptSetState(chr, 2);
        break;
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

/* the nearest pick-up of the list at 0x7A2C60 that is not its team's; one that another of its team goes to counts as far away */
Prop *sub_2B60A0(Prop *prop)
{
    Chr *chr = prop->chr;
    float least = 3.4028235e38f;
    Prop *best = 0;
    int i;
    for (i = 0; i < sub_160AF0(); i++) {
        Prop *item = dword_7A2C60[i].prop;
        if (item->pickup->team != chr->team) {
            float dist = SQ(chr->prop->pos.x - item->pos.x) + SQ(chr->prop->pos.y - item->pos.y) + SQ(chr->prop->pos.z - item->pos.z);
            if (sub_2B1E30(prop, item))
                dist *= 1.0e10f;
            if (least > dist) {
                least = dist;
                best = item;
            }
        }
    }
    return best;
}

/* goes from one of those pick-ups to the next and stands there until it is its team's */
void sub_2B6170(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen, recent;
    recent = sub_15E120(chr, 1);
    scriptAdvance(chr);
    sub_2B4870(prop);
    seen = recent;
    if (!recent) {
        if (chr->unkB34 < 0.3f)
            recent = 1;
    } else
        chr->unkB34 = 0.0f;
    if (!chr->gun[1].prop && !sub_2B2390()) {
        sub_17570(chr, 0x40000);
        return;
    }
    switch (chr->state) {
    case 0:
        scriptSetState(chr, 1);
        chr->flags28 |= 0x20000;
        chr->unkAF0 = 0;
        break;
    case 1: {
        Prop *item;
        sub_1594E0(prop);
        sub_15CD00(prop);
        item = sub_2B60A0(prop);
        if (item && item->pickup->node != chr->node) {
            chr->unkAF0 = item;
            SCRIPT_GO_TO(chr, item->pickup->node);
        } else {
            chr->unkAF0 = dword_7A2C60[syncRand() % sub_160AF0()].prop;
            SCRIPT_GO_TO(chr, chr->unkAF0->pickup->node);
        }
        chr->flags28 |= 0x20000;
        scriptSetState(chr, 2);
        break;
    }
    case 2:
        if (sub_15D500(prop, chr->unk684)) {
            Prop *item = chr->unkAF0;
            chr->unk030.x = item->pos.x;
            chr->unk030.y = item->pos.y;
            chr->unk030.z = item->pos.z;
            scriptSetState(chr, 3);
            chr->flags28 &= ~0x40000;
            chr->unkB30 = 0.0f;
        }
        sub_1594E0(prop);
        sub_15CD00(prop);
        if (chr->target && sub_161730(prop, &chr->target->pos, chr->unk9BC)) {
            if (seen)
                chr->flags28 = (chr->flags28 & ~0x40000) | 2;
        } else
            chr->flags28 |= 0x40000;
        if (U8(prop->obj, 0xD0) & 1)
            sub_5C1C0(prop->obj, 2, 0.4f);
        break;
    case 3: {
        Pickup *pickup = chr->unkAF0->pickup;
        if (chr->unkB30 > 2.0f && sub_2B60A0(prop)) {
            scriptSetState(chr, 1);
            break;
        }
        if (pickup->team != chr->team && SQ(prop->pos.x - chr->unkAF0->pos.x) + SQ(prop->pos.z - chr->unkAF0->pos.z) > SQ(0.4f)) {
            Prop *item = chr->unkAF0;
            chr->unk030.x = item->pos.x;
            chr->unk030.y = item->pos.y;
            chr->unk030.z = item->pos.z;
            sub_15B1B0(prop, 1);
            sub_1594E0(prop);
            sub_15CD00(prop);
        } else {
            if (recent) {
                if (chr->target) {
                    sub_158DB0(prop, 0);
                    chr->flags28 &= ~0x40000;
                    if (chr->unkAF4 < 64.0f) {
                        sub_17570(chr, 4);
                        return;
                    }
                }
            } else {
                if (!pathFindPickupNode(g_pathNodes[chr->node].id))
                    sub_159300(prop, g_pathNodes[chr->node].heading, 0);
                chr->flags28 |= 0x40000;
            }
            chr->unk030.x = prop->pos.x;
            chr->unk030.y = prop->pos.y;
            chr->unk030.z = prop->pos.z;
            sub_27C9A0(prop);
        }
        if (U8(prop->obj, 0xD0) & 1)
            sub_5C1C0(prop->obj, 2, 0.4f);
        if (recent)
            chr->flags28 |= 2;
        break;
    }
    }
    if (chr->state != 3 && (chr->flags28 & 1)) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

void sub_2B6630(int who, int node)
{
    Chr *chr = &g_chrs[who];
    int i;
    for (i = 0; i < dword_75F6E8; i++) {
        if (dword_75F5F8[i] == node) {
            Prop *p = dword_75F670[i];
            if (p && p->kind == 0x40) {
                sub_BF360(p);
                sub_64460(chr, 1);
                sub_2B26F0(p);
                propFree(p);
                i--;
            }
        }
    }
}

/* go to its node and shoot on the way. */
void sub_2B66A0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 1);
    scriptAdvance(chr);
    if (chr->index == dword_7A3500)
        sub_2B4870(prop);
    if (!seen) {
        if (chr->unkB34 < 0.3f)
            seen = 1;
    } else
        chr->unkB34 = 0.0f;
    switch (chr->state) {
    case 0:
        sub_15B1B0(prop, 1);
        chr->flags28 |= 0x20000;
        scriptSetState(chr, 1);
        break;
    case 1:
        if (sub_15D500(prop, chr->unk684)) {
            chr->unkAF0 = 0;
            sub_17570(chr, 0x10);
            return;
        }
        sub_15B1B0(prop, 1);
        if (chr->target && sub_161730(prop, &chr->target->pos, chr->unk9BC)) {
            if (seen)
                chr->flags28 = (chr->flags28 & ~0x40000) | 2;
        } else
            chr->flags28 |= 0x40000;
        lowerWeapon(prop, chr);
        break;
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

#define PLAY(anim) sub_5F460(prop, anim, 0.0f, 1.2f)

/* to state 3 with its idle animation, and wait a moment there */
static __forceinline void waitNext(Prop *prop, Chr *chr)
{
    scriptWait(chr, 0.25f);
    scriptSetState(chr, 3);
    PLAY(1409);
}

/* the enemy that appears at one of four places, shoots from there and moves on. States: 0 begin, 1 hidden, 2 it appears, 3 stands, 4 attack, 5 and 7 on the way, 6 taunts(?), 8 shoots */
void sub_2B68B0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    chr->unk030.x = prop->pos.x;
    chr->unk030.y = prop->pos.y;
    chr->unk030.z = prop->pos.z;
    chr->flags28 |= 0x4000;
    sub_11F670(&chr->fx, 1.5f, 4.0f);
    chr->target = sub_22C410(chr);
    if (!chr->target) {
        scriptSetState(chr, 3);
        return;
    }
    switch (chr->state) {
    case 0:
        if ((chr->flagsAB0 & 0x20) || (chr->flagsAB0 & 0x40))
            scriptSetState(chr, 3);
        else
            scriptSetState(chr, 1);
        break;
    case 1:
        prop->health = prop->maxHealth = 0.1f;
        prop->flags &= ~0x61;
        break;
    case 2:
        sub_15CD00(prop);
        sub_15F0D0(prop);
        prop->health = prop->maxHealth = 0.1f;
        prop->flags |= 0x61;
        sub_1BA130(chr, 64);
        sub_DA280(chr, sub_9CC40(dword_520D00[chr->index % 4]), 1);
        sub_27C9A0(prop);
        if (chr->unkAF4 < 484.0f || chr->node == chr->unk684)
            waitNext(prop, chr);
        else {
            PLAY(1418);
            sub_15B1B0(prop, 1);
            scriptSetState(chr, 5);
        }
        break;
    case 5:
        if (sub_15D500(prop, chr->unk684) || (seen && chr->unkAF4 < 484.0f)) {
            sub_5F460(prop, 1416, 0.33f, 1.2f);
            scriptSetState(chr, 3);
        } else {
            if (!modelIsPlaying(prop, 1415) && !modelIsPlaying(prop, 1418))
                sub_5F460(prop, 1415, 0.33f, 1.2f);
            else if (sub_59DB0(prop, 1418))
                PLAY(1415);
            if (chr->flags28 & 1) {
                scriptPutAside(chr);
                sub_17570(chr, 32);
                return;
            }
            sub_15CD00(prop);
            sub_15F0D0(prop);
        }
        break;
    case 3:
        sub_158DB0(prop, 0);
        sub_15F0D0(prop);
        if (!seen) {
            chr->target = sub_22C410(chr);
            PLAY(1418);
            scriptSetState(chr, 5);
        } else if ((!modelIsPlaying(prop, 1409) && !modelIsPlaying(prop, 1410) && !modelIsPlaying(prop, 1416)) || sub_59DB0(prop, 1416))
            PLAY(1409);
        else if (sub_59DB0(prop, 1409) || sub_59DB0(prop, 1410)) {
            if (chr->unkB30 > chr->unk9E0 || chr->unkAF4 > 484.0f) {
                int next = (int)(randomFloat() * 5.0f + 0.5f);
                if (chr->unk9CC > 45.0f) {
                    int place = (int)(randomFloat() * 3.0f + 0.5f);
                    SCRIPT_GO_TO(chr, sub_9CC40(dword_520D10[place]));
                    PLAY(1418);
                    scriptSetState(chr, 7);
                }
                switch (next) {
                case 0:
                case 1:
                case 2:
                    if (randomFloat() > 0.5f)
                        PLAY(1422);
                    else
                        PLAY(1425);
                    scriptSetState(chr, 6);
                    chr->unkB30 = randomFloat();
                    break;
                case 3:
                    if (chr->unkAF4 < 225.0f) {
                        PLAY(1413);
                        scriptSetState(chr, 8);
                    }
                    break;
                case 4:
                    if (chr->node != chr->unk684) {
                        PLAY(1418);
                        scriptSetState(chr, 5);
                    }
                    break;
                case 5:
                    PLAY(1414);
                    sub_161430(prop, &chr->campPos);
                    scriptSetState(chr, 4);
                    break;
                case 6:
                    if (chr->unk9CC > 45.0f) {
                        int place = (int)(randomFloat() * 3.0f + 0.5f);
                        SCRIPT_GO_TO(chr, sub_9CC40(dword_520D10[place]));
                        PLAY(1418);
                        scriptSetState(chr, 7);
                    }
                    break;
                }
            } else if (modelIsPlaying(prop, 1410) || randomFloat() > 0.3f)
                PLAY(1409);
            else
                PLAY(1410);
        }
        break;
    case 4:
        chr->unk030.x = chr->campPos.x;
        chr->unk030.y = chr->campPos.y;
        chr->unk030.z = chr->campPos.z;
        sub_15CD00(prop);
        sub_15F0D0(prop);
        if (!modelIsPlaying(prop, 1414) && !modelIsPlaying(prop, 1419) && !modelIsPlaying(prop, 1407) && !modelIsPlaying(prop, 1406) && !modelIsPlaying(prop, 1417) && !modelIsPlaying(prop, 1408))
            PLAY(1414);
        else if (sub_59DB0(prop, 1414))
            PLAY(1406);
        else if (sub_59DB0(prop, 1408))
            waitNext(prop, chr);
        else if (sub_59DB0(prop, 1417)) {
            scriptSetState(chr, 5);
            PLAY(1415);
        } else if (sub_59DB0(prop, 1406) || sub_59DB0(prop, 1407)) {
            int next = (int)(randomFloat() * 7.0f + 0.5f);
            if (chr->unkAF4 < 484.0f)
                next = 0;
            switch (next) {
            case 0:
                PLAY(1408);
                break;
            case 1:
                if (chr->node != chr->unk684 || !seen)
                    PLAY(1417);
                break;
            case 2:
            case 3:
            case 4:
                PLAY(1406);
                break;
            default:
                PLAY(1407);
                break;
            }
        }
        break;
    case 7:
        if (sub_15D500(prop, chr->unk684))
            sub_2B3E90(chr, prop);
        else {
            if (sub_59DB0(prop, 1417) || sub_59DB0(prop, 1418) || !modelIsPlaying(prop, 1415))
                PLAY(1415);
            if (chr->flags28 & 1) {
                scriptPutAside(chr);
                sub_17570(chr, 32);
                return;
            }
            sub_15CD00(prop);
            sub_15F0D0(prop);
        }
        break;
    case 8:
        sub_158DB0(prop, 0);
        sub_15F0D0(prop);
        if (!modelIsPlaying(prop, 1413) && !modelIsPlaying(prop, 1404) && !modelIsPlaying(prop, 1403))
            PLAY(1413);
        else if (sub_59DB0(prop, 1413)) {
            chr->flags2C |= 0x400;
            chr->flags28 |= 2;
            chr->unk9FC = randomFloat() * 0.1f;
            PLAY(1404);
            sub_1BB5C0(prop, 0, 0, 0);
            sub_21910(3376, 2.5f, &prop->pos);
        } else if (sub_59DB0(prop, 1404))
            PLAY(1403);
        else if (sub_59DB0(prop, 1403))
            waitNext(prop, chr);
        break;
    case 6:
        sub_15CD00(prop);
        sub_15F0D0(prop);
        if (!modelIsPlaying(prop, 1422) && !modelIsPlaying(prop, 1420) && !modelIsPlaying(prop, 1421) && !modelIsPlaying(prop, 1425) && !modelIsPlaying(prop, 1423) && !modelIsPlaying(prop, 1424)) {
            if (randomFloat() > 0.5f)
                PLAY(1422);
            else
                PLAY(1425);
        } else if (sub_59DB0(prop, 1422))
            sub_5F460(prop, 1420, 0.0f, 1.0f);
        else if (sub_59DB0(prop, 1425))
            sub_5F460(prop, 1423, 0.0f, 1.0f);
        else if (sub_59DB0(prop, 1421) || sub_59DB0(prop, 1424)) {
            if (seen && chr->unkAF4 < 225.0f) {
                scriptSetState(chr, 8);
                PLAY(1413);
            } else
                waitNext(prop, chr);
        } else if (!modelIsPlaying(prop, 1421) && !modelIsPlaying(prop, 1424) && chr->unkB30 > 1.0f) {
            if (modelIsPlaying(prop, 1420) || modelIsPlaying(prop, 1422))
                PLAY(1421);
            else
                PLAY(1424);
        }
        break;
    }
}

void sub_2B7CC0(Prop *prop)
{
    Chr *chr = prop->chr;
    int node = sub_2B0320(prop);
    if (sub_2B25E0(prop))
        return;
    if (chr->index == dword_7A3500)
        sub_2B53F0(prop);
    if (chr->gun[1].prop) {
        chr->flags28 |= 0x40000;
        sub_5C1C0(prop->obj, 2, 0.4f);
    }
    if (sub_15E120(chr, 0)) {
        switch (byte_7DE455) {
        case 1:
            if (chr->unk080) {
                sub_17570(chr, 0x800);
                return;
            }
            if (chr->target && chr->target->kind == 0x40 && sub_274330(5)
                && (byte_7DE455 == 10 || !chr->target || chr->target->kind != 0x40 || chr->target->pickup->kind != 0x80))
                chr->target = sub_274510(5);
            if (chr->target && chr->target->kind == 8) {
                sub_17570(chr, 4);
                return;
            }
            break;
        default:
            if (chr->target->kind == 8 || chr->target->kind == 0x200) {
                sub_17570(chr, 4);
                return;
            }
            break;
        }
    }
    if (sub_2B4870(prop))
        return;
    if (sub_15D500(prop, node)) {
        float r = chr->flags2C & 0x100 ? 0.1f : 0.45f;
        if (chr->unk9B0 > r * r) {
            chr->unk030.x = chr->unk67C->pos.x;
            chr->unk030.y = chr->unk67C->pos.y;
            chr->unk030.z = chr->unk67C->pos.z;
            sub_15B1B0(prop, 1);
            return;
        }
        switch (byte_7DE455) {
        case 2:
        case 9:
            chr->unkAF0 = 0;
            sub_17570(chr, 0x40000);
            break;
        case 1:
            if (chr->unk080)
                sub_17570(chr, 0x800);
            else
                sub_17570(chr, 0x10);
            break;
        case 3:
            sub_17570(chr, 0x100000);
            break;
        }
    } else if (chr->unkB30 > 0.3f && (chr->flags28 & 1)) {
        chr->flagsAB8 = 4;
        sub_17570(chr, 32);
    }
}

static __forceinline int hasGun(Chr *chr)
{
    return chr->gun[1].prop || chr->gun[0].prop;
}

/* a character that fights at close range: it keeps its distance, hits everyone in front of it, and can hurt everyone round its target from far away */
void sub_2B7F30(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    MoveAnims *moves = &unk_520D68[dword_53A3C8[chr->type48].unk13];
    int second, anim, i;
    float reach;
    sub_15D470(prop);
    sub_15B1B0(prop, 4);
    sub_27D510(chr);
    if (!(chr->flags28 & 0x2000) && (!sub_124F30(&chr->fx) || chr->unkB04 < 5)) {
        if (chr->unk094 == 20) {
            if (!chr->unk044 && chr->unkB4C > sub_15A2D0(prop) && (((prop->room & 0xFFFF) && chr->unkAF4 <= 81.0f) || !(prop->room & 0xFFFF)))
                chr->flags28 |= 2;
        } else if (seen && hasGun(chr) && !chr->unk044 && chr->unkB4C > sub_15A2D0(prop))
            chr->flags28 |= 2;
        if (!hasGun(chr)) {
            if (sub_267710(chr))
                return;
            second = 1;
        } else
            second = sub_2B0B10(chr);
        if (chr->state != 5 && chrIsGone(chr) && chr->unk094 != 54)
            scriptSetState(chr, 5);
        if (chr->index == dword_7A3500)
            sub_2B53F0(prop);
        if (chr->unk094 == 54)
            reach = 1.5f;
        else
            reach = second ? 20.0f : 10.0f;
        if (chrIsGone(chr)) {
            chr->unk030.x = prop->pos.x;
            chr->unk030.y = prop->pos.y;
            chr->unk030.z = prop->pos.z;
        } else {
            chr->unk030.x = chr->target->pos.x;
            chr->unk030.y = chr->target->pos.y;
            chr->unk030.z = chr->target->pos.z;
        }
        switch (chr->state) {
        case 0:
            if (animStateNearEnd(prop->obj, 0.333f) || sub_59D70(prop, 37)) {
                if (second) {
                    sub_5F460(prop, 483, 0.33f, 1.2f);
                    scriptSetState(chr, 3);
                } else if (chr->unk094 == 54) {
                    if (chr->unkAF4 > reach * reach)
                        sub_5F460(prop, 480, 0.33f, 1.2f);
                    else
                        sub_5F460(prop, 481, 0.33f, 1.2f);
                    scriptSetState(chr, 1);
                } else {
                    anim = moves->start.anims[syncRand() % moves->start.count];
                    sub_5F460(prop, anim, 0.33f, 1.2f);
                    scriptSetState(chr, 3);
                }
            }
            chr->unkB34 = 0.0f;
            chr->unk9E0 = 0.0f;
            break;
        case 1:
            if (sub_59DD0(prop->obj)) {
                if (modelIsPlaying(prop, 481) || modelIsPlaying(prop, 273)) {
                    Damage hit;
                    sub_B91F0(&hit);
                    hit.weapon = prop;
                    hit.attacker = prop;
                    hit.unk14 = 0;
                    hit.type = 0;
                    hit.unk4C = 0.7f;
                    hit.unk50 = 1.3f;
                    hit.amount = 0.5f;
                    if (sub_350E70(chr, 0x80))
                        hit.amount *= 2.0f;
                    for (i = 0; i < dword_74C37C; i++) {
                        Chr *other = dword_7A3580[i];
                        if (other == chr || SQ(other->prop->pos.x - prop->pos.x) + SQ(other->prop->pos.y - prop->pos.y) + SQ(other->prop->pos.z - prop->pos.z) > 2.25f)
                            continue;
                        if (sub_161630(prop, &other->prop->pos, 0.707f)) {
                            hit.target = other->prop;
                            hit.position = &other->prop->pos;
                            sub_BB6C0(&hit);
                        }
                    }
                }
                if (chr->unkAF4 < reach * reach)
                    sub_5F460(prop, 481, 0.0f, 1.2f);
                else if (chr->unkAF4 < (reach + 2.0f) * (reach + 2.0f))
                    sub_5F460(prop, 273, 0.0f, 1.2f);
                else
                    sub_5F460(prop, 480, 0.0f, 1.2f);
            }
            break;
        case 2:
            if (animStateNearEnd(prop->obj, 0.333f)) {
                if (second)
                    anim = 484;
                else
                    anim = moves->forward.anims[syncRand() % moves->forward.count];
                if (!modelIsPlaying(prop, anim) || !(g_animFlags[g_animIndex[anim]] & 1))
                    sub_5F460(prop, anim, 0.33f, 1.2f);
                if (chr->unkAF4 < reach * reach)
                    scriptSetState(chr, 3);
            }
            break;
        case 3:
            if (animStateNearEnd(prop->obj, 0.333f)) {
                if (second)
                    sub_5F460(prop, 483, 0.33f, 1.2f);
                else {
                    anim = moves->middle.anims[syncRand() % moves->middle.count];
                    if (sub_5B720(prop, anim, 0.75f, 0) & 2) {
                        if (!modelIsPlaying(prop, 456))
                            sub_5F460(prop, 456, 0.33f, 1.2f);
                        else
                            sub_5F460(prop, 459, 0.33f, 1.2f);
                    } else
                        sub_5F460(prop, anim, 0.33f, 1.2f);
                }
                if (chr->unkAF4 > (reach + 5.0f) * (reach + 5.0f))
                    scriptSetState(chr, 2);
                else if (chr->unkAF4 < (reach - 5.0f) * (reach - 5.0f))
                    scriptSetState(chr, 4);
            }
            break;
        case 4:
            if (animStateNearEnd(prop->obj, 0.333f)) {
                if (second)
                    anim = 485;
                else
                    anim = moves->back.anims[syncRand() % moves->back.count];
                if (!modelIsPlaying(prop, anim) || !(g_animFlags[g_animIndex[anim]] & 1))
                    sub_5F460(prop, anim, 0.33f, 1.2f);
                if (chr->unkAF4 > reach * reach)
                    scriptSetState(chr, 3);
            }
            break;
        case 5:
            if (!chrIsGone(chr))
                scriptSetState(chr, 3);
            playIfNot(prop, 37, 0.33f, 1.2f);
            if (second && chr->target && chr->unkB34 > chr->unk9E0) {
                if (!g_roomVisible[prop->roomNum] && !g_roomVisible[chr->target->roomNum]) {
                    Damage hit;
                    Vec3 centre, way;
                    sub_B91F0(&hit);
                    hit.type = 23;
                    hit.unk14 = 23;
                    hit.unk10 = chr;
                    hit.weapon = prop;
                    hit.attacker = prop;
                    hit.unk0C = prop;
                    hit.unk40 = 1;
                    centre.x = chr->target->pos.x;
                    centre.y = chr->target->pos.y;
                    centre.z = chr->target->pos.z;
                    for (i = 0; i < dword_74C37C; i++) {
                        Chr *other = dword_7A3580[i];
                        if (chr != other && !(other->flags24 & 8)) {
                            way.x = other->prop->pos.x - centre.x;
                            way.y = other->prop->pos.y - centre.y;
                            way.z = other->prop->pos.z - centre.z;
                            hit.direction = &way;
                            hit.unk34 = sqrt(way.x * way.x + way.y * way.y + way.z * way.z);
                            hit.amount = mathClamp(1.0f - SQ(hit.unk34 * 0.2f), 0.0f, 1.0f) * 6.0f;
                            if (hit.amount != 0.0f) {
                                hit.target = other->prop;
                                hit.position = &other->prop->pos;
                                if (other->team == chr->team)
                                    hit.amount *= 0.5f;
                                sub_BB6C0(&hit);
                            }
                        }
                    }
                }
                chr->unk9E0 = (randomFloat() + 2.0f) + chr->unkB34;
            }
            break;
        }
        if (chr->index == dword_7A3500 && chr->unkB34 > 2.0f)
            sub_2B4870(prop);
        if ((sub_59D70(prop, 485) || sub_59D70(prop, 483) || sub_59D70(prop, 484)) && sub_61570(prop, 0x200) && chr->state != 5) {
            sub_161D40(prop, 1, 0);
            chr->unk9E0 = (randomFloat() + 2.0f) + chr->unkB34;
        }
        if (!chr->target || (chr->target->chr->flags24 & 8)) {
            switch (byte_7DE455) {
            case 2:
            case 3:
            case 7:
                sub_17570(chr, 16);
                return;
            case 9:
                if (randomFloat() < 0.2f && hasGun(chr)) {
                    chr->unkAF0 = 0;
                    sub_17570(chr, 0x40000);
                    return;
                }
            default:
                if (byte_7DE456 != 18 || chr->target != dword_7DE320) {
                    sub_17570(chr, 16);
                    return;
                }
                break;
            }
        }
        if (seen)
            chr->unkB30 = 0.0f;
        else if (chr->unkB30 > 2.0f)
            sub_17570(chr, 16);
    } else {
        if (chr->target) {
            if (SQ(prop->pos.x - chr->target->pos.x) + SQ(prop->pos.z - chr->target->pos.z) < 4.0f) {
                sub_27C9A0(prop);
                return;
            }
            if (chr->node != chr->unk684 && !sub_15D500(prop, chr->unk684)) {
                SCRIPT_GO_TO(chr, chr->target->chr->node);
            }
            playIfNot(prop, 38, 0.333f, 1.5f);
        } else
            sub_17570(chr, 0x1000);
    }
}

/* may it use the second way to fire now? choice is the answer of sub_1B9340 */
static int sub_2B8F40(Prop *prop, FireChoice *choice)
{
    return (prop->chr->def->flags & 0x10) && choice->second2[1] && (!choice->second2[0] || syncRand() * 2.3283064e-10f < 0.35f);
}

#define RND (syncRand() * 2.3283064e-10f)
#define ANIM_FLAGS(anim) g_animFlags[g_animIndex[anim]]

/* a number from 0.5 to 1 with a random sign, by which it goes to the side while it fires: a guess */
static __forceinline void randomSide(Chr *chr)
{
    chr->unk9FC = (RND * 0.5f) + 0.5f;
    if (RND > 0.5f)
        chr->unk9FC *= -1.0f;
}

static __forceinline void normalize(Vec3 *v)
{
    float len = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (len > 1e-7f) {
        float scale = divSqrt(1.0f, len);
        v->x = scale * v->x;
        v->y = scale * v->y;
        v->z = scale * v->z;
    }
}

/* one shot, and one less of the burst */
static __forceinline void fireOnce(Prop *prop, Chr *chr, int hand, int mode)
{
    if (sub_1BB5C0(prop, hand, mode, 1)) {
        chr->unkBAC--;
        if (chr->unkBAC <= 0)
            chr->unkBAC = 0;
    }
}

/* a character without a player fires. The test for 0x200000 never holds: the original negates the flags before it takes the bit */
void sub_2B8F90(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 0);
    int held = 0;
    FireChoice choice;
    if (ANIM_FLAGS(prop->obj->slot[0].anim) & ((__int64)0x100000 << 32))
        held = 1;
    if (prop->obj->blend > 0.0f && (ANIM_FLAGS(prop->obj->slot[1].anim) & ((__int64)0x100000 << 32)))
        held = 1;
    if ((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 8)
        held = 0;
    if (dword_7B0C7C->state == 0x100 && (!chr->def->flags & 0x200000))
        return;
    if (((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 1) && !sub_59E00(prop, (__int64)0x8000 << 32))
        return;
    sub_1BE870(prop, 1);
    sub_1BE870(prop, 0);
    if ((chr->flags28 & 2) && chr->unkC14) {
        sub_244F30(chr->unkC14, chr->unkC14->unit->gun, 0, 0, 3, chr);
        return;
    }
    if (sub_1B6A00(chr))
        sub_159F20(prop);
    if (modelIsPlaying(prop, 53) || modelIsPlaying(prop, 52))
        return;
    if (!chr->gun[1].prop && chr->unk094 != 66 && chr->unk094 != 67)
        return;
    if (netIsActive() && !sub_358560(prop)) {
        paneBroken(prop);
        return;
    }
    if (sub_59E00(prop, (__int64)0x2000 << 32))
        return;
    if (held && !chr->unkADC && !(chr->flags2C & 0x400))
        return;
    if (!(chr->flags28 & 2)) {
        if (held)
            goto fire;
        return;
    }
    if (!held) {
        int burst;
        if (byte_7DE455 == 10)
            burst = dword_4ECA78[chr->gun[1].weapon].story;
        else if (chr->unk094 == 35)
            burst = sub_1C5250();
        else
            burst = dword_4ECA78[chr->gun[1].weapon].other;
        if (chr->gun[1].prop && chr->gun[0].prop)
            burst *= 2;
        if (chr->flags2C & 0x400)
            chr->unkBAC = 1;
        else if (!chr->unkBAC) {
            float wait;
            if (chr->unk094 != 35)
                wait = (RND * 1.5f) + 1.5f;
            else
                wait = 4.0f;
            if (!(chr->unkB4C > wait))
                return;
            chr->unkBAC = burst;
        } else
            chr->unkBAC = chr->unkBAC < burst ? chr->unkBAC : burst;
    }
fire:
    if (chr->gun[1].prop && chr->gun[0].prop)
        sub_1B9340(0, chr, &choice);
    else
        sub_1B9340(1, chr, &choice);
    if (!choice.allEmpty && (!choice.empty[0] || (byte_7DE455 != 10 && !choice.empty[1]))) {
        if (chr->unkA90 > 0.2f)
            randomSide(chr);
        else if (chr->target && chr->target->kind == 8 && dword_4E7944 > 0) {
            Vec3 way, side, dir;
            float along;
            way.x = prop->velocity.x * 0.1f - chr->target->velocity.x;
            way.y = prop->velocity.y * 0.1f - chr->target->velocity.y;
            way.z = prop->velocity.z * 0.1f - chr->target->velocity.z;
            if (chr->target->chr->fx.flags & 0x10) {
                way.x *= 2.0f;
                way.y *= 2.0f;
                way.z *= 2.0f;
                if (!(int)(RND * ((float)(dword_4E8CEC * 5)) + 0.5f))
                    randomSide(chr);
            }
            dir.x = chr->unkB88.x - prop->pos.x;
            dir.y = chr->unkB88.y - prop->pos.y;
            dir.z = chr->unkB88.z - prop->pos.z;
            /* across the way to the point it aims at: (0, 1, 0) x dir */
            side.x = dir.z - dir.y * 0.0f;
            side.y = dir.x * 0.0f - dir.z * 0.0f;
            side.z = dir.y * 0.0f - dir.x;
            normalize(&side);
            along = side.x * way.x + side.y * way.y + side.z * way.z;
            way.x = along * side.x;
            way.y = along * side.y;
            way.z = along * side.z;
            chr->unk9FC = mathStepClamped(chr->unk9FC, mathSign(along) * mathClamp((float)sin((1.0f / dword_4E8CEC) * dword_7DE318) + 1.01f, 0.01f, (float)sqrt((way.x * way.x) + (way.z * way.z))) * -1.0f, 0.05f, -1.0f, 1.0f);
            if ((sub_D6EC0(chr->type48) || sub_D6D00(chr->type48)) && byte_7DE455 == 10)
                chr->unk9FC = 0.0f;
        } else if (chr->target && dword_4E7944 > 0 && chr->unk9FC != 0.0f) {
            float step = dword_4E794C / (dword_4E8CEC * 1.5f);
            if (step > absFloat(chr->unk9FC))
                chr->unk9FC = 0.0f;
            else if (chr->unk9FC > 0.0f)
                chr->unk9FC -= step;
            else
                chr->unk9FC = step + chr->unk9FC;
        }
        if (!seen && !sub_17510(chr, 0x60000) && !sub_17510(chr, 0x80000)) {
            chr->flags28 &= ~2;
            return;
        }
        chr->flags2C |= 0x80;
        if (held) {
            if (sub_59DD0(prop->obj) || F32(prop->obj, 0xDC) == 0.0f)
                chr->unkBB0 = 0;
            if ((chr->unk094 == 20 && !sub_174E0(chr, 1)) || sub_61570(prop, 0x200)) {
                if (!chr->unkBB0 || (chr->unk094 != 29 && chr->unk094 != 30 && chr->unk094 != 18 && chr->unk094 != 19 && chr->unk094 != 32)) {
                    sub_1BB5C0(prop, choice.first2[0], 0, 1);
                    chr->unkBB0++;
                }
            }
        } else {
            chr->unkBB0 = 0;
            if (byte_7DE455 != 10 && chr->target && !(prop->room & 0xFFFF) && !(chr->target->room & 0xFFFF)) {
                if (choice.second2[1] && (chr->def->flags & 0x10) && (!choice.second2[0] || RND < 0.1f))
                    fireOnce(prop, chr, choice.first2[1], 1);
                else if (choice.second2[0])
                    fireOnce(prop, chr, choice.first2[0], 0);
                return;
            }
            if (sub_2B8F40(prop, &choice))
                {
                fireOnce(prop, chr, choice.first2[1], 1);
                return;
                }
            else if (choice.second2[0])
                fireOnce(prop, chr, choice.first2[0], 0);
        }
    } else {
        chr->flags28 &= ~2;
        if (choice.allEmpty)
            sub_1BACA0(chr);
        else if (choice.unk20 || byte_7DE455 == 10)
            sub_1BF000(chr);
    }
}

/* stands in its animation until something happens, then plays the next one and becomes an ordinary character.
   NONMATCHING: ebx and ebp are exchanged (what it noticed, and the constant 101); constants and calls are the same.
   difftest INCOMPLETE (199 of 200 runs the same, none different, only 63% executed) */
void sub_2B9990(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen;
    scriptUpdate(chr);
    seen = sub_15FE00(prop, 0);
    switch (chr->state) {
    case 0:
        if (animGetHeader(chr->def->anim48)) {
            float frame = 0.0f;
            if (modelIsPlaying(prop, chr->def->anim48))
                frame = prop->obj->slot[0].frame;
            sub_5F460(prop, chr->def->anim48, 0.0f, 1.0f);
            prop->obj->slot[0].frame = frame;
            prop->unk0C4 = prop->heading = 0.0f;
            scriptSetState(chr, 1);
        }
        break;
    case 1: {
        int start = 0;
        Prop *a, *b;
        if (sub_160E80(chr->def->alarms) || seen == 1 || ((chr->def->flags58 & 0x20) && seen == 2))
            start = 1;
        a = propFindByName('OTH4');
        if (a) {
            b = propFindByName('ATCR');
            if (b)
                b->obj->slot[0].frame = a->obj->slot[0].frame;
        }
        if (start) {
            if (chr->def->anim4C != -1)
                sub_5F460(prop, chr->def->anim4C, 0.33f, 1.0f);
            sub_267FF0(0, prop, chr->node);
            scriptSetState(chr, 2);
        }
        break;
    }
    case 2:
        if (sub_61570(prop, 0x200)) {
            chr->flags2C |= 0x400;
            sub_1BB5C0(prop, 1, 0, 0);
            chr->flags2C &= ~0x400;
        } else
            chr->flags28 &= ~2;
        if (sub_59DD0(prop->obj))
            scriptSetState(chr, 101);
        else if ((chr->def->flags58 & 0x80) && sub_61570(prop, 0x8000))
            sub_C0F20(prop);
        break;
    case 100:
        if (g_animHeaders[g_animIndex[chr->def->anim48]])
            scriptSetState(chr, 0);
        break;
    case 101:
        if (chr->def->anim4C != -1 && !animStateNearEnd(prop->obj, 0.33f))
            break;
        if (sub_61450(chr->def->anim4C, 0x8000) || sub_61450(chr->def->anim48, 0x8000))
            sub_C0F20(prop);
        if (!chr->unk094 && chr->def->unk18 != -1) {
            WeaponDef *weapon;
            chr->unk094 = sub_6BD30()->item[chr->def->unk18];
            weapon = &off_4F9BAC[dword_4FA128[chr->unk094].weapons[1]];
            sub_1BA220(chr, weapon->ammo, 1000);
            sub_1BA220(chr, weapon->ammo2, 10);
        }
        if (chr->flagsAC0)
            sub_17570(chr, chr->flagsAC0);
        else
            sub_17570(chr, 4);
        break;
    }
}

/* play the animation of the character's record once a cutscene is ready */
void sub_2B9E90(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    prop->room |= 1;
    chr->unkB3C = 0.0f;
    switch (chr->state) {
    case 0:
        if (!sub_61CB0(sub_66560()) && animGetHeader(chr->def->anim48) && !sub_61D20(sub_66560())) {
            sub_5EFD0(prop, chr->def->anim48, 0.0f, 1.0f);
            chr->flags2C |= 2;
            if (chr == sub_2B9E50())
                sub_15C430();
            if (sub_C63E0(dword_7B0CC0) == 27) {
                float tick = 1.0f / dword_4E8CEC;
                prop->obj->slot[0].frame = tick * dword_4E794C + F32(dword_7B0CC0, 0xFD4);
                scriptSetState(chr, 1);
            }
        } else
            prop->room &= ~1;
        break;
    case 1:
        prop->roomNum = 213;
        if (sub_59DD0(prop->obj))
            scriptSetState(chr, 2);
        break;
    case 2:
        sub_15C4E0();
        sub_15DDA0(prop);
        break;
    }
}

void sub_2B8BD0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    Prop *at = chr->target;
    if (!at || chrIsGone(chr))
        at = chr->prop;
    chr->unk030.x = at->pos.x;
    chr->unk030.y = at->pos.y;
    chr->unk030.z = at->pos.z;
    if (chr->index == dword_74C388 && sub_161FD0(prop)) {
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        sub_17570(chr, chr->flagsAB8);
        return;
    }
    switch (chr->state) {
    case 0:
        sub_27C9A0(prop);
        scriptSetState(chr, 1);
        break;
    case 1:
        sub_27C9A0(prop);
        lowerWeapon(prop, chr);
        sub_2B7750(prop);
        sub_158DB0(prop, 0);
        if (seen)
            sub_17570(chr, 4);
        else if (chr->index == dword_74C388 && chr->target) {
            chr->unk9AC = 0;
            chr->unk9A8 = 0;
            SCRIPT_GO_TO(chr, sub_2B0320(prop));
            if (sub_1596F0(prop, &chr->node, 1) != -2)
                sub_17570(chr, chr->flagsAB8);
        }
        break;
    case 2:
        sub_27C9A0(prop);
        if (seen)
            chr->flags28 |= 2;
        sub_158DB0(prop, 0);
        lowerWeapon(prop, chr);
        if (!seen)
            scriptSetState(chr, 1);
        break;
    }
}

int sub_2B8EA0(Prop *prop, int type)
{
    Chr *chr = prop->chr;
    if (sub_DC250(type) && !(unsigned int)(randomFloat() + 0.5f))
        return 0;
    if (absFloat(F32(chr, 0x9FC)) * randomFloat() < 0.02f)
        return 1;
    return 0;
}

Chr *sub_2B9E50(void)
{
    int i;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (chr->flags10 & 0x200000)
            return chr;
    }
    return 0;
}

static __forceinline int propIsChr(Prop *prop)
{
    return prop && prop->kind == 8;
}

/* take a new target and leave with 1 */
#define NEW_TARGET(who) { \
    if (chr->target != (who)) { \
        chr->target = (who); \
        return 1; \
    } \
    return 0; \
}

/* what a character should do in this kind of game: go to health or armour, a new target, or a weapon. 1 when the target or the request changed.
   In kind 1 the character with the bag (Chr.unk080) looks for the nearest enemy, the others hunt it. Meanings are guesses.
   NONMATCHING: the counter of the first loop and `any` have ebp and edi exchanged; with `!any || hostile` the registers are right and the two
   tests are not. Constants, calls and offsets are the same. difftest INCOMPLETE: 358, 357 and 360 runs the same with the seeds 1, 77 and 5303, none different,
   22 to 58%; on valid records 600 of 600 the same, all instructions */
int sub_2B4870(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *target;
    int i;
    if (byte_7DE456 == 18) {
        if (chr->prop != dword_7DE320) {
            if ((!chr->target || chr->target != dword_7DE320) && (propIsChr(chr->target) || !chr->target)) {
                chr->target = dword_7DE320;
                return 1;
            }
            return 0;
        }
    } else if (byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48))
        return 0;
    if (byte_7DE455 != 10 && chr->target && chr->target->kind == 64 && chr->target->pickup->kind == 128)
        return 0;
    if (sub_2B14C0(prop) && chr->unkAF0) {
        sub_17570(chr, 0x400000);
        return 1;
    }
    if (sub_2B15A0(prop) && chr->unkAF0) {
        sub_17570(chr, 0x800000);
        return 1;
    }
    switch (byte_7DE455) {
    case 2:
        target = sub_35DE70(prop);
        if (target)
            NEW_TARGET(target)
    case 5:
    case 6:
    case 9:
        target = sub_27BA40(prop, 1);
        if (target)
            NEW_TARGET(target)
        break;
    case 3:
    case 7:
        target = sub_271BB0(prop, 1);
        if (target)
            NEW_TARGET(target)
        break;
    case 1:
        if (chr->unk080) {
            float best = 3.4028235e38f;
            Chr *found = 0;
            int any = 0;
            for (i = 0; i < dword_74C37C; i++) {
                Chr *other = dword_7A3580[i];
                if (other && other->index != chr->index && (byte_7DE403 <= 0 || chr->team != other->team)) {
                    int hostile = sub_12FA0(other->index, chr->index);
                    if (hostile || !any) {
                        float dz = prop->pos.z - other->prop->pos.z;
                        float dy = prop->pos.y - other->prop->pos.y;
                        float dx = prop->pos.x - other->prop->pos.x;
                        float d = dx * dx + dy * dy + dz * dz;
                        if (best > d || (hostile && !any)) {
                            best = d;
                            found = other;
                        }
                        if (hostile)
                            any = 1;
                    }
                }
            }
            if (found && !(chr->target && chr->target->kind == 8 && found->index == chr->target->chr->index)) {
                chr->target = found->prop;
                return 1;
            }
        } else {
            Prop *now = chr->target;
            if (now && !(now->kind == 64 && now->pickup->flags != 1)) {
                if (now->kind != 8)
                    return 0;
                if (g_gameFlags & 1) {
                    Prop *carrier = 0;
                    int hunted = 0, mine = 0;
                    int count = dword_74C37C;
                    for (i = 0; i < count; i++) {
                        Chr *other = dword_7A3580[i];
                        if (other && other->unk080) {
                            carrier = other->prop;
                            if (other->team == chr->team)
                                mine = 1;
                        }
                    }
                    if (carrier) {
                        int team = chr->team;
                        if (carrier->chr->team == team) {
                            for (i = 0; i < count; i++) {
                                Chr *other = dword_7A3580[i];
                                if (other && other->team != team && other->target == carrier && sub_174E0(other, 4)) {
                                    hunted = 1;
                                    break;
                                }
                            }
                        }
                    }
                    if (!(now == carrier && mine && hunted) && !(now->chr->flags24 & 8) && carrier) {
                        if (now == carrier)
                            return 0;
                        if (mine)
                            break;
                    }
                } else if (now->chr->unk080)
                    return 0;
            }
            sub_17570(chr, 16);
            return 1;
        }
        break;
    }
    return 0;
}

/* a fresh start for a character of a bot in this kind of game: a weapon that lies here, else a target and the way there, else health, armour or
   another weapon at random. Meanings are guesses. The original asks twice for flag 0x40 with Chr.unk044 and twice for flag 0x80. */
void sub_2B7750(Prop *prop)
{
    Chr *chr = prop->chr;
    void *item;                     /* what NodeItems.weapon points to */
    Prop *target;
    int i;
    float r;
    chr->target = 0;
    sub_15D470(prop);
    if (byte_7DE455 == 6) {
        sub_17570(chr, 0x4000);
        return;
    }
    if (byte_7DE456 == 10 && sub_2B25E0(prop))
        return;
    if (byte_7DE456 == 18 && prop != dword_7DE320)
        chr->target = dword_7DE320;
    else if (byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48))
        chr->target = dword_7DE324;
    else {
        item = sub_2B2330(prop);
        if (item) {
            chr->unkAF0 = FIELD(Prop *, item, 4);
            SCRIPT_GO_TO(chr, S32(item, 0));
            sub_17570(chr, 0x20000);
            return;
        }
        switch (byte_7DE455) {
        case 2:
            target = sub_35DE70(prop);
            if (target) {
                chr->target = target;
                break;
            }
        case 9:
            target = sub_27BA40(prop, 1);
            if (target) {
                chr->target = target;
                break;
            }
            target = sub_27BA40(prop, 0);
            if (target)
                chr->target = target;
            break;
        case 3:
        case 7:
            if (sub_174E0(chr, 0x80) && chr->flagsAB8 != 0x200000 && sub_2735A0(prop, sub_272430(chr))) {
                sub_17570(chr, 0x200000);
                return;
            }
            target = sub_271BB0(prop, 0);
            if (target)
                chr->target = target;
            break;
        case 1:
            if (chr->unk080 && sub_2B4870(prop)) {
                sub_17570(chr, 0x800);
                return;
            }
            if (sub_2743D0(5)) {
                chr->target = dword_7A2BE0[5].prop;
                break;
            }
            target = chr->target = sub_274510(5);
            if ((g_gameFlags & 1) && target) {
                int team = chr->team;
                if (target->chr->team == team) {
                    Prop *best = 0;
                    float bestDist = 3.4028235e38f;
                    for (i = 0; i < dword_74C37C; i++) {
                        Chr *other = dword_7A3580[i];
                        if (other && other->team != team && !(other->flags24 & 8) && other->target == target && sub_174E0(other, 4)) {
                            Prop *hunter = other->prop;
                            float dz = target->pos.z - hunter->pos.z;
                            float dy = target->pos.y - hunter->pos.y;
                            float dx = target->pos.x - hunter->pos.x;
                            float d = dx * dx + dy * dy + dz * dz;
                            if (bestDist > d) {
                                bestDist = d;
                                best = hunter;
                            }
                        }
                    }
                    if (best)
                        chr->target = best;
                }
            }
            break;
        }
    }
    if (chr->target) {
        switch (chr->target->kind) {
        case 64:
            SCRIPT_GO_TO(chr, chr->target->pickup->node);
            break;
        case 8:
            SCRIPT_GO_TO(chr, chr->target->chr->node);
            break;
        case 1:
            SCRIPT_GO_TO(chr, chr->target->unk110);
            break;
        }
        if ((g_gameFlags & 0x40) && chr->unk044 == 1)
            sub_17570(chr, 8);
        else if ((g_gameFlags & 0x40) && chr->unk044 == 1)
            sub_17570(chr, 4);
        else if (!sub_174E0(chr, 0x80))
            sub_17570(chr, 8);
        return;
    }
    if (byte_7DE455 == 5) {
        if (dword_7A2BC8 & (1 << chr->index))
            sub_17570(chr, 0x2000);
        else
            sub_17570(chr, 0x800);
        return;
    }
    if (byte_7DE455 == 3) {
        if (!sub_174E0(chr, 0x80)) {
            sub_17570(chr, 0x100000);
            return;
        }
        if (sub_174E0(chr, 0x80))
            return;
    }
    r = randomFloat();
    if (r < 0.33f) {
        chr->unkAF0 = dword_715F3C[chr->node].unk00;
        if (chr->unkAF0)
            sub_17570(chr, 0x400000);
    } else if (r < 0.66f) {
        chr->unkAF0 = dword_715F3C[chr->node].unk04;
        if (chr->unkAF0)
            sub_17570(chr, 0x800000);
    } else {
        sub_15B1B0(prop, 4);
        chr->unkAF0 = 0;
        sub_17570(chr, 0x40000);
    }
}

void sub_2BA090(Vec3 *pos)
{
    soundAt(syncRand() % 6 + 1501, pos);
}

int sub_2BA100(Prop *prop, int event)
{
    Chr *chr = prop->chr;
    int result = 0;
    switch (event) {
    case 1:
        if (chr->state != 2) {
            if (chr->state != 3)
                sub_2BA090(sub_A5A60(prop));
            chr->unkB30 = 0.0f;
            askState(chr, 3);
        }
        result = -1;
        break;
    case 2:
        result = chr->state == 2 ? -1 : -2;
        break;
    }
    return result;
}

/* it hurts another one */
static void sub_2BA160(Prop *prop, Prop *target, float amount)
{
    Damage hit;
    sub_B91F0(&hit);
    hit.weapon = prop;
    hit.attacker = prop;
    hit.target = target;
    hit.amount = amount;
    hit.unk14 = 0;
    hit.type = 0;
    sub_BB6C0(&hit);
    if (target->player)
        sub_FAC30(S32(target->player, 4));
}

/* two seconds after the last time: hurts the players near it, and is heard once by one that comes nearer */
static void sub_2BA1C0(Prop *prop)
{
    Chr *chr = prop->chr;
    int i;
    if (chr->unkB30 < 2.0f)
        return;
    for (i = 0; i < g_numPlayers; i++) {
        Player *player = &g_players[i];
        if (player->prop->health > 0.0f) {
            Vec3 d;
            float dist;
            d.x = prop->pos.x - player->prop->pos.x;
            d.y = prop->pos.y - player->prop->pos.y;
            d.z = prop->pos.z - player->prop->pos.z;
            dist = (d.x * d.x) + (d.y * d.y) + (d.z * d.z);
            if (dist < SQ(1.5f)) {
                sub_2BA160(prop, player->prop, 2.0f);
                chr->unkB30 = 0.0f;
            } else if (!chr->unk9DC && dist < SQ(2.25f)) {
                sub_217B0((int)(RND * 3.0f + 0.5f) + 1497, &prop->pos);
                chr->unk9DC = 1;
            }
        }
    }
}

#undef TICK
#define TICK ((1.0f / dword_4E8CEC) * dword_4E794C)

static __forceinline void cross(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = (a->y * b->z) - (a->z * b->y);
    out->y = (a->z * b->x) - (a->x * b->z);
    out->z = (a->x * b->y) - (a->y * b->x);
}

/* flies in curves to its target, then straight at it, and hurts it. */
void sub_2BA300(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 1);
    scriptAdvance(chr);
    if (!chr->target)
        return;
    if (!seen)
        chr->unkB34 = 0.0f;
    else if (chr->unkB34 > 1.0f)
        seen = 1;
    else
        seen = 0;
    switch (chr->state) {
    case 0:
        sub_121BF0(&prop->chr->fx);
        prop->flags &= ~0x40;
        chr->flags28 |= 0x1000000;
        chr->unk9E0 = RND * 1.5707964f;
        chr->unk9DC = 0;
        chr->unkB30 = 2.0f;
        scriptSetState(chr, 1);
        playIfNot(prop, 585, 0.0f, 1.0f);
        chr->campPos.x = prop->pos.x;
        chr->campPos.y = prop->pos.y;
        chr->campPos.z = prop->pos.z;
        break;
    case 1: {
        Vec3 way, side, up;
        float x, z;
        playIfNot(prop, 585, 0.0f, 1.0f);
        if (chr->unk684 != chr->target->chr->node) {
            if (chr->target->chr->node < 0)
                chr->unk684 = g_players[0].prop->chr->node;
            else
                chr->unk684 = chr->target->chr->node;
            chr->unk9AC = 0;
            chr->unk9A8 = 0;
        }
        x = prop->pos.x;
        z = prop->pos.z;
        prop->pos.x = chr->campPos.x;
        prop->pos.y = chr->campPos.y;
        prop->pos.z = chr->campPos.z;
        if (SQ(x - chr->target->pos.x) + SQ(z - chr->target->pos.z) < SQ(5.0f)) {
            chr->unk030.x = chr->target->pos.x;
            chr->unk030.y = chr->target->pos.y;
            chr->unk030.z = chr->target->pos.z;
            sub_5F460(prop, 587, 0.33f, 1.0f);
            scriptSetState(chr, 2);
        } else if (!seen && chr->unk684 != chr->node)
            sub_15D500(prop, chr->unk684);
        else {
            chr->unk030.x = chr->target->pos.x;
            chr->unk030.y = chr->target->pos.y;
            chr->unk030.z = chr->target->pos.z;
            if (chr->index == dword_7A3500)
                chr->node = sub_9BCF0(&prop->pos, 0.0f);
        }
        way.x = chr->unk030.x - prop->pos.x;
        way.y = chr->unk030.y - prop->pos.y;
        way.z = chr->unk030.z - prop->pos.z;
        normalize(&way);
        prop->pos.x += (TICK * 4.0f) * way.x;
        prop->pos.y += (TICK * 4.0f) * way.y;
        prop->pos.z += (TICK * 4.0f) * way.z;
        chr->campPos.x = prop->pos.x;
        chr->campPos.y = prop->pos.y;
        chr->campPos.z = prop->pos.z;
        sub_15CD00(prop);
        sub_153C60(&way, 0.0f, prop->heading);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        cross(&side, &way, &up);
        prop->pos.x += (float)sin(chr->unk9E0) * side.x;
        prop->pos.y += (float)sin(chr->unk9E0) * side.y;
        prop->pos.z += (float)sin(chr->unk9E0) * side.z;
        chr->unk9E0 += TICK;
        sub_2BA1C0(prop);
        break;
    }
    case 2: {
        Vec3 way;
        int done = 0;
        playIfNot(prop, 587, 0.33f, 1.0f);
        chr->unk030.x = chr->target->pos.x;
        chr->unk030.y = chr->target->pos.y;
        chr->unk030.z = chr->target->pos.z;
        chr->campPos.x = prop->pos.x;
        chr->campPos.y = prop->pos.y;
        chr->campPos.z = prop->pos.z;
        way.x = chr->unk030.x - prop->pos.x;
        way.y = chr->unk030.y - prop->pos.y;
        way.z = chr->unk030.z - prop->pos.z;
        if (sub_59D70(prop, 587)) {
            float length = sub_59D50(prop);
            float left = length - 0.3f - F32(prop->obj, 0xDC);
            float dist = (way.x * way.x) + (way.y * way.y) + (way.z * way.z);
            normalize(&way);
            if (!(absFloat(left) < 1.1920929e-7f)) {
                prop->pos.x += (((1.0f / dword_4E8CEC) * dist * dword_4E794C) * (1.0f / left)) * way.x;
                prop->pos.y += (((1.0f / dword_4E8CEC) * dist * dword_4E794C) * (1.0f / left)) * way.y;
                prop->pos.z += (((1.0f / dword_4E8CEC) * dist * dword_4E794C) * (1.0f / left)) * way.z;
            }
            if (dist < 0.25f || left < 0.0f || absFloat(left) < 1.1920929e-7f)
                done = 1;
        } else {
            normalize(&way);
            prop->pos.x += (TICK * 4.0f) * way.x;
            prop->pos.y += (TICK * 4.0f) * way.y;
            prop->pos.z += (TICK * 4.0f) * way.z;
        }
        sub_15CD00(prop);
        if (done || sub_59DB0(prop, 587)) {
            sub_2BA160(prop, chr->target, 3.0f);
            chr->flags2C |= 0x100000;
        }
        break;
    }
    case 3:
        playIfNot(prop, 586, 0.33f, 1.0f);
        if (chr->unkB30 > 0.5f) {
            if (SQ(prop->pos.x - chr->target->pos.x) + SQ(prop->pos.z - chr->target->pos.z) < SQ(5.0f)) {
                chr->unk030.x = chr->target->pos.x;
                chr->unk030.y = chr->target->pos.y;
                chr->unk030.z = chr->target->pos.z;
                sub_5F460(prop, 587, 0.33f, 1.0f);
                scriptSetState(chr, 2);
            } else {
                sub_5F460(prop, 585, 0.33f, 1.0f);
                scriptSetState(chr, 1);
            }
        }
        break;
    }
    sub_15AF30(prop);
}
