/* Pool of 184-byte objects at 0x73D950, each attached to a prop, and lists of them by room. */
#include <string.h>
#include <math.h>
#include "game.h"
#include "texture.h"
#include "fx.h"
#include "actors.h"
#include "weapons.h"
#include "rooms.h"
#include "draw.h"
#include "system.h"
#include "maths.h"
#include "cpu.h"
#include "effects.h"
#include "model.h"
#include "vertexread.h"
#include "drawcalls.h"
#include "worldcalls.h"
#include "vecCross.h"
#include "frontvars.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

#define CLAMP1(x) ((x) > 1.0f ? 1.0f : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct Tracked {    /* 0xB8 bytes */
    Vec3  points[8];        /* 00 */
    short uv[8][2];         /* 60 */
    struct Tracked *next, *prev;    /* 80 in the list of its room */
    struct Tracked *next2, *prev2;  /* 88 in the list dword_73C34C */
    unsigned short unk90;
    unsigned short list;    /* 92 first index of dword_73C350 */
    short flags;            /* 94 1 lit by its room, 2 fades in, 4 changes the blending over 7 units of unkB0 */
    short unk96;            /* 96 texture, -1 when free */
    unsigned char numPoints;    /* 98 */
    unsigned char room;     /* 99 */
    signed char matrix;     /* 9A of the owner, < 0: the first */
    unsigned char part;     /* 9B of the owner's model, 0 = none */
    Prop *owner;            /* 9C */
    float unkA0;            /* A0 strength */
    float unkA4;            /* A4 another factor of it */
    int   colour;           /* A8 without alpha */
    unsigned short filter;  /* AC */
    float unkB0;            /* B0 how long it exists (guess) */
    float unkB4;
} Tracked;
ASSERT_SIZE(Tracked, 0xB8);

typedef struct {            /* 100 bytes, a mark waiting to be made */
    unsigned short unk00;
    short unk02;            /* 02 copy of hit.unk08 */
    short flags;            /* 04 */
    int   texture;          /* 08 */
    short unk0C;
    float size;             /* 10 */
    int   colour;           /* 14 */
    float unk18;
    float angle;            /* 1C degrees */
    int   unk20;            /* 20 0 = not turned */
    int   unk24[2];
    RayHit hit;             /* 2C what was hit; obj is an ObjInst */
    Vec3  pos;              /* 4C */
    Vec3  normal;           /* 58 */
} TrackedRef;
ASSERT_SIZE(TrackedRef, 100);
#define HIT_OBJ(hit) ((ObjInst *)(hit).obj)

typedef struct {            /* 60 bytes, used as a ring */
    int   unk00;            /* 00 -1 when free */
    Prop *prop;             /* 04 */
    Vec3  unk08;
    Vec3  unk14;            /* 14 normal */
    int   unk20[6];
    int   time;             /* 38 ticks */
} RingEntry;

typedef struct { unsigned short unk00[3], firstVertex, unk08; } Strip;     /* the same records as ModelSurface */
ASSERT_SIZE(Strip, 10);

#define PART_FACES(part) ((part)->faces)
#define PART_STRIPS(part, n) ((Strip *)(part)->unk60[n])
#define MODEL_PACKED(model) ((model)->flags & 0x10)
#define MODEL_ORIGIN(model) (&(model)->origin)

typedef struct {            /* a face that a mark reaches */
    RayHit hit;             /* only obj, part and unk10, the number of the face */
    Vec3  pos;              /* 20 */
    Vec3  normal;           /* 2C */
} MarkPlace;
ASSERT_SIZE(MarkPlace, 56);

/* a side of a face that a mark goes over: its two corners, the first -1 = end of the list.
   Not a record: one of 8 bytes would make the compiler align the frame of sub_1154E0 */
typedef int CutSide[2];

typedef struct {            /* the marks with TrackedRef.unk00 == 1 */
    Tracked t;
    int   unkB8;
    float angle;            /* BC */
} TrackedBig;
ASSERT_SIZE(TrackedBig, 0xC0);

static Tracked *g_tracked;
static int g_numTracked = 500;
static Tracked *dword_73C34C;
static Tracked *dword_73C350[3][213];
static int dword_73CD4C;            /* end of the ring */
static RingEntry dword_73CD50[50];
static int dword_73D908;            /* entries in the ring */
static int dword_73D90C;
static int dword_73D910[14];
static int dword_73D948, dword_73D94C;
static int dword_73D954, dword_73D958, dword_73D95C;
static TrackedBig *dword_73D960;
static TrackedRef unk_73BD70[15];

typedef struct {            /* 20 bytes, pictures of the marks */
    int   texture;
    float size;
    int   unk08;
    short unk0C;
    int   unk10;
} MarkTexture;

extern MarkTexture dword_4E6160[];



void sub_1121E0(void)
{
    int i, j, n;

    memset(dword_73CD50, 0, sizeof(dword_73CD50));
    dword_73C34C = 0;
    dword_73CD4C = 0;
    dword_73D908 = 0;
    dword_73D95C = g_numRooms;
    n = (g_numRooms + 16) / 16;
    dword_73D958 = n;
    if (n < 1) {
        n = 1;
        dword_73D958 = n;
    }
    dword_73D954 = g_numTracked / n;
    if (dword_73D954 > 150)
        dword_73D954 = 150;
    for (i = 0; i < n; i++)
        dword_73D910[i] = 0;
    dword_73D90C = 0;
    for (i = 0; i < 3; i++)
        for (j = 212; j >= 0; j--)
            dword_73C350[i][j] = 0;
    for (i = 0; i < g_numTracked; i++) {
        g_tracked[i].unk96 = -1;
        g_tracked[i].next = 0;
        g_tracked[i].prev = 0;
        g_tracked[i].next2 = 0;
        g_tracked[i].prev2 = 0;
        g_tracked[i].room = 0;
    }
    dword_73D960->t.unk96 = -1;
    dword_73D960->t.next = 0;
    dword_73D960->t.prev = 0;
    dword_73D960->t.next2 = 0;
    dword_73D960->t.prev2 = 0;
    dword_73D960->t.room = 0;
    for (i = 0; i < 15; i++)
        unk_73BD70[i].hit.obj = 0;
    dword_73D948 = 0;
    dword_73D94C = 0;
}

