/* EXPECT: SAME crc32 -- another way to write it: different bytes, same behaviour. INTS: 0:64 */
extern unsigned int g_crcTable[256];
unsigned int crc32(unsigned char *data, int len)
{
    unsigned int crc = 0; int i;
    for (i = 0; i != len; i++) crc = ~(g_crcTable[(data[i] ^ ~crc) & 0xFF] ^ (~crc >> 8));
    return crc;
}
