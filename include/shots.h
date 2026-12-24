#ifndef SHOTS_H
#define SHOTS_H
#include "actors.h"
#include "weapons.h"
/* projectiles for other areas, src/d/projmove.cpp */
struct Projectile;
void sub_E1200(Recoil *recoil, float speed);
void sub_E12D0(Recoil *recoil, float a, float b, Vec3 *out);
void sub_F3950(struct Projectile *p, Prop *who);
void sub_F4830(int type);
void sub_F4920(Vec3 *pos, float radius, Prop *who);

void sub_F7070(int player, int flags, int kind, HeldGun *held, Gun *gun, WeaponDef *def, WeaponMode *mode, Chr *chr);
#endif
