/* Built-in maps: their names and the names of everything on them come from the localised text. */
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "mapFile.h"
#include "text.h"
#include "system.h"
#include "loadList.h"
#include "sound.h"
#include "game.h"
#include "maptiles.h"
#include "mapcalls.h"
#include "worldcalls.h"

extern MenuDef off_52EC78[1];

typedef struct TextSetter { int unk00; void (*set)(char *map, int *text); } TextSetter;

extern BuiltInMap dword_52EBB0[8];
extern TextSetter dword_52EB98[3];
extern CsPak dword_52EC88[6];
extern int   dword_765E3C;              /* built-in map in use, -1 = none */
extern int   dword_765E4C;

void  debugNull();
int   groupMaxEntries(EditorGroup *group);
int   groupKindSize(int kind, int count);
int   stageUnk04(int tileSet);
void  sub_6B360(void);

/* copies the next text */
static __inline void setText(char *dst, int size, int *text)
{
    char *src = sub_3D7B0(*text);

    memset(dst, 0, size);
    strncpy(dst, src, size - 1);
    ++*text;
}

void sub_3377C0(int i) { dword_765E3C = i; }

BuiltInMap *sub_3377D0(int i) { return &dword_52EBB0[i]; }

/* printed something of the map file once */
void sub_3377E0(void)
{
    sub_32A5B0(g_mapData, MAP_CHUNK_HEADER);
    debugNull();
    debugNull();
    debugNull();
}

/* prints every action and its group; the prints are gone */
void sub_337810(void)
{
    int i, k;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];
        debugNull();
        if (action->group != -1) {
            EditorGroup *group = &dword_7844A8->groups[action->group];
            debugNull();
            if (group->kind == 7 || group->kind == 9 || group->kind == 14) {
                for (k = 0; k < group->count; k++) {
                    sub_321480(group, k);
                    debugNull();
                }
            }
        }
    }
}

void sub_3378C0(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numObjects; i++)
        debugNull();
}

/* mode 1: copy the groups out of the map file; 2: put their names back */
static int sub_3378F0(char *map, EditorGroup *groups, int mode)
{
    int count = 0;
    char *p = map + 8;
    char *end = map + sub_32A5B0(map, MAP_CHUNK_HEADER)->size;

    while (p < end) {
        MapChunk *chunk = (MapChunk *)p;
        p += sizeof(MapChunk);
        if (chunk->tag == MAP_CHUNK_GROUP) {
            if (mode & 1)
                groups[count] = *(EditorGroup *)p;
            if (mode & 2)
                strncpy(p, (char *)&groups[count], 32);
            count++;
        }
        p += chunk->size;
    }
    return count;
}

/* the same for the actions, which have two texts */
static int sub_3379A0(char *map, EditorAction *actions, int mode)
{
    int count = 0;
    char *p = map + 8;
    char *end = map + sub_32A5B0(map, MAP_CHUNK_HEADER)->size;

    while (p < end) {
        MapChunk *chunk = (MapChunk *)p;
        p += sizeof(MapChunk);
        if (chunk->tag == MAP_CHUNK_ACTION) {
            if (mode & 2) {
                strncpy(p + 0x20, (char *)&actions[count] + 0x20, 64);
                strncpy(p + 0x60, (char *)&actions[count] + 0x60, 64);
            }
            if (mode & 1)
                actions[count] = *(EditorAction *)p;
            count++;
        }
        p += chunk->size;
    }
    return count;
}

/* name, description and briefing of the map */
void sub_337A50(char *map, int *text)
{
    MapHeader *header = sub_32A5B0(g_mapData, MAP_CHUNK_HEADER);

    setText((char *)header + 0x62, 32, text);
    strcpy(byte_783F00, (char *)header + 0x62);
    setText((char *)header + 0x82, 224, text);
    strcpy(byte_783E00, (char *)header + 0x82);
    setText((char *)header + 0x162, 224, text);
    strcpy(byte_783CE0, (char *)header + 0x162);
}

static void sub_337B50(char *map)
{
    char *p = map + 8;
    char *end = map + sub_32A5B0(map, MAP_CHUNK_HEADER)->size;

    while (p < end) {
        MapChunk *chunk = (MapChunk *)p;
        p += sizeof(MapChunk);
        if (chunk->tag == MAP_CHUNK_GROUP_DATA)
            memcpy(p, sub_3210C0(), chunk->size);
        p += chunk->size;
    }
}

