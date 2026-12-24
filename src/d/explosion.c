/* flags: /Ob1 */
/* /Ob1: 0xEEFDE calls sub_E0F00, which /O2 alone would inline */
/* Projectiles that go off: what is seen and heard of it, and the shake of the players near it. */
#include <math.h>
#include "projectile.h"
#include "actors.h"
#include "effects.h"
#include "system.h"
#include "maths.h"
#include "random.h"
#include "weapons.h"
#include "sound.h"
#include "game.h"
#include "level.h"
#include "net.h"
#include "physics.h"
#include "cpu.h"
#include "blast.h"
#include "spawn.h"

extern struct { int unk00; int unk04[6]; } unk_4E0FA0[];    /* kinds of Fx, 28 bytes */
extern struct { int model, flags; } dword_4DFB30[2];
extern ParticleDef unk_7357D0, unk_735A80, unk_735DE8, unk_735F40, unk_735FC8, unk_7361A8, unk_736828, unk_736E18;
extern ParticleDef unk_7378E0, unk_737BD8, unk_737C60, unk_737DB8, unk_7380F8, unk_7384B0, unk_738878, unk_738A68;
extern ParticleDef unk_738BC8, unk_738EC0, unk_739328, unk_7393B0, unk_739438, unk_7394C0, unk_739548, unk_7395D0;
extern ParticleDef unk_739690, unk_739870, unk_7398F8, unk_739A08, unk_7AFD60, unk_7AFE00, unk_7AFEA0, unk_7AFF40;
extern ParticleDef unk_7AFFE0, unk_7B0080, unk_7B0120, unk_7B01C0, unk_7B0260, unk_7B0300, unk_7B03A0, unk_7B0440;
extern ParticleDef unk_7B04E0, unk_7B0580, unk_7B0620, unk_7B06C0, unk_7B0800, unk_7B08A0, unk_7B0940, unk_7B09E0;
extern ParticleDef unk_7B0B20, unk_7B0BC0;

static int sub_E0F00(Projectile *p);

static __forceinline float dot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* the part along the axis added once more */
static __forceinline void mirror(Vec3 *v, Vec3 *axis)
{
    float along = dot(v, axis);

    v->x = along * axis->x + v->x;
    v->y = along * axis->y + v->y;
    v->z = along * axis->z + v->z;
}

/* most of the part along the axis taken away */
static __forceinline void flatten(Vec3 *v, Vec3 *axis)
{
    float along = dot(v, axis);

    v->x = v->x - along * axis->x * 0.9f;
    v->y = v->y - along * axis->y * 0.9f;
    v->z = v->z - along * axis->z * 0.9f;
}

static __forceinline void normalise(Vec3 *v)
{
    float square = v->x * v->x + v->y * v->y + v->z * v->z;

    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);

        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

/* the way from a point to (x, y, z), of length 1 */
static __forceinline void direction(Vec3 *out, float x, float y, float z, Vec3 *from)
{
    out->x = x - from->x;
    out->y = y - from->y;
    out->z = z - from->z;
    normalise(out);
}

static __forceinline void randomVector(Vec3 *v)
{
    v->x = (randomFloat() - 0.5f) * 2.0f;
    v->y = (randomFloat() - 0.5f) * 2.0f;
    v->z = (randomFloat() - 0.5f) * 2.0f;
}

/* the handler of such a piece: smoke in its last ticks */
void sub_E7A10(Prop *piece)
{
    Vec3 dir;
    float left, end;

    piece->unk1A4 -= dword_4E7944;
    if ((float)piece->unk1A4 < 0.0f) {
        propFree(piece);
        return;
    }
    randomVector(&dir);
    dir.x *= 0.3f;
    dir.y = dir.y * 0.3f + 1.0f;
    dir.z *= 0.3f;
    normalise(&dir);
    left = dword_4E8CEC * 6.0f - piece->unk1A4;
    end = dword_4E8CEC * 0.75f;
    if (left < end)
        puffAddInRoom(1, piece, &piece->pos, &dir, 1.0f - left / end + 0.3f, 0.0f, 0.2f);
}