void sub_112310(void)
{
    switch (sub_1CDAE0()) {
    case 2: g_numTracked = 400; break;
    case 3: g_numTracked = 265; break;
    case 4: g_numTracked = 200; break;
    default: g_numTracked = 500; break;
    }
    g_tracked = memAlloc((g_numTracked * sizeof(Tracked) + 15) & ~15, 1);
    memset(g_tracked, 0, (g_numTracked * sizeof(Tracked) + 15) & ~15);
    dword_73D960 = memAlloc((sizeof(Tracked) + 15) & ~15, 1);
    memset(dword_73D960, 0, (sizeof(Tracked) + 15) & ~15);
    sub_1121E0();
}

void trackedShutdown(void)
{
    if (!dword_6B7AA8)
        g_tracked = 0;
}

/* take it out of its lists */
static void sub_1123C0(Tracked *t)
{
    if (!t->next && !t->prev) {
        if (t->room > 0 && dword_73C350[t->list][t->room] == t)
            dword_73C350[t->list][t->room] = 0;
    } else if (!t->prev) {
        dword_73C350[t->list][t->room] = t->next;
        t->next->prev = 0;
        t->next = 0;
    } else if (!t->next) {
        t->prev->next = 0;
        t->prev = 0;
    } else {
        t->next->prev = t->prev;
        t->prev->next = t->next;
        t->prev = 0;
        t->next = 0;
    }
    if (t->prev2)
        t->prev2->next2 = t->next2;
    else if (t == dword_73C34C)
        dword_73C34C = 0;
    if (t->next2)
        t->next2->prev2 = t->prev2;
    t->prev2 = 0;
    t->next2 = 0;
    t->room = 0;
}

void trackedFree(Tracked *t)
{
    if (t) {
        t->unk96 = -1;
        sub_1123C0(t);
    }
}

/* a colour times the light of the room the mark is in */
int sub_1124D0(Tracked *t, unsigned int colour)
{
    int room;
    float low, light;

    if (dword_79094C == 100 && t->owner)
        room = t->owner->roomNum;
    else
        room = t->room;
    low = dword_79094C == 100 ? 0.05f : 0.25f;
    if (room <= 0 || room >= g_numRooms + 1)
        return colour;
    {
        unsigned int r, g, b;
        g = (colour >> 8) & 0xFF;
        b = colour & 0xFF;
        r = (colour >> 16) & 0xFF;
        light = (dword_7AC880[room].x + dword_7AC880[room].y + dword_7AC880[room].z) * 0.33333334f;
        light = (light - 0.4f) * 1.3f + 0.4f;
        light = MAX(low, light);
        if (light > 1.0f)
            light = 1.0f;
        colour = (((((unsigned int)(r * light) << 8) | (unsigned int)(g * light)) << 8) | (unsigned int)(b * light)) | (colour & 0xFF000000);
        return sub_1164C0(colour, room);
    }
}

void sub_112C80(Tracked *t)
{
    int alpha = (unsigned char)(t->unkA4 * t->unkA0 * 127.0f);
    unsigned int colour = (alpha << 24) | t->colour;

    if (t->flags & 4) {
        float time = t->unkB0 * (1.0f / 7.0f);

        if (1.0f > time)
            sub_19B10(7, (int)(127.0f - (float)sin(CLAMP1(time) * 1.5707964f) * 127.0f), 0, 0, 2, 0);
    } else if (t->flags & 2) {
        float time = t->unkB0 * 2.0f;

        colour = (colour & 0xFFFFFF) | ((int)(alpha * CLAMP1(time)) << 24);
    }
    if (t->flags & 1)
        colour = sub_1124D0(t, colour);
    if (colour & 0xFF000000) {
        int i;

        sub_1CD90(2, 146, 0, t->numPoints, t->unk96);
        for (i = 0; i < t->numPoints; i++) {
            float u, v;

            *g_vtxOut = t->points[i].x; g_vtxOut++;
            *g_vtxOut = t->points[i].y; g_vtxOut++;
            *g_vtxOut = t->points[i].z; g_vtxOut++;
            *(int *)g_vtxOut = colour; g_vtxOut++;
            u = t->uv[i][0];
            v = t->uv[i][1];
            *g_vtxOut = u * (1.0f / 16384.0f); g_vtxOut++;
            *g_vtxOut = v * (1.0f / 16384.0f); g_vtxOut++;
        }
        sub_1D380();
    }
    if (t->flags & 4)
        sub_19650(2);
}

/* draw the marks of one list and room */
void sub_112EA0(int room, unsigned short list)
{
    if (!(g_gameFlags & 0x20000000)) {
        Tracked **head = &dword_73C350[list][room];

        if (*head) {
            Mtx matrix;
            Tracked *t;
            float *last = 0;

            matPerspective(&matrix, ((float)dword_4E8CF4 / dword_4C045C) / ((float)dword_4E8CF0 / dword_4C0458) * dword_7E71C8->width / dword_7E71C8->height,
                dword_7B0CC0->fov * 0.017453292f, dword_4DCB08 * 1.005f, dword_4DCB0C * 1.005f);
            sub_1C5D0(&matrix);
            sub_19650(11);
            for (t = *head; t; t = t->next) {
                float *mtx;

                if (t->owner) {
                    if (t->part) {
                        ObjInst *obj = t->owner->obj;
                        RoomMesh *part = (RoomMesh *)obj->model + (t->part - obj->model->numParts);

                        if (part && part->parts && !(part->parts & obj->shownParts))
                            continue;
                    }
                    if (!t->owner->obj->unk020[0])
                        continue;
                    mtx = (float *)t->owner->obj->unk020[0] + (t->matrix >= 0 ? t->matrix : 0) * 16;
                    if (last != mtx) {
                        sub_1C6F0((Mtx *)mtx);
                        last = mtx;
                    }
                    sub_19D70(t->filter);
                    sub_112C80(t);
                } else {
                    mtx = dword_7B0CC0->mtx208;
                    if (last != mtx) {
                        sub_1C6F0((Mtx *)mtx);
                        last = mtx;
                    }
                    sub_19D70(t->filter);
                    sub_112C80(t);
                }
            }
            sub_1C5D0((Mtx *)dword_7B0CC0->mtx204);
        }
    }
}

/* may this kind of prop have marks? */
static int sub_112630(Prop *prop)
{
    if (!prop || (prop->flags & 0x400))
        return 0;
    switch (prop->kind) {
    case 1:
    case 2:
    case 4:
    case 0x80:
    case 0x200:
    case 0x2000:
    case 0x20000:
    case 0x4000000:
    case 0x8000000:
        return 1;
    }
    return 0;
}

