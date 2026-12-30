/* the tiles of a map as the map maker sees them: which cells are open, which doors join, which path node stands where; 0x330DF0 - 0x334D50.
   Names are guesses */
#include <string.h>
#include <math.h>
#include "editor.h"
#include "level.h"
#include "maptiles.h"
#include "menu.h"
#include "../m/mapFile.h"
#include "tileNodes.h"
#include "loadList.h"
#include "storage.h"
#include "maths.h"
#include "system.h"
#include "mapview.h"
#include "mapcalls.h"

int abs(int);
#pragma intrinsic(abs)

#define NO_PLACE (-32760)       /* 0x8008, a place that is none */
#define FIRST_NODE 1001         /* numbers of path nodes and of the nodes for pickups */
#define FIRST_PICKUP 9001
#define OPEN(tile) sub_2FC470(tile)

void  sub_2FE940(MapTile *tile, ItemPos *pos);
#define FIELD_PTR(p, offset) ((Vec3 *)((char *)(p) + (offset)))

/* The path nodes of a kind of tile: a copy of its file, and one of the nodes for pickups behind them; turned with the shape */
void sub_330DF0(int type, int make)
{
    TileShape *shape = &dword_529510[type];
    LoadFile *file = sub_630C0(byte_7850C0[dword_784020][shape->unk11 - 1]);
    int count = ((TileNodes *)file->data)->numNodes;
    int pickups, i;
    int *links, *rest;              /* the links of the nodes, five words each, and the nodes for pickups behind them: their number first */
    float matrix[16];

    if (make)
        dword_785000[type] = memAlloc(count * sizeof(PathNode) + sizeof(TileNodes), 1);
    memcpy(dword_785000[type], file->data, count * sizeof(PathNode) + sizeof(TileNodes));
    links = (int *)&((TileNodes *)file->data)->node[count];
    pickups = links[((TileNodes *)file->data)->numLinks * 5];
    rest = &links[((TileNodes *)file->data)->numLinks * 5];
    if (make)
        dword_789440[type] = memAlloc(pickups * sizeof(PathNode) + sizeof(TileNodes), 1);
    dword_789440[type]->numNodes = pickups;
    dword_789440[type]->numLinks = 0;
    memcpy(dword_789440[type]->node, rest + 1, pickups * sizeof(PathNode));
    if (shape->flags & 1) {
        sub_1531D0(matrix, &unk_528DA8[0]);
        matSetPosition(matrix, shape->width * 6.0f, 0.0f, 0.0f);
        for (i = 0; i < count; i++)
            matTransformPoint(matrix, FIELD_PTR(&dword_785000[type]->node[i], 0x0C));
        for (i = 0; i < pickups; i++)
            matTransformPoint(matrix, FIELD_PTR(&dword_789440[type]->node[i], 0x0C));
    }
}

/* two places next to each other: is there a way from one to the other */
static int sub_330FA0(ItemPos a, ItemPos b)
{
    int open = sub_2F8140(a.x, a.y, a.z);
    int other = sub_2F8140(b.x, b.y, b.z);
    MapTile *tile;

    tile = mapTileAt(a.x, a.y, a.z);
    if (tile == mapTileAt(b.x, b.y, b.z))
        return 1;
    if ((open & 0x4000) || (other & 0x4000))
        return 0;
    if (a.x != b.x) {
        if (a.x > b.x)
            return (open & 8) && (other & 2);
        else
            return (open & 2) && (other & 8);
    } else if (a.y != b.y) {
        if (a.y > b.y)
            return (open & 4) && (other & 1);
        else
            return (open & 1) && (other & 4);
    } else {
        return 1;
    }
}

/* the same for places that touch at a corner: round one of the two others */
static int sub_331100(ItemPos a, ItemPos b)
{
    if (a.x != b.x && a.y != b.y) {
        ItemPos c, d;
        c.x = b.x;
        c.y = a.y;
        c.z = a.z;
        d.x = a.x;
        d.y = b.y;
        d.z = a.z;
        if (sub_330FA0(a, c) && sub_330FA0(b, c))
            return 1;
        if (sub_330FA0(a, d) && sub_330FA0(b, d))
            return 1;
        return 0;
    } else {
        return sub_330FA0(a, b);
    }
}

/* the first object from a number on that stands at a place and can be reached from the other one, -1 none */
static int sub_331230(int first, int last, int object, ItemPos pos, ItemPos from)
{
    int i;
    for (i = first; i < last; i++) {
        EditorObject *o = &dword_7844A8->objects[i];
        MapTile *tile;
        if (o->numTargets != 1)
            break;
        tile = o->target[0].tile;
        if (pos.x == o->target[0].pos.x + (int)tile->x && pos.y == o->target[0].pos.y + (int)tile->y && pos.z == o->target[0].pos.z + (int)tile->z)
            if (tile == dword_7844A8->objects[object].target[0].tile || sub_331100(pos, from))
                return i;
    }
    return -1;
}

#define NEXT_TO(dx, dy) \
    at.x = pos.x + (dx); \
    at.y = pos.y + (dy); \
    at.z = pos.z; \
    i = sub_331230(first, last, object, at, pos)

/* the marks of all objects round a place */
static int sub_331330(int first, int last, int object, ItemPos pos)
{
    int marks = 0;
    ItemPos at;
    int i;
    NEXT_TO(-1, -1);
    if (i > -1)
        marks = dword_7844A8->objects[i].unk40;
    NEXT_TO(0, -1);
    if (i > -1)
        marks |= dword_7844A8->objects[i].unk40;
    NEXT_TO(1, -1);
    if (i > -1)
        marks |= dword_7844A8->objects[i].unk40;
    NEXT_TO(-1, 0);
    if (i > -1)
        marks |= dword_7844A8->objects[i].unk40;
    NEXT_TO(1, 0);
    if (i > -1)
        marks |= dword_7844A8->objects[i].unk40;
    NEXT_TO(-1, 1);
    if (i > -1)
        marks |= dword_7844A8->objects[i].unk40;
    NEXT_TO(0, 1);
    if (i > -1)
        marks |= dword_7844A8->objects[i].unk40;
    NEXT_TO(1, 1);
    if (i > -1)
        marks |= dword_7844A8->objects[i].unk40;
    return marks;
}

