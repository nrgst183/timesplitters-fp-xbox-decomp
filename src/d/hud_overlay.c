/* Per-player screen overlays (damage flashes, fades): 0x1D8 bytes for each view. */
#include "effects.h"
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "hud.h"
#include "heat.h"
#include "texture.h"
#include "maths.h"
#include "random.h"
#include "level.h"
#include "system.h"
#include "sound.h"
#include "rooms.h"
#include "screen.h"
#include "text.h"
#include "model.h"
#include "net.h"
#include "propparts.h"
#include "uicalls.h"
#include <math.h>
#include <string.h>
#include "drawcalls.h"
#include "animcalls.h"
#include "drawstate.h"

extern Overlay g_overlays[];
extern int dword_739D48;

Overlay *overlayGet(int player)
{
    return &g_overlays[player];
}

Overlay *overlayCurrent(void)
{
    return &g_overlays[dword_7B0CC0->num];
}

/* append three floats to the push buffer */
void pushFloat3(float a, float b, float c)
{
    *g_vtxOut = a;
    g_vtxOut++;
    *g_vtxOut = b;
    g_vtxOut++;
    *g_vtxOut = c;
    g_vtxOut++;
}

void sub_FA360(int player, int a)
{
    g_overlays[player].unk1B0 = a;
}

void overlaySetAlpha(int player, float alpha)
{
    g_overlays[player].alpha = (int)(alpha * 127.0f);
    dword_739D48 = 1;
}

void sub_FA470(int a)
{
    int b = sub_19650(0);
    int c = sub_19D70(3);
    sub_FA3B0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 951, a);
    sub_19650(b);
    sub_19D70(c);
}

void sub_FA4C0(int a)
{
    int b = sub_19650(0);
    int c = sub_19D70(3);
    sub_FA3B0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 822, a);
    sub_19650(b);
    sub_19D70(c);
}

void sub_FAC30(int player)
{
    Overlay *o = &g_overlays[player];
    if (!o->unk1A8 || o->unk1AC > 0.9f) {
        o->unk1AC = 0.0f;
        o->unk1A8 = 1;
    }
}

void overlayAddFlash(int player, Vec3 *dir, Vec3 *unused)
{
    Overlay *o = overlayGet(player);
    Flash *f;
    int i;

    for (i = 0; i < 5; i++) {
        f = &o->flashes[i];
        if (!f->type)
            goto add;
    }
    return;
add:
    f->time = 0.0f;
    f->type = 5;
    f->duration = 0.4f;
    f->dir.x = dir->x;
    f->dir.y = dir->y;
    f->dir.z = dir->z;
}

void sub_FD7E0(Overlay *o)
{
    if (byte_7DE455 == 10 && (dword_79094C == 11 || dword_79094C == 17 || dword_79094C == 5 || dword_79094C == 26)
        && o->unk1C0 != 3) {
        o->unk1B8 *= 0.55f;
        o->unk1C0 = 3;
    }
}

/* the picture of the screen drawn over the view again, with a weight */
void sub_F90D0(unsigned int alpha)
{
    int colour = (alpha << 24) | 0x7F7F7F;
    int filter, blend;

    sub_1ED50(-6);
    filter = sub_19D70(2);
    blend = sub_19650(0);
    sub_1FB40((float)dword_7E71C8->x0, (float)dword_7E71C8->y0, (float)dword_7E71C8->x1, (float)dword_7E71C8->y1, 1.0f, dword_7E71C8->x0 * 16,
              dword_7E71C8->y0 * 16, dword_7E71C8->x1 * 16, dword_7E71C8->y1 * 16, colour, colour, colour, colour);
    sub_19650(blend);
    sub_19D70(filter);
}

void sub_F9180(int mode, unsigned int blue, int green, int red, int alpha)
{
    int colour = (((((alpha << 9) | (red & 0x1FE)) << 8) | (green & 0x1FE)) << 7) | ((blue >> 1) & 0xFF);
    int filter, blend;

    sub_1ED50(-6);
    blend = sub_19650(0);
    filter = sub_19D70(mode);
    sub_1FB40((float)dword_7E71C8->x0, (float)dword_7E71C8->y0, (float)dword_7E71C8->x1, (float)dword_7E71C8->y1, 1.0f, dword_7E71C8->x0 * 16,
              dword_7E71C8->y0 * 16, dword_7E71C8->x1 * 16, dword_7E71C8->y1 * 16, colour, colour, colour, colour);
    sub_19650(blend);
    sub_19D70(filter);
}

/* four vertices: place, colour, texture coordinates */
void sub_F9250(Vec3 *p0, int c0, float u0, float v0, Vec3 *p1, int c1, float u1, float v1, Vec3 *p2, int c2, float u2, float v2, Vec3 *p3, int c3,
               float u3, float v3)
{
#define VERTEX(p, c, u, v) \
    *g_vtxOut = (p)->x; g_vtxOut++; *g_vtxOut = (p)->y; g_vtxOut++; *g_vtxOut = (p)->z; g_vtxOut++; \
    *(int *)g_vtxOut = (c); g_vtxOut++; *g_vtxOut = (u); g_vtxOut++; *g_vtxOut = (v); g_vtxOut++;

    VERTEX(p0, c0, u0, v0)
    VERTEX(p1, c1, u1, v1)
    VERTEX(p2, c2, u2, v2)
    VERTEX(p3, c3, u3, v3)
#undef VERTEX
}

/* fading copies of the view to its left and right */
void sub_F9CB0(int count, unsigned int colour, float step)
{
    int blend = sub_19650(0);
    int filter = sub_19D70(1);
    int i;

    sub_1ED50(-6);
    for (i = 1; i < count; i++) {
        int c = (int)((1.0f - (float)i / (float)count) * (float)(int)(colour & 0xFF)) | (colour & 0xFFFFFF00);

        sub_1F090((int)((float)dword_7E71C8->x0 - (float)i * step), dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, dword_7E71C8->x0 * 16,
                  dword_7E71C8->y0 * 16, dword_7E71C8->x1 * 16, dword_7E71C8->y1 * 16, c);
        sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, (int)((float)dword_7E71C8->x1 + (float)i * step), dword_7E71C8->y1, dword_7E71C8->x0 * 16,
                  dword_7E71C8->y0 * 16, dword_7E71C8->x1 * 16, dword_7E71C8->y1 * 16, c);
    }
    sub_19650(blend);
    sub_19D70(filter);
}

static __inline Flash *flashFindFree(int player)
{
    Overlay *o = &g_overlays[player];
    int i;

    for (i = 0; i < 5; i++) {
        Flash *f = &o->flashes[i];

        if (!f->type)
            return f;
    }
    return 0;
}

/* a flash of type 1 that the player sees from a direction */
void sub_FA540(int player, Vec3 *pos, Vec3 *dir, float a)
{
    Flash *f = flashFindFree(player);
    Vec3 v;

    if (f) {
        f->type = 1;
        f->dir.x = pos->x;
        f->dir.y = pos->y;
        f->dir.z = pos->z;
        v.x = dir->x * 0.15f;
        v.y = dir->y * 0.15f;
        v.z = dir->z * 0.15f;
        f->dir.x = f->dir.x + v.x;
        f->dir.y = f->dir.y + v.y;
        f->dir.z = f->dir.z + v.z;
        f->unk18.x = dword_7B0CC0->unk334.x * -1.0f;
        f->unk18.y = dword_7B0CC0->unk334.y * -1.0f;
        f->unk18.z = dword_7B0CC0->unk334.z * -1.0f;
        f->time = 0.0f;
        f->duration = 1.5f;
        f->unk24 = a;
    }
}

/* a flash of type 3, at most two of them */
void sub_FAC70(int player, Vec3 *pos, Vec3 *dir, float a, float seconds)
{
    Overlay *o = &g_overlays[player];
    Flash *f = flashFindFree(player);
    int i, n = 0;
    Vec3 v;

    for (i = 0; i < 5; i++)
        if (o->flashes[i].type == 3)
            n++;
    if (f && n < 2) {
        f->type = 3;
        f->dir.x = pos->x;
        f->dir.y = pos->y;
        f->dir.z = pos->z;
        v.x = dir->x * 0.15f;
        v.y = dir->y * 0.15f;
        v.z = dir->z * 0.15f;
        f->dir.x = f->dir.x + v.x;
        f->dir.y = f->dir.y + v.y;
        f->dir.z = f->dir.z + v.z;
        f->unk18.x = dir->x;
        f->unk18.y = dir->y;
        f->unk18.z = dir->z;
        f->time = 0.0f;
        f->duration = seconds * 3.0f;
        f->unk24 = a;
    }
}


