/* 0x2586A0 - 0x25FA40, small helpers around levels and players */
#include <math.h>
#include "j.h"
#include "cpu.h"
#include "level.h"
#include "maths.h"
#include "net.h"
#include "rooms.h"
#include "system.h"
#include "weapons.h"
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "chrcalls.h"
#include "propcalls.h"
#include "rules.h"
#include "matchvars.h"
#include "physics.h"
#include "model.h"
#include "scenes.h"
#include "gamecalls.h"
#include "chrFlags.h"




#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))

extern float dword_7B0CB8;                    /* how fast the view turns, degrees per second (guess) */
extern float dword_7B0C80;                                  /* the greatest pitch */
extern int dword_75F5CC;
static int dword_5201E8, dword_5201EC;        /* the pair that sub_259930 looked at last: player, and what he could aim at */

int    sub_25DD70(Chr *chr, struct Piece *ladder, float climb);
int    sub_33E620(int);
float  sub_CFFA0(Player *player, int gun);
float  sub_D0090(Player *player);
int    sub_1B5840(Player *player, Gun *gun);
float  sub_1B69A0(Gun *gun);
int    sub_1B6A10(Chr *chr, int gun);
int    sub_1B7DF0(Gun *gun);
int    sub_259D90(void);
extern const float dword_49F2A0[2], dword_49F2A8[2], dword_49F2B0[2];       /* how fast the way may change, for each second: to the right, to the left, ahead. By unk11C */

void sub_2586A0(void)
{
    dword_75F5CC = 0;
    dword_5201E8 = 0;
    dword_5201EC = 0;
}

/* what the player's state does to the turning and to the walking: a unit that is carried, a fall in speed, and the end of the match */
void sub_258910(float *turn, float *stick)
{
    if (dword_7B0C7C->state == 0x80) {
        Prop *carried = dword_7B0C7C->prop->chr->unkC14;
        Unit *unit = carried->unit;

        turn[0] = 0.0f;
        turn[1] = 0.0f;
        if (carried->modelNum == 0) {
            stick[0] *= 1.2f;
            stick[1] *= 1.2f;
        } else if ((unit->flags & 2) && !(unit->flags & 0x400)) {
            stick[0] = 0.0f;
            stick[1] = 0.0f;
        } else {
            stick[0] *= 0.25f;
            stick[1] *= 0.25f;
        }
    }
    if (dword_7B0C7C->state != 0x80 && dword_7B0C7C->state != 0x40 && dword_7B0C7C->state != 0x400
        && dword_7B0C7C->state != 0x200 && (dword_7B0C7C->flags & 0x10)) {
        stick[0] *= 0.6f;
        stick[1] *= 0.6f;
    }
    if (dword_7DE30C == 8) {
        float left = 1.0f - dword_7DE300 / sub_65270();

        turn[0] = left * turn[0];
        turn[1] = left * turn[1];
        stick[0] = left * stick[0];
        stick[1] = left * stick[1];
    }
}

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float wrapped(float x)
{
    return x - ((float)floor((x - -180.0f) * (1.0f / 360.0f))) * 360.0f;
}

static __inline float between(float x, float lo, float hi)
{
    return MAX(lo, MIN(x, hi));
}

/* the stick turns a mounted gun that the player holds */
static void sub_258A20(Prop *prop, float *stick)
{
    Unit *unit = prop->unit;
    float zoom = dword_7B0CC0 ? dword_7B0CC0->unk384 / viewGetFov(dword_7B0CC0) : 1.0f;
    float y = stick[1], x = stick[0];

    if (unit->flags & 0x1000000) {
        y = unit->unk5C * y;
        x = unit->unk5C * x;
    }
    unit->unk1C -= ((1.0f / dword_4E8CEC) * dword_7B0CBC) * dword_4E794C * y * zoom;
    unit->unk24 += ((1.0f / dword_4E8CEC) * dword_7B0CB8) * dword_4E794C * x * zoom;
    if (unit->unk34 == unit->unk38)
        unit->unk1C = unit->unk34;
    else
        unit->unk1C = sub_153F90(unit->unk1C, unit->unk34, unit->unk38);
    if (unit->unk3C == unit->unk40)
        unit->unk24 = unit->unk3C;
    else
        unit->unk24 = sub_153F90(unit->unk24, unit->unk3C, unit->unk40);
    if (unit->unk44 == unit->unk48)
        unit->unk2C = unit->unk44;
    else
        unit->unk2C = sub_153F90(unit->unk2C, unit->unk44, unit->unk48);
}

int sub_259800(Player *pl)
{
    return pl->prop->chr && !sub_64D10() && pl->unk14F8 == 17;
}

static __inline Chr *chrAt(int i)
{
    if (i > dword_74C37C)
        return 0;
    return dword_7A3580[i];
}

/* one step of a round over all pairs of a player and something he could aim at: how near it is to the middle of his view, and
   whether there is a wall between. Goes on from the last pair and stops at the first that he may aim at.
   NONMATCHING: 4 instructions and some registers: `done` is read a second time behind its test (0x25997E), the order of two pairs of stores and loads (0x259AC0, 0x259AD8), and x and z have each other's register. Differential test: INCOMPLETE with seeds 1, 77 and 5303, no run differs */
