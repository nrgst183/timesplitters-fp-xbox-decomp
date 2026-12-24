/* 0x282300 - 0x283467, script of a character that belongs to one of the two power screens (ZPD4 and ZPD5): it works at its place, and its
   place is taken over by another character (ZMK1 and ZMK2) when it has shrunk away */
#include "k.h"
#include <math.h>
#include "weapons.h"
#include "effects.h"
#include "rooms.h"
#include "../j/chrscript.h"
#include "scenes.h"
#include "propcalls.h"
#include "worldcalls.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern Emitter *dword_78DA0C;           /* the beam(?) between the screen and the character */
extern Emitter *dword_78DA10;           /* around the character */

int  sub_11E5C0(ChrFx *f, Vec3 *out);
void sub_377730(int target, int other);
void sub_11D9B0(char *obj);

static __forceinline int chrHasTeam(Chr *chr, int team)
{
    return chr->def && chr->def->team == team;
}

static __forceinline void setState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

/* scale every part of the model */
static __forceinline void scaleParts(Prop *prop, float *matrix)
{
    int i;
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153650(&prop->obj->mtx[i * 16], matrix);
}

static __forceinline float length(float x, float y, float z)
{
    return (float)sqrt((x * x) + (y * y) + (z * z));
}

static __forceinline float distance(Vec3 *a, Vec3 *b)
{
    return length(a->x - b->x, a->y - b->y, a->z - b->z);
}

static __forceinline int isAtNode(Prop *prop, int node, int name)
{
    return node == sub_9CC40(name) && sub_15D500(prop, node);
}

