/* The state of the drawing, drawing in screen coordinates and textured polygons: vertices are written to the push buffer one value at a time. */
#include <string.h>
#include "types.h"
#include "draw.h"
#include "actors.h"
#include "system.h"
#include "texture.h"
#include "maths.h"
#include "sound.h"
#include "model.h"
#include "prims.h"
#include "drawcalls.h"
#include "screen.h"
#include "uicalls.h"
#include "drawstate.h"




void __stdcall D3DDevice_DrawIndexedVertices(int type, int count, int indices);

void sub_1C5D0(Mtx *m)
{
    unk_55FA00.unk40 = *m;
    unk_55FA00.changed = 1;
    sub_22520(m, 0);
}

void sub_1C6F0(Mtx *m)
{
    unk_55FA00.camera = *m;
    unk_55FA00.changed = 1;
    sub_22520(m, 1);
}

void sub_1CD50(Mtx *m) { sub_22520(m, 25); }


int sub_1CD60(int value)
{
    int old = stateGet(6);
    if (old != value)
        stateSet(6, value);
    return old;
}


int sub_1E5B0(int v) { int old = unk_55FA00.unk128; unk_55FA00.unk128 = v; return old; }

unsigned char sub_1E630(unsigned char v)
{
    int old;
    sub_22FF0();
    old = unk_55FA00.unk11C;
    unk_55FA00.unk11C = v;
    return old;
}

int sub_1E650(int v) { int old = unk_55FA00.unk120; unk_55FA00.unk120 = v; return old; }
float sub_1E660(float v) { float old = unk_55FA00.unk124; unk_55FA00.unk124 = v; return old; }
void sub_1E680(unsigned int v) { unk_55FA00.unk118 = v; }

void sub_1E690(int v)
{
    if (v != unk_55FA00.unk114)
        sub_22FF0();
    unk_55FA00.unk114 = v;
}

int sub_1E6B0(void) { return unk_55FA00.unk114; }

int texGetWidth(int texture)
{
    if (texture < 0)
        return dword_4E8CF0;
    return g_texTable->info[texture].width;
}

int texGetHeight(int texture)
{
    if (texture < 0)
        return dword_4E8CF4;
    return g_texTable->info[texture].height;
}

/* our primitive types to D3DPRIMITIVETYPE */
static int primType(int type)
{
    switch (type) {
    case 5:
    case 6:
    case 7: return 8;
    case 4: return 2;
    case 1: return 4;
    case 2: return 6;
    case 3: return 5;
    case 0: return 1;
    }
    return -1;
}

int sub_1E7D0(int type, void *indices, int count)
{
    D3DDevice_DrawIndexedVertices(primType(type), count, (int)indices);
    return 1;
}

void sub_1C620(int, int, int, int, int);

void sub_1F790(int a, int b, int c, int d, int e)
{
    if (a < 0)
        sub_1C620(a, b, c, d, e);
    else
        sub_1C720(a);
}

extern int dword_5608C0, dword_4B8D20, dword_4B8D24;
extern int dword_565164, dword_565168;
void sub_1EB00(int);

/* the 16 inputs for a format; returns the bytes of a vertex */
int sub_1E970(VtxInput *in, int format)
{
    int size = 0;
    int i;
    for (i = 0; i < 16; i++) {
        in[i].stream = 0;
        in[i].type = 2;
    }
    if (format & 0x10) {
        in[0].offset = size;
        in[0].type = 0x25;
        size += 4;
    }
    if (format & 1) {
        in[1].offset = size;
        in[1].type = 0x32;
        size += 12;
    }
    if (format & 0x40) {
        in[5].offset = size;
        in[5].type = 0x32;
        size += 12;
    } else if (format & 0x8000) {
        in[5].offset = size;
        in[5].type = 0x16;
        size += 4;
    }
    if (format & 8) {
        in[2].offset = size;
        in[2].type = 0x40;
        size += 4;
    }
    if (format & 4) {
        in[3].offset = size;
        in[3].type = 0x22;
        size += 8;
    } else if (format & 0x80) {
        in[3].offset = size;
        in[3].type = 0x32;
        size += 12;
    }
    if (format & 0x200) {
        in[8].offset = size;
        in[8].type = 0x22;
        size += 8;
    } else if (format & 0x1000) {
        in[8].offset = size;
        in[8].type = 0x32;
        size += 12;
    }
    if (format & 0x400) {
        in[9].offset = size;
        in[9].type = 0x22;
        size += 8;
    } else if (format & 0x2000) {
        in[9].offset = size;
        in[9].type = 0x32;
        size += 12;
    }
    if (format & 0x800) {
        in[10].offset = size;
        in[10].type = 0x22;
        size += 8;
    } else if (format & 0x4000) {
        in[10].offset = size;
        in[10].type = 0x32;
        size += 12;
    }
    if (format & 0x20) {
        in[4].offset = size;
        in[4].type = 0x22;
        size += 8;
    }
    if (format & 0x100) {
        in[6].offset = size;
        in[6].type = 0x32;
        size += 12;
        in[7].offset = size;
        in[7].type = 0x32;
        size += 12;
    }
    if (format & 0x10000) {
        in[6].offset = size;
        in[6].type = 0x16;
        size += 4;
        in[7].offset = size;
        in[7].type = 0x16;
        size += 4;
    }
    if (format & 0x20000) {
        in[12].offset = size;
        in[12].type = 0x40;
        size += 4;
    }
    return size;
}

void sub_204B0(int fmt)
{
    sub_1E970(dword_55FB90, fmt);
    D3DDevice_SelectVertexShaderDirect(dword_55FB90, 0);
    dword_5608C8 = 0;
    sub_1EB00(fmt);
}


void sub_1C600(void)
{
    int i;
    for (i = 0; i < 4; i++)
        unk_55FA00.texture[i] = -1;
}


/* the textures with a number below 0: targets of the drawing */
void sub_1C620(int texture, int b, int c, int d, int e)
{
    if (texture != -1 && texture < g_texTable->count && texture > -9) {
        sub_22FF0();
        if (texture == -8)
            return;
        switch (texture) {
        case -2:
            dword_55FB7C[0] = &g_texTable->info[dword_4E0D6C];
            break;
        case -5:
            dword_55FB7C[0] = &unk_563120[1 - sub_22950()];
            break;
        case -4:
        case -3:
            break;
        default:
            dword_55FB7C[0] = &unk_563120[sub_22950()];
            break;
        }
        unk_55FA00.texture[0] = texture;
    } else if (texture != unk_55FA00.texture[0]) {
        sub_22FF0();
        dword_55FB7C[0] = 0;
        unk_55FA00.texture[0] = -1;
    }
}

void sub_1C720(int texture)
{
    if (texture < 0 || texture >= g_texTable->count || texture <= g_texTable->unk08)
        sub_1C620(texture, -1, -1, 0, 0);
    else if (texture != unk_55FA00.texture[0]) {
        sub_22FF0();
        dword_55FB7C[0] = &g_texTable->info[texture];
        unk_55FA00.texture[0] = texture;
    }
}

void sub_1C780(int stage, int texture)
{
    if (texture < 0 || texture >= g_texTable->count || texture <= g_texTable->unk08)
        texture = -1;
    if (texture != unk_55FA00.texture[stage]) {
        sub_22FF0();
        if (texture != -1)
            dword_55FB7C[stage] = &g_texTable->info[texture];
        else
            dword_55FB7C[stage] = 0;
        unk_55FA00.texture[stage] = texture;
    }
}

/* a rectangle of one colour */
void sub_1A2E0(float x0, float y0, float x1, float y1, int colour)
{
    sub_18EA0(3, 9, 49, 6);
    PUT(x0); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(colour);
    PUT(x1); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(colour);
    PUT(x0); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(colour);
    PUT(x1); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(colour);
    PUT(x0); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(colour);
    PUT(x1); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(colour);
    sub_459D0();
}

