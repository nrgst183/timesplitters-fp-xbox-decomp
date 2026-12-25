#include <string.h>
#include <math.h>
#include "actors.h"
#include "profile.h"
#include "system.h"
#include "text.h"
#include "game.h"
#include "level.h"

extern int dword_7B0C78;
#include "net.h"
#include "model.h"
#include "effects.h"
#include "rooms.h"
#include "chrtype.h"
#include "weapons.h"
#include "random.h"
#include "hits.h"
#include "cpu.h"
#include "maths.h"
#include "../e/vehicle.h"
#include "chrmove.h"
#include "chrcalls.h"
#include "drawcalls.h"
#include "paths.h"
#include "menu.h"
#include "animcalls.h"
#include "loading.h"
#include "propcalls.h"
#include "rules.h"
#include "physics.h"
#include "netcalls.h"
#include "worldcalls.h"

void sub_D2190(void);
void sub_1B7B80(Player *player);
void sub_C9440(Vec3 *v);
void sub_25A780(Damage *hit);
void sub_45780(float a);
void sub_D3B90(Player *p);
#include "profile.h"
#include "matchvars.h"
extern ChrDef unk_733110;
extern float dword_7B0CB8, dword_7B0C80;
void sub_25B770();
void sub_CC720(PlayerView *v, int own);
void sub_1B7AA0(Gun *gun, HeldGun *held, int hand);
void sub_1B9D30(Player *player);
void sub_2586A0(void);
void sub_8EA20(AnimSlot *slot, AnimSlot *other, int anim, float speed);
void sub_5FCF0(void *work);
float sub_B99D0(void);
float difficultyValueA(void);
extern CameraDef dword_4DCB10[];
void sub_CEF30(Player *p);
int  sub_25EA20(Vec3 *move, int b, float *c, float d, float e, float side, float *aside, float *forward, float ahead);
void sub_258F50(Vec3 *move, int b, float side, float *aside, float *forward, float ahead);
void sub_D4100(Vec3 *move);
void sub_D4610(Vec3 *move, float side, float *aside, float *forward, float ahead);
void sub_D4820(Vec3 *move, float side, float *aside, float *forward, float ahead);
void sub_258B80(float x, float y, float *stick);
void sub_37AA70(float x, float y, float *stick);
void sub_22B1A0(float *move);
void sub_D0E30(void), sub_D1220(void), sub_D1650(void), sub_D2470(void), sub_36EF80(void);
int  sub_12DF90(int player);
int  sub_35AFB0(Player *player);
void sub_13A270(Player *player);
void pickupsClearPlayer(int player);
void sub_25A420(Player *player);
void clockGet(int *hour, int *minute, int *second);
void sub_2B05A0(Prop *prop, PathNode *node, Vec3 *out);
void sub_BA7D0(int type, int variant, float pitch, Vec3 *pos);
void sub_23F1E0(void), sub_25B720(void), sub_25A3B0(void);
void sub_25E650(void), sub_25A080(void), sub_259E50(void), sub_25A0C0(void);
void sub_25CE80(float *turn, float *stick), sub_25D520(float *turn, float *stick, float *more), sub_25C650(float x, float y, float more), sub_25A7F0(float *turn);
void sub_33E530(Player *player);
int sub_17A000(Chr *chr);
void sub_17DA00(Prop *obj, VehicleInput *input), sub_17AA20(Prop *obj, Prop *rider);
void sub_CBD10(PlayerView *v, Vec3 *pos, float seconds, Vec3 *dir, float fov);
void sub_D0CA0(void);
int sub_65FE0(void);
extern float dword_7B0CB8;                    /* how fast the view turns, degrees per second (guess) */
extern const float dword_47D658[];
/* outside game mode 10: how fast the view turns to the side and up, degrees per second, and the greatest pitch (names guessed; the three stand behind dword_47D658 in the original) */
static const float turnSide = 200.0f, turnUp = 85.0f, mostUp = 75.0f;
extern int dword_7DE328;
Prop *dword_7B0C60[6];                               /* what the player may aim at, */
float dword_7B0CA0[6];                               /* and how good each is */

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

__inline Prop *propFromId(unsigned int *id)
{
    if (*id) {
        Prop *p = &g_props[*id >> 22];
        if (p->id == *id)
            return p;
        *id = 0;
    }
    return 0;
}

/* seconds of this tick */
static __inline float tickSeconds(void)
{
    float seconds = 1.0f / dword_4E8CEC;
    seconds *= dword_4E794C;
    return seconds;
}

/* the eyes are 1.05 to 2 above the ground, except in the levels above 100 */
static __inline void setEyes(Player *player, float x, float y, float z)
{
    float height = y - player->unk0AC;
    player->unk0B4.x = x;
    if (dword_79094C <= 100 && (height < 1.05f || height > 2.0f)) {
        if (height < 1.05f)
            player->unk0B4.y = player->unk0AC + 1.05f;
        if (height > 2.0f)
            player->unk0B4.y = player->unk0AC + 2.0f;
    } else {
        player->unk0B4.y = y;
    }
    player->unk0B4.z = z;
}

/* a new state, unless he is in state 0x10 */
static __inline void changeState(Player *player, int state)
{
    if (player->state != 0x10) {
        player->prevState = player->state;
        player->state = state;
        player->stateTime = 0;
        player->flags &= ~0x20400;
    }
}

static __inline void enterState(Player *player, int state)
{
    if (player->state != state) {
        player->prevState = player->state;
        player->state = state;
        player->stateTime = 0;
        player->flags &= ~0x20400;
    }
}


void sub_CF230(void)
{
    int i;
    if (g_gameFlags & 0x20000000)
        return;
    if (dword_79094C == 101 || dword_79094C == 102 || dword_79094C == 103 || dword_79094C == 104
        || dword_79094C == 105 || dword_79094C == 106 || dword_79094C == 107)
        return;
    for (i = 0; i < g_numPlayers; i++) {
        int c;
        if (g_gameFlags & 0x800000) {
            sub_69E60()->setup.chr[i] = byte_7DE414[i];
            c = sub_69E60()->setup.chr[i];
        } else
            c = byte_7DE414[i];
        if (!(g_gameFlags & 0x100000))
            sub_D7780(c, c);
    }
}

void sub_25EF20(void);
void sub_CF370(Player *p, float speed)
{
    if (byte_7DE455 != 10) {
        if (!(g_gameFlags & 0x80000) && !(((Chr *)p->prop->data)->fx.flags & 0x1000) && byte_7DE456 != 12) {
            p->unk070 = 8.0f;
            p->unk078 = 7.0f;
        } else {
            p->unk070 = (speed - 8.0f) * 0.5f + 8.0f;
            p->unk078 = (speed * 0.875f - 7.0f) * 0.5f + 7.0f;
        }
    } else {
        p->unk070 = 6.25f;
        p->unk078 = 6.0f;
    }
    sub_25EF20();
}

void sub_CF320(Player *p)
{
    int i;
    for (i = 0; i < 62; i++)
        p->marks[i].flags = 0;
    for (i = 0; i < 6; i++)
        p->side[i].prop = 0;
    p->unk1028 = 0;
}

/* tells a player what another one has done to him (guess), text 5706 */
void sub_CF440(Player *player, Chr *chr)
{
    if (byte_7DE455 != 10 && player->view && chr->index != player->prop->chr->index && !(g_gameFlags & 0x800000))
        sub_12D6B0(player->controller, sub_3D7B0(5706), chr->index, 0.0f, 0);
}

/* one more mark for something near the point he aims at, when it is on the screen. scaled: smaller with a certain weapon menu (guess) */
void sub_CF5A0(AimTarget *target, Vec3 *pos, float width, float height, int aimed)
{
    Vec3 at;
    Vec4 v;
    float edge, scale;
    AimPoint *mark;

    at.x = pos->x;
    at.y = pos->y;
    at.z = pos->z;
    matTransformPoint4((void *)S32(dword_7B0CC0, 0x20C), &at, &v);
    edge = v.w * 2.0f;
    if (v.x >= 0.0f - edge && v.x <= edge && v.y >= 0.0f - edge && v.y <= edge && v.z >= 0.0f - v.w && v.z <= v.w && target->count < 5) {
        mark = &target->item[target->count++];
        scale = dword_7B0CC0->unk268 / v.z;
        if (v.z < 3.0f)
            scale = dword_7B0CC0->unk268 * (1.0f / 3.0f);
        if (aimed && dword_7B0C7C->unk14F8 == 9 && scale > 0.04f)
            scale = 0.04f;
        mark->width = scale * width;
        mark->height = scale * height;
        v.x *= 1.0f / v.w;
        v.y *= 1.0f / v.w;
        v.z *= 1.0f / v.w;
        mark->screen.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
        mark->screen.y = ((float)-dword_7E71C8->halfHeight * v.y) + dword_7E71C8->cy;
        mark->screen.z = v.z;
        mark->pos.x = pos->x;
        mark->pos.y = pos->y;
        mark->pos.z = pos->z;
        if (!aimed) {
            mark->kind = 0;
            return;
        }
        if (target->score > 0.85f)
            mark->kind = 2;
        else
            mark->kind = 1;
        if (target->unk0C)
            mark->kind = 3;
    }
}

/* into the list of the six best, by a number that is highest first */
void sub_CF7B0(Prop *prop, float score)
{
    int i, j;
    for (i = 0; i < 6; i++) {
        if (!dword_7B0C60[i] || !(dword_7B0CA0[i] > score)) {
            for (j = 5; j >= i + 1; j--) {
                dword_7B0C60[j] = dword_7B0C60[j - 1];
                dword_7B0CA0[j] = dword_7B0CA0[j - 1];
            }
            dword_7B0C60[i] = prop;
            dword_7B0CA0[i] = score;
            return;
        }
    }
}

