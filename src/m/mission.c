/* Mission scripts of the map maker: objectives made of conditions and results (both are actions), the groups of tiles,
   items and objects they refer to, and the texts that describe them. 0x31D9E0-0x329DE0 was one source file: its static
   functions with private register conventions and dword_76306C are used all over the range. */
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "draw.h"
#include "game.h"
#include "texture.h"
#include "menu.h"
#include "text.h"
#include "system.h"
#include "maths.h"
#include "menulook.h"
#include "maptiles.h"
#include "mapcalls.h"
#include "menucalls.h"
#include "mapview.h"

void sub_31D4C0(int object, void (*chosen)(Menu *), void (*other)(Menu *));
void sub_325140(Menu *menu);

extern int dword_52E6A8[][13];
int mapCountObject(EditorGroup *obj, int variant);
int snprintf(char *, unsigned int, const char *, ...);

extern MenuDef off_52E9C8[];


typedef struct ActionText {     /* 32 bytes, 4 entries */
    int   type;
    int   unk04, unk08, unk0C;
    int   unk10, unk14, unk18;
    int   unk1C;
} ActionText;

typedef struct MissionType {    /* 68 bytes */
    int   unk00;
    int   unk04;                /* 0x04 the page of the conditions has another button */
    void (*added)(Menu *);      /* 0x08 */
    int   text;                 /* 0x0C why it is not available */
    int (*available)(void);     /* 0x10 */
    void (*done)(EditorAction *);   /* 0x14 */
    void (*list)(int kind, void (*callback)(Menu *));   /* 0x18 lines for what is there, sub_328850 */
    void *screen;               /* 0x1C */
    void *nextScreen;           /* 0x20 after the conditions, when it is new */
    void *editScreen;           /* 0x24 its first page */
    int   max;                  /* 0x28 objectives of this type */
    int   maxConditions;        /* 0x2C */
    int   conditionsText;       /* 0x30 there can be no more */
    int   maxResults;           /* 0x34 */
    int   resultsText;          /* 0x38 */
    int   removeText;           /* 0x3C added to the question before one is removed */
    unsigned char conditionFlags, resultFlags;  /* 0x40 GroupKind.flags that are allowed, 0 = all */
    unsigned char unk42, unk43;
} MissionType;
ASSERT_SIZE(MissionType, 68);

typedef struct CategoryInfo {   /* 52 bytes, by EditorAction.category */
    int   titles[2];            /* 0x00 heading of the list by mission type, 0 = none: sub_3268C0 */
    int   text;                 /* 0x08 */
    int   full[2];              /* 0x0C why there can be no more, by mission type */
    int (*size)(int type);      /* 0x14 bytes in the map file */
    unsigned int colour, colour2;   /* 0x18 */
    int   unk20[5];
} CategoryInfo;
ASSERT_SIZE(CategoryInfo, 52);

/* help for the lines of the tree, 36 bytes, by mission type (sub_3268C0, sub_326990) */
typedef struct TreeHelp {
    int   heading[3];           /* 0x00 by category */
    int   unk0C;
    int   objective;            /* 0x10 */
    int   condition;            /* 0x14 */
    int   result;               /* 0x18 */
    int   userAction;           /* 0x1C */
    int   user;                 /* 0x20 */
} TreeHelp;
ASSERT_SIZE(TreeHelp, 36);

/* where a line of the tree hangs on its parent, 24 bytes; one for each level, sub_31EE30 */
typedef struct TreePos { float x, y; } TreePos;
typedef struct TreeNode {
    int   kind;                 /* 0x00 -1 = none, 0 a dot, 1 a plus, 2 a minus */
    TreePos pos;                /* 0x04 */
    unsigned int colour;        /* 0x0C */
    void *object;               /* 0x10 an EditorAction, or what toggle takes */
    void (*toggle)(void *object);   /* 0x14 opens or closes the branch */
} TreeNode;
ASSERT_SIZE(TreeNode, 24);

typedef void (*LineClick)(Menu *menu, int category, int type, void *object);
typedef void (*LineUpdate)(Menu *menu, void *object);

/* saved lights of a group */
typedef struct GroupLights { TileLight own; TileLight tiles[10]; } GroupLights;

/* the list of objectives of type 1 on the screen, lines that move when their order changes; sub_324370 */
typedef struct ObjectiveMark {  /* 32 bytes */
    float y, shown;             /* 0x00 */
    float target;               /* 0x08 */
    float height;               /* 0x0C */
    int   step;                 /* 0x10 1 or -1 */
    int   number;               /* 0x14 EditorAction.unkAC at the last look */
    EditorAction *action;       /* 0x18 */
    int   moving;               /* 0x1C */
} ObjectiveMark;
ASSERT_SIZE(ObjectiveMark, 32);
typedef struct ObjectiveMarks {
    ObjectiveMark mark[8];
    int   placed;               /* 0x100 to be placed anew */
    void (*move)(ObjectiveMark *);              /* 0x104 */
    void (*swap)(ObjectiveMark *);              /* 0x108 */
    void (*start)(ObjectiveMark *, float *);    /* 0x10C */
} ObjectiveMarks;
ASSERT_SIZE(ObjectiveMarks, 272);

/* verbs that are allowed for some items: people, item 67, items 53-55 (the meaning of the rows is a guess); [1] for user 1 */
typedef struct ItemVerbs { int unk00; int conditions[2]; int results[2]; } ItemVerbs;
ASSERT_SIZE(ItemVerbs, 20);

/* extra test for a kind of action */
typedef struct KindCheck { int kind; int (*check)(EditorAction *); int unk08; } KindCheck;

static EditorAction *dword_762F98;      /* the objective being edited, by its first action */
extern int   dword_778D3C, dword_77D840;
static int   dword_76307C;
extern int   dword_783A1C;
extern int   dword_783A50, dword_783A18;
static EditorUser *dword_7630A8;                 /* the user to remove */
extern void *dword_7630B0;
extern EditorAction *dword_7630AC;
extern ActionText  unk_52E948[4];
extern MissionType unk_52E8C0[];
extern CategoryInfo dword_52E6BC[];
extern TreeHelp dword_52E818[];
extern TreeNode dword_783A20[2];
static int dword_763068;                        /* the cursor is in the tree */
static float dword_763074[2];                   /* y of the last line of each level */
static int dword_763080;                        /* draw, not only measure */
static int dword_763084;                        /* level */
static Rect flt_7630B8;
extern MenuDef off_52E9D8[], off_52E9E8[];
extern int dword_52E6AC[];
extern GroupKind dword_52E0B8[];
extern KindCheck unk_52E5B4[3];
extern MenuDef off_52EA28[], off_52EA18[], off_52EA08[];
static int dword_76306C;
extern int       dword_763070;
extern GroupLights unk_77D860[];
extern char      unk_778D40[][64];              /* name shown, second name, text */
extern ItemPos   word_782E60[];
extern int dword_52E5D8[], dword_52E640[];      /* texts of EditorAction.verb: category 1 and 2 */
extern int dword_762FA0[50];
extern MenuDef off_52DE4C[];

void  sub_322D40(EditorAction *action);         /* removes it */
extern ItemVerbs unk_52E578[3];
int   sub_323690(EditorAction *action);
static ObjectiveMarks *dword_7630B4;
static float unk_763088[8];                     /* the places of the marks */
extern MenuDef off_52E9F8[];
#define SWAP(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))   /* as in src/a/prims.c */
extern MenuDef off_52E8B0[];
int   sub_3257A0(EditorGroup *group, int unused);
void  sub_326480(Menu *menu, int unused, int type, EditorAction *action);
void  sub_319E60(), sub_31AD90(), sub_31A600();
void  sub_326550(Menu *menu, int category, int type);
void  sub_328D20(Menu *menu);         /* it matches or not with the number of declarations in sight */

/* has the map file room for n more parts of the chosen kind of group? */
static __inline int kindHasSpaceFor(int n)
{
    int (*size)(int, int) = dword_52E0B8[dword_763070].size;

    if (size && !sub_300670(size(dword_763070, n)))
        return 0;
    return 1;
}

/* calls f(argument) if it has */
static __inline void kindRunIfRoomFor(Menu *menu, void (*f)(Menu *), Menu *argument, int n)
{
    if (kindHasSpaceFor(n)) {
        if (f && argument)
            f(argument);
    } else {
        sub_2FB750(menu);
    }
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

static __inline float tableSin(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

GroupKind *groupKindGet(int i) { return &dword_52E0B8[i]; }

static int kindRemovable(int kind) { return !(dword_52E0B8[kind].flags & 0x10); }

/* the action with this number */
static __inline EditorAction *actionFindNumber(int n)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action->unkAC == n)
            return action;
    }
    return 0;
}

/* number of groups of a kind */
static int sub_31D9F0(int kind)
{
    int i, n = 0;

    for (i = 0; i < dword_7844A8->numGroups; i++)
        n += dword_7844A8->groups[i].kind == kind;
    return n;
}

EditorAction *sub_31DA50(void) { return dword_762F98; }

void sub_31DA60(void) { dword_783A50 = dword_7844A8->numGroups; }

int sub_31DA80(void) { return dword_783A50; }

void sub_31DA90(void) { dword_783A18 = dword_7844A8->numGroups + dword_7844A8->numObjects; }

int sub_31DAB0(int i) { return dword_783A18 + i; }

int sub_31DA30(void)
{
    return dword_7844A8->numObjects != 0;
}

static int sub_31DAC0(int type)
{
    int i, n = 0;

    for (i = 0; i < dword_7844A8->numObjectives; i++)
        n += dword_7844A8->objectives[i].type == type;
    return n;
}

/* is there room for another action of this category? */
int missionCanAddAction(int category)
{
    int i, max, n = 0;

    for (i = 0; i < dword_7844A8->numActions; i++)
        if (dword_7844A8->actions[i].category == category)
            n++;
    switch (category) {
    case 0:
        max = 30;
        break;
    case 1:
        max = 50;
        break;
    case 2:
        max = 50;
        break;
    default:
        max = 0;
        break;
    }
    return n < max;
}

int sub_31DB70(EditorAction *action)
{
    int result = 0;

    if ((action->category == 1 || action->category == 2) && action->type == 2) {
        int kind = dword_7844A8->objects[action->target].kind;

        if (kind == 2 || kind == 4 || kind == 3)
            result = 1;
    }
    return result;
}

int sub_31DBC0(int target)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++)
        if (dword_7844A8->actions[i].group == target && dword_7844A8->actions[i].unkA8 != 1)
            return 0;
    return 1;
}

int  sub_31F6E0(EditorAction *action, int index);
void sub_31F700(Menu *menu), sub_329D60();

static ActionText *actionTextFind(int type)
{
    ActionText *result = 0;
    int i;

    for (i = 0; i < 4; i++) {
        if (unk_52E948[i].type == type) {
            result = &unk_52E948[i];
            break;
        }
    }
    return result;
}

int sub_31DC10(int type) { return actionTextFind(type)->unk10; }

int sub_31DC50(int type) { return actionTextFind(type)->unk14; }

int sub_31DC90(int type) { return actionTextFind(type)->unk18; }

unsigned char sub_31DCD0(int *in)
{
    unsigned char bits = in[4] ? 4 : 0;

    bits |= in[3] ? 2 : 0;
    bits |= in[1] ? 8 : 0;
    bits |= in[2] ? 1 : 0;
    return bits;
}

void sub_31DD10(int *out, unsigned char bits)
{
    out[2] = bits & 1;
    out[3] = (bits >> 1) & 1;
    out[4] = (bits >> 2) & 1;
    out[1] = bits & 8;
}

/* is there an action for this user and for team "team"? (the meaning of the bits is a guess) */
static int sub_31DD40(int user, int team)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++)
        if ((dword_7844A8->actions[i].users & (1 << (team + 2))) && (dword_7844A8->actions[i].users & (1 << user)))
            return 1;
    return 0;
}

int sub_31DDA0(void)
{
    int i, j;

    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *objective = &dword_7844A8->objectives[i];

        for (j = 0; j < objective->numResults; j++) {
            EditorAction *action = &dword_7844A8->actions[objective->results[j]];

            if (action->type == 7 && !dword_7844A8->groups[action->group].unk7C)
                return 1;
        }
    }
    return 0;
}

void sub_31DE30(int *flag) { *flag = !*flag; }

static void sub_31DE40(void *user, int *n, int *type)
{
    int i, j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            if (user == &dword_7844A8->user[i][j]) {
                *type = i;
                *n = j + 2;
                return;
            }
        }
    }
}

void sub_31DE80(void) { dword_7630A8 = 0; }

int sub_31DE90(int kind, int full)
{
    return full ? 352 : 200;
}

int sub_31DEB0(int kind, int full)
{
    int size = full ? 352 : 200;

    switch (kind) {
    case 14:
        return size + 200;
    case 7:
    case 9:
        return size + 64;
    }
    return size;
}

int sub_31DEE0(int kind, int full)
{
    return full ? 372 : 220;
}

int sub_31DF00(int mode)
{
    int result = 752;

    switch (mode) {
    case 1:
        result = 1304;
        break;
    }
    return result;
}

int sub_31DF20(void) { return 200; }

void sub_31DF30(Menu *item) { sub_72560(item, &item->unkE4); }

void sub_31DF50(int v)
{
    dword_762F98 = 0;
    dword_778D3C = 0;
    dword_77D840 = 0;
    dword_783A1C = 1;
    dword_76307C = v;
}

/* says why there can be no further action of this category */
static void sub_31DF80(int category, Menu *menu)
{
    int type = category == 0 ? dword_7844A8->mission : 0;

    sprintf(dword_7844A8->text, sub_3D7B0(dword_52E6BC[category].full[type]), unk_52E8C0[type].max);
    sub_7A270(menu, dword_7844A8->text, 0);
}

Menu *missionTypeSelect(Menu *item)
{
    MissionType *type = &unk_52E8C0[item->item];
    int text;

    dword_7844A8->mission = item->item;
    if (type->available) {
        text = type->text;
        if (!type->available())
            return sub_7A270(item, sub_3D7B0(text), 0);
    }
    return sub_79B70(item->parent, off_52EA28);
}

void sub_31E040(Menu *menu)
{
    sub_79B70(menu->parent, off_52E9C8);
}

/* group n was removed: the actions of type 15 that refer to it by EditorGroup.unk7C get the new number, or go too when they refer to none */
static void sub_31E060(int n, int renumber, int remove)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action->type == 15) {
            EditorGroup *group = &dword_7844A8->groups[action->group];

            if (renumber) {
                if (group->unk7C > n)
                    group->unk7C--;
                else if (group->unk7C == n)
                    group->unk7C = -1;
            }
            if (remove && group->unk7C < 0)
                sub_322D40(action);
        }
    }
}

/* actions used by any of "who" lose the users in "mask" */
void missionClearUsers(int who, int mask)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];
        if ((action->users & who) && (action->users & mask))
            action->users &= ~mask;
    }
}

void sub_31E160(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *objective = &dword_7844A8->objectives[i];

        if (objective->conditions.count == 1) {
            EditorAction *condition = &dword_7844A8->actions[objective->conditions.actions[0]];
            EditorAction *result = &dword_7844A8->actions[objective->results[0]];

            if (condition->type == 8 && condition->verb == 19 && result->unkA8 == 1 && result->type == 2 && result->verb == 17) {
                dword_7844A8->unk00284 = objective->action;
                return;
            }
        }
    }
}

int sub_31E1F0(int target)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];
        if ((action->category == 1 || action->category == 2) && action->type == 2 &&
            action->target == target && action->unkA8 != 1)
            return 1;
    }
    return 0;
}

int objectiveEndsWith(EditorAction *action, EditorAction *actions, EditorObjective *obj)
{
    int result = 0;
    int i;

    for (i = 0; i < obj->numResults; i++) {
        if (action == &actions[obj->results[i]]) {
            result = 1;
            break;
        }
    }
    return result;
}

int objectiveStartsWith(EditorAction *action, EditorAction *actions, ObjectiveConditions *obj)
{
    int result = 0;
    int i;

    for (i = 0; i < obj->count; i++) {
        if (action == &actions[obj->actions[i]]) {
            result = 1;
            break;
        }
    }
    return result;
}

/* is an action part of an objective? */
static int sub_31E2F0(EditorAction *action)
{
    int i;

    if ((action->verb == 19 && action->group == -1) || (action->users & 0x3C))
        return 1;
    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *objective = &dword_7844A8->objectives[i];

        switch (action->category) {
        case 1:
            if (objectiveStartsWith(action, dword_7844A8->actions, &objective->conditions))
                return 1;
            break;
        case 2:
            if (objectiveEndsWith(action, dword_7844A8->actions, objective))
                return 1;
            break;
        }
    }
    return 0;
}

int sub_31E380(EditorAction *action)
{
    return dword_7844A8->groups[action->group].amount > 0;
}

int sub_31E3B0(EditorAction *action)
{
    EditorGroup *group = &dword_7844A8->groups[action->group];

    if (action->verb != 9)
        return mapCountObject(group, action->group) > 0;
    return mapCountObject(group, action->group) >= group->amount;
}

int sub_31E400(EditorAction *action)
{
    return dword_7844A8->groups[action->group].tiles.count > 0;
}

void *sub_31E430(void)
{
    memFree(dword_7630B0);
    return dword_7630B0;
}

int sub_31E450(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++)
        if (&dword_7844A8->actions[i] == dword_7630AC)
            return 0;
    return 1;
}

/* which of the items 5 and 6 are on the map for an objective */
/* NONMATCHING: the address of the action is worked out between the two stores in the original, 2 instructions.
   Constants, calls and stores compared. Differential test INCOMPLETE (seeds 1, 77, 5303). */
static void sub_31E490(EditorObjective *objective, int *found)
{
    EditorAction *action = &dword_7844A8->actions[objective->action];
    MapTile *tile = dword_78400C;
    MapItem *item;

    found[0] = found[1] = 0;
    for (; tile; tile = tile->next) {
        for (item = tile->items; item; item = item->next) {
            if (item->type == 5 && item->number == action->unkAC)
                found[0] = 1;
            else if (item->type == 6 && item->number == action->unkAC)
                found[1] = 1;
        }
    }
}

/* is there another objective of type 1 with the same number? */
static int sub_31E510(EditorObjective *objective)
{
    EditorAction *action = &dword_7844A8->actions[objective->action];
    int i;

    if (objective->type != 1)
        return 0;
    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *other = &dword_7844A8->objectives[i];

        if (other->type == 1 && other != objective && dword_7844A8->actions[other->action].unkAC == action->unkAC)
            return 1;
    }
    return 0;
}

static int sub_31E590(int verb, EditorObjective *objective)
{
    int i;

    for (i = 0; i < objective->conditions.count; i++)
        if (dword_7844A8->actions[objective->conditions.actions[i]].verb == verb)
            return 1;
    return 0;
}

static int sub_31E5E0(EditorAction *action)
{
    int result = 0;
    EditorGroup *group = &dword_7844A8->groups[action->group];

    switch (action->verb) {
    case 8:
        result = mapCountItemsOf(group->item);
        break;
    case 9:
        result = group->amount;
        break;
    }
    return result;
}


