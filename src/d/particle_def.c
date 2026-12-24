#include <string.h>
#include "particle.h"
#include "blast.h"

static ParticleDef *g_particleDef;
static EmitterDef *g_emitterDef;
extern FieldDef    *g_fieldDef;

void particleDefInit(ParticleDef *def, int id, int a3, int a4, float a5, float a6, float a7)
{
    memset(def, 0, sizeof(*def));
    def->id = id;
    def->unk20 = a5;
    def->unk24 = a6;
    def->unk30 = a7;
    g_particleDef = def;
    def->unk00 = a3;
    def->unk04 = a4;
    def->unk54 = -1;
    def->scale.x = 1.0f;
    def->scale.y = 1.0f;
    def->scale.z = 1.0f;
}

void particleDefCopy(ParticleDef *def, int id, ParticleDef *src)
{
    *def = *src;
    g_particleDef = def;
    def->id = id;
}

void sub_111480(float a, float b, float c)
{
    ParticleDef *def = g_particleDef;
    def->unk20 = a;
    def->unk24 = b;
    def->unk30 = c;
}

void particleDefSetScale(Vec3 *scale)
{
    ParticleDef *def = g_particleDef;
    def->scale.x = scale->x;
    def->scale.y = scale->y;
    def->scale.z = scale->z;
}

void sub_1114D0(float a, float b)
{
    ParticleDef *def = g_particleDef;
    def->unk28 = a;
    def->unk2C = b;
}

void sub_1114F0(float a, float b)
{
    ParticleDef *def = g_particleDef;
    def->duration = a;
    def->unk38 = b;
}

void sub_111510(float a, float b, float c, float d)
{
    ParticleDef *def = g_particleDef;
    def->unk3C = a;
    def->unk40 = b;
    def->unk44 = c;
    def->unk48 = d;
}

void sub_111550(int a)
{
    g_particleDef->unk50 = (float *)a;
}

void sub_111560(float a)
{
    ParticleDef *def = g_particleDef;
    if (def)
        def->unk70 = a;
}

void sub_111580(float a, float b)
{
    ParticleDef *def = g_particleDef;
    if (def) {
        def->unk74 = a;
        def->unk78 = b;
    }
}

void sub_1115A0(float a, float b)
{
    ParticleDef *def = g_particleDef;
    if (def) {
        def->unk7C = a;
        def->unk80 = b;
    }
}

void sub_1115D0(int a)
{
    ParticleDef *def = g_particleDef;
    if (def)
        def->unk54 = a;
}

void emitterDefInit(EmitterDef *def, int shape, int a3, int a4, float a5, int a6, int a7, float a8)
{
    g_emitterDef = def;
    memset(def, 0, sizeof(*def));
    def->shape = shape;
    def->unk14 = a3;
    def->unk00 = a4;
    def->unk04 = a5;
    def->unk10 = a6;
    def->unk18 = a7;
    def->unk1C = a8;
    if (shape == 5 || shape == 6)
        def->u.s.scale = 1.0f;
}

void emitterDefCopy(EmitterDef *def, EmitterDef *src)
{
    g_emitterDef = def;
    *def = *src;
}

void sub_111680(int a1, int a2, int a3, float value, float start, float in, float out)
{
    EmitterDef *def = g_emitterDef;
    int n = 0;

    if (start > 0.0f || in > 0.0f) {
        def->keys[0].time = start;
        def->keys[0].value = 0.0f;
        n = 1;
    }
    def->keys[n].time = in;
    def->keys[n].value = value;
    n++;
    if (out < 1.0f) {
        def->keys[n].time = out;
        def->keys[n].value = value;
        n++;
    }
    def->keys[n].time = 1.0f;
    def->keys[n].value = 0.0f;
    n++;
    def->numKeys = n;
    def->unk20 = a1;
    def->unk2C = a2;
    def->unk30 = a3;
}

void sub_111710(float *times, float *values, int count)
{
    int i;
    for (i = 0; i < count; i++) {
        g_emitterDef->keys[i].time = times[i];
        g_emitterDef->keys[i].value = values[i];
    }
    g_emitterDef->numKeys = count;
}

void sub_1117D0(int a, float b)
{
    EmitterDef *def = g_emitterDef;
    def->unk24 = a;
    def->unk28 = b;
}

void sub_1117F0(float a, float b, float c, float d, float e, float f)
{
    EmitterDef *def = g_emitterDef;
    def->unk60 = a;
    def->unk68 = c;
    def->unk64 = b;
    def->unk6C = d;
    def->unk70 = e;
    def->unk74 = f;
}

void sub_111840(float a, float b)
{
    EmitterDef *def = g_emitterDef;
    def->unk78 = a;
    def->unk70 = b;
}

void sub_111860(float a, float b, float c, float d)
{
    EmitterDef *def = g_emitterDef;
    def->unk78 = a;
    def->unk7C = b;
    def->unk80 = c;
    def->unk84 = d;
}

void sub_1118A0(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d)
{
    EmitterDef *def = g_emitterDef;
    def->u.corners[0].x = a->x;
    def->u.corners[0].y = a->y;
    def->u.corners[0].z = a->z;
    def->u.corners[1].x = b->x;
    def->u.corners[1].y = b->y;
    def->u.corners[1].z = b->z;
    def->u.corners[2].x = c->x;
    def->u.corners[2].y = c->y;
    def->u.corners[2].z = c->z;
    def->u.corners[3].x = d->x;
    def->u.corners[3].y = d->y;
    def->u.corners[3].z = d->z;
}

void sub_111920(float a, float b, float c, float d)
{
    EmitterDef *def = g_emitterDef;
    def->unk88 = a;
    def->unk8C = b;
    def->unk90 = c;
    def->unk94 = d;
}

void sub_111960(float a)
{
    g_emitterDef->unk98 = a;
}

void sub_111980(int a)
{
    g_emitterDef->unk10 = a;
}

void fieldDefInit(FieldDef *def, Vec3 *pos, float a3, int a4, int a5, int a6, float a7, float a8, float a9, float a10)
{
    memset(def, 0, sizeof(*def));
    def->pos.x = pos->x;
    def->pos.y = pos->y;
    def->pos.z = pos->z;
    def->unk0C = a3;
    def->unk10 = (float)a4;
    def->unk1C = a7;
    def->unk20 = a8;
    def->unk24 = a9;
    g_fieldDef = def;
    def->unk14 = a5;
    def->unk18 = a6;
    def->unk28 = a10;
}

void sub_111A10(float a, int b, int c)
{
    FieldDef *def = g_fieldDef;
    def->unk2C = a;
    def->unk30 = b;
    def->unk34 = c;
}
