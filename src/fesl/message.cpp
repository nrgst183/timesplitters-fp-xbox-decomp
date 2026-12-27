/* flags: /GS */
/* a message: named values as text (the original's name of the file is not known) */
#include <stdio.h>
#include "fesl/base.h"
#include "fesl/tagfield.h"
#define DID_NOT_FIT (-100)                                               /* a value did not fit */
#define NEW_STATE 4                                                 /* in which state of the connection a new message may go */

/* the original has the writing of fields a second time here, with tables of its own; the first copy is tagfield.c (0x3B98C0, 0x3B9D00) */
static const char hexHigh[] =
    "0000000000000000111111111111111122222222222222223333333333333333"
    "4444444444444444555555555555555566666666666666667777777777777777"
    "88888888888888889999999999999999aaaaaaaaaaaaaaaabbbbbbbbbbbbbbbb"
    "ccccccccccccccccddddddddddddddddeeeeeeeeeeeeeeeeffffffffffffffff";
static const char hexLow[] =
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

/* what may stand in a name, as a capital letter; 1 ends a name; 0 may not stand there */
static const unsigned char nameChar[256] = {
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
static char divider = '\n';

/* a new field goes behind the last one: closes that first, when nothing stands behind it.
   The original has these steps written out at both places, so they were a macro or a function put in there; that it was this function, and the word __forceinline, are ours */
static __forceinline unsigned char *closeLast(unsigned char *record, unsigned char *at, int size)
{
    if (at != record && at[-1] >= ' ' && at[-1] != divider && at < record + size - 1) {
        *at++ = divider;
        *at = 0;
    }
    return at;
}

FeslBuffer::FeslBuffer()
{
    text = 0;
    pieces = 0;
    size = 0;
    question = 0;
    error = 0;
    flags = 0;
    kind = 0;
    plain = false;
    state = NEW_STATE;
}

FeslBuffer::FeslBuffer(char *buffer, int length)
{
    text = buffer;
    size = length;
    pieces = 0;
    question = 0;
    error = 0;
    flags = 0;
    kind = 0;
    if (buffer)
        *buffer = 0;
    plain = false;
    state = NEW_STATE;
}

bool FeslBuffer::sub_3ABE60()
{
    return error != 0;
}

void FeslBuffer::sub_3ABE70(int newError)
{
    error = newError;
}

/* adds a number */
void FeslBuffer::sub_3ABE80(const char *tag, int value)
{
    if (sub_3B9C40(text, size, tag, value) < 0)
        error = DID_NOT_FIT;
}

int FeslBuffer::sub_3ABEB0(char *tag, int other)
{
    char *value = sub_3B9AF0(text, tag);

    if (!value)
        return other;
    return sub_3B9F00(value, other);
}

__int64 FeslBuffer::sub_3ABEE0(char *tag, __int64 other)
{
    char *value = sub_3B9AF0(text, tag);
    __int64 number;

    if (!value)
        return other;
    sscanf(value, "%I64d", &number);
    return number;
}

void FeslBuffer::sub_3ABF30(const char *tag, bool value)
{
    sub_3ABE80(tag, value ? 1 : 0);
}

bool FeslBuffer::sub_3ABF70(char *tag, bool other)
{
    return sub_3ABEB0(tag, other ? 1 : 0) != 0;
}

/* adds a text */
void FeslBuffer::sub_3ABFC0(const char *tag, const char *value)
{
    if (sub_3B9D00(text, size, tag, value) < 0)
        error = DID_NOT_FIT;
}

/* adds bytes */
void FeslBuffer::sub_3ABFF0(const char *tag, const void *data, int length)
{
    if (sub_3B9E40(text, size, tag, data, length) < 0)
        error = DID_NOT_FIT;
}

/* a text; false when there is none */
bool FeslBuffer::sub_3AC030(char *tag, char *out, int max)
{
    char *value = sub_3B9AF0(text, tag);

    if (!value) {
        *out = 0;
        return false;
    }
    sub_3BA0E0(value, out, max, "");
    return true;
}

/* empties it */
void FeslBuffer::sub_3AC070()
{
    text[0] = 0;
    pieces = 0;
    error = 0;
    state = NEW_STATE;
}

/* NONMATCHING: 548 of 549 bytes. The size of the second memmove is the same sum in another order (more - begin + tail at 0x3AC258), three registers follow from it */
/* puts a whole field into the record, instead of the old one; what stands behind 0x3B98C0 as well */
static int sub_3AC090(char *record, int size, const char *field)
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
            if (!*at) {
                at = closeLast(text, at, size);
                break;
            }
            unsigned char a, b;
            int i;

            if (*at <= ' ') {
                at++;
                continue;
            }
            if (nameChar[*at] == 1)
                break;
            for (i = 0; ; i++) {
                a = nameChar[at[i]];
                b = nameChar[(unsigned char)field[i]];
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
    if (begin[length] == 0 && divider != '\n')
        begin[length - 1] = 0;
    else
        begin[length - 1] = divider;
    return length - 1;
}

/* writes NAME= and says where the value goes; without a name the record begins anew */
static inline char *beginField(char *record, char *to, const char *name)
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

/* NONMATCHING: at 0x3AC359 the original looks at *value in memory and loads it again in the loop, ours keeps it in al (one instruction less, alignment) */
/* a text of any length, special characters as %xx. Two oddities of the original: left starts with the size of the pointer and not that of the memory, and counts without a sign: a name
   of up to three letters fails, from four letters on there is no limit at all;
   and the memory is not given back where there is no value or no room */
static int sub_3AC2C0(char *record, int size, const char *name, const char *value, int length)
{
    char *field = (char *)sub_3ABBE0()->alloc(length + 512, 2);
    const char *space;
    char *to;
    unsigned int left;
    int result;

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
    for (; *value && left > 0; value++) {
        unsigned char c = *value;

        if (c >= ' ' && c != 0x7F && c != '=' && c != '"' && c != ':' && c != '%' && c != '^') {
            *to++ = c;
            left--;
        } else {
            if (left >= 3) {
                *to++ = '%';
                *to++ = hexHigh[(unsigned char)*value];
                *to++ = hexLow[(unsigned char)*value];
            }
            left -= 3;
        }
    }
    if (left <= 0)
        return -1;
    if (*space == ' ')
        *to++ = '"';
    *to = 0;
    result = sub_3AC090(record, size, field);
    sub_3ABBE0()->release(field, 0);
    return result;
}

void FeslBuffer::sub_3AC400(const char *tag, __int64 value)
{
    char number[32];

    sprintf(number, "%I64d", value);
    sub_3ABFC0(tag, number);
}

/* adds a text of any length */
void FeslBuffer::sub_3AC460(const char *tag, const char *value, int length)
{
    if (sub_3AC2C0(text, size, tag, value, length) < 0)
        error = DID_NOT_FIT;
}
