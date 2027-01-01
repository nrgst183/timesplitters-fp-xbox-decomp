#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "level.h"
#include "loadList.h"
#include "maths.h"
#include "menu.h"
#include "profile.h"
#include "weapons.h"
#include "system.h"
#include "text.h"
#include "texture.h"
#include "../m/mapFile.h"
#include "tileNodes.h"
#include "menulook.h"
#include "lesson.h"
#include "maptiles.h"
#include "blocks.h"
#include "net.h"
#include "sound.h"
#include "loading.h"
#include "nearby.h"
#include "panels.h"
#include "uicalls.h"
#include "mapcalls.h"
#include "menucalls.h"

/* map maker: start-up, lookups by id and memory use of the map */

/* fields that the shared structs do not have yet */
#define ED_NEW_ITEM (&dword_7844A8->newItem)    /* item to place, type -1 = none */
#define ED_FLOOR    dword_7844A8->floor
#define ED_STEP     dword_7844A8->step
#define ED_NUM_ZONES dword_7844A8->list[0].total
#define ZONE(i)     (&dword_7844A8->list[0].entry[i])                       /* x, y, z shorts at 0, 2, 4; id at 0x0A */
#define TILE_FLAGS(t) U8(t, 0x14)                                   /* 2 = selected */
#define SHAPE_FLAGS(s) U8(s, 0x12)
#define FOCUSED()   menuGetFocused(dword_7BA260[dword_7BA9E0].root)

extern int dword_762D68;

void  sub_311BC0(void), sub_334710(void), sub_311FB0(int);
int   sub_2F7880(int item, void *map), sub_2F78D0(int item, void *map);
int   sub_334950(MapTile *, ItemPos);
int sub_331DD0(int);
void sub_336600(void), sub_32CAB0(void);
int stageUnk0E(int);
int   sub_6A660(int);
void  sub_331CA0(ItemPos *);
void  groupSaveLights(EditorGroup *);
int   actionIndex(EditorAction *), objectiveHasAction(int, int), sub_31E6E0(int);
void  sub_2FB8D0(void), sub_2F92E0(void);
void  sub_2FB7B0(), sub_2FB830(), sub_2FB6B0(), sub_2FB5E0(), sub_2FB6D0(), sub_2FB5C0(), sub_2FB700(), sub_2FB670();

/* the record of a map as it is saved, 16 bytes at least */
typedef struct SavedScore {
    unsigned char unk00;
    int   unk04, unk08;
    unsigned char unk0C, unk0D;
} SavedScore;

extern int   dword_783DE4, dword_783CCC;
extern float dword_783DE0;
static char  byte_762C30[128];
static int   dword_762ADC;                  /* width of the window that was open last */

char  sub_331D50(MapTile *tile);
int  *sub_311920(void);
int   sub_31BD70(void), sub_31D360(void), sub_3226E0(void), sub_325AA0(void);

/* chunk 0xC77671: what lies behind Editor.objectCopy */
typedef struct SavedExtra { char unk00; int unk04, unk08; char unk0C, unk0D; } SavedExtra;
typedef struct SavedUsers { unsigned char user[2][4]; } SavedUsers;     /* chunk 0xC77670: a byte for each EditorUser */
extern Colours dword_783A80;
extern int dword_762CB8;                    /* areas of all tiles */
extern SavedExtra dword_762C20;
/* the look of menus, src/c/menustyle.c */

void sub_71590(Rect *rect), sub_77720(void);
void sub_74BF0(int *list, int kind, int *values, int count);
int   sub_81470(), sub_86130();
int   sub_2FC030(Menu *a);
void  sub_30B480(Menu *menu);
void  sub_31DF30(Menu *item);
void sub_312D60(void), sub_3132D0(void), sub_32CCB0(void), sub_334EB0(void), sub_3366A0(void), sub_3381A0(void);
extern int   unk_7842C0[122], unk_7840C0[122];     /* a screen without a menu, and its list of values: sub_70C30, sub_70C50. Both are the same record: a count, 60 ids, a kind at 0xF4, 60 values at 0xF8 */
extern float dword_7844AC, flt_783B80[3];
extern Colours dword_52DEE0;                /* the colours a new map starts with */
extern TileLight dword_783A60;


int mapCountItemsInList(MapItem *item, int kind);
int sub_311910(void);
EditorObject *editorObjectFindPlayer(void);
void  sub_31DA60(void), sub_31DA90(void);
unsigned char sub_31DCD0(int *in);
void  sub_320E50(TileLight *out, int n), sub_321000(ItemPos *out, int n);
EditorAction *sub_322150(int group);
int   sub_322750(MapItem *item);
int   sub_331850(int object, char *used);
int   sub_331E50(MapTile *tile, ItemPos pos);
int   sub_3346E0(SavedLink *link);
void  mapReset(void), sub_2F9E90(void), sub_321D10(void), sub_70C50(int *list);
void sub_31E160(void);
void groupSaveAllLights(void);
int   sub_321C00(void);
void  sub_325610(void);
void  sub_332330(MapTile *tile, ItemPos *pos, int node);
void  sub_334700(SavedLink *link);

int   sub_332D70(MapTile *tile, MapTile *other, SavedLink *out);
int   sub_333BA0(MapTile *tile, unsigned short kind, float x, float y, float z, SavedLink *out);
void  sub_334D50(MapTile *tile, SavedTile *out);

/* remembers the present view, as sub_2F7A20 */
static __inline void viewStore(void)
{
    dword_7840A0.unk00[0] = (float)dword_783EE0;
    dword_7840A0.unk00[1] = (float)dword_783DC4;
    dword_7840A0.unk00[2] = (float)dword_783DE4;
    dword_7840A0.unk00[3] = (float)dword_783CCC;
    dword_7840A0.unk00[4] = dword_783DD8;
    dword_7840A0.unk00[5] = dword_783CC0;
    dword_7840A0.unk00[6] = dword_783DE0;
    dword_7840A0.floor = dword_7844A8->floor;
}

extern char  byte_7850C0[6][45][64];        /* names of the files by tile set */
extern Mtx   unk_528CA8[4], unk_528DA8[4];
extern char  dword_7B67A0[];                /* by node: reached by sub_9A630 */
int   sub_332490(int id, MapTile *tile);
int   sub_334B20(MapTile *tile, ItemPos pos, int *ids);
void  sub_9A630(int node, int first, int last, PathNode *nodes, int firstLink, int lastLink, PathLink *links);

/* first usable node of an area, or -1 */
static __inline int firstNode(PathNode *node, int count, int area)
{
    int i;

    for (i = 0; i < count; i++)
        if (node[i].index == area && (node[i].flags & 1))
            return i;
    return -1;
}

/* the path nodes of a tile (the file named byte_7850C0[shape->unk11 - 1]) with the item nodes of the tile taken out; returns the number of
   separate areas they make */
static int sub_2FA150(SavedTile *saved, MapTile *tile)
{
    Mtx mtx;
    int ids[32], taken[32], blocked[32];
    PathNode node[32];
    PathLink link[128];
    int numTaken = 0, numBlocked = 0;
    TileShape *s = &dword_529510[saved->type];
    int joined = sub_331A20(saved->type, saved->open);
    int closed = joined && sub_331920(saved->type, saved->open);
    int first = sub_332490(1001, tile) - 1001;
    TileNodes *file = sub_630C0(byte_7850C0[0][s->unk11 - 1])->data;
    int numNodes = file->numNodes;
    int numLinks = file->numLinks;
    PathNode *fromNode = file->node;
    PathLink *fromLink = (PathLink *)&fromNode[numNodes];
    int areas = 1;
    MapItem *item;
    int i, j;

    for (i = 0; i < numNodes; i++)
        if (fromNode[i].index + 1 > areas)
            areas = fromNode[i].index + 1;
    if (!sub_331970(saved->type) && !joined)
        return areas;
    if (sub_331970(saved->type))
        numNodes = sub_331990(saved->open);
    if (SHAPE_FLAGS(s) & 1)
        sub_1531D0(&mtx, &unk_528DA8[saved->rot]);
    else
        sub_1531D0(&mtx, &unk_528CA8[(unsigned char)saved->rot]);
    matSetPosition((float *)&mtx, saved->x * 6.0f, saved->y * 5.0f, saved->z * 6.0f);
    for (item = tile->items; item; item = item->next) {
        int count = sub_334B20(tile, item->pos, ids);

        if (count) {
            if (sub_2F7830(item->type)) {
                for (i = 0; i < count; i++)
                    taken[numTaken++] = ids[i] - first;
            } else if (sub_2F77E0(item->type)) {
                for (i = 0; i < count; i++)
                    blocked[numBlocked++] = ids[i] - first;
            }
        }
    }
    for (i = 0; i < numNodes; i++) {
        node[i].id = i + 1001;
        node[i].flags = fromNode[i].flags;
        node[i].index = fromNode[i].index;
        node[i].pos.x = fromNode[i].pos.x;
        node[i].pos.y = fromNode[i].pos.y;
        node[i].pos.z = fromNode[i].pos.z;
        if (closed && !(node[i].flags & 0x40))
            node[i].flags &= ~1;
        matTransformPoint(&mtx, &node[i].pos);
        for (j = 0; j < numBlocked; j++)
            if (blocked[j] == node[i].id)
                node[i].flags &= ~1;
        for (j = 0; j < numTaken; j++)
            if (taken[j] == node[i].id)
                node[i].index = areas++;
    }
    for (i = 0; i < numLinks; i++) {
        PathLink *out = &link[i];

        out->flags = fromLink[i].flags | 0x10000;
        out->nodeA = -1;
        out->nodeB = -1;
        for (j = 0; j < numNodes; j++) {
            if (fromNode[j].id == fromLink[i].nodeA)
                out->nodeA = j;
            else if (fromNode[j].id == fromLink[i].nodeB)
                out->nodeB = j;
        }
        if (out->nodeA == -1 || out->nodeB == -1)
            out->flags &= ~0x10000;
        else if (!(node[out->nodeA].flags & 1) || !(node[out->nodeB].flags & 1))
            out->flags &= ~0x10000;
        if (sub_331970(saved->type) && (out->flags & 2)) {
            if ((saved->open & 0x8000000) && !(saved->open & 0x1000000))
                out->flags &= ~0x10000;
            else if ((saved->open & 0x1000000) && !(saved->open & 0x8000000))
                out->flags &= ~2;
            else if ((saved->open & 0x8000000) && (saved->open & 0x1000000)
                    && (fromLink[i].nodeB == 1004 || fromLink[i].nodeA == 1004))
                out->flags &= ~0x10000;
        }
    }
    if (numBlocked + numTaken > 0) {
        for (i = 0; i < areas; i++) {
            int found = 0;
            int start = firstNode(node, numNodes, i);

            if (start >= 0) {
                memset(dword_7B67A0, 0, 32);
                sub_9A630(start, 0, numNodes - 1, node, 0, numLinks, link);
                for (j = 0; j < numNodes; j++) {
                    if (!dword_7B67A0[j] && node[j].index == i && (node[j].flags & 1)) {
                        if (!found)
                            areas++;
                        found = 1;
                        node[j].index = areas - 1;
                    }
                }
            }
        }
    }
    return areas;
}

/* ---- tiles that logic actions refer to ---- */

void sub_2FBAB0(void)
{
    EditorGroup *action = &dword_7844A8->groups[dword_7844A8->editAction->group];

    if (action->kind == 3) {
        showHelp(22);
        action->tiles.tile[0].tile = 0;
    }
}

static void sub_2FBB40(MapTile *tile)
{
    int i, j;

    for (i = 0; i < dword_7844A8->numGroups; i++) {
        EditorGroup *action = &dword_7844A8->groups[i];
        if (action->kind == 10) {
            for (j = 0; j < action->tiles.count; j++) {
                if (action->tiles.tile[j].tile == tile) {
                    groupSetTileLight(&tile->light, action->index, j);
                    break;
                }
            }
        }
    }
}