/* the same at a depth */
void sub_1A4D0(float x0, float y0, float x1, float y1, unsigned int colour, float z)
{
    sub_18EA0(3, 9, 57, 6);
    PUT(x0); PUT(y0); PUT(z); PUT_COLOUR(colour);
    PUT(x1); PUT(y0); PUT(z); PUT_COLOUR(colour);
    PUT(x0); PUT(y1); PUT(z); PUT_COLOUR(colour);
    PUT(x1); PUT(y0); PUT(z); PUT_COLOUR(colour);
    PUT(x0); PUT(y1); PUT(z); PUT_COLOUR(colour);
    PUT(x1); PUT(y1); PUT(z); PUT_COLOUR(colour);
    sub_459D0();
    dword_6B7AB0 += 2;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}

/* a rectangle, a colour for each corner */
void sub_1A6F0(float x0, float y0, float x1, float y1, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3)
{
    c1 = SWAP_COLOUR(c1);
    c2 = SWAP_COLOUR(c2);
    sub_18EA0(3, 9, 49, 6);
    PUT(x0); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(SWAP_COLOUR(c0));
    PUT(x1); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(c1);
    PUT(x0); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(c2);
    PUT(x1); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(c1);
    PUT(x0); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(c2);
    PUT(x1); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(SWAP_COLOUR(c3));
    sub_459D0();
    dword_6B7AB0 += 4;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}

/* any four corners, a colour for each */
void sub_1A990(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3,
               unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3)
{
    c1 = SWAP_COLOUR(c1);
    c2 = SWAP_COLOUR(c2);
    sub_18EA0(3, 9, 49, 6);
    PUT(x0); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(SWAP_COLOUR(c0));
    PUT(x1); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(c1);
    PUT(x2); PUT(y2); PUT(SCREEN_Z); PUT_COLOUR(c2);
    PUT(x1); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(c1);
    PUT(x2); PUT(y2); PUT(SCREEN_Z); PUT_COLOUR(c2);
    PUT(x3); PUT(y3); PUT(SCREEN_Z); PUT_COLOUR(SWAP_COLOUR(c3));
    sub_459D0();
    dword_6B7AB0 += 4;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}

static __inline void putPoint(float x, float y, float z)
{
    PUT(x);
    PUT(y);
    PUT(z);
}

#define PUT_POINT(p) putPoint((p)->x, (p)->y, (p)->z)

/* four points in the world, a colour for each */
void sub_1AC50(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3)
{
    sub_18EA0(3, 9, 18, 6);
    PUT_POINT(a); PUT_COLOUR(c0);
    PUT_POINT(b); PUT_COLOUR(c1);
    PUT_POINT(c); PUT_COLOUR(c2);
    PUT_POINT(b); PUT_COLOUR(c1);
    PUT_POINT(c); PUT_COLOUR(c2);
    PUT_POINT(d); PUT_COLOUR(c3);
    sub_459D0();
    dword_6B7AB0 += 4;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}

/* a line in the world */
void sub_1AEA0(float x0, float y0, float z0, float x1, float y1, float z1, unsigned int c0, unsigned int c1)
{
    sub_18EA0(8, 9, 18, 2);
    PUT(x0); PUT(y0); PUT(z0); PUT_COLOUR(c0);
    PUT(x1); PUT(y1); PUT(z1); PUT_COLOUR(c1);
    sub_459D0();
    dword_6B7AB0 += 2;
    dword_6B7AB4++;
    dword_6B7AB8++;
}

/* a line on the screen */
void sub_1AFA0(float x0, float y0, float x1, float y1, unsigned int colour)
{
    sub_18EA0(8, 9, 49, 2);
    PUT(x0); PUT(y0); PUT(0.0f); PUT_COLOUR(colour);
    PUT(x1); PUT(y1); PUT(0.0f); PUT_COLOUR(colour);
    sub_459D0();
    dword_6B7AB0 += 2;
    dword_6B7AB4++;
    dword_6B7AB8++;
}

void sub_1B090(int x0, int y0, int x1, int y1, int colour)
{
    sub_1AFA0((float)x0, (float)y0, (float)x1, (float)y1, colour);
    dword_6B7AB0 += 2;
    dword_6B7AB4++;
    dword_6B7AB8++;
}

unsigned int *__stdcall D3DDevice_BeginPush(int count);
void __stdcall D3DDevice_EndPush(unsigned int *end);

/* lines from corner to corner: a colour and two whole numbers for each, and two more for the place in the texture in use when they are textured */
void sub_1B100(int *p, int count, int textured)
{
    TexInfo *tex = dword_55FB7C[0];
    int i;
    float su, sv;

    su = tex ? 1.0f / (tex->width * 16.0f) : 1.0f;
    sv = tex ? 1.0f / (tex->height * 16.0f) : 1.0f;
    if (textured)
        sub_18EA0(2, 13, 53, count);
    else
        sub_18EA0(2, 9, 49, count);
    for (i = 0; i < count; i++) {
        int colour = *p++;
        int x = *p++;
        int y = *p++;
        PUT((float)x); PUT((float)y); PUT(SCREEN_Z); PUT_COLOUR(colour);
        if (textured) {
            float u = (float)*p++;
            float v = (float)*p++;
            PUT(u * su); PUT(v * sv);
        }
    }
    sub_459D0();
    dword_6B7AB0 += count;
    dword_6B7AB4 += count - 2;
    dword_6B7AB8 += count - 2;
}

/* a triangle of the texture in use, a colour for each corner */
void sub_1B560(int x0, int y0, int x1, int y1, int x2, int y2, int u0, int v0, int u1, int v1, int u2, int v2, unsigned int c0, unsigned int c1, unsigned int c2)
{
    TexInfo *tex = dword_55FB7C[0];
    float su, sv;

    su = tex ? 1.0f / (tex->width * 16.0f) : 0.0625f;
    sv = tex ? 1.0f / (tex->height * 16.0f) : 0.0625f;
    sub_18EA0(3, 13, 53, 3);
    PUT((float)x0); PUT((float)y0); PUT(SCREEN_Z); PUT_COLOUR(c0); PUT(u0 * su); PUT(v0 * sv);
    PUT((float)x1); PUT((float)y1); PUT(SCREEN_Z); PUT_COLOUR(c1); PUT(u1 * su); PUT(v1 * sv);
    PUT((float)x2); PUT((float)y2); PUT(SCREEN_Z); PUT_COLOUR(c2); PUT(u2 * su); PUT(v2 * sv);
    sub_459D0();
    dword_6B7AB0 += 3;
    dword_6B7AB4++;
    dword_6B7AB8++;
}

/* a rectangle of the texture in use; u and v in sixteenths of a texel */
void sub_1B7B0(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, int colour)
{
    float su, sv, left, top, right, bottom;

    if (dword_55FB7C[0]) {
        su = 1.0f / (dword_55FB7C[0]->width * 16.0f);
        sv = 1.0f / (dword_55FB7C[0]->height * 16.0f);
    } else {
        su = 0.0625f;
        sv = 0.0625f;
    }
    left = u0 * su;
    top = v0 * sv;
    right = u1 * su;
    bottom = v1 * sv;
    sub_18EA0(6, 13, 53, 4);
    PUT(x0); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(colour); PUT(left); PUT(top);
    PUT(x1); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(colour); PUT(right); PUT(top);
    PUT(x1); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(colour); PUT(right); PUT(bottom);
    PUT(x0); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(colour); PUT(left); PUT(bottom);
    sub_459D0();
    dword_6B7AB0 += 2;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}

