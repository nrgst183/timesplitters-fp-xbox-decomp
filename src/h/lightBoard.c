/* The board of squares that are turned (level 0x365500 is called from, guess): its squares lie on a wall as objects. Not all of it is here yet. */
#include <math.h>
#include "actors.h"
#include "draw.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "rooms.h"
#include "screen.h"
#include "sound.h"
#include "text.h"
#include "texture.h"
#include "drawcalls.h"
#include "propcalls.h"

/* 20 bytes */
typedef struct BoardCell {
    float turn;                 /* 0x00 0 to 2, half a turn each */
    int   unk04;                /* 0x04 0, 1 or 2: the model, sub_365270 */
    signed char out[4];         /* 0x08 by side: where a wire that comes in there goes out, -1 = nowhere. The sides: 0 y+, 1 x+, 2 y-, 3 x- */
    int   wires;                /* 0x0C four bits for each of the four wires: the sides of the square it lights, sub_3644C0 */
    Prop *prop;                 /* 0x10 */
} BoardCell;

typedef struct BoardEnd { signed char x, y; } BoardEnd;      /* -1 and the size of the board are outside of it */

/* 1004 bytes; rows of 7 squares */
typedef struct Board {
    unsigned short width, height;
    BoardCell cell[49];
    int   numEnds;              /* 0x3D8 */
    BoardEnd from[4], to[4];    /* 0x3DC the ends of the wires at the edge of the board */
} Board;
ASSERT_SIZE(Board, 1004);

extern Board word_7738A0;           /* the board in use */
extern Board off_545F18[6];         /* what it can be: 1 nobody has touched (guess), 1, 3 and 4 are used at random */
extern int   dword_7736E0, dword_7736E4;    /* the square under the cursor */
extern int   dword_773700, dword_76C0B4;
extern Player *dword_76C0B0;         /* who uses the board */
extern float dword_77388C;
extern int   dword_7736F0[4];       /* pictures of 16 by 16 for the light of a wire; two are made */
extern int   dword_545F14;          /* texture they are made from */

extern EmitterDef unk_7737C0, unk_773D80;
extern ParticleDef unk_773720, unk_773CA0;
extern char  unk_773D40[];          /* matrix */

/* 20 bytes: the points of a model that make sparks when the square falls back into its place */
typedef struct BoardModel { int point[4]; int count; } BoardModel;
extern BoardModel dword_545ED8[3];

ObjPartTex *sub_94390(ObjInst *obj, int more);
int   sub_376450(void);
void  sub_376470(float *x, float *y, int *pressed);
int   sub_362B60(int user);
void  sub_1ED150(void);
void  sub_3764D0(void);

void  sub_1ED030(int unused, Prop *who);
void  sub_363D90(Prop *prop);

#define SLOPE (-16.8f * (3.1415927f / 180.0))       /* of the board, radians */
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((b) < (a) ? (a) : (b))

void sub_362CC0(void)
{
    word_7738A0 = off_545F18[1];
    dword_7736E0 = 0;
    dword_7736E4 = 0;
    dword_773700 = 0;
    dword_76C0B4 = 1;
    dword_77388C = 0.0f;
}

void sub_362D00(int board)
{
    word_7738A0 = off_545F18[board];
}

