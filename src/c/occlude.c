/* what is hidden behind the large polygons of a level; 0x8BDD0 - 0x8C690. In a file of its own: 0x87F80 (rooms.c) matches only when it
   does not see that sub_8C620 changes nothing. */
#include "rooms.h"
#include "actors.h"
#include "cpu.h"
#include "maths.h"

/* a large polygon of the level; as long as its corners */
typedef struct OccluderDef {
    Vec4  plane;                /* 0x00 */
    short numEdges;             /* 0x10 */
    unsigned char flags;        /* 0x12 1: in use by a view */
    Vec3  corners[1];           /* 0x14 */
} OccluderDef;
/* what hides things behind it: one of them with the planes of its edges, 136 bytes, ten for each view */
typedef struct Occluder {
    OccluderDef *def;           /* 0x00 */
    float size;                 /* 0x04 how much of the view it covers (guess), sub_8C300 */
    Vec4  plane[8];             /* 0x08 the first ones; the number is what fits */
} Occluder;
ASSERT_SIZE(Occluder, 136);
extern Occluder dword_708928[6][10];
extern int dword_70A908[6];      /* how many by view */
extern struct OccluderDef **dword_708794;       /* those of the level, from 1 */
extern int dword_7B9758;

/* do all points lie behind it? */
static int sub_8BDD0(Vec3 *points, int count, Occluder *o)
{
    int planes = o->def->numEdges + 1, i, k;

    for (i = 0; i < count; points++, i++) {
        for (k = 0; k < planes; k++)
            if (o->plane[k].z * points->z + o->plane[k].x * points->x + o->plane[k].y * points->y + o->plane[k].w < 0.0f)
                return 0;
    }
    return 1;
}

/* a value without its sign, by its bits */
static __inline float absBits(float value) { unsigned int bits = *(unsigned int *)&value & 0x7FFFFFFF; return *(float *)&bits; }

/* keeps an occluder for the view, in place of the smallest one when there are ten */
static void sub_8BE50(OccluderDef *def, float size)
{
    if (dword_70A908[dword_7B0CC0->num] < 10) {
        def->flags |= 1;
        dword_708928[dword_7B0CC0->num][dword_70A908[dword_7B0CC0->num]].def = def;
        dword_708928[dword_7B0CC0->num][dword_70A908[dword_7B0CC0->num]].size = size;
        dword_70A908[dword_7B0CC0->num]++;
    } else {
        int   least = 0, i;
        float smallest = dword_708928[dword_7B0CC0->num][0].size;

        for (i = 1; i < 10; i++)
            if (smallest > dword_708928[dword_7B0CC0->num][i].size) {
                smallest = dword_708928[dword_7B0CC0->num][i].size;
                least = i;
            }
        if (size > smallest) {
            def->flags |= 1;
            dword_708928[dword_7B0CC0->num][least].def->flags &= ~1;
            dword_708928[dword_7B0CC0->num][least].def = def;
            dword_708928[dword_7B0CC0->num][least].size = size;
        }
    }
}

static __inline int boxBehind(Vec4 *plane, Vec3 *least, Vec3 *most)
{
    int k;
    for (k = 0; k < 5; plane++, k++) {
        float x = plane->x < 0.0f ? most->x : least->x;
        float y = plane->y < 0.0f ? most->y : least->y;
        float z = plane->z < 0.0f ? most->z : least->z;
        if (plane->x * x + plane->z * z + y * plane->y + plane->w < 0.0f)
            return 0;
    }
    return 1;
}

/* is a box hidden? -1: it is */
int sub_8C020(Vec3 *least, Vec3 *most)
{
    int n = dword_70A908[dword_7B0CC0->num], i;

    for (i = 0; i < n; i++)
        if (boxBehind(dword_708928[dword_7B0CC0->num][i].plane, least, most))
            return -1;
    return 1;
}

