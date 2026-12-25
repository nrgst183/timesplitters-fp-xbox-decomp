/* floor cells, pillars and falling drops of a boss fight; used by 0x28D0C0-0x28FE30 */
#include <math.h>
#include "k.h"
#include "random.h"
#include "pillars.h"
#include "actors.h"
#include "menu.h"
#include "draw.h"
#include "maths.h"
#include "sound.h"
#include "texture.h"
#include "screen.h"
#include "animcalls.h"
#include "drawcalls.h"
#include "effects.h"
#include "blast.h"

void sub_58660(void *);
void sub_2A8920(Vec3 *pos);
void sub_2A8B90(float x, float y, float z);
void sub_154470(float *out, float t, float *a, float *b, float *c, float *d);

#define SINE(a)   dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 512) & 0x7FF]

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* finds the cell that contains a point */
void sub_2A9330(Cell cells[5][7], float x, float z, CellPos *out)
{
    int foundCol = 0, foundRow = 0;
    int col = 0, row;

    for (row = 0; row < 5 && !foundRow; row++) {
        if (cells[row][0].z0 < z && cells[row][0].z1 > z) {
            foundRow = 1;
            for (col = 0; col < 7 && !foundCol; col++)
                if (cells[row][col].x0 < x && cells[row][col].x1 > x)
                    foundCol = 1;
        }
    }
    if (foundCol == 1) {
        out->row = row - 1;
        out->col = col - 1;
    }
}

/* a block of 3.22 by 3.2 */
static __inline void wallSet(Cell *wall, float x, float z)
{
    wall->x0 = x;
    wall->z0 = z;
    wall->x1 = x + 3.22f;
    wall->z1 = z + 3.2f;
    wall->maxX = 3.22f * 0.5f;
    wall->maxZ = 3.2f * 0.5f;
    wall->x = (wall->x1 + wall->x0) * 0.5f;
    wall->z = (wall->z1 + wall->z0) * 0.5f;
    wall->blocked = 0;
}

/* lays out the cells of the floor and the blocks between them */
void sub_2A93D0(Cell *cells, Cell *room, Cell **blocks, Cell *walls, CellPos *boss, CellPos *player, float left, float top)
{
    int i, j;
    int n = 0, wall = 0;
    float x, z = top;

    boss->row = -1;
    boss->col = -1;
    player->row = -1;
    player->col = -1;
    for (i = 0; i < 5; i++) {
        float depth;
        if (i == 2)
            depth = 13.0f;
        else if (i % 2 == 0)
            depth = 10.05f;
        else
            depth = 3.2f;
        x = left;
        for (j = 0; j < 7; j++) {
            cells[i * 7 + j].x0 = x;
            cells[i * 7 + j].z0 = z;
            if (depth == 3.2f) {
                if (j == 0) {
                    wallSet(&walls[wall], x - 1.6f, z);
                    wall++;
                } else if (j == 6) {
                    wallSet(&walls[wall], x + 9.2f - 1.6f, z);
                    wall++;
                }
            }
            if (j != 2 && j != 4) {
                if (!(j & 1))
                    x += 9.2f;
                else {
                    if (i == 0) {
                        wallSet(&walls[wall], x, z - 1.6f);
                        wall++;
                    } else if (i == 4) {
                        wallSet(&walls[wall], x, z + depth - 1.6f);
                        wall++;
                    }
                    x += 3.22f;
                }
            } else
                x += 7.6f;
            cells[i * 7 + j].x1 = x;
            cells[i * 7 + j].z1 = z + depth;
            cells[i * 7 + j].maxX = (x - cells[i * 7 + j].x0) * 0.5f;
            cells[i * 7 + j].maxZ = depth * 0.5f;
            cells[i * 7 + j].x = (cells[i * 7 + j].x0 + x) * 0.5f;
            cells[i * 7 + j].z = (cells[i * 7 + j].z1 + cells[i * 7 + j].z0) * 0.5f;
            cells[i * 7 + j].blocked = 0;
        }
        z += depth;
    }
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 7; j++) {
            if (cells[i * 7 + j].x1 - cells[i * 7 + j].x0 > 3.22f + 1.0f) {
                if (cells[i * 7 + j].z1 - cells[i * 7 + j].z0 > 3.2f + 1.0f)
                    cells[i * 7 + j].edge = 0;
                else
                    cells[i * 7 + j].edge = 3;
            } else if (cells[i * 7 + j].z1 - cells[i * 7 + j].z0 > 3.2f + 1.0f)
                cells[i * 7 + j].edge = 2;
            else {
                cells[i * 7 + j].edge = 1;
                blocks[n] = &cells[i * 7 + j];
                n++;
            }
        }
    }
    for (i = 0; i < 7; i++)
        cells[i].z += 0.5f;
    for (i = 0; i < 7; i++)
        cells[28 + i].z -= 0.5f;
    for (i = 0; i < 5; i++)
        cells[i * 7].x += 0.9f;
    for (i = 0; i < 5; i++)
        cells[i * 7 + 6].x -= 0.9f;
    room->x0 = left;
    room->z0 = top;
    room->x1 = x;
    room->z1 = z;
    room->x = (room->x1 + room->x0) * 0.5f;
    room->z = (room->z1 + room->z0) * 0.5f;
    room->maxX = (room->x1 - room->x0) * 0.5f;
    room->maxZ = (room->z1 - room->z0) * 0.5f;
    room->blocked = 2;
    room->edge = 4;
    wallSet(&walls[wall], left - 1.61f, top - 1.6f);
    wall++;
    wallSet(&walls[wall], left - 1.61f, z - 1.6f);
    wall++;
    wallSet(&walls[wall], x - 1.61f, top - 1.6f);
    wall++;
    wallSet(&walls[wall], x - 1.61f, z - 1.6f);
    for (i = 0; i < 14; i++)
        blocks[n + i] = &walls[i];
}

/* The next four pick a cell in the last or first row, last column, middle row or middle column
   and return the direction to it: 0 up, 2 down, 3 right, 1 left, -1 already there */
int sub_2A9B70(Cell cells[5][7], CellPos *from, float *target, CellPos *cell)
{
    int row = 4;

    if (from->row < 2)
        row = 0;
    target[0] = cells[row][from->col].x;
    target[1] = cells[row][from->col].z;
    cell->row = row;
    cell->col = from->col;
    if (row > from->row)
        return 0;
    if (row < from->row)
        return 2;
    return -1;
}

