/* Particle birth and update helpers for one emitter. */
#include "particle.h"
#include "system.h"
#include "maths.h"
#include "cpu.h"
#include <math.h>

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))


void emitterFreeParticles(Emitter *e)
{
    if (e) {
        if (e->particles) {
            heapFree(e->particles);
            if (e->flags & 1)
                e->state = 1;
        }
        e->particles = 0;
        e->unk44 = 0;
        e->unk48 = 0;
        e->unk4C = 0;
    }
}

/* how many particles can be alive at once: an even number, except when unk3C and unk40 are 0 (then it is unk44, twice that for shape 2) */
int sub_10C120(Emitter *e, ParticleDef *def)
{
    int n = (int)((((EmitterDef *)def->id)->unk04 + ((EmitterDef *)def->id)->unk08) * e->unk74 * def->unk44 + 1.0f);

    if (n % 2)
        n++;
    if (def->unk3C == 0.0f && def->unk40 == 0.0f)
        n = (int)def->unk44;
    return ((EmitterDef *)def->id)->shape == 2 ? n * 2 : n;
}

void sub_10C190(Emitter *e)
{
    ParticleDef *def;
    int n;

    if (e) {
        def = EMITTER_DEF(e);
        if (def) {
            emitterFreeParticles(e);
            n = sub_10C120(e, def);
            n = MIN(n, 500);
            if (((EmitterDef *)def->id)->shape == 5 || ((EmitterDef *)def->id)->shape == 6) {
                e->particles = heapAlloc(n * 88, 1, e, emitterFreeParticles);
                e->unk44 = n;
            } else {
                e->particles = heapAlloc(n * 52, 1, e, emitterFreeParticles);
                e->unk44 = n;
            }
        }
    }
}

void sub_10C220(Emitter *e, ParticleDef *def)
{
    e->def = def;
    e->particles = 0;
    e->flags = def->unk04;
    e->pos.x += def->pos.x;
    e->pos.y += def->pos.y;
    e->pos.z += def->pos.z;
    e->rot.x += def->rot.x;
    e->rot.y += def->rot.y;
    e->rot.z += def->rot.z;
    e->unk20[0] = e->pos.x;
    e->unk20[1] = e->pos.y;
    e->unk20[2] = e->pos.z;
    e->active = 1;
    e->unk10 = 1;
    e->unk11 = 0;
    e->state = 2;
    e->unk68 = 1.0f;
    e->unk6C = 1.0f;
    e->unk70 = 1.0f;
    e->unk74 = 1.0f;
}

/* the next particle to use, the oldest one when all are alive */
static Particle *sub_10C2E0(Emitter *e)
{
    char *particles = e->particles;
    Particle *p;
    int i;

    if (!particles) {
        sub_10C190(e);
        particles = e->particles;
        if (!particles)
            return 0;
    }
    if (e->unk4C >= e->unk44) {
        e->unk4C = e->unk44;
        if (EMITTER_PARTICLE(e)->shape == 5 || EMITTER_PARTICLE(e)->shape == 6)
            p = (Particle *)(particles + e->unk48 * sizeof(SpinParticle));
        else
            p = (Particle *)(particles + e->unk48 * sizeof(Particle));
        e->unk48++;
        if (e->unk48 >= e->unk44)
            e->unk48 = 0;
        return p;
    }
    i = e->unk48 + e->unk4C;
    while (i >= e->unk44)
        i -= e->unk44;
    if (EMITTER_PARTICLE(e)->shape == 5 || EMITTER_PARTICLE(e)->shape == 6)
        p = (Particle *)(particles + i * sizeof(SpinParticle));
    else
        p = (Particle *)(particles + i * sizeof(Particle));
    e->unk4C++;
    return p;
}

float sub_10C390(float t, float *keys, int count)
{
    int i;

    if (count == 0)
        return 0.5f;
    if (count == 1)
        return keys[1];
    if (t <= keys[0])
        return keys[1];
    if (t >= keys[(count - 1) * 2])
        return keys[(count - 1) * 2 + 1];
    for (i = count - 1; i; i--)
        if (t >= keys[i * 2])
            break;
    return (t - keys[i * 2]) / (keys[i * 2 + 2] - keys[i * 2]) * (keys[i * 2 + 3] - keys[i * 2 + 1]) + keys[i * 2 + 1];
}


