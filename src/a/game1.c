#include <string.h>
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "weapons.h"
#include "model.h"
#include "system.h"
#include "draw.h"
#include "texture.h"
#include "sound.h"
#include "propcalls.h"
#include "drawstate.h"
#include "drawcalls.h"
#include "chrFlags.h"

/* accessors for props, sectors, objects */



static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}


int sub_12E10(int type)
{
    return type == 0 || type == 1 || type == 21 || type == 124;
}


int sub_12E30(Prop *a, int slot)
{
    if (a->handler[slot] || propHasHandler(a->kind, slot))
        return 1;
    return 0;
}

int sub_12E60(Prop *a, int slot, int arg)
{
    if (a->handler[slot]) {
        a->handler[slot](a, arg);
        return 1;
    }
    return 0;
}

typedef struct { int first; int pad[29]; char *items; int pad7c[19]; } AssetGroup;   /* 0xC8 bytes */
typedef struct { int pad0; struct { int pad0; AssetGroup *groups; } *data; } Holder;

char *sub_12E90(void *prop, int id)
{
    Holder *h = prop;
    return h->data->groups[(id >> 16) - h->data->groups->first].items + (id & 0xFFFF) * 24;
}

int sub_12EC0(ModelInfo *model)
{
    if (g_gameFlags & 0x40)
        return 0;
    if (dword_79094C == 100 || dword_79094C == 56)
        return 0;
    if (byte_7DE455 != 10 && dword_79094C != 102)
        return 0;
    return model->flags & 0x2000000;
}

/* an id holds the array index in its top 10 bits; stale ids are cleared */
Prop *objFromId(unsigned int *id)
{
    if (*id) {
        Prop *o = &g_props[*id >> 22];
        if (o->id == *id)
            return o;
        *id = 0;
    }
    return 0;
}

Emitter *sub_12F30(Prop *p, int i)
{
    if (i < p->numEmitters)
        return p->emitters[i];
    return dword_7AD288;
}

int sub_12F50(int i)
{
    if (i != -1)
        return off_4F9BAC[i].unk0C;
    return 0;
}

int sub_12F70(int event, Gun *gun, HeldGun *held, int d)
{
    return sub_1B56A0(event, gun ? gun->weapon : held->weapon, gun, held, d);
}

int sub_12FA0(int a, int b) { return sub_15BD00(a, b)->hostile; }
int sub_12FC0(int a, int b) { return sub_15BD00(a, b)->checked; }
int sub_12FE0(int a, int b) { return sub_15BD00(a, b)->changed; }

int sub_17510(Chr *chr, __int64 mask)
{
    if (chr->flags10 & mask)
        return 1;
    return 0;
}

int sub_17540(Chr *chr, __int64 mask)
{
    if (chr->flags18 & mask)
        return 1;
    return 0;
}

void sub_173E0(int ticks, int i, TimeCheck *out)
{
    out->seconds[i] = ticks * (1.0f / dword_4E8CEC);
    out->samples[i] = ticks;
    if (dword_4E8CEC != 60)
        out->samples[i] = (int)(ticks * 960.0f);
    else
        out->samples[i] = (int)(ticks * 800.0f);
}

/* the time, or a very long one when the two copies do not agree */
float sub_17440(int i, TimeCheck *times)
{
    float seconds = times->seconds[i];
    int samples = times->samples[i];
    if ((samples % 960 && samples % 800) || !(absf(seconds - samples / 800 / 60) < 2.0f))
        return 3.4028235e38f;
    return seconds;
}

