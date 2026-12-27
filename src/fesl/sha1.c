/* SHA-1, in C (the original's name of the file is not known) */
#include <string.h>
#include "fesl/md5.h"

#define ROL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

/* the first size bytes of the result */
static void sub_3C6900(const FeslSha1 *sha, unsigned char *out, unsigned int size)
{
    unsigned int i;

    if (size > 20)
        size = 20;
    for (i = 0; i != size; i++)
        out[i] = (unsigned char)(sha->state[i / 4] >> ((3 - i % 4) * 8));
}

/* takes in a block. NONMATCHING: 467 bytes for 475: the same steps, other registers and places on the stack: the first value lies in the frame, the counter in a register */
static void sub_3C6950(FeslSha1 *sha, const unsigned char *block)
{
    unsigned int w[80];
    unsigned int a, b, c, d, e, t;
    int i;

    for (i = 0; i != 16; i++) {
        w[i] = (((((block[i * 4] << 8) | block[i * 4 + 1]) << 8) | block[i * 4 + 2]) << 8) | block[i * 4 + 3];
    }
    for (; i != 80; i++) {
        t = w[i - 3] ^ w[i - 8] ^ w[i - 16] ^ w[i - 14];
        w[i] = ROL(t, 1);
    }
    a = sha->state[0];
    b = sha->state[1];
    c = sha->state[2];
    d = sha->state[3];
    e = sha->state[4];
    for (i = 0; i != 20; i++) {
        t = ROL(a, 5) + ((b & c) | (~b & d)) + w[i] + e + 0x5A827999;
        e = d;
        d = c;
        c = ROL(b, 30);
        b = a;
        a = t;
    }
    for (; i != 40; i++) {
        t = ROL(a, 5) + (b ^ c ^ d) + w[i] + e + 0x6ED9EBA1;
        e = d;
        d = c;
        c = ROL(b, 30);
        b = a;
        a = t;
    }
    for (; i != 60; i++) {
        t = ROL(a, 5) + ((b & c) | (d & (b | c))) + w[i] + e + 0x8F1BBCDC;
        e = d;
        d = c;
        c = ROL(b, 30);
        b = a;
        a = t;
    }
    for (; i != 80; i++) {
        t = ROL(a, 5) + (b ^ c ^ d) + w[i] + e + 0xCA62C1D6;
        e = d;
        d = c;
        c = ROL(b, 30);
        b = a;
        a = t;
    }
    sha->state[0] += a;
    sha->state[1] += b;
    sha->state[2] += c;
    sha->state[3] += d;
    sha->state[4] += e;
}

void sub_3C6B30(FeslSha1 *sha)
{
    sha->size = 0;
    sha->rest = 0;
    sha->state[0] = 0x67452301;
    sha->state[1] = 0xEFCDAB89;
    sha->state[2] = 0x98BADCFE;
    sha->state[3] = 0x10325476;
    sha->state[4] = 0xC3D2E1F0;
}

void sub_3C6B70(FeslSha1 *sha, const unsigned char *data, unsigned int size)
{
    unsigned int room, part;

    if (sha->rest != 0) {
        room = 64 - sha->rest;
        part = room;
        if (part > size)
            part = size;
        memcpy(sha->block + sha->rest, data, part);
        data += part;
        size -= part;
        if (part == room) {
            sub_3C6950(sha, sha->block);
            sha->size += 64;
            sha->rest = 0;
        } else {
            sha->rest += part;
        }
    }
    while (size >= 64) {
        sub_3C6950(sha, data);
        sha->size += 64;
        size -= 64;
        data += 64;
    }
    if (size != 0) {
        memcpy(sha->block + sha->rest, data, size);
        sha->rest += size;
    }
}

void sub_3C6C30(FeslSha1 *sha, void *out, unsigned int size)
{
    unsigned char end = 0x80;
    unsigned int i;

    sha->size += sha->rest;
    if (64 - sha->rest < 9) {
        sha->block[sha->rest] = end;
        for (i = sha->rest + 1; i < 64; i++)
            sha->block[i] = 0;
        sub_3C6950(sha, sha->block);
        end = 0;
        sha->rest = 0;
    }
    sha->block[sha->rest] = end;
    for (i = sha->rest + 1; i < 56; i++)
        sha->block[i] = 0;
    sha->block[56] = 0;
    sha->block[57] = 0;
    sha->block[58] = 0;
    sha->block[59] = (unsigned char)(sha->size >> 29);
    sha->block[60] = (unsigned char)(sha->size >> 21);
    sha->block[61] = (unsigned char)(sha->size >> 13);
    sha->block[62] = (unsigned char)(sha->size >> 5);
    sha->block[63] = (unsigned char)(sha->size << 3);
    sub_3C6950(sha, sha->block);
    sub_3C6900(sha, out, size);
}