/* how many times a condition can be met */
static int sub_31E620(EditorAction *action)
{
    EditorGroup *group = &dword_7844A8->groups[action->group];
    int result;

    switch (action->verb) {
    case 0:
    case 3:
    case 4:
    case 7:
        result = 1;
        break;
    case 1:
    case 2:
        result = group->amount;
        break;
    case 8:
    case 9:
        result = sub_31E5E0(action);
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

static int sub_31E680(EditorGroup *group)
{
    int result = 0;

    switch (group->kind) {
    case 0:
    case 1:
        result = 1;
        break;
    case 3:
        result = group->amount;
        break;
    case 13:
        result = mapCountItemsOf(group->item);
        break;
    }
    return result;
}

int sub_31E6E0(int objective)
{
    int n = 0;
    EditorObjective *p = &dword_7844A8->objectives[objective];
    int i;

    for (i = 0; i < p->conditions.count; i++)
        n += sub_31E620(&dword_7844A8->actions[p->conditions.actions[i]]);
    return n;
}

static int sub_31E7E0(int objective, EditorAction *action)
{
    int result = 0;
    ObjectiveConditions *p = &dword_7844A8->objectives[objective].conditions;
    int i;

    if (action->category == 1 && (action->users & 2)) {
        for (i = 0; i < p->count; i++) {
            if (&dword_7844A8->actions[p->actions[i]] == action) {
                result = 1;
                break;
            }
        }
    }
    return result;
}

/* may the action be added to the objective being edited? (at most 10 steps) */
static int sub_31E850(EditorAction *action, int category)
{
    int n;

    if (!dword_762F98)
        return 1;
    if (dword_762F98->unkAC < 1 || category != 1 || sub_31E7E0(dword_762F98->objective, action))
        return 1;
    n = sub_31E620(action);
    return sub_31E6E0(dword_762F98->objective) + n <= 10;
}

int objectiveHasAction(int action, int objective)
{
    EditorObjective *obj = &dword_7844A8->objectives[objective];
    int i;

    if (obj->type != 1)
        return 0;
    for (i = 0; i < obj->conditions.count; i++)
        if (obj->conditions.actions[i] == action)
            return 1;
    return 0;
}

/* index of an action; 0 means the one being edited */
int actionIndex(EditorAction *action)
{
    int i;

    if (!action)
        action = dword_762F98;
    for (i = 0; i < dword_7844A8->numActions; i++)
        if (&dword_7844A8->actions[i] == action)
            return i;
    return -1;
}

/* the extra test of a kind, if it has one */
static KindCheck *kindCheck(int kind)
{
    int i;

    for (i = 0; i < 3; i++) {
        KindCheck *check = &unk_52E5B4[i];

        if (check && check->kind == kind)
            return check;
    }
    return 0;
}

/* what is wrong with an action, one bit for each reason */
static int sub_31E950(EditorAction *action)
{
    GroupKind *kind = &dword_52E0B8[action->type];
    int result = sub_31E2F0(action) ? 0 : 0x40;
    KindCheck *check = kindCheck(action->type);

    if (!check || check->check(action))
        result &= ~0x80;
    else
        result |= 0x80;
    if (kind->flags & 1) {
        if (!sub_2FE520(action->group))
            result |= 0x10;
        else if ((action->category == 1 || action->category == 2) && action->type == 2 &&
                 !dword_7844A8->objects[action->target].numTargets)
            result |= 0x20;
    }
    if (kind->unk38)
        result |= kind->unk38(action);
    return result;
}

int sub_31EA10(EditorAction *action)
{
    int result = 0;
    EditorAction *other = &dword_7844A8->actions[dword_7844A8->groups[action->group].unk7C];

    if (other->category == 1 && ((1 << other->verb) & 1))
        result = 0x1000;
    return result;
}

void sub_31EA60(void)
{
    EditorAction *action = dword_7844A8->editAction;

    if (action->objective > -1) {
        MissionType *type = &unk_52E8C0[dword_7844A8->objectives[action->objective].type];
        if (type->done)
            type->done(action);
    }
    if (!dword_7630AC)
        dword_7630AC = action;
}

/* the picture of a kind of item, faded with the screen */
static void sub_31EAB0(Menu *menu, Rect *rect, int kind)
{
    float y = dword_7BA188 * 0.5f + rect->y0;

    if (y >= 0.0f && y <= (float)dword_4E8CF4)
        sub_2BF4E0(unk_52E948[kind - 3].unk14, (int)(rect->x1 - dword_7BA038 * 3.0f), (int)y, (int)(dword_7BA038 * 3.3333333f),
                   (int)(dword_7BA188 * 5.0f), menu->alpha);
}

/* the pulsing mark beside a line; the squares of the wave and the colour are as in the original */
void sub_31EB40(float x, float y, float alpha)
{
    if (y >= 0.0f && y <= (float)dword_4E8CF4) {
        float t = (float)(dword_7DE318 % 120) * 0.0083333338f;
        float wave = (tableSin((t * t) * 6.2831855f - 1.5707964f) * 0.5f) + 0.5f;

        sub_1ED50(texGetId(0));
        wave = wave * wave * 100.0f;
        sub_81CE0(x, y, x + 16.0f, y + 20.0f, 36,
                  colourScaleAlpha((((unsigned int)(wave + 127.0f) << 24) | (((unsigned int)(wave + 10.0f) & 0xFF) << 16) |
                              (((unsigned int)(wave + 10.0f) & 0xFF) << 8)) | ((unsigned int)(alpha * 127.0f) & 0xFF), alpha));
    }
}

static void sub_31EC90(Menu *menu)
{
    switch (dword_7844A8->helpState) {
    case 1:
        sub_314BD0(menu, 1);
        break;
    default:
        sub_74990(menu, 0, sub_3D7B0(6694), 0, 0);
        break;
    }
}

/* button that removes an action */
void sub_31ECD0(Menu *menu, EditorAction *action)
{
    if (action && (!action->category || action->type != 8) && kindRemovable(action->type)) {
        sub_74990(menu, 3, sub_3D7B0(dword_52E6BC[action->category].text), 0, 0);
        if (menu->buttons & 0x80) {
            MissionType *type = &unk_52E8C0[dword_7844A8->objectives[action->objective].type];
            char *question, *full, *text;
            int n;

            if (g_language == 1)
                question = strFormat("%s \"%s\" ?", sub_3D7B0(2719), action->name);
            else
                question = strFormat("%s '%s'?", sub_3D7B0(2719), action->name);
            full = strFormat("%s \n %s", question, sub_3D7B0(type->removeText));
            n = strlen(sub_3D7B0(type->removeText));
            text = n ? full : question;
            strcpy(dword_7844A8->text, text);
            dword_7844A8->editAction = action;
            sub_7A080(menu, dword_7844A8->text, (MenuCallback)sub_31EA60, 0);
        }
    }
}

/* the square of a node and its reaction */
static __inline void nodeRect(Rect *rect, TreeNode node, float size)
{
    rect->x0 = node.pos.x - size;
    rect->y0 = node.pos.y - size;
    rect->x1 = node.pos.x + size;
    rect->y1 = node.pos.y + size;
}

/* hangs a line on its level of the tree: a line from (x, y) to x1. Its node waits in dword_783A20; the one that waited there is drawn now,
   over the lines that touch it. Kind -1 only draws the last one. */
void sub_31EE30(Menu *menu, int kind, void *object, void (*toggle)(void *), float x, float y, float x1, unsigned int colour)
{
    TreeNode node, old;
    Rect rect;
    TreeNode *slot;
    unsigned int light, alpha;
    int icon, tex;
    float size;

    if (dword_763080 && y >= 0.0f && y <= (float)dword_4E8CF4) {
        node.kind = kind;
        node.pos.x = x;
        node.pos.y = y;
        node.colour = colour;
        node.object = object;
        node.toggle = toggle;
        if (kind >= 0)
            sub_1AFA0(x, y, x1, y, colour);
        slot = &dword_783A20[dword_763084];
        if (slot->kind >= 0) {
            old = *slot;
            slot->kind = kind;
            slot->pos = node.pos;
            slot->colour = colour;
            slot->object = object;
            slot->toggle = toggle;
            node = old;
        } else {
            *slot = node;
            node.kind = -1;
        }
        if (node.kind >= 0) {
            Rect area;

            light = node.colour;
            icon = -1;
            size = 0.0f;
            alpha = (unsigned int)(menu->alpha * 127.0f) & 0xFF;
            switch (node.kind) {
            case 0:
                size = 2.0f;
                icon = 3;
                break;
            case 1:
                size = 5.0f;
                icon = 0;
                break;
            case 2:
                size = 5.0f;
                icon = 0;
                break;
            }
            nodeRect(&rect, node, size);
            nodeRect(&area, node, size * 2.0f);
            if (node.kind && dword_763068 && menuCursorInRect(&area)) {
                if (menu->buttons & 0x10) {
                    if (node.toggle)
                        node.toggle(node.object);
                    else
                        ((EditorAction *)node.object)->unk18 = 1 - ((EditorAction *)node.object)->unk18;
                    sub_746D0(menu);
                }
                light = sub_154E90(node.colour, 1.4f);
            }
            tex = texGetId(icon);
            sub_1ED50(tex);
            sub_1B7B0(rect.x0, rect.y0, rect.x1, rect.y1, 0, 0, g_texTable->info[tex].width * 16, g_texTable->info[tex].height * 16, light);
            if (node.kind == 2) {
                sub_1B090((int)(rect.x0 + 2.0f), (int)node.pos.y, (int)rect.x1, (int)node.pos.y, alpha);
            } else if (node.kind == 1) {
                sub_1B090((int)(rect.x0 + 2.0f), (int)node.pos.y, (int)rect.x1, (int)node.pos.y, alpha);
                sub_1B090((int)node.pos.x, (int)(rect.y0 + 3.0f), (int)node.pos.x, (int)(rect.y1 - 1.0f), alpha);
            }
        }
    }
}

int objectiveMaxUnkAC(void)
{
    int result = 0;
    int i;

    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *obj = &dword_7844A8->objectives[i];
        if (obj->type == 1) {
            EditorAction *action = &dword_7844A8->actions[obj->action];
            if (result < action->unkAC)
                result = action->unkAC;
        }
    }
    return result;
}

static EditorObjective *sub_31F270(int n)
{
    return &dword_7844A8->objectives[actionFindNumber(n)->objective];
}

/* swaps the items of objectives n and n + step */
static void sub_31F2C0(int n, int step)
{
    int other = n + step;
    MapTile *tile;
    MapItem *item;

    for (tile = dword_78400C; tile; tile = tile->next) {
        for (item = tile->items; item; item = item->next) {
            if (item->type == 5 || item->type == 6) {
                if (item->number == other)
                    item->number = n;
                else if (item->number == n)
                    item->number = other;
            }
        }
    }
}

/* the nearest number to n that no objective has; the search covers the possible steps from 1 - n on */
static int sub_31F310(int n)
{
    int count = dword_7844A8->unk041DC;
    int best = count;
    int i;

    for (i = 0; i < count; i++) {
        int step = i + 1 - n;

        if (!actionFindNumber(step + n) && absf((float)best) > absf((float)step))
            best = step;
    }
    return best + n;
}

/* an objective is removed: its items lose the number and the later ones move up */
static void sub_31F3C0(EditorAction *action)
{
    MapTile *tile;
    MapItem *item;

    for (tile = dword_78400C; tile; tile = tile->next) {
        for (item = tile->items; item; item = item->next) {
            if (item->type == 5 || item->type == 6) {
                if (item->number > action->unkAC)
                    item->number--;
                else if (item->number == action->unkAC)
                    item->number = -1;
            }
        }
    }
}

int sub_31F410(void)
{
    int value = dword_762F98->unkAC;
    int i, n = 0;

    for (i = 0; i < dword_7844A8->numActions; i++)
        if (dword_7844A8->actions[i].unkAC == value)
            n++;
    return n > 1 ? value : 0;
}

static __inline int isNear(float a, float b, float distance)
{
    if (distance > absf(a - b))
        return 1;
    return 0;
}

/* moves a mark towards its place */
void sub_31F450(ObjectiveMark *mark)
{
    mark->number = mark->action->unkAC;
    if (mark->moving) {
        float step = 1.0f / (float)dword_4E8CEC;
        int arrived;

        step *= (float)dword_4E7944;
        step *= 128.0f;
        arrived = isNear(mark->shown, mark->target, step);
        mark->shown += (float)mark->step * step;
        mark->moving = !arrived;
    }
}

/* places the marks of the objectives in a column */
static void sub_31F4E0(ObjectiveMarks *marks, float *places, float top, float height)
{
    int i;

    for (i = 0; i < dword_7844A8->unk041DC; i++) {
        marks->mark[i].height = height + 26.620001f;
        marks->mark[i].y = (float)(marks->mark[i].action->unkAC - 1) * (height + 26.620001f) + top;
        places[i] = marks->mark[i].y;
        marks->mark[i].shown = marks->mark[i].y;
    }
    marks->placed = 0;
}

void sub_31F550(ObjectiveMark *mark, float *places)
{
    mark->step = mark->shown > places[mark->action->unkAC - 1] ? -1 : 1;
    mark->target = places[mark->action->unkAC - 1];
    mark->moving = 1;
}

static ObjectiveMark *sub_31F5A0(EditorAction *action, ObjectiveMarks *marks)
{
    ObjectiveMark *result = 0;
    int i;

    for (i = 0; i < dword_7844A8->unk041DC; i++) {
        if (marks->mark[i].action == action) {
            result = &marks->mark[i];
            break;
        }
    }
    return result;
}

void sub_31F5E0(Menu *item)
{
    sub_74840(item);
    sub_74990(item, 1, sub_3D7B0(6695), 0, 0);
    sub_74990(item, 0, sub_3D7B0(6694), item->parent->item < 0, 0);
}

void sub_31F640(Menu *item)
{
    dword_7844A8->unk00244 = item->item;
    sub_746D0(item);
}

/* calls a function for every action that is switched on in the menu, or with "all" for the others too */
static void sub_31F660(Menu *menu, int all, void (*f)(EditorAction *, EditorAction *))
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        MenuItem *item = menuFindItem(menu, i + 2);

        if (item) {
            EditorAction *objective = (EditorAction *)item->current;

            if (objective || all) {
                if (!all)
                    objective = dword_762F98;
                f(objective, &dword_7844A8->actions[i]);
            }
        }
    }
}

int sub_31F6E0(EditorAction *action, int index)
{
    return (action->users & (1 << dword_76306C)) != 0;
}

/* a new action of category 1, at most 50; or says why not */
void sub_31F700(Menu *menu)
{
    int i, count = 0;

    for (i = 0; i < dword_7844A8->numActions; i++)
        if (dword_7844A8->actions[i].category == 1)
            count++;
    if (count < 50) {
        dword_7844A8->unk11484 = 1;
        dword_778D3C = 0;
        dword_783A1C = 1;
        dword_77D840 = 0;
        dword_762F98 = 0;
        dword_76307C = 1;
        sub_79B70(menu->parent, off_52EA18);
    } else {
        sub_31DF80(1, menu);
    }
}

/* sets EditorAction.unk1C from the flags of the condition */
int sub_31F7D0(EditorAction *action, int index)
{
    int result = 0;
    EditorObjective *objective = &dword_7844A8->objectives[dword_762F98->objective];
    int i;

    for (i = 0; i < objective->conditions.count; i++) {
        if (index == objective->conditions.actions[i]) {
            unsigned char flag = objective->conditions.unk30[i];

            result = 1;
            action->unk1C = flag == 1 || flag == 3;
        }
    }
    return result;
}

/* takes the results out that may not be removed */
static void sub_31F850(EditorObjective *objective)
{
    int i, n = 0;

    for (i = 0; i < objective->numResults; i++)
        if (!kindRemovable(dword_7844A8->actions[objective->results[i]].type))
            objective->results[n++] = objective->results[i];
    objective->numResults = n;
}

int sub_31F8D0(void)
{
    EditorObjective *objective = &dword_7844A8->objectives[dword_762F98->objective];
    int result = 0;
    int i;

    for (i = 0; i < objective->numResults; i++) {
        if (!kindRemovable(dword_7844A8->actions[objective->results[i]].type)) {
            result = 1;
            break;
        }
    }
    return result;
}

static __inline EditorObjective *currentObjective(void)
{
    return &dword_7844A8->objectives[dword_762F98->objective];
}

/* is the objective full? With a menu, says so */
/* NONMATCHING: objective and mission type are in each other's registers.
   Constants, calls and stores compared. Differential test INCOMPLETE (seeds 1, 77, 5303). */
static int sub_31F950(Menu *menu, int category)
{
    if (dword_762F98) {
        EditorObjective *objective = currentObjective();
        int conditions = category == 1;
        MissionType *type = &unk_52E8C0[objective->type];
        int count = conditions ? objective->conditions.count : objective->numResults;
        int max = conditions ? type->maxConditions : type->maxResults;

        if (count >= max) {
            if (menu) {
                max = conditions ? type->maxConditions : type->maxResults;
                sprintf(dword_7844A8->text, sub_3D7B0(conditions ? type->conditionsText : type->resultsText), max);
                sub_7A270(menu, dword_7844A8->text, 0);
            }
            return 1;
        }
    }
    return 0;
}

/* switches the highlighted line off again when the objective is full (1) or has too many steps (2) */
static int sub_31FA00(Menu *menu, int category)
{
    int n = 0;
    MenuItem *current = 0;
    MenuItem *item = menu->items;
    int line = menu->item - (category == 1 ? 2 : 1);
    EditorAction *action = &dword_7844A8->actions[line];
    MissionType *type = &unk_52E8C0[dword_7844A8->mission];

    for (; item; item = item->next) {
        if (action && item->unkB4 == 4) {
            if (item == menu->list)
                current = item;
            else if (item->numOptions > 0 && action->category == category)
                n += item->current != 0;
        }
    }
    if (n >= type->maxConditions && current && current->current == 1) {
        sub_75430(current, 0);
        return 1;
    }
    if (!sub_31E850(action, category) && current && current->current == 1) {
        sub_75430(current, 0);
        return 2;
    }
    return 0;
}

/* why there can be no further group of a kind */
static char *sub_31FAF0(GroupKind *kind)
{
    char *text = dword_7844A8->text;

    if (kind->flags & 0x80)
        sprintf(text, sub_3D7B0(2982), kind->max, sub_3D7B0(kind->text));
    else
        strcpy(text, sub_3D7B0(kind->fullText));
    return text;
}

int groupKindHasFlag(int unused, int kind, int flag)
{
    return (dword_52E0B8[kind].flags & flag) || !flag;
}

/* may a kind be used in the objective being edited, or in the mission as a whole?
   Both callers of the original push a third argument (0x328463, 0x32A2A8), as for the neighbour 0x31FB50, and this function never reads it. With three parameters the
   compiler writes the body into 0x328350, where the original keeps the call. The old style of definition, which allows such a call, is a guess */
int sub_31FB70(category, kind)
int category;
int kind;
{
    int allowed = 0;
    MissionType *type;

    if (!dword_762F98) {
        type = &unk_52E8C0[dword_7844A8->mission];
        switch (category) {
        case 1:
            allowed = type->conditionFlags;
            break;
        case 2:
            allowed = type->resultFlags;
            break;
        }
        return (dword_52E0B8[kind].flags & allowed) || !allowed;
    }
    type = &unk_52E8C0[dword_7844A8->objectives[dword_762F98->objective].type];
    switch (category) {
    case 1:
        allowed = type->conditionFlags;
        break;
    case 2:
        allowed = type->resultFlags;
        break;
    }
    if (dword_52E0B8[kind].flags & 0x10)
        return 0;
    return (dword_52E0B8[kind].flags & allowed) || !allowed;
}

Menu *sub_31FC20(Menu *item)
{
    dword_76306C = item->item;
    return sub_79B70(item->parent, off_52EA08);
}

static __inline int userIndex(int type, EditorUser *user)
{
    int i;

    for (i = 0; i < 4; i++)
        if (&dword_7844A8->user[type][i] == user)
            return i;
    return -1;
}

/* goes to the screen of a user (page 0x52EA08) */
void sub_31FC50(Menu *menu, int unused, int type, EditorUser *user)
{
    dword_7844A8->mission = type;
    menu->parent->item = userIndex(dword_7844A8->mission, user) + 2;
    dword_76306C = menu->parent->item;
    sub_79B70(menu->parent->parent, off_52EA08);
}

/* a user is added */
Menu *sub_31FCD0(Menu *menu)
{
    EditorUser *user = &dword_7844A8->user[dword_7844A8->mission][menu->item - 2];

    user->unk04 = 1;
    user->unk00 = 1;
    user->flags |= 1;
    showHelp(24);
    user->flags &= ~1;
    dword_76306C = menu->item;
    return sub_79B70(menu->parent, off_52EA08);
}

/* the user with this flag */
EditorUser *sub_31FD60(unsigned char flag, int *type, int *n)
{
    EditorUser *result = 0;
    int i, j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            EditorUser *user = &dword_7844A8->user[i][j];

            if (user->flags & flag) {
                *n = j;
                result = user;
                *type = i;
                break;
            }
        }
    }
    return result;
}

/* screen: the users of a mission type */
void sub_31FDC0(Menu *menu)
{
    int title = dword_52E6AC[dword_7844A8->mission];
    int i;

    sub_75B70(0x8400, sub_3D7B0(title), 50.0f, 0, sub_361710);
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x28000);
    for (i = 2; i < 6; i++) {
        int used = dword_7844A8->user[dword_7844A8->mission][i - 2].unk04;
        char *text = sub_3D7B0(used ? unk_52E948[i - 2].unk08 : unk_52E948[i - 2].unk0C);

        sub_79D60(text, i, 0x800, 0.0f, used ? sub_31FC20 : sub_31FCD0, 0);
        if (used)
            sub_716D0(215);
        else
            sub_716D0(214);
    }
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 0.0f, sub_361710, 0);
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
    menu->unk218 |= 4;
}

/* may the item be chosen for the group? */
int sub_31FF30(int item)
{
    ItemDef *def = &word_524F58[item];

    if (dword_763070 == 0)
        return (def->flags & (dword_762F98 && (dword_762F98->users & 2) ? 0x20 : 0x10)) != 0;
    if (dword_763070 == 1)
        return (def->flags & (dword_762F98 && (dword_762F98->users & 2) ? 0x80 : 0x40)) != 0;
    return 0;
}

static int sub_31FFB0(int item)
{
    return word_524F58[item].category == dword_7844A8->unk0020C && item >= 53 && (item <= 55 || item == 70);
}

void sub_31FFF0(Menu *menu)
{
    dword_7844A8->state = 2;
    sub_2FB0B0();
}

void sub_320010(Menu *menu)
{
    dword_7844A8->state = 5;
    sub_2FB0B0();
}

/* start choosing tiles for the group of the current action */
void groupPickTiles(void)
{
    EditorAction *action = dword_7844A8->editAction;
    EditorGroup *group = &dword_7844A8->groups[action->group];
    MapTile *tile = dword_78400C;
    int i;

    dword_7844A8->state = 6;
    for (; tile; tile = tile->next)
        for (i = 0; i < group->tiles.count; i++)
            if (tile == group->tiles.tile[i].tile)
                tile->flags |= 2;
    sub_2FB0B0();
}

int sub_3200A0(EditorAction *action)
{
    if (action->category == 1 && !((1 << action->verb) & 1))
        return 1;
    return 0;
}