/* keep the surface that was hit, with the place relative to its part */
static void sub_112690(TrackedRef *m, Prop *prop, Vec3 *pos, Vec3 *normal, int a4)
{
    RoomMesh *part;
    Vec3 from, dir;

    if (m->unk20)
        m->angle = (float)(localRand() % 360);
    else
        m->angle = 135.0f;
    rayHitGet(&m->hit);
    m->unk02 = m->hit.unk08;
    m->pos.x = pos->x;
    m->pos.y = pos->y;
    m->pos.z = pos->z;
    m->normal.x = normal->x;
    m->normal.y = normal->y;
    m->normal.z = normal->z;
    part = (RoomMesh *)HIT_OBJ(m->hit)->model + (m->hit.part - HIT_OBJ(m->hit)->model->numParts);
    if (a4)
        m->flags |= 1;
    if (prop->unk032) {
        Mtx matrix;

        sub_A14B0(&matrix, prop, 0, 0);
        m->pos.x -= prop->pos.x;
        m->pos.y -= prop->pos.y;
        m->pos.z -= prop->pos.z;
        matInvRotateVec(&matrix.m[0][0], &m->pos.x);
        matInvRotateVec(&matrix.m[0][0], &m->normal.x);
        if (HIT_OBJ(m->hit)->mtx && part->matrix >= 0) {
            float *mtx = HIT_OBJ(m->hit)->mtx + part->matrix * 16;

            m->pos.x -= mtx[12];
            m->pos.y -= mtx[13];
            m->pos.z -= mtx[14];
            matInvRotateVec(mtx, &m->pos.x);
            matInvRotateVec(mtx, &m->normal.x);
        }
    }
    from.x = normal->x * 0.1f + pos->x;
    from.y = normal->y * 0.1f + pos->y;
    from.z = normal->z * 0.1f + pos->z;
    dir.x = normal->x * -0.2f;
    dir.y = normal->y * -0.2f;
    dir.z = normal->z * -0.2f;
    if (sub_919D0(HIT_OBJ(m->hit), &from, &dir, 0, 0, 0, 0))
        dword_73D94C = (dword_73D94C + 1) % 15;
}

/* look for a surface along a line and make a mark on it; 0 when there is none */
int sub_1128C0(int texture, int a2, int colour, int flags, float size, int a6, int a7, Vec3 *from, Vec3 *dir)
{
    Vec3 normal, pos;
    Prop *prop = sub_88C60(a7, from, dir, 0, &pos, &normal, 0, 0x2010078, 0, 0);

    if (sub_112630(prop)) {
        TrackedRef *m;

        if ((dword_73D94C + 1) % 15 == dword_73D948)
            dword_73D948 = (dword_73D948 + 1) % 15;
        m = &unk_73BD70[dword_73D94C];
        m->texture = texture;
        m->colour = colour;
        m->size = size;
        m->flags = flags;
        m->unk20 = a6;
        m->unk0C = a2; m->unk18 = 0.0f;
        sub_112690(m, prop, &pos, &normal, 0);
        return 1;
    }
    return 0;
}

/* a prop goes away */
void sub_1129B0(Prop *prop)
{
    int i;

    for (i = 0; i < g_numTracked; i++) {
        if (g_tracked[i].owner == prop) {
            g_tracked[i].unk96 = -1;
            sub_1123C0(&g_tracked[i]);
        }
    }
    for (i = 0; i < 15; i++)
        if (unk_73BD70[i].hit.obj && HIT_OBJ(unk_73BD70[i].hit)->prop == prop)
            unk_73BD70[i].hit.obj = 0;
}

void sub_112A20(Tracked *t, float a)
{
    t->unkA0 = a;
}

/* add a face to the places of a mark when it looks the same way and is not among them
   NONMATCHING: 4 instructions: the order of the loads and differences of one distance (0x112BCD to 0x112BEE); size exact. That the list of the faces is a local and the face is
   asked for by its number each time is a guess; the order of the parameters of the static makes no difference (35 tried).
   Differential test INCOMPLETE (seeds 1, 77, 5303: none different, 95%, 8 runs at the limit); 100 made-up valid records the same, all instructions, 7 of 8 planted mistakes seen */
static void sub_112A40(Vec3 *pos, MarkPlace *list, int *count, ObjInst *obj, int partNum, int faceNum, Vec3 *normal)
{
    RoomModel *model = (RoomModel *)obj->model;
    RoomMesh *part = (RoomMesh *)model + (partNum - model->numParts);

    if (!part->parts || (part->parts & obj->shownParts)) {
        PartFaces *faces = PART_FACES(part);
        Face *all = faces->faces;
        int n = all[faceNum].unk04 >> 6;
        Vec3 dir;

        dir.x = all[faceNum].normal[0] * (1.0f / 127.0f);
        dir.y = all[faceNum].normal[1] * (1.0f / 127.0f);
        dir.z = all[faceNum].normal[2] * (1.0f / 127.0f);
        if (dir.x * normal->x + dir.y * normal->y + dir.z * normal->z >= 0.7f) {
            int i;
            void *vertices;
            Strip *strips, *strip;
            signed char *corner;

            for (i = 0; i < *count; i++)
                if (list[i].hit.obj == (int *)obj && list[i].hit.part == partNum && list[i].hit.unk10 == faceNum)
                    return;
            vertices = &part->unk00[n];
            strips = PART_STRIPS(part, n);
            strip = &strips[all[faceNum].strip];
            corner = &faces->corners[all[faceNum].corners];
            if (dword_79094C != 100 || strips) {
                Vec3 p, away;
                float d;

                list[*count].hit.obj = (int *)obj;
                list[*count].hit.part = partNum;
                list[*count].hit.unk10 = faceNum;
                vtxReadPos(&p.x, model, vertices, strip, *corner);
                away.x = pos->x - p.x;
                away.y = pos->y - p.y;
                away.z = pos->z - p.z;
                d = away.x * dir.x + away.y * dir.y + away.z * dir.z;
                list[*count].pos.x = pos->x - d * dir.x;
                list[*count].pos.y = pos->y - d * dir.y;
                list[*count].pos.z = pos->z - d * dir.z;
                list[*count].normal.x = dir.x;
                list[*count].normal.y = dir.y;
                list[*count].normal.z = dir.z;
                (*count)++;
            }
        }
    }
}