/* a flash of type 4 where a place before pos is on the screen; its only caller 0x1C8010 pushes a fifth word that is never read */
void sub_FB970(int player, Vec3 *pos, Vec3 *dir, float a, float unused)
{
    Vec3   v;
    Vec4   at;
    Flash *f;

    v.x = dir->x * 0.25f;
    v.y = dir->y * 0.25f;
    v.z = dir->z * 0.25f;
    v.x = pos->x + v.x;
    v.y = pos->y + v.y;
    v.z = pos->z + v.z;
    if (worldToScreen(&v.x, &at.x, 1) != 2 && at.w > 0.0f && at.w < 1.0f) {
        f = flashFindFree(player);
        if (f) {
            f->type = 4;
            f->x = at.x;
            f->y = at.y;
            *(float *)&f->unk30 = at.z;
            f->time = 0.0f;
            f->duration = a * 0.25f + 0.5f;
            f->unk24 = a;
        }
    }
}

/* television snow: a rectangle covered with squares of a random part of a texture */
/* NONMATCHING: one instruction, the lea at 0xFA425: the original adds size to y, ours y to size; the sum is the same. It matches with a second name for size
   (`int step = size;`) in the loops and in the two sums. A copy without a use of its own does not go in */
void sub_FA3B0(int x0, int y0, int x1, int y1, int texture, int colour)
{
    int id = texGetId(texture);
    unsigned short size = g_texTable->info[id].width;
    int scale = size * 16;
    int x, y;

    sub_1ED50(id);
    for (x = x0; x < x1; x += size) {
        for (y = y0; y < y1; y += size) {
            int u, v;

            u = (localRand() & (size - 1)) * 16;
            v = (localRand() & (size - 1)) * 16;
            sub_1F090(x, y, x + size, y + size, u, v, u + scale, v + scale, colour);
        }
    }
}

/* copies of the picture between two rows, moved sideways in waves */
void sub_F9B10(void)
{
    Overlay *o = overlayCurrent();

    if (o->left < o->right) {
        float time = (1.0f / dword_4E8CEC) * dword_7DE318;
        int y;

        sub_19650(8);
        sub_19D70(1);
        sub_1ED50(-6);
        sub_1ED50(-6);
        for (y = o->top; y < o->bottom; y += 2) {
            float f = (float)y / (float)dword_7E71C8->height;
            float slow = dword_7A38A0[(int)((f * 1.25f + time * 5.9690261f) * 325.94931f + 0.5f) & 0x7FF] * 3.0f;
            float fast = dword_7A38A0[(int)((f * 5.0f + time * 3.926991f) * 325.94931f + 0.5f) & 0x7FF] * 3.0f;
            int shift = (int)((slow + fast) * 4.0f);

            sub_1F090(o->left + shift, y, o->right + shift, y + 2, o->left * 16, (y + 1) * 16, o->right * 16, (y + 1) * 16 + 32,
                      0x7F7F7F7F);
        }
        sub_19650(0);
    }
}

/* the picture made small and drawn again larger, a number of times */
void sub_FA190(int count, int size, int flag, float x0, float y0, float x1, float y1, float dx0, float dy0, float dx1, float dy1, int colour)
{
    unsigned int c = (colour & ~0xFF) | 0x7F;
    unsigned int abgr = (((c << 16) | (c & 0xFF00)) << 8) | (((c >> 16) | (c & 0xFF0000)) >> 8);
    int w = (int)((x1 - x0) / (float)size);
    int h = (int)((y1 - y0) / (float)size);
    int target = dword_4E0D6C;
    int i;

    for (i = 0; i < count; i++) {
        sub_19D70(14);
        sub_1EDE0(target, -1);
        sub_1ED50(-6);
        sub_1F090(0, 0, w, h, (int)(x0 * 16.0f), (int)(y0 * 16.0f), (int)(x1 * 16.0f), (int)(y1 * 16.0f), 0x8080807F);
        sub_1EDE0(-6, -1);
        sub_1ED50(target);
        if (flag)
            sub_19D70(8);
        else
            sub_19D70(6);
        sub_19650(0);
        sub_1F7B0(x0 + dx0, y0 + dy0, x1 + dx1, y1 + dy1, 1.0f, 0, 0, w << 4, h << 4, abgr, abgr, abgr, abgr);
    }
}

extern float dword_739C90[30];      /* brightness and height of the dark edges at each step from the side */
extern float dword_739D50[30];
void  sub_56160(int texture, int frame, int x0, int y0, int x1, int y1);
void  debugNull();

static __inline void pushUv(float u, float v)
{
    *g_vtxOut = u;
    g_vtxOut++;
    *g_vtxOut = v;
    g_vtxOut++;
}

/* the edges of the picture bent inwards on the left and on the right (guess) */
void sub_F9E70(void)
{
    int i, j;

    sub_19650(0);
    sub_565D0();
    debugNull(1);
    sub_19D70(14);
    sub_1ED60(2);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_56160(-6, -2, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1);
    sub_1EDE0(-6, -1);
    sub_19D70(2);
    sub_1ED60(1);
    for (i = 0; i < 2; i++) {
        int step = dword_7E71C8->smallX + 1;
        float scale = 1.0f / step;

        sub_1CD90(2, 146, 0, 2 / step * 30, -2);
        for (j = 0; j < 30; j += step) {
            int k = i ? 29 - j : j;
            float offset = k * scale * 4.0f;
            float x = dword_7E71C8->x0 + offset;
            int c = (int)(dword_739C90[k] * 255.0f) & 0xFF;
            unsigned int colour = (((0x7F00 | c) << 8 | c) << 8) | c;
            float bend = dword_7E71C8->height * dword_739D50[k] * 0.2f;
            float y0 = dword_7E71C8->y0 + bend;
            float y1 = dword_7E71C8->y1 - bend;
            float u, v0, v1;

            if (i)
                x = dword_7E71C8->x1 - offset;
            u = sub_560E0(-2, x);
            v0 = sub_56120(-2, y0);
            v1 = sub_56120(-2, y1);
            pushFloat3(x, (float)dword_7E71C8->y0, 0.0f);
            *(unsigned int *)g_vtxOut = colour;
            g_vtxOut++;
            pushUv(u, v0);
            pushFloat3(x, (float)dword_7E71C8->y1, 0.0f);
            *(unsigned int *)g_vtxOut = colour;
            g_vtxOut++;
            pushUv(u, v1);
        }
        sub_1D380();
    }
    sub_56630();
}


