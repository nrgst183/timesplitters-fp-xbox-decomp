/* the address of a console and the key to it as one text: '$', then seven bits in each character, the highest bit set. In C (the original's name of the file is not known) */
#include "fesl/platform.h"

/* the place behind what was written, 0 = no room */
static char *sub_3C09D0(char *out, int room, const unsigned char *data, int size)
{
    unsigned int bits = 0;
    int count = 0;

    if (room < (size * 8 + 6) / 7)
        return 0;
    for (; size > 0; size--) {
        bits |= *data++ << count;
        for (count += 8; count >= 7; count -= 7) {
            *out++ = (char)(bits | 0x80);
            bits >>= 7;
        }
    }
    if (count > 0)
        *out++ = (char)(bits | 0x80);
    return out;
}

static const unsigned char *getBits(unsigned char *out, int size, const unsigned char *text)
{
    unsigned int bits = 0;
    int count = 0;

    while ((*text & 0x80) && size > 0) {
        bits |= (*text++ & 0x7F) << count;
        count += 7;
        if (count >= 8) {
            *out++ = (unsigned char)bits;
            bits >>= 8;
            count -= 8;
            size--;
        }
    }
    return text;
}

/* our own console; the length, -1 = no address yet */
int sub_3C0A70(char *out, char *end)
{
    XNADDR address;
    XNKID id;
    XNKEY key;
    char *to;

    if (sub_3B59D0(FESL_TAG('s', 't', 'a', 'r'), 0, 0) != FESL_TAG('+', 'i', 's', 'p'))
        return -1;
    sub_3B59D0(FESL_TAG('x', 'a', 'd', 'd'), &address, sizeof(address));
    sub_3B59D0(FESL_TAG('x', 'k', 'i', 'd'), &id, sizeof(id));
    sub_3B59D0(FESL_TAG('x', 'k', 'e', 'y'), &key, sizeof(key));
    to = out;
    *to++ = '$';
    to = sub_3C09D0(to, end - to, (unsigned char *)&address, sizeof(address));
    to = sub_3C09D0(to, end - to, (unsigned char *)&id, sizeof(id));
    to = sub_3C09D0(to, end - to, (unsigned char *)&key, sizeof(key));
    *to = 0;
    return to - out;
}

/* another console: the address its packets come from (0 without open), -1 = no such text */
int sub_3C0B20(const char *text, int *used, int open, XNADDR *address, XNKID *id, XNKEY *key)
{
    XNADDR itsAddress;
    XNKID itsId;
    XNKEY itsKey;
    IN_ADDR ip;
    const char *from = text;

    ip.s_addr = 0;
    if (*from++ != '$' || strlen(from) < 69)
        return -1;
    from = (const char *)getBits((unsigned char *)&itsAddress, sizeof(itsAddress), (const unsigned char *)from);
    from = (const char *)getBits((unsigned char *)&itsId, sizeof(itsId), (const unsigned char *)from);
    from = (const char *)getBits((unsigned char *)&itsKey, sizeof(itsKey), (const unsigned char *)from);
    if (open) {
        XNetRegisterKey(&itsId, &itsKey);
        XNetXnAddrToInAddr(&itsAddress, &itsId, &ip);
    }
    if (used)
        *used = from - text;
    if (address)
        *address = itsAddress;
    if (id)
        *id = itsId;
    if (key)
        *key = itsKey;
    return sub_3BD320(ip.s_addr);
}