/* a piece of model thrown from a place */
static void sub_EC880(int model, Vec3 *pos, Vec3 *force, int flags)
{
    Vec3 rot, at, away;
    Prop *piece;

    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    piece = sub_A6EC0(1, model, pos, &rot, 0, 0);
    piece->flags |= 0x62;
    S32(piece, 0x80) = sub_16C170(piece, 2);
    if (!S32(piece, 0x80)) {
        propFree(piece);
        return;
    }
    sub_172760(S32(piece, 0x80), piece, 9, flags, 0);
    randomVector(&at);
    at.x *= 0.03f;
    at.y *= 0.03f;
    at.z *= 0.09f;
    randomVector(&away);
    away.x *= 3000.0f;
    away.y *= 3000.0f;
    away.z *= 3000.0f;
    away.x = force->x + away.x;
    away.y = force->y + away.y;
    away.z = force->z + away.z;
    sub_171100(S32(piece, 0x80), &at, &away);
    piece->health = 100.0f;
    sub_A5CE0(piece, 3, sub_E7A10);
    piece->state = 1;
    piece->unk1A4 = (int)(dword_4E8CEC * 6.0f);
}

/* the characters hear it, in story mode only, and when a player or one of his has set it off (guess) */
void sub_EDBE0(Vec3 *pos, Vec3 *end, Projectile *p)
{
    float square;

    if (byte_7DE455 == 10) {
        if ((p->flags & 1) || (g_gameFlags & 0x200))
            return;
        if (!(p->unk100 == 1 || (p->unk108 && p->unk108->kind == 512 && (U8(p->unk108->chr, 8) & 1))) && !(p->target && sub_278040(p->target)))
            return;
        if (p->type == 23) {
            float radius = unk_4DB490[p->blast].radius * 1.5f;

            radius *= radius;
            square = radius * radius;
        } else {
            square = 16.0f;
        }
        sub_E9380(pos, end, square, p);
    }
}

static void sub_EDCB0(Vec3 *force, Vec3 *pos)
{
    Vec3 dir;
    float x = force->x, y = force->y, z = force->z;
    float square = x * x + y * y + z * z;
    int i;

    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);

        dir.x = inv * x;
        dir.y = inv * y;
        dir.z = inv * z;
    }
    for (i = 0; i < 2; i++)
        sub_EC880(dword_4DFB30[i].model, pos, force, dword_4DFB30[i].flags);
}

/* NONMATCHING: 9 of 1,860 instructions: base and index exchanged where the loop over the players reads g_players, the operands
   of one product in case 33, alignment. difftest INCOMPLETE (seeds 1, 77, 5303: no conclusive run). 1,000 own runs of this text on made-up records (x87 at 24 bits,
   stubs for the callees), every case and nearly every instruction executed, are exactly the same; a mistake planted in one of 158 blocks shows in 155 */
