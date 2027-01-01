/* 0x03F6B0-0x0424F0: the fonts, measuring a text, breaking it into lines and drawing it */
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "text.h"
#include "font.h"
#include "draw.h"
#include "texture.h"
#include "game.h"
#include "padbutton.h"
#include "uicalls.h"
#include "animcalls.h"
#include "drawcalls.h"

/* text layout state: current style, font and scale */

typedef struct { int font; int unk4; float scaleX, scaleY; int spacing; } TextStyle;

extern TextStyle  g_textStyles[30];
extern int        g_textStyleIndex;
extern Font      *g_font;
extern TextStyle *g_textStyle;
extern int        g_textUseSmallFont;
extern float      dword_7E7270, dword_7E7280, dword_7E7274;     /* user scale x, y, line height */
extern float      dword_7E728C;
extern float      dword_7E7290, dword_7E7268, dword_7E7288, dword_7E727C;
extern int        dword_7E72D0, dword_7E7278, dword_7E7284;
extern char      *g_ordinals[4];
extern char       byte_4C9040[128];
extern char       g_textUpper[];
extern float      dword_7E726C;


extern char       byte_4C90C0[128];             /* accent of a letter, from 1 */
static char       byte_6B8BD8[2000];            /* a text broken into lines; the length is a guess */

/* the picture of a letter, 12 bytes, Font.pad0[2] */
typedef struct LetterShape {
    unsigned short u, v, w, h;
    float y;                    /* 0x08 below the top of the line */
} LetterShape;
extern LetterShape unk_4C9FA0[107], unk_4CA4A8[107];     /* of the first two fonts */
/* a picture in a text, behind the letter 11: 'A' to 'Z', 28 bytes */
typedef struct TextPicture {
    int   texture;              /* 0x00 */
    int   speed;                /* 0x04 ticks for a frame, as a shift */
    float size;                 /* 0x08 in lines */
    int  *others;               /* 0x0C the textures for the other languages, or 0 */
    int   first;                /* 0x10 its place in the texture, in frames */
    unsigned char shift;        /* 0x14 the width of the texture is divided by it */
    char  pad15[3];
    int   step;                 /* 0x18 frames to the next */
} TextPicture;
ASSERT_SIZE(TextPicture, 28);
extern TextPicture dword_4C8248[];

#define SHAPES(font) ((LetterShape *)(font)->pad0[2])
#define ACCENT(c)  (byte_4C90C0[(c) & 0x7F] - 1)
#define PLAIN(c)   (((c) & 0x80) ? byte_4C9040[(c) & 0x7F] : (c))

float sub_407B0(char *text, float width, int lines);

extern int   dword_6B93B0;      /* the widths of the styles are made for this screen */
extern float dword_6B93AC;      /* 1.0 after the first call (guess: a factor for the height of style 18) */

/* the styles are made for a width of 512 */
void sub_3F6B0(void)
{
    if (!dword_6B93B0) {
        int i;
        for (i = 0; i < 30; i++)
            g_textStyles[i].scaleX *= (((float)dword_4E8CF0) * (1.0f / 512.0f));
        dword_6B93B0 = 1;
    }
    if (dword_6B93AC != 0.0f)
        g_textStyles[18].scaleY /= dword_6B93AC;
    dword_6B93AC = 1.0f;
}

/* ordinal suffix: st, nd, rd, th */
char *textOrdinal(int n)
{
    int i;
    if (n > 3 && n < 21)
        return g_ordinals[3];
    n %= 10;
    if (n) {
        i = n - 1;
        if (i >= 3)
            i = 3;
        return g_ordinals[i];
    }
    return g_ordinals[3];
}

/* is this entry shown in the current mode? */
int sub_3F800(int *entry)
{
    unsigned int flags = entry[1];
    if (flags & 0x40)
        return 0;
    if ((flags & 0x20) && g_language > 0)
        return 1;
    switch (dword_79094C) {
    case 101: return (flags >> 1) & 1;
    case 102: return (flags >> 3) & 1;
    case 103:
    case 105: return flags & 1;
    case 104: return (flags >> 4) & 1;
    case 106:
    case 107: return (flags >> 7) & 1;
    default:
        if ((dword_79094C > 0 && dword_79094C <= 83) || dword_79094C == 100)
            return (flags >> 2) & 1;
        break;
    }
    return 0;
}

int textCharValid(unsigned short c)
{
    int i;
    if (c < 32)
        return 0;
    if (c > 128) {
        i = c - 128;
        if (i > 128)
            return 0;
        i = byte_4C9040[i];
        if (i == '_' || i >= 128)
            return 0;
    }
    return 1;
}

void textUpdateScale(void)
{
    dword_7E728C = (g_textStyle->scaleX * dword_4C0460) * dword_7E7270;
    dword_7E7290 = (dword_4E8CF4 * (1.0f / 448)) * g_textStyle->scaleY * dword_7E7280;
    if (g_textUseSmallFont) {
        float ratio = g_fonts[g_textStyle->font].height / g_font->height * 0.87f;
        flt_7E7264 = g_fonts[g_textStyle->font].height * dword_7E7274 * dword_7E7290;
        dword_7E7268 = dword_7E728C * ratio;
        dword_7E7288 = dword_7E7290 * ratio;
        dword_7E727C = flt_7E7264 * ratio;
    } else {
        dword_7E7268 = dword_7E728C;
        dword_7E7288 = dword_7E7290;
        flt_7E7264 = g_font->height * dword_7E7274 * dword_7E7290;
        dword_7E727C = flt_7E7264;
    }
}