static __inline unsigned int packColour(Vec3 *c)
{
    return (((((unsigned int)c->x << 8) | ((unsigned int)c->y & 0xFF)) << 8) | ((unsigned int)c->z & 0xFF)) << 8;
}

static __inline void unpackColour(Vec3 *c, unsigned int colour)
{
    c->x = (float)RED(colour);
    c->y = (float)GREEN(colour);
    c->z = (float)BLUE(colour);
}

static int sub_10C400(Emitter *e, Particle *p)
{
    EmitterDef *def = EMITTER_PARTICLE(e);
    float t = p->age / p->life;
    Vec3 c, r2, r1;

    c.x = (float)RED(def->unk20); c.y = (float)GREEN(def->unk20); c.z = (float)BLUE(def->unk20);
    r2.x = (float)RED(def->unk2C); r2.y = (float)GREEN(def->unk2C); r2.z = (float)BLUE(def->unk2C);
    r1.x = (float)RED(def->unk24); r1.y = (float)GREEN(def->unk24); r1.z = (float)BLUE(def->unk24);
    if (t <= def->unk28) {
        t /= def->unk28;
        c.x = (r1.x - c.x) * t + c.x;
        c.y = (r1.y - c.y) * t + c.y;
        c.z = (r1.z - c.z) * t + c.z;
    } else {
        t = (t - def->unk28) / (1.0f - def->unk28);
        c.x = (r2.x - r1.x) * t + r1.x;
        c.y = (r2.y - r1.y) * t + r1.y;
        c.z = (r2.z - r1.z) * t + r1.z;
    }
    return (((((unsigned int)c.x << 8) | ((unsigned int)c.y & 0xFF)) << 8) | ((unsigned int)c.z & 0xFF)) << 8;
}

int sub_10C550(Emitter *e, Particle *p)
{
    EmitterDef *def = EMITTER_PARTICLE(e);
    unsigned int colour = def->unk20;

    if (colour != def->unk2C || def->unk28 != 0.0f) {
        if (def->unk28 != 0.0f)
            colour = sub_10C400(e, p);
        else {
            float t = p->age / p->life;
            Vec3 c, a, b;
            a.x = (float)RED(def->unk20); a.y = (float)GREEN(def->unk20); a.z = (float)BLUE(def->unk20);
            b.x = (float)RED(def->unk2C); b.y = (float)GREEN(def->unk2C); b.z = (float)BLUE(def->unk2C);
            c.x = (b.x - a.x) * t + a.x;
            c.y = (b.y - a.y) * t + a.y;
            c.z = (b.z - a.z) * t + a.z;
            colour = (((((unsigned int)c.x << 8) | ((unsigned int)c.y & 0xFF)) << 8) | ((unsigned int)c.z & 0xFF)) << 8;
        }
    }
    return colour + p->colour;
}

void sub_111310(Vec3 *rot, float spread, Vec3 *out, float t, float least);
void sub_111370(Vec3 *v, float x, float y, float z);
int  sub_10F810(Emitter *e, Vec3 *pos);

extern float dword_4E6154, dword_4E6158;    /* size and speed of the swaying of particles */
static float dword_4E615C = 0.02f;          /* how much it moves them up and down: only used here */

/* from -1 to 1, and from -0.5 to 0.5 */
#define RANDOM_HALF()   (sub_153BD0() - 0.5f)
#define RANDOM_TWICE()  ((sub_153BD0() - 0.5f) * 2.0f)      /* the same as randomSigned, but it subtracts first */

/* -1 to 1 */
static __forceinline float randomSigned(void)
{
    float x = sub_153BD0() * 2.0f;

    return x - 1.0f;
}

