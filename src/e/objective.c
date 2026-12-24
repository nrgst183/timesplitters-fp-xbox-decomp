/* Mission objectives: each level objective has a definition and a 24-byte state record. */
#include <string.h>
#include <math.h>
#include "cpu.h"
#include "level.h"
#include "actors.h"
#include "model.h"
#include "game.h"
#include "random.h"
#include "system.h"
#include "maths.h"
#include "weapons.h"
#include "chrcalls.h"
#include "paths.h"
#include "nearby.h"






extern int dword_7A2840[8];

void sub_162170(int);



/* object type of character `p` is one of the objective's four arguments */
#define PLAYER_TYPE(p) g_pathNodes[g_chrs[p].node].id

static __inline int typeMatches(ChrDef *def, int type)
{
    return type != -1 && (type == def->arg[0] || type == def->arg[1] || type == def->arg[2] || type == def->arg[3]);
}

int sub_160E80(int mask)
{
    int i;
    for (i = 0; i < 20; i++)
        if ((mask & (1 << i)) && dword_7A2D80[i].active)
            return 1;
    return 0;
}

int sub_160EC0(int mask)
{
    int i;
    for (i = 0; i < 20; i++)
        if ((mask & (1 << i)) && dword_7A2D80[i].triggered)
            return 1;
    return 0;
}

void sub_160F00(int mask)
{
    int i;
    for (i = 0; i < 20; i++) {
        if (mask & (1 << i)) {
            dword_7A2D80[i].active = 1;
            dword_7A2D80[i].triggered = 1;
            dword_7A2D80[i].time = 15.0f;
        }
    }
    sub_25FAF0(mask);
}

int sub_160F50(Prop *prop)
{
    Chr *chr = prop->chr;
    if (prop->kind != 8)
        return 0;
    return chr->def->team == 'ECIV' || chr->def->team == 'OCIV';
}


static __forceinline float absAngle(float angle)
{
    int bits = *(int *)&angle & 0x7FFFFFFF;

    return *(float *)&bits;
}

/* a blow with one of the hands. A character that fights against another one (no player) hits him without a test, once for each blow;
   otherwise what lies on the way of the hand since the last tick is hit, weaker when the two do not look the same way within 60 degrees.
   NONMATCHING: 4 instructions, the load of chr->unk04A stands before two stores to `to` instead of behind them; differential test INCOMPLETE (seeds 1, 77, 5303: 5, 8 and 11 runs the same, none different, 50 to 66% executed) */