void sub_259930(void)
{
    int seen = 0;
    int done = 0;
    int things = dword_74C37C + sub_9E2A0();
    int total = things * g_numPlayers;

    do {
        Chr *chr;
        Chr *other;
        Player *player;
        AimMark *mark;
        Chr *self, *target;
        Prop *prop;
        Prop *wall;
        Vec3 way;
        float limit, widest;
        float x, y, z;
        int flags;

        if (done >= total)
            return;
        done++;
        chr = dword_7A3580[dword_5201E8];
        dword_5201EC++;
        other = chrAt(dword_5201EC);
        if (dword_5201EC >= things) {
            dword_5201EC = 0;
            other = chrAt(0);
            dword_5201E8++;
            if (dword_5201E8 >= g_numPlayers)
                dword_5201E8 = 0;
            chr = dword_7A3580[dword_5201E8];
            if (!chr || !sub_3568C0(chr->index) || (netIsActive() && !other)) {
                done += things;
                dword_5201EC = things;
                continue;
            }
        }
        if (!chr)
            continue;
        if (g_players[chr->index].state == 0x400 || g_players[chr->index].unk14F8 == 39)
            continue;
        if (!other || !sub_3568C0(other->index) || chr->index == other->index)
            continue;
        player = &g_players[chr->index];
        self = player->prop->chr;
        prop = 0;
        target = 0;
        flags = 0x2010278;
        if (dword_5201EC < dword_74C37C) {
            mark = &player->marks[other->index];
            mark->flags = 0;
            target = other;
            if (dword_5201EC >= g_numPlayers && !(target->prop->room & 0xFFFF))
                continue;
            if (target->flags24 & 8)
                continue;
            if (self->team == target->team)
                continue;
            if (sub_174E0(target, 0x18000))
                continue;
        } else {
            int number = dword_5201EC - dword_74C37C;

            prop = sub_9E2B0(number);
            mark = &player->marks[number + 32];
            mark->flags = 0;
            if (prop->flags & 0x80000000)
                continue;
            if (prop->health <= 0.0f)
                continue;
            flags = 0x20502F8;
        }
        if (self->flags24 & 8)
            continue;
        if (target) {
            Mtx place, head;

            sub_1534E0(&place, target->prop->pos.x, target->prop->pos.y, target->prop->pos.z, target->prop->heading * 0.017453292f);
            matMul(&head, target->prop->obj->mtx + target->prop->obj->bones->unk18 * 16, &place);
            x = head.m[3][0];
            y = head.m[3][1];
            if (!(dword_4FA128[self->unk094].flags & 0x40))
                y -= 0.15f;
            z = head.m[3][2];
        } else {
            x = prop->centre.x + prop->pos.x;
            y = prop->centre.y + prop->pos.y;
            z = prop->centre.z + prop->pos.z;
        }
        way.x = x - player->unk0B4.x;
        way.y = y - player->unk0B4.y;
        way.z = z - player->unk0B4.z;
        sub_CF510((Vec3 *)&player->unk0C0, &way, mark);
        limit = sub_D0090(player);
        if (player->unk1028 > 0) {
            widest = player->unk102C;
            if (limit > widest)
                limit = widest;
        } else {
            widest = 1.0f;
        }
        if (mark->score > limit) {
            wall = sub_88C60(player->unkF54, &player->unk0B4, &way, 0, 0, 0, 0, flags, 1, 0);
            if (mark->score > widest && !wall)
                mark->flags |= 1;
            if (mark->score > sub_CFFA0(player, 2))
                seen = 1;
            if (mark->score > sub_CFFA0(player, 0) || mark->score > sub_CFFA0(player, 1)) {
                if (!wall)
                    mark->flags |= 2;
                return;
            }
        }
    } while (!seen);
}

void sub_259DF0(void)
{
    if (dword_7B0CC0) {
        dword_7B0CC0->unk38C = dword_7B0CC0->unk388;
        dword_7B0CC0->unk384 = dword_7B0CC0->unk388;
        dword_7B0CC0->unk388 = viewGetFov(dword_7B0CC0);
    }
    dword_7B0C7C->flags &= ~0x20;
    dword_7B0C7C->flags &= ~0x40;
}

