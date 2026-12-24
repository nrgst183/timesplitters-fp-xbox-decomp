#ifndef TYPES_H
#define TYPES_H
/* Basic types and helpers used by every other header. */

typedef struct Vec3 { float x, y, z; } Vec3;
typedef struct Vec4 { float x, y, z, w; } Vec4;
typedef struct Quat { float x, y, z, w; } Quat;
typedef struct Mtx { float m[4][4]; } Mtx;
typedef struct Rect { float x0, y0, x1, y1; } Rect;

/* A field whose type is not settled, or that a shared record does not have yet: FIELD(type, pointer, offset).
   The short forms are the same thing. */
#define FIELD(type, p, offset) (*(type *)((char *)(p) + (offset)))
#define S8(p, o)  FIELD(signed char, p, o)
#define U8(p, o)  FIELD(unsigned char, p, o)
#define S16(p, o) FIELD(short, p, o)
#define U16(p, o) FIELD(unsigned short, p, o)
#define S32(p, o) FIELD(int, p, o)
#define F32(p, o) FIELD(float, p, o)
#define PTR(p, o) FIELD(char *, p, o)

/* Layout checks at compile time. They work in VC7.1 (C and C++) and need no code. */
#define ASSERT_SIZE(type, size)            typedef char type##_size[sizeof(type) == (size) ? 1 : -1]
#if defined(__cplusplus) && defined(__clang__)              /* the analyzer; VC7.1 takes the form below in C++, too */
#define ASSERT_OFFSET(type, field, offset) typedef char type##_##field##_offset[__builtin_offsetof(type, field) == (offset) ? 1 : -1]
#else
#define ASSERT_OFFSET(type, field, offset) typedef char type##_##field##_offset[(int)&((type *)0)->field == (offset) ? 1 : -1]
#endif

ASSERT_SIZE(Vec3, 12);
#endif