/* handler: draw a square. The one under the cursor rises and tilts */
void sub_362D30(Prop *prop)
{
    BoardCell *cell;
    float lift = 0.0f;
    float angle, time, tilt, before;
    int row, col, i;

    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    angle = prop->unk0D0;
    col = (prop->name >> 8) & 0xFF;
    row = prop->name & 0xFF;
    cell = &word_7738A0.cell[row * 7 + col];
    time = prop->timer;
    if (time > 0.05f) {
        if (col == dword_7736E0 && row == dword_7736E4) {
            float left = (0.3f - time) * 4.0f;
            lift = (1.0f - (left * left)) * 0.03f;
        } else {
            float t = (time - 0.05f) * 4.0f;
            lift = (t * t) * 0.03f;
        }
        tilt = 0.01f;
    } else {
        tilt = (time * 20.0f);
        tilt *= 0.01f;
    }
    sub_153240(prop->obj->mtx);
    sub_153240(prop->obj->mtx + 6 * 16);
    prop->flags |= 0x200000;
    sub_153440(prop->obj->mtx + 5 * 16, angle);
    matSetPosition(prop->obj->mtx + 5 * 16, 0.0f, lift, 0.0f);
    sub_153550(prop->obj->mtx + 1 * 16, tilt, 0.0f, tilt);
    sub_153550(prop->obj->mtx + 3 * 16, tilt, 0.0f, -tilt);
    sub_153550(prop->obj->mtx + 4 * 16, -tilt, 0.0f, -tilt);
    sub_153550(prop->obj->mtx + 2 * 16, -tilt, 0.0f, tilt);

    before = prop->timer - (1.0f / dword_4E8CEC) * dword_4E794C;
    if (before > 0.05f && prop->timer <= 0.05f) {
        Vec3 up;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        for (i = 0; i < dword_545ED8[cell->unk04].count; i++) {
            ObjModel *model = prop->obj->model;
            PartPoint *point = &((RoomMesh *)model - model->numParts)->points[dword_545ED8[cell->unk04].point[i]];
            Vec3 pos;

            pos.x = point->pos.x;
            pos.y = point->pos.y;
            pos.z = point->pos.z;
            matRotateVec(prop->obj->mtx + 5 * 16, &pos);
            pos.x = pos.x + prop->pos.x;
            pos.y = pos.y + prop->pos.y;
            pos.z = pos.z + prop->pos.z;
            sub_111AE0(0, &unk_773720, 0, &pos, &up);
        }
    } else if (before <= 0.05f && prop->timer > 0.05f) {
        Vec3 up;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_111AE0(0, &unk_773CA0, 0, &prop->pos, &up);
    }
    sub_942B0(prop->obj, 2);
    prop->flags |= 0x200000;
}

/* the sparks of the board */
void sub_3630A0(void)
{
    Vec3 scale = { 0.04f, 0.0f, 0.04f };

    emitterDefInit(&unk_773D80, 0, 0, 1, 0.5f, 0x28C, 0, 1.0f);
    sub_111680(0x7F7F7F7F, 0x7060307F, 0, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 1.0f, 0.0f);
    sub_1117F0(0.001f, 0.005f, 0.005f, 0.005f, 1.0f, 0.05f);
    particleDefInit(&unk_773720, (int)&unk_773D80, 0, 1, 0.15f, 0.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 10.0f, 0.0f);

    emitterDefInit(&unk_7737C0, 0, 1, 1, 1.0f, 0x329, 0, 1.0f);
    sub_111680(0x7F7F7F7F, 0x7070707F, 0, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, -0.01f, 0.0f);
    sub_1117F0(0.01f, 0.005f, 0.05f, 0.01f, 1.0f, 0.05f);
    particleDefInit(&unk_773CA0, (int)&unk_7737C0, 1, 1, 0.02f, 0.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 20.0f, 0.0f);
    particleDefSetScale(&scale);
}

void sub_363260(void)
{
    int i;

    dword_545F14 = texGetId(0);
    for (i = 0; i < 2; i++)
        sub_18680(16, 16, &dword_7736F0[i]);
}

/* draw the two pictures: the texture in one colour each */
void sub_363290(void)
{
    int filter = sub_19D70(1);
    int blend = sub_19650(0);
    int i;

    for (i = 0; i < 2; i++) {
        sub_1ED60(2);
        sub_1ED50(dword_545F14);
        sub_1F090(0, 0, 16, 16, 0, 0, 256, 256, 0x7F7F7F7F);
        sub_1ED60(1);
        sub_1EFB0(0, 0, 16, 16, (0x7F << (i * 8 + 8)) | 8);
        sub_18950(dword_7736F0[i]);
    }
    sub_1A0D0(15, 0, 0, 16, 16, 0);
    sub_19D70(filter);
    sub_19650(blend);
}

static __inline int clampTo(float *v, float max)
{
    if (*v > max)
        *v = max;
    else if (*v < 0.0f)
        *v = 0.0f;
    else
        return 0;
    return 1;
}

