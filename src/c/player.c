#include <string.h>
#include <math.h>
#include "actors.h"
#include "game.h"
#include "effects.h"
#include "system.h"
#include "maths.h"
#include "cpu.h"
#include "propcalls.h"
#include "chrcalls.h"
#include "menucalls.h"
#include "worldcalls.h"


void sub_CF4A0(Prop *p)
{
    sub_379650(((Chr *)p->data)->fx.emitters);
    p->flags &= ~1;
}

void sub_CF4D0(int *a, char *name)
{
    if (a[1] >= 0) {
        if (!name)
            sub_12D810(a[1], -1);
        else
            sub_12D350(a[1], 3, name, 0);
    }
}

#define SQ(x) ((x) * (x))
#define LENGTH_SQ(v) (SQ((v)->x) + SQ((v)->y) + SQ((v)->z))
#define LENGTH(v) ((float)sqrt(LENGTH_SQ(v)))

/* How far a point is along a direction, and the length of the direction, in the third and fourth number of a mark (guess). It stands in this file: sub_D0730 has it written in */
void sub_CF510(Vec3 *from, Vec3 *dir, AimMark *out)
{
    Vec3 unit;
    float inv;
    out->distance = LENGTH(dir);
    inv = 1.0f / out->distance;
    unit.x = dir->x * inv;
    unit.y = dir->y * inv;
    unit.z = dir->z * inv;
    out->score = from->z * unit.z + from->y * unit.y + from->x * unit.x;
}

void sub_D0CA0(void)
{
    Prop *p = dword_7B0C7C->prop;
    if (dword_7B0C7C->state != 0x400) {
        p->pos.x = dword_7B0C7C->unk0A8;
        p->pos.y = dword_7B0C7C->unk0AC;
        p->pos.z = dword_7B0C7C->unk0B0;
    }
}

int playerIsDead(Player *p) { return p->state == 0x10 || p->state == 0x40000; }

void viewSetShake(PlayerView *v, float time, float amount, float type);
void viewAddShake(PlayerView *v, float time, float amount, float type);

void playerSetShake(Player *p, float time, float amount, float type)
{
    if (p->view && !(p->state & 0x1121E0) && (p->view->flags & 4))
        viewSetShake(p->view, time, amount, type);
}

void playerAddShake(Player *p, float time, float amount, float type)
{
    if (p->view)
        viewAddShake(p->view, time, amount, type);
}

void playersSetShake(float time, float amount, float type)
{
    int i;
    for (i = 0; i < g_numPlayers; i++) {
        Player *p = &g_players[i];
        if (p->view && !(p->state & 0x1121E0) && (p->view->flags & 4))
            viewSetShake(p->view, time, amount, type);
    }
}

void playerSetState(Player *p, int state)
{
    if (p->state != 0x10) {
        p->prevState = p->state;
        p->state = state;
        p->stateTime = 0;
        p->flags &= ~0x20400;
    }
}

int playerGetViewNum(Player *p)
{
    if (p->view)
        return p->view - g_views;
    return -1;
}

/* start and end of a cut scene: all players go to state 0x100 and back to 2 */
void sub_1B6690(void), sub_1B66A0(void);
void sub_2488D0(void);

void sub_D4B00(Player *p, CameraDef *a, void (*b)(), int c, int d, void (*done)(void))
{
    int i;
    dword_7DE45C |= 0x2000000;
    for (i = 0; i < g_numPlayers; i++)
        sub_1B6600(g_players[i].prop->data);
    sub_1B6690();
    playerSetState(p, 0x100);
    sub_CB450(p->view, a, p->prop);
    p->unk1574 = d;
    p->unk157C = b;
    p->unk1580 = done;
    p->unk1578 = c;
    if (!sub_2F2EF0())
        sub_CB110(p);
}

void sub_D4BE0(Player *p)
{
    int i;
    dword_7DE45C &= ~0x2000000;
    if (p->unk1580)
        p->unk1580();
    p->unk1580 = 0;
    p->unk157C = 0;
    sub_2488D0();
    sub_1B66A0();
    for (i = 0; i < g_numPlayers; i++) {
        Chr *c = g_players[i].prop->data;
        sub_36CF10(sub_36CF00(&g_players[i]));
        sub_CBCF0(g_players[i].view, 0, g_players[i].prop);
        playerSetState(&g_players[i], 2);
        sub_1B6650(c);
        if (!c->unk094) {
            /* only a copy that is not a plain int gives the original code; the real type of the field is unknown */
            *(float *)&c->unk094 = *(float *)&c->unk09C;
            if (!c->unk094)
                c->unk094 = 1;
        }
    }
    sub_CB240();
}