int sub_2A9BE0(Cell cells[5][7], CellPos *from, float *target, CellPos *cell)
{
    target[0] = cells[from->row][6].x;
    target[1] = cells[from->row][6].z;
    cell->row = from->row;
    cell->col = 6;
    if (from->col < 6)
        return 3;
    if (from->col > 6)
        return 1;
    return -1;
}

int sub_2A9C40(Cell cells[5][7], CellPos *from, float *target, CellPos *cell)
{
    target[0] = cells[2][from->col].x;
    target[1] = cells[2][from->col].z;
    cell->row = 2;
    cell->col = from->col;
    if (from->row < 2)
        return 0;
    if (from->row > 2)
        return 2;
    return -1;
}

int sub_2A9CA0(Cell cells[5][7], CellPos *from, float *target, CellPos *cell)
{
    target[0] = cells[from->row][3].x;
    target[1] = cells[from->row][3].z;
    cell->row = from->row;
    cell->col = 3;
    if (from->col < 3)
        return 3;
    if (from->col > 3)
        return 1;
    return -1;
}

/* marks the cells next to a pillar as blocked */
void sub_2A9D00(PillarBoss *boss, float bossX, float bossZ, float playerX, float playerZ)
{
    int i, j;

    sub_2A9330(boss->cells, bossX, bossZ, &boss->bossPos);
    sub_2A9330(boss->cells, playerX, playerZ, &boss->playerPos);
    for (i = 0; i < 5; i++)
        for (j = 0; j < 7; j++)
            boss->cells[i][j].blocked = 0;
    for (i = 0; i < 8; i++) {
        if (boss->pillars[i].state) {
            boss->cells[boss->pillars[i].row][boss->pillars[i].col].blocked = 1;
            for (j = boss->pillars[i].row - 1; j < boss->pillars[i].row + 2; j++)
                if (j >= 0 && j < 5)
                    boss->cells[j][boss->pillars[i].col].blocked = 1;
            for (j = boss->pillars[i].col - 1; j < boss->pillars[i].col + 2; j++)
                if (j >= 0 && j < 7)
                    boss->cells[boss->pillars[i].row][j].blocked = 1;
        }
    }
}

int sub_2A9E10(CellPos *from, CellPos *to)
{
    if (to->row == from->row)
        return to->col < from->col ? 3 : 1;
    if (to->col == from->col)
        return to->row < from->row ? 0 : 2;
    return -1;
}

/* picks a cell in line with "to", near "from", and returns the direction to it as above, or -2 when there is none */
int sub_2A9E60(Cell cells[5][7], CellPos *from, CellPos *to, float *target, CellPos *cell, float *distance, int any)
{
    Cell *near[25];
    CellPos at[25];
    Cell *chosen;
    int row, col;
    int direction = -1;
    int row0 = from->row - 2, row1 = from->row + 3;
    int col0 = from->col - 2, col1 = from->col + 3;
    int i, j, n = 0, tries, pick = -1;
    float dx, dz;

    if (row0 < 0) {
        row0 = 0;
        row1 = 5;
    } else if (row1 > 5) {
        row0 = 0;
        row1 = 5;
    }
    if (col0 < 0) {
        col0 = 0;
        col1 = 5;
    } else if (col1 > 7) {
        col0 = 2;
        col1 = 7;
    }
    for (i = row0; i < row1; i++) {
        for (j = col0; j < col1; j++) {
            near[n] = &cells[i][j];
            at[n].row = i;
            at[n].col = j;
            n++;
        }
    }
    tries = 0;
    if (!any) {
        for (i = 0; i < 25; i++) {
            int rows = at[i].row - to->row;
            int cols = at[i].col - to->col;
            if ((rows > 1 || rows < -1 || cols > 1 || cols < -1) && (at[i].row == to->row || at[i].col == to->col)
                && near[i]->edge != 1 && near[i]->blocked != 1) {
                pick = i;
                break;
            }
        }
    }
    if (pick == -1) {
        pick = syncRand() % 25;
        while ((near[pick]->edge == 1 || near[pick]->blocked == 1) && tries < 25) {
            pick = syncRand() % 25;
            tries++;
        }
        if (tries >= 25)
            return -2;
    }
    row = at[pick].row;
    col = at[pick].col;
    if (to->row > -1 && to->col > -1) {
        chosen = &cells[row][col];
        if (chosen->edge == 2) {
            target[0] = cells[row][to->col].x;
            target[1] = cells[row][to->col].z;
            if (row > to->row)
                direction = 0;
            else if (row < to->row)
                direction = 2;
        } else if (chosen->edge == 3) {
            target[0] = cells[to->row][col].x;
            target[1] = cells[to->row][col].z;
            if (col > to->col)
                direction = 3;
            else if (col < to->col)
                direction = 1;
        } else if ((row - to->row) * (row - to->row) < (col - to->col) * (col - to->col)) {
            target[0] = cells[row][to->col].x;
            target[1] = cells[row][to->col].z;
            if (row > to->row)
                direction = 0;
            else if (row < to->row)
                direction = 2;
        } else {
            target[0] = cells[to->row][col].x;
            target[1] = cells[to->row][col].z;
            if (col > to->col)
                direction = 3;
            else if (col < to->col)
                direction = 1;
        }
    } else {
        chosen = &cells[row][col];
        target[0] = chosen->x;
        target[1] = chosen->z;
    }
    cell->row = row;
    cell->col = col;
    dx = cells[to->row][to->col].x - chosen->x;
    dz = cells[to->row][to->col].z - chosen->z;
    *distance = dz * dz + dx * dx;
    return direction;
}

void sub_2AA200(Pillar *pillars, void *sphere)
{
    int i, j;

    sub_2BD480(10, 10, 1.0f, sphere);
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 4; j++) {
            pillars[i].pos[j].x = 0.0f;
            pillars[i].pos[j].y = 0.0f;
            pillars[i].pos[j].z = 0.0f;
            pillars[i].vel[j].x = 0.0f;
            pillars[i].vel[j].y = 0.0f;
            pillars[i].vel[j].z = 0.0f;
            pillars[i].rot[j].x = 0.0f;
            pillars[i].rot[j].y = 0.0f;
            pillars[i].rot[j].z = 0.0f;
            pillars[i].props[j] = 0;
            pillars[i].unkD4[j] = 0;
        }
        for (j = 0; j < 4; j++) {
            pillars[i].target[j].x = 0.0f;
            pillars[i].target[j].y = 0.0f;
            pillars[i].target[j].z = 0.0f;
        }
        pillars[i].unkC4 = 0.0f;
        pillars[i].state = 0;
        pillars[i].cell = 0;
        pillars[i].unk164 = -1;
    }
}

