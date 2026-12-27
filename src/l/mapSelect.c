#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "front.h"
#include "editor.h"
#include "menu.h"
#include "sound.h"
#include "text.h"
#include "game.h"
#include "draw.h"
#include "profile.h"
#include "weapons.h"
#include "preview.h"
#include "maptiles.h"
#include "icons.h"
#include "system.h"
#include "drawcalls.h"
#include "uicalls.h"
#include "mapview.h"
#include "matchvars.h"
#include "mapcalls.h"
#include "menucalls.h"
#include "gamecalls.h"


void sub_748B0(int button);

/* map maker: selection, placed lists, objectives that refer to tiles */

static int dword_762CB0;                    /* ticks towards the next step from floor to floor */





extern int   dword_762AE0[80];              /* item types already in memory */
extern int   unk_7842C0[122];

extern MenuDef off_52DE8C[1];
extern IdSet dword_52D3F8;


#define CURSOR_X ((dword_7BA260[dword_7BA9E0].cursorX - dword_783EE0) * dword_783DD4 + dword_783DD8)
#define CURSOR_Y ((dword_7BA260[dword_7BA9E0].cursorY - dword_783DC4) * dword_783F20 + dword_783CC0)

void  sub_309160(float x, float y);
int   sub_2FB9D0(ItemPos pos);
void  sub_322300();
void  sub_3260A0(void);
void  sub_308EB0(void);
char  sub_334770(MapTile *tile, ItemPos pos);
Menu *sub_31BE40(void);
void  sub_323220(void);
void  editorObjectSetCurrent(unsigned char object);
int sub_31D2C0(EditorObject *obj);
int   sub_324E00(void), sub_324DA0(void), sub_31FF30(int item), sub_328630(int item);
void  sub_324E80(int group, int target);
int   sub_2FBDE0(void);
void  sub_2FBAB0(void), sub_2FBBC0(void), sub_2FEB50(void);
MapItem *sub_303460(MapTile *tile, ItemPos pos, MapItem *item, MenuCallback ok);
void  pakSetSearchOnly(int);
void  sub_32F8E0(void);
void  sub_32F4C0(MapTile *tile);
void  sub_32D440(int type, float angle);
void  sub_331BE0(ItemPos *pos);
char  sub_3348C0(ItemPos pos);
int   sub_3004E0(int make);
void  sub_2FC200(void), sub_2FB020(void);
MapTile *sub_2FC2A0(void);
void  sub_2FA720(void), sub_2FEE60(void);
void  sub_2FEBB0(MapTile *tile, TileLight light);
void  lightFadeSelected(int up);
int   tileLightDiffers();
int sub_31A1B0(MapTile *tile);
void tileLightClone(TileLight *light);
extern MenuDef off_52E010[1];
extern float dword_783F2C, dword_783F28, dword_783DC0, dword_783DCC;
extern float dword_528C98[4];               /* angle for each direction */
extern signed char byte_783CC8;
extern MenuDef off_52E098[1], off_52E0A8[1];
int   sub_3226C0(MapTile *tile);
int   sub_316200(MapTile *tile, int type);
MapTile *sub_3163D0(MapTile *tile, int kind);
void  sub_308420(MapItem *items, int *counts);
char *sub_308460(int kind);
void *sub_2FFE10(void);
void  sub_2FAF70(void);
void  sub_2FFEE0(int unused);
void  sub_2FB6B0(Menu *menu), sub_2FB6D0(Menu *menu), sub_2FB700(Menu *menu);
void  sub_2FB580(void), sub_2FB910(void);
Menu *sub_79E40(Menu *parent, char *text, char **choices, int *values, int userData, int count);
#define FOCUSED() menuGetFocused(dword_7BA260[dword_7BA9E0].root)

void  sub_331AB0(ItemPos *);
void  mapTileDelete(MapTile *);
void sub_32F680(void), sub_32F420(void), sub_3356A0(void);

void  debugNull();
MapTile *mapTileAlloc(void);
void  sub_308120(MapTile *from, MapTile *to);
void  mapTileListDelete(MapTile *);
void  sub_2FB0D0(int);
int   sub_335890(float x, float y), sub_335900(float x, float y);
int   sub_314D60(void);
void  sub_3159C0(void);

typedef struct MapCell { int x, y, z; } MapCell;

static __inline int tileHas(MapTile *t, MapCell c)
{
    return c.x >= (int)t->x && c.x <= (int)(t->shape[t->rot]->width + t->x)
        && c.y >= (int)t->y && c.y <= (int)(t->shape[t->rot]->depth + t->y)
        && c.z >= (int)t->z && c.z < (int)(t->shape[t->rot]->height + t->z);
}

static __inline void setCell(MapCell *cell, int x, int y, int z)
{
    cell->x = x;
    cell->y = y;
    cell->z = z;
}

