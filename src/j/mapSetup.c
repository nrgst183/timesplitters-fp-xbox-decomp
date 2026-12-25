/* maps made in the editor, 0x23F300 - 0x24267C: what a map file needs is loaded ahead, the level record is counted and allocated (sub_240590) and filled in
   from the map file (sub_240C50), and more starts are made where there are too few */
#include <string.h>
#include "actors.h"
#include "editor.h"
#include "game.h"
#include "level.h"
#include "sections.h"
#include "system.h"
#include "weapons.h"
#include "../m/mapFile.h"
#include "tileNodes.h"
#include "maptiles.h"
#include "propcalls.h"
#include "matchvars.h"
#include "mapcalls.h"
#include "worldcalls.h"
#include <math.h>
#include "effects.h"
#include "pickuplook.h"
#include "sound.h"
#include "spawn.h"
#include "mapview.h"
#include "gamecalls.h"
#include "weather.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ROOM(count, size) memAlloc(((count) * (size) + 15) & ~15, 1)

int  sub_33EC30(SavedObject *object);
int sub_2F7920(int item), sub_2F7940(int item), sub_2F7790(int item);
int sub_31DAB0(int i), sub_31BA70(int i), sub_33E6C0(int i);
int sub_33DD80(int variant, int item);
typedef struct MapItemStart MapItemStart;       /* mapScript.c: the start of a SavedItem */
int  sub_33C080(MapItemStart *item), sub_33C1C0(MapItemStart *item), sub_33C220(MapItemStart *item);
void sub_33C120(Rec300Def *def, int id, int kind, int section, short numNodes), sub_33C170(StageRec *rec, int kind, int section);
void sub_33E3B0(PickupSetup *setup, SavedItem *item), sub_33EBF0(ChrSet *out, unsigned char *list);
void sub_33F270(KeyedProp *keyed, Prop *user), sub_BDA40(PickupRule *dst, PickupRule *src), sub_9A750(PathNode *a, PathNode *b);
typedef struct SavedScore SavedScore;           /* mapFind.c */
void sub_2FE0F0(SavedScore *saved, Score *out, int own);
void sub_1627A0(int i), sub_25F250(int i), sub_164010(void), sub_338C40(void), sub_338B10(void);
void debugNull();
extern int dword_790948;            /* tile set of the map */
static int dword_75EA94;            /* the highest number of a base, sub_240590; sub_23FB90 goes through that many sections */
typedef struct WeatherSound { int sound; void (*load)(void); } WeatherSound;    /* 8 bytes, by MapHeader.weather: its sound and what loads it (sub_119920 rain, sub_119940 snow) */
extern WeatherSound dword_5196DC[];
extern int dword_7B6780;
extern float flt_519710[];              /* degrees */

int   stageUnk0A(int i), stageUnk0B(int i), stageUnk0C(int i);
void  stageCopyUnk10(StageInfo *dst, int i);
void  sub_338150(int sound);
void *sub_6BF70(void *def, int which);
int   sub_6C090(void *def, int which);
void  sub_180700(int set);
GunDef *sub_BE850(int i);

/* the node an item or a target stands for: those above 8000 lead to another one */
static int sub_23F300(int node)
{
    if (node > 8000)
        node = sub_9CCA0(node)->index;
    return node;
}

/* the weapons that come with the map */
static void sub_23F320(SavedWeapons *weapons)
{
    int i;

    for (i = 0; i < weapons->count; i++) {
        int weapon = weapons->slot[i].weapon;

        if (weapon != -1)
            sub_D7780(weapon, weapon);
    }
}

/* the weapons of one of the sets */
static void sub_23F350(int n)
{
    WeaponSet *set = &WEAPON_SETS[n];
    int i;

    for (i = 0; i < set->count; i++) {
        int weapon = set->slot[i].weapon;

        if (weapon != -1)
            sub_D7780(weapon, weapon);
    }
}