/* the outline of one(?), as two lines; u and v in sixteenths of a texel */
void sub_1BE80(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, int colour)
{
    float su, sv, left, top, right, bottom;

    if (dword_55FB7C[0]) {
        su = 1.0f / (dword_55FB7C[0]->width * 16.0f);
        sv = 1.0f / (dword_55FB7C[0]->height * 16.0f);
    } else {
        su = 0.0625f;
        sv = 0.0625f;
    }
    left = u0 * su;
    top = v0 * sv;
    right = u1 * su;
    bottom = v1 * sv;
    sub_18EA0(2, 13, 0x80000035, 4);
    PUT(x0); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(colour); PUT(left); PUT(top);
    PUT(x1); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(colour); PUT(right); PUT(top);
    PUT(x0); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(colour); PUT(left); PUT(bottom);
    PUT(x1); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(colour); PUT(right); PUT(bottom);
    sub_459D0();
    dword_6B7AB0 += 4;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}

/* a rectangle of the texture in use, a colour for each corner */
void sub_1BA70(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3)
{
    float su, sv, left, top, right, bottom;

    if (dword_55FB7C[0]) {
        su = 1.0f / (dword_55FB7C[0]->width * 16.0f);
        sv = 1.0f / (dword_55FB7C[0]->height * 16.0f);
    } else {
        su = 0.0625f;
        sv = 0.0625f;
    }
    left = u0 * su;
    top = v0 * sv;
    right = u1 * su;
    bottom = v1 * sv;
    c1 = SWAP_COLOUR(c1);
    c2 = SWAP_COLOUR(c2);
    sub_18EA0(3, 13, 53, 6);
    PUT(x0); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(SWAP_COLOUR(c0)); PUT(left); PUT(top);
    PUT(x1); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(c1); PUT(right); PUT(top);
    PUT(x0); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(c2); PUT(left); PUT(bottom);
    PUT(x1); PUT(y0); PUT(SCREEN_Z); PUT_COLOUR(c1); PUT(right); PUT(top);
    PUT(x0); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(c2); PUT(left); PUT(bottom);
    PUT(x1); PUT(y1); PUT(SCREEN_Z); PUT_COLOUR(SWAP_COLOUR(c3)); PUT(right); PUT(bottom);
    sub_459D0();
    dword_6B7AB0 += 4;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}

/* any four corners at a depth, with the place in the texture in use and a colour for each */
void sub_1C140(float z, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, int u0, int v0, int u1, int v1, int u2, int v2, int u3, int v3,
               unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3)
{
    TexInfo *tex = dword_55FB7C[0];
    float su, sv, s1, t1, s2, t2;

    su = tex ? 1.0f / (tex->width * 16.0f) : 0.0625f;
    sv = tex ? 1.0f / (tex->height * 16.0f) : 0.0625f;
    s1 = u1 * su;
    t1 = v1 * sv;
    s2 = u2 * su;
    t2 = v2 * sv;
    c1 = SWAP_COLOUR(c1);
    c2 = SWAP_COLOUR(c2);
    sub_18EA0(3, 13, 61, 6);
    PUT(x0); PUT(y0); PUT(z); PUT_COLOUR(SWAP_COLOUR(c0)); PUT(u0 * su); PUT(v0 * sv);
    PUT(x1); PUT(y1); PUT(z); PUT_COLOUR(c1); PUT(s1); PUT(t1);
    PUT(x2); PUT(y2); PUT(z); PUT_COLOUR(c2); PUT(s2); PUT(t2);
    PUT(x1); PUT(y1); PUT(z); PUT_COLOUR(c1); PUT(s1); PUT(t1);
    PUT(x2); PUT(y2); PUT(z); PUT_COLOUR(c2); PUT(s2); PUT(t2);
    PUT(x3); PUT(y3); PUT(z); PUT_COLOUR(SWAP_COLOUR(c3)); PUT(u3 * su); PUT(v3 * sv);
    sub_459D0();
    dword_6B7AB0 += 4;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}


/* a rectangle of the texture in use that fades in from fadeIn to shown and out again from fadeOut to gone, all of them heights on the screen */
void sub_1C7F0(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3,
               int fadeIn, int shown, int fadeOut, int gone)
{
    unsigned int a0 = c0 >> 24;
    unsigned int a1 = c1 >> 24;
    unsigned int a2 = c2 >> 24;
    unsigned int a3 = c3 >> 24;
    int height = (int)(y1 - y0);

    if (shown > y0) {
        if (y1 >= fadeIn) {
            int n, v;
            float from, to, first, last;
            unsigned int left, right, k0, k1;

            n = shown - fadeIn;
            from = y0 > fadeIn ? y0 : fadeIn;
            to = shown > y1 ? y1 : shown;
            v = (int)((to - y0) / height * (v1 - v0) + v0);
            first = (from - fadeIn) / n;
            last = (to - fadeIn) / n;
            k0 = (sub_154D50(c0, c2, first) & 0xFFFFFF) | (unsigned int)(a0 * first) << 24;
            k1 = (sub_154D50(c1, c3, first) & 0xFFFFFF) | (unsigned int)(a1 * first) << 24;
            left = sub_154D50(c0, c2, last);
            right = sub_154D50(c1, c3, last);
            sub_1BA70(x0, from, x1, to, u0, (int)((from - y0) / height * (v1 - v0) + v0), u1, v, k0, k1,
                      (left & 0xFFFFFF) | (unsigned int)(a2 * last) << 24, (right & 0xFFFFFF) | (unsigned int)(a3 * last) << 24);
            if (y1 > to)
                sub_1BA70(x0, to, x1, y1, u0, v, u1, v1, left, right, c2, c3);
        }
    } else if (y1 >= fadeOut) {
        if (gone > y0) {
            int n, v;
            float from, to, first, last;
            unsigned int left, right, k2, k3;

            n = gone - fadeOut;
            from = y0 > fadeOut ? y0 : fadeOut;
            to = gone > y1 ? y1 : gone;
            v = (int)((from - y0) / height * (v1 - v0) + v0);
            first = (from - fadeOut) / n;
            last = (to - fadeOut) / n;
            left = sub_154D50(c0, c2, first);
            right = sub_154D50(c1, c3, first);
            k2 = (sub_154D50(c0, c2, last) & 0xFFFFFF) | (unsigned int)(a2 * (1.0f - last)) << 24;
            k3 = (sub_154D50(c1, c3, last) & 0xFFFFFF) | (unsigned int)(a3 * (1.0f - last)) << 24;
            sub_1BA70(x0, from, x1, to, u0, v, u1, (int)((to - y0) / height * (v1 - v0) + v0),
                      (left & 0xFFFFFF) | (unsigned int)(a0 * (1.0f - first)) << 24, (right & 0xFFFFFF) | (unsigned int)(a1 * (1.0f - first)) << 24, k2, k3);
            if (from > y0)
                sub_1BA70(x0, y0, x1, from, u0, v0, u1, v, left, right, c0, c1);    /* so in the original: the colours of the upper and the lower edge are exchanged */
        }
    } else
        sub_1BA70(x0, y0, x1, y1, u0, v0, u1, v1, c0, c1, c2, c3);
}

/* The original leaves its numbers unset for a kind, format or effect that it does not know.
   Begin count vertices of a polygon with a texture; format is made of the bits of sub_1E8D0, effect 0 to 6 */
