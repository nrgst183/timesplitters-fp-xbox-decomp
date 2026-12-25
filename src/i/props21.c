/* prop scripts, 0x215660 - 0x226F40 */
#include "i.h"
#include "actors.h"
#include "level.h"
#include "weapons.h"
#include "effects.h"
#include "physics.h"
#include "game.h"
#include "maths.h"
#include "random.h"
#include "randomSigned.h"
#include "loadList.h"
#include "sound.h"
#include "texture.h"
#include "draw.h"
#include "screen.h"
#include "sqrt.h"
#include "../g/scripts.h"
#include "cpu.h"
#include "../d/particle.h"
#include "../d/projectile.h"
#include "system.h"
#include "editor.h"
#include "menu.h"
#include "rooms.h"
#include "blast.h"
#include "curves.h"
#include "spawn.h"
#include "scenes.h"
#include <math.h>
#include <string.h>
#include "chrcalls.h"
#include "drawcalls.h"
#include "hits.h"
#include "model.h"
#include "nearby.h"
#include "propcalls.h"
#include "soundcalls.h"
#include "gamecalls.h"
#include "lockon.h"
#include "worldcalls.h"


void sub_A9030(Prop *p, int b, int c, int d, int e, int f, int g, int h);



void sub_10D5E0(Emitter *e), sub_21E6D0(Prop *prop);
extern Action *dword_75C0E8;
extern float flt_75C0E0;
/* what sub_21CEE0 clears as one block */
typedef struct Countdown21 { int unk00; float wait; float time; } Countdown21;    /* time in ticks; wait: seconds to the next shot of sub_21D520 */
extern Countdown21 dword_78D020;
extern int   dword_78D340;
extern float dword_78D344, dword_78D348, dword_78D34C, dword_78D350, dword_78D354, dword_78D358, dword_78D35C;

void sub_2378D0(int id);
Fx  *sub_FFDA0(Fx **handle, int a, Vec3 *from, Vec3 *to, float b, int playerMask);
void fxSetTime(Fx *fx, int time);
void sub_2168C0(Prop *, int);
void sub_21B070();

/* one of three things that speed up and turn, 28 bytes */
typedef struct SpeedUp {
    float time;                 /* 0x00 */
    Vec3  unk04;                /* 0x04 where the last shot hit it, from its middle: sub_2193A0 */
    float unk10;                /* 0x10 up to 60 */
    float unk14;                /* 0x14 rises when unk10 is at 60 */
    int   fast;                 /* 0x18 twice the speed */
} SpeedUp;
ASSERT_SIZE(SpeedUp, 28);
extern SpeedUp dword_78D500[3];

/* a kind of gun that fires by itself, 68 bytes, sub_216230 */
typedef struct AutoGunType {
    unsigned short numMuzzles;  /* 0x00 */
    char  inTurn;               /* 0x02 one muzzle after the other, else all at once */
    char  random;               /* 0x03 the times vary */
    Vec3  muzzles[4];           /* 0x04 */
    float interval;             /* 0x34 seconds between two shots */
    float burst;                /* 0x38 how long it fires */
    float pause;                /* 0x3C and waits */
    unsigned char colour[4];    /* 0x40 of the shots */
} AutoGunType;
ASSERT_SIZE(AutoGunType, 68);

typedef struct AutoGun {        /* 40 bytes */
    unsigned short type;        /* 0x00 5 only in level 2, 6 only in level 26: both aim at 'MTHS' */
    unsigned short firing;      /* 0x02 1 firing, 0 waiting */
    Vec3  pos;                  /* 0x04 */
    float time;                 /* 0x10 since it began to fire or to wait */
    Vec3  dir;                  /* 0x14 */
    float burst, pause;         /* 0x20 factors for the times of the type */
} AutoGun;
ASSERT_SIZE(AutoGun, 40);
extern AutoGunType unk_507A18[7];
extern AutoGun unk_507BF8[10];

/* one of the four parts of the thing of sub_220350, 804 bytes */
typedef struct BossPart {
    unsigned int owner;         /* 0x000 */
    unsigned char from, to;     /* 0x004 numbers of a Pass: where it comes in and where it leaves */
    unsigned char unk06;        /* 0x006 6 for one of them; else a step of its way, 0 to 4 (sub_21E6D0) */
    unsigned char unk07;        /* 0x007 which of its four muzzles is next */
    short state;                /* 0x008 1 = shot */
    short unk0A;                /* 0x00A */
    float unk0C;                /* 0x00C */
    int   unk10;
    Fx   *fx;                   /* 0x014 */
    char  fxData[0x2B4];        /* 0x018 what fx->data points at */
    Emitter *emitter;           /* 0x2CC */
    PropLight light;            /* 0x2D0 */
} BossPart;
ASSERT_SIZE(BossPart, 804);

typedef struct Boss {
    unsigned int ids[4];        /* 0x000 props of the parts */
    BossPart parts[4];          /* 0x010 */
    short unkCA0, unkCA2;       /* 0xCA0 */
    Vec3  unkCA4, unkCB0;       /* 0xCA4 */
    float pitch, yaw;           /* 0xCBC */
    PropLight light;            /* 0xCC4 */
} Boss;

typedef struct Chatter { int handle, last; float time; } Chatter;     /* one line after the other, sub_21AF90 */
static Chatter *dword_75C0F0;
void debugNull(char *text, Vec3 *pos, float size, unsigned int back, unsigned int colour);
extern CsPak dword_508D50[], dword_508DF8[];
void sub_21C900(int unused, struct Player *player);
void sub_21D520(void);
extern AutoGun dword_508EF8[4];
extern int dword_78CED8;
#define COLOUR(a, r, g, b) ((((((((unsigned int)(a) & 0xFF) << 8) | ((r) & 0xFF)) << 8) | ((g) & 0xFF)) << 8) | ((b) & 0xFF))
#define ALIGN16(x) (((x) + 15) & ~15)

typedef struct Point2 { float x, y; } Point2;
typedef struct Flicker {        /* 68 bytes, sub_21C110 */
    float brightness;           /* 0x00 */
    int   next;                 /* 0x04 place to use */
    Point2 places[5];           /* 0x08 */
    float fade[5];              /* 0x30 */
} Flicker;
ASSERT_SIZE(Flicker, 68);
extern Flicker dword_78CEE0;

extern CameraDef dword_78CF40;
extern float dword_75C0F4;      /* volume */
extern int   dword_75C0F8;      /* sound */
extern int   dword_507DB8;      /* running sound of the place, -1 none */
extern int dword_78D01C, dword_78D030;
extern Player *dword_78D02C;
extern int   dword_509028[4], dword_509038[4];              /* names of groups and of props */
/* what hangs on Prop.data of the four guns 1306 and 1309 to 1311; only these parts of it are known */
typedef struct WallGun {
    char  pad000[0x100];
    Fx   *lights[3];            /* 0x100 the third only for 1310 and 1311 */
    char  pad10C[0x1C];
    Emitter *smoke;             /* 0x128 sub_2193A0 */
} WallGun;

void  sub_216E00(Prop *prop);
void  sub_219380(Prop *prop);
void  sub_217050(Prop *prop);
extern Emitter *dword_78D554;
extern ParticleDef dword_78D460;
extern float dword_75C0E4;
static __inline RoomMesh *partMesh(ObjModel *model, int part) { return (RoomMesh *)model + part - model->numParts; }
extern int dword_75C104;        /* ticks since the last shot of the quick gun */
extern int dword_4E7274;        /* its running sound */

/* places the shots of sub_21D520 come from */
typedef struct ShotPlace { int room; Vec3 pos; } ShotPlace;
extern ShotPlace dword_508EA8[5];
/* where a part flies: the way in and out of the place, 24 bytes */
typedef struct Pass { Vec3 pos, dir; } Pass;
extern Pass dword_508F98[4];
extern int  dword_508FF8[4][2];                             /* for each the one it goes on to, -1 none */
/* the level runs at three quarters of the speed here */
#define SLOW 0.75f
#define PART_HEIGHT(part) ((part)->unk0A ? 1000.0f : 24.0f)
#define PART_SPEED(part)  ((part)->unk0A ? 100.0f : 60.0f)
#define PART_RISE(part)   ((part)->unk0A ? 5.0f : 50.0f)
#define PART_TURN(part)   ((part)->unk0A ? 90.0f : 720.0f)
extern Emitter *dword_78D360;
extern ParticleDef dword_78D040;
extern ParticleDef unk_7B01C0, unk_7B0080, unk_7AFD60;
static float dword_75C0DC;                                  /* seconds since the last puff of smoke of the ship that falls */
#define STEP ((1.0f / dword_4E8CEC) * dword_4E794C)
#define DISTANCE_SQ(a, b) (((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y) + ((a).z - (b).z) * ((a).z - (b).z))


void overlaySetAlpha(int player, float alpha);
void sub_FA360(int player, int);

void sub_215660(void)
{
    Prop *prop = propFindByName('MTHS');
    if (prop) {
        dword_78D340 = prop->state;
        dword_78D344 = prop->pos.x;
        dword_78D348 = prop->pos.y;
        dword_78D34C = prop->pos.z;
        dword_78D350 = prop->unk0C0;
        dword_78D354 = prop->heading;
        dword_78D358 = prop->unk0C8;
        dword_78D35C = prop->health;
    } else {
        dword_78D340 = -1;
    }
}

void sub_2156F0(void)
{
    if (dword_78D340 != -1) {
        Prop *prop;
        sub_2378D0('CRTE');
        prop = propFindByName('MTHS');
        if (prop) {
            prop->state = dword_78D340;
            prop->pos.x = dword_78D344;
            prop->pos.y = dword_78D348;
            prop->pos.z = dword_78D34C;
            prop->unk0C0 = dword_78D350;
            prop->heading = dword_78D354;
            prop->unk0C8 = dword_78D358;
            prop->health = dword_78D35C;
        }
    }
}

void sub_215790(int unused, int msg)
{
    switch (msg) {
    case 1:
        sub_2156F0();
        break;
    case 2:
        sub_215660();
        break;
    }
}

