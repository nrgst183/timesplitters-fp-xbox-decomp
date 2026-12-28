#include <string.h>
#include <stdio.h>
#include <math.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "loadList.h"
#include "system.h"
#include "text.h"
#include "loading.h"
#include "pak.h"
#include "paths.h"
#include "maths.h"
#include "tileNodes.h"
#include "placedtile.h"
#include "mapcalls.h"
#include "matchvars.h"
#include "worldcalls.h"
#include "levelparts.h"

/* Path network used by the AI. Node numbers: below 8000 plain nodes, 8000-8349 pickup nodes,
   8350-8369 temporary nodes. */

typedef struct PathData { int numA, countB, unk08; Vec3 middle; int list[1]; } PathData;

/* a link that the search has reached, 16 bytes */
typedef struct PathOpen { short next, parent; short node, link; float cost, total; } PathOpen;

extern PathData **dword_7B6770;
extern int        dword_7B677C;
extern void      *dword_7B6774;
static PathOpen   word_70E178[1000], word_712058[1000];     /* the next variables follow behind them */
extern float      dword_4D9790[20];

PathLink *sub_9D5E0(int from, int to, int flags, int);

static __inline int isPickupNode(int num)
{
    return num >= 8000 && num < 8350;
}

/* a list of the search: two pools of 16-byte entries, linked by index and sorted by total */
static int   dword_70E170;                      /* first free entry of word_70E178, -1 none */
static int   dword_711FF8;                      /* entries used so far */
static int   dword_712040, dword_712048;        /* heads: done, open */
static int   dword_71204C;                      /* area to reach */
static int   dword_715EDC;                      /* node to reach */
static int   dword_712044, dword_715F20, dword_712050, dword_715ED8, dword_715F24;  /* the same for word_712058 */
static int   dword_4D9788 = 0x20;                 /* links with one of these flags are not used */
static int   dword_715F50;                      /* one-way links may be used the wrong way */
extern int   dword_7B6780, dword_7B6674, dword_7B6778, dword_7B65BC;
extern char  byte_712000[];
extern float dword_4DCB00;

#define SQ(x) ((x) * (x))
#define SUM_SQ(x, y, z) (SQ(x) + SQ(y) + SQ(z))
#define TO_FLOAT(x) ((float)(x))
#define LENGTH(x, y, z) TO_FLOAT(sqrt(SUM_SQ(x, y, z)))

static __forceinline float nodeDistance(PathNode *a, PathNode *b)
{
    float x = a->pos.x - b->pos.x;
    float y = a->pos.y - b->pos.y;
    float z = a->pos.z - b->pos.z;
    return LENGTH(x, y, z);
}

extern char dword_7B67A0[];                     /* by node: reached by sub_9A630 */

int  sub_AEBD0(int id);
int sub_56F70(void);
void debugNull();

static int dword_715F58;                        /* depth of sub_9C5F0 */

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

void sub_23FD10(int *count, int *nodes, int *kinds);

static __inline void clearTen(int *p)
{
    int i;
    for (i = 0; i < 10; i++)
        p[i] = 0;
}

static __inline int listFind(int *list, int n, int x)
{
    int i;
    for (i = 0; i < n; i++)
        if (x == list[i])
            return i;
    return -1;
}

/* a node in the first version of the level's file, 28 bytes: without a type. In the second version it is a PathNode */
typedef struct FileNode1 { int id, flags; short index, room; Vec3 pos; float heading; } FileNode1;
ASSERT_SIZE(FileNode1, 28);
typedef struct FileLink { int flags, a, b, unk0C[2]; } FileLink;        /* a and b: ids of nodes */
extern int dword_7B665C, dword_7B6670, dword_7B6668, dword_715F28;
void sub_9DC70(void);

static __forceinline float wrap360(float x)
{
    return x - TO_FLOAT(floor(x * 0.0027777778f)) * 360.0f;
}

#define PAIRS ((PathPair *)dword_7B6774)

/* some nodes of an AreaGroup, 48 bytes */
typedef struct GroupNodes {
    int   name;                 /* 0x00 */
    int   node[10];             /* 0x04 ids */
    int   unk2C;                /* 0x2C result of sub_9C820 */
} GroupNodes;
extern GroupNodes *dword_715F4C;
int sub_9C820(int group);

static __inline int nodeArea(PathNode *n)
{
    if (!(n->flags & 0x400800))
        return n->index;
    return sub_9CCA0(n->index)->index;
}


void sub_9A0F0(int count)
{
    dword_7B677C = 0;
    dword_7B6774 = memAlloc((count * 6 + 15) & ~15, 1);
}

void sub_9A140(void)
{
    g_pathNodes = memAlloc(2400 * sizeof(PathNode), 1);
    memset(g_pathNodes, 0, 2400 * sizeof(PathNode));
    g_pathLinks = memAlloc(4400 * sizeof(PathLink), 1);
    memset(g_pathLinks, 0, 4400 * sizeof(PathLink));
    if (byte_7DE455 != 10) {
        dword_715F3C = memAlloc(2400 * sizeof(NodeItems), 1);
        memset(dword_715F3C, 0, 2400 * sizeof(NodeItems));
    }
    if (dword_79094C == 100) {
        g_pathPickupNodes = memAlloc(1280 * sizeof(PathNode), 1);
        memset(g_pathPickupNodes, 0, 1280 * sizeof(PathNode));
    } else {
        g_pathPickupNodes = memAlloc(350 * sizeof(PathNode), 1);
        memset(g_pathPickupNodes, 0, 350 * sizeof(PathNode));
    }
    g_pathTempNodes = memAlloc(20 * sizeof(PathNode), 1);
    memset(g_pathTempNodes, 0, 20 * sizeof(PathNode));
    if (dword_79094C == 100) {
        dword_7B6664 = 0;
        g_numPathLinks = 0;
        dword_7B65C0 = 0;
        dword_7B6674 = 0;
        dword_7B6778 = 0;
        dword_7B65BC = 0;
        dword_7B6780 = 0;
        dword_7B666C = 0;
    } else {
        sprintf(byte_712000, "pad/data/level%d.raw", dword_79094C);
        sub_639E0(byte_712000, 0);
    }
}

void pathReset(void)
{
    if (!dword_6B7AA8) {
        g_pathNodes = 0;
        g_pathLinks = 0;
        g_pathPickupNodes = 0;
        g_pathTempNodes = 0;
    }
}

PathNode *pathFindPickupNode(int index)
{
    int i;
    PathNode *n;
    for (i = 0; i < dword_7B65C0; i++) {
        n = &g_pathPickupNodes[i];
        if (index == n->index)
            return n;
    }
    return 0;
}

/* the link between two nodes */
static PathLink *sub_9A2C0(int a, int b)
{
    int i;
    for (i = 0; i < g_numPathLinks; i++) {
        PathLink *l = &g_pathLinks[i];
        if ((l->nodeA == a && l->nodeB == b) || (l->nodeA == b && l->nodeB == a))
            return l;
    }
    return 0;
}

int pathNodeValid(PathNode *n)
{
    int ok = 0;
    if (n && (n->flags & 1)) {
        if (n->flags & 0x800) {
            if (n->id != -1 && n->id >= 9001)
                ok = 1;
        } else if (n->flags & 0x400000) {
            if (n->id == -2)
                ok = 1;
        } else {
            if (n->id != -1 && n->id >= 1001 && n->id < 9001)
                ok = 1;
        }
    }
    return ok;
}

