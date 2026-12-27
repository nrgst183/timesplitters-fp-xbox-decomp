#ifndef FESL_NETBYTES_H
#define FESL_NETBYTES_H
/* four bytes as the net has them, the highest first; for C and C++ */
#define NET_GET(p) (((((((p)[0] << 8) | (p)[1]) << 8) | (p)[2]) << 8) | (p)[3])
#define NET_SET(p, value) \
    { \
        unsigned int rest = (value); \
        (p)[3] = (unsigned char)rest; \
        rest >>= 8; \
        (p)[2] = (unsigned char)rest; \
        rest >>= 8; \
        (p)[1] = (unsigned char)rest; \
        rest >>= 8; \
        (p)[0] = (unsigned char)rest; \
    }
/* the same as one expression, from the highest byte on: the original has both forms, this one in ariesudp.cpp (0x3A9F20) and stream.c (0x3BB040 and behind) */
#define NET_PUT(p, value) \
    ((p)[0] = (unsigned char)((value) >> 24), (p)[1] = (unsigned char)((value) >> 16), (p)[2] = (unsigned char)((value) >> 8), (p)[3] = (unsigned char)(value))
#endif