/* the marks on what he aims at come and go */
void sub_CF8D0(void)
{
    float seconds = (1.0f / dword_4E8CEC) * dword_4E794C;
    int i, j, count;

    for (i = 0; i < 6; i++) {
        dword_7B0C60[i] = 0;
        dword_7B0CA0[i] = -1.0f;
        dword_7B0C7C->side[i].score = -1.0f;
    }
    if (dword_7B0C7C->unk1028 > 0) {
        if (!(dword_7B0C7C->unk1024 & 1)) {
            for (i = 0; i < dword_74C37C; i++) {
                Chr *chr = dword_7A3580[i];
                if (chr) {
                    AimMark *mark = &dword_7B0C7C->marks[chr->index];
                    if (chr->index != dword_7B0C7C->num && (mark->flags & 1) && chr->prop->health > 0.0f)
                        sub_CF7B0(chr->prop, mark->score);
                }
            }
        }
        for (i = 0; i < sub_9E2A0(); i++) {
            Prop *prop = sub_9E2B0(i);
            AimMark *mark = &dword_7B0C7C->marks[i + 32];
            if ((mark->flags & 1) && prop->health > 0.0f)
                sub_CF7B0(prop, mark->score);
        }
        dword_7B0C7C->unk1028 = dword_7B0C7C->unk1028 < 6 ? dword_7B0C7C->unk1028 : 6;
        for (i = 0; i < dword_7B0C7C->unk1028; i++) {
            if (dword_7B0C60[i]) {
                int found = 0;
                for (j = 0; j < 6; j++) {
                    if (dword_7B0C60[i] == dword_7B0C7C->side[j].prop) {
                        dword_7B0C7C->side[j].shown += seconds * 2.0f;
                        found = 1;
                        if (dword_7B0C7C->side[j].shown > 1.0f)
                            dword_7B0C7C->side[j].shown = 1.0f;
                        dword_7B0C7C->side[j].score = dword_7B0CA0[i];
                    }
                }
                if (!found) {
                    int slot = -1;
                    float least = 3.4028235e38f;
                    for (j = 0; j < 6; j++) {
                        if (!dword_7B0C7C->side[j].prop) {
                            slot = j;
                            break;
                        }
                        if (least > dword_7B0C7C->side[j].score) {
                            least = dword_7B0C7C->side[j].score;
                            slot = j;
                        }
                    }
                    dword_7B0C7C->side[slot].prop = dword_7B0C60[i];
                    dword_7B0C7C->side[slot].score = dword_7B0CA0[i];
                    dword_7B0C7C->side[slot].shown = 0.7f;
                    dword_7B0C7C->side[slot].unk0C = 0;
                    dword_7B0C7C->side[slot].held = 0.0f;
                }
            }
        }
    }
    count = 0;
    for (i = 0; i < 6; i++) {
        if (dword_7B0C7C->side[i].prop) {
            dword_7B0C7C->side[i].count = 0;
            if (dword_7B0C7C->side[i].score == -1.0f) {
                dword_7B0C7C->side[i].shown -= seconds * 2.0f;
                if (dword_7B0C7C->side[i].shown <= 0.0f)
                    dword_7B0C7C->side[i].prop = 0;
                dword_7B0C7C->side[i].held -= seconds * 2.0f;
                if (dword_7B0C7C->side[i].held <= 0.0f) {
                    dword_7B0C7C->side[i].held = 0.0f;
                    dword_7B0C7C->side[i].unk0C = 0;
                }
            } else if (dword_7B0C7C->side[i].prop == dword_7B0C7C->unkF84) {
                if (!dword_7B0C7C->side[i].unk0C) {
                    dword_7B0C7C->side[i].unk0C = 1;
                    dword_7B0C7C->side[i].held = 0.0f;
                }
                count++;
            }
            if (dword_7B0C7C->side[i].score != -1.0f && dword_7B0C7C->side[i].unk0C && count <= dword_7B0C7C->unk1028) {
                dword_7B0C7C->side[i].held += seconds;
                if (dword_7B0C7C->side[i].held > 1.0f)
                    dword_7B0C7C->side[i].held = 1.0f;
            }
        }
    }
    for (i = 0; i < 6; i++) {
        AimTarget *target = &dword_7B0C7C->side[i];
        Prop *prop = target->prop;
        if (prop) {
            if (prop->kind == 8) {
                Vec3 at;
                at.x = prop->pos.x;
                at.y = prop->chr->neckHeight;
                at.z = prop->pos.z;
                sub_CF5A0(target, &at, 220.0f, 220.0f, 1);
            } else if (PTR(prop, 0x178)) {
                ((void (*)(AimTarget *))PTR(prop, 0x178))(target);
            } else {
                sub_CF5A0(target, &prop->pos, 200.0f, 200.0f, 1);
            }
        }
    }
}