/* the two cells an entry lies between */
static __inline void entryCells(PlacedEntry *e, MapCell *a, MapCell *b)
{
    a->x = e->x;
    a->y = e->y;
    a->z = e->z;
    if (e->unk06 & 1) {
        b->x = e->x + 1;
        b->y = e->y;
        b->z = e->z;
    } else {
        b->x = e->x;
        b->y = e->y + 1;
        b->z = e->z;
    }
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

/* turns a place inside a tile by 90 degrees, as sub_2FE8C0 */
static __inline void placeTurn(short *px, short *py, TileShape *shape, int dir)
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

/* the list an item goes to, -1 if it is not an entry */
static __inline int entryKind(int type)
{
    if (word_524F58[type].category != 34)
        return -1;
    switch (type) {
    case 70:
        return 0;
    case 71:
        return 1;
    default:
        return -1;
    }
}

/* may an item of this group be placed? Only its own group is asked */
static __inline int groupAllowed(MapItem *item, int i)
{
    int (*allowed)(void) = dword_524BE0[i].allowed;

    if (item->type != -1 && word_524F58[item->type].category == i && allowed)
        return allowed() != 0;
    return 1;
}

/* the item for an entry, as sub_2F8020 */
static __inline int entryType(int kind)
{
    switch (kind) {
    case 0:
        return 70;
    case 1:
        return 71;
    case 2:
        return -1;
    }
    return -1;
}

/* 1 if an entry of this kind does not take over MapItem.unk20: only kind 0 does */
static __inline int entryPlain(int kind)
{
    switch (kind) {
    case 0:
        return 0;
    case 1:
    case 2:
        return 1;
    }
    return 1;
}

static __inline int takeNumber(void)
{
    int number = dword_7844A8->newItem.number;

    if ((number & 15) && number > 0) {
        dword_7844A8->newItem.number = -1;
        return number;
    }
    return 2;
}

static __inline int wrap(int v, int max)
{
    if (v > max)
        v = 0;
    else if (v < 0)
        v = max;
    return v;
}

/* does a group refer to an item in the held tiles? */
/* the same as showHelp; the large functions use up the budget for inlining */
static __forceinline void helpOnce(int message)
{
    if (!(dword_7844A8->flags & 0x20)) {
        sub_3370A0(message);
        dword_7844A8->flags |= 0x20;
    }
}

static __forceinline int heldInUse(MapTile *t)
{
    MapItem *item;

    for (; t; t = t->next)
        for (item = t->items; item; item = item->next)
            if (item->variant >= 0)
                return 1;
    return 0;
}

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

static __inline void placedSet(PlacedEntry *d, PlacedEntry s)
{
    d->x = s.x;
    d->y = s.y;
    d->z = s.z;
    d->unk06 = s.unk06;
    d->kind = s.kind;
    d->id = s.id;
    d->unk08 = s.unk08;
    d->unk09 = s.unk09;
}

void sub_2F7AB0(void)
{
    unk_784080 = dword_7840A0;
    dword_7844A8->flags2 |= 0x8000000;
    dword_762CB0 = 0;
}

/* moves the view so that a point of the map comes to a place on the screen */
void sub_2F7AF0(float mapX, float mapY, int floor, float screenX, float screenY)
{
    MapView *v = &unk_784080;
    unk_784080 = dword_7840A0;
    v->unk00[4] = mapX - (16.0f / v->unk00[2]) * screenX;
    v->unk00[6] = 16.0f;
    v->floor = floor;
    v->unk00[5] = mapY - (((v->unk00[3] / v->unk00[2]) * v->unk00[6]) / v->unk00[3]) * screenY;
    dword_7844A8->flags2 |= 0x8000000;
    dword_762CB0 = 0;
}

/* moves the view towards the one that is wanted. */
void sub_2F7BA0(void)
{
    if (dword_7844A8->flags2 & 0x8000000) {
        float dx, dy, dz;
        int up;

        dx = (unk_784080.unk00[4] - dword_783DD8) * 0.05f;
        dy = (unk_784080.unk00[5] - dword_783CC0) * 0.05f;
        dz = (unk_784080.unk00[6] - dword_783DE0) * 0.05f;
        up = unk_784080.floor - dword_7844A8->floor;
        if (absf(dx) < 0.01f)
            dx = 0.0f;
        if (absf(dy) < 0.01f)
            dy = 0.0f;
        if (absf(dz) < 0.01f)
            dz = 0.0f;
        sub_309160(dword_4E7948 * dx, dword_4E7948 * dy);
        dword_783DE0 += dword_4E7948 * dz;
        dword_762CB0 += dword_4E7940;
        if (dword_762CB0 > 10) {
            if (up > 0)
                dword_7844A8->floor++;
            else if (up < 0)
                dword_7844A8->floor--;
            dword_7844A8->unk00268 = dword_7844A8->floor > -2 ? dword_7844A8->floor - 1 : -2;
            dword_762CB0 -= 10;
        }
        if (dx == 0.0f && dy == 0.0f && dword_7844A8->floor == unk_784080.floor && dz == 0.0f)
            dword_7844A8->flags2 &= ~0x8000000;
        sub_308EB0();
    }
}

static void sub_2F7DE0(int index, PlacedList *list)
{
    PlacedEntry *e = &list->entry[index];
    int i;

    switch (e->kind) {
    case 0:
        list->count[0]--;
        break;
    case 1:
        list->count[1]--;
        break;
    case 2:
        list->count[2]--;
        break;
    default:
        return;
    }
    list->total--;
    for (i = index; i < list->total; i++)
        placedSet(&list->entry[i], list->entry[i + 1]);
    if (list->total != list->count[0] + list->count[1] + list->count[2]) {
        list->total = 0;
        list->count[0] = 0;
        list->count[1] = 0;
        list->count[2] = 0;
        for (; index < list->total; index++) {
            switch (e->kind) {
            case 0:
                list->count[0]++;
                break;
            case 1:
                list->count[1]++;
                break;
            case 2:
                list->count[2]++;
                break;
            default:
                return;
            }
            list->total++;
        }
    }
}

void sub_2F7EF0(int index)
{
    sub_2F7DE0(index, &dword_7844A8->list[0]);
    if (dword_7844A8->selZone == index)
        dword_7844A8->selZone = -1;
}

/* an entry of the first list that lies at the tile and has an id, or -1 */
static void sub_2F8040(int i)
{
    if (i > -1 && i < dword_7844A8->list[0].total) {
        int type;

        switch (dword_7844A8->list[0].entry[i].kind) {
        case 0:
            type = 70;
            break;
        case 1:
            type = 71;
            break;
        case 2:
            type = -1;
            break;
        default:
            type = -1;
            break;
        }
        dword_7844A8->newItem.type = type;
        dword_7844A8->newItem.unk08 = 0;
        dword_7844A8->newItem.variant = dword_7844A8->list[0].entry[i].id;
        dword_7844A8->newItem.unk20 = dword_7844A8->list[0].entry[i].unk08;
        dword_7844A8->newItem.number = dword_7844A8->list[0].entry[i].unk09;
        showHelp(1);
        sub_2F7EF0(i);
    }
}

/* the cell of the map under a point, and the tile it belongs to in hoverTile; held tiles count when flag 0x800000 is set */
int sub_2F8140(float x, float y, float z)
{
    MapTile *t = mapTileAt(x, y, z);

    if (t) {
        TileShape *s = t->shape[t->rot];

        dword_7844A8->hoverTile = t;
        dword_7844A8->flags2 &= ~0x10;
        return s->cells[abs((int)(z - t->z))][(int)(y - t->y) * s->width + (int)(x - t->x)];
    }
    if ((dword_7844A8->flags2 & 0x800000) && dword_7844A8->held) {
        float cx = CURSOR_X;
        float cy = CURSOR_Y;

        for (t = dword_7844A8->held; t; t = t->next) {
            TileShape *s = t->shape[t->rot];
            int level = abs((int)t->z);

            if (level < s->height) {
                float x0 = t->x + cx;
                float y0 = t->y + cy;

                if (x > x0 && x < s->width + x0 && y > y0 && y < s->depth + y0) {
                    dword_7844A8->flags2 |= 0x10;
                    dword_7844A8->hoverTile = t;
                    return s->cells[level][(int)(y - y0) * s->width + (int)(x - x0)];
                }
            }
        }
    }
    dword_7844A8->hoverTile = 0;
    return 0;
}

MapItem *sub_2F82E0(void)
{
    ItemPos pos;

    sub_331AB0(&pos);
    if (dword_7844A8->hoverTile)
        return mapItemFind(dword_7844A8->hoverTile, pos, -1);
    return 0;
}

/* the area on the map in which the cursor touches a link */
static void sub_2F8330(TileLink *link, int x, int y, float *x0, float *y0, float *x1, float *y1)
{
    switch (link->kind) {
    case 1:
    case 3:
    case 7:
    case 9:
        *x0 = x + 0.1f;
        *x1 = (x + link->side) - 0.1f;
        *y0 = y - 0.4f;
        *y1 = y + 0.4f;
        break;
    case 2:
    case 4:
    case 8:
    case 10:
        *x0 = x - 0.4f;
        *x1 = x + 0.4f;
        *y0 = (float)y;
        *y1 = (float)(y + link->side);
        break;
    case 11:
    case 13:
        *x0 = x - 1.0f;
        *x1 = (float)x;
        *y0 = y - 1.0f;
        *y1 = (float)y;
        break;
    case 12:
    case 14:
        *x0 = (float)x;
        *x1 = x + 1.0f;
        *y0 = y - 1.0f;
        *y1 = (float)y;
        break;
    case 5:
    case 6:
        break;
    }
}

/* the link of a tile that the cursor touches, and the cell inside the tile; -1 if none */
int sub_2F8450(MapTile *tile, int *px, int *py)
{
    float cx = CURSOR_X;
    float cy = CURSOR_Y;
    TileShape *s = tile->shape[tile->rot];
    int i;

    for (i = 0; i < s->numLinks; i++) {
        TileLink *link = &s->links[i];
        float lx = link->unk01 + tile->x;
        float ly = link->unk02 + tile->y;

        if (link->level + (int)tile->z == dword_7844A8->floor) {
            float x0, x1, y0, y1;

            sub_2F8330(link, (int)lx, (int)ly, &x0, &y0, &x1, &y1);
            if (cx >= x0 && cx <= x1 && cy >= y0 && cy <= y1) {
                if (link->kind < 5) {
                    if (link->kind & 1) {
                        *px = (int)((int)cx - lx);
                        *py = (int)(cy - ly + 0.5f);
                    } else {
                        *px = (int)(cx - lx + 0.5f);
                        *py = (int)((int)cy - ly);
                    }
                } else {
                    *px = (int)((int)cx - lx);
                    *py = (int)((int)cy - ly);
                }
                return i;
            }
        }
    }
    return -1;
}

/* the entry of the first list that the cursor touches, or -1 */
int sub_2F8610(void)
{
    float cx = CURSOR_X;
    float cy = CURSOR_Y;
    int i;

    for (i = 0; i < dword_7844A8->list[0].total; i++) {
        if (dword_7844A8->list[0].entry[i].z == dword_7844A8->floor) {
            float x0, y0, x1, y1;

            if (dword_7844A8->list[0].entry[i].unk06 >= 11) {
                x0 = dword_7844A8->list[0].entry[i].x;
                y0 = dword_7844A8->list[0].entry[i].y;
                x1 = dword_7844A8->list[0].entry[i].x + 1.0f;
                y1 = dword_7844A8->list[0].entry[i].y + 1.0f;
            } else if (dword_7844A8->list[0].entry[i].unk06 & 1) {
                x0 = dword_7844A8->list[0].entry[i].x;
                y0 = dword_7844A8->list[0].entry[i].y - 0.28f;
                x1 = dword_7844A8->list[0].entry[i].x + 1.0f;
                y1 = dword_7844A8->list[0].entry[i].y + 0.03f;
            } else {
                x0 = dword_7844A8->list[0].entry[i].x - 0.3f;
                y0 = dword_7844A8->list[0].entry[i].y - 0.14f;
                x1 = dword_7844A8->list[0].entry[i].x + 0.3f;
                y1 = (dword_7844A8->list[0].entry[i].y - 0.03f * 3) + 1.0f;
            }
            if (cx >= x0 && cx < x1 && cy >= y0 && cy < y1)
                return i;
        }
    }
    return -1;
}

/* the tile, and its link, on the other side of a link of a tile */
void sub_2F8A20(MapTile *tile, int n, int x, int y, MapTile **other, int *otherLink)
{
    TileLink *link = &tile->shape[tile->rot]->links[n];
    int cx = (int)((float)link->unk01 + x + tile->x);
    int cy = (int)((float)link->unk02 + tile->y + y);
    int cz = (int)(link->level + tile->z);

    if (link->unk05 == 4) {
        *other = tile;
        *otherLink = n;
        return;
    }
    switch (link->kind) {
    case 1:
        sub_2F8140((float)cx, cy - 1.0f, (float)cz);
        break;
    case 4:
        sub_2F8140(cx - 1.0f, (float)cy, (float)cz);
        break;
    default:
        sub_2F8140((float)cx, (float)cy, (float)cz);
        break;
    }
    *other = dword_7844A8->hoverTile;
    if (otherLink) {
        if (dword_7844A8->hoverTile)
            *otherLink = sub_2F8780(dword_7844A8->hoverTile, cx, cy, cz, link->kind, 1);
        else
            *otherLink = -1;
    }
}

/* objective << 16 | target, or -1 */
int sub_2F8B40(MapTile *tile, ItemPos pos)
{
    int i, j;

    for (i = 0; i < dword_7844A8->numObjects; i++) {
        EditorObject *o = &dword_7844A8->objects[i];
        ObjectTarget *t = o->target;
        for (j = 0; j < o->numTargets; j++, t++)
            if (t->tile == tile && t->pos.x == pos.x && t->pos.y == pos.y && t->pos.z == pos.z)
                return (i << 16) | (j & 0xFFFF);
    }
    return -1;
}

void sub_2F8BD0(MapTile *tile)
{
    int i, j, k;

    for (i = 0; i < dword_7844A8->numObjects; i++) {
        EditorObject *o = &dword_7844A8->objects[i];
        for (j = 0; j < o->numTargets; j++) {
            if (o->target[j].tile == tile) {
                if (j < o->numTargets - 1) {
                    for (k = j; k < o->numTargets - 1; k++)
                        o->target[k] = o->target[k + 1];
                    j--;
                }
                o->numTargets--;
            }
        }
        if (o->numTargets <= 0 && o->kind == 5)
            editorObjectDelete(i);
    }
}

/* takes a tile out of a group of kind 3; all of them if the index is negative */
static void sub_2F8CC0(int i, EditorGroup *group)
{
    int j;

    showHelp(22);
    if (i < 0) {
        group->tiles3.count = 0;
        return;
    }
    group->tiles3.count--;
    for (j = i; j < group->tiles3.count; j++) {
        ItemPos *to, *from;

        group->tiles3.tile[j].tile = group->tiles3.tile[j + 1].tile;
        to = sub_320FA0(group, j);
        from = sub_320FA0(group, j + 1);
        *to = *from;
    }
}

void sub_2F8D50(MapTile *tile)
{
    int i, j;

    for (i = 0; i < dword_7844A8->numGroups; i++) {
        EditorGroup *group = &dword_7844A8->groups[i];

        if (group->kind == 3) {
            for (j = 0; j < group->tiles3.count; j++) {
                if (group->tiles3.tile[j].tile == tile) {
                    sub_2F8CC0(j, group);
                    j--;
                }
            }
        }
    }
}

static __forceinline int tileTouched(MapTile *t, TileShape *s, float x0, float y0, float x1, float y1, float right, float bottom)
{
    int left = x0 > t->x ? (int)(x0 - t->x) : 0;
    int last = right > x1 ? (int)(x1 - t->x) : s->width - 1;
    int top = y0 > t->y ? (int)(y0 - t->y) : 0;
    int low = bottom > y1 ? (int)(y1 - t->y) : s->depth - 1;
    int x, y;

    for (y = top; y <= low; y++)
        for (x = left; x <= last; x++)
            if (s->cells[0][y * s->width + x])
                return 1;
    return 0;
}

/* can the held tiles be put down at the cursor? */
int sub_2F8DE0(void)
{
    float x = (dword_7844A8->heldX - dword_783EE0) * dword_783DD4 + dword_783DD8;
    float y = (dword_7844A8->heldY - dword_783DC4) * dword_783F20 + dword_783CC0;
    MapTile *t;

    for (t = dword_7844A8->held; t; t = t->next) {
        TileShape *s = t->shape[t->rot];
        float tx, ty, tz;
        int level;

        tx = t->x + x;
        if (tx < 0.0f)
            tx -= 1.0f;
        tx = (float)(int)tx;
        ty = t->y + y;
        if (ty < 0.0f)
            ty -= 1.0f;
        ty = (float)(int)ty;
        tz = (float)(int)(dword_7844A8->floor + t->z);
        if (tx < 0.0f || s->width + tx > 40.0f || ty < 0.0f || s->depth + ty > 40.0f)
            return 0;
        for (level = 0; level < s->height; level++) {
            int *cell = s->cells[level];
            int count, cx, cy;

            tz = level + tz;            /* the original adds the level to the sum of those below: right only up to the second */
            if (tz < -2.0f)
                return 0;
            count = s->depth * s->width;
            cx = 0;
            cy = 0;
            while (count--) {
                if (*cell && sub_2F8140(cx + tx, cy + ty, tz)) {
                    dword_7844A8->unk0026C = (int)tz;
                    dword_7844A8->flags2 |= 0x400;
                    return 0;
                }
                cx++;
                if (cx == s->width) {
                    cx = 0;
                    cy++;
                }
                cell++;
            }
        }
    }
    return 1;
}

/* marks the tiles inside the frame that is drawn with the cursor */
void sub_2F9040(void)
{
    float x1 = CURSOR_X;
    float y1 = CURSOR_Y;
    float x0, y0;
    float width;
    MapTile *t;

    if (dword_7844A8->cursorX > x1) {
        x0 = x1;
        x1 = dword_7844A8->cursorX;
    } else {
        x0 = dword_7844A8->cursorX;
    }
    width = x1 - x0;
    if (dword_7844A8->cursorY > y1) {
        y0 = y1;
        y1 = dword_7844A8->cursorY;
    } else {
        y0 = dword_7844A8->cursorY;
    }
    if (width < 0.75f && y1 - y0 < 0.75f)
        return;
    dword_7844A8->numSelected = 0;
    dword_7844A8->flags2 |= 0x20;
    for (t = dword_78400C; t; t = t->next) {
        TileShape *s = t->shape[t->rot];
        int z = (int)t->z;

        t->flags &= ~8;
        if (z <= dword_7844A8->floor && t->shape[t->rot]->height + z - 1 >= dword_7844A8->floor) {
            float right, bottom;
            float size[2];

            if (t->x >= x1 || t->y >= y1 || (size[0] = (float)s->width, size[1] = (float)s->depth, x0 > (right = t->x + size[0]) || y0 > (bottom = t->y + size[1]))) {
                if (t->flags & 0x10) {
                    t->flags &= ~0x10;
                    t->flags |= 2;
                }
            } else if (!(x0 > t->x || right >= x1 || y0 > t->y || bottom >= y1)
                    || tileTouched(t, s, x0, y0, x1, y1, right, bottom)) {
                if (!(t->flags & 0x10))
                    t->flags |= 8;
                if ((t->flags & 2) && (t->flags & 8)) {
                    t->flags &= ~0xA;
                    t->flags |= 0x10;
                }
                if (!(t->flags & 0x10))
                    dword_7844A8->numSelected++;
            }
        }
    }
}

void sub_2F92E0(void)
{
    MapTile *t;

    for (t = dword_78400C; t; t = t->next)
        t->selected = 0;
    dword_7844A8->numSelected = 0;
}

/* an entry of the first list that lies at the tile and has an id, or -1. */
static int sub_2F9320(MapTile *t)
{
    int i;

    for (i = 0; i < dword_7844A8->list[0].total; i++) {
        PlacedEntry *e = &dword_7844A8->list[0].entry[i];
        MapCell a, b;

        entryCells(e, &a, &b);
        if (tileHas(t, a) && tileHas(t, b) && e->id > -1)
            return i;
    }
    return -1;
}

/* takes away what the list has on the edges of a tile */
void sub_2F9440(MapTile *tile, PlacedList *list)
{
    int i;

    for (i = 0; i < list->total; i++) {
        PlacedEntry *e = &list->entry[i];
        MapCell a, b;

        entryCells(e, &a, &b);
        if (tileHas(tile, a) && tileHas(tile, b)) {
            sub_2F7DE0(i, &dword_7844A8->list[0]);
            if (dword_7844A8->selZone == i)
                dword_7844A8->selZone = -1;
            i--;
        }
    }
}

void sub_2F9590(void)
{
    MapTile *t, *next;

    for (t = dword_78400C; t; t = next) {
        next = t->next;
        if (t->selected)
            mapTileDelete(t);
    }
    dword_7844A8->numSelected = 0;
}

/* the tiles of a group of kind 3 begin at 0x24, behind their number */
#define GROUP_TILES3(g) ((GroupTile *)((char *)(g) + 0x24))

/* the targets of objects and of actions move with a tile that is taken up or put down */
static void sub_2F95E0(MapTile *from, MapTile *to)
{
    int i, j;

    for (i = 0; i < dword_7844A8->numObjects; i++) {
        EditorObject *o = &dword_7844A8->objects[i];
        for (j = 0; j < o->numTargets; j++)
            if (o->target[j].tile == from)
                o->target[j].tile = to;
    }
}

static void sub_2F9650(MapTile *from, MapTile *to)
{
    int i, j;
    int numGroups = dword_7844A8->numGroups;

    for (i = 0; i < numGroups; i++) {
        if (dword_7844A8->groups[i].kind == 3) {
            EditorGroup *group = &dword_7844A8->groups[i];
            int count = group->amount;

            for (j = 0; j < count; j++)
                if (GROUP_TILES3(group)[j].tile == from)
                    GROUP_TILES3(group)[j].tile = to;
        }
    }
}

/* adds an entry of one list to the other; -1 if there is no room for its kind */
static int sub_2F7F30(int index, PlacedList *to, PlacedList *from)
{
    int count, max;

    switch (from->entry[index].kind) {
    case 0:
        count = to->count[0];
        max = 40;
        break;
    case 1:
        count = to->count[1];
        max = 30;
        break;
    case 2:
        count = to->count[2];
        max = 100;
        break;
    default:
        return -1;
    }
    if (count >= max)
        return -1;
    placedSet(&to->entry[to->total], from->entry[index]);
    switch (from->entry[index].kind) {
    case 0:
        to->count[0]++;
        count = to->total;
        to->total++;
        return count;
    case 1:
        to->count[1]++;
        count = to->total;
        to->total++;
        return count;
    case 2:
        to->count[2]++;
        count = to->total;
        to->total++;
        return count;
    }
    return -1;
}

/* an entry goes from one list to the other */
static __inline int entryMove(int index, PlacedList *to, PlacedList *from)
{
    int n = sub_2F7F30(index, to, from);

    if (n > -1)
        sub_2F7DE0(index, from);
    return n;
}

/* entries that lie between two held tiles, or inside one, go to the second list; copied entries lose their id */
static void sub_2F96B0(int move)
{
    int i, n;
    MapTile *t;

    for (i = 0; i < dword_7844A8->list[0].total; i++) {
        short x = dword_7844A8->list[0].entry[i].x, y = dword_7844A8->list[0].entry[i].y;
        int hits = 0;

        for (t = dword_7844A8->held; t && hits < 2; t = t->next) {
            MapCell a, b;

            setCell(&a, x, y, dword_7844A8->list[0].entry[i].z);
            if (dword_7844A8->list[0].entry[i].unk06 & 1)
                setCell(&b, x + 1, y, dword_7844A8->list[0].entry[i].z);
            else
                setCell(&b, x, y + 1, dword_7844A8->list[0].entry[i].z);
            if (tileHas(t, a) && tileHas(t, b)) {
                hits++;
                if (x > t->x && x < t->shape[t->rot]->width + t->x && y > t->y && y < t->shape[t->rot]->depth + t->y)
                    hits++;
            }
        }
        if (hits >= 2) {
            if (move) {
                n = entryMove(i, &dword_7844A8->list[1], &dword_7844A8->list[0]);
                i--;
            } else {
                n = sub_2F7F30(i, &dword_7844A8->list[1], &dword_7844A8->list[0]);
                dword_7844A8->list[1].entry[n].id = -1;
            }
            if (n > -1) {
                dword_7844A8->list[1].entry[n].x -= (int)dword_7844A8->held->x;
                dword_7844A8->list[1].entry[n].y -= (int)dword_7844A8->held->y;
                dword_7844A8->list[1].entry[n].z -= dword_7844A8->floor;
            }
        }
    }
}

/* the cell of the map under the cursor */

/* takes up the tile under the cursor, and all selected ones if it is selected: moved or copied */
void sub_2F9920(int move)
{
    MapTile *tile = mapTileAt(CURSOR_X, CURSOR_Y, (float)dword_7844A8->floor);

    if (!tile)
        return;
    if (dword_7844A8->soundOn) {
        SoundRequest sound;
        sub_45390(&sound);
        sound.id = 5496;
        sub_45820(&sound);
    }
    dword_7844A8->list[1].count[0] = 0;
    dword_7844A8->list[1].count[1] = 0;
    dword_7844A8->list[1].count[2] = 0;
    dword_7844A8->list[1].total = 0;
    if (dword_7844A8->held)
        mapTileListDelete(dword_7844A8->held);
    dword_7844A8->held = 0;
    if (!(tile->flags & 2)) {
        dword_7844A8->held = mapTileAlloc();
        if (dword_7844A8->held) {
            *dword_7844A8->held = *tile;
            dword_7844A8->held->next = 0;
            sub_2F96B0(move);
            dword_7844A8->held->x = (float)(int)(tile->x - CURSOR_X);
            dword_7844A8->held->y = (float)(int)(tile->y - CURSOR_Y);
            dword_7844A8->held->z = tile->z - dword_7844A8->floor;
            dword_7844A8->held->selected = 0;
            if (move) {
                dword_7844A8->held->items = tile->items;
                tile->items = 0;
                sub_2F95E0(tile, dword_7844A8->held);
                sub_2F9650(tile, dword_7844A8->held);
                mapTileDelete(tile);
            } else {
                dword_7844A8->held->items = 0;
                sub_308120(tile, dword_7844A8->held);
            }
        }
    } else {
        MapTile *t, *copy, *next;
        float x, y;

        for (t = dword_78400C; t; t = t->next)
            if (t->flags & 2)
                break;
        if (!t)
            return;
        dword_7844A8->held = copy = mapTileAlloc();
        *dword_7844A8->held = *t;
        dword_7844A8->held->next = 0;
        if (move) {
            sub_2F95E0(t, dword_7844A8->held);
            sub_2F9650(t, dword_7844A8->held);
            t->items = 0;
        } else {
            dword_7844A8->held->items = 0;
            sub_308120(t, dword_7844A8->held);
        }
        do {
            for (t = t->next; t; t = t->next)
                if (t->flags & 2)
                    break;
            if (!t) {
                next = 0;
            } else {
                next = mapTileAlloc();
                if (next) {
                    *next = *t;
                    if (move) {
                        t->items = 0;
                        sub_2F95E0(t, next);
                        sub_2F9650(t, next);
                    } else {
                        next->items = 0;
                        sub_308120(t, next);
                    }
                }
            }
            copy->next = next;
            copy->flags &= ~2;
            copy = next;
        } while (t);
        sub_2F96B0(move);
        x = CURSOR_X;
        y = CURSOR_Y;
        for (t = dword_7844A8->held; t; t = t->next) {
            t->x -= x;
            t->y -= y;
            t->z -= dword_7844A8->floor;
        }
        if (move) {
            PlacedList *list = &dword_7844A8->list[0];
            for (t = dword_78400C; t; t = next) {
                next = t->next;
                if (t->flags & 2)
                    sub_2F9440(t, list);
            }
            sub_2F9590();
        }
    }
}

/* the entries that were taken up are put down */
static void sub_2F9DE0(int x, int y, int z)
{
    int i;

    for (i = 0; i < dword_7844A8->list[1].total; i++) {
        int n = sub_2F7F30(i, &dword_7844A8->list[0], &dword_7844A8->list[1]);
        if (n > -1) {
            dword_7844A8->list[0].entry[n].x += x;
            dword_7844A8->list[0].entry[n].y += y;
            dword_7844A8->list[0].entry[n].z += z;
        }
    }
    dword_7844A8->list[1].count[0] = 0;
    dword_7844A8->list[1].count[1] = 0;
    dword_7844A8->list[1].count[2] = 0;
    dword_7844A8->list[1].total = 0;
}

static __inline int fits(int size)
{
    return size + (*(int *)g_mapData ? sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->size : 0) < 32736;
}

/* the n-th item that is allowed */
static __inline int itemAllowed(int n)
{
    int count = 0;
    int i;

    for (i = 1; i < 70; i++) {
        int item = dword_4FC888[i];

        if (sub_1CD9D0(item))
            count++;
        if (count == n)
            return item;
    }
    return i;
}

/* the weapons and characters that a new map offers */
void sub_2F9E90(void)
{
    int i;

    for (i = 0; i < 50; i++)
        dword_7844A8->unk02FA0[i] = WEAPON_SETS[2].slot[i % WEAPON_SETS[2].count].weapon;
    for (i = 0; i < 6; i++)
        dword_52D3F8.item[i] = itemAllowed(i + 1);
    dword_52D3F8.count = 6;
    dword_7844A8->weapons = WEAPON_SETS[dword_784024];
    dword_7844A8->characters = unk_518BF8[dword_784028 + 12];
}

/* moves the view back when its middle has left the map */
void sub_2F9F70(void)
{
    float x = dword_783DE0 * 0.5f + dword_783DD8;
    float y = dword_783DDC * 0.5f + dword_783CC0;

    if (x < 0.0f)
        sub_309160(0.0f - x, 0.0f);
    else if (x > 40.0f)
        sub_309160(40.0f - x, 0.0f);
    if (y < 0.0f)
        sub_309160(0.0f, 0.0f - y);
    else if (y > 40.0f)
        sub_309160(0.0f, 40.0f - y);
}

void sub_2FB0B0(void)
{
    dword_7844A8->flags2 &= ~0x80;
    sub_2FAFA0();
}

void sub_2FB0D0(int back)
{
    dword_7844A8->flags2 |= 0x80;
    sub_30CD40(1, 2);
    sub_32F420();
    if (dword_7844A8->state == -1)
        debugNull();
    sub_335840(4);
    sub_32F680();
    if (dword_7844A8->state != -1) {
        if ((dword_7844A8->state == 2 || dword_7844A8->state == 5) && !back) {
            sub_79B70(dword_7842A8, off_52EA38);
        } else if (dword_7844A8->state == 8) {
            dword_7844A8->flags2 &= ~0x80;
            if (back) {
                sub_3260A0();
                sub_322300(0);
            } else {
                sub_79B70(dword_7842A8, off_52EA58);
            }
            dword_7844A8->screen = 1;
        } else {
            sub_79B70(dword_7842A8, off_52EA48);
        }
        dword_7844A8->state = -1;
    }
}

/* opens a screen beside the map; the view moves so that the selected place stays in sight */
void sub_2FB230(MenuDef *def)
{
    EditorScreen *screen = &dword_52CD78[dword_7844A8->screen];
    float width, x, y;

    if (screen->enter)
        screen->enter();
    dword_7844A8->flags2 |= 0x4000000;
    sub_30CD40(1, 2);
    sub_32F420();
    if (dword_7844A8->state == -1)
        debugNull();
    sub_335840(4);
    sub_32F680();
    width = F32(sub_79860(dword_7842A8, def, -1), 0x50) + 100.0f;
    width *= 0.5f;
    x = dword_7BA038 * width + dword_7BA180;
    y = dword_7BA188 * 45.0f + dword_7BA184;
    viewStore();
    sub_2F7AF0(dword_7844A8->x + 0.5f, dword_7844A8->y + 0.5f, dword_7844A8->floor, x, y);
}

/* is the selected place a target of the group? Takes it out when remove is set */
static int sub_2FBA30(EditorGroup *group, int remove)
{
    int i;

    for (i = 0; i < group->tiles3.count; i++) {
        ItemPos *pos = sub_320FA0(group, i);
        MapTile *t = group->tiles3.tile[i].tile;

        if (dword_7844A8->selTile == t && dword_7844A8->selPos.x == pos->x && dword_7844A8->selPos.y == pos->y && dword_7844A8->selPos.z == pos->z) {
            if (remove)
                sub_2F8CC0(i, group);
            return 1;
        }
    }
    return 0;
}

void sub_2FBD60(void)
{
    dword_7844A8->cursorX = CURSOR_X;
    dword_7844A8->cursorY = CURSOR_Y;
}

/* can the place under the cursor be chosen in this state? */
int sub_2FBE70(void)
{
    ItemPos pos;

    switch (dword_7844A8->state) {
    case 0:
        if (dword_7844A8->selTile && dword_7844A8->newItem.type > -1)
            return 1;
        break;
    case 2:
        if (dword_7844A8->selItem)
            return 1;
        break;
    case 7:
        sub_331AB0(&pos);
        if (sub_2FB9D0(pos)) {
            EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];

            return !sub_2FBA30(group, 0);
        }
        break;
    }
    return 0;
}

