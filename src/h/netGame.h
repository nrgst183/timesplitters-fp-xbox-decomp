#ifndef NETGAME_H
#define NETGAME_H
/* game side records and helpers used by the match messages (networkGame.c) */
#include "net.h"
#include "weapons.h"
#include "texture.h"


/* floats lose their low mantissa byte on the wire */
typedef struct NetFloat { char bytes[3]; } NetFloat;

void netSendToAll(NetClient *except, int type, void *data, int size, int reliable);

static unsigned char readByte(unsigned char **p)
{
    return *(*p)++;
}

static unsigned short readShort(unsigned char **p)
{
    unsigned short value = *(unsigned short *)*p;

    *p += 2;
    return value;
}

static int readInt(unsigned char **p)
{
    int value = *(int *)*p;

    *p += 4;
    return value;
}

/* reads a 24 bit float. The copy at 0x13000 serves the callers where it is not inlined: not static, 0x35B190 shows it. It stands among the functions of
   src/a/game1.c, so in the original that file, too, sees this definition */
__inline float readFloat24(unsigned char **p)
{
    float value = 0.0f;

    *(NetFloat *)((char *)&value + 1) = *(NetFloat *)*p;
    *p += 3;
    return value;
}

static void writeFloat(unsigned char **p, float value)
{
    *(NetFloat *)*p = *(NetFloat *)((char *)&value + 1);
    *p += 3;
}
#endif
