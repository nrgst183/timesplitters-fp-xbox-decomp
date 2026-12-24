/* the view out of the machine that locks on to its targets (src/i/props21.c, 0x21C900): a lens over the place it aims at, a map, two rulers and noise;
   0x145890 - 0x147090 */
#include <math.h>
#include "actors.h"
#include "draw.h"
#include "drawcalls.h"
#include "game.h"
#include "lockon.h"
#include "maths.h"
#include "screen.h"
#include "text.h"
#include "texture.h"
#include "worldcalls.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define TO_FLOAT(x) ((float)(x))
#define SINE(x)   dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define MAKE_COLOUR(r, g, b, a) (((((((r) << 8) | ((g) & 0xFF)) << 8) | ((b) & 0xFF)) << 8) | ((a) & 0xFF))
#define RANDOM() (syncRand() * 2.3283064e-10f)
#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) >> 16) | ((c) & 0xFF0000)) >> 8))


/* the lens is a fifth of the screen wide */
#define LENS        ((unsigned int)(dword_4E8CF0 / 5 + 1))
#define LENS_EVEN   (LENS & ~1)
#define HALF_LENS   (LENS >> 1)
/* height for a width, by the shape of the screen */
#define ASPECT(screen) (((float)dword_4E8CF4 / (float)dword_4C045C) / ((screen) / (float)dword_4C0458))
#define HALF_LENS_HEIGHT (((unsigned int)(ASPECT((float)dword_4E8CF0) * LENS_EVEN) + 1) >> 1)
/* the map is 2/9 of the screen wide, 30 from the corner */
#define MAP_WIDTH   ((float)dword_4E8CF0 * 0.22222222f)
#define MAP_HEIGHT  (ASPECT((float)dword_4E8CF0) * MAP_WIDTH)
#define MAP_TOP     (dword_7E71C8->y0 + 30)

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float clampf(float x, float lo, float hi)
{
    return MAX(lo, MIN(hi, x));
}

/* the prop that is locked; one that is gone is forgotten */
static __inline Prop *lockedProp(void)
{
    unsigned int id = off_509048->target;
    Prop *prop;

    if (!id)
        return 0;
    prop = &g_props[id >> 22];
    if (prop->id != id) {
        off_509048->target = 0;
        return 0;
    }
    return prop;
}

/* NONMATCHING: 5 instructions: `ring` is loaded for its product a few instructions later than in the original (145999). TO_FLOAT is a guess, for all three calls that return a double: nothing in
   the original shows it at these calls, but with bare casts 12 instructions differ. Differential test, seeds 1, 77, 5303: INCOMPLETE, 0% of the code reached.
   1,000 runs on made-up valid records with stubs for the calls are the same, 98% of the code run, arguments in the original's registers.
   The map: a ring that spreads, and a dot for each target, bright when the ring has reached it */
static void sub_145890(int left, int top, int right, int bottom, unsigned int colour)
{
    Prop *list[8];
    int midX = (right + left) / 2, midY = (top + bottom) / 2;
    int count = propGroupList('111A', list, 8);
    float ring = SINE(TO_FLOAT(fmod(sub_153890() * (1.0f / dword_4E8CEC) * 1.5f, 1.5707964f))) * 0.5f;
    int texture, i;

    sub_19D70(2);
    texture = texGetId(285);
    sub_1ED50(texture);
    sub_1F090(left, top, right, bottom, 0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4, colour);
    texture = texGetId(251);
    sub_1ED50(texture);
    sub_1F090((int)((right - left) * ring + (right + left) / 2), (int)((bottom - top) * ring + (top + bottom) / 2), (int)((right + left) / 2 - (right - left) * ring), (int)((top + bottom) / 2 - (bottom - top) * ring),
              0, 0, g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4,
              (colour & ~0xFF) | (unsigned int)((1.0f - ring * 2.0f) * (colour & 0xFF)));
    sub_1ED50(texGetId(254));
    sub_1F090(midX - 2, midY - 2, midX + 2, midY + 2, 0, 0, 80, 80, colour | 0x7F);
    for (i = 0; i < count; i++) {
        int bright = 16;

        if (list[i]->modelNum == 1367) {
            float dz = dword_7B0CC0->unk27C.z - list[i]->pos.z;
            float dx = dword_7B0CC0->unk27C.x - list[i]->pos.x;
            float distance = (dx * dx + dz * dz) * 0.000004f;

            int angle, x, y;

            if (distance > 0.25f)
                continue;
            distance = TO_FLOAT(sqrt(distance));
            if (absf(distance - ring) < 0.1f)
                bright = (int)(SINE((distance + 0.1f - ring) * 15.707964f) * 111.0f + 16.0f);
            angle = (int)((TO_FLOAT(atan2(list[i]->pos.x - dword_7B0CC0->unk27C.x, list[i]->pos.z - dword_7B0CC0->unk27C.z)) + 1.5707964f
                           - flt_75C0FC * 0.017453292f) * 325.94931f + 0.5f);
            x = (int)(dword_7A38A0[angle & 0x7FF] * MAP_WIDTH * distance);
            y = (int)(MAP_HEIGHT * dword_7A38A0[(angle + 512) & 0x7FF] * distance);
            sub_1F090(x + midX - 2, y + midY - 2, x + (midX + 2), midY + 2 + y, 0, 0, 80, 80, (bright & 0xFF) | 0x7F000000);
        }
    }
}

