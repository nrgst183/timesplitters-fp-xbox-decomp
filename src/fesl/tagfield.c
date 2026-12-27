/* the fields of a message, NAME=value, in C (the original's name of the file is not known) */
#include <string.h>
#include "fesl/tagfield.h"

/* the first hex digit of a byte */
static const char tagHexHigh[256] = {
    '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',
    '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '1',
    '2', '2', '2', '2', '2', '2', '2', '2', '2', '2', '2', '2', '2', '2', '2', '2',
    '3', '3', '3', '3', '3', '3', '3', '3', '3', '3', '3', '3', '3', '3', '3', '3',
    '4', '4', '4', '4', '4', '4', '4', '4', '4', '4', '4', '4', '4', '4', '4', '4',
    '5', '5', '5', '5', '5', '5', '5', '5', '5', '5', '5', '5', '5', '5', '5', '5',
    '6', '6', '6', '6', '6', '6', '6', '6', '6', '6', '6', '6', '6', '6', '6', '6',
    '7', '7', '7', '7', '7', '7', '7', '7', '7', '7', '7', '7', '7', '7', '7', '7',
    '8', '8', '8', '8', '8', '8', '8', '8', '8', '8', '8', '8', '8', '8', '8', '8',
    '9', '9', '9', '9', '9', '9', '9', '9', '9', '9', '9', '9', '9', '9', '9', '9',
    'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
    'b', 'b', 'b', 'b', 'b', 'b', 'b', 'b', 'b', 'b', 'b', 'b', 'b', 'b', 'b', 'b',
    'c', 'c', 'c', 'c', 'c', 'c', 'c', 'c', 'c', 'c', 'c', 'c', 'c', 'c', 'c', 'c',
    'd', 'd', 'd', 'd', 'd', 'd', 'd', 'd', 'd', 'd', 'd', 'd', 'd', 'd', 'd', 'd',
    'e', 'e', 'e', 'e', 'e', 'e', 'e', 'e', 'e', 'e', 'e', 'e', 'e', 'e', 'e', 'e',
    'f', 'f', 'f', 'f', 'f', 'f', 'f', 'f', 'f', 'f', 'f', 'f', 'f', 'f', 'f', 'f',
};

/* the second */
static const char tagHexLow[256] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
};

/* what a hex digit is worth in the first place, 0 for all other characters */
static const unsigned char tagHighValue[256] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

/* in the second */
static const unsigned char tagLowValue[256] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

/* capital letters */
static const unsigned char tagUpper[256] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
    0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
    0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
    0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
    0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
    0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
};

/* what may stand in a name, as a capital letter; 1 ends a name; 0 may not stand there */
static const unsigned char tagNameChar[256] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00,
    0x00, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x00, 0x00, 0x00, 0x00, 0x5F,
    0x00, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

/* what stands between two fields */
static char tagDivider = '\n';

static const char tagBase64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/* from '+' to 'z' */
static const signed char tagBase64Value[80] = {
    62, -1, -1, -1, 63, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1,
    -1, -1, -1, -1, -1, -1,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
    -1, -1, -1, -1, -1, -1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
    36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51,
};

/* reads bytes that were packed into characters of seven bits; their number */
static int tagUnpack(char *out, int size, const unsigned char *in)
{
    const unsigned char *from;
    char *to = out;
    unsigned int bits = 0;
    int numBits = 0;

    for (from = in; *from >= 0x80 && size > 0; ) {
        bits |= (*from++ & 0x7F) << numBits;
        numBits += 7;
        if (numBits >= 8) {
            *to++ = bits;
            bits >>= 8;
            numBits -= 8;
            size--;
        }
    }
    return to - out;
}

/* a new field goes behind the last one: closes that first, when nothing stands behind it.
   The original has these steps written out at both places, so they were a macro or a function put in there; that it was this function, and the word __forceinline, are ours */
static __forceinline unsigned char *closeLast(unsigned char *record, unsigned char *at, int size)
{
    if (at != record && at[-1] >= ' ' && at[-1] != tagDivider && at < record + size - 1) {
        *at++ = tagDivider;
        *at = 0;
    }
    return at;
}