/* the view sways while the player is dazed (guess): two angles that go round, stronger while he moves */
void sub_259E50(void)
{
    if ((dword_7B0C7C->flags & 0x80) && dword_7B0C7C->state != 0x4000) {
        float size = 0.0f;

        dword_7B0C7C->unk138 += dword_7B0C7C->unk1540 * dword_4E794C * 0.5f;
        if (dword_7B0C7C->unk138 >= 360.0f)
            dword_7B0C7C->unk138 = 0.0f;
        dword_7B0C7C->unk13C += dword_7B0C7C->unk1544 * dword_4E794C * 0.5f;
        if (dword_7B0C7C->unk13C > 360.0f)
            dword_7B0C7C->unk13C = 0.0f;
        if (dword_7B0C7C->unk16C > dword_4E794C * 4.0f / dword_4E8CEC) {
            if (dword_7B0C7C->unk134 < 1.0f)
                dword_7B0C7C->unk134 += dword_4E794C * 0.005f;
            if (dword_7B0C7C->unk1540 < 3.0f)
                dword_7B0C7C->unk1540 += dword_4E794C * 0.005f;
        }
        if (dword_7B0C7C->unk134 > 0.5f)
            dword_7B0C7C->unk134 -= dword_4E794C * 0.001f;
        if (dword_7B0C7C->unk1540 > 1.0f)
            dword_7B0C7C->unk1540 -= dword_4E794C * 0.001f;
        dword_7B0C7C->unk1544 = dword_7B0C7C->unk1540 * 1.3f;
        if (!(dword_7B0C7C->flags & 0x40))
            size = dword_7B0C7C->unk134;
        if (!sub_56E90()) {
            dword_7B0C7C->unk140 = (float)sin(dword_7B0C7C->unk138 * 0.017453292f) * size * 0.5f;
            dword_7B0C7C->unk144 = (float)sin(dword_7B0C7C->unk13C * 0.017453292f) * size;
        }
    }
}

void sub_25A080(void)
{
    dword_7B0C7C->unkF5C = 0;
    if ((dword_7B0C7C->flags & 0x20) && !(dword_7B0C7C->state & 0x650))
        dword_7B0C7C->unkF5C = 1;
}

/* the length of a vector becomes 1, in place (a macro here: the fields are of the player) */
#define NORMALIZE(v) { \
    float square = (v).x * (v).x + (v).y * (v).y + (v).z * (v).z; \
    if (square > 0.0000001f) { \
        float inv = divSqrt(1.0f, square); \
        (v).x *= inv; \
        (v).y *= inv; \
        (v).z *= inv; \
    } \
}

/* the directions of the player's eyes: forward, to the side and up, from his angles and the sway; not while the camera is somewhere else */
void sub_25A0C0(void)
{
    if (!dword_7B0C7C->view || !(dword_7B0C7C->view->flags & 0x10000)) {
        float level, ahead, up, side;
        Vec3 vertical;

        ahead = (float)cos((dword_7B0C7C->unk140 + dword_7B0C7C->unk100) * 0.017453292f);
        level = (float)cos((dword_7B0C7C->unk144 + dword_7B0C7C->unk104) * 0.017453292f);
        up = (float)sin((dword_7B0C7C->unk144 + dword_7B0C7C->unk104) * 0.017453292f);
        side = (float)sin((dword_7B0C7C->unk140 + dword_7B0C7C->unk100) * 0.017453292f);
        dword_7B0C7C->unk0C0 = side * level;
        dword_7B0C7C->unk0C4 = up;
        dword_7B0C7C->unk0C8 = level * ahead;
        vertical.x = 0.0f;
        vertical.y = 1.0f;
        vertical.z = 0.0f;
        CROSS(&dword_7B0C7C->unk0E8, &vertical, (Vec3 *)&dword_7B0C7C->unk0C0)
        NORMALIZE(dword_7B0C7C->unk0E8)
        CROSS(&dword_7B0C7C->unk0DC, (Vec3 *)&dword_7B0C7C->unk0C0, &dword_7B0C7C->unk0E8)
        NORMALIZE(dword_7B0C7C->unk0DC)
    }
}

/* how long the player has zoomed, 0 to 1. The change of the field of view is worked out from the same value twice and is always 0: the time only runs down */
static void sub_25A490(void)
{
    if (dword_7B0C7C->flags & 0x40) {
        float before = dword_7B0CC0->unk384;
        float change = before - dword_7B0CC0->unk384;

        if (change < 0.0f)
            change = 0.0f - change;
        if (change == 0.0f) {
            dword_7B0C7C->unkFB8 -= (1.0f / dword_4E8CEC) * dword_4E794C * 0.45f;
            if (dword_7B0C7C->unkFB8 < 0.0f)
                dword_7B0C7C->unkFB8 = 0.0f;
        } else {
            dword_7B0C7C->unkFB8 += change * (1.0f / 24.0f);
            if (dword_7B0C7C->unkFB8 > 1.0f)
                dword_7B0C7C->unkFB8 = 1.0f;
        }
    } else {
        dword_7B0C7C->unkFB8 = 0.0f;
    }
}

