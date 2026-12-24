/* mission objectives, 0x227100 - 0x2282A8 */
#include <math.h>
#include <string.h>
#include "i.h"
#include "actors.h"
#include "level.h"
#include "text.h"
#include "game.h"
#include "modes.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "chrcalls.h"
#include "gamecalls.h"


enum { OBJ_NONE, OBJ_WAITING, OBJ_ACTIVE, OBJ_ACTIVE2, OBJ_FAILED, OBJ_DONE };



extern int   dword_75C134[];    /* active objectives per type */
static int  *dword_75C14C;      /* objectives of this level */
extern void *dword_75C148;
extern int   dword_75C150;
extern ObjTargets *dword_78CED4;                        /* one for each objective below 45 */

typedef struct SavedObjective { int state, unk0A; } SavedObjective;
static SavedObjective *dword_75C144;                    /* kept at a checkpoint */
static void *dword_75C140;                              /* and a copy of dword_75C148 */

#define OBJ_HANDLER(obj) FIELD(ObjectiveHandler, obj, 0x3C)
typedef void (*LevelCallback)(void);
typedef void (*ObjectiveHandler)(Objective *obj, int event);    /* 0 start, 1 load, 2 save, 4 done */

char *sub_3383E0(void);
char *sub_33ED40(int, int);
char *sub_33ED70(int);
void  sub_148DC0(int player, Objective *, float delay);
int   sub_233F90(void);
void  sub_12DE80(int player, Objective *obj);
char *sub_33EDA0(unsigned short *p);
void  sub_22D100(void);
void  sub_22CEB0(void);
void  sub_227E40(void);
void  sub_232270();
extern float flt_75C154;                                /* seconds to the next beat, sub_2284D0 */

char *sub_2272A0(void)
{
    LevelInfo *info = sub_64D90(dword_79094C);
    if (dword_79094C == 100)
        return sub_3383E0();
    if (info && info->nameText)
        return sub_3D7B0(info->nameText);
    return 0;
}

int sub_2272E0(unsigned short *p)
{
    if (byte_7DE455 == 3 && dword_7B0C7C->prop->chr->team == 2)
        return p[2];
    return p[1];
}

/* what the objective is called for the player's team */
char *sub_227310(unsigned short *p)
{
    if (dword_79094C == 100)
        return sub_33EDA0(p);
    return sub_3D7B0(sub_2272E0(p));
}

int sub_2273C0(int objective)
{
    return dword_78CECC[objective].state == OBJ_DONE;
}

int sub_2273E0(int objective)
{
    return dword_78CECC[objective].state == OBJ_FAILED;
}

int sub_227400(int objective)
{
    Objective *obj = &dword_78CECC[objective];
    return obj->state != OBJ_NONE && obj->state != OBJ_WAITING;
}

/* tell every player about a changed objective */
void sub_227430(Objective *obj, float delay)
{
    int i;
    if (obj->type == 2)
        return;
    for (i = 0; i < g_numPlayers; i++) {
        Player *player = &g_players[i];
        if (player->controller < sub_1CDAE0() && !playerIsDead(player))
            sub_148DC0(player->controller, obj, delay);
    }
}

void sub_2270F0(void)
{
    sub_A5E40(19);
    sub_D8C30();
}

void sub_227100(ObjTargets *targets, int none)
{
    int i;
    targets->none = none;
    for (i = 0; i < 10; i++) {
        targets->model[i] = none;
        targets->count[i] = 0;
        targets->prop[i] = 0;
    }
}

/* add a prop to the group of its model */
void sub_227170(Objective *obj, ObjTargets *targets, Prop *prop, int model)
{
    int n = 0;
    int i, j;
    if (!targets)
        return;
    for (i = 0; targets->model[i] != targets->none; i++) {
        n += targets->count[i];
        if (model == targets->model[i]) {
            if (!targets->prop[9]) {
                for (j = 8; j >= n; j--)
                    targets->prop[j + 1] = targets->prop[j];
                targets->prop[n] = prop;
                targets->count[i]++;
                if (obj->unk48 != 0xFF)
                    obj->goal++;
            }
            break;
        }
    }
}

