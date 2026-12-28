/* 0xB9270-0xBC670: what a hit does to a character: the damage left after armour, difficulty and game rules, taken from
   the health, the shaking, sounds and statistics that go with it, and the death. sub_BB6C0 is the way in for every kind of prop;
   sub_BC140 to sub_BC520 are variants that single characters have as their Prop.onHit. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "types.h"
#include "actors.h"
#include "weapons.h"
#include "game.h"
#include "effects.h"
#include "sound.h"
#include "maths.h"
#include "random.h"
#include "randomSigned.h"
#include "rooms.h"
#include "modes.h"
#include "cpu.h"
#include "text.h"
#include "level.h"
#include "model.h"
#include "net.h"
#include "physics.h"
#include "propparts.h"
#include "shots.h"
#include "hits.h"
#include "scenes.h"
#include "rules.h"
#include "chrcalls.h"
#include "worldcalls.h"
#include "contact.h"


/* what a gun does, 60 bytes, by Damage.unk24. The zones are those of sub_B93E0 */
typedef struct GunDamage {
    int   perSecond;            /* 0x00 1 = damage per second */
    float falloff;              /* 0x04 sub_B9720 */
    float player[3];            /* 0x08 to a player in story mode, by zone */
    float story[3];             /* 0x14 to others in story mode */
    float other[3];             /* 0x20 in the other modes */
    float unk2C, unk30;         /* 0x30 sub_B9920 */
    float unk34;                /* 0x34 to things and ragdolls */
    float push;                 /* 0x38 */
} GunDamage;
ASSERT_SIZE(GunDamage, 60);

/* bit of a part in ObjInst.shownParts */
#define PART_BIT(model, part) (*(int *)((char *)((RoomMesh *)(model) + ((part) - (model)->numParts)) + 0x5C))

extern int   dword_732DF0;              /* props that the running step of an explosion has seen in more than one room */
extern Prop *dword_732D50[40];
extern int dword_6D6130, dword_6D6134;
extern GunDamage dword_4DAD48[31];      /* the count is what fits, as in dword_4DDAE8; no loop shows it */
extern float flt_4DACE8[3], flt_4DACF4[15];     /* health by difficulty and by strength */
extern float flt_4DAD30, flt_4DAD34;
extern float flt_4DAD38[3], flt_732DF4[3], flt_4DAD44;
extern float dword_4DB928[];
extern Vec3  unk_732E00;

void  sub_124D00(ChrFx *fx, Damage *hit);
void  sub_13A1D0(int controller, float amount);
void  sub_13AB10(int player, Vec3 *dir);
int   sub_208AC0(Damage *hit);
void  statAddVersus(int stat, int player, int opponent, float value);
void *sub_D76A0(int type, int variant);
Prop *sub_C3570(Prop *prop, Vec3 *dir, Vec3 *pos, float force, int part);
void  sub_D7370(Prop *prop);
void  sub_228C80(int kind, Damage *hit);
void  sub_239590(Chr *a, Chr *b, int kind);
void  sub_120220(ChrFx *fx, float a, float b);
void  sub_160020(Prop *prop, int a, Damage *hit);
void  sub_25B350(Prop **pp);
int   sub_222340(Damage *hit);
int   sub_35C870(Damage *hit);
int   sub_35CC10(Damage *hit, int life);
void  sub_22DD10(Damage *hit);
void  sub_165010(Damage *hit);
void  sub_22C3A0(Prop *prop, Chr *chr);
void  sub_CF440(Player *player, Chr *chr);
void  sub_12DFB0(Chr *chr);
void  sub_15DB20(Damage *hit);
void  sub_2B24E0(Prop *prop);
void  sub_FD7E0(Overlay *overlay);
int   sub_A4CA0(Prop *p);
void  sub_A8AA0(Prop *p, float seconds);
int   rayHitGetTex(void);
int   sub_DCFB0(void);
struct Fx *sub_108250(struct Fx **, int, int tex, int, Vec3 *pos, Vec3 *dir, int colour, int colour2);
void  sub_A8EF0(Prop *p);


static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* lo to hi, both included; the ends come up half as often */
#define RANDOM_ROUND(lo, hi) ((int)((syncRand() * 2.3283064e-10f) * ((hi) - (lo)) + 0.5f) + (lo))

void sub_B91F0(Damage *s)
{
    memset(s, 0, sizeof(Damage));
    s->unk14 = -1;
    s->type = -1;
    s->unk24 = -1;
    s->unk44 = -1;
    s->unk48 = 0;
    s->unk1C = -1;
}

void shotDefFromShooter(Damage *s, int *a)
{
    s->attacker = s->weapon = (Prop *)a[67];
    s->type = s->unk14 = a[0];
    s->unk24 = a[2];
    s->unk0C = (Prop *)a[66];
    s->unk10 = (Chr *)a[65];
    s->unk3C = a[3];
    s->unk54 = F32(a, 244);
}

/* how far and how long the screen of a player who was hit is tinted(?) */
static void sub_B9270(int type, Player *player, float amount)
{
    if (type <= -1) {
        player->unkFBC = amount < 0.25f ? amount * 4.0f : 1.0f;
        player->unkFC0 = 0.7f;
    } else if (type == 23) {
        player->unkFBC = amount * 5.0f;
        player->unkFC0 = 0.95f;
    } else {
        player->unkFBC = dword_4DEB28[type].unk10;
        player->unkFC0 = dword_4DEB28[type].unk14;
    }
}

/* may this character shout when it dies? */
static int sub_B9300(Chr *chr)
{
    if (chr->fx.flags & 0x40000)
        return 0;
    if (dword_79094C == 9 && chr->def && chr->def->team == 'BRGW')
        return 0;
    return 1;
}

/* statistics for a hit */
static void sub_B9340(Damage *hit, Chr *chr, Chr *from)
{
    if (from && hit->type != 23) {
        if (hit->type == 0) {
            statAdd(14, from->index, 1.0f);
            statAdd(29, chr->index, 1.0f);
        } else {
            statAddVersus(3, chr->index, from->index, 1.0f);
            statAddVersus(2, from->index, chr->index, 1.0f);
            if (hit->type != -1 && !(damageTypeGetFlags(hit->type) & 0x80000) && (hit->unk3C & 0x100))
                statAdd(63, from->index, 1.0f);
        }
    }
}

/* which of the three damages of a gun a part of the body gets: 0 head, 1 body, 2 legs (guess) */
static int sub_B93E0(int part)
{
    if (part > 0 && part < 20) {
        switch (part) {
        case 13: case 14: case 15: case 16: case 17: case 18:
            return 2;
        case 3: case 4:
            return 0;
        case 0: case 1: case 2: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
            return 1;
        }
    }
    return 1;
}

/* 1 if the hit does nothing */
static int sub_B9430(Damage *hit)
{
    Chr *chr = hit->target->chr, *from = 0;

    if (hit->weapon && hit->weapon->kind == 8)
        from = hit->weapon->chr;
    if (hit->type != 21 && byte_7DE455 != 10 && from && from != chr && hit->weapon == hit->attacker && (g_gameFlags & 1)
        && from->team == chr->team) {
        statAdd(26, from->index, 1.0f);
        statAdd(32, chr->index, 1.0f);
        if (!(g_gameFlags & 8))
            return 1;
    }
    if (hit->target->player && dword_6D612C && !dword_6D6130)
        return 1;
    if (chr->unkAD4 > 0.0f && byte_7DE455 != 10 && !(hit->unk40 & 2))
        return 1;
    if (sub_59E00(hit->target, 0x20000000000000ui64))
        return 1;
    return 0;
}