/* the place of a mark of kind 3 on a prop that he aims at */
int sub_CFE40(Player *player, Prop *prop, Vec3 *pos)
{
    int i, j;
    for (i = 0; i < 6; i++) {
        if (prop && player->side[i].prop == prop && player->side[i].unk0C) {
            for (j = 0; j < player->side[i].count; j++) {
                AimPoint *mark = &player->side[i].item[j];
                if (mark->kind == 3) {
                    pos->x = mark->pos.x;
                    pos->y = mark->pos.y;
                    pos->z = mark->pos.z;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* the prop on one side of the player, counted over those in use; the first one when there are not so many */
Prop *sub_CFEC0(Player *player, int side)
{
    for (;;) {
        int left = side, i;
        for (i = 0; i < 6; i++)
            if (player->side[i].prop && player->side[i].unk0C) {
                if (!left)
                    return player->side[i].prop;
                left--;
            }
        if (!side)
            break;
        side = 0;
    }
    return player->unkF78;
}

int sub_1B6AE0(Chr *c);
int sub_CFF20(Player *p)
{
    Chr *c = p->prop->data;
    int state = p->state;
    if ((p->settings->flags & 0x80)
        && (!(g_gameFlags & 0x40) || (dword_7DE470 != 11 && dword_7DE470 != 10 && dword_7DE470 != 16))
        && (p->unkF5C || state == 0x40 || state == 0x8000 || state == 0x80 || sub_1B6AE0(c)))
        return 1;
    return 0;
}

int  sub_CF060(Player *p);

void sub_D0CE0(Player *p, char *file, int line)
{
    if (netIsClient() && p->controller >= 0 && p->unk1504 == 0x7FFFFFFF) {
        if (!p->unk150A)
            p->unk150A = 1;
        if (p->unk1508 <= 0)
            p->unk1508 = 1;
        return;
    }
    if (netIsHost() && p->unk1504 == 0x7FFFFFFF) {
        int tries = 0, clash;
        do {
            int i;
            if (tries >= 100)
                break;
            clash = 0;
            p->unk1504 = sub_CF060(p);
            for (i = 0; i < g_numPlayers; i++) {
                if (i != p->num && sub_3568C0(i) && g_players[i].unk1504 == p->unk1504) {
                    clash = 1;
                    p->unk1504 = 0x7FFFFFFF;
                    break;
                }
            }
            tries++;
        } while (clash);
        if ((unk_777240[p->num].flags & 2) && p->controller == -1)
            sub_35A090(p);
        return;
    }
    netIsHost();
}

void sub_D0E10(void)
{
    sub_1E5300(FIELD(void *, dword_7B0C7C->view, 0x26C), dword_7B0C7C);
}

/* one of the two units that he steers, each with a stick of its own */
static __inline float pastMiddle(float v, float least)
{
    if (v > 0.0f)
        return (1.0f / (1.0f - least)) * (v > least ? v - least : 0.0f);
    return (1.0f / (1.0f - least)) * (v < 0.0f - least ? v + least : 0.0f);
}

static __forceinline void steerUnit(Unit *unit, int across, int along, float leastAcross, float leastAlong)
{
    float stick[2];                                     /* across, along */

    if (unit->state == 9 || unit->state == 1)
        return;
    stick[0] = sub_42970(dword_7B0C7C->num, across);
    stick[1] = sub_42970(dword_7B0C7C->num, along);
    stick[0] = pastMiddle(stick[0], leastAcross);
    stick[1] = pastMiddle(stick[1], leastAlong);
    if (dword_7B0C7C->settings->flags & 1)
        stick[1] = 0.0f - stick[1];
    unit->unk1C -= (dword_7B0CC0->fov / viewGetFov(dword_7B0CC0)) * ((1.0f / dword_4E8CEC) * dword_7B0CBC) * dword_4E794C * stick[1];
    unit->unk24 -= (dword_7B0CC0->fov / viewGetFov(dword_7B0CC0)) * ((1.0f / dword_4E8CEC) * dword_7B0CB8) * dword_4E794C * stick[0];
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

/* state 0x10000: he steers two units at once */
void sub_D0E30(void)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    Unit *first = chr->unkC14->unit, *second = chr->unkC18->unit;
    float leastAcross = 0.0f, leastAlong = 0.1f;

    if (dword_7B0C7C->settings->unk74 == 2)
        leastAlong = 0.0f;
    steerUnit(first, 1, 2, leastAcross, leastAlong);
    steerUnit(second, 3, 4, leastAcross, leastAlong);
}

static __inline float halfTurn(float angle)
{
    while (angle <= -180.0f)
        angle += 360.0f;
    while (angle > 180.0f)
        angle -= 360.0f;
    return angle;
}

/* the eyes of a player who sits in a unit */
static __inline void sitUp(void)
{
    dword_7B0C7C->eyeOffset += dword_4E794C * 0.03f;
    if (dword_7B0C7C->eyeOffset > 0.225f)
        dword_7B0C7C->eyeOffset = 0.225f;
}

/* state 0x20: he gets into a unit, and turns to where it looks */
void sub_D1220(void)
{
    Prop *prop = dword_7B0C7C->prop;
    Prop *seat = prop->chr->unkC14;
    Unit *unit = seat->unit;
    TypeDef *def = propGetTypeDef(seat);
    float turn = halfTurn(dword_7B0C7C->yaw - unit->unk74);
    float step = (dword_7B0CB8 / dword_4E8CEC) * dword_4E794C;
    float up;
    Vec3 pos;

    sub_243700(seat, unit->unk74, &pos);
    if (absFloat(turn) < step)
        dword_7B0C7C->yaw = unit->unk74;
    else
        dword_7B0C7C->yaw += turn < 0.0f ? step : 0.0f - step;
    up = 0.0f - unit->unk78;
    turn = halfTurn(dword_7B0C7C->pitch - up);
    step = (dword_7B0CBC / dword_4E8CEC) * dword_4E794C;
    if (absFloat(turn) < step)
        dword_7B0C7C->pitch = up;
    else
        dword_7B0C7C->pitch += turn < 0.0f ? step : 0.0f - step;
    sitUp();
    if (def->unk38 >= 0 && !modelIsPlaying(prop, def->unk38))
        sub_5F460(prop, def->unk38, 0.0f, 0.0f);
    prop->unk0C4 = dword_7B0C7C->yaw;
    if (unit->flags & 0x4000) {
        pos.y -= 1.0f;
        dword_7B0C7C->unk0A8 = pos.x;
        dword_7B0C7C->unk0AC = pos.y;
        dword_7B0C7C->unk0B0 = pos.z;
        dword_7B0C7C->unk0B4.x = F32(prop->obj, 0xE4) + dword_7B0C7C->unk0A8;
        dword_7B0C7C->unk0B4.y = prop->obj->mtx[prop->obj->bones->head * 16 + 13] + dword_7B0C7C->unk0AC + dword_7B0C7C->eyeOffset;
        dword_7B0C7C->unk0B4.z = F32(prop->obj, 0xEC) + dword_7B0C7C->unk0B0;
    } else if (unit->flags & 0x10000) {
        sub_244440(seat, (Vec3 *)&def->unk3C[1], &dword_7B0C7C->unk0B4);
        dword_7B0C7C->unk0A8 = pos.x;
        dword_7B0C7C->unk0AC = pos.y;
        dword_7B0C7C->unk0B0 = pos.z;
    } else {
        dword_7B0C7C->unk0A8 = pos.x;
        dword_7B0C7C->unk0AC = pos.y;
        dword_7B0C7C->unk0B0 = pos.z;
        dword_7B0C7C->unk0B4.x = dword_7B0C7C->unk0A8;
        dword_7B0C7C->unk0B4.y = dword_7B0C7C->unk0AC + dword_7B0C7C->eyeOffset + dword_7B0C7C->eyeHeight;
        dword_7B0C7C->unk0B4.z = dword_7B0C7C->unk0B0;
    }
}

/* state 0x40: he sits in it */
void sub_D1650(void)
{
    Prop *prop = dword_7B0C7C->prop;
    Prop *seat = prop->chr->unkC14;
    Unit *unit = seat->unit;
    TypeDef *def = propGetTypeDef(seat);
    int flags = seat->flags;
    int hit;
    Vec3 pos;
    MoveHit store;

    sub_243700(seat, dword_7B0C7C->yaw, &pos);
    pos.y -= 1.0f;
    seat->flags &= ~0x60;
    hit = sub_C5A50(dword_7B0C7C->num, &dword_7B0C7C->place, &pos, dword_7B0C7C->wantedEyeHeight + dword_7B0C7C->eyeDist, dword_7B0C7C->unk0A0, 0, (int *)&store, 1, 0);
    seat->flags = flags;
    if (hit & 2) {
        float level, ahead, up;
        dword_7B0C7C->yaw = sub_243920(seat, &pos);
        ahead = (float)cos((dword_7B0C7C->unk140 + dword_7B0C7C->yaw) * 0.017453292f);
        level = (float)cos((dword_7B0C7C->unk144 + dword_7B0C7C->pitch) * 0.017453292f);
        up = (float)sin((dword_7B0C7C->unk144 + dword_7B0C7C->pitch) * 0.017453292f);
        dword_7B0C7C->unk0C0 = (float)sin((dword_7B0C7C->unk140 + dword_7B0C7C->yaw) * 0.017453292f) * level;
        dword_7B0C7C->unk0C4 = up;
        dword_7B0C7C->unk0C8 = level * ahead;
    }
    sitUp();
    prop->unk0C4 = dword_7B0C7C->yaw;
    unit->unk24 = dword_7B0C7C->yaw - seat->heading;
    unit->unk1C = 0.0f - dword_7B0C7C->pitch - *(float *)&def->unk3C[0];
    dword_7B0C7C->unk0A8 = pos.x;
    dword_7B0C7C->unk0AC = pos.y;
    dword_7B0C7C->unk0B0 = pos.z;
    if (unit->flags & 0x4000) {
        if (def->unk38 >= 0 && !modelIsPlaying(seat, def->unk38))
            sub_5F460(prop, def->unk38, 0.0f, 1.0f);
        dword_7B0C7C->unk0B4.x = F32(prop->obj, 0xE4) + dword_7B0C7C->unk0A8;
        dword_7B0C7C->unk0B4.y = prop->obj->mtx[prop->obj->bones->head * 16 + 13] + dword_7B0C7C->unk0AC + dword_7B0C7C->eyeOffset;
        dword_7B0C7C->unk0B4.z = F32(prop->obj, 0xEC) + dword_7B0C7C->unk0B0;
    } else if (unit->flags & 0x10000) {
        sub_244440(seat, (Vec3 *)&def->unk3C[1], &dword_7B0C7C->unk0B4);
        dword_7B0C7C->unk0A8 = pos.x;
        dword_7B0C7C->unk0AC = pos.y;
        dword_7B0C7C->unk0B0 = pos.z;
    } else {
        dword_7B0C7C->unk0B4.x = dword_7B0C7C->unk0A8;
        dword_7B0C7C->unk0B4.y = dword_7B0C7C->unk0AC + dword_7B0C7C->eyeOffset + dword_7B0C7C->eyeHeight;
        dword_7B0C7C->unk0B4.z = dword_7B0C7C->unk0B0;
    }
    if (dword_7B0CC0)
        dword_7B0CC0->unk3B8 = 0.0f;
    statAdd(65, dword_7B0C7C->num, (1.0f / dword_4E8CEC) * dword_4E794C);
}

/* where the character's body is, for the shadow or the feet (guess); its height follows slowly in the story */
void sub_D19F0(void)
{
    Mtx place, m;
    Prop *prop = dword_7B0C7C->prop;
    Chr *chr = prop->chr;

    sub_1534E0(&place, dword_7B0C7C->unk0A8, dword_7B0C7C->unk0AC, dword_7B0C7C->unk0B0, prop->heading * 0.017453292f);
    matMul(&m, prop->obj->mtx + prop->obj->bones->neck * 16, &place);
    chr->neckPos.x = m.m[3][0];
    chr->neckPos.y = m.m[3][1] - 0.2f;
    chr->neckPos.z = m.m[3][2];
    if (byte_7DE455 == 10) {
        if (absFloat(chr->neckPos.y - chr->neckHeight) <= 0.01f)
            chr->neckHeight = chr->neckPos.y;
        else if (chr->neckPos.y > chr->neckHeight)
            chr->neckHeight += 0.01f;
        else
            chr->neckHeight -= 0.01f;
    } else {
        chr->neckHeight = chr->neckPos.y;
    }
}

/* the picture fades at the end of a game: red, green or blue, or black */
void sub_D1B40(void)
{
    float part = dword_7DE300 / sub_65270();
    if (dword_7DE45C & 0x20000) {
        overlayCurrent()->blue += 127;
        overlayCurrent()->colourAlpha = (int)(part * 70.0f);
    } else if (dword_7DE45C & 0x10000) {
        overlayCurrent()->red += 127;
        overlayCurrent()->colourAlpha = (int)(part * 100.0f);
    } else if (((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) && (dword_7DE45C & 0x8000)) {
        overlayCurrent()->green += 127;
        overlayCurrent()->colourAlpha = (int)(part * 70.0f);
    } else if (byte_7DE455 == 10 && (dword_7DE45C & 0x8000)) {
        if (sub_64D10())
            sub_45780(1.0f - part);
        else
            overlayCurrent()->alpha = (int)((part > 1.0f ? 1.0f : part) * 200.0f);
    }
    if (overlayCurrent()->colourAlpha > 255)
        overlayCurrent()->colourAlpha = 255;
}

/* hides the characters that are too far from the current player's view */
void sub_D1CB0(void)
{
    float maxDist = 256.0f;
    int i = g_numPlayers;
    if (byte_7DE455 == 10 && i > 1)
        maxDist = 100.0f;
    if ((dword_7B0C7C->flags & 0x40) || dword_7B0CC0->widestFov > dword_7B0CC0->fov) {
        for (i = 0; i < dword_74C37C; i++)
            dword_7A3580[i]->prop->u0A0.low = 0;
        return;
    }
    if (!dword_4E7944)
        return;
    for (; i < dword_74C37C; i++) {
        Prop *p = dword_7A3580[i]->prop;
        if (!(dword_7A3580[i]->flags28 & 0x20) && !(dword_7A3580[i]->def->flags & 0x400000) && p->obj->unk008) {
            float dx = dword_7B0C7C->view->unk27C.x - (p->obj->mtx[12] + p->pos.x);
            float dy = dword_7B0C7C->view->unk27C.y - (p->obj->mtx[13] + p->pos.y);
            float dz = dword_7B0C7C->view->unk27C.z - (p->obj->mtx[14] + p->pos.z);
            if (dx * dx + dy * dy + dz * dz > maxDist)
                p->u0A0.all |= 1 << dword_7B0CC0->num;
        }
    }
}

void sub_D1E20(Player *p, float x, float y, float z)
{
    float dy;
    dy = y - p->unk0AC;
    p->unk0B4.x = x;
    if (dword_79094C <= 100 && (dy < 1.05f || dy > 2.0f)) {
        if (dy < 1.05f)
            p->unk0B4.y = p->unk0AC + 1.05f;
        if (dy > 2.0f)
            p->unk0B4.y = p->unk0AC + 2.0f;
    } else
        p->unk0B4.y = y;
    p->unk0B4.z = z;
}


/* the matrices of the guns of the player, and of what he carries (guess) */
void sub_D1F80(void)
{
    if (!netIsActive()) {
        Chr *chr = dword_7B0C7C->prop->chr;
        if (chr->gun[1].prop)
            sub_A2B50(chr->gun[1].prop);
        if (chr->gun[0].prop)
            sub_A2B50(chr->gun[0].prop);
        if (chr->unk080)
            sub_A2B50(chr->unk080);
    }
}

/* statistics of a tick: how long he plays, and at what time of the day; how he moves */
void sub_D1FD0(float forward, float side)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    float ahead = 0.0f, back = 0.0f;
    float seconds = tickSeconds();

    if (dword_7B0C7C->state != 0x10 && dword_7B0C7C->state != 0x40000) {
        statAdd(69, dword_7B0C7C->num, seconds);
        if (chr->fx.flags & 4)
            statAdd(73, dword_7B0C7C->num, seconds);
        if (chr->unkC04 && dword_7B0C7C->state != 4)
            statAdd(78, dword_7B0C7C->num, seconds);
    }
    if (dword_4E7944) {
        int hour, minute, second;
        clockGet(&hour, &minute, &second);
        if (hour >= 0 && hour < 6)
            statAdd(75, dword_7B0C7C->num, tickSeconds());
        statAdd(41, dword_7B0C7C->num, seconds);
        dword_7DE328 += dword_4E7944;
    }
    if (forward > 0.0f)
        ahead = forward;
    else
        back = 0.0f - forward;
    statAdd(49, chr->index, ahead);
    statAdd(50, chr->index, back);
    if (side < 0.0f)
        statAdd(52, chr->index, 0.0f - side);
    else
        statAdd(52, chr->index, side);
}

void sub_D2190(void)
{
    Vec3 d;

    if (dword_4D1940) {
        d.x = dword_7B0C7C->unk0B4.x - dword_7B0C7C->unk158.x;
        d.y = dword_7B0C7C->unk0B4.y - dword_7B0C7C->unk158.y;
        d.z = dword_7B0C7C->unk0B4.z - dword_7B0C7C->unk158.z;
        dword_7B0C7C->unkF54 = sub_888A0(&dword_7B0C7C->unk158, dword_7B0C7C->unkF54 ? dword_7B0C7C->unkF54 : 1, &d, 0);
        if (!dword_7B0C7C->unkF54)
            dword_7B0C7C->unkF54 = dword_7B0C7C->unkF58;
        dword_7B0C7C->unkF58 = dword_7B0C7C->unkF54;
    } else {
        d.x = dword_7B0C7C->unk0B4.x - dword_7B0C7C->unk158.x;
        d.y = dword_7B0C7C->unk0B4.y - dword_7B0C7C->unk158.y;
        d.z = dword_7B0C7C->unk0B4.z - dword_7B0C7C->unk158.z;
        dword_7B0C7C->unkF54 = sub_89BF0(dword_7B0C7C->unkF54, &dword_7B0C7C->unk158, &d);
    }
    dword_7B0C7C->prop->roomNum = dword_7B0C7C->unkF54;
}


void sub_D2280(void)
{
    int i;
    if (dword_7B0C7C->unkFBC > 0.1f && dword_4E7944 && (dword_7B0C7C->settings->flags & 0x30) == 0x30)
        sub_42B60(dword_7B0C7C->num, (int)(sub_42BF0(dword_7B0C7C->num) + dword_7B0C7C->unkFBC * 128.0f));
    for (i = 0; i < dword_4E7944; i++)
        dword_7B0C7C->unkFBC *= dword_7B0C7C->unkFC0;
}


void sub_D2330(void)
{
    int state = dword_7B0C7C->state;
    if ((netIsActive() && sub_8E5F0(dword_7B0C7C->prop->obj->model) < 0.8f)
        || state == 0x10 || state == 0x40000 || sub_56E90() || state == 0x20 || state == 0x40 || state == 0x100
        || state == 0x400 || state == 0x80 || state == 0x100000 || state == 0x10000 || state == 0x20000
        || state == 0x2000 || state == 0x8000 || state == 0x4000 || state == 0x80000)
        dword_7B0C7C->flags &= ~0x10;
    else if (dword_7B0C7C->settings->flags & 4) {
        if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[5])
            dword_7B0C7C->flags ^= 0x10;
    } else {
        if (sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[5])
            dword_7B0C7C->flags |= 0x10;
        else
            dword_7B0C7C->flags &= ~0x10;
    }
}

#define TO_FLOAT(x) ((float)(x))

static __forceinline Prop *findProp(unsigned int *handle)
{
    if (!*handle)
        return 0;
    else {
        Prop *slot = &g_props[*handle >> 22];

        if (slot->id != *handle) {
            *handle = 0;
            return 0;
        }
        return slot;
    }
}

static __forceinline float halfWrap(float x)
{
    return x - TO_FLOAT(floor((x - -180.0f) * (1.0f / 360.0f))) * 360.0f;
}

static __forceinline float clampTwice(float x, float lo, float hi)
{
    return lo > (x > hi ? hi : x) ? lo : (x > hi ? hi : x);
}

/* state 0x400: he sits in a vehicle, at the wheel, at its gun or as a passenger.
   stick as an array of two is a guess: with two floats 15 of 475 instructions differ, all in the places on the stack */
void sub_D2470(void)
{
    Player *p = dword_7B0C7C;
    Chr *chr = p->prop->chr;
    Prop *vehicle = findProp(&chr->unkC08);
    VehicleInput input;
    float yaw, pitch, roll, x, y;
    int seat, leaving;

    memset(&input, 0, sizeof(input));
    sub_1528A0(vehicle ? (float *)bodyGet(vehicle->body) : p->prop->matrix, &pitch, &yaw, &roll);
    yaw *= 57.295776f;
    seat = sub_17A0A0(chr);
    x = sub_42970(p->num, 3);
    y = sub_42970(p->num, 4);
    if (padGetButtons(p->num) & 0x40)
        input.flags |= 0x40;
    leaving = sub_17A000(chr);
    if (leaving) {
        float step = (1.0f / dword_4E8CEC) * dword_4E794C * 5.0f;
        float angle = halfWrap(yaw - x * 57.295776f);
        p->yaw = mathWrapLerp(p->yaw, angle, step, -180.0f, 180.0f);
        p->pitch = 0.0f;
    } else if (seat == 1 || seat == 2) {
        float angle;
        float step = (1.0f / dword_4E8CEC) * dword_4E794C * 5.0f;

        statAdd(83, p->num, (1.0f / dword_4E8CEC) * dword_4E794C);
        angle = halfWrap(yaw - x * 57.295776f);
        p->yaw = mathWrapLerp(p->yaw, angle, step, -180.0f, 180.0f);
        p->pitch = 0.0f;
        if (padGetButtons(p->num) & 0x20)
            input.flags |= 0x200;
    } else if (seat == 3 || seat == 4) {
        float stick[2], length;                 /* to the side and ahead; then the same rounded */
        int index;

        statAdd(85, p->num, (1.0f / dword_4E8CEC) * dword_4E794C);
        if (sub_42760(p->num) & 0xC00)
            input.flags |= 0x80;
        stick[0] = p->controls.button[21] ? sub_42970(p->num, p->controls.button[21]) : 0.0f;
        stick[1] = p->controls.button[20] ? sub_42970(p->num, p->controls.button[20]) : 0.0f;
        length = (float)sqrt(stick[1] * stick[1] + stick[0] * stick[0]);
        length = clampTwice(length, 0.0f, 1.0f);
        index = (int)((float)atan2(stick[1], stick[0]) * 325.94931f + 0.5f);
        stick[0] = dword_7A38A0[(index + 512) & 0x7FF] * length * length;
        stick[1] = dword_7A38A0[index & 0x7FF] * length * length;
        if (!(p->settings->flags & 1))
            stick[1] = 0.0f - stick[1];
        p->unkF80 += (1.0f - p->unkF80) * 0.3f;
        input.steer = (dword_7B0CC0->fov / viewGetFov(dword_7B0CC0)) * ((1.0f / dword_4E8CEC) * (p->unkF80 * 110.0f)) * dword_4E794C * stick[0];
        input.drive = (dword_7B0CC0->fov / viewGetFov(dword_7B0CC0)) * ((1.0f / dword_4E8CEC) * (p->unkF80 * 50.0f)) * dword_4E794C * stick[1];
        p->yaw = mathWrap(yaw, -180.0f, 180.0f);
        p->pitch = 0.0f;
    } else if (!seat) {
        statAdd(84, p->num, (1.0f / dword_4E8CEC) * dword_4E794C);
        input.steer = sub_42970(p->num, 1);
        input.drive = sub_42970(p->num, 2);
        input.unk08 = sub_42970(p->num, 3);
        input.unk0C = sub_42970(p->num, 4);
        if (sub_42760(p->num) & 0x80)
            input.flags |= 1;
        if (sub_42760(p->num) & 0x10)
            input.flags |= 2;
        if (padGetButtons(p->num) & 0x2000)
            input.flags |= 0x100;
        if (sub_177950(vehicle) & 1) {
            if (sub_42760(p->num) & 0xC00)
                input.flags |= 0x80;
        } else {
            input.forwards = sub_42970(p->num, 6);
            input.backwards = sub_42970(p->num, 5);
        }
        if (!(dword_7B0C7C->settings->flags & 1))
            y = 0.0f - y;
        if (vehicle && (sub_177950(vehicle) & 1)) {
            p->yaw = mathWrap((x * -1.1f) + p->yaw, -180.0f, 180.0f);
            p->pitch = mathClamp(y * 0.8f + p->pitch, -28.0f, -4.0f);
        } else {
            p->yaw = mathWrap(yaw - (x * 57.295776f), -180.0f, 180.0f);
            p->pitch = mathWrap(0.0f - (y * 57.295776f), 0.0f, 360.0f);
        }
    }
    input.driver = p->prop->id;
    if (vehicle) {
        chr->unkC00 = vehicle->unk21C;
        sub_17DA00(vehicle, &input);
        vehicle = propFromId(&chr->unkC08);
        if (vehicle && (seat == 3 || seat == 4) && !leaving)
            sub_17AA20(vehicle, p->prop);
    }
}

/* directions ahead and to the side, and how far he goes in this tick */
static void sub_D2B80(float *ahead, float *aside, float *forward, float *stick, float *side)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    ahead[0] = (float)sin(dword_7B0C7C->yaw * 0.017453292f);
    ahead[1] = (float)cos(dword_7B0C7C->yaw * 0.017453292f);
    aside[0] = -ahead[1];
    aside[1] = ahead[0];
    dword_7B0C7C->unk120 += ahead[0] * stick[0] * 0.01f;
    dword_7B0C7C->unk124 += stick[0] * ahead[1] * 0.01f;
    dword_7B0C7C->unk120 *= 0.97f;
    dword_7B0C7C->unk124 *= 0.97f;
    *forward = F32(dword_7B0C7C, 0x70 + dword_7B0C7C->unk11C * 4) / dword_4E8CEC * stick[0] * dword_4E794C;
    *side = F32(dword_7B0C7C, 0x78 + dword_7B0C7C->unk11C * 4) / dword_4E8CEC * stick[1] * dword_4E794C;
    sub_D1FD0(*forward, *side);
    if (dword_7B0C7C->state != 4)
        chr->unkB70 = chr->floorHeight;
}

void sub_D2D50(Prop *p)
{
    int i;
    if (!g_players)
        return;
    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].unkF78 == p)
            g_players[i].unkF78 = 0;
        if (g_players[i].unkF7C == p)
            g_players[i].unkF7C = 0;
        if (g_players[i].unkF84 == p)
            g_players[i].unkF84 = 0;
        if (g_players[i].target == p)
            g_players[i].target = 0;
    }
}