void textSetScale(float x, float y, float line)
{
    dword_7E7270 = x;
    dword_7E7280 = y;
    dword_7E7274 = line;
    textUpdateScale();
}

void textScaleX(float s)
{
    dword_7E7270 *= s;
    textUpdateScale();
}

int textSetFont(int style)
{
    int old = g_textStyleIndex;
    g_textStyleIndex = style;
    g_textStyle = &g_textStyles[style];
    if (g_textUseSmallFont)
        g_font = &g_fonts[2];
    else
        g_font = &g_fonts[g_textStyle->font];
    textUpdateScale();
    return old;
}

int sub_3FA70(int v) { int old = dword_7E72D0; dword_7E72D0 = v; return old; }
int sub_3FA80(int v) { int old = dword_7E7278; dword_7E7278 = v; return old; }
int sub_3FA90(int v) { int old = dword_7E7284; dword_7E7284 = v; return old; }

/* the room behind a letter, less with some letters after it */
int sub_3FAA0(char *text)
{
    int space = g_textStyle->spacing;
    Glyph *glyphs = g_font->glyphs;
    unsigned char c = *text;
    WideGlyph *wide = g_font->wide;
    unsigned int letter = PLAIN(c) - 32;

    if (c & 0x80)
        space = (int)(space + wide[ACCENT(c)].width);
    if (c == 0xC7)
        letter = 'C' - 32;
    else if (c == 0xE7)
        letter = 'c' - 32;
    else if (c == '|')
        letter = 0;
    else if (letter >= 96)
        return space;
    space += glyphs ? glyphs[letter].advance : 0;
    if (glyphs) {
        int *kerning = g_font->kerning;
        if (kerning) {
            int row = glyphs[letter].kern;
            unsigned char next = text[1];
            if (next && next != '\n') {
                unsigned int other = PLAIN(next) - 32;
                if (other < 96) {
                    int i = row * 13 + glyphs[other].width;
                    if (i >= 0 && i < 13 * 13)
                        space += kerning[i];
                }
            }
        }
    }
    return space;
}

/* upper case copy, Latin-1 letters included */
char *textToUpper(char *text)
{
    int i, len;
    g_textUpper[0] = 0;
    if (text) {
        len = strlen(text);
        memcpy(g_textUpper, text, len);
        for (i = 0; i < len; i++) {
            unsigned char c = g_textUpper[i];
            if ((c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE))
                g_textUpper[i] = c - 32;
        }
        g_textUpper[i] = 0;
    }
    return g_textUpper;
}

/* copies line number n - 1 of the text */
void textGetLine(char *text, int n, char *out)
{
    char *line = text;
    char *next = 0;
    int i;
    for (i = 0; i < n; i++) {
        if (!line)
            return;
        if (next)
            line = next;
        next = strchr(line, '\n');
        if (next) {
            int length = next - line;

            memcpy(out, line, length);
            out[length] = 0;
            next++;
        } else {
            next = line;
            strcpy(out, line);
        }
    }
}

/* a number in the text behind a comma, for a picture; end: moved behind it, can be 0 */
static int sub_3FC90(char *text, char **end)
{
    char *p = text + 1;
    int thousands, hundreds, tens, ones;

    thousands = 0;
    hundreds = 0;
    tens = 0;
    ones = 0;
    while (*p) {
        if (*p - '0' < 0 || *p - '0' >= 10)
            break;
        thousands = hundreds;
        hundreds = tens;
        tens = ones;
        ones = *p - '0';
        p++;
        if (end)
            (*end)++;
    }
    return ((thousands * 10 + hundreds) * 10 + tens) * 10 + ones;
}

/* isdigit as <ctype.h> has it without threads; with them it is a function */
#define IS_DIGIT(c) (MB_CUR_MAX > 1 ? _isctype(c, _DIGIT) : (_pctype[c] & _DIGIT))

/* the hundredths that stand behind a letter in the text */
#define PERCENT(value) \
    text++; \
    while (IS_DIGIT(*text)) \
        digits[i++] = *text++; \
    text--; \
    digits[i] = 0; \
    value = atoi(digits) * 0.01f

/* the size of a text on the screen; one: only its first line */
/* NONMATCHING: 17 of 377 instructions, size exact, only stack places and two scratch registers: scaleX and right, ownX and ownY have each other's place, and behind the letter 's' the original
   multiplies the value itself by ownX and a copy by ownY (0x40191 to 0x401b2). x moves on in each case of the switch as in sub_40FA0. Differential test: INCOMPLETE with seeds 1, 77 and 5303
   (75, 75 and 71% executed), 360 runs the same with each; 300 runs on made-up valid records the same, all of the code executed, 182 of 194 planted mistakes seen */
