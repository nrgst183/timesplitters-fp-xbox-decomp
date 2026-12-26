/* 0x2A200-0x2A626 and 0x2D560: texture swizzling masks, the table of effects, two pictures of a ramp and a spot */
#include <xtl.h>
#include <xgraphics.h>
#include <math.h>
#include "types.h"
#include "cpu.h"
extern "C" {
#include "texture.h"
#include "sound.h"
}

extern "C" {

#include "effect.h"
extern int dword_6654E8[];      /* header of a cube texture */

extern int dword_4B9184, dword_4B9188, dword_4B917C, dword_4B9180;
extern const Effect *dword_665470;

int  sub_2D3E0(unsigned short edge, unsigned short format);
void sub_2D420(unsigned short edge, unsigned short format, void *texture, void *data);
void sub_2D560(void *texture);

void sub_2A280(void)
{
    int size;
    dword_665470 = 0;
    dword_4B917C = -1;
    size = sub_2D3E0(64, 1);
    sub_2D420(64, 1, dword_6654E8, XPhysicalAlloc(size, MAXULONG_PTR, 0, PAGE_READWRITE));
    sub_2D560(dword_6654E8);
}

/* the effect to draw with, -1 = none */
int sub_2A2D0(int effect)
{
    sub_22FF0();
    dword_4B9180 = -1;
    dword_4B917C = effect;
    if (effect < 0)
        dword_665470 = 0;
    else
        dword_665470 = &unk_476270[effect];
    return effect;
}

void sub_2A310(int pass)
{
    dword_4B9180 = pass;
}

void sub_2A320(void)
{
    sub_22FF0();
    if (dword_665470->end)
        dword_665470->end();
}

void sub_2A340(void)
{
    dword_665470->begin(dword_4B9180);
}

int sub_2A360(void)
{
    return dword_665470->passes();
}

#define COLOUR(a, r, g, b) ((((((((unsigned int)(a) & 0xFF) << 8) | ((r) & 0xFF)) << 8) | ((g) & 0xFF)) << 8) | ((b) & 0xFF))

/* fills a texture with a ramp from black to white, bent by power */
static void sub_2A370(int texture, float power)
{
    TexInfo *t = &g_texTable->info[texture];
    int width = t->width, height = t->height;
    D3DLOCKED_RECT locked;
    int x, y;
    unsigned int *pixels;
    D3DTexture_LockRect((D3DTexture *)t, 0, &locked, 0, 0);
    t->unk20 = 1;
    t->unk21 = 1;
    Swizzler s(width, height, 1);
    pixels = (unsigned int *)locked.pBits;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            unsigned int at = s.Get2D();
            unsigned int v = (unsigned int)(powf((float)x / (float)(width - 1), power) * 255.0f);
            pixels[at] = COLOUR(255, v, v, v);
            s.IncU();
        }
        s.IncV();
    }
}

/* fills a texture with a spot: alpha across, colour down */
static void sub_2A470(int texture)
{
    TexInfo *t = &g_texTable->info[texture];
    int width = t->width, height = t->height;
    D3DLOCKED_RECT locked;
    int x, y;
    unsigned int *pixels;
    D3DTexture_LockRect((D3DTexture *)t, 0, &locked, 0, 0);
    t->unk20 = 1;
    t->unk21 = 1;
    Swizzler s(width, height, 1);
    pixels = (unsigned int *)locked.pBits;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            unsigned int at = s.Get2D();
            unsigned int v = (unsigned int)(cosf((float)y / (float)(height - 1) * 1.5707964f) * 255.0f);
            unsigned int a = (unsigned int)(cosf((float)x / (float)(width - 1) * 1.5707964f) * 255.0f);
            if (y == 0 || y == height - 1)
                v = 0;
            if (x == 0 || x == width - 1)
                a = 0;
            pixels[at] = COLOUR(a, v, v, v);
            s.IncU();
        }
        s.IncV();
    }
}

void sub_2A5D0(void)
{
    dword_665470 = 0;
    dword_4B917C = -1;
    dword_4B9184 = -1;
    dword_4B9188 = -1;
    sub_185D0(4096, 1, &dword_4B9184);
    sub_2A370(dword_4B9184, 16.0f);
    sub_185D0(32, 32, &dword_4B9188);
    sub_2A470(dword_4B9188);
}

unsigned int sub_2D480(float x, float y, float z);

/* fills a cube texture with the directions to its points, length 1, as colours */
void sub_2D560(void *texture)
{
    unsigned int size = FIELD(unsigned short, texture, 0x18);
    unsigned int *pixels = (unsigned int *)operator new(size * size * 16);
    unsigned int face, x, y;
    for (face = 0; face < 6; face++) {
        unsigned int *out = pixels;
        D3DSurface *surface = D3DCubeTexture_GetCubeMapSurface2((D3DCubeTexture *)texture, (D3DCUBEMAP_FACES)face, 0);
        D3DLOCKED_RECT locked;
        for (y = 0; y < size; y++) {
            float v = (float)y / (float)(size - 1) * 2.0f - 1.0f;
            for (x = 0; x < size; x++) {
                float u = (float)x / (float)(size - 1) * 2.0f - 1.0f;
                Vec3 dir;
                float square;
                switch (face) {
                case 0:
                    dir.x = 1.0f;
                    dir.y = 0.0f - v;
                    dir.z = 0.0f - u;
                    break;
                case 1:
                    dir.x = -1.0f;
                    dir.y = 0.0f - v;
                    dir.z = u;
                    break;
                case 2:
                    dir.x = u;
                    dir.y = 1.0f;
                    dir.z = v;
                    break;
                case 3:
                    dir.x = u;
                    dir.y = -1.0f;
                    dir.z = 0.0f - v;
                    break;
                case 4:
                    dir.x = u;
                    dir.y = 0.0f - v;
                    dir.z = 1.0f;
                    break;
                case 5:
                    dir.x = 0.0f - u;
                    dir.y = 0.0f - v;
                    dir.z = -1.0f;
                    break;
                }
                square = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
                if (square > 0.0000001f) {
                    float inv = divSqrt(1.0f, square);
                    dir.x = inv * dir.x;
                    dir.y = inv * dir.y;
                    dir.z = inv * dir.z;
                }
                *out++ = sub_2D480(dir.x, dir.y, dir.z);
            }
        }
        D3DSurface_LockRect(surface, &locked, 0, 0);
        XGSwizzleRect(pixels, 0, 0, locked.pBits, size, size, 0, 4);
        D3DResource_Release(surface);
    }
    operator delete(pixels);
}

}
