/* level actions: conditions and effects placed in the level, 0x233BD0 - 0x2382A0 */
#include <string.h>
#include "i.h"
#include "actors.h"
#include "level.h"
#include "sound.h"
#include "system.h"
#include "game.h"
#include "maths.h"
#include "effects.h"
#include "physics.h"
#include "text.h"
#include "model.h"
#include "rooms.h"
#include "igcs.h"
#include "chrcalls.h"
#include "paths.h"
#include "animcalls.h"
#include "loading.h"
#include "propcalls.h"
#include "rules.h"
#include "soundcalls.h"
#include "matchvars.h"
#include "gamecalls.h"
#include "worldcalls.h"

#define ACTION_SOUND    11
#define ACTION_CUTSCENE 27



extern Action *dword_78CD90;
extern Action **dword_78CD8C;   /* actions of the current groups */
extern struct { int groups, count; } dword_78CDC8;
extern Action *dword_78CDE0[16];/* queue */
extern int     dword_78CDA0[];
static void   *dword_75CCA4;
extern int     dword_75CCA8;    /* number of actions */
extern int     dword_75CCB0;    /* queue length */
static int     dword_75CCB4, dword_75CCB8;
extern int     dword_75CCBC;

void  sub_161E50(int);
void  sub_36EEC0(Prop *, Prop *);
void  sub_237920(void);
void  sub_237E70(void);

/* a cutscene of the game, 92 bytes, 24 of them; igcs.c reads them from the id on */
extern Action *dword_78CE20[];  /* actions that wait for a switch */
extern int     dword_78CD94;    /* how many */

void  sub_462C0(float a);
int   sub_6B7E0(int i);
void  sub_6B810(Prop *prop);
Prop *sub_6CDD0(int name);
Prop *sub_6CE10(int name);
void  sub_991C0(void);
int   sub_99E40(char *name, char *path, int a);
void  sub_AEE60(Prop *p);
void  sub_AF360(int *ids);
void  sub_CB3E0(PlayerView *v, int anim, int flags);
void  letterboxStart(int time, int off);
void  sub_14DC00(int), sub_14DE70(int), sub_14DF70(int), sub_14E0F0(int), sub_14E1D0(int), sub_14E310(int), sub_14EE40(int);
void  sub_161F10(int group);
int   sub_1766E0(Prop *obj, int seat);
struct PathState *sub_177920(Prop *obj);
void  sub_177930(Prop *obj, float value);
void  sub_17F420(Prop *prop, Vec3 *pos, Vec3 *dir);
void  sub_1B6260(int a);
void  sub_20D330(Prop *prop);
void  sub_221C20(int a);
void  sub_227620(int objective);
void  sub_227690(int objective, float delay);
void  sub_234DE0(Action *action);
TextOverlay *sub_344AC0(int preset);
void  sub_235600(int a);
void  sub_23E9D0(int igcs, int a);
int   igcsGetId(int igcs);
void  sub_25FA40(int a);
void  sub_261C70(Prop *p, int setup);
void  sub_271FB0(int from, int n, int to);


static __inline void actionStart(Action *action)
{
    action->unk38 = action->def->unkA4;
    action->triggered = 1;
    if (action->def->kind == ACTION_CUTSCENE)
        sub_25F0C0();
}

int sub_233F90(void)
{
    return dword_79094C == 101 ? 0 : dword_75CCB8;
}

void sub_233FB0(void)
{
    dword_75CCA8 = 0;
}

int sub_233FC0(int name)
{
    int i;
    for (i = 0; i < dword_75CCA8; i++) {
        Action *action = &dword_78CD90[i];
        if (action->def->kind == ACTION_SOUND && action->def->name == name && action->sound >= 0
            && sub_45540(action->sound))
            return 1;
    }
    return 0;
}

int sub_234030(int name)
{
    int i;
    for (i = 0; i < dword_75CCA8; i++) {
        Action *action = &dword_78CD90[i];
        if (action->def->kind == ACTION_SOUND && action->def->name == name && action->sound >= 0
            && sub_45500(action->sound))
            return 1;
    }
    return 0;
}

static __inline void actionSoundRestore(int *sound)
{
    if (*sound >= 0 && sub_45540(*sound))
        sub_454B0(*sound, 1.0f);
}

void sub_2340A0(int name)
{
    int i;
    for (i = 0; i < dword_75CCA8; i++) {
        Action *action = &dword_78CD90[i];
        if (action->def->name == name) {
            int *sound = &action->sound;
            if (*sound >= 0 && sub_45540(*sound))
                sub_454B0(*sound, 1.0f);
        }
    }
}

void sub_234110(int name, int fade)
{
    int i;
    for (i = 0; i < dword_75CCA8; i++) {
        Action *action = &dword_78CD90[i];
        if (action->def->name == name) {
            int *p = &action->sound;
            int sound = *p;
            if (fade)
                sub_46570(&sound, 1.0f, 0.2f, 0);
            *p = -1;
        }
    }
}

Action *actionFind(int name)
{
    int i;
    for (i = 0; i < dword_75CCA8; i++) {
        Action *action = &dword_78CD90[i];
        if (action->def->name == name)
            return action;
    }
    return 0;
}

int sub_234270(Action *action)
{
    if (action)
        return action->done != 0;
    return 0;
}

int sub_234290(int name)
{
    Action *action = actionFind(name);
    if (action)
        return action->done != 0;
    return 0;
}

int sub_2346A0(int *list, Chr *chr)
{
    if (chr) {
        int id = sub_9A4C0(chr->node);
        if (list[1] > -1 && id == list[1] || list[2] > -1 && id == list[2]
            || list[3] > -1 && id == list[3] || list[4] > -1 && id == list[4])
            return 1;
    }
    return 0;
}

int sub_234700(int *list, Chr *chr)
{
    if (chr) {
        int id = sub_9D4A0(pathGetNode(chr->node));
        if (list[1] > -1 && id == list[1] || list[2] > -1 && id == list[2]
            || list[3] > -1 && id == list[3] || list[4] > -1 && id == list[4])
            return 1;
    }
    return 0;
}

int sub_234760(int *list, Chr *chr)
{
    if (chr) {
        int id = sub_9C590(sub_9D4A0(pathGetNode(chr->node)));
        if (list[1] > -1 && id == list[1] || list[2] > -1 && id == list[2]
            || list[3] > -1 && id == list[3] || list[4] > -1 && id == list[4])
            return 1;
    }
    return 0;
}

/* take the first queued action */
Action *sub_234C30(void)
{
    Action *first = dword_78CDE0[0];
    int i;
    for (i = 0; i < dword_75CCB0 - 1; i++) {
        int next = i + 1;
        dword_78CDE0[i] = dword_78CDE0[next];
    }
    dword_75CCB0--;
    return first;
}

void sub_234A30(Action *action)
{
    sub_161E50(action->def->unk0C);
}

void sub_234A50(Action *action)
{
    int flags = 1;
    if (action->def->flags & 0x800000)
        flags = 5;
    sub_25C440(0, sub_9CC40(action->def->unk0C), flags, 0, 0);
    g_players[0].unkFA0 = 0;
    g_players[0].unkFA4 = 0;
    g_players[0].unkFA8 = 0;
}

void sub_234AC0(Action *action)
{
    if (g_numPlayers > 1 && g_players[1].prop && g_players[1].prop->chr) {
        int flags = 1;
        if (action->def->flags & 0x800000)
            flags = 5;
        sub_25C440(1, sub_9CC40(action->def->unk0C), flags, 0, 0);
        g_players[1].unkFA0 = 0;
        g_players[1].unkFA4 = 0;
        g_players[1].unkFA8 = 0;
    }
}

void sub_234C70(Action *action)
{
    Prop *prop = propFindByName(action->def->target);
    if (prop)
        prop->state = 1;
}

void sub_234CA0(Action *action)
{
    Prop *prop = propFindByName(action->def->target);
    if (prop)
        prop->state = 0;
}

void actionStartByName(int name)
{
    Action *action = actionFind(name);
    if (action)
        actionStart(action);
}

void sub_234D00(Action *action)
{
    Prop *prop = propFindByName(action->def->target);
    if (prop) {
        if (prop->handler[0])
            prop->handler[0](prop, 0);
        sub_2345D0(prop);
    }
}

void sub_234D40(Action *action)
{
    Prop *list[25];
    int n = propGroupList(action->def->target, list, 25);
    int i;
    for (i = 0; i < n; i++) {
        Prop *prop = list[i];
        if (prop->handler[0])
            prop->handler[0](prop, 0);
        sub_2345D0(list[i]);
    }
}

void sub_234DA0(Action *action)
{
    Prop *prop = propFindByName(action->def->target);
    if (prop) {
        dword_75CCBC = 1;
        sub_36EEC0(prop, g_players->prop);
        dword_75CCBC = 0;
    }
}