static __forceinline float lengthSq(Vec3 *v)
{
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

static __forceinline void vecScale(Vec3 *v, float s)
{
    v->x = s * v->x;
    v->y = s * v->y;
    v->z = s * v->z;
}

#define FRAME_SECONDS ((1.0f / dword_4E8CEC) * dword_4E794C)

void sub_2157B0(Prop *unused)
{
    int i;

    for (i = 0; i < 3; i++) {
        SpeedUp *s = &dword_78D500[i];
        float rate = 1.0f;

        if (s->fast)
            rate = 2.0f;
        if (s->time < 19.0f / 12.0f) {
            s->time += FRAME_SECONDS * rate;
            if (s->unk10 < 60.0f)
                s->unk10 += FRAME_SECONDS * rate * 120.0f;
            if (s->unk10 >= 60.0f) {
                s->unk10 = 60.0f;
                s->unk14 += FRAME_SECONDS * rate * 120.0f;
            }
        }
    }
}

/* a point on an arc round b, from a: beyond 190 away it comes back on the other side */
void sub_215990(Vec3 *a, Vec3 *b, Vec3 *out, float *angles)
{
    Vec3 d;
    float dist;

    d.x = a->x - b->x;
    d.y = 0.0f;
    d.z = a->z - b->z;
    dist = (float)sqrt(d.x * d.x + d.z * d.z);
    if (dist > 190.0f) {
        float s = 1.0f / dist;
        vecScale(&d, s);
        dist = 380.0f - dist;
        vecScale(&d, dist);
        out->x = b->x + d.x;
        out->y = b->y + d.y;
        out->z = b->z + d.z;
        out->y = cosineOf((dist * (1.0f / 190.0f)) * 1.5707964f) * 55.5f + b->y;
    } else {
        out->x = a->x;
        out->y = a->y;
        out->z = a->z;
        out->y = b->y - cosineOf((dist * (1.0f / 190.0f)) * 1.5707964f) * 55.5f;
    }
    angles[0] = (float)atan2(d.x, d.z) * dist * 0.073333338f;
    angles[1] = dist * 0.098120004f;
}


#define SINE(x)   dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(x) dword_7A38A0[((int)((x) * 325.94931f + 0.5f) + 512) & 0x7FF]
#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }
#define NEAR_ONE(spread) (sub_153BD0() * (spread) + 1.0f - (spread))
#define RINGS 10.0f
#define SIDES 20.0f

static __inline void putFloat(float x)
{
    *g_vtxOut = x;
    g_vtxOut++;
}

/* its four bytes in the other order */
static __inline unsigned int swapColour(unsigned int c)
{
    unsigned int low = (c << 16) | (c & 0xFF00);
    unsigned int high = (c >> 16) | (c & 0xFF0000);

    return (low << 8) | (high >> 8);
}

static __inline float ringRadius(int ring, float inner, float outer)
{
    float part = ring * (1.0f / RINGS);

    return part * (outer - inner) + inner;
}

/* the waves that run over the prop from where it was hit: rings, bent over it by sub_215990. */
void sub_215B50(Prop *prop)
{
    int texture = texGetId(956);
    unsigned int colour = 0x3F4F3F00;
    int old, i;
    float m[16];

    sub_19650(2);
    sub_19D70(2);
    old = sub_1CD60(0);
    sub_1ED60(1);
    if (prop->maxHealth * 0.5f > prop->health)
        return;
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    matFromEuler(m, prop->unk0C0 * 0.017453292f, 0.0f, prop->unk0C8 * 0.017453292f);
    for (i = 0; i < 3; i++) {
        SpeedUp *s = &dword_78D500[i];
        Vec3 centre, at;

        centre.x = prop->pos.x;
        centre.y = prop->pos.y;
        centre.z = prop->pos.z;
        at.x = s->unk04.x + centre.x;
        at.y = s->unk04.y + centre.y;
        at.z = s->unk04.z + centre.z;
        if (s->fast)
            colour = 0x7F7F7F00;
        if (s->time < 19.0f / 12.0f) {
            float inner = s->unk14;
            float outer = s->unk10 + s->unk14;
            float fade = 1.0f - s->time * (12.0f / 19.0f);
            float alpha = NEAR_ONE(0.2f) * fade * 70.0f;
            int ring;

            if (s->fast) {
                alpha = fade * 1270.0f;
                alpha = 127.0f > alpha ? alpha : 127.0f;
            }
            for (ring = 0; ring < RINGS; ring++) {
                float radius0 = ringRadius(ring, inner, outer);
                float radius1 = ringRadius(ring + 1, inner, outer);
                float light0 = NEAR_ONE(0.05f) * (ring * 0.2f);
                float light1 = NEAR_ONE(0.05f) * ((ring + 1) * 0.2f);
                unsigned int colours[2];
                int side;

                if (light0 > 1.0f)
                    light0 = 2.0f - light0;
                if (light1 > 1.0f)
                    light1 = 2.0f - light1;
                colours[0] = (unsigned int)(light0 * alpha) | colour;
                colours[1] = (unsigned int)(light1 * alpha) | colour;
                sub_1CD90(2, 146, 0, 42, texture);
                for (side = 0; side < SIDES + 1.0f; side++) {
                    float angle = side * (6.2831855f / SIDES);
                    float cosine = COSINE(angle);
                    float sine = SINE(angle);
                    Vec3 points[2];
                    int k;

                    points[0].x = cosine * radius0 + at.x;
                    points[0].y = (radius0 * 0.0f) + at.y;
                    points[0].z = sine * radius0 + at.z;
                    points[1].x = cosine * radius1 + at.x;
                    points[1].y = (radius1 * 0.0f) + at.y;
                    points[1].z = sine * radius1 + at.z;
                    for (k = 0; k < 2; k++) {
                        Vec3 out;
                        float uv[2];

                        matRotateVec(m, &points[k]);
                        sub_215990(&points[k], &centre, &out, uv);
                        putFloat(out.x);
                        putFloat(out.y);
                        putFloat(out.z);
                        PUT_INT(swapColour(colours[k]));
                        putFloat(uv[0]);
                        putFloat(uv[1]);
                    }
                }
                sub_1D380();
            }
        }
    }
    sub_1CD60(old);
}

/* two jets of steam */
void sub_2160D0(void)
{
    Vec3 pos, dir;

    pos.x = -50.7f;
    pos.y = -6.72f;
    pos.z = -222.4f;
    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    sub_EFBD0(18, -1, &pos, &dir, 0, 0, 0, 1);
    pos.x = -48.4f;
    pos.y = -7.22f;
    pos.z = -219.8f;
    sub_EFBD0(18, -1, &pos, &dir, 0, 0, 0, 1);
}

/* a shot past or at 'MTHS' */
void sub_216190(Vec3 *from, Vec3 *dir, float range)
{
    float dist = 3.4028235e38f;
    Prop *prop = propFindByName('MTHS');
    Vec3 pos, normal;
    Damage hit;

    if (prop && sub_A2CD0(prop, from, dir, dir, 0, 1, 0, &pos, &normal, &dist, 0, 0) == prop) {
        sub_B91F0(&hit);
        hit.position = &pos;
        hit.unk2C = &normal;
        hit.target = prop;
        hit.amount = 0.0f;
        sub_BB6C0(&hit);
    }
}

#define PACK(c) ((((((*(int *)&(c)[0] << 8) | (c)[1]) << 8) | (c)[2]) << 8) | (c)[3])

/* let the guns fire that stand about in a level. The distance is read partly through gun and partly through guns[i], which the registers show */
/* v to length 1 */
static __forceinline void normalizeBy(Vec3 *v, float lenSq)
{
    if (lenSq > 0.0000001f) {
        float s = divSqrt(1.0f, lenSq);

        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
}

void sub_216230(AutoGun *guns, int count)
{
    Prop *target = propFindByName('MTHS');
    int i, k;

    for (i = 0; i < count; i++) {
        AutoGun *gun = &guns[i];
        AutoGunType *type;
        float range, before;

        if (gun->type == 6 && dword_79094C != 26)
            continue;
        if (gun->type == 5 && dword_79094C != 2)
            continue;
        if (!(byte_7DE455 == 10 && g_numPlayers > 1)) {
            Vec3 d;

            d.z = gun->pos.z - g_players[0].unk0B0;
            d.y = guns[i].pos.y - g_players[0].unk0AC;
            d.x = guns[i].pos.x - g_players[0].unk0A8;
            if (!((d.x * d.x + d.z * d.z) + (d.y * d.y) < 40000.0f))
                continue;
        }
        type = &unk_507A18[gun->type];
        before = gun->time;
        range = gun->type == 5 || gun->type == 6 ? 200.0f : 100.0f;
        gun->time += (1.0f / dword_4E8CEC) * dword_4E794C;
        if ((gun->type == 5 || gun->type == 6) && !target)
            continue;
        switch (gun->firing) {
        case 1:
            if ((int)((1.0f / type->interval) * gun->time) > (int)((1.0f / type->interval) * before)) {
                float m[16];
                Fx *fx;

                sub_152B50(m, &gun->dir);
                if (!type->inTurn) {
                    for (k = 0; k < type->numMuzzles; k++) {
                        Vec3 pos;

                        pos.x = type->muzzles[k].x;
                        pos.y = type->muzzles[k].y;
                        pos.z = type->muzzles[k].z;
                        matRotateVec(m, &pos);
                        pos.x += gun->pos.x;
                        pos.y = gun->pos.y + pos.y;
                        pos.z = gun->pos.z + pos.z;
                        fx = sub_FFDA0(0, 2, &pos, &gun->dir, range, 0xFFFF);
                        fxSetTime(fx, PACK(type->colour));
                        if (dword_79094C == 2 && !(localRand() & 3) && gun->type != 5 && gun->type != 6)
                            sub_216190(&pos, &gun->dir, 100.0f);
                    }
                } else {
                    Vec3 pos;

                    k = (int)(gun->time / type->interval) % type->numMuzzles;
                    pos.x = type->muzzles[k].x;
                    pos.y = type->muzzles[k].y;
                    pos.z = type->muzzles[k].z;
                    matRotateVec(m, &pos);
                    pos.x = gun->pos.x + pos.x;
                    pos.y = gun->pos.y + pos.y;
                    pos.z = gun->pos.z + pos.z;
                    fx = sub_FFDA0(0, 2, &pos, &gun->dir, range, 0xFFFF);
                    fxSetTime(fx, PACK(type->colour));
                    if (dword_79094C == 2 && !(localRand() & 3) && gun->type != 5 && gun->type != 6)
                        sub_216190(&pos, &gun->dir, 100.0f);
                }
            }
            if (gun->time > type->burst * gun->burst) {
                if (gun->type == 5 || gun->type == 6) {
                    Prop *prop = propFindByName('MTHS');

                    if (prop) {
                        float lenSq;

                        gun->dir.x = prop->pos.x - gun->pos.x;
                        gun->dir.y = prop->pos.y - gun->pos.y;
                        gun->dir.z = prop->pos.z - gun->pos.z;
                        lenSq = gun->dir.x * gun->dir.x + gun->dir.y * gun->dir.y + gun->dir.z * gun->dir.z;
                        normalizeBy(&gun->dir, lenSq);
                    }
                } else {
                    float turn = (float)atan2(dword_7B0CC0->unk27C.x - gun->pos.x, dword_7B0CC0->unk27C.z - gun->pos.z);
                    float up;

                    turn = (sub_153BD0() - 0.5f) * 3.1415927f + turn;
                    up = sub_153BD0() * 0.7853982f;
                    gun->dir.x = sineOf(turn) * sineOf(up);
                    gun->dir.y = cosineOf(up);
                    gun->dir.z = cosineOf(turn) * sineOf(up);
                }
                gun->time = 0.0f;
                if (type->random)
                    gun->pause = sub_153BD0();
                else
                    gun->pause = 1.0f;
                gun->firing = 0;
            }
            break;
        case 0:
            if (gun->time > gun->pause * type->pause) {
                gun->time = 0.0f;
                if (type->random)
                    gun->burst = sub_153BD0();
                else
                    gun->burst = 1.0f;
                gun->firing = 1;
            }
            break;
        }
    }
}

void sub_216810(void)
{
    sub_216230(unk_507BF8, 10);
}

/* start or stop what an action names */
void sub_216820(Action *action)
{
    Prop *prop = propFindByName(action->def->name);

    if (prop) {
        if (prop->modelNum == 1337) {
            prop->state = 3;
            return;
        }
        if (prop->data) {
            Emitter **jet = &FIELD(Emitter *, prop->data, 0x128);

            if (!emitterValid(*jet)) {
                Vec3 dir;

                dir.x = 0.0f;
                dir.y = 0.0f;
                dir.z = 1.0f;
                sub_111AE0(jet, &unk_78D200, 0x8001000, &prop->pos, &dir);
            }
        }
    }
}

/* models of the pieces of the two machines that sub_2168C0 blows up, 24 bytes */
typedef struct PieceModels { int count; int model[5]; } PieceModels;
extern PieceModels dword_507D88[2];

/* thirty pieces fly off; along: they keep the speed of the prop */
void sub_2168C0(Prop *prop, int along)
{
    Vec3 pos, dir, rot, speed;
    float perSecond;
    int i, kind, next;

    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    next = 0;
    kind = prop->modelNum == 1310;
    pos.x = prop->centre.x + prop->pos.x;
    pos.y = prop->centre.y + prop->pos.y;
    pos.z = prop->centre.z + prop->pos.z;
    speed.x = prop->unk0B4 - prop->unk0E0;
    speed.y = prop->unk0B8 - prop->unk0E4;
    speed.z = prop->unk0BC - prop->unk0E8;
    if (dword_4E7944 > 0) {
        perSecond = dword_4E8CEC / dword_4E794C;
        speed.x *= perSecond;
        speed.y *= perSecond;
        speed.z *= perSecond;
    } else {
        perSecond = dword_4E8CEC;
        speed.x *= perSecond;
        speed.y *= perSecond;
        speed.z *= perSecond;
    }
    for (i = 0; i < 30; i++) {
        Prop *piece;

        rot.x = randomSigned();
        rot.y = randomSigned();
        rot.z = randomSigned();
        rot.x *= 3.1415927f;
        rot.y *= 3.1415927f;
        rot.z *= 3.1415927f;
        piece = sub_A6EC0(1, dword_507D88[kind].model[next], &pos, &rot, 0, 0);
        if (piece) {
            piece->unk0B4 = randomSigned();
            piece->unk0B8 = randomSigned();
            piece->unk0BC = randomSigned();
            piece->unk0B4 *= 40.0f;
            piece->unk0B8 *= 40.0f;
            piece->unk0BC *= 40.0f;
            if (along) {
                piece->unk0B4 += speed.x;
                piece->unk0B8 += speed.y;
                piece->unk0BC += speed.z;
            }
            piece->unk032 = 2;
            piece->unk0E0 = randomSigned();
            piece->unk0E4 = randomSigned();
            piece->unk0E8 = randomSigned();
            piece->unk0E0 *= 720.0f;
            piece->unk0E4 *= 720.0f;
            piece->unk0E8 *= 720.0f;
            piece->unk0C0 = piece->unk0E0;
            piece->heading = piece->unk0E4;
            piece->unk0C8 = piece->unk0E8;
        }
        next = (next + 1) % dword_507D88[kind].count;
    }
    sub_EFBD0(16, 0, &pos, &dir, 0, 0, 0.0f, 1);
}

/* a piece that was thrown: it falls and turns */
void sub_216CB0(Prop *prop)
{
    prop->unk0B8 -= dword_4E794C * (1.0f / dword_4E8CEC) * 9.8f;
    prop->pos.x += (dword_4E794C * (1.0f / dword_4E8CEC)) * prop->unk0B4;
    prop->pos.y += (dword_4E794C * (1.0f / dword_4E8CEC)) * prop->unk0B8;
    prop->pos.z += (dword_4E794C * (1.0f / dword_4E8CEC)) * prop->unk0BC;
    prop->unk0C0 += (prop->hitPos.x * (1.0f / dword_4E8CEC)) * dword_4E794C;
    prop->heading += (prop->hitPos.y * (1.0f / dword_4E8CEC)) * dword_4E794C;
    prop->unk0C8 += (prop->hitPos.z * (1.0f / dword_4E8CEC)) * dword_4E794C;
    prop->unk032 = 2;
    sub_AC560(prop);
}

float sub_217020(void)
{
    return flt_75C0E0 * (1.0f / 3.0f);
}

void sub_217030(void)
{
    Prop *prop = propFindByName('MTHS');
    if (prop)
        prop->state = 2;
}

/* the angle of the way x, z in degrees; a guess, as in j/boss.c */
#define HEADING_OF(x, z) ((float)atan2((x), (z)) * 57.2957764f)

/* a puff of smoke somewhere on the ship that falls */
static __forceinline void shipSmoke(Prop *prop)
{
    Vec3 up, at;
    float angle, away;
    Vec3 *pos = &prop->pos;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    dword_75C0DC -= 0.025f;
    angle = (syncRand() * 2.3283064e-10f) * 6.2831855f;
    away = (syncRand() * 2.3283064e-10f) * 170.0f;
    at.x = COSINE(angle) * away;
    at.y = 10.0f;
    at.z = SINE(angle) * away;
    matRotateVec(prop->matrix, &at);
    at.x = pos->x + at.x;
    at.y = pos->y + at.y;
    at.z = pos->z + at.z;
    sub_111AE0(0, &unk_7B0A80, 0x1000, &at, &up);
    sub_10EAE0(15.0f, 15.0f);
}

/* the large ship 'MTHS': 0 it comes, 1 it is there, 2 it shoots at who stands below it, 3 it falls, 4 it lies and burns, 5 it breaks.
   NONMATCHING: 4 instructions: y of the smoke in state 4 adds the two operands the other way round; the lower limit of unk0E4 starts from a copy of the upper one in the original.
   Differential test, seeds 1, 77 and 5303: INCOMPLETE, no run different, but only 0, 2 and 2 conclusive (memory and instruction limit, up to 28% of the code).
   1,000 own runs on made-up valid records, all of the code executed: the same (evidence, no verdict) */
void sub_217050(Prop *prop)
{
    Vec3 dir = { 0.0f, 1.0f, 0.0f };
    float volume = 0.0f;
    int i;

    if (!dword_4E7944)
        return;
    for (i = 0; i < prop->unk01C; i++) {
        if (prop->health > 0.0f)
            prop->panes[i]->flags |= 0xC00;
        else
            prop->panes[i]->flags &= ~0xC00;
    }
    sub_2157B0(prop);
    if (prop->state != 5) {
        Vec3 push;

        push.x = (randomFloat() - 0.5f) * 2.0f;
        push.y = (randomFloat() - 0.5f) * 2.0f;
        push.z = (randomFloat() - 0.5f) * 2.0f;
        prop->unk0E0 += (STEP * 5.0f) * push.x;
        prop->unk0E4 += (STEP * 5.0f) * push.y;
        prop->unk0E8 += (STEP * 5.0f) * push.z;
        for (i = 0; i < dword_4E7944; i++) {
            prop->unk0E0 *= 0.99f;
            prop->unk0E8 *= 0.99f;
            prop->unk0E4 *= 0.9603f;
        }
        prop->unk0C0 += STEP * prop->unk0E0;
        prop->heading += (1.0f / dword_4E8CEC) * prop->unk0E4 * dword_4E794C;
        prop->unk0C8 += (1.0f / dword_4E8CEC) * prop->unk0E8 * dword_4E794C;
        if (prop->state != 3 && prop->state != 4) {
            float turn, most, least;

            prop->unk0E0 -= ((1.0f / dword_4E8CEC) * prop->unk0C0) * dword_4E794C * 0.16f;
            turn = prop->unk0D0 - prop->heading;
            while (turn <= -180.0f)
                turn += 360.0f;
            while (turn > 180.0f)
                turn -= 360.0f;
            prop->unk0E4 += ((1.0f / dword_4E8CEC) * turn) * dword_4E794C * 0.08f;
            most = dword_79094C == 26 ? 7.5f : 24.0f;
            least = 0.0f - most;
            prop->unk0E4 = MAX(least, MIN(most, prop->unk0E4));
            prop->unk0E8 -= ((1.0f / dword_4E8CEC) * prop->unk0C8) * dword_4E794C * 0.16f;
        }
        prop->unk0CC += STEP;
        if (prop->unk0CC > 0.2f) {
            int mask = 1 << (syncRand() % 7 + 1);

            prop->obj->shownParts ^= mask;
            prop->unk0CC = 0.0f;
        }
        if (prop->state) {
            if (!(prop->flags & 0x1000))
                matRotateVec(prop->matrix, &dir);
            prop->unk0B4 += (STEP * 2.0f) * dir.x;
            prop->unk0B8 += (STEP * 2.0f) * dir.y;
            prop->unk0BC += (STEP * 2.0f) * dir.z;
            prop->unk0B8 -= STEP * 2.0f;
            if (prop->state == 3 || prop->state == 4) {
                float part = prop->state == 4 ? 0.25f : 1.0f;

                prop->unk0B4 += STEP * part * 3.0f;
                prop->unk0BC += STEP * part * 1.8f;
                prop->unk0B8 -= STEP * part * 2.0f;
            }
        }
        for (i = 0; i < dword_4E7944; i++) {
            prop->unk0B4 *= 0.999f;
            prop->unk0B8 *= 0.999f;
            prop->unk0BC *= 0.999f;
        }
        prop->pos.x += STEP * prop->unk0B4;
        prop->pos.y += STEP * prop->unk0B8;
        prop->pos.z += STEP * prop->unk0BC;
    }
    switch (prop->state) {
    case 0: {
        Vec3 way;
        float distance;

        way.x = -500.0f - prop->pos.x;
        way.y = 50.0f - prop->pos.y;
        way.z = -220.0f - prop->pos.z;
        distance = way.z * way.z + way.y * way.y + way.x * way.x;
        prop->unk0D0 = HEADING_OF(way.x, way.z) - 90.0f;
        if (distance < 90000.0f) {
            prop->obj->shownParts &= ~1;
            ownerDisableEmitters(prop);
            prop->unk0D0 = -20.0f;
        }
        if (distance < 1.0f) {
            prop->timer = 0.0f;
            prop->state = 1;
        }
        if (distance > 0.0000001f) {
            float s = divSqrt(1.0f, distance);

            way.x *= s;
            way.y *= s;
            way.z *= s;
        }
        prop->pos.x += (STEP * 21.0f) * way.x;
        prop->pos.y += (STEP * 21.0f) * way.y;
        prop->pos.z += (STEP * 21.0f) * way.z;
        volume = 3.0f;
        break;
    }
    case 1:
        prop->unk0D0 = -20.0f;
        prop->obj->shownParts &= ~1;
        volume = 2.0f;
        break;
    case 2: {
        int below = -1;

        for (i = 0; i < g_numPlayers; i++) {
            if (prop->health > 0.0f)
                g_players[i].target = prop;
            if (g_players[i].place.x < -56.0f && g_players[i].place.x > -67.0f && g_players[i].place.z < -47.8f
             && g_players[i].place.z > -88.04f && (below == -1 || (syncRand() & 1)))
                below = i;
        }
        prop->timer -= STEP;
        if (prop->timer < 0.0f && below != -1) {
            Vec3 from;
            struct Projectile *shot;
            float half;

            dir.x += ((syncRand() * 2.3283064e-10f) - 0.5f) * 1.2f;
            dir.z += ((syncRand() * 2.3283064e-10f) - 0.5f) * 1.2f;
            normalizeBy(&dir, dir.z * dir.z + dir.y * dir.y + dir.x * dir.x);
            prop->timer = (syncRand() * 2.3283064e-10f) * 4.0f;
            half = prop->unk1C0.y * 0.5f;
            from.x = half * dir.x + prop->pos.x;
            from.y = half * dir.y + prop->pos.y;
            from.z = half * dir.z + prop->pos.z;
            shot = sub_EA9C0(50, &from, &dir, 1.5f, prop, 0, 6, 0, g_players[below].unkF54, 0, 2, 0.0f);
            if (shot)
                shot->goal = g_players[below].prop;
        }
        prop->unk0D0 = -20.0f;
        prop->obj->shownParts &= ~1;
        volume = 2.0f;
        dword_75C0DC = 0.0f;
        if (prop->health < prop->maxHealth * 0.5f
         && syncRand() % (unsigned int)((prop->health / prop->maxHealth * 2.0f + 0.2f) * dword_4E8CEC) == 0)
            shipSmoke(prop);
        break;
    }
    case 3:
        prop->obj->shownParts = 1;
        prop->unk0D0 = -20.0f;
        if (absf(prop->heading + 20.0f) < 5.0f) {
            prop->unk0C8 -= STEP * 2.0f;
        } else {
            prop->unk0C8 -= (1.0f / dword_4E8CEC) * cosineOf(DEG(prop->heading + 20.0f)) * dword_4E794C * 2.0f;
            prop->unk0C0 += (1.0f / dword_4E8CEC) * sineOf(DEG(prop->heading + 20.0f)) * dword_4E794C * 2.0f;
        }
        prop->unk0E8 = 0.0f;
        if (prop->pos.y < 6.6f) {
            prop->timer = 0.0f;
            prop->state = 4;
            sub_46A00(404, 0.1f, 1.0f, 0.95f);
        }
        dword_75C0DC += STEP;
        if (dword_75C0DC > 0.025f)
            shipSmoke(prop);
        break;
    case 4: {
        float m[16];
        Vec3 at;

        sub_A14B0((Mtx *)m, prop, 1, 0);
        prop->timer += STEP;
        dword_75C0DC += STEP;
        for (i = 0; i < g_numPlayers; i++) {
            Player *player = &g_players[i];

            if (player->prop && player->prop->health > 0.0f) {
                player->unkFBC = syncRand() * 2.3283064e-10f;
                player->unkFC0 = 0.85f;
            }
        }
        at.x = prop->pos.x;
        at.z = prop->pos.z;
        at.y = -45.5f;
        at.x += prop->unk1C0.x * (2.0f / 3.0f);
        at.z += prop->centre.z;
        dword_78D040.scale.z = (6.6f - prop->pos.y) * 2.0f;
        if (!emitterValid(dword_78D360)) {
            Vec3 way;

            way.x = 0.7f;
            way.y = 0.68f;
            way.z = 0.11f;
            sub_111AE0(&dword_78D360, &dword_78D040, 0, &at, &way);
        } else {
            sub_10EB90(dword_78D360, 6.6f - prop->pos.y + 1.0f);
            emitterSetPos(dword_78D360, &at);
        }
        if (dword_75C0DC > 0.025f)
            shipSmoke(prop);
        if (prop->timer > 3.0f) {
            for (i = 0; i < 10; i++) {
                Vec3 fire, up;
                float away = (syncRand() * 2.3283064e-10f) * prop->unk1C0.x * 0.4f;

                fire.x = sineOf((i * 0.1f) * 6.2831855f) * away;
                fire.y = 20.0f;
                fire.z = cosineOf((i * 0.1f) * 6.2831855f) * away;
                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                matTransformPoint(m, &fire);
                sub_111AE0(0, &unk_7B01C0, 0x1000, &fire, &up);
                sub_10EAE0(15.0f, 15.0f);
                sub_10EB70(2.0f);
                sub_111AE0(0, &unk_7B0080, 0x1000, &fire, &up);
                sub_10EAE0(15.0f, 15.0f);
                sub_10EB70(2.0f);
                sub_111AE0(0, &unk_7AFD60, 0x1000, &fire, &up);
                sub_10EAE0(15.0f, 15.0f);
                sub_10EB70(2.0f);
            }
            prop->timer = 0.0f;
            prop->state = 5;
            flt_75C0E0 = 3.0f;
        }
        break;
    }
    case 5: {
        Vec3 from, to, angles;
        Prop *next;

        from.x = prop->pos.x;
        from.y = prop->pos.y;
        from.z = prop->pos.z;
        to.x = dword_7B0CC0->unk27C.x - from.x;
        to.y = dword_7B0CC0->unk27C.y - from.y;
        to.z = dword_7B0CC0->unk27C.z - from.z;
        normalizeBy(&to, to.z * to.z + to.y * to.y + to.x * to.x);
        sub_FAC70(dword_7B0C7C->num, &from, &to, 150.0f, 1.0f);
        next = sub_15BA10('PTCZ');
        if (next)
            dword_7B0C7C->target = next;
        angles.x = prop->unk0C0;
        angles.y = prop->heading;
        angles.z = prop->unk0C8;
        propCreate(1338, &prop->pos, &angles, 0, 0);
        propFree(prop);
        break;
    }
    }
    approachValue(&dword_75C0E4, volume, STEP * 0.5f);
    sub_468A0(&prop->sound22C, &prop->pos, 403, dword_75C0E4, 500.0f, 1.0f, 0);
}

/* a cell is shot */
void sub_218650(Damage *hit)
{
    Prop *prop = hit->target;

    prop->health -= hit->amount;
    if (hit->type == 26) {
        prop->timer += hit->amount;
        prop->state = 1;
    }
    if (prop->health <= 0.0f || hit->type == 36) {
        propFree(prop);
        if (prop->setup->unk00 == 'CEL1' || prop->setup->unk00 == 'CEL2' || prop->setup->unk00 == 'CEL3'
         || prop->setup->unk00 == 'CEL4' || prop->setup->unk00 == 'CEL5' || prop->setup->unk00 == 'CEL6') {
            sub_EFBD0(40, hit->type, &hit->target->pos, hit->direction, hit->weapon, 0, 0, 1);
            sub_2274C0(3, 0);
        } else {
            sub_EFBD0(47, hit->type, &hit->target->pos, hit->direction, hit->weapon, 0, 0, 1);
        }
    }
}

/* shake a prop with a body for a while */
void sub_218740(Prop *prop)
{
    if (prop->state) {
        Vec3 pos, push;

        push.x = 0.0f;
        push.y = 8.0f;
        push.z = 0.0f;
        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        pos.y -= prop->centre.y;
        pos.x += (1.0f / 4294967296.0f * syncRand() - 0.5f) * prop->unk1C0.x * 2.0f;
        pos.z += ((1.0f / 4294967296.0f * syncRand()) - 0.5f) * prop->unk1C0.z * 2.0f;
        prop->timer -= dword_4E7944 * (1.0f / dword_4E8CEC) * 5.0f;
        if (prop->timer < 0.0f) {
            prop->timer = 0.0f;
            prop->state = 0;
        }
        push.y *= MIN(prop->timer, 1.0f);
        sub_16C980(prop->body, &pos, &push);
    }
}

void sub_2188B0(Damage *hit)
{
    if (!dword_75C0E8)
        dword_75C0E8 = actionFind('YTUO');
    if (sub_234270(dword_75C0E8))
        sub_BA230(hit);
}

int sub_2188E0(Prop *prop, int msg)
{
    int result = 0;
    switch (msg) {
    case 6:
        sub_9E720(prop, sub_2188B0);
        result = -1;
        break;
    }
    return result;
}

/* guns that change hands during two animations */
void sub_218910(void)
{
    Prop *who = sub_163730('RBS1');

    if (who) {
        if (sub_61570(who, 0x2000) && modelGetAnimSlot(who)->anim == 2588) {
            Chr *chr = who->chr;
            Chr *player = dword_7B0C7C->prop->chr;

            sub_1BA2B0(player, 25, 8);
            sub_1BFCA0(player, 25);
            sub_1BA130(chr, 25);
            sub_1BFC00(chr, 27);
        }
        if (sub_61570(who, 1) && modelGetAnimSlot(who)->anim == 2588) {
            Chr *chr = who->chr;

            sub_1BA130(chr, 27);
            sub_1BFC00(chr, 25);
        }
    }
    who = sub_163730('SD01');
    if (who) {
        if (sub_61570(who, 1) && modelGetAnimSlot(who)->anim == 2563) {
            Chr *chr = who->chr;

            sub_1BA130(chr, 32);
            sub_1BFC00(chr, 25);
        }
        if (sub_61570(who, 2) && modelGetAnimSlot(who)->anim == 2563) {
            Chr *chr = who->chr;
            Chr *player = dword_7B0C7C->prop->chr;

            sub_1BA130(chr, 0);
            sub_1BFC00(chr, 32);
            sub_1BA2B0(player, 32, 6);
            sub_1BFCA0(player, 32);
            sub_1BA130(player, 32);
        }
        if (sub_61570(who, 0x2000) && modelGetAnimSlot(who)->anim == 2563) {
            Chr *chr = who->chr;

            sub_1BA130(chr, 25);
            sub_1BFC00(chr, 0);
        }
    }
}

void sub_218AB0(void)
{
    sub_A5E40(1306);
    sub_A5E40(1309);
    sub_A5E40(1310);
    sub_A5E40(1311);
    sub_A5E40(1318);
    sub_A5E40(1323);
    sub_A5E40(1325);
    sub_A5E40(1326);
    sub_A5E40(1327);
    sub_A5E40(1328);
    sub_A5E40(1329);
    sub_A5E40(1330);
    sub_A5E40(1331);
    sub_A5E40(1332);
    sub_A5E40(1333);
    sub_A5E40(1336);
    sub_A5E40(1342);
    sub_A5E40(1307);
    sub_A5E40(1861);
    sub_A5E40(1337);
    sub_A5E40(1335);
    sub_A5E40(1345);
    sub_A5E40(1338);
    sub_45590(5113);
    sub_45590(3376);
    sub_45590(5111);
    sub_45590(5104);
    sub_45590(5105);
    sub_45590(5106);
    sub_45590(5107);
    sub_45590(5108);
    sub_45590(5109);
    sub_45590(403);
    sub_45590(404);
    sub_45590(390);
    sub_45590(392);
    sub_45590(393);
    sub_45590(394);
    sub_45590(395);
    sub_45590(396);
}

/* while flt_75C0E0 runs down: fade the picture and shake every living player */
void sub_218C50(void)
{
    if (flt_75C0E0 > 0.0f) {
        float level = flt_75C0E0 * (1.0f / 3.0f);
        float alpha = level * 0.6f;
        int i;

        overlaySetAlpha(0, alpha);
        if (byte_7DE455 == 10 && g_numPlayers > 1)
            overlaySetAlpha(1, alpha);
        playersSetShake(0.1f, level * 1.5f, level * 0.7f);
        flt_75C0E0 -= dword_4E794C * (1.0f / dword_4E8CEC);
        for (i = 0; i < g_numPlayers; i++) {
            Player *player = &g_players[i];

            if (player->prop && player->prop->health > 0.0f) {
                player->unkFBC = randomFloat() * 0.2f + 0.8f;
                player->unkFC0 = 0.94f;
            }
        }
    } else {
        overlaySetAlpha(0, 0.0f);
    }
}

void sub_218DB0(void)
{
    flt_75C0E0 = 0;
}

static __inline int soundPlay(int id)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.id = id;
    return sub_45820(&sound);
}

void sub_218DC0(void)
{
    if (dword_507DB8 < 0) {
        switch (dword_79094C) {
        case 2:
            dword_507DB8 = soundPlay(16);
            break;
        case 64:
            dword_507DB8 = soundPlay(5671);
            break;
        default:
            dword_507DB8 = soundPlay(18);
            break;
        }
    }
}

void sub_218E60(void)
{
    int count = sub_25F370('OMBH', 0);
    int need = 10;

    switch (byte_7DE455) {
    case 0:
        need = 7;
        break;
    case 1:
        need = 15;
        break;
    case 2:
        need = 25;
        break;
    }
    if (count >= need)
        sub_2274C0(5, 0);
}

static int dword_75C0EC;
/* a hit on the machines of the level; the large one leans away from it */
void sub_2193A0(Damage *hit)
{
    Prop *prop = hit->target;

    if (prop->modelNum != 1337) {
        AutoGun *gun = prop->data;
        Vec3 dir;

        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        prop->health -= hit->amount;
        if (gun) {
            Emitter **smoke = (Emitter **)((char *)gun + 0x128);

            if (!emitterValid(*smoke) && prop->health < prop->maxHealth * 0.5f) {
                sub_111AE0(smoke, &unk_78D200, 0x8001000, &prop->pos, &dir);
            } else if (prop->health < 0.0f) {
                sub_2168C0(prop, 1);
                propFree(prop);
            }
        }
    } else {
        if (prop->state == 5 || prop->state == 3 || prop->state == 4)
            return;
        if (hit->position && hit->unk2C) {
            int i, recent = 0;

            for (i = 0; i < 3; i++)
                if (dword_78D500[i].time < 1.5833334f && dword_78D500[i].time < 0.2638889f)
                    recent++;
            if (recent == 0) {
                Vec3 pos;

                pos.x = prop->pos.x;
                pos.y = prop->pos.y;
                pos.z = prop->pos.z;
                dword_78D500[dword_75C0EC].unk14 = 0.0f;
                dword_78D500[dword_75C0EC].unk10 = 0.0f;
                dword_78D500[dword_75C0EC].time = 0.0f;
                dword_78D500[dword_75C0EC].unk04.x = hit->position->x - pos.x;
                dword_78D500[dword_75C0EC].unk04.y = hit->position->y - pos.y;
                dword_78D500[dword_75C0EC].unk04.z = hit->position->z - pos.z;
                dword_78D500[dword_75C0EC].unk04.x -= hit->unk2C->x * 5.0f;
                dword_78D500[dword_75C0EC].unk04.y -= hit->unk2C->y * 5.0f;
                dword_78D500[dword_75C0EC].unk04.z -= hit->unk2C->z * 5.0f;
                dword_75C0EC = (dword_75C0EC + 1) % 3;
            }
        }
        if (dword_79094C == 26 && hit->unk0C && hit->unk0C->modelNum == 230)
            prop->health -= hit->amount;
        if (prop->health < prop->maxHealth * 0.5f && hit->position && hit->unk2C && syncRand() % 10 == 0)
            sub_EFBD0(20, -1, hit->position, hit->unk2C, 0, 0, 0.0f, 1);
        if (prop->health < 0.0f) {
            if (dword_7B0C7C && dword_7B0C7C->target == prop)
                dword_7B0C7C->target = 0;
            prop->state = 3;
            actionStartByName('MTHS');
        }
    }
}

/* a gun on a wall: it shoots straight ahead from its two muzzles in turn while a ship is in front of it.
   NONMATCHING: one byte, the second test of inFront is a `je` in the original and a `jbe` in ours, the same for an unsigned number.
   The second test is probably a plain `if (inFront)`; with it the compiler drops the test, because the first one has decided it. In the original it did not know that yet: the first condition is written another way.
   Differential test, seeds 1, 77 and 5303: INCOMPLETE, no run different (194 to 197 the same, 53% of the code) */
void sub_21A120(Prop *prop)
{
    WallGun *gun = prop->data;
    Vec3 dir = { 0.0f, 0.0f, 1.0f };
    unsigned int inFront = 0;
    PartPoint *third = 0;
    float m[16];
    Vec3 pos;
    Prop *ships[30];
    Vec3 *muzzles[2];
    int count, i, type;

    if (prop->name == 'LNSB') {
        AnimSlot *slot = modelGetAnimSlot(prop);
        int frame, last;
        Vec3 at;

        animSlotGetFrames(slot, &frame, &last);
        at.x = prop->centre.x + prop->pos.x;
        at.y = prop->centre.y + prop->pos.y;
        at.z = prop->centre.z + prop->pos.z;
        for (i = last + 1; i <= frame; i++) {
            Vec3 way;

            switch (i) {
            case 182:
                way.x = 0.0f;
                way.y = -1.0f;
                way.z = 0.0f;
                sub_EFBD0(29, -1, &at, &way, prop, 0, 0.0f, 1);
                break;
            case 128:
                way.x = 0.0f;
                way.y = 1.0f;
                way.z = 0.0f;
                sub_EFBD0(39, -1, &at, &way, prop, 0, 0.0f, 1);
                break;
            }
        }
    }
    sub_153550(m, prop->pos.x, prop->pos.y, prop->pos.z);
    matMul(m, prop->obj->mtx, m);
    matRotateVec(m, &dir);
    if (dword_4E7944) {
        prop->unk0E0 = prop->unk0B4;
        prop->unk0E4 = prop->unk0B8;
        prop->unk0E8 = prop->unk0BC;
        prop->unk0B4 = prop->obj->mtx[12] + prop->pos.x;
        prop->unk0B8 = prop->obj->mtx[13] + prop->pos.y;
        prop->unk0BC = prop->obj->mtx[14] + prop->pos.z;
    }
    count = propGroupList('SHIP', ships, 30);
    for (i = 0; i < count; i++) {
        if (prop != ships[i]) {
            Vec3 d;

            d.z = prop->pos.z - ships[i]->pos.z;
            d.y = prop->pos.y - ships[i]->pos.y;
            d.x = prop->pos.x - ships[i]->pos.x;
            if (d.x * d.x + d.y * d.y + d.z * d.z < 8100.0f) {
                Vec3 to;

                to.x = ships[i]->pos.x - prop->pos.x;
                to.y = ships[i]->pos.y - prop->pos.y;
                to.z = ships[i]->pos.z - prop->pos.z;
                normalizeBy(&to, to.z * to.z + to.y * to.y + to.x * to.x);
                if (to.z * dir.z + to.y * dir.y + to.x * dir.x > cosineOf(0.5235988f))
                    inFront = 1;
            }
        }
    }
    prop->timer -= (1.0f / dword_4E8CEC) * dword_4E7944;
    if (gun) {
        PartPoint *first, *second;

        if (emitterValid(gun->smoke)) {
            emitterSetPos(gun->smoke, &prop->pos);
            emitterSetRot(gun->smoke, &dir);
        }
        if (prop->modelNum == 1306) {
            first = &partMesh(prop->obj->model, 0)->points[2];
            second = &partMesh(prop->obj->model, 0)->points[3];
        } else {
            first = &partMesh(prop->obj->model, 0)->points[1];
            second = &partMesh(prop->obj->model, 0)->points[2];
            third = &partMesh(prop->obj->model, 0)->points[0];
        }
        pos.x = first->pos.x;
        pos.y = first->pos.y;
        pos.z = first->pos.z;
        matTransformPoint(m, &pos);
        fxSetPos(gun->lights[0], &pos);
        pos.x = second->pos.x;
        pos.y = second->pos.y;
        pos.z = second->pos.z;
        matTransformPoint(m, &pos);
        fxSetPos(gun->lights[1], &pos);
        if (third) {
            pos.x = third->pos.x;
            pos.y = third->pos.y;
            pos.z = third->pos.z;
            matTransformPoint(m, &pos);
            fxSetPos(gun->lights[2], &pos);
        }
    }
    if (prop->modelNum == 1306 || prop->modelNum == 1309) {
        muzzles[0] = &partMesh(prop->obj->model, 0)->points[0].pos;
        muzzles[1] = &partMesh(prop->obj->model, 0)->points[1].pos;
        type = 46;
    } else {
        muzzles[0] = &partMesh(prop->obj->model, 2)->points[0].pos;
        muzzles[1] = &partMesh(prop->obj->model, 3)->points[0].pos;
        type = 45;
    }
    if (prop->timer < 0.0f) {
        prop->state++;
        if (!inFront)
            prop->timer = 0.0f;
        else
            prop->timer += 0.2f;
        if (inFront > 0) {
            Vec3 *muzzle = muzzles[prop->state % 2];

            pos.x = muzzle->x;
            pos.y = muzzle->y;
            pos.z = muzzle->z;
            matTransformPoint(m, &pos);
            sub_EA9C0(type, &pos, &dir, 8.0f, prop, 0, 6, 0, prop->roomNum, 0, 2, 0.0f);
        }
    }
}

/* a new prop of one of these levels gets its rooms, handlers and effects */
void sub_21A710(Prop *prop)
{
    int i;

    switch (prop->modelNum) {
    case 1297:
        prop->rooms[0] = 1;
        prop->rooms[1] = 2;
        prop->rooms[2] = 3;
        prop->rooms[3] = 7;
        prop->roomNum = 2;
        prop->numRooms = 4;
        break;
    case 1298:
        prop->rooms[0] = 3;
        prop->rooms[1] = 4;
        prop->rooms[2] = 7;
        prop->roomNum = 7;
        prop->numRooms = 3;
        break;
    case 1301:
        prop->rooms[0] = 9;
        prop->rooms[1] = 12;
        prop->rooms[2] = 13;
        prop->rooms[3] = 4;
        prop->roomNum = 12;
        prop->numRooms = 4;
        break;
    case 1302:
        prop->rooms[0] = 1;
        prop->rooms[1] = 2;
        prop->rooms[2] = 3;
        prop->roomNum = 2;
        prop->numRooms = 3;
        break;
    case 1303:
        prop->rooms[0] = 3;
        prop->rooms[1] = 4;
        prop->rooms[2] = 5;
        prop->rooms[3] = 6;
        prop->rooms[4] = 7;
        prop->rooms[5] = 8;
        prop->rooms[6] = 26;
        prop->rooms[7] = 10;
        prop->rooms[8] = 6;
        prop->roomNum = 6;
        prop->numRooms = 9;
        break;
    case 1299:
    case 1300:
    case 1304:
        prop->flags |= 0x40000000;
        prop->roomNum = 213;
        break;
    case 1305:
        prop->flags |= 0x40020000;
        prop->rooms[0] = 19;
        prop->rooms[1] = 23;
        prop->rooms[2] = 25;
        prop->roomNum = 19;
        prop->numRooms = 3;
        break;
    case 1306:
    case 1309:
    case 1310:
    case 1311: {
        WallGun *gun = prop->data;

        prop->roomNum = 213;
        prop->state = 0;
        prop->flags |= 0x44000410;
        sub_A5CE0(prop, 3, sub_21A120);
        if (gun) {
            prop->maxHealth = prop->health = 5.0f;
            sub_9E720(prop, sub_2193A0);
            sub_A5CE0(prop, 12, sub_219380);
            gun->lights[0] = sub_101660(&gun->lights[0], 127, 0, &prop->pos, 0xFFFF);
            S32(gun->lights[0]->data, 0x2B0) = prop->modelNum == 1306 || prop->modelNum == 1309 ? 1 : 2;
            fxSetConeAngle(gun->lights[0], 40.0f);
            gun->lights[1] = sub_101660(&gun->lights[1], 127, 0, &prop->pos, 0xFFFF);
            S32(gun->lights[1]->data, 0x2B0) = prop->modelNum == 1306 || prop->modelNum == 1309 ? 1 : 2;
            fxSetConeAngle(gun->lights[1], 40.0f);
            if (prop->modelNum == 1310 || prop->modelNum == 1311) {
                gun->lights[2] = sub_101660(&gun->lights[2], 127, 0, &prop->pos, 0xFFFF);
                S32(gun->lights[2]->data, 0x2B0) = prop->modelNum == 1306 || prop->modelNum == 1309 ? 1 : 2;
                fxSetConeAngle(gun->lights[2], 40.0f);
            }
        }
        break;
    }
    case 1307:
    case 1308:
    case 1312:
        break;
    case 1325:
    case 1326:
    case 1327:
    case 1328:
    case 1329:
    case 1330:
    case 1331:
    case 1332:
    case 1333:
        sub_AE240(prop, 3.0f, 8);
        sub_A5CE0(prop, 3, sub_216CB0);
        break;
    case 1336: {
        Vec3 zero = { 0.0f, 0.0f, 0.0f };

        prop->state = 1;
        sub_111AE0(&dword_78D554, &dword_78D460, 0x200000, &zero, &zero);
        sub_A5CE0(prop, 4, sub_216E00);
        break;
    }
    case 1338:
        for (i = 0; i < prop->numEmitters; i++) {
            if (emitterValid(prop->emitters[i])) {
                sub_10EB50(prop->emitters[i], 0.33f);
                emitterSetFlags(prop->emitters[i], 0x21000, 0);
            }
        }
        prop->obj->shownParts = 3;
        prop->rooms[0] = prop->roomNum = 213;
        break;
    case 1337:
        prop->unk032 = 2;
        prop->obj->shownParts = syncRand() & 0xFE;
        prop->obj->shownParts |= 1;
        prop->rooms[0] = prop->roomNum = 213;
        prop->numRooms = 1;
        prop->flags |= 0x40020010;
        prop->state = 0;
        sub_A5CE0(prop, 3, sub_217050);
        for (i = 0; i < prop->numEmitters; i++) {
            if (emitterValid(prop->emitters[i]))
                sub_10EB10(prop->emitters[i], 2.0f, 2.0f);
        }
        sub_9E720(prop, sub_2193A0);
        sub_A5CE0(prop, 10, sub_215B50);
        prop->health = prop->maxHealth = 250.0f;
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);
        dword_75C0E4 = 0.0f;
        break;
    case 1341:
        prop->state = 0;
        prop->maxHealth = prop->health = 2.0f;
        prop->flags |= 0x10;
        for (i = 0; i < prop->numEmitters; i++) {
            if (emitterValid(prop->emitters[i])) {
                sub_10EB10(prop->emitters[i], 0.075f, 0.075f);
                emitterSetOwnerNoFollow(prop->emitters[i], prop);
            }
        }
        sub_9E720(prop, sub_218650);
        sub_A5CE0(prop, 3, sub_218740);
        prop->body = sub_16C170(prop, 1);
        sub_172760(prop->body, prop, 3, -1, 0x200D80);
        break;
    }
}

