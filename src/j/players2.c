/* the two player props of the versus and co-op modes, 0x274330 - 0x274620 */
#include <string.h>
#include "j.h"
#include "level.h"
#include "actors.h"
#include "paths.h"
#include "scenes.h"





#define NODE(p) dword_7A2BE0[p].prop->pickup->node
#define OTHER(p) ((p) == 1 ? 2 : 1)

int sub_274330(int player)
{
    return dword_7A2BE0[player].prop->pickup->flags & 4;
}

int sub_274350(int player)
{
    return dword_7A2BE0[OTHER(player)].prop->pickup->flags & 4;
}

int sub_274380(int player)
{
    return !(dword_7A2BE0[player].prop->flags & 0x80);
}

/* the same as sub_274380, for the team of a character. The original takes only the low byte of the flags here (0x2743B4), the sister the whole word;
   whether by a local, a cast or a helper is not known (found by a search) */
int sub_2743A0(Prop *p)
{
    unsigned char flags = dword_7A2BE0[p->chr->team].prop->flags;

    if (flags & 0x80)
        return 0;
    return 1;
}

int sub_2743D0(int player)
{
    Pickup *c = dword_7A2BE0[player].prop->pickup;
    return c->team == player && (c->flags & 1);
}

int sub_274400(int player)
{
    Pickup *c = dword_7A2BE0[player].prop->pickup;
    if ((c->node >= 8000 && c->node < 8350) || (c->node >= 8350 && c->node < 8370))
        return sub_9CC40(pathGetNode(c->node)->index);
    return c->node;
}

int sub_274450(int player)
{
    Pickup *c = dword_7A2BE0[OTHER(player)].prop->pickup;
    if ((c->node >= 8000 && c->node < 8350) || (c->node >= 8350 && c->node < 8370))
        return sub_9CC40(pathGetNode(c->node)->index);
    return c->node;
}

int sub_2744A0(int player)
{
    return dword_7A2BE0[player].prop->pickup->unk3C;
}

int sub_2744C0(int player)
{
    return dword_7A2BE0[OTHER(player)].prop->pickup->unk3C;
}

Prop *sub_2744E0(int player)
{
    return dword_7A2BE0[player].prop;
}

Prop *sub_2744F0(int player)
{
    return dword_7A2BE0[OTHER(player)].prop;
}

Prop *sub_274570(int player)
{
    return sub_274510(OTHER(player));
}

void sub_274620(void)
{
    memset(dword_74C3B8, 0, 0x100);
    dword_74C3B8[2] = -1;
    dword_74C3B8[6] = -1;
}