int sub_9A390(int i, int **list)
{
    *list = &dword_7B6770[i]->list[dword_7B6770[i]->numA];
    return dword_7B6770[i]->countB;
}

/* number of the pick-up node with that id, or -1; the nodes are sorted */
int sub_9A3C0(int id)
{
    int hi = dword_7B65C0, lo = 0, i = hi >> 1, last = -1;
    while (i != last) {
        if (id < g_pathPickupNodes[i].id)
            hi = i;
        else if (id > g_pathPickupNodes[i].id)
            lo = i;
        else
            return i + 8000;
        last = i;
        i = lo + ((hi - lo) >> 1);
    }
    return -1;
}

PathNode *pathGetNode(int num)
{
    PathNode *n = num == -1 ? 0
        : isPickupNode(num) || (dword_79094C == 100 && num >= 8000 && num < 9280) ? &g_pathPickupNodes[num - 8000]
        : num >= 8350 && num < 8370 ? &g_pathTempNodes[num - 8350]
        : &g_pathNodes[num];
    return pathNodeValid(n) ? n : 0;
}

int sub_9A4C0(int num)
{
    if (num == -1)
        return -1;
    if (num >= 8350 && num < 8370)
        return -2;
    if (num >= 8000 && num < 8350)
        return g_pathPickupNodes[num - 8000].id;
    return g_pathNodes[num].id;
}

int pathGetNodeNum(PathNode *n)
{
    if (!pathNodeValid(n))
        return -1;
    if (n->flags & 0x400000)
        return (n - g_pathTempNodes) + 8350;
    if (n->flags & 0x800)
        return (n - g_pathPickupNodes) + 8000;
    return n - g_pathNodes;
}

void pathEnableLink(int link) { g_pathLinks[link].flags |= 0x10000; }

void pathDisableLink(int link)
{
    if (link >= 0)
        g_pathLinks[link].flags &= ~0x10000;
}

static void sub_9A5B0(int a, int b)
{
    PathNode *na = pathGetNode(a), *nb = pathGetNode(b);
    if (na && nb && (na->flags & 1) && (nb->flags & 1)) {
        PathLink *l = &g_pathLinks[g_numPathLinks++];
        l->flags = 0x10010;
        l->nodeA = a;
        l->nodeB = b;
        l->unk0C = 0.1f;
        l->unk10 = 0.0f;
        if (na->index == nb->index)
            dword_7B6778++;
        else
            dword_7B65BC++;
    }
}

/* marks all nodes of an area that can be reached from one */
void sub_9A630(int node, int first, int last, PathNode *nodes, int firstLink, int lastLink, PathLink *links)
{
    int i;
    if (dword_7B67A0[node - first])
        return;
    dword_7B67A0[node - first] = 1;
    for (i = firstLink; i < lastLink; i++) {
        PathLink *l = &links[i];
        if ((l->flags & 0x10000) && !(l->flags & 2)) {
            if (l->nodeA == node && nodes[l->nodeB].index == nodes[node].index && l->nodeB <= last && l->nodeB >= first
                && !dword_7B67A0[l->nodeB - first])
                sub_9A630(l->nodeB, first, last, nodes, firstLink, lastLink, links);
            if (l->nodeB == node && nodes[l->nodeA].index == nodes[node].index && l->nodeA <= last && l->nodeA >= first
                && !dword_7B67A0[l->nodeA - first])
                sub_9A630(l->nodeA, first, last, nodes, firstLink, lastLink, links);
        }
    }
}

/* first usable node of an area among the newest ones of the level, or -1 */
static __inline int firstNode(int area, int count)
{
    int i;

    for (i = 0; i < count; i++)
        if (g_pathNodes[dword_7B6664 + i].index == area && (g_pathNodes[dword_7B6664 + i].flags & 1))
            return dword_7B6664 + i;
    return -1;
}


/* degrees of a node on a mirrored tile, after the quarters the tile is turned */
#define TURN_BACK(heading, turn) { \
    if ((turn) == 1) \
        (heading) -= 90.0f; \
    else if ((turn) == 2) \
        (heading) -= 180.0f; \
    else if ((turn) == 3) \
        (heading) -= 270.0f; \
    if ((heading) < 0.0f) \
        (heading) += 360.0f; \
}

/* adds the nodes, links and pickup nodes of a tile to those of the level. What stands on the tile takes nodes out or gives them an area of their own; areas that
   fall apart by it get new numbers. The same steps as in sub_2FA150 (src/l/mapFind.c) */