void sub_21AD00(void)
{
    sub_218DC0();
    sub_219CA0();
    sub_216810();
    if (!(g_gameFlags & 0x40)) {
        sub_218C50();
        sub_218910();
        sub_218E60();
        sub_879C0(14);
        sub_879C0(20);
        sub_879C0(24);
    }
}

void sub_21AD50(void)
{
    int i;

    dword_507DB8 = -1;
    sub_218EB0();
    if (!(g_gameFlags & 0x40)) {
        flt_75C0E0 = 0.0f;
        sub_227A50((int)sub_215790);
        memset(dword_78D500, 0, sizeof(dword_78D500));
        for (i = 0; i < 3; i++)
            dword_78D500[i].time = 3.4028235e38f;
        g_pathNodes[sub_9CC40(1244)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1491)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(1565)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(1495)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(1040)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(1023)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1522)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(1526)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(1533)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(1525)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(1534)].flags |= 0x10000;
    }
}

void sub_21AF30(void)
{
    dword_75C0F0 = memAlloc(ALIGN16(sizeof(Chatter)), 1);
}

void sub_21AF50(void)
{
    memset(dword_75C0F0, 0, sizeof(*dword_75C0F0));
    dword_75C0F0->handle = -1;
    dword_75C0F0->time = sub_153BD0() * 50.0f + 10.0f;
}