/* texts of the actions and their groups */
void sub_337BD0(char *map, int *text)
{
    EditorGroup groups[100];
    EditorAction actions[130];
    int numActions, i, k;

    numActions = sub_3379A0(map, actions, 1);
    sub_3378F0(map, groups, 1);
    for (i = 0; i < numActions; i++) {
        EditorAction *action = &actions[i];
        setText((char *)action + 0x20, 64, text);
        _snprintf((char *)action + 0x60, 63, "%s %s", sub_3D7B0(2919), (char *)action + 0x20);
        if (action->group != -1) {
            EditorGroup *group = &groups[action->group];
            setText((char *)group, 32, text);
            if (group->kind == 7 || group->kind == 9 || group->kind == 14) {
                for (k = 0; k < group->count; k++) {
                    setText(sub_321480(group, k), 64, text);
                }
            }
        }
    }
    sub_3379A0(map, actions, 2);
    sub_3378F0(map, groups, 2);
    sub_337B50(map);
}

/* names of the objects, in the editor and in the map file */
void sub_337D80(char *map, int *text)
{
    int first = *text;
    char *p = map + 8;
    int i;

    if (dword_79094C == EDITOR_LEVEL) {
        for (i = 0; i < dword_7844A8->numObjects; i++) {
            setText((char *)&dword_7844A8->objects[i], 32, text);
        }
    }
    *text = first;
    while (p < map + MAP_FILE_SIZE) {
        MapChunk *chunk = (MapChunk *)p;
        p += sizeof(MapChunk);
        if (chunk->tag == MAP_CHUNK_OBJECT) {
            setText(p, 32, text);
        }
        p += chunk->size;
    }
}

void sub_337E80(int i)
{
    int text = dword_52EBB0[i].firstText + 1;
    int k;

    for (k = 0; k < 3; k++)
        dword_52EB98[k].set(g_mapData, &text);
    dword_765E3C = -1;
}

/* a list of ten texts */
void sub_337ED0(Menu *menu)
{
    int i;

    sub_75B70(0x8800, 0, 55.0f, 0, 0);
    menu->title = sub_3D7B0(2484);
    menu->unk218 = 5;
    sub_71B10(1, 0.0f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_784A0(2.0f);
    for (i = 0; i < 10; i++)
        sub_79D60(sub_3D7B0(dword_52EBB0[i].name), i, 0x800, 0.0f, sub_361710, 0);
    sub_781A0();
    sub_75E70();
    sub_77320(dword_7BB1E8, menuTop());
}

void sub_338020(void)
{
    sub_79B70(dword_7842A8, off_52EC78);
}

/* removes the text of the first group that has no texts of its own */
void sub_338040(void)
{
    EditorGroup *first = 0;
    char *data = sub_3210C0();
    int offset = 0;
    int i;

    for (i = 0; i < dword_7844A8->numGroups; i++) {
        EditorGroup *group = &dword_7844A8->groups[i];
        if (!groupKindGet(group->kind)->unk48) {
            if (!first || group->index < first->index) {
                first = group;
                offset = group->index;
            }
            group->index -= groupMaxEntries(group);
        }
    }
    memcpy(data, data + offset, groupKindSize(first->kind, groupCountEntries(first->kind)));
}

/* preload the models of the tile sets */
void sub_338110(void)
{
    int i, k;

    for (i = 0; i < 6; i++) {
        int model = stageUnk04(i);
        if (i < 1)
            for (k = 0; k < 29; k++)
                sub_A5E40(model + k);
    }
}

void sub_338150(int sound)
{
    sub_45590(sound);
    dword_765E4C = sound;
}

char *sub_338170(int tileSet) { return dword_52EC88[tileSet].name; }

void sub_338180(int tileSet, int a) { sub_61E90(dword_52EC88[tileSet].id, a); }

void sub_3381A0(void)
{
    sub_6B360();
    sub_616D0(1, dword_52EC88, 6);
    sub_61720(0, dword_52EC88);
}

static __inline int roomFlag25(int flags)
{
    if (flags & 0x2000000)
        return 1;
    return 0;
}

int sub_3381D0(Player *player)
{
    int room = player->unkF54 - 1;

    return !roomFlag25(sub_83970(room));
}

int sub_338200(int *a) { return a[1] == 8; }