void sub_3FCF0(float *w, float *h, char *text, int one)
{
    LetterShape *shapes = SHAPES(g_font);
    WideGlyph *wide = g_font->wide;
    float x = 0.0f, right = 0.0f, bottom = 0.0f;
    int line = 0;
    float scaleX = dword_7E728C, scaleY = dword_7E7290, smallX = dword_7E7268, height = flt_7E7264, smallHeight = dword_7E727C;
    float ownX = scaleX, ownY = scaleY;
    int stop = 0;
    float y, raise = 0.0f;      /* never anything else */

    if (g_textUseSmallFont) {
        wide = g_fonts[g_textStyle->font].wide;
        shapes = SHAPES(&g_fonts[g_textStyle->font]);
    }
    if (!text || !*text) {
        *w = 0.0f;
        *h = 0.0f;
        return;
    }
    while (*text && !stop) {
        char c = *text;
        switch (c) {
        case '\t':
            x = (int)(x * (1.0f / 60.0f) + 1.0f) * 60.0f;
            break;
        case '\n':
            x = 0.0f;
            line++;
            stop = one;
            break;
        case 11:
            if (text[1] == 's' || text[1] == 'h' || text[1] == 'w') {
                char digits[16];
                int i = 0;
                float value;
                text++;
                if (*text == 'h') {
                    PERCENT(value);
                    scaleY = value * ownY;
                } else if (*text == 'w') {
                    PERCENT(value);
                    scaleX = value * ownX;
                } else if (*text == 's') {
                    PERCENT(value);
                    scaleX = value * ownX;
                    scaleY = value * ownY;
                }
            } else {
                float size;
                if (text[1] >= 'A' && text[1] <= 'Z') {
                    TextPicture *b;

                    text++;
                    b = &dword_4C8248[*text - 'A'];
                    size = b->size * (dword_79094C == 102 ? 20.0f : height);
                } else {
                    text++;
                    size = dword_79094C == 102 ? 20.0f : height;
                }
                x += size;
                if (x > right)
                    right = x;
                y = line * height + raise * (height * 0.5f) + size;
                if (y > bottom)
                    bottom = y;
            }
            break;
        default: {
            char letter = PLAIN(c);
            if (letter == ',' && g_textUseSmallFont) {
                sub_3FC90(text, &text);
                x += g_font->unk1C * smallX;
                y = line * smallHeight + raise * (smallHeight * 0.5f) + smallHeight;
                if (x > right)
                    right = x;
                if (y > bottom)
                    bottom = y;
            } else {
                LetterShape *shape;
                if (c & 0x80) {
                    if (letter == ' ') {
                        int accent = ACCENT(c);
                        if (accent >= 0)
                            shape = &shapes[wide[accent].letter - 32];
                        else
                            shape = shapes;
                    } else {
                        shape = &shapes[letter - 32];
                    }
                } else if (letter == '|') {
                    shape = &shapes[32];
                } else {
                    shape = &shapes[letter - 32];
                }
                if ((c & 0x80) && letter == ' ') {
                    int accent = ACCENT(c);
                    if (accent >= 0)
                        x += (shapes[wide[accent].letter - 32].w + wide[accent].width) * scaleX;
                } else if (g_textStyle->unk4 == 0 && dword_7E72D0 == 0) {
                    x += (float)(sub_3FAA0(text) + shape->w) * scaleX;
                } else {
                    Font *font = &g_fonts[g_textStyle->font];
                    switch (c) {
                    case '.':
                    case ':':
                        x += (font->dotWidth * font->unk1C + font->beforeDot) * scaleX;
                        break;
                    case '/':
                        x += (font->slashWidth * font->unk1C + font->beforeSlash) * scaleX;
                        break;
                    default:
                        x += font->unk1C * scaleX;
                        break;
                    }
                }
                if (x > right)
                    right = x;
                y = line * height + raise * (height * 0.5f) + (shape->h + shape->y) * scaleY;
                if (y > bottom)
                    bottom = y;
            }
            break;
        }
        }
        text++;
    }
    *w = right;
    *h = bottom;
}

/* the name of a button in front of a text */
void sub_40370(char *dst, char *src, int button)
{
    if (button != -1) {
        PadButton *b = &dword_4C8478[button];
        strcpy(dst, b->name);
        dst += strlen(b->name);
        *dst = ' ';
        strcpy(dst + 1, src);
    }
}

/* the next smaller style in which a text fits, or the style itself */
int sub_403D0(char *text, int style, float width)
{
    TextStyle *own = &g_textStyles[style];
    int i = style;
    float w, h, ownHeight;

    textSetFont(style);
    sub_3FCF0(&w, &ownHeight, text, 0);
    if (!(width >= w)) {
        do {
            do {
                i = (i + 29) % 30;
            } while (g_textStyles[i].font < own->font);
            if (i == style) {
                textSetFont(style);
                return style;
            }
            textSetFont(i);
            sub_3FCF0(&w, &h, text, 0);
        } while (w > width || h > ownHeight);
        return i;
    }
    return style;
}