#define NORMALISE(v) { \
        float len = ((v)->z * (v)->z) + ((v)->x * (v)->x) + ((v)->y * (v)->y); \
        if (len > 0.0000001f) { \
            float scale = divSqrt(1.0f, len); \
            (v)->x *= scale; \
            (v)->y *= scale; \
            (v)->z *= scale; \
        } \
    }

/* the same with the parts read first, y before x: this decides the order in which the compiler adds the squares (z, x, y) */
#define NORMALISE_READ(v) { \
        float ny = (v)->y, nx = (v)->x, nz = (v)->z; \
        float len = (nx * nx) + (ny * ny) + (nz * nz); \
        if (len > 0.0000001f) { \
            float scale = divSqrt(1.0f, len); \
            (v)->x *= scale; \
            (v)->y *= scale; \
            (v)->z *= scale; \
        } \
    }

static __inline void vecScale(Vec3 *v, float s)
{
    v->x *= s;
    v->y *= s;
    v->z *= s;
}

/* a place in the space where the emitter releases particles
   NONMATCHING: the order of the factors when x is scaled (types 5 and 6), and order and registers where the place is moved into the circle. That the centre
   of the circle is an array is a guess: with two single values limit, the centre and the words of types 1 to 4 stand elsewhere on the stack. The squares are added in the order of the original for every type. difftest SAME with seeds 1, 77 and 5303;
   600 runs on made-up valid records (types 0 to 8), all of the code executed: none different */
void sub_10C660(Emitter *e, Vec3 *out, Vec3 *origin)
{
    int type = e->def->unk00;

    if (type == 7) {
        ((void (*)(Emitter *, Vec3 *, Vec3 *))e->def->unk54)(e, out, origin);
        return;
    }
    if (type == 0) {
        out->x = origin->x;
        out->y = origin->y;
        out->z = origin->z;
        return;
    }
    if (type != 1 && type != 2) {
        if (type != 3 && type != 4) {
            if (type == 5) {
                float t = e->time / e->def->scale.y;
                float outer, inner, r;

                if (!(1.0f > t))
                    t = 1.0f;
                outer = t * e->def->scale.x;
                inner = (e->time / e->length) * e->def->scale.x;
                r = sub_153BD0() * (outer - inner) + inner;
                out->x = randomSigned();
                out->y = 0.0f;
                out->z = randomSigned();
                NORMALISE(out)
                out->x *= r;
                out->y = 0.0f;
                out->z *= r;
                sub_111370(out, *(float *)&e->def->unk64[0], *(float *)&e->def->unk64[1], *(float *)&e->def->unk64[2]);
            } else if (type == 6) {
                float size = e->unk98.x;
                float limit = (e->time / e->length * 4.0f + 1.0f) * e->unk98.x;
                float r = sub_153BD0();
                float centre[2];
                float dx, dz, d;

                centre[0] = e->unk98.y * size * 2.0f;
                centre[1] = e->unk98.z * size * 2.0f;
                out->x = randomSigned();
                out->y = 0.0f;
                out->z = randomSigned();
                NORMALISE(out)
                out->x = out->x * r * size;
                out->y = 0.0f;
                out->z = out->z * r * size;
                dz = out->z - centre[1];
                dx = out->x - centre[0];
                d = dx * dx + dz * dz;
                if (d > limit * limit) {
                    d = (float)sqrt(d);
                    out->x = dx * (1.0f / d) * limit + centre[0];
                    out->z = dz * (1.0f / d) * limit + centre[1];
                }
                sub_111370(out, *(float *)&e->def->unk64[0], *(float *)&e->def->unk64[1], *(float *)&e->def->unk64[2]);
            } else {
                return;
            }
        } else {
            float x = e->def->scale.x, y = e->def->scale.y, z = e->def->scale.z;

            out->x = randomSigned() * x;
            if (e->def->unk00 == 4)
                out->y = randomSigned() * y;
            else
                out->y = 0.0f;
            out->z = randomSigned() * z;
            sub_111370(out, *(float *)&e->def->unk64[0], *(float *)&e->def->unk64[1], *(float *)&e->def->unk64[2]);
        }
    } else {
        float x = e->def->scale.x, y = e->def->scale.y, z = e->def->scale.z;
        float r = sub_153BD0();

        out->x = randomSigned();
        if (e->def->unk00 == 2)
            out->y = randomSigned();
        else
            out->y = 0.0f;
        out->z = randomSigned();
        NORMALISE_READ(out)
        out->x = out->x * r * x;
        out->y = out->y * r * y;
        out->z = out->z * r * z;
        sub_111370(out, *(float *)&e->def->unk64[0], *(float *)&e->def->unk64[1], *(float *)&e->def->unk64[2]);
    }
    out->x += origin->x;
    out->y += origin->y;
    out->z += origin->z;
}

