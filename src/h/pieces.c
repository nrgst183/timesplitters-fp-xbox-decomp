/* Up to 800 small things that lie, move or have gone, in seven rooms (0x3660B0-0x36C8A4; what they are is not known). Not all of it is here yet. */
#include <float.h>
#include <math.h>
#include <string.h>
#include "actors.h"
#include "blast.h"
#include "draw.h"
#include "effects.h"
#include "game.h"
#include "maths.h"
#include "random.h"
#include "rooms.h"
#include "sound.h"
#include "system.h"
#include "weapons.h"
#include "cpu.h"
#include "chrcalls.h"
#include "curves.h"
#include "drawcalls.h"
#include "nearby.h"
#include "propparts.h"
#include "texture.h"
#include "worldcalls.h"

/* one of them, 76 bytes */
typedef struct LoosePiece {
    Vec3  pos;                  /* 0x00 */
    Vec3  rot;                  /* 0x0C sub_3675E0 */
    Vec3  way;                  /* 0x18 */
    int   onWall;               /* 0x24 it goes along the wall below */
    int   room;                 /* 0x28 for sub_1128C0 */
    int   state;                /* 0x2C 1 can be hit, 2 falling, 3 gone */
    int   colour;               /* 0x30 */
    int   unk34;                /* 0x34 ticks, 2 to 4 seconds at first */
    float unk38;                /* 0x38 for its emitter */
    Piece *wall;                /* 0x3C */
    Emitter *emitter;           /* 0x40 */
    int   group;                /* 0x44 one of eight, sub_366200 */
    int   unk48;                /* 0x48 how many places it is behind its group */
} LoosePiece;
ASSERT_SIZE(LoosePiece, 76);

typedef struct PieceRoom { Vec3 least, most; } PieceRoom;     /* the box around a room, worked out in sub_36C440 */

/* what dword_76C23C points to */
typedef struct Pieces {
    LoosePiece *piece;               /* 0x00 */
    PieceRoom room[7];          /* 0x04 */
} Pieces;

/* pieces that move together (guess), 1596 bytes, eight of them */
typedef struct PieceGroup {
    Vec3  pos;                  /* 0x000 */
    Vec3  way;                  /* 0x00C */
    Vec3  unk018;               /* 0x018 pos at first, then the middle of its pieces */
    Vec3  axis;                 /* 0x024 out of the wall it goes along */
    Vec3  sum;                  /* 0x030 of the places of its pieces, sub_369940 */
    float unk03C;               /* 0x03C how fast it turns, changes by chance */
    int   count;                /* 0x040 0 the group is free */
    int   unk044;
    int   unk048;               /* 0x048 -1 at first */
    float unk04C;               /* 0x04C */
    Vec3  trail[120];           /* 0x050 where it was, two seconds */
    LoosePiece head;            /* 0x5F0 goes in front */
} PieceGroup;
ASSERT_SIZE(PieceGroup, 1596);

/* what dword_76C238 points to */
typedef struct PieceState {
    float time;                 /* 0x0000 */
    int   count;                /* 0x0004 */
    int   unk0008;              /* 0x0008 0 each group for itself, 1 and 2 steps of dword_5476E0 */
    PieceGroup group[8];        /* 0x000C */
    Prop *model;                /* 0x31EC for those in state 1 */
    EmitterDef modelLook;       /* 0x31F0 */
    ParticleDef modelBurst;     /* 0x32BC */
    char  pad3340[0x1C];
    float turned;               /* 0x335C the angle that is in dword_773600, -1 none */
    int   turn;                 /* 0x3360 sub_3675E0 also sets the angles */
    int   visible;              /* 0x3364 they are drawn: sub_36B610 */
    EmitterDef burstLook;       /* 0x3368 */
    EmitterDef fallingLook;     /* 0x3434 */
    ParticleDef burst;          /* 0x3500 */
    ParticleDef falling;        /* 0x3584 */
    int   unk3608;              /* 0x3608 1 at first */
    int   foodTicks;            /* 0x360C since the character FOOD was seen, from 3 seconds down */
    Vec3  food;                 /* 0x3610 where it was */
    Vec3  middle;               /* 0x361C of all that are there, follows slowly */
    float volume;               /* 0x3628 */
    int   sound;                /* 0x362C handle */
} PieceState;
ASSERT_OFFSET(PieceGroup, head, 0x5F0);
ASSERT_OFFSET(PieceState, visible, 0x3364);
ASSERT_OFFSET(PieceState, burst, 0x3500);
ASSERT_OFFSET(PieceState, middle, 0x361C);

/* where the first groups go in the beginning, 44 bytes, three of them */
typedef struct PieceStep {
    int   kind;                 /* 0x00 1 the first group breaks up when it begins */
    Vec3  goal[3];              /* 0x04 of each group */
    float until;                /* 0x28 */
} PieceStep;
ASSERT_SIZE(PieceStep, 44);

#define MAX_PIECES 800
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN3(a, b, c) ((a) < (b) ? ((a) < (c) ? (a) : (c)) : ((b) < (c) ? (b) : (c)))
#define MAX3(a, b, c) ((a) > (b) ? ((a) > (c) ? (a) : (c)) : ((b) > (c) ? (b) : (c)))
#define ROUND16(n) (((n) + 15) & ~15)

static PieceState *dword_76C238;
static Pieces *dword_76C23C;
static float dword_76C1F8[16];  /* no turn and no place */
float dword_773600[16];  /* where a piece lies */
Vec4 dword_773640[2][5];   /* the corners of a piece, a large and a small ring */
extern int dword_547764[6];     /* the corners of the small ring in the order for a strip */
extern int dword_5476C4[7];     /* the rooms */
extern PieceStep dword_5476E0[3];
extern float dword_5476B4, dword_5476C0, dword_547788, dword_547794;
extern float dword_547780, dword_547784, dword_54777C, dword_54778C, dword_5476BC, dword_5476B0, dword_547790, dword_5476B8;
extern int dword_76C180[30], dword_76C240;                  /* ticks of the last pictures, and the next place there */

void sub_368A10(void);


/* the box around a room, 0 for any other */
void sub_3660B0(int room, Vec3 *least, Vec3 *most)
{
    int i;

    for (i = 0; i < 7; i++) {
        if (room == dword_5476C4[i]) {
            Pieces *pieces = dword_76C23C;

            least->x = pieces->room[i].least.x;
            least->y = pieces->room[i].least.y;
            least->z = pieces->room[i].least.z;
            most->x = pieces->room[i].most.x;
            most->y = pieces->room[i].most.y;
            most->z = pieces->room[i].most.z;
            return;
        }
    }
    least->x = 0.0f;
    least->y = 0.0f;
    least->z = 0.0f;
    most->x = 0.0f;
    most->y = 0.0f;
    most->z = 0.0f;
}

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

/* makes the cross product of two sides of a wall one long; one of them is upright, so it is short work when the wall lies along an axis.
   __inline and not static: the callers pass everything on the stack and save their xmm registers round the call */
__inline void sub_366130(Vec3 *normal, Vec3 *up, Vec3 *side)
{
    float scale;

    if (side->x == 0.0f)
        scale = 1.0f / absf(up->y * side->z);
    else if (side->z == 0.0f)
        scale = 1.0f / absf(up->y * side->x);
    else {
        float z = normal->z, y = normal->y, x = normal->x;

        scale = 1.0f / (float)sqrt(x * x + y * y + z * z);
    }
    normal->x *= scale;
    normal->y *= scale;
    normal->z *= scale;
}

void sub_3661F0(void)
{
    dword_76C238->visible = 1;
}

/* a group breaks into three: two free ones become copies that turn off by 80 degrees to both sides, and its pieces are shared out */
void sub_366200(int number)
{
    PieceGroup *group[3];
    int numbers[3];
    int i, k, n = 0;
    numbers[0] = number;
    group[1] = 0;
    group[2] = 0;
    group[0] = &dword_76C238->group[number];
    for (i = 0; i < 8; i++) {
        PieceGroup *g = &dword_76C238->group[i];
        if (g->count == 0) {
            if (!group[1]) {
                group[1] = g;
                numbers[1] = i;
            } else {
                group[2] = g;
                numbers[2] = i;
                break;
            }
        }
    }
    group[0]->count = 0;
    group[0]->unk048 = -1;
    for (k = 1; k < 3; k++) {
        float m[16];
        *group[k] = *group[0];
        matFromAxisAngle(m, &group[0]->axis.x, (k == 1 ? 1.0f : -1.0f) * 1.3962635f);
        matRotateVec(m, &group[k]->way);
    }
    for (i = 0; i < 800; i++) {
        LoosePiece *p = &dword_76C23C->piece[i];
        if (p->group == number && p->state != 2 && p->state != 3) {
            int r = n % 3;
            p->group = numbers[r];
            group[r]->count++;
            n++;
        }
    }
}