void sub_2AA2E0(Pillar *pillars)
{
    int i, j;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 4; j++) {
            if (pillars[i].props[j]) {
                propFree(pillars[i].props[j]);
                pillars[i].props[j] = 0;
            }
        }
        pillars[i].state = 0;
    }
}

/* keeps a pillar's extents inside the arena */
void sub_2AA330(Pillar *p, float *bounds)
{
    if (p->cell->edge == 2) {
        if (p->back > p->cell->maxZ)
            p->front = p->back = p->cell->maxZ;
        if (p->pos[3].x - p->left < bounds[0])
            p->left = p->pos[3].x - bounds[0];
        else if (p->pos[3].x + p->right > bounds[2])
            p->right = bounds[2] - p->pos[3].x;
    } else if (p->cell->edge == 3) {
        if (p->left > p->cell->maxX)
            p->right = p->left = p->cell->maxX;
        if (p->pos[3].z - p->back < bounds[1])
            p->back = p->pos[3].z - bounds[1];
        else if (p->pos[3].z + p->front > bounds[3])
            p->front = bounds[3] - p->pos[3].z;
    } else if (p->cell->edge == 0) {
        if (p->pos[3].x - p->left < bounds[0])
            p->left = p->pos[3].x - bounds[0];
        else if (p->pos[3].x + p->right > bounds[2])
            p->right = bounds[2] - p->pos[3].x;
        if (p->pos[3].z - p->back < bounds[1])
            p->back = p->pos[3].z - bounds[1];
        else if (p->pos[3].z + p->front > bounds[3])
            p->front = bounds[3] - p->pos[3].z;
    }
}

/* tests a point against the standing pillars; push is away from the one hit, length 10 */
int sub_2AA4A0(Pillar *pillars, Vec3 *pos, Vec3 *push)
{
    int i;
    float r, side[2], extent, d;

    for (i = 0; i < 8; i++) {
        if (pillars[i].state == 5) {
            r = pillars[i].radius * 1.1f;
            extent = pillars[i].back;
            side[0] = pos->x - (pillars[i].target[3].x - r);
            side[1] = pos->x - (pillars[i].target[3].x + r);

            if (side[0] > 0.0f && side[1] < 0.0f && pos->z > pillars[i].target[3].z - extent
                && pos->z < pillars[i].target[3].z + extent)
                goto hit;
            extent = pillars[i].left;
            side[0] = pos->z - (pillars[i].target[3].z - r);
            side[1] = pos->z - (pillars[i].target[3].z + r);

            if (side[0] > 0.0f && side[1] < 0.0f && pos->x > pillars[i].target[3].x - extent
                && pos->x < pillars[i].target[3].x + extent)
                goto hit;
        }
    }
    return 0;
hit:
    push->x = pos->x - pillars[i].target[3].x;
    push->y = pos->y - pillars[i].target[3].y;
    push->z = pos->z - pillars[i].target[3].z;
    d = 10.0f / (float)sqrt(push->x * push->x + push->y * push->y + push->z * push->z);
    push->x *= d;
    push->y *= d;
    push->z *= d;
    return 1;
}

/* pushes a point out of the 20 cells' centres to a distance of 2.5 */
void sub_2AA610(Vec3 *pos, Cell **cells)
{
    int i;
    float dx, dz, d;

    for (i = 0; i < 20; i++) {
        dx = pos->x - cells[i]->x;
        dz = pos->z - cells[i]->z;
        d = dx * dx + dz * dz;
        if (d < 6.25f && d > 0.0f) {
            d = 2.5f / (float)sqrt(d);
            pos->x = dx * d + cells[i]->x;
            pos->z = dz * d + cells[i]->z;
        }
    }
}

#define TO_FLOAT(x) ((float)(x))

static __inline void vecCopy(Vec3 *v, Vec3 *a)
{
    v->x = a->x;
    v->y = a->y;
    v->z = a->z;
}

static __forceinline float wrapDegrees(float x)
{
    while (x <= -180.0f)
        x += 360.0f;
    while (x > 180.0f)
        x -= 360.0f;
    return x;
}

/* 0-360 degrees, 0 along z */
static __forceinline float headingFrom(Vec3 *from, Vec3 *to)
{
    float heading = TO_FLOAT(atan2(to->x - from->x, to->z - from->z)) * 57.295776f;
    if (heading < 0.0f)
        heading += 360.0f;
    return heading;
}

/* moves the pillars: out of the wall as a chain, winding up over a cell, hovering until the boss comes near or it rose twice, falling, standing
   NONMATCHING: 13 instructions, the stores of the three sums that move a part in case 1 (ours stand one load earlier), the operands of the one that raises the parts in case 4, and what pads the loops; constants and calls agree.
   way as an array is a guess: with two floats x and z are added with the operands exchanged (2AA952, 2AA956). TO_FLOAT is a guess too: without it one more sum turns (2AB133)
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (0% of the code run: instruction limit). Own runs with replaced callees: 200 runs the
   same bit for bit, 95 of them up to its limit, 90% of the code run */

