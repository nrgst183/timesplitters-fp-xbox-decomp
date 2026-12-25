#include <string.h>
#include <math.h>
#include "types.h"
#include "actors.h"
#include "level.h"
#include "weapons.h"
#include "game.h"
#include "effects.h"
#include "sound.h"
#include "text.h"
#include "menu.h"
#include "net.h"
#include "maths.h"
#include "random.h"
#include "system.h"
#include "rooms.h"
#include "physics.h"
#include "../d/projectile.h"
#include "pickuplook.h"
#include "paths.h"
#include "model.h"
#include "scenes.h"
#include "sections.h"
#include "propcalls.h"
#include "matchvars.h"
#include "chrcalls.h"
#include "gamecalls.h"
#include "netcalls.h"
#include "worldcalls.h"
#include "contact.h"
#include "../d/fx.h"

/* 0xBDA30-0xC2D40: pick-ups: guns, ammunition, health, armour, keys, the powers of the arcade games, and the bags and bases of the team
   games. From 0xBE090 on a character takes one: sub_C1360 is the way in; the functions behind it return 1 when the pick-up was taken and set *used
   when the other machines have to be told. The names are guesses. */

extern int   dword_732E6C;              /* how many pick-ups lie around */
extern float dword_4DB948[], dword_4DB978[];    /* share of the full health or armour by Pickup.type */

int   sub_6BEC0(int weapon);
void  sub_11F510(ChrFx *f), sub_11F540(ChrFx *f), sub_11F570(ChrFx *f), sub_125EE0(ChrFx *f);
int   sub_2B26F0(Prop *item);
int   sub_35C690(int slot, int value);
int   sub_35B140(Prop *item, Prop *user);
int   sub_35D010(Prop *item, Prop *user);
void  sub_33EF90(Prop *item, Prop *user);
int   sub_1BFEC0(Chr *chr, int ammo, int before);
void  sub_1BA1B0(Chr *chr);
void  pathFreeTempNode(int node);
int   sub_12F50(int weapon);
void  sub_34FF30(Prop *p);
void  sub_3581B0(Prop *item, Prop *owner, int part, Chr *chr, HeldGun *gun, Prop *p, int node);
int   sub_9D3B0(Vec3 *pos, int area, int flags);
int sub_358160(void);

/* text of a kind of ammunition; the record at 0x8C of an AmmoDef is a Callback */
#define AMMO_NAME(ammo) S32(&dword_4EA3F8[ammo], 0x8C)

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

/* nodes made while the game runs */
#define IS_TEMP_NODE(n) ((n) >= 8350 && (n) < 8370)

static __forceinline Emitter *propEmitter(Prop *p, int i)
{
    if (i < p->numEmitters)
        return p->emitters[i];
    return dword_7AD288;
}

extern PickupLook unk_4DBA38[12], byte_4DBE28[12], byte_4DC218[5], unk_4DC3C0[4], byte_4DC510[1], unk_4DC568[1], unk_4DC668[3], unk_4DC768[10];

#define PRELOAD(looks) for (i = 0; i < (int)(sizeof(looks) / sizeof(looks[0])); i++) sub_6B2D0((Callback *)&looks[i])

/* 120 pick-ups of 216 bytes */

#define AMMO_LOOK(ammo) (&FIELD(PickupLook, &dword_4EA3F8[ammo], 0x8C))


void  sub_120600(ChrFx *f, int a, float b);
int   sub_35DE70(Prop *);
int   sub_358130(void);
void  sub_35B570(Prop *p);
int   sub_31310(Prop *);
NamedObj *sub_160AC0(int name);
short *sub_6B6E0(int kind, int);

static int     dword_732E68;
static int     dword_732E34;
extern Pickup  unk_7B0D20[30];                  /* dropped ones */
extern int     dword_7B2700[30], dword_7B2680[30];
extern float   dword_732E0C[10];
extern Fx     *dword_732E38[10];
extern int     dword_4DCAB0[];