void sub_9A7A0(TileNodes *file, Mtx *matrix, PlacedTile *tile)
{
    int joined = sub_331A20(tile->type, tile->open);
    int closed = joined && sub_331920(tile->type, tile->open);
    int numNodes, numLinks, numPickups, areas, i, j;
    PathNode *fromNode, *fromPickup;
    PathLink *fromLink;

    if (!sub_331970(tile->type) && !joined)
        return;
    numNodes = file->numNodes;
    numLinks = file->numLinks;
    fromNode = file->node;
    fromLink = (PathLink *)&fromNode[numNodes];
    numPickups = *(int *)&fromLink[numLinks];
    areas = 1;
    for (i = 0; i < numNodes; i++)
        if (fromNode[i].index + 1 > areas)
            areas = fromNode[i].index + 1;
    if (sub_331970(tile->type)) {
        numNodes = sub_331990(tile->open);
        if (numNodes == 1)
            numLinks = 0;
        else if (numNodes == 4)
            numLinks--;
    }
    for (i = 0; i < numNodes; i++) {
        int n = dword_7B6664 + i;
        g_pathNodes[n].id = n + 1001;
        g_pathNodes[n].flags = fromNode[i].flags;
        g_pathNodes[n].index = fromNode[i].index + dword_7B666C;
        g_pathNodes[n].pos.x = fromNode[i].pos.x;
        g_pathNodes[n].pos.y = fromNode[i].pos.y;
        g_pathNodes[n].pos.z = fromNode[i].pos.z;
        g_pathNodes[n].heading = fromNode[i].heading;
        if (closed && !(g_pathNodes[n].flags & 0x40))
            g_pathNodes[n].flags &= ~1;
        TURN_BACK(g_pathNodes[n].heading, tile->turn)
        matTransformPoint(matrix, &g_pathNodes[n].pos);
        for (j = 0; j < tile->numBlocked; j++)
            if (tile->blocked[j] == g_pathNodes[n].id)
                g_pathNodes[n].flags &= ~1;
        for (j = 0; j < tile->numTaken; j++)
            if (tile->taken[j] == g_pathNodes[n].id)
                g_pathNodes[n].index = dword_7B666C + areas++;
        if (g_pathNodes[n].flags & 1)
            dword_7B6674++;
    }
    for (i = 0; i < numLinks; i++) {
        PathLink *link = &g_pathLinks[g_numPathLinks + i];
        PathNode *a = 0, *b = 0;
        link->flags = fromLink[i].flags | 0x10000;
        link->unk0C = fromLink[i].unk0C;
        link->nodeA = -1;
        link->nodeB = -1;
        for (j = 0; j < numNodes; j++) {
            if (fromNode[j].id == fromLink[i].nodeA)
                link->nodeA = dword_7B6664 + j;
            else if (fromNode[j].id == fromLink[i].nodeB)
                link->nodeB = dword_7B6664 + j;
        }
        if (link->nodeA == -1 || link->nodeB == -1) {
            link->flags &= ~0x10000;
        } else {
            a = &g_pathNodes[link->nodeA];
            b = &g_pathNodes[link->nodeB];
            if (!(a->flags & 1) || !(b->flags & 1))
                link->flags &= ~0x10000;
        }
        if (sub_331970(tile->type) && (link->flags & 2)) {
            if ((tile->open & 0x8000000) && !(tile->open & 0x1000000))
                link->flags &= ~0x10000;
            else if ((tile->open & 0x1000000) && !(tile->open & 0x8000000))
                link->flags &= ~2;
            else if ((tile->open & 0x8000000) && (tile->open & 0x1000000)
                    && (fromLink[i].nodeB == 1004 || fromLink[i].nodeA == 1004))
                link->flags &= ~0x10000;
        }
        if (link->flags & 0x10000) {
            if (a->index == b->index)
                dword_7B6778++;
            else
                dword_7B65BC++;
        }
    }
    if (numPickups) {
        /* numLinks may be less than in the file by now: then this is not where the pickup nodes begin (as in the original) */
        fromPickup = (PathNode *)((int *)&fromLink[numLinks] + 1);
        for (i = 0; i < numPickups; i++) {
            PathNode *node = &g_pathPickupNodes[dword_7B65C0 + i];
            PathNode *near;
            node->id = dword_7B65C0 + i + 9001;
            node->flags = fromPickup[i].flags;
            node->index = fromPickup[i].index + dword_7B6664;
            node->pos.x = fromPickup[i].pos.x;
            node->pos.y = fromPickup[i].pos.y;
            node->pos.z = fromPickup[i].pos.z;
            node->heading = fromPickup[i].heading;
            near = &g_pathNodes[node->index - 1001];
            if (closed && !(node->flags & 0x40))
                node->flags &= ~1;
            TURN_BACK(node->heading, tile->turn)
            node->type = fromPickup[i].type;
            matTransformPoint(matrix, &node->pos);
            if (!(near->flags & 1))
                node->flags &= ~1;
            if (node->flags & 1) {
                dword_7B6780++;
                near->flags |= 0x200;
            }
            debugNull(node);
        }
    }
    if (tile->numBlocked + tile->numTaken > 0) {
        for (i = 0; i < areas; i++) {
            int found = 0;
            int start = firstNode(dword_7B666C + i, numNodes);
            if (start >= 0) {
                memset(dword_7B67A0, 0, 32);
                sub_9A630(start, dword_7B6664, dword_7B6664 + numNodes, g_pathNodes, g_numPathLinks, g_numPathLinks + numLinks, g_pathLinks);
                for (j = 0; j < numNodes; j++) {
                    if (!dword_7B67A0[j] && g_pathNodes[dword_7B6664 + j].index == dword_7B666C + i && (g_pathNodes[dword_7B6664 + j].flags & 1)) {
                        if (!found)
                            areas++;
                        found = 1;
                        g_pathNodes[dword_7B6664 + j].index = dword_7B666C + areas - 1;
                    }
                }
            }
        }
    }
    for (i = 0; i < tile->numPairs; i++) {
        int known = 0;
        for (j = 0; j < dword_7B677C && !known; j++)
            if (PAIRS[j].a == tile->pairs[i].b && PAIRS[j].b == tile->pairs[i].a)
                known = 1;
        if (!known) {
            PAIRS[dword_7B677C].a = tile->pairs[i].a;
            PAIRS[dword_7B677C].b = tile->pairs[i].b;
            PAIRS[dword_7B677C].flags = tile->pairs[i].flags;
            dword_7B677C++;
        }
    }
    dword_7B6664 += numNodes;
    g_numPathLinks += numLinks;
    dword_7B666C += areas;
    dword_7B65C0 += numPickups;
}

/* two nodes change places */
void sub_9A750(PathNode *a, PathNode *b)
{
    if (!(a->flags & 0x1000) && !(b->flags & 0x1000)) {
        float x = a->pos.x, y = a->pos.y, z = a->pos.z;
        a->pos.x = b->pos.x;
        a->pos.y = b->pos.y;
        a->pos.z = b->pos.z;
        b->pos.x = x;
        b->pos.y = y;
        b->pos.z = z;
    }
}

/* finds the room of every node */
void sub_9AF90(void)
{
    int i;
    for (i = 0; i < dword_7B6664; i++) {
        if ((g_pathNodes[i].flags & 1) && !sub_AEBD0(g_pathNodes[i].id)) {
            g_pathNodes[i].room = sub_C3C50(&g_pathNodes[i].pos, 1.25f, 0.1f);
            if (g_pathNodes[i].room > 0 && (dword_79094C != 100 || (g_pathNodes[i].flags & 0x2000)))
                g_pathNodes[i].pos.y = dword_4DCB00 + 0.01f;
        }
    }
    for (i = 0; i < dword_7B65C0; i++)
        if (g_pathPickupNodes[i].flags & 1)
            g_pathPickupNodes[i].room = sub_C3C50(&g_pathPickupNodes[i].pos, 1.25f, 0.0f);
}

/* puts a new entry in its place in the open list */
static void sub_9B090(short parent, short node, short link, float cost, float total)
{
    int at = dword_712048;
    int i = dword_70E170;
    PathOpen *n, *o;
    if (i >= 0) {
        n = &word_70E178[i];
        dword_70E170 = n->next;
    } else {
        i = dword_711FF8++;
        n = &word_70E178[i];
    }
    if (at < 0) {
        dword_712048 = i;
        n->next = -1;
    } else {
        o = &word_70E178[at];
        if (o->total > total) {
            dword_712048 = i;
            n->next = at;
        } else {
            int done = 0;
            while (!done) {
                PathOpen *last = o;
                at = o->next;
                if (at < 0) {
                    o->next = i;
                    done = 1;
                } else {
                    o = &word_70E178[at];
                    if (o->total > total) {
                        last->next = i;
                        done = 1;
                    }
                }
            }
            n->next = at;
        }
    }
    n->parent = parent;
    n->node = node;
    n->link = link;
    n->cost = cost;
    n->total = total;
}

int sub_9B160(int *head, int link)
{
    int i = *head;
    while (i >= 0) {
        if (word_70E178[i].link == link)
            return i;
        i = word_70E178[i].next;
    }
    return -1;
}

/* the link of the first open entry that ends in an area, or -1 */
int sub_9B190(int *head, int area)
{
    int i = *head;
    while (i >= 0) {
        if (g_pathNodes[word_70E178[i].node].index == area) {
            dword_715F48 = word_70E178[i].total;
            return word_70E178[i].link;
        }
        i = word_70E178[i].next;
    }
    return -1;
}

/* takes entry i out of the list and puts it in front of the free ones */
static void sub_9B200(int *head, int i)
{
    if (*head == i)
        *head = word_70E178[*head].next;
    else {
        int at = *head, found = 0;
        while (at >= 0 && !found) {
            if (word_70E178[at].next == i) {
                word_70E178[at].next = word_70E178[i].next;
                found = 1;
            } else
                at = word_70E178[at].next;
        }
    }
    word_70E178[i].next = dword_70E170;
    dword_70E170 = i;
}

/* the length of a link between areas as the search counts it */
static float sub_9B270(PathLink *l)
{
    float length;
    if (l->flags & 0x20000)
        return 500000.0f;
    length = nodeDistance(&g_pathNodes[l->nodeB], &g_pathNodes[l->nodeA]) * l->unk0C * l->unk0C;
    if (l->flags & 0x40)
        length *= 3.0f;
    return length;
}