/* take a prop out of its group */
void sub_2271F0(int objective, ObjTargets *targets, Prop *prop)
{
    int i = 0;
    while (targets->prop[i] && i < 10) {
        if (targets->prop[i] == prop) {
            int j, k, n;
            for (k = i; k < 9; k++)
                targets->prop[k] = targets->prop[k + 1];
            targets->prop[9] = 0;
            n = 0;
            for (j = 0; targets->model[j] != targets->none; j++) {
                if (i < n + targets->count[j]) {
                    targets->count[j]--;
                    dword_78CECC[objective].goal--;
                    dword_78CECC[objective].progress = -1;
                    break;
                }
                n += targets->count[j];
            }
        } else {
            i++;
        }
    }
}

void sub_227360(Objective *obj, int *progress, int *goal)
{
    if (obj->flags & 1) {
        if (obj->getProgress && obj->getGoal) {
            *progress = obj->getProgress();
            *goal = obj->getGoal();
        } else {
            *progress = obj->progress;
            *goal = obj->goal;
        }
    } else {
        *progress = 0;
        *goal = 0;
    }
}

char *sub_2274A0(int a, int b)
{
    if (dword_79094C == 100)
        return sub_33ED40(a, b);
    return sub_3D7B0(a);
}

/* a section is over: notes the time, and tells the players when it is not the current one */
static __forceinline void announce(Objective *obj, int objective)
{
    int current = 0;
    int i;
    S32(obj, 0x34) = dword_7DE318 - dword_4E8CEC * 3;
    if (sub_232150()->objective == objective)
        current = 1;
    for (i = 0; i < sub_1CDAE0(); i++) {
        if (!current) {
            int name = U16(obj, 0x06);
            char *text = dword_79094C == 100 ? sub_33ED40(name, (int)obj) : sub_3D7B0(name);
            sub_12D350(i, 3, text, 0.0f);
        }
        sub_12DE80(i, obj);
    }
    if (dword_79094C != 100 && !current)
        sub_1649E0(sub_461C0(U16(obj, 0x06)), 10);
}

/* calls what is to happen when it is reached */
static __inline void objectiveReached(Objective *obj)
{
    if (FIELD(LevelCallback, obj, 0x38))
        FIELD(LevelCallback, obj, 0x38)();
    if (OBJ_HANDLER(obj))
        OBJ_HANDLER(obj)(obj, 4);
}

/* an objective is reached */
void sub_2274C0(int objective, float delay)
{
    Objective *obj = &dword_78CECC[objective];
    if (byte_7DE455 == 3 && obj->type != 2) {
        if (obj->state != OBJ_ACTIVE && obj->state != OBJ_ACTIVE2)
            return;
        obj->state = OBJ_DONE;
        announce(obj, objective);
        objectiveReached(obj);
    } else {
        if (obj->state == OBJ_WAITING) {
            obj->state = OBJ_ACTIVE;
            dword_75C134[obj->type]++;
        }
        if (obj->state != OBJ_ACTIVE && obj->state != OBJ_ACTIVE2)
            return;
        obj->state = OBJ_DONE;
        sub_227430(obj, delay);
        objectiveReached(obj);
    }
}

void sub_2275F0(int objective)
{
    Objective *obj = &dword_78CECC[objective];
    if (obj->state == OBJ_ACTIVE || obj->state == OBJ_ACTIVE2)
        obj->state = OBJ_DONE;
}

void sub_227620(int objective)
{
    Objective *obj = &dword_78CECC[objective];
    if (obj->state == OBJ_ACTIVE || obj->state == OBJ_ACTIVE2) {
        obj->state = OBJ_WAITING;
        dword_75C134[obj->type]--;
    }
}

void sub_227650(int objective, float delay)
{
    Objective *obj = &dword_78CECC[objective];
    if (obj->state == OBJ_WAITING) {
        obj->state = OBJ_ACTIVE;
        dword_75C134[obj->type]++;
        sub_227430(obj, delay);
    }
}