/* is there one at all next to the place */
static int sub_331610(int first, int last, int object, ItemPos pos)
{
    ItemPos at;
    int i;
    NEXT_TO(-1, -1);
    if (i > -1)
        return 1;
    NEXT_TO(0, -1);
    if (i > -1)
        return 1;
    NEXT_TO(1, -1);
    if (i > -1)
        return 1;
    NEXT_TO(-1, 0);
    if (i > -1)
        return 1;
    NEXT_TO(1, 0);
    if (i > -1)
        return 1;
    NEXT_TO(-1, 1);
    if (i > -1)
        return 1;
    NEXT_TO(0, 1);
    if (i > -1)
        return 1;
    NEXT_TO(1, 1);
    if (i > -1)
        return 1;
    return 0;
}

/* the mark of the object: that of its neighbours, or a new one when there are neighbours that have none yet */
int sub_331850(int object, char *used)
{
    MapTile *tile;
    ItemPos pos;
    int marks;
    if (dword_7844A8->objects[object].numTargets != 1)
        return 0;
    tile = dword_7844A8->objects[object].target[0].tile;
    pos.x = dword_7844A8->objects[object].target[0].pos.x + (int)tile->x;
    pos.y = dword_7844A8->objects[object].target[0].pos.y + (int)tile->y;
    pos.z = dword_7844A8->objects[object].target[0].pos.z + (int)tile->z;
    marks = sub_331330(0, object, object, pos);
    if (!marks && sub_331610(object + 1, dword_7844A8->numObjects, object, pos)) {
        marks = 1 << *used;
        (*used)++;
    }
    return marks;
}

/* a shape with a link downwards that is closed below */
int sub_331920(int type, int open)
{
    if (type < 45 && type >= 0) {
        TileShape *shape = dword_783F40[type];
        int i;
        for (i = 0; i < shape->numLinks; i++)
            if (shape->links[i].kind == 6)
                return (open & 0x9000000) == 0;
        return 0;
    }
    return 0;
}

int sub_331970(int type)
{
    return (dword_529510[type].flags >> 1) & 1;
}

int sub_331990(int open)
{
    if ((open & 0x1000000) && (open & 0x8000000))
        return 5;
    return open & 0x9000000 ? 4 : 1;
}

/* has the shape a cell with the bit 0x400000, in one layer or (-1) in any */
static int sub_3319C0(int type, int layer)
{
    int found = 0;
    TileShape *shape = &dword_529510[type];
    int i, count;

    if (layer != -1) {
        found = sub_247A0(shape, layer, 0x400000);
    } else {
        count = shape->height;
        for (i = 0; i < count; i++) {
            if (sub_247A0(shape, i, 0x400000)) {
                found = 1;
                break;
            }
        }
    }
    return found;
}


int sub_331A20(int type, int open)
{
    if (sub_3319C0(type, -1))
        return 1;
    return !sub_331920(type, open);
}

int sub_331A80(MapTile *tile)
{
    if (!tile)
        return 0;
    return !sub_331920(tile->type, OPEN(tile));
}

/* the cell under the cursor, seen from its tile, which is noted as the one under the cursor */
void sub_331AB0(ItemPos *pos)
{
    pos->x = (int)((dword_7BA260[dword_7BA9E0].cursorX - dword_783EE0) * dword_783DD4 + dword_783DD8);
    pos->y = (int)((dword_7BA260[dword_7BA9E0].cursorY - dword_783DC4) * dword_783F20 + dword_783CC0);
    pos->z = dword_7844A8->floor;
    dword_7844A8->hoverTile = mapTileAt(pos->x, pos->y, pos->z);
    if (dword_7844A8->hoverTile) {
        pos->x = (int)(pos->x - dword_7844A8->hoverTile->x);
        pos->y = (int)(pos->y - dword_7844A8->hoverTile->y);
        pos->z = (int)(pos->z - dword_7844A8->hoverTile->z);
    }
}

/* the same in the whole map */
void sub_331BE0(ItemPos *pos)
{
    pos->x = (int)((dword_7BA260[dword_7BA9E0].cursorX - dword_783EE0) * dword_783DD4 + dword_783DD8);
    pos->y = (int)((dword_7BA260[dword_7BA9E0].cursorY - dword_783DC4) * dword_783F20 + dword_783CC0);
    pos->z = dword_7844A8->floor;
}

int sub_331C70(ItemPos pos)
{
    return pos.x != NO_PLACE && pos.y != NO_PLACE && pos.z != NO_PLACE;
}

void sub_331CA0(ItemPos *pos)
{
    pos->x = NO_PLACE;
    pos->y = NO_PLACE;
    pos->z = NO_PLACE;
}

/* does an item that both functions know stand at a place of a tile that is open below */
static char sub_331CC0(MapTile *tile, Vec3 *pos)
{
    MapItem *item;
    if (tile && sub_331A20(tile->type, OPEN(tile))) {
        short x = (int)(pos->x - tile->x);
        short y = (int)(pos->y - tile->y);
        short z = (int)(pos->z - tile->z);
        for (item = tile->items; item; item = item->next)
            if (item->pos.x == x && item->pos.y == y && item->pos.z == z) {
                if (sub_2F7DC0(item->type) && sub_2F77E0(item->type))
                    return 1;
                return 0;
            }
    }
    return 0;
}

