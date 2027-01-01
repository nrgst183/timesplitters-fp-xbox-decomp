/* the script of a mission made with the map maker: its conditions and results become records with a function each, which run during the game */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "actors.h"
#include "editor.h"
#include "game.h"
#include "level.h"
#include "weapons.h"
#include "../m/mapFile.h"
#include "rooms.h"
#include "roominfo.h"
#include "sections.h"
#include "pickuplook.h"
#include "propparts.h"
#include "preview.h"
#include "storage.h"
#include "cpu.h"
#include "physics.h"
#include "effects.h"
#include "profile.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "text.h"
#include "scenes.h"
#include "net.h"
#include "hits.h"
#include "panels.h"
#include "propcalls.h"
#include "matchvars.h"
#include "chrcalls.h"
#include "gamecalls.h"
#include "mapcalls.h"
#include "worldcalls.h"


void sub_2FE8C0(short *px, short *py, TileShape *shape, int dir);
void sub_6AFB0(Prop *prop, PropSetup *setup);
void tileShapeCopy(TileShape *out, TileShape *shape);
SavedTile *sub_32A770(SavedTile *which, void *map, int z);

typedef struct ScriptCondition { int unk00; ScriptState s; } ScriptCondition;
ASSERT_SIZE(ScriptCondition, 40);

/* an item of the map that belongs to a section (guess) */
typedef struct MapItemStart { int section; int unk04[2]; short unk0C; short kind; } MapItemStart;

/* a counter or a clock */
typedef struct ScriptCount {
    int   group;                /* 0x00 */
    int   value;                /* 0x04 */
    int   flags;                /* 0x08 2: runs, 4: shown, 8 */
    EditorGroup *def;           /* 0x0C */
} ScriptCount;

typedef struct ScriptText {
    int   unk00;                /* 0x00 5 */
    char  text[128];            /* 0x04 */
    int   number;               /* 0x84 of the objective */
    int   group;                /* 0x88 */
} ScriptText;
ASSERT_SIZE(ScriptText, 140);

/* an objective of the mission while it runs: its conditions and results by number of their EditorAction, 606 bytes */
typedef struct ScriptObjective {
    short numConditions;        /* 0x000 */
    short conditions[50];       /* 0x002 */
    short joins[50];            /* 0x066 0 and, 1 and not, 2 or, 3 or not: that of the first joins them all */
    short states[50];           /* 0x0CA of the conditions, 5 at first */
    short numResults;           /* 0x12E */
    short results[50];          /* 0x130 */
    short unk194[50];           /* 0x194 EditorObjective.unk154 */
    char  pad1F8[100];
    unsigned char flags;        /* 0x25C 1: its results are to be carried out */
} ScriptObjective;
ASSERT_SIZE(ScriptObjective, 606);

typedef struct MapScript {
    ScriptObjective *objectives;
    int   objectiveStates[30];  /* 0x04 5 at first */
    int   numObjectives;        /* 0x7C */
    int   numConditions;        /* 0x80 */
    ScriptCondition *conditions;
    int   numResults;           /* 0x88 */
    ScriptState *results;
    int   unk90;                /* 0x90 LevelSetup.unk150 */
    int   numCounters;          /* 0x94 */
    ScriptCount *counters;
    int   numClocks;            /* 0x9C */
    ScriptCount *clocks;
    int   unkA4;                /* 0xA4 a number that conditions compare */
    int   unkA8;
    int   numAreas;             /* 0xAC */
    ScriptArea *areas;
    ScriptText texts[45];       /* 0xB4 the length is what fits */
    int   numTexts;             /* 0x1950 */
    int   unk1954;
} MapScript;
ASSERT_OFFSET(MapScript, texts, 0xB4);
ASSERT_OFFSET(MapScript, numTexts, 0x1950);

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ROUND16(n) (((n) + 15) & ~15)

static MapScript *dword_765E44;
/* the other things that a goal can ask for */
extern struct { int (*reached)(int users, int player); int unk04; } off_52EE0C[3];
int  sub_31DC50(int type), sub_31DC90(int type);
static int sub_33F870(LevelSetup *level, int section, EditorAction **list);
extern ScriptTargets **dword_7789F8;        /* by section */
/* what starts a condition and a result, by EditorAction.type */
extern struct { void (*condition)(EditorAction *action, LevelSetup *level); void (*result)(EditorAction *action, LevelSetup *level); } off_52ED28[];
/* adds the places to go to for a kind of condition */
typedef int (*TargetFn)(ScriptTarget *target, int *nodes, Vec3 *points, Prop **props, int n);
typedef struct TargetKind { int verb; TargetFn fn; int (*wanted)(EditorAction *action); } TargetKind;
extern TargetKind unk_52EDA8[8];

void sub_338210(LevelSetup *level);
void sub_322060(LevelSetup *level);
unsigned int lightColourGet(int colour);
TileLight *groupTileLight(EditorGroup *group, int i);


void sub_163780(int team);
void sub_227850(int a, int b, int c, int d, int e);
static int sub_338570(int type, int kind);
int  objectiveEndsWith(EditorAction *action, EditorAction *actions, EditorObjective *objective);
int  objectiveStartsWith(EditorAction *action, EditorAction *actions, ObjectiveConditions *conditions);
void sub_227620(int objective);
void sub_3385D0(char *text);
int  sub_6CF90(int kind);
/* tests of a prop by its kind */
extern struct { int kind; int (*test)(Prop *prop); } dword_52ED18[2];

/* breaks a text into lines: a new line stands for the last space before the end of a line, or goes into a word that is too long.
   Up to 1140 wide a line has 380, a longer text is cut into three.
   How often done = 1 stands in the source shows only in the stack places of done and n: once behind all of the first loop's arms 27 instructions differ in them */
void sub_3385D0(char *text)
{
    char line[256];
    int width = 380, i, done;
    unsigned int n;
    float all;

    memset(line, 0, sizeof(line));
    textSetFont(sub_1CDAE0() <= 2 ? 3 : 18);
    all = textWidth(text);
    if (all > 1140.0f)
        width = (int)(all * (1.0f / 3.0f));
    if (strchr(text, '\n')) {
        for (i = 0; i < 128; i++)
            if (text[i] == '\n')
                text[i] = ' ';
    }
    if (textWidth(text) >= (float)width) {
        done = 0;
        for (n = 1; n <= strlen(text) && !done; n++) {
            strncpy(line, text, n);
            if (textWidth(line) >= (float)width) {
                if (line[n - 1] == ' ') {
                    text[n - 1] = '\n';
                    done = 1;
                } else {
                    char *space = &text[n - 1];

                    while (space > text && *space != ' ')
                        space--;
                    if (space == text) {
                        memset(line, 0, sizeof(line));
                        strncpy(line, text, n - 1);
                        strcat(line, "\n");
                        strcat(line, &text[n - 1]);
                        *(int *)text = 0;
                        strcpy(text, line);
                    } else {
                        *space = '\n';
                    }
                    done = 1;
                }
            } else {
                memset(line, 0, sizeof(line));
            }
        }
    }
    if (strrchr(text, '\n')) {
        while (textWidth(strrchr(text, '\n')) >= (float)width) {
            char *last;

            done = 0;
            memset(line, 0, sizeof(line));
            last = strrchr(text, '\n') + 1;
            for (n = 1; n <= strlen(last) && !done; n++) {
                strncpy(line, last, n);
                if (textWidth(line) >= (float)width) {
                    char *space = &last[n - 1];

                    if (*space == ' ') {
                        *space = '\n';
                    } else {
                        while (space > last && *space != ' ')
                            space--;
                        if (space == last) {
                            memset(line, 0, sizeof(line));
                            strncpy(line, last, n - 1);
                            strcat(line, "\n");
                            strcat(line, &last[n - 1]);
                            strcpy(last, line);
                        } else {
                            *space = '\n';
                        }
                    }
                    done = 1;
                } else {
                    memset(line, 0, sizeof(line));
                }
            }
        }
    }
}

ScriptState *sub_3383A0(int action)
{
    int i;

    for (i = 0; i < dword_765E44->numConditions; i++)
        if (dword_765E44->conditions[i].s.action == action)
            return &dword_765E44->conditions[i].s;
    return 0;
}

int sub_3383E0(void)
{
    return S32(dword_765E44, 0x90);
}

/* room for the script of a map */
void sub_338210(LevelSetup *level)
{
    int conditions = 0, results = 0, counters = 0, clocks = 0, areas = 0;
    int i;

    for (i = 0; i < level->numActions; i++) {
        if (level->actions[i].category == 1)
            conditions++;
        else if (level->actions[i].category == 2)
            results++;
    }
    for (i = 0; i < level->numGroups; i++) {
        switch (level->groups[i].kind) {
        case 3:
            areas++;
            break;
        case 4:
            clocks++;
            break;
        case 5:
            counters++;
            break;
        }
    }
    dword_765E44 = memAlloc(ROUND16(sizeof(MapScript)), 1);
    if (level->numObjectiveSetups > 0)
        dword_765E44->objectives = memAlloc(ROUND16(level->numObjectiveSetups * sizeof(ScriptObjective)), 1);
    if (conditions > 0)
        dword_765E44->conditions = memAlloc(ROUND16(conditions * sizeof(ScriptCondition)), 1);
    if (results > 0)
        dword_765E44->results = memAlloc(ROUND16(results * sizeof(ScriptState)), 1);
    if (counters > 0)
        dword_765E44->counters = memAlloc(ROUND16(counters * sizeof(ScriptCount)), 1);
    if (clocks > 0)
        dword_765E44->clocks = memAlloc(ROUND16(clocks * sizeof(ScriptCount)), 1);
    if (areas > 0)
        dword_765E44->areas = memAlloc(ROUND16(areas * sizeof(ScriptArea)), 1);
}

int sub_3383F0(void) { return dword_765E44->unkA4; }

int sub_338400(void) { return dword_765E44->unkA8; }

/* the counters and the clocks that are shown: their names and numbers */
void sub_338410(int *numCounters, int *numClocks, char (*clockNames)[32], char (*counterNames)[32], int *times, int *points)
{
    MapScript *script = dword_765E44;
    int i;

    for (i = 0; i < script->numCounters; i++) {
        if (script->counters[i].flags & 4) {
            strcpy(counterNames[*numCounters], script->counters[i].def->name);
            points[*numCounters] = script->counters[i].value;
            (*numCounters)++;
        }
    }
    for (i = 0; i < script->numClocks; i++) {
        if (script->clocks[i].flags & 4) {
            strcpy(clockNames[*numClocks], script->clocks[i].def->name);
            times[*numClocks] = script->clocks[i].value;
            (*numClocks)++;
        }
    }
}

/* the pick-ups of a type and kind: how many, and which when there is a list */
int sub_3384F0(int type, Pickup **list, int all, int kind)
{
    int count = 0;
    int i;

    for (i = 0; i < g_numPickups; i++) {
        Pickup *p = &g_pickups[i];
        PickupRule *rule = p->rule;
        Prop *prop = p->prop;

        if ((!(rule->flags & 0x100) && byte_7DE455 == 3) || (!(prop->flags & 2) && !all))
            continue;
        if (p->type == type && p->kind == kind) {
            if (list)
                list[count] = p;
            count++;
        }
    }
    return count;
}

/* does an objective use this action? */
static int sub_3389D0(EditorAction *action)
{
    int i, j;

    for (i = 0; i < dword_78CC00.numEdObjectives; i++) {
        EditorObjective *o = &dword_78CC00.edObjectives[i];

        switch (action->category) {
        case 0:
            return 1;
        case 1:
            for (j = 0; j < o->conditions.count; j++)
                if (action == &dword_78CC00.actions[o->conditions.actions[j]])
                    return 1;
            break;
        case 2:
            for (j = 0; j < o->numResults; j++)
                if (action == &dword_78CC00.actions[o->results[j]])
                    return 1;
            break;
        }
    }
    return 0;
}

static void sub_338A90(EditorAction *action, ScriptState *s, LevelSetup *level)
{
    unsigned char flags;
    int i;

    s->type = action->type;
    s->index = action->group;
    s->action = -1;
    flags = 0;
    if ((action->users & 0x3C) && !sub_3389D0(action))
        flags = 0x20;
    s->flags = flags;
    s->state = 5;
    s->run = 0;
    s->unk20 = 0;
    for (i = 0; i < level->numActions; i++)
        if (action == &level->actions[i])
            s->action = i;
}

static __inline ScriptState *newCondition(void)
{
    return &dword_765E44->conditions[dword_765E44->numConditions++].s;
}

static __inline ScriptState *newResult(void)
{
    return &dword_765E44->results[dword_765E44->numResults++];
}

/* the prop of a record; a stale id is cleared */
static __inline Prop *scriptProp(ScriptState *s)
{
    Prop *prop = 0;

    if (s->prop) {
        prop = &g_props[s->prop >> 22];
        if (prop->id != s->prop) {
            s->prop = 0;
            prop = 0;
        }
    }
    return prop;
}

/* the same with the ending the other way round: 0x3392B0 and 0x33A350 have it so */
static __inline Prop *scriptProp2(ScriptState *s)
{
    Prop *prop = 0;

    if (s->prop) {
        Prop *found = &g_props[s->prop >> 22];

        if (found->id != s->prop)
            s->prop = 0;
        else
            prop = found;
    }
    return prop;
}

/* how many things of this kind are on the map */
static int sub_338570(int type, int kind)
{
    int count = 0;
    int i;

    for (i = 0; i < g_numPickups; i++) {
        Pickup *pickup = &g_pickups[i];
        PickupRule *rule = pickup->rule;
        Prop *prop = pickup->prop;

        if ((!(rule->flags & 0x100) || byte_7DE455 != 3) && byte_7DE455 != 10)
            continue;
        if (prop->flags & 2)
            continue;
        if (pickup->type == type && pickup->kind == kind)
            count++;
    }
    return count;
}

/* the units that a result needs are switched on.
   Whether there are any is only asked of the first unit, as in the original */
void sub_338B10(void)
{
    int i, k;

    for (i = 0; i < dword_78CC00.numUnits; i++) {
        if (dword_78CC00.units->name > 0) {
            int group = dword_78CC00.units[i].name - 1;

            for (k = 0; k < dword_78CC00.numActions; k++) {
                EditorAction *action = &dword_78CC00.actions[k];

                if (action->group == group) {
                    switch (action->category) {
                    case 1:
                        continue;
                    case 2:
                        if (action->verb == 24) {
                            if (dword_78CC00.units[i].flags & 8)
                                dword_78CC00.units[i].flags |= 0x30;
                            else
                                dword_78CC00.units[i].flags |= 0x130;
                        }
                        break;
                    }
                }
            }
        }
    }
}

/* the light of a tile as the light of a room */
void sub_338BC0(TileLight *light, RoomInfo *out)
{
    int type = 0;

    switch (light->unk04) {
    case 0:
        type = 0;
        break;
    case 1:
        type = 3;
        break;
    case 2:
        type = 2;
        break;
    case 3:
        type = 1;
        break;
    }
    out->type = type;
    S32(out, 4) = S32(light, 0x0C);
    S32(out, 8) = S32(light, 0x10);
    out->unk0C = 0;
    out->unk10 = 0;
    out->unk14 = lightColourGet(light->colour);
    out->unk18 = lightColourGet((unsigned char)light->flags);
}

/* the groups of lights take the lights of their tiles from the map file */
void sub_338C40(void)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    int i, k;

    for (i = 0; i < level->numGroups; i++) {
        EditorGroup *group = &level->groups[i];

        if (group->kind == 10) {
            for (k = 0; k < group->tiles.count; k++) {
                SavedTile *tile = sub_32A6D0(g_mapData, group->tiles.tile[k].unk04 - 1);
                TileLight light;

                memset(&light, 0, sizeof(light));
                if (tile) {
                    light.colour = lightColourFind(((tile->colour[0] >> 1) & 0x7F7F7F00) + 128);
                    light.unk04 = tile->unk22;
                    light.unk0C = tile->unk18;
                    light.unk10 = tile->unk14;
                    light.flags = lightColourFind(((tile->colour[1] >> 1) & 0x7F7F7F00) + 128);
                    groupSetTileLight(&light, group->index, k);
                }
            }
        }
    }
}

