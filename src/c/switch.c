#include "types.h"
#include "actors.h"
#include "level.h"
#include "game.h"
#include "maths.h"
#include "rooms.h"
#include "sound.h"
#include "weapons.h"
#include "propcalls.h"
#include "gamecalls.h"

/* 0xB76B0-0xB8FA0: switches, levers and plates, and the seats of units (KeyedProp). A switch is turned by a player who holds it,
   by a character, by a hit or by somebody who stands on it, and then does something to what its target names. The names are guesses. */

extern int  dword_4DACE4;               /* sound of the unit that was taken last */

int  orderNextTarget(KeyedProp *k, int *list);
void sub_33D330(Prop *p);

/* a user takes the seat of a unit */
void sub_B76B0(KeyedProp *k, int target)
{
    Chr *chr = k->user->chr;
    Unit *u = propDataByName(target);
    if (k->user->player) {
        playerSetState(k->user->player, 0x80);
        k->user->player->unkF84 = 0;
        k->flags |= 0x100000;
        if (u->flags & 0x10)
            sub_243AE0(u);
        if (k->user->player->view)
            sub_CBCF0(k->user->player->view, 2, u->prop);
        if (chr->unk094 == chr->unk098)
            chr->unk098 = chr->unk094;
        k->weapon = chr->unk094;
        chr->unk094 = 0;
        if (u->prop->modelNum == 0)
            sub_1B7D00(k->user->player, u->gun->weapon);
        else
            sub_1B7D00(k->user->player, 0);
        if (k->user->player->view) {
            UnitDef *def = sub_242C00(u->type);
            float fov = def->fov > 0.0f ? def->fov : viewGetFov(k->user->player->view);
            k->user->player->view->wantedFov = fov;
            k->user->player->view->fov = fov;
        }
    }
    chr->unkC14 = u->prop;
    u->unkD8 = k->user;
    u->unkDC = 0.0f;
    u->prop->flags |= 0x4000000;
}

/* and leaves it */
void sub_B7830(KeyedProp *k, int target)
{
    Chr *chr = k->user->chr;
    Unit *u = propDataByName(target);
    if (k->user == u->unkD8) {
        if (k->user->player) {
            chr->unkC14 = 0;
            if (k->user->player->state != 0x10) {
                if (u->flags & 0x100)
                    u->state = 1;
                playerSetState(k->user->player, 2);
                k->user->player->unkF84 = 0;
                if (k->user->player->view) {
                    sub_CBCF0(k->user->player->view, 0, k->user);
                    k->user->player->view->wantedFov = viewGetFov(k->user->player->view);
                    k->user->player->view->fov = k->user->player->view->wantedFov;
                }
                chr->unk094 = k->weapon;
                chr->unk098 = 0;
            }
        }
    }
    u->unkD8 = 0;
}

/* length of this tick */
static __forceinline float tickSeconds(void)
{
    float dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E794C;
    return dt;
}

static __forceinline float perTick(float rate)
{
    float dt = 1.0f / dword_4E8CEC;
    dt *= rate;
    dt *= dword_4E794C;
    return dt;
}

/* how far a switch turns, in degrees */
#define TURN_LIMIT(k) ((k)->holdOn != 0.0f ? (k)->holdOn : 30.0f)

/* tips over to the front */
static void sub_B7980(Prop *p)
{
    KeyedProp *k = p->keyed;
    if (p->unk0C0 >= TURN_LIMIT(k)) {
        p->unk0C0 = TURN_LIMIT(k);
        k->state = 0;
        k->prop->flags &= ~0x4000000;
    } else {
        p->unk0C0 += dword_4E794C;
        p->flags018 |= 2;
    }
}

/* a button that goes in and comes out again */
static void sub_B7A00(Prop *p)
{
    KeyedProp *k = p->keyed;
    if (k->state == 2) {
        if (p->unk0D0 <= -0.05f) {
            p->unk0D0 = -0.05f;
            k->state = 1;
            k->on = 1 - k->on;
        } else {
            p->unk0D0 -= perTick(0.2f);
            p->flags018 |= 2;
        }
    } else if (k->state == 1) {
        if (p->unk0D0 >= 0.05f) {
            p->unk0D0 = 0.05f;
            k->state = 0;
            k->prop->flags &= ~0x4000000;
        } else {
            p->unk0D0 += perTick(0.4f);
            p->flags018 |= 2;
        }
    }
    sub_153550(p->obj->mtx + 16, 0.0f, p->unk0D0, 0.0f);
}