void sub_2AA6A0(Pillar *pillars, Cell **blocks, Vec3 *boss, float *bounds)
{
    int i, j;
    Vec3 pos, d;
    Vec3 *part;
    float way[2];               /* x and z */

    for (i = 0; i < 8; i++) {
        Pillar *p = &pillars[i];
        float volume = -1.0f;
        float length, scale;

        switch (p->state) {
        case 1:
            volume = 1.0f;
            p->unkC4 += p->unkD0;
            if (p->unkC4 > 1.0f) {
                p->state = 2;
                p->unkC4 = 1.0f;
            }
            sub_154470(&pos.x, p->unkC4, &p->target[0].x, &p->target[1].x, &p->target[2].x, &p->target[3].x);
            sub_2AA610(&pos, blocks);
            p->pos[0].x = pos.x;
            p->pos[0].y = pos.y;
            p->pos[0].z = pos.z;
            if (!p->unkD4[0]) {
                p->unkD4[0] = 1;
                sub_58670(p->props[0]->obj, 1.0f);
            } else
                p->unkD4[0]++;
            if (sub_59DD0(p->props[0]->obj))
                sub_5F460(p->props[0], 2070, 0.0f, 1.0f);
            for (j = 1; j < 4; j++) {
                if (!pillars[i].unkD4[j]) {
                    if (pillars[i].unkD4[j - 1] > 20) {
                        pillars[i].unkD4[j] = 1;
                        sub_58670(pillars[i].props[j]->obj, 1.0f);
                    }
                } else
                    pillars[i].unkD4[j]++;
                if (sub_59DD0(pillars[i].props[j]->obj))
                    sub_5F460(pillars[i].props[j], 2070, 0.0f, 1.0f);
                vecCopy(&pos, &p->pos[j]);
                d.x = p->pos[j - 1].x - p->pos[j].x;
                d.y = p->pos[j - 1].y - p->pos[j].y;
                d.z = p->pos[j - 1].z - p->pos[j].z;
                vecCopy(&p->vel[j], &pos);
                length = TO_FLOAT(sqrt((d.x * d.x) + (d.y * d.y) + (d.z * d.z)));
                scale = (length - 0.41f) / length;
                way[0] = scale * d.x;
                p->pos[j].y += scale * d.y;
                way[1] = scale * d.z;
                p->pos[j].x += way[0];
                p->pos[j].z += way[1];
            }
            break;
        case 2: {
            float centre[2];         /* x and z */

            centre[0] = pillars[i].pos[p->unkE4].x;
            centre[1] = pillars[i].pos[p->unkE4].z;
            if (p->unkE4 + 1 < 4) {
                float s = TO_FLOAT(sin(4.0f * (3.1415927f / 180.0)));
                float c = TO_FLOAT(cos(4.0f * (3.1415927f / 180.0)));
                for (j = p->unkE4 + 1; j < 4; j++) {
                    way[0] = pillars[i].pos[j].x - centre[0];
                    way[1] = pillars[i].pos[j].z - centre[1];
                    pillars[i].pos[j].x = (s * way[1] + c * way[0]) + centre[0];
                    pillars[i].pos[j].z = (c * way[1] - s * way[0]) + centre[1];
                    if (sub_59DD0(pillars[i].props[j]->obj))
                        sub_5F460(pillars[i].props[j], 2070, 0.0f, 1.0f);
                }
            }
            p->unkC0 += 4.0f;
            if (p->unkE4 == 0) {
                if (p->unkC0 >= 136.0f) {
                    p->unkE4 = 1;
                    p->unkC0 = 0.0f;
                }
            } else if (p->unkC0 >= 91.0f) {
                p->unkE4++;
                p->unkC0 = 0.0f;
            }
            if (p->unkE4 >= 4) {
                p->unkE8 = 1;
                p->state = 3;
                p->unkD0 = 0.0f;
                p->unk160 = 0;
                p->unk14C = 0;
            } else
                volume = 1.0f - p->unkE4 * 0.25f;
            break;
        }
        case 3: {
            float y = p->pos[0].y;
            way[0] = boss->x - p->target[3].x;
            way[1] = boss->z - p->target[3].z;
            if (way[1] * way[1] + way[0] * way[0] < 9.0f) {
                p->unkE8 = 0;
                p->state = 4;
            } else if (p->unkE8 == 1) {
                if (y < 88.4f) {
                    if (!p->unk160) {
                        sub_217B0(1269, &pillars[i].pos[0]);
                        p->unk160 = 1;
                    }
                    sub_2A8920(&p->pos[0]);
                    sub_2A8920(&p->pos[1]);
                    sub_2A8920(&p->pos[2]);
                    sub_2A8920(&p->pos[3]);
                    if (p->unkCC < 0.01f)
                        p->unkCC += 0.001f;
                } else {
                    p->unk160 = 0;
                    p->unkE8 = 0;
                    p->unk14C++;
                    if (p->unk14C == 2)
                        p->state = 4;
                }
            } else {
                if (p->unkCC > 0.0f) {
                    p->unkCC -= 0.002f;
                    if (p->unkCC < 0.0f)
                        p->unkCC = 0.0f;
                }
                if (y < 88.25f)
                    p->unkE8 = 1;
            }
            if (p->unkD0 < 0.05f)
                p->unkD0 += p->unkCC;
            if (y > 86.0f)
                p->unkD0 -= 0.002f;
            for (j = 0; j < 4; j++)
                pillars[i].pos[j].y += p->unkD0;
            break;
        }
        case 4:
            if (p->unkCC > 0.0f) {
                p->unkCC -= 0.002f;
                if (p->unkCC < 0.0f)
                    p->unkCC = 0.0f;
            }
            if (p->unkD0 < 0.05f)
                p->unkD0 += p->unkCC;
            p->unkD0 -= 0.002f;
            for (j = 0; j < 4; j++)
                pillars[i].pos[j].y += p->unkD0;
            if (p->pos[0].y < 86.205f) {
                p->state = 5;
                sub_EFBD0(34, 23, &p->target[3], 0, 0, 0, 0.0f, 0);
                sub_EFBD0(32, 23, &p->target[3], 0, 0, 0, 0.0f, 0);
                sub_EFBD0(27, 23, &p->target[3], 0, 0, 0, 0.0f, 0);
                sub_E0080();
                p->unk14C = 0;
                p->unk12C = 0.0f;
                p->angle = 0.0f;
                p->left = 0.0f;
                p->right = 0.0f;
                p->back = 0.0f;
                p->front = 0.0f;
                p->radius = 0.0f;
                for (j = 0; j < 4; j++) {
                    propFree(p->props[j]);
                    p->props[j] = 0;
                }
            }
            break;
        case 5:
            p->unk14C++;
            if (p->unk14C > 40)
                p->glow -= 0.05f;
            else
                p->glow = TO_FLOAT(sin(p->unk14C * 0.0628318563f)) + 0.1f;
            p->unk12C += 0.04f;
            p->left = p->unk12C * 10.0f;
            p->right = p->unk12C * 10.0f;
            p->back = p->unk12C * 10.0f;
            p->front = p->unk12C * 10.0f;
            p->radius = p->unk12C;
            p->angle += 0.1f;
            sub_2AA330(p, bounds);
            if (p->unk14C > 50) {
                p->state = 0;
                p->unk12C = 1.0f;
                p->left = 0.0f;
                p->right = 0.0f;
                p->back = 0.0f;
                p->front = 0.0f;
                p->radius = 0.0f;
                p->glow = 1.0f;
                p->unk14C = 0;
            }
            break;
        }
        if (p->state && p->state != 5 && p->props[0]) {
            p->props[0]->pos.x = p->pos[0].x;
            p->props[0]->pos.y = p->pos[0].y;
            p->props[0]->pos.z = p->pos[0].z;
            p->props[0]->unk0C4 += wrapDegrees(headingFrom(&p->vel[0], &p->pos[0]) - p->props[0]->heading);
            p->props[0]->heading = p->props[0]->unk0C4;
            part = &pillars[i].pos[0];
            for (j = 1; j < 4; j++) {
                p->props[j]->pos.x = part[1].x;
                p->props[j]->pos.y = part[1].y;
                p->props[j]->pos.z = part[1].z;
                p->props[j]->unk0C4 += wrapDegrees(headingFrom(&part[1], &part[0]) - p->props[j]->heading);
                p->props[j]->heading = p->props[j]->unk0C4;
                part++;
            }
        }
        sub_468A0(&p->unk164, &p->pos[0], 1268, volume, 50.0f, 1.0f, 0);
    }
}