/* menu lines for the actions that pass a test and whose kind has one of the flags */
/* its caller (unknown) is not written yet, so the compiler leaves it out; with a test caller it equals the original */
static void sub_3200D0(void *callback, int (*test)(EditorAction *), int flags)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (test(action) && (dword_52E0B8[action->type].flags & flags)) {
            sub_79D60(action->name, i, 0x800, 0.0f, callback, 0);
            sub_795B0(0.2f);
        }
    }
}

void sub_320160(Menu *item)
{
    if (!sub_71DE0(item) && (dword_52E0B8[dword_763070].flags & 1) && item->item > -1)
        sub_3170A0(item->item);
}

void sub_3201A0(Menu *item)
{
    if (sub_74760(item) && (dword_52E0B8[dword_763070].flags & 1))
        sub_32DBA0();
}

int sub_3201D0(void)
{
    if (dword_7844A8->editAction->group > -1) {
        int placed = sub_2FE520(dword_7844A8->editAction->group);
        EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];

        if (group->unk7C && (placed || group->unk7C != 1))
            return 0;
    } else if (dword_7844A8->editAction->target <= -1 || dword_7844A8->objects[dword_7844A8->editAction->target].numTargets) {
        return 0;
    }
    return 1;
}

/* what is wrong with the group or the object of the current action, in two lines */
void sub_320250(Menu *menu, MenuItem *line, Rect *rect)
{
    float x, y, width;
    int text = 0;
    int second = 0;
    int colour, shadow;

    x = dword_7BA038 * 2.0f + rect->x0;
    y = rect->y0;
    width = rect->x1 - dword_7BA038 * 3.0f - rect->x0;
    sub_75F60(menu, line, &colour, &shadow);
    if (dword_7844A8->editAction->group > -1) {
        EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];
        int placed = sub_2FE520(dword_7844A8->editAction->group);

        text = (placed != 0) + 2950;
        switch (group->unk7C) {
        case 0:
            second = 2948;
            break;
        case 1:
            second = placed ? 0 : 2949;
            break;
        }
    } else if (dword_7844A8->editAction->target > -1) {
        text = 2990;
        if (!dword_7844A8->objects[dword_7844A8->editAction->target].numTargets)
            second = 2948;
    }
    switch (dword_7844A8->editAction->type) {
    case 13:
        second = word_524F58[dword_7844A8->groups[dword_7844A8->editAction->group].item].text;
        break;
    case 3:
        second = 3031;
        break;
    }
    textSetFont(sub_70EF0(menu, 0));
    sub_42420(sub_3D7B0(text), width, 2);
    {
        char *wrapped = textWrap(sub_3D7B0(text), width);

        sub_41E30(x, y, wrapped, colour, shadow);
        y = textHeight(wrapped) + y;
    }
    textSetFont(sub_70EF0(menu, 0x100));
    if (second) {
        sub_40AD0(sub_3D7B0(second), width, 0);
        sub_41E30(x, y, sub_3D7B0(second), 0x7F503C7F, 0x14140A32);
    }
    textSetScale(1.0f, 1.0f, 1.0f);
}

static __inline int groupItem(EditorGroup *group, EditorAction *action)
{
    if (group->item > -1)
        return group->item;
    if (!action)
        return -1;
    return action->type == 3 ? 69 : -1;
}

/* at most 10.8 units high, in the middle */
static __inline void pictureBox(Rect *box, Rect *rect)
{
    float height = dword_7BA188 * 10.799999f;

    box->x0 = rect->x0;
    box->x1 = rect->x1;
    box->y0 = rect->y0;
    box->y1 = rect->y1;
    if (box->y1 - rect->y0 > height) {
        float middle = (rect->y1 - rect->y0) * 0.5f + rect->y0;
        float half = height * 0.5f;

        box->y0 = middle - half;
        box->y1 = half + middle;
    }
}

/* picture of the item of the current action's group */
void sub_320460(Menu *menu, MenuItem *line, Rect *rect)
{
    EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];
    int item = groupItem(group, dword_7844A8->editAction);
    Rect box;

    pictureBox(&box, rect);
    sub_315E50(menu->alpha, sub_757E0(line), &box.x0, sub_315D20(item), word_524F58[item].unk04, 0xA0A0A20, mapCountItemsOf(item));
}

/* picture of the object the current action is aimed at */
void sub_320580(Menu *menu, MenuItem *line, Rect *rect)
{
    Rect box;

    pictureBox(&box, rect);
    sub_315E50(menu->alpha, sub_757E0(line), &box.x0, sub_81C10(66), editorObjectModel(dword_7844A8->editAction->target), 0xA0A0A20, 0);
}

/* back to the map, to place the group or to select it */
void sub_320660(void)
{
    EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];
    int id = group - dword_7844A8->groups;

    if (sub_2FE520(id) && dword_7844A8->editAction->type != 13) {
        sub_2FF9D0(id);
        dword_7844A8->state = 1;
    } else {
        dword_7844A8->newItem.type = group->item;
        dword_7844A8->newItem.unk08 = 0;
        dword_7844A8->newItem.variant = id;
        sub_316D80();
        dword_7844A8->state = 0;
    }
    sub_2FB0B0();
}

void sub_320720(void)
{
    int id = &dword_7844A8->groups[dword_7844A8->editAction->group] - dword_7844A8->groups;

    if (sub_2FE520(id)) {
        sub_2FFA50(id);
        dword_7844A8->state = 4;
    } else {
        dword_7844A8->newItem.type = 70;
        dword_7844A8->newItem.unk08 = 0;
        dword_7844A8->newItem.variant = id;
        sub_316D80();
        dword_7844A8->state = 3;
    }
    sub_2FB0B0();
}

void sub_3207C0(void)
{
    dword_7844A8->state = 7;
    sub_2FB0B0();
}

/* is the verb excluded for the item of the group? */
static int sub_3207E0(EditorAction *action, int verb)
{
    int side, row;

    if (!action)
        action = dword_7844A8->editAction;
    side = (action->users >> 1) & 1;
    switch (dword_7844A8->groups[action->group].item) {
    case 73:
    case 74:
    case 75:
    case 76:
        row = 0;
        break;
    case 67:
        row = 1;
        break;
    case 53:
    case 54:
    case 55:
        row = 2;
        break;
    default:
        return 0;
    }
    switch (action->category) {
    case 1:
        if (!(unk_52E578[row].conditions[side] & (1 << verb)))
            return 1;
        break;
    case 2:
        if (!(unk_52E578[row].results[side] & (1 << verb)))
            return 1;
        break;
    }
    return 0;
}

void actionSetUser(int on, EditorAction *action)
{
    int bit = 1 << dword_76306C;

    switch (on) {
    case 0:
        action->users &= ~bit;
        break;
    case 1:
        action->users |= bit;
        break;
    }
}

/* adds a condition or a result to the objective of an action */
void sub_3208F0(EditorAction *to, EditorAction *action)
{
    EditorObjective *objective = &dword_7844A8->objectives[to->objective];
    int index = action - dword_7844A8->actions;
    int n;

    switch (action->category) {
    case 1:
        n = objective->conditions.count;
        objective->conditions.actions[n] = index;
        objective->conditions.unk30[n] = action->unk1C != 0;
        if (objective->conditions.unk00 == 1)
            objective->conditions.unk30[n] = (action->unk1C != 0) + 2;
        objective->conditions.count++;
        break;
    case 2:
        n = objective->numResults;
        objective->results[n] = index;
        objective->unk154[n] = 0;
        objective->numResults++;
        break;
    }
}

/* a new objective and the action that stands for it */
EditorAction *sub_320990(void)
{
    EditorObjective *objective = &dword_7844A8->objectives[dword_7844A8->numObjectives];
    EditorAction *action = &dword_7844A8->actions[dword_7844A8->numActions];
    int n = 0;
    int text = 0;

    memset(action, 0, sizeof(EditorAction));
    action->category = 0;
    memset(objective, 0, sizeof(EditorObjective));
    objective->unk21C = 0;
    objective->action = dword_7844A8->numActions;
    objective->type = dword_7844A8->mission;
    action->objective = dword_7844A8->numObjectives;
    dword_7844A8->numActions++;
    dword_7844A8->numObjectives++;
    dword_7844A8->unk11488[0]++;
    switch (dword_7844A8->mission) {
    case 0:
        text = 3437;
        n = dword_7844A8->unk11488[0] - dword_7844A8->objectivesUsed - dword_7844A8->unk11488[1];
        break;
    case 1:
        dword_7844A8->unk11488[1]++;
        dword_7844A8->unk041DC++;
        text = 3438;
        n = objectiveMaxUnkAC() + 1;
        break;
    }
    _snprintf(action->name, 63, sub_3D7B0(text), n);
    action->unk18 = 1;
    action->unkA0 = 1;
    action->group = -1;
    action->target = -1;
    action->unkAC = objective->type == 1 ? n : -1;
    action->users = 1 << dword_7844A8->mission;
    if (dword_7844A8->screen == 4)
        showHelp(20);
    return action;
}

/* a new condition */
static EditorAction *sub_320B20(int type, int verb, short groupId, short target)
{
    EditorAction *action = &dword_7844A8->actions[dword_7844A8->numActions];
    GroupKind *kind = &dword_52E0B8[type];
    EditorGroup *group;

    dword_7844A8->numActions++;
    memset(action, 0, sizeof(EditorAction));
    action->category = 1;
    action->type = type;
    action->verb = verb;
    action->unkA0 = 1;
    action->group = groupId;
    action->target = target;
    action->objective = -1;
    action->unkAC = -1;
    action->unk10 = 0;
    action->users = 1 << dword_7844A8->mission;
    if (dword_7844A8->unk11484) {
        action->users |= 1 << dword_76306C;
        dword_7844A8->unk11484 = 0;
        dword_7844A8->flags |= 0x10000;
    }
    switch (type) {
    case 4:
        action->unk10 = 60;
        break;
    case 5:
    case 6:
        action->unk10 = 10;
        break;
    case 13:
        group = &dword_7844A8->groups[action->group];
        group->item = *sub_315D10()->items;         /* first item of the group */
        break;
    }
    kind->update(action, dword_7844A8->groups, dword_7844A8->objects);
    if (dword_7844A8->screen == 4 && (kind->flags & 0x20))
        showHelp(20);
    return action;
}

/* a new result */
static EditorAction *sub_320CC0(int type, int verb, short group, short target)
{
    EditorAction *action = &dword_7844A8->actions[dword_7844A8->numActions];
    GroupKind *kind = &dword_52E0B8[type];

    dword_7844A8->numActions++;
    memset(action, 0, sizeof(EditorAction));
    action->type = type;
    action->category = 2;
    action->verb = verb;
    action->unkA0 = 1;
    action->group = group;
    action->target = target;
    action->objective = -1;
    action->unkAC = -1;
    action->unk10 = 0;
    action->users = 1 << dword_7844A8->mission;
    switch (type) {
    case 5:
        action->unk10 = 1;
        break;
    case 6:
        action->unk10 = 1;
        break;
    }
    kind->update(action, dword_7844A8->groups, dword_7844A8->objects);
    if (dword_7844A8->screen == 4 && (kind->flags & 0x20))
        showHelp(20);
    return action;
}

/* the last group up to "last" of a kind; the kinds with texts count as one */
static EditorGroup *sub_320DD0(int last, int kind)
{
    EditorGroup *result = 0;
    int i;

    for (i = last; i > -1; i--) {
        EditorGroup *group = &dword_7844A8->groups[i];
        int same;

        switch (kind) {
        case 7:
        case 9:
        case 14:
            same = group->kind == 9 || group->kind == 7 || group->kind == 14;
            break;
        default:
            same = group->kind == kind;
            break;
        }
        if (group->index > -1 && same) {
            result = group;
            break;
        }
    }
    return result;
}

/* the lights of the groups, to and from the map file */
void sub_320E50(TileLight *out, int n)
{
    int i;

    for (i = 0; i < n; i++)
        out[i] = unk_77D860[i].own;
}

void sub_320EA0(TileLight *in, int n)
{
    int i;

    for (i = 0; i < n; i++)
        unk_77D860[i].own = in[i];
}

/* remember the lights of the tiles of a group */
void groupSaveLights(EditorGroup *group)
{
    TileLight *src, *dst;
    int i;

    for (i = 0; i < group->tiles.count; i++) {
        dst = &unk_77D860[group->index].tiles[i];
        src = &group->tiles.tile[i].tile->light;
        *dst = *src;
    }
}

void groupSaveAllLights(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numGroups; i++) {
        EditorGroup *group = &dword_7844A8->groups[i];
        if (group->kind == 10)
            groupSaveLights(group);
    }
}

ItemPos *sub_320FA0(EditorGroup *group, int i) { return &word_782E60[group->index + i]; }

/* the size is divided by 8 although an entry takes 6 bytes */
void sub_320FC0(ItemPos *in, unsigned int size)
{
    int i;

    for (i = 0; i < (int)(size / 8); i++)
        word_782E60[i] = in[i];
}

/* the positions of all groups of kind 3, one after the other */
void sub_321000(ItemPos *out, int unused)
{
    int i, j, n = 0;

    for (i = 0; i < dword_7844A8->numGroups; i++) {
        EditorGroup *group = &dword_7844A8->groups[i];

        if (group->kind == 3)
            for (j = 0; j < group->amount; j++)
                out[n++] = *sub_320FA0(group, j);
    }
}

void *sub_3210C0(void) { return unk_778D40; }

static __inline int groupFind(EditorGroup *group)
{
    int result = -1;
    int i;

    for (i = 0; i < dword_7844A8->numGroups; i++) {
        if (&dword_7844A8->groups[i] == group) {
            result = i;
            break;
        }
    }
    return result;
}

/* entries of the later groups that share the buffer of this one */
static int sub_3210D0(EditorGroup *group)
{
    int first = groupFind(group);
    int n = 0;
    GroupKind *kind = &dword_52E0B8[group->kind];
    int i;

    for (i = first + 1; i < dword_7844A8->numGroups; i++) {
        GroupKind *other = &dword_52E0B8[dword_7844A8->groups[i].kind];

        if (other->unk48 > -1 && other->unk48 < 3 && other->unk48 == kind->unk48)
            n += group->count;
    }
    return n;
}

/* bytes that "count" entries of a group kind take in the map file */
int groupKindSize(int kind, int count)
{
    int size = 0;

    switch (kind) {
    case 7:
    case 9:
    case 14:
        size = 64;
        break;
    case 10:
        size = 20;
        break;
    case 3:
        size = 6;
        break;
    }
    return size * count;
}

/* closes the gap that a group leaves in its buffer */
static void sub_3211C0(EditorGroup *group, int from)
{
    int kind = group->kind;
    int to = group->index;
    int size = groupKindSize(kind, sub_3210D0(group));

    switch (kind) {
    case 7:
    case 9:
    case 14:
        memcpy(&unk_778D40[0][to], &unk_778D40[0][from], size);
        break;
    case 10:
        memcpy(&unk_77D860[to], &unk_77D860[from], size);
        break;
    case 3:
        memcpy(&word_782E60[to], &word_782E60[from], size);
        break;
    }
}

int groupCountEntries(int kind)
{
    int i, n = 0;

    for (i = 0; i < dword_7844A8->numGroups; i++) {
        EditorGroup *group = &dword_7844A8->groups[i];
        if (group->kind == kind) {
            if (kind != 3)
                n += group->count;
            else
                n += group->amount;
        }
    }
    return n;
}

int groupMaxEntries(EditorGroup *group)
{
    int max = 0;

    switch (group->kind) {
    case 7:
    case 9:
    case 14:
        max = 64;
        break;
    case 10:
        max = 1;
        break;
    case 3:
        max = 10;
        break;
    }
    return max;
}

/* gives the entries of a group in its buffer back */
static void sub_321320(EditorGroup *group)
{
    int i;

    if (group->index != -1 || group->count) {
        GroupKind *kind = &dword_52E0B8[group->kind];
        int n = groupMaxEntries(group) * group->count;

        if (kind->unk48 > -1 && kind->unk48 < 3) {
            for (i = 0; i < dword_7844A8->numGroups; i++) {
                EditorGroup *other = &dword_7844A8->groups[i];
                GroupKind *otherKind = &dword_52E0B8[other->kind];

                if (other != group && otherKind->unk48 > -1 && otherKind->unk48 < 3 && otherKind->unk48 == kind->unk48 &&
                    other->index > group->index)
                    other->index -= n;
            }
            sub_3211C0(group, group->index + n);
        }
    }
}

TileLight *groupLight(EditorGroup *group) { return &unk_77D860[group->index].own; }

TileLight *groupTileLight(EditorGroup *group, int i) { return &unk_77D860[group->index].tiles[i]; }

void groupSetTileLight(TileLight *light, int group, int i)
{
    unk_77D860[group].tiles[i] = *light;
}

char *sub_321480(EditorGroup *group, int i) { return &unk_778D40[i][group->index]; }

int groupFormatCount(EditorGroup *group, int arg, int (*count)(EditorGroup *, int))
{
    int n = count(group, arg);
    GroupKind *kind = &dword_52E0B8[group->kind];
    ItemDef *def;
    char *text;

    if (group->item >= 0) {
        def = &word_524F58[group->item];
        text = sub_3D7B0(def->text);
    } else {
        text = sub_3D7B0(kind->text);
    }
    return _snprintf((char *)group, 31, "%s %d", text, n);
}

/* the texts of a group go to the buffers it is shown in. EditorGroup.index is the place in the buffer */
static void sub_321500(EditorGroup *group, char *name, char *text)
{
    if (group->hasText[0])
        strcpy(&unk_778D40[0][group->index], name);
    if (group->hasText[1])
        strcpy(&unk_778D40[1][group->index], name);
    if (group->hasText[2])
        strcpy(&unk_778D40[2][group->index], text);
}

int sub_321560(int item)
{
    EditorGroup *groups = dword_7844A8->groups;
    int n = dword_7844A8->numGroups;
    int i, count = 0;

    for (i = 0; i < n; i++)
        if (groups[i].item == item && !sub_31DBC0(i))
            count++;
    return count + 1;
}

/* how many earlier actions of the same sort share the group or the target */
static char sub_3215B0(EditorAction *action)
{
    EditorAction *p;
    int i;
    char n = 0;

    for (i = 0; (p = &dword_7844A8->actions[i]) != action; i++) {
        if ((action->group > -1 && p->group > -1 && action->group == p->group) ||
            (action->target > -1 && p->target > -1 && action->target == p->target)) {
            if (p->category == action->category && p->verb == action->verb && p->unkA8 != 1)
                n++;
        }
    }
    return n;
}

/* text of an action that was not named by the player */
void sub_321620(EditorAction *action, EditorGroup *groups)
{
    if (action->unkA8 == 1 && action->type != 2) {
        EditorGroup *group = &groups[action->group];
        char *item = sub_3D7B0(word_524F58[group->item].text);
        char *verb;

        switch (action->category) {
        case 0:
            if (!strstr(action->name, strFormat("[%s]", sub_3D7B0(3439))))
                _snprintf(action->name, 63, "[%s]", sub_3D7B0(3439));
            break;
        case 1:
            verb = sub_3D7B0(dword_52E5D8[action->verb]);
            _snprintf(action->name, 63, "%s %s", item, verb);
            break;
        case 2:
            verb = sub_3D7B0(dword_52E640[action->verb]);
            _snprintf(action->name, 63, "%s %s", verb, item);
            break;
        }
    }
}

/* puts the kind in front of a text and the name of the item behind it, where they are needed */
static char *sub_321700(EditorAction *action, char *text, char *name)
{
    if (action->verb == 9)
        text = strFormat("%s %s", sub_3D7B0(dword_52E0B8[action->type].text2), name);
    if (action->type == 13)
        text = strFormat("%s %s", text, sub_3D7B0(word_524F58[dword_7844A8->groups[action->group].item].text));
    return text;
}

static void sub_321780(EditorAction *action)
{
    EditorAction *result = &dword_7844A8->actions[dword_7844A8->objectives[action->objective].results[0]];
    EditorGroup *group = &dword_7844A8->groups[result->group];

    _snprintf(action->name, 63, sub_3D7B0(3438), action->unkAC);
    _snprintf(result->name, 63, "%s %s", action->name, sub_3D7B0(dword_52E640[result->verb]));
    sub_321500(group, action->name, result->name);
}

/* the text of a result of type 14 begins with the name of the objective */
static void sub_321810(EditorAction *action)
{
    if (dword_762F98 && action->type == 14)
        _snprintf(action->name, 63, "%s %s", dword_762F98->name, sub_3D7B0(dword_52E640[action->verb]));
}

void sub_321860(EditorAction *action)
{
    EditorAction *other = &dword_7844A8->actions[dword_7844A8->groups[action->group].unk7C];

    snprintf(action->name, 63, sub_3D7B0(2599), other->name);
}