/* a mark on a character: keep the place relative to the matrix of the part that was hit */
void sub_113070(Prop *prop, Vec3 *pos, Vec3 *normal)
{
    RoomModel *model = (RoomModel *)prop->obj->model;
    RoomMesh *parts = (RoomMesh *)model - model->numParts;

    if (!prop->player && dword_73D908 != 50) {
        Vec3 p, n, dir, from;
        Mtx matrix;
        float *mtx;
        int m;

        p.x = pos->x;
        p.y = pos->y;
        p.z = pos->z;
        n.x = normal->x;
        n.y = normal->y;
        n.z = normal->z;
        from.x = n.x + p.x;
        from.y = n.y + p.y;
        from.z = n.z + p.z;
        dir.x = 0.0f - n.x;
        dir.y = 0.0f - n.y;
        dir.z = 0.0f - n.z;
        sub_D9760(prop, &from, &dir, 0, 1, &p, &n, 0);
        m = parts[sub_D6A80()].matrix;
        if (m < 0) {
            if (parts[sub_D6A80()].parent >= 0)
                m = parts[parts[sub_D6A80()].parent].matrix;
            if (m < 0 && parts[sub_D6A80()].child >= 0)
                m = parts[parts[sub_D6A80()].child].matrix;
        }
        p.x -= prop->pos.x;
        p.y -= prop->pos.y;
        p.z -= prop->pos.z;
        sub_A14B0(&matrix, prop, 0, 0);
        matInvRotateVec(&matrix.m[0][0], &p.x);
        matInvRotateVec(&matrix.m[0][0], &n.x);
        mtx = prop->obj->mtx + m * 16;
        p.x -= mtx[12];
        p.y -= mtx[13];
        p.z -= mtx[14];
        matInvRotateVec(mtx, &p.x);
        matInvRotateVec(mtx, &n.x);
        dword_73CD50[dword_73CD4C].unk00 = m;
        dword_73CD50[dword_73CD4C].prop = prop;
        dword_73CD50[dword_73CD4C].time = 0;
        dword_73CD50[dword_73CD4C].unk08.x = p.x;
        dword_73CD50[dword_73CD4C].unk08.y = p.y;
        dword_73CD50[dword_73CD4C].unk08.z = p.z;
        dword_73CD50[dword_73CD4C].unk14.x = n.x;
        dword_73CD50[dword_73CD4C].unk14.y = n.y;
        dword_73CD50[dword_73CD4C].unk14.z = n.z;
        dword_73CD4C++;
        dword_73D908++;
        if (dword_73CD4C >= 50)
            dword_73CD4C = 0;
    }
}

/* the ring entries in use are the ones before dword_73CD4C, in one or two pieces */
void sub_113340(void)
{
    int count = dword_73D908;
    int head = dword_73CD4C;
    int pass = 0;
    int more = 1;
    int i, end;

    for (;;) {
        int start = head - count;

        if (start < 0) {
            if (pass == -1) {
                more = 0;
                end = head;
            } else {
                end = 50;
            }
            i = start + 50;
        } else {
            i = start;
            end = head;
            more = 0;
        }
        for (; i < end; i++) {
            dword_73CD50[i].time += dword_4E7944;
            if ((float)dword_73CD50[i].time >= dword_4E8CEC * 0.25f) {
                dword_73CD50[i].unk00 = -1;
                dword_73CD50[i].prop = 0;
                dword_73CD50[i].time = -1;
                dword_73CD50[i].unk08.x = 0.0f;
                dword_73CD50[i].unk08.y = 0.0f;
                dword_73CD50[i].unk08.z = 0.0f;
                count--;
            }
        }
        if (!more)
            break;
        pass = -1;
    }
    dword_73D908 = count;
}

void sub_1133F0(void)
{
    int pass = 0;
    int more = 1;
    int head, i, end, blend;

    if (dword_73D908 <= 0)
        return;
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    blend = sub_19650(11);
    sub_19D70(2);
    head = dword_73CD4C;
    for (;;) {
        int start = head - dword_73D908;

        if (start < 0) {
            if (pass == -1) {
                more = 0;
                end = head;
            } else {
                end = 50;
            }
            i = start + 50;
        } else {
            i = start;
            end = head;
            more = 0;
        }
        for (; i < end; i++) {
            Prop *prop = dword_73CD50[i].prop;
            if (prop && (prop->flags & 0x80000000)) {
                dword_73CD50[i].unk00 = -1;
                dword_73CD50[i].prop = 0;
                dword_73CD50[i].time = -1;
                dword_73CD50[i].unk08.x = 0.0f;
                dword_73CD50[i].unk08.y = 0.0f;
                dword_73CD50[i].unk08.z = 0.0f;
                dword_73D908--;
            }
        }
        if (!more)
            break;
        pass = -1;
    }
    sub_19650(blend);
}

static __inline float vecDot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* is p on the inner side of the plane through q? */
static __inline int isInside(Vec3 *p, Vec3 *q, Vec3 *normal)
{
    Vec3 d;

    d.x = p->x - q->x;
    d.y = p->y - q->y;
    d.z = p->z - q->z;
    return vecDot(&d, normal) <= 0.0f;
}

/* where the line from a to b goes through the plane through p with this normal */
static __inline void cutLine(Vec3 *out, Vec3 *a, Vec3 *b, Vec3 *p, Vec3 *normal)
{
    Vec3 d;
    float t;

    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    t = (vecDot(normal, p) - vecDot(normal, a)) / vecDot(normal, &d);
    out->x = t * d.x + a->x;
    out->y = t * d.y + a->y;
    out->z = t * d.z + a->z;
}

#define NEXT_POINT() if (numOut < 7) numOut++;
#define ADD_SIDE() if (sides && first && numSides < 8) { sides[numSides][0] = i; sides[numSides][1] = next; numSides++; first = 0; }

/* cut a mark to the shape of a face, 0 when nothing is left. sides: the sides of the face that it goes over.
   uEdge and vEdge are arrays by the frame: v0, v1 and u0, u1 lie side by side at 60 and 80.
   The places of the new points are kept in o and cut while numOut moves on (113aa7, 113bd0, 113c9c). Guesses: cut in the arm that only cuts, a name as in the other arms;
   the pointer corner for t->points; p walking over the points; the brackets round the products of d. The operands of d in the last loop match only with all of them */
