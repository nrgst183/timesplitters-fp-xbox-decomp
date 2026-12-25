/* the small screen on a gun: a radar or a view, with noise while it starts; 0x34BB20 - 0x34DE50 (names are guesses) */
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "texture.h"
#include "drawcalls.h"
#include "nearby.h"
#include "model.h"
#include "screen.h"

/* a speck of the noise that flies to its place in the picture, 32 bytes */
typedef struct Speck {
    float x, y;                 /* 0x00 0 to 1 */
    float fromX, fromY;         /* 0x08 it comes from below */
    float toX, toY;             /* 0x10 */
    float time;                 /* 0x18 below 0: waits */
    float length;               /* 0x1C 1 to 3 seconds */
} Speck;
ASSERT_SIZE(Speck, 32);

static int   dword_7676B8;                  /* state: 0 off, 1 noise, 2 on */
static float dword_7676BC, dword_7676C0, dword_7676C4;
static int  *dword_7676C8;                  /* where the number of the texture goes */
static float dword_7676CC, dword_7676D0, dword_7676D4;
static float dword_7676D8, dword_76A8E8;    /* per second: of dword_7676C4 and dword_7676D0 */
static int   dword_7676E0;                  /* 0 to 2 */
static int   dword_7676DC;                  /* kind of picture: 1 the radar, 2 a view */
extern Speck dword_7676E8[400];
extern CameraDef unk_535428;

void sub_349600(int player, int flags, int a3, int x, int y, int width, int height, float range);
int  sub_3496D0(int player);
void sub_349710(int player);

void sub_34BB20(void)
{
    int i;

    for (i = 0; i < 400; i++) {
        float amount;

        dword_7676E8[i].toX = (float)(int)((unsigned int)i % 20) * 0.052631579f;
        dword_7676E8[i].toY = (float)(int)((unsigned int)i / 20) * 0.052631579f;
        amount = sub_153BD0() * 0.5f;
        if (localRand() & 1)
            dword_7676E8[i].fromX = 1.0f - (1.0f - dword_7676E8[i].toY) * amount;
        else
            dword_7676E8[i].fromX = (1.0f - dword_7676E8[i].toY) * amount;
        dword_7676E8[i].fromY = 1.1f;
        dword_7676E8[i].time = -(sub_153BD0() * (amount * 2.0f));
        dword_7676E8[i].length = sub_153BD0() * 2.0f + 1.0f;
    }
}

/* the specks fly to their places. 1 while one is on its way */
int sub_34BBF0(void)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    int moving = 0;
    int i;

    for (i = 0; i < 400; i++) {
        Speck *s = &dword_7676E8[i];

        s->time += dt;
        if (s->time < s->length) {
            moving = 1;
            if (s->time >= 0.0f) {
                float part = s->time / s->length;

                part *= part;
                s->x = s->fromX * (1.0f - part) + s->toX * part;
                s->y = s->fromY * (1.0f - part) + s->toY * part;
            }
        }
    }
    return moving;
}

void sub_34C0D0(int *target, int kind)
{
    dword_7676DC = kind;
    dword_7676C8 = target;
}

#define SINE(angle) dword_7A38A0[(int)((angle) * 325.94931f + 0.5f) & 0x7FF]

/* draws the picture into a part of the target: a wave that goes up through it, the colour behind it, four bars that roll down, lines,
   and while it starts the specks from (fromX, fromY).
   The original takes x + height for the lower edge, in the picture behind the wave, the coloured one and the lines: right only where x is y.
   NONMATCHING: the edges of the bars are turned to float inside the loop over the bars in the original, before it in ours. A counted loop
   (`for (j = 0; j < times; j++)`) puts them inside, but costs a register and 4 bytes of frame; 35 forms. Differential test INCOMPLETE (9, 3, 7 runs the same with seeds 1, 77, 5303, none different, 1% executed);
   on made-up valid records 400 runs the same, 99% of the code (evidence, not a verdict) */