/* makes the name and the text of an action; GroupKind.update of most kinds */
void sub_3218B0(EditorAction *action, EditorGroup *groups, EditorObject *objects)
{
    char amount[128];
    char *name = sub_3D7B0(dword_52E0B8[action->type].text);
    char *verb = sub_3D7B0(action->category == 1 ? dword_52E5D8[action->verb] : dword_52E640[action->verb]);
    char same = sub_3215B0(action);
    int id = action->verb;
    int own = id != 9;
    int category, type;

    if (action->group > -1)
        name = groups[action->group].name;
    else if (action->target > -1)
        name = objects[action->target].name;
    category = action->category;
    type = action->type;
    amount[0] = 0;
    if ((category == 1 && type == 4) ||
        ((type == 5 || type == 6 || type == 13) && (category == 1 || (category == 2 && (id == 3 || id == 4))))) {
        EditorGroup *group = 0;

        if (action->group > -1)
            group = &groups[action->group];
        sub_7C0E0(amount, 128, own ? action->unk10 : group->amount, sub_3D7B0(own ? dword_52E0B8[type].text2 : 0), type == 4 ? 0x60 : 0);
    }
    if (action->category == 1) {
        if (strlen(amount)) {
            if (action->type == 13) {
                char *full = sub_321700(action, verb, amount);
                char *none = sub_3D7B0(0);

                _snprintf(action->name, 63, "%s %s", none, full);
            } else {
                _snprintf(action->name, 63, "%s %s %s", name, verb, amount);
            }
        } else {
            if (same > 0)
                verb = strFormat("%s [%d]", verb, same + 1);
            _snprintf(action->name, 63, "%s %s", name, verb);
        }
        _snprintf(action->text, 63, "%s %s", sub_3D7B0(2919), action->name);
    } else if (strlen(amount)) {
        _snprintf(action->name, 63, "%s %s %s %s", name, verb, sub_3D7B0(3007), amount);
    } else {
        if (same > 0)
            name = strFormat("%s [%d]", name, same + 1);
        _snprintf(action->name, 63, "%s %s", verb, name);
    }
    if (action->type == 14 && dword_762F98) {
        _snprintf(action->name, 63, "%s %s", dword_762F98->name, sub_3D7B0(dword_52E640[action->verb]));
    }
    if (action->unkA8 == 1)
        sub_321620(action, groups);
}

void sub_321B80(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action->category == 1 || action->category == 2) {
            GroupKind *kind = &dword_52E0B8[action->type];
            void (*update)(EditorAction *, EditorGroup *, EditorObject *) = kind->update;

            if (update && (kind->flags & 0x100))
                update(action, dword_7844A8->groups, dword_7844A8->objects);
        }
    }
}

/* removes all objects, objectives, actions and groups */
int sub_321C00(void)
{
    int i;

    dword_7844A8->numObjects = 0;
    dword_7844A8->numActions = 0;
    dword_7844A8->numObjectives = 0;
    dword_7844A8->objectivesUsed = 0;
    dword_7844A8->unk041DC = 0;
    dword_7844A8->numGroups = 0;
    memset(dword_7844A8->objectives, 0, sizeof(dword_7844A8->objectives));
    memset(dword_7844A8->objects, 0, sizeof(dword_7844A8->objects));
    memset(dword_7844A8->actions, 0, sizeof(dword_7844A8->actions));
    memset(dword_7844A8->groups, 0, sizeof(dword_7844A8->groups));
    memset(dword_7844A8->user, 0, sizeof(dword_7844A8->user));
    memset(dword_7844A8->unk11488, 0, sizeof(dword_7844A8->unk11488));
    for (i = 0; i < dword_7844A8->numObjectives; i++)
        dword_7844A8->objectives[i].numResults = 0;
    for (i = 0; i < 50; i++)
        dword_762FA0[i] = 1;
    return 1;
}

void sub_321D10(void)
{
    sub_320B20(8, 19, -1, -1);
}

/* n groups from "first" on were removed: the placed entries get the new numbers */
static void sub_321D30(int n, int first)
{
    int i;

    for (i = 0; i < dword_7844A8->list[0].total; i++) {
        PlacedEntry *entry = &dword_7844A8->list[0].entry[i];

        if (entry->id >= first)
            entry->id -= n;
    }
}

/* the group of the next action of a type that is in use and not yet on the map */
static int sub_321D90(int first, int type)
{
    int i;

    for (i = first; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action->unkA8 == 1 && action->category && !sub_2FE520(action->group) && action->type == type)
            return action->group;
    }
    return -1;
}

/* does an action that is in use refer to this group? */
int sub_321E10(int group)
{
    int i;

    if (group > -1)
        for (i = 0; i < dword_7844A8->numActions; i++)
            if (dword_7844A8->actions[i].group == group && dword_7844A8->actions[i].unkA8 == 1)
                return 1;
    return 0;
}

int sub_321E60(void)
{
    if (dword_7844A8->objectivesUsed < 10 && dword_7844A8->numObjectives < 30)
        return 1;
    return 0;
}

/* says why there can be no further objective */
void sub_321E80(Menu *menu)
{
    if (dword_7844A8->objectivesUsed >= 10)
        sprintf(dword_7844A8->text, sub_3D7B0(2993), 10);
    else if (dword_7844A8->numObjectives >= 30)
        sprintf(dword_7844A8->text, sub_3D7B0(2993), dword_7844A8->objectivesUsed - 1);
    sub_7A270(menu, dword_7844A8->text, 0);
}

int sub_321EF0(int objective)
{
    return !(dword_7844A8->objectives[objective].numResults >= 1 &&
             dword_7844A8->objectives[objective].conditions.count >= 1);
}

int sub_321F20(int objective)
{
    return dword_7844A8->objectives[objective].numResults >= 1;
}

void sub_321F50(Menu *menu)
{
    switch (menu->item) {
    case 0:
        dword_7844A8->unk0020C = 34;
        dword_7844A8->screen = 1;
        break;
    case 1:
        dword_7844A8->unk0020C = 27;
        dword_7844A8->screen = 1;
        break;
    case 2:
        dword_7844A8->unk0020C = 28;
        dword_7844A8->screen = 1;
        break;
    }
    dword_76307C = 2;
    dword_7844A8->state = 8;
    sub_2FB3C0(menu);
}

/* first type and verb of an action for an item */
static void sub_321FD0(EditorAction *action, int item)
{
    switch (item) {
    case 70:
        action->verb = 21;
        action->type = 11;
        break;
    case 53:
        action->verb = 24;
        action->type = 0;
        break;
    case 54:
        action->verb = 24;
        action->type = 0;
        break;
    case 55:
        action->verb = 24;
        action->type = 0;
        break;
    }
    action->unkA8 = 1;
    dword_52E0B8[action->type].update(action, dword_7844A8->groups, dword_7844A8->objects);
}

/* the lists that this makes are not used; perhaps left from a check */
void sub_322060(LevelSetup *setup)
{
    EditorObjective *objectives[30];
    int i;

    for (i = 0; i < setup->numEdObjectives; i++)
        objectives[i] = &setup->edObjectives[i];
    {
        EditorAction *actions[130];

        for (i = 0; i < setup->numActions; i++)
            actions[i] = &setup->actions[i];
    }
    {
        EditorGroup *groups[100];

        for (i = 0; i < setup->numGroups; i++)
            groups[i] = &setup->groups[i];
    }
}

void sub_3220E0(void)
{
    EditorObjective *objectives[30];
    int i;

    {
        EditorAction *actions[130];

        for (i = 0; i < 130; i++)
            actions[i] = &dword_7844A8->actions[i];
    }
    {
        EditorGroup *groups[100];

        for (i = 0; i < 100; i++)
            groups[i] = &dword_7844A8->groups[i];
    }
    for (i = 0; i < 30; i++)
        objectives[i] = &dword_7844A8->objectives[i];
}

/* the first action that uses a group */
EditorAction *sub_322150(int group)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action->group == group)
            return action;
    }
    return 0;
}

/* the objective whose first condition or result uses a group */
int sub_322190(int group)
{
    int i, j;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        if (dword_7844A8->actions[i].group == group && dword_7844A8->actions[i].unkA8 == 1) {
            for (j = 0; j < dword_7844A8->numObjectives; j++) {
                if (i == dword_7844A8->objectives[j].results[0] || i == dword_7844A8->objectives[j].conditions.actions[0])
                    return j;
            }
        }
    }
    return -1;
}

/* the group of what is selected or about to be placed, -1 = none */
int sub_322200(void)
{
    int group;

    if (dword_7844A8->selItem) {
        group = dword_7844A8->selItem->variant;
        if (group <= -1)
            group = -1;
    } else if (dword_7844A8->selZone > -1) {
        group = dword_7844A8->list[0].entry[dword_7844A8->selZone].id;
        if (group <= -1)
            group = -1;
    } else {
        group = dword_7844A8->newItem.variant;
        if (group < 0 || dword_7844A8->newItem.type < 0)
            group = -1;
    }
    return group;
}

char *sub_322260(void)
{
    int group = sub_322200();

    if (group > -1) {
        MapItem *item = sub_2FE700(dword_7844A8->actions[dword_7844A8->objectives[sub_322190(group)].conditions.actions[0]].group);

        return item->text;
    }
    return 0;
}

void sub_3222B0(Menu *menu)
{
    int text = 0;

    switch (menu->item) {
    case 0:
        text = 2834;
        break;
    case 1:
        text = 2835;
        break;
    case 2:
        text = 2836;
        break;
    }
    sub_7A270(menu, sub_3D7B0(text), 0);
}

/* the camera goes to the selected item */
void sub_322300(void)
{
    ItemPos pos;
    MapTile *tile;

    if (!dword_7844A8->selItem || dword_7844A8->selItem->type != 67)
        dword_7844A8->selItem = (MapItem *)sub_317D60();
    tile = sub_2FDF20(dword_7844A8->selItem);
    pos.x = (int)(dword_7844A8->selItem->pos.x + tile->x);
    pos.y = (int)(dword_7844A8->selItem->pos.y + tile->y);
    pos.z = (int)tile->z;
    sub_2FB1F0(&pos);
    sub_2FB230(off_52DE4C);
}

/* the page on which to choose the kind of place: a zone, an item 53 or 54, or an item 55 */
void sub_3223A0(Menu *menu)
{
    int zones = dword_7844A8->list[0].count[0];
    int items = mapCountItems(54) + mapCountItems(53);
    int others = mapCountItems(55);

    sub_75B70(0x8400, 0, 50.0f, 0, sub_322300);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_79460(sub_3D7B0(2849), -1, 0, 0, 0);
    sub_79D60(sub_3D7B0(2831), 0, 0x800, 0.0f, zones ? sub_321F50 : sub_3222B0, 0);
    sub_716D0(135);
    sub_79D60(sub_3D7B0(2832), 1, 0x800, 0.0f, items ? sub_321F50 : sub_3222B0, 0);
    sub_716D0(136);
    sub_79D60(sub_3D7B0(2833), 2, 0x800, 0.0f, others ? sub_321F50 : sub_3222B0, 0);
    sub_716D0(137);
    sub_783D0();
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_322300, 0);
    sub_75E70();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
}

/* keeps a copy of an action and its group, to see later whether they were changed */
static void sub_322540(EditorAction *action)
{
    dword_7844A8->flags |= 0x800;
    memset(&dword_7844A8->actionCopy, 0, sizeof(EditorAction));
    memset(&dword_7844A8->groupCopy, 0, sizeof(EditorGroup));
    if (action->group > -1)
        dword_7844A8->groupCopy = dword_7844A8->groups[action->group];
    dword_7844A8->actionCopy = *action;
}

/* was the action or its group changed since sub_322540? */
static int sub_3225D0(EditorAction *action)
{
    int changed = memcmp(&dword_7844A8->actionCopy, action, sizeof(EditorAction)) != 0;
    int groupChanged = 0;

    if (action->group > -1)
        groupChanged = memcmp(&dword_7844A8->groupCopy, &dword_7844A8->groups[action->group], sizeof(EditorGroup)) != 0;
    return changed || groupChanged;
}

/* does an action of type 3 have this tile among its targets? (the group is a number and that many tiles) */
int sub_322640(MapTile *tile)
{
    int i, j;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        int group = dword_7844A8->actions[i].group;

        if (dword_7844A8->actions[i].type == 3 && group != -1) {
            GroupTiles3 *list = &dword_7844A8->groups[group].tiles3;

            for (j = 0; j < list->count; j++)
                if (list->tile[j].tile == tile)
                    return 1;
        }
    }
    return 0;
}

/* the first group kind that has a function here is asked */
int sub_3226C0(struct MapTile *unused)
{
    int i;

    for (i = 0; i < 16; i++) {
        GroupKind *kind = &dword_52E0B8[i];

        if (kind->unk3C)
            return kind->unk3C();
    }
    return 0;
}

/* Does user 0 have an action that counts? Those of category 1 and 2 with flag 0x200 do not. */
int sub_3226E0(void)
{
    int result = 0;
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        switch (action->category) {
        case 0:
            if (action->users & 1)
                result = 1;
            break;
        case 1:
        case 2:
            if (dword_52E0B8[action->type].flags & 0x200)
                break;
            if (action->users & 1)
                result = 1;
            break;
        }
        if (result)
            break;
    }
    return result;
}

