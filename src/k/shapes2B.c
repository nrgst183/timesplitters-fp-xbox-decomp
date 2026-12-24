/* 0x2BD480 - 0x2BD9F4, shapes made of triangles and the numbers of the logo */
#include "k.h"
#include "draw.h"
#include "text.h"
#include "texture.h"
#include "screen.h"
#include <math.h>


#include "title.h"
#include "drawcalls.h"

/* a corner of a sphere made by sub_2BD480, 24 bytes */
typedef struct SphereVertex { Vec3 pos; float u, v; int light; } SphereVertex;
typedef struct Sphere { int columns, rows; float radius; SphereVertex vertex[1][10]; } Sphere;
/* a sphere of radius around 0, with a light value that grows towards -x */
void sub_2BD480(int columns, int rows, float radius, Sphere *out)
{
    float scale;
    int i, j;
    out->radius = radius;
    out->columns = columns;
    out->rows = rows;
    scale = -1.0f / (radius * 1.5f);
    for (i = 0; i < rows; i++) {
        float a = i * (3.1415927f / (rows - 1));
        float row = (1.0f / rows) * i;
        for (j = 0; j < columns; j++) {
            SphereVertex *p = &out->vertex[j][i];
            float b = j * (6.2831855f / (columns - 1));
            float s = (float)sin(a);
            Vec3 v;
            v.z = (float)cos(b) * s * radius;
            v.y = (float)cos(a) * radius;
            v.x = (float)sin(b) * s * radius;
            p->pos.x = v.x;
            p->pos.y = v.y;
            p->pos.z = v.z;
            p->u = (1.0f / columns) * j;
            p->v = row;
            p->light = (unsigned int)(v.x * scale * 32.0f);
        }
    }
}

static __forceinline void putCorner(SphereVertex *p, Vec3 *pos, float size, float y, int colour)
{
    float x = p->pos.x * size + pos->x;
    float z = p->pos.z * size + pos->z;
    *g_vtxOut++ = x;
    *g_vtxOut++ = y;
    *g_vtxOut++ = z;
    *(int *)g_vtxOut++ = colour;
}

/* draw the part of a sphere above a height; cut: how much of it is left out from the top, 0 all to 1 nothing(?).
   It takes the two counts the other way round than sub_2BD480: no difference for the only one, 8 by 8 */
void sub_2BD620(int texture, int colour, Vec3 *pos, float size, float cut, Sphere *sphere)
{
    int i, j;
    float limit = sphere->radius * size - sphere->radius * size * cut * 2.0f + pos->y;
    for (i = 0; i < sphere->columns - 1; i++) {
        float y0 = sphere->vertex[0][i].pos.y * size + pos->y;
        if (y0 > limit) {
            float y1 = sphere->vertex[0][i + 1].pos.y * size + pos->y;
            if (limit > y1)
                y1 = limit;
            sub_1CD90(2, 0x82, 0, sphere->rows * 2, texture);
            for (j = 0; j < sphere->rows; j++) {
                putCorner(&sphere->vertex[j][i], pos, size, y0, colour);
                putCorner(&sphere->vertex[j][i + 1], pos, size, y1, colour);
            }
            sub_1D380();
        }
    }
}

/* four corners, each with a colour, into the push buffer */
void sub_2BD810(float x0, float y0, float z0, int c0, float x1, float y1, float z1, int c1,
                float x2, float y2, float z2, int c2, float x3, float y3, float z3, int c3)
{
    *g_vtxOut++ = x0;
    *g_vtxOut++ = y0;
    *g_vtxOut++ = z0;
    *(int *)g_vtxOut++ = c0;
    *g_vtxOut++ = x1;
    *g_vtxOut++ = y1;
    *g_vtxOut++ = z1;
    *(int *)g_vtxOut++ = c1;
    *g_vtxOut++ = x2;
    *g_vtxOut++ = y2;
    *g_vtxOut++ = z2;
    *(int *)g_vtxOut++ = c2;
    *g_vtxOut++ = x3;
    *g_vtxOut++ = y3;
    *g_vtxOut++ = z3;
    *(int *)g_vtxOut++ = c3;
}

/* the pictures depend on the language */
void sub_2BD970(Logo *p)
{
    p->pos.x = 0.0f;
    p->pos.y = -0.225f;
    p->pos.z = 1.5f;
    p->halfWidth = 1.58f;
    p->halfHeight = 0.711f;
    p->wipe = 0.0f;
    p->unk20 = 0.0f;
    if (g_language == 4) {
        p->texture = texGetId(4);
        p->texture2 = texGetId(8);
    } else {
        p->texture = texGetId(6);
        p->texture2 = texGetId(5);
    }
}

/* a macro: the original works out each value when it is written */
#define putPoint(x, y, z, colour, u, v) { \
        *g_vtxOut++ = (x); \
        *g_vtxOut++ = (y); \
        *g_vtxOut++ = (z); \
        *(int *)g_vtxOut++ = (colour); \
        *g_vtxOut++ = (u); \
        *g_vtxOut++ = (v); \
    }