/* how long a particle lives: drawn by chance, or on average */
static __inline float particleLife(EmitterDef *look, int random)
{
    if (random)
        return RANDOM_TWICE() * look->unk08 + look->unk04;
    return look->unk08 * 0.5f + look->unk04;
}

/* a new particle at this place */
static void sub_10CC00(Emitter *e, Particle *p, Vec3 *origin)
{
    ParticleDef *def = e->def;
    EmitterDef *look = (EmitterDef *)def->id;
    float a, b, c, mix, up, least, speed;

    sub_10C660(e, &p->pos, origin);
    p->life = particleLife(look, 1);
    if (e->flags & 0x1000000)
        p->life *= 0.5f;
    if (e->flags & 0x2000000)
        p->life *= 0.25f;
    p->age = 0.0f;
    a = sub_153BD0();
    b = sub_153BD0();
    c = sub_153BD0();
    mix = b * def->unk28;
    up = 1.0f - ((1.0f - def->unk28) * a + mix);
    p->random = 0.5f - ((1.0f - def->unk2C) * c + mix);
    if (e->flags & 0x4000000)
        least = 1.5707964f - e->def->unk30;
    else
        least = 0.0f;
    sub_111310(&e->rot, e->def->unk30, &p->vel, up, least);
    speed = ((b - 0.5f) * def->unk24 + def->unk20) * e->unk6C;
    p->vel.x = (p->vel.x * speed);
    p->vel.y = speed * p->vel.y;
    p->vel.z = speed * p->vel.z;
    if (look->shape != 2) {
        p->spin = RANDOM_HALF() * look->unk7C + look->unk78;
        p->spinSpeed = RANDOM_HALF() * look->unk84 + look->unk80;
    }
    if (look->shape == 5 || look->shape == 6) {
        SpinParticle *s = (SpinParticle *)p;

        s->axis.x = look->u.corners[0].x;
        s->axis.y = look->u.corners[0].y;
        s->axis.z = look->u.corners[0].z;
        s->axis.x += RANDOM_TWICE() * look->u.corners[1].x;
        s->axis.y += RANDOM_TWICE() * look->u.corners[1].y;
        s->axis.z += RANDOM_TWICE() * look->u.corners[1].z;
        {
            float len = (s->axis.z * s->axis.z) + (s->axis.y * s->axis.y) + (s->axis.x * s->axis.x);

            if (len > 0.0000001f) {
                float scale = divSqrt(1.0f, len);
                vecScale(&s->axis, scale);
            }
        }
        if (s->axis.y == 1.0f) {
            s->up.x = 1.0f;
            s->up.y = 0.0f;
            s->up.z = 0.0f;
        } else {
            Vec3 up;

            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            s->up.x = (s->axis.y * up.z) - (s->axis.z * up.y);
            s->up.y = (s->axis.z * up.x) - (s->axis.x * up.z);
            s->up.z = (s->axis.x * up.y) - (s->axis.y * up.x);
        }
        s->turn.x = look->u.corners[2].x;
        s->turn.y = look->u.corners[2].y;
        s->turn.z = look->u.corners[2].z;
        s->turn.x += RANDOM_TWICE() * look->u.corners[3].x;
        s->turn.y += RANDOM_TWICE() * look->u.corners[3].y;
        s->turn.z += RANDOM_TWICE() * look->u.corners[3].z;
    }
    p->unk18 = RANDOM_HALF() * look->unk94 + look->unk90;
    if (look->unk30 && !(look->unk00 & 0x20)) {
        float r = sub_153BD0();

        p->colour = ((((unsigned int)(RED(look->unk30) * r) << 8 | (unsigned int)(GREEN(look->unk30) * r)) << 8) | (unsigned int)(BLUE(look->unk30) * r)) << 8;
    } else if (look->unk30) {
        unsigned int red = (unsigned int)(sub_153BD0() * RED(look->unk30));
        unsigned int green = (unsigned int)(sub_153BD0() * GREEN(look->unk30));
        unsigned int blue = (unsigned int)(sub_153BD0() * BLUE(look->unk30));

        p->colour = (((red << 8 | green) << 8) | blue) << 8;
    } else {
        p->colour = 0;
    }
    if (look->shape == 2)
        *sub_10C2E0(e) = *p;
}

