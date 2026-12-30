/* 0x29FE20 - 0x2A0C79, scripts of characters that get into a vehicle and ride in it. Names are guesses. */
#include "../j/chrscript.h"
#include "effects.h"
#include "../e/vehicle.h"
#include "scenes.h"
#include "paths.h"
#include "spawn.h"
#include "maths.h"
#include "cpu.h"
#include "chrcalls.h"
#include "level.h"
#include "actors.h"
#include "worldcalls.h"

void sub_177F20(Prop *obj);
int  sub_177FB0(Prop *obj, int node);
int  sub_17A200(Prop *obj);
int  sub_17DFB0(Prop *obj, Prop *rider);
int  sub_17E010(Prop *obj, Prop *rider, int state, float speed);
float sub_172CD0(Prop *obj, float speed);
Vec3 *sub_1774A0(Prop *obj, int n, Vec3 *out);
int  sub_177530(Prop *obj, int seat, float radius);     /* path node to get in at, -1 none */

#define SQ(x) ((x) * (x))

/* is it the friend of the player, or one of two kinds of characters that go with it */
int sub_29FE20(Prop *prop)
{
    Chr *chr = prop->chr;
    if (byte_7DE455 != 10)
        return 0;
    if (sub_277FE0() == chr)
        return 1;
    if (!chr->def)
        return 0;
    if (chr->def->type == 'PARP' || chr->def->type == 'PARF')
        return 1;
    return 0;
}

/* chooses its target */
static void sub_29FE60(Prop *prop)
{
    Chr *chr = prop->chr;
    if (sub_29FE20(prop)) {
        switch (dword_79094C) {
        case 4:
            chr->target = sub_1E2890(chr->prop, 0, 2.0f);
            if (!chr->target)
                chr->target = sub_276F80(chr->prop, 0);
            break;
        case 5:
            if (!sub_17A0A0(chr))
                chr->target = sub_21BE30(prop);
            else {
                chr->target = sub_21BCA0(prop);
                if (!chr->target)
                    chr->target = sub_276F80(chr->prop, 0);
            }
            break;
        default:
            chr->target = sub_276F80(chr->prop, 0);
            break;
        }
    } else if (byte_7DE455 == 10)
        chr->target = sub_15A540(chr->prop, g_players[0].prop, 0);
    else
        sub_2B7750(chr->prop);
}

/* the prop of an id; clears an id that is out of date */
static __forceinline Prop *resolve(unsigned int *id)
{
    if (*id) {
        Prop *slot = &g_props[*id >> 22];
        if (slot->id == *id)
            return slot;
        *id = 0;
    }
    return 0;
}

static __forceinline Prop *findProp(unsigned int *id)
{
    Prop *slot;
    if (!*id)
        return 0;
    slot = &g_props[*id >> 22];
    if (slot->id != *id) {
        slot = 0;
        *id = 0;
    }
    return slot;
}

/* walk on, and aim at the target while it is in sight: a guess */
static __forceinline void walkArmed(Prop *prop, Chr *chr, int seen)
{
    if (chr->target && sub_161730(prop, &chr->target->pos, chr->unk9BC)) {
        if (seen)
            chr->flags28 = (chr->flags28 & ~0x40000) | 2;
    } else
        chr->flags28 |= 0x40000;
    sub_15B1B0(prop, 1);
    sub_1594E0(prop);
}

/* it goes to a vehicle and gets in. States: 0 find a seat, 1 on the way, 2 the last steps, 3 get in
   NONMATCHING: one place, 0x29FFF4: the original clears the vehicle itself when the id is out of date, ours the slot, which it copies then. The search for a seat as j/hostage2.c writes it. difftest INCOMPLETE x3 (none different, 55 to 68% executed); 100 made-up but valid records are the same */
