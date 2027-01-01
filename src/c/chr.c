#include <string.h>
#include <math.h>
#include "rooms.h"      /* RoomMesh: objects use the same 200-byte parts */
#include "actors.h"
#include "maths.h"
#include "cpu.h"
#include "system.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "weapons.h"
#include "net.h"
#include "sound.h"
#include "text.h"
#include "random.h"
#include "physics.h"
#include "paths.h"
#include "chrcalls.h"
#include "chrtype.h"
#include "hits.h"
#include <stdlib.h>
#include "propcalls.h"
#include "rules.h"
#include "matchvars.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "loading.h"
#include "capsule.h"
#include "animcalls.h"
#include "contact.h"
#include "frontvars.h"

void sub_9A310(unsigned int groups);
void sub_D2DE0(Player *player);

extern unsigned int dword_7B0C44;   /* id of a remembered prop */

#define PROP_FROM_ID(id) (&g_props[(id) >> 22])

void chrsClear(void)
{
    memset(g_chrs, 0, ((dword_79094C == 101 ? 4 : 32) * sizeof(Chr) + 15) & ~15);
    dword_7B0C44 = 0;
}

void chrsFree(void)
{
    if (!dword_6B7AA8)
        g_chrs = 0;
}

void sub_D7370(Prop *p) { dword_7B0C44 = p->id; }

Prop *sub_D7380(void)
{
    if (dword_7B0C44) {
        Prop *p = PROP_FROM_ID(dword_7B0C44);
        if (p->id == dword_7B0C44)
            return p;
        dword_7B0C44 = 0;
    }
    return 0;
}

void chrSetTeam(Chr *chr, int team)
{
    chr->team = team;
    chr->colour = dword_4D1E38[team - 1].colour;
}

/* sound numbers of a kind of character (ChrType.sounds), 64 bytes */
extern ChrSounds unk_53A2C8, unk_539B08;                   /* the two of type 36 */

void *sub_D76A0(int type, int b)
{
    void *r = dword_53A3C8[type].sounds;
    if (!r && type == 36) {
        if (b)
            r = &unk_53A2C8;
        else
            r = &unk_539B08;
    }
    return r;
}

void sub_9A060(Prop *);
void sub_D8C00(void)
{
    int i;
    for (i = 0; i < dword_74C37C; i++)
        sub_9A060(dword_7A3580[i]->prop);
}

void chrHitsTick(ChrHits *h);
void sub_D9030(Prop *p) { chrHitsTick(&((Chr *)p->data)->hits); }

void sub_D9050(Vec3 *pos, float angle, void *dst, int unused, void *mtx)
{
    sub_1534E0(mtx, pos->x, pos->y, pos->z, angle);
    sub_153650(mtx, dst);
}

int sub_D91F0(Prop *p) { return (*(__int64 *)&((Chr *)p->data)->unk010 & ((__int64)4 << 32)) != 0; }

void sub_D8E30(Prop *, void *);
void sub_D9210(void)
{
    propSetHandler(8, 3, sub_D8E30);
    propSetHandler(8, 4, sub_D9030);
}

void sub_DA280(Chr *chr, int node, int b) { sub_D6F60(chr, node, b, 0); }

void sub_1B9760(Chr *chr, HeldGun *held);
void sub_1B97C0(Chr *chr);
void projectileClearTarget(Chr *chr);

void sub_D7CC0(Chr *chr);
extern ChrDef unk_7356E8;           /* of the characters of the other modes */
int  sub_350DC0(Chr *chr);
void sub_15E090(int n);
void chrFxInit(ChrFx *f, Chr *chr);
void *sub_9F490(Prop *p, int model);
int  sub_17C640();
#define RANDOM() (syncRand() * 2.3283064e-10f)


/* counts in a match, or belongs to no player */
static __inline int losesGuns(Chr *chr)
{
    return byte_7DE455 != 10 || (chr->index >= g_numPlayers && !(chr->flags28 & 0x2000000));
}

/* takes away all that he carries */
void sub_DAAE0(Chr *chr)
{
    if (chr->unk080) {
        sub_D83D0(chr->prop, chr->unk080, 0);
        sub_C2090(chr->unk080, chr, 0);
        chr->unk080 = 0;
    }
    sub_D7CC0(chr);
    sub_1B9760(chr, &chr->gun[1]);
    sub_1B9760(chr, &chr->gun[0]);
    sub_1B97C0(chr);
    if (chr->gun[1].prop) {
        if (losesGuns(chr))
            sub_C2090(chr->gun[1].prop, chr, &chr->gun[1]);
        propFree(chr->gun[1].prop);
        chr->gun[1].prop = 0;
    }
    if (chr->gun[0].prop) {
        if (losesGuns(chr))
            sub_C2090(chr->gun[0].prop, chr, &chr->gun[0]);
        propFree(chr->gun[0].prop);
        chr->gun[0].prop = 0;
    }
    sub_D7BC0(chr);
    chr->flags28 &= ~2;
    projectileClearTarget(chr);
}

struct Wall *sub_D9130(Prop *p);
struct Wall *sub_DAC00(Prop *p)
{
    Chr *c = p->data;
    if (c->index >= g_numPlayers && !(c->flags2C & 0x800))
        return sub_D9130(p);
    return c->unkC00;
}

int sub_DB2C0(Callback *c)
{
    int (*fn)(int) = c->fn;
    int arg = c->arg;
    if (fn)
        return fn(arg);
    return arg;
}

extern int dword_7356D0, dword_7356D4;
/* what the players carry, kept by sub_D8B10; [][20] ends with model 0 */
extern int    dword_735630[2][20];
extern Pickup unk_7331A8[2][20];
extern int  dword_735368[177];
int sub_22DD90(Chr *c);

int sub_D6840(Prop *prop, Damage *hit)
{
    if (hit && FIELD(void *, hit, 0x08) && S32(FIELD(void *, hit, 0x08), 0x20) == 0x400000)
        return 1;
    return 0;
}

int sub_D6870(Chr *c)
{
    switch (c->type48) {
    case 45:
    case 52:
        if (!(c->def->flags & 0x80))
            return 5;
        break;
    case 54:
        if (dword_79094C == 14)
            sub_124C90(&c->fx);
        if (!(c->def->flags & 0x80))
            return 5;
        break;
    }
    if (dword_79094C == 100)
        return 3;
    if (dword_79094C == 17 && c->index >= g_numPlayers && (!c->def || !(c->def->flags & 0x80)))
        return 7;
    if (g_gameFlags & 0x40)
        return sub_22DD90(c);
    return -1;
}

/* the part of a character that is nearest to a place, -1 none */
int sub_D6B00(Prop *prop, Vec3 *pos)
{
    ObjInst *obj = prop->obj;
    ObjModel *model = obj->model;
    RoomMesh *mesh = (RoomMesh *)model - model->numParts;
    float best = 3.4028235e38f, dist;
    int nearest = -1, i;
    Mtx turn;
    Vec3 at;

    sub_A14B0(&turn, prop, 0, 0);
    at.x = pos->x - prop->pos.x;
    at.y = pos->y - prop->pos.y;
    at.z = pos->z - prop->pos.z;
    matInvRotateVec(&turn.m[0][0], &at.x);
    for (i = 0; i < model->numParts; i++) {
        PartCapsule *c = (PartCapsule *)mesh[i].box2;
        if (c) {
            Vec3 a, b;
            a.x = c->a.x;
            a.y = c->a.y;
            a.z = c->a.z;
            b.x = c->b.x;
            b.y = c->b.y;
            b.z = c->b.z;
            matTransformPoint(obj->mtx + c->partA * 16, &a);
            matTransformPoint(obj->mtx + c->partB * 16, &b);
            dist = sub_49370(&at, &a, &b, 0, 0);
            if (best > dist) {
                best = dist;
                nearest = i;
            }
        }
    }
    return nearest;
}

/* object type tests (ids are gun/prop types) */
int sub_D6DC0(int type) { return type == 89; }
int sub_D6EC0(int type) { return type == 78; }
int sub_D6EA0(int type) { return type == 74 || type == 80; }

int sub_D6C90(int type)
{
    switch (type) {
    case 93: case 94: case 95: case 101: case 155:
        return 1;
    }
    return 0;
}

int sub_D6D00(int type)
{
    switch (type) {
    case 22: case 23: case 24: case 26: case 29: case 33: case 34: case 35:
    case 37: case 38: case 39: case 41: case 42: case 95: case 107: case 114:
    case 121: case 122: case 123: case 160: case 163:
        return 1;
    }
    return 0;
}

int sub_D6DD0(int type)
{
    switch (type) {
    case 18: case 19: case 45: case 52: case 54: case 66: case 67: case 69:
    case 74: case 80: case 92: case 94: case 96: case 98: case 105: case 117:
    case 151: case 156: case 162: case 168: case 169: case 170:
        return 1;
    }
    return 0;
}