static __inline float bob(Pickup *k)
{
    return dword_7A38A0[(int)((dword_7DE318 * 0.035f + k->bob * 6.2831855f) * 325.94931f + 0.5f) & 0x7FF] * 0.075f;
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static void sub_C09B0(Prop *bag, Chr *chr, Prop *base);

static __forceinline int playWith(int sound, Vec3 *pos, int flags)
{
    SoundRequest request;
    sub_45390(&request);
    request.hasPos = 1;
    request.flags |= flags;
    request.id = sound;
    request.pos.x = pos->x;
    request.pos.y = pos->y;
    request.pos.z = pos->z;
    return sub_45820(&request);
}

/* how high a character is now */
static __forceinline float chrHeight(Prop *p, Chr *chr)
{
    if (p->player)
        return (p->player->flags & 0x10) ? p->player->crouchHeight : p->player->height;
    return (chr->flags24 & 2) ? dword_53A3C8[chr->type48].unk20 : dword_53A3C8[chr->type48].unk1C;
}

PickupRule *sub_BDA30(int i) { return &dword_4DB9A8[i]; }

void sub_BDA40(PickupRule *dst, PickupRule *src)
{
    dst->flags = src->flags;
    dst->reach = src->reach;
    dst->above = src->above;
    dst->below = src->below;
    dst->seconds = src->seconds;
    dst->unk14[0] = src->unk14[0];
    dst->unk14[1] = src->unk14[1];
    dst->unk14[2] = src->unk14[2];
    dst->door = src->door;
}

int sub_BDA80(int id)
{
    int i;
    for (i = 0; i < 12; i++)
        if (id == byte_4DBE28[i].id)
            return i;
    return -1;
}

/* loads the models of all pick-ups but guns and ammunition */
void sub_BDAB0(void)
{
    int i;
    PRELOAD(unk_4DBA38);
    PRELOAD(byte_4DBE28);
    PRELOAD(byte_4DC218);
    PRELOAD(unk_4DC3C0);
    PRELOAD(unk_4DC668);
    PRELOAD(unk_4DC768);
    sub_6B2D0((Callback *)byte_4DC510);
    sub_6B2D0((Callback *)unk_4DC568);
}

void pickupsFree(void)
{
    if (!dword_6B7AA8)
        g_pickups = 0;
}

void pickupsClearPlayer(int player)
{
    int i;
    for (i = 0; i < g_numPickups; i++)
        g_pickups[i].taken[player] = 0;
}

/* the key of that kind */
Prop *sub_BDBD0(int type)
{
    int i;
    for (i = 0; i < g_numPickups; i++) {
        Pickup *k = &g_pickups[i];
        if (k->kind == 0x200 && k->type == type)
            return k->prop;
    }
    for (i = 0; i < 30; i++) {
        Pickup *k = &unk_7B0D20[i];
        if (dword_7B2700[i] && k->kind == 0x200 && k->type == type)
            return k->prop;
    }
    return 0;
}

/* a mine that was picked up */
int sub_BDC40(Pickup *k, int unused)
{
    if ((k->unk40 == 33 || k->unk40 == 32) && (k->unk10 & 1) && k->mine) {
        k->mine->prop = 0;
        sub_DC550(k->mine);
        k->mine = 0;
    }
    return 1;
}

/* a pick-up is freed */
void sub_BDC90(Prop *p, void *unused)
{
    Pickup *k;
    if (p && (k = p->pickup) != 0) {
        struct Projectile *mine = k->mine;
        if (mine) {
            mine->prop = 0;
            k->mine = 0;
            sub_DC550(mine);
        }
        if (k->unk10 & 1) {
            dword_7B2700[k->unk08] = 0;
            if (k->node != -1) {
                if (IS_TEMP_NODE(k->node))
                    pathFreeTempNode(k->node);
                if (k->kind == 2)
                    sub_35DE70(p);
            } else if (IS_TEMP_NODE(k->unk9C))
                pathFreeTempNode(k->unk9C);
            k->unk9C = -1;
            k->node = -1;
        }
        k->prop = 0;
    }
}

/* one that disappears after a while: 1 when it is gone */
static int sub_BDD50(Prop *p)
{
    Pickup *k = p->pickup;
    if (p->state) {
        float left, length;
        p->unk1A4 -= dword_4E7944;
        left = (float)p->unk1A4;
        length = dword_4E8CEC * 1.5f;
        if (left <= length) {
            objSetTint(p->obj, 15, -1, -1, (unsigned char)((left * 127.0f) / length));
            if (k->kind == 2)
                g_pathNodes[k->unk9C].flags &= ~0x200000;
        }
        if (p->unk1A4 <= 0) {
            if (k->kind == 0x400)
                sub_2B26F0(p);
            propFree(p);
            return 1;
        }
    }
    return 0;
}

/* a weapon */
static int sub_BE090(Prop *p, Prop *user, int *used)
{
    Pickup *k = p->pickup;
    Chr *chr = user->chr;
    int taken;
    if (k->type > 0 && k->type < 70)
        sub_6BEC0(k->type);
    if ((chr->unk044 == 1 && (off_4F9BAC[k->type].unk0C & 2)) || !chr->unk044) {
        if (k->taken[chr->index] == 0) {
            taken = chr->index >= g_numPlayers;
            taken += sub_1BA220(chr, k->unk40, k->unk44);
            taken += sub_1BA220(chr, k->unk48, k->unk4C);
            if (!chr->unk54C[k->type] || taken || (netIsActive() && user->player && user->player->controller < 0)) {
                sub_1BFCA0(chr, k->type);
                *used = 1;
                k->taken[chr->index] = dword_4E8CEC * 5;
                return 1;
            }
        }
    }
    return 0;
}

/* tells everybody that a team has its own bag back */
static void sub_BE1D0(Chr *chr)
{
    int i;
    statAdd(39, chr->index, 1.0f);
    for (i = 0; i < g_numPlayers; i++)
        if (g_players[i].prop->chr->team == chr->team && i != chr->index)
            sub_CF4D0((int *)&g_players[i], sub_3D7B0(6404));
    if (chr->index < g_numPlayers)
        sub_CF4D0((int *)&g_players[chr->index], sub_3D7B0(6405));
    sub_164A30(chr->team + 12);
}

GunDef *sub_BE850(int i) { return &dword_4DDAE8[i]; }

PickupLook *sub_BE860(int kind, int type)
{
    if (type >= 0) {
        switch (kind) {
        case 2:
            return (PickupLook *)&dword_4FB190[type];
        case 8:
            return &unk_4DBA38[type];
        case 16:
            return &byte_4DBE28[type];
        case 64:
            type = sub_1B99B0(type);
            if (type > 0 && type < 44)
                return AMMO_LOOK(type);
            break;
        case 1:
            return &byte_4DC218[type];
        case 32:
            return &unk_4DC668[type];
        case 128:
            return &unk_4DC3C0[type];
        case 0x200:
            return (PickupLook *)&dword_4DDAE8[type];
        case 0x400:
            return &byte_4DC510[type];
        case 0x100: case 0x1000:
            return &unk_4DC768[type];
        case 0x800:
            return unk_4DC568;
        }
    }
    return 0;
}

/* 1 for the one that is made while the game runs (?), and in story mode */
static __inline int madeByLevel(Prop *p)
{
    return byte_7DE455 == 10 || (p->pickup->unk10 & 1);
}

/* The glow of a teleporter, Fx type 95 */
static void sub_BDE20(Prop *p)
{
    Pickup *k = p->pickup;
    Vec3 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    objSetTint(p->obj, 15, -1, 2, 0);
    if (dword_4E7944) {
        float dt = 1.0f / dword_4E8CEC;
        Fx **fx;
        k->unkCC -= dt * dword_4E794C;
        if (k->unkCC < 0.0f) {
            k->unkCC = randomFloat() * 0.4f + 0.7f;
            if (k->fx)
                fxSetConeAngle(k->fx, 0.0f);
        }
        fx = &k->fx;
        if (*fx && ((*fx)->coneAngle < 0.01f || (k->unk10 & 2))) {
            fxSetConeAngle(*fx, 0.0f);
            (*fx)->handle = 0;
            *fx = 0;
        }
        if (g_roomVisible[p->roomNum] && !(k->unk10 & 2)) {
            if (!*fx) {
                Vec3 pos, dir;
                Vec3 off;
                off.x = p->pos.x + 0.23f;
                off.y = p->pos.y + 2.0f;
                off.z = p->pos.z + 0.12f;
                pos.x = p->centre.x + off.x;
                pos.y = p->centre.y + off.y;
                pos.z = p->centre.z + off.z;
                dir.x = ((randomFloat() - 0.5f) * 0.3f);
                dir.y = ((randomFloat() - 0.5f) * 0.3f);
                dir.z = ((randomFloat() - 0.5f) * 0.3f);
                *fx = sub_1006D0(fx, 95, 0x20080000, &pos, &dir, &zero, 0, -3.4028235e38f);
                fxSetConeAngle(*fx, 8.0f);
                S32((*fx)->data, 0xFA4) = dword_4DCAB0[k->type];
            }
        } else if (*fx)
            fxSetConeAngle(*fx, 0.0f);
    }
}

/* may this character take it? */
static int sub_BE180(Prop *user, Prop *p)
{
    Chr *chr = user->chr;
    Pickup *k = p->pickup;
    if (user->player && user->player->state == 0x400)
        return 0;
    if (chr->flags24 & 8)
        return 0;
    if (byte_7DE455 != 10 && (chr->unk044 == 3 || chr->unk044 == 2) && k->kind != 0x100)
        return 0;
    return 1;
}


#define SINE_INDEX(angle) (int)((angle) * 325.94931f + 0.5f)
#define SINE(angle)   dword_7A38A0[SINE_INDEX(angle) & 0x7FF]
#define COSINE(angle) dword_7A38A0[(SINE_INDEX(angle) + 512) & 0x7FF]

static __inline unsigned int packColour(unsigned int a, unsigned int r, unsigned int g, unsigned int b)
{
    return (a << 24) | (r << 16) | (g << 8) | b;
}

/* a ring where a pick-up comes back */
void sub_BEA30(Vec3 *pos, int room)
{
    Vec3 zero;
    int i;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    if (dword_732E38[dword_732E34])
        fxFree(dword_732E38[dword_732E34]);
    dword_732E0C[dword_732E34] = 0.0f;
    dword_732E38[dword_732E34] = sub_1001D0(&dword_732E38[dword_732E34], 23, 0, &zero);
    if (dword_732E38[dword_732E34]) {
        FxGroup *ring = dword_732E38[dword_732E34]->data;
        Vec3 bright;
        switch (localRand() & 3) {
        case 0:
        case 3:
            bright.x = 127.0f;
            bright.y = 60.0f;
            bright.z = 30.0f;
            break;
        case 1:
            bright.x = 100.0f;
            bright.y = 100.0f;
            bright.z = 30.0f;
            break;
        case 2:
            bright.x = 30.0f;
            bright.y = 30.0f;
            bright.z = 127.0f;
            break;
        }
        ring->angle = 0.0f;
        for (i = 0; i < dword_732E38[dword_732E34]->time; i++) {
            float t = (float)i / dword_732E38[dword_732E34]->time;
            /* each part is cut to a whole number before the next one is drawn; with the 24 bits of the game the result would be the same later */
            unsigned int blue = (unsigned int)(bright.x - (syncRand() * 2.3283064e-10f) * 10.0f);
            unsigned int green = (unsigned int)(bright.y - (syncRand() * 2.3283064e-10f) * 10.0f);
            unsigned int red = (unsigned int)(bright.z - (syncRand() * 2.3283064e-10f) * 10.0f);
            float turn = t * t * t * 360.0f, opening;
            ring->pos[i].x = COSINE(turn * 0.017453292f) * 0.85f;
            ring->pos[i].y = 0.0f;
            ring->pos[i].z = SINE(turn * 0.017453292f) * 0.85f;
            opening = (1.0f - t) * 60.0f;
            ring->spin[i] = opening * 0.017453292f;
            ring->colour[i] = packColour(127, red, green, blue);
        }
        sub_153240(&ring->place);
        ring->place.m[3][0] = pos->x;
        ring->place.m[3][1] = pos->y;
        ring->place.m[3][2] = pos->z;
        ring->place.m[0][0] = 0.11f;
        ring->place.m[1][1] = 1.0f;
        ring->place.m[2][2] = 0.11f;
    }
    dword_732E34++;
    if (dword_732E34 >= 10)
        dword_732E34 = 0;
}

float sub_BE990(Prop *p)
{
    PickupLook *look = sub_BE860(p->pickup->kind, p->pickup->type);
    float height;
    if (madeByLevel(p))
        height = look->height;
    else
        height = look->height2;
    return height;
}

float sub_BE9E0(Prop *p)
{
    PickupLook *look = sub_BE860(p->pickup->kind, p->pickup->type);
    float scale;
    if (madeByLevel(p))
        scale = look->scale;
    else
        scale = look->scale2;
    return scale;
}

/* The rings grow and turn for 3.5 seconds */
void sub_BED40(void)
{
    int i;
    Mtx turn, size;
    for (i = 0; i < 10; i++) {
        float dt = 1.0f / dword_4E8CEC;
        dt *= dword_4E794C;
        if (dword_732E38[i]) {
            void *m = dword_732E38[i]->data;
            float angle = dt * 600.0f;
            sub_153440(&turn, angle * 0.017453292f);
            sub_153600(&size, dt * 0.48f + 1.0f, 1.0f, dt * 0.48f + 1.0f);
            sub_153650(m, &size);
            sub_153650(m, &turn);
            dword_732E0C[i] += dt;
            if (dword_732E0C[i] > 3.5f) {
                fxFree(dword_732E38[i]);
                dword_732E38[i] = 0;
            }
        }
    }
}

void sub_BEE40(void) { propSetHandler(0x40, 1, sub_BDC90); }

void sub_BEE60(void)
{
    int i;
    memset(g_pickups, 0, 120 * sizeof(Pickup));
    memset(unk_7B0D20, 0, sizeof(unk_7B0D20));
    memset(dword_7B2700, 0, sizeof(dword_7B2700));
    memset(dword_7B2680, 0, sizeof(dword_7B2680));
    g_numPickups = 0;
    dword_732E6C = 0;
    dword_732E68 = 0;
    dword_732E34 = 0;
    for (i = 0; i < 10; i++)
        dword_732E38[i] = 0;
}

void pickupsInit(void)
{
    g_pickups = memAlloc(120 * sizeof(Pickup), 1);
    sub_BEE60();
}

/* a pick-up comes back */
void sub_BEF00(Prop *p)
{
    Pickup *k = p->pickup;
    if (sub_358130())
        return;
    sub_35B570(p);
    p->flags |= 0x63;
    if (k && p->kind == 0x40) {
        if (k->unk10 & 8) {
            p->pos.x = k->home.x;
            p->pos.y = k->home.y;
            p->pos.z = k->home.z;
            p->centre.x = p->unk1B4.x;
            p->centre.y = p->unk1B4.y;
            p->centre.z = p->unk1B4.z;
            p->unk0C0 = k->homeRot.x;
            p->heading = k->homeRot.y;
            p->unk0C8 = k->homeRot.z;
            k->unk10 &= ~8;
        }
        if (k->kind != 1)
            k->holder = 0;
        if (!(k->unk10 & 1) && (k->kind == 1 || k->kind == 2 || k->kind == 8 || k->kind == 16 || k->kind == 64)) {
            Vec3 pos;
            pos.x = k->home.x;
            pos.y = k->home.y;
            pos.z = k->home.z;
            if (k->kind == 16)
                pos.y += 0.5f;
            p->pos.x = pos.x;
            p->pos.y = pos.y;
            p->pos.z = pos.z;
            p->centre.x = p->unk1B4.x;
            p->centre.y = p->unk1B4.y;
            p->centre.z = p->unk1B4.z;
            p->unk0C0 = k->homeRot.x;
            p->heading = k->homeRot.y;
            p->unk0C8 = k->homeRot.z;
            if (byte_7DE455 != 10 && g_roomVisible[p->roomNum])
                sub_BEA30(&pos, p->roomNum);
        }
    }
}

/* moves a pick-up that lies around */
static void sub_BF080(Prop *p)
{
    Pickup *k = p->pickup;
    PickupLook *look = sub_BE860(k->kind, k->type);
    if (k->kind == 0x100 || k->kind == 0x1000)
        sub_BDE20(p);
    if (k->unk10 & 4) {
        p->flags &= ~1;
        objSetFade(p->obj, 1.0f, 127, 127, 127);
    }
    if (byte_7DE455 != 10 && (!(k->unk10 & 1) || k->kind == 0x400)) {
        if (look->flags & 2) {
            p->heading += dword_4E794C * 2.0f;
            if (p->heading >= 360.0f)
                p->heading -= 360.0f;
        }
        if (k->kind == 0x800) {
            Prop *q = k->unkD4;
            q->heading += dword_4E794C * 2.0f;
            if (q->heading >= 360.0f)
                q->heading -= 360.0f;
            q->pos.y = k->home.y + bob(k) + 1.0f;
        }
        if (look->flags & 4)
            p->pos.y = k->home.y + bob(k);
    } else if (p->hitPos.y != 0.0f) {
        int i;
        for (i = 0; i < dword_4E7944; i++) {
            p->heading += p->hitPos.y;
            p->hitPos.y -= p->hitPos.y * 0.01f;
        }
        if (absf(p->hitPos.y) < 0.01f)
            p->hitPos.y = 0.0f;
    }
    if ((p->flags & 1) && !(p->flags & 0x100)) {
        float scale = sub_BE9E0(p);
        if (scale != 1.0f) {
            int i;
            for (i = 0; i < p->obj->model->numMatrices; i++)
                sub_153600(p->obj->mtx + i * 16, scale, scale, scale);
        }
    }
}

/* a pick-up is gone: it comes back after a while, or stays with who has it */
void sub_BF360(Prop *p)
{
    Pickup *k = p->pickup;
    if (k->unk9C >= 0)
        g_pathNodes[k->unk9C].flags &= ~0x200000;
    dword_732E6C--;
    if (k->kind != 1 && k->kind != 0x200 && !(k->unk10 & 1) && !p->state) {
        float seconds;
        if (!k->rule || !(k->rule->flags & 0x20)) {
            p->flags &= ~0x63;
            k->unk10 &= ~8;
            p->flags &= ~0xC000;
        }
        if (byte_7DE455 == 3 && dword_79094C != 100)
            seconds = 10.0f;
        else if (byte_7DE455 == 10 && !(g_gameFlags & 0x40))
            seconds = k->rule->seconds;
        else if (k->rule)
            seconds = k->rule->seconds;
        else if (k->kind == 0x80)
            seconds = 90.0f;
        else if (netIsActive()) {
            if (g_numPlayers >= 12)
                seconds = 10.0f;
            else if (g_numPlayers >= 8)
                seconds = 20.0f;
            else
                seconds = 0.0f;
        } else
            seconds = 30.0f;
        if (seconds > 0.0f)
            sub_1654A0(0, seconds, (int)p, (void (*)(int))sub_BEF00);
    } else if (k->kind == 1 || k->kind == 0x200) {
        if (IS_TEMP_NODE(k->node))
            pathFreeTempNode(k->node);
        else if (IS_TEMP_NODE(k->unk9C))
            pathFreeTempNode(k->unk9C);
        k->node = k->unk9C = -1;
        p->flags |= 0x80;
        k->flags = 4;
        p->flags &= ~2;
        p->flags018 |= 2;
    }
    sub_2345D0(p);
}

/* health */
static int sub_BF520(Prop *user, Prop *p, int *used)
{
    Pickup *k = p->pickup;
    Chr *chr = user->chr;
    Vec3 pos;
    if (!(user->maxHealth > user->health) && !(k->unk10 & 0x10))
        return 0;
    sub_45CF0(chr, &pos);
    sub_BF360(p);
    chr->flags28 |= 4;
    user->health += dword_4DB948[k->type] * user->maxHealth;
    if (user->health > user->maxHealth)
        user->health = user->maxHealth;
    if (user->player)
        playAt(3385, &pos);
    statAdd(34, chr->index, 1.0f);
    *used = 1;
    return 1;
}

/* armour */
static int sub_BF620(Prop *p, Prop *user, int *used)
{
    Chr *chr = user->chr;
    Pickup *k = p->pickup;
    Vec3 pos;
    sub_45CF0(chr, &pos);
    if (dword_4DB978[k->type] * chr->maxArmour - chr->armour > 1.1920929e-7f || (netIsActive() && user->player && user->player->controller < 0)
        || (k->unk10 & 0x10)) {
        sub_BF360(p);
        chr->flags28 |= 0x10;
        chr->armour = chr->armour > dword_4DB978[k->type] * chr->maxArmour ? chr->armour : dword_4DB978[k->type] * chr->maxArmour;
        if (user->player)
            playAt(3386, &pos);
        statAdd(35, chr->index, 1.0f);
        *used = 1;
        return 1;
    }
    *used = 0;
    return 0;
}

/* one of the four powers */
static int sub_BF740(Prop *user, Prop *p, int *used)
{
    char text[256];
    Vec3 pos;
    Pickup *k = p->pickup;
    Chr *chr = user->chr;
    int sound = 3386;
    float volume;
    sub_45CF0(chr, &pos);
    switch (k->type) {
    case 3:
        if (!(chr->fx.flags & 0x800)) {
            if (user->player) {
                sub_3D7F0(text, sub_3D7B0(5729), "s", sub_3D7B0(2673));
                sub_12D350(user->player->controller, 2, text, 0.0f);
            }
            sub_11F570(&chr->fx);
        } else {
            *used = 0;
            return 0;
        }
        break;
    case 1:
        if (!(chr->fx.flags & 0x1000)) {
            if (user->player) {
                sub_3D7F0(text, sub_3D7B0(5729), "s", sub_3D7B0(2672));
                sub_12D350(user->player->controller, 2, text, 0.0f);
            }
            sub_11F540(&chr->fx);
            sound = 3432;
        } else {
            *used = 0;
            return 0;
        }
        break;
    case 2:
        if (!(chr->fx.flags & 0x400)) {
            if (user->player) {
                sub_3D7F0(text, sub_3D7B0(5729), "s", sub_3D7B0(2674));
                sub_12D350(user->player->controller, 2, text, 0.0f);
            }
            sub_11F510(&chr->fx);
        } else {
            *used = 0;
            return 0;
        }
        break;
    case 0:
        if (!(chr->fx.flags & 0x10)) {
            if (user->player) {
                sub_3D7F0(text, sub_3D7B0(5729), "s", sub_3D7B0(2671));
                sub_12D350(user->player->controller, 2, text, 0.0f);
            }
            sub_125EE0(&chr->fx);
            sound = 3431;
        } else {
            *used = 0;
            return 0;
        }
        break;
    }
    sub_BF360(p);
    volume = user->player ? 50.0f : 20.0f;
    {
        SoundRequest request;
        sub_45390(&request);
        request.range = volume;
        request.pos.x = pos.x;
        request.pos.y = pos.y;
        request.hasPos = 1;
        request.id = sound;
        request.pos.z = pos.z;
        sub_45820(&request);
    }
    *used = 1;
    return 1;
}

/* a key or another thing that is carried */
static int sub_BFA30(Prop *p, Prop *user, int *used)
{
    Pickup *k = p->pickup;
    Chr *chr = user->chr;
    Vec3 pos;
    sub_45CF0(chr, &pos);
    if (!chrHitsFind(&chr->hits, 0x200, k->type)) {
        ChrHit *hit = chrHitsAdd(&chr->hits, p);
        if (user->player) {
            sub_12D350(user->player->controller, byte_7DE455 != 10 ? 3 : 2, strFormat("%s %s", sub_3D7B0(6396), sub_3D7B0(*hit->info)), 0.0f);
            sub_BF360(p);
            playAt(3385, &pos);
            p->flags &= ~1;
        }
        *used = 1;
        return 1;
    }
    return 0;
}

/* ammunition of one or two kinds */
static int sub_BFB40(Prop *p, Prop *user, int *used, int *gone)
{
    Pickup *k = p->pickup;
    Chr *chr = user->chr;
    int shown = 0, taken;
    Vec3 pos;
    if (k->unk10 & 0x10)
        taken = 1;
    else
        taken = 0;
    if (k->unk48 > 0 && k->unk48 < 44 && k->unk4C > 0) {
        int before = chr->ammo[k->unk48];
        int n = sub_1BA220(chr, k->unk48, k->unk4C);
        taken += n;
        if (n || (k->unk10 & 0x10))
            shown = sub_1BFEC0(chr, k->unk48, before);
    }
    if (k->unk40 > 0 && k->unk40 < 44 && k->unk44 > 0) {
        int before = chr->ammo[k->unk40];
        int n = sub_1BA220(chr, k->unk40, k->unk44);
        taken += n;
        if (n || (k->unk10 & 0x10))
            shown += sub_1BFEC0(chr, k->unk40, before);
    }
    if (taken) {
        if (k->unk40 == 33 || k->unk40 == 32) {
            sub_BDC40(k, 1);
            *gone = 1;
        }
        sub_BF360(p);
        if (user->player && ((k->unk40 > 0 && k->unk40 < 44) || (k->unk48 > 0 && k->unk48 < 44)) && !shown) {
            sub_45CF0(chr, &pos);
            sub_217B0(3384, &pos);
            if (k->unk40 > 0 && k->unk40 < 44 && k->unk44 > 0) {
                char *text;
                if (k->unk40 == 33 || k->unk40 == 32)
                    text = strFormat("%s %s", sub_3D7B0(6397), sub_3D7B0(AMMO_NAME(k->unk40)));
                else
                    text = strFormat("%s %s", sub_3D7B0(6396), sub_3D7B0(AMMO_NAME(k->unk40)));
                sub_12D350(user->player->controller, 2, text, 0.0f);
            }
            if (k->unk48 > 0 && k->unk48 < 44 && k->unk4C > 0) {
                char *text = strFormat("%s %s", sub_3D7B0(6396), sub_3D7B0(AMMO_NAME(k->unk48)));
                sub_12D350(user->player->controller, 2, text, 0.0f);
            }
        }
        statAdd(36, chr->index, 1.0f);
        *used = 1;
        return 1;
    }
    return 0;
}

/* sound of a bag that goes back */
static void sub_BFDA0(Vec3 *pos)
{
    playAt(3437, pos);
}

/* throws a bag to a node */
void sub_BFDF0(Prop *p, int node)
{
    Pickup *k = p->pickup;
    PickupLook *look = sub_BE860(k->kind, k->type);
    PathNode *n;
    p->parent = 0;
    p->unk128 = 0;
    p->node = -1;
    p->unk0C0 = look->rot.x;
    p->heading = 0.0f;
    p->unk0C8 = look->rot.z;
    k->thrower = 0;
    p->unk032 = 2;
    p->flags &= ~0x40000000;
    p->obj->shownParts = 0;
    sub_966E0(p->obj, 0, 0.0f);
    k->flags = 2;
    p->flags |= 0x63;
    k->unk9C = node;
    n = pathGetNode(node);
    if (k->kind == 1) {
        if (k->unk9C != k->unk3C)
            p->flags |= 0x80;
        else
            p->flags &= ~0x80;
        k->node = k->unk9C;
    }
    n->flags |= 0x200000;
    p->pos.x = k->target.x = n->pos.x;
    p->pos.y = k->target.y = n->pos.y + sub_BE990(p);
    p->pos.z = k->target.z = n->pos.z;
    k->flightTime = 0;
    p->unk0B4 = 0.0f;
    p->unk0BC = 0.0f;
    p->unk0B8 = 0.0f;
    k->spin.x = 0.0f;
    k->spin.y = 0.0f;
    k->spin.z = 0.0f;
}

/* gives a bag to a character */
void sub_BFF70(Prop *p, Prop *user)
{
    Chr *chr = user->chr;
    Pickup *k = p->pickup;
    sub_BF360(p);
    chr->unk080 = p;
    sub_1BA1B0(chr);
    sub_A2C00(p, user->obj, S32(user->unk074->bones, 0x2C), -1, 2);
    p->unk248.x = user->pos.x;
    p->unk248.y = user->pos.y;
    p->unk248.z = user->pos.z;
    k->holder = user;
}

/* a bag: takes that of the others, and brings the own one back */
static int sub_BFFE0(Prop *user, Prop *p, int *used)
{
    Chr *chr = user->chr;
    Pickup *k = p->pickup;
    int i;
    if ((chr->flags24 & 0x48) || k->flags == 4)
        return 0;
    if (!chr->unk080 && (byte_7DE455 == 1 || chr->team != k->team)) {
        if (byte_7DE455 == 2 && !(p->flags & 0x80)) {
            char *text = sub_3D7B0(6394);
            sub_164A30(k->team + 8);
            for (i = 0; i < g_numPlayers; i++)
                if (g_chrs[i].team == k->team)
                    sub_CF4D0((int *)&g_players[i], text);
        }
        sub_BF360(p);
        chr->unk080 = p;
        sub_1BA1B0(chr);
        sub_A2C00(p, user->obj, S32(user->unk074->bones, 0x2C), -1, 2);
        playAt(3437, &user->pos);
        sub_D83D0(user, chr->unk080, 1);
        p->unk248.x = user->pos.x;
        p->unk248.y = user->pos.y;
        p->unk248.z = user->pos.z;
        if (user->player) {
            if (byte_7DE455 == 2)
                sub_12D350(user->player->controller, 3, sub_3D7B0(6395), 0.0f);
            else if (g_gameFlags & 0x40) {
                char *name = sub_3D7B0(2523);
                switch (p->modelNum) {
                case 44:
                    name = sub_3D7B0(1762);
                    break;
                case 254:
                    name = sub_3D7B0(1764);
                    break;
                case 255:
                    name = sub_3D7B0(1763);
                    break;
                }
                sub_12D350(user->player->controller, 3, strFormat("%s %s", sub_3D7B0(6396), name), 0.0f);
            }
        }
        statAdd(38, chr->index, 1.0f);
        *used = 1;
        return 1;
    }
    if (byte_7DE455 == 2 && chr->team == k->team && (p->flags & 0x80)) {
        sub_BF360(p);
        sub_BFDA0(&p->pos);
        sub_BE1D0(chr);
        p->prevPos.x = p->pos.x;
        p->prevPos.y = p->pos.y;
        p->prevPos.z = p->pos.z;
        p->pos.x = k->home.x;
        p->pos.y = k->home.y;
        p->pos.z = k->home.z;
        p->unk0C0 = k->homeRot.x;
        p->heading = k->homeRot.y;
        p->unk0C8 = k->homeRot.z;
        k->node = k->unk3C;
        p->flags = (p->flags & ~0x80) | 1;
        k->flags = 1;
        sub_BEF00(p);
        *used = 1;
        return 1;
    }
    return 0;
}

/* a gun that lies around */
static int sub_C0310(Prop *p, Prop *user, int *used, int *gone)
{
    Chr *chr = user->chr;
    Pickup *k = p->pickup;
    int taken;
    if (k->type > 0 && k->type < 70)
        sub_6BEC0(k->type);
    if (byte_7DE456 == 17 && chr->index == byte_7DE498)
        return 0;
    if ((chr->unk044 == 1 && (off_4F9BAC[k->type].unk0C & 2)) || !chr->unk044) {
        int bot = chr->index >= g_numPlayers;
        if (k->unk10 & 0x10)
            taken = 1;
        else
            taken = 0;
        taken |= bot;
        taken += sub_1BA220(chr, k->unk40, k->unk44);
        taken += sub_1BA220(chr, k->unk48, k->unk4C);
        if (!chr->unk54C[k->type] || taken || (netIsActive() && user->player && user->player->controller < 0)) {
            sub_BF360(p);
            sub_1BFCA0(chr, k->type);
            if (k->rule && (k->rule->flags & 0x40))
                sub_1BA130(chr, k->type);
            if (k->unk10 & 1)
                *gone = 1;
            *used = 1;
            return 1;
        }
    }
    return 0;
}

/* something that counts a point */
static int sub_C0450(Prop *p, Prop *user, int *used, int *gone)
{
    Chr *chr = user->chr;
    Vec3 pos;
    int number;
    sub_45CF0(chr, &pos);
    sub_BF360(p);
    if (user->player)
        playAt(3386, &pos);
    sub_64460(chr, 1);
    number = sub_2B26F0(p);
    if (chr->index < g_numPlayers)
        sub_12E3B0(g_players[chr->index].controller, dword_4E8CEC * 4 + 64);
    *gone = 1;
    if (number >= 0)
        sub_35C690(chr->index, number);
    *used = 0;
    return 1;
}

/* a bag has been brought to a base */
static void sub_C09B0(Prop *bag, Chr *chr, Prop *base)
{
    Vec3 pos;
    Pickup *k = bag->pickup, *b = base->pickup;
    int own = 0, i;
    sub_45CF0(chr, &pos);
    bag->flags = (bag->flags & ~0x80) | 2;
    bag->flags018 |= 2;
    if (chr->team == b->team) {
        if (k->team != b->team) {
            statAdd(40, chr->index, 1.0f);
            sub_64460(chr, 1);
            for (i = 0; i < g_numPlayers; i++) {
                if (g_players[i].prop->chr->team == chr->team)
                    sub_12E3B0(g_players[i].controller, dword_4E8CEC * 4 + 64);
                if (g_players[i].prop->chr->team == k->team) {
                    short names[4];
                    names[0] = 6398;
                    names[1] = 6399;
                    names[2] = 6400;
                    names[3] = 6401;
                    sub_CF4D0((int *)&g_players[i], strFormat("%s %s", sub_3D7B0(names[chr->team - 1]), sub_3D7B0(6402)));
                }
            }
            for (i = 0; i < g_numPlayers; i++) {
                if (g_players[i].prop->chr->team == chr->team) {
                    sub_12E3B0(g_players[i].controller, dword_4E8CEC * 4 + 64);
                    sub_12D350(g_players[i].controller, 3, sub_3D7B0(6403), 0.0f);
                }
            }
            sub_164A30(b->team + 16);
        } else {
            own = 1;
            sub_BE1D0(chr);
        }
    }
    playAt(3438, &pos);
    bag->prevPos.x = bag->pos.x;
    bag->prevPos.y = bag->pos.y;
    bag->prevPos.z = bag->pos.z;
    bag->pos.x = k->home.x;
    bag->pos.y = k->home.y;
    bag->pos.z = k->home.z;
    bag->unk0C0 = k->homeRot.x;
    bag->heading = k->homeRot.y;
    bag->unk0C8 = k->homeRot.z;
    k->node = k->unk3C;
    if (!own)
        sub_BEF00(bag);
}

/* a pick-up on its way to a node */
static void sub_C0C50(Prop *p)
{
    Pickup *k = p->pickup;
    if (!p->parent && !p->unk128 && k && k->flags == 2 && p->obj->mtx) {
        k->flightTime -= dword_4E7944;
        if (k->flightTime <= 0) {
            PickupLook *look = sub_BE860(k->kind, k->type);
            if (k->kind == 2) {
                sub_217B0(3396, &p->pos);
                if (byte_7DE455 != 10) {
                    p->state = 1;
                    p->unk1A4 = dword_4E8CEC * 12;
                }
            }
            p->unk0C0 = look->rot.x;
            p->unk0C8 = look->rot.z;
            k->flags = 1;
            k->node = k->unk9C;
            if (k->kind == 2)
                sub_31310(p);
            p->pos.x = k->target.x;
            p->pos.y = k->target.y;
            p->pos.z = k->target.z;
            if (k->kind == 1) {
                NamedObj *base = sub_160AC0(k->node);
                if (base) {
                    if (k->unk9C >= 0)
                        g_pathNodes[k->unk9C].flags &= ~0x200000;
                    k->unk9C = -1;
                    sub_C09B0(p, &g_chrs[k->thrower], base->prop);
                }
            }
        } else {
            p->pos.x += p->unk0B4 * dword_4E794C;
            p->pos.y += p->unk0B8 * dword_4E794C;
            p->pos.z += p->unk0BC * dword_4E794C;
            p->unk0C0 += k->spin.x * dword_4E794C;
            p->heading += k->spin.y * dword_4E794C;
            p->unk0C8 += k->spin.z * dword_4E794C;
        }
    }
}

PickupLook *sub_C0E60(int kind, int type, int unused, int c, int variant, int unused2)
{
    if (type >= 0 && kind == 64 && type < 70 && c == 0 && variant > 0 && variant < 44)
        return AMMO_LOOK(variant);
    return sub_BE860(kind, type);
}

PickupLook *sub_C0EB0(int kind, int type, int c)
{
    if (type >= 0 && kind == 64 && type < 70) {
        short *item = sub_6B6E0(kind, c);
        if (item)
            return sub_C0E60(kind, type, sub_1B99B0(type), item[0], sub_1B99F0(type), item[1]);
    }
    return sub_BE860(kind, type);
}

#define SQ(x) ((x) * (x))
#define DIST_SQ(a, b) (SQ((a).x - (b).x) + SQ((a).y - (b).y) + SQ((a).z - (b).z))

/* gives a character the nearest gun that lies around */
void sub_C0F20(Prop *p)
{
    Chr *chr = p->chr;
    float best = 3.4028235e38f;
    int found = -1, i;
    for (i = 0; i < g_numPickups; i++) {
        float d = DIST_SQ(g_pickups[i].home, chr->unk030);
        if (d < best && g_pickups[i].kind == 2) {
            best = d;
            found = i;
        }
    }
    if (found != -1) {
        sub_1BFCA0(chr, g_pickups[found].type);
        sub_1BFC00(chr, chr->unk094);
        sub_1BA130(chr, g_pickups[found].type);
        sub_1BFAA0(chr, g_pickups[found].type);
        sub_BF360(g_pickups[found].prop);
        sub_1BA220(chr, g_pickups[found].unk40, g_pickups[found].unk44);
    }
}

/* a base: brings the bag to it, or takes a zone for the team */
static int sub_C11A0(Prop *p, Prop *user, int *used)
{
    Chr *chr = user->chr;
    Pickup *k = p->pickup;
    int result = 0;
    if (byte_7DE455 == 6) {
        int team = k->team;
        k->team = chr->team;
        result = 1;
        *used = 1;
        p->obj->shownParts = 1 << chr->team;
        if (team != k->team) {
            ownerDisableEmitters(p);
            emitterEnable(chr->team == 1 ? propEmitter(p, 0) : propEmitter(p, 1));
        }
        return result;
    }
    if (chr->unk080 && chr->team == k->team && sub_2743A0(chr->prop)) {
        Prop *bag = chr->unk080;
        Pickup *b = bag->pickup;
        int i;
        sub_C09B0(bag, chr, p);
        bag->parent = 0;
        bag->unk128 = 0;
        bag->node = -1;
        bag->flags &= ~0x40000000;
        S32(bag, 0x130) = -1;
        bag->unk0C0 = 0.0f;
        bag->heading = 0.0f;
        bag->unk0C8 = 0.0f;
        bag->unk032 = 2;
        bag->obj->shownParts = 0;
        sub_966E0(bag->obj, 0, 0.0f);
        for (i = 0; i < bag->obj->model->numMatrices; i++)
            sub_153240(bag->obj->mtx + i * 16);
        b->flags = 1;
        chr->unk080 = 0;
        sub_D83D0(user, bag, 0);
        *used = 1;
    }
    return 0;
}

/* a character touches a pick-up: 1 when he has taken it */
int sub_C1360(Prop *p, Prop *user)
{
    Pickup *k = p->pickup;
    PickupRule *rule = k->rule;
    int result = 0, used = 0, gone = 0;
    if (user->chr->index >= g_numPlayers && byte_7DE455 == 10)
        return 0;
    if (!sub_35B140(p, user))
        return 0;
    if (user->player && (rule->flags & 0x10))
        return 0;
    if ((rule->flags & 4) && sub_B0EA0(rule->door)->state != 2)
        return 0;
    if (dword_79094C == 100 && (rule->flags & 0x100) && !sub_33C050(user))
        return 0;
    switch (k->kind) {
    case 32:
        result = sub_C11A0(p, user, &used);
        break;
    case 8:
        result = sub_BF520(user, p, &used);
        break;
    case 16:
        result = sub_BF620(p, user, &used);
        break;
    case 1:
        result = sub_BFFE0(user, p, &used);
        break;
    case 2:
        result = sub_C0310(p, user, &used, &gone);
        break;
    case 64:
        result = sub_BFB40(p, user, &used, &gone);
        break;
    case 512:
        result = sub_BFA30(p, user, &used);
        break;
    case 128:
        result = sub_BF740(user, p, &used);
        break;
    case 1024:
        result = sub_C0450(p, user, &used, &gone);
        break;
    case 2048:
        result = sub_BE090(p, user, &used);
        break;
    }
    if (result) {
        k->holder = user;
        if (dword_79094C == 100 && (byte_7DE455 == 10 || byte_7DE455 == 3))
            sub_33EF90(p, user);
        if (p->body)
            sub_170ED0(p);
    }
    if (used)
        sub_35D010(p, user);
    if (result && gone)
        propFree(p);
    return result;
}

static __forceinline float turnTo(float a, float b)
{
    float d = a - b;
    while (d <= -180.0f)
        d += 360.0f;
    while (d > 180.0f)
        d -= 360.0f;
    return d;
}

/* steps into a teleporter: out of the other one of its type and team */
static void sub_C0540(Chr *chr, Prop *p)
{
    Prop *user = chr->prop;
    Pickup *k = p->pickup;
    int room = user->roomNum;
    int i;
    if ((user->player || dword_79094C == 100) && !(chr->unkB40 > 0.0f)) {
        for (i = 0; i < dword_7B4FAC; i++) {
            Prop *other = &g_props[i];
            if (other->kind == 0x40) {
                Pickup *o = other->pickup;
                if (o && other != p && (o->kind == 0x100 || o->kind == 0x1000) && o->type == k->type
                    && (o->team <= 0 || o->team == chr->team)) {
                    Vec3 pos;
                    float angle;
                    int turn;
                    Player *player;
                    pathGetNode(o->node);
                    if (!user->player) {
                        if (chr->nextNode != o->node)
                            return;
                        chr->node = o->node;
                        if (chr->unk684 < 0)
                            chr->unk684 = g_players[0].prop->chr->node;
                        chr->unk9AC = 0;
                        chr->unk9A8 = 0;
                        sub_1596F0(user, &chr->node, 0);
                    }
                    chr->unkB40 = 2.0f;
                    playWith(3518, &pathGetNode(o->node)->pos, 0xA0);
                    if ((!user->player || g_numPlayers > 1) && g_roomVisible[room])
                        sub_120600(&chr->fx, 0, 1.3f);
                    angle = user->heading;
                    angle = turnTo(angle, pathGetNode(k->node)->heading);
                    angle += pathGetNode(o->node)->heading;
                    sub_D6F60(chr, o->node, 2, angle - ((float)floor(angle * 0.0027777778f)) * 360.0f);
                    if (user->player || g_roomVisible[user->roomNum])
                        sub_120600(&chr->fx, 1, 1.3f);
                    turn = SINE_INDEX(user->heading * 0.017453292f);
                    pos.x = dword_7A38A0[turn & 0x7FF] * 1.5f + user->pos.x;
                    pos.y = user->pos.y;
                    pos.z = dword_7A38A0[(turn + 512) & 0x7FF] * 1.5f + user->pos.z;
                    player = user->player;
                    if (player) {
                        sub_C5A50(player->num, &user->pos, &pos, player->wantedEyeHeight + player->eyeDist, player->unk0A0, 0, 0, 1, 0);
                        user->pos.x = pos.x;
                        user->pos.y = pos.y;
                        user->pos.z = pos.z;
                        user->prevPos.x = pos.x;
                        user->prevPos.y = pos.y;
                        user->prevPos.z = pos.z;
                        player->unk0A8 = user->pos.x;
                        player->unk0AC = user->pos.y;
                        player->unk0B0 = user->pos.z;
                        player->unk0B4.x = player->unk0A8;
                        player->unk0B4.y = (player->unk0AC + player->eyeHeight);
                        player->unk0B4.z = player->unk0B0;
                        player->unk14C.x = player->unk0A8;
                        player->unk14C.y = player->unk0AC;
                        player->unk14C.z = player->unk0B0;
                        player->unk158.x = player->unk0B4.x;
                        player->unk158.y = player->unk0B4.y;
                        player->unk158.z = player->unk0B4.z;
                        player->yaw = user->heading;
                        player->pitch = 0.0f;
                    } else {
                        user->pos.x = pos.x;
                        user->pos.z = pos.z;
                        user->prevPos.x = pos.x;
                        user->prevPos.y = pos.y;
                        user->prevPos.z = pos.z;
                    }
                    return;
                }
            }
        }
    }
}

/* who touches a pick-up: the number of the character that took it, or -1 */
int sub_C15B0(Prop *p)
{
    Pickup *k = p->pickup;
    int i;
    if (!(p->flags & 2) || (!(p->flags & 1) && (!k->rule || !(k->rule->flags & 8))))
        return -1;
    if (sub_BDD50(p))
        return -1;
    {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];
            if (chr) {
                Prop *user = chr->prop;
                if (sub_BE180(user, p)) {
                    PickupRule *rule = k->rule;
                    float x = (p->centre.x + p->pos.x) - (user->centre.x + user->pos.x);
                    float z = (p->centre.z + p->pos.z) - (user->centre.z + user->pos.z);
                    if (k->unk10 & 8) {
                        float y = (p->centre.y + p->pos.y) - (user->centre.y + user->pos.y);
                        float far = absf(y), range = rule->reach;
                        if (!(far < chrHeight(user, chr) * 0.5f + p->unk1C0.y))
                            continue;
                        if (!(range > z * z + x * x))
                            continue;
                    } else {
                        float y, r;
                        if (!(k->unk10 & 1) && k->kind != 1 && k->kind != 0x200)
                            y = p->centre.y + k->home.y - sub_BE990(p);
                        else
                            y = p->centre.y + p->pos.y - sub_BE990(p);
                        r = p->unk1C0.y + rule->above;
                        if (!(user->pos.y >= y - r - rule->below) || !(r + y >= user->pos.y) || !(rule->reach > z * z + x * x))
                            continue;
                    }
                    {
                        if (k->kind == 0x100) {
                            sub_C0540(chr, p);
                            return -1;
                        }
                        if (k->kind == 0x1000)
                            return -1;
                        if (sub_C1360(p, user) == 1)
                            return chr->index;
                    }
                }
            }
        }
    }
    return -1;
}