/* is the group of an item one of the conditions of an objective of type 1? */
int sub_322750(MapItem *item)
{
    int group = item->variant;
    int result = 0;
    int i, j;

    if (group != -1) {
        for (i = 0; i < dword_7844A8->numObjectives && !result; i++) {
            if (dword_7844A8->objectives[i].type == 1) {
                EditorObjective *objective = &dword_7844A8->objectives[i];

                for (j = 0; j < objective->conditions.count; j++) {
                    if (dword_7844A8->actions[objective->conditions.actions[j]].group == group) {
                        result = 1;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

int sub_3227F0(void)
{
    int i, n = 0;

    for (i = 0; i < dword_7844A8->numActions; i++)
        if (dword_7844A8->actions[i].type == 5 || dword_7844A8->actions[i].type == 4 || dword_7844A8->actions[i].type == 7)
            n++;
    return n != 0;
}

/* its caller (unknown) is not written yet, so the compiler leaves it out; with a test caller it equals the original */
static int sub_322840(int category)
{
    int i, n = 0;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action->category == category && action->unkA8 != 1 && (dword_52E0B8[action->type].flags & 0x20))
            n++;
    }
    return n;
}

/* may a verb be chosen for a condition, or (the next one) for a result, of the current action? */
int sub_322890(int verb, int kind)
{
    if ((dword_52E0B8[kind].conditionVerbs & (1 << verb)) && !sub_3207E0(0, verb))
        return 1;
    return 0;
}

int sub_3228D0(int verb, int kind)
{
    if ((dword_52E0B8[kind].resultVerbs & (1 << verb)) && !sub_3207E0(0, verb))
        return 1;
    return 0;
}

/* the first verb for an action: the usual one of the kind, or else the first that is allowed */
static int sub_322910(int category, int kind)
{
    int verb = 0;
    int max = 0;
    int (*allowed)(int, int) = 0;
    int i;

    switch (category) {
    case 1:
        verb = dword_52E0B8[kind].conditionVerb;
        allowed = sub_322890;
        max = 26;
        break;
    case 2:
        verb = dword_52E0B8[kind].resultVerb;
        allowed = sub_3228D0;
        max = 26;
        break;
    }
    if (!allowed(verb, kind)) {
        for (i = 0; i < max; i++) {
            if (allowed(i, kind)) {
                verb = i;
                break;
            }
        }
    }
    return verb;
}

/* how many verbs can be chosen for an action, and what its kind adds */
static int sub_322990(EditorAction *action)
{
    GroupKind *kind = &dword_52E0B8[action->type];
    int n = 0;
    int extra = kind->unk30 ? kind->unk30(action) : 0;
    int i;

    switch (action->category) {
    case 1:
        for (i = 0; i < 26; i++)
            if (sub_322890(i, action->type))
                n++;
        break;
    case 2:
        for (i = 0; i < 26; i++)
            if (sub_3228D0(i, action->type))
                n++;
        break;
    }
    return n + extra;
}

/* removes the user chosen in sub_323B50 */
void sub_322A30(Menu *menu)
{
    EditorUser *user = dword_7630A8;
    unsigned char *flags;
    int n, type;

    sub_31DE40(user, &n, &type);
    user->unk04 = 0;
    missionClearUsers(1 << type, 1 << n);
    flags = &user->flags;
    *flags = *flags | 2;
    showHelp(25);
    *flags = *flags & ~2;
    dword_7630A8 = 0;
}

/* goes on to the screen of a new objective, condition or result, if there is room */
/* is there room for another action of this category, and for the mission itself? */
static __inline int categoryHasRoom(int category)
{
    if (!missionCanAddAction(category))
        return 0;
    if (category == 0) {
        Editor *editor = dword_7844A8;

        return sub_31DAC0(editor->mission) < unk_52E8C0[editor->mission].max && missionCanAddAction(category);
    }
    return 1;
}

static void sub_322AC0(int category, int type, Menu *menu)
{
    dword_7844A8->mission = type;
    if (!categoryHasRoom(category)) {
        sub_31DF80(category, menu);
        return;
    }
    switch (category) {
    case 0: {
        MissionType *p = &unk_52E8C0[dword_7844A8->mission];

        dword_762F98 = sub_320990();
        dword_778D3C = 1;
        dword_783A1C = 0;
        dword_77D840 = 0;
        if (p->added)
            p->added(menu);
        sub_79B70(menu->parent->parent, p->screen);
        break;
    }
    case 1:
    case 2:
        sub_31DF50(category);
        sub_79B70(menu->parent->parent, off_52EA18);
        break;
    }
    sub_746D0(menu);
}

/* screen: a new mission, or one there is */
void sub_322BB0(Menu *menu)
{
    sub_75B70(0x8400, sub_3D7B0(2879), 50.0f, 0, sub_361710);
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x28000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_79D60(sub_3D7B0(2880), 0, 0x800, 0.0f, missionTypeSelect, 0);
    sub_716D0(203);
    sub_79D60(sub_3D7B0(2881), 1, 0x4000000, 0.0f, missionTypeSelect, 0);
    sub_716D0(204);
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 0.0f, sub_361710, 0);
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
    menu->unk218 |= 4;
}

/* removes an action with what belongs to it: its objective, its place in others, its group when nothing else uses that */
void sub_322D40(EditorAction *action)
{
    int index = action - dword_7844A8->actions;
    int i, j, n;

    if (!action->category) {
        EditorObjective *objective = &dword_7844A8->objectives[action->objective];

        n = dword_7844A8->numObjectives - action->objective - 1;
        dword_7844A8->unk041DC -= objective->type == 1;
        if (n) {
            memcpy(objective, &dword_7844A8->objectives[action->objective + 1], n * sizeof(EditorObjective));
            for (i = 0; i < dword_7844A8->numActions; i++)
                if (!dword_7844A8->actions[i].category && dword_7844A8->actions[i].objective > action->objective)
                    dword_7844A8->actions[i].objective--;
        }
        dword_7844A8->numObjectives--;
    } else if (action->category == 1) {
        for (i = 0; i < dword_7844A8->numObjectives; i++) {
            EditorObjective *objective = &dword_7844A8->objectives[i];

            for (j = 0; j < objective->conditions.count; j++) {
                if (objective->conditions.actions[j] == index) {
                    for (j++; j < objective->conditions.count; j++) {
                        objective->conditions.actions[j - 1] = objective->conditions.actions[j];
                        objective->conditions.unk30[j - 1] = objective->conditions.unk30[j];
                    }
                    objective->conditions.count--;
                    break;
                }
            }
        }
    } else if (action->category == 2) {
        for (i = 0; i < dword_7844A8->numObjectives; i++) {
            EditorObjective *objective = &dword_7844A8->objectives[i];

            for (j = 0; j < objective->numResults; j++) {
                if (objective->results[j] == index) {
                    for (j++; j < objective->numResults; j++) {
                        objective->results[j - 1] = objective->results[j];
                        objective->unk154[j - 1] = objective->unk154[j];
                    }
                    objective->numResults--;
                    break;
                }
            }
        }
    }
    if (action->group > -1) {
        int used = 0;

        for (i = 0; i < dword_7844A8->numActions; i++) {
            EditorAction *other = &dword_7844A8->actions[i];

            if (i != index && (other->category == 1 || other->category == 2) && other->group == action->group)
                used = 1;
        }
        if (!used) {
            n = dword_7844A8->numGroups - action->group - 1;
            sub_2FE570(action->group);
            sub_321320(&dword_7844A8->groups[action->group]);
            memcpy(&dword_7844A8->groups[action->group], &dword_7844A8->groups[action->group + 1], n * sizeof(EditorGroup));
            for (i = 0; i < dword_7844A8->numActions; i++) {
                EditorAction *other = &dword_7844A8->actions[i];

                if ((other->category == 1 || other->category == 2) && other->group > action->group)
                    other->group--;
            }
            dword_7844A8->numGroups--;
        }
    }
    sub_31E060(index, 1, 0);
    n = dword_7844A8->numActions - index - 1;
    if (n > 0) {
        memcpy(action, &dword_7844A8->actions[index + 1], n * sizeof(EditorAction));
        for (i = 0; i < dword_7844A8->numObjectives; i++) {
            EditorObjective *objective = &dword_7844A8->objectives[i];

            for (j = 0; j < objective->conditions.count; j++)
                if (objective->conditions.actions[j] > index)
                    objective->conditions.actions[j]--;
            for (j = 0; j < objective->numResults; j++)
                if (objective->results[j] > index)
                    objective->results[j]--;
            if (objective->action > index)
                objective->action--;
        }
    }
    dword_7844A8->numActions--;
    sub_31E060(0, 0, 1);
}

/* the results of the current objective that have the current object as target are removed */
void sub_323220(void)
{
    int object = dword_7844A8->curObject < 0 ? dword_7844A8->selObject : dword_7844A8->curObject;
    EditorObjective *objective = &dword_7844A8->objectives[dword_7844A8->actions[dword_7844A8->unk00284].objective];
    int i, j;

    if (menuGetFocused(dword_7BA260[dword_7BA9E0].root)->buttons & 0x80) {
        for (i = 0; i < objective->numResults; i++) {
            EditorAction *action = &dword_7844A8->actions[objective->results[i]];

            if (action->target == object) {
                EditorObject *objects[50];

                action->unkA8 = 0;
                sub_322D40(action);
                for (j = 0; j < dword_7844A8->numObjects; j++)
                    objects[j] = &dword_7844A8->objects[j];
            }
        }
    }
}

/* an object was removed: its actions go too, and the later ones get their new numbers */
void sub_323330(int object)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if ((action->category == 1 || action->category == 2) && action->type == 2) {
            if (action->target == object)
                sub_322D40(action);
            else if (action->target > object)
                action->target--;
        }
    }
}

/* is there an objective with a number below n that has a condition with this group and verb? */
static int sub_3233B0(int n, EditorGroup *group, int verb)
{
    int i, j;

    for (i = 0; i < n - 1; i++) {
        EditorObjective *objective = &dword_7844A8->objectives[actionFindNumber(i + 1)->objective];

        for (j = 0; j < objective->conditions.count; j++) {
            EditorAction *action = &dword_7844A8->actions[objective->conditions.actions[j]];

            if (group == &dword_7844A8->groups[action->group] && action->verb == verb)
                return 1;
        }
    }
    return 0;
}

static int sub_323490(EditorObjective *objective)
{
    EditorAction *first = &dword_7844A8->actions[objective->action];
    int i;

    if (objective->type != 1 || !sub_31E590(3, objective) || !sub_31E590(4, objective))
        return 0;
    for (i = 0; i < objective->conditions.count; i++) {
        EditorAction *action = &dword_7844A8->actions[objective->conditions.actions[i]];

        if ((action->verb == 3 || action->verb == 4) && sub_3233B0(first->unkAC, &dword_7844A8->groups[action->group], 0))
            return 1;
    }
    return 0;
}

/* what is wrong with an objective, one bit for each reason */
static int sub_323560(EditorAction *action)
{
    EditorObjective *objective = &dword_7844A8->objectives[action->objective];
    int result = 0;
    int i;

    if (!objective->conditions.count) {
        result = 1;
    } else {
        for (i = 0; i < objective->conditions.count; i++) {
            EditorAction *condition = &dword_7844A8->actions[objective->conditions.actions[i]];

            if (sub_323690(condition))
                result |= 4;
        }
        if (!objective->numResults) {
            result |= 2;
        } else {
            for (i = 0; i < objective->numResults; i++) {
                EditorAction *other = &dword_7844A8->actions[objective->results[i]];

                if (sub_323690(other))
                    result |= 8;
            }
        }
    }
    if (objective->type == 1) {
        int found[2] = { 0, 0 };

        sub_31E490(objective, found);
        if (sub_31E510(objective))
            result |= 0x100;
        if (!found[0])
            result |= 0x400;
        if (!found[1])
            result |= 0x200;
        if (sub_323490(objective))
            result |= 0x800;
    }
    return result;
}

/* what is wrong with an action or an objective */
int sub_323690(EditorAction *action)
{
    int category = action->category;
    int result = 0;

    if (category <= -1 || category >= 3)
        return 0;
    switch (category) {
    case 0:
        result = sub_323560(action);
        break;
    case 1:
    case 2:
        result = sub_31E950(action);
        break;
    }
    return result;
}

/* text of the extra test of a kind */
static __inline int kindCheckText(int kind)
{
    int i;

    for (i = 0; i < 3; i++) {
        KindCheck *check = &unk_52E5B4[i];

        if (check && check->kind == kind)
            return check->unk08;
    }
    return 0;
}

/* the panel that says what is wrong with an action */
static void sub_3236C0(Menu *menu, EditorAction *action)
{
    float x = (dword_7BA038 * 5.0f + dword_7BA180);
    float y = dword_7BA188 * 3.0f + menu->parent->unkF0;
    unsigned int colour = sub_70D30(menu, 0);
    unsigned int colour2 = sub_70D30(menu, 1);
    unsigned int alpha = (unsigned int)(menu->alpha * 127.0f);
    unsigned int alpha2 = (unsigned int)(menu->alpha * 30.0f);
    int left, top, right, bottom;
    char *text;

    sub_19FC0(&left, &top, &right, &bottom);
    sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
    textSetFont(15);
    text = sub_3D7B0(2963);
    sub_41E30(x, y, text, colour, colour2);
    y += textHeight(text);
    if (!sub_323690(action)) {
        text = sub_3D7B0(2964);
        sub_41E30(x, y, text, (alpha & 0xFF) | 0x0A7F0A00, (alpha2 & 0xFF) | 0x64646400);
    } else {
        char *second = 0;
        unsigned int white = (alpha & 0xFF) | 0x64646400;
        int problems = sub_323690(action);
        float width = dword_7BA038 * 32.0f + dword_7BA180 - x - dword_7BA038 * 1.5f;
        char *buffer = memAlloc(64, 0);
        char *first;

        text = sub_3D7B0(2965);
        sub_41E30(x, y, text, (alpha & 0xFF) | 0x7F0A0A00, (alpha2 & 0xFF) | 0x1E0A0A00);
        y += textHeight(text);
        textSetFont(17);
        first = 0;
        if (problems & 0x40)
            first = sub_3D7B0(2972);
        else if (problems & 0x80)
            first = sub_3D7B0(kindCheckText(action->type));
        else if (problems & 0x10)
            first = sub_3D7B0(2976);
        else if (problems & 0x20)
            first = sub_3D7B0(2977);
        if ((problems & 1) && (problems & 2))
            first = sub_3D7B0(2966);
        else if (problems & 1)
            first = sub_3D7B0(2967);
        else if (problems & 2)
            first = sub_3D7B0(2968);
        if ((problems & 4) && (problems & 8)) {
            second = sub_3D7B0(2969);
        } else if (problems & 4) {
            second = sub_3D7B0(2970);
        } else if (problems & 8) {
            second = sub_3D7B0(2971);
        } else if (problems & 0x100) {
            second = sub_3D7B0(2983);
        } else if ((problems & 0x200) && (problems & 0x400)) {
            second = sub_3D7B0(2984);
        } else if (problems & 0x200) {
            second = sub_3D7B0(2985);
        } else if (problems & 0x400) {
            second = sub_3D7B0(2986);
        } else if (problems & 0x800) {
            second = sub_3D7B0(2987);
        } else if (problems & 0x1000) {
            EditorAction *other = &dword_7844A8->actions[dword_7844A8->groups[action->group].unk7C];

            _snprintf(buffer, 63, sub_3D7B0(2978), sub_3D7B0(dword_52E5D8[other->verb]));
            second = buffer;
        }
        if (first) {
            first = textWrap(first, width);
            sub_41DC0(x, y, first, white);
            y += textHeight(first);
        }
        if (second) {
            second = textWrap(second, width);
            sub_41DC0(x, y, second, white);
        }
        memFree(buffer);
    }
    sub_1A010(left, top, right, bottom);
}

/* button that removes a user */
void sub_323B50(Menu *menu, void *param)
{
    EditorUser *user = param;

    sub_74990(menu, 3, sub_3D7B0(2946), 0, 0);
    if (menu->buttons & 0x80) {
        int type, n;

        sub_31DE40(user, &n, &type);
        dword_7630A8 = user;
        if (g_language == 1)
            sprintf(dword_7844A8->text, "%s \"%s\" ?", sub_3D7B0(2719), sub_3D7B0(sub_31DC10(n)));
        else
            sprintf(dword_7844A8->text, "%s '%s'?", sub_3D7B0(2719), sub_3D7B0(sub_31DC10(n)));
        sub_7A080(menu, dword_7844A8->text, sub_322A30, (MenuCallback)sub_31DE80);
    }
}

/* the objectives between the old and the new number of a mark move by one */
/* NONMATCHING: counter and offset are in each other's registers.
   Constants, calls and stores compared. Differential test INCOMPLETE (seeds 1, 77, 5303). */
/* does a click ask for help? */
static __inline int helpIsOn(void)
{
    switch (dword_7844A8->helpState) {
    case 1:
        return 1;
    }
    return 0;
}

/* a line of the tree: an action, a user or a heading. Returns its height. */
static float sub_323C30(Menu *menu, int category, int type, void *object, float width, char *text, float x, float y, int large, int marks,
                        int help, LineClick click, LineUpdate update)
{
    char line[64];
    float margin, room, textW, textH, height;
    float full = width == 0.0f ? 200.0f : width;

    memset(line, 0, sizeof(line));
    x += 3.0f;
    margin = large ? 15.0f : 10.0f;
    room = full - margin * 2.0f;
    textSetFont(3);
    sub_40970(text, room - 5.0f, 4);
    strcpy(line, textWrap(text, room));
    sub_3FCF0(&textW, &textH, line, 0);
    height = dword_7BA188 * 2.5f + textH;
    if (dword_763080) {
        unsigned int textColour = colourScaleAlpha(0x6464647F, menu->alpha);
        unsigned int colour = colourScaleAlpha(dword_52E6BC[category].colour, menu->alpha);
        unsigned int colour2 = colourScaleAlpha(dword_52E6BC[category].colour2, menu->alpha);
        unsigned int border = colourScaleAlpha(0x7F7F7F7F, menu->alpha);
        float round = 0.0f;
        int hot = 0;
        float light;
        Rect rect;

        rect.x0 = x;
        rect.y0 = y;
        rect.x1 = full + x;
        rect.y1 = height + y;
        if (large)
            round = dword_7BA038 * 0.75f;
        if (dword_763068 && menuCursorInRect(&rect) && click) {
            hot = 1;
            light = 0.75f;
        } else {
            light = 0.4f;
        }
        colour2 = sub_154E90(colour2, light);
        colour = sub_154E90(colour, hot ? 0.9f : 0.75f);
        sub_30D120(&rect, round, colour, colour2);
        sub_30D300(&rect, round, 3.0f, border);
        if (marks && object && sub_323690(object))
            sub_31EB40(rect.x1 - 8.0f, rect.y0 - 4.0f, menu->alpha);
        if (object && category >= 3 && category <= 6)
            sub_31EAB0(menu, &rect, category);
        sub_41DC0(margin + x, (height - textH) * 0.5f + y, line, textColour);
        textSetScale(1.0f, 1.0f, 1.0f);
        if (hot) {
            if (marks && object)
                sub_3236C0(menu, object);
            sub_31EC90(menu);
            if ((menu->buttons & 0x10) && click) {
                if (helpIsOn())
                    sub_314F80(help);
                else
                    click(menu, category, type, object);
            }
            if (update)
                update(menu, object);
        }
    }
    textSetScale(1.0f, 1.0f, 1.0f);
    return height;
}

static void sub_324040(ObjectiveMark *mark, int step)
{
    EditorAction *own = mark->action;
    int n = own->unkAC;
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action != own && action->unkAC >= 1) {
            switch (step) {
            case -1:
                if (action->unkAC <= n && action->unkAC >= mark->number)
                    action->unkAC--;
                break;
            case 1:
                if (action->unkAC >= n && action->unkAC <= mark->number)
                    action->unkAC++;
                break;
            }
            sub_31F2C0(action->unkAC, step);
            sub_321780(action);
        }
    }
}

/* another objective has the number of this one now: it changes places with it, or all between move */
void sub_324100(ObjectiveMark *mark)
{
    EditorAction *own = mark->action;
    int n = own->unkAC;
    int i;

    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *objective = &dword_7844A8->objectives[i];
        EditorAction *action = &dword_7844A8->actions[objective->action];

        if (objective->type == 1) {
            int number = action->unkAC;

            if (number == n && action != own) {
                int distance = sub_31F310(n) - number;
                int step = distance > 0 ? 1 : -1;

                if (absf((float)distance) > 1.0f) {
                    sub_324040(mark, step);
                } else {
                    action->unkAC += step;
                    sub_321780(action);
                    sub_321780(own);
                    sub_31F2C0(n, step);
                }
            }
        }
    }
}

/* removes an objective of type 1; the later ones move up */
void sub_324220(EditorAction *action)
{
    int i;

    sub_31F3C0(action);
    sub_322D40(&dword_7844A8->actions[dword_7844A8->objectives[action->objective].results[0]]);
    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *other = &dword_7844A8->actions[i];

        if (other != action && other->unkAC > action->unkAC) {
            other->unkAC--;
            sub_321780(other);
        }
    }
}

static ObjectiveMarks *sub_3242B0(ObjectiveMarks *marks)
{
    int i;

    marks = memAlloc(sizeof(ObjectiveMarks), 0);
    for (i = 0; i < dword_7844A8->unk041DC; i++) {
        ObjectiveMark *mark = &marks->mark[i];

        mark->action = actionFindNumber(i + 1);
        mark->number = mark->action->unkAC;
        mark->moving = 0;
    }
    marks->placed = 1;
    marks->move = sub_31F450;
    marks->swap = sub_324100;
    marks->start = sub_31F550;
    return marks;
}

/* moves the marks of the objectives; none in state 5 of the menu */
static ObjectiveMarks *sub_324370(Menu *menu, int draw, float top, float height)
{
    int number = sub_31F410();
    int i;

    if (!dword_7630B4 && draw && menu->state != 5) {
        dword_7630B4 = sub_3242B0(dword_7630B4);
    } else if (menu->state == 5 && dword_7630B4) {
        memFree(dword_7630B4);
        dword_7630B4 = 0;
    }
    if (dword_7630B4) {
        if (dword_7630B4->placed && draw)
            sub_31F4E0(dword_7630B4, unk_763088, top, height);
        if (number)
            dword_7630B4->swap(sub_31F5A0(dword_762F98, dword_7630B4));
        for (i = 0; i < dword_7844A8->unk041DC; i++) {
            ObjectiveMark *mark = &dword_7630B4->mark[i];

            if (mark->number != mark->action->unkAC) {
                if (!number && !mark->action->unkAC) {
                    mark->action->unkAC++;
                    dword_7630B4->swap(mark);
                }
                dword_7630B4->start(mark, unk_763088);
            }
            dword_7630B4->move(mark);
        }
    }
    return dword_7630B4;
}

static __inline ObjectiveMark *markFind(ObjectiveMarks *marks, EditorAction *action)
{
    int i;

    for (i = 0; i < dword_7844A8->unk041DC; i++) {
        ObjectiveMark *mark = &marks->mark[i];

        if (mark->action == action)
            return mark;
    }
    return 0;
}

/* the list of objectives in their order; returns its height */
static float sub_3244E0(int draw, Menu *menu, Rect *rect)
{
    int n = objectiveMaxUnkAC();
    float y = dword_7BA188 + rect->y0;
    float x = dword_7BA038 * 0.65f + rect->x0;
    float gap = dword_7BA188 + dword_7BA188;
    ObjectiveMarks *marks = sub_324370(menu, draw, y, gap);
    int i;

    dword_763080 = draw;
    for (i = 0; i < n; i++) {
        float top = y;
        EditorAction *action = actionFindNumber(i + 1);
        int type = dword_7844A8->mission;
        int other = action != dword_762F98;
        int help = other ? dword_52E818[type].objective : dword_52E818[type].result;

        if (marks)
            top = markFind(marks, action)->shown;
        y += sub_323C30(menu, other ? 0 : 2, type, 0, 0.0f, action->name, x, top, 1, 1, help, 0, sub_31ECD0) + gap;
    }
    return y - rect->y0;
}

void sub_324680(Menu *menu, MenuItem *line, Rect *rect) { sub_3244E0(1, menu, rect); }

/* the line from the one before on the same level down to the middle of this one */
static __forceinline void treeConnect(float x, float y, float height, unsigned int colour)
{
    if (dword_763080) {
        float y0 = dword_763074[dword_763084];
        float y1 = height * 0.5f + y;

        if (sub_30D410(&y0, &y1))
            sub_1AFA0(x, y0, x, y1, colour);
    }
}

/* a line without an object */
static float sub_3246A0(Menu *menu, int type, int help, char *text, float x, float y, float indent, unsigned int colour)
{
    float x1 = x + indent;
    float height = sub_323C30(menu, 1, type, 0, 0.0f, text, x1, y, 1, 1, help, 0, 0);

    treeConnect(x, y, height, colour);
    dword_763074[dword_763084] = height * 0.5f + y;
    sub_31EE30(menu, 0, 0, 0, x, dword_763074[dword_763084], x1, colour);
    return height;
}

void sub_324790(Menu *menu)
{
    if (sub_71880(menu, 0)) {
        sub_31F660(menu, 1, (void (*)(EditorAction *, EditorAction *))actionSetUser);
        sub_78980(menu);
    }
}

/* the conditions of the objective are those switched on in the menu */
void sub_3247C0(Menu *menu)
{
    dword_7844A8->objectives[dword_762F98->objective].conditions.count = 0;
    sub_31F660(menu, 0, sub_3208F0);
}

static int sub_324800(Menu *menu)
{
    if (sub_31F950(menu, 1))
        return 0;
    dword_7844A8->objectives[dword_762F98->objective].conditions.count = 0;
    sub_31F660(menu, 0, sub_3208F0);
    dword_76307C = 1;
    dword_783A1C = 1;
    dword_77D840 = 1;
    return 1;
}

/* on to a new condition */
void sub_324870(Menu *menu)
{
    if (sub_71880(menu, 1))
        showHelp(23);
    if (sub_324800(menu))
        sub_79B70(menu->parent, off_52EA18);
}

/* a condition is switched on or off, or chosen */
void sub_3248D0(Menu *menu)
{
    if ((menu->buttons & 0x800000) && menu->item > -1 && unk_52E8C0[dword_7844A8->mission].unk04) {
        EditorAction *action = &dword_7844A8->actions[menu->item - 2];

        action->unk1C = 1 - action->unk1C;
        sub_3247C0(menu);
        sub_78980(menu);
    }
    if (sub_71880(menu, 0)) {
        switch (sub_31FA00(menu, 1)) {
        case 2:
            sprintf(dword_7844A8->text, sub_3D7B0(3002), 10);
            sub_7A270(menu, dword_7844A8->text, 0);
            break;
        case 1: {
            MissionType *type = &unk_52E8C0[dword_7844A8->mission];

            sprintf(dword_7844A8->text, sub_3D7B0(type->conditionsText), type->maxConditions);
            sub_7A270(menu, dword_7844A8->text, 0);
            break;
        }
        case 0:
            sub_3247C0(menu);
            break;
        }
        sub_78980(menu);
    }
}

/* menu lines for the conditions that may be used; returns how many are switched on */
int sub_324A00(int (*allowed)(int category, int kind, int flags), int (*used)(EditorAction *action, int index))
{
    int n = 0;
    int flags = unk_52E8C0[dword_7844A8->mission].conditionFlags;
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action->category == 1 && action->unkA8 != 1 && allowed(1, action->type, flags) &&
            (action->users & (1 << dword_7844A8->mission))) {
            int lineFlags = 0;
            int on = used(action, i);

            if ((action->users & 2) && !on && !sub_31E850(action, 1))
                lineFlags = 8;
            sub_79D60(action->unk1C ? action->text : action->name, i + 2, lineFlags | 0x800, 0.0f, 0, 0);
            sub_7D4F0(0, 0.0f);
            sub_716D0(217);
            sub_75430(sub_71630(), on);
            n += on;
        }
    }
    return n;
}

/* the results of the objective are those switched on in the menu, and those that may not be removed */
static void sub_324B60(Menu *menu)
{
    int i;

    sub_31F850(&dword_7844A8->objectives[dword_762F98->objective]);
    for (i = 0; i < dword_7844A8->numActions; i++) {
        MenuItem *item = menuFindItem(menu, i + 1);

        if (item && item->current)
            sub_3208F0(dword_762F98, &dword_7844A8->actions[i]);
    }
}

/* on to a new result */
void sub_324C00(Menu *menu)
{
    if (!sub_31F950(menu, 2)) {
        if (sub_71880(menu, 1))
            showHelp(23);
        sub_324B60(menu);
        dword_76307C = 2;
        dword_783A1C = 1;
        dword_77D840 = 1;
        sub_79B70(menu->parent, off_52EA18);
    }
}

void sub_324C90(Menu *menu)
{
    int n = 0;
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        MenuItem *item = menuFindItem(menu, i + 1);

        if (item && item->current)
            n++;
    }
    if (sub_71880(menu, 0)) {
        switch (sub_31FA00(menu, 2)) {
        case 0:
            sub_324B60(menu);
            break;
        case 1: {
            MissionType *type = &unk_52E8C0[dword_7844A8->objectives[dword_762F98->objective].type];

            sprintf(dword_7844A8->text, sub_3D7B0(type->resultsText), type->maxResults);
            sub_7A270(menu, dword_7844A8->text, 0);
            break;
        }
        }
        sub_78980(menu);
    }
    sub_71C90(menu, 0, !n && !sub_31F8D0());
}

