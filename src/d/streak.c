/* Streaks of light: effects of type 31 with ten joints that bend and fade (0x12B9D0-0x12C130). */
#include "types.h"
#include "effects.h"
#include "maths.h"
#include "random.h"
#include "texture.h"

/* data of an effect of type 31; the names are guesses */
typedef struct Streak {
    Vec3  pos[34];              /* 0x000 */
    Vec3  dirA[34], dirB[34];   /* 0x198 across, for each joint */
    int   colour;               /* 0x4C8 */
    unsigned int colours[34];   /* 0x4CC */
    int   texture;              /* 0x554 */
    float width[34];            /* 0x558 */
    Vec3  origin;               /* 0x5E0 */
    int   unk5EC[6];
    float along[34];            /* 0x604 0 to 1 */
    char  pad68C[0x88];
    Vec3  place[34];            /* 0x714 of the joints, relative to origin */
    char  pad8AC[0x198];
    float angle;                /* 0xA44 radians */
    int   unkA48;
    float speed;                /* 0xA4C in a second, at 1 it is over */
    int   unkA50;
    float length;               /* 0xA54 */
    int   kind;                 /* 0xA58 0-6 */
} Streak;
ASSERT_OFFSET(Streak, colour, 0x4C8);
ASSERT_OFFSET(Streak, origin, 0x5E0);
ASSERT_OFFSET(Streak, along, 0x604);
ASSERT_OFFSET(Streak, place, 0x714);
ASSERT_OFFSET(Streak, angle, 0xA44);
ASSERT_OFFSET(Streak, kind, 0xA58);


/* sets one up: length, how it moves (kind) and its colour */
void sub_12B9D0(Fx *fx, float length, int kind, int colour)
{
    Streak *s = (Streak *)fx->data;
    float   width = 0.0f, spread = 0.0f, bend = 0.0f;
    float   sine, cosine;
    int     i;

    s->colour = colour;
    s->angle = randomFloat() * 6.2831855f;
    {
        unsigned int index = (unsigned int)(s->angle * 325.94931f + 0.5f);
        cosine = dword_7A38A0[(index + 0x200) & 0x7FF];
        sine = dword_7A38A0[index & 0x7FF];
    }
    s->kind = kind;
    switch (kind) {
    case 0:
    case 4:
        s->speed = randomRange(3.0f, 5.0f);
        break;
    case 1:
    case 5:
        s->speed = randomRange(1.5f, 2.0f);
        break;
    case 2:
    case 6:
        s->speed = randomRange(6.0f, 10.0f);
        break;
    }
    switch (kind) {
    case 0:
    case 1:
    case 4:
    case 5:
        width = 0.05f;
        spread = 0.03f;
        bend = (randomFloat() - 0.5f) * 0.1f;
        break;
    case 2:
    case 6:
        width = 0.3f;
        spread = 0.15f;
        bend = randomFloat() * -0.2f - 0.1f;
        break;
    }
    fx->time = 0;
    s->texture = texGetId(829);
    s->length = length;
    s->along[0] = 0.0f;
    s->place[0].x = 0.0f;
    s->place[0].y = 0.0f;
    s->place[0].z = 0.0f;
    for (i = 0; i < 10; i++)
        s->width[i] = width * ((9 - i) / 9.0f);
    for (i = 1; i < 10; i++) {
        float at = i * 0.11111111f;
        float far_;
        s->along[i] = (randomFloat() - 0.5f) * 0.099999994f + at;
        far_ = s->along[i] * length;
        s->place[i].x = (randomFloat() - 0.5f) * spread + far_ * cosine;
        s->place[i].y = (randomFloat() - 0.5f) * spread + far_ * sine;
        s->place[i].z = at * bend;
    }
}

/* moves one with what it hangs on: from and to are its ends, the rest the directions of that */
/* NONMATCHING: 26 instructions, 4 without registers and slots. The original adds pos.y as (ahead + up) + side + origin; written as one chain the compiler makes (ahead + side) + up + origin of it,
   one unit in the last place apart. A part in brackets of its own keeps its order, so ahead + up stand in one: that states the order
   and is for the rounding. The original's source probably had one form for x, y and z; this goes when it is found. It turns the operands of three products. difftest with 360 runs: 2 of 648 (seed 1), 3 of 646 (77) and 3 of 648 (5303) differ, each in one word, a NaN on
   both sides, at the store of pos.y (0x12BFE6); 200 runs on made-up valid records the same */
void sub_12BDC0(Fx *fx, Vec3 *from, Vec3 *to, Vec3 *ahead, float light, Vec3 *side, Vec3 *up)
{
    Streak *s = ((Streak *)fx->data);
    float life = s->speed * fx->unk0C;
    float square = life * life;
    unsigned int colour = sub_154D50(0x2F3FFF, s->colour, light);
    unsigned int alpha;
    Vec3 a, b;
    float m[16];
    int i;
    if (life >= 1.0f) {
        fxFree(fx);
        return;
    }
    if (s->kind == 2 || s->kind == 6) {
        s->origin.x = to->x;
        s->origin.y = to->y;
        s->origin.z = to->z;
    } else {
        s->origin.x = from->x;
        s->origin.y = from->y;
        s->origin.z = from->z;
    }
    fx->time = 10;
    for (i = 0; i < fx->time; i++) {
        float part = i * 0.1f;
        float at;
        alpha = 0;
        if (s->kind == 2 || s->kind == 6)
            at = (life - part);
        else
            at = part + life - 1.0f;
        if (at > 0.0f && at < 1.0f) {
            float shown = 1.0f;
            if (at < 0.1f)
                shown = at * 10.0f;
            else if (at > 0.7f)
                shown = (1.0f - at) * 3.3333333f;
            alpha = (unsigned int)(127.0f - square * 127.0f);
            alpha = (unsigned int)(alpha * shown);
        }
        s->colours[i] = ((alpha << 24) | colour);
        s->pos[i].x = ((((ahead->x) * s->place[i].z) + (side->x * (s->place[i].x))) + (up->x * s->place[i].y)) + s->origin.x;
        s->pos[i].y = ((side->y * s->place[i].x) + (ahead->y * s->place[i].z + up->y * s->place[i].y)) + s->origin.y;
        s->pos[i].z = ((ahead->z * s->place[i].z) + (side->z * s->place[i].x) + (up->z * s->place[i].y) + s->origin.z);
    }
    a.x = side->x;
    a.y = side->y;
    a.z = side->z;
    b.x = up->x;
    b.y = up->y;
    b.z = up->z;
    matFromEuler(m, s->angle, 0.0f, 0.0f);
    matRotateVec(m, &a);
    matRotateVec(m, &b);
    for (i = 0; i < fx->time; i++) {
        s->dirA[i].x = a.x;
        s->dirA[i].y = a.y;
        s->dirA[i].z = a.z;
        s->dirB[i].x = b.x;
        s->dirB[i].y = b.y;
        s->dirB[i].z = b.z;
    }
}