void sub_34C0F0(int x, int y, int width, int height, int fromX, int fromY, unsigned int colour)
{
    int filter, blend, texture, texWidth, texHeight, barColour, i;
    float roll, scroll;

    if (!dword_7676B8)
        return;
    filter = sub_19D70(1);
    blend = sub_19650(0);
    if (dword_7676C4 > 0.0f) {
        float shift[9];
        float strip = height * 0.125f;

        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
        sub_1ED50(-6);
        sub_1F090(fromX, fromY, fromX + width, fromY + height, x * 16, y * 16, (x + width) * 16, (x + height) * 16, 0x8080807F);
        for (i = 0; i < 9; i++) {
            float phase = (1.0f - i * 0.125f) + (dword_7676C4 * 2.0f - 1.0f);

            shift[i] = 0.0f;
            if (phase > 0.0f && 1.0f - phase > 0.0f)
                shift[i] = SINE(phase * 6.2831855f) * (1.0f - phase);
        }
        for (i = 0; i < 8; i++) {
            float top = i * strip, bottom = (i + 1) * strip;
            float left0 = shift[i] * width, right0 = width + left0 > width ? width : width + left0;
            float left1 = shift[i + 1] * width, right1 = width + left1 > width ? width : width + left1;

            sub_1C140(0.0f, left0, y + top, right0, y + top, left1, y + bottom, right1, y + bottom,
                      (int)(fromX * 16.0f), (int)((fromY + top) * 16.0f), (int)((fromX + width) * 16.0f), (int)((fromY + top) * 16.0f),
                      (int)(fromX * 16.0f), (int)((fromY + bottom) * 16.0f), (int)((fromX + width) * 16.0f), (int)((fromY + bottom) * 16.0f),
                      0x7F808080, 0x7F808080, 0x7F808080, 0x7F808080);
        }
    }
    if (colour & 0xFF) {
        sub_1ED50(-6);
        sub_1F090(x, y, x + width, y + height, x * 16, y * 16, (x + width) * 16, (x + height) * 16, colour);
    }
    roll = (dword_7DE318 % 130) * (1.0f / 130.0f);
    barColour = ((int)(sub_153BD0() * 10.0f) & 0xFF) | 0x7F7F4600;
    for (i = 0; i < 4; i++) {
        float top = i * 0.25f + roll, bottom = top + 0.075f;
        int times = 1;

        if (top > 1.0f) {
            top -= 1.0f;
            bottom -= 1.0f;
        } else if (bottom > 1.0f)
            times = 2;
        do {
            sub_1A2E0((float)x, height * top + y, (float)(x + width), height * bottom + y, barColour);
            top -= 1.0f;
            bottom -= 1.0f;
        } while (--times);
    }
    texture = texGetId(291);
    texWidth = g_texTable->info[texture].width * 16;
    texHeight = g_texTable->info[texture].height * 16;
    scroll = (dword_7DE318 % 128) * (1.0f / 128.0f);
    sub_1ED50(texture);
    sub_1F090(x, y, x + width, x + height, 0, (int)(texHeight * scroll * 16.0f), (int)(texWidth * 32.0f), (int)((scroll + 1.0f) * texHeight * 16.0f), 0x7F64640A);
    if (dword_7676B8 == 2 || dword_7676B8 == 3) {
        int frame = (dword_7676B8 == 3 ? 0 : 0x7F) | 0x7F7F7F00;
        int midX, midY;

        sub_1ED60(3);
        texture = texGetId(662);
        texWidth = g_texTable->info[texture].width * 16;
        texHeight = g_texTable->info[texture].height * 16;
        sub_1ED50(texture);
        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
        sub_19D70(14);
        midX = x + (width >> 1);
        midY = y + (height >> 1);
        sub_1F090(x, y, midX, midY, 0, 0, texWidth, texHeight, frame);
        sub_1F090(midX, y, x + width, midY, texWidth, 0, 0, texHeight, frame);
        sub_1F090(x, midY, midX, y + height, 0, texHeight, texWidth, 0, frame);
        sub_1F090(midX, midY, x + width, y + height, texWidth, texHeight, 0, 0, frame);
    } else if (dword_7676B8 == 1) {
        float halfWidth = width * (1.0f / 12.0f), halfHeight = height * (1.0f / 12.0f);
        int midX, midY;

        texture = texGetId(655);
        texWidth = g_texTable->info[texture].width * 16;
        texHeight = g_texTable->info[texture].height * 16;
        sub_1A010(fromX, fromY, fromX + width, fromY + height);
        sub_1EFB0(fromX, fromY, fromX + width, fromY + height, 0x7F);
        sub_19D70(2);
        sub_1ED50(texture);
        for (i = 0; i < 400; i++) {
            Speck *s = &dword_7676E8[i];

            if (s->time >= 0.0f) {
                float atX = s->x * width + fromX, atY = height * s->y + fromY;

                if (s->y < 1.0f)
                    sub_1F090((int)(atX - halfWidth), (int)(atY - halfHeight), (int)(atX + halfWidth), (int)(atY + halfHeight), 0, 0, texWidth, texHeight, 0x7F7F7F7F);
            }
        }
        texture = texGetId(661);
        sub_19D70(11);
        sub_1ED60(1);
        texWidth = g_texTable->info[texture].width * 16;
        texHeight = g_texTable->info[texture].height * 16;
        sub_1ED50(texture);
        midY = fromY + (height >> 1);
        midX = fromX + (width >> 1);
        sub_1F090(fromX, fromY, midX, midY, 0, 0, texWidth, texHeight, 0x7F7F7F87);
        sub_1F090(midX, fromY, fromX + width, midY, texWidth, 0, 0, texHeight, 0x7F7F7F87);
        sub_1F090(fromX, midY, midX, fromY + height, 0, texHeight, texWidth, 0, 0x7F7F7F87);
        sub_1F090(midX, midY, fromX + width, fromY + height, texWidth, texHeight, 0, 0, 0x7F7F7F87);
        sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
        sub_19D70(14);
        sub_1FFA0(-6, 2, -6, 2, x, y, x + width, y + height, fromX, fromY);
    }
    sub_19D70(filter);
    sub_19650(blend);
    sub_1ED60(1);
}