void sub_235600(int a)
{
    Prop *prop = sub_15BA10(a);
    if (prop) {
        Chr *chr = prop->chr;
        if (chr->flags10 & 0x120100000000)
            chr->flags28 |= 0x20000000;
    }
}

/* does an action take part at this difficulty? */
static __inline int atDifficulty(ActionDef *def)
{
    if (!(def->flags & 7))
        return 1;
    if ((def->flags & 1) && byte_7DE49A == 0)
        return 1;
    if ((def->flags & 2) && byte_7DE49A == 1)
        return 1;
    if ((def->flags & 4) && byte_7DE49A == 2)
        return 1;
    return 0;
}

/* collect the actions of some groups that apply at this difficulty */
void sub_235FC0(int groups)
{
    int i;
    dword_78CDC8.groups = groups;
    dword_78CDC8.count = 0;
    for (i = 0; i < dword_75CCA8; i++) {
        Action *action = &dword_78CD90[i];
        if ((action->groups & groups) && atDifficulty(action->def) || action->unk30)
            dword_78CD8C[dword_78CDC8.count++] = action;
    }
}

typedef void (*ActionCall)();
#define ANYONE              0x3F3F3F3F      /* '????' */

/* make the effect of an action, at a place of the level or at its own */
static void sub_233BD0(Action *action)
{
    Vec3 dir;
    Vec3 *pos;

    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    if (action->def->unk18 >= 0) {
        ActionDef *def = action->def;

        pos = sub_877C0(def->target, def->unk18);
        if (pos) {
            float m[16];

            matFromEuler(m, pos[1].x * 0.017453292f, pos[1].y * 0.017453292f, pos[1].z * 0.017453292f);
            matRotateVec(m, &dir);
        }
    } else {
        ActionDef *def = action->def;

        pos = &def->pos;
        dir.x = def->dir.x;
        dir.y = def->dir.y;
        dir.z = def->dir.z;
    }
    sub_EFBD0(action->def->unk10, -1, pos, &dir, 0, 0, 0.0f, 1);
    if (action->def->call)
        action->def->call(action);
}

/* push the body of a prop */
static void sub_233CC0(Action *action)
{
    Prop *prop = propFindByName(action->def->target);
    ActionDef *def = action->def;
    Vec3 force;

    if (prop && prop->body) {
        Vec3 *dir = &def->dir;

        force.x = dir->x * def->float10;
        force.y = dir->y * def->float10;
        force.z = dir->z * def->float10;
        if (def->flags & 0x4000)
            sub_16C710(prop->body, &def->pos, &force);
        else
            sub_16C630(prop->body, &force.x);
    }
}

/* let a character say something, or nobody */
void sub_233D50(Action *action)
{
    ActionDef *def = action->def;
    int sound = def->unk10;
    int speaker = def->unk18;
    int group = def->unk0C;
    Prop *prop = 0;

    if (def->target && def->target != ANYONE) {
        prop = sub_15BA10(def->target);
        if (!prop)
            return;
    }
    if (group && group != ANYONE) {
        prop = propGroupFirst(group);
        if (!prop)
            return;
    }
    if (speaker && speaker != ANYONE) {
        prop = sub_15BA10(speaker);
        if (!prop) {
            prop = propFindByName(speaker);
            if (!prop)
                return;
        }
    }
    if (prop && prop->kind == 8 && prop->chr)
        sub_164C40(prop->chr, sound, def->flags, (int)action);
    else
        sub_164310(sound, def->flags, (int)action);
}

/* stop the speech of a character, or of all */
static void sub_233E20(int name)
{
    if (name == ANYONE) {
        int i;

        for (i = 0; i < dword_78CDC8.count; i++) {
            Action *action = dword_78CD8C[i];

            if (action->def->kind == 1 && action->sound >= 0) {
                sub_45460(action->sound);
                action->sound = -1;
            }
        }
    } else {
        Prop *prop = sub_15BA10(name);

        if (prop)
            sub_1642C0(prop);
    }
}

/* back to the state before it ran */
void sub_2341D0(Action *action)
{
    if (action) {
        action->triggered = 0;
        action->unk30 = 0;
        action->done = 0;
        action->unk38 = 0.0f;
        if (action->def->kind == ACTION_SOUND) {
            sub_46570(&action->sound, 1.0f, 1.0f / (dword_4E8CEC * 3.3f), 0);
            action->sound = -1;
        }
        action->waiting = 0;
        action->met1 = 0;
        if (action->objective1 > -1)
            sub_227710(action->objective1, 0.0f);
        if (action->def->hasCond2) {
            action->met2 = 0;
            if (action->objective2 > -1)
                sub_227710(action->objective2, 0.0f);
        }
    }
}

/* does a condition wait for this switch? Then it is met */
static __inline int condSwitch(int *cond, short *met, KeyedProp *keyed, int reset)
{
    if (cond[0] == 5 && cond[1] == keyed->key) {
        if (!reset)
            *met = 1;
        return 1;
    }
    return 0;
}

/* a switch was used: set off the actions that wait for it, or reset them */
static void sub_2344D0(KeyedProp *keyed, Prop *user, int reset)
{
    int told = 0;
    int i;

    if (!(keyed->flags & 1)) {
        for (i = 0; i < dword_78CD94; i++) {
            Action *action = dword_78CE20[i];
            int first, second = 0;

            if (action) {
                first = condSwitch(&dword_78CE20[i]->def->cond1Kind, &action->met1, keyed, reset);
                if (action->def->hasCond2)
                    second = condSwitch(&action->def->cond2Kind, &action->met2, keyed, reset);
                if (first || second) {
                    if (reset) {
                        sub_2341D0(action);
                    } else {
                        action->unk40 = keyed->key;
                        action->unk44 = user;
                    }
                    if (!told && !(action->def->flags & 0x2000)) {
                        sub_B80A0(keyed);
                        told = 1;
                    }
                }
            }
        }
    }
}

void sub_2345B0(KeyedProp *keyed, Prop *user)
{
    sub_2344D0(keyed, user, 0);
}

static __inline void condProp(int *cond, short *met, Prop *prop)
{
    if (cond[0] >= 12 && cond[0] <= 13 && cond[1] == prop->name)
        *met = 1;
}

/* set off the actions that wait for this prop: conditions 12 and 13 */
void sub_2345D0(Prop *prop)
{
    int i;

    for (i = 0; i < dword_78CD94; i++) {
        Action *action = dword_78CE20[i];

        if (action) {
            condProp(&dword_78CE20[i]->def->cond1Kind, &action->met1, prop);
            if (action->def->hasCond2)
                condProp(&action->def->cond2Kind, &action->met2, prop);
        }
    }
}

/* fewer than two characters of type 78 */
int sub_234650(void)
{
    int found = 0;
    int i;

    for (i = g_numPlayers; i < dword_74C37C && found < 2; i++) {
        if (sub_D6EC0(dword_7A3580[i]->type48))
            found++;
    }
    return found < 2;
}

/* put a prop of model 683 into the place of one of model 627 */
void sub_234B50(Prop *prop)
{
    if (prop->modelNum == 627) {
        Vec3 rot;
        Prop *made;

        rot.x = 0.0f;
        rot.y = 0.0f;
        rot.z = 0.0f;
        made = propCreate(683, &prop->pos, &rot, 0, 0);
        if (made->body) {
            sub_165D80(made->body, prop->matrix, prop->flags & 0x200000 ? prop->obj->mtx : 0);
            sub_165A40(made->body);
        } else {
            made->unk0C0 = prop->unk0C0;
            made->heading = prop->heading;
            made->unk0C8 = prop->unk0C8;
        }
    }
}

static void sub_2347C0(ActionDef *def, int *slot)
{
    if (def->unk0C == 1) {
        int *ticks = memAlloc(4, 0);

        slot[1] = (int)ticks;
        *ticks = (int)(dword_4E8CEC * def->float10);
        sub_1B6260(1);
    }
}

/* the second argument is not used, and its name is a guess; the original still loads it in sub_236070 */
static void sub_234C00(Action *action, int text)
{
    dword_78CDE0[dword_75CCB0++] = action;
    action->unk30 = 2;
    action->groups = -1;
}

/* make the prop of this name from the setup of the level */
static __inline int makeFromSetup(int name)
{
    int i;

    for (i = 0; i < dword_74C36C->numProps; i++) {
        if (S32(&dword_74C36C->props[i], 0x00) == name)
            return sub_6B7E0(i);
    }
    return 0;
}

/* where a drive ends: at to, else where the route of the prop does, else where it is */
static __inline int endOf(int to, int *route, int node)
{
    if (to >= 0)
        return to;
    if (route[5] >= 0)
        return route[5];
    return node;
}

/* use a door by an action */
static __forceinline void doorUse(Door *door, Prop *prop, int always)
{
    if (door->flags & 0x20000) {
        if (always)
            door->flags |= 0x800000;
        else
            door->flags &= ~0x800000;
    }
    sub_B2270(prop, 1);
}

