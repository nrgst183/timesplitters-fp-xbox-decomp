/* boss arena with a floor of 5 by 7 cells from which eight four-part pillars rise */
#ifndef PILLARS_H
#define PILLARS_H

typedef struct {            /* 40 bytes */
    float x0, z0, x1, z1;   /* 0x00 */
    float x, z;             /* 0x10 centre */
    float maxX;             /* 0x18 limits used at the edges of the arena */
    float maxZ;             /* 0x1C */
    int   edge;             /* 0x20 0 large, 1 small, 2 deep, 3 wide, 4 the whole arena */
    int   blocked;          /* 0x24 */
} Cell;

typedef struct {            /* 360 bytes */
    Vec3  pos[4];           /* 0x00 */
    Vec3  vel[4];           /* 0x30 */
    Vec3  rot[4];           /* 0x60 */
    Vec3  offset[4];        /* 0x90 */
    float unkC0;            /* 0xC0 degrees turned so far while it winds up */
    float unkC4;            /* 0xC4 0-1 on the way through target */
    float unkC8;
    float unkCC;            /* 0xCC change of unkD0 */
    float unkD0;            /* 0xD0 speed: along target 0.1 / distance from the wall to the middle of the cell, later upwards */
    int   unkD4[4];         /* 0xD4 frames since each part came out */
    int   unkE4;            /* 0xE4 part the others turn round */
    int   unkE8;            /* 0xE8 1 = pushed up */
    int   row, col;         /* 0xEC */
    Cell *cell;             /* 0xF4 */
    int   state;            /* 0xF8 0 none, 1 comes out of the wall, 2 winds up, 3 hovers, 4 falls, 5 stands */
    Vec3  target[4];        /* 0xFC */
    float unk12C;           /* 0x12C size, 0 to 1 */
    float left, right;      /* 0x130 extents around the centre */
    float back, front;      /* 0x138 */
    float radius;           /* 0x140 */
    float glow;             /* 0x144 */
    float angle;            /* 0x148 */
    int   unk14C;           /* times it went up, then frames it stands */
    Prop *props[4];         /* 0x150 */
    int   unk160;           /* 0x160 the sound of going up was played */
    int   unk164;           /* 0x164 sound handle */
} Pillar;

typedef struct { int row, col; } CellPos;

typedef struct {
    char    pad000[0x96C];
    Cell    cells[5][7];    /* 0x96C */
    Cell    room;           /* 0xEE4 all cells together; these three are made by sub_2A93D0 */
    Cell   *blocks[20];     /* 0xF0C the small cells and the walls */
    Cell    walls[14];      /* 0xF5C */
    CellPos bossPos;        /* 0x118C */
    CellPos playerPos;      /* 0x1194 */
    Pillar  pillars[8];     /* 0x119C */
} PillarBoss;

typedef struct {            /* 12 bytes */
    float height;
    float speed;
    float angle;
} Drop;


typedef struct Plane { Vec3 normal; float d; } Plane;       /* 16 bytes */

/* 0x2A9330-0x2AE3FF: the pillars, the way of the boss between them, and the drops */
int  sub_2A9B70(Cell cells[5][7], CellPos *from, float *target, CellPos *cell);
int  sub_2A9BE0(Cell cells[5][7], CellPos *from, float *target, CellPos *cell);
int  sub_2A9C40(Cell cells[5][7], CellPos *from, float *target, CellPos *cell);
int  sub_2A9CA0(Cell cells[5][7], CellPos *from, float *target, CellPos *cell);
void sub_2A9D00(PillarBoss *boss, float bossX, float bossZ, float playerX, float playerZ);
int  sub_2A9E10(CellPos *from, CellPos *to);
int  sub_2A9E60(Cell cells[5][7], CellPos *from, CellPos *to, float *target, CellPos *cell, float *distance, int any);
void sub_2AA2E0(Pillar *pillars);
void sub_2AB1B0(Pillar *pillar, Cell *cell, Vec3 *pos, Vec3 *dir, int row, int col);
float sub_2AD3D0(Cell **blocks, Cell *room, Vec3 *pos, Plane *ray);
void sub_2AD370(Drop *drops);
void sub_2AD320(Drop *drops);
void sub_2A93D0(Cell *cells, Cell *room, Cell **blocks, Cell *walls, CellPos *boss, CellPos *player, float left, float top);
void sub_2AA200(Pillar *pillars, void *sphere);
void sub_2AD2E0(Pillar *pillars, void *);
void sub_2ADB40(Drop *drops, float *mtx, Vec3 *pos, Plane *ray, float length);
void sub_2ADFA0(Drop *drops, float *mtx, Vec3 *pos, Plane *ray, float length, float);
int  sub_2AA4A0(Pillar *pillars, Vec3 *pos, Vec3 *push);
void sub_2AA6A0(Pillar *pillars, Cell **blocks, Vec3 *boss, float *bounds);
#endif