/* move the cursor and turn the square under it */
void sub_363350(void)
{
    SoundRequest sound;
    float x, y, atX, atY;
    int pressed, buttons, oldX, oldY, i;

    for (i = 0; i < g_numPlayers; i++)
        if ((g_players[i].state == 0x100 && g_players[i].unk14F8 == 28) || g_players[i].state == 0x2000 || sub_376450())
            dword_76C0B0 = &g_players[i];
    if (!dword_76C0B0 || dword_7736E0 == -1)
        return;
    pressed = 0;
    oldX = dword_7736E0;
    oldY = dword_7736E4;
    if (dword_76C0B0->state == 0x100) {
        buttons = sub_362B60(dword_76C0B0->num);
        if (buttons & 2)
            dword_7736E0++;
        else if (buttons & 1)
            dword_7736E0--;
        if (buttons & 8)
            dword_7736E4++;
        else if (buttons & 4)
            dword_7736E4--;
        if (dword_7736E0 < 0)
            dword_7736E0 = 0;
        if (dword_7736E4 < 0)
            dword_7736E4 = 0;
        if (dword_7736E0 >= word_7738A0.width)
            dword_7736E0 = word_7738A0.width - 1;
        if (dword_7736E4 >= word_7738A0.height)
            dword_7736E4 = word_7738A0.height - 1;
        pressed = buttons & 0x80;
    } else if (dword_76C0B0->state == 0x2000 || sub_376450()) {
        sub_376470(&x, &y, &pressed);
        atX = (float)(word_7738A0.width + 1) * x - 0.5f;
        atY = (float)(word_7738A0.height + 1) * y - 0.5f;
        if (clampTo(&atX, (float)word_7738A0.width))
            pressed = 0;
        if (clampTo(&atY, (float)word_7738A0.height))
            pressed = 0;
        dword_7736E0 = (int)atX;
        dword_7736E4 = (int)atY;
    }
    if ((dword_76C0B0->state == 0x100 && dword_76C0B0->unk14F8 == 28) || dword_76C0B0->state == 0x2000 || sub_376450()) {
        if (dword_7736E0 != oldX || dword_7736E4 != oldY) {
            sub_45390(&sound);
            sound.id = 940;
            sub_45820(&sound);
        }
        if (pressed) {
            BoardCell *cell;

            if (dword_79094C == 11)
                word_7738A0.cell[dword_7736E4 * 7 + dword_7736E0].turn += 0.5f;
            else
                word_7738A0.cell[dword_7736E4 * 7 + dword_7736E0].turn -= 0.5f;
            cell = &word_7738A0.cell[dword_7736E4 * 7 + dword_7736E0];
            if (cell->turn < 0.0f)
                cell->turn += 2.0f;
            if (cell->turn >= 2.0f)
                cell->turn -= 2.0f;
            sub_45390(&sound);
            sound.id = 941;
            sub_45820(&sound);
        }
    }
}

#define SWAP_COLOUR(c) ((((c) << 16 | ((c) & 0xFF00)) << 8) | (((c) >> 16 | ((c) & 0xFF0000)) >> 8))
#define TEX(id) (g_texTable->info[texGetId(id)])

/* colour of a wire that pulses, for the screen */
static __forceinline unsigned int wireColour(int wire)
{
    unsigned char alpha;

    if (dword_7DE318 % 126 >= 63)
        alpha = dword_7DE318 % 63 + 64;
    else
        alpha = 127 - dword_7DE318 % 63;
    return SWAP_BYTES(alpha << (wire * 8 + 8) | 0x7F);
}

/* draw the end of a wire on the screen */
static void sub_363660(int side, float x, float y, float size, int wire)
{
    float x2 = x, y2 = y;
    float dx = 0.0f, dy = 0.0f;
    int upright = 0;
    unsigned int colour = wireColour(wire);
    int width, height;

    switch (side) {
    case 0:
        y2 = y + size;
        dx = size * 0.2f;
        upright = 1;
        break;
    case 2:
        y2 = y - size;
        dx = size * 0.2f;
        upright = 1;
        break;
    case 1:
        x2 = x + size;
        dy = size * 0.2f;
        break;
    case 3:
        x2 = x - size;
        dy = size * 0.2f;
        break;
    }
    sub_1ED50(texGetId(829));
    width = TEX(829).width << 4;
    height = TEX(829).height << 4;
    if (!upright)
        sub_1C140(0.001f, x, y - dy, x2, y - dy, x, dy + y2, x2, dy + y2, 0, 0, width, 0, 0, height, width, height, colour, colour, colour, colour);
    else
        sub_1C140(0.001f, x - dx, y - dy, dx + x, y - dy, x2 - dx, dy + y2, dx + x2, dy + y2, 0, 0, 0, height, width, 0, width, height, colour, colour, colour, colour);
}

