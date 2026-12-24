#include <math.h>
#include "weapon.h"
#include "sound.h"
#include "draw.h"
#include "maths.h"
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "texture.h"
#include "weapons.h"
#include "text.h"
#include "drawstate.h"

/* per-weapon event handlers, second group: scopes and guns with running sounds */



extern int   dword_4EECC0[];    /* emitters of the flame, -1 ends */

void  sub_FB970(int player, Vec3 *pos, Vec3 *dir, float a, float unused);

/* draw the magnified middle of the screen into the scope texture, then put it on the model */
static void scopeDraw(int brightness, Gun *gun, Prop *model, int part)
{
    struct { int x, y, w, h; } old;
    int texW, texH, oldBlend, oldFilter;
    int u0, u1, v0, v1;

    if (!model)
        return;
    if (gun->unk3C == 1 && dword_791D50[dword_7B0C7C->controller] == -1) {
        oldBlend = sub_19640();
        oldFilter = sub_19D50();
        dword_791D50[dword_7B0C7C->controller] = dword_4E0D74;
        texW = g_texTable->info[dword_791D50[dword_7B0C7C->controller]].width;
        texH = g_texTable->info[dword_791D50[dword_7B0C7C->controller]].height;
        sub_19FC0(&old.x, &old.y, &old.w, &old.h);
        sub_1A010(0, 0, texW, texH);
        u0 = (int)(dword_7E71C8->cx - dword_7E71C8->width * 0.25f);
        u1 = (int)(dword_7E71C8->cx + dword_7E71C8->width * 0.25f);
        v0 = (int)(dword_7E71C8->cy - dword_7E71C8->height * 0.25f);
        v1 = (int)(dword_7E71C8->cy + dword_7E71C8->height * 0.25f);
        sub_1EDE0(dword_791D50[dword_7B0C7C->controller], -1);
        sub_19650(0);
        sub_1ED60(2);
        sub_19D70(1);
        sub_1EFB0(0, 0, texW, texH, 127);
        sub_1ED60(1);
        sub_1ED50(-6);
        sub_19D70(2);
        sub_1F090(0, 0, texW, texH, u0 * 16, v0 * 16, u1 * 16, v1 * 16,
                  ((((brightness << 8) | (brightness & 0xFF)) << 8 | (brightness & 0xFF)) << 8) | 0x7F);
        sub_1ED60(1);
        sub_1EDE0(-6, -1);
        sub_19650(oldBlend);
        sub_19D70(oldFilter);
        sub_1A010(old.x, old.y, old.w, old.h);
    }
    objSetPartTex(model->obj, part, dword_791D50[dword_7B0C7C->controller]);
}

void scopeEnd(void)
{
    if (dword_791D50[dword_7B0C7C->controller] != -1) {
        sub_1EDE0(dword_791D50[dword_7B0C7C->controller], -1);
        sub_1A0D0(31, 0, 0, g_texTable->info[dword_791D50[dword_7B0C7C->controller]].width,
                  g_texTable->info[dword_791D50[dword_7B0C7C->controller]].height, 0);
        sub_1EDE0(-6, -1);
        dword_791D50[dword_7B0C7C->controller] = -1;
    }
}

int sub_1C52C0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3218);
        sub_45590(3219);
        sub_45590(3221);
        sub_45590(3222);
        texLoad(818);
        texLoad(203);
        break;
    case GUN_ANIM:
        switch (gun->anim) {
        case 18:
            if (out) {
                sub_1B87B0(3218, owner, 1.2916666f, 1.2f, 1);
                sub_1B87B0(3219, owner, 2.6666665f, 1.2f, 1);
            }
            break;
        case 19:
            if (out)
                sub_1B8690(3219, owner, 1);
            break;
        case 9:
            sub_1B8690(3222, owner, 1);
            break;
        case 21:
            sub_1B8710(3259, owner, 0.2f, 1);
            break;
        }
        break;
    case GUN_SCOPE_DRAW:
        if (gun->model)
            scopeDraw(127, gun, gun->model, 2);
        return 1;
    case GUN_SCOPE_END:
        scopeEnd();
    case GUN_SOUND:
        return 1;
    }
    return 0;
}