/* the logo at a time in seconds: it fades in, one picture wipes over the other from 3.05 to 5.05, and it flies towards the viewer from 5.7. wide and deep: how it is turned */
void sub_2BDA00(Logo *p, float wide, float deep, float time)
{
    struct { float x, z; } half;
    float h = p->halfHeight;
    float size = p->halfWidth;
    float z = p->pos.z;
    float x = p->pos.x;
    float y = p->pos.y;
    half.x = size * wide;
    half.z = size * deep;
    if (time < 2.25f) {
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 127);
        if (time > 0.75f) {
            unsigned int alpha, colour;
            sub_1D0B0(145, 0, 4, p->texture2);
            alpha = ((time - 0.75f) * (2.0f / 3.0f)) * 127.0f;
            colour = (alpha << 24) | 0x7F7F7F;
            sub_2A5DF0(half.x, y + h, z - half.z, colour, 0.0f, 0.0f, half.x, y - h, z - half.z, colour, 0.0f, 1.0f,
                       half.x * p->wipe * 2.0f - half.x, y - h, half.z + z, colour, 1.0f - p->wipe, 1.0f, half.x * p->wipe * 2.0f - half.x, y + h, half.z + z, colour, 1.0f - p->wipe, 0.0f);
            sub_1D380();
        }
    } else {
        if (time > 3.05f && time < 5.05f)
            p->wipe = (time - 3.05f) * 0.55f;
        else if (time > 5.7f) {
            p->pos.x = (time - 5.7f) * -0.5f;
            p->pos.z = ((time - 5.7f) * -5.5f) + 1.5f;
        }
        sub_1D0B0(145, 0, 4, p->texture);
        sub_2A5DF0(x - half.x, y + h, z - half.z, 0x7F000000, 1.0f, 0.0f, x - half.x, y - h, z - half.z, 0x7F000000, 1.0f, 1.0f,
                   half.x + x, y - h, half.z + z, 0x7F000000, 0.0f, 1.0f, half.x + x, y + h, half.z + z, 0x7F000000, 0.0f, 0.0f);
        sub_1D380();
        sub_1D0B0(129, 0, 16, -1);
        sub_2BD810(x - half.x, y - h, z - half.z, 0x7F000000, x - half.x, y - h * 2.0f, z - half.z, 0x7F000000, half.x, y - h * 2.0f, half.z + z, 0x7F000000, half.x, y - h, half.z + z, 0x7F000000);
        sub_2BD810(x - half.x, y + h, z - half.z, 0x7F000000, x - half.x, h * 2.0f + y, z - half.z, 0x7F000000, half.x, h * 2.0f + y, half.z + z, 0x7F000000, half.x, y + h, half.z + z, 0x7F000000);
        sub_2BD810(x - half.x * 1.5f, h * 2.0f + y, z - half.z, 0x7F000000, x - half.x * 1.5f, y - h * 2.0f, z - half.z, 0x7F000000, x - half.x, y - h * 2.0f, half.z + z, 0x7F000000, x - half.x, h * 2.0f + y, half.z + z, 0x7F000000);
        sub_2BD810(half.x * 1.5f + x, h * 2.0f + y, z - half.z, 0x7F000000, half.x * 1.5f + x, y - h * 2.0f, z - half.z, 0x7F000000, half.x + x, y - h * 2.0f, half.z + z, 0x7F000000, half.x + x, h * 2.0f + y, half.z + z, 0x7F000000);
        sub_1D380();
        sub_1D0B0(145, 0, 4, p->texture2);
        sub_2A5DF0(half.x + x, y + h, z - half.z, 0x7F7F7F7F, 0.0f, 0.0f, half.x + x, y - h, z - half.z, 0x7F7F7F7F, 0.0f, 1.0f,
                   (half.x * p->wipe * 2.0f + (x - half.x)), y - h, half.z + z, 0x7F7F7F7F, 1.0f - p->wipe, 1.0f, (half.x * p->wipe * 2.0f + (x - half.x)), y + h, half.z + z, 0x7F7F7F7F, 1.0f - p->wipe, 0.0f);
        sub_1D380();
        sub_1CD90(2, 145, 0, 6, p->texture2);
        putPoint((p->wipe + 0.1f) * half.x * 2.0f + (x - half.x), y + h, z - half.z, 0x7F7F7F7F, 1.0f - (p->wipe + 0.1f), 0.0f);
        putPoint((p->wipe + 0.1f) * half.x * 2.0f + (x - half.x), y - h, z - half.z, 0x7F7F7F7F, 1.0f - (p->wipe + 0.1f), 1.0f);
        putPoint(half.x * p->wipe * 2.0f + (x - half.x), y + h, z - half.z, 0x7F6E505A, 1.0f - p->wipe, 0.0f);
        putPoint(half.x * p->wipe * 2.0f - half.x, y - h, z - half.z, 0x7F6E505A, 1.0f - p->wipe, 1.0f);
        putPoint((p->wipe - 0.1f) * half.x * 2.0f + (x - half.x), y + h, z - half.z, 0x006E505A, 1.0f - (p->wipe - 0.1f), 0.0f);
        putPoint((p->wipe - 0.1f) * half.x * 2.0f + (x - half.x), y - h, z - half.z, 0x006E505A, 1.0f - (p->wipe - 0.1f), 1.0f);
        sub_1D380();
    }
}
