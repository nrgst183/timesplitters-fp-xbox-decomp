/* things that appear and vanish in a flicker: they are drawn into a picture that is then waved, spread and laid over the view; 0x346370 - 0x347FE0 */
#include <math.h>
#include <string.h>
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "model.h"
#include "propparts.h"
#include "rooms.h"
#include "texture.h"
#include "text.h"
#include "uicalls.h"
#include "drawcalls.h"
#include "nearby.h"
#include "animcalls.h"
#include "drawstate.h"
#include "gamecalls.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* one of 32 that are drawn in this tick, 44 bytes */
typedef struct Phase {
    unsigned int prop, weapon;  /* 0x00 ids */
    Cutscene *scene;            /* 0x08 or the actors of a cut-scene */
    int   actor[5];             /* 0x0C */
    float amount;               /* 0x20 0 to 1 */
    int   kind;                 /* 0x24 1: is drawn */
    int   layer;                /* 0x28 the number for sub_347BB0 */
} Phase;
ASSERT_SIZE(Phase, 44);

/* where one stands on the screen */
typedef struct PhaseView {
    float x0, y0, x1, y1;       /* 0x00 the view */
    int   box[4];               /* 0x10 */
    int   to[4];                /* 0x20 in the small picture */
    int   width, height;        /* 0x30 */
    float depth;                /* 0x38 */
    int   unk3C;
} PhaseView;

/* one of the waves that run over it */
typedef struct Wave {
    float place, width, height;
    float inv;                  /* 0x0C 1 / width */
} Wave;

extern Wave unk_535370[5];
static Phase unk_767100[32];
static int dword_7670F8;
static float dword_7670FC;                  /* strength of a flash over everything, -1 none */

void  sub_60F80(void *scene, int actor, struct Pose *pose, Vec3 *lo, Vec3 *hi);
int   sub_19C50(int, int);
void  debugNull();

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline void pushVertex(float x, float y, float z, unsigned int colour, float u, float v)
{
    *g_vtxOut = x;
    g_vtxOut++;
    *g_vtxOut = y;
    g_vtxOut++;
    *g_vtxOut = z;
    g_vtxOut++;
    *(unsigned int *)g_vtxOut = colour;
    g_vtxOut++;
    *g_vtxOut = u;
    g_vtxOut++;
    *g_vtxOut = v;
    g_vtxOut++;
}

#define SINE(x) dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]

/* a picture drawn in rows that are moved sideways by the waves */
static void sub_346370(int x0, int y0, int x1, int y1, float amount, int texture, unsigned int colour)
{
    int width = x1 - x0;

    if (width > 2) {
        int height = y1 - y0;

        if (height > 2) {
            Wave wave[5];
            int clip[4];
            float w = (float)width, n = (float)height;
            float time = (float)(dword_7DE318 % 120) * 0.0084033618f;
            float u0 = sub_560E0(texture, (float)x0);
            float u1 = sub_560E0(texture, (float)x1);
            float v0 = sub_56120(texture, (float)y0);
            float v1 = sub_56120(texture, (float)y1);
            float y = (float)y0;
            float at = 0.0f;
            float v = v0;
            float inv, stepV, stepY, scale;
            int rows, i, k;

            if (n > 64.0f) {
                inv = 0.015873017f;
                rows = 64;
            } else {
                inv = 1.0f / (n - 1.0f);
                rows = height;
            }
            stepV = (v1 - v0) * inv;
            stepY = (float)height * inv;
            scale = w * amount * 0.25f;
            memcpy(wave, unk_535370, sizeof(wave));
            for (i = 4; i >= 0; i--) {
                wave[i].place += time;
                wave[i].height *= scale;
                wave[i].inv = 1.0f / wave[i].width;
                while (wave[i].place > 1.0f)
                    wave[i].place -= 1.0f;
            }
            sub_19FC0(&clip[0], &clip[1], &clip[2], &clip[3]);
            sub_1A010(x0, y0, x1 - 1, y1 - 1);
            sub_565D0();
            sub_1CD90(2, 146, 3, rows * 2, texture);
            for (i = 0; i < rows; i++) {
                float shift = 0.0f;

                for (k = 4; k >= 0; k--) {
                    float far = absf(at - wave[k].place);
                    if (far > 0.5f)
                        far = absf(1.0f - far);
                    if (wave[k].width > far)
                        shift += (1.0f - (float)sqrt(SINE((1.0f - (1.0f - wave[k].inv * far)) * 1.5707964f))) * wave[k].height;
                }
                pushVertex((float)x0 + shift, y, 1.0f, colour, u0, v);
                pushVertex((float)x1 + shift, y, 1.0f, colour, u1, v);
                at += inv;
                v += stepV;
                y += stepY;
            }
            sub_1D380();
            sub_56630();
            sub_1A010(clip[0], clip[1], clip[2], clip[3]);
        }
    }
}

