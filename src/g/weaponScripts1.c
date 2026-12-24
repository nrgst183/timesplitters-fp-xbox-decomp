#include "weapon.h"
#include "actors.h"
#include "maths.h"
#include "sound.h"
#include "weapons.h"

/* per-weapon event handlers, first group */

int sub_1C4CE0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3390);
        sub_45590(3184);
        sub_45590(3394);
        sub_A5E40(1813);
        break;
    case GUN_RANGE:
        *out = 7;
        return 1;
    case GUN_FIRED:
        sub_1B5700(gun, 0);
        return 1;
    case GUN_ANIM:
        if (gun->anim == 1) {
            sub_1B8690(3184, owner, 1);
            return 0;
        }
        if (gun->anim == 19 || gun->anim == 9) {
            sub_1B5700(gun, 1);
            return 1;
        }
        break;
    case GUN_SOUND:
        return 1;
    }
    return 0;
}

int sub_1C4DC0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_ANIM:
        switch (gun->anim) {
        case 21:
            if (gun->unk40)
                sub_1B8710(3259, owner, 0.45f, 1);
            else
                sub_1B8710(3259, owner, 0.225f, 1);
            break;
        case 9:
            sub_1B8710(3217, owner, 0.28f, 1);
            break;
        }
        break;
    case GUN_LOAD:
        sub_45590(3217);
        break;
    }
    return 0;
}

int sub_1C4E50(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3191);
        sub_45590(3190);
        sub_45590(3192);
        sub_45590(3193);
        texLoad(207);
        break;
    case GUN_ANIM:
        switch (gun->anim) {
        case 36:
            sub_1B8710(3193, owner, 0.43f, 1);
            break;
        case 21:
            sub_1B8690(3259, owner, 1);
            break;
        case 9:
            sub_1B8690(3192, owner, 1);
            break;
        }
        break;
    case GUN_FIRED:
        sub_1B8710(3190, owner, 0.57f, 1);
        return 1;
    case GUN_RANGE:
        *out = 6;
        return 1;
    }
    return 0;
}

int sub_1C4F60(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.43f, 1);
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_LOAD:
        texLoadGroup(0x40000);
        break;
    }
    return 0;
}

/* a gun whose last rounds are visible */
int sub_1C4FC0(int event, Gun *gun, HeldGun *owner, int *out)
{
    WeaponDef *def;

    switch (event) {
    case GUN_LOAD:
        sub_45590(3175);
        sub_45590(3208);
        sub_45590(3209);
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_SOUND:
        *out = 3208;
        break;
    case GUN_ANIM:
        switch (gun->anim) {
        case 25:
        case 26:
            sub_1B8710(3209, owner, 0.35f, 1);
            break;
        case 21:
            sub_1B8710(3259, owner, 0.2f, 1);
            break;
        }
        break;
    case GUN_TRIGGER:
        if (gun->mode == 1) {
            if (owner->ammo[off_4F9BAC[owner->weapon].ammo] > 0) {
                sub_1B5680(gun, 12);
                sub_1B9E90(gun, 28);
            }
            return 2;
        }
        break;
    case GUN_FIRED:
        def = &off_4F9BAC[owner->weapon];
        if (owner->ammo[def->ammo] == 0)
            sub_1B56E0(gun, 7, 0);
        if (owner->ammo[def->ammo] <= 1)
            sub_1B56E0(gun, 8, 0);
        sub_1B8690(3175, owner, 1);
        return 1;
    case GUN_ANIM_TICK:
        if (gun->anim == 9 && gun->animTime > 1.2f && gun->animTime > 1.2f) {
            sub_1B56E0(gun, 7, 1);
            sub_1B56E0(gun, 8, 1);
        }
        break;
    case GUN_ANIM_END:
        if (gun->anim == 1 && owner->ammo[off_4F9BAC[owner->weapon].ammo] <= 1)
            sub_1B56E0(gun, 7, 0);
        break;
    }
    return 0;
}

int sub_1C51E0(int event, Gun *gun, HeldGun *owner, int *out)
{
    if (event == GUN_LOAD) {
        sub_45590(3423);
        texLoadGroup(0x40000);
        texLoad(202);
    }
    return 0;
}

int sub_1C5260(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_RANGE:
        *out = 7;
        return 1;
    case GUN_SOUND:
        *out = 3340;
        break;
    case GUN_LOAD:
        sub_45590(3340);
        sub_45590(3341);
        sub_A5E40(1868);
        break;
    }
    return 0;
}

int sub_1C5DB0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_ANIM:
        if (gun->anim >= 21 && gun->anim <= 22)
            sub_1B8690(3259, owner, 1);
        break;
    case GUN_EQUIP:
        if (gun->model)
            gun->model->flags &= ~1;
    case GUN_SOUND:
        return 1;
    }
    return 0;
}