#define SINE_INDEX(angle) ((int)((angle) * 325.94931f + 0.5f))
#define SINE(angle) dword_7A38A0[SINE_INDEX(angle) & 0x7FF]
#define COSINE(angle) dword_7A38A0[(SINE_INDEX(angle) + 512) & 0x7FF]

#define ROOT(a) ((float)sqrt(a))
/* out = s * v */
#define SCALE_TO(out, s, v) { (out).x = ((s) * (v).x); (out).y = ((s) * (v).y); (out).z = ((s) * (v).z); }

/* one step of a particle */
static void sub_10D070(Emitter *e, Particle *p, float dt)
{
    EmitterDef *look = EMITTER_PARTICLE(e);
    float step = e->unk6C * dt;

    if (look->unk00 & 8) {
        float angle = (p->age / (look->unk08 + look->unk04) + p->spin) * dword_4E6158;
        float r = look->unk64 * p->random + look->unk60;
        float turned = p->spinSpeed * p->age + p->spin;

        r = (((r * r) * dword_4E6154) * SINE(angle)) * p->unk18;
        p->vel.x += SINE(turned) * r;
        p->vel.y += ((SINE(angle * 2.0f) + 1.0f) * 0.5f) * dword_4E615C;
        p->vel.z += COSINE(turned) * r;
    }
    if (e->flags & 0x20004000) {
        p->vel.x += e->unk98.x;
        p->vel.y += e->unk98.y;
        p->vel.z += e->unk98.z;
    }
    p->pos.x += p->vel.x * dt;
    p->pos.y += p->vel.y * dt;
    p->pos.z += p->vel.z * dt;
    p->vel.x += (RANDOM_HALF() * look->unk98) * step;
    p->vel.x *= 1.0f - step * look->unk88;
    p->vel.y -= p->unk18 * step;
    p->vel.y += (RANDOM_HALF() * look->unk98) * step;
    p->vel.y *= 1.0f - step * look->unk88;
    p->vel.z += (RANDOM_HALF() * look->unk98) * step;
    p->vel.z *= 1.0f - step * look->unk88;
    p->age += dt;
    if (e->flags & 0x4000) {
        p->vel.x -= e->unk98.x;
        p->vel.y -= e->unk98.y;
        p->vel.z -= e->unk98.z;
    }
    if ((look->shape == 5 || look->shape == 6) && !(e->flags & 0x8000)) {
        SpinParticle *s = (SpinParticle *)p;
        float speed = s->turn.x * s->turn.x + s->turn.y * s->turn.y + s->turn.z * s->turn.z;

        if (speed > 0.0f) {
            Vec3 axis;
            Mtx turn;

            speed = ROOT(speed);
            SCALE_TO(axis, 1.0f / speed, s->turn)
            matFromAxisAngle(&turn.m[0][0], &axis.x, speed * dt);
            matRotateVec(&turn, &s->axis);
            matRotateVec(&turn, &s->up);
        }
    }
    if (e->flags & 4) {
        float ground = e->groundY + 0.01f;

        if (ground > p->pos.y && dt > 0.0f) {
            p->pos.y = ground;
            p->vel.y = 0.0f - (1.0f - look->unk8C) * p->vel.y;
            p->vel.x = (1.0f - look->unk8C) * p->vel.x;
            p->vel.z = (1.0f - look->unk8C) * p->vel.z;
            if ((look->shape == 5 || look->shape == 6) && absf(p->vel.y) < 0.01f) {
                SpinParticle *s = (SpinParticle *)p;
                float len;

                s->axis.x = 0.0f;
                s->up.y = 0.0f;
                s->axis.z = 0.0f;
                s->up.z = 0.0f;
                len = s->up.x * s->up.x;
                if (len > 0.0000001f) {
                    float scale = divSqrt(1.0f, len);
                    s->up.x *= scale;
                    s->up.y *= scale;
                    s->up.z *= scale;
                }
                len = (s->axis.x * s->axis.x) + (s->axis.y * s->axis.y) + (s->axis.z * s->axis.z);
                if (len > 0.0000001f) {
                    float scale = divSqrt(1.0f, len);
                    vecScale(&s->axis, scale);
                }
                s->turn.x = 0.0f;
                s->turn.y = 0.0f;
                s->turn.z = 0.0f;
                p->vel.y = 0.0f;
            }
            if (look->unk00 & 0x10)
                p->age += (p->life - p->age) * 0.5f;
            if (e->flags & 8)
                sub_10F810(e, &p->pos);
        }
    }
}

