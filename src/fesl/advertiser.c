/* games made known in the local net: what the library's object for it holds, in C (the original's name of the file is not known) */
#include <stdio.h>
#include "fesl/platform.h"
#include "fesl/advert.h"

extern const char *g_advertSettings;            /* 0x54D7A8: two consoles of the makers, each its adapter's number and a name, a line for each. The text is not written here: it has the name of a person */

void sub_3C74B0(FeslAdvertiser *a)
{
    int i;

    for (i = 0; i < 4; i++) {
        if (a->parts[i].object)
            a->parts[i].object[1](a->parts[i].object);
        a->parts[i].object = 0;
    }
    if (a->others) {
        sub_3C82E0(a->others);
        a->others = 0;
    }
    if (a->adverts) {
        sub_3C82E0(a->adverts);
        a->adverts = 0;
    }
    a->unk7C = 0;
}

int sub_3C7510(FeslAdvertiser *a, const char *kind, const char *name, const char *note)
{
    char text[256];
    char *to;
    const char *from;

    if (a->adverts == 0)
        a->adverts = sub_3C8170(16);
    if (name == 0 || *name == 0) {
        sprintf(text, "Default Name");
        from = strstr(a->settings ? a->settings : g_advertSettings, text);
        if (from) {
            from = strchr(from, ':') + 1;
            for (to = text; *from >= ' '; )
                *to++ = *from++;
            *to = 0;
        }
        name = text;
    }
    strcpy(a->kind, kind);
    return sub_3C7B90(a->adverts, kind, name, note, "TCP:~1:1024\tUDP:~1:1024", a->period);
}

void sub_3C75F0(FeslAdvertiser *a, const char *kind, const char *name)
{
    if (a->adverts)
        sub_3C7E10(a->adverts, kind, name);
}

int sub_3C7610(FeslAdvertiser *a, const char *kind, char *out, int size)
{
    if (a->adverts == 0)
        a->adverts = sub_3C8170(16);
    if (kind == 0)
        kind = a->kind;
    if (a->adverts == 0)
        return 0;
    return sub_3C7E80(a->adverts, kind, "", out, size, 0);
}

/* the original asks whether there is memory for clearing only */
FeslAdvertiser *sub_3C7660(void)
{
    FeslAdvertiser *a = sub_3ABC20(sizeof(*a));

    if (a)
        memset(a, 0, sizeof(*a));
    a->unk84 = a->unk88 = 0x20;
    a->unk80 = 0xFE;
    return a;
}

void sub_3C76A0(FeslAdvertiser *a)
{
    sub_3C74B0(a);
    sub_3ABC50(a);
}
