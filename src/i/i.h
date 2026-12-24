#ifndef I_H
#define I_H
/* What the level scripts and the objective code of this folder share. */
#include "actors.h"
#include "level.h"

typedef int (*PropFunc)();


typedef struct LoopSound { float volume; int handle; } LoopSound;       /* for sub_46F40 */
void sub_46F40(int sound, LoopSound *state, int *rooms, float elsewhere);
#endif