/* a body touches a player: a heavy one that presses into him moves him away, a fast one hurts him */
void sub_25B3E0(Prop *prop, Prop *other, float speed, float along, Vec3 *normal, Contact *contact, float depth)
{
    Player *player = prop->player;
    int flags = bodyGetFlags(other->body);
    float fast = absFloat(along);
    int lying;

    if (player->state & 0x10)
        return;
    if (!(flags & 0x2800))
        return;
    if (sub_1679A0(other->body))
        return;
    lying = modelIsPlaying(prop, 146) || modelIsPlaying(prop, 149) || modelIsPlaying(prop, 147) || modelIsPlaying(prop, 150)
        || modelIsPlaying(prop, 148) || modelIsPlaying(prop, 151);
    if (!sub_1679A0(other->body) && (flags & 0x2000) && depth < 0.0f && fast > 0.1f) {
        Vec3 back, to;
        int hits[11];
        int shown;

        back.x = normal->x * (0.0f - depth);
        back.y = normal->y * (0.0f - depth);
        back.z = normal->z * (0.0f - depth);
        to.x = player->place.x + back.x;
        to.y = player->place.y + back.y;
        to.z = player->place.z + back.z;
        shown = other->flags & 0x60;
        other->flags &= ~shown;
        sub_C5A50(player->num, &player->place, &to, player->unk08C + player->unk094, player->unk0A0, 0, hits, 1, 0);
        other->flags |= shown;
        prop->unk0C4 = player->unk100;
        player->place.x = to.x;
        player->place.y = to.y;
        player->place.z = to.z;
    }
    if (!lying && along > 0.0f) {
        float amount = absFloat(fast) * 0.05f;

        if (amount > 0.4f) {
            Damage hit;

            sub_B91F0(&hit);
            if (other->kind == 0x400000)
                sub_179F70(other, &hit.weapon);
            else
                hit.weapon = 0;
            hit.unk48 = 0;
            hit.unk24 = 0;
            hit.attacker = other;
            hit.target = prop;
            hit.position = &contact->pos;
            hit.direction = normal;
            hit.type = 36;
            hit.unk34 = fast;
            hit.unk4C = 0.85f;
            hit.unk50 = 4.0f;
            hit.amount = amount;
            sub_BB6C0(&hit);
        }
    }
}

void sub_25B720(void)
{
    Chr *c = dword_7B0C7C->prop->chr;
    if (c->node != dword_7B0C7C->unk155C[0]) {
        dword_7B0C7C->unk155C[2] = dword_7B0C7C->unk155C[1];
        dword_7B0C7C->unk155C[1] = dword_7B0C7C->unk155C[0];
        dword_7B0C7C->unk155C[0] = c->node;
    }
}

void sub_25B770(int (*test)(int, Prop *), int (*near2d)(int, Prop *, float, float, float), float (*score)(int, Prop *, float, float, float), float (*less)(int, Prop *, float, float), int (*last)(int, Prop *, float, float, float))
{
    dword_78B540 = test;
    dword_78B544 = score;
    dword_78B548 = less;
    dword_78B54C = last;
    dword_78B550 = near2d;
}

/* the stick turns the player inside of the limits of the gun that he stands at */
static void sub_25D270(Prop *prop, float *stick)
{
    Unit *unit = prop->unit;
    float zoom = dword_7B0CC0 ? dword_7B0CC0->unk384 / viewGetFov(dword_7B0CC0) : 1.0f;

    dword_7B0C7C->unkF80 += (1.0f - dword_7B0C7C->unkF80) * 0.3f;
    dword_7B0C7C->unk100 += dword_7B0C7C->unkF80 * dword_7B0CB8 / dword_4E8CEC * stick[0] * dword_4E794C * zoom;
    dword_7B0C7C->unk104 += (dword_7B0C7C->unkF80 * dword_7B0CBC) / dword_4E8CEC * stick[1] * dword_4E794C * zoom;
    dword_7B0C7C->unk100 -= prop->heading;
    dword_7B0C7C->unk100 = wrapped(dword_7B0C7C->unk100);
    dword_7B0C7C->unk104 = wrapped(dword_7B0C7C->unk104);
    if (unit->unk34 != unit->unk38)
        dword_7B0C7C->unk104 = between(dword_7B0C7C->unk104, unit->unk34, unit->unk38);
    else
        dword_7B0C7C->unk104 = between(dword_7B0C7C->unk104, -180.0f, 180.0f);
    if (unit->unk3C != unit->unk40)
        dword_7B0C7C->unk100 = between(dword_7B0C7C->unk100, unit->unk3C, unit->unk40);
    dword_7B0C7C->unk100 = prop->heading + dword_7B0C7C->unk100;
    dword_7B0C7C->unk100 = wrapped(dword_7B0C7C->unk100);
}

#define FREE_VIEW (dword_7B0CC0 && dword_7B0CC0->unk26C && *dword_7B0CC0->unk26C == 24 && dword_7B0C7C->state != 0x400 && dword_7B0C7C->state != 0x200)

/* a stick beside its dead zone, stretched to the full way: one side, and both (names guessed) */
#define OVER_ZONE(v, zone) ((1.0f / (1.0f - (zone))) * ((v) > (zone) ? (v) - (zone) : 0.0f))
#define UNDER_ZONE(v, zone) ((1.0f / (1.0f - (zone))) * (0.0f - (zone) > (v) ? (v) + (zone) : 0.0f))
#define DEAD_ZONE(v, zone) ((1.0f / (1.0f - (zone))) * ((v) > 0.0f ? ((v) > (zone) ? (v) - (zone) : 0.0f) : (0.0f - (zone) > (v) ? (v) + (zone) : 0.0f)))

/* the stick for looking: the middle, how fast, and the angles of the player or of what he holds.
   NONMATCHING: 24 instructions, registers only: zone and the 0 are exchanged in the second branch, and base and index in five addresses of the loop.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (82 to 87% executed, 206 to 226 runs the same, none different);
   1,000 own runs on made-up valid records are the same, 478 of 479 instructions executed */