/* tips over to the back */
static void sub_B7B10(Prop *p)
{
    KeyedProp *k = p->keyed;
    if (p->unk0C0 <= 0.0f - TURN_LIMIT(k)) {
        p->unk0C0 = 0.0f - TURN_LIMIT(k);
        k->state = 0;
        k->prop->flags &= ~0x4000000;
    } else {
        p->unk0C0 -= dword_4E794C;
        p->flags018 |= 2;
    }
}

/* sound of a switch by its model, -1 none */
static int sub_B7BA0(int model)
{
    switch (model) {
    case 154:
        return 1571;
    case 143: case 144:
        return 1618;
    case 191: case 193: case 194:
        return 1670;
    case 935:
        return 1580;
    case 710:
        return 878;
    case 871: case 872: case 873: case 874:
        return 949;
    case 1125:
        return 1543;
    case 1237:
        return 5492;
    case 1964:
        return 3523;
    case 1965:
        return 3524;
    case 1966:
        return 3525;
    case 1967:
        return 3526;
    case 1968:
        return 3527;
    }
    return -1;
}

void sub_B7DA0(int model)
{
    sub_45590(sub_B7BA0(model));
}

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* the character that stands on a plate */
Prop *sub_B7DC0(Prop *p)
{
    int i;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (chr) {
            Prop *q = chr->prop;
            if (q->health > 0.0f && q->roomNum == p->roomNum) {
                Vec3 at;
                at.x = p->centre.x + p->pos.x;
                at.z = p->centre.z + p->pos.z;
                if (absf(q->pos.x - at.x) < p->unk1C0.x + 0.25f && absf(q->pos.z - at.z) < p->unk1C0.z + 0.25f)
                    return q;
            }
        }
    }
    return 0;
}

/* how long it has to be held now, -1 not at all */
float sub_B7EB0(KeyedProp *k)
{
    float time = -1.0f;
    if ((!k->on && (k->flags & 0x10000)))
        time = k->holdOn;
    else if (k->on && (k->flags & 0x20000))
        time = k->holdOff;
    else if (k->mode == 4)
        time = k->holdOn;
    return time;
}

/* what goes on while it is being held */
static void sub_B7F10(Prop *p)
{
    KeyedProp *k = p->keyed;
    if (k->delay > 0.0f)
        k->delay -= tickSeconds();
    switch (dword_79094C) {
    case 29:
        sub_468A0(&p->sound228, &p->pos, 1617, p->hitPos.z, 10.0f, 1.0f, 0);
        break;
    case 48:
        sub_468A0(&p->sound228, &p->pos, 5491, p->hitPos.z * 2.0f, 50.0f, 1.0f, 0);
        break;
    case 27:
        sub_468A0(&p->sound228, &p->pos, 1669, p->hitPos.z, 30.0f, 1.0f, 0);
        break;
    case 6:
        if (p->modelNum == 1287)
            sub_20AA40(p);
        break;
    }
    approachValue(&p->hitPos.z, 0.0f, 0.1f);
}

/* shows the part for on or off */
static void sub_B8060(KeyedProp *k)
{
    Prop *p = k->prop;
    if (dword_79094C == 100)
        sub_33D330(p);
    else if (k->on) {
        p->obj->shownParts &= ~2;
        p->obj->shownParts |= 4;
    } else {
        p->obj->shownParts &= ~4;
        p->obj->shownParts |= 2;
    }
}

/* turns it over */
void sub_B80A0(KeyedProp *k)
{
    if (k->flags & 4) {
        k->prop->flags |= 0x4000000;
        k->state = (k->on == 0) + 1;
        k->on = 1 - k->on;
    } else {
        if (!k->on) {
            k->on = 1;
            if (!(k->flags & 0x4000))
                sub_B8060(k);
        } else {
            k->on = 0;
            if (!(k->flags & 0x4000))
                sub_B8060(k);
        }
    }
}

