#include <string.h>
#include <stdio.h>
#include "texture.h"
#include "draw.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "model.h"
#include "loadList.h"
#include "actors.h"
#include "pak.h"
#include "prims.h"
#include "drawcalls.h"
#include "loading.h"
#include "text.h"
#include "soundcalls.h"

/* texture table and small render state helpers */


typedef struct { void *data; int size; int texture; int used; } TexUse;     /* memory for textures made by the game */

extern int     dword_54EF10;
extern TexUse  dword_54EF28[];
extern TexBank dword_54EF14[1];
extern int     dword_4B85CC;
extern int     dword_4B917C, dword_4B9184, dword_4B9188;


void sub_18200(void) { sub_63B40("host0:textures/misc/blank.raw", 0); }

void  texReplaceId(int oldId, int newId);
TexInfo *sub_1ECE0(int texture);
void  sub_2A5D0(void);
void __stdcall XGSetTextureHeader(int width, int height, int levels, int usage, int format, int pool, TexInfo *texture, int data, int pitch);
void __stdcall D3DResource_Register(void *resource, void *data);
void *__stdcall D3DDevice_GetBackBuffer2(int index);
void __stdcall D3DDevice_CopyRects(void *from, int *rects, int count, void *to, int *points);
int __stdcall XGetSectionHandleA(char *name);
int __stdcall XGetSectionSize(int section);
void *__stdcall XLoadSectionByHandle(int section);
int __stdcall XFreeSectionByHandle(int section);

/* a free entry of the texture table, -1 when it is full */
static int sub_180E0(void)
{
    int i = g_texTable->unk08;
    if (i >= 0) {
        g_texTable->unk08 = i - 1;
        return i;
    }
    for (i = 0; i < g_texTable->count; i++)
        if (g_texTable->info[i].flags & 0x800000) {
            g_texTable->info[i].flags &= ~0x800000;
            return i;
        }
    return -1;
}

/* pack the entries that stay at the end of the table and clear the others */
void sub_18130(int bank)
{
    TexBank *b = &dword_54EF14[bank];
    int i;
    b->unk08 = b->count - 1;
    for (i = b->count - 1; i >= 0; i--)
        if (b->info[i].flags & 0x20000) {
            if (i != b->unk08) {
                b->info[b->unk08] = b->info[i];
                texReplaceId(i, b->unk08);
            }
            b->unk08--;
        }
    for (i = 0; i < b->count; i++)
        if (!(b->info[i].flags & 0x20000)) {
            memset(&b->info[i], 0, sizeof(TexInfo));
            b->info[i].file = -1;
        }
    memset(b->usage, 0, b->count);
}

/* free the entries of textures made by the game */
void sub_18210(int bank)
{
    TexBank *b = &dword_54EF14[bank];
    int i;
    for (i = 0; i < b->count; i++) {
        TexInfo *t = &g_texTable->info[i];
        if (t->flags & 0x100000) {
            memset(t, 0, sizeof(TexInfo));
            t->flags |= 0x800000;
            t->file = -1;
        }
    }
}

/* memory for a texture made by the game: a free piece of the same size, or a new one */
static void *sub_18270(int texture, int size)
{
    int i;
    for (i = 0; i < dword_54EF10; i++)
        if (!dword_54EF28[i].used && size == dword_54EF28[i].size) {
            dword_54EF28[i].used = 1;
            dword_54EF28[i].texture = texture;
            return dword_54EF28[i].data;
        }
    dword_54EF28[dword_54EF10].data = memAllocAligned(128, (size + 15) & ~15, 1);
    dword_54EF28[dword_54EF10].size = size;
    dword_54EF28[dword_54EF10].used = 1;
    dword_54EF28[dword_54EF10].texture = texture;
    dword_54EF10++;
    return dword_54EF28[dword_54EF10 - 1].data;
}

void sub_18340(void)
{
    int i;
    sub_18210(0);
    for (i = 0; i < 32; i++) {
        dword_54EF28[i].used = 0;
        dword_54EF28[i].texture = -1;
    }
    g_texTable = &dword_54EF14[0];
    sub_2A5D0();
}

static void texForget(int texture)
{
    int i;
    for (i = 0; i < dword_54EF10; i++) {
        if (dword_54EF28[i].texture == texture) {
            dword_54EF28[i].used = 0;
            dword_54EF28[i].texture = -1;
            return;
        }
    }
}

int sub_18380(int a) { return *(int *)(a + 36); }

/* an entry for a texture of that size */
static void texSetSize(int texture, int width, int height)
{
    TexInfo *t = &g_texTable->info[texture];
    t->unk21 = 0;
    t->unk20 = 0;
    t->flags = 0;
    t->format = 0;
    t->unk24 = width;
    t->unk28 = height;
    t->width = width;
    t->height = height;
    t->unk23 = 0xFF;
}