int sub_1C5450(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3222);
        sub_45590(3218);
        sub_45590(3219);
        break;
    case GUN_STOP:
        sub_46570(&owner->sound, 1.0f, 0.5f, 0);
        break;
    case GUN_SCOPE_DRAW:
        if (gun->model)
            scopeDraw(127, gun, gun->model, 4);
        return 1;
    case GUN_SCOPE_END:
        scopeEnd();
        return 1;
    case GUN_ANIM:
        switch (gun->anim) {
        case 18:
            if (out) {
                sub_1B87B0(3218, owner, 1.2916666f, 1.2f, 1);
                sub_1B87B0(3219, owner, 2.6666665f, 1.2f, 1);
            }
            break;
        case 19:
            if (out)
                sub_1B8690(3219, owner, 1);
            break;
        case 9:
            sub_1B8690(3222, owner, 1);
            break;
        case 21:
            sub_1B8710(3259, owner, 0.2f, 1);
            break;
        }
        break;
    }
    return 0;
}

int sub_1C6AA0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3207);
        break;
    case GUN_SCOPE_DRAW:
        if (gun->model)
            scopeDraw(255, gun, gun->model, 3);
        return 1;
    case GUN_SCOPE_END:
        scopeEnd();
        return 1;
    case GUN_OVERLAY:
        overlayCurrent()->addBlue += 30.0f;
        overlayCurrent()->addRed += 20.0f;
        return 1;
    case GUN_RANGE:
        *out = 5;
        return 1;
    case GUN_ANIM:
        switch (gun->anim) {
        case 21:
            if (gun->unk40) {
                if (&owner->chr->gun[0] == owner)
                    sub_1B8710(3259, owner, 0.2f, 1);
            } else
                sub_1B8710(3259, owner, 0.15f, 1);
            break;
        case 9:
            sub_1B8710(3207, owner, 0.6f, 1);
            break;
        }
        return 1;
    }
    return 0;
}

/* keep a loop running while the trigger is held; start is played when it begins */
void gunLoopSound(HeldGun *owner, int start, int loop, float rate, Prop *prop)
{
    Vec3 pos;
    SoundRequest sound;
    float volume;
    int wasPlaying = prop->sound228 >= 0;

    if (owner->chr)
        sub_1B8530(owner, &pos, 0);
    else {
        pos.x = (prop->centre.x + prop->pos.x);
        pos.y = (prop->centre.y + prop->pos.y);
        pos.z = (prop->centre.z + prop->pos.z);
    }
    if (owner->unkF0 <= dword_4E7944 + 1)
        approachValue(&prop->unk0E0, 1.2f, ((1.0f / dword_4E8CEC) * dword_4E794C * rate) * 4.0f);
    else
        approachValue(&prop->unk0E0, -0.1f, ((1.0f / dword_4E8CEC) * dword_4E794C * rate) * (4.0f / 3.0f));
    sub_468A0(&prop->sound228, &pos, loop, dword_7E71F0 * prop->unk0E0, 50.0f, 1.0f, 0);
    if (prop->sound228 >= 0 && !wasPlaying) {
        volume = dword_7E71F0;
        sub_45390(&sound);
        sound.volume = volume;
        sound.hasPos = 1;
        sound.id = start;
        sound.pos.x = pos.x;
        sound.pos.y = pos.y;
        sound.pos.z = pos.z;
        sub_45820(&sound);
    }
}

int sub_1C7E60(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3171);
        sub_45590(3170);
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.1f, 1);
        break;
    case GUN_LOOP:
        gunLoopSound(owner, 3170, 3171, 1.0f, owner->prop);
        break;
    }
    return 0;
}

int sub_1C7F20(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3250);
        sub_45590(3241);
        sub_45590(3242);
        break;
    case GUN_SOUND:
        return 1;
    case GUN_ANIM:
        switch (gun->anim) {
        case 21:
            sub_1B8710(3259, owner, 0.15f, 1);
            break;
        case 19:
            if (out)
                sub_1B8710(3250, owner, 0.45f, 1);
            break;
        }
        break;
    case GUN_LOOP:
        gunLoopSound(owner, 3241, 3242, 1.0f, owner->prop);
        break;
    }
    return 0;
}