/* colour of the light on the squares: brighter near lit wires and under the cursor */
int sub_363880(Prop *prop, Vec3 *colour, Vec3 *dir)
{
    Vec3 old;
    int col, row, i, j;

    if ((prop->name & 0xFFFF0000) != 0x50500000)
        return 0;
    colour->x *= 0.2f;
    colour->y *= 0.2f;
    colour->z *= 0.2f;
    col = (prop->name >> 8) & 0xFF;
    row = prop->name & 0xFF;
    for (i = col - 1 <= 0 ? 0 : col - 1; i <= (col + 1 < word_7738A0.width - 1 ? col + 1 : word_7738A0.width - 1); i++) {
        for (j = row - 1 <= 0 ? 0 : row - 1; j <= (row + 1 < word_7738A0.height - 1 ? row + 1 : word_7738A0.height - 1); j++) {
            BoardCell *cell = &word_7738A0.cell[j * 7 + i];

            if (cell->wires) {
                float distance = 1.5f;

                if (i == col) {
                    if (j == row)
                        distance = 1.0f;
                } else if (j != row) {
                    distance = 2.0f;
                }
                if (cell->wires & 0xF)
                    colour->z += 0.2f / distance;
                if (cell->wires & 0xF0)
                    colour->y += 0.2f / distance;
            }
        }
    }
    if (col == dword_7736E0 && row == dword_7736E4) {
        colour->x += 0.5f;
        colour->y += 0.5f;
        colour->z += 0.5f;
    }
    dir->x = 0.0f;
    dir->y = 0.0f;
    dir->z = 0.0f;
    colour->x += 0.4f;
    colour->y += 0.4f;
    colour->z += 0.4f;
    colour->x = MIN(MAX(colour->x, 0.0f), 0.99f);
    colour->y = MIN(MAX(colour->y, 0.0f), 0.99f);
    colour->z = MIN(MAX(colour->z, 0.0f), 0.99f);
    old.x = prop->obj->lampColour[0].x * 0.9f;
    old.y = prop->obj->lampColour[0].y * 0.9f;
    old.z = prop->obj->lampColour[0].z * 0.9f;
    colour->x = colour->x * 0.1f + old.x;
    colour->y = colour->y * 0.1f + old.y;
    colour->z = colour->z * 0.1f + old.z;
    prop->obj->lampColour[0].x = colour->x;
    prop->obj->lampColour[0].y = colour->y;
    prop->obj->lampColour[0].z = colour->z;
    return 1;
}

void sub_363B20(void) { sub_363290(); }

/* side of the board where a wire ends */
static __inline int endSide(int x, int y)
{
    if ((float)x < 0.0f)
        return 1;
    if ((float)y < 0.0f)
        return 0;
    return (float)x >= (float)word_7738A0.width ? 3 : 2;
}