/* make an empty texture, 32 bits for each pixel */
char sub_185D0(int width, int height, int *out)
{
    TexInfo *t;
    *out = sub_180E0();
    texSetSize(*out, width, height);
    t = &g_texTable->info[*out];
    XGSetTextureHeader(width, height, 1, 0, 6, 0, t, 0, width * 4);
    D3DResource_Register(t, sub_18270(*out, (width * height * 4 + 127) & ~127));
    t->flags |= 0x100000;
    t->width = width;
    t->height = height;
    t->unk20 = 0;
    t->unk21 = 0;
    return 0;
}

/* the same, not swizzled: something can be drawn into it */
void sub_18680(int width, int height, int *out)
{
    TexInfo *t;
    *out = sub_180E0();
    texSetSize(*out, width, height);
    t = &g_texTable->info[*out];
    XGSetTextureHeader(width, height, 1, 0, 18, 0, t, 0, width * 4);
    D3DResource_Register(t, sub_18270(*out, (width * height * 4 + 127) & ~127));
    t->width = width;
    t->height = height;
    t->unk20 = 1;
    t->unk21 = 1;
    t->flags |= 0x8100000;
}

/* a view that is drawn into a texture of its own */
void sub_18730(int width, int height, PlayerView *view, int *out)
{
    TexInfo *t;
    sub_18680(width, height, out);
    t = &g_texTable->info[*out];
    view->flags = (view->flags & ~0x10) | 8;
    view->unk220 = *out;
    sub_55D90(&view->camera, 0, 0, t->unk24, t->unk28);
}

typedef struct { int x, y; } CopyPoint;

/* copy a rectangle of a texture to the corner of another */
void sub_18790(int to, int from, int x, int y, int width, int height)
{
    ClipRect rect;
    TexInfo *src = sub_1ECE0(from);
    TexInfo *dst = sub_1ECE0(to);
    if (src && dst) {
        CopyPoint point;
        void *a, *b;
        sub_22FF0();
        point.x = 0;
        point.y = 0;
        rect.left = NOT_NEGATIVE(x);
        rect.top = NOT_NEGATIVE(y);
        rect.right = LOWER(x + width, src->width);
        rect.bottom = LOWER(y + height, src->height);
        a = D3DTexture_GetSurfaceLevel2(src, 0);
        b = D3DTexture_GetSurfaceLevel2(dst, 0);
        D3DDevice_CopyRects(a, (int *)&rect, 1, b, (int *)&point);
        D3DResource_Release(a);
        D3DResource_Release(b);
    }
}


/* copy a rectangle of the screen to the corner of a texture */
void sub_18860(int texture, int x, int y, int width, int height)
{
    TexInfo *t = &g_texTable->info[texture];
    CopyPoint point;
    ClipRect rect;
    void *to, *screen;
    sub_22FF0();
    point.x = 0;
    point.y = 0;
    rect.left = NOT_NEGATIVE(x);
    rect.top = NOT_NEGATIVE(y);
    rect.right = LOWER(x + width, dword_4E8CF0 - 1);
    rect.bottom = LOWER(y + height, dword_4E8CF4 - 1);
    to = D3DTexture_GetSurfaceLevel2(t, 0);
    screen = D3DDevice_GetBackBuffer2(0);
    D3DDevice_CopyRects(screen, (int *)&rect, 1, to, (int *)&point);
    D3DResource_Release(screen);
    D3DResource_Release(to);
}

void sub_18910(int texture, int b, int c)
{
    TexInfo *t = &g_texTable->info[texture];
    sub_22FF0();
    sub_18860(texture, b, c, t->unk24, t->unk28);
}

/* copy the corner of the screen to a texture of that size */
void sub_18950(int texture)
{
    TexInfo *t = &g_texTable->info[texture];
    ClipRect rect;
    void *to, *screen;
    sub_22FF0();
    rect.left = 0;
    rect.top = 0;
    rect.right = t->unk24;
    rect.bottom = t->unk28;
    to = D3DTexture_GetSurfaceLevel2(t, 0);
    screen = D3DDevice_GetBackBuffer2(0);
    D3DDevice_CopyRects(screen, (int *)&rect, 1, to, 0);
    D3DResource_Release(screen);
    D3DResource_Release(to);
}

void sub_189C0(int texture, int left, int top, int right, int bottom)
{
    TexInfo *t = &g_texTable->info[texture];
    ClipRect rect;
    void *to, *screen;
    sub_22FF0();
    rect.left = left;
    rect.top = top;
    rect.right = right;
    rect.bottom = bottom;
    to = D3DTexture_GetSurfaceLevel2(t, 0);
    screen = D3DDevice_GetBackBuffer2(0);
    D3DDevice_CopyRects(screen, (int *)&rect, 1, to, 0);
    D3DResource_Release(screen);
    D3DResource_Release(to);
}

/* the next power of two */
static __inline int roundUp2(int x)
{
    int shift = 0;
    if (!(x & (x - 1)))
        return x;
    while (x) {
        x >>= 1;
        shift++;
    }
    return 1 << shift;
}

