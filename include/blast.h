#ifndef BLAST_H
#define BLAST_H
/* what explosions and their pieces need: settings of the particles being defined and of the last emitter, sparks, pushes */
#include "types.h"
#include "actors.h"
#include "effects.h"

/* fields of the ParticleDef or EmitterDef being defined, src/d/particle_def.c */
void sub_111480(float a, float b, float c);
void sub_111560(float a);
void sub_111580(float a, float b);
void sub_1115A0(float a, float b);
void sub_1118A0(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d);
void sub_111980(int a);
/* of the last emitter, src/d/emitter.c */
void sub_10E660(float a);
void sub_10E9D0(Vec3 *offset);
void sub_10EB30(float a);

/* the kinds of FxFlash, 28 bytes */
typedef struct FlashKind {
    int   shown;                /* 0x00 0: an explosion makes none of it, sub_EDD40 */
    unsigned int colour;        /* 0x04 */
    float size;                 /* 0x08 */
    float unk0C;
    float seconds;              /* 0x10 */
    float unk14[2];
} FlashKind;
ASSERT_SIZE(FlashKind, 28);
extern FlashKind unk_4E0FA0[19];                            /* by BlastType.fx, up to 18 */
Fx  *sub_FF8A0(Fx **handle, int kind, Vec3 *pos);
void sub_668A0(float seconds);
void sub_16C980(int body, Vec3 *pos, Vec3 *v);
void sub_E9380(Vec3 *pos, Vec3 *end, float square, struct Projectile *p);       /* a noise */
void casingsReset(void);
void sub_E0080(void);                                       /* src/d/projmove.cpp */
void sub_DFFA0(int index, float size, Vec3 *pos, Vec3 *rot, unsigned int owner, int unused);    /* a burst, src/c/burst.c */
void sub_FAC70(int player, Vec3 *pos, Vec3 *dir, float a, float seconds);
extern ParticleDef unk_7B0A80;

/* src/g/scripts1F8.c: the drops of a splash, one tick; does not read its prop */
void sub_1FD950(Prop *unused);
void sub_BB850(int *step, struct Damage *blast, float age); /* src/c/damage.c: one step of an explosion */
#endif