/* do what the action says */
static void sub_236070(Action *action)
{
    ActionDef *def = action->def;

    action->unk30 = 1;
    action->done = 1;
    switch (def->kind) {
    case 0:
    case 29:
    case 30:
        if (def->call)
            def->call(action);
        break;
    case 43: {
        int name = def->target;
        Prop *prop = propFindByName(name);

        if (prop)
            break;
        if (makeFromSetup(name))
            break;
        prop = sub_6CDD0(name);
        if (prop) {
            sub_6B810(prop);
            action->prop = prop->id;
        } else {
            action->unk30 = 0;
            action->done = 0;
        }
        break;
    }
    case 44: {
        Prop *prop = propFindByName(def->target);

        if (prop)
            propFree(prop);
        break;
    }
    case 89: {
        int i;

        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];

            if ((!chr->def || !(S32(chr->def, 0x58) & 0x10000000)) && sub_15C390(chr->prop))
                i--;
        }
        break;
    }
    case 90: {
        int i;

        for (i = g_numPlayers; i < g_numPlayers + dword_7A2958; i++) {
            if (g_chrs[i].prop && (g_chrs[i].flags2C & 4))
                sub_15C3D0(g_chrs[i].prop);
        }
        break;
    }
    case 45: {
        Prop *list[20];
        int name = def->unk0C;
        int n = propGroupList(name, list, 20);
        int i;

        for (i = 0; i < n; i++)
            propFree(list[i]);
        break;
    }
    case 40:
        sub_462C0(def->unk0C * 0.01f);
        break;
    case 41:
        sub_462C0(1.0f);
        break;
    case 38:
        sub_46270(1);
        break;
    case 42:
        sub_462B0(def->unk0C);
        break;
    case 39:
        sub_46270(0);
        break;
    case 12: {
        int show = def->unk0C;
        int hide = def->unk18;
        Prop *prop = propFindByName(def->target);

        if (prop) {
            prop->obj->shownParts &= ~hide;
            prop->obj->shownParts |= show;
            prop->flags018 |= 2;
        }
        break;
    }
    case 87:
        sub_46CB0(def->unk0C, def->target, 0);
        break;
    case 86: {
        int text = def->unk10;
        int sound = sub_461C0(text);

        sub_46CB0(sound, action->def->target && action->def->target != ANYONE, 1);
        break;
    }
    case 1: {
        int text = def->unk10;
        int i;

        for (i = 0; i < dword_75CCA8; i++) {
            Action *other = &dword_78CD90[i];
            ActionDef *otherDef = other->def;

            if (other != action && otherDef->kind == 1 && other->triggered && other->unk30) {
                if (otherDef->flags & 0x40) {
                    if (!(def->flags & 0x40))
                        return;
                    sub_234C00(action, text);
                    return;
                }
                if (def->flags & 0x40) {
                    sub_234C00(action, text);
                    return;
                }
            }
        }
        sub_233D50(action);
        break;
    }
    case 2: {
        int text = def->unk10;

        if (def->flags & 0x80)
            letterboxStart(300, 0);
        else
            letterboxEnd(300, 0);
        sub_12D350(0, 8, sub_3D7B0(text), 0.0f);
        if (def->call)
            def->call(action);
        break;
    }
    case 7: {
        Prop *prop = propFindByName(def->target);

        if (prop) {
            if (def->flags & 0x80000) {
                if (prop->kind == 0x40000000)
                    sub_A5CE0(prop, 2, sub_20D330);
                sub_5F460(prop, action->def->anim, 0.0f, action->def->float1C);
            } else {
                sub_966E0(prop->obj, action->def->anim, action->def->float1C);
            }
            S32(prop->obj, 0x124) = 0;
            action->prop = prop->id;
        }
        break;
    }
    case 4:
    case 5: {
        Prop *prop = propFindByName(def->target);

        if (prop) {
            if (prop->obj->slot[0].anim) {
                sub_58670(prop->obj, def->kind == 4 ? 1.0f : action->def->float1C);
                action->prop = prop->id;
                def->anim = prop->obj->slot[0].anim;
            }
            if (def->call)
                def->call(prop);
        }
        break;
    }
    case 6: {
        Prop *prop = propFindByName(def->target);

        if (prop && prop->obj->slot[0].anim)
            sub_5A2F0(prop, 77777776.0f);
        break;
    }
    case 3:
        sub_234DE0(action);
        break;
    case 8:
        sub_344AC0(def->unk0C);
        break;
    case 31:
        sub_2274C0(def->unk0C, 0.0f);
        break;
    case 32:
        sub_2275F0(def->unk0C);
        break;
    case 33:
        sub_227710(def->unk0C, 0.0f);
        break;
    case 34:
        sub_227650(def->unk0C, 0.0f);
        break;
    case 35:
        sub_227620(def->unk0C);
        break;
    case 36:
        sub_227690(def->unk0C, 0.0f);
        break;
    case 37:
        sub_2276E0(def->unk0C, 0.0f);
        break;
    case 88:
        dword_7DE45C |= 0x8000;
        sub_67450(0);
        break;
    case 68:
        letterboxEnd(-1, 0);
        break;
    case 69:
        letterboxStop();
        break;
    case 70: {
        int i;

        for (i = 0; i < g_numPlayers; i++)
            S32(&g_players[i], 0x0C) |= 0x8000;
        break;
    }
    case 71: {
        int i;

        for (i = 0; i < g_numPlayers; i++)
            S32(&g_players[i], 0x0C) &= ~0x8000;
        break;
    }
    case 73:
        sub_221C20(def->unk0C);
        break;
    case 72: {
        Prop *prop = sub_15BA10(def->target);

        if (prop)
            sub_261C70(prop, def->unk10);
        break;
    }
    case 67: {
        int id = def->unk0C;
        Prop *prop = id >= 0 ? sub_15BA90(id, 0) : g_players[-id - 1].prop;

        if (prop) {
            if (prop->flags & 0x1000000)
                prop->flags &= ~0x1000000;
            else
                prop->flags |= 0x1000000;
        }
        break;
    }
    case 74: {
        Prop *rider = sub_15BA90(def->unk0C, 0);
        Prop *prop = propFindByName(def->unk10);

        if (rider && prop) {
            Chr *chr = rider->chr;
            int seat = def->target;

            if (!(chr->flags24 & 0x100) && sub_1766E0(prop, seat)) {
                sub_17CF30(prop, rider, seat);
                sub_17570(chr, 0x8000);
            }
        }
        break;
    }
    case 75: {
        Prop *rider = sub_15BA90(def->unk0C, 0);
        Prop *prop = propFindByName(def->unk10);

        if (rider && prop && (rider->chr->flags24 & 0x100) && FIELD(unsigned int, rider->chr, 0xC08) == prop->id)
            sub_17C740(prop, rider, 0, 1);
        break;
    }
    case 55:
        if (byte_7DE402 > 0)
            sub_271FB0(def->unk0C, def->unk10, def->target);
        break;
    case 54:
        if (byte_7DE402 > 0)
            sub_2740F0(def->unk0C, def->unk10);
        break;
    case 66:
        sub_267FF0(2, def, 0);
        break;
    case 56:
        if (def->unk0C)
            sub_2341D0(actionFind(def->unk0C));
        if (def->unk10)
            sub_2341D0(actionFind(def->unk10));
        if (def->target)
            sub_2341D0(actionFind(def->target));
        if (def->unk18)
            sub_2341D0(actionFind(def->unk18));
        if (def->unk1C)
            sub_2341D0(actionFind(def->unk1C));
        break;
    case 57:
        sub_2344D0(sub_B7600(def->unk0C), 0, 1);
        break;
    case 59:
        if (def->target) {
            Prop *prop = sub_15BA10(def->target);

            if (prop)
                sub_1642C0(prop);
        }
        break;
    case 58:
        if (def->unk0C)
            sub_235600(def->unk0C);
        if (def->unk10)
            sub_235600(def->unk10);
        if (def->target)
            sub_235600(def->target);
        if (def->unk18)
            sub_235600(def->unk18);
        if (def->unk1C)
            sub_235600(def->unk1C);
        break;
    case 9: {
        Prop *prop = sub_15BA10(def->target);

        if (prop) {
            Chr *chr = prop->chr;

            S32(chr, 0xA08) = def->unk00;
            S32(chr, 0xA0C) = def->index;
            chr->scriptAnim = action->def->anim;
        }
        break;
    }
    case 10:
        if (def->unk0C != -1) {
            Vec3 *pos = def->unk18 >= 0 ? sub_877C0(def->target, def->unk18) : &def->pos;

            if (pos)
                action->sound = sub_217B0(action->def->unk0C, pos);
        } else {
            sub_233BD0(action);
        }
        break;
    case 11:
        if (def->flags & 0x2000000) {
            sub_46A00(def->unk0C, 0.1f, 0.95f, 1.05f);
        } else if (def->flags & 0x8000000) {
            float volume = def->flags & 0x800 ? 2.0f : 1.0f;

            if (def->flags & 0x4000)
                sub_46D80(def->unk0C, 50.0f, 1.0f, volume, (int)&def->pos, 0);
            else
                sub_46D80(def->unk0C, 0.0f, 1.0f, 1.0f, 0, 0);
        } else {
            float volume = def->flags & 0x800 ? 2.0f : 1.0f;
            SoundRequest sound;

            sub_45390(&sound);
            sound.id = action->def->unk0C;
            if (def->flags & 0x4000) {
                sound.pos.x = def->pos.x;
                sound.pos.y = def->pos.y;
                sound.hasPos = 1;
                sound.pos.z = def->pos.z;
            }
            if (def->flags & 0x20000)
                sound.flags |= 0x100;
            sound.volume = volume;
            action->sound = sub_45820(&sound);
            if (def->flags & 0x10000)
                sub_454B0(action->sound, 0.0f);
        }
        if (def->call)
            def->call(action);
        break;
    case 13: {
        int flags = def->unk0C;
        Door *door = sub_B0EA0(def->target);

        if (door)
            door->flags |= flags;
        break;
    }
    case 14: {
        int flags = def->unk0C;
        Door *door = sub_B0EA0(def->target);

        if (door)
            door->flags &= ~flags;
        break;
    }
    case 15: {
        int flags = def->unk0C;
        Door *door = sub_B0EA0(def->target);

        if (door)
            door->flags ^= flags;
        break;
    }
    case 18: {
        Door *door = sub_B0EA0(def->target);

        door->flags |= 0x4000000;
    }
    case 16: {
        int open = action->def->unk0C;
        int always = action->def->unk10;
        Door *door = sub_B0EA0(action->def->target);
        Prop *prop;

        if (!door)
            break;
        prop = objFromId(&door->propId);
        if (!prop)
            break;
        if (open)
            doorUse(door, prop, always);
        else
            sub_B2330(prop);
        break;
    }
    case 17: {
        int always = def->unk10;
        Door *door = sub_B0EA0(def->target);
        Prop *prop;

        if (!door)
            break;
        prop = objFromId(&door->propId);
        if (!prop)
            break;
        switch (door->state) {
        default:
            sub_B2330(prop);
            break;
        case 0:
            doorUse(door, prop, always);
            break;
        case 3:
            sub_B2270(prop, 1);
            break;
        }
        break;
    }
    case 19: {
        int open = def->unk0C;
        int always = def->unk10;
        Door *door = sub_B0EA0(def->target);
        Prop *prop;

        if (!door)
            break;
        prop = objFromId(&door->propId);
        if (!prop)
            break;
        if (open) {
            if (door->flags & 0x20000) {
                if (always) {
                    door->flags |= 0x800000;
                    sub_B0DD0(prop);
                    break;
                }
                door->flags &= ~0x800000;
            }
            sub_B0DD0(prop);
        } else {
            sub_B0E30(prop);
        }
        break;
    }
    case 20: {
        Door *door = sub_B0EA0(def->target);
        float maxSpeed = def->float0C;
        float accel = def->float10;
        float decel = def->float18;
        float minSpeed = def->float1C;

        if (maxSpeed > 0.0f)
            door->maxSpeed = dword_4E8CEC * maxSpeed;
        if (minSpeed >= 0.0f)
            door->minSpeed = dword_4E8CEC * minSpeed;
        if (accel >= 0.0f)
            door->accel = accel;
        if (decel >= 0.0f)
            door->decel = decel;
        break;
    }
    case 21: {
        int id = def->unk0C;
        SoundPad *p = sub_44850(id);

        if (p)
            p->flags |= 0x20;
        break;
    }
    case 22: {
        int id = def->unk0C;
        SoundPad *p = sub_44850(id);

        if (p)
            p->flags &= ~0x20;
        break;
    }
    case 23: {
        int id = def->unk0C;
        SoundPad *p = sub_44850(id);

        if (p)
            p->flags ^= 0x20;
        break;
    }
    case 46: {
        int name = def->target;

        if (!propFindByName(name))
            sub_6CE10(name);
        break;
    }
    case 51: {
        int name = def->target;
        Prop *prop = propFindByName(name);
        Vec3 *pos = 0;
        Vec3 *dir = 0;

        if (prop) {
            if (def->flags & 0x4000)
                pos = &def->pos;
            if (def->flags & 0x400000)
                dir = &def->dir;
            sub_17F420(prop, pos, dir);
        }
        break;
    }
    case 47: {
        int name = def->target;
        Prop *prop = propFindByName(name);

        if (prop)
            sub_177930(prop, action->def->float1C);
        break;
    }
    case 48: {
        int name = def->target;
        Prop *prop = propFindByName(name);

        if (prop) {
            float *body = sub_1679D0(prop->body);
            int *route = (int *)sub_177920(prop);
            int node = sub_9BCF0((Vec3 *)body, 0.0f);
            int from = def->unk0C;

            if (from < 0)
                from = node;
            sub_177EC0(prop, node, from, endOf(def->unk10, route, node));
        }
        break;
    }
    case 24:
        igcsGetId(def->unk18);
        if (!sub_99E40(dword_513E60[def->unk18].name, dword_513E60[def->unk18].path, 1)) {
            action->triggered = 0;
            action->unk30 = 0;
            action->done = 0;
        } else {
            sub_991C0();
            sub_CB3E0(dword_7B0CC0, 5, 0);
            sub_23E9D0(def->unk18, def->unk1C);
            if (def->flags & 0x4000000)
                dword_7B0CC0->flags |= 0x2000000;
            else
                dword_7B0CC0->flags &= ~0x2000000;
        }
        break;
    case 25: {
        int flags = 0;

        if (def->flags & 0x100000)
            flags = 0x100000;
        if (def->flags & 0x200000)
            flags |= 0x800000;
        if (def->flags & 0x1000000)
            flags |= 0x1000000;
        sub_CB3E0(dword_7B0CC0, def->anim, flags);
        if (action->def->anim == 2485 || action->def->anim == 1990 || action->def->anim == 1793
                || action->def->anim == 1820 || action->def->anim == 1909)
            sub_1B6260(1);
        break;
    }
    case 28:
        sub_2347C0(def, &action->waiting);
        break;
    case 53:
        sub_233CC0(action);
        break;
    case 60: {
        Prop *prop = g_players[0].prop;
        int flags = 0;

        if (def->flags & 0x100000)
            flags = 4;
        if (def->flags & 0x20000000)
            flags |= 8;
        sub_D4B00(prop->player, sub_C6100(def->unk0C), 0, flags, def->unk10, 0);
        break;
    }
    case 61:
        sub_CEED0(sub_C6100(def->unk0C), def->float10);
        break;
    case 62:
        sub_AF010((Prop *)sub_AEB80(def->target));
        break;
    case 63:
        sub_AEE60((Prop *)sub_AEB80(def->target));
        break;
    case 64: {
        Prop *prop = (Prop *)sub_AEB80(def->target);
        char *lift = prop->data;

        prop->pos.x = F32(lift, 0x30);
        prop->pos.y = F32(lift, 0x34);
        prop->pos.z = F32(lift, 0x38);
        prop->obj->shownParts = S32(lift, 0x50);
        sub_AF360(&S32(lift, 0x88));
        break;
    }
    case 65: {
        Prop *prop = (Prop *)sub_AEB80(def->target);
        char *lift = prop->data;

        prop->pos.x = F32(lift, 0x30);
        prop->pos.y = F32(lift, 0x34);
        prop->pos.z = F32(lift, 0x38);
        prop->obj->shownParts = S32(lift, 0x50);
        sub_AF360(&S32(lift, 0x88));
        break;
    }
    case 76:
        sub_14EE40(0);
        break;
    case 79:
        sub_14DE70(0);
        break;
    case 77:
        sub_14DF70(0);
        break;
    case 80:
        sub_14E310(0);
        break;
    case 78:
        sub_14E0F0(0);
        break;
    case 81:
        sub_14DC00(1);
        break;
    case 82:
        sub_14E1D0(0);
        break;
    case 83:
        if (def->unk0C)
            sub_161F10(def->unk0C);
        if (def->unk10)
            sub_161F10(def->unk10);
        if (def->target)
            sub_161F10(def->target);
        if (def->unk18)
            sub_161F10(def->unk18);
        break;
    case 84:
        if (def->unk0C)
            sub_233E20(def->unk0C);
        if (def->unk10)
            sub_233E20(def->unk10);
        if (def->target)
            sub_233E20(def->target);
        if (def->unk18)
            sub_233E20(def->unk18);
        break;
    case 85:
        sub_25FA40(def->unk0C);
        break;
    case 92:
        letterboxStart(-1, 1);
        break;
    }
}