static int sub_1134D0(Vec3 *normal, Tracked *t, int u, int v, void *points, Vec3 *origin, int packed, signed char *index, int n, CutSide *sides)
{
    Vec3 buffer1[9], buffer2[9];
    Vec3 uEdge[2], vEdge[2];
    Vec3 plane;
    Vec3 *from = buffer1, *to = buffer2;
    Vec3 *corner = t->points;
    int count = 4;
    int numSides = 0;
    int i, j;
    float dist;

    if (n >= 3) {
        Vec3 a, b, c, d1, d2;
        float len;

        sub_12D80(&a.x, points, &origin->x, packed, index[0]);
        sub_12D80(&b.x, points, &origin->x, packed, index[1]);
        sub_12D80(&c.x, points, &origin->x, packed, index[2]);
        d2.x = c.x - b.x;
        d2.y = c.y - b.y;
        d2.z = c.z - b.z;
        d1.x = a.x - b.x;
        d1.y = a.y - b.y;
        d1.z = a.z - b.z;
        plane.x = (d1.z * d2.y) - (d1.y * d2.z);
        plane.y = (d1.x * d2.z) - (d1.z * d2.x);
        plane.z = (d1.y * d2.x) - (d1.x * d2.y);
        len = (plane.z * plane.z) + (plane.y * plane.y) + (plane.x * plane.x);
        if (len > 0.0000001f) {
            float scale = divSqrt(1.0f, len);
            plane.x = scale * plane.x;
            plane.y = scale * plane.y;
            plane.z = scale * plane.z;
        }
        dist = (plane.x * a.x) + (plane.y * a.y) + (plane.z * a.z);
    } else {
        Vec3 b;

        sub_12D80(&b.x, points, &origin->x, packed, index[0]);
        plane.x = normal->x;
        plane.y = normal->y;
        plane.z = normal->z;
        dist = vecDot(&b, &plane);
    }
    from[0].x = corner[0].x; from[0].y = corner[0].y; from[0].z = corner[0].z;
    from[1].x = corner[1].x; from[1].y = corner[1].y; from[1].z = corner[1].z;
    from[2].x = corner[2].x; from[2].y = corner[2].y; from[2].z = corner[2].z;
    from[3].x = corner[3].x; from[3].y = corner[3].y; from[3].z = corner[3].z;
    for (i = 0; i < n; i++) {
        int next = (i + 1) % n;
        int first = 1;
        int numOut;
        int inside, wasInside;
        Vec3 a, side, d;
        Vec3 *p, *last;
        float len;

        sub_12D80(&a.x, points, &origin->x, packed, index[i]);
        sub_12D80(&d.x, points, &origin->x, packed, index[next]);
        d.x -= a.x;
        d.y -= a.y;
        d.z -= a.z;
        side.x = (d.y * plane.z) - (d.z * plane.y);
        side.y = (d.z * plane.x) - (d.x * plane.z);
        side.z = (d.x * plane.y) - (d.y * plane.x);
        len = (side.z * side.z) + (side.y * side.y) + (side.x * side.x);
        if (len > 0.0000001f) {
            float scale = divSqrt(1.0f, len);
            side.x = scale * side.x;
            side.y = scale * side.y;
            side.z = scale * side.z;
        }
        numOut = 0;
        p = from;
        last = &from[count - 1];
        wasInside = isInside(last, &a, &side);
        for (j = 0; j < count; j++, p++) {
            inside = isInside(p, &a, &side);
            if (wasInside) {
                if (inside) {
                    Vec3 *o = &to[numOut];
                    NEXT_POINT()
                    o->x = p->x;
                    o->y = p->y;
                    o->z = p->z;
                } else {
                    Vec3 *cut = &to[numOut];

                    cutLine(cut, last, p, &a, &side);
                    NEXT_POINT()
                    ADD_SIDE()
                }
            } else if (inside) {
                Vec3 *cut = &to[numOut];
                Vec3 *o;
                NEXT_POINT()
                cutLine(cut, last, p, &a, &side);
                o = &to[numOut];
                NEXT_POINT()
                o->x = p->x;
                o->y = p->y;
                o->z = p->z;
                ADD_SIDE()
            }
            last = p;
            wasInside = inside;
        }
        count = numOut;
        from = from == buffer1 ? buffer2 : buffer1;
        to = to == buffer1 ? buffer2 : buffer1;
    }
    uEdge[0].x = corner[(u + 3) % 4].x; uEdge[0].y = corner[(u + 3) % 4].y; uEdge[0].z = corner[(u + 3) % 4].z;
    uEdge[1].x = corner[u].x; uEdge[1].y = corner[u].y; uEdge[1].z = corner[u].z;
    vEdge[0].x = corner[(v + 3) % 4].x; vEdge[0].y = corner[(v + 3) % 4].y; vEdge[0].z = corner[(v + 3) % 4].z;
    vEdge[1].x = corner[v].x; vEdge[1].y = corner[v].y; vEdge[1].z = corner[v].z;
    for (i = 0; i < count; i++) {
        Vec3 *p;
        float d, f;

        if (i & 1)
            p = &from[i / 2 + 1];
        else
            p = &from[(count - i / 2) % count];
        d = (p->x * plane.x) + (p->y * plane.y) + (p->z * plane.z) - dist;
        p->x -= d * plane.x;
        p->y -= d * plane.y;
        p->z -= d * plane.z;
        if (packed) {
            corner[i].x = p->x - origin->x;
            corner[i].y = p->y - origin->y;
            corner[i].z = p->z - origin->z;
        } else {
            corner[i].x = p->x;
            corner[i].y = p->y;
            corner[i].z = p->z;
        }
        sub_49370(p, &uEdge[0], &uEdge[1], 0, &f);
        t->uv[i][0] = (int)(f * 16384.0f);
        sub_49370(p, &vEdge[0], &vEdge[1], 0, &f);
        t->uv[i][1] = (int)(f * 16384.0f);
    }
    t->numPoints = count;
    if (sides && numSides < 8)
        sides[numSides][0] = -1;
    return t->numPoints >= 3;
}

/* put a mark into the list of a room; the oldest ones of its group begin to fade */
static void sub_114030(int room, Tracked *t)
{
    Tracked **head = &dword_73C350[t->list][room];

    if (*head) {
        Tracked *p = *head;

        while (p->next)
            p = p->next;
        p->next = t;
        t->prev = p;
    } else {
        *head = t;
    }
    t->room = room;
    switch (t->unk90) {
    case 1:
        dword_73D960->t.unkA4 = 0.0f;
        break;
    default: {
        int group = room / 16;
        Tracked *p = &g_tracked[dword_73D954 * group];
        int i;

        for (i = 0; i < dword_73D954; i++) {
            if (p->unkB4 == 0.0f) {
                int age = (dword_73D954 - dword_73D910[group] + i) % dword_73D954;

                p->unkA4 = age <= 10 ? age * 0.1f : 1.0f;
                p++;
            }
        }
        break;
    }
    }
    if (t->unkB4 > 0.0f || (t->flags & 6)) {
        t->next2 = dword_73C34C;
        if (dword_73C34C)
            dword_73C34C->prev2 = t;
        dword_73C34C = t;
    }
}

static __inline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = (a->x + b->x);
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

