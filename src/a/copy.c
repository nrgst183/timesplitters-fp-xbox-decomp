/* 0x245C0: copies memory, for vertices and other long blocks. Hand-written assembly in the original as well. It has the form of the copy routine that AMD published for the
   Athlon; written here from the instructions of the original, not compared with a copy of AMD's source. */
#include "system.h"
#include "cpu.h"

/* like memcpy, faster for long blocks: the bytes between large copies do not pass through the cache */
void *sub_245C0(void *dst, void *src, int n)
{
    asmCopyBlocks(dst, src, n)
    return dst;
}