static __inline int entryFind(int id)
{
    int i;

    for (i = 0; i < dword_7844A8->list[0].total; i++)
        if (dword_7844A8->list[0].entry[i].id == id)
            return i;
    return -1;
}

/* is there anything in the tile that groups can refer to? */
static int sub_2FE730(MapTile *t)
{
    MapItem *item;
    int result = 0;

    for (item = t->items; item; item = item->next)
        if (item->variant >= 0)
            break;
    if (item || sub_2F9320(t) != -1 || sub_3226C0(t))
        result = 1;
    return result;
}

/* turns an entry with its tile by 90 degrees */
static void sub_2FE9A0(PlacedEntry *e, int dir, TileShape *s, int offset)
{
    short *px = &e->x, *py = &e->y;
    short x = *px;
    short y = *py;

    switch (dir) {
    case -1:
        *px = y;
        *py = s->width - x + offset;
        if (e->unk06 < 11 && !(e->unk06 & 1))
            (*py)--;
        break;
    case 1:
        *px = s->depth - y + offset;
        *py = x;
        if (e->unk06 < 11 && (e->unk06 & 1))
            (*px)--;
        break;
    }
}

void sub_2FFA50(int id)
{
    showHelp(0);
    sub_2F8040(entryFind(id));
    sub_73C80();
}

/* turns the entries that are held */
static void sub_2FFAC0(int dir, TileShape *s)
{
    int i;

    for (i = 0; i < dword_7844A8->list[1].total; i++) {
        PlacedEntry *e = &dword_7844A8->list[1].entry[i];

        switch (e->unk06) {
        case 11:
            e->unk06 = dir == 1 ? 12 : 14;
            break;
        case 12:
            e->unk06 = dir == 1 ? 13 : 11;
            break;
        case 13:
            e->unk06 = dir == 1 ? 14 : 12;
            break;
        case 14:
            e->unk06 = dir == 1 ? 11 : 13;
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            e->unk06 += dir;
            if (e->unk06 > 4)
                e->unk06 = 1;
            if (e->unk06 < 1)
                e->unk06 = 4;
            break;
        case 7:
        case 8:
        case 9:
        case 10:
            e->unk06 += dir;
            if (e->unk06 > 10)
                e->unk06 = 7;
            if (e->unk06 < 7)
                e->unk06 = 10;
            break;
        default:
            e->unk06 = 0;
            break;
        }
        if (e->unk06 >= 11 && e->unk06 <= 14)
            sub_2FE9A0(e, dir, s, -1);
        else
            sub_2FE9A0(e, dir, s, 0);
    }
}

/* turns the places inside a tile that groups refer to */
static void sub_2FFC40(MapTile *tile, int dir)
{
    int i, j;
    int numGroups = dword_7844A8->numGroups;

    for (i = 0; i < numGroups; i++) {
        EditorGroup *group = &dword_7844A8->groups[i];

        if (group->kind == 3) {
            int count = group->amount;

            for (j = 0; j < count; j++) {
                if (group->tiles3.tile[j].tile == tile) {
                    ItemPos *pos = sub_320FA0(group, j);

                    placeTurn(&pos->x, &pos->y, tile->shape[tile->rot], dir);
                }
            }
        }
    }
}

/* asks before something is deleted that others refer to; the text depends on what will be done */
static void sub_2FFD50(int objective, MenuCallback ok, MenuCallback cancel)
{
    char *text;

    if (!ok)
        return;
    if (ok == (MenuCallback)sub_2FB6B0 || ok == (MenuCallback)sub_2FB6D0 || ok == (MenuCallback)sub_2FB700) {
        if (objective >= 0)
            text = sub_3D7B0(2956);
        else
            text = sub_3D7B0(2957);
    } else if (ok == (MenuCallback)sub_2FB580) {
        sub_30CD40(1, 0);
        text = sub_3D7B0(2958);
    } else {
        if (objective >= 0)
            text = sub_3D7B0(2953);
        else
            text = sub_3D7B0(2954);
    }
    if (dword_7844A8->soundOn)
        playSound(5493);
    sub_7A080(dword_7842A8, text, ok, cancel);
}

/* asks what to do with tiles that lie below the floor and hold up others */
static void sub_2FFF70(void)
{
    MapTile *list = dword_7844A8->held, *t = dword_7844A8->held;
    int joined = 0, count = 0, found = 0;

    for (; list; list = list->next)
        if (sub_3162B0(list))
            joined++;
    if (!joined)
        return;
    for (; t; t = t->next) {
        MapTile *above = sub_3163D0(t, 5);

        if (above && dword_7844A8->floor > above->z && sub_316200(t, -1)) {
            count++;
            t->flags |= 2;
            found = 1;
        }
    }
    if (found) {
        void *callbacks[3];
        char *choices[3];

        callbacks[0] = sub_2FFEE0;
        callbacks[1] = sub_2FB910;
        callbacks[2] = sub_2FB580;
        choices[0] = sub_3D7B0(2961);
        choices[1] = sub_3D7B0(2962);
        choices[2] = sub_3D7B0(6158);
        sub_30CD40(1, 0);
        sub_79E40(dword_7842A8, sub_3D7B0(count > 1 ? 2960 : 2959), choices, (int *)callbacks, 2, 3);
    }
}

