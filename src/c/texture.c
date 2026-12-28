#include <stdio.h>
#include "texture.h"
#include "draw.h"
#include "system.h"
#include "menu.h"
#include "game.h"
#include "actors.h"
#include "maths.h"
#include "panels.h"
#include "screen.h"
#include "loadList.h"
#include "level.h"
#include "rooms.h"
#include "icons.h"
#include "uicalls.h"
#include "animcalls.h"
#include "gamecalls.h"
void sub_812F0(void);

/* Built-in texture table: 1023 named entries loaded from loose .raw files on demand. */
#define NUM_TEXTURES 1023
typedef struct TextureDef {     /* 24 bytes */
    unsigned char numFrames;    /* 0x00 */
    int   unk04;                /* 0x04 */
    int   groups;               /* 0x08 bit mask used by texLoadGroup */
    char *name;                 /* 0x0C */
    char *fileName;             /* 0x10 set once loaded */
    int   texId;                /* 0x14 -1 until uploaded */
} TextureDef;

/* level texture page, 52 bytes */


extern TextureDef g_textureDefs[NUM_TEXTURES];
extern unsigned char byte_7BA034, byte_7BA17C;


/* maps a 100 x 100 virtual screen onto the given rectangle */
void screenSetRect(float x0, float y0, float x1, float y1)
{
    float h = (y1 - y0) * 0.01f;
    float w = (x1 - x0) * 0.01f;
    dword_7BA180 = x0;
    dword_7BA184 = y0;
    dword_7BA038 = w;
    dword_7BA188 = h;
    dword_7BA18C = 1.0f / w;
    dword_7BA030 = 1.0f / h;
}

int texGetId(int index) { return g_textureDefs[index].texId; }

char *texGetName(int index) { return g_textureDefs[index].name; }

struct ScreenSet *sub_36CFA0(void);

/* does the present mode need the pictures of these groups? */
int sub_80F40(int groups)
{
    if (groups & 0x1000000)
        return 0;
    if (groups == 0x40000000)
        return !(g_gameFlags & 0x100000) || dword_79094C == 103;
    switch (dword_79094C) {
    case 103:
        return (groups & 0x8000) || groups == 0x10000000;
    case 101:
        if (g_gameFlags & 0x200000)
            return 0;
        return (groups & 0x201000) != 0;
    case 102:
        return (groups & 0x800) != 0;
    case 104:
        return (groups & 0x10000) != 0;
    case 105:
        return (groups & 0x4000000) != 0;
    case 107:
        return (groups & 0x20000000) != 0;
    case 106:
        return (groups & (1 << 31)) != 0;
    }
    if ((dword_79094C > 0 && dword_79094C <= 83) || dword_79094C == 100) {
        if (byte_7DE455 == 10 && dword_79094C != 100) {
            LevelInfo *level = sub_64D90(dword_79094C);
            if (level && (level->groups & groups))
                return 1;
        }
        if ((groups & 0x800000) && dword_79094C == 100)
            return 1;
        if ((groups & 0x20000) && byte_7DE455 != 10)
            return 1;
        if ((groups & 0x400000) && (g_gameFlags & 0x40))
            return 1;
        if (groups & 0x200000)
            return 1;
        if (byte_7DE456 == 12 && (groups & 0x10000000))
            return 1;
        return (groups & 0x2000) != 0;
    }
    if ((groups & 0x8000000) && sub_36CFA0())
        return 1;
    return 0;
}

/* puts the files of a picture, one for each frame, on the list of what is loaded */
extern char *dword_7BA170, *dword_7BA174;
static TexRef unk_70280C, unk_70281C, unk_70282C;     /* how to load: with unk04; group 0x40000000 with it, without it */

