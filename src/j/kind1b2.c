/* 0x242680 - 0x246C90: the tables of the props, and units: guns and other props that fire by themselves or carry a player */
#include "game.h"
#include "shots.h"
#include "j.h"
#include "actors.h"
#include "maths.h"
#include "level.h"
#include "rooms.h"
#include "effects.h"
#include "weapons.h"
#include "sound.h"
#include "../d/projectile.h"
#include "cpu.h"
#include "system.h"
#include "loadList.h"
#include "random.h"
#include "drawcalls.h"
#include "propcalls.h"
#include "chrcalls.h"
#include "worldcalls.h"
#include <math.h>
#include <string.h>
#include <stdio.h>



void sub_B6430(Prop *p);
void sub_B4470(Prop *p, Vec3 *out);
void sub_203350(Prop *prop);
void sub_E5E60(Prop *prop);
int  *sub_1B5660(WeaponDef *def, int mode);
int  sub_B4680(Prop *p, HeldGun *gun, int mode, int hand, Vec3 *out);
Projectile *sub_1B7680(Prop *prop, HeldGun *held, Gun *gun, int mode, Vec3 *a5, Vec3 *a6, Vec3 *a7, Vec3 *a8, Vec3 *a9, Vec3 *a10, int hand, Chr *chr, int level);
void sub_1B6FF0(HeldGun *held, int mode, Vec3 *pos, int looped);
void sub_389B0();                       /* does nothing */
void *sub_B3AC0(void), *sub_B3AF0(void);
void sub_B74C0(Prop *p, UnitSetup *setup);
float angleTurnInRange(float from, float to, float lo, float hi);
static void sub_246000(Prop *p);
static void sub_243B20(Prop *p);
typedef struct Pair { int index, unk4; } Pair;

extern int dword_75EAA8;                /* number of ModelInfo made */
extern void *dword_75EA98;
extern int   dword_75EA9C, dword_75EAA4;
extern Pair *dword_75EAA0;

void  sub_160880(Prop *p);

/* a model in the files prop_*.raw, 40 bytes; the places are counted from byte 8 of the file */
typedef struct PropRecord {
    int   model;                /* 0x00 index of word_78B860 */
    int   kind;
    char *tex0, *tex1;          /* 0x08 */
    int   unk10;                /* 0x10 -1 none */
    float unk14;                /* 0x14 */
    int   unk18;
    int   unk1C;
    int   flags;                /* 0x20 */
    int   created;              /* 0x24 index of dword_4FCA60 */
} PropRecord;
ASSERT_SIZE(PropRecord, 40);

extern PropHandler dword_4FCA60[];

/* pairs of rounds for each of 8 kinds of supply and each difficulty */
typedef struct Rounds { short first, second; } Rounds;
extern int dword_4D2CF0[8][3];


#define SECONDS() ((1.0f / dword_4E8CEC) * dword_4E794C)
#define DEGREES(x) ((x) * 57.295776f)
#define TO_FLOAT(x) ((float)(x))
#define SUM_SQ(x, y) ((x) * (x) + (y) * (y))
#define LENGTH(x, y) TO_FLOAT(sqrt(SUM_SQ(x, y)))
#define RADIANS(x) ((x) * 0.017453292f)
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define FX_FLAGS() (sub_1CDAE0() != 1 ? 0x80000 : 0)

static __forceinline void unitSound(int id, Vec3 *pos)
{
    SoundRequest s;
    sub_45390(&s);
    s.hasPos = 1;
    s.id = id;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
}

/* attachment point: part in the high half, number in the low one */
static __forceinline Vec3 *modelGetPoint(ObjModel *model, int n)
{
    return &((RoomMesh *)model + ((n >> 16) - model->numParts))->points[n & 0xFFFF].pos;
}

static __forceinline RoomMesh *modelGetPart(ObjModel *model, int i)
{
    return (RoomMesh *)model + (i - model->numParts);
}

static __forceinline int isEnemy(Unit *d, Chr *c)
{
    if (byte_7DE455 == 10) {
        if (d->team != c->def->team)
            return 1;
    } else {
        if (!d->team || d->team != c->team)
            return 1;
    }
    return 0;
}

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline float wrapDegrees(float x)
{
    return (x - (TO_FLOAT(floor((x - -180.0f) * (1.0f / 360.0f))) * 360.0f));
}

void sub_242680(void)
{
    dword_75EA9C = 0;
    dword_75EAA4 = 0;
    memset(dword_75EA98, 0, 0x7500);
    memset(dword_75EAA0, 0, 0x50);
}

void sub_2426B0(void)
{
    if (!dword_6B7AA8) {
        dword_75EA98 = 0;
        dword_75EAA0 = 0;
    }
}

void sub_2426D0(Prop *p)
{
    Pair *d = &dword_75EAA0[dword_75EAA4];
    p->unit = (Unit *)d;
    memset(d, 0, sizeof(Pair));
    d->index = dword_75EAA4;
    dword_75EAA4++;
}

/* loads one of the 40-byte record files */
int *sub_242700(char *name, int i)
{
    int *result = 0;
    dword_78B7A0[i] = sub_62F50(name, 1, &dword_78B740[i]);
    if (dword_78B7A0[i] && dword_78B740[i] > 0) {
        sub_389B0(name, 0);
        dword_78B850++;
        result = &dword_78B7A0[i]->unk4;
        dword_78B800[i] = (dword_78B740[i] - *result + 8) / 40u;
    }
    return result;
}

/* loads the tables of the props of this level and makes a ModelInfo of each record.
   NONMATCHING: the pointer to the records starts in another register, 7 instructions in front of the last loop; all else is the same.
   difftest INCOMPLETE (seeds 1, 77, 5303; it needs the files) */