/* may the selected item be used for the group that is chosen on the map? */
int sub_324DA0(void)
{
    if (dword_7844A8->state == 8) {
        MapItem *item = dword_7844A8->selItem;

        if (sub_31FFB0(item->type)) {
            if (item->variant == -1)
                return 1;
            return !sub_321E10(item->variant);
        }
    }
    return 0;
}

/* the same for a placed entry */
int sub_324E00(void)
{
    if (dword_7844A8->state == 8 && dword_7844A8->selZone > -1 && !dword_7844A8->selItem) {
        if (sub_31FFB0(sub_2F8020(dword_7844A8->list[0].entry[dword_7844A8->selZone].kind))) {
            short id = dword_7844A8->list[0].entry[dword_7844A8->selZone].id;

            if (id < 0)
                return 1;
            return !sub_321E10(id);
        }
    }
    return 0;
}

/* a new condition or result for a group or an object */
void sub_324E80(int group, int target)
{
    EditorAction *action;
    int verb, category, kind;

    switch (dword_76307C) {
    case 1:
        dword_7844A8->editAction = sub_320B20(dword_763070, dword_52E0B8[dword_763070].conditionVerb, group, target);
        break;
    case 2:
        dword_7844A8->editAction = sub_320CC0(dword_763070, dword_52E0B8[dword_763070].resultVerb, group, target);
        break;
    }
    action = dword_7844A8->editAction;
    kind = action->type;
    verb = -1;
    category = 0;
    switch (action->category) {
    case 1:
        category = 1;
        break;
    case 2:
        category = 2;
        break;
    }
    if (category)
        verb = sub_322910(category, kind);
    action->verb = verb;
    if (dword_762F98 && !dword_762F98->category && dword_7844A8->state != 8)
        sub_3208F0(dword_762F98, dword_7844A8->editAction);
}

void sub_324F50(Menu *menu)
{
    kindRunIfRoomFor(menu, sub_31FFF0, menu, 0);
}

void sub_324FA0(Menu *menu)
{
    kindRunIfRoomFor(menu, sub_320010, menu, 0);
}

void sub_324FF0(Menu *menu)
{
    if (menu->item > -1) {
        if (menu->item > dword_7844A8->numObjects)
            menu->item >>= 16;
        sub_324E80(-1, menu->item);
        sub_79B70(menu->parent, off_52EA48);
    }
}

void sub_325040(Menu *menu)
{
    kindRunIfRoomFor(menu, sub_324FF0, menu, 0);
}

void sub_325090(Menu *menu)
{
    if (menu->item > -1) {
        sub_324E80(menu->item, -1);
        sub_79B70(menu->parent, off_52EA48);
    }
}

void sub_3250C0(Menu *menu)
{
    kindRunIfRoomFor(menu, sub_325090, menu, 0);
}

void sub_325110(Menu *menu)
{
    sub_324E80(menu->item, -1);
    sub_79B70(menu->parent, off_52EA48);
}

/* do the steps of the chosen group still fit into the objective being edited? (at most 10) */
static __forceinline int groupFits(Menu *menu)
{
    if (dword_762F98 && (dword_762F98->users & 2) && dword_762F98->objective > -1) {
        int n = sub_31E680(&dword_7844A8->groups[menu->item]);

        return sub_31E6E0(dword_762F98->objective) + n <= 10;
    }
    return 1;
}

void sub_325140(Menu *menu)
{
    if (groupFits(menu)) {
        kindRunIfRoomFor(menu, sub_325110, menu, 0);
    } else {
        sprintf(dword_7844A8->text, sub_3D7B0(3002), 10);
        sub_7A270(menu, dword_7844A8->text, 0);
    }
}

void sub_325230(Menu *menu)
{
    EditorAction *action = dword_7844A8->editAction;
    GroupKind *kind = &dword_52E0B8[action->type];

    if (!(kind->flags & 2))
        kind->update(action, dword_7844A8->groups, dword_7844A8->objects);
    if (!(dword_7844A8->flags & 0x800))
        sub_322540(action);
    sub_78980(menu);
}

/* menu lines with the verbs of an action */
static void sub_325290(EditorAction *action)
{
    int i;

    if (sub_322990(action) > 1) {
        sub_79DE0(sub_3D7B0(2922), -1, 0x800, 0, 0);
        sub_7D4A0(0x800, 0.0f);
        sub_716D0(250);
        if (dword_76307C == 1) {
            for (i = 0; i < 26; i++)
                if (sub_322890(i, dword_7844A8->editAction->type))
                    menuAddOptionValue((int)sub_3D7B0(dword_52E5D8[i]), i);
        } else {
            for (i = 0; i < 26; i++)
                if (sub_3228D0(i, dword_7844A8->editAction->type))
                    menuAddOptionValue((int)sub_3D7B0(dword_52E640[i]), i);
            if ((action->category == 1 || action->category == 2) && action->type == 2) {
                int kind = dword_7844A8->objects[action->target].kind;

                if (kind == 2 || kind == 4 || kind == 3)
                    menuAddOptionValue((int)sub_3D7B0(dword_52E640[17]), 17);
            }
        }
        menuBindValue(&action->verb);
        sub_783D0();
    }
}

/* the edited objective is done: a message if it was changed, and the copy goes */
void sub_325410(void)
{
    if (dword_762F98 && (unk_52E8C0[dword_7844A8->objectives[dword_762F98->objective].type].unk42 & 1) &&
        sub_3225D0(dword_762F98) && !(dword_7844A8->flags & 0x20)) {
        sub_3370A0(23);                         /* showHelp, which stays a call here */
        dword_7844A8->flags |= 0x20;
    }
    dword_7844A8->flags &= ~0x800;
    memset(&dword_7844A8->actionCopy, 0, sizeof(EditorAction));
    memset(&dword_7844A8->groupCopy, 0, sizeof(EditorGroup));
}

void sub_3254B0(Menu *menu)
{
    sub_325410();
    sub_79B70(menu->parent, off_52E9F8);
}

int sub_3254D0(Menu *menu)
{
    EditorObjective *objective = &dword_7844A8->objectives[dword_762F98->objective];

    sub_325410();
    if (dword_778D3C && !objective->type)
        return sub_7A7A0(menu);
    return (int)sub_79B70(menu->parent, off_52E9F8);
}

void sub_325530(Menu *menu)
{
    if (dword_762F98 && menu->def == off_52E8B0) {
        EditorObjective *objective = &dword_7844A8->objectives[dword_762F98->objective];

        if (dword_762F98->unkA0)
            sprintf(dword_762F98->name, sub_3D7B0(3438), dword_762F98->unkAC);
        sub_321810(&dword_7844A8->actions[objective->results[0]]);
    }
}

/* the place of a new group in the buffer: behind the last one of its kind */
static void sub_3255B0(EditorGroup *group)
{
    short index = 0;

    if (dword_7844A8->numGroups) {
        EditorGroup *last = sub_320DD0(dword_7844A8->numGroups - 1, group->kind);

        if (last)
            index = groupMaxEntries(last) * last->count + last->index;
        else
            index = 0;
    }
    group->index = index;
}

static __inline int groupCount(int kind)
{
    int i, n = 0;

    for (i = 0; i < dword_7844A8->numGroups; i++)
        if (dword_7844A8->groups[i].kind == kind)
            n++;
    return n;
}

/* after a map was loaded: the positions of the groups of kind 3, stored one after the other, go to their places */
void sub_325610(void)
{
    int groups = groupCount(3);
    int last = groupCountEntries(3) - 1;
    int i, j;

    if (groups > 1) {
        for (i = dword_7844A8->numGroups - 1; i > -1; i--) {
            EditorGroup *group = &dword_7844A8->groups[i];

            if (group->kind == 3)
                for (j = group->amount - 1; j >= 0; j--) {
                    ItemPos *from = &word_782E60[last--];

                    *sub_320FA0(group, j) = *from;
                }
        }
    }
}

/* first contents of a group */
static void sub_3256E0(EditorGroup *group)
{
    switch (group->kind) {
    case 7:
    case 9:
        if (group->index == -1)
            sub_3255B0(group);
        group->count = 1;
        group->amount = 1;
        strcpy(&unk_778D40[0][group->index], group->name);
        break;
    case 14:
        if (group->index == -1)
            sub_3255B0(group);
        group->count = 3;
        group->hasText[0] = 1;
        group->hasText[1] = 1;
        group->hasText[2] = 1;
        sub_321500(group, sub_3D7B0(0), sub_3D7B0(0));
        break;
    case 3:
    case 10:
        if (group->index == -1)
            sub_3255B0(group);
        group->count = 1;
        break;
    }
}

/* the next number for a group of this kind or item */
int sub_3257A0(EditorGroup *group, int unused)
{
    if (dword_52E0B8[group->kind].flags & 1) {
        int n = sub_321560(group->item);

        dword_7844A8->unk11488[2 + group->item]++;
        return n;
    }
    dword_7844A8->unk11488[83 + group->kind]++;
    return dword_7844A8->unk11488[83 + group->kind];
}

/* a new group; returns its number */
static int sub_325820(int kind, int item)
{
    EditorGroup *group = &dword_7844A8->groups[dword_7844A8->numGroups];

    memset(group, 0, sizeof(EditorGroup));
    group->kind = kind;
    group->unk7C = 0;
    group->item = item;
    group->unk88 = 1;
    group->unk78 = 1;
    group->index = -1;
    group->count = 0;
    groupFormatCount(group, (int)dword_7844A8->groups, sub_3257A0);
    sub_3256E0(group);
    dword_7844A8->numGroups++;
    return dword_7844A8->numGroups - 1;
}

void sub_3258B0(void)
{
    if (dword_762F98) {
        EditorAction *to;
        int group = sub_325820(14, -1);
        EditorAction *action = sub_320CC0(14, 12, group, -1);

        to = dword_762F98;
        sub_3208F0(to, action);
        sub_321500(&dword_7844A8->groups[action->group], to->name, action->name);
    }
}

/* is everything of an objective in order? */
static int sub_325910(EditorObjective *objective)
{
    int i;

    if (sub_323690(&dword_7844A8->actions[objective->action]))
        return 0;
    for (i = 0; i < objective->conditions.count; i++)
        if (sub_323690(&dword_7844A8->actions[objective->conditions.actions[i]]))
            return 0;
    for (i = 0; i < objective->numResults; i++)
        if (sub_323690(&dword_7844A8->actions[objective->results[i]]))
            return 0;
    return 1;
}

static int sub_325A20(int number)
{
    int i;

    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *objective = &dword_7844A8->objectives[i];

        if (objective->type == 1 && dword_7844A8->actions[objective->action].unkAC == number && sub_325910(objective))
            return 1;
    }
    return 0;
}

/* does every number that has items 5 or 6 on the map have an objective in order, and every objective its items? */
int sub_325AA0(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        MapTile *tile;
        MapItem *item;
        int first = 0;
        int second = 0;
        int number = i + 1;

        for (tile = dword_78400C; tile; tile = tile->next) {
            for (item = tile->items; item; item = item->next) {
                if (item->type == 5 && !first && number == item->number)
                    first = 1;
                if (item->type == 6 && !second && number == item->number)
                    second = 1;
            }
        }
        if (!first && !second) {
            if (i < dword_7844A8->unk041DC)
                return 0;
        } else if (!sub_325A20(number)) {
            return 0;
        }
    }
    return 1;
}

/* removes the actions of the groups "first" to "end" - 1, at most n, and gives the later groups their new numbers on the map */
void sub_325B40(int first, int end, int n)
{
    MapTile *tile;
    MapItem *item;
    int i;
    int removed = 0;

    for (i = first; i < end; i++) {
        EditorAction *action = sub_322150(first);

        if (action->unkA8 == 1) {
            action->unkA8 = 0;
            sub_322D40(action);
            removed++;
            i--;
            if (removed == n)
                break;
        }
    }
    for (tile = dword_78400C; tile; tile = tile->next)
        for (item = tile->items; item; item = item->next)
            if (item->variant >= end)
                item->variant -= n;
    sub_321D30(n, end);
}

/* removes the actions in use whose group is not on the map */
void sub_325C10(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action->unkA8 == 1 && action->category && !sub_2FE520(action->group)) {
            action->unkA8 = 0;
            sub_322D40(action);
            i--;
            sub_3220E0();
        }
    }
}

/* what is left of objectives that lost their conditions or results */
void sub_325C90(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *objective = &dword_7844A8->objectives[i];
        EditorAction *action = 0;

        if (!(objective->numResults >= 1 && objective->conditions.count >= 1) &&
            dword_7844A8->actions[objective->action].unkA8 == 1) {
            if (objective->conditions.count > 0)
                action = &dword_7844A8->actions[objective->conditions.actions[0]];
            else if (objective->numResults > 0)
                action = &dword_7844A8->actions[objective->results[0]];
            if (action && (action->type != 8 || action->verb != 19)) {
                action->unkA8 = 0;
                sub_322D40(action);
            }
        }
    }
}

/* removes the empty objectives; the index of the first condition runs along with the counter as in the original */
void sub_325D60(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *objective = &dword_7844A8->objectives[i];
        EditorAction *action = &dword_7844A8->actions[objective->action];
        EditorAction *condition = &dword_7844A8->actions[objective->conditions.actions[i]];

        if (action->unkA8 == 1 && !objective->numResults &&
            (!objective->conditions.count || (condition->type == 8 && condition->verb == 19))) {
            EditorAction *own;

            if (objective->action == dword_7844A8->unk00284)
                dword_7844A8->unk00284 = -1;
            own = &dword_7844A8->actions[objective->action];
            objective->unk21C = 0;
            own->unkA8 = 0;
            dword_7844A8->objectivesUsed--;
            sub_322D40(action);
            i--;
        }
    }
}

/* the first group from i on that is on the map as an item, and (the next one) as a placed entry */
static __inline int nextItemGroup(int i)
{
    for (; i < dword_7844A8->numGroups; i++)
        if (sub_2FE480(0, i))
            return i;
    return dword_7844A8->numGroups;
}

static __inline int nextEntryGroup(int i)
{
    for (; i < dword_7844A8->numGroups; i++)
        if (sub_2FE4E0(i) != -1)
            return i;
    return dword_7844A8->numGroups;
}

/* removes everything that refers to groups that are no longer on the map */
void sub_325E80(void)
{
    for (;;) {
        int a = sub_321D90(0, 0);
        int b = sub_321D90(0, 11);
        int first, item, entry;

        if (a == -1 && b == -1)
            break;
        if (a == -1)
            first = b;
        else if (b == -1)
            first = a;
        else
            first = a > b ? b : a;
        item = nextItemGroup(first + 1);
        entry = nextEntryGroup(first + 1);
        sub_325B40(first, item <= entry ? item : entry, item - first);
    }
    sub_325C10();
    sub_325C90();
    sub_325D60();
}

/* a first objective, for an item that was placed: a condition with the item in it */
void sub_325F60(void)
{
    if (dword_7844A8->objectivesUsed < 10) {
        EditorAction *action, *condition;
        int index, group;

        dword_7844A8->mission = 0;
        action = sub_320990();
        index = dword_7844A8->objectives[action->objective].action;
        group = dword_7844A8->selItem->variant;
        if (group <= -1) {
            group = sub_325820(0, 67);
            dword_7844A8->selItem->variant = group;
        }
        dword_7844A8->groups[group].unk7C = 1;
        condition = sub_320B20(0, 4, group, -1);
        sub_3208F0(&dword_7844A8->actions[index], condition);
        dword_7844A8->objectivesUsed++;
        dword_7844A8->objectives[action->objective].unk21C = 1;
        condition = &dword_7844A8->actions[index];
        condition->unkA8 = 1;
        sub_321620(condition, dword_7844A8->groups);
        condition = &dword_7844A8->actions[dword_7844A8->objectives[dword_7844A8->actions[index].objective].conditions.actions[0]];
        condition->unkA8 = 1;
        sub_321620(condition, dword_7844A8->groups);
    }
}

/* the action being edited becomes the result of the last objective, if that has none */
void sub_3260A0(void)
{
    EditorAction *action = dword_7844A8->editAction;

    if (action) {
        int group = action->group;
        int results = dword_7844A8->objectives[dword_7844A8->numObjectives - 1].numResults;
        int index = dword_7844A8->objectives[dword_7844A8->numObjectives - 1].action;

        if (results < 1) {
            dword_7844A8->editAction->objective = dword_7844A8->actions[index].objective;
            sub_321FD0(dword_7844A8->editAction, dword_7844A8->groups[group].item);
            sub_3208F0(&dword_7844A8->actions[index], dword_7844A8->editAction);
            action = &dword_7844A8->actions[dword_7844A8->objectives[dword_7844A8->actions[index].objective].results[0]];
            action->unkA8 = 1;
            sub_321620(action, dword_7844A8->groups);
            showHelp(3);
        }
        sub_3220E0();
    }
}

/* removes a part of an objective: 0 the whole, 1 its first condition, 2 its first result */
static void sub_3261B0(int objective, int part)
{
    int index;

    switch (part) {
    case 0: {
        EditorObjective *p = &dword_7844A8->objectives[objective];
        EditorAction *action = &dword_7844A8->actions[p->action];

        p->unk21C = 0;
        action->unkA8 = 0;
        dword_7844A8->objectivesUsed--;
        index = dword_7844A8->objectives[objective].action;
        break;
    }
    case 1:
        index = dword_7844A8->objectives[objective].conditions.actions[0];
        dword_7844A8->actions[index].unkA8 = 0;
        break;
    case 2:
        index = dword_7844A8->objectives[objective].results[0];
        dword_7844A8->actions[index].unkA8 = 0;
        break;
    default:
        return;
    }
    if (index != -1) {
        EditorAction *removed = &dword_7844A8->actions[index];

        sub_322D40(removed);
    }
}

/* takes the objective away but keeps its result, and closes the menu.
   A guess, the name too: the original has this code once, for the answers -1 and 2 together. Two cases that both call it give every byte; one body under both labels
   exchanges the registers of objective and its offset (32629e) */
static __forceinline void keepResult(Menu *menu, int objective)
{
    sub_3261B0(objective, 1);
    sub_3261B0(objective, 0);
    sub_2FB3C0(menu);
}

/* the answer to a question: 0 another result, 1 without the objective, 2 or none the same with its result kept */
void sub_326280(Menu *menu)
{
    int objective = -1;
    int group = sub_322200();

    if (group != -1)
        objective = sub_322190(group);
    else if (dword_7844A8->numObjectives > 0)
        objective = dword_7844A8->numObjectives - 1;
    if (objective != -1) {
        switch (menu->item) {
        case -1:
            keepResult(menu, objective);
            break;
        case 0:
            sub_3261B0(objective, 2);
            sub_79B70(dword_7842A8, off_52EA58);
            break;
        case 1:
            sub_3261B0(objective, 2);
            sub_3261B0(objective, 1);
            sub_3261B0(objective, 0);
            if (!(dword_7844A8->flags & 0x20)) {
                sub_3370A0(3);                  /* showHelp, which stays a call here */
                dword_7844A8->flags |= 0x20;
            }
            if (menu->parent)
                sub_2FB3C0(menu);
            break;
        case 2:
            keepResult(menu, objective);
            break;
        }
    }
    sub_3220E0();
}

int sub_326460(void)
{
    return sub_322840(1) > 0;
}

/* opens the screen of an action or an objective */
void sub_326480(Menu *menu, int unused, int type, EditorAction *action)
{
    dword_7844A8->editAction = action;
    dword_7844A8->mission = type;
    dword_762F98 = action;
    dword_76307C = dword_7844A8->editAction->category;
    dword_778D3C = 0;
    dword_783A1C = 0;
    dword_77D840 = 0;
    switch (action->category) {
    case 0: {
        MissionType *p = &unk_52E8C0[dword_7844A8->objectives[action->objective].type];

        if (p->unk42 & 1)
            sub_322540(action);
        sub_79B70(menu->parent->parent, p->editScreen);
        break;
    }
    case 1:
    case 2:
        if (!dword_7844A8->editAction->category || dword_7844A8->editAction->type != 8)
            sub_79B70(menu->parent->parent, off_52EA48);
        break;
    }
}

/* goes on to a new action, if there is room in the map file */
void sub_326550(Menu *menu, int category, int type)
{
    if (sub_300670(dword_52E6BC[category].size(type)))
        sub_322AC0(category, type, menu);
    else
        sub_2FB750(menu);
}

/* is anything wrong with the objectives of a type? */
int sub_3265A0(int type)
{
    int i;

    for (i = 0; i < dword_7844A8->numObjectives; i++) {
        EditorObjective *objective = &dword_7844A8->objectives[i];
        EditorAction *action = &dword_7844A8->actions[objective->action];

        if (objective->type == type && sub_323690(action))
            return 1;
    }
    return 0;
}

/* the same for the actions of a category */
static int sub_326630(int category)
{
    int i;

    for (i = 0; i < dword_7844A8->numActions; i++) {
        EditorAction *action = &dword_7844A8->actions[i];

        if (action->category == category && sub_323690(action))
            return 1;
    }
    return 0;
}