/* NONMATCHING: 548 bytes for 549: the order of the sum that is the length of the second memmove; the search in the form of its sister (0x3AC090, message.cpp) */
int sub_3B98C0(char *record, int size, const char *field)
{
    unsigned char *text = (unsigned char *)record;
    unsigned char *at, *begin, *end, *tail;
    int length, more;

    if (!text)
        return -1;
    if (!field || (unsigned char)*field <= ' ')
        return -1;
    at = text;
    if (*field == '~') {
        while (*at)
            at++;
        at = closeLast(text, at, size);
        begin = end = at;
    } else {
        for (;;) {
            unsigned char a, b;
            int i;

            if (!*at) {
                at = closeLast(text, at, size);
                break;
            }
            if (*at <= ' ') {
                at++;
                continue;
            }
            if (tagNameChar[*at] == 1)
                break;
            for (i = 0; ; i++) {
                a = tagNameChar[at[i]];
                b = tagNameChar[field[i]];
                if (a != b || a < 2)
                    break;
            }
            if (a + b == 2) {
                begin = end = at;
                while (*end >= ' ')
                    end++;
                if (*end > 0)
                    end++;
                goto found;
            }
            while (*++at >= ' ')
                ;
        }
        begin = end = at;
    }
found:
    for (length = 0; (unsigned char)field[length] >= ' '; length++)
        ;
    length++;
    more = length - (end - at);
    for (tail = end; *tail; tail++)
        ;
    tail++;
    if (more > 0 && size - (tail - text) < more)
        return -1;
    if (more == 0 && memcmp(begin, field, length) == 0)
        return 0;
    if (more > 0)
        memmove(end + more, end, tail - end);
    if (more < 0)
        memmove(begin, begin - more, tail - begin + more);
    memcpy(begin, field, length);
    if (begin[length] == 0 && tagDivider != '\n')
        begin[length - 1] = 0;
    else
        begin[length - 1] = tagDivider;
    return length - 1;
}

char *sub_3B9AF0(const char *record, const char *name)
{
    const unsigned char *at, *last, *a, *b;

    if (!record || !*record || !name || !*name)
        return 0;
    for (last = (const unsigned char *)name; *last; last++)
        ;
    last--;
    for (at = (const unsigned char *)record; *at; at++) {
        if (*at != '=' && *at != ':')
            continue;
        if (at[1] < ' ' && at[-1] <= ' ')
            break;
        for (a = at - 1, b = last; a >= (const unsigned char *)record && b >= (const unsigned char *)name; a--, b--) {
            if (tagUpper[*a] != tagUpper[*b])
                break;
            if (b == (const unsigned char *)name && (a == (const unsigned char *)record || a[-1] <= ' ')) {
                if (at[1] == ' ')
                    return (char *)at + 2;
                return (char *)at + 1;
            }
        }
    }
    return 0;
}

int sub_3B9BC0(char *record, const char *name)
{
    unsigned char *from = (unsigned char *)sub_3B9AF0(record, name);
    unsigned char *to;

    if (!from)
        return -1;
    for (to = from; to != (unsigned char *)record && to[-1] > ' '; to--)
        ;
    while (*from >= ' ')
        from++;
    while (*from > 0 && *from < ' ')
        from++;
    while (*from)
        *to++ = *from++;
    while (to != (unsigned char *)record && to[-1] <= ' ')
        to--;
    *to = 0;
    return 0;
}

/* writes NAME= and says where the value goes; without a name the record begins anew */
static __inline char *beginField(char *record, char *to, const char *name)
{
    if (!name) {
        *record = 0;
    } else {
        while (*name)
            *to++ = *name++;
        *to++ = '=';
    }
    return to;
}

int sub_3B9C40(char *record, int size, const char *name, int value)
{
    char field[288];
    char *to;
    char *digit;
    unsigned int rest;

    to = beginField(record, field, name);
    if (value < 0) {
        *to++ = '-';
        value = -value;
    }
    digit = to + 31;
    *digit = 0;
    for (rest = value; rest > 0; rest /= 10)
        *--digit = '0' + rest % 10;
    if (!*digit)
        *--digit = '0';
    while (*digit)
        *to++ = *digit++;
    *to = 0;
    return sub_3B98C0(record, size, field);
}