#define MIN(a, b) ((a) < (b) ? (a) : (b))
/* height against width of a square on the screen */
static __forceinline float aspect(void)
{
    return ((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458);
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* a ring that grows and bends the picture behind it (type 1) */
static void sub_FA640(Flash *f)
{
    int filter = sub_19D50();
    int blend = sub_19640();
    int sx, sy, edge;
    float depth;

    if (worldToScreenI(&f->dir.x, &sx, &sy, &depth, 1) != 2) {
        float age = f->time / f->duration;
        float size = (float)sqrt(age) * f->unk24 + 0.001f;
        int texture = texGetId(870);
        float v = size * 20.0f;
        float u = aspect() * v;
        unsigned int colour = (unsigned int)((1.0f - age * age) * 255.0f) << 24 | 0x808080;
        int half;
        float midY, radius, x0, x1, y0, y1, w, h;
        float cosine = 1.0f, sine = 0.0f;
        Vec3 at, look, side, up, p0, p1, p2, p3;

        sub_1ED60(3);
        sub_1ED50(texture);
        sub_19D70(14);
        radius = size * 6.0f;
        look.x = dword_7B0CC0->unk370.x;
        look.y = dword_7B0CC0->unk370.y;
        look.z = dword_7B0CC0->unk370.z;
        at.x = look.x * radius + f->dir.x;
        at.y = look.y * radius + f->dir.y;
        at.z = look.z * radius + f->dir.z;
        worldToScreenI(&at.x, &edge, 0, 0, 1);
        half = sx - edge;
        x0 = (float)(sx - half);
        x1 = (float)(sx + half);
        midY = (float)sy;
        h = (float)half / aspect();
        y0 = midY - h;
        y1 = midY + h;
        if (x0 > x1) {
            w = x0;
            x0 = x1;
            x1 = w;
        }
        if (y0 > y1) {
            w = y0;
            y0 = y1;
            y1 = w;
        }
        if (absf(f->unk18.y) > 0.70710677f) {
            CROSS_AXIS(&side, &f->unk18, 1.0f, 0.0f, 0.0f)
        } else {
            CROSS_AXIS(&side, &f->unk18, 0.0f, 1.0f, 0.0f)
        }
        CROSS(&up, &side, &f->unk18)
        side.x *= radius;
        side.y *= radius;
        side.z *= radius;
        up.x *= radius;
        up.y *= radius;
        up.z *= radius;
        p0.x = f->dir.x - side.x * cosine + up.x * sine;
        p0.y = f->dir.y - side.y * cosine + up.y * sine;
        p0.z = f->dir.z - side.z * cosine + up.z * sine;
        p1.x = side.x * sine + up.x * cosine + f->dir.x;
        p1.y = side.y * sine + up.y * cosine + f->dir.y;
        p1.z = side.z * sine + up.z * cosine + f->dir.z;
        p3.x = f->dir.x - side.x * sine - up.x * cosine;
        p3.y = f->dir.y - side.y * sine - up.y * cosine;
        p3.z = f->dir.z - side.z * sine - up.z * cosine;
        p2.x = side.x * cosine + f->dir.x - up.x * sine;
        p2.y = side.y * cosine + f->dir.y - up.y * sine;
        p2.z = side.z * cosine + f->dir.z - up.z * sine;
        debugNull(1);
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        sub_19650(0);
        sub_1D0B0(145, 0, 4, texture);
        sub_F9250(&p0, colour, 0.0f, 0.0f, &p1, colour, 1.0f, 0.0f, &p2, colour, 1.0f, 1.0f, &p3, colour, 0.0f, 1.0f);
        sub_1D380();
        sub_1ED60(2);
        sub_1ED50(-6);
        sub_19D70(6);
        if (dword_7E71C8->x0 > x0)
            x0 = (float)dword_7E71C8->x0;
        if (x1 > dword_7E71C8->x1 - 1)
            x1 = (float)(dword_7E71C8->x1 - 1);
        if (dword_7E71C8->y0 > y0)
            y0 = (float)dword_7E71C8->y0;
        if (y1 > dword_7E71C8->y1 - 1)
            y1 = (float)(dword_7E71C8->y1 - 1);
        sub_1B7B0(x0, y0, x1, y1, (int)((x0 + u) * 16.0f), (int)((y0 + v) * 16.0f), (int)((x1 - u) * 16.0f), (int)((y1 - v) * 16.0f), 0x80808000);
        sub_1ED60(1);
    }
    sub_19D70(filter);
    sub_19650(blend);
}

static __inline float sineOf(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

static __inline float cosineOf(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[((int)(x + 0.5f) + 512) & 0x7FF];
}

/* red and blue exchanged */
static __inline unsigned int swapBytes(unsigned int c)
{
    return (((c << 16) | (c & 0xFF00)) << 8) | (((c >> 16) | (c & 0xFF0000)) >> 8);
}

typedef struct ScreenPoint { float x, y, u, v; } ScreenPoint;

static __inline void putGridPoint(ScreenPoint *p, unsigned int colour)
{
    *g_vtxOut = p->x;
    g_vtxOut++;
    *g_vtxOut = p->y;
    g_vtxOut++;
    *g_vtxOut = 0.0f;
    g_vtxOut++;
    *(unsigned int *)g_vtxOut = colour;
    g_vtxOut++;
    *g_vtxOut = p->u;
    g_vtxOut++;
    *g_vtxOut = p->v;
    g_vtxOut++;
}

/* a wave that runs outwards through the picture (type 3): the view is drawn again as a disc of 20 rings */
static void sub_FAD90(Flash *f)
{
    int blend = sub_19640();
    Vec4 at;
    ScreenPoint grid[400];
    int seen = worldToScreen(&f->dir.x, &at.x, 1);

    if (seen != 2 && at.w > 0.0f && at.w < 1.0f) {
        float age = f->time / f->duration * 0.95f + 0.05f;
        float size = MIN(2.0f, f->unk24 * age * at.w * 20.0f);
        int   width = dword_7E71C8->width;
        float w = width * size;
        float flat = 1.0f / aspect();
        float h = flat * w;
        float fade = 1.0f - at.w;
        unsigned int alpha = (unsigned int)(fade * 127.0f) & 0xFF;
        unsigned int colour = alpha | 0x7F7F7F00;
        int i, j;

        for (i = 0; i < 20; i++) {
            float angle = (i * 0.05f) * 6.2831855f;

            for (j = 0; j < 20; j++) {
                ScreenPoint *p = &grid[i * 20 + j];
                float t = j * 0.05f;
                float d = age * 2.0f - t;
                float r, scale, u, v, x, y;

                if (d < 0.0f || d > 1.0f)
                    r = 0.0f;
                else
                    r = ((1.0f - d) * (1.0f - d)) * sineOf(d * 12.566371f);
                scale = r + 1.0f;
                p->x = (t * w) * cosineOf(angle) + at.x;
                p->y = sineOf(angle) * t * h + at.y;
                x = (scale * t * w) * dword_7A38A0[((int)(angle * 325.94931f + 0.5f) + 512) & 0x7FF] + at.x;
                y = (scale * t * h) * dword_7A38A0[(int)(angle * 325.94931f + 0.5f) & 0x7FF] + at.y;
                p->u = u = sub_560E0(-6, x);
                p->v = v = sub_56120(-6, y);
                if (u > 1.0f)
                    p->u = 1.0f - (u - (float)floor(u));
                if (v > 1.0f)
                    p->v = 1.0f - (v - (float)floor(v));
            }
        }
        sub_19650(0);
        sub_19D70(14);
        sub_1ED60(2);
        sub_56160(-6, -2, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1);
        sub_1EDE0(-2, -1);
        sub_19D70(1);
        sub_565D0();
        for (j = 0; j < 19; j++) {
            int far = j + 1;
            int k;

            sub_1CD90(2, 146, 0, 42, -6);
            for (k = 0; k < 21; k++) {
                ScreenPoint *a = &grid[k % 20 * 20 + j];
                ScreenPoint *b = &grid[k % 20 * 20 + far];

                putGridPoint(a, swapBytes(colour));
                putGridPoint(b, swapBytes(colour));
            }
            sub_1D380();
        }
        sub_56630();
        sub_19D70(14);
        sub_56160(-2, -6, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1);
        sub_1ED60(1);
    }
    sub_19650(blend);
}

/* a square and a root as in hud.c */
#define SQUARE(a) ((a) * (a))
#define ROOT(a) ((float)sqrt(a))

/* NONMATCHING: 37 of 220 instructions, 17 without slots and registers: alpha is kept in ebp, in the original on the stack, and ym as a whole number in ebp;
   difftest INCOMPLETE (seeds 1, 77, 5303: no conclusive run); 400 runs on made-up valid records, all of the code executed: none different */
/* two rings on the screen, one inside the other (type 4) */
static void sub_FBA60(Flash *f)
{
    int i;

    for (i = 0; i < 2; i++) {
        float age = f->time / f->duration;
        float scale = i == 0 ? 1.0f : 0.75f;
        float size, w, h, x0, y0, xm, ym, x1, y1;
        float left, top, right, bottom;
        unsigned int strength, alpha;
        int texture, tw, th;

        size = ((ROOT(age) * 0.9f) * scale + 0.1f) * ((f->unk24 + 1.0f) * 0.5f);
        w = dword_7E71C8->width * size;
        h = dword_7E71C8->height * size;
        strength = (unsigned int)((1.0f - SQUARE(age) * age) * f->unk24 * 127.0f);
        if (i)
            strength *= 2;
        alpha = strength & 0xFF;
        x0 = f->x - w;
        y0 = f->y - h;
        x1 = w + f->x;
        y1 = h + f->y;
        xm = f->x;
        ym = f->y;
        texture = texGetId(955);
        tw = g_texTable->info[texture].width * 16;
        th = g_texTable->info[texture].height * 16;
        sub_1ED60(2);
        sub_1ED50(texture);
        sub_19D70(2);
        sub_1F090((int)x0, (int)y0, (int)xm, (int)ym, tw, 0, 0, th, alpha);
        sub_1F090((int)xm, (int)y0, (int)x1, (int)ym, 0, 0, tw, th, alpha);
        sub_1F090((int)x0, (int)ym, (int)xm, (int)y1, tw, th, 0, 0, alpha);
        sub_1F090((int)xm, (int)ym, (int)x1, (int)y1, 0, th, tw, 0, alpha);
        sub_1ED60(3);
        sub_1ED60(2);
        sub_1ED50(-6);
        sub_19D70(6);
        /* the part of the view under the rings drawn over itself, the edges moved inwards by 20 */
        left = x0;
        top = y0;
        right = x1;
        bottom = y1;
        if (dword_7E71C8->x0 > left)
            left = (float)dword_7E71C8->x0;
        if (right > dword_7E71C8->x1 - 1)
            right = (float)(dword_7E71C8->x1 - 1);
        if (dword_7E71C8->y0 > top)
            top = (float)dword_7E71C8->y0;
        if (bottom > dword_7E71C8->y1 - 1)
            bottom = (float)(dword_7E71C8->y1 - 1);
        sub_1B7B0(left, top, right, bottom, (int)((left + 20.0f) * 16.0f), (int)((top + 20.0f) * 16.0f), (int)((right - 20.0f) * 16.0f), (int)((bottom - 20.0f) * 16.0f), 0x80808000);
        sub_1ED60(1);
    }
}

/* the flashes of the player, those of type 5 excepted (guess) */
void sub_FECB0(void)
{
    Overlay *o = overlayCurrent();
    int i;

    sub_F9B10();
    for (i = 0; i < 5; i++) {
        Flash *f = &o->flashes[i];

        if (f->type && f->type != 5) {
            if (f->type == 1)
                sub_FA640(f);
            else if (f->type == 3)
                sub_FAD90(f);
            else if (f->type == 4)
                sub_FBA60(f);
        }
    }
}

extern float dword_66547C;

/* the colour of the push buffer: bytes reversed */
#define SWAP_COLOUR(c) ((((c) << 16 | ((c) & 0xFF00)) << 8) | (((c) >> 16 | ((c) & 0xFF0000)) >> 8))

/* the picture of the view over itself, count - 1 times, each time larger and fainter: out of focus. The last one fades with the rest of count */
void sub_F8BB0(int filter, float left, float top, float right, float bottom, float count, int colour, int texture, int x0, int y0, int x1, int y1)
{
    int          passes = (int)ceil(count);
    int          whole = (int)floor(count);
    float        strength = (float)(colour & 0xFF);
    unsigned int plain = colour & 0xFFFFFF00;
    int          i;

    sub_1ED50(texture);
    sub_19D70(filter);
    sub_19650(0);
    for (i = 1; i < passes; i++) {
        float        part = (float)i * (1.0f / count);
        float        alpha = 1.0f - part * 0.5f;
        unsigned int shade;
        if (i == passes - 1 && count > (float)whole)
            alpha = (count - (float)whole) * alpha;
        shade = plain | (unsigned int)(alpha * strength);
        shade = SWAP_COLOUR(shade);
        sub_1FB40(part * left + (float)x0, part * top + (float)y0, part * right + (float)x1, part * bottom + (float)y1, 0.0f,
                  x0 << 4, y0 << 4, x1 << 4, y1 << 4, shade, shade, shade, shade);
    }
}

/* the picture drawn over itself, darker by alpha */
void sub_F8ED0(unsigned char alpha, int mode)
{
    unsigned int colour = (alpha << 24) | 0x7F7F7F;
    int filter = sub_19D70(mode);

    sub_1ED50(-5);
    sub_19650(0);
    sub_1FB40((float)dword_7E71C8->x0, (float)dword_7E71C8->y0, (float)dword_7E71C8->x1, (float)dword_7E71C8->y1, 1.0f, dword_7E71C8->x0 * 16,
              dword_7E71C8->y0 * 16, dword_7E71C8->x1 * 16, dword_7E71C8->y1 * 16, colour, colour, colour, colour);
    sub_19D70(filter);
}

/* copies of the picture, each one line lower */
void sub_F8B10(int count, float offset, int unused)
{
    int i;

    sub_1ED50(-6);
    sub_19D70(1);
    sub_19650(0);
    for (i = 0; i < count; i++) {
        float down = (float)i + offset;

        sub_1F090(dword_7E71C8->x0, (int)((float)dword_7E71C8->y0 + down), dword_7E71C8->x1, (int)((float)dword_7E71C8->y1 + down),
                  dword_7E71C8->x0 * 16, dword_7E71C8->y0 * 16, dword_7E71C8->x1 * 16, dword_7E71C8->y1 * 16, 0x7F7F7F3F);
    }
}

/* a rectangle covered with squares of a random part of a texture, see sub_FA3B0 */
void sub_F8DC0(int texture, int x0, int y0, int x1, int y1, int alpha)
{
    int width = g_texTable->info[texture].width;
    int height = g_texTable->info[texture].height;
    int colour = alpha | 0x7F7F7F00;
    int x, y;

    sub_1ED50(texture);
    for (x = x0; x < x1; x += width) {
        for (y = y0; y < y1; y += height) {
            int u = syncRand() % (unsigned int)(width << 4);
            int v = syncRand() % (unsigned int)(height << 4);

            sub_1F090(x, y, x + width, y + height, u, v, u + width * 16, v + height * 16, colour);
        }
    }
}

/* the picture drawn again line by line, drawn together at the middle of its height */
static void sub_F8F70(float strength)
{
    float width = strength * 2000.0f;
    int y;

    if (sub_1CDAE0() > 2)
        width *= 0.5f;
    sub_18950(dword_4E0D6C);
    sub_1C720(dword_4E0D6C);
    sub_19D70(14);
    sub_19650(0);
    for (y = dword_7E71C8->y0; y < dword_7E71C8->y1 + 1; y++) {
        int shift = (unsigned int)((float)sqrt(sineOf((y - dword_7E71C8->y0) * 180.0f / dword_7E71C8->height * 0.017453292f)) * width);

        sub_1F090(dword_7E71C8->x0, y, dword_7E71C8->x1 + 1, y + 1, dword_7E71C8->x0 * 16 + shift, y << 4, (dword_7E71C8->x1 + 1) * 16 - shift,
                  (y + 1) * 16, 0x7F7F7F7F);
    }
}

/* the picture drawn again with the passes of effect 45 */
void sub_FDD80(int x0, int y0, int x1, int y1, unsigned int colour)
{
    unsigned int abgr = SWAP_COLOUR(colour);
    unsigned int pass;

    sub_2A2D0(45);
    dword_6652E0[0] = -6;
    for (pass = 0; pass < (unsigned int)sub_2A360(); pass++) {
        sub_2A310(pass);
        sub_1CD90(2, 146, 3, 4, -8);
        pushFloat3((float)x0, (float)y0, 0.001f);
        *(unsigned int *)g_vtxOut = abgr;
        g_vtxOut++;
        pushUv((float)x0, (float)y0);
        pushFloat3((float)x0, (float)y1, 0.001f);
        *(unsigned int *)g_vtxOut = abgr;
        g_vtxOut++;
        pushUv((float)x0, (float)y1);
        pushFloat3((float)x1, (float)y0, 0.001f);
        *(unsigned int *)g_vtxOut = abgr;
        g_vtxOut++;
        pushUv((float)x1, (float)y0);
        pushFloat3((float)x1, (float)y1, 0.001f);
        *(unsigned int *)g_vtxOut = abgr;
        g_vtxOut++;
        pushUv((float)x1, (float)y1);
        sub_1D380();
    }
    sub_2A320();
    sub_2A2D0(-1);
}

/* a glow: the picture in two smaller sizes through effects 48 and 49, added to itself */
static void sub_FE2A0(void)
{
    unsigned int alpha = (unsigned int)(overlayCurrent()->glowStrength * 255.0f);
    unsigned int colour = (sub_154E90(overlayCurrent()->glowColour, 2.0f) & 0xFFFFFF00) | alpha;
    int filter = sub_19D50();
    int blend = sub_19640();

    if (alpha && (colour & 0xFFFFFF00)) {
        unsigned int abgr = SWAP_COLOUR(colour);
        int x0, x1, y0, y1, u0, u1, v0, v1;
        float left, top, right, bottom;

        sub_22FF0();
        sub_19D70(14);
        sub_19650(0);
        x0 = dword_7E71C8->x0;
        x1 = dword_7E71C8->x1 + 1;
        y0 = dword_7E71C8->y0;
        y1 = dword_7E71C8->y1 + 1;
        u0 = x0 * 16;
        u1 = x1 * 16;
        v0 = y0 * 16;
        v1 = y1 * 16;
        sub_1EDE0(dword_4E0D6C, -1);
        sub_1C720(-6);
        dword_6652E0[0] = -6;
        sub_2A2D0(48);
        sub_2A310(0);
        bottom = (float)y1;
        right = (float)x1;
        top = (float)y0;
        left = (float)x0;
        dword_665478 = overlayCurrent()->glowStrength;
        dword_66547C = (float)overlayCurrent()->glow084;
        sub_1F7B0(left, top, right, bottom, 0.0f, u0, v0, u1, v1, 0x7F7F7F80, 0x7F7F7F80, 0x7F7F7F80, 0x7F7F7F80);
        sub_2A320();
        sub_1EDE0(dword_4E0D70, -1);
        sub_1C720(dword_4E0D6C);
        dword_6652E0[0] = dword_4E0D6C;
        sub_2A2D0(49);
        sub_2A310(0);
        sub_1F7B0((float)(x0 >> 1), (float)(y0 >> 1), (float)(x1 >> 1), (float)(y1 >> 1), 0.0f, u0, v0, u1, v1, 0x7F7F7F80, 0x7F7F7F80, 0x7F7F7F80,
                  0x7F7F7F80);
        sub_2A320();
        sub_1EDE0(dword_4E0D74, -1);
        sub_1C720(dword_4E0D70);
        dword_6652E0[0] = dword_4E0D70;
        sub_2A310(1);
        sub_1F7B0((float)(x0 >> 2), (float)(y0 >> 2), (float)(x1 >> 2), (float)(y1 >> 2), 0.0f, u0 >> 1, v0 >> 1, u1 >> 1, v1 >> 1, 0x7F7F7F80,
                  0x7F7F7F80, 0x7F7F7F80, 0x7F7F7F80);
        sub_2A320();
        sub_2A2D0(-1);
        sub_1EDE0(-6, -1);
        sub_1C780(0, dword_4E0D74);
        sub_19D70(24);
        sub_1F7B0(left, top, right, bottom, 0.0f, u0 >> 2, v0 >> 2, u1 >> 2, v1 >> 2, abgr, abgr, abgr, abgr);
        sub_19D70(filter);
        sub_19650(blend);
    }
}

/* everything that lies over the view of a player except the flashes */
void sub_FE990(void)
{
    Overlay *o = overlayCurrent();
    int state = stateSet(28, 15);
    int old = sub_23270(0);

    sub_19650(0);
    if (o->alpha) {
        int colour = (o->alpha & 0xFF) | 0x7F7F7F00;

        sub_19D70(2);
        sub_19650(0);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, colour);
    }
    if (o->unk018)
        sub_F90D0(o->unk018);
    if (o->red > 0 || o->green > 0 || o->blue > 0)
        sub_F9180(1, MIN(o->red, 127), MIN(o->green, 127), MIN(o->blue, 127), MIN(o->colourAlpha, 127));
    if (o->addRed > 0 || o->addGreen > 0 || o->addBlue > 0)
        sub_F9180(2, MIN(o->addRed, 255), MIN(o->addGreen, 255), MIN(o->addBlue, 255), 127);
    if (o->glow)
        sub_FE2A0();
    if (o->unk00C != 0.0f)
        sub_F8F70(o->unk00C);
    if (o->lowerAlpha > 0)
        sub_F8B10(o->lowerCount, o->lowerScale, MIN(127, o->lowerAlpha));
    if (o->unk05C) {
        int filter = sub_19D70(1);

        sub_F8DC0(texGetId(822), dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, MIN(127, o->unk05C));
        sub_19D70(filter);
    }
    if (o->unk09C)
        sub_FA470(o->unk09C | 0x7F7F7F00);
    if (o->unk0A0)
        sub_FA4C0(o->unk0A0 | 0x7F7F7F00);
    if (o->unk060) {
        int alpha = o->unk060;

        sub_19D70(1);
        sub_19650(0);
        sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, alpha & 0xFF);
    }
    stateSet(28, state);
    sub_23270(old);
}

typedef struct Tint {       /* 20 bytes, at 0x514690; found by its number, sub_23F2E0 */
    unsigned char add[3];   /* 00 colour added to the picture */
    unsigned char unk03, unk04;
    float unk08;
    unsigned char unk0C;
    int   colour;           /* 10 */
} Tint;
ASSERT_SIZE(Tint, 20);


Tint *sub_23F2E0(int number);
float sub_257B20(void);

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIX(field) (int)(((float)b->field * t) + (float)a->field * (1.0f - t))

/* the tint of the level; in the last levels it changes to a second one */
static void sub_FC9F0(int player)
{
    int first = stageGetCurrent()->unk18[1];
    int second = stageGetCurrent()->unk18[2];
    Tint *a = sub_23F2E0(first);
    Tint *b = sub_23F2E0(second);
    float t = 0.0f;
    Overlay *o;

    if (sub_1CEB00(dword_79094C))
        t = sub_257B20();
    o = &g_overlays[player];
    o->addRed = MIX(add[0]);
    o->addGreen = MIX(add[1]);
    o->addBlue = MIX(add[2]);
    o->unk018 = MIX(unk03);
    o->glow = MAX(a->unk04, b->unk04);
    o->glowStrength = (b->unk08 * t) + a->unk08 * (1.0f - t);
    o->glowColour = sub_154D50(a->colour, b->colour, 1.0f - t);
    o->glow084 = MIX(unk0C);
}

/* a picture that shakes each time the boss has lost another sixth of its health (guess) */
static void sub_FD520(Overlay *o)
{
    if (o->unk1C0 != 3 && dword_7B0C7C && S32(dword_7B0C7C, 4) >= 0 && dword_7B0CC0 && (dword_7B0CC0->flags & 2)) {
        Prop *target = g_players ? g_players->target : 0;
        float lost = 0.0f;

        if (target && (target->modelNum == 1429 || target->modelNum == 1430)) {
            lost = MAX(0.0f, MIN(1.0f, 1.0f - target->health / target->maxHealth));
        }
        if ((int)(lost * 6.0f) > (int)(o->unk1BC * 6.0f) && !o->unk1C0)
            o->unk1C0 = 1;
        o->unk1BC = lost;
    }
    switch (o->unk1C0) {
    case 1:
        o->unk1B8 += (1.0f / dword_4E8CEC) * dword_4E794C * 0.5f;
        if (o->unk1B8 > 1.25f) {
            o->unk1C0 = 2;
            o->unk1B8 = 1.2f;
        }
        break;
    case 2:
        o->unk1B8 -= (1.0f / dword_4E8CEC) * dword_4E794C * 0.6f;
        if (o->unk1B8 <= 0.0f) {
            o->unk1B8 = 0.0f;
            o->unk1C0 = 0;
        }
        break;
    case 3:
        o->unk1B8 += (1.0f / dword_4E8CEC) * dword_4E794C * 0.4f;
        break;
    }
}

/* clears the overlays for the next tick; the flashes go on */
void sub_FE000(void)
{
    HeatPoint *p;
    int i, j;

    if (dword_79094C != 101 && dword_79094C > 100)
        return;
    for (i = 0; i < 6; i++) {
        Overlay *o = &g_overlays[i];

        o->lowerScale = 1.0f;
        o->lowerCount = 0;
        o->lowerAlpha = 0;
        o->unk00C = 0.0f;
        o->unk48 = 0;
        o->unk074 = 0;
        o->unk078 = 0;
        o->unk07C = 0.0f;
        o->unk010 = 0;
        if (!dword_739D48)
            o->alpha = 0;
        o->unk018 = 0;
        o->red = 0;
        o->green = 0;
        o->blue = 0;
        o->colourAlpha = 0;
        o->addRed = 0;
        o->addGreen = 0;
        o->addBlue = 0;
        o->unk038[0] = 0;
        o->unk038[1] = 0;
        o->unk038[2] = 0;
        o->unk038[3] = 0;
        o->left = dword_7E71C8->x1;
        o->right = dword_7E71C8->x0;
        o->top = dword_7E71C8->y1;
        o->bottom = dword_7E71C8->y0;
        o->unk05C = 0;
        o->unk060 = 0;
        o->glow = 0;
        o->unk090 = 0;
        o->unk098 = 0;
        o->unk09C = 0;
        o->unk0A0 = 0;
        o->unk094 = 0;
        o->unk1B4 = 0.0f;
        if (byte_7DE455 == 10 && (dword_79094C == 11 || dword_79094C == 17 || dword_79094C == 5 || dword_79094C == 26))
            sub_FD520(o);
        sub_FC9F0(i);
        for (j = 0; j < 5; j++) {
            Flash *f = &o->flashes[j];

            if (f->type) {
                f->time += (1.0f / dword_4E8CEC) * dword_4E794C;
                if (f->time > f->duration)
                    f->type = 0;
            }
        }
        if (o->unk1A8) {
            o->unk1AC += (1.0f / dword_4E8CEC) * dword_4E794C;
            if (o->unk1AC >= 1.5f)
                o->unk1A8 = 0;
        }
    }
    for (i = 0, p = unk_7AD2A0[0]; i < 99; i++, p++) {
        p->heat = 0.0f;
        p->unk34[0] = 0.0f;
        p->unk34[1] = 0.0f;
        p->unk34[2] = 0.0f;
        p->unk34[3] = 0.0f;
    }
    if (dword_739D48)
        dword_739D48 = 0;
}

typedef struct HeatCell {   /* 52 bytes, rows of 10 at 0x739DC8 */
    int   type;
    int   unk04[8];
    HeatPoint *corner[4];   /* 24 */
} HeatCell;
ASSERT_SIZE(HeatCell, 52);

extern HeatCell unk_739DC8[][10];

static __inline void addUpTo(float *sum, float more, float most)
{
    *sum += more;
    if (*sum > most)
        *sum = most;
}

static __forceinline void heatPoint(HeatPoint *p, int type, float depth, float amount, float glow)
{
    int taken = p->unk18;       /* the point takes up heat (guess) */

    p->unk28 = dword_563058[2] * depth + dword_563058[6];
    if (taken) {
        addUpTo(&p->unk34[type], amount, 0.8f);
        addUpTo(&p->heat, glow, 1.0f);
    }
}

static __inline float maxFloat(float a, float b) { return a > b ? a : b; }

/* a puff of a type warms the cell of the screen that it is in: the four corners take up some of it (guess) */
void sub_F9450(int type, float *pos, float depth, float amount)
{
    float near = 1.0f - maxFloat(0.0f, depth - 0.9f) * 10.0f;
    float square = near * near;
    int x, y;

    amount = square * amount;
    x = (unsigned int)(pos[0] / (unsigned int)dword_7AD29C);
    y = (unsigned int)(pos[1] / (unsigned int)dword_7AF31C);
    if (near > 0.75f) {
        int across, up;

        across = localRand() % 3 - 1;
        x += across;
        up = localRand() % 3;
        y -= up;
    }
    if (x >= 0 && x < (unsigned int)dword_4E8CF0 / (unsigned int)dword_7AD29C && y >= 0
        && y < (unsigned int)dword_4E8CF4 / (unsigned int)dword_7AF31C) {
        HeatCell *row = unk_739DC8[y];
        HeatCell *cell = &row[x];

        if (cell && cell->type == type) {
            HeatPoint **corner = cell->corner;
            float glow = square * 0.15f;

            heatPoint(corner[0], cell->type, depth, amount, glow);
            heatPoint(corner[1], cell->type, depth, amount, glow);
            heatPoint(corner[2], cell->type, depth, amount, glow);
            heatPoint(corner[3], cell->type, depth, amount, glow);
        }
    }
}


#define ROWS ((unsigned int)dword_4E8CF4 / (unsigned int)dword_7AF31C)
#define COLUMNS ((unsigned int)dword_4E8CF0 / (unsigned int)dword_7AD29C)
#define WARMTH(k) (int)(cell->corner[k]->unk34[cell->type] * 127.0f)

/* the picture wavers where it is hot: the corners move, and the cells of this player are drawn again */
void sub_F9700(void)
{
    float time = (1.0f / dword_4E8CEC) * dword_7DE318;
    int cold = 1;
    int i, j;

    for (i = 0; i < ROWS + 1; i++) {
        for (j = 0; j < COLUMNS + 1; j++) {
            HeatPoint *p = &unk_7AD2A0[i][j];
            float heat = p->heat;

            if (absf(heat) > 0.001f)
                cold = 0;
            if (!p->fixed)
                p->drawnX = (int)(((sineOf((float)(i / 2) + (time * 5.9690261f - (float)j)) * 2.0f) + sineOf(((float)i + (float)j) * 2.0f + time * 3.7699115f) * 3.0f) * heat + (float)p->x);
            else
                p->drawnX = p->x;
            p->drawnY = p->y;
        }
    }
    if (cold)
        return;
    sub_19650(0);
    sub_1ED50(-6);
    sub_19D70(14);
    sub_1EDE0(-2, 0);
    sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, dword_7E71C8->x0 * 16, dword_7E71C8->y0 * 16,
              (dword_7E71C8->x1 + 1) * 16, (dword_7E71C8->y1 + 1) * 16, 0x8080807F);
    sub_1F790(-2, 0, -1, 0, 0);
    sub_1EDE0(-6, -1);
    sub_19D70(1);
    for (i = 0; i < ROWS; i++) {
        for (j = 0; j < COLUMNS; j++) {
            HeatCell *cell = &unk_739DC8[i][j];

            if (cell->type == dword_7B0CC0->num) {
                int a0 = WARMTH(0), a1 = WARMTH(1), a2 = WARMTH(2), a3 = WARMTH(3);

                if (a0 > 0 || a1 > 0 || a2 > 0 || a3 > 0) {
                    sub_1C140(0.0f, (float)cell->corner[0]->drawnX, (float)cell->corner[0]->drawnY, (float)cell->corner[1]->drawnX, (float)cell->corner[1]->drawnY, (float)cell->corner[2]->drawnX, (float)cell->corner[2]->drawnY,
                              (float)cell->corner[3]->drawnX, (float)cell->corner[3]->drawnY, cell->corner[0]->x * 16, cell->corner[0]->y * 16, cell->corner[1]->x * 16, cell->corner[1]->y * 16, cell->corner[2]->x * 16, cell->corner[2]->y * 16,
                              cell->corner[3]->x * 16, cell->corner[3]->y * 16, (a0 << 24) | 0x7F7F7F, (a1 << 24) | 0x7F7F7F, (a2 << 24) | 0x7F7F7F, (a3 << 24) | 0x7F7F7F);
                }
            }
        }
    }
}