void texLoad(int index)
{
    int i, length;

    if (index > -1 && index < NUM_TEXTURES) {
        unk_70280C.tex = -1;
        unk_70280C.flags = 0;
        unk_70280C.unk04[1] = 3;
        unk_70281C.tex = -1;
        unk_70281C.flags = 0x20000;
        unk_70281C.unk04[1] = 3;
        unk_70282C.tex = -1;
        unk_70282C.flags = 0x20000;
        if (!g_textureDefs[index].fileName) {
            g_textureDefs[index].texId = -1;
            g_textureDefs[index].fileName = dword_7BA170;
            for (i = 0; i < g_textureDefs[index].numFrames; i++) {
                if (g_textureDefs[index].numFrames > 1)
                    length = sprintf(dword_7BA170, "assets/ts/textures/xbox/%s%d.raw", g_textureDefs[index].name, i + 1);
                else
                    length = sprintf(dword_7BA170, "assets/ts/textures/xbox/%s.raw", g_textureDefs[index].name);
                if (g_textureDefs[index].unk04) {
                    if (g_textureDefs[index].groups == 0x40000000)
                        sub_63B40(dword_7BA170, &unk_70281C);
                    else
                        sub_63B40(dword_7BA170, &unk_70280C);
                } else {
                    if (g_textureDefs[index].groups == 0x40000000)
                        sub_63B40(dword_7BA170, &unk_70282C);
                    else
                        sub_63B40(dword_7BA170, 0);
                }
                dword_7BA170 += length + 1;
            }
        }
    }
}

void texMakePath(char *dst, char *name)
{
    sprintf(dst, "assets/ts/textures/xbox/%s", name);
}

void texLoadGroup(int mask)
{
    int i;
    for (i = 0; i < NUM_TEXTURES; i++)
        if (g_textureDefs[i].groups & mask)
            texLoad(i);
}

void texReplaceId(int oldId, int newId)
{
    int i;
    for (i = 0; i < NUM_TEXTURES; i++)
        if (g_textureDefs[i].texId == oldId)
            g_textureDefs[i].texId = newId;
}

/* triangle and square waves used to pulse highlighted text */
void sub_81480(void)
{
    unsigned char t = dword_7497B0 & 0x7F;
    if (t >= 0x40)
        t = 0x80 - t;
    byte_7BA034 = t + 0x40;
    byte_7BA17C = (dword_7497B0 & 0x20) ? 0x80 : 0x40;
}

void sub_81AD0(float x0, float y0, float x1, float y1, int colour)
{
    sub_1ED50(g_textureDefs[673].texId);
    sub_1B7B0(x0, y0, x1, y1, 1024, 512, 1520, 1008, colour);
}

void sub_81B20(float x0, float y0, float x1, float y1, int colour)
{
    sub_1ED50(g_textureDefs[673].texId);
    sub_1B7B0(x0, y0, x1, y1, 1520, 512, 1024, 1008, colour);
}

void sub_81B70(float x0, float y0, float x1, float y1, int colour)
{
    sub_1ED50(g_textureDefs[673].texId);
    sub_1B7B0(x0, y0, x1, y1, 1536, 512, 2032, 1008, colour);
}

void sub_81BC0(float x0, float y0, float x1, float y1, int colour)
{
    sub_1ED50(g_textureDefs[673].texId);
    sub_1B7B0(x0, y0, x1, y1, 1536, 1008, 2032, 512, colour);
}

int iconGetWidth(int icon) { return g_texTable->info[dword_7BA040[icon]].width; }

int iconGetHeight(int icon) { return g_texTable->info[dword_7BA040[icon]].height; }

void iconDraw(float x, float y, int icon, unsigned int colour)
{
    int w = iconGetWidth(icon);
    int h = iconGetHeight(icon);
    sub_1ED50(dword_7BA040[icon]);
    sub_1B7B0(x, y, x + w, y + h, 0, 0, w * 16, h * 16, colour);
}


/* background picture, one colour or a left/right colour pair */