int   sub_DA220(Chr *chr);

float sub_1B9950(int weapon), sub_1B9980(int weapon);

/* how much slower a player walks with a gun: 1 not at all (a guess) */
float sub_CFFA0(Player *player, int gun)
{
    float speed = 1.0f;
    Chr *chr = player->prop->chr;
    if (player->state == 0x40 || player->state == 0x80) {
        if (chr->unkC14) {
            Unit *unit = chr->unkC14->unit;

            if (unit->gun && unit->gun->weapon >= 0 && unit->gun->weapon < 66)
                speed = sub_1B9950(unit->gun->weapon);
        }
    } else {
        if (gun == 2)
            speed = 0.965f;
        else if (gun == 0) {
            if (player->flags & 0x40)
                speed = byte_7DE455 != 10 ? 0.999f : 1.0f;
            else
                speed = sub_1B9950(chr->gun[1].weapon);
        } else if (gun == 1)
            speed = sub_1B9980(chr->gun[1].weapon);
    }
    if (!(player->flags & 0x80))
        speed = 1.0f - (1.0f - speed) * 8.0f;
    return speed;
}

/* the lowest of the values of the three guns */
float sub_D0090(Player *player)
{
    float lowest = 1.0f;
    int i;
    for (i = 0; i < 3; i++) {
        float x = sub_CFFA0(player, i);
        if (x < lowest)
            lowest = x;
    }
    return lowest;
}

/* may the player aim at it (?) */
int sub_D00F0(Player *player, Prop *prop)
{
    if (prop->kind == 8) {
        Chr *chr = prop->chr;
        if (chr->prop->health > 0.0f && !sub_D6F00(player, chr) && sub_DA220(chr))
            return 1;
    } else {
        if (prop->health > 0.0f && (prop->flags & 1) && sub_9E6F0(prop))
            return 1;
    }
    return 0;
}

/* near enough to the player's eyes, or he looks through a scope (?) */
int sub_D0160(Player *player, Prop *prop)
{
    float z = player->unk0B4.z - prop->pos.z;
    float y = player->unk0B4.y - prop->pos.y;
    float x = player->unk0B4.x - prop->pos.x;
    if ((float)sqrt(x * x + y * y + z * z) > 50.0f && !(player->flags & 0x40))
        return 0;
    return 1;
}

int  sub_CFF20(Player *player);

