#include <stdlib.h>
#include <string.h>
#include "vec.h"
#include "cpu.h"
#include "maths.h"
#include "actors.h"
#include "game.h"
#include "level.h"
#include "chrcalls.h"
#include "system.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern float dword_4E7C08[];        /* by the number of rows */

int pointInBox(float *p, float *min, float *max);

/* something in the tree, with its box */
typedef struct BspItem {
    unsigned short index;
    float min[3], max[3];   /* 0x04 */
} BspItem;                  /* 0x1C */

/* node while the tree is being made */
typedef struct BspNode {
    BspItem **items;
    int count;              /* 0x04 */
    float split;            /* 0x08 where the box is cut, 0 to 1 */
    int axis;               /* 0x0C */
    struct BspNode *child;  /* 0x10, two consecutive nodes */
    float min[3], max[3];   /* 0x14 */
} BspNode;                  /* 0x2C */

/* finished tree: node i has the children 2i and 2i + 1; the upper two bits are the axis, 3 marks a leaf, whose rest is the place of its list
   (a count and the numbers) */
typedef struct BspTree {
    unsigned short *nodes;
    unsigned short *lists;
    float min[3], max[3];   /* 0x08 */
} BspTree;

#define BSP_LEAF(n) (((n) & 0xC000) == 0xC000)

extern Vec3 unk_74A9D0[32][17];     /* 32 jagged lines from y = 0 to y = 1, 17 points each */

void sub_275F70(void);
void sub_275EF0(void);
void sub_273240(void);

/* calls the function for the leaves that touch the box from-to; it stops when that returns 1 */
int sub_1571C0(void *data, float *from, float *to, int index, float *min, float *max, void *callback, int arg)
{
    BspTree *tree = (BspTree *)data;
    unsigned short node = tree->nodes[index];
    int   axis, hit;
    float split;
    Vec3  edge;

    if (BSP_LEAF(node)) {
        unsigned short *list = &tree->lists[node & 0x3FFF];
        return ((int (*)(float *, float *, int, int, unsigned short *))callback)(from, to, arg, *list, list + 1);
    }
    axis = node >> 14;
    split = (max[axis] - min[axis]) * ((node & 0x3FFF) * 0.000061038882f) + min[axis];
    hit = 0;
    if (split >= from[axis]) {
        edge.x = max[0];
        edge.y = max[1];
        edge.z = max[2];
        (&edge.x)[axis] = split;
        hit = sub_1571C0(tree, from, to, index << 1, min, &edge.x, callback, arg);
        if (hit == 1)
            return hit;
    }
    if (to[axis] >= split) {
        edge.x = min[0];
        edge.y = min[1];
        edge.z = min[2];
        (&edge.x)[axis] = split;
        hit = sub_1571C0(tree, from, to, (index << 1) + 1, &edge.x, max, callback, arg);
    }
    return hit;
}

/* the list of the leaf that holds a point; returns its length */
int sub_157320(void *data, Vec3 *pos, unsigned short **list)
{
    BspTree *tree = (BspTree *)data;
    float *p = &pos->x;

    if (pointInBox(p, tree->min, tree->max)) {
        unsigned short node = tree->nodes[1], *found;
        int  index = 1;
        Vec3 max, min;
        min.x = tree->min[0];
        min.y = tree->min[1];
        min.z = tree->min[2];
        max.x = tree->max[0];
        max.y = tree->max[1];
        max.z = tree->max[2];
        while (!BSP_LEAF(node)) {
            int   axis = node >> 14;
            float size = (&max.x)[axis] - (&min.x)[axis];
            float part = (node & 0x3FFF) * 0.000061038882f;
            float split = part * size + (&min.x)[axis];
            if (split > p[axis]) {
                (&max.x)[axis] = split;
                index <<= 1;
            } else {
                (&min.x)[axis] = split;
                index = index * 2 + 1;
            }
            node = tree->nodes[index];
        }
        found = &tree->lists[node & 0x3FFF];
        *list = found + 1;
        return *found;
    }
    return 0;
}

