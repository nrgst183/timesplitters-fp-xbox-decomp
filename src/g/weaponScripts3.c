#include <math.h>
#include "weapon.h"
#include "actors.h"
#include "maths.h"
#include "sound.h"
#include "game.h"
#include "model.h"
#include "weapons.h"
#include "chrcalls.h"
#include "drawcalls.h"

/* per-weapon event handlers, third group */

extern int   dword_4EEBEC[];    /* emitters of the charged shot, -1 ends */

int   sub_34DD10(void);
void  sub_34DE50(void);
void  sub_3508B0(Gun *, HeldGun *, int, int);
void  sub_1BB180(Gun *, int, Vec3 *);
int   sub_1B6340(Gun *);
int   sub_1B63B0(Gun *, int);
int   sub_1B6400(Gun *, int);
Emitter *sub_12F30(Prop *, int);

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float tableSin(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

/* step per tick that covers 0 to 1 in the given time */
static __inline float perSecond(float seconds)
{
    return 1.0f / (dword_4E8CEC * seconds);
}

#define RAD(x) (0.017453292f * (x))

int sub_1C55F0(int event, Gun *gun, HeldGun *owner, int *out)
{
    Vec3 pos;
    float local[16], world[16];
    double v;
    float swayX, swayY, rate, step, x;
    int i;
    Prop *model;
    Prop *prop;

    switch (event) {
    case GUN_DELAY:
        *(float *)out = 0.2f;
        return 1;
    case GUN_SOUND:
        gun->spin = 0.0f;
        gun->spinTarget = 0.0f;
        *out = gun->mode ? 3229 : 3223;
        return 0;
    case GUN_LOAD:
        sub_45590(3223);
        sub_45590(3224);
        sub_45590(3227);
        sub_45590(3228);
        sub_45590(3225);
        sub_45590(3226);
        sub_45590(3229);
        texLoad(209);
        break;
    case GUN_EQUIP:
        gun->spin = 0.0f;
        gun->spinTarget = 0.0f;
        gun->unkA4 = -1;
        sub_34C0D0(&dword_791D50[dword_7B0C7C->controller], 1);
        sub_34DD20(0);
        if (gun->mode == 0) {
            sub_34DD20(1);
            sub_1B8690(3224, owner, 1);
        }
        return 1;
    case 6:
        sub_34DD20(0);
        return 1;
    case 8:
        return gun->mode == 0;
    case GUN_FIRED:
        if (gun->mode == 1) {
            gun->spinTarget += 0.1f;
            sub_3508B0(gun, owner, 0, 0x90000);
        }
        return 1;
    case GUN_TICK:
        model = gun->model;
        if (model) {
            sub_1B8530(owner, &pos, 1);
            gun->spinTarget = (float)(v = mathClamp(gun->spinTarget, 0.0f, 1.0f));
            step = (float)dword_4E8CEC;
            x = 1.0f / (step * 0.3f);
            step *= 1.2f;
            x *= step;
            gun->spin = mathClamp(gun->spin, 0.0f - x, 1.0f);
            x = (float)v;
            x *= dword_7E71F0;
            sub_468A0(&model->sound22C, &pos, 3226, x, 50.0f, 1.0f, 0);
            x = gun->spin;
            x *= dword_7E71F0;
            sub_468A0(&model->sound228, &pos, 3225, x, 50.0f, 1.0f, 0);
            gun->spinTarget -= 0.05f;
            if (gun->mode == 1 || gun->state == 2 || gun->state == 5) {
                rate = perSecond(0.3f);
                rate = 0.0f - rate;
            } else
                rate = perSecond(0.3f);
            gun->spin += rate;
        }
        sub_34DE50();
        return 1;
    case 15:
        if (gun && gun->model && sub_34DD10()) {
            prop = (Prop *)gun->model;
            swayX = dword_7DE318 % 510 * (1.0f / 510.0f);
            swayX *= 6.2831855f;
            swayX = tableSin(swayX);
            swayX *= 0.005f;
            swayY = dword_7DE318 % 350 * (1.0f / 350.0f);
            swayY *= 6.2831855f;
            swayY = tableSin(swayY);
            swayY *= 0.005f;
            sub_1BB180(gun, 0x20000, &pos);
            sub_151790(world, prop->pos.x, prop->pos.y, prop->pos.z,
                       RAD(prop->unk0C0), RAD(prop->heading), RAD(prop->unk0C8));
            x = prop->pos.y;
            x += swayY;
            step = prop->pos.x;
            step += swayX;
            sub_153550(local, step, x, prop->pos.z);
            sub_34CAA0(world, local, &pos);
            return 1;
        }
        break;
    case GUN_RANGE:
        *out = 5;
        return 1;
    case GUN_ANIM:
        if (gun->anim == 24) {
            for (i = 6; i <= 19; i++)
                sub_1B56E0(gun, i, 1);
            return 1;
        }
        if (gun->anim == 25) {
            sub_1B8690(3227, owner, 1);
    case 5:
            if (sub_34DD10())
                sub_34DD20(3);
            return 1;
        }
        if (gun->anim == 26) {
            sub_1B8690(3228, owner, 1);
            return 1;
        }
        if (gun->anim == 39) {
            for (i = 6; i <= 19; i++)
                sub_1B56E0(gun, i, 0);
            sub_34DD20(0);
        } else if (gun->anim == 21 || gun->anim == 22) {
            for (i = 6; i <= 19; i++)
                sub_1B56E0(gun, i, 0);
            sub_1B8690(3259, owner, 1);
            sub_34DD20(0);
        } else if (gun->anim == 27) {
            for (i = 6; i <= 19; i++)
                sub_1B56E0(gun, i, 1);
        } else if (gun->anim == 10 && (sub_34DD10() == 3 || !sub_34DD10())) {
            sub_34DD20(1);
            sub_1B8690(3224, owner, 1);
        }
        return 0;
    case GUN_ANIM_END:
        if (gun->anim == 26) {
            sub_34DD20(1);
            return 1;
        }
        break;
    case GUN_ANIM_TICK:
        if (gun->anim == 25) {
            for (i = 6; i <= 19; i++)
                sub_1B56E0(gun, i, gun->animTime > 2.48f ? 1 : 0);
        }
        if (gun->anim == 26 && gun->animTime > 0.41f) {
            for (i = 6; i <= 19; i++)
                sub_1B56E0(gun, i, 0);
        }
        break;
    case 24:
        return 1;
    }
    return 0;
}

int sub_1C5E10(int event, Gun *gun, HeldGun *owner, int *out)
{
    Vec3 pos;
    Prop *model;
    float volume;

    switch (event) {
    case GUN_EQUIP:
        gun->spin = 0.0f;
        break;
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.29f, 1);
        break;
    case GUN_LOAD:
        sub_45590(3260);
        sub_45590(3261);
        sub_45590(3262);
        sub_45590(3181);
        sub_45590(3248);
        sub_A5E40(1777);
        texLoad(201);
        texLoad(214);
        texLoad(213);
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_TICK:
        model = gun->model;
        if (model) {
            volume = absf(dword_7B0CC0->unk384 - model->unk0E0) < 0.001f || !(dword_7B0C7C->flags & 0x20) ? 0.0f : 1.0f;
            sub_1B8530(owner, &pos, 0);
            sub_468A0(&model->sound22C, &pos, 3248, dword_7E71F0 * volume, 50.0f, 1.0f, 0);
            model->unk0E0 = dword_7B0CC0->unk384;
            approachValue(&gun->spin, gun->mode == 1 ? 1.1f : 0.0f, (gun->mode == 1 ? 0.2f : 0.02f) * dword_4E794C);
            sub_468A0(&model->sound228, &pos, 3261, gun->spin, 50.0f, 1.0f, 0);
        }
        return 1;
    case GUN_HIT:
        switch ((int)out) {
        case 0:
        case 1:
            sub_1B8690(3260, owner, 1);
            break;
        case 2:
            sub_1B8690(3262, owner, 1);
            break;
        }
        break;
    }
    return 0;
}