int sub_D6ED0(int type)
{
    return !sub_D6DD0(type) && type != 77 && type != 79 && type != 100;
}

#define CHR_HEIGHT(chr) dword_53A3C8[(chr)->type48].unk1C
#define CHR_RADIUS(chr) dword_53A3C8[(chr)->type48].unk24

/* puts a character on a path node; flags: 1 turned as the node, 2 turned to heading, 4 not down to the ground */
void sub_D6F60(Chr *chr, int number, int flags, float heading)
{
    PathNode *node = pathGetNode(number);

    chr->node = number;
    if (chr->prop->player) {
        int n = chr->prop->player->num;
        int before = g_players[n].unk1568, area, index;

        if (dword_79094C == 4 && byte_7DE455 == 10 && node->id == 9205) {
            int other = sub_9CC40(1132);
            node = pathGetNode(other);
            chr->node = other;
        }
        g_players[n].unk0A8 = node->pos.x;
        g_players[n].unk0AC = node->pos.y;
        g_players[n].unk0B0 = node->pos.z;
        g_players[n].prop->roomNum = node->room;
        sub_D2DE0(&g_players[n]);
        g_players[n].pitch = 0.0f;
        if (flags & 2) {
            g_players[n].yaw = heading;
            g_players[n].prop->heading = heading;
        } else if (flags & 1) {
            g_players[n].yaw = node->heading;
            g_players[n].prop->heading = g_players[n].yaw;
        }
        if (!(flags & 4))
            chr->floorHeight = chr->unkB70 = sub_C3E60(&g_players[n].prop->pos, CHR_HEIGHT(chr), CHR_RADIUS(chr), 0, 0, 0);
        index = node->index;
        area = sub_9C590(index);
        if (g_players[n].view)
            sub_153C60(&g_players[n].view->unk2D8, 0.0f, g_players[n].prop->heading);
        if (before != area) {
            int i, areas = 0;
            g_players[n].unk1568 = area;
            for (i = 0; i < g_numPlayers; i++)
                areas |= 1 << sub_9C590(sub_9D4A0(pathGetNode(g_chrs[i].node)));
            sub_9A310(areas);
        }
    } else {
        PathNode *place = pathGetNode(number);
        Prop *prop = chr->prop;
        float x, y, z;

        chr->flags24 = 1;
        x = place->pos.x;
        y = place->pos.y;
        z = place->pos.z;
        prop->pos.x = x;
        prop->pos.y = y;
        prop->pos.z = z;
        prop->prevPos.x = x;
        prop->prevPos.y = y;
        prop->prevPos.z = z;
        chr->progressPos.x = x;
        chr->progressPos.y = y;
        chr->progressPos.z = z;
        if (flags & 2) {
            prop->heading = prop->unk0C4 = heading;
        } else if (flags & 1) {
            prop->heading = prop->unk0C4 = place->heading;
        }
        if (!(flags & 4))
            chr->floorHeight = chr->unkB70 = sub_C3E60(&prop->pos, CHR_HEIGHT(chr), CHR_RADIUS(chr), 0, 0, 0);
        prop->roomNum = place->room;
    }
    if (node->flags & 0x400800)
        chr->node = sub_9CC40(node->index);
}

void sub_D6960(void)
{
    int n = dword_79094C == 101 ? 4 : 32;
    if (dword_7DE304) {
        memset(dword_735630, 0, sizeof(dword_735630));
        memset(unk_7331A8, 0, sizeof(unk_7331A8));
        g_chrs = memAlloc((n * sizeof(Chr) + 15) & ~15, 1);
        memset(dword_735368, 0, sizeof(dword_735368));
        if ((sub_1CD040() & dword_790954 & dword_790958 & 0x1000) && (dword_79094C != 101 || frontVars.kind == 5))
            dword_7356D0 = 1;
        else
            dword_7356D0 = 0;
        dword_7356D4 = 0;
        chrsClear();
    }
}

static int sub_D7280(int type)
{
    int model = -1;
    switch (type) {
    case 23: model = 1482; break;
    case 24: model = 1479; break;
    case 29: model = 1487; break;
    case 33: model = 1490; break;
    case 35: model = 1495; break;
    case 37: model = 1505; break;
    case 38: model = 1500; break;
    case 41: model = 1511; break;
    case 22: model = 1474; break;
    case 42: model = 1517; break;
    case 39: model = 1508; break;
    case 95: model = 1576; break;
    }
    return model;
}

/* models of the six parts of a character type; only the first one is used */
__inline int sub_D7280part(int part, int type)
{
    switch (part) {
    case 0: return sub_D7280(type);
    case 1: return -1;
    case 2: return -1;
    case 3: return -1;
    case 4: return -1;
    case 5: return -1;
    }
    return -1;
}

/* the parts of a character type are made once, drawn into its body and freed again.
   FORM UNCERTAIN, accepted by the maintainer for this function alone (docs/STANDARDS.md). Shown by this executable: a loop over six parts, a model for part 0 only, and the mesh worked out whole (0xD7452) before the
   matrix (0xD7462), which our compiler gives only when more than one way reads the mesh (two ways are enough, one is not). Shown by the PS2 demo of the same game (its file is dated November 2004; 0x1D7E48 there):
   six ways with these six matrices in this order; the models of parts 1 to 5 are -1 there as well, so those ways could not run there either. INFERRED: that all six still stood in the source
   of this version. The demo marks each part with a bit of its own (1 << i); the bytes here show bit 0 only */
void sub_D73B0(int a, int type, int force)
{
    Vec3 pos, rot;
    int i, model;
    Prop *p, *q;
    RoomMesh *mesh;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    p = sub_A6EC0(1, dword_53A3C8[a].model, &pos, &rot, 0, 0);
    for (i = 0; i < 6; i++) {
        model = sub_D7280part(i, type);
        if (model != -1 && (force || !(dword_735368[type] & 1))) {
            q = propCreate(model, &p->pos, &rot, 0, 0);
            mesh = (RoomMesh *)q->obj->model - q->obj->model->numParts;
            switch (i) {
            case 0: sub_91370(q->obj, mesh, p->obj->bones->single[0]); break;
            case 1: sub_91370(q->obj, mesh, p->obj->bones->single[2]); break;
            case 2: sub_91370(q->obj, mesh, p->obj->bones->single[3]); break;
            case 3: sub_91370(q->obj, mesh, p->obj->bones->single[4]); break;
            case 4: sub_91370(q->obj, mesh, p->obj->bones->single[5]); break;
            case 5: sub_91370(q->obj, mesh, p->obj->bones->single[1]); break;
            }
            propFree(q);
            dword_735368[type] |= 1;
        }
    }
    propFree(p);
}

/* what it holds is freed and forgotten (guess) */
static __inline void heldDrop(Chr *c)
{
    propFree(c->hat);
    c->hat = 0;
}

void sub_D74D0(Chr *c)
{
    if (c->hat) {
        int *d = c->hat->data;
        if (d && (d[16] == 1 || d[16] == 0))
            heldDrop(c);
        else
            c->hat = 0;
    }
    c->unkB30 = 0.0f;
    if (sub_3520B0(&c->ragdoll))
        sub_351F60(&c->ragdoll);
    sub_E0520(c->prop);
    sub_121B20(&c->fx);
}

void  sub_DB2E0(ChrHits *hits);
void  sub_DC110(Prop *p);
int   sub_1B6A80(Chr *chr);
void  sub_1BDE40(Chr *chr);
void  sub_15EAE0(Prop *p);

void sub_D7570(Chr *chr)
{
    switch (byte_7DE455) {
    case 10:
        chrSetTeam(chr, 16);
        break;
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 9:
        if (g_gameFlags & 1) {
            if (netIsActive() && chr->prop && chr->prop->player && chr->prop->player->controller >= 0)
                chrSetTeam(chr, unk_777240[chr->index].team);
            else
                chrSetTeam(chr, byte_7DE424[chr->index]);
            break;
        }
    case 5:
        chrSetTeam(chr, chr->index + 1);
        break;
    }
}

static __inline int modelIsSpecial(int model)
{
    return dword_791D4C[word_78B860[model]].flags & 0x2000000;
}

static __forceinline int typeIsSpecial(int type)
{
    if (dword_79094C != 100 && byte_7DE455 == 10 && !(g_gameFlags & 0x40) && dword_79094C != 56)
        return modelIsSpecial(dword_53A3C8[type].model);
    return 0;
}

/* a kind of character whose model has flag 0x2000000, in story mode */
int sub_D7640(int type)
{
    if (typeIsSpecial(type))
        return 1;
    return 0;
}

static __forceinline int isMain(int type)
{
    return type == sub_64DD0(0, dword_79094C) || type == sub_64DD0(1, dword_79094C);
}