void sub_160F80(Prop *prop, int hand, int kind)
{
    Chr *chr = prop->chr;

    if (dword_7DE318 > dword_4E7944 + chr->unkB68)
        chr->unkB6C = 0;
    chr->unkB68 = dword_7DE318;
    if (chr->prop && chr->index >= g_numPlayers && ((chr->prop->flags & 0x100) || !(chr->prop->room & 0xFFFF))
            && chr->target && chr->target->chr && chr->target->chr->index >= g_numPlayers
            && ((chr->target->flags & 0x100) || !(chr->target->room & 0xFFFF))) {
        Prop *target = chr->target;
        Chr *other = target->chr;

        if ((unsigned short)chr->unkB6C > (unsigned short)other->unkB6E) {
            Damage hit;

            other->unkB6E = chr->unkB6C;
            sub_B91F0(&hit);
            hit.target = target;
            hit.weapon = prop;
            hit.attacker = prop;
            hit.amount = absAngle(mathAngleDiffDeg(prop->heading, target->heading)) < 60.0f ? 0.5f : 0.2f;
            if (sub_350E70(chr, 0x80))
                hit.amount *= 2.0f;
            if (sub_D6DC0(chr->unk04A))
                hit.amount *= 4.0f;
            hit.unk14 = 0;
            hit.type = 0;
            sub_BB6C0(&hit);
        }
    } else {
        float place[16], m[16];
        Vec3 from, to, at;
        Prop *target;

        sub_1534E0(place, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
        matMul(m, prop->obj->mtx + prop->obj->bones->unk18 * 16, place);
        from.x = m[12];
        from.y = m[13];
        from.z = m[14];
        if (hand)
            matMul(m, prop->obj->mtx + prop->obj->bones->hand[1] * 16, place);
        else
            matMul(m, prop->obj->mtx + prop->obj->bones->hand[0] * 16, place);
        to.x = m[12] - from.x;
        to.y = m[13] - from.y;
        to.z = m[14] - from.z;
        if (sub_D6C90(chr->unk04A)) {
            to.x *= 2.0f;
            to.y *= 2.0f;
            to.z *= 2.0f;
        } else {
            to.x *= 1.5f;
            to.y *= 1.5f;
            to.z *= 1.5f;
        }
        to.x += from.x;
        to.y += from.y;
        to.z += from.z;
        target = sub_A4B40(prop, &from, &FIELD(Vec3, chr, 0xE60), &to, &at, 0);
        if (target && target->kind == 8) {
            Chr *other = target->chr;

            if (other) {
                Damage hit;
                float angle;

                sub_B91F0(&hit);
                hit.target = target;
                hit.weapon = prop;
                hit.attacker = prop;
                angle = target->heading - prop->heading;
                while (angle <= -180.0f)
                    angle += 360.0f;
                while (angle > 180.0f)
                    angle -= 360.0f;
                hit.amount = absAngle(angle) < 60.0f ? 0.5f : 0.2f;
                if (sub_350E70(chr, 0x80))
                    hit.amount *= 2.0f;
                if (sub_D6DC0(chr->unk04A))
                    hit.amount = other->index < g_numPlayers ? hit.amount * 4.0f : hit.amount * 40.0f;
                hit.unk14 = kind;
                hit.type = kind;
                hit.position = &at;
                hit.unk4C = 0.7f;
                hit.unk50 = 1.3f;
                sub_BB6C0(&hit);
            }
        }
        FIELD(Vec3, chr, 0xE60).x = to.x;
        FIELD(Vec3, chr, 0xE60).y = to.y;
        FIELD(Vec3, chr, 0xE60).z = to.z;
    }
}

/* a point 6 units from the target, on a side that depends on the character number */
void sub_161430(Prop *prop, Vec3 *out)
{
    Chr *chr = prop->chr;
    float m[16];
    Vec3 d;
    float heading, angle;
    d.x = 0.0f;
    d.y = 0.0f;
    d.z = 1.0f;
    heading = 0.0f;
    angle = 90.0f;
    if (chr->target)
        heading = chr->target->heading;
    if (chr->index % 3 == 1)
        angle = 33.3f;
    else if (chr->index % 3 == 2)
        angle = -33.0f;
    sub_153440(m, (angle - randomFloat() * 66.6f + heading) * 0.017453292f);
    matRotateVec(m, &d);
    d.x *= 6.0f;
    d.y *= 6.0f;
    d.z *= 6.0f;
    out->x = chr->target->pos.x + d.x;
    out->y = chr->target->pos.y + d.y;
    out->z = chr->target->pos.z + d.z;
}

/* 1 if the direction from `from` to `to`, ignoring height, is within acos(minDot) of dir */
int sub_161570(float *from, float *dir, float *to, float minDot)
{
    float dx = to[0] - from[0], dy = 0.0f, dz = to[2] - from[2];
    float len2 = (dx * dx) + (dz * dz);
    if (len2 > 0.0000001f) {
        float inv = divSqrt(1.0f, len2);
        dx = dx * inv;
        dy = dy * inv;
        dz = dz * inv;
    }
    return (dir[0] * dx) + (dir[1] * dy) + (dir[2] * dz) > minDot;
}

/* 1 if pos, ignoring height, is within acos(minDot) of the direction the prop faces */
int sub_161630(Prop *prop, Vec3 *pos, float minDot)
{
    float m[16];
    float dot;
    Vec3 d;
    d.x = pos->x - prop->pos.x;
    d.z = pos->z - prop->pos.z;
    d.y = 0.0f;
    if (minDot != 0.0f) {
        float len2 = (d.x * d.x) + (d.z * d.z);
        if (len2 > 0.0000001f) {
            float inv = divSqrt(1.0f, len2);
            d.x = d.x * inv;
            d.y = d.y * inv;
            d.z = d.z * inv;
        }
    }
    sub_A14B0((Mtx *)m, prop, 0, 0);
    dot = m[10] * d.z;
    dot += m[9] * d.y;
    dot += m[8] * d.x;
    return dot > minDot;
}

#define SINE(a)   dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 0x200) & 0x7FF]

#define NORMALISE_FLAT(v) { \
        float len2 = ((v)->x * (v)->x) + ((v)->z * (v)->z); \
        if (len2 > 0.0000001f) { \
            float inv = divSqrt(1.0f, len2); \
            (v)->x = inv * (v)->x; \
            (v)->y = inv * (v)->y; \
            (v)->z = inv * (v)->z; \
        } \
    }

