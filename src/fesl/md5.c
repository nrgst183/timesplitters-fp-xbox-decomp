/* MD5, in C (the original's name of the file is not known) */
#include <string.h>
#include "fesl/md5.h"

static const char *g_md5Digits = "0123456789abcdef";            /* 0x54D71C */

#define ROL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))
#define F(x, y, z) ((((y) ^ (z)) & (x)) ^ (z))
#define G(x, y, z) ((((x) ^ (y)) & (z)) ^ (y))
#define H(x, y, z) ((x) ^ (y) ^ (z))
#define I(x, y, z) (((x) | ~(z)) ^ (y))
#define STEP(f, a, b, c, d, k, n, add) \
    a += f(b, c, d) + w[k] + (add); \
    a = ROL(a, n) + (b)

/* takes in a block */
static void sub_3BB9C0(FeslMd5 *md5)
{
    unsigned int w[16];
    unsigned int a, b, c, d;
    const unsigned char *in = md5->block + 64;
    unsigned int i;

    for (i = 16; i > 0;) {
        a = *--in;
        a = (a << 8) + *--in;
        a = (a << 8) + *--in;
        a = (a << 8) + *--in;
        w[--i] = a;
    }
    a = md5->state[0];
    b = md5->state[1];
    c = md5->state[2];
    d = md5->state[3];

    STEP(F, a, b, c, d, 0, 7, 0xD76AA478);
    STEP(F, d, a, b, c, 1, 12, 0xE8C7B756);
    STEP(F, c, d, a, b, 2, 17, 0x242070DB);
    STEP(F, b, c, d, a, 3, 22, 0xC1BDCEEE);
    STEP(F, a, b, c, d, 4, 7, 0xF57C0FAF);
    STEP(F, d, a, b, c, 5, 12, 0x4787C62A);
    STEP(F, c, d, a, b, 6, 17, 0xA8304613);
    STEP(F, b, c, d, a, 7, 22, 0xFD469501);
    STEP(F, a, b, c, d, 8, 7, 0x698098D8);
    STEP(F, d, a, b, c, 9, 12, 0x8B44F7AF);
    STEP(F, c, d, a, b, 10, 17, 0xFFFF5BB1);
    STEP(F, b, c, d, a, 11, 22, 0x895CD7BE);
    STEP(F, a, b, c, d, 12, 7, 0x6B901122);
    STEP(F, d, a, b, c, 13, 12, 0xFD987193);
    STEP(F, c, d, a, b, 14, 17, 0xA679438E);
    STEP(F, b, c, d, a, 15, 22, 0x49B40821);

    STEP(G, a, b, c, d, 1, 5, 0xF61E2562);
    STEP(G, d, a, b, c, 6, 9, 0xC040B340);
    STEP(G, c, d, a, b, 11, 14, 0x265E5A51);
    STEP(G, b, c, d, a, 0, 20, 0xE9B6C7AA);
    STEP(G, a, b, c, d, 5, 5, 0xD62F105D);
    STEP(G, d, a, b, c, 10, 9, 0x02441453);
    STEP(G, c, d, a, b, 15, 14, 0xD8A1E681);
    STEP(G, b, c, d, a, 4, 20, 0xE7D3FBC8);
    STEP(G, a, b, c, d, 9, 5, 0x21E1CDE6);
    STEP(G, d, a, b, c, 14, 9, 0xC33707D6);
    STEP(G, c, d, a, b, 3, 14, 0xF4D50D87);
    STEP(G, b, c, d, a, 8, 20, 0x455A14ED);
    STEP(G, a, b, c, d, 13, 5, 0xA9E3E905);
    STEP(G, d, a, b, c, 2, 9, 0xFCEFA3F8);
    STEP(G, c, d, a, b, 7, 14, 0x676F02D9);
    STEP(G, b, c, d, a, 12, 20, 0x8D2A4C8A);

    STEP(H, a, b, c, d, 5, 4, 0xFFFA3942);
    STEP(H, d, a, b, c, 8, 11, 0x8771F681);
    STEP(H, c, d, a, b, 11, 16, 0x6D9D6122);
    STEP(H, b, c, d, a, 14, 23, 0xFDE5380C);
    STEP(H, a, b, c, d, 1, 4, 0xA4BEEA44);
    STEP(H, d, a, b, c, 4, 11, 0x4BDECFA9);
    STEP(H, c, d, a, b, 7, 16, 0xF6BB4B60);
    STEP(H, b, c, d, a, 10, 23, 0xBEBFBC70);
    STEP(H, a, b, c, d, 13, 4, 0x289B7EC6);
    STEP(H, d, a, b, c, 0, 11, 0xEAA127FA);
    STEP(H, c, d, a, b, 3, 16, 0xD4EF3085);
    STEP(H, b, c, d, a, 6, 23, 0x04881D05);
    STEP(H, a, b, c, d, 9, 4, 0xD9D4D039);
    STEP(H, d, a, b, c, 12, 11, 0xE6DB99E5);
    STEP(H, c, d, a, b, 15, 16, 0x1FA27CF8);
    STEP(H, b, c, d, a, 2, 23, 0xC4AC5665);

    STEP(I, a, b, c, d, 0, 6, 0xF4292244);
    STEP(I, d, a, b, c, 7, 10, 0x432AFF97);
    STEP(I, c, d, a, b, 14, 15, 0xAB9423A7);
    STEP(I, b, c, d, a, 5, 21, 0xFC93A039);
    STEP(I, a, b, c, d, 12, 6, 0x655B59C3);
    STEP(I, d, a, b, c, 3, 10, 0x8F0CCC92);
    STEP(I, c, d, a, b, 10, 15, 0xFFEFF47D);
    STEP(I, b, c, d, a, 1, 21, 0x85845DD1);
    STEP(I, a, b, c, d, 8, 6, 0x6FA87E4F);
    STEP(I, d, a, b, c, 15, 10, 0xFE2CE6E0);
    STEP(I, c, d, a, b, 6, 15, 0xA3014314);
    STEP(I, b, c, d, a, 13, 21, 0x4E0811A1);
    STEP(I, a, b, c, d, 4, 6, 0xF7537E82);
    STEP(I, d, a, b, c, 11, 10, 0xBD3AF235);
    STEP(I, c, d, a, b, 2, 15, 0x2AD7D2BB);
    STEP(I, b, c, d, a, 9, 21, 0xEB86D391);

    md5->state[0] += a;
    md5->state[1] += b;
    md5->state[2] += c;
    md5->state[3] += d;
}

