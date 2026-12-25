#include "types.h"
#include "actors.h"
#include "effects.h"
#include "random.h"
#include "blast.h"

/* 0xDFEC0-0xE0072: small bursts of the particles at 0x735B08. The names are guesses. */

extern ParticleDef unk_735B08[4];               /* by WeaponMode.unk68, 0 to 3 */

void lastEmitterSetRadius(float radius);

static __forceinline Prop *propFromId(unsigned int id)
{
    Prop *p;
    if (!id)
        return 0;
    p = &g_props[id >> 22];
    return p->id == id ? p : 0;
}

void sub_DFEC0(int kind, int index, float size, int playerMask, Vec3 *pos, Vec3 *rot, int room)
{
    if (size > 0.0f && index != -1) {
        int flags = 0;
        ParticleDef *def = &unk_735B08[index];
        int made;

        if (room > 0)
            flags = 0x10000;
        if (kind == 1)
            made = sub_111AE0(0, def, flags | 0x10, pos, rot);
        else
            made = sub_111AE0(0, def, flags, pos, rot);
        if (made) {
            emitterSetRoom(g_lastEmitter, room);
            if (kind != 1)
                lastEmitterSetRadius(0.5f);
            lastEmitterSetPlayerMask(playerMask);
            sub_10EB30(2.0f);
            sub_10EAE0((syncRand() * 2.3283064e-10f + 1.0f) * size * 0.5f, 1.0f);
        }
    }
}

void sub_DFFA0(int index, float size, Vec3 *pos, Vec3 *rot, unsigned int owner, int unused)
{
    if (size > 0.0f && index != -1) {
        Prop *p = propFromId(owner);
        sub_111AE0(0, &unk_735B08[index], 0, pos, rot);
        lastEmitterSetRadius(0.5f);
        sub_10EB30(2.0f);
        sub_10EAE0((syncRand() * 2.3283064e-10f + 1.0f) * size * 0.5f, 1.0f);
        if (p)
            lastEmitterSetOwnerNoFollow(p);
    }
}