int sub_242780(void)
{
    char name[256];
    int all, i, j, count;
    PropRecord *rec;
    if (sub_65250() || dword_79094C == 100 || (g_gameFlags & 0x40) || (byte_7DE455 == 10 && dword_79094C == 56))
        all = 1;
    else
        all = 0;
    memset(word_78B860, 0xFF, 5024);
    if (all) {
        dword_78B7A0[0] = sub_62F50("host0:prop/table/prop_all_xbas.raw", 1, &dword_78B740[0]);
        if (dword_78B7A0[0] && dword_78B740[0] > 0) {
            sub_389B0("host0:prop/table/prop_all_xbas.raw", 0);
            dword_78B850++;
        } else {
            sub_235E0();
        }
        dword_78B800[0] = (dword_78B740[0] - dword_78B7A0[0]->unk4 + 8) / 40u;
        if (!dword_78B850)
            sub_235E0();
    } else {
        dword_78B7A0[0] = sub_62F50("host0:prop/table/prop_generic_xbas.raw", 1, &dword_78B740[0]);
        if (dword_78B7A0[0] && dword_78B740[0] > 0) {
            sub_389B0("host0:prop/table/prop_generic_xbas.raw", 0);
            dword_78B850++;
        } else {
            sub_235E0();
        }
        dword_78B800[0] = (dword_78B740[0] - dword_78B7A0[0]->unk4 + 8) / 40u;
        if (!dword_78B850)
            sub_235E0();
        if (sub_1CEB00(dword_79094C))
            sprintf(name, "host0:prop/table/prop_lv%d_xbas.raw", sub_257A40(dword_79094C));
        else
            sprintf(name, "host0:prop/table/prop_lv%d_xbas.raw", dword_79094C);
        sub_242700(name, 1);
        if (sub_1CEB00(dword_79094C))
            sprintf(name, "host0:prop/table/prop_c_lv%d_xbas.raw", sub_257A40(dword_79094C));
        else
            sprintf(name, "host0:prop/table/prop_c_lv%d_xbas.raw", dword_79094C);
        sub_242700(name, 2);
    }
    count = 0;
    for (i = 0; i < dword_78B850; i++)
        count += dword_78B800[i];
    dword_791D4C = memAlloc((count * sizeof(ModelInfo) + 15) & ~15, 1);
    for (i = 0; i < dword_78B850; i++) {
        rec = (PropRecord *)((char *)dword_78B7A0[i] + dword_78B7A0[i]->unk4 + 8);
        for (j = 0; j < dword_78B800[i]; j++) {
            rec[j].tex1 += (int)dword_78B7A0[i] + 8;
            rec[j].tex0 += (int)dword_78B7A0[i] + 8;
            if (rec[j].unk10 >= 0)
                rec[j].unk10 = rec[j].unk10 + (int)dword_78B7A0[i] + 8;
            else
                rec[j].unk10 = 0;
            rec[j].created = (int)dword_4FCA60[rec[j].created];
            word_78B860[rec[j].model] = dword_75EAA8;
            dword_791D4C[dword_75EAA8].kind = rec[j].kind;
            dword_791D4C[dword_75EAA8].header = 0;
            dword_791D4C[dword_75EAA8].header2 = 0;
            S32(&dword_791D4C[dword_75EAA8], 0x0C) = (int)rec[j].tex0;
            dword_791D4C[dword_75EAA8].tex0 = rec[j].tex1;
            dword_791D4C[dword_75EAA8].tex1 = (char *)rec[j].unk10;
            F32(&dword_791D4C[dword_75EAA8], 0x18) = rec[j].unk14 * rec[j].unk14;
            dword_791D4C[dword_75EAA8].unk1C = rec[j].unk18;
            dword_791D4C[dword_75EAA8].unk20 = 0;
            dword_791D4C[dword_75EAA8].unk24 = rec[j].unk1C;
            dword_791D4C[dword_75EAA8].flags = rec[j].flags;
            dword_791D4C[dword_75EAA8].created = (PropHandler)rec[j].created;
            dword_75EAA8++;
        }
    }
    return dword_78B850;
}

int sub_242BA0(void)
{
    memset(dword_78B740, 0, 0x50);
    memset(dword_78B7A0, 0, 0x50);
    dword_75EAA8 = 0;
    memset(dword_78B800, 0, 0x50);
    dword_78B850 = 0;
    dword_75EA98 = memAlloc(0x7500, 1);
    dword_75EAA0 = memAlloc(0x50, 1);
    return sub_242780();
}

/* the kind of a unit, by its number */
UnitDef *sub_242C00(int i)
{
    if (i >= 0 && i < 30)
        return &unk_519758[i];
    return 0;
}

void sub_242C20(Prop *p, Vec3 *out)
{
    UnitDef *def = sub_242C00(p->unit->type);
    Vec3 v;
    Mtx m;
    int part = def->unk24 > 0 ? def->unk24 : def->unk20;
    sub_A14B0(&m, p, 0, 0);
    v.x = ((Mtx *)p->obj->mtx)[part].m[2][0];
    v.y = ((Mtx *)p->obj->mtx)[part].m[2][1];
    v.z = ((Mtx *)p->obj->mtx)[part].m[2][2];
    matTransformPoint(&m, &v);
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
}

/* place of the muzzle(?) of a unit, relative to its model */
void sub_242CE0(Prop *p, Vec3 *out)
{
    Unit *u = p->unit;
    UnitDef *def;
    float m[16], r[16];
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    if (u->flags & 0x40) {
        sub_B4470(p, out);
        return;
    }
    def = sub_242C00(u->type);
    if (def->unk1C >= 0) {
        out->x = modelGetPoint(p->obj->model, def->unk1C)->x;
        out->y = modelGetPoint(p->obj->model, def->unk1C)->y;
        out->z = modelGetPoint(p->obj->model, def->unk1C)->z;
    }
    if (u->type == 9) {
        Vec3 *c = modelGetPoint(p->obj->model, 0);
        sub_1534E0(m, c->x, c->y, c->z, u->unk24 * 0.017453292f);
        sub_153550(r, 0.0f - c->x, 0.0f - c->y, 0.0f - c->z);
        sub_153650(m, r);
        matTransformPoint(m, out);
    }
}

void sub_242E60(Prop *p, Vec3 *out)
{
    Vec3 v;
    float m[16];
    sub_242CE0(p, &v);
    sub_A14B0((Mtx *)m, p, 1, 0);
    matTransformPoint(m, &v);
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
}

int sub_242EC0(Prop *p)
{
    return p->unit->state == 1;
}

int sub_242EE0(Prop *p)
{
    Unit *d = p->unit;
    UnitDef *def = sub_242C00(d->type);
    return (def->unk90 & p->obj->shownParts) || d->state == 9 || d->state == 12;
}

void sub_242F30(Prop *p)
{
    Unit *d = p->unit;
    sub_160880(p);
    sub_B3B00(d->gun);
    sub_B3AD0(d);
    dword_732D44--;
}

static __forceinline void partsHide(Prop *p, int parts)
{
    p->obj->shownParts &= ~parts;
}

static __forceinline void partsShow(Prop *p, int parts)
{
    p->obj->shownParts |= parts;
}

/* somebody takes the unit over */
void sub_242F60(Unit *u, Prop *holder)
{
    UnitDef *def = sub_242C00(u->type);
    if (holder != u->holder) {
        if (!(u->flags & 0x20000))
            unitSound(3064, &u->prop->pos);
        u->unkAC = 0.0f;
        u->holder = holder;
        u->state = u->state == 10 ? 11 : 3;
        u->prop->flags |= 0x10;
        partsHide(u->prop, def->unk7C);
        partsShow(u->prop, def->unk80);
    }
}

int sub_243040(Prop *p)
{
    switch (p->unit->type) {
    case 7:
    case 9:
        return 0;
    }
    return 1;
}

int sub_243060(void)
{
    return dword_79094C != 4 ? 3066 : -1;
}

/* turn a part round one of the model's attachment points, to the heading of the unit */
static void sub_243080(int point, int part, Prop *p, float *m)
{
    Vec3 *at = modelGetPoint(p->obj->model, point);
    sub_1534E0(p->obj->mtx + part * 16, at->x, at->y, at->z, RADIANS(p->unit->unk24));
    sub_153550(m, 0.0f - at->x, 0.0f - at->y, 0.0f - at->z);
    sub_153650(p->obj->mtx + part * 16, m);
}

/* a unit is hit that explodes when it is destroyed */
void sub_243130(Damage *hit)
{
    Prop *p = hit->target;
    Unit *u = p->unit;
    UnitDef *def = sub_242C00(u->type);
    RayHit ray;
    Vec3 pos, up;
    Fx *fx;
    int i;
    rayHitGet(&ray);
    p->unk210 = hit->attacker;
    if (def->unk24 >= 0 && ray.part == def->unk24)
        p->health = 0.0f;
    else
        p->health = p->health - hit->amount;
    if (p->health <= 0.0f && u->state != 9) {
        sub_242E60(p, &pos);
        unitSound(3065, &pos);
        fx = sub_100260(0, 20, FX_FLAGS(), &pos, 0, 0);
        fxSetBrightness(fx, 1.0f);
        for (i = 0; i < 14; i++) {
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            if (i > 8)
                fx = sub_100AA0(0, 54, FX_FLAGS(), &pos, &up, 0);
            else
                fx = sub_100AA0(0, 53, FX_FLAGS(), &pos, &up, 0);
            fxSetBrightness(fx, randomFloat() + 0.5f);
        }
        p->obj->shownParts &= ~(def->unk7C | def->unk80 | def->unk84 | def->unk8C);
        p->obj->shownParts |= def->unk88 | def->unk90;
        sub_1129B0(p);
        u->state = 9;
        p->health = 0.0f;
        sub_9E720(p, 0);
    }
}

