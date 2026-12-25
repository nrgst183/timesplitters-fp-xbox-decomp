/* Guns of the players: ammunition, sounds, positions and questions about the weapon in use. */
#include <math.h>
#include <string.h>
#include "weapons.h"
#include "game.h"
#include "sound.h"
#include "maths.h"
#include "random.h"
#include "draw.h"
#include "rooms.h"
#include "text.h"
#include "texture.h"
#include "effects.h"
#include "model.h"
#include "net.h"
#include "modes.h"
#include "system.h"
#include "cpu.h"
#include "shots.h"
#include "../d/projectile.h"
#include "actors.h"
#include "menu.h"
#include "animcalls.h"
#include "chrcalls.h"
#include "drawcalls.h"
#include "propcalls.h"
#include "rules.h"
#include "soundcalls.h"
#include "hits.h"
#include "matchvars.h"
#include "worldcalls.h"
#include "frontvars.h"

extern int   dword_6D6114, dword_6D6118;
extern int   dword_759ED4;
static int   dword_75A024;          /* number of the last item group, counted from 0 */

int   sub_21FB0(int sound, float range, float pitch, float volume, Vec3 *pos);
Projectile *sub_EAAF0(int type, Vec3 *, Vec3 *, HeldGun *held, Vec3 *, Vec3 *, Vec3 *, WeaponMode *mode, Prop *prop, Chr *chr, int hand, int, int room, int flags, float);
int   sub_139160(void);
void  sub_663F0(void), slotsLoadModels(void);
void  sub_1427D0(Player *player);
void  sub_142820(void);
void  sub_142880(void);
void  sub_142900(void);
void  debugNull();
void  sub_1B5920(Chr *chr, int weapon);
WeaponAnim *sub_1B6350(WeaponDef *def, int id, int kind);
void  sub_1B8C70(Gun *gun, HeldGun *held);
int   sub_2B8EA0(Prop *prop, int type);
int   gunFolded35DE60(Prop *prop, int hand, int mode, int looped);     /* folded with sub_35DE60, returns 1 */
void  sub_2B8F90(Prop *prop);
extern int dword_4D1930, dword_75A020;
extern struct { float start, factor; } dword_4ED3C0[];      /* shake of the pad by a shot: at first, and by which it goes down each tick */
int   sub_1B58C0(Gun *gun);
int   sub_1B6280(Player *player);
void  sub_1B6310(Gun *gun);
int   sub_1B63D0(Gun *gun, int anim);
WeaponAnim *sub_1B9EB0(Gun *gun, int anim);
void  sub_5A360(int anim, float time, float speed, float scale, ObjBlend *blend, AnimSlot *slot, AnimSlot *slot2);
void  animSlotSetFrame(AnimSlot *slot, float frame);
int   sub_F48B0(Chr *target);
int   sub_179E70(Player *player);
void  sub_142990(void);
void  sub_183040(int group);
void  sub_259DF0(void);
Vec3 *sub_C5C30(void);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* firing mode of a weapon, 124 bytes each; the first when there is no second */
static __inline WeaponMode *weaponMode(WeaponDef *def, int mode)
{
    return (def->mode[mode].flags & 0x80000000) ? &def->mode[0] : &def->mode[mode];
}

static __inline int weaponEvent(int weapon, int event, Gun *gun, HeldGun *held, int e)
{
    int result = 0;
    if (weapon >= 0) {
        WeaponDef *def = &off_4F9BAC[weapon];
        if (def->handler)
            result = def->handler(event, gun, held, e);
    }
    return result;
}

static __inline int gunEvent(int event, Gun *gun, HeldGun *held, int e)
{
    return weaponEvent(gun ? gun->weapon : held->weapon, event, gun, held, e);
}

static __inline int playerIsLooking(Player *player)
{
    return player->flags & 0x40;
}

static __inline void playerSetFlags(Player *player, int flags)
{
    player->flags |= flags;
}

static __inline void playerClearFlags(Player *player, int flags)
{
    player->flags &= ~flags;
}

int sub_1B7CC0(Gun *gun);

/* attachment point by part << 16 | point */
#define PARTPOINT(prop, point) \
    (&((RoomMesh *)(prop)->obj->model + (((point) >> 16) - (prop)->obj->model->numParts))->points[(point) & 0xFFFF])

#define TICK ((1.0f / dword_4E8CEC) * dword_4E794C)

/* seconds of this tick */
static __inline float tickSeconds(void)
{
    float seconds = 1.0f / dword_4E8CEC;
    seconds *= dword_4E794C;
    return seconds;
}

/* rounds in the clip of a held weapon by type */
static __inline void clipCount(HeldGun *held, int weapon, int *type, int *count, int *type2, int *count2)
{
    if (weapon != -1 && held) {
        WeaponDef *def = &off_4F9BAC[weapon];
        *type = def->ammo;
        *count = held->ammo[def->ammo];
        if (def->ammo2 && def->ammo2 != def->ammo) {
            *type2 = def->ammo2;
            *count2 = held->ammo[def->ammo2];
        }
    }
}

static __inline float *boneMatrix(ObjInst *obj, int part) { return obj->mtx + part * 16; }
static __inline float *handMatrix(ObjInst *obj, int hand) { int part; if (hand == 1) part = obj->bones->hand[1]; else part = obj->bones->hand[0]; return obj->mtx + part * 16; }
static __inline Chr *playerChr(Player *p) { return p->prop->chr; }
#define PLAYER_CHR(p) ((Chr *)(p)->prop->data)

static __inline int gunIsMirror(Gun *gun)
{
    return gun && gun->hand == 2 && gun->weapon != -1 && (off_4F9BAC[gun->weapon].unk0C & 0x4000);
}

static __inline void gunSetState(Gun *gun, int state)
{
    gun->state = state;
    gun->stateTime = 0.0f;
}

/* sub_1B62D0 and sub_1B6310, inlined in two places */
static __inline void gunSetPart(Gun *gun, float at)
{
    gun->flags |= 8;
    gun->unkF0 = at;
    if (gun->anim == gun->nextAnim)
        gun->nextAnim = 0;
}

static __inline void gunRestart(Gun *gun)
{
    gun->flags |= 4;
    if (gun->anim == gun->nextAnim)
        gun->nextAnim = 0;
}

/* does the weapon of the gun have an animation with this number? */
static __forceinline WeaponAnim *gunHasAnim(Gun *gun, int anim)
{
    if (gun->weapon != -1) {
        WeaponDef *def = &off_4F9BAC[gun->weapon];
        int which = gun->hand;
        Chr *chr = dword_7B0C7C->prop->chr;
        if (dword_4FA128[chr->unk098].weapons[0] != -1) {
            volatile int busy = (int)chr->unk080;    /* stored on the stack and never read in the original */
        }
        return sub_1B6350(def, anim, (which == 0 || which == 2) ? 1 : gun->unk40 ? 2 : 0);
    }
    return 0;
}

static __inline Emitter *propEmitter(Prop *prop, int i)
{
    return i < prop->numEmitters ? prop->emitters[i] : dword_7AD288;
}

int sub_1B7E80(int weapon);

/* unit length, unless it is almost zero */
static __forceinline void normalise(Vec3 *v)
{
    float square = v->x * v->x + v->y * v->y + v->z * v->z;
    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    }
}

/* the same, written out for the fields of a record */
#define NORMALISE(v) { \
    float square = (v).x * (v).x + (v).y * (v).y + (v).z * (v).z; \
    if (square > 0.0000001f) { \
        float inv = divSqrt(1.0f, square); \
        (v).x *= inv; \
        (v).y *= inv; \
        (v).z *= inv; \
    } \
}

static __inline float lengthSquared(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline void addTo(float *value, float amount)
{
    *value += amount;
}

/* the blend and the two animations of the arms of a player, 0xE88 */
#define ARMS_BLEND(p) (&(p)->blend)
#define ARMS_SLOT(p, n) (&(p)->slot[n])

#define SINE(angle) dword_7A38A0[(int)((angle) * 325.94931f + 0.5f) & 0x7FF]
#define SINE_DEGREES(angle) SINE((angle) * 0.017453292f)

int   sub_1C5210(int, int);

static __inline void gunChangeState(Gun *gun, int state)
{
    if (gun->state != state) {
        gun->state = state;
        gun->stateTime = 0.0f;
    }
}

#define CROSS_UP(out, a) { \
    Vec3 axis; \
    axis.x = 0.0f; \
    axis.y = 1.0f; \
    axis.z = 0.0f; \
    (out)->x = (axis.z * (a)->y) - (axis.y * (a)->z); \
    (out)->y = (axis.x * (a)->z) - (axis.z * (a)->x); \
    (out)->z = (axis.y * (a)->x) - (axis.x * (a)->y); \
}

/* a third of 15 less the field 0x14 of the character type */
int sub_1B5630(int type)
{
    return (15 - dword_53A3C8[type].unk14) / 3;
}

/* firing mode of a weapon, or the first when it has no second */
int *sub_1B5660(WeaponDef *def, int mode)
{
    return (int *)((def->mode[mode].flags & 0x80000000) ? &def->mode[0] : &def->mode[mode]);
}

/* call the event handler of a weapon */
int sub_1B56A0(int a, int weapon, Gun *c, HeldGun *d, int e)
{
    int result = 0;
    if (weapon >= 0) {
        WeaponDef *def = &off_4F9BAC[weapon];
        if (def->handler)
            result = def->handler(a, c, d, e);
    }
    return result;
}

/* show or hide a part of the gun */
void sub_1B56E0(Gun *gun, int part, int shown)
{
    if (gun->model)
        propSetPartShown(gun->model, part, shown);
}

/* show or hide all parts */
void sub_1B5700(Gun *gun, int shown)
{
    int i;
    if (gun->model)
        for (i = 0; i < *(int *)PTR(gun->model->obj, 4); i++)
            sub_1B56E0(gun, i, shown);
}

/* the state of the gun, which begins now */
void sub_1B5680(Gun *gun, int state)
{
    gunSetState(gun, state);
}

/* the same as sub_1B56E0, but remembered in a list with the tick */
void sub_1B5750(Gun *gun, int part, int shown)
{
    int i;
    if (gun->model && dword_759ED8 < 20) {
        for (i = 0; i < 20; i++) {
            if (!dword_759EE0[i].prop) {
                dword_759EE0[i].prop = gun->model->id;
                dword_759EE0[i].part = part;
                dword_759EE0[i].shown = shown;
                dword_759EE0[i].tick = dword_7DE318;
                dword_759ED8++;
                return;
            }
        }
    }
}

/* show or hide the third-person gun */
void sub_1B57C0(Gun *gun, HeldGun *unused, int shown)
{
    if (gun && gun->owner && gun->owner->prop && gun->owner->prop->obj) {
        if (!shown) {
            gun->owner->prop->obj->shownParts &= ~2;
            gun->owner->prop->flags &= ~0x60;
            sub_E0520(gun->owner->prop);
        } else {
            gun->owner->prop->obj->shownParts |= 2;
            gun->owner->prop->flags |= 0x60;
        }
    }
}

int sub_1B5840(Player *player, Gun *gun)
{
    if (player->flags & 0x40)
        return 1;
    if (gun->mode == 1 && !(off_4F9BAC[gun->weapon].unk0C & 0x20000))
        return 1;
    return 0;
}

/* looking through the scope (unk3C 2) of a weapon that has one (guess) */
int sub_1B5880(Gun *gun)
{
    return gun && gun->hand == 2 && gun->weapon != -1 && (off_4F9BAC[gun->weapon].unk0C & 0x4000);
}

int sub_1B58C0(Gun *gun)
{
    return off_4F9BAC[gun->weapon].unk0C & 0x80;
}

/* most rounds of an ammo type; flag 1: the number is in ticks at 60 a second */
int sub_1B58E0(int ammo)
{
    if (dword_4EA3F8[ammo].flags & 1)
        return (int)((float)dword_4EA3F8[ammo].max * dword_4E8CEC * (1.0f / 60.0f));
    return dword_4EA3F8[ammo].max;
}

/* fill up the ammunition of a weapon */
void sub_1B5920(Chr *chr, int weapon)
{
    if (weapon > -1 && weapon < 66) {
        WeaponDef *def = &off_4F9BAC[weapon];
        int ammo = def->ammo, ammo2 = def->ammo2;
        chr->ammo[ammo] = sub_1B58E0(ammo);
        if (ammo2 && ammo2 != ammo)
            chr->ammo[ammo2] = sub_1B58E0(ammo2);
    }
}

/* textures of an item, 20 bytes */

/* load a model, or make a prop of it and remove it again */
static void sub_1B59B0(int model, int create)
{
    if (model != -1 && model < 2512) {
        if (create) {
            Vec3 pos = { 0.0f, 0.0f, 0.0f }, rot = { 0.0f, 0.0f, 0.0f };
            sub_A7090(sub_A6EC0(1, model, &pos, &rot, 0, 0));
        } else
            sub_A5E40(model);
    }
}

static void sub_1B5A20(int create)
{
    sub_1B59B0(1859, create);
    sub_1B59B0(1861, create);
    sub_1B59B0(1860, create);
}

static void sub_1B5B40(int create)
{
    sub_1B59B0(1862, create);
}

/* models of the characters in the game */
static void sub_1B5BB0(int create)
{
    int i, count;
    count = (g_gameFlags & 0x100000) && byte_7DE455 == 10 && !(g_gameFlags & 0x40) && dword_79094C != 100 ? 2 : g_numPlayers;
    for (i = 0; i < count; i++)
        sub_1B59B0(dword_53A3C8[byte_7DE414[i]].model3, create);
}

/* load what a weapon needs: models (not with noModels), sounds, effects and textures */
void sub_1B5C70(int weapon, int create, int noModels)
{
    if (weapon > -1) {
        WeaponDef *def = &off_4F9BAC[weapon];
        int i;
        if (!noModels) {
            sub_1B59B0(def->unk00, create);
            if (def->unk00 == -1)
                sub_1B59B0(def->unk04[0], create);
            sub_1B59B0(def->unk04[1], create);
        }
        if (byte_7DE455 == 10 || dword_79094C == 100 || def->ammo == 22 || def->ammo2 == 22)
            sub_1B5B40(create);
        if (def->ammo == 23 || def->ammo2 == 23)
            sub_1B59B0(1867, create);
        if (def->ammo == 19 || def->ammo2 == 19 || def->ammo == 20 || def->ammo2 == 20 || def->ammo == 21 || def->ammo2 == 21)
            sub_1B5A20(create);
        if (!create) {
            for (i = 0; i < 2; i++) {
                WeaponMode *mode = weaponMode(def, i);
                ShotSound *shot;
                if ((sub_1CD040() & dword_790954 & dword_790958 & 4) && (dword_79094C != 101 || frontVars.kind == 5))
                    shot = &mode->shot[1];
                else
                    shot = &mode->shot[0];
                sub_45590(shot->sound);
                sub_45590(shot->sound2);
                sub_45590(mode->sound);
                sub_F4830(mode->unk04);
            }
            sub_45590(def->pickupSound);
            if (weapon == 23)
                sub_45590(3249);
            if (def->unk54 == 9)
                texLoadGroup(0x40000);
            sub_1B56A0(0, weapon, 0, 0, 0);
            if (def->ammo) {
                texLoad(dword_4EA3F8[def->ammo].picture);
                for (i = 0; i < 4; i++) {
                    AmmoLook *look = &dword_4EA3F8[def->ammo].looks[i];
                    if (!look->kind)
                        break;
                    if (look->texture != -1)
                        texLoad(look->texture);
                    if (look->texture2 != -1)
                        texLoad(look->texture2);
                }
            }
            if (def->ammo2 && def->ammo2 != def->ammo) {
                texLoad(dword_4EA3F8[def->ammo2].picture);
                for (i = 0; i < 4; i++) {
                    AmmoLook *look = &dword_4EA3F8[def->ammo2].looks[i];
                    if (!look->kind)
                        break;
                    if (look->texture != -1)
                        texLoad(look->texture);
                    if (look->texture2 != -1)
                        texLoad(look->texture2);
                }
            }
        }
    }
}

/* the same for an item and, when loading, for the other items of its group */
static void sub_1B5F40(int create, int item)
{
    int i, k;
    if (item > 0 && item < 70) {
        ItemInfo *def = &dword_4FA128[item];
        sub_1B59B0(dword_4FB190[item].unk04, create);
        if (!create) {
            for (i = 0; i < 70; i++) {
                if (dword_4FA128[item].group == dword_4FA128[i].group && (!(dword_4FA128[i].flags & 4) || (dword_4FA128[item].flags & 4))) {
                    texLoad(dword_4F9BB0[i].texture);
                    texLoad(dword_4F9BB0[i].texture2);
                    for (k = 0; k < 2; k++)
                        sub_1B5C70(dword_4FA128[i].weapons[k], 0, 0);
                }
            }
        }
        for (k = 0; k < 2; k++)
            sub_1B5C70(def->weapons[k], create, 0);
    }
}

void sub_1B6010(int weapon)
{
    sub_1B5C70(weapon, 0, 1);
}

void sub_1B6030(int weapon)
{
    sub_1B5C70(weapon, 0, 0);
}

/* the characters and weapons of the game that begins */
static void sub_1B6050(int create)
{
    IdSet *set = sub_6BD30();
    int i;
    sub_1B5BB0(create);
    if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
        for (i = 0; i < g_numPlayers && i <= 2; i++) {
            int item = gameModeGetCurrentDef()->starts[i].item;
            if (item != -1)
                sub_1B5F40(create, item);
        }
    }
    if (set)
        for (i = 0; i < set->count; i++)
            sub_1B5F40(create, set->item[i]);
    sub_1B5F40(create, 1);
}

void sub_1B60F0(void)
{
    if (!(g_gameFlags & 0x100000) || (dword_79094C != 100 && dword_79094C != 102 && !(g_gameFlags & 0x40) && byte_7DE455 == 10)) {
        slotsLoadModels();
        sub_1B6050(0);
    }
}

/* load everything */
void sub_1B6130(void)
{
    int i;
    for (i = 1; i < 44; i++) {
        sub_A5E40(dword_4EA3F8[i].model);
        if (dword_4EA3F8[i].model2 != -1)
            sub_A5E40(dword_4EA3F8[i].model2);
    }
    for (i = 0; i < 69; i++) {
        if (!(dword_4FA128[i].flags & 1)) {
            sub_1B5F40(0, i);
            sub_1B59B0(dword_4FB190[i].model, 0);
        }
    }
    sub_A5E40(1859);
    sub_A5E40(1861);
    sub_A5E40(1860);
    sub_A5E40(1862);
    slotsLoadModels();
    sub_1B5BB0(0);
    sub_663F0();
}

/* reset the state shared by the guns */
void sub_1B61F0(void)
{
    dword_791D50[0] = -1;
    dword_791D50[1] = -1;
    dword_791D50[2] = -1;
    dword_791D50[3] = -1;
    memset(dword_759EE0, 0, sizeof(dword_759EE0));
    dword_759ED8 = 0;
    sub_34C0D0(0, 0);
    sub_34DD20(0);
    dword_759ED4 = 0;
    dword_75A020 = 0;
    dword_759ED0 = 0.0f;
}

void sub_1B6250(void)
{
    sub_1B6050(1);
    sub_1B61F0();
}

void sub_1B6260(int a)
{
    dword_75A020 = a;
    dword_759ED0 = 1.0f;
}

int sub_1B6280(Player *player)
{
    Gun *gun = &player->gun[2];
    return sub_1B5880(gun) && gun->model && (gun->flags & 0x10);
}

void sub_1B62D0(Gun *gun, float a)
{
    gun->flags |= 8;
    gun->unkF0 = a;
    if (gun->anim == gun->nextAnim)
        gun->nextAnim = 0;
}

void sub_1B6310(Gun *gun)
{
    gun->flags |= 4;
    if (gun->anim == gun->nextAnim)
        gun->nextAnim = 0;
}

int sub_1B6340(Gun *gun)
{
    return gun->anim;
}

/* the animation of a weapon with the number and kind; kinds 0 and 2 stand in for each other */
WeaponAnim *sub_1B6350(WeaponDef *def, int id, int kind)
{
    WeaponAnim *found = 0;
    int i;
    for (i = 0; i < def->numAnims; i++) {
        WeaponAnim *a = &def->anims[i];
        if (id == a->id) {
            if (kind == a->kind)
                return a;
            if ((a->kind == 2 && kind == 0) || (a->kind == 0 && kind == 2))
                found = a;
        }
    }
    return found;
}

int sub_1B63B0(Gun *gun, int anim)
{
    return gun->anim == anim;
}

/* the animation is running and was not asked for again (guess) */
int sub_1B63D0(Gun *gun, int anim)
{
    return gun->anim == anim && gun->nextAnim != anim;
}

int sub_1B6400(Gun *gun, int anim)
{
    return gun->nextAnim == anim;
}

/* is an animation (guess) of the gun, or `second` of the player's own arms for the third gun, still running */
static int sub_1B6420(Gun *gun, int anim, int second)
{
    if (!gun->model)
        return 0;
    if (sub_1B5880(gun))
        return modelIsPlaying(dword_7B0C7C->unkE84, second);
    return modelIsPlaying(gun->model, anim);
}

/* the animation of the gun has reached its end */
static int sub_1B6480(Gun *gun)
{
    if (!gun->model)
        return 0;
    if (sub_1B5880(gun))
        return sub_59DD0(dword_7B0C7C->unkE84->obj);
    return sub_59DD0(gun->model->obj);
}

/* how far the animation of the gun is, 0 to 1 */
static float sub_1B64E0(Gun *gun)
{
    if (!gun->model)
        return 0.0f;
    if (sub_1B5880(gun))
        return animSlotGetProgress(dword_7B0C7C->unkE84->obj);
    return animSlotGetProgress(gun->model->obj);
}

void sub_1B6540(Chr *chr)
{
    if (!chr || chr->index >= g_numPlayers || !dword_759ED4) {
        if (chr->unk094) {
            chr->unk09C = chr->unk094;
            chr->unk094 = 0;
            chr->unk098 = 0;
        }
    }
}

/* put the guns of a player away (guess: state 3 is "holstered") */
void sub_1B6580(Chr *chr)
{
    chr->unk094 = 0;
    chr->unk098 = 0;
    if (chr->index < g_numPlayers) {
        Player *player = &g_players[chr->index];
        int i;
        for (i = 0; i < 3; i++)
            gunChangeState(&player->gun[i], 3);
    }
}

void sub_1B6600(Chr *chr)
{
    sub_1B6540(chr);
    sub_1B6580(chr);
}

void sub_1B6650(Chr *chr)
{
    if (!chr || chr->index >= g_numPlayers || !dword_759ED4) {
        if (chr->unk09C) {
            chr->unk094 = chr->unk09C;
            chr->unk09C = 0;
        }
    }
}

void sub_1B6690(void)
{
    dword_759ED4 = 1;
}

void sub_1B66A0(void)
{
    dword_759ED4 = 0;
}

/* the item in the same slot group before this one */
int sub_1B66B0(int item)
{
    if (dword_4FA128[item].flags & 4) {
        item--;
        while (!((char)dword_4FA128[item].flags & 0x80))
            item--;
    }
    return item;
}

/* use up rounds; weapons with a clip size of 0 or 1 fire from the carried ones */
void sub_1B66E0(Chr *chr, HeldGun *held, int ammo, int rounds, int clipSize)
{
    held->unk10C++;
    if (clipSize != 0 && clipSize != 1) {
        held->ammo[ammo] -= rounds;
        if (held->ammo[ammo] < 0)
            held->ammo[ammo] = 0;
    } else {
        chr->ammo[ammo] -= rounds;
        if (chr->ammo[ammo] < 0)
            chr->ammo[ammo] = 0;
    }
}

int sub_1B6740(Gun *gun)
{
    if (gun->state) {
        WeaponMode *mode = weaponMode(&off_4F9BAC[gun->weapon], 0);
        if ((dword_7B0C7C->flags & 0x4000) || (byte_7DE455 == 10 && (mode->flags & 0x40)))
            return 1;
    }
    return 0;
}

void sub_1B6790(Chr *chr, HeldGun *held, int ammo, int rounds, int clipSize)
{
    if (!netIsActive() || sub_358560(chr->prop)) {
        if (!dword_6D6118)
            sub_1B66E0(chr, held, ammo, rounds, clipSize);
    }
}

static __inline int heldAmmo(HeldGun *held, int weapon, int ammo)
{
    if (weapon != -1 && held) {
        WeaponDef *def = &off_4F9BAC[weapon];
        if (def->ammo == ammo)
            return held->ammo[def->ammo];
        if (def->ammo2 && def->ammo2 == ammo)
            return held->ammo[def->ammo2];
    }
    return 0;
}

/* rounds of a type in the clips of both guns */
int sub_1B67E0(Chr *chr, int ammo)
{
    int item = chr->unk098;
    int count = 0;
    HeldGun *held = &chr->gun[0];
    int weapon = dword_4FA128[item].weapons[0];
    WeaponDef *def;
    if (weapon != -1 && held) {
        def = &off_4F9BAC[weapon];
        if (def->ammo == ammo)
            count = held->ammo[def->ammo];
        else if (def->ammo2 && def->ammo2 == ammo)
            count = held->ammo[def->ammo2];
    }
    held = &chr->gun[1];
    weapon = dword_4FA128[item].weapons[1];
    if (weapon != -1 && held) {
        def = &off_4F9BAC[weapon];
        if (def->ammo == ammo)
            count += held->ammo[def->ammo];
        else if (def->ammo2 && def->ammo2 == ammo)
            count += held->ammo[def->ammo2];
    }
    return count;
}

