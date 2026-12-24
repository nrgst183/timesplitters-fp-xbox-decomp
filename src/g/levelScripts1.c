#include "scripts.h"
#include "sound.h"
#include "physics.h"
#include "actors.h"
#include "effects.h"
#include "level.h"
#include "maths.h"
#include "weapons.h"

/* small level-specific functions, 0x1D1960 to 0x1EBF50, without those of scripts1D5.c, scripts1DD.c and scripts1DE.c */


extern EmitterDef dword_75AFF8, dword_75B290, dword_75B3E8;
extern ParticleDef dword_75B0C8, dword_75B180, dword_75B208;

void  sub_1D12D0(void);

void sub_1D1960(void)
{
    if (dword_7B0C7C->num == 0)
        sub_1D12D0();
}

/* the effects of the level: the names of what they are are unknown */
void sub_1D1970(void)
{
    emitterDefInit(&dword_75B3E8, 0, 0, 1, 1.0f, 850, 0, 1.0f);
    sub_111680(0, 0, 0x231F1900, 0.7f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(0.7f, 0.0f, 1.5f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 5.8f, 0.0f);
    particleDefInit(&dword_75B180, (int)&dword_75B3E8, 0, 1, 3.0f, 2.0f, 0.1f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(1.0f, 0.0f, 100.0f, 0.0f);
    sub_1114F0(1.0f, 0.0f);
    emitterDefInit(&dword_75B290, 0, 0, 1, 2.4f, 850, 0, 1.0f);
    sub_111680(0, 0, 0x231F1900, 1.0f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(1.0f, 0.0f, 2.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 5.8f, 0.0f);
    particleDefInit(&dword_75B208, (int)&dword_75B290, 0, 1, 5.0f, 5.0f, 0.065f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.2f, 0.0f, 500.0f, 0.0f);
    emitterDefInit(&dword_75AFF8, 0, 1, 1, 0.5f, 849, 0, 1.0f);
    sub_111680(0x00400000, 0x00400000, 0x183C1000, 1.0f, 0.0f, 0.0f, 0.0f);
    sub_1117F0(0.1f, 0.0f, 0.3f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 9.0f, 0.0f);
    particleDefInit(&dword_75B0C8, (int)&dword_75AFF8, 0, 0x801, 3.2f, 1.6f, 0.03f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.1f, 0.0f, 100.0f, 0.0f);
}

int sub_1EA780(Prop *prop, int event)
{
    switch (event) {
    case 6:
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);
        dword_7B0C7C->target = prop;
        return 0;
    case 3:
    case 5:
        dword_7B0C7C->target = 0;
        break;
    }
    return 0;
}

void sub_1EB2F0(void)
{
    Prop *prop = propFindByName('NUKE');

    if (prop)
        prop->mover->state = 0;
    else {
        dword_78ECE0.state = 0;
        dword_78ECE0.pos = 0.0f;
        dword_78ECE0.target = 0.0f;
        off_4FFB68[1].done = 1;
    }
}

/* seconds left until the silo is open; -100 when it is not counting */
float sub_1EB980(void)
{
    Mover *data;
    Prop *prop = propFindByName('NUKE');

    if (prop) {
        data = prop->mover;
        if (data->state == 0)
            return (1.2561371f - data->pos) * 10000.0f / dword_4E8CEC;
        if (data->state == 2)
            return ((1.0471976f - data->target) * 1999.9999f + 12561.371f) / dword_4E8CEC;
        if (data->state == 4)
            return 0.0f;
    }
    return -100.0f;
}

void sub_1EBF50(void)
{
    KeyedProp *spawn = sub_B7600('TRST');

    if (dword_7B0C7C)
        sub_B88D0(spawn->prop, dword_7B0C7C->prop);
    else
        sub_B88D0(spawn->prop, 0);
}