void sub_243370(Damage *hit)
{
    Prop *p = hit->target;
    Unit *u = p->unit;
    UnitDef *def = sub_242C00(u->type);
    RayHit ray;
    p->unk210 = hit->weapon;
    if (p->maxHealth > 0.0f)
        p->health -= hit->amount;
    rayHitGet(&ray);
    if (def->unk24 >= 0 && S32(&ray, 4) == def->unk24) {
        p->obj->shownParts &= ~(def->unk80 | def->unk8C | def->unk7C);
        p->obj->shownParts |= def->unk90;
        if (u->state != 1)
            u->state = 4;
    } else if (p->maxHealth > 0.0f && p->health <= 0.0f && (p->obj->shownParts & def->unk84)) {
        Vec3 pos;
        Unit *unit = p->unit;
        void (*broken)(Prop *) = def->onBreak;
        if (broken)
            broken(p);
        sub_242E60(p, &pos);
        sub_EFBD0(1, hit->type, &pos, hit->direction, hit->weapon, p, 0.0f, 1);
        p->obj->shownParts &= ~(def->unk80 | def->unk8C | def->unk7C | def->unk84);
        p->obj->shownParts |= def->unk90 | def->unk88;
        unit->state = 9;
        sub_1129B0(p);
        p->health = 0.0f;
        sub_9E720(p, 0);
    }
}

void sub_243510(Prop *p, int barrel, Vec3 *out)
{
    Unit *u = p->unit;
    if (u->flags & 4) {
        UnitDef *def = sub_242C00(u->type);
        if (def->barrels[barrel].end >= 0) {
            out->x = modelGetPoint(p->obj->model, def->barrels[barrel].end)->x;
            out->y = modelGetPoint(p->obj->model, def->barrels[barrel].end)->y;
            out->z = modelGetPoint(p->obj->model, def->barrels[barrel].end)->z;
            return;
        }
    }
    sub_242CE0(p, out);
}

void sub_2435F0(Prop *p, Vec3 *out)
{
    Unit *u = p->unit;
    if (u->flags & 0x40) {
        sub_B3CF0(p, u->barrel, 0, out);
        return;
    }
    if (u->flags & 4) {
        UnitDef *def = sub_242C00(u->type);
        if (def->barrels[u->barrel].point >= 0) {
            out->x = modelGetPoint(p->obj->model, def->barrels[u->barrel].point)->x;
            out->y = modelGetPoint(p->obj->model, def->barrels[u->barrel].point)->y;
            out->z = modelGetPoint(p->obj->model, def->barrels[u->barrel].point)->z;
            return;
        }
    }
    sub_242CE0(p, out);
}

/* where somebody stands who uses the unit and looks along the heading */
void sub_243700(Prop *p, float heading, Vec3 *out)
{
    Unit *u = p->unit;
    int ground = 0;
    TypeDef *def;
    Vec3 back, v, muzzle;
    float m[16];
    sub_242CE0(p, &muzzle);
    back.x = 0.0f;
    back.y = muzzle.y;
    back.z = 1.4f;
    if (u->flags & 0x40) {
        def = propGetTypeDef(p);
        if (F32(def, 0x34) != -3.4028235e38f && (def->unkAC & 2)) {
            back.z = F32(def, 0x34);
            ground = 1;
        } else if (S32(def, 0x30) >= 0) {
            back.x = 0.0f - modelGetPoint(p->obj->model, S32(def, 0x30))->x;
            back.y = 0.0f - modelGetPoint(p->obj->model, S32(def, 0x30))->y;
            back.z = 0.0f - modelGetPoint(p->obj->model, S32(def, 0x30))->z;
            if (def->unk38 < 0)
                back.y = muzzle.y;
        } else {
            ground = 1;
        }
    }
    sub_153440(m, RADIANS(heading));
    matRotateVec(m, &back);
    v.x = muzzle.x;
    v.y = muzzle.y;
    v.z = muzzle.z;
    sub_153440(m, RADIANS(p->heading));
    matRotateVec(m, &v);
    v.x += p->pos.x;
    v.y += p->pos.y;
    v.z += p->pos.z;
    out->x = v.x - back.x;
    out->y = v.y - back.y;
    out->z = v.z - back.z;
    if (ground)
        out->y = p->unk218;
}

/* heading from a point to the muzzle, 0 to 360 degrees shifted by 180 */
float sub_243920(Prop *p, Vec3 *from)
{
    Vec3 v;
    Mtx m;
    float a;
    sub_242CE0(p, &v);
    sub_153440(&m, p->heading * 0.017453292f);
    matRotateVec(&m, &v);
    v.x += p->pos.x;
    v.y += p->pos.y;
    v.z += p->pos.z;
    a = (float)atan2(v.x - from->x, v.z - from->z) * 57.295776f;
    return a - (float)floor((a - -180.0f) * (1.0f / 360.0f)) * 360.0f;
}

void sub_2439D0(Prop *p, Vec3 *out)
{
    Unit *u = p->unit;
    UnitDef *def;
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    if (u->flags & 0x40) {
        sub_B4470(p, out);
        return;
    }
    def = sub_242C00(u->type);
    if (def->unk1C >= 0) {
        out->x = modelGetPoint(p->obj->model, def->unk1C)->x;
        out->y = modelGetPoint(p->obj->model, def->unk1C)->y;
        out->z = modelGetPoint(p->obj->model, def->unk1C)->z;
    }
}

void sub_243AB0(Unit *u)
{
    switch (u->prop->unit->type) {
    case 7:
    case 9:
        return;
    }
    if (u->state != 9 && u->state != 8)
        u->state = 1;
}

void sub_243AE0(Unit *u)
{
    switch (u->prop->unit->type) {
    case 7:
    case 9:
        return;
    }
    if (u->state != 9 && u->state != 8) {
        if (u->flags & 0x40)
            u->state = 5;
        else
            u->state = 4;
    }
}

static __forceinline int propIsBroken(Prop *p)
{
    if (p->health <= 0.0f)
        return 1;
    return 0;
}