/* the character has the item and rounds for it */
int sub_1B6890(Chr *chr, int item)
{
    if (chr->unk54C[item]) {
        int ammo = off_4F9BAC[dword_4FA128[item].weapons[1]].ammo;
        if (ammo && sub_1B67E0(chr, ammo) + chr->ammo[ammo] > 0)
            return 1;
    }
    return 0;
}

/* another item of its group with flag 4 is carried. The inner loop uses the counter of the outer one, which therefore runs once */
static int sub_1B68F0(Chr *chr, int item)
{
    int group = dword_4FA128[item].group;
    int i;
    for (i = 0; i < 70; i++) {
        for (i = 0; i < 70; i++)
            if (chr->unk54C[i] && dword_4FA128[i].group == group && (dword_4FA128[i].flags & 4))
                return 1;
    }
    return 0;
}

/* the item needs no ammunition */
int sub_1B6950(Chr *chr, int item)
{
    int weapon = dword_4FA128[item].weapons[1];
    if (item == 45) {
        if (projectileCountTargeting(chr))
            return 1;
    } else {
        WeaponDef *def = &off_4F9BAC[weapon];
        if (!def->ammo && !def->ammo2)
            return 1;
    }
    return 0;
}

float sub_1B69A0(Gun *gun)
{
    float amount = 1.0f;
    if (gun->state == 3 || gun->state == 4 || gun->state == 5)
        amount = 0.0f;
    if (gun->state == 2)
        amount = 1.0f - gun->unkF0;
    if (gun->state == 6)
        amount = gun->unkF0;
    return amount;
}

int sub_1B6A00(Chr *chr) { return projectileCountTargeting(chr); }

int sub_1B6A10(Chr *chr, int gun)
{
    return !chr->unk080 || (gun && !(g_gameFlags & 0x1000));
}

/* holds a gun in both hands */
int sub_1B6A40(Chr *chr)
{
    return !chr->unk080 && dword_4FA128[chr->unk094].weapons[0] != -1 && dword_4FA128[chr->unk094].weapons[1] != -1;
}

int sub_1B6A80(Chr *chr)
{
    if (chr && chr->index < g_numPlayers) {
        Player *player = &g_players[chr->index];
        if (!chr->unk094 && player->gun[1].model && player->gun[1].unkAC && (player->gun[1].model->obj->shownParts & 0x8000))
            return 1;
    }
    return 0;
}

/* the weapon of the item changes the speed of its holder (guess) */
int sub_1B6AE0(Chr *chr)
{
    if (chr) {
        int weapon = dword_4FA128[chr->unk098].weapons[1];
        if (weapon > 0 && weapon < 70) {
            if (off_4F9BAC[weapon].unk34 == 1.0f && off_4F9BAC[weapon].unk38 == 1.0f)
                return 0;
        }
    }
    return 1;
}

/* number the groups of items */
void sub_1B6B40(void)
{
    int i;
    dword_75A024 = -1;
    for (i = 0; i < 70; i++) {
        if (!(dword_4FA128[i].flags & 4) && !(dword_4FA128[i].flags & 8))
            dword_75A024++;
        dword_4FA128[i].group = dword_75A024;
    }
}

static __inline int sub_1B6BB0(int group)
{
    int i;
    for (i = 0; i < 70; i++)
        if (dword_4FA128[dword_4FC888[i]].group == group)
            return dword_4FC888[i];
    return -1;
}

static __inline int itemPlace(int item)
{
    int i;
    for (i = 0; i < 70; i++)
        if (dword_4FC888[i] == item)
            return i;
    return 0;
}

/* the next item with flag 0x10, in menu order, that the character has */
int sub_1B6BF0(Chr *chr, int item)
{
    int first = itemPlace(item);
    int i = first;
    int next;
    do {
        if (++i >= 70)
            i = 0;
        next = dword_4FC888[i];
    } while ((!(dword_4FA128[next].flags & 0x10) || !chr->unk54C[next]) && first != i);
    return next;
}

int sub_1B6C50(Gun *gun, HeldGun *unused)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    return !chr->unk080 && gun->state && chr->gun[1].weapon == dword_4FA128[chr->unk094].weapons[1];
}

/* enough rounds, carried and in the clip, for a shot in a firing mode */
int sub_1B6C90(Chr *chr, HeldGun *held, int mode, int second)
{
    if (held->weapon >= 0) {
        WeaponDef *def = &off_4F9BAC[held->weapon];
        WeaponMode *m = weaponMode(def, mode);
        int ammo = def->ammo;
        int need = !second ? m->rounds : m->rounds2;
        if (mode == 1 && def->ammo2)
            ammo = def->ammo2;
        if (chr->ammo[ammo] + held->ammo[ammo] >= need)
            return 1;
    }
    return 0;
}

/* the same, but only in the clip if there is one */
int sub_1B6D10(Chr *chr, HeldGun *held, int mode, int second)
{
    if (held->weapon >= 0) {
        WeaponDef *def = &off_4F9BAC[held->weapon];
        WeaponMode *m = weaponMode(def, mode);
        int ammo = def->ammo;
        int clip = def->clipSize;
        int need = !second ? m->rounds : m->rounds2;
        if (mode == 1 && def->ammo2) {
            clip = def->clipSize2;
            ammo = def->ammo2;
        }
        if (clip != 0 && clip != 1)
            return held->ammo[ammo] >= need;
        return sub_1B6C90(chr, held, mode, second);
    }
    return 0;
}

static __inline int enoughForFirst(Chr *chr, HeldGun *held, int second)
{
    if (held->weapon >= 0) {
        WeaponDef *def = &off_4F9BAC[held->weapon];
        int ammo = def->ammo;
        int need = !second ? def->mode[0].rounds : def->mode[0].rounds2;
        if (chr->ammo[ammo] + held->ammo[ammo] >= need)
            return 1;
    }
    return 0;
}

/* enough rounds for a shot in any mode */
int sub_1B6DB0(Chr *chr, HeldGun *held, int second)
{
    return enoughForFirst(chr, held, second) || sub_1B6C90(chr, held, 1, second);
}

/* rounds that sub_1B6EC0 would load. For the second type of rounds the clip size of the first is used, as in the original */
static int sub_1B6E20(Chr *chr, HeldGun *held)
{
    WeaponDef *def = &off_4F9BAC[held->weapon];
    int count = 0;
    short carried = chr->ammo[def->ammo];
    if (carried > 0 && def->clipSize != 0 && def->clipSize != 1) {
        int n = def->clipSize - held->ammo[def->ammo];
        if (n > chr->ammo[def->ammo])
            n = carried;
        count = n;
    }
    if (def->ammo2 && def->ammo2 != def->ammo) {
        carried = chr->ammo[def->ammo2];
        if (carried > 0 && def->clipSize2 != 0 && def->clipSize2 != 1) {
            int n = def->clipSize - held->ammo[def->ammo2];
            if (n > chr->ammo[def->ammo2])
                n = carried;
            count += n;
        }
    }
    return count;
}

/* load the clips from the carried rounds; returns how many */
static int sub_1B6EC0(Chr *chr, HeldGun *held, Gun *gun, int limited)
{
    WeaponDef *def = &off_4F9BAC[held->weapon];
    int count = 0;
    short carried;
    held->unkF8 = 0;
    carried = chr->ammo[def->ammo];
    if (carried > 0 && def->clipSize != 0 && def->clipSize != 1) {
        count = def->clipSize - held->ammo[def->ammo];
        if (gun && gun->state == 7 && (def->unk0C & 0x2000) && count > 1)
            count = 1;
        count = count > carried ? carried : count;
        if (limited && count > held->unk90[def->ammo])
            count = held->unk90[def->ammo];
        held->ammo[def->ammo] += count;
        chr->ammo[def->ammo] -= count;
    }
    if (def->ammo2 && def->ammo2 != def->ammo) {
        carried = chr->ammo[def->ammo2];
        if (carried > 0 && def->clipSize2 != 0 && def->clipSize2 != 1) {
            int n = def->clipSize2 - held->ammo[def->ammo2];
            if (def->clipSize2 - held->ammo[def->ammo2] > chr->ammo[def->ammo2])
                n = carried;
            if (limited && n > held->unk90[def->ammo2])
                n = held->unk90[def->ammo2];
            held->ammo[def->ammo2] += n;
            chr->ammo[def->ammo2] -= n;
            count += n;
        }
    }
    return count;
}

static __inline float *propMatrix(Prop *prop, int part)
{
    if (!(prop->flags & 0x100) && (prop->room & 0xFFFF) && prop->obj->mtx && prop->obj->model->numMatrices > part)
        return prop->obj->mtx + part * 16;
    return 0;
}

/* sound of a shot in a firing mode, from `pos`; looped: the sound that goes on while it fires, started again when its time is over */
void sub_1B6FF0(HeldGun *held, int mode, Vec3 *pos, int looped)
{
    WeaponMode *m;
    ShotSound *shot;
    int sound, handle;
    float reach, volume, pitch;
    if (dword_4E7944 < 1)
        return;
    m = weaponMode(&off_4F9BAC[held->weapon], mode);
    reach = 50.0f;
    volume = dword_7E71F0;
    if ((dword_790954 & (dword_790958 & sub_1CD040()) & 4) && (dword_79094C != 101 || frontVars.kind == 5))
        shot = &m->shot[1];
    else
        shot = &m->shot[0];
    sound = !looped ? shot->sound : shot->sound2;
    switch (sound) {
    case 3143:
        if (held->chr) {
            reach = 70.0f;
            volume *= 1.2f;
        } else {
            reach = 200.0f;
            volume *= 1.8f;
        }
        break;
    case 1263:
        pos = 0;
        break;
    }
    if (sound == -1)
        return;
    handle = -1;
    pitch = (syncRand() * 2.3283064e-10f - 0.5f) * m->unk78 + 1.0f;
    if (held->chr)
        pitch /= held->chr->size / held->chr->fullSize;
    if (looped == 1) {
        float range = shot->range;
        held->soundTime += tickSeconds();
        if (held->soundTime >= range) {
            if (!pos)
                handle = sub_21780(sound);
            else
                handle = sub_21FB0(sound, reach, pitch, volume, pos);
            held->soundTime = 0.0f;
        }
    } else {
        held->soundTime = 0.0f;
        if (!pos)
            handle = sub_21780(sound);
        else
            handle = sub_21FB0(sound, reach, pitch, volume, pos);
    }
    if (!handle)
        return;
    weaponEvent(held->weapon, 23, 0, held, 0);
    held->sound = handle;
}

/* find where the muzzle (guess) of a firing mode is in the world; without a model, the eyes of the current player */
void sub_1B7260(HeldGun *held, int mode)
{
    WeaponDef *def = &off_4F9BAC[held->weapon];
    Prop *prop = held->prop;
    Mtx m, t;
    float *mtx;
    int point;
    if (!prop) {
        Prop *owner = dword_7B0C7C->prop;
        held->muzzle.x = owner->pos.x;
        held->muzzle.y = owner->pos.y + 1.5f;
        held->muzzle.z = owner->pos.z;
        return;
    }
    sub_1534E0(&t, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
    mtx = propMatrix(prop, 0);
    if (mtx)
        matMul(&m, mtx, &t);
    else
        sub_1534E0(&m, dword_7B0C7C->prop->pos.x, dword_7B0C7C->prop->pos.y + 1.5f, dword_7B0C7C->prop->pos.z,
            dword_7B0C7C->prop->heading * 0.017453292f);
    point = def->points[mode];
    if (point != -1) {
        RoomMesh *part = (RoomMesh *)prop->obj->model + ((point >> 16) - prop->obj->model->numParts);
        PartPoint *p = &part->points[point & 0xFFFF];
        sub_153550(&t, p->pos.x, p->pos.y, p->pos.z);
        sub_153650(&m, &t);
    }
    held->muzzle.x = m.m[3][0];
    held->muzzle.y = m.m[3][1];
    held->muzzle.z = m.m[3][2];
}

/* projection of the first-person guns */
void sub_1B73F0(void *matrix)
{
    float fov = dword_7B0CC0->fov / 55.0f;
    fov *= 45.0f;
    matPerspective(matrix,
        ((float)dword_4E8CF4 / dword_4C045C) / ((float)dword_4E8CF0 / dword_4C0458)
            * dword_7E71C8->width / dword_7E71C8->height,
        0.017453292f * fov, dword_4DCB08, dword_4DCB0C);
}

/* where the third gun is seen from (guess): a point fixed to part 19 of the player's body model, turned round */
static void sub_1B7490(Vec3 *out)
{
    Prop *prop = dword_7B0C7C->unkE84;
    Vec4 v;                     /* four words on the stack, the fourth is never set */
    Mtx m, t;
    v.x = 0.073266f;
    v.y = -0.053963f;
    v.z = 0.043484f;
    sub_151790(m.m[0], prop->pos.x, prop->pos.y, prop->pos.z, prop->unk0C0 * 0.017453292f, (prop->heading + 180.0f) * 0.017453292f, prop->unk0C8 * 0.017453292f);
    matMul(&t, prop->obj->mtx + 19 * 16, &m);
    matTransformPoint(&t, (Vec3 *)&v);
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
}

int sub_1B7580(Gun *gun, WeaponDef *unused)
{
    return gun->anim == 10 || gun->anim == 11 || gun->anim == 12 || gun->anim == 27;
}

int sub_1B75B0(Player *player, int second)
{
    Gun *gun = !second ? &player->gun[0] : &player->gun[1];
    if (gun->model)
        return gun->unk68;
    return 0;
}

static __inline int chrHasTwoGuns(Chr *chr)
{
    return dword_4FA128[chr->unk098].weapons[0] != -1 && !chr->unk080;
}

/* sound or picture 0x04 of the firing mode of the gun used last (guess); the second gun if there is only one.
   Shown: the time of the second gun is read in front of the test for two guns (0x1B7612). A guess: `first`, which with one gun is that same time, so that it is
   compared with itself. Five plainer texts differ in 17 to 22 of 45 instructions */
int sub_1B75E0(Player *player)
{
    Chr *chr = player->prop->chr;
    HeldGun *held;
    Gun *gun;
    int two = chrHasTwoGuns(chr);
    int time = chr->gun[1].unkF0;
    int first = two ? chr->gun[0].unkF0 : time;
    if (time > first) {
        held = &chr->gun[0];
        gun = &player->gun[0];
    } else {
        held = &chr->gun[1];
        gun = &player->gun[1];
    }
    if (held->weapon >= 0 && held->weapon < 66)
        return weaponMode(&off_4F9BAC[held->weapon], gun->fireMode)->unk04;
    return -1;
}

/* fire a projectile from a gun: from a5 in direction a6 at a7 and three more vectors that sub_EAAF0 takes. Weapons with flag 4 move the one
   that is flying already (returns 0). */
Projectile *sub_1B7680(Prop *prop, HeldGun *held, Gun *gun, int mode, Vec3 *a5, Vec3 *a6, Vec3 *a7, Vec3 *a8, Vec3 *a9, Vec3 *a10, int hand, Chr *chr, int level)
{
    int flags;
    int unk60 = gun ? gun->unk60 : 0;
    float charge = 0.0f;
    WeaponMode *m = weaponMode(&off_4F9BAC[held->weapon], mode);
    int type = m->unk04;
    int room;
    Projectile *shot;

    if (chr)
        chr->unkB4C = 0.0f;
    if ((hand == 1 || hand == 2) && chr)
        chr->shots++;
    if (hand == 1 && gun && prop) {
        g_players[chr->index].shotPos.x = prop->pos.x;
        g_players[chr->index].shotPos.y = prop->pos.y;
        g_players[chr->index].shotPos.z = prop->pos.z;
        g_players[chr->index].unk1008 += 20.0f;
    }
    if (prop) {
        Vec3 d;
        d.x = a7->x - prop->pos.x;
        d.y = a7->y - prop->pos.y;
        d.z = a7->z - prop->pos.z;
        room = sub_888A0(&prop->pos, prop->roomNum, &d, 0);
    } else {
        room = 213;
    }
    flags = 0;
    if (m->flags & 4) {
        Projectile *p = 0;
        if (chr)
            p = chr->unkE88;
        else if (prop->kind == 0x200)
            p = prop->unit->unkD4;
        if (p && p->type == type) {
            S32(p, 0x150) = 1;
            p->unk040.x = a5->x;
            p->unk040.y = a5->y;
            p->unk040.z = a5->z;
            p->unk04C.x = a6->x;
            p->unk04C.y = a6->y;
            p->unk04C.z = a6->z;
            p->unk058.x = a7->x;
            p->unk058.y = a7->y;
            p->unk058.z = a7->z;
            p->way.x = a8->x;
            p->way.y = a8->y;
            p->way.z = a8->z;
            p->unk070.x = a9->x;
            p->unk070.y = a9->y;
            p->unk070.z = a9->z;
            p->unk07C.x = a10->x;
            p->unk07C.y = a10->y;
            p->unk07C.z = a10->z;
            S32(p, 0xF0) = room;
            return 0;
        }
        flags = 0x20;
    }
    if (m->flags & 8)
        flags |= 1;
    if (type == 11) {
        if (level == 1)
            flags |= 0x4000;
        else if (level == 2)
            flags |= 0x8000;
    } else if (type == 6 || type == 7) {
        if (level > 1) {
            flags |= 0x2000040;
            charge = 0.8f;
        }
    }
    if (held->weapon == 21)
        flags |= 0x20000000;
    if (gun && chr && chr->index < g_numPlayers && (sub_1B5880(gun) || (off_4F9BAC[gun->weapon].unk0C & 0x80)))
        charge = held->charge;
    if (prop->kind == 0x200 && (held->weapon == 22 || held->weapon == 24))
        charge = 1.0f;
    shot = sub_EAAF0(type, a5, a6, held, a8, a9, a10, m, prop, chr, hand, unk60, room, flags, charge);
    if (shot && chr && shot->type == 19) {
        shot->unk17C = 3.0f;
        chr->hits.timer = 0.0f;
    }
    return shot;
}

void sub_1B7A30(HeldGun *held)
{
    memset(held, 0, sizeof(HeldGun));
    held->weapon = -1;
    held->prop = 0;
    held->chr = 0;
    held->unkF0 = 1000;
    held->unkF4 = 1000;
    held->soundTime = 0.0f;
    held->sound = -1;
    held->heat = 0.0f;
    held->charge = 0.0f;
    sub_E1100(&held->recoil);
}

void sub_1B7AA0(Gun *gun, HeldGun *held, int hand)
{
    memset(gun, 0, sizeof(Gun));
    gun->weapon = -1;
    gun->state = 0;
    gun->flags = 0;
    gun->model = 0;
    gun->fireMode = 0;
    gun->unkC8 = -1;
    gun->unk68 = 0;
    gun->stateTime = 0.0f;
    gun->owner = held;
    gun->hand = hand;
}

/* the same as sub_1B7AA0, inlined below with another order of the stores */
static __inline void gunReset(Gun *gun, HeldGun *held, int hand)
{
    memset(gun, 0, sizeof(Gun));
    gun->weapon = -1;
    gun->state = 0;
    gun->flags = 0;
    gun->model = 0;
    gun->fireMode = 0;
    gun->unk68 = 0;
    gun->stateTime = 0.0f;
    gun->unkC8 = -1;
    gun->owner = held;
    gun->hand = hand;
}

static void sub_1B7AF0(Player *player, Gun *gun)
{
    if (player->controller >= 0 && gun->model && dword_791D50[player->controller] >= 0)
        sub_A5CE0(gun->model, 8, 0);
    if (gun->model)
        propFree(gun->model);
    if (gun->unk58)
        propFree(gun->unk58);
    gunReset(gun, gun->owner, gun->hand);
}

void sub_1B7B80(Player *player)
{
    sub_1B7AF0(player, &player->gun[0]);
    sub_1B7AF0(player, &player->gun[1]);
    sub_1B7AF0(player, &player->gun[2]);
    sub_1B7A30(&player->unkD0C);
}

/* the end of loading a gun */
void sub_1B7BC0(Chr *chr, Gun *gun, HeldGun *held, int limited)
{
    sub_1B6EC0(chr, held, gun, limited);
    gun->unkD8 = 0.0f;
    gun->shotsHeld = 0;
    gun->unkA8 = -1;
    dword_7B0C7C->unkFB0 = 0.0f;
    gun->unkB0 = 0;
    gun->fireMode = 0;
    gun->unk80 = 0.0f;
    gun->unkBC = 0.0f;
    gun->unkB8 = 0;
    held->unkF0 = 1000;
    held->unkF4 = 1000;
    held->heat = 0.0f;
    held->unk10C = 0;
}

/* free the first-person model */
static void sub_1B7C50(Gun *gun, HeldGun *held)
{
    gunEvent(6, gun, held, 0);
    if (gun->model) {
        propFree(gun->model);
        gun->model = 0;
    }
    if (gun->unk58) {
        propFree(gun->unk58);
        gun->unk58 = 0;
    }
}

/* the gun has a first-person model that can be shown (guess) */
int sub_1B7CC0(Gun *gun)
{
    return gun->weapon != -1 && dword_7B0C7C->controller >= 0 && dword_7B0C7C->unkE84
        && off_4F9BAC[gun->weapon].unk00 != -1;
}

/* the fields of view of a weapon */
void sub_1B7D00(Player *player, int weapon)
{
    if (player->view) {
        WeaponDef *def = &off_4F9BAC[weapon];
        player->view->zoomFov = viewGetFov(player->view) * def->viewScale[0];
        player->view->widestFov = viewGetFov(player->view) * def->viewScale[1];
        player->view->narrowestFov = viewGetFov(player->view) * def->viewScale[2];
    }
}

void sub_1B7D70(Player *player, Gun *gun)
{
    if (player->view && gun->weapon != -1) {
        if ((off_4F9BAC[gun->weapon].unk0C & 0x40) && gun->mode != 1) {
            player->view->widestFov = viewGetFov(player->view);
            player->view->narrowestFov = player->view->widestFov;
            player->view->zoomFov = player->view->narrowestFov;
        } else {
            sub_1B7D00(player, gun->weapon);
        }
    }
}

int sub_1B7DF0(Gun *gun)
{
    if (gun->weapon != -1) {
        int flags = off_4F9BAC[gun->weapon].unk0C;
        if ((flags & 0x20) || ((flags & 0x40) && gun->mode == 1))
            return 1;
    }
    return 0;
}

int sub_1B7E30(Gun *gun)
{
    if (gun->weapon != -1) {
        WeaponDef *def = &off_4F9BAC[gun->weapon];
        if (!(def->unk0C & 0x80000) && (dword_7B0C7C->settings->unk74 != 2 || (def->unk0C & 0x100060)))
            return 1;
    }
    return 0;
}

/* animation of a character loading the weapon */
int sub_1B7E80(int weapon)
{
    WeaponDef *def;
    int anim;

    if (weapon < 0)
        return 0;
    def = &off_4F9BAC[weapon];
    anim = def->unk1F8;
    if (byte_7DE455 == 10 && anim <= 0)
        return (def->unk0C & 2) ? 1545 : 1562;
    if (byte_7DE455 != 10) {
        syncRand();
        return 466;
    }
    return anim;
}

/* may a gun fire now: the time since its last shot in this mode is long enough, and with two guns it is the turn of this one (guess).
   NONMATCHING: one value is loaded twice, one time in the original. Differential test: INCOMPLETE, 71% of the code run, no difference */
int sub_1B7ED0(Gun *gun, int second, int mode, int alternative)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    HeldGun *held;
    WeaponDef *def;
    WeaponMode *m;
    int flags, ammo, two, time, need, turn;
    int first[2], last[2], other[2];

    turn = 1;
    if (gun && gun->hand == 2 && gun->weapon != -1 && (off_4F9BAC[gun->weapon].unk0C & 0x4000))
        return 0;
    held = gun->owner;
    def = &off_4F9BAC[held->weapon];
    m = weaponMode(def, mode);
    flags = m->flags;
    if ((flags & 0x80) && alternative == 1)
        return 0;
    ammo = def->ammo;
    two = chrHasTwoGuns(chr);
    time = !mode ? held->unkF0 : held->unkF4;
    need = !alternative ? (int)(dword_4E8CEC * m->interval) : (int)(dword_4E8CEC * m->burstInterval);
    first[0] = two ? chr->gun[0].unkF0 : -1;
    first[1] = two ? chr->gun[0].unkF4 : -1;
    last[0] = chr->gun[1].unkF0;
    last[1] = chr->gun[1].unkF4;
    other[0] = !second && two ? last[0] : first[0];
    other[1] = !second && two ? last[1] : first[1];

    if (two && dword_7B0C7C->gun[0].state == 1) {
        int loaded, loaded2 = 0;
        if (def->clipSize != 0 && def->clipSize != 1)
            loaded = chr->gun[0].ammo[ammo] > 0;
        else
            loaded = chr->ammo[ammo] > 0;
        if (chr->gun[1].weapon != -1) {
            if (off_4F9BAC[chr->gun[1].weapon].clipSize != 0 && def->clipSize != 1)
                loaded2 = chr->gun[1].ammo[ammo] > 0;
            else
                loaded2 = chr->ammo[ammo] > 0;
        }
        if (loaded && (first[0] > last[0] || dword_7B0C7C->gun[1].state != 1 || !loaded2))
            turn = 0;
    }

    if (((flags & 0x4000) && !alternative && time >= need && (!two || other[mode] >= MIN(need / 2, 1)) && second == turn)
        || (time >= need && (!two || other[mode] >= need / 2) && second == turn))
        return 1;
    return 0;
}