int sub_3B9D00(char *record, int size, const char *name, const char *value)
{
    const char *from = value;
    const char *space;
    char field[4608];
    char *to;
    int left;

    if (!value) {
        sub_3B9BC0(record, name);
        return 0;
    }
    to = beginField(record, field, name);
    left = field + sizeof(field) - to;
    for (space = value; *space && *space != ' '; space++)
        ;
    if (*space == ' ') {
        *to++ = '"';
        left--;
    }
    for (; *from && left > 0; from++) {
        unsigned char c = *from;

        if (c >= ' ' && c != 0x7F && c != '=' && c != '"' && c != ':' && c != '%' && c != '^') {
            *to++ = c;
            left--;
        } else {
            if (left >= 3) {
                *to++ = '%';
                *to++ = tagHexHigh[c];
                *to++ = tagHexLow[c];
            }
            left -= 3;
        }
    }
    if (left <= 0)
        return -1;
    if (*space == ' ')
        *to++ = '"';
    *to = 0;
    return sub_3B98C0(record, size, field);
}

int sub_3B9E40(char *record, int size, const char *name, const void *value, int length)
{
    const unsigned char *from = value;
    char field[8448];
    char *to;

    to = beginField(record, field, name);
    *to++ = '$';
    if (length * 2 + 1 > sizeof(field) - (to - field))
        return -1;
    for (; length > 0; length--) {
        *to++ = tagHexHigh[*from];
        *to++ = tagHexLow[*from];
        from++;
    }
    *to = 0;
    return sub_3B98C0(record, size, field);
}

int sub_3B9F00(const char *value, int missing)
{
    int sign;
    int number;

    if (!value)
        return missing;
    sign = 1;
    if (*value == '+') {
        value++;
    } else if (*value == '-') {
        value++;
        sign = -1;
    }
    for (number = 0; *value >= '0' && *value <= '9'; value++)
        number = number * 10 + (*value & 15);
    return number * sign;
}

int sub_3B9F50(const char *value, char *out, int size, const char *missing, int index, int divider)
{
    const unsigned char *from;
    unsigned char quote = 0;
    unsigned char c;
    int length;

    if (value) {
        if (*value == '"') {
            quote = '"';
            value++;
        }
        for (; index > 0; index--) {
            /* this form with the comma was found by trying: the original shows the same tests in the same order (0x3B9F80 to 0x3B9F94), not how they were written. A guess */
            while (c = *(const unsigned char *)value, c != quote && c >= ' ' && c != divider)
                value++;
            if (*value != divider) {
                value = 0;
                break;
            }
            value++;
        }
    }
    if (!value) {
        if (!missing)
            return -1;
        if (!out)
            return strlen(missing);
        for (length = 1; length < size && *missing; length++)
            *out++ = *missing++;
        *out = 0;
        return length - 1;
    }
    if (!out) {
        from = (const unsigned char *)value;
        for (length = 0; *from != quote; length++, from++) {
            if (*from < ' ' || *from == divider)
                break;
            if (*from == '%' && from[1] >= ' ' && from[2] >= ' ')
                from += 2;
        }
        return length;
    }
    if (size < 1)
        return -1;
    from = (const unsigned char *)value;
    for (length = 1; length < size; length++) {
        c = *from;
        if (*from == quote || c < ' ' || c == divider)
            break;
        if (c == '%' && from[1] == '%') {
            *out++ = c;
            from += 2;
        } else if (c == '%' && from[1] >= ' ' && from[2] >= ' ') {
            *out++ = tagHighValue[from[1]] | tagLowValue[from[2]];
            from += 3;
        } else {
            *out++ = c;
            from++;
        }
    }
    *out = 0;
    return length - 1;
}

