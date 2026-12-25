/* Falling and drifting particles in two buffers: each update moves them and copies the live ones
   to the other buffer. */
#include "k.h"
#include "random.h"
#include "system.h"
#include "embers.h"

#include "maths.h"
#include "draw.h"
#include "screen.h"
#include "drawcalls.h"
typedef struct {        /* 44 bytes */
    Vec3  pos;          /* 0x00 */
    Vec3  vel;          /* 0x0C; offset from the matrix for attached ones */
    float life;         /* 0x18 */
    float spin;         /* 0x1C; not 0 also means attached in sub_2A8760 */
    int   colour;       /* 0x20 */
    float *matrix;      /* 0x24 */
    float angle;        /* 0x28 */
} Smoke;

extern Smoke *dword_78B080, *dword_78B084;      /* next and current buffer */
extern Smoke *dword_78B090, *dword_78B098;      /* the two allocations */
extern int    dword_78B088, dword_78B08C;       /* number in use, maximum */
extern int    dword_78B094;                     /* texture */

void sub_2A8300(int small)
{
    if (small) {
        dword_78B08C = 500;
        dword_78B098 = memAlloc(500 * sizeof(Smoke), 1);
        dword_78B090 = memAlloc(500 * sizeof(Smoke), 1);
    } else {
        dword_78B08C = 1400;
        dword_78B098 = memAlloc(1400 * sizeof(Smoke), 1);
        dword_78B090 = memAlloc(1400 * sizeof(Smoke), 1);
    }
}

void sub_2A8370(int texture)
{
    dword_78B094 = texture;
}

void sub_2A8380(int texture)
{
    int i;

    dword_78B094 = texture;
    dword_78B088 = 0;
    dword_78B084 = dword_78B098;
    dword_78B080 = dword_78B090;
    for (i = 0; i < dword_78B08C; i++) {
        dword_78B084[i].pos.x = 0.0f;
        dword_78B084[i].pos.y = 0.0f;
        dword_78B084[i].pos.z = 0.0f;
        dword_78B084[i].vel.x = randomFloat() * 0.02f - 0.01f;
        dword_78B084[i].vel.y = -0.04f - randomFloat() * 0.02f;
        dword_78B084[i].vel.z = randomFloat() * 0.02f - 0.01f;
        dword_78B084[i].life = 0.0f;
        dword_78B084[i].spin = randomFloat() * 0.1f - 0.2f;
        dword_78B084[i].angle = randomFloat();
        dword_78B084[i].colour = randomInt(16, 80) | ((randomInt(16, 40) | (randomInt(48, 120) << 8)) << 8);
        dword_78B080[i] = dword_78B084[i];
    }
}

void sub_2A85C0(float ground)
{
    int i, count = 0;
    Smoke *other;

    for (i = 0; i < dword_78B088; i++) {
        if (dword_78B084[i].life > 0.0f) {
            dword_78B084[i].pos.y += dword_78B084[i].vel.y;
            if (dword_78B084[i].pos.y < ground) {
                dword_78B084[i].pos.x += dword_78B084[i].vel.x * 2.0f;
                dword_78B084[i].pos.y = ground;
                dword_78B084[i].pos.z += dword_78B084[i].vel.z * 2.0f;
            } else if (dword_78B084[i].life < 0.4f) {
                dword_78B084[i].pos.x -= dword_78B084[i].vel.x;
                dword_78B084[i].pos.z -= dword_78B084[i].vel.z;
            } else {
                dword_78B084[i].pos.x += dword_78B084[i].vel.x;
                dword_78B084[i].pos.z += dword_78B084[i].vel.z;
            }
            dword_78B084[i].life -= 0.025f;
        }
    }
    for (i = 0; i < dword_78B088; i++) {
        if (dword_78B084[i].life > 0.0f) {
            dword_78B080[count] = dword_78B084[i];
            count++;
        }
    }
    other = dword_78B080;
    dword_78B080 = dword_78B084;
    dword_78B084 = other;
    dword_78B088 = count;

}

void sub_2A8760(void)
{
    int i, count = 0;
    Smoke *other;
    float *m;

    for (i = 0; i < dword_78B088; i++) {
        if (dword_78B084[i].life > 0.0f) {
            if (dword_78B084[i].spin != 0.0f) {
                m = dword_78B084[i].matrix;
                dword_78B084[i].pos.x = dword_78B084[i].vel.z * m[6] + dword_78B084[i].vel.y * m[3] + dword_78B084[i].vel.x * m[0] + m[9];
                dword_78B084[i].pos.y = dword_78B084[i].vel.z * m[7] + dword_78B084[i].vel.y * m[4] + dword_78B084[i].vel.x * m[1] + m[10];
                dword_78B084[i].pos.z = dword_78B084[i].vel.z * m[8] + dword_78B084[i].vel.y * m[5] + dword_78B084[i].vel.x * m[2] + m[11];
            } else {
                dword_78B084[i].pos.y += dword_78B084[i].vel.y;
            }
        }
        dword_78B084[i].life -= 0.01f;
    }
    for (i = 0; i < dword_78B088; i++) {
        if (dword_78B084[i].life > 0.0f) {
            dword_78B080[count] = dword_78B084[i];
            count++;
        }
    }
    other = dword_78B080;
    dword_78B080 = dword_78B084;
    dword_78B084 = other;
    dword_78B088 = count;
}