/* the way a character looks when it stands at `from` */
static __forceinline void lookDirection(Prop *prop, Vec3 *from, Vec3 *dir)
{
    float m[16];

    if (sub_D6EA0(prop->chr->unk04A)) {
        sub_3797B0(prop, dir);
        return;
    }
    if (prop->modelNum == 1543) {
        sub_D9050(from, prop->heading * 0.017453292f, prop->obj->mtx + 32, S32(prop->obj->skeleton, 4), m);
        dir->x = m[4];
        dir->y = 0.0f;
        dir->z = m[6];
        NORMALISE_FLAT(dir)
        return;
    }
    if (prop->room & 0xFFFF) {
        sub_D9080(prop, from, m);
        dir->x = m[4];
        dir->y = 0.0f;
        dir->z = m[6];
        NORMALISE_FLAT(dir)
        return;
    }
    dir->x = SINE(prop->heading * 0.017453292f);
    dir->y = 0.0f;
    dir->z = COSINE(prop->heading * 0.017453292f);
}

/* 1 if the way from `from` to `to` is within acos(minDot) of dir */
static __forceinline int isAhead(Vec3 *from, Vec3 *to, float x, float y, float z, float minDot)
{
    Vec3  d;
    float scale;

    d.x = to->x - from->x;
    d.y = to->y - from->y;
    d.z = to->z - from->z;
    scale = (float)sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    scale = scale > 0.0f ? 1.0f / scale : 0.0f;
    d.x *= scale;
    d.y *= scale;
    d.z *= scale;
    return (d.x * x) + (d.y * y) + (d.z * z) > minDot;
}

/* 1 if pos is within acos(minDot) of the direction the character looks in, seen from the height of pos when that is between its feet and its head */
int sub_161730(Prop *prop, Vec3 *pos, float minDot)
{
    Chr  *chr = prop->chr;
    Vec3  from;
    float x, y, z;

    from.x = prop->pos.x;
    from.y = prop->pos.y;
    from.z = prop->pos.z;
    if (pos->y >= prop->pos.y && pos->y <= dword_53A3C8[chr->type48].unk1C + prop->pos.y)
        from.y = pos->y;
    else if (pos->y > dword_53A3C8[chr->type48].unk1C + prop->pos.y)
        from.y = dword_53A3C8[chr->type48].unk1C + prop->pos.y;
    {
        Vec3 dir;
        lookDirection(prop, &from, &dir);
        x = dir.x;
        y = dir.y;
        z = dir.z;
    }
    return isAhead(&from, pos, x, y, z, minDot);
}

/* the same for a path node */
int sub_161A30(PathNode *node, Vec3 *pos, float minDot)
{
    float m[16];
    Vec3 f, d;
    float len2;
    f.x = 0.0f;
    f.y = 0.0f;
    f.z = 1.0f;
    d.x = pos->x - node->pos.x;
    d.z = pos->z - node->pos.z;
    d.y = 0.0f;
    len2 = (d.x * d.x) + (d.z * d.z);
    if (len2 > 0.0000001f) {
        float inv = divSqrt(1.0f, len2);
        d.x = d.x * inv;
        d.y = d.y * inv;
        d.z = d.z * inv;
    }
    sub_153440(m, node->heading * 0.017453292f);
    matRotateVec(m, &f);
    return (d.x * f.x) + (d.y * f.y) + (d.z * f.z) > minDot;
}