/* a blow with the gun is under way and has not come far enough for the next */
static int sub_1B8160(Gun *gun)
{
    WeaponDef *def = &off_4F9BAC[gun->weapon];
    if (!gun->model)
        return dword_7B0C7C->flags & 0x400;
    if ((gun->anim == 21 || gun->anim == 22) && def->unk170 > gun->unkF0)
        return 1;
    return 0;
}

#define LENGTH(x, y, z) ((float)sqrt(((x) * (x)) + ((y) * (y)) + ((z) * (z))))
#define DISTANCE(a, b) LENGTH((a)->x - (b)->x, (a)->y - (b)->y, (a)->z - (b)->z)

/* the name is a guess */
static __forceinline void damageSetAmount(Damage *damage, float amount)
{
    damage->amount = amount;
}

/* hit something with the gun itself: it has to be near enough, in front of the player and not behind a wall; 1 if it was hit. */
static int sub_1B81B0(Gun *gun, Prop *target, float reach, Prop *attacker, Vec3 *pos)
{
    Vec3 dir;
    float distance;
    Prop *wall;
    PropHits hits;
    Damage damage;
    dir.x = pos->x - dword_7B0C7C->unk0B4.x;
    dir.y = pos->y - dword_7B0C7C->unk0B4.y;
    dir.z = pos->z - dword_7B0C7C->unk0B4.z;
    distance = DISTANCE(pos, &dword_7B0C7C->unk0B4);
    normalise(&dir);
    if (distance < reach) {
        if (dword_7B0C7C->unk0C0 * dir.x + dword_7B0C7C->unk0C4 * dir.y + dword_7B0C7C->unk0C8 * dir.z > 0.0f) {
            hits.count = 0;
            hits.stop = 0;
            wall = sub_88C60(dword_7B0C7C->unkF54, &dword_7B0C7C->unk0B4, (Vec3 *)&dword_7B0C7C->unk0C0, 1, 0, 0, 0, 0x2000050, 1, (int)&hits);
            if ((!wall || wall->kind != 2) && !hits.count) {
                Vec3 way;
                float factor;
                way.x = pos->x - dword_7B0C7C->unk0B4.x;
                way.y = pos->y - dword_7B0C7C->unk0B4.y;
                way.z = pos->z - dword_7B0C7C->unk0B4.z;
                normalise(&way);
                gun->flags |= 1;
                sub_B91F0(&damage);
                damage.target = target;
                damage.weapon = attacker;
                damage.attacker = attacker;
                damage.type = damage.unk14 = gun->weapon == 33;
                damage.unk34 = 1.0f;
                damage.unk44 = 3;
                damage.position = pos;
                damage.direction = &way;
                damage.unk4C = 0.7f;
                damage.unk50 = 1.3f;
                damage.unk40 = 4;
                damageSetAmount(&damage, !sub_161630(target, &attacker->pos, 0.0f) ? 1.0f : 0.5f);
                if (gun->weapon == 33)
                    factor = byte_7DE455 == 10 && target->kind == 8 && sub_D6D00(target->chr->type48) ? 3.75f : 2.0f;
                else
                    factor = byte_7DE455 == 10 ? 1.5f : 0.8f;
                damage.amount *= factor;
                sub_BB6C0(&damage);
                return 1;
            }
        }
    }
    return 0;
}

/* where the sounds of a gun come from: beside the player who holds it, else the gun, else the character */
void sub_1B8530(HeldGun *held, Vec3 *pos, int aside)
{
    Chr *chr = held->chr;
    if (chr && chr->prop && chr->prop->player && chr->prop->player->controller > -1) {
        pos->x = chr->prop->player->unk0B4.x;
        pos->y = chr->prop->player->unk0B4.y;
        pos->z = chr->prop->player->unk0B4.z;
        if (aside) {
            Player *player = chr->prop->player;
            if (player->gun[0].weapon != -1) {
                Gun *gun = &player->gun[1];
                float side = gun && gun->owner == held ? 0.6f : -0.6f;
                pos->x -= player->unk0C8 * side;
                pos->z += chr->prop->player->unk0C0 * side;
            }
        }
        pos->x += chr->prop->player->unk0C0 * 0.3f;
        pos->z += chr->prop->player->unk0C8 * 0.3f;
    } else if (held->prop) {
        Vec3 *p = sub_A5A60(held->prop);
        pos->x = p->x;
        pos->y = p->y;
        pos->z = p->z;
    } else {
        sub_45CF0(chr, pos);
    }
}

static __inline int soundAt(int id, float volume, Vec3 *pos)
{
    SoundRequest sound;
    sub_45390(&sound);
    sound.hasPos = 1;
    sound.id = id;
    sound.volume = volume;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    return sub_45820(&sound);
}

static __inline int soundAtLater(int id, int delay, float volume, Vec3 *pos)
{
    SoundRequest sound;
    sub_45390(&sound);
    sound.hasPos = 1;
    sound.delay = delay;
    sound.id = id;
    sound.volume = volume;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    return sub_45820(&sound);
}

static __inline int soundAtLaterPitch(int id, int delay, float pitch, float volume, Vec3 *pos)
{
    SoundRequest sound;
    sub_45390(&sound);
    sound.hasPos = 1;
    sound.delay = delay;
    sound.id = id;
    sound.unk14 = pitch;
    sound.volume = volume;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    return sub_45820(&sound);
}

int sub_1B8690(int id, HeldGun *held, int aside)
{
    Vec3 pos;
    sub_1B8530(held, &pos, aside);
    return soundAt(id, dword_7E71F0, &pos);
}

int sub_1B8710(int id, HeldGun *held, float seconds, int aside)
{
    Vec3 pos;
    sub_1B8530(held, &pos, aside);
    return soundAtLater(id, (int)(dword_4E8CEC * seconds), dword_7E71F0, &pos);
}

int sub_1B87B0(int id, HeldGun *held, float seconds, float pitch, int aside)
{
    Vec3 pos;
    sub_1B8530(held, &pos, aside);
    return soundAtLaterPitch(id, (int)(dword_4E8CEC * seconds), pitch, dword_7E71F0, &pos);
}

/* the weapon that the player wants in a gun, -1 none */
static int sub_1B8860(Gun *gun)
{
    Prop *prop = dword_7B0C7C->prop;
    Chr *chr = PLAYER_CHR(dword_7B0C7C);
    int weapon = -1;
    if (gun->hand == 2) {
        if (dword_7B0C7C->gun[1].weapon != -1 && sub_1B6350(&off_4F9BAC[dword_7B0C7C->gun[1].weapon], 39, 1))
            weapon = prop ? dword_4FA128[chr->unk0A0].weapons[1] : -1;
    } else if (!chr->unk080 || (gun->hand && !(g_gameFlags & 0x1000))) {
        weapon = dword_4FA128[chr->unk094].weapons[gun->hand];
    }
    return weapon;
}

/* the gun is the wanted one, for the same number of hands */
static int sub_1B8910(Gun *gun)
{
    return sub_1B8860(gun) == gun->weapon
        && (dword_4FA128[dword_7B0C7C->prop->chr->unk094].weapons[0] != -1) == gun->unk40;
}

/* a hand without a gun: take the wanted one, or fire the mounted gun or vehicle that the player is on */
static void sub_1B8950(Gun *gun, HeldGun *held, int hand)
{
    unsigned int state = dword_7B0C7C->state;
    Chr *chr = dword_7B0C7C->prop->chr;
    if (sub_1B8860(gun) > -1 && state != 128 && state != 32 && state != 0x10000 && state != 64
        && (hand == 1 || dword_7B0C7C->gun[1].weapon == -1 || sub_1B8910(&dword_7B0C7C->gun[1]))) {
        int weapon = sub_1B8860(gun);
        if (gun->model)
            sub_1B7C50(gun, held);
        held->weapon = weapon;
        gun->weapon = weapon;
        chr->unk098 = chr->unk094;
        gunSetState(gun, 4);
    } else if (hand == 1) {
        volatile int model = (int)gun->model;   /* stored on the stack and never read in the original */
        if (dword_7B0CC0 && state != 32 && state != 64 && state != 128 && state != 0x10000) {
            dword_7B0CC0->zoomFov = viewGetFov(dword_7B0CC0);
            dword_7B0CC0->widestFov = viewGetFov(dword_7B0CC0);
            dword_7B0CC0->narrowestFov = viewGetFov(dword_7B0CC0);
        } else if (state == 64) {
            Prop *mount = chr->unkC14;
            HeldGun *mounted = mount->unit->gun;
            if (sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[0])
                sub_244F30(mount, mounted, 0, 0, 4, chr);
            else if (sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[1])
                sub_244F30(mount, mounted, 1, 0, 4, chr);
        }
    }
}

/* reset the matrices of all parts of a model */
void sub_1B8B00(Prop *prop)
{
    int i;
    prop->flags |= 0x200000;
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(&prop->obj->mtx[i * 16]);
}

/* a character loads its gun: sound and animation; returns the animation or -1 */
int sub_1B8B50(Chr *chr)
{
    int anim = -1;
    soundAtLater(3343, 40, dword_7E71F0, &chr->prop->pos);
    if (!(chr->flags10 & 0x60000) && !sub_D6DD0(chr->unk04A)) {
        int weapon = dword_4FA128[chr->unk094].weapons[1];
        if (weapon >= 0 && weapon < 66) {
            anim = sub_1B7E80(weapon);
            if (anim >= 0)
                sub_5F460(chr->prop, anim, 0.2f, 1.0f);
        }
    }
    return anim;
}

void sub_1B8C40(void)
{
    int i;
    for (i = g_numPlayers; i < dword_74C37C; i++)
        sub_2B8F90(dword_7A3580[i]->prop);
}

/* the glow at the muzzle of a charged weapon 20, two turning pictures; tells the weapon first */
void sub_1B8C70(Gun *gun, HeldGun *held)
{
    Vec3 *pos;
    if (held) {
        if (held->chr && chrFadeAlpha(&held->chr->fx) < 1.0f)
            return;
        gunEvent(15, gun, held, 0);
    }
    if (gun && gun->model)
        pos = &gun->unk00;
    else if (held && held->prop)
        pos = &held->muzzle;
    else
        return;
    if (pos && held->weapon == 20 && held->heat > 0.0f) {
        int texture = texGetId(841);
        int width = g_texTable->info[texture].width;
        int height = g_texTable->info[texture].height;
        float bright = held->charge * 2.0f > 1.0f ? 1.0f : held->charge * 2.0f;
        unsigned int colour = ((int)(bright * 255.0f) << 24) | 0xF2F7F;
        unsigned int colour2 = ((int)(bright * 255.0f) << 24) | 0xF1F7F;
        sub_19650(2);
        sub_19D70(2);
        if (held->chr->index < g_numPlayers || held->chr->unkBAC > 1) {
            int i;
            for (i = 0; i < 2; i++) {
                float size = dword_7B0CC0->unk268 * (i == 0 ? 150.0f : 100.0f) + bright * 50.0f;
                Vec3 p;
                Vec4 v;
                p.x = pos->x;
                p.y = pos->y;
                p.z = pos->z;
                matTransformPoint4(dword_7B0CC0->mtx20C, &p, &v);
                if (v.x >= 0.0f - v.w && v.x <= v.w && v.y >= 0.0f - v.w && v.y <= v.w && v.z >= 0.0f - v.w && v.z <= v.w) {
                    Vec3 a, b, c, d;
                    unsigned int use = i == 0 ? colour : colour2;
                    float angle, inv, sine, cosine, scaled;
                    int n;
                    scaled = size / v.w;
                    angle = sub_153BD0() * 6.2831855f;
                    if (scaled > 512.0f)
                        scaled = 512.0f;
                    inv = 1.0f / v.w;
                    v.x *= inv;
                    v.y *= inv;
                    v.z *= inv;
                    p.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
                    p.y = ((float)-dword_7E71C8->halfHeight * v.y) + dword_7E71C8->cy;
                    p.z = v.z;
                    sub_1ED50(texture);
                    n = (int)(angle * 325.94931f + 0.5f);
                    sine = dword_7A38A0[n & 0x7FF] * scaled;
                    cosine = dword_7A38A0[(n + 512) & 0x7FF] * scaled;
                    a.x = cosine + p.x;
                    a.y = sine + p.y;
                    a.z = p.z;
                    b.x = sine + p.x;
                    b.y = p.y - cosine;
                    b.z = p.z;
                    c.x = p.x - sine;
                    c.y = cosine + p.y;
                    c.z = p.z;
                    d.x = p.x - cosine;
                    d.y = p.y - sine;
                    d.z = p.z;
                    sub_167B0(width, height, use, &a, &b, &c, &d);
                }
            }
        }
    }
}

/* handler of a gun held by a character: drawn unless it belongs to the player whose view this is */
void sub_1B90A0(Prop *prop, int pass)
{
    if (pass == 1 && prop->parent) {
        Prop *holder = prop->parent->prop;
        if (holder) {
            if (!(dword_7B0CC0->flags & 4) || !holder->player || holder->player->view != dword_7B0CC0)
                sub_1B8C70(0, prop->data);
        }
    }
}

int sub_1B90F0(void)
{
    return !(g_gameFlags & 0x60000000) && (dword_7B0CC0->flags & 4);
}

/* the guns in the hands of the current player, drawn with a projection of their own */
void sub_1B9120(void)
{
    if (dword_7B0C7C->prop) {
        Mtx projection;
        Prop *prop = dword_7B0C7C->prop; Chr *chr = prop->chr;
        if (sub_139160() && !(13.5f > dword_7B0CC0->fov) && !(dword_759ED0 > 0.001f)) {
            int old;
            sub_1B73F0(&projection);
            sub_1C5D0(&projection);
            if (dword_7B0C7C->controller >= 0) {
                sub_12F70(13, &dword_7B0C7C->gun[1], 0, 0);
                sub_12F70(13, &dword_7B0C7C->gun[0], 0, 0);
            }
            sub_55EA0();
            sub_55E70(8355841.0f, dword_4D1920, 0);
            sub_56080();
            sub_19D70(0);
            sub_19650(4);
            old = returnOne(1);
            sub_A2900(dword_7B0C7C->controller + 202, 0);
            sub_19D70(1);
            sub_19650(5);
            sub_A2900(dword_7B0C7C->controller + 202, 2);
            sub_19650(2);
            sub_A2900(dword_7B0C7C->controller + 202, 1);
            returnOne(old);
            if (dword_7B0C7C->controller >= 0) {
                sub_12F70(14, &dword_7B0C7C->gun[0], 0, 0);
                sub_12F70(14, &dword_7B0C7C->gun[1], 0, 0);
            }
            debugNull(dword_7B0C7C->controller + 202);
            sub_1B8C70(&dword_7B0C7C->gun[0], &chr->gun[0]);
            sub_1B8C70(&dword_7B0C7C->gun[1], &chr->gun[1]);
            sub_55EC0();
            sub_56080();
            sub_1C5D0((Mtx *)dword_7B0CC0->mtx204);
        }
    }
}

int sub_1B9300(int weapon, int mode)
{
    if (weapon >= 0 && weapon < 66)
        return weaponMode(&off_4F9BAC[weapon], mode)->flags & 1;
    return 0;
}

/* Which guns and modes a character without a player may fire now (names guessed): for each of the two modes, whether each gun may, in two
   kinds that wait for different times; and whether there are rounds at all. flags & 1: only the second gun counts */