/* place an end of a wire at the edge of the board */
static void sub_363B30(BoardEnd *end, Vec3 *pos, int wire, float sizeZ, float sizeX)
{
    float c = cos(SLOPE);
    float s = sin(SLOPE);
    Vec3 rot, at;
    Prop *prop;
    float offset;
    int side;

    rot.x = 0.0f;
    rot.z = 0.0f;
    if ((float)end->x < 0.0f)
        side = 1;
    else if ((float)end->y < 0.0f)
        side = 0;
    else
        side = (float)end->x >= (float)word_7738A0.width ? 3 : 2;
    rot.y = (float)-side * 90.0f - 90.0f;
    if ((int)rot.y % 180) {
        rot.y += 180.0f;
        if (rot.y == 90.0f)
            rot.x = 16.8f;
        else
            rot.x = -16.8f;
    } else {
        rot.z = rot.y == -180.0f ? 16.8f : -16.8f;
    }
    prop = sub_A6EC0(1, 822, pos, &rot, 0, 0);
    if (wire == 0)
        prop->obj->shownParts = 2;
    else if (wire == 1)
        prop->obj->shownParts = 1;
    else
        prop->obj->shownParts = 1 << wire;
    at.x = pos->x;
    at.y = pos->y;
    at.z = pos->z;
    offset = (MAX(-0.5f, MIN((float)end->x, (float)word_7738A0.width - 0.5f)) - (float)word_7738A0.width * 0.5f) * sizeZ * -2.0f;
    at.z = offset + at.z;
    offset = (MAX(-0.5f, MIN((float)end->y, (float)word_7738A0.height - 0.5f)) - (float)word_7738A0.height * 0.5f) * sizeX * 2.0f;
    at.x = offset * c + at.x;
    offset = (MAX(-0.5f, MIN((float)end->y, (float)word_7738A0.height - 0.5f)) - (float)word_7738A0.height * 0.5f) * sizeX * 2.0f;
    at.y = offset * s + at.y;
    prop->pos.x = at.x;
    prop->pos.y = at.y;
    prop->pos.z = at.z;
}

/* model of a square */
static __inline int cellModel(int kind)
{
    switch (kind) {
    case 0: return 823;
    case 1: return 825;
    case 2: return 824;
    }
    return -1;
}

/* place the squares of the board and the ends of its wires */
static void sub_365270(Vec3 *pos)
{
    Vec3 rot = { 0.0f, 0.0f, 0.0f };
    float sizeZ = 0.0f, sizeX = 0.0f;
    float c = cos(SLOPE);
    float s = sin(SLOPE);
    int col, row, i;

    for (col = 0; col < word_7738A0.width; col++) {
        for (row = 0; row < word_7738A0.height; row++) {
            BoardCell *cell = &word_7738A0.cell[row * 7 + col];
            float x;
            Vec3 at;

            cell->prop = sub_A6EC0(1, cellModel(cell->unk04), pos, &rot, 0, 0);
            at.x = pos->x;
            at.y = pos->y;
            at.z = pos->z;
            at.z -= ((float)col - (float)word_7738A0.width * 0.5f) * cell->prop->unk1C0.z * 2.0f;
            x = ((float)row - (float)word_7738A0.height * 0.5f) * cell->prop->unk1C0.x * 2.0f;
            at.x = x * c + at.x;
            at.y = x * s + at.y;
            sizeZ = cell->prop->unk1C0.z;
            sizeX = cell->prop->unk1C0.x;
            cell->prop->pos.x = at.x;
            cell->prop->pos.y = at.y;
            cell->prop->pos.z = at.z;
            cell->prop->name = (col | 0x505000) << 8 | row;
            sub_966E0(cell->prop->obj, 1, 0.0f);
            sub_A5CE0(cell->prop, 3, sub_363D90);
            sub_A5CE0(cell->prop, 2, sub_362D30);
            cell->prop->unk032 = 2;
            cell->prop->unk0C8 = -16.8f;
            cell->prop->flags |= 4;
            cell->prop->useDistanceSq = 2.0f;
            cell->prop->useCosine = 0.0f;
            sub_A5CE0(cell->prop, 0, sub_1ED030);
        }
    }
    for (i = 0; i < word_7738A0.numEnds; i++) {
        sub_363B30(&word_7738A0.from[i], pos, i, sizeZ, sizeX);
        sub_363B30(&word_7738A0.to[i], pos, i, sizeZ, sizeX);
    }
    sub_153490(unk_773D40, -16.8f * (3.1415927f / 180.0f));
}

#define STEP (12.0f * (3.1415927f / 180.0f))        /* a square turns in one frame */

static __inline float wrapAngle(float a)
{
    while (a <= -3.1415927f)
        a += 6.2831855f;
    while (a > 3.1415927f)
        a -= 6.2831855f;
    return a;
}

/* a wire is lit from the middle of a square to one of its sides. A macro with locals of its own: as an inline function the zeros and ones of the
   direction are worked out by the compiler, the original multiplies by them */