void sub_338D80(void)
{
    int i, k;

    for (i = 0; i < dword_78CC00.numGroups; i++) {
        EditorGroup *group = &dword_78CC00.groups[i];

        if (group->kind == 10)
            for (k = 0; k < group->tiles.count; k++) {
                TileLight *light = groupTileLight(group, k);

                sub_115BF0(light, group->tiles.tile[k].unk04);
            }
    }
}

static __inline int isGone(Prop *prop)
{
    if (!prop)
        return 1;
    return prop->health <= 0.0f;
}

/* is a prop destroyed, or gone? */
int sub_338E00(ScriptState *s)
{
    Prop *prop = scriptProp(s);

    if (isGone(prop)) {
    if (byte_7DE455 == 3)
        s->unk20 = 1;
    s->state = 1;
    return 2;
    }
    return 0;
}

/* state of a switch */
int sub_338E60(Prop *prop)
{
    return S32(prop->mount, 0x18);
}

/* is a gun on a stand in use(?) */
int sub_338E70(Prop *prop)
{
    return S32(prop->mount, 0x10) != 1;
}

/* is a door in the state that the verb asks for? 3 and 4 open, 5 and 6 closed (guesses); state 4 waits until it is not any more */
int sub_338E90(ScriptState *s)
{
    Prop *prop = scriptProp(s);
    LevelSetup *level = sub_6A850(dword_79094C);
    int verb = level->actions[s->action].verb;
    int bit = 1 << verb;
    int next = 0, done = 0;
    int n = -1;
    int i, is, wanted, waits;

    for (i = 0; i < 2; i++)
        if (dword_52ED18[i].kind == prop->kind) {
            n = i;
            break;
        }
    is = dword_52ED18[n].test(prop);
    wanted = 1;
    waits = s->state == 4;
    if (bit & 0x18)
        wanted = 1;
    else if (bit & 0x60)
        wanted = 0;
    if (waits) {
        if (wanted != is)
            s->state = 5;
        return 0;
    }
    if (prop->health > 0.0f && wanted == is) {
        switch (verb) {
        case 3:
        case 5:
            done = 2;
            next = 1;
            break;
        case 4:
        case 6:
            done = 1;
            next = 4;
            break;
        }
        if (byte_7DE455 != 3)
            s->state = next;
        else {
            s->state = 1;
            s->unk20 = 1;
        }
    }
    return done;
}

int sub_338FD0(ScriptState *s)
{
    Prop *prop = scriptProp(s);

    if (prop && prop->health > 0.0f && S32(prop->mount, 0x10) == 3) {
        s->state = 3;
        return 2;
    }
    return 0;
}

void sub_339030(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();
    Prop *prop;

    sub_338A90(action, s, level);
    s->state = 5;
    prop = propFindByName(action->group + 1);
    if (prop) {
        s->prop = prop->id;
        switch (action->verb) {
        case 0:
            s->run = sub_338E00;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            s->run = sub_338E90;
            break;
        case 20:
        {
            int model = prop->modelNum;

            if (model >= 2219 && model <= 2224)
                s->run = sub_338FD0;
            break;
        }
        }
    }
}

/* kills a prop */
int sub_339100(ScriptState *s)
{
    Prop *prop = scriptProp(s);

    if (prop && prop->health > 0.0f) {
        Damage hit;

        sub_B91F0(&hit);
        hit.target = prop;
        hit.amount = hit.target->health + 0.1f;
        hit.position = &hit.target->pos;
        sub_BB6C0(&hit);
    }
    return 0;
}

static void sub_339190(int verb, Prop *prop)
{
    MountedGun *mount = prop->mount;
    int change;

    switch (verb) {
    case 11:
        change = S32(mount, 0x18) == 0;
        break;
    case 20:
        change = S32(mount, 0x18) != 0;
        break;
    case 21:
        change = 1;
        break;
    default:
        return;
    }
    if (change)
        sub_B88D0(prop, 0);
}

static void sub_339230(ScriptState *s, int verb)
{
    Prop *prop = scriptProp(s);

    switch (verb) {
    case 11:
        sub_243AE0(prop->unit);
        break;
    case 20:
        sub_243AB0(prop->unit);
        break;
    case 21: {
        Unit *unit = prop->unit;

        if (sub_242EC0(prop))
            sub_243AE0(unit);
        else
            sub_243AB0(unit);
        break;
    }
    }
}

/* turns a gun on or off: items 53 to 55, and 67 */
int sub_3392B0(ScriptState *s)
{
    Prop *prop = scriptProp2(s);
    LevelSetup *level = sub_6A850(dword_79094C);
    EditorAction *action = &level->actions[s->action];

    switch (level->groups[s->index].item) {
    case 53:
    case 54:
    case 55:
        sub_339230(s, action->verb);
        break;
    case 67:
        sub_339190(action->verb, prop);
        break;
    }
    return 0;
}

void sub_339350(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();
    Prop *prop;

    sub_338A90(action, s, level);
    prop = propFindByName(action->group + 1);
    if (prop) {
        s->prop = prop->id;
        switch (action->verb) {
        case 0:
            s->run = sub_339100;
            break;
        case 11:
        case 20:
        case 21:
        case 24:
            s->run = sub_3392B0;
            break;
        }
    }
}

int sub_3393F0(ScriptState *s)
{
    if (s->flags & 0x10) {
        s->state = 1;
        return 2;
    }
    return 0;
}

void sub_339410(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();

    sub_338A90(action, s, level);
    if (action->unk10 > 8000)
        s->value = sub_9CCA0(action->unk10)->index;
    else
        s->value = action->unk10;
    if (action->verb == 7)
        s->run = sub_3393F0;
}

/* id of a path node */
static __inline int nodeId(int num)
{
    if (num >= 8000 && num < 8350)
        return g_pathPickupNodes[num - 8000].id;
    if (num >= 8350 && num < 8370)
        return g_pathTempNodes[num - 8350].id;
    if (num >= 0 && num < dword_7B6664)
        return g_pathNodes[num].id;
    return -1;
}

/* the prop of the pick-up that lies at a node */
Prop *sub_339480(int id)
{
    Prop *prop = 0;
    int i;

    for (i = 0; i < g_numPickups; i++)
        if (nodeId(g_pickups[i].unk3C) == id) {
            prop = g_pickups[i].prop;
            break;
        }
    return prop;
}

int sub_339540(ScriptState *s)
{
    Prop *prop = sub_339480(s->value);

    if (prop)
        prop->flags |= 3;
    return 0;
}

/* a pick-up that appears only when the script says so */
void sub_339560(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();
    Prop *prop;

    sub_338A90(action, s, level);
    if (action->unk10 > 8000)
        s->value = sub_9CCA0(action->unk10)->index;
    else
        s->value = action->unk10;
    prop = sub_339480(s->value);
    if (prop)
        prop->flags &= ~3;
    if (action->verb == 16)
        s->run = sub_339540;
}

int sub_3395E0(ScriptState *s)
{
    if (s->flags & 2) {
        s->state = 3;
        return 1;
    }
    return 0;
}

/* characters of a team that are in use(?): true when that lasts for a second */
int sub_339600(ScriptState *s)
{
    int i;

    if (s->state == 7 && s->time >= dword_7DE318)
        return 0;
    if (sub_6CF90(s->value)) {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];

            if (chr->def && chr->def->team == s->value) {
                __int64 flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;

                if (flags & 4) {
                    if (s->state != 7) {
                        s->state = 7;
                        s->time = dword_7DE318 + dword_4E8CEC;
                        return 0;
                    }
                    s->state = 3;
                    s->time = 0;
                    return 1;
                }
            }
        }
    }
    return 0;
}

void sub_3396E0(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();

    sub_338A90(action, s, level);
    s->value = sub_31DA80() + action->target + 1;
    if (action->verb == 11)
        s->run = sub_3395E0;
    else if (action->verb == 20)
        s->run = sub_339600;
}

int sub_339750(ScriptState *s)
{
    sub_163780(s->value);
    s->flags |= 2;
    return 0;
}

int sub_339770(ScriptState *s)
{
    s->flags |= 4;
    return 0;
}

void sub_339780(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();

    sub_338A90(action, s, level);
    s->value = sub_31DA80() + action->target + 1;
    if (action->verb == 2)
        s->run = sub_339750;
    else if (action->verb == 17)
        s->run = sub_339770;
}

ScriptArea *sub_3397F0(int i)
{
    return &dword_765E44->areas[i];
}

/* a prop at tile number i of an area: is that enough for the condition? */
static int sub_339810(Prop *prop, ScriptArea *area, Vec3 *lo, Vec3 *hi, int i, ScriptState *s)
{
    EditorAction *action = &dword_78CC00.actions[s->action];
    Vec3 at;

    at.x = prop->centre.x + prop->pos.x;
    at.y = prop->centre.y + prop->pos.y;
    at.z = prop->centre.z + prop->pos.z;
    if (at.x > lo->x && at.x < hi->x && at.y > lo->y && at.y < hi->y && at.z > lo->z && at.z < hi->z) {
        if (!area->inside[i] && byte_7DE455 == 3)
            s->unk20 = 1;
        area->inside[i] = 1;
        if (action->verb == 1) {
            s->state = (byte_7DE455 != 3) + 1;
            return 1;
        } else if (action->verb == 2) {
            int count = 0;
            int k;

            for (k = 0; k < area->count; k++)
                if (area->inside[k])
                    count++;
            if (count == area->count) {
                s->state = 1;
                return 1;
            }
        }
    }
    return 0;
}

/* is somebody, or everybody, on the tiles? */
int sub_339900(ScriptState *s)
{
    ScriptArea *area = &dword_765E44->areas[s->index];
    int count = area->count;
    int i, k;

    for (i = 0; i < count; i++) {
        int id = dword_765E44->areas[s->index].node[i];
        PathNode *node = sub_9CCA0(id);

        if (node) {
            Vec3 at, lo, hi;

            node = sub_9CCA0(node->index);
            at.x = node->pos.x;
            at.y = node->pos.y;
            at.z = node->pos.z;
            lo.x = (int)(at.x * 0.16666667f) * 6.0f;
            lo.y = at.y;
            lo.z = (int)(at.z * 0.16666667f) * 6.0f;
            hi.x = lo.x + 6.0f;
            hi.y = lo.y + 5.0f;
            hi.z = lo.z + 6.0f;
            switch (byte_7DE455) {
            case 10:
                for (k = 0; k < g_numPlayers; k++) {
                    Prop *prop = g_players[k].prop;

                    if (prop->player->state == 0x1000)
                        prop = sub_248910(prop);
                    if (sub_339810(prop, area, &lo, &hi, i, s))
                        return 2;
                }
                break;
            case 3:
                for (k = 0; k < dword_74C37C; k++) {
                    Chr *chr = dword_7A3580[k];
                    Prop *prop = chr->prop;

                    if (S32(chr, 0x84) == 1) {
                        if (prop->player) {
                            if (prop->player->state == 0x10)
                                continue;
                            if (prop->player->state == 0x1000)
                                prop = sub_248910(prop);
                        }
                        if (sub_339810(prop, area, &lo, &hi, i, s))
                            return 2;
                    }
                }
                break;
            }
        }
    }
    return 0;
}

/* somebody or everybody has to go to some tiles */
void sub_339AF0(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();
    int i;

    sub_338A90(action, s, level);
    s->index = -1;
    for (i = 0; i < dword_765E44->numAreas; i++)
        if (dword_765E44->areas[i].group == action->group)
            s->index = i;
    if (s->index == -1) {
        int count = level->groups[action->group].amount;
        ScriptArea *area = &dword_765E44->areas[dword_765E44->numAreas];

        s->index = dword_765E44->numAreas;
        area->group = action->group;
        area->count = count;
        memset(area->node, 0, sizeof(area->node));
        memset(area->inside, 0, sizeof(area->inside));
        for (i = 0; i < count; i++)
            area->node[i] = (unsigned short)level->groups[action->group].tiles3.tile[i].unk04;
        dword_765E44->numAreas++;
    }
    if (action->verb == 1 || action->verb == 2)
        s->run = sub_339900;
}

/* conditions and results of the clocks */
int sub_339C50(ScriptState *s)
{
    if (dword_765E44->clocks[s->index].value >= s->value)
        return 1;
    return 0;
}

int sub_339C80(ScriptState *s)
{
    if (dword_765E44->clocks[s->index].value < s->value)
        return 1;
    return 0;
}

int sub_339CB0(ScriptState *s)
{
    if (dword_765E44->clocks[s->index].value > s->value)
        return 1;
    return 0;
}

int sub_339CE0(ScriptState *s)
{
    dword_765E44->clocks[s->index].flags |= 2;
    return 0;
}

int sub_339D00(ScriptState *s)
{
    dword_765E44->clocks[s->index].flags &= ~2;
    return 0;
}

int sub_339D20(ScriptState *s)
{
    dword_765E44->clocks[s->index].value = 0;
    return 0;
}

/* of the counters */
int sub_339D50(ScriptState *s)
{
    if (dword_765E44->counters[s->index].value >= s->value)
        return 1;
    return 0;
}

int sub_339D80(ScriptState *s)
{
    if (dword_765E44->counters[s->index].value == s->value)
        return 1;
    return 0;
}

int sub_339DB0(ScriptState *s)
{
    if (dword_765E44->counters[s->index].value < s->value)
        return 1;
    return 0;
}

int sub_339DE0(ScriptState *s)
{
    if (dword_765E44->counters[s->index].value > s->value)
        return 1;
    return 0;
}

int sub_339E10(ScriptState *s)
{
    dword_765E44->counters[s->index].value += s->value;
    return 0;
}

int sub_339E40(ScriptState *s)
{
    dword_765E44->counters[s->index].value -= s->value;
    return 0;
}

int sub_339E70(ScriptState *s)
{
    dword_765E44->counters[s->index].value = 0;
    return 0;
}

int sub_339EA0(ScriptState *s) { return dword_765E44->unkA4 >= s->value; }

int sub_339EC0(ScriptState *s) { return dword_765E44->unkA4 < s->value; }

int sub_339EE0(ScriptState *s) { return dword_765E44->unkA4 > s->value; }

int sub_339F00(ScriptState *s)
{
    dword_765E44->unkA4 += s->value;
    return 0;
}

int sub_339F20(ScriptState *s)
{
    dword_765E44->unkA4 -= s->value;
    return 0;
}

int sub_339F40(ScriptState *s)
{
    dword_765E44->unkA4 = 0;
    return 0;
}

int sub_339F60(ScriptState *s)
{
    s->state = 1;
    return 2;
}

void sub_339F80(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();

    sub_338A90(action, s, level);
    s->run = sub_339F60;
}

/* a message for all players */
int sub_339FC0(ScriptState *s)
{
    int i;

    for (i = 0; i < g_numPlayers; i++)
        sub_12D350(g_players[i].controller, 2, s->text, 0.0f);
    s->state = 3;
    return 0;
}

void sub_33A030(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();
    EditorGroup *group = &level->groups[action->group];

    sub_338A90(action, s, level);
    s->text = sub_321480(group, 0);
    sub_3385D0(s->text);
    s->run = sub_339FC0;
}