/* Opens the links that lead out of the area of a node; the link that reaches the area wanted, or -1 */
static int sub_9B2F0(int from, short parent, float cost)
{
    PathNode *start = &g_pathNodes[from];
    int area = start->index;
    PathData *d = dword_7B6770[area];
    int *list = &d->list[d->numA], n = d->countB;
    int i;
    for (i = 0; i < n; i++) {
        int link = list[i], node, own, open;
        PathLink *l = &g_pathLinks[link];
        float reached, total;
        if (!(l->flags & 0x10000) || (l->flags & dword_4D9788))
            continue;
        node = l->nodeA;
        if (g_pathNodes[node].index == area) {
            own = node;
            node = l->nodeB;
        } else {
            if ((l->flags & 2) && !dword_715F50)
                continue;
            own = l->nodeB;
        }
        reached = nodeDistance(&g_pathNodes[own], &g_pathNodes[from]) + sub_9B270(l) + cost;
        total = nodeDistance(&g_pathNodes[dword_715EDC], &g_pathNodes[node]) * l->unk0C + reached;
        open = sub_9B160(&dword_712048, link);
        if (open < 0) {
            int done = sub_9B160(&dword_712040, link);
            if (done >= 0) {
                if (word_70E178[done].total > total && word_70E178[done].node == node) {
                    sub_9B200(&dword_712040, done);
                    sub_9B090(parent, node, link, reached, total);
                }
            } else
                sub_9B090(parent, node, link, reached, total);
        } else if (word_70E178[open].total > total) {
            sub_9B200(&dword_712048, open);
            sub_9B090(parent, node, link, reached, total);
        }
    }
    return sub_9B190(&dword_712048, dword_71204C);
}

/* finds a way between two areas; writes its links, the last first, and returns their number */
int sub_9B540(int from, int to, short *out, int max)
{
    int at = -1, n = 0, link;
    dword_712048 = -1;
    dword_712040 = -1;
    dword_70E170 = -1;
    dword_711FF8 = 0;
    dword_715EDC = to;
    dword_71204C = g_pathNodes[to].index;
    link = sub_9B2F0(from, -1, 0.0f);
    if (dword_712048 < 0)
        return 0;
    while (link < 0) {
        PathOpen *o;
        at = dword_712048;
        o = &word_70E178[at];
        dword_712048 = word_70E178[at].next;
        o->next = dword_712040;
        dword_712040 = at;
        link = sub_9B2F0(o->node, at, o->cost);
        if (dword_712048 < 0)
            return 0;
    }
    if (max > 0) {
        out[0] = link;
        n = 1;
        max--;
    }
    while (at >= 0 && max > 0) {
        out[n] = word_70E178[at].link;
        at = word_70E178[at].parent;
        n++;
        max--;
    }
    return n;
}

/* the same, up to a length */
int sub_9B630(int from, int to, short *out, int max, float limit)
{
    int at = -1, n = 0, link;
    dword_712048 = -1;
    dword_712040 = -1;
    dword_70E170 = -1;
    dword_711FF8 = 0;
    dword_715EDC = to;
    dword_71204C = g_pathNodes[to].index;
    link = sub_9B2F0(from, -1, 0.0f);
    if (dword_712048 < 0)
        return 0;
    while (link < 0) {
        PathOpen *o;
        at = dword_712048;
        o = &word_70E178[at];
        dword_712048 = word_70E178[at].next;
        o->next = dword_712040;
        dword_712040 = at;
        if (o->cost > limit)
            return 0;
        link = sub_9B2F0(o->node, at, o->cost);
        if (dword_712048 < 0)
            return 0;
    }
    if (max > 0) {
        out[0] = link;
        n = 1;
        max--;
    }
    while (at >= 0 && max > 0) {
        out[n] = word_70E178[at].link;
        at = word_70E178[at].parent;
        n++;
        max--;
    }
    return n;
}

static void sub_9B730(short parent, short node, short link, float cost, float total)
{
    int at = dword_715ED8;
    int i = dword_712044;
    PathOpen *n, *o;
    if (i >= 0) {
        n = &word_712058[i];
        dword_712044 = n->next;
    } else {
        i = dword_715F20++;
        n = &word_712058[i];
    }
    if (at < 0) {
        dword_715ED8 = i;
        n->next = -1;
    } else {
        o = &word_712058[at];
        if (o->total > total) {
            dword_715ED8 = i;
            n->next = at;
        } else {
            int done = 0;
            while (!done) {
                PathOpen *last = o;
                at = o->next;
                if (at < 0) {
                    o->next = i;
                    done = 1;
                } else {
                    o = &word_712058[at];
                    if (o->total > total) {
                        last->next = i;
                        done = 1;
                    }
                }
            }
            n->next = at;
        }
    }
    n->parent = parent;
    n->node = node;
    n->link = link;
    n->cost = cost;
    n->total = total;
}

int sub_9B800(int *head, int link)
{
    int i = *head;
    while (i >= 0) {
        if (word_712058[i].link == link)
            return i;
        i = word_712058[i].next;
    }
    return -1;
}

static void sub_9B830(int *head, int i)
{
    if (*head == i)
        *head = word_712058[*head].next;
    else {
        int at = *head, found = 0;
        while (at >= 0 && !found) {
            if (word_712058[at].next == i) {
                word_712058[at].next = word_712058[i].next;
                found = 1;
            } else
                at = word_712058[at].next;
        }
    }
    word_712058[i].next = dword_712044;
    dword_712044 = i;
}

static float sub_9B8A0(PathLink *l)
{
    if (l->flags & 0x20000)
        return 50000.0f;
    return nodeDistance(&g_pathNodes[l->nodeB], &g_pathNodes[l->nodeA]) * l->unk0C;
}

/* NONMATCHING: a scratch register and with it which of the three calls of sub_9B730 are merged. Differential test: INCOMPLETE, no difference found.
   Opens the links of a node inside its area; the link that reaches the node wanted, or -1 */
static int sub_9B900(short parent, int from, float cost)
{
    PathData *d = dword_7B6770[g_pathNodes[from].index];
    int *list = &d->list[d->numA + d->countB], n = d->unk08;
    int i;
    for (i = 0; i < n; i++) {
        int link = list[i], node, open;
        PathLink *l = &g_pathLinks[link];
        float reached, total;
        if (!(l->flags & 0x10000) || (l->flags & dword_4D9788))
            continue;
        node = l->nodeA;
        if (node == from)
            node = l->nodeB;
        else if (l->nodeB != from || (l->flags & 2) || dword_715F50)
            continue;
        if (node == dword_715F24)
            return link;
        reached = sub_9B8A0(l) + cost;
        total = nodeDistance(&g_pathNodes[dword_715F24], &g_pathNodes[node]) + reached;
        open = sub_9B800(&dword_715ED8, link);
        if (open < 0) {
            int done = sub_9B800(&dword_712050, link);
            if (done >= 0) {
                if (word_712058[done].total > total && word_712058[done].node == node) {
                    sub_9B830(&dword_712050, done);
                    sub_9B730(parent, node, link, reached, total);
                }
            } else
                sub_9B730(parent, node, link, reached, total);
        } else if (word_712058[open].total > total) {
            sub_9B830(&dword_715ED8, open);
            sub_9B730(parent, node, link, reached, total);
        }
    }
    return -1;
}