void sub_822E0(float x0, float y0, float x1, float y1, int colour)
{
    int tex = g_textureDefs[271].texId;
    int w = g_texTable->info[tex].width;
    int h = g_texTable->info[tex].height;
    sub_1ED50(tex);
    sub_1F7B0(x0, y0, x1, y1, 0, 0, 0, w * 16, h * 16, colour, colour, colour, colour);
}

void sub_82340(float x0, float y0, float x1, float y1, int colourA, int colourB)
{
    int tex = g_textureDefs[271].texId;
    int w = g_texTable->info[tex].width;
    int h = g_texTable->info[tex].height;
    sub_1ED50(tex);
    sub_1F7B0(x0, y0, x1, y1, 0, 0, 0, w * 16, h * 16, colourA, colourB, colourA, colourB);
}

extern char *dword_7BA170, *dword_7BA174;

void texInit(void)
{
    int i;
    dword_7BA170 = dword_7BA174 = memAlloc(0x5000, 1);
    for (i = 0; i < NUM_TEXTURES; i++)
        if (g_textureDefs[i].groups != 0x40000000 || dword_79094C == 103)
            g_textureDefs[i].fileName = 0;
}

void sub_81470(void) { sub_812F0(); }

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}


/* world to screen; returns 0 when on screen, 1 outside, 2 behind the camera */
int worldToScreen(float *pos, float *out, int noClamp)
{
    int result = 0;
    Vec3 p, at;
    Vec4 v;
    float inv, depth;
    if (!dword_7B0CC0 || !dword_7B0CC0->mtx20C)
        return 2;
    p.x = pos[0];
    p.y = pos[1];
    p.z = pos[2];
    matTransformPoint4(dword_7B0CC0->mtx20C, &p, &v);
    if (!(v.w > 0.0f))
        return 2;
    inv = 1.0f / v.w;
    depth = absf(inv) * v.z;
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
    if (absf(v.x) > 1.0f || absf(v.y) > 1.0f) {
        result = 1;
        if (!noClamp) {
            if (v.x > 1.0f)
                v.x = 1.0f;
            else if (v.x < -1.0f)
                v.x = -1.0f;
            else if (v.y > 1.0f)
                v.y = 1.0f;
            else if (v.y < -1.0f)
                v.y = -1.0f;
        }
    }
    if (depth < 0.0f)
        result |= 2;
    sub_55F00(&at, &v);
    if (out) {
        out[0] = at.x;
        out[1] = at.y;
        out[2] = depth;
        out[3] = inv;
    }
    return result;
}

int worldToScreenF(float *pos, float *x, float *y, float *depth, int noClamp)
{
    float out[4];
    int r = worldToScreen(pos, out, noClamp);
    if (x) *x = out[0];
    if (y) *y = out[1];
    if (depth) *depth = out[2];
    return r;
}

int worldToScreenI(float *pos, int *x, int *y, float *depth, int noClamp)
{
    float out[4];
    int r = worldToScreen(pos, out, noClamp);
    if (x) *x = (int)out[0];
    if (y) *y = (int)out[1];
    if (depth) *depth = out[2];
    return r;
}

int worldToScreenXY(Vec3 *pos, int *x, int *y)
{
    float out[4];
    int r = worldToScreen(&pos->x, out, 0);
    if (x) *x = (int)out[0];
    if (y) *y = (int)out[1];
    return r;
}

extern int dword_7E72A0[];

void sub_81980(int x, int y, int icon, int lit)
{
    int w = g_texTable->info[dword_7E72A0[icon]].width;
    int h = g_texTable->info[dword_7E72A0[icon]].height;
    sub_1ED50(dword_7E72A0[icon]);
    sub_1F090(x, y, x + 24, y + 22, 0, 0, w * 16, h * 16, lit ? 0x7F7F7F7F : 0x5F5F5F3F);
}