void sub_227690(int objective, float delay)
{
    Objective *obj = &dword_78CECC[objective];
    if (obj->state == OBJ_WAITING)
        sub_227650(objective, delay);
    else if (obj->state == OBJ_ACTIVE || obj->state == OBJ_ACTIVE2) {
        obj->state = OBJ_ACTIVE2;
        sub_227430(obj, delay);
    }
}

void sub_2276E0(int objective, float delay)
{
    Objective *obj = &dword_78CECC[objective];
    if (obj->state != OBJ_FAILED && obj->state != OBJ_NONE) {
        obj->state = OBJ_FAILED;
        sub_227430(obj, delay);
    }
}

void sub_227710(int objective, float delay)
{
    Objective *obj = &dword_78CECC[objective];
    if (obj->state != OBJ_ACTIVE && obj->state != OBJ_NONE) {
        obj->state = OBJ_ACTIVE;
        sub_227430(obj, delay);
    }
}

void sub_227740(int objective)
{
    dword_78CED0 = objective;
}

/* add an objective; its type depends on the difficulty. 0 when the filter leaves it out */
int sub_227750(int objective, int text, int easy, int normal, int hard, int filter)
{
    Objective *obj;
    int type = -1;

    dword_78CED0 = -1;
    switch (byte_7DE457) {
    case 0:
        type = easy;
        break;
    case 1:
        type = normal;
        break;
    case 2:
        type = hard;
        break;
    }
    if (type != -1) {
        obj = &dword_78CECC[objective];
        if (!sub_6B100(filter))
            return 0;
        obj->type = type;
        dword_78CED0 = objective;
        dword_75C14C[dword_78CEC8] = objective;
        dword_75C134[obj->type]++;
        S16(obj, 0x00) = objective;
        obj->state = OBJ_ACTIVE;
        S16(obj, 0x02) = text;
        S16(obj, 0x04) = 0;
        S16(obj, 0x06) = 0;
        if (objective < 45) {
            obj->targets = &dword_78CED4[dword_78CEC8];
            sub_227100(obj->targets, -1);
        } else {
            obj->targets = 0;
        }
        dword_78CEC8++;
    }
    return 1;
}

void sub_227850(int a, int b, int c, int d, int e)
{
    sub_227750(a, b, c, d, e, 0x700);
}

/* add a target to the objective being set up */
int sub_227880(int target)
{
    int *targets = &dword_78CECC[dword_78CED0].targets->none;
    int i = 0;
    while (targets[i + 1] != targets[0]) {
        if (targets[i + 1] == target)
            return i;
        i++;
        if (i >= 10)
            return i;
    }
    targets[i + 1] = target;
    return i;
}

void sub_2278C0(short a)
{
    dword_78CECC[dword_78CED0].unk2A = a;
}

void sub_2278E0(int a)
{
    Objective *obj = &dword_78CECC[dword_78CED0];
    int i;
    for (i = 0; obj->list10[i] != -1; i++)
        if (obj->list10[i] == a)
            return;
    obj->list10[i] = a;
}

/* a prop is gone */
void sub_227920(Prop *prop)
{
    int i;
    if (byte_7DE455 != 10 && byte_7DE455 != 3)
        return;
    for (i = 0; i < dword_78CEC8; i++) {
        int objective = dword_75C14C[i];
        if (objective < 45)
            sub_2271F0(objective, dword_78CECC[objective].targets, prop);
    }
}

/* the n-th prop found for a target model */
Prop *sub_227980(int objective, int model, int n)
{
    ObjTargets *targets = dword_78CECC[objective].targets;
    int first = 0;
    int i;
    for (i = 0; i < 10; i++) {
        if (model == targets->model[i])
            return targets->prop[first + n];
        first += targets->count[i];
    }
    return 0;
}