/* the selected tiles become the targets of the current action */
void sub_2FBBC0(void)
{
    EditorGroup *action = &dword_7844A8->groups[dword_7844A8->editAction->group];
    MapTile *t;
    int i;

    for (i = 0; i < 10; i++)
        action->tiles.tile[i].tile = 0;
    action->tiles.count = 0;
    if (action->kind == 10) {
        for (t = dword_78400C; t; t = t->next) {
            if (t->selected) {
                groupSetTileLight(&t->light, action->index, action->tiles.count);
                action->tiles.tile[action->tiles.count].tile = t;
                action->tiles.count++;
            }
        }
    }
    sub_2FB8D0();
    sub_2F92E0();
}

void sub_2FBC60(EditorGroup *action, MapTile *tile)
{
    GroupTiles *list = &action->tiles;
    int i;
    for (i = 0; i < list->count; i++) {
        int after = 9 - i;
        if (list->tile[i].tile == tile && after > 0) {
            memcpy(&list->tile[i], &list->tile[i + 1], after * sizeof(GroupTile));
            list->count--;
            i--;
        }
    }
    groupSaveLights(action);
}

void sub_2FBD00(MapTile *tile)
{
    int i;

    for (i = 0; i < dword_7844A8->numGroups; i++) {
        EditorGroup *action = &dword_7844A8->groups[i];
        if (action->kind == 10)
            sub_2FBC60(action, tile);
    }
}

/* 1 if an objective that contains the edited action already has 10 targets or more */
int sub_2FBDE0(void)
{
    int found[8];
    int id = actionIndex(dword_7844A8->editAction);
    int count = 0;
    int i;

    for (i = 0; i < dword_7844A8->numObjectives; i++)
        if (objectiveHasAction(id, i))
            found[count++] = i;
    for (i = 0; i < count; i++)
        if (sub_31E6E0(found[i]) >= 10)
            return 1;
    return 0;
}

void sub_2FC0D0(void)
{
    ED_STEP++;
    if (ED_STEP == 29) {
        Menu *menu = FOCUSED();
        ED_STEP = 0;
        dword_7844A8->flags &= ~2;
        sub_78D80(menu);
    }
}

void sub_2FC130(void)
{
    Menu *menu = FOCUSED();
    Menu *parent = menu->parent;

    if (menu->state == 3 && parent->state == 3 && F32(parent, 0x1B4) > 1.0f) {
        dword_7844A8->flags |= 4;
        dword_7844A8->flags &= ~8;
    }
}

/* message box that names the tile set */
void sub_2FC190(int set)
{
    dword_7844A8->flags |= 8;
    sprintf((char *)dword_7844A8, sub_3D7B0(2602), stageName(set));
    sub_7A610(FOCUSED(), (char *)dword_7844A8, sub_3D7B0(2601));
}

void sub_2FC200(void)
{
    int step = ED_STEP;
    int set = dword_784020;

    if (dword_7844A8->flags & 0x10) {
        sub_311BC0();
        sub_334710();
        sub_2FC190(set);
        dword_7844A8->flags &= ~0x10;
    }
    if (dword_7844A8->flags & 8) {
        sub_2FC130();
    } else if (dword_7844A8->flags & 4) {
        sub_338180(dword_784020, 0);
        dword_7844A8->flags &= ~4;
    } else if (sub_61CA0()) {
        sub_311FB0(step);
        sub_2FC0D0();
    }
}

/* tile near the cursor; the original never updates the best distance, so the last tile wins */
MapTile *sub_2FC2A0(void)
{
    MapTile *t;
    MapTile *nearest = dword_78400C;
    int best = 0x7FFFFFFF;

    for (t = dword_78400C; t; t = t->next) {
        float y = (dword_7BA260[dword_7BA9E0].cursorY - dword_783DC4) * dword_783F20 + dword_783CC0;
        float x = (dword_7BA260[dword_7BA9E0].cursorX - dword_783EE0) * dword_783DD4 + dword_783DD8;
        int d = (int)((x - t->x) * (x - t->x) + (y - t->y) * (y - t->y));
        if (d < best)
            nearest = t;
    }
    return nearest;
}

/* the tile of the same type that stands on this one */
static MapTile *sub_2FC340(MapTile *tile)
{
    MapTile *t = dword_78400C;
    int z = (int)(tile->z + 1.0f);
    MapTile *result = 0;

    if (sub_3162B0(tile)) {
        for (; t; t = t->next) {
            int same = tile->type == t->type;
            int here = t->x == tile->x && t->y == tile->y && t->z == z;

            if (same && here) {
                result = t;
                break;
            }
        }
    }
    return result;
}

/* highest floor in use */
int sub_2FC3D0(void)
{
    MapTile *t = dword_78400C;
    int top = dword_7844A8->unk0021C ? 4 : -2;

    if (!dword_7844A8->unk0021C) {
        for (; t; t = t->next) {
            int z = (int)(dword_529510[t->type].height - 1 + t->z);
            if (z > top)
                top = z;
        }
    }
    return top;
}

/* are both tiles of the same type and direction, and of a type that can be joined? */
static int sub_2FC420(MapTile *a, MapTile *b)
{
    int result = 0;

    if (a && b && sub_331970(a->type) && sub_331970(b->type) && a->type == b->type && a->rot == b->rot)
        result = 1;
    return result;
}

/* which ends of a tile are open: 0x1000000 below, 0x2000000 above, 0x8000000 joined to the one above */
int sub_2FC470(MapTile *t)
{
    int top = sub_2FC3D0();
    int flags = t->unk44;
    TileShape *s = t->shape[t->rot];
    int i;

    for (i = 0; i < s->numLinks; i++) {
        TileLink *link = &s->links[i];
        MapTile *other;

        if (link->unk05 == 2) {
            switch (link->kind) {
            case 5:
                if (link->level + t->z < top)
                    flags |= 0x2000000;
                break;
            case 6:
                flags |= 0x1000000;
                break;
            }
        } else if (link->unk05 == 3) {
            switch (link->kind) {
            case 5:
                if (link->level + t->z < top)
                    flags |= 0x2000000;
                break;
            case 6:
                flags |= 0x1000000;
                break;
            }
        } else {
            switch (link->kind) {
            case 6:
                other = mapTileAt(t->x, t->y, link->level + t->z - 1.0f);
                if (sub_2F8780(other, (int)t->x, (int)t->y, (int)(link->level + t->z), link->kind, link->side) < 0
                        || sub_331D50(t) || (sub_331970(t->type) && !sub_2FC420(other, t)))
                    flags |= 0x1000000;
                break;
            case 5:
                other = mapTileAt(t->x, t->y, link->level + t->z + 1.0f);
                if (sub_2F8780(other, (int)t->x, (int)t->y, (int)(link->level + t->z), link->kind, link->side) < 0
                        || sub_331D50(other)) {
                    if (link->level + t->z < top)
                        flags |= 0x2000000;
                } else if (sub_2FC420(other, t)) {
                    flags |= 0x8000000;
                } else if (sub_331970(t->type)) {
                    flags |= 0x2000000;
                }
                break;
            }
        }
    }
    return flags;
}

/* the cursor in cells, as in mapSelect.c */
#define CURSOR_X ((dword_7BA260[dword_7BA9E0].cursorX - dword_783EE0) * dword_783DD4 + dword_783DD8)
#define CURSOR_Y ((dword_7BA260[dword_7BA9E0].cursorY - dword_783DC4) * dword_783F20 + dword_783CC0)

/* the link of one kind at a place of a shape that stands at tx, ty; -1 if none */
static __forceinline int linkOfKind(TileShape *s, int kind, int x, int y, int tx, int ty, int length)
{
    TileLink *link = s->links;
    int i;

    for (i = 0; i < s->numLinks; i++, link++)
        if (link->kind == kind && link->unk05 != 2 && x == link->unk01 + tx && y == link->unk02 + ty && length == link->side)
            return i;
    return -1;
}

/* the link of a tile at a place, that fits a link of this kind and length; -1 if none.
   Stands here, and not among its neighbours in mapSelect.c, because 0x2FC680 was compiled with this body in sight: it keeps the length of a link across the call,
   which the compiler only does when it sees that the function writes nothing. mapSelect.c and mapFind.c seem to be one file of the original. */
int sub_2F8780(MapTile *tile, int x, int y, int z, int kind, int length)
{
    TileShape *s;
    TileLink *link;
    int i, n;
    int tx, ty, tz;

    if (!tile)
        return -1;
    s = tile->shape[tile->rot];
    link = s->links;
    n = s->numLinks;
    if (dword_7844A8->flags2 & 0x10) {
        tx = (int)(CURSOR_X + tile->x);
        ty = (int)(CURSOR_Y + tile->y);
        tz = (int)tile->z + dword_7844A8->floor;
    } else {
        tx = (int)tile->x;
        ty = (int)tile->y;
        tz = (int)tile->z;
    }
    if (kind == 5) {
        return linkOfKind(s, 6, x, y, tx, ty, length);
    } else if (kind == 6) {
        return linkOfKind(s, 5, x, y, tx, ty, length);
    } else {
        for (i = 0; i < n; i++, link++) {
            if (link->unk05 == 1 && length == 1) {
                if (!((link->kind ^ kind) & 1) && link->level + tz == z) {
                    if (link->kind == 1 || link->kind == 3) {
                        if (link->unk02 + ty == y && link->unk01 + tx <= x && link->side + link->unk01 + tx > x)
                            return i;
                    } else {
                        if (link->unk01 + tx == x && link->unk02 + ty <= y && link->side + link->unk02 + ty > y)
                            return i;
                    }
                }
            } else if (!((link->kind ^ kind) & 1) && link->unk01 + tx == x && link->unk02 + ty == y && link->level + tz == z
                    && link->side == length) {
                return i;
            }
        }
    }
    return -1;
}

/* which sides of a tile are open, one bit for each cell of its outline (12 for each level), and the bits of sub_2FC470;
   with out also the links to the tiles beside it */
