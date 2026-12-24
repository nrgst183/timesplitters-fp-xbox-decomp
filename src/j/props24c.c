/* props by name: adding and removing, 0x23FFA0 - 0x2404D0 */
#include "j.h"
#include "level.h"
#include "actors.h"
#include "game.h"



int propNameAlloc(void);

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

/* fills a list with the props of a group */
int propGroupList(int name, Prop **out, int max)
{
    int count = 0;
    int i;
    PropGroup *g;
    GroupLink *l;
    for (i = 0; i < 150; i++) {
        g = &dword_75CE68[i];
        if (g->name == name) {
            for (l = g->first; l; l = l->next) {
                if (count >= max)
                    break;
                out[count] = propFromHandle(&l->prop);
                count++;
            }
            return count;
        }
    }
    return 0;
}

/* the entry of a group, or a free one */
static int sub_23FFA0(int name)
{
    int used, i;

    for (i = 0; i < 150; i++) {
        if (dword_75CE68[i].name == name)
            return i;
    }
    used = dword_75CE60;
    for (i = used; i < 150; i++) {
        if (dword_75CE68[i].name < 0 && !dword_75CE68[i].first)
            goto found;
    }
    for (i = 0; i < used; i++) {
        if (dword_75CE68[i].name < 0 && !dword_75CE68[i].first)
            goto found;
    }
    return -1;
found:
    dword_75CE60 = used + 1;
    return i;
}

static __inline int groupLinkAlloc(void)
{
    int i;

    for (i = 0; i < 250; i++) {
        if (!dword_75D320[i].prop) {
            dword_75CE64++;
            return i;
        }
    }
    return -1;
}

/* puts a prop into a group */
void sub_240360(int group, Prop *prop)
{
    if (group >= 0 && prop) {
        int i = sub_23FFA0(group);

        if (i >= 0) {
            int k = groupLinkAlloc();

            if (k >= 0) {
                GroupLink *link = dword_75CE68[i].first;

                if (link) {
                    GroupLink *last;

                    do {
                        last = link;
                        link = link->next;
                    } while (link);
                    last->next = &dword_75D320[k];
                } else {
                    dword_75CE68[i].first = &dword_75D320[k];
                }
                dword_75CE68[i].name = group;
                dword_75D320[k].prop = prop->id;
            }
        }
    }
}

/* names a prop; the list is kept sorted */
void propSetName(int name, Prop *p)
{
    NamedProp *n, *it, *prev;
    int i;
    if (name > 0) {
        if (!p)
            return;
        p->name = name;
        if (name != 0x3F3F3F3F) {
            i = propNameAlloc();
            dword_75DAF0[i].name = name;
            n = &dword_75DAF0[i];
            n->prop = p->id;
            it = dword_75D318;
            if (!it) {
                dword_75D318 = n;
                dword_75DAF0[i].next = 0;
                dword_75DAF0[i].prev = 0;
            } else {
                prev = 0;
                while (it) {
                    if (name <= it->name)
                        break;
                    prev = it;
                    it = it->next;
                }
                if (prev)
                    prev->next = n;
                else
                    dword_75D318 = n;
                dword_75DAF0[i].prev = prev;
                dword_75DAF0[i].next = it;
                if (it)
                    it->prev = n;
            }
        }
    }
    if (p)
        p->netId = dword_519750++;
}

void propClearName(unsigned int handle)
{
    Prop *p = propFromHandle(&handle);
    int i;
    if (p && p->name > 0 && p->name != 0x3F3F3F3F) {
        i = propNameIndex(p->name);
        if (i != -1) {
            dword_75DAF0[i].name = 0;
            dword_75DAF0[i].prop = 0;
            dword_75EA90--;
            if (dword_75D318 == &dword_75DAF0[i]) {
                dword_75D318 = dword_75DAF0[i].next;
                if (dword_75D318)
                    dword_75D318->prev = 0;
            }
            if (dword_75DAF0[i].prev)
                dword_75DAF0[i].prev->next = dword_75DAF0[i].next;
            if (dword_75DAF0[i].next)
                dword_75DAF0[i].next->prev = dword_75DAF0[i].prev;
        }
    }
}

/* takes a prop out of its group */
void propLeaveGroup(unsigned int handle)
{
    int i;
    GroupLink *l, *prev;
    PropGroup *g;
    for (i = 0; i < 150; i++) {
        g = &dword_75CE68[i];
        if (g->name) {
            prev = 0;
            for (l = g->first; l; l = l->next) {
                if (l->prop == handle) {
                    if (!prev) {
                        if (l->next) {
                            g->first = l->next;
                        } else {
                            g->name = -1;
                            g->first = 0;
                            dword_75CE60--;
                        }
                    } else {
                        prev->next = l->next;
                    }
                    l->prop = 0;
                    l->next = 0;
                    dword_75CE64--;
                    return;
                }
                prev = l;
            }
        }
    }
}