/* a prop was created */
void sub_2279D0(Prop *prop)
{
    int i;
    if (byte_7DE455 != 10 && byte_7DE455 != 3)
        return;
    for (i = 0; i < dword_78CEC8; i++) {
        int objective = dword_75C14C[i];
        if (objective < 45) {
            Objective *obj = &dword_78CECC[objective];
            sub_227170(obj, obj->targets, prop, prop->modelNum);
        }
    }
}

void sub_227A30(void)
{
    dword_78CECC[dword_78CED0].unk48 = 0;
}

void sub_227A50(int a)
{
    dword_78CECC[dword_78CED0].unk3C = a;
}

/* number of objectives of a type, or only the active ones */
int sub_227A70(int type, int all)
{
    int n, i;
    if (all) {
        n = 0;
        for (i = 0; i < dword_78CEC8; i++)
            if (dword_78CECC[dword_75C14C[i]].type == type)
                n++;
        return n;
    }
    return dword_75C134[type];
}

Objective *sub_227AD0(int index, int type, int waitingToo)
{
    int n = 0;
    int i;
    for (i = 0; i < dword_78CEC8; i++) {
        Objective *obj = &dword_78CECC[dword_75C14C[i]];
        if (obj->type == type && (obj->state != OBJ_WAITING || waitingToo)) {
            if (n == index)
                return obj;
            n++;
        }
    }
    return 0;
}

void sub_227B30(void)
{
    dword_78CEC8 = 0;
    dword_78CED0 = -1;
}

/* start the handlers of all objectives */
void sub_227B50(void)
{
    int i;
    if (dword_79094C == 102)
        dword_78CEC8 = 0;
    for (i = 0; i < dword_78CEC8; i++) {
        Objective *obj = &dword_78CECC[dword_75C14C[i]];
        if (OBJ_HANDLER(obj)) {
            dword_78CED0 = U16(obj, 0x00);
            OBJ_HANDLER(obj)(obj, 0);
        }
    }
    dword_78CED0 = -1;
    if (dword_74C36C && FIELD(void *, dword_74C36C, 0x10C))
        dword_74C36C->unk10C();
    if (g_gameFlags & 0x40 || g_gameFlags & 0x8000000)
        sub_22D100();
}

void sub_227BE0(void *p, int size)
{
    dword_75C148 = p;
    dword_75C150 = size;
}

void sub_227C00(void)
{
    if (dword_75C148 && dword_75C150)
        memset(dword_75C148, 0, dword_75C150);
}

char *sub_227C30(int a)
{
    if (dword_79094C == 100)
        return sub_33ED70(a);
    return sub_3D7B0(a);
}

/* clear what is kept at a checkpoint */
void sub_227C50(void)
{
    int i;

    for (i = 0; i < sub_233F90() + 45; i++) {
        dword_75C144[i].state = 0;
        dword_75C144[i].unk0A = 0;
    }
    memset(dword_75C140, 0, 512);
}

/* save the objectives at a checkpoint; what the caller hands over is not used */
void sub_227C90(Rec568 *saved)
{
    int i;
    for (i = 0; i < dword_78CEC8; i++) {
        Objective *obj = &dword_78CECC[dword_75C14C[i]];
        if (OBJ_HANDLER(obj)) {
            dword_78CED0 = U16(obj, 0x00);
            U8(obj, 0x0A) = 0;
            OBJ_HANDLER(obj)(obj, 2);
        }
    }
    for (i = 0; i < sub_233F90() + 45; i++) {
        dword_75C144[i].state = dword_78CECC[i].state;
        dword_75C144[i].unk0A = U8(&dword_78CECC[i], 0x0A);
    }
    dword_78CED0 = -1;
    if (dword_75C148 && dword_75C150)
        memcpy(dword_75C140, dword_75C148, dword_75C150);
}