/* loads the fonts of this mode and sets everything back */
void sub_404E0(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (sub_3F800((int *)&g_fonts[i]))
            g_fonts[i].texture = texGetId(g_fonts[i].pad0[0]);
    }
    dword_7E72D0 = 0;
    dword_7E7278 = 1;
    dword_7E7284 = 0;
    dword_7E7270 = 1.0f;
    dword_7E7280 = 1.0f;
    dword_7E7274 = 1.0f;
    dword_7E726C = 1.0f;
    textSetFont(21);
    dword_7E7260 = 0;
    g_textUseSmallFont = 0;
}

void sub_405B0(void) { sub_404E0(); }

/* the letters of a text; a picture counts as one */
int sub_40650(char *text)
{
    int n;

    if (g_textUseSmallFont) {
        for (n = 0; *text; n++, text++) {
            if (*text == ',') {
                char *end = text;
                sub_3FC90(text, &end);
            }
        }
        return n;
    }
    return strlen(text);
}

/* the text from letter n on */
char *sub_406A0(char *text, int n)
{
    if (g_textUseSmallFont) {
        while (*text && n > 0) {
            if (*text == ',') {
                char *end = text;
                sub_3FC90(text, &end);
            }
            text++;
            n--;
        }
        return text;
    }
    return text + n;
}

/* where a line starts: at x, or with its middle or its end there */
float sub_40740(char *text, float x, float width)
{
    float w, h;

    switch (dword_7E7260) {
    case 1:
        sub_3FCF0(&w, &h, text, 1);
        return x - w * 0.5f;
    case 2:
        sub_3FCF0(&w, &h, text, 1);
        return x - w;
    }
    return x;
}

float textWidth(char *text)
{
    float w, h;
    sub_3FCF0(&w, &h, text, 0);
    return w;
}

float textWidthFont1(char *text)
{
    float w, h;
    sub_3FCF0(&w, &h, text, 1);
    return w;
}

float textHeight(char *text)
{
    float w, h;
    sub_3FCF0(&w, &h, text, 0);
    return h;
}

void textSizeInt(int *outW, int *outH, char *text)
{
    float w, h;
    sub_3FCF0(&w, &h, text, 0);
    *outW = (int)w;
    *outH = (int)h;
}

/* word wrap into a static buffer; width 0 leaves the text alone */
char *textWrap(char *text, float width)
{
    if (0.0f == width)
        return text;
    sub_40C10(text, width, byte_6B8BD8);
    return byte_6B8BD8;
}

/* how much a text has to shrink to fit into so many lines */
float sub_407B0(char *text, float width, int lines)
{
    float most = 0.0f;
    int at = 0, i;

    for (i = 0; i < lines; i++) {
        char line[256];
        float w;
        int n, before, after, end;

        line[0] = 0;
        n = 0;
        w = 0.0f;
        while (width > w && text[at]) {
            line[n] = text[at];
            at++;
            n++;
            line[n] = 0;
            w = textWidth(line);
        }
        before = at;
        after = at;
        end = n;
        while (text[before] != ' ' && before)
            before--;
        while (text[after] != ' ' && text[after])
            line[end++] = text[after++];
        line[end] = 0;
        if (at - before >= after - at) {
            if (!(textWidth(line) > width * 1.25f))
                before = 0;
        }
        if (before > 0) {
            line[before - at + n] = 0;
            at = before;
        } else {
            at = after;
            if (text[after])
                at++;
        }
        w = textWidth(line);
        if (w > most)
            most = w;
    }
    if (most > 0.0f)
        most = width / most;
    else
        most = 1.0f;
    if (most > 1.0f)
        most = 1.0f;
    return most;
}

/* makes the text narrower until it fits into so many lines */
void sub_40970(char *text, float width, int lines)
{
    float old = dword_7E7270;
    float scale = sub_407B0(text, width, lines);

    if (dword_7E7270 * scale < old) {
        dword_7E7270 = dword_7E7270 * scale;
        textUpdateScale();
    }
}

/* the factor that makes a text fit a width; grow: also above 1 */
float sub_409D0(char *text, float width, int grow)
{
    float w, h;

    sub_3FCF0(&w, &h, text, 0);
    if (w > 0.0f && width > 0.0f) {
        float scale = width / w;
        if (grow || scale < 1.0f)
            return scale;
    }
    return 1.0f;
}

/* sets that factor, for the height as well unless keepHeight */
static __inline void scaleBy(float x, float y)
{
    dword_7E7270 *= x;
    dword_7E7280 *= y;
}

void sub_40A40(char *text, float width, int grow, int keepHeight)
{
    float w, h;

    sub_3FCF0(&w, &h, text, 0);
    if (w > 0.0f && width > 0.0f) {
        float scale = width / w;
        if ((grow || scale < 1.0f) && (scale < 1.0f || scale > 1.0f)) {
            scaleBy(scale, keepHeight ? 1.0f : scale);
            textUpdateScale();
        }
    }
}

void sub_40AD0(char *text, float width, int grow)
{
    float w, h;

    sub_3FCF0(&w, &h, text, 0);
    if (w > 0.0f && width > 0.0f) {
        float scale = width / w;
        if ((grow || scale < 1.0f) && (scale < 1.0f || scale > 1.0f)) {
            dword_7E7270 *= scale;
            dword_7E7280 *= scale;
            textUpdateScale();
        }
    }
}