/* finds a way between two nodes of an area; writes its links, the last first, and returns their number */
int sub_9BAE0(int from, int to, short *out, int max)
{
    PathOpen *o = 0;
    int at = -1, n = 0, link;
    dword_715ED8 = -1;
    dword_712050 = -1;
    dword_712044 = -1;
    dword_715F20 = 0;
    dword_715F24 = to;
    link = sub_9B900(-1, from, 0.0f);
    while (link < 0) {
        at = dword_715ED8;
        dword_715ED8 = word_712058[at].next;
        o = &word_712058[at];
        o->next = dword_712050;
        dword_712050 = at;
        link = sub_9B900(at, o->node, o->cost);
    }
    if (max > 0) {
        out[0] = link;
        n = 1;
        max--;
    }
    while (at >= 0 && max > 0) {
        out[n] = word_712058[at].link;
        at = word_712058[at].parent;
        n++;
        max--;
    }
    if (o)
        dword_715F44 = o->total;
    else
        dword_715F44 = g_pathLinks[out[0]].unk10;
    return n;
}

/* the same, up to a length. The first and the last loop are written as in the matching sub_9B630; with a pointer to the entry in the last one its address is a register */
int sub_9BBE0(int from, int to, short *out, int max, float limit)
{
    PathOpen *o = 0;
    int at = -1, n = 0, link;
    dword_715ED8 = -1;
    dword_712050 = -1;
    dword_712044 = -1;
    dword_715F20 = 0;
    dword_715F24 = to;
    link = sub_9B900(-1, from, 0.0f);
    while (link < 0) {
        at = dword_715ED8;
        o = &word_712058[at];
        dword_715ED8 = word_712058[at].next;
        o->next = dword_712050;
        dword_712050 = at;
        if (o->cost > limit)
            return 0;
        link = sub_9B900(at, o->node, o->cost);
    }
    if (max > 0) {
        out[0] = link;
        n = 1;
        max--;
    }
    while (at >= 0 && max > 0) {
        out[n] = word_712058[at].link;
        at = word_712058[at].parent;
        n++;
        max--;
    }
    if (o)
        dword_715F44 = o->total;
    else
        dword_715F44 = g_pathLinks[out[0]].unk10;
    return n;
}

/* The nodes within a distance */
int sub_9BEF0(Vec3 *pos, float range, int max, int *out)
{
    int n = 0, i;
    range *= range;
    for (i = 0; i < dword_7B6664; i++) {
        PathNode *p = &g_pathNodes[i];
        if (p->flags & 1) {
            float z = p->pos.z - pos->z;
            float y = p->pos.y - pos->y;
            float x = p->pos.x - pos->x;
            if (range > x * x + y * y + z * z) {
                out[n++] = i;
                if (n >= max)
                    return n;
            }
        }
    }
    return n;
}

/* number of the path node nearest to a place, but not nearer than `least` when that is above 0; -1 none */
int sub_9BCF0(Vec3 *pos, float least)
{
    float best = 3.4028235e38f;
    int found = -1, i;
    float min = least <= 0.0f ? 0.0f : least * least + 0.01f;
    for (i = 0; i < dword_7B6664; i++)
        if (g_pathNodes[i].flags & 1) {
            float d = SUM_SQ(g_pathNodes[i].pos.x - pos->x, g_pathNodes[i].pos.y - pos->y, g_pathNodes[i].pos.z - pos->z);
            if (d < best && d >= min) {
                best = d;
                found = i;
            }
        }
    return found;
}

/* the same for the nodes of one room */
int sub_9C0E0(Vec3 *pos, int room, float least)
{
    float min = 0.0f, best = 3.4028235e38f;
    int found = -1, i;
    if (!(least <= 0.0f))
        min = least * least + 0.01f;
    for (i = 0; i < dword_7B6664; i++)
        if (g_pathNodes[i].room == room && (g_pathNodes[i].flags & 1)) {
            float d = SUM_SQ(g_pathNodes[i].pos.x - pos->x, g_pathNodes[i].pos.y - pos->y, g_pathNodes[i].pos.z - pos->z);
            if (!(min > d) && d < best) {
                best = d;
                found = i;
            }
        }
    return found;
}

void sub_9C520(int i, Vec3 *out)
{
    PathData *d = dword_7B6770[i];
    out->x = d->middle.x;
    out->y = d->middle.y;
    out->z = d->middle.z;
}

int sub_9C550(int i, int **list)
{
    PathData *d = dword_7B6770[i];
    *list = d->list;
    return d->numA;
}

void pathFreeTempNode(int num) 
{
    num -= 8350;
    g_pathTempNodes[num].flags &= ~1;
}

/* the group with an area, or -1 */
int sub_9C590(int area)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i, k;
    for (i = 0; i < setup->numAreas; i++) {
        AreaGroup *g = &setup->areas[i];
        for (k = 0; k < g->count; k++)
            if (g->area[k] == area)
                return i;
    }
    return -1;
}

/* all areas of a group and of the groups in it */
int sub_9C5F0(int group, int *out, int max)
{
    int n = 0, i;
    LevelSetup *setup = sub_6A850(dword_79094C);
    AreaGroup *g;
    if (dword_715F58 >= 10 || group == -1 || group < 0 || group >= setup->numAreas)
        return 0;
    g = &setup->areas[group];
    dword_715F58++;
    for (i = 0; i < g->count; i++) {
        int area = g->area[i];
        if (area < 0)
            n += sub_9C5F0(-1 - area, &out[n], max - n);
        else {
            if (n >= max)
                break;
            out[n++] = area;
            if (n >= max)
                break;
        }
    }
    dword_715F58--;
    return n;
}

/* of some nodes, the one that lies best in a direction from another */
int sub_9C6D0(Vec3 *pos, int from, int *nodes, int *links, int count)
{
    int found = -1, i;
    float best, x, z;
    PathNode *n;
    if (!nodes || !links || from == -1)
        return -1;
    best = 3.4028235e38f;
    n = &g_pathNodes[from];
    x = pos->x - n->pos.x;
    z = pos->z - n->pos.z;
    for (i = 0; i < count; i++) {
        PathNode *p = &g_pathNodes[nodes[i]];
        Vec3 d, side;
        d.x = p->pos.x - n->pos.x;
        d.z = p->pos.z - n->pos.z;
        if (!(d.z * z + d.x * x <= 0.0f)) {
            float off, len;
            side.x = d.z;
            side.z = 0.0f - d.x;
            off = side.z * z + side.x * x;
            len = (float)sqrt(side.z * side.z + side.x * side.x);
            if (len > 0.0f)
                off /= len;
            off = absf(off);
            if (off < best) {
                best = off;
                found = i;
            }
        }
    }
    if (found > -1)
        return nodes[found];
    return -1;
}

/* the node of an AreaGroup (-1: of the level) that is nearest to the middle of all its nodes, 0 none */
int sub_9C820(int group)
{
    int areas[10];
    Vec3 middle;
    int i, k, n, count;
    float scale, nearest;
    PathNode *found;
    if (group != -1 && (group < 0 || group >= sub_6A850(dword_79094C)->numAreas))
        return 0;
    middle.x = 0.0f;
    middle.y = 0.0f;
    middle.z = 0.0f;
    count = 0;
    n = sub_9C5F0(group, areas, 10);
    for (i = 0; i < n; i++) {
        PathData *area = dword_7B6770[areas[i]];
        int *list = area->list;
        for (k = 0; k < area->numA; k++) {
            PathNode *node = &g_pathNodes[list[k]];
            middle.x += node->pos.x;
            middle.y += node->pos.y;
            middle.z += node->pos.z;
            count++;
        }
    }
    scale = 1.0f / count;
    middle.x *= scale;
    middle.y *= scale;
    middle.z *= scale;
    nearest = 3.4028235e38f;
    found = 0;
    for (i = 0; i < n; i++) {
        PathData *area = dword_7B6770[areas[i]];
        int *list = area->list;
        for (k = 0; k < area->numA; k++) {
            PathNode *node = &g_pathNodes[list[k]];
            float d = SUM_SQ(node->pos.x - middle.x, node->pos.y - middle.y, node->pos.z - middle.z);
            if (nearest > d) {
                nearest = d;
                found = node;
            }
        }
    }
    return (int)found;
}