#define LIGHT_WIRE(prop, anim, part_, wire, x_, z_) { \
    float c = cos(SLOPE); \
    float s = sin(SLOPE); \
    Vec3 end, centre; \
    int piece = part_; \
    float dirX = x_, dirZ = z_; \
 \
    if (piece != -1) \
        anim[piece].texture = wire + 2; \
    end.x = prop->pos.x; \
    end.y = prop->pos.y; \
    end.z = prop->pos.z; \
    end.x += (prop->unk1C0.x * c) * dirX; \
    end.y += (prop->unk1C0.x * s) * dirX; \
    end.z += prop->unk1C0.z * dirZ; \
    centre.x = prop->pos.x; \
    centre.y = prop->pos.y; \
    centre.z = prop->pos.z; \
    centre.y += 0.02f; \
    sub_12B840(&centre, &end, 0.2f); \
    casingSetScale(0.05f); \
    sub_12B940(0.05f); \
    if (wire == 0) \
        sub_12B960(0x7F7F2828); \
    else \
        sub_12B960(0x7F287F28); \
}

/* handler: turn a square and light its wires.
   FORM UNCERTAIN, accepted by the maintainer for this function alone (docs/STANDARDS.md); first refused: the last picture is stored in three arms, and the one for the other models holds only the store that 823 without a lit pair has as well.
   Shown by this executable: middle is kept in ebp and anim on the stack (0x363DB9, 0x363E20), and there is ONE store, behind the join (0x364494); two arms of one question do not give that.
   Shown by the PS2 demo of the same game (its file is dated November 2004; 0x4D3130 there): three stores (0x4D34CC, 0x4D351C, 0x4D3524), the last two through registers of their own, the model asked first, middle set in
   every case. INFERRED: that this version still had all three. A control that put the copied store at another place left a test retail lacks and settled nothing; it stays unresolved */
void sub_363D90(Prop *prop)
{
    ObjPartTex *tex;
    ObjPartAnim *anim;
    BoardCell *cell;
    float angle;
    int row, col, wire, part;
    unsigned int wires;
    int still = 0, middle;

    tex = sub_94390(prop->obj, 4);
    anim = sub_94410(prop->obj);
    dword_545F14 = tex[1].a;
    tex[2].a = dword_7736F0[0];
    tex[3].a = dword_7736F0[1];
    tex[4].a = dword_7736F0[2];
    tex[5].a = dword_7736F0[3];
    tex[6].a = -1;
    col = (prop->name >> 8) & 0xFF;
    row = prop->name & 0xFF;
    cell = &word_7738A0.cell[row * 7 + col];
    angle = cell->turn * -3.1415927f;
    if (cell->unk04 == 1)
        angle = 0.0f - angle;
    if (prop->timer > 0.05f) {
        if (wrapAngle(angle - prop->unk0D0) > STEP)
            angle = prop->unk0D0 + STEP;
        else if (wrapAngle(angle - prop->unk0D0) < -STEP)
            angle = prop->unk0D0 - STEP;
        else
            still = 1;
        prop->unk0D0 = angle;
    } else {
        still = 1;
    }
    if (col == dword_7736E0 && row == dword_7736E4 && dword_76C0B0 && dword_76C0B0->state == 0x100 && dword_76C0B0->unk14F8 == 28)
        prop->timer += (1.0f / dword_4E8CEC) * dword_4E7944;
    else if (still)
        prop->timer -= (1.0f / dword_4E8CEC) * dword_4E7944;
    if (prop->timer > 0.3f)
        prop->timer = 0.3f;
    if (prop->timer < 0.0f)
        prop->timer = 0.0f;
    switch (prop->modelNum) {
    case 823: middle = 1; part = 4; break;
    case 824: middle = 2; part = 4; break;
    case 825: middle = 1; part = 3; break;
    default:  part = 0; middle = 0; break;
    }
    wires = cell->wires;
    for (wire = 0; wire < 4; wire++) {
        if (wires & 1)
            LIGHT_WIRE(prop, anim, part, wire, 1.0f, 0.0f)
        if (wires & 4)
            LIGHT_WIRE(prop, anim, part + 3, wire, -1.0f, 0.0f)
        if (wires & 8)
            LIGHT_WIRE(prop, anim, part + 1, wire, 0.0f, 1.0f)
        if (wires & 2)
            LIGHT_WIRE(prop, anim, part + 2, wire, 0.0f, -1.0f)
        if (wires & 0xF) {
            if (prop->modelNum == 823) {
                if (((wires & 5) && cell->turn == (float)(int)cell->turn) || ((wires & 10) && cell->turn != (float)(int)cell->turn))
                    anim[middle + 1].texture = wire + 2;
                else
                    anim[middle].texture = wire + 2;
            } else {
                anim[middle].texture = wire + 2;
            }
        }
        wires >>= 4;
    }
}