/* callback 2 of a lever: turns its handle */
void sub_B80F0(Prop *p)
{
    Vec3 pos, axis;
    Mtx m;
    KeyedProp *k = p->keyed;
    PartPoint *point;
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    point = ((RoomMesh *)p->obj->model - p->obj->model->numParts)->points;
    sub_A14B0(&m, p, 0, 0);
    if (point) {
        pos.x = point->pos.x;
        pos.y = point->pos.y;
        pos.z = point->pos.z;
    } else {
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
    }
    matRotateVec(&m, &pos);
    if (k->flags & 0x800)
        matRotateVec(&m, &axis);
    sub_153240(p->obj->mtx);
    sub_1536E0(p->obj->mtx + 16, p->unk0D0 * 0.017453292f, &axis, &pos);
    p->flags |= 0x200000;
}

/* moves a lever */
static void sub_B8200(Prop *p)
{
    KeyedProp *k = p->keyed;
    if (k->state == 2) {
        if (p->unk0D0 <= 0.0f - TURN_LIMIT(k)) {
            p->unk0D0 = 0.0f - TURN_LIMIT(k);
            k->prop->flags &= ~0x4000000;
        } else {
            p->unk0D0 -= dword_4E794C;
            p->flags018 |= 2;
        }
    } else if (k->state == 1) {
        if (p->unk0D0 >= TURN_LIMIT(k)) {
            p->unk0D0 = TURN_LIMIT(k);
            k->state = 0;
            k->prop->flags &= ~0x4000000;
        } else {
            p->unk0D0 += dword_4E794C;
            p->flags018 |= 2;
        }
    }
    sub_A5CE0(p, 2, sub_B80F0);
}

static __forceinline int soundAt(int sound, float volume, Vec3 *pos)
{
    SoundRequest request;
    sub_45390(&request);
    request.volume = volume;
    request.pos.x = pos->x;
    request.pos.y = pos->y;
    request.hasPos = 1;
    request.id = sound;
    request.pos.z = pos->z;
    return sub_45820(&request);
}
static __forceinline int soundAt2(int sound, Vec3 *pos, float volume)
{
    SoundRequest request;
    sub_45390(&request);
    request.hasPos = 1;
    request.id = sound;
    request.volume = volume;
    request.pos.x = pos->x;
    request.pos.y = pos->y;
    request.pos.z = pos->z;
    return sub_45820(&request);
}

/* its sound */
static void sub_B8340(KeyedProp *k)
{
    int sound = sub_B7BA0(k->prop->modelNum);
    if (sound != -1) {
        soundAt(sound, 1.25f, sub_A5A60(k->prop));
    }
}

/* somebody uses it */
static void sub_B83C0(KeyedProp *k, Prop *user)
{
    int on = k->on;
    if (k->callback)
        k->callback(k, user);
    else
        sub_B80A0(k);
    if (on != k->on)
        sub_B8340(k);
}

/* the same, but not again for five seconds */
static void sub_B83F0(KeyedProp *k, Prop *user)
{
    int on;
    if (k->delay <= 0.0f) {
        on = k->on;
        k->usedTime = 0;
        k->delay = 5.0f;
        if (k->callback)
            k->callback(k, user);
        else
            sub_B80A0(k);
        if (on != k->on)
            sub_B8340(k);
    }
}

/* callback of switches that turn a slot of the level on and off */
void sub_B8440(KeyedProp *k, Prop *user)
{
    int slot = sub_25FA10(k->target);
    sub_B80A0(k);
    switch (k->mode) {
    case 0:
        if (dword_78B2E0[slot].state == 1)
            sub_25FA50(slot, 0, 0);
        else
            sub_25FA50(slot, 1, 0);
        break;
    case 2:
        if (k->on == 1)
            sub_25FA50(slot, 1, 0);
        else
            sub_25FA50(slot, 0, 0);
        break;
    case 3:
        if (dword_78B2E0[slot].state == 1)
            sub_25FA50(slot, 0, 0);
        else
            sub_25FA50(slot, 1, 0);
        break;
    case 1:
        if (dword_78B2E0[slot].state != 1)
            sub_25FA50(slot, 1, 0);
        break;
    }
}

void sub_B84F0(KeyedProp *k, int unused)
{
    sub_B80A0(k);
    switch (k->mode) {
    case 0:
    case 1:
    case 2:
        if (k->on == 1)
            propDataClearFlags(sub_B2350(k->target), 2);
        else
            propDataSetFlags(sub_B2350(k->target), 2);
        break;
    case 3: {
        Prop *door = sub_B2350(k->target);

        if (door) {
            if (door->door->flags & 2)
                propDataClearFlags(door, 2);
            else
                propDataSetFlags(door, 2);
        }
        break;
    }
    }
}

