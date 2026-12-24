/* Choosing whom a character attacks. */
#include "actors.h"
#include "game.h"
#include "level.h"

#define SQ(x) ((x) * (x))


static __inline float lenSq3(float x, float y, float z)
{
    return (x * x) + (y * y) + (z * z);
}

static __inline float propDistSq(Prop *a, Prop *b)
{
    return lenSq3(a->pos.x - b->pos.x, a->pos.y - b->pos.y, a->pos.z - b->pos.z);
}

static __inline int isHostile(int a, int b)
{
    return sub_15BD00(a, b)->hostile;
}

/* Nearest of the listed characters; one that `chr` is hostile to comes first. `other` if there is none. */
static Prop *sub_1638F0(Chr *chr, int count, Chr **list, Prop *other)
{
    int hostile = -1, found = -1;
    float hostileDist = 3.4028235e38f, dist = 3.4028235e38f;
    int i;
    for (i = 0; i < count; i++) {
        Chr *c = list[i];
        if (!(c->flags24 & 8) && !(c->fx.flags & 4)) {
            if (isHostile(chr->index, c->index)) {
                float d = SQ(chr->prop->pos.x - c->prop->pos.x)
                          + (SQ(chr->prop->pos.y - c->prop->pos.y) + SQ(chr->prop->pos.z - c->prop->pos.z));
                if (i < g_numPlayers || chr->target == c->prop)
                    d *= 0.8f;
                if (d < hostileDist) {
                    hostileDist = d;
                    hostile = i;
                }
            } else if (hostile == -1) {
                float d = propDistSq(chr->prop, c->prop);
                if (i < g_numPlayers || chr->target == c->prop)
                    d *= 0.8f;
                if (d < dist) {
                    dist = d;
                    found = i;
                }
            }
        }
    }
    if (hostile != -1)
        return list[hostile]->prop;
    if (found != -1)
        return list[found]->prop;
    return other;
}

/* the players and the character found by sub_277FE0 */
Prop *sub_163A80(Prop *prop)
{
    Chr *chr = prop->chr;
    Chr *list[32];
    int i, n = 0;
    for (i = 0; i < g_numPlayers; i++)
        list[n++] = dword_7A3580[i];
    if (byte_7DE455 != 10 || g_numPlayers <= 1) {
        Chr *c = sub_277FE0();
        if (c)
            list[n++] = c;
    }
    return sub_1638F0(chr, n, list, g_players->prop);
}

Prop *sub_163AF0(Prop *prop)
{
    Chr *chr = prop->chr;
    Chr *list[32];
    int i, n = 0;
    for (i = 0; i < g_numPlayers; i++)
        list[n++] = dword_7A3580[i];
    return sub_1638F0(chr, n, list, g_players->prop);
}

/* the character with the type that the definition names (0x74) */
Prop *sub_163B40(Prop *prop)
{
    Chr *chr = prop->chr;
    int type = chr->def->target;
    Chr *list[32];
    int i, n = 0;
    if (type > -1) {
        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Chr *c = dword_7A3580[i];
            if (c->index != chr->index && c->type48 == type)
                list[n++] = c;
        }
        return sub_1638F0(chr, n, list, g_players->prop);
    }
    return g_players->prop;
}

Prop *sub_163BD0(Prop *prop)
{
    Chr *chr = prop->chr;
    int type = chr->def->target;
    Chr *list[32];
    int i, n = 0;
    if (type > -1) {
        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Chr *c = dword_7A3580[i];
            if (c->index != chr->index && c->def->type == type)
                list[n++] = c;
        }
        return sub_1638F0(chr, n, list, 0);
    }
    return 0;
}

/* the players and the team that the definition names (0x74) */
Prop *sub_163C50(Prop *prop)
{
    Chr *chr = prop->chr;
    int team = chr->def->target;
    Chr *list[32];
    int i, n = 0;
    if (team > -1) {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *c = dword_7A3580[i];
            if (c->index != chr->index && (i < g_numPlayers || c->def->team == team))
                list[n++] = c;
        }
        return sub_1638F0(chr, n, list, g_players->prop);
    }
    return g_players->prop;
}

Prop *sub_163CF0(Prop *prop)
{
    Chr *chr = prop->chr;
    int type = chr->def->target;
    Chr *list[32];
    int i, n = 0;
    if (type > -1) {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *c = dword_7A3580[i];
            if (c->index != chr->index && (i < g_numPlayers || c->def->type == type))
                list[n++] = c;
        }
        return sub_1638F0(chr, n, list, g_players->prop);
    }
    return g_players->prop;
}

Prop *sub_163D90(Prop *prop)
{
    Chr *chr = prop->chr;
    int team = chr->def->target;
    Chr *list[32];
    int i, n = 0;
    if (team > -1) {
        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Chr *c = dword_7A3580[i];
            if (c->index != chr->index && c->def->team == team)
                list[n++] = c;
        }
        return sub_1638F0(chr, n, list, 0);
    }
    return 0;
}

/* nearest hostile player or character of type 77 */
Prop *sub_163E10(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *found;
    float dist;
    int i;
    if (dword_772F80)
        return g_players->prop;
    found = g_players->prop;
    dist = 3.4028235e38f;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        if (c->index != chr->index && sub_15BD00(chr->index, c->index)->hostile
            && (chr->type48 == 77 || c->type48 == 77 || c->index < g_numPlayers)) {
            float d = propDistSq(c->prop, chr->prop);
            if (d < dist) {
                dist = d;
                found = c->prop;
            }
        }
    }
    return found;
}