void sub_34CA50(void)
{
    sub_34C0F0(0, 0, 256, 256, 256, 0, 0x64641B3C);
    sub_1A0D0(15, 256, 0, 512, 256, 0);
    sub_1ED60(1);
}


/* a strip of light over the picture, 16 bytes */
typedef struct Band {
    float x, height, width;     /* 0x00 parts of the picture */
    float way;                  /* 0x0C 1 or -1: which way the sparks run round it */
} Band;
ASSERT_SIZE(Band, 16);

/* a corner of the picture, 28 bytes */
typedef struct ScreenCorner {
    Vec3  pos;
    float unk0C;
    float u, v;                 /* 0x10 */
    int   colour;               /* 0x18 */
} ScreenCorner;
ASSERT_SIZE(ScreenCorner, 28);

extern Band  dword_5354E8[3];
static float dword_535518[6] = { 0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 1.0f };   /* where the beams meet the picture, 0 to 1 */
static ScreenCorner dword_76A8F0[4];


#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) >> 16) | ((c) & 0xFF0000)) >> 8))

#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }
#define PUT_CORNER(at, colour, u, v) \
{ \
    PUT_FLOAT((at).x) \
    PUT_FLOAT((at).y) \
    PUT_FLOAT((at).z) \
    PUT_INT(SWAP_COLOUR(colour)) \
    PUT_FLOAT(u) \
    PUT_FLOAT(v) \
}

/* the picture in the space of the gun: 0.18 wide and 0.16 high round (0, 0.255) */
#define HALF_WIDTH  0.09f
#define MIDDLE      0.255f
#define HALF_HEIGHT 0.08f
#define TOP         (MIDDLE + HALF_HEIGHT)
#define BOTTOM      (MIDDLE - HALF_HEIGHT)
#define WIDTH       (HALF_WIDTH * 2.0f)

