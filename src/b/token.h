#ifndef TOKEN_H
#define TOKEN_H
/* words out of a text, src/b/token.c */
typedef struct Tokens {
    char *pos;                  /* 0x00 */
    char *end;                  /* 0x04 */
    char  token[128];           /* 0x08 the last token */
    char  text[128];            /* 0x88 the one being read */
    int   length;               /* 0x108 */
} Tokens;

int   sub_63BF0(Tokens *t);                         /* at the end */
int   sub_63C00(Tokens *t, char *word);             /* is that the last token? */
void  sub_63C60(Tokens *t, char *text, int size);
char *sub_63E70(Tokens *t);                         /* the next one */
#endif
