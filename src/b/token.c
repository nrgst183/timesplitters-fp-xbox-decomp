/* Words, numbers and quoted strings out of a text. # and // begin a comment. */
#include <string.h>

#include "token.h"

int sub_63BF0(Tokens *t) { return t->pos == t->end; }

int sub_63C00(Tokens *t, char *word)
{
    return strcmp(t->token, word) == 0;
}

void sub_63C60(Tokens *t, char *text, int size)
{
    t->pos = text;
    t->end = text + size;
}

static __inline char nextChar(Tokens *t)
{
    char c = *t->pos;
    if (t->pos < t->end)
        t->pos++;
    return c;
}

static __inline void addChar(Tokens *t, char c)
{
    if (t->length < 127) {
        t->text[t->length] = c;
        t->length++;
    }
}

#define IS_DIGIT(c) ((c) >= '0' && (c) <= '9')
#define IS_LETTER(c) (((c) >= 'a' && (c) <= 'z') || ((c) >= 'A' && (c) <= 'Z'))

static Tokens *sub_63C80(Tokens *t)
{
    char c = nextChar(t);
    t->length = 0;
    while (t->pos != t->end && (c == ' ' || c == '\t' || c == '\n' || c == '\r'))
        c = nextChar(t);
    if (c == '#' || (c == '/' && *t->pos == '/')) {
        do
            c = nextChar(t);
        while (c != '\n' && t->pos != t->end);
        c = nextChar(t);
    }
    if (t->pos != t->end) {
        if (c == '"') {
            while ((c = nextChar(t)) != '"')
                addChar(t, c);
        } else {
            int n;
            char *text = t->text;
            *text = c;
            n = ++t->length;
            if (IS_DIGIT(c) || c == '-' || c == '.') {
                int exponent = 0;
                while (t->pos != t->end) {
                    c = *t->pos;
                    if (!(IS_DIGIT(c) || c == 'e' || c == '.' || (exponent && (c == '+' || c == '-'))))
                        break;
                    exponent = c == 'e';
                    nextChar(t);
                    if (n < 127) {
                        text[n] = c;
                        n = ++t->length;
                    }
                }
            } else if (IS_LETTER(c)) {
                while (t->pos != t->end) {
                    c = *t->pos;
                    if (!(IS_DIGIT(c) || IS_LETTER(c)))
                        break;
                    nextChar(t);
                    if (n < 127) {
                        text[n] = c;
                        n = ++t->length;
                    }
                }
            }
        }
    }
    addChar(t, 0);
    return t;
}

char *sub_63E70(Tokens *t)
{
    t = sub_63C80(t);
    return strcpy(t->token, t->text);
}