/* has the tile an item or an object on its lowest level */
char sub_331D50(MapTile *tile)
{
    MapItem *item;
    int i, k;
    if (!tile)
        return 0;
    for (item = tile->items; item; item = item->next)
        if (item->pos.z == 0)
            return 1;
    for (i = 0; i < dword_7844A8->numObjects; i++) {
        EditorObject *o = &dword_7844A8->objects[i];
        ObjectTarget *t = o->target;
        for (k = 0; k < o->numTargets; k++, t++)
            if (t->tile == tile && t->pos.z == 0)
                return 1;
    }
    return 0;
}

/* how many nodes of a type of tile have flag 0x40 */
int sub_331DD0(int type)
{
    int n = 0;
    PathNode *node = dword_789440[type]->node;
    int count = dword_785000[type]->numNodes;
    int i;
    for (i = 0; i < count; i++)
        n += ((unsigned int)node[i].flags >> 6) & 1;
    return n;
}

/* turns a cell of a tile by a number of quarters, from the rotation it has */
static void sub_331E10(MapTile *tile, int rot, int turns, ItemPos *pos)
{
    int i;
    for (i = 0; i < turns; i++) {
        int x = pos->x, y = pos->y;
        pos->x = tile->shape[rot]->depth - y - 1;
        pos->y = x;
        rot = (rot + 1) % 4;
    }
}

#define SQ(x) ((x) * (x))
#define SUM_SQ(x, y, z) (SQ(x) + SQ(y) + SQ(z))

/* is the tile one of those that are being moved */
static __inline int isHeld(MapTile *tile)
{
    MapTile *t;

    for (t = dword_7844A8->held; t; t = t->next)
        if (t == tile)
            return 1;
    return 0;
}

/* the number of the pickup node of a tile that is next to the middle of a cell, -1 none */
int sub_331E50(MapTile *tile, ItemPos pos)
{
    MapTile *t;
    TileNodes *nodes;
    TileShape *shape;
    Vec3 low, high, at;
    float best;
    int before, found, count;
    int i;

    if (!tile || isHeld(tile))
        return -1;
    if (pos.x != NO_PLACE && pos.y != NO_PLACE && pos.z != NO_PLACE) {
        before = 0;
        for (t = dword_78400C; t && t != tile; t = t->next) {
            int type = t->type;

            if (sub_331A20(type, OPEN(t)))
                before += dword_789440[type]->numNodes;
        }
        nodes = dword_789440[tile->type];
        count = nodes->numNodes;
        shape = tile->shape[tile->rot];
        if (pos.x < shape->width && pos.y < shape->depth && pos.z < shape->height) {
            best = 3.4028235e38f;
            found = 0;
            if (tile->rot)
                sub_331E10(tile, tile->rot, 4 - tile->rot, &pos);
            low.x = pos.x * 6.0f - 1.0f;
            low.y = pos.z * 5.0f - 0.1f;
            low.z = pos.y * 6.0f - 1.0f;
            high.x = low.x + 8.0f;
            high.y = low.y + 5.1f;
            high.z = low.z + 8.0f;
            at.x = pos.x * 6.0f + 3.0f;
            at.y = pos.z * 5.0f;
            at.z = pos.y * 6.0f + 3.0f;

            for (i = 0; i < count; i++) {
                if (nodes->node[i].pos.x > low.x && nodes->node[i].pos.x < high.x
                        && nodes->node[i].pos.y > low.y && nodes->node[i].pos.y < high.y
                        && nodes->node[i].pos.z > low.z && nodes->node[i].pos.z < high.z) {
                    float d = SUM_SQ(nodes->node[i].pos.x - at.x, nodes->node[i].pos.y - at.y, nodes->node[i].pos.z - at.z);

                    if (d < best) {
                        best = d;
                        found = i;
                    }
                }
            }
            return found + before + FIRST_PICKUP;
        }
    }
    return -1;
}

/* the cell in which the node with that number stands */
void sub_332330(MapTile *tile, ItemPos *pos, int node)
{
    int before = 0;
    MapTile *t;
    TileNodes *nodes;
    PathNode *n;
    int at;
    if (!tile) {
        sub_331CA0(pos);
        return;
    }
    if (node >= FIRST_PICKUP) {
        for (t = dword_78400C; t != tile; t = t->next) {
            int type = t->type;
            if (sub_331A20(type, OPEN(t)))
                before += dword_789440[type]->numNodes;
        }
        nodes = dword_789440[tile->type];
        n = nodes->node;
        at = node;
        at -= before;
        at -= FIRST_PICKUP;
        if (at < 0 || at >= nodes->numNodes) {
            sub_331CA0(pos);
            return;
        }
    } else {
        for (t = tile->next; t; t = t->next) {
            int type = t->type;
            if (sub_331A20(type, OPEN(t)))
                before += dword_785000[type]->numNodes;
        }
        nodes = dword_785000[tile->type];
        n = nodes->node;
        at = node;
        at -= before;
        at -= FIRST_NODE;
        if (at < 0 || at >= nodes->numNodes) {
            sub_331CA0(pos);
            return;
        }
    }
    pos->x = (int)(n[at].pos.x * 0.16666667f);
    pos->y = (int)(n[at].pos.z * 0.16666667f);
    pos->z = (int)(n[at].pos.y * 0.2f);
    if (tile->rot)
        sub_331E10(tile, 0, tile->rot, pos);
}

/* FORM UNCERTAIN: shown is that the kind of the tile is read a second time in the second branch, in front of the call (0x3324E5). In what was tried, our compiler did so only when the field is named there as an
   index before it goes into `type`; straight into a local it was taken from the flags test. sub_3257A0 names a field as an index twice and has the same picture. That it was this table,
   and that the place in it had a name, is a guess: another table or a helper that takes the list and the tile would give the same.
   The number that a node of a tile has in the whole map */