/* how strong the waves are at a place */
static __forceinline float waveAt(Wave *wave, float at, float sum)
{
    float far = absf(at - wave->place);
    if (far > 0.5f)
        far = absf(1.0f - far);
    if (wave->width > far)
        sum = (1.0f - wave->inv * far) * absf(wave->height) + sum;
    return sum;
}

/* the lines that shine while it comes or goes */
static void sub_346810(float x0, float y0, float x1, float y1, float z, int u0, int v0, int u1, int v1, float amount, int texture)
{
    float width;

    if (y1 - y0 > 4.0f && (width = x1 - x0) > 2.0f) {
        Wave wave[5];
        float n = y1 - y0;
        float time = (float)(dword_7DE318 % 60) * 0.016949153f;
        float left = sub_560E0(texture, (float)u0);
        float right = sub_560E0(texture, (float)u1);
        float v = sub_56120(texture, (float)v0);
        float bottom = sub_56120(texture, (float)v1);
        float y = y0;
        float row = v;
        float at = 0.0f;
        float strength, step, stepV, stepY, wide;
        int rows, i;

        if (amount > 0.5f)
            strength = 2.0f - amount * 2.0f;
        else
            strength = amount * 2.0f;
        step = 2.0f / n;
        rows = (int)((y1 - y0) * 0.5f);
        stepV = (bottom - v) * step;
        stepY = (y1 - y0) * step;
        memcpy(wave, unk_535370, sizeof(wave));
        for (i = 4; i >= 0; i--) {
            wave[i].place += time;
            wave[i].inv = 1.0f / wave[i].width;
            while (wave[i].place > 1.0f)
                wave[i].place -= 1.0f;
        }
        wide = (width > 128.0f ? 128.0f : width) * amount;
        x0 -= wide;
        x1 += wide;
        sub_565D0();
        sub_1CD90(2, 146, 3, rows * 2, texture);
        for (i = 0; i < rows; i++) {
            float sum = 0.0f;
            unsigned int colour;
            int k;

            for (k = 4; k >= 0; k--)
                sum = waveAt(&wave[k], at, sum);
            if (i & 1)
                colour = ((unsigned char)(MIN(1.0f, sum) * strength * 127.0f) << 24) | 0x100400;
            else
                colour = ((unsigned char)(MIN(1.0f, sum) * strength * 127.0f) << 24) | 0x805500;
            pushVertex(x0, y, z, colour, left, row);
            pushVertex(x1, y, z, colour, right, row);
            at += step;
            row += stepV;
            y += stepY;
        }
        sub_1D380();
        sub_56630();
    }
}

/* the picture drawn a number of times, wider and fainter each time */
static void sub_346F20(float x0, float y0, float x1, float y1, float z, int u0, int v0, int u1, int v1, float amount, int texture, int count)
{
    float at = 0.0f;
    float step = 1.0f / (count - 1);
    float wide;
    int i;

    count--;
    wide = x1 - x0;
    if (wide > 128.0f)
        wide = 128.0f;
    wide *= amount;
    sub_1ED50(texture);
    for (i = 0; i <= count; i++) {
        float spread = wide * at;
        unsigned int colour = ((unsigned int)((1.0f - at) * (1.0f - amount) * 32.0f) << 24) | 0x7F7F7F;

        sub_1FB40(x0 - spread, y0, spread + x1, y1, z, u0 << 4, v0 << 4, u1 << 4, v1 << 4, colour, colour, colour, colour);
        at += step;
    }
}