/* draws one 32 x 32 cell of the button texture */
void sub_819F0(int x0, int y0, int x1, int y1, int cell, int alpha)
{
    int u0, v0, u1, v1;
    sub_1ED50(g_textureDefs[673].texId);
    switch (cell) {
    case 0: u0 = 0;  v0 = 0;  u1 = 31;  v1 = 31; break;
    case 1: u0 = 32; v0 = 0;  u1 = 63;  v1 = 31; break;
    case 3: u0 = 64; v0 = 0;  u1 = 95;  v1 = 31; break;
    case 2: u0 = 96; v0 = 0;  u1 = 128; v1 = 31; break;
    case 4: u0 = 0;  v0 = 32; u1 = 31;  v1 = 63; break;
    case 5: u0 = 32; v0 = 32; u1 = 63;  v1 = 63; break;
    default: return;
    }
    sub_1F090(x0, y0, x1, y1, u0 * 16, v0 * 16, u1 * 16, v1 * 16, (alpha & 0xFF) | 0x7F7F7F00);
}

/* a whole picture as a rectangle */
void sub_81CE0(float x0, float y0, float x1, float y1, int picture, unsigned int colour)
{
    int tex = dword_7BA040[picture];
    int width = g_texTable->info[tex].width, height = g_texTable->info[tex].height;
    sub_1ED50(tex);
    sub_1B7B0(x0, y0, x1, y1, 0, 0, width * 16, height * 16, colour);
}


/* a rectangle in one colour whose alpha goes from left to right */
void sub_81D40(int x0, int y0, int x1, int y1, unsigned int colour, unsigned char left, unsigned char right)
{
    Corner c[4];
    unsigned int a, b;
    colour &= ~0xFF;
    b = right | colour;
    a = left | colour;
    c[0].colour = a;
    c[0].x = x0;
    c[0].y = y0;
    c[1].colour = b;
    c[1].x = x1;
    c[1].y = y0;
    c[2].colour = a;
    c[2].x = x0;
    c[2].y = y1;
    c[3].colour = b;
    c[3].x = x1;
    c[3].y = y1;
    sub_1B100((int *)c, 4, 0);
}

/* the same from top to bottom */
void sub_81DC0(int x0, int y0, int x1, int y1, unsigned int colour, unsigned char top, unsigned char bottom)
{
    Corner c[4];
    unsigned int a, b;
    colour &= ~0xFF;
    b = bottom | colour;
    a = top | colour;
    c[0].colour = a;
    c[0].x = x0;
    c[0].y = y0;
    c[1].colour = a;
    c[1].x = x1;
    c[1].y = y0;
    c[2].colour = b;
    c[2].x = x0;
    c[2].y = y1;
    c[3].colour = b;
    c[3].x = x1;
    c[3].y = y1;
    sub_1B100((int *)c, 4, 0);
}

/* the same from corner to corner */
void sub_81E40(int x0, int y0, int x1, int y1, unsigned int colour, unsigned char first, unsigned char second)
{
    Corner c[4];
    unsigned int a, b;
    colour &= ~0xFF;
    b = second | colour;
    a = first | colour;
    c[0].colour = a;
    c[0].x = x0;
    c[0].y = y0;
    c[1].colour = b;
    c[1].x = x1;
    c[1].y = y0;
    c[2].colour = b;
    c[2].x = x0;
    c[2].y = y1;
    c[3].colour = 0;
    c[3].x = x1;
    c[3].y = y1;
    sub_1B100((int *)c, 4, 0);
}


#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))

/* one byte of a colour between two: part 0 is a, 1 is b */
#define MIX_BYTE(a, b, part, shift) ((unsigned int)((int)((a) >> (shift) & 0xFF) * (1.0f - (part)) + (int)((b) >> (shift) & 0xFF) * (part)))

/* a place on the screen */
typedef struct BarPlace {
    int x, y;
} BarPlace;