static int dword_54E568[8][4];
static int dword_4B85A8[8] = { 654, 655, 656, 657, 658, 836, 653, 0 };     /* the textures behind dword_54E568 */
/* what the visibility tests of one frame measure: 9 groups of points for each thing that is tested */
typedef struct { float x, y, z; int count; } VisPoint;
typedef struct {
    int   kind;                 /* 0x00 with key and index: which thing */
    void *key;
    int   index;
    int   test;                 /* 0x0C number of the test, -1 = none */
    int   result;               /* 0x10 points that were visible, times 10 */
    int   total;                /* 0x14 points */
    int   numGroups;            /* 0x18 */
} VisTest;
static int      dword_54E560, dword_54E564, dword_54E5E8, dword_54EEC4;     /* frame that is read, frame being filled */
static int      dword_54EEA4[8];        /* tests in each frame */
static VisPoint *dword_54EEC8[8];     /* 9 for each test */
static VisTest *dword_54EEE8[8];
static int      dword_54EF08, dword_54EF0C;
static int      dword_54E5EC[8];
static int      dword_54EE84[8];
static int      dword_54EE80;
static int      dword_4B85A0 = -1, dword_4B85A4 = -1;      /* two of the 8 textures, -1 = none */
void sub_12C370(void);

void sub_175D0(void)
{
    int i;
    for (i = 0; i < 8; i++)
        dword_54E568[i][0] = -1;
    sub_12C370();
}

void sub_17790(void)
{
    int i;
    for (i = 0; i < 8; i++)
        if (dword_54E568[i][0] == -1)
            dword_54E568[i][0] = texGetId(dword_4B85A8[i]);
}

void sub_177D0(void)
{
    int i;
    if (!dword_6B7AA8)
        for (i = 0; i < 8; i++)
            dword_54EEC8[i] = 0;
}

void sub_63860(char *name, int unk10, int *unk14);

void sub_17600(int a, int b)
{
    dword_4B85A0 = a;
    dword_4B85A4 = b;
    if (dword_79094C != 103) {
        if (a != -1)
            sub_63860(texGetName(dword_4B85A8[a]), (int)dword_54E568[a], dword_54E568[a]);
        if (dword_4B85A4 != -1)
            sub_63860(texGetName(dword_4B85A8[dword_4B85A4]), (int)dword_54E568[dword_4B85A4], dword_54E568[dword_4B85A4]);
    }
}

void sub_17680(void)
{
    int i;
    dword_54E564 = 0;
    dword_54E560 = 0;
    dword_54E5E8 = 0;
    for (i = 0; i < 8; i++) {
        dword_54EEA4[i] = 0;
        dword_54E5EC[i] = -1;
        dword_54EE84[i] = 0;
    }
    dword_54EEC4 = -1;
    dword_54EE80 = 0;
    g_numLabels = 0;
}

void sub_17730(void)
{
    int i;
    if (dword_79094C != 103) {
        for (i = 0; i < 8; i++) {
            dword_54EEC8[i] = memAlloc(68 * 9 * sizeof(VisPoint), 1);
            memset(dword_54EEC8[i], 0, 68 * 9 * sizeof(VisPoint));
            dword_54EEE8[i] = memAlloc(68 * sizeof(VisTest), 1);
            memset(dword_54EEE8[i], 0, 68 * sizeof(VisTest));
        }
    }
    sub_17680();
}

/* begin a test in this frame; 0 when there is no room */
int sub_17A80(int kind, void *key, int index)
{
    int i;
    dword_54EF0C = 0;
    if (dword_54EEA4[dword_54E564] < 68) {
        VisPoint *points = &dword_54EEC8[dword_54E564][dword_54EEA4[dword_54E564] * 9];
        VisTest *test = &dword_54EEE8[dword_54E564][dword_54EEA4[dword_54E564]];
        test->kind = kind;
        test->key = key;
        test->index = index;
        test->test = -1;
        test->result = 0;
        test->total = 0;
        test->numGroups = 0;
        for (i = 0; i < 9; i++)
            points[i].count = 0;
        return 1;
    }
    return 0;
}

void sub_17B10(void)
{
    if (dword_54EEA4[dword_54E564] < 68 && dword_54EF0C > 0) {
        int *n = &dword_54EEA4[dword_54E564];
        dword_54EEE8[dword_54E564][*n].numGroups = dword_54EF0C;
        (*n)++;
    }
}

