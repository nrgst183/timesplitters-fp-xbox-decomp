#ifndef FESL_TAGFIELD_H
#define FESL_TAGFIELD_H
/* tagfield.c: a message is a text of fields, NAME=value, one to a line. C.
   A record is such a text with room for size characters; a value is what stands behind the = (0x3B9AF0 finds it). What fails gives -1 */
#include "../types.h"
#ifdef __cplusplus
extern "C" {
#endif
int   sub_3B98C0(char *record, int size, const char *field);                                    /* puts a whole field in, instead of the old one; "~..." always behind the last */
char *sub_3B9AF0(const char *record, const char *name);                                         /* the value of a field, 0 when there is none */
int   sub_3B9BC0(char *record, const char *name);                                               /* takes a field out */
int   sub_3B9C40(char *record, int size, const char *name, int value);                          /* a number */
int   sub_3B9D00(char *record, int size, const char *name, const char *value);                  /* a text; special characters as %xx */
int   sub_3B9E40(char *record, int size, const char *name, const void *value, int length);    /* bytes, as $ and hex digits */
int   sub_3B9F00(const char *value, int missing);                                               /* reads a number */
int   sub_3B9F50(const char *value, char *out, int size, const char *missing, int index, int divider);  /* reads one text of several with a character between them */
int   sub_3BA0E0(const char *value, char *out, int size, const char *missing);                  /* reads a text; its length only when out is 0 */
void  sub_3BA270(int length, const char *in, char *out);                                        /* bytes to base 64 */
int   sub_3BA3C0(int length, const char *in, char *out);                                        /* and back; 0 when it is none */
#ifdef __cplusplus
}
#endif
#endif