/* the planes of an occluder: its own, turned towards the eye, and one through the eye and each edge */
static void sub_8C0F0(Occluder *o, Vec3 *eye)
{
    OccluderDef *def = o->def;
    int   n = def->numEdges, i;
    Vec4 *out = o->plane;
    Vec3 *last = &def->corners[n - 1];
    float side = ((def->plane.x * eye->x) + (def->plane.z * eye->z)) + (def->plane.y * eye->y) + def->plane.w;
    float sign = side > 0.0f ? -1.0f : 1.0f;

    out->x = def->plane.x * sign;
    out->y = def->plane.y * sign;
    out->z = def->plane.z * sign;
    out->w = def->plane.w * sign;
    out++;
    for (i = 0; i < n; i++) {
        Vec3 *corner = &def->corners[i];
        Vec3  edge, away;
        float sq;

        away.x = last->x - eye->x;
        away.y = last->y - eye->y;
        away.z = last->z - eye->z;
        edge.x = corner->x - last->x;
        edge.y = corner->y - last->y;
        edge.z = corner->z - last->z;
        out->x = edge.z * away.y - edge.y * away.z;
        out->y = edge.x * away.z - edge.z * away.x;
        out->z = edge.y * away.x - edge.x * away.y;
        sq = out->z * out->z + out->y * out->y + out->x * out->x;
        if (sq > 0.0000001f) {
            float inv = divSqrt(1.0f, sq);
            out->x *= inv;
            out->y = inv * out->y;
            out->z *= inv;
        }
        out->w = 0.0f - (((eye->y * out->y) + (out->x * eye->x)) + (out->z * eye->z));
        out->x *= sign;
        out->y = sign * out->y;
        out->z *= sign;
        out->w *= sign;
        last = corner;
        out++;
    }
}

/* chooses the occluders of the view: those with a corner in front of the eye that cover most */
/* NONMATCHING: 18 instructions: ebx and ebp exchanged, and the size of an occluder is stored and pushed through ecx in the original. Jumps and sums are the same.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (21, 17 and 22 runs the same, none different, 82 to 100% executed) */
static void sub_8C300(void)
{
    Vec3 dir;
    int  i, n = dword_7B9758;
    float sq;

    dir.x = dword_7B0CC0->unk334.x;     /* by its parts: from a copy of the whole vector the compiler adds the squares below in another order */
    dir.y = dword_7B0CC0->unk334.y;
    dir.z = dword_7B0CC0->unk334.z;
    sq = dir.z * dir.z + dir.y * dir.y + dir.x * dir.x;
    if (sq > 0.0000001f) {
        float inv = divSqrt(1.0f, sq);
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
    }
    dword_70A908[dword_7B0CC0->num] = 0;
    for (i = 1; i <= n && dword_70A908[dword_7B0CC0->num] < 10; i++) {
        OccluderDef *def = dword_708794[i];
        float facing = def->plane.z * dir.z + def->plane.y * dir.y + def->plane.x * dir.x;

        if (!(0.01f > absBits(facing))) {
            int   count, k, sides;
            float w = 0.0f - ((dword_7B0CC0->unk27C.x * dir.x + dword_7B0CC0->unk27C.z * dir.z) + dword_7B0CC0->unk27C.y * dir.y);
            Vec3  sum = { 0.0f, 0.0f, 0.0f };

            sides = 0;
            count = def->numEdges;
            for (k = 0; k < def->numEdges; k++) {
                sum.x += def->corners[k].x;
                sum.y += def->corners[k].y;
                sum.z += def->corners[k].z;
                if ((def->corners[k].z * dir.z + dir.y * def->corners[k].y) + dir.x * def->corners[k].x + w < 0.0f)
                    sides |= 1;
                else
                    sides |= 2;
            }
            if (sides != 1) {
                float part = 1.0f / count, size;
                Vec3  to;

                to.x = part * sum.x;
                to.y = part * sum.y;
                to.z = part * sum.z;
                to.x -= dword_7B0CC0->unk27C.x;
                to.y -= dword_7B0CC0->unk27C.y;
                to.z -= dword_7B0CC0->unk27C.z;
                size = absBits(facing);
                size /= (to.z * to.z + to.y * to.y + to.x * to.x);
                sub_8BE50(def, size);
                continue;
            }
        }
        def->flags &= ~1;
    }
}

void sub_8C5C0(void)
{
    int i, n;

    sub_8C300();
    n = dword_70A908[dword_7B0CC0->num];
    for (i = 0; i < n; i++)
        sub_8C0F0(&dword_708928[dword_7B0CC0->num][i], &dword_7B0CC0->unk27C);
}

/* is a portal hidden? -1: it is */
int sub_8C620(Portal *portal, int unused, int unused2)
{
    int view = dword_7B0CC0->num, i;
    int n = dword_70A908[view];
    Vec3 *corners = portal->corners;
    int count = portal->numCorners;

    for (i = 0; i < n; i++)
        if (sub_8BDD0(corners, count, &dword_708928[view][i]))
            return -1;
    return 1;
}