void sub_1B9340(int flags, Chr *chr, FireChoice *out)
{
    int ready[2][2], ready2[2][2], loaded[2][2];
    int i, mode;
    int both = 1;
    int any = 0;
    int time = chr->gun[1].unkF0;
    int single = flags & 1;
    if (!single && !chr->unk080 && chr->gun[0].weapon != -1) {
        if (chr->gun[0].unkF0 > time)
            both = 0;
        else
            time = chr->gun[0].unkF0;
        time *= 2;
    }
    for (i = 0; i < 2; i++) {
        HeldGun *held = i == 0 ? &chr->gun[0] : &chr->gun[1];
        ready[i][0] = 0;
        ready[i][1] = 0;
        ready2[i][0] = 0;
        ready2[i][1] = 0;
        loaded[i][0] = 0;
        loaded[i][1] = 0;
        if (i != 0 || (!single && !chr->unk080)) {
            if (held->weapon != -1) {
                WeaponDef *def = &off_4F9BAC[held->weapon];
                for (mode = 0; mode < 2; mode++) {
                    int ammo = def->ammo;
                    int clip = def->clipSize;
                    if (mode == 1 && def->ammo2 && def->ammo2 != ammo) {
                        clip = def->clipSize2;
                        ammo = def->ammo2;
                    }
                    if (ammo) {
                        WeaponMode *m = weaponMode(def, mode);
                        int rounds = clip != 0 && clip != 1 ? held->ammo[ammo] : chr->ammo[ammo];
                        loaded[i][mode] = m->rounds <= rounds && m->rounds > 0;
                        if (m->rounds <= chr->ammo[ammo] && m->rounds > 0)
                            any = 1;
                        if (loaded[i][mode]) {
                            if (chr->unk094 == 35) {
                                int start = chr->unkBAC;
                                int track = sub_1C5250() - start;
                                if (start > 0 && sub_1C5210(track, time)) {
                                    ready[i][mode] = 1;
                                    ready2[i][mode] = 1;
                                } else {
                                    ready[i][mode] = 0;
                                    ready2[i][mode] = 0;
                                }
                            } else {
                                float factor;
                                if (byte_7DE455 == 10) {
                                    factor = dword_4ECA78[chr->gun[1].weapon].wait[(chr->unkB04 - 1) / 5];
                                } else {
                                    factor = (chr->unkB04 * 0.06666667f) * 0.7f + dword_4ECA78[chr->gun[1].weapon].wait[(chr->unkB04 - 1) / 5];
                                    if (chr->fx.flags & 0x1000)
                                        factor *= 0.8f;
                                }
                                if (time >= (int)((int)(m->interval * dword_4E8CEC) * factor + dword_4E8CEC * m->unk0C)) {
                                    out->unk20 = 1;
                                    if (m->rounds <= rounds && m->unk04 != -1)
                                        ready[i][mode] = 1;
                                }
                                if (time >= (int)((int)(m->burstInterval * dword_4E8CEC) * factor + dword_4E8CEC * m->unk0C)) {
                                    out->unk20 = 1;
                                    if (m->rounds2 <= rounds && m->unk04 != -1)
                                        ready2[i][mode] = 1;
                                }
                                if (chr->unk094 == 16) {
                                    if (chr->unkBAC > 20)
                                        ready[i][mode] = ready2[i][mode];
                                    else
                                        ready2[i][mode] = ready[i][mode];
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    for (mode = 0; mode < 2; mode++) {
        out->first[mode] = 1;
        if (!ready[0][mode]) {
            out->second[mode] = ready[1][mode];
        } else {
            out->second[mode] = 1;
            out->first[mode] = ready[1][mode] ? both : 0;
        }
        out->first2[mode] = 1;
        if (!ready2[0][mode]) {
            out->second2[mode] = ready2[1][mode];
        } else {
            out->second2[mode] = 1;
            out->first2[mode] = ready2[1][mode] ? both : 0;
        }
        out->empty[mode] = !loaded[0][mode] && !loaded[1][mode];
    }
    out->allEmpty = out->empty[0] && out->empty[1] && !any;
}

/* put the rounds of the clips back */
void sub_1B9760(Chr *chr, HeldGun *held)
{
    if (held->weapon != -1) {
        WeaponDef *def = &off_4F9BAC[held->weapon];
        if (def->ammo) {
            chr->ammo[def->ammo] += held->ammo[def->ammo];
            held->ammo[def->ammo] = 0;
        }
        if (def->ammo2) {
            chr->ammo[def->ammo2] += held->ammo[def->ammo2];
            held->ammo[def->ammo2] = 0;
        }
    }
}

/* the guns of a character are taken away: stop their sounds and tell the weapons */
void sub_1B97C0(Chr *chr)
{
    Player *player = chr->prop->player;
    if (chr->gun[0].sound >= 0)
        sub_46570(&chr->gun[0].sound, 1.0f, 0.2f, 0);
    if (chr->gun[1].sound >= 0)
        sub_46570(&chr->gun[1].sound, 1.0f, 0.2f, 0);
    gunEvent(6, player ? &player->gun[0] : 0, &chr->gun[0], 0);
    gunEvent(6, player ? &player->gun[1] : 0, &chr->gun[1], 0);
    if (player)
        gunEvent(6, &player->gun[2], &player->unkD0C, 0);
}

int sub_1B98F0(int weapon)
{
    if (weapon >= 0 && weapon < 66)
        return off_4F9BAC[weapon].unk24C;
    return -1;
}

int sub_1B9920(int weapon)
{
    if (weapon >= 0 && weapon < 66)
        return off_4F9BAC[weapon].unk250;
    return -1;
}

float sub_1B9950(int weapon)
{
    if (weapon >= 0 && weapon < 66)
        return off_4F9BAC[weapon].unk34;
    return 1.0f;
}

float sub_1B9980(int weapon)
{
    if (weapon >= 0 && weapon < 66)
        return off_4F9BAC[weapon].unk38;
    return 1.0f;
}

int sub_1B99B0(int item)
{
    if (item >= 0 && item < 70) {
        int weapon = dword_4FA128[item].weapons[1];
        if (weapon >= 0 && weapon < 66)
            return off_4F9BAC[weapon].ammo;
    }
    return 0;
}

int sub_1B99F0(int item)
{
    if (item >= 0 && item < 70) {
        int weapon = dword_4FA128[item].weapons[1];
        if (weapon >= 0 && weapon < 66)
            return off_4F9BAC[weapon].ammo2;
    }
    return 0;
}

static int sub_1B9A30(Gun *gun)
{
    if (sub_1B63D0(gun, 9) || sub_1B63D0(gun, 14) || sub_1B63D0(gun, 19) || sub_1B63D0(gun, 18)
        || sub_1B63D0(gun, 33) || sub_1B63D0(gun, 20) || sub_1B63D0(gun, 34))
        return 0;
    return 1;
}

float sub_1B9AB0(Chr *chr)
{
    if (!chr->unk094)
        return -0.238f;
    return dword_4FA128[chr->unk094].unk34;
}

float sub_1B9AD0(Chr *chr)
{
    if (!chr->unk094)
        return 0.0f;
    return dword_4FA128[chr->unk094].unk30;
}

static __inline Prop *propOf(unsigned int *id)
{
    unsigned int n = *id;
    if (n) {
        Prop *prop = &g_props[n >> 22];
        if (prop->id == n)
            return prop;
        *id = 0;
    }
    return 0;
}

/* carry out the part changes remembered by sub_1B5750 */
void sub_1B9AF0(void)
{
    int i;
    if (dword_759ED8) {
        for (i = 0; i < 20; i++) {
            PartChange *change = &dword_759EE0[i];
            if (change->prop) {
                Prop *prop = propOf(&dword_759EE0[i].prop);
                if (change->tick <= dword_7DE318 - 2) {
                    if (prop)
                        propSetPartShown(prop, change->part, change->shown);
                    memset(change, 0, sizeof(PartChange));
                    dword_759ED8--;
                }
            }
        }
    }
}

/* put the gun into another mode: both records, the view, and a second prop that is only there in one of them */
void sub_1B9B80(Gun *gun, HeldGun *held, int mode)
{
    if (gun) {
        int flags = off_4F9BAC[gun->weapon].unk0C;
        gun->mode = mode;
        gun->owner->mode = mode;
        sub_1B7D70(dword_7B0C7C, gun);
        if (flags & 0x40) {
            if (playerIsLooking(dword_7B0C7C) && !sub_1B7DF0(gun))
                playerClearFlags(dword_7B0C7C, 0x40);
            else if (!playerIsLooking(dword_7B0C7C) && (dword_7B0C7C->flags & 0x20) && sub_1B7DF0(gun))
                playerSetFlags(dword_7B0C7C, 0x40);
        }
        if (gun->unk58) {
            if (!mode) {
                gun->unk58->flags &= ~1;
                gun->owner->prop->obj->shownParts &= ~2;
                gun->owner->prop->flags &= ~0x60;
                sub_E0520(gun->owner->prop);
                weaponEvent(gun->owner->weapon, 22, 0, gun->owner, 0);
            } else {
                gun->unk58->flags |= 1;
                gun->owner->prop->obj->shownParts |= 2;
                gun->owner->prop->flags |= 0x60;
                weaponEvent(gun->owner->weapon, 22, 0, gun->owner, 1);
            }
        }
    }
    if (held)
        held->mode = mode;
}

/* fill up the ammunition of both guns of an item */
void sub_1B9CF0(Chr *chr, int item)
{
    int i;
    for (i = 0; i < 2; i++)
        sub_1B5920(chr, dword_4FA128[item].weapons[i]);
}

/* the first item of each group for the weapon menu */
void sub_1B9D30(Player *player)
{
    int i;
    for (i = 0; i < dword_75A024; i++)
        player->itemOfGroup[i] = sub_1B6BB0(i);
}

int sub_1B9D90(Player *player)
{
    return chrHasTwoGuns(player->prop->chr);
}

/* start an animation of the gun */
void sub_1B9DC0(Gun *gun, int anim, float a)
{
    if (gun->state) {
        int old = gun->anim;
        if (anim >= 0)
            sub_12F70(18, gun, gun->owner, 0);
        gun->anim = anim;
        gun->flags &= ~8;
        gun->flags |= 2;
        if (old != anim)
            gun->flags |= 4;
        gun->unkF4 = a;
        gun->unkF0 = 0.0f;
        if (anim >= 0)
            sub_12F70(17, gun, gun->owner, old != anim);
        if (anim == 9) {
            WeaponMode *mode = weaponMode(&off_4F9BAC[gun->weapon], gun->fireMode);
            sub_1B8710(mode->sound, gun->owner, mode->soundDelay, 1);
        }
    }
}

void sub_1B9E90(Gun *gun, int anim)
{
    sub_1B9DC0(gun, anim, 0.0f);
}

/* the animation of the gun for a step; with two guns 39 to 42 become 43 and 44 */
WeaponAnim *sub_1B9EB0(Gun *gun, int anim)
{
    if (gun->weapon != -1) {
        WeaponDef *def = &off_4F9BAC[gun->weapon];
        if (gun->hand == 2 && (off_4F9BAC[gun->weapon].unk0C & 0x4000) && (anim == 39 || anim == 40 || anim == 41 || anim == 42))
            def = &off_4F9BAC[dword_7B0C7C->gun[1].weapon];
        if (chrHasTwoGuns(dword_7B0C7C->prop->chr)) {
            if (anim == 39 || anim == 41)
                anim = 43;
            else if (anim == 40 || anim == 42)
                anim = 44;
        }
        return sub_1B6350(def, anim, (gun->hand == 0 || gun->hand == 2) ? 1 : gun->unk40 ? 2 : 0);
    }
    return 0;
}

/* the item to take instead of one with flag 4 that needs a free hand (guess) */
static __forceinline int itemAllowed(Chr *chr, int item)
{
    if ((dword_4FA128[item].flags & 4) && chr->unk080 && !(g_gameFlags & 0x1000)) {
        item--;
        while (!((char)dword_4FA128[item].flags & 0x80))
            item--;
    }
    return item;
}

/* the animation of a gun at rest */
static int sub_1B9F90(Gun *gun)
{
    if (gun->mode && gunHasAnim(gun, 27))
        return 27;
    return 10;
}

/* start an animation of the gun and that of the arms that hold it */
static void sub_1BA020(Gun *gun, int anim, int arms, float time, float speed)
{
    if (!gunIsMirror(gun)) {
        if (gun->model)
            sub_5BC20(gun->model, anim, time, speed, 1.0f);
    }
    if (!chrHasTwoGuns(dword_7B0C7C->prop->chr)) {
        if (gun->hand == 1) {
            sub_5BC20(dword_7B0C7C->unkE84, arms, time, speed, 1.0f);
            sub_5A360(arms, time, speed, 1.0f, ARMS_BLEND(dword_7B0C7C), ARMS_SLOT(dword_7B0C7C, 0), ARMS_SLOT(dword_7B0C7C, 1));
        }
    } else if (gun->hand == 1) {
        ObjInst *obj = dword_7B0C7C->unkE84->obj;
        sub_5A360(arms, time, speed, 1.0f, &obj->blending, &obj->slot[0], &obj->slot[1]);
    } else {
        sub_5A360(arms, time, speed, 1.0f, ARMS_BLEND(dword_7B0C7C), ARMS_SLOT(dword_7B0C7C, 0), ARMS_SLOT(dword_7B0C7C, 1));
    }
}

/* give the character an item to hold next */
void sub_1BA130(Chr *chr, int item)
{
    item = itemAllowed(chr, item);
    chr->unk094 = item;
    if (chr->index < g_numPlayers)
        g_players[chr->index].itemOfGroup[dword_4FA128[item].group] = item;
}

void sub_1BA1B0(Chr *chr)
{
    int item = itemAllowed(chr, chr->unk094);
    if (item != chr->unk094)
        sub_1BA130(chr, item);
}

static __inline int ammoMax(int ammo)
{
    if (dword_4EA3F8[ammo].flags & 1)
        return (int)((float)dword_4EA3F8[ammo].max * dword_4E8CEC * (1.0f / 60.0f));
    return dword_4EA3F8[ammo].max;
}

/* give rounds up to the most that can be carried; returns how many were taken */
int sub_1BA220(Chr *chr, int ammo, int count)
{
    int held = sub_1B67E0(chr, ammo);
    int old = chr->ammo[ammo];
    int max = ammoMax(ammo);
    chr->ammo[ammo] += count;
    if (chr->ammo[ammo] + held > max)
        chr->ammo[ammo] = max - held;
    return chr->ammo[ammo] - old;
}

/* the same in clips of the weapon of an item */
int sub_1BA2B0(Chr *chr, int item, int clips)
{
    int weapon = dword_4FA128[item].weapons[1];
    if (weapon != -1) {
        WeaponDef *def = &off_4F9BAC[weapon];
        int ammo = def->ammo;
        int size = def->clipSize;
        if (size < 1)
            size = 1;
        return sub_1BA220(chr, ammo, size * clips);
    }
    return 0;
}

/* use up the rounds of a shot unless a cheat or the game mode makes them endless */
void sub_1BA300(Chr *chr, HeldGun *held, Gun *gun, int ammo, int rounds, int clipSize)
{
    WeaponDef *def = &off_4F9BAC[held->weapon];
    WeaponMode *mode = weaponMode(def, gun->fireMode);
    Player *player = chr->prop->player;
    if (((!(dword_790954 & (dword_790958 & sub_1CD040()) & 0x10) || (dword_79094C == 101 && frontVars.kind != 5))
            && !(g_gameFlags & 0x100) && !(player->flags & 0x4000))
        || (netIsActive() && dword_7B0C7C->controller >= 0)) {
        if (!dword_6D6114 && (byte_7DE455 != 10 || !(mode->flags & 0x40)))
            sub_1B66E0(chr, held, ammo, rounds, clipSize);
    }
    if (!chr->ammo[def->ammo])
        weaponEvent(gun->weapon, 2, gun, held, 0);
}

/* may the character change to this item: it has it, and rounds for both of its weapons if it needs any */
int sub_1BA410(Chr *chr, int item, int a)
{
    int result = 0;
    if (item == 0)
        return chr->index >= g_numPlayers;
    if (item == 1) {
        if (chr->index < g_numPlayers && !(g_gameFlags & 0x2000))
            return !chr->unk54C[56];
        return 0;
    }
    if (!(chr->index < g_numPlayers && (dword_4FA128[item].flags & 2)) && !(dword_4FA128[item].flags & 0x10)
        && !(chr->index < g_numPlayers && (dword_4FA128[item].flags & 0x100) && sub_1B68F0(chr, item)) && chr->unk54C[item]) {
        int type[2], clip[2], second[2], secondType[2], rounds[2];
        int i, noAmmo;
        clip[0] = 0; clip[1] = 0;
        type[0] = 0; type[1] = 0;
        second[0] = 0; second[1] = 0;
        secondType[0] = 0; secondType[1] = 0;
        rounds[0] = 1; rounds[1] = 1;
        for (i = 0; i < 2; i++) {
            int weapon = dword_4FA128[chr->unk098].weapons[i];
            
            if (weapon != -1 && &chr->gun[i]) {
                WeaponDef *def = &off_4F9BAC[weapon];
                HeldGun *held = &chr->gun[i];
                clip[i] = held->ammo[def->ammo];
                type[i] = def->ammo;
                if (def->ammo2 && def->ammo2 != def->ammo) {
                    second[i] = held->ammo[def->ammo2];
                    secondType[i] = def->ammo2;
                }
            }
        }
        for (i = 0; i < 2; i++) {
            int weapon = dword_4FA128[item].weapons[i];
            if (weapon != -1) {
                WeaponDef *def = &off_4F9BAC[weapon];
                rounds[i] = chr->ammo[def->ammo];
                if (def->ammo2 && def->ammo2 != def->ammo)
                    rounds[i] += chr->ammo[def->ammo2];
                if (def->ammo == type[0])
                    rounds[i] += clip[0];
                if (def->ammo == type[1])
                    rounds[i] += clip[1];
                if (def->ammo2) {
                    if (def->ammo2 == secondType[0])
                        rounds[i] += second[0];
                    if (def->ammo2 == secondType[1])
                        rounds[i] += second[1];
                }
            }
        }
        if (a) {
            if (item == 47 || item == 46 || item == 44 || item == 43)
                noAmmo = 0;
            else if (item == 45)
                noAmmo = projectileCountTargeting(chr) != 0;
            else
                noAmmo = 1;
        } else {
            noAmmo = sub_1B6950(chr, item);
        }
        if (((rounds[0] && rounds[1]) || noAmmo)
            && !(chr->unk080 && dword_4FA128[chr->unk094].weapons[1] == dword_4FA128[item].weapons[1]
                && dword_4FA128[chr->unk094].weapons[0] != dword_4FA128[item].weapons[0])) {
            if (chr->index < g_numPlayers && item == 49) {
                WeaponDef *def = &off_4F9BAC[dword_4FA128[49].weapons[1]];
                if ((def->unk0C & 0x1000) && !chr->ammo[def->ammo2])
                    return 0;
            }
            return 1;
        }
    }
    return result;
}

/* may the character change to an item it has just picked up? The profile decides: 0 always, 2 if better, 3 if ... (guess). */
int sub_1BA7B0(Chr *chr, int item, int a)
{
    Player *player = chr->prop->player;
    int choice = 2;
    if (player && player->settings)
        choice = player->settings->unk68;
    if (chr->index < g_numPlayers && (item == 56 || item == 57) && chr->unk094 == 1)
        return 1;
    if (dword_4FA128[item].weapons[1] != dword_4FA128[chr->unk094].weapons[1] || dword_4FA128[item].weapons[0] != -1) {
        switch (choice) {
        case 0:
            return sub_1BA410(chr, item, 0);
        case 3:
            if (!a)
                return sub_1BA410(chr, item, 0);
            break;
        case 4:
            if (!a) {
                if (chr->index < g_numPlayers) {
                    if (dword_4FA128[item].unk08 <= dword_4FA128[chr->unk094].unk08)
                        return sub_1BA410(chr, item, 0);
                } else {
                    if (dword_4FA128[item].unk04 <= dword_4FA128[chr->unk094].unk04)
                        return sub_1BA410(chr, item, 0);
                }
            }
            break;
        case 2:
            if (chr->index < g_numPlayers) {
                if (dword_4FA128[item].unk08 <= dword_4FA128[chr->unk094].unk08)
                    return sub_1BA410(chr, item, 0);
            } else {
                if (dword_4FA128[item].unk04 <= dword_4FA128[chr->unk094].unk04)
                    return sub_1BA410(chr, item, 0);
            }
            break;
        }
    }
    return 0;
}

static __inline int chrIsPlayer(Chr *chr)
{
    if (chr->index < g_numPlayers)
        return 1;
    return 0;
}

/* the next usable item of the same group */
int sub_1BA8F0(Chr *chr, int item, int wrap)
{
    int first = itemPlace(item);
    int i = first;
    int next;
    if (item < (chr->index < g_numPlayers))
        return item;
    do {
        i++;
        if (i >= 70) {
            if (!wrap)
                return item;
            i = chr->index < g_numPlayers;
        }
        next = dword_4FC888[i];
    } while ((dword_4FA128[next].group != dword_4FA128[item].group || !sub_1BA410(chr, next, 1)) && first != i);
    return next;
}

/* the one before */
int sub_1BA9B0(Chr *chr, int item, int wrap)
{
    int first = itemPlace(item);
    int i = first;
    int next;
    if (item < chrIsPlayer(chr))
        return item;
    do {
        i--;
        if (i < chrIsPlayer(chr)) {
            if (!wrap)
                return item;
            i = 69;
        }
        next = dword_4FC888[i];
    } while ((dword_4FA128[next].group != dword_4FA128[item].group || !sub_1BA410(chr, next, 1)) && first != i);
    return next;
}

/* no other item of its group comes first */
int sub_1BAA70(Chr *chr, int item)
{
    if (chr && chr->index < g_numPlayers) {
        int group = dword_4FA128[item].group;
        int last = (unsigned char)g_players[chr->index].itemOfGroup[group];
        int first = sub_1B6BB0(group);
        if (last != item) {
            if (sub_1BA410(chr, last, 1))
                return 0;
            if (first != item && sub_1BA410(chr, first, 1))
                return 0;
        }
    }
    return 1;
}

/* the next usable item of another group */
int sub_1BAAF0(Chr *chr, int wrap, int a)
{
    int first = itemPlace(chr->unk094);
    int i = first;
    int next;
    do {
        i++;
        if (i >= 70) {
            if (!wrap)
                return chr->unk094;
            i = chr->index < g_numPlayers;
        }
        next = dword_4FC888[i];
    } while ((dword_4FA128[next].group == dword_4FA128[chr->unk094].group || !sub_1BAA70(chr, next) || !sub_1BA410(chr, next, a))
        && first != i);
    return next;
}

/* the one before */
int sub_1BABA0(Chr *chr, int wrap, int a)
{
    int first = itemPlace(chr->unk094);
    int i = first;
    int next;
    do {
        i--;
        if (i < chrIsPlayer(chr)) {
            if (!wrap)
                return chr->unk094;
            i = 69;
        }
        next = dword_4FC888[i];
    } while ((dword_4FA128[next].group == dword_4FA128[chr->unk094].group || !sub_1BAA70(chr, next) || !sub_1BA410(chr, next, a))
        && first != i);
    return next;
}

/* the usable item with the lowest rank */
int sub_1BAC50(Chr *chr)
{
    int best = 0;
    int rank = 100;
    int i;
    for (i = 0; i < 70; i++) {
        if (dword_4FA128[i].unk08 < rank && sub_1BA410(chr, i, 0)) {
            rank = dword_4FA128[i].unk08;
            best = i;
        }
    }
    return best;
}

static __inline int itemNeedsNoAmmo(Chr *chr, int item)
{
    int weapon = dword_4FA128[item].weapons[1];
    if (item == 45) {
        if (projectileCountTargeting(chr))
            return 1;
    } else {
        if (!off_4F9BAC[weapon].ammo && !off_4F9BAC[weapon].ammo2)
            return 1;
    }
    return 0;
}

/* out of ammunition: change to another item */
void sub_1BACA0(Chr *chr)
{
    Player *player = chr->prop->player;
    int item;
    if (player && player->controller < 0)
        return;
    if (itemNeedsNoAmmo(chr, chr->unk094))
        return;
    if (chr->unk094 == 44 && chr->index < g_numPlayers) {
        sub_1BA130(chr, 45);
        sub_142880();
        return;
    }
    if (chr->unk094 == 45)
        sub_1BA130(chr, 44);
    item = sub_1BAAF0(chr, 0, 0);
    if (item == chr->unk094 || item == 1 || item == 56 || item == 57)
        item = sub_1BABA0(chr, 0, 0);
    if (item == chr->unk094)
        item = sub_1BAAF0(chr, 0, 0);
    if (item == chr->unk094 || !item) {
        if (chr->index < g_numPlayers && (g_gameFlags & 0x2000))
            item = 1;
        else
            item = 0;
    }
    sub_1BA130(chr, item);
}

/* rounds of an item, carried and in the clips */
int sub_1BADD0(Chr *chr, int item)
{
    if (item >= 0 && item < 70) {
        int weapon = dword_4FA128[item].weapons[1];
        if (weapon >= 0 && weapon < 66) {
            int ammo = off_4F9BAC[weapon].ammo;
            if (ammo) {
                int count = chr->ammo[ammo];
                if (chr->gun[0].weapon != -1)
                    count += chr->gun[0].ammo[ammo];
                if (chr->gun[1].weapon != -1)
                    count += chr->gun[1].ammo[ammo];
                return count;
            }
        }
    }
    return 0;
}

/* the same for its second type */
int sub_1BAE40(Chr *chr, int item)
{
    if (item >= 0 && item < 70) {
        int weapon = dword_4FA128[item].weapons[1];
        if (weapon >= 0 && weapon < 66) {
            int ammo = off_4F9BAC[weapon].ammo2;
            if (ammo) {
                int count = chr->ammo[ammo];
                if (chr->gun[0].weapon != -1)
                    count += chr->gun[0].ammo[ammo];
                if (chr->gun[1].weapon != -1)
                    count += chr->gun[1].ammo[ammo];
                return count;
            }
        }
    }
    return 0;
}

int sub_1BAEB0(Chr *chr, int item)
{
    return sub_1BAE40(chr, item) + sub_1BADD0(chr, item) != 0;
}

/* a point of a part of the first-person gun on the screen (guess): `point` taken through the part, the camera and the projection */
void sub_1BAEE0(Gun *gun, Vec3 *point, int part, Vec3 *out)
{
    Mtx m, projection, t, view;
    if (sub_1B7CC0(gun)) {
        Prop *prop = gun->model;
        if (prop) {
            out->x = point->x;
            out->y = point->y;
            out->z = point->z;
            sub_1B73F0(&projection);
            matInvertAffine(view.m[0], dword_7B0CC0->mtx20C);
            sub_151790(m.m[0], prop->pos.x, prop->pos.y, prop->pos.z, prop->unk0C0 * 0.017453292f, prop->heading * 0.017453292f, prop->unk0C8 * 0.017453292f);
            matMul(&t, prop->obj->mtx + part * 16, &m);
            matMul(&m, &t, &projection);
            matTransformPoint(&m, out);
            matTransformPoint(&view, out);
        }
    }
}

/* the attachment point (part << 16 | point, -1: the origin) of the first-person gun, seen by the camera */
void sub_1BB030(Gun *gun, int point, Vec3 *out)
{
    Prop *prop = gun->model;
    int part = 0;
    Vec3 v;
    Mtx projection, view;
    if (gun->hand == 2 && gun->weapon != -1 && (off_4F9BAC[gun->weapon].unk0C & 0x4000)) {
        sub_1B7490(&v);
        out->x = v.x;
        out->y = v.y;
        out->z = v.z;
        sub_1B73F0(&projection);
        matTransformPoint(&projection, out);
        matInvertAffine(view.m[0], dword_7B0CC0->mtx20C);
        matTransformPoint(&view, out);
    } else if (prop) {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        if (point != -1) {
            PartPoint *p = PARTPOINT(prop, point);
            part = point >> 16;
            v.x = p->pos.x;
            v.y = p->pos.y;
            v.z = p->pos.z;
        }
        sub_1BAEE0(gun, &v, part, out);
    }
}

/* the attachment point (part << 16 | point, -1: the origin) of the first-person gun, in the space of the gun's prop */
void sub_1BB180(Gun *gun, int point, Vec3 *out)
{
    Mtx m, t;
    if (sub_1B7CC0(gun)) {
        Prop *prop = gun->model;
        if (prop) {
            int part = 0;
            out->x = 0.0f;
            out->y = 0.0f;
            out->z = 0.0f;
            if (point != -1) {
                out->x = PARTPOINT(prop, point)->pos.x;
                out->y = PARTPOINT(prop, point)->pos.y;
                out->z = PARTPOINT(prop, point)->pos.z;
                part = point >> 16;
            }
            sub_151790(m.m[0], prop->pos.x, prop->pos.y, prop->pos.z, prop->unk0C0 * 0.017453292f, prop->heading * 0.017453292f, prop->unk0C8 * 0.017453292f);
            matMul(&t, prop->obj->mtx + part * 16, &m);
            matTransformPoint(&t, out);
        }
    }
}

/* find where the shots of a gun leave it and keep it at the start of the gun; `which` 0 or 1. The first argument is not used */
void sub_1BB2F0(Player *unused, Gun *gun, int which)
{
    WeaponDef *def = &off_4F9BAC[gun->weapon];
    Vec3 pos;
    Mtx m, t;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    if (sub_1B7CC0(gun) || (gun->hand == 2 && gun->weapon != -1 && (off_4F9BAC[gun->weapon].unk0C & 0x4000))) {
        int point = def->unk1E4[which];
        if (point == -1 && which == 1)
            point = def->unk1E4[0];
        sub_1BB030(gun, point, (Vec3 *)gun);
    } else {
        Prop *prop = gun->model;
        if (prop) {
            int point = def->unk214[which];
            if (point != -1) {
                Vec3 *p = (Vec3 *)sub_12E90(prop, point);
                pos.x = p->x;
                pos.y = p->y;
                pos.z = p->z;
            }
            sub_151790(m.m[0], prop->pos.x, prop->pos.y, prop->pos.z, prop->unk0C0 * 0.017453292f, prop->heading * 0.017453292f, prop->unk0C8 * 0.017453292f);
            matMul(&t, &m, dword_7B0CC0->mtx210);
            matTransformPoint4(&t, &pos, (Vec4 *)gun);
        }
    }
}

/* `dir` turned by an angle towards `side` */
static __inline void turnAside(Vec3 *out, Vec3 *dir, Vec3 *side, float angle)
{
    out->x = side->x * angle + dir->x;
    out->y = side->y * angle + dir->y;
    out->z = side->z * angle + dir->z;
}

#define SCALE_VEC(v, by) \
    (v).x = ((v).x * (by)); \
    (v).y = ((v).y * (by)); \
    (v).z = ((v).z * (by));

/* a character without a player shoots at chr->unkB88 with the gun in one hand; returns 0 when it does not. When it and its target are out of
   sight of every player only the damage is worked out */
int sub_1BB5C0(Prop *prop, int hand, int mode, int looped)
{
    Chr *chr = prop->chr;
    HeldGun *held = &chr->gun[0];
    Vec3 dir, way, at;
    WeaponDef *def;
    WeaponMode *m;
    int i;
    if (hand)
        held = &chr->gun[1];
    if (!chr->target || !prop->roomNum || dword_4E7944 < 1 || held->weapon == -1)
        return 0;
    if (!prop->player && !gunFolded35DE60(prop, hand, mode, looped))
        return 0;
    at.x = chr->unkB88.x;
    at.y = chr->unkB88.y;
    at.z = chr->unkB88.z;
    if (chr->flags2C & 0x1000) {
        float spread = mathClamp(lengthSquared(chr->prop->pos.x - at.x, chr->prop->pos.y - at.y, chr->prop->pos.z - at.z) * 0.05f, 0.2f, 1.0f);
        Vec3 to;
        at.y += ((syncRand() * 2.3283064e-10f) * 0.8f - 0.4f) * spread;
        to.x = at.x - chr->prop->pos.x;
        to.y = at.y - chr->prop->pos.y;
        to.z = at.z - chr->prop->pos.z;
        CROSS_UP(&way, &to);
        normalise(&way);
        if (!(int)((syncRand() * 2.3283064e-10f) + 0.5f)) {
            float amount = (syncRand() * 2.3283064e-10f) * 0.3f + spread * 0.5f;
            SCALE_VEC(way, amount)
        } else {
            float amount = -((syncRand() * 2.3283064e-10f) * 0.3f + spread * 0.5f);
            SCALE_VEC(way, amount)
        }
        at.x = way.x + at.x;
        at.y = way.y + at.y;
        at.z = way.z + at.z;
    }
    if (chr->target->kind == 8 && chr->prop && chr->index >= g_numPlayers && ((chr->prop->flags & 0x100) || !(chr->prop->room & 0xFFFF)) && chr->target && chr->target->chr && chr->target->chr->index >= g_numPlayers
        && ((chr->target->flags & 0x100) || !(chr->target->room & 0xFFFF))) {
        m = (WeaponMode *)sub_1B5660(&off_4F9BAC[held->weapon], mode);
        if (byte_7DE455 != 10) {
            Damage damage;
            sub_B91F0(&damage);
            damage.target = chr->target;
            damage.weapon = prop;
            damage.attacker = prop;
            damage.unk14 = m->unk04;
            damage.type = damage.unk14;
            if ((m->unk60 == -1 || m->unk60 == 21) && (damageTypeGetFlags(damage.type) & 0x802))
                damage.unk24 = 0;
            else
                damage.unk24 = m->unk60;
            damage.position = &at;
            for (i = 0; i < m->unk08; i++) {
                statAdd(8, chr->index, 1.0f);
                if (sub_2B8EA0(prop, m->unk04)) {
                    sub_BD0F0(&damage);
                    if (!sub_DC250(m->unk04) || !(int)((syncRand() * 2.3283064e-10f) * 3.0f + 0.5f))
                        statAdd(9, chr->index, 1.0f);
                }
            }
        }
        held->unkF0 = 0;
        held->unkF4 = 0;
        return 1;
    }
    def = &off_4F9BAC[held->weapon];
    m = (WeaponMode *)sub_1B5660(def, mode);
    held->unkF0 = 0;
    held->unkF4 = 0;
    held->heat += tickSeconds();
    dir.x = chr->unkB7C.x;
    dir.y = chr->unkB7C.y;
    dir.z = chr->unkB7C.z;
    way.x = at.x - held->muzzle.x;
    way.y = at.y - held->muzzle.y;
    way.z = at.z - held->muzzle.z;
    normalise(&way);
    if (damageTypeGetFlags(m->unk04) & 0x200) {
        float across;
        dir.x = chr->target->pos.x - prop->pos.x;
        dir.y = chr->target->pos.y - (dword_53A3C8[chr->type48].unk1C * 0.8f + prop->pos.y);
        dir.z = chr->target->pos.z - prop->pos.z;
        across = (float)sqrt(dir.x * dir.x + dir.z * dir.z);
        dir.y = (across * 0.5773f + dir.y) / (1.0f - (dir.y * 0.5773f) / across) + dir.y;
        normalise(&dir);
        way.x = dir.x;
        way.y = dir.y;
        way.z = dir.z;
        held->muzzle.x += dir.x * 0.1f;
        held->muzzle.y += dir.y * 0.1f;
        held->muzzle.z += dir.z * 0.1f;
    }
    /* a block of its own: the place of pos on the stack shows that it begins behind the arm above and in front of `target`; which of the other locals belong to it is a guess */
    {
        Vec3 shot, flatWay, flatDir, pos;
        Prop *target;
        int ammo, rounds;
        unsigned int clip;
        float dist;

        ammo = def->ammo;
        clip = def->clipSize;
        if (looped == 1)
            rounds = m->rounds2;
        else
            rounds = m->rounds;
        {
            float az = prop->pos.z - chr->target->pos.z, ay = prop->pos.y - chr->target->pos.y, ax = prop->pos.x - chr->target->pos.x;
            dist = ax * ax + (ay * ay) + (az * az);
        }
        flatDir.x = dir.x;
        flatDir.y = 0.0f;
        flatDir.z = dir.z;
        flatWay.x = way.x;
        flatWay.y = 0.0f;
        flatWay.z = way.z;
        normalise(&flatDir);
        normalise(&flatWay);
        target = chr->target;
        if (target == prop && sub_17510(chr, 0x80000)) {
            chr->unkB7C.x = dir.x;
            chr->unkB7C.y = dir.y;
            chr->unkB7C.z = dir.z;
        } else if (chr->flags2C & 0x400) {
            if (target && flatWay.x * flatDir.x + flatWay.y * flatDir.y + flatWay.z * flatDir.z > 0.965f) {
                chr->unkB7C.x = way.x;
                chr->unkB7C.y = way.y;
                chr->unkB7C.z = way.z;
            } else {
                chr->unkB7C.x = dir.x;
                chr->unkB7C.y = dir.y;
                chr->unkB7C.z = dir.z;
            }
        } else if (flatWay.x * flatDir.x + flatWay.y * flatDir.y + flatWay.z * flatDir.z > 0.965f || dist < 6.25f) {
            chr->unkB7C.x = way.x;
            chr->unkB7C.y = way.y;
            chr->unkB7C.z = way.z;
        } else if (damageTypeGetFlags(m->unk04) & 0xE00) {
            chr->unkB7C.x = dir.x;
            chr->unkB7C.y = dir.y;
            chr->unkB7C.z = dir.z;
        } else {
            if (!sub_174E0(chr, 1))
                return 0;
            chr->unkB7C.x = dir.x;
            chr->unkB7C.y = dir.y;
            chr->unkB7C.z = dir.z;
        }
        dir.x = chr->unkB7C.x;
        dir.y = chr->unkB7C.y;
        dir.z = chr->unkB7C.z;
        if (mode == 1 && def->ammo2 && def->ammo2 != def->ammo) {
            ammo = def->ammo2;
            clip = def->clipSize2;
        }
        if (byte_7DE455 != 10 || (clip != 0 && clip != 1))
            sub_1B6790(chr, held, ammo, rounds, clip);
        for (i = 0; i < m->unk08; i++) {
            if (chr->flags2C & 0x20000000) {
                shot.x = dir.x;
                shot.y = dir.y;
                shot.z = dir.z;
            } else {
                if (chr->unk9FC != 0.0f) {
                    Vec3 side;
                    if (chr->unkAF4 > 1600.0f && dword_4ECA78[chr->gun[1].weapon].kind == 1 && absFloat(chr->unk9FC) < 0.01f && chr->unkAF4 < 40000.0f
                        && byte_7DE455 != 10 && byte_7DE457) {
                        CROSS_UP(&side, &dir);
                        normalise(&side);
                        shot.x = dir.x;
                        shot.y = dir.y;
                        shot.z = dir.z;
                    } else {
                        CROSS_UP(&side, &dir);
                        normalise(&side);
                        turnAside(&shot, &dir, &side, chr->unk9FC);
                    }
                } else {
                    shot.x = dir.x;
                    shot.y = dir.y;
                    shot.z = dir.z;
                }
                shot.x += (syncRand() * 2.3283064e-10f) * m->unk20 - m->unk20 * 0.5f;
                shot.y += (syncRand() * 2.3283064e-10f) * m->unk20 - m->unk20 * 0.5f;
                shot.z += (syncRand() * 2.3283064e-10f) * m->unk20 - m->unk20 * 0.5f;
            }
            normalise(&shot);
            if (sub_DC250(weaponMode(def, mode)->unk04)) {
                Vec3 ahead;

                ahead.x = shot.x * 4.0f;
                ahead.y = shot.y * 4.0f;
                ahead.z = shot.z * 4.0f;
                if (sub_88C60(prop->roomNum, &held->muzzle, &ahead, 0, 0, 0, 0, 0x2000058, 1, 0))
                    return 0;
            }
            sub_1B7680(prop, held, 0, mode, &held->muzzle, &held->muzzle, &held->muzzle, &shot, &shot, &shot, 2, chr, 0);
        }
        sub_1B8530(held, &pos, 1);
        sub_1B6FF0(held, mode, &pos, looped);
    }
    statAdd(8, chr->index, (float)m->unk08);
    if (chrFadeAlpha(&chr->fx) != 1.0f && held->weapon != 10)
        return 1;
    if (m->unk68 != -1)
        sub_DFEC0(0, m->unk68, m->unk6C, -1, &held->muzzle, &dir, -1);
    if (m->emitters2) {
        for (i = 0; m->emitters2[i] >= 0; i++)
            emitterRestart(propEmitter(held->prop, m->emitters2[i]));
    }
    return 1;
}

/* the trigger is let go: the animation that ends a burst */
static void sub_1BB480(Gun *gun)
{
    WeaponDef *def = &off_4F9BAC[gun->weapon];
    if (gunHasAnim(gun, 6) && (gun->anim == 3 || gun->anim == 5))
        sub_1B9DC0(gun, 6, def->unk200);
    else
        sub_1B9DC0(gun, sub_1B9F90(gun), 0.0f);
    gun->unkB8 = 1;
}

/* a character throws a grenade (guess: the weapon whose model has flag 0x400) along `dir`; slower when the target is near. hand 1: the left one.
   Every item but the last is looked at (69 of 70), as in the original. */
void sub_1BC650(Prop *prop, Vec3 *dir, Prop *target, int hand)
{
    Chr *chr = prop->chr;
    WeaponDef *def = 0;
    HeldGun held;
    Mtx t, m;
    if (byte_7DE455 == 10) {
        held.weapon = 22;
    } else {
        int i;
        held.weapon = -1;
        for (i = 0; i < 69; i++) {
            if (chr->unk54C[i] && dword_4FA128[i].weapons[1] != -1) {
                def = &off_4F9BAC[dword_4FA128[i].weapons[1]];
                if ((damageTypeGetFlags(def->mode[0].unk04) & 0x400) && chr->ammo[def->ammo] > 0) {
                    held.weapon = dword_4FA128[i].weapons[1];
                    break;
                }
            }
        }
        if (held.weapon == -1 || !def)
            return;
        chr->ammo[def->ammo]--;
        if (chr->ammo[def->ammo] < 0)
            chr->ammo[def->ammo] = 0;
    }
    if (!(prop->flags & 0x100) && (prop->room & 0xFFFF)) {
        float dx, dy, dz, speed;
        sub_1534E0(&t, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
        if (hand == 1)
            matMul(&m, prop->obj->mtx + prop->obj->bones->hand[1] * 16, &t);
        else
            matMul(&m, prop->obj->mtx + prop->obj->bones->hand[0] * 16, &t);
        held.muzzle.x = m.m[3][0];
        held.muzzle.y = m.m[3][1];
        held.muzzle.z = m.m[3][2];

        dx = target->pos.x - m.m[3][0];
        dy = target->pos.y - m.m[3][1];
        dz = target->pos.z - m.m[3][2];
        speed = ((float)sqrt((dx * dx) + (dy * dy) + (dz * dz)) - 6.5f) * 0.016129032f + 0.2f;
        dir->x *= speed;
        dir->y *= speed;
        dir->z *= speed;
        sub_1B7680(prop, &held, 0, 0, &held.muzzle, &held.muzzle, &held.muzzle, dir, dir, dir, 2, chr, 0);
    }
}

/* each tick for a held gun: the times since its shots, and its emitters off */
static void sub_1BC890(HeldGun *held)
{
    Chr *chr;
    int anim;
    weaponEvent(held->weapon, 21, 0, held, 0);
    chr = held->chr;
    anim = -1;
    if (chr && chr->unk094) {
        Prop *prop = chr->prop;
        int weapon = dword_4FA128[chr->unk094].weapons[1];
        if (weapon >= 0 && weapon < 66)
            anim = sub_1B7E80(weapon);
        if (!modelIsPlaying(prop, anim)) {
            held->unkF0 += dword_4E7944;
            held->unkF4 += dword_4E7944;
        }
    }
    if (held->weapon != -1) {
        WeaponDef *def = &off_4F9BAC[held->weapon];
        WeaponMode *mode = weaponMode(def, 0);
        if (mode->flags & 0x400) {
            Prop *prop = held->prop;
            if (prop) {
                int i;
                for (i = 0; i < prop->numEmitters; i++)
                    emitterDisable(propEmitter(prop, i));
            }
        }
    }
}

/* a gun is being loaded */
static void sub_1BC990(Gun *gun, HeldGun *held)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    Prop *model = gun->model;
    if (!sub_1B5880(gun)) {
        if (!model) {
            int weapon;
            int ammo = held->weapon == -1 ? 0 : off_4F9BAC[held->weapon].ammo;
            if (!netIsActive())
                return;
            if (!held->ammo[ammo] && held->weapon != 15 && held->weapon != 4 && held->weapon != 22)
                return;
            weapon = held->weapon;
            if (weapon == 15 || weapon == 4 || weapon == 22) {
                WeaponMode *mode = weaponMode(&off_4F9BAC[weapon], 0);
                if (held->unkF0 >= (int)(dword_4E8CEC * mode->interval))
                    sub_1B7BC0(chr, gun, held, 0);
                else if (weapon == 15 || weapon == 4)
                    return;
            }
        } else if (sub_1B7CC0(gun)) {
            WeaponDef *def = &off_4F9BAC[held->weapon];
            if (gun->anim == 35) {
                if (gun->nextAnim == 35)
                    sub_1B9E90(gun, 9);
                return;
            } else if (gun->anim == 9) {
                if (def->unk204 >= 0.0f && gun->unkF0 > def->unk204 && !gun->unkB4) {
                    sub_1B7BC0(chr, gun, held, 0);
                    gun->unkB4++;
                }
                if (def->unk208 >= 0.0f && gun->unkF0 > def->unk208 && gun->unkB4 < 2) {
                    sub_1B7BC0(chr, gun, held, 0);
                    gun->unkB4++;
                }
                if (gun->nextAnim != 9)
                    return;
                if (!gun->unkB4) {
                    sub_1B7BC0(chr, gun, held, 0);
                    if (sub_1B6E20(chr, held)) {
                        sub_1B9E90(gun, 9);
                        return;
                    }
                }
                if (gunHasAnim(gun, 36))
                    sub_1B9E90(gun, 36);
                else
                    sub_1B9E90(gun, sub_1B9F90(gun));
            } else {
                if (gun->nextAnim || sub_1B7580(gun, def) || gun->anim == 6) {
                    if (gunHasAnim(gun, 35))
                        sub_1B9E90(gun, 35);
                    else if (gunHasAnim(gun, 9))
                        sub_1B9E90(gun, 9);
                }
                return;
            }
        } else {
            sub_1B7BC0(chr, gun, held, 0);
        }
    } else {
        sub_1B7BC0(chr, gun, held, 0);
    }
    gunSetState(gun, 1);
}

/* a blow with the gun: hits the first character in reach at the middle of the animation.
   NONMATCHING: two registers exchanged from the first instructions on, 3 instructions without registers. Differential test: INCOMPLETE (seeds 1, 77, 5303: 7% of the code run);
   on 600 made-up valid records the same, 100% of the code run */
static void sub_1BD020(Gun *gun)
{
    Prop *prop = dword_7B0C7C->prop;
    WeaponDef *def = &off_4F9BAC[gun->weapon];
    if (dword_4E7944 <= 0)
        return;
    if (gun->nextAnim == 21 || gun->nextAnim == 22) {
        if (gun->mode == 1 && (def->unk0C & 0x1800) && gunHasAnim(gun, 24))
            sub_1B9E90(gun, 24);
        else if (gunHasAnim(gun, 23))
            sub_1B9E90(gun, 23);
        else
            sub_1B9DC0(gun, sub_1B9F90(gun), 0.0f);
    } else if (!(def->unk168 > gun->unkF0) && !(gun->unkF0 > def->unk16C)) {
        float part = (gun->unkF0 - def->unk168) / (def->unk16C - def->unk168);
        float reach;
        part = part > 0.5f ? (1.0f - part) * 2.0f : part * 2.0f;
        reach = (part * 0.7f + 0.3f) * 2.0f;
        if (!(gun->flags & 1)) {
            int hit = 0;
            int i;
            for (i = 0; i < dword_74C37C; i++) {
                Chr *chr = dword_7A3580[i];
                if (chr->index != dword_7B0C7C->num && chr->prop->health > 0.0f && !sub_278040(chr)
                    && sub_1B81B0(gun, dword_7A3580[i]->prop, reach, prop, &dword_7A3580[i]->neckPos)) {
                    hit = 1;
                    break;
                }
            }
            if (byte_7DE455 == 3 && dword_79094C == 29 && !hit) {
                Prop *target = sub_227980(4, 133, 0);
                if (target)
                    sub_1B81B0(gun, target, reach, prop, &target->pos);
            }
        }
    }
}

static int sub_1BD390(Gun *gun)
{
    if (gun->mode == 1 && sub_1B9EB0(gun, 41))
        return 41;
    return 39;
}

static int sub_1BD440(Gun *gun)
{
    if (gun->mode == 1 && sub_1B9EB0(gun, 42))
        return 42;
    return 40;
}

/* the third gun (thrown with the free hand, guess) starts: animations of all three */
static void sub_1BD4F0(void)
{
    float blend = 0.0f;
    Gun *gun0 = &dword_7B0C7C->gun[0];
    Gun *gun1 = &dword_7B0C7C->gun[1];
    Gun *gun2 = &dword_7B0C7C->gun[2];
    WeaponDef *def = &off_4F9BAC[gun1->weapon];
    int anim = sub_1BD390(gun1);
    if (gun1->anim == 35 || gun1->anim == 9 || gun1->anim == 36)
        blend = def->unk1FC;
    sub_1B9DC0(gun0, anim, blend);
    sub_1B9DC0(gun1, anim, blend);
    sub_1B9DC0(gun2, 39, blend);
}

/* change the mode of the gun */
static void sub_1BD600(Gun *gun)
{
    WeaponDef *def = &off_4F9BAC[gun->weapon];
    if (sub_1B7CC0(gun) && (!(def->unk0C & 0x8000) || sub_1B7580(gun, def))) {
        if (gun->mode == 0) {
            if (gunHasAnim(gun, 25))
                sub_1B9E90(gun, 25);
            sub_1B9B80(gun, 0, 1);
        } else if (gun->mode == 1) {
            if (gunHasAnim(gun, 26))
                sub_1B9E90(gun, 26);
            sub_1B9B80(gun, 0, 0);
        }
    }
}

/* begin to raise a gun, at a part of the animation */
static void sub_1BD820(HeldGun *held, int hand, Gun *gun, Chr *chr, float at)
{
    int sound = hand ? 3342 : -1;
    gunSetState(gun, 6);
    if (!weaponEvent(gun->weapon, 4, gun, held, (int)&sound) && sound != -1)
        sub_1B8690(sound, held, 0);
    if (sub_1B7CC0(gun)) {
        if (gun->mode == 1 && gunHasAnim(gun, 33))
            sub_1B9E90(gun, 33);
        else if (!chr->unk592[chr->unk098] && gunHasAnim(gun, 18) && byte_7DE455 == 10)
            sub_1B9E90(gun, 18);
        else
            sub_1B9E90(gun, 19);
        gunSetPart(gun, at);
    }
    chr->unk592[chr->unk098] = 1;
}

/* begin to lower a gun */
static void sub_1BDAF0(Gun *gun, HeldGun *held)
{
    WeaponDef *def = &off_4F9BAC[held->weapon];
    unsigned int state = dword_7B0C7C->state;
    if (sub_1B7CC0(gun) && !sub_1B5880(gun)) {
        float at = gun->unkF0;
        int anim = 20;
        if (gun->mode == 1 && gunHasAnim(gun, 34))
            anim = 34;
        if (gun->anim != anim) {
            float blend = 0.0f;
            if (gun->anim == 35 || gun->anim == 9 || gun->anim == 36)
                blend = def->unk1FC;
            sub_1B9DC0(gun, anim, blend);
        }
        if (gun->state == 6) {
            sub_1B9DC0(gun, anim, 0.0f);
            sub_1B62D0(gun, 1.0f - at);
        }
    }
    if (gun->unkC8 != -1) {
        sub_183040(gun->unkC8);
        gun->unkC8 = -1;
    }
    weaponEvent(gun->weapon, 5, gun, held, 0);
    if (sub_1B5880(gun))
        gunSetState(gun, 3);
    else
        gunSetState(gun, 2);
    held->heat = 0.0f;
    if (state != 32 && state != 64 && state != 128) {
        sub_259DF0();
        dword_7B0C7C->flags &= ~0x100;
        sub_1B7D70(dword_7B0C7C, gun);
    }
}

/* a hit on the shield that a character holds: it takes the damage while it has any strength left */
void sub_1BDD20(Damage *hit)
{
    HeldGun *held = hit->target->data;
    Chr *chr = held->chr;
    hit->target = chr->prop;
    hit->unk40 |= 8;
    if ((held->prop->obj->shownParts & 2) && chr->shield > 0.0f) {
        chr->shield -= hit->amount * 0.12f;
        hit->amount = 0.0f;
        if (chr->shield <= 0.0f) {
            hit->amount = 0.0f - chr->shield;
            chr->shield = 0.0f;
            if (chr->unk094 == 33) {
                sub_1BA130(chr, sub_1BA8F0(chr, 33, 1));
                sub_142880();
            }
        }
        held->charge = MAX(0.0f, chr->shield);
        weaponEvent(held->weapon, 22, 0, held, 1);
    }
    if (hit->amount > 0.0f)
        sub_BB6C0(hit);
}

/* the shield (weapon 17, item 33): wears off while it is up, recovers five seconds after */
void sub_1BDE40(Chr *chr)
{
    if (chr->gun[1].weapon == 17 && (chr->gun[1].prop->obj->shownParts & 2) && chr->shield >= 0.0f) {
        chr->shieldDelay = 5.0f;
        chr->shield -= tickSeconds() * 0.045f;
        if (chr->shield <= 0.0f) {
            chr->shield = 0.0f;
            if (chr->unk094 == 33) {
                sub_1BA130(chr, sub_1BA8F0(chr, 33, 1));
                sub_142880();
            }
        }
    } else {
        if (chr->shieldDelay > 0.0f) {
            chr->shieldDelay -= tickSeconds();
            if (chr->shieldDelay < 0.0f)
                chr->shieldDelay = 0.0f;
        }
        if (chr->shieldDelay == 0.0f && chr->shield < 1.0f) {
            chr->shield += tickSeconds() * 0.5f;
            if (chr->shield > 1.0f)
                chr->shield = 1.0f;
        }
    }
    if (chr->gun[1].weapon == 17)
        chr->gun[1].charge = MAX(0.0f, chr->shield);
}

/* make the models of a gun: in first person, a shield for weapon 17, and the one in the hand of the character. */
static void sub_1BDFD0(Gun *gun, HeldGun *held, int hand)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    WeaponDef *def = &off_4F9BAC[held->weapon];
    int i;

    if (held->prop) {
        propFree(held->prop);
        held->prop = 0;
    }
    if (hand == 0 && chr->gun[1].weapon != dword_4FA128[chr->unk094].weapons[1])
        return;
    if (hand != 1 && chr->unk080) {
        gunSetState(gun, 0);
    } else {
        Vec3 rot, pos, pos2;

        gun->model = 0;
        gun->unk58 = 0;
        held->prop = 0;
        gun->mode = dword_4FA128[chr->unk094].mode;
        pos.x = 0.0f;
        pos.y = -100.0f;
        pos.z = 0.0f;
        pos2.x = -8.6f;
        pos2.y = 1.0f;
        pos2.z = -9.3f;
        rot.x = 0.0f;
        rot.y = 0.0f;
        rot.z = 0.0f;
        if ((def->unk0C & 0x1000) && !sub_1B6C90(chr, held, 1, 0))
            gun->mode = 0;
        if (dword_7B0C7C->controller >= 0 && (def->unk00 != -1 || def->unk04[0] != -1)) {
            gun->model = propCreate(sub_1B7CC0(gun) ? def->unk00 : def->unk04[0], &pos, &rot, 0, 0);
            ownerDisableEmitters(gun->model);
            gun->model->data = gun;
            gun->model->unk032 = 2;
            gun->model->unk031 = 1;
            if (dword_7B0C7C->controller >= 0)
                gun->model->roomNum = dword_7B0C7C->controller + 202;
            else
                gun->model->roomNum = 206;
            gun->model->flags |= 0x40000000;
            gun->anim = 0;
            gun->nextAnim = 0;
            gun->animTime = 0.0f;
            gun->unk40 = dword_4FA128[chr->unk094].weapons[0] != -1 && !chr->unk080;
            if (sub_1B5880(gun))
                gun->model->flags &= ~1;
            if (sub_1B7CC0(gun)) {
                int anim = 19;
                WeaponAnim *a;
                if (gun->mode == 1 && gunHasAnim(gun, 33))
                    anim = 33;
                a = sub_1B9EB0(gun, anim);
                if (a) {
                    if (!sub_1B5880(gun))
                        sub_1BA020(gun, a->unk04, a->unk06, 0.0f, 0.0f);
                    sub_A5CE0(gun->model, 2, sub_5CEF0);
                }
                gun->anim = 0;
                sub_1B9DC0(gun, anim, 0.0f);
                gun->model->obj->slot[0].unk34 = 1.0f;
                dword_7B0C7C->unkE84->obj->slot[0].unk34 = 1.0f;
                ARMS_SLOT(dword_7B0C7C, 0)->unk34 = 1.0f;
            }
            if (gun->weapon == 17) {
                gun->unk58 = propCreate(1777, &pos, &rot, 0, 0);
                gun->unk58->data = gun;
                gun->unk58->unk032 = 2;
                gun->unk58->unk031 = 1;
                if (dword_7B0C7C->controller >= 0)
                    gun->unk58->roomNum = dword_7B0C7C->controller + 202;
                else
                    gun->unk58->roomNum = 206;
                gun->unk58->flags |= 0x40000000;
                if (!gun->mode)
                    gun->unk58->flags &= ~1;
                sub_966E0(gun->unk58->obj, 1, 0.0f);
                sub_A5CE0(gun->unk58, 2, sub_1B8B00);
            }
        } else {
            gun->anim = 0;
            gun->nextAnim = 0;
            gun->animTime = 0.0f;
            gun->unk40 = dword_4FA128[chr->unk094].weapons[0] != -1 && !chr->unk080;
            if (sub_1B7CC0(gun)) {
                int anim = 19;
                if (gun->mode == 1 && gunHasAnim(gun, 33))
                    anim = 33;
                gun->anim = 0;
                sub_1B9DC0(gun, anim, 0.0f);
                dword_7B0C7C->unkE84->obj->slot[0].unk34 = 1.0f;
                ARMS_SLOT(dword_7B0C7C, 0)->unk34 = 1.0f;
            }
        }
        if (def->unk04[1] != -1 && !sub_1B5880(gun)) {
            held->prop = propCreate(def->unk04[1], &pos2, &rot, 0, 0);
            ownerDisableEmitters(held->prop);
            held->prop->data = held;
            S32(held->prop, 0x8C) = held->weapon;
            held->prop->flags &= ~0x60;
            sub_A2C00(held->prop, dword_7B0C7C->prop->obj, !hand ? dword_7B0C7C->prop->obj->bones->hand[0] : dword_7B0C7C->prop->obj->bones->hand[1], -1, (hand ? 1 : 2) | 4);
            held->prop->unk248.x = dword_7B0C7C->prop->pos.x;
            held->prop->unk248.y = dword_7B0C7C->prop->pos.y;
            held->prop->unk248.z = dword_7B0C7C->prop->pos.z;
            if (held->weapon == 17) {
                if (gun->mode == 1) {
                    held->prop->obj->shownParts |= 2;
                    held->prop->flags |= 0x60;
                }
                held->prop->flags |= 0x10;
                sub_9E720(held->prop, sub_1BDD20);
                held->charge = chr->shield;
            }
        }
        if (sub_1B5880(gun))
            gunSetState(gun, 1);
        else
            gunSetState(gun, 5);
        dword_7B0C7C->unkFB4 = 0.0f;
        gun->unk74 = 0.0f;
        gun->unk78 = 0.0f;
        gun->unk7C = 0.0f;
        gun->unk6C = 0.0f;
        if (gun->model) {
            gun->model->unk0C0 = 0.0f;
            gun->model->heading = 0.0f;
            gun->model->unk0C8 = 0.0f;
        }
        gun->unk80 = 0.0f;
        gun->unk84 = 0.0f;
        gun->unk88 = 0.0f;
        gun->unk8C = 0.0f;
        gun->unk9C = 0.0f;
        gun->unkA0 = 0.0f;
        gun->unkAC = 1;
        gun->shake = 0.0f;
        held->heat = 0.0f;
        held->charge = 0.0f;
        held->unk10C = 0;
        if (gun->model) {
            if (!weaponEvent(gun->weapon, 3, gun, held, 0))
                sub_A5CE0(gun->model, 8, 0);
        }
        for (i = 0; i < 44; i++)
            held->ammo[i] = 0;
        sub_1B7BC0(chr, gun, held, 1);
        gun->flags |= 0x20;
        if (hand == 1)
            sub_1B7D70(dword_7B0C7C, gun);
        sub_5C1C0(dword_7B0C7C->prop->obj, 1, 0.1f);
    }
}

/* weapon 27 sets off what flies at the character, with a sound */
void sub_1BE7D0(Chr *chr)
{
    if (sub_F48B0(chr)) {
        Vec3 pos;
        sub_45CF0(chr, &pos);
        soundAt(3395, dword_7E71F0, &pos);
    }
    if (chr->ammo[25] <= 0)
        sub_1BACA0(chr);
}

/* where the shots of a gun leave it, and which way. A guess: that this is a function of its own; written in the caller, `turn` and `place` are exchanged on the stack.
   __forceinline because __inline leaves a call */
static __forceinline void gunAim(Prop *prop, Chr *chr, HeldGun *held)
{
    WeaponDef *def;
    Prop *model;
    float at[16], place[16];

    model = held->prop;
    def = &off_4F9BAC[held->weapon];
    if (sub_D6EC0(chr->type48) && !sub_65250()) {
        held->muzzle.x = prop->pos.x;
        held->muzzle.y = prop->pos.y;
        held->muzzle.z = prop->pos.z;
        held->muzzle.y += 1.0f;
        sub_153C60(&chr->unkB7C, 0.0f, prop->heading);
    } else if (held->weapon == 61) {
        if (chr->prop && chr->index >= g_numPlayers && ((chr->prop->flags & 0x100) || !(chr->prop->room & 0xFFFF))) {
            held->muzzle.x = prop->pos.x;
            held->muzzle.y = prop->pos.y;
            held->muzzle.z = prop->pos.z;
            held->muzzle.y += 1.8f;
        } else {
            Mtx turn;

            sub_153440(&turn, prop->heading * 0.017453292f);
            held->muzzle.x = PARTPOINT(prop, 11 << 16)->pos.x;
            held->muzzle.y = PARTPOINT(prop, 11 << 16)->pos.y;
            held->muzzle.z = PARTPOINT(prop, 11 << 16)->pos.z;
            matTransformPoint(boneMatrix(prop->obj, prop->obj->bones->hand[1]), &held->muzzle);
            matTransformPoint(&turn, &held->muzzle);
            held->muzzle.y -= 0.075f;
            held->muzzle.x = prop->pos.x + held->muzzle.x;
            held->muzzle.y = prop->pos.y + held->muzzle.y;
            held->muzzle.z = prop->pos.z + held->muzzle.z;
        }
        sub_153C60(&chr->unkB7C, 0.0f, prop->heading);
    } else if (held->weapon == 56) {
        if (chr->prop && chr->index >= g_numPlayers && ((chr->prop->flags & 0x100) || !(chr->prop->room & 0xFFFF))) {
            held->muzzle.x = prop->pos.x;
            held->muzzle.y = prop->pos.y;
            held->muzzle.z = prop->pos.z;
            held->muzzle.y += 1.8f;
        } else {
            Mtx turn;

            sub_153440(&turn, prop->heading * 0.017453292f);
            held->muzzle.x = PARTPOINT(prop, 11 << 16 | 3)->pos.x;
            held->muzzle.y = PARTPOINT(prop, 11 << 16 | 3)->pos.y;
            held->muzzle.z = PARTPOINT(prop, 11 << 16 | 3)->pos.z;
            matTransformPoint(boneMatrix(prop->obj, prop->obj->bones->hand[1]), &held->muzzle);
            matTransformPoint(&turn, &held->muzzle);
            held->muzzle.x = prop->pos.x + held->muzzle.x;
            held->muzzle.y = prop->pos.y + held->muzzle.y;
            held->muzzle.z = prop->pos.z + held->muzzle.z;
        }
        sub_153C60(&chr->unkB7C, 0.0f, prop->heading);
    } else if (model) {
        if ((model->flags & 0x100) || !(model->room & 0xFFFF) || !model->obj->mtx) {
            Prop *target;
            float square;
            held->muzzle.x = chr->shotPos.x;
            held->muzzle.y = chr->shotPos.y;
            held->muzzle.z = chr->shotPos.z;
            target = chr->target;
            if (target) {
                chr->unkB7C.x = target->pos.x - prop->pos.x;
                if (target->kind == 8)
                    chr->unkB7C.y = target->pos.y - (dword_53A3C8[chr->type48].unk1C * 0.8f + prop->pos.y);
                else
                    chr->unkB7C.y = target->pos.y - prop->pos.y;
                chr->unkB7C.z = target->pos.z - prop->pos.z;
                square = chr->unkB7C.x * chr->unkB7C.x + chr->unkB7C.y * chr->unkB7C.y + chr->unkB7C.z * chr->unkB7C.z;
                if (square > 0.0000001f) {
                    float inv = divSqrt(1.0f, square);
                    chr->unkB7C.x *= inv;
                    chr->unkB7C.y *= inv;
                    chr->unkB7C.z *= inv;
                }
            }
        } else {
            sub_1534E0(place, model->pos.x, model->pos.y, model->pos.z, model->heading * 0.017453292f);
            matMul(at, model->obj->mtx, place);
            if (def->points[0] != -1) {
                Vec3 *point = (Vec3 *)sub_12E90(held->prop, def->points[0]);
                sub_153550(place, point->x, point->y, point->z);
                sub_153650(at, place);
            }
            held->muzzle.x = at[12];
            held->muzzle.y = at[13];
            held->muzzle.z = at[14];
            chr->unkB7C.x = at[8];
            chr->unkB7C.y = at[9];
            chr->unkB7C.z = at[10];
            NORMALISE(chr->unkB7C);
        }
    }
}

/* the gun in a hand of a character, each tick: where its shots leave it and which way, and another model when the item has changed */
/* NONMATCHING: 2 of 478 instructions, one byte short: at 0x1BEE35 the original loads chr->unkB7C.x and multiplies by inv, ours copies inv and multiplies by the field.
   Differential test, seeds 1, 77 and 5303: INCOMPLETE (15, 10 and 10 conclusive runs, 45 to 50% executed).
   1,000 own runs on made-up valid
   records are the same, every instruction executed; 157 of 162 planted mistakes seen */
void sub_1BE870(Prop *prop, int hand)
{
    Chr *chr = prop->chr;
    HeldGun *held = &chr->gun[0];
    ItemInfo *item = &dword_4FA128[chr->unk094];
    int weapon;
    if (hand)
        held = &chr->gun[1];
    weapon = item->weapons[hand];
    held->chr = chr;
    if (!chr->unkBAC && held->heat > 0.0f) {
        if (held->unkF0 <= 5) {
            held->heat = 0.0f;
        } else {
            held->heat -= tickSeconds() * 0.1f;
            if (held->heat < 0.0f)
                held->heat = 0.0f;
            if (held->heat > 1.0f)
                held->heat = 1.0f;
        }
    }
    gunAim(prop, chr, held);
    sub_1BC890(held);
    if (chr->unk080 && (!hand || (g_gameFlags & 0x1000)))
        weapon = -1;
    if (held->weapon != weapon) {
        if (held->prop) {
            propFree(held->prop);
            held->prop = 0;
        }
        sub_1B9760(chr, held);
        held->weapon = weapon;
        chr->unkBAC = 0;
        if (held->weapon != -1 && held->weapon != 41 && held->weapon != 56 && held->weapon != 61) {
            WeaponDef *made = &off_4F9BAC[held->weapon];
            Vec3 rot = { 0.0f, 0.0f, 0.0f };
            held->prop = propCreate(made->unk04[1], &prop->pos, &rot, 0, 0);
            ownerDisableEmitters(held->prop);
            held->prop->data = held;
            S32(held->prop, 0x8C) = held->weapon;
            held->prop->flags &= ~0x60;
            sub_A2C00(held->prop, prop->obj, hand == 0 ? prop->obj->bones->hand[0] : prop->obj->bones->hand[1], -1, (hand == 0) + 1);
            held->prop->unk248.x = chr->prop->pos.x;
            held->prop->unk248.y = chr->prop->pos.y;
            held->prop->unk248.z = chr->prop->pos.z;
            sub_1B6EC0(chr, held, 0, 0);
        }
    }
}

/* a character without a player loads its guns; 1 if there were rounds to load */
int sub_1BF000(Chr *chr)
{
    if (chr->unk094) {
    int count = 0;
    if (byte_7DE455 == 10) {
        int weapon = dword_4FA128[chr->unk094].weapons[1];
        if (weapon >= 0 && weapon < 66) {
            WeaponDef *def = &off_4F9BAC[weapon];
            sub_1BA220(chr, def->ammo, def->storyRounds);
            sub_1BA220(chr, def->ammo2, def->storyRounds2);
        }
    }
    if (chr->gun[1].weapon != -1)
        count = sub_1B6EC0(chr, &chr->gun[1], 0, 0);
    if (chr->gun[0].weapon != -1)
        count += sub_1B6EC0(chr, &chr->gun[0], 0, 0);
    if (byte_7DE455 == 10)
        chr->unkBAC = dword_4ECA78[chr->gun[1].weapon].story;
    else
        chr->unkBAC = dword_4ECA78[chr->gun[1].weapon].other;
    if (count > 0) {
        if (!sub_59E00(chr->prop, 0x40000000000) && !(chr->flags18 & 0x100000))
            sub_1B8B50(chr);
        chr->gun[1].unkF0 = 0;
        chr->gun[1].unkF4 = 0;
        chr->gun[0].unkF4 = 0;
        return 1;
    }
    }
    return 0;
}

/* the buttons that change the item of the current player */
void sub_1BF140(void)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    int old;
    if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[9]) {
        statAdd(62, chr->index, 1.0f);
        sub_1BA130(chr, sub_1BAAF0(chr, 1, 1));
        sub_142820();
    }
    if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[8]) {
        statAdd(62, chr->index, 1.0f);
        sub_1BA130(chr, sub_1BABA0(chr, 1, 1));
        sub_142820();
    }
    if (!(dword_7B0C7C->flags & 0x20) || dword_7B0C7C->gun[1].weapon == -1
        || !(off_4F9BAC[dword_7B0C7C->gun[1].weapon].unk0C & 0x100000)) {
        if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[11]) {
            old = chr->unk094;
            statAdd(62, chr->index, 1.0f);
            sub_1BA130(chr, sub_1BA8F0(chr, chr->unk094, 1));
            if (old != chr->unk094)
                sub_142880();
            else
                sub_1427D0(dword_7B0C7C);
        }
        if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[10]) {
            old = chr->unk094;
            statAdd(62, chr->index, 1.0f);
            sub_1BA130(chr, sub_1BA9B0(chr, chr->unk094, 1));
            if (old != chr->unk094)
                sub_142900();
            else
                sub_1427D0(dword_7B0C7C);
        }
    }
    if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[12]) {
        chr->unk0A0 = sub_1B6BF0(chr, chr->unk0A0);
        debugNull();
    }
}

/* the third gun is put away; stop: its animation too */
static void sub_1BF320(Player *player, int stop)
{
    Gun *gun2 = &player->gun[2];
    Gun *gun0 = &dword_7B0C7C->gun[0];
    if (gun2->flags & 0x10) {
        gun2->flags &= ~0x10;
        if (gun2->model)
            gun2->model->flags &= ~1;
        if (gun0->model)
            gun0->model->flags |= 1;
    }
    if (stop) {
        if (gun0->anim == 39 || gun0->anim == 40 || gun0->anim == 41 || gun0->anim == 42)
            sub_1B9DC0(gun0, sub_1B9F90(gun0), 0.0f);
        sub_1B9E90(gun2, 0);
    }
}

/* the animation of a gun for this tick */
static void sub_1BF410(Gun *gun)
{
    int fresh = ((unsigned int)gun->flags >> 1) & 1;
    Chr *chr = dword_7B0C7C->prop->chr;
    Prop *model = gun->model;
    HeldGun *held = gun->owner;
    int restart = 0;
    int toRest = 0;
    int fires = 0;
    int putAway = 0;
    int next = 0;
    int show = 0;
    Gun *third = &dword_7B0C7C->gun[2];
    Prop *arms;
    int hand;
    int anim;
    WeaponAnim *a;
    if (!model)
        return;
    gun->nextAnim = 0;
    hand = gun->hand;
    if (!sub_1B5880(gun) && (!sub_1B7CC0(gun) || !dword_4D1930)) {
        if (hand == 1)
            dword_7B0C7C->unkE84->flags &= ~1;
        return;
    }
    if ((gun->anim == 40 || gun->anim == 42) && (!chrHasTwoGuns(dword_7B0C7C->prop->chr) || (third->flags & 0x10))) {
        if (hand == 0)
            return;
    } else if (hand == 2) {
        return;
    }
    arms = dword_7B0C7C->unkE84;
    if (arms && sub_1B7CC0(gun) && hand == 1) {
        arms->pos.x = model->pos.x;
        arms->pos.y = gun->model->pos.y;
        arms->pos.z = gun->model->pos.z;
        dword_7B0C7C->unkE84->flags |= 1;
        arms->unk0C0 = gun->model->unk0C0;
        arms->heading = gun->model->heading;
        arms->unk0C8 = gun->model->unk0C8;
        arms->roomNum = gun->model->roomNum;
        arms->unk032 = 2;
        arms->unk031 = 1;
    }
    anim = gun->anim;
    switch (anim) {
    case 1:
    case 7:
        restart = fresh;
        fires = 1;
        break;
    case 4:
        next = 5;
        break;
    case 3:
        if (gun->weapon != 19)
            fires = 1;
        break;
    case 6:
        fires = 1;
        break;
    case 9:
        restart = fresh;
        break;
    case 40:
    case 42:
        putAway = gun->hand == 1;
        toRest = 1;
        break;
    case 11:
    case 12:
    case 14:
        toRest = 1;
        break;
    case 23:
    case 24:
        toRest = 1;
        break;
    case 25:
    case 26:
        toRest = 1;
        break;
    case 31:
    case 32:
    case 33:
        toRest = 1;
        break;
    case 46:
        next = 19;
        show = 1;
        break;
    case 36:
        toRest = 1;
        break;
    }
    if (gun->flags & 4)
        restart = 1;
    a = sub_1B9EB0(gun, anim);
    if (!a) {
        sub_1B9E90(gun, 10);
        a = sub_1B9EB0(gun, gun->anim);
    }
    if (sub_1B6420(gun, a->unk04, a->unk06) && sub_1B6480(gun)) {
        gun->nextAnim = gun->anim;
        if (putAway)
            sub_1BF320(dword_7B0C7C, 1);
    }
    if (!sub_1B6420(gun, a->unk04, a->unk06) || restart || (gun->flags & 8)) {
        if (gun->nextAnim == gun->anim && (restart || (gun->flags & 8)))
            gun->nextAnim = 0;
        sub_1BA020(gun, a->unk04, a->unk06, gun->unkF4, a->unk08);
        if (gun->flags & 8) {
            float frame = g_animHeaders[gun->model->obj->slot[0].index]->numFrames * gun->unkF0;
            animSlotSetFrame(&gun->model->obj->slot[0], frame);
            if (sub_1B9D90(dword_7B0C7C) && gun->hand != 1)
                animSlotSetFrame(ARMS_SLOT(dword_7B0C7C, 0), frame);
            else
                animSlotSetFrame(&dword_7B0C7C->unkE84->obj->slot[0], frame);
        }
    }
    gun->flags &= ~0xE;
    gun->animTime = gun->model->obj->slot[0].frame;
    gun->unkF0 = sub_1B64E0(gun);
    sub_12F70(19, gun, held, 0);
    if ((toRest || next || fires) && !restart && gun->nextAnim) {
        if (fires && gunHasAnim(gun, 32) && sub_1B6DB0(chr, held, 0))
            sub_1B9E90(gun, 32);
        else if (next)
            sub_1B9E90(gun, next);
        else
            sub_1B9E90(gun, sub_1B9F90(gun));
        if (show && sub_1B58C0(gun))
            gun->model->flags |= 1;
    }
}

/* change to an item at once: all three guns of the player start in state 3 */
void sub_1BF9E0(Chr *chr, int item)
{
    if (chr->unk094 != item) {
        chr->unk098 = chr->unk094;
        sub_1BA130(chr, item);
        if (chr->index < g_numPlayers) {
            Player *player = &g_players[chr->index];
            player->gun[0].state = 3;
            player->gun[0].stateTime = 0.0f;
            player->gun[1].state = 3;
            player->gun[1].stateTime = 0.0f;
            player->gun[2].state = 3;
            player->gun[2].stateTime = 0.0f;
        }
    }
}

void sub_1BFA60(Chr *chr, int item)
{
    Player *player = &g_players[chr->index];
    sub_1BA130(chr, item);
    player->flags |= 0x4000;
}

static __inline void clipsFill(HeldGun *held, int weapon)
{
    if (weapon >= 0) {
        WeaponDef *def = &off_4F9BAC[weapon];
        if (def->ammo)
            held->unk90[def->ammo] = def->clipSize;
        if (def->ammo2)
            held->unk90[def->ammo2] = def->clipSize2;
    }
}

/* the character has the item from now on, and with it the others of its group */
void sub_1BFAA0(Chr *chr, int item)
{
    int had = (unsigned char)chr->unk54C[item];
    int group = dword_4FA128[item].group;
    int i;
    for (i = 0; i < 70; i++) {
        if (group == dword_4FA128[i].group && (!(dword_4FA128[i].flags & 4) || (dword_4FA128[item].flags & 4)))
            chr->unk54C[i] = 1;
    }
    if (chr && chr->index < g_numPlayers) {
        Player *player = &g_players[chr->index];
        int last = (unsigned char)player->itemOfGroup[group];
        if (last != item && !sub_1BA410(chr, last, 1))
            player->itemOfGroup[group] = item;
        if (!had && !(dword_4FA128[item].flags & 0x10))
            sub_1427D0(player);
    }
    if ((dword_4FA128[item].flags & 0x10) && !chr->unk0A0)
        chr->unk0A0 = item;
    if (!had) {
        clipsFill(&chr->gun[0], dword_4FA128[item].weapons[0]);
        clipsFill(&chr->gun[1], dword_4FA128[item].weapons[1]);
    }
}

/* take an item away */
void sub_1BFC00(Chr *chr, int item)
{
    chr->unk54C[item] = 0;
    if (chr->unk094 == item) {
        chr->unk094 = 0;
        sub_1BA130(chr, sub_1BAC50(chr));
    }
    if (chr->unk09C == item && item) {
        chr->unk09C = 0;
        chr->unk09C = sub_1BAC50(chr);
    }
    if (chr->index < g_numPlayers) {
        Player *player = &g_players[chr->index];
        int group = dword_4FA128[item].group;
        if ((unsigned char)player->itemOfGroup[group] == item)
            player->itemOfGroup[group] = sub_1B6BB0(group);
    }
}

typedef void (*PickedFn)(int controller);

/* a character picks up an item: message, sound, and perhaps change to it */
void sub_1BFCA0(Chr *chr, int item)
{
    Vec3 pos;
    int had = (unsigned char)chr->unk54C[item];
    sub_1BFAA0(chr, item);
    chr->flags28 |= 8;
    if (sub_1BA7B0(chr, item, had) || (item == 34 && sub_64D10())) {
        sub_5C1C0(chr->prop->obj, 2, 0.3f);
        sub_1BA130(chr, item);
    }
    if (chr->index < g_numPlayers) {
        Player *player = &g_players[chr->index];
        if (player->controller >= 0 && (!had || item == 47) && dword_7DE318 >= 5) {
            char *text;
            if (sub_1CDAE0() == 4 || (sub_1CDAE0() == 3 && player->controller > 0))
                text = strFormat("%s", sub_3D7B0(dword_4FB190[item].name));
            else
                text = strFormat("%s %s", sub_3D7B0(6396), sub_3D7B0(dword_4FB190[item].name));
            if (byte_7DE455 == 10 && !had) {
                PickedFn picked = dword_4FB190[item].firstPickup;
                if (picked)
                    picked(player->controller);
            }
            sub_12D350(player->controller, 2, text, 0.0f);
        }
        if (!(g_gameFlags & 0x60000000)) {
            sub_45CF0(chr, &pos);
            sub_21910(off_4F9BAC[dword_4FA128[item].weapons[1]].pickupSound, dword_7E71F0, &pos);
        }
    }
    statAddWeapon(4, chr->index, item, 1.0f);
}

/* rounds of both types of a weapon */
void sub_1BFE60(Chr *chr, int weapon, short *count)
{
    WeaponDef *def = &off_4F9BAC[weapon];
    if (def->ammo)
        sub_1BA220(chr, def->ammo, count[0]);
    if (def->ammo2 && def->ammo2 != def->ammo)
        sub_1BA220(chr, def->ammo2, count[1]);
}

static __inline int weaponUsesAmmo(int weapon, int ammo)
{
    WeaponDef *def = &off_4F9BAC[weapon];
    return def->ammo == ammo || (def->ammo2 && def->ammo2 == ammo);
}

/* a character got rounds: it gets the items that come with them, and changes to a better one that had none; 1 if there was a new item */
int sub_1BFEC0(Chr *chr, int ammo, int keep)
{
    Player *player = chr->prop->player;
    int found = 0;
    int i;
    if (!player)
        return 0;
    for (i = 1; i < 70; i++) {
        
        if (!chr->unk54C[i] && dword_4FA128[i].weapons[1] != -1) {
            WeaponDef *def = &off_4F9BAC[dword_4FA128[i].weapons[1]];
            if ((dword_4FA128[i].flags & 0x210) && (def->ammo == ammo || (def->ammo2 && def->ammo2 == ammo))) {
                sub_1BFCA0(chr, i);
                found = 1;
            }
        }
        
    }
    if (!keep && player->settings && player->controller >= 0 && (player->settings->unk68 == 0 || player->settings->unk68 == 2)) {
        for (i = 1; i < 70; i++) {
            if (chr->unk54C[i]) {
                int uses = 0, first = 0, second = 0;
                if (dword_4FA128[i].weapons[0] != -1 && weaponUsesAmmo(dword_4FA128[i].weapons[0], ammo)) {
                    first = chr->gun[0].ammo[ammo];
                    uses = 1;
                }
                if (dword_4FA128[i].weapons[1] != -1 && weaponUsesAmmo(dword_4FA128[i].weapons[1], ammo)) {
                    second = chr->gun[1].ammo[ammo];
                    uses = 1;
                }
                if (uses && !first && !second && dword_4FA128[i].unk08 <= dword_4FA128[chr->unk094].unk08)
                    sub_1BA130(chr, i);
            }
        }
    }
    return found;
}

/* the flash of a shot (guess): two attachment points of the first-person gun, then sub_F7070 */
void sub_1C0110(Gun *gun, HeldGun *held, WeaponDef *def, WeaponMode *mode)
{
    if (mode->unk54 != -1 && sub_1B7CC0(gun) && gun->model && (dword_7B0CC0->flags & 4)) {
        if (def->unk1EC != -1 && def->unk1F0 != -1) {
            Chr *chr = dword_7B0C7C->prop->chr;
            if (sub_1B7CC0(gun)) {
                sub_1BB030(gun, def->unk1EC, &gun->unk10);
                sub_1BB030(gun, def->unk1F0, &gun->unk20);
            }
            sub_F7070(dword_7B0C7C->num, 1, mode->unk54, held, gun, def, mode, chr);
        }
    }
}

/* a direction to length 1, without the test of the others */
static __inline void vecUnit(Vec3 *v)
{
    float inv = 1.0f / (float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z);

    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}

/* fire the gun: its projectiles with their spread, the flash, the emitters and the sound. */
static void sub_1C0200(Gun *gun, HeldGun *held)
{
    WeaponDef *def = &off_4F9BAC[held->weapon];
    WeaponMode *mode = weaponMode(def, gun->fireMode);
    Chr *chr = dword_7B0C7C->prop->chr;
    int type = mode->unk04;
    int count = mode->unk08;
    int seen;
    int i;
    Vec3 none;                  /* never set, as in the original */
    if (held->weapon == 6) {
        count = gun->shotsHeld + 1;
        gun->shotsHeld = 0;
    }
    if (dword_7B0C7C->controller >= 0)
        seen = dword_7B0CC0 && (dword_7B0CC0->flags & 4);
    else
        seen = 0;
    if (sub_1B7CC0(gun) && !sub_1B9A30(gun))
        return;
    gun->unk68 = 1;
    gun->unk74 = 0.0f;
    gun->unk78 = 0.0f;
    gun->unk7C = 0.0f;
    gun->unk6C = 0.0f;
    if (sub_1B7CC0(gun)) {
        gun->unk80 = 0.0f;
    } else {
        gun->unk80 = 0.0f;
        if (held->weapon == 10)
            gun->unk80 *= (syncRand() * 2.3283064e-10f) * 0.2f + 0.8f;
    }
    gun->unkA0 = 1.0f;
    if ((syncRand() * 2.3283064e-10f) * 0.15f > gun->unk9C) {
        gun->unk84 = 0.0f;
        gun->unk88 = 0.0f;
        gun->unk8C = 0.0f;
        gun->unk90 = 0.0f;
        gun->unk94 = 0.0f;
        gun->unk98 = 0.0f;
        gun->unk9C = 1.0f;
    }
    gun->shake = dword_4ED3C0[mode->shake].start;
    sub_1B7260(held, gun->fireMode);
    if (seen)
        sub_1BB2F0(dword_7B0C7C, gun, gun->fireMode);
    if (gun->weapon == 27) {
        sub_1BE7D0(chr);
        gun->unkAC = 1;
        return;
    }
    if (type != -1 && !(damageTypeGetFlags(type) & 0x80000)) {
        challengeStatAdd(3, dword_7B0C7C->num, 1.0f);
        statAdd(8, dword_7B0C7C->num, 1.0f);
        statAddWeapon(0, dword_7B0C7C->num, chr->unk098, 1.0f);
    }
    for (i = 0; i < count; i++) {
        Vec3 muzzle, end, from, spread, up, dir, dirEnd, dirMuzzle, side;
        float x, y, lift;
        muzzle.x = held->muzzle.x;
        muzzle.y = held->muzzle.y;
        muzzle.z = held->muzzle.z;
        if (seen) {
            end.x = gun->unk00.x;
            end.y = gun->unk00.y;
            end.z = gun->unk00.z;
            if (mode->flags & 0x20) {
                from.x = dword_7B0C7C->unk0B4.x;
                from.y = dword_7B0C7C->unk0B4.y;
                from.z = dword_7B0C7C->unk0B4.z;
            } else {
                from.x = gun->unk00.x;
                from.y = gun->unk00.y;
                from.z = gun->unk00.z;
            }
        } else {
            end.x = held->muzzle.x;
            end.y = held->muzzle.y;
            end.z = held->muzzle.z;
            from.x = held->muzzle.x;
            from.y = held->muzzle.y;
            from.z = held->muzzle.z;
        }
        if (mode->flags & 0x1000) {
            end.x += (syncRand() * 2.3283064e-10f - 0.5f) * 0.1f;
            end.y += (syncRand() * 2.3283064e-10f - 0.5f) * 0.1f;
            end.z += (syncRand() * 2.3283064e-10f - 0.5f) * 0.1f;
        }
        sub_E12D0(&held->recoil, 0.7f, 0.3f, &spread);
        x = mode->unk20 * spread.x;
        y = mode->unk20 * spread.y;
        if (((dword_7B0C7C->flags & 0x20) || dword_7B0C7C->settings->unk74 == 2) && !(mode->flags & 2)) {
            x *= 0.1f;
            y *= 0.1f;
        } else if (dword_7B0C7C->flags & 0x20) {
            x *= 0.5f;
            y *= 0.5f;
        }
        if ((mode->flags & 0x800) && !i) {
            x = 0.0f;
            y = 0.0f;
        }
        lift = y;
        if (gun->weapon == 34)
            lift += 0.03f;
        if (sub_1B5880(gun))
            lift += held->charge * 0.15f;
        side.x = dword_7B0C7C->unk0E8.x * x;
        side.y = dword_7B0C7C->unk0E8.y * x;
        side.z = dword_7B0C7C->unk0E8.z * x;
        up.x = dword_7B0C7C->unk0DC.x * lift;
        up.y = dword_7B0C7C->unk0DC.y * lift;
        up.z = dword_7B0C7C->unk0DC.z * lift;
        if (dword_7B0C7C->unkF84 && seen) {
            dirEnd.x = dword_7B0C7C->unkF88.x - end.x;
            dirEnd.y = dword_7B0C7C->unkF88.y - end.y;
            dirEnd.z = dword_7B0C7C->unkF88.z - end.z;
            vecUnit(&dirEnd);
            dirEnd.x += side.x;
            dirEnd.y += side.y;
            dirEnd.z += side.z;
            dirEnd.x += up.x;
            dirEnd.y += up.y;
            dirEnd.z += up.z;
            normalise(&dirEnd);
            dirMuzzle.x = dirEnd.x;
            dirMuzzle.y = dirEnd.y;
            dirMuzzle.z = dirEnd.z;
            dir.x = dword_7B0C7C->unkF88.x - from.x;
            dir.y = dword_7B0C7C->unkF88.y - from.y;
            dir.z = dword_7B0C7C->unkF88.z - from.z;
            vecUnit(&dir);
            dir.x += side.x;
            dir.y += side.y;
            dir.z += side.z;
            dir.x += up.x;
            dir.y += up.y;
            dir.z += up.z;
            normalise(&dir);
        } else {
            dir.x = chr->unkB7C.x;
            dir.y = chr->unkB7C.y;
            dir.z = chr->unkB7C.z;
            dir.x += side.x;
            dir.y += side.y;
            dir.z += side.z;
            dir.x += up.x;
            dir.y += up.y;
            dir.z += up.z;
            normalise(&dir);
            dirEnd.x = dir.x;
            dirEnd.y = dir.y;
            dirEnd.z = dir.z;
            dirMuzzle.x = dir.x;
            dirMuzzle.y = dir.y;
            dirMuzzle.z = dir.z;
        }
        if (type != -1) {
            dword_7B0C7C->unkF60 = dword_7B0C7C->prop->roomNum;
            sub_1B7680(dword_7B0C7C->prop, held, seen ? gun : 0, gun->fireMode, &from, &end, &muzzle, &dir, &dirEnd, &dirMuzzle, 1, chr, i);
            if (chrFadeAlpha(&chr->fx) == 1.0f || held->weapon == 10) {
                int *list;
                int j;
                if (seen && gun->model) {
                    Vec3 way;
                    Vec4 place;
                    way.x = 0.0f;
                    way.y = 0.0f;
                    way.z = 1.0f;
                    matTransformPoint4(dword_7B0CC0->mtx208, &end, &place);
                    way.x = dirEnd.x;
                    way.y = dirEnd.y;
                    way.z = dirEnd.z;
                    matRotateVec(dword_7B0CC0->mtx208, &way);
                    if (mode->unk68 != -1 && !(mode->flags & 0x8000)) {
                        sub_DFEC0(1, mode->unk68, mode->unk6C, dword_7B0CC0 ? 1 << dword_7B0CC0->num : 0, (Vec3 *)&place, &way, dword_7B0C7C->controller + 202);
                        if (sub_1CDAE0() > 1)
                            sub_DFEC0(0, mode->unk68, mode->unk6C, dword_7B0CC0 ? ~(1 << dword_7B0CC0->num) : -1, &muzzle, &dirMuzzle, -1);
                    }
                    list = mode->emitters;
                    if (list) {
                        for (j = 0; mode->emitters[j] >= 0; j++) {
                            Emitter *e = propEmitter(gun->model, mode->emitters[j]);
                            if (!(mode->flags & 0x200)) {
                                emitterSetRoom(e, dword_7B0C7C->controller + 202);
                                emitterSetFlags(e, 0x10000, 0);
                            }
                            emitterSetPlayerMask(e, dword_7B0CC0 ? 1 << dword_7B0CC0->num : 0);
                            emitterRestart(e);
                        }
                    }
                } else if (mode->unk68 != -1) {
                    sub_DFEC0(0, mode->unk68, mode->unk6C, -1, &held->muzzle, &none, -1);
                }
                list = mode->emitters2;
                if (list) {
                    for (j = 0; mode->emitters2[j] >= 0; j++) {
                        Emitter *e = propEmitter(held->prop, mode->emitters2[j]);
                        emitterSetPlayerMask(e, dword_7B0CC0 ? ~(1 << dword_7B0CC0->num) : -1);
                        emitterRestart(e);
                    }
                }
            }
        }
    }
    held->unk110 = (int)(dword_4E8CEC * def->unk298);
    if (held->unk110 <= 0 && mode->unk54 != -1) {
        sub_1C0110(gun, held, def, mode);
        held->unk110 = 0;
    }
    {
        Vec3 pos;

        sub_1B8530(held, &pos, 1);
        sub_1B6FF0(held, gun->fireMode, &pos, gun->unk60);
    }
    gun->unkAC = 1;
    if (!sub_1B7CC0(gun) && gun->weapon == 34) {
        gun->state = 5;
        gun->stateTime = 0.4f;
    }
    if (dword_7B0C7C->controller >= 0)
        weaponEvent(gun->weapon, 9, gun, held, 0);
    weaponEvent(gun->weapon, 7, gun, held, 0);
}

static __inline int strikeIsOver(Gun *gun, int next, float enough)
{
    switch (gun->anim) {
    case 21:
        if (next == 22 && gun->unkF0 > enough)
            return 1;
        break;
    case 22:
        if (next == 21 && gun->unkF0 > enough)
            return 1;
        break;
    }
    return 0;
}

/* strike with the gun; two blows follow each other when the first has come far enough */
static void sub_1C0FA0(Gun *gun)
{
    if (gunHasAnim(gun, 21)) {
        float enough = 0.9f;
        int anim = 21;
        int again = 0;
        if (gun->weapon == 37 || gun->weapon == 36)
            enough = 0.6f;
        dword_7B0C7C->flags |= 0x400;
        if (dword_7B0C7C->controller >= 0) {
            if (gunHasAnim(gun, 22) && (strikeIsOver(gun, 22, enough) || (gun->anim == 23 && !gun->unk3D4))) {
                anim = 22;
                again = 1;
            } else if (strikeIsOver(gun, 21, enough) || (gun->anim == 23 && gun->unk3D4 == 1)) {
                anim = 21;
                again = 1;
            }
            if (!sub_1B8160(gun) || again) {
                gun->unk3D4 = anim != 21;
                sub_1BF320(dword_7B0C7C, 1);
                sub_1B9DC0(gun, anim, 0.0f);
                gunRestart(gun);
                gun->flags &= ~1;
                dword_7B0C7C->unkFB0 = 0.0f;
                if (gun->state != 8)
                    gunSetState(gun, 1);
            }
        }
    }
}

/* a thrown weapon: the longer the button is held the harder; thrown when it is let go and its time has come */
static void sub_1C11C0(Gun *gun, HeldGun *held)
{
    WeaponMode *mode = weaponMode(&off_4F9BAC[held->weapon], gun->fireMode);
    float seconds = tickSeconds();
    gun->unkBC = 1.0f;
    if (!(sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[0])) {
        gun->unkB8 = 1;
    } else if (!gun->unkB8) {
        held->charge += seconds;
        if (held->charge >= 1.0f)
            held->charge = 1.0f;
    }
    if (sub_1B7CC0(gun)) {
        if (gun->anim == 45) {
            if (gun->nextAnim == 45 && gun->unkB8) {
                sub_1B9E90(gun, 46);
                gun->model->flags &= ~1;
            }
        } else {
            gun->unkA8 += dword_4E7944;
            if (!gun->unkAC && gun->unkA8 >= dword_4E8CEC * mode->unk0C && dword_4E7944 >= 1) {
                gunSetState(gun, 1);
                sub_1C0200(gun, held);
            }
        }
    } else if (gun->unkB8) {
        gun->unkA8 += dword_4E7944;
        if (!gun->unkAC && gun->unkA8 >= dword_4E8CEC * mode->unk0C && dword_4E7944 >= 1) {
            gunSetState(gun, 1);
            sub_1C0200(gun, held);
        }
    }
}

/* the same for the third gun, with the animations of the other two */
static void sub_1C13C0(Gun *gun, HeldGun *held, int hand)
{
    WeaponMode *mode = weaponMode(&off_4F9BAC[held->weapon], gun->fireMode);
    float seconds = tickSeconds();
    if (hand == 2) {
        Gun *gun0 = &dword_7B0C7C->gun[0];
        Gun *gun1 = &dword_7B0C7C->gun[1];
        gun->unkBC = 1.0f;
        if (!(sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[1])) {
            gun->unkB8 = 1;
        } else if (!gun->unkB8) {
            held->charge += seconds * 0.5f;
            if (held->charge >= 1.0f)
                held->charge = 1.0f;
        }
        if (sub_1B7CC0(gun1)) {
            if (gun1->anim == 39 || gun1->anim == 41) {
                if ((gun1->nextAnim == 39 || gun1->nextAnim == 41) && gun->unkB8) {
                    int anim = sub_1BD440(gun1);
                    sub_1B9E90(gun, 40);
                    sub_1B9DC0(gun0, anim, 0.0f);
                    sub_1B9DC0(gun1, anim, 0.0f);
                    if (gun->model)
                        gun->model->flags |= 1;
                    if (gun0->model)
                        gun0->model->flags &= ~1;
                }
            } else if (gun1->anim == 40 || gun1->anim == 42) {
                gun->unkA8 += dword_4E7944;
                if (!gun->unkAC && gun->model && gun->unkA8 >= dword_4E8CEC * mode->unk0C && dword_4E7944 >= 1) {
                    sub_1C0200(gun, held);
                    gun->model->flags &= ~1;
                    gunSetState(gun, 1);
                    gunSetState(gun1, 1);
                    if (gun0->state == 9)
                        gunSetState(gun0, 1);
                }
            }
        } else if (gun->unkB8) {
            gun->unkA8 += dword_4E7944;
            if (!gun->unkAC && gun->unkA8 >= dword_4E8CEC * mode->unk0C && dword_4E7944 >= 1) {
                sub_1C0200(gun, held);
                gunSetState(gun, 1);
                gunSetState(gun1, 1);
                if (gun0->state == 9)
                    gunSetState(gun0, 1);
            }
        }
    }
}

static void sub_1C16E0(Gun *gun, HeldGun *held)
{
    gun->stateTime += tickSeconds();
    if (dword_7DE30C != 8 && (!(dword_7B0C7C->flags & 0x8000) || (g_gameFlags & 0x40)) && dword_7B0C7C->state != 16
        && !sub_179E70(dword_7B0C7C) && dword_4E7944 >= 1 && !(g_gameFlags & 0x4000)
        && (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[13]))
        sub_1C0FA0(gun);
    weaponEvent(gun->weapon, 20, gun, held, 0);
}

/* fire the rounds of the clip one after the other until it is empty */
static void sub_1C17B0(Gun *gun, HeldGun *held)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    WeaponDef *def = &off_4F9BAC[held->weapon];
    WeaponMode *mode = weaponMode(def, 1);
    float seconds = tickSeconds();
    if (sub_1B7CC0(gun)) {
        if (gun->anim == 28) {
            if (gun->nextAnim == 28) {
                sub_1BA300(chr, held, gun, def->ammo, 1, def->clipSize);
                sub_1C0200(gun, held);
                if (held->ammo[def->ammo] > 0)
                    sub_1B9E90(gun, 29);
                else
                    sub_1B9E90(gun, 30);
            }
        } else if (gun->anim == 29) {
            if (gun->nextAnim == 29) {
                sub_1BA300(chr, held, gun, def->ammo, 1, def->clipSize);
                sub_1C0200(gun, held);
                if (held->ammo[def->ammo] > 0) {
                    sub_1B9E90(gun, 29);
                    sub_1B6310(gun);
                } else {
                    sub_1B9E90(gun, 30);
                }
            }
        } else if (gun->anim == 30 && gun->nextAnim == 30) {
            gunSetState(gun, 1);
            sub_1B9E90(gun, sub_1B9F90(gun));
        }
    } else {
        float interval = mode->burstInterval;
        gun->unk50 += seconds * 2.857143f;
        if (gun->unk50 > interval) {
            gun->unk50 = 0.0f;
            if (held->ammo[def->ammo] > 0) {
                sub_1BA300(chr, held, gun, def->ammo, 1, def->clipSize);
                sub_1C0200(gun, held);
            } else {
                gunSetState(gun, 1);
            }
        }
    }
}