/* each tick */
void sub_C1850(Prop *p)
{
    Pickup *k = p->pickup;
    int i;
    if (k->unkC0 >= 2) {
        sub_C0C50(p);
        if ((p->flags & 2) && ((p->flags & 1) || (k->rule && (k->rule->flags & 8)))) {
            if (sub_BDD50(p))
                return;
            for (i = 0; i < 32; i++)
                if (k->taken[i] > 0)
                    k->taken[i]--;
            sub_BF080(p);
            if (!(k->unk10 & 2)) {
                if (k->unkD0 > 0.0f) {
                    float dt = 1.0f / dword_4E8CEC;
                    k->unkD0 -= dt * dword_4E794C;
                }
                sub_C15B0(p);
            }
        }
    }
}

static __inline PickupRule *ruleOr(PickupRule *r)
{
    if (!r)
        r = byte_7DE455 == 10 ? &dword_4DB9A8[0] : &dword_4DB9A8[1];
    return r;
}

static __inline Vec3 *lookRot(PickupLook *look, int made)
{
    if (byte_7DE455 == 10 || (made & 1))
        return &look->rot;
    return &look->rot2;
}

/* makes a pick-up; one that is made while the game runs (made & 1) takes a place among the 30 dropped ones, the oldest when none is free, and
   when few are left the oldest one begins to disappear */