int sub_1C60B0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_ANIM:
        switch (gun->anim) {
        case 21:
            sub_1B8710(3259, owner, 0.25f, 1);
            break;
        case 9:
            sub_1B8690(3254, owner, 1);
            break;
        }
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_LOAD:
        sub_45590(3254);
        sub_45590(1584);
        sub_45590(1585);
        sub_A5E40(1875);
        sub_45590(3257);
        break;
    }
    return 0;
}

int sub_1C6160(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_STOP:
        sub_46570(&owner->sound, 1.0f, 0.2f, 0);
        break;
    case GUN_ANIM:
        switch (gun->anim) {
        case 21:
            sub_1B8710(3259, owner, 0.12f, 1);
            break;
        case 9:
            sub_1B8710(3253, owner, 2.95f, 1);
            break;
        }
        break;
    case GUN_LOAD:
        sub_45590(3253);
        break;
    }
    return 0;
}

int sub_1C61F0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.52f, 1);
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_LOAD:
        sub_A5E40(1876);
        sub_45590(3257);
        break;
    }
    return 0;
}

int sub_1C6260(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_DELAY:
        *(float *)out = 0.2f;
        return 1;
    case GUN_LOAD:
        sub_45590(3393);
        sub_45590(3394);
        break;
    case GUN_RANGE:
        *out = 7;
        return 1;
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.475f, 1);
        break;
    }
    return 0;
}

int sub_1C6310(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_DELAY:
        *(float *)out = 0.2f;
        return 1;
    case GUN_LOAD:
        sub_45590(3391);
        sub_45590(3392);
        sub_45590(3394);
        break;
    case GUN_RANGE:
        *out = 7;
        return 1;
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.475f, 1);
        break;
    }
    return 0;
}

int sub_1C63D0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_DELAY:
        *(float *)out = 0.2f;
        return 1;
    case GUN_LOAD:
        sub_45590(3394);
        sub_45590(3395);
        break;
    case GUN_RANGE:
        *out = 7;
        return 1;
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8710(3259, owner, 0.475f, 1);
        break;
    case GUN_TRIGGER:
        if (gun->weapon == 27)
            return sub_1B6A00(dword_7B0C7C->prop->chr) ? 0 : 2;
        break;
    }
    return 0;
}

int sub_1C64B0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_ANIM:
        switch (gun->anim) {
        case 21:
            sub_1B8690(3259, owner, 1);
            break;
        case 9:
            sub_1B8710(3238, owner, 0.45f, 1);
            break;
        }
        break;
    case GUN_LOAD:
        sub_45590(3238);
        texLoad(207);
        break;
    }
    return 0;
}

int sub_1C66E0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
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
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_LOAD:
        sub_45590(3201);
        sub_45590(3204);
        texLoad(208);
        texLoad(268);
        break;
    }
    return 0;
}

int sub_1C6780(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_ANIM:
        if (gun->anim == 21)
            sub_1B8690((syncRand() & 1) + 3236, owner, 1);
        break;
    case GUN_SOUND:
        *out = 3235;
        break;
    case GUN_LOAD:
        sub_45590(3235);
        sub_45590(3416);
        sub_45590(3417);
        sub_45590(3418);
        break;
    }
    return 0;
}

int sub_1C68E0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3195);
        break;
    case GUN_STOP:
        sub_46570(&owner->sound, 1.0f, 0.2f, 0);
        break;
    case GUN_ANIM:
        if (gun->anim == 21) {
            if (gun->unk40)
                sub_1B8710(3259, owner, 0.4f, 1);
            else
                sub_1B8710(3259, owner, 0.1f, 1);
        }
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_EQUIP:
        return 1;
    }
    return 0;
}

int sub_1C69C0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_STOP:
        sub_46570(&owner->sound, 1.0f, 0.2f, 0);
        break;
    case GUN_RANGE:
        *out = 6;
        return 1;
    case GUN_LOAD:
        sub_45590(3255);
        texLoad(205);
        break;
    case GUN_ANIM:
        switch (gun->anim) {
        case 21:
            sub_1B8710(3259, owner, 0.23f, 1);
            break;
        case 12:
            sub_1B8710(3255, owner, 0.3f, 1);
            break;
        }
        break;
    }
    return 0;
}

