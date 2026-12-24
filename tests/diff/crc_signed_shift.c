/* EXPECT: DIFFERENT crc32 -- signed instead of unsigned shift */
extern int g_crcTable[256];
int crc32(unsigned char *data, int len)
{
    int crc = -1;
    while (len) { crc = g_crcTable[(*data ^ crc) & 0xFF] ^ (crc >> 8); data++; len--; }
    return ~crc;
}