Prop *sub_C1950(int made, int kind, int type, int team, Vec3 *pos, PickupRule *rule, int g, int h, int i, int j)
{
    int slot = -1;
    PickupLook *look = kind == 64 ? sub_C0E60(64, type, 0, h, i, 0) : sub_BE860(kind, type);
    Vec3 *rot;
    Prop *p;
    Pickup *k;
    rot = lookRot(look, made);
    rule = ruleOr(rule);
    if ((made & 1) && g == 32)
        p = propCreate(1876, pos, rot, 0, 0);
    else if ((made & 1) && g == 33)
        p = propCreate(1875, pos, rot, 0, 0);
    else
        p = propCreate(sub_DB2C0((Callback *)look), pos, rot, 0, 0);
    if (kind != 128 && kind != 32 && kind != 1024)
        ownerFreeEmitters(p);
    if (kind == 32 && byte_7DE455 == 6) {
        emitterDisable(propEmitter(p, 0));
        emitterDisable(propEmitter(p, 1));
    }
    dword_732E6C++;
    dword_732E68 = 1;
    if (rule->flags & 2) {
        p->unk0C0 = F32(rule, 0x14);
        p->heading = F32(rule, 0x18);
        p->unk0C8 = F32(rule, 0x1C);
    }
    if (rule->seconds == -1.0f)
        rule->seconds = byte_7DE455 == 10 ? dword_4DB9A8[0].seconds : dword_4DB9A8[1].seconds;
    if (made & 1) {
        int n = 0, place = 0, m;
        for (m = 0; m < 30; m++)
            if (!dword_7B2700[m]) {
                place = m;
                n++;
            }
        if (n == 0) {
            int best = 0, oldest = dword_7DE318;
            for (m = 0; m < 30; m++)
                if (dword_7B2680[m] < oldest) {
                    oldest = dword_7B2680[m];
                    best = m;
                }
            if (unk_7B0D20[best].prop) {
                if (unk_7B0D20[best].kind == 1024)
                    sub_2B26F0(unk_7B0D20[best].prop);
                propFree(unk_7B0D20[best].prop);
            }
            place = best;
            n = 1;
        }
        p->pickup = &unk_7B0D20[place];
        slot = place;
        dword_7B2700[place] = 1;
        dword_7B2680[place] = dword_7DE318;
        n--;
        if (n <= 2) {
            int l;
            for (l = 0; l < n + 1; l++) {
                int best = -1, oldest = dword_7DE318;
                for (m = 0; m < 30; m++)
                    if (dword_7B2700[m] && dword_7B2680[m] < oldest && unk_7B0D20[m].prop) {
                        oldest = dword_7B2680[m];
                        best = m;
                    }
                if (best != -1) {
                    Prop *old = unk_7B0D20[best].prop;
                    if (!old->state) {
                        old->state = 1;
                        old->unk1A4 = (int)((dword_4E8CEC * 1.5f) * dword_4E8CEC);
                    }
                }
            }
        }
    } else {
        if (g_numPickups < 120)
            p->pickup = &g_pickups[g_numPickups++];
        else {
            sub_A7090(p);
            return 0;
        }
    }
    sub_A5CE0(p, 3, sub_C1850);
    k = p->pickup;
    k->unk08 = slot;
    p->kind = 64;
    p->unk032 = 2;
    k->prop = p;
    k->holder = 0;
    k->unk10 = made;
    k->kind = kind;
    k->rule = rule;
    k->type = type;
    k->unkC4 = 0;
    if (kind == 2048) {
        PickupLook *inside = type >= 0 ? (PickupLook *)&dword_4FB190[type] : 0;
        Vec3 at;
        at.x = pos->x;
        at.y = pos->y;
        at.z = pos->z;
        k->unkD4 = propCreate(sub_DB2C0((Callback *)inside), &at, rot, 0, 0);
        k->unkD4->kind = 64;
        k->unkD4->unk032 = 2;
        k->unkD4->pos.y += inside->height2;
        ownerFreeEmitters(k->unkD4);
    }
    k->bob = syncRand() * 2.3283064e-10f;
    if (sub_BE9E0(p) != 1.0f)
        sub_966E0(p->obj, 1, 0.0f);
    p->pos.y += sub_BE990(p);
    if (rule->flags & 8)
        p->flags = (p->flags & ~1) | 0x62;
    else
        p->flags = p->flags | 0x62;
    if (made & 2) {
        if (kind == 2048) {
            p->flags &= ~2;
            k->unkD4->flags &= ~1;
        } else
            p->flags &= ~3;
    }
    k->team = team;
    if (kind == 32 && byte_7DE455 == 2)
        k->type = team - 1;
    k->home.x = p->pos.x;
    k->home.y = p->pos.y;
    k->home.z = p->pos.z;
    k->homeRot.x = p->unk0C0;
    k->homeRot.y = p->heading;
    k->homeRot.z = p->unk0C8;
    k->node = -1;
    k->unk3C = -1;
    k->unk9C = -1;
    k->unk40 = g;
    k->unk44 = h;
    k->unk48 = i;
    k->unk4C = j;
    k->flags = 1;
    k->unkC0 = 3;
    k->mine = 0;
    k->unkCC = 0.0f;
    k->fx = 0;
    p->netId = sub_358160();
    return p;
}