/* make a mark on one face; u and v say which way round the picture is */
static Tracked *sub_114290(TrackedRef *m, int u, int v, Prop *owner, int matrix, int room, Vec3 *pos, Vec3 *normal,
    void *points, Vec3 *origin, int packed, signed char *index, int n, CutSide *sides, RayHit *hits)
{
    Tracked *t;
    Vec3 right, up, axis;
    Mtx turn;
    float len, size;

    switch (m->unk00) {
    case 1:
        t = &dword_73D960[dword_73D90C].t;
        break;
    default:
        t = &g_tracked[dword_73D954 * (room / 16) + dword_73D910[room / 16]];
        break;
    }
    sub_1123C0(t);
    size = m->size;
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    if (owner) {
        t->owner = owner;
        t->matrix = matrix;
        t->part = m->hit.part;
    } else {
        t->owner = 0;
        t->matrix = -1;
        t->part = 0;
    }
    t->unk90 = m->unk00;
    t->list = m->unk02;
    t->flags = m->flags;
    t->unk96 = m->texture;
    t->filter = m->unk0C;
    t->unkB4 = m->unk18;
    t->colour = m->colour & 0xFFFFFF;
    t->room = room;
    t->unkA0 = ((unsigned int)m->colour >> 24) * (1.0f / 127.0f);
    t->unkA4 = 1.0f;
    t->unkB0 = 0.0f;
    if (absf(normal->y) > 0.70710677f) {
        axis.x = 1.0f;
        axis.y = 0.0f;
    }
    right.x = (normal->y * axis.z) - (axis.y * normal->z);
    right.y = (axis.x * normal->z) - (normal->x * axis.z);
    right.z = (axis.y * normal->x) - (normal->y * axis.x);
    len = (right.z * right.z) + (right.y * right.y) + (right.x * right.x);
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        right.x = scale * right.x;
        right.y = scale * right.y;
        right.z = scale * right.z;
    }
    up.x = (normal->y * right.z) - (right.y * normal->z);
    up.y = (right.x * normal->z) - (right.z * normal->x);
    up.z = (right.y * normal->x) - (normal->y * right.x);
    len = (up.z * up.z) + (up.y * up.y) + (up.x * up.x);
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        up.x = scale * up.x;
        up.y = scale * up.y;
        up.z = scale * up.z;
    }
    right.x *= size;
    right.y *= size;
    right.z *= size;
    up.x *= size;
    up.y *= size;
    up.z *= size;
    matFromAxisAngle(&turn.m[0][0], &normal->x, m->angle * 0.017453292f);
    matTransformPoint(&turn, &right);
    matTransformPoint(&turn, &up);
    t->numPoints = 4;
    vecAdd(&t->points[0], pos, &right);
    t->uv[0][0] = (int)((u == 0 || u == 1 ? 0.0f : 1.0f) * 16384.0f);
    t->uv[0][1] = (int)((v == 0 || v == 1 ? 0.0f : 1.0f) * 16384.0f);
    vecAdd(&t->points[1], pos, &up);
    t->uv[1][0] = (int)((u == 1 || u == 2 ? 0.0f : 1.0f) * 16384.0f);
    t->uv[1][1] = (int)((v == 1 || v == 2 ? 0.0f : 1.0f) * 16384.0f);
    t->points[2].x = pos->x - right.x;
    t->points[2].y = pos->y - right.y;
    t->points[2].z = pos->z - right.z;
    t->uv[2][0] = (int)((u == 2 || u == 3 ? 0.0f : 1.0f) * 16384.0f);
    t->uv[2][1] = (int)((v == 2 || v == 3 ? 0.0f : 1.0f) * 16384.0f);
    t->points[3].x = pos->x - up.x;
    t->points[3].y = pos->y - up.y;
    t->points[3].z = pos->z - up.z;
    t->uv[3][0] = (int)((u == 0 || u == 3 ? 0.0f : 1.0f) * 16384.0f);
    t->uv[3][1] = (int)((v == 0 || v == 3 ? 0.0f : 1.0f) * 16384.0f);
    if (hits) {
        hits[0].obj = 0;
        hits[1].obj = 0;
        hits[2].obj = 0;
        hits[3].obj = 0;
    }
    if (sub_1134D0(normal, t, u, v, points, origin, packed, index, n, sides)) {
        switch (t->unk90) {
        case 1:
            dword_73D90C = 0;
            break;
        default: {
            int group = t->room / 16;

            dword_73D910[group] = (dword_73D910[group] + 1) % dword_73D954;
            break;
        }
        }
        sub_114030(t->room, t);
        return t;
    }
    t->unk96 = -1;
    return 0;
}

/* the colour of a mark for the other setting of the game */
static __inline unsigned int markColour(int type)
{
    return dword_4DEB28[type].colour2;
}

/* picture, size and colour of a mark.
   Shown: at three places the generator goes on and its number is not used (0x1148EC, 0x114966, 0x1149FE). In all five groups of dword_4E6160 that are chosen by chance the last entry
   is never chosen (3, 7, 12, 14, 18): the count is one too small. The picture of entry 14 is shown all the same, by the like entry 15. No list gives the ends of the groups,
   they are concluded from the entries that no code names. A mistake or a macro that leaves out its last number: guess.
   Hypothesis: first + localRand() % (last - first), handed the last entry of each group, gives all five counts, % 1 among them. No such macro is shown elsewhere in the game.
   NONMATCHING: 7 of 114 instructions where the bytes of colour2 are turned round. It matches when markColour returns int and only the two middle
   bytes in SWAP_BYTES are made unsigned; refused, the original shows no sign: the same copy from the register (0x1148C9) stands in
   sub_363660 and sub_364810 with even signs, from SWAP_BYTES on an expression. Which expression could stand here is not known; one helper asked for either colour, at both places, does not give it. */
static void sub_114880(int type, float *size, int *colour, int kind, int *texture, int *a4, short *a5, float *a6)
{
    int n = -1;

    if ((dword_790954 & dword_790958 & sub_1CD040() & 0x20) && (dword_79094C != 101 || frontVars.kind == 5)) {
        *size = dword_4DEB28[type].size2;
        *colour = SWAP_BYTES(markColour(type));
        n = localRand() % 1 + 13;
    } else {
        *size = dword_4DEB28[type].size;
        *colour = SWAP_BYTES(dword_4DEB28[type].colour);
        switch (dword_4DEB28[type].unk18) {
        case 1:
            switch (kind) {
            case 0: n = 0; break;
            case 1: n = 1; break;
            case 2: n = localRand() % 1 + 2; break;
            case 3: n = 4; break;
            case 4: n = 15; break;
            }
            break;
        case 2: n = localRand() % 2 + 16; break;
        case 3: n = localRand() % 2 + 5; break;
        case 4:
            n = localRand() % 1 + 13;
            *colour = 0x4F0C2F0C;
            break;
        }
    }
    if (n != -1) {
        *texture = texGetId(dword_4E6160[n].texture);
        *size *= dword_4E6160[n].size;
        if (a4)
            *a4 = dword_4E6160[n].unk08;
        if (a5)
            *a5 = dword_4E6160[n].unk0C;
        if (a6)
            *(int *)a6 = dword_4E6160[n].unk10;
    }
}

