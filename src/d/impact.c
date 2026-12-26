/* Two rings of 10 slots at 0x7AF620: things that fly out of a gun at a shot (guess: cartridges), turn, fall to the floor and stay a while.
   [0] those of the gun in the player's own view, [1] those of the guns that characters hold. Each owns a prop. */
#include <string.h>
#include <math.h>
#include "actors.h"
#include "game.h"
#include "maths.h"
#include "model.h"
#include "weapons.h"
#include "curves.h"
#include "nearby.h"
#include "shots.h"

typedef struct {            /* 0x5C bytes */
    Mtx   matrix;           /* 00 how it lay in the gun */
    Prop *prop;             /* 40 */
    Vec3  turn;             /* 44 */
    int   age;              /* 50 ticks */
    float floor;            /* 54 height at which it bounces: that of who shot */
    int   views;            /* 58 bits of the players who see it */
} ImpactMark;
ASSERT_SIZE(ImpactMark, 0x5C);

typedef struct {            /* 0x3A0 bytes */
    ImpactMark slots[10];
    int  first, count;      /* 398 */
} SlotList;
ASSERT_SIZE(SlotList, 0x3A0);

extern SlotList g_slots[2];
extern const int g_slotModels[4];


void slotsLoadModels(void)
{
    int i;
    for (i = 0; i < 4; i++)
        sub_A5E40(g_slotModels[i]);
}

void slotsClear(void)
{
    memset(g_slots, 0, 0x740);
}

void slotsFree(void)
{
    int i, j;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 10; j++)
            if (g_slots[i].slots[j].prop) {
                propFree(g_slots[i].slots[j].prop);
                g_slots[i].slots[j].prop = 0;
            }
}

/* the next slot of a ring; the oldest one goes when it is full. 0: no prop left */
static ImpactMark *sub_F6C00(int which)
{
    SlotList *list = &g_slots[which];
    int i;

    if (!propCanAlloc(1))
        return 0;
    if (list->count >= 10) {
        list->count--;
        if (list->slots[list->first].prop) {
            propFree(list->slots[list->first].prop);
            list->slots[list->first].prop = 0;
        }
        list->first++;
        if (list->first >= 10)
            list->first = 0;
    }
    i = list->first + list->count;
    if (i >= 10)
        i -= 10;
    list->count++;
    return &list->slots[i];
}

/* handler 2 of the prop: its matrix */
void sub_F6CA0(Prop *prop)
{
    ImpactMark *mark = prop->data;

    if (mark && prop->obj->mtx) {
        Mtx turn;

        matFromEuler(&turn, prop->unk0C0 * 0.017453292f, 0.0f, prop->unk0C8 * 0.017453292f);
        matMul(prop->obj->mtx, &mark->matrix, &turn);
        prop->obj->mtx[12] = 0.0f;
        prop->obj->mtx[13] = 0.0f;
        prop->obj->mtx[14] = 0.0f;
        prop->flags018 |= 2;
        prop->flags |= 0x200000;
    }
}

/* moves them */
void sub_F6D50(void)
{
    int i, k;

    for (i = 0; i < 2; i++) {
        SlotList *list = &g_slots[i];
        int n = list->first;

        for (k = list->count; k > 0; k--) {
            ImpactMark *mark = &list->slots[n++];

            if (n >= 10)
                n = 0;
            if (!mark->prop->roomNum)
                mark->prop->flags &= ~1;
            if (mark->age >= 100) {
                list->count--;
                if (list->slots[list->first].prop) {
                    propFree(list->slots[list->first].prop);
                    list->slots[list->first].prop = 0;
                }
                list->first++;
                if (list->first >= 10)
                    list->first = 0;
            } else {
                mark->prop->room = (mark->prop->room & 0xFFFF0000) | mark->views;
                if (!(mark->prop->flags & 1)) {
                    sub_966E0(mark->prop->obj, 1, 0.0f);
                    mark->prop->flags |= 1;
                } else {
                    int t;

                    mark->prop->pos.x += mark->prop->unk0B4 * dword_4E794C;
                    mark->prop->pos.y += mark->prop->unk0B8 * dword_4E794C;
                    mark->prop->pos.z += mark->prop->unk0BC * dword_4E794C;
                    mark->prop->unk0C0 += ((60.0f / dword_4E8CEC) * dword_4E794C) * mark->turn.x;
                    mark->prop->unk0C8 += (60.0f / dword_4E8CEC) * mark->turn.z * dword_4E794C;
                    mark->prop->unk0B8 -= 9.8f / dword_4E8CEC / dword_4E8CEC * dword_4E794C;
                    for (t = 0; t < dword_4E7944; t++) {
                        mark->prop->unk0B4 *= 0.97f;
                        mark->prop->unk0BC *= 0.97f;
                    }
                    if (mark->prop->pos.y <= mark->floor) {
                        mark->prop->pos.y = mark->floor;
                        mark->prop->unk0B8 *= -0.5f;
                        mark->prop->unk0B4 *= 0.5f;
                        mark->prop->unk0BC *= 0.5f;
                        if (mark->prop->unk0B8 < 0.01f) {
                            mark->prop->unk0B8 = 0.0f;
                            mark->prop->unk0B4 = 0.0f;
                            mark->prop->unk0BC = 0.0f;
                            mark->turn.x = 0.0f;
                            mark->turn.y = 0.0f;
                            mark->turn.z = 0.0f;
                        } else {
                            mark->turn.x = mark->prop->unk0B4 * 50.0f;
                            mark->turn.z = mark->prop->unk0BC * 50.0f;
                        }
                    }
                }
                mark->age += dword_4E7944;
            }
        }
    }
}

