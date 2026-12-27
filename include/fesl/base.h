#ifndef FESL_BASE_H
#define FESL_BASE_H
/* FESL from the inside: what several of its files share. What the game sees of the library stands in ../fesl.h and src/a/engine.h.
   Names that begin with m and a capital letter, ServiceHubImpl and gInstance stand in the original's own texts of asserts; all others are ours, from what the functions do.
   The .cpp files of the library are compiled with /GS, its C files without: the original shows a cookie in 116 functions of the first and in none of the second. */
#include <string.h>
#include <xtl.h>
#include "../types.h"
#include "../fesl.h"
#include "address.h"
#include "log.h"

/* the original's assert: SOURCE is the name of the file as the original has it, line the original's line */
#define FESL_SOURCE(file) "\\views\\feslbuild_1.4\\jabba\\fesl\\source\\" file
#define FESL_ASSERT(test, line) ((test) ? 0 : sub_3AA340()->failed(#test, SOURCE, line))

/* where the library gets its memory from, 12 bytes, table 0x4B35E8 */
class FeslAllocator {
public:
    FeslAllocator(void *(*alloc)(unsigned int, int), void (*release)(void *, int));
    virtual void setAlloc(void *(*alloc)(unsigned int, int));       /* 0x00 */
    virtual void setRelease(void (*release)(void *, int));          /* 0x04 */
    virtual void *alloc(unsigned int size, int kind);               /* 0x08 */
    virtual void release(void *memory, int kind);                   /* 0x0C */
    /* 0x10, 0x14: that these two places (0x4B35F8, 0x4B35FC) belong to this class is a conclusion, no proof: no code names them and the next table begins behind them.
       Both hold 0x35DE70, "return 0", folded with sub_35DE70 of the game. Nobody is seen to call them; names and int are ours */
    virtual int  v10() { return 0; }
    virtual int  v14() { return 0; }
    void *(*allocCall)(unsigned int, int);                          /* 0x04 */
    void (*releaseCall)(void *, int);                               /* 0x08 */
};
ASSERT_SIZE(FeslAllocator, 12);
extern "C" FeslAllocator *sub_3ABBE0(void);
extern "C" void sub_3ABD10(void *(*alloc)(unsigned int, int), void (*release)(void *, int));     /* makes it; 0 = the library's own functions */
extern "C" void sub_3ABC80(void);                                   /* gives it back */
extern FeslAllocator *gAllocator;                                   /* 0x771C60 */

/* objects made through that allocator */
class FeslHeap {
public:
    static void *operator new(unsigned int size);                   /* 0x3B09C0 */
    static void operator delete(void *object, unsigned int size);   /* 0x3B09E0 */
};

/* one step of work at every idle; the hub knows up to eight */
class FeslIdler {
public:
    virtual void idle(unsigned int now) = 0;
};

/* a packet as the connections pass it on */
struct FeslPacket {
    FeslPacket() : kind(0), flags(0), data(0), mSize(0), plain(false) {}
    int   kind;                 /* 0x00 as FeslBuffer.kind */
    int   flags;                /* 0x04 */
    char *data;                 /* 0x08 */
    unsigned int mSize;         /* 0x0C the name stands in an assert of ariesudp.cpp */
    bool  plain;                /* 0x10 */
    FeslAddress address;        /* 0x14 */
};
ASSERT_SIZE(FeslPacket, 0x24);

/* who is told what a connection does, table 0x4B5064 */
class PacketReceiver {
public:
    virtual void connected() = 0;                                   /* 0x00 */
    virtual void broken() = 0;                                      /* 0x04 */
    virtual void failed(int error) = 0;                             /* 0x08 */
    virtual void receive(FeslPacket *packet) = 0;                   /* 0x0C no result: 0x3BD900, 0x3C5FF0 leave none */
};

/* table 0x4B31D4 */
class PacketConn {
public:
    virtual ~PacketConn();                                          /* 0x3B06D0 */
    virtual void setReceiver(PacketReceiver *who) = 0;              /* 0x04 */
    virtual int  idle(unsigned int now) = 0;                        /* 0x08 */
    virtual int  send(FeslPacket *packet) = 0;                      /* 0x0C */
};

/* table 0x4B63A8: a destructor and four places without a body */
class StateMachineBase {
public:
    virtual ~StateMachineBase() {}                                  /* 0x3C1240 */
    virtual int  get() = 0;                                         /* 0x04 */
    virtual void set(int state, int *status) = 0;                   /* 0x08 */
    virtual void add(FeslStateListener *who, int arg) = 0;          /* 0x0C */
    virtual void remove(FeslStateListener *who) = 0;                /* 0x10 */
};

/* the state of a connection and who wants to know it, 0x48 bytes, table 0x4B63BC */
class StateMachine : public StateMachineBase, public FeslHeap {
public:
    StateMachine();                                                 /* 0x3C10E0 */
    virtual int  get();                                             /* 0x3C1140 */
    virtual void set(int state, int *status);                       /* 0x3C1150 */
    virtual void add(FeslStateListener *who, int arg);              /* 0x3C1190 */
    virtual void remove(FeslStateListener *who);                    /* 0x3C11E0 */
    int state;                                                      /* 0x04 */
    struct Listener { FeslStateListener *who; int arg; Listener() { who = 0; arg = 0; } } listeners[8];     /* 0x08 */
};
ASSERT_SIZE(StateMachine, 0x48);
StateMachine *sub_3C1260();                                         /* a new one */
#endif