#define ALIGN16(n) (((n) + 15) & ~15)

/* everything that follows from a new place of the player: his prop, his eyes, his path node and his room */
void sub_D2DE0(Player *player)
{
    player->prop->pos.x = player->unk0A8;
    player->prop->pos.y = player->unk0AC;
    player->prop->pos.z = player->unk0B0;
    player->prop->heading = player->yaw;
    F32(player, 0x100C) = player->yaw;
    player->prop->prevPos.x = player->prop->pos.x;
    player->prop->prevPos.y = player->prop->pos.y;
    player->prop->prevPos.z = player->prop->pos.z;
    player->unk1010.x = player->prop->pos.x;
    player->unk1010.y = player->prop->pos.y;
    player->unk1010.z = player->prop->pos.z;
    setEyes(player, player->unk0A8, player->eyeHeight + player->unk0AC, player->unk0B0);
    player->unk14C.x = player->unk0A8;
    player->unk14C.y = player->unk0AC;
    player->unk14C.z = player->unk0B0;
    player->unk158.x = player->unk0B4.x;
    player->unk158.y = player->unk0B4.y;
    player->unk158.z = player->unk0B4.z;
    player->prop->chr->node = sub_9BCF0(&player->place, 0.0f);
    player->unk0F4.x = 0.0f;
    player->unk0F4.y = 0.0f;
    player->unk0F4.z = 0.0f;
    if (dword_79094C == 101 || dword_79094C == 103 || dword_79094C == 107 || dword_79094C == 104 || dword_79094C == 105 || dword_79094C == 106) {
        player->unkF58 = 0;
        player->unkF54 = 0;
    } else {
        player->prop->roomNum = player->unkF54 = player->unkF58 = sub_C3C50(&player->unk0B4, 0.1f, 0.1f);
    }
}

/* a menu, or a game without characters */
#define NO_CHARACTERS() ((g_gameFlags & 0x20000000) || dword_79094C == 101 || dword_79094C == 102 || dword_79094C == 103 || dword_79094C == 104 \
    || dword_79094C == 105 || dword_79094C == 106 || dword_79094C == 107)