/* the stretch of the bar from start on, length long, in up to three pieces: the round ends of 8 pixels and the middle */
static __forceinline void barFill(BarPlace at, int y1, int width, int start, int length, unsigned int left, unsigned int right)
{
    int end;

    if (start < 8) {
        int n = start + length < 8 ? length : 8;
        n -= start;
        sub_1BA70((float)(at.x + start), (float)at.y, (float)(at.x + start + n), (float)y1, start << 4, 0, (start + n) << 4, 256, left, left, left, left);
    }
    end = width - 8;
    if (start < end && start + length >= 8) {
        int from = start < 8 ? 8 : start;
        int n;
        if (start + length < end)
            n = length - from + start;
        else
            n = width - from - 8;
        sub_1BA70((float)(at.x + from), (float)at.y, (float)(at.x + from + n), (float)y1, 128, 0, 384, 256, left, right, left, right);
    }
    if (start + length >= end) {
        int from = start < end ? end : start;
        int n = length - from + start;
        sub_1BA70((float)(at.x + from), (float)at.y, (float)(at.x + from + n), (float)y1, (from - end + 24) << 4, 0, (n - end + from + 24) << 4, 256, right, right, right, right);
    }
}

/* the same pieces for the frame, out of the lower half of the texture */
static __forceinline void barFrame(BarPlace at, int y1, int width, int start, int length, unsigned int frame)
{
    int end;

    if (start < 8) {
        int n = start + length < 8 ? length : 8;
        n -= start;
        sub_1F090(at.x + start, at.y, at.x + start + n, y1, start << 4, 256, (start + n) << 4, 512, frame);
    }
    end = width - 8;
    if (start < end && start + length >= 8) {
        int from = start < 8 ? 8 : start;
        int n;
        if (start + length < end)
            n = length - from + start;
        else
            n = width - from - 8;
        sub_1F090(at.x + from, at.y, at.x + from + n, y1, 128, 256, 384, 512, frame);
    }
    if (start + length >= end) {
        int from = start < end ? end : start;
        int n = length - from + start;
        sub_1F090(at.x + from, at.y, at.x + from + n, y1, (from - end + 24) << 4, 256, (n - end + from + 24) << 4, 512, frame);
    }
}

/* A bar that is filled up to value (0 to 1) in a colour between two, the rest in the first of them, with a frame; the texture has round ends of
   8 pixels. With fromRight it is filled from the right.
   FORM UNCERTAIN: x and y are handed to the pieces as one record; that there was a record is a guess. Shown: the start of the middle piece is kept in the word of the parameter x (0x81762, 0x8176C, 0x81774).
   Our compiler gives that word away only in the texts that use x on every way in front of the pieces; an unread x + width beside y1 gives the same bytes. */
void sub_814B0(float value, int x, int y, int width, int height, unsigned int frame, unsigned int colour0, unsigned int colour1, int fromRight)
{
    unsigned int alpha, red, green, blue, mixed, left, right;
    int start, length;
    int y1 = y + height;
    BarPlace at;

    at.x = x;
    at.y = y;
    sub_1ED50(g_textureDefs[259].texId);
    if (value > 1.0f)
        value = 1.0f;
    else if (value < 0.0f)
        value = 0.0f;
    alpha = MIX_BYTE(colour0, colour1, value, 24);
    red = MIX_BYTE(colour0, colour1, value, 16);
    green = MIX_BYTE(colour0, colour1, value, 8);
    blue = MIX_BYTE(colour0, colour1, value, 0);
    mixed = (alpha << 24) | (red << 16) | (green << 8) | blue;
    if (fromRight) {
        start = (int)(width * (1.0f - value));
        length = width - start;
        left = SWAP_COLOUR(mixed);
        right = SWAP_COLOUR(colour0);
    } else {
        length = (int)(width * value);
        start = 0;
        left = SWAP_COLOUR(colour0);
        right = SWAP_COLOUR(mixed);
    }
    barFill(at, y1, width, start, length, left, right);
    if (fromRight) {
        length = start;
        start = 0;
    } else {
        start = length;
        length = width - length;
    }
    barFrame(at, y1, width, start, length, frame);
}