int sub_157440(char *tree, float *from, float *to, void *callback, int arg)
{
    int hit = sub_47560(from, to, (float *)(tree + 8), (float *)(tree + 20));
    if (hit)
        hit = sub_1571C0(tree, from, to, 1, (float *)(tree + 8), (float *)(tree + 20), callback, arg);
    return hit;
}

/* tree depth */
int sub_157490(BspNode *node)
{
    if (node->child) {
        int a = sub_157490(&node->child[0]);
        int b = sub_157490(&node->child[1]);
        return (a > b ? a : b) + 1;
    }
    return 0;
}

/* writes the nodes and lists of the finished tree */
void sub_1574D0(int index, BspNode *node, unsigned short *total, unsigned short *nodes, unsigned short *lists)
{
    unsigned short *place = &nodes[index];
    unsigned short *list;
    int i;

    if (node->child) {
        *place = (unsigned int)(node->split * 16383.0f + 0.5f);
        *place |= node->axis << 14;
        sub_1574D0(index * 2, &node->child[0], total, nodes, lists);
        sub_1574D0(index * 2 + 1, &node->child[1], total, nodes, lists);
        return;
    }
    list = &lists[*total];
    if (node->count)
        *place = *total;
    else
        *place = 0;
    *place |= 0xC000;
    if (node->count > 0) {
        *list++ = node->count;
        for (i = 0; i < node->count; i++)
            list[i] = node->items[i]->index;
        *total += node->count + 1;
    }
}

void sub_1575B0(int index, BspNode *node, unsigned short *total)
{
    if (!node->child) {
        int n = node->count;
        if (n)
            *total += n + 1;
    } else {
        sub_1575B0(index * 2, &node->child[0], total);
        sub_1575B0(index * 2 + 1, &node->child[1], total);
    }
}

/* pieces of memory that are given back when the tree is finished */
typedef struct BspMem {
    struct BspMem *next;
    int   unk04[3];
} BspMem;
static BspMem *dword_74A9CC;


static __inline void *bspAllocTemp(int size)
{
    return memAlloc(size + 16, 0);
}

static __inline void *bspAlloc(int size)
{
    BspMem *mem = bspAllocTemp(size + sizeof(BspMem));

    mem->next = dword_74A9CC;
    dword_74A9CC = mem;
    return mem + 1;
}

/* NONMATCHING: 3 of 296 instructions: the order of base and index in three addresses (157694, 15769C, 157718). The chosen box stands in `i`: the original keeps its
   number in the word that is `i` in the loop before (15770F, 15771D). 1,000 runs on made-up valid records are the same, 99% of the code run.
   Cuts a node in two at the greatest side of one of its boxes, where the two parts are as equal and share as few boxes as possible, and then
   the parts. limits: a part of that many boxes stays whole; how deep it may go */