/* number of the node with that id, or -1; the nodes are sorted */
int sub_9CC40(int id)
{
    int hi, lo, i, last;
    if (id >= 9001)
        return sub_9A3C0(id);
    hi = dword_7B6664;
    lo = 0;
    i = hi >> 1;
    last = -1;
    while (i != last) {
        if (id < g_pathNodes[i].id)
            hi = i;
        else if (id > g_pathNodes[i].id)
            lo = i;
        else
            return i;
        last = i;
        i = lo + ((hi - lo) >> 1);
    }
    return -1;
}

PathNode *sub_9CCA0(int id)
{
    int num;
    if (id >= 1001 && id < 9001) {
        num = sub_9CC40(id);
        if (num != -1)
            return &g_pathNodes[num];
    } else if (id >= 9001) {
        num = sub_9A3C0(id);
        if (num != -1)
            return &g_pathPickupNodes[num - 8000];
    }
    return 0;
}

/* links the nodes that sub_23FD10 pairs by key */
void sub_9CD00(void)
{
    int i, k, n = 0;
    int nodes[10], keys[10];
    clearTen(nodes);
    clearTen(keys);
    sub_23FD10(&n, nodes, keys);
    for (i = 0; i < n; i++) {
        int a = sub_9CC40(nodes[i]);
        for (k = i + 1; k < n; k++) {
            if (keys[i] == keys[k]) {
                int b = sub_9CC40(nodes[k]);
                if (!sub_9A2C0(a, b))
                    sub_9A5B0(a, b);
                break;
            }
        }
    }
}

/* Reads the nodes, links and pick-up nodes of a level from its file: version, number of nodes, number of links, the nodes, the links, number of pick-up nodes, those */
static void sub_9CE00(char *name)
{
    int size;
    int *data;
    LoadFile *file;
    dword_7B6664 = 0;
    g_numPathLinks = 0;
    dword_7B6674 = 0;
    dword_7B6778 = 0;
    dword_7B65BC = 0;
    dword_7B6780 = 0;
    dword_7B665C = 0;
    dword_7B6670 = 0;
    dword_7B6668 = 0;
    file = sub_630C0(name);
    if (file) {
        data = file->data;
        size = file->size;
    } else
        data = pakLoadFile(name, 1, &size);
    if (size > 0) {
        FileLink *links = 0;
        int skipped = 0, version = data[0], count, i, *nodes;
        dword_7B6664 = data[1];
        g_numPathLinks = data[2];
        nodes = data + 3;
        if (version == 1) {
            FileNode1 *f = (FileNode1 *)nodes;
            int i;
            links = (FileLink *)&f[dword_7B6664];
            for (i = 0; i < dword_7B6664; i++) {
                g_pathNodes[i].id = f[i].id;
                g_pathNodes[i].flags = f[i].flags;
                g_pathNodes[i].index = f[i].index;
                g_pathNodes[i].pos.x = f[i].pos.x;
                g_pathNodes[i].pos.y = f[i].pos.y;
                g_pathNodes[i].pos.z = f[i].pos.z;
                g_pathNodes[i].heading = f[i].heading;
                g_pathNodes[i].type = 2;
                if (g_pathNodes[i].flags & 1)
                    dword_7B6674++;
            }
        } else if (version == 2) {
            PathNode *f = (PathNode *)nodes;
            int i;
            links = (FileLink *)&f[dword_7B6664];
            for (i = 0; i < dword_7B6664; i++) {
                g_pathNodes[i].id = f[i].id;
                g_pathNodes[i].flags = f[i].flags;
                g_pathNodes[i].index = f[i].index;
                g_pathNodes[i].pos.x = f[i].pos.x;
                g_pathNodes[i].pos.y = f[i].pos.y;
                g_pathNodes[i].pos.z = f[i].pos.z;
                g_pathNodes[i].heading = f[i].heading;
                g_pathNodes[i].heading = wrap360(g_pathNodes[i].heading);
                g_pathNodes[i].type = f[i].type;
                if (g_pathNodes[i].flags & 1)
                    dword_7B6674++;
            }
        }
        count = g_numPathLinks;
        for (i = 0; i < count; i++) {
            if (sub_9CC40(links[i].a) != -1 && sub_9CC40(links[i].b) != -1) {
                g_pathLinks[i - skipped].flags = links[i].flags & 0xFFFF;
                g_pathLinks[i - skipped].flags |= 0x10000;
                g_pathLinks[i - skipped].nodeA = sub_9CC40(links[i].a);
                g_pathLinks[i - skipped].nodeB = sub_9CC40(links[i].b);
                g_pathLinks[i - skipped].unk10 = nodeDistance(&g_pathNodes[g_pathLinks[i - skipped].nodeB], &g_pathNodes[g_pathLinks[i - skipped].nodeA]);
                g_pathLinks[i - skipped].unk0C = 1.0f;
                if (g_pathLinks[i - skipped].flags & 0x10000) {
                    if (g_pathNodes[g_pathLinks[i - skipped].nodeA].index == g_pathNodes[g_pathLinks[i - skipped].nodeB].index)
                        dword_7B6778++;
                    else
                        dword_7B65BC++;
                }
            } else {
                skipped++;
                g_numPathLinks--;
            }
        }
        data = (int *)&links[g_numPathLinks];
        dword_7B65C0 = data[0];
        nodes = data + 1;
        if (version == 1) {
            FileNode1 *f = (FileNode1 *)nodes;
            int i;
            for (i = 0; i < dword_7B65C0; i++) {
                PathNode *n = &g_pathPickupNodes[i];
                n->id = f[i].id;
                n->flags = f[i].flags;
                n->index = f[i].index;
                n->pos.x = f[i].pos.x;
                n->pos.y = f[i].pos.y;
                n->pos.z = f[i].pos.z;
                n->heading = f[i].heading;
                n->type = 0;
                if (n->flags & 1) {
                    dword_7B6780++;
                    sub_9CCA0(n->index)->flags |= 0x200;
                }
            }
        } else if (version == 2) {
            PathNode *f = (PathNode *)nodes;
            int i;
            for (i = 0; i < dword_7B65C0; i++) {
                PathNode *n = &g_pathPickupNodes[i];
                n->id = f[i].id;
                n->flags = f[i].flags;
                n->index = f[i].index;
                n->pos.x = f[i].pos.x;
                n->pos.y = f[i].pos.y;
                n->pos.z = f[i].pos.z;
                n->heading = f[i].heading;
                n->heading = wrap360(n->heading);
                n->type = f[i].type;
                if (n->flags & 1) {
                    dword_7B6780++;
                    sub_9CCA0(n->index)->flags |= 0x200;
                }
            }
        }
    }
}

/* makes a node while the game runs; its number, or -1 */
int sub_9D3B0(Vec3 *pos, int area, int flags)
{
    int i;
    for (i = 0; i < 20; i++) {
        PathNode *n = &g_pathTempNodes[i];
        if (!n || !(n->flags & 1)) {
            n->flags = flags | 0x400001;
            n->pos.x = pos->x;
            n->pos.y = pos->y;
            n->pos.z = pos->z;
            n->id = -2;
            if (area != -1)
                n->index = area;
            else
                n->index = g_pathNodes[sub_9BCF0(&n->pos, 0.0f)].id;
            n->heading = sub_9CCA0(n->index)->heading;
            n->type = 0;
            return i + 8350;
        }
    }
    return -1;
}