/* the buttons for the light of tiles */
static void sub_3000A0(int take)
{
    MapTile *t;
    int buttons;

    if (take) {
        if (dword_7844A8->flags2 & 0x100000) {
            dword_7844A8->selTile = mapTileAt(CURSOR_X, CURSOR_Y, (float)dword_7844A8->floor);
            if (dword_7844A8->selTile) {
                if (sub_31A130(dword_7844A8->selTile, -1, &dword_783A60, tileLightDiffers))
                    helpOnce(8);
                sub_2F79E0(5498);
                if (!(dword_7844A8->selTile->flags & 2)) {
                    sub_2FEBB0(dword_7844A8->selTile, dword_783A60);
                } else {
                    for (t = dword_78400C; t; t = t->next)
                        if (t->flags & 2)
                            sub_2FEBB0(t, dword_783A60);
                    sub_2F92E0();
                }
                dword_7844A8->flags2 &= ~0x100000;
            }
        } else {
            dword_7844A8->selTile = mapTileAt(CURSOR_X, CURSOR_Y, (float)dword_7844A8->floor);
            if (dword_7844A8->selTile) {
                sub_2FB020();
                sub_73C80();
            } else {
                sub_2FB020();
                sub_73C80();
            }
        }
    } else if (FOCUSED()->buttons & 0x80) {
        if (dword_7844A8->flags2 & 0x100000) {
            sub_2F79E0(5495);
            tileLightInit(&dword_783A60, 1);
            dword_7844A8->flags2 &= ~0x100000;
        } else if (dword_7844A8->selTile) {
            if (sub_31A1B0(dword_7844A8->selTile))
                helpOnce(9);
            if (!(dword_7844A8->selTile->flags & 2)) {
                tileLightInit(&dword_7844A8->selTile->light, 1);
            } else {
                for (t = dword_78400C; t; t = t->next)
                    if (t->flags & 2)
                        tileLightInit(&t->light, 1);
            }
        }
    }
    if ((FOCUSED()->buttons & 0x40) && dword_7844A8->selTile) {
        dword_783A60 = dword_7844A8->selTile->light;
        dword_7844A8->flags2 |= 0x100000;
        sub_73C80();
    }
    if ((FOCUSED()->buttons & 0x20) && dword_7844A8->selTile) {
        tileLightClone(&dword_7844A8->selTile->light);
        sub_2FB230(off_52E010);
    }
    buttons = padGetButtons(0);
    if ((buttons & 0xC) && dword_7844A8->selTile
            && (dword_7844A8->selTile->light.unk04 == 3 || dword_7844A8->selTile->light.unk04 == 2)) {
        if (buttons & 4)
            lightFadeSelected(1);
        else if (buttons & 8)
            lightFadeSelected(0);
    }
}

/* tells that the map is full, with the sound; 0x2FB750 is the same for any menu, but here the original reads the menu behind the text */
static __inline void showNoRoom(void)
{
    sub_7A270(dword_7842A8, sub_3D7B0(2486), 0);
    if (dword_7844A8->soundOn)
        playSound(5493);
}

/* puts an item into a tile; 0 if there are too many of its kind or no room in the map file.
   All ways meet at one test of the item (as in the original: the 0 of both refusals is made at one place, 0x303770) */
MapItem *sub_303460(MapTile *tile, ItemPos pos, MapItem *item, MenuCallback ok)
{
    int counts[37];
    int before = -1;
    ItemPos at;
    MapItem *old, *added;
    MapTile *t;
    int i;

    at.x = pos.x;
    at.y = pos.y;
    at.z = pos.z;
    old = mapItemFind(dword_778D34->tile, at, -1);
    if (old)
        before = old->type;
    memset(counts, 0, sizeof(counts));
    for (t = dword_78400C; t; t = t->next)
        sub_308420(t->items, counts);
    counts[word_524F58[item->type].category]++;
    if (before != -1)
        counts[word_524F58[before].category]--;
    for (i = 0; i < 37; i++) {
        if (!groupAllowed(item, i) || counts[i] > dword_524BE0[i].max) {
            sub_3D7F0(dword_7844A8->text, sub_3D7B0(2488), "ds", dword_524BE0[i].max, sub_308460(i));
            sub_7A270(dword_7842A8, dword_7844A8->text, ok);
            if (dword_7844A8->soundOn)
                playSound(5493);
            added = 0;
            goto done;
        }
    }
    helpOnce(2);
    if ((dword_7844A8->flags2 & 0x410000) || !fits(28)) {
        showNoRoom();
        added = 0;
    } else {
        old = mapItemFind(tile, at, -1);
        if (old)
            mapItemFree(tile, old);
        added = mapItemAdd(tile, at, item);
        if (!added)
            showNoRoom();
    }
done:
    if (added && (added->type == 54 || added->type == 55))
        sub_2FB930(5);
    return added;
}

/* puts down the tiles that are held; 0 if they do not fit */
int sub_3037A0(void)
{
    int size = mapCountTiles() < 1 ? 8 : 0;
    int floor = dword_7844A8->floor;
    float x = ((F32(dword_7844A8, 0x2F84) - dword_783EE0) * dword_783DD4) + dword_783DD8;
    float y = (F32(dword_7844A8, 0x2F88) - dword_783DC4) * dword_783F20 + dword_783CC0;
    Vec3 at;
    MapTile *t;

    at.y = (float)(int)(dword_7844A8->held->y + y);
    at.x = (float)(int)(x + dword_7844A8->held->x);
    sub_2F9DE0((int)at.x, (int)at.y, floor);
    for (t = dword_7844A8->held; t; t = t->next) {
        MapTile *tile = mapTileAlloc();
        float v;

        if (!tile)
            break;
        *tile = *t;
        sub_2F95E0(t, tile);
        sub_2F9650(t, tile);
        t->items = 0;
        v = t->x + x;
        if (v < 0.0f)
            v -= 1.0f;
        tile->x = (float)(int)v;
        v = t->y + y;
        if (v < 0.0f)
            v -= 1.0f;
        tile->y = (float)(int)v;
        tile->z = dword_7844A8->floor + t->z;
        tile->next = 0;
        if (!mapAddTiles(tile, &size) || !fits(size)) {
            mapTileListDelete(tile);
            mapTileListDelete(dword_7844A8->held);
            dword_7844A8->held = 0;
            return 0;
        }
    }
    showHelp(7);
    mapTileListDelete(dword_7844A8->held);
    dword_7844A8->held = 0;
    sub_2FB930(5);
    if (dword_7844A8->soundOn) {
        SoundRequest sound;
        sub_45390(&sound);
        sound.id = 5499;
        sub_45820(&sound);
    }
    dword_7844A8->flags |= 0x4000;
    return 1;
}

int sub_2FA030(MapTile *t)
{
    int total = 0;

    for (; t; t = t->next)
        total += dword_529510[t->shape[0]->type - 1].cost[0];
    return total;
}

/* ---- how full the map is ---- */

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MAX_COST0 2400                      /* limits of the three costs of a tile shape */
#define MAX_COST1 1024
#define MAX_COST2 4400
#define MAX_TILES 200
#define MAX_AREAS 300
#define MAX_ITEMS 50
#define MAX_MEMORY (2000 * 1024)

extern int dword_762CB8;                    /* areas of all tiles, sub_3006C0 */
extern int unk_762A28[45];

static __inline int costOf(MapTile *list, int which)
{
    MapTile *t;
    int total = 0;

    if (list) {
        for (t = list; t; t = t->next)
            total += dword_529510[t->shape[0]->type - 1].cost[which];
    }
    return total;
}

static __inline int countTiles(MapTile *list)
{
    MapTile *t;
    int n = 0;

    if (list) {
        for (t = list; t; t = t->next)
            n++;
    }
    return n;
}

/* memory needed for a list of tiles and the items on them */
static int sub_2FA060(MapTile *list)
{
    MapTile *t;
    int size = 0;
    MapItem *item;

    if (list) for (t = list; t; t = t->next) {
        size += dword_529510[t->shape[0]->type - 1].cost[4];
        if (t->items) for (item = t->items; item; item = item->next) {
            if (dword_762AE0[item->type] == 1 && item->type != 69) {
                size += 1024;
            } else {
                dword_762AE0[item->type] = 1;
                if (item->type != 69 && item->type > 9)
                    size += 40960;
            }
        }
    }
    return size;
}

/* memory needed for the item to be placed */
int sub_2FA0D0(void)
{
    if (dword_7844A8->newItem.type < 0)
        return 0;
    if (dword_762AE0[dword_7844A8->newItem.type] == 1 && dword_7844A8->newItem.type != 69)
        return 1024;
    dword_762AE0[dword_7844A8->newItem.type] = 1;
    if (dword_7844A8->newItem.type == 53 || dword_7844A8->newItem.type == 54)
        return 300;
    if (dword_7844A8->newItem.type == 50 || dword_7844A8->newItem.type == 51 || dword_7844A8->newItem.type == 52)
        return 250;
    return dword_7844A8->newItem.type == 69 ? 0 : 40960;
}

/* items of a list of tiles, without the kinds up to 9 */
static int sub_2FA6F0(MapTile *list)
{
    MapTile *t;
    int n = 0;
    MapItem *item;

    if (list) {
        for (t = list; t; t = t->next)
            for (item = t->items; item; item = item->next)
                if (item->type > 9)
                    n++;
    }
    return n;
}

/* works out how much of each limit the map uses, and the tiles that are being placed; sets flag 0x400000 if both together are too much */
void sub_2FA720(void)
{
    float cost0, cost1, cost2, tiles, areas, items, memory;
    int size, heldSize;

    cost0 = costOf(dword_78400C, 0) / (float)MAX_COST0;
    cost1 = costOf(dword_78400C, 1) / (float)MAX_COST1;
    cost2 = costOf(dword_78400C, 2) / (float)MAX_COST2;
    tiles = countTiles(dword_78400C) / (float)MAX_TILES;
    areas = dword_762CB8 / (float)MAX_AREAS;
    items = (sub_2FA6F0(dword_78400C) + dword_7844A8->list[0].total) / (float)MAX_ITEMS;
    memset(unk_762A28, 0, sizeof(unk_762A28));
    memset(dword_762AE0, 0, sizeof(dword_762AE0));
    size = sub_2FA060(dword_78400C);
    memory = size / (float)MAX_MEMORY;
    F32(dword_7844A8, 0x270) = MAX(MAX(MAX(MAX(MAX(MAX(cost0, cost1), cost2), memory), tiles), areas), items);

    cost0 = costOf(dword_7844A8->held, 0) / (float)MAX_COST0;
    cost1 = costOf(dword_7844A8->held, 1) / (float)MAX_COST1;
    cost2 = costOf(dword_7844A8->held, 2) / (float)MAX_COST2;
    tiles = countTiles(dword_7844A8->held) / (float)MAX_TILES;
    items = (sub_2FA6F0(dword_7844A8->held) + (dword_7844A8->newItem.type >= 0)) / (float)MAX_ITEMS;
    heldSize = sub_2FA060(dword_7844A8->held);
    heldSize += sub_2FA0D0();
    memory = heldSize / (float)MAX_MEMORY;
    F32(dword_7844A8, 0x274) = MAX(MAX(MAX(MAX(MAX(cost0, cost1), cost2), memory), tiles), items);

    if (costOf(dword_78400C, 0) + costOf(dword_7844A8->held, 0) > MAX_COST0 || costOf(dword_78400C, 1) + costOf(dword_7844A8->held, 1) > MAX_COST1
            || costOf(dword_78400C, 2) + costOf(dword_7844A8->held, 2) > MAX_COST2 || countTiles(dword_78400C) + countTiles(dword_7844A8->held) > MAX_TILES
            || heldSize + size > MAX_MEMORY || dword_762CB8 > MAX_AREAS
            || sub_2FA6F0(dword_7844A8->held) + sub_2FA6F0(dword_78400C) + (dword_7844A8->newItem.type > 9) + dword_7844A8->list[0].total > MAX_ITEMS)
        dword_7844A8->flags2 |= 0x400000;
    else
        dword_7844A8->flags2 &= ~0x400000;
    S32(dword_7844A8, 0x278) = heldSize + size;
}

/* restore the view that was saved when a screen was opened */

void sub_2FAF70(void)
{
    mapTileListDelete(dword_7844A8->held);
    dword_7844A8->held = 0;
}

void sub_2FAFA0(void)
{
    sub_335840(5);
    if (dword_7844A8->gameMode == 0)
        sub_3356F0(4);
    sub_3356F0(2);
    sub_3356F0(3);
    sub_30CD40(2, -1);
    sub_30CD40(-1, 1);
    sub_32F680();
    sub_79860(dword_7842A8, 0, -1);
    if (dword_7844A8->state == -1)
        sub_70C30(unk_7842C0, 0);
    sub_73C80();
}

void sub_2FB020(void)
{
    dword_7844A8->flags2 |= 0x2080;
    sub_30CD40(1, 2);
    sub_32F420();
    if (dword_7844A8->state == -1)
        debugNull();
    sub_335840(4);
    sub_32F680();
    sub_79860(dword_7842A8, off_52CD50[dword_7844A8->screen], -1);
}

void sub_2FB090(Menu *menu)
{
    dword_7844A8->flags2 &= ~0x60000080;
    sub_2FAFA0();
}

void sub_2FB1F0(ItemPos *pos)
{
    dword_7844A8->x = pos->x;
    dword_7844A8->y = pos->y;
    dword_7844A8->floor = pos->z;
}

void sub_2FB3C0(Menu *menu)
{
    int screen = dword_7844A8->screen;
    int hasHelp = dword_52CD78[screen].help != -1;
    int changed = dword_52CD78[screen].changed && dword_52CD78[screen].changed();

    dword_7844A8->flags2 &= ~0x4000000;
    if (hasHelp && (sub_71880(menu, 1) || changed))
        showHelp(dword_52CD78[dword_7844A8->screen].help);
    if (dword_52CD78[screen].leave)
        dword_52CD78[screen].leave();
    sub_2FAFA0();
    unk_784080 = dword_7840A0;
    dword_7844A8->flags2 |= 0x8000000;
    dword_762CB0 = 0;
}

/* fade towards the open window */
void sub_2FB4C0(void)
{
    float dt;

    dword_778D34->on = 0;
    sub_7A7B0(dword_7842A8);
    sub_3356A0();
    if (sub_774B0() && !(((int *)sub_774B0())[134] & 1) && sub_774B0() != dword_7842A8 && !(dword_7844A8->flags & 0x8000)) {
        dt = 1.0f / dword_4E8CEC;
        dword_7844AC += dt * 2.0f;
        if (dword_7844AC > 1.0f)
            dword_7844AC = 1.0f;
    } else {
        dt = 1.0f / dword_4E8CEC;
        dword_7844AC -= dt * 2.0f;
        if (dword_7844AC < 0.0f)
            dword_7844AC = 0.0f;
    }
}

void sub_2FB580(void)
{
    sub_30CD40(-1, 1);
    if (dword_7844A8->selTile) {
        sub_2F9920(1);
        if (dword_7844A8->held)
            dword_7844A8->flags2 |= 4;
    }
}

void sub_2FB5C0(void)
{
    dword_7844A8->newItem.type = -1;
    sub_73C80();
}

void sub_2FB5E0(Menu *menu)
{
    if (dword_7844A8->soundOn)
        playSound(5495);
    showHelp(0);
    mapItemFree(dword_7844A8->selTile, dword_7844A8->selItem);
    dword_7844A8->selItem = 0;
    sub_73C80();
}

