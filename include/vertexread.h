#ifndef VERTEXREAD_H
#define VERTEXREAD_H

/* a function whose body stands in a header, because the original shows that a caller in another file knows it: 0x115070 (d/tracked.c) hands its corners over 0x114290 and
   0x1134D0 to sub_12D80 and keeps obj->model over the stores into them (0x115182 to 0x11518C, 0x115273 to 0x11527D); with a body it cannot see it loads the model again for
   each corner. b/geometry.c and b/capsule.c know it too: 0x4AE00 and 0x4C560 call it at one place (0x4B10D, 0x4C895) and hold its body written in at others (0x4AE92; 0x4C595, 0x4D0E2), as 0x1134D0 does (0x11353B, 0x11384F).
   Floats are copied as floats: with whole numbers 0x1134D0, 0x49E60, 0x4A9D0 and 0x4AE00 lose their bytes. a/math.c, d/tracked.c, b/geometry.c and b/capsule.c send out a copy and the linker keeps one (config/shared.csv,
   owner a/math.c); h/screenText.c calls it by its prototype in model.h. The name of the header is a guess */

/* position `index` of a list, packed as shorts or not */
extern __inline void sub_12D80(float *out, void *in, float *origin, int packed, int index)
{
    if (packed) {
        short (*v)[4] = in;
        out[0] = v[index][0] * (1.0f / 1024) + origin[0];
        out[1] = v[index][1] * (1.0f / 1024) + origin[1];
        out[2] = v[index][2] * (1.0f / 1024) + origin[2];
    } else {
        float (*v)[4] = in;
        out[0] = v[index][0];
        out[1] = v[index][1];
        out[2] = v[index][2];
    }
}

#endif