/* starts a pillar: four parts come out of a wall and gather over the middle of a cell */
void sub_2AB1B0(Pillar *pillar, Cell *cell, Vec3 *pos, Vec3 *dir, int row, int col)
{
    float x = cell->x, z = cell->z;
    float scale;
    Vec3 step;
    SoundRequest s;
    int i;

    if (pillar->state)
        return;
    sub_45390(&s);
    s.volume = 2.0f;
    s.hasPos = 1;
    s.id = 1276;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
    scale = 0.41f / TO_FLOAT(sqrt(dir->x * dir->x + dir->y * dir->y + dir->z * dir->z));
    step.x = dir->x * scale;
    step.y = dir->y * scale;
    step.z = dir->z * scale;
    pillar->target[0].x = pos->x;
    pillar->target[0].y = pos->y;
    pillar->target[0].z = pos->z;
    pillar->target[1].x = dir->x * 2.0f + pos->x;
    pillar->target[1].y = dir->y * 2.0f + pos->y - 0.5f;
    pillar->target[1].z = dir->z * 2.0f + pos->z;
    if (absFloat(pos->x - x) > absFloat(pos->z - z)) {
        if (x > pos->x) {
            pillar->target[2].x = x - 4.0f;
            pillar->target[2].y = 86.0f;
            pillar->target[2].z = z;
        } else {
            pillar->target[2].x = x + 4.0f;
            pillar->target[2].y = 86.0f;
            pillar->target[2].z = z;
        }
    } else {
        if (z > pos->z) {
            pillar->target[2].x = x;
            pillar->target[2].y = 86.0f;
            pillar->target[2].z = z - 4.0f;
        } else {
            pillar->target[2].x = x;
            pillar->target[2].y = 86.0f;
            pillar->target[2].z = z + 4.0f;
        }
    }
    pillar->target[3].x = x;
    pillar->target[3].y = 86.0f;
    pillar->target[3].z = z;
    pillar->state = 1;
    pillar->unkC4 = 0.0f;
    for (i = 0; i < 4; i++) {
        pillar->pos[i].x = pos->x - i * step.x;
        pillar->pos[i].y = pos->y - i * step.y;
        pillar->pos[i].z = pos->z - i * step.z;
        pillar->vel[i].x = pillar->pos[i].x;
        pillar->vel[i].y = pillar->pos[i].y;
        pillar->vel[i].z = pillar->pos[i].z;
        pillar->rot[i].x = i * step.x;
        pillar->rot[i].y = i * step.y;
        pillar->rot[i].z = i * step.z;
        pillar->offset[i].x = 0.0f;
        pillar->offset[i].y = 0.0f;
        pillar->offset[i].z = 0.0f;
        pillar->props[i] = propCreate(1213, &pillar->pos[i], &pillar->rot[i], 0, 0);
        sub_A5CE0(pillar->props[i], 2, sub_5F430);
        sub_5F460(pillar->props[i], 2070, 0.0f, 0.5f);
        sub_58660(pillar->props[i]->obj);
        pillar->unkD4[i] = 0;
    }
    pillar->row = row;
    pillar->unkC8 = 0.0f;
    pillar->col = col;
    pillar->cell = cell;
    scale = (float)sqrt((x - pos->x) * (x - pos->x) + (z - pos->z) * (z - pos->z));
    pillar->unkE4 = 0;
    pillar->unkCC = 0.0f;
    pillar->unk14C = 0;
    pillar->unkD0 = 0.1f / scale;
}

/* smoke and light round a standing pillar: a corner of a strip */
#define CORNER(x, y, z, colour, u, v) { \
    *g_vtxOut++ = x; \
    *g_vtxOut++ = y; \
    *g_vtxOut++ = z; \
    *(int *)g_vtxOut++ = colour; \
    *g_vtxOut++ = u; \
    *g_vtxOut++ = v; \
}
/* half a strip along the x axis or along the z axis: from the edge to the middle, or from the middle to the edge */
#define STRIP_X(y0, z0, c0, v0, y1, z1, c1, v1) { \
    CORNER(end[0], y0, z0, c0, 0.0f, v0) \
    CORNER(end[0], y1, z1, c1, 0.0f, v1) \
    CORNER(at.x, y0, z0, c0, 0.5f, v0) \
    CORNER(at.x, y1, z1, c1, 0.5f, v1) \
    CORNER(end[2], y0, z0, c0, 1.0f, v0) \
    CORNER(end[2], y1, z1, c1, 1.0f, v1) \
}
#define STRIP_Z(x0, y0, c0, v0, x1, y1, c1, v1) { \
    CORNER(x0, y0, end[0], c0, 0.0f, v0) \
    CORNER(x1, y1, end[0], c1, 0.0f, v1) \
    CORNER(x0, y0, at.z, c0, 0.5f, v0) \
    CORNER(x1, y1, at.z, c1, 0.5f, v1) \
    CORNER(x0, y0, end[2], c0, 1.0f, v0) \
    CORNER(x1, y1, end[2], c1, 1.0f, v1) \
}
#define SQUARE_X(x) \
    sub_2A5DF0(x, at.y + c + s, at.z + s - c, inner, 1.0f, 0.0f, \
               x, at.y + c - s, at.z + c + s, inner, 1.0f, 1.0f, \
               x, at.y - c - s, at.z - s + c, inner, 0.0f, 1.0f, \
               x, at.y - c + s, at.z - s - c, inner, 0.0f, 0.0f);
