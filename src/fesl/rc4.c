/* RC4, in C (the original's name of the file is not known) */
#include "fesl/md5.h"

void sub_3C6730(FeslRc4 *rc4, const unsigned char *key, int keySize, int rounds)
{
    unsigned int i;
    unsigned char y, c;

    if (rounds < 1)
        rounds = 1;
    rc4->x = 0;
    rc4->y = 0;
    y = 0;
    for (i = 0; i < 256; i++)
        rc4->table[i] = (unsigned char)i;
    if (keySize > 0) {
        for (; rounds > 0; rounds--) {
            for (i = 0; i < 256; i++) {
                c = rc4->table[i];
                y += key[i % keySize] + c;
                rc4->table[i] = rc4->table[y];
                rc4->table[y] = c;
            }
        }
    }
}

void sub_3C6890(FeslRc4 *rc4, unsigned char *data, int size)
{
    unsigned char x = rc4->x;
    unsigned char y = rc4->y;
    unsigned char c, d;

    for (; size > 0; size--) {
        x++;
        c = rc4->table[x];
        y += c;
        d = rc4->table[y];
        rc4->table[x] = d;
        rc4->table[y] = c;
        *data++ ^= rc4->table[(c + d) & 255];
    }
    rc4->x = x;
    rc4->y = y;
}