/* a place on the picture, from the corner at the top left: along and down in parts of it, and in front of it */
static __inline void screenPlace(Vec3 *out, float along, float down, float front)
{
    Vec3 side, below, normal;
    float top = TOP, bottom = BOTTOM;

    side.x = WIDTH;
    side.y = 0.0f;
    side.z = 0.0f;
    below.x = 0.0f;
    below.y = bottom - top;
    below.z = 0.0f;
    normal.x = side.y * below.z - side.z * below.y;
    normal.y = side.z * below.x - side.x * below.z;
    normal.z = side.x * below.y - side.y * below.x;
    out->x = side.x * along + below.x * down + normal.x * front - HALF_WIDTH;
    out->y = side.y * along + below.y * down + normal.y * front + top;
    out->z = side.z * along + below.z * down + normal.z * front;
}

/* sine and cosine of an angle in radians from the table, as in screenText.c */
static __inline float tableCos(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[((int)(angle + 0.5f) + 512) & 2047];
}

static __inline float tableSin(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[(int)(angle + 0.5f) & 2047];
}

/* half a side of a strip of light */
#define HALF_SIDE(side) ((side) * 0.5f)

/* the picture hangs over the gun: beams from the muzzle to its upper edge, the picture, its disturbances, strips of light and sparks. world: not used.
   HALF_SIDE is a guess: without its brackets two sums at the edges of a strip add the other way round (0x34D849 to 0x34D868).
   The half between two beams is no side of a strip and stays plain: with the macro there too the function does not match. */