static __forceinline void vecNormalize(Vec3 *v)
{
    float sq = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (sq > 1e-7f) {
        float inv = divSqrt(1.0f, sq);
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

/* the character that he aims at best, -1 none; its place and the way there */
int sub_D01C0(Vec3 *pos, Vec3 *dir)
{
    dword_7B0C7C->unkF7C = 0;
    if (sub_CFF20(dword_7B0C7C)) {
        float least = sub_D0090(dword_7B0C7C);
        float best = least;
        int i, found = -1;

        for (i = 0; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];
            if (chr) {
                AimMark *mark = &dword_7B0C7C->marks[chr->index];
                if ((mark->flags & 2) && mark->score > best && sub_D00F0(dword_7B0C7C, chr->prop)) {
                    Mtx place, head;
                    Vec3 at, way;
                    float limit = least;

                    sub_1534E0(&place, chr->prop->pos.x, chr->prop->pos.y, chr->prop->pos.z, chr->prop->heading * 0.017453292f);
                    matMul(&head, chr->prop->obj->mtx + chr->prop->obj->bones->neck * 16, &place);
                    at.x = head.m[3][0];
                    at.y = chr->neckHeight;
                    at.z = head.m[3][2];
                    way.x = at.x - dword_7B0C7C->unk0B4.x;
                    way.y = at.y - dword_7B0C7C->unk0B4.y;
                    way.z = at.z - dword_7B0C7C->unk0B4.z;
                    sub_CF510((Vec3 *)&dword_7B0C7C->unk0C0, &way, mark);
                    if (byte_7DE456 == 8)
                        limit = 1.0f - (float)(dword_74C37C - chr->rank - 1) / (float)(dword_74C37C - 1) * (1.0f - least);
                    if (mark->distance > 15.0f && limit < 0.9999f) {
                        float part = 0.0f;
                        if (mark->distance < 40.0f) {
                            part = 1.0f - (mark->distance - 15.0f) * 0.04f;
                            part = part * part * part;
                        }
                        limit = (1.0f - part) * 0.9999f + part * limit;
                    }
                    if (mark->score > limit) {
                        if (mark->score > sub_CFFA0(dword_7B0C7C, 2))
                            dword_7B0C7C->unkF7C = g_chrs[chr->index].prop;
                        best = mark->score;
                        found = chr->index;
                        pos->x = at.x;
                        pos->y = at.y;
                        pos->z = at.z;
                        dir->x = way.x;
                        dir->y = way.y;
                        dir->z = way.z;
                    }
                }
            }
        }
        if (found >= 0) {
            if (best > sub_CFFA0(dword_7B0C7C, 1) || best > sub_CFFA0(dword_7B0C7C, 0)) {
                if (dword_7B0C7C->state != 0x80) {
                    Prop *prop = g_chrs[found].prop;
                    dword_7B0C7C->unkF88.x = pos->x;
                    dword_7B0C7C->unkF88.y = pos->y;
                    dword_7B0C7C->unkF88.z = pos->z;
                    dword_7B0C7C->unkF84 = prop;
                }
            }
            if (best > sub_CFFA0(dword_7B0C7C, 0)) {
                /* vecNormalize, but the original adds the squares in this order here */
                float sq = dir->x * dir->x + (dir->y * dir->y + dir->z * dir->z);

                if (sq > 1e-7f) {
                    float inv = divSqrt(1.0f, sq);

                    dir->x = inv * dir->x;
                    dir->y = inv * dir->y;
                    dir->z = inv * dir->z;
                }
                return found;
            }
        }
    }
    return -1;
}

/* the same for all he can aim at */
Prop *sub_D0730(Vec3 *pos, Vec3 *dir)
{
    Prop *best = 0;

    dword_7B0C7C->unkF7C = 0;
    if (sub_CFF20(dword_7B0C7C)) {
        int found = 0, i, number;
        float score = sub_D0090(dword_7B0C7C);
        Prop *self = dword_7B0C7C->prop;

        number = sub_D01C0(pos, dir);
        if (number >= 0) {
            Chr *chr = &g_chrs[number];
            best = chr->prop;
            score = dword_7B0C7C->marks[chr->index].score;
        }
        for (i = 0; i < sub_9E2A0(); i++) {
            Prop *prop = sub_9E2B0(i);
            AimMark *mark = &dword_7B0C7C->marks[i + 32];
            if ((mark->flags & 2) && mark->score > score) {
                if (sub_D00F0(dword_7B0C7C, prop)) {
                    Mtx place, head;
                    Vec3 way;

                    sub_1534E0(&place, dword_7B0C7C->unk0A8, dword_7B0C7C->unk0AC, dword_7B0C7C->unk0B0, self->heading * 0.017453292f);
                    matMul(&head, self->obj->mtx + self->obj->bones->neck * 16, &place);
                    way.x = prop->pos.x + prop->centre.x - head.m[3][0];
                    way.y = prop->pos.y + prop->centre.y - head.m[3][1];
                    way.z = prop->pos.z + prop->centre.z - head.m[3][2];
                    sub_CF510((Vec3 *)&dword_7B0C7C->unk0C0, &way, mark);
                    if (mark->score > score) {
                        if (mark->score > sub_CFFA0(dword_7B0C7C, 2))
                            dword_7B0C7C->unkF7C = prop;
                        score = mark->score;
                        pos->x = prop->pos.x + prop->centre.x;
                        pos->y = prop->pos.y + prop->centre.y;
                        pos->z = prop->pos.z + prop->centre.z;
                        best = prop;
                        dir->x = way.x;
                        dir->y = way.y;
                        dir->z = way.z;
                        found = 1;
                    }
                }
            }
            if (found)
                vecNormalize(dir);
        }
        if (best) {
            if (score > sub_CFFA0(dword_7B0C7C, 1) || score > sub_CFFA0(dword_7B0C7C, 0)) {
                if (dword_7B0C7C->state != 0x80) {
                    dword_7B0C7C->unkF88.x = pos->x;
                    dword_7B0C7C->unkF88.y = pos->y;
                    dword_7B0C7C->unkF88.z = pos->z;
                    dword_7B0C7C->unkF84 = best;
                }
            }
            if (score > sub_CFFA0(dword_7B0C7C, 0))
                return best;
        }
        return 0;
    }
    return 0;
}