/* the matrices of the parts of a unit that is no seat */
static void sub_243B20(Prop *p)
{
    Unit *u = p->unit;
    UnitDef *def = sub_242C00(u->type);
    int moving = def->unk7C | def->unk80 | def->unk84 | def->unk88 | def->unk8C | def->unk90;
    int i, j, part, mask, broken;
    Vec3 centre, end;
    Vec3 *at;
    float t[16], m[16];
    sub_2439D0(p, &centre);
    sub_151790(m, centre.x, centre.y, centre.z, RADIANS(u->unk1C), RADIANS(u->unk24), RADIANS(u->unk2C));
    sub_153550(t, 0.0f - centre.x, 0.0f - centre.y, 0.0f - centre.z);
    sub_153650(m, t);
    sub_153200(p->obj->mtx, p->obj->model->numMatrices);
    for (i = 1; i < p->obj->model->numMatrices; i++) {
        mask = modelGetPart(p->obj->model, i)->parts;
        if (mask && !(mask & p->obj->shownParts))
            goto next;
        if (S32(def, 0x30)) {
            for (j = 0; j < S32(def, 0x30); j++) {
                if (S32(def, 0x34 + j * 12) == i) {
                    u->unk198[j] *= MAX(1.0f - F32(def, 8) * dword_4E794C, 0.0f);
                    if (def->barrels[j].end >= 0) {
                        sub_243510(p, j, &end);
                        sub_151790(t, end.x, end.y, end.z, 0.0f, 0.0f, RADIANS(u->unkB8));
                        matMul(p->obj->mtx + i * 16, t, m);
                        sub_153550(t, 0.0f - end.x, 0.0f - end.y, u->unk198[j] - end.z);
                        sub_153650(p->obj->mtx + i * 16, t);
                    } else {
                        sub_1531D0(p->obj->mtx + i * 16, m);
                    }
                    goto next;
                }
            }
        }
        if (i == def->unk20 || i == def->unk24 || (mask & moving))
            sub_1531D0(p->obj->mtx + i * 16, m);
        else
            sub_153240(p->obj->mtx + i * 16);
    next:;
    }
    switch (u->type) {
    case 7:
        at = modelGetPoint(p->obj->model, 2);
        sub_1534E0(p->obj->mtx + 16, at->x, at->y, at->z, RADIANS(u->unk24));
        sub_153550(t, 0.0f - at->x, 0.0f - at->y, 0.0f - at->z);
        sub_153650(p->obj->mtx + 16, t);
        break;
    case 11:
    case 12:
        at = modelGetPoint(p->obj->model, 0);
        sub_1534E0(p->obj->mtx + 16, at->x, at->y, at->z, RADIANS(u->unk24));
        sub_153550(t, 0.0f - at->x, 0.0f - at->y, 0.0f - at->z);
        sub_153650(p->obj->mtx + 16, t);
        break;
    case 9:
        at = modelGetPoint(p->obj->model, 0);
        sub_1534E0(p->obj->mtx + 16, at->x, at->y, at->z, RADIANS(u->unk24));
        sub_153550(t, 0.0f - at->x, 0.0f - at->y, 0.0f - at->z);
        sub_153650(p->obj->mtx + 16, t);
        sub_151790(m, centre.x, centre.y, centre.z, RADIANS(u->unk1C), 0.0f, RADIANS(u->unk2C));
        sub_153550(t, 0.0f - centre.x, 0.0f - centre.y, 0.0f - centre.z);
        sub_153650(m, t);
        matMul(p->obj->mtx + def->unk20 * 16, m, p->obj->mtx + 16);
        break;
    case 18:
        sub_243080(0, 1, p, t);
        break;
    case 19:
        sub_243080(0, 1, p, t);
        break;
    case 20:
        sub_243080(3, 1, p, t);
        break;
    case 25:
        part = -1;
        switch (u->gun->weapon) {
        case 42:
            part = 10;
            break;
        case 4: case 11: case 16: case 38: case 52: case 58: case 64:
            part = 11;
            break;
        }
        sub_1531D0(p->obj->mtx + 4 * 16, m);
        if (part > -1)
            sub_1531D0(p->obj->mtx + part * 16, m);
        break;
    case 24:
        part = -1;
        switch (u->gun->weapon) {
        case 42:
            if (p->health > 0.0f)
                part = 11;
            else
                part = 15;
            break;
        case 4: case 11: case 16: case 38: case 52: case 58: case 64:
            part = 12;
            if (!(p->health > 0.0f))
                part = 16;
            break;
        }
        sub_1531D0(p->obj->mtx + 5 * 16, m);
        if (part > -1)
            sub_1531D0(p->obj->mtx + part * 16, m);
        break;
    case 27:
        part = 0;
        broken = propIsBroken(p);
        switch (u->gun->weapon) {
        case 42:
            part = broken ? 17 : 7;
            break;
        case 4: case 11: case 16: case 38: case 52: case 58: case 64:
            part = broken ? 18 : 13;
            break;
        }
        sub_1531D0(p->obj->mtx + part * 16, m);
        sub_1531D0(p->obj->mtx + 4 * 16, m);
        break;
    case 29:
        sub_243080(0, 1, p, t);
        break;
    case 28:
        part = 0;
        broken = propIsBroken(p);
        switch (u->gun->weapon) {
        case 42:
            part = broken ? 17 : 7;
            break;
        case 4: case 11: case 16: case 38: case 52: case 58: case 64:
            part = broken ? 18 : 8;
            break;
        }
        sub_1531D0(p->obj->mtx + part * 16, m);
        sub_1531D0(p->obj->mtx + 19 * 16, m);
        sub_243080(5 << 16, 4, p, t);
        break;
    case 23:
        sub_243080(0, 1, p, t);
        break;
    case 22:
        sub_243080(0, 1, p, t);
        break;
    }
}

/* a point of the unit's model, turned as the unit is, relative to the prop */
void sub_244440(Prop *p, Vec3 *in, Vec3 *out)
{
    Unit *u = p->unit;
    Vec3 v, muzzle, centre;
    float turn[16], m[16];
    sub_2439D0(p, &centre);
    v.x = in->x - centre.x;
    v.y = in->y - centre.y;
    v.z = in->z - centre.z;
    matFromEuler(turn, RADIANS(u->unk1C), RADIANS(u->unk24), RADIANS(u->unk2C));
    matRotateVec(turn, &v);
    sub_A14B0((Mtx *)turn, p, 0, 0);
    matRotateVec(turn, &v);
    sub_242CE0(p, &muzzle);
    sub_A14B0((Mtx *)m, p, 1, 0);
    matTransformPoint(m, &muzzle);
    out->x = muzzle.x + v.x;
    out->y = muzzle.y + v.y;
    out->z = muzzle.z + v.z;
}

/* handler 3: the matrices of the parts */
void sub_244580(Prop *p, void *unused)
{
    if (!(p->flags & 0x100)) {
        if (p->unit->flags & 0x40)
            sub_B4F90(p);
        else
            sub_243B20(p);
        FIELD(int, p, 0x18) |= 8;
        p->flags |= 0x200000;
    }
}

/* where a unit's second point is in the world */
void sub_2445C0(Prop *p, Vec3 *out)
{
    UnitDef *def = sub_242C00(p->unit->type);
    Vec3 v;
    if (def->unk28 >= 0) {
        v.x = modelGetPoint(p->obj->model, def->unk28)->x;
        v.y = modelGetPoint(p->obj->model, def->unk28)->y;
        v.z = modelGetPoint(p->obj->model, def->unk28)->z;
        sub_244440(p, &v, out);
    } else
        sub_242E60(p, out);
}

void sub_2446F0(Prop *p, Vec3 *out)
{
    Vec3 v;
    sub_2435F0(p, &v);
    sub_244440(p, &v, out);
}