void  sub_21C2E0(void);
extern float dword_4E0D58, dword_4E0D5C, dword_4E0D60;     /* weights of the broken picture */
extern int   dword_4E0D64, dword_4E0D68;
extern float dword_4E0D80[42][2];               /* corners of the pieces, parts of the view */
extern unsigned char dword_4E0ED0[69][3];       /* the pieces */
extern float dword_739D34[5];
extern int   dword_7AD298;
extern struct { int unk00[5], unk14; } unk_7AF320[32];

#define SINE(x) dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(x) dword_7A38A0[((int)((x) * 325.94931f + 0.5f) + 512) & 0x7FF]

/* a whirl over the whole view (type 5): a disc of 10 rings */
static void sub_FBD70(Flash *f)
{
    Vec4 at;
    ScreenPoint grid[100];
    int seen = worldToScreen(&f->dir.x, &at.x, 1);

    at.x = (float)dword_7E71C8->cx;
    at.y = (float)dword_7E71C8->cy;
    if (seen != 2 && at.w > 0.0f && at.w < 1.0f) {
        float part = (1.0f - f->time / f->duration) * 0.5f;
        float w = dword_7E71C8->width * 0.35f;
        float h = dword_7E71C8->height * 0.35f;
        int i, j;

        for (i = 0; i < 10; i++) {
            float angle = (i * 0.1f) * 6.2831855f;

            for (j = 0; j < 10; j++) {
                ScreenPoint *p = &grid[i * 10 + j];
                float t = j * 0.11111111f;
                float pull = t * part + (1.0f - part);
                float turned = ((1.0f - t) * (1.0f - t)) * 0.0f + angle;
                float px, py;

                p->x = (pull * t * w) * COSINE(turned) + at.x;
                p->y = (pull * t * h) * SINE(turned) + at.y;
                px = (t * w) * COSINE(angle) + at.x;
                py = (t * h) * SINE(angle) + at.y;
                p->u = sub_560E0(-6, px);
                p->v = sub_56120(-6, py);
            }
        }
        sub_19650(0);
        sub_19D70(14);
        sub_1ED60(2);
        sub_56160(-6, -2, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1);
        sub_1C720(-2);
        sub_1EDE0(-6, -1);
        sub_1ED60(1);
        sub_19D70(1);
        sub_565D0();
        for (j = 0; j < 9; j++) {
            unsigned int inner = SWAP_COLOUR(colourScaleAlpha(0x80808080, 1.0f));
            unsigned int outer = SWAP_COLOUR(colourScaleAlpha(0x80808080, 1.0f));
            int far = j + 1;
            int k;

            sub_1CD90(2, 146, 0, 22, -8);
            for (k = 0; k < 11; k++) {
                ScreenPoint *a = &grid[k % 10u * 10 + j];
                ScreenPoint *b = &grid[k % 10u * 10 + far];

                putGridPoint(a, inner);
                putGridPoint(b, outer);
            }
            sub_1D380();
        }
        sub_56630();
        sub_19D70(1);
    }
}