/* cuts a text to a width and ends it with three dots */
void sub_40B60(char *text, char *out, float width)
{
    int length, i, n;
    float w, h;

    strcpy(out, text);
    length = strlen(out);
    for (i = length; i >= 0; i--) {
        sub_3FCF0(&w, &h, out, 0);
        if (!(w > width))
            break;
        out[i] = 0;
    }
    if (i >= 0 && i < length) {
        for (n = length - i; i >= 0; n++) {
            if (n >= 3)
                break;
            out[i] = 0;
            i--;
        }
        if (i >= 0 && length >= i + 3) {
            out[i] = '.';
            i++;
            out[i] = '.';
            i++;
            out[i] = '.';
            out[i + 1] = 0;
        }
    }
}

/* breaks a text into lines of a width */
void sub_40C10(char *text, float width, char *out)
{
    char word[500];
    char *p = out, *start = out;
    float x = 0.0f, w;
    int n, end, fits, next;

    *out = 0;
    if (width == 0.0f) {
        strcpy(out, text);
        return;
    }
    while (*text) {
        n = 0;
        end = 0;
        if (*text != '\n') {
            if (*text != ' ') {
                fits = -1;
                do {
                    char c = text[n];
                    if (g_textUseSmallFont && c == ',') {
                        word[n++] = c;
                        while ((c = text[n]) != 0) {
                            if (c - '0' < 0 || c - '0' >= 10)
                                break;
                            word[n] = c;
                            n++;
                        }
                        end = 1;
                        if (c && c == ',' && ((next = sub_3FC90(&text[n], 0)) == 178 || next == 184))
                            end = 0;
                        else
                            word[n] = 0;
                    } else {
                        if (c == 0) {
                            end = 1;
                        } else if (c == 11) {
                            word[n] = c;
                            n++;
                            word[n] = text[n];
                            n++;
                        } else if (c == ' ' || c == '\n') {
                            end = 1;
                        } else {
                            word[n++] = c;
                        }
                        word[n] = 0;
                        if (!end && dword_7E7278) {
                            w = textWidth(word);
                            if (w + x > width && fits == -1)
                                fits = n - 1;
                            if (w > width && fits >= 1) {
                                n = fits;
                                end = 2;
                            }
                        }
                    }
                    if (n >= 499)
                        word[n - 1] = 0;
                } while (!end);
            } else {
                word[0] = ' ';
                word[1] = 0;
                n = 1;
            }
        } else {
            *p++ = '\n';
            text++;
            x = 0.0f;
            *p = 0;
            start = p;
            word[0] = 0;
            n = 0;
        }
        if (end == 2) {
            while (n) {
                *p++ = *text++;
                n--;
            }
            *p++ = '\n';
            x = 0.0f;
            start = p;
        } else {
            w = textWidth(word);
            if (w + x > width) {
                while (p >= out + 1 && p[-1] == ' ' && !dword_7E7284)
                    p--;
                if (p != start)
                    *p++ = '\n';
                x = 0.0f;
                start = p;
                if (n == 1 && word[0] == ' ' && !dword_7E7284) {
                    text++;
                    n = 0;
                }
            }
            while (n) {
                *p++ = *text++;
                n--;
            }
        }
        *p = 0;
        if (end != 2) {
            w = textWidth(word);
            x += w;
        }
    }
    *p = 0;
}

/* the lines of a text */
float sub_40F30(char *text, float width)
{
    float lines;

    if (!text || !*text)
        return 0.0f;
    lines = 1.0f;
    if (width > 0.0f)
        text = textWrap(text, width);
    while (*text) {
        if (*text == '\n')
            lines += 1.0f;
        text++;
    }
    return lines;
}

/* the scale at which a text needs no more than so many lines */
float sub_42320(char *text, float width, int lines)
{
    int needed = (int)sub_40F30(text, width);
    int tries = 4;

    if (needed > lines) {
        float scale = (float)(lines / needed), last = scale;
        dword_7E7270 = scale;
        dword_7E7280 = scale;
        dword_7E7274 = 1.0f;
        textUpdateScale();
        while (lines >= sub_40F30(text, width) && tries > 0) {
            last = scale;
            scale *= 1.15f;
            tries--;
        }
        dword_7E7270 = 1.0f;
        dword_7E7280 = 1.0f;
        dword_7E7274 = 1.0f;
        textUpdateScale();
        return last;
    }
    return 1.0f;
}

void sub_42420(char *text, float width, int lines)
{
    float scale = sub_42320(text, width, lines);

    if (scale < 1.0f || scale > 1.0f) {
        dword_7E7270 *= scale;
        dword_7E7280 *= scale;
        textUpdateScale();
    }
}

/* a text with a shadow */
void sub_42130(float x, float y, char *text, unsigned int colour, unsigned int shadow)
{
    sub_41DC0(x + 2.0f, y + 2.0f, text, shadow);
    sub_41DC0(x, y, text, colour);
}