/* the lights of a group as the map has them, and as the group has them */
int sub_33A090(ScriptState *s)
{
    EditorGroup *group = &dword_78CC00.groups[s->index];
    int i;

    for (i = 0; i < group->tiles.count; i++) {
        TileLight *light = groupTileLight(group, i);

        sub_115BF0(light, group->tiles.tile[i].unk04);
    }
    return 0;
}

int sub_33A0E0(ScriptState *s)
{
    EditorGroup *group = &dword_78CC00.groups[s->index];
    int i;

    for (i = 0; i < group->tiles.count; i++) {
        TileLight *light = groupLight(group);

        sub_115BF0(light, group->tiles.tile[i].unk04);
    }
    return 0;
}

void sub_33A130(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();

    sub_338A90(action, s, level);
    switch (action->verb) {
    case 19:
        s->run = sub_33A0E0;
        break;
    case 15:
        s->run = sub_33A090;
        break;
    }
}

/* is a door locked, or not? */
int sub_33A190(ScriptState *s)
{
    Prop *prop = scriptProp(s);

    if (prop) {
        Door *door = prop->door;

        if (door && (door->flags & 2))
            return 1;
    }
    return 0;
}

int sub_33A1D0(ScriptState *s)
{
    Prop *prop = scriptProp(s);

    if (prop) {
        Door *door = prop->door;

        if (door && !(door->flags & 2))
            return 1;
    }
    return 0;
}

void sub_33A210(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();
    Prop *prop;

    sub_338A90(action, s, level);
    s->state = 5;
    prop = propFindByName(action->group + 1);
    if (prop) {
        s->prop = prop->id;
        switch (action->verb) {
        case 14:
            s->run = sub_33A1D0;
            break;
        case 15:
            s->run = sub_33A190;
            break;
        }
    }
}

int sub_33A280(ScriptState *s)
{
    Prop *prop = scriptProp(s);
    Door *door = prop->door;

    sub_B2330(prop);
    door->flags |= 2;
    return 0;
}

int sub_33A2D0(ScriptState *s)
{
    Prop *prop = scriptProp(s);
    Door *door = prop->door;

    door->flags &= ~2;
    return 0;
}


/* opens or closes a door; a locked one is unlocked first */
static void sub_33A310(Prop *prop)
{
    Door *door = prop->door;

    if (sub_B0F60(prop)) {
        sub_B2330(prop);
    } else {
        if (door->flags & 2)
            door->flags &= ~2;
        sub_B2270(prop, 1);
    }
}

int sub_33A350(ScriptState *s)
{
    sub_33A310(scriptProp2(s));
    return 0;
}

void sub_33A3C0(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();
    Prop *prop;

    sub_338A90(action, s, level);
    prop = propFindByName(action->group + 1);
    if (prop) {
        s->prop = prop->id;
        switch (action->verb) {
        case 9:
            s->run = sub_33A280;
            break;
        case 10:
            s->run = sub_33A2D0;
            break;
        case 21:
            s->run = sub_33A350;
            break;
        }
    }
}


int sub_33A440(ScriptState *s)
{
    int i;

    for (i = 0; i < dword_765E44->numTexts; i++)
        if (dword_765E44->texts[i].group == s->index) {
            sub_227650(dword_765E44->texts[i].number, 0.0f);
            return 1;
        }
    return 0;
}

int sub_33A4A0(ScriptState *s)
{
    int i;

    for (i = 0; i < dword_765E44->numCounters; i++)
        if (dword_765E44->counters[i].group == s->index) {
            dword_765E44->counters[i].flags |= 4;
            return 1;
        }
    return 0;
}

int sub_33A4F0(ScriptState *s)
{
    int i;

    for (i = 0; i < dword_765E44->numClocks; i++)
        if (dword_765E44->clocks[i].group == s->index) {
            dword_765E44->clocks[i].flags |= 4;
            return 1;
        }
    return 1;
}

int sub_33A550(ScriptState *s)
{
    int i;

    for (i = 0; i < dword_765E44->numTexts; i++)
        if (dword_765E44->texts[i].group == s->index) {
            sub_227620(dword_765E44->texts[i].number);
            return 1;
        }
    return 0;
}

int sub_33A5B0(ScriptState *s)
{
    int i;

    for (i = 0; i < dword_765E44->numCounters; i++)
        if (dword_765E44->counters[i].group == s->index) {
            dword_765E44->counters[i].flags &= ~4;
            return 1;
        }
    return 0;
}

int sub_33A600(ScriptState *s)
{
    int i;

    for (i = 0; i < dword_765E44->numClocks; i++)
        if (dword_765E44->clocks[i].group == s->index) {
            dword_765E44->clocks[i].flags &= ~4;
            return 1;
        }
    return 1;
}

void sub_33A660(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();

    sub_338A90(action, s, level);
    if (action->verb == 22) {
        if (level->groups[action->group].kind == 7)
            s->run = sub_33A440;
        else if (level->groups[action->group].kind == 5)
            s->run = sub_33A4A0;
        else if (level->groups[action->group].kind == 4)
            s->run = sub_33A4F0;
    } else if (action->verb == 23) {
        if (level->groups[action->group].kind == 7)
            s->run = sub_33A550;
        else if (level->groups[action->group].kind == 5)
            s->run = sub_33A5B0;
        else if (level->groups[action->group].kind == 4)
            s->run = sub_33A600;
    }
}

/* are all of these characters(?) gone, or as many as the group says? */
int sub_33A730(ScriptState *s)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    EditorGroup *group = &level->groups[s->index];
    EditorAction *action = &level->actions[s->action];
    int def = word_524F58[group->item].unk08;
    int kind = sub_2F7990(group->item);
    int gone = sub_338570(def, kind);
    int all = sub_3384F0(def, 0, 1, kind);

    switch (action->verb) {
    case 8:
        if (gone >= all) {
            s->state = 1;
            return 1;
        }
        break;
    case 9:
        if (gone >= group->amount) {
            s->state = 1;
            return 1;
        }
        break;
    }
    return all == gone;
}

void sub_33A7F0(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();

    sub_338A90(action, s, level);
    s->state = 5;
    switch (action->verb) {
    case 8:
    case 9:
        s->run = sub_33A730;
        break;
    }
}

void sub_33A850(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();

    sub_338A90(action, s, level);
}

/* a condition that waits for another one: asks that again and marks it wherever an objective uses it */
int sub_33A890(ScriptState *s)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    ScriptState *other = sub_3383A0(level->groups[s->index].unk7C);
    int i, k;

    other->state = 5;
    for (i = 0; i < dword_765E44->numObjectives; i++) {
        ScriptObjective *o = &dword_765E44->objectives[i];

        for (k = 0; k < o->numConditions; k++) {
            int number = o->conditions[k];

            if (other == sub_3383A0(number)) {
                int type = other->type;

                o->states[k] = 5;
                dword_765E44->objectiveStates[i] = 5;
                if (!(groupKindGet(type)->flags & 0x400) && other->run(other))
                    other->flags |= 0x40;
            }
        }
    }
    return 0;
}

void sub_33A9E0(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();

    sub_338A90(action, s, level);
    s->run = sub_33A890;
}

static void sub_33AA20(LevelSetup *level)
{
    int i;

    for (i = 0; i < level->numActions; i++) {
        EditorAction *action = &level->actions[i];

        switch (action->category) {
        case 1:
            if (off_52ED28[action->type].condition)
                off_52ED28[action->type].condition(action, level);
            break;
        case 2:
            if (off_52ED28[action->type].result)
                off_52ED28[action->type].result(action, level);
            break;
        }
    }
    sub_322060(level);
}

/* the mission of the level becomes the script that runs */
void sub_33AA80(LevelSetup *level)
{
    int i, k;
    int n = -1;

    if (!dword_6B7AA8)
        sub_338210(level);
    dword_765E44->numConditions = 0;
    dword_765E44->numResults = 0;
    dword_765E44->unkA8 = 0;
    dword_765E44->numTexts = 0;
    dword_765E44->unk1954 = 0;
    dword_765E44->unk90 = level->unk150;
    dword_765E44->unkA4 = 0;
    dword_765E44->numCounters = 0;
    dword_765E44->numClocks = 0;
    dword_765E44->numAreas = 0;
    dword_765E44->numObjectives = 0;
    dword_78CEC8 = 0;
    sub_33AA20(level);
    for (i = 0; i < level->numObjectiveSetups; i++) {
        EditorObjective *o = &level->edObjectives[i];

        if (o->unk008 < 65000 && !o->unk21C) {
            n++;
            dword_765E44->numObjectives++;
            dword_765E44->objectiveStates[n] = 5;
            dword_765E44->objectives[n].numConditions = o->conditions.count;
            dword_765E44->objectives[n].flags = 0;
            for (k = 0; k < dword_765E44->objectives[n].numConditions; k++) {
                dword_765E44->objectives[n].conditions[k] = o->conditions.actions[k];
                dword_765E44->objectives[n].joins[k] = o->conditions.unk30[k];
                dword_765E44->objectives[n].states[k] = 5;
            }
            dword_765E44->objectives[n].numResults = o->numResults;
            for (k = 0; k < dword_765E44->objectives[n].numResults; k++) {
                dword_765E44->objectives[n].results[k] = o->results[k];
                dword_765E44->objectives[n].unk194[k] = o->unk154[k];
            }
        }
    }
    for (i = 0; i < level->numUnk144; i++) {
        int list = -1;

        switch (byte_7DE455) {
        case 3:
            list = 1;
            break;
        case 10:
            list = 0;
            break;
        }
        level->goals[list][i].reached = 0;
    }
}

/* the players get the teams chosen for the mission */
void sub_33ACB0(void)
{
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        Chr *chr = g_players[i].prop->chr;

        chrSetTeam(chr, dword_784034[i] + 1);
        if (byte_7DE424[chr->index] != chr->team)
            byte_7DE424[chr->index] = chr->team;
    }
}

/* has another place to start the same section, but other flags? */
static int sub_33AD10(StartSetup *start)
{
    int i;

    for (i = 0; i < dword_78CC00.numStarts; i++) {
        StartSetup *other = &dword_78CC00.starts[i];

        if (other != start && other->section == start->section && start->flags != other->flags)
            return 1;
    }
    return 0;
}

/* the last section that both teams can start in */
int sub_33AD50(void)
{
    int found[8];
    int last;
    int i;

    memset(found, 0, sizeof(found));
    last = 0;

    for (i = 0; i < dword_78CC00.numStarts; i++) {
        StartSetup *start = &dword_78CC00.starts[i];

        if (start->section >= 1 && (start->flags & 0x180)) {
            int section = start->section;

            if (sub_33AD10(start) && !found[section - 1]) {
                found[section - 1] = 1;
                if (section > last)
                    last = section;
            }
        }
    }
    return last;
}

ScriptTargets *sub_33ADE0(int section)
{
    return dword_7789F8[section];
}

/* the objective of a section, counted from 1 */
static EditorObjective *sub_33ADF0(int section)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    EditorObjective *found = 0;
    int i;

    for (i = 0; i < level->numActions; i++) {
        EditorAction *action = &level->actions[i];

        if (action->unkAC == section) {
            found = &level->edObjectives[action->objective];
            break;
        }
    }
    return found;
}

static __inline int indexOfAction(EditorAction *action)
{
    int i;

    for (i = 0; i < dword_78CC00.numActions; i++)
        if (&dword_78CC00.actions[i] == action)
            return i;
    return -1;
}

/* fills the list of targets of a section.
   NONMATCHING: the original reads the number and the address of the actions again in each pass of the inner loop. Differential test: INCOMPLETE with seeds 1, 77 and 5303, no run different (instruction limit, 31 runs the same) */
void sub_33AE50(EditorAction **actions, Prop **props, int count, int section)
{
    ScriptTargets *targets = dword_7789F8[section - 1];
    int i, n = 0;

    targets->unk08 = sub_33ADF0(section)->conditions.unk00;
    for (i = 0; i < count; i++) {
        if (actions[i]->group > -1) {
            Prop *prop = propFindByName(actions[i]->group + 1);
            ScriptTarget *t = &targets->list[i];

            t->prop = prop;
            t->action = actions[i];
            t->index = indexOfAction(actions[i]);
            props[n++] = prop;
        }
    }
    dword_7789F8[section - 1]->count = count;
}

/* is it done? */
int sub_33B000(ScriptTarget *target)
{
    ScriptState *s = sub_3383A0(target->index);

    if (s->state == 1)
        return 1;
    s->run(s);
    return s->state == 1;
}

static __forceinline ScriptState *findResult(int action)
{
    int i;

    for (i = 0; i < dword_765E44->numResults; i++)
        if (dword_765E44->results[i].action == action)
            return &dword_765E44->results[i];
    return 0;
}

/* carries out the results of a section. Oddity: a result without a record would be read through a null pointer */
void sub_33B040(int section)
{
    EditorObjective *o = sub_33ADF0(section + 1);
    int i;

    if (o->conditions.count && o->numResults && o->type == 1) {
        for (i = 0; i < o->numResults; i++) {
            ScriptState *s = findResult(o->results[i]);

            if (s->run)
                s->run(s);
        }
    }
}

static __inline void addTarget(int *nodes, Vec3 *points, Prop **props, int n, int node, Vec3 *pos, Prop *prop)
{
    if (props)
        props[n] = prop;
    if (points) {
        points[n].x = pos->x;
        points[n].y = pos->y;
        points[n].z = pos->z;
    }
    if (nodes)
        nodes[n] = node;
}

/* the tiles of an area on which nobody stands yet */
int sub_33B100(ScriptTarget *target, int *nodes, Vec3 *points, Prop **props, int n)
{
    ScriptArea *area = &dword_765E44->areas[sub_3383A0(target->index)->index];
    int i;

    for (i = 0; i < area->count; i++) {
        PathNode *found = sub_9CCA0(area->node[i]);
        int node = found->index - 1001;

        if (!area->inside[i]) {
            addTarget(nodes, points, props, n, node, &g_pathNodes[node].pos, 0);
            n++;
        }
    }
    return n;
}

/* is there a prop with this name? */
int sub_33B5B0(EditorAction *action)
{
    return propFindByName(action->group + 1) != 0;
}

static __inline TargetKind *targetKind(int verb)
{
    TargetKind *found = 0;
    int i;

    for (i = 0; i < 8; i++) {
        TargetKind *kind = &unk_52EDA8[i];

        if (kind->verb == verb) {
            found = kind;
            break;
        }
    }
    return found;
}

/* how to get to a target that is not reached yet: what the kind of its condition adds to the lists */
static int sub_33B5D0(int *nodes, ScriptTarget *target, Vec3 *points, Prop **props, int n)
{
    if (!sub_33B000(target)) {
        EditorAction *action = target->action;
        TargetKind *kind = targetKind(action->verb);

        if (kind->fn)
            return kind->fn(target, nodes, points, props, n);
    }
    return n;
}

int sub_33B650(int *nodes, Vec3 *points, Prop **props, int max)
{
    int n = 0;
    int section = sub_232100();
    int i;

    if (!dword_7789F8[section])
        return 0;
    for (i = 0; i < dword_7789F8[section]->count; i++)
    {
        ScriptTarget *t = &dword_7789F8[section]->list[i];

        n = sub_33B5D0(nodes, t, points, props, n);
    }
    return n;
}

/* a mounted gun or a unit as a target */
int sub_33B210(ScriptTarget *target, int *nodes, Vec3 *points, Prop **props, int n)
{
    Prop *prop = target->prop;
    float x = prop->centre.x + prop->pos.x;
    float y = prop->centre.y + prop->pos.y;
    float z = prop->centre.z + prop->pos.z;
    int node;

    prop->flags &= ~0x10;
    node = S32(prop->data, 4);
    if (props)
        props[n] = prop;
    if (points) {
        points[n].x = x;
        points[n].y = y;
        points[n].z = z;
    }
    if (nodes)
        nodes[n] = node;
    return n + 1;
}