typedef struct BoardPlace {
    int   x, y;
} BoardPlace;

static __inline int passSquare(BoardPlace *at, float turn, int side)
{
    int turns = (int)(turn * 2.0f);
    int out;

    switch (turns) {
    case 1: side = side - 1 < 0 ? 3 : side - 1; break;
    case 2: side = side - 2; break;
    case 3: side = side + 1; break;
    }
    if (side <= -1)
        side += 4;
    if (side >= 4)
        side -= 4;
    out = word_7738A0.cell[at->y * 7 + at->x].out[side];
    if (out != -1) {
        switch (turns) {
        case 1: out = out + 1 < 0 ? 3 : out + 1; break;
        case 2: out -= 2; break;
        case 3: out -= 1; break;
        }
        if (out <= -1)
            out += 4;
        if (out >= 4)
            out -= 4;
    }
    return out;
}

/* follow the wires from both ends through the squares, light what they reach, and see whether all are joined
   NONMATCHING: the original works out the address of the square a second time in passSquare. Differential test: INCOMPLETE (4 to 8 runs the same, 0 different, 8 at the instruction limit) */
void sub_3644C0(void)
{
    int joined = 0;
    int col, row, i, n;

    for (col = 0; col < word_7738A0.width; col++)
        for (row = 0; row < word_7738A0.height; row++)
            word_7738A0.cell[row * 7 + col].wires = 0;
    for (i = 0; i < word_7738A0.numEnds; i++) {
        for (n = 0; n < 2; n++) {
            int stop = 0;
            int side;
            BoardPlace at;

            if (n == 0) {
                at.x = word_7738A0.from[i].x;
                at.y = word_7738A0.from[i].y;
            } else {
                at.x = word_7738A0.to[i].x;
                at.y = word_7738A0.to[i].y;
            }
            if (at.x < 0)
                side = 1;
            else if (at.y < 0)
                side = 0;
            else
                side = at.x >= word_7738A0.width ? 3 : 2;
            at.x = at.x < word_7738A0.width - 1 ? at.x : word_7738A0.width - 1;
            at.x = at.x <= 0 ? 0 : at.x;
            at.y = at.y < word_7738A0.height - 1 ? at.y : word_7738A0.height - 1;
            at.y = at.y <= 0 ? 0 : at.y;
            do {
                int in = side;
                int out = passSquare(&at, word_7738A0.cell[at.y * 7 + at.x].turn, side);

                side = out;
                if (out != -1) {
                    in -= 2;
                    if (in < 0)
                        in += 4;
                    word_7738A0.cell[at.y * 7 + at.x].wires |= ((1 << out) | (1 << in)) << (i * 4);
                }
                switch (out) {
                case 3: at.x--; break;
                case 1: at.x++; break;
                case 0: at.y++; break;
                case 2: at.y--; break;
                case -1: stop = 1; break;
                }
                if (at.x < 0 || at.x >= word_7738A0.width || at.y < 0 || at.y >= word_7738A0.height)
                    stop = 1;
            } while (!stop);
            if (n == 0 && at.x == word_7738A0.to[i].x && at.y == word_7738A0.to[i].y) {
                joined++;
                break;
            }
        }
    }
    if (joined == word_7738A0.numEnds) {
        if (dword_79094C == 11) {
            dword_77388C += (1.0f / dword_4E8CEC) * dword_4E7944;
            if (dword_77388C > 1.5f || (dword_76C0B0 && dword_76C0B0->state != 0x100))
                sub_1ED150();
            dword_7736E0 = -1;
            dword_7736E4 = -1;
        } else {
            sub_3764D0();
        }
    }
}

