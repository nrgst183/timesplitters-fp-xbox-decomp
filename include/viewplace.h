/* Where the view of the map maker's preview and of the title stands. A header of its own, so that the number of declarations in the large ones stays */
#ifndef VIEWPLACE_H
#define VIEWPLACE_H
#include "types.h"

typedef struct ViewPlace {      /* 32 bytes, handed over whole to sub_32D950. That it is one type, and its names, are a guess */
    Vec3  pos;
    Vec3  at;                   /* 0x0C what it looks at */
    float unk18, unk1C;         /* 0x18 for PlayerView.mtx204[12] and [13] */
} ViewPlace;
ASSERT_SIZE(ViewPlace, 32);
extern ViewPlace dword_7B0D00;
#endif