static void sub_1C1AB0(Gun *gun)
{
    WeaponDef *def = &off_4F9BAC[gun->weapon];
    if (gunHasAnim(gun, 6)) {
        sub_1B9DC0(gun, 6, def->unk200);
        if (def->unk0C & 0x200)
            sub_1C0200(gun, gun->owner);
    } else {
        sub_1B9DC0(gun, sub_1B9F90(gun), 0.0f);
    }
    gun->unkB8 = 1;
}

/* the trigger is not held: end a burst */
static void sub_1C1C00(Gun *gun)
{
    if (gun->weapon != -1) {
        WeaponDef *def = &off_4F9BAC[gun->weapon];
        if (gun->weapon == 6 && (def->unk0C & 0x200) && gun->owner->charge > 0.0f)
            sub_1C1AB0(gun);
        else if (gun->anim == 3 || gun->anim == 4 || gun->anim == 5)
            sub_1C1AB0(gun);
    }
}

/* begin to load a gun */
static void sub_1C1C50(Gun *gun, HeldGun *held)
{
    Vec3 pos;
    gunSetState(gun, 7);
    gun->unkB4 = 0;
    held->heat = 0.0f;
    dword_7B0C7C->flags |= 0x20000;
    if (sub_1B7CC0(gun))
        sub_1C1C00(gun);
    sub_1B8530(held, &pos, 1);
    if (held->weapon == 15)
        soundAt(3422, dword_7E71F0, &pos);
    else if (!sub_1B7CC0(gun))
        soundAt(3343, dword_7E71F0, &pos);
}