/* somebody says something every 20 to 60 seconds */
void sub_21AF90(void)
{
    if (dword_4E7944) {
        if (dword_75C0F0->handle >= 0) {
            if (!sub_45540(dword_75C0F0->handle))
                dword_75C0F0->handle = -1;
        } else {
            if ((dword_75C0F0->time -= dword_4E794C * (1.0f / dword_4E8CEC)) <= 0.0f) {
                dword_75C0F0->handle = soundPlay(sub_461C0(dword_75C0F0->last = mathRandomExcept(6929, 6940, dword_75C0F0->last)));
                dword_75C0F0->time = sub_153BD0() * 40.0f + 20.0f;
            }
        }
    }
}

/* a train: it runs over whoever stands in its box, and gets dark at both ends of its way */
void sub_21B070(Prop *prop)
{
    Vec3 box[2];
    int i, light;

    prop->pos.z += dword_4E7944 * prop->unk0BC * 140.0f / dword_4E8CEC;
    sub_45610(prop->sound22C, sub_A5A60(prop));
    debugNull("TF", sub_A5A60(prop), 2.0f, 0x6464801E, (100 << 24) | (((sub_45540(prop->sound22C) ? 100 : 20) & 0xFF) << 16) | (((sub_45540(prop->sound22C) ? 128 : 20) & 0xFF) << 8) | 128);
    switch (prop->state) {
    case 1:
        if (prop->pos.z > 155.0f) {
            sub_A5CE0(prop, 3, 0);
            prop->state = 0;
        }
        break;
    case 2:
        if (prop->pos.z < -80.0f) {
            sub_A5CE0(prop, 3, 0);
            prop->state = 0;
        }
        break;
    }
    box[0].x = prop->centre.x - prop->unk1C0.x;
    box[0].y = prop->centre.y - prop->unk1C0.y;
    box[0].z = prop->centre.z - prop->unk1C0.z;
    box[1].x = prop->unk1C0.x + prop->centre.x;
    box[1].y = prop->centre.y + prop->unk1C0.y;
    box[1].z = prop->unk1C0.z + prop->centre.z;
    box[0].x += prop->pos.x;
    box[0].y += prop->pos.y;
    box[0].z += prop->pos.z;
    box[1].x += prop->pos.x;
    box[1].y += prop->pos.y;
    box[1].z += prop->pos.z;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        Prop *who = chr->prop;

        if (!(chr->flags24 & 8)) {
            Vec3 pos;

            pos.x = who->centre.x + who->pos.x;
            pos.y = who->centre.y + who->pos.y;
            pos.z = who->centre.z + who->pos.z;
            if (box[0].x > pos.x || pos.x > box[1].x || box[0].y > pos.y || pos.y > box[1].y || box[0].z > pos.z || pos.z > box[1].z)
                continue;
            sub_BD090(who);
        }
    }
    if (prop->pos.z < -45.0f)
        light = -127 - (int)((prop->pos.z - -70.0f) * -5.08f);
    else if (prop->pos.z > 130.0f)
        light = -127 - (int)((155.0f - prop->pos.z) * -5.08f);
    else
        return;
    if (light) {
        sub_A9030(prop, 0, light, light, light, 0, 0, 0);
        sub_A9030(prop, 1, light, light, light, 0, 0, 0);
    }
}