/* add a group of points at a place on the screen to the test */
void sub_17B50(float x, float y, float depth, int count)
{
    if (dword_54EEA4[dword_54E564] < 68 && dword_54EF0C < 9 && depth > 0.0f && depth < 1.0f) {
        int k = dword_54EEA4[dword_54E564] * 9 + dword_54EF0C;
        VisTest *test = &dword_54EEE8[dword_54E564][dword_54EEA4[dword_54E564]];
        test->total += count / 10;
        dword_54EEC8[dword_54E564][k].x = x;
        dword_54EEC8[dword_54E564][k].y = y;
        dword_54EEC8[dword_54E564][k].z = (depth * 0.99999f) * dword_563058[2] + dword_563058[6] - 0.00001f;
        dword_54EEC8[dword_54E564][k].count = count / 10;
        dword_54EF0C++;
    }
}

/* flare on the screen */
typedef struct {                /* 36 bytes, 60 at 0x54E610 */
    int   view;                 /* 0x00 */
    int   unk04;
    int   texture;              /* 0x08 */
    int   type;                 /* 0x0C index into dword_54E568 */
    float x, y;                 /* 0x10 */
    int   width, height;        /* 0x18 */
    int   colour;               /* 0x20 */
} ScreenFlare;
static ScreenFlare unk_54E610[60];

void sub_17C30(int view, int texture, int type, float x, float y, int width, int height, int colour)
{
    if (dword_54EE80 < 60) {
        ScreenFlare *f = &unk_54E610[dword_54EE80++];
        f->view = view;
        if (texture == -1) {
            texture = dword_54E568[type][0];
            if (texture < 0)
                texture = dword_54E568[0][0];
        }
        f->x = x;
        f->y = y;
        f->texture = texture;
        f->width = (int)(float)width;
        f->type = type;
        f->height = (int)(float)height;
        if (type == 5)
            f->height = (int)(f->height * 0.3f);
        f->colour = colour;
    }
}

void sub_17CD0(void)
{
    dword_54E564 = (dword_54E564 + 1) % 8;
    dword_54EEA4[dword_54E564] = 0;
    dword_54E5EC[dword_54E564] = dword_7497B0;
    dword_54EE84[dword_54E564] = 0;
    dword_54EE80 = 0;
    g_numLabels = 0;
}

void __stdcall D3DDevice_BeginVisibilityTest(void);
int __stdcall D3DDevice_EndVisibilityTest(int index);
int __stdcall D3DDevice_GetVisibilityTestResult(int index, int *result, __int64 *time);

/* draw the points of the tests of this frame */
void sub_17D20(void)
{
    int n = dword_54EEA4[dword_54E564];
    int blend = sub_19650(2);
    int i, k;
    sub_23570(1, -100.0f, -100.0f);
    for (i = 0; i < n; i++) {
        VisTest *test;
        VisPoint *point;
        int left;
        D3DDevice_BeginVisibilityTest();
        point = &dword_54EEC8[dword_54E564][i * 9];
        test = &dword_54EEE8[dword_54E564][i];
        left = test->total;
        sub_18EA0(5, 9, 49, left);
        while (left) {
            for (k = 0; k < point->count; k++) {
                float x = point->x, z = point->z, y = point->y;
                *g_vtxOut = x; g_vtxOut++;
                *g_vtxOut = y; g_vtxOut++;
                *g_vtxOut = z; g_vtxOut++;
                *(int *)g_vtxOut = 0xFF000000; g_vtxOut++;
            }
            left -= point->count;
            point++;
        }
        sub_459D0();
        sub_22FF0();
        if (!D3DDevice_EndVisibilityTest(dword_54EF08)) {
            test->test = dword_54EF08;
            dword_54EF08 = (dword_54EF08 + 1) % 0x4000;
        }
    }
    sub_19650(blend);
    sub_23570(0, 0.0f, 0.0f);
}

/* visible points of a thing, times 10 */
int sub_18000(int kind, void *key, int index)
{
    int n = dword_54EEA4[dword_54E5E8];
    int i;
    for (i = 0; i < n; i++) {
        VisTest *test = &dword_54EEE8[dword_54E560][i];
        if (test->key == key && test->index == index && test->kind == kind)
            return test->result;
    }
    return 0;
}

