/* Small helpers around 0x11D990 and 0x126A60-0x128F30. */
#include <string.h>
#include "particle.h"
#include "texture.h"
#include "effects.h"
#include "sound.h"
#include "game.h"
#include "system.h"
#include "actors.h"
#include "rooms.h"
#include "draw.h"
#include "level.h"
#include "maths.h"
#include "screen.h"
#include "animcalls.h"
#include "vertexPut.h"
#include "../f/cloth.h"

typedef struct {            /* 0x38 bytes */
    int   unk00;
    int   active;           /* 04 the first argument of sub_126AC0 */
    float time;             /* 08 g_sparkTime when made */
    float unk0C;
    float unk10[3];         /* 10 */
    int   unk1C;
    float unk20[5];         /* 20 */
    union {
        int colour;         /* 34 */
        unsigned char part[4];          /* 37 the strength */
    };
} Spark;
ASSERT_SIZE(Spark, 0x38);

extern Spark g_sparks[240];
extern int dword_73ED10;
extern float g_sparkTime;

extern Flag *g_flags;
static int g_numFlags;
static Cloth *dword_742350;
static ClothMesh *dword_742278;
static int dword_74234C;                /* set while sub_128440 creates a prop */
static int dword_742274;                /* the level has flags */
static int dword_7421A0;                /* cloths in use */
static EmitterDef dword_742280, dword_7421A8;
extern ParticleDef dword_7AC5C0;
extern FlagStyle unk_4E6600;

extern ParticleDef unk_73E8C8;

void sub_11D990(char *obj, int a, int unused)
{
    char *data;
    if (obj) {
        data = *(char **)(obj + 0x7C);
        *(int *)(data + 0xC6C) |= 0x80000;
        *(int *)(data + 0xD38) = a;
    }
}

void sub_11D9B0(char *obj)
{
    char *data;
    if (obj) {
        data = *(char **)(obj + 0x7C);
        if (*(int *)(data + 0xC6C) & 0x80000) {
            if (*(int *)(obj + 0x22C) >= 0) {
                sub_45460(*(int *)(obj + 0x22C));
                *(int *)(obj + 0x22C) = -1;
            }
            *(int *)(data + 0xC6C) &= ~0x80000;
        }
    }
}

void sub_11EFF0(Vec3 *pos)
{
    Vec3 rot;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    sub_111AE0(0, &unk_73E8C8, 0, pos, &rot);
}

void sparksReset(void)
{
    int i;
    for (i = 0; i < 240; i++)
        g_sparks[i].active = 0;
    dword_73ED10 = 0;
    g_sparkTime = 0.0f;
}

void sub_126AA0(void) { sparksReset(); }

int sparksMax(void)
{
    return 240;
}

static __inline void swapColour(unsigned int *out, unsigned int c)
{
    *out = (c << 24) | ((c & 0xFF00) << 8) | ((c & 0xFF0000) >> 8) | (c >> 24);
}

void sub_126AC0(int active, int a2, float a3, float a4, float a5, float a6, float a7, float a8, float a9, float a10, float a11, unsigned int colour)
{
    Spark *s = &g_sparks[dword_73ED10];

    dword_73ED10++;
    if (dword_73ED10 == 240)
        dword_73ED10 = 0;
    s->active = active;
    s->unk00 = a2;
    s->time = g_sparkTime;
    s->unk0C = a11;
    s->unk10[0] = a3;
    s->unk10[1] = a4;
    s->unk10[2] = a5;
    s->unk20[0] = a6;
    s->unk20[1] = a7;
    s->unk20[2] = a8;
    s->unk20[3] = a9;
    s->unk20[4] = a10;
    swapColour(&s->colour, colour);
}

/* four corners into the push buffer */
void sub_126BD0(Vec3 *p0, int c0, float u0, float v0, Vec3 *p1, int c1, float u1, float v1,
    Vec3 *p2, int c2, float u2, float v2, Vec3 *p3, int c3, float u3, float v3)
{
    putPos(p0->x, p0->y, p0->z);
    putColour(c0);
    putUV(u0, v0);
    putPos(p1->x, p1->y, p1->z);
    putColour(c1);
    putUV(u1, v1);
    putPos(p2->x, p2->y, p2->z);
    putColour(c2);
    putUV(u2, v2);
    putPos(p3->x, p3->y, p3->z);
    putColour(c3);
    putUV(u3, v3);
}