/* how many of the sounds of a kind of character are loaded: half of them in story mode, unless it is a main character */
static void sub_D76D0(ChrSounds *s, int type)
{
    int a = 0, b = 0;
    short *p;
    while (s->unk00[a] && a < 18)
        a++;
    for (p = s->unk24; *p && b < 6; p++)
        b++;
    if (byte_7DE455 == 10) {
        if (isMain(type)) {
            s->num00 = a;
            s->num24 = 1;
            return;
        }
        if (type != 89 && type != 91 && type != 78 && type != 100) {
            s->num00 = (a + 1) / 2;
            s->num24 = (b + 1) / 2;
            return;
        }
    }
    s->num00 = a;
    s->num24 = b;
}

/* takes everything from a character */
void sub_D7BC0(Chr *chr)
{
    int player = chr->index < g_numPlayers;
    int i;
    sub_DB2E0(&chr->hits);
    chr->unk54C[0] = 0;
    chr->unk592[0] = 0;
    chr->unk54C[1] = 0;
    chr->unk592[1] = 0;
    chr->unk54C[player] = !(g_gameFlags & 0x2000);
    for (i = 2; i < 70; i++) {
        chr->unk54C[i] = 0;
        chr->unk592[i] = 0;
    }
    for (i = 0; i < 70; i++)
        chr->unk5D8[i] = dword_4FA128[i].mode;
    memset(chr->ammo, 0, sizeof(chr->ammo));
    chr->unk080 = 0;
    chr->unk094 = !(g_gameFlags & 0x2000) ? player : 0;
    chr->unk098 = 0;
    chr->unk0A0 = 0;
    sub_1B7A30(&chr->gun[0]);
    sub_1B7A30(&chr->gun[1]);
    chr->shield = 1.0f;
    chr->unkE88 = 0;
    chr->shieldDelay = 0.0f;
}

/* drops all that a character carries */
void sub_D7CC0(Chr *chr)
{
    ChrHit *h = chr->hits.first;
    while (h) {
        if (h->prop) {
            ChrHit *old = h;
            sub_C2090(h->prop, chr, 0);
            h = h->next;
            chrHitsRemoveKind(&chr->hits, old->kind, old->index);
        } else
            h = h->next;
    }
}

/* how a character moves when it is hit */
typedef struct HitAnim {        /* 28 bytes */
    int   flags;                /* 0x00 what has to be so, one bit each; 0xFFFF ends the list */
    int   type;                 /* 0x04 Damage.type, -2 any */
    int   damage;               /* 0x08 DamageType.flags that all have to be there */
    int   unk0C;                /* 0x0C Damage.unk48, 0 any */
    int   side;                 /* 0x10 from which side, sub_161B50, 0 any */
    int   anim;                 /* 0x14 below 0: one of a list, -1 the first */
    int (*test)(Prop *prop, Damage *hit);       /* 0x18 with flag 1 */
} HitAnim;
ASSERT_SIZE(HitAnim, 28);
extern HitAnim dword_4DD7A0[30];
extern int dword_4DD4E0[11][16];      /* lists of animations, each ends with -1 */

/* a character is hit, or dies without a hit (0): start an animation that fits */
void sub_D7D10(Prop *prop, Damage *hit)
{
    Chr *chr = prop->chr;
    float speed = 1.0f;
    int bits, big, bigType, small, order, plain, free, alone, burning, aiming, down, held, phased, k;


    if ((sub_1CD040() & dword_790954 & dword_790958 & 0x200) && (dword_79094C != 101 || frontVars.kind == 5))
        speed = 0.25f;
    if (g_animFlags[g_animIndex[prop->obj->slot[0].anim]] & 0x20)
        return;
    if (sub_15C310(prop, 4, (int)hit, 0) == -1)
        return;
    if (g_animFlags[g_animIndex[prop->obj->slot[0].anim]] & ((__int64)0x2000000 << 32)) {
        chr->flags2C |= 0x40000000;
        return;
    }
    if (!hit) {
        if (chr->flags2C & 0x40000)
            sub_5F460(prop, 258, 0.0f, speed);
        else if (chr->flags2C & 0x80000)
            sub_5F460(prop, 255, 0.0f, speed);
        else
            sub_5F460(prop, 91, 0.0f, speed);
        return;
    }
    bits = hit->type == 23 ? damageTypeGetFlags(23) : hit->unk3C;
    if (hit->unk40 != 1 && hit->type == 23)
        bits = 0;
    if (hit->direction) {
        if (hit->attacker && !(bits & 0x202)) {
            hit->direction->x = prop->pos.x - hit->attacker->pos.x;
            hit->direction->y = prop->pos.y - hit->attacker->pos.y;
            hit->direction->z = prop->pos.z - hit->attacker->pos.z;
        } else if (hit->position) {
            hit->direction->x = prop->pos.x - hit->position->x;
            hit->direction->y = prop->pos.y - hit->position->y;
            hit->direction->z = prop->pos.z - hit->position->z;
        }
    }
    if (!hit->unk24 && sub_1C8EE0(prop, hit))
        return;
    if (objFromId(&chr->unkC08) && sub_17C640(prop, hit))
        return;
    big = sub_D6DD0(chr->unk04A);
    bigType = big && (chr->type48 == 54 || chr->type48 == 98);
    small = big && !bigType;
    order = chr->def->flags58 & 0x40000;
    plain = !order && ((chr->flags28 & 0x200000) || chr->unk044 == 1);
    free = !plain && !order && !small && !bigType && sub_12E10(prop->obj->skeleton->type);
    alone = !sub_350E70(chr, 1);
    burning = chr->fx.flags & 4;
    aiming = modelIsPlaying(prop, 39);
    down = modelIsPlaying(prop, 38) || modelIsPlaying(prop, 1541) || modelIsPlaying(prop, 1558) || modelIsPlaying(prop, 1586)
        || modelIsPlaying(prop, 1540) || modelIsPlaying(prop, 1557) || modelIsPlaying(prop, 1585);
    held = (chr->gun[1].prop || chr->unk094 == 66 || chr->unk094 == 67) && chr->unk094 != 54;
    phased = sub_59E00(prop, (__int64)0x800000 << 32);
    for (k = 0; dword_4DD7A0[k].flags != 0xFFFF; k++) {
        HitAnim *h = &dword_4DD7A0[k];
        int anim;

        if ((h->flags & 0x10) && !burning)
            continue;
        if ((h->flags & 2) && !free)
            continue;
        if ((h->flags & 0x1000) && (!held || (int)(RANDOM() * 2.0f + 0.5f) < 10))     /* never: it is 2 at most */
            continue;
        if ((h->flags & 4) && !plain)
            continue;
        if ((h->flags & 8) && !order)
            continue;
        if ((h->flags & 0x100) && !small)
            continue;
        if ((h->flags & 0x200) && !bigType)
            continue;
        if ((h->flags & 0x400) && !alone)
            continue;
        if ((h->flags & 1) && !dword_4DD7A0[k].test(prop, hit))
            continue;
        if ((h->flags & 0x20) && !down)
            continue;
        if ((h->flags & 0x40) && !aiming)
            continue;
        if ((h->flags & 0x80) && !phased)
            continue;
        if ((h->flags & 0x800) && !(chr->unkC00 && (chr->unkC00->unk08 & 0x800)))
            continue;
        if (dword_4DD7A0[k].type != -2 && dword_4DD7A0[k].type != hit->type)
            continue;
        if (dword_4DD7A0[k].damage && (bits & dword_4DD7A0[k].damage) != dword_4DD7A0[k].damage)
            continue;
        if (dword_4DD7A0[k].unk0C && dword_4DD7A0[k].unk0C != hit->unk48)
            continue;
        if (dword_4DD7A0[k].side) {
            int from;

            if (!hit->direction)
                continue;
            from = sub_161B50(prop, hit->direction, 0);
            if (from != dword_4DD7A0[k].side)
                continue;
        }
        anim = dword_4DD7A0[k].anim;
        if (anim < 0) {
            int list = abs(anim) - 1;
            unsigned int n = 0;

            while (dword_4DD4E0[list][n] != -1)
                n++;
            n = syncRand() % n;
            anim = dword_4DD4E0[list][n];
        }
        sub_5F460(prop, anim, 0.0f, speed);
        return;
    }
    sub_5F460(prop, 91, 0.0f, speed);
}

/* a character says something */
void sub_D82F0(Chr *chr, int which)
{
    ChrSounds *s = sub_D76A0(chr->type48, chr->unkC0D);
    int sound = s->unk30[which];
    if (sound) {
        Vec3 pos;
        SoundRequest request;
        float pitch;
        if (sound == 3096 && g_language)
            sound = 3095;
        sub_45CF0(chr, &pos);
        pitch = 1.0f / (chr->size / chr->fullSize);
        sub_45390(&request);
        request.unk14 = pitch;
        request.pos.x = pos.x;
        request.pos.y = pos.y;
        request.hasPos = 1;
        request.id = sound;
        request.pos.z = pos.z;
        sub_45820(&request);
    }
}

