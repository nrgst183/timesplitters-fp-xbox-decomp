#ifndef ROOMINFO_H
#define ROOMINFO_H
#include "editor.h"
/* the light of a room as its level or the tiles of an edited map give it; src/d/room_light.c, src/h/mapScript.c */
typedef struct RoomInfo {       /* 28 bytes, array dword_7AC87C */
    int   type;                 /* 0x00 0-3 */
    float unk04, unk08;
    int   unk0C, unk10;
    union { unsigned int unk14; unsigned char bytes14[4]; };    /* 0x14 colour, red in the highest byte */
    union { int unk18; unsigned char bytes18[4]; };     /* 0x18 the second colour, mixed with the first: sub_116130 */
} RoomInfo;
void sub_338BC0(TileLight *light, RoomInfo *out);
void sub_338D80(void);
void sub_115BF0(TileLight *light, int room);
#endif