int sub_2FC680(MapTile *t, SavedTile *out)
{
    int flags = t->unk44;
    TileShape *s = t->shape[t->rot];
    char turns[4] = { 0, 9, 6, 3 };
    int rot = t->rot;
    char turn0 = turns[rot];
    char turn1 = (turns[rot] + 3) % 12;
    char turn2 = (turns[rot] + 6) % 12;
    char turn3 = (turns[rot] + 9) % 12;
    float tx = t->x;
    float ty = t->y;
    int noTop = 1;
    int top = sub_2FC3D0();
    int i, j;
    
    for (i = 0; i < s->numLinks; i++) {
        TileLink *link = &s->links[i];
        int linkX = s->links[i].unk01;
        int linkY = s->links[i].unk02;
        float x = link->unk01 + tx;
        float y = link->unk02 + ty;
        float z = link->level + t->z;
        MapTile *other;
        
        if (link->unk05 == 1 && link->side > 1) {
            switch (link->kind) {
            case 1: {
                float below = y - 1.0f;
                
                if ((sub_2F8140(x, below, z) & 4) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, link->side) >= 0) {
                    if (out) {
                        for (j = 0; j < link->side; j++) {
                            x = link->unk01 + j + tx;
                            if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                out->numLinks++;
                        }
                    }
                } else {
                    for (j = 0; j < link->side; j++) {
                        x = link->unk01 + j + tx;
                        if ((sub_2F8140(x, below, z) & 4) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, 1) >= 0) {
                            if (out) {
                                if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                    out->numLinks++;
                            }
                        } else {
                            flags |= 1 << (turn0 + j + link->level * 12 + linkX);
                        }
                    }
                }
                break;
            }
            case 2:
                if ((sub_2F8140(x, y, z) & 8) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, link->side) >= 0) {
                    if (out) {
                        for (j = 0; j < link->side; j++) {
                            y = link->unk02 + j + ty;
                            if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                out->numLinks++;
                        }
                    }
                } else {
                    for (j = 0; j < link->side; j++) {
                        y = link->unk02 + j + ty;
                        if ((sub_2F8140(x, y, z) & 8) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, 1) >= 0) {
                            if (out) {
                                if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                    out->numLinks++;
                            }
                        } else {
                            flags |= 1 << (turn1 + j + link->level * 12 + linkY);
                        }
                    }
                }
                break;
            case 3:
                if ((sub_2F8140(x, y, z) & 1) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, link->side) >= 0) {
                    if (out) {
                        for (j = 0; j < link->side; j++) {
                            x = link->unk01 - j + link->side - 1 + tx;
                            if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                out->numLinks++;
                        }
                    }
                } else {
                    for (j = 0; j < link->side; j++) {
                        x = link->unk01 - j + link->side - 1 + tx;
                        if ((sub_2F8140(x, y, z) & 1) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, 1) >= 0) {
                            if (out) {
                                if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                    out->numLinks++;
                            }
                        } else {
                            flags |= 1 << (turn2 + (t->shape[t->rot]->width + link->level * 12 - link->side + j) + linkX);
                        }
                    }
                }
                break;
            case 4: {
                float left = x - 1.0f;
                
                if ((sub_2F8140(left, y, z) & 2) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, link->side) >= 0) {
                    if (out) {
                        for (j = 0; j < link->side; j++) {
                            y = link->unk02 - j + link->side - 1 + ty;
                            if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                out->numLinks++;
                        }
                    }
                } else {
                    for (j = 0; j < link->side; j++) {
                        y = link->unk02 - j + link->side - 1 + ty;
                        if ((sub_2F8140(left, y, z) & 2) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, 1) >= 0) {
                            if (out) {
                                if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                    out->numLinks++;
                            }
                        } else {
                            flags |= 1 << (turn3 + (t->shape[t->rot]->depth + link->level * 12 - link->side + j) + linkY);
                        }
                    }
                }
                break;
            }
            }
        } else if (link->unk05 == 2) {
            switch (link->kind) {
            case 5:
                noTop = 0;
                if (link->level + t->z < top)
                    flags |= 0x2000000;
                break;
            case 1:
                flags |= 1 << (turn0 + linkX + link->level * 12);
                break;
            case 2:
                flags |= 1 << (turn1 + linkY + link->level * 12);
                break;
            case 3:
                flags |= 1 << (turn2 + (t->shape[0]->width - link->side + link->level * 12 - linkX));
                break;
            case 4:
                flags |= 1 << (turn3 + (t->shape[0]->width - link->side + link->level * 12 - linkY));
                break;
            case 6:
                flags |= 0x1000000;
                break;
            }
        } else if (link->unk05 == 3) {
            switch (link->kind) {
            case 1:
                for (j = 0; j < link->side; j++)
                    flags |= 1 << (turn0 + linkX + link->level * 12 + j);
                break;
            case 2:
                for (j = 0; j < link->side; j++)
                    flags |= 1 << (turn1 + linkY + link->level * 12 + j);
                break;
            case 3:
                for (j = 0; j < link->side; j++)
                    flags |= 1 << (turn2 + (t->shape[0]->width + link->level * 12 - linkX + link->side) - 2 - j);
                break;
            case 4:
                for (j = 0; j < link->side; j++)
                    flags |= 1 << (turn3 + (t->shape[0]->width + link->level * 12 - linkY + link->side) - 2 - j);
                break;
            case 5:
                flags |= 0x2000000;
                break;
            case 6:
                flags |= 0x1000000;
                break;
            }
        } else {
            switch (link->kind) {
            case 1:
                if ((sub_2F8140(x, y - 1.0f, z) & 4) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, link->side) >= 0) {
                    if (out) {
                        for (j = 0; j < link->side; j++) {
                            x = link->unk01 + j + tx;
                            if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                out->numLinks++;
                        }
                    }
                } else {
                    flags |= 1 << (turn0 + linkX + link->level * 12);
                }
                break;
            case 2:
                if ((sub_2F8140(x, y, z) & 8) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, link->side) >= 0) {
                    if (out) {
                        for (j = 0; j < link->side; j++) {
                            y = link->unk02 + j + ty;
                            if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                out->numLinks++;
                        }
                    }
                } else {
                    flags |= 1 << (turn1 + linkY + link->level * 12);
                }
                break;
            case 3:
                if ((sub_2F8140(x, y, z) & 1) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, link->side) >= 0) {
                    if (out) {
                        for (j = 0; j < link->side; j++) {
                            x = link->unk01 - j + link->side - 1 + tx;
                            if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                out->numLinks++;
                        }
                    }
                } else {
                    flags |= 1 << (turn2 + (t->shape[t->rot]->width - link->side + link->level * 12 - linkX));
                }
                break;
            case 4:
                if ((sub_2F8140(x - 1.0f, y, z) & 2) && sub_2F8780(dword_7844A8->hoverTile, (int)x, (int)y, (int)(link->level + t->z), link->kind, link->side) >= 0) {
                    if (out) {
                        for (j = 0; j < link->side; j++) {
                            y = link->unk02 - j + link->side - 1 + ty;
                            if (sub_333BA0(t, link->kind, x, y, z, &out->links[out->numLinks]))
                                out->numLinks++;
                        }
                    }
                } else {
                    flags |= 1 << (turn3 + (t->shape[t->rot]->depth - link->side + link->level * 12 - linkY));
                }
                break;
            case 5:
                other = mapTileAt(t->x, t->y, link->level + t->z + 1.0f);
                sub_2F8140(x, y, z + 1.0f);
                noTop = 0;
                if (other) {
                    if (sub_331970(t->type)) {
                        if (t->rot == other->rot && sub_2F8780(other, (int)t->x, (int)t->y, (int)(link->level + t->z), link->kind, link->side) >= 0 && sub_2FC420(other, t)) {
                            flags |= 0x8000000;
                            if (out && sub_332D70(t, other, &out->links[out->numLinks]))
                                out->numLinks++;
                            break;
                        }
                        if (link->level + t->z < top)
                            flags |= 0x2000000;
                        break;
                    } else if (sub_2F8780(other, (int)t->x, (int)t->y, (int)(link->level + t->z), link->kind, link->side) >= 0 && !sub_331D50(other)) {
                        break;
                    }
                }
                if (link->level + t->z < top)
                    flags |= 0x2000000;
                break;
            case 6:
                other = mapTileAt(t->x, t->y, link->level + t->z - 1.0f);
                sub_2F8140(x, y, z - 1.0f);
                if (out && sub_331920(t->type, sub_2FC470(t)))
                    sub_334D50(t, out);
                if (!other || (sub_331970(t->type) && !sub_2FC420(other, t)) || sub_2F8780(other, (int)t->x, (int)t->y, (int)(link->level + t->z), link->kind, link->side) < 0 || sub_331D50(t))
                    flags |= 0x1000000;
                break;
            }
        }
    }
    if (noTop)
        flags |= 0x2000000;
    if (SHAPE_FLAGS(s) & 1) {
        if (s->width == 3 && s->depth == 3) {
            int bits = 0;
            
            for (j = 0; j < 12; j++) {
                if (flags & (1 << j))
                    bits |= 1 << ((14 - j) % 12);
                if (flags & (1 << (j + 12)))
                    bits |= 1 << ((14 - j) % 12 + 12);
            }
            if (flags & 0x1000000)
                bits |= 0x1000000;
            if (flags & 0x2000000)
                bits |= 0x2000000;
            if (flags & 0x8000000)
                bits |= 0x8000000;
            flags = bits;
        } else if (s->width == 2 && s->depth == 2) {
            int bits = 0;
            
            for (j = 0; j < 12; j++) {
                if (flags & (1 << j))
                    bits |= 1 << ((13 - j) % 12);
                if (flags & (1 << (j + 12)))
                    bits |= 1 << ((13 - j) % 12 + 12);
            }
            if (flags & 0x1000000)
                bits |= 0x1000000;
            if (flags & 0x2000000)
                bits |= 0x2000000;
            if (flags & 0x8000000)
                bits |= 0x8000000;
            flags = bits;
        }
    }
    for (i = 0; i < s->numParts; i++) {
        struct TilePart *part = &s->part[i];

        if (part->unk00 == 0) {
            switch (part->kind) {
            case 0:
                flags |= 0x4000000;
                break;
            case 1:
                flags |= 0x8000000;
                break;
            case 2:
                flags |= 0x10000000;
                break;
            case 3:
                flags |= 0x20000000;
                break;
            case 4:
                flags |= 0x40000000;
                break;
            case 5:
                flags |= 0x80000000;
                break;
            }
        }
    }
    return flags;
}

/* is this the lowest number of its kind on the map (3: objectives, items 5 and 6; 7: items 7 and 8)? */
static int sub_2FD9A0(int number, int kind)
{
    int lowest = number;
    MapTile *t = dword_78400C;
    MapItem *item;

    if (number == -1)
        return 0;
    for (; t; t = t->next) {
        for (item = t->items; item; item = item->next) {
            int n;

            switch (kind) {
            case 3:
                n = item->number;
                if ((item->type == 5 || item->type == 6) && n != -1 && lowest >= n)
                    lowest = n;
                break;
            case 7:
                n = item->number;
                if ((item->type == 7 || item->type == 8) && lowest >= n)
                    lowest = n;
                break;
            }
        }
    }
    return lowest == number;
}

int sub_2FDA20(int mode)
{
    MapHeader *map = sub_32A5B0(g_mapData, 0xC77668);

    switch (mode) {
    case 2:
        return map->flags & 2;
    case 3:
        return map->flags & 4;
    case 4:
        return map->flags & 8;
    case 5:
        return map->flags & 0x10;
    case 6:
        return map->flags & 0x20;
    case 7:
        return map->flags & 0x40;
    case 8:
        return map->flags & 0x80;
    case 9:
        return map->flags & 0x100;
    case 10:
        return map->flags & 0x200;
    case 12:
        return map->flags & 0x400;
    case 15:
        return map->flags & 0x800;
    case 16:
        return map->flags & 0x1000;
    case 18:
        return map->flags & 0x2000;
    case 19:
        return map->flags & 0x4000;
    }
    return 0;
}