int sub_1CD90(int kind, int format, int effect, int count, int texture)
{
    int primitive, vertex, state;
    float v;
    switch (kind) {
    case 4: primitive = 8; break;
    case 1: primitive = 1; break;
    case 2: primitive = 2; break;
    case 3: primitive = 3; break;
    case 5: primitive = 6; break;
    }
    switch (format) {
    case 1:
    case 2:
        vertex = 1;
        switch (effect) {
        case 0:
        case 1:
        case 6: state = 0x8000010; break;
        case 2:
        case 3: state = 0x8000030; break;
        case 4:
        case 5: state = 0x8000038; break;
        }
        break;
    case 17:
    case 18:
        vertex = 5;
        switch (effect) {
        case 0:
        case 1: state = 0x8000014; break;
        case 2:
        case 3: state = 0x8000034; break;
        case 4:
        case 5: state = 0x800003C; break;
        case 6: state = 0x8400014; break;
        }
        break;
    case 129:
    case 130:
        switch (effect) {
        case 0:
        case 1:
        case 6: state = 18; break;
        case 2:
        case 3: state = 50; break;
        case 4:
        case 5: state = 58; break;
        }
        vertex = 9;
        break;
    case 276:
        vertex = 13;
        switch (effect) {
        case 0:
        case 1: state = 22; break;
        case 2:
        case 3: state = 54; break;
        case 4:
        case 5: state = 62; break;
        case 6: state = 0x400016; break;
        }
        break;
    case 145:
    case 146:
        vertex = 13;
        switch (effect) {
        case 0:
        case 1: state = 22; break;
        case 2:
        case 3: state = 54; break;
        case 4:
        case 5: state = 62; break;
        case 6: state = 0x400016; break;
        }
        break;
    }
    if (unk_55FA00.keep) {
        unk_55FA00.kept->format = vertex;
        unk_55FA00.kept->state = state;
        unk_55FA00.kept->primitive = primitive;
        unk_55FA00.kept->unk14 = kind;
        unk_55FA00.kept->texture = texture;
        return 1;
    }
    sub_1C720(texture);
    if (texture >= 0) {
        TexInfo *t = &g_texTable->info[texture];
        dword_55F990 = 1.0f / (t->width * 16.0f);
        v = 1.0f / (t->height * 16.0f);
    } else {
        dword_55F990 = 1.0f;
        v = 1.0f;
    }
    dword_55F994 = v;
    sub_18EA0(primitive, vertex, state, count);
    return 1;
}

/* the same for quads */
int sub_1D0B0(int format, int effect, int count, int texture)
{
    int vertex, state;
    float v;
    switch (format) {
    case 1:
    case 2:
        vertex = 1;
        switch (effect) {
        case 0:
        case 1:
        case 6: state = 0x8000010; break;
        case 2:
        case 3: state = 0x8000030; break;
        case 4:
        case 5: state = 0x8000038; break;
        }
        break;
    case 17:
    case 18:
        vertex = 5;
        switch (effect) {
        case 0:
        case 1: state = 0x8000014; break;
        case 2:
        case 3: state = 0x8000034; break;
        case 4:
        case 5: state = 0x800003C; break;
        case 6: state = 0x8400014; break;
        }
        break;
    case 129:
    case 130:
        switch (effect) {
        case 0:
        case 1:
        case 6: state = 18; break;
        case 2:
        case 3: state = 50; break;
        case 4:
        case 5: state = 58; break;
        }
        vertex = 9;
        break;
    case 145:
    case 146:
        vertex = 13;
        switch (effect) {
        case 0:
        case 1: state = 22; break;
        case 2:
        case 3: state = 54; break;
        case 4:
        case 5: state = 62; break;
        case 6: state = 0x400016; break;
        }
        break;
    case 276:
        vertex = 13;
        switch (effect) {
        case 0:
        case 1: state = 22; break;
        case 2:
        case 3: state = 54; break;
        case 4:
        case 5: state = 62; break;
        case 6: state = 0x400016; break;
        }
    }
    if (unk_55FA00.keep) {
        unk_55FA00.kept->format = vertex;
        unk_55FA00.kept->state = state;
        unk_55FA00.kept->primitive = 6;
        unk_55FA00.kept->unk14 = 5;
        unk_55FA00.kept->texture = texture;
        return 1;
    }
    sub_1C720(texture);
    if (texture >= 0) {
        TexInfo *t = &g_texTable->info[texture];
        dword_55F990 = 1.0f / (t->width * 16.0f);
        v = 1.0f / (t->height * 16.0f);
    } else {
        dword_55F990 = 1.0f;
        v = 1.0f;
    }
    dword_55F994 = v;
    sub_18EA0(6, vertex, state, count);
    return 1;
}

void sub_1D380(void)
{
    if (unk_55FA00.unk164 || unk_55FA00.unk168) {
        if (!unk_55FA00.keep) {
            sub_2A320();
            sub_2A2D0(-1);
        }
    } else if (!unk_55FA00.keep)
        sub_459D0();
    unk_55FA00.unk164 = 0;
    unk_55FA00.unk168 = 0;
}

extern int dword_66540C, dword_665410, dword_665448;