/* a unit gets its values from the level */
void sub_244720(Prop *p, UnitSetup *setup)
{
    Unit *u = p->unit;
    UnitDef *def = sub_242C00(u->type);
    Vec3 v, at;
    float m[16];
    void (*made)(Prop *);
    u->setup = setup;
    u->holder = g_players->prop;
    u->nearest = setup->nearest;
    u->reach = setup->reach;
    if (byte_7DE455 == 3 && byte_7DE402 <= 0)
        u->unk1B4 = 0;
    else
        u->unk1B4 = (Prop *(*)(Prop *))setup->unk58;
    if (S32(def, 0x18) >= 0) {
        matFromEuler(m, RADIANS(p->unk0C0), RADIANS(p->heading), RADIANS(p->unk0C8));
        v.x = modelGetPoint(p->obj->model, S32(def, 0x18))->x;
        v.y = modelGetPoint(p->obj->model, S32(def, 0x18))->y;
        v.z = modelGetPoint(p->obj->model, S32(def, 0x18))->z;
        matRotateVec(m, &v);
        p->pos.x -= v.x;
        p->pos.y -= v.y;
        p->pos.z -= v.z;
    }
    if (u->flags & 4) {
        sub_2435F0(p, &at);
        sub_244440(p, &at, &v);
        u->room = sub_C3C50(&v, 0.1f, 0.1f);
        if (!u->room) {
            v.x = p->centre.x + p->pos.x;
            v.y = p->centre.y + p->pos.y;
            v.z = p->centre.z + p->pos.z;
            u->room = sub_C3C50(&v, 0.1f, 0.1f);
        }
        if (u->gun) {
            if (setup->weapon != -1)
                u->gun->weapon = setup->weapon;
            else
                u->gun->weapon = S32(def, 0);
        }
    } else {
        sub_2445C0(p, &at);
        u->room = sub_C3C50(&at, 0.1f, 0.1f);
    }
    if (setup->yaw >= setup->minYaw && setup->yaw <= setup->maxYaw)
        u->unk1C = setup->yaw;
    if (setup->pitch >= setup->minPitch && setup->pitch <= setup->maxPitch)
        u->unk24 = setup->pitch;
    S32(u, 0x20) = S32(u, 0x1C);
    S32(u, 0x28) = S32(u, 0x24);
    p->obj->shownParts = 0;
    p->obj->shownParts |= S32(def, 0x14) | def->unk84 | def->unk8C;
    if (setup->health >= 0.0f)
        p->maxHealth = setup->health;
    else
        p->maxHealth = FIELD(float, def, 0x94 + byte_7DE457 * 4);
    p->health = p->maxHealth;
    p->unk1DC = F32(def, 0xA0);
    switch (u->type) {
    case 0: case 1: case 3: case 4: case 5: case 11: case 12: case 13: case 14: case 15: case 16: case 18: case 20: case 21: case 22:
    case 24: case 25: case 27: case 28:
        sub_9E650(p);
        sub_9E720(p, sub_243370);
        break;
    case 6: case 7: case 10: case 17: case 19: case 23: case 26: case 29:
        sub_9E650(p);
        sub_9E720(p, sub_243130);
        break;
    case 8:
        sub_9E720(p, sub_243130);
        break;
    case 9:
        sub_9E720(p, 0);
        sub_A5CE0(p, 10, sub_E5E60);
        sub_A5CE0(p, 3, sub_203350);
        break;
    }
    made = def->onBreak;
    if (made)
        made(p);
}

/* does the unit see the target: distance, angles and, when look is set, a free line; flags are added for sub_88C60.
   Guesses, all of them brackets that leave no instruction: TO_FLOAT at floor and at both atan2, the length by SUM_SQ and LENGTH as in ladder.c, and in
   wrapDegrees the pairs round the product and round the returned value (the last as in walker53.c). The original shows only HOW MANY such steps stand in
   front of 0x244D6C, where the 360 of the loops is loaded, not where they stand: with a plain sum of squares under TO_FLOAT(sqrt()) that load comes one
   instruction too late, with the two squares in brackets add esp comes too early; ROOT with the squares in brackets gives the same bytes as this */
int sub_244B20(Prop *p, Prop *target, int look, int flags)
{
    Unit *u = p->unit;
    Vec3 way, from;
    float dist, a, pitch, yaw, toPitch, toYaw;
    if (sub_242EE0(p))
        return 0;
    if (u->flags & 0x40) {
        sub_2446F0(p, &from);
    } else {
        sub_2445C0(p, &from);
    }
    if (target->kind == 8) {
        Chr *chr = target->chr;
        way.x = chr->neckPos.x - from.x;
        way.y = chr->neckPos.y - from.y;
        way.z = chr->neckPos.z - from.z;
        if (U8(chr, 0xC6C) & 0x10)
            return 0;
    } else {
        way.x = target->centre.x + target->pos.x;
        way.y = target->centre.y + target->pos.y;
        way.z = target->centre.z + target->pos.z;
        way.x -= from.x;
        way.y -= from.y;
        way.z -= from.z;
    }
    dist = way.z * way.z + way.x * way.x;
    if ((u->reach == 0.0f || u->reach * u->reach >= dist) && dist >= u->nearest * u->nearest) {
        pitch = wrapDegrees(p->unk0C0 + u->unk1C);
        yaw = wrapDegrees(p->heading + u->unk24);
        toPitch = wrapDegrees(-DEGREES(TO_FLOAT(atan2(way.y, LENGTH(way.x, way.z)))));
        toYaw = wrapDegrees(DEGREES(TO_FLOAT(atan2(way.x, way.z))));
        a = yaw - toYaw;
        while (a <= -180.0f)
            a += 360.0f;
        while (a > 180.0f)
            a -= 360.0f;
        if (u->unkC8 > absf(a) && u->unkCC > absf(mathAngleDiffDeg(toPitch, pitch))) {
            int own = p->flags;
            Prop *hit;
            if (!look)
                return 1;
            p->flags &= ~0x60;
            hit = sub_88C60(u->room, &from, &way, 0, 0, 0, 0, flags | 0x2111070, 1, 0);
            p->flags = own;
            return hit == target;
        }
    }
    return 0;
}

/* is an enemy near; checked by each unit every fourth tick */
int sub_244E90(Prop *p)
{
    Unit *d = p->unit;
    int i;
    if ((d->flags & 0x200) && !(((p->unk088 - 2) ^ dword_7DE318) & 3)) {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *c = dword_7A3580[i];
            Prop *target;
            if (!c)
                continue;
            target = c->prop;
            if (!(c->flags24 & 8)) {
                if (isEnemy(d, c) && sub_244B20(p, target, 0, 0))
                    return 1;
            }
        }
    }
    return 0;
}

#define VCOPY(d, s) ((d).x = (s).x, (d).y = (s).y, (d).z = (s).z)

/* -1 to 1; not the one of randomSigned.h: doubled before 1 is taken off, sub_244F30 does not match with that */
static __forceinline float randomSigned(void)
{
    return (((syncRand() * 2.3283064e-10f) * 2.0f) - 1.0f);
}

static __forceinline Emitter *propEmitter(Prop *p, int i)
{
    if (i < p->numEmitters)
        return p->emitters[i];
    return dword_7AD288;
}