typedef struct SavedAction {    /* 16 bytes for each action, dword_75CCA4 */
    unsigned int flags;         /* 0x00 a byte each, from the top: Action.triggered, done, unk08, unk14 */
    int   value;                /* 0x04 for the functions of dword_513DC4 */
    float frame, unk0C;         /* 0x08 of the animation of its prop */
} SavedAction;
#define SAVED ((SavedAction *)dword_75CCA4)

extern int dword_75CCAC;        /* how many of dword_78CDA0 */
extern struct { int (*save)(void); void (*load)(int value); } dword_513DC4[];
int   sub_25EEB0();

/* its model is not loaded: later, sub_237770 */
static void sub_234490(int index)
{
    int i;

    if (dword_78CD90[index].def->unk10 == 748)
        return;
    for (i = 0; i < dword_75CCAC; i++) {
        if (dword_78CDA0[i] == index)
            return;
    }
    dword_78CDA0[dword_75CCAC++] = index;
}

/* the prop with this id; the id is cleared when it is gone */
static __inline Prop *propOfId(unsigned int *id)
{
    if (*id) {
        Prop *prop = &g_props[*id >> 22];

        if (prop->id == *id)
            return prop;
        *id = 0;
    }
    return 0;
}

/* the frame of the animation as it was saved for an action */
static __forceinline void frameRestore(Prop *prop, int index)
{
    ObjInst *obj = prop->obj;

    if (obj && obj->slot[0].anim) {
        SavedAction *saved;

        animGetHeader(prop->obj->slot[0].anim);
        saved = dword_75CCA4;
        obj->slot[0].frame = saved[index].frame;
        obj->slot[0].unk34 = saved[index].unk0C;
    }
}