/* distance of a path node from a prop, squared; height counts four times, and a node below not at all for it */
#define NODE_DISTANCE(out, node, prop) { \
    float y = (node).pos.y - (prop)->pos.y, x = (node).pos.x - (prop)->pos.x, z; \
    if (y < 0.0f) \
        y = 0.0f; \
    z = (node).pos.z - (prop)->pos.z; \
    out = x * x + (y * y * 4.0f + z * z); \
}

/* the path node nearest to where a pick-up falls, among those round the character; a node that no other pick-up has goes first */
static int sub_BE280(Prop *item, Chr *chr)
{
    Pickup *k = item->pickup;
    int near_[20], free_[20];
    int n, i, numFree = 0;
    float best = 10000.0f;
    int found = sub_357D20();
    if (found >= 0)
        return found;
    n = sub_9D9E0(chr->node, near_, 19, 0, 0);
    near_[n] = chr->node;
    n++;
    if (byte_7DE455 == 2 && k && k->kind == 1 && !sub_2743A0(chr->prop)) {
        for (i = 0; i < n; i++)
            if (n != 1 && near_[i] == dword_7A2BE0[chr->team].name)
                near_[i] = -1;
    }
    for (i = 0; i < n; i++)
        if (near_[i] != -1 && g_pathNodes[near_[i]].pos.y - item->pos.y <= 0.2f
            && sub_161630(chr->prop, &g_pathNodes[near_[i]].pos, 0.0f))
            free_[numFree++] = near_[i];
    for (i = 0; i < numFree; i++) {
        float d;

        NODE_DISTANCE(d, g_pathNodes[free_[i]], item);
        if (d < best && d < 14.0f && !(g_pathNodes[free_[i]].flags & 0x200000)) {
            best = d;
            found = free_[i];
        }
    }
    if (found == -1) {
        float best2 = 10000.0f;
        found = chr->node;
        for (i = 0; i < n; i++) {
            float d;

            NODE_DISTANCE(d, g_pathNodes[near_[i]], item);
            if (d < best2) {
                best2 = d;
                found = near_[i];
            }
        }
    }
    return found;
}