/* everything about the players at the start of a level; makes their characters */
void sub_D2FD0(void)
{
    int i;

    dword_7B0C7C = 0;
    dword_6F11BC = 0;
    sub_25B770(0, 0, 0, 0, 0);
    memset(g_players, 0, g_numPlayers * sizeof(Player));
    memset((void *)dword_7B0C78, 0, g_numPlayers * (62 * sizeof(AimMark)));
    for (i = 0; i < g_numPlayers; i++) {
        g_players[i].marks = (AimMark *)(dword_7B0C78 + i * (62 * sizeof(AimMark)));
        g_players[i].controller = -1;
        g_players[i].view = 0;
    }
    for (i = 0; i < sub_1CDAE0(); i++)
        g_players[sub_356800(i)].controller = i;
    for (i = 0; i < sub_1CDAE0(); i++) {
        PlayerView *view = sub_CCA10(1);

        g_players[sub_356800(i)].view = view;
    }
    for (i = 0; i < g_numPlayers; i++) {
        if (!g_players[i].view)
            g_players[i].view = 0;                      /* does nothing */
    }
    for (i = 0; i < g_numPlayers; i++) {
        Player *p = &g_players[i];
        int k;

        dword_7B0C7C = 0;
        p->num = i;
        if (p->controller >= 0 && p->view) {
            sub_25A570(p->controller, &p->view->camera);
            sub_CC720(p->view, 1);
        }
        p->unk1504 = 0x7FFFFFFF;
        if (!NO_CHARACTERS()) {
            int type, skin, layout;
            Chr *chr;
            ChrType *def;

            if (g_gameFlags & 0x800000) {               /* a recording */
                p->settings = &sub_69E60()->settings;
                p->settings->flags &= ~0x50;
                type = sub_69E60()->setup.chr[i];
                skin = sub_69E60()->setup.unk44[i];
            } else {
                type = byte_7DE414[i];
                skin = byte_7DE444[i];
                p->settings = sub_69620(i);
            }
            layout = p->settings ? p->settings->layout : 2;
            if (layout)
                sub_2588B0(layout, &p->controls);
            else
                p->controls = p->settings->custom;
            def = &dword_53A3C8[type];
            p->prop = sub_DAC30(type, type, i, 0.0f, 0.0f, 0.0f, 180.0f, -1, 1, skin);
            def->unk1C = sub_8E5F0(p->prop->obj->model) * 1.8f;
            if (def->unk1C > 2.2f)
                def->unk1C = 2.2f;
            def->unk20 = sub_8E5F0(p->prop->obj->model);
            if (sub_8E5F0(p->prop->obj->model) > 1.0f) {
                def->unk24 = sub_8E5F0(p->prop->obj->model) * 0.5f;
                def->unk28 = sub_8E5F0(p->prop->obj->model);
            } else {
                def->unk24 = 0.5f;
                def->unk28 = 1.0f;
            }
            p->prop->roomNum = 1;
            p->prop->room |= ((1 << g_numViews) - 1) & 0xFFFF;
            p->prop->player = p;
            p->height = def->unk1C;
            p->crouchHeight = def->unk20;
            p->eyeDist = sub_8E5F0(p->prop->obj->model) * 0.2f;
            p->eyeHeight = p->height - p->eyeDist;
            p->wantedEyeHeight = p->height - p->eyeDist;
            p->eyeOffset = 0.0f;
            p->unk0A0 = def->unk24;
            p->unk0A4 = def->unk28;
            p->unk150C = 0x2000;
            p->unk150E = -8;
            p->unk150E += dword_4E7944;
            p->unk1510 = 1;
            p->unk1512 = 1;
            p->unkFBC = 0.0f;
            p->unkFC0 = 0.0f;
            p->unk156C = 0.0f;
            chr = p->prop->chr;
            sub_D7BC0(chr);
            p->unkFB0 = 0.0f;
            p->unkFB4 = 0.0f;
            p->prop->unk268 = messageAlloc();
            if (byte_7DE455 == 10 || (g_gameFlags & 0x40) || (g_gameFlags & 0x8000000))
                p->prop->maxHealth = sub_B99D0();
            else if (g_gameFlags & 0x80000)
                p->prop->maxHealth = sub_B99D0() - (9.0f - sub_350CF0(type)) * 0.25f;
            else
                p->prop->maxHealth = sub_B99D0() - (2.41f - p->height) * 0.5f;
            p->prop->health = p->prop->maxHealth;
            p->prop->armour = p->prop->maxHealth;
            chr->maxArmour = difficultyValueA();
            sub_1B7AA0(&p->gun[0], &chr->gun[0], 0);
            sub_1B7AA0(&p->gun[1], &chr->gun[1], 1);
            sub_1B7AA0(&p->gun[2], &p->unkD0C, 2);
            sub_1B7A30(&p->unkD0C);
            sub_1B9D30(p);
            p->unkE84 = 0;
            if (p->controller >= 0 && p->view) {        /* the arms he sees */
                Vec3 zero;

                zero.x = 0.0f;
                zero.y = 0.0f;
                zero.z = 0.0f;
                p->unkE84 = propCreate(dword_53A3C8[type].model3, &zero, &zero, 0, 0);
                sub_966E0(p->unkE84->obj, 158, 1.0f);
                sub_8EA20(&p->slot[0], &p->slot[1], 158, 1.0f);
                sub_A5CE0(p->unkE84, 2, sub_5FCF0);
                p->unkE84->nodes = (PropNodes *)i;
            }
            chr->name = (int)netPlayerLabel(i);
            chr->unkC10 = 0;
            sub_25A420(p);
            sub_13A270(p);
            p->flags = 0;
            p->unkF64 = 0.0f;
            p->unkF68 = 0.0f;
            p->unkF6C = 0.0f;
            p->unkF70 = 0.0f;
            F32(p, 0xFDC) = 0.0f;
            F32(p, 0xFE0) = 0.0f;
            chr = p->prop->chr;
            if (!chr->def)
                chr->def = &unk_733110;
            memset(chr->def, 0, sizeof(ChrDef));
            chr->def->node = -1;
            chr->def->anim94 = -1;
            chr->def->team = -1;
            chr->def->sound = byte_7DE455 == 10 ? -1 : 3420;
        } else {
            p->prop = 0;
            sub_1B7AA0(&p->gun[0], 0, 0);
            sub_1B7AA0(&p->gun[1], 0, 1);
            sub_1B7AA0(&p->gun[2], 0, 2);
            sub_1B7A30(&p->unkD0C);
            sub_1B9D30(p);
            p->height = 0.0f;
            p->crouchHeight = 0.0f;
            p->unk088 = 0.0f;
            p->eyeDist = 0.0f;
            p->eyeHeight = 0.0f;
            p->wantedEyeHeight = 0.0f;
            p->eyeOffset = 0.0f;
            p->unk0A0 = 0.0f;
            p->unk0A4 = 0.0f;
            p->unk0A8 = 0.0f;
            p->unk0AC = 0.0f;
            p->unk0B0 = 0.0f;
            p->unk0B4.x = 0.0f;
            if (dword_79094C <= 100)
                p->unk0B4.y = 1.05f;
            else
                p->unk0B4.y = 0.0f;
            p->unk0B4.z = 0.0f;
            p->unk14C.x = 0.0f;
            p->unk14C.y = 0.0f;
            p->unk14C.z = 0.0f;
            p->unk158.x = 0.0f;
            p->unk158.y = p->unk0B4.y;
            p->unk158.z = 0.0f;
            p->settings = 0;
        }
        p->unk11C = 0;
        p->unk120 = 0.0f;
        p->unk124 = 0.0f;
        p->unkFB8 = 0.0f;
        p->unk174 = 0.0f;
        p->unk178.x = 0.0f;
        p->unk178.y = 0.0f;
        p->unk178.z = 0.0f;
        p->yaw = 0.0f;
        p->pitch = 0.0f;
        S32(p, 0x108) = 0;
        p->state = 2;
        p->prevState = 1;
        p->stateTime = 0;
        p->unk128 = 0.0f;
        p->unk12C = 0.0f;
        p->unk130 = 0.0f;
        if (p->prop) {
            Chr *chr = p->prop->chr;

            chr->unkB1C = 0.0f;
            chr->node = -1;
        }
        p->unk134 = 1.0f;
        p->unk1540 = 1.0f;
        p->unk155C[0] = -1;
        p->unk155C[1] = -1;
        p->unk155C[2] = -1;
        p->unk140 = 0.0f;
        p->unk144 = 0.0f;
        p->unk1548 = 255;
        p->unk1544 = 1.3f;
        memset(&p->pullDistance, 0, 16);                /* with pulled, pulledPart and pullFlare */
        p->unkF98 = 1.0f;
        p->unkF80 = 1.0f;
        p->unk0D8 = 1.0f;
        p->unkF60 = -1;
        p->unk138 = 0.0f;
        p->unk13C = 0.0f;
        p->unkFC4 = 0.0f;
        p->unkFC8 = 0.0f;
        p->unkF84 = 0;
        p->unkF88.x = 0.0f;
        p->unkF88.y = 0.0f;
        p->unkF88.z = 0.0f;
        p->unkF94 = 0.0f;
        p->unkF9C = 0.0f;
        p->unkF78 = 0;
        p->unkF7C = 0;
        p->unkFAC = 1000.0f;
        p->unkFE8 = 0.0f;
        p->unkFEC = 0.0f;
        p->unkFF0 = 0.0f;
        p->eyeOffsetSteps = 0.0f;
        p->unk1568 = -2;
        p->unk157C = 0;
        p->unk1578 = 0;
        p->target = 0;
        for (k = 0; k < 62; k++)
            p->marks[k].flags = 0;
        for (k = 0; k < 6; k++)
            p->side[k].prop = 0;
        p->unk1028 = 0;
        if (byte_7DE455 == 10) {
            p->unk070 = 6.25f;
            p->unk074 = 16.0f;
            p->unk078 = 6.0f;
            p->unk07C = 16.0f;
            dword_7B0CB8 = 160.0f;
            dword_7B0CBC = 68.0f;
            dword_7B0C80 = 60.0f;
        } else {
            if (p->prop)
                sub_CF370(p, sub_350CF0(p->prop->chr->type48));
            dword_7B0CB8 = turnSide;
            dword_7B0CBC = turnUp;
            dword_7B0C80 = mostUp;
        }
    }
    dword_7B0C7C = g_players;
    dword_7B0CC0 = g_players->view;
    sub_2586A0();
}

void sub_D3B00(void)
{
    g_players = memAlloc(ALIGN16(g_numPlayers * sizeof(Player)), 1);
    dword_75F5D0 = memAlloc(ALIGN16(g_numPlayers * 568), 1);
    memset((void *)dword_75F5D0, 0, ALIGN16(g_numPlayers * 568));
    dword_7B0C78 = (int)memAlloc(ALIGN16(g_numPlayers * 992), 1);
    sub_25EEC0();
    sub_D2FD0();
}


/* the prop with this id, or 0 (and forget the id) if it is gone */

void sub_D3B90(Player *p)
{
    if (p->view) {
        Chr *c = p->prop->data;
        sub_12D810(p->controller, -1);
        if (byte_7DE455 == 10) {
            sub_12D350(p->controller, 4, sub_3D7B0(3736), 0);
        } else {
            Prop *q = propFromId(&c->unk090);
            if (q && q->kind == 8) {
                Chr *d = q->data;
                if (d->index != c->index && !(g_gameFlags & 0x800000)) {
                    sub_12D6B0(p->controller, sub_3D7B0(6391), d->index, 0, 0);
                }
            }
        }
    }
}

/* the player dies: leaves everything he uses. drop: what he carries falls down */
void sub_D3C50(Player *player, int drop)
{
    Chr *chr = player->prop->chr;
    Vec3 to;

    sub_15C120(player->prop);
    sub_8E970(player->prop->obj);
    chr->flags24 = 8;
    if (drop)
        sub_DAAE0(chr);
    sub_1B7B80(player);
    sub_D74D0(chr);
    enterState(player, 0x10);
    sub_D3B90(player);
    if (player->view && player->view->cameraDef != &dword_4DCB10[1] && player->view->cameraDef != &dword_4DCB10[7])
        sub_CBCF0(player->view, 1, player->prop);
    player->unk0A0 = 1.5f;
    to.x = dword_7B0C7C->unk0A8 + 0.01f;
    to.y = dword_7B0C7C->unk0AC;
    to.z = dword_7B0C7C->unk0B0 + 0.01f;
    sub_C5B50(dword_7B0C7C->num, &dword_7B0C7C->place, &to, dword_7B0C7C->wantedEyeHeight + dword_7B0C7C->eyeDist, dword_7B0C7C->unk0A0, 0, 1, -3);
    dword_7B0C7C->unk0A8 = to.x;
    dword_7B0C7C->unk0AC = to.y;
    dword_7B0C7C->unk0B0 = to.z;
    player->prop->flags &= ~0x60;
}

/* in the story both players die together */
static __forceinline void otherDies(Chr *chr)
{
    if (byte_7DE455 == 10 && g_numPlayers > 1) {
        if (chr->index == 0)
            sub_D3C50(&g_players[1], 0);
        else
            sub_D3C50(&g_players[0], 0);
    }
}