/* callback of switches that open and close a door */
void sub_B8590(KeyedProp *k, Prop *user)
{
    Prop *door;
    sub_B80A0(k);
    switch (k->mode) {
    case 0: case 1: case 2:
        door = sub_B2350(k->target);
        if (k->on == 1)
            sub_B2270(door, 1);
        else
            sub_B2330(door);
        break;
    case 3:
        door = sub_B2350(k->target);
        if (sub_B0F60(door))
            sub_B2330(door);
        else
            sub_B2270(door, 1);
        break;
    }
}

/* the same with several doors */
void sub_B8610(KeyedProp *k, Prop *user)
{
    int *list = k->list;
    Prop *door;
    sub_B80A0(k);
    for (; *list > -1; list++) {
        switch (k->mode) {
        case 0: case 1: case 2:
            door = sub_B2350(*list);
            if (k->on == 1)
                sub_B2270(door, 1);
            else
                sub_B2330(door);
            break;
        case 3:
            door = sub_B2350(*list);
            if (sub_B0F60(door))
                sub_B2330(door);
            else
                sub_B2270(door, 1);
            break;
        }
    }
}

/* name of what it works on now */
static __forceinline int keyedTarget(Prop *p)
{
    KeyedProp *k = p->keyed;
    if (k->target > 0)
        return k->target;
    if (k->current == -1)
        return orderNextTarget(k, k->list);
    return k->list[k->current];
}

/* callback of the seat of a unit: gets in and out, or goes on to the next unit of the list */
void sub_B86A0(KeyedProp *k, Prop *user)
{
    int sound = sub_243060();
    int next = -1;
    int target = keyedTarget(k->prop);
    Unit *u;
    if (k->target <= 0 && k->list && k->on == 1) {
        next = orderNextTarget(k, k->list);
        if (next == target)
            next = -1;
    }
    if (target <= 0)
        return;
    u = propDataByName(target);
    if (k->target <= 0 && k->list) {
        int *list = k->list, i;
        for (i = 0; list[i] != -1; i++) {
            int name = list[i];
            if (name <= 0)
                return;
            u = propDataByName(name);
            if (u && u->unkD8 && u->unkD8 != k->user && u->unkD8->health > 0.0f)
                return;
        }
    } else if (u->unkD8 && u->unkD8 != k->user && u->unkD8->health > 0.0f)
        return;
    if (k->mode)
        return;
    if (!k->on && k->user->player->state != 0x10) {
        sub_B80A0(k);
        dword_4DACE4 = sub_217B0(sound, &k->prop->pos);
        sub_B76B0(k, target);
    } else {
        sub_B7830(k, target);
        if (next > 0 && k->user->player->state != 0x10)
            sub_B76B0(k, next);
        else {
            sub_B80A0(k);
            sub_45460(dword_4DACE4);
        }
    }
}

static __forceinline int keyedIsSeat(KeyedProp *k)
{
    return k->on && k->callback == sub_B86A0;
}

/* does somebody else sit there? */
int sub_B8840(Prop *p, Prop *user)
{
    KeyedProp *k = p->keyed;
    if (!keyedIsSeat(k))
        return 0;
    if (user && k->user && user != k->user && k->user->health > 0.0f) {
        Chr *chr = k->user->chr;
        if (chr->unkC14) {
            int target = k->target;
            if (target <= 0 && k->list) {
                if (k->current < 0)
                    return 0;
                target = k->list[k->current];
                if (target <= 0)
                    return 0;
            }
            if (propDataByName(target)->prop == chr->unkC14)
                return 1;
        }
    }
    return 0;
}