void sub_23F390(void)
{
    MapHeader *header = 0;
    int entry0 = 0, entry1 = 0;
    char *data = (char *)g_mapData + 8;

    while (data < (char *)g_mapData + MAP_FILE_SIZE) {
        MapChunk *chunk = (MapChunk *)data;

        data += sizeof(MapChunk);
        if (chunk->tag == MAP_CHUNK_END)
            break;
        if (chunk->tag == MAP_CHUNK_HEADER) {
            Stage *stage = stageGetCurrent();
            int set;

            header = (MapHeader *)data;
            stage->unk18[1] = stageUnk0C(header->tileSet);
            stage->setB = stageUnk0B(header->tileSet);
            stageCopyUnk10((StageInfo *)&stage->sunDir, header->tileSet);
            if (dword_5196DC[header->weather].load)
                dword_5196DC[header->weather].load();
            if (!(header->flags & 0x20000))
                sub_338150(dword_5196DC[header->weather].sound);
            else
                sub_338150(-1);
            set = header->weaponSet;
            if (byte_7DE455 == 10) {
                if (set >= 12 && set - 12 == 5)
                    sub_23F320(&header->weapons);
                else
                    sub_23F350(set);
            }
            if (header->unk10 > -1)
                stage->setA = header->unk10;
            else
                stage->setA = stageUnk0A(header->tileSet);
            if (off_5149A8[stage->setA].unk04 != -1)
                sub_A5E40(off_5149A8[stage->setA].unk04);
        } else if (chunk->tag == 0xC77672) {
            memcpy(&dword_783A80, data, sizeof(Colours));
        } else if (chunk->tag == 0xC7766B) {
            switch (((SavedEntry *)data)->unk04) {
            case 0:
                entry0 = 1;
                break;
            case 1:
                entry1 = 1;
                break;
            }
        } else if (chunk->tag == MAP_CHUNK_OBJECT) {
            if (((SavedObject *)data)->unk2A > -1)
                sub_6B2D0((Callback *)sub_BE850(word_524F58[((SavedObject *)data)->unk2A].unk08));
        } else if (chunk->tag == MAP_CHUNK_TILES) {
            char *at = data;
            int i, j;

            for (i = 0; i < header->numTiles; i++) {
                SavedTile *tile = (SavedTile *)at;
                int numItems = tile->numItems;

                at += (sub_333700(tile->type) + sub_2FDF50(tile->type)) * 8 + 40;
                for (j = 0; j < numItems; j++) {
                    SavedItem *item = (SavedItem *)at;
                    ItemDef *def = &word_524F58[item->type];
                    void *look = sub_6BF70(&word_524F58[item->type], header->tileSet);

                    if (look)
                        sub_6B2D0(look);
                    else
                        sub_A5E40(sub_6C090(&word_524F58[item->type], header->tileSet));
                    if ((def->category == 8 || def->category == 9 || def->category == 19 || def->category == 20) && item->unk00)
                        sub_A5E40(290);
                    switch (item->type) {
                    case 43:
                        sub_180700(sub_33DDA0(item->type, header->tileSet));
                        break;
                    case 50:
                    case 51:
                    case 52:
                        sub_1B6010(item->unk04);
                        sub_45590(3426);
                        sub_45590(3427);
                        break;
                    case 53:
                    case 54:
                    case 55:
                        sub_1B6010(item->unk08);
                        sub_45590(3426);
                        sub_45590(3427);
                        break;
                    }
                    at += (item->numNodes * 4 + 27) & ~3;
                }
            }
        } else if (chunk->tag == MAP_CHUNK_GROUP_DATA) {
            memcpy(sub_3210C0(), data, chunk->size);
        } else if (chunk->tag == 0xC77674) {
            TileLight lights[100];
            unsigned int size = chunk->size;

            memset(lights, 0, sizeof(lights));
            memcpy(lights, data, size);
            sub_320EA0(lights, size / sizeof(TileLight));
        } else if (chunk->tag == 0xC77675) {
            ItemPos places[500];

            memset(places, 0, sizeof(places));
            memcpy(places, data, chunk->size);
            sub_320FC0(places, chunk->size);
        }
        data += chunk->size;
    }
    if (entry0) {
        switch (header->tileSet) {
        case 0: sub_A5E40(2170); sub_A5E40(2171); break;
        case 1: sub_A5E40(2172); sub_A5E40(2173); break;
        case 2: sub_A5E40(2174); sub_A5E40(2175); break;
        case 3: sub_A5E40(2176); sub_A5E40(2177); break;
        case 4: sub_A5E40(2178); sub_A5E40(2179); break;
        case 5: sub_A5E40(2180); sub_A5E40(2181); break;
        }
    }
    if (entry1) {
        switch (header->tileSet) {
        case 0: sub_A5E40(2182); sub_A5E40(2183); break;
        case 1: sub_A5E40(2184); sub_A5E40(2185); break;
        case 3: sub_A5E40(2188); sub_A5E40(2189); break;
        case 2: sub_A5E40(2186); sub_A5E40(2187); break;
        case 4: sub_A5E40(2190); sub_A5E40(2191); break;
        case 5: sub_A5E40(2192); sub_A5E40(2193); break;
        }
    }
    if (byte_7DE455 == 2) {
        int i;

        for (i = 0; i < 2; i++)
            sub_6B2D0((Callback *)sub_BE860(1, i));
    }
    if (byte_7DE455 == 10)
        sub_1B6030(36);
    if (sub_65250())
        sub_A5E40(229);
    memset(&dword_78CC00, 0, sizeof(dword_78CC00));
    sub_45590(81);
    sub_45590(422);
    sub_45590(423);
    sub_45590(1585);
}

/* two steps: walk from one node to the next, and what is done there */
static void sub_23F970(SavedTarget *target, int from, int *count, RouteStep *steps, int to)
{
    int n = *count;

    steps[n].kind = 1;
    steps[n].node = from;
    steps[n].arg = to;
    n++;
    if (target->unk03 & 1)
        steps[n].kind = 17;
    else
        steps[n].kind = 16;
    steps[n].node = to;
    steps[n].arg = -1;
    n++;
    *count = n;
}

/* fewer than 16 of the starts can be used: more are made round those that are there, in a circle of two metres */
static void sub_23F9D0(LevelSetup *setup, int count, int *list)
{
    int need = 16 - count;
    int used[16];
    int n = 0;
    int i, j;

    if (need <= 0 || count <= 0)
        return;
    for (i = 0; i < count; i++) {
        int start = list[i];

        if (setup->starts[start].nodeId < 9001 && setup->starts[start].nodeId != -2)
            used[n++] = start;
    }
    if (n <= 0)
        return;
    for (i = 0; i < n; i++) {
        int extra = need / n + (i < need % n);
        StartSetup *start = &setup->starts[used[i]];

        if (start) {
            PathNode *node = sub_9CCA0(start->nodeId);

            if (node) {
                for (j = 0; j < extra; j++) {
                    PathNode *added = &g_pathPickupNodes[dword_7B65C0 + j];
                    StartSetup *other = &setup->starts[setup->numStarts + j];
                    Vec3 offset;
                    float angle;

                    added->id = dword_7B65C0 + j + 9001;
                    added->flags = node->flags | 0x800;
                    added->index = node->id;
                    added->heading = node->heading;
                    added->type = 0;
                    angle = flt_519710[j] * 0.017453292f;
                    offset.x = (float)sin(angle) * 2.0f;
                    offset.z = (float)cos(angle) * 2.0f;
                    added->pos.x = node->pos.x + offset.x;
                    added->pos.y = node->pos.y;
                    added->pos.z = node->pos.z + offset.z;
                    other->nodeId = added->id;
                    other->section = start->section;
                    other->flags = start->flags;
                    other->filter = start->filter;
                }
                dword_7B65C0 += extra;
                dword_7B6780 += extra;
                setup->numStarts += extra;
            }
        }
    }
}

/* sees to it that there are 16 starts: for all, for each team, or for both sides in each section.
   NONMATCHING: ebp holds setup, in the original the section and one, 4 bytes more of frame. Differential test
   INCOMPLETE with seeds 1, 77 and 5303 (8 runs at the instruction limit): no difference in 49 to 101 runs, 57% executed */
