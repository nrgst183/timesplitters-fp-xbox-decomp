/* functions that move particles in a special way are registered here and get numbers of their own; 0 is none. The names are guesses */
#include "system.h"
#include "types.h"
#include "effects.h"
#include "level.h"

typedef void (*MotionFunction)(void *particle, Vec3 *out, Vec3 *in, int n);

typedef struct MotionKind {         /* 12 bytes */
    unsigned short first, count;    /* 0x00 its numbers */
    void (*move)(void);             /* 0x04 a MotionFunction; n is the number less first */
    struct MotionKind *next;        /* 0x08 */
} MotionKind;
ASSERT_SIZE(MotionKind, 12);

static MotionKind *dword_76E33C, *dword_76E340;     /* the first and the last one */
static int dword_549124 = 1;        /* next number */
extern ParticleDef unk_76DB78;

/* the first number of a function, new or known */
int sub_378400(void (*move)(void), int count)
{
    MotionKind *kind;

    for (kind = dword_76E33C; kind; kind = kind->next)
        if (kind->move == move)
            return kind->first;
    kind = memAlloc(sizeof(MotionKind), 1);
    if (!dword_76E33C)
        dword_76E33C = kind;
    if (dword_76E340)
        dword_76E340->next = kind;
    kind->first = dword_549124;
    kind->count = count;
    kind->move = move;
    kind->next = 0;
    dword_76E340 = kind;
    dword_549124 += count;
    return kind->first;
}

void sub_378480(int number, void *particle, Vec3 *out, Vec3 *in)
{
    MotionKind *kind = dword_76E33C;

    if (!number) {
        out->x = in->x;
        out->y = in->y;
        out->z = in->z;
    } else
        for (; kind; kind = kind->next)
            if (kind->first <= number && number < kind->first + kind->count) {
                ((MotionFunction)kind->move)(particle, out, in, number - kind->first);
                break;
            }
}

void sub_3784F0(void *particle, Vec3 *out, Vec3 *in)
{
    sub_378480(U8(particle, 0x13), particle, out, in);
}

int sub_378510(Emitter *emitter)
{
    return emitter->def == &unk_76DB78;
}

/* the parts of an explosion, made by sub_3789E0 */
extern ParticleDef unk_76D5D0, unk_76D658, unk_76D880, unk_76DCD0, unk_76DD58, unk_76DDE0, unk_76DE68, unk_76DEF0, unk_76DF78;
extern EmitterDef unk_76D6E0, unk_76D7B0, unk_76D908, unk_76D9D8, unk_76DAA8, unk_76DC00, unk_76E000, unk_76E0D0, unk_76E1A0, unk_76E270;

/* one part of an explosion: its emitter takes the next handle, when there are any */
static __forceinline Emitter **nextHandle(int *handles, int *n)
{
    return handles ? (Emitter **)&handles[(*n)++] : 0;
}

#define PART_SETTINGS \
    sub_10E790(motion); \
    sub_10EB70(size); \
    sub_10EAE0(speed, spread)