void sub_2FB670(void)
{
    int zone = dword_7844A8->selZone;

    sub_2F7DE0(zone, dword_7844A8->list);
    if (dword_7844A8->selZone == zone)
        dword_7844A8->selZone = -1;
    sub_73C80();
}

void sub_2FB6B0(Menu *menu)
{
    menu->item = 1;
    sub_326280(menu);
    sub_2FB5E0(menu);
}

void sub_2FB6D0(Menu *menu)
{
    menu->item = 1;
    sub_326280(menu);
    sub_2FB5C0();
}

void sub_2FB700(Menu *menu)
{
    menu->item = 1;
    sub_326280(menu);
    sub_2F7EF0(dword_7844A8->selZone);
    sub_73C80();
}

void sub_2FB750(Menu *menu)
{
    sub_7A270(menu, sub_3D7B0(2486), 0);
    if (dword_7844A8->soundOn)
        playSound(5493);
}

void sub_2FB7B0(Menu *menu)
{
    PlacedList *list;

    if (dword_7844A8->soundOn)
        playSound(5495);
    mapTileListDelete(dword_7844A8->held);
    list = &dword_7844A8->list[1];
    while (list->total > 0)
        sub_2F7DE0(0, list);
    sub_325E80();
}

void sub_2FB830(Menu *menu)
{
    showHelp(4);
    if (dword_7844A8->soundOn)
        playSound(5495);
    if (dword_7844A8->selTile->selected)
        sub_2F9590();
    else
        mapTileDelete(dword_7844A8->selTile);
    sub_325E80();
}

void sub_2FB8D0(void)
{
    MapTile *t;

    for (t = dword_78400C; t; t = t->next) {
        if (t->selected)
            t->selected = 0;
        if (t->marked)
            t->marked = 0;
    }
}

void sub_2FB910(void)
{
    sub_30CD40(-1, 1);
    sub_2FB8D0();
}

void sub_2FB930(int a)
{
    MapTile *t;
    MapItem *item;

    for (t = dword_78400C; t; t = t->next) {
        MapTile *h = sub_3162E0(t, a);
        int y = (int)(h ? h->z : t->z);

        for (item = t->items; item; item = item->next) {
            if (item->type == 54 || item->type == 55) {
                if (t->z == y)
                    item->drop = 0;
                else
                    item->drop = abs((int)(t->z - y));
            }
        }
    }
}

void sub_2FB9C0(Menu *menu)
{
    sub_2FB0D0(0);
}

/* is the cell of the selected tile empty? */
int sub_2FB9D0(ItemPos pos)
{
    MapTile *t = dword_7844A8->selTile;
    int result = 0;

    if (t && dword_7844A8->hoverTile) {
        TileShape *m = t->shape[t->rot];
        if (pos.z < m->height && pos.z >= 0 && !(m->cells[pos.z][pos.y * m->width + pos.x] & 0x1FC0))
            result = 1;
    }
    return result;
}

int sub_2FBB10(void)
{
    MapTile *t;
    int count = 0;

    for (t = dword_78400C; t; t = t->next)
        count += t->selected;
    return count;
}

#define HINT(button, text) sub_74A30(button, sub_3D7B0(text), 0, 0)

/* the hints for the buttons of the map maker, and the shape of the cursor in dword_784010 */
void sub_2FEE60(void)
{
    int mode = 16;
    float x = CURSOR_X;
    float y = CURSOR_Y;
    MapTile *tile = mapTileAt(CURSOR_X, CURSOR_Y, dword_7844A8->floor);

    if ((dword_7844A8->flags2 & 0x20) && (x != dword_7844A8->cursorX || y != dword_7844A8->cursorY)) {
        mode = 8;
    } else if (dword_7844A8->flags2 & 2) {
        switch ((unsigned char)byte_783CC8) {
        case 1:
            mode = 3;
            break;
        case 2:
            mode = 4;
            break;
        case 3:
            mode = 6;
            break;
        case 4:
            mode = 5;
            break;
        }
    } else if (dword_7844A8->flags2 & 1) {
        mode = 7;
    } else if (!tile && dword_7844A8->numSelected && !(dword_7844A8->flags2 & 0x20) && dword_7844A8->state == -1
            && (dword_7844A8->screen == 0 || dword_7844A8->screen == 2)) {
        HINT(3, 6697);
    } else if (dword_7844A8->screen != 1 && dword_7844A8->screen != 4) {
        if (dword_7844A8->screen == 2) {
            if (!(dword_7844A8->flags2 & 0x1100000)) {
                HINT(0, 2718);
                if (tile) {
                    HINT(3, 2713);
                    HINT(2, 2716);
                    if (dword_7844A8->selTile)
                        HINT(1, 2496);
                }
            } else {
                mode = 15;
                if (tile)
                    HINT(0, 2717);
                HINT(3, 2714);
            }
        } else if (dword_7844A8->screen == 3) {
            if (dword_7844A8->curObject >= 0) {
                EditorObject *obj = &dword_7844A8->objects[dword_7844A8->curObject];

                HINT(3, 2719);
                HINT(0, 2721);
                if ((obj->kind == 0 || obj->kind == 2 || obj->kind == 4) && (dword_7844A8->flags2 & 4)) {
                    HINT(2, 2720);
                    HINT(1, 2720);
                }
                mode = 0;
            }
            if (!(dword_7844A8->flags2 & 4)) {
                mode = 1;
                sub_748B0(0);
            }
            if (dword_7844A8->curObject < 0) {
                if (dword_7844A8->selObject >= 0) {
                    EditorObject *obj = &dword_7844A8->objects[dword_7844A8->selObject >> 16];

                    HINT(3, 2719);
                    HINT(0, 2733);
                    if (sub_31D2D0(obj)) {
                        if (!sub_31D2C0(obj))
                            HINT(1, 3099);
                        if (obj->numTargets < 8)
                            HINT(2, 3100);
                    } else {
                        HINT(1, 2496);
                    }
                    mode = 2;
                } else if (dword_7844A8->newItem.type >= 0) {
                    HINT(3, 2719);
                    HINT(0, 2721);
                    mode = 0;
                } else {
                    HINT(0, 2925);
                }
            }
        } else if (dword_7844A8->held) {
            HINT(3, 2719);
            HINT(2, 2732);
            HINT(1, 2720);
            if ((dword_7844A8->flags2 & 4) && !(dword_7844A8->flags2 & 0x410000)) {
                HINT(0, 2721);
                mode = 0;
            } else {
                mode = 1;
            }
        } else if (dword_7844A8->numSelected && !(dword_7844A8->flags2 & 0x20) && tile && (tile->flags & 2)) {
            HINT(3, 2722);
            HINT(1, 2724);
            HINT(0, 2725);
            HINT(2, 2726);
            mode = 2;
        } else if (tile) {
            HINT(3, 2723);
            HINT(1, 2724);
            HINT(0, 2725);
            HINT(2, 2726);
            mode = 2;
        } else {
            HINT(0, 2727);
        }
    } else {
        if (dword_7844A8->newItem.type >= 0) {
            HINT(3, 2719);
            if (word_524F58[dword_7844A8->newItem.type].category == 34) {
                if (!dword_7844A8->linkTile) {
                    mode = 1;
                } else {
                    HINT(0, 2721);
                    mode = 0;
                }
            } else {
                HINT(0, 2721);
                if ((word_524F58[dword_7844A8->newItem.type].flags & 1) && (dword_7844A8->flags2 & 4)) {
                    HINT(2, 2720);
                    HINT(1, 2720);
                }
                mode = 0;
            }
        }
        if (!(dword_7844A8->flags2 & 4) || (dword_7844A8->flags2 & 0x410000)) {
            mode = 1;
            sub_748B0(0);
        }
        if (dword_7844A8->newItem.type < 0) {
            if (dword_7844A8->screen == 1
                    && (dword_7844A8->selZone > -1
                        || (dword_7844A8->selItem && word_524F58[dword_7844A8->selItem->type].category == 33))
                    && dword_7844A8->state != 8) {
                HINT(2, 2716);
                HINT(3, 2719);
                if (dword_7844A8->selZone > -1 && sub_2F8020(dword_7844A8->list[0].entry[dword_7844A8->selZone].kind) != 71)
                    HINT(1, 2496);
                HINT(0, 2731);
                mode = 0;
            } else if (dword_7844A8->screen == 4) {
                if (dword_7844A8->state == 2) {
                    HINT(1, 6695);
                    if (dword_7844A8->selItem && sub_31FF30(dword_7844A8->selItem->type))
                        HINT(0, 2711);
                } else if (dword_7844A8->state == 5) {
                    HINT(1, 6695);
                    if (dword_7844A8->selZone > -1)
                        HINT(0, 2711);
                } else if (dword_7844A8->state == 7) {
                    EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];
                    ItemPos pos;

                    sub_331AB0(&pos);
                    HINT(1, 2910);
                    if (sub_2FB9D0(pos) && (dword_7844A8->flags2 & 4))
                        HINT(0, 2711);
                    if (group->amount > 0)
                        HINT(2, 6697);
                } else if (dword_7844A8->state == 6) {
                    HINT(1, 2910);
                    if (dword_7844A8->selTile)
                        HINT(0, 2711);
                    if (sub_2FBB10())
                        HINT(2, 6697);
                } else {
                    HINT(0, 3026);
                }
            } else if (dword_7844A8->state == 8) {
                HINT(1, 6695);
                if ((dword_7844A8->selItem && sub_324DA0()) || (dword_7844A8->selZone >= 0 && sub_324E00())) {
                    HINT(0, 2711);
                    mode = 16;
                } else {
                    mode = 1;
                }
            } else if (dword_7844A8->selItem && word_524F58[dword_7844A8->selItem->type].category != 33) {
                if (dword_7844A8->screen == 1) {
                    MapItem *item;

                    HINT(2, 2494);
                    HINT(3, 2719);
                    HINT(0, 2731);
                    item = dword_7844A8->selItem;
                    if (sub_2F7770(item->type)->screen && dword_7844A8->selItem->type != 71)
                        HINT(1, 2496);
                    mode = 2;
                }
            } else {
                HINT(0, 2710);
            }
        }
    }
    dword_784010 = mode;
}

int sub_2FBF10(void)
{
    if (sub_335890(dword_7BA260[dword_7BA9E0].cursorX, dword_7BA260[dword_7BA9E0].cursorY) != -1
            || sub_335900(dword_7BA260[dword_7BA9E0].cursorX, dword_7BA260[dword_7BA9E0].cursorY))
        return 1;
    return 0;
}

int sub_2FBF70(void)
{
    if (!(dword_7844A8->flags2 & 0x16004008)
            && (!sub_774B0() || !(((int *)sub_774B0())[134] & 4))
            && ((dword_7844A8->flags2 & 0x80) || menuGetFocused(dword_7BA260[dword_7BA9E0].root) == dword_7842A8)
            && !(dword_7844A8->flags2 & 0x20)
            && !sub_314D60()
            && dword_7844A8->newItem.type == -1
            && dword_7844A8->curObject == -1
            && !dword_7844A8->held
            && dword_7844A8->state == -1)
        return 1;
    return 0;
}

int sub_2FC030(Menu *a)
{
    switch (dword_7844A8->helpState) {
    case 1:
        return sub_314FE0(a);
    }
    return 1;
}

void sub_2FC050(void)
{
    if ((dword_7844A8->flags2 & 0x4044088) || menuGetFocused(dword_7BA260[dword_7BA9E0].root) != dword_7842A8) {
        switch (dword_7844A8->helpState) {
        case 1:
            sub_3159C0();
            break;
        }
    }
}

void sub_2FC0A0(void)
{
    if (dword_7844A8->tileSet != dword_784020) {
        dword_784020 = dword_7844A8->tileSet;
        dword_7844A8->flags |= 0x12;
    }
}

/* is there room in the map file for the tiles that are held? */
void sub_303A30(void)
{
    MapTile *t;
    MapItem *item;
    int items = 0, size = 0;

    mapCountTiles();
    t = dword_7844A8->held;
    if (t) {
        for (; t; t = t->next) {
            for (item = t->items; item; item = item->next)
                items += 28;
            size += (sub_333700(t->type) + sub_2FDF50(t->type)) * 8 + 40;
        }
        if (!sub_300670(size + items)) {
            dword_7844A8->flags2 |= 0x10000;
            return;
        }
    }
    dword_7844A8->flags2 &= ~0x10000;
}

/* puts down the held tiles without their items */
int sub_303AD0(void)
{
    MapTile *t;

    for (t = dword_7844A8->held; t; t = t->next)
        while (t->items)
            mapItemFree(t, t->items);
    return sub_3037A0();
}

/* turns the targets of objects that lie in a tile */
static void sub_303B10(MapTile *tile, int dir)
{
    int i, j;

    for (i = 0; i < dword_7844A8->numObjects; i++) {
        EditorObject *o = &dword_7844A8->objects[i];

        for (j = 0; j < o->numTargets; j++) {
            if (o->target[j].tile == tile) {
                placeTurn(&o->target[j].pos.x, &o->target[j].pos.y, tile->shape[tile->rot], dir);
                if (j == 0)
                    o->direction = wrap(wrap(o->direction + dir, 7) + dir, 7);
            }
        }
    }
}

/* turns the items of a tile */
static void sub_303C50(MapTile *t, int dir)
{
    MapItem *item;

    for (item = t->items; item; item = item->next) {
        placeTurn(&item->pos.x, &item->pos.y, t->shape[t->rot], dir);
        item->unk08 = wrap(wrap(item->unk08 + dir, 7) + dir, 7);
    }
}

/* turns the tiles that are held; the first one gives the size */
static void sub_303D00(MapTile *tile, int dir)
{
    TileShape *s;
    MapTile *t;

    if (!tile)
        return;
    s = tile->shape[tile->rot];
    if (dword_7844A8->soundOn)
        playSound(5497);
    sub_2FFAC0(dir, s);
    for (t = dword_7844A8->held; t; t = t->next) {
        int rot = wrap(t->rot + dir, 3);
        TileShape *shape;
        float x, y;

        sub_303B10(t, dir);
        sub_2FFC40(t, dir);
        sub_303C50(t, dir);
        shape = t->shape[t->rot];
        x = t->x;
        y = t->y;
        switch (dir) {
        case -1:
            t->x = y;
            t->y = (0.0f - x) + (1 - shape->width);
            break;
        case 1:
            t->x = (0.0f - y) + (1 - shape->depth);
            t->y = x;
            break;
        }
        t->rot = rot;
    }
}