/* an entry of the texture table for a loaded file */
static int sub_18390(XbtHeader *file, TexRef *ref, int *out)
{
    int width = file->width;
    int height = file->height;
    int realWidth = file->realWidth;
    int realHeight = file->realHeight;
    int numMipmaps = file->numMipmaps;
    int format = file->format;
    int unk18 = file->unk18;
    float unk1C = file->unk1C;
    float unk20 = file->unk20;
    int type;
    switch (format) {
    case 0: type = 12; break;
    case 1: type = 14; break;
    case 2: type = 6; break;
    case 3: type = 5; break;
    case 4: type = 15; break;
    case 5: type = 25; break;
    case 6: type = 0; break;
    case 7: type = 26; break;
    }
    if (width >= 0 && height >= 0) {
        int i = sub_180E0();
        TexInfo *t = &g_texTable->info[i];
        if (ref) {
            t->flags = ref->flags;
            t->unk20 = ref->unk04[1] & 1;
            t->unk21 = ref->unk04[1] & 2;
        } else {
            t->unk21 = 0;
            t->unk20 = 0;
            t->flags = 0;
        }
        t->unk23 = unk18;
        t->unk2C = unk1C;
        t->unk30 = unk20;
        t->format = format;
        t->unk24 = roundUp2(width);
        t->unk28 = roundUp2(height);
        t->width = roundUp2(realWidth);
        t->height = roundUp2(realHeight);
        XGSetTextureHeader(roundUp2(width), roundUp2(height), numMipmaps + 1, 0, type, 0, t, 0, width);
        D3DResource_Register(t, file + 1);
        *out = i;
        file->index = i;
        return i;
    }
    *out = -1;
    return width;
}

/* load a texture file, the .xbt in place of the .raw */
void sub_18A50(char *name, TexRef *format, int *out)
{
    char buffer[128];
    int size;
    if (out)
        *out = -1;
    if (!strcmp(name + strlen(name) - 3, "raw")) {
        char *end;
        sprintf(buffer, "%s", name);
        end = buffer + strlen(buffer);
        end[-3] = 'x';
        end[-2] = 'b';
        end[-1] = 't';
        name = buffer;
    }
    size = pakFileSize(name);
    if (size > 0) {
        int keep = format && (format->flags & 0x20000);
        void *data = pakGetFile(name, 0);
        void *copy;
        if (!data) {
            copy = memAllocAligned(128, (size + 15) & ~15, keep ? 2 : 1);
            pakFileRead(name, copy, size);
        } else if (keep) {
            copy = memAllocAligned(128, (size + 15) & ~15, 2);
            memcpy(copy, data, size);
        } else
            copy = data;
        sub_18390(copy, format, out);
    }
}

void debugNull();

/* load a texture by its number, unless it is there */
int sub_18B90(int id, TexRef *ref, int *out)
{
    char name[1000];
    int index;
    int size, i;

    if (out)
        *out = -1;
    index = -1;
    for (i = g_texTable->unk08 + 1; i < g_texTable->count; i++)
        if (g_texTable->info[i].file == id) {
            if (out)
                *out = i;
            return i;
        }
    sprintf(name, "host0:textures/%06x.xbt", id);
    size = pakFileSize(name);
    debugNull(name, 1);
    if (size > 0) {
        XbtHeader *file = pakGetFile(name, 0);
        if (!file) {
            file = memAllocAligned(128, (size + 15) & ~15, 1);
            pakFileRead(name, file, size);
        }
        sub_18390(file, ref, &index);
        g_texTable->usage[index] = ref->flags;
        g_texTable->info[index].file = id;
        i = index;
    } else
        i = -1;
    if (out)
        *out = i;
    return i;
}

/* begin: the table is empty but for the font in the executable */
void sub_18D20(void)
{
    int section;
    sub_23270(0);
    dword_54EF10 = 0;
    sub_18130(0);
    sub_18340();
    section = XGetSectionHandleA("fixedfont");
    if (section != -1) {
        int size = XGetSectionSize(section);
        void *data = XLoadSectionByHandle(section);
        void *copy = memAllocAligned(128, (size + 15) & ~15, 1);
        TexRef ref;
        memcpy(copy, data, size);
        ref.tex = -1;
        ref.unk04[1] = 3;
        ref.flags = 0;
        sub_18390(copy, &ref, &dword_4B85CC);
        XFreeSectionByHandle(section);
    } else
        dword_4B85CC = -1;
}

void texTableInit(void)
{
    dword_54EF14[0].count = 2048;
    dword_54EF14[0].info = memAlloc(2048 * sizeof(TexInfo), 2);
    dword_54EF14[0].usage = memAlloc((dword_54EF14[0].count + 15) & ~15, 2);
}

void texRelease(int texture)
{
    if (g_texTable->info[texture].flags & 0x8000000)
        texForget(texture);
    g_texTable->info[texture].flags |= 0x800000;
}

void __stdcall D3DDevice_SetStreamSource(int stream, int data, int stride);
void __stdcall D3DDevice_LoadVertexShaderProgram(int program, int address);
void __stdcall D3DDevice_SetPixelShaderProgram(int program);

typedef struct { int handle; int data; } VtxStream;
extern VtxStream dword_54F168[256];

void sub_19240(int stream, int stride)
{
    D3DDevice_SetStreamSource(0, dword_54F168[stream & 0xFF].data, stride);
}