/* the projectile goes off. Returns it, or 0 when it is gone already */
Projectile *sub_EDD40(Projectile *p)
{
    float range;
    int i;

    switch (p->blast) {
    case 15:
        sub_111AE0(0, &unk_735FC8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_735DE8, 0, &p->unk01C, &p->surface);
        sub_10E660(0.1f);
        break;
    case 10:
        sub_111AE0(0, &unk_739690, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_735A80, 0, &p->unk01C, &p->surface);
        sub_10E660(0.3f);
        break;
    case 11:
    case 12:
        sub_111AE0(0, &unk_7378E0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_739690, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_735A80, 0, &p->unk01C, &p->surface);
        sub_10E660(0.3f);
        break;
    case 13:
    case 14: {
        Vec3 up;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_111AE0(0, &unk_736E18, 0, &p->unk01C, &up);
        sub_111AE0(0, &unk_7393B0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_739328, 0, &p->unk01C, &p->surface);
        break;
    }
    case 25:
    case 48: {
        Vec3 up;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_111AE0(0, &unk_737C60, 0, &p->unk01C, &up);
        sub_111AE0(0, &unk_7357D0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7361A8, 0, &p->unk01C, &p->surface);
        break;
    }
    case 24: {
        Vec3 dir, look;

        look.x = dword_7B0CC0->unk334.x;
        look.y = dword_7B0CC0->unk334.y;
        look.z = dword_7B0CC0->unk334.z;
        for (i = 0; i < 10; i++) {
            dir.x = randomFloat() * 2.0f - 1.0f;
            dir.y = randomFloat() * 2.0f - 1.0f;
            dir.z = randomFloat() * 2.0f - 1.0f;
            mirror(&dir, &look);
            dir.y += 0.3f;
            normalise(&dir);
            sub_111AE0(0, &unk_7394C0, 0, &p->unk01C, &dir);
        }
        sub_111AE0(0, &unk_739870, 0, &p->unk01C, &p->surface);
        break;
    }
    case 36: {
        Vec3 dir, look;

        look.x = dword_7B0CC0->unk334.x;
        look.y = dword_7B0CC0->unk334.y;
        look.z = dword_7B0CC0->unk334.z;
        for (i = 0; i < (syncRand() % 5 > 3); i++) {
            dir.x = randomFloat() * 2.0f - 1.0f;
            dir.y = randomFloat() * 2.0f - 1.0f;
            dir.z = randomFloat() * 2.0f - 1.0f;
            {
                float along = dir.x * look.x + dir.y * look.y + dir.z * look.z;

                dir.x += along * look.x;
                dir.y += along * look.y + 0.3f;
                dir.z += along * look.z;
            }
            normalise(&dir);
            dir.x *= 0.2f;
            dir.y *= 0.2f;
            dir.z *= 0.2f;
            sub_111AE0(0, &unk_7394C0, 0, &p->unk01C, &dir);
        }
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_10EAE0(0.5f, 0.25f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        sub_10EAE0(0.5f, 0.25f);
        sub_10EB30(2.0f);
        break;
    }
    case 34: {
        Vec3 dir, look;

        look.x = dword_7B0CC0->unk334.x;
        look.y = dword_7B0CC0->unk334.y;
        look.z = dword_7B0CC0->unk334.z;
        for (i = 0; i < 5; i++) {
            dir.x = randomFloat() * 2.0f - 1.0f;
            dir.y = randomFloat() * 2.0f - 1.0f;
            dir.z = randomFloat() * 2.0f - 1.0f;
            mirror(&dir, &look);
            dir.y += 0.3f;
            normalise(&dir);
            sub_111AE0(0, &unk_7395D0, 0, &p->unk01C, &dir);
        }
        i = syncRand() % 3;
        if (i == 0)
            sub_111AE0(0, &unk_739870, 0, &p->unk01C, &p->surface);
        else if (i == 1)
            sub_111AE0(0, &unk_738878, 0, &p->unk01C, &p->surface);
        else
            sub_111AE0(0, &unk_737DB8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_735F40, 0, &p->unk01C, &p->surface);
        break;
    }
    case 16: {
        Vec3 dir, look;

        look.x = dword_7B0CC0->unk334.x;
        look.y = dword_7B0CC0->unk334.y;
        look.z = dword_7B0CC0->unk334.z;
        for (i = 0; i < 5; i++) {
            dir.x = randomFloat() * 2.0f - 1.0f;
            dir.y = randomFloat() * 2.0f - 1.0f;
            dir.z = randomFloat() * 2.0f - 1.0f;
            flatten(&dir, &look);
            dir.y += 0.5f;
            normalise(&dir);
            if (randomFloat() > 0.8f)
                sub_111AE0(0, &unk_739438, 0, &p->unk01C, &dir);
            else
                sub_111AE0(0, &unk_7398F8, 0, &p->unk01C, &dir);
        }
        sub_111AE0(0, &unk_737BD8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_739548, 0, &p->unk01C, &p->surface);
        break;
    }
    case 17: {
        Vec3 dir, at, force;

        at.x = p->unk01C.x;
        at.y = p->unk01C.y;
        at.z = p->unk01C.z;
        at.y -= 0.3f;
        dir.x = p->surface.x;
        dir.y = p->surface.y;
        dir.z = p->surface.z;
        dir.y += 0.2f;
        normalise(&dir);
        sub_111AE0(0, &unk_7AFE00, 0, &at, &dir);
        at.y += 0.6f;
        sub_111AE0(0, &unk_7AFE00, 0, &at, &dir);
        sub_111AE0(0, &unk_7B0440, 0, &p->unk01C, &dir);
        sub_111AE0(0, &unk_7B0260, 0, &p->unk01C, &dir);
        force.x = dir.x * 8000.0f;
        force.y = dir.y * 8000.0f;
        force.z = dir.z * 8000.0f;
        for (i = 0; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];

            if (chr && chr->def) {
                float z = chr->prop->pos.z - p->unk01C.z;
                float y = chr->prop->pos.y - p->unk01C.y;
                float x = chr->prop->pos.x - p->unk01C.x;

                if (x * x + y * y + z * z < 30.0f && (dword_79094C != 4 || (chr->index >= g_numPlayers && !sub_278040(chr))))
                    sub_126260((ChrFx *)((char *)chr + 0xC68), 0);
            }
        }
        sub_EDCB0(&force, &p->unk01C);
        break;
    }
    case 18:
        sub_111AE0(0, &unk_7B0580, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        break;
    case 20:
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_10EAE0(1.5f, 1.5f);
        break;
    case 29: {
        Vec3 offset;

        offset.x = 3.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        sub_111AE0(0, &unk_7AFFE0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.0f, 1.0f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7B06C0, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_111AE0(0, &unk_7B0A80, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_111AE0(0, &unk_7B0620, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(4.0f, 5.0f);
        sub_10E9D0(&offset);
        break;
    }
    case 30: {
        Vec3 offset;

        offset.x = 10.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        sub_111AE0(0, &unk_7B0A80, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_10E660(0.8f);
        sub_111AE0(0, &unk_7B0620, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(4.0f, 5.0f);
        sub_10E660(0.8f);
        sub_10E9D0(&offset);
        break;
    }
    case 31: {
        Vec3 offset;

        offset.x = 3.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        sub_111AE0(0, &unk_7AFFE0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.0f, 1.0f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7AFFE0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.0f, 1.0f);
        sub_10E9D0(&offset);
        sub_10E660(1.0f);
        sub_111AE0(0, &unk_7B0A80, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(3.0f, 3.0f);
        sub_111AE0(0, &unk_7B06C0, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(4.0f, 3.0f);
        sub_111AE0(0, &unk_7B0620, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(4.0f, 5.0f);
        sub_10E9D0(&offset);
        break;
    }
    case 33: {
        Vec3 dir, offset;

        offset.x = 3.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        sub_111AE0(0, &unk_7B01C0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(1.6f, 1.2f);
        sub_10EB70(2.0f);
        sub_111AE0(0, &unk_7B0080, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(1.6f, 2.0f);
        sub_10EB70(2.0f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7B0800, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 1.0f);
        sub_10EB70(2.0f);
        sub_111AE0(0, &unk_7B09E0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.2f, 4.0f);
        sub_10EB70(2.0f);
        sub_10E660(0.15f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7B01C0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.2f, 2.4f);
        sub_10EB70(2.0f);
        sub_10E660(0.15f);
        sub_111AE0(0, &unk_7B0BC0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(2.4f, 2.4f);
        sub_10EB70(2.0f);
        sub_10E660(0.15f);
        sub_111AE0(0, &unk_7AFD60, 0x5000, &p->unk01C, &p->surface);
        sub_10EB70(0.1f);
        sub_10EAE0(3.9f, 1.3f);
        sub_10EB70(2.0f);
        sub_10E660(0.3f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7B01C0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(5.2f, 3.9f);
        sub_10EB70(2.0f);
        sub_10E660(0.3f);
        direction(&dir, p->unk01C.x, p->unk01C.y, p->unk01C.z, &dword_7B0CC0->unk27C);
        sub_111AE0(0, &unk_7B0940, 0x1000, &p->unk01C, &dir);
        sub_10E660(0.3f);
        break;
    }
    case 6:
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_10EAE0(1.0f, 1.0f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        sub_10EAE0(1.0f, 1.0f);
        sub_10EB30(2.0f);
        break;
    case 43:
        sub_21780(3249);
        if (sub_E0F00(p))
            sub_FAC70(p->unk108->player->controller, &p->unk01C, &p->surface, 1.0f, 1.0f);
        sub_668A0(10.0f);
        break;
    case 35:
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_10EAE0(0.7f, 0.25f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        sub_10EAE0(0.7f, 0.25f);
        sub_10EB30(2.0f);
        break;
    case 21:
        sub_111AE0(0, &unk_7B0580, 0, &p->unk01C, &p->surface);
        if (FIELD(Prop *, p, 0xA0))
            lastEmitterSetBounds(p->unk0A0->roomNum, 0);
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        if (FIELD(Prop *, p, 0xA0))
            lastEmitterSetBounds(p->unk0A0->roomNum, 0);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        if (FIELD(Prop *, p, 0xA0))
            lastEmitterSetBounds(p->unk0A0->roomNum, 0);
        sub_111AE0(0, &unk_7AFEA0, 0, &p->unk01C, &p->surface);
        p->flags |= 0x20000;
        break;
    case 22:
        sub_111AE0(0, &unk_738A68, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_738BC8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_739A08, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7AFEA0, 0, &p->unk01C, &p->surface);
        break;
    case 23:
        sub_111AE0(0, &unk_7AFF40, 0, &p->unk01C, &p->surface);
        break;
    case 26:
        sub_111AE0(0, &unk_7B0A80, 0x1000, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B06C0, 0x1000, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7AFEA0, 0, &p->unk01C, &p->surface);
        break;
    case 28:
        if (p->surface.y == 1.0f)
            sub_111AE0(0, &unk_7B04E0, 0, &p->unk01C, &p->surface);
        else
            sub_111AE0(0, &unk_7B0300, 0, &p->unk01C, &p->surface);
        break;
    case 32:
        sub_111AE0(0, &unk_738A68, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B03A0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7AFEA0, 0, &p->unk01C, &p->surface);
        break;
    case 37:
        sub_111AE0(0, &unk_7380F8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B0B20, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_736828, 0x1000, &p->unk01C, &p->surface);
        break;
    case 41:
        sub_111AE0(0, &unk_7380F8, 0, &p->unk01C, &p->surface);
        sub_10EAE0(2.0f, 2.0f);
        sub_111AE0(0, &unk_7B0B20, 0, &p->unk01C, &p->surface);
        sub_10EAE0(2.0f, 2.0f);
        break;
    case 39:
        if (p->surface.y > 0.8f)
            sub_111AE0(0, &unk_738EC0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7384B0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B0B20, 0, &p->unk01C, &p->surface);
        break;
    case 38:
        p->unk01C.z -= 3.0f;
        sub_111AE0(0, &unk_7B0120, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_10EB30(2.0f);
        sub_10E660(0.0f);
        p->unk01C.z += 6.0f;
        sub_111AE0(0, &unk_7B0120, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_10EB30(2.0f);
        sub_10E660(0.4f);
        p->unk01C.z -= 3.0f;
        sub_111AE0(0, &unk_7B0120, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_10EB30(2.0f);
        sub_10E660(0.8f);
        break;
    case 40:
    case 47:
        sub_111AE0(0, &unk_7B0120, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(1.0f, 1.0f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_736828, 0x1000, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        sub_10EAE0(1.0f, 1.0f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_7B0800, 0x1000, &p->unk01C, &p->surface);
        break;
    case 42:
        sub_111AE0(0, &unk_7B08A0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B0800, 0x1000, &p->unk01C, &p->surface);
        break;
    case 44:
    case 45:
    case 46:
        if (FIELD(Prop *, p, 0xA0)) {
            for (i = 0; i < 3; i++) {
                Vec3 rot, middle, away, jump, push;
                Prop *piece;

                randomVector(&rot);
                rot.x *= 360.0f;
                rot.y *= 360.0f;
                rot.z *= 360.0f;
                middle.x = FIELD(Prop *, p, 0xA0)->centre.x + FIELD(Prop *, p, 0xA0)->pos.x;
                middle.y = FIELD(Prop *, p, 0xA0)->centre.y + FIELD(Prop *, p, 0xA0)->pos.y;
                middle.z = FIELD(Prop *, p, 0xA0)->centre.z + FIELD(Prop *, p, 0xA0)->pos.z;
                away.x = (((syncRand() * 2.3283064e-10f) - 0.5f) * 1.5f) * FIELD(Prop *, p, 0xA0)->unk1C0.x;
                away.y = (((syncRand() * 2.3283064e-10f) - 0.5f) * 1.5f) * FIELD(Prop *, p, 0xA0)->unk1C0.y;
                away.z = (((syncRand() * 2.3283064e-10f) - 0.5f) * 1.5f) * FIELD(Prop *, p, 0xA0)->unk1C0.z;
                middle.x = away.x + middle.x;
                middle.y = away.y + middle.y;
                middle.z = away.z + middle.z;
                piece = propCreate(i + 20, &middle, &rot, 0, 0);
                piece->flags |= 16;
                piece->maxHealth = 0.0f;
                piece->health = 0.0f;
                S32(piece, 0x80) = sub_16C170(piece, 2);
                sub_172760(S32(piece, 0x80), piece, 17, -1, 384);
                sub_16B790(S32(piece, 0x80), 8, 255);
                randomVector(&jump);
                jump.x = piece->unk1C0.x * jump.x;
                jump.y = piece->unk1C0.y * jump.y;
                jump.z = piece->unk1C0.z * jump.z;
                middle.x = jump.x * 0.25f + middle.x;
                middle.y = jump.y * 0.25f + middle.y;
                middle.z = jump.z * 0.25f + middle.z;
                randomVector(&push);
                push.x *= 500.0f;
                push.y *= 500.0f;
                push.z *= 500.0f;
                sub_16C980(S32(piece, 0x80), &middle, &push);
                if (byte_7DE455 == 10)
                    sub_AE240(piece, 30.0f, 6);
                else
                    sub_AE240(piece, 15.0f, 2);
            }
        }
        break;
    default:
        for (i = 0; i < 2; i++) {
            int fx = i == 0 ? unk_4DB490[p->blast].fx[0] : unk_4DB490[p->blast].fx[1];

            if (fx != -1 && unk_4E0FA0[fx].unk00)
                sub_FF8A0(0, fx, &p->unk01C);
        }
        break;
    }
    range = unk_4DB490[p->blast].shake;
    for (i = 0; i < g_numPlayers; i++) {
        Vec3 to;
        float square;

        to.x = p->unk01C.x;
        to.y = p->unk01C.y;
        to.z = p->unk01C.z;
        to.x -= g_players[i].unk0B4.x;
        to.y -= g_players[i].unk0B4.y;
        to.z -= g_players[i].unk0B4.z;
        square = (to.z * to.z + to.y * to.y) + to.x * to.x;

        if (square < range * range) {
            float part = square / (range * range);
            float near = 1.2f - part;

            playerSetShake(&g_players[i], near, 0.8f - part * 0.8f, 0.1f - part * 0.1f);
            g_players[i].unkFBC = 2.75f;
            g_players[i].unkFC0 = near > 0.9f ? 0.9f : near;
        }
    }
    if (unk_4DB490[p->blast].flags & 1) {
        sub_DC550(p);
        return 0;
    }
    sub_EDBE0(&p->unk01C, 0, p);
    sub_186480(&p->unk01C, unk_4DB490[p->blast].radius * unk_4DB490[p->blast].radius);
    return p;
}

/* 1: thrown or fired by a player who is in the game */
static int sub_E0F00(Projectile *p)
{
    if (p->unk100 == 1 && p->unk108->player->controller >= 0)
        return 1;
    return 0;
}
