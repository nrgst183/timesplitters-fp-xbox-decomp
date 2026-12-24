/* The light of a room: src/d/room_light.c, used by src/f/objDraw.c. */
#ifndef ROOM_LIGHT_H
#define ROOM_LIGHT_H
#include "types.h"

typedef struct RoomLight {      /* 40 bytes */
    int   type;             /* 00 copied from RoomInfo */
    int   unk04;
    float unk08, unk0C;
    int   unk10;            /* 10 a colour, the plain light of the effects 29 and 38: src/f/objDraw.c */
    int   unk14, unk18;
    int   colour;           /* 1C */
    int   unk20, unk24;
} RoomLight;
ASSERT_SIZE(RoomLight, 40);

RoomLight *roomLightGet(int room);

#endif