void sub_29FF40(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    Prop *vehicle = findProp(&chr->unkC08);
    switch (chr->state) {
    case 0: {
        unsigned int id;
        if (vehicle || (vehicle = sub_17C6A0(&prop->pos, 15.0f)) != 0) {
            int kinds[6] = { 0, 4, 3, 1, 2, -1 };
            int i = -1, kind, seat = -1;
            do {
                int next;
                i++;
                next = 0;
                kind = kinds[i];
                do {
                    int number = next;
                    Seat *s = sub_172C80(vehicle, &next);
                    if (s->kind == kind && !resolve(&s->rider)) {
                        seat = number;
                        break;
                    }
                } while (next);
            } while (seat == -1 && i < 4 && kind >= 0);
            if (seat != -1) {
                int node = sub_177530(vehicle, seat, 0.85f);
                if (node < 0) {
                    chr->unkC0C = -1;
                    id = 0;
                } else {
                    chr->unkC0C = seat;
                    if (!(prop->room & 0xFFFF) && !(vehicle->room & 0xFFFF)) {
                        sub_17CF30(vehicle, prop, seat);
                        sub_17570(chr, 0x8000);
                    } else if (chr->node == node)
                        scriptSetState(chr, 2);
                    else {
                        scriptSetState(chr, 1);
                        chr->unk684 = node;
                        chr->unk9AC = 0;
                        chr->unk9A8 = 0;
                    }
                    id = vehicle->id;
                }
            } else
                id = 0;
        } else
            id = 0;
        chr->unkC08 = id;
        break;
    }
    case 1:
        if (byte_7DE455 == 10) {
            if (sub_29FE20(prop)) {
                chr->flags28 &= ~0x60000;
                sub_5C1C0(prop->obj, 1, 0.4f);
                sub_277E00(prop, g_players[0].prop->chr);
            } else
                walkArmed(prop, chr, seen);
        } else {
            if (chr->index == dword_7A3500)
                sub_2B4870(prop);
            walkArmed(prop, chr, seen);
        }
        if (chr->flags28 & 1) {
            scriptPutAside(chr);
            sub_17570(chr, 32);
            return;
        }
        sub_15CD00(prop);
        sub_15F0D0(prop);
        if (sub_15D500(prop, chr->unk684))
            scriptSetState(chr, 2);
        break;
    case 2:
        if (vehicle) {
            sub_1774A0(vehicle, chr->unkC0C, &chr->unk030);
            chr->unk030.y = sub_C3E60(&chr->unk030, 0.0f, 0.85f, 0, 0, 1);
        }
        if (byte_7DE455 == 10) {
            if (sub_29FE20(prop)) {
                chr->flags28 &= ~0x60000;
                sub_5C1C0(prop->obj, 1, 0.4f);
                sub_277E00(prop, g_players[0].prop->chr);
            } else
                walkArmed(prop, chr, seen);
        } else {
            if (chr->index == dword_7A3500)
                sub_2B4870(prop);
            walkArmed(prop, chr, seen);
        }
        if (chr->flags28 & 1) {
            scriptPutAside(chr);
            sub_17570(chr, 32);
            return;
        }
        sub_15CD00(prop);
        sub_15F0D0(prop);
        {
            Vec3 d;

            d.x = chr->unk030.x - prop->pos.x;
            d.y = chr->unk030.y - prop->pos.y;
            d.z = chr->unk030.z - prop->pos.z;
            if ((d.z * d.z + d.y * d.y) + d.x * d.x < 0.85f * 0.85f)
                scriptSetState(chr, 3);
        }
        break;
    case 3:
        if (vehicle) {
            if (sub_17DFB0(vehicle, prop))
                sub_17570(chr, 0x8000);
            else {
                if (sub_277FE0() == chr)
                    sub_17570(chr, 0x2000);
                else {
                    chr->target = 0;
                    sub_17570(chr, 4);
                }
                sub_15F0D0(prop);
            }
        }
        break;
    }
}

/* backwards from now on, for two seconds, if the way to the next node asks for it (guess) */
static __forceinline void chooseGear(Prop *prop, Chr *chr, Prop *vehicle, PathState *path)
{
    if (sub_177FB0(vehicle, sub_1596F0(prop, &path->walk.node, 0))) {
        path->flags |= 1;
        chr->unk9E0 = 2.0f;
    } else
        path->flags &= ~1;
}

/* a player sits in the driver's seat */
static __forceinline int playerDrives(Prop *vehicle)
{
    Prop *driver;
    return sub_179F70(vehicle, &driver) && driver->player;
}

/* it sits in a vehicle. States: 0 it gets in, 1 to 7 it drives (2 the first way, 3 the second, 4 along it, 5 out of a jam, 6 stop, 7 stands), 8 waits for the player,
   9 to 11 it rides along, 13 it gets out, 14 it is out */