/* dies while he looks through the camera of something (guess) */
static void sub_D3DE0(Player *player)
{
    Chr *chr = player->prop->chr;
    Vec3 dir, at;
    float square;

    sub_D3C50(player, 1);
    otherDies(chr);
    chr->unkB1C = 0.0f;
    dir.x = player->unkFA0;
    dir.y = player->unkFA4;
    dir.z = player->unkFA8;
    at.x = player->unk0B4.x;
    at.y = player->unk0B4.y;
    at.z = player->unk0B4.z;
    player->unkFA0 += 0.02f;
    square = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
    if (square > 0.0000001f) {
        square = divSqrt(1.0f, square);
        dir.x *= square;
        dir.y *= square;
        dir.z *= square;
    }
    at.x -= dir.x * 0.2f;
    at.y -= dir.y * 0.2f;
    at.z -= dir.z * 0.2f;
    sub_C9440(&at);
    sub_5F460(player->prop, 255, 0.0f, 1.0f);
    if (player->view)
        sub_CBCF0(player->view, 7, player->prop);
}

static void sub_D3F80(Player *player, Damage *hit)
{
    Chr *chr = player->prop->chr;
    sub_D3C50(player, 1);
    otherDies(chr);
    sub_D7D10(player->prop, hit);
}

/* dies by himself, seen from above or below */
void sub_D3FE0(Player *player, Damage *hit, int above)
{
    Prop *prop = player->prop;
    Chr *chr = prop->chr;
    if (player->state != 0x40000 && !(player->state == 0x10 && dword_7B0CC0->room == 213)) {
        Vec3 at;
        at.z = !above ? -6.0f : 6.0f;
        at.y = 5.0f;
        at.x = prop->pos.x;
        sub_C9440(&at);
        sub_D3C50(player, 1);
        otherDies(chr);
        player->state = 0x40000;
        prop->roomNum = 213;
        dword_7B0C7C->unkF54 = 213;
        dword_7B0CC0->room = 213;
        if (player->view)
            sub_CBCF0(player->view, 7, player->prop);
        sub_D7D10(player->prop, hit);
    }
}

/* state 4: he falls */
void sub_D4100(Vec3 *move)
{
    Prop *prop = dword_7B0C7C->prop;
    Chr *chr = prop->chr;
    MoveHit store;
    int hit;
    float depth;

    dword_7B0C7C->flags &= ~0x10;
    chr->unkB1C -= dword_4E794C * 0.01f;
    if (chr->unkB1C < -0.6f)
        chr->unkB1C = -0.6f;
    move->x = dword_7B0C7C->unkFA0 * dword_4E794C + dword_7B0C7C->unk0A8;
    move->y = chr->unkB1C * dword_4E794C + dword_7B0C7C->unk0AC;
    move->z = dword_7B0C7C->unkFA8 * dword_4E794C + dword_7B0C7C->unk0B0;
    dword_7B0C7C->eyeOffset *= 0.8f;
    hit = sub_C5B50(dword_7B0C7C->num, &dword_7B0C7C->place, move, dword_7B0C7C->wantedEyeHeight + dword_7B0C7C->eyeDist, dword_7B0C7C->unk0A0, (int)&store, 1, 0);
    if (!prop->unk21C && !(hit & 1) && chr->unkB70 - move->y > 4.0f && !(g_gameFlags & 0x20000200)) {
        if (byte_7DE455 != 10 || dword_79094C == 11) {
            playerSetState(dword_7B0C7C, 2);
            sub_BA7D0(chr->type48, chr->unkC0D, 1.0f / (chr->size / chr->fullSize), sub_A5A60(chr->prop));
            dword_7B0C7C->flags |= 0x800;
            dword_7B0C7C->flags |= 0x10000;
            sub_BD090(prop);
        } else {
            sub_25C440(dword_7B0C7C->num, chr->node, 0, 0, 1);
        }
        return;
    }
    dword_7B0C7C->unk0A8 = move->x;
    dword_7B0C7C->unk0AC = move->y;
    dword_7B0C7C->unk0B0 = move->z;
    setEyes(dword_7B0C7C, dword_7B0C7C->unk0A8, dword_7B0C7C->eyeOffset + dword_7B0C7C->eyeHeight + dword_7B0C7C->unk0AC, dword_7B0C7C->unk0B0);
    chr->flags24 |= 1;
    statAdd(54, chr->index, (1.0f / dword_4E8CEC) * dword_4E794C);
    if (!(hit & 1))
        return;
    depth = chr->unkB70 == 3.4028235e38f ? 0.0f : chr->unkB70 - chr->floorHeight;
    if (chr->unkB70 != 3.4028235e38f) {
        if (depth > 2.0f && depth < 10.0f) {
            dword_7B0C7C->unkFBC = (depth - 2.0f) * 0.083333336f;
            dword_7B0C7C->unkFC0 = 0.85f;
        } else if (depth >= 10.0f) {
            dword_7B0C7C->unkFBC = 1.0f;
            dword_7B0C7C->unkFC0 = 0.85f;
        }
    }
    if (!dword_6D612C && depth > 15.0f)
        prop->health -= (depth - 15.0f) * 10.0f;
    if (prop->health <= 0.0f) {
        if (prop->unk21C && (((unsigned char *)&chr->unkC00->unk08)[1] & 0x10)) {
            playerSetState(dword_7B0C7C, 2);
            dword_7B0C7C->flags |= 0x800;
            dword_7B0C7C->flags |= 0x10000;
            sub_BD090(dword_7B0C7C->prop);
        } else if (byte_7DE455 != 10) {
            playerSetState(dword_7B0C7C, 2);
            sub_BD090(dword_7B0C7C->prop);
        } else {
            Damage damage;
            sub_B91F0(&damage);
            chr->unk090 = 0;
            sub_D3F80(dword_7B0C7C, &damage);
            sub_644D0(chr, chr->index, 1);
        }
        return;
    }
    changeState(dword_7B0C7C, 2);
}

/* state 8: he sinks to the ground */
void sub_D4610(Vec3 *move, float side, float *aside, float *forward, float ahead)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    MoveHit store;

    move->x = aside[0] * side + forward[0] * ahead + dword_7B0C7C->unk0A8;
    move->y = dword_7B0C7C->unk0AC - dword_4E794C * 0.08f;
    move->z = aside[1] * side + forward[1] * ahead + dword_7B0C7C->unk0B0;
    dword_7B0C7C->eyeOffset *= 0.8f;
    if ((sub_C5B50(dword_7B0C7C->num, &dword_7B0C7C->place, move, dword_7B0C7C->wantedEyeHeight + dword_7B0C7C->eyeDist, dword_7B0C7C->unk0A0, (int)&store, 1, 0) & 1))
        changeState(dword_7B0C7C, 2);
    dword_7B0C7C->unk0A8 = move->x;
    dword_7B0C7C->unk0AC = move->y;
    dword_7B0C7C->unk0B0 = move->z;
    setEyes(dword_7B0C7C, dword_7B0C7C->unk0A8, dword_7B0C7C->eyeOffset + dword_7B0C7C->eyeHeight + dword_7B0C7C->unk0AC, dword_7B0C7C->unk0B0);
    chr->flags24 = chr->flags24 & ~8 | 1;
}

/* state 0x800: he swims (guess): the deeper, the more he is lifted */
void sub_D4820(Vec3 *move, float side, float *aside, float *forward, float ahead)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    MoveHit store;
    int i;

    chr->unkB1C += chr->unkB20 * dword_4E794C * 0.02f - dword_4E794C * 0.01f;
    if (chr->unkB1C > 0.6f)
        chr->unkB1C = 0.6f;
    else if (chr->unkB1C < -0.6f)
        chr->unkB1C = -0.6f;
    if (absFloat(chr->unkB1C) > 0.030000001f)
        for (i = 0; i < dword_4E794C; i++)
            chr->unkB1C *= 0.99f;
    move->x = aside[0] * side + forward[0] * ahead + dword_7B0C7C->unk0A8;
    move->y = chr->unkB1C * dword_4E794C + dword_7B0C7C->unk0AC;
    move->z = aside[1] * side + forward[1] * ahead + dword_7B0C7C->unk0B0;
    dword_7B0C7C->eyeOffset *= 0.8f;
    dword_7B0C7C->unkFA0 = aside[0] * side + forward[0] * ahead;
    dword_7B0C7C->unkFA8 = aside[1] * side + forward[1] * ahead;
    sub_C5B50(dword_7B0C7C->num, &dword_7B0C7C->place, move, dword_7B0C7C->wantedEyeHeight + dword_7B0C7C->eyeDist, dword_7B0C7C->unk0A0, (int)&store, 1, 0);
    dword_7B0C7C->unk0A8 = move->x;
    dword_7B0C7C->unk0AC = move->y;
    dword_7B0C7C->unk0B0 = move->z;
    setEyes(dword_7B0C7C, dword_7B0C7C->unk0A8, dword_7B0C7C->eyeOffset + dword_7B0C7C->eyeHeight + dword_7B0C7C->unk0AC, dword_7B0C7C->unk0B0);
}

/* state 0x100: he looks at something, until a button is pressed */
void sub_D4CF0(void)
{
    if (dword_7B0CC0)
        F32(dword_7B0CC0, 0x3B8) = 0.0f;
    if (dword_7B0C7C->unk157C)
        dword_7B0C7C->unk157C(dword_7B0C7C->view->unk26C, dword_7B0C7C);
    if (dword_7B0C7C->controller >= 0 && sub_12DF90(dword_7B0C7C->controller) && !(dword_7B0C7C->unk1578 & 4)) {
        if ((!(dword_7B0C7C->unk1578 & 2) && (S32(dword_7B0C7C, 0x20) & padGetButtons(dword_7B0C7C->num)))
            || ((dword_7B0C7C->unk1578 & 2) && (S32(dword_7B0C7C, 0x24) & padGetButtons(dword_7B0C7C->num)))) {
            padConsumeAll(dword_7B0C7C->num);
            sub_D4BE0(dword_7B0C7C);
        }
    }
}

/* a player who is carried moves with the prop that carries him (guess) */
void sub_D4DB0(void)
{
    Player *player = dword_7B0C7C;
    Prop *prop = player->prop;
    Prop *carrier = prop->chr->unkC04;
    if (carrier) {
        Mtx m;
        Vec3 at;
        sub_1531D0(&m, carrier->obj->mtx);
        at.x = carrier->unk134[0];
        at.y = carrier->unk134[1];
        at.z = carrier->unk134[2];
        matRotateVec(&m, &at);
        at.x = m.m[3][0] + at.x;
        at.y = m.m[3][1] + at.y;
        at.z = m.m[3][2] + at.z;
        player->unk0A8 = at.x;
        player->unk0AC = at.y;
        player->unk0B0 = at.z;
        prop->pos.x = at.x;
        prop->pos.y = at.y;
        prop->pos.z = at.z;
        sub_D1E20(player, player->unk0A8, player->eyeHeight + player->unk0AC, player->unk0B0);
    }
}

/* his eyes, 1.05 to 2 above the ground */
void sub_D4EA0(Player *player, float x, float y, float z)
{
    setEyes(player, x, y, z);
    sub_D2190();
}