int sub_1C6520(int event, Gun *gun, HeldGun *owner, int *out)
{
    Vec3 pos;
    Prop *model;
    float volume;

    switch (event) {
    case GUN_LOAD:
        sub_45590(3204);
        sub_45590(3212);
        texLoad(208);
        texLoad(216);
        texLoad(215);
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_ANIM:
        switch (gun->anim) {
        case 21:
            sub_1B8710(3259, owner, 0.31f, 1);
            break;
        case 12:
            sub_1B8710(3204, owner, 0.4f, 1);
            break;
        }
        break;
    case GUN_TICK:
        model = gun->model;
        if (model) {
            volume = absf(dword_7B0CC0->unk384 - model->unk0E0) < 0.001f || !(dword_7B0C7C->flags & 0x20) ? 0.0f : 1.0f;
            sub_1B8530(owner, &pos, 0);
            sub_468A0(&model->sound22C, &pos, 3212, dword_7E71F0 * volume, 50.0f, 1.0f, 0);
            model->unk0E0 = dword_7B0CC0->unk384;
        }
        return 1;
    }
    return 0;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* owner->charge builds up while firing; gun->spin turns model part 6 */
int sub_1C74D0(int event, Gun *gun, HeldGun *owner, int *out)
{
    float matrix[16];
    Vec3 pos;
    float dt, room;
    float *part;
    int *sound;
    int old, slow;

    switch (event) {
    case GUN_STOP:
        sub_46570(&owner->sound, 1.0f, 0.3f, 0);
        break;
    case GUN_LOAD:
        sub_45590(3211);
        sub_45590(3210);
        texLoad(202);
        break;
    case GUN_EQUIP:
        gun->spin = 0.0f;
        gun->spinTarget = 0.0f;
        break;
    case GUN_TICK:
        old = ((Prop *)owner->prop)->sound22C;
        sound = &((Prop *)owner->prop)->sound22C;
        dt = 1.0f / dword_4E8CEC;
        dt *= dword_4E794C;
        owner->charge -= dt * 0.12f;
        owner->charge -= (1.05f - owner->charge) * dt * 0.15f;
        if (owner->charge < 0.0f)
            owner->charge = 0.0f;
        if (gun->mode == 0 && !gun->charging)
            gun->spin *= 0.97f;
        if (gun->mode == 1 || gun->charging) {
            slow = gun->spin < 4.0f;
            room = 0.5f - owner->charge;
            if (room > 0.0f) {
                if (gun->mode == 1)
                    owner->charge += room * dt * 0.9f;
                else
                    owner->charge += dt * 0.203f;
            }
            owner->charge = MIN(owner->charge, 1.0f);
            gun->spin += dword_4E794C * 0.15f;
            gun->spin = MIN(gun->spin, 10.0f);
            if (slow)
                gun->spin = MIN(gun->spin, 4.0f);
        }
        gun->spinTarget += gun->spin * dword_4E794C;
        if (gun->spinTarget > 360.0f)
            gun->spinTarget -= 360.0f;
        sub_1B8530(owner, &pos, 1);
        sub_468A0(sound, &pos, 3211, ((float)sqrt(gun->spin * 0.1f) - 0.15f) * dword_7E71F0, 50.0f, 1.0f, 0);
        if (*sound >= 0) {
            sub_454B0(*sound, gun->spin * 0.05f + 0.75f);
            if (*sound != old)
                sub_21910(3210, dword_7E71F0, &pos);
        }
        if (gun->mode) {
            room = gun->unkD8 + dt * 3.0f;
            gun->unkD8 = room > 1.0f ? 1.0f : room;
        } else {
            room = gun->unkD8 - dt * 3.0f;
            gun->unkD8 = room < 0.0f ? 0.0f : room;
        }
        break;
    case 12:
        if (!gun->model)
            break;
        part = (gun->model->obj->mtx + (6) * 16);
        pos.x = part[12];
        pos.y = part[13];
        pos.z = part[14];
        matFromEuler(matrix, 0.0f, 0.0f, RAD(gun->spinTarget));
        if (sub_1B6340(gun) == 10)
            sub_1531D0(part, matrix);
        else
            sub_153650(part, matrix);
        part[12] = pos.x;
        part[13] = pos.y;
        part[14] = pos.z;
        if (gun->unkD8 > 0.0f && gun->state != 3 && gun->state != 6) {
            part = (gun->model->obj->mtx + (3) * 16);
            sub_153550(matrix, 0.0f, 0.0f, gun->unkD8 * 0.06f);
            sub_153650(part, matrix);
        }
        break;
    case GUN_TRIGGER:
        gun->charging = 1;
        if (gun->spin >= 4.0f && owner->charge > 0.9f)
            owner->charge += 0.001f;
        if (gun->spin < 4.0f || owner->charge > 0.9f)
            return 2;
        if (gun->mode == 0)
            room = owner->charge * 0.012f + 0.014f;
        else
            room = owner->charge * 0.011f + 0.012f;
        room += owner->charge;
        owner->charge = room;
        if (owner->charge > 1.0f)
            owner->charge = 1.0f;
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.415f, 1);
        break;
    }
    return 0;
}