/* the buttons while tiles are selected or held */
void sub_303E10(int take)
{
    MapTile *t;
    MenuCallback ok;

    if ((FOCUSED()->buttons & 0x10) && !(dword_7844A8->flags2 & 0x2000)) {
        MapTile *held;

        dword_7844A8->flags2 = dword_7844A8->flags2 | 0x2000;
        held = dword_7844A8->held;
        if (held) {
            int flags = dword_7844A8->flags2;

            if (flags & 4) {
                int counts[37];
                int i;

                if ((flags & 0x410000) && !heldInUse(held)) {
                    sub_73C80();
                    sub_325E80();
                    return;
                }
                memset(counts, 0, sizeof(counts));
                sub_2FFF70();
                for (t = dword_78400C; t; t = t->next)
                    sub_308420(t->items, counts);
                for (t = dword_7844A8->held; t; t = t->next)
                    sub_308420(t->items, counts);
                for (i = 0; i < 37; i++) {
                    if (counts[i] > dword_524BE0[i].max) {
                        sub_3D7F0(dword_7844A8->text, sub_3D7B0(2489), "ds", dword_524BE0[i].max, sub_308460(i));
                        if (dword_7844A8->soundOn)
                            playSound(5493);
                        sub_7A080(dword_7842A8, dword_7844A8->text, (MenuCallback)sub_303AD0, (MenuCallback)sub_2FAF70);
                        return;
                    }
                }
                if (i == 37 && !sub_3037A0()) {
                    sub_2FB750(dword_7842A8);
                    return;
                }
            } else {
                sub_2F79E0(5494);
            }
            sub_73C80();
            sub_325E80();
        } else if (dword_7844A8->selTile && sub_2F9320(dword_7844A8->selTile) != -1) {
            sub_2FFD50(-1, (MenuCallback)sub_2FB580, 0);
        }
        return;
    }
    if (take && !dword_7844A8->held) {
        sub_2F9920(1);
        if (dword_7844A8->held) {
            helpOnce(5);
            dword_7844A8->flags2 |= 4;
        }
        if (!dword_7844A8->held) {
            sub_2FB020();
            sub_73C80();
        }
    }
    if (FOCUSED()->buttons & 0x80) {
        if (dword_7844A8->held) {
            if (heldInUse(dword_7844A8->held)) {
                ok = (MenuCallback)sub_2FFE10();
                sub_2FFD50(-1, ok, 0);
            } else {
                sub_2FB7B0(0);
            }
            sub_2FB930(5);
            return;
        }
        if (dword_7844A8->selTile) {
            if (sub_2FE730(dword_7844A8->selTile)) {
                ok = (MenuCallback)sub_2FFE10();
                sub_2FFD50(-1, ok, 0);
            } else {
                sub_2FB830(0);
            }
            sub_2FB930(5);
            return;
        }
    }
    if ((FOCUSED()->buttons & 0x40) && !dword_7844A8->held) {
        sub_2F9920(0);
        sub_2F92E0();
        sub_73C80();
        return;
    }
    if ((FOCUSED()->buttons & 0x40) && dword_7844A8->held)
        sub_303D00(dword_7844A8->held, -1);
    if ((FOCUSED()->buttons & 0x20) && dword_7844A8->held)
        sub_303D00(dword_7844A8->held, 1);
    if ((FOCUSED()->buttons & 0x20) && !dword_7844A8->held && dword_7844A8->selTile) {
        dword_7844A8->selTile->flags ^= 2;
        if (dword_7844A8->selTile->flags & 2)
            dword_7844A8->numSelected++;
        else
            dword_7844A8->numSelected--;
    }
}

/* puts the new item down as an entry of the first list; 1 if that is not possible */
int sub_304330(int sound)
{
    MapTile *tile = dword_7844A8->linkTile;
    TileLink *link = &tile->shape[tile->rot]->links[dword_7844A8->link];
    int x = (int)(link->unk01 + tile->x);
    int y = (int)(link->unk02 + tile->y);
    int z = (int)(link->level + tile->z);
    int count = 0, max = 0, text = -1;
    int kind;
    ItemPos pos;

    if (entryKind(dword_7844A8->newItem.type) == 0) {
        text = 2691;
        count = dword_7844A8->list[0].count[0];
        max = 40;
    } else if (entryKind(dword_7844A8->newItem.type) == 1) {
        text = 2704;
        count = dword_7844A8->list[0].count[1];
        max = 30;
    } else if (entryKind(dword_7844A8->newItem.type) == 2) {
        text = -1;
    }
    if (!fits(40)) {
        sub_2FB750(dword_7842A8);
        return 1;
    }
    if (count >= max && text != -1) {
        sub_3D7F0(dword_7844A8->text, sub_3D7B0(2488), "ds", max, sub_3D7B0(text));
        sub_7A270(dword_7842A8, dword_7844A8->text, 0);
        sub_2F79E0(5493);
        dword_7844A8->newItem.type = -1;
        return 1;
    }
    if (link->kind >= 11 && link->kind <= 14) {
        x = (int)(float)(int)(CURSOR_X);
        y = (int)(float)(int)(CURSOR_Y);
    } else if (link->kind & 1) {
        x = (int)(float)(int)(CURSOR_X);
    } else {
        y = (int)(float)(int)(CURSOR_Y);
    }
    kind = link->kind;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    if (!sub_3344E0(pos, kind))
        return 1;
    if (sound)
        sub_2F79E0(5498);
    helpOnce(2);
    dword_7844A8->list[0].entry[dword_7844A8->list[0].total].x = x;
    dword_7844A8->list[0].entry[dword_7844A8->list[0].total].y = y;
    dword_7844A8->list[0].entry[dword_7844A8->list[0].total].z = z;
    dword_7844A8->list[0].entry[dword_7844A8->list[0].total].unk06 = kind;
    dword_7844A8->list[0].entry[dword_7844A8->list[0].total].kind = entryKind(dword_7844A8->newItem.type);
    dword_7844A8->list[0].entry[dword_7844A8->list[0].total].id = dword_7844A8->newItem.variant;
    dword_7844A8->list[0].entry[dword_7844A8->list[0].total].unk08 =
        entryPlain(dword_7844A8->list[0].entry[dword_7844A8->list[0].total].kind) ? 0 : dword_7844A8->newItem.unk20;
    dword_7844A8->list[0].entry[dword_7844A8->list[0].total].unk09 = takeNumber();
    switch (entryKind(dword_7844A8->newItem.type)) {
    case 0:
        dword_7844A8->list[0].count[0]++;
        break;
    case 1:
        dword_7844A8->list[0].count[1]++;
        break;
    case 2:
        dword_7844A8->list[0].count[2]++;
        break;
    }
    dword_7844A8->list[0].total++;
    sub_73C80();
    dword_7844A8->newItem.type = -1;
    return 0;
}

/* the buttons for the entries of the first list; 1 if one of them was used */
int sub_304810(void)
{
    MenuCallback ok;

    if ((FOCUSED()->buttons & 0x10) && !(dword_7844A8->flags2 & 0x2000)
            && word_524F58[dword_7844A8->newItem.type].category == 34 && dword_7844A8->linkTile
            && dword_7844A8->link > -1 && (dword_7844A8->flags2 & 4) && !(dword_7844A8->flags2 & 0x410000)) {
        dword_7844A8->flags2 |= 0x2000;
        return sub_304330(1);
    }
    if (word_524F58[dword_7844A8->newItem.type].category == 34 && (FOCUSED()->buttons & 0x80)) {
        if (dword_7844A8->soundOn)
            playSound(5495);
        if (dword_7844A8->newItem.variant >= 0) {
            ok = (MenuCallback)sub_2FFE10();
            sub_2FFD50(dword_7844A8->newItem.type, ok, 0);
        } else {
            sub_73C80();
            dword_7844A8->newItem.type = -1;
        }
        return 1;
    }
    if (dword_7844A8->newItem.type < 0 && (FOCUSED()->buttons & 0x80) && dword_7844A8->selZone > -1) {
        sub_2F79E0(5495);
        if (dword_7844A8->list[0].entry[dword_7844A8->selZone].id >= 0) {
            int kind = dword_7844A8->list[0].entry[dword_7844A8->selZone].kind;

            ok = (MenuCallback)sub_2FFE10();
            sub_2FFD50(sub_2F8020(kind), ok, 0);
            return 0;
        }
        helpOnce(0);
        sub_2F7EF0(dword_7844A8->selZone);
        sub_73C80();
        return 1;
    }
    if (dword_7844A8->newItem.type < 0 && (FOCUSED()->buttons & 0x10) && !(dword_7844A8->flags2 & 0x2000)
            && dword_7844A8->selZone > -1) {
        sub_2F79E0(5496);
        dword_7844A8->flags2 |= 0x2000;
        sub_2F8040(dword_7844A8->selZone);
        sub_73C80();
        return 1;
    }
    if (dword_7844A8->newItem.type < 0 && (FOCUSED()->buttons & 0x40) && dword_7844A8->selZone > -1) {
        sub_2F79E0(5496);
        dword_7844A8->newItem.type = entryType(dword_7844A8->list[0].entry[dword_7844A8->selZone].kind);
        dword_7844A8->newItem.number = dword_7844A8->list[0].entry[dword_7844A8->selZone].unk09;
        dword_7844A8->newItem.unk20 = dword_7844A8->list[0].entry[dword_7844A8->selZone].unk08;
        dword_7844A8->newItem.variant = -1;
        return 0;
    }
    if (dword_7844A8->newItem.type < 0 && (FOCUSED()->buttons & 0x20) && dword_7844A8->selZone > -1
            && sub_2F8020(dword_7844A8->list[0].entry[dword_7844A8->selZone].kind) != 71)
        sub_2FB230(off_52DE8C);
    return 0;
}

/* the menu for the settings of an item */
static __inline MenuDef *itemScreen(MapItem *item)
{
    return (MenuDef *)sub_2F7770(item->type)->screen;
}

/* the buttons for the items of a tile */
void sub_304C30(int take)
{
    MenuCallback ok;

    if (dword_7844A8->selItem && word_524F58[dword_7844A8->selItem->type].category == 33 && dword_7844A8->screen != 1)
        return;
    if ((FOCUSED()->buttons & 0x10) && !(dword_7844A8->flags2 & 0x2000) && !dword_7844A8->linkTile) {
        dword_7844A8->flags2 |= 0x2000;
        if (dword_7844A8->newItem.type >= 0 && (dword_7844A8->flags2 & 4)) {
            ItemPos pos;

            sub_331AB0(&pos);
            if (sub_334770(dword_7844A8->selTile, pos)) {
                sub_2F79E0(5498);
                sub_303460(dword_7844A8->selTile, pos, &dword_7844A8->newItem, 0);
                dword_7844A8->newItem.type = -1;
                sub_73C80();
                return;
            }
        } else if (dword_7844A8->newItem.type < 0 && dword_7844A8->selItem) {
            dword_7844A8->newItem = *dword_7844A8->selItem;
            helpOnce(1);
            sub_2F79E0(5496);
            mapItemFree(dword_7844A8->selTile, dword_7844A8->selItem);
            dword_7844A8->selItem = 0;
            sub_2FB930(5);
            sub_73C80();
            return;
        } else if (!dword_7844A8->selTile || (!dword_7844A8->selItem && (dword_7844A8->flags2 & 4))) {
            if (dword_7844A8->newItem.type == -1)
                return;
            dword_7844A8->newItem.type = -1;
            sub_73C80();
        }
        sub_2F79E0(5494);
        return;
    }
    if (take) {
        if ((!dword_7844A8->selTile || (!dword_7844A8->selItem && (dword_7844A8->flags2 & 4))) && dword_7844A8->newItem.type == -1) {
            dword_7844A8->newItem.type = -1;
            sub_2FB020();
            sub_73C80();
        }
        return;
    }
    if ((FOCUSED()->buttons & 0x800000) && dword_7844A8->newItem.type >= 0) {
        if (dword_7844A8->newItem.variant >= 0) {
            ok = (MenuCallback)sub_2FFE10();
            sub_2FFD50(dword_7844A8->newItem.type, ok, 0);
        } else {
            sub_2F79E0(5495);
            dword_7844A8->newItem.type = -1;
            sub_73C80();
        }
        sub_73C80();
        return;
    }
    if (!dword_7844A8->linkTile && (FOCUSED()->buttons & 0x80) && dword_7844A8->newItem.type < 0 && dword_7844A8->selItem) {
        if (dword_7844A8->selItem->variant >= 0) {
            ok = (MenuCallback)sub_2FFE10();
            sub_2FFD50(dword_7844A8->selItem->type, ok, 0);
        } else {
            sub_2FB5E0(0);
        }
        sub_2FB930(5);
        sub_73C80();
        return;
    }
    if ((FOCUSED()->buttons & 0x40) && !dword_7844A8->linkTile && dword_7844A8->newItem.type < 0 && dword_7844A8->selItem) {
        ItemDef *def = &word_524F58[dword_7844A8->selItem->type];

        sub_2F79E0(5496);
        dword_7844A8->newItem = *dword_7844A8->selItem;
        if (!(def->flags & 0x2000))
            dword_7844A8->newItem.variant = -1;
    }
    if ((FOCUSED()->buttons & 0x40) && dword_7844A8->newItem.type >= 0 && (dword_7844A8->flags2 & 4)
            && (word_524F58[dword_7844A8->newItem.type].flags & 1)) {
        sub_2F79E0(5497);
        dword_7844A8->newItem.unk08 = wrap(dword_7844A8->newItem.unk08 - 1, 7);
    }
    if ((FOCUSED()->buttons & 0x20) && dword_7844A8->newItem.type >= 0 && (dword_7844A8->flags2 & 4)
            && (word_524F58[dword_7844A8->newItem.type].flags & 1)) {
        sub_2F79E0(5497);
        dword_7844A8->newItem.unk08 = wrap(dword_7844A8->newItem.unk08 + 1, 7);
    }
    if ((FOCUSED()->buttons & 0x20) && dword_7844A8->newItem.type < 0 && dword_7844A8->selItem
            && sub_2F7770(dword_7844A8->selItem->type)->screen) {
        if (dword_7844A8->selItem->type != 71)
            sub_2FB230(itemScreen(dword_7844A8->selItem));
    }
}