static __inline void setVec4(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

/* begin particles that are drawn as squares: shader 46 */
int sub_1D3E0(int a, int texture, float width, float height, float c, float d, int e, int f)
{
    int primitive, unk14;
    int vertex = 1;
    int state = 0x10;
    if (unk_55FA00.unk120) {
        primitive = 5;
        unk14 = 0;
    } else {
        primitive = 6;
        unk14 = 6;
        vertex = 0x15;
        state = 0x54;
    }
    if (unk_55FA00.unk11C != 1) {
        vertex |= 8;
        state |= 2;
    }
    unk_55FA00.unk14C = width;
    unk_55FA00.unk150 = height;
    unk_55FA00.unk154 = c;
    unk_55FA00.unk168 = 1;
    unk_55FA00.unk158 = d;
    if (unk_55FA00.keep) {
        unk_55FA00.kept->format = vertex;
        unk_55FA00.kept->state = state;
        unk_55FA00.kept->primitive = primitive;
        unk_55FA00.kept->unk14 = unk14;
        unk_55FA00.kept->texture = texture;
        return 1;
    }
    sub_22FF0();
    dword_6652E0[0] = texture;
    setVec4(&dword_665308[0], unk_55FA00.unk14C, unk_55FA00.unk150, dword_7B0CC0->mtx204[10] * unk_55FA00.unk154, dword_7E71C8->unk40 * unk_55FA00.unk158);
    dword_665308[1].x = unk_55FA00.unk12C.x;
    dword_665308[1].y = unk_55FA00.unk12C.y;
    dword_665308[1].z = unk_55FA00.unk12C.z;
    dword_665308[1].w = unk_55FA00.unk12C.w;
    dword_665308[2].x = unk_55FA00.unk13C.x;
    dword_665308[2].y = unk_55FA00.unk13C.y;
    dword_665308[2].z = unk_55FA00.unk13C.z;
    dword_665308[2].w = unk_55FA00.unk13C.w;
    dword_665448 = unk_55FA00.unk118;
    dword_665408 = unk_55FA00.unk128;
    dword_66540C = unk_55FA00.unk11C == 1;
    dword_665410 = unk_55FA00.unk120;
    dword_665478 = unk_55FA00.unk124;
    sub_2A2D0(46);
    sub_2A310(0);
    return 1;
}

/* begin particles that are drawn as streaks: shader 47 */
int sub_1DB90(int a, int texture, float width, float length)
{
    int vertex = 5;
    int state = 0x3C;
    unk_55FA00.unk160 = length;
    unk_55FA00.unk164 = 1;
    unk_55FA00.unk15C = width;
    if (unk_55FA00.unk11C != 1) {
        vertex = 0xD;
        state = 0x3E;
    }
    if (unk_55FA00.keep) {
        unk_55FA00.kept->format = vertex;
        unk_55FA00.kept->state = state;
        unk_55FA00.kept->primitive = 6;
        unk_55FA00.kept->unk14 = 7;
        unk_55FA00.kept->texture = texture;
        return 1;
    }
    sub_22FF0();
    dword_6652E0[0] = texture;
    setVec4(&dword_665308[0], 0.0f, 0.0f, 0.0f, dword_7E71C8->unk40 * unk_55FA00.unk160);
    dword_665308[1].x = unk_55FA00.unk12C.x;
    dword_665308[1].y = unk_55FA00.unk12C.y;
    dword_665308[1].z = unk_55FA00.unk12C.z;
    dword_665308[1].w = unk_55FA00.unk12C.w;
    dword_665308[2].x = unk_55FA00.unk13C.x;
    dword_665308[2].y = unk_55FA00.unk13C.y;
    dword_665308[2].z = unk_55FA00.unk13C.z;
    dword_665308[2].w = unk_55FA00.unk13C.w;
    dword_665408 = unk_55FA00.unk128;
    dword_665448 = unk_55FA00.unk118;
    dword_66540C = unk_55FA00.unk11C == 1;
    sub_2A2D0(47);
    sub_2A310(0);
    return 1;
}

/* a particle: one point where the card makes the square, otherwise its corners with their numbers */
void sub_1D5F0(float x, float y, float z, unsigned int colour, float size, float angle, float unused)
{
    if (unk_55FA00.unk120) {
        if (!unk_55FA00.keep)
            sub_18EA0(5, 9, 18, 1);
        PUT(x); PUT(y); PUT(z); PUT_COLOUR(colour);
    } else {
        if (!unk_55FA00.keep)
            sub_18EA0(6, 29, 86, 4);
        PUT_COLOUR(-68); PUT(x); PUT(y); PUT(z); PUT_COLOUR(colour); PUT(angle - 1.5707964f); PUT(size);
        PUT_COLOUR(-67); PUT(x); PUT(y); PUT(z); PUT_COLOUR(colour); PUT(angle - 1.5707964f); PUT(size);
        PUT_COLOUR(-66); PUT(x); PUT(y); PUT(z); PUT_COLOUR(colour); PUT(angle - 1.5707964f); PUT(size);
        PUT_COLOUR(-65); PUT(x); PUT(y); PUT(z); PUT_COLOUR(colour); PUT(angle - 1.5707964f); PUT(size);
        dword_6B7AB0 += 4;
        dword_6B7AB4 += 2;
        dword_6B7AB8 += 2;
    }
    if (!unk_55FA00.keep)
        sub_459D0();
}

/* the same without a colour: one point where the card makes the square, otherwise its corners with their numbers */
void sub_1D900(float x, float y, float z, float size, float angle)
{
    if (unk_55FA00.unk120) {
        if (!unk_55FA00.keep)
            sub_18EA0(5, 1, 16, 1);
        PUT(x); PUT(y); PUT(z);
    } else {
        if (!unk_55FA00.keep)
            sub_18EA0(6, 21, 84, 4);
        PUT_COLOUR(-68); PUT(x); PUT(y); PUT(z); PUT(angle - 1.5707964f); PUT(size);
        PUT_COLOUR(-67); PUT(x); PUT(y); PUT(z); PUT(angle - 1.5707964f); PUT(size);
        PUT_COLOUR(-66); PUT(x); PUT(y); PUT(z); PUT(angle - 1.5707964f); PUT(size);
        PUT_COLOUR(-65); PUT(x); PUT(y); PUT(z); PUT(angle - 1.5707964f); PUT(size);
        dword_6B7AB0 += 4;
        dword_6B7AB4 += 2;
        dword_6B7AB8 += 2;
    }
    if (!unk_55FA00.keep)
        sub_459D0();
}


/* a streak from one point to another that faces us */
void sub_1DD30(float x0, float y0, float z0, float x1, float y1, float z1, unsigned int colour)
{
    Vec3 b, a, p[4];
    float s, t, dx, dy, dz;

    a.x = 1.0f;
    a.y = 0.0f;
    a.z = 0.0f;
    b.x = 0.0f;
    b.y = 1.0f;
    b.z = 0.0f;
    matInvRotateVec(unk_55FA00.camera.m[0], &a.x);
    matInvRotateVec(unk_55FA00.camera.m[0], &b.x);
    dx = x1 - x0;
    dy = y1 - y0;
    dz = z1 - z0;
    s = (dx * a.x + dy * a.y + dz * a.z) * unk_55FA00.unk15C;
    t = (dx * b.x + dy * b.y + dz * b.z) * unk_55FA00.unk15C;
    a.x *= t;
    a.y *= t;
    a.z *= t;
    b.x *= s;
    b.y *= s;
    b.z *= s;
    p[0].x = x0 - a.x;
    p[0].y = y0 - a.y;
    p[0].z = z0 - a.z;
    p[0].x += b.x;
    p[0].y += b.y;
    p[0].z += b.z;
    p[1].x = x1 - a.x;
    p[1].y = y1 - a.y;
    p[1].z = z1 - a.z;
    p[1].x += b.x;
    p[1].y += b.y;
    p[1].z += b.z;
    p[2].x = x1 + a.x;
    p[2].y = y1 + a.y;
    p[2].z = z1 + a.z;
    p[2].x -= b.x;
    p[2].y -= b.y;
    p[2].z -= b.z;
    p[3].x = x0 + a.x;
    p[3].y = y0 + a.y;
    p[3].z = z0 + a.z;
    p[3].x -= b.x;
    p[3].y -= b.y;
    p[3].z -= b.z;
    if (!unk_55FA00.keep)
        sub_18EA0(6, 13, 61, 4);
    PUT(p[0].x); PUT(p[0].y); PUT(p[0].z); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f);
    PUT(p[1].x); PUT(p[1].y); PUT(p[1].z); PUT_COLOUR(colour); PUT(1.0f); PUT(1.0f);
    PUT(p[2].x); PUT(p[2].y); PUT(p[2].z); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f);
    PUT(p[3].x); PUT(p[3].y); PUT(p[3].z); PUT_COLOUR(colour); PUT(0.0f); PUT(0.0f);
    if (!unk_55FA00.keep)
        sub_459D0();
    dword_6B7AB0 += 2;
    dword_6B7AB4++;
    dword_6B7AB8++;
}

/* the same without a colour */
void sub_1E1A0(float x0, float y0, float z0, float x1, float y1, float z1)
{
    Vec3 b, a, p[4];
    float s, t, dx, dy, dz;

    a.x = 1.0f;
    a.y = 0.0f;
    a.z = 0.0f;
    b.x = 0.0f;
    b.y = 1.0f;
    b.z = 0.0f;
    matInvRotateVec(unk_55FA00.camera.m[0], &a.x);
    matInvRotateVec(unk_55FA00.camera.m[0], &b.x);
    dx = x1 - x0;
    dy = y1 - y0;
    dz = z1 - z0;
    s = (dx * a.x + dy * a.y + dz * a.z) * unk_55FA00.unk15C;
    t = (dx * b.x + dy * b.y + dz * b.z) * unk_55FA00.unk15C;
    a.x *= t;
    a.y *= t;
    a.z *= t;
    b.x *= s;
    b.y *= s;
    b.z *= s;
    p[0].x = x0 - a.x;
    p[0].y = y0 - a.y;
    p[0].z = z0 - a.z;
    p[0].x += b.x;
    p[0].y += b.y;
    p[0].z += b.z;
    p[1].x = x1 - a.x;
    p[1].y = y1 - a.y;
    p[1].z = z1 - a.z;
    p[1].x += b.x;
    p[1].y += b.y;
    p[1].z += b.z;
    p[2].x = x1 + a.x;
    p[2].y = y1 + a.y;
    p[2].z = z1 + a.z;
    p[2].x -= b.x;
    p[2].y -= b.y;
    p[2].z -= b.z;
    p[3].x = x0 + a.x;
    p[3].y = y0 + a.y;
    p[3].z = z0 + a.z;
    p[3].x -= b.x;
    p[3].y -= b.y;
    p[3].z -= b.z;
    if (!unk_55FA00.keep)
        sub_18EA0(6, 5, 61, 4);
    PUT(p[0].x); PUT(p[0].y); PUT(p[0].z); PUT(0.0f); PUT(1.0f);
    PUT(p[1].x); PUT(p[1].y); PUT(p[1].z); PUT(1.0f); PUT(1.0f);
    PUT(p[2].x); PUT(p[2].y); PUT(p[2].z); PUT(1.0f); PUT(0.0f);
    PUT(p[3].x); PUT(p[3].y); PUT(p[3].z); PUT(0.0f); PUT(0.0f);
    if (!unk_55FA00.keep)
        sub_459D0();
    dword_6B7AB0 += 2;
    dword_6B7AB4++;
    dword_6B7AB8++;
}