void sub_23FB90(LevelSetup *setup)
{
    int list[32];
    int count, i, team, section;

    if (byte_7DE455 != 3) {
        if (g_gameFlags & 1) {
            for (team = 0; team < 4; team++) {
                count = 0;
                for (i = 0; i < setup->numStarts; i++) {
                    if (setup->starts[i].flags & (1 << (team + 2)))
                        list[count++] = i;
                }
                if (count < 16)
                    sub_23F9D0(setup, count, list);
            }
        } else if (setup->numStarts < 16) {
            count = 0;
            for (i = 0; i < setup->numStarts; i++) {
                if (setup->starts[i].flags & 3)
                    list[count++] = i;
            }
            sub_23F9D0(setup, count, list);
        }
    } else {
        for (section = 0; section < dword_75EA94; section++) {
            for (team = 0; team < 2; team++) {
                count = 0;
                for (i = 0; i < setup->numStarts; i++) {
                    if (setup->starts[i].section == section + 1
                        && ((team == 0 && (setup->starts[i].flags & 0x80)) || (team == 1 && (setup->starts[i].flags & 0x100))))
                        list[count++] = i;
                }
                if (count < 16)
                    sub_23F9D0(setup, count, list);
            }
        }
    }
}

/* lists where the map has items of the types 10 to 14: their path nodes, and unk08 of the ItemDef */
void sub_23FD10(int *count, int *nodes, int *kinds)
{
    int numTiles = 0;
    char *data = (char *)g_mapData + 8;

    while (data < (char *)g_mapData + MAP_FILE_SIZE) {
        MapChunk *chunk = (MapChunk *)data;

        data += sizeof(MapChunk);
        if (chunk->tag == MAP_CHUNK_END)
            break;
        if (chunk->tag == MAP_CHUNK_HEADER) {
            numTiles = ((MapHeader *)data)->numTiles;
        } else if (chunk->tag == MAP_CHUNK_TILES) {
            char *at = data;
            int i, j;

            for (i = 0; i < numTiles; i++) {
                SavedTile *tile = (SavedTile *)at;
                int numItems = tile->numItems;

                at += (sub_333700(tile->type) + sub_2FDF50(tile->type)) * 8 + 40;
                for (j = 0; j < numItems; j++) {
                    SavedItem *item = (SavedItem *)at;
                    int type = item->type;
                    int kind = word_524F58[type].unk08;
                    int node = item->node[0];     /* above 8000: a node of the map */
                    int index;

                    if (type >= 10 && type <= 14) {
                        index = node;
                        if (node > 8000)
                            index = sub_9CCA0(node)->index;
                        nodes[*count] = index;
                        kinds[*count] = kind;
                        (*count)++;
                    }
                    at += (item->numNodes * 4 + 27) & ~3;
                }
            }
        }
        data += chunk->size;
    }
}

/* the item behind this one in the map file: each has as many nodes as it says */
static __forceinline char *nextItem(SavedItem *item)
{
    return (char *)item + ((item->numNodes * 4 + 27) & ~3);
}

/* counts what the map file holds and allocates the lists for it. The match depends on the order of the includes above (with <math.h> first 4 instructions differ)
   and on how many names are declared in front of sub_33CC90: data and chunk weigh the same for their two stack places, and only that decides between them */