/* a shot or an explosion among the pieces: those near its place break off (kinds 21), go to dust or are pushed away.
   When it reached any, all groups turn round by 80 degrees and grow */
void sub_366440(Damage *hit)
{
    int i;
    int any = 0;

    if (dword_5476E0[2].until > dword_76C238->time)
        return;
    for (i = 0; i < dword_76C238->count; i++) {
        LoosePiece *p = &dword_76C23C->piece[i];

        if (p->state != 2 && p->state != 3) {
            float z = p->pos.z - hit->position->z, y = p->pos.y - hit->position->y, x = p->pos.x - hit->position->x;
            float square = x * x + y * y + z * z;

            if (hit->type != 21) {
                if ((hit->type == 36 && square < 1.0f) || dword_547780 * dword_547780 > square) {
                    SoundRequest s;
                    Vec3 back;
                    int sound;

                    back.x = 0.0f - hit->unk2C->x;
                    back.y = 0.0f - hit->unk2C->y;
                    back.z = 0.0f - hit->unk2C->z;
                    sub_1128C0(texGetId(826), 2, 0x5F000020, 0, 0.1f, 1, p->room, &p->pos, &back);
                    sub_111AE0(0, &dword_76C238->burst, 1, &p->pos, hit->unk2C);
                    sound = (syncRand() & 3) + 342;
                    sub_45390(&s);
                    s.hasPos = 1;
                    s.id = sound;
                    s.pos.x = p->pos.x;
                    s.pos.y = p->pos.y;
                    s.pos.z = p->pos.z;
                    sub_45820(&s);
                    p->state = 3;
                    any = 1;
                } else if (dword_54777C * dword_54777C > square) {
                    float dx = p->pos.x - hit->position->x, dy = p->pos.y - hit->position->y, dz = p->pos.z - hit->position->z;
                    float far = dz * dz + dy * dy + dx * dx;

                    if (far > 0.0000001f) {
                        float scale = divSqrt(1.0f, far);

                        dx = scale * dx;
                        dy = scale * dy;
                        dz = scale * dz;
                    }
                    p->pos.x += dword_54777C * dx;
                    p->pos.y += dword_54777C * dy;
                    p->pos.z += dword_54777C * dz;
                    any = 1;
                }
            } else {
                if (dword_547784 * dword_547784 > square) {
                    Vec3 up;

                    up.x = 0.0f;
                    up.y = 1.0f;
                    up.z = 0.0f;
                    p->state = 2;
                    p->colour = 0x3F1F0F6F;
                    p->unk38 = randomFloat() * 2.0f;
                    sub_111AE0(&p->emitter, &dword_76C238->falling, 0, &p->pos, &up);
                    emitterSetLength(p->emitter, p->unk38);
                    any = 1;
                }
            }
        }
    }
    if (any)
        for (i = 0; i < 8; i++) {
            PieceGroup *g = &dword_76C238->group[i];

            if (g->count > 0) {
                float m[16];

                matFromAxisAngle(m, &g->axis.x, 1.3962635f);
                matRotateVec(m, &g->way);
                g->unk04C += ((1.0f / dword_4E8CEC) * dword_4E794C) * dword_5476BC;
            }
        }
}

#define PUT(x) (*g_vtxOut = (x), g_vtxOut++)
#define PUT_COLOUR(c) (*(unsigned int *)g_vtxOut = (c), g_vtxOut++)

static __forceinline void putPlace(Vec4 *v)
{
    PUT(v->x);
    PUT(v->y);
    PUT(v->z);
}

static __forceinline void putPicture(float u, float v)
{
    PUT(u);
    PUT(v);
}

/* two corners of the side: one of the large ring, one of the small */
#define PUT_SIDE(i) \
    putPlace(&dword_773640[0][i]); \
    PUT_COLOUR(0x7F7F7F7F); \
    putPicture(dword_773640[0][i].x, dword_773640[0][i].y); \
    putPlace(&dword_773640[1][i]); \
    PUT_COLOUR(0x7F3F3F3F); \
    putPicture(dword_773640[0][i].x, dword_773640[0][i].y)

#define PUT_TOP(i) \
    putPlace(&dword_773640[1][dword_547764[i]]); \
    PUT_COLOUR(0x7F3F3F3F); \
    putPicture(dword_773640[0][dword_547764[i]].x, dword_773640[0][dword_547764[i]].y)

/* draws one: with a model when it can be hit, otherwise as a flat piece with five corners */
static void sub_366820(LoosePiece *p)
{
    if (p->state == 0 || p->state == 2 || p->state == 4) {
        float *place = sub_151640();
        float depth;

        if (g_roomVisible[p->room] && !worldToScreenI(&p->pos.x, 0, 0, &depth, 0) && !(depth > 1.0f)) {
            float screen[16], turn[16], scale[16];
            int i;

            if (dword_76C238->turned != p->rot.y || !p->onWall) {
                if (!p->onWall) {
                    sub_1533E0(dword_773600, -1.5707964f);
                    dword_76C238->turned = -1.0f;
                } else {
                    sub_153440(dword_773600, p->rot.y);
                    dword_76C238->turned = p->rot.y;
                }
            }
            matSetPosition(dword_773600, p->pos.x, p->pos.y, p->pos.z);
            sub_1531D0(turn, dword_773600);
            turn[8] = 0.0f;
            turn[9] = 0.0f;
            turn[10] = 0.0f;
            matMul(screen, turn, dword_7B0CC0->mtx20C);
            sub_153240(scale);
            scale[5] = -1.0f;
            scale[12] = 1.0f;
            scale[13] = 1.0f;
            scale[14] = 2.0f;
            scale[10] = 0.0f;
            matMul(screen, screen, scale);
            matScaleColumns(screen, (float)dword_7E71C8->halfWidth, (float)dword_7E71C8->halfHeight, 1.0f);
            if (byte_7DE455 == 10 && g_numPlayers > 1 && dword_7B0CC0->num) {
                float half[16];

                sub_153240(half);
                half[9] = 0.5f;
                matMul(screen, screen, half);
            }
            sub_1CD50((Mtx *)screen);
            matMul(place, dword_773600, dword_7B0CC0->mtx208);
            sub_1C6F0((Mtx *)place);
            sub_1CD90(2, 146, 6, 12, -8);
            for (i = 0; i < 6; i++) {
                PUT_SIDE(i % 5);
            }
            sub_1D380();
            sub_1CD90(2, 146, 6, 6, -8);
            for (i = 0; i < 6; i++) {
                PUT_TOP(i);
            }
            sub_1D380();
        }
    } else if (p->state == 1) {
        PieceState *state = dword_76C238;

        state->model->pos.x = p->pos.x;
        state->model->pos.y = p->pos.y;
        state->model->pos.z = p->pos.z;
        state->model->unk032 = 2;
        state->model->unk0C0 = p->rot.x * 57.295776f;
        state->model->heading = p->rot.y * 57.295776f;
        state->model->unk0C8 = p->rot.z * 57.295776f;
        state->model->flags |= 0x201001;
        state->model->unk014 = 0;
        sub_19650(4);
        objDrawAllPasses(dword_76C238->model->obj);
        sub_19650(4);
        dword_76C238->model->flags &= ~0x200001;
    }
}

#define SQ(x) ((x) * (x))
#define DIST_SQ(a, b) (SQ((a)->x - (b)->x) + SQ((a)->y - (b)->y) + SQ((a)->z - (b)->z))
#define DOT(a, b) (((a)->x * (b)->x) + ((a)->y * (b)->y) + ((a)->z * (b)->z))
/* the part of a vector product along the floor */
#define DOT_FLAT(a, b) (((a)->x * (b)->x) + ((a)->z * (b)->z))
#define TO_FLOAT(x) ((float)(x))
#define ATAN2(y, x) ((float)atan2((y), (x)))
#define RANDOM (syncRand() * 2.3283064e-10f)

/* x between lo and hi */
static __forceinline float clampf(float x, float lo, float hi)
{
    return MAX(lo, (x > hi ? hi : x));
}

static __forceinline void vecNegate(Vec3 *out, Vec3 *v)
{
    out->x = 0.0f - v->x;
    out->y = 0.0f - v->y;
    out->z = 0.0f - v->z;
}

static __forceinline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