/* how many particles are alive at once when the emitter has run for a while: an even number */
static __inline int particleCount(Emitter *e)
{
    float life = particleLife(EMITTER_PARTICLE(e), 0);
    float rate = e->def->unk44 * e->unk74;
    float on = (e->def->unk38 * 0.5f) + e->def->duration;
    float release = (e->def->unk40 * 0.5f) + e->def->unk3C;
    int n;

    if (on > release && release < 1.0f && on > 0.0f)
        rate = release / on * rate;
    n = (int)(rate * life + 1.0f);
    if (n % 2)
        n++;
    return n;
}

/* fill an emitter with the particles that it would have after running for a while
   NONMATCHING: up to the loop only the register of (float)n differs, and the original copies it before it divides; in the second arm share * p->vel.z has its factors the other way round
   (docs/KNOWN_DEVIATIONS.md: seen only when both are NaN); other registers besides. All other sums and products have the order of the original.
   The original reads e->def again behind the average life (0x10D604) although nothing was stored; of the forms tried only a helper with a test on a constant, such as particleLife, gives that.
   The three divisions by drag stay apart only with (0 - slow) written out in the last one; one shared 1 / drag differs in a last bit. */
void sub_10D5E0(Emitter *e)
{
    int n = particleCount(e), i;
    float left = (float)n;

    for (i = 0; i < n; i++) {
        Particle *p = sub_10C2E0(e);
        float age;

        sub_10CC00(e, p, &e->pos);
        age = ((1.0f / n) * left) * p->life;
        p->age = age;
        left -= 1.0f;
        if (EMITTER_PARTICLE(e)->unk88 <= 0.0f) {
            p->pos.x += (e->unk6C * age) * p->vel.x;
            p->pos.y += (e->unk6C * age) * p->vel.y;
            p->pos.z += (e->unk6C * age) * p->vel.z;
            p->pos.y -= (((e->unk6C * p->unk18) * age) * age) * 0.5f;
            p->vel.y -= (e->unk6C * p->unk18) * age;
        } else {
            float slow = EMITTER_PARTICLE(e)->unk88 * e->unk6C;
            float drag = 0.0f - slow;
            float rest = (float)exp(drag * age);
            float fall, speed;

            p->pos.x += (rest / drag * p->vel.x) * e->unk6C;
            p->vel.x = rest * p->vel.x;
            fall = 0.0f - p->unk18 * e->unk6C;
            speed = p->vel.y * drag + fall;
            p->pos.y += (((rest - 1.0f) * speed) / (drag * drag)) + ((fall * age) / (0.0f - drag));
            p->vel.y = (fall - speed * rest) * (-1.0f / (0.0f - slow));     /* 0 - slow is drag: the original divides by it each time, and with drag here the compiler shares one reciprocal */
            p->pos.z += (rest / drag * p->vel.z) * e->unk6C;
            p->vel.z = rest * p->vel.z;
        }
    }
}

