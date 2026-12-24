#include <string.h>
#include "actors.h"
#include "model.h"
#include "propcalls.h"

/* 0x9F5A0, 0x9F5E0 and 0xA2C00: a prop in the hands of another one whose model is exchanged.
   Prop.unk074 and Prop.unk0A4 are the two models a character may be shown with (a guess); Prop.obj is the one in use. */

#define BONE_PARTS(obj) ((obj)->bones->part)

/* hangs a prop on the same special part of the other model */
static void sub_9F5A0(ObjInst *from, ObjInst *to, Prop *p)
{
    int *part = BONE_PARTS(from);
    while (part <= &BONE_PARTS(from)[18]) {
        if (*part == p->node)
            break;
        part++;
    }
    p->node = BONE_PARTS(to)[part - BONE_PARTS(from)];
    p->parent = to;
}

/* changes over to the other model, with all animations as they are */
void sub_9F5E0(Prop *p)
{
    ObjInst *from = p->obj;
    ObjInst *to = (p->flags & 0x1000000) ? p->unk0A4 : p->unk074;
    Chr *chr;
    S32(to, 0x9C) = S32(from, 0x9C);
    S32(to, 0xA0) = S32(from, 0xA0);
    S32(to, 0xB8) = S32(from, 0xB8);
    S32(to, 0xBC) = S32(from, 0xBC);
    to->unk0C0 = from->unk0C0;
    to->unk0C4 = from->unk0C4;
    to->unk0C8 = from->unk0C8;
    to->unk0CC = from->unk0CC;
    to->unk0D0 = from->unk0D0;
    S32(to, 0x18C) = S32(from, 0x18C);
    S32(to, 0x190) = S32(from, 0x190);
    S32(to, 0x194) = S32(from, 0x194);
    to->blend = from->blend;
    S32(to, 0x19C) = S32(from, 0x19C);
    S32(to, 0x1A0) = S32(from, 0x1A0);
    to->slot[0] = from->slot[0];
    to->slot[1] = from->slot[1];
    to->unk034 = from->unk034;
    to->unk038 = from->unk038;
    to->unk03C = from->unk03C;
    to->unk054 = from->unk054;
    S32(to, 0x7E) = S32(from, 0x7E);
    to->unk1BC = from->unk1BC;
    to->unk1D4 = from->unk1D4;
    S8(to, 0x1F4) = S8(from, 0x1F4);
    S8(to, 0x1F5) = S8(from, 0x1F5);
    if (to->shownParts != from->shownParts) {
        to->shownParts = from->shownParts;
        to->prop->flags018 |= 0x80;
    }
    to->unk1F6 = from->unk1F6;
    to->unk1F8 = from->unk1F8;
    to->unk1F9 = from->unk1F9;
    to->unk1FA = from->unk1FA;
    to->unk087 = from->unk087;
    to->all1FB = from->all1FB;
    chr = p->chr;
    if (chr->gun[1].prop)
        sub_9F5A0(p->obj, to, chr->gun[1].prop);
    if (chr->gun[0].prop)
        sub_9F5A0(p->obj, to, chr->gun[0].prop);
    p->obj = to;
}

/* gives a prop to the one that carries it */
void sub_A2C00(Prop *p, ObjInst *obj, int part, int c, int d)
{
    ObjInst *other;
    p->unk032 = 3;
    p->flags = (p->flags & ~0x60) | 0x40000000;
    p->unk128 = d;
    p->roomNum = obj->prop->roomNum;
    p->unk130 = c;
    p->parent = obj->prop->unk074;
    p->node = part;
    other = obj->prop->unk0A4;
    if (obj->prop->obj == other)
        sub_9F5A0(obj, other, p);
}