void sub_157600(BspNode *node, int *limits, int depth)
{
    BspNode *child;
    int   *costs;
    int   cost[3];
    float place[3];
    int   axis, i, k;

    node->child = 0;
    child = 0;
    if (node->count <= limits[0] || depth == limits[1])
        return;
    costs = bspAllocTemp(node->count * sizeof(int));
    for (axis = 0; axis < 3; axis++) {
        for (i = 0; i < node->count; i++) {
            int below = 0, above = 0, both;
            float split = node->items[i]->max[axis];

            for (k = 0; k < node->count; k++) {
                if (split >= node->items[k]->min[axis])
                    below++;
                if (node->items[k]->max[axis] > split)
                    above++;
            }
            both = above - node->count + below;
            if (both != node->count && below != node->count)
                costs[i] = abs(below - above) + both;
            else
                costs[i] = 0x7FFFFFFF;
        }
        i = 0;
        for (k = 1; k < node->count; k++)
            if (costs[k] < costs[i])
                i = k;
        cost[axis] = costs[i];
        place[axis] = node->items[i]->max[axis];
    }
    memFree(costs);
    if (cost[0] < cost[1])
        axis = cost[0] < cost[2] ? 0 : 2;
    else
        axis = cost[1] < cost[2] ? 1 : 2;
    if (cost[axis] < 0x7FFFFFFF) {
        float split = place[axis];
        int below, above;

        node->axis = axis;
        node->split = (split - node->min[axis]) / (node->max[axis] - node->min[axis]);
        node->child = child = bspAlloc(2 * sizeof(BspNode));
        below = 0;
        above = 0;
        for (k = 0; k < node->count; k++) {
            if (split >= node->items[k]->min[axis])
                below++;
            if (node->items[k]->max[axis] > split)
                above++;
        }
        child[0].count = below;
        child[0].items = bspAlloc(below * sizeof(BspItem *));
        child[0].min[0] = node->min[0];
        child[0].min[1] = node->min[1];
        child[0].min[2] = node->min[2];
        child[0].max[0] = node->max[0];
        child[0].max[1] = node->max[1];
        child[0].max[2] = node->max[2];
        child[0].max[axis] = split;
        child[1].count = above;
        child[1].items = bspAlloc(above * sizeof(BspItem *));
        child[1].min[0] = node->min[0];
        child[1].min[1] = node->min[1];
        child[1].min[2] = node->min[2];
        child[1].max[0] = node->max[0];
        child[1].max[1] = node->max[1];
        child[1].max[2] = node->max[2];
        child[1].min[axis] = split;
        below = above = 0;
        for (k = 0; k < node->count; k++) {
            if (split >= node->items[k]->min[axis])
                child[0].items[below++] = node->items[k];
            if (node->items[k]->max[axis] > split)
                child[1].items[above++] = node->items[k];
        }
    }
    if (node->child) {
        sub_157600(&child[1], limits, depth + 1);
        sub_157600(&child[0], limits, depth + 1);
    }
}

/* makes a tree of boxes, each a little larger than it was. limits: see sub_157600; alloc: for what stays */
void sub_157970(void *out, int *limits, BspItem *items, int count, void *(*alloc)(int))
{
    BspTree *tree = out;
    BspNode root;
    BspMem *mem, *next;
    unsigned short total;
    int   i, k, depth, size;

    for (k = 0; k < 3; k++) {
        root.min[k] = items[0].min[k];
        root.max[k] = items[0].max[k];
    }
    for (i = 1; i < count; i++) {
        for (k = 0; k < 3; k++) {
            root.min[k] = MIN(root.min[k], items[i].min[k]);
            root.max[k] = MAX(root.max[k], items[i].max[k]);
        }
    }
    for (k = 0; k < 3; k++) {
        float grow = (root.max[k] - root.min[k]) * 0.000030519441f;

        for (i = 0; i < count; i++) {
            items[i].min[k] -= grow;
            items[i].max[k] += grow;
        }
    }
    root.split = 1.0f;
    root.count = count;
    root.items = bspAlloc(count * sizeof(BspItem *));
    root.child = 0;
    for (i = 0; i < count; i++)
        root.items[i] = &items[i];
    sub_157600(&root, limits, 0);
    depth = sub_157490(&root);
    size = 1;
    for (; depth > 0; depth--)
        size = size * 2 + 1;
    total = 1;
    sub_1575B0(1, &root, &total);
    tree->nodes = alloc((size + 1) * sizeof(unsigned short));
    tree->lists = alloc(total * sizeof(unsigned short));
    tree->lists[0] = 0;
    total = 1;
    sub_1574D0(1, &root, &total, tree->nodes, tree->lists);
    tree->min[0] = root.min[0];
    tree->min[1] = root.min[1];
    tree->min[2] = root.min[2];
    tree->max[0] = root.max[0];
    tree->max[1] = root.max[1];
    tree->max[2] = root.max[2];
    for (mem = dword_74A9CC; mem; mem = next) {
        next = mem->next;
        memFree(mem);
    }
    dword_74A9CC = 0;
}

int sub_157CC0(void)
{
    return localRand() & 0x1F;
}

/* 0, 1 or 2: the axis v is closest to a right angle with, x, z or y */
static __forceinline int smallestAxis(Vec3 *v)
{
    if (absf(v->x) < absf(v->y) && absf(v->x) < absf(v->z))
        return 0;
    return absf(v->y) < absf(v->z) ? 1 : 2;
}

