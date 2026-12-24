#ifndef J_H
#define J_H
#include "actors.h"
struct Chr;

typedef struct Pak { int unk0; int unk4; } Pak;

extern int dword_78B740[20], dword_78B800[20];     /* size and number of records of each loaded file, kind1b*.c */
extern Pak *dword_78B7A0[20];

typedef struct Wheel {
    int symbol;                 /* 0x00 0 to 9 */
    union {
        int flags;              /* 0x04 */
        struct {
            unsigned int spinning : 1;
            unsigned int held : 1;      /* by the player: it keeps its symbol */
        };
    };
    int angle, target;          /* 0x08 degrees */
} Wheel;

extern Wheel dword_75EAB0[3];      /* monitor.c, monitor3.c */
#endif
