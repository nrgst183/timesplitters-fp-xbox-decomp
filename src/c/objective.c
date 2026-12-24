#include <string.h>
#include "pool.h"
#include "weapons.h"
#include "actors.h"
#include "level.h"
#include "system.h"
#include "game.h"
#include "unit.h"
#include "propcalls.h"

/* 0xB2C90 - 0xB7950: more prop kinds, menu-like item tables */

void sub_B23C0(Prop *, void *), sub_B1650(Prop *), sub_B26C0(Prop *);
void sub_B2C90(void)
{
    propSetHandler(4, 0, sub_B23C0);
    propSetHandler(4, 2, sub_B1650);
    propSetHandler(4, 3, sub_B26C0);
}

void sub_B2D20(Prop *p)
{
    p->unk0C0 = 0;
    p->unk0C8 = 0;
    p->unk032 = 1;
}


void sub_B2D40(Prop *p)
{
    int i;
    int n = dword_732A10;
    for (i = 0; i < n; i++)
        if (dword_7B2E20[i] == p)
            dword_7B2E20[i] = 0;
}


void sub_B2D70(Prop *p, void *arg)
{
    if (p) {
        char *d = p->data;
        sub_379650((struct Emitter **)(d + 80));
        d += 60;
        if (sub_3520B0((Ragdoll **)d))
            sub_351F60((Ragdoll **)d);
        sub_B2D40(p);
    }
}

void sub_B2DB0(Prop *p, void *arg)
{
    if (p)
        p->unk208->unk208 = 0;
}

void sub_B2FA0(void)
{
    propSetHandler(0x1000, 1, sub_B2D70);
    propSetHandler(0x100000, 1, sub_B2DB0);
}

void sub_245990(Prop *, void *), sub_244580(Prop *, void *);
void sub_B3A00(void)
{
    propSetHandler(0x200, 0, sub_245990);
    propSetHandler(0x200, 1, sub_242F30);
    propSetHandler(0x200, 2, sub_244580);
    propSetHandler(0x200, 4, sub_246C90);
}

extern Pool unk_732D1C, unk_732D2C;
void *sub_B3AC0(void) { return poolAlloc(&unk_732D2C); }
void  sub_B3AD0(Unit *item) { poolFree(&unk_732D2C, item); }
void *sub_B3AF0(void) { return poolAlloc(&unk_732D1C); }
void  sub_B3B00(HeldGun *item) { poolFree(&unk_732D1C, item); }


/* empties the pools of units and their guns */
void sub_B3A50(void)
{
    dword_732D44 = 0;
    memset(dword_732D3C, 0, 32 * sizeof(Unit));
    memset(dword_732D40, 0, 32 * sizeof(HeldGun));
    poolReset(&unk_732D2C);
    poolReset(&unk_732D1C);
    poolInit(&unk_732D2C, sizeof(Unit), dword_732D3C, 32);
    poolInit(&unk_732D1C, sizeof(HeldGun), dword_732D40, 32);
}

void sub_B3BE0(void)
{
    dword_732D3C = memAlloc(15232, 1);
    dword_732D40 = memAlloc(9728, 1);
    sub_B3A50();
}

int sub_B3C60(Prop *p)
{
    char *d = p->data;
    int *o = *(int **)(d + 108);
    return (o[60] < 10 || o[61] < 10) && *(float *)(d + 452) <= 0.0f;
}

TypeDef *propGetTypeDef(Prop *p)
{
    int *d = p->data;
    if (d && (d[2] & 0x40) && d[3] >= 0 && d[3] < 25)
        return &g_typeDefs[d[3]];
    return 0;
}

TypeDef *getTypeDef(int type)
{
    if (type >= 0 && type < 25)
        return &g_typeDefs[type];
    return 0;
}

/* calls the function of the unit's type for one of its parts (?) */
int sub_B3CF0(Prop *p, int part, int mode, Vec3 *out)
{
    TypeDef *def = getTypeDef(p->unit->type);
    if (mode == 1 && def->unk20 >= 0)
        return def->fn(p, part, def->unk20, out);
    return def->fn(p, part, def->parts[part].part, out);
}

int sub_B3D60(int type, int b)
{
    switch (type) {
    case 54:
    case 55:
        return b ? 3426 : 3427;
    case 230:
        return b ? 1640 : -1;
    }
    return -1;
}

/* 20 records of 84 bytes, keyed by their first word */

void sub_B75E0(void)
{
    memset(g_rec84, 0, sizeof(g_rec84));
    dword_732D48 = 0;
}

KeyedProp *sub_B7600(int key)
{
    int i;
    for (i = 0; i < dword_732D48; i++)
        if (g_rec84[i].key == key)
            return &g_rec84[i];
    return 0;
}


/* NONMATCHING: our compiler aligns the loop, the original does not */
int orderNextTarget(KeyedProp *o, int *list)
{
    int id;
    do {
        int i = o->current + 1;
        o->current = i;
        id = list[i];
        if (id == -1) {
            o->current = -1;
            return -1;
        }
    } while (!propDataByName(id));
    return id;
}

void sub_B7670(KeyedProp *o)
{
    Unit *t = propDataByName(o->target);
    if (t->flags & 0x100)
        t->state = 1;
    else if (t->flags & 8)
        t->state = 2;
    if (t->flags & 1)
        t->flags = (t->flags & ~1) | 0x20;
}

int propGetTarget(Prop *p)
{
    KeyedProp *o = p->keyed;
    if (o->target > 0)
        return o->target;
    if (o->current == -1)
        return orderNextTarget(o, o->list);
    return o->list[o->current];
}