/* load a gun, or change to another item when there are no rounds left; keep: do not change; first: the other gun is the second (guess) */
void sub_1C1E10(Chr *chr, HeldGun *held, Gun *gun, volatile int keep, int first)
{
    WeaponDef *def = &off_4F9BAC[held->weapon];
    int second = 0, load = 0, changed = 0;
    int ammo = off_4F9BAC[held->weapon].ammo;
    if (def->ammo2 && def->ammo2 != ammo)
        second = def->ammo2;
    if (gunIsMirror(gun))
        return;
    if (dword_7B0C7C->controller >= 0 && gun->unkA8 != -1 && def->unk2C >= gun->unkA8)
        return;
    if ((dword_7B0C7C->flags & 0x40) && gun->weapon != -1) {
        int flags = off_4F9BAC[gun->weapon].unk0C;
        if ((flags & 0x20) || ((flags & 0x40) && gun->mode == 1)) {
            sub_259DF0();
            dword_7B0C7C->flags &= ~0x100;
        }
    }
    if (chr->unk094 == 36 && gun->weapon == 20 && gun->mode == 1) {
        sub_1BA130(chr, sub_1BA8F0(chr, 36, 1));
        sub_142880();
    }
    sub_1BF320(dword_7B0C7C, 1);
    if (def->clipSize == 1 && gun->unkB0) {
        if (chr->ammo[ammo]) {
            load = 1;
        } else if (!keep && !sub_1B6C90(chr, held, 0, 0)) {
            sub_1BACA0(chr);
            changed = 1;
        }
    }
    if (def->clipSize2 == 1 && gun->unkB0) {
        if (chr->ammo[second]) {
            if (!load)
                load = 1;
        } else if (!keep && !sub_1B6C90(chr, held, 0, 0)) {
            sub_1BACA0(chr);
            changed = 1;
        }
    }
    if (!changed && !chr->ammo[ammo] && (!second || !chr->ammo[second])) {
        int otherEmpty = 0;
        if (sub_1B6A40(chr)) {
            if (!first)
                otherEmpty = !sub_1B6DB0(chr, &chr->gun[1], 0);
            else
                otherEmpty = !sub_1B6DB0(chr, &chr->gun[0], 0);
        }
        if (!keep && (!sub_1B6A40(chr) || otherEmpty))
            sub_1BACA0(chr);
        return;
    }
    if (load || sub_1B6E20(chr, held)) {
        if (gun) {
            if (keep == 2)
                keep = 0;
            sub_1C1C50(gun, held);
        }
    }
}

