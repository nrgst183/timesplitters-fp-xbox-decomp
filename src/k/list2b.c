/* 0x2B2390 */
#include "actors.h"
#include "level.h"
#include "chrcalls.h"


/* 0 if one of the listed props has flag 1 */
int sub_2B2390(void)
{
    int i;
    for (i = 0; i < sub_15BE50(); i++)
        if (sub_15BE60(i)->prop->flags & 1)
            return 0;
    return 1;
}