/* a condition */
static float sub_3266B0(Menu *menu, int type, float x, float y, float indent, unsigned int colour, int sense, EditorAction *action, int help)
{
    char *text = sense == 1 || sense == 3 ? action->text : action->name;
    float x1 = x + indent;
    float height = sub_323C30(menu, 1, type, action, 0.0f, text, x1, y, 1, 1, help, sub_326480, sub_31ECD0);

    treeConnect(x, y, height, colour);
    dword_763074[dword_763084] = height * 0.5f + y;
    sub_31EE30(menu, 0, 0, 0, x, dword_763074[dword_763084], x1, colour);
    return height;
}

/* a result */
static float sub_3267C0(Menu *menu, int type, float x, float y, float indent, unsigned int colour, EditorAction *action, int help)
{
    float x1 = x + indent;
    float height = sub_323C30(menu, 2, type, action, 0.0f, action->name, x1, y, 1, 1, help, sub_326480, sub_31ECD0);

    treeConnect(x, y, height, colour);
    dword_763074[dword_763084] = height * 0.5f + y;
    sub_31EE30(menu, 0, 0, 0, x, dword_763074[dword_763084], x1, colour);
    return height;
}

/* the heading, which adds a new one */
static float sub_3268C0(Menu *menu, int type, float x, float indent, float y, unsigned int colour)
{
    float x1 = x + indent;
    int size = (int)sub_323C30(menu, dword_7844A8->unk00244, type, 0, 0.0f, sub_3D7B0(dword_52E6BC[dword_7844A8->unk00244].titles[type]),
                                          x1, y, 0, 1, dword_52E818[type].heading[dword_7844A8->unk00244], (LineClick)sub_326550, sub_31ECD0);

    dword_763074[dword_763084] = size * 0.5f + y;
    sub_31EE30(menu, 0, 0, 0, x, dword_763074[dword_763084], x1, colour);
    return (float)size;
}

static __inline int actionCount(int category)
{
    int i, n = 0;

    for (i = 0; i < dword_7844A8->numActions; i++)
        if (dword_7844A8->actions[i].category == category)
            n++;
    return n;
}

static __inline void treePush(void)
{
    dword_763084++;
    dword_763074[dword_763084] = dword_763074[dword_763084 - 1];
}

/* has an objective conditions or results to show below it? */
static __inline int hasBranches(EditorAction *action)
{
    if (!action->category) {
        EditorObjective *objective = &dword_7844A8->objectives[action->objective];

        if (objective->conditions.count || objective->numResults)
            return 1;
    }
    return 0;
}

static __inline void treePop(Menu *menu)
{
    sub_31EE30(menu, -1, 0, 0, 0.0f, 0.0f, 0.0f, 0);
    dword_763084--;
}

static __inline char *nameCopy(char *name)
{
    char *copy = memAlloc(64, 0);

    memcpy(copy, name, 64);
    return copy;
}

/* the tree of the objectives, conditions or results of a mission type. Returns its height; draws only when "draw" is set. */
static float sub_326990(MenuItem *line, Rect *rect, int type, Menu *menu, int draw)
{
    float x = (dword_7BA038 * 0.65f) + rect->x0;
    float y = rect->y0 + dword_7BA188;
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
    float indent = dword_7BA038 * 4.0f;
    float indent2 = dword_7BA038 * 8.0f;
    float gap = dword_7BA188 * 2.0f;
    float height;
    int i, j;

    dword_763068 = 0;
    if (sub_31E450())
        dword_7630AC = 0;
    dword_783A20[0].kind = -1;
    dword_783A20[1].kind = -1;
    dword_763084 = 0;
    dword_763080 = draw;
    if (draw && menuCursorInRect(&line->rect))
        dword_763068 = 1;
    y = sub_3268C0(menu, type, x, indent, y, colour) + gap + y;
    if (dword_7844A8->unk00244 == 0) {
        int n;

        for (i = 0, n = 1; i < actionCount(0); i++) {
            EditorObjective *objective = &dword_7844A8->objectives[i];
            float left = x + indent;

            if (dword_7844A8->actions[objective->action].unkA8 != 1 && objective->type == type) {
                EditorObjective *shown = 0;
                EditorAction *action;
                float x1;

                switch (objective->type) {
                case 0:
                    shown = objective;
                    break;
                case 1:
                    shown = sub_31F270(n);
                    break;
                }
                n++;
                action = &dword_7844A8->actions[shown->action];
                if (action == dword_762F98 && menu->state == 2)
                {
                    float above = absf(y - rect->y0);
                    float whole = absf(rect->y1 - rect->y0);

                    sub_736F0(menu, above / whole);
                }
                x1 = left + indent;
                height = sub_323C30(menu, 0, type, action, 0.0f, action->name, x1, y, 1, 1, dword_52E818[type].objective, sub_326480, sub_31ECD0);
                treeConnect(x, y, height, colour);
                dword_763074[dword_763084] = height * 0.5f + y;
                y = height + gap + y;
                if (!hasBranches(action)) {
                    sub_31EE30(menu, 0, 0, 0, x, dword_763074[dword_763084], x1, colour);
                } else {
                    sub_31EE30(menu, 0, 0, 0, x, dword_763074[dword_763084], x + indent, colour);
                    sub_31EE30(menu, (action->unk18 != 0) + 1, action, 0, left, dword_763074[dword_763084], x1, colour);
                    if (action->unk18) {
                        treePush();
                        for (j = 0; j < shown->conditions.count; j++)
                            y = sub_3266B0(menu, type, left, y, indent2, colour, shown->conditions.unk30[j], &dword_7844A8->actions[shown->conditions.actions[j]], dword_52E818[type].condition) + gap + y;
                        for (j = 0; j < shown->numResults; j++)
                            y = sub_3267C0(menu, type, left, y, indent2, colour, &dword_7844A8->actions[shown->results[j]], dword_52E818[type].result) + gap + y;
                        treePop(menu);
                    }
                }
            }
        }
        for (i = 0; i < 4; i++) {
            EditorUser *user = &dword_7844A8->user[type][i];
            int node = (dword_7844A8->user[type][i].unk00 != 0) + 1;
            float left = x + indent;

            if (dword_7844A8->user[type][i].unk04) {
                float space, x1;
                int empty;

                if (sub_31DD40(type, i) || dword_7844A8->user[type][i].unk08[0] || dword_7844A8->user[type][i].unk08[1]) {
                    space = 0.0f;
                    empty = 0;
                } else {
                    space = indent;
                    empty = 1;
                }
                x1 = left + indent;
                height = sub_323C30(menu, unk_52E948[i].unk1C, type, user, 0.0f, sub_3D7B0(unk_52E948[i].unk10), x1, y, 1, 0,
                                    dword_52E818[type].user, sub_31FC50, sub_323B50);
                treeConnect(x, y, height, colour);
                dword_763074[dword_763084] = height * 0.5f + y;
                sub_31EE30(menu, 0, 0, 0, left - indent, dword_763074[dword_763084], space + left, colour);
                y = height + gap + y;
                if (!empty) {
                    sub_31EE30(menu, node, user, sub_31DE30, left, dword_763074[dword_763084], x1, colour);
                    if (dword_7844A8->user[type][i].unk00) {
                        treePush();
                        for (j = 0; j < dword_7844A8->numActions; j++) {
                            EditorAction *action = &dword_7844A8->actions[j];

                            if ((action->users & (1 << unk_52E948[i].type)) && (action->users & (1 << type)))
                                y = sub_3266B0(menu, type, left, y, indent2, colour, action->unk1C != 0, action, dword_52E818[type].userAction) + gap + y;
                        }
                        if (dword_7844A8->user[type][i].unk08[0])
                            y = sub_3246A0(menu, type, 269, sub_3D7B0(2889), left, y, indent2, colour) + gap + y;
                        if (dword_7844A8->user[type][i].unk08[1])
                            y = sub_3246A0(menu, type, 270, sub_3D7B0(2890), left, y, indent2, colour) + gap + y;
                        treePop(menu);
                    }
                }
            }
        }
    } else if (dword_7844A8->unk00244 == 1) {
        for (i = dword_7844A8->numActions - 1; i >= 0; i--) {
            EditorAction *action = &dword_7844A8->actions[i];

            if (action->category == 1 && action->unkA8 != 1)
                y = sub_3266B0(menu, type, x, y, indent2, colour, -1, action, dword_52E818[type].condition) + gap + y;
        }
    } else if (dword_7844A8->unk00244 == 2) {
        for (i = dword_7844A8->numActions - 1; i >= 0; i--) {
            EditorAction *action = &dword_7844A8->actions[i];

            if (action->category == 2 && action->unkA8 != 1)
                y = sub_3267C0(menu, type, x, y, indent2, colour, action, dword_52E818[type].result) + gap + y;
        }
    }
    sub_31EE30(menu, -1, 0, 0, 0.0f, 0.0f, 0.0f, 0);
    y += dword_7BA188;
    if (dword_7630AC) {
        dword_7630B0 = nameCopy(dword_7630AC->name);
        sub_322D40(dword_7630AC);
        dword_7630AC = 0;
        sub_746D0(menu);
        showHelp(21);
    }
    return y - rect->y0;
}

/* are there two lists, one for each mission type? */
static __inline int hasBothTitles(void)
{
    int i;

    for (i = 0; i < 2; i++)
        if (dword_52E6BC[dword_7844A8->unk00244].titles[i] <= 0)
            return 0;
    return 1;
}

void sub_327520(Menu *menu, MenuItem *line, Rect *rect)
{
    int i;
    float height;

    if (hasBothTitles()) {
        for (i = 0; i < 2; i++) {
            height = sub_326990(line, rect, i, menu, 1);
            rect->y0 += height;
            rect->y1 += height;
        }
    } else {
        sub_326990(line, rect, 0, menu, 1);
    }
}

/* the screens with the tree and with the order of the objectives */
void sub_3275B0(Menu *menu)
{
    int style = menuStyleSelect(1);
    int state = menuStyleSetState(0);
    float height = sub_326990(0, &flt_7630B8, 0, menu, 0);

    if (menu->def == off_52E9D8) {
        if (hasBothTitles())
            height += sub_326990(0, &flt_7630B8, 1, menu, 0);
    } else if (menu->def == off_52E9E8) {
        height = sub_3244E0(0, menu, &flt_7630B8);
    }
    height *= dword_7BA030;
    sub_75B70(0, 0, 65.0f, 0, sub_2FB090);
    sub_78170(70.0f, 0, 3.0f, 3.0f);
    sub_71B10(0, 0.0f, 1, 1);
    if (menu->def == off_52E9D8)
        sub_793E0(0, height, sub_327520);
    else if (menu->def == off_52E9E8)
        sub_793E0(0, height, sub_324680);
    sub_781A0();
    sub_75E70();
    menuStyleSelect(style);
    menuStyleSetState(state);
}

/* a button of the page with the three lists; a mark beside it when something in the list is wrong */
static void sub_3276F0(Menu *menu, MenuItem *line, Rect *rect, unsigned int *colours, int mark)
{
    float light = menuCursorInRect(rect) ? 1.5f : 0.6f;
    unsigned int c1, c2;

    c1 = sub_154E90(colours[0], light);
    c2 = sub_154E90(colours[1], light);
    c1 = colourScaleAlpha(c1, menu->alpha);
    c2 = colourScaleAlpha(c2, menu->alpha);
    c2 = SWAP(c2);
    c1 = SWAP(c1);
    sub_1A6F0(rect->x0, rect->y0, rect->x1, rect->y1, c1, c1, c2, c2);
    if (mark && menu->unk1B8 == 1.0f && sub_326630(line->id))
        sub_31EB40(rect->x1 - 8.0f, rect->y0 - 4.0f, 1.0f);
}

void sub_327830(Menu *menu, MenuItem *line, Rect *rect)
{
    unsigned int colours[2];

    switch (line->id) {
    case 0:
        colours[0] = dword_52E6BC[2].colour;
        colours[1] = dword_52E6BC[2].colour2;
        break;
    case 1:
        colours[0] = dword_52E6BC[1].colour;
        colours[1] = dword_52E6BC[1].colour2;
        break;
    case 2:
        colours[0] = dword_52E6BC[0].colour;
        colours[1] = dword_52E6BC[0].colour2;
        break;
    }
    sub_3276F0(menu, line, rect, colours, 1);
}

void sub_327890(Menu *menu, MenuItem *line, Rect *rect)
{
    unsigned int colours[2];

    colours[0] = dword_52E6BC[3].colour;
    colours[1] = dword_52E6BC[3].colour2;
    sub_3276F0(menu, line, rect, colours, 0);
}

static __inline int userText(int type) { return actionTextFind(type)->unk04; }

/* the overview of the mission: one line for each category and one for the users */
void sub_3278D0(Menu *menu)
{
    int i;
    Menu *page;

    sub_75B70(0x408410, 0, 30.0f, 0, sub_2FB090);
    sub_71B10(0, 0.0f, 1, 1);
    sub_71C50(0x30000);
    for (i = 0; i < 3; i++) {
        char *text = sub_3D7B0(dword_52E6A8[i][0]);

        sub_79D60(text, i, 0x4000600, 0.0f, sub_31F640, sub_327830);
        sub_716D0(i + 195);
        sub_795B0(1.5f);
    }
    sub_79D60(sub_3D7B0(2879), -1, 0x4000600, 0.0f, sub_31E040, sub_327890);
    sub_716D0(198);
    sub_795B0(1.5f);
    sub_75E70();
    sub_77320(dword_7BB1E8, menuTop());
    menu->unk218 = 2;
    page = sub_78E50(menu, off_52E9D8, 2);
    sub_77360(page, 32.0f, menuTop() + 3.0f);
    sub_773B0(menu, page);
}

/* the settings of one user of the script. first and second: the two flags are bound to a line of the menu each and read again for the count. That they have
   names is a guess: written as user->unk08[0] and [1] at both places the original's order of the two loads for the sum does not come */
void sub_327A70(Menu *menu)
{
    EditorUser *user = &dword_7844A8->user[dword_7844A8->mission][dword_76306C - 2];
    char *text;
    int count;
    int *first, *second;

    dword_7844A8->unk11484 = 0;
    sprintf((char *)dword_7844A8, sub_3D7B0(2888), sub_3D7B0(userText(dword_76306C)));
    sub_75B70(0x8400, sub_3D7B0(sub_31DC10(dword_76306C)), 50.0f, 0, sub_361710);
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x28000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_79D60(sub_3D7B0(2884), -1, 0xC00, 0.0f, sub_31F700, 0);
    sub_716D0(268);
    sub_784A0(2.0f);
    count = sub_324A00(groupKindHasFlag, sub_31F6E0);
    text = sub_3D7B0(2889);
    sub_79D60(text, -1, 0x800, 0.0f, 0, 0);
    sub_7D4F0(0, 0.0f);
    sub_716D0(269);
    first = &user->unk08[0];
    menuBindBool(first);
    text = sub_3D7B0(2890);
    sub_79D60(text, -1, 0x800, 0.0f, 0, 0);
    sub_7D4F0(0, 0.0f);
    sub_716D0(270);
    second = &user->unk08[1];
    menuBindBool(second);
    sub_784A0(2.0f);
    {
        char *off = sub_3D7B0(2891);
        char *on = sub_3D7B0(2892);

        sub_79D60(0, -1, 0x4900, 0.0f, 0, 0);
        sub_7D4A0(0x900, 0.0f);
        sub_716D0(271);
        menuAddOption((int)on);
        menuAddOption((int)off);
    }
    menuBindBool(&user->unk08[2]);
    count += (*first != 0) + (*second != 0);
    sub_71C70(sub_71630(), count <= 1);
    sub_79D60(sub_3D7B0(2910), -1, 0, 0.0f, sub_361710, 0);
    sub_71C70(sub_71630(), count == 0);
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
    menu->unk218 |= 4;
}

/* back to the first page of an objective */
static __inline void openEditScreen(Menu *menu, MissionType *type)
{
    if (dword_762F98 && (type->unk42 & 1))
        sub_322540(dword_762F98);
    sub_79B70(menu->parent, type->editScreen);
}

/* the conditions are chosen: on to the next page of the objective or back to its first */
void sub_327DD0(Menu *menu)
{
    MissionType *type = &unk_52E8C0[dword_7844A8->mission];
    void *screen;

    if (sub_71880(menu, 1))
        showHelp(23);
    sub_3247C0(menu);
    if (dword_778D3C) {
        screen = type->nextScreen;
    } else {
        if (dword_762F98 && (type->unk42 & 1))
            sub_322540(dword_762F98);
        screen = type->editScreen;
    }
    sub_79B70(menu->parent, screen);
}

void sub_327EB0(Menu *menu)
{
    if (sub_71880(menu, 1))
        showHelp(23);
    sub_3247C0(menu);
    if (dword_778D3C) {
        sub_79B70(menu->parent, off_52E9F8);
        return;
    }
    openEditScreen(menu, &unk_52E8C0[dword_7844A8->mission]);
}

/* page: the conditions of an objective */
void sub_327F90(Menu *menu)
{
    EditorObjective *objective = &dword_7844A8->objectives[dword_762F98->objective];
    MissionType *type = &unk_52E8C0[dword_7844A8->mission];
    MenuItem *item;
    int n;

    sub_75B70(0x8400, sub_3D7B0(3432), 50.0f, 0, sub_327EB0);
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x28000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_79D60(sub_3D7B0(2884), -1, 0x800, 0.0f, sub_324870, 0);
    sub_716D0(216);
    sub_784A0(2.0f);
    n = sub_324A00(sub_31FB70, sub_31F7D0);
    sub_784A0(2.0f);
    item = sub_79D60(0, 0, 0x4900, 0.0f, 0, 0);
    item->font = 5;
    item->unkBC = 5;
    sub_7D4A0(0, 0.0f);
    sub_716D0(218);
    menuAddOption((int)sub_3D7B0(3435));
    menuAddOption((int)sub_3D7B0(3436));
    menuBindBool(&objective->conditions.unk00);
    sub_71C70(sub_71630(), n <= 1);
    sub_79D60(sub_3D7B0(dword_778D3C ? 2909 : 2910), 1, 0, 0.0f, sub_327DD0, 0);
    sub_716D0(219);
    sub_71C70(sub_71630(), n == 0);
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    if (type->unk04)
        sub_74A00(3, sub_3D7B0(2918), 0, 0);
    sub_75E70();
    menu->unk218 |= 4;
}

/* the results are chosen: back to the first page of the objective */
void sub_328210(Menu *menu)
{
    MissionType *type = &unk_52E8C0[dword_7844A8->mission];

    if (sub_71880(menu, 1))
        showHelp(23);
    sub_324B60(menu);
    openEditScreen(menu, type);
}

void sub_3282A0(Menu *menu)
{
    if (sub_71880(menu, 1))
        showHelp(23);
    sub_324B60(menu);
    if (dword_778D3C) {
        sub_79B70(menu->parent, off_52E9F8);
        return;
    }
    openEditScreen(menu, &unk_52E8C0[dword_7844A8->mission]);
}

/* is the action one of the results of the objective? */
static __inline int hasResult(EditorObjective *objective, int action)
{
    int i;

    for (i = 0; i < objective->numResults; i++)
        if (action == objective->results[i])
            return 1;
    return 0;
}

/* page: the results of an objective */
void sub_328350(Menu *menu)
{
    int i;

    sub_75B70(0x8400, sub_3D7B0(3433), 50.0f, 0, sub_3282A0);
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x28000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_79D60(sub_3D7B0(2885), -1, 0, 0.0f, sub_324C00, 0);
    sub_716D0(220);
    sub_784A0(2.0f);
    for (i = 0; i < dword_7844A8->numActions; i++) {
        if (dword_7844A8->actions[i].category == 2 && dword_7844A8->actions[i].unkA8 != 1 && sub_31FB70(2, dword_7844A8->actions[i].type, -1) &&
            (dword_7844A8->actions[i].users & (1 << dword_7844A8->mission))) {
            sub_79D60(dword_7844A8->actions[i].name, i + 1, 0x800, 0.0f, 0, 0);
            sub_7D4F0(0, 0.0f);
            sub_716D0(221);
            sub_75430(sub_71630(), hasResult(&dword_7844A8->objectives[dword_762F98->objective], i));
        }
    }
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(dword_778D3C ? 2909 : 2910), 0, 0, 0.0f, sub_328210, 0);
    sub_716D0(222);
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
    menu->unk218 |= 4;
}

static int sub_328600(int item)
{
    int group = sub_325820(dword_763070, item);

    dword_7844A8->groups[group].unk7C = 1;
    return group;
}

/* has the map file room for a group of the chosen kind? */
static __inline int kindHasSpace(void)
{
    int (*size)(int, int) = dword_52E0B8[dword_763070].size;

    if (size && !sub_300670(size(dword_763070, 1)))
        return 0;
    return 1;
}

/* calls f(item) if the map file has room; -1 = nothing was made */
static __inline int kindCallIfRoom(Menu *menu, int (*f)(int), int item)
{
    int result = -1;

    if (kindHasSpace()) {
        if (f && item > -1 && item < 80)
            result = f(item);
    } else {
        sub_2FB750(menu);
    }
    return result;
}

/* a new group of the chosen kind for an item, if the map file has room */
int sub_328630(int item)
{
    return kindCallIfRoom(dword_7842A8, sub_328600, item);
}