void sub_1E5C0(Vec3 *v)
{
    unk_55FA00.unk12C.x = v[0].x;
    unk_55FA00.unk12C.y = v[0].y;
    unk_55FA00.unk12C.z = v[0].z;
    unk_55FA00.unk12C.w = 1.0f;
    unk_55FA00.unk13C.x = v[1].x;
    unk_55FA00.unk13C.y = v[1].y;
    unk_55FA00.unk13C.z = v[1].z;
    unk_55FA00.unk13C.w = 1.0f;
}

/* keep the vertices that follow. where: 0 memory of this frame, 1 and 2 kinds of memAlloc */
void sub_1E6C0(int *record, int where)
{
    VtxRecord *r = (VtxRecord *)record;
    r->size = 0x10000;
    r->data = memAlloc(0x10000, 0);
    r->state = 0;
    r->format = 0;
    r->primitive = 0;
    r->unk14 = -1;
    r->texture = -1;
    unk_55FA00.kept = r;
    unk_55FA00.unk178 = where;
    unk_55FA00.keep = 1;
    unk_55FA00.unk170 = g_vtxOut;
    g_vtxOut = r->data;
}

extern int  dword_55F9BC, dword_55F9C4, dword_55F9CC, dword_55F9D4, dword_55F9DC, dword_55F9E4, dword_55F9EC, dword_55F9F4;
extern unsigned char byte_55F9C0, byte_55F9C8, byte_55F9D0, byte_55F9D8, byte_55F9E0, byte_55F9E8, byte_55F9F0, byte_55F9F8;

void sub_1E7F0(int which, void *data, unsigned char stride, int unused)
{
    switch (which) {
    case 0: dword_55F9BC = (int)data; byte_55F9C0 = stride; break;
    case 1: dword_55F9C4 = (int)data; byte_55F9C8 = stride; break;
    case 2: dword_55F9CC = (int)data; byte_55F9D0 = stride; break;
    case 3: dword_55F9D4 = (int)data; byte_55F9D8 = stride; break;
    case 4: dword_55F9DC = (int)data; byte_55F9E0 = stride; break;
    case 6: dword_55F9E4 = (int)data; byte_55F9E8 = stride; break;
    case 7: dword_55F9EC = (int)data; byte_55F9F0 = stride; break;
    case 8: dword_55F9F4 = (int)data; byte_55F9F8 = stride; break;
    }
}

/* bytes of a vertex */
int sub_1E8D0(int format)
{
    int size = 0;
    if (format & 0x10)
        size = 4;
    if (format & 1)
        size += 12;
    if (format & 0x40)
        size += 12;
    else if (format & 0x8000)
        size += 4;
    if (format & 8)
        size += 4;
    if (format & 0x20000)
        size += 4;
    if (format & 4)
        size += 8;
    else if (format & 0x80)
        size += 12;
    if (format & 0x200)
        size += 8;
    else if (format & 0x1000)
        size += 12;
    if (format & 0x400)
        size += 8;
    else if (format & 0x2000)
        size += 12;
    if (format & 0x800)
        size += 8;
    else if (format & 0x4000)
        size += 12;
    if (format & 0x20)
        size += 8;
    if (format & 0x100)
        size += 24;
    if (format & 0x10000)
        size += 8;
    return size;
}

/* tells the card where the parts of a vertex are, format as in sub_1E8D0; a part that is missing has the kind 2 */
void sub_1EB00(int format)
{
    unsigned int *p = D3DDevice_BeginPush(34);

    p[0] = 0x401760;
    if (format & 0x10)
        p[1] = byte_55F9E8 * 256 | 0x25;
    else
        p[1] = 2;
    if (format & 1)
        p[2] = byte_55F9C0 * 256 | 0x32;
    else
        p[2] = 2;
    if (format & 8)
        p[3] = byte_55F9D0 * 256 | 0x40;
    else
        p[3] = 2;
    if (format & 4)
        p[4] = byte_55F9C8 * 256 | 0x22;
    else if (format & 0x80)
        p[4] = byte_55F9C8 * 256 | 0x32;
    else
        p[4] = 2;
    p[5] = 2;
    if (format & 0x40)
        p[6] = byte_55F9E0 * 256 | 0x32;
    else if (format & 0x8000)
        p[6] = byte_55F9E0 * 256 | 0x16;
    else
        p[6] = 2;
    if (format & 0x100) {
        p[7] = byte_55F9F0 * 256 | 0x32;
        p[8] = byte_55F9F8 * 256 | 0x32;
    } else {
        p[7] = 2;
        p[8] = 2;
    }
    p[9] = 2;
    p[10] = 2;
    p[11] = 2;
    p[12] = 2;
    if (format & 0x20000)
        p[13] = byte_55F9D8 * 256 | 0x40;
    else
        p[13] = 2;
    p[14] = 2;
    p[15] = 2;
    p[16] = 2;
    p[17] = 0x401720;
    p[18] = dword_55F9E4 & 0x7FFFFFFF;
    p[19] = dword_55F9BC & 0x7FFFFFFF;
    p[20] = dword_55F9CC & 0x7FFFFFFF;
    p[21] = dword_55F9C4 & 0x7FFFFFFF;
    p[22] = 0;
    p[23] = dword_55F9DC & 0x7FFFFFFF;
    p[24] = dword_55F9EC & 0x7FFFFFFF;
    p[25] = dword_55F9F4 & 0x7FFFFFFF;
    p[26] = 0;
    p[27] = 0;
    p[28] = 0;
    p[29] = 0;
    p[30] = dword_55F9D4 & 0x7FFFFFFF;
    p[31] = 0;
    p[32] = 0;
    p[33] = 0;
    D3DDevice_EndPush(p + 34);
}

/* the texture of a number, also of the ones below 0; 0: none */
TexInfo *sub_1ECE0(int texture)
{
    if (texture != -1 && texture != -8 && texture < g_texTable->count && texture > -9) {
        if (texture < 0)
            switch (texture) {
            case -6:
                return &unk_563120[sub_22950()];
            case -5:
                return &unk_563120[1 - sub_22950()];
            case -2:
                texture = dword_4E0D6C;
                break;
            default:
                return 0;
            }
        return &g_texTable->info[texture];
    }
    return 0;
}

void sub_1ED50(int texture) { sub_1C720(texture); }

void  __stdcall D3DDevice_SetRenderTarget(void *target, void *depth);
void *__stdcall D3DDevice_GetRenderTarget2(void);
void *__stdcall D3DDevice_GetDepthStencilSurface2(void);