/* a train comes from one end or from the other */
static void sub_21B320(Prop *prop)
{
    if (prop && !prop->state) {
        prop->unk0BC = randomFloat() * 0.1f + 0.95f;
        prop->sound22C = sub_21D00((unsigned int)(syncRand() * (1.0f / 4294967296.0f) + 0.5f) + 1572, 40.0f, prop->unk0BC, 1.5f, sub_A5A60(prop));
        sub_A5CE0(prop, 3, sub_21B070);
        if (randomFloat() > 0.5f) {
            prop->pos.z = -80.0f;
            prop->state = 1;
        } else {
            prop->pos.z = 155.0f;
            prop->unk0BC = -prop->unk0BC;
            prop->state = 2;
        }
    }
}

void sub_21B440(void)
{
    sub_21B320(propFindByName('TRAM'));
    sub_21B320(propFindByName('TRA2'));
}

void sub_21B470(Prop *prop)
{
    switch (prop->modelNum) {
    case 155:
        prop->state = 0;
        return;
    case 152:
        prop->obj->shownParts = 3;
        break;
    case 153:
        prop->obj->shownParts = 3;
        break;
    case 156:
        prop->obj->shownParts = 3;
        break;
    default:
        return;
    }
    sub_9E720(prop, sub_BD190);
    prop->health = prop->maxHealth = 2.0f;
    prop->unk1DC = 0.5f;
}

void sub_219380(Prop *prop)
{
    if (prop->name == 'RBCR')
        sub_2168C0(prop, 0);
}

void sub_21B510(Action *trigger)
{
    dword_78D020.unk00 = trigger->def->unk0C;
    dword_78D020.time = dword_4E8CEC * 86.4f;
}

void sub_21B540(void)
{
    Prop *who = sub_163730('R110');

    if (who && sub_61570(who, 0x2000) && modelGetAnimSlot(who)->anim == 1995) {
        Chr *chr = who->chr;
        Chr *player = dword_7B0C7C->prop->chr;

        sub_1BA2B0(player, 25, 8);
        sub_1BFCA0(player, 25);
        sub_1BA130(chr, 25);
        sub_1BFC00(chr, 27);
        sub_1BFAA0(player, 56);
    }
}

/* time a part needs to fall down to pos */
float sub_21B5C0(Prop *prop, Vec3 *pos)
{
    BossPart *part = prop->data;
    float gravity = (part->unk0A ? 5.0f : 50.0f) * 0.5f;
    float speed = prop->unk0D0;
    float drop = (prop->pos.y - pos->y) * gravity * 4.0f;

    return ((float)sqrt(MAX(speed * speed - drop, 0.0f)) - speed) / (gravity * 2.0f);
}

/* a part is shot. The one a player shoots at himself breaks at once */
void sub_21B650(Damage *hit)
{
    BossPart *part = hit->target->data;

    if (!hit->attacker || hit->attacker->modelNum != hit->target->modelNum) {
        if (part->unk06 != 6 && hit->attacker && hit->attacker->player)
            hit->target->health = -1.0f;
        else
            hit->target->health -= hit->amount;
        if (!part->state && hit->target->health < 0.0f) {
            part->state = 1;
            part->unk0C = 0.0f;
        }
    }
}

/* a fan that sways. x and z of the first vector are the same product in the original: probably meant to be sine and cosine */
void sub_21B6D0(Prop *prop)
{
    float *data = prop->data;

    prop->unk0D0 += dword_4E794C * (1.0f / dword_4E8CEC);
    data[7] = prop->unk0D0 * 0.62831855f;
    data[6] = sineOf(prop->unk0D0 * 0.1f);
    data[0] = cosineOf(data[6]) * sineOf(data[7]);
    data[1] = -cosineOf(data[6]);
    data[2] = cosineOf(data[6]) * sineOf(data[7]);
    data[3] = 0.0f;
    data[4] = 0.0f;
    data[5] = 1.0f;
    matRotateVec(prop->obj->mtx, (Vec3 *)data);
    matRotateVec(prop->obj->mtx, (Vec3 *)&data[3]);
}

/* the first player who takes it over */
void sub_21B840(Prop *prop, Prop *who)
{
    if (!dword_78D01C && (byte_7DE455 == 10 && g_numPlayers > 1 || sub_2273C0(7))) {
        dword_78D02C = who->player;
        dword_78D01C = 1;
        sub_2274C0(5, 0);
    }
}

void sub_21B8A0(Prop *prop)
{
    prop->timer -= dword_4E794C * (1.0f / dword_4E8CEC);
    if (prop->timer < 0.0f) {
        Vec3 dir;

        dir.x = 0.0f;
        dir.y = 1.0f;
        dir.z = 0.0f;
        sub_EFBD0(19, 23, &prop->pos, &dir, 0, 0, 0, 1);
        propFree(prop);
    }
}

/* shot until it breaks into its parts */
void sub_21B920(Damage *hit)
{
    Prop *prop = hit->target;

    prop->health -= hit->amount;
    if (prop->health <= 0.0f) {
        Vec3 pos, dir;

        prop->health = 0.0f;
        if (hit->position) {
            pos.x = hit->position->x;
            pos.y = hit->position->y;
            pos.z = hit->position->z;
        } else {
            pos.x = prop->centre.x + prop->pos.x;
            pos.y = prop->centre.y + prop->pos.y;
            pos.z = prop->centre.z + prop->pos.z;
        }
        if (hit->unk2C) {
            dir.x = -hit->unk2C->x;
            dir.y = -hit->unk2C->y;
            dir.z = -hit->unk2C->z;
        } else if (hit->direction) {
            dir.x = hit->direction->x;
            dir.y = hit->direction->y;
            dir.z = hit->direction->z;
        } else {
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
        }
        sub_16EAB0(prop, ((1 << prop->obj->model->numParts) - 1) & ~(prop->obj->shownParts | 30), 1, 0, &pos, &dir,
                   hit->amount * 100000.0f, 1, 8, 0);
        propFree(prop);
    }
}

/* the machine that must not be lost */
void sub_21BA80(Damage *hit)
{
    if (!hit->weapon || !hit->weapon->player)
        hit->target->health -= hit->amount * (1.0f / 30.0f);
    if (hit->target->health < 0.0f && !dword_78D000 && dword_78D01C) {
        Vec3 pos, dir;

        dword_78D000 = 1;
        dir.x = 0.0f;
        dir.y = 1.0f;
        dir.z = 0.0f;
        pos.x = hit->target->pos.x;
        pos.y = hit->target->pos.y;
        pos.z = hit->target->pos.z;
        pos.y += 11.0f;
        sub_EFBD0(18, 23, &pos, &dir, 0, 0, 0, 1);
        if (dword_7DE30C == 7) {
            dword_7DE45C |= 0x10000;
            sub_67450(0);
        }
    }
}

int sub_21BB90(Prop *prop, int msg)
{
    if (msg == 6)
        sub_9E720(prop, sub_21BA80);
    return 0;
}

int sub_21BBB0(Prop *prop, int msg)
{
    switch (msg) {
    case 6:
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);
        g_players[0].target = prop;
        break;
    case 3:
    case 5:
        g_players[0].target = 0;
        break;
    }
    return 0;
}

/* part of a shot at one thing goes to the one the player has to destroy */
void sub_21BC00(Prop *prop, Damage *hit)
{
    if (hit->weapon && hit->weapon->modelNum == 1367 && U8(prop->data, 0x58) & 1 && sub_179F00(g_players)
     && !(byte_7DE455 == 10 && g_numPlayers > 1) && g_players[0].target) {
        Damage copy = *hit;

        copy.target = g_players[0].target;
        copy.amount *= 5.0f;
        sub_BB6C0(&copy);
    }
}

/* the first of four props that is whole and can be seen */
/* the nearest prop of the four groups that it can see; what it had is let go when a player has taken it.
   NONMATCHING: two stack slots and two registers are exchanged. Differential test INCOMPLETE
   (a third of the code executed; no difference with seeds 1, 77 and 5303) */
Prop *sub_21BCA0(Prop *prop)
{
    Prop *found;
    float best;
    int i, j;

    if (S32(prop->data, 4) && FIELD(Prop *, prop->data, 4)->player)
        S32(prop->data, 4) = 0;
    found = 0;
    best = 3.4028235e38f;
    for (i = 0; i < 4; i++) {
        Prop *list[20];
        int n = propGroupList(dword_509028[i], list, 20);

        for (j = 0; j < n; j++) {
            if (list[j]->modelNum != 1369 && list[j]->modelNum != 1366 && !(list[j]->flags & 0x80000000)) {
                Vec3 d;
                float distance;

                d.x = list[j]->pos.x - prop->pos.x;
                d.y = list[j]->pos.y - prop->pos.y;
                d.z = list[j]->pos.z - prop->pos.z;
                distance = d.x * d.x + d.y * d.y + d.z * d.z;
                if (distance < best) {
                    int flags = list[j]->flags & 0x60;

                    list[j]->flags &= ~flags;
                    if (!sub_88C60(prop->roomNum, &prop->pos, &d, 0, 0, 0, 0, 0x2410278, 0, 0)) {
                        found = list[j];
                        best = distance;
                    }
                    list[j]->flags |= flags;
                }
            }
        }
    }
    return found;
}

/* the first character within its range that it can see */
Prop *sub_21BEB0(Prop *prop)
{
    Vec3 from;
    Prop *found = 0;
    void *data = prop->data;
    int i;

    for (i = 0; i < dword_74C37C && !found; i++) {
        Chr *chr = dword_7A3580[i];
        Prop *other = chr->prop;
        Vec3 d;

        if ((!sub_D6DD0(chr->type48) || sub_278040(chr)) && chr->type48 != 32 && !(chr->flags24 & 8)) {
            from.x = prop->centre.x + prop->pos.x;
            from.y = prop->centre.y + prop->pos.y;
            from.z = prop->centre.z + prop->pos.z;
            d.x = chr->neckPos.x - from.x;
            d.y = chr->neckPos.y - from.y;
            d.z = chr->neckPos.z - from.z;
            if (d.x * d.x + d.y * d.y + d.z * d.z < F32(data, 0x64) * F32(data, 0x64)) {
                int otherFlags = other->flags;
                int flags = prop->flags;

                other->flags &= ~0x60;
                prop->flags &= ~0x60;
                if (!sub_88C60(prop->roomNum, &from, &d, 0, 0, 0, 0, 0x2111070, 1, 0))
                    found = other;
                other->flags = otherFlags;
                prop->flags = flags;
            }
        }
    }
    return found;
}

Prop *sub_21BE30(Prop *prop)
{
    Chr *chr = prop->chr;
    Unit **target = sub_17A190(chr);
    Prop *found = 0;
    int i;

    chr->target = found;
    for (i = 0; i < 4; i++) {
        Prop *other = propFindByName(dword_509038[i]);

        if (other && other->health > 0.0f && sub_244B20((*target)->prop, other, 1, 0)) {
            found = other;
            break;
        }
    }
    return found;
}

/* materials of a room model whose flags are changed here; Material is in src/c/material.c, 48 bytes */
#define MATERIAL_UNK1A(model, n) ((model)->materials[n].unk1A)

/* the lights of room 113 */
void sub_21C040(Action *action)
{
    Prop *room = bgGetRoomObj(113);

    if (action->def->unk0C) {
        sub_FA360(0, 1);
        sub_FA360(1, 1);
        MATERIAL_UNK1A(room->obj->model, 222) &= ~1;
        MATERIAL_UNK1A(room->obj->model, 224) &= ~1;
        soundPlay(849);
    } else {
        sub_FA360(0, 0);
        sub_FA360(1, 0);
        MATERIAL_UNK1A(room->obj->model, 222) |= 1;
        MATERIAL_UNK1A(room->obj->model, 224) |= 1;
    }
}

/* flicker: while the light of room 113 is weak, three spots on the screen light up now and then, and fade */
void sub_21C110(void)
{
    Prop *room = bgGetRoomObj(113);
    int i;

    dword_78CEE0.brightness *= 0.9f;
    if (room && room->obj && room->obj->model && room->obj->model->materials) {
        void *material = room->obj->model->materials;

        if (S32(material, 0x29B4) && S32(material, 0x2A14) && F32(S32(material, 0x29B4), 0x30) > 0.1f &&
            F32(S32(material, 0x29B4), 0x30) < 0.4f && !(syncRand() % (dword_4E8CEC / 4))) {
            dword_78CEE0.brightness = 1.0f;
            for (i = 0; i < 3; i++) {
                dword_78CEE0.places[dword_78CEE0.next].x = (syncRand() * 2.3283064e-10f) * dword_7E71C8->width + dword_7E71C8->x0;
                dword_78CEE0.places[dword_78CEE0.next].y = (syncRand() * 2.3283064e-10f) * dword_7E71C8->height + dword_7E71C8->y0;
                dword_78CEE0.fade[dword_78CEE0.next] = 1.0f;
                dword_78CEE0.next = (dword_78CEE0.next + 1) % 5;
            }
        }
    }
    for (i = 0; i < 5; i++)
        dword_78CEE0.fade[i] *= 0.8f;
}

/* a flash of the lamps: spots on the screen, a darker picture, and it hurts everybody a little.
   The place of the hit is taken from player 5, because the counter of the first loop is used: this is in the original */