void sub_34CAA0(float *world, float *local, Vec3 *pos)
{
    if (dword_7676B8) {
        int texture = *dword_7676C8;
        float phase = (dword_7DE318 % 240) * 0.0041666669f;
        Vec4 a, b, c, d, at;
        Vec4 beam[6];
        Mtx projection;
        int blend, filter, glow, i, k, n;

        a.x = -HALF_WIDTH;
        a.y = TOP;
        a.z = 0.0f;
        matTransformPoint(local, (Vec3 *)&a);
        b.x = HALF_WIDTH;
        b.y = TOP;
        b.z = 0.0f;
        matTransformPoint(local, (Vec3 *)&b);
        c.x = -HALF_WIDTH;
        c.y = BOTTOM;
        c.z = 0.0f;
        matTransformPoint(local, (Vec3 *)&c);
        d.x = HALF_WIDTH;
        d.y = BOTTOM;
        d.z = 0.0f;
        matTransformPoint(local, (Vec3 *)&d);
        blend = sub_19650(2);
        sub_1C6F0(&unk_7A5900);
        sub_1B73F0(&projection);
        sub_1C5D0(&projection);
        filter = sub_19D70(2);
        for (i = 0; i < 6; i++) {
            beam[i].x = ((dword_535518[i] - 0.5f) * WIDTH - pos->x) * dword_7676D4 + pos->x;
            beam[i].y = (0.247f - pos->y) * dword_7676D4 + pos->y;
            beam[i].z = 0.0f;
            matTransformPoint(local, (Vec3 *)&beam[i]);
        }
        for (k = 0; k < 2; k++) {
            int picture = k == 0 ? texGetId(0) : texture;
            unsigned int colour = k ? 0x7F7F5764 : 0x7F616B0A;

            sub_1CD90(3, 146, 0, 15, picture);
            for (i = 0; i < 5; i++) {
                PUT_CORNER(*pos, colour, (dword_535518[i + 1] - dword_535518[i]) * 0.5f + dword_535518[i], phase)
                PUT_CORNER(beam[i], 0x7F616B00, dword_535518[i], phase)
                PUT_CORNER(beam[i + 1], 0x7F616B00, dword_535518[i + 1], phase)
            }
            sub_1D380();
        }
        sub_19D70(2);
        sub_1F0F0(texture, (Vec3 *)&a, (Vec3 *)&b, (Vec3 *)&c, (Vec3 *)&d, 0xFF7F7F7F, 0xFF7F7F7F, 0xFF7F7F7F, 0xFF7F7F7F, 0.0f, 0.0f, 1.0f, 1.0f);

        if (dword_7676C4 > 0.0f || dword_7676BC > 0.0f) {
            float scaleX = 1.0f, scaleY = 1.0f;
            float moveX = dword_7676BC * 0.05f, moveY = dword_7676BC * -0.05f;
            float alpha = 1.0f - dword_7676C4;
            unsigned int colour;
            int x, y;

            if (dword_7676C4 > 0.0f) {
                if (dword_7676E0 == 0)
                    scaleY = dword_7676C4 + 1.0f;
                else
                    scaleX = dword_7676C4 + 1.0f;
            } else
                alpha = dword_7676BC;
            y = 0;
            colour = ((unsigned int)(alpha * 200.0f) << 24) | 0x7F7F7F;
            for (; y < 2; y++) {
                float down = (y - 0.5f) * scaleY + moveY + 0.5f;

                for (x = 0; x < 2; x++) {
                    float along = (x - 0.5f) * scaleX + moveX + 0.5f;
                    ScreenCorner *corner = &dword_76A8F0[y * 2 + x];

                    screenPlace(&corner->pos, along, down, 0.0f);
                    matTransformPoint(local, &corner->pos);
                    corner->u = (float)x;
                    corner->v = (float)y;
                    corner->colour = colour;
                }
            }
            sub_1F0F0(texture, &dword_76A8F0[0].pos, &dword_76A8F0[1].pos, &dword_76A8F0[2].pos, &dword_76A8F0[3].pos,
                      dword_76A8F0[0].colour, dword_76A8F0[1].colour, dword_76A8F0[2].colour, dword_76A8F0[3].colour,
                      dword_76A8F0[0].u, dword_76A8F0[0].v, dword_76A8F0[3].u, dword_76A8F0[3].v);
        }

        sub_19650(0);
        glow = texGetId(285);
        sub_1ED50(glow);
        for (i = 0; i < 3; i++) {
            float y0 = 0.5f - HALF_SIDE(dword_5354E8[i].height), x0 = dword_5354E8[i].x - HALF_SIDE(dword_5354E8[i].width);
            float y1 = y0 + dword_5354E8[i].height, x1 = x0 + dword_5354E8[i].width;
            unsigned int colour = ((unsigned int)(unsigned char)(sub_153BD0() * dword_7676D4 * 27.0f) << 24) | 0x467F7F;
            Vec3 side, below, p1, p2, p3;

            side.x = b.x - a.x;
            side.y = b.y - a.y;
            side.z = b.z - a.z;
            below.x = c.x - a.x;
            below.y = c.y - a.y;
            below.z = c.z - a.z;
            at.x = side.x * y0 + below.x * x0 + a.x;
            at.y = side.y * y0 + below.y * x0 + a.y;
            at.z = side.z * y0 + below.z * x0 + a.z;
            p1.x = side.x * y1 + below.x * x0 + a.x;
            p1.y = side.y * y1 + below.y * x0 + a.y;
            p1.z = side.z * y1 + below.z * x0 + a.z;
            p2.x = below.x * x1 + side.x * y0 + a.x;
            p2.y = below.y * x1 + side.y * y0 + a.y;
            p2.z = below.z * x1 + side.z * y0 + a.z;
            p3.x = below.x * x1 + side.x * y1 + a.x;
            p3.y = below.y * x1 + side.y * y1 + a.y;
            p3.z = below.z * x1 + side.z * y1 + a.z;
            sub_1F0F0(glow, (Vec3 *)&at, &p1, &p2, &p3, colour, colour, colour, colour, 0.0f, 0.0f, 1.0f, 1.0f);
        }
        for (i = 0; i < 3; i++) {
            float round = (dword_7DE318 % 60) * 0.016666668f;

            if (dword_5354E8[i].way < 0.0f)
                round = 1.0f - round;
            for (n = 0; n < 4; n++) {
                float part = n * 0.25f;
                float fade = dword_5354E8[i].way > 0.0f ? part : 1.0f - part;
                float turn = (n * 0.02f + round) * 6.2831855f;
                float radius = HALF_SIDE(dword_5354E8[i].height);
                float along = tableCos(turn) * radius + 0.5f;
                float front = tableSin(turn) * radius;
                float down = dword_5354E8[i].x - front * 0.1f;
                unsigned int colour = ((unsigned int)(fade * dword_7676D4 * 80.0f) << 24) | 0x28467F;

                screenPlace((Vec3 *)&at, along, down, front);
                matTransformPoint(local, (Vec3 *)&at);
                sub_107B60(texGetId(655), (Vec3 *)&at, 2.15f, 2.15f, 0.0f, colour, 0);
            }
        }
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        sub_1C5D0((Mtx *)dword_7B0CC0->mtx204);
        sub_19D70(filter);
        sub_19650(blend);
    }
}