static __forceinline float dot(Vec3 *a, Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

/* puts a piece on the plane of its wall and turns its way along it. Walls stand upright.
   The original keeps each distance apart from its negative (0x367784), as when 0 - away is written out in every line. TO_FLOAT is a guess (as in 13 other files):
   with a plain cast 6 instructions differ, the products of the second distance change places. dot() beside DOT is a guess, too:
   the first distance written out with its brackets matches as well */
static void sub_3675E0(LoosePiece *p, Vec3 *out)
{
    Piece *wall = p->wall;
    Vec3 normal, from, side, up;
    float away;

    if (wall->a.x == wall->b.x && !dword_76C238->turn && !out) {
        p->pos.x = wall->a.x;
        return;
    }
    if (wall->a.z == wall->b.z && !dword_76C238->turn && !out) {
        p->pos.z = wall->b.z;
        return;
    }
    up.x = 0.0f;
    up.y = wall->b.y - wall->a.y;
    up.z = 0.0f;
    side.x = wall->b.x - wall->a.x;
    side.y = 0.0f;
    side.z = wall->b.z - wall->a.z;
    CROSS(&normal, &up, &side)
    vecNegate(&from, &wall->a);
    from.x += p->pos.x;
    from.y += p->pos.y;
    from.z += p->pos.z;
    sub_366130(&normal, &up, &side);
    if (out) {
        out->x = normal.x;
        out->y = normal.y;
        out->z = normal.z;
    }
    if (dword_76C238->turn) {
        p->rot.z = 0.0f;
        p->rot.x = 0.0f;
        p->rot.y = TO_FLOAT(atan2(normal.x, normal.z));
        dword_76C238->turn = 0;
    }
    away = dot(&from, &normal);
    p->pos.x += (0.0f - away) * normal.x;
    p->pos.y += (0.0f - away) * normal.y;
    p->pos.z += (0.0f - away) * normal.z;
    away = DOT(&p->way, &normal);
    p->way.x += (0.0f - away) * normal.x;
    p->way.y += (0.0f - away) * normal.y;
    p->way.z += (0.0f - away) * normal.z;
}

/* where between two distances to a plane the plane lies */
static __forceinline float shareOf(float a, float b)
{
    float one = absf(a), sum = absf(b) + one;
    float share = one / sum;

    if (sum == 0.0f)
        share = 0.5f;
    return share;
}

/* a group that has gone through a wall since the last tick goes on along it.
   Which access goes through wall and which through walls[i] is not visible, this is one mixture that matches: with wall in the plane 2 of 269 instructions differ, with wall everywhere 43,
   with walls[i] everywhere 137 */
static void sub_367820(PieceGroup *g, Vec3 *from)
{
    LoosePiece *p = &g->head;
    Prop *room = bgGetRoomObj(p->room);
    int count = room->unk1E4;
    Piece **walls = room->unk1F4;
    int i;

    for (i = 0; i < count; i++) {
        Piece *wall = walls[i];

        if (wall->b.y >= g->pos.y && g->pos.y >= wall->a.y) {
            Vec3 normal, up, side;
            float plane, now, before;

            up.x = 0.0f;
            up.y = wall->b.y - wall->a.y;
            up.z = 0.0f;
            side.x = wall->b.x - wall->a.x;
            side.y = 0.0f;
            side.z = wall->b.z - wall->a.z;
            CROSS(&normal, &up, &side)
            plane = DOT_FLAT(&walls[i]->a, &normal);
            now = DOT_FLAT(&g->pos, &normal) - plane;
            before = DOT_FLAT(from, &normal) - plane;
            if (before * now < 0.0f) {
                float share = shareOf(now, before);
                Vec3 at;
                float along;

                at.x = (1.0f - share) * g->pos.x;
                at.z = (1.0f - share) * g->pos.z;
                at.x += from->x * share;
                at.z += from->z * share;
                along = DOT_FLAT(&at, &side);
                if (along >= DOT_FLAT(&walls[i]->a, &side) && DOT_FLAT(&walls[i]->b, &side) >= along) {
                    Vec3 old;
                    float away;

                    sub_366130(&normal, &up, &side);
                    old.x = p->way.x;
                    old.y = p->way.y;
                    old.z = p->way.z;
                    p->wall = walls[i];
                    dword_76C238->turn = 1;
                    sub_3675E0(p, 0);
                    away = 0.0f - DOT(&old, &normal);
                    p->onWall = 1;
                    p->way.y += away;
                    g->axis.x = normal.x;
                    g->axis.y = normal.y;
                    g->axis.z = normal.z;
                    return;
                }
            }
        }
    }
}

/* 1 when a place is further than a margin outside the box of a room */
static __inline int outside(int room, Vec3 *pos, float margin, Vec3 *least, Vec3 *most)
{
    sub_3660B0(room, least, most);
    return least->x - margin > pos->x || pos->x > most->x + margin || least->y - margin > pos->y || pos->y > most->y + margin
        || least->z - margin > pos->z || pos->z > most->z + margin;
}

/* looks for the wall next to a piece; without one it goes into the next room or turns back at the end of this one */
static void sub_367CE0(LoosePiece *p, Vec3 *out)
{
    int found = -1;
    float best = FLT_MAX;
    Prop *room = bgGetRoomObj(p->room);
    int count = room->unk1E4;
    Piece **walls = room->unk1F4;
    int i, k, n;
    int rooms[10];
    Vec3 least, most;

    if (!count) {
        p->state = 3;
        return;
    }
    for (i = 0; count > i; i++) {
        float bz = walls[i]->b.z - p->pos.z, az = walls[i]->a.z - p->pos.z, bx = walls[i]->b.x - p->pos.x, ax = walls[i]->a.x - p->pos.x;
        float far = ax * ax + (bz * bz + (az * az + bx * bx));

        if (best > far && SQ(walls[i]->b.x - walls[i]->a.x) + SQ(walls[i]->b.z - walls[i]->a.z) + 0.05f >= far) {
            best = far;
            found = i;
        }
    }
    if (found != -1) {
        Vec3 old, normal;
        float far;

        old.x = p->way.x;
        old.y = p->way.y;
        old.z = p->way.z;
        p->wall = walls[found];
        dword_76C238->turn = 1;
        sub_3675E0(p, &normal);
        far = 0.0f - (old.x * normal.x + old.y * normal.y + old.z * normal.z);
        p->onWall = 1;
        p->way.y = far + p->way.y;
        if (out) {
            out->x = normal.x;
            out->y = normal.y;
            out->z = normal.z;
        }
        return;
    }
    n = sub_87720(p->room, rooms, 10);
    for (i = 0; i < n; i++)
        for (k = 0; k < 7; k++)
            if (rooms[i] == dword_5476C4[k] && rooms[i] != p->room) {
                if (!outside(rooms[i], &p->pos, 0.1f, &least, &most)) {
                    p->room = rooms[i];
                    return;
                }
            }
    sub_3660B0(p->room, &least, &most);
    if (least.x > p->pos.x)
        p->way.x = absf(p->way.x);
    if (p->pos.x > most.x)
        p->way.x = 0.0f - absf(p->way.x);
    if (least.z > p->pos.z)
        p->way.z = absf(p->way.z);
    if (p->pos.z > most.z)
        p->way.z = 0.0f - absf(p->way.z);
}

/* a piece at the end of its wall turns back; at the lower end it comes off the wall */
static void sub_3680A0(LoosePiece *p)
{
    Piece *wall = p->wall;

    if (wall->minX > p->pos.x)
        p->way.x = absf(p->way.x);
    else if (p->pos.x > wall->maxX)
        p->way.x = 0.0f - absf(p->way.x);
    if (wall->a.y > p->pos.y) {
        Vec3 normal, side, up;
        float speed;

        p->onWall = 0;
        speed = 0.0f - p->way.y;
        p->way.y = 0.0f;
        up.x = 0.0f;
        up.y = wall->b.y - wall->a.y;
        up.z = 0.0f;
        side.x = wall->b.x - wall->a.x;
        side.y = 0.0f;
        side.z = wall->b.z - wall->a.z;
        normal.x = up.y * side.z;
        normal.z = 0.0f - up.y * side.x;
        normal.y = 0.0f;
        sub_366130(&normal, &up, &side);
        p->way.x += normal.x * speed;
        p->way.y += normal.y * speed;
        p->way.z += normal.z * speed;
    } else if (p->pos.y > wall->b.y)
        p->way.y = 0.0f - absf(p->way.y);
    if (wall->minZ > p->pos.z)
        p->way.z = absf(p->way.z);
    else if (p->pos.z > wall->maxZ)
        p->way.z = 0.0f - absf(p->way.z);
}

static __forceinline void normalFlat(Vec3 *v)
{
    float scale;

    if (v->x == 0.0f) {
        scale = 1.0f / absf(v->z);
        v->x *= scale;
        v->y *= scale;
        v->z *= scale;
    } else if (v->z == 0.0f) {
        scale = 1.0f / absf(v->x);
        v->x *= scale;
        v->y *= scale;
        v->z *= scale;
    } else {
        float square = SQ(v->x) + SQ(v->y) + SQ(v->z);

        if (square > 0.0000001f) {
            scale = divSqrt(1.0f, square);
            v->x *= scale;
            v->y *= scale;
            v->z *= scale;
        }
    }
}

/* takes a piece round the corner to the next wall, also of the next room; 0 when there is none, then it turns back */
static int sub_368280(LoosePiece *p)
{
    Prop *room = bgGetRoomObj(p->room);
    float best = -FLT_MAX;
    int number = p->room;
    Piece *wall = p->wall;
    int found = -1;
    Vec3 box[2];                    /* lowest and highest corner of a room */
    int rooms[10];
    int i, k, n;

    if (outside(number, &p->pos, 0.0f, &box[0], &box[1])) {
        room = 0;
        n = sub_87720(number, rooms, 10);
        for (i = 0; i < n; i++)
            for (k = 0; k < 7; k++)
                if (rooms[i] == dword_5476C4[k] && rooms[i] != p->room) {
                    if (!outside(rooms[i], &p->pos, 0.1f, &box[0], &box[1])) {
                        room = bgGetRoomObj(rooms[i]);
                        number = rooms[i];
                        goto inside;
                    }
                }
    }
inside:
    if (room) {
        float az = wall->a.z - p->pos.z, ax = wall->a.x - p->pos.x, bz = wall->b.z - p->pos.z, bx = wall->b.x - p->pos.x;
        int count = room->unk1E4;
        Piece **walls = room->unk1F4;
        float x, z, wayX, wayZ, flatX, flatZ;
        int end;

        if (ax * ax + az * az < (bx * bx + bz * bz)) {
            x = wall->a.x;
            z = wall->a.z;
            end = 1;
        } else {
            x = wall->b.x;
            z = wall->b.z;
            end = 2;
        }
        wayX = wall->b.x - wall->a.x;
        wayZ = wall->b.z - wall->a.z;
        flatX = wayX;
        flatZ = wayZ;
        for (i = 0; i < count; i++) {
            if (wall == walls[i])
                continue;
            if ((0.2f > absf(x - walls[i]->a.x) || 0.2f > absf(x - walls[i]->b.x))
                && (0.2f > absf(z - walls[i]->a.z) || 0.2f > absf(z - walls[i]->b.z))
                && p->pos.y > walls[i]->a.y && walls[i]->b.y > p->pos.y) {
                float otherX, otherZ, square, along;

                square = flatX * flatX + flatZ * flatZ;
                if (square != 1.0f) {
                    square = (float)sqrt(square);
                    flatX = (1.0f / square) * flatX;
                    flatZ = (1.0f / square) * flatZ;
                }
                otherX = walls[i]->b.x - walls[i]->a.x;
                otherZ = walls[i]->b.z - walls[i]->a.z;
                square = otherX * otherX + otherZ * otherZ;
                if (square != 1.0f) {
                    square = (float)sqrt(square);
                    otherX = (1.0f / square) * otherX;
                    otherZ = (1.0f / square) * otherZ;
                }
                along = absf(otherX * flatX + otherZ * flatZ);
                if (along > best) {
                    best = along;
                    found = i;
                }
            }
        }
        if (found != -1) {
            Vec3 from, to;
            float speed;

            if (end == 1) {
                from.x = wall->a.x - wall->b.x;
                from.z = wall->a.z - wall->b.z;
            } else {
                from.x = wayX;
                from.z = wayZ;
            }
            from.y = 0.0f;
            if (absf(z - walls[found]->a.z) + absf(x - walls[found]->a.x) < absf(z - walls[found]->b.z) + absf(x - walls[found]->b.x)) {
                to.x = walls[found]->b.x - walls[found]->a.x;
                to.z = walls[found]->b.z - walls[found]->a.z;
            } else {
                to.x = walls[found]->a.x - walls[found]->b.x;
                to.z = walls[found]->a.z - walls[found]->b.z;
            }
            to.y = 0.0f;
            normalFlat(&from);
            normalFlat(&to);
            speed = DOT(&p->way, &from);
            p->way.x = p->way.x - speed * from.x + speed * to.x;
            p->way.y = p->way.y - speed * from.y + speed * to.y;
            p->way.z = p->way.z - speed * from.z + speed * to.z;
            p->wall = walls[found];
            p->room = number;
            dword_76C238->turn = 1;
            return 1;
        }
    }
    sub_3680A0(p);
    return 0;
}

/* 1 when a piece has gone past an edge of its wall */
static __inline int offWall(LoosePiece *p)
{
    Piece *wall = p->wall;

    return wall->minX - p->pos.x > 0.05f || -0.05f > wall->maxX - p->pos.x
        || wall->a.y > p->pos.y || p->pos.y > wall->b.y
        || wall->minZ - p->pos.z > 0.05f || -0.05f > wall->maxZ - p->pos.z;
}

/* back between the edges of its wall */
static __inline void keepOnWall(LoosePiece *p)
{
    Piece *wall = p->wall;

    if (wall->minX > p->pos.x)
        p->pos.x = wall->minX;
    else if (p->pos.x > wall->maxX)
        p->pos.x = wall->maxX;
    if (wall->a.y > p->pos.y)
        p->pos.y = wall->a.y;
    else if (p->pos.y > wall->b.y)
        p->pos.y = wall->b.y;
    if (wall->minZ > p->pos.z)
        p->pos.z = wall->minZ;
    else if (p->pos.z > wall->maxZ)
        p->pos.z = wall->maxZ;
}

/* an angle brought between half a turn to the left and half a turn to the right */
static __inline float shortestTurn(float turn)
{
    while (turn <= -3.1415927f)
        turn += 6.2831855f;
    while (turn > 3.1415927f)
        turn -= 6.2831855f;
    return turn;
}

/* a step of the course is not over at a time */
static __inline int stepLasts(int step, float time)
{
    return dword_5476E0[step].until > time;
}

/* seconds since the last picture */
#define STEP ((1.0f / dword_4E8CEC) * dword_4E7944)

/* moves the groups: at first to fixed places, then to the nearest player, along the walls and the floor.
   ATAN2 is a guess (the name too): with a plain (float)atan2() the last instruction of the second angle is shared by both arms (0x369057, 0x3690FF),
   with TO_FLOAT(atan2()) the product for way.y behind divSqrt takes its operands the other way round (0x369410). STEP stands for the time as in the
   functions below. Only the distance to the players is written out in products: with SQ there the loads change places at 0x368D53 */
void sub_368A10(void)
{
    int kind = -1;
    int i, k, n;
    Vec3 *goal[3];
    Vec3 target;
    float before;
    int step;

    if (!dword_4E7944)
        return;
    before = dword_76C238->time;
    dword_76C238->time += STEP;
    step = -1;
    for (i = 0; i < 3; i++)
        if (stepLasts(i, dword_76C238->time)) {
            step = i;
            kind = dword_5476E0[i].kind;
            goal[0] = &dword_5476E0[i].goal[0];
            goal[1] = &dword_5476E0[i].goal[1];
            goal[2] = &dword_5476E0[i].goal[2];
            if (kind == 1 && stepLasts(MAX(i - 1, 0), before))
                sub_366200(0);
            break;
        }
    if (step == -1)
        dword_76C238->unk0008 = 0;
    else if (step < 2) {
        PieceGroup *g = &dword_76C238->group[1];

        for (i = 0; i < dword_4E8CEC * 2; i++) {
            g->trail[i].x = g->pos.x;
            g->trail[i].y = g->pos.y;
            g->trail[i].z = g->pos.z;
        }
        dword_76C238->unk0008 = 1;
    } else
        dword_76C238->unk0008 = 2;
    for (i = 0; i < 8; i++) {
        PieceGroup *g = &dword_76C238->group[i];
        float turn, far, square;
        Vec3 old;

        g->unk04C = (g->unk04C - 1.0f) * TO_FLOAT(pow(dword_5476C0, dword_4E794C)) + 1.0f;
        if (g->count <= 0)
            continue;
        turn = 0.0f;
        if (kind == -1)
            for (k = 0; k < 8; k++) {
                PieceGroup *other = &dword_76C238->group[k];

                if (i != k && other->count > 0) {
                    float z = g->pos.z - dword_76C238->group[k].pos.z, y = g->pos.y - dword_76C238->group[k].pos.y, x = g->pos.x - dword_76C238->group[k].pos.x;

                    square = SQ(x) + SQ(y) + SQ(z);
                    if (other->unk048 != i) {
                        if (SQ(0.2f) > square) {
                            g->count += other->count;
                            other->count = 0;
                            other->unk048 = -1;
                            for (n = 0; n < 8; n++)
                                if (dword_76C238->group[n].count > 0 && dword_76C238->group[n].unk048 == k)
                                    dword_76C238->group[n].unk048 = -1;
                            for (n = 0; n < MAX_PIECES; n++)
                                if (dword_76C23C->piece[n].group == k)
                                    dword_76C23C->piece[n].group = i;
                            break;
                        }
                    } else if (square > SQ(0.3f)) {
                        other->unk048 = -1;
                        g->unk048 = -1;
                    }
                }
            }
        old.x = g->pos.x;
        old.y = g->pos.y;
        old.z = g->pos.z;
        if (kind == 1 || kind == 2) {
            target.x = goal[i]->x;
            target.y = goal[i]->y;
            target.z = goal[i]->z;
        } else {
            float best = FLT_MAX;

            for (k = 0; k < g_numPlayers; k++) {
                square = (g_players[k].unk0A8 - g->pos.x) * (g_players[k].unk0A8 - g->pos.x)
                    + (g_players[k].unk0AC - g->pos.y) * (g_players[k].unk0AC - g->pos.y)
                    + (g_players[k].unk0B0 - g->pos.z) * (g_players[k].unk0B0 - g->pos.z);
                if (best > square) {
                    best = square;
                    target.x = g_players[k].unk0A8;
                    target.y = g_players[k].unk0AC;
                    target.z = g_players[k].unk0B0;
                }
            }
        }
        for (k = 0; k < dword_4E7944; k++) {
            float m[16];
            float there, here, off;
            Vec3 way;

            way.x = target.x - g->pos.x;
            way.y = target.y - g->pos.y;
            way.z = target.z - g->pos.z;
            if (g->axis.y == 1.0f) {
                there = ATAN2(way.x, way.z);
                here = ATAN2(g->way.x, g->way.z);
            } else {
                Vec3 up, side;

                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                CROSS(&side, &up, &g->axis)
                there = ATAN2(DOT(&way, &up), DOT(&way, &side));
                here = ATAN2(DOT(&g->way, &up), DOT(&g->way, &side));
            }
            if (k == 0) {
                g->unk03C += (RANDOM * 2.0f - 1.0f) * (1.0f / dword_4E8CEC) * 10.0f;
                g->unk03C = clampf(g->unk03C, dword_547788, dword_54778C);
                turn = (1.0f / dword_4E8CEC) * g->unk03C;
            }
            if (kind == -1)
                turn += (RANDOM - 0.5f) * (1.0f / dword_4E8CEC) * dword_547794;
            off = shortestTurn(here - there);
            if (off < 0.0f)
                matFromAxisAngle(m, &g->axis.x, 0.0f - turn);
            else
                matFromAxisAngle(m, &g->axis.x, turn);
            matRotateVec(m, &g->way);
            if (k < dword_4E7944 - 1) {
                g->pos.x += ((1.0f / dword_4E8CEC) * g->unk04C * dword_5476B4) * g->way.x;
                g->pos.y += ((1.0f / dword_4E8CEC) * g->unk04C * dword_5476B4) * g->way.y;
                g->pos.z += ((1.0f / dword_4E8CEC) * g->unk04C * dword_5476B4) * g->way.z;
            }
        }
        far = 0.0f - ((g->way.x * g->axis.x + g->way.z * g->axis.z) + g->way.y * g->axis.y);
        g->way.x += far * g->axis.x;
        g->way.y += far * g->axis.y;
        g->way.z += far * g->axis.z;
        square = SQ(g->way.x) + SQ(g->way.y) + SQ(g->way.z);
        if (absf(square - 1.0f) > 0.1f && square > 0.0000001f) {
            float scale = divSqrt(1.0f, square);

            g->way.x *= scale;
            g->way.y *= scale;
            g->way.z *= scale;
        }
        g->pos.x += ((1.0f / dword_4E8CEC) * 4.0f) * g->way.x;
        g->pos.y += ((1.0f / dword_4E8CEC) * 4.0f) * g->way.y;
        g->pos.z += ((1.0f / dword_4E8CEC) * 4.0f) * g->way.z;
        g->head.pos.x = g->pos.x;
        g->head.pos.y = g->pos.y;
        g->head.pos.z = g->pos.z;
        g->head.way.x = g->way.x;
        g->head.way.y = g->way.y;
        g->head.way.z = g->way.z;
        if (g->head.onWall) {
            Vec3 at;

            at.x = g->head.pos.x;
            at.y = g->head.pos.y;
            at.z = g->head.pos.z;
            sub_3675E0(&g->head, &g->axis);
            if (offWall(&g->head)) {
                g->head.pos.x = at.x;
                g->head.pos.y = at.y;
                g->head.pos.z = at.z;
                sub_368280(&g->head);
                if (!g->head.onWall) {
                    g->axis.x = 0.0f;
                    g->axis.y = 1.0f;
                    g->axis.z = 0.0f;
                } else {
                    keepOnWall(&g->head);
                    sub_3675E0(&g->head, &g->axis);
                }
            }
        } else {
            Vec3 least, most;

            sub_3660B0(g->head.room, &least, &most);
            g->head.pos.y = least.y;
            sub_367820(g, &old);
            if (!g->head.onWall && (least.x > g->pos.x || g->pos.x > most.x || least.z > g->pos.z || g->pos.z > most.z))
                sub_367CE0(&g->head, &g->axis);
        }
        g->pos.x = g->head.pos.x;
        g->pos.y = g->head.pos.y;
        g->pos.z = g->head.pos.z;
        g->way.x = g->head.way.x;
        g->way.y = g->head.way.y;
        g->way.z = g->head.way.z;
        g->trail[g->unk044].x = g->pos.x;
        g->trail[g->unk044].y = g->pos.y;
        g->trail[g->unk044].z = g->pos.z;
        g->unk044 = (g->unk044 + 1) % (dword_4E8CEC * 2);
    }
}

/* the tick of the pieces themselves. Those of a group follow the way it has gone, each some ticks behind it, along the walls or on the floor.
   When its time is up a piece flies at the nearest player, or at the character FOOD, and hurts whom it reaches; hit ones fall and go to dust.
   NONMATCHING: 262 instructions, 123 without registers and slots, 32 bytes too long, 139 jumps for 138. TO_FLOAT is a guess (the original keeps the two angles at 0x36A0C3
   apart); that the flight stands in lines is the habit of the other states, the code of that place is the same with a loop: sub_3675E0 inside it twice (it matches by itself; its two copies of from share a slot in the
   original), the copy of the place of FOOD. DIST_SQ is a guess, spelled as in h/flyer.c, where the matching sub_379E30 asks in both arms as well: with the squares
   written out the last of the four copies of the search for the nearest player (0x36AE28) adds y and z first. sub_368A10 writes its own distance out, from three single fields.
   No sum is known to be added in another order; 400 runs on made-up records of rooms, walls and pieces the same;
   differential test INCOMPLETE (3, 5, 2 runs the same with seeds 1, 77, 5303, none different, up to 60% executed); 200 made-up valid records the same, 1584 of 1625 instructions */
void sub_369940(void)
{
    Prop *food = sub_15BA90('FOOD', 3);
    int seen;
    int i, k, axis;

    if (!dword_4E7944)
        return;
    if (!dword_76C238->visible)
        return;
    seen = 0;
    for (i = 0; i < 7; i++)
        seen |= ((unsigned char *)g_roomVisible)[dword_5476C4[i]];
    if (!seen)
        return;
    dword_76C238->unk3608 = 0;
    if (!food) {
        if (dword_76C238->foodTicks > 0)
            dword_76C238->foodTicks -= dword_4E7944;
    } else {
        Chr *chr;

        dword_76C238->foodTicks = dword_4E8CEC * 3;
        chr = food->chr;
        dword_76C238->food.x = chr->neckPos.x;
        dword_76C238->food.y = chr->neckPos.y;
        dword_76C238->food.z = chr->neckPos.z;
    }
    for (i = 0; i < 8; i++) {
        dword_76C238->group[i].sum.x = 0.0f;
        dword_76C238->group[i].sum.y = 0.0f;
        dword_76C238->group[i].sum.z = 0.0f;
        dword_76C238->group[i].count = 0;
    }
    for (i = 0; i < dword_76C238->count; i++) {
        LoosePiece *p = &dword_76C23C->piece[i];
        Vec3 least, most;

        if (p->state != 3) {
            sub_3660B0(p->room, &least, &most);
            for (axis = 0; axis < 3; axis++) {
                (&dword_76C238->group[p->group].sum.x)[axis] += (&p->pos.x)[axis];
            }
            dword_76C238->group[p->group].count++;
        }
        if (p->state == 0 || p->state == 2) {
            Vec3 normal, to;
            float m[16];
            float turn, there, here, behind, far, square;
            int at;

            if (!p->onWall) {
                normal.x = normal.z = 0.0f;
                normal.y = 1.0f;
            } else {
                Vec3 up, side;

                up.x = 0.0f;
                up.y = p->wall->b.y - p->wall->a.y;
                up.z = 0.0f;
                side.x = p->wall->b.x - p->wall->a.x;
                side.y = 0.0f;
                side.z = p->wall->b.z - p->wall->a.z;
                CROSS(&normal, &up, &side)
                sub_366130(&normal, &up, &side);
            }
            at = dword_76C238->group[p->group].unk044 - p->unk48;
            if (at < 0)
                at += dword_4E8CEC * 2;
            to.x = dword_76C238->group[p->group].trail[at].x;
            to.y = dword_76C238->group[p->group].trail[at].y;
            to.z = dword_76C238->group[p->group].trail[at].z;
            turn = 0.0f;
            to.x -= p->pos.x;
            to.y -= p->pos.y;
            to.z -= p->pos.z;
            if (normal.y == 1.0f) {
                there = TO_FLOAT(atan2(to.x, to.z));
                here = TO_FLOAT(atan2(p->way.x, p->way.z));
            } else {
                Vec3 up, side;

                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                CROSS(&side, &up, &normal)
                there = TO_FLOAT(atan2(DOT(&to, &up), to.x * side.x + to.y * side.y + to.z * side.z));
                here = TO_FLOAT(atan2(DOT(&p->way, &up), (p->way.y * side.y + p->way.x * side.x) + p->way.z * side.z));
            }
            behind = (p->unk48 / (dword_4E8CEC * 2) + 1.0f) * 16.0f;
            behind = 0.0f - behind;
            for (k = 0; k < dword_4E7944; k++) {
                float off = shortestTurn(here - there);
                float step;

                if (off < 0.0f)
                    step = ((RANDOM - 0.5f) * dword_547790 + behind) * (1.0f / dword_4E8CEC);
                else
                    step = -(((RANDOM - 0.5f) * dword_547790 + behind) * (1.0f / dword_4E8CEC));
                turn += step;
                here += step;
            }
            matFromAxisAngle(m, &normal.x, turn);
            matRotateVec(m, &p->way);
            far = 0.0f - ((p->way.x * normal.x + p->way.y * normal.y) + p->way.z * normal.z);
            p->way.x += far * normal.x;
            p->way.y += far * normal.y;
            p->way.z += far * normal.z;
            square = p->way.x * p->way.x + p->way.y * p->way.y + p->way.z * p->way.z;
            if (absf(square - 1.0f) > 0.1f && square > 0.0000001f) {
                float scale = divSqrt(1.0f, square);

                p->way.x *= scale;
                p->way.y *= scale;
                p->way.z *= scale;
            }
            p->pos.x += ((STEP * dword_76C238->group[p->group].unk04C) * dword_5476B0) * p->way.x;
            p->pos.y += ((STEP * dword_76C238->group[p->group].unk04C) * dword_5476B0) * p->way.y;
            p->pos.z += ((STEP * dword_76C238->group[p->group].unk04C) * dword_5476B0) * p->way.z;
            if (p->onWall) {
                Vec3 old;

                old.x = p->pos.x;
                old.y = p->pos.y;
                old.z = p->pos.z;
                sub_3675E0(p, 0);
                if (offWall(p)) {
                    p->pos.x = old.x;
                    p->pos.y = old.y;
                    p->pos.z = old.z;
                    sub_368280(p);
                    if (p->onWall) {
                        keepOnWall(p);
                        sub_3675E0(p, 0);
                    }
                }
            } else {
                Vec3 low, high;

                sub_3660B0(p->room, &low, &high);
                p->pos.y = 12.0f;
                if (low.x > p->pos.x || p->pos.x > high.x || low.z > p->pos.z || p->pos.z > high.z)
                    sub_367CE0(p, 0);
            }
            if (dword_76C238->unk0008 == 0) {
                for (k = 0; k < g_numPlayers; k++) {
                    if (!food ? DIST_SQ(&g_players[k].unk0B4, &p->pos) < 81.0f
                              : DIST_SQ(&dword_76C238->food, &p->pos) < 81.0f) {
                        p->unk34 -= dword_4E7944;
                        break;
                    }
                }
            } else if (dword_76C238->unk0008 == 2)
                p->unk34 -= dword_4E7944;
            if (p->unk34 <= 0 && p->state == 0) {
                Vec3 goal, back;
                float speed;

                p->state = 1;
                if (!food && dword_76C238->foodTicks <= 0) {
                    float best = FLT_MAX;

                    for (k = 0; k < g_numPlayers; k++) {
                        square = DIST_SQ(&g_players[k].unk0B4, &p->pos);
                        if (best > square) {
                            best = square;
                            goal.x = g_players[k].unk0B4.x - p->pos.x;
                            goal.y = g_players[k].unk0B4.y - p->pos.y;
                            goal.z = g_players[k].unk0B4.z - p->pos.z;
                        }
                    }
                } else {
                    goal.x = dword_76C238->food.x - p->pos.x;
                    goal.y = dword_76C238->food.y - p->pos.y;
                    goal.z = dword_76C238->food.z - p->pos.z;
                }
                back.x = 0.0f - p->way.x;
                back.y = 0.0f - p->way.y;
                back.z = 0.0f - p->way.z;
                sub_1128C0(texGetId(740), 1, 0x7F7F7F7F, 0, 0.2f, 1, p->room, &p->pos, &back);
                p->way.x += goal.x;
                p->way.y += goal.y;
                p->way.z += goal.z;
                p->way.y += 1.0f;
                square = (p->way.y * p->way.y + p->way.z * p->way.z) + p->way.x * p->way.x;
                if (square > 0.0000001f) {
                    float scale = divSqrt(1.0f, square);

                    p->way.x *= scale;
                    p->way.y *= scale;
                    p->way.z *= scale;
                }
                speed = (RANDOM + 1.0f) * dword_5476B8;
                p->way.x *= speed;
                p->way.y *= speed;
                p->way.z *= speed;
                p->rot.x = 0.0f;
                p->rot.z = -TO_FLOAT(atan2(p->way.y, TO_FLOAT(sqrt(p->way.x * p->way.x + p->way.z * p->way.z))));
                p->rot.y = TO_FLOAT(atan2(p->way.x, p->way.z)) + 1.5707964f;
                p->unk34 = (int)((RANDOM + 0.5f) * (dword_4E8CEC * 4.0f));
            } else if (p->state == 2) {
                p->unk38 -= (1.0f / dword_4E8CEC) * dword_4E794C;
                emitterSetPos(p->emitter, &p->pos);
                if (p->unk38 < 0.0f) {
                    SoundRequest s;
                    Vec3 up, down;
                    float m[16];
                    int sound;

                    up.x = 0.0f;
                    up.y = 1.0f;
                    up.z = 0.0f;
                    matFromEuler(m, p->rot.x, p->rot.y, p->rot.z);
                    matRotateVec(m, &up);
                    down.x = 0.0f - up.x;
                    down.y = 0.0f - up.y;
                    down.z = 0.0f - up.z;
                    sub_1128C0(texGetId(826), 1, 0x5F000020, 0, 0.1f, 1, p->room, &p->pos, &down);
                    sub_111AE0(0, &dword_76C238->burst, 1, &p->pos, &up);
                    sound = (syncRand() & 3) + 342;
                    sub_45390(&s);
                    s.hasPos = 1;
                    s.id = sound;
                    s.pos.x = p->pos.x;
                    s.pos.y = p->pos.y;
                    s.pos.z = p->pos.z;
                    sub_45820(&s);
                    p->state = 3;
                }
            }
        } else if (p->state == 1) {
            p->way.y -= STEP * 9.8f;
            p->pos.x += STEP * p->way.x;
            p->pos.y += STEP * p->way.y;
            p->pos.z += STEP * p->way.z;
            p->rot.z += STEP * 3.1415927f;
            for (k = 0; k < g_numPlayers; k++) {
                float z = p->pos.z - g_players[k].unk0B4.z, y = p->pos.y - g_players[k].unk0B4.y, x = p->pos.x - g_players[k].unk0B4.x;

                if (x * x + y * y + z * z < 1.0f) {
                    Damage hit;
                    Vec3 down;

                    down.x = 0.0f;
                    down.y = -1.0f;
                    down.z = 0.0f;
                    sub_B91F0(&hit);
                    hit.target = g_players[k].prop;
                    hit.amount = 0.01f;
                    hit.unk14 = -1;
                    hit.type = -1;
                    hit.unk3C = 0;
                    hit.position = &p->pos;
                    hit.direction = &down;
                    sub_BB6C0(&hit);
                }
            }
            for (k = 0; k < 3; k++) {
                if (((&p->pos.x)[k] > (&most.x)[k] && k != 1) || (&least.x)[k] > (&p->pos.x)[k]) {
                    if (k != 1)
                        sub_367CE0(p, 0);
                    else
                        p->onWall = 0;
                    p->state = 0;
                }
            }
        }
    }
    for (i = dword_76C238->count; i < MAX_PIECES; i++) {
        LoosePiece *p = &dword_76C23C->piece[i];

        if (p->state != 3)
            dword_76C238->group[p->group].count++;
    }
    for (i = 0; i < 8; i++)
        if (dword_76C238->group[i].count > 0) {
            float part = 1.0f / dword_76C238->group[i].count;

            dword_76C238->group[i].unk018.x = dword_76C238->group[i].sum.x * part;
            dword_76C238->group[i].unk018.y = dword_76C238->group[i].sum.y * part;
            dword_76C238->group[i].unk018.z = dword_76C238->group[i].sum.z * part;
        }
    for (i = 0; i < 7; i++) {
        bgGetRoomObj(dword_5476C4[i])->flags |= 0x10;
        sub_9E720(bgGetRoomObj(dword_5476C4[i]), sub_366440);
    }
}

/* the sound of all of them: from their middle, the louder the more there are. */
void sub_3697C0(void)
{
    PieceState *state = dword_76C238;
    Pieces *pieces = dword_76C23C;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    int count = 0;
    int i = 0;

    for (; i < state->count; i++) {
        LoosePiece *p = &pieces->piece[i];
        if (p->state != 3) {
            x += p->pos.x;
            y += p->pos.y;
            z += p->pos.z;
            count++;
        }
    }
    if (count) {
        float part = 1.0f / count;
        Vec3 next;

        next.x = part * x;
        next.y = part * y;
        next.z = part * z;
        next.x = (next.x - state->middle.x) * 0.1f + state->middle.x;
        next.y = (next.y - state->middle.y) * 0.1f + state->middle.y;
        next.z = (next.z - state->middle.z) * 0.1f + state->middle.z;
        state->middle.x = next.x;
        state->middle.y = next.y;
        state->middle.z = next.z;
    }
    while (i < MAX_PIECES)
        if (pieces->piece[i++].state != 3)
            count++;
    approachValue(&state->volume, MIN(count * 0.05f, 1.0f), 0.1f);
    sub_468A0(&dword_76C238->sound, &dword_76C238->middle, 346, dword_76C238->volume, 20.0f, 1.0f, 4);
}

/* everything to its beginning: three groups at fixed places, all pieces shared out between the first two, the effects and the shape of a piece.
   NONMATCHING: 2 instructions: way.z is read again for the distance (0x36C3E2), the original still has it in a register from the test of the loop; differential test INCOMPLETE (no conclusive run with seeds 1, 77, 5303: instruction limit) */
void sub_36BAB0(void)
{
    Vec3 zero = { 0.0f, 0.0f, 0.0f };
    Vec3 places[3] = { { -33.99f, 12.0f, 32.94f }, { -21.34f, 12.0f, 29.96f }, { -21.66f, 15.97f, 31.2f } };
    Vec3 ways[3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f } };
    int rooms[3] = { 40, 39, 39 };
    Vec3 one = { 1.0f, 1.0f, 1.0f };
    Vec3 rest = { -29.72f, 12.0f, 32.8f };
    Prop *room = bgGetRoomObj(40);
    unsigned int count = room->unk1E4;
    Piece **walls = room->unk1F4;
    int i;

    memset(dword_76C238, 0, sizeof(PieceState));
    memset(dword_76C23C->piece, 0, MAX_PIECES * sizeof(LoosePiece));
    dword_76C238->unk0008 = 0;
    dword_76C238->sound = -1;
    for (i = 0; i < 8; i++) {
        dword_76C238->group[i].head.room = 40;
        dword_76C238->group[i].head.wall = walls[syncRand() % count];
        dword_76C238->group[i].head.onWall = 0;
        dword_76C238->group[i].way.x = 1.0f;
        dword_76C238->group[i].axis.y = 1.0f;
        if (i < 3) {
            dword_76C238->group[i].pos.x = places[i].x;
            dword_76C238->group[i].pos.y = places[i].y;
            dword_76C238->group[i].pos.z = places[i].z;
            dword_76C238->group[i].head.pos.x = dword_76C238->group[i].pos.x;
            dword_76C238->group[i].head.pos.y = dword_76C238->group[i].pos.y;
            dword_76C238->group[i].head.pos.z = dword_76C238->group[i].pos.z;
            dword_76C238->group[i].way.x = ways[i].x;
            dword_76C238->group[i].way.y = ways[i].y;
            dword_76C238->group[i].way.z = ways[i].z;
            dword_76C238->group[i].head.room = rooms[i];
            if (i)
                sub_367CE0(&dword_76C238->group[i].head, &dword_76C238->group[i].axis);
        } else {
            dword_76C238->group[i].pos.x = rest.x;
            dword_76C238->group[i].pos.y = rest.y;
            dword_76C238->group[i].pos.z = rest.z;
        }
        dword_76C238->group[i].unk018.x = dword_76C238->group[i].pos.x;
        dword_76C238->group[i].unk018.y = dword_76C238->group[i].pos.y;
        dword_76C238->group[i].unk018.z = dword_76C238->group[i].pos.z;
        dword_76C238->group[i].count = 0;
        dword_76C238->group[i].unk048 = -1;
        dword_76C238->group[i].unk04C = 1.0f;
    }
    for (i = 0; i < MAX_PIECES; i++) {
        LoosePiece *p = &dword_76C23C->piece[i];
        float behind = RANDOM * RANDOM;
        PieceGroup *g;
        int tries = 8;
        float square;

        p->group = syncRand() % 3 > 1;
        g = &dword_76C238->group[p->group];
        p->pos.x = g->pos.x;
        p->pos.y = g->pos.y;
        p->pos.z = g->pos.z;
        p->onWall = g->head.onWall;
        p->wall = g->head.wall;
        p->room = g->head.room;
        if (g->axis.y == 1.0f) {
            p->way.y = 0.0f;
            do {
                p->way.x = RANDOM;
                p->way.z = RANDOM;
            } while (--tries && p->way.x * p->way.x + p->way.y * p->way.y + p->way.z * p->way.z <= FLT_EPSILON);
        } else {
            float away;

            do {
                p->way.x = (RANDOM - 0.5f) * 2.0f;
                p->way.y = (RANDOM - 0.5f) * 2.0f;
                p->way.z = (RANDOM - 0.5f) * 2.0f;
            } while (--tries && p->way.x * p->way.x + p->way.y * p->way.y + p->way.z * p->way.z <= FLT_EPSILON);
            away = dot(&g->axis, &p->way);
            p->way.x += (0.0f - away) * g->axis.x;
            p->way.y += (0.0f - away) * g->axis.y;
            p->way.z += (0.0f - away) * g->axis.z;
        }
        square = p->way.x * p->way.x + p->way.y * p->way.y + p->way.z * p->way.z;
        if (square > 0.0000001f) {
            float scale = divSqrt(1.0f, square);

            p->way.x *= scale;
            p->way.y *= scale;
            p->way.z *= scale;
        }
        p->colour = 0x7F7F7F7F;
        p->state = 0;
        p->rot.x = 0.0f;
        p->rot.y = 0.0f;
        p->rot.z = 0.0f;
        {
            Vec3 side;

            side.x = p->wall->b.x - p->wall->a.x;
            side.z = p->wall->b.z - p->wall->a.z;
            p->rot.y = (float)atan2(side.z, side.x);
        }
        p->unk34 = (int)(RANDOM * (dword_4E8CEC * 4.0f) + 2.0f);
        p->unk48 = (int)(dword_4E8CEC * behind * 2.0f);
        g->count++;
    }
    dword_76C238->unk3608 = 1;
    for (i = 0; i < 7; i++) {
        bgGetRoomObj(dword_5476C4[i])->flags |= 0x10;
        sub_9E720(bgGetRoomObj(dword_5476C4[i]), sub_366440);
    }
    emitterDefInit(&dword_76C238->modelLook, 5, 0, 1, 5.0f, 949, 0, 1.0f);
    sub_111680(0x175B5A00, 0x175B5A00, 0, 0.7f, 0.0f, 0.0f, 0.7f);
    sub_1117F0(0.07f, 0.0f, 0.1f, 0.0f, 1.0f, 0.5f);
    sub_111920(0.0f, 1.0f, 1.0f, 0.0f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_1118A0(&zero, &one, &zero, &zero);
    particleDefInit(&dword_76C238->modelBurst, (int)&dword_76C238->modelLook, 0, 0x8007, 3.0f, 2.0f, 0.001f);
    sub_111510(0.0f, 0.0f, 50.0f, 0.0f);
    dword_76C238->model = propCreate(444, &zero, &zero, 0, 0);
    dword_76C238->model->flags &= ~0x200001;
    for (i = 0; i < 5; i++) {
        float angle = i * 1.2566371f;
        float c, s;

        c = (float)cos(angle);
        dword_773640[0][i].x = c * 0.1f;
        s = (float)sin(angle);
        dword_773640[0][i].y = s * 0.1f;
        dword_773640[0][i].z = 0.05f;
        dword_773640[0][i].w = 1.0f;
        dword_773640[1][i].x = c * (0.1f * 0.2f);
        dword_773640[1][i].y = s * (0.1f * 0.2f);
        dword_773640[1][i].z = 0.1f;
        dword_773640[1][i].w = 1.0f;
    }
    dword_76C238->turned = -1.0f;
    dword_76C238->turn = 0;
    emitterDefInit(&dword_76C238->burstLook, 0, 0, 1, 0.5f, 849, 0, 1.0f);
    sub_111680(0x4F000000, 0x10000000, 0x07030100, 1.0f, 0.0f, 0.0f, 0.0f);
    sub_1117F0(0.05f, 0.0f, 0.2f, 0.0f, 1.0f, 1.0f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 4.0f, 0.0f);
    particleDefInit(&dword_76C238->burst, (int)&dword_76C238->burstLook, 0, 1, 2.0f, 3.0f, 0.2f);
    sub_111510(0.0f, 0.0f, 30.0f, 0.0f);
    emitterDefInit(&dword_76C238->fallingLook, 0, 1, 1, 0.2f, 773, 0, 1.0f);
    sub_111680(0x7F7F7F00, 0x7F7F7F00, 0, 1.0f, 0.0f, 0.0f, 0.0f);
    sub_1117F0(0.05f, 0.0f, 0.2f, 0.0f, 1.0f, 1.0f);
    sub_111860(0.0f, 360.0f, 0.04f, 0.025f);
    sub_111920(0.0f, 0.0f, -0.25f, 0.0f);
    particleDefInit(&dword_76C238->falling, (int)&dword_76C238->fallingLook, 0, 1, 0.0f, 0.05f, 0.5f);
    sub_111510(2.0f, 0.0f, 30.0f, 0.0f);
}

/* ticks that a picture may take */
static __inline int ticksAllowed(void)
{
    return byte_7DE455 == 10 && g_numPlayers > 1 ? 2 : 1;
}

/* the tick of the pieces while one of their rooms is in sight. The slower the game runs the fewer there are, 75 at least */
void sub_36B7A0(void)
{
    int gone = 0;
    int seen = 0;
    int i;

    if (!dword_76C238->visible)
        return;
    sub_3697C0();
    for (i = 0; i < 7; i++)
        seen |= ((unsigned char *)g_roomVisible)[dword_5476C4[i]];
    if (!seen)
        return;
    {
        int steady;

        for (i = 0; i < dword_76C238->count; i++)
            if (dword_76C23C->piece[i].state == 3)
                gone++;
        steady = 1;
        dword_76C180[dword_76C240++] = dword_4E7944;
        if (dword_76C240 >= 30)
            dword_76C240 = 0;
        for (i = 0; i < dword_4E8CEC; i++)
            if (dword_4E7944 > ticksAllowed())
                steady = 0;
        if (dword_4E7944 > ticksAllowed()) {
            dword_76C238->count = MAX(dword_76C238->count - 8, 75);
        } else if (steady && dword_76C238->count < MAX_PIECES) {
            int missing = MAX_PIECES - dword_76C238->count;

            for (i = 0; i < 4 && i < missing; i++) {
                LoosePiece *p = &dword_76C23C->piece[dword_76C238->count];
                int at = dword_76C238->group[p->group].unk044 - p->unk48;

                if (at < 0)
                    at += dword_4E8CEC * 2;
                p->pos.x = dword_76C238->group[p->group].trail[at].x;
                p->pos.y = dword_76C238->group[p->group].trail[at].y;
                p->pos.z = dword_76C238->group[p->group].trail[at].z;
                dword_76C238->count++;
            }
        }
    }
    if (gone == MAX_PIECES) {
        sub_2274C0(9, 0.0f);
        dword_76C238->visible = 0;
        sub_45460(dword_76C238->sound);
        dword_76C238->sound = -1;
        return;
    }
    for (i = 0; i < dword_76C238->count; i++) {
        LoosePiece *p = &dword_76C23C->piece[i];

        if (gone > 720.0f && p->state == 0) {
            SoundRequest s;
            Vec3 up;
            int sound;

            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            sub_111AE0(0, &dword_76C238->burst, 1, &p->pos, &up);
            p->state = 3;
            sound = (syncRand() & 3) + 342;
            sub_45390(&s);
            s.hasPos = 1;
            s.id = sound;
            s.pos.x = p->pos.x;
            s.pos.y = p->pos.y;
            s.pos.z = p->pos.z;
            sub_45820(&s);
        }
    }
    sub_368A10();
    sub_369940();
}

/* draws the pieces when one of their rooms is in sight, those with a model last */
void sub_36B610(void)
{
    int fog = sub_23270(0);
    int seen = 0;
    int i;

    if (!dword_76C238->visible)
        return;
    for (i = 0; i < 7; i++)
        seen |= dword_7B0CC0->roomVisible[dword_5476C4[i]];
    if (seen) {
        int filter = sub_19D70(1);

        sub_1C720(-6);
        for (i = 0; i < dword_76C238->count; i++) {
            if (dword_76C23C->piece[i].state != 1 && dword_76C23C->piece[i].state != 3)
                sub_366820(&dword_76C23C->piece[i]);
        }
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        sub_153240(dword_76C1F8);
        sub_1CD50((Mtx *)dword_76C1F8);
        for (i = 0; i < dword_76C238->count; i++) {
            LoosePiece *p = &dword_76C23C->piece[i];

            if (p->state == 1)
                sub_366820(p);
        }
        sub_19D70(filter);
        sub_23270(fog);
    }
}

/* something goes through a place: the pieces less than a metre away are gone.
   The original multiplies the way with the place of the piece, not with where it lies from there */
void sub_36C760(Vec3 *from, Vec3 *way)
{
    int i;

    for (i = 0; i < dword_76C238->count; i++) {
        LoosePiece *p = &dword_76C23C->piece[i];

        if (p->state == 1 && ((way->z * p->pos.z) + (way->y * p->pos.y)) + (p->pos.x * way->x) > 0.0f) {
            float z = from->z - p->pos.z, y = from->y - p->pos.y, x = from->x - p->pos.x;

            if (x * x + y * y + z * z < 1.0f) {
                SoundRequest s;
                int sound;

                sub_111AE0(0, &dword_76C238->burst, 1, &p->pos, &p->way);
                p->state = 3;
                sound = (syncRand() & 3) + 342;
                sub_45390(&s);
                s.hasPos = 1;
                s.id = sound;
                s.pos.x = p->pos.x;
                s.pos.y = p->pos.y;
                s.pos.z = p->pos.z;
                sub_45820(&s);
            }
        }
    }
}

/* a box with nothing in it */
static __forceinline void boxClear(Vec3 *least, Vec3 *most)
{
    least->x = FLT_MAX;
    least->y = FLT_MAX;
    least->z = FLT_MAX;
    most->x = -FLT_MAX;
    most->y = -FLT_MAX;
    most->z = -FLT_MAX;
}

/* makes room for the pieces, and works out the boxes around the rooms from their walls. */
void sub_36C440(void)
{
    int i, k;
    unsigned int n;

    dword_76C238 = memAlloc(sizeof(PieceState), 1);
    dword_76C23C = memAlloc(ROUND16(sizeof(Pieces)), 1);
    memset(dword_76C23C, 0, sizeof(Pieces));
    dword_76C23C->piece = memAllocAligned(32, MAX_PIECES * sizeof(LoosePiece), 1);
    for (i = 0; i < 7; i++) {
        Prop *obj = bgGetRoomObj(dword_5476C4[i]);
        Pieces *pieces = dword_76C23C;

        boxClear(&pieces->room[i].least, &pieces->room[i].most);
        for (k = 0; k < obj->unk1E4; k++) {
            Piece *solid = obj->unk1F4[k];

            pieces->room[i].least.x = MIN3(pieces->room[i].least.x, solid->a.x, solid->b.x);
            pieces->room[i].least.y = MIN3(pieces->room[i].least.y, solid->a.y, solid->b.y);
            pieces->room[i].least.z = MIN3(pieces->room[i].least.z, solid->a.z, solid->b.z);
            pieces->room[i].most.x = MAX3(pieces->room[i].most.x, solid->a.x, solid->b.x);
            pieces->room[i].most.y = MAX3(pieces->room[i].most.y, solid->a.y, solid->b.y);
            pieces->room[i].most.z = MAX3(pieces->room[i].most.z, solid->a.z, solid->b.z);
        }
        for (k = 0; k < obj->numUnk1F0; k++) {
            Wall *wall = obj->unk1F0[k];

            for (n = 0; n < wall->numPoints; n++) {
                pieces->room[i].least.x = MIN(pieces->room[i].least.x, wall->points[n].pos.x);
                pieces->room[i].most.x = MAX(pieces->room[i].most.x, wall->points[n].pos.x);
                pieces->room[i].least.y = MIN(pieces->room[i].least.y, wall->points[n].pos.y);
                pieces->room[i].most.y = MAX(pieces->room[i].most.y, wall->points[n].pos.y);
                pieces->room[i].least.z = MIN(pieces->room[i].least.z, wall->points[n].pos.z);
                pieces->room[i].most.z = MAX(pieces->room[i].most.z, wall->points[n].pos.z);
            }
        }
    }
}

void sub_36C740(void)
{
    if (dword_79094C == 1) {
        sub_36C440();
        sub_1D1E80();
    }
}