int sub_3BA0E0(const char *value, char *out, int size, const char *missing)
{
    const unsigned char *from;
    unsigned char quote;
    unsigned char c;
    int length;

    if (!value) {
        if (!missing)
            return -1;
        if (!out)
            return strlen(missing);
        for (length = 1; length < size && *missing; length++)
            *out++ = *missing++;
        *out = 0;
        return length - 1;
    }
    if (*value == '^') {
        if (!out) {
            const char *end;

            for (end = value + 1; (unsigned char)*end >= 0x80; end++)
                ;
            return (end - value - 1) * 7 / 8;
        }
        if (size < 1)
            return -1;
        length = tagUnpack(out, size - 1, (const unsigned char *)value + 1);
        out[length] = 0;
        return length;
    }
    if (*value == '"') {
        quote = *value;
        value++;
    } else {
        quote = 0;
    }
    if (!out) {
        from = (const unsigned char *)value;
        for (length = 0; *from != quote; length++, from++) {
            if (*from < ' ')
                break;
            if (*from == '%' && from[1] >= ' ' && from[2] >= ' ')
                from += 2;
        }
        return length;
    }
    if (size < 1)
        return -1;
    from = (const unsigned char *)value;
    for (length = 1; length < size; length++) {
        c = *from;
        if (*from == quote || c < ' ')
            break;
        if (c == '%' && from[1] == '%') {
            *out++ = c;
            from += 2;
        } else if (c == '%' && from[1] >= ' ' && from[2] >= ' ') {
            *out++ = tagHighValue[from[1]] | tagLowValue[from[2]];
            from += 3;
        } else {
            *out++ = c;
            from++;
        }
    }
    *out = 0;
    return length - 1;
}

/* bytes: the one or two characters left over are read through it, those in the loop are not: a guess, the original reads one place with and without a sign (0x3BA33A, 0x3BA343).
   Every byte is right, but it is NOT COUNTED (config/not_counted.csv, the maintainer's decision: the limit of texts was most likely passed) */
void sub_3BA270(int length, const char *in, char *out)
{
    const unsigned char *bytes = (const unsigned char *)in;
    int to = 0;
    int from = 0;

    while (length >= 3) {
        out[to] = tagBase64[(unsigned char)in[from] >> 2];
        out[to + 1] = tagBase64[(in[from] & 3) << 4 | (unsigned char)in[from + 1] >> 4];
        out[to + 2] = tagBase64[(in[from + 1] & 15) << 2 | (unsigned char)in[from + 2] >> 6];
        out[to + 3] = tagBase64[in[from + 2] & 63];
        to += 4;
        from += 3;
        length -= 3;
    }
    switch (length) {
    case 1:
        out[to] = tagBase64[bytes[from] >> 2];
        out[to + 1] = tagBase64[(in[from] & 3) << 4];
        out[to + 2] = '=';
        out[to + 3] = '=';
        to += 4;
        break;
    case 2:
        out[to] = tagBase64[bytes[from] >> 2];
        out[to + 1] = tagBase64[(in[from] & 3) << 4 | bytes[from + 1] >> 4];
        out[to + 2] = tagBase64[(in[from + 1] & 15) << 2];
        out[to + 3] = '=';
        to += 4;
        break;
    }
    out[to] = 0;
}

/* that the characters are named a second time, as in[from + n], is a guess: it gives the original's place of the pointer */
int sub_3BA3C0(int length, const char *in, char *out)
{
    int to = 0;
    int from = 0;

    if (length % 4 != 0)
        return 0;
    while (length) {
        char a = in[from];
        char b = in[from + 1];
        char c = in[from + 2];
        char d = in[from + 3];

        if (a < '+' || b < '+' || c < '+' || d < '+' || a > 'z' || b > 'z' || c > 'z' || d > 'z')
            return 0;
        a = tagBase64Value[in[from] - '+'];
        b = tagBase64Value[in[from + 1] - '+'];
        c = tagBase64Value[in[from + 2] - '+'];
        d = tagBase64Value[in[from + 3] - '+'];
        length -= 4;
        if (a < 0 || b < 0)
            return 0;
        if (c >= 0 && d >= 0) {
            out[to] = a << 2 | (b >> 4 & 3);
            out[to + 1] = b << 4 | (c >> 2 & 63);
            out[to + 2] = c << 6 | d;
            to += 3;
            from += 4;
        } else if (in[from + 2] == '=' && in[from + 3] == '=') {
            out[to] = a << 2 | (b >> 4 & 3);
            return length == 0;
        } else if (c >= 0 && in[from + 3] == '=') {
            out[to] = a << 2 | (b >> 4 & 3);
            out[to + 1] = b << 4 | (c >> 2 & 63);
            return length == 0;
        }
    }
    return 1;
}
