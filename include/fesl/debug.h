#ifndef FESL_DEBUG_H
#define FESL_DEBUG_H
/* debug.cpp: the object behind sub_3AA340, 20 bytes, table 0x4B32B8 */
#include "base.h"

typedef void (*DebugCallback)(int arg, const char *text);

class Debug : public FeslLog, public FeslHeap {
public:
    Debug();                                                        /* inlined in 0x3AA570 */
    virtual void listen(int arg, void (*callback)(int));            /* 0x3AA290 */
    virtual void v04(const char *text);                             /* 0x3AA2B0 */
    virtual void print(int size, const char *format, ...);          /* 0x3AA3C0 */
    virtual int  failed(const char *test, const char *file, int line);      /* 0x3AA430 */
    virtual int  error(int code, const char *test, const char *file, int line);     /* 0x3AA4D0 */
    virtual ~Debug();                                               /* 0x14, 0x3AA380 with the delete */
    void sub_3AA2D0(unsigned int size);                             /* a new buffer, larger than size */
    DebugCallback callback;                                         /* 0x04 */
    int   arg;                                                      /* 0x08 */
    char *mVarArgBuffer;                                            /* 0x0C */
    unsigned int mVarArgBufferSize;                                 /* 0x10 */
};
ASSERT_SIZE(Debug, 20);

void sub_3AA570();                                                  /* makes the object */
void sub_3AA360();                                                  /* ends it */
#endif