/* a frame around a rectangle, filled when fill is not 0 */
void sub_81EC0(int x0, int y0, int x1, int y1, int fill, unsigned int colour)
{
    x0 -= 8;
    y0 -= 8;
    x1 += 8;
    y1 += 8;
    if (fill)
        sub_1EFB0(x0 + 8, y0 + 8, x1 - 8, y1 - 8, fill);
    sub_1ED50(g_textureDefs[256].texId);      /* a frame: corners and edges of 8 pixels */
    sub_1F090(x0, y0, x0 + 8, y0 + 8, 0, 0, 128, 128, colour);
    sub_1F090(x1 - 8, y0, x1, y0 + 8, 256, 0, 384, 128, colour);
    sub_1F090(x0, y1 - 8, x0 + 8, y1, 0, 256, 128, 384, colour);
    sub_1F090(x1 - 8, y1 - 8, x1, y1, 256, 256, 384, 384, colour);
    sub_1F090(x0 + 8, y0, x1 - 8, y0 + 8, 128, 0, 256, 128, colour);
    sub_1F090(x0 + 8, y1 - 8, x1 - 8, y1, 128, 256, 256, 384, colour);
    sub_1F090(x0, y0 + 8, x0 + 8, y1 - 8, 0, 128, 128, 256, colour);
    sub_1F090(x1 - 8, y0 + 8, x1, y1 - 8, 256, 128, 384, 256, colour);
}

/* the names of the pictures for the cursor and the like, and which groups they belong to */
#define NUM_ICONS 75
extern char byte_701CE8[NUM_ICONS][38];
extern int  dword_4D9528[NUM_ICONS];
extern MenuSounds dword_4D94E8, dword_4D9510;

/* loads the pictures that the present mode needs */
void sub_81220(void)
{
    int i;

    for (i = 0; i < NUM_TEXTURES; i++)
        if (sub_80F40(g_textureDefs[i].groups))
            texLoad(i);
    for (i = 0; i < NUM_ICONS; i++) {
        dword_7BA040[i] = -1;
        if (sub_80F40(dword_4D9528[i])) {
            sprintf(byte_701CE8[i], "textures/misc/mm_cursor%d.raw", i + 1);
            sub_63B40(byte_701CE8[i], 0);
            dword_7BA040[i] = 0;
        }
    }
}

/* takes the numbers of the pictures that were loaded */
void sub_812F0(void)
{
    int i;

    dword_7BA16C = 1;
    for (i = 0; i < NUM_TEXTURES; i++) {
        if (g_textureDefs[i].groups != 0x40000000)
            g_textureDefs[i].texId = -1;
        if (g_textureDefs[i].fileName) {
            LoadFile *file = sub_63310(g_textureDefs[i].fileName);
            if (file)
                g_textureDefs[i].texId = file->size;
        }
    }
    dword_7E72A0[0] = g_textureDefs[666].texId;
    dword_7E72A0[1] = g_textureDefs[667].texId;
    dword_7E72A0[2] = g_textureDefs[668].texId;
    dword_7E72A0[3] = g_textureDefs[669].texId;
    dword_7E72A0[4] = g_textureDefs[670].texId;
    dword_7E72A0[5] = g_textureDefs[671].texId;
    dword_7E72A0[6] = g_textureDefs[672].texId;
    dword_7E72A0[7] = g_textureDefs[665].texId;
    dword_7E72A0[8] = g_textureDefs[674].texId;
    for (i = 0; i < NUM_ICONS; i++)
        if (dword_7BA040[i] >= 0)
            dword_7BA040[i] = sub_63310(byte_701CE8[i])->size;
    if (dword_79094C <= 100)
        dword_7BA178 = &dword_4D94E8;
    else
        dword_7BA178 = &dword_4D9510;
}