void sub_25D520(float *turn, float *stick, float *more)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    float speed = dword_7B0C7C->settings->unk78 + 0.5f;
    int i;

    if (dword_7B0C7C->state == 0x80) {
        int state = chr->unkC14->unit->state;
        if (state == 9 || state == 1)
            return;
    } else if (dword_7B0C7C->state == 0x40)
        dword_7B0C7C->pitchReturn = 1;
    if (((dword_7B0C7C->flags & 0x80) && dword_7B0C7C->state != 0x100) || FREE_VIEW) {
        float zone;

        if (dword_7B0C7C->unkF5C) {
            zone = dword_7B0C7C->settings->unk74 == 2 ? 0.0f : 0.5f;
            if (turn[0] > 0.0f)
                more[0] = OVER_ZONE(turn[0], zone);
            else
                more[0] = UNDER_ZONE(turn[0], zone);
            if (turn[1] > 0.0f)
                more[1] = OVER_ZONE(turn[1], zone);
            else
                more[1] = UNDER_ZONE(turn[1], zone);
        } else {
            zone = dword_7B0C7C->state == 0x40 ? 0.05f : 0.1f;
            if (dword_7B0C7C->settings->unk74 == 2)
                zone = 0.0f;
            more[0] = turn[0];
            more[1] = turn[1];
            more[0] = DEAD_ZONE(turn[0], 0.0f);
            more[1] = DEAD_ZONE(turn[1], zone);
            if (dword_7B0C7C->settings->flags & 1)
                more[1] = 0.0f - more[1];
        }
        if (dword_7B0C7C->settings->unk74 == 2) {
            for (i = 0; i < 2; i++) {
                if (more[i] > 0.95f) {
                    dword_7B0C7C->stickHeld[i] += (1.0f / dword_4E8CEC) * dword_4E7948 * 3.0f;
                    if (dword_7B0C7C->stickHeld[i] > 1.0f)
                        dword_7B0C7C->stickHeld[i] = 1.0f;
                } else
                    dword_7B0C7C->stickHeld[i] = MIN(dword_7B0C7C->stickHeld[i], 0.0f);
                if (more[i] < -0.95f) {
                    dword_7B0C7C->stickHeld[i] -= (1.0f / dword_4E8CEC) * dword_4E7948 * 3.0f;
                    if (dword_7B0C7C->stickHeld[i] < -1.0f)
                        dword_7B0C7C->stickHeld[i] = -1.0f;
                } else
                    dword_7B0C7C->stickHeld[i] = MAX(0.0f, dword_7B0C7C->stickHeld[i]);
                more[i] *= 0.9f;
                more[i] += dword_7B0C7C->stickHeld[i] * 0.5f;
            }
        }
    }
    switch (dword_7B0C7C->pitchReturn) {
    case 0:
        if (more[1] != 0.0f && absFloat(stick[0]) > 0.0f)
            dword_7B0C7C->pitchReturn = 1;
        else if (more[1] == 0.0f && absFloat(stick[0]) > 0.75f)
            dword_7B0C7C->pitchReturn = 2;
        break;
    case 1:
        if (absFloat(stick[0]) == 0.0f)
            dword_7B0C7C->pitchReturn = 0;
        break;
    case 2:
        if (more[1] != 0.0f)
            dword_7B0C7C->pitchReturn = 1;
        break;
    }
    sub_258910(stick, more);
    more[0] *= speed;
    more[1] *= speed;
    if (dword_7B0C7C->state == 0x80) {
        sub_258A20(chr->unkC14, more);
    } else if (dword_7B0C7C->state == 0x40) {
        sub_25D270(chr->unkC14, more);
    } else if (dword_7B0C7C->state != 0x20 && dword_7B0C7C->state != 0x100) {
        float rate = 1.0f;
        if (((unsigned char)dword_7B0C7C->flags & 0x80) || FREE_VIEW) {
            float zoom = dword_7B0CC0 ? dword_7B0CC0->unk384 / viewGetFov(dword_7B0CC0) : 1.0f;
            if (dword_7B0C7C->unkF7C)
                rate = dword_7B0C7C->settings->unk74 == 2 ? 0.65f : 0.65f;      /* the same for both, as in the original */
            if (dword_7B0C7C->unkF5C) {
                dword_7B0C7C->unkF80 = 1.0f;
                rate = 1.0f;
            }
            dword_7B0C7C->unkF80 += (rate - dword_7B0C7C->unkF80) * 0.3f;
            dword_7B0C7C->unk100 += dword_7B0C7C->unkF80 * dword_7B0CB8 / dword_4E8CEC * more[0] * dword_4E794C * zoom;
            if (dword_7B0C7C->pitchReturn == 2 && (dword_7B0C7C->settings->flags & 8)) {
                dword_7B0C7C->unk104 -= dword_7B0C7C->unk104 * dword_4E794C * 0.05f;
                if (absFloat(dword_7B0C7C->unk104) < 0.5f)
                    dword_7B0C7C->pitchReturn = 1;
            } else
                dword_7B0C7C->unk104 += (1.0f - (1.0f - dword_7B0C7C->unkF80) * 0.5f) * dword_7B0CBC / dword_4E8CEC * dword_4E794C * zoom * more[1];
            while (dword_7B0C7C->unk100 < 0.0f)
                dword_7B0C7C->unk100 += 360.0f;
            while (dword_7B0C7C->unk100 >= 360.0f)
                dword_7B0C7C->unk100 -= 360.0f;
        }
        if (dword_7B0C7C->unk104 < 0.0f - dword_7B0C80)
            dword_7B0C7C->unk104 = 0.0f - dword_7B0C80;
        if (dword_7B0C7C->unk104 > dword_7B0C80)
            dword_7B0C7C->unk104 = dword_7B0C80;
    }
    if (dword_7B0C7C->state != 0x80 && dword_7B0C7C->state != 0x40 && dword_7B0C7C->state != 0x400
        && dword_7B0C7C->state != 0x200 && (dword_7B0C7C->flags & 0x10)) {
        stick[0] *= 0.6f;
        stick[1] *= 0.6f;
    }
}

