#ifndef TEXT_H
#define TEXT_H
/* localised text and fonts */

char *sub_3D7B0(int textId);                                /* localised text */
void sub_3D7F0(char *dst, char *format, char *types, ...);
int textSetFont(int style);

extern int g_language;                                      /* 1 = French */

void textSetScale(float x, float y, float line);
int sub_3FA70(int v);
char *textToUpper(char *text);
float textWidth(char *text);                                /* width */
float textHeight(char *text);                               /* height */
int sub_40650(char *text);
void sub_40A40(char *text, float width, int, int);
char *textWrap(char *text, float width);
void sub_41DC0(float x, float y, char *text, unsigned int colour);
void sub_41E30(float x, float y, char *text, unsigned int, unsigned int);
void sub_42490(int *x, int *y, char *text, unsigned int colour);

extern float flt_7E7264;                                    /* height of a line of text */
void sub_42130(float x, float y, char *text, unsigned int colour, unsigned int shadow);
int parseToken(char **cursor, char *token);

void sub_41CD0(float *x, float *y, char *text, unsigned int colour);
void sub_42190(float x, float y, char *text, unsigned int colour, int shadow);
int sub_350C60(void);

void sub_7C0E0(char *out, int size, int n, char *text, int flags);/* a number with its unit */
void sub_42420(char *text, float width, int);
void sub_40AD0(char *text, float width, int);

extern char off_4777DC[];
extern char *off_4CA9B4;
void sub_19FC0(int *left, int *top, int *right, int *bottom);
void sub_3FCF0(float *w, float *h, char *text, int font);
void sub_40970(char *text, float width, int lines);
char *utf8ToLatin1(unsigned char *src, char *dst);
#endif