/* drawing a text letter by letter; sub_40FA0 calls a function for each letter */
typedef struct Letter {         /* 68 bytes */
    unsigned int colour;        /* 0x00 */
    float inTop, inBottom, outTop, outBottom;   /* 0x04 heights where the text appears and disappears, sub_561C0 */
    int   fades;                /* 0x14 */
    float x0, y0, x1, y1;       /* 0x18 */
    int   u0, v0, u1, v1;       /* 0x28 */
    char  unk38;                /* 0x38 the letter, or the number of the picture */
    int   unk3C;                /* 0x3C the texture */
    int   unk40;                /* 0x40 it keeps its own colour (a picture?) */
} Letter;

extern int dword_7E72A0[];      /* pictures of the buttons */
extern int dword_6B8400;        /* an outline is being drawn */

void sub_40FA0(float *x, float *y, float width, char *text, void (*draw)(Letter *), Letter *letter);

#define VISIBLE(l) ((l)->x0 < dword_4E8CF0 && (l)->y0 < dword_4E8CF4 && (l)->x1 > 0.0f && (l)->y1 > 0.0f)

void sub_40260(Letter *l)
{
    if (VISIBLE(l))
        sub_1B7B0(l->x0, l->y0, l->x1, l->y1, l->u0, l->v0, l->u1, l->v1, l->colour);
}

void sub_402D0(Letter *l)
{
    if (VISIBLE(l)) {
        unsigned int alpha = l->colour & 0xFF, colour;
        if (l->unk40)
            colour = 0x7F7F7F00;
        else
            colour = l->colour & 0xFFFFFF00;
        sub_561C0(l->x0, l->y0, l->x1, l->y1, l->u0, l->v0, l->u1, l->v1, colour | alpha, l->inTop, l->inBottom, l->outTop, l->outBottom);
    }
}