/* handles carry the slot in the low byte and a use count above it */
/* a buffer is gone: whatever stream it was in is free again */
void sub_192A0(void *data)
{
    int i;

    for (i = 0; i < 256; i++) {
        VtxStream *v = &dword_54F168[i];
        if (v->data == (int)data) {
            v->handle &= ~0xFF;
            v->data = 0;
        }
    }
}

int sub_19260(int data)
{
    int i;
    for (i = 0; i < 256; i++) {
        VtxStream *v = &dword_54F168[i];
        if (!v->data) {
            v->data = data;
            v->handle += i + 256;
            return v->handle;
        }
    }
    return 0;
}

int sub_21760(AnimSlot *slot)
{
    int out;
    animSlotGetFrames(slot, &out, 0);
    return out;
}

/* sound request, filled with defaults by 0x45390 and started by 0x45820 */

int sub_21780(int sound)
{
    SoundRequest r;
    sub_45390(&r);
    r.id = sound;
    return sub_45820(&r);
}

int sub_21860(int sound, int delay, float volume)
{
    SoundRequest r;
    sub_45390(&r);
    r.id = sound;
    r.delay = delay;
    r.volume = volume;
    return sub_45820(&r);
}

int sub_218A0(int sound, float volume)
{
    SoundRequest r;
    sub_45390(&r);
    r.id = sound;
    r.volume = volume;
    return sub_45820(&r);
}

int sub_218D0(int sound, float volume)
{
    SoundRequest r;
    sub_45390(&r);
    r.flags |= 0x200;
    r.id = sound;
    r.volume = volume;
    return sub_45820(&r);
}

int  __stdcall D3DDevice_CreateVertexBuffer2(int size);
void *__stdcall D3DVertexBuffer_Lock2(int buffer, int flags);
int  __stdcall D3DDevice_InsertFence(void);
void __stdcall D3DDevice_BlockOnFence(int fence);

/* room for count vertices; first: the number of the first one */
char *sub_18DE0(int stride, int count, int *first)
{
    VtxStore *b = &dword_54F128[dword_55F988];
    int start = b->used;
    int size = stride * count;
    int end;
    int buffer;
    char *p;
    if (start % stride)
        start += stride - start % stride;
    end = size + start;
    if (end >= 0x80000) {
        sub_22FF0();
        b->fence = D3DDevice_InsertFence();
        b->numFences++;
        dword_55F988 = (dword_55F988 + 1) % 2;
        b = &dword_54F128[dword_55F988];
        start = 0;
        if (b->numFences > 0)
            D3DDevice_BlockOnFence(b->fence);
        *first = b->used = 0;
        end = size;
    } else
        *first = start / stride;
    dword_55F98C = b->stream;
    buffer = b->buffer;
    p = (char *)D3DVertexBuffer_Lock2(buffer, 48) + start;
    b->used = end;
    return p;
}

int  sub_1E8D0(int);
unsigned char sub_21740(void);

/* begin count vertices of a primitive (an unknown one leaves the type unset, as in the original) */
void sub_18EA0(int primitive, int format, int state, int count)
{
    char flush = 0;
    int type;
    switch (primitive) {
    case 1:
        if (count == 2)
            type = 2;
        else {
            type = 4;
            flush = 1;
        }
        break;
    case 8:
        type = 2;
        break;
    case 2:
        if (count == 3)
            type = 5;
        else {
            type = 6;
            flush = 1;
        }
        break;
    case 3:
        type = 5;
        break;
    case 5:
        type = 1;
        break;
    case 6:
        type = 8;
        break;
    case 7:
        type = 9;
        break;
    }
    if (dword_55F96C != dword_55F970)
        flush = 1;
    if (byte_4B9074)
        flush = 1;
    if (byte_563910)
        flush = 1;
    if (sub_21740())
        flush = 1;
    if (type != dword_4B85D8 || flush) {
        sub_22FF0();
        dword_4B85D8 = type;
    }
    if (dword_4B85DC != format || dword_4B85E4 != state) {
        sub_22FF0();
        dword_4B85DC = format;
        dword_4B85E4 = state;
        dword_4B85E0 = sub_1E8D0(format);
    }
    g_vtxOut = (float *)sub_18DE0(dword_4B85E0, count, &primitive);
    if (dword_4B85D0 == -1) {
        dword_4B85D0 = primitive;       /* now the number of the first vertex */
        dword_4B85D4 = primitive + count;
    } else
        dword_4B85D4 += count;
}

