/* Characters and the path nodes they stand on; the lists of props attached to alarms. */
#include "level.h"
#include "actors.h"
#include "game.h"
#include "chrcalls.h"
#include "paths.h"

extern int dword_7B6680[], dword_7B67C0;        /* path links that can be closed */


/* does any view flagged 0x20 have the room in its list; `which` limits it to the first part (count at 0xE08) */
int sub_160A50(int room, int which)
{
    int i, j;
    for (i = 0; i < g_numViews; i++) {
        PlayerView *view = &g_views[i];
        if (view->flags & 0x20) {
            int n = which ? view->numRooms2 : view->numRooms;
            for (j = 0; j < n; j++)
                if (view->rooms[j] == room)
                    return 1;
        }
    }
    return 0;
}

/* close or open the listed path links (flag 0x20000) */
void sub_160B00(int enable)
{
    int i;
    if (enable) {
        for (i = 0; i < dword_7B67C0; i++)
            g_pathLinks[dword_7B6680[i]].flags &= ~0x20000;
    } else {
        for (i = 0; i < dword_7B67C0; i++)
            g_pathLinks[dword_7B6680[i]].flags |= 0x20000;
    }
}

/* node the character stands on; in story mode the pick-up node of its definition if that is the same one */
PathNode *sub_160B80(Chr *chr)
{
    PathNode *node = &g_pathNodes[chr->node];
    if (byte_7DE455 == 10 && chr->def) {
        PathNode *n = sub_9CCA0(chr->def->node);
        if (n && (n->flags & 0x800) && node->id == n->index)
            return n;
    }
    return node;
}

static __inline float lenSq3(float x, float y, float z)
{
    return (x * x) + (y * y) + (z * z);
}

/* is the character at the node; nodes 8000-8349 are tested by distance (0.45) */
int sub_160BD0(Chr *chr, int node)
{
    Prop *prop = chr->prop;
    if (node >= 8000 && node < 8350) {
        PathNode *n = pathGetNode(node);
        if (n && lenSq3(prop->pos.x - n->pos.x, prop->pos.y - n->pos.y, prop->pos.z - n->pos.z) <= 0.45f * 0.45f)
            return 1;
        return 0;
    }
    return chr->node == node;
}

/* the node of the character is within reach of its present position */
int sub_160C60(Prop *prop)
{
    Chr *chr = prop->chr;
    float dx, dz;
    if (chr->node < 0)
        return 0;
    if (g_pathNodes[chr->node].pos.y - prop->pos.y < dword_53A3C8[chr->type48].unk1C)
        return 0;
    dx = g_pathNodes[chr->node].pos.x - prop->pos.x;
    dz = g_pathNodes[chr->node].pos.z - prop->pos.z;
    if ((dz * dz) + (dx * dx) > dword_53A3C8[chr->type48].unk24)
        return 0;
    return 1;
}

static __inline int alarmFind(int alarm, Prop *prop)
{
    int i;
    for (i = 0; i < dword_7A2D80[alarm].count; i++)
        if (dword_7A2D80[alarm].props[i] == prop)
            return i;
    return -1;
}

/* take the prop out of the alarms in the mask */
void sub_160CF0(Prop *prop, int mask)
{
    int i;
    for (i = 0; i < 20; i++) {
        if (mask & (1 << i)) {
            int n = alarmFind(i, prop);
            if (n > -1) {
                dword_7A2D80[i].props[n] = dword_7A2D80[i].props[dword_7A2D80[i].count - 1];
                dword_7A2D80[i].count--;
            }
        }
    }
}

/* enter the character in the alarms of its definition */
void sub_160D60(Prop *prop)
{
    Chr *chr = prop->chr;
    int i;
    for (i = 0; i < 20; i++) {
        if (chr->def->alarms & (1 << i)) {
            if (dword_7A2D80[i].count >= 20)
                return;
            dword_7A2D80[i].props[dword_7A2D80[i].count] = prop;
            dword_7A2D80[i].count++;
        }
    }
}