/* puts a player at one of his starting places */
void sub_D4F50(Player *player)
{
    Chr *chr = player->prop->chr;
    if (dword_7B6664 + dword_7B65C0 > player->num) {
        PathNode *node = pathGetNode(sub_CF060(player));
        if ((g_gameFlags & 0x40) && dword_7DE470 == 4) {
            player->unk0A8 = node->pos.x;
            player->unk0AC = node->pos.y;
            player->unk0B0 = node->pos.z;
        } else {
            Vec3 at;
            sub_2B05A0(player->prop, node, &at);
            player->unk0A8 = at.x;
            player->unk0AC = at.y;
            player->unk0B0 = at.z;
        }
        chr->neckPos.x = player->unk0A8;
        chr->neckPos.y = dword_53A3C8[chr->type48].unk1C + player->unk0AC;
        chr->neckPos.z = player->unk0B0;
        F32(player, 0x100C) = player->yaw = F32(node, 0x18);
    } else {
        player->unk0A8 = (float)player->num;
        player->unk0AC = 0.0f;
        player->unk0B0 = 0.0f;
    }
    player->pitch = 0.0f;
    S32(player, 0x108) = 0;
    sub_D2DE0(player);
    if (!sub_C63D0() && player->controller >= 0)
        sub_CBCF0(player->view, 0, player->prop);
    else if (!sub_C63D0())
        player->flags |= 0x80;
    player->unkFE4 = 0;
    player->target = 0;
    sub_CEF30(player);
    sub_5C1C0(player->prop->obj, 1, 0.1f);
}

/* the player comes back to life at one of his starting places; fresh: his guns are made again (guess) */
void sub_D50E0(Player *player, int fresh)
{
    ObjInst *obj = player->prop->obj;
    Chr *chr = player->prop->chr;

    if (!sub_35AFB0(player))
        return;
    player->state = 2;
    player->prevState = 1;
    player->stateTime = 0;
    player->prop->flags |= 0x161;
    S32(player, 0x11C) = 0;
    F32(player, 0x120) = 0.0f;
    F32(player, 0x124) = 0.0f;
    F32(player, 0xFB8) = 0.0f;
    sub_B2D20(player->prop);
    if (fresh) {
        if (chr->gun[1].prop) {
            propFree(chr->gun[1].prop);
            chr->gun[1].prop = 0;
        }
        if (chr->gun[0].prop) {
            propFree(chr->gun[0].prop);
            chr->gun[0].prop = 0;
        }
    }
    sub_DAAE0(chr);
    sub_DA2A0(chr, 1);
    sub_13A270(player);
    pickupsClearPlayer(player->num);
    if (player->flags & 0x10000) {
        player->prop->roomNum = 0;
        player->prop->numRooms = 0;
        sub_9FBE0(player->prop);
    }
    player->flags &= 0xFFFEF5CF;
    player->eyeDist = sub_8E5F0(obj->model) * 0.2f;
    sub_1B7B80(player);
    player->unkF5C = 0;
    player->unkF64 = 0.0f;
    player->unkF68 = 0.0f;
    player->unkF6C = 0.0f;
    player->unkF70 = 0.0f;
    F32(player, 0xFDC) = 0.0f;
    F32(player, 0xFE0) = 0.0f;
    player->unkF7C = 0;
    F32(player, 0xF80) = 1.0f;
    player->unkF60 = -1;
    player->unk1508 = 0;
    player->unk156C = 0.0f;
    sub_25A420(player);
    sub_D4F50(player);
    sub_CF320(player);
    if (netIsActive())
        player->unk1504 = 0x7FFFFFFF;
    sub_5F460(player->prop, 37, 0.0f, 1.0f);
    sub_5F460(player->prop, 37, 0.0f, 1.0f);
    player->prop->pos.x = player->unk0A8;
    player->prop->pos.y = player->unk0AC;
    player->prop->pos.z = player->unk0B0;
    player->unkFBC = 0.0f;
    player->unkFC0 = 0.0f;
    F32(player, 0x9C) = 0.0f;
    player->unk0F4.x = 0.0f;
    player->unk0F4.y = 0.0f;
    player->unk0F4.z = 0.0f;
    if (!fresh)
        sub_126740(&chr->fx);
    if (byte_7DE455 == 5 && ((1 << chr->index) & dword_7A2BC8)) {
        sub_126260(&chr->fx, 0);
        sub_9E720(player->prop, sub_BC140);
    }
    if (byte_7DE456 == 18 && !dword_7DE320 && dword_74C37C <= g_numPlayers) {
        dword_7DE320 = g_players[syncRand() % g_numPlayers].prop;
        sub_120F70(&g_chrs[dword_7DE320->chr->index].fx);
    }
    F32(player, 0xFE8) = 0.0f;
    player->unkFEC = 0.0f;
    player->unkFF0 = 0.0f;
    player->unk157C = 0;
    player->unk1578 = 0;
    player->unkFB0 = 0.0f;
    player->unkFB4 = 0.0f;
    S32(player, 0x1518) = 0;
    player->unk0A0 = dword_53A3C8[byte_7DE414[player->num]].unk24;
    sub_35CE80(player);
    if (byte_7DE455 != 10)
        sub_CF370(player, sub_350CF0(player->prop->chr->type48));
    if (byte_7DE456 != 8)
        sub_58D30(chr);
    sub_12D810(player->controller, -1);
    if (player->controller >= 0 && !fresh && byte_7DE455 == 3)
        sub_2321C0(player);
}

/* a hit has killed a player */
void sub_D5480(Damage *hit)
{
    Player *player = hit->target->player;
    Chr *chr = player->prop->chr;
    Chr *killer = 0;

    if (hit->weapon && hit->weapon->kind == 8)
        killer = hit->weapon->chr;
    if (player->state == 4) {
        chr->flags24 |= 8;
        sub_238E00(killer, player->prop->chr);
        return;
    }
    if (!(chr->flags24 & 8))
        sub_238E00(killer, chr);
    if (hit->weapon && hit->weapon->kind == 8 && (hit->weapon->modelNum == 1512 || hit->weapon->modelNum == 1591)) {
        if (syncRand() * 2.3283064e-10f < 0.5f)
            sub_218A0(1278, 2.0f);
        else
            sub_218A0(1277, 2.0f);
    }
    if (player->flags & 0x10000)
        sub_D3DE0(player);
    else if (player->state != 4)
        sub_D3F80(player, hit);
    if (!sub_64D10() && hit->type == 25)
        sub_121BF0(&chr->fx);
    sub_25A780(hit);
    sub_D3C50(player, 1);
    otherDies(chr);
    if (byte_7DE455 == 10)
        sub_2E6D40(chr->index);
}

/* state 0x10: he is dead, until a button or the time brings him back */
void sub_D55F0(Vec3 *out)
{
    Prop *prop = dword_7B0C7C->prop;
    Chr *chr = prop->chr;

    if (!propFromId(&chr->unkC08) && !(dword_7B0C7C->flags & 0x10000)) {
        Mtx m;
        chr->unkC14 = 0;
        out->x = prop->obj->slot[0].moved.x;
        out->y = -1.0f;
        out->z = prop->obj->slot[0].moved.z;
        sub_153440(&m, prop->heading * 0.017453292f);
        matRotateVec(&m, out);
        out->x = prop->pos.x + out->x;
        out->y = prop->pos.y + out->y;
        out->z = out->z + prop->pos.z;
        sub_C5B50(dword_7B0C7C->num, &prop->pos, out, dword_7B0C7C->wantedEyeHeight + dword_7B0C7C->eyeDist, dword_7B0C7C->unk0A0, 0, 1, 8);
        dword_7B0C7C->unk0A8 = out->x;
        dword_7B0C7C->unk0AC = out->y;
        dword_7B0C7C->unk0B0 = out->z;
        prop->pos.x = out->x;
        prop->pos.y = out->y;
        prop->pos.z = out->z;
        sub_D1E20(dword_7B0C7C, prop->pos.x, dword_7B0C7C->eyeOffset + dword_7B0C7C->eyeHeight + prop->pos.y, prop->pos.z);
        sub_B2FD0(prop, 1);
    } else if (dword_7B0C7C->flags & 0x10000) {
        chr->unkB1C -= dword_4E794C * 0.01f;
        if (chr->unkB1C < -0.6f)
            chr->unkB1C = -0.6f;
        prop->pos.x += dword_7B0C7C->unkFA0 * dword_4E794C;
        prop->pos.y += chr->unkB1C;
        prop->pos.z += dword_7B0C7C->unkFA8 * dword_4E794C;
        dword_7B0C7C->unk0A8 = prop->pos.x;
        dword_7B0C7C->unk0AC = prop->pos.y;
        dword_7B0C7C->unk0B0 = prop->pos.z;
        sub_D1E20(dword_7B0C7C, prop->pos.x, dword_7B0C7C->eyeOffset + dword_7B0C7C->eyeHeight + prop->pos.y, prop->pos.z);
        prop->roomNum = prop->rooms[0] = 213;
        prop->numRooms = 1;
        prop->flags |= 0x40000000;
        sub_B2FD0(prop, 1);
    }
    prop->flags &= ~0x60;
    chr->flags24 = 8;
    if (!dword_7DE474 || g_chrs[dword_7B0C7C->num].score > 0) {
        int back = 0;
        if (dword_7DE30C == 7 && S32(chr, 0xC10) && dword_7B0C7C->controller >= 0) {
            S32(chr, 0xC10) = 0;
            back = 1;
            sub_D50E0(dword_7B0C7C, 0);
        }
        if (!dword_7B0C7C->unk1508) {
            if (byte_7DE456 == 3 || byte_7DE456 == 4 || byte_7DE456 == 5 || byte_7DE456 == 6 || byte_7DE456 == 8 || byte_7DE456 == 16)
                dword_7B0C7C->unk1508 = dword_4E8CEC * 10;
            else
                dword_7B0C7C->unk1508 = dword_4E8CEC * 3;
            dword_7B0C7C->unk150A = 0;
        }
        dword_7B0C7C->unk1508 -= dword_4E7944;
        if (dword_7B0C7C->unk150A > 0)
            dword_7B0C7C->unk150A -= dword_4E7944;
        else
            dword_7B0C7C->unk150A = 0;
        if (netIsActive() && (unk_777240[dword_7B0C7C->num].flags & 2))
            sub_D0CE0(dword_7B0C7C, "d:/build/game/player/player.c", 2483);
        if (!back && dword_7B0C7C->controller >= 0) {
            if (((S32(dword_7B0C7C, 0x20) & padGetButtons(dword_7B0C7C->num)) && !dword_7B0C7C->unk150A)
                || ((g_gameFlags & 0x20000) && dword_7B0C7C->unk1508 <= 0)) {
                if (g_gameFlags & 0x10000) {
                    if ((prop->flags & 1) && (prop->room & 0xFFFF))
                        sub_B3630(prop);
                    sub_B2D20(prop);
                    S32(chr, 0xC10) = 1;
                    dword_7B0C7C->unk1508 = 0;
                }
            }
        }
    }
    dword_7B0C7C->eyeDist += (dword_7B0C7C->height - dword_7B0C7C->eyeDist) * (1.0f / 75.0f);
    if (dword_7B0C7C->eyeOffset + dword_7B0C7C->height - dword_7B0C7C->eyeDist < dword_7B0C7C->crouchHeight)
        dword_7B0C7C->eyeDist = dword_7B0C7C->eyeOffset + dword_7B0C7C->height - dword_7B0C7C->crouchHeight;
    dword_7B0C7C->unkFE4 += dword_4E7944;
}

