/* Lists of level objects by kind, filled while the level loads. */
#include <string.h>
#include "level.h"
#include "actors.h"
#include "game.h"
#include "matchvars.h"


extern int dword_74C370;
extern Prop *dword_7A2C20[10];
extern int dword_7A2C48, dword_7A2880[30];


void sub_15C120(Prop *target)
{
    int i;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (chr && chr->target == target) {
            chr->target = 0;
            chr->flags2C &= ~0x80;
        }
    }
}

int sub_15C390(Prop *obj)
{
    Chr *chr = obj->chr;
    if (chr->flags2C & 4)
        return 0;
    chr->flags2C |= 4;
    chr->prop->flags &= ~0x61;
    if (chr->index >= g_numPlayers) {
        sub_15BCC0(chr->prop);
        return 1;
    }
    return 0;
}

int sub_1607D0(Prop *obj)
{
    Chr *chr = obj->chr;
    int i;
    for (i = 0; i < dword_74C394; i++)
        if (dword_7A2C60[i].prop->pickup->team == chr->team)
            return dword_7A2C60[i].name;
    return -1;
}

void sub_160820(Prop *obj, int name)
{
    if (dword_7A2BCC < 55) {
        dword_7A2960[dword_7A2BCC].name = name;
        dword_7A2960[dword_7A2BCC].prop = obj;
        dword_7A2BCC++;
    }
}

void sub_160850(Prop *obj)
{
    if (dword_7A36C8 < 5 && (obj->unit->flags & 0x40))
        dword_7A3560[dword_7A36C8++] = obj;
}

void sub_160880(Prop *obj)
{
    int i = 0;
    int removed = 0;
    Unit *unit = obj->unit;
    if (unit->flags & 0x40) {
        while (i < dword_7A36C8) {
            if (dword_7A3560[i] == obj) {
                removed++;
                dword_7A36C8--;
            }
            if (removed && removed + i < 5)
                dword_7A3560[i] = dword_7A3560[removed + i];
            i++;
        }
    }
}

void sub_1608E0(Prop *obj, int name)
{
    Pickup *pickup = obj->pickup;
    dword_7A2BE0[pickup->team].name = name;
    dword_7A2BE0[pickup->team].prop = obj;
}

void sub_160910(Prop *obj, int name)
{
    if (dword_74C398 < 20) {
        dword_7A3620[dword_74C398].name = name;
        dword_7A3620[dword_74C398].prop = obj;
        dword_74C398++;
    }
}

void sub_160940(Prop *obj, int name)
{
    if (dword_74C390 < 25) {
        dword_7A36E0[dword_74C390].name = name;
        dword_7A36E0[dword_74C390].prop = obj;
        dword_74C390++;
    }
}

void sub_160970(Prop *obj, int name)
{
    if (dword_74C394 < 20) {
        dword_7A2C60[dword_74C394].name = name;
        dword_7A2C60[dword_74C394].prop = obj;
        dword_74C394++;
    }
}

void sub_1609A0(int unused, Prop *obj)
{
    if (obj->kind == 0x2000) {
        int *data = obj->data;      /* the record of kind 0x2000 is not known */
        if (dword_74C370 < 10) {
            data[1] = sub_9BCF0(&obj->pos, 0.0f);
            dword_7A2C20[dword_74C370++] = obj;
        }
    }
}

void sub_1609F0(int value)
{
    dword_7A2880[dword_7A2C48] = value;
    if (dword_7A2C48 < 30)
        dword_7A2C48++;
}

void sub_160A10(int value)
{
    int i;
    int found = -1;
    for (i = 0; i < dword_7A2C48; i++)
        if (dword_7A2880[i] == value)
            found = i;
    if (found != -1) {
        dword_7A2880[found] = dword_7A2880[dword_7A2C48 - 1];
        dword_7A2C48--;
    }
}

NamedObj *sub_160AC0(int name)
{
    int i;
    for (i = 0; i < dword_74C394; i++)
        if (dword_7A2C60[i].name == name)
            return &dword_7A2C60[i];
    return 0;
}

int sub_160AF0(void)
{
    return dword_74C394;
}

/* undo sub_15C390 and put the character back in the list */
int sub_15C3D0(Prop *obj)
{
    Chr *chr = obj->chr;
    if (chr->flags2C & 4) {
        chr->flags2C &= ~4;
        chr->prop->flags |= 0x61;
        if (!(chr->flags28 & 0x80) && !(chr->flags10 & 0x4000000) && chr->index >= g_numPlayers) {
            dword_7A3580[dword_74C37C++] = chr->prop->chr;
            return 1;
        }
    }
    return 0;
}