/* a unit fires its gun; mode as in sub_1B5660, burst: 0 or 1 which of the two pauses counts */
int sub_244F30(Prop *p, HeldGun *gun, int mode, int burst, int hand, Chr *chr)
{
    Unit *u = p->unit;
    WeaponDef *weapon = &off_4F9BAC[gun->weapon];
    WeaponMode *how = (WeaponMode *)sub_1B5660(weapon, mode);
    Projectile *shot = 0;
    UnitDef *def = 0;
    int part = 0;
    int shots = how->unk08;
    int clip, i;
    float turn[16], m[16];
    Vec3 dir, start, from, from2, dir2, dir3, at, ear;
    if (u->flags & 0x40) {
        TypeDef *type = getTypeDef(u->type);
        if (type->unkAC & 1)
            shots = type->numParts;
    }
    clip = weapon->clipSize;
    if (!clip)
        clip = 1;
    gun->ammo[weapon->ammo] = clip;
    if (!dword_4E7944 || (u->flags & 2))
        return 0;
    if ((u->flags & 1) && (u->state == 9 || u->state == 1))
        return 0;
    if (!(p->flags & 0x200000))
        return 0;
    i = !mode ? gun->unkF0 : gun->unkF4;
    if (!(u->flags & 0x40))
        def = sub_242C00(u->type);
    switch (burst) {
    case 0:
        if (i < (int)(dword_4E8CEC * how->interval))
            return 0;
        break;
    case 1:
        if (i < (int)(dword_4E8CEC * how->burstInterval))
            return 0;
        break;
    }
    gun->heat += SECONDS();
    if (weapon->unk0C & 0x200) {
        if (gun->weapon == 53)
            gun->charge += SECONDS() * (1.0f / 6.0f);
        else
            gun->charge += SECONDS() * (1.0f / 3.0f);
        if (gun->charge > 2.0f)
            gun->charge = 0.0f;
        if (gun->charge < 1.0f)
            return 0;
    }
    for (i = 0; i < shots; i++) {
        if (u->flags & 0x40) {
            if (!sub_B4680(p, gun, mode, hand, &at))
                return 0;
        } else {
            at.x = modelGetPoint(p->obj->model, def->barrels[u->barrel].point)->x;
            at.y = modelGetPoint(p->obj->model, def->barrels[u->barrel].point)->y;
            at.z = modelGetPoint(p->obj->model, def->barrels[u->barrel].point)->z;
            S32(u, 0x198 + u->barrel * 4) = S32(def, 4);
            if (S32(def, 0x34 + u->barrel * 12) >= 0)
                part = S32(def, 0x34 + u->barrel * 12);
            u->barrel++;
            if (u->barrel >= S32(def, 0x30))
                u->barrel = 0;
        }
        gun->unkF0 = 0;
        if (mode == 1 || !(weapon->unk0C & 0x400))
            gun->unkF4 = 0;
        if (u->flags & 0x40) {
            sub_B6140(p, u->barrel, mode, &gun->muzzle, &dir);
            gun->muzzle.x += dir.x * 0.05f;
            gun->muzzle.y += dir.y * 0.05f;
            gun->muzzle.z += dir.z * 0.05f;
            dir.x += randomSigned() * F32(u, 0xB4);
            dir.y += randomSigned() * F32(u, 0xB4);
            dir.z += randomSigned() * F32(u, 0xB4);
            VCOPY(start, gun->muzzle);
            VCOPY(from, gun->muzzle);
            VCOPY(from2, gun->muzzle);
        } else {
            if (u->flags & 1) {
                Vec3 side, up;
                float right, high, along;
                sub_2446F0(p, &gun->muzzle);
                sub_2445C0(p, &start);
                sub_242C20(p, &dir);
                right = randomSigned() * F32(how, 0x20) * 0.5f;
                high = randomSigned() * F32(how, 0x20) * 0.5f;
                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                side.x = 0.0f;
                side.y = 0.0f;
                side.z = 1.0f;
                sub_153440(turn, u->unk24);
                matRotateVec(turn, &side);
                sub_153490(turn, u->unk1C);
                matRotateVec(turn, &up);
                along = divSqrt(1.0f, dir.z * dir.z + dir.y * dir.y + dir.x * dir.x);
                dir.x = side.x * right + up.x * high + along * dir.x;
                dir.y = side.y * right + up.y * high + along * dir.y;
                dir.z = side.z * right + up.z * high + along * dir.z;
            } else {
                sub_2446F0(p, &gun->muzzle);
                sub_A14B0((Mtx *)m, p, 0, 0);
                dir.x = ((Mtx *)p->obj->mtx)[part].m[2][0];
                dir.y = ((Mtx *)p->obj->mtx)[part].m[2][1];
                dir.z = ((Mtx *)p->obj->mtx)[part].m[2][2];
                matRotateVec(m, &dir);
                dir.x += randomSigned() * F32(u, 0xB4);
                dir.y += randomSigned() * F32(u, 0xB4);
                dir.z += randomSigned() * F32(u, 0xB4);
                VCOPY(start, gun->muzzle);
            }
            VCOPY(from, gun->muzzle);
            VCOPY(from2, gun->muzzle);
        }
        VCOPY(dir2, dir);
        VCOPY(dir3, dir);
        if (u->room) {
            shot = sub_1B7680(p, gun, 0, mode, &start, &from, &from2, &dir, &dir2, &dir3, hand, chr, 1);
            if (S32(how, 0x70) && u->barrel % 2 == 0) {
                int k;
                for (k = 0; (*(int **)((char *)how + 0x70))[k] >= 0; k++)
                    emitterRestart(propEmitter(p, (*(int **)((char *)how + 0x70))[k]));
            }
            if (S32(how, 0x74) && u->barrel % 2 == 1) {
                int k;
                for (k = 0; (*(int **)((char *)how + 0x74))[k] >= 0; k++)
                    emitterRestart(propEmitter(p, (*(int **)((char *)how + 0x74))[k]));
            }
            sub_DFEC0(0, S32(how, 0x68), F32(how, 0x6C), -1, &gun->muzzle, &dir, -1);
            if (u->flags & 0x40)
                sub_389B0(p, gun, mode, gun, &dir);
        }
        if (shot && (u->flags & 0x40)) {
            statAdd(8, S32(chr, 8), 1.0f);
            statAdd(64, S32(chr, 8), 1.0f);
            FIELD(Prop *, shot, 0x19C) = u->holder;
        }
        if (chr) {
            sub_45CF0(chr, &ear);
            sub_1B6FF0(gun, mode, &ear, burst);
        } else {
            sub_1B6FF0(gun, mode, &p->pos, burst);
        }
    }
    return 1;
}