/* what the player aims with: the kind of mark on the screen and its size (guess), and what counts as a target */
void sub_25C120(Player *player)
{
    Chr *chr = player->prop->chr;
    int state = player->state;

    if (player->controller < 0)
        return;
    player->unk14F8 = 1;
    player->unk14FC = 1.0f;
    player->unk102C = 0.0f;
    player->unk1024 = 0;
    player->unk1028 = 0;
    if (player->view && player->view->unk218 == 27)
        return;
    switch (state) {
    case 0x2000:
    case 0x10000:
        return;
    case 0x40:
    case 0x400: {
        Unit **mounted;

        if (chr->unkC14 && chr->unkC14->unit) {
            player->unk14F8 = off_4F9BAC[chr->unkC14->unit->gun->weapon].unk54;
            return;
        }
        mounted = sub_17A190(chr);
        if (mounted && *mounted && (*mounted)->gun)
            player->unk14F8 = off_4F9BAC[(*mounted)->gun->weapon].unk54;
        else
            player->unk14F8 = 0;
        return;
    }
    case 0x80:
        if (dword_79094C == 4)
            player->unk14F8 = 33;
        else if (!sub_36CF00(dword_7B0C7C))
            player->unk14F8 = 10;
        return;
    case 0x100:
    case 0x1000:
    case 0x8000:
    case 0x100000:
        player->unk14F8 = player->unk1574;
        return;
    case 0x20000:
        player->unk14F8 = 37;
        return;
    case 0x80000:
        player->unk14F8 = 38;
        return;
    }
    if (!sub_1B6A10(chr, 0) && !sub_1B6A10(chr, 1)) {
        player->unk14F8 = 0;
        return;
    }
    if (chr->gun[1].weapon != -1 || (chr->gun[0].weapon != -1 && !sub_1B5880(&player->gun[0]))) {
        int weapon = chr->gun[1].weapon;
        Gun *gun = &player->gun[1];

        if (weapon == -1 && !sub_1B5880(&player->gun[0])) {
            weapon = chr->gun[0].weapon;
            gun = &player->gun[0];
        }
        player->unk14F8 = off_4F9BAC[weapon].unk54;
        if (sub_1B5840(player, gun)) {
            int other = off_4F9BAC[weapon].unk58;
            if (other != -1)
                player->unk14F8 = other;
        }
        player->unk14FC = sub_1B69A0(gun);
    }
    if (player->flags & 0x40)
        player->unk14FC = 1.0f;
    if (player->unk14F8 == 31 && dword_79094C == 11) {
        player->unk1024 |= 1;
        player->unk102C = 0.95f;
        player->unk1028 = 1;
    } else if (player->unk14F8 == 13 || player->unk14F8 == 31) {
        player->unk102C = 0.85f;
        player->unk1028 = 1;
    } else if (player->unk14F8 == 9 || player->unk14F8 == 32) {
        player->unk102C = 0.93f;
        player->unk1028 = 1;
    }
    if (chr->unk094 == 12) {
        player->unk1028 = 1;
        player->unk102C = 0.85f;
    }
}

#define TO_FLOAT(x) ((float)(x))
#define SQ(x) ((x) * (x))
#define SUM_SQ(x, y) (SQ(x) + SQ(y))

static __inline float lengthOf(float x, float y)
{
    return TO_FLOAT(sqrt(SUM_SQ(x, y)));
}

static __inline float limited(float x, float lo, float hi)
{
    if (x > hi)
        x = hi;
    else if (x < lo)
        x = lo;
    return x;
}

/* a stick in a circle: 1 at the most, and squared, so that small movements are finer */
static __forceinline void stickRound(float *stick)
{
    float length = limited(lengthOf(stick[0], stick[1]), -1.0f, 1.0f);

    if (length > 0.0f) {
        int angle = (unsigned int)((float)atan2(stick[1], stick[0]) * 325.94931f + 0.5f);
        stick[0] = dword_7A38A0[(angle + 512) & 0x7FF] * length * length;
        stick[1] = dword_7A38A0[angle & 0x7FF] * length * length;
    }
}

