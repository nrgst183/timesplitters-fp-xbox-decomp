#include <string.h>
#include "pak.h"
#include "system.h"

extern unsigned int g_crcTable[256];

unsigned int crc32(unsigned char *data, int len)
{
    unsigned int crc = 0xFFFFFFFF;
    while (len) {
        crc = g_crcTable[(*data ^ crc) & 0xFF] ^ (crc >> 8);
        data++;
        len--;
    }
    return ~crc;
}

unsigned int crc32String(char *str)
{
    return crc32((unsigned char *)str, strlen(str));
}

int crc32Check(unsigned char *data, int len, unsigned int expected)
{
    return crc32(data, len) == expected;
}