/* a character takes (1) or loses (0) a bag */
void sub_D83D0(Prop *user, Prop *item, int taken)
{
    int team = user->chr->team, owner = item->pickup->team, i;
    if (taken == 0) {
        if (team != owner) {
            for (i = 0; i < 16; i++) {
                if (i == team)
                    dword_7A3520[i] &= ~1;
                else
                    dword_7A3520[i] &= ~4;
            }
        } else {
            for (i = 0; i < 16; i++) {
                if (i == team)
                    dword_7A3520[i] &= ~2;
                else
                    dword_7A3520[i] &= ~8;
            }
        }
    } else if (taken == 1) {
        if (team != owner) {
            for (i = 0; i < 16; i++) {
                if (i == team)
                    dword_7A3520[i] |= 1;
                else
                    dword_7A3520[i] |= 4;
            }
        } else {
            for (i = 0; i < 16; i++) {
                if (i == team)
                    dword_7A3520[i] |= 2;
                else
                    dword_7A3520[i] |= 8;
            }
        }
    }
}

/* the point that a character looks at or aims at (Chr.unkB88): on its target, by the kind of that, or 10 in front of it when it has none */
void sub_D84C0(Chr *chr)
{
    Prop *target;
    float turn[16], place[16];

    if (gameIsPaused())
        return;
    target = chr->target;
    if (target && !(chr->flags28 & 0x40000)) {
        switch (target->kind) {
        case 1:
        case 0x40:
        case 0x80:
        case 0x2000:
            if (byte_7DE455 == 3) {
                chr->unkB88.x = target->centre.x + target->pos.x;
                chr->unkB88.y = target->centre.y + target->pos.y;
                chr->unkB88.z = target->centre.z + target->pos.z;
            } else {
                chr->unkB88.x = target->pos.x;
                chr->unkB88.y = target->pos.y;
                chr->unkB88.z = target->pos.z;
            }
            break;
        case 8: {
            Chr *other = target->chr;
            Vec3 at;
            float heading;

            at.x = target->pos.x;
            at.y = target->pos.y;
            at.z = target->pos.z;
            if (sub_59E00(target, (__int64)0x20000 << 32))
                at.y = (other->floorHeight - chr->target->pos.y) + at.y;
            heading = chr->target->heading;
            if (chr->flags2C & 0x4000) {
                sub_1534E0(place, at.x, at.y, at.z, heading * 0.017453292f);
                matMul(turn, chr->target->obj->mtx + chr->target->obj->bones->head * 16, place);
                chr->unkB88.x = turn[12];
                chr->unkB88.y = turn[13];
                chr->unkB88.z = turn[14];
            } else if (chr->target && chr->target->chr && chr->target->chr->index >= g_numPlayers && ((chr->target->flags & 0x100) || !(chr->target->room & 0xFFFF))) {
                chr->unkB88.x = at.x;
                chr->unkB88.y = at.y + 1.4f;
                chr->unkB88.z = at.z;
            } else {
                float x = chr->prop->pos.x - at.x, z = chr->prop->pos.z - at.z, distance;

                if (chr->unk094 == 23) {
                    chr->unkB88.x = (RANDOM() + at.x - 0.5f - chr->unkB88.x) * 0.175f + chr->unkB88.x;
                    chr->unkB88.y = (at.y + 0.7f - chr->unkB88.y) * 0.175f + chr->unkB88.y;
                    chr->unkB88.z = (RANDOM() + at.z - 0.5f - chr->unkB88.z) * 0.175f + chr->unkB88.z;
                    return;
                }
                distance = x * x + z * z;
                if ((sub_1B9300(chr->gun[1].weapon, 0) || chr->type48 == 98) && chr->prop->pos.y + 0.1f > at.y && distance > 25.0f) {
                    chr->unkB88.x = at.x;
                    chr->unkB88.y = at.y - 0.2f;
                    chr->unkB88.z = at.z;
                } else {
                    sub_1534E0(place, at.x, at.y, at.z, heading * 0.017453292f);
                    matMul(turn, chr->target->obj->mtx + chr->target->obj->bones->neck * 16, place);
                    chr->unkB88.x = turn[12];
                    if (other->flags24 & 8) {
                        chr->unkB88.y = turn[13] - 0.35f;
                    } else {
                        float y;

                        if (other->index < g_numPlayers && (g_players[other->index].flags & 0x10))
                            y = dword_53A3C8[other->type48].unk1C * 0.4f + at.y;
                        else
                            y = turn[13];
                        chr->unkB88.y = y;
                        if (sub_D6D00(other->type48))
                            chr->unkB88.y = y - 0.3f;
                    }
                    chr->unkB88.z = turn[14];
                }
            }
            break;
        }
        case 0x8000000:
            chr->unkB88.x = target->centre.x + target->pos.x;
            chr->unkB88.y = target->centre.y + target->pos.y;
            chr->unkB88.z = target->centre.z + target->pos.z;
            break;
        case 0x200:
            sub_2446F0(target, &chr->unkB88);
            break;
        }
    } else {
        Vec3 way;

        way.x = 0.0f;
        way.y = 0.0f;
        way.z = 10.0f;
        sub_153440(turn, chr->prop->heading * 0.017453292f);
        matRotateVec(turn, &way);
        chr->unkB88.x = chr->prop->pos.x + way.x;
        chr->unkB88.y = chr->prop->pos.y + way.y + 1.3f;
        chr->unkB88.z = chr->prop->pos.z + way.z;
    }
}

/* the things kept by sub_D8B10 are given back. The count runs on from one player to the next */
void sub_D8A00(void)
{
    int n, i;
    if (byte_7DE455 == 10) {
        n = 0;
        for (i = 0; i < g_numPlayers; i++) {
            while (dword_735630[i][n]) {
                Pickup *k = &unk_7331A8[i][n];
                Vec3 pos;
                Prop *p = sub_C1950(k->unk10, k->kind, k->type, k->team, &pos, k->rule, k->unk40, k->unk44, k->unk48, k->unk4C);
                *p->pickup = *k;
                chrHitsAdd(&g_players[i].prop->chr->hits, p);
                n++;
            }
        }
    }
}

/* keeps what the players carry, for the next level or a checkpoint */
void sub_D8B10(void)
{
    int n, i;
    if (byte_7DE455 == 10) {
        n = 0;
        for (i = 0; i < g_numPlayers; i++) {
            ChrHit *h;
            for (h = g_players[i].prop->chr->hits.first; h; h = h->next) {
                dword_735630[i][n] = h->prop->modelNum;
                unk_7331A8[i][n] = *h->prop->pickup;
                n++;
            }
            dword_735630[i][n] = 0;
            n = 0;
        }
    }
}