/* reads the two sticks: turn for the view, stick for the way; the way changes only so fast */
void sub_25CE80(float *turn, float *stick)
{
    int seated;

    if (dword_7B0C7C->state & 0x22100) {
        stick[0] = stick[1] = 0.0f;
        turn[0] = turn[1] = 0.0f;
        return;
    }
    seated = 0;
    if (dword_7B0C7C->state == 0x80 && dword_7B0C7C->prop->chr->unkC14->modelNum)
        seated = 1;
    if (!dword_7B0C7C->unkF5C && dword_7B0C7C->state != 0x40 && !seated) {
        turn[0] = -sub_CF200(dword_7B0C7C, 17);
        turn[1] = sub_CF200(dword_7B0C7C, 16);
        sub_42920(dword_7B0C7C->num, 0.25f);
        stickRound(turn);
        stick[0] = sub_CF200(dword_7B0C7C, 14);
        stick[1] = sub_CF200(dword_7B0C7C, 15);
    } else {
        sub_42920(dword_7B0C7C->num, 0.0f);
        if (dword_7B0C7C->settings->unk74 == 2)
            sub_42920(dword_7B0C7C->num, 0.2f);
        turn[0] = -sub_CF200(dword_7B0C7C, 21);
        turn[1] = sub_CF200(dword_7B0C7C, 20);
        sub_42920(dword_7B0C7C->num, 0.25f);
        stick[0] = sub_CF200(dword_7B0C7C, 18);
        stick[1] = sub_CF200(dword_7B0C7C, 19);
        stickRound(turn);
        if ((dword_7B0C7C->settings->flags & 1) && dword_7B0C7C->state != 0x40
            && (dword_7B0C7C->state != 0x80 || dword_7B0C7C->unkF5C))
            turn[1] = 0.0f - turn[1];
    }
    {
        float highX = 1.0f / dword_4E8CEC * dword_49F2A0[dword_7B0C7C->unk11C] * dword_4E794C + dword_7B0C7C->unkFC4;
        float ahead = 1.0f / dword_4E8CEC * dword_49F2B0[dword_7B0C7C->unk11C] * dword_4E794C;
        float highY = ahead + dword_7B0C7C->unkFC8;
        float lowX = dword_7B0C7C->unkFC4 - 1.0f / dword_4E8CEC * dword_49F2A8[dword_7B0C7C->unk11C] * dword_4E794C;
        float lowY = dword_7B0C7C->unkFC8 - ahead;

        if (stick[0] > highX)
            stick[0] = highX;
        if (stick[0] < lowX)
            stick[0] = lowX;
        if (stick[1] > highY)
            stick[1] = highY;
        if (stick[1] < lowY)
            stick[1] = lowY;
    }
    if (dword_7B0C7C->flags & 0x8000) {
        stick[0] = 0.0f;
        stick[1] = 0.0f;
    }
}

/* the player on a ladder: his character climbs, and the eyes are where its head is. stick: aside and ahead */
void sub_25E400(float *stick, float climb)
{
    Prop *prop = dword_7B0C7C->prop;
    Chr *chr = prop->chr;
    PlayerView *view = dword_7B0C7C->view;
    Vec3 eyes;
    Mtx turn;
    Piece *ladder = (Piece *)dword_7B0C7C->unkFF8;

    if (!ladder) {
        playerSetState(dword_7B0C7C, 4);
        dword_7B0C7C->flags |= 0x200;
        if (view)
            sub_CBCF0(view, 6, prop);
        return;
    }
    if (view) {
        float way = dword_7B0C7C->settings->flags & 1 ? -1.0f : 1.0f;
        sub_CAFB0(view, view->unkFEC, stick[1] * 0.2f + 0.5f, view->unk2E8.x, view->unk2E8.y, 0.0f, view->unk2E8.z, stick[0] * 60.0f,
                  way * stick[1] * 30.0f, 0.0f, 0.0f, view->unk300, view->unkFF4);
    }
    if (sub_25DD70(chr, ladder, climb)) {
        playerSetState(dword_7B0C7C, 2);
        dword_7B0C7C->unkFF8 = 0;
        sub_1B6650(chr);
    }
    dword_7B0C7C->unk100 = prop->heading;
    dword_7B0C7C->unk104 = 0.0f;
    dword_7B0C7C->place.x = prop->pos.x;
    dword_7B0C7C->place.y = prop->pos.y;
    dword_7B0C7C->place.z = prop->pos.z;
    eyes.x = prop->obj->mtx[prop->obj->bones->unk54 * 16 + 12];
    eyes.y = prop->obj->mtx[prop->obj->bones->unk54 * 16 + 13];
    eyes.z = 0.0f;
    sub_153440(&turn, prop->heading * 0.017453292f);
    matTransformPoint(&turn, &eyes);
    dword_7B0C7C->unk0B4.x = prop->pos.x + eyes.x;
    dword_7B0C7C->unk0B4.y = prop->pos.y + eyes.y;
    dword_7B0C7C->unk0B4.z = eyes.z + prop->pos.z;
}