/* and back */
void sub_227D60(Rec568 *saved)
{
    int i;
    for (i = 0; i < sub_233F90() + 45; i++) {
        if (dword_75C144[i].state) {
            Objective *obj = &dword_78CECC[i];
            if (obj->state == OBJ_WAITING && dword_75C144[i].state != OBJ_WAITING)
                dword_75C134[obj->type]++;
            obj->state = dword_75C144[i].state;
            U8(obj, 0x0A) = dword_75C144[i].unk0A;
        }
    }
    if (dword_75C148 && dword_75C150)
        memcpy(dword_75C148, dword_75C140, dword_75C150);
    for (i = 0; i < dword_78CEC8; i++) {
        Objective *obj = &dword_78CECC[dword_75C14C[i]];
        if (OBJ_HANDLER(obj)) {
            dword_78CED0 = U16(obj, 0x00);
            OBJ_HANDLER(obj)(obj, 1);
        }
    }
    dword_78CED0 = -1;
}

void sub_227E40(void)
{
    int i;
    for (i = 0; i < dword_78CEC8; i++) {
        Objective *obj = &dword_78CECC[dword_75C14C[i]];
        if (obj->flags & 2) {
            if (obj->state == OBJ_ACTIVE || obj->state == OBJ_ACTIVE2)
                obj->state = OBJ_DONE;
        }
    }
}

/* the objectives of the level's own list */
void sub_227E90(void)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    int i, k;
    if (!level)
        return;
    if (g_gameFlags & 0x40 && !(gameModeGetCurrentDef()->flags & 2))
        return;
    for (i = 0; i < S32(level, 0xD8); i++) {
        ObjectiveSetup *setup = &FIELD(ObjectiveSetup *, level, 0xD4)[i];
        if (setup && sub_6B100(setup->filter)) {
            sub_227750(setup->objective, setup->text, setup->type[0], setup->type[1], setup->type[2], 0x700);
            if (setup->handler)
                dword_78CECC[dword_78CED0].unk3C = setup->handler;
            if (!setup->active)
                sub_227620(dword_78CED0);
            for (k = 0; k < 5; k++) {
                if (setup->list[k] == -1)
                    break;
                sub_2278E0(setup->list[k]);
            }
        }
    }
}

/* heading for a list of objectives */
char *sub_227FB0(int type)
{
    switch (type) {
    case 0:
        if (dword_75C134[0] == 1)
            return sub_3D7B0(5619);
        else
            return sub_3D7B0(5620);
    case 1:
        if (dword_75C134[1] == 1)
            return sub_3D7B0(5621);
        else
            return sub_3D7B0(5622);
    }
    return "";
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* a place in a level: an upright cylinder (0) or a box (1) */
typedef struct Zone { int kind; Vec3 a, b; } Zone;

/* is a living player in it? */
int sub_228010(int *place)
{
    int i;
    for (i = 0; i < g_numPlayers; i++) {
        Prop *prop = g_chrs[i].prop;
        if (prop->health > 0.0f) {
            Zone *zone = (Zone *)place;

            if (zone->kind == 0) {
                Vec3 d;

                d.x = prop->pos.x - zone->a.x;
                d.z = prop->pos.z - zone->a.z;
                d.y = prop->pos.y - zone->a.y;
                d.y = absf(d.y);
                if (d.x * d.x + d.z * d.z < zone->b.x * zone->b.x + zone->b.z * zone->b.z && d.y < zone->b.y)
                    return 1;
            } else if (zone->kind == 1) {
                if (prop->pos.x >= zone->a.x && zone->b.x >= prop->pos.x && prop->pos.y >= zone->a.y && zone->b.y >= prop->pos.y &&
                    prop->pos.z >= zone->a.z && zone->b.z >= prop->pos.z)
                    return 1;
            }
        }
    }
    return 0;
}

void sub_228130(int objective, int text, int b, int c, int easy, int normal, int hard)
{
    Objective *obj;
    sub_227750(objective, text, easy, normal, hard, 1);
    obj = &dword_78CECC[objective];
    S16(obj, 0x04) = b;
    S16(obj, 0x06) = c;
}

/* clear all objectives and set up those of the level */
void sub_228180(void)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    int i, j;
    dword_78CEC8 = 0;
    dword_78CED0 = -1;
    dword_75C148 = 0;
    dword_75C150 = 0;
    for (i = 0; i < sub_233F90() + 45; i++) {
        Objective *obj = &dword_78CECC[i];
        ObjTargets *targets;
        memset(obj, 0, sizeof(*obj));
        targets = obj->targets;
        obj->state = OBJ_NONE;
        obj->unk48 = 0xFF;
        S16(obj, 0x24) = 0;
        S16(obj, 0x26) = 0;
        obj->unk28 = 0xFFFF;
        S16(obj, 0x02) = 0;
        S16(obj, 0x04) = 0;
        S16(obj, 0x06) = 0;
        if (targets)
            sub_227100(targets, -1);
        for (j = 0; j < 5; j++)
            obj->list10[j] = -1;
    }
    dword_75C134[0] = 0;
    dword_75C134[1] = 0;
    dword_75C134[2] = 0;
    if (dword_79094C != 100)
        sub_227E90();
    if (level && FIELD(void *, level, 0x108))
        level->unk108();
    if (g_gameFlags & 0x40 || g_gameFlags & 0x8000000)
        sub_22CEB0();
}