/* it stops for good when its time is over */
static __inline int runsOnce(Emitter *e, ParticleDef *def)
{
    if (def->duration == 0.0f && def->unk38 == 0.0f)
        return 1;
    if (e->flags & 0x800000)
        return 1;
    if ((e->flags & 0x400) && e->unk5C == 0.0f)
        return 1;
    return 0;
}

/* how long a particle of this kind can live at most */
static __forceinline float longestLife(ParticleDef *def)
{
    return ((EmitterDef *)def->id)->unk08 + ((EmitterDef *)def->id)->unk04;
}

/* one step of an emitter: release particles, move them, and work out their box */
void sub_10D890(Emitter *e, float dt)
{
    if (dt <= 0.0f)
        return;
    if (e->unk64 > 0.0f) {
        if (dt > e->unk64) {
            dt -= e->unk64;
            e->unk64 = 0.0f;
        } else {
            e->unk64 -= dt;
            return;
        }
    }
    e->age += dt;
    if (!e->unk10 && e->state != 0 && e->state != 1)
        e->state = 1;
    if (!e->unk11 && e->unk10 && (e->state == 0 || e->state == 1)) {
        if (e->def->unk54 >= 0)
            e->time = 0.0f;
        e->state = 2;
        if ((e->flags & 0x200000) && EMITTER_PARTICLE(e)->shape != 2)
            sub_10D5E0(e);
        if (e->def->unk54 >= 0) {
            e->unk20[0] = e->pos.x;
            e->unk20[1] = e->pos.y;
            e->unk20[2] = e->pos.z;
        }
    }
    if (e->state) {
        ParticleDef *def = e->def;
        EmitterDef *look = (EmitterDef *)def->id;
        int i, k, count;
        float life;

        if (e->state == 2) {
            *(float *)&e->unk54 = 0.0f;
            if (!(e->flags & 0x400)) {
                e->unk5C = RANDOM_HALF() * def->unk38 + def->duration;
                if (e->unk5C < 0.0f || (e->flags & 0x800000))
                    e->unk5C = 0.0f;
                e->length = RANDOM_HALF() * def->unk40 + def->unk3C;
                if (e->length < 0.0f)
                    e->length = 0.0f;
            }
            e->state = 3;
        }
        if (e->state == 3 && e->unk10) {
            if (e->length >= e->time) {
                Vec3 step;
                int n;

                step.x = 0.0f;
                step.y = 0.0f;
                step.z = 0.0f;
                if (def->unk3C == 0.0f && def->unk40 == 0.0f) {
                    n = (int)((int)def->unk44 * e->unk74);
                } else {
                    float t, amount;

                    if (e->flags & 0x800)
                        t = 1.0f - e->time / e->length;
                    else
                        t = 1.0f - def->unk48 * e->time;
                    amount = (((e->unk74 * def->unk44) * t) * dt) + *(float *)&e->unk54;
                    n = (int)amount;
                    *(float *)&e->unk54 = amount - n;
                }
                if ((e->flags & 0x80000) && e->length != e->time) {
                    if (e->unk68 != 1.0f)
                        e->unk68 -= (e->unk68 - 1.0f) / (e->length - e->time) * dt;
                    if (e->unk6C != 1.0f)
                        e->unk6C -= (e->unk6C - 1.0f) / (e->length - e->time) * dt;
                }
                if (look->shape == 4) {
                    step.x = (e->pos.x - e->unk20[0]) / n;
                    step.y = (e->pos.y - e->unk20[1]) / n;
                    step.z = (e->pos.z - e->unk20[2]) / n;
                }
                while (n > 0) {
                    Particle *p = sub_10C2E0(e);

                    if (look->shape == 4) {
                        Vec3 from;

                        from.x = e->pos.x - n * step.x;
                        from.y = e->pos.y - n * step.y;
                        from.z = e->pos.z - n * step.z;
                        sub_10CC00(e, p, &from);
                    } else {
                        sub_10CC00(e, p, &e->pos);
                    }
                    n--;
                }
            }
            e->time += dt;
            if (e->time >= e->unk5C) {
                if (runsOnce(e, def)) {
                    if (e->time >= e->length) {
                        e->state = 1;
                        e->time = 0.0f;
                    }
                } else {
                    if (!e->active) {
                        e->time = 0.0f;
                        e->state = 1;
                    } else {
                        e->time = 0.0f;
                        e->state = 2;
                    }
                }
            }
        } else {
            *(float *)&e->unk54 = 0.0f;
        }
        if (e->flags & 0x20000) {
            e->boxMin.x = e->boxMax.x = 0.0f;
            e->boxMin.y = e->boxMax.y = 0.0f;
            e->boxMin.z = e->boxMax.z = 0.0f;
        }
        count = e->unk4C;
        life = longestLife(e->def);
        k = e->unk48;
        for (i = 0; i < count; i++) {
            Particle *p;
            float age;
            char *at;

            if (EMITTER_PARTICLE(e)->shape == 5 || EMITTER_PARTICLE(e)->shape == 6)
                at = (char *)e->particles + k * sizeof(SpinParticle);
            else
                at = (char *)e->particles + k * sizeof(Particle);
            p = (Particle *)at;
            age = p->age + dt;
            if (age > life) {
                e->unk48++;
                if (e->unk48 >= e->unk44)
                    e->unk48 -= e->unk44;
                e->unk4C--;
            } else if (age > p->life) {
                p->age = age;
            } else if (look->shape == 2 && look->unk78 > p->age && (i & 1)) {
                p->age = age;
            } else {
                sub_10D070(e, p, dt);
            }
            if (e->flags & 0x20000) {
                float x = p->pos.x - e->pos.x;
                float y = p->pos.y - e->pos.y;
                float z = p->pos.z - e->pos.z;

                if (e->boxMin.x > x)
                    e->boxMin.x = x;
                if (e->boxMin.y > y)
                    e->boxMin.y = y;
                if (e->boxMin.z > z)
                    e->boxMin.z = z;
                if (x > e->boxMax.x)
                    e->boxMax.x = x;
                if (y > e->boxMax.y)
                    e->boxMax.y = y;
                if (z > e->boxMax.z)
                    e->boxMax.z = z;
            }
            k++;
            if (k >= e->unk44)
                k -= e->unk44;
        }
        if (e->state == 1 && !e->unk4C) {
            float *times = (float *)def->unk50;

            if (!times || (e->age > times[3] && e->age > times[11]))
                e->state = 0;
        }
    }
    if (e->flags & 0x20000) {
        float r = e->radius;

        Vec3 lo, hi;

        lo.x = e->boxMin.x - r;
        lo.y = e->boxMin.y - r;
        lo.z = e->boxMin.z - r;
        hi.x = e->boxMax.x + r;
        hi.y = e->boxMax.y + r;
        hi.z = e->boxMax.z + r;
        e->boxMin.x = lo.x;
        e->boxMin.y = lo.y;
        e->boxMin.z = lo.z;
        e->boxMax.x = hi.x;
        e->boxMax.y = hi.y;
        e->boxMax.z = hi.z;
        e->worldMin.x = e->pos.x + e->boxMin.x;
        e->worldMin.y = e->pos.y + e->boxMin.y;
        e->worldMin.z = e->pos.z + e->boxMin.z;
        e->worldMax.x = e->pos.x + e->boxMax.x;
        e->worldMax.y = e->pos.y + e->boxMax.y;
        e->worldMax.z = e->pos.z + e->boxMax.z;
    }
    e->unk11 = e->unk10;
    e->unk20[0] = e->pos.x;
    e->unk20[1] = e->pos.y;
    e->unk20[2] = e->pos.z;
}
