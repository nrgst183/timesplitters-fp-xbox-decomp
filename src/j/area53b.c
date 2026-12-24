/* 0x253140 - 0x2552C0 */
#include "j.h"
#include "actors.h"
#include "weapons.h"
#include "game.h"



void sub_253630(Damage *);

int sub_253140(void)
{
    int i;
    if (!sub_B0F90(sub_B2350('CPDR')))
        return 0;
    for (i = 0; i < g_numPlayers; i++)
        if (g_players[i].prop->health > 0.0f && g_players[i].unk1568 != 21)
            return 0;
    sub_227650(5, 3.0f);
    return 1;
}

void sub_2552C0(Prop *p, int *name)
{
    sub_9E720(p, sub_253630);
    p->flags |= 0x10;
    if (*name == 'TCV5')
        p->obj->shownParts |= 1;
    if (*name == 'TCV6')
        p->obj->shownParts |= 1;
    if (*name == 'TCV7')
        p->obj->shownParts |= 1;
}