/* a line of static, level or upright, in two colours */
static void sub_145CE0(int x0, int y0, int x1, int y1, unsigned int colour, unsigned int colour2)
{
    int texture = texGetId(830);
    int width = g_texTable->info[texture].width;
    int height = g_texTable->info[texture].height;
    int u = (syncRand() % width) * 16;

    colour = SWAP_COLOUR(colour);
    sub_1ED50(texture);
    if (y0 == y1)
        sub_1C140(0.01f, (float)x0, (float)(y0 - 8), (float)x1, (float)(y0 - 8), (float)x0, (float)(y1 + 8), (float)x1, (float)(y1 + 8),
                  u, 0, u + (x1 - x0) * 16, 0, u, height * 16, u + (x1 - x0) * 16, height * 16, colour, colour, colour2, colour2);
    else
        sub_1C140(0.01f, (float)(x0 - 8), (float)y0, (float)(x1 + 8), (float)y0, (float)(x0 - 8), (float)y1, (float)(x1 + 8), (float)y1,
                  u, 0, u, height * 16, u + (y1 - y0) * 16, 0, u + (y1 - y0) * 16, height * 16, colour, colour, colour2, colour2);
}

/* a rectangle whose colour goes from left to right */
#define SHADED_RECT(x0, y0, x1, y1, u0, v0, u1, v1, left, right) \
    sub_1C140(0.01f, (float)(x0), (float)(y0), (float)(x1), (float)(y0), (float)(x0), (float)(y1), (float)(x1), (float)(y1), \
              u0, v0, u1, v0, u0, v1, u1, v1, left, right, left, right)

/* x, y: where the view aims. The black square behind the map does not add the upper edge of the view to its lower one, as in the original.
   NONMATCHING: 47 instructions besides registers and stack slots, nearly all in the second ruler: x1 - x0 has the register that the original gives to tall * 16; in the ring the place of a shift and of one load. Differential test, seeds 1, 77, 5303: INCOMPLETE, 0% of the code reached.
   Own runs with valid records (no verdict): 600 runs, all calls and their arguments the same, 97% run; the rest corrects unsigned numbers above 2^31 */