/* does a model come with a section of the level, and is this a game that has sections (bySection in stage.c) */
static __forceinline int bySection(int model)
{
    if (!(g_gameFlags & 0x40) && dword_79094C != 100 && dword_79094C != 56 && (byte_7DE455 == 10 || dword_79094C == 102))
        return dword_791D4C[word_78B860[model]].flags & 0x2000000;
    return 0;
}

/* bring the actions back to their saved state */
void sub_237500(void)
{
    int i;

    for (i = 0; i < dword_75CCA8; i++) {
        Action *action = &dword_78CD90[i];
        SavedAction *saved = dword_75CCA4;
        ActionDef *def = action->def;

        action->triggered = saved[i].flags >> 24;
        action->done = ((int)saved[i].flags >> 16) & 0xFF;
        action->met1 = (short)((saved[i].flags >> 8) & 0xFF);
        action->met2 = (short)(saved[i].flags & 0xFF);
        if (action->triggered && !sub_234270(action))
            action->unk38 = def->unkA4;
        if (def->kind == ACTION_CUTSCENE || def->kind != 3 && (def->flags & 0x1000)) {
            if (sub_234270(action))
                sub_236070(action);
        } else if (sub_234270(action) && !(def->flags & 0x20)) {
            action->waiting = 1;
        }
        if (def->kind == 43 && !action->triggered)
            sub_2341D0(action);
        if (((Setup200 *)def)->save)
            dword_513DC4[((Setup200 *)def)->save].load(SAVED[i].value);
        if (def->cond1Kind == 19 && sub_25EEB0(0) == def->cond1Param)
            action->met1 = 1;
        if (def->hasCond2 && def->cond2Kind == 19 && sub_25EEB0(0) == def->cond2Param)
            action->met2 = 1;
        if (def->kind == 3 && (def->flags & 0x10) && sub_234270(action)) {
            int loaded = animGetHeader(action->def->anim);

            if (!bySection(action->def->unk10) && loaded) {
                Prop *prop;

                sub_236070(action);
                prop = propOfId(&action->prop);
                if (prop)
                    frameRestore(prop, i);
            } else {
                sub_234490(i);
                action->unk30 = 0;
                action->waiting = 0;
            }
        }
    }
}

/* start an action that waited for its model. 0 when the model is still missing */
static __forceinline int startLate(Action *action)
{
    Prop *prop;

    if (action->unk30 || action->waiting)
        return 1;
    if (word_78B860[action->def->unk10] == -1 || !animGetHeader(action->def->anim))
        return 0;
    sub_236070(action);
    prop = objFromId(&action->prop);
    if (prop) {
        ObjInst *obj = prop->obj;

        if (obj && obj->slot[0].anim) {
            SavedAction *saved;

            animGetHeader(prop->obj->slot[0].anim);
            saved = dword_75CCA4;
            obj->slot[0].frame = saved[action - dword_78CD90].frame;
            obj->slot[0].unk34 = saved[action - dword_78CD90].unk0C;
        }
    }
    return 1;
}

/* run the actions that waited for their model. */
void sub_237770(void)
{
    int all = 1;
    int i;

    if (dword_79094C > 100)
        return;
    for (i = 0; i < dword_75CCAC; i++) {
        if (!sub_61CA0() || dword_78CDA0[i] < 0)
            all = 0;
        else if (startLate(&dword_78CD90[dword_78CDA0[i]]))
            dword_78CDA0[i] = -1;
        else
            all = 0;
    }
    if (all)
        dword_75CCAC = 0;
}

void sub_2378C0(unsigned int groups) { sub_235FC0(groups); }

/* start an action by its name at once */
void sub_2378D0(int name)
{
    Action *action = actionFind(name);

    if (action) {
        actionStart(action);
        action->unk30 = 0;
        sub_236070(action);
    }
}

/* ---- the start of a level, the conditions and the two passes over the actions ---- */

int   sub_6B3D0(int name);
void  sub_162200(int i);
int  *sub_177910(Prop *obj);
int   sub_188920(Prop *obj);
int   sub_1DE560(), sub_1E4630(), sub_1E1FD0(), sub_1DFF20(), sub_1EC980(), sub_1EC9C0(), sub_1EC900(), sub_1EC940(), sub_1ECA00();
int   sub_1ECA50(), sub_1EC8E0(), sub_1ED630(), sub_1E04F0();
void  sub_2278C0(short a);
void  sub_227A50(int a);
void  sub_23E930(int igcs);

/* a condition of an action, 12 bytes: Action 0x04 and 0x10 */
typedef struct ActionCond {
    Action *other;              /* 0x00 for kind 4 */
    short met;                  /* 0x04 */
    int   objective;            /* 0x08 -1 none */
} ActionCond;

/* set a condition back; some kinds are met from the start */
static void sub_233E80(ActionCond *cond, int kind)
{
    cond->met = 0;
    if (cond->objective >= 0)
        sub_227710(cond->objective, 0.0f);
    switch (kind) {
    case 1:
    case 6:
    case 7:
    case 15:
        cond->met = 1;
        break;
    }
}

static void sub_233ED0(Action *action)
{
    action->unk38 = action->def->unkA4;
    action->triggered = 1;
    if (action->def->kind == ACTION_CUTSCENE)
        sub_25F0C0();
}

/* count the actions of the level, and the objectives they need at most */
void sub_233EF0(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i;

    if (!dword_6B7AA8 && setup) {
        Setup200 *rec;

        dword_75CCB4 = 0;
        dword_75CCB8 = 0;
        rec = setup->unkCC;
        for (i = 0; i < setup->numUnkCC; i++) {
            if (sub_6B2B0(rec[i].filter)) {
                dword_75CCB4++;
                dword_75CCB8++;
                if ((&rec[i].def)->hasCond2)
                    dword_75CCB8++;
            }
        }
    }
}

/* the objectives that wait for an action: find the action by its name */
static void sub_2342C0(void)
{
    int i;

    if (dword_74C36C) {
        for (i = 0; i < dword_74C36C->numObjectives; i++) {
            ChrDef *def = &dword_74C36C->objectives[i];

            if (sub_6B2B0(def->unk0C) && def->unk6C == sub_162200)
                def->arg[1] = (int)actionFind(def->arg[0]);
        }
    }
}

/* the value of the functions that belong to an action */
static __inline void saveValue(int index, int kind)
{
    SAVED[index].value = dword_513DC4[kind].save();
}

/* save the state of the actions at a checkpoint */
void sub_234320(void)
{
    int i;

    dword_75CCAC = 0;
    for (i = 0; i < dword_75CCA8; i++) {
        Action *action = &dword_78CD90[i];
        ActionDef *def = action->def;

        SAVED[i].flags = (((((action->triggered << 8) | (action->done & 0xFF)) << 8) | (action->met1 & 0xFF)) << 8)
            | (action->met2 & 0xFF);
        if (S32(&dword_74C36C->unkCC[i], 0xBC))
            saveValue(i, S32(&dword_74C36C->unkCC[i], 0xBC));
        if (def->kind == 3) {
            Prop *prop = propOfId(&action->prop);

            if (prop) {
                ObjInst *obj = prop->obj;

                if (obj && obj->slot[0].anim) {
                    SAVED[i].unk0C = obj->slot[0].unk34;
                    SAVED[i].frame = obj->slot[0].frame;
                }
            }
        }
        if (def->kind == 43 && action->triggered) {
            Prop *prop = propOfId(&action->prop);

            if (prop && prop->obj)
                SAVED[i].flags = 0;
        }
    }
}

