#ifndef VECCROSS_H
#define VECCROSS_H

/* the cross product a x b of two vectors as a function; CROSS of maths.h is the same as a macro. Used by corpse.c, tracked.c, physbody.cpp and scripts1F8.c.
   That it was one function for these files, and the name, are guesses */
static __inline void vecCross(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = (a->y * b->z) - (a->z * b->y);
    out->y = (a->z * b->x) - (a->x * b->z);
    out->z = (a->x * b->y) - (a->y * b->x);
}

#endif
