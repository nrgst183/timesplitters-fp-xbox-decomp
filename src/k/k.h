/* shared declarations for area k */
#ifndef K_H
#define K_H

#pragma warning(disable: 4244)     /* float to int */

#include "actors.h"
#include "texture.h"


#define TEX_WIDTH(t)  (g_texTable->info[t].width)
#define TEX_HEIGHT(t) (g_texTable->info[t].height)
#define RGBA(r, g, b, a) (((r) << 24) | ((g) << 16) | ((b) << 8) | ((a) & 0xFF))



#endif
