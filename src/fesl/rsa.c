/* RSA with numbers of 16-bit words, the highest first, in C (the original's name of the file is not known) */
#include "fesl/secure.h"

/* out = a + b; the carry */
static int sub_3C6D00(unsigned short *out, int count, const unsigned short *a, const unsigned short *b)
{
    unsigned int sum;

    a += count;
    b += count;
    out += count;
    for (sum = 0; count > 0; count--) {
        sum += *--a + *--b;
        *--out = (unsigned short)sum;
        sum >>= 16;
    }
    return sum;
}

/* out = a - b; 1 when b was the larger */
static int sub_3C6D50(unsigned short *out, int count, const unsigned short *a, const unsigned short *b)
{
    unsigned int rest;

    a += count;
    b += count;
    out += count;
    for (rest = 0; count > 0; count--) {
        rest = *--a - *--b - rest;
        *--out = (unsigned short)rest;
        rest = (rest >> 16) & 1;
    }
    return rest;
}

/* out = a * b modulo modulus */
static void sub_3C6DA0(unsigned short *out, int count, const unsigned short *a, const unsigned short *b, const unsigned short *modulus)
{
    unsigned short first[256], second[256];
    unsigned short *sum = first, *next = second, *swap;
    int bit, over, less;

    memset(sum, 0, count * sizeof(*sum));
    for (bit = count * 16 - 1; bit >= 0; bit--) {
        over = sub_3C6D00(sum, count, sum, sum);
        less = sub_3C6D50(next, count, sum, modulus);
        if (less == 0 || over != 0) {
            swap = sum;
            sum = next;
            next = swap;
        }
        if (a[(count * 16 - 1 - bit) / 16] & (unsigned short)(1 << (bit % 16))) {
            over = sub_3C6D00(sum, count, sum, b);
            less = sub_3C6D50(next, count, sum, modulus);
            if (less == 0 || over != 0) {
                swap = sum;
                sum = next;
                next = swap;
            }
        }
    }
    memcpy(out, sum, count * sizeof(*sum));
}

/* bytes to words; count: of the words, less than 0 = as many as it needs. The number of words */
static int sub_3C6F20(unsigned short *out, int count, const unsigned char *data, int size)
{
    int whole = size / 2;
    int need = (size + 1) / 2;

    if (count < 0)
        count = need;
    for (; count > need; count--)
        *out++ = 0;
    if (whole != need) {
        *out++ = *data++;
        count--;
    }
    for (; count > 0; count--) {
        *out++ = (unsigned short)((data[0] << 8) | data[1]);
        data += 2;
    }
    return need;
}

/* and back: the lowest size bytes */
static __inline void toBytes(unsigned char *out, int size, const unsigned short *words, int count)
{
    size /= 2;
    words += count - size;
    for (; size > 0; size--) {
        *out++ = (unsigned char)(*words >> 8);
        *out++ = (unsigned char)*words++;
    }
}

/* out = data ^ exponent modulo modulus */
static void sub_3C6FB0(unsigned char *out, const unsigned char *data, int size, const unsigned char *modulus, const unsigned char *exponent, int exponentSize)
{
    unsigned short result[256], mod[256], base[256];
    unsigned int power;
    int count, i;

    count = sub_3C6F20(mod, -1, modulus, size);
    sub_3C6F20(base, -1, data, size);
    power = 0;
    for (i = 0; i < exponentSize; i++)
        power = (power << 8) | exponent[i];
    if (power == 3) {
        sub_3C6DA0(result, count, base, base, mod);
        sub_3C6DA0(result, count, result, base, mod);
    } else if (power == 17) {
        sub_3C6DA0(result, count, base, base, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, base, mod);
    } else if (power == 65537) {
        sub_3C6DA0(result, count, base, base, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, result, mod);
        sub_3C6DA0(result, count, result, base, mod);
    } else {
        memset(result, 0, sizeof(result));
        result[count - 1] = 1;
        while (power != 0) {
            if (power & 1)
                sub_3C6DA0(result, count, result, base, mod);
            sub_3C6DA0(base, count, base, base, mod);
            power >>= 1;
        }
    }
    toBytes(out, size, result, count);
}

void sub_3C7360(FeslRsa *rsa, const unsigned char *modulus, int modulusSize, const unsigned char *exponent, int exponentSize)
{
    rsa->modulusSize = modulusSize;
    rsa->exponentSize = exponentSize;
    memcpy(rsa->modulus, modulus, modulusSize);
    memcpy(rsa->exponent, exponent, exponentSize);
}

void sub_3C73C0(FeslRsa *rsa, const unsigned char *data, int size)
{
    unsigned int chance = sub_3C0CC0();
    int i;

    for (i = 0; i < rsa->modulusSize; i++)
        rsa->data[i] = (chance & (1 << (i & 31))) != 0;
    for (i = 0; i < rsa->modulusSize; i++) {
        do {
            chance = (chance + 1) * 69069;
        } while ((rsa->data[i] ^= (unsigned char)chance) == 0);
    }
    i = rsa->modulusSize - size;
    rsa->data[0] = 0;
    rsa->data[1] = 2;
    rsa->data[i - 1] = 0;
    memcpy(rsa->data + i, data, size);
}

void sub_3C7460(FeslRsa *rsa, const unsigned char *data, int size)
{
    memcpy(rsa->data, data, size);
}

void sub_3C7480(FeslRsa *rsa)
{
    sub_3C6FB0(rsa->data, rsa->data, rsa->modulusSize, rsa->modulus, rsa->exponent, rsa->exponentSize);
}