/* goes through a text, a letter at a time: sizes in per cent and pictures behind a 11, accents as pictures of their own. x and y go on with it */
void sub_40FA0(float *x, float *y, float width, char *text, void (*draw)(Letter *), Letter *letter)
{
    LetterShape *shapes = SHAPES(g_font);
    float left = *x;
    float scaleX = dword_7E728C, scaleY = dword_7E7290, smallX = dword_7E7268, height = flt_7E7264, smallHeight = dword_7E727C;
    WideGlyph *wide = g_font->wide;
    float ownX = scaleX, ownY = scaleY;
    int texture = -1;
    float start, atX, atY;

    if (g_textUseSmallFont) {
        texture = g_font->texture;
        sub_1ED50(texture);
        shapes = SHAPES(&g_fonts[g_textStyle->font]);
        wide = g_fonts[g_textStyle->font].wide;
    }
    if (!text)
        return;
    if (width > 0.0f)
        text = textWrap(text, width);
    atX = start = sub_40740(text, left, width);
    atY = *y;
    sub_1ED50(g_font->texture);
    while (*text) {
        char c = *text;
        float w;

        if (c == '\t') {
            atX = (int)((atX - left) * (1.0f / 60.0f) + 1.0f) * 60.0f + left;
            text++;
            continue;
        } else if (c == '\n') {
            text++;
            atX = start = sub_40740(text, left, width);
            atY += smallHeight;
            continue;
        } else if (letter->fades && letter->inTop - smallHeight > atY || letter->fades && atY > letter->outBottom + smallHeight) {
            text++;
            continue;
        } else if (c == 11) {
            c = *++text;
            if (c > '0' && c < '=') {
                int button = c - '1';

                if (button < 12) {
                    int picture = dword_7E72A0[button];
                    float h = dword_79094C == 102 ? 20.0f : height;

                    w = dword_4C0460 * h;

                    if (!dword_6B8400) {
                        sub_1ED50(picture);
                        letter->u0 = 0;
                        letter->v0 = 0;
                        letter->x0 = atX;
                        letter->x1 = w + atX;
                        letter->y0 = atY;
                        letter->y1 = h + atY;
                        letter->u1 = g_texTable->info[picture].width << 4;
                        letter->v1 = g_texTable->info[picture].height << 4;
                        letter->unk38 = button;
                        letter->unk3C = picture;
                        letter->unk40 = 1;
                        draw(letter);
                    }
                    sub_1ED50(g_font->texture);
                    atX += w;
                }
            } else if (c >= 'A' && c <= 'Z') {
                int n = c - 'A';
                TextPicture *p = &dword_4C8248[n];
                int picture = p->texture;
                float h;

                if (g_language && p->others)
                    picture = p->others[g_language - 1];
                picture = texGetId(picture);
                h = p->size * height;
                w = dword_4C0460 * h;
                if (picture > -1) {
                    TexInfo *t = &g_texTable->info[picture];
                    int size = t->height;
                    int frames = (g_texTable->info[picture].width >> p->shift) / size;
                    int u = ((dword_7497B0 >> p->speed) % frames * p->step + p->first) * size;

                    if (!dword_6B8400) {
                        sub_1ED50(picture);
                        letter->x0 = atX;
                        letter->x1 = w + atX;
                        letter->y0 = atY;
                        letter->y1 = h + atY;
                        letter->u0 = u << 4;
                        letter->v0 = 0;
                        letter->u1 = (u + size) << 4;
                        letter->v1 = size << 4;
                        letter->unk38 = n;
                        letter->unk3C = picture;
                        letter->unk40 = 1;
                        draw(letter);
                    }
                }
                sub_1ED50(g_font->texture);
                atX += h;
            } else {
                char digits[16];
                int i = 0;
                float value;

                if (*text == 'h') {
                    PERCENT(value);
                    scaleY = value * ownY;
                } else if (*text == 'w') {
                    PERCENT(value);
                    scaleX = value * ownX;
                } else if (*text == 's') {
                    PERCENT(value);
                    scaleY = value * ownY;
                    scaleX = value * ownX;
                }
            }
        } else {
            float advance = 0.0f;
            char plain = PLAIN(c);
            LetterShape *shape = &shapes[plain - 32];

            if (plain == ',' && g_textUseSmallFont) {
                int n = sub_3FC90(text, &text);
                int page = n / 256;
                int picture = g_fonts[page + 2].texture;
                int u, v;

                if (picture != texture) {
                    sub_1ED50(picture);
                    texture = picture;
                }
                u = n % 16 * 16;
                v = (n - page * 256) / 16 * 16;
                advance = g_font->unk1C * smallX;
                letter->x0 = atX;
                letter->x1 = advance + atX;
                letter->y0 = atY;
                letter->y1 = atY + smallHeight;
                letter->u0 = u << 4;
                letter->v0 = v << 4;
                letter->u1 = (u << 4) + 248;
                letter->v1 = (v + 16) << 4;
                letter->unk38 = ',';
                letter->unk3C = texture;
                letter->unk40 = 0;
                draw(letter);
            } else {
                if (g_textUseSmallFont) {
                    int page = g_fonts[g_textStyle->font].texture;

                    if (page != texture) {
                        sub_1ED50(page);
                        texture = page;
                    }
                }
                if (plain != ' ' && plain != '|') {
                    if (!g_textStyle->unk4 && !dword_7E72D0) {
                        advance = (float)(sub_3FAA0(text) + shape->w) * scaleX;
                    } else {
                        Font *font = &g_fonts[g_textStyle->font];

                        switch (plain) {
                        case '.':
                        case ':':
                            atX += font->beforeDot * scaleX;
                            advance = font->dotWidth * font->unk1C * scaleX;
                            break;
                        case '/':
                            atX += font->beforeSlash * scaleX;
                            advance = font->slashWidth * font->unk1C * scaleX;
                            break;
                        case '1': {
                            float space = font->beforeOne * scaleX;

                            atX += space;
                            advance = font->unk1C * scaleX - space;
                            break;
                        }
                        default:
                            advance = font->unk1C * scaleX;
                            break;
                        }
                    }
                    if (scaleY > ownY - 0.01f && scaleY < ownY + 0.01f) {
                        letter->x0 = atX;
                        letter->x1 = shape->w * scaleX + atX;
                        letter->y0 = shape->y * scaleY + atY;
                        letter->y1 = (shape->h + shape->y) * scaleY + atY;
                        letter->u0 = shape->u << 4;
                        letter->v0 = shape->v << 4;
                        letter->u1 = (shape->u + shape->w) << 4;
                        letter->v1 = (shape->v + shape->h) << 4;
                        letter->unk3C = texture;
                        letter->unk38 = plain;
                        letter->unk40 = 0;
                        draw(letter);
                    } else {
                        /* another size stands on the same line: on the lower edge of an 'a' */
                        float base = (shapes['a' - 32].h + shapes['a' - 32].y) * ownY;
                        float below = ((shape->h + shape->y) * ownY - base) * scaleY;

                        letter->x0 = atX;
                        letter->x1 = shape->w * scaleX + atX;
                        letter->y0 = base - shape->h * scaleY + below + atY;
                        letter->y1 = below + base + atY;
                        letter->u0 = shape->u << 4;
                        letter->v0 = shape->v << 4;
                        letter->u1 = (shape->u + shape->w) << 4;
                        letter->v1 = (shape->v + shape->h) << 4;
                        letter->unk3C = texture;
                        letter->unk38 = plain;
                        letter->unk40 = 0;
                        draw(letter);
                    }
                } else if (*text & 0x80) {
                    int accent = ACCENT(*text);

                    if (accent >= 0)
                        advance = (shapes[wide[accent].letter - 32].w + wide[accent].width) * scaleX;
                } else if (!g_textStyle->unk4 && !dword_7E72D0) {
                    advance = (float)(sub_3FAA0(text) + shape->w) * scaleX;
                } else {
                    advance = g_font->unk1C * scaleX;
                }
                if ((*text & 0x80) && byte_4C90C0[*text & 0x7F]) {
                    int number = ACCENT(*text);
                    LetterShape *mark = &shapes[wide[number].letter - 32];
                    float top = mark->y;
                    int right = wide[number].right;
                    int down = wide[number].down;
                    int w = shape->w;
                    int h = mark->h;
                    int u0, v0, u1, v1, i;
                    float x0, y0, x1, y1;

                    if (plain == ' ') {
                        w = mark->w;
                        h = mark->h;
                    } else if (plain == 'i') {
                        right -= 2;
                        w++;
                    } else if (plain >= 'A' && plain <= 'Z') {
                        down -= 7;
                    }
                    u0 = mark->u * 16;
                    v0 = mark->v * 16;
                    u1 = (mark->u + mark->w) * 16;
                    v1 = (mark->v + mark->h) * 16;
                    x0 = right * scaleX + atX;
                    y0 = (down + top) * scaleY + atY;
                    x1 = (wide[number].right + w) * wide[number].scaleX * scaleX + atX;
                    y1 = ((down + h) + top) * wide[number].scaleY * scaleY + atY;
                    for (i = 0; i < wide[number].count; i++) {
                        float gap = (float)wide[number].gap;
                        int step = (int)(x1 - x0 + gap);

                        letter->x0 = x0;
                        letter->x1 = x1;
                        letter->y0 = y0;
                        letter->y1 = y1;
                        letter->u0 = wide[number].turned ? u1 : u0;
                        letter->v0 = v0;
                        letter->u1 = wide[number].turned ? u0 : u1;
                        letter->v1 = v1;
                        letter->unk38 = plain;
                        letter->unk3C = texture;
                        letter->unk40 = 0;
                        draw(letter);
                        x0 += step;
                        x1 += step;
                    }
                }
            }
            atX += advance;
        }
        text++;
    }
    if (dword_7E7260 == 2)
        *x = start;
    else
        *x = atX;
    *y = atY;
}