void sub_282300(Prop *prop)
{
    Chr *chr = prop->chr;
    int first, second;
    float matrix[16];
    Vec3 from, to;
    scriptUpdate(chr);
    prop->health = 1.0f;
    first = 0;
    second = 0;
    if (chr->def && (chr->def->team == 'ZPD4' || chr->def->team == 'ZMK1'))
        first = 1;
    if (chr->def && (chr->def->team == 'ZPD5' || chr->def->team == 'ZMK2'))
        second = 1;
    if (!sub_15D500(prop, chr->unk684) && !modelIsPlaying(prop, 42))
        sub_5F460(prop, 42, 0.3f, 1.0f);
    sub_15F0D0(prop);
    switch (chr->state) {
    case 0:
        sub_5F460(prop, 37, 0.0f, 1.0f);
        scriptSetState(chr, 1);
        chr->unkAA0 = 0.0f;
        chr->unk9DCf = 0.0f;
        if (chrHasTeam(chr, 'ZPD4')) {
            SCRIPT_GO_TO(chr, sub_9CC40(1183));
            sub_A7070(prop, 1493);
            prop->flags |= 0x1000000;
        } else if (chrHasTeam(chr, 'ZPD5')) {
            SCRIPT_GO_TO(chr, sub_9CC40(1186));
            sub_A7070(prop, 1498);
        } else if (chrHasTeam(chr, 'ZMK1')) {
            SCRIPT_GO_TO(chr, sub_9CC40(1183));
            sub_A7070(prop, 1574);
            prop->flags &= ~0x61;
        } else if (chrHasTeam(chr, 'ZMK2')) {
            SCRIPT_GO_TO(chr, sub_9CC40(1186));
            sub_A7070(prop, 1574);
            prop->flags &= ~0x61;
        }
        sub_158F80(prop, g_players[0].prop, 0);
        goto done;
    case 1:
        if (prop->flags & 0x1000000) {
            if (!modelIsPlaying(prop, 274))
                sub_5F460(prop, 274, 0.33f, 1.0f);
        } else {
            if (!modelIsPlaying(prop, 37))
                sub_5F460(prop, 37, 0.33f, 1.0f);
        }
        sub_15CD00(prop);
        break;
    case 2:
        if (chr->unk9E0 * 5.0f > chr->unkB30) {
            if (first) {
                from.x = 24.38f;
                from.y = -33.1f;
                from.z = 85.87f;
            } else if (second) {
                from.x = 24.38f;
                from.y = -33.11f;
                from.z = 76.73f;
            }
            to.x = prop->pos.x - from.x;
            to.y = prop->pos.y - from.y;
            to.z = prop->pos.z - from.z;
            emitterSetPos(dword_78DA0C, &from);
            emitterSetRot(dword_78DA0C, &to);
            sub_10EB90(dword_78DA0C, 60.0f);
        } else
            emitterDisable(dword_78DA0C);
        if (first) {
            if (isAtNode(prop, chr->unk684, 1325)) {
                SCRIPT_GO_TO(chr, sub_9CC40(1433));
            } else if (isAtNode(prop, chr->unk684, 1433))
                SCRIPT_GO_TO(chr, sub_9CC40(1325));
        } else if (second) {
            if (isAtNode(prop, chr->unk684, 1435)) {
                SCRIPT_GO_TO(chr, sub_9CC40(1436));
            } else if (isAtNode(prop, chr->unk684, 1436))
                SCRIPT_GO_TO(chr, sub_9CC40(1435));
        }
        if (!modelIsPlaying(prop, 54))
            sub_5F460(prop, 54, 0.33f, 1.0f);
        sub_15CD00(prop);
        break;
    case 3:
        if (chr->unk684 == chr->node && chr->unk9E0 * 5.0f > chr->unkB30) {
            float size = (float)sqrt(distance(&prop->pos, &dword_7B0CC0->unk27C)) * 0.14285715f;
            int i;
            if (first) {
                from.x = 24.0f;
                from.y = -34.0f;
                from.z = 84.0f;
            } else if (second) {
                from.x = 24.0f;
                from.y = -33.11f;
                from.z = 76.73f;
            }
            for (i = 0; i < 5; i++) {
                if (sub_11E5C0(&chr->fx, &to)) {
                    sub_12B840(&from, &to, (1.0f / dword_4E8CEC) * 3.0f);
                    sub_12B940(1.0f);
                    casingSetScale(size);
                }
            }
            if (!modelIsPlaying(prop, 583))
                sub_5F460(prop, 583, 0.33f, 1.0f);
        }
        sub_15CD00(prop);
        break;
    case 6:
        if (chr->unk684 == chr->node) {
            chr->unk9DCf = MIN(chr->unkB30 * chr->unk9E0 * 0.2f + 1.0f, 2.0f);
            if (!modelIsPlaying(prop, 584))
                sub_5F460(prop, 584, 0.0f, 1.0f);
        }
        break;
    case 7:
        if (chr->unk684 == chr->node) {
            chr->unkAA0 = MIN(chr->unkB30 * chr->unk9E0 * 0.2f + 1.0f, 2.0f);
            if (!modelIsPlaying(prop, 584))
                sub_5F460(prop, 584, 0.0f, 1.0f);
        }
        break;
    case 8:
        if (chr->unk684 == chr->node) {
            chr->unk9DCf = MAX(chr->unk9DCf, 0.05f);
            sub_153600(matrix, 1.0f, 1.0f, chr->unk9DCf);
            scaleParts(prop, matrix);
        }
        break;
    case 4:
        if (chr->unk684 == chr->node) {
            if (!modelIsPlaying(prop, 2190))
                sub_5F460(prop, 2190, 0.3f, 1.0f);
            if (!chrHasTeam(chr, 'ZPD4') && !chrHasTeam(chr, 'ZPD5'))
                return;
            chr->unk9DCf = MAX(chr->unk9DCf, 0.6f);
            if (chr->unk9DCf <= 0.6f) {
                Prop *other = 0;
                Chr *otherChr;
                int name = -1;
                if (chr->def->team == 'ZPD4') {
                    other = sub_15BA10('ZMK1');
                    name = 'ZMK1';
                    sub_DA280(other->chr, sub_9CC40(1183), 1);
                }
                if (chrHasTeam(chr, 'ZPD5')) {
                    other = sub_15BA10('ZMK2');
                    name = 'ZMK2';
                    sub_DA280(other->chr, sub_9CC40(1186), 1);
                }
                otherChr = other->chr;
                prop->flags &= ~0x61;
                other->flags |= 0x61;
                if (prop->flags & 0x1000000)
                    other->flags |= 0x1000000;
                otherChr->unkB30 = chr->unkB30;
                otherChr->unk9E0 = chr->unk9E0;
                otherChr->unk9DCf = chr->unk9DCf;
                sub_377730(chr->def->team, name);
                other->pos.x = prop->pos.x;
                other->pos.y = prop->pos.y;
                other->pos.z = prop->pos.z;
                setState(otherChr, 4);
                setState(chr, 0);
            }
        }
        break;
    case 5:
        if (chr->unk684 == chr->node && chr->unk9DCf < 0.2f)
            prop->flags |= 0x1000000;
        break;
    case 9:
        if (chr->unk684 == chr->node) {
            chr->unk9DCf = MAX(chr->unk9DCf, 0.3f);
            chr->size = chr->unk9DCf;
        }
        break;
    case 10:
        if (chr->unk684 == chr->node) {
            prop->health = 0.0f;
            from.x = prop->centre.x + prop->pos.x;
            from.y = prop->centre.y + prop->pos.y;
            from.z = prop->centre.z + prop->pos.z;
            to.x = 0.0f;
            to.y = 1.0f;
            to.z = 0.0f;
            sub_EFBD0(45, 23, &from, &to, prop, prop, 0.0f, 1);
            chr->flags2C |= 0x100000;
            return;
        }
        break;
    }
done:
    if (chr->unk9DCf > 1.0f) {
        sub_153600(matrix, 1.0f, chr->unk9DCf, chr->unk9DCf);
        scaleParts(prop, matrix);
    }
    if (chr->unkAA0 > 1.0f) {
        sub_153600(matrix, chr->unkAA0, chr->unkAA0, chr->unkAA0);
        sub_153650(&prop->obj->mtx[prop->obj->bones->unk18 * 16], matrix);
        sub_153650(&prop->obj->mtx[prop->obj->bones->unk54 * 16], matrix);
    }
    if (chr->state != 6)
        chr->unk9DCf -= 0.005f;
    if (chr->state != 7)
        chr->unkAA0 -= 0.005f;
}