/* the view made small, cleared of colour by effect 37 and handed to 0x345E00 (guess). The small picture is as high as it is wide */
static void sub_FCB70(int x0, int y0, int x1, int y1, float alpha)
{
    int w = dword_7E71C8->width >> 1;
    int h = dword_7E71C8->height >> 1;
    int clip[4];

    sub_19FC0(&clip[0], &clip[1], &clip[2], &clip[3]);
    sub_1EDE0(dword_4E0D6C, -1);
    sub_1A010(0, 0, w, w);
    sub_19D70(14);
    sub_1ED60(2);
    sub_1A0D0(15, 0, 0, w, w, 0x7F000000);
    dword_665408 = 1;
    sub_2A2D0(37);
    sub_2A310(0);
    sub_1C720(-6);
    sub_19D70(1);
    sub_1ED60(1);
    sub_1F090(0, 0, w, h, x0 * 16, y0 * 16, x1 * 16, y1 * 16, ((unsigned char)(alpha * 90.0f) << 24) | 0x7F7F7F);
    sub_2A320();
    sub_2A2D0(-1);
    sub_345E00(dword_4E0D6C, dword_4E0D70, w, h, dword_4E0D64, dword_4E0D68);
    sub_1A010(clip[0], clip[1], clip[2], clip[3]);
}