static __inline int kindHasRoom(int id)
{
    int max = dword_52E0B8[id].max;

    if (max == -1)
        return 1;
    return sub_31D9F0(id) + 1 <= max;
}

void sub_3286A0(Menu *menu)
{
    if (menu->item > -1) {
        int group = sub_325820(dword_763070, menu->item);

        sub_324E80(group, -1);
        sub_79B70(menu->parent, off_52EA48);
    }
}

void sub_3286E0(Menu *menu)
{
    kindRunIfRoomFor(menu, sub_3286A0, menu, 1);
}

/* a new group of the chosen kind and an action for it, if there can be another */
void sub_328730(Menu *menu)
{
    int id = dword_763070;
    GroupKind *kind = &dword_52E0B8[id];

    if (kindHasRoom(id)) {
        int group = sub_325820(id, -1);

        sub_324E80(group, -1);
        sub_79B70(menu->parent, off_52EA48);
    } else {
        sub_7A270(menu, sub_31FAF0(kind), 0);
    }
}

/* calls f(argument) if the map file has room for a group of the chosen kind */
static __inline void kindRunIfRoom(Menu *menu, void (*f)(Menu *), Menu *argument)
{
    if (kindHasSpace()) {
        if (f && argument)
            f(argument);
    } else {
        sub_2FB750(menu);
    }
}

void sub_3287B0(Menu *menu)
{
    kindRunIfRoom(menu, sub_328730, menu);
}

/* the page of the objective that follows an action */
/* a row with a picture is higher when the item has a text (a guess from sub_3201D0) */
static __inline float pictureHeight(void) { return sub_3201D0() ? 14.039999f : 11.88f; }

/* does an action have a number? */
static __inline int hasAmount(int category, int type, int verb)
{
    if (category == 1 && type == 4)
        return 1;
    if ((type == 5 || type == 6 || type == 13) && (category == 1 || (category == 2 && (verb == 3 || verb == 4))))
        return 1;
    return 0;
}

static __inline void *screenAfter(EditorAction *action, MissionType *type)
{
    void *screen = 0;

    switch (action->category) {
    case 1:
        screen = type->screen;
        break;
    case 2:
        if (action->type == 14) {
            if (type->unk42 & 1)
                sub_322540(dword_762F98);
            screen = type->editScreen;
        } else {
            screen = type->nextScreen;
        }
        break;
    }
    return screen;
}

void sub_328800(Menu *menu)
{
    int group = sub_325820(dword_763070, -1);

    dword_7844A8->groups[group].unk7C = menu->item;
    sub_324E80(group, -1);
    sub_79B70(menu->parent, off_52EA48);
}

/* the page on which a condition or a result gets what it is about */
void sub_328850(Menu *menu)
{
    int i;
    int title = dword_52E0B8[dword_763070].unk04[0];

    sub_75B70(0xA400, sub_3D7B0(title), 50.0f, 0, 0);
    sub_71B10(1, 0.0f, 1, 1);
    sub_71C50(0x28000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    if (dword_52E0B8[dword_763070].flags & 1) {
        MissionType *type = &unk_52E8C0[dword_7844A8->mission];

        if (dword_763070 == 0) {
            sub_79D60(sub_3D7B0(2940), -1, 0x800, 2.0f, sub_324F50, 0);
            sub_784A0(2.0f);
            type->list(dword_763070, sub_3286E0);
        } else if (dword_763070 == 1) {
            sub_79D60(sub_3D7B0(2941), -1, 0x800, 2.0f, sub_324F50, 0);
            sub_784A0(2.0f);
            type->list(dword_763070, sub_3286E0);
        } else if (dword_763070 == 11) {
            sub_79D60(sub_3D7B0(2942), -1, 0x800, 2.0f, sub_324FA0, 0);
            sub_784A0(2.0f);
            sub_79D60(sub_3D7B0(dword_52E0B8[dword_763070].unk04[1]), 70, 0, 2.0f, sub_3286E0, 0);
        }
    } else if (dword_763070 == 2) {
        menu->unk218 = 1;
        for (i = dword_7844A8->numObjects - 1; i >= 0; i--)
            sub_31D4C0(i, sub_325040, sub_325040);
    } else if (dword_763070 == 12) {
        for (i = dword_7844A8->numGroups - 1; i >= 0; i--) {
            if (dword_7844A8->groups[i].kind == 5 || dword_7844A8->groups[i].kind == 4 || dword_7844A8->groups[i].kind == 7)
                sub_79D60(dword_7844A8->groups[i].name, i, 0, 2.0f, sub_3250C0, 0);
        }
    } else if (dword_763070 == 15) {
        sub_3200D0(sub_328800, sub_3200A0, 32);
    } else {
        sub_79D60(sub_3D7B0(dword_52E0B8[dword_763070].unk04[1]), -1, 0, 2.0f, sub_3287B0, 0);
        sub_784A0(2.0f);
        for (i = dword_7844A8->numGroups - 1; i >= 0; i--) {
            if (dword_7844A8->groups[i].kind == dword_763070)
                sub_79D60(dword_7844A8->groups[i].name, i, 0, 2.0f, sub_325140, 0);
        }
    }
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
    menu->unk218 |= 4;
}

/* a condition or result is done: back to where it came from */
void sub_328BF0(Menu *menu)
{
    EditorAction *action = dword_7844A8->editAction;
    void *screen;

    if (!dword_778D3C && !dword_77D840) {
        if (dword_7844A8->flags & 0x10000) {
            screen = off_52EA08;
            dword_7844A8->flags &= ~0x10000;
        } else {
            screen = off_52E9F8;
        }
    } else {
        screen = screenAfter(action, &unk_52E8C0[dword_7844A8->objectives[dword_762F98->objective].type]);
    }
    sub_321B80();
    if (sub_71880(menu, 1) || sub_3225D0(action))
        showHelp(22);
    dword_7844A8->flags &= ~0x800;
    memset(&dword_7844A8->actionCopy, 0, sizeof(EditorAction));
    memset(&dword_7844A8->groupCopy, 0, sizeof(EditorGroup));
    sub_79B70(menu->parent, screen);
}

/* the page of a condition or a result: what it is about, its texts and its number */
void sub_328D20(Menu *menu)
{
    GroupKind *kind = &dword_52E0B8[dword_7844A8->editAction->type];
    int title = dword_76307C == 1 ? 3451 : 3449;
    int verbs = dword_76307C == 1 ? kind->conditionVerbs : kind->resultVerbs;
    EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];
    EditorAction *action = dword_7844A8->editAction;
    int i;

    sub_75B70(0x8400, sub_3D7B0(title), 55.0f, 0, sub_328BF0);
    sub_71B10(1, 0.0f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_79460(sub_3D7B0(dword_76307C == 1 ? 2920 : 2921), -1, 0, 0, 0);
    sub_79D60(dword_7844A8->editAction->name, -1, 0x804, 2.0f, 0, 0);
    sub_783D0();
    if (!(kind->flags & 2) && ((dword_7844A8->editAction->type != 9 && dword_7844A8->editAction->type != 12) ||
                               (dword_7844A8->editAction->group < 0 && dword_7844A8->editAction->target < 0))) {
        sub_79DE0(sub_3D7B0(kind->text), -1, 0x800, 0, 0);
        if (dword_7844A8->editAction->group > -1) {
            sub_7D560(0, 0, group->name, 31, 70.0f, (int)&group->unk78, 0x2000);
        } else if (dword_7844A8->editAction->target > -1) {
            sub_7D560(0, 0, dword_7844A8->objects[dword_7844A8->editAction->target].name, 31, 70.0f,
                      (int)&dword_7844A8->objects[dword_7844A8->editAction->target].unk20, 0x2000);
        }
        sub_716D0(239);
        sub_783D0();
    }
    if (dword_7844A8->editAction->type == 9) {
        sub_79DE0(sub_3D7B0(2605), -1, 0x800, 0, 0);
        sub_7D560(0, 0, group->name, 31, 70.0f, (int)&group->unk78, 0x2000);
        sub_716D0(240);
        sub_783D0();
        sub_79DE0(sub_3D7B0(2606), -1, 0x800, 0, 0);
        sub_7D560(0, 0, &unk_778D40[0][group->index], 63, 300.0f, (int)&group->hasText[0], 0);
        sub_716D0(241);
        sub_783D0();
    }
    if (dword_7844A8->editAction->type == 7) {
        sub_79DE0(sub_3D7B0(2603), -1, 0x800, 0, 0);
        sub_7D560(0, 0, &unk_778D40[0][group->index], 63, 300.0f, (int)&group->hasText[0], 0);
        sub_716D0(242);
        sub_783D0();
        sub_79DE0(sub_3D7B0(3016), -1, 0x800, 0, 0);
        sub_7D4A0(0x800, 0.0f);
        sub_716D0(243);
        menuAddOptionValue((int)sub_3D7B0(3017), 0);
        menuAddOptionValue((int)sub_3D7B0(3018), 1);
        menuBindValue(&dword_7844A8->groups[dword_7844A8->editAction->group].unk7C);
        sub_783D0();
    }
    if (dword_7844A8->editAction->type == 13) {
        MenuGroup *items = sub_315D10();
        EditorGroup *own = &dword_7844A8->groups[dword_7844A8->editAction->group];
        int *item = &own->item;

        if (*item < 0)
            *item = items->items[0];
        sub_79DE0(sub_3D7B0(3021), -1, 0, 0, 0);
        sub_78320(0, 0, 2);
        sub_792B0(0, -1, 4, sub_71C60() - 8.6400003f, pictureHeight(), 0, sub_320250);
        sub_792B0(0, -1, 0, 0.0f, pictureHeight(), sub_320660, sub_320460);
        sub_716D0(255);
        sub_78380();
        sub_783D0();
        sub_79DE0(sub_3D7B0(3022), -1, 0x800, 0, 0);
        sub_7D4A0(0x800, 0.0f);
        sub_716D0(244);
        for (i = 0; i < items->count; i++)
            menuAddOptionValue((int)sub_3D7B0(word_524F58[items->items[i]].text), items->items[i]);
        menuBindValue(item);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(3024), -1, 0x800, 0.0f, 0, 0);
        sub_7D4F0(0, 0.0f);
        sub_716D0(245);
        menuBindBool(&own->hasText[1]);
        sub_783D0();
    }
    if (dword_7844A8->editAction->type == 10) {
        sub_79DE0(sub_3D7B0(3012), -1, 0, 0, 0);
        sub_78320(0, 0, 2);
        sub_792B0(0, 3013, 4, sub_71C60() - 8.6400003f, pictureHeight(), 0, sub_319E60);
        sub_792B0(0, 64, 0, 0.0f, pictureHeight(), groupPickTiles, sub_31AD90);
        sub_716D0(256);
        sub_78380();
        sub_783D0();
        sub_79DE0(sub_3D7B0(3014), -1, 0, 0, 0);
        sub_78320(0, 0, 2);
        sub_792B0(0, 3015, 4, sub_71C60() - 8.6400003f, pictureHeight(), 0, sub_319E60);
        sub_792B0(0, 64, 0, 0.0f, pictureHeight(), sub_31A600, sub_31AD90);
        sub_716D0(257);
        sub_78380();
        sub_783D0();
    }
    if (action->group > -1 && sub_2FE450(&dword_7844A8->groups[action->group])) {
        char *text = sub_3031B0(action->group);

        if (!text)
            text = sub_3D7B0(2948);
        sub_79DE0(sub_3D7B0(2535), -1, 0, 0, 0);
        sub_79D60(text, -1, 0x804, 2.0f, 0, 0);
        sub_783D0();
    }
    if (dword_7844A8->editAction->type == 7 || dword_7844A8->editAction->type == 4 || dword_7844A8->editAction->type == 5) {
        sub_79DE0(sub_3D7B0(2821), -1, 0x800, 0, 0);
        sub_7D4A0(0x800, 0.0f);
        sub_716D0(246);
        menuAddOptionValue((int)sub_3D7B0(3078), 1);
        menuAddOptionValue((int)sub_3D7B0(3079), 0);
        menuBindValue(&dword_7844A8->groups[dword_7844A8->editAction->group].unk88);
        sub_783D0();
    }
    if (dword_7844A8->editAction->type == 3) {
        sub_79DE0(sub_3D7B0(3030), -1, 0, 0, 0);
        sub_78320(0, 0, 2);
        sub_792B0(0, -1, 4, sub_71C60() - 8.6400003f, pictureHeight(), 0, sub_320250);
        sub_792B0(0, -1, 0, 0.0f, pictureHeight(), sub_3207C0, sub_320460);
        sub_716D0(258);
        sub_78380();
        sub_783D0();
    }
    if (dword_7844A8->editAction->type == 14) {
        sub_79DE0(sub_3D7B0(3032), -1, 0x800, 0, 0);
        sub_7D560(0, 0, &unk_778D40[0][group->index], 63, 300.0f, (int)&group->hasText[0], 0);
        sub_716D0(247);
        sub_783D0();
        sub_79DE0(sub_3D7B0(3033), -1, 0x800, 0, 0);
        sub_7D560(0, 0, &unk_778D40[1][group->index], 63, 300.0f, (int)&group->hasText[1], 0);
        sub_716D0(248);
        sub_783D0();
        sub_79DE0(sub_3D7B0(3034), -1, 0x800, 0, 0);
        sub_7D560(0, 0, &unk_778D40[2][group->index], 63, 300.0f, (int)&group->hasText[2], 0);
        sub_716D0(249);
        sub_783D0();
    }
    if ((int)popCount(verbs) >= 1)
        sub_325290(dword_7844A8->editAction);
    if (!(kind->flags & 1) && !((dword_7844A8->editAction->category == 1 || dword_7844A8->editAction->category == 2) &&
                                dword_7844A8->editAction->type == 2)) {
        if (hasAmount(dword_7844A8->editAction->category, dword_7844A8->editAction->type, dword_7844A8->editAction->verb)) {
            if (dword_7844A8->editAction->category == 1) {
                if (dword_7844A8->editAction->type == 4) {
                    sub_79DE0(sub_3D7B0(2527), -1, 0, 0, 0);
                    sub_7D5E0(0, 0.0f, &dword_7844A8->editAction->unk10, 1, 600, 1, (int)sub_3D7B0(kind->text2), 96);
                    sub_716D0(251);
                } else if (dword_7844A8->editAction->type == 13) {
                    EditorGroup *own = &dword_7844A8->groups[dword_7844A8->editAction->group];
                    int all = dword_7844A8->editAction->verb != 9;
                    int max = mapCountItemsOf(own->item);

                    if (all)
                        own->amount = max;
                    if (own->amount > max)
                        own->amount = max;
                    sub_79DE0(sub_3D7B0(2527), -1, all, 0, 0);
                    sub_7D5E0(0, 0.0f, &own->amount, 0, max, 1, (int)sub_3D7B0(0), 0);
                    sub_716D0(252);
                } else {
                    sub_79DE0(sub_3D7B0(2527), -1, 0, 0, 0);
                    sub_7D5E0(0, 0.0f, &dword_7844A8->editAction->unk10, 0, 1000000, 1, (int)sub_3D7B0(kind->text2), 0);
                    sub_716D0(253);
                }
            } else {
                sub_79DE0(sub_3D7B0(3007), -1, 0, 0, 0);
                sub_7D5E0(0, 0.0f, &dword_7844A8->editAction->unk10, 1, 10000, 1, (int)sub_3D7B0(kind->text2), 0);
                sub_716D0(254);
            }
            sub_783D0();
        }
    } else {
        sub_79460(sub_3D7B0(2947), -1, 0, 0, 0);
        sub_78320(0, 0, 2);
        sub_792B0(0, -1, 4, sub_71C60() - 8.6400003f, pictureHeight(), 0, sub_320250);
        if ((dword_7844A8->editAction->category == 1 || dword_7844A8->editAction->category == 2) && dword_7844A8->editAction->type == 2) {
            sub_792B0(0, -1, 4, 0.0f, pictureHeight(), 0, sub_320580);
            sub_716D0(259);
        } else if (dword_7844A8->editAction->type == 11) {
            sub_792B0(0, -1, 0, 0.0f, pictureHeight(), sub_320720, sub_320460);
            sub_716D0(260);
        } else {
            sub_792B0(0, -1, 0, 0.0f, pictureHeight(), sub_320660, sub_320460);
            sub_716D0(261);
        }
        sub_78380();
        sub_783D0();
    }
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(dword_778D3C ? 2909 : 2910), 0, 0, 2.0f, sub_328BF0, 0);
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
    menu->unk218 |= 4;
    if (dword_7844A8->editAction->group > -1 && sub_2FE520(dword_7844A8->editAction->group)) {
        ItemPos pos = sub_2FE610(dword_7844A8->editAction->group);
        float middle = (menu->width + 100.0f) * 0.5f;

        menu->unk218 |= 9;
        sub_2F7A20();
        sub_2F7AF0((float)pos.x + 0.5f, (float)pos.y + 0.5f, pos.z, dword_7BA038 * middle + dword_7BA180, dword_7BA188 * 45.0f + dword_7BA184);
    }
}

/* on to the first result of the objective */
void sub_329D00(Menu *menu)
{
    EditorAction *action = &dword_7844A8->actions[dword_7844A8->objectives[dword_762F98->objective].results[0]];

    sub_325410();
    dword_778D3C = 0;
    dword_7844A8->editAction = action;
    sub_79B70(menu->parent, off_52EA48);
}

void sub_329D60(Menu *menu)
{
    MissionType *type = &unk_52E8C0[dword_7844A8->mission];

    sub_325410();
    dword_778D3C = 0;
    sub_79B70(menu->parent, type->screen);
}

void sub_329DA0(Menu *menu)
{
    MissionType *type = &unk_52E8C0[dword_7844A8->mission];
    void *screen;

    sub_325410();
    screen = type->nextScreen;
    dword_778D3C = 0;
    sub_79B70(menu->parent, screen);
}

/* the page of an objective: off_52E8B0 for a new one, else for one that exists */
void sub_329DE0(Menu *menu)
{
    int extra = menu->def == off_52E8B0 ? 0x10 : 0;
    Menu *page;

    sub_75B70(extra | 0x8400, sub_3D7B0(2913), 50.0f, 0, sub_3254D0);
    sub_71B10(1, 0.0f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    if (menu->def == off_52E8B0) {
        sub_79DE0(sub_3D7B0(2871), -1, 0x800, 0, 0);
        sub_79D60(dword_762F98->name, -1, 0x804, 2.0f, 0, 0);
        sub_783D0();
        sub_79DE0(sub_3D7B0(2873), -1, 0, 0, 0);
        sub_7D5E0(0, 0.0f, &dword_762F98->unkAC, 1, objectiveMaxUnkAC(), 1, 0, 0);
        sub_716D0(265);
        sub_783D0();
        sub_79D60(sub_3D7B0(2915), -1, 0x800, 2.0f, sub_329D60, 0);
        sub_716D0(266);
        sub_79D60(sub_3D7B0(2916), -1, 0x800, 2.0f, sub_329DA0, 0);
        sub_716D0(264);
        sub_79D60(sub_3D7B0(2917), -1, 0x800, 2.0f, sub_329D00, 0);
        sub_716D0(267);
    } else {
        sub_79DE0(sub_3D7B0(2914), -1, 0x800, 0, 0);
        sub_7D560(0, 0, dword_762F98->name, 63, 80.0f, (int)&dword_762F98->unkA0, 0);
        sub_716D0(262);
        sub_783D0();
        sub_79D60(sub_3D7B0(2915), -1, 0x800, 2.0f, sub_329D60, 0);
        sub_716D0(263);
        sub_79D60(sub_3D7B0(2916), -1, 0x800, 2.0f, sub_329DA0, 0);
        sub_716D0(264);
    }
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_3254B0, 0);
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
    if (menu->def == off_52E8B0) {
        menu->unk218 = 2;
        page = sub_78E50(menu, off_52E9E8, 2);
        sub_77360(page, menu->width + 5.0f, menuTop() + 3.0f);
        sub_773B0(page, menu);
    }
    menu->unk218 |= 4;
}

/* a kind of group was chosen */
void sub_32A1C0(Menu *menu)
{
    int id = menu->item;
    GroupKind *kind = &dword_52E0B8[id];
    int (*allowed)(int) = kind->allowed;

    dword_763070 = id;
    if (allowed && !allowed(id)) {
        sub_7A270(menu, sub_31FAF0(kind), 0);
        return;
    }
    if (kind->flags & 0x40)
        sub_3287B0(menu);
    else
        sub_79B70(menu->parent, off_52EA38);
}

/* page: the kinds of groups for a condition or a result */
void sub_32A230(Menu *menu)
{
    int i;
    int title = dword_76307C == 1 ? 2911 : 2912;

    sub_75B70(0x8400, sub_3D7B0(title), 50.0f, 0, sub_361710);
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x28000);
    for (i = 0; i < 16; i++) {
        GroupKind *kind = &dword_52E0B8[i];

        if ((dword_76307C == 1 && kind->conditionVerbs) || (dword_76307C == 2 && kind->resultVerbs)) {
            if (sub_31FB70(dword_76307C, i, -1)) {
                sub_79D60(sub_3D7B0(dword_52E0B8[i].text), i, 0, 0.0f, sub_32A1C0, 0);
                sub_716D0(dword_52E0B8[i].help);
            }
        }
    }
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
    menu->unk218 |= 4;
}