/* a player was hit */
void sub_B9510(Damage *hit)
{
    Player *player = hit->target->player;
    Prop *screen;
    float push, scale;

    if ((player->state & 0x10100)
        || ((player->state & 0x2000) && (screen = sub_36CF00(player)) && screen->data && (U8(screen->data, 0x1A) & 2))) {
        hit->amount = 0.0f;
        return;
    }
    if (hit->direction && hit->unk14)
        sub_13AB10(player->num, hit->direction);
    else if (hit->attacker && hit->attacker->kind == 8) {
        Vec3 dir;
        float x, y, z;

        if (hit->position) {
            x = hit->position->x;
            y = hit->position->y;
            z = hit->position->z;
        } else {
            x = player->unk0A8;
            y = player->unk0AC;
            z = player->unk0B0;
        }
        dir.x = x - hit->attacker->pos.x;
        dir.y = y - hit->attacker->pos.y;
        dir.z = z - hit->attacker->pos.z;
        sub_13AB10(player->num, &dir);
    }
    if (player->controller >= 0)
        sub_13A1D0(player->controller, hit->amount);
    sub_B9270(hit->type, player, hit->amount);
    if (hit->unk24 != -1 && hit->direction && player->state == 2 && !(player->flags & 0x50)) {
        push = dword_4DAD48[hit->unk24].push;
        if (dword_4DAD48[hit->unk24].perSecond == 1)
            push = (1.0f / dword_4E8CEC) * dword_4E794C * push;
        player->unk0F4.x = hit->direction->x;
        player->unk0F4.y = hit->direction->y;
        player->unk0F4.z = hit->direction->z;
        scale = push * 0.7f;
        player->unk0F4.x = player->unk0F4.x * scale;
        player->unk0F4.y = player->unk0F4.y * scale;
        player->unk0F4.z = player->unk0F4.z * scale;
        if (!(syncRand() & 1)) {
            push = push * hit->amount * 0.45f;
            playerSetShake(player, 0.7f, push, push);
        }
    }
    if (dword_6D612C)
        hit->amount = 0.0f;
}

/* how much less a gun does at a distance(?): its falloff to the power of the root of dist */
float sub_B9720(int gun, int type, float dist)
{
    float scale = 1.0f, falloff;

    if (gun == -1)
        return scale;
    if (type != 23) {
        falloff = dword_4DAD48[gun].falloff;
        if (falloff != 1.0f && dist > 0.0f) {
            double v;
            dist = (float)sqrt(dist);
            v = pow(falloff, dist);
            scale = (float)v;
        }
    }
    return scale;
}

/* damage of a gun to a character */
float sub_B9790(Prop *target, int gun, int type, float dist, Damage *hit)
{
    Chr *chr = target->chr;
    int zone = 1;
    float amount;

    if (hit->unk24 == -1)
        return hit->amount;
    if (dword_6D6134 == 1)
        return 0.0f;
    if (type != -1 && !(hit->unk40 & 8)) {
        zone = sub_B93E0(target->obj->bones->nodes[sub_D6A80()]);
        if (zone == 0) {
            if (sub_278040(chr))
                zone = 1;
            else if ((chr->def->flags58 & 0x4000000) && !hit->weapon->player) {
                hit->unk44 = 0;
                zone = 1;
            }
        }
    }
    if (byte_7DE455 == 10) {
        if (target->player)
            amount = sub_B9720(gun, type, dist) * dword_4DAD48[gun].player[zone];
        else if (sub_3520B0(&chr->ragdoll))
            amount = sub_B9720(gun, type, dist) * dword_4DAD48[gun].unk34;
        else
            amount = sub_B9720(gun, type, dist) * dword_4DAD48[gun].story[zone];
    } else
        amount = sub_B9720(gun, type, dist) * dword_4DAD48[gun].other[zone];
    if (dword_4DAD48[gun].perSecond == 1)
        amount = (1.0f / dword_4E8CEC) * dword_4E794C * amount;
    return amount;
}

float sub_B9920(int gun, int a, float b)
{
    float r = 0.0f;
    if (gun != -1)
        r = sub_B9720(gun, a, b) * dword_4DAD48[gun].unk30;
    return r;
}

/* damage of a gun to a thing */
float sub_B9960(int gun, int type, float dist)
{
    float amount = 0.0f;

    if (gun != -1) {
        amount = sub_B9720(gun, type, dist) * dword_4DAD48[gun].unk34;
        if (dword_4DAD48[gun].perSecond == 1)
            amount = (1.0f / dword_4E8CEC) * dword_4E794C * amount;
    }
    return amount;
}

/* health of a player */
float sub_B99D0(void)
{
    float scale = 1.0f;

    if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000))
        scale = gameModeGetCurrentDef()->items[0].unk04;
    if (byte_7DE455 == 10)
        return scale * flt_4DACE8[byte_7DE457];
    return flt_4DAD30 * scale;
}

/* health of a character by its strength(?) */
float sub_B9A30(Prop *prop)
{
    Chr *chr = prop->chr;

    if (dword_79094C == 100)
        return flt_4DACF4[chr->def->unk4E];
    if (byte_7DE455 == 10 && g_numPlayers > 1 && chr->type48 != 3532)
        return flt_4DACF4[chr->unkB04 - 1] * 1.5f;
    return flt_4DACF4[chr->unkB04 - 1];
}

/* health of a character */
float sub_B9A90(Prop *prop)
{
    Chr *chr = prop->chr;
    float scale = 1.0f, extra;

    if (g_gameFlags & 0x40) {
        if (chr->def && chr->def->unk16 < sub_230670())
            scale = gameModeGetCurrentDef()->items[chr->def->unk16].unk04;
    } else if ((g_gameFlags & 0x8000000) && chr->index < sub_230670())
        scale = gameModeGetCurrentDef()->items[chr->index].unk04;
    if (byte_7DE455 == 10)
        return sub_B9A30(prop) * scale;
    if (chr->index < g_numPlayers) {
        if (!byte_7DE457)
            scale *= 1.5f;
        return flt_4DAD30 * scale;
    }
    extra = ((15 - chr->unkB04) * (1.0f / 15.0f)) * 0.5f;
    return (((8.0f - sub_350CF0(chr->type48)) * 0.125f) * 2.0f + flt_4DAD34 + extra) * scale;
}

float difficultyValueA(void)
{
    if (byte_7DE455 == 10)
        return flt_4DAD38[byte_7DE457];
    return flt_4DAD44;
}

float difficultyValueB(void)
{
    if (byte_7DE455 == 10)
        return flt_732DF4[byte_7DE457];
    return flt_4DAD44;
}

static __forceinline int playAt(int sound, Vec3 *pos)
{
    SoundRequest request;
    sub_45390(&request);
    request.pos.x = pos->x;
    request.pos.y = pos->y;
    request.hasPos = 1;
    request.id = sound;
    request.pos.z = pos->z;
    return sub_45820(&request);
}

/* sound of a few models when they break */
void sub_B9C00(Prop *prop)
{
    switch (prop->modelNum) {
    case 160:
        playAt(RANDOM_ROUND(3459, 3462), &prop->pos);
        break;
    case 48: case 50:
        playAt(1667, &prop->pos);
        break;
    }
}

/* a character who had to live has died: tells the players, and the mission has failed */
static void sub_B9D00(Chr *chr)
{
    int i;
    PlayerView *view;

    for (i = 0; i < sub_1CDAE0(); i++) {
        if (chr->def->type == 'PARP')
            sub_12D350(i, 4, sub_3D7B0(5699), 1.6f);
        else
            sub_12D350(i, 4, sub_3D7B0(5700), 1.6f);
        if (i >= 0 && i < 4 && g_players && (view = g_players[i].view))
            sub_FD7E0(overlayGet(view->num));
    }
    dword_7DE45C |= 0x10000;
    sub_67450(0);
}

static __forceinline void showParts(Prop *p, int parts)
{
    p->obj->shownParts |= parts;
}

/* lets a broken prop, or the one that is left in its place, explode a moment later. The callers give the
   amount of the damage where 23, a type of damage, is expected (?) */
static void sub_B9DC0(Prop *prop, int other, int amount)
{
    float delay;

    if (!(prop->flags09C & 1) && !(prop->flags09C & 0x1000))
        return;
    if (amount == 23)
        delay = randomFloat() * 0.1f + 0.05f;
    else
        delay = randomFloat() * 0.01f + 0.05f;
    if (prop->unk20C) {
        if (!(prop->flags09C & 0x2000) && other) {
            if (prop->unk20C->modelNum == 4)
                return;
            prop->unk20C->unk0AC = prop->unk0AC;
            if (prop->unk20C->obj->model->numParts >= 4 && sub_A4CA0(prop))
                showParts(prop->unk20C, 0x10);
            else if (sub_A4CA0(prop))
                showParts(prop->unk20C, 8);
            sub_A8AA0(prop->unk20C, delay);
        } else
            sub_A8AA0(prop, delay);
    } else
        sub_A8AA0(prop, delay);
}