/* the pick-ups of the kind, at most ten */
int sub_33B290(ScriptTarget *target, int *nodes, Vec3 *points, Prop **props, int n)
{
    int item = dword_74C36C->groups[target->action->group].item;
    int type = word_524F58[item].unk08;
    int kind = sub_2F7990(item);
    int count = sub_3384F0(type, 0, 0, kind);
    Pickup **list;
    int i;

    if (count > 10)
        count = 10;
    if (count) {
        list = memAlloc(ROUND16(count * sizeof(Pickup *)), 0);
        sub_3384F0(type, list, 0, kind);
        for (i = 0; i < count; i++) {
            Prop *prop = list[i]->prop;
            float x = prop->centre.x + prop->pos.x;
            float y = prop->centre.y + prop->pos.y;
            float z = prop->centre.z + prop->pos.z;
            int node = list[i]->node;

            if (props)
                props[n] = prop;
            if (points) {
                points[n].x = x;
                points[n].y = y;
                points[n].z = z;
            }
            if (nodes)
                nodes[n] = node;
            n++;
        }
        memFree(list);
    }
    return n;
}

/* the record of a section for one of the two sides */
static StageRec *sub_33B6C0(Rec300Def *def, int section)
{
    int i;

    for (i = 0; i < dword_78CC00.numRecs; i++) {
        StageRec *rec = &dword_78CC00.recs[i];
        int first = (rec->id - 1) % 2 == 0;

        switch (def->kind) {
        case 0:
            if (section == (rec->id - 1) >> 1 && first)
                return rec;
            break;
        case 1:
            if (section == rec->id >> 1 && !(rec->id % 2))
                return rec;
            break;
        }
    }
    return 0;
}

/* id of a path node. Oddity: it is a macro, so the random number in sub_33B750 is drawn again for each use */
#define NODE_ID(n) ((n) >= 8000 && (n) < 8350 ? g_pathPickupNodes[(n) - 8000].id : (n) >= 8350 && (n) < 8370 ? g_pathTempNodes[(n) - 8350].id \
    : (n) >= 0 && (n) < dword_7B6664 ? g_pathNodes[n].id : -1)

/* without targets: random neighbours of the nodes that the side starts from */
static int sub_33B750(StageRec *rec, int section, int *out, Rec300Def *def)
{
    SectionSetup *setup = &dword_78CC00.sections[section];
    int count = 0;
    int i;

    for (i = 0; i < 10; i++) {
        if (rec->node[i] > 0) {
            int near_[20];
            unsigned int n;

            switch (def->kind) {
            case 0:
                rec->node[i] = setup->nodesB[i];
                break;
            case 1:
                rec->node[i] = setup->nodesA[i];
                break;
            }
            n = sub_9D9E0(sub_9CC40(rec->node[i]), near_, 20, 0, 0);
            if (n)
                rec->node[i] = NODE_ID(near_[syncRand() % n]);
            out[count++] = sub_9CC40(rec->node[i]);
        }
    }
    return count;
}

static int sub_33B8E0(int *nodes, int section)
{
    int n = 0;
    int i;

    if (!dword_7789F8[section])
        return 0;
    for (i = 0; i < dword_7789F8[section]->count; i++)
        n = sub_33B5D0(nodes, &dword_7789F8[section]->list[i], 0, 0, n);
    return n;
}

#define SQ(a) ((a) * (a))
#define DISTANCE_SQ(a, b) (SQ((a).x - (b).x) + SQ((a).y - (b).y) + SQ((a).z - (b).z))

/* id of the node that is nearest to a character.
   NONMATCHING: 12 instructions, 4 without registers. The compiler unrolls the loop by four and orders the sum of its one line anew in each copy: the nodes left over (0x33BBC3) are (y + z) + x in the original, (x + y) + z here.
   Of 1,000 made-up valid records with nodes mirrored about the character 37 give another node, one equally far but for the last bit; of 300 with nodes at any distance none.
   Known deviation (docs/KNOWN_DEVIATIONS.md)
   Differential test: INCOMPLETE with seeds 1, 77 and 5303, no run different (instruction limit, 4 runs the same) */
static int sub_33B940(Chr *chr, int *nodes, int count)
{
    float best = 3.4028235e38f;
    Prop *prop = chr->prop;
    int found = 0;
    int i;

    if (count == 1)
        return NODE_ID(nodes[0]);
    for (i = 0; i < count; i++) {
        float distance = DISTANCE_SQ(prop->pos, g_pathNodes[nodes[i]].pos);

        if (best > distance) {
            found = nodes[i];
            best = distance;
        }
    }
    return NODE_ID(found);
}

/* is an id none of these nodes? */
static int sub_33BC50(int *nodes, int id, int count)
{
    int i;

    for (i = 0; i < count; i++)
        if (id == nodeId(nodes[i]))
            return 0;
    return 1;
}

/* who goes to none of these nodes gets the nearest one */
static void sub_33BCE0(int *nodes, Rec300 *group, int count)
{
    StageRec *rec = group->rec;
    int i;

    for (i = 0; i < group->count; i++)
        if (sub_33BC50(nodes, rec->node[i], count))
            rec->node[i] = sub_33B940(group->item[i].chr, nodes, count);
}

void sub_33BD50(int section)
{
    int nodes[10];
    int i;

    for (i = 0; i < dword_78CC00.numUnkEC; i++) {
        Rec300 *group = sub_271A40(dword_78CC00.unkEC[i].id);
        int count = sub_33B8E0(nodes, section - 1);

        if (!count)
            break;
        sub_33BCE0(nodes, group, count);
    }
}

/* spreads the members of a group over the nodes and their neighbours */
void sub_33BDC0(int *nodes, Rec300Def *def, StageRec *rec, int count)
{
    int next = 0;
    int i;

    for (i = 0; i < count; i++) {
        int near_[20];

        memset(near_, -1, sizeof(near_));
        rec->node[i] = NODE_ID(nodes[i]);
        if (def->kind == 0) {
            int n = sub_9D9E0(sub_9CC40(rec->node[i]), near_, 20, 0, 0);
            int index;

            next = next < n ? next : 0;
            index = i >= n && n ? next++ : i;
            rec->node[i] = n && index > -1 ? NODE_ID(near_[index]) : rec->node[i];
        }
    }
    if (count < def->numNodes) {
        for (i = count; i < def->numNodes; i++)
            rec->node[i] = rec->node[i - count];
        for (i = def->numNodes; i < 10; i++)
            rec->node[i] = -1;
    }
}

/* both groups of a section get their nodes */
void sub_33BFA0(int section)
{
    int i;

    for (i = 0; i < dword_78CC00.numUnkEC; i++) {
        int nodes[10];
        Rec300Def *def = &dword_78CC00.unkEC[i];
        StageRec *rec = sub_33B6C0(def, section);
        int count = sub_33B8E0(nodes, section - 1);

        if (!count)
            count = sub_33B750(rec, section - 1, nodes, def);
        switch (def->kind) {
        case 0:
            rec->kind = 0;
            break;
        case 1:
            rec->kind = 1;
            break;
        }
        if (count > 10)
            count = 10;
        sub_33BDC0(nodes, def, rec, count);
    }
}

int sub_33C050(Prop *user)
{
    return user->chr->team != 2 || byte_7DE455 != 3;
}

/* flag of a place to start by its kind of item */
int sub_33C080(MapItemStart *item)
{
    int flag = -1;

    switch (item->kind) {
    case 5:
    case 7:
        flag = 0x80;
        break;
    case 6:
    case 8:
        flag = 0x100;
        break;
    }
    return flag;
}

int sub_33C0C0(int kind, int section)
{
    int id = -1;

    switch (kind) {
    case 5:
        id = section * 2;
        break;
    case 6:
        id = section * 2 + 1;
        break;
    case 7:
        id = section * 3;
        break;
    case 8:
        id = section * 3 + 1;
        break;
    case 9:
        id = section * 3 + 2;
        break;
    }
    return id;
}

/* which of the two sides an item belongs to */
static __inline short sideOf(int kind)
{
    short side = -1;

    switch (kind) {
    case 5:
        side = 1;
        break;
    case 6:
        side = 0;
        break;
    }
    return side;
}

void sub_33C120(Rec300Def *def, int id, int kind, int section, short numNodes)
{
    def->id = id;
    def->kind = sideOf(kind);
    def->numNodes = numNodes;
    def->rec = sub_33C0C0(kind, section);
}

void sub_33C170(StageRec *rec, int kind, int section)
{
    rec->kind = sideOf(kind);
    rec->id = sub_33C0C0(kind, section);
    rec->unk06 = -1;
    rec->unk08 = 0;
}

/* is there a group already for the side of this item? */
int sub_33C1C0(MapItemStart *item)
{
    int i;

    for (i = 0; i < dword_78CC00.numUnkEC; i++) {
        switch (item->kind) {
        case 5:
            if (dword_78CC00.unkEC[i].kind == 1 && dword_78CC00.unkEC[i].id > 0 && byte_7DE455 == 3)
                return 1;
            break;
        case 6:
            if (dword_78CC00.unkEC[i].kind == 0 && dword_78CC00.unkEC[i].id > 0 && byte_7DE455 == 3)
                return 1;
            break;
        }
    }
    return 0;
}

/* is there a record already for this item? */
int sub_33C220(MapItemStart *item)
{
    int i;

    for (i = 0; i < dword_78CC00.numRecs; i++) {
        switch (item->kind) {
        case 5:
            if (dword_78CC00.recs[i].id == item->section * 2 && byte_7DE455 == 3)
                return 1;
            break;
        case 6:
            if (dword_78CC00.recs[i].id == item->section * 2 + 1 && byte_7DE455 == 3)
                return 1;
            break;
        case 7:
            if (dword_78CC00.recs[i].id == item->section * 3 && byte_7DE455 == 7)
                return 1;
            break;
        case 8:
            if (dword_78CC00.recs[i].id == item->section * 3 + 1 && byte_7DE455 == 7)
                return 1;
            break;
        }
    }
    return 0;
}

static void sub_33C2B0(int section)
{
    int i;

    for (i = 0; i < dword_78CC00.numUnkEC; i++) {
        Rec300Def *def = &dword_78CC00.unkEC[i];

        sub_2740F0(def->id, sub_33B6C0(def, section)->id);
    }
}

/* can both teams start in a section? */
static int sub_33C300(int section)
{
    int first = 0, second = 0;
    int i;

    for (i = 0; i < dword_78CC00.numStarts; i++) {
        StartSetup *starts = dword_78CC00.starts;

        if (starts[i].section == section && (starts[i].flags & 0x80))
            first = 1;
        if (starts[i].section == section && (starts[i].flags & 0x100))
            second = 1;
    }
    return first && second;
}

/* the nodes to start from of a section go into its record */
static void sub_33C370(int section, LevelSetup *level)
{
    SectionSetup *out = &level->sections[section];
    int number = section + 1;
    int nodes[16];
    int i, n;

    memset(nodes, 0, sizeof(nodes));
    n = 0;
    for (i = 0; i < dword_78CC00.numStarts; i++) {
        if (dword_78CC00.starts[i].section >= 1) {
            if (n >= 16)
                break;
            if (dword_78CC00.starts[i].section == number && (dword_78CC00.starts[i].flags & 0x80))
                nodes[n++] = dword_78CC00.starts[i].nodeId;
        }
    }
    for (i = 0; i < n; i++)
        out->nodesA[i] = nodes[i];
    memset(nodes, 0, sizeof(nodes));
    n = 0;
    for (i = 0; i < dword_78CC00.numStarts; i++) {
        if (dword_78CC00.starts[i].section >= 1) {
            if (n >= 16)
                break;
            if (dword_78CC00.starts[i].section == number && (dword_78CC00.starts[i].flags & 0x100))
                nodes[n++] = dword_78CC00.starts[i].nodeId;
        }
    }
    for (i = 0; i < n; i++)
        out->nodesB[i] = nodes[i];
}

/* the group that the first result of a section is about */
static EditorGroup *sub_33C480(int section, LevelSetup *level)
{
    int i;

    for (i = 0; i < level->numEdObjectives; i++) {
        EditorObjective *o = &level->edObjectives[i];

        if (level->actions[o->action].unkAC == section && o->type == 1)
            return &level->groups[level->actions[o->results[0]].group];
    }
    return 0;
}

/* a text about a section: its name, two others from the map or general ones */
char *sub_33C4F0(int which, int section)
{
    char buffer[128];
    EditorGroup *group;
    char *text;
    int number;

    if (section == -1)
        section = sub_232100();
    number = section + 1;
    group = sub_33C480(number, &dword_78CC00);
    text = 0;
    switch (which) {
    case 0:
        sprintf(buffer, sub_3D7B0(3035), number);
        text = group ? sub_321480(group, 0) : strFormat("%s", buffer);
        break;
    case 1:
        sprintf(buffer, sub_3D7B0(3035), number);
        text = group ? sub_321480(group, 1) : strFormat("%s", buffer);
        break;
    case 2:
        sprintf(buffer, sub_3D7B0(3036), number);
        text = group ? sub_321480(group, 2) : strFormat("%s", buffer);
        break;
    case 3:
        text = dword_7DE460 > 0 ? sub_3D7B0(3037) : sub_3D7B0(3038);
        break;
    }
    return text;
}

/* a prop is in the last of its rooms whose box holds its middle */
void sub_33C670(Prop *prop)
{
    int i;

    for (i = 0; i < prop->numRooms; i++) {
        float x = prop->centre.x + prop->pos.x;
        float y = prop->centre.y + prop->pos.y;
        float z = prop->centre.z + prop->pos.z;
        Vec3 *box = (Vec3 *)&FIELD(Vec3, &g_rooms[prop->rooms[i]], 0x10);

        if (x >= box[0].x && x <= box[1].x && y >= box[0].y && y <= box[1].y && z >= box[0].z && z <= box[1].z)
            prop->roomNum = prop->rooms[i];
    }
}

/* are all objectives of a kind done? No objectives at all: no */
static int sub_33C710(int kind)
{
    int i;

    for (i = 0; i < dword_765E44->numTexts; i++) {
        EditorGroup *group = &dword_78CC00.groups[dword_765E44->texts[i].group];

        if (dword_765E44->texts[i].unk00 != 3 && group->kind == 7 && group->unk7C == kind)
            return 0;
    }
    return dword_765E44->numTexts != 0;
}

/* which list of goals is used */
static __inline int goalList(void)
{
    int list = -1;

    switch (byte_7DE455) {
    case 3:
        list = 1;
        break;
    case 10:
        list = 0;
        break;
    }
    return list;
}

int sub_33C780(int users, int player)
{
    if (!dword_78CC00.goals[goalList()][player].texts0)
        return 0;
    return sub_33C710(0);
}

int sub_33C7C0(int users, int player)
{
    if (!dword_78CC00.goals[goalList()][player].texts1)
        return 0;
    return sub_33C710(1);
}

/* the conditions of a player: all of them, or one */
int sub_33C810(unsigned char users, int player)
{
    int all = dword_78CC00.goals[goalList()][player].all;
    int i;

    for (i = 0; i < dword_78CC00.numActions; i++) {
        if (dword_78CC00.actions[i].users & users) {
            ScriptState *s = sub_3383A0(i);
            int is = s->run && s->run(s);

            if (all) {
                if (!is)
                    return 0;
            } else if (is)
                return 1;
        }
    }
    return all != 0;
}

static int sub_33C8F0(int users, MissionGoal *goal, int player)
{
    if (goal->texts0 && !sub_33C780(users, player))
        return 0;
    if (goal->texts1 && !sub_33C7C0(users, player))
        return 0;
    if (!sub_33C810(users, player))
        return 0;
    return 1;
}