void sub_21C2E0(void)
{
    int texture, width, height, i, j;

    sub_19650(0);
    sub_19D70(2);
    texture = texGetId(655);
    sub_1ED50(texture);
    width = g_texTable->info[texture].width;
    height = g_texTable->info[texture].height;
    for (i = 0; i < 5; i++) {
        int n = (dword_78CEE0.next + i) % 5;
        float dark = 1.0f - dword_78CEE0.fade[n];
        unsigned char light = (unsigned char)((int)(dword_78CEE0.fade[n] * 255.0f) & 0x7F);

        if (dword_78CEE0.fade[n] > 0.01f)
            sub_1F090((int)(dword_78CEE0.places[n].x - width / 2), (int)(dword_78CEE0.places[n].y - height / 2),
                (int)(dword_78CEE0.places[n].x + width / 2), (int)(dword_78CEE0.places[n].y + height / 2), 0, 0, width * 16, height * 16,
                COLOUR((light >> 1) + 79, (int)(dark * 111.0f), (int)(dark * 127.0f), light));
    }
    if (dword_78CEE0.brightness > 0.01f) {
        sub_F9CB0(3, ((int)(dword_78CEE0.brightness * 255.0f) & 0x7F) | 0x7F000000, dword_78CEE0.brightness * 2.0f);
        for (j = 0; j < g_numPlayers; j++) {
            if (g_players[j].prop && g_players[j].prop->health >= 1.0f) {
                Vec3 normal, dir;
                Damage hit;

                normal.x = 1.0f;
                normal.y = 0.0f;
                normal.z = 0.0f;
                dir.x = -1.0f;
                dir.y = 0.0f;
                dir.z = 0.0f;
                sub_B91F0(&hit);
                hit.target = g_players[j].prop;
                hit.position = (Vec3 *)&g_players[i].unk0A8;
                hit.unk14 = 21;
                hit.type = 21;
                hit.amount = 0.2f;
                hit.unk2C = &normal;
                hit.direction = &dir;
                sub_BB6C0(&hit);
            }
        }
    }
}

/* y and z are added first */
static __inline float squareSum(float x, float y, float z)
{
    return (y * y + z * z) + x * x;
}

static __inline void addTo(Vec3 *out, Vec3 *in)
{
    out->x += in->x;
    out->y += in->y;
    out->z += in->z;
}

/* parts of model 1367 that come too near to each other are pushed apart.
   NONMATCHING: one byte shorter; the last of the three sums (z of the first part) loads its two values the other way round, 3 instructions. Differential test INCOMPLETE with
   seeds 1, 77 and 5303: 360 runs the same each, none different, 15% executed; on made-up valid records 800 runs the same, all of the code (evidence, not a verdict) */
void sub_21C580(void)
{
    Prop *all[8];
    Prop *list[20];
    int count = 0;
    int i, j;

    for (i = 0; i < 4; i++) {
        int n = propGroupList(dword_509028[i], list, 20);

        for (j = 0; j < n; j++) {
            if (list[j]->modelNum == 1367)
                all[count++] = list[j];
        }
    }
    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {
            Prop *a = all[i];
            Prop *b = all[j];
            Vec3 d, push;
            float distSq;

            distSq = squareSum(a->pos.x - b->pos.x, a->pos.y - b->pos.y, a->pos.z - b->pos.z);
            if (distSq < 900.0f && distSq < 49.0f) {
                float s;

                d.x = a->pos.x - b->pos.x;
                d.y = a->pos.y - b->pos.y;
                d.z = a->pos.z - b->pos.z;
                s = divSqrt(7.0f, d.x * d.x + d.y * d.y + d.z * d.z);
                push.x = s * d.x;
                push.y = s * d.y;
                push.z = s * d.z;
                push.x -= d.x;
                push.y -= d.y;
                push.z -= d.z;
                push.x *= 0.5f;
                push.y *= 0.5f;
                push.z *= 0.5f;
                addTo(&a->pos, &push);
                b->pos.x -= push.x;
                b->pos.y -= push.y;
                b->pos.z -= push.z;
            }
        }
    }
}

void sub_21C750(void)
{
    sub_A5E40(1369);
    sub_A5E40(1366);
    sub_A5E40(1367);
    sub_A5E40(1368);
    sub_45590(1256);
    sub_45590(1257);
    sub_45590(1255);
    sub_45590(3157);
}

/* camera behind a character */
void sub_21C7B0(Prop *prop)
{
    float pitch = MAX(dword_75C100, -85.0f);
    float c;
    Vec3 dir;

    pitch = DEG(pitch);
    c = cosineOf(pitch);
    dir.x = cosineOf(-DEG(flt_75C0FC)) * c;
    dir.y = sineOf(pitch);
    dir.z = sineOf(-DEG(flt_75C0FC)) * c;
    dword_78CF40.type = 3;
    dword_78CF40.pos.x = prop->chr->neckPos.x;
    dword_78CF40.pos.y = prop->chr->neckPos.y;
    dword_78CF40.pos.z = prop->chr->neckPos.z;
    dword_78CF40.pos.y += 1.0f;
    dword_78CF40.pos.x += dir.x * 4.5f;
    dword_78CF40.pos.y += dir.y * 4.5f;
    dword_78CF40.pos.z += dir.z * 4.5f;
    dword_78CF40.rot.x = dir.x;
    dword_78CF40.rot.y = dir.y;
    dword_78CF40.rot.z = dir.z;
}

static __inline float wrap360(float x)
{
    return x - (float)floor(x * (1.0f / 360.0f)) * 360.0f;
}

/* the player looks out of the machine: turns with the sticks, aims and fires its two weapons.
   NONMATCHING: the registers of sine and cosine are exchanged where the way to the side is made (2 instructions without that), and dword_75C100 is loaded early before
   the first comparison. Differential test INCOMPLETE with seeds 1, 77 and 5303 */
void sub_21C900(int unused, Player *player)
{
    Vec3 at, dir, hit, side;
    int fire = 0;
    float c;
    int inverted = player->settings->flags & 1;
    Point2 turn;                /* by the two sticks, y up and down */
    Prop *prop;

    turn.x = -(sub_CF200(player, 17) * dword_4E794C);
    turn.y = sub_CF200(player, 16) * dword_4E794C;

    dword_75C100 = wrap360((inverted ? -1.0f : 1.0f) * turn.y + dword_75C100);
    if (dword_75C100 > 60.0f && dword_75C100 < 280.0f)
        dword_75C100 = 60.0f;
    else if (dword_75C100 < 300.0f && dword_75C100 > 80.0f)
        dword_75C100 = 300.0f;
    flt_75C0FC = wrap360(turn.x * 2.0f + flt_75C0FC);
    side.z = SINE(DEG(flt_75C0FC + 90.0f));
    c = COSINE(DEG(flt_75C0FC + 90.0f));
    side.x = c * -1.0f;
    side.y = 0.0f;
    at.x = side.z * 0.5f + dword_7B0CC0->unk27C.x;
    at.y = dword_7B0CC0->unk27C.y;
    at.z = c * 0.5f + dword_7B0CC0->unk27C.z;
    prop = sub_88C60(dword_7B0CC0->room, &at, &dword_7B0CC0->unk334, 1, &hit, 0, 0, 0x2000070, 0, 0);
    if (prop && prop->modelNum == 1367)
        off_509048->target = prop->id;
    switch (off_509048->state) {
    case 0:
        off_509048->time -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (off_509048->time < 0.0f)
            off_509048->time = 0.0f;
        if (prop)
            off_509048->state = 1;
        break;
    case 1:
        off_509048->time += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (off_509048->time > 0.5f)
            off_509048->state = 2;
        break;
    case 2:
        sub_2274C0(6, 0);
        break;
    }
    at.y -= 0.5f;
    if (prop) {
        dir.x = hit.x - at.x;
        dir.y = hit.y - at.y;
        dir.z = hit.z - at.z;
        normalizeBy(&dir, dir.z * dir.z + dir.y * dir.y + dir.x * dir.x);
    } else {
        dir.x = dword_7B0CC0->unk334.x;
        dir.y = dword_7B0CC0->unk334.y;
        dir.z = dword_7B0CC0->unk334.z;
    }
    dword_75C104 += dword_4E7944;
    if (dword_75C104 > 3) {
        dword_75C104 -= 3;
        fire = 1;
    }
    if (padGetButtons(player->num) & 0x800) {
        Projectile *shot;

        at.x += side.x;
        at.y += side.y;
        at.z += side.z;
        soundPlay(1255);
        shot = sub_EA9C0(11, &at, &dir, 2.0f, 0, 0, 0, 0, dword_7B0CC0->room, 0, 2, 0.0f);
        if (shot && off_509048->state == 2) {
            shot->goal = objFromId(&off_509048->target);
            shot->flags |= 0x10000000;
        }
    } else if (sub_42760(player->num) & 0x400 && fire) {
        at.x -= side.x;
        at.y -= side.y;
        at.z -= side.z;
        sub_46570(&dword_4E7274, 1.0f, 0.3f, 0);
        dword_4E7274 = soundPlay(3157);
        sub_EA9C0(4, &at, &dir, 4.0f, 0, 0, 0, 0, dword_7B0CC0->room, 0, 1, 0.0f);
    }
}

void sub_21CE80(void)
{
    approachValue(&dword_75C0F4, g_gameFlags & 0x200 ? 0.25f : 1.0f, 0.02f);
    sub_468A0(&dword_75C0F8, 0, 32, dword_75C0F4, 50.0f, 1.0f, 0);
}

void sub_21CEE0(void)
{
    Prop *room = bgGetRoomObj(113);

    MATERIAL_UNK1A(room->obj->model, 222) |= 1;
    MATERIAL_UNK1A(room->obj->model, 224) |= 1;
    sub_218EB0();
    memset(&dword_78D020, 0, sizeof(dword_78D020));
    sub_616D0(0, dword_508D50, 7);
    sub_616D0(1, dword_508DF8, 7);
    sub_61720(dword_508D50, dword_508DF8);
    g_pathNodes[sub_9CC40(1835)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1823)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1822)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1842)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1833)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1821)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1831)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1839)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1818)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1819)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1830)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1828)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1827)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1837)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1841)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1840)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1853)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1850)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1603)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1576)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1572)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1857)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1861)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1588)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1587)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1030)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1882)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1876)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1879)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1874)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1871)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1870)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1868)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1633)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1866)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1864)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1908)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1907)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1904)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1905)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1915)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1916)].flags |= 0x10000;
    dword_78D030 = 0;
    dword_78D01C = 0;
    dword_78CED8 = 0;
    dword_78D02C = 0;
    dword_75C0F8 = -1;
    dword_75C0F4 = 0.0f;
}

/* while sub_21B510 has it on, shots strike near the player, the sooner the more he moves; each comes from the place nearest to him */
void sub_21D520(void)
{
    if (dword_4E7944 && dword_78D020.unk00) {
        float step = (1.0f / dword_4E8CEC) * dword_4E794C;
        float dx = dword_7B0C7C->place.x - dword_7B0C7C->unk14C.x;
        float dy = dword_7B0C7C->place.y - dword_7B0C7C->unk14C.y;
        float dz = dword_7B0C7C->place.z - dword_7B0C7C->unk14C.z;

        dword_78D020.wait -= step;
        dword_78D020.time += (float)sqrt(dz * dz + dy * dy + dx * dx) / step;
        dword_78D020.time -= dword_4E794C * dword_78D020.time * (1.0f / 90.0f);
        if (dword_78D020.wait < 0.0f) {
            Vec3 dir, at;
            int nearest = -1, i;
            float best = 3.4028235e38f;
            float angle = randomFloat() * 6.2831855f;
            float away = ((syncRand() * 2.3283064e-10f) * 0.5f + 0.75f) * dword_78D020.time * 0.012f;
            SoundRequest sound;

            dir.x = COSINE(angle);
            dir.y = 0.0f;
            dir.z = SINE(angle);
            at.x = dir.x * away + dword_7B0C7C->place.x;
            at.y = dir.y * away + dword_7B0C7C->place.y;
            at.z = dir.z * away + dword_7B0C7C->place.z;
            for (i = 0; i < 5; i++) {
                float distance = DISTANCE_SQ(dword_7B0C7C->place, dword_508EA8[i].pos);

                if (distance < best) {
                    best = distance;
                    nearest = i;
                }
            }
            dir.x = at.x - dword_508EA8[nearest].pos.x;
            dir.y = at.y - dword_508EA8[nearest].pos.y;
            dir.z = at.z - dword_508EA8[nearest].pos.z;
            normalizeBy(&dir, dir.z * dir.z + dir.y * dir.y + dir.x * dir.x);
            at.x = dir.x * 0.5f + dword_508EA8[nearest].pos.x;
            at.y = dir.y * 0.5f + dword_508EA8[nearest].pos.y;
            at.z = dir.z * 0.5f + dword_508EA8[nearest].pos.z;
            sub_45390(&sound);
            sound.range = 100.0f;
            sound.volume = 1.5f;
            sound.hasPos = 1;
            sound.id = 3143;
            sound.pos.x = at.x;
            sound.pos.y = at.y;
            sound.pos.z = at.z;
            sub_45820(&sound);
            sub_EA9C0(9, &at, &dir, 16.0f, 0, 0, 0, 0, dword_508EA8[nearest].room, 0, 2, 0.0f);
            dword_78D020.wait = randomFloat() + 0.1f;
        }
    }
}

/* place and angles of one of four points of the model */
void sub_21DA70(Prop *prop, int index, Vec3 *pos, Vec3 *rot)
{
    float m[16];
    int id = 0;
    PartPoint *point;

    sub_A14B0((Mtx *)m, prop, 1, 0);
    switch (index) {
    case 0:
        id = 10;
        break;
    case 1:
        id = 11;
        break;
    case 2:
        id = 12;
        break;
    case 3:
        id = 13;
        break;
    }
    point = (PartPoint *)PART_POINTS(prop->obj->model, id >> 16) + (id & 0xFFFF);
    pos->x = point->pos.x;
    pos->y = point->pos.y;
    pos->z = point->pos.z;
    matTransformPoint(m, pos);
    rot->x = prop->unk0C0 + point->unk0C[0];
    rot->y = prop->heading + point->unk0C[1];
    rot->z = prop->unk0C8 + point->unk0C[2];
}

/* make the four parts */
void sub_21DB50(Prop *prop, int flags)
{
    Boss *boss = prop->data;
    int kind = flags & 0xFF;
    PropLight *light = &boss->light;
    int i;

    boss->unkCA0 = 15;
    boss->unkCA2 = 0;
    for (i = 0; i < 4; i++) {
        BossPart *part = &boss->parts[i];
        Vec3 pos, rot;
        Prop *made;

        sub_21DA70(prop, i, &pos, &rot);
        made = propCreate(1368, &pos, &rot, 0, 0);
        made->data = part;
        made->state = 0;
        if (kind == 65) {
            part->unk06 = 6;
            part->unk0A = 1;
        }
        boss->ids[i] = made->id;
        part->owner = prop->id;
    }
    memset(light, 0, sizeof(*light));
    for (i = 0; i < 9; i++)
        ((float *)light)[i] = -1.0f;
    light->colour[2].x = 0.0f;
    light->colour[2].y = 0.33f;
    light->colour[2].z = 0.5f;
    light->strength[2] = 1.0f;
    light->pitch[2] = 1.5079645f;
    light->yaw[2] = 1.6336281f;
    prop->light = light;
    prop->obj->unk1F6 |= 0x10;
}

static __forceinline void addAlong(Vec3 *out, Vec3 *v, Vec3 *d, float scale)
{
    float x = d->x * scale, y = d->y * scale, z = d->z * scale;

    out->x = v->x + x;
    out->y = v->y + y;
    out->z = v->z + z;
}

/* a point is moved along a direction */
static __forceinline void moveAlong(Vec3 *v, Vec3 *d, float scale)
{
    v->x += d->x * scale;
    v->y += d->y * scale;
    v->z += d->z * scale;
}