#define CLAMP(x, lo, hi) MAX(lo, MIN(hi, x))

/* the view broken into 69 pieces that shrink one after the other */
static void sub_FCCB0(Overlay *o, float shrink, float shift, float alpha)
{
    int blend = sub_19650(0);
    int filter = sub_19D70(14);
    int index = sub_1ED60(1);
    int x0 = dword_7E71C8->x0;
    int x1 = dword_7E71C8->x1 + 1;
    int y0 = dword_7E71C8->y0;
    int y1 = dword_7E71C8->y1 + 1;
    float left = (float)x0;
    float top = (float)y0;
    float right = (float)(x1 - 1);
    float bottom = (float)(y1 - 1);
    float start = 0.0f;
    float scale = o->unk1C0 == 3 ? 1.0f : 0.55f;
    float limit = (o->unk1B8 > 1.0f ? 1.0f : o->unk1B8) * scale;
    float time = o->unk1B8 * scale;
    unsigned int i;

    sub_1ED60(3);
    sub_1EFB0(x0, y0, x1, y1, 128);
    debugNull(1);
    sub_1EDE0(-2, 0);
    sub_1F790(-6, 0, 1, 0, 0);
    sub_1ED60(2);
    sub_1F090(x0 - 1, y0 - 1, x1 - 1, y1 - 1, x0 * 16, y0 * 16, x1 * 16, y1 * 16, 0x80808000);
    sub_1EDE0(-6, -1);
    sub_1F790(-2, 0, 1, 0, 0);
    sub_565D0();
    sub_1CD90(3, 146, 3, 207, -8);
    for (i = 0; i < 69; i++) {
        float at[3][2], from[3][2];
        int a, b, c;

        at[0][0] = dword_4E0D80[dword_4E0ED0[i][0]][0];
        at[0][1] = dword_4E0D80[dword_4E0ED0[i][0]][1];
        at[1][0] = dword_4E0D80[dword_4E0ED0[i][1]][0];
        at[1][1] = dword_4E0D80[dword_4E0ED0[i][1]][1];
        at[2][0] = dword_4E0D80[dword_4E0ED0[i][2]][0];
        at[2][1] = dword_4E0D80[dword_4E0ED0[i][2]][1];
        switch (i % 3) {
        case 0:
            a = 0;
            b = 1;
            c = 2;
            break;
        case 1:
            a = 1;
            b = 2;
            c = 0;
            break;
        default:
            a = 2;
            b = 0;
            c = 1;
            break;
        }
        from[0][0] = at[0][0] = CLAMP((right - left) * at[0][0] + left, left, right);
        from[0][1] = at[0][1] = CLAMP((bottom - top) * at[0][1] + top, top, bottom);
        from[1][0] = at[1][0] = CLAMP((right - left) * at[1][0] + left, left, right);
        from[1][1] = at[1][1] = CLAMP((bottom - top) * at[1][1] + top, top, bottom);
        from[2][0] = at[2][0] = CLAMP((right - left) * at[2][0] + left, left, right);
        from[2][1] = at[2][1] = CLAMP((bottom - top) * at[2][1] + top, top, bottom);
        if (limit > start) {
            float t = time - start;
            float s;

            if (t > 0.2f) {
                s = shrink;
            } else {
                t = CLAMP(t * 5.0f, 0.0f, 1.0f);
                if (o->unk1C0 == 2) {
                    s = t * shrink;
                } else {
                    float u = t * 2.0f;
                    float wave;

                    if (u > 1.0f)
                        u = 1.0f;
                    wave = (sineOf((u * 2.0f - 0.5f) * 3.1415927f) + 1.0f) * 0.5f;
                    s = (wave * 2.0f + t) * shrink;
                }
            }
            at[a][0] = (at[b][0] + at[c][0]) * (s * 0.5f) + (1.0f - s) * at[a][0];
            at[a][1] = (at[b][1] + at[c][1]) * (s * 0.5f) + (1.0f - s) * at[a][1];
            from[a][0] = (from[a][0] - at[a][0]) * shift + from[a][0];
            from[a][1] = (from[a][0] - at[a][0]) * shift + from[a][1];    /* x in both */
        }
        at[a][0] = CLAMP(at[a][0], left, right);
        at[a][1] = CLAMP(at[a][1], top, bottom);
        from[a][0] = CLAMP(from[a][0], left, right);
        from[a][1] = CLAMP(from[a][1], top, bottom);
        pushFloat3(at[0][0], at[0][1], 0.0f);
        *(unsigned int *)g_vtxOut = 0x808080;
        g_vtxOut++;
        pushUv(sub_560E0(-2, from[0][0]), sub_56120(-2, from[0][1]));
        pushFloat3(at[1][0], at[1][1], 0.0f);
        *(unsigned int *)g_vtxOut = 0x808080;
        g_vtxOut++;
        pushUv(sub_560E0(-2, from[1][0]), sub_56120(-2, from[1][1]));
        pushFloat3(at[2][0], at[2][1], 0.0f);
        *(unsigned int *)g_vtxOut = 0x808080;
        g_vtxOut++;
        pushUv(sub_560E0(-2, from[2][0]), sub_56120(-2, from[2][1]));
        start += 0.014705882f;
    }
    sub_1D380();
    sub_56630();
    sub_FCB70(x0, y0, x1, y1, alpha);
    sub_19650(blend);
    sub_19D70(filter);
    sub_1ED60(index);
}