void sub_2A0500(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *vehicle;
    PathState *path;
    float speed;
    int result;
    scriptUpdate(chr);
    sub_15D470(prop);
#define BOARD() \
        vehicle = objFromId(&chr->unkC08); \
        if (!vehicle) { \
            scriptSetState(chr, 14); \
            break; \
        } \
        path = sub_177920(vehicle)
    switch (chr->state) {
    case 0:
        BOARD();
        if (sub_17E010(vehicle, prop, chr->state, 0.0f) == 2) {
            switch (sub_17A0A0(chr)) {
            case 0:
                path->speedFactor = 8.0f;
                if (sub_29FE20(prop) && sub_17A200(vehicle) <= 1)
                    scriptSetState(chr, 8);
                else
                    scriptSetState(chr, 1);
                break;
            case 1:
            case 2:
                scriptSetState(chr, 11);
                break;
            case 3:
            case 4:
                scriptSetState(chr, 9);
                break;
            }
        }
        break;
    case 13:
        BOARD();
        if (sub_17E010(vehicle, prop, chr->state, 0.0f) == 2)
            scriptSetState(chr, 14);
        break;
    case 14:
        chr->node = sub_9BCF0(&prop->pos, 0.0f);
        prop->roomNum = pathGetNode(chr->node)->room;
        if (sub_277FE0() == chr)
            sub_17570(chr, 0x2000);
        else {
            chr->target = 0;
            sub_17570(chr, 4);
        }
        sub_15F0D0(prop);
        break;
    case 1:
        BOARD();
        if (sub_17E010(vehicle, prop, chr->state, 0.0f) == 2)
            scriptSetState(chr, 4);
        break;
    case 3:
        BOARD();
        if (sub_177E90(vehicle)) {
            sub_177F20(vehicle);
            path->flags |= 2;
            if (sub_17E010(vehicle, prop, chr->state, 0.0f) == 2)
                scriptSetState(chr, 4);
        } else
            scriptSetState(chr, 1);
        break;
    case 2:
        BOARD();
        path->flags &= ~2;
        if (sub_17E010(vehicle, prop, chr->state, 0.0f) == 2)
            scriptSetState(chr, 4);
        break;
    case 4:
        BOARD();
        sub_29FE60(prop);
        speed = path->flags & 1 ? -0.8f : 1.0f;
        speed *= path->speedFactor;
        speed = sub_172CD0(vehicle, speed);
        switch (sub_17E010(vehicle, prop, chr->state, speed)) {
        case 0:
            if (chr->unk9E0 > 0.0f && (path->flags & 1)) {
                float tick = 1.0f / dword_4E8CEC;
                chr->unk9E0 -= tick * dword_4E794C;
                if (chr->unk9E0 <= 0.0f)
                    chooseGear(prop, chr, vehicle, path);
            }
            break;
        case 1:
            chooseGear(prop, chr, vehicle, path);
            break;
        case 2:
            if (path->flags & 2)
                scriptSetState(chr, 2);
            else
                scriptSetState(chr, 6);
            break;
        case 5:
            scriptSetState(chr, 5);
            chr->unk9E0 = 2.0f;
            break;
        case 6:
            scriptSetState(chr, 3);
            break;
        case 10:
            chr->target = 0;
            break;
        }
        break;
    case 5:
        BOARD();
        speed = path->flags & 1 ? 0.8f : -0.8f;
        speed *= path->speedFactor;
        speed = sub_172CD0(vehicle, speed);
        switch (sub_17E010(vehicle, prop, chr->state, speed)) {
        case 2:
        case 5:
            scriptSetState(chr, 4);
            break;
        case 10:
            chr->target = 0;
            break;
        }
        break;
    case 7:
        BOARD();
        sub_29FE60(prop);
        sub_17E010(vehicle, prop, chr->state, 0.0f);
        break;
    case 8:
        BOARD();
        if (sub_17A200(vehicle) > 1)
            scriptSetState(chr, 1);
        break;
    case 6:
        BOARD();
        result = sub_17E010(vehicle, prop, chr->state, 1.0f);
        if (result == 2 || result == 5) {
            path->flags &= ~3;
            if (sub_177950(vehicle) & 0x10)
                scriptSetState(chr, 7);
            else
                scriptSetState(chr, 13);
        }
        break;
    case 9:
        BOARD();
        sub_29FE60(prop);
        sub_17E010(vehicle, prop, chr->state, 0.0f);
        if (chr->target)
            scriptSetState(chr, 10);
        else if (sub_29FE20(prop) && !(sub_177950(vehicle) & 0x10) && !playerDrives(vehicle))
            scriptSetState(chr, 13);
        break;
    case 10:
        BOARD();
        sub_29FE60(prop);
        switch (sub_17E010(vehicle, prop, chr->state, 0.0f)) {
        case 2:
        case 6:
        case 10:
            if (sub_277FE0() == chr && !(sub_177950(vehicle) & 0x10) && !playerDrives(vehicle))
                scriptSetState(chr, 13);
            else
                scriptSetState(chr, 9);
            break;
        case 5:
            if (!(sub_177950(vehicle) & 0x10))
                scriptSetState(chr, 13);
            break;
        }
        break;
    case 11:
        BOARD();
        sub_29FE60(prop);
        switch (sub_17E010(vehicle, prop, chr->state, 0.0f)) {
        case 2:
        case 4:
            if (!(sub_177950(vehicle) & 0x10))
                scriptSetState(chr, 13);
            break;
        case 10:
            chr->target = 0;
            break;
        }
        break;
    }
}