/* the buttons for the targets of objects */
void sub_3051F0(int take)
{
    EditorObject *o;
    int i;

    if ((FOCUSED()->buttons & 0x10) && !(dword_7844A8->flags2 & 0x2000) && dword_7844A8->selObject < 0) {
        dword_7844A8->flags2 |= 0x2000;
        if (dword_7844A8->selTile && dword_7844A8->curObject >= 0 && (dword_7844A8->flags2 & 4)
                && !(dword_7844A8->flags2 & 0x410000)) {
            o = &dword_7844A8->objects[dword_7844A8->curObject];
            helpOnce(13);
            if (sub_300670(4)) {
                if (dword_7844A8->curSlot < o->numTargets)     /* not behind the last one: make room */
                    for (i = o->numTargets; i > dword_7844A8->curSlot; i--)
                        o->target[i] = o->target[i - 1];
                o->target[dword_7844A8->curSlot].tile = dword_7844A8->selTile;
                o->target[dword_7844A8->curSlot].pos.x = dword_7844A8->selPos.x;
                o->target[dword_7844A8->curSlot].pos.y = dword_7844A8->selPos.y;
                o->target[dword_7844A8->curSlot].pos.z = dword_7844A8->selPos.z;
                o->target[dword_7844A8->curSlot].unk0C = 0;
                o->numTargets++;
                if (o->kind == 5 && !(dword_7844A8->flags & 1))
                    sub_31BE40();
                sub_2F79E0(5498);
            } else {
                sub_2FB750(dword_7842A8);
            }
            dword_7844A8->curObject = -1;
            sub_73C80();
        }
    }
    if (take && dword_7844A8->curObject < 0 && dword_7844A8->selObject < 0) {
        dword_7844A8->curObject = -1;
        sub_2FB020();
        sub_73C80();
    }
    if ((FOCUSED()->buttons & 0x80) && dword_7844A8->curObject >= 0) {
        o = &dword_7844A8->objects[dword_7844A8->curObject];
        if (o->kind == 5 && o->numTargets == 0)
            editorObjectDelete(dword_7844A8->curObject);
        sub_323220();
        dword_7844A8->curObject = -1;
        sub_73C80();
        return;
    }
    if (dword_7844A8->curObject >= 0 && (dword_7844A8->flags2 & 4)) {
        o = &dword_7844A8->objects[dword_7844A8->curObject];
        if (o->kind == 0 || o->kind == 2 || o->kind == 4) {
            if (FOCUSED()->buttons & 0x40) {
                o->direction = wrap(o->direction - 1, 7);
                sub_2F79E0(5497);
            }
            if (FOCUSED()->buttons & 0x20) {
                o->direction = wrap(o->direction + 1, 7);
                sub_2F79E0(5497);
            }
        }
    }
    if (dword_7844A8->selObject >= 0 && dword_7844A8->curObject < 0) {
        int object = dword_7844A8->selObject >> 16;
        int slot = dword_7844A8->selObject & 0xFFFF;

        o = &dword_7844A8->objects[object];
        if ((FOCUSED()->buttons & 0x80) || ((FOCUSED()->buttons & 0x10) && !(dword_7844A8->flags2 & 0x2000))) {
            sub_323220();
            if ((FOCUSED()->buttons & 0x10) && !(dword_7844A8->flags2 & 0x2000)) {
                sub_2F79E0(5496);
                helpOnce(15);
            }
            if (FOCUSED()->buttons & 0x80) {
                sub_2F79E0(5495);
                helpOnce(14);
            }
            if (slot < o->numTargets - 1)                      /* not the last one: close the gap */
                for (i = slot; i < o->numTargets - 1; i++)
                    o->target[i] = o->target[i + 1];
            o->numTargets--;
            if (o->numTargets <= 0 && o->kind == 5 && (FOCUSED()->buttons & 0x80))
                editorObjectDelete(object);
        }
        if ((FOCUSED()->buttons & 0x10) && !(dword_7844A8->flags2 & 0x2000)) {
            dword_7844A8->curObject = object;
            dword_7844A8->curSlot = slot;
            sub_73C80();
        }
        if (FOCUSED()->buttons & 0x20) {
            editorObjectSetCurrent(object);
            if (!sub_31D2D0(o) || sub_31D2C0(o))
                sub_2FB230(off_52E098);
            else
                sub_2FB230(off_52E0A8);
        }
        if ((FOCUSED()->buttons & 0x40) && o->numTargets < 8 && sub_31D2D0(o)) {
            dword_7844A8->curObject = object;
            dword_7844A8->curSlot = slot + 1;
            sub_73C80();
        }
    }
    if (FOCUSED()->buttons & 0x10)
        dword_7844A8->flags2 |= 0x2000;
}

/* the selected place becomes a target of the edited group, or is taken out again */
void sub_3058B0(void)
{
    EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];
    int count, extra;

    if (*(int *)g_mapData)
        sub_32A5B0(g_mapData, MAP_CHUNK_HEADER);
    count = group->tiles3.count + 1;
    extra = groupCountEntries(3) > 0 ? 0 : 8;
    if (sub_2FBA30(group, 1))
        return;
    if (!sub_300670(extra + count * 8)) {
        sub_2FB750(dword_7842A8);
        return;
    }
    count = group->tiles3.count;
    if (count < 10) {
        ItemPos *pos = sub_320FA0(group, count);

        group->tiles3.tile[count].tile = dword_7844A8->selTile;
        pos->x = dword_7844A8->selPos.x;
        pos->y = dword_7844A8->selPos.y;
        pos->z = dword_7844A8->selPos.z;
        group->tiles3.count++;
    } else {
        sprintf(dword_7844A8->text, sub_3D7B0(3008), 10);
        sub_7A270(dword_7842A8, dword_7844A8->text, 0);
        sub_2F79E0(5493);
    }
}

/* the buttons while something is chosen on the map for a script */
void sub_3059E0(void)
{
    ItemPos pos;
    EditorGroup *group;

    FOCUSED();
    if (dword_7844A8->mission == 1 && sub_2FBE70() && (FOCUSED()->buttons & 0x10) && sub_2FBDE0()) {
        sprintf(dword_7844A8->text, sub_3D7B0(2991), 10);
        sub_7A270(dword_7842A8, dword_7844A8->text, 0);
        sub_2F79E0(5493);
        return;
    }
    if (dword_7844A8->state == 7) {
        int empty;

        sub_331AB0(&pos);
        empty = sub_2FB9D0(pos);
        if (!empty)
            dword_7844A8->flags2 &= ~4;
        sprintf(dword_7844A8->text, sub_3D7B0(3008), 10);
        if (FOCUSED()->buttons & 0x20) {
            sub_2FB0D0(0);
            sub_73C80();
        } else if ((FOCUSED()->buttons & 0x10) && !(dword_7844A8->flags2 & 0x2000)) {
            ItemPos unused;

            sub_331AB0(&unused);
            dword_7844A8->flags2 |= 0x2000;
            if (empty) {
                sub_3058B0();
                sub_73C80();
                return;
            }
        } else if (FOCUSED()->buttons & 0x40) {
            sub_2FBAB0();
            sub_73C80();
            return;
        }
    }
    if (dword_7844A8->state == 6) {
        sprintf(dword_7844A8->text, sub_3D7B0(3009), 10);
        if (FOCUSED()->buttons & 0x10) {
            sub_2FBD60();
            if (dword_7844A8->selTile && !(dword_7844A8->selTile->flags & 2)) {
                if (sub_2FBB10() < 10) {
                    dword_7844A8->selTile->flags |= 2;
                } else {
                    sub_7A270(dword_7842A8, dword_7844A8->text, 0);
                    sub_2F79E0(5493);
                }
            } else if (dword_7844A8->selTile && (dword_7844A8->selTile->flags & 2)) {
                dword_7844A8->selTile->flags &= ~2;
            }
        } else if (FOCUSED()->unkC8 & 0x10) {
            sub_2F9040();
        } else if (FOCUSED()->unkC8 & 0x100000) {
            if (sub_2FBB10() > 10) {
                sub_7A270(dword_7842A8, dword_7844A8->text, 0);
                sub_2F79E0(5493);
                sub_2F92E0();
            }
            if (dword_7844A8->flags2 & 0x20) {
                sub_2FEB50();
                dword_7844A8->flags2 &= ~0x20;
            }
        } else if (FOCUSED()->buttons & 0x20) {
            if (sub_2FBB10() > 10) {
                sub_7A270(dword_7842A8, dword_7844A8->text, 0);
                sub_2F79E0(5493);
                return;
            }
            sub_2FBBC0();
            sub_2FB0D0(1);
            sub_73C80();
        } else if (FOCUSED()->buttons & 0x40) {
            sub_2FB8D0();
        }
        return;
    }
    if ((FOCUSED()->buttons & 0x10) && !dword_7844A8->linkTile && dword_7844A8->state != 5 && !sub_324E00()
            && word_524F58[dword_7844A8->newItem.type].category != 34) {
        if (dword_7844A8->newItem.type >= 0 && (dword_7844A8->flags2 & 4)) {
            sub_331AB0(&pos);
            if (sub_334770(dword_7844A8->selTile, pos)) {
                group = &dword_7844A8->groups[dword_7844A8->newItem.variant];
                if (sub_303460(dword_7844A8->selTile, pos, &dword_7844A8->newItem, sub_2FB9C0)) {
                    dword_7844A8->newItem.type = -1;
                    group->unk7C = 1;
                    sub_2FB0D0(1);
                }
                dword_7844A8->newItem.type = -1;
                sub_73C80();
                return;
            }
            sub_2F79E0(5494);
        } else if (!dword_7844A8->linkTile && dword_7844A8->newItem.type < 0 && dword_7844A8->selItem
                && ((dword_7844A8->state == 2 && sub_31FF30(dword_7844A8->selItem->type))
                    || (dword_7844A8->state == 8 && sub_324DA0()))) {
            sub_73C80();
            if (dword_7844A8->selItem->variant < 0) {
                dword_7844A8->selItem->variant = sub_328630(dword_7844A8->selItem->type);
                if (dword_7844A8->selItem->variant == -1)
                    sub_2FB0D0(0);
            }
            sub_324E80(dword_7844A8->selItem->variant, -1);
            sub_2FB0D0(1);
        } else if (dword_7844A8->newItem.type == -1 && dword_7844A8->curObject == -1 && dword_7844A8->state == -1) {
            if (!sub_2FBF10() && !(dword_7844A8->flags & 0x200)) {
                sub_2FB020();
                sub_73C80();
            }
            return;
        } else {
            sub_2F79E0(5494);
        }
    } else if ((FOCUSED()->buttons & 0x10) && word_524F58[dword_7844A8->newItem.type].category == 34) {
        if (dword_7844A8->linkTile && dword_7844A8->link > -1 && !(dword_7844A8->flags2 & 0x410000)) {
            group = &dword_7844A8->groups[dword_7844A8->newItem.variant];
            sub_304330(0);
            dword_7844A8->newItem.type = -1;
            group->unk7C = 1;
            sub_2FB0D0(1);
            sub_73C80();
            return;
        }
    } else if ((FOCUSED()->buttons & 0x10) && (dword_7844A8->state == 5 || sub_324E00())) {
        if (dword_7844A8->selZone > -1) {
            sub_73C80();
            if (dword_7844A8->list[0].entry[dword_7844A8->selZone].id < 0) {
                dword_7844A8->list[0].entry[dword_7844A8->selZone].id = sub_328630(70);
                if (dword_7844A8->list[0].entry[dword_7844A8->selZone].id == -1)
                    sub_2FB0D0(0);
            }
            sub_324E80(dword_7844A8->list[0].entry[dword_7844A8->selZone].id, -1);
            sub_2FB0D0(1);
        }
    } else if (((FOCUSED()->buttons & 0x80) && (dword_7844A8->state == 0 || dword_7844A8->state == 1
                || dword_7844A8->state == 3 || dword_7844A8->state == 4))
            || ((FOCUSED()->buttons & 0x20) && (dword_7844A8->state == 2 || dword_7844A8->state == 5
                || dword_7844A8->state == 8))) {
        dword_7844A8->newItem.type = -1;
        dword_7844A8->newItem.variant = -1;
        dword_7844A8->curObject = -1;
        sub_2FB0D0(0);
        sub_73C80();
        return;
    }
    if (dword_7844A8->newItem.type >= 0 && (dword_7844A8->flags2 & 4)
            && (word_524F58[dword_7844A8->newItem.type].flags & 1)) {
        if (FOCUSED()->buttons & 0x40)
            dword_7844A8->newItem.unk08 = wrap(dword_7844A8->newItem.unk08 - 1, 7);
        if (FOCUSED()->buttons & 0x20)
            dword_7844A8->newItem.unk08 = wrap(dword_7844A8->newItem.unk08 + 1, 7);
    }
}

/* the buttons on the map, by the screen that is open */
static void sub_3063C0(int take)
{
    switch (dword_7844A8->screen) {
    case 0:
        sub_303E10(take);
        break;
    case 1:
        if (dword_7844A8->state != 8) {
            if (!sub_304810() && word_524F58[dword_7844A8->newItem.type].category != 34
                    && (!dword_7844A8->selItem || dword_7844A8->screen == 1))
                sub_304C30(take);
            break;
        }
        sub_3059E0();
        break;
    case 2:
        sub_3000A0(take);
        break;
    case 3:
        sub_3051F0(take);
        break;
    case 4:
        sub_3059E0();
        break;
    }
}

#define ON_MAP (!(dword_7844A8->flags2 & 0x4044088) && FOCUSED() == dword_7842A8)

/* a place of the map as the sum of a tile and the selected place inside it */
static __forceinline void placeOnMap(ItemPos *pos)
{
    if (dword_7844A8->hoverTile) {
        pos->x = (int)(dword_7844A8->selPos.x + dword_7844A8->hoverTile->x);
        pos->y = (int)(dword_7844A8->selPos.y + dword_7844A8->hoverTile->y);
        pos->z = (int)(dword_7844A8->selPos.z + dword_7844A8->hoverTile->z);
    } else {
        pos->x = dword_7844A8->selPos.x;
        pos->y = dword_7844A8->selPos.y;
        pos->z = dword_7844A8->selPos.z;
    }
}

/* the picture of a tile in the corner of the screen */
#define previewSize() (dword_7BA038 * 22.0f)

#define screenScale(size) (((size) * (float)dword_4E8CF4) / (float)dword_4E8CF0)

static __forceinline void previewPlace(void)
{
    float width = previewSize();

    sub_32D1A0((int)((sub_22B40() + (dword_7BA038 * 5.0f)) + (previewSize() * 0.5f)),
               (int)(dword_4E8CF4 - sub_22B90() - dword_7BA188 * 8.0f - screenScale(previewSize()) + screenScale(previewSize()) * 0.5f),
               (int)width, (int)screenScale(width));
}