#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 512) & 0x7FF]

/* draw a square and its wires on the screen */
static void sub_364810(BoardCell *cell, float size, unsigned int colour, float x, float y)
{
    float corner[4][2];
    float angle;
    unsigned int wires;
    int texture = -1;
    int i, width, height;

    angle = (float)fmod((cell->turn + 1.0f) * 3.1415927f - 0.7853982f, 6.2831855f);
    angle -= 3.1415927f;
    switch (cell->unk04) {
    case 0:
        texture = texGetId(946);
        break;
    case 1:
        texture = texGetId(948);
        angle = 0.0f - angle - 1.5707964f;
        break;
    case 2:
        texture = texGetId(947);
        break;
    }
    sub_1ED50(texture);
    for (i = 0; i < 4; i++) {
        corner[i][0] = COSINE(angle) * size + x;
        corner[i][1] = SINE(angle) * size + y;
        angle += 1.5707964f;
        if (angle > 3.1415927f)
            angle -= 6.2831855f;
    }
    width = g_texTable->info[texture].width << 4;
    height = g_texTable->info[texture].height << 4;
    sub_1C140(0.001f, corner[0][0], corner[0][1], corner[1][0], corner[1][1], corner[3][0], corner[3][1], corner[2][0], corner[2][1],
        0, 0, width, 0, 0, height, width, height, colour, colour, colour, colour);
    wires = cell->wires;
    for (i = 0; i < 4; i++) {
        if (wires & 1)
            sub_363660(0, x, y, size, i);
        if (wires & 4)
            sub_363660(2, x, y, size, i);
        if (wires & 8)
            sub_363660(3, x, y, size, i);
        if (wires & 2)
            sub_363660(1, x, y, size, i);
        wires >>= 4;
    }
}

void sub_364F20(void)
{
    sub_363350();
    sub_3644C0();
}

/* draw the board on the screen */
void sub_364F30(float x0, float y0, float x1, float y1)
{
    int old, filter, blend, col, row, i;

    x1 = (x1 - x0) / (float)(word_7738A0.width + 1);
    y1 = (y1 - y0) / (float)(word_7738A0.height + 1);
    old = sub_1CD60(0);
    filter = sub_19D70(14);
    blend = sub_19650(0);
    sub_1ED60(1);
    sub_19D70(1);
    textSetFont(1);
    for (col = 0; col < word_7738A0.width; col++) {
        for (row = 0; row < word_7738A0.height; row++) {
            unsigned int colour = 0x3F3F3F7F;

            if (col == dword_7736E0 && row == dword_7736E4)
                colour = 0x1F3F1F7F;
            sub_364810(&word_7738A0.cell[row * 7 + col], MIN(x1, y1) * 0.71428573f, SWAP_COLOUR(colour), (float)(col + 1) * x1 + x0, (float)(row + 1) * y1 + y0);
        }
    }
    sub_19D70(1);
    for (i = 0; i < word_7738A0.numEnds; i++) {
        sub_363660(endSide(word_7738A0.from[i].x, word_7738A0.from[i].y), (float)(word_7738A0.from[i].x + 1) * x1 + x0, (float)(word_7738A0.from[i].y + 1) * y1 + y0, MIN(x1, y1) * 0.71428573f, i);
        sub_363660(endSide(word_7738A0.to[i].x, word_7738A0.to[i].y), (float)(word_7738A0.to[i].x + 1) * x1 + x0, (float)(word_7738A0.to[i].y + 1) * y1 + y0, MIN(x1, y1) * 0.71428573f, i);
    }
    sub_19D70(filter);
    sub_19650(blend);
    sub_1CD60(old);
}

/* start the board: one of three, by chance */
void sub_365500(Vec3 *pos)
{
    int board = syncRand() % 3;

    if (board == 0)
        board = 1;
    else
        board += 2;
    word_7738A0 = off_545F18[board];
    dword_7736E0 = 0;
    dword_7736E4 = 0;
    dword_773700 = 0;
    dword_76C0B4 = 1;
    sub_365270(pos);
    sub_3630A0();
    sub_363260();
    dword_76C0B0 = 0;
    dword_77388C = 0.0f;
}