/* holding the trigger builds owner->charge; it falls again when released */
int sub_1C7A80(int event, Gun *gun, HeldGun *owner, int *out)
{
    float dt, time, t;
    int i;

    switch (event) {
    case GUN_OVERLAY:
        overlayCurrent()->blue = 127;
        overlayCurrent()->colourAlpha = 30;
        return 1;
    case GUN_STOP:
        sub_46570(&owner->sound, 1.0f, 0.2f, 0);
        break;
    case GUN_LOAD:
        sub_45590(3182);
        sub_45590(3233);
        sub_45590(3182);
        break;
    case GUN_SOUND:
        *out = 3233;
        break;
    case GUN_FIRE_TICK:
        if (gun->stateTime > 2.0f)
            owner->charge = 1.0f - (gun->stateTime - 2.0f) * (2.0f / 3.0f);
        if (gun->stateTime > 3.5f) {
            owner->charge = 0.0f;
            sub_1B5680(gun, 1);
        }
        return 1;
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.04f, 1);
        break;
    case GUN_TICK:
        dt = 1.0f / dword_4E8CEC;
        dt *= dword_4E794C;
        time = 1.0f / dword_4E8CEC;
        time *= 60.0f;
        if (!gun->charging && gun->state != 8) {
            if (owner->unkF0 > time * 30.0f) {
                owner->charge -= ((1.05f - owner->charge) * 0.8f + 0.15f) * dt;
                if (owner->charge < 0.0f)
                    owner->charge = 0.0f;
            } else
                owner->charge -= dt * 0.05f;
        }
        return 1;
    case GUN_TRIGGER:
        gun->charging = 1;
        if (dword_7B0C7C->controller < 0) {
            if (dword_7DE318 - gun->unk3D0 > dword_4E8CEC * 0.08f) {
                gun->unk3D0 = (float)dword_7DE318;
                return 0;
            }
            return 2;
        }
        if (sub_1B63B0(gun, 3)) {
            time = gun->animTime;
            owner->charge = gun->unkF0;
            if (sub_1B6400(gun, 3)) {
                owner->charge = 1.0f;
                sub_1B5680(gun, 8);
                sub_1B9E90(gun, 14);
                sub_1B8690(3182, owner, 1);
                if (gun->model) {
                    for (i = 0; dword_4EEBEC[i] >= 0; i++) {
                        Emitter *emitter = sub_12F30(gun->model, dword_4EEBEC[i]);
                        emitterSetRoom(emitter, dword_7B0C7C->controller + 202);
                        emitterSetFlags(emitter, 0x10000, 0);
                        emitterRestart(emitter);
                    }
                }
                return 2;
            }
            for (i = 0; i < sizeof(dword_4FC9A0) / sizeof(dword_4FC9A0[0]); i++) {
                t = dword_4FC9A0[i] * (1.0f / dword_4D1994);
                if (t >= time) {
                    if (gun->unk3D0 != t) {
                        gun->unk3D0 = t;
                        return 0;
                    }
                    return 2;
                }
            }
            return 2;
        }
        time = owner->charge;
        sub_1B9E90(gun, 3);
        sub_1B62D0(gun, time);
        gun->unk3D0 = 0.0f;
        return 2;
    case GUN_RANGE:
        *out = 6;
        return 1;
    }
    return 0;
}