int sub_9D4A0(PathNode *n)
{
    if (!n)
        return -1;
    if (n->flags & 0x400800)
        return sub_9CCA0(n->index)->index;
    return n->index;
}

/* picks up to ten nodes for each group of areas */
void sub_9D4D0(void)
{
    unsigned char *count = memAlloc((sub_6A850(dword_79094C)->numAreas + 15) & ~15, 0);
    int i;
    memset(count, 0, (sub_6A850(dword_79094C)->numAreas + 15) & ~15);
    for (i = 0; i < dword_7B65C0 + dword_7B6664; i++) {
        PathNode *n = i < dword_7B6664 ? &g_pathNodes[i] : &g_pathPickupNodes[i - dword_7B6664];
        if ((n->flags & 0x101) == 0x101) {
            int group = sub_9C590(nodeArea(n));
            if (group != -1) {
                if (count[group] < 10) {
                    dword_715F4C[group].node[count[group]] = n->id;
                    count[group]++;
                } else
                    debugNull();
            }
        }
    }
    memFree(count);
}

static __inline int nodeInvalid(int n)
{
    return n < 0 || n >= dword_7B6664;
}

static __inline int isTempNode(int num)
{
    return num >= 8350 && num < 8370;
}

static __inline int notLevelNode(int num)
{
    return isPickupNode(num) || isTempNode(num);
}

/* The link between two nodes with all of the first flags and none of the second */
PathLink *sub_9D5E0(int a, int b, int flags, int without)
{
    PathData *d;
    int area, i, *list, n;
    if (nodeInvalid(a) || nodeInvalid(b))
        return 0;
    if (notLevelNode(a) || notLevelNode(b))
        return 0;
    area = sub_9D4A0(pathGetNode(a));
    if (area < 0 || area >= dword_7B666C || !dword_7B6770)
        return 0;
    d = dword_7B6770[area];
    list = &d->list[d->numA];
    n = d->countB;
    for (i = 0; i < n; i++) {
        PathLink *l = &g_pathLinks[list[i]];
        if ((l->flags & flags) == flags && !(l->flags & without)
            && ((l->nodeA == a && l->nodeB == b) || (l->nodeA == b && l->nodeB == a)))
            return l;
    }
    list = &d->list[d->numA + d->countB];
    n = d->unk08;
    for (i = 0; i < n; i++) {
        PathLink *l = &g_pathLinks[list[i]];
        if ((l->flags & flags) == flags && !(l->flags & without)
            && ((l->nodeA == a && l->nodeB == b) || (l->nodeA == b && l->nodeB == a)))
            return l;
    }
    return 0;
}

PathLink *sub_9D740(PathNode *a, PathNode *b)
{
    if (a && b)
        return sub_9D5E0(pathGetNodeNum(a), pathGetNodeNum(b), 0x10000, 0);
    return 0;
}

PathLink *sub_9D780(PathNode *a, PathNode *b)
{
    if (a && b)
        return sub_9D5E0(pathGetNodeNum(a), pathGetNodeNum(b), 0, 0);
    return 0;
}

/* number of the link between two nodes given by id */
int sub_9D7C0(int a, int b)
{
    PathNode *na = sub_9CCA0(a), *nb = sub_9CCA0(b);
    if (na && nb) {
        PathLink *l = sub_9D5E0(pathGetNodeNum(na), pathGetNodeNum(nb), 0, 0);
        if (l)
            return l - g_pathLinks;
    }
    return -1;
}

/* the neighbours of a node; `any`: closed links, too */
int sub_9D830(int num, int *nodes, int *links, int max, int without, int any)
{
    PathNode *n;
    PathData *d;
    int area, count = 0, i, *list;
    if (num < 0 || num >= dword_7B6664)
        return 0;
    n = &g_pathNodes[num];
    area = sub_9D4A0(n);
    sub_56F70();
    if (area < 0 || area >= dword_7B666C || !max)
        return 0;
    without |= 0x20;
    d = dword_7B6770[area];
    list = &d->list[d->numA];
    for (i = 0; i < d->countB; i++) {
        PathLink *l = &g_pathLinks[list[i]];
        if (!(l->flags & without) && (any || (l->flags & 0x10000))) {
            if (l->nodeA == num) {
                if (nodes)
                    nodes[count] = l->nodeB;
                if (links)
                    links[count] = list[i];
                count++;
            } else if (l->nodeB == num && !(l->flags & 2)) {
                if (nodes)
                    nodes[count] = l->nodeA;
                if (links)
                    links[count] = list[i];
                count++;
            }
            if (count >= max)
                return count;
        }
    }
    list = &d->list[d->numA + d->countB];
    for (i = 0; i < d->unk08; i++) {
        PathLink *l = &g_pathLinks[list[i]];
        if (!(l->flags & without) && (any || (l->flags & 0x10000))) {
            if (l->nodeA == num) {
                if (nodes)
                    nodes[count] = l->nodeB;
                if (links)
                    links[count] = list[i];
                count++;
            } else if (l->nodeB == num && !(l->flags & 2)) {
                if (nodes)
                    nodes[count] = l->nodeA;
                if (links)
                    links[count] = list[i];
                count++;
            }
            if (count >= max)
                return count;
        }
    }
    return count;
}

int sub_9D9E0(int node, int *list, int max, int d, int e) { return sub_9D830(node, list, 0, max, d, e); }

/* tells the rest of the game which groups of areas the players are in */
void sub_9DA10(void)
{
    unsigned int groups = 0;
    int changed = 0, i;
    if (!(g_gameFlags & 0x20000000)) {
        for (i = 0; i < g_numPlayers; i++) {
            Player *p = &g_players[i];
            int group = sub_9C590(sub_9D4A0(pathGetNode(g_chrs[i].node)));
            if (group != p->unk1568) {
                changed = 1;
                p->unk1568 = group;
            }
            groups |= 1 << group;
            if (group == -1)
                groups |= 0x80000000;
        }
        if (changed) {
            sub_2378C0(groups);
            sub_6B4E0(groups);
        }
    }
}

/* the neighbours of a node and their neighbours, with the links to them */
void sub_9DB10(int node, int *nodes, int *numNodes, int *links, int *numLinks, int max, int without)
{
    int near[20], nearLinks[20];
    int m = sub_9D830(node, nodes, links, max, without, 0);
    int n = m, first = m, i, k;
    for (i = 0; i < first && (n < max || m < max); i++) {
        int count = sub_9D830(nodes[i], near, nearLinks, 20, without, 0);
        for (k = 0; k < count && (n < max || m < max); k++) {
            if (nodes && n < max && listFind(nodes, n, near[k]) == -1)
                nodes[n++] = near[k];
            if (links && m < max && listFind(links, m, nearLinks[k]) == -1)
                links[m++] = nearLinks[k];
        }
    }
    if (numLinks)
        *numLinks = m;
    if (numNodes)
        *numNodes = n;
}