/* throws out a few pieces of model 661 */
void sub_B9F00(Vec3 *pos, Vec3 *dir, int a, int count, float unused, int unused2)
{
    int i;
    Vec3 rot, away, at, force;
    int tex = rayHitGetTex();
    int colour = sub_DCFB0();

    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    away.x = 0.0f - dir->x;
    away.y = 0.0f - dir->y;
    away.z = 0.0f - dir->z;
    away.x = (0.0f - away.x) * 0.606f + away.x;
    away.y = (1.0f - away.y) * 0.606f + away.y;
    away.z = (0.0f - away.z) * 0.606f + away.z;
    away.x *= 3.0f;
    away.y *= 3.0f;
    away.z *= 3.0f;
    sub_108250(0, a, tex, 1, pos, &away, colour, colour);
    for (i = 0; i < count; i++) {
        Prop *p = sub_A6EC0(1, 661, pos, &rot, 0, 0);
        p->body = sub_16C170(p, 2);
        if (!p->body) {
            propFree(p);
            return;
        }
        sub_172760(p->body, p, 9, 22, 0);
        at.x = randomSigned();
        at.y = randomSigned();
        at.z = randomSigned();
        at.x *= 0.2f;
        at.y *= 0.2f;
        at.z *= 0.2f;
        at.x = p->unk1C0.x * at.x;
        at.y = p->unk1C0.y * at.y;
        at.z = p->unk1C0.z * at.z;
        force.x = randomSigned();
        force.y = randomSigned();
        force.z = randomSigned();
        force.x *= 2000.0f;
        force.y *= 2000.0f;
        force.z *= 2000.0f;
        force.x += away.x * 500.0f;
        force.y += away.y * 500.0f;
        force.z += away.z * 500.0f;
        sub_171100(p->body, &at, &force);
        sub_AE240(p, 5.0f, 8);
    }
}

/* story mode: takes the hit off the armour and then off the health */
void sub_BA230(Damage *hit)
{
    Chr *chr = hit->target->chr;
    float amount;

    if ((dword_7DE45C & 0x2000000) && hit->target && hit->target->player)
        hit->amount = 0.0f;
    if (hit->target->player)
        sub_B9510(hit);
    if (sub_124C70((char *)chr))
        sub_124D00(&chr->fx, hit);
    amount = hit->amount;
    if (amount >= chr->armour)
        amount = chr->armour;
    if (hit->unk3C & 0x200000)
        amount = 0.0f;
    chr->armour -= amount;
    hit->amount -= amount;
    chr->unkB44 = 0.0f;
    chr->unkB48 = hit->amount;
    hit->target->health -= hit->amount;
    if (hit->target->health < 0.0f)
        hit->target->health = 0.0f;
}

/* the same in the other modes */
static void sub_BA310(Damage *hit)
{
    Chr *chr = hit->target->chr, *from = 0;
    int resist = sub_350D40(chr);
    float amount;

    if (hit->weapon && hit->weapon->kind == 8)
        from = hit->weapon->chr;
    if (hit->target->player && (g_gameFlags & 0x1000000) && !sub_DC250(hit->type))
        hit->amount = dword_4DB928[hit->target->player->settings->handicap] * hit->amount;
    if (resist) {
        if (damageTypeGetFlags(hit->type) & 0x800) {
            if (resist & 2)
                hit->amount = 0.0f;
            if (resist & 8)
                hit->amount *= 4.0f;
            if (resist & 4)
                hit->amount *= 0.5f;
        } else if (hit->type == 26 || hit->type == 47) {
            if (resist & 0x10)
                hit->amount = 0.0f;
            if (resist & 0x20)
                hit->amount *= 4.0f;
        }
    }
    if (from && (from->fx.flags & 0x800))
        hit->amount *= 4.0f;
    if (hit->target->player)
        sub_B9510(hit);
    if (hit->weapon && hit->weapon->kind == 8 && chr && !hit->target->player)
        hit->amount *= chr->unkB04 * 0.1f + 0.2f;
    if (byte_7DE455 == 3) {
        if ((hit->weapon && !hit->weapon->player) || (hit->attacker && !hit->attacker->player))
            hit->amount *= 0.25f;
        if (chr->team == 1 && chr->index >= g_numPlayers)
            hit->amount *= 0.8f;
    }
    if (byte_7DE456 == 18 && hit->target == dword_7DE320)
        hit->amount *= 0.5f;
    if (hit->amount > 0.0f && (g_gameFlags & 4)) {
        if ((hit->weapon && (hit->weapon->kind == 8 || hit->weapon->kind == 0x200))
            || (hit->attacker && (hit->attacker->kind == 8 || hit->attacker->kind == 0x200))) {
            chr->armour = 0.0f;
            hit->amount = hit->target->health;
        }
    }
    amount = hit->amount;
    if (amount >= chr->armour)
        amount = chr->armour;
    chr->armour -= amount;
    hit->amount -= amount;
    hit->target->unk1D4 = dword_7DE318;
    hit->target->armour = chr->armour;
    chr->unkB44 = 0.0f;
    chr->unkB48 = hit->amount;
    if (hit->target->player && (byte_7DE456 != 12 || !((1 << chr->index) & dword_7A2BC8)))
        hit->target->player->unk156C = 0.2f;
    hit->target->health -= hit->amount;
    if (hit->target->health < 0.0f)
        hit->target->health = 0.0f;
    if (hit->type == 25 && hit->attacker != hit->target && hit->attacker && hit->attacker->kind == 8) {
        if (hit->unk24 == 21)
            hit->attacker->health += hit->amount * 0.35f;
        else
            hit->attacker->health += hit->amount * 0.7f;
        hit->attacker->health = hit->attacker->health > hit->attacker->maxHealth ? hit->attacker->maxHealth : hit->attacker->health;
    }
    if (byte_7DE456 == 14 && hit->attacker != hit->target && hit->attacker && hit->attacker->kind == 8) {
        if (hit->unk24 == 21)
            hit->attacker->health += hit->amount * 0.35f;
        else
            hit->attacker->health += hit->amount * 0.7f;
        hit->attacker->health = hit->attacker->health > hit->attacker->maxHealth ? hit->attacker->maxHealth : hit->attacker->health;
    }
}

/* one of the sounds a character of a type makes when hit */
void sub_BA700(int type, int variant, float pitch, Vec3 *pos)
{
    char *voice = sub_D76A0(type, variant);
    int count = S32(voice, 0x38);

    if (count > 0) {
        SoundRequest r;
        float volume = dword_7E71F0;
        int   delay = (int)(dword_4E8CEC * 0.33f);
        int   sound = ((short *)voice)[syncRand() % (unsigned int)count];
        sub_45390(&r);
        r.hasPos = 1;
        r.id = sound;
        r.delay = delay;
        r.volume = volume;
        r.range = 25.0f;
        r.unk14 = pitch;
        r.pos.x = pos->x;
        r.pos.y = pos->y;
        r.pos.z = pos->z;
        sub_45820(&r);
    }
}

/* the same when it dies */
void sub_BA7D0(int type, int variant, float pitch, Vec3 *pos)
{
    char *voice = sub_D76A0(type, variant);
    int count = S32(voice, 0x3C);

    if (count > 0) {
        SoundRequest r;
        int   sound = ((short *)(voice + 0x24))[syncRand() % (unsigned int)count];
        float volume = dword_7E71F0 * 1.5f;
        int   delay = (int)(dword_4E8CEC * 0.33f);
        sub_45390(&r);
        r.hasPos = 1;
        r.id = sound;
        r.delay = delay;
        r.volume = volume;
        r.range = 30.0f;
        r.unk14 = pitch;
        r.pos.x = pos->x;
        r.pos.y = pos->y;
        r.pos.z = pos->z;
        sub_45820(&r);
    }
}

