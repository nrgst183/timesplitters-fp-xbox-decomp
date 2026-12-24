/* Sounds of moving props, 0x257040 - 0x257860. Which sounds belong to a prop follows from its model number. */
#include <math.h>
#include "j.h"
#include "sound.h"
#include "physics.h"
#include "weapons.h"
#include "actors.h"
#include "maths.h"
#include "sqrt.h"
#include "game.h"


static int dword_51C3D0;      /* prop and time of the last impact sound */
extern int dword_75F5A4;


int sub_257040(int model, int *first, int *last, float *a)
{
    switch (model) {
    default:
        if (first)
            *first = -1;
        if (last)
            *last = -1;
        if (a)
            *a = 0;
        break;
    case 387:
    case 393:
    case 433:
    case 681:
    case 682:
    case 683:
    case 1110:
    case 1111:
        if (first)
            *first = 3297;
        if (last)
            *last = 3298;
        if (a)
            *a = 2.0f;
        break;
    }
    return 1;
}

/* sound of a rolling or sliding prop */
static int slideSound(int model)
{
    switch (model) {
    case 164:
    case 692:
    case 693:
    case 724:
    case 799:
    case 800:
    case 1115:
    case 1354:
    case 2226:
    case 2227:
    case 2228:
    case 2229:
    case 2230:
        return 3293;
    case 2237:
    case 2238:
    case 2239:
    case 2240:
    case 2241:
    case 2242:
        return 3530;
    }
    return -1;
}

static __forceinline void loadCrashSounds(int model)
{
    switch (model) {
    case 183:
        sub_45590(1646);
        sub_45590(1647);
        sub_45590(1648);
        sub_45590(1649);
        sub_45590(1650);
        sub_45590(1651);
        sub_45590(1652);
        sub_45590(1653);
        break;
    case 176:
        sub_45590(3533);
        sub_45590(3534);
        sub_45590(3535);
        sub_45590(3536);
        break;
    case 901:
    case 2200:
        sub_45590(946);
        sub_45590(947);
        sub_45590(3443);
        sub_45590(1535);
        break;
    case 1159:
    case 1341:
    case 1353:
        sub_45590(3323);
        break;
    case 842:
    case 2237:
    case 2238:
    case 2239:
    case 2240:
    case 2241:
    case 2242:
        sub_45590(81);
        break;
    }
}

/* loads the sounds a model needs */
void sub_257150(int model, int kind)                         /* kind is not used */
{
    sub_45590(slideSound(model));
    loadCrashSounds(model);
}

void sub_2572A0(Prop *p, int moving)
{
    int id = slideSound(p->modelNum);
    Vec3 *v;
    Body *b;
    float speed, old;
    if (id != -1) {
        if (moving) {
            v = (Vec3 *)sub_167A10(p->body);
            speed = mathSqrt(v->x * v->x + v->y * v->y + v->z * v->z) * 0.15f;
            b = bodyGet(p->body);
            speed = speed > 2.0f ? 2.0f : speed;
            old = b->volume * 0.8f;
            b->volume = old + speed * 0.2f;
            sub_468A0(&p->sound22C, &p->pos, id, speed > 1.5f ? 1.5f : b->volume, 25.0f, b->volume * 0.15f + 0.85f, 1);
        } else {
            bodyGet(p->body)->volume = 0;
            sub_45460(p->sound22C);
            p->sound22C = -1;
        }
    }
}

void sub_2573E0(void)
{
    dword_75F5A4 = 0;
    dword_51C3D0 = -1;
}

/* range of sounds and pitch variation of a model that makes noise by itself */
static int loopSounds(int model, int *first, int *last, float *vary)
{
    switch (model) {
    case 184:
        if (first)
            *first = 1663;
        if (last)
            *last = 1665;
        if (vary)
            *vary = 0.05f;
        return 1;
    case 181:
        if (first)
            *first = 1654;
        if (last)
            *last = 1659;
        if (vary)
            *vary = 0.2f;
        return 1;
    case 697:
    case 2259:
        if (first)
            *first = 842;
        if (last)
            *last = 845;
        if (vary)
            *vary = 0;
        return 1;
    }
    return 0;
}

/* the same for impacts */
static int impactSounds(int model, int *first, int *last, float *vary)
{
    switch (model) {
    case 182:
        if (first)
            *first = 1660;
        if (last)
            *last = 1662;
        if (vary)
            *vary = 0.25f;
        return 1;
    case 47:
        if (first)
            *first = 1666;
        if (last)
            *last = 1666;
        if (vary)
            *vary = 0;
        return 1;
    case 212:
        if (first)
            *first = 1668;
        if (last)
            *last = 1668;
        if (vary)
            *vary = 0;
        return 1;
    case 446:
        if (first)
            *first = 347;
        if (last)
            *last = 348;
        if (vary)
            *vary = 0.1f;
        return 1;
    }
    return 0;
}

void sub_257560(int model)
{
    int first, last;
    if (loopSounds(model, &first, &last, 0))
        while (first <= last)
            sub_45590(first++);
    if (impactSounds(model, &first, &last, 0))
        while (first <= last)
            sub_45590(first++);
}

void sub_257620(Prop *p)
{
    if (p->sound22C >= 0) {
        if (!sub_45540(p->sound22C)) {
            p->sound22C = -1;
            return;
        }
        p->flags018 |= 0x40;
    }
}

static __inline int soundAt(int id, float pitch, float volume, float range, Vec3 *pos)
{
    SoundRequest s;

    sub_45390(&s);
    s.hasPos = 1;
    s.id = id;
    s.unk14 = pitch;
    s.range = range;
    s.unk08 = 0;
    s.volume = volume;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    s.flags |= 0x2A0;
    return sub_45820(&s);
}

void sub_257650(Prop *p)
{
    int first, last;
    float vary;
    float pitch;
    Vec3 *pos;
    if (p->sound22C < 0) {
        loopSounds(p->modelNum, &first, &last, &vary);
        p->state = mathRandomExcept(first, last, p->state);
        pos = sub_A5A60(p);
        pitch = (sub_153BD0() - 0.5f) * vary + 1.0f;
        p->sound22C = soundAt(p->state, pitch, 1.8f, 25.0f, pos);
        p->flags018 |= 0x40;
    }
}

void sub_257760(Damage *hit)
{
    int first, last;
    float vary;
    Prop *p;
    if (hit->type != -1 && (dword_4DEB28[hit->type].flags & 0x80) && hit->position
        && (dword_51C3D0 != dword_7DE318 || dword_75F5A4 != hit->target->id)) {
        p = hit->target;
        impactSounds(p->modelNum, &first, &last, &vary);
        sub_46570(&hit->target->sound228, 2.0f, 0.6f, sub_A5A60(p));
        hit->target->sound228 = sub_21D00(localRand() % (last - first + 1) + first, 40.0f,
                                      (sub_153BD0() - 0.5f) * vary + 1.0f, 2.0f, sub_A5A60(hit->target));
        dword_51C3D0 = dword_7DE318;
        dword_75F5A4 = hit->target->id;
    }
}

/* installs the handlers above */
void sub_257860(Prop *p)
{
    if (loopSounds(p->modelNum, 0, 0, 0)) {
        sub_A5CE0(p, 0, sub_257650);
        sub_A5CE0(p, 3, sub_257620);
        p->flags |= 4;
        p->state = -1;
    }
    if (impactSounds(p->modelNum, 0, 0, 0)) {
        sub_9E720(p, sub_257760);
        p->flags |= 0x10;
    }
}