#define RANDOM() (syncRand() * 2.3283064e-10f)
#define DEG(x) (0.017453292f * (x))
#define MAXF(a, b) ((a) > (b) ? (a) : (b))
#define MINF(a, b) ((a) < (b) ? (a) : (b))

/* 80 to 100 of a hundred of the rounds a clip can hold. That this is a function of its own is a guess: the original only shows that the number is read in front of the random draw */
static __forceinline int nearlyFull(int most)
{
    return (int)((RANDOM() * 0.2f + 0.8f) * most);
}

/* NONMATCHING: 4 instructions of 771 and registers (item and gun are in each other's) and the order of two stores (0xC2198, 0xC21A0); constants, calls and field offsets are the same. differential test: INCOMPLETE with
   seeds 1, 77 and 5303 (359, 356 and 360 runs the same, none different, 7 to 24% executed); on made-up records 1,133 of 1,200 runs the same, 67 broken off on both sides at the same places
   (100% executed); 259 of 273 planted mistakes seen, the 14 others read one by one (evidence, not a verdict).
   A character loses a gun (gun), or a pick-up leaves the one that carried it (gun 0): it falls to a path node, or as a body in story mode */
void sub_C2090(Prop *item, Chr *chr, HeldGun *gun)
{
    Prop *p, *owner;
    int part;
    Pickup *k;
    int node;
    PathNode *n;
    Vec3 d;
    if (sub_358130())
        return;
    if (!item->parent) {
        owner = chr->prop;
        part = 0;
    } else {
        owner = item->parent->prop;
        part = item->node;
        if (owner->room & 0xFFFF) {
            item->pos.x = item->parent->prop->pos.x + item->unk248.x;
            item->pos.y = item->parent->prop->pos.y + item->unk248.y;
            item->pos.z = item->parent->prop->pos.z + item->unk248.z;
        }
    }
    if (gun) {
        int ammo, ammo2, rounds, rounds2;
        if (chr->unk094 <= 0 || chr->unk094 >= 70)
            return;
        if (!sub_6BEC0(chr->unk094))
            return;
        if (gun->weapon == -1)
            return;
        if (sub_12F50(gun->weapon) & 0x10)      /* weapon flag 0x10: cannot be left behind (guess) */
            return;
        {
            WeaponDef *def = &off_4F9BAC[gun->weapon];
            ammo2 = def->ammo2;
            ammo = def->ammo;
        }
        rounds = 0;
        rounds2 = 0;
        if (byte_7DE455 == 10) {
            short *r = &chr->def->unk1C[byte_7DE457][0];
            if (r[0] == -1 || chr->def->unk1C[byte_7DE457][1] == -1) {
                r = sub_6B6E0(chr->unk094, chr->def->unk1A);
                if (chr->def->unk1C[byte_7DE457][0] != -1)
                    r[0] = chr->def->unk1C[byte_7DE457][0];
                if (chr->def->unk1C[byte_7DE457][1] != -1)
                    r[1] = chr->def->unk1C[byte_7DE457][1];
            }
            if (dword_79094C == 100)
                r = sub_6B6E0(chr->unk094, chr->def->unk1A);
            if (ammo > 0 && ammo < 44 && r)
                rounds = nearlyFull(r[0]);
            if (ammo2 > 0 && ammo2 < 44 && r)
                rounds2 = nearlyFull(r[1]);
        } else {
            rounds = sub_1BADD0(chr, chr->unk094);
            rounds2 = sub_1BAE40(chr, chr->unk094);
            if (chr->index > g_numPlayers && byte_7DE455 != 10) {
                int w = dword_4FA128[chr->unk094].weapons[1];
                if (w >= 0 && w < 66) {
                    short *full = &off_4F9BAC[w].clip;
                    int clip = full[0], clip2 = full[1];
                    rounds = clip < rounds ? clip : rounds;
                    if (clip2 < rounds2)
                        rounds2 = clip2;
                }
            }
        }
        if (rounds == 0 && rounds2 == 0) {
            if (chr->unk094 != 60)
                return;
            p = sub_C1950(1, 2, 60, 0, &item->pos, dword_4DB9A8, ammo, 0, ammo2, 0);
            p->flags &= ~2;
        } else
            p = sub_C1950(1, 2, chr->unk094, 0, &item->pos, dword_4DB9A8, ammo, rounds, ammo2, rounds2);
    } else {
        PickupLook *look;
        p = item;
        look = sub_BE860(item->pickup->kind, item->pickup->type);
        p->parent = 0;
        p->unk128 = 0;
        p->node = -1;
        p->unk0C0 = look->rot.x;
        p->heading = 0.0f;
        p->unk0C8 = look->rot.z;
    }
    if (!p)
        return;
    k = p->pickup;
    k->thrower = chr->index;
    p->unk032 = 2;
    p->flags &= ~0x40000000;
    if (byte_7DE455 == 10 && gun && (owner->flags & 0x200000) && !(owner->flags & 0x800000)
        && ((owner->room | owner->unk00C) & 0xFFFF) && owner->obj->mtx && sub_16C020(1)) {
        float *m = &owner->obj->mtx[part * 16];
        float world[16], turn[16];
        Vec3 at, centre, vel, spin;
        float roll, yaw, pitch;
        float amount;           /* how far it turns about the axis that comes next: one variable, one word in the original (a guess) */
        int body;
        p->unk0C0 = 0.0f;
        p->heading = 0.0f;
        p->unk0C8 = 0.0f;
        sub_34FF30(p);
        body = p->body;
        p->pull = 0.0f;
        k->unk10 |= 8;
        p->flags |= 0x63;
        sub_A14B0((Mtx *)world, owner, 1, 0);
        at.x = m[12];
        at.y = m[13];
        at.z = m[14];
        matTransformPoint(world, &at);
        sub_1528A0(m, &roll, &yaw, &pitch);
        centre.x = p->unk1C0.x * 0.5f;
        centre.y = p->unk1C0.y * 0.5f;
        centre.z = p->unk1C0.z * 0.5f;
        centre.x += m[12];
        centre.y += m[13];
        centre.z += m[14];
        matTransformPoint(world, &centre);
        sub_167CA0(body, &centre.x);
        matFromEuler(turn, pitch - 3.1415927f, owner->heading * 0.017453292f + yaw - 1.5707964f, 0.0f - roll);
        sub_165D80(body, turn, 0);
        sub_165A40(body);
        vel.x = owner->velocity.x;
        vel.y = owner->velocity.y;
        vel.z = owner->velocity.z;
        amount = mathSign(RANDOM() - 0.5f) * ((RANDOM() + 1.0f) * 0.5f) * 2.75f;
        spin.x = turn[0] * amount;
        spin.y = turn[1] * amount;
        spin.z = turn[2] * amount;
        amount = mathSign(RANDOM() - 0.5f) * ((RANDOM() + 1.0f) * 0.5f) * 2.75f;
        spin.x += turn[8] * amount;
        spin.y += turn[9] * amount;
        spin.z += turn[10] * amount;
        amount = owner->heading - owner->prevAngles[1];
        {
            double g = MAXF(MINF(absf(amount), 0.5f), 0.1f) * mathSign(amount);
            spin.x += turn[4] * g;
            spin.y += turn[5] * g;
            spin.z += turn[6] * g;
        }
        if (owner->obj->partPoints && dword_4E7944) {
            int hand = (gun == &chr->gun[0]) * 4 + 8;
            float speed;
            Vec3 v, r, twist;
            v.x = m[12] - owner->obj->partPoints->pos[hand].x;
            v.y = m[13] - owner->obj->partPoints->pos[hand].y;
            v.z = m[14] - owner->obj->partPoints->pos[hand].z;
            matRotateVec(world, &v);
            speed = dword_4E8CEC / dword_4E794C * 5.0f;
            v.y *= 0.1f;
            vel.x += speed * v.x;
            vel.y += speed * v.y;
            vel.z += speed * v.z;
            r.x = centre.x - at.x;
            r.y = centre.y - at.y;
            r.z = centre.z - at.z;
            CROSS(&twist, &r, &vel);
            spin.x += twist.x;
            spin.y += twist.y;
            spin.z += twist.z;
        }
        sub_167CE0(body, &vel);
        sub_167C00(body, &spin.x);
        return;
    }
    p->obj->shownParts = 0;
    sub_966E0(p->obj, 0, 0.0f);
    k->flags = 2;
    p->flags |= 0x63;
    node = sub_BE280(p, chr);
    if (netIsActive())
        k->unk9C = node;
    else {
        n = pathGetNode(node);
        if (n) {
            if (n->type > 0.5f) {
                Vec3 v;
                float world[16];
                float far_ = RANDOM() * (n->type * 0.5f - 0.05f - 0.1f) + 0.1f;
                float turn = RANDOM() * 360.0f;

                v.x = 0.0f;
                v.y = 0.0f;
                v.z = far_;
                sub_153440(world, DEG(turn));
                matRotateVec(world, &v);
                v.x += n->pos.x;
                v.y += n->pos.y;
                v.z += n->pos.z;
                k->unk9C = sub_9D3B0(&v, sub_9A4C0(node), 0);
                if (k->unk9C == -1)
                    k->unk9C = node;
            } else
                k->unk9C = node;
        } else if (chr->node >= 0)
            k->unk9C = chr->node;
        else
            k->unk9C = 0;
    }
    n = pathGetNode(k->unk9C);
    if (!gun && k->kind == 1) {
        if (k->unk9C != k->unk3C)
            p->flags |= 0x80;
        else
            p->flags &= ~0x80;
        k->node = k->unk9C;
    }
    n->flags |= 0x200000;
    k->target.x = n->pos.x;
    k->target.y = sub_BE990(p) + n->pos.y;
    k->target.z = n->pos.z;
    d.x = k->target.x - p->pos.x;
    d.y = k->target.y - p->pos.y;
    d.z = k->target.z - p->pos.z;
    if (gun)
        k->flightTime = 20;
    else
        k->flightTime = 10;
    p->unk0B4 = d.x / k->flightTime;
    p->unk0BC = d.z / k->flightTime;
    p->unk0B8 = d.y / k->flightTime;
    k->spin.x = p->unk0B4 * 50.0f;
    k->spin.y = p->unk0B8 * 50.0f;
    k->spin.z = p->unk0BC * 50.0f;
    sub_3581B0(item, owner, part, chr, gun, p, k->unk9C);
}

/* puts a pick-up at a path node */
Prop *sub_C2D40(int a, int b, int c, int d, int node, PickupRule *rule, int g, int h, int i, int j)
{
    Vec3 pos;
    PathNode *n;
    Prop *p;
    int num;
    if (!rule)
        rule = byte_7DE455 == 10 ? &dword_4DB9A8[0] : &dword_4DB9A8[1];
    num = sub_9CC40(node);
    n = pathGetNode(num);
    pos.x = n->pos.x;
    pos.y = n->pos.y;
    pos.z = n->pos.z;
    p = sub_C1950(a, b, c, d, &pos, rule, g, h, i, j);
    p->pickup->node = num;
    if (byte_7DE455 == 6) {
        n = pathFindPickupNode(node);
        if (n)
            p->pickup->unk3C = n->id;
        else
            p->pickup->unk3C = g_pathNodes[num].id;
        return p;
    }
    p->pickup->unk3C = num;
    return p;
}
