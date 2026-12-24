/* bands and panels that turn in the title sequence */
#include <math.h>
#include "menu.h"
#include "draw.h"
#include "maths.h"
#include "system.h"
#include "spinner.h"

#define DEG 0.017453292f

void debugNull();

static __forceinline void putPlace(float x, float y, float z)
{
    *g_vtxOut++ = x;
    *g_vtxOut++ = y;
    *g_vtxOut++ = z;
}

static __forceinline void putCoord(float u, float v)
{
    *g_vtxOut++ = u;
    *g_vtxOut++ = v;
}

#define PUT_POINT(p, colour) \
    putPlace(p->x + offset[0], p->y + offset[1], p->z + offset[2]); \
    *(unsigned int *)g_vtxOut++ = colour; \
    putCoord(p->u, p->v)

/* a texture coordinate outside 0 to 1, for a picture that is turned round at each repeat */
#define MIRROR(x) \
    if (x > 1.0f) { \
        int whole = (int)x; \
        if (whole % 2 > 0) \
            x = 1.0f - (x - (float)whole); \
        else \
            x = x - (float)whole; \
    } else if (x < 0.0f) { \
        int whole = (int)x; \
        if (whole % 2 < 0) \
            x = 1.0f - (x - (float)whole); \
        else \
            x = 0.0f - (x - (float)whole); \
    }

/* makes the points of a band; the picture goes round it, in one half with u0 and in the other with u1 */
void sub_2DA830(SpinBand *band, float radius, int numRows, int numColumns, float bottom, float height, float scale, int texture,
                float v0, float v1, float u0, float u1, int turned, int mirror, unsigned int colour)
{
    int i, j;

    band->radius = radius;
    band->height = height;
    band->bottom = bottom;
    band->speed = 0.35f;
    band->angle = 0.0f;
    band->texture = texture;
    band->colour = colour;
    band->numRows = numRows;
    band->numColumns = numColumns;
    band->rows = memAlloc(numRows * sizeof(SpinPoint *), 1);
    for (i = 0; i < numRows; i++)
        band->rows[i] = memAlloc(numColumns * sizeof(SpinPoint), 1);
    for (i = 0; i < numRows; i++) {
        float v = (float)i * ((1.0f / (float)(numRows - 1)) * v1) + v0;
        float y = ((1.0f / (float)(numRows - 1)) * height) * (float)i + bottom;

        for (j = 0; j < numColumns; j++) {
            float angle = (float)j * (6.2831855f / (float)(numColumns - 1));
            SpinPoint *p = &band->rows[i][j];
            Vec3  at;
            float t;

            at.z = (float)(cos(angle) * radius * scale);
            at.x = (float)(sin(angle) * radius * scale);
            at.y = y;

            if (j < ((numColumns - 1) / 2))
                t = ((1.0f / (float)((numColumns - 1) / 2)) * u0) * (float)j;
            else
                t = ((1.0f / (float)((numColumns - 1) / 2)) * u1) * (float)(j - ((numColumns - 1) / 2)) + u0;
            p->x = at.x;
            p->y = at.y;
            p->z = at.z;
            if (mirror == 1) {
                MIRROR(t);
                MIRROR(v);
            }
            if (turned == 0) {
                p->u = t;
                p->v = v;
            } else {
                p->u = v;
                p->v = t;
            }
        }
    }
}

void sub_2DAB30(SpinBand *band, float dt)
{
    band->angle += band->speed * dt;
    if (band->angle > 360.0f)
        band->angle -= 360.0f;
    else if (band->angle < -360.0f)
        band->angle += 360.0f;
}

void sub_2DAB80(SpinBand *band, float *view, float *offset)
{
    unsigned int colour = band->colour;
    float *m = sub_151640();
    SpinPoint *a, *b;
    int   i, j;

    sub_153440(m, band->angle * DEG);
    matMul(m, m, view);
    debugNull(1);
    sub_1C6F0((Mtx *)m);
    for (i = 0; i < band->numRows - 1; i++) {
        a = band->rows[i];
        b = band->rows[i + 1];
        sub_1CD90(2, 0x92, 0, band->numColumns * 2, band->texture);
        for (j = 0; j < band->numColumns; j++) {
            PUT_POINT(a, colour);
            PUT_POINT(b, colour);
            a++;
            b++;
        }
        sub_1D380();
    }
}

/* makes the points of a panel */
/* NONMATCHING: the angle stays on the x87 stack for sine and cosine (ours loads it again), two parameter slots used for temporary values are
   exchanged, one store of a texture stands earlier; same constants, calls and stores. Differential test: INCOMPLETE (instruction limit, 98% reached, none different), seeds 1, 77, 5303 */
void sub_2DAD90(SpinPanel *panel, float radius, int numColumns, int numRows, float bottom, float height, float left, float width,
                float u0, float u1, float v0, float v1, float speed, SpinPictures *pictures)
{
    int i, j;

    panel->radius = radius;
    panel->height = height;
    panel->bottom = bottom;
    panel->width = width;
    panel->left = left;
    panel->seen = 0;
    panel->speed = speed;
    panel->angle = ((float)syncRand() * 2.3283064e-10f) * 360.0f;
    panel->texture[0] = pictures->first;
    panel->texture[1] = pictures->second;
    panel->shown = 0;
    panel->numColumns = numColumns;
    panel->numRows = numRows;
    panel->rows = memAlloc(numRows * sizeof(SpinPoint *), 1);
    for (i = 0; i < numRows; i++)
        panel->rows[i] = memAlloc(numColumns * sizeof(SpinPoint), 1);
    for (i = 0; i < numRows; i++) {
        float v = (float)i * ((1.0f / (float)(numRows - 1)) * v1) + v0;
        float y = ((1.0f / (float)(numRows - 1)) * height) * (float)i + bottom;

        for (j = 0; j < numColumns; j++) {
            float angle = (float)j * (width * DEG / (float)(numColumns - 1)) + left * DEG;
            SpinPoint *p = &panel->rows[i][j];

            p->x = (float)(sin(angle) * radius);
            p->y = y;
            p->z = (float)(cos(angle) * radius);
            p->u = (u1 / (float)(numColumns - 1)) * (float)j + u0;
            p->v = v;
        }
    }
}

void sub_2DAF90(SpinPanel *panel, float dt)
{
    float step = panel->speed * dt;

    panel->angle += step;
    if (panel->angle > 0.0f)
        panel->seen = 1;
    if (panel->angle > 180.0f) {
        if (step + 180.0f >= panel->angle) {
            if (panel->seen == 1) {
                panel->shown++;
                if (panel->shown >= 2)
                    panel->shown = 0;
            }
        } else if (panel->angle >= 360.0f) {
            panel->angle -= 360.0f;
        }
    }
}

void sub_2DB010(SpinPanel *panel, float *view, float turn, float unused, float *offset)
{
    float angle = turn * panel->angle * DEG;
    float *m = sub_151640();
    SpinPoint *a, *b;
    int   i, j;

    sub_153440(m, angle);
    matMul(m, m, view);
    sub_1C6F0((Mtx *)m);
    for (i = 0; i < panel->numRows - 1; i++) {
        a = panel->rows[i];
        b = panel->rows[i + 1];
        sub_1CD90(2, 0x91, 0, panel->numColumns * 2, panel->texture[panel->shown]);
        for (j = 0; j < panel->numColumns; j++) {
            PUT_POINT(a, 0x5A7F7F7F);
            PUT_POINT(b, 0x5A7F7F7F);
            a++;
            b++;
        }
        sub_1D380();
    }
}