/* sounds of a hit */
static void sub_BA8A0(Damage *hit)
{
    Chr *chr = hit->target->chr;
    Vec3 pos;

    if (chr->flags10 & 0x100000000)
        return;
    switch (hit->type) {
    case 0:
        if (hit->position) {
            if (sub_D6DD0(chr->unk04A))
                sub_46AB0(3506, 20.0f, 1.0f, hit->position);
            else
                sub_46AB0(RANDOM_ROUND(3411, 3414), 20.0f, 1.0f, hit->position);
        }
        break;
    case 1:
        if (hit->position)
            sub_46AB0(RANDOM_ROUND(3416, 3418), 20.0f, 1.0f, hit->position);
        break;
    case 2:
        if (hit->position)
            sub_21BB0(RANDOM_ROUND(349, 350), 20.0f, hit->position);
        break;
    }
    if ((chr->fx.flags & 4) && !chr->unk08C) {
        if (dword_7DE318 - chr->unk088 > dword_4E8CEC * 5.0f) {
            chr->unk08C = 1;
            chr->unk088 = dword_7DE318;
            sub_D82F0(chr, 2);
        }
    } else if (hit->target->health > 0.0f) {
        if (!chr->unk08C && dword_7DE318 - chr->unk088 > dword_4E8CEC * 0.5f) {
            chr->unk088 = dword_7DE318;
            if (sub_B9430(hit)) {
                sub_45CF0(chr, &pos);
                sub_217B0(3425, &pos);
            } else if (!(chr->fx.flags & 0x40000)) {
                sub_45CF0(chr, &pos);
                sub_BA700(chr->type48, chr->unkC0D, 1.0f / (chr->size / chr->fullSize), &pos);
            }
        }
    } else {
        chr->unk088 = dword_7DE318;
        chr->unk08C = 0;
        dword_72F5F0 = -1;
        if (sub_B9300(chr))
            sub_BA7D0(chr->type48, chr->unkC0D, 1.0f / (chr->size / chr->fullSize), sub_A5A60(chr->prop));
    }
}

/* a character is killed */
void sub_BABA0(Damage *hit)
{
    char  text[256];
    float dist;
    Chr  *chr = hit->target->chr, *from;
    int   i;

    if (chr->flags24 & 8) {
        if (hit->target->player && hit->target->player->prevState == 4 && !(hit->target->player->flags & 0x800))
            sub_D5480(hit);
        return;
    }
    if (!sub_35CC10(hit, hit->target->life))
        return;
    if (netIsActive())
        sub_17BF70((int *)chr);
    if ((g_gameFlags & 0x40) && chr->prop && !chr->prop->player)
        sub_22DD10(hit);
    chr->armour = 0.0f;
    hit->target->health = 0.0f;
    if (sub_278040(chr)) {
        if (hit->weapon && hit->weapon->player)
            sprintf(text, sub_3D7B0(5701), chr->name);
        else
            sprintf(text, sub_3D7B0(5702), chr->name);
        for (i = 0; i < sub_1CDAE0(); i++)
            sub_12D350(i, 4, text, 1.6f);
        dword_7DE45C |= 0x10000;
        sub_67450(0);
    } else if (chr->def->type == '4WAY')
        sub_B9D00(chr);
    if (byte_7DE455 != 10)
        sub_165010(hit);
    if (hit->weapon && hit->weapon->kind == 8 && hit->weapon != hit->target) {
        from = hit->weapon->chr;
        sub_644D0(from, chr->index, 1);
        if (hit->weapon->player) {
            if (hit->type == 0)
                statAdd(95, hit->weapon->player->num, 1.0f);
            if (byte_7DE455 == 9 && byte_7DE456 != 10)
                sub_12E3B0(hit->weapon->player->controller, dword_4E8CEC * 2 + 64);
            if ((g_gameFlags & 0x40) && dword_7DE470 == 19)
                sub_22C3A0((Prop *)hit->unk0C, chr);
            else
                sub_CF440(hit->weapon->player, chr);
            if (hit->weapon->player->flags & 0x20)
                statAdd(72, hit->weapon->player->num, 1.0f);
            if (hit->weapon->health <= 0.0f)
                statAdd(94, hit->weapon->player->num, 1.0f);
            else {
                float x = hit->target->pos.x - hit->weapon->pos.x;
                float y = hit->target->pos.y - hit->weapon->pos.y;
                float z = hit->target->pos.z - hit->weapon->pos.z;
                dist = x * x + y * y + z * z;
                if (dist < 9.0f)
                    statAdd(91, hit->weapon->player->num, 1.0f);
                if (dist > 900.0f) {
                    if (hit->weapon->player->flags & 0x20)
                        statAdd(93, hit->weapon->player->num, 1.0f);
                    else
                        statAdd(92, hit->weapon->player->num, 1.0f);
                }
            }
        }
        sub_12DFB0(from);
        if (hit->type == 0 && hit->target->player)
            statAdd(96, hit->target->player->num, 1.0f);
        if (hit->weapon && hit->attacker && hit->attacker->kind == 0x400000 && hit->weapon->kind == 8) {
            if (hit->weapon->player) {
                statAdd(87, hit->weapon->player->num, 1.0f);
                if ((g_gameFlags & 1) && from->team == chr->team)
                    statAdd(89, hit->weapon->player->num, 1.0f);
            }
            if (hit->target->player)
                statAdd(88, hit->target->player->num, 1.0f);
        }
        if (byte_7DE456 == 9) {
            Chr *killer = hit->weapon->chr;
            killer->unkA88 += 0.5f;
            killer->unkA88 = killer->unkA88 > 1.0f ? 1.0f : killer->unkA88;
        }
    } else {
        if (byte_7DE456 == 12)
            sub_1252C0(&chr->fx, 1.0f, hit->weapon);
        if (hit->weapon && hit->weapon->kind != 8)
            sub_644D0(0, chr->index, 1);
        else
            sub_644D0(chr, chr->index, 1);
        if (byte_7DE455 == 9 && byte_7DE456 != 10 && hit->weapon && hit->weapon->player)
            sub_12E3B0(hit->weapon->player->controller, dword_4E8CEC * 2 + 64);
    }
    if (hit->target->player)
        sub_D5480(hit);
    else
        sub_15DB20(hit);
    if (byte_7DE456 == 10)
        sub_2B24E0(chr->prop);
    hit->target->life++;
}

/* a shot that takes a part of the body off */
static void sub_BB090(Damage *hit)
{
    Chr *chr = hit->target->chr, *from = 0;
    Prop *part;
    int zone;

    if (hit->weapon && hit->weapon->kind == 8)
        from = hit->weapon->chr;
    if (hit->type <= -1)
        return;
    if (!hit->direction)
        hit->direction = &unk_732E00;
    if (hit->unk44 == -1) {
        if (hit->type == 23)
            hit->unk44 = syncRand() % 20;
        else
            hit->unk44 = ((int *)S32(hit->target->obj->bones, 0x5C))[sub_D6A80()];
    }
    switch (hit->unk44) {       /* 0 head, 1 body, 2 and 3 arms, 4 legs (guess) */
    case 11: case 12:
        zone = 2;
        break;
    case 7: case 8:
        zone = 3;
        break;
    case 5: case 6: case 9: case 10:
        zone = 1;
        break;
    case 3: case 4:
        zone = 0;
        break;
    case 13: case 14: case 15: case 16: case 17: case 18:
        zone = 4;
        break;
    default:
        zone = -1;
        break;
    }
    switch (zone) {
    case 1:
        if (!hit->weapon || !hit->weapon->player)
            break;
    case 0:
        if (hit->type == 21 || (chr->def->flags58 & 0x40000))
            break;
        if (zone == 0 && hit->target && hit->target->chr->hat && hit->target->chr->hat->data)
            S32(hit->target->chr->hat->data, 0x48) = 1;
        if ((hit->unk40 & 4) && !(hit->amount > hit->target->health))
            break;
        part = sub_C3570(hit->target, hit->direction, hit->position, hit->unk34, 0);
        if (part) {
            sub_D7370(part);
            if (hit->target->chr->unk044 == 1)
                hit->target->health = 0.0f;
            if (from) {
                statAdd(23, from->index, 1.0f);
                if (hit->type == 0)
                    statAdd(24, from->index, 1.0f);
                if (from->prop && from->prop->player && from->prop->player->controller >= 0)
                    sub_164A30(43);
            }
            statAdd(30, chr->index, 1.0f);
            if (from && hit->type == 0) {
                statAdd(31, chr->index, 1.0f);
                if ((g_gameFlags & 0x40) && (dword_7DE470 == 0 || dword_7DE470 == 1 || dword_7DE470 == 2) && hit->weapon && hit->weapon->player)
                    sub_228C80(1, hit);
            } else {
                if ((g_gameFlags & 0x40) && (dword_7DE470 == 0 || dword_7DE470 == 1 || dword_7DE470 == 2) && hit->weapon && hit->weapon->player)
                    sub_228C80(0, hit);
            }
        }
        break;
    case 2:
        if (hit->weapon && byte_7DE455 == 10) {
            part = sub_C3570(hit->target, hit->direction, hit->position, hit->unk34, 1);
            if (part) {
                sub_D7370(part);
                if (from)
                    statAdd(25, from->index, 1.0f);
                if ((g_gameFlags & 0x40) && (dword_7DE470 == 0 || dword_7DE470 == 1 || dword_7DE470 == 2) && hit->weapon->player)
                    sub_228C80(2, hit);
            }
        }
        break;
    case 3:
        if (hit->weapon && byte_7DE455 == 10) {
            part = sub_C3570(hit->target, hit->direction, hit->position, hit->unk34, 2);
            if (part) {
                sub_D7370(part);
                if (from)
                    statAdd(25, from->index, 1.0f);
                if ((g_gameFlags & 0x40) && (dword_7DE470 == 0 || dword_7DE470 == 1 || dword_7DE470 == 2) && hit->weapon->player)
                    sub_228C80(2, hit);
            }
        }
        break;
    }
    switch (hit->unk44) {
    case 0: case 1:
        hit->unk48 = 7;
        break;
    case 2: case 13: case 16:
        hit->unk48 = 1;
        break;
    case 9: case 10: case 11: case 12:
        hit->unk48 = 2;
        break;
    case 5: case 6: case 7: case 8:
        hit->unk48 = 3;
        break;
    case 3: case 4:
        hit->unk48 = 4;
        break;
    case 17: case 18:
        hit->unk48 = 5;
        break;
    case 14: case 15:
        hit->unk48 = 6;
        break;
    default:
        hit->unk48 = 0;
        break;
    }
    if (from && hit->type != 0 && hit->type != 21)
        sub_239590(from, chr, hit->unk44);
}