/* begin count indices; 1: joined to the strip before with two more */
int sub_18FF0(int primitive, int state, int count)
{
    char flush = 0;
    int join = 0;
    int type;
    switch (primitive) {
    case 8:
        type = 2;
        break;
    case 1:
        type = 4;
        flush = 1;
        break;
    case 2:
        type = 6;
        flush = 1;
        break;
    case 3:
        type = 5;
        break;
    case 4:
        type = 6;
        join = dword_55F970 > dword_55F96C;
        break;
    }
    if (dword_55F970 + count >= 0x8000) {
        sub_22FF0();
        join = 0;
        dword_55F96C = 0;
        dword_55F970 = 0;
    }
    if (dword_4B85E4 != state) {
        sub_22FF0();
        dword_4B85E4 = state;
    }
    if (sub_21740())
        flush = 1;
    if (byte_4B9074)
        flush = 1;
    if (type != dword_4B85D8 || flush) {
        sub_22FF0();
        dword_4B85D8 = type;
        join = 0;
    }
    dword_55F978 = &word_54F968[dword_55F970];
    if (join)
        count += 2;
    dword_55F970 += count;
    return join;
}

void sub_192F0(void)
{
    int i;
    for (i = 0; i < 256; i++) {
        dword_54F168[i].data = 0;
        dword_54F168[i].handle = 256;
    }
    for (i = 0; i < 3; i++) {
        VtxStore *b = &dword_54F128[i];
        b->buffer = D3DDevice_CreateVertexBuffer2(0x80000);
        dword_54F128[i].used = 0;
        dword_54F128[i].fence = -1;
        dword_54F128[i].numFences = 0;
        dword_54F128[i].stream = sub_19260(dword_54F128[i].buffer);
    }
}

/* the state of the drawing, one record of 0x17C bytes at 0x55FA00: sub_194D0 clears it as a whole, and in the original no store to a field moves in front of that.
   The rest of the source still names its fields one by one (unk_55FA00, dword_55FAD0 .. dword_55FB78) */
typedef struct {
    Mtx   camera;               /* 0x00 */
    Mtx   unk40;
    Mtx   both;                 /* 0x80 the product of the two, sub_19610 */
    int   texture[4];           /* 0xC0 in each stage, -1 = none */
    int   changed;              /* 0xD0 1: `both` has to be worked out again */
    int   width, height;        /* 0xD4 of what is drawn into */
    int   unkDC, unkE0, unkE4, unkE8;
    int   unkEC;
    void *unkF0, *unkF4;
    int   unkF8, unkFC;
    unsigned int unk100, unk104;
    int   unk108, unk10C, unk110, unk114;
    unsigned int unk118;
    int   unk11C, unk120;
    float unk124;
    int   unk128;
    char  unk12C[0x20];
    float unk14C, unk150, unk154, unk158, unk15C;
    float unk160;
    int   unk164, unk168;
    int   keep;                 /* 0x16C 1 while vertices are kept */
    float *unk170;
    VtxRecord *kept;            /* 0x174 */
    int   unk178;
} DrawState;

#define DRAW_STATE (*(DrawState *)&unk_55FA00)

/* everything at the start. The stores are in the order that gives the original's code; it leaves open where the three colours and unk124 stood */
void sub_194D0(void)
{
    int i;

    memset(dword_55F998, 0, 100);
    memset(&DRAW_STATE, 0, sizeof(DrawState));
    DRAW_STATE.changed = 1;
    for (i = 0; i < 4; i++)
        DRAW_STATE.texture[i] = -1;
    DRAW_STATE.unk168 = 0;
    DRAW_STATE.unk164 = 0;
    DRAW_STATE.keep = 0;
    DRAW_STATE.kept = 0;
    DRAW_STATE.unk178 = -1;
    DRAW_STATE.unk118 = 0x7F7F7F7F;
    DRAW_STATE.unk120 = 0;
    DRAW_STATE.unk11C = 0;
    DRAW_STATE.unk128 = 0;
    DRAW_STATE.unk124 = 0.0f;
    DRAW_STATE.unk14C = 1.0f;
    DRAW_STATE.unk150 = 1000.0f;
    DRAW_STATE.unk154 = 0.0f;
    DRAW_STATE.unk158 = 0.0f;
    DRAW_STATE.unk15C = 4.0f;
    DRAW_STATE.unkF8 = -1;
    DRAW_STATE.unkFC = -1;
    DRAW_STATE.unk100 = 0x7F7F7F7F;
    DRAW_STATE.unk104 = 0x7F7F7F7F;
    DRAW_STATE.unk108 = 1;
    DRAW_STATE.unk10C = 1;
    DRAW_STATE.unk110 = 0;
    DRAW_STATE.width = dword_4E8CF0;
    DRAW_STATE.height = dword_4E8CF4;
    DRAW_STATE.unkEC = -1;
    DRAW_STATE.unkF0 = 0;
    DRAW_STATE.unkF4 = 0;
    DRAW_STATE.unkDC = -1;
    DRAW_STATE.unkE4 = -1;
    DRAW_STATE.unkE0 = -1;
    DRAW_STATE.unkE8 = -1;
}

Mtx *sub_19610(void)
{
    if (dword_55FAD0) {
        matMul(&unk_55FA80, &unk_55FA00, &unk_55FA40);
        dword_55FAD0 = 0;
    }
    return &unk_55FA80;
}

int  sub_19640(void) { return dword_55FAF8; }