/* a test with one group of points */
int sub_18060(int kind, void *key, int index, float x, float y, float depth)
{
    int ok = sub_17A80(kind, key, index);
    if (ok) {
        sub_17B50(x, y, depth, 255);
        sub_17B10();
    }
    return ok;
}

#include "heat.h"
#include "scenes.h"

/* the results of the newest frame whose tests are done */
void sub_17E90(int frame)
{
    int pixels;
    int back, i, n;
    unsigned int x, y;
    VisTest *test;

    for (back = 1; back < 8; back++) {
        i = (dword_54E564 - back + 8) % 8;
        n = dword_54EEA4[i];
        if (dword_54EE84[i] || !n)
            goto found;
        test = &dword_54EEE8[i][n - 1];
        while (test->test == -1 && n) {
            test--;
            n--;
        }
        if (n) {
            int number = test->test;

            if (!D3DDevice_GetVisibilityTestResult(number, &pixels, 0))
                goto found;
        }
    }
    return;
found:
    n = dword_54EEA4[i];
    dword_54E560 = i;
    dword_54EEC4 = frame;
    dword_54E5E8 = i;
    dword_54EE84[i] = 1;
    for (i = 0; i < n; i++) {
        test = &dword_54EEE8[dword_54E560][i];
        if (test->test >= 0) {
            if (!D3DDevice_GetVisibilityTestResult(test->test, &pixels, 0))
                test->result = pixels * 10;
            else
                dword_54EE84[dword_54E560] = 0;
        }
    }
    for (y = 0; y < (unsigned int)dword_4E8CF4 / (unsigned int)dword_7AF31C + 1; y++)
        for (x = 0; x < (unsigned int)dword_4E8CF0 / (unsigned int)dword_7AD29C + 1; x++)
            if (unk_7AD2A0[y][x].unk1C[0])
                unk_7AD2A0[y][x].unk18 = 1;
}

extern int dword_6B7AC0, dword_6B7AC4;      /* flares drawn, and the size of what they cover */
void labelsDraw(void);

/* draws the flares of this view: twice when the colour is more than a grey */
void sub_17810(void)
{
    int fog = sub_23270(0);
    int blend = sub_19650(0);
    int i;

    sub_19D70(2);
    for (i = 0; i < dword_54EE80; i++) {
        ScreenFlare *f = &unk_54E610[i];

        if (f->view == dword_7B0CC0->num) {
            float height = ((float)dword_4E8CF4 / dword_4C045C) / ((float)dword_4E8CF0 / dword_4C0458) * f->height;
            int alpha = f->colour & 0xFF;
            int u = g_texTable->info[f->texture].width;
            int v = g_texTable->info[f->texture].height;
            float left = f->x - f->width;
            float right = f->x + f->width;
            float top = f->y - height;
            float bottom = height + f->y;

            sub_1ED50(f->texture);
            sub_1B7B0(left, top, right, bottom, 0, 0, u << 4, v << 4, f->colour);
            if (f->colour - alpha != 0x7F7F7F00) {
                float width = (float)f->width;
                width *= 0.75f;
                height *= 0.75f;
                sub_1B7B0(f->x - width, f->y - height, f->x + width, f->y + height, 0, 0, u << 4, v << 4, alpha | 0x7F7F7F00);
            }
            dword_6B7AC0++;
            if (dword_7E71C8->x0 > left)
                left = (float)dword_7E71C8->x0;
            if (right > dword_7E71C8->x1)
                right = (float)dword_7E71C8->x1;
            if (dword_7E71C8->y0 > top)
                top = (float)dword_7E71C8->y0;
            if (bottom > dword_7E71C8->y1)
                bottom = (float)dword_7E71C8->y1;
            dword_6B7AC4 = (int)((bottom - top) * (right - left) + dword_6B7AC4);
        }
    }
    labelsDraw();
    sub_19650(blend);
    sub_23270(fog);
}

/* a request to a character; one with only bit 0 set is replaced only when the character has flag 1 */
void sub_17570(Chr *chr, __int64 flags)
{
    if (chr->flagsAA8 != 1 || ((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 1))
        chr->flagsAA8 = flags;
}
