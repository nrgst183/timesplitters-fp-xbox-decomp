#ifndef RINGS_H
#define RINGS_H
/* a cloud of 576 points that goes from one shape to the next: the ball of h/screenSaver.c. Names are guesses */
#include "types.h"

typedef struct Rings {
    struct { Vec3 speed, pos; } points[576];    /* 0x0000 */
    Vec3  shapes[6][576];       /* 0x3600 ball, ring, landscape(?) of 0x2BB020, line, ring of 12, two rings */
    int   shape;                /* 0xD800 the one it shows */
    int   unkD804;              /* 0xD804 50 */
    float unkD808;              /* 0xD808 */
    float radius;               /* 0xD80C of the two rings */
    float size;                 /* 0xD810 */
    float unkD814;              /* 0xD814 */
} Rings;
ASSERT_SIZE(Rings, 0xD818);

extern Rings *dword_78AEF0;
#endif