/* how the depth and the stencil are tested and written, 0 to 13; -1 leaves it. Returns the old number */
int sub_19650(int mode)
{
    int old = dword_55FAF8;

    if (mode == dword_55FAF8 || mode == -1)
        return old;
    sub_22FF0();
    stateSet(30, 1);
    stateSet(31, 1);
    switch (mode) {
    case 0:
        stateSet(26, 0x207);
        stateSet(27, 0);
        stateSet(3, 0);
        stateSet(15, 1);
        stateSet(16, 0x207);
        stateSet(20, 255);
        stateSet(19, 0);
        break;
    case 1:
        stateSet(26, 0x207);
        stateSet(27, 1);
        stateSet(3, 0);
        stateSet(15, 1);
        stateSet(16, 0x207);
        stateSet(20, 255);
        stateSet(19, 0);
        break;
    case 2:
        stateSet(26, 0x203);
        stateSet(27, 0);
        stateSet(3, 0);
        stateSet(15, 0);
        break;
    case 3:
        stateSet(26, 0x204);
        stateSet(27, 0);
        stateSet(3, 0);
        stateSet(15, 0);
        break;
    case 4:
        stateSet(26, 0x203);
        stateSet(27, 1);
        stateSet(3, 0);
        stateSet(15, 1);
        stateSet(16, 0x207);
        stateSet(20, 255);
        stateSet(19, 0);
        break;
    case 5:
        stateSet(26, 0x203);
        stateSet(27, 1);
        stateSet(1, 0x206);
        stateSet(3, 1);
        stateSet(2, 115);
        stateSet(15, 1);
        stateSet(16, 0x207);
        stateSet(20, 255);
        stateSet(19, 0);
        break;
    case 13:
        stateSet(26, 0x203);
        stateSet(27, 0);
        stateSet(1, 0x201);
        stateSet(3, 1);
        stateSet(2, 115);
        stateSet(15, 1);
        stateSet(16, 0x207);
        stateSet(20, 255);
        stateSet(19, 0);
        break;
    case 8:
        stateSet(26, 0x207);
        stateSet(27, 0);
        stateSet(3, 0);
        stateSet(15, 1);
        stateSet(16, 0x202);
        stateSet(20, 1);
        stateSet(19, 0x1E00);
        break;
    case 7:
        stateSet(26, 0x203);
        stateSet(27, 0);
        stateSet(3, 0);
        stateSet(15, 1);
        stateSet(16, 0x202);
        stateSet(20, 1);
        stateSet(19, 0x1E00);
        break;
    case 6:
        stateSet(26, 0x203);
        stateSet(27, 1);
        stateSet(3, 0);
        stateSet(15, 1);
        stateSet(16, 0x202);
        stateSet(20, 1);
        stateSet(19, 0x1E00);
        break;
    case 9:
        stateSet(26, 0x204);
        stateSet(27, 1);
        stateSet(3, 0);
        stateSet(15, 1);
        stateSet(16, 0x207);
        stateSet(20, 255);
        stateSet(19, 0);
        break;
    case 10:
        stateSet(26, 0x203);
        stateSet(27, 1);
        stateSet(1, 0x206);
        stateSet(3, 1);
        stateSet(2, 1);
        stateSet(15, 1);
        stateSet(16, 0x207);
        stateSet(20, 255);
        stateSet(19, 0);
        break;
    case 11:
        stateSet(26, 0x203);
        stateSet(27, 0);
        stateSet(1, 0x206);
        stateSet(3, 1);
        stateSet(2, 1);
        stateSet(15, 0);
        break;
    case 12:
        stateSet(26, 0x207);
        stateSet(27, 0);
        stateSet(15, 1);
        stateSet(16, 0x207);
        stateSet(20, 255);
        stateSet(19, 0);
        stateSet(1, 0x206);
        stateSet(3, 1);
        stateSet(2, 1);
        break;
    }
    dword_55FAF8 = mode;
    return old;
}

/* the same put together: which alpha is let through, compared with twice the value, which depth, and is the depth written? */
int sub_19B10(int alphaTest, int alpha, int unused1, int unused2, int depthTest, int depthWrite)
{
    int old = dword_55FAF8;

    sub_22FF0();
    dword_55FAF8 = -1;
    if (alphaTest) {
        stateSet(3, 1);
        stateSet(2, alpha * 2);
        switch (alphaTest) {
        case 1: stateSet(1, 0x200); break;
        case 2: stateSet(1, 0x207); break;
        case 3: stateSet(1, 0x201); break;
        case 4: stateSet(1, 0x203); break;
        case 5: stateSet(1, 0x202); break;
        case 6: stateSet(1, 0x206); break;
        case 7: stateSet(1, 0x204); break;
        case 8: stateSet(1, 0x205); break;
        }
    } else {
        stateSet(3, 0);
    }
    stateSet(27, depthWrite);
    switch (depthTest) {
    case 0: stateSet(26, 0x207); break;
    case 1: stateSet(26, 0x200); break;
    case 2: stateSet(26, 0x203); break;
    case 3: stateSet(26, 0x201); break;
    }
    return old;
}

