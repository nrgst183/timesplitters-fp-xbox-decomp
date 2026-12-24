#include "draw.h"
unsigned int sub_19CC0(unsigned int colour);

/* chooses which channels are not written (sub_19CC0) by one of four fixed colours; returns the index of the former setting */
int sub_1ED60(int index)
{
    unsigned int c = 0;
    int result = 0;
    switch (index) {
    case 0: c = 0xFFFFFFFF; break;
    case 1: c = 0xFF000000; break;
    case 2: c = 0; break;
    case 3: c = 0x00FFFFFF; break;
    }
    c = sub_19CC0(c);
    switch (c) {
    case 0xFFFFFFFF: result = 0; break;
    case 0xFF000000: result = 1; break;
    case 0: result = 2; break;
    case 0x00FFFFFF: result = 3; break;
    }
    return result;
}