/* parts 5 and 6 are shown in firing mode 1; animations 25 and 26 change the mode (0x1BD600) */
int sub_1C6C00(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3198);
        sub_45590(3199);
        sub_45590(3197);
        sub_45590(3196);
        sub_45590(3200);
        texLoad(268);
        break;
    case GUN_EQUIP:
        sub_1B56E0(gun, 7, 0);
        sub_1B56E0(gun, 5, gun->mode);
        sub_1B56E0(gun, 6, gun->mode);
        if (owner && owner->prop)
            owner->prop->obj->shownParts = gun->mode ? 2 : 0;
        return 1;
    case GUN_ANIM:
        switch (gun->anim) {
        case 25:
            sub_1B8690(3198, owner, 1);
            break;
        case 26:
            sub_1B8690(3199, owner, 1);
            break;
        case 12:
            sub_1B8690(3200, owner, 1);
            break;
        case 21:
            sub_1B8710(3259, owner, 0.17f, 1);
            break;
        case 19:
            sub_1B8690(3196, owner, 0);
            break;
        }
        if (gun->anim == 11 && gun->mode == 1) {
            sub_1B5750(gun, 7, 1);
            return 1;
        }
        if (gun->anim == 25) {
            sub_1B5750(gun, 5, 1);
            sub_1B5750(gun, 6, 1);
            if (owner && owner->prop)
                owner->prop->obj->shownParts = 2;
            return 1;
        }
        break;
    case GUN_ANIM_END:
        if (gun->anim == 11) {
            sub_1B5750(gun, 7, 0);
            return 1;
        }
        if (gun->anim == 26) {
            sub_1B5750(gun, 5, 0);
            sub_1B5750(gun, 6, 0);
            if (owner && owner->prop)
                owner->prop->obj->shownParts = 0;
            return 1;
        }
        break;
    case GUN_SOUND:
        return 1;
    }
    return 0;
}

int sub_1C6E40(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_ANIM:
        switch (gun->anim) {
        case 35:
            sub_1B8710(3240, owner, 5.0f / 13.0f, 1);
            break;
        case 21:
            sub_1B8710(3259, owner, 0.25f, 1);
            break;
        case 1:
            sub_1B8710(3239, owner, 5.0f / 7.0f, 1);
            break;
        }
        break;
    case GUN_LOAD:
        sub_45590(3239);
        sub_45590(3240);
        break;
    }
    return 0;
}

int sub_1C6EE0(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3216);
        sub_45590(3205);
        sub_45590(3206);
        break;
    case GUN_EQUIP:
        sub_1B56E0(gun, 3, 0);
        sub_1B56E0(gun, 2, gun->mode);
        if (owner && owner->prop)
            owner->prop->obj->shownParts = gun->mode ? 2 : 0;
        return 1;
    case GUN_SOUND:
        return gun->unk40 == 0;
    case GUN_ANIM:
        switch (gun->anim) {
        case 21:
            if (gun->unk40)
                sub_1B8710(3259, owner, 0.41f, 1);
            else
                sub_1B8710(3259, owner, 0.27f, 1);
            return 0;
        case 26:
            sub_1B8690(3216, owner, 1);
            break;
        case 11:
            if (gun->mode == 1) {
                sub_1B5750(gun, 3, 1);
                return 1;
            }
            break;
        case 25:
            sub_1B8690(3216, owner, 1);
            sub_1B5750(gun, 2, 1);
            if (owner && owner->prop)
                owner->prop->obj->shownParts = 2;
            return 1;
        case 19:
            if (out && !gun->unk40)
                sub_1B8690(3205, owner, 0);
            break;
        case 12:
            sub_1B8690(3206, owner, 1);
            break;
        }
        break;
    case GUN_ANIM_END:
        if (gun->anim == 11) {
            sub_1B5750(gun, 3, 0);
            return 1;
        }
        if (gun->anim == 26) {
            sub_1B56E0(gun, 2, 0);
            if (owner && owner->prop)
                owner->prop->obj->shownParts = 0;
            return 1;
        }
        break;
    }
    return 0;
}

static void showClip(Gun *gun, int shown)
{
    sub_1B56E0(gun, 7, shown);
    sub_1B56E0(gun, 8, shown);
    sub_1B56E0(gun, 9, shown);
}

int sub_1C7160(int event, Gun *gun, HeldGun *owner, int *out)
{
    switch (event) {
    case GUN_LOAD:
        sub_45590(3215);
        sub_45590(3203);
        sub_A5E40(1859);
        texLoad(202);
        break;
    case GUN_EQUIP:
        showClip(gun, gun->mode);
        return 1;
    case GUN_ANIM:
        switch (gun->anim) {
        case 25:
        case 26:
            sub_1B8690(3215, owner, 1);
            break;
        case 12:
            sub_1B8690(3203, owner, 1);
            break;
        case 21:
            sub_1B8710(3259, owner, 0.2f, 1);
            break;
        }
        return 1;
    case GUN_ANIM_TICK:
        if (gun->anim == 25 && gun->animTime > 0.05f)
            showClip(gun, 1);
        else if ((gun->anim == 26 && gun->animTime > 1.2f) || (gun->anim == 7 && gun->animTime > 0.05f))
            showClip(gun, 0);
        break;
    case GUN_ANIM_END:
        if (gun->anim == 7 || gun->anim == 26)
            sub_1B9B80(gun, 0, 0);
        break;
    case GUN_STOP:
        sub_46570(&owner->sound, 1.0f, 0.2f, 0);
        break;
    }
    return 0;
}