static void sub_347070(Prop *prop, int texture)
{
    if (texture) {
        sub_19C50(texture, 4);
        sub_19D70(0);
        sub_8F950(prop->obj, 0, 0);
        sub_19D70(1);
        sub_19C50(texture, 5);
        sub_8F950(prop->obj, 2, 0);
        sub_19C50(texture, 2);
        sub_8F950(prop->obj, 1, 0);
    } else {
        sub_19650(4);
        objDrawAllPasses(prop->obj);
    }
}

/* the prop with an id; one that is gone is forgotten */
static __inline Prop *propOf(unsigned int *id)
{
    Prop *prop;

    if (!*id)
        return 0;
    prop = &g_props[*id >> 22];
    if (prop->id != *id) {
        *id = 0;
        return 0;
    }
    return prop;
}

static void sub_3470E0(Phase *phase, int texture)
{
    int i;

    for (i = 4; i >= 0; i--) {
        if (phase->scene && phase->actor[i] > 0) {
            CutsceneActor *actor = &phase->scene->actors[phase->actor[i]];

            if (texture)
                sub_19C50(texture, 4);
            else
                sub_19650(4);
            sub_99D50(actor, 0);
            sub_99D50(actor, 2);
            sub_99D50(actor, 1);
        }
    }
    if (propOf(&phase->prop)) {
        sub_347070(propOf(&phase->prop), texture);
        if (propOf(&phase->weapon))
            sub_347070(propOf(&phase->weapon), texture);
    }
}