/* the side a push along `way` comes from: 1 behind, 2 in front, 3 and 4 the sides, 0 none of them (guess). byNode: against its path node instead of the prop */
int sub_161B50(Prop *prop, Vec3 *way, int byNode)
{
    float m[16];
    Vec3  d, axis;
    float dot;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    d.x = way->x;
    d.y = 0.0f;
    d.z = way->z;
    NORMALISE_FLAT(&d)
    if (byNode)
        sub_153440(m, g_pathNodes[prop->chr->node].heading * 0.017453292f);
    else
        sub_153440(m, prop->heading * 0.017453292f);
    matRotateVec(m, &axis);
    dot = (d.x * axis.x) + (d.y * axis.y) + (d.z * axis.z);
    if (dot > 0.707f)
        return 1;
    if (dot < -0.707f)
        return 2;
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    matRotateVec(m, &axis);
    dot = (d.x * axis.x) + (d.y * axis.y) + (d.z * axis.z);
    if (dot > 0.707f)
        return 3;
    if (dot < -0.707f)
        return 4;
    return 0;
}

#define CHR_FLAGS(chr) (byte_7DE455 == 10 ? (chr)->flags10 : (chr)->flags18)

void sub_161E50(int group)
{
    int i;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (!sub_278040(chr) && !(CHR_FLAGS(chr) & 0x600001)
            && group == sub_9C590(sub_9D4A0(pathGetNode(chr->node)))) {
            sub_DAAE0(chr);
            sub_17570(chr, 0x400000);
            chr->flags2C |= 0x80000000;
        }
    }
}

void sub_161F10(int group)
{
    int i;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (!sub_278040(chr) && !(CHR_FLAGS(chr) & 0x600001) && !(chr->flags24 & 8)
            && group == sub_9D4A0(pathGetNode(chr->node))) {
            sub_DAAE0(chr);
            sub_17570(chr, 0x400000);
            chr->flags2C |= 0x80000000;
        }
    }
}

static __inline Prop *propFromId(unsigned int *id)
{
    if (*id) {
        Prop *p = &g_props[*id >> 22];
        if (p->id == *id)
            return p;
        *id = 0;
    }
    return 0;
}

int sub_161FD0(Prop *prop)
{
    Chr *chr = prop->chr;
    int i;
    for (i = 0; i < 3; i++) {
        if (chr->unkE78[i]) {
            Prop *p = propFromId(&chr->unkE78[i]);
            if (p && !sub_B06C0(p, chr->prop)) {
                pathEnableLink(p->door->link);
                chr->unkE78[i] = 0;
                return 1;
            }
        }
    }
    return 0;
}

void sub_162060(void)
{
    memset(dword_7A2D80, 0, sizeof(dword_7A2D80));
}

void sub_162080(void)
{
    memset(dword_7A2840, 0, sizeof(dword_7A2840));
}

void sub_1620B0(void)
{
    dword_7A2820 = 0;
}

/* allocate and clear the objective states */
void sub_1620C0(void)
{
    int i;
    if (dword_74C36C->numObjectives != 0) {
        if (!dword_7A2820)
            dword_7A2820 = memAlloc((dword_74C36C->numObjectives * sizeof(ObjectiveState) + 15) & ~15, 1);
        memset(dword_7A2820, 0, dword_74C36C->numObjectives * sizeof(ObjectiveState));
        for (i = 0; i < dword_74C36C->numObjectives; i++)
            if (dword_74C36C->objectives[i].flags & 0x8000)
                dword_7A2820[i].unk0C = dword_74C36C->objectives[i].unk64;
    }
}

void sub_162200(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    state->done = 0;
    if (sub_234270((Action *)def->arg[1]))
        state->done = 1;
}

void sub_162250(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    state->done = 0;
    if (sub_234290(def->arg[0]))
        state->done = sub_2273C0(def->cancel) == 0;
}

void sub_1623E0(int i)
{
    if (dword_74C378 < 5)
        sub_1622C0(i);
}

void sub_1623F0(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p;
    for (p = 0; p < g_numPlayers; p++)
        if (g_players[p].prop->roomNum == def->arg[0])
            state->done = 1;
}

void sub_1627A0(int i)
{
    dword_7A2820[i].done = 1;
}

void sub_1627C0(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p;
    state->done = 0;
    for (p = 0; p < g_numPlayers; p++) {
        if (g_chrs[p].prop->roomNum == def->arg[0]) {
            state->done = 1;
            return;
        }
    }
}

void sub_162830(int i)
{
    ObjectiveState *state = &dword_7A2820[i];
    ChrDef *def = &dword_74C36C->objectives[i];
    state->done = 0;
    if (sub_2273C0(def->arg[0]))
        state->done = 1;
}