void sub_145E40(int unused, float x, float y)
{
    Prop *prop = lockedProp();
    unsigned int colour = 0x36474A1F, bright, dim;
    int title = (off_509048->state != 2) + 5507;
    int cx, cy, screen, width;
    int x0, y0, x1, y1, tall;   /* a ruler */
    int mapTexture, mapWidth, mapHeight, gridTexture, gridWidth, gridHeight;
    unsigned char noise;

    sub_19650(0);
    cx = (int)x;
    cy = (int)y;
    if (off_509048->state == 2 || off_509048->state == 1) {
        off_509048->target = 0;
        if (prop) {
            Vec3 at;
            int px, py;

            at.x = prop->centre.x + prop->pos.x;
            at.y = prop->centre.y + prop->pos.y;
            at.z = prop->centre.z + prop->pos.z;
            if (!worldToScreenXY(&at, &px, &py)) {
                if (off_509048->state == 2) {
                    cx = (int)clampf((float)px, (float)HALF_LENS, (float)(dword_4E8CF0 - HALF_LENS));
                    cy = (int)clampf((float)py, (float)(HALF_LENS_HEIGHT + dword_7E71C8->y0),
                                     (float)(dword_7E71C8->height - HALF_LENS_HEIGHT + dword_7E71C8->y0));
                }
                off_509048->target = prop->id;
            }
        }
        if (!off_509048->target)
            off_509048->state = 0;
    }
    switch (off_509048->state) {
    case 0:
        colour = 0x36474A00;
        break;
    case 1: {
        float part = off_509048->time * 2.0f, rest = 1.0f - part;

        colour = MAKE_COLOUR((unsigned int)(rest * 54.0f + part * 127.0f), (unsigned int)(rest * 71.0f), (unsigned int)(rest * 74.0f), 0x1F);
        break;
    }
    case 2:
        colour = 0x7F00001F;
        break;
    }

    /* what is under the lens, large in the map */
    screen = dword_4E0D6C;
    sub_18910(screen, (cx - HALF_LENS + 1) & ~1, (cy - HALF_LENS_HEIGHT + 1) & ~1);
    mapTexture = texGetId(284);
    mapWidth = g_texTable->info[mapTexture].width;
    mapHeight = g_texTable->info[mapTexture].height;
    sub_19D70(14);
    sub_1ED60(3);
    sub_1ED50(mapTexture);
    sub_1EFB0(30, MAP_TOP, (int)(MAP_WIDTH + 30.0f), (unsigned int)(MAP_HEIGHT + 30.0f), 0);
    sub_1F090(30, MAP_TOP, (int)(MAP_WIDTH * 0.5f + 30.0f), (unsigned int)(MAP_HEIGHT * 0.5f + MAP_TOP), 0, 0, mapWidth * 16, mapHeight * 16, 127);
    sub_1F090((int)(MAP_WIDTH * 0.5f + 30.0f), MAP_TOP, (int)(MAP_WIDTH + 30.0f), (unsigned int)(MAP_HEIGHT * 0.5f + MAP_TOP), mapWidth * 16, 0, 0, mapHeight * 16, 127);
    sub_1F090(30, (int)((float)MAP_HEIGHT * 0.5f + (float)MAP_TOP), (int)(MAP_WIDTH * 0.5f + 30.0f), (int)((float)MAP_TOP + (float)MAP_HEIGHT), 0, mapHeight * 16, mapWidth * 16, 0, 127);
    sub_1F090((int)(MAP_WIDTH * 0.5f + 30.0f), (int)((float)MAP_HEIGHT * 0.5f + (float)MAP_TOP), (int)(MAP_WIDTH + 30.0f), (int)((float)MAP_TOP + (float)MAP_HEIGHT), mapWidth * 16, mapHeight * 16, 0, 0, 127);
    sub_1ED60(1);
    sub_19D70(6);
    sub_1ED50(screen);
    {
        float aspect = (float)ASPECT((float)dword_4E8CF0);

        sub_1F090(30, MAP_TOP, (int)(MAP_WIDTH + 30.0f), (int)(MAP_WIDTH * aspect + (float)MAP_TOP), 0, 0, LENS_EVEN << 4,
                  (((unsigned int)(LENS_EVEN * aspect) + 1) & ~1) << 4, 0x7F7F7F7F);
    }
    sub_19D70(8);
    sub_1EFB0(30, MAP_TOP, (int)(MAP_WIDTH + 30.0f), (unsigned int)(MAP_HEIGHT + MAP_TOP), 0x36474A00);
    gridTexture = texGetId(285);
    gridWidth = g_texTable->info[gridTexture].width;
    gridHeight = g_texTable->info[gridTexture].height;
    sub_19D70(1);
    sub_1ED50(gridTexture);
    sub_1F090(30, MAP_TOP, (int)(MAP_WIDTH + 30.0f), (unsigned int)(MAP_HEIGHT + MAP_TOP), 0, 0, gridWidth << 4, gridHeight << 4, 0x36474A7F);

    /* the name of the state, and a cross of static through the lens */
    sub_19D70(2);
    noise = (unsigned char)(RANDOM() * 16.0f + 32.0f);
    textSetFont(11);
    sub_41DC0((float)(cx + HALF_LENS), (float)cy - textHeight(sub_3D7B0(title)), sub_3D7B0(title), colour | noise);
    dim = (colour & ~0xFF) | 0x10;
    bright = (colour & ~0xFF) | noise;
    sub_145CE0(30, cy, cx - HALF_LENS, cy, bright, dim);
    sub_145CE0(dword_4E8CF0 - 30, cy, cx + HALF_LENS, cy, bright, dim);
    sub_145CE0(cx, MAP_TOP, cx, cy - HALF_LENS_HEIGHT, bright, dim);
    sub_145CE0(cx, dword_7E71C8->height + dword_7E71C8->y0 - 30, cx, cy + HALF_LENS_HEIGHT, bright, dim);
    sub_145890((int)((float)(dword_4E8CF0 - 30) - MAP_WIDTH), MAP_TOP, dword_4E8CF0 - 30, (unsigned int)(MAP_HEIGHT + MAP_TOP), 0x36474A3F);

    sub_19D70(2);
    /* two rulers that move as the player turns, bright in the middle */
    {
        int turn, u;

        x0 = dword_4E8CF0 / 15 + 50;
        x1 = dword_4E8CF0 - dword_4E8CF0 / 15 - 50;
        y0 = dword_7E71C8->y0 - dword_7E71C8->height / 10 + dword_7E71C8->height - 30;
        y1 = dword_7E71C8->y0 + dword_7E71C8->height - 30;
        turn = (int)dword_7B0C7C->unk100 / 2;

        sub_1ED50(texGetId(298));
        tall = g_texTable->info[texGetId(298)].height;
        u = (turn % g_texTable->info[texGetId(298)].width) * 16;
        SHADED_RECT(x0, y0, (x0 + x1) / 2, y1, u, 0, u + (x1 - x0) * 4, tall * 16, 0x4A4736, 0x7F4A4736);
        SHADED_RECT((x0 + x1) / 2, y0, x1, y1, u + (x1 - x0) * 4, 0, u + (x1 - x0) * 8, tall * 16, 0x7F4A4736, 0x4A4736);
    }
    {
        int turn, u;

        x0 = (int)(MAP_WIDTH + 50.0f);
        x1 = (int)((float)(dword_4E8CF0 - 30) - MAP_WIDTH - 20.0f);
        y1 = dword_7E71C8->height / 10 + dword_7E71C8->y0 + 30;
        y0 = MAP_TOP;
        turn = (int)dword_7B0C7C->unk100 * 2;

        sub_1ED50(texGetId(299));
        tall = g_texTable->info[texGetId(299)].height;
        u = (turn % g_texTable->info[texGetId(299)].width) * 16;
        SHADED_RECT(x0, y0, (x0 + x1) / 2, y1, u, 0, u + (x1 - x0) * 8, tall * 16, 0x4A4736, 0x7F4A4736);
        SHADED_RECT((x0 + x1) / 2, y0, x1, y1, u + (x1 - x0) * 8, 0, u + (x1 - x0) * 16, tall * 16, 0x7F4A4736, 0x4A4736);
    }

    /* a ring in the middle of the view, one round the lens, lines over everything */
    width = g_texTable->info[texGetId(206)].width;
    sub_1ED50(texGetId(206));
    width <<= 4;
    sub_1F090(dword_4E8CF0 / 2 - HALF_LENS, dword_7E71C8->y0 - HALF_LENS + dword_7E71C8->height / 2, HALF_LENS + dword_4E8CF0 / 2, HALF_LENS + dword_7E71C8->y0 + dword_7E71C8->height / 2,
              0, 0, width, width, 0x36474A1F);
    sub_1F090(cx - HALF_LENS, cy - HALF_LENS, HALF_LENS + cx, HALF_LENS + cy, 0, 0, width, width, colour | 0x60);
    sub_1ED50(texGetId(297));
    texGetId(297);
    sub_19D70(1);
    sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 0, 0, dword_7E71C8->width << 4, dword_7E71C8->height << 3, 127);
    if (dword_78D000) {
        float size;
        int u, v;

        sub_1ED50(texGetId(822));
        width = g_texTable->info[texGetId(822)].width;
        sub_19D70(1);
        size = (float)width;
        u = ((unsigned int)(RANDOM() * size) & ~1) << 4;
        v = ((unsigned int)(RANDOM() * size) & ~1) << 4;
        sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, u, v,
                  u + (dword_7E71C8->width << 4), v + (dword_7E71C8->height << 3), 0x36474A4F);
    }
}
