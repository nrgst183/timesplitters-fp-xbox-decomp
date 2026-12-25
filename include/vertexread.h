#ifndef VERTEXREAD_H
#define VERTEXREAD_H

/* a function whose body stands in a header, because the original shows that a caller in another file knows it: 0x115070 (d/tracked.c) hands its corners over 0x114290 and
   0x1134D0 to sub_12D80 and keeps obj->model over the stores into them (0x115182 to 0x11518C, 0x115273 to 0x11527D); with a body it cannot see it loads the model again for
   each corner. a/math.c and d/tracked.c send out a copy and the linker keeps one (config/shared.csv, owner a/math.c); b/geometry.c and h/screenText.c call it by its prototype in model.h. The name of the header is a guess */

/* position `index` of a list, packed as shorts or not */
extern __inline void sub_12D80(float *out, void *in, float *origin, int packed, int index)
{
    if (packed) {
        short *v = (short *)((char *)in + index * 8);
        out[0] = v[0] * (1.0f / 1024) + origin[0];
        out[1] = v[1] * (1.0f / 1024) + origin[1];
        out[2] = v[2] * (1.0f / 1024) + origin[2];
    } else {
        int (*v)[4] = in;
        ((int *)out)[0] = v[index][0];
        ((int *)out)[1] = v[index][1];
        ((int *)out)[2] = v[index][2];
    }
}

#endif