/* a mark where something hit a prop */
void sub_114A40(int type, int kind, int a3, Prop *prop, Vec3 *pos, Vec3 *normal)
{
    if (sub_112630(prop)) {
        TrackedRef *m;
        int flag;

        if ((dword_73D94C + 1) % 15 == dword_73D948)
            dword_73D948 = (dword_73D948 + 1) % 15;
        m = &unk_73BD70[dword_73D94C];
        flag = dword_4DEB28[type].unk18 == 1;
        m->flags = 0;
        m->unk00 = 0;
        sub_114880(type, &m->size, &m->colour, kind, &m->texture, &m->unk20, &m->unk0C, &m->unk18);
        sub_112690(m, prop, pos, normal, flag);
    }
}

#define SAME_HIT(a, b) ((a).obj == (b).obj && (a).part == (b).part && (a).unk08 == (b).unk08 && (a).unk0C == (b).unk0C && (a).unk10 == (b).unk10)

#define PROBE(dx, dy, dz) \
    dir.x = dx; dir.y = dy; dir.z = dz; \
    prop = sub_88C60(room, pos, &dir, 0, &hitPos, &hitNormal, 0, 0x2010078, 0, 0); \
    if (prop) { \
        int i, known = 0; \
        rayHitGet(&hits[count]); \
        for (i = 0; i < count; i++) \
            if (SAME_HIT(hits[count], hits[i])) { \
                known = 1; \
                break; \
            } \
        if (!known) { \
            count++; \
            sub_114A40(type, kind, room, prop, &hitPos, &hitNormal); \
        } \
    }

/* marks where something went off: on what it hit, or on every surface near it */
void sub_114AF0(int type, int kind, int room, Prop *target, Vec3 *pos, Vec3 *normal)
{
    if (dword_4DEB28[type].unk18) {
        if (sub_DC250(type)) {
            RayHit hits[6];
            Vec3 hitPos, hitNormal, dir;
            Prop *prop;
            int count = 0;

            if (target) {
                pos->x += normal->x * 0.01f;
                pos->y += normal->y * 0.01f;
                pos->z += normal->z * 0.01f;
            }
            PROBE(0.5f, 0.0f, 0.0f)
            PROBE(-0.5f, 0.0f, 0.0f)
            PROBE(0.0f, 0.5f, 0.0f)
            PROBE(0.0f, -0.5f, 0.0f)
            PROBE(0.0f, 0.0f, 0.5f)
            PROBE(0.0f, 0.0f, -0.5f)
        } else {
            sub_114A40(type, kind, room, target, pos, normal);
        }
    }
}

/* the list of marks that a prop's belong to: that of its room, or the one for props in no single room */
static __inline int markRoom(Prop *prop)
{
    int room = prop->roomNum;

    if (room == 213 || prop->numRooms > 1)
        return dword_73D95C;
    return room;
}

/* turn a picture by chance, and mirror it */
static __inline void randomTurn(int *u, int *v)
{
    *u = localRand() & 3;
    if (*u == 0 || *u == 2)
        *v = (localRand() & 1) * 2 + 1;
    else
        *v = (localRand() & 1) * 2;
}

/* a mark on a pane of glass, whose corners are given in the world. It matches only while this file sees the body of sub_12D80 (vertexread.h): then the compiler knows that
   the address of points does not get out. Of the entries 8 to 12 the last is never chosen, see sub_114880; & 3 may also have been written so on purpose */