/* an explosion: what has a bit for each part. handles gets the emitters */
void sub_378530(int *handles, int what, Vec3 *pos, Vec3 *dir, int box, int flags, int motion, float size, float speed, float spread, Prop *prop)
{
    int n = 0;

    if (what & 0x10) {
        sub_111AE0(nextHandle(handles, &n), &unk_76DCD0, flags | (box ? 0x40000 : 0) | 0x80000000, pos, dir);
        if (box)
            lastEmitterSetBounds(0, (Vec3 *)box);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwner(prop);
    }
    if (what & 8) {
        Vec3 above;

        above.x = pos->x;
        above.y = pos->y;
        above.z = pos->z;
        above.y += 0.02f;
        sub_111AE0(nextHandle(handles, &n), &unk_76DB78, flags, &above, dir);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwnerNoFollow(prop);
    }
    if (what & 1) {
        sub_111AE0(nextHandle(handles, &n), &unk_76DD58, flags | 0x80000000, pos, dir);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwnerNoFollow(prop);
    }
    if (what & 2) {
        sub_111AE0(nextHandle(handles, &n), &unk_76DE68, flags | 0x80000000, pos, dir);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwnerNoFollow(prop);
    }
    if (what & 4) {
        sub_111AE0(nextHandle(handles, &n), &unk_76DDE0, flags | 0x80000000, pos, dir);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwnerNoFollow(prop);
    }
    if (what & 0x40) {
        sub_111AE0(nextHandle(handles, &n), &unk_76DEF0, flags | 0x80000000, pos, dir);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwnerNoFollow(prop);
    }
    if (what & 0x80) {
        sub_111AE0(nextHandle(handles, &n), &unk_76D880, flags | 0x80000000, pos, dir);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwnerNoFollow(prop);
    }
    if (what & 0x420) {
        sub_111AE0(nextHandle(handles, &n), &unk_76D5D0, flags | 0x80000000, pos, dir);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwnerNoFollow(prop);
        if (what & 0x400)
            lastEmitterSetPlayerMask(dword_7B0CC0 ? 1 << dword_7B0CC0->num : 0);
    }
    if (what & 0x100) {
        sub_111AE0(nextHandle(handles, &n), &unk_76D658, flags, pos, dir);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwnerNoFollow(prop);
    }
    if (what & 0x200) {
        sub_111AE0(nextHandle(handles, &n), &unk_76DF78, flags, pos, dir);
        PART_SETTINGS;
        if (prop)
            lastEmitterSetOwnerNoFollow(prop);
    }
}

