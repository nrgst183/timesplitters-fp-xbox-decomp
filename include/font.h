#ifndef FONT_H
#define FONT_H
/* the fonts, src/a/text.c. Not in text.h: 0x65040 depends on the number of declarations in sight */

typedef struct { int width; int kern; int advance; } Glyph;
typedef struct {                /* 40 bytes; the letter under the accent */
    unsigned char letter;
    char  pad01[3];
    int   turned;               /* 0x04 the picture of the accent from right to left */
    int   right, down;          /* 0x08 its place */
    float scaleX, scaleY;       /* 0x10 of its far corner */
    int   count;                /* 0x18 how often it is drawn, two dots */
    int   gap;                  /* 0x1C between them */
    char  pad20[4];
    float width;                /* 0x24 */
} WideGlyph;

typedef struct {
    union { int pad0[3]; struct { int pad0_[2]; struct LetterShape *shapes; }; };     /* 0x08 pictures of the letters */
    WideGlyph *wide;            /* 0x0C accented characters */
    Glyph     *glyphs;          /* 0x10 */
    int       *kerning;         /* 0x14 13 x 13 */
    float      height;          /* 0x18 */
    float      unk1C;           /* 0x1C spacing of lines or letters (guess) */
    float      beforeOne;       /* 0x20 space before a 1 */
    float      beforeDot, dotWidth;             /* 0x24 for . and : space before, and factor of unk1C */
    float      beforeSlash, slashWidth;         /* 0x2C the same for / */
    int        texture;         /* 0x34 */
} Font;                         /* 0x38 bytes */

extern Font g_fonts[8];
#endif