/* a character was hit */
static void sub_BB490(Damage *hit)
{
    Chr *chr = hit->target->chr, *from = 0;

    if (dword_7DE30C == 8)
        return;
    if (sub_C6140() && sub_C6140()->unk218 == 27)
        return;
    if (hit->weapon && hit->weapon->kind == 8)
        from = hit->weapon->chr;
    statAdd(27, chr->index, 1.0f);
    sub_B9340(hit, chr, from);
    if (hit->unk4C > 0.0f && hit->unk50 > 0.0f)
        sub_120220(&chr->fx, hit->unk4C, hit->unk50);
    if (sub_B9430(hit))
        return;
    chr->unk090 = hit->weapon ? hit->weapon->id : 0;
    if (hit->amount <= 0.0f && hit->type == 25 && (!chr->def || !(chr->def->flags58 & 0x40000)))
        return;
    if (!(chr->flags10 & 0x100000000))
        sub_BB090(hit);
    if ((chr->flags24 & 8) && chr->unk044 != 1) {
        if (hit->type > 0 && from)
            statAdd(12, from->index, 1.0f);
        return;
    }
    if (byte_7DE455 == 10) {
        if (from && !hit->weapon->player && !hit->target->player && hit->type != 21)
            hit->amount *= 0.3f;
        if (dword_6D6134 == 2)
            hit->amount *= 1000.0f;
        if (!hit->target->onHit)
            sub_BA230(hit);
        else
            hit->target->onHit(hit);
    } else {
        if (hit->target->onHit)
            hit->target->onHit(hit);
        else
            sub_BA310(hit);
    }
    if (!(chr->flags10 & 0x100000000) || chr->unk044 != 1)
        sub_BA8A0(hit);
    if (hit->target->health == 0.0f)
        sub_BABA0(hit);
    else if (chr->index >= g_numPlayers)
        sub_160020(hit->target, hit->unk48, hit);
    else if (hit->weapon && hit->target->player)
        sub_25B350((Prop **)hit);
}

/* takes a hit: every kind of prop */
void sub_BB6C0(Damage *hit)
{
    if (!dword_4E7944)
        return;
    if (!(hit->target->flags & 0x10) && !(hit->unk40 & 2))
        return;
    if (hit->target->modelNum == 196 && !sub_222340(hit))
        return;
    if (!(hit->type == 21 && hit->target->player && hit->target->player->controller >= 0) && !sub_35C870(hit))
        return;
    if (hit->weapon && hit->weapon->player && hit->weapon->kind == 8) {
        statAdd(79, hit->weapon->player->num, hit->amount);
        if (hit->target->body)
            statAdd(90, hit->weapon->player->num, 1.0f);
    }
    hit->target->flags018 |= 0x40;
    if (hit->target->kind == 8) {
        sub_BB490(hit);
        return;
    }
    if (((hit->target->def->flags & 0x8000000) || (!sub_64D10() && (hit->target->kind == 8 || hit->target->kind == 0x1000)))
        && (hit->target->flags & 1) && (hit->target->kind == 8 || hit->target->kind == 0x1000 || hit->target->health > 0.0f)
        && hit->unk24 == 26)
        hit->amount *= 10.0f;
    if (hit->target->onHit && hit->position)
        hit->target->onHit(hit);
    else
        hit->target->health -= hit->amount;
    if (hit->attacker && hit->target->health <= 0.0f)
        hit->target->unk214 = hit->attacker->id;
}

static __forceinline void boxAround(Vec3 *box, Vec3 *pos, Damage *b)
{
    box[0].x = pos->x - b->unk54;
    box[1].x = pos->x + b->unk54;
    box[0].y = pos->y - b->unk54;
    box[1].y = pos->y + b->unk54;
    box[0].z = pos->z - b->unk54;
    box[1].z = pos->z + b->unk54;
}

/* what stands between a prop and a place; dir: the way there, of which it takes 95%. The prop itself does not count */
static __forceinline Prop *blockedWay(Prop *prop, Vec3 *at, Vec3 *dir)
{
    int hidden = prop->flags & 0x60;
    Prop *found;

    prop->flags &= ~hidden;
    dir->x *= 0.95f;
    dir->y *= 0.95f;
    dir->z *= 0.95f;
    found = sub_88C60(prop->roomNum, at, dir, 0, 0, 0, 0, -7, 0, 0);
    prop->flags |= hidden;
    return found;
}

/* NONMATCHING: every instruction is there, 6 differ: eax and edx are exchanged at the first call.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (97, 119 and 150 runs the same, none different, 32 to 40% executed); on made-up records
   400 runs the same, 99% executed (evidence, not a verdict) */
/* one step of an explosion: blast says where it is, who made it, how far it reaches (unk54) and how strong it is (unk58). The work is spread:
   each call takes a fifth of the props, and after five calls it goes on weaker. age in seconds */