/* one objective, every tick: count what is destroyed or collected, say so, and see whether a player is at one of its path nodes */
void sub_2282B0(int number)
{
    Objective *obj = &dword_78CECC[number];
    int i, k;

    if (byte_7DE455 != 3 && number < 45) {
        if (obj->unk48 != 255 && obj->state != OBJ_DONE && obj->state != OBJ_FAILED) {
            int done = 0;

            for (i = 0; i < 10; i++) {
                Prop *prop = obj->targets->prop[i];

                if (!prop)
                    break;
                if (obj->unk48 == 0 && prop->health <= 0.0f)
                    done++;
            }
            if (done != obj->progress) {
                int left = obj->goal - done;

                obj->progress = done;
                if (left == 0) {
                    sub_2274C0(number, 0.0f);
                } else if (obj->flags & 1) {
                    for (i = 0; i < g_numPlayers; i++) {
                        if (left > 1 && (unsigned short)obj->unk26)
                            sub_12D350(g_players[i].controller, 2, strFormat("%d %s", left, sub_3D7B0((unsigned short)obj->unk26)), 0.0f);
                        else if (left == 1 && (unsigned short)obj->unk24)
                            sub_12D350(g_players[i].controller, 2, strFormat("%d %s", 1, sub_3D7B0((unsigned short)obj->unk24)), 0.0f);
                    }
                }
                if (obj->flags & 1) {
                    SoundRequest sound;

                    sub_45390(&sound);
                    sound.id = 3436;
                    sub_45820(&sound);
                }
            }
        }
        if (obj->list10[0] != -1) {
            for (i = 0; i < g_numPlayers; i++) {
                Prop *prop = g_players[i].prop;

                if (prop->health > 0.0f) {
                    int node = prop->chr->node;

                    for (k = 0; k < 5; k++) {
                        if (obj->list10[k] == -1)
                            break;
                        if (node == sub_9CC40(obj->list10[k]))
                            sub_2274C0(obj->number, 0.0f);
                    }
                }
            }
        }
    }
    if (obj->unk3C) {
        dword_78CED0 = obj->number;
        obj->unk3C(obj, 3);
        dword_78CED0 = -1;
    }
}

static __inline float propDistanceSq(Prop *a, Prop *b)
{
    float x = a->pos.x - b->pos.x, y = a->pos.y - b->pos.y, z = a->pos.z - b->pos.z;

    return x * x + y * y + z * z;
}