void sub_2A8920(Vec3 *pos)
{
    if (dword_78B088 < dword_78B08C - 1) {
        dword_78B084[dword_78B088].pos.x = pos->x;
        dword_78B084[dword_78B088].pos.y = pos->y;
        dword_78B084[dword_78B088].pos.z = pos->z;
        dword_78B084[dword_78B088].life = 1.0f - (randomFloat() * 0.1f);
        dword_78B084[dword_78B088].colour = randomInt(12, 76) | ((randomInt(16, 40) | (randomInt(48, 120) << 8)) << 8);
        dword_78B084[dword_78B088].spin = randomRange(-0.2f, -0.1f);
        dword_78B084[dword_78B088].angle = randomFloat();
        dword_78B084[dword_78B088].vel.x = randomRange(-0.01f, 0.01f);
        dword_78B084[dword_78B088].vel.y = randomRange(-0.04f, -0.06f);
        dword_78B084[dword_78B088].vel.z = randomRange(-0.01f, 0.01f);
        dword_78B088++;
    }
}

void sub_2A8B90(float x, float y, float z)
{
    if (dword_78B088 < dword_78B08C) {
        dword_78B084[dword_78B088].pos.x = x;
        dword_78B084[dword_78B088].pos.y = y;
        dword_78B084[dword_78B088].pos.z = z;
        dword_78B084[dword_78B088].life = 1.0f - (randomFloat() * 0.2f);
        dword_78B084[dword_78B088].colour = randomInt(48, 120) | ((randomInt(16, 64) | (randomInt(12, 36) << 8)) << 8);
        dword_78B084[dword_78B088].spin = randomRange(-0.2f, -0.1f);
        dword_78B084[dword_78B088].angle = randomFloat();
        dword_78B084[dword_78B088].vel.x = randomRange(-0.01f, 0.01f);
        dword_78B084[dword_78B088].vel.y = randomRange(0.02f, 0.06f);
        dword_78B084[dword_78B088].vel.z = randomRange(-0.01f, 0.01f);
        dword_78B088++;
    }
}

/* count particles attached to a matrix, around a point relative to it */
void sub_2A8E00(Vec3 *offset, float *matrix, int colour, int count)
{
    if (count + dword_78B088 < dword_78B08C - 1) {
        for (; count > 0; count--) {
            float r, life;
            dword_78B084[dword_78B088].vel.x = randomFloat() * 0.01f + offset->x - 0.005f;
            dword_78B084[dword_78B088].vel.y = randomFloat() * 0.01f + offset->y - 0.005f;
            dword_78B084[dword_78B088].vel.z = randomFloat() * 0.01f + offset->z - 0.005f;
            r = randomFloat();
            life = 1.0f - (r * 0.1f);
            dword_78B084[dword_78B088].life = life;
            dword_78B084[dword_78B088].colour = colour;
            dword_78B084[dword_78B088].spin = 1.0f;
            dword_78B084[dword_78B088].angle = randomFloat();
            dword_78B084[dword_78B088].matrix = matrix;
            dword_78B088++;
        }
    }
}

/* the corners of a square that faces the screen, turned by an angle; half: half of its side. See pillars.c.
   One function is a guess: only so the index is worked out behind the size (0x2A903C, 0x2A904A). s - c stands in two locals because the original
   copies it into two registers at once, one for corner 1 and one for corner 2 (0x2A9097, 0x2A909A); with one local 109 instructions differ:
   they are the y of corner 1 and the x of corner 2. That the other coordinates (x0, y0, y2) are shared between two corners is a guess */
static __forceinline void turnSquare(Vec3 *corners, float *m, float angle, float half)
{
    int turn = (int)(angle * 325.94931f + 0.5f);
    float s = dword_7A38A0[turn & 0x7FF] * half;
    float c = dword_7A38A0[(turn + 512) & 0x7FF] * half;
    float x0 = c - s, y0 = c + s, y1 = s - c, x2 = s - c, y2 = 0.0f - s - c;      /* corner 1 has y0 as its x, corner 3 has y2 and x0 */

    corners[0].x = x0 * m[0] + y0 * m[1];
    corners[0].y = x0 * m[4] + y0 * m[5];
    corners[0].z = x0 * m[8] + y0 * m[9];
    corners[1].x = y0 * m[0] + y1 * m[1];
    corners[1].y = y0 * m[4] + y1 * m[5];
    corners[1].z = y0 * m[8] + y1 * m[9];
    corners[2].x = x2 * m[0] + y2 * m[1];
    corners[2].y = x2 * m[4] + y2 * m[5];
    corners[2].z = x2 * m[8] + y2 * m[9];
    corners[3].x = y2 * m[0] + x0 * m[1];
    corners[3].y = y2 * m[4] + x0 * m[5];
    corners[3].z = y2 * m[8] + x0 * m[9];
}

#define DRAW_SQUARE(at) \
    sub_2A5DF0(at.x + corners[0].x, at.y + corners[0].y, at.z + corners[0].z, colour, 1.0f, 1.0f, \
               at.x + corners[1].x, at.y + corners[1].y, at.z + corners[1].z, colour, 1.0f, 0.0f, \
               at.x + corners[2].x, at.y + corners[2].y, at.z + corners[2].z, colour, 0.0f, 0.0f, \
               at.x + corners[3].x, at.y + corners[3].y, at.z + corners[3].z, colour, 0.0f, 1.0f);

/* draws the particles; they grow and fade. */
void sub_2A8FC0(float *mtx)
{
    int i;
    Vec3 corners[4];
    if (dword_78B088 <= 0)
        return;
    sub_19650(2);
    sub_1D0B0(146, 0, dword_78B088 * 4, dword_78B094);
    for (i = 0; i < dword_78B088; i++) {
        unsigned int colour;
        turnSquare(corners, mtx, dword_78B084[i].angle, (1.0f - dword_78B084[i].life) * 0.5f);
        colour = ((unsigned int)(dword_78B084[i].life * 127.0f) << 24) | dword_78B084[i].colour;
        DRAW_SQUARE(dword_78B084[i].pos)
    }
    sub_1D380();
}