static __inline float sine(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[(int)(angle + 0.5f) & 0x7FF];
}

/* the camera turns from one way to another and back at the start of a level. 1 when it is over */
static int sub_234800(ActionDef *def, int *state)
{
    int over = 0;

    if (def->unk0C == 1) {
        int fade = (int)((def->float10 - F32(def, 0x14)) * dword_4E8CEC);
        int total = (int)(dword_4E8CEC * def->float10);
        int *ticks = (int *)state[1];
        int left = *ticks;
        LevelInfo *level = sub_64D90(dword_79094C);
        int i;

        if (g_gameFlags & 0x40000000)
            sub_65D20();
        if (left == total) {
            letterboxStart(total, 0);
            for (i = 0; i < g_numPlayers; i++) {
                g_players[i].unk100 = F32(level, 0x34);
                g_players[i].unk104 = F32(level, 0x38);
            }
        }
        *ticks = left - 1;
        if (0.0f - dword_4E8CEC * def->float18 >= left) {
            sub_1B6260(0);
            over = 1;
            memFree((void *)state[1]);
        } else if (left < fade && left > 0) {
            float part = (sine((((float)fade - left) / fade - 0.5f) * 3.1415927f) + 1.0f) * 0.5f;
            float a = (mathWrapDiff(F32(level, 0x34), F32(level, 0x3C), 0.0f, 360.0f)) * part + F32(level, 0x34);
            float b = (mathWrapDiff(F32(level, 0x38), F32(level, 0x40), 0.0f, 360.0f)) * part + F32(level, 0x38);

            for (i = 0; i < g_numPlayers; i++) {
                g_players[i].unk100 = a;
                g_players[i].unk104 = b;
            }
        }
        padConsumeAll(0);
        padConsumeAll(1);
    }
    return over;
}

/* make a prop with an animation */
void sub_234DE0(Action *action)
{
    ActionDef *def = action->def;
    Vec3 *pos = &def->pos;
    Vec3 *dir = &def->dir;
    Prop *prop;

    if (def->flags & 8) {
        prop = sub_A6EC0(0x4000000, action->def->unk10, pos, dir, 0, action);
        sub_A5CE0(prop, 2, sub_5CEF0);
    } else {
        if (def->flags & 0x400)
            prop = sub_A6EC0(0x80, action->def->unk10, pos, dir, 0, 0);
        else
            prop = sub_A6EC0(1, action->def->unk10, pos, dir, 0, action);
        if (!prop->handler[2] && !propHasHandler(prop->kind, 2))
            sub_A5CE0(prop, 2, sub_5F430);
    }
    if (prop) {
        if (def->unk3C)
            sub_A5CE0(prop, 3, (void *)def->unk3C);
        if (def->flags & 0x80000)
            sub_5F460(prop, action->def->anim, 0.0f, action->def->float1C);
        else
            sub_966E0(prop->obj, action->def->anim, action->def->float1C);
        if (!(def->flags & 8)) {
            float m[16];
            Vec3 box[2];
            float x, y, z;

            sub_5F260(&prop->obj->slot[0], m);
            x = prop->centre.x + m[12];
            y = prop->centre.y + m[13];
            z = prop->centre.z + m[14];
            box[1].x = prop->unk1C0.x + x;
            box[1].y = prop->unk1C0.y + y;
            box[1].z = prop->unk1C0.z + z;
            box[0].x = x - prop->unk1C0.x;
            box[0].y = y - prop->unk1C0.y;
            box[0].z = z - prop->unk1C0.z;
            prop->numRooms = bgFindRooms(0, box, prop->rooms, 10);
            if (prop->numRooms) {
                prop->roomNum = prop->rooms[0];
            } else {
                prop->roomNum = sub_C3C50((Vec3 *)&m[12], 0.1f, 0.1f);
                prop->flags |= 0x40000000;
            }
        } else {
            AnimFrame frame;
            Vec3 at;

            sub_59320(g_animHeaders[g_animIndex[action->def->anim]], 0, 0, &frame, 1.0f);
            at.x = frame.pos.x;
            at.y = frame.pos.y;
            at.z = frame.pos.z;
            prop->roomNum = sub_C3C50(&at, 0.1f, 0.1f);
        }
        if (def->flags & 0x8000) {
            prop->roomNum = 213;
            prop->flags |= 0x40000000;
        }
        prop->flags018 |= 2;
        if (def->call)
            def->call(prop);
        if (action->def->target)
            propSetName(action->def->target, prop);
        if (action->def->unk0C)
            sub_240360(action->def->unk0C, prop);
        action->prop = prop->id;
    }
}

static __inline int unwatched(ActionDef *def)
{
    if (def->unk3C)
        return 0;
    return 1;
}

/* is what the action does over? */
static int sub_2350A0(Action *action)
{
    ActionDef *def = action->def;

    if (!sub_234270(action))
        return 0;
    if (action->unk30 == 2)
        return 0;
    switch (def->kind) {
    case 0:
    case 12:
    case 17:
    case 19:
    case 29:
    case 30:
    case 38:
    case 39:
    case 42:
        return unwatched(def);
    case 11:
        return !sub_45540(action->sound);
    case 10:
        if (def->unk0C == -1)
            break;
        return !sub_45540(action->sound);
    case 25:
        return dword_7B0CC0->flags & 0x200000;
    case 24:
        return igcsIsSeen(def->unk18);
    case 26:
        return !sub_61CB0(sub_66560());
    case 62:
        return !sub_AEBC0((Prop *)sub_AEB80(def->target));
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 16:
    case 18:
    case 28:
    case 49:
    case 50:
    case 60:
    case 61:
        return action->waiting;
    }
    return 1;
}

/* the next action may wait for this one: condition 2, or 3 for its end */
static void sub_2351D0(Action *action, int ended)
{
    int i = action - dword_78CD90;

    if (i < dword_75CCA8 - 1) {
        Action *next = &dword_78CD90[i + 1];

        if (next) {
            ActionDef *def = next->def;

            if (def->cond1Kind == 3 && ended || def->cond1Kind == 2)
                next->met1 = 1;
            if (def->hasCond2 && (def->cond2Kind == 3 && ended || def->cond2Kind == 2))
                next->met2 = 1;
        }
    }
}

/* is a path node in one of the four areas of a condition? */
static __forceinline int nodeInAreas(int *cond, int node)
{
    int area = sub_9A4C0(node);

    return area == cond[2] || area == cond[3] || area == cond[4] || area == cond[5];
}

/* the hidden objective of a condition: event 3 a tick, 4 it is reached */
static __inline int hostile(Chr *a, Chr *b)
{
    return sub_12FA0(a->index, b->index);
}

void sub_235240(Objective *objective, int event)
{
    Action *action = &dword_78CD90[(unsigned short)objective->unk2A];
    ActionCond *state;
    int *cond;

    if (action->objective1 == objective->number) {
        state = (ActionCond *)&action->waits1;
        cond = &action->def->cond1Kind;
    } else {
        state = (ActionCond *)&action->waits2;
        cond = &action->def->cond2Kind;
    }
    if (event == 4) {
        if (!state->met)
            state->met = 1;
    } else if (event == 3) {
        switch (cond[0]) {
        case 18:
            if (sub_61CA0())
                sub_2274C0(dword_78CED0, 0.0f);
            break;
        case 4:
            if (sub_234270(state->other))
                sub_2274C0(dword_78CED0, 0.0f);
            break;
        case 16: {
            Prop *prop = sub_15BA10(cond[2]);

            if (prop && prop->kind == 8) {
                Chr *chr = prop->chr;

                if (cond[3] < 0) {
                    int i;

                    for (i = 0; i < g_numPlayers; i++) {
                        Prop *other = g_players[-cond[3] - 1].prop;

                        if (other && other->kind == 8 && hostile(other->chr, chr)) {
                            sub_2274C0(dword_78CED0, 0.0f);
                            return;
                        }
                    }
                } else {
                    Prop *other = sub_15BA10(cond[3]);

                    if (other && other->kind == 8 && hostile(other->chr, chr))
                        sub_2274C0(dword_78CED0, 0.0f);
                }
            }
            break;
        }
        case 1: {
            int i;

            for (i = 0; i < g_numPlayers; i++) {
                Prop *prop = g_players[i].prop;

                if (prop->health > 0.0f && nodeInAreas(cond, prop->chr->node)) {
                    sub_2274C0(dword_78CED0, 0.0f);
                    return;
                }
            }
            break;
        }
        case 6: {
            Prop *prop = sub_15BA10(cond[1]);

            if (prop) {
                int node = prop->chr->node;
                int area = sub_9A4C0(node);

                if (area == cond[2] || area == cond[3] || area == cond[4] || area == cond[5])
                    sub_2274C0(dword_78CED0, 0.0f);
            }
            break;
        }
        case 15: {
            Prop *prop = propFindByName(cond[1]);

            if (prop && prop->kind == 0x400000) {
                int area = sub_9A4C0(*sub_177910(prop));

                if (area == cond[2] || area == cond[3] || area == cond[4] || area == cond[5])
                    sub_2274C0(dword_78CED0, 0.0f);
            }
            break;
        }
        case 10: {
            Door *door = sub_B0EA0(cond[1]);

            if (door && sub_B0770((Prop *)door))
                sub_2274C0(dword_78CED0, 0.0f);
            break;
        }
        case 8:
            if (dword_7A2D80[cond[2] - 1].active)
                sub_2274C0(dword_78CED0, 0.0f);
            break;
        case 17:
            if (dword_78B2E0[sub_25FA10(cond[2])].state == 1)
                sub_2274C0(dword_78CED0, 0.0f);
            break;
        case 9:
            if (sub_2273C0(cond[2]))
                sub_2274C0(dword_78CED0, 0.0f);
            break;
        case 11: {
            int need = 0;
            int have = sub_25F370(cond[1], &need);

            if (need && have == need)
                sub_2274C0(dword_78CED0, 0.0f);
            break;
        }
        }
    }
}