void sub_162870(int i)
{
    ObjectiveState *state = &dword_7A2820[i];
    ChrDef *def = &dword_74C36C->objectives[i];
    state->done = 0;
    if (sub_2273C0(def->arg[0]) && !sub_2273C0(def->arg[1]))
        state->done = 1;
}

void sub_1629A0(int i)
{
    ObjectiveState *state = &dword_7A2820[i];
    int p;
    if (sub_61D20(sub_66560())) {
        state->done = 0;
    } else {
        for (p = 0; p < g_numPlayers; p++)
            state->done = sub_2273C0(17) != 0;
    }
}

void sub_163780(int team)
{
    int i;
    for (i = g_numPlayers; i < g_numPlayers + dword_7A2958; i++)
        if (CHR_FLAGS(&g_chrs[i]) && g_chrs[i].def->team == team)
            sub_BD090(g_chrs[i].prop);
}

int sub_163810(void)
{
    return (dword_79094C != 4) + 7;
}

void sub_163830(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int flag = sub_25FA10(def->arg[0]);
    if (state->done == 1) {
        if (dword_78B2E0[flag].state != 1)
            state->done = 0;
    } else {
        state->done = dword_78B2E0[flag].state == 1;
    }
}

void sub_1638A0(int i)
{
    ObjectiveState *state = &dword_7A2820[i];
    if (dword_78B2E0[sub_25FA10(101)].state == 1 && sub_B0F60(sub_B2350('0001')))
        state->done = 1;
}

void sub_162170(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p;
    state->done = 0;
    for (p = 0; p < g_numPlayers; p++)
        if (typeMatches(def, PLAYER_TYPE(p)))
            state->done = 1;
}

void sub_1622B0(int i)
{
    if (dword_74C378 < 7)
        sub_162170(i);
}

void sub_1622C0(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p;
    for (p = 0; p < g_numPlayers; p++)
        if (typeMatches(def, PLAYER_TYPE(p)))
            state->done = 1;
}

void sub_162340(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p;
    if (sub_61D20(sub_66560())) {
        state->done = 0;
    } else {
        for (p = 0; p < g_numPlayers; p++)
            if (typeMatches(def, PLAYER_TYPE(p)))
                state->done = 1;
    }
}

void sub_162450(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int a;
    state->done = 0;
    for (a = 0; a < 20; a++)
        if (((1 << a) & def->alarms) && dword_7A2D80[a].active)
            state->done = 1;
}

void sub_162520(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int a;
    state->done = 0;
    for (a = 0; a < 20; a++)
        if (((1 << a) & def->alarms) && dword_7A2D80[a].triggered)
            state->done = 1;
}

void sub_1625F0(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int a, p;
    state->done = 0;
    for (a = 0; a < 20; a++)
        if (((1 << a) & def->alarms) && dword_7A2D80[a].active)
            state->done = 1;
    for (p = 0; p < g_numPlayers; p++)
        if (typeMatches(def, PLAYER_TYPE(p)))
            state->done = 1;
}

/* NONMATCHING: register choice, many forms tried; differential test: INCOMPLETE (instruction limit) */
void sub_162710(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    Door *door = sub_B2350(def->arg[0])->door;
    int p;
    if (state->done == 1) {
        if (!door || door->state != 1)
            state->done = 0;
    } else {
        for (p = 0; p < g_numPlayers; p++) {
            if (door && door->state == 1) {
                state->done = 1;
                break;
            }
            state->done = 0;
        }
    }
}

void sub_163440(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p;
    for (p = 0; p < g_numPlayers; p++)
        if (typeMatches(def, PLAYER_TYPE(p)) && dword_74C378 < def->cancel)
            state->done = 1;
}

void sub_1628D0(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p;
    if (sub_61D20(sub_66560())) {
        state->done = 0;
    } else {
        for (p = 0; p < g_numPlayers; p++) {
            int type = PLAYER_TYPE(p);
            if (sub_2273C0(8) || typeMatches(def, type))
                state->done = 1;
            else
                state->done = 0;
        }
    }
}

void sub_162A00(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p, a;
    state->done = 0;
    for (p = 0; p < g_numPlayers; p++)
        if (typeMatches(def, PLAYER_TYPE(p)))
            for (a = 0; a < 20; a++)
                if (((1 << a) & def->alarms) && dword_7A2D80[a].active)
                    state->done = 1;
}