/* NONMATCHING: 2 of 330 instructions: in the loop the product for end.y stands one instruction too early, before an independent one;
   the same in 1,000 own runs on made-up valid records (100% executed, 50 of 50 planted mistakes seen); difftest INCOMPLETE (seeds 1, 77, 5303: no usable run) */
/* a cone of light from point 8 of the model, in the direction dir; side is across it */
void sub_21DCA0(Prop *prop, Vec3 *dir, Vec3 *side)
{
    int texture = texGetId(808);
    float m[16];
    Vec3 at, end;
    float size;
    int i;
    float quarter = 1.5707964f, straight = 0.0f, reach = 100.0f, width = 4.0f;      /* names guessed */

    sub_A14B0((Mtx *)m, prop, 1, 0);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    if (prop->modelNum != 1369) {
        at.x = ((PartPoint *)PART_POINTS(prop->obj->model, 0))[8].pos.x;
        at.y = ((PartPoint *)PART_POINTS(prop->obj->model, 0))[8].pos.y;
        at.z = ((PartPoint *)PART_POINTS(prop->obj->model, 0))[8].pos.z;
    } else {
        at.x = ((PartPoint *)PART_POINTS(prop->obj->model, 0))[8].pos.x;
        at.y = ((PartPoint *)PART_POINTS(prop->obj->model, 0))[8].pos.y;
        at.z = ((PartPoint *)PART_POINTS(prop->obj->model, 0))[8].pos.z;
        sub_153650(m, prop->obj->mtx);
    }
    at.y += 2.5f;
    matTransformPoint(m, &at);
    sub_1ED60(1);
    sub_19D70(2);
    sub_19650(2);
    size = prop->unk0D0 * 0.25f;
    for (i = -10; i < 11; i++) {
        unsigned int light = syncRand();

        addAlong(&end, &at, dir, (float)i * COSINE(quarter) * width + COSINE(straight) * reach);
        moveAlong(&end, side, (float)i * SINE(quarter) * width + SINE(straight) * reach);
        sub_1FE500(at.x, at.y, at.z, end.x, end.y, end.z, ((light & 0x1F) + 95) | 0x7F280000, 0, 33.0f, 66.0f);
    }
    sub_1CD90(2, 146, 0, 3, texture);
    PUT_FLOAT(at.x);
    PUT_FLOAT(at.y);
    PUT_FLOAT(at.z);
    PUT_INT(0x7F00287F);
    PUT_FLOAT((at.x - prop->unk0A8.x + size * 0.25f) * 0.01f);
    PUT_FLOAT(size * 0.01f);
    PUT_FLOAT(end.x);
    PUT_FLOAT(end.y);
    PUT_FLOAT(end.z);
    PUT_INT(0x287F);
    {
        float u = end.x - prop->unk0A8.x, v = end.y - prop->unk0A8.y;

        PUT_FLOAT((u + size * 0.25f) * 0.01f);
        PUT_FLOAT((v + size) * 0.01f);
    }
    addAlong(&end, &at, dir, COSINE(straight) * reach - COSINE(quarter) * 40.0f);
    moveAlong(&end, side, SINE(straight) * reach - SINE(quarter) * 40.0f);
    PUT_FLOAT(end.x);
    PUT_FLOAT(end.y);
    PUT_FLOAT(end.z);
    PUT_INT(0x287F);
    {
        float u = end.x - prop->unk0A8.x, v = end.y - prop->unk0A8.y;

        PUT_FLOAT((u + size * 0.25f) * 0.01f);
        PUT_FLOAT((v + size) * 0.01f);
    }
    sub_1D380();
}

/* the prop with this id; the id is cleared when it is gone */
static __inline Prop *propFromId(unsigned int *id)
{
    unsigned int n = *id;
    Prop *prop;

    if (n == 0)
        return 0;
    prop = &g_props[n >> 22];
    if (prop->id != n) {
        *id = 0;
        return 0;
    }
    return prop;
}

/* free the parts that are left */
void sub_21E1D0(Prop *prop)
{
    Boss *boss = prop->data;
    int i;

    for (i = 0; i < 4; i++) {
        Prop *made = propFromId(&boss->ids[i]);

        if (boss && made) {
            BossPart *part = made->data;

            if (!(made->flags & 0x80000000) && part) {
                if (made->state)
                    dword_78D030--;
                emitterRelease(part->emitter);
                fxFree(part->fx);
                propFree(made);
            }
        }
    }
}

void sub_21E1B0(Prop *prop)
{
    sub_21DCA0(prop, (Vec3 *)((char *)prop->chr + 0xCA4), (Vec3 *)((char *)prop->chr + 0xCB0));
}

/* it flies in a circle, with its four parts; one of them is let go every half second when the time has come */
void sub_21E270(Prop *prop)
{
    float before, turn;
    Boss *boss;
    float m[16];
    int free = 1, i;

    prop->pos.x = COSINE((prop->timer * 0.15707964f)) * 50.0f + prop->unk0A8.x;
    prop->pos.z = SINE((prop->timer * 0.15707964f)) * 50.0f + prop->unk0A8.z;
    turn = (prop->timer * 0.15707964f) * 57.295776f;
    prop->heading = 0.0f - turn;
    prop->unk0B4 = SINE(0.0f - (prop->timer * 0.15707964f)) * 7.853982f;
    prop->unk0B8 = 0.0f;
    prop->unk0BC = COSINE(0.0f - (prop->timer * 0.15707964f)) * 7.853982f;
    before = prop->timer;
    prop->timer += (1.0f / dword_4E8CEC) * dword_4E794C;
    prop->unk0D0 += (1.0f / dword_4E8CEC) * dword_4E794C;
    boss = prop->data;
    boss->yaw = prop->unk0D0 * 0.62831855f;
    boss->pitch = SINE(prop->unk0D0 * 0.1f);
    boss->unkCA4.x = COSINE(boss->pitch) * SINE(boss->yaw);
    boss->unkCA4.y = 0.0f - COSINE(boss->pitch);
    boss->unkCA4.z = COSINE(boss->pitch) * SINE(boss->yaw);
    boss->unkCB0.x = 0.0f;
    boss->unkCB0.y = 0.0f;
    boss->unkCB0.z = 1.0f;
    sub_A14B0((Mtx *)m, prop, 0, 0);
    matRotateVec(m, &boss->unkCA4);
    matRotateVec(m, &boss->unkCB0);
    if ((prop->name & 0xFF) == 'G')
        free = 0;
    if ((prop->name & 0xFFFFFF) == '11A')
        if (dword_78D030 >= 4 || !dword_78D01C)
            free = 0;
        else
            free = 1;
    for (i = 0; i < 4; i++) {
        Prop *made = propFromId(&boss->ids[i]);

        if (free && ((unsigned short)boss->unkCA0 & (1 << i)) && (float)fmod(before, 0.5) > (float)fmod(prop->timer, 0.5)) {
            if (dword_78D01C)
                dword_78CED8 = 1;
            dword_78D030++;
            free = 0;
            boss->unkCA0 &= ~(1 << i);
            made->state = 1;
        }
        if ((unsigned short)boss->unkCA0 & (1 << i)) {
            Vec3 pos, rot;

            sub_21DA70(prop, i, &pos, &rot);
            made->pos.x = pos.x;
            made->pos.y = pos.y;
            made->pos.z = pos.z;
            made->unk0B4 = prop->unk0B4;
            made->unk0B8 = prop->unk0B8;
            made->unk0BC = prop->unk0BC;
            made->unk0C0 = rot.x;
            made->heading = rot.y;
            made->unk0C8 = rot.z;
        }
    }
}

/* the light behind a part that flies */
static __forceinline void partLight(Prop *prop, BossPart *part)
{
    part->fx = sub_101660(&part->fx, 127, 0x40000000, &prop->pos, 0xFFFF);
    part->fx->data = part->fxData;
    memset(part->fx->data, 0, sizeof(part->fxData));
    fxSetConeAngle(part->fx, 60.0f);
}

static __inline float halfTurn(float angle)
{
    while (angle <= -180.0f)
        angle += 360.0f;
    while (angle > 180.0f)
        angle -= 360.0f;
    return angle;
}

/* how far it still is to goal along the way of its place */
static __inline float wayAlong(BossPart *part, Prop *prop, Vec3 *goal)
{
    Vec3 d;

    d.x = goal->x - prop->pos.x;
    d.y = goal->y - prop->pos.y;
    d.z = goal->z - prop->pos.z;
    return dword_508F98[part->from].dir.z * d.z + dword_508F98[part->from].dir.y * d.y + dword_508F98[part->from].dir.x * d.x;
}

#define SECONDS_PER_TICK (1.0f / dword_4E8CEC)
/* seconds since the last tick. STEP as a function: the first factor in a local */
static __inline float tickSeconds(void)
{
    float seconds = SECONDS_PER_TICK;

    return seconds * dword_4E794C;
}

/* what is left of the speed upwards after a tick: less near its height */
static __inline float partDrag(BossPart *part, Prop *prop, float want)
{
    if (PART_HEIGHT(part) > prop->pos.y && want == PART_HEIGHT(part))
        return 0.7f;
    return 0.99f;
}

/* a part of the machine of sub_220350 on its own: state 1 it drops and another prop takes its place, 2 it catches itself, 3 it flies, 4 it goes.
   NONMATCHING: order of loads and stores and SSE registers at four places: the light, the way to the goal (0x21F8B2), the factors of facing, the 0.8 of aim.y. `way` is a guess: with `to` alone the
   way to the player is stored part by part and the square takes other registers (0x21F880 to 0x21F955). Differential test,
   seeds 1, 77 and 5303: INCOMPLETE, no run different (342 to 352 the same, 44 to 46% of the code); on made-up valid records 1,000 runs the same, 98% of the code (evidence, not a verdict).
   HEADING_OF is a guess: with the angle written out the load of pos.y (0x21FF3D) comes in front of fpatan. In sub_217050 it changes no byte */
