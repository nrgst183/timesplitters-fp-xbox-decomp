/* 0x2BACD0 - 0x2BD47A, rings and spheres for one of the screens(?). C++: sinf, cosf and counters declared in the loops */
extern "C" {
#include "k.h"
#include "rings.h"
#include "maths.h"
#include "draw.h"
#include "texture.h"
#include "system.h"
}
#include <math.h>

extern "C" {


/* two sets of rings of a sphere */
void sub_2BACD0(int size)
{
    float s, y;
    int j;
    Vec3 *v;
    float r = size * 0.4f;
    float half;
    v = dword_78AEF0->shapes[0];
    half = r * 0.5f;
    for (int i = 0; i < 24; i += 2) {
        s = sinf(i * 0.1308997f);
        y = cosf(i * 0.1308997f) * r - half;
        for (j = 0; j < 24; j++) {
            v->x = sinf(j * 0.2617994f) * s * r;
            v->y = y;
            v->z = cosf(j * 0.2617994f) * s * r;
            v++;
        }
    }
    for (int i = 25; i < 49; i += 2) {
        s = sinf(i * 0.1308997f);
        y = cosf(i * 0.1308997f) * r - half;
        for (j = 0; j < 24; j++) {
            v->x = sinf((j + 0.5f) * 0.2617994f) * s * r;
            v->y = y;
            v->z = cosf((j + 0.5f) * 0.2617994f) * s * r;
            v++;
        }
    }
}

/* a ring of 24 by 24 points: a circle of 24 points turned round the z axis in 24 steps.
   NONMATCHING: one store of a counter stands one instruction earlier, between fld and fsin or fcos; otherwise identical. Differential test: SAME (seeds 1, 77 and 5303) */
void sub_2BAE00(int size)
{
    Vec3 ring[24];
    int i, j;
    float s, c;
    float middle = size * 0.4f;
    float r = size * 0.1f;
    Vec3 *v = dword_78AEF0->shapes[1];
    c = cosf(1.5707964f);
    s = sinf(1.5707964f);
    for (i = 0; i < 24; i++) {
        ring[i].x = sinf(i * 0.2617994f) * s * r + middle;
        ring[i].y = c * r;
        ring[i].z = cosf(i * 0.2617994f) * s * r;
    }
    for (i = 0; i < 24; i++) {
        c = cosf(i * 0.2617994f);
        s = sinf(i * 0.2617994f);
        for (j = 0; j < 24; j++) {
            v->x = ring[j].x * c;
            v->y = ring[j].x * s;
            v->z = ring[j].z;
            v++;
        }
    }
}

/* a landscape: heights at random on ever finer meshes, straight lines between them, then smoothed. The points above 0.9 of the average
   come first (the average is that of all 576 points, though only the 484 inner ones are added) */
void sub_2BB020(int size)
{
    Vec3 grid[24][24];
    float total;
    float width = size * 0.9f;
    float height = -400.0f;
    float half = width * -0.5f;
    float cell, average;
    int row, column, reach, levels, step;     /* reach: 1, 2, 4 .. below 24 */
    int first = 1, last = 23;
    Vec3 *v;
    levels = 0;
    reach = 1;
    total = 0.0f;
    while (reach < 24) {
        reach *= 2;
        levels++;
    }
    cell = width * (1.0f / 24.0f);
    v = dword_78AEF0->shapes[2];
    for (int i = 0; i < 24; i++) {
        float z = i * cell + half;
        for (int j = 0; j < 24; j++) {
            float x = j * cell + half;
            v->x = x;
            v->y = 0.0f;
            v->z = z;
            v++;
            grid[i][j].x = x;
            grid[i][j].y = 0.0f;
            grid[i][j].z = z;
        }
    }
    step = 24;
    for (int k = 1; k < levels; k++) {
        step >>= 1;
        height *= 0.5f;
        for (row = step; row < 24; row += step * 2)
            for (int j = step; j < 24; j += step * 2)
                grid[j][row].y += (syncRand() * 2.3283064e-10f) * height;
        for (int i = 0; i < 24; i += step) {
            for (column = 0; column < 24 - step; column += step) {
                float slope = (grid[column + step][i].y - grid[column][i].y) / step;
                for (int n = 1; n < step; n++)
                    grid[column + n][i].y = n * slope + grid[column][i].y;
            }
        }
        for (int i = 0; i < 24; i += step) {
            for (column = 0; column < 24 - step; column += step) {
                float slope = (grid[i][column + step].y - grid[i][column].y) / step;
                for (int n = 1; n < step; n++)
                    grid[i][column + n].y = n * slope + grid[i][column].y;
            }
        }
    }
    for (row = 1; row < last; row++) {
        for (column = first; column < last; column++) {
            grid[row][column].y = (grid[row - 1][column - 1].y + grid[row - 1][column].y + grid[row - 1][column + 1].y + grid[row][column - 1].y + grid[row][column].y + grid[row][column + 1].y
                            + grid[row + 1][column - 1].y + grid[row + 1][column].y + grid[row + 1][column + 1].y) * (1.0f / 9.0f);
            total += grid[row][column].y;
        }
    }
    average = total / 576.0f * 0.9f;
    v = dword_78AEF0->shapes[2];
    for (int i = 0; i < 24; i++) {
        for (int j = 0; j < 24; j++) {
            if (grid[i][j].y >= average) {
                v->x = grid[i][j].x;
                v->y = grid[i][j].y;
                v->z = grid[i][j].z;
                v++;
            }
        }
    }
    for (row = 0; row < 24; row++) {
        for (column = 0; column < 24; column++) {
            if (grid[row][column].y < average) {
                v->x = grid[row][column].x;
                v->y = grid[row][column].y;
                v->z = grid[row][column].z;
                v++;
            }
        }
    }
}

/* the same with 12 points, which wind round it, and a circle of 24 times 12 points */
void sub_2BB870(int size)
{
    Vec3 ring[24];
    int i, j;
    float s, c;
    float middle = size * 0.4f;
    float r = size * 0.1f;
    Vec3 *v = dword_78AEF0->shapes[4];
    c = cosf(1.5707964f);
    s = sinf(1.5707964f);
    for (i = 0; i < 12; i++) {
        ring[i].x = sinf(i * 0.5235988f) * s * r + middle;
        ring[i].y = c * r;
        ring[i].z = cosf(i * 0.5235988f) * s * r;
    }
    for (i = 0; i < 24; i++) {
        for (j = 0; j < 12; j++) {
            v->x = cosf(((float)(i * 12 + j)) * 0.021816617f) * ring[j].x;
            v->y = sinf(((float)(i * 12 + j)) * 0.021816617f) * ring[j].x;
            v->z = ring[j].z;
            v++;
        }
    }
    for (i = 0; i < 24; i++) {
        for (j = 0; j < 12; j++) {
            v->x = sinf((i * 24 + j) * 0.021816617f) * middle;
            v->y = cosf((i * 24 + j) * 0.021816617f) * middle;
            v->z = 0.0f;
            v++;
        }
    }
}

/* two rings of 24 by 6 points, the second standing across the first and moved down, and a circle in each */
void sub_2BB9C0(int size)
{
    Vec3 ring[24];
    int i, j;
    float s, c;
    float middle, r;
    Vec3 *v;
    dword_78AEF0->radius = size * 0.4f;
    middle = size * 0.4f;
    r = size * 0.1f;
    v = dword_78AEF0->shapes[5];
    c = cosf(1.5707964f);
    s = sinf(1.5707964f);
    for (i = 0; i < 6; i++) {
        ring[i].x = sinf(i * 1.0471976f) * s * r + middle;
        ring[i].y = c * r;
        ring[i].z = cosf(i * 1.0471976f) * s * r;
    }
    for (i = 0; i < 24; i++) {
        for (j = 0; j < 6; j++) {
            v->x = cosf(((float)(i * 6 + j)) * 0.043633234f) * ring[j].x;
            v->y = sinf(((float)(i * 6 + j)) * 0.043633234f) * ring[j].x;
            v->z = ring[j].z;
            v++;
        }
    }
    c = cosf(1.5707964f);
    s = sinf(1.5707964f);
    for (i = 6; i < 12; i++) {
        ring[i].z = sinf(i * 1.0471976f) * s * r + middle;
        ring[i].y = c * r;
        ring[i].x = cosf(i * 1.0471976f) * s * r;
    }
    for (i = 0; i < 24; i++) {
        for (j = 0; j < 6; j++) {
            v->x = ring[6 + j].x;
            v->y = -(sinf((i * 6 + j) * 0.043633234f) * ring[6 + j].z) - dword_78AEF0->radius;
            v->z = cosf((i * 6 + j) * 0.043633234f) * ring[6 + j].z;
            v++;
        }
    }
    for (i = 0; i < 24; i++) {
        for (j = 0; j < 6; j++) {
            v->x = sinf((i * 24 + j) * -0.043633234f) * middle;
            v->y = cosf((i * 24 + j) * -0.043633234f) * middle;
            v->z = 0.0f;
            v++;
        }
    }
    for (i = 0; i < 24; i++) {
        for (j = 0; j < 6; j++) {
            v->z = sinf((i * 24 + j) * 0.043633234f) * middle;
            v->y = cosf((i * 24 + j) * 0.043633234f) * middle - dword_78AEF0->radius;
            v->x = 0.0f;
            v++;
        }
    }
}

void sub_2BBC40(int size, int)
{
    int i, j;
    float width, half, step;
    Vec3 *v;
    for (i = 0; i < 576; i++) {
        dword_78AEF0->points[i].speed.x = 0.0f;
        dword_78AEF0->points[i].speed.y = 0.0f;
        dword_78AEF0->points[i].speed.z = 0.0f;
        dword_78AEF0->points[i].pos.x = 0.0f;
        dword_78AEF0->points[i].pos.y = 0.0f;
        dword_78AEF0->points[i].pos.z = 0.0f;
    }
    dword_78AEF0->unkD808 = 0.0f;
    sub_2BACD0(size);
    sub_2BAE00(size);
    sub_2BB020(size);
    sub_2BB870(size);
    sub_2BB9C0(size);
    width = size * 0.9f;
    half = width * -0.5f;
    step = width * (1.0f / 24.0f);
    v = dword_78AEF0->shapes[3];
    for (i = 0; i < 24; i++) {
        for (j = 0; j < 24; j++) {
            v->x = j * step + half;
            v->y = 0.0f;
            v->z = 0.0f;
            v++;
        }
    }
    dword_78AEF0->shape = 0;
    dword_78AEF0->unkD804 = 50;
    dword_78AEF0->size = (float)size;
    dword_78AEF0->unkD814 = 0.0f;
    for (i = 0; i < 576; i++) {
        dword_78AEF0->points[i].pos.x = dword_78AEF0->shapes[dword_78AEF0->shape][i].x;
        dword_78AEF0->points[i].pos.y = dword_78AEF0->shapes[dword_78AEF0->shape][i].y;
        dword_78AEF0->points[i].pos.z = dword_78AEF0->shapes[dword_78AEF0->shape][i].z;
    }
}

/* 0xD818 bytes */
void sub_2BC150(int width, int height)
{
    dword_78AEF0 = (Rings *)memAlloc(sizeof(Rings), 1);
    sub_2BBC40(width, height);
}

static __forceinline float sinTurn(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

static __forceinline float cosTurn(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[((int)(x + 0.5f) + 512) & 0x7FF];
}

/* show another shape, or go on with the one it shows for -1: fifty steps to reach it, then its own movement */
void sub_2BC170(int shape)
{
    int i, j, n;
    if (shape > -1) {
        dword_78AEF0->shape = shape;
        dword_78AEF0->unkD804 = 0;
        if (dword_78AEF0->shape == 2)
            sub_2BB020((int)dword_78AEF0->size);
        for (i = 0; i < 576; i++) {
            dword_78AEF0->points[i].speed.x = (dword_78AEF0->shapes[dword_78AEF0->shape][i].x - dword_78AEF0->points[i].pos.x) * 0.02f;
            dword_78AEF0->points[i].speed.y = (dword_78AEF0->shapes[dword_78AEF0->shape][i].y - dword_78AEF0->points[i].pos.y) * 0.02f;
            dword_78AEF0->points[i].speed.z = (dword_78AEF0->shapes[dword_78AEF0->shape][i].z - dword_78AEF0->points[i].pos.z) * 0.02f;
        }
    } else if (dword_78AEF0->unkD804 < 50) {
        for (i = 0; i < 576; i++) {
            dword_78AEF0->points[i].pos.x = dword_78AEF0->points[i].speed.x + dword_78AEF0->points[i].pos.x;
            dword_78AEF0->points[i].pos.y = dword_78AEF0->points[i].speed.y + dword_78AEF0->points[i].pos.y;
            dword_78AEF0->points[i].pos.z = dword_78AEF0->points[i].speed.z + dword_78AEF0->points[i].pos.z;
        }
        dword_78AEF0->unkD804++;
    } else {
        if (dword_78AEF0->shape == 3) {
            n = 0;
            dword_78AEF0->unkD814 += 0.1f;
            for (i = 0; i < 24; i++)
                dword_78AEF0->shapes[3][i].y = sinf(i * (1.0f / 6.0f) + dword_78AEF0->unkD814) * -2.5f;
            for (i = 0; i < 24; i++) {
                for (j = 0; j < 24; j++) {
                    dword_78AEF0->points[n].pos.y = dword_78AEF0->shapes[3][j].y * i;
                    n++;
                }
            }
        } else if (dword_78AEF0->shape == 4) {
            float s = sinTurn(0.017453292f), c = cosTurn(0.017453292f);
            for (i = 288; i < 576; i++) {
                float x = dword_78AEF0->points[i].pos.x;
                float y = dword_78AEF0->points[i].pos.y;
                dword_78AEF0->points[i].pos.x = x * c - y * s;
                dword_78AEF0->points[i].pos.y = y * c + x * s;
            }
        } else if (dword_78AEF0->shape == 5) {
            float s = sinTurn(0.017453292f), c = cosTurn(0.017453292f);
            int half = 288;
            for (i = half; i < half + half / 2; i++) {
                float x = dword_78AEF0->points[i].pos.x;
                float y = dword_78AEF0->points[i].pos.y;
                dword_78AEF0->points[i].pos.x = x * c - y * s;
                dword_78AEF0->points[i].pos.y = y * c + x * s;
            }
            for (i = half + half / 2; i < half * 2; i++) {
                float z = dword_78AEF0->points[i].pos.z;
                float y = dword_78AEF0->points[i].pos.y + dword_78AEF0->radius;
                dword_78AEF0->points[i].pos.z = z * c - y * s;
                dword_78AEF0->points[i].pos.y = y * c + z * s - dword_78AEF0->radius;
            }
        }
    }
    dword_78AEF0->unkD808 += 0.02f;
}

/* points from up to to, turned round the y axis, the nearer ones larger; c and s: cosine and sine */
static __forceinline void drawPoints(unsigned int colour, int from, int to, int x, int y, float c, float s, int u0, int v0, int u1, int v1)
{
    for (int i = from; i < to; i++) {
        int px = (int)((dword_78AEF0->points[i].pos.x * c) + (dword_78AEF0->points[i].pos.z * s) + x);
        int py = (int)(dword_78AEF0->points[i].pos.y + y);
        int depth = (int)((0.0f - dword_78AEF0->points[i].pos.x * s) + dword_78AEF0->points[i].pos.z * c);
        float size = depth * (1.0f / 36.0f) + 18.0f;
        sub_1F090(px, py, (int)(px + size), (int)(py + size), u0, v0, u1, v1, colour);
    }
}

/* draw the points; the two halves in two colours */
void sub_2BD1F0(int x, int y)
{
    int texture = texGetId(736);
    int w = g_texTable->info[texture].width, h = g_texTable->info[texture].height;
    int u0 = (int)(w * 0.2f);
    int u1 = (int)((w * 16) * 0.8f);
    int v0 = (int)(h * 0.2f);
    int v1 = (int)((h * 16) * 0.8f);
    float c, s;
    sub_19D70(2);
    sub_1ED50(texture);
    c = cosTurn(dword_78AEF0->unkD808);
    s = sinTurn(dword_78AEF0->unkD808);
    drawPoints(0x38385C7F, 0, 288, x, y, c, s, u0, v0, u1, v1);
    drawPoints(0x2030207F, 288, 576, x, y, c, s, u0, v0, u1, v1);
}

}