/* what the parts of an explosion look like. sub_111710 takes a curve, its times and its values */
void sub_3789E0(void)
{
    Vec3 scale1 = { 5.0f, 5.0f, 0.0f };
    float levels1[4] = { 0.0f, 0.88f, 0.82f, 0.0f };
    float times1[4] = { 0.0f, 0.19f, 0.69f, 1.0f };
    float levels2[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
    float times2[4] = { 0.0f, 0.1f, 0.87f, 1.0f };
    Vec3 scale2 = { 1.0f, 1.0f, 1.0f };
    float levels3[4] = { 0.0f, 0.48f, 0.6f, 0.0f };
    float times3[4] = { 0.0f, 0.2f, 0.8f, 1.0f };
    float levels4[5] = { 0.0f, 0.74f, 0.74f, 0.32f, 0.0f };
    float times4[5] = { 0.0f, 0.16f, 0.31f, 0.54f, 1.0f };
    float levels5[4] = { 0.0f, 0.6f, 0.6f, 0.0f };
    float times5[4] = { 0.0f, 0.34f, 0.8f, 1.0f };
    float levels6[4] = { 0.0f, 0.48f, 0.6f, 0.0f };
    float times6[4] = { 0.0f, 0.2f, 0.8f, 1.0f };
    float levels7[4] = { 0.0f, 0.6f, 0.6f, 0.0f };
    float times7[4] = { 0.0f, 0.34f, 0.8f, 1.0f };

    emitterDefInit(&unk_76D9D8, 0, 0, 1, 8.0f, 771, 0, 1.0f);
    sub_111680(0x10101000, 0x08080800, 0x1F1F1F00, 0.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times1, levels1, 4);
    sub_111860(0.0f, 360.0f, 0.5f, 0.25f);
    sub_111920(0.2f, 0.0f, -0.785f, 0.0f);
    sub_1117F0(1.0f, 0.5f, 2.0f, 0.75f, 1.0f, 4.0f);
    particleDefInit(&unk_76DCD0, (int)&unk_76D9D8, 7, 0, 0.4f, 0.1f, 0.12f);
    sub_111510(1.0f, 1.0f, 3.0f, 0.0f);
    sub_1114F0(1.0f, 0.0f);
    sub_1115D0((int)sub_3784F0);
    particleDefSetScale(&scale1);

    emitterDefInit(&unk_76E0D0, 3, 1, 1, 5.0f, 777, 0, 1.0f);
    sub_111680(0x7F7F7F00, 0x7F7F7F00, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times2, levels2, 4);
    sub_111860(0.0f, 360.0f, 0.04f, 0.025f);
    sub_111920(0.0f, 0.0f, 0.0f, 0.0f);
    sub_1117F0(1.2f, 0.0f, 1.8f, 0.4f, 1.0f, 4.0f);
    particleDefInit(&unk_76DB78, (int)&unk_76E0D0, 7, 0, 0.0f, 0.0f, 0.1f);
    sub_111510(1.0f, 0.0f, 2.0f, 0.0f);
    sub_1114F0(1.0f, 0.0f);
    particleDefSetScale(&scale2);
    sub_1115D0((int)sub_3784F0);
    particleDefSetScale(&scale1);

    emitterDefInit(&unk_76DC00, 0, 1, 1, 0.38f, 773, 0, 1.0f);
    sub_111680(0x65656500, 0x65656500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times3, levels3, 4);
    sub_111860(0.0f, 360.0f, 1.0f, 0.6f);
    sub_111920(0.0f, 0.0f, -3.0f, 0.0f);
    sub_1117F0(1.0f, 0.4f, 0.32f, 0.24f, 1.0f, 4.0f);
    particleDefInit(&unk_76DD58, (int)&unk_76DC00, 7, 0, 5.0f, 0.15f, 0.08f);
    sub_111510(2.5f, 0.0f, 24.0f, 0.0f);
    sub_1114F0(2.5f, 0.0f);
    sub_1115D0((int)sub_3784F0);
    particleDefSetScale(&scale1);

    emitterDefInit(&unk_76E1A0, 0, 1, 1, 0.8f, 773, 0, 1.0f);
    sub_111680(0x65656500, 0x65656500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times3, levels3, 4);
    sub_111860(0.0f, 360.0f, 1.0f, 0.6f);
    sub_111920(0.0f, 0.0f, -3.0f, 0.0f);
    sub_1117F0(1.0f, 0.4f, 0.5f, 0.24f, 1.0f, 4.0f);
    particleDefInit(&unk_76D658, (int)&unk_76E1A0, 7, 0, 5.0f, 0.15f, 0.08f);
    sub_111510(2.5f, 0.0f, 24.0f, 0.0f);
    sub_1114F0(2.5f, 0.0f);
    sub_1115D0((int)sub_3784F0);
    particleDefSetScale(&scale1);

    emitterDefInit(&unk_76E000, 0, 1, 1, 2.0f, 777, 0, 1.0f);
    sub_111680(0x75757500, 0x5B5B5B00, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times4, levels4, 5);
    sub_111860(0.0f, 360.0f, 0.4f, 0.25f);
    sub_111920(0.0f, 0.0f, -0.79f, 0.0f);
    sub_1117F0(1.5f, 0.7f, 0.6f, 0.4f, 1.0f, 4.0f);
    particleDefInit(&unk_76DDE0, (int)&unk_76E000, 7, 0, 0.8f, 0.1f, 0.1f);
    sub_111510(1.0f, 0.0f, 3.0f, 0.0f);
    sub_1114F0(1.0f, 0.0f);
    sub_1115D0((int)sub_3784F0);
    particleDefSetScale(&scale1);

    emitterDefInit(&unk_76D908, 0, 1, 1, 0.38f, 774, 0, 1.0f);
    sub_111680(0x65656500, 0x65656500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times5, levels5, 4);
    sub_111860(0.0f, 360.0f, 3.0f, 2.0f);
    sub_111920(0.1f, 0.0f, -1.96f, 0.0f);
    sub_1117F0(1.0f, 0.8f, 0.32f, 0.24f, 1.0f, 4.0f);
    particleDefInit(&unk_76DE68, (int)&unk_76D908, 7, 0, 5.0f, 0.2f, 0.1f);
    sub_111510(2.5f, 0.0f, 21.0f, 0.0f);
    sub_1114F0(2.5f, 0.0f);
    sub_1115D0((int)sub_3784F0);
    particleDefSetScale(&scale1);

    emitterDefInit(&unk_76E270, 0, 1, 1, 0.38f, 775, 0, 1.0f);
    sub_111680(0x35353500, 0x35353500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times6, levels6, 4);
    sub_111860(0.0f, 360.0f, 1.0f, 0.6f);
    sub_111920(0.0f, 0.0f, -3.0f, 0.0f);
    sub_1117F0(1.0f, 0.4f, 0.32f, 0.24f, 1.0f, 4.0f);
    particleDefInit(&unk_76DEF0, (int)&unk_76E270, 7, 0, 5.0f, 0.15f, 0.08f);
    sub_111510(2.5f, 0.0f, 24.0f, 0.0f);
    sub_1114F0(2.5f, 0.0f);
    sub_1115D0((int)sub_3784F0);
    particleDefSetScale(&scale1);

    emitterDefInit(&unk_76D6E0, 0, 1, 1, 0.38f, 776, 0, 1.0f);
    sub_111680(0x35353500, 0x35353500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times7, levels7, 4);
    sub_111860(0.0f, 360.0f, 3.0f, 2.0f);
    sub_111920(0.1f, 0.0f, -1.96f, 0.0f);
    sub_1117F0(1.0f, 0.8f, 0.32f, 0.24f, 1.0f, 4.0f);
    particleDefInit(&unk_76D880, (int)&unk_76D6E0, 7, 0, 5.0f, 0.2f, 0.1f);
    sub_111510(2.5f, 0.0f, 21.0f, 0.0f);
    sub_1114F0(2.5f, 0.0f);
    sub_1115D0((int)sub_3784F0);
    particleDefSetScale(&scale1);

    emitterDefInit(&unk_76DAA8, 0, 1, 1, 0.38f, 773, 0, 1.0f);
    sub_111680(0x65656500, 0x65656500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times3, levels3, 4);
    sub_111860(0.0f, 360.0f, 1.0f, 0.6f);
    sub_111920(0.0f, 0.0f, -18.0f, 0.0f);
    sub_1117F0(0.05f, 0.05f, 2.0f, 0.5f, 1.0f, 2.0f);
    sub_111960(100.0f);
    particleDefInit(&unk_76D5D0, (int)&unk_76DAA8, 7, 0, 15.0f, 0.15f, 0.01f);
    sub_111510(0.2f, 0.0f, 30.0f, 0.0f);
    sub_1115D0((int)sub_3784F0);

    emitterDefInit(&unk_76D7B0, 0, 0, 1, 1.5f, 771, 0, 1.0f);
    sub_111680(0, 0, 0x0F0F0F00, 1.0f, 0.0f, 0.0f, 0.0f);
    sub_111710(times1, levels1, 4);
    sub_111860(0.0f, 360.0f, 1.0f, 0.6f);
    sub_111920(0.0f, 0.0f, -0.5f, 0.0f);
    sub_1117F0(0.0f, 0.3f, 1.5f, 0.24f, 1.0f, 1.0f);
    particleDefInit(&unk_76DF78, (int)&unk_76D7B0, 7, 0, 1.0f, 5.0f, 0.1f);
    sub_111510(0.0f, 0.0f, 24.0f, 0.0f);
    sub_1115D0((int)sub_3784F0);
    particleDefSetScale(&scale1);
}

void sub_379680(void)
{
    dword_76E33C = 0;
    dword_76E340 = 0;
    dword_549124 = 1;
    sub_3789E0();
}

void sub_3796A0(void) { sub_3789E0(); }