#define SQUARE_Z(z) \
    sub_2A5DF0(at.x + s - c, at.y + c + s, z, inner, 1.0f, 0.0f, \
               at.x + c + s, at.y + c - s, z, inner, 1.0f, 1.0f, \
               at.x - s + c, at.y - c - s, z, inner, 0.0f, 1.0f, \
               at.x - s - c, at.y - c + s, z, inner, 0.0f, 0.0f);

/* draws the four arms of a pillar, turned by an angle, and drops smoke from their ends */
/* NONMATCHING: 1 instruction: the original adds the 127 of the inner colour to the sum last (`or esi, eax; or esi, 7Fh`), ours to the part for glow
   (`or eax, 7Fh; or esi, eax`). A variable for the random number (`f`) keeps the parts of a colour apart, one for the last factor (`side`) the squares.
   With the 127 written a second time at the squares every byte is there; no reason for that is known, so it stays out.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (40, 48 and 22 runs the same, none
   different, all of the code run; the rest hit limits) */

void sub_2AB550(Pillar *pillar, float angle)
{
    unsigned int outer, inner;
    float place, side;
    int part;                    /* of a colour */
    float f;
    int texture;
    float s, c, r;
    Vec3 at;
    float end[3];                /* of the arm: [1], the middle, is not kept */
    Vec3 *pos = &pillar->target[3];

    f = randomFloat();
    part = 32 + (int)(f * 8.0f);
    outer = (part & 0xFF) << 16;
    f = randomFloat();
    part = 56 + (int)(f * 8.0f);
    outer |= (part & 0xFF) << 8;
    f = randomFloat();
    part = 72 + (int)(f * 15.0f);
    outer |= part & 0xFF;
    outer |= (unsigned int)(pillar->glow * 32.0f) << 24;
    f = randomFloat();
    part = 64 + (int)(f * 5.0f);
    inner = (part & 0xFF) << 16;
    f = randomFloat();
    part = 80 + (int)(f * 5.0f);
    inner |= (part & 0xFF) << 8;
    inner |= (unsigned int)(pillar->glow * 127.0f) << 24;
    inner |= 127;
    r = pillar->radius * 0.85f;
    angle += pillar->angle;
    s = SINE(angle) * r;
    c = COSINE(angle) * r;
    texture = texGetId(831);
    at.x = pos->x;
    at.y = pos->y + 0.75f;
    at.z = pos->z;
    {
        float down = at.y - s, up = at.y + s, bottom = at.y - c, top = at.y + c;
        float near = at.z - c, far = at.z - s, left = at.x - s;
        float edge;              /* the far edge of each second strip */

        sub_1CD90(2, 146, 0, 6, texture);
        end[0] = at.x - pillar->left;
        end[2] = at.x + pillar->right;
        sub_2A8B90(end[0], down, near);
        STRIP_X(down, near, outer, 0.0f, at.y, at.z, inner, 0.5f)
        sub_1D380();
        sub_1CD90(2, 146, 0, 6, texture);
        edge = at.z + c;
        STRIP_X(at.y, at.z, inner, 0.5f, up, edge, outer, 1.0f)
        sub_2A8B90(end[2], down, edge);
        sub_1D380();
        sub_1CD90(2, 146, 0, 6, texture);
        sub_2A8B90(end[0], bottom, far);
        STRIP_X(top, far, outer, 0.0f, at.y, at.z, inner, 0.5f)
        sub_1D380();
        sub_1CD90(2, 146, 0, 6, texture);
        edge = at.z + s;
        STRIP_X(at.y, at.z, inner, 0.5f, bottom, edge, outer, 1.0f)
        sub_2A8B90(end[2], top, far);
        sub_1D380();

        sub_1CD90(2, 146, 0, 6, texture);
        end[0] = at.z - pillar->back;
        end[2] = at.z + pillar->front;
        edge = at.x - c;
        sub_2A8B90(edge, down, end[0]);
        STRIP_Z(edge, down, outer, 0.0f, at.x, at.y, inner, 0.5f)
        sub_1D380();
        sub_1CD90(2, 146, 0, 6, texture);
        edge = at.x + c;
        STRIP_Z(at.x, at.y, inner, 0.5f, edge, up, outer, 1.0f)
        sub_2A8B90(edge, down, end[2]);
        sub_1D380();
        sub_1CD90(2, 146, 0, 6, texture);
        sub_2A8B90(left, top, end[0]);
        STRIP_Z(left, top, outer, 0.0f, at.x, at.y, inner, 0.5f)
        sub_1D380();
        sub_1CD90(2, 146, 0, 6, texture);
        edge = at.x + s;
        STRIP_Z(at.x, at.y, inner, 0.5f, edge, bottom, outer, 1.0f)
        sub_2A8B90(left, top, end[2]);
        sub_1D380();
    }
    sub_1D0B0(146, 0, 16, texGetId(655));
    side = pillar->left * 0.95f;
    place = at.x - side;
    SQUARE_X(place)
    side = pillar->right * 0.95f;
    place = at.x + side;
    SQUARE_X(place)
    side = pillar->front * 0.95f;
    place = at.z + side;
    SQUARE_Z(place)
    side = pillar->back * 0.95f;
    place = at.z - side;
    SQUARE_Z(place)
    sub_1D380();
    sub_1D0B0(146, 0, 8, texGetId(653));
    side = pillar->left * 0.95f;
    place = at.x - side;
    SQUARE_X(place)
    side = pillar->right * 0.95f;
    place = at.x + side;
    SQUARE_X(place)
    sub_1D380();
}

void sub_2AD2E0(Pillar *pillars, void *floor)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (pillars[i].state == 5) {
            sub_2AB550(&pillars[i], 0.0f);
            sub_2AB550(&pillars[i], 0.78539819f);
        }
    }
}

/* a point on a side of constant x or z: nearer than the last one? */
#define HIT() { \
    d = ((x - pos->x) * (x - pos->x)) + ((z - pos->z) * (z - pos->z)); \
    if (d < best) { \
        dy = (x - pos->x) * rise; \
        best = d; \
        length = dy * dy + d; \
    } \
}
#define SIDE_X(at, from, to) { \
    x = (at); \
    z = x * slope + start; \
    if (z >= (from) && z <= (to)) \
        HIT() \
}
#define SIDE_Z(at, from, to) { \
    z = (at); \
    x = (z - start) * inverse; \
    if (x >= (from) && x <= (to)) \
        HIT() \
}