/* the first screen: ZPD4 works there, ZMK1 takes its place */
static __forceinline int atFirstScreen(Chr *chr)
{
    return chr->def && (chr->def->team == 'ZPD4' || chr->def->team == 'ZMK1');
}

/* the next thing it does (what, 0 to 8), for so many seconds; called by the texts of the scene, i/scripts210.c */
void sub_282FF0(Prop *prop, int what, float seconds)
{
    Chr *chr = prop->chr;
    switch (chr->state) {
    case 3:
        if (chr->unk9E0 <= 0.75f)
            sub_11D9B0((char *)prop);
        break;
    case 2:
        if (chr->unk9E0 <= 0.75f)
            sub_11D920(&chr->fx);
        if (atFirstScreen(chr)) {
            SCRIPT_GO_TO(chr, sub_9CC40(1183));
        } else {
            SCRIPT_GO_TO(chr, sub_9CC40(1186));
        }
        break;
    case 4:
    case 5:
        emitterDisable(dword_78DA10);
        break;
    case 6:
    case 7:
        if (chr->unk9E0 > 0.75f) {
            setState(chr, 10);
            return;
        }
        break;
    }
    switch (what) {
    case 0:
        setState(chr, 1);
        break;
    case 1:
        setState(chr, 2);
        if (atFirstScreen(chr)) {
            SCRIPT_GO_TO(chr, sub_9CC40(1325));
        } else {
            SCRIPT_GO_TO(chr, sub_9CC40(1435));
        }
        emitterEnable(dword_78DA0C);
        sub_1252C0(&chr->fx, 1.0f, 0);
        break;
    case 2:
        setState(chr, 3);
        sub_11D990((char *)prop, 3, 0);
        break;
    case 3:
        sub_5F460(prop, 584, 0.33f, 1.0f);
        setState(chr, 6);
        break;
    case 4:
        sub_5F460(prop, 584, 0.33f, 1.0f);
        setState(chr, 7);
        break;
    case 5: {
        Vec3 dir, pos;
        dir.x = 0.0f;
        dir.y = 1.0f;
        dir.z = 0.0f;
        pos.x = prop->pos.x;
        pos.y = prop->pos.y;
        pos.z = prop->pos.z;
        emitterSetPos(dword_78DA10, &pos);
        emitterSetRot(dword_78DA10, &dir);
        sub_10EB90(dword_78DA10, randomFloat() * 2.0f + 0.1f);
        emitterEnable(dword_78DA10);
        chr->unk9DCf = 1.0f;
        setState(chr, 4);
        break;
    }
    case 8: {
        Vec3 dir, pos;
        dir.x = 0.0f;
        dir.y = 1.0f;
        dir.z = 0.0f;
        pos.x = prop->pos.x;
        pos.y = prop->pos.y;
        pos.z = prop->pos.z;
        emitterSetPos(dword_78DA10, &pos);
        emitterSetRot(dword_78DA10, &dir);
        sub_10EB90(dword_78DA10, randomFloat() * 2.0f + 0.1f);
        emitterEnable(dword_78DA10);
        chr->unk9DCf = 1.0f;
        sub_5F460(prop, 584, 0.33f, 1.0f);
        setState(chr, 5);
        break;
    }
    case 6:
        chr->unk9DCf = 1.0f;
        setState(chr, 8);
        break;
    case 7:
        chr->unk9DCf = 1.0f;
        setState(chr, 9);
        break;
    }
    chr->unk9E0 = seconds;
    chr->unkB30 = 0.0f;
}