/* somebody uses a switch: what happens depends on its mode */
void sub_B88D0(Prop *p, Prop *user)
{
    KeyedProp *k = p->keyed;
    if (sub_B8840(p, user))
        return;
    k->user = user;
    switch (k->mode) {
    case 4:
        k->usedTime = 0;
        if (!k->on)
            sub_B83C0(k, user);
        break;
    case 1:
        if (k->flags & 0x40000) {
            if ((k->on && (k->flags & 0x20000)) || (!k->on && (k->flags & 0x10000)))
                sub_B83F0(k, user);
            else
                sub_B83C0(k, user);
            k->flags &= ~0x70000;
        } else if (k->flags & 0x100000) {
            sub_B83C0(k, user);
            k->flags &= ~0x100000;
        }
        break;
    case 2:
        k->delay = 0.0f;
        sub_B83C0(k, user);
        p->flags |= 0x4000000;
        break;
    case 3:
        if (!k->on) {
            k->delay = 0.0f;
            sub_B83C0(k, user);
        }
        break;
    case 0:
        sub_B83C0(k, user);
        break;
    }
}

/* a hit on a switch that can be broken, Prop.onHit */
void sub_B89E0(Damage *hit)
{
    Prop *p = hit->target;
    p->health -= hit->amount;
    if (p->health < 0.0f) {
        KeyedProp *k = p->keyed;
        p->health = 0.0f;
        if (k->on == 1)
            sub_B88D0(hit->target, hit->weapon);
        p->obj->shownParts &= ~6;
        p->obj->shownParts |= 8;
        sub_9E720(p, 0);
    }
}

/* moves a plate that sinks under a character */
void sub_B8A50(Prop *p)
{
    KeyedProp *k = p->keyed;
    Vec3 *dir = k->dir;
    float dt = 1.0f / dword_4E8CEC;
    Prop *q;
    float part;
    Vec3 move;
    dt *= dword_4E794C;
    switch (k->state) {
    case 0:
        q = sub_B7DC0(p);
        if (q) {
            k->user = q;
            k->state = 1;
            k->time = k->length = k->holdOn * 0.1f;
        }
        break;
    case 1:
        part = 1.0f - k->time / k->length;
        part *= k->unk40;
        move.x = dir->x * part;
        move.y = dir->y * part;
        move.z = dir->z * part;
        move.x = p->unk0A8.x + move.x;
        move.y = p->unk0A8.y + move.y;
        move.z = p->unk0A8.z + move.z;
        p->pos.x = move.x;
        p->pos.y = move.y;
        p->pos.z = move.z;
        k->time -= dt;
        if (k->time <= 0.0f) {
            k->time = k->length = k->holdOn;
            k->state = 2;
            sub_B88D0(p, k->user);
        }
        break;
    case 2:
        if (!sub_B7DC0(p))
            k->time -= dt;
        if (k->time <= 0.0f) {
            k->time = k->length = k->holdOn * 0.1f;
            k->state = 3;
        }
        break;
    case 3:
        part = k->time / k->length;
        part *= k->unk40;
        move.x = dir->x * part;
        move.y = dir->y * part;
        move.z = dir->z * part;
        move.x = p->unk0A8.x + move.x;
        move.y = p->unk0A8.y + move.y;
        move.z = p->unk0A8.z + move.z;
        p->pos.x = move.x;
        p->pos.y = move.y;
        p->pos.z = move.z;
        k->time -= dt;
        if (k->time <= 0.0f) {
            k->time = 0.0f;
            k->state = 0;
            p->pos.x = p->unk0A8.x;
            p->pos.y = p->unk0A8.y;
            p->pos.z = p->unk0A8.z;
            sub_B88D0(p, 0);
        }
        break;
    }
}

/* a character stands at a switch and holds it */
void sub_B8C60(Prop *p, Prop *user)
{
    Chr *chr = user->chr;
    KeyedProp *k = p->keyed;
    chr->unk9E0 += tickSeconds();
    k->usedTime = dword_7DE318;
    chr->unk9DC = dword_7DE318;
    if (k->on && !(k->flags & 0x20000))
        return;
    if (user->player)
        user->player->target = p;
    if (chr->unk9E0 >= sub_B7EB0(k)) {
        if (user->player)
            sub_A0D30(dword_7B0C7C->num, p);
        else
            sub_B88D0(p, user);
    } else
        p->hitPos.z = 1.0f;
}