/* a shot of the gun: take the rounds and start the state and the animation of the weapon; without rounds load or change it */
void sub_1C2090(Gun *gun, HeldGun *held, int a3)
{
    WeaponDef *def = &off_4F9BAC[held->weapon];
    Chr *chr = dword_7B0C7C->prop->chr;
    WeaponMode *mode = weaponMode(def, gun->fireMode);
    int ammo = def->ammo;
    int clip = def->clipSize;
    int burst = 0;
    int need;
    if (gun->unkB0)
        return;
    if (held->unkF8 > 0) {
        burst = held->unkF8 != mode->unk2C;
        held->unkF8--;
    }
    if (gun->fireMode == 1 && def->ammo2) {
        clip = def->clipSize2;
        ammo = def->ammo2;
    }
    gun->unkA8 = 0;
    dword_7B0C7C->unkFB0 = 0.0f;
    gun->unkB0 = clip == 1;
    need = gun->unk60 == 1 ? mode->rounds2 : mode->rounds;
    if (clip == 0 && chr->ammo[ammo] < need && gun->unk60 == 1 && !sub_1B5880(gun)) {
        held->unkF8 = 0;
        gun->unkA8 = -1;
        sub_1BB480(gun);
        sub_1C1E10(chr, held, gun, 1, gun->hand);
        return;
    }
    if (clip != 0 && clip != 1 && held->ammo[ammo] < need) {
        held->unkF8 = 0;
        gun->unkA8 = -1;
        sub_1BB480(gun);
        if (gun->state == 11)
            gunSetState(gun, 1);
        sub_1C1E10(chr, held, gun, 1, gun->hand);
        return;
    }
    if ((clip == 0 || clip == 1) && chr->ammo[ammo] < need) {
        held->unkF8 = 0;
        gun->unkB0 = 0;
        if (!sub_1B6DB0(chr, held, 0) && (gun->unk60 != 1 || !sub_1B6DB0(chr, held, 1)) && !sub_1B6950(chr, chr->unk098) && !sub_1B5880(gun)) {
            sub_1BACA0(chr);
            return;
        }
        if (held->unkF0 > 5) {
            if (!(def->unk0C & 0x4000)) {
                Vec3 pos;
                sub_1B8530(held, &pos, 1);
                sub_21910(3388, dword_7E71F0, &pos);
            }
            held->unkF0 = 0;
            if (gun->fireMode == 1 || !(def->unk0C & 0x400))
                held->unkF4 = 0;
        }
        return;
    }
    if (sub_12F70(10, gun, held, a3) & 2)
        return;
    sub_1BA300(chr, held, gun, ammo, need, clip);
    held->unkF0 = 0;
    if (gun->fireMode == 1 || !(def->unk0C & 0x400))
        held->unkF4 = 0;
    gun->unkAC = 0;
    if (sub_1B6280(dword_7B0C7C)) {
        Gun *third = &dword_7B0C7C->gun[2];
        sub_1B9DC0(third, sub_1B9F90(third), 0.0f);
    }
    sub_1BF320(dword_7B0C7C, 1);
    if (sub_1B5880(gun)) {
        Gun *gun0 = &dword_7B0C7C->gun[0];
        Gun *gun1 = &dword_7B0C7C->gun[1];
        dword_7B0C7C->gun[2].flags |= 0x10;
        gunSetState(gun, 9);
        if (gun0->state)
            gunSetState(gun0, 9);
        if (gun1->model && sub_1B7CC0(gun1) && gun1->anim == 46 && sub_1BAEB0(chr, chr->unk098))
            gun1->model->flags |= 1;
        gunSetState(gun1, 9);
        sub_1BD4F0();
        return;
    }
    if (off_4F9BAC[gun->weapon].unk0C & 0x80)
        gunSetState(gun, 10);
    if (sub_1B7CC0(gun) && !burst) {
        int begins = gunHasAnim(gun, 4) && gun->nextAnim != 4;
        if ((def->unk0C & 0x80) && gunHasAnim(gun, 45)) {
            sub_1B9E90(gun, 45);
        } else if (gun->fireMode == 1 && gunHasAnim(gun, 7)) {
            sub_1B9E90(gun, 7);
        } else if (gun->unk60 == 1 && gunHasAnim(gun, 5) && (!begins || gun->anim == 5)) {
            sub_1B9E90(gun, 5);
        } else if (gun->unk60 == 1 && gunHasAnim(gun, 3)) {
            sub_1B9E90(gun, 3);
        } else if (gunHasAnim(gun, 4)) {
            sub_1B9E90(gun, 4);
        } else if (gunHasAnim(gun, 1)) {
            sub_1B9E90(gun, 1);
        } else if (gunHasAnim(gun, 3)) {
            sub_1B9E90(gun, 3);
            sub_1B6310(gun);
        }
    }
    if (gun->weapon == 21)
        gunSetState(gun, 11);
    if (mode->unk0C < 0.0001f && !(def->unk0C & 0x280))
        sub_1C0200(gun, held);
}