/* handler 0: the level has made the unit */
void sub_245990(Prop *p, UnitSetup *setup)
{
    Unit *u = sub_B3AC0();
    int i;
    short kind;
    dword_732D44++;
    memset(u, 0, sizeof(Unit));
    u->prop = p;
    p->unit = u;
    u->gun = sub_B3AF0();
    memset(u->gun, 0, 0x130);
    p->unk032 = 2;
    p->flags = (p->flags & ~0x8000) | 0x4010;
    sub_966E0(p->obj, 1, 0.0f);
    u->unk04 = setup->name;
    u->flags = setup->flags;
    u->unk14 = setup->unk54;
    u->type = setup->kind;
    u->nodeId = setup->nodeId;
    if (u->flags & 0x40)
        u->state = 5;
    else if ((u->flags & 0x80) && (u->flags & 6))
        u->state = 1;
    else
        u->state = 4;
    u->unkC0 = setup->unk6C;
    u->team = setup->team;
    u->unk58 = 0.0f;
    u->unk5C = (60.0f / dword_4E8CEC) * setup->unk48;
    u->unk60 = 0.0f;
    u->unk34 = setup->minYaw;
    u->unk38 = setup->maxYaw;
    u->unk3C = setup->minPitch;
    u->unk40 = setup->maxPitch;
    u->unk44 = -180.0f;
    u->unk48 = 180.0f;
    if (u->unk34 > u->unk38) {
        float t = u->unk34;
        u->unk34 = u->unk38;
        u->unk38 = t;
    }
    if (u->unk3C > u->unk40) {
        float t = u->unk3C;
        u->unk3C = u->unk40;
        u->unk40 = t;
    }
    u->unkCC = setup->unk4C;
    u->unkC8 = setup->unk50;
    u->unkB4 = setup->unk70[0];
    u->unk1C4 = 0.0f;
    u->unk1C8 = 0.0f;
    u->unkD0 = 0;
    u->unkD8 = 0;
    u->holder = 0;
    p->unk1A4 = 0;
    S32(u->gun, 0xE8) = 0;
    u->gun->unkF0 = 1000;
    u->gun->unkF4 = 1000;
    u->barrel = 0;
    memset(u->unk198, 0, sizeof(u->unk198));
    u->unkB8 = 0.0f;
    u->unk1B0 = 0.0f;
    u->unk194 = 0.0f;
    u->unkBC = setup->unk20;
    u->unkD4 = 0;
    u->low = setup->low;
    u->high = setup->high;
    u->unk1C = (u->unk38 - u->unk34) * 0.5f + u->unk34;
    u->unk24 = (u->unk40 - u->unk3C) * 0.5f + u->unk3C;
    if (u->flags & 0x40)
        sub_B74C0(p, setup);
    else
        sub_244720(p, setup);
    u->unk7C = u->unk1C;
    u->unk80 = u->unk24;
    u->unk84 = u->unk2C;
    u->unk88 = u->unk58;
    u->unk8C = u->unk5C;
    u->unk90 = u->unk60;
    u->unk94 = u->unk34;
    u->unk98 = u->unk3C;
    u->unk9C = u->unk44;
    u->unkA0 = u->unk38;
    u->unkA4 = u->unk40;
    u->unkA8 = u->unk48;
    kind = setup->rounds;
    if (kind != -2 && u->gun) {
        i = u->gun->weapon;
        if (i >= 0 && i < 66) {
            int ammo = off_4F9BAC[u->gun->weapon].ammo;
            int ammo2 = off_4F9BAC[u->gun->weapon].ammo2;
            Rounds *rounds = 0;
            if (kind == -1)
                rounds = (Rounds *)&off_4F9BAC[u->gun->weapon].storyRounds;
            else if (kind < 8)
                rounds = (Rounds *)&dword_4D2CF0[kind][byte_7DE457];
            if (ammo > 0 && ammo < 44)
                u->rounds[ammo] += rounds->first;
            if (ammo2 != ammo && ammo2 > 0 && ammo2 < 44)
                u->rounds[ammo2] += rounds->second;
        }
    }
}

/* who the unit sees first; it wakes up when there is somebody */
static Prop *sub_245CE0(Prop *p)
{
    Unit *u = p->unit;
    UnitDef *def = sub_242C00(u->type);
    Prop *found = 0;
    int i;
    if (u->flags & 0x800000)
        return 0;
    if (u->unk1B4) {
        found = u->unk1B4(p);
    } else if (!((p->unk088 ^ dword_7DE318) & 3)) {
        for (i = 0; i < g_numPlayers && !found; i++) {
            Player *player = &g_players[i];
            Prop *target = player->prop;
            Chr *chr = target->chr;
            if (!(U8(chr, 0xC6C) & 0x10) && !(chr->flags24 & 8) && (!u->team || u->team != chr->team)) {
                if (u->state == 10) {
                    Vec3 d;
                    d.x = p->centre.x + p->pos.x - player->unk0B4.x;
                    d.y = p->centre.y + p->pos.y - player->unk0B4.y;
                    d.z = p->centre.z + p->pos.z - player->unk0B4.z;
                    if (u->reach == 0.0f || (d.z * d.z) + (d.y * d.y) + (d.x * d.x) < u->reach * u->reach) {
                        int flags = target->flags;
                        int own = p->flags;
                        target->flags &= ~0x60;
                        p->flags &= ~0x60;
                        if (!sub_88C60(player->unkF54, &player->unk0B4, &d, 0, 0, 0, 0, 0x2111070, 1, 0))
                            found = target;
                        p->flags = own;
                        target->flags = flags;
                    }
                } else if (sub_244B20(p, target, 1, 0)) {
                    found = target;
                }
            }
        }
        if (u->flags & 0x200) {
            for (i = g_numPlayers; i < dword_74C37C && !found; i++) {
                Chr *chr = dword_7A3580[i];
                Prop *target;
                if (!chr)
                    continue;
                target = chr->prop;
                if (!(chr->flags24 & 8) && isEnemy(u, chr) && sub_244B20(p, target, 1, 0))
                    found = target;
            }
        }
    }
    if (found) {
        if (!(u->flags & 0x20000))
            unitSound(3064, &p->pos);
        u->unkAC = 0.0f;
        u->holder = found;
        u->state = u->state == 10 ? 11 : 3;
        p->flags |= 0x10;
        p->obj->shownParts &= ~def->unk7C;
        p->obj->shownParts |= def->unk80;
    }
    return found;
}

