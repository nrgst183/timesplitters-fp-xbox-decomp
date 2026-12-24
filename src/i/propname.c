/* props by four character id: single names and groups, 0x23FE50 - 0x23FFA0 and on into 0x240000 */
#include "i.h"
#include "actors.h"
#include "level.h"




void propNamesClear(void)
{
    int i;
    for (i = 0; i < 250; i++) {
        dword_75DAF0[i].prop = 0;
        dword_75DAF0[i].name = 0;
        dword_75DAF0[i].next = 0;
    }
    dword_75D318 = 0;
    dword_75EA90 = 0;
}

void propGroupsClear(void)
{
    int i;
    for (i = 0; i < 150; i++) {
        dword_75CE68[i].name = -1;
        dword_75CE68[i].first = 0;
    }
    for (i = 0; i < 250; i++) {
        dword_75D320[i].prop = 0;
        dword_75D320[i].next = 0;
    }
    dword_75CE60 = 0;
    dword_75CE64 = 0;
}

int propNameAlloc(void)
{
    int used = dword_75EA90;
    int i;
    for (i = used; i < 250; i++)
        if (!dword_75DAF0[i].prop)
            goto found;
    for (i = 0; i < used; i++)
        if (!dword_75DAF0[i].prop)
            goto found;
    return -1;
found:
    dword_75EA90 = used + 1;
    return i;
}

/* the prop a handle refers to; the top ten bits are the array index */
static __inline Prop *propFromHandle(unsigned int *handle)
{
    Prop *prop;
    if (!*handle)
        return 0;
    prop = &g_props[*handle >> 22];
    if (prop->id != *handle) {
        *handle = 0;
        return 0;
    }
    return prop;
}

Prop *propFindByName(int name)
{
    NamedProp *p;
    for (p = dword_75D318; p; p = p->next) {
        if (p->name == name)
            break;
        if (p->name > name)
            return 0;
    }
    return p ? propFromHandle(&p->prop) : 0;
}

int propNameIndex(unsigned int name)
{
    NamedProp *p;
    for (p = dword_75D318; p; p = p->next) {
        if ((unsigned int)p->name == name)
            return p - dword_75DAF0;
        if ((unsigned int)p->name > name)
            break;
    }
    return -1;
}