/* callback 3 of a switch */
void sub_B8D60(Prop *p)
{
    KeyedProp *k = p->keyed;
    float dt = dword_4E794C / dword_4E8CEC;
    if (k->flags & 0x10) {
        sub_B8A50(p);
        return;
    }
    switch (k->mode) {
    case 4:
        sub_B7F10(p);
        break;
    case 0: case 1:
        if ((k->on && (k->flags & 0x20000)) || (!k->on && (k->flags & 0x10000)))
            sub_B7F10(p);
        break;
    case 2:
        if (k->on == 1) {
            k->delay += dt;
            if (k->delay > k->holdOn) {
                p->flags &= ~0x4000000;
                sub_B83C0(k, 0);
            }
        }
        break;
    case 3:
        k->delay += dt;
        if (k->delay > 0.15f && k->on == 1)
            sub_B80A0(k);
        break;
    default:
        break;
    }
    if (k->flags & 4) {
        if (k->flags & 0x1800)
            sub_B8200(p);
        else if (k->flags & 0x2000)
            sub_B7A00(p);
        else if (k->state == 1)
            sub_B7B10(p);
        else if (k->state == 2)
            sub_B7980(p);
    }
}

static __forceinline KeyedProp *keyedFind(int key)
{
    int i;
    for (i = 0; i < dword_732D48; i++)
        if (g_rec84[i].key == key)
            return &g_rec84[i];
    return 0;
}

/* uses a door switch as the first player; the key is at 0x44 of a record that is not known */
void sub_B8E90(void **record)
{
    KeyedProp *k = keyedFind(S32(*record, 0x44));
    sub_B8590(k, g_players->prop);
}

/* an action gets into a unit */
void sub_B8EE0(Action *action)
{
    KeyedProp *k = keyedFind(action->unk40);
    sub_B86A0(k, action->unk44);
}

/* a hit on a switch that is turned by it, Prop.onHit; with flag 0x200 only by a player's */
void sub_B8F40(Damage *hit)
{
    KeyedProp *k = hit->target->keyed;
    if (!(k->flags & 0x200) || (hit->attacker && hit->attacker->player) || (hit->weapon && hit->weapon->player)) {
        if (hit->type != 23)
            sub_B88D0(hit->target, hit->weapon);
    }
    if (k->flags & 0x20)
        sub_B89E0(hit);
}

/* makes a switch */
Prop *sub_B8FA0(SwitchSetup *setup)
{
    KeyedProp *k;
    Prop *p;
    if (dword_732D48 < 20) {
        k = &g_rec84[dword_732D48];
        p = propCreate(setup->model, &setup->pos, &setup->rot, 0, setup);
        p->name = setup->key;
        k->unk50 = setup->unk48;
        p->flags |= 5;
        sub_A5CE0(p, 0, sub_B88D0);
        p->keyed = k;
        k->prop = p;
        k->key = setup->key;
        if (setup->nodeId)
            k->node = sub_9CC40(setup->nodeId);
        else
            k->node = -1;
        k->mode = setup->mode;
        k->flags = setup->flags;
        k->callback = setup->callback;
        k->on = (setup->flags & 0x8000) != 0;
        k->user = 0;
        k->delay = 0.0f;
        k->target = setup->target;
        k->holdOn = setup->holdOn;
        k->holdOff = setup->holdOff;
        k->list = setup->list;
        p->useDistanceSq = setup->range;
        k->unk48 = setup->range;
        k->current = -1;
        dword_732D48++;
        sub_A5CE0(p, 3, sub_B8D60);
        sub_B8060(k);
        p->flags |= 0x400;
        if (k->flags & 4) {
            k->state = 0;
            p->unk032 = 2;
            if (k->flags & 0x1800)
                p->unk0D0 = TURN_LIMIT(k);
            else if (k->flags & 0x2000)
                p->unk0D0 = 0.05f;
        }
        if (k->flags & 8) {
            p->flags |= 0x10;
            sub_9E720(p, sub_B8F40);
        } else if (k->flags & 0x20) {
            p->health = 1.0f;
            p->flags |= 0x10;
            sub_9E720(p, sub_B89E0);
        }
        if (k->flags & 0x10) {
            k->state = 0;
            k->time = 0.0f;
            k->length = 0.0f;
            k->unk40 = p->unk1C0.y * -0.8f;
        }
        if (k->mode == 1)
            k->flags |= 0x40000;
        if (k->mode == 4 || (k->on && (k->flags & 0x20000)) || (!k->on && (k->flags & 0x10000))) {
            k->state = 0;
            k->time = 0.0f;
            k->length = 0.0f;
        }
        return p;
    }
    return 0;
}