/* pull the trigger in a mode */
void sub_1C2AF0(HeldGun *held, Gun *gun, int which, int again, int hand)
{
    WeaponMode *mode = weaponMode(&off_4F9BAC[held->weapon], which);
    Chr *chr = dword_7B0C7C->prop->chr;
    if (dword_4E7944 < 1)
        return;
    gun->flags &= ~0x20;
    sub_142990();
    if (mode->flags & 0x100)
        return;
    if (gun->state == 7) {
        if (!sub_1B6D10(chr, held, which, again))
            return;
        gunSetState(gun, 1);
    }
    if (sub_12F70(8, gun, held, (which ? 1 : 0) | (again ? 2 : 0)))
        return;
    if (mode->flags & 0x10) {
        if (!(g_gameFlags & 0x4000) && again != 1)
            sub_1C0FA0(gun);
    } else {
        gun->fireMode = which;
        gun->unk60 = again;
        gun->hand = hand;
        held->unkF8 = mode->unk2C;
        sub_1C2090(gun, held, 0);
    }
}

/* the trigger of a gun; returns 0 while it is not pulled */
static int sub_1C2C00(Gun *gun, int hand)
{
    HeldGun *held = gun->owner;
    WeaponDef *def = &off_4F9BAC[held->weapon];
    int result = 0;
    float seconds = tickSeconds();
    int which = 0;
    int second = gun->mode == 1 && (def->unk0C & 0x1800);
    int looking = (dword_7B0C7C->flags >> 6) & 1;
    int button = 0;
    if (hand == 2 && sub_1B5880(gun)) {
        button = 1;
        if (dword_7B0C7C->gun[0].state == 3 || dword_7B0C7C->gun[0].state == 4 || dword_7B0C7C->gun[0].state == 5
            || dword_7B0C7C->gun[1].state == 3 || dword_7B0C7C->gun[1].state == 4 || dword_7B0C7C->gun[1].state == 5)
            return 0;
    }
    if (second || looking)
        which = 1;
    if ((padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[button])
        || ((def->unk0C & 0x40000) && (sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[button]) && gun->unkB8)) {
        result = 1;
        if (sub_1B7ED0(gun, hand, which, 0) || sub_1B5880(gun)) {
            if ((def->unk0C & 0x280) || sub_1B5880(gun))
                held->charge = 0.0f;
            held->heat = 0.0f;
            gun->unkB8 = 0;
            sub_1C2AF0(held, gun, which, 0, hand);
        } else if (def->unk0C & 0x80) {
            held->charge = 0.0f;
            held->heat = 0.0f;
            gun->unkB8 = 0;
        }
    } else if (sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[button]) {
        result = 1;
        addTo(&held->heat, seconds);
        if ((sub_1B7ED0(gun, hand, which, 1) || sub_1B5880(gun)) && !(def->unk0C & 0x200))
            sub_1C2AF0(held, gun, which, 1, hand);
    } else {
        gun->unkB8 = 1;
    }
    return result;
}

static __inline int canAct(void)
{
    if (dword_7DE30C != 8 && (!(dword_7B0C7C->flags & 0x8000) || (g_gameFlags & 0x40)) && dword_7B0C7C->state != 16 && !sub_179E70(dword_7B0C7C))
        return 1;
    return 0;
}
/* a gun that is ready, or being loaded. TICK and not tickSeconds(): with the function 3 instructions differ */
static void sub_1C2E80(Gun *gun, HeldGun *held, int hand)
{
    WeaponDef *def = &off_4F9BAC[held->weapon];
    Chr *chr = dword_7B0C7C->prop->chr;
    float seconds = TICK;
    if (canAct()) {
        if (dword_4E7944 >= 1) {
        if (!(g_gameFlags & 0x4000) && (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[13]))
            sub_1C0FA0(gun);
        if (!sub_1B8160(gun) && gun->state == 1 && (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[3])) {
            sub_1C1E10(dword_7B0C7C->prop->chr, held, gun, 1, hand);
        } else {
            if ((!sub_1B8160(gun) || (def->mode[0].flags & 0x10)) && dword_7B0C7C->gun[1].state != 10) {
                if (!sub_1B7CC0(gun) || (gun->anim != 25 && gun->anim != 26))
                    sub_1C2C00(gun, hand);
            }
            if (gun->state == 1) {
                int ammo = def->ammo;
                if (!(sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[0])
                    && !(sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[1]))
                    sub_1C1C00(gun);
                if (gun->fireMode == 1 && def->ammo2)
                    ammo = def->ammo2;
                if (held->weapon != -1 && ((held->unk10C && gun->unkAC) || (gun->flags & 0x20))) {
                    if (!held->ammo[ammo] && (sub_1B6C90(chr, held, gun->fireMode, 0)
                        || (!sub_1B6C90(chr, held, 1 - gun->fireMode, 0) && !(gun->flags & 0x20)))) {
                        if (gun->weapon != 30 || !gun->fireMode)
                            sub_1C1E10(dword_7B0C7C->prop->chr, held, gun, 0, hand);
                    }
                    gun->flags &= ~0x20;
                }
            }
        }
    }
    } else {
        sub_1C1C00(gun);
    }
    gun->stateTime += seconds;
    if (gun->state == 7)
        sub_1BC990(gun, held);
}

static __inline int thirdInUse(Player *player)
{
    Gun *gun = &player->gun[2];
    return gunIsMirror(gun) && gun->model && (gun->flags & 0x10);
}

/* one of the guns of the player for this tick: its place on the screen, the shots under way and its state; roll: how it swings after a hit (guess) */
void sub_1C3100(Gun *gun, float roll)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    HeldGun *held = gun->owner;
    float seconds = tickSeconds();
    Vec3 pos;
    int i;
    sub_1BC890(held);
    held->chr = chr;
    sub_E1200(&held->recoil, 4.0f);
    if (gun->weapon != -1) {
        WeaponMode *mode = weaponMode(&off_4F9BAC[gun->weapon], gun->fireMode);
        if ((mode->flags & 0x400) && gun->model) {
            Prop *model = gun->model;
            for (i = 0; i < model->numEmitters; i++)
                emitterDisable(propEmitter(model, i));
        }
    }
    if (held->sound >= 0 && sub_45540(held->sound)) {
        sub_1B8530(held, &pos, 1);
        sub_45610(held->sound, &pos);
    }
    if (gun->weapon != -1 && held->unk110 > 0) {
        WeaponDef *def = &off_4F9BAC[gun->weapon];
        WeaponMode *mode = weaponMode(def, gun->fireMode);
        held->unk110 -= dword_4E7944;
        if (held->unk110 <= 0 && mode->unk54 != -1) {
            sub_1C0110(gun, held, def, mode);
            held->unk110 = 0;
        }
    }
    if (dword_7B0C7C->state == 128 || dword_7B0C7C->state == 0x10000) {
        Prop *mount = chr->unkC14;
        Prop *mount2 = chr->unkC18;
        Unit *unit = mount->unit;
        Unit *unit2 = 0;
        if (mount2)
            unit2 = mount2->unit;
        if ((!sub_242EE0(unit->prop) && unit->state != 1) || dword_7B0C7C->state == 0x10000) {
            if (mount2 && dword_7B0C7C->state == 0x10000) {
                int buttons = sub_42760(dword_7B0C7C->num);
                if (buttons & 0x800) {
                    sub_244F30(mount2, unit2->gun, 0, 0, 4, chr);
                    unit2->unkB8 += dword_4E794C * 15.0f;
                }
                if (buttons & 0x400) {
                    sub_244F30(mount, unit->gun, 0, 0, 4, chr);
                    unit->unkB8 += dword_4E794C * 15.0f;
                }
            } else if (sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[0]) {
                sub_244F30(mount, unit->gun, 0, 0, 4, chr);
                unit->unkB8 += dword_4E794C * 15.0f;
            } else if (sub_42760(dword_7B0C7C->num) & dword_7B0C7C->controls.button[1]) {
                sub_244F30(mount, unit->gun, 1, 0, 4, chr);
                unit->unkB8 += dword_4E794C * 15.0f;
            }
        }
    }
    if (dword_7B0CC0 && gun->state && gun->model && gun->weapon != -1) {
        float zoom = (dword_7B0CC0->fov * 0.018181818f) * 0.81818181f;
        WeaponDef *def = &off_4F9BAC[gun->weapon];
        if (sub_1B7CC0(gun)) {
            Vec3 *eye = sub_C5C30();
            int wide = !S32(dword_7E71C8, 0x30) && S32(dword_7E71C8, 0x34) == 1;
            float turn;
            if (sub_1B5880(gun)) {
                sub_1B7490(&pos);
                gun->model->pos.x = pos.x;
                gun->model->pos.y = pos.y;
                gun->model->pos.z = pos.z;
            } else {
                Vec3 *place;
                if ((gun->hand == 1 && gun->weapon == dword_7B0C7C->gun[0].weapon) || (!gun->hand && gun->weapon == dword_7B0C7C->gun[1].weapon)) {
                    place = &def->unk1BC;
                    if (!wide)
                        place = &def->unk1A4;
                } else {
                    place = &def->unk1B0;
                    if (!wide)
                        place = &def->unk198;
                }
                gun->model->pos.x = dword_7B0C7C->unk178.x + place->x;
                gun->model->pos.y = dword_7B0C7C->unk178.y + place->y;
                gun->model->pos.z = dword_7B0C7C->unk178.z + place->z;
            }
            if (dword_7B0C7C->unkF68 < 0.0f)
                gun->model->pos.y -= def->unk1D0 * dword_7B0C7C->unkF68 * 0.01f;
            else
                gun->model->pos.y -= def->unk1D4 * dword_7B0C7C->unkF68 * 0.01f;
            if (dword_7B0C7C->unkF64 > 0.0f)
                gun->model->pos.x += def->unk1DC * dword_7B0C7C->unkF64 * 0.01f;
            else
                gun->model->pos.x += def->unk1D8 * dword_7B0C7C->unkF64 * 0.01f;
            gun->model->unk0C0 = ((dword_7B0C7C->unkF68 * def->unk1CC) * 25.0f) * zoom + def->unk48.x;
            turn = ((dword_7B0C7C->unkF64 * def->unk1C8 * (sub_1CDAE0() == 2 ? 2.0f : 1.0f)) * 25.0f) * zoom;
            gun->model->heading = def->unk48.y + 180.0f - turn;
            gun->model->unk0C8 = def->unk48.z - 2.0f + ((def->unk0C & 0x200000) ? 0.0f : roll);
            gun->model->pos.x += eye->x;
            gun->model->pos.y += eye->y;
            gun->model->pos.z += eye->z;
        } else {
            float factor = 1.0f;
            sub_12F70(11, gun, held, (int)&factor);
            gun->model->pos.x = dword_7B0C7C->unk178.x + (!gun->hand ? 0.0f - def->unk3C.x : def->unk3C.x);
            gun->model->pos.y = dword_7B0C7C->unk178.y + def->unk3C.y;
            gun->model->pos.z = dword_7B0C7C->unk178.z + def->unk3C.z;
            gun->model->unk0C0 = (dword_7B0C7C->unkF68 * 25.0f) * zoom + def->unk48.x + gun->unk6C;
            gun->model->heading = def->unk48.y + 180.0f - ((dword_7B0C7C->unkF64 * (sub_1CDAE0() == 2 ? 2.0f : 1.0f) * factor) * 25.0f) * zoom;
            gun->model->unk0C8 = def->unk48.z + roll - 2.0f;
        }
    }
    if (gun->unk58 && gun->model) {
        gun->unk58->pos.x = gun->model->pos.x;
        gun->unk58->pos.y = gun->model->pos.y;
        gun->unk58->pos.z = gun->model->pos.z;
        gun->unk58->unk0C0 = gun->model->unk0C0;
        gun->unk58->heading = gun->model->heading;
        gun->unk58->unk0C8 = gun->model->unk0C8;
        for (i = 0; i < gun->unk58->obj->model->numMatrices; i++)
            sub_1531D0(gun->unk58->obj->mtx + i * 16, gun->model->obj->mtx + 16);
    }
    gun->unkBC -= seconds * 0.75f;
    if (gun->unkBC < 0.0f)
        gun->unkBC = 0.0f;
    if (dword_4E7944 >= 1 && gun->state == 1 && gun->weapon != -1) {
        WeaponDef *def = &off_4F9BAC[gun->weapon];
        WeaponMode *mode = weaponMode(def, gun->fireMode);
        int *since = &gun->unkA8;       /* ticks, -1: not counted */

        if (*since != -1)
            *since += dword_4E7944;
        if (held->unkF8 > 0 && gun->unkA8 >= dword_4E8CEC * mode->unk30)
            sub_1C2090(gun, held, 0);
        if (!gun->unkAC && gun->unkA8 >= dword_4E8CEC * mode->unk0C && dword_4E7944 >= 1 && !(def->unk0C & 0x280))
            sub_1C0200(gun, held);
    }
    if (gun->shake > 0.1f && dword_4E7944 && (dword_7B0C7C->settings->flags & 0x50) == 0x50)
        sub_42B60(dword_7B0C7C->num, sub_42BF0(dword_7B0C7C->num) + (int)(gun->shake * 128.0f));
    if (gun->weapon == -1)
        gun->shake = 0.0f;
    else
        gun->shake *= dword_4ED3C0[weaponMode(&off_4F9BAC[gun->weapon], gun->fireMode)->shake].factor;
    weaponEvent(gun->weapon, 1, gun, held, 0);
    if (!sub_1B7CC0(gun) && gun->model) {
        for (i = 0; i < gun->model->obj->model->numMatrices; i++)
            sub_153240(gun->model->obj->mtx + i * 16);
    } else {
        weaponEvent(gun->weapon, 12, gun, held, 0);
    }
    gun->charging = 0;
    gun->unk68 = 0;
    if ((gun->state == 1 || gun->state == 6 || gun->state == 7) && !thirdInUse(dword_7B0C7C)) {
        if (!sub_1B8910(gun)) {
            sub_1BDAF0(gun, held);
            return;
        }
        if (chr->unk094 != chr->unk098) {
            if (dword_4FA128[chr->unk094].weapons[0] == dword_4FA128[chr->unk098].weapons[0]
                && dword_4FA128[chr->unk094].weapons[1] == dword_4FA128[chr->unk098].weapons[1])
                chr->unk098 = chr->unk094;
        }
        if (gun->weapon != -1 && gun->mode != dword_4FA128[chr->unk094].mode) {
            WeaponDef *def = &off_4F9BAC[gun->weapon];
            if (def->unk0C & 0x1800) {
                if ((def->unk0C & 0x800) || sub_1B6C90(chr, held, 1, 0)) {
                    sub_1BD600(gun);
                } else {
                    sub_1BA130(chr, sub_1BA8F0(chr, chr->unk094, 1));
                    sub_142880();
                }
            }
        }
    }
    if (gun->anim == 21 || gun->anim == 22)
        sub_1BD020(gun);
    switch (gun->state) {
    case 0:
        sub_1B8950(gun, held, gun->hand);
        break;
    case 1:
    case 7:
        sub_1C2E80(gun, held, gun->hand);
        if (gun->hand == 1 && (gun->anim == 40 || gun->anim == 42)) {
            if (sub_1B9D90(dword_7B0C7C) && gun->unkF0 > 0.5f && (dword_7B0C7C->gun[2].flags & 0x10)) {
                float at = gun->unkF0;
                Gun *gun0 = &dword_7B0C7C->gun[0];

                sub_1BF320(dword_7B0C7C, 0);
                sub_1B62D0(gun0, at);
            }
        }
        break;
    case 11: {
        int which = gun->fireMode;
        int hand = gun->hand;
        if (sub_1B7ED0(gun, hand, which, 1))
            sub_1C2AF0(held, gun, which, 1, hand);
        break;
    }
    case 12:
        sub_1C17B0(gun, held);
        break;
    case 9:
        sub_1C13C0(gun, held, gun->hand);
        break;
    case 10:
        sub_1C11C0(gun, held);
        break;
    case 8:
        sub_1C16E0(gun, held);
        break;
    case 2: {
        float part = gun->stateTime;
        if (dword_7B0C7C->state == 128) {
            gunSetState(gun, 3);
            break;
        }
        if (sub_1B7CC0(gun)) {
            if (gun->nextAnim == 20 || gun->nextAnim == 34)
                gunSetState(gun, 3);
        } else {
            if (gun->model) {
                gun->model->pos.y -= part * 0.4f;
                gun->model->unk0C0 += part * 60.0f;
            }
            gun->stateTime += seconds * 2.857143f;
            if (gun->stateTime >= 1.0f)
                gunSetState(gun, 3);
        }
        if (gun->state == 2 && sub_1B8910(gun))
            sub_1BD820(held, gun->hand, gun, chr, 1.0f - gun->unkF0);
        break;
    }
    case 6: {
        float part = 1.0f - gun->stateTime;
        if (gun->stateTime < 0.0f)
            part = 1.0f;
        if (dword_7B0C7C->state == 128) {
            gunSetState(gun, 3);
            break;
        }
        if ((padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[0])
            && (gun->weapon == 6 || (gun->weapon == 36 && gun->mode == 1))
            && ((sub_1B7CC0(gun) && (gun->anim == 19 || gun->anim == 33) && gun->unkF0 > 0.25f)
                || (!sub_1B7CC0(gun) && gun->stateTime > 0.25f))) {
            held->charge = 0.0f;
            gun->unkB8 = 0;
            held->heat = 0.0f;
            sub_1C2AF0(held, gun, 0, 0, gun->hand);
            gunSetState(gun, 1);
            break;
        }
        if (sub_1B7CC0(gun) && gun->model) {
            if (!gun->nextAnim)
                break;
            sub_1B9E90(gun, sub_1B9F90(gun));
        } else {
            if (gun->model) {
                gun->model->pos.y -= part * 0.4f;
                gun->model->unk0C0 += part * 60.0f;
            }
            gun->stateTime += seconds * 2.857143f;
            if (!(gun->stateTime >= 1.0f))
                break;
        }
        gunSetState(gun, 1);
        sub_1B7D70(dword_7B0C7C, gun);
        break;
    }
    case 3: {
        int weapon = sub_1B8860(gun);
        if (gun->hand == 1) {
            Gun *gun0 = &dword_7B0C7C->gun[0];
            if (gun0->weapon != -1 && (gun0->anim == 39 || gun0->anim == 40 || gun0->anim == 41 || gun0->anim == 42))
                sub_1B9E90(gun0, 10);
        }
        if (gun->weapon != -1) {
            WeaponDef *def = &off_4F9BAC[gun->weapon];
            if (def->ammo)
                held->unk90[def->ammo] = held->ammo[def->ammo];
            if (def->ammo2)
                held->unk90[def->ammo2] = held->ammo[def->ammo2];
        }
        for (i = 1; i < 44; i++) {
            int max = sub_1B58E0(i);
            chr->ammo[i] += held->ammo[i];
            if (chr->ammo[i] > max)
                chr->ammo[i] = max;
            held->ammo[i] = 0;
        }
        held->mode = 0;
        gun->mode = 0;
        if (held->prop) {
            propFree(held->prop);
            held->prop = 0;
        }
        if (gun->model)
            sub_1B7C50(gun, held);
        held->weapon = weapon;
        gun->weapon = weapon;
        chr->unk098 = chr->unk094;
        if (weapon < 0)
            gunSetState(gun, 0);
        else
            gunSetState(gun, 4);
        break;
    }
    case 5:
        gun->stateTime -= dword_4E794C / dword_4E8CEC;
        if (gun->stateTime <= 0.0f) {
            if (held->weapon == 34 && held->ammo[off_4F9BAC[34].ammo] + chr->ammo[off_4F9BAC[34].ammo] <= 0 && !sub_1B6950(chr, chr->unk098)) {
                gunSetState(gun, 3);
                sub_1BACA0(chr);
            } else {
                sub_1BD820(held, gun->hand, gun, chr, 0.0f);
            }
        }
        if (gun->model && !sub_1B7CC0(gun)) {
            gun->model->pos.y -= 0.4f;
            gun->model->unk0C0 += 60.0f;
        }
        break;
    }
}

static __inline int walks(Player *p) { if (p->state & 0x480E) return 1; return 0; }
/* the guns of the current player, each tick */
void sub_1C4400(void)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    float now = SINE_DEGREES((float)dword_7DE318);
    float before = SINE_DEGREES((float)(dword_7DE318 - dword_4E7944));
    int weapon = dword_7B0C7C->gun[1].weapon;
    float roll, sway;
    sub_1B9AF0();
    if (now >= 0.5f && before < 0.5f) {
        float most = 5.0f;
        if (chrHasTwoGuns(dword_7B0C7C->prop->chr))
            most = 2.0f;
        dword_7B0C7C->unkFB4 = (syncRand() * 2.3283064e-10f) * most;
    }
    roll = (now - 0.5f) * dword_7B0C7C->unkFB4;
    if (dword_7B0C7C->controller >= 0 && dword_7DE30C != 8) {
        if (sub_56E90())
            chr->unk094 = 0;
        else if (!dword_6D60A8) {
            int walking = walks(dword_7B0C7C);
            if (!(dword_7B0C7C->flags & 0x4000) && walking)
                sub_1BF140();
        }
    }
    if (dword_7B0C7C->unk148 > 0)
        dword_7B0C7C->unk174 += dword_7B0C7C->unk170 * 0.15f / dword_7B0C7C->unk148 * dword_4E794C;
    {
        float side = 0.017453292f * (dword_7B0C7C->unk174 * 360.0f);
        float height = 0.017453292f * (dword_7B0C7C->unk174 * 720.0f + 45.0f);
        sway = dword_7B0C7C->unk170 / MAX((float)dword_7B0C7C->unk148, 1.0f);
        dword_7B0C7C->unk178.x = SINE(side) * sway * 0.05f;
        dword_7B0C7C->unk178.y = SINE(height) * sway * 0.05f;
        dword_7B0C7C->unk178.z = 0.0f;
    }
    dword_7B0C7C->unkFB0 += tickSeconds();
    if (absFloat(dword_7B0C7C->unkF64) > 0.05f || absFloat(dword_7B0C7C->unkF68) > 0.15f || sway > 0.02f) {
        dword_7B0C7C->unkFB0 = 0.0f;
    } else if (dword_7B0C7C->unkFB0 > 7.0f && weapon != -1) {
        float chance = off_4F9BAC[weapon].unk1E0;
        int anim = syncRand() * 2.3283064e-10f < chance ? 11 : 12;
        int idle0 = 0, idle1 = 0;
        if (!dword_7B0C7C->gun[0].state || dword_7B0C7C->gun[0].anim == 10)
            idle0 = 1;
        if (!dword_7B0C7C->gun[1].state || dword_7B0C7C->gun[1].anim == 10)
            idle1 = 1;
        if (idle0 && idle1 && sub_1B9EB0(&dword_7B0C7C->gun[1], anim) && (!dword_7B0C7C->gun[0].state || sub_1B9EB0(&dword_7B0C7C->gun[0], anim))) {
            sub_1B9E90(&dword_7B0C7C->gun[1], anim);
            if (dword_7B0C7C->gun[0].state)
                sub_1B9E90(&dword_7B0C7C->gun[0], anim);
            dword_7B0C7C->unkFB0 = 0.0f;
        }
    }
    if (!dword_75A020 && dword_759ED0 > 0.0f)
        dword_759ED0 -= tickSeconds() * 2.0f;
    if (dword_759ED0 <= 0.001f && !(g_gameFlags & 0x40000000) && dword_7DE318 > 10) {
        sub_1C3100(&dword_7B0C7C->gun[1], roll);
        sub_1C3100(&dword_7B0C7C->gun[0], roll);
        sub_1C3100(&dword_7B0C7C->gun[2], roll);
    }
    if (dword_7B0C7C->unkE84 && !dword_7B0C7C->gun[1].state && !dword_7B0C7C->gun[0].state)
        dword_7B0C7C->unkE84->flags &= ~1;
    if (dword_7B0C7C->gun[1].state == 4)
        sub_1BDFD0(&dword_7B0C7C->gun[1], &chr->gun[1], 1);
    if (dword_7B0C7C->gun[0].state == 4 && (dword_7B0C7C->gun[1].weapon == -1 || sub_1B8910(&dword_7B0C7C->gun[1])))
        sub_1BDFD0(&dword_7B0C7C->gun[0], &chr->gun[0], 0);
    if (dword_7B0C7C->gun[2].state == 4)
        sub_1BDFD0(&dword_7B0C7C->gun[2], &dword_7B0C7C->unkD0C, 2);
    if (dword_7B0C7C->unkE84) {
        sub_1BF410(&dword_7B0C7C->gun[1]);
        sub_1BF410(&dword_7B0C7C->gun[0]);
        sub_1BF410(&dword_7B0C7C->gun[2]);
    }
    chr->unkB4C += dword_4E794C / dword_4E8CEC;
}