/* set up the actions of the level */
void sub_235630(void)
{
    int objective = 45;
    LevelSetup *setup = sub_6A850(dword_79094C);
    int n = setup->numUnkCC;
    Setup200 *rec = setup->unkCC;
    int used, i;

    memset(dword_78CDE0, 0, 40);
    dword_75CCA8 = n;
    dword_75CCB0 = 0;
    dword_78CDC8.count = 0;
    dword_78CDC8.groups = -69;
    memset(dword_78CE20, 0, 100);
    dword_78CD94 = 0;
    used = 0;
    for (i = 0; i < n; i++) {
        if (!sub_6B2B0(rec[i].filter)) {
            dword_75CCA8--;
        } else {
            Action *action = &dword_78CD90[used];
            int kind;

            action->def = &rec[i].def;
            action->groups = rec[i].groups;
            kind = action->def->cond1Kind;
            if (kind == 5 || kind > 11 && kind <= 13)
                dword_78CE20[dword_78CD94++] = action;
            used++;
        }
    }
    for (i = 0; i < dword_75CCA8; i++) {
        Action *action = &dword_78CD90[i];
        ActionDef *def = action->def;

        if (def->afterKind) {
            int j;

            for (j = 0; j < dword_75CCA8; j++) {
                if (dword_78CD90[j].def->name == def->after) {
                    action->after = &dword_78CD90[j];
                    break;
                }
            }
        }
        if (atDifficulty(def)) {
            switch (def->cond1Kind) {
            case 2:
            case 3:
                action->objective1 = -1;
                break;
            case 4:
                action->waits1 = actionFind(def->cond1Target);
            default:
                sub_227750(objective, 0, 2, 2, 2, 0x0E00077F);
                sub_2278C0(i);
                sub_227A50((int)sub_235240);
                action->objective1 = objective;
                break;
            }
            action->met1 = 0;
            objective++;
            if (def->hasCond2) {
                switch (def->cond2Kind) {
                case 2:
                case 3:
                    action->objective2 = -1;
                    break;
                case 4:
                    action->waits2 = actionFind(def->cond2Target);
                default:
                    sub_227750(objective, 0, 2, 2, 2, 0x0E00077F);
                    sub_2278C0(i);
                    sub_227A50((int)sub_235240);
                    action->objective2 = objective;
                    break;
                }
                objective++;
            }
        } else {
            action->objective1 = -1;
            action->met1 = 0;
            action->objective2 = -1;
        }
        action->met2 = 0;
        action->triggered = 0;
        action->unk30 = 0;
        action->done = 0;
        action->unk38 = 0.0f;
        action->waiting = 0;
        action->sound = -1;
        action->prop = 0;
    }
    sub_2342C0();
    memset(dword_78CDA0, 0, 40);
    dword_75CCAC = 0;
}

static __inline Chr *chrOf(int player)
{
    return g_players[player].prop->chr;
}

/* one of the tests of an action that must hold as long as it waits: ActionDef 0x7C and 0x90, 20 bytes */
static int sub_2359A0(int *list)
{
    int met = 0;
    int i;

    if (!list)
        return 1;
    switch (list[0]) {
    case 37:
        met = sub_234650();
        break;
    case 1:
        met = sub_1DE560(list);
        break;
    case 2:
        met = sub_1E4630(list);
        break;
    case 3:
        met = sub_1E1FD0(list);
        break;
    case 4:
        met = sub_1DFF20(list);
        break;
    case 5:
        met = sub_1EC980(list);
        break;
    case 6:
        met = sub_1EC9C0(list);
        break;
    case 7:
        met = sub_1EC900(list);
        break;
    case 8:
        met = sub_1EC940(list);
        break;
    case 9:
        met = sub_1ECA00(list);
        break;
    case 11:
        for (i = 0; i < g_numPlayers; i++) {
            met = sub_2346A0(list, chrOf(i));
            if (met)
                break;
        }
        break;
    case 12:
        met = 1;
        for (i = 0; i < g_numPlayers; i++) {
            if (!sub_2346A0(list, chrOf(i))) {
                met = 0;
                break;
            }
        }
        break;
    case 13:
        met = 1;
        for (i = 0; i < g_numPlayers; i++) {
            if (sub_2346A0(list, chrOf(i))) {
                met = 0;
                break;
            }
        }
        break;
    case 14:
        for (i = 0; i < g_numPlayers; i++) {
            met = sub_234700(list, chrOf(i));
            if (met)
                break;
        }
        break;
    case 16:
        if (g_numPlayers >= 2)
            met = sub_234700(list, chrOf(1));
        else
            met = 0;
        break;
    case 15:
        for (i = 0; i < g_numPlayers; i++) {
            met = sub_234760(list, chrOf(i));
            if (met)
                break;
        }
        break;
    case 17:
        met = 1;
        for (i = 0; i < g_numPlayers; i++) {
            if (!sub_234700(list, chrOf(i))) {
                met = 0;
                break;
            }
        }
        break;
    case 18:
        met = 1;
        for (i = 0; i < g_numPlayers; i++) {
            if (!sub_234760(list, chrOf(i))) {
                met = 0;
                break;
            }
        }
        break;
    case 19:
        for (i = 0; i < g_numPlayers; i++) {
            met = !sub_234760(list, chrOf(i));
            if (met)
                break;
        }
        break;
    case 20:
        for (i = 0; i < g_numPlayers; i++) {
            met = !sub_234700(list, chrOf(i));
            if (met)
                break;
        }
        break;
    case 22:
        met = 1;
        for (i = 0; i < g_numPlayers; i++) {
            if (sub_234760(list, chrOf(i))) {
                met = 0;
                break;
            }
        }
        break;
    case 21:
        met = 1;
        for (i = 0; i < g_numPlayers; i++) {
            if (sub_234700(list, chrOf(i))) {
                met = 0;
                break;
            }
        }
        break;
    case 23:
        met = sub_2346A0(list, sub_277FE0());
        break;
    case 24:
        met = sub_234700(list, sub_277FE0());
        break;
    case 25:
        met = !sub_234700(list, sub_277FE0());
        break;
    case 26:
        met = sub_234760(list, sub_277FE0());
        break;
    case 27: {
        Chr *chr = sub_277FE0();

        if (chr && chr->unkC08)
            met = 1;
        else
            met = 0;
        break;
    }
    case 0:
        met = 1;
        break;
    case 28:
        met = sub_1ECA50(list);
        break;
    case 29:
        met = sub_1EC8E0(list);
        break;
    case 30:
        met = sub_1ED630(list);
        break;
    case 31:
        met = sub_1E04F0(list);
        break;
    case 32:
        met = sub_2273C0(list[1]);
        break;
    case 33:
        met = sub_B7600(list[1])->on;
        break;
    case 34:
        met = propFindByName(list[1]) == 0;
        break;
    case 35:
        met = propFindByName(list[1]) != 0;
        break;
    case 36:
        met = sub_188920(propFindByName(list[1]));
        break;
    default:
        met = 0;
        break;
    }
    return met;
}

/* watch the actions that run until they are over.
   NONMATCHING: the original has the end of the loop behind case 10, not behind the last case, and so three more copies of `*ended = 1`;
   ecx and edx exchanged in case 1. Differential test INCOMPLETE with seeds 1, 77 and 5303: nothing different, 13% of the code ran at most */