/* what the map lacks for the game types; one bit for each group of them */
int sub_2FDB40(void)
{
    int flags = 0x100;
    int goals = 0, spots = 0, starts = 0, first = 0;
    int bases = 0, flagsPlaced = 0, sevens = 0, eights = 0, others = 0;
    int teams;
    int used[8];
    int base[4];
    int *has = sub_311920();
    MapTile *t;
    MapItem *item;
    int i;

    for (t = dword_78400C; t; t = t->next) {
        for (item = t->items; item; item = item->next) {
            switch (item->type) {
            case 33:
                goals++;
                break;
            case 34:
                others++;               /* counted, but never used */
                break;
            case 68:
                spots++;
                break;
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
                if (item->type == 0)
                    first++;
                starts++;
                break;
            case 5:
                if (item->number != -1) {
                    used[item->number - 1] = 1;
                    bases++;
                }
                break;
            case 6:
                if (item->number != -1) {
                    used[item->number - 1] = 1;
                    flagsPlaced++;
                }
                break;
            case 7:
                sevens++;
                break;
            case 8:
                eights++;
                break;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        used[i] = mapCountItems(i + 1);
        base[i] = mapCountItems(i + 15);
    }
    teams = 0;
    if (base[0])
        teams = 1;
    if (base[1])
        teams++;
    if (first > 0 && dword_7844A8->gameMode && !has[1]) {
        flags |= 0x80;
        if (sub_3226E0() || sub_31D360())
            flags |= 0x200;
    }
    if (starts > 0) {
        if (!has[2])
            flags |= 4;
        if (!has[3])
            flags |= 4;
        if (teams >= 2 && !has[4])
            flags |= 2;
        if (goals == 1 && !has[5])
            flags |= 1;
        if (!has[6])
            flags |= 4;
        if (!has[7])
            flags |= 4;
        if (!has[8])
            flags |= 4;
        if (!has[7])
            flags |= 4;
        if (!has[10])
            flags |= 0x40;
    }
    if (spots > 0 && !has[11])
        flags |= 8;
    if (bases && flagsPlaced && !has[12] && sub_325AA0())
        flags |= 0x10;
    if (sub_31BD70() && sevens && eights && !has[12])
        flags |= 0x20;
    if (starts > 0) {
        if (!has[13])
            flags |= 4;
        if (!has[14])
            flags |= 4;
    }
    return flags;
}

/* tiles and nodes(?) that the items of the map take */
static int sub_2FDDF0(void *map)
{
    MapTile *t;
    MapItem *item;
    int count = 0;

    for (t = dword_78400C; t; t = t->next) {
        for (item = t->items; item; item = item->next) {
            if (word_524F58[item->type].category == 33 && (sub_2F7880(item->type, map) || sub_2F78D0(item->type, map)))
                count += sub_334950(t, item->pos);
            else
                count++;
        }
    }
    return count;
}

int sub_2FDE80(void)
{
    MapTile *t;
    int size = 0;

    for (t = dword_78400C; t; t = t->next) {
        TileShape *shape = &dword_529510[t->type];
        int variant = sub_2FC470(t);
        if (!(SHAPE_FLAGS(shape) & 4)) {
            int built = sub_331920(t->type, variant);
            if (built) {
                size += sub_331DD0(t->type);
            } else {
                TileShape *s = &dword_529510[t->type];
                if (SHAPE_FLAGS(s) & 8)
                    size += dword_785000[t->type]->numNodes;
                else if (SHAPE_FLAGS(s) & 0x10)
                    size += dword_789440[t->type]->numNodes;
            }
        }
    }
    return size;
}

int sub_2FDF10(void)
{
    return 1300;
}

/* tile that holds this item */
MapTile *sub_2FDF20(MapItem *which)
{
    MapTile *t, *result = 0;
    MapItem *item;

    for (t = dword_78400C; t; t = t->next) {
        for (item = t->items; item; item = item->next) {
            if (item == which) {
                result = t;
                break;
            }
        }
    }
    return result;
}

/* number of walls of a tile */
int sub_2FDF50(int type)
{
    int n = 0;
    TileShape *s = &dword_529510[type];
    int x, y, z;

    for (x = 0; x < s->width; x++) {
        for (y = 0; y < s->depth; y++) {
            unsigned short cell = s->cells[0][y * s->width + x];

            if (!(cell & 0x1000)) {
                if (cell & 1)
                    n++;
                if (cell & 4)
                    n++;
                if (cell & 2)
                    n++;
                if (cell & 8)
                    n++;
            }
        }
    }
    for (z = 1; z < s->height; z++) {
        for (x = 0; x < s->width; x++) {
            for (y = 0; y < s->depth; y++) {
                unsigned short cell = s->cells[z][y * s->width + x];

                if (cell & 0x1000) {
                    unsigned short below = s->cells[z - 1][y * s->width + x];

                    if ((below & 0xF00) && (((cell & 1) && (below & 0x200)) || ((cell & 4) && (below & 0x800))
                            || ((cell & 2) && (below & 0x400)) || ((cell & 8) && (below & 0x100))))
                        n++;
                } else {
                    if (cell & 1)
                        n++;
                    if (cell & 4)
                        n++;
                    if (cell & 2)
                        n++;
                    if (cell & 8)
                        n++;
                }
            }
        }
    }
    return n;
}

int sub_2FE0C0(void *map)
{
    if (*(int *)map)
        return sub_32A5B0(map, 0xC77668)->size;
    return 0;
}

/* the record of a map: the saved one, or that of the profile */
void sub_2FE0F0(SavedScore *saved, Score *out, int own)
{
    if (own) {
        *out = *sub_69930(0, dword_7DE470);
    } else {
        out->unk00 = saved->unk00;
        out->unk04 = saved->unk04;
        out->unk08 = saved->unk08;
        out->value = saved->unk0C;
        out->unk10 = saved->unk0D;
    }
}

/* start on the lowest floor */
void sub_2FE160(void)
{
    MapTile *t = dword_78400C;

    if (t) {
        ED_FLOOR = 3;
        for (; t; t = t->next)
            if (ED_FLOOR > t->z)
                ED_FLOOR = (int)t->z;
        if (ED_FLOOR < -2)
            ED_FLOOR = -2;
    } else {
        ED_FLOOR = 0;
    }
    dword_7844A8->unk00268 = ED_FLOOR > -2 ? ED_FLOOR - 1 : -2;
}

void sub_2FE200(void)
{
    g_mapData = memAlloc(0x8000, 2);
    memset(g_mapData, 0, 0x8000);
    sub_336600();
}

void sub_2FE230(void)
{
    if (!g_mapData)
        sub_2FE200();
    sub_32CAB0();
    sub_81220();
    sub_32A500();
}

/* preload the models of a list */
void sub_2FE270(void)
{
    int i;

    for (i = 0; i < sub_3118D0(); i++) {
        int id = sub_3118E0(i);
        if (id > 0) {
            int model = sub_6A660(id);
            if (model != -1)
                sub_A5E40(model);
        }
    }
}

void sub_2FE2B0(void)
{
    dword_7844A8->unk00210 = -1;
    dword_7844A8->unk00214 = 1;
    dword_7844A8->unk00218 = 1;
    dword_7844A8->unk0021C = 0;
    dword_7844A8->unk00220 = -1;
    dword_7844A8->weather = stageUnk0E(dword_784020);
    dword_7844A8->mission = 0;
    S32(dword_7844A8, 0x204) = dword_784020;
    S32(dword_7844A8, 0x208) = sub_3118F0();
    ED_STEP = 0;
}

void sub_2FE360(void)
{
    dword_7844A8 = memAlloc((sizeof(Editor) + 15) & ~15, 1);
    memset(dword_7844A8, 0, sizeof(Editor));
    dword_7844A8->flags2 = 0;
    ED_FLOOR = 0;
    dword_7844A8->unk00244 = 0;
    dword_7844A8->mission = 0;
    F32(dword_7844A8, 0x2F84) = 0.0f;
    F32(dword_7844A8, 0x2F88) = 0.0f;
    dword_7844A8->state = -1;
    dword_7844A8->editAction = 0;
    S32(dword_7844A8, 0x23C) = 1;
    dword_7844A8->previewFloor = 0;
    S32(dword_7844A8, 0x24C) = -1;
}

void sub_2FE420(void)
{
    tileShapesAlloc();
    tileShapesClear();
    tileShapesBuild();
}

void sub_2FE430(void)
{
    dword_783FFC = 0;
    dword_784008 = 0;
    dword_762D68 = 0;
    dword_78400C = 0;
    dword_784000 = 0;
}

int sub_2FE450(EditorGroup *g)
{
    if (g->item >= 53 && (g->item <= 55 || g->item == 70))
        return 1;
    return g->kind == 11;
}

MapItem *sub_2FE480(MapTile **owner, int id)
{
    MapTile *t;
    MapItem *item;

    for (t = dword_78400C; t; t = t->next) {
        for (item = t->items; item; item = item->next) {
            if (id == item->variant) {
                if (owner)
                    *owner = t;
                return item;
            }
        }
    }
    if (ED_NEW_ITEM->type == 70 || id != ED_NEW_ITEM->variant || ED_NEW_ITEM->type == -1)
        return 0;
    return ED_NEW_ITEM;
}

int sub_2FE4E0(int id)
{
    int i;

    for (i = 0; i < ED_NUM_ZONES; i++)
        if (S16(ZONE(i), 10) == id)
            return i;
    return -1;
}

int sub_2FE520(int id)
{
    if (sub_2FE480(0, id) || sub_2FE4E0(id) > -1 || (id == ED_NEW_ITEM->variant && ED_NEW_ITEM->type == 70))
        return 1;
    return 0;
}

/* id was deleted: close the gap */
void sub_2FE570(int id)
{
    MapTile *t;
    MapItem *item;
    int i;

    for (t = dword_78400C; t; t = t->next) {
        for (item = t->items; item; item = item->next) {
            if (item->variant > id)
                item->variant--;
            else if (item->variant == id)
                item->variant = -1;
        }
    }
    for (i = 0; i < dword_7844A8->list[0].total; i++) {
        PlacedEntry *e = &dword_7844A8->list[0].entry[i];

        if (e->id > id)
            e->id--;
        else if (e->id == id)
            e->id = -1;
    }
}

ItemPos sub_2FE610(int id)
{
    ItemPos pos;
    MapTile *t;
    MapItem *item = sub_2FE480(&t, id);
    int i;

    if (item) {
        pos.x = (int)(item->pos.x + t->x);
        pos.y = (int)(item->pos.y + t->y);
        pos.z = (int)(item->pos.z + t->z);
        return pos;
    }
    i = sub_2FE4E0(id);
    if (i > -1) {
        pos.x = S16(ZONE(i), 0);
        pos.y = S16(ZONE(i), 2);
        pos.z = S16(ZONE(i), 4);
        return pos;
    }
    sub_331CA0(&pos);
    return pos;
}

MapItem *sub_2FE700(int id)
{
    MapTile *t;
    MapItem *item;

    for (t = dword_78400C; t; t = t->next)
        for (item = t->items; item; item = item->next)
            if (item->variant == id)
                return item;
    return 0;
}

WeaponInfo *sub_2FE780(int i)
{
    IdSet *set = sub_2D3A30(0);
    int weapon = set->item[i];

    return &dword_4FB190[weapon];
}

/* name of the ammunition of a weapon of the set */
char *sub_2FE7A0(int i)
{
    int item = sub_2D3A30(0)->item[i];

    if (item) {
        int ammo = off_4F9BAC[dword_4FA128[item].weapons[1]].ammo;

        if (ammo)
            return sub_3D7B0(dword_4EA3F8[ammo].text);
    }
    return sub_3D7B0(0);
}

/* model of the ammunition of a weapon of the set, -1 if none */
int sub_2FE800(int i)
{
    IdSet *set = sub_2D3A30(0);
    int item = set->item[i];
    int model = -1;

    if (item)
        model = dword_4EA3F8[off_4F9BAC[dword_4FA128[item].weapons[1]].ammo].model;
    return model;
}

/* model of something that can be placed */
int sub_2FE840(int item)
{
    int model = -1;

    if ((unsigned int)(item - 17) < 6) {
        model = dword_4FB190[sub_2D3A30(0)->item[item - 17]].model;
    } else if ((unsigned int)(item - 23) < 6) {
        model = sub_2FE800(item - 23);
    } else if (item > -1 && item < 80) {
        if (word_524F58[item].flags & 4)
            model = word_524F58[item].variant[dword_784020].unk00;
        else
            model = word_524F58[item].variant[0].unk00;
    }
    return model;
}

/* turn a position inside a tile by 90 degrees */
void sub_2FE8C0(short *px, short *py, TileShape *shape, int dir)
{
    float newX = *px;
    float newY = *py;
    float x = newX;
    float y = newY;

    switch (dir) {
    case -1:
        newX = y;
        newY = (0.0f - x) + (shape->width - 1);
        break;
    case 1:
        newX = (0.0f - y) + (shape->depth - 1);
        newY = x;
        break;
    }
    *px = (int)newX;
    *py = (int)newY;
}

void sub_2FE940(MapTile *t, ItemPos *pos)
{
    int i;

    for (i = t->rot; i; i--)
        sub_2FE8C0(&pos->x, &pos->y, t->shape[i], -1);
}

static __inline int countSelected(void)
{
    MapTile *t;
    int count = 0;

    for (t = dword_78400C; t; t = t->next)
        count += (TILE_FLAGS(t) >> 1) & 1;
    return count;
}

/* moves the view so that a place stays in sight beside a window, or only gives the place on the screen */
void sub_2FEA00(Vec3 *place, MenuItem *window, int kind, int *out)
{
    float width, height;
    float at[2];

    switch (kind) {
    case 2:
        width = 80.0f;
        height = 30.0f;
        break;
    default:
        width = 100.0f;
        height = 45.0f;
        break;
    }
    if (window)
        dword_762ADC = (int)F32(window, 0x50);
    at[0] = dword_7BA038 * ((dword_762ADC + width) * 0.5f) + dword_7BA180;
    at[1] = dword_7BA188 * height + dword_7BA184;
    if (out) {
        out[0] = (int)at[0];
        out[1] = (int)at[1];
        return;
    }
    viewStore();
    sub_2F7AF0(place->x, place->y, (int)place->z, at[0], at[1]);
}

void sub_2FEB50(void)
{
    MapTile *t;

    for (t = dword_78400C; t; t = t->next) {
        if (TILE_FLAGS(t) & 8)
            TILE_FLAGS(t) |= 2;
        TILE_FLAGS(t) &= ~0x18;
    }
    S32(dword_7844A8, 0x2F9C) = countSelected();
}

void sub_2FEBB0(MapTile *t, TileLight light)
{
    t->light = light;
    sub_2FBB40(t);
}

/* the state of the editor before a map; fresh: a map that is new, so its choices are reset too */
void sub_2FEBF0(int fresh)
{
    int *has = sub_311920();
    int count = sub_311910();
    int i;

    for (i = 0; i < count; i++)
        has[i] = 0;
    dword_7844A8->numObjects = 0;
    dword_7844A8->unk00284 = -1;
    memset(dword_7844A8->objects, 0, sizeof(dword_7844A8->objects));
    mapReset();
    if (fresh) {
        dword_762CBC = 1;
        dword_7844A8->tileSet = 3;
        if (dword_7844A8->tileSet != dword_784020) {
            dword_784020 = dword_7844A8->tileSet;
            dword_7844A8->flags |= 0x12;
        }
        dword_784020 = 3;
        dword_784028 = 9;
        dword_784024 = 11;
        dword_78402C = stageUnk0D(3);
        dword_78407C = 0;
        dword_783A80 = dword_52DEE0;
        tileLightInit(&dword_783A60, 1);
        sub_154BC0(dword_783A80.c[dword_783A60.colour], flt_783B80);
    }
    dword_7844A8->gameMode = 1;
    dword_7844A8->unk0022C = 0.5f;
    dword_7844A8->unk00230 = 1;
    dword_7844A8->soundOn = 1;
    sub_2FE2B0();
    dword_7844A8->selTile = 0;
    dword_7844A8->numSelected = 0;
    dword_7844A8->held = 0;
    strcpy(byte_783F00, sub_3D7B0(2819));
    byte_783E00[0] = 0;
    byte_783CE0[0] = 0;
    sub_2F9E90();
    sub_321C00();
    sub_321D10();
    dword_7844A8->prevScreen = 0;
    dword_7844A8->screen = 0;
    dword_7844A8->unk00260 = 0.0f;
    dword_7844A8->floor = 0;
    dword_7844A8->unk00268 = -1;
    dword_7844A8->curObject = -1;
    dword_7844A8->newItem.type = -1;
    dword_7844A8->list[0].count[0] = 0;
    dword_7844A8->list[0].count[1] = 0;
    dword_7844A8->list[0].count[2] = 0;
    dword_7844A8->list[0].total = 0;
    dword_7844A8->list[1].count[0] = 0;
    dword_7844A8->list[1].count[1] = 0;
    dword_7844A8->list[1].count[2] = 0;
    dword_7844A8->list[1].total = 0;
    sub_70C50(unk_7840C0);
    dword_78407C = 0;
}

/* pick up the item with this id */
void sub_2FF9D0(int id)
{
    MapTile *t;
    MapItem *item = sub_2FE480(&t, id);

    *ED_NEW_ITEM = *item;
    showHelp(0);
    mapItemFree(t, item);
    sub_73C80();
}

/* handler for the delete button */
void *sub_2FFE10(void)
{
    if (dword_7844A8->held && !dword_7844A8->screen)
        return sub_2FB7B0;
    if (dword_7844A8->selTile && !dword_7844A8->screen)
        return sub_2FB830;
    if (dword_7844A8->selItem) {
        if (dword_7844A8->selItem->variant >= 0)
            return sub_322190(dword_7844A8->selItem->variant) != -1 ? sub_2FB6B0 : sub_2FB5E0;
    } else {
        if (ED_NEW_ITEM->variant >= 0 && ED_NEW_ITEM->type >= 0)
            return sub_322190(ED_NEW_ITEM->variant) != -1 ? sub_2FB6D0 : sub_2FB5C0;
        if (ZONE(dword_7844A8->selZone)->id >= 0) {
            int id = ZONE(dword_7844A8->selZone)->id;
            return sub_322190(id) != -1 ? sub_2FB700 : sub_2FB670;
        }
    }
    return 0;
}

/* empty the selected tiles */
void sub_2FFEE0(int unused)
{
    MapTile *t;

    sub_30CD40(-1, 1);
    showHelp(6);
    for (t = dword_78400C; t; t = t->next) {
        if (TILE_FLAGS(t) & 2) {
            while (t->items)
                mapItemFree(t, t->items);
            sub_2F8BD0(t);
            TILE_FLAGS(t) &= ~2;
        }
    }
    sub_2FB930(5);
}

/* is there room in memory for the models of the weapon set? */
int sub_3004E0(int make)
{
    int result = 1;
    int i;

    if (blockAnyLoading(1, 0, 6)) {
        result = 0;
    } else {
        for (i = 0; i < 6; i++) {
            IdSet *set = sub_2D3A30(0);
            int model = dword_4FB190[set->item[i]].model;

            if (model != -1 && blockFindModel(1, 0, i + 1, model) == -1) {
                result = 0;
                if (make) {
                    int slot = blockFindModel(1, 0, 6, model);

                    if (slot >= 0)
                        blockUnloadModel(1, slot);
                    blockLoadModel(1, i, model);
                }
                break;
            }
        }
    }
    return result;
}

void sub_300580(void)
{
    if (!sub_3004E0(0)) {
        dword_7844A8->flags |= 0x2000;
        sub_7A610(FOCUSED(), sub_3D7B0(2485), sub_3D7B0(2601));
    }
}

/* does the pile of tiles on this one end open? */
static int sub_3005F0(MapTile *tile)
{
    MapTile *above = sub_2FC340(tile);

    if (above) {
        if (!(sub_2FC470(above) & 0x2000000))
            return sub_3005F0(above);
        return 1;
    }
    return 0;
}

/* is the map larger in memory than what its file says? */
int sub_300630(void)
{
    int size = *(unsigned char *)g_mapData ? (unsigned char)sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->pad09 : 0;

    return size < sub_2FDE80();
}

/* is there room for so many bytes in the map file? */
int sub_300670(int size)
{
    return size + (*(int *)g_mapData ? sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->size : 0) < 32736;
}

/* number of a tile in the list */
static __inline int tileIndex(MapTile *tile)
{
    MapTile *t;
    int n = 0;

    for (t = dword_78400C; t; t = t->next) {
        if (t == tile)
            break;
        n++;
    }
    return n;
}

static __inline int putData(void *map, int pos, void *data, int size)
{
    memcpy((char *)map + pos, data, size);
    return pos + size;
}

#define AT(type) ((type *)((char *)map + pos))
static __inline int putChunk(void *map, int pos, int tag, int size)
{
    MapChunk *c = (MapChunk *)((char *)map + pos);

    c->tag = tag;
    c->size = size;
    pos += sizeof(MapChunk);
    return pos;
}
#define CHUNK(kind, bytes) (pos = putChunk(map, pos, kind, bytes))

/* writes the edited map in the form of a map file. flags: 2 the links between the tiles as well, 4 sets dword_78407C. Returns the size */
int sub_3006C0(void *map, int flags)
{
    char buf[3000];
    MapTile *targets[10];
    int numTiles = mapCountTiles();
    int floor = dword_7844A8->floor;
    int numNodes = 0;
    MapHeader *header = (MapHeader *)((char *)map + 16);
    MapChunk *chunk = (MapChunk *)map + 1;
    MapTile *t;
    MapItem *item;
    int *has;
    int lacks, count, size, pos, i, j, entry, object, groupNo;

    if (flags & 4)
        dword_78407C = 1;
    memset(map, 0, MAP_FILE_SIZE);
    lacks = sub_2FDB40();
    ((MapFile *)map)->magic = MAP_FILE_MAGIC;
    ((MapFile *)map)->version = MAP_FILE_VERSION;
    chunk->tag = MAP_CHUNK_HEADER;
    chunk->size = 988;
    has = sub_311920();
    count = sub_311910();
    if (onlineIsLive()) {
        header->unk08 = dword_762CBC;
    } else {
        dword_762CBC = 0;
        header->unk08 = 0;
    }
    header->lacks = lacks;
    header->tileSet = dword_784020;
    header->unk0C = dword_78402C;
    header->numTiles = numTiles;
    header->song = dword_7844A8->unk00210;
    header->unk10 = dword_7844A8->unk00220;
    header->weather = dword_7844A8->weather;
    header->weaponSet = dword_784024;
    header->flags = 0;
    header->unk242 = dword_7844A8->unk00228;
    memcpy(header->unk24C, dword_7844A8->unk11488, sizeof(dword_7844A8->unk11488));
    for (i = 1; i < count; i++)
        if (has[i])
            header->flags |= 1 << i;
    if (dword_7844A8->gameMode)
        header->flags |= 1;
    if (dword_7844A8->unk00214)
        header->flags |= 0x8000;
    if (dword_7844A8->unk00218)
        header->flags |= 0x10000;
    if (dword_7844A8->unk0021C)
        header->flags |= 0x20000;
    header->weapons.count = 10;
    for (i = 0; i < header->weapons.count; i++) {
        header->weapons.slot[i].weapon = dword_7844A8->weapons.slot[i].weapon;
        header->weapons.slot[i].ammo = dword_7844A8->weapons.slot[i].ammo;
        header->weapons.slot[i].pad02 = U8(&dword_7844A8->weapons.slot[i], 3);
    }
    header->itemSet = sub_312AD0();
    header->characters.count = 6;
    for (i = 0; i < header->characters.count; i++)
        header->characters.item[i] = dword_7844A8->characters.item[i];
    strcpy(header->name, byte_783F00);
    strcpy(header->text, byte_783E00);
    strcpy(header->text2, byte_783CE0);
    pos = 1004;
    CHUNK(0xC77672, sizeof(Colours));
    pos = putData(map, pos, &dword_783A80, sizeof(Colours));
    size = groupCountEntries(14);
    size += groupCountEntries(9);
    size += groupCountEntries(7);
    if (size) {
        size *= 64;
        count = (size + 15) & ~15;
        CHUNK(MAP_CHUNK_GROUP_DATA, count);
        memcpy(AT(char), sub_3210C0(), count);
        pos += size;
    }
    count = groupCountEntries(10);
    if (count) {
        int bytes = (count * sizeof(TileLight) + 15) & ~15;

        memset(buf, 0, 2000);
        sub_320E50((TileLight *)buf, count);
        CHUNK(0xC77674, bytes);
        pos = putData(map, pos, buf, bytes);
    }
    count = groupCountEntries(3);
    if (count) {
        int bytes = count * 8;

        memset(buf, 0, 3000);
        sub_321000((ItemPos *)buf, count);
        CHUNK(0xC77675, bytes);
        pos = putData(map, pos, buf, bytes);
    }
    dword_762CB8 = 0;
    if (numTiles) {
        int numItems = mapCountItems(-1);
        int nodes = sub_2FDDF0(map);
        int walls, links;

        for (walls = 0, t = dword_78400C; t; t = t->next)
            walls += sub_2FDF50(t->type);
        for (links = 0, t = dword_78400C; t; t = t->next)
            links += sub_333700(t->type);
        CHUNK(MAP_CHUNK_TILES, numTiles * 40 + numItems * 24 + links * 8 + walls * 8 + nodes * 4);
        for (t = dword_78400C; t; t = t->next) {
            SavedTile *saved = AT(SavedTile);
            TileShape *s, *shape;
            short step;
            int open;
            int k;

            saved->type = t->shape[0] - dword_529510;
            s = &dword_529510[saved->type];
            saved->x = (int)t->x;
            saved->y = (int)t->y;
            saved->z = (int)t->z;
            saved->rot = t->rot;
            saved->numLinks = 0;
            open = sub_2FC470(t);
            TILE_FLAGS(t) &= ~0x20;
            shape = t->shape[t->rot];
            for (k = 0; k < shape->numLinks; k++) {
                if (shape->links[k].kind == 5) {
                    if (!(open & 0x2000000))
                        TILE_FLAGS(t) |= sub_3005F0(t) ? 0 : 0x20;
                    break;
                }
            }
            saved->unk1C = t->unk44;
            saved->unk23 = ((unsigned char)TILE_FLAGS(t) >> 5) & 1;
            if (flags & 2)
                saved->open = sub_2FC680(t, saved);
            else
                saved->open = sub_2FC680(t, 0);
            if (s->unk0C)
                saved->open |= s->unk0C(t, dword_784020);
            saved->colour[0] = ((dword_783A80.c[t->light.colour] & 0xFF7F7F00) << 1) + 0xFF;
            saved->colour[1] = ((dword_783A80.c[(unsigned char)t->light.flags] & 0xFF7F7F00) << 1) + 0xFF;
            saved->unk22 = t->light.unk04;
            saved->unk14 = t->light.unk10;
            saved->unk18 = t->light.unk0C;
            saved->numItems = mapCountItemsInList(t->items, -1);
            step = (sub_333700(saved->type) + sub_2FDF50(saved->type)) * 8 + 40;
            saved->size = step;
            pos += step;
            if (saved->numItems) {
                for (item = t->items; item; item = item->next) {
                    SavedItem *out = AT(SavedItem);
                    ItemDef *def = &word_524F58[item->type];
                    int k;

                    out->type = item->type;
                    out->x = item->pos.x;
                    out->y = item->pos.y;
                    out->z = item->pos.z;
                    if (word_524F58[item->type].category == 33 && (sub_2F7880(item->type, map) || sub_2F78D0(item->type, map))) {
                        out->numNodes = sub_334B20(t, item->pos, out->node);
                        numNodes += out->numNodes;
                    } else {
                        out->numNodes = 1;
                        if (def->flags & 0x800)
                            numNodes++;
                        out->node[0] = sub_331E50(t, item->pos);
                        if (def->flags & 0xC0) {
                            for (k = 0; k < dword_7844A8->numActions; k++)
                                if (dword_7844A8->actions[k].group == item->variant)
                                    dword_7844A8->actions[k].unk10 = out->node[0];
                        }
                    }
                    out->unk10 = item->unk08;
                    out->variant = item->variant;
                    if (item->type == 53 || item->type == 54 || item->type == 55) {
                        float value;

                        out->unk00 = S32(item, 0x18);
                        value = F32(item, 0x1C);
                        out->unk04 = *(int *)&value;
                        out->unk08 = S32(item, 0x20);
                        out->unk0A = S32(item, 0x2C);
                        out->unk0C = (S32(item, 0x24) << 4) | (S32(item, 0x28) & 0xF);
                        out->drop = item->drop;
                    } else if (item->type == 50 || item->type == 51 || item->type == 52) {
                        out->unk00 = S32(item, 0x18);
                        out->unk04 = S32(item, 0x1C);
                        out->unk08 = S32(item, 0x20);
                    } else if (item->type >= 10 && item->type <= 14) {
                        out->unk00 = S32(item, 0x18);
                        out->unk04 = S32(item, 0x1C);
                        out->unk08 = S32(item, 0x20);
                    } else if (item->type == 5 || item->type == 6) {
                        int number = item->number;

                        out->unk00 = number;
                        out->unk04 = sub_2FD9A0(number, 3) != 0;
                    } else if (item->type == 7 || item->type == 8) {
                        int number = item->number;

                        out->unk00 = number;
                        out->unk04 = sub_2FD9A0(number, 7) != 0;
                        if (sub_31BDB0())
                            out->unk08 = editorObjectFindPlayer()->numTargets;
                    } else if (def->category == 8 || def->category == 9 || def->category == 19 || def->category == 20
                            || def->category == 21) {
                        out->unk00 = S32(item, 0x18);
                        out->unk04 = S32(item, 0x1C);
                        out->unk0A = sub_322750(item);
                    } else if (def->category == 31) {
                        out->unk0A = sub_322750(item);
                    } else if (item->type == 67) {
                        out->unk00 = ((S32(item, 0x20) & 0xF) << 4) | (S32(item, 0x24) & 0xF);
                        out->unk04 = S32(item, 0x28);
                        out->unk08 = S32(item, 0x2C);
                        out->unk0A = ((S32(item, 0x1C) & 0xF) << 4) | (S32(item, 0x18) & 0xF);
                    } else {
                        out->unk00 = out->unk04 = out->unk08 = out->unk0A = 0;
                    }
                    pos += (out->numNodes * 4 + 27) & ~3;
                }
            }
            dword_762CB8 += sub_2FA150(saved, t);
        }
    }
    for (entry = 0; entry < dword_7844A8->list[0].total; entry++) {
        SavedEntry *out;

        CHUNK(0xC7766B, sizeof(SavedEntry));
        out = AT(SavedEntry);
        out->x = dword_7844A8->list[0].entry[entry].x;
        out->z = dword_7844A8->list[0].entry[entry].z;
        out->y = dword_7844A8->list[0].entry[entry].y;
        out->kind = dword_7844A8->list[0].entry[entry].unk06;
        out->unk04 = dword_7844A8->list[0].entry[entry].kind;
        out->unk05 = dword_7844A8->list[0].entry[entry].unk08;
        out->id = dword_7844A8->list[0].entry[entry].id;
        out->unk06 = dword_7844A8->list[0].entry[entry].unk09;
        out->unk0C = 1;
        if (mapTileAt(out->x, out->y, out->z)) {
            if (out->kind < 11)
                sub_333BA0(mapTileAt(out->x, out->y, out->z), out->kind & 1 ? 1 : 4, out->x, out->y, out->z, out->link);
            else
                sub_333BA0(mapTileAt(out->x, out->y, out->z), out->kind, out->x, out->y, out->z, out->link);
            if (!sub_3346E0(out->link))
                sub_334700(out->link);
        }
        pos += sizeof(SavedEntry);
    }
    if (dword_7844A8->numObjects > 0) {
        char used = 0;

        for (object = 0; object < dword_7844A8->numObjects; object++) {
            EditorObject *obj = &dword_7844A8->objects[object];
            SavedObject *out;
            int j, n, length;

            length = (obj->numTargets * 4 + 83) & ~15;
            obj->unk40 = sub_331850(object, &used);
            CHUNK(MAP_CHUNK_OBJECT, length);
            out = AT(SavedObject);
            strcpy(out->name, obj->name);
            out->index = object;
            out->unk24 = obj->unk28;
            out->unk26 = obj->unk2C;
            out->unk28 = obj->unk30;
            out->kind = obj->kind;
            out->unk2A = obj->unk48 - 1;
            out->unk38 = obj->unk38;
            out->unk3C = obj->unk3C;
            out->unk40 = obj->unk40;
            out->direction = obj->direction;
            out->numTargets = obj->numTargets;
            out->unk2E = obj->unk5C;
            out->unk30 = obj->unk4C;
            out->unk31 = obj->unk44;
            out->type = obj->type;
            for (j = 0, n = 0; j < obj->numTargets; j++, n++) {
                ObjectTarget *from = &obj->target[j];
                int node = sub_331E50(from->tile, from->pos);

                if (node == -1) {
                    n--;
                    out->numTargets--;
                } else {
                    out->target[n].node = node;
                    out->target[n].tile = tileIndex(from->tile);
                    out->target[n].unk03 = from->unk0C;
                }
            }
            pos += length;
        }
    }
    /* the sizes of actions and groups are rounded up to 16, so what lies behind them is copied too */
    if (dword_7844A8->numActions > 0) {
        int k;

        for (k = 0; k < dword_7844A8->numActions; k++) {
            EditorAction *action = &dword_7844A8->actions[k];

            CHUNK(MAP_CHUNK_ACTION, 192);
            pos = putData(map, pos, action, 192);
        }
    }
    if (dword_7844A8->numObjectives > 0) {
        int k;

        for (k = 0; k < dword_7844A8->numObjectives; k++) {
            CHUNK(0xC7766E, sizeof(EditorObjective));
            pos = putData(map, pos, &dword_7844A8->objectives[k], sizeof(EditorObjective));
        }
    }
    if (dword_7844A8->numGroups > 0) {
        for (groupNo = 0; groupNo < dword_7844A8->numGroups; groupNo++) {
            EditorGroup *group = &dword_7844A8->groups[groupNo];

            if (group->kind == 3) {
                int j;

                /* the tiles are replaced by their numbers for the copy, then put back */
                for (j = 0; j < dword_7844A8->groups[groupNo].amount; j++) {
                    ItemPos *at = sub_320FA0(&dword_7844A8->groups[groupNo], j);

                    targets[j] = dword_7844A8->groups[groupNo].tiles3.tile[j].tile;
                    S16(&dword_7844A8->groups[groupNo].tiles3.tile[j], 4) = sub_331E50(targets[j], *at);
                    S32(&dword_7844A8->groups[groupNo].tiles3.tile[j], 0) = tileIndex(dword_7844A8->groups[groupNo].tiles3.tile[j].tile);
                }
                CHUNK(MAP_CHUNK_GROUP, 144);
                putData(map, pos, &dword_7844A8->groups[groupNo], 144);
                for (j = 0; j < dword_7844A8->groups[groupNo].amount; j++)
                    dword_7844A8->groups[groupNo].tiles3.tile[j].tile = targets[j];
            } else if (group->kind == 10) {
                int j;

                for (j = 0; j < dword_7844A8->groups[groupNo].tiles.count; j++)
                    dword_7844A8->groups[groupNo].tiles.tile[j].unk04 = tileIndex(dword_7844A8->groups[groupNo].tiles.tile[j].tile) + 1;
                CHUNK(MAP_CHUNK_GROUP, 144);
                putData(map, pos, &dword_7844A8->groups[groupNo], 144);
            } else if (group->kind == 13 && sub_322150(groupNo)->verb == 7) {
                group->amount = mapCountItemsOf(group->item);
                CHUNK(MAP_CHUNK_GROUP, 144);
                putData(map, pos, &dword_7844A8->groups[groupNo], 144);
            } else {
                CHUNK(MAP_CHUNK_GROUP, 144);
                putData(map, pos, &dword_7844A8->groups[groupNo], 144);
            }
            pos += 144;
        }
    }
    {
        SavedUsers users;

        memset(&users, 0, sizeof(users));

        for (i = 0; i < 2; i++)
            for (j = 0; j < 4; j++)
                users.user[i][j] = sub_31DCD0((int *)&dword_7844A8->user[i][j]);
        CHUNK(0xC77670, sizeof(SavedUsers));
        pos = putData(map, pos, &users, sizeof(users));
    }
    dword_762C20.unk00 = dword_7844A8->score.unk00;
    dword_762C20.unk04 = dword_7844A8->score.unk04;
    dword_762C20.unk08 = dword_7844A8->score.unk08;
    dword_762C20.unk0C = dword_7844A8->score.value;
    dword_762C20.unk0D = dword_7844A8->score.unk10;
    chunk = AT(MapChunk);
    chunk->tag = 0xC77671;
    chunk->size = sizeof(SavedExtra);
    pos += sizeof(MapChunk);
    *AT(SavedExtra) = dword_762C20;
    pos += sizeof(SavedExtra);
    CHUNK(MAP_CHUNK_END, pos);
    sub_32A5B0(map, MAP_CHUNK_HEADER)->size = pos;
    sub_32A5B0(map, MAP_CHUNK_HEADER)->pad09 = numNodes;
    dword_7844A8->floor = floor;
    sub_31DA60();
    sub_31DA90();
    return pos;
}

#undef AT
#undef CHUNK

#define EDITOR dword_7844A8
#define NEW_ENTRY EDITOR->list[0].entry[EDITOR->list[0].total]
#define NEW_OBJECT EDITOR->objects[EDITOR->numObjects]
#define NEW_GROUP EDITOR->groups[EDITOR->numGroups]

/* puts one item of a map file on its tile */
static __forceinline void loadItem(MapTile *tile, ItemPos pos, SavedItem *si)
{
    MapItem item;
    ItemDef *def = &word_524F58[si->type];

    item.type = si->type;
    item.unk08 = si->unk10;
    item.variant = si->variant;
    if (item.type == 53 || item.type == 54 || item.type == 55) {
        unsigned int bits;

        item.setting[0] = si->unk00;
        item.setting[1] = si->unk04;
        item.setting[2] = si->unk08;
        item.setting[5] = si->unk0A;
        item.drop = si->drop;
        bits = si->unk0C;
        item.setting[3] = bits >> 4;
        item.setting[4] = bits & 0xF;
    } else if (item.type == 50 || item.type == 51 || item.type == 52) {
        item.setting[0] = si->unk00;
        item.setting[1] = si->unk04;
        item.setting[2] = si->unk08;
    } else if (item.type >= 10 && item.type <= 14) {
        item.setting[0] = si->unk00;
        item.setting[1] = si->unk04;
        item.setting[2] = si->unk08;
    } else if (item.type == 5 || item.type == 6) {
        item.number = si->unk00;
    } else if (item.type == 7 || item.type == 8) {
        item.number = si->unk00;
    } else if (def->category == 8 || def->category == 9 || def->category == 19 || def->category == 20
            || def->category == 21) {
        item.setting[0] = si->unk00;
        item.setting[1] = si->unk04;
    } else if (item.type == 67) {
        unsigned int bits = si->unk00;

        item.setting[2] = (bits >> 4) & 0xF;
        item.setting[3] = bits & 0xF;
        bits = si->unk0A;
        item.setting[0] = bits & 0xF;
        item.setting[1] = (bits >> 4) & 0xF;
        item.setting[4] = si->unk04;
        item.setting[5] = si->unk08;
    }
    mapItemAdd(tile, pos, &item);
}

/* NONMATCHING: 40 of 953 instructions, 26 without slots and registers; with `default: break;` in the outer switch, which the original does not show, three lines are left.
   Shown: the number of items is asked about in front of their loop (0x302243). Guesses: loadItem, that it gets the place by value and reads the values in the order in which sub_3006C0 writes them; that numTiles
   is set in front of keep. Differential test, seeds 1, 77, 5303: INCOMPLETE (no conclusive run, instruction limit); on 100 made-up map files the same, 949 of 953 instructions executed */
/* reads a map file into the editor, the reverse of sub_3006C0. flags: 1 keeps the floor and the screen, 2 takes the score of the profile.
   Returns 0 if the file is not one of this version */
int sub_301A90(void *map, int flags)
{
    char *data;
    int floor = EDITOR->floor;
    int screen = EDITOR->screen;
    int numTiles = -1;
    int keep = flags & 1;
    int own = ((unsigned int)flags >> 1) & 1;
    MapTile **tiles;
    MapChunk *chunk;
    int i, j;

    sub_32A600(map);
    if (!keep && !own)
        EDITOR->flags2 |= 0x800;
    else
        EDITOR->flags2 &= ~0x800;
    EDITOR->list[0].count[1] = 0;
    EDITOR->list[0].count[0] = 0;
    EDITOR->list[0].count[2] = 0;
    EDITOR->list[0].total = 0;
    sub_2FEBF0(0);
    if (keep) {
        EDITOR->floor = floor;
        EDITOR->screen = screen;
        EDITOR->unk00268 = EDITOR->floor > -2 ? EDITOR->floor - 1 : -2;
    } else {
        EDITOR->screen = 1;
    }
    sub_321C00();
    if (((MapFile *)map)->magic != MAP_FILE_MAGIC || ((MapFile *)map)->version != MAP_FILE_VERSION) {
        sub_2FEBF0(0);
        return 0;
    }
    data = (char *)map + sizeof(MapFile);
    tiles = memAlloc(4096, 0);
    chunk = (MapChunk *)data;
    data += sizeof(MapChunk);
    while (chunk->tag != MAP_CHUNK_END) {
        switch (chunk->tag) {
        case MAP_CHUNK_HEADER: {
            MapHeader *header = (MapHeader *)data;

            dword_78402C = header->unk0C;
            if (dword_784020 != header->tileSet) {
                dword_784020 = header->tileSet;
                dword_78402C = stageUnk0D(dword_784020);
                EDITOR->flags |= 0x12;
            }
            EDITOR->unk00210 = header->song;
            EDITOR->unk00220 = header->unk10;
            EDITOR->weather = header->weather;
            EDITOR->gameMode = 0;
            EDITOR->unk00214 = 0;
            dword_784028 = header->itemSet;
            dword_784024 = header->weaponSet;
            EDITOR->tileSet = dword_784020;
            EDITOR->unk00208 = sub_3118F0();
            if (header->flags) {
                int count = sub_311910();
                int *has = sub_311920();

                for (i = 1; i < count; i++)
                    if (header->flags & (1 << i))
                        has[i] = 1;
                if (header->flags & 1)
                    EDITOR->gameMode = 1;
                if (header->flags & 0x8000)
                    EDITOR->unk00214 = 1;
                EDITOR->unk00218 = (header->flags >> 16) & 1;
                EDITOR->unk0021C = ((unsigned int)header->flags >> 17) & 1;
            }
            EDITOR->weapons.count = header->weapons.count;
            for (i = 0; i < 10; i++) {
                EDITOR->weapons.slot[i].weapon = header->weapons.slot[i].weapon;
                EDITOR->weapons.slot[i].ammo = header->weapons.slot[i].ammo;
                U8(&EDITOR->weapons.slot[i], 3) = header->weapons.slot[i].pad02;
            }
            EDITOR->characters.count = header->characters.count;
            for (i = 0; i < EDITOR->characters.count; i++)
                EDITOR->characters.item[i] = header->characters.item[i];
            header->name[31] = 0;
            header->text[223] = 0;
            header->text2[223] = 0;
            strcpy(byte_783F00, header->name);
            strcpy(byte_783E00, header->text);
            strcpy(byte_783CE0, header->text2);
            numTiles = header->numTiles;
            EDITOR->unk00228 = header->unk242;
            memcpy(EDITOR->unk11488, header->unk24C, sizeof(EDITOR->unk11488));
            break;
        }
        case 0xC7766B: {
            SavedEntry *in = (SavedEntry *)data;

            NEW_ENTRY.x = in->x;
            NEW_ENTRY.y = in->y;
            NEW_ENTRY.z = in->z;
            NEW_ENTRY.unk06 = in->kind;
            NEW_ENTRY.kind = in->unk04;
            NEW_ENTRY.id = in->id;
            NEW_ENTRY.unk08 = in->unk05;
            NEW_ENTRY.unk09 = in->unk06;
            switch (NEW_ENTRY.kind) {
            case 0:
                EDITOR->list[0].count[0]++;
                break;
            case 1:
                EDITOR->list[0].count[1]++;
                break;
            case 2:
                EDITOR->list[0].count[2]++;
                break;
            }
            EDITOR->list[0].total++;
            break;
        }
        case MAP_CHUNK_TILES: {
            char *at = data;
            int i;

            for (i = 0; i < numTiles; i++) {
                SavedTile *in = (SavedTile *)at;
                MapTile *tile = mapTileCreate(in->type, in->x, in->y, in->z, in->rot, 0);

                tile->light.colour = lightColourFind((((unsigned int)in->colour[0] >> 1) & 0x7F7F7F00) + 0x80);
                tile->light.unk04 = (unsigned char)in->unk22;
                tile->light.unk0C = in->unk18;
                tile->light.unk10 = in->unk14;
                tile->light.flags = lightColourFind((((unsigned int)in->colour[1] >> 1) & 0x7F7F7F00) + 0x80);
                tile->unk44 = in->unk1C;
                mapAddTiles(tile, 0);
                tiles[i] = tile;
                at += (sub_333700(in->type) + sub_2FDF50(in->type)) * 8 + 40;
                if (in->numItems > 0) {
                    for (j = 0; j < in->numItems; j++) {
                        SavedItem *si = (SavedItem *)at;
                        ItemPos pos;

                        pos.x = si->x;
                        pos.y = si->y;
                        pos.z = si->z;
                        loadItem(tile, pos, si);
                        at += (si->numNodes * 4 + 27) & ~3;
                    }
                }
            }
            break;
        }
        case MAP_CHUNK_OBJECT: {
            SavedObject *in = (SavedObject *)data;
            ObjectTarget *target = NEW_OBJECT.target;
            int i;

            for (i = 0; i < in->numTargets; i++, target++) {
                target->tile = tiles[in->target[i].tile];
                sub_332330(target->tile, &target->pos, in->target[i].node);
                target->unk0C = in->target[i].unk03;
            }
            NEW_OBJECT.numTargets = in->numTargets;
            NEW_OBJECT.unk5C = in->unk2E;
            strcpy(NEW_OBJECT.name, in->name);
            NEW_OBJECT.unk24 = in->index;
            NEW_OBJECT.unk38 = in->unk38;
            NEW_OBJECT.unk3C = in->unk3C;
            NEW_OBJECT.unk40 = in->unk40;
            NEW_OBJECT.unk28 = in->unk24;
            NEW_OBJECT.unk2C = in->unk26;
            NEW_OBJECT.unk30 = in->unk28;
            NEW_OBJECT.kind = in->kind;
            NEW_OBJECT.unk48 = in->unk2A + 1;
            NEW_OBJECT.direction = in->direction;
            NEW_OBJECT.unk4C = in->unk30;
            NEW_OBJECT.unk44 = in->unk31;
            NEW_OBJECT.unk40 = in->unk40;
            NEW_OBJECT.type = in->type;
            EDITOR->numObjects++;
            break;
        }
        case MAP_CHUNK_ACTION:
            EDITOR->actions[EDITOR->numActions] = *(EditorAction *)data;
            EDITOR->numActions++;
            break;
        case 0xC7766E:
            EDITOR->objectives[EDITOR->numObjectives] = *(EditorObjective *)data;
            EDITOR->numObjectives++;
            EDITOR->objectivesUsed += ((EditorObjective *)data)->unk21C == 1;
            EDITOR->unk041DC += ((EditorObjective *)data)->type == 1;
            break;
        case MAP_CHUNK_GROUP:
            NEW_GROUP = *(EditorGroup *)data;
            if (NEW_GROUP.kind == 3) {
                for (i = 0; i < NEW_GROUP.amount; i++)
                    NEW_GROUP.tiles3.tile[i].tile = tiles[(int)NEW_GROUP.tiles3.tile[i].tile];
            } else if (NEW_GROUP.kind == 10) {
                EditorGroup *group = &NEW_GROUP;

                for (i = 0; i < group->tiles.count; i++)
                    group->tiles.tile[i].tile = tiles[group->tiles.tile[i].unk04 - 1];
            }
            EDITOR->numGroups++;
            break;
        case 0xC77670: {
            SavedUsers *users = (SavedUsers *)data;

            for (i = 0; i < 2; i++)
                for (j = 0; j < 4; j++)
                    sub_31DD10((int *)&EDITOR->user[i][j], users->user[i][j]);
            break;
        }
        case 0xC77671:
            sub_2FE0F0((SavedScore *)data, &EDITOR->score, own);
            break;
        case 0xC77672:
            dword_783A80 = *(Colours *)data;
            break;
        case MAP_CHUNK_GROUP_DATA: {
            int rest = 19200 - chunk->size;

            memcpy(sub_3210C0(), data, chunk->size);
            memset((char *)sub_3210C0() + chunk->size, 0, rest);
            break;
        }
        case 0xC77674: {
            char lights[2000];

            memset(lights, 0, 2000);
            memcpy(lights, data, chunk->size);
            sub_320EA0((TileLight *)lights, (unsigned int)chunk->size / sizeof(TileLight));
            break;
        }
        case 0xC77675: {
            char places[3000];

            memset(places, 0, 3000);
            memcpy(places, data, chunk->size);
            sub_320FC0((ItemPos *)places, chunk->size);
            break;
        }
        }
        data += chunk->size;
        chunk = (MapChunk *)data;
        data += sizeof(MapChunk);
    }
    if (!keep)
        sub_2FE160();
    memFree(tiles);
    if (sub_31BDB0())
        EDITOR->flags |= 1;
    sub_325610();
    groupSaveAllLights();
    sub_31E160();
    return 1;
}

#undef EDITOR
#undef NEW_ENTRY
#undef NEW_OBJECT
#undef NEW_GROUP

void sub_302A20(void)
{
    dword_784020 = 3;
    dword_784028 = 9;
    dword_784024 = 11;
    dword_78402C = stageUnk0D(3);
    dword_78407C = 0;
}

/* starts the map maker: memory, menu styles, and the map in g_mapData if there is one */
void sub_302A60(void)
{
    int saved = dword_78407C;
    Rect rect;

    dword_761404 = 0;
    sub_2FE360();
    dword_7844A8->gameMode = 1;
    dword_7844A8->unk0022C = 0.5f;
    dword_7844A8->unk00230 = 1;
    dword_7844A8->soundOn = 1;
    sub_2FE2B0();
    sub_3381A0();
    blockInitPool(1, 6, 570 * 1024);                 /* 0x8E800; as 570 * 1024 a guess */
    dword_783B90 = memAlloc(656, 1);
    memset(dword_783B90, 0, 652);
    sub_86130();
    sub_3132D0();
    sub_32A860();
    sub_81470();
    sub_70DB0(0);
    sub_74F70();
    itemStyleCreate(0, -1);
    sub_805A0(9600);
    sub_805B0(0, 0);
    sub_80610(1.5f, 1.5f);
    sub_805D0(2.5f, 4.0f, 2.5f, 4.0f);
    sub_80670(0.0f, 0.1f, 0.2f, 1.0f);
    sub_80B30(18, 3, 4);
    sub_806B0(0.2f, 4.0f, 2.0f, 2.0f, 2.0f);
    sub_806F0(1, -3.75f, -0.25f, 0);
    sub_80780((int)sub_2FC030);
    sub_807A0((int)sub_30B480);
    itemStyleCreate(2, 0);
    sub_805A0(9088);
    sub_805B0(0, 0);
    sub_805D0(1.5f, 2.5f, 4.0f, 2.5f);
    sub_80670(0.0f, 0.1f, 0.2f, 1.0f);
    sub_806F0(0, -1.65f, 1.65f, 0);
    itemStyleCreate(1, 2);
    sub_805B0(1, 1);
    sub_805D0(4.0f, 2.5f, 2.5f, 2.5f);
    sub_806F0(1, -1.65f, 1.65f, 0);
    itemStyleCreate(3, 0);
    sub_805A0(8576);
    sub_80670(0.0f, 0.1f, 0.05f, 0.0f);
    sub_805D0(0.0f, 1.0f, 0.0f, 1.0f);
    sub_806F0(1, -3.5f, 0.0f, 0);
    sub_80730(0, 0, 0, 0, 0, 0);
    itemStyleCreate(4, 3);
    itemStyleCreate(5, 0);
    sub_805A0(9600);
    sub_805B0(2, 2);
    sub_80670(0.0f, 0.1f, 0.05f, 0.0f);
    sub_805D0(2.5f, 4.0f, 2.5f, 4.0f);
    itemStyleCreate(6, 5);
    sub_805B0(2, 2);
    sub_80670(0.0f, 0.1f, 0.05f, 0.0f);
    sub_805D0(2.5f, 4.0f, 2.5f, 4.0f);
    itemStyleCreate(7, 0);
    sub_805D0(5.0f, 1.0f, 1.0f, 1.0f);
    sub_806F0(0, 0.45f, 4.0f, 0);
    sub_80730(0, (int)sub_31DF30, 0, 0, 0, 0);
    frameStyleCreate(0, -1);
    frameStyleSet(3.0f, 3.0f, 3.0f, 3.0f);
    boxStyleCreate(0, -1);
    sub_809D0(0, 0x696E737F, 0x1414147F);
    sub_809D0(1, 0x696E737F, 0x46323232);
    sub_809D0(2, 0x696E737F, 0x46323232);
    sub_809D0(3, 0x0A0A0A78, 0x1E141450);
    sub_809D0(4, 0x0A0A0A50, 0x3C28281E);
    sub_809F0(0, 0x1E2D4646);
    sub_809F0(1, 0x2D4B697F);
    sub_809F0(2, 0x69737F7F);
    sub_809F0(3, 0x1E283237);
    sub_80A10(3, 0x41);
    sub_80A10(0, 0x7F7F7F7F);
    sub_80A10(1, 0x0F1E3250);
    sub_80A30(0x23252A7F, 0x1C242F7F, 0x05030A7F, 0x0C08107F);
    sub_80A60(0x414B5A7F, 0x414B647F, 0x2828377F, 0x2828377F, 127, 1.3f);
    sub_80AA0(0x484A5A7F, 0x1A1B227F, 1.33f);
    sub_80AD0(0x32283700, 0x41415000, 0x19141900);
    boxStyleCreate(1, 0);
    sub_80A30(0x34343C7F, 0x34343C7F, 0x1A1B227F, 0x1A1B227F);
    sub_80A60(0x42464C7F, 0x42464C7F, 0x34363E7F, 0x34363E7F, 127, 1.33f);
    boxStyleCreate(2, 0);
    menuStyleCreate(0, -1);
    menuStyleSetIds(0, 0, 0);
    menuStyleSetIds(1, 1, 0);
    menuStyleSetIds(2, 2, 0);
    menuStyleSetIds(3, 3, 1);
    menuStyleSetIds(4, 4, 1);
    menuStyleSetIds(5, 5, 0);
    menuStyleSetIds(6, 6, 0);
    menuStyleSetFrame(0);
    menuStyleCreate(1, 0);
    menuStyleSetIds(0, 7, 2);
    menuStyleSetFrame(0);
    menuStyleClearEdit();
    menuStyleSelect(0);
    sub_70C30(unk_7842C0, 0);
    sub_74BF0(unk_7840C0, 1, &off_52CD50[5], 5);
    dword_7842A8 = sub_79D20(0, (int)unk_7842C0, (int)unk_7840C0);
    sub_71010();
    dword_783FFC = memAlloc(MAP_MAX_TILES * sizeof(MapTile), 1);
    dword_784008 = memAlloc((MAP_MAX_ITEMS * sizeof(MapItem) + 15) & ~15, 1);
    dword_762D68 = (int)memAlloc(432, 1);
    mapGridAlloc();
    sub_2FEBF0(0);
    dword_7844AC = 0.0f;
    sub_32CCB0();
    tileShapesAlloc();
    tileShapesClear();
    tileShapesBuild();
    sub_309050();
    dword_7844A8->flags2 &= 0x200;
    if (*(int *)g_mapData == MAP_FILE_MAGIC) {
        sub_301A90(g_mapData, 2);
        if (!sub_32A5B0(g_mapData, 0xC77672))
            dword_783A80 = dword_52DEE0;
        sub_309050();
        sub_308F40();
        dword_7844A8->flags2 &= ~0x200;
    } else {
        dword_783A80 = dword_52DEE0;
        tileLightInit(&dword_783A60, 1);
        sub_154BC0(dword_783A80.c[dword_783A60.colour], flt_783B80);
    }
    sub_334EB0();
    sub_30CD40(-1, -1);
    textSetFont(21);
    sub_C6390(8);
    sub_3366A0();
    sub_312D60();
    sub_77720();
    rect.x0 = dword_7BA180 + (dword_7BA038 * 1.0f);
    rect.y0 = dword_7BA184 + (dword_7BA188 * 0.0f);
    rect.x1 = dword_7BA180 + (dword_7BA038 * 98.0f);
    rect.y1 = dword_7BA184 + (dword_7BA188 * 96.0f);
    sub_71590(&rect);
    sub_30CD40(-1, -1);
    dword_78407C = saved;
}

/* the options of the thing that a group stands for, as a text */
char *sub_3031B0(int id)
{
    char *a, *b, *c;

    memset(byte_762C30, 0, 128);
    switch (dword_7844A8->groups[id].item) {
    case 53:
    case 54:
    case 55: {
        MapItem *item = sub_2FE480(0, id);

        if (item) {
            if (item->text[20] & 0x80)
                a = sub_3D7B0(2537);
            else
                a = sub_3D7B0(2536);
            if (item->text[20] & 8)
                b = sub_3D7B0(2538);
            else
                b = sub_3D7B0(2539);

            sprintf(byte_762C30, "%s \n %s", a, b);
            return byte_762C30;
        }
        break;
    }
    case 70: {
        int i = sub_2FE4E0(id);

        if (i != -1) {
            if (dword_7844A8->list[0].entry[i].unk09 & 1)
                a = sub_3D7B0(2558);
            else
                a = sub_3D7B0(2557);
            if (dword_7844A8->list[0].entry[i].unk09 & 8)
                b = sub_3D7B0(2559);
            else
                b = sub_3D7B0(2560);
            if (dword_7844A8->list[0].entry[i].unk09 & 4)
                c = sub_3D7B0(2561);
            else
                c = sub_3D7B0(2562);

            sprintf(byte_762C30, "%s \n %s \n %s", a, b, c);
            return byte_762C30;
        }
        break;
    }
    }
    if (dword_7844A8->groups[id].kind == 11) {
        int i = sub_2FE4E0(id);

        if (i != -1) {
            if (dword_7844A8->list[0].entry[i].unk09 & 2)
                return sub_3D7B0(2557);
            return sub_3D7B0(2558);
        }
    }
    return 0;
}

/* name of something that can be placed, where the sets decide it */
char *sub_303350(int item)
{
    switch (item) {
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
        return sub_3D7B0(sub_2FE780(item - 17)->name);
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
        return sub_2FE7A0(item - 23);
    case 56:
    case 57:
    case 58:
    case 59:
    case 60:
    case 61:
    case 62:
    case 63:
    case 64:
    case 65: {
        WeaponSet *set = sub_2C0290(sub_3129D0());

        int weapon = set->slot[item - 56].weapon;
        int ammo = set->slot[item - 56].ammo;

        return sub_3D7B0(sub_2BE650(weapon, ammo));
    }
    case 29:
    case 30:
    case 31:
    case 32:
        return sub_3D7B0(word_524F58[item].text);
    }
    return 0;
}

char *sub_303430(MapItem *item)
{
    char *text = sub_303350(item->type);

    if (!text)
        return sub_3D7B0(word_524F58[item->type].text);
    return text;
}
