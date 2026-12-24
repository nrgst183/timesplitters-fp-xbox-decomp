#include <string.h>
#include "editor.h"
#include "system.h"
#include "text.h"
#include "maptiles.h"
#include "mapcalls.h"

static MapItem  *dword_762CC8;      /* free items */
static int       dword_762CC0;      /* number of free items */
static MapTile  *dword_762CC4;      /* free tiles */
extern int       dword_783FF8;      /* number of free tiles */
extern MapTile **dword_784004;      /* tile in each grid cell */



void  sub_2F8D50(MapTile *);
void  sub_2FBD00(MapTile *);

void mapGridAlloc(void)
{
    dword_784004 = memAlloc(MAP_CELLS * sizeof(MapTile *), 1);
    memset(dword_784004, 0, MAP_CELLS * sizeof(MapTile *));
}

void mapReset(void)
{
    int i;

    dword_78400C = 0;
    dword_784000 = 0;
    for (i = 0; i < MAP_MAX_TILES - 1; i++)
        dword_783FFC[i].next = &dword_783FFC[i + 1];
    dword_783FFC[MAP_MAX_TILES - 1].next = 0;
    dword_762CC4 = dword_783FFC;
    dword_783FF8 = MAP_MAX_TILES;
    for (i = 0; i < MAP_MAX_ITEMS - 1; i++)
        dword_784008[i].next = &dword_784008[i + 1];
    dword_784008[MAP_MAX_ITEMS - 1].next = 0;
    dword_762CC8 = dword_784008;
    memset(dword_784004, 0, MAP_CELLS * sizeof(MapTile *));
    dword_762CC0 = MAP_MAX_ITEMS;
}

/* enter a tile in every grid cell it covers */
void mapGridAdd(MapTile *tile)
{
    TileShape *shape = tile->shape[tile->rot];
    int i, j, k, cell;

    for (k = 0; k < shape->height; k++)
        for (j = 0; j < shape->depth; j++)
            for (i = 0; i < shape->width; i++) {
                cell = (int)(i + tile->x) + ((int)(j + tile->y) + (int)(k + tile->z - -2.0f) * MAP_D) * MAP_W;
                if (cell >= 0 && cell < MAP_CELLS)
                    dword_784004[cell] = tile;
            }
}

void mapGridRemove(MapTile *tile)
{
    TileShape *shape = tile->shape[tile->rot];
    int i, j, k, cell;

    for (k = 0; k < shape->height; k++)
        for (j = 0; j < shape->depth; j++)
            for (i = 0; i < shape->width; i++) {
                cell = (int)(i + tile->x) + ((int)(j + tile->y) + (int)(k + tile->z - -2.0f) * MAP_D) * MAP_W;
                if (cell >= 0 && cell < MAP_CELLS)
                    dword_784004[cell] = 0;
            }
}

MapTile *mapTileAt(float x, float y, float z)
{
    int cz = (int)z + 2;
    int cx = (int)x;
    int cy = (int)y;
    int cell;

    if (cx >= 0 && cx < MAP_W && cy >= 0 && cy < MAP_D && cz >= 0 && cz < MAP_H) {
        cell = cx + (cy + cz * MAP_D) * MAP_W;
        if (cell >= 0 && cell < MAP_CELLS)
            return dword_784004[cell];
    }
    return 0;
}

MapTile *mapTileAlloc(void)
{
    MapTile *tile = dword_762CC4;

    if (tile) {
        dword_762CC4 = tile->next;
        memset(tile, 0, sizeof(*tile));
        dword_783FF8--;
    }
    return tile;
}

MapTile *mapTileCreate(int type, float x, float y, int z, int rot, int unk)
{
    MapTile *tile = mapTileAlloc();

    tile->type = type;
    tile->unk44 = unk;
    tile->flags = 0;
    tile->shape[0] = dword_783F40[type];
    tile->shape[1] = tile->shape[0]->rotated;
    tile->shape[2] = tile->shape[1]->rotated;
    tile->shape[3] = tile->shape[2]->rotated;
    tileLightInit(&tile->light, 1);
    tile->x = (float)(int)x;
    tile->y = (float)(int)y;
    tile->z = (float)z;
    tile->rot = rot;
    return tile;
}

static MapItem *itemListAppend(MapItem *list, MapItem *item)
{
    MapItem *p = list;

    item->next = 0;
    if (!list)
        return item;
    while (p->next)
        p = p->next;
    p->next = item;
    return list;
}

static MapItem *mapItemAlloc(void)
{
    MapItem *item = dword_762CC8;

    if (item) {
        dword_762CC8 = item->next;
        item->pos.x = -1;
        item->pos.y = -1;
        item->pos.z = -1;
        item->type = -1;
        item->variant = -1;
        dword_762CC0--;
    }
    return item;
}

void mapItemFree(MapTile *tile, MapItem *item)
{
    MapItem *p, *prev;

    for (p = dword_762CC8; p;)      /* never ends if the item is already free */
        if (p != item)
            p = p->next;
    if (tile) {
        prev = 0;
        for (p = tile->items; p; p = p->next) {
            if (p == item)
                break;
            prev = p;
        }
        if (p == item) {
            if (prev)
                prev->next = item->next;
            else
                tile->items = item->next;
        }
    }
    item->next = dword_762CC8;
    dword_762CC8 = item;
    dword_762CC0++;
}