void sub_237920(void)
{
    Prop *prop;
    int i;

    for (i = 0; i < dword_78CDC8.count; i++) {
        Action *action = dword_78CD8C[i];

        if (action->unk30 == 1) {
            int *ended = &action->waiting;

            if (!*ended) {
                ActionDef *def = action->def;

                if (def->kind != 3 && def->unk3C) {
                    prop = propOfId(&action->prop);

                    if (prop)
                        ((ActionCall)def->unk3C)(prop);
                }
                switch (def->kind) {
                case 3:
                case 4:
                case 7: {
                    prop = objFromId(&action->prop);

                    if (!prop) {
                        *ended = 1;
                    } else if (def->kind == 3) {
                        if (sub_59DD0(prop->obj)) {
                            if (!(def->flags & 0x10)) {
                                if (prop->handler[1]) {
                                    sub_12E60(prop, 1, (int)action);
                                    sub_A5CE0(prop, 1, 0);
                                }
                                propFree(prop);
                            }
                            *ended = 1;
                        }
                    } else if (sub_59DB0(prop, action->def->anim)) {
                        *ended = 1;
                    }
                    break;
                }
                case 10: {
                    int again = g_roomVisible[action->def->target] && sub_2350A0(action);

                    action->met1 = 0;
                    action->unk38 = 10.0f;
                    if (again && def->repeat > 0.0f
                            && syncRand() * 2.3283064e-10f >= 1.0f - (1.0f / dword_4E8CEC) * action->def->repeat * dword_4E794C) {
                        action->unk30 = 0;
                        sub_236070(action);
                    }
                    break;
                }
                case 1: {
                    int text = sub_461C0(action->def->unk10);
                    int sound = action->sound;
                    int had = action->prop != 0;
                    int playing = 0;
                    prop = objFromId(&action->prop);

                    if (text < 0) {
                        if (action->unk38 < -5.0f)
                            playing = 1;
                    } else if (action->unk38 > -0.5f) {
                        playing = 1;
                    } else {
                        playing = sub_45540(sound);
                    }
                    if (prop) {
                        if (playing) {
                            Vec3 pos;

                            pos.x = prop->pos.x;
                            pos.y = prop->pos.y;
                            pos.z = prop->pos.z;
                            sub_45610(sound, &pos);
                            break;
                        }
                    } else if (had) {
                        if (playing)
                            sub_45460(sound);
                    } else if (playing) {
                        break;
                    }
                    *ended = 1;
                    if (dword_75CCB0 > 0) {
                        Action *next = sub_234C30();

                        sub_233ED0(next);
                        sub_233D50(next);
                        next->unk30 = 1;
                    }
                    break;
                }
                case 26:
                    if (sub_61E90(def->unk10, 0))
                        *ended = 1;
                    break;
                case 49: {
                    int seat, player;

                    prop = propFindByName(action->def->target);
                    seat = def->unk0C;
                    player = def->unk10;
                    if (prop && player >= 0 && player < 4) {
                        if (sub_1766E0(prop, seat))
                            sub_17CF30(prop, g_players[player].prop, seat);
                        *ended = 1;
                    }
                    break;
                }
                case 50: {
                    int player = def->unk10;

                    if (player >= 0 && player < 4) {
                        if (g_players[player].state == 0x400) {
                            prop = propFindByName(action->def->target);

                            if (prop) {
                                Prop *rider = g_players[player].prop;

                                if (rider->chr->unkC08 == prop->id)
                                    sub_17C740(prop, rider, 0, 1);
                                *ended = 1;
                            }
                        } else {
                            *ended = 1;
                        }
                    }
                    break;
                }
                case 28:
                    if (sub_234800(def, ended))
                        *ended = 1;
                    break;
                case 60: {
                    PlayerView *view = g_players[0].view;

                    if (view->cameraDef != sub_C6100(def->unk0C))
                        *ended = 1;
                    break;
                }
                case 25:
                    if (dword_7B0CC0->flags & 0x200000) {
                        *ended = 1;
                        sub_CB240();
                        sub_1B6260(0);
                    }
                    break;
                case 24:
                    if (igcsIsSeen(def->unk18))
                        *ended = 1;
                    break;
                case 61: {
                    PlayerView *view = sub_C9F50();

                    if (!(view->flags & 1) || view->cameraDef != sub_C6100(def->unk0C))
                        *ended = 1;
                    break;
                }
                case 16:
                case 18: {
                    Door *door = sub_B0EA0(action->def->target);

                    if (door) {
                        prop = objFromId(&door->propId);

                        if (prop) {
                            if (action->def->unk0C) {
                                if (sub_B0F60(prop))
                                    *ended = 1;
                            } else if (sub_B0F90(prop)) {
                                *ended = 1;
                            }
                        }
                    }
                    break;
                }
                case 0:
                case 5:
                case 6:
                case 53:
                case 54:
                case 55:
                case 56:
                case 58:
                case 66:
                case 67:
                case 72:
                case 73:
                case 74:
                case 88:
                case 89:
                case 90:
                    *ended = 1;
                    break;
                }
            }
        }
    }
}

static __forceinline int condsMet(Action *action, ActionDef *def)
{
    switch (def->hasCond2) {
    case 0:
        if (action->met1 || !action->def->cond1Kind)
            return 1;
        break;
    case 2:
        if (action->met1 || !action->def->cond1Kind || action->met2 || !action->def->cond2Kind)
            return 1;
        break;
    case 1:
        if ((action->met1 || !action->def->cond1Kind) && (action->met2 || !action->def->cond2Kind))
            return 1;
        break;
    case 3:
        if ((action->met1 || !action->def->cond1Kind) && !(action->met2 || !action->def->cond2Kind))
            return 1;
        break;
    }
    return 0;
}

/* is the prop of this name still to come from the disc? */
static __forceinline int propLoading(int name)
{
    return sub_6B3D0(name) && sub_61D20(sub_66560());
}

/* start the actions whose conditions are met, and what comes when they are over */
void sub_237E70(void)
{
    int i;

    for (i = 0; i < dword_78CDC8.count; i++) {
        Action *action = dword_78CD8C[i];
        ActionDef *def = action->def;

        if (action->done == 2)
            action->done = 0;
        if (action->unk30 == 2)
            continue;
        if (!sub_234270(action) || !action->unk30) {
            if (!action->triggered && !action->waiting && def->afterKind == 2
                    && action->after && sub_234270(action->after))
                sub_233ED0(action);
            if (!action->triggered && !action->waiting) {
                if (condsMet(action, def))
                    actionStart(action);
            }
        }
        if (action->triggered && (sub_234270(action)
                || sub_2359A0(def->tests[0]) && sub_2359A0(def->tests[1]))) {
            action->unk38 -= dword_4E794C / dword_4E8CEC;
            switch (def->kind) {
            case 43:
            case 46:
            case 48:
            case 49:
            case 51:
                if (propLoading(action->def->target))
                    continue;
                break;
            case 74:
                if (propLoading(action->def->unk10))
                    continue;
                break;
            case 3:
            case 7: {
                int missing = 0;

                sub_66560();
                if (!animGetHeader(action->def->anim))
                    missing = 1;
                if (sub_12EC0(&dword_791D4C[word_78B860[action->def->unk10]]) && sub_61D20(sub_66560()))
                    continue;
                if (missing)
                    continue;
                break;
            }
            case 24:
                if (!igcsIsSeen(def->unk18)) {
                    int id = igcsGetId(def->unk18);

                    if (sub_66560() != id) {
                        sub_61E90(id, 0);
                        sub_23E930(action->def->unk18);
                        continue;
                    }
                    if (sub_61CB0(id))
                        continue;
                }
                break;
            }
            if (action->unk38 <= 0.0f) {
                int ended;

                if (!action->unk30) {
                    switch (def->afterKind) {
                    case 1:
                        if (!action->after)
                            break;
                        if (!sub_234270(action->after))
                            continue;
                        sub_236070(action);
                        break;
                    case 3:
                        if (!action->after)
                            break;
                        if (sub_234270(action->after))
                            continue;
                    case 0:
                    case 2:
                        sub_236070(action);
                        break;
                    }
                }
                ended = sub_2350A0(action);
                sub_2351D0(action, ended);
                if (ended) {
                    action->triggered = 0;
                    if (action->def->flags & 0x20) {
                        sub_233E80((ActionCond *)&action->waits1, def->cond1Kind);
                        if (def->hasCond2)
                            sub_233E80((ActionCond *)&action->waits2, def->cond2Kind);
                        action->unk30 = 0;
                        action->unk38 = def->unkA4;
                        action->waiting = 0;
                        action->done = 2;
                    }
                    if (def->kind == 10 && action->def->unk0C != -1)
                        sub_233BD0(action);
                }
            }
        }
    }
}

void actionsAlloc(void)
{
    int n = dword_79094C == 101 ? 0 : dword_75CCB4;
    dword_78CD90 = memAlloc(n * sizeof(Action), 1);
    dword_78CD8C = memAlloc(n * sizeof(Action *), 1);
    dword_75CCA4 = memAlloc(n * 16, 1);
    memset(dword_75CCA4, 0, n * 16);
    sub_235630();
}

void sub_2382A0(void)
{
    sub_237E70();
    sub_237920();
}
