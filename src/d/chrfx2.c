#include "chrfx.h"
#include "effects.h"
#include "level.h"
#include "worldcalls.h"

extern int dword_73ED08;

void sub_11F030(void);
void sub_125890(struct Emitter *e, Vec3 *out);

void chrGlowSet(ChrFx *f, float glow, int mask)
{
    if (glow > 0.0f && glow <= 1.0f) {
        f->flags |= 2;
        f->glowMode = 0;
        f->glow = glow;
        f->glowMask = mask;
    } else {
        f->flags &= ~0x20002;
        f->glow = 0.0f;
        f->glowMask = 0;
    }
    if (f->flags & 2)
        f->flags |= 0x20000;
}

void chrGlowSetAll(ChrFx *f, float glow)
{
    chrGlowSet(f, glow, 63);
}

void sub_125F50(ChrFx *f, float glow)
{
    if (glow > 0.0f && glow <= 1.0f) {
        f->flags |= 2;
        f->glowMode = 0;
        f->glow = glow;
        f->glowMask = 63;
    } else {
        f->flags &= ~0x20002;
        f->glow = 0.0f;
        f->glowMask = 0;
    }
}

void sub_126240(void)
{
    sub_11F030();
    dword_73ED08 = sub_378400(sub_125890, 1);
}

void sub_126260(ChrFx *f, Prop *a)
{
    sub_1252C0(f, 1.0f, a);
}