/* copy the items of a tile to another one */
void sub_308120(MapTile *from, MapTile *to)
{
    MapItem *src, *item, *list, *p;

    for (src = from->items; src; src = src->next) {
        if (!dword_762CC8)
            break;
        item = mapItemAlloc();
        *item = *src;
        if (item->variant >= 0)
            item->variant = -1;
        list = to->items;
        p = list;
        item->next = 0;
        if (!list) {
            list = item;
        } else {
            while (p->next)
                p = p->next;
            p->next = item;
        }
        to->items = list;
    }
}

MapItem *mapItemFind(MapTile *tile, ItemPos pos, int type)
{
    MapItem *item;

    for (item = tile->items; item; item = item->next) {
        if (item->pos.x == pos.x && item->pos.y == pos.y && item->pos.z == pos.z)
            return item;
        if (item->type == type)
            return item;
    }
    return 0;
}

int mapCountTiles(void)
{
    int n = 0;
    MapTile *tile;

    if (!dword_784000)
        return 0;
    for (tile = dword_78400C; tile; tile = tile->next)
        n++;
    return n;
}

int mapCountItemsInList(MapItem *item, int type)
{
    int n = 0;

    for (; item; item = item->next)
        if (type < 0 || item->type == type)
            n++;
    return n;
}

int mapCountItems(int type)
{
    int n = 0;
    MapTile *tile;

    for (tile = dword_78400C; tile; tile = tile->next)
        if (tile->items)
            n += mapCountItemsInList(tile->items, type);
    return n;
}

/* NONMATCHING: one mov too many, the count of any other item goes through esi. Differential test INCOMPLETE (seeds 1, 77, 5303), no run different.
   Items 70 and 71 are entries of the lists; 53 and 54 count together */
int mapCountItemsOf(int type)
{
    int n;

    if (sub_2F7DA0(type)) {
        n = 0;
        switch (type) {
        case 70:
            n = dword_7844A8->list[0].count[0];
            break;
        case 71:
            n = dword_7844A8->list[0].count[1];
            break;
        }
        return n;
    }
    if (type != 9) {
        if (type > 52 && type <= 54) {
            n = mapCountItems(54);
            n += mapCountItems(53);
        } else {
            n = mapCountItems(type);
        }
        return n;
    }
    return sub_31BDB0();
}

int mapCountObject(EditorGroup *obj, int variant)
{
    MapTile *tile;
    MapItem *item;
    int n, type;

    if (obj->kind == 13) {
        n = 0;
        type = obj->item;
        for (tile = dword_78400C; tile; tile = tile->next)
            for (item = tile->items; item; item = item->next)
                if (type < 0 || (item->type == type && item->variant == variant))
                    n++;
        return n;
    }
    return mapCountItemsOf(obj->item);
}

MapItem *mapItemAdd(MapTile *tile, ItemPos pos, MapItem *src)
{
    int value;
    MapItem *item = mapItemAlloc();
    if (!item)
        return 0;
    if (!src)
        return 0;
    *item = *src;
    item->pos = pos;
    value = src->unk08;
    item->unk08 = value < 0 ? 0 : value;
    tile->items = itemListAppend(tile->items, item);
    return item;
}

/* count the items of a list by category */
void sub_308420(MapItem *items, int *counts)
{
    for (; items; items = items->next)
        counts[word_524F58[items->type].category]++;
}

char *sub_308460(int category)
{
    return sub_3D7B0(dword_524BE0[category].unk00);
}

void mapTileDelete(MapTile *tile)
{
    MapTile *p;

    if (dword_7844A8->selTile == tile)
        dword_7844A8->selTile = 0;
    if (dword_7844A8->held == tile)
        dword_7844A8->held = 0;
    sub_2F9440(tile, &dword_7844A8->list[0]);
    sub_2F8BD0(tile);
    sub_2F8D50(tile);
    sub_2FBD00(tile);
    p = dword_78400C;
    if (p == tile) {
        dword_78400C = tile->next;
        dword_784000--;
        mapGridRemove(tile);
    } else {
        for (; p; p = p->next) {
            if (p->next == tile) {
                p->next = tile->next;
                dword_784000--;
                mapGridRemove(tile);
                break;
            }
        }
    }
    while (tile->items)
        mapItemFree(tile, tile->items);
    tile->next = dword_762CC4;
    dword_762CC4 = tile;
    dword_783FF8++;
}

void mapTileListDelete(MapTile *tile)
{
    MapTile *next;

    for (; tile; tile = next) {
        next = tile->next;
        mapTileDelete(tile);
    }
}

/* add a list of tiles to the map; adds the memory it takes to *size */
int mapAddTiles(MapTile *tiles, int *size)
{
    MapTile *tile, *last;
    MapItem *item;
    int tileSize = 0, itemSize = 0;

    for (tile = tiles; tile; tile = tile->next) {
        for (item = tile->items; item; item = item->next)
            itemSize += 28;
        tileSize += sub_333700(tile->type) * 8 + sub_2FDF50(tile->type) * 8 + 40;
    }
    if (size)
        *size += tileSize + itemSize;
    if (dword_7844A8->held)
        sub_2FE0C0(g_mapData);
    for (tile = tiles->next; tile; tile = tile->next)
        dword_784000++;
    if (dword_78400C) {
        for (last = dword_78400C; last->next; last = last->next)
            ;
        last->next = tiles;
    } else {
        dword_78400C = tiles;
    }
    mapGridAdd(tiles);
    dword_784000++;
    return 1;
}