static __inline float vecLength(Vec3 *v)
{
    return (float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}

void sub_D8C30(void)
{
    sub_45590(1523);
    sub_45590(1524);
    sub_45590(1525);
    sub_45590(1526);
    sub_45590(1527);
    sub_45590(1528);
    sub_45590(1529);
}

/* Sounds of a character that moves over nodes with 0x100000 */
static void sub_D8C80(Chr *chr)
{
    if (chr && chr->prop && chr->unk67C) {
        if (chr->unk67C->flags & 0x100000) {
            float speed, left;
            float dt;
            speed = vecLength(&chr->prop->velocity) * (float)dword_4E8CEC;
            speed = speed > 6.0f ? 1.0f : speed * 0.16666667f;
            dt = 1.0f / (float)dword_4E8CEC;
            dt *= dword_4E794C;
            chr->unkE98 -= dt * speed;
            left = chr->unkE98;
            if (left < -0.05f) {
                int sound;
                if (left <= -10.0f)
                    sound = (int)(randomFloat() * 2.0f + 0.5f) + 1523;
                else
                    sound = (int)(randomFloat() * 3.0f + 0.5f) + 1526;
                sub_21C10(sound, speed * 20.0f + 30.0f, speed, &chr->prop->pos);
                chr->unkE98 = 0.5f;
            } else
                chr->unkE98 = left * 0.98f;
        } else
            chr->unkE98 = -100.0f;
    }
}

static __forceinline float tickSeconds(void)
{
    float dt = 1.0f / dword_4E8CEC;
    return dt * dword_4E794C;
}

/* each tick */
void sub_D8E30(Prop *p, void *unused)
{
    Chr *chr = p->chr;
    if (sub_C63D0() != 9 && !sub_1CEBA0() && sub_3568C0(chr->index)) {
        if (chr->unkAD4 > 0.0f)
            chr->unkAD4 -= dword_4E794C / dword_4E8CEC;
        if (chr->unkB40 > 0.0f)
            chr->unkB40 -= dword_4E794C / dword_4E8CEC;
        sub_D8C80(chr);
        sub_DC110(p);
        if (chr->unk094 || sub_1B6A80(chr))
            statAddWeapon(3, chr->index, chr->unk094, tickSeconds());
        if (chr->unk080)
            statAdd(37, chr->index, tickSeconds());
        if (dword_7DE30C == 7) {
            int rank = chr->rank;
            if (rank == 1)
                statAdd(42, chr->index, tickSeconds());
            else if (rank == dword_7A2958 + sub_356940())
                statAdd(43, chr->index, tickSeconds());
        }
        sub_1BDE40(chr);
        if (chr->index >= g_numPlayers && (!netIsActive() || sub_358560(p)) && !(chr->flags2C & 4))
            sub_15EAE0(p);
    }
}

/* the matrix of a character that turns about its own place (?) */
void sub_D9080(Prop *p, Vec3 *pos, void *matrix)
{
    void *m = p->obj->mtx + S32(p->obj->bones, 0x54) * 16;
    if (p->room & 0xFFFF) {
        Vec3 v;
        if (pos) {
            v.x = pos->x;
            v.y = pos->y;
            v.z = pos->z;
        } else {
            v.x = p->pos.x;
            v.y = p->pos.y;
            v.z = p->pos.z;
        }
        sub_1534E0(matrix, v.x, v.y, v.z, p->heading * 0.017453292f);
        sub_153650(matrix, m);
    }
}


/* finds the ground under a character */
struct Wall *sub_D9130(Prop *p)
{
    Chr *chr = p->chr;
    struct Wall *surface = 0;
    Prop *on = 0;
    Vec3 pos;
    float y;
    pos.x = p->pos.x;
    pos.y = p->pos.y + 2.01f;
    pos.z = p->pos.z;
    y = sub_C3B10(p->roomNum, &pos, 0.0f, &surface, &on, 0);
    if (y != -3.4028235e38f) {
        chr->floorHeight = y;
        chr->unkC00 = surface;
        p->unk21C = surface;
        chr->unkC04 = on;
        if (chr->index >= g_numPlayers)
            chr->flags2C |= 0x800;
    }
    return chr->unkC00;
}


/* loads the models and sounds that a kind of character needs */
void sub_D7780(int type, int arg)
{
    int i, b = 0;
    if (!sub_D7640(type)) {
        sub_A5E40(dword_53A3C8[type].model);
        for (i = 0; i < 1; i++) {
            if ((&dword_53A3C8[type].model2)[i] == -1)
                break;
            sub_A5E40((&dword_53A3C8[type].model2)[i]);
        }
    }
    do {
        ChrSounds *s = sub_D76A0(type, b);
        sub_D76D0(s, type);
        for (i = 0; i < s->num00; i++)
            sub_45590(s->unk00[i]);
        for (i = 0; i < s->num24; i++)
            sub_45590(s->unk24[i]);
        if (byte_7DE455 != 10) {
            if (s->unk30[2] > 0)
                sub_45590(s->unk30[2]);
        } else {
            for (i = 0; i < 3; i++)
                if (s->unk30[i] > 0)
                    sub_45590(s->unk30[i]);
        }
        b++;
    } while (b < dword_53A3C8[type].unk12);
    if (!sub_D7640(type)) {
        for (i = 0; i < 6; i++) {
            int model = sub_D7280part(i, arg);
            if (model != -1)
                sub_A5E40(model);
        }
    } else {
        for (i = 0; i < 6; i++) {
            int model = sub_D7280part(i, arg);
            if (model != -1)
                sub_166950(model, 0x800);
        }
    }
    switch (type) {
    case 69:
        sub_45590(1233);
        break;
    case 70:
    case 100:
        sub_45590(1233);
        sub_45590(1272);
        sub_45590(1273);
        sub_45590(1274);
        sub_45590(1277);
        sub_45590(1278);
        sub_45590(1279);
        break;
    case 40:
        sub_45590(1378);
        sub_45590(1482);
        sub_45590(1377);
        sub_45590(5032);
        sub_45590(5033);
        sub_45590(5034);
        sub_45590(5035);
        sub_45590(1384);
        sub_45590(1379);
        sub_45590(1386);
        break;
    case 44:
        sub_45590(5032);
        sub_45590(5033);
        sub_45590(5034);
        sub_45590(5035);
        sub_45590(5036);
        sub_45590(5037);
        sub_45590(5038);
        sub_45590(5039);
        break;
    case 54:
    case 96:
    case 98:
        if (byte_7DE455 == 10) {
            sub_45590(1236);
            sub_45590(1237);
        }
        sub_45590(1238);
        sub_45590(1239);
        sub_45590(1243);
        sub_45590(1244);
        break;
    default:
        if (sub_D6DD0(type)) {
            if (byte_7DE455 == 10) {
                sub_45590(1242);
                sub_45590(1241);
                sub_45590(1240);
            }
            sub_45590(1243);
            sub_45590(1244);
        }
        break;
    }
}

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float yawOf(Vec3 *way)
{
    return (float)atan2(way->x, way->z);
}

#define SQ(x) ((x) * (x))
#define SUM_SQ(x, y, z) (SQ(x) + SQ(y) + SQ(z))
#define TO_FLOAT(x) ((float)(x))
#define LENGTH(x, y, z) TO_FLOAT(sqrt(SUM_SQ(x, y, z)))
#define DOT(a, b) ((a).x * (b).x + (a).y * (b).y + (a).z * (b).z)

/* moves a place with the ground a character stands on, when that belongs to a prop that moved since the last tick: along the first edge of the wall,
   and across it by the old distance; the heading turns as the edge did. The old places of the corners follow the wall's points */
void sub_D9230(int player, Vec3 *pos, float *heading)
{
    Chr *chr = &g_chrs[player];

    if (chr->unkC04 && dword_4E7944 > 0) {
        Wall *wall = chr->unkC00;
        Vec3 *old = (Vec3 *)&wall->points[wall->numPoints];
        Vec3 was, now, away;

        was.x = old[0].x - old[1].x;
        was.y = old[0].y - old[1].y;
        was.z = old[0].z - old[1].z;
        now.x = wall->points[0].pos.x - wall->points[1].pos.x;
        now.y = wall->points[0].pos.y - wall->points[1].pos.y;
        now.z = wall->points[0].pos.z - wall->points[1].pos.z;
        if ((was.x != 0.0f || was.y != 0.0f || was.z != 0.0f) && (now.x != 0.0f || now.y != 0.0f || now.z != 0.0f)) {
            float inv = 1.0f / (float)sqrt(DOT(was, was));
            float along, dist, sq;

            was.x = inv * was.x;
            was.y = inv * was.y;
            was.z = inv * was.z;
            now.x = inv * now.x;
            now.y = inv * now.y;
            now.z = inv * now.z;
            away.x = pos->x - old[1].x;
            away.y = pos->y - old[1].y;
            away.z = pos->z - old[1].z;
            along = DOT(away, was);
            away.x -= along * was.x;
            away.y -= along * was.y;
            away.z -= along * was.z;
            dist = LENGTH(away.x, away.y, away.z);
            pos->x = along * now.x + wall->points[1].pos.x;
            pos->y = along * now.y + wall->points[1].pos.y;
            pos->z = along * now.z + wall->points[1].pos.z;
            sq = DOT(away, away);
            if (sq > 0.0000001f) {
                float scale = divSqrt(1.0f, sq);

                away.x = scale * away.x;
                away.y = scale * away.y;
                away.z = scale * away.z;
            }
            pos->x += dist * away.x;
            pos->y += dist * away.y;
            pos->z += dist * away.z;
            *heading += (yawOf(&now) - yawOf(&was)) * 57.295776f;
        }
    }
}

/* the capsule of a character: its two ends and its radius */
void sub_D9510(Chr *chr, Vec3 *top, Vec3 *bottom, float *radius)
{
    Prop *prop = chr->prop;

    if (prop->unk032 == 2) {
        Mtx turn;
        sub_A14B0(&turn, prop, 1, 0);
        top->x = chr->neckPos.x;
        top->y = chr->neckPos.y;
        top->z = chr->neckPos.z;
        top->x += turn.m[1][0] * 0.5f;
        top->y += turn.m[1][1] * 0.5f;
        top->z += turn.m[1][2] * 0.5f;
        bottom->x = top->x - CHR_HEIGHT(chr) * turn.m[1][0];
        bottom->y = top->y - CHR_HEIGHT(chr) * turn.m[1][1];
        bottom->z = top->z - CHR_HEIGHT(chr) * turn.m[1][2];
        if (radius)
            *radius = CHR_RADIUS(chr);
    } else {
        float x = prop->pos.x, y = prop->pos.y, z = prop->pos.z;
        float high = y + (prop->centre.y + prop->unk1C0.y);
        float low = prop->centre.y + y - prop->unk1C0.y;
        float height = high - low;
        if (absFloat(y - low) < 0.7f) {
            if (top) {
                top->x = x;
                top->y = CHR_HEIGHT(chr) + y;
                top->z = z;
            }
            if (bottom) {
                bottom->x = x;
                bottom->y = y;
                bottom->z = z;
            }
        } else {
            if (top) {
                top->x = prop->centre.x + x;
                top->y = high - height * 0.2f;
                top->z = prop->centre.z + z;
            }
            if (bottom) {
                bottom->x = prop->centre.x + x;
                bottom->y = low;
                bottom->z = prop->centre.z + z;
            }
        }
        if (radius)
            *radius = CHR_RADIUS(chr);
    }
}

/* may a character be aimed at (?) */
int sub_DA220(Chr *chr)
{
    __int64 flags;
    if (chr->type48 == 21 && !(chr->flags10 & ((__int64)0x80 << 32)))
        return 0;
    flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
    if ((flags & 2) && chr->index >= g_numPlayers)
        return 0;
    return 1;
}

/* objFromId, inlined */
static __forceinline Prop *propStillThere(unsigned int *id)
{
    if (*id) {
        Prop *p = PROP_FROM_ID(*id);
        if (p->id == *id)
            return p;
        *id = 0;
    }
    return 0;
}

/* a character starts again with nothing: at the beginning of a level, and when it comes back. toNode: it belongs to the path node next to it */
void sub_DA2A0(Chr *chr, int toNode)
{
    Prop *prop = chr->prop;
    int i;

    sub_D7BC0(chr);
    prop->health = prop->maxHealth;
    prop->unk2B4 = 0x80000000;
    prop->flags |= 0x40001071;
    prop->flags09C |= 2;
    chr->armour = 0.0f;
    chr->campTime = 0.0f;
    chr->aim.x = 0.0f;
    chr->aim.y = 0.0f;
    chr->aim.z = 0.0f;
    chr->limbsOff = 0;
    chr->handler = 0;
    chr->unk090 = 0;
    chr->flags24 = 1;
    chr->unk9C0 = 0;
    chr->unkA5C = 0;
    chr->unkA54 = 0;
    chr->campTick = 0;
    chr->flagsA08 = 0;
    chr->unk9FC = 1.0f;
    if (RANDOM() > 0.5f)
        chr->unk9FC *= -1.0f;
    if (byte_7DE456 == 9)
        chr->unkA88 = 1.0f;
    chr->unk9E8 = 0.0f;
    chr->setup = 0;
    chr->unkA90 = 0.0f;
    chr->unkA94 = 0.0f;
    chr->unkA8C = 0;
    if (toNode) {
        if (g_pathNodes)
            chr->node = sub_9BCF0(&prop->pos, 0.0f);
        else
            chr->node = 1;
    }
    chr->unk684 = -1;
    chr->unk9AC = 0;
    chr->unk9A8 = 0;
    chr->flagsAC0 = 0;
    chr->unk9CC = 0.0f;
    if (byte_7DE455 == 10) {
        chr->flags10 = 2;
        chr->flags18 = 0;
    } else {
        chr->flags10 = 0;
        chr->flags18 = 2;
    }
    chr->flagsAA8 = 2;
    chr->flagsAB0 = 0;
    chr->flagsAB8 = 0;
    chr->state = 0;
    chr->nextState = 0;
    chr->prevState = 0;
    chr->stateTime = 0.0f;
    chr->flags28 = 0;
    chr->flags2C = 0;
    chr->unkAF4 = 0.0f;
    chr->unkB04 = sub_350DC0(chr);
    chr->target = 0;
    chr->unkAE8 = 0;
    chr->unkAF0 = 0;
    chr->unkADC = 0;
    chr->unkAE0 = 0.0f;
    chr->unkAE4 = 0.0f;
    chr->unkAD4 = 2.5f;
    chr->unkB44 = 60.0f;
    chr->turnSpeed = 0.0f;
    chr->unkB30 = 0.0f;
    chr->unkB34 = 0.0f;
    chr->unkB3C = 0.0f;
    chr->unkB48 = 0.0f;
    chr->unkB4C = 0.0f;
    chr->unkB70 = 3.4028235e38f;
    chr->unkBAC = 0;
    chr->unkBB0 = 0;
    chr->unk9C8 = 0;
    chr->unk030.x = prop->pos.x;
    chr->unk030.y = prop->pos.y;
    chr->unk030.z = prop->pos.z;
    chr->shotPos.x = prop->pos.x;
    chr->shotPos.y = prop->pos.y;
    chr->shotPos.z = prop->pos.z;
    chr->neckHeight = 0.0f;
    F32(chr, 0xB54) = 0.0f;
    F32(chr, 0xB58) = 0.0f;
    F32(chr, 0xB5C) = 0.0f;
    chr->noiseTick = -999;
    chr->unkB64 = -1;
    chr->unkB6C = 0;
    chr->unkB68 = -999;
    chr->unkB6E = 0;
    chr->moveStopped = 1;
    chr->floorHeight = 3.4028235e38f;
    chr->unkC00 = 0;
    chr->unkC04 = 0;
    chr->unkC14 = 0;
    chr->unkB1C = 0.0f;
    chr->moveHitChr = 0;
    chr->lastChrHit = -1;
    chr->unkC10 = 0;
    chr->unkBE0 = -1;
    chr->unkBEC = 0;
    chr->unkB88.x = prop->pos.x;
    chr->unkB88.y = prop->pos.y;
    chr->unkB88.z = prop->pos.z;
    chr->unkE5C = 0;
    chr->unk088 = 0;
    chr->unk08C = 0;
    if (chr->index >= g_numPlayers) {
        chr->def = 0;
        if (byte_7DE455 != 10)
            chr->def = &unk_7356E8;
    }
    chr->shots = 0;
    if (propStillThere(&chr->unkC08))
        sub_17BF70((int *)chr);
    memset(chr->unkE78, 0, sizeof(chr->unkE78));
    chr->unkB78 = chr->unkB74 = chr->unkB04 * 0.002f;
    prop->obj->slot[0].pos.x = 0.0f;
    prop->obj->slot[0].pos.y = 0.0f;
    prop->obj->slot[0].pos.z = 0.0f;
    prop->obj->slot[0].prevPos.x = 0.0f;
    prop->obj->slot[0].prevPos.y = 0.0f;
    prop->obj->slot[0].prevPos.z = 0.0f;
    prop->obj->slot[0].anim = 0;
    prop->obj->slot[1].pos.x = 0.0f;
    prop->obj->slot[1].pos.y = 0.0f;
    prop->obj->slot[1].pos.z = 0.0f;
    prop->obj->slot[1].prevPos.x = 0.0f;
    prop->obj->slot[1].prevPos.y = 0.0f;
    prop->obj->slot[1].prevPos.z = 0.0f;
    prop->obj->slot[1].anim = 0;
    if (byte_7DE455 == 10) {
        switch (chr->unk044) {                          /* how it moves and turns, by kind */
        case 3:
            chr->unkB14 = 6.25f;
            chr->unkAD0 = 6.25f;
            chr->turnLimit = 2.5f - RANDOM() * 0.5f;
            chr->unkB24 = 0.25f;
            chr->unkB2C = 6.5f;
            chr->unk9BC = 0.866f;
            break;
        case 0:
            chr->unkB14 = 6.25f;
            chr->unkAD0 = 6.25f;
            chr->turnLimit = 2.5f - RANDOM() * 0.5f;
            chr->unkB24 = 0.25f;
            chr->unkB2C = 6.5f;
            chr->unk9BC = 0.866f;
            break;
        case 1:
            chr->unkAD0 = chr->unkB14 = RANDOM() + 2.25f;
            chr->turnLimit = RANDOM() + 1.0f;
            chr->unkB24 = 0.25f;
            chr->unkB2C = 4.5f;
            chr->unk9BC = 0.4f;
            break;
        case 2:
            chr->unkB14 = 5.0f;
            chr->unkAD0 = 5.0f;
            chr->turnLimit = 2.5f;
            chr->unkB24 = 0.25f;
            chr->unkB2C = 6.0f;
            chr->unk9BC = 0.25f;
            break;
        }
        if (dword_79094C == 5 && chr->type48 == 66)
            chr->unkB2C = 0.1f;
    } else {
        chr->unkB14 = sub_350CF0(chr->type48);
        chr->unkAD0 = sub_350CF0(chr->type48);
        chr->turnLimit = flt_53C4F8[chr->type48].unk04;
        chr->unkB24 = flt_53C4F8[chr->type48].unk08;
        chr->unkB2C = (chr->unkB14 * 360.0f) / (dword_4E8CEC * 4.712389f);
        chr->unkB2C = (chr->unkB14 * 360.0f) / (dword_4E8CEC * 4.712389f);     /* twice in the original */
        chr->unk9BC = 0.7f;
    }
    for (i = 0; i < 6; i++)
        chr->limbModels[i] = sub_D7280part(i, chr->unk04A);
    if (!chr->hat)
        chr->hat = 0;                                /* does nothing */
    sub_15E090(chr->index);
    for (i = 0; i < 4; i++) {
        if (emitterValid(chr->fx.emitters[i]))
            emitterRelease(chr->fx.emitters[i]);
    }
    chr->fx.flags &= ~4;
    chr->unkAC8 = -1;
    chr->step = 0;
    chr->unkAD8 = 0.0f;
}

/* a character model that comes with the level (guess) */
static __forceinline int modelComesWithLevel(ModelInfo *info)
{
    if (!(g_gameFlags & 0x40) && dword_79094C != 100 && dword_79094C != 56 && (byte_7DE455 == 10 || dword_79094C == 102))
        return info->flags & 0x2000000;
    return 0;
}

/* a character model that comes with the level, and is not there yet (guess) */
static __forceinline int modelIsMissing(int model)
{
    ModelInfo *info = &dword_791D4C[word_78B860[model]];

    return modelComesWithLevel(info) && !info->header;
}

/* make a character: at a path node, when there is one, or at x, y, z. skin: which of its textures or heads (guess), below 0: any */
Prop *sub_DAC30(int type, int look, int index, float x, float y, float z, float heading, int node, int unused, int skin)
{
    Vec3 pos, turn;
    int model, load, i;
    int at = -1;
    Prop *prop;
    Chr *chr;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    model = dword_53A3C8[type].model;
    turn.x = 0.0f;
    turn.y = heading;
    turn.z = 0.0f;
    load = modelIsMissing(model);
    if (node > -1) {
        PathNode *place = sub_9CCA0(node);

        if (place) {
            turn.y = place->heading;
            prop = propCreate(model, &place->pos, &turn, 0, 0);
            if (place->flags & 0x800)
                at = sub_9CC40(place->index);
            else
                at = pathGetNodeNum(place);
        } else
            prop = propCreate(model, &pos, &turn, 0, 0);
    } else
        prop = propCreate(model, &pos, &turn, 0, 0);
    if (!prop)
        return 0;
    if (sub_D7640(type))
        sub_D73B0(type, look, load);
    prop->flags |= 0x161;
    if (index < g_numPlayers)
        prop->flags |= 0x10000000;
    prop->obj->shownParts |= 0xE000;
    prop->maxHealth = 1.0f;
    prop->unk074 = prop->obj;
    prop->unk0A4 = 0;
    prop->chr = &g_chrs[index];
    chr = prop->chr;
    chr->prop = prop;
    chr->index = index;
    chr->type48 = type;
    chr->unk04A = look;
    chr->unk044 = 0;
    chr->unkE8C = -1;
    chr->lipSync = 0;
    chr->sound = 0;
    chr->unkB9C = 1;
    chr->unkB94 = -999.0f;
    if (byte_7DE455 == 10) {
        if (index >= g_numPlayers) {
            if (sub_D6D00(look))
                chr->unk044 = 1;
            else if (sub_D6DD0(look))
                chr->unk044 = 3;
            else if (look == 78)
                chr->unk044 = 2;
        }
    } else
        chr->def = &unk_7356E8;
    chr->team = 0;
    chr->name = (int)sub_3D7B0(sub_2BE650(type, skin));
    memset(chr->kills, 0, sizeof(chr->kills) + sizeof(chr->unkA50));
    chr->unkA52 = 0;
    chr->unkA64 = 0;
    chr->rank = 0;
    chr->time = 0;
    chr->lives = 0;
    if (dword_7DE474)
        chr->score = dword_7DE474;
    chrFxInit(&chr->fx, chr);
    chr->node = at;
    sub_DA2A0(chr, at == -1);
    if (index >= g_numPlayers)
        prop->flags &= ~1;
    chr->size = chr->fullSize = sub_8E5F0(prop->def->header);
    dword_53A3C8[chr->type48].unk1C = chr->size * 1.8f;
    if (dword_53A3C8[chr->type48].unk1C > 2.2f)
        dword_53A3C8[chr->type48].unk1C = 2.2f;
    dword_53A3C8[chr->type48].unk20 = chr->size;
    dword_53A3C8[chr->type48].unk24 = chr->size * 0.5f;
    dword_53A3C8[chr->type48].unk28 = chr->size;
    chr->neckPos.x = prop->pos.x;
    chr->neckPos.y = dword_53A3C8[chr->type48].unk1C + prop->pos.y;
    chr->neckPos.z = prop->pos.z;
    if (dword_53A3C8[chr->type48].unk12 > 1) {
        if (skin < 0)
            skin = syncRand() % (dword_53A3C8[chr->type48].unk12 - 1);
        if (type == 0)
            skin = 1;
        prop->obj->shownParts = 1 << skin;
        chr->unkC0D = skin;
    }
    if (dword_79094C != 101 && !(g_gameFlags & 0x20000000)) {
        for (i = 0; i < 1; i++) {                       /* a list with one place in the original, too */
            struct ObjModel *other;

            if ((&dword_53A3C8[type].model2)[i] == -1)
                break;
            other = sub_9F490(prop, (&dword_53A3C8[type].model2)[i]);
            if (!other)
                break;
            (&prop->obj->unk008)[i] = other;
        }
    }
    switch (prop->obj->skeleton->type) {               /* how it stands at first */
    case 0:
    case 1:
    case 21:
    case 124:
        if (chr->index < g_numPlayers)
            sub_966E0(prop->obj, 38, 2.0f);
        else
            sub_966E0(prop->obj, 37, 1.0f);
        break;
    case 39:  sub_966E0(prop->obj, 204, 1.0f); break;
    case 51:  sub_966E0(prop->obj, 205, 1.0f); break;
    case 52:  sub_966E0(prop->obj, 206, 1.0f); break;
    case 53:  sub_966E0(prop->obj, 207, 1.0f); break;
    case 76:  sub_966E0(prop->obj, 166, 1.0f); break;
    case 84:  sub_966E0(prop->obj, 246, 1.0f); break;
    case 94:  sub_966E0(prop->obj, 245, 1.0f); break;
    case 69:  sub_966E0(prop->obj, 163, 1.0f); break;
    case 128: sub_966E0(prop->obj, 164, 1.0f); break;
    case 71:  sub_966E0(prop->obj, 240, 1.0f); break;
    case 77:  sub_966E0(prop->obj, 168, 1.0f); break;
    case 75:  sub_966E0(prop->obj, 167, 1.0f); break;
    case 85:  sub_966E0(prop->obj, 247, 1.0f); break;
    case 86:  sub_966E0(prop->obj, 248, 1.0f); break;
    case 120: sub_966E0(prop->obj, 253, 1.0f); break;
    case 122: sub_966E0(prop->obj, 254, 1.0f); break;
    }
    if (dword_79094C == 101)
        chr->hat = 0;
    return prop;
}

/* one vertex of a strip in a model part, as vtxUnpackPos4 gives it */
typedef struct StripVertex {
    Vec3  pos;
    int   flags;                /* 1: it makes a triangle with the two before it */
} StripVertex;

/* the first number of a strip and what follows it */
typedef struct StripHeader {    /* 16 bytes */
    int   bits;                 /* 0x7FFF: number of vertices, 0x8000: the last strip, 0x10000: begins with the other side */
    int   unk04[3];
} StripHeader;

char *vtxGetPos(void *fmt, void *vb, void *range);
char *vtxGetExtra(void *fmt, void *vb, void *range);
void vtxUnpackPos4(float *out, void *fmt, void *in);
int  sub_475C0(float *from, float *way, float *min, float *max);
int  sub_49200(Vec3 *from, Vec3 *dir, Vec3 *centre, float square, Vec3 *pos, Vec3 *normal);
extern int dword_7356E0;            /* the part of a character that a ray hit */

/* the two formats of vtxUnpackPos4: how far to the next position */
#define NEXT_POSITION(model, in) if ((model)->flags & 0x10) (in) += 8; else (in) += 16
/* the same for the numbers of the matrices, which are as large in both: the original asks for the format all the same.
   In the shader (register, 0 at -32); 0, 8 and 16: the part before, the one behind, its own */
#define MATRIX_PLACE(model, extra) ((model)->flags & 0x10 ? *(int *)(extra) * 2 + 64 : *(int *)(extra) * 2 + 64)

/* vtxUnpackPos4, inlined */
static __forceinline void unpackVertex(StripVertex *v, ObjModel *model, void *in)
{
    if (model->flags & 0x10) {
        short *packed = in;

        v->pos.x = packed[0] * (1.0f / 1024) + model->origin.x;
        v->pos.y = packed[1] * (1.0f / 1024) + model->origin.y;
        v->pos.z = packed[2] * (1.0f / 1024) + model->origin.z;
        v->flags = packed[3] | 0x3F800000;
    } else {
        int *whole = in;

        ((int *)v)[0] = whole[0];
        ((int *)v)[1] = whole[1];
        ((int *)v)[2] = whole[2];
        ((int *)v)[3] = whole[3];
    }
}

/* a vertex of a model part to where the character stands: with the matrix of its part, or of the one before or behind it */
static __inline void sub_D6AA0(RoomMesh *part, Vec3 *v, float *matrices, int which, RoomMesh *parent, RoomMesh *child)
{
    if (!part->type) {
        matTransformPoint(matrices + part->matrix * 16, v);
    } else {
        switch (which) {
        case 0:
            matTransformPoint(matrices + parent->matrix * 16, v);
            break;
        case 8:
            matTransformPoint(matrices + child->matrix * 16, v);
            break;
        case 16:
            matTransformPoint(matrices + part->matrix * 16, v);
            break;
        }
    }
}

/* the head of a strip: number of corners, whether it is the last one, and which side is in front */
#define READ_STRIP() bits = strip->bits; count = bits & 0x7FFF; last = bits & 0x8000; front = !(bits & 0x10000);

/* does a ray hit a character? flags & 1: only its capsule; & 2: the triangles of its parts, otherwise the capsules round them; & 0x20: type 70 is a
   ball. to: the end of the way. Returns 1, the place and the normal, and the part in dword_7356E0 */
int sub_D9760(Prop *p, Vec3 *from, Vec3 *way, Vec3 *to, int endless, Vec3 *pos, Vec3 *normal, int flags)
{
    ObjInst *obj = p->obj;
    ObjModel *model = obj->model;
    RoomMesh *parts = (RoomMesh *)model - model->numParts;
    Chr *chr = p->chr;
    Vec3 bestPos = { 0.0f, 0.0f, 0.0f }, bestNormal = { 0.0f, 1.0f, 0.0f };
    Vec3 low, high, centre;
    float best = 3.4028235e38f;
    int bestPart = 0, head = 0, i;

    if ((flags & 0x20) && chr->type48 == 70) {
        float radius = chr->unk9E0;

        centre.x = chr->prop->pos.x + chr->unk9DCf;
        centre.y = chr->prop->pos.y;
        centre.z = chr->prop->pos.z;
        return sub_49200(from, way, &centre, radius * radius, pos, normal);
    }
    if (!(flags & 1) && (p->flags & 0x200000)) {
        Vec3 start, dir, at, n;
        Mtx turn, back;
        Vec3 *half = &p->unk1C0;             /* half the size of its box */

        if (p->flags & 0x100)
            return 0;
        low.x = (p->centre.x + p->pos.x) - half->x;
        low.y = p->pos.y + p->centre.y - half->y;
        low.z = p->pos.z + p->centre.z - half->z;
        high.x = (half->x + p->pos.x) + p->centre.x;
        high.y = (p->centre.y + half->y) + p->pos.y;
        high.z = p->pos.z + p->centre.z + half->z;
        if (!endless && ((low.x > from->x && low.x > to->x) || (from->x > high.x && to->x > high.x)
                || (low.y > from->y && low.y > to->y) || (from->y > high.y && to->y > high.y)
                || (low.z > from->z && low.z > to->z) || (from->z > high.z && to->z > high.z)))
            return 0;
        if (!sub_475C0(&from->x, &way->x, &low.x, &high.x))
            return 0;
        start.x = from->x - p->pos.x;                   /* the ray as the character sees it */
        start.y = from->y - p->pos.y;
        start.z = from->z - p->pos.z;
        dir.x = way->x;
        dir.y = way->y;
        dir.z = way->z;
        sub_153440(&turn, p->heading * 0.017453292f);
        sub_1530E0(&back, &turn);
        matTransformPoint(&back, &start);
        matTransformPoint(&back, &dir);
        for (i = 0; i < model->numParts; i++) {
            RoomMesh *part = parts + i;
            RoomMesh *parent = part->parent >= 0 ? &parts[part->parent] : 0;
            RoomMesh *child = part->child >= 0 ? &parts[part->child] : 0;
            PartCapsule *c = (PartCapsule *)part->box2;

            if (c) {
                Vec3 a, b;                      /* the ends of a capsule */

                a.x = c->a.x;
                a.y = c->a.y;
                a.z = c->a.z;
                b.x = c->b.x;
                b.y = c->b.y;
                b.z = c->b.z;
                matTransformPoint(obj->mtx + c->partA * 16, &a);
                matTransformPoint(obj->mtx + c->partB * 16, &b);
                if (sub_48FE0(&start, &dir, &a, &b, c->radius, &at, &n)) {
                    if (flags & 2) {
                        ModelSurface *surface;

                        for (surface = part->unk60[0]; surface->last >= 0; surface++) {
                            StripHeader *strip = (StripHeader *)part->unk00[0][0] + surface->unk04;
                            char *in = vtxGetPos(model, part, surface);
                            char *extra = vtxGetExtra(model, part, surface);
                            int bits, count, last, front;

                            READ_STRIP()
                            for (;;) {
                                StripVertex v[3];
                                StripVertex *now;
                                int left, k, next, which;

                                vtxUnpackPos4(&v[0].pos.x, model, in);
                                NEXT_POSITION(model, in);
                                which = MATRIX_PLACE(model, extra);
                                NEXT_NUMBER(model, extra);
                                sub_D6AA0(part, &v[0].pos, obj->mtx, which, parent, child);
                                vtxUnpackPos4(&v[1].pos.x, model, in);
                                NEXT_POSITION(model, in);
                                which = MATRIX_PLACE(model, extra);
                                NEXT_NUMBER(model, extra);
                                sub_D6AA0(part, &v[1].pos, obj->mtx, which, parent, child);
                                if (count > 2) {
                                    now = &v[2];
                                    k = 0;
                                    left = count - 2;
                                    do {
                                        StripVertex *first, *second, *third;

                                        unpackVertex(now, model, in);
                                        NEXT_POSITION(model, in);
                                        which = MATRIX_PLACE(model, extra);
                                        NEXT_NUMBER(model, extra);
                                        sub_D6AA0(part, &now->pos, obj->mtx, which, parent, child);
                                        third = now;            /* the oldest one makes room for the next */
                                        first = &v[k];
                                        next = (k + 1) % 3;
                                        k = next;
                                        second = &v[next];
                                        now = first;
                                        if (third->flags & 1) {
                                            if (front) {
                                                StripVertex *other = second;

                                                second = third;
                                                third = other;
                                            }
                                            if (sub_477B0(&start, &dir, &first->pos, &second->pos, &third->pos, &at, &n)) {
                                                float x = at.x - start.x, y = at.y - start.y, z = at.z - start.z;
                                                float d = z * z + y * y + x * x;

                                                if (best > d) {
                                                    bestPos.x = at.x;
                                                    bestPos.y = at.y;
                                                    bestPos.z = at.z;
                                                    bestNormal.x = n.x;
                                                    bestNormal.y = n.y;
                                                    bestNormal.z = n.z;
                                                    best = d;
                                                    bestPart = i;
                                                }
                                            }
                                            front = 1 - front;
                                        } else
                                            front = !(strip->bits & 0x10000);
                                    } while (--left);
                                }
                                if (last)
                                    break;
                                strip++;
                                READ_STRIP()
                            }
                        }
                    } else {
                        int isHead = obj->bones->nodes[i] == 4;

                        if (isHead || !head) {                  /* the head goes before everything else */
                            float x = at.x - start.x, y = at.y - start.y, z = at.z - start.z;
                            float d;

                            head = isHead;
                            d = z * z + y * y + x * x;
                            if (isHead || best > d) {
                                bestPos.x = at.x;
                                bestPos.y = at.y;
                                bestPos.z = at.z;
                                bestNormal.x = n.x;
                                bestNormal.y = n.y;
                                bestNormal.z = n.z;
                                best = d;
                                bestPart = i;
                            }
                        }
                    }
                }
            }
        }
        if (best < 3.4028235e38f) {
            if (pos) {
                pos->x = bestPos.x;
                pos->y = bestPos.y;
                pos->z = bestPos.z;
                matTransformPoint(&turn, pos);
                pos->x += p->pos.x;
                pos->y += p->pos.y;
                pos->z += p->pos.z;
            }
            if (normal) {
                float scale = 1.0f / (float)sqrt(bestNormal.z * bestNormal.z + bestNormal.y * bestNormal.y + bestNormal.x * bestNormal.x);

                normal->x = bestNormal.x * scale;
                normal->y = bestNormal.y * scale;
                normal->z = bestNormal.z * scale;
                matTransformPoint(&turn, normal);
            }
            dword_7356E0 = bestPart;
            return 1;
        }
        return 0;
    }
    {
        Vec3 a, b;
        float radius;

        sub_D9510(chr, &a, &b, &radius);
        return sub_48FE0(from, way, &b, &a, radius, pos, normal);
    }
}