static __forceinline void vecSetLength(Vec3 *v, float length)
{
    float len2 = v->x * v->x + v->y * v->y + v->z * v->z;
    if (len2 > 0.0000001f) {
        float inv = divSqrt(length, len2);
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

/* keep an angle between two limits; is it at one of them? */
static __forceinline int limitAngle(float *angle, float lo, float hi)
{
    if (*angle > hi) {
        *angle = hi;
        return 1;
    }
    if (*angle < lo) {
        *angle = lo;
        return 1;
    }
    return 0;
}

/* the pause between two bursts */
static __forceinline int isPause(Unit *u, UnitDef *def)
{
    int on = fmod(u->unkAC, F32(def, 0xA4) / S32(def, 0xAC)) > F32(def, 0xA8);
    return on;
}

/* the target is out of sight */
static __forceinline void unitLost(Prop *p, Unit *u, UnitDef *def)
{
    u->unkD0 = 0;
    u->state = 4;
    p->obj->shownParts &= ~def->unk80;
    p->obj->shownParts |= def->unk7C;
}

/* one tick of a unit that is no seat: it looks round, aims and fires */
static void sub_246000(Prop *p)
{
    Unit *u = p->unit;
    UnitDef *def = sub_242C00(u->type);
    float pitch0 = u->unk1C, yaw0 = u->unk24, roll0 = u->unk2C;
    int fire = 0;
    Vec3 way;
    if (dword_4E7944) {
        if (u->state == 9 || u->state == 1) {
            p->obj->shownParts &= ~(def->unk7C | def->unk80);
            if (F32(def, 0xC) > u->unk1C && !(u->flags & 0x40000))
                u->unk1C += dword_4E794C * 0.5f;
            if (u->unkBC != -1 && dword_78B2E0[u->unkBC].state && !(u->flags & 0x200000))
                u->state = 4;
        }
        if (!(u->flags & 1) && dword_4E7944 > 0) {
            if (u->state == 10) {
                sub_245CE0(p);
            } else if (u->state == 11) {
                u->unk194 += SECONDS();
                if (u->unk194 > 2.0f) {
                    u->unk194 = 2.0f;
                    u->state = 3;
                }
            } else if (u->state == 2) {
                p->unk1A4 += 2;
                if (p->unk1A4 > dword_4E8CEC) {
                    p->obj->shownParts ^= def->unk7C;
                    p->unk1A4 = 0;
                }
                if (!(u->flags & 0x40000)) {
                    u->unk1C += u->unk58 * dword_4E794C;
                    u->unk24 += (u->unk5C * dword_4E794C);
                    u->unk2C += u->unk60 * dword_4E794C;
                    if (limitAngle(&u->unk1C, u->unk34, u->unk38))
                        u->unk58 = 0.0f - u->unk58;
                    if (limitAngle(&u->unk24, u->unk3C, u->unk40))
                        u->unk5C = 0.0f - u->unk5C;
                    if (limitAngle(&u->unk2C, u->unk44, u->unk48))
                        u->unk60 = 0.0f - u->unk60;
                }
                u->unk20 = u->unk1C;
                u->unk28 = u->unk24;
                u->unk30 = u->unk2C;
                if (!sub_245CE0(p) && (u->flags & 4) && (u->flags & 0x400000)) {
                    if (sub_244E90(p)) {
                        u->unkAC += SECONDS() * 0.5f;
                        fire = isPause(u, def);
                        if (u->flags & 4)
                            u->unkB8 += dword_4E794C * 15.0f;
                    } else if (u->unkAC > 0.0f) {
                        u->unkAC -= SECONDS() * 0.1f;
                        if (u->unkAC < 0.0f)
                            u->unkAC = 0.0f;
                    }
                }
            } else if (u->state == 3) {
                Vec3 at;
                float m[16];
                float pitch, yaw, turn, turned;
                int seen;
                p->unk1A4 += 3;
                if (p->unk1A4 > dword_4E8CEC) {
                    p->obj->shownParts ^= def->unk80;
                    p->unk1A4 = 0;
                }
                sub_242E60(p, &at);
                if (!u->holder) {
                    u->state = 4;
                } else {
                    if (u->holder->kind == 8) {
                        Chr *chr = u->holder->chr;
                        way.x = chr->neckPos.x - at.x;
                        way.y = chr->neckPos.y - at.y;
                        way.z = chr->neckPos.z - at.z;
                        way.x = chr->neckPos.x - at.x;
                        way.y = chr->neckPos.y - at.y;
                        way.z = chr->neckPos.z - at.z;
                    } else {
                        way.x = u->holder->pos.x - at.x;
                        way.y = u->holder->centre.y + u->holder->pos.y - at.y;
                        way.z = u->holder->pos.z - at.z;
                    }
                    vecSetLength(&way, 1.0f);
                    sub_153440(m, 0.0f - RADIANS(p->heading));
                    matRotateVec(m, &way);
                    pitch = mathWrap(-DEGREES(TO_FLOAT(atan2(way.y, LENGTH(way.x, way.z)))), -180.0f, 180.0f);
                    yaw = DEGREES(TO_FLOAT(atan2(way.x, way.z)));
                    seen = 1 - (limitAngle(&pitch, u->unk34, u->unk38) || limitAngle(&yaw, u->unk3C, u->unk40));
                    if (absf(mathAngleDiffDeg(yaw, u->unk24)) < 4.0f)
                        {
                        if (pitch > u->unk1C) {
                            u->unk1C += dword_4E794C * 0.6f;
                            if (u->unk1C > pitch)
                                u->unk1C = pitch;
                        } else {
                            u->unk1C -= dword_4E794C * 0.6f;
                            if (pitch > u->unk1C)
                                u->unk1C = pitch;
                        }
                    }
                    turn = angleTurnInRange(yaw, u->unk24, u->unk3C, u->unk40);
                    if (turn < 0.0f) {
                        float step = dword_4E794C * 0.42f;
                        u->unk24 += step;
                        if (u->unk24 > yaw && step + yaw >= u->unk24)
                            u->unk24 = yaw;
                    } else if (turn > 0.0f) {
                        float step = dword_4E794C * 0.42f;
                        u->unk24 -= step;
                        if (yaw > u->unk24 && u->unk24 >= yaw - step)
                            u->unk24 = yaw;
                    }
                    u->unk1C = mathClamp(u->unk1C, u->unk34, u->unk38);
                    turned = mathClamp(u->unk24, u->unk3C, u->unk40);
                    u->unk24 = turned;
                    if (!(u->flags & 2)) {
                        if (seen) {
                            if (fmod(u->unkAC, F32(def, 0xA4) / S32(def, 0xAC)) > F32(def, 0xA8))
                                seen = 0;
                            if (u->flags & 4)
                                u->unkB8 += dword_4E794C * 15.0f;
                        }
                        if (seen && absf(turned - yaw) < 0.1f && absf(u->unk1C - pitch) < 0.1f)
                            fire = 1;
                        else
                            fire = 0;
                    }
                    u->unkAC += SECONDS();
                    if (u->flags & 2) {
                        Prop *target = 0;
                        int i;
                        for (i = 0; i < g_numPlayers; i++) {
                            target = g_players[i].prop;
                            if (sub_244B20(p, target, 1, 0))
                                break;
                            target = 0;
                        }
                        if (!target) {
                            unitLost(p, u, def);
                        } else {
                            u->unkD0 += dword_4E7944;
                            if (dword_78B2E0[u->unkBC].state != 1 && u->unkD0 >= dword_4E8CEC) {
                                u->unkAC = 0.0f;
                                if (!(u->flags & 0x20000))
                                    sub_25FA50(u->unkBC, 1, target);
                            }
                        }
                    } else if (u->unkAC >= F32(def, 0xA4)) {
                        if (u->holder->chr && ((u->holder->chr->flags24 & 8) || !sub_244B20(p, u->holder, 1, 0))) {
                            unitLost(p, u, def);
                        } else {
                            u->unkAC = 0.0f;
                            u->unkD0 += dword_4E7944;
                            if (u->unkD0 < dword_4E8CEC)
                                fire = 0;
                        }
                    }
                }
            } else if (u->state == 4) {
                if (!(u->flags & 0x40000)) {
                    if (u->unk28 == u->unk24) {
                        if (u->unk20 > u->unk1C) {
                            u->unk1C += dword_4E794C * 2.0f;
                            if (u->unk1C > u->unk20)
                                u->unk1C = u->unk20;
                        } else {
                            u->unk1C -= dword_4E794C * 2.0f;
                            if (u->unk1C < u->unk20)
                                u->unk1C = u->unk20;
                        }
                    } else if (u->unk28 > u->unk24) {
                        u->unk24 += dword_4E794C * 2.0f;
                        if (u->unk24 > u->unk28)
                            u->unk24 = u->unk28;
                    } else {
                        u->unk24 -= dword_4E794C * 2.0f;
                        if (u->unk24 < u->unk28)
                            u->unk24 = u->unk28;
                    }
                    if (u->unk1C == u->unk20 && u->unk24 == u->unk28)
                        u->state = 2;
                }
            }
        }
    }
    if (!(p->flags & 0x100) && (!(FIELD(int, p, 0x18) & 8) || u->unkD8)) {
        sub_243B20(p);
        FIELD(int, p, 0x18) |= 8;
    }
    if (dword_4E7944) {
        if (!(u->flags & 2)) {
            WeaponDef *w = &off_4F9BAC[u->gun->weapon];
            if (fire || ((w->unk0C & 0x200) && u->unkAC > 0.0f)) {
                sub_244F30(p, u->gun, 0, 1, 3, 0);
            } else {
                if (u->gun->heat == 0.0f && (w->unk0C & 0x200)) {
                    float t = u->gun->charge - SECONDS();
                    if (t < 0.0f)
                        t = 0.0f;
                    u->gun->charge = t;
                }
                u->gun->heat = 0.0f;
            }
        }
        if (pitch0 != u->unk1C || yaw0 != u->unk24 || roll0 != u->unk2C)
            FIELD(int, p, 0x18) |= 2;
    }
}

void sub_246C90(Prop *p)
{
    Unit *d = p->unit;
    if (d->unkD8)
        d->unkDC += dword_4E794C * (1.0f / dword_4E8CEC);
    if (p->flags & 1) {
        if (!(d->flags & 2)) {
            d->gun->unkF0 += dword_4E7944;
            d->gun->unkF4 += dword_4E7944;
        }
        if (d->flags & 0x40)
            sub_B6430(p);
        else
            sub_246000(p);
    }
}