void sub_21E6D0(Prop *prop)
{
    BossPart *part = prop->data;
    PropLight *light;
    float glow;
    Vec3 goal;
    float m[16];
    int i;

    if (prop->state == 3)
        glow = ((syncRand() * 2.3283064e-10f) + 1.0f) * 0.5f;
    else
        glow = 0.0f;
    memset(&part->light, 0, sizeof(part->light));
    light = &part->light;
    light->ambient.x = -1.0f;
    light->ambient.y = -1.0f;
    light->ambient.z = -1.0f;
    light->colour[0].x = -1.0f;
    light->colour[0].y = -1.0f;
    light->colour[0].z = -1.0f;
    light->colour[1].y = 0.33f;
    light->colour[1].z = 0.5f;
    vecSet(&light->colour[2], glow, glow * 0.12f, glow * 0.0f);
    light->pitch[1] = 1.5079645f;
    light->yaw[1] = 1.6336281f;
    light->colour[1].x = 0.0f;
    light->strength[1] = 1.0f;
    light->strength[2] = 1.0f;
    light->pitch[2] = 0.0f - (prop->unk0C0 * 0.017453292f);
    light->yaw[2] = 0.7853982f - (prop->heading * 0.017453292f);
    prop->light = light;
    prop->obj->unk1F6 |= 0x10;
    if (dword_4E794C == 0.0f)
        return;
    switch (prop->state) {
    case 1:
        prop->unk0C8 = 0.0f;
        prop->unk032 = 2;
        prop->unk0E0 += tickSeconds() * 67.5f;
        prop->unk0C0 += SECONDS_PER_TICK * prop->unk0E0 * dword_4E794C * SLOW;
        prop->unk0B8 -= tickSeconds() * (9.8f * SLOW);
        prop->pos.x += (tickSeconds() * SLOW) * prop->unk0B4;
        prop->pos.y += (tickSeconds() * SLOW) * prop->unk0B8;
        prop->pos.z += (tickSeconds() * SLOW) * prop->unk0BC;
        prop->timer += tickSeconds() * SLOW;
        if (prop->timer > 1.25f) {
            Boss *boss = objFromId(&part->owner)->data;
            Vec3 angles;
            Prop *made;

            vecSet(&angles, prop->unk0C0, prop->heading, prop->unk0C8);
            made = propCreate(1367, &prop->pos, &angles, 0, 0);
            sub_240360(objFromId(&part->owner)->setup->unk04, made);
            made->unk0B4 = prop->unk0B4;
            made->unk0B8 = prop->unk0B8;
            made->unk0BC = prop->unk0BC;
            made->unk0E0 = prop->unk0E0;
            made->unk0E4 = prop->unk0E4;
            made->unk0E8 = prop->unk0E8;
            made->data = prop->data;
            made->state = 2;
            for (i = 0; i < 4; i++) {
                Prop *other = objFromId(&boss->ids[i]);

                if (other && other->id == prop->id) {
                    boss->ids[i] = made->id;
                    break;
                }
            }
            sub_5F460(made, 1950, 0.0f, 2.0f);
            prop->state = 4;
        }
        break;
    case 4:
        propFree(prop);
        break;
    case 2: {
        Vec3 up;
        float along;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_A14B0((Mtx *)m, prop, 0, 0);
        matRotateVec(m, &up);
        prop->unk032 = 2;
        prop->unk0E0 += mathAngleDiffDeg(prop->unk0C0, 0.0f) * SECONDS_PER_TICK * dword_4E794C * 7.5f;
        for (i = 0; i < dword_4E7944; i++)
            prop->unk0E0 *= 0.9f;
        prop->unk0C0 += SECONDS_PER_TICK * prop->unk0E0 * dword_4E794C * SLOW;
        prop->unk0B8 -= tickSeconds() * (9.8f * SLOW);
        along = ((prop->unk0BC * up.z + prop->unk0B4 * up.x) + prop->unk0B8 * up.y) * -0.2f;
        prop->unk0B4 += along * up.x;
        prop->unk0B8 += along * up.y;
        prop->unk0BC += along * up.z;
        prop->pos.x += (tickSeconds() * SLOW) * prop->unk0B4;
        prop->pos.y += (tickSeconds() * SLOW) * prop->unk0B8;
        prop->pos.z += (tickSeconds() * SLOW) * prop->unk0BC;
        if (prop->unk0B8 > -5.0f && halfTurn(0.0f - prop->unk0C0) < 0.0f) {
            prop->state = 3;
            partLight(prop, part);
        }
        break;
    }
    case 3: {
        Vec3 up, ahead, aim, to;
        float along, roll;

        ahead.x = 0.0f;
        ahead.y = 0.2f;
        ahead.z = 1.0f;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_A14B0((Mtx *)m, prop, 1, 0);
        matRotateVec(m, &up);
        matRotateVec(m, &ahead);
        up.y = 0.0f;
        along = (prop->unk0BC * ahead.z + prop->unk0B8 * ahead.y + prop->unk0B4 * ahead.x) * 0.001f;
        prop->unk0B4 += along * up.x;
        prop->unk0B8 += along * up.y;
        prop->unk0BC += along * up.z;
        prop->unk0B4 += (SECONDS_PER_TICK * PART_SPEED(part) * dword_4E794C * SLOW) * ahead.x;
        prop->unk0B8 += (SECONDS_PER_TICK * PART_SPEED(part) * dword_4E794C * SLOW) * ahead.y;
        prop->unk0BC += (SECONDS_PER_TICK * PART_SPEED(part) * dword_4E794C * SLOW) * ahead.z;
        for (i = 0; i < dword_4E7944; i++) {
            prop->unk0B4 *= 0.99f;
            prop->unk0B8 *= 0.99f;
            prop->unk0BC *= 0.99f;
        }
        prop->unk0B8 = 0.0f;
        prop->pos.x += (tickSeconds() * SLOW) * prop->unk0B4;
        prop->pos.y += (tickSeconds() * SLOW) * prop->unk0B8;
        prop->pos.z += (tickSeconds() * SLOW) * prop->unk0BC;
        switch (part->unk06) {
        case 0:
            if (dword_7B0C7C->place.x > 175.0f)
                part->from = dword_7DE318 / (dword_4E8CEC * 14) % 2 + 2;
            else
                part->from = dword_7DE318 / (dword_4E8CEC * 10) % 2;
            part->to = dword_508FF8[part->from][0];
            goal.x = dword_7B0C7C->place.x;
            goal.z = dword_7B0C7C->place.z;
            goal.y = 60.0f;
            part->unk06 = 1;
            break;
        case 1:
            goal.x = prop->unk0B4 * 2.0f + prop->pos.x;
            goal.z = prop->unk0BC * 2.0f + prop->pos.z;
            goal.y = 0.0f;
            if (prop->pos.y < 12.0f) {
                fxFree(part->fx);
                partLight(prop, part);
                prop->pos.x = (((syncRand() * 2.3283064e-10f) * 2.5f + 0.5f) * -150.0f) * dword_508F98[part->from].dir.x + dword_508F98[part->from].pos.x;
                prop->pos.y = (((syncRand() * 2.3283064e-10f) * 2.5f + 0.5f) * -150.0f) * dword_508F98[part->from].dir.y + dword_508F98[part->from].pos.y;
                prop->pos.z = (((syncRand() * 2.3283064e-10f) * 2.5f + 0.5f) * -150.0f) * dword_508F98[part->from].dir.z + dword_508F98[part->from].pos.z;
                prop->pos.y = 12.0f;
                prop->unk0D0 = 0.0f;
                prop->unk0B4 = dword_508F98[part->from].dir.x * 10.0f;
                prop->unk0B8 = dword_508F98[part->from].dir.y * 10.0f;
                prop->unk0BC = dword_508F98[part->from].dir.z * 10.0f;
                prop->unk0E0 = 0.0f;
                prop->unk0E4 = 0.0f;
                prop->unk0E8 = 0.0f;
                prop->unk0C4 = HEADING_OF(dword_508F98[part->from].dir.x, dword_508F98[part->from].dir.z);
                part->unk06 = 2;
            }
            break;
        case 2:
            goal.x = dword_508F98[part->from].pos.x;
            goal.z = dword_508F98[part->from].pos.z;
            goal.y = dword_508F98[part->from].pos.y;
            if (prop->pos.y > goal.y)
                prop->unk0D0 = 0.0f;
            if (wayAlong(part, prop, &goal) > -10.0f)
                part->unk06 = 3;
            break;
        case 3:
            goal.x = dword_508F98[part->from].pos.x;
            goal.y = dword_508F98[part->from].pos.y;
            goal.z = dword_508F98[part->from].pos.z;
            if (prop->pos.y > goal.y)
                prop->unk0D0 = 0.0f;
            if (wayAlong(part, prop, &goal) <= 0.0f)
                part->unk06 = 4;
            break;
        case 4: {
            float left, speedSq, seconds;
            int axis;

            goal.x = dword_508F98[part->to].pos.x;
            goal.y = dword_508F98[part->to].pos.y;
            goal.z = dword_508F98[part->to].pos.z;
            left = wayAlong(part, prop, &goal);
            axis = dword_508F98[part->to].dir.x != 0.0f ? 2 : 0;
            if (absf((&dword_508F98[part->to].pos.x)[axis] - (&prop->pos.x)[axis]) > 10.0f) {
                if (mathSign((&prop->pos.x)[axis] - (&dword_508F98[part->to].pos.x)[axis]) == mathSign((&prop->unk0B4)[axis]))
                    (&prop->unk0B4)[axis] *= 0.5f;
            }
            speedSq = prop->unk0BC * prop->unk0BC + prop->unk0B4 * prop->unk0B4 + prop->unk0B8 * prop->unk0B8;
            if (speedSq > 0.00000011920929f)
                seconds = divSqrt(left, speedSq);
            else
                seconds = 3.4028235e38f;
            if (!part->state && sub_21B5C0(prop, &goal) >= seconds)
                goal.y = 60.0f;
            else
                goal.y = PART_HEIGHT(part);
            if (left <= 0.0f) {
                if (part->state && dword_508F98[part->to].pos.y - 1.0f > prop->pos.y) {
                    Vec3 dir;

                    dir.x = 0.0f;
                    dir.y = 1.0f;
                    dir.z = 0.0f;
                    sub_EFBD0(38, 23, &prop->pos, &dir, 0, 0, 0.0f, 1);
                    emitterRelease(part->emitter);
                    fxFree(part->fx);
                    dword_78D030--;
                    propFree(prop);
                    return;
                }
                part->unk06 = 0;
            }
            break;
        }
        case 6:
            goal.x = dword_78D02C->view->unk27C.x;
            goal.y = dword_78D02C->view->unk27C.y;
            goal.z = dword_78D02C->view->unk27C.z;
            goal.y += 10.0f;
            break;
        }
        if (part->state) {
            part->unk0C -= tickSeconds() * SLOW;
            emitterSetPos(part->emitter, &prop->pos);
            if (part->unk0C < 0.0f) {
                Vec3 dir;

                dir.x = 0.0f;
                dir.y = 1.0f;
                dir.z = 0.0f;
                sub_E0080();
                sub_EFBD0(38, 23, &prop->pos, &dir, 0, 0, 0.0f, 1);
                emitterRelease(part->emitter);
                fxFree(part->fx);
                dword_78D030--;
                propFree(prop);
                return;
            }
        } else {
            int inside = 1;
            Player *player;

            if (part->unk06 != 6 && (g_players->place.x < 144.0f || g_players->place.x > 385.0f || prop->pos.x < 144.0f || prop->pos.x > 385.0f))
                inside = 0;
            player = g_players;
            if (inside && (part->unk06 == 4 || part->unk06 == 3 || part->unk06 == 6)) {
                float square, facing;
                Vec3 way;               /* as `to`, before that is made one long */

                vecSet(&aim, 0.0f, 0.0f, 1.0f);
                way.x = player->place.x - prop->pos.x;
                way.y = player->place.y - prop->pos.y;
                way.z = player->place.z - prop->pos.z;
                to.x = way.x;
                to.y = way.y;
                to.z = way.z;
                if (part->unk06 == 6) {
                    to.x = goal.x - prop->pos.x;
                    to.y = goal.y - prop->pos.y;
                    to.z = goal.z - prop->pos.z;
                    way.x = to.x;
                    way.y = to.y;
                    way.z = to.z;
                }
                square = way.z * way.z + way.y * way.y + way.x * way.x;
                if (square > 0.0000001f) {
                    float scale = divSqrt(1.0f, square);

                    to.x = scale * way.x;
                    to.y = scale * way.y;
                    to.z = scale * way.z;
                }
                matRotateVec(m, &aim);
                facing = ((to.z * aim.z) + (to.y * aim.y)) + (to.x * aim.x);
                if ((facing > 0.9f && square < 8100.0f) || (facing > 0.86f && part->unk06 == 6)) {
                    part->unk0C -= tickSeconds() * SLOW;
                    if (part->unk0C < 0.0f) {
                        int point = 0;

                        part->unk07 = (part->unk07 + 1) % 4;
                        switch (part->unk07) {
                        case 0: point = 0; break;
                        case 1: point = 2; break;
                        case 2: point = 4; break;
                        case 3: point = 5; break;
                        }
                        aim.x += to.x;
                        aim.y += to.y;
                        aim.z += to.z;
                        normalizeBy(&aim, ((aim.y * aim.y) + (aim.z * aim.z)) + (aim.x * aim.x));
                        to.x = ((Vec3 *)sub_12E90(prop, point))->x;
                        to.y = ((Vec3 *)sub_12E90(prop, point))->y;
                        to.z = ((Vec3 *)sub_12E90(prop, point))->z;
                        to.x = mathSign(to.x) * 3.1f;
                        to.y = mathSign(to.y) * 2.4f;
                        matTransformPoint(m, &to);
                        if (part->unk06 != 6) {
                            Vec3 spread;

                            aim.x = g_players->place.x - to.x;
                            aim.y = g_players->place.y - to.y;
                            aim.z = g_players->place.z - to.z;
                            spread.x = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
                            spread.y = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
                            spread.z = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
                            aim.x += spread.x * 1.5f;
                            aim.y += spread.y * 1.5f;
                            aim.z += spread.z * 1.5f;
                            aim.y += 0.8f;
                            normalizeBy(&aim, aim.x * aim.x + (aim.z * aim.z + aim.y * aim.y));
                        }
                        sub_DFFA0(2, 4.0f, &to, &aim, prop->id, 0);
                        sub_21E00(3186, 0.8f, &to);
                        if (dword_78D02C)
                            sub_EA9C0(30, &to, &aim, 5.0f, prop, 0, 6, 0, dword_78D02C->view->room, 0, 2, 0.0f);
                        else
                            sub_EA9C0(30, &to, &aim, 5.0f, prop, 0, 6, 0, g_players->view->room, 0, 2, 0.0f);
                        part->unk0C = 0.05f;
                    }
                }
            }
        }
        if (prop->pos.y > goal.y)
            prop->unk0D0 -= SECONDS_PER_TICK * PART_RISE(part) * dword_4E794C * SLOW;
        else {
            float faster = 1.0f;

            if (PART_HEIGHT(part) > goal.y)
                faster = 4.0f;
            prop->unk0D0 += SECONDS_PER_TICK * faster * PART_RISE(part) * dword_4E794C * SLOW;
        }
        for (i = 0; i < dword_4E7944; i++)
            prop->unk0D0 *= partDrag(part, prop, goal.y);
        {
            float want = HEADING_OF(goal.x - prop->pos.x, goal.z - prop->pos.z);

            prop->pos.y += STEP * prop->unk0D0 * SLOW;
            if (halfTurn(prop->heading - want) < SECONDS_PER_TICK * PART_TURN(part) * dword_4E794C * -SLOW) {
                prop->unk0E8 -= SECONDS_PER_TICK * PART_TURN(part) * dword_4E794C * SLOW;
                prop->unk0E4 += SECONDS_PER_TICK * PART_TURN(part) * dword_4E794C * SLOW;
            } else if (halfTurn(prop->heading - want) > SECONDS_PER_TICK * PART_TURN(part) * dword_4E794C * SLOW) {
                prop->unk0E8 += SECONDS_PER_TICK * PART_TURN(part) * dword_4E794C * SLOW;
                prop->unk0E4 -= SECONDS_PER_TICK * PART_TURN(part) * dword_4E794C * SLOW;
            }
        }
        for (i = 0; i < dword_4E7944; i++) {
            if (part->unk0A) {
                prop->unk0E0 *= 0.99f;
                prop->unk0E4 *= 0.99f;
                prop->unk0E8 *= 0.99f;
            } else {
                prop->unk0E0 *= 0.96f;
                prop->unk0E4 *= 0.96f;
                prop->unk0E8 *= 0.96f;
            }
            prop->unk0C8 *= 0.99f;
        }
        prop->unk0C8 += SECONDS_PER_TICK * prop->unk0E8 * dword_4E794C * SLOW;
        prop->unk0C4 += SECONDS_PER_TICK * prop->unk0E4 * dword_4E794C * SLOW;
        roll = prop->unk0C8;
        prop->unk0C8 = MAX(-45.0f, MIN(45.0f, roll));
        fxSetPos(part->fx, &prop->pos);
        break;
    }
    }
}

void sub_220330(Prop *prop)
{
    sub_21DCA0(prop, (Vec3 *)prop->chr, (Vec3 *)((char *)prop->chr + 0xC));
}

extern int unk_509018[4];
#define modelEmitter(model, i) ((i) < (model)->numEmitters ? (model)->emitters[i] : dword_7AD288)

/* sets the props of the models 1346 to 1375 up */
void sub_220350(Prop *prop, int *setup)
{
    switch (prop->modelNum) {
    case 1373:
        prop->flags |= 4;
        sub_A5CE0(prop, 0, sub_21B840);
        break;
    case 1354:
        sub_9E720(prop, sub_AE830);
        break;
    case 1346:
    case 1347:
    case 1349:
    case 1350:
    case 1351:
        prop->flags |= 0x40000000;
        prop->roomNum = 213;
        break;
    case 1366: {
        Boss *boss = (Boss *)sub_A59F0((int)prop, (int)setup, sizeof(Boss));

        prop->data = boss;
        memset(boss, 0, sizeof(Boss));
        prop->roomNum = prop->rooms[0] = 213;
        prop->numRooms = 1;
        prop->flags |= 0x40020000;
        sub_21DB50(prop, *setup);
        prop->unk0D0 = randomFloat() * 6.2831855f;
        sub_A5CE0(prop, 3, sub_21E270);
        sub_A5CE0(prop, 12, sub_21E1D0);
        sub_A5CE0(prop, 10, sub_21E1B0);
        break;
    }
    case 1367:
    case 1368:
        if (prop->kind == 0x8000000) {
            prop->numRooms = 1;
            prop->roomNum = prop->rooms[0] = 213;
            prop->flags |= 0x40020010;
            prop->unk032 = 2;
            sub_A5CE0(prop, 3, sub_21E6D0);
            sub_9E720(prop, sub_21B650);
            prop->health = 1.0f;
        }
        break;
    case 1369:
        prop->data = sub_A59F0((int)prop, (int)setup, 32);
        prop->numRooms = 1;
        prop->roomNum = prop->rooms[0] = 213;
        prop->flags |= 0x40020000;
        sub_A5CE0(prop, 3, sub_21B6D0);
        sub_A5CE0(prop, 10, sub_220330);
        break;
    case 1370: {
        int i;

        ownerDisableEmitters(prop);
        for (i = 0; i < 4; i++) {
            Emitter *e = modelEmitter(prop, unk_509018[i]);

            emitterSetFlags(e, 0x21000, 0);
            emitterEnable(e);
            sub_10D5E0(e);
        }
        break;
    }
    case 1371:
        prop->health = 6.0f;
        prop->maxHealth = 6.0f;
        prop->flags |= 0x10;
        sub_9E720(prop, sub_21B920);
        break;
    case 1375:
        prop->timer = 0.8f;
        sub_A5CE0(prop, 3, sub_21B8A0);
        break;
    }
}

void sub_220600(void)
{
    sub_216230(dword_508EF8, 4);
    sub_21D520();
    sub_21B540();
    sub_21C110();
    sub_21CE80();
    if (dword_78D01C && dword_78D02C && !sub_2273C0(4)) {
        Prop *prop = sub_15BA90('BIGR', 3);

        if (prop) {
            dword_78D02C->target = prop;
            if (prop->health >= 0.0f)
                dword_78D000 = 0;
            sub_21C7B0(prop);
            if (dword_78D02C->state != 0x100) {
                flt_75C0FC = 0.0f;
                dword_75C100 = 0.0f;
                sub_21780(1255);
                sub_D4B00(dword_78D02C, &dword_78CF40, sub_21C900, 4, 38, 0);
            }
            if (prop->health >= 0.0f && dword_78CED8 && !dword_78D030) {
                sub_2274C0(4, 0.0f);
                if (dword_78D02C->state == 0x100)
                    sub_D4BE0(dword_78D02C);
                dword_78D02C->target = 0;
                dword_78D01C = 0;
                dword_78D02C = 0;
                sub_9E720(prop, 0);
            }
        }
        return;
    }
    sub_21C580();
}