/* x and y go on with the text */
static __forceinline void drawText(float *x, float *y, char *text, unsigned int colour)
{
    int old = sub_19650(12);
    Letter letter;
    letter.colour = colour;
    letter.fades = 0;
    sub_40FA0(x, y, 0.0f, text, sub_40260, &letter);
    sub_19650(old);
}

void sub_41CD0(float *x, float *y, char *text, unsigned int colour)
{
    drawText(x, y, text, colour);
}

/* text that fades in and out at the given heights */
void sub_41D20(float x, float y, float z, char *text, unsigned int colour, float inTop, float inBottom, float outTop, float outBottom)
{
    int old = sub_19650(12);
    {
    float atX = x, atY = y;
    Letter letter;
    letter.colour = colour;
    letter.inTop = inTop;
    letter.inBottom = inBottom;
    letter.outTop = outTop;
    letter.outBottom = outBottom;
    letter.fades = 1;
    sub_40FA0(&atX, &atY, z, text, sub_402D0, &letter);
    }
    sub_19650(old);
}

/* the same with one place for the whole text */
void sub_41DC0(float x, float y, char *text, unsigned int colour)
{
    float atX = x, atY = y;
    drawText(&atX, &atY, text, colour);
}

/* text with an outline */
void sub_41E30(float x, float y, char *text, unsigned int colour, unsigned int outline)
{
    float atX, atY;
    dword_6B8400 = 1;
    atX = x - 2.0f;
    atY = y;
    drawText(&atX, &atY, text, outline);
    atX = x;
    atY = y - 1.0f;
    drawText(&atX, &atY, text, outline);
    atX = x + 2.0f;
    atY = y;
    drawText(&atX, &atY, text, outline);
    atX = x;
    atY = y + 1.0f;
    drawText(&atX, &atY, text, outline);
    dword_6B8400 = 0;
    atX = x;
    atY = y;
    drawText(&atX, &atY, text, colour);
}

/* the same for text that fades in and out */
void sub_42010(float x, float y, float z, char *text, unsigned int colour, unsigned int outline, float inTop, float inBottom, float outTop, float outBottom)
{
    dword_6B8400 = 1;
    sub_41D20(x - 2.0f, y, z, text, outline, inTop, inBottom, outTop, outBottom);
    sub_41D20(x, y - 1.0f, z, text, outline, inTop, inBottom, outTop, outBottom);
    sub_41D20(x + 2.0f, y, z, text, outline, inTop, inBottom, outTop, outBottom);
    sub_41D20(x, y + 1.0f, z, text, outline, inTop, inBottom, outTop, outBottom);
    dword_6B8400 = 0;
    sub_41D20(x, y, z, text, colour, inTop, inBottom, outTop, outBottom);
}

/* white text with a soft dark edge, and once more in its colour one line below */
static __forceinline void drawTextAt(float x, float y, char *text, unsigned int colour)
{
    float atX = x, atY = y;
    drawText(&atX, &atY, text, colour);
}

void sub_42190(float x, float y, char *text, unsigned int colour, int alpha)
{
    int dx, dy;
    if (alpha <= 0)
        return;
    for (dx = -1; dx <= 1; dx++) {
        for (dy = -1; dy <= 2; dy++) {
            if (dx == 0 && dy == 0)
                dy = 1;
            else {
            drawTextAt(x + dx, y + dy, text, (alpha / 2) & 0xFF);
            }
        }
    }
    drawTextAt(x, y, text, (alpha & 0xFF) | 0x7F7F7F00);
    drawTextAt(x, y + 1.0f, text, (alpha / 2) | (colour & 0xFFFFFF00));
}

void sub_42490(int *x, int *y, char *text, unsigned int colour)
{
    float atX = (float)*x, atY = (float)*y;
    drawText(&atX, &atY, text, colour);
    *x = (int)atX;
    *y = (int)atY;
}