/* the zoom of the gun: which button holds or turns it, how far it goes, and the view that follows it */
void sub_25E650(void)
{
    int before = dword_7B0C7C->flags;
    Chr *chr = dword_7B0C7C->prop->chr;
    int keep = sub_1B7DF0(&dword_7B0C7C->gun[1]);

    if (dword_7B0C7C->state == 16) {
        dword_7B0C7C->flags &= ~0x20;
        dword_7B0C7C->flags &= ~0x100;
    } else if (!sub_259D90()) {
        if (dword_7B0C7C->flags & 0x20)
            dword_7B0C7C->flags |= 0x100;
        dword_7B0C7C->flags &= ~0x20;
    } else if ((dword_7B0C7C->flags & 0x100) || (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[4])) {
        if (dword_7B0C7C->settings->flags & 2)
            dword_7B0C7C->flags ^= 0x20;
        else
            dword_7B0C7C->flags |= 0x20;
        dword_7B0C7C->flags &= ~0x100;
    } else if (!(dword_7B0C7C->settings->flags & 2)) {
        if (padGetPressed(dword_7B0C7C->num) & dword_7B0C7C->controls.button[4])
            dword_7B0C7C->flags &= ~0x20;
    }
    if (!(dword_7B0C7C->settings->flags & 2) && (padGetPressed(dword_7B0C7C->num) & dword_7B0C7C->controls.button[4]))
        dword_7B0C7C->flags &= ~0x100;
    if (byte_7DE455 == 10 && dword_79094C == 56)
        dword_7B0C7C->flags &= ~0x20;
    if (dword_7B0CC0) {
        if (dword_7B0C7C->flags ^ before) {
            if (dword_7B0C7C->flags & 0x20) {
                dword_7B0CC0->unk388 = dword_7B0CC0->unk38C;
                dword_7B0CC0->unk384 = dword_7B0CC0->unk390;
                if (keep)
                    dword_7B0C7C->flags |= 0x40;
            } else {
                sub_259DF0();
            }
        }
        if (dword_7B0C7C->flags & 0x20) {
            statAdd(58, chr->index, (1.0f / dword_4E8CEC) * dword_4E794C);
            if (sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[6])
                dword_7B0CC0->unk388 -= (60.0f / dword_4E8CEC) * dword_4E794C;
            if (sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[7])
                dword_7B0CC0->unk388 += (60.0f / dword_4E8CEC) * dword_4E794C;
            if (dword_7B0CC0->unk388 < dword_7B0CC0->unk394)
                dword_7B0CC0->unk388 = dword_7B0CC0->unk394;
            if (dword_7B0CC0->unk388 > dword_7B0CC0->unk390)
                dword_7B0CC0->unk388 = dword_7B0CC0->unk390;
        } else if (keep && (dword_7B0C7C->flags & 0x40) && dword_7B0CC0->unk384 == dword_7B0CC0->unk388) {
            dword_7B0CC0->unk388 = viewGetFov(dword_7B0CC0);
            dword_7B0CC0->unk384 = dword_7B0CC0->unk388;
            dword_7B0C7C->flags &= ~0x40;
        }
    }
    if (dword_7B0CC0) {
        if (dword_7B0CC0->unk218 != 27 && dword_7B0CC0->unk218 != 30 && dword_7B0CC0->unk388 != dword_7B0CC0->unk384) {
            float step = dword_7B0CC0->unk388 - dword_7B0CC0->unk384;
            float most = (120.0f / dword_4E8CEC) * dword_4E794C;

            if (step > most)
                step = most;
            if (step < 0.0f - most)
                step = 0.0f - most;
            dword_7B0CC0->unk384 += step;
        }
        dword_7B0CC0->flags &= ~0x80;
        if (dword_7B0C7C->flags & 0x40)
            dword_7B0CC0->flags |= 0x80;
        sub_25A490();
    }
}

int sub_25EA20(Vec3 *move, int b, float *c, float d, float e, float ahead, float *forward, float *aside, float side)
{
    if (dword_7B0C7C->state != 0x200)
        return 0;
    sub_25E400(c, d);
    return 1;
}

int sub_25EC30(int i)
{
    Rec568 *it = &dword_75F5D0[i];
    int room = sub_9CC40(sub_6BB90(it->checkpoint, i)[1]);
    if (!it->unk04)
        return -1;
    return room;
}

int sub_25EE60(int i)
{
    if (!dword_75F5D0)
        return 0;
    return dword_75F5D0[i].unk04;
}

int sub_25EE80(int i)
{
    if (!dword_75F5D0)
        return 0;
    if (dword_75F5D0[i].unk04 == 0)
        return 0;
    return dword_75F5D0[i].checkpoint + 1;
}

int sub_25EEB0(void)
{
    return dword_75F5D4;
}

int sub_25EF30(int bit)
{
    if (dword_75F5D0[dword_7B0C7C->num].unk04 & (1 << bit))
        return 2;
    if (!(dword_7DE45C & 0x10000) && sub_35DE60())
        return 0;
    return 1;
}

int sub_25F220(void)
{
    return dword_7DE30C == 7 || (dword_7DE30C == 4 && byte_7DE455 == 10);
}

void sub_25F250(int i)
{
    ObjectiveState *b = &dword_7A2820[i];
    int id = dword_74C36C->objectives[i].team;
    b->done = 0;
    if (sub_33E620(id))
        b->done = 1;
}

int sub_25FA10(int id)
{
    int i;
    for (i = 0; i < dword_78B520; i++)
        if (dword_78B2E0[i].id == id)
            return i;
    return 0;
}

void sub_25FA40(int a)
{
    dword_75F5E0 = a;
}