#define RANDOM() (syncRand() * 2.3283064e-10f)

static __forceinline float sqrtGuess(float x)
{
    int bits = (*(int *)&x >> 1) + 0x1FC00000;
    return *(float *)&bits;
}

/* 1 / sqrt(square), nearly */
static __forceinline float inverseRoot(float square)
{
    if (square > 0.0001f) {
        float root = sqrtGuess(square);

        return 1.0f / ((root * root + square) / (root * 2.0f));
    }
    return 0.1f;
}

/* one flies out of a gun. flags 1: of the gun in the player's own view (gun), else of the one that a character holds (held) */
void sub_F7070(int player, int flags, int kind, HeldGun *held, Gun *gun, WeaponDef *def, WeaponMode *mode, Chr *chr)
{
    Vec3 rot = { 0.0f, 0.0f, 0.0f };
    Vec3 dir;
    ImpactMark *mark = sub_F6C00(!(flags & 1));
    float x, y, z;

    if (!mark)
        return;
    if (flags & 1) {
        Mtx turn;
        float dx, dy, dz, inv, speed;

        mark->prop = propCreate(g_slotModels[kind], &gun->unk10, &rot, 0, 0);
        mark->prop->unk032 = 1;
        mark->prop->flags = 0;
        mark->prop->roomNum = dword_7B0C7C->prop->roomNum;
        mark->prop->data = mark;
        sub_A5CE0(mark->prop, 2, sub_F6CA0);
        matFromEuler(&turn, gun->model->unk0C0 * 0.017453292f, gun->model->heading * 0.017453292f, gun->model->unk0C8 * 0.017453292f);
        matMul(&mark->matrix, &turn, dword_7B0CC0->mtx210);
        dx = gun->unk20.x - gun->unk10.x;
        dy = gun->unk20.y - gun->unk10.y;
        dz = gun->unk20.z - gun->unk10.z;
        inv = inverseRoot(dx * dx + dy * dy + dz * dz);
        dir.x = inv * dx;
        dir.y = inv * dy;
        dir.z = inv * dz;
        sub_153DA0(&dir, RANDOM() * 6.2831855f, RANDOM() * mode->unk58 * 3.1415927f);
        speed = (RANDOM() * 0.3f + 0.85f) * mode->unk5C;
        dir.x *= speed;
        dir.y *= speed;
        dir.z *= speed;
    } else {
        mark->prop = propCreate(g_slotModels[kind], &held->unk10, &rot, 0, 0);
        mark->prop->unk032 = 1;
        mark->prop->flags = 0;
        mark->prop->roomNum = dword_7B0C7C->prop->roomNum;
        mark->prop->data = mark;
        sub_A5CE0(mark->prop, 2, sub_F6CA0);
        matFromEuler(&mark->matrix, chr->prop->unk0C0 * 0.017453292f, (chr->prop->heading + 180.0f) * 0.017453292f, chr->prop->unk0C8 * 0.017453292f);
        mark->matrix.m[3][0] = 0.0f;
        mark->matrix.m[3][1] = 0.0f;
        mark->matrix.m[3][2] = 0.0f;
        dir.x = (held->unk20.x - held->unk10.x) * mode->unk5C;
        dir.y = (held->unk20.y - held->unk10.y) * mode->unk5C;
        dir.z = (held->unk20.z - held->unk10.z) * mode->unk5C;
    }
    mark->prop->unk0B4 = dir.x;
    mark->prop->unk0B8 = dir.y;
    mark->prop->unk0BC = dir.z;
    if (dword_4E7944 > 0) {
        x = chr->prop->velocity.x * (1.0f / dword_4E794C);
        y = chr->prop->velocity.y * (1.0f / dword_4E794C);
        z = chr->prop->velocity.z * (1.0f / dword_4E794C);
    } else {
        x = 0.0f;
        z = 0.0f;
        y = 1.0f;
    }
    mark->prop->unk0B4 += x;
    mark->prop->unk0B8 += y;
    mark->prop->unk0BC += z;
    mark->prop->pos.x += mark->prop->unk0B4 * dword_4E794C;
    mark->prop->pos.y += mark->prop->unk0B8 * dword_4E794C;
    mark->prop->pos.z += mark->prop->unk0BC * dword_4E794C;
    mark->turn.x = mark->prop->unk0B4 * 50.0f;
    mark->turn.y = 0.0f;
    mark->turn.z = mark->prop->unk0BC * 50.0f;
    mark->floor = chr->prop->pos.y;
    mark->age = 0;
    if (flags & 1) {
        if (player >= 0 && player < 16) {
            if (g_players[player].view)
                mark->views = 1 << g_players[player].view->num;
            else
                mark->views = 0;
        }
    } else if (player >= 0 && player < 16) {
        if (g_players[player].view && (g_players[player].view->flags & 4))
            mark->views = ((1 << g_numViews) - 1) & ~(1 << g_players[player].view->num) & 0xFFFF;
        else
            mark->views = ((1 << g_numViews) - 1) & 0xFFFF;
    } else {
        mark->views = ((1 << g_numViews) - 1) & 0xFFFF;
    }
}