void sub_240590(LevelSetup *setup)
{
    SavedObject *objects[50];
    int numTiles, bases;
    char *data;

    memset(setup, 0, sizeof(LevelSetup));
    data = (char *)g_mapData + 8;
    numTiles = 0;
    bases = 0;
    while (data < (char *)g_mapData + MAP_FILE_SIZE) {
        MapChunk *chunk = (MapChunk *)data;

        data += sizeof(MapChunk);
        if (chunk->tag == MAP_CHUNK_END)
            break;
        if (chunk->tag == MAP_CHUNK_HEADER) {
            numTiles = ((MapHeader *)data)->numTiles;
            setup->numWeather++;
        } else if (chunk->tag == 0xC7766B) {
            setup->numDoors++;
        } else if (chunk->tag == MAP_CHUNK_TILES) {
            char *at = data;
            int i, j;

            for (i = 0; i < numTiles; i++) {
                SavedTile *tile = (SavedTile *)at;
                int numItems = tile->numItems;
                int links = sub_333700(tile->type) + sub_2FDF50(tile->type);
                at += links * 8 + 40;
                for (j = 0; j < numItems; j++) {
                    SavedItem *item = (SavedItem *)at;
                    int (*usable)(SavedItem *, SavedTile *) = (int (*)(SavedItem *, SavedTile *))sub_2F7770(item->type)->unk14;

                    if (usable && !usable(item, tile)) {
                        at = nextItem(item);
                        continue;
                    }
                    switch (item->type) {
                    case 5:
                    case 6:
                        if (byte_7DE455 == 3) {
                            int base = item->unk00;

                            if (base >= 1 && base <= 8) {
                                int recs = base * 2;
                                int old = setup->numRecs;
                                setup->numUnkEC = 2;
                                bases = MAX(base, bases);
                                setup->numRecs = MAX(old, recs);
                            }
                        }
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                        setup->numStarts++;
                        break;
                    case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20:
                    case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 31:
                    case 32: case 33: case 34: case 35: case 36: case 37: case 38: case 39: case 40: case 41: case 42:
                    case 66: case 68: case 77: case 78: case 79:
                        setup->numPickups++;
                        break;
                    case 67:
                        setup->numUnkAC++;
                        break;
                    case 44: case 45: case 46: case 47: case 48: case 49:
                    case 72: case 73: case 74: case 75: case 76:
                        if (word_524F58[item->type].variant[dword_784020].unk00 != -1)
                            setup->numProps++;
                        break;
                    case 50: case 51: case 52: case 53: case 54: case 55:
                        setup->numUnits++;
                        break;
                    case 43:
                        setup->numUnkDC++;
                        break;
                    }
                    at = nextItem(item);
                }
            }
        } else if (chunk->tag == MAP_CHUNK_OBJECT) {
            if (sub_33EC30((SavedObject *)data)) {
                objects[setup->numPatrolRoutes] = (SavedObject *)data;
                setup->numObjectives++;
                setup->numPatrolRoutes++;
            }
        } else if (chunk->tag == MAP_CHUNK_ACTION) {
            setup->numActions++;
        } else if (chunk->tag == 0xC7766E) {
            setup->numEdObjectives++;
            setup->numObjectiveSetups++;
        } else if (chunk->tag == MAP_CHUNK_GROUP) {
            setup->numGroups++;
        } else if (chunk->tag == 0xC77670) {
            setup->numUnk144 = 4;
            setup->unk140 = 2;
        } else if (chunk->tag == 0xC77671) {
            setup->unk148 = 1;
        }
        data += chunk->size;
    }
    if (setup->numWeather > 0)
        setup->weather = ROOM(setup->numWeather, sizeof(WeatherDef));
    if (setup->numProps > 0)
        setup->props = ROOM(setup->numProps, 96);
    if (setup->numUnkAC > 0)
        setup->unkAC = ROOM(setup->numUnkAC, 76);
    if (setup->numPickups > 0)
        setup->pickups = ROOM(setup->numPickups, 88);
    if (setup->numStarts > 0) {
        int more = 16;

        if (byte_7DE455 != 3) {
            if (g_gameFlags & 1)
                more = 64;
        } else
            more = bases * 32;
        more += setup->numStarts;
        setup->starts = memAlloc(more * 32, 1);
        dword_75EA94 = bases;
    }
    if (setup->numUnkEC > 0)
        setup->unkEC = ROOM(setup->numUnkEC, 16);
    if (setup->numRecs)
        setup->recs = ROOM(setup->numRecs, 32);
    if (setup->numUnits > 0)
        setup->units = ROOM(setup->numUnits, 140);
    if (setup->numDoors > 0)
        setup->doors = ROOM(setup->numDoors, 108);
    if (setup->numObjectives > 0)
        setup->objectives = ROOM(setup->numObjectives, 152);
    if (setup->numPatrolRoutes > 0) {
        int i, count, lists;                                    /* lists: the bytes of the lists themselves, the steps lie behind them */
        char *steps;

        for (i = 0, count = 0; i < setup->numPatrolRoutes; i++) {
            if (objects[i]->unk2E == 0)
                count += (unsigned short)objects[i]->numTargets * 2 + 2;
            else
                count += (unsigned short)objects[i]->numTargets * 4 + 2;
        }
        lists = setup->numPatrolRoutes * 8;
        setup->patrolRoutes = memAlloc((count * 32 + lists + 15) & ~15, 1);
        steps = (char *)setup->patrolRoutes + lists;
        for (i = 0; i < setup->numPatrolRoutes; i++) {
            setup->patrolRoutes[i].steps = (RouteStep *)steps;
            if (objects[i]->unk2E == 0)
                steps += (unsigned short)objects[i]->numTargets * 24 + 28;
            else
                steps += (unsigned short)objects[i]->numTargets * 48 + 28;
        }
        setup->numUpdates = 1;
        setup->updates = memAlloc(16, 1);
    }
    if (setup->numUnkDC > 0)
        setup->unkDC = ROOM(setup->numUnkDC, 64);
    if (setup->numGroups > 0)
        setup->groups = ROOM(setup->numGroups, 140);
    if (setup->numEdObjectives > 0)
        setup->edObjectives = ROOM(setup->numEdObjectives, 544);
    if (setup->numActions > 0)
        setup->actions = ROOM(setup->numActions, 180);
    if (setup->numUnk144 > 0 && setup->unk140 > 0) {
        int i;

        setup->goals = ROOM(setup->unk140, 4);
        for (i = 0; i < setup->unk140; i++)
            setup->goals[i] = ROOM(setup->numUnk144, 24);
    }
    if (setup->unk148 > 0)
        setup->unk14C = ROOM(setup->unk148, 24);
    setup->objectiveSetups = memAlloc(2528, 1);
    setup->info = memAlloc(400, 1);
    switch (byte_7DE455) {
    default:
        setup->tick = sub_33CC90;
        break;
    case 10:
        setup->unk10C = sub_33F730;
        setup->tick = sub_33D1B0;
        break;
    case 3:
        setup->tick = sub_33CCA0;
        break;
    }
}

/* sub_240C50 begins here: the records of the level from the chunks of the map file */
typedef struct MapInfo { char text[224]; WeaponSet weapons; } MapInfo;      /* LevelSetup.unk150 */
typedef struct TileBase { short node, link; int type; } TileBase;           /* the first path node and link of a tile */
typedef void (*PlaceFunc)(PathNode *node, float heading, Vec3 *pos);        /* ItemVariant.unk0C */
typedef void (*UpdateFunc)(void);
typedef void (*ObjectiveFunc)(int);

static __inline float intBits(int value)
{
    return *(float *)&value;
}

/* NONMATCHING: 1 instruction, where the steps of an object are made: the copy of the first node (0x241F2F) is stored six instructions later; two fillers.
   A pointer of its own for setup->updates, like the other arrays, is a guess: without it base and index are exchanged in four addresses behind it (0x241EB5, 0x241EBF, 0x241FE6, 0x241FF2).
   1,000 own runs on made-up valid records are the same, 1,609 of 1,621 instructions executed */