/* a vector at a right angle to v */
static __forceinline void perpendicular(Vec3 *out, Vec3 *v)
{
    switch (smallestAxis(v)) {
    case 0:
        out->x = 0.0f;
        out->y = v->z;
        out->z = -v->y;
        break;
    case 1:
        out->x = -v->z;
        out->y = 0.0f;
        out->z = v->x;
        break;
    case 2:
        out->x = v->y;
        out->y = -v->x;
        out->z = 0.0f;
        break;
    }
}

/* build one jagged line: halve each section and move the middle sideways, less with every step */
static void sub_157CD0(int n)
{
    int done[17];
    float m[16];
    Vec3 d, side;
    int i;
    int step = 8;
    float y = 1.0f;

    for (i = 16; i >= 0; i--) {
        done[i] = i == 0 || i == 16;
        unk_74A9D0[n][i].x = 0.0f;
        unk_74A9D0[n][i].y = y;
        unk_74A9D0[n][i].z = 0.0f;
        y -= 0.0625f;
    }
    for (; step > 0; step >>= 1) {
        for (i = step; i < 16; i += step) {
            if (!done[i]) {
                float ax = unk_74A9D0[n][i - step].x * 0.5f;
                float ay = unk_74A9D0[n][i - step].y * 0.5f;
                float az = unk_74A9D0[n][i - step].z * 0.5f;
                float bx = unk_74A9D0[n][i + step].x * 0.5f;
                float by = unk_74A9D0[n][i + step].y * 0.5f;
                float bz = unk_74A9D0[n][i + step].z * 0.5f;
                float len2;
                float scale;
                unk_74A9D0[n][i].x = bx + ax;
                unk_74A9D0[n][i].y = by + ay;
                unk_74A9D0[n][i].z = bz + az;
                d.x = ax - bx;
                d.y = ay - by;
                d.z = az - bz;
                len2 = (d.x * d.x) + (d.y * d.y) + (d.z * d.z);
                if (len2 > 0.0000001f) {
                    float inv = divSqrt(1.0f, len2);
                    d.x = d.x * inv;
                    d.y = d.y * inv;
                    d.z = d.z * inv;
                }
                perpendicular(&side, &d);
                matFromAxisAngle(m, &d.x, sub_153BD0() * 6.2831855f);
                matRotateVec(m, &side);
                scale = (float)step;
                unk_74A9D0[n][i].x += ((sub_153BD0() - 0.5f) * scale * 0.15f) * side.x;
                unk_74A9D0[n][i].y += ((sub_153BD0() - 0.5f) * scale * 0.15f) * side.y;
                unk_74A9D0[n][i].z += ((sub_153BD0() - 0.5f) * scale * 0.15f) * side.z;
                done[i] = 1;
            }
        }
    }
}

void sub_158080(void)
{
    int i;
    for (i = 31; i >= 0; i--)
        sub_157CD0(i);
}

/* jagged line n laid between two points, scaled by `width` across, into unk_7A37C0 */
void sub_1580A0(int n, float width, Vec3 *from, Vec3 *to)
{
    int   i;
    float part = 1.0f;

    for (i = 16; i >= 0; i--) {
        Vec3  d, u, v;
        float rest = 1.0f - part;
        Vec3 p;
        float len2;
        p.x = unk_74A9D0[n][i].x;
        p.y = unk_74A9D0[n][i].y;
        p.z = unk_74A9D0[n][i].z;

        d.x = to->x - from->x;
        d.y = to->y - from->y;
        d.z = to->z - from->z;
        len2 = d.x * d.x + d.y * d.y + d.z * d.z;
        if (len2 > 0.0000001f) {
            float inv = divSqrt(1.0f, len2);
            d.x = inv * d.x;
            d.y = inv * d.y;
            d.z = inv * d.z;
        }
        perpendicular(&u, &d);
        v.x = u.y * d.z - u.z * d.y;
        v.y = u.z * d.x - u.x * d.z;
        v.z = u.x * d.y - u.y * d.x;
        unk_7A37C0[i].x = (v.x * p.z + u.x * p.x) * width + from->x * part + to->x * rest;
        unk_7A37C0[i].y = (v.y * p.z + u.y * p.x) * width + from->y * part + to->y * rest;
        unk_7A37C0[i].z = (v.z * p.z + u.z * p.x) * width + to->z * rest + from->z * part;
        part -= 0.0625f;
    }
}

