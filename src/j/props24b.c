#include "j.h"
#include "actors.h"

/* the turret with the given name; all callers in the original use the result as a Unit, sub_370EA0 even makes one up */
Unit *propDataByName(int name)
{
    Prop *p = propFindByName(name);
    if (p)
        return p->unit;
    return 0;
}
