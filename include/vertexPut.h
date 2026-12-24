/* one corner into the push buffer, part by part: the place, the colour (bytes in the order of the chip) and the place on the picture. Used by the strips of the effects round
   the characters (chrfx.c, misc12.c), of a movement (anim.c), the overlays in the world (screenText.c), the lamp that swings (scripts20B.c), other effects (fx.c), flames (pools.c) and the band round a core (scripts200.c) */
#ifndef VERTEXPUT_H
#define VERTEXPUT_H

#include "draw.h"

static __inline void putPos(float x, float y, float z)
{
    *g_vtxOut = x; g_vtxOut++;
    *g_vtxOut = y; g_vtxOut++;
    *g_vtxOut = z; g_vtxOut++;
}

static __inline void putVec(Vec3 *v)
{
    *g_vtxOut = v->x; g_vtxOut++;
    *g_vtxOut = v->y; g_vtxOut++;
    *g_vtxOut = v->z; g_vtxOut++;
}

static __inline void putColour(int colour)
{
    *(int *)g_vtxOut = colour; g_vtxOut++;
}

static __inline void putUV(float u, float v)
{
    *g_vtxOut = u; g_vtxOut++;
    *g_vtxOut = v; g_vtxOut++;
}

#endif