void sub_162B50(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p, a;
    state->done = 0;
    for (p = 0; p < g_numPlayers; p++)
        if (typeMatches(def, PLAYER_TYPE(p)))
            for (a = 0; a < 20; a++)
                if (((1 << a) & def->alarms) && dword_7A2D80[a].triggered)
                    state->done = 1;
}

void sub_162CA0(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p, a;
    state->done = 0;
    for (p = 0; p < g_numPlayers; p++) {
        if (typeMatches(def, PLAYER_TYPE(p))) {
            state->done = 3;
            for (a = 0; a < 20; a++)
                if (((1 << a) & def->alarms) && dword_7A2D80[a].active)
                    state->done = 2;
        }
    }
}

void sub_162E00(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p, a;
    state->done = 0;
    for (p = 0; p < g_numPlayers; p++) {
        if (typeMatches(def, PLAYER_TYPE(p))) {
            state->done = 3;
            for (a = 0; a < 20; a++)
                if (((1 << a) & def->alarms) && dword_7A2D80[a].triggered)
                    state->done = 2;
        }
    }
}

void sub_162F60(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p, a;
    state->done = 0;
    for (p = 0; p < g_numPlayers; p++) {
        if (typeMatches(def, PLAYER_TYPE(p))) {
            state->done = 2;
            for (a = 0; a < 20; a++)
                if (((1 << a) & def->alarms) && dword_7A2D80[a].active)
                    state->done = 3;
        }
    }
}

void sub_1630C0(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p, a;
    state->done = 0;
    for (p = 0; p < g_numPlayers; p++) {
        if (typeMatches(def, PLAYER_TYPE(p))) {
            state->done = 2;
            for (a = 0; a < 20; a++)
                if (((1 << a) & def->alarms) && dword_7A2D80[a].triggered)
                    state->done = 3;
        }
    }
}

void sub_163220(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int a;
    state->done = 0;
    for (a = 0; a < 20; a++)
        if (((1 << a) & def->arg[0]) && dword_7A2D80[a].active)
            state->done = 3;
}

void sub_163300(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int p, a;
    state->done = 0;
    for (p = 0; p < g_numPlayers; p++) {
        if (PLAYER_TYPE(p) == def->cancel) {
            state->done = 1;
            for (a = 0; a < 20; a++)
                if (((1 << a) & def->arg[0]) && dword_7A2D80[a].active)
                    state->done = 0;
        }
    }
}

void sub_163590(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    Chr *chr = sub_277FE0();
    if (chr && typeMatches(def, g_pathNodes[chr->node].id))
        state->done = 1;
}

void sub_163600(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    Prop *prop = sub_15BA10(def->arg[1]);
    state->done = 0;
    if (prop && sub_9D4A0(pathGetNode(g_chrs->node)) != 38) {
        float dx, dz;
        dz = prop->pos.z - g_chrs->prop->pos.z;
        dx = prop->pos.x - g_chrs->prop->pos.x;
        if ((dx * dx) + (dz * dz) > def->arg[0] * def->arg[0]) {
            int list[20];
            int n;
            Chr *chr;
            if (def->arg[2] == 0)
                chr = prop->chr;
            else
                chr = g_chrs;
            n = sub_9D830(chr->node, list, 0, 20, 0, 0);
            def->node = sub_9A4C0(list[(int)(randomRange(0.0f, (float)(n - 1)) + 0.5f)]);
            state->done = 1;
        }
    }
}

/* prop of the first live non-player character with that team or id */
Prop *sub_163730(int id)
{
    int i;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (!(chr->flags24 & 8) && chr->def && chr->def->team == id)
            return chr->prop;
    }
    return 0;
}

void sub_1634D0(int i)
{
    ChrDef *def = &dword_74C36C->objectives[i];
    ObjectiveState *state = &dword_7A2820[i];
    int type0 = PLAYER_TYPE(0);
    int type1 = -1;
    if (g_numPlayers == 1) {
        Chr *chr = sub_277FE0();
        if (chr)
            type1 = g_pathNodes[chr->node].id;
    } else {
        type1 = PLAYER_TYPE(1);
    }
    if (typeMatches(def, type0) || typeMatches(def, type1))
        state->done = 1;
}