/* the broken view, while it is shown */
static void sub_FD6F0(Overlay *o)
{
    if (o->unk1B8 > 0.0f) {
        float shrink = dword_4E0D5C;
        float shift;
        float t, alpha;

        if (sub_1CDAE0() != 1)
            shift = dword_4E0D60 * 0.5f;
        else
            shift = dword_4E0D60;
        t = o->unk1B8 * 2.0f;
        if (t > 1.0f)
            t = 1.0f;
        if (o->unk1C0 == 1)
            t = sineOf((t * 2.0f - 0.5f) * 3.1415927f) * 0.125f + 0.625f;
        else
            t = 0.5f;
        alpha = dword_4E0D58 * t;
        if (alpha > 0.005f)
            sub_FCCB0(o, shrink, shift, alpha);
    }
}

/* the cells of the picture and their corners, and the pictures that the views are drawn into */
static __inline HeatCell *heatCell(int x, int y)
{
    if (x >= 0 && x < COLUMNS && y >= 0 && y < ROWS)
        return &unk_739DC8[y][x];
    return 0;
}

void sub_F9E00(void)
{
    int i;

    for (i = 0; i < 5; i++)
        dword_739D34[i] = randomFloat();
    for (i = 0; i < 30; i++) {
        float x = 1.0f - i * 0.033333335f;

        dword_739C90[i] = x;
        dword_739D50[i] = x;
    }
}