/* out = matrix * v, count rows of a matrix with eight columns */
static void sub_1583B0(float *out, float *matrix, float *v, int count)
{
    int i, j;

    for (i = 0; i < count; i++) {
        out[i] = matrix[i * 8] * v[0];
        for (j = 1; j < count; j++)
            out[i] += matrix[i * 8 + j] * v[j];
    }
}

static __inline float clamp(float v, float lo, float hi)
{
    return MAX(lo, MIN(hi, v));
}

/* is a value further from 0 than a limit */
static __inline int isBeyond(float value, float limit)
{
    return absf(value) > limit;
}

/* x with matrix * x = -b, each x between lo and hi: a first guess, then up to `tries` steps until no x changes by more than `small`.
   The steps are never made: done is 1 when the loop begins, so the first guess is the result
*/
void sub_1584B0(float *matrix, float *x, float *b, float *lo, float *hi, int count, int tries, float small)
{
    float inverse[8], sum[8];
    float factor;
    int   done;
    int   i, n;

    if (count == 1) {
        x[0] = (-1.0f / matrix[0]) * b[0];
        return;
    }
    factor = dword_4E7C08[count];
    done = 1;
    for (i = 0; i < count; i++) {
        float v;
        inverse[i] = factor / matrix[i * 9];
        v = inverse[i] * b[i];
        x[i] = clamp(v, lo[i], hi[i]);
    }
    for (n = 0; n < tries && !done; n++) {
        done = 1;
        sub_1583B0(sum, matrix, x, count);
        for (i = 0; i < count; i++) {
            float step = (b[i] + sum[i]) * inverse[i];
            if (isBeyond(step, small)) {
                float v = x[i];
                v += step;
                done = 0;
                x[i] = clamp(v, lo[i], hi[i]);
            }
        }
    }
}

void sub_158BA0(void)
{
    if (byte_7DE455 != 10 && (byte_7DE455 == 3 || byte_7DE455 == 2))
        sub_275F70();
}

void sub_158C80(void)
{
    if (sub_275620())
        sub_275EF0();
    if (byte_7DE455 == 3 && byte_7DE402 > 0)
        sub_273240();
}

void sub_158D90(void)
{
    dword_74C37C = 0;
    memset(dword_7A3580, 0, sizeof(dword_7A3580));
}

float sub_15A2D0(Prop *unused)
{
    return 0.5f;
}

void sub_15B530(char *obj, char *other)
{
    int *info = *(int **)(obj + 124);
    int i;
    for (i = 0; i < 3; i++) {
        if (info[926 + i] == 0) {
            info[926 + i] = *(int *)(other + 44);
            info[619] = 0;
            info[618] = 0;
            return;
        }
    }
    info[619] = 0;
    info[618] = 0;
}

void sub_15BCA0(Prop *obj)
{
    dword_7A3580[dword_74C37C++] = obj->chr;
}

void sub_15BCC0(Prop *obj)
{
    Chr *id = obj->chr;
    int i;
    for (i = 0; i < dword_74C37C; i++) {
        if (id == dword_7A3580[i]) {
            if (i != -1) {
                dword_7A3580[i] = dword_7A3580[dword_74C37C - 1];
                dword_74C37C--;
            }
            return;
        }
    }
}

/* record for an unordered pair, triangular table */
Relation *sub_15BD00(int a, int b)
{
    int lo, hi;
    if (a > b) {
        hi = a;
        lo = b;
    } else {
        hi = b;
        lo = a;
    }
    return &dword_74C368[lo + (hi * (hi - 1) >> 1)];
}

int sub_15BE50(void)
{
    return dword_7A2BCC;
}

NamedObj *sub_15BE60(int i)
{
    return &dword_7A2960[i];
}