int sub_34DD10(void)
{
    return dword_7676B8;
}

void sub_34DD20(int state)
{
    dword_7676B8 = state;
    dword_7676C0 = 0.0f;
    switch (state) {
    case 0:
        dword_7676D4 = 0.0f;
        dword_7676CC = 0.0f;
        dword_7676C4 = 0.0f;
        dword_7676D0 = 0.0f;
        dword_7676BC = 0.0f;
        if (dword_7676DC == 1)
            sub_349710(dword_7B0C7C->controller);
        else if (dword_7676DC == 2)
            sub_C9C90();
        if (dword_7676C8)
            *dword_7676C8 = -1;
        break;
    case 1:
        *dword_7676C8 = -1;
        sub_34BB20();
        if (dword_7676DC == 1) {
            sub_349600(dword_7B0C7C->controller, 1, 1, 0, 0, 128, 128, 60.0f);
            *dword_7676C8 = sub_3496D0(dword_7B0C7C->controller);
        } else if (dword_7676DC == 2) {
            *dword_7676C8 = sub_C9B50();
            sub_CC170(&unk_535428, 0.0f, 0);
            sub_C9C00(sub_34CA50);
        }
        break;
    case 2:
        dword_7676D4 = 1.0f;
        break;
    }
}

/* every tick: the noise at the start and the end, and the disturbances while it is on */
void sub_34DE50(void)
{
    float dt;

    if (!dword_7676B8)
        return;
    dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    dword_7676C0 += dt;
    if (dword_7676C4 > 0.0f) {
        dword_7676C4 += dword_7676D8 * dt;
        if (dword_7676C4 >= 1.0f)
            dword_7676C4 = 0.0f;
    }
    dword_7676BC *= 0.9f;
    if (dword_7676BC < 0.1f)
        dword_7676BC = 0.0f;
    if (dword_7676D0 > 0.0f) {
        dword_7676D0 += dword_76A8E8 * dt;
        if (sub_153BD0() < dword_4E794C * 0.07f)
            dword_7676BC = sub_153BD0() * 0.7f + 0.3f;
        if (dword_7676D0 >= 1.0f)
            dword_7676D0 = 0.0f;
    }
    switch (dword_7676B8) {
    case 1: {
        int running = sub_34BBF0();

        if (dword_7676C0 >= 1.0f && !running) {
            dword_7676B8 = 2;
            dword_7676C0 = 0.0f;
            dword_7676D4 = 1.0f;
        }
        break;
    }
    case 3:
        if (dword_7676C0 >= 1.0f)
            sub_34DD20(0);
        break;
    }
    switch (dword_7676B8) {
    case 1:
        dword_7676D4 = dword_7676C0;
        if (dword_7676D4 > 1.0f)
            dword_7676D4 = 1.0f;
        break;
    case 2:
        if (sub_153BD0() < dword_4E794C * 0.006f) {
            int kind = (unsigned int)localRand() % 3;

            switch (kind) {
            case 0:
            case 1:
                if (dword_7676C4 == 0.0f && dword_7676D0 == 0.0f) {
                    dword_76A8E8 = 1.0f / (sub_153BD0() * 2.0f + 0.5f);
                    dword_7676D0 = (1.0f / dword_4E8CEC) * dword_76A8E8;
                }
                break;
            case 2:
                if (dword_7676C4 == 0.0f && dword_7676D0 == 0.0f) {
                    dword_7676D8 = 2.0f;
                    dword_7676C4 = (1.0f / dword_4E8CEC) * dword_7676D8;
                    dword_7676E0 = (unsigned int)localRand() % 3;
                }
                break;
            }
        }
        break;
    case 3:
        dword_7676D4 = 1.0f - dword_7676C0;
        if (dword_7676D4 < 0.0f)
            dword_7676D4 = 0.0f;
        break;
    }
}
