/* flags: /GS */
/* strings and lists */
#include <stdio.h>
#include "fesl/util.h"
#include "fesl/ping.h"
#define SOURCE FESL_SOURCE("util.cpp")

/* an address as text */
int sub_3BB3A0(FeslAddress *address, char *out)
{
    if (address->type == 0) {
        unsigned long ip = address->ip;
        return sub_3C3E00(out, &ip);
    }
    if (address->type == 1) {
        *out = '$';
        sub_3A9CB0(out + 1, 19, ((FeslXboxAddress *)address)->name);
        return 1;
    }
    FESL_ASSERT(false, 46);
    return 0;
}

/* numbers as one text, with a character between them */
void sub_3BB410(__int64 *values, unsigned int count, char *out, unsigned int size, char separator)
{
    out[0] = 0;
    if (count >= 1) {
        char between[2] = { separator, 0 };
        unsigned int used = 0;

        for (unsigned int i = 0; i < count; i++) {
            char number[33];
            sprintf(number, "%I64d", values[i]);
            unsigned int length = strlen(number);
            if (used + length + 1 >= size) {
                FESL_ASSERT(false, 72);
                return;
            }
            if (i > 0) {
                strcat(out, between);
                used++;
            }
            strcat(out, number);
            used += length;
        }
    }
}

/* the same with texts */
void sub_3BB540(const char **texts, unsigned int count, char *out, unsigned int size, char separator)
{
    out[0] = 0;
    if (count >= 1) {
        unsigned int used = 0;
        char between[2] = { separator, 0 };

        for (unsigned int i = 0; i < count; i++) {
            unsigned int length = strlen(texts[i]);
            if (used + length + 1 >= size) {
                FESL_ASSERT(false, 103);
                return;
            }
            if (i > 0) {
                strcat(out, between);
                used++;
            }
            strcat(out, texts[i]);
            used += length;
        }
    }
}

FeslString::FeslString()
{
    mBuffer = 0;
    size = 0;
}

FeslString::~FeslString()
{
    sub_3ABBE0()->release(mBuffer, 0);
    mBuffer = 0;
    size = 0;
}

/* takes a copy; a larger piece of memory only when the old one is too small */
void FeslString::sub_3BB690(const char *text)
{
    unsigned int length = strlen(text);

    if (length >= size) {
        size = length + 1;
        sub_3ABBE0()->release(mBuffer, 0);
        mBuffer = (char *)sub_3ABBE0()->alloc(size, 0);
    }
    FESL_ASSERT(mBuffer, 149);
    strcpy(mBuffer, text);
}

/* counts a piece that stands at a multiple of 4 */
void StringPool::sub_3BB710(unsigned int bytes)
{
    size += (-(int)size & 3) + bytes;
}

/* counts a text */
void StringPool::sub_3BB730(const char *text)
{
    size += text == 0 ? 0 : strlen(text) + 1;
}

/* gets the memory for all that was counted */
void StringPool::sub_3BB760()
{
    sub_3ABBE0()->release(buffer, 0);
    used = 0;
    buffer = (char *)sub_3ABBE0()->alloc(size, 0);
}

/* a piece of it */
void *StringPool::sub_3BB7A0(unsigned int bytes, bool aligned)
{
    unsigned int gap = aligned ? -(int)used & 3 : 0;
    if (used + gap + bytes > size) {
        FESL_ASSERT(false, 212);
        return 0;
    }
    char *piece = buffer + used + gap;
    used += gap + bytes;
    return piece;
}

/* a copy of a text in it */
char *StringPool::sub_3BB800(const char *text)
{
    if (!text)
        return 0;
    char *copy = (char *)sub_3BB7A0(strlen(text) + 1, false);
    if (!copy) {
        FESL_ASSERT(false, 238);
        return 0;
    }
    return strcpy(copy, text);
}

StringPool::StringPool()
{
    buffer = 0;
    size = 0;
    used = 0;
}

/* empties the queue */
void PacketQueue::sub_3BB8A0()
{
    Node *node = first;

    while (node) {
        Node *next = node->next;
        sub_3ABBE0()->release(node, 0);
        node = next;
    }
    count = 0;
    first = 0;
    last = 0;
}

/* room for one more at the end */
void *PacketQueue::sub_3BB8E0(unsigned int size)
{
    Node *node = (Node *)sub_3ABBE0()->alloc(sizeof(Node) + size, 0);

    node->next = 0;
    if (!last)
        first = node;
    else
        last->next = node;
    last = node;
    count++;
    return node + 1;
}

/* the first; 0 when there is none */
void *PacketQueue::sub_3BB930()
{
    if (count)
        return first + 1;
    return 0;
}

/* takes the first out */
void PacketQueue::sub_3BB940()
{
    if (first) {
        Node *next = first->next;
        sub_3ABBE0()->release(first, 0);
        first = next;
        if (!next)
            last = 0;
        count--;
    }
}

StringPool::~StringPool()
{
    sub_3ABBE0()->release(buffer, 0);
    buffer = 0;
    size = 0;
    used = 0;
}

PacketQueue::~PacketQueue()
{
    sub_3BB8A0();
}