void sub_3BC270(FeslMd5 *md5)
{
    md5->size = 0;
    md5->state[0] = 0x67452301;
    md5->state[1] = 0xEFCDAB89;
    md5->state[2] = 0x98BADCFE;
    md5->state[3] = 0x10325476;
}

void sub_3BC2A0(FeslMd5 *md5, const void *data, int size)
{
    const unsigned char *in = data;
    unsigned int place;

    if (size < 0) {
        for (size = 0; in[size] != 0; size++)
            ;
    }
    place = md5->size & 63;
    for (; size > 0; size--) {
        md5->block[place] = *in;
        place++;
        in++;
        md5->size++;
        if (place == 64) {
            sub_3BB9C0(md5);
            place = 0;
        }
    }
}

void sub_3BC300(FeslMd5 *md5, unsigned char *out, int size)
{
    unsigned int value = 0;
    unsigned char end = 0x80;
    unsigned int place = md5->size & 63;
    unsigned char *to = out;
    int i;

    for (;;) {
        md5->block[place++] = end;
        end = 0;
        if (place == 64) {
            sub_3BB9C0(md5);
            place = 0;
        } else if (place == 56) {
            break;
        }
    }
    md5->block[56] = (unsigned char)(md5->size << 3);
    md5->block[57] = (unsigned char)(md5->size >> 5);
    md5->block[58] = (unsigned char)(md5->size >> 13);
    md5->block[59] = (unsigned char)(md5->size >> 21);
    md5->block[60] = (unsigned char)(md5->size >> 29);
    md5->block[61] = 0;
    md5->block[62] = 0;
    md5->block[63] = 0;
    sub_3BB9C0(md5);

    for (i = 0; i < 16; i++) {
        if ((i & 3) == 0)
            value = md5->state[i >> 2];
        if (size >= 33) {
            *to++ = g_md5Digits[(value >> 4) & 15];
            *to++ = g_md5Digits[value & 15];
        } else if (i < size) {
            *to++ = (unsigned char)value;
        }
        value >>= 8;
    }
    if (size >= 33)
        *to = 0;
}