/* motor pitch follows the smoothed spin */
static void motorSound(Gun *gun)
{
    float spin = -1.0f;
    Vec3 pos;

    if (gun->model) {
        sub_1B8530(gun->owner, &pos, 0);
        if (gun->anim >= 4 && gun->anim <= 5)
            spin = 1.0f;
        gun->spinTarget = gun->spinTarget * 0.97f + spin * 0.03f;
        if (gun->spinTarget <= 0.0f)
            gun->spinTarget = 0.0f;
        sub_468A0(&gun->model->sound22C, &pos, 3220, ((float)sqrt(gun->spinTarget) - 0.01f) * dword_7E71F0, 50.0f,
                  gun->spinTarget * gun->spinTarget + 0.6f, 1);
    }
}

#define modelEmitter(model, i) ((i) < (model)->numEmitters ? (model)->emitters[i] : dword_7AD288)

static __inline float randf(void)
{
    float r = (unsigned int)syncRand() * (1.0f / 4294967296.0f);
    return r;
}

int sub_1C8010(int event, Gun *gun, HeldGun *owner, int *out)
{
    void *chr;
    int i;

    switch (event) {
    case GUN_LOAD:
        sub_45590(3251);
        sub_45590(3220);
        texLoad(207);
        break;
    case GUN_SOUND:
        gun->spinTarget = 0.0f;
        break;
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.4f, 1);
        break;
    case GUN_ANIM_TICK:
        if (gun->anim == 6) {
            if (gun->animTime < 0.72f)
                gun->started = 1;
            else if (gun->started) {
                gun->started = 0;
                sub_1B8690(3251, owner, 1);
            }
        }
        motorSound(gun);
        break;
    case GUN_TICK:
        chr = dword_7B0C7C->prop->chr;
        if (owner->heat > 0.0f && !gun->unkAC) {
            for (i = 0; gun->model && dword_4EECC0[i] >= 0; i++) {
                Emitter *emitter = modelEmitter(gun->model, dword_4EECC0[i]);
                if (!emitter->active) {
                    emitterSetRoom(emitter, dword_7B0C7C->controller + 202);
                    emitterSetFlags(emitter, 0x10000, 0);
                    emitterRestart(emitter);
                }
            }
            owner->charge = owner->heat * 1.5f > 1.0f ? 1.0f : owner->heat * 1.5f;
            if ((gun->shotsHeld == 0 && owner->charge > 0.4f) || (gun->shotsHeld == 1 && owner->charge > 0.9f)) {
                WeaponDef *def = &off_4F9BAC[owner->weapon];
                sub_1BA300(chr, owner, gun, def->ammo, 1, def->clipSize);
                gun->shotsHeld++;
            }
        } else {
            for (i = 0; gun->model && dword_4EECC0[i] >= 0; i++)
                emitterDisable(modelEmitter(gun->model, dword_4EECC0[i]));
            owner->charge = 0.0f;
        }
        if (owner->charge > 0.0f)
            gun->shake = gun->shake > randf() * owner->charge
                ? gun->shake : randf() * owner->charge;
        break;
    case GUN_FIRED:
        chr = dword_7B0C7C->prop->chr;
        sub_1BB2F0(dword_7B0C7C, gun, 0);
        sub_FB970(dword_7B0C7C->controller, &gun->unk00, (Vec3 *)((char *)chr + 0xB7C), owner->charge, 1.0f);
        owner->unkF0 = 0;
        return 1;
    }
    return 0;
}

int sub_1C83A0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3164);
        sub_45590(3165);
        break;
    case GUN_EQUIP:
        gun->spinTarget = gun->spin = 1.0f;
        break;
    case GUN_OVERLAY:
        overlayCurrent()->addBlue += 20.0f;
        return 1;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_TICK:
        gun->spin = gun->spin * 0.9f + gun->spinTarget * 0.1f;
        gun->spinTarget = 1.0f;
        if (owner->prop->sound228 >= 0)
            sub_454B0(owner->prop->sound228, gun->spin);
        break;
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.14f, 1);
        break;
    case GUN_LOOP:
        gunLoopSound(owner, 3165, 3164, 3.0f, owner->prop);
        break;
    }
    return 0;
}