void sub_BB850(int *step, Damage *blast, float age)
{
    int   delay = (int)(dword_4E8CEC * 0.15f);
    int   ticks = (int)(dword_4E8CEC * age);
    int   first = 0, phase, n, i, k, j;
    int   rooms[32];
    Vec3  box[2];
    float amount;

    if (ticks >= delay && ticks < delay + dword_4E7944)
        sub_F4920(blast->position, 4.5f, blast->weapon);
    if (ticks < *step * (dword_4E8CEC / 10))
        return;
    phase = *step % 5;
    n = *step / 5;
    (*step)++;
    dword_732DF0 = 0;
    switch (n) {
    case 0:
        amount = blast->unk58;
        first = 1;
        break;
    case 1:
        amount = blast->unk58 * 0.15f;
        break;
    case 2:
        amount = blast->unk58 * 0.05f;
        break;
    default:
        amount = 0.0f;
        break;
    }
    amount *= randomFloat() * 0.2f + 0.8f;
    if (amount <= 0.0f)
        return;
    boxAround(box, blast->position, blast);
    n = bgFindRooms(0, box, rooms, 30);
    rooms[n++] = 213;
    for (i = 0; i < n; i++) {
        if (rooms[i] != 213 && *step == 1)
            sub_12A590(g_roomObjs[rooms[i]], blast, amount, box);
        for (k = 0; k < dword_7B54E0[rooms[i]]; k++) {
            Prop *prop = dword_7B5F00[rooms[i]][k];
            Vec3  at;
            int   hurt;

            if ((prop->flags & 0x80000000) || !(prop->flags & 0x10))
                continue;
            hurt = 0;
            if (prop->kind == 8) {
                Chr *chr = prop->chr;
                if (chr->flags18 & 0x10000)
                    continue;
                if ((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) && !((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 1)
                    && !(chr->flags10 & 0x4000000) && !phase) {
                    hurt = 1;
                    at.y = prop->pos.y + 1.5f;
                }
                if (netIsActive() && prop->player && !sub_3568C0(prop->player->num))
                    hurt = 0;
            } else if (prop->body) {
                if (phase == 1) {
                    hurt = 1;
                    at.y = prop->centre.y + prop->pos.y;
                }
            } else if (prop->unk088 % 5 == phase && prop->roomNum != 213) {
                hurt = 1;
                at.y = prop->centre.y + prop->pos.y;
            }
            if (n > 1 && prop->numRooms > 1) {
                for (j = 0; j < dword_732DF0; j++)
                    if (dword_732D50[j] == prop)
                        hurt = 0;
                if (!hurt)
                    continue;
                if (dword_732DF0 < 40)
                    dword_732D50[dword_732DF0] = prop;
                dword_732DF0++;
            }
            if (hurt) {
                Vec3  dir;
                float radius, sq, x, z;
                int   isChr;

                isChr = prop->kind == 8;
                radius = (isChr ? 0.66f : 1.0f) * blast->unk54;
                if (prop->modelNum == 196) {
                    Vec3 pos;
                    sub_2220E0(prop, &pos);
                    x = pos.x;
                    at.y = pos.y;
                    z = pos.z;
                    at.x = x;
                    at.z = z;
                } else {
                    x = prop->centre.x + prop->pos.x;
                    z = prop->centre.z + prop->pos.z;
                    at.x = x;
                    at.z = z;
                }
                if (isChr) {
                    int type = prop->chr->type48;
                    if (type == 70 || type == 100) {
                        Damage hit;
                        sub_B91F0(&hit);
                        hit.target = prop;
                        hit.weapon = blast->weapon;
                        hit.attacker = blast->attacker;
                        hit.unk14 = blast->unk14;
                        hit.type = blast->type;
                        hit.unk1C = blast->unk1C;
                        hit.amount = amount;
                        hit.position = blast->position;
                        hit.direction = &dir;
                        hit.unk40 = first;
                        hit.unk54 = blast->unk54;
                        sub_BB6C0(&hit);
                        break;
                    }
                    if (type == 66) {
                        at.y += 3.5f;
                        radius *= 1.5f;
                    }
                }
                dir.x = blast->position->x - x;
                dir.y = blast->position->y - at.y;
                dir.z = blast->position->z - z;
                sq = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
                if (sq < radius * radius) {
                    Prop *blocked = blockedWay(prop, &at, &dir);
                    if (!blocked) {
                        int    found = 0;
                        float  dist = (float)sqrt(sq);
                        float  part = dist / radius;
                        float  inv, power;
                        Vec3   way, unit, pos, normal;
                        Damage hit;

                        inv = dist > 0.0f ? 1.0f / dist : 100000.0f;
                        if (part < 0.0f)
                            part = 0.0f;
                        power = (1.0f - part * part) * amount;
                        way.x = 0.0f - dir.x;
                        way.y = 0.0f - dir.y;
                        way.z = 0.0f - dir.z;
                        if (prop->flags09C & 0x800000)
                            sub_12A590(prop, blast, amount, 0);
                        if (prop->kind != 8)
                            found = sub_919D0(prop->obj, blast->position, &way, 0, &pos, &normal, 0);
                        else {
                            float left = prop->health - power;
                            if (left < 0.25f)
                                power = absf(left) + power;
                        }
                        unit.x = way.x * inv;
                        unit.y = way.y * inv;
                        unit.z = way.z * inv;
                        sub_B91F0(&hit);
                        hit.target = prop;
                        hit.weapon = blast->weapon;
                        hit.attacker = blast->attacker;
                        hit.unk14 = blast->unk14;
                        hit.amount = power;
                        hit.type = blast->type;
                        hit.unk1C = blast->unk1C;
                        if (found) {
                            hit.position = &pos;
                            hit.unk2C = &normal;
                        } else
                            hit.position = blast->position;
                        hit.direction = &unit;
                        hit.unk34 = dist;
                        hit.unk40 = first;
                        sub_BB6C0(&hit);
                    }
                }
            }
        }
    }
}

void sub_BC140(Damage *hit)
{
    if (damageTypeGetFlags(hit->type) & 0x800)
        hit->amount = 0.0f;
    if (byte_7DE455 == 10)
        sub_BA230(hit);
    else
        sub_BA310(hit);
}

void sub_BC180(Damage *hit)
{
    if (hit->type == 26)
        hit->amount = 0.0f;
    if (byte_7DE455 == 10)
        sub_BA230(hit);
    else
        sub_BA310(hit);
}

void sub_BC1B0(Damage *hit)
{
    if ((damageTypeGetFlags(hit->type) & 0x800) || hit->type == 26)
        hit->amount = 0.0f;
    if (byte_7DE455 == 10) {
        hit->unk48 = 1;
        hit->amount *= 0.5f;
        sub_BA230(hit);
    } else
        sub_BA310(hit);
}

void sub_BC210(Damage *hit)
{
    if (byte_7DE455 == 10) {
        if ((hit->target->chr->def->flags58 & 0x10000) && (damageTypeGetFlags(hit->type) & 0x800))
            hit->amount = 0.0f;
        else if (byte_7DE455 == 10 && dword_79094C != 100 && hit->target && hit->attacker && hit->attacker->player) {
            if (hit->type == 6)
                hit->amount *= 0.1f;
            else {
                float limit = hit->target->maxHealth * 0.75f;
                hit->amount = limit < hit->amount ? limit : hit->amount;
            }
        }
        sub_BA230(hit);
    } else
        sub_BA310(hit);
}

void sub_BC2E0(Damage *hit)
{
    if (byte_7DE455 == 10) {
        if (S32(hit, 0x24) == 24) {
            F32(hit, 0x20) = 3.0f;
            sub_BA230(hit);
        }
    } else
        sub_BA310(hit);
}

void sub_BC310(Damage *hit)
{
    if (S32(hit, 0x24) == 25)
        sub_2649D0(hit->target);
    else
        F32(hit, 0x20) *= 0.5f;
    if (byte_7DE455 == 10)
        sub_BA230(hit);
    else
        sub_BA310(hit);
}

void sub_BC360(Damage *hit)
{
    if ((hit->weapon && hit->weapon->player) || (hit->attacker && hit->attacker->player))
        hit->amount *= 0.15f;
    else
        hit->amount = 0.0f;
    sub_BA230(hit);
}

void sub_BC3C0(Damage *hit)
{
    if (dword_79094C == 26 && hit->weapon && sub_D6EC0(hit->weapon->chr->unk04A))
        hit->amount *= 0.5f;
    else if ((hit->weapon && hit->weapon->player) || (hit->attacker && hit->attacker->player))
        hit->amount *= 0.15f;
    else
        hit->amount *= 0.06f;
    sub_BA230(hit);
    if (hit->target->health <= 0.0f)
        sub_B9D00(hit->target->chr);
}

/* no damage */
void sub_BC470(Damage *hit)
{
    hit->amount = 0.0f;
    if (byte_7DE455 == 10)
        sub_BA230(hit);
    else
        sub_BA310(hit);
}

/* always fatal */
void sub_BC4A0(Damage *hit)
{
    hit->amount = 10.0f;
    if (byte_7DE455 == 10)
        sub_BA230(hit);
    else
        sub_BA310(hit);
}

void sub_BC4D0(Damage *hit)
{
    hit->amount = 0.1f;
    if (damageTypeGetFlags(hit->type) & 0x800)
        hit->amount = 0.0f;
    if (byte_7DE455 == 10)
        sub_BA230(hit);
    else
        sub_BA310(hit);
}

void sub_BC520(Damage *hit)
{
    char text[256];
    Chr *chr;
    int i;

    if (hit->attacker && hit->attacker->player)
        hit->amount *= 0.2f;
    else if (dword_79094C != 6 || !sub_208AC0(hit))
        hit->amount *= 0.1f;
    if (byte_7DE455 == 10) {
        sub_BA230(hit);
        if (hit->target->health <= 0.0f) {
            chr = hit->target->chr;
            if (sub_278040(chr)) {
                if (hit->weapon && hit->weapon->player)
                    sprintf(text, sub_3D7B0(5701), chr->name);
                else
                    sprintf(text, sub_3D7B0(5702), chr->name);
                for (i = 0; i < sub_1CDAE0(); i++)
                    sub_12D350(i, 4, text, 1.6f);
                dword_7DE45C |= 0x10000;
                sub_67450(0);
            }
        }
    } else
        sub_BA310(hit);
}

/* a prop breaks: explosion, smoke and pieces, by its flags */
void sub_BC670(Prop *prop)
{
    Vec3 pos, up;
    int far = 0, i;

    pos.x = prop->centre.x + prop->pos.x;
    pos.y = prop->centre.y + prop->pos.y;
    pos.z = prop->centre.z + prop->pos.z;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if ((prop->flags09C & 4) && (!(prop->flags09C & 0x200000) || !(prop->health <= 0.0f))) {
        sub_EFBD0(1, 23, &pos, 0, prop->unk210, prop, 0.0f, 1);
        playAt(syncRand() % 6 + 3123, &pos);
    }
    if (prop->flags09C & 8)
        sub_100260(0, 21, sub_1CDAE0() != 1 ? 0x80000 : 0, &pos, 0, 0.0f);
    if (prop->flags09C & 0x10) {
        for (i = 0; i < 10; i++) {
            Fx *puff;
            if (i > 5)
                puff = sub_100AA0(0, 53, sub_1CDAE0() != 1 ? 0x80000 : 0, &pos, &up, 0.0f);
            else
                puff = sub_100AA0(0, 54, sub_1CDAE0() != 1 ? 0x80000 : 0, &pos, &up, 0.0f);
            fxSetBrightness(puff, syncRand() * 2.3283064e-10f);
        }
    }
    if ((prop->flags09C & 0x400000) || prop->handler[5])
        far = 1;
    if (prop->flags09C & 0x20)
        sub_AD510(0, &pos, &up, syncRand() % 6 + 6, prop->unk218, far);
    if (prop->flags09C & 0x1000000)
        sub_AD510(13, &pos, &up, syncRand() % 10 + 10, prop->unk218, far);
    if (prop->flags09C & 0x40)
        sub_AD510(1, &pos, &up, syncRand() % 8 + 8, prop->unk218, far);
    if (prop->flags09C & 0x80000)
        sub_AD510(8, &pos, &up, syncRand() % 8 + 8, prop->unk218, far);
    if (prop->flags09C & 0x80)
        sub_AD510(2, &pos, &up, syncRand() % 4 + 4, prop->unk218, far);
    if (prop->flags09C & 0x100)
        sub_AD510(3, &pos, &up, syncRand() % 8 + 8, prop->unk218, far);
    if (prop->flags09C & 0x200)
        sub_AD510(4, &pos, &up, syncRand() % 8 + 8, prop->unk218, far);
    if (prop->flags09C & 0x400)
        sub_AD510(5, &pos, &up, syncRand() % 8 + 8, prop->unk218, far);
    if (prop->flags09C & 0x4000)
        sub_AD510(9, &pos, &up, syncRand() % 8 + 8, prop->unk218, far);
    if (prop->flags09C & 0x8000)
        sub_AD510(10, &pos, &up, syncRand() % 8 + 8, prop->unk218, far);
    if (prop->flags09C & 0x10000)
        sub_AD510(11, &pos, &up, syncRand() % 8 + 8, prop->unk218, far);
    if (prop->flags09C & 0x20000)
        sub_AD510(12, &pos, &up, syncRand() % 8 + 8, prop->unk218, far);
    if (prop->flags09C & 0x2000000)
        sub_B9F00(&pos, &up, 1, syncRand() % 3 + 2, prop->unk218, far);
    sub_1129B0(prop);
    sub_B9C00(prop);
}

static __forceinline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

static __forceinline void vecSub(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

static __forceinline void vecNegate(Vec3 *out, Vec3 *v)
{
    out->x = 0.0f - v->x;
    out->y = 0.0f - v->y;
    out->z = 0.0f - v->z;
}

static __forceinline void vecAddScaled(Vec3 *out, Vec3 *a, float scale, Vec3 *b)
{
    out->x = scale * b->x + a->x;
    out->y = scale * b->y + a->y;
    out->z = scale * b->z + a->z;
}

static __forceinline void vecNormalize(Vec3 *v)
{
    float sq = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (sq > 1e-7f) {
        float inv = divSqrt(1.0f, sq);
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

/* the middle of a prop */
static __forceinline void middleOf(Prop *p, Vec3 *at)
{
    Vec3 *pos = &p->pos;

    at->x = pos->x + p->centre.x;
    at->y = pos->y + p->centre.y;
    at->z = pos->z + p->centre.z;
}

/* NONMATCHING: 2 of 156 instructions: one addition stands behind the store of the flag instead of in front. With p->pos.x written out for x alone every byte comes out;
   the original shows no second spelling, and sub_1832C0 has the same order of the sums from one plain spelling. All three written out so: the store is right, the sums turn.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (360, 360 and 359 runs the same, none different, 13% executed);
   on made-up records 800 runs the same, all of the code (evidence, not a verdict).
   Hits all props of a name from one place, with a random amount from lo to lo + range; those without a body get one of kind */
void sub_BCB00(int name, Vec3 *from, float lo, float range, int kind)
{
    Prop *list[10];
    Vec3 dir, pos;
    Damage hit;
    int n = propGroupList(name, list, 10);

    while (n) {
        Prop *p = list[--n];
        if (p) {
            if (!p->body && sub_167D20((int *)p->obj->model, -1)) {
                p->body = sub_16C170(p, 1);
                sub_172760(p->body, p, kind, -1, 0);
            }
            p->flags |= 0x10;
            middleOf(p, &dir);
            vecSub(&dir, &dir, from);
            vecNormalize(&dir);
            vecNegate(&dir, &dir);
            pos.x = p->unk1C0.x * dir.x + p->pos.x;
            pos.y = p->unk1C0.x * dir.y + p->pos.y;
            pos.z = p->unk1C0.x * dir.z + p->pos.z;
            vecAdd(&pos, &p->centre, &pos);
            sub_B91F0(&hit);
            hit.target = p;
            hit.amount = randomFloat() * range + lo;
            hit.unk14 = 23;
            hit.type = 23;
            hit.position = &pos;
            hit.unk2C = &dir;
            sub_BB6C0(&hit);
        }
    }
}

static __forceinline float wrapAngle(float a)
{
    return a - ((float)floor((a - -180.0f) * (1.0f / 360.0f))) * 360.0f;
}

#define SQ(x) ((x) * (x))

static float vecLength(Vec3 *v)
{
    float r = (float)sqrt((SQ(v->x)) + (SQ(v->y)) + (SQ(v->z)));
    return r;
}
static float propLength(Prop *p)
{
    float r = vecLength(&p->unk1C0);
    return r;
}

void sub_BCD80(Prop *prop, Prop *from, float yaw, float yawRange, float pitch, float pitchRange, float lo, float hi, int type)
{
    Vec3 dir, start, normal, pos;
    Damage hit;
    float a, b;

    b = ((randomFloat() + 1.0f) * 0.5f) * pitchRange + pitch;
    a = wrapAngle(b);
    b = ((randomFloat() + 1.0f) * 0.5f) * yawRange + yaw;
    b = wrapAngle(b);
    sub_153C60(&dir, a, b);
    vecNormalize(&dir);
    start.x = prop->centre.x + prop->pos.x;
    start.y = prop->centre.y + prop->pos.y;
    start.z = prop->centre.z + prop->pos.z;
    start.x -= vecLength(&prop->unk1C0) * dir.x;
    start.y -= vecLength(&prop->unk1C0) * dir.y;
    start.z -= vecLength(&prop->unk1C0) * dir.z;
    if (prop == sub_88C60(prop->roomNum, &start, &dir, 1, &pos, &normal, 0, ~prop->kind, 0, 0)) {
        sub_B91F0(&hit);
        hit.target = prop;
        hit.attacker = hit.weapon = from;
        hit.position = &pos;
        hit.unk2C = &normal;
        hit.direction = &dir;
        hit.amount = randomFloat() * (hi - lo) + lo;
        hit.type = type;
        sub_BB6C0(&hit);
    }
}

/* kills a character without a hit */
void sub_BD090(Prop *prop)
{
    Damage hit;

    prop->chr->unk090 = 0;
    sub_B91F0(&hit);
    hit.target = prop;
    hit.weapon = 0;
    hit.unk48 = 0;
    sub_BABA0(&hit);
}

/* a shot: works out its damage first */
void sub_BD0F0(Damage *hit)
{
    HeldGun *held;

    hit->amount = 0.0f;
    if (hit->unk24 != -1) {
        if (hit->target->kind == 8)
            hit->amount = sub_B9790(hit->target, hit->unk24, hit->type, hit->unk54, hit);
        else if (hit->target->kind == 32 && (held = hit->target->data)) {
            Chr *user = held->chr;
            hit->unk40 |= 8;
            hit->amount = sub_B9790(user->prop, hit->unk24, hit->type, hit->unk54, hit);
        } else
            hit->amount = sub_B9960(hit->unk24, hit->type, hit->unk54);
    }
    sub_BB6C0(hit);
}

static __forceinline void showBroken(Prop *prop)
{
    prop->obj->shownParts &= ~2;
    prop->obj->shownParts |= 4;
    prop->flags018 |= 2;
    if (prop->flags & 0x10000)
        sub_E0520(prop);
}

/* what a hit does to props that can be broken, Prop.onHit */
void sub_BD190(Damage *hit)
{
    Prop *prop = hit->target;

    if ((prop->flags09C & 0x100000) && hit->type != 23 && !(damageTypeGetFlags(hit->type) & 0x800))
        return;
    prop->unk210 = hit->weapon;
    if ((prop->flags09C & 4) && hit->position && hit->position->x == prop->centre.x + prop->pos.x
        && hit->position->y == prop->centre.y + prop->pos.y && hit->position->z == prop->centre.z + prop->pos.z)
        return;
    if ((prop->flags09C & 2) && (damageTypeGetFlags(hit->type) & 0x800) && (prop->obj->shownParts & 2)) {
        if (prop->handler[5]) {
            if (prop->health <= 0.0f)
                showBroken(prop);
            return;
        }
        if (prop->sound228)
            sub_45460(prop->sound228);
        prop->sound228 = 0;
        prop->flags |= 0x4000000;
        sub_A5CE0(prop, 5, sub_A7FA0);
        sub_1129B0(prop);
    } else if (hit->type == 22 && prop->handler[5]) {
        prop->flags &= ~0x4000000;
        sub_A5CE0(prop, 5, 0);
    } else if (hit->type == 23 && (prop->flags09C & 4)) {
        if (prop->unk1A4 > 0)
            return;
        if (!prop->handler[3]) {
            prop->unk1A4 = dword_4E8CEC / 8;
            sub_A5CE0(prop, 3, sub_A8EF0);
            prop->flags |= 0x4000000;
        }
        if (prop->obj->shownParts & 4)
            prop->health -= hit->amount * 0.1f;
        else
            prop->health -= hit->amount;
    } else
        prop->health -= hit->amount;
    if (prop->unk1A4 > 0)
        return;
    if (prop->body)
        sub_1711D0(hit, 0);
    if (prop->health <= 0.0f && (prop->obj->shownParts & 2)) {
        showBroken(prop);
        sub_BC670(prop);
        sub_B9DC0(prop, 1, (int)hit->amount);
        sub_167F90(prop);
        sub_1129B0(prop);
        prop->health = 0.0f;
    } else if ((prop->flags09C & 0x1000) && prop->health <= 0.0f) {
        prop->health = 0.0f;
        sub_A8AA0(prop, 0.01f);
    } else if (!(prop->flags09C & 0x2000) && prop->health <= 0.0f && !prop->handler[5]) {
        prop->health = 0.0f;
        sub_9E720(prop, 0);
    }
    if (prop->health <= 0.0f) {
        if (prop->body && (bodyGetFlags(prop->body) & 0x200)) {
            sub_9E720(prop, sub_172170);
            prop->health = prop->unk1DC;
            return;
        }
        if (prop->handler[1])
            prop->handler[1](prop, 0);
        sub_9E720(prop, 0);
    }
}

/* the same for switches: shows the broken parts; a player who sits at its unit leaves the seat, and the unit goes on by itself */
void sub_BD4F0(Damage *hit)
{
    Prop *prop = hit->target;
    KeyedProp *keyed = prop->keyed;

    if (!(prop->flags & 0x10))
        return;
    prop->health -= hit->amount;
    if (prop->health <= 0.0f) {
        int hide = 0, show = 0;
        SwitchParts *parts = sub_33D1E0(prop->modelNum);
        ObjModel *model = prop->obj->model;
        int a = PART_BIT(model, parts->hide[0]);
        int b = PART_BIT(model, parts->hide[1]);
        if (parts->hide[2] > -1)
            hide = PART_BIT(model, parts->hide[2]);
        if (parts->show > -1)
            show = PART_BIT(model, parts->show);
        prop->obj->shownParts &= ~(a | b | hide);
        prop->obj->shownParts |= show;
        prop->flags &= ~4;
        if (keyed->target && keyed->user && keyed->user->player->state == 0x80) {
            sub_B7830(keyed, keyed->target);
            sub_B7670(keyed);
        }
        sub_BC670(prop);
        sub_A5CE0(prop, 0, 0);
        sub_9E720(prop, 0);
        prop->health = 0.0f;
        sub_1129B0(prop);
    }
    if (prop->handler[1] && prop->health <= 0.0f)
        prop->handler[1](prop, 0);
}

/* the same for props that show damage before they break */
void sub_BD650(Damage *hit)
{
    Prop *prop = hit->target;

    if ((prop->flags09C & 0x100000) && hit->type != 23 && !(damageTypeGetFlags(hit->type) & 0x800))
        return;
    prop->unk210 = hit->weapon;
    if ((prop->flags09C & 4) && hit->position && hit->position->x == prop->centre.x + prop->pos.x
        && hit->position->y == prop->centre.y + prop->pos.y && hit->position->z == prop->centre.z + prop->pos.z)
        return;
    if ((prop->flags09C & 2) && (damageTypeGetFlags(hit->type) & 0x800) && prop->health > 0.0f) {
        if (prop->handler[5])
            return;
        prop->obj->shownParts &= ~2;
        prop->obj->shownParts |= 4;
        prop->flags018 |= 2;
        if (prop->sound228)
            sub_45460(prop->sound228);
        prop->sound228 = 0;
        prop->flags |= 0x4000000;
        sub_A5CE0(prop, 5, sub_A7FA0);
        sub_1129B0(prop);
        if (prop->flags & 0x10000)
            sub_E0520(prop);
    } else if (hit->type == 22 && prop->handler[5]) {
        prop->flags &= ~0x4000000;
        sub_A5CE0(prop, 5, 0);
    } else if (hit->type == 23) {
        if (prop->unk1A4 > 0)
            return;
        if (!prop->handler[3]) {
            prop->unk1A4 = dword_4E8CEC / 8;
            sub_A5CE0(prop, 3, sub_A8EF0);
            prop->flags |= 0x4000000;
        }
        if (prop->obj->shownParts & 4)
            prop->health -= hit->amount * 0.1f;
        else
            prop->health -= hit->amount;
    } else
        prop->health -= hit->amount;
    if (prop->unk1A4 > 0)
        return;
    if (prop->body)
        sub_1711D0(hit, 0);
    if (prop->health < prop->unk1DC && prop->health > 0.0f && (prop->obj->shownParts & 2)) {
        showBroken(prop);
        sub_BC670(prop);
        sub_B9DC0(prop, 0, (int)hit->amount);
        sub_167F90(prop);
    }
    if (prop->health <= 0.0f && (prop->obj->shownParts & 6)) {
        prop->obj->shownParts &= ~6;
        prop->flags018 |= 2;
        if (prop->unk20C && prop->unk20C->modelNum != 4)
            prop->obj->shownParts = 0;
        else
            prop->obj->shownParts |= 8;
        if (prop->flags & 0x10000)
            sub_E0520(prop);
        sub_BC670(prop);
        sub_B9DC0(prop, 1, (int)hit->amount);
        sub_167F90(prop);
        prop->health = 0.0f;
    } else if ((prop->flags09C & 0x1000) && prop->health <= 0.0f) {
        prop->health = 0.0f;
        sub_A8AA0(prop, 0.01f);
    } else if (!(prop->flags09C & 0x2000) && prop->health <= 0.0f && !prop->handler[5]) {
        prop->health = 0.0f;
        sub_9E720(prop, 0);
    }
    if (prop->health <= 0.0f) {
        if (prop->body && (bodyGetFlags(prop->body) & 0x200)) {
            sub_9E720(prop, sub_172170);
            prop->health = prop->unk1DC;
            return;
        }
        if (prop->handler[1])
            prop->handler[1](prop, 0);
        sub_9E720(prop, 0);
    }
}