Tracked *sub_115070(int kind, Prop *prop, int matrix, Vec3 *pos, Vec3 *normal, PaneVertex *corners, int numCorners)
{
    int room = markRoom(prop);
    int n, u, v, i, texture;
    Tracked *t;

    n = (localRand() & 3) + 8;
    texture = texGetId(dword_4E6160[n].texture);
    randomTurn(&u, &v);
    {
        signed char index[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
        Vec4 points[12];
        Vec3 p;
        TrackedRef m;
        float size = dword_4E6160[n].size;
        int colour = 0x7FFFFFFF;
        float angle = (float)(localRand() % 360);

        if (numCorners > 12)
            numCorners = 12;
        for (i = 0; i < numCorners; i++) {
            RoomModel *model = prop->obj->model;

            points[i].x = corners[i].pos.x - MODEL_ORIGIN(model)->x;
            points[i].y = corners[i].pos.y - MODEL_ORIGIN(model)->y;
            points[i].z = corners[i].pos.z - MODEL_ORIGIN(model)->z;
        }
        p.x = pos->x - MODEL_ORIGIN(prop->obj->model)->x;
        p.y = pos->y - MODEL_ORIGIN(prop->obj->model)->y;
        p.z = pos->z - MODEL_ORIGIN(prop->obj->model)->z;
        if ((dword_790954 & dword_790958 & sub_1CD040() & 0x20) && (dword_79094C != 101 || frontVars.kind == 5))
            sub_114880(kind, &size, &colour, 0, &texture, 0, 0, 0);
        m.unk00 = 0;
        m.unk02 = 1;
        m.flags = 0;
        m.texture = texture;
        m.unk0C = 1;
        m.angle = angle;
        m.size = size;
        m.colour = colour;
        m.unk18 = 0.0f;
        m.hit.part = 0;
        t = sub_114290(&m, u, v, prop, matrix, room, &p, normal, points, 0, 0, index, numCorners, 0, 0);
    }
    if (t && t->owner) {
        Mtx world, inverse;
        float *mtx;

        sub_A14B0(&world, t->owner, 1, 0);
        if (t->matrix >= 0 && (mtx = t->owner->obj->mtx) != 0) {
            Mtx both;

            matMul(&both, mtx + t->matrix * 16, &world);
            sub_1530E0(&inverse, &both);
        } else {
            sub_1530E0(&inverse, &world);
        }
        for (i = 0; i < t->numPoints; i++)
            matTransformPoint(&inverse, &t->points[i]);
    }
    return t;
}

static __inline int numWaiting(void)
{
    int count = 0;
    int i = dword_73D948;

    do {
        i++;
        if (i >= 15)
            i -= 15;
        count++;
    } while (i != dword_73D94C);
    return count;
}

/* each tick: fade the marks, and make those that wait, all of them when there are more than 7 */
void sub_1154E0(void)
{
    Tracked *t, *next;
    int one = 1;

    for (t = dword_73C34C; t; t = next) {
        next = t->next2;
        t->unkB0 += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (t->flags & 4) {
            float delay, fade;

            sub_B3560(t->owner, &delay, &fade);
            if (t->unkB0 > delay) {
                if (t->unkB0 > delay + fade) {
                    t->unk96 = -1;
                    sub_1123C0(t);
                } else {
                    t->unkA4 = 1.0f - (t->unkB0 - delay) / fade;
                }
            }
        } else if (t->unkB4 > 0.0f) {
            if (t->unkB0 > t->unkB4) {
                t->unk96 = -1;
                sub_1123C0(t);
            } else {
                t->unkA4 = 1.0f - t->unkB0 / t->unkB4;
            }
        }
    }
    sub_113340();
    if (dword_73D960->t.unk96 >= 0) {
        dword_73D960->t.unkA0 -= dword_4E794C / (dword_4E8CEC * 15);
        if (dword_73D960->t.unkA0 <= 0.0f) {
            dword_73D960->t.unk96 = -1;
            sub_1123C0(&dword_73D960->t);
        }
    }
    if (dword_73D948 != dword_73D94C) {
        if (numWaiting() > 7)
            one = 0;
        do {
            TrackedRef *m = &unk_73BD70[dword_73D948];
            int *obj = m->hit.obj;
            int part = m->hit.part;
            int face = m->hit.unk10;

            dword_73D948 = (dword_73D948 + 1) % 15;
            if (obj) {
                RayHit hits[4];
                CutSide sides[8];
                MarkPlace places[12];
                int i = 0;
                int count, u, v;

                if (m->unk20) {
                    randomTurn(&u, &v);
                } else if (m->unk24[1]) {
                    v = 1;
                    u = 2;
                } else {
                    v = 1;
                    u = 0;
                }
                places[0].hit.obj = obj;
                m->hit.obj = 0;
                places[0].hit.part = part;
                places[0].hit.unk10 = face;
                places[0].pos.x = m->pos.x;
                places[0].pos.y = m->pos.y;
                places[0].pos.z = m->pos.z;
                places[0].normal.x = m->normal.x;
                places[0].normal.y = m->normal.y;
                places[0].normal.z = m->normal.z;
                count = 1;
                for (; i < count; i++) {
                    MarkPlace *place = &places[i];
                    ObjInst *obj = HIT_OBJ(place->hit);
                    Prop *prop = obj->prop;
                    int room = markRoom(prop);
                    int partNum, list;
                    Strip *strip;
                    int *vertices;
                    RoomModel *model;
                    RoomMesh *part;
                    Face *face;
                    void *points;

                    model = (RoomModel *)obj->model;
                    partNum = place->hit.part;
                    part = (RoomMesh *)model + (partNum - model->numParts);
                    face = &PART_FACES(part)->faces[place->hit.unk10];
                    list = face->unk04 >> 6;
                    strip = &PART_STRIPS(part, list)[face->strip];
                    vertices = part->unk00[list];
                    if (MODEL_PACKED(model))
                        points = (char *)vertices[1] + strip->firstVertex * 8;
                    else
                        points = (char *)vertices[1] + strip->firstVertex * 16;
                    t = sub_114290(m, u, v, prop, obj->mtx && part->matrix >= 0 ? part->matrix : -1, room, &place->pos, &place->normal,
                        points, MODEL_ORIGIN(model), MODEL_PACKED(model), &PART_FACES(part)->corners[face->corners], face->numCorners, sides, hits);
                    if (t) {
                        int j, k;

                        if (m->unk00 == 1) {
                            ((TrackedBig *)t)->unkB8 = m->unk24[0];
                            ((TrackedBig *)t)->angle = m->angle;
                        }
                        for (j = 0; j < 4; j++)
                            if (hits[j].obj && count < 12)
                                sub_112A40(&place->pos, places, &count, HIT_OBJ(hits[j]), hits[j].part, hits[j].unk10, &place->normal);
                        for (j = 0; j < 8; j++) {
                            int corner = sides[j][0];
                            int nextCorner;
                            unsigned short *side;

                            if (corner < 0 || count >= 12)
                                break;
                            side = &PART_FACES(part)->sides[face->sides];
                            nextCorner = sides[j][1];
                            for (k = 0; k < face->numSides && count < 12; k++) {
                                int a = side[k] & 0xF;
                                int b = (a + 1) % face->numCorners;

                                if ((a == corner && b == nextCorner) || (a == nextCorner && b == corner))
                                    sub_112A40(&place->pos, places, &count, obj, partNum, side[k] >> 4, &place->normal);
                            }
                        }
                    }
                }
            }
        } while (!one && dword_73D948 != dword_73D94C);
    }
}

/* draw the marks that belong to no single room */
void sub_115A40(void)
{
    if (!(g_gameFlags & 0x20000000)) {
        if (dword_73C350[0][dword_73D95C]) {
            Mtx matrix;
            Tracked *t;
            float *last = 0;
            int blend;

            matPerspective(&matrix, ((float)dword_4E8CF4 / dword_4C045C) / ((float)dword_4E8CF0 / dword_4C0458) * dword_7E71C8->width / dword_7E71C8->height,
                dword_7B0CC0->fov * 0.017453292f, dword_4DCB08 * 1.005f, dword_4DCB0C * 1.005f);
            sub_1C5D0(&matrix);
            blend = sub_19650(11);
            for (t = dword_73C350[0][dword_73D95C]; t; t = t->next) {
                float *mtx;

                if (t->owner) {
                    if (!t->owner->obj->unk020[0])
                        continue;
                    mtx = (float *)t->owner->obj->unk020[0] + (t->matrix >= 0 ? t->matrix : 0) * 16;
                    if (last != mtx) {
                        sub_1C6F0((Mtx *)mtx);
                        last = mtx;
                    }
                    sub_19D70(t->filter);
                    sub_112C80(t);
                } else {
                    mtx = dword_7B0CC0->mtx208;
                    if (last != mtx) {
                        sub_1C6F0((Mtx *)mtx);
                        last = mtx;
                    }
                    sub_19D70(t->filter);
                    sub_112C80(t);
                }
            }
            sub_1C5D0((Mtx *)dword_7B0CC0->mtx204);
            sub_19650(blend);
        }
        sub_1133F0();
    }
}