/* draw into a texture, or into the screen again */
void sub_1EDE0(int target, int unused)
{
    sub_22FF0();
    if (target >= 0) {
        TexInfo *t;
        void *surface;
        if (unk_55FA00.unkEC == -1) {
            unk_55FA00.unkF0 = D3DDevice_GetRenderTarget2();
            unk_55FA00.unkF4 = D3DDevice_GetDepthStencilSurface2();
        }
        t = &g_texTable->info[target];
        surface = D3DTexture_GetSurfaceLevel2(t, 0);
        if (t->unk24 <= dword_4E8CF0 && t->unk28 <= dword_4E8CF4)
            D3DDevice_SetRenderTarget(surface, unk_55FA00.unkF4);
        else
            D3DDevice_SetRenderTarget(surface, 0);
        D3DResource_Release(surface);
        unk_55FA00.width = t->unk24;
        unk_55FA00.height = t->unk28;
        sub_1A010(0, 0, unk_55FA00.width, unk_55FA00.height);
        unk_55FA00.unkEC = target;
    } else if (target < -1) {
        TexInfo *t;
        void *surface;
        if (unk_55FA00.unkEC == -1) {
            unk_55FA00.unkF0 = D3DDevice_GetRenderTarget2();
            unk_55FA00.unkF4 = D3DDevice_GetDepthStencilSurface2();
        }
        switch (target) {
        case -2:
            t = &g_texTable->info[dword_4E0D6C];
            break;
        case -5:
            t = &unk_563120[1 - sub_22950()];
            break;
        default:
            t = &unk_563120[sub_22950()];
            break;
        case -4:
        case -3:
            break;                      /* t is not set in the original either */
        }
        surface = D3DTexture_GetSurfaceLevel2(t, 0);
        D3DDevice_SetRenderTarget(surface, unk_55FA00.unkF4);
        D3DResource_Release(surface);
        unk_55FA00.width = dword_4E8CF0;
        unk_55FA00.height = dword_4E8CF4;
        sub_1A010(0, 0, unk_55FA00.width, unk_55FA00.height);
        unk_55FA00.unkEC = target;
    } else if (unk_55FA00.unkEC != -1) {
        D3DDevice_SetRenderTarget(unk_55FA00.unkF0, unk_55FA00.unkF4);
        unk_55FA00.width = dword_4E8CF0;
        unk_55FA00.height = dword_4E8CF4;
        sub_1A010(0, 0, unk_55FA00.width, unk_55FA00.height);
        if (unk_55FA00.unkF0)
            D3DResource_Release(unk_55FA00.unkF0);
        if (unk_55FA00.unkF4)
            D3DResource_Release(unk_55FA00.unkF4);
        unk_55FA00.unkEC = -1;
    }
}

/* a rectangle of one colour, clipped to the view */
void sub_1EFB0(int x0, int y0, int x1, int y1, int colour)
{
    int t;
    if (x0 > x1) {
        t = x0;
        x0 = x1;
        x1 = t;
    }
    if (y0 > y1) {
        t = y0;
        y0 = y1;
        y1 = t;
    }
    if (x0 < dword_7E71C8->x0)
        x0 = dword_7E71C8->x0;
    if (x0 <= dword_7E71C8->x1 + 1 && x1 >= dword_7E71C8->x0) {
        if (x1 > dword_7E71C8->x1 + 1)
            x1 = dword_7E71C8->x1 + 1;
        if (y0 < dword_7E71C8->y0)
            y0 = dword_7E71C8->y0;
        if (y0 <= dword_7E71C8->y1 + 1 && y1 >= dword_7E71C8->y0) {
            if (y1 > dword_7E71C8->y1 + 1)
                y1 = dword_7E71C8->y1 + 1;
            sub_1A2E0((float)x0, (float)y0, (float)x1, (float)y1, colour);
            dword_6B7AB0 += 2;
            dword_6B7AB4 += 2;
            dword_6B7AB8 += 2;
        }
    }
}

void sub_1F090(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1, int colour)
{
    sub_1B7B0((float)x0, (float)y0, (float)x1, (float)y1, u0, v0, u1, v1, colour);
}

static __inline float scaleU(void) { return dword_55FB7C[0] ? 1.0f / (dword_55FB7C[0]->width * 16.0f) : 0.0625f; }
static __inline float scaleV(void) { return dword_55FB7C[0] ? 1.0f / (dword_55FB7C[0]->height * 16.0f) : 0.0625f; }

static __inline float limit(float x, float low, float high)
{
    return (x > high ? high : x) < low ? low : x > high ? high : x;
}

/* a rectangle of the texture in use at a depth, a colour for each corner */
void sub_1F7B0(float x0, float y0, float x1, float y1, float z, int u0, int v0, int u1, int v1, int c0, int c1, int c2, int c3)
{
    float su, sv, left, top, right, bottom;

    su = scaleU();
    sv = scaleV();
    left = u0 * su;
    top = v0 * sv;
    right = u1 * su;
    bottom = v1 * sv;
    z = limit(z, SCREEN_Z, 0.999f);
    sub_1D0B0(145, 4, 4, -8);
    PUT(x0); PUT(y0); PUT(z); PUT_COLOUR(c0); PUT(left); PUT(top);
    PUT(x1); PUT(y0); PUT(z); PUT_COLOUR(c1); PUT(right); PUT(top);
    PUT(x1); PUT(y1); PUT(z); PUT_COLOUR(c3); PUT(right); PUT(bottom);
    PUT(x0); PUT(y1); PUT(z); PUT_COLOUR(c2); PUT(left); PUT(bottom);
    sub_1D380();
    dword_6B7AB0 += 2;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}

void sub_1FB40(float x0, float y0, float x1, float y1, float z, int u0, int v0, int u1, int v1, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3)
{
    sub_1F7B0(x0, y0, x1, y1, z, u0, v0, u1, v1, c0, c1, c2, c3);
}

/* four points with a texture, a colour for each */
void sub_1F0F0(int texture, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d, int c0, int c1, int c2, int c3, float u0, float v0, float u1, float v1)
{
    sub_1C720(texture);
    sub_18EA0(3, 13, 22, 6);
    PUT_POINT(a); PUT_COLOUR(c0); PUT(u0); PUT(v0);
    PUT_POINT(b); PUT_COLOUR(c1); PUT(u1); PUT(v0);
    PUT_POINT(c); PUT_COLOUR(c2); PUT(u0); PUT(v1);
    PUT_POINT(b); PUT_COLOUR(c1); PUT(u1); PUT(v0);
    PUT_POINT(c); PUT_COLOUR(c2); PUT(u0); PUT(v1);
    PUT_POINT(d); PUT_COLOUR(c3); PUT(u1); PUT(v1);
    sub_459D0();
    dword_6B7AB0 += 4;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}

/* the same with the place in the texture for each */
void sub_1F430(int texture, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d, int c0, int c1, int c2, int c3, float u0, float v0, float u1, float v1, float u2, float v2, float u3, float v3)
{
    sub_1C720(texture);
    sub_18EA0(3, 13, 22, 6);
    PUT_POINT(a); PUT_COLOUR(c0); PUT(u0); PUT(v0);
    PUT_POINT(b); PUT_COLOUR(c1); PUT(u1); PUT(v1);
    PUT_POINT(c); PUT_COLOUR(c2); PUT(u2); PUT(v2);
    PUT_POINT(b); PUT_COLOUR(c1); PUT(u1); PUT(v1);
    PUT_POINT(c); PUT_COLOUR(c2); PUT(u2); PUT(v2);
    PUT_POINT(d); PUT_COLOUR(c3); PUT(u3); PUT(v3);
    sub_459D0();
    dword_6B7AB0 += 4;
    dword_6B7AB4 += 2;
    dword_6B7AB8 += 2;
}


/* draws the texture of source into target through effect 25, the picture of target itself as the second texture; the target is the picture of this frame afterwards */
void sub_1FB50(int source, int unused1, int target, int unused2, int x0, int y0, int x1, int y1, int u0, int v0, unsigned int colour)
{
    Vec4 c;

    c.x = (colour >> 24) * 0.0039215689f;
    c.y = (colour >> 16 & 0xFF) * 0.0039215689f;
    c.z = (colour >> 8 & 0xFF) * 0.0039215689f;
    c.w = (colour & 0xFF) * 0.0039215689f;
    sub_1EDE0(target, unused2);
    sub_19CC0(0);
    sub_1C720(target);
    sub_22790(dword_55FB7C[0], 1);
    sub_1C720(source);
    sub_22790(dword_55FB7C[0], 0);
    dword_665308[0] = c;
    sub_2A2D0(25);
    sub_2A310(0);
    sub_18EA0(6, 525, 22, 4);
    PUT((float)x0); PUT((float)y0); PUT(SCREEN_Z); PUT_COLOUR(0x807F7F7F); PUT((float)u0); PUT((float)v0); PUT((float)x0); PUT((float)y0);
    PUT((float)x1); PUT((float)y0); PUT(SCREEN_Z); PUT_COLOUR(0x807F7F7F); PUT((float)(x1 - x0 + u0)); PUT((float)v0); PUT((float)x1); PUT((float)y0);
    PUT((float)x1); PUT((float)y1); PUT(SCREEN_Z); PUT_COLOUR(0x807F7F7F); PUT((float)(x1 - x0 + u0)); PUT((float)(y1 - y0 + v0)); PUT((float)x1); PUT((float)y1);
    PUT((float)x0); PUT((float)y1); PUT(SCREEN_Z); PUT_COLOUR(0x807F7F7F); PUT((float)u0); PUT((float)(y1 - y0 + v0)); PUT((float)x0); PUT((float)y1);
    sub_459D0();
    sub_2A320();
    sub_2A2D0(-1);
    sub_1EDE0(-6, 2);
    sub_19CC0(0xFF000000);
}

