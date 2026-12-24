/* 0x03D6B0-0x03D7A8: four buffers of 4096 bytes at 0x7E72E0, lent for a short time */
#include "draw.h"
#include "system.h"

extern char unk_7E72E0[4][4096];
static unsigned char byte_6B7B00;               /* a bit for each that is taken */
static unsigned char byte_6B7AF4[4];            /* and all bits taken together with the first */
static char *dword_6B7B04;                      /* one that may be given up when there is no other (guess) */
static int dword_6B7AF8;

void sub_3D6B0(void *buffer)
{
    byte_6B7B00 &= ~byte_6B7AF4[((char *)buffer - unk_7E72E0[0]) / 4096];
}

/* n of them in a row, or 0 */
void *sub_3D6E0(int n)
{
    int mask, last, i, bits;
    unsigned int used;
    char *p = 0;

    mask = (1 << n) - 1;
    last = 4 - n;
    used = byte_6B7B00;
    for (i = 0; i <= last; i++) {
        if (!(mask & used)) {
            bits = mask << i;
            p = unk_7E72E0[i];
            byte_6B7B00 |= bits;
            byte_6B7AF4[i] = bits;
            break;
        }
        used >>= 1;
    }
    if (!p && dword_6B7B04) {
        sub_3D6B0(dword_6B7B04);
        dword_6B7B04 = 0;
        dword_6B7AF8 = 0;
        used = byte_6B7B00;
        for (i = 0; i <= last; i++) {
            if (!(mask & used)) {
                bits = mask << i;
                p = unk_7E72E0[i];
                byte_6B7B00 |= bits;
                byte_6B7AF4[i] = bits;
                break;
            }
            used >>= 1;
        }
    }
    return p;
}
