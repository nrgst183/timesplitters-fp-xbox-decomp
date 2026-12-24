/* prop scripts, 0x202370 - 0x20E810 */
#include "i.h"
#include "weapons.h"
#include "actors.h"
#include "draw.h"
#include "level.h"
#include "maths.h"
#include "game.h"
#include "sound.h"



void sub_20B090(Prop *);
Prop *sub_20B130(Prop *, Vec3 *dir, Vec3 *pos, float speed);
void sub_37A9B0(int, int, int);

void sub_202370(Prop *prop)
{
    sub_A5CE0(prop, 3, sub_2022E0);
    prop->unk1A4 = 127;
}

int sub_208510(Prop *prop, int msg)
{
    switch (msg) {
    case 1: {
        Chr *chr = prop->chr;
        chr->unk094 = 8;
        chr->unk54C[0] = 0;
        sub_1BA220(chr, 3, 1000);
        break;
    }
    }
    return 0;
}

void sub_208A10(void)
{
    sub_45590(17);
}

void sub_208A20(void)
{
    KeyedProp *ref = sub_B7600('SEMM');
    if (ref)
        ref->prop->unk1D4 = 0;
}

int sub_208AC0(Damage *hit)
{
    return sub_227400(4) && !sub_2273C0(4);
}

void sub_209250(void)
{
    Prop *prop = propFindByName('INVS');

    if (prop)
        prop->flags &= ~1;
}

void sub_209270(Prop *prop)
{
    sub_25FA50(sub_25FA10(prop->setup->node), 1, dword_7B0C7C->prop);
}

void sub_209640(Prop *prop)
{
    actionStartByName('OBVS');
    sub_25FA50(sub_25FA10(prop->setup->node), 1, dword_7B0C7C->prop);
}

void sub_209E10(void)
{
    int i;
    for (i = 0; i < 2; i++)
        sub_18680(128, 128, &dword_75C088[i]);
}

void sub_209E40(void)
{
    int old = sub_1ED60(3);
    sub_19D70(1);
    sub_19650(0);
    sub_1EFB0(0, 0, 128, 128, 127);
    sub_1ED60(old);
}

void sub_209FC0(Prop *prop)
{
    sub_3708F0(prop, 0);
}

void sub_20AA00(Prop *prop, Prop *user)
{
    if (prop->modelNum == 0x506 && dword_7B0C7C && user == dword_7B0C7C->prop)
        return;
    prop->unk1D4 = !prop->unk1D4;
}

void sub_20B120(Damage *hit)
{
    sub_1711D0(hit, 0);
}

void sub_20B1E0(Prop *prop)
{
    sub_20B090(sub_20B130(prop, 0, 0, 0.0f));
}

void sub_20B3B0(Prop **p)
{
    p[0]->timer = 0.1f;
    sub_9E720(p[0], 0);
}

void sub_20BFB0(Prop *prop)
{
    if (prop->state > 0) {
        sub_20BC60(prop);
        prop->state--;
    }
}

void sub_20D380(void)
{
    Prop *prop = propFindByName('LKDL');
    if (prop)
        prop->obj->shownParts = 2;
}

void sub_20D3A0(void)
{
    sub_37A9B0(0, 0, 0);
}

void sub_20D7A0(Prop *prop)
{
    sub_153440(prop->obj->mtx, prop->unk0CC);
    prop->flags |= 0x200000;
}

static __inline float randomFloat(void)
{
    return (unsigned int)syncRand() * (1.0f / 4294967296.0f);
}

void sub_20E5B0(Prop *prop)
{
    float r = (unsigned int)syncRand() * (1.0f / 4294967296.0f);
    prop->unk0C8 = r * 10.0f + prop->unk0D0;
}

void sub_20E7F0(Prop *prop)
{
    prop->state = !prop->state;
}

void sub_20E810(void)
{
    propFindByName('XFKY')->obj->shownParts = 1;
}
