#include <string.h>

/* replace everything from the first occurrence of `find` with `with` */
void strReplaceTail(char *str, char *find, char *with)
{
    char *p = strstr(str, find);
    if (p)
        strcpy(p, with);
}
