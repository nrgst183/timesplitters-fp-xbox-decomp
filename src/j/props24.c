/* props by name, second half (0x2400E0 - 0x240580); the first half is src/i/propname.c */
#include "j.h"
#include "level.h"
#include "actors.h"
#include "game.h"
#include "maths.h"
#include "scenes.h"




static __inline Prop *propFromHandle(unsigned int *handle)
{
    Prop *prop;
    if (!*handle)
        return 0;
    prop = &g_props[*handle >> 22];
    if (prop->id != *handle) {
        *handle = 0;
        return 0;
    }
    return prop;
}

/* first prop of a group */
Prop *propGroupFirst(int name)
{
    int i;
    for (i = 0; i < 150; i++)
        if (dword_75CE68[i].name == name)
            return propFromHandle(&dword_75CE68[i].first->prop);
    return 0;
}

/* number of props in a group */
int propGroupCount(int name)
{
    int count = 0;
    int i;
    PropGroup *g;
    GroupLink *l;
    for (i = 0; i < 150; i++) {
        g = &dword_75CE68[i];
        if (g->name == name) {
            for (l = g->first; l; l = l->next)
                count++;
            return count;
        }
    }
    return 0;
}

/* the prop of a group nearest to a place; alive: only those with health */
Prop *sub_240120(int name, Vec3 *pos, int alive)
{
    Prop *best = 0;
    float bestDist = 3.4028235e38f;
    int i;
    GroupLink *l;
    for (i = 0; i < 150; i++) {
        PropGroup *g = &dword_75CE68[i];
        if (g->name == name) {
            for (l = g->first; l; l = l->next) {
                Prop *p = propFromHandle(&l->prop);
                float x = pos->x - p->pos.x, y = pos->y - p->pos.y, z = pos->z - p->pos.z;
                float dist = (z * z) + (y * y) + (x * x);
                if (dist < bestDist && (!alive || p->health > 0.0f)) {
                    best = p;
                    bestDist = dist;
                }
            }
        }
    }
    return best;
}

/* a random prop of a group */
Prop *sub_2401F0(int name)
{
    int count = 0;
    PropGroup *g = 0;
    GroupLink *l;
    int i, n;
    for (i = 0; i < 150; i++) {
        if (dword_75CE68[i].name == name) {
            g = &dword_75CE68[i];
            for (l = g->first; l; l = l->next)
                count++;
        }
    }
    if (g && count) {
        n = syncRand() % count;
        i = 0;
        for (l = g->first; l; l = l->next) {
            if (i == n)
                return propFromHandle(&l->prop);
            i++;
        }
    }
    return 0;
}

void sub_240290(Prop *p)
{
    if (p)
        p->netId = dword_519750++;
}

int sub_240580(void)
{
    return dword_79094C == 24;
}