static int sub_33C960(int users, int player)
{
    MissionGoal *goal = &dword_74C36C->goals[goalList()][player];
    int i;

    if (goal->all)
        return sub_33C8F0(users, goal, player);
    for (i = 0; i < 3; i++)
        if (off_52EE0C[i].reached(users, player))
            return 1;
    return 0;
}

/* a player has reached the goal: the mission ends */
static void sub_33C9E0(int number, int player)
{
    int value = sub_31DC50(number);
    int old = dword_74C36C->unk14C[3];
    int more = value > old;

    dword_74C36C->goals[goalList()][player].reached = 1;
    dword_74C36C->unk14C[3] = more ? value : old;
    dword_7DE45C |= 0x1000000;
    dword_7DE45C |= sub_31DC90(number);
}

void sub_33CA90(void)
{
    int i;

    for (i = 0; i < dword_78CC00.numActions; i++) {
        if (dword_78CC00.actions[i].users & 0x3C) {
            ScriptState *s = sub_3383A0(i);

            if ((s->flags & 0x20) && s->run)
                s->run(s);
        }
    }
    for (i = 2; i < 6; i++) {
        int users = 1 << i;
        MissionGoal *goal = &dword_78CC00.goals[goalList()][i - 2];

        if (!goal->reached && goal->used && sub_33C960(users, i - 2))
            sub_33C9E0(i, i - 2);
    }
}

extern int dword_765E48, dword_765E4C;
extern float dword_765E40;

/* a sound that is louder the more of the players are outside (guess) */
void sub_33CB90(void)
{
    if (dword_765E4C != -1) {
        float inside = 0.0f, all = 0.0f;
        int i;

        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].controller >= 0) {
                if (sub_119B50((Vec3 *)&g_players[i].unk0B4, g_players[i].prop->numRooms, g_players[i].prop->rooms, &g_players[i]))
                    inside += 1.0f;
                all += 1.0f;
            }
        }
        approachValue(&dword_765E40, (float)sqrt(inside / all), 0.025f);
        sub_468A0(&dword_765E48, 0, dword_765E4C, dword_765E40 + 0.3f, 50.0f, 1.0f, 0);
    }
}

void sub_33CC90(void) { sub_33CB90(); }

void sub_33CCA0(void)
{
    sub_33CB90();
    sub_33CA90();
}

/* the clocks run */
void sub_33CCB0(void)
{
    int i;

    for (i = 0; i < dword_765E44->numClocks; i++) {
        ScriptCount *clock = &dword_765E44->clocks[i];

        if (clock->flags & 2)
            clock->value += dword_4E7944;
    }
}

static __inline int anyMet(ScriptObjective *o)
{
    int count = 0;
    int i;

    for (i = 0; i < o->numConditions; i++)
        if (o->states[i] == 2 || o->states[i] == 4)
            count++;
    return count != 0;
}

/* asks the conditions of all objectives, or those that the filter lets through; state 2 and 4: met now, 1 and 3: done with */
void sub_33CD00(int (*filter)(ScriptState *s))
{
    int i, k;

    for (i = 0; i < dword_765E44->numObjectives; i++) {
        ScriptObjective *o = &dword_765E44->objectives[i];
        int *state = &dword_765E44->objectiveStates[i];
        int met = 0, forGood = 0;
        int is;

        if (*state == 1)
            continue;
        for (k = 0; k < o->numConditions; k++) {
            ScriptState *s = sub_3383A0(o->conditions[k]);

            if (filter && !filter(s))
                continue;
            if (o->states[k] != 5) {
                met++;
                continue;
            }
            if (s->run && (s->flags & 0x40) && !s->run(s))
                s->flags &= ~0x40;
            if (s->run && !(s->flags & 0x40)) {
                is = s->run(s);
                if (o->joins[k] == 1 || o->joins[k] == 3) {
                    if (is)
                        is = 0;
                    else
                        is = 1;
                }
                if (!is)
                    continue;
                met++;
                if (is == 2) {
                    if (o->states[k] == 5)
                        o->states[k] = 2;
                    forGood++;
                } else if (o->states[k] == 5)
                    o->states[k] = 4;
            }
        }
        if ((o->joins[0] == 1 || o->joins[0] == 0) && met == o->numConditions)
            is = anyMet(o);
        else if ((o->joins[0] == 3 || o->joins[0] == 2) && met)
            is = anyMet(o);
        else
            continue;
        if (is) {
            for (k = 0; k < o->numConditions; k++) {
                if (o->states[k] == 2)
                    o->states[k] = 1;
                else if (o->states[k] == 4)
                    o->states[k] = 3;
            }
            *state = forGood != o->numConditions ? 3 : 1;
            o->flags |= 1;
        }
    }
}

/* carries out the results of the objectives that were reached */
void sub_33CF80(void)
{
    int i, k;

    for (i = 0; i < dword_765E44->numObjectives; i++) {
        ScriptObjective *o = &dword_765E44->objectives[i];

        if (o->flags & 1) {
            o->flags &= ~1;
            for (k = 0; k < o->numResults; k++) {
                ScriptState *s = findResult(o->results[k]);

                if (s->run)
                    s->run(s);
            }
        }
    }
}

/* the conditions that can be met again */
void sub_33D090(void)
{
    int i, k;

    for (i = 0; i < dword_765E44->numObjectives; i++) {
        ScriptObjective *o = &dword_765E44->objectives[i];

        if (dword_765E44->objectiveStates[i] == 3) {
            for (k = 0; k < o->numConditions; k++) {
                ScriptState *s = sub_3383A0(o->conditions[k]);

                switch (s->type) {
                case 2:
                    if (o->states[k] == 3) {
                        s->flags &= ~2;
                        o->states[k] = 5;
                        dword_765E44->objectiveStates[i] = 5;
                    }
                    break;
                case 0:
                    if (o->states[k] == 3)
                        o->states[k] = 5;
                    break;
                }
            }
        }
    }
}

void sub_33D1B0(void)
{
    sub_33CB90();
    sub_33CCB0();
    sub_33CD00(0);
    sub_33CF80();
    sub_33D090();
    sub_33CA90();
}

/* the prop of a handle; a stale one is cleared */
static __inline Prop *propOfHandle(unsigned int *handle)
{
    if (*handle) {
        Prop *prop = &g_props[*handle >> 22];

        if (prop->id == *handle)
            return prop;
        *handle = 0;
    }
    return 0;
}

/* === doors and switches of the map maker === */
extern SwitchParts unk_52EE20[5];
extern int dword_790948;
void sub_BD4F0(Damage *hit);
void sub_244720(Prop *prop, void *unit);

/* the bit of a part of a model */
#define PART(model, n) ((RoomMesh *)(model))[(n) - (model)->numParts].parts

static __inline SwitchParts *switchParts(int model)
{
    SwitchParts *found = 0;
    int i;

    for (i = 0; i < 5; i++) {
        SwitchParts *p = &unk_52EE20[i];

        if (model == p->model) {
            found = p;
            break;
        }
    }
    return found;
}

SwitchParts *sub_33D1E0(int model)
{
    return switchParts(model);
}

/* a switch: handler 2 */
void sub_33D210(Prop *prop)
{
    Mtx m;

    sub_153240(&m);
    sub_153190(prop->obj->mtx, &m, prop->obj->model->numMatrices);
    prop->flags |= 0x200000;
}

/* shows the parts of a switch that belong to its state */
static void sub_33D250(Prop *prop)
{
    ObjModel *model = prop->obj->model;
    KeyedProp *keyed = prop->keyed;
    SwitchParts *parts = switchParts(prop->modelNum);

    if (parts->hide[2] > -1)
        prop->obj->shownParts |= PART(model, parts->hide[2]);
    if (keyed && S32(keyed, 0x18)) {
        prop->obj->shownParts |= PART(model, parts->hide[0]);
        prop->obj->shownParts &= ~PART(model, parts->hide[1]);
    } else {
        prop->obj->shownParts &= ~PART(model, parts->hide[0]);
        prop->obj->shownParts |= PART(model, parts->hide[1]);
    }
}

void sub_33D330(Prop *prop)
{
    sub_33D250(prop);
}

