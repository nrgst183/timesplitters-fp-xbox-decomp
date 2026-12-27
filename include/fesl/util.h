#ifndef FESL_UTIL_H
#define FESL_UTIL_H
/* util.cpp: strings and lists */
#include "base.h"

/* copies a text that has to fit. An inline function of the original's header, with its own copy in each file that uses it: the linker kept the one of address.cpp */
#define UTIL_SOURCE "..\\..\\source\\include\\fesl/internal/util.h"
inline void sub_3A9CB0(char *dst, unsigned int dstSize, const char *src)
{
    (src) ? 0 : sub_3AA340()->failed("src", UTIL_SOURCE, 33);
    (strlen(src) < dstSize) ? 0 : sub_3AA340()->failed("strlen(src) < dstSize", UTIL_SOURCE, 34);
    strncpy(dst, src, dstSize);
}

int  sub_3BB3A0(FeslAddress *address, char *out);                   /* an address as text; an address of Xbox Live begins with $ */
void sub_3BB410(__int64 *values, unsigned int count, char *out, unsigned int size, char separator);     /* a list as one text */
void sub_3BB540(const char **texts, unsigned int count, char *out, unsigned int size, char separator);

/* a text of its own */
class FeslString {
public:
    FeslString();                                                   /* 0x3BB650 */
    ~FeslString();                                                  /* 0x3BB660 */
    void sub_3BB690(const char *text);                              /* takes a copy */
    char *mBuffer;                                                  /* 0x00 */
    unsigned int size;                                              /* 0x04 */
};
ASSERT_SIZE(FeslString, 8);

/* all texts of an object in one block: counted first, then copied */
class StringPool {
public:
    StringPool();                                                   /* 0x3BB890 */
    ~StringPool();                                                  /* 0x3BB980 */
    void sub_3BB980();                                              /* gives the memory back; the destructor, folded */
    void sub_3BB710(unsigned int bytes);                            /* counts a piece that stands at a multiple of 4 */
    void sub_3BB730(const char *text);                              /* counts a text */
    void sub_3BB760();                                              /* gets the memory for all that was counted */
    void *sub_3BB7A0(unsigned int bytes, bool aligned);             /* a piece of it */
    char *sub_3BB800(const char *text);                             /* a copy of a text in it */
    char *buffer;                                                   /* 0x00 */
    unsigned int size;                                              /* 0x04 */
    unsigned int used;                                              /* 0x08 */
};
ASSERT_SIZE(StringPool, 12);

/* packets that wait, first in, first out */
class PacketQueue {
public:
    PacketQueue();                                                  /* 0x3BB890, folded */
    ~PacketQueue();                                                 /* 0x3BB9B0 */
    void sub_3BB8A0();                                              /* empties it */
    void *sub_3BB8E0(unsigned int size);                            /* room for one more at the end */
    void *sub_3BB930();                                             /* the first; 0 when there is none */
    void sub_3BB940();                                              /* takes the first out */
    struct Node { Node *next; };                                    /* the packet stands behind it */
    int   count;                                                    /* 0x00 */
    Node *first;                                                    /* 0x04 */
    Node *last;                                                     /* 0x08 */
};
ASSERT_SIZE(PacketQueue, 12);

#ifndef FESL_PLACEMENT_NEW
#define FESL_PLACEMENT_NEW
inline void *operator new(unsigned int, void *place) { return place; }
#endif

/* objects one behind the other in memory of the library's allocator */
template <class T> class FeslArray {
public:
    FeslArray() { items = 0; count = 0; }
    ~FeslArray() { clear(); }
    T &operator[](int i) { return i >= count ? *(T *)0 : items[i]; }
    void clear();                                                   /* 0x3B39C0 for FeslString */
    void resize(int newCount);                                      /* 0x3B43E0 for FeslString; the old ones are gone */
    T *items;                                                       /* 0x00 */
    int count;                                                      /* 0x04 */
};

template <class T> void FeslArray<T>::clear()
{
    if (items) {
        for (int i = 0; i < count; i++)
            items[i].~T();
        sub_3ABBE0()->release(items, 0);
        items = 0;
    }
    count = 0;
}

template <class T> void FeslArray<T>::resize(int newCount)
{
    clear();
    items = (T *)sub_3ABBE0()->alloc(newCount * sizeof(T), 0);
    for (int i = 0; i < newCount; i++)
        new (&items[i]) T;
    count = newCount;
}
#endif