/* the box of an actor on the screen, inside a view; 0: not to be seen */
static int sub_3471E0(Phase *phase, int number, int *view, int *out, float *depth)
{
    if (phase->scene && phase->actor[number] > 0) {
        CutsceneActor *actor = &phase->scene->actors[phase->actor[number]];

        if (actor && actor->pose) {
            int x0 = view[2], y0 = view[3];
            int x1 = view[0], y1 = view[1];
            int seen = 8, i;
            Vec3 lo, hi;

            sub_60F80(phase->scene, phase->actor[number], actor->pose, &lo, &hi);
            lo.x -= 0.2f;
            lo.y -= 0.2f;
            lo.z -= 0.2f;
            hi.x += 0.2f;
            hi.y += 2.0f;
            hi.z += 0.2f;
            if (lo.x >= hi.x || lo.y >= hi.y || lo.z >= hi.z)
                return 0;
            *depth = 0.0f;
            for (i = 7; i >= 0; i--) {
                Vec3 corner;
                int x, y;
                float z;

                corner.x = i & 1 ? lo.x : hi.x;
                corner.y = i & 2 ? lo.y : hi.y;
                corner.z = i & 4 ? lo.z : hi.z;
                if (worldToScreenI(&corner.x, &x, &y, &z, 0) & 2)
                    seen--;
                else
                    *depth += z;
                x0 = MIN(x, x0);
                y0 = MIN(y, y0);
                x1 = MAX(x, x1);
                y1 = MAX(y, y1);
            }
            if (seen) {
                out[0] = MAX(view[0], MIN(x0, view[2]));
                out[1] = MAX(view[1], MIN(y0, view[3]));
                out[2] = MAX(view[0], MIN(x1, view[2]));
                out[3] = MAX(view[1], MIN(y1, view[3]));
                if (out[0] < out[2] && out[1] < out[3]) {
                    *depth /= seen;
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int sub_347480(PhaseView *view, Phase *phase)
{
    if (phase->prop || phase->weapon) {
        Prop *prop = propOf(&phase->prop);
        Prop *weapon = propOf(&phase->weapon);

        if (prop && sub_A4D70(prop, &view->box[0], &view->box[1], &view->box[2], &view->box[3], &view->depth, 1)) {
            int x0, y0, x1, y1;
            float depth;

            if (weapon && sub_A4D70(weapon, &x0, &y0, &x1, &y1, &depth, 1)) {
                view->box[0] = MIN(x0, view->box[0]);
                view->box[1] = MIN(y0, view->box[1]);
                view->box[2] = MAX(x1, view->box[2]);
                view->box[3] = MAX(y1, view->box[3]);
                view->depth = (view->depth + depth) * 0.5f;
            }
            if (view->box[0] < view->box[2] && view->box[1] < view->box[3])
                return 1;
        }
    }
    if (phase->scene) {
        int screen[4], box[4];
        int count = 0;
        float depth;
        int i;

        screen[0] = 0;
        screen[1] = (int)(dword_4E8CF4 * 0.13f);
        screen[2] = dword_4E8CF0;
        screen[3] = (int)(dword_4E8CF4 * 0.87f);
        if ((char)sub_3C420()) {
            screen[1] = 0;
            screen[3] = dword_4E8CF4;
        }
        view->box[3] = screen[1];
        view->box[0] = screen[2];
        view->box[1] = screen[3];
        view->box[2] = 0;
        view->depth = 0.0f;
        for (i = 4; i >= 0; i--) {
            if (sub_3471E0(phase, i, screen, box, &depth)) {
                if (box[0] < view->box[0])
                    view->box[0] = box[0];
                if (box[1] < view->box[1])
                    view->box[1] = box[1];
                if (box[2] > view->box[2])
                    view->box[2] = box[2];
                if (box[3] > view->box[3])
                    view->box[3] = box[3];
                view->depth += depth;
                count++;
            }
        }
        if (count > 0) {
            view->depth /= count;
            return 1;
        }
    }
    return 0;
}

static int sub_3476E0(PhaseView *view, Phase *phase)
{
    if (sub_347480(view, phase)) {
        view->width = dword_4E8CF0;
        view->height = dword_4E8CF4;
        view->to[0] = 0;
        view->to[1] = 0;
        view->to[2] = MIN(view->box[2] - view->box[0], view->width / 2);
        view->to[3] = MIN(view->box[3] - view->box[1], view->height / 2);
        view->x0 = (float)dword_7E71C8->x0;
        view->y0 = (float)dword_7E71C8->y0;
        view->x1 = (float)dword_7E71C8->x1;
        view->y1 = (float)dword_7E71C8->y1;
        return 1;
    }
    return 0;
}

static void sub_347790(Phase *phase)
{
    PhaseView view;

    if (sub_3476E0(&view, phase)) {
        int clip[4];
        int blend = sub_19650(0);
        int filter = sub_19D70(14);
        int index = sub_1ED60(2);
        float amount = 1.0f - phase->amount;

        sub_1EDE0(dword_4E0D6C, 0);
        sub_19FC0(&clip[0], &clip[1], &clip[2], &clip[3]);
        sub_1A010(view.box[0], view.box[1], view.box[2], view.box[3]);
        sub_1ED50(-6);
        sub_1FB40((float)view.box[0], (float)view.box[1], (float)view.box[2], (float)view.box[3], 1.0f, view.box[0] << 4, view.box[1] << 4,
                  view.box[2] << 4, view.box[3] << 4, 0x808080, 0x808080, 0x808080, 0x808080);
        sub_19C60(1);
        sub_3470E0(phase, 0);
        sub_19C60(0);
        sub_1EDE0(dword_4E0D70, 0);
        sub_19650(0);
        sub_19D70(14);
        sub_1ED60(2);
        sub_1ED50(dword_4E0D6C);
        sub_1F090(view.to[0], view.to[1], view.to[2], view.to[3], view.box[0] << 4, view.box[1] << 4, view.box[2] << 4, view.box[3] << 4, 0x8080807F);
        sub_346370(view.to[0], view.to[1], view.to[2], view.to[3], amount, dword_4E0D70, 0x7F808080);
        sub_1A010(clip[0], clip[1], clip[2], clip[3]);
        sub_1EDE0(-6, -1);
        sub_19B10(7, 0, 0, 0, 0, 0);
        sub_19D70(1);
        sub_1ED60(1);
        sub_346F20((float)view.box[0], (float)view.box[1], (float)view.box[2], (float)view.box[3], view.depth, view.to[0], view.to[1], view.to[2], view.to[3],
                   amount, dword_4E0D70, 16);
        sub_19D70(2);
        sub_346810((float)view.box[0], (float)view.box[1], (float)view.box[2], (float)view.box[3], view.depth, view.to[0], view.to[1], view.to[2], view.to[3],
                   amount, dword_4E0D70);
        sub_19650(blend);
        sub_19D70(filter);
        sub_1ED60(index);
    }
}

/* a sheet over the whole view */
static void sub_347A80(float amount)
{
    int blend = sub_19650(2);
    int filter = sub_19D70(2);
    unsigned int colour;
    Vec3 a, b, c, d;

    colour = (MAX(0, MIN(127, (int)(amount * 127.0f))) << 24) | 0xFFFFFF;
    a.x = 58.0f;
    a.y = 15.0f;
    a.z = -82.0f;
    b.x = 58.0f;
    b.y = 15.0f;
    b.z = -34.0f;
    c.x = 58.0f;
    c.y = -15.0f;
    c.z = -82.0f;
    d.x = 58.0f;
    d.y = -15.0f;
    d.z = -34.0f;
    debugNull(0);
    sub_1AC50(&a, &b, &c, &d, colour, colour, colour, colour);
    debugNull(1);
    sub_19650(blend);
    sub_19D70(filter);
}

void sub_347B80(void)
{
    dword_7670F8 = 0;
    memset(unk_767100, 0, sizeof(unk_767100));
    dword_7670FC = -1.0f;
}

void sub_347BB0(int layer)
{
    int i;

    for (i = dword_7670F8 - 1; i >= 0; i--) {
        Phase *phase = &unk_767100[i];

        debugNull(1);
        if (phase->layer == layer) {
            int k;

            for (k = 4; k >= 0; k--)
                if (phase->scene && phase->actor[k] > 0)
                    phase->scene->actors[phase->actor[k]].flags &= ~1;
            switch (phase->kind) {
            case 1:
                sub_347790(phase);
                break;
            }
        }
    }
    if (dword_7670FC > 0.0f)
        sub_347A80(dword_7670FC);
}

void sub_347CC0(void)
{
    sub_347BB0(0);
}

void sub_347CD0(void)
{
    dword_7670F8 = 0;
    dword_7670FC = -1.0f;
}

void sub_347CF0(int kind, float amount, int layer, Prop *prop, Prop *weapon)
{
    if (dword_7670F8 < 32 && prop) {
        int n = dword_7670F8;

        memset(&unk_767100[n], 0, sizeof(Phase));
        unk_767100[n].kind = kind;
        unk_767100[n].amount = amount;
        unk_767100[n].layer = layer;
        unk_767100[n].prop = prop->id;
        if (weapon)
            unk_767100[n].weapon = weapon->id;
        dword_7670F8 = n + 1;
    }
}

void sub_347D70(int kind, float amount, Prop *prop)
{
    if (dword_7670F8 < 32 && prop) {
        int n = dword_7670F8;

        memset(&unk_767100[n], 0, sizeof(Phase));
        unk_767100[n].kind = kind;
        unk_767100[n].amount = amount;
        unk_767100[n].layer = 0;
        unk_767100[n].prop = prop->id;
        dword_7670F8 = n + 1;
    }
}

/* up to five actors of a cut-scene, which does not draw them itself */
void sub_347DD0(int kind, float amount, Cutscene *scene, int *actors)
{
    if (dword_7670F8 < 32 && scene) {
        int n = dword_7670F8;
        int i;

        memset(&unk_767100[n], 0, sizeof(Phase));
        unk_767100[n].kind = kind;
        unk_767100[n].amount = amount;
        unk_767100[dword_7670F8].scene = scene;
        for (i = 4; i >= 0; i--) {
            if (actors[i] > 0) {
                unk_767100[n].scene->actors[actors[i]].flags |= 1;
                unk_767100[n].actor[i] = actors[i];
            }
        }
        dword_7670F8 = n + 1;
    }
}

void sub_347EF0(int kind, float amount, Cutscene *scene, int actor, Prop *prop)
{
    if (dword_7670F8 < 32 && scene && prop) {
        int n = dword_7670F8;

        memset(&unk_767100[n], 0, sizeof(Phase));
        unk_767100[n].kind = kind;
        unk_767100[n].amount = amount;
        unk_767100[n].scene = scene;
        unk_767100[n].prop = prop->id;
        sub_942B0(prop->obj, 8);
        if (actor > 0) {
            unk_767100[dword_7670F8].scene->actors[actor].flags |= 1;
            unk_767100[dword_7670F8].actor[0] = actor;
        }
        dword_7670F8++;
    }
}

void sub_347FA0(float amount)
{
    dword_7670FC = MAX(0.0f, MIN(1.0f, amount));
}