/* how colours are mixed with what is there, 0 to 25. Returns the old number */
int sub_19D70(int mode)
{
    int old = dword_55FAFC;

    if (mode >= 15 && mode <= 23 && dword_55FB04 != dword_55FB00) {
        sub_22FF0();
        dword_55FB00 = dword_55FB04;
        stateSet(21, dword_55FB04 << 25);
    }
    if (mode == dword_55FAFC)
        return old;
    sub_22FF0();
    switch (mode) {
    case 0:
        stateSet(14, 0x302);
        stateSet(7, 0);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        break;
    case 14:
        stateSet(14, 1);
        stateSet(7, 0);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        break;
    case 24:
        stateSet(14, 1);
        stateSet(7, 1);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        dword_55FB00 = 0x7F7F7F7F;
        stateSet(21, 0xFE000000);
        break;
    case 3:
        stateSet(14, 0x302);
        stateSet(7, 1);
        stateSet(0, 1);
        stateSet(4, 0x800B);
        break;
    case 5:
        stateSet(14, 1);
        stateSet(7, 0x302);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        break;
    case 6:
        stateSet(14, 0x304);
        stateSet(7, 0x305);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        break;
    case 7:
        stateSet(14, 0x305);
        stateSet(7, 0x304);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        break;
    case 11:
        stateSet(14, 0);
        stateSet(7, 0x303);
        stateSet(4, 0x8006);
        stateSet(0, 1);
        break;
    case 1:
    case 15:
        stateSet(14, 0x302);
        stateSet(7, 0x303);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        break;
    case 2:
    case 16:
        stateSet(14, 0x302);
        stateSet(7, 1);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        break;
    case 10:
    case 19:
        stateSet(14, 0x306);
        stateSet(7, 0x302);
        stateSet(4, 0x8006);
        stateSet(0, 1);
        break;
    case 8:
        stateSet(14, 0x304);
        stateSet(7, 1);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        break;
    case 25:
        stateSet(14, 0);
        stateSet(7, 0x301);
        stateSet(0, 1);
        stateSet(4, 0x8006);
        break;
    }
    dword_55FAFC = mode;
    return old;
}

int  sub_19C50(int a, int b) { return sub_19650(b); }
int  sub_19D30(void) { return dword_55FB10; }
void sub_19D40(unsigned int a) { dword_55FB04 = a; }
int  sub_19D50(void) { return dword_55FAFC; }
int  sub_19D60(void) { return dword_55FB04; }

void sub_19FC0(int *a, int *b, int *c, int *d)
{
    if (a) *a = dword_55FADC;
    if (b) *b = dword_55FAE0;
    if (c) *c = dword_55FAE4;
    if (d) *d = dword_55FAE8;
}

/* what is NOT written: alpha when any bit of its byte is set, red, green and blue when any other bit is; returns the former setting.
   That state 5 is the mask of the channels written is a guess from its values. */
/* blending for a glow, or the usual state */
void sub_19C60(int on)
{
    sub_22FF0();
    if (on) {
        stateSet(15, 1);
        stateSet(19, 0x1E01);
        stateSet(17, 0x1E00);
        stateSet(18, 0x1E00);
        stateSet(16, 0x207);
        stateSet(20, 1);
    } else {
        stateSet(15, 0);
    }
}

unsigned int sub_19CC0(unsigned int colour)
{
    unsigned int old = dword_55FB10;
    unsigned int alpha = colour & 0xFF000000 ? 0 : 0x1000000;
    unsigned int rest = colour & 0xFFFFFF ? 0 : 0x10101;
    dword_55FB08 = alpha;
    dword_55FB0C = rest;
    dword_55FB10 = colour;
    sub_22FF0();
    stateSet(5, rest | alpha);
    return old;
}

void __stdcall D3DDevice_SetScissors(int count, int exclusive, int *rects);
void __stdcall D3DDevice_Clear(int count, int *rects, int flags, unsigned int colour, float z, int stencil);

/* draw only in this rectangle. Each direction for itself: the whole width when left > right, the whole height when top > bottom; where the two are
   equal it becomes one pixel. */
void sub_1A010(int left, int top, int right, int bottom)
{
    unsigned int height = dword_55FAD8;
    unsigned int width = dword_55FAD4;
    ClipRect rect;
    sub_22FF0();
    if (left > right) {
        left = 0;
        right = width;
    }
    if (top > bottom) {
        top = 0;
        bottom = height;
    }
    if (left == right)
        right++;
    if (top == bottom)
        bottom++;
    if (left < 0)
        left = 0;
    if ((unsigned int)right > width)
        right = width;
    if (top < 0)
        top = 0;
    if ((unsigned int)bottom > height)
        bottom = height;
    if (left != right && top != bottom && (dword_55FADC != left || dword_55FAE4 != right || dword_55FAE0 != top || dword_55FAE8 != bottom)) {
        rect.left = left;
        rect.bottom = bottom;
        rect.top = top;
        rect.right = right;
dword_55FADC = left;
dword_55FAE8 = bottom;
dword_55FAE4 = right;
dword_55FAE0 = top;
        D3DDevice_SetScissors(1, 0, (int *)&rect);
    }
}

