/* Particle system: helpers. The records are in effects.h. */
#ifndef PARTICLE_H
#define PARTICLE_H
#include "types.h"
#include "effects.h"


/* bytes of a colour, alpha lowest */
#define RED(c)   (((unsigned int)(c) >> 24) & 0xFF)
#define GREEN(c) (((unsigned int)(c) >> 16) & 0xFF)
#define BLUE(c)  (((unsigned int)(c) >> 8) & 0xFF)

int sub_10C550(Emitter *e, Particle *p);                    /* colour of a particle at its age */
float sub_10C390(float t, float *keys, int count);
#define EMITTER_DEF(e) ((e)->def)
#define EMITTER_PARTICLE(e) ((EmitterDef *)EMITTER_DEF(e)->id)

#endif
