#ifndef CHR_FLAGS_H
#define CHR_FLAGS_H

#include "actors.h"
#include "game.h"

/* flags10 in story mode, flags18 in the others. The body stands in a header because the original's 0x259930 (j/level25.c) knows it: behind the call at 0x259B22
   the counter dword_5201EC is still in ebp (0x259B2C to 0x259970, used at 0x259995), behind the call at 0x259A7E it is read again (0x259AAC, 0x259960);
   and 0x25FB70 (j/chrsight.c) knows it: the address of the other character is still in ebx behind the call at 0x2600D0 (0x2600DC), behind that at 0x2600E1 the table of the characters is read again (0x2600ED). Every file that calls
   the function sends out a copy and the linker keeps one: config/shared.csv, owner a/game1.c. The name of this header is a guess.
   Not in actors.h: 0x2B4870 (k/chrscript2B.c) calls it and does not know the body, and with the body in actors.h 0x244720 and 0x30D7B0 lose their match */
extern __inline int sub_174E0(Chr *chr, __int64 mask)
{
    __int64 flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;

    if (flags & mask)
        return 1;
    return 0;
}

#endif
