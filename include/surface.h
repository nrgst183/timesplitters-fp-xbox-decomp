#ifndef SURFACE_H
#define SURFACE_H
/* how a kind of material behaves in the physics, 24 bytes, 26 at 0x51C160 */
typedef struct Surface {
    float friction;             /* 0x00 */
    float rolling;              /* 0x04 how much a ball is slowed */
    float turning;              /* 0x08 slows the turning */
    float bounce;               /* 0x0C */
    float density;              /* 0x10 */
    float push;                 /* 0x14 factor for the push of a hit, sub_1683C0 */
} Surface;
Surface *sub_2561B0(unsigned char kind);        /* 0 for a number above 25 */
#endif
