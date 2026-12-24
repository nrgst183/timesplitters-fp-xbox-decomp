#ifndef G_WEAPON_H
#define G_WEAPON_H
/* First-person guns and their per-weapon event handlers. Only the fields used in this folder. */
#include "weapons.h"
#include "effects.h"
#include "texture.h"



int   sub_1B8690(int sound, HeldGun *, int);
int   sub_1B8710(int sound, HeldGun *, float delay, int);
int   sub_1B87B0(int sound, HeldGun *, float delay, float volume, int);
void  sub_1B56E0(Gun *, int part, int shown);
void  sub_1B5700(Gun *, int shown);
void  sub_1B5750(Gun *, int part, int shown);
void  sub_1B5680(Gun *, int state);
void  sub_1B9E90(Gun *, int anim);
int   sub_1B6A00(void *);

/* events sent to a handler */
enum {
    GUN_LOAD = 0, GUN_TICK = 1, GUN_EQUIP = 3, GUN_SOUND = 4, GUN_FIRED = 7, GUN_OVERLAY = 9,
    GUN_TRIGGER = 10, GUN_DELAY = 11, GUN_SCOPE_DRAW = 13, GUN_SCOPE_END = 14, GUN_RANGE = 16,
    GUN_ANIM = 17, GUN_ANIM_END = 18, GUN_ANIM_TICK = 19, GUN_FIRE_TICK = 20, GUN_LOOP = 21,
    GUN_HIT = 22, GUN_STOP = 23
};
#endif