void sparksTick(void)
{
    g_sparkTime += dword_4E794C * (1.0f / dword_4E8CEC);
}

void sub_127210(void)
{
    int i;

    dword_74234C = 0;
    g_numFlags = 0;
    dword_7421A0 = 0;
    if (dword_742274) {
        memset(g_flags, 0, 10 * sizeof(Flag));
        memset(dword_742350, 0, 5 * sizeof(Cloth));
        memset(dword_742278, 0, 17004);
        for (i = 0; i < 5; i++)
            dword_742350[i].texture = -1;
    }
    emitterDefInit(&dword_742280, 0, 0, 1, 1.0f, 850, 0, 1.0f);
    sub_111680(0x55655F00, 0x55655F00, 0, 0.7f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(0.3f, 0.0f, 0.5f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 7.8f, 0.0f);
    particleDefInit(&dword_7AC660, (int)&dword_742280, 0, 1, 3.0f, 3.0f, 0.065f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.0f, 0.0f, 30.0f, 0.0f);
    emitterDefInit(&dword_7421A8, 3, 0, 1, 1.0f, 870, 0, 1.0f);
    sub_111680(0x646E6400, 0x646E6400, 0, 1.0f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(0.0f, 0.0f, 2.0f, 0.0f, 1.0f, 0.5f);
    particleDefInit(&dword_7AC5C0, (int)&dword_7421A8, 0, 1, 0.0f, 0.0f, 0.0f);
    sub_111510(0.0f, 0.0f, 1.0f, 0.0f);
}

static __inline int levelHasFlags(Stage *stage)
{
    if (!stage)
        return 0;
    return stage->flagStyle[0] || stage->flagStyle[1] || stage->flagStyle[2] || stage->flagStyle[3];
}


/* draws the sparks of this view as strips with a width on the screen */
/* FORM UNCERTAIN: the original loads the one byte (0x126E5C), which a shift of the whole number would do too, but the shift does not match. The union and the name part are guesses;
   found by way of a bit field tried for a wrong reason, and bit fields give the same bytes */
void sub_126DE0(void)
{
    int i;

    sub_19D70(2);
    sub_19650(0);
    for (i = 0; i < 240; i++) {
        Spark *s = &g_sparks[i];
        if (s->active && (s->unk00 & (1 << dword_7B0CC0->num))) {
            float part = (g_sparkTime - s->time) / s->unk0C;
            if (part < 1.0f) {
                float        width = s->unk20[4] * 0.5f;
                unsigned int strength = s->part[3];
                float        length = (s->unk20[3] * 1.25f) * part + 0.2f;
                Vec3         end, a, b, c, d;
                Vec4         p, q;
                float        limit, limit2, inverse, inverse2, dx, dy;
                unsigned int alpha, colour;

                end.x = s->unk20[0] * length + s->unk10[0];
                end.y = s->unk20[1] * length + s->unk10[1];
                end.z = s->unk20[2] * length + s->unk10[2];
                matTransformPoint4(dword_7B0CC0->mtx20C, (Vec3 *)s->unk10, &p);
                matTransformPoint4(dword_7B0CC0->mtx20C, &end, &q);
                limit = p.w * 1.5f;
                limit2 = q.w * 1.5f;
                if (p.x >= 0.0f - limit && p.x <= limit && p.y >= 0.0f - limit && p.y <= limit && p.z >= 0.0f - p.w && p.z <= p.w
                    && q.x >= 0.0f - limit2 && q.x <= limit2 && q.y >= 0.0f - limit2 && q.y <= limit2 && q.z >= 0.0f - q.w && q.z <= q.w) {
                    inverse = 1.0f / p.w;
                    inverse2 = 1.0f / q.w;
                    p.x = inverse * p.x;
                    p.y = inverse * p.y;
                    p.z = inverse * p.z;
                    q.x = inverse2 * q.x;
                    q.y = inverse2 * q.y;
                    q.z = inverse2 * q.z;
                    sub_55F00(&a, &p);
                    sub_55F00(&b, &q);
                    dx = b.x - a.x;
                    dy = b.y - a.y;
                    c.x = dy * width + a.x;
                    c.y = a.y - dx * width;
                    c.z = a.z;
                    d.x = dy * width + b.x;
                    d.y = b.y - dx * width;
                    d.z = b.z;
                    a.x = a.x - dy * width;
                    a.y = dx * width + a.y;
                    b.x = b.x - dy * width;
                    b.y = dx * width + b.y;
                    if (s->active == 2) {
                        float left = 10.0f - part * 30.0f;
                        alpha = (unsigned int)(left < 0.0f ? 0.0f : left);
                    } else
                        alpha = (unsigned int)(strength - part * strength);
                    colour = (s->colour & 0xFFFFFF) | (unsigned char)alpha << 24;
                    sub_1D0B0(146, 5, 4, texGetId(849));
                    sub_126BD0(&a, colour, 0.0f, 0.0f, &b, colour, 0.0f, 1.0f, &d, colour, 1.0f, 1.0f, &c, colour, 1.0f, 0.0f);
                    sub_1D380();
                }
            }
        }
    }
}

/* load the textures of the level's flags */
void sub_1271D0(void)
{
    if (levelHasFlags(stageGetCurrent())) {
        texLoadGroup(0x2000000);
        sub_194A60();
    }
}

void flagsShutdown(void)
{
    if (!dword_6B7AA8)
        g_flags = 0;
}

/* the cloth with this texture, made when there is none; 0 when all five are taken */
Cloth *sub_127400(int texture)
{
    int i;

    for (i = 0; i < 5; i++)
        if (dword_742350[i].texture == texture)
            return &dword_742350[i];
    for (i = 0; i < 5; i++)
        if (dword_742350[i].texture == -1) {
            Cloth *c;
            int j;
            dword_7421A0++;
            c = &dword_742350[i];
            c->texture = texture;
            for (j = 0; j < 6; j++)
                dword_742350[i].unk04[j] = -1;
            sub_194B00(i, c);
            return &dword_742350[i];
        }
    return 0;
}

void flagRemove(Flag *flag)
{
    int n = g_numFlags;
    int i = 0;

    if (n > 0) {
        do {
            if (&g_flags[i] == flag && flag) {
                n--;
                memcpy(&g_flags[i], &g_flags[i + 1], (9 - i) * sizeof(Flag));
            }
            i++;
        } while (i < n);
        g_numFlags = n;
    }
}

#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* one tick of the flags: which are drawn, the ripples of their cloth, and how the wind moves its picture */
void sub_127500(void)
{
    float ticks, seconds, time;
    int   i;

    if (!g_numFlags)
        return;
    ticks = MAX(0.0f, dword_4E794C);
    seconds = (1.0f / dword_4E8CEC) * ticks;
    time = dword_7DE318 * (1.0f / dword_4E8CEC);
    for (i = 0; i < g_numFlags; i++) {
        Flag *f = &g_flags[i];

        if ((f->flags & 0x10) || !f->prop)
            f->unk20 = 1;
        else
            f->unk20 = (f->prop->room & 0xFFFF) != 0;
        if (f->style && f->unk20) {
            FlagStyle *style = f->style;
            float wind = (SINE((time + 1.5f) * 1.5707964f) * 0.6f + SINE(time * 0.62831855f)) * style->unk14;
            float drag, scaleX, scaleY;
            wind = MAX(0.0f, wind) * ticks;
            drag = style->unk18 * ticks;
            scaleX = 1.0f;
            scaleY = 1.0f;
            if (f->cloth->unk04[dword_7B0CC0->num] != dword_7497A8) {
                sub_1956A0(f->cloth);
                f->cloth->unk04[dword_7B0CC0->num] = dword_7497A8;
            }
            if (f->sheet) {
                scaleX = 1.0f / f->sheet->scaleU;
                scaleY = 1.0f / f->sheet->scaleV;
            }
            f->unkA8 *= 1.0f - drag;
            f->unkA8 += style->unk08[0] * wind;
            f->unkAC *= 1.0f - drag;
            f->unkAC += style->unk08[1] * wind;
            f->unkB0 += scaleX * seconds * f->unkA8;
            if (f->unkB0 < 0.0f)
                f->unkB0 += 1.0f;
            if (f->unkB0 > 1.0f)
                f->unkB0 -= 1.0f;
            f->unkB4 += f->unkAC * scaleY * seconds;
            if (f->unkB4 < 0.0f)
                f->unkB4 += 1.0f;
            if (f->unkB4 > 1.0f)
                f->unkB4 -= 1.0f;
            f->unkB8 += style->unk10 * MAX(0.0f, seconds);
            if (f->unkB8 >= 1.0f)
                f->unkB8 -= 1.0f;
        }
    }
}

void sub_1280D0(void)
{
    int i;

    g_flags = 0;
    dword_742350 = 0;
    dword_742274 = levelHasFlags(stageGetCurrent());
    if (dword_742274) {
        g_flags = memAlloc(10 * sizeof(Flag), 1);
        dword_742350 = memAlloc((5 * sizeof(Cloth) + 15) & ~15, 1);
        for (i = 0; i < 5; i++)
            sub_194A10(i, &dword_742350[i]);
        dword_742278 = memAlloc(17004, 1);
    }
    sub_127210();
}

#define BYTE_OF(c, n) (((c) >> ((n) * 8)) & 0xFF)
/* the highest byte of a colour as a number, 0 to 255 */
#define HIGH_PART(c) ((float)((c) >> 24))
/* a part of a colour at the place t (0 to 1) between two corners */
static __forceinline float across(int a, int b, float t)
{
    return b * t + a * (1.0f - t);
}

/* the cloth of a flag as strips of triangles, from its own sheet or from the surface of its prop, and draw it */
/* NONMATCHING: 70 instructions (44 without registers and places on the stack), all in the sheet: the original keeps two of the four parts of a colour on the x87 stack. The colour of a point of the prop is read
   after the place and the picture have been written, as in the original. difftest INCOMPLETE x3
   (one conclusive run each, the same, 17% of the code; instruction limit).
   On 400 made-up flags (99% of the code run) everything it writes is the same; five mistakes planted in the shine and the colour of a prop were all seen */
void sub_127830(Flag *f)
{
    int n = 0;
    int i;

    dword_742278->numStrips = 0;
    if (f->style && f->sheet) {
        FlagSheet *sheet = f->sheet;
        int   c0r = BYTE_OF(sheet->colour[0], 3), c0g = BYTE_OF(sheet->colour[0], 2), c0b = BYTE_OF(sheet->colour[0], 1), c0a = BYTE_OF(sheet->colour[0], 0);
        int   c1r = BYTE_OF(sheet->colour[1], 3), c1g = BYTE_OF(sheet->colour[1], 2), c1b = BYTE_OF(sheet->colour[1], 1), c1a = BYTE_OF(sheet->colour[1], 0);
        int   c2r = BYTE_OF(sheet->colour[2], 3), c2g = BYTE_OF(sheet->colour[2], 2), c2b = BYTE_OF(sheet->colour[2], 1), c2a = BYTE_OF(sheet->colour[2], 0);
        int   c3r = BYTE_OF(sheet->colour[3], 3), c3g = BYTE_OF(sheet->colour[3], 2), c3b = BYTE_OF(sheet->colour[3], 1), c3a = BYTE_OF(sheet->colour[3], 0);
        float stepX = 1.0f / sheet->columns;
        float stepZ = 1.0f / sheet->rows;
        float left = f->pos.x - sheet->width * 0.5f;
        float front = f->pos.z - sheet->height * 0.5f;
        int   j;

        if (sheet->rows * (sheet->columns + 1) * 2 >= 500)
            return;
        for (i = 0; i < sheet->rows; i++) {
            float s = i * stepZ;
            float rest = 1.0f - s;
            float s2 = (i + 1) * stepZ;
            float rest2 = 1.0f - s2;

            for (j = 0; j < sheet->columns + 1; j++) {
                float t = j * stepX;
                float r, r2, g, g2;
                double b, b2, a, a2;

                dword_742278->point[n].x = (sheet->width * t) + left;
                dword_742278->point[n].y = f->pos.y;
                dword_742278->point[n].z = (sheet->height * s) + front;
                dword_742278->point[n].unk0C = j == 0 ? 0x8000 : 0;
                dword_742278->uv[n].u = (f->unkB0 + t) * sheet->scaleU;
                dword_742278->uv[n].v = (f->unkB4 + s) * sheet->scaleV;
                r = across(c0r, c1r, t);
                r2 = across(c2r, c3r, t);
                g = across(c0g, c1g, t);
                g2 = across(c2g, c3g, t);
                b = across(c0b, c1b, t);
                b2 = across(c2b, c3b, t);
                a = across(c0a, c1a, t);
                a2 = across(c2a, c3a, t);
                dword_742278->shine[n] = f->style->unk24;
                dword_742278->colour[n] = ((((((unsigned int)((a * rest + a2 * s) * f->style->unk20) << 8)
                                              | ((unsigned int)(b * rest + b2 * s) & 0xFF)) << 8)
                                            | ((unsigned int)(g * rest + g2 * s) & 0xFF)) << 8)
                                          | ((unsigned int)(r * rest + r2 * s) & 0xFF);
                n++;
                dword_742278->point[n].x = (sheet->width * t) + left;
                dword_742278->point[n].y = f->pos.y;
                dword_742278->point[n].z = (sheet->height * s2) + front;
                dword_742278->point[n].unk0C = j == 0 ? 0x8000 : 0;
                dword_742278->uv[n].u = (f->unkB0 + t) * sheet->scaleU;
                dword_742278->uv[n].v = (f->unkB4 + s2) * sheet->scaleV;
                dword_742278->shine[n] = f->style->unk24;
                dword_742278->colour[n] = ((((((unsigned int)((a * rest2 + a2 * s2) * f->style->unk20) << 8)
                                              | ((unsigned int)(b * rest2 + b2 * s2) & 0xFF)) << 8)
                                            | ((unsigned int)(g * rest2 + g2 * s2) & 0xFF)) << 8)
                                          | ((unsigned int)(r * rest2 + r2 * s2) & 0xFF);
                n++;
            }
            dword_742278->strip[dword_742278->numStrips++] = sheet->columns * 2 + 2;
        }
    } else {
        int   alpha = (int)(f->style->unk20 * 127.0f);
        float x = f->prop->pos.x;
        float y = f->prop->pos.y;
        float z = f->prop->pos.z;
        int   j;

        for (i = 0; i < f->numSurfaces; i++) {
            int  *group = f->group[i];
            SurfaceIndices *strip = f->strip[i];
            unsigned short *index = strip->index;

            dword_742278->strip[dword_742278->numStrips++] = strip->count;
            for (j = 0; j < strip->count; j++, index++) {
                float *point = (float *)(group[1] + *index * 16);
                float *uv = (float *)(group[2] + *index * 12);
                unsigned int *shade = (unsigned int *)(group[4] + *index * 4);
                unsigned int colour;

                if (n >= 500)
                    return;
                dword_742278->point[n].x = *point++ + x;
                dword_742278->point[n].y = *point++ + y;
                dword_742278->point[n].z = *point++ + z;
                dword_742278->point[n].unk0C = *(int *)point;
                dword_742278->uv[n].u = f->unkB0 + uv[0];
                dword_742278->uv[n].v = uv[1] + f->unkB4;
                colour = *shade;
                dword_742278->shine[n] = HIGH_PART(colour) * f->style->unk24 * 0.007874016f;
                dword_742278->colour[n] = (colour & 0xFFFFFF) | (alpha << 24);
                n++;
            }
        }
    }
    sub_194DB0(f, dword_742278);
}

/* a new flag, on a prop or at a position */
static Flag *sub_128180(FlagStyle *style, Prop *prop, Vec3 *pos, FlagSheet *sheet)
{
    Flag *f;
    int i, j;

    if (dword_74234C)
        return 0;
    if (!dword_742274)
        return 0;
    if (g_numFlags >= 10)
        return 0;
    f = &g_flags[g_numFlags++];
    f->style = style;
    f->flags = style->flags;
    f->numSurfaces = 0;
    f->prop = prop;
    f->sheet = sheet;
    f->pos.x = 0.0f;
    f->pos.y = 0.0f;
    f->pos.z = 0.0f;
    if (pos) {
        f->pos.x = pos->x;
        f->pos.y = pos->y;
        f->pos.z = pos->z;
    }
    if (prop) {
        ObjModel *model = prop->obj->model;
        for (i = 0; i < model->numParts; i++) {
            RoomMesh *part = (RoomMesh *)model + (i - model->numParts);
            for (j = 0; j < 3; j++) {
                ModelSurface *s = (ModelSurface *)part->unk60[j];
                SurfaceIndices *strip = part->unkBC[j];
                for (; s && s->last >= 0; strip++, s++) {
                    if (s->material >= 0 && U8(model->materials, s->material * 48 + 24) == 1) {
                        if (f->numSurfaces >= 10)
                            return 0;
                        f->surface[f->numSurfaces] = s;
                        f->group[f->numSurfaces] = part->unk00[j];
                        f->strip[f->numSurfaces] = strip;
                        f->numSurfaces++;
                    }
                }
            }
        }
    }
    f->unkB0 = 0.0f;
    f->unkB4 = 0.0f;
    f->unkA8 = 0.0f;
    f->unkAC = 0.0f;
    f->unkB8 = 0.0f;
    f->cloth = sub_127400(f->style->texture);
    return f;
}

/* a flag for a prop with a cloth surface */
Flag *sub_128320(Prop *prop)
{
    ObjModel *model = prop->obj->model;
    int i, j;

    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = (RoomMesh *)model + (i - model->numParts);
        for (j = 0; j < 3; j++) {
            ModelSurface *s = (ModelSurface *)part->unk60[j];
            for (; s && s->last >= 0; s++) {
                if (s->material >= 0 && U8(model->materials, s->material * 48 + 24) == 1) {
                    FlagStyle *style = &unk_4E6600;
                    int n;
                    switch (U8(model->materials, s->material * 48 + 25)) {      /* the level chooses the style of the four kinds */
                    case 1:
                        n = stageGetCurrent()->flagStyle[0];
                        if (n > 0 && n < 6)
                            style = &unk_515EC0[n];
                        break;
                    case 2:
                        n = stageGetCurrent()->flagStyle[1];
                        if (n > 0 && n < 6)
                            style = &unk_515EC0[n];
                        break;
                    case 3:
                        n = stageGetCurrent()->flagStyle[2];
                        if (n > 0 && n < 6)
                            style = &unk_515EC0[n];
                        break;
                    case 4:
                        n = stageGetCurrent()->flagStyle[3];
                        if (n > 0 && n < 6)
                            style = &unk_515EC0[n];
                        break;
                    }
                    return sub_128180(style, prop, 0, 0);
                }
            }
        }
    }
    return 0;
}

/* a flag of a style, with a prop for the pole unless model is -1 */
Flag *sub_128440(int n, int model, FlagSheet *sheet, Vec3 *pos, Vec3 *rot)
{
    FlagStyle *style = &unk_515EC0[n];
    Prop *prop;
    Flag *f;

    if (model != -1) {
        dword_74234C = 1;
        prop = propCreate(model, pos, rot, 0, style);
        dword_74234C = 0;
        if (style->flags & 0x10) {
            prop->roomNum = 213;
            prop->flags |= 0x40000000;
        }
        f = sub_128180(style, prop, pos, sheet);
        prop->flag = f;
        return f;
    }
    return sub_128180(style, 0, pos, sheet);
}

void flagsDrawAlways(void)
{
    int i;
    for (i = 0; i < g_numFlags; i++) {
        Flag *f = &g_flags[i];
        if (f->unk20 && ((f->flags & 0x10) || !f->prop))
            sub_127830(f);
    }
}

void flagsDraw(void)
{
    int i;
    for (i = 0; i < g_numFlags; i++) {
        Flag *f = &g_flags[i];
        if (f->unk20 && !f->prop)
            sub_127830(f);
    }
}

static __inline Flag *flagOfProp(Prop *prop)
{
    int i;
    for (i = 0; i < g_numFlags; i++)
        if (g_flags[i].prop == prop)
            return &g_flags[i];
    return 0;
}

/* something hits a flag from above */
void sub_128580(Prop *prop, Vec3 *pos, Vec3 *dir, float force)
{
    Vec3 up;
    float down;

    up.x = 0.0f;
    up.z = 0.0f;
    up.y = 1.0f;
    down = 0.0f - ((up.x * dir->x) + (up.y * dir->y) + (up.z * dir->z));
    if (prop)
        flagOfProp(prop);
    if (down < 0.1f)
        return;
    {
        if (force > 1.0f)
            sub_EFBD0(14, 36, pos, &up, 0, prop, 0.0f, 1);
        else {
            SoundRequest sound;
            pos->x += up.x * 0.02f;
            pos->y += up.y * 0.02f;
            pos->z += up.z * 0.02f;
            sub_111AE0(0, &dword_7AC5C0, 0, pos, &up);
            sub_111AE0(0, &dword_7AC660, 0, pos, &up);
            sub_45390(&sound);
            sound.range = 20.0f;
            sound.hasPos = 1;
            sound.id = 3492;
            sound.pos.x = pos->x;
            sound.pos.y = pos->y;
            sound.pos.z = pos->z;
            sub_45820(&sound);
        }
    }
}