/* length of a ray until it meets a block, the walls of the room or the floor */
float sub_2AD3D0(Cell **blocks, Cell *room, Vec3 *pos, Plane *ray)
{
    int i;
    float best = 324.0f, length = 324.0f;
    float slope, rise, start, inverse;
    float x, z, dy, d;

    if (ray->normal.x != 0.0f) {
        float inv = 1.0f / ray->normal.x;
        rise = ray->normal.y * inv;
        slope = ray->normal.z * inv;
    } else {
        rise = ray->normal.y;
        slope = 0.0f;
    }
    start = pos->z - pos->x * slope;
    inverse = 1.0f / slope;
    if (ray->normal.x < 0.0f)
        SIDE_X(room->x0, room->z0, room->z1)
    else if (ray->normal.x > 0.0f)
        SIDE_X(room->x1, room->z0, room->z1)
    if (ray->normal.z < 0.0f)
        SIDE_Z(room->z0, room->x0, room->x1)
    else if (ray->normal.z > 0.0f)
        SIDE_Z(room->z1, room->x0, room->x1)
    for (i = 0; i < 20; i++) {
        if (((pos->x > blocks[i]->x && ray->normal.x < 0.0f) || (pos->x < blocks[i]->x && ray->normal.x > 0.0f))
            && ((pos->z > blocks[i]->z && ray->normal.z < 0.0f) || (pos->z < blocks[i]->z && ray->normal.z > 0.0f))) {
            SIDE_X(blocks[i]->x0 + 0.35f, blocks[i]->z0 + 0.35f, blocks[i]->z1 - 0.35f)
            SIDE_Z(blocks[i]->z0 + 0.35f, blocks[i]->x0 + 0.35f, blocks[i]->x1 - 0.35f)
            SIDE_X(blocks[i]->x1 - 0.35f, blocks[i]->z0 + 0.35f, blocks[i]->z1 - 0.35f)
            SIDE_Z(blocks[i]->z1 - 0.35f, blocks[i]->x0 + 0.35f, blocks[i]->x1 - 0.35f)
            SIDE_X(blocks[i]->x0 + 0.7f, blocks[i]->z0, blocks[i]->z1)
            SIDE_Z(blocks[i]->z0, blocks[i]->x0 + 0.7f, blocks[i]->x1 - 0.7f)
            SIDE_X(blocks[i]->x1 - 0.7f, blocks[i]->z0, blocks[i]->z1)
            SIDE_Z(blocks[i]->z1, blocks[i]->x0 + 0.7f, blocks[i]->x1 - 0.7f)
            SIDE_X(blocks[i]->x0, blocks[i]->z0 + 0.7f, blocks[i]->z1 - 0.7f)
            SIDE_Z(blocks[i]->z0 + 0.7f, blocks[i]->x0, blocks[i]->x1)
            SIDE_X(blocks[i]->x1, blocks[i]->z0 + 0.7f, blocks[i]->z1 - 0.7f)
            SIDE_Z(blocks[i]->z1 - 0.7f, blocks[i]->x0, blocks[i]->x1)
        }
    }
    length = (float)sqrt(length);
    if (length * ray->normal.y + pos->y < 86.0f)
        length = (86.0f - pos->y) / ray->normal.y;
    return length;
}

void sub_2AD320(Drop *drops)
{
    int i;

    for (i = 0; i < 300; i++) {
        drops[i].height = 0.0f;
        drops[i].speed = randomFloat() * 0.1f;
    }
}

void sub_2AD370(Drop *drops)
{
    int i;

    for (i = 0; i < 300; i++) {
        if (drops[i].height > 18.0f)
            drops[i].height = 0.0f;
        drops[i].height += drops[i].speed;
        drops[i].angle += drops[i].speed * 5.0f;
    }
}

/* two axes of the screen in the world */
#define SCREEN_AXES(m) { \
    axis[0].x = (m)[0]; \
    axis[0].y = (m)[4]; \
    axis[0].z = (m)[8]; \
    axis[1].x = (m)[1]; \
    axis[1].y = (m)[5]; \
    axis[1].z = (m)[9]; \
}

/* the corners of a square, turned by an angle */
#define CORNERS(s, c) { \
    p[0][0] = c - s; \
    p[0][1] = c + s; \
    p[1][0] = c + s; \
    p[1][1] = s - c; \
    p[2][0] = s - c; \
    p[2][1] = 0.0f - s - c; \
    p[3][0] = 0.0f - c - s; \
    p[3][1] = c - s; \
    corner[0].x = p[0][0] * axis[0].x + p[0][1] * axis[1].x; \
    corner[0].y = p[0][0] * axis[0].y + p[0][1] * axis[1].y; \
    corner[0].z = p[0][0] * axis[0].z + p[0][1] * axis[1].z; \
    corner[1].x = p[1][0] * axis[0].x + p[1][1] * axis[1].x; \
    corner[1].y = p[1][0] * axis[0].y + p[1][1] * axis[1].y; \
    corner[1].z = p[1][0] * axis[0].z + p[1][1] * axis[1].z; \
    corner[2].x = p[2][0] * axis[0].x + p[2][1] * axis[1].x; \
    corner[2].y = p[2][0] * axis[0].y + p[2][1] * axis[1].y; \
    corner[2].z = p[2][0] * axis[0].z + p[2][1] * axis[1].z; \
    corner[3].x = p[3][0] * axis[0].x + p[3][1] * axis[1].x; \
    corner[3].y = p[3][0] * axis[0].y + p[3][1] * axis[1].y; \
    corner[3].z = p[3][0] * axis[0].z + p[3][1] * axis[1].z; \
}

#define DROP_COLOUR(t) (((((((unsigned int)((t) * 64.0f) & 0xFF) | 0x7F00) << 8 | ((unsigned int)((t) * 120.0f) & 0xFF)) << 8) | ((unsigned int)((t) * 640.0f) & 0xFF)))

#define DRAW_DROP() \
    sub_2A5DF0(at.x + corner[0].x, at.y + corner[0].y, at.z + corner[0].z, colour, 0.9f, 0.9f, \
               at.x + corner[1].x, at.y + corner[1].y, at.z + corner[1].z, colour, 0.9f, 0.1f, \
               at.x + corner[2].x, at.y + corner[2].y, at.z + corner[2].z, colour, 0.1f, 0.1f, \
               at.x + corner[3].x, at.y + corner[3].y, at.z + corner[3].z, colour, 0.1f, 0.9f);