int sub_332490(int id, MapTile *tile)
{
    int before = 0;
    MapTile *t;
    for (t = dword_78400C; t; t = t->next) {
        if (t == tile)
            break;
        if (dword_529510[t->type].flags & 2) {
            before += sub_331990(OPEN(t));
        } else {
            TileNodes **entry = &dword_785000[t->type];
            int type = t->type;
            if (sub_331A20(type, OPEN(t)))
                before += (*entry)->numNodes;
        }
    }
    if (t == tile) {
        TileNodes *nodes = dword_785000[t->type];
        PathNode *n = nodes->node;
        int i;
        for (i = 0; i < nodes->numNodes; i++)
            if (n[i].id == id)
                return i + before + FIRST_NODE;
    }
    return id + before;
}

static __inline float sumSq(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

/* The node of a kind of tile nearest to one side of a cell, 0 none, and its height. Sides: 1 to 4 below, left, above(?), right; 6 the corner */
int sub_332560(int type, unsigned short side, float x, float y, float z, int open, float *height)
{
    TileNodes *nodes = dword_785000[type];
    int id = 0, count = dword_785000[type]->numNodes, i;
    float best = 3.4028235e38f;
    Vec3 at, low, high;
    switch (side) {
    case 1:
        low.x = x * 6.0f;
        low.y = z * 5.0f;
        low.z = y * 6.0f;
        at.x = x * 6.0f + 3.0f;
        at.y = z * 5.0f;
        at.z = y * 6.0f;
        high.x = x * 6.0f + 6.0f;
        high.y = z * 5.0f + 5.0f;
        high.z = y * 6.0f + 6.0f;
        break;
    case 3:
        low.x = x * 6.0f;
        low.y = z * 5.0f;
        low.z = y * 6.0f - 6.0f;
        at.x = x * 6.0f + 3.0f;
        at.y = z * 5.0f;
        at.z = y * 6.0f;
        high.x = x * 6.0f + 6.0f;
        high.y = z * 5.0f + 5.0f;
        high.z = y * 6.0f;
        break;
    case 2:
        low.x = x * 6.0f - 6.0f;
        low.y = z * 5.0f;
        low.z = y * 6.0f;
        at.x = x * 6.0f;
        at.y = z * 5.0f;
        at.z = y * 6.0f + 3.0f;
        high.x = x * 6.0f;
        high.y = z * 5.0f + 5.0f;
        high.z = y * 6.0f + 6.0f;
        break;
    case 4:
        low.x = x * 6.0f;
        low.y = z * 5.0f;
        low.z = y * 6.0f;
        at.x = x * 6.0f;
        at.y = z * 5.0f;
        at.z = y * 6.0f + 3.0f;
        high.x = x * 6.0f + 6.0f;
        high.y = z * 5.0f + 5.0f;
        high.z = y * 6.0f + 6.0f;
        break;
    case 6:
        low.x = x * 6.0f - 6.0f;
        low.y = z * 5.0f;
        low.z = y * 6.0f - 6.0f;
        at.x = x * 6.0f;
        at.y = z * 5.0f;
        at.z = y * 6.0f;
        high.x = x * 6.0f + 6.0f;
        high.y = z * 5.0f + 5.0f;
        high.z = y * 6.0f + 3.0f;
        break;
    }
    if (dword_529510[type].flags & 2)
        count = sub_331990(open);
    for (i = 0; i < count; i++) {
        PathNode *n = &nodes->node[i];
        float nx = n->pos.x, ny = n->pos.y, nz = n->pos.z;
        if (ny > low.y && ny < high.y && nx > low.x && nx < high.x && nz > low.z && nz < high.z) {
            float d = sumSq(nx - at.x, ny - at.y, nz - at.z);
            if (d < best) {
                id = n->id;
                best = d;
                *height = ny;
                if ((dword_529510[type].flags & 2) && (open & 0x1000000) && !(open & 0x8000000))
                    *height = 0.5f;
            }
        }
    }
    return id;
}

/* turns a place of a tile and a side back to the shape that is not turned */
void sub_332C30(MapTile *tile, unsigned short *side, Vec3 *pos)
{
    unsigned short s = *side;
    float x = pos->x, y = pos->y;
    int count = 4 - tile->rot;
    int i;
    for (i = 0; i < count; i++) {
        float old = x;
        x = tile->shape[tile->rot + i]->depth - y;
        if (!(s & 1))
            x -= 1.0f;
        y = old;
        s = s < 4 ? s + 1 : 1;
    }
    pos->x = x;
    pos->y = y;
    *side = s;
}

/* the way between two tiles of the kind with flag 2 */
int sub_332D70(MapTile *tile, MapTile *other, SavedLink *out)
{
    if (tile && other && (dword_529510[tile->type].flags & 2) && (dword_529510[other->type].flags & 2)) {
        out->unk00 = sub_332490(1004, tile);
        out->unk02 = sub_332490(1001, other);
        out->unk04 = 0;
        return 1;
    }
    return 0;
}

#define DIST_SQ(a, b) ((SQ((a).x - (b).x)) + (SQ((a).y - (b).y)) + (SQ((a).z - (b).z)))

/* The two nodes next to the corner of four cells, for the kinds 11 to 14 */
int sub_332DF0(MapTile *tile, unsigned short side, float x, float y, float z, SavedLink *link)
{
    Vec3 p;
    TileNodes *nodes = dword_785000[tile->type];
    int count = nodes->numNodes;
    float best = 3.4028235e38f;
    int first = 0, id = 0, i;
    Vec3 low, high, at;
    p.x = x - tile->x;
    p.y = y - tile->y;
    p.z = z - tile->z;
    switch (side) {
    case 11:
    case 12:
    case 13:
    case 14:
    p.x += 0.5f;
    p.y += 0.5f;
    low.x = (p.x - 0.75f) * 6.0f;
    low.y = p.z * 5.0f;
    low.z = (p.y - 0.75f) * 6.0f;
    high.x = (p.x + 0.75f) * 6.0f;
    high.y = (p.z + 1.0f) * 5.0f;
    high.z = (p.y + 0.75f) * 6.0f;
    at.x = p.x * 6.0f;
    at.y = p.z * 5.0f;
    at.z = p.y * 6.0f;
    for (i = 0; i < count; i++) {
        PathNode *n = &nodes->node[i];
        if (n->pos.y > low.y && n->pos.y < high.y && n->pos.x > low.x && n->pos.x < high.x && n->pos.z > low.z && n->pos.z < high.z) {
            float d = DIST_SQ(n->pos, at);
            if (d < best) {
                id = n->id;
                best = d;
                first = i;
            }
        }
    }
    link->unk00 = sub_332490(id, tile);
    best = 3.4028235e38f;
    id = 0;
    for (i = 0; i < count; i++) {
        PathNode *n = &nodes->node[i];
        if (i != first && n->pos.y > low.y && n->pos.y < high.y && n->pos.x > low.x && n->pos.x < high.x && n->pos.z > low.z && n->pos.z < high.z) {
            float d = DIST_SQ(n->pos, at);
            if (d < best) {
                id = n->id;
                best = d;
            }
        }
    }
    link->unk02 = sub_332490(id, tile);
        return 1;
    }
    return 0;
}

/* NONMATCHING: 2 of 93 instructions: two loads in front of the loop are exchanged. Differential test INCOMPLETE (seeds 1, 77, 5303: instruction limit, 65% reached), no run different.
   The node of a shape next to the middle of a cell: its number, -1 none; and a copy */
static int sub_333590(int type, int x, int y, int z, PathNode *out)
{
    TileNodes *nodes = dword_785000[type];
    Vec3 at, low, high;
    float best = 3.4028235e38f;
    int id = 0, i;
    low.x = x * 6.0f;
    low.z = y * 6.0f;
    low.y = z * 5.0f;
    at.x = low.x + 3.0f;
    at.z = low.z + 3.0f;
    high.x = low.x + 6.0f;
    high.y = low.y + 5.0f;
    high.z = low.z + 6.0f;
    at.y = high.y;
    for (i = 0; i < nodes->numNodes; i++) {
        PathNode *n = &nodes->node[i];
        if (n->pos.x > low.x && n->pos.x < high.x && n->pos.y > low.y && n->pos.y < high.y && n->pos.z > low.z && n->pos.z < high.z && n->pos.y < at.y) {
            float z = n->pos.z - at.z, y = n->pos.y - at.y, x = n->pos.x - at.x;
            float d = (y * y) + (x * x + z * z);
            if (d < best) {
                best = d;
                id = n->id;
                *out = *n;
            }
        }
    }
    return id;
}


/* Two links for each cell with a ladder(?) */
int sub_333700(int type)
{
    TileShape *shape = &dword_529510[type];
    int **layers = shape->cells;
    int n = 0;
    int x, y, z;
    for (z = 0; z < shape->height; z++)
        for (y = 0; y < shape->depth; y++)
            for (x = 0; x < shape->width; x++)
                n += ((unsigned int)layers[z][y * shape->width + x] >> 21) & 2;
    return n;
}

/* where a place in whole numbers lies in its tile */
static __forceinline void placeIn(MapTile *tile, int x, int y, int z, int *spot)
{
    spot[0] = (int)(x - tile->x);
    spot[1] = (int)(y - tile->y);
    spot[2] = (int)(z - tile->z);
}

/* the node of a place in a tile */
static __forceinline int nodeAt(MapTile *tile, int x, int y, int z, PathNode *node)
{
    ItemPos at;
    int cell[3];

    at.x = x;
    at.y = y;
    at.z = z;
    sub_2FE940(tile, &at);
    cell[0] = at.x;
    cell[1] = at.y;
    cell[2] = at.z;
    return sub_333590(tile->type, cell[0], cell[1], cell[2], node);
}

/* NONMATCHING: registers in the search of the second half (the cell is held in edi, in the original in eax, and k on the stack); all in front of it and behind it is the same.
   Differential test INCOMPLETE with seeds 1, 77 and 5303; an older text stopped at a closed cell, the original goes on.
   A link goes down from a place outside of its tile: to the node where it lands */
static void sub_333780(Vec3 *pos, SavedLink *link)
{
    int found = 0;
    Vec3 from;
    MapTile *tile;
    int down;
    int id;

    from.x = pos->x;
    from.y = pos->y;
    from.z = pos->z - 1.0f;
    tile = mapTileAt(from.x, from.y, from.z);
    down = sub_331920(tile->type, OPEN(tile));

    while (!found && down) {
        TileShape *shape = tile->shape[tile->rot];
        int cx = (int)(from.x - tile->x), cy = (int)(from.y - tile->y), cz = (int)(from.z - tile->z);
        for (; cz > -1; cz--) {
            unsigned int cell = shape->cells[cz][shape->width * cy + cx];
            /* a closed cell is passed by, the way down goes on through it */
            down = (cell >> 22) & 1;
            if (!(cell & 0x1000) && down) {
                found = 1;
                break;
            }
            from.z -= 1.0f;
        }
        if (!found) {
            tile = mapTileAt(from.x, from.y, from.z);
            down = sub_331920(tile->type, OPEN(tile));
        }
    }
    if (dword_785000[tile->type]->numNodes) {
        if (found) {
            int spot[3];
            PathNode node;
            spot[0] = (int)(from.x - tile->x);
            spot[1] = (int)(from.y - tile->y);
            spot[2] = (int)(from.z - tile->z);
            id = nodeAt(tile, spot[0], spot[1], spot[2], &node);
            link->unk02 = sub_332490(id, tile);
        } else {
            TileShape *shape = tile->shape[tile->rot];
            int k = shape->height - 1;
            int level = (int)(k + tile->z);
            int spot[3];
            PathNode node;
            placeIn(tile, (int)from.x, (int)from.y, level, spot);
            for (; k > -1; k--) {
                int cell;
                placeIn(tile, (int)from.x, (int)from.y, level, spot);
                cell = shape->cells[k][shape->width * spot[1] + spot[0]];
                if (!(cell & 0x1000) || (cell & 0x400000))
                    break;
                level--;
            }
            id = nodeAt(tile, spot[0], spot[1], spot[2], &node);
            link->unk02 = sub_332490(id, tile);
        }
        if (link->unk02 >= FIRST_NODE)
            link->unk04 = 1;
    }
}

/* the cell on one side of another, 0 outside of the tile */
static int sub_333A50(TileShape *shape, int side, int *cell, int *out)
{
    int x = 0, y = 0;
    int flags = 0;

    switch (side) {
    case 1:
        x = 0;
        y = -1;
        break;
    case 2:
        x = 1;
        y = 0;
        break;
    case 3:
        x = 0;
        y = 1;
        break;
    case 4:
        x = -1;
        y = 0;
        break;
    }
    out[0] = cell[0] + x;
    out[1] = cell[1] + y;
    out[2] = cell[2];
    if (out[0] >= 0 && out[1] >= 0 && out[2] >= 0 && out[0] < shape->width && out[1] < shape->depth && out[2] < shape->height)
        flags = shape->cells[out[2]][shape->width * out[1] + out[0]];
    return flags;
}

static __inline float absBits(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* can one drop from a height to a place: it is near, or there is room above it */
static int sub_333AF0(Vec3 *pos, float height)
{
    MapTile *tile;
    int below, cell;
    if (height - pos->z * 5.0f > 1.55f) {
        tile = mapTileAt(pos->x, pos->y, pos->z + 1.0f);
        below = tile ? sub_331920(tile->type, OPEN(tile)) : 0;
        cell = sub_2F8140(pos->x, pos->y, pos->z + 1.0f);
        if (below)
            return 1;
        if (tile && (cell & 0x1000) && !(cell & 0x40))
            return 1;
        return 0;
    }
    return 1;
}

/* the link from a side of a cell to the cell next to it: the numbers of both nodes; 0 when there is none */
int sub_333BA0(MapTile *tile, unsigned short side, float x, float y, float z, SavedLink *link)
{
    int open = 0;
    int cell, other;
    unsigned short back;
    Vec3 pos, next;
    float height, height2;
    MapTile *there, *below;
    if (dword_529510[tile->type].flags & 2)
        open = OPEN(tile);
    if (!sub_331A20(tile->type, OPEN(tile)))
        return 0;
    link->unk00 = 0;
    link->unk02 = 0;
    switch (side) {
    case 1:
    case 7:
        pos.x = x + 0.5f;
        pos.y = y + 0.5f;
        pos.z = z;
        next.x = x + 0.5f;
        next.y = y - 0.5f;
        next.z = z;
        back = 3;
        break;
    case 2:
    case 8:
        pos.x = x - 0.5f;
        pos.y = y + 0.5f;
        pos.z = z;
        next.x = x + 0.5f;
        next.y = y + 0.5f;
        next.z = z;
        back = 4;
        break;
    case 3:
    case 9:
        pos.x = x + 0.5f;
        pos.y = y - 0.5f;
        pos.z = z;
        next.x = x + 0.5f;
        next.y = y + 0.5f;
        next.z = z;
        back = 1;
        break;
    case 4:
    case 10:
        pos.x = x + 0.5f;
        pos.y = y + 0.5f;
        pos.z = z;
        next.x = x - 0.5f;
        next.y = y + 0.5f;
        next.z = z;
        back = 2;
        break;
    case 11:
    case 12:
    case 13:
    case 14:
        return sub_332DF0(tile, side, x, y, z, link);
    default:
        return 0;
    }
    cell = sub_2F8140(pos.x, pos.y, pos.z);
    other = sub_2F8140(next.x, next.y, next.z);
    if (!cell || !other || (cell & 0x4000) || (other & 0x4000) || sub_331CC0(tile, &pos))
        return 0;
    if ((cell & 0x1000) && !(cell & 0x40)) {
        Vec3 at;
        unsigned short from;
        int under = sub_2F8140(pos.x, pos.y, z - 1.0f);
        if (!(under & 0xF00))
            return 0;
        if (!((side == 1 && (under & 0x200)) || (side == 3 && (under & 0x800)) || (side == 2 && (under & 0x400)) || (side == 4 && (under & 0x100))))
            return 0;
        from = side;
        at.x = x - tile->x;
        at.y = y - tile->y;
        at.z = z - tile->z - 0.8f;
        if (tile->rot)
            sub_332C30(tile, &from, &at);
        link->unk00 = sub_332490(sub_332560(tile->type, from, at.x, at.y, at.z, open, &height), tile);
        if (link->unk00 < FIRST_NODE)
            return 0;
    } else {
        Vec3 at;
        unsigned short from = side;
        at.x = x - tile->x;
        at.y = y - tile->y;
        at.z = z - tile->z;
        if (tile->rot)
            sub_332C30(tile, &from, &at);
        if ((dword_529510[tile->type].flags & 2) && (cell & 0x400000))
            at.z += 0.5f;
        link->unk00 = sub_332490(sub_332560(tile->type, from, at.x, at.y, at.z, open, &height), tile);
    }
    height += tile->z * 5.0f;
    there = mapTileAt(next.x, next.y, z);
    below = mapTileAt(next.x, next.y, z - 1.0f);
    {
        Vec3 at;
        if (below) {
            at.x = (int)next.x - below->x;
            at.y = (int)next.y - below->y;
            at.z = 0.0f;
        }
        if (sub_331CC0(there, &next))
            return 0;
        if (below && (dword_529510[below->type].flags & 2) && (OPEN(below) & 0x8000000)) {
            TileShape *shape = below->shape[below->rot];
            if (shape->cells[(int)at.z][shape->width * (int)at.y + (int)at.x] & 0x800000)
                return 0;
        }
    }
    if ((((other & 0x1000) && !(other & 0x40)) || z == there->z) && sub_331920(there->type, OPEN(there))) {
        sub_333780(&next, link);
        if (link->unk02 >= FIRST_NODE && !sub_333AF0(&next, height))
            return 0;
    } else if ((other & 0x1000) && !(other & 0x40)) {
        Vec3 at;
        unsigned short from;
        if (!dword_529510[there->type].cost[0])
            return 0;
        next.z = z - 1.0f;
        other = sub_2F8140(next.x, next.y, next.z);
        below = mapTileAt(next.x, next.y, next.z);
        if (!other || (other & 0x1000) || sub_331CC0(below, &next))
            return 0;
        from = back;
        link->unk02 = 0;
        if (other & 0xF00) {
            if ((side == 1 && (other & 0x800)) || (side == 3 && (other & 0x200)) || (side == 2 && (other & 0x100)) || (side == 4 && (other & 0x400))) {
                at.x = x - below->x;
                at.y = y - below->y;
                at.z = z - below->z - 0.8f;
                if (below->rot)
                    sub_332C30(below, &from, &at);
                link->unk02 = sub_332490(sub_332560(below->type, from, at.x, at.y, at.z, 0, &height2), below);
                link->unk04 = 0;
            }
        }
        if (link->unk02 < FIRST_NODE) {
            at.x = x - below->x;
            at.y = y - below->y;
            at.z = z - below->z - 1.0f;
            if (below->rot)
                sub_332C30(below, &from, &at);
            link->unk02 = sub_332490(sub_332560(below->type, from, at.x, at.y, at.z, 0, &height2), below);
            link->unk04 = 1;
        }
        height2 += below->z * 5.0f;
        if (link->unk02 > FIRST_NODE - 1 && link->unk00 > FIRST_NODE - 1 && absBits(height - height2) > 0.1f) {
            next.z += 1.0f;
            if (!sub_333AF0(&next, height))
                return 0;
            link->unk04 = 1;
        }
    } else {
        Vec3 at;
        unsigned short from = back;
        int openThere = 0;
        float fall;
        if (dword_529510[there->type].flags & 2)
            openThere = OPEN(there);
        there = mapTileAt(next.x, next.y, z);
        at.x = x - there->x;
        at.y = y - there->y;
        at.z = z - there->z;
        if (there->rot)
            sub_332C30(there, &from, &at);
        link->unk02 = sub_332490(sub_332560(there->type, from, at.x, at.y, at.z, openThere, &height2), there);
        height2 += there->z * 5.0f;
        fall = height - height2;
        if (fall <= -0.1f)
            return 0;
        if (fall > 0.3f) {
            if (!sub_333AF0(&next, height))
                return 0;
            link->unk04 = 1;
        } else
            link->unk04 = 0;
    }
    return link->unk02 > FIRST_NODE - 1 && link->unk00 > FIRST_NODE - 1;
}

/* May an entry of the first list stand between a cell and its neighbour, to the left (kind odd) or below */
int sub_3344E0(ItemPos pos, int kind)
{
    Vec3 a, b;
    MapTile *tile, *other;
    int i, cell, next;
    for (i = 0; i < dword_7844A8->list[0].total; i++) {
        PlacedEntry *e = &dword_7844A8->list[0].entry[i];
        if (pos.x == e->x && pos.y == e->y && pos.z == e->z && kind % 2 == e->unk06 % 2)
            return 0;
    }
    if (kind & 1) {
        a.x = pos.x + 0.5f;
        a.y = pos.y + 0.5f;
        a.z = pos.z;
        b.x = pos.x + 0.5f;
        b.y = pos.y - 0.5f;
        b.z = pos.z;
    } else {
        a.x = pos.x + 0.5f;
        a.y = pos.y + 0.5f;
        a.z = pos.z;
        b.x = pos.x - 0.5f;
        b.y = pos.y + 0.5f;
        b.z = pos.z;
    }
    tile = mapTileAt(a.x, a.y, a.z);
    other = mapTileAt(b.x, b.y, b.z);
    if (!tile || !other)
        return 0;
    if ((dword_529510[tile->type].flags & 2) || (dword_529510[other->type].flags & 2))
        return 0;
    if (tile == other)
        return 1;
    cell = sub_2F8140(a.x, a.y, a.z);
    next = sub_2F8140(b.x, b.y, b.z);
    if (kind & 1) {
        if (!(cell & 1) || !(next & 4))
            return 0;
    } else {
        if (!(cell & 8) || !(next & 2))
            return 0;
    }
    if ((cell & 0x1000) && (next & 0x1000))
        return 0;
    if ((cell & 0x80) || (next & 0x80))
        return 0;
    if (cell & 0xF00) {
        if (kind & 1) {
            if (!(cell & 0x200))
                return 0;
        } else {
            if (!(cell & 0x100))
                return 0;
        }
    }
    if (next & 0xF00) {
        if (kind & 1) {
            if (!(next & 0x800))
                return 0;
        } else {
            if (!(next & 0x400))
                return 0;
        }
    }
    return 1;
}

int sub_3346E0(SavedLink *link)
{
    return link->unk00 >= FIRST_NODE && link->unk02 >= FIRST_NODE;
}

void sub_334700(SavedLink *link)
{
    memset(link, 0, sizeof(*link));
}

void sub_334710(void)
{
    int i;
    for (i = 0; i < 45; i++)
        sub_330DF0(i, 0);
}

int sub_334730(MapTile *tile, int layer)
{
    if (sub_3319C0(tile->type, layer))
        return 1;
    return !sub_331920(tile->type, OPEN(tile));
}

/* May something be put into that cell of a tile */
char sub_334770(MapTile *tile, ItemPos pos)
{
    MapItem *item;
    Editor *editor;
    int i, k;
    if (pos.x == NO_PLACE || pos.y == NO_PLACE || pos.z == NO_PLACE)
        return 0;
    if (!tile)
        return 0;
    editor = dword_7844A8;
    if (!sub_3319C0(tile->type, abs((int)(editor->floor - tile->z)))) {
        if (sub_331920(tile->type, OPEN(tile)))
            return 0;
        editor = dword_7844A8;              /* the original reads it again here, and only on this way (0x3347F9) */
    }
    {
        TileShape *shape = tile->shape[tile->rot];
        int cell = shape->cells[pos.z][shape->width * pos.y + pos.x];
        if ((cell & 0x1FC0) && !(cell & 0x2000))
            return 0;
    }
    for (item = tile->items; item; item = item->next)
        if (item->pos.x == pos.x && item->pos.y == pos.y && item->pos.z == pos.z)
            return 0;
    for (i = 0; i < editor->numObjects; i++) {
        EditorObject *o = &editor->objects[i];
        ObjectTarget *at = o->target;
        for (k = 0; k < o->numTargets; k++, at++)
            if (at->tile == tile && at->pos.x == pos.x && at->pos.y == pos.y && at->pos.z == pos.z)
                return 0;
    }
    return 1;
}

/* the same with a place in the whole map */
char sub_3348C0(ItemPos pos)
{
    MapTile *tile = mapTileAt(pos.x, pos.y, pos.z);
    if (tile) {
        ItemPos at;
        at.x = pos.x - (int)tile->x;
        at.y = pos.y - (int)tile->y;
        at.z = pos.z - (int)tile->z;
        return sub_334770(tile, at);
    }
    return 0;
}

/* how many nodes stand in a cell of a tile */
int sub_334950(MapTile *tile, ItemPos pos)
{
    TileNodes *nodes = dword_785000[tile->type];
    Vec3 low, high;
    ItemPos at;
    int n = 0, i;
    at.x = pos.x;
    at.y = pos.y;
    at.z = pos.z;
    if (tile->rot)
        sub_331E10(tile, tile->rot, 4 - tile->rot, &at);
    low.x = at.x * 6.0f;
    low.y = at.z * 5.0f;
    low.z = at.y * 6.0f;
    high.x = low.x + 6.0f;
    high.y = low.y + 5.0f;
    high.z = low.z + 6.0f;
    for (i = 0; i < nodes->numNodes; i++) {
        PathNode *node = &nodes->node[i];
        if (node->pos.y > low.y && node->pos.y < high.y && node->pos.x > low.x && node->pos.x < high.x && node->pos.z > low.z && node->pos.z < high.z)
            n++;
    }
    return n;
}

/* the same with their numbers */
int sub_334B20(MapTile *tile, ItemPos pos, int *ids)
{
    PathNode *nodes = dword_785000[tile->type]->node;
    Vec3 low, high;
    ItemPos at;
    int n = 0, i, first;
    at.x = pos.x;
    at.y = pos.y;
    at.z = pos.z;
    if (tile->rot)
        sub_331E10(tile, tile->rot, 4 - tile->rot, &at);
    low.x = at.x * 6.0f;
    low.y = at.z * 5.0f;
    low.z = at.y * 6.0f;
    high.x = low.x + 6.0f;
    high.y = low.y + 5.0f;
    high.z = low.z + 6.0f;
    first = sub_332490(FIRST_NODE, tile);
    for (i = 0; i < dword_785000[tile->type]->numNodes; i++) {
        PathNode *node = &nodes[i];
        if (node->pos.y > low.y && node->pos.y < high.y && node->pos.x > low.x && node->pos.x < high.x && node->pos.z > low.z && node->pos.z < high.z)
            ids[n++] = i + first;
    }
    return n;
}

/* the links from a node to the four sides of its cell */
static void sub_334C70(int id, MapTile *tile, int *cell, SavedTile *out)
{
    TileShape *shape = tile->shape[tile->rot];
    int side;
    for (side = 1; side < 5; side++) {
        int next[3] = { 0, 0, 0 };
        int c = sub_333A50(shape, side, cell, next);
        SavedLink *link = &out->links[out->numLinks];
        link->unk00 = id;
        link->unk02 = 0;
        if (c && (c & 0x1000) && !(c & 0x40)) {
            Vec3 at;
            at.x = next[0] + tile->x;
            at.y = next[1] + tile->y;
            at.z = next[2] + tile->z;
            sub_333780(&at, link);
        }
        if (sub_3346E0(link)) {
            link->unk04 = 1;
            out->numLinks++;
        }
    }
}

/* turn a cell as its tile is turned: sub_2FE940 with whole numbers */
static __forceinline void turnCell(MapTile *tile, int *cell)
{
    ItemPos at;
    at.x = cell[0];
    at.y = cell[1];
    at.z = cell[2];
    sub_2FE940(tile, &at);
    cell[0] = at.x;
    cell[1] = at.y;
    cell[2] = at.z;
}

static __forceinline int nodeIsPlain(MapTile *tile, int x, int y, int z)
{
    PathNode node;
    int cell[3];

    cell[0] = x;
    cell[1] = y;
    cell[2] = z;
    turnCell(tile, cell);
    sub_333590(tile->type, cell[0], cell[1], cell[2], &node);
    return !(node.flags & 0x80000000);
}

/* The links that go down through the cells with a ladder(?) */
void sub_334D50(MapTile *tile, SavedTile *out)
{
    TileShape *shape = tile->shape[tile->rot];
    int x, y, z;
    z = shape->height;
    while (z--)
        for (y = 0; y < shape->depth; y++)
            for (x = 0; x < shape->width; x++)
                if ((shape->cells[z][y * shape->width + x] & 0x400000) && nodeIsPlain(tile, x, y, z)) {
                    PathNode node;
                    int cell[3];
                    int id;
                    cell[0] = x;
                    cell[1] = y;
                    cell[2] = z;
                    id = nodeAt(tile, x, y, z, &node);
                    id = sub_332490(id, tile);
                    sub_334C70(id, tile, cell, out);
                }
}