/* one step of the map maker. */
void sub_306460(void)
{
    int held, pressed;
    int take;

    sub_74840(dword_7842A8);
    held = sub_42760(0);
    pressed = padGetButtons(0);
    dword_7844A8->flags2 &= ~0x4000;
    dword_7844A8->flags2 &= ~0x400;
    if ((dword_7844A8->flags & 2) && !(dword_7844A8->flags2 & 0x800)) {
        sub_2FC200();
        return;
    }
    if (dword_7844A8->flags & 0x2000) {
        if (sub_3004E0(1)) {
            sub_78D80(FOCUSED());
            dword_7844A8->flags &= ~0x2000;
            pakSetSearchOnly(-1);
        }
        return;
    }
    if (dword_7844A8->flags2 & 0x2000000) {
        dword_778D34->on = 1;
        sub_32F360(1);
        sub_32D320();
        sub_32F8E0();
        return;
    }
    if (dword_7844A8->unk00260 < 0.0f) {
        dword_7844A8->unk00260 += (1.0f / dword_4E8CEC) * dword_4E7948 * 3.0f;
        if (dword_7844A8->unk00260 > -0.02f)
            dword_7844A8->unk00260 = 0.0f;
    } else if (dword_7844A8->unk00260 > 0.0f) {
        dword_7844A8->unk00260 -= (1.0f / dword_4E8CEC) * dword_4E7948 * 3.0f;
        if (dword_7844A8->unk00260 < 0.02f)
            dword_7844A8->unk00260 = 0.0f;
    }
    sub_2F7BA0();
    if ((dword_7844A8->flags2 & 0x44088) && !(dword_7844A8->flags2 & 0x20000000)) {
        dword_7844A8->selTile = 0;
        dword_7844A8->selItem = 0;
        dword_7844A8->linkTile = 0;
    }
    sub_2FC050();
    if (!(dword_7844A8->flags2 & 0x16004008) && (!sub_774B0() || !(((int *)sub_774B0())[134] & 4))
            && ((dword_7844A8->flags2 & 0x80) || FOCUSED() == dword_7842A8)) {
        dword_7844A8->unk00258 = 0;
        if (sub_2FBF70()) {
            int screen = dword_7844A8->screen;
            int last = dword_7844A8->gameMode != 0 ? 5 : 3;
            int move = 0;

            if ((FOCUSED()->buttons & 0x100000) && !(dword_7844A8->flags2 & 0x20)) {
                int i = sub_335890(dword_7BA260[dword_7BA9E0].cursorX, dword_7BA260[dword_7BA9E0].cursorY);

                if (i >= 0)
                    screen = i;
                else
                    move = sub_335900(dword_7BA260[dword_7BA9E0].cursorX, dword_7BA260[dword_7BA9E0].cursorY);
            } else if (!(FOCUSED()->unkC8 & 0x10)) {
                if (pressed & 2)
                    move = 1;
                else if (pressed & 1)
                    move = -1;
            }
            if (move) {
                screen = dword_7844A8->screen + move;
                if (screen < 0)
                    screen = last - 1;
                else if (screen >= last)
                    screen = 0;
            }
            if (dword_7844A8->screen != screen) {
                mapTileListDelete(dword_7844A8->held);
                dword_7844A8->held = 0;
                dword_7844A8->newItem.type = -1;
                dword_7844A8->curObject = -1;
                dword_7844A8->prevScreen = dword_7844A8->screen;
                dword_7844A8->screen = screen;
                sub_2F79E0(5502);
                if (dword_7844A8->flags2 & 0x80) {
                    sub_32F680();
                    dword_7844A8->flags2 &= ~0x20000000;
                    sub_79860(dword_7842A8, off_52CD50[dword_7844A8->screen], -1);
                }
            }
        }
        if (dword_7844A8->screen < 5 && ON_MAP && ((padGetPressed(0) & 0x80) || !(sub_42760(0) & 0x80))) {
            if (dword_7844A8->flags2 & 0x2000)
                dword_7844A8->flags2 &= ~0x2000;
        }
        if (ON_MAP) {
            take = 0;
            if (held & 0xC000)
                sub_73C80();
            if (dword_7844A8->newItem.type == -1 && dword_7844A8->curObject == -1 && pressed && dword_7844A8->state == -1) {
                if (pressed & 0x200) {
                    debugNull();
                    sub_311930();
                    return;
                }
                if (pressed & 0x100) {
                    sub_32F4C0(sub_2FC2A0());
                    return;
                }
            }
            sub_2FA720();
            sub_303A30();
            dword_7844A8->selTile = 0;
            dword_7844A8->selItem = 0;
            dword_7844A8->linkTile = 0;
            if (!(dword_7844A8->flags2 & 0x20) && !dword_7844A8->held) {
                dword_7844A8->selTile = mapTileAt(CURSOR_X, CURSOR_Y, (float)dword_7844A8->floor);
                if (dword_7844A8->screen == 1 || (dword_7844A8->screen == 4 && (dword_7844A8->state == 3
                        || dword_7844A8->state == 4 || dword_7844A8->state == 5 || dword_7844A8->state == -1))) {
                    int x = 0, y = 0;

                    if (word_524F58[dword_7844A8->newItem.type].category == 34 && dword_7844A8->selTile
                            && (dword_7844A8->link = sub_2F8450(dword_7844A8->selTile, &x, &y),
                                dword_7844A8->link > -1)) {
                        MapTile *near;
                        int link;

                        sub_2F8A20(dword_7844A8->selTile, dword_7844A8->link, x, y, &near, &link);
                        if (link >= 0) {
                            dword_7844A8->linkTile = dword_7844A8->selTile;
                            dword_7844A8->selTile = 0;
                        }
                    } else if (dword_7844A8->newItem.type < 0 && dword_7844A8->selTile) {
                        dword_7844A8->selZone = sub_2F8610();
                    } else {
                        dword_7844A8->selZone = -1;
                    }
                }
            }
            if (dword_7844A8->screen == 0 || dword_7844A8->screen == 2) {
                if (FOCUSED()->buttons & 0x10)
                    dword_7844A8->flags &= ~0x4000;
                if (FOCUSED()->unkC8 & 0x100000) {
                    if (dword_7844A8->flags2 & 0x20) {
                        sub_2FEB50();
                        dword_7844A8->flags2 &= ~0x20;
                    } else if (!(dword_7844A8->flags & 0x4000) && !sub_2FBF10()) {
                        take = 1;
                    }
                }
                if ((FOCUSED()->buttons & 0x80) && !dword_7844A8->selTile && dword_7844A8->numSelected)
                    sub_2F92E0();
                if ((dword_7844A8->screen == 0 || dword_7844A8->screen == 2) && (FOCUSED()->buttons & 0x10)) {
                    dword_7844A8->cursorX = CURSOR_X;
                    dword_7844A8->cursorY = CURSOR_Y;
                }
                if ((FOCUSED()->unkC8 & 0x10) && !dword_7844A8->held && !(dword_7844A8->flags & 0x4000))
                    sub_2F9040();
            } else if ((FOCUSED()->unkC8 & 0x100000) && !sub_2FBF10()) {
                take = 1;
            }
            if ((pressed & 0x800) && dword_7844A8->gameMode) {
                if (dword_7844A8->floor < 2) {
                    dword_7844A8->floor++;
                    dword_7844A8->unk00268 = dword_7844A8->floor - 1;
                    sub_2F79E0(5501);
                } else {
                    sub_2F79E0(5494);
                }
            } else if ((pressed & 0x400) && dword_7844A8->gameMode) {
                if (dword_7844A8->floor > -2) {
                    dword_7844A8->floor--;
                    dword_7844A8->unk00268 = dword_7844A8->floor > -2 ? dword_7844A8->floor - 1 : -2;
                    sub_2F79E0(5501);
                } else {
                    sub_2F79E0(5494);
                }
            }
            dword_7844A8->flags2 &= ~4;
            if (dword_7844A8->screen == 0 && dword_7844A8->held && sub_2F8DE0())
                dword_7844A8->flags2 |= 4;
            sub_331BE0((ItemPos *)&dword_7844A8->x);
            if (dword_7844A8->screen == 1 || dword_7844A8->screen == 4) {
                ItemPos pos;

                dword_7844A8->selItem = 0;
                sub_331AB0(&dword_7844A8->selPos);
                placeOnMap(&pos);
                if (dword_7844A8->selTile)
                    dword_7844A8->selItem = sub_2F82E0();
                if (dword_7844A8->screen == 4 && (dword_7844A8->state == -1 || dword_7844A8->state == 2 || dword_7844A8->state == 5)
                        && (dword_7844A8->state == -1 || (dword_7844A8->selItem && sub_31FF30(dword_7844A8->selItem->type))
                            || dword_7844A8->selZone > -1))
                    dword_7844A8->flags2 |= 4;
                if (dword_7844A8->screen == 4 && (dword_7844A8->state == 7 || dword_7844A8->state == 6)) {
                    if (dword_7844A8->selTile)
                        dword_7844A8->flags2 |= 4;
                } else if (dword_7844A8->curObject < 0 && ((!dword_7844A8->selTile && dword_7844A8->newItem.type < 0)
                                || (dword_7844A8->newItem.type < 0 && sub_3348C0(pos))
                                || (dword_7844A8->newItem.type >= 0 && sub_3348C0(pos) && !dword_7844A8->selItem))) {
                    dword_7844A8->flags2 |= 4;
                } else if (dword_7844A8->newItem.type < 0 && ((!dword_7844A8->selTile && dword_7844A8->curObject < 0)
                                || (dword_7844A8->curObject < 0 && sub_3348C0(pos))
                                || (dword_7844A8->curObject >= 0 && sub_3348C0(pos)))) {
                    dword_7844A8->flags2 |= 4;
                } else if (dword_7844A8->newItem.type > -1 && word_524F58[dword_7844A8->newItem.type].category == 34
                        && dword_7844A8->linkTile && dword_7844A8->link > -1) {
                    dword_7844A8->flags2 |= 4;
                }
            }
            if (dword_7844A8->screen == 3) {
                ItemPos pos;

                dword_7844A8->selObject = -1;
                sub_331AB0(&dword_7844A8->selPos);
                placeOnMap(&pos);
                if (dword_7844A8->selTile)
                    dword_7844A8->selObject = sub_2F8B40(dword_7844A8->selTile, dword_7844A8->selPos);
                if ((!dword_7844A8->selTile && dword_7844A8->curObject < 0)
                        || (dword_7844A8->curObject < 0 && sub_3348C0(pos))
                        || (dword_7844A8->curObject >= 0 && sub_3348C0(pos) && dword_7844A8->selObject < 0))
                    dword_7844A8->flags2 |= 4;
            }
            if (!dword_7844A8->helpState)
                sub_2FEE60();
            switch (dword_7844A8->helpState) {
            case 0:
                sub_3063C0(take);
                break;
            case 1:
                sub_3159C0();
                break;
            }
        }
        if (ON_MAP) {
            dword_7844A8->heldX = dword_7BA260[dword_7BA9E0].cursorX;
            dword_7844A8->heldY = dword_7BA260[dword_7BA9E0].cursorY;
        }
        dword_7844A8->flags2 &= ~3;
        if (ON_MAP && !(dword_7844A8->flags2 & 0x8000000)) {
            float stickX, stickY, dx, dy, zoom = 0.0f;

            if (!(S32(&dword_7BA260[dword_7BA9E0], 0) & 2)) {
                sub_42920(0, 0.5f);
                stickX = sub_42970(0, 3) * 2.0f;
                stickY = sub_42970(0, 4) * 2.0f;
                sub_42920(0, 0.25f);
            } else {
                stickX = sub_42970(0, 1) * 1.5f;
                stickY = sub_42970(0, 2) * 1.5f;
            }
            dx = stickX * 0.1f;
            dy = stickY * 0.1f;
            if (dx != 0.0f || dy != 0.0f) {
                sub_309160(dx, 0.0f - dy);
                dword_7844A8->flags2 |= 2;
                if (dx < 0.0f)
                    byte_783CC8 = 2;
                else if (dx > 0.0f)
                    byte_783CC8 = 1;
                else if (dy < 0.0f)
                    byte_783CC8 = 3;
                else if (dy > 0.0f)
                    byte_783CC8 = 4;
            }
            if (held & 0x8000)
                zoom = 1.02f;
            else if (held & 0x4000)
                zoom = 0.98f;
            if (zoom != 0.0f) {
                float x, y, midX, midY, least, most, aspect;

                dword_7844A8->flags2 |= 1;
                x = CURSOR_X;
                y = CURSOR_Y;
                midX = dword_783DE0 * 0.5f + dword_783DD8;
                midY = dword_783DDC * 0.5f + dword_783CC0;
                midX = (x - midX) * 0.0625f + midX;
                midY = (y - midY) * 0.0625f + midY;
                least = (float)dword_783DE4 * (1.0f / 60.0f);
                most = (float)dword_783DE4 * 0.125f;
                dword_783F2C *= zoom;
                dword_783F28 *= zoom;
                aspect = (float)dword_783CCC / (float)dword_783DE4;
                if (least > dword_783F2C) {
                    dword_783F2C = least;
                    dword_783F28 = (float)dword_783CCC / (aspect * 60.0f);
                } else if (dword_783F2C > most) {
                    dword_783F2C = most;
                    dword_783F28 = (float)dword_783CCC / (aspect * 8.0f);
                }
                dword_783DD4 = 1.0f / dword_783F2C;
                dword_783F20 = 1.0f / dword_783F28;
                dword_783DE0 = (float)dword_783DE4 * dword_783DD4;
                dword_783DDC = (float)dword_783CCC * dword_783F20;
                dword_783DD8 = midX - dword_783DE0 * 0.5f;
                dword_783CC0 = midY - dword_783DDC * 0.5f;
                dword_783DC0 = dword_783DE0 + dword_783DD8;
                dword_783DCC = dword_783DDC + dword_783CC0;
                sub_71140((x - dword_783DD8) * dword_783F2C, (y - dword_783CC0) * dword_783F28);
            }
            sub_2F9F70();
        }
        if (ON_MAP && dword_7844A8->selTile) {
            float angle = 0.0f - dword_528C98[dword_7844A8->selTile->rot];

            if (angle < 0.0f)
                angle += 360.0f;
            dword_778D34->on = 1;
            previewPlace();
            if (dword_778D34->shape != dword_7844A8->selTile->shape[0] - dword_529510 || dword_778D34->angle != angle) {
                sub_32D440(dword_7844A8->selTile->shape[0] - dword_529510, angle);
                dword_778D34->flags = 8;
                dword_778D34->flags |= 0x10;
            }
            dword_7844A8->previewFloor = (int)(dword_7844A8->floor - dword_7844A8->selTile->z);
            if (!dword_778D34->tile || dword_778D34->tile != dword_7844A8->selTile)
                sub_32CFE0(dword_7844A8->selTile->shape[0] - dword_529510);
            dword_778D34->tile = dword_7844A8->selTile;
        } else if (ON_MAP && dword_7844A8->held && !dword_7844A8->held->next) {
            float angle = 0.0f - dword_528C98[dword_7844A8->held->rot];

            if (angle < 0.0f)
                angle += 360.0f;
            dword_778D34->on = 1;
            previewPlace();
            sub_32D440(dword_7844A8->held->shape[0] - dword_529510, angle);
            dword_778D34->flags = 0x20;
            dword_778D34->flags |= 0x10;
            if (!dword_778D34->tile || dword_778D34->tile != dword_7844A8->held)
                sub_32CFE0(dword_7844A8->held->shape[0] - dword_529510);
            dword_778D34->tile = dword_7844A8->held;
        }
        sub_337760(g_mapData);
        sub_32F8E0();
    } else {
        sub_337760(g_mapData);
        sub_32F8E0();
    }
}
