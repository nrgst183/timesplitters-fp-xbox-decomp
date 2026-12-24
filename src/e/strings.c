/* flags: /ML */
/* ctype.h only defines the inline isspace() without _MT, and parseToken has it inline */
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "text.h"

extern unsigned char unk_749168[512];
extern char unk_749368[];

/* UTF-8 to Latin-1; characters above U+00FF are dropped */
char *utf8ToLatin1(unsigned char *src, char *dst)
{
    int i;
    char *d = dst;
    unsigned char c;unsigned char h;
    for (i = 0; src[i]; i++) {
        c = src[i];
        if (c < 0x80) {
            if (c != '\r')
                *d++ = c;
        } else if (c == 0xC2) {
            *d++ = src[++i];
        } else if (c == 0xC3) {
            *d++ = src[++i] + 0x40;
        } else if ((h = c >> 4) == 12 || h == 13) {
            i++;
        } else if (h == 14) {
            i += 2;
        } else if ((c & 0xF) < 8) {
            i += 3;
        } else if ((c & 0xF) < 12) {
            i += 4;
        } else {
            i += 5;
        }
    }
    *d = 0;
    return dst;
}

/* Latin-1 to UTF-8, into a static buffer */
unsigned char *latin1ToUtf8(unsigned char *src)
{
    int i;
    unsigned char *d = unk_749168;
    int n = 0;
    if (!src)
        return 0;
    for (i = 0; src[i]; i++) {
        if (src[i] < 0x80) {
            *d++ = src[i];
        } else if (src[i] < 0xC0) {
            *d++ = 0xC2;
            if (++n >= 512)
                return unk_749168;
            *d++ = src[i];
        } else {
            *d++ = 0xC3;
            if (++n >= 512)
                return unk_749168;
            *d++ = src[i] - 0x40;
        }
        if (++n >= 512)
            return unk_749168;
    }
    *d = 0;
    return unk_749168;
}

/* read the next whitespace-delimited token and advance *cursor; returns its length or -1 */
int parseToken(char **cursor, char *token)
{
    int n;
    while (isspace(*(unsigned char *)*cursor))
        (*cursor)++;
    n = sscanf(*cursor, "%s", token);
    if (n == EOF || n < 1)
        return -1;
    n = strlen(token);
    *cursor += n;
    return n;
}

/* read the next integer token, -1 on failure */
int parseInt(char **cursor)
{
    char *end;
    char token[1024];
    int value;
    if (parseToken(cursor, token) <= -1)
        return -1;
    value = strtol(token, &end, 10);
    if (end == token)
        value = -1;
    return value;
}

/* printf into a static buffer */
char *strFormat(char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsprintf(unk_749368, format, args);
    return unk_749368;
}