/* draws the drops along a ray, not beyond its length */
void sub_2ADB40(Drop *drops, float *mtx, Vec3 *pos, Plane *ray, float length)
{
    Vec3 axis[2], at;
    float p[4][2];
    Vec3 corner[4];
    int i;
    unsigned int colour;
    SCREEN_AXES(mtx)
    sub_19650(2);
    sub_1D0B0(146, 0, 1200, texGetId(653));
    for (i = 0; i < 300; i++) {
        float size = 0.1f - drops[i].speed;
        float half = size * 0.8f;
        float s = SINE(drops[i].angle) * half;
        float c = COSINE(drops[i].angle) * half;
        float t;
        CORNERS(s, c)
        t = (size + 0.1f);
        colour = DROP_COLOUR(t);
        if (drops[i].height < length) {
            at.x = drops[i].height * ray->normal.x + pos->x;
            at.y = drops[i].height * ray->normal.y + pos->y;
            at.z = drops[i].height * ray->normal.z + pos->z;
        } else {
            at.x = ray->normal.x * length + pos->x;
            at.y = ray->normal.y * length + pos->y;
            at.z = ray->normal.z * length + pos->z;
        }
        DRAW_DROP()
    }
    sub_1D380();
}

/* the same for a ray whose drops are some way ahead */
void sub_2ADFA0(Drop *drops, float *mtx, Vec3 *pos, Plane *ray, float length, float ahead)
{
    Vec3 axis[2], at;
    float p[4][2];
    Vec3 corner[4];
    int i;
    float *speed;               /* Drop.speed; the height stands before it and the angle behind it */
    unsigned int colour;
    SCREEN_AXES(mtx)
    sub_19650(2);
    sub_1D0B0(146, 0, 1200, texGetId(653));
    speed = &drops->speed;
    for (i = 0; i < 300; i++, speed += 3) {
        float size = 0.1f - speed[0];
        float half = size * 0.8f;
        float s = ((float)sin(speed[1])) * half;
        float c = ((float)cos(speed[1])) * half;
        float t, height;
        CORNERS(s, c)
        t = (size + 0.1f);
        colour = DROP_COLOUR(t);
        height = speed[-1] + ahead;
        if (height < length) {
            at.x = ray->normal.x * height + pos->x;
            at.y = ray->normal.y * height + pos->y;
            at.z = ray->normal.z * height + pos->z;
        } else {
            at.x = ray->normal.x * length + pos->x;
            at.y = ray->normal.y * length + pos->y;
            at.z = ray->normal.z * length + pos->z;
        }
        DRAW_DROP()
    }
    sub_1D380();
}

/* a corner turned towards the viewer */
#define TURNED(out, at, m, px, py) { \
        (out).x = (at).x + ((py) * (m)[1] + (px) * (m)[0]); \
        (out).y = (at).y + ((py) * (m)[5] + (px) * (m)[4]); \
        (out).z = (at).z + ((py) * (m)[9] + (px) * (m)[8]); \
    }
#define OPPOSITE(out, at, m, px, py) { \
        (out).x = (at).x - ((py) * (m)[1] + (px) * (m)[0]); \
        (out).y = (at).y - ((py) * (m)[5] + (px) * (m)[4]); \
        (out).z = (at).z - ((py) * (m)[9] + (px) * (m)[8]); \
    }
#define PUT_CORNER(v, colour) { \
        *g_vtxOut++ = (v).x; \
        *g_vtxOut++ = (v).y; \
        *g_vtxOut++ = (v).z; \
        *(unsigned int *)g_vtxOut++ = (colour); \
    }

/* how much health is left, from 0 to 1: two arcs on opposite sides of pos. ring: 0 the angle at which they begin, 3 radius, 7 how far towards the viewer
   NONMATCHING: 89 of 669 instructions: order and registers of the products in the first loop, the step behind it and the left-over steps of the second loop; frame, constants, calls and jumps agree.
   point has room for four, as the frame of the original shows; only two are used. difftest INCOMPLETE x3 (no conclusive run: the vertices go through the push buffer pointer) */
void sub_2AE400(float *ring, Vec3 *pos, float amount, float *mtx)
{
    struct { float x, y, x2, y2; } corner[12];
    Vec3 at, point[4];
    float depth = ring[7];
    float angle = ring[0];
    int count = 1 - (int)(amount * -12.0f), i;
    float end = amount * (0.28083935f * 11.0f) + angle;
    unsigned int colour = sub_154D50(0x3014641E, 0x3000007F, amount);
    if (count > 12)
        count = 12;
    at.x = mtx[2] * depth + pos->x;
    at.y = mtx[6] * depth + pos->y;
    at.z = mtx[10] * depth + pos->z;
    sub_19650(2);
    if (count > 1) {
        float s, c;
        sub_1CD90(2, 129, 0, count * 2, 0);
        for (i = 0; i < count - 1; i++) {
            s = sin(angle) * ring[3];
            c = (float)cos(angle) * ring[3];
            angle += 0.28083935f;
            corner[i].x = c;
            corner[i].y = s;
            corner[i].x2 = c * 0.7f;
            corner[i].y2 = s * 0.7f;
            TURNED(point[0], at, mtx, corner[i].x, corner[i].y);
            TURNED(point[1], at, mtx, corner[i].x2, corner[i].y2);
            PUT_CORNER(point[0], colour);
            PUT_CORNER(point[1], colour);
        }
        s = SINE(end) * ring[3];
        c = COSINE(end) * ring[3];
        corner[i].x = c;
        corner[i].y = s;
        corner[i].x2 = c * 0.7f;
        corner[i].y2 = s * 0.7f;
        TURNED(point[0], at, mtx, corner[i].x, corner[i].y);
        TURNED(point[1], at, mtx, corner[i].x2, corner[i].y2);
        PUT_CORNER(point[0], colour);
        PUT_CORNER(point[1], colour);
        sub_1D380();
        sub_1CD90(2, 129, 0, count * 2, 0);
        for (i = 0; i < count; i++) {
            OPPOSITE(point[0], at, mtx, corner[i].x, corner[i].y);
            OPPOSITE(point[1], at, mtx, corner[i].x2, corner[i].y2);
            PUT_CORNER(point[0], colour);
            PUT_CORNER(point[1], colour);
        }
        sub_1D380();
    }
}