void sub_FD840(void)
{
    int i, j, k;

    memset(g_overlays, 0, 6 * sizeof(Overlay));
    dword_739D48 = 0;
    sub_18680(dword_4E8CF0, dword_4E8CF4, &dword_4E0D6C);
    sub_18680(dword_4E8CF0 / 2, dword_4E8CF4 / 2, &dword_4E0D70);
    sub_18680(dword_4E8CF0 / 4, dword_4E8CF4 / 4, &dword_4E0D74);
    for (i = 0; i < 6; i++) {
        g_overlays[i].unk04C = 0;
        g_overlays[i].unk050 = 0;
        g_overlays[i].cellWidth = dword_7AD29C;
        g_overlays[i].cellHeight = dword_7AF31C;
    }
    for (i = 0; i < ROWS; i++) {
        for (j = 0; j < COLUMNS; j++) {
            HeatCell *cell = &unk_739DC8[i][j];
            float x = (unsigned int)(j * dword_7AD29C) + (unsigned int)dword_7AD29C * 0.5f;
            float y = (unsigned int)(i * dword_7AF31C) + (unsigned int)dword_7AF31C * 0.5f;

            cell->corner[0] = &unk_7AD2A0[i][j];
            cell->corner[1] = &unk_7AD2A0[i][j + 1];
            cell->corner[2] = &unk_7AD2A0[i + 1][j];
            cell->corner[3] = &unk_7AD2A0[i + 1][j + 1];
            cell->type = -1;
            for (k = 0; k < sub_1CDAE0(); k++) {
                if (g_gameFlags & 0x20000000) {
                    cell->type = 0;
                } else {
                    Player *player = &g_players[sub_356800(k)];

                    if (player && S32(player, 4) >= 0 && player->view && x > player->view->camera.x0 && x < player->view->camera.x1
                        && y > player->view->camera.y0 && y < player->view->camera.y1) {
                        cell->type = k;
                        break;
                    }
                }
            }
        }
    }
    for (i = 0; i < ROWS + 1; i++) {
        for (j = 0; j < COLUMNS + 1; j++) {
            HeatPoint *p = &unk_7AD2A0[i][j];
            HeatCell *a = heatCell(j - 1, i - 1);
            HeatCell *b = heatCell(j, i - 1);
            HeatCell *c = heatCell(j - 1, i);
            HeatCell *d = heatCell(j, i);
            int x = j * dword_7AD29C;
            int y = i * dword_7AF31C;

            p->x = x;
            p->y = y;
            p->unk1C[0] = 1;
            p->unk18 = 0;
            F32(p, 0x20) = (float)x;
            F32(p, 0x24) = (float)y;
            p->fixed = 0;
            p->unk04 = 0;
            if (j == 0 || j == COLUMNS + 1 || (a && b && a->type != b->type) || (c && d && c->type != d->type))
                p->fixed = 1;
            if (i == 0 || i == ROWS + 1 || (a && c && a->type != c->type) || (b && d && b->type != d->type))
                p->unk04 = 1;
        }
    }
    for (i = 31; i >= 0; i--)
        unk_7AF320[i].unk14 = 0;
    dword_7AD298 = 0;
    sub_F9E00();
}

void sub_FECA0(void)
{
    sub_FD840();
}

/* the characters in sight drawn by themselves with a halo of ten copies, laid over the darkened picture (guess) */
static void sub_FE610(void)
{
    int left, top, right, bottom;
    int i, k;

    sub_19FC0(&left, &top, &right, &bottom);
    sub_19650(0);
    sub_19D70(14);
    sub_1EDE0(-2, -1);
    sub_1A0D0(15, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0x7F000000);
    sub_1ED60(1);
    sub_1EDE0(-6, -1);
    for (i = 0; i < dword_74C37C; i++) {
        Prop *prop = dword_7A3580[i]->prop;
        float box[4];
        float size;
        int x0, y0, x1, y1;

        if (!prop || prop == dword_7B0C7C->prop || (prop->flags & 0x800000))
            continue;
        size = sub_A22A0(prop, box);
        x0 = (int)MAX((float)dword_7E71C8->x0, box[0]);
        y0 = (int)MAX((float)dword_7E71C8->y0, box[1]);
        x1 = (int)MIN((float)dword_7E71C8->x1, box[2]);
        y1 = (int)MIN((float)dword_7E71C8->y1, box[3]);
        sub_1A010(x0, y0, x1, y1);
        sub_942B0(prop->obj, 1);
        sub_19D70(1);
        sub_19650(0);
        objDrawAllPasses(prop->obj);
        sub_1F790(-6, -1, 1, 0, 0);
        dword_665408 = 1;
        sub_2A2D0(37);
        sub_2A310(0);
        sub_1ED60(1);
        sub_1EDE0(-2, -1);
        sub_19D70(2);
        for (k = 10; k > 0; k--) {
            float part = k * 0.1f;
            float d = part * size * 60.0f;

            sub_1F090((int)((float)x0 - d), (int)((float)y0 - d), (int)((float)x1 + d), (int)((float)y1 + d), x0 << 4, y0 << 4, x1 << 4, y1 << 4,
                      0x1818187F);
        }
        sub_2A320();
        sub_2A2D0(-1);
        sub_1EDE0(-6, -1);
        sub_19D70(14);
        sub_1A0D0(8, x0, y0, x1, y1, 0);
    }
    sub_1A010(left, top, right, bottom);
    sub_19D40(127);
    sub_19D70(16);
    sub_1F790(-2, -1, 1, 0, 0);
    sub_1EDE0(-6, -1);
    sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, dword_7E71C8->x0 * 16, dword_7E71C8->y0 * 16,
              (dword_7E71C8->x1 + 1) * 16, (dword_7E71C8->y1 + 1) * 16, 0x8080807F);
    sub_1ED60(2);
    sub_19D70(0);
    sub_1EDE0(-2, -1);
    sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0);
    sub_1ED60(1);
    sub_1EDE0(-6, -1);
}

/* the picture drawn over itself while unk1AC runs: a flash of 0.2 s, then it fades (guess) */
static void sub_FEBE0(Overlay *o)
{
    float alpha;

    if (o->unk1AC < 0.2f) {
        float t = o->unk1AC * 5.0f;

        alpha = t * t;
        sub_F90D0((unsigned int)((1.0f - t) * 127.0f));
    } else {
        alpha = 1.0f - (o->unk1AC - 0.2f) * 0.7692308f;
    }
    sub_FDD80(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, ((unsigned int)(alpha * 127.0f) & 0xFF) | 0x7F7F7F00);
}

/* what lies over the view of the player and changes the picture itself */
void sub_FED20(void)
{
    Overlay *o = overlayCurrent();
    int state = stateSet(28, 15);
    int old = sub_23270(0);
    int i;

    for (i = 0; i < 5; i++) {
        Flash *f = &o->flashes[i];

        if (f->type == 5) {
            if (f->type == 1)
                sub_FA640(f);
            else if (f->type == 3)
                sub_FAD90(f);
            else if (f->type == 4)
                sub_FBA60(f);
            else
                sub_FBD70(f);
        }
    }
    sub_F9700();
    if (o->unk1B0)
        sub_21C2E0();
    if (o->unk090)
        sub_FE610();
    if (o->unk094)
        sub_F9E70();
    if (o->unk1A8)
        sub_FEBE0(o);
    if (o->unk010 > 0)
        sub_F8ED0(MIN(90, o->unk010), 1);
    if (o->unk074)
        sub_F9CB0(o->unk074, o->unk078, o->unk07C);
    if (o->unk098)
        sub_F8ED0(o->unk098, 2);
    if (o->unk1B4 > 0.0f)
        sub_F8F70(o->unk1B4 * 1.5f);
    if (byte_7DE455 == 10 && (dword_79094C == 11 || dword_79094C == 17 || dword_79094C == 5 || dword_79094C == 26))
        sub_FD6F0(o);
    stateSet(28, state);
    sub_23270(old);
}