/* in the mode with players that are out (or infected): a beat that gets faster the nearer they are to the rest, 2 to 50 */
void sub_2284D0(void)
{
    Prop *out[32], *rest[32];
    int numRest = 0, numOut = 0;
    int i, k;

    for (i = 0; i < dword_74C37C; i++) {
        Prop *prop = g_chrs[i].prop;

        if (prop) {
            if ((1 << g_chrs[i].index) & dword_7A2BC8)
                out[numOut++] = prop;
            else if (prop->player && prop->player->controller != -1)
                rest[numRest++] = prop;
        }
    }
    if (numOut && numRest) {
        float best = 2500.0f;

        for (i = 0; i < numRest; i++) {
            for (k = 0; k < numOut; k++) {
                float dist = propDistanceSq(rest[i], out[k]);

                if (dist < best)
                    best = dist;
                best = best > 4.0f ? best : 4.0f;
            }
        }
        flt_75C154 -= (1.0f - ((float)sqrt(best) - 2.0f) * 0.02f) * (1.0f / dword_4E8CEC) * dword_4E794C;
        if (flt_75C154 <= 0.0f) {
            SoundRequest sound;

            sub_45390(&sound);
            sound.id = 5478;
            sub_45820(&sound);
            flt_75C154 += 0.1f;
        }
    }
}

#define ALIGN16(x) (((x) + 15) & ~15)

/* memory for the objectives of a level */
void sub_2287E0(void)
{
    dword_78CECC = memAlloc(ALIGN16((sub_233F90() + 45) * sizeof(Objective)), 1);
    dword_75C14C = memAlloc(ALIGN16((sub_233F90() + 45) * sizeof(int)), 1);
    dword_78CED4 = memAlloc(ALIGN16(45 * sizeof(ObjTargets)), 1);
    dword_75C144 = memAlloc(ALIGN16((sub_233F90() + 45) * sizeof(SavedObjective)), 1);
    dword_75C140 = memAlloc(512, 1);
    sub_228180();
    sub_227C50();
}

/* the objectives, every tick; ends the level when all are reached or one has failed */
void sub_228870(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i, count, reached, failed;

    if (!dword_4E7944)
        return;
    if (g_gameFlags & 0x40) {
        int flags = gameModeGetCurrentDef()->flags;

        if (!(flags & 2)) {
            if ((flags & 0x40) && setup && setup->tick)
                setup->tick();
            return;
        }
    }
    for (i = 0; i < dword_78CEC8; i++)
        sub_2282B0(dword_75C14C[i]);
    switch (byte_7DE455) {
    case 3:
        sub_232270();
        break;
    case 5:
        sub_2284D0();
        break;
    }
    if (setup && setup->tick)
        setup->tick();
    if (!(dword_7DE45C & 0x8000) && byte_7DE455 == 10) {
        int alive = 0;

        for (i = 0; i < g_numPlayers; i++)
            if (g_players[i].state != 16)
                alive = 1;
        if (!alive) {
            dword_7DE45C |= 0x10000;
            sub_67450(0);
            return;
        }
    }
    if ((dword_7DE45C & 0x8000) || dword_75C134[0] <= 0)
        return;
    count = 0;
    reached = 0;
    failed = 0;
    for (i = 0; i < dword_78CEC8; i++) {
        Objective *obj = &dword_78CECC[dword_75C14C[i]];

        if (obj->type == 0) {
            count++;
            if (obj->state == OBJ_FAILED)
                failed++;
            else if (obj->state == OBJ_DONE || (obj->flags & 2))
                reached++;
        }
    }
    if (failed > 0) {
        if (failed + reached == count) {
            for (i = 0; i < sub_1CDAE0(); i++)
                sub_12D350(i, 4, sub_3D7B0(5623), 0.0f);
            dword_7DE45C |= 0x10000;
            sub_67450(0);
        } else if (dword_7DE318 % 10 == 0) {
            for (i = 0; i < sub_1CDAE0(); i++)
                sub_12D350(i, 2, sub_3D7B0(5624), 0.0f);
            dword_7DE45C |= 0x10000;
        }
    } else if (reached == count) {
        sub_227E40();
        for (i = 0; i < sub_1CDAE0(); i++)
            sub_12D350(i, 4, dword_79094C == 100 ? sub_33ED70(5625) : sub_3D7B0(5625), 0.0f);
        dword_7DE45C |= 0x8000;
        sub_67450(0);
    }
}