void sub_240C50(LevelSetup *setup)
{
    TileBase bases[500];
    int numTiles = 0, nodeBase = 1001, linkBase = 9001;
    WeatherDef *header94;
    Rec300Def *unkEC;
    StageRec *rec;
    StartSetup *start;
    PropSetup *prop;
    PickupSetup *pickup;
    UnitSetup *unit;
    ChrDef *def;
    void (**update)(void);
    DoorSetup *door;
    Setup76 *unkAC;
    EditorGroup *group;
    PatrolRoute *list;
    Setup64 *unkDC;
    MissionGoal **goals;
    EditorAction *action;
    EditorObjective *objective;
    int *score;
    MapInfo *info;
    char *data;
    int i, j;

    sub_240590(setup);
    header94 = setup->weather;
    start = setup->starts;
    unkEC = setup->unkEC;
    pickup = setup->pickups;
    unit = setup->units;
    def = setup->objectives;
    update = setup->updates;
    rec = setup->recs;
    prop = setup->props;
    unkAC = setup->unkAC;
    door = setup->doors;
    list = setup->patrolRoutes;
    unkDC = setup->unkDC;
    group = setup->groups;
    action = setup->actions;
    objective = setup->edObjectives;
    goals = setup->goals;
    score = setup->unk14C;
    info = setup->info;
    if (setup->numObjectives > 0)
        *update = sub_164010;

    data = (char *)g_mapData + 8;
    while (data < (char *)g_mapData + MAP_FILE_SIZE) {
        MapChunk *chunk = (MapChunk *)data;

        data += sizeof(MapChunk);
        if (chunk->tag == MAP_CHUNK_END)
            break;
        if (chunk->tag == MAP_CHUNK_HEADER) {
            MapHeader *header = (MapHeader *)data;

            numTiles = header->numTiles;
            dword_790948 = header->tileSet;
            header94->type = header->weather;
            setup->chrSet = header->weaponSet;
            if (header->weaponSet >= 12 && header->weaponSet - 12 == 5)
                sub_33EBF0((ChrSet *)&info->weapons, (unsigned char *)&header->weapons);
            strcpy(info->text, header->text2);
        } else if (chunk->tag == 0xC7766B) {
            SavedEntry *entry = (SavedEntry *)data;
            void (*place)(int, float, DoorSetup *) = (void (*)(int, float, DoorSetup *))sub_2F7940(sub_2F8020(entry->unk04));
            int model = 0;

            switch (dword_790948) {
            case 0:
            case 1:
                model = entry->unk04 == 1 ? 2184 : 2172;
                break;
            case 2:
                model = entry->unk04 == 1 ? 2186 : 2174;
                break;
            case 3:
                model = entry->unk04 == 1 ? 2188 : 2176;
                break;
            case 4:
                model = entry->unk04 == 1 ? 2190 : 2178;
                break;
            case 5:
                model = entry->unk04 == 1 ? 2192 : 2180;
                break;
            default:
                debugNull(0);
                break;
            }
            door->unk04 = sub_2F7920(70);
            door->model = model;
            door->unk10 = 0;
            door->key = entry->id + 1;
            door->item = 0;
            door->flags = 0;
            if (entry->unk04 == 0) {
                door->flags = 0x400;
                if (entry->unk06 & 1)
                    door->flags |= 2;
                if (entry->unk06 & 4)
                    door->flags |= 0x4000;
                if (entry->unk06 & 8)
                    door->flags |= 0x8000;
                if (byte_7DE455 == 10) {
                    if (entry->unk05 & 1)
                        door->item = (short)word_524F58[29].unk08;
                    else if (entry->unk05 & 2)
                        door->item = (short)word_524F58[30].unk08;
                    else if (entry->unk05 & 4)
                        door->item = (short)word_524F58[31].unk08;
                    else if (entry->unk05 & 8)
                        door->item = (short)word_524F58[32].unk08;
                }
            }
            door->pos.x = entry->x * 6.0f;
            door->pos.y = entry->z * 5.0f;
            door->pos.z = entry->y * 6.0f;
            door->type = (entry->unk04 != 0) + 15;
            door->travel = 0.55f;
            door->holdTime = 0.0f;
            door->speed = 0.0012f;
            door->range = 2.5f;
            door->node = (unsigned short)entry->link[0].unk00;
            door->unk10 = (unsigned short)entry->link[0].unk02;
            if (entry->kind == 11) {
                door->heading = 135.0f;
                door->pos.x += 3.0f;
                door->pos.z += 3.0f;
            } else if (entry->kind == 12) {
                door->heading = 225.0f;
                door->pos.x += 3.0f;
                door->pos.z += 3.0f;
            } else if (entry->kind == 13) {
                door->heading = 315.0f;
                door->pos.x += 3.0f;
                door->pos.z += 3.0f;
            } else if (entry->kind == 14) {
                door->heading = 45.0f;
                door->pos.x += 3.0f;
                door->pos.z += 3.0f;
            } else if (entry->kind & 1) {
                door->pos.x += 3.0f;
                door->heading = 0.0f;
            } else {
                door->pos.z += 3.0f;
                door->heading = 90.0f;
            }
            if (place)
                place(0, entry->kind, door);
            door++;
        } else if (chunk->tag == MAP_CHUNK_TILES) {
            char *at = data;

            for (i = 0; i < numTiles; i++) {
                SavedTile *tile = (SavedTile *)at;
                int numItems = tile->numItems;
                TileNodes *nodes = dword_785000[tile->type];
                int numLinks = *(int *)((PathLink *)&nodes->node[nodes->numNodes] + nodes->numLinks);
                int links;

                bases[i].node = nodeBase;
                bases[i].link = linkBase;
                bases[i].type = tile->type;
                links = sub_333700(tile->type) + sub_2FDF50(tile->type);
                at += links * 8 + 40;
                for (j = 0; j < numItems; j++) {
                    SavedItem *item = (SavedItem *)at;
                    int (*usable)(SavedItem *, SavedTile *) = (int (*)(SavedItem *, SavedTile *))sub_2F7770(item->type)->unk14;
                    int id = word_524F58[item->type].unk08;
                    float heading = (8 - (unsigned short)item->unk10) * 45.0f;
                    int node;

                    if (usable && !usable(item, tile)) {
                        at = nextItem(item);
                        continue;
                    }
                    node = item->node[0];
                    switch (item->type) {
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                        start->filter = sub_2F7920(item->type);
                        start->nodeId = sub_23F300(node);
                        start->section = 0xFF;
                        switch (item->type) {
                        case 0:
                            start->flags = 3;
                            if (!sub_32A650(g_mapData, 1))
                                start->flags |= 4;
                            if (!sub_32A650(g_mapData, 2))
                                start->flags |= 8;
                            if (!sub_32A650(g_mapData, 3))
                                start->flags |= 0x10;
                            if (!sub_32A650(g_mapData, 4))
                                start->flags |= 0x20;
                            break;
                        case 1:
                            start->flags = 7;
                            break;
                        case 2:
                            start->flags = 0xB;
                            break;
                        case 3:
                            start->flags = 0x13;
                            break;
                        case 4:
                            start->flags = 0x23;
                            break;
                        }
                        sub_9CCA0(start->nodeId)->heading = heading;
                        start++;
                        break;
                    case 5:
                    case 6: {
                        int flag = sub_33C080((MapItemStart *)item);
                        int section = item->unk00;

                        start->filter = sub_2F7920(item->type);
                        node = sub_23F300(node);
                        start->nodeId = node;
                        start->flags = flag;
                        if (byte_7DE455 == 3 && section != -1) {
                            start->section = section;
                            sub_9CCA0(node)->heading = heading;
                            if (item->unk04 && !sub_33C1C0((MapItemStart *)item)) {
                                int team = item->type - 5;
                                int number = sub_31DAB0(team);

                                sub_33C120(unkEC, number + 1, item->type, section, 10);
                                unkEC++;
                            }
                            if (!sub_33C220((MapItemStart *)item)) {
                                sub_33C170(rec, item->type, section);
                                rec++;
                            }
                            start++;
                        }
                        break;
                    }
                    case 10:
                    case 11:
                    case 12:
                    case 13:
                    case 14:
                        node = sub_23F300(node);
                        pickup->nodeId = node;
                        sub_9CCA0(node)->flags |= 0x4000;
                        sub_9CCA0(pickup->nodeId)->heading = heading;
                        pickup->filter = sub_2F7920(item->type);
                        pickup->kind = item->unk08 == 1 ? 0x1000 : 0x100;
                        pickup->type = id;
                        if (byte_7DE455 == 10)
                            pickup->unk08[0] = item->unk00;
                        else
                            pickup->unk08[0] = item->unk04;
                        pickup->set = -2;
                        sub_BDA40((PickupRule *)&pickup->unk1C[6], sub_BDA30(0));
                        pickup++;
                        break;
                    case 15: case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24:
                    case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 32: case 33: case 34:
                    case 35: case 36: case 37: case 38: case 39: case 40: case 41: case 42: case 66: case 68:
                    case 77: case 78: case 79:
                        pickup->filter = sub_2F7920(item->type);
                        pickup->set = -2;
                        if (byte_7DE455 == 10)
                            sub_BDA40((PickupRule *)&pickup->unk1C[6], sub_BDA30(0));
                        else
                            sub_BDA40((PickupRule *)&pickup->unk1C[6], sub_BDA30(1));
                        pickup->type = id;
                        pickup->unk08[0] = 0;
                        sub_33E3B0(pickup, item);
                        switch (item->type) {
                        case 15:
                        case 16:
                            pickup->kind = 0x20;
                            pickup->unk08[0] = item->type - 14;
                            break;
                        case 68:
                            pickup->kind = 0x20;
                            pickup->unk08[0] = 0;
                            break;
                        case 17: case 18: case 19: case 20: case 21: case 22: {
                            int flag = 0;
                            float seconds = item->unk00 ? 0.00001f : (float)(unsigned int)item->unk04;

                            if (item->unk00 && byte_7DE455 != 10 && (byte_7DE455 != 3 || item->variant == -1))
                                flag = 1;
                            pickup->set = -1;
                            pickup->kind = flag ? 0x800 : 2;
                            pickup->seconds = seconds;
                            break;
                        }
                        case 23: case 24: case 25: case 26: case 27: case 28: {
                            float seconds = item->unk00 ? 0.00001f : (float)(unsigned int)item->unk04;

                            pickup->set = -1;
                            pickup->kind = 0x40;
                            pickup->seconds = seconds;
                            break;
                        }
                        case 33:
                            pickup->kind = 1;
                            pickup->unk08[0] = 5;
                            break;
                        case 39: case 40: case 41: case 42: {
                            float seconds = item->unk00 ? 0.00001f : (float)(unsigned int)item->unk04;

                            pickup->kind = 0x80;
                            pickup->seconds = seconds;
                            break;
                        }
                        case 35:
                        case 36: {
                            float seconds = item->unk00 ? 0.00001f : (float)(unsigned int)item->unk04;

                            pickup->kind = 8;
                            pickup->seconds = seconds;
                            break;
                        }
                        case 37:
                        case 38: {
                            float seconds = item->unk00 ? 0.00001f : (float)(unsigned int)item->unk04;

                            pickup->kind = 0x10;
                            pickup->seconds = seconds;
                            pickup->type = sub_BDA80(sub_2F7790(item->type));
                            break;
                        }
                        case 29: case 30: case 31: case 32: case 66: case 77: case 78: case 79:
                            pickup->kind = 0x200;
                            break;
                        }
                        pickup->nodeId = sub_23F300(node);
                        pickup++;
                        break;
                    case 44: case 45: case 46: case 47: case 48: case 49:
                    case 72: case 73: case 74: case 75: case 76: {
                        PathNode *place = sub_9CCA0(node);
                        PlaceFunc func = (PlaceFunc)sub_2F7940(item->type);

                        if (func)
                            func(place, heading, &prop->pos);
                        else {
                            prop->pos.x = place->pos.x;
                            prop->pos.y = place->pos.y;
                            prop->pos.z = place->pos.z;
                        }
                        switch (item->type) {
                        case 72:
                            heading += 90.0f;
                            break;
                        case 44:
                            heading -= 90.0f;
                            break;
                        }
                        prop->pos.y += 0.01f;
                        prop->flags = sub_2F7920(item->type);
                        prop->model = sub_2F7790(item->type);
                        prop->rot.y = heading;
                        prop->rot.x = 0.0f;
                        prop->rot.z = 0.0f;
                        prop->node = 0;
                        if (item->variant >= 0)
                            prop->unk00 = item->variant + 1;
                        else
                            prop->unk00 = -1;
                        prop->anim = -1;
                        prop->bodyKind = -1;
                        prop++;
                        break;
                    }
                    case 67: {
                        PathNode *place = sub_9CCA0(node);
                        unsigned int high = ((unsigned int)item->unk00 >> 4) & 15, low = item->unk00 & 15;
                        float first = (float)(unsigned int)item->unk04;
                        int kind = (unsigned short)item->unk0A & 15;
                        float second = item->unk08;
                        int flags = ((unsigned short)item->unk0A & 0xF0 ? 0x8000 : 0) | (low ? 0x20000 : 0) | (high ? 0x10000 : 0);

                        unkAC->node = sub_23F300(node);
                        unkAC->unk00[1] = sub_2F7920(item->type);
                        unkAC->model = sub_2F7790(item->type);
                        unkAC->pos.x = place->pos.x;
                        unkAC->pos.y = place->pos.y;
                        unkAC->pos.z = place->pos.z;
                        unkAC->pos.y += 0.01f;
                        unkAC->rot.x = 0.0f;
                        unkAC->rot.y = heading;
                        unkAC->rot.z = 0.0f;
                        unkAC->unk2C = (void (*)())sub_33F270;
                        if (item->variant >= 0)
                            unkAC->unk00[0] = item->variant + 1;
                        else
                            unkAC->unk00[0] = -1;
                        unkAC->unk30 = 4.0f;
                        unkAC->unk24 = kind;
                        unkAC->unk3C = high ? first : unkAC->unk3C;
                        unkAC->unk40 = low ? second : unkAC->unk40;
                        unkAC->unk28 = flags | 2;
                        unkAC->unk48 = -1;
                        unkAC++;
                        break;
                    }
                    case 50: case 51: case 52: case 53: case 54: case 55: {
                        float yaw = 3.40282347e+38f;
                        PathNode *place = sub_9CCA0(node);
                        PathNode *other = sub_9CCA0(place->index);

                        memset(unit, 0, sizeof(UnitSetup));
                        if (item->variant >= 0)
                            unit->name = item->variant + 1;
                        else
                            unit->name = -1;
                        unit->unk04[1] = sub_2F7920(item->type);
                        unit->model = sub_2F7790(item->type);
                        unit->flags = item->type != 53 ? 0x40 : 4;
                        switch (item->type) {
                        case 53:
                            sub_9A750(place, other);
                            unit->kind = sub_33DD80(dword_790948, item->type);
                            yaw = -5.0f;
                            break;
                        case 54:
                        case 55:
                            place->pos.x = other->pos.x;
                            place->pos.y = other->pos.y;
                            place->pos.z = other->pos.z;
                            unit->kind = sub_33DD80(dword_790948, item->type);
                            yaw = 25.0f;
                            break;
                        case 50:
                        case 51:
                        case 52:
                            sub_9A750(place, other);
                            unit->flags |= 0x10000;
                            unit->yaw = -5.0f;
                            unit->kind = sub_33DD80(dword_790948, item->type);
                            break;
                        }
                        unit->health = sub_242C00(unit->kind)->health[byte_7DE457];
                        unit->unk20 = -1;
                        unit->rounds = 3;
                        unit->nodeId = node;
                        place->heading = heading;
                        unit->nearest = 1.0f;
                        unit->reach = 20.0f;
                        unit->minYaw = -35.0f;
                        unit->maxYaw = 45.0f;
                        unit->yaw = yaw;
                        unit->pitch = 3.40282347e+38f;
                        switch (item->type) {
                        case 53:
                        case 54:
                        case 55:
                            unit->minPitch = intBits(item->unk04) * -180.0f;
                            unit->maxPitch = intBits(item->unk04) * 180.0f;
                            unit->unk48 = intBits(item->unk00) * 2.0f;
                            unit->flags = (unsigned short)item->unk0A;
                            unit->weapon = item->unk08;
                            floatRangeWiden(&unit->minPitch, &unit->maxPitch);
                            if ((unit->flags & 4) && item->type == 55)
                                unit->flags = (unit->flags & ~4) | 0x402;
                            switch (byte_7DE455) {
                            case 3:
                                unit->team = item->unk0C & 15;
                                unit->flags |= 0x200;
                                break;
                            case 1:
                            case 2:
                            case 6:
                            case 9:
                                unit->team = item->unk0C >> 4;
                                unit->flags |= 0x200;
                                break;
                            }
                            break;
                        case 50:
                        case 51:
                        case 52:
                            unit->minPitch = intBits(item->unk00) * -180.0f;
                            unit->maxPitch = intBits(item->unk00) * 180.0f;
                            unit->unk48 = 12.0f;
                            unit->weapon = item->unk04;
                            break;
                        }
                        if (unit->minPitch < -180.0f)
                            unit->minPitch = -180.0f;
                        if (unit->maxPitch > 180.0f)
                            unit->maxPitch = 180.0f;
                        unit->unk50 = 45.0f;
                        unit->unk4C = 30.0f;
                        unit++;
                        break;
                    }
                    case 43: {
                        PathNode *place = sub_9CCA0(node);
                        PlaceFunc func = (PlaceFunc)sub_2F7940(item->type);

                        func(place, heading, &unkDC->pos);
                        unkDC->name = -1;
                        unkDC->unk04 = sub_2F7920(item->type);
                        unkDC->model = sub_2F7790(item->type);
                        unkDC->rot.x = 0.0f;
                        unkDC->rot.y = heading;
                        unkDC->rot.z = 0.0f;
                        unkDC->unk24[0] = sub_33DDA0(item->type, dword_790948);
                        unkDC->unk24[1] = 0;
                        unkDC->unk24[2] = 1;
                        unkDC->unk24[3] = -1;
                        unkDC++;
                        break;
                    }
                    }
                    at = nextItem(item);
                }
                linkBase += numLinks;
                nodeBase += nodes->numNodes;
            }
        } else if (chunk->tag == MAP_CHUNK_OBJECT) {
            SavedObject *object = (SavedObject *)data;
            SavedTarget *target;
            int n, node;

            if (!sub_33EC30(object)) {
                data += chunk->size;
                continue;
            }
            if (object->numTargets == 0) {
                if (sub_31D2F0(object->kind)) {
                    setup->numObjectives--;
                    setup->numPatrolRoutes--;
                }
                list++;
                data += chunk->size;
                continue;
            }
            if (object->numTargets == 1) {
                target = object->target;
                node = sub_23F300((unsigned short)target->node);
                list->steps[0].kind = 0;
                list->steps[0].node = node;
                list->steps[0].arg = -1;
                list->steps[1].kind = 4;
                list->steps[1].node = node;
                list->steps[1].arg = -1;
                n = 2;
                if (target->unk03 & 1) {
                    list->steps[2].kind = 4;
                    list->steps[2].node = node;
                    list->steps[2].arg = -1;
                    n = 3;
                }
                list->steps[n].kind = 12;
                list->steps[n].node = -1;
                list->steps[n].arg = -1;
                n++;
                sub_9CCA0((unsigned short)target->node)->heading = (8 - object->direction) * 45.0f;
            } else {
                int from, next, k;

                target = object->target;
                from = sub_23F300((unsigned short)target->node);
                list->steps[0].kind = 0;
                list->steps[0].node = from;
                list->steps[0].arg = -1;
                n = 1;
                if (object->unk2E == 0) {
                    int first = from;

                    for (k = 0; k < (unsigned short)object->numTargets - 1; k++) {
                        next = sub_23F300((unsigned short)object->target[k + 1].node);
                        sub_23F970(&object->target[k + 1], from, &n, list->steps, next);
                        from = next;
                    }
                    sub_23F970(target, from, &n, list->steps, first);
                } else {
                    for (k = 0; k < (unsigned short)object->numTargets - 1; k++) {
                        next = sub_23F300((unsigned short)object->target[k + 1].node);
                        sub_23F970(&object->target[k + 1], from, &n, list->steps, next);
                        from = next;
                    }
                    for (k = (unsigned short)object->numTargets - 1; k > 0; k--) {
                        next = sub_23F300((unsigned short)object->target[k - 1].node);
                        sub_23F970(&object->target[k - 1], from, &n, list->steps, next);
                        from = next;
                    }
                }
                list->steps[n].kind = 12;
                list->steps[n].node = -1;
                list->steps[n].arg = -1;
                n++;
            }
            list->count = n;
            if (n) {
                def->unk0C = sub_2F7920((unsigned short)object->unk24 + 56);
                def->unk88 = -1;
                def->node = sub_23F300((unsigned short)target->node);
                def->unk16 = object->unk24;
                def->unk14 = -1;
                def->unk18 = sub_33E6C0(object->unk26) > 0 ? object->unk26 : -1;
                def->unk1A = -1;
                if (setup->chrSet == -1 ? sub_D6D00(info->weapons.slot[def->unk16].weapon)
                                        : sub_D6D00(WEAPON_SETS[setup->chrSet].slot[def->unk16].weapon)) {
                    def->flagsLow = 0x10000000;
                    def->flagsHigh = 1;
                } else {
                    def->flagsLow = 0x11000000;
                    def->flagsHigh = 0;
                }
                def->unk14 = object->unk2A > -1 ? word_524F58[object->unk2A].unk08 : -1;
                def->arg[0] = 0;
                def->cancel = 0;
                def->flags = (object->unk28 ? 0 : 0x2000000) | 0x10000;
                def->flags58 = 0;
                def->team = sub_31DA80() + object->index + 1;
                if (object->kind != 2 && object->kind != 4 && object->kind != 3) {
                    def->maxAlive = 1;
                    def->maxMade = 1;
                    def->delay = 0.0f;
                    def->handler = sub_1627A0;
                } else {
                    def->maxAlive = 1;
                    def->maxMade = object->unk38;
                    def->delay = (float)object->unk3C;
                    if (object->kind == 2) {
                        def->flagsLow = 0x10000008;
                        def->flagsHigh = 0;
                    } else if ((setup->chrSet == -1 && sub_D6D00(info->weapons.slot[def->unk16].weapon))
                               || (setup->chrSet != -1 && sub_D6D00(WEAPON_SETS[setup->chrSet].slot[def->unk16].weapon))) {
                        def->flagsLow = 0x10000000;
                        def->flagsHigh = 1;
                    } else {
                        def->flagsLow = 0x11000000;
                        def->flagsHigh = 0;
                    }
                    def->handler = sub_25F250;
                }
                if ((unsigned short)object->numTargets > 1) {
                    def->patrolRoute = list - setup->patrolRoutes;
                } else {
                    def->patrolRoute = -2;
                    sub_9CCA0(def->node)->heading = (8 - object->direction) * 45.0f;
                }
                def->target = (unsigned char)object->unk31;
                def->findTarget = 0;
                if (object->unk40 == 0)
                    def->alarms = 0;
                else
                    def->alarms = (unsigned short)object->unk40;
                def->unk4E = sub_31BA70((unsigned char)object->unk30);
                def->anim94 = -1;
                def->anim48 = -1;
                def++;
            }
            list++;
        } else if (chunk->tag == MAP_CHUNK_ACTION) {
            *action++ = *(EditorAction *)data;
        } else if (chunk->tag == 0xC7766E) {
            *objective++ = *(EditorObjective *)data;
        } else if (chunk->tag == MAP_CHUNK_GROUP) {
            *group++ = *(EditorGroup *)data;
        } else if (chunk->tag == 0xC77670) {
            unsigned char *bits = (unsigned char *)data;

            for (i = 0; i < 2; i++)
                for (j = 0; j < 4; j++) {
                    sub_31DD10(&goals[i][j].reached, bits[i * 4 + j]);
                    goals[i][j].reached = 0;
                }
        } else if (chunk->tag == 0xC77671) {
            sub_2FE0F0((SavedScore *)data, (Score *)score, 0);
        }
        data += chunk->size;
    }
    sub_23FB90(setup);
    for (i = 0; i < setup->numObjectives; i++)
        for (j = 0; j < setup->patrolRoutes[i].count && j < 10; j++)
            ;
    sub_338C40();
    sub_338B10();
}