/* state 0x40000: dead far below the level, drifting along x */
void sub_D5AF0(Vec3 *out)
{
    Prop *prop = dword_7B0C7C->prop;
    Vec3 pos;
    pos.x = prop->pos.x;
    pos.z = prop->pos.z;
    pos.x += dword_4E7944 * 2.5f;
    pos.y = -5.0f;
    sub_D55F0(out);
    prop->pos.x = pos.x;
    prop->pos.y = pos.y;
    prop->pos.z = pos.z;
    dword_7B0C7C->unk0A8 = pos.x;
    dword_7B0C7C->unk0AC = pos.y;
    dword_7B0C7C->unk0B0 = pos.z;
    setEyes(dword_7B0C7C, prop->pos.x, dword_7B0C7C->eyeOffset + dword_7B0C7C->eyeHeight + prop->pos.y, prop->pos.z);
    out->x = pos.x;
    out->y = pos.y;
    out->z = pos.z;
    if (dword_7B0C7C->unkFE4 > dword_4E8CEC * 2)
        enterState(dword_7B0C7C, 0x10);
}

/* what the player does in this tick, by his state. x, y: the stick; the names of the parameters are guesses */
void sub_D5C70(Vec3 *move, int b, float *stick, float x, float y, float side, float *aside, float *forward, float ahead)
{
    if (sub_25EA20(move, b, stick, x, y, side, aside, forward, ahead))
        return;
    switch (dword_7B0C7C->state) {
    case 2:
        sub_258F50(move, b, side, aside, forward, ahead);
        return;
    case 4:
        sub_D4100(move);
        break;
    case 8:
        sub_D4610(move, side, aside, forward, ahead);
        return;
    case 0x10:
        sub_D55F0(move);
        return;
    case 0x20:
        sub_D1220();
        return;
    case 0x40:
        sub_D1650();
        return;
    case 0x80:
        sub_258B80(x, y, stick);
        if (dword_7B0C7C->prevState == 0x2000)
            sub_36EF80();
        return;
    case 0x100:
        sub_D4CF0();
        return;
    case 0x400:
        sub_D2470();
        return;
    case 0x800:
        sub_D4820(move, side, aside, forward, ahead);
        return;
    case 0x1000:
        return;
    case 0x2000:
        sub_36EF80();
        return;
    case 0x4000:
        sub_D4DB0();
        return;
    case 0x8000:
        sub_37AA70(x, y, stick);
        return;
    case 0x10000:
        sub_D0E30();
        return;
    case 0x20000:
        sub_22B1A0(stick);
        return;
    case 0x40000:
        sub_D5AF0(move);
        return;
    case 0x80000:
        return;
    case 0x100000:
        sub_D0E10();
        return;
    }
}

/* one tick of the player */
void sub_D5EB0(void)
{
    Chr *chr = dword_7B0C7C->prop->chr;

    if (!dword_4E7944)
        return;
    if ((dword_6F11BC && dword_7B0C7C->controller >= 0) || ((1 << dword_7B0C7C->controller) & dword_7B0C7C->flags)) {
        if (g_gameFlags & 0x200) {
            if (sub_61CA0() && sub_65FE0()) {
                sub_CBD10(dword_7B0C7C->view, &dword_7B0C7C->unk0B4, 0.0f, (Vec3 *)&dword_7B0C7C->unk0C0, viewGetFov(dword_7B0CC0));
                sub_23F1E0();
                sub_99280();
            }
        }
        padConsumeAll(dword_7B0C7C->num);
    }
    dword_7B0C7C->unk1008 *= 0.5f;
    chr->unkB30 += (1.0f / dword_4E8CEC) * dword_4E794C;
    sub_25F0C0();
    sub_25C120(dword_7B0C7C);
    if (dword_7B0C7C->controller >= 0 && dword_7B0CC0)
        sub_D1CB0();
    if (dword_7B0C7C->controller >= 0 || netIsActive()) {
        Prop *prop = dword_7B0C7C->prop;
        int state = dword_7B0C7C->state;
        float turn[2], stick[2], more[2];
        float ahead[2], aside[2];
        Vec3 move;
        float forward, side, x, y;
        float dx, dy, dz;

        if (byte_7DE456 == 8) {
            int count = netIsActive() ? sub_356940() : g_numPlayers + dword_7A2958;
            if (chr->rank > 0 && chr->rank <= count)
                sub_58C70(chr, chr->fullSize - ((float)(chr->rank - 1) / (float)count * chr->fullSize) * 0.66f);
        }
        sub_25B720();
        chr->unkB44 += dword_4E794C / dword_4E8CEC;
        dword_7B0C7C->unk156C -= dword_4E794C / dword_4E8CEC;
        dword_7B0C7C->unk156C = dword_7B0C7C->unk156C > 0.0f ? dword_7B0C7C->unk156C : 0.0f;
        F32(dword_7B0C7C, 0xFAC) += dword_4E794C / dword_4E8CEC;
        if (state != 0x400)
            sub_D19F0();
        sub_25A3B0();
        more[0] = 0.0f;
        more[1] = 0.0f;
        turn[0] = 0.0f;
        turn[1] = 0.0f;
        stick[0] = 0.0f;
        stick[1] = 0.0f;
        dx = dword_7B0C7C->unk0A8 - dword_7B0C7C->unk14C.x;
        dy = dword_7B0C7C->unk0AC - dword_7B0C7C->unk14C.y;
        dz = dword_7B0C7C->unk0B0 - dword_7B0C7C->unk14C.z;
        dword_7B0C7C->unk16C = ((float)sqrt(dx * dx + dy * dy + dz * dz));
        dword_7B0C7C->unk170 = (float)sqrt(dx * dx + dz * dz);
        dword_7B0C7C->unk14C.x = dword_7B0C7C->unk0A8;
        dword_7B0C7C->unk14C.y = dword_7B0C7C->unk0AC;
        dword_7B0C7C->unk14C.z = dword_7B0C7C->unk0B0;
        dword_7B0C7C->unk164 = dword_7B0C7C->yaw;
        dword_7B0C7C->unk168 = dword_7B0C7C->pitch;
        dword_7B0C7C->unk158.x = dword_7B0C7C->unk0B4.x;
        dword_7B0C7C->unk158.y = dword_7B0C7C->unk0B4.y;
        dword_7B0C7C->unk158.z = dword_7B0C7C->unk0B4.z;
        if (S32(dword_7B0C7C, 0x10C) > 0)
            dword_7B0C7C->unk148 = S32(dword_7B0C7C, 0x10C);
        S32(dword_7B0C7C, 0x10C) = dword_4E7944;
        sub_D2330();
        sub_25E650();
        sub_25A080();
        sub_25CE80(turn, stick);
        F32(dword_7B0C7C, 0xFC4) = stick[0];
        F32(dword_7B0C7C, 0xFC8) = stick[1];
        x = stick[0];
        y = stick[1];
        sub_25D520(turn, stick, more);
        F32(dword_7B0C7C, 0xFCC) = stick[0];
        F32(dword_7B0C7C, 0xFD0) = stick[1];
        F32(dword_7B0C7C, 0xFD4) = more[0];
        F32(dword_7B0C7C, 0xFD8) = more[1];
        if (dword_7B0C7C->flags & 0x10) {
            statAdd(56, chr->index, (1.0f / dword_4E8CEC) * dword_4E794C);
            if (stick[0] != 0.0f || stick[1] != 0.0f)
                dword_7B0C7C->wantedEyeHeight = dword_7B0C7C->crouchHeight + 0.4f - dword_7B0C7C->eyeDist;
            else
                dword_7B0C7C->wantedEyeHeight = dword_7B0C7C->crouchHeight - dword_7B0C7C->eyeDist;
        } else {
            dword_7B0C7C->wantedEyeHeight = (dword_7B0C7C->height - dword_7B0C7C->eyeDist);
        }
        if (dword_7B0C7C->wantedEyeHeight != dword_7B0C7C->eyeHeight) {
            float step = dword_7B0C7C->wantedEyeHeight - dword_7B0C7C->eyeHeight;
            float most = dword_47D658[dword_7B0C7C->unk11C] * 4.0f / dword_4E8CEC * dword_4E794C;
            if (step > most)
                step = most;
            if (step < 0.0f - most)
                step = 0.0f - most;
            dword_7B0C7C->eyeHeight += step * 0.4f;
        }
        sub_259E50();
        sub_25A0C0();
        sub_D2B80(ahead, aside, &forward, stick, &side);
        sub_D5C70(&move, (int)stick, turn, x, y, side, aside, ahead, forward);
        dword_7B0C7C->unk0F4.x *= 0.9f;
        dword_7B0C7C->unk0F4.y *= 0.9f;
        dword_7B0C7C->unk0F4.z *= 0.9f;
        if (dword_7B0C7C->eyeOffsetSteps != 0.0f) {
            float step = (1.0f / dword_4E8CEC) * dword_7B0C7C->eyeOffsetSteps * dword_4E794C * 15.0f;
            if (absFloat(step) < 0.001f || absFloat(dword_7B0C7C->eyeOffsetSteps) < absFloat(step))
                dword_7B0C7C->eyeOffsetSteps = 0.0f;
            else
                dword_7B0C7C->eyeOffsetSteps -= step;
            if (dword_7B0C7C->state == 2 && dword_7B0C7C->unk0B4.y + dword_7B0C7C->eyeOffsetSteps < dword_7B0C7C->unk0AC + 0.5f)
                dword_7B0C7C->eyeOffsetSteps = dword_7B0C7C->unk0AC - dword_7B0C7C->unk0B4.y + 0.5f;
            dword_7B0C7C->unk0B4.y += dword_7B0C7C->eyeOffsetSteps;
        }
        if (!(dword_7B0C7C->state & 0xCC470) && dword_7B0C7C->state != 0x200)
            sub_25C650(stick[0], stick[1], more[0]);
        sub_D0CA0();
        sub_D2190();
        sub_25A7F0(turn);
        sub_D2280();
        if (chr->unkC00 && !(dword_7DE45C & 0x8000) && (sub_C45F0(chr) || (chr->unkC00->unk08 & 0x1004)) && chr->floorHeight >= prop->pos.y) {
            if (!(dword_7B0C7C->flags & 0x800)) {
                sub_BA7D0(chr->type48, chr->unkC0D, 1.0f / (chr->size / chr->fullSize), sub_A5A60(chr->prop));
                dword_7B0C7C->flags |= 0x800;
            }
            if (((unsigned char *)&chr->unkC00->unk08)[1] & 0x10)
                dword_7B0C7C->flags |= 0x10000;
            if (dword_79094C == 100)
                sub_33E530(dword_7B0C7C);
            sub_BD090(prop);
        }
        if (dword_79094C == 11 && dword_4D1940) {
            if ((dword_7B0C7C->unk0AC < -3.0f && g_players->unk1548 != 19) || dword_7B0C7C->unk0AC < -3.4f)
                sub_D3FE0(dword_7B0C7C, 0, dword_7B0C7C->unk0B0 > 0.0f);
        }
        if (dword_7B0C7C->flags & 0x40)
            statAdd(74, dword_7B0C7C->num, (1.0f / dword_4E8CEC) * dword_4E794C);
    }
    sub_1260C0(&chr->fx);
    sub_1213D0(&chr->fx);
    if (dword_7DE30C == 8 && dword_7B0CC0)
        sub_D1B40();
    S32(dword_7B0C7C, 0x10) = dword_7B0C7C->flags;
    dword_7B0C7C->prop->flags |= 0x1000;
}

/* is the character on the side of the player? */
int sub_D6F00(Player *player, Chr *chr)
{
    if (byte_7DE455 != 10) {
        if ((g_gameFlags & 1) && chr->team == player->prop->chr->team)
            return 1;
        if (!(g_gameFlags & 0x40))
            return 0;
    }
    return flt_53C4F8[chr->type48].flags & 0x8000;
}