static __forceinline float absf(float f)
{
    int bits = *(int *)&f & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* is somebody near enough for a door to open? */
static int sub_33D340(Prop *who, Prop *prop, float height)
{
    Door *door;
    int x, y, z;

    if (!who || !prop)
        return 0;
    door = prop->door;
    x = door->range >= absf(who->pos.x - prop->pos.x);
    y = height >= absf((who->centre.y + who->pos.y) - (prop->unk1B4.y + prop->pos.y));
    z = door->range >= absf(who->pos.z - prop->pos.z);
    return x && y && z;
}

int sub_33D430(Prop *who, Prop *prop)
{
    Prop *body = who;

    if (who && who->player && who->player->state == 0x1000)
        body = sub_248910(who);
    return sub_33D340(body, prop, 2.0f);
}

/* the parts of a double door slide apart */
static void sub_33D470(Prop *prop, PartChoice *parts, Door *door, Mtx *m)
{
    sub_153190(prop->obj->mtx, m, prop->obj->model->numMatrices);
    sub_153240(prop->obj->mtx);
    sub_153550((Mtx *)prop->obj->mtx + parts->slide[0], door->open * door->travel, 0.0f, 0.0f);
    sub_153550((Mtx *)prop->obj->mtx + parts->slide[2], 0.0f - door->open * door->travel, 0.0f, 0.0f);
    sub_153550((Mtx *)prop->obj->mtx + parts->slide[1], door->open * door->travel * 2.0f, 0.0f, 0.0f);
    sub_153550((Mtx *)prop->obj->mtx + parts->slide[3], door->open * door->travel * -2.0f, 0.0f, 0.0f);
    if (parts->flags & 1) {
        Mtx *b = (Mtx *)prop->obj->mtx + parts->slide[3];
        Mtx *a = (Mtx *)prop->obj->mtx + parts->slide[1];

        sub_1531D0((Mtx *)prop->obj->mtx + parts->follow[1], a);
        sub_1531D0((Mtx *)prop->obj->mtx + parts->follow[2], a);
        sub_1531D0((Mtx *)prop->obj->mtx + parts->follow[3], a);
        sub_1531D0((Mtx *)prop->obj->mtx + parts->follow[0], a);
        sub_1531D0((Mtx *)prop->obj->mtx + parts->follow[5], b);
        sub_1531D0((Mtx *)prop->obj->mtx + parts->follow[6], b);
        sub_1531D0((Mtx *)prop->obj->mtx + parts->follow[7], b);
        sub_1531D0((Mtx *)prop->obj->mtx + parts->follow[4], b);
    }
}

static __inline PartChoice *partChoice(int model)
{
    PartChoice *found = 0;
    int i;

    for (i = 0; i < 10; i++) {
        PartChoice *p = &dword_52EE98[i];

        if (model == p->model) {
            found = p;
            break;
        }
    }
    return found;
}

/* a door that has moved, and the one linked to it */
void sub_33D630(Prop *prop)
{
    Mtx m;
    Door *door = prop->door;
    PartChoice *parts = partChoice(prop->modelNum);

    sub_153240(&m);
    prop->flags |= 0x200000;
    sub_33D470(prop, parts, door, &m);
    if (door->unk88) {
        Prop *other = propOfHandle((unsigned int *)&door->unk88);

        if (other) {
            parts = &dword_52EE98[parts->other];
            sub_A1DC0(other);
            other->flags |= 0x200000;
            sub_33D470(other, parts, door, &m);
        }
    }
}

/* the sound of a double door, by the kind of level(?) */
void sub_33D6F0(Prop *prop)
{
    Vec3 *pos = sub_A5A60(prop);

    if (sub_45310(pos, 30.0f)) {
        SoundRequest request;
        int id = 3522;

        switch (dword_790948) {
        case 5:
            id = 3521;
            break;
        case 4:
            id = 3520;
            break;
        case 2:
            id = 3519;
            break;
        }
        sub_45390(&request);
        request.range = 30.0f;
        request.volume = 1.1f;
        request.hasPos = 1;
        request.id = id;
        request.pos.x = pos->x;
        request.pos.y = pos->y;
        request.pos.z = pos->z;
        sub_45820(&request);
    }
}

void sub_33D7B0(Prop *prop)
{
    switch (prop->modelNum) {
    case 2281:
    case 2282:
        prop->obj->shownParts |= 2;
        break;
    case 2287:
    case 2288:
        prop->obj->shownParts |= 8;
        break;
    case 2299:
    case 2300:
        prop->obj->shownParts |= 4;
        break;
    case 2293:
    case 2294:
        prop->obj->shownParts |= 1;
        break;
    }
}

/* a new switch */
void sub_33D820(Prop *prop)
{
    sub_33D250(prop);
    if (byte_7DE455 == 10)
        prop->flags |= 0x10;
    prop->flags |= 4;
    S32(prop, 0x9C) |= 0x2028;
    F32(prop, 0x1D8) = 2.5f;
    prop->health = 2.5f;
    sub_9E720(prop, sub_BD4F0);
    sub_A5CE0(prop, 2, sub_33D210);
}

/* lets a prop fall over (guess) */
static void sub_33D890(Prop *prop)
{
    bodyClearFlags(prop->body, 0x800100);
    bodyAddFlags(prop->body, 0x40400000);
}

/* a new door */
void sub_33D8C0(Prop *prop)
{
    Door *door = prop->door;

    prop->obj->shownParts = 1;
    prop->flags |= 0x10;
    F32(prop, 0x1D8) = 2.5f;
    prop->health = 2.5f;
    F32(prop, 0x1DC) = 2.5f;
    sub_9E720(prop, sub_AD910);
    switch (prop->modelNum) {
    case 2267:
    case 2268:
    case 2269:
    case 2270:
    case 2272:
        if (door) {
            S32(door, 0xAC) = 30;
            F32(door, 0x10) = 0.02f;
            F32(door, 0xA8) = 0.0f;
            S32(door, 0xC8) = 0;
        }
        break;
    case 2271:
        if (door) {
            S32(door, 0xAC) = 25;
            F32(door, 0x10) = 0.02f;
            F32(door, 0xA8) = 0.0f;
            S32(door, 0xC8) = 0;
        }
        break;
    }
}

/* the parts that a gun on a stand shows, by its kind and the gun on it, or by the item of the preview */
static int sub_33D980(int type, Prop *prop)
{
    int parts = 0;
    Unit *unit = prop->unit;
    ObjModel *model = prop->obj->model;

    switch (type) {
    case 11:
    case 12:
    case 13:
        parts = PART(model, 1);
        break;
    case 8:
        parts = PART(model, 9) | PART(model, 10);
        break;
    case 9:
        parts = PART(model, 11) | PART(model, 12);
        break;
    case 10:
        parts = PART(model, 13) | PART(model, 14);
        break;
    case 20:
    case 21:
    case 22:
        if (unit) {
            switch (unit->gun->weapon) {
            case 42:
                parts = PART(model, 4);
                break;
            case 52:
            case 64:
                parts = PART(model, 10);
                break;
            case 4:
            case 16:
            case 58:
                parts = PART(model, 18);
                break;
            case 22:
            case 24:
                parts = PART(model, 19);
                break;
            case 10:
                parts = PART(model, 16);
                break;
            case 13:
                parts = PART(model, 17);
                break;
            }
        } else if (dword_778D34 && dword_79094C == 102) {
            switch (dword_778D34->item) {
            case 52:
                parts = PART(model, 17);
                break;
            case 51:
                parts = PART(model, 18);
                break;
            case 50:
                parts = PART(model, 4);
                break;
            }
        }
        break;
    }
    return parts;
}

/* a gun on a stand is put on the ground, or under the ceiling.
   NONMATCHING: the prop of the room is read before the room itself. Differential test: INCOMPLETE with seeds 1, 77 and 5303, no run different (limits, 4 to 7 runs the same, 76% of the code) */
static void sub_33DB60(Prop *prop)
{
    char *data = prop->data;
    void *unit;
    Vec3 dir, hitPos, hitNormal;
    int room;

    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    unit = FIELD(void *, data, 0x1D8);
    prop->pos.y += 1.0f;
    if (!sub_88C60(prop->roomNum, &prop->pos, &dir, 1, &hitPos, &hitNormal, (int)&room, 0, 0, 0)) {
        prop->pos.y = g_rooms[prop->roomNum].half.y + g_roomObjs[prop->roomNum]->pos.y - 1.5f;
    } else {
        prop->roomNum = room;
        prop->pos.x = hitPos.x;
        prop->pos.y = hitPos.y;
        prop->pos.z = hitPos.z;
    }
    sub_244720(prop, unit);
}

static __inline int isBetween(int n, int from, int to) { return n >= from && n <= to; }
void sub_33DC50(Prop *prop)
{
    if (dword_79094C == 100 && isBetween(prop->modelNum, 2213, 2224))
        sub_33DB60(prop);
    if (isBetween(prop->modelNum, 2219, 2224))
        prop->obj->shownParts |= 1;
}

int sub_33DD80(int variant, int item)
{
    return FIELD(int, &word_524F58[item], 0x10 + variant * 0x1C);
}

/* lives of a unit(?) by the model of an item */
int sub_33DDA0(int item, int variant)
{
    int lives = 5;

    switch (FIELD(int, &word_524F58[item], 0x0C + variant * 0x1C)) {
    case 2194:
        lives = 3;
        break;
    case 2195:
    case 2196:
        lives = 5;
        break;
    }
    return lives;
}


/* TileShape.unk0C of a tile (guess): the shown parts, those of part 27 of model 2087 when something of the first list stands on it; for tile set 3 only.
   A switch is a guess: with an if, or with a break at the end of the case, the two copies of the last return (0x33DEB6, 0x33DEBA) stand in the other order */
int sub_33DDE0(MapTile *tile, int tileSet)
{
    int i, parts = 0;

    switch (tileSet) {
    case 3: {
        TileShape *shape = &dword_529510[tile->type];
        float left = tile->x, top = tile->y;
        float right = shape->width + left, bottom = shape->depth + top;
        PlacedList *list = &dword_7844A8->list[0];

        for (i = 0; i < list->total; i++) {
            PlacedEntry *entry = &list->entry[i];
            Vec3 at;

            at.x = entry->x;
            at.y = entry->y;
            at.z = entry->z;
            if (at.x > left && right > at.x && at.y > top && bottom > at.y && tile->z == at.z) {
                ObjModel *model = dword_791D4C[word_78B860[2087]].header;

                if (model)
                    parts = ((RoomMesh *)model - model->numParts)[27].parts;
                break;
            }
        }
    }
    }
    return parts;
}

/* how far a link and a direction agree: the cosine between the line from a node to the other end of the link, and the direction */
static float sub_33DEC0(Vec3 *dir, PathNode *node, PathLink *link)
{
    PathNode *a = &g_pathNodes[link->nodeA], *b = &g_pathNodes[link->nodeB];
    float x = node->pos.x, y = node->pos.y, z = node->pos.z;
    Vec3 to;
    float length;

    to.x = (node->id == a->id ? b->pos : a->pos).x;
    to.y = (node->id == a->id ? b->pos : a->pos).y;
    to.z = (node->id == a->id ? b->pos : a->pos).z;
    x -= to.x;
    y -= to.y;
    z -= to.z;
    length = (z * z) + (y * y) + (x * x);
    if (length > 0.0000001f) {
        float inv = divSqrt(1.0f, length);

        x = inv * x;
        y = inv * y;
        z = inv * z;
    }
    return (dir->z * z) + (dir->y * y) + (dir->x * x);
}

typedef void (*LevelStep)(void);

int  sub_9A120(void);
PathLink *sub_9A130(void);

/* moves a node away from a pick-up, turned to it, and shuts the links that lead the other way.
   NONMATCHING: one store stands in front of the sine instead of behind it. Differential test: INCOMPLETE with seeds 1, 77 and 5303, no run different (limits, 39 runs the same);
   on made-up valid records 1,000 runs the same, all of the code (evidence, not a verdict) */
void sub_33DFC0(PathNode *node, float heading, Vec3 *old)
{
    PathLink *links = sub_9A130();
    Vec3 way;
    PathNode *pickup;
    int i;

    way.x = (float)sin(heading * 0.017453292f);
    way.y = 0.0f;
    way.z = (float)cos(heading * 0.017453292f);
    pickup = 0;
    for (i = 0; i < dword_7B65C0; i++)
        if (g_pathPickupNodes[i].index == node->id) {
            pickup = &g_pathPickupNodes[i];
            break;
        }
    if (pickup) {
        pickup->pos.x = node->pos.x;
        pickup->pos.y = node->pos.y;
        pickup->pos.z = node->pos.z;
        pickup->type = 1;
        pickup->heading = heading;
        node->flags |= 0x10000;
    }
    node->heading = heading;
    old->x = node->pos.x;
    old->y = node->pos.y;
    old->z = node->pos.z;
    node->pos.x = node->pos.x - way.x;
    node->pos.y = node->pos.y - way.y;
    node->pos.z = node->pos.z - way.z;
    for (i = 0; i < sub_9A120(); i++) {
        PathLink *link = &links[i];

        if (link->nodeA != -1 && link->nodeB != -1 && (node->id == g_pathNodes[link->nodeA].id || node->id == g_pathNodes[link->nodeB].id)) {
            if (sub_33DEC0(&way, node, link) < -0.5f)
                link->flags &= ~0x10000;
        }
    }
}

/* the same for a node at a wall(?): the links that lead into it go one way only.
   NONMATCHING: one `mov` stands in front of the sine instead of behind it. Differential test: INCOMPLETE with seeds 1, 77 and 5303, no run different (limits, 58 runs the same) */
void sub_33E110(PathNode *node, float heading, Vec3 *old)
{
    PathLink *links = sub_9A130();
    Vec3 way;
    int i;

    way.x = (float)sin(heading * 0.017453292f);
    way.y = 0.0f;
    way.z = (float)cos(heading * 0.017453292f);
    node->flags |= 0x80000;
    old->x = node->pos.x;
    old->y = node->pos.y;
    old->z = node->pos.z;
    if ((int)heading % 90 == 0) {
        old->x = old->x - way.x * 0.3f;
        old->y = old->y - way.y * 0.3f;
        old->z = old->z - way.z * 0.3f;
    }
    node->heading = heading;
    node->pos.x = node->pos.x - way.x * 2.2f;
    node->pos.y = node->pos.y - way.y * 2.2f;
    node->pos.z = node->pos.z - way.z * 2.2f;
    for (i = 0; i < sub_9A120(); i++) {
        PathLink *link = &links[i];

        if (link->nodeA != -1 && link->nodeB != -1 && (node->id == g_pathNodes[link->nodeA].id || node->id == g_pathNodes[link->nodeB].id)) {
            if (sub_33DEC0(&way, node, link) < -0.6f) {
                if (g_pathNodes[link->nodeA].id != node->id) {
                    int a = link->nodeA;

                    link->nodeA = link->nodeB;
                    link->nodeB = a;
                }
                if (link->flags & 2)
                    link->flags &= ~0x10000;
                else
                    link->flags |= 2;
            }
        }
    }
}


void sub_33E2B0(EditorAction *action, int unused, Vec3 *pos)
{
    PathNode *node = sub_9CCA0(FIELD(short, action, 0x08));

    pos->x = node->pos.x;
    pos->y = node->pos.y;
    pos->z = node->pos.z;
}

/* the same for a door in a wall of tile set 3: moves its setup into the wall */
void sub_33E2E0(int unused, float height, DoorSetup *door)
{
    int tileSet = sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->tileSet;
    float angle = door->heading * 0.017453292f;
    int side = -1;
    Vec3 way;
    float far;

    way.x = (float)sin(angle);
    way.z = (float)cos(angle);
    if (tileSet == 3 && height >= 7.0f && height <= 10.0f) {
        if (height == 7.0f || height == 10.0f)
            side = 1;
        switch (door->type) {
        case 15:
            far = side * 0.7f;
            break;
        case 16:
            far = (float)side;
            break;
        default:
            return;
        }
        door->pos.x += far * way.x;
        door->pos.y += far * 0.0f;
        door->pos.z += far * way.z;
    }
}

/* the section and the filter of an item that lies on the map */
void sub_33E3B0(PickupSetup *setup, SavedItem *item)
{
    ItemDef *def = &word_524F58[item->type];
    short section = item->variant;

    if (section >= 0) {
        int taken = item->unk0A;

        switch (byte_7DE455) {
        case 3:
            if (taken) {
                setup->unk1C[0] = section + 1;
                F32(setup, 0x44) = 0.0f;
                setup->unk1C[6] |= 0x100;
            } else if (def->category == 31)
                setup->filter = 0;
            break;
        case 10:
            if (taken && def->category == 31)
                setup->filter = 0;
            break;
        }
    } else if (def->category == 31)
        setup->filter = 0;
}

/* the set of items of a map or of the settings */
static int sub_33E680(int i, int set)
{
    SavedIds *ids = &sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->characters;

    if (set == 5)
        return ids->item[i];
    return sub_69640()->sets[set].item[i];
}

/* entry number i of the set of items in use */
int sub_33E6C0(int i)
{
    int set;

    if (i == -1)
        return 0;
    if (dword_761404) {
        set = sub_69640()->itemSet;
        if (byte_7DE455 == 10)
            set = sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->itemSet;
        if (set >= 10 && (!netIsActive() || (!netIsClient() && dword_79094C > 100)))
            return sub_33E680(i, set - 10);
        return sub_2D3A30(0)->item[i];
    }
    set = sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->itemSet;
    if (set >= 10)
        return sub_33E680(i, set - 10);
    return unk_518BF8[set + 12].item[i];
}

/* is there a weapon in the place of the set that the action names? (guess) */
int sub_33E780(EditorAction *action)
{
    int i = action->target;
    int kind;

    i -= 17;
    i = sub_33E6C0(i);
    kind = -1;
    if (i)
        kind = dword_4FB190[i].unk04;
    return kind > -1;
}

int sub_33E7B0(EditorAction *action)
{
    int i = action->target;
    int value = 0;

    i -= 23;
    i = sub_33E6C0(i);
    if (i)
        value = S32(&off_4F9BAC[dword_4FA128[i].weapons[1]], 0x14);
    return value != 0;
}

/* the weapon at a place of one of the sets of the player or the map */
static int sub_33E7F0(int i, int set)
{
    if (set == 5)
        return sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->weapons.slot[i].weapon;
    return sub_69640()->weaponSets[set].slot[i].weapon;
}

/* the weapon at a place of the set in use, -1 none */
static int sub_33E830(int i)
{
    MapHeader *header = sub_32A5B0(g_mapData, MAP_CHUNK_HEADER);
    int set;

    if (dword_761404) {
        set = byte_7DE455 == 10 ? header->weaponSet : sub_69640()->weaponSet;
        if (set == 0)
            return -1;
        if (set < 12)
            return sub_2C0290(set)->slot[i].weapon;
        return sub_33E7F0(i, set - 12);
    }
    set = header->weaponSet;
    if (set == 0)
        return -1;
    if (set >= 12)
        return sub_33E7F0(i, set - 12);
    return WEAPON_SETS[set].slot[i].weapon;
}

/* test of an item of the map */
int sub_33E8B0(ItemGroup *item)
{
    return sub_33E830(U16(item, 0x24)) != -1;
}

#define HIT_PROP(hit) FIELD(Prop *, hit, 0x14)

/* what a hit on a prop of the map maker shows */
void sub_33E450(Damage *hit)
{
    Vec3 up, at;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (HIT_PROP(hit)->health > 0.0f && FIELD(int, g_roomObjs[S32(dword_7B0C7C, 0xF54)], 0x8C) == 22) {
        at.x = HIT_PROP(hit)->centre.x + HIT_PROP(hit)->pos.x;
        at.y = HIT_PROP(hit)->centre.y + HIT_PROP(hit)->pos.y;
        at.z = HIT_PROP(hit)->centre.z + HIT_PROP(hit)->pos.z;
        sub_EFBD0(11, 0, &FIELD(Vec3, hit, 0xA8), &up, 0, HIT_PROP(hit), 0.0f, 1);
        sub_EFBD0(44, 0, &at, &up, HIT_PROP(hit), HIT_PROP(hit), 0.0f, 1);
    }
}

/* the steps of a level kind */
void sub_33E530(Player *unused)
{
    int set = sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->tileSet;
    LevelStep step = FIELD(LevelStep, stageGet(set), 0x4C);

    if (step)
        step();
}

/* a character has died: conditions and results of its team */
void sub_33E560(Prop *prop)
{
    Chr *chr = prop->chr;

    if (chr->def) {
        int team = chr->def->team;

        if (team) {
            int i;

            for (i = 0; i < dword_765E44->numConditions; i++)
                if (dword_765E44->conditions[i].s.type == 2 && dword_765E44->conditions[i].s.value == team)
                    dword_765E44->conditions[i].s.flags |= 2;
            for (i = 0; i < dword_765E44->numResults; i++)
                if (dword_765E44->results[i].type == 2 && dword_765E44->results[i].value == team)
                    dword_765E44->results[i].flags |= 2;
        }
    }
}

/* may a team appear? Only when the script has said so, if it has something to say about it */
int sub_33E620(int team)
{
    int waiting = 0;
    int i;

    for (i = 0; i < dword_765E44->numResults; i++) {
        ScriptState *s = &dword_765E44->results[i];

        if (s->value == team && s->type == 2 && s->run == sub_339770) {
            if (s->flags & 4)
                return 1;
            waiting++;
        }
    }
    return waiting == 0;
}

/* is the tile above this place of an item closed, in one of the layers up to its height? */
int sub_33E8D0(SavedItem *item, int layer, int rot, TileShape *shape)
{
    TileShape shapes[4];
    int result = 1;
    struct { int x, y, z; } at;
    ItemPos pos;
    int i;

    tileShapeCopy(shapes, shape);
    at.x = item->x;
    at.y = item->y;
    at.z = item->z;
    pos.x = at.x;
    pos.y = at.y;
    pos.z = at.z;
    for (i = rot; i; i--)
        sub_2FE8C0(&pos.x, &pos.y, &shapes[i], -1);
    at.x = pos.x;
    at.y = pos.y;
    for (i = layer; i < shape->height; i++)
        if (shape->cells[i][shape->width * at.y + at.x] & 0x1000) {
            result = 0;
            break;
        }
    return result;
}

/* is this action a condition or a result of an objective for the kind of game? */
static int sub_33E9B0(int action)
{
    char *at = (char *)g_mapData + sizeof(MapFile);
    char *end = (char *)g_mapData + sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->size;

    while (at < end) {
        MapChunk *chunk = (MapChunk *)at;

        at += sizeof(MapChunk);
        if (chunk->tag == 0xC7766E) {
            EditorObjective *o = (EditorObjective *)at;

            if ((byte_7DE455 != 10 || o->type == 0) && (byte_7DE455 != 3 || o->type == 1)) {
                int i;

                for (i = 0; i < o->conditions.count; i++)
                    if (o->conditions.actions[i] == action)
                        return 1;
                for (i = 0; i < o->numResults; i++)
                    if (o->results[i] == action)
                        return 1;
            }
        }
        at += chunk->size;
    }
    return 0;
}

/* does the script of the map use this group? */
int sub_33EA60(int group)
{
    if (group != -1) {
        char *at = (char *)g_mapData + sizeof(MapFile);
        char *end = (char *)g_mapData + sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->size;
        int action = 0;

        while (at < end) {
            MapChunk *chunk = (MapChunk *)at;

            at += sizeof(MapChunk);
            if (chunk->tag == MAP_CHUNK_ACTION) {
                if (((EditorAction *)at)->group == group && sub_33E9B0(action))
                    return 1;
                action++;
            }
            at += chunk->size;
        }
    }
    return 0;
}

/* test of the items 54 and 55: is there room above, or does the script use it? */
int sub_33EAE0(SavedItem *item, SavedTile *tile)
{
    int result = 1;
    int type = item->type;

    if (type >= 54 && type <= 55) {
        SavedTile *top = tile;
        int z = item->drop + tile->z;
        int mode = byte_7DE455;
        TileShape *shape;
        int last, same;

        if ((mode == 10 || mode == 3) && sub_33EA60(item->variant))
            return 1;
        if (item->drop > 0)
            top = sub_32A770(tile, g_mapData, z);
        shape = &dword_529510[top->type];
        last = top->z + shape->height - 1;
        same = z == last;
        if (!(FIELD(unsigned char, top, 0x0B) & 2)) {
            if (!same && z < last && !sub_33E8D0(item, last - z, tile->rot, shape))
                result = 0;
            else if (same)
                result = 0;
        }
    }
    return result;
}

/* the characters of an edited map: its own ones, or a set that comes with the game */
ChrSet *sub_33EBC0(LevelSetup *level)
{
    int set = level->chrSet;

    if (set >= 12) {
        switch (set - 12) {
        case 5:
            return (ChrSet *)(level->unk150 + 0xE0);
        }
    }
    return &dword_53D2D0[set + 27];
}

/* the numbers of a list in the map file, one byte with the count and four bytes for each */
void sub_33EBF0(ChrSet *out, unsigned char *list)
{
    int i;

    out->count = list[0];
    for (i = 0; i < list[0]; i++)
        out->entry[i].type = *(short *)&list[2 + i * 4];
}


/* is an object of the map used in this kind of game? */
int sub_33EC30(SavedObject *object)
{
    int result = 1;
    int item = U16(object, 0x24) + 56;
    int (*usable)(SavedObject *, int) = (int (*)(SavedObject *, int))sub_2F7770(item)->unk14;

    if (usable && !usable(object, 0))
        result = 0;
    else if (!sub_31D2F0(object->kind))
        result = 0;
    return result;
}

/* is a clock or a counter shown? */
int sub_33EC80(int i)
{
    return !(dword_765E44->clocks[i].flags & 8);
}

int sub_33ECA0(int i)
{
    return !(dword_765E44->counters[i].flags & 8);
}

/* does an objective use this action, and how? */
static int sub_33ECC0(EditorAction *action)
{
    int used = 0;
    LevelSetup *level = sub_6A850(dword_79094C);
    int i;

    for (i = 0; i < level->numEdObjectives; i++) {
        EditorObjective *o = &level->edObjectives[i];

        switch (action->category) {
        case 1:
            used = objectiveStartsWith(action, level->actions, &o->conditions);
            break;
        case 2:
            used = objectiveEndsWith(action, level->actions, o);
            break;
        default:
            continue;
        }
        if (used)
            break;
    }
    return used;
}

char *sub_33ED40(int textId, unsigned short *section)
{
    if (byte_7DE455 != 3)
        return sub_3D7B0(textId);
    return sub_33C4F0(textId, *section);
}

/* the text at the end, by who has won the section */
char *sub_33ED70(int textId)
{
    if (byte_7DE455 == 3) {
        sub_232100();
        if (dword_7DE460 > 0)
            return sub_3D7B0(3037);
        return sub_3D7B0(3038);
    }
    return sub_3D7B0(textId);
}

int sub_2272E0(unsigned short *objective);

/* what an objective is called */
char *sub_33EDA0(unsigned short *objective)
{
    switch (byte_7DE455) {
    default:
        return sub_3D7B0(sub_2272E0(objective));
    case 10:
        return dword_765E44->texts[objective[1]].text;
    case 3:
    {
        int which = dword_7B0C7C->prop->chr->team != 1;

        return sub_33C4F0(which, objective[0]);
    }
    }
}


static __inline int isPlayer(Chr *chr)
{
    return chr && chr->index < g_numPlayers;
}

/* the pick-up of a condition is taken by a character */
static void sub_33EE10(Prop *item, Prop *user, ScriptState *s)
{
    Chr *chr = user->chr;
    Pickup *pickup = item->pickup;

    if (user->chr->team == 2) {
        if (byte_7DE455 != 3)
            goto counts;
        return;
    }
    if (byte_7DE455 == 3) {
        s->unk20 = 1;
        if (!isPlayer(chr))
            item->flags &= ~3;
        chrHitsRemoveKind(&chr->hits, pickup->kind, pickup->type);
    }
counts:
    s->flags |= 0x10;
}

/* the same for one of several: tells the players how many are left */
static void sub_33EE70(Prop *item, ScriptState *s, Prop *user)
{
    Pickup *pickup = item->pickup;
    Chr *chr = user->chr;
    PickupLook *look = sub_BE860(pickup->kind, pickup->type);
    EditorGroup *group = &sub_6A850(dword_79094C)->groups[s->index];

    if (user->chr->team == 2) {
        if (byte_7DE455 != 3)
            goto counts;
        return;
    }
    if (byte_7DE455 == 3)
        s->unk20 = 1;
counts:
    item->flags &= ~3;
    chrHitsRemoveKind(&chr->hits, pickup->kind, pickup->type);
    if (group->hasText[1]) {
        int left = sub_338570(pickup->type, pickup->kind);
        int i;

        for (i = 0; i < g_numPlayers; i++)
            sub_12D350(g_players[i].controller, 2, strFormat("%d %s %s", left, sub_3D7B0(*(int *)look), sub_3D7B0(5730)), 0.0f);
    }
}

/* somebody takes a pick-up: the conditions that wait for it */
void sub_33EF90(Prop *item, Prop *user)
{
    Pickup *pickup;
    int id, i;

    if (!item)
        return;
    pickup = item->pickup;
    if (!pickup)
        return;
    id = NODE_ID(pickup->unk3C);
    for (i = 0; i < dword_765E44->numConditions; i++) {
        ScriptState *s = &dword_765E44->conditions[i].s;

        if (s->type == 1 && s->value == id)
            sub_33EE10(item, user, s);
        else if (s->type == 13 && word_524F58[dword_78CC00.groups[s->index].item].unk08 == pickup->type)
            sub_33EE70(item, s, user);
    }
}

void sub_33F300(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();

    sub_338A90(action, s, level);
    dword_765E44->unkA8 = sub_33ECC0(action);
    s->value = action->unk10;
    switch (action->verb) {
    case 12:
        s->run = sub_339EA0;
        break;
    case 24:
        s->run = sub_339EC0;
        break;
    case 25:
        s->run = sub_339EE0;
        break;
    }
}

void sub_33F380(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();

    sub_338A90(action, s, level);
    dword_765E44->unkA8 = sub_33ECC0(action);
    s->value = action->unk10;
    switch (action->verb) {
    case 3:
        s->run = sub_339F00;
        break;
    case 4:
        s->run = sub_339F20;
        break;
    case 15:
        s->run = sub_339F40;
        break;
    }
}

int sub_33F400(ScriptState *s)
{
    int n = s->index;

    sub_2274C0(dword_765E44->texts[n].number, 0.0f);
    dword_765E44->texts[n].unk00 = 3;
    s->state = 3;
    return 0;
}

int sub_33F440(ScriptState *s)
{
    int n = s->index;

    sub_2276E0(dword_765E44->texts[n].number, 0.0f);
    dword_765E44->texts[n].unk00 = 8;
    s->state = 8;
    return 0;
}

/* a text becomes an objective of the level, unless it is one already */
void sub_33F480(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();
    int known = 0;
    int n = -1;
    int i;

    sub_338A90(action, s, level);
    for (i = 0; i < dword_765E44->numTexts; i++)
        if (dword_765E44->texts[i].group == action->group) {
            n = i;
            known = 1;
            break;
        }
    if (n == -1) {
        EditorGroup *group = &level->groups[action->group];

        strcpy(dword_765E44->texts[dword_765E44->numTexts].text, sub_321480(group, 0));
        sub_3385D0(dword_765E44->texts[dword_765E44->numTexts].text);
        dword_765E44->texts[dword_765E44->numTexts].unk00 = 5;
        dword_765E44->texts[dword_765E44->numTexts].number = dword_765E44->numTexts;
        dword_765E44->texts[dword_765E44->numTexts].group = action->group;
        level->objectiveSetups[dword_765E44->numTexts].objective = dword_765E44->numTexts;
        level->objectiveSetups[dword_765E44->numTexts].text = dword_765E44->numTexts;
        if (level->groups[action->group].unk7C == 0) {
            level->objectiveSetups[dword_765E44->numTexts].type[0] = 0;
            level->objectiveSetups[dword_765E44->numTexts].type[1] = 0;
            level->objectiveSetups[dword_765E44->numTexts].type[2] = 0;
        } else {
            level->objectiveSetups[dword_765E44->numTexts].type[0] = 1;
            level->objectiveSetups[dword_765E44->numTexts].type[1] = 1;
            level->objectiveSetups[dword_765E44->numTexts].type[2] = 1;
        }
        switch (level->groups[action->group].unk88) {
        case 0:
            level->objectiveSetups[dword_765E44->numTexts].active = 0;
            break;
        case 1:
            level->objectiveSetups[dword_765E44->numTexts].active = 1;
            break;
        }
        n = dword_765E44->numTexts++;
    }
    s->index = n;
    s->state = 5;
    if (action->verb == 13)
        s->run = sub_33F440;
    else
        s->run = sub_33F400;
    if (!known) {
        sub_227850(n, n, level->objectiveSetups[n].type[0], level->objectiveSetups[n].type[1], level->objectiveSetups[n].type[2]);
        if (level->objectiveSetups[n].active == 0)
            sub_227620(n);
    }
}

void sub_B76B0(KeyedProp *keyed, int target);

/* a switch sets a gun going for whoever used it, or takes it away again */
static void sub_3391D0(KeyedProp *keyed, Prop *prop)
{
    if (prop) {
        Prop *user = keyed->user;

        if (user) {
            Unit *unit = prop->unit;

            if (keyed->on) {
                if (S32(unit, 0x08) & 0x20)
                    S32(unit, 0x08) = S32(unit, 0x08) & ~0x20 | 1;
                sub_B76B0(keyed, S32(prop, 0x60));
            } else if (unit->unkD8 && unit->unkD8 == user) {
                S32(unit, 0x08) = S32(unit, 0x08) & ~1 | 0x20;
                sub_B7830(keyed, S32(prop, 0x60));
            }
        }
    }
}

/* a switch of the map is used: what the objective with it as a condition does at once */
static void sub_33F0E0(KeyedProp *keyed)
{
    int group, i, k;
    LevelSetup *level;

    if (keyed->key <= 0)
        return;
    group = keyed->key - 1;
    level = sub_6A850(dword_79094C);
    for (i = 0; i < level->numEdObjectives; i++) {
        EditorObjective *o = &level->edObjectives[i];

        if (!o->unk21C)
            continue;
        for (k = 0; k < o->conditions.count; k++) {
            if (level->actions[o->conditions.actions[k]].group == group) {
                EditorAction *action = &level->actions[o->results[0]];
                LevelSetup *now = sub_6A850(dword_79094C);
                int key;
                EditorGroup *target = &now->groups[action->group];

                switch (action->verb) {
                case 24:
                    key = action->group + 1;
                    if (target->item >= 53 && target->item <= 55)
                        sub_3391D0(keyed, propFindByName(key));
                    break;
                case 21:
                    key = action->group + 1;
                    if (target->item >= 53) {
                        if (target->item > 55) {
                            if (target->item == 70)
                                sub_33A310(sub_B2350(key));
                        } else {
                            Prop *prop = propFindByName(key);
                            Unit *unit = prop->unit;

                            if (sub_242EC0(prop))
                                sub_243AE0(unit);
                            else
                                sub_243AB0(unit);
                        }
                    }
                    break;
                }
                return;
            }
        }
    }
}

/* a switch of the map is used by somebody */
void sub_33F270(KeyedProp *keyed, Prop *user)
{
    int i;

    if (user && user->chr->unk9E0 > 0.0f)
        user->chr->unk9E0 = 0.0f;
    if (!(keyed->prop->health <= 0.0f) && !(keyed->flags & 1))
        sub_B80A0(keyed);
    sub_33F0E0(keyed);
    if (keyed->mode == 4 && byte_7DE455 != 3) {
        for (i = 0; i < dword_78CC00.numUnkAC; i++) {
            SwitchSetup *setup = (SwitchSetup *)&dword_78CC00.unkAC[i];

            if (S32(setup, 0) == keyed->key) {
                keyed->delay = setup->holdOn;
                break;
            }
        }
    }
}


/* somebody or something with a name as a target: the place on the ground below */
int sub_33FB50(ScriptTarget *target, int *nodes, Vec3 *points, Prop **props, int n)
{
    Prop *prop = target->prop;
    Vec3 at, middle;
    int room, node;

    if (dword_74C3B0 && dword_74C3B0->count)
        prop->flags |= 0x10;
    if (isBetween(prop->modelNum, 2213, 2224)) {
        Vec3 dir, hitPos, hitNormal;
        int hitRoom;

        dir.x = 0.0f;
        dir.y = -1.0f;
        dir.z = 0.0f;
        sub_88C60(prop->roomNum, &prop->pos, &dir, 1, &hitPos, &hitNormal, (int)&hitRoom, 0, 0, 0);
        at.x = hitPos.x;
        at.y = hitPos.y + 1.0f;
        at.z = hitPos.z;
        room = hitRoom;
    } else {
        Vec3 *pos = &prop->pos;

        room = prop->roomNum;
        at.x = pos->x;
        at.y = prop->pos.y;
        at.z = prop->pos.z;
    }
    middle.x = prop->centre.x + prop->pos.x;
    middle.y = prop->centre.y + prop->pos.y;
    middle.z = prop->centre.z + prop->pos.z;
    if (S32(prop, 0x110) < 0)
        S32(prop, 0x110) = sub_9C0E0(&at, room, 0.0f);
    node = S32(prop, 0x110);
    if (props)
        props[n] = prop;
    if (points) {
        points[n].x = middle.x;
        points[n].y = middle.y;
        points[n].z = middle.z;
    }
    if (nodes)
        nodes[n] = node;
    return n + 1;
}

int sub_338200(ScriptState *s);

/* the script once, with the clocks one tick on, only for the conditions of kind 8 */
void sub_33F730(void)
{
    int old = dword_4E7944;

    dword_4E7944 = 1;
    sub_33CCB0();
    sub_33CD00(sub_338200);
    sub_33CF80();
    sub_33D090();
    sub_33CA90();
    dword_4E7944 = old;
}

/* the last section with something to do */
int sub_33F770(void)
{
    int last = 0;
    int i;

    for (i = 0; i < dword_78CC00.numEdObjectives; i++) {
        EditorObjective *o = sub_33ADF0(i + 1);

        if (o) {
            EditorAction *action = &dword_78CC00.actions[o->action];

            if (o->conditions.count && o->numResults && o->type == 1 && action->unkAC > last)
                last = action->unkAC;
        }
    }
    return last;
}

static __inline int nextSection(int section)
{
    int found = section + 1;
    int i;

    for (i = found; i < dword_78CC00.numSections; i++)
        if (dword_78CC00.sections[i].unk14 == 3) {
            found = i;
            break;
        }
    return found;
}

/* has a section, counted from 1, a target or a place to start? */
static __inline int isSectionUsed(int section)
{
    int used = 0;

    if ((dword_7789F8[section - 1] && dword_7789F8[section - 1]->count) || sub_33C300(section))
        used = 1;
    return used;
}

/* the section after this one.
   NONMATCHING: 9 instructions, 2 without registers: the original keeps the address of the array and the offset apart in the loop of nextSection, and 3 in a register. The search has a value of its own there (0x33F82B);
   that nextSection adds the 1 itself, and that the 1 is added in both, is a guess. No valid record exists for this function. Differential test: INCOMPLETE with seeds 1, 77 and 5303, no run different (instruction limit, 476 runs the same) */
int sub_33F7D0(int section)
{
    int first = section + 1;
    int found = 0, result = 0;
    int i;

    for (i = 0; i < dword_78CC00.numSections; i++) {
        int next = first + i;

        if (next < dword_78CC00.numSections && isSectionUsed(next + 1)) {
            result = next + 1;
            found = 1;
            break;
        }
    }
    if (!found)
        result = nextSection(section);
    return result;
}

/* the conditions of a section that are targets */
static int sub_33F870(LevelSetup *level, int section, EditorAction **list)
{
    int count = 0;
    int i, k;

    for (i = 0; i < level->numEdObjectives; i++) {
        EditorObjective *o = &level->edObjectives[i];

        if (level->actions[o->action].unkAC == section) {
            for (k = 0; k < o->conditions.count; k++) {
                EditorAction *action = &level->actions[o->conditions.actions[k]];

                if (targetKind(action->verb)->wanted(action)) {
                    if (list)
                        list[count] = action;
                    count++;
                }
            }
        }
    }
    return count;
}

/* is the section done? Then its results follow and the groups move on */
int sub_33F980(void)
{
    int section = sub_232100();
    int done = 0;
    int count, i, is, next;

    if (!dword_7789F8[section])
        return 0;
    count = dword_7789F8[section]->count;
    for (i = 0; i < count; i++) {
        ScriptTarget *target = &dword_7789F8[section]->list[i];
        ScriptState *s = sub_3383A0(target->index);

        if (s->state != 1 || s->unk20) {
            if (s->unk20) {
                s->unk20 = 0;
                if (byte_7DE402 > 0) {
                    sub_33BD50(section + 1);
                    sub_33C2B0(section + 1);
                }
            }
        }
        if (sub_33B000(target))
            done++;
    }
    next = section + 1;
    is = dword_7789F8[section]->unk08 ? done != 0 : done == count;
    if (is) {
        sub_33B040(section);
        if (next != dword_78CC00.numSections && byte_7DE402 > 0)
            sub_33C2B0(sub_33F7D0(section));
    }
    return is;
}

/* memory for the sections of a mission */
static void sub_33FCD0(LevelSetup *level)
{
    int starts = sub_33AD50();
    int goals = sub_33F770();
    int i;

    level->numSections = starts > goals ? starts : goals;
    level->sections = memAlloc(ROUND16(level->numSections * sizeof(SectionSetup)), 1);
    dword_7789F8 = memAlloc(ROUND16(level->numSections * sizeof(ScriptTargets *)), 1);
    for (i = 0; i < level->numSections; i++) {
        int count = sub_33F870(level, i + 1, 0);

        if (count) {
            dword_7789F8[i] = memAlloc(16, 1);
            dword_7789F8[i]->list = memAlloc(ROUND16(count * sizeof(ScriptTarget)), 1);
        }
    }
}

/* a section in which nobody can start becomes a copy of the next one.
   NONMATCHING: as in sub_33F7D0; with the test for 3 written twice in nextSection this one matches. Differential test: INCOMPLETE with seeds 1, 77 and 5303, no run different (instruction limit, 35 runs the same) */
void sub_33AF40(void)
{
    int i;

    for (i = 0; i < dword_74C36C->numSections - 1; i++) {
        SectionSetup *setup = &dword_74C36C->sections[i];

        if (setup->unk14 != 3) {
            dword_78CECC[setup->unk04].state = 5;
            *setup = dword_74C36C->sections[nextSection(i)];
        }
    }
}

/* the sections of the mission from the places to start and the objectives */
void sub_33FD90(LevelSetup *level)
{
    int i;

    if (byte_7DE455 != 3)
        return;
    sub_33FCD0(level);
    for (i = 0; i < level->numSections; i++) {
        int section = i + 1;

        if (sub_33C300(section)) {
            SectionSetup *setup = &level->sections[i];
            int count = sub_33F870(level, section, 0);

            if (count) {
                EditorAction **actions = memAlloc(ROUND16(count * sizeof(EditorAction *)), 0);
                Prop **props = memAlloc(ROUND16(count * sizeof(Prop *)), 0);

                sub_33F870(level, section, actions);
                sub_33AE50(actions, props, count, section);
                memFree(props);
                memFree(actions);
            }
            setup->unk04 = i;
            setup->unk08 = 0;
            setup->unk0C = 1;
            setup->unk10 = 2;
            setup->unk14 = 3;
            sub_33C370(i, level);
            if (byte_7DE402 > 0)
                sub_33BFA0(section);
        }
    }
    sub_33AF40();
}

/* does an objective use anything that belongs to this group? */
int sub_3409E0(int group)
{
    int found = 0;
    LevelSetup *level = sub_6A850(dword_79094C);
    int i;

    for (i = 0; i < level->numActions; i++) {
        EditorAction *action = &level->actions[i];

        if (action->group == group && sub_33ECC0(action)) {
            found = 1;
            break;
        }
    }
    return found;
}

void sub_340AE0(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();
    int i;

    sub_338A90(action, s, level);
    s->index = -1;
    for (i = 0; i < dword_765E44->numClocks; i++)
        if (dword_765E44->clocks[i].group == action->group)
            s->index = i;
    if (s->index == -1) {
        s->index = dword_765E44->numClocks;
        dword_765E44->clocks[dword_765E44->numClocks].group = action->group;
        dword_765E44->clocks[dword_765E44->numClocks].value = 0;
        dword_765E44->clocks[dword_765E44->numClocks].flags = 0;
        if (level->groups[action->group].unk88 == 1)
            dword_765E44->clocks[dword_765E44->numClocks].flags |= 4;
        dword_765E44->clocks[dword_765E44->numClocks].flags |= sub_3409E0(action->group) ? 0 : 8;
        dword_765E44->clocks[dword_765E44->numClocks].def = &level->groups[action->group];
        dword_765E44->numClocks++;
    }
    s->value = dword_4E8CEC * action->unk10;
    switch (action->verb) {
    case 12:
        s->run = sub_339C50;
        break;
    case 24:
        s->run = sub_339C80;
        break;
    case 25:
        s->run = sub_339CB0;
        break;
    }
}

void sub_340C70(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();
    int i;

    sub_338A90(action, s, level);
    s->index = -1;
    for (i = 0; i < dword_765E44->numClocks; i++)
        if (dword_765E44->clocks[i].group == action->group)
            s->index = i;
    if (s->index == -1) {
        s->index = dword_765E44->numClocks;
        dword_765E44->clocks[dword_765E44->numClocks].group = action->group;
        dword_765E44->clocks[dword_765E44->numClocks].value = 0;
        dword_765E44->clocks[dword_765E44->numClocks].flags = 0;
        if (level->groups[action->group].unk88 == 1)
            dword_765E44->clocks[dword_765E44->numClocks].flags |= 4;
        dword_765E44->clocks[dword_765E44->numClocks].flags |= sub_3409E0(action->group) ? 0 : 8;
        dword_765E44->clocks[dword_765E44->numClocks].def = &level->groups[action->group];
        dword_765E44->numClocks++;
    }
    switch (action->verb) {
    case 5:
        s->run = sub_339CE0;
        break;
    case 6:
        s->run = sub_339D00;
        break;
    case 15:
        s->run = sub_339D20;
        break;
    }
}

void sub_340E00(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newCondition();
    int i;

    sub_338A90(action, s, level);
    s->index = -1;
    for (i = 0; i < dword_765E44->numCounters; i++)
        if (dword_765E44->counters[i].group == action->group)
            s->index = i;
    if (s->index == -1) {
        s->index = dword_765E44->numCounters;
        dword_765E44->counters[s->index].group = action->group;
        dword_765E44->counters[s->index].value = 0;
        dword_765E44->counters[s->index].flags = 0;
        if (level->groups[action->group].unk88 == 1)
            dword_765E44->counters[s->index].flags |= 4;
        {
            int group = action->group;
            int found = sub_3409E0(group);

            dword_765E44->counters[s->index].flags |= found ? 0 : 8;
        }
        dword_765E44->counters[s->index].def = &level->groups[action->group];
        dword_765E44->numCounters++;
    }
    s->value = action->unk10;
    switch (action->verb) {
    case 12:
        s->run = sub_339D50;
        break;
    case 23:
        s->run = sub_339D80;
        break;
    case 24:
        s->run = sub_339DB0;
        break;
    case 25:
        s->run = sub_339DE0;
        break;
    }
}

void sub_340FC0(EditorAction *action, LevelSetup *level)
{
    ScriptState *s = newResult();
    int i;

    sub_338A90(action, s, level);
    s->index = -1;
    for (i = 0; i < dword_765E44->numCounters; i++)
        if (dword_765E44->counters[i].group == action->group)
            s->index = i;
    if (s->index == -1) {
        s->index = dword_765E44->numCounters;
        dword_765E44->counters[s->index].group = action->group;
        dword_765E44->counters[s->index].value = 0;
        dword_765E44->counters[s->index].flags = 0;
        if (level->groups[action->group].unk88 == 1)
            dword_765E44->counters[s->index].flags |= 4;
        {
            int group = action->group;
            int found = sub_3409E0(group);

            dword_765E44->counters[s->index].flags |= found ? 0 : 8;
        }
        dword_765E44->counters[s->index].def = &level->groups[action->group];
        dword_765E44->numCounters++;
    }
    s->value = action->unk10;
    switch (action->verb) {
    case 3:
        s->run = sub_339E10;
        break;
    case 4:
        s->run = sub_339E40;
        break;
    case 15:
        s->run = sub_339E70;
        break;
    }
}

/* does an action of a section belong to this group, counted from 1? */
int sub_340360(PropSetup *setup)
{
    EditorAction *actions = sub_6A850(dword_79094C)->actions;
    int own = sub_33AD50();
    int goals = sub_33F770();
    int sections = MAX(own, goals);
    int group = setup->unk00 - 1;
    int i, k;

    if (group >= 0) {
        for (i = 0; i < sections; i++) {
            EditorObjective *o = sub_33ADF0(i + 1);

            for (k = 0; k < o->conditions.count; k++)
                if (actions[o->conditions.actions[k]].group == group)
                    return 1;
        }
    }
    return 0;
}

static void sub_340400(Prop *prop, PropSetup *setup)
{
    if (prop->kind != 0x400000 && prop->kind != 0x10000000) {
        if (netIsActive()) {
            sub_33D890(prop);
        } else if (byte_7DE455 == 3) {
            if (sub_340360(setup))
                sub_33D890(prop);
        }
    }
}

/* a new object of the map maker: how much it takes and what it shows */
void sub_340470(Prop *prop, PropSetup *setup)
{
    int flags;

    switch (prop->modelNum) {
    case 2225: case 2226: case 2227: case 2228: case 2229: case 2230:
        prop->flags |= 0x10;
        F32(prop, 0x1D8) = 2.5f;
        prop->health = 2.5f;
        prop->obj->shownParts = 1;
        if (setup) {
            setup->bodyKind = 8;
            setup->unk54 = -1;
            setup->unk58 = 0x200F00;
            sub_6AFB0(prop, setup);
        }
        sub_9E720(prop, sub_AE830);
        break;
    case 2243: case 2244: case 2245: case 2246: case 2247: case 2248:
        flags = 0;
        prop->flags |= 0x10;
        F32(prop, 0x1D8) = 2.5f;
        prop->health = 2.5f;
        prop->flags09C |= 0x400;
        if (prop->modelNum == 2245 || prop->modelNum == 2246) {
            prop->obj->shownParts = 2;
            F32(prop, 0x1DC) = F32(prop, 0x1D8) * 0.6f;
            sub_9E720(prop, sub_BD650);
        } else {
            prop->obj->shownParts = 1;
            F32(prop, 0x1DC) = F32(prop, 0x1D8);
            flags = 0x200;
        }
        if (setup) {
            setup->bodyKind = 4;
            setup->unk54 = -1;
            setup->unk58 = flags | 0x200D00;
            sub_6AFB0(prop, setup);
        }
        break;
    case 2231: case 2232: case 2233: case 2234: case 2235: case 2236:
        flags = 0;
        prop->flags |= 0x10;
        F32(prop, 0x1D8) = 2.5f;
        prop->health = 2.5f;
        if (prop->modelNum == 2233 || prop->modelNum == 2234) {
            prop->obj->shownParts = 2;
            F32(prop, 0x1DC) = F32(prop, 0x1D8) * 0.6f;
            sub_9E720(prop, sub_BD650);
        } else {
            prop->obj->shownParts = 1;
            flags = 0x200;
            F32(prop, 0x1DC) = F32(prop, 0x1D8);
        }
        F32(prop, 0x1DC) = F32(prop, 0x1D8);
        prop->flags09C |= 0x40;
        if (setup) {
            if (prop->modelNum == 2232)
                setup->bodyKind = 1;
            setup->bodyKind = 7;
            setup->unk54 = -1;
            setup->unk58 = flags | 0x200D00;
            sub_6AFB0(prop, setup);
        }
        break;
    case 2237: case 2238: case 2239: case 2240: case 2241: case 2242:
        if (prop->modelNum == 2239 || prop->modelNum == 2240)
            prop->obj->shownParts = 2;
        prop->flags |= 0x10;
        prop->flags09C |= 0x1000000;
        F32(prop, 0x1D8) = 2.5f;
        prop->health = 2.5f;
        if (setup) {
            setup->bodyKind = 2;
            setup->unk54 = -1;
            setup->unk58 = 0x200D00;
            sub_6AFB0(prop, setup);
        }
        sub_9E720(prop, sub_ABF70);
        sub_A5CE0(prop, 1, sub_ABB50);
        break;
    }
    if (dword_79094C == 100)
        sub_340400(prop, setup);
}

/* a new gun on a stand of one kind: the parts it shows */
void sub_340740(Prop *prop)
{
    ObjModel *model = prop->obj->model;
    int parts = 0;
    int type = -1;
    TypeDef *def;
    int i;

    if (prop->unit)
        type = prop->unit->type;
    else if (dword_778D34 && dword_79094C == 102)
        type = word_524F58[dword_778D34->item].variant[dword_784020].unk04;
    def = getTypeDef(type);
    for (i = 0; i < def->numParts; i++)
        parts |= PART(model, def->parts[i].weight);
    prop->obj->shownParts |= parts | sub_33D980(type, prop);
}

/* the same for the other kind */
void sub_3407E0(Prop *prop)
{
    float m[16];
    ObjModel *model = prop->obj->model;
    int type = -1;
    int parts = 0;

    if (dword_79094C == 100 && isBetween(prop->modelNum, 2213, 2224))
        sub_33DB60(prop);
    sub_153240(m);
    if (dword_79094C == 102) {
        UnitDef *def;
        int i;

        if (dword_778D34)
            type = word_524F58[dword_778D34->item].variant[dword_784020].unk04;
        def = sub_242C00(type);
        if (S32(def, 0x10) > -1)
            parts |= PART(model, S32(def, 0x10));
        if (def->unk20 > -1)
            parts |= PART(model, def->unk20);
        if (def->unk24 > -1)
            parts |= PART(model, def->unk24) | def->unk8C | def->unk7C;
        parts |= def->unk84;
        for (i = 0; i < S32(def, 0x30); i++)
            parts |= PART(model, S32(def, 0x34 + i * 12));
        prop->obj->shownParts |= parts;
        if (def->onBreak)
            def->onBreak(prop);
    }
}