/* links between the areas */
void sub_9DC70(void)
{
    int i;
    for (i = 0; i < dword_7B677C; i++) {
        int a = PAIRS[i].a - 1001, b = PAIRS[i].b - 1001;
        if ((g_pathNodes[a].flags & 1) && (g_pathNodes[b].flags & 1)) {
            PathLink *l = &g_pathLinks[g_numPathLinks++];
            l->flags = 0x10000 | ((PAIRS[i].flags & 1) << 1);
            l->nodeA = a;
            l->nodeB = b;
            l->unk0C = 1.0f;
            l->unk10 = 0.0f;
            dword_7B65BC++;
        }
    }
    sub_9CD00();
    dword_7B677C = 0;
}

/* all nodes as they are at the start of a level */
void sub_9DD60(void)
{
    int i;
    for (i = 0; i < dword_7B6664; i++)
        g_pathNodes[i].flags &= ~0x40200000;
    for (i = 0; i < dword_7B65C0; i++)
        g_pathPickupNodes[i].flags &= ~0x40200000;
    memset(g_pathTempNodes, 0, 20 * sizeof(PathNode));
    if (sub_6A850(dword_79094C) && sub_6A850(dword_79094C)->numAreas > 0) {
        memset(dword_715F4C, 0, (dword_74C36C->numAreas * sizeof(GroupNodes) + 15) & ~15);
        for (i = 0; i < sub_6A850(dword_79094C)->numAreas; i++) {
            GroupNodes *g = &dword_715F4C[i];
            AreaGroup *a = &sub_6A850(dword_79094C)->areas[i];
            g->name = a->name;
            g->unk2C = sub_9C820(i);
        }
        sub_9D4D0();
    }
}

/* The nodes and links of the level, and for each area what belongs to it.
   FORM UNCERTAIN (text found by JizzyRivers; accepted by the maintainer for this function alone, against the advice of the review): middle is cleared twice, first between countB and unk08 and again behind them.
   The first clearing leaves no store. Shown: two of the sums for area->list start with different pairs (0x9E1AD numA + countB, 0x9E1D9 numA + unk08), and the stores stand in the order of the fields;
   from our compiler we conclude that an address of the record is named between the two counts; the original does not show it. That it was a clearing left there by oversight is a guess, nothing else in the original points to it.
   numA cleared twice instead, or the record cleared by a function in the order of its fields and middle again behind it, do not give the bytes */
void sub_9DEB0(void)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    int i, k;
    if (dword_79094C == 100) {
        int between = 0;
        sub_9DC70();
        for (i = 0; i < dword_7B666C; i++) {
            for (k = 0; k < g_numPathLinks; k++) {
                if (g_pathLinks[k].flags & 0x10000) {
                    int a = g_pathNodes[g_pathLinks[k].nodeA].index;
                    if (a != g_pathNodes[g_pathLinks[k].nodeB].index && (a == i || g_pathNodes[g_pathLinks[k].nodeB].index == i))
                        between++;
                }
            }
        }
        between = between / 2 - dword_7B65BC;
        dword_7B6778 -= between;
        dword_7B65BC += between;
    } else {
        sprintf(byte_712000, "pad/data/level%d.raw", dword_79094C);
        sub_9CE00(byte_712000);
    }
    if (dword_7B6664 > 0) {
        PathData *area;
        int size;
        dword_715F28 = 0;
        dword_7B666C = 0;
        for (i = 0; i < dword_7B6664; i++)
            if (g_pathNodes[i].index >= dword_7B666C)
                dword_7B666C = g_pathNodes[i].index + 1;
        size = (dword_7B6674 + dword_7B65BC * 2 + dword_7B6778 + dword_7B666C * 6 + dword_7B666C) * 4;
        dword_7B6770 = memAlloc((size + 15) & ~15, 1);
        area = (PathData *)&dword_7B6770[dword_7B666C];
        for (i = 0; i < dword_7B666C; i++) {
            float scale;
            dword_7B6770[i] = area;
            area->numA = 0;
            area->countB = 0;
            area->middle.x = 0.0f;
            area->middle.y = 0.0f;
            area->middle.z = 0.0f;
            area->unk08 = 0;
            area->middle.x = 0.0f;
            area->middle.y = 0.0f;
            area->middle.z = 0.0f;
            for (k = 0; k < dword_7B6664; k++) {
                if ((g_pathNodes[k].flags & 1) && g_pathNodes[k].index == i) {
                    area->list[area->numA] = k;
                    area->numA++;
                    area->middle.x += g_pathNodes[k].pos.x;
                    area->middle.y += g_pathNodes[k].pos.y;
                    area->middle.z += g_pathNodes[k].pos.z;
                }
            }
            scale = 1.0f / area->numA;
            area->middle.x *= scale;
            area->middle.y *= scale;
            area->middle.z *= scale;
            for (k = 0; k < g_numPathLinks; k++) {
                if (g_pathLinks[k].flags & 0x10000) {
                    int a = g_pathNodes[g_pathLinks[k].nodeA].index, b = g_pathNodes[g_pathLinks[k].nodeB].index;
                    if (a != b && (a == i || b == i)) {
                        area->list[area->numA + area->countB] = k;
                        area->countB++;
                    }
                }
            }
            for (k = 0; k < g_numPathLinks; k++) {
                if (g_pathLinks[k].flags & 0x10000) {
                    int a = g_pathNodes[g_pathLinks[k].nodeA].index;
                    if (a == i && a == g_pathNodes[g_pathLinks[k].nodeB].index) {
                        area->list[area->numA + area->countB + area->unk08] = k;
                        area->unk08++;
                    }
                }
            }
            area = (PathData *)&area->list[area->numA + area->countB + area->unk08];
        }
        sub_9AF90();
        dword_715F4C = 0;
        if (level && level->numAreas > 0)
            dword_715F4C = memAlloc((level->numAreas * sizeof(GroupNodes) + 15) & ~15, 1);
        sub_9DD60();
        debugNull();
    }
}

float pathNodeTypeValue(int num)
{
    PathNode *n = pathGetNode(num);
    return n && n->type >= 0 && n->type < 20 ? dword_4D9790[n->type] : 0.0f;
}

static __inline float lengthSquared(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

int sub_161A30(PathNode *node, Vec3 *pos, float minDot);

/* the path node nearest to a place, of those in some rooms; one of the kinds 0x30000 within 3.5 that faces it comes first and is taken. -1: none */
int sub_9BF90(Vec3 *pos, int *rooms, int count)
{
    int   best = -1;
    float least = 3.4028235e38f;
    int   i, k;

    for (i = 0; i < dword_7B6664; i++) {
        PathNode *node = &g_pathNodes[i];

        if (!(node->flags & 1))
            continue;
        for (k = 0; k < count; k++) {
            if (node->room == rooms[k]) {
                float dist = lengthSquared(node->pos.x - pos->x, node->pos.y - pos->y, node->pos.z - pos->z);

                if (node->flags & 0x30000) {
                    if (dist < 12.25f && sub_161A30(node, pos, 0.866f)) {
                        g_pathNodes[i].flags |= 0x40000;
                        return i;
                    }
                } else if (dist < least) {
                    least = dist;
                    best = i;
                }
                break;
            }
        }
    }
    return best;
}

/* The nearest of some path nodes */
int sub_9C320(Vec3 *pos, int count, int *nodes)
{
    float least = 3.4028235e38f;
    int   best = 0, i;

    for (i = 0; i < count; i++) {
        int   number = nodes[i];
        float dist = lengthSquared(g_pathNodes[number].pos.x - pos->x, g_pathNodes[number].pos.y - pos->y, g_pathNodes[number].pos.z - pos->z);

        if (least > dist) {
            least = dist;
            best = number;
        }
    }
    return best;
}