void sub_1FFA0(int source, int unused1, int target, int unused2, int x0, int y0, int x1, int y1, int u0, int v0)
{
    sub_1FB50(source, unused1, target, unused2, x0, y0, x1, y1, u0, v0, 255);
}

/* the end of sub_1E6C0: the vertices go to memory of the right size */
void sub_1FFE0(int *record)
{
    VtxRecord *r = (VtxRecord *)record;
    char *data = r->data;
    int size = (char *)g_vtxOut - data;
    void *copy;
    r->size = size;
    switch (unk_55FA00.unk178) {
    case 0: copy = dbAlloc(size); break;
    case 1: copy = memAlloc(size, 1); break;
    case 2: copy = memAlloc(size, 2); break;
    default: copy = 0; break;
    }
    r->data = copy;
    sub_245C0(copy, data, size);
    g_vtxOut = unk_55FA00.unk170;
    unk_55FA00.unk170 = 0;
    unk_55FA00.keep = 0;
    memFree(data);
}

/* draws the vertices that were kept */
void sub_20060(int *record)
{
    VtxRecord *r = (VtxRecord *)record;
    int count = (unsigned int)r->size / sub_1E8D0(r->format);

    switch (r->unk14) {
    case 0:
    case 6:
        sub_1D3E0(count, r->texture, unk_55FA00.unk14C, unk_55FA00.unk150, unk_55FA00.unk154, unk_55FA00.unk158, 0, 1);
        sub_18EA0(r->primitive, r->format, r->state, count);
        sub_245C0(g_vtxOut, r->data, r->size);
        g_vtxOut = (float *)((char *)g_vtxOut + r->size);
        sub_459D0();
        sub_1D380();
        break;
    case 7:
        sub_1DB90(count, r->texture, unk_55FA00.unk15C, unk_55FA00.unk160);
        sub_18EA0(r->primitive, r->format, r->state, count);
        sub_245C0(g_vtxOut, r->data, r->size);
        g_vtxOut = (float *)((char *)g_vtxOut + r->size);
        sub_459D0();
        sub_1D380();
        break;
    default:
        sub_1CD90(r->unk14, r->format, r->state, count, r->texture);
        sub_245C0(g_vtxOut, r->data, r->size);
        g_vtxOut = (float *)((char *)g_vtxOut + r->size);
        sub_1D380();
        break;
    }
}

/* draws a part of a texture into a rectangle of target; the places in the texture are in texels */
void sub_201A0(int texture, int target, int u0, int v0, int u1, int v1, int x0, int y0, int x1, int y1, int unused, unsigned int colour)
{
    float su, sv, left, top, right, bottom;

    colour = SWAP_COLOUR(colour);
    sub_1C720(texture);
    sub_1EDE0(target, -1);
    su = 1.0f / (unsigned int)texGetWidth(texture);
    sv = 1.0f / (unsigned int)texGetHeight(texture);
    left = u0 * su;
    top = v0 * sv;
    right = u1 * su;
    bottom = v1 * sv;
    sub_18EA0(2, 13, 53, 4);
    PUT((float)x0); PUT((float)y0); PUT(SCREEN_Z); PUT_COLOUR(colour >> 8 | colour << 24); PUT(left); PUT(top);
    PUT((float)x1); PUT((float)y0); PUT(SCREEN_Z); PUT_COLOUR(colour >> 8 | colour << 24); PUT(right); PUT(top);
    PUT((float)x0); PUT((float)y1); PUT(SCREEN_Z); PUT_COLOUR(colour >> 8 | colour << 24); PUT(left); PUT(bottom);
    PUT((float)x1); PUT((float)y1); PUT(SCREEN_Z); PUT_COLOUR(colour >> 8 | colour << 24); PUT(right); PUT(bottom);
    sub_459D0();
}

/* four pictures of the texture in use on top of each other, half of the mean of width and height away in each direction; u and v in parts of the texture */
void sub_204F0(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1, int width, int height, int colour, float z)
{
    int half = (width + height) >> 1;
    int c;

    half = half > 1 ? half : 1;
    colour = (colour & 0xFFFFFF00) | ((colour & 0x7F) << 1);
    c = swapBytes(colour);
    sub_2A2D0(18);
    sub_2A310(0);
    dword_6652E0[0] = unk_55FA00.texture[0];
    dword_665478 = (float)width;
    u0 *= texGetWidth(unk_55FA00.texture[0]);
    u1 *= texGetWidth(unk_55FA00.texture[0]);
    v0 *= texGetHeight(unk_55FA00.texture[0]);
    v1 *= texGetHeight(unk_55FA00.texture[0]);
    sub_1F7B0((float)(x0 - half), (float)(y0 - half), (float)(x1 - half), (float)(y1 - half), z, u0, v0, u1, v1, c, c, c, c);
    sub_1F7B0((float)(x0 - half), (float)(y0 + half), (float)(x1 - half), (float)(y1 + half), z, u0, v0, u1, v1, c, c, c, c);
    sub_1F7B0((float)(x0 + half), (float)(y0 - half), (float)(x1 + half), (float)(y1 - half), z, u0, v0, u1, v1, c, c, c, c);
    sub_1F7B0((float)(x0 + half), (float)(y0 + half), (float)(x1 + half), (float)(y1 + half), z, u0, v0, u1, v1, c, c, c, c);
    sub_2A320();
    sub_2A2D0(-1);
}

void sub_20760(int texture, int target, int u0, int v0, int u1, int v1, int x0, int y0, int x1, int y1, int unused, unsigned int colour)
{
    sub_201A0(texture, target, u0, v0, u1, v1, x0, y0, x1, y1, unused, colour);
}

/* sub_201A0 that draws only inside its rectangle */
void sub_20770(int texture, int target, int u0, int v0, int u1, int v1, int x0, int y0, int x1, int y1, int unused, unsigned int colour)
{
    int left = unk_55FA00.unkDC;
    int top = unk_55FA00.unkE0;
    int right = unk_55FA00.unkE4;
    int bottom = unk_55FA00.unkE8;

    sub_1A010(x0, y0, x1, y1);
    sub_201A0(texture, target, u0, v0, u1, v1, x0, y0, x1, y1, unused, colour);
    sub_1A010(left, top, right, bottom);
}

/* smaller by powers of two */
void sub_20800(int texture, int target, int x0, int y0, int x1, int y1, int shiftX, int shiftY, int unused, unsigned int colour)
{
    sub_201A0(texture, target, x0, y0, x1, y1, x0, y0, x0 + ((x1 - x0) >> shiftX), y0 + ((y1 - y0) >> shiftY), unused, colour);
}

/* and larger again */
void sub_20860(int texture, int target, int x0, int y0, int x1, int y1, int shiftX, int shiftY, int unused, unsigned int colour)
{
    sub_20770(texture, target, x0, y0, x0 + ((x1 - x0) >> shiftX), y0 + ((y1 - y0) >> shiftY), x0, y0, x1, y1, 1, colour);
}