/* clear a rectangle. mask: 1, 2, 4 red, green and blue, 8 alpha, 16 depth and stencil, 32 stencil */
void sub_1A0D0(int mask, int left, int top, int right, int bottom, unsigned int colour)
{
    int a = colour >> 24;
    int d = colour & 0xFF;
    int c = colour >> 8 & 0xFF;
    int b = colour >> 16 & 0xFF;
    int flags = 0;
    int write = 0;
    ClipRect rect;
    right += 5;
    bottom += 5;
    rect.left = NOT_NEGATIVE(left);
    rect.top = NOT_NEGATIVE(top);
    rect.right = LOWER((unsigned int)right, dword_55FAD4);
    rect.bottom = LOWER((unsigned int)bottom, dword_55FAD8);
    if (mask & 1) {
        flags = 0x10;
        write = 0xFF0000;
    }
    if (mask & 2) {
        flags |= 0x20;
        write |= 0xFF00;
    }
    if (mask & 4) {
        flags |= 0x40;
        write |= 0xFF;
    }
    if (mask & 8) {
        flags |= 0x80;
        write |= 0xFF000000;
    }
    if (mask & 0x10)
        flags |= 3;
    else if (mask & 0x20)
        flags |= 2;
    write = sub_19CC0(write);
    sub_214C0();
    D3DDevice_Clear(1, (int *)&rect, flags, ((((((a << 8) | (d & 0xFF)) << 8) | (c & 0xFF)) << 8) | (b & 0xFF)), 1.0f, 0);
    sub_19CC0(write);
}

/* with a colour in the other order of bytes */
void sub_1A210(int left, int top, int right, int bottom, unsigned int colour)
{
    sub_1A0D0(15, left, top, right, bottom, swapBytes(colour));
}

/* clear depth and stencil of a rectangle */
void sub_1A260(int left, int top, unsigned int right, unsigned int bottom)
{
    ClipRect rect;
    rect.left = NOT_NEGATIVE(left);
    rect.top = NOT_NEGATIVE(top);
    rect.right = LOWER(right, dword_55FAD4);
    rect.bottom = LOWER(bottom, dword_55FAD8);
    sub_22FF0();
    D3DDevice_Clear(1, (int *)&rect, 3, 0, 1.0f, 0);
}

void sub_18A30(XbtHeader *file, TexRef *ref, int *out)
{
    sub_18390(file, ref, out);
}

/* copies the parts of count vertices to out, those that there are, in the order of the card; the strides are in numbers. Returns the bytes written */
int sub_19100(int *pos, int posStride, int *colour, int colourStride, int *colour2, int colour2Stride, int *place, int placeStride, int *weight, int weightStride,
              int *normal, int normalStride, unsigned int count, int *out)
{
    int size = 0;
    unsigned int i;

    for (i = 0; i < count; i++) {
        if (weight) {
            *out++ = *weight;
            weight += weightStride;
            size += 4;
        }
        if (pos) {
            *out++ = pos[0];
            *out++ = pos[1];
            *out++ = pos[2];
            pos += posStride;
            size += LOWER(posStride, 3) * 4;
        }
        if (normal) {
            *out++ = normal[0];
            if (normalStride >= 3) {
                *out++ = normal[1];
                *out++ = normal[2];
            }
            normal += normalStride;
            size += LOWER(normalStride, 3) * 4;
        }
        if (colour) {
            *out++ = *colour;
            colour += colourStride;
            size += 4;
        }
        if (place) {
            *out++ = place[0];
            *out++ = place[1];
            *out++ = place[2];
            place += placeStride;
            size += LOWER(placeStride, 3) * 4;
        }
        if (colour2) {
            *out++ = *colour2;
            colour2 += colour2Stride;
            size += 4;
        }
    }
    return size;
}

extern int dword_55F97C, dword_55F980;

/* the vertices of a mesh to the memory of the card. Returns the number of the first */
int sub_19380(int *pos, int posStride, int *colour, int colourStride, int *colour2, int colour2Stride, int *place, int placeStride, int *weight, int weightStride,
              int *normal, int normalStride, int count)
{
    int format = 0;
    int stride, first;

    if (pos)
        format = 1;
    if (colour)
        format |= 8;
    if (colour2)
        format |= 0x20000;
    if (place)
        format |= 0x80;
    if (weight)
        format |= 0x10;
    if (normal) {
        if (normalStride < 3)
            format |= 0x8000;
        else
            format |= 0x40;
    }
    sub_22FF0();
    stride = sub_1E8D0(format);
    g_vtxOut = (float *)sub_18DE0(stride, count, &first);
    g_vtxOut += (unsigned int)sub_19100(pos, posStride, colour, colourStride, colour2, colour2Stride, place, placeStride, weight, weightStride, normal, normalStride, count, (int *)g_vtxOut) / 4;
    dword_54F128[dword_55F988].used = (dword_54F128[dword_55F988].used + 31) & ~31;
    dword_4B85E0 = stride;
    dword_4B85DC = format;
    dword_55F97C = first;
    dword_55F980 = first + count;
    return first;
}
