/* Tables about languages and character types (0x350C40-0x350EB8). */
#include <stdio.h>
#include <string.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "text.h"
#include "chrtype.h"
#include "chrcalls.h"

typedef struct LanguageFiles { char *folder, *pak; } LanguageFiles;     /* for sounds */

extern int dword_535B80[202];           /* sample rate of each track */
extern LanguageFiles off_5373E0[5];     /* by g_language */
extern unsigned char byte_7DE434[16];

int sub_350C40(int track)
{
    if (track >= 0 && track < 202)
        return dword_535B80[track];
    return 44100;
}

int sub_350C60(void)
{
    return g_language < 0 ? 0 : g_language;
}

/* path of a sound; a name that starts with ! depends on the language */
void sub_350C70(char *name, char *dst)
{
    if (*name != '!')
        sprintf(dst, "sfx/%s", name);
    else
        sprintf(dst, "%s/%s", off_5373E0[g_language < 0 ? 0 : g_language].folder, name + 1);
}

void sub_350CC0(char *dst)
{
    char *src = off_5373E0[g_language < 0 ? 0 : g_language].pak;

    strcpy(dst, src);
}

float sub_350CF0(int type)
{
    float scale = 1.0f;

    if (byte_7DE457 == 0)
        scale = 0.7f;
    if (g_gameFlags & 0x80000)
        return scale * flt_53C4F8[type].unk00;
    return scale * 8.0f;
}

int sub_350D40(Chr *chr)
{
    int type = chr->type48;

    if (byte_7DE455 != 10 && !(g_gameFlags & 0x80000))
        return 0;
    return flt_53C4F8[type].flags;
}

/* flag 1 counts in every mode, the others in story mode or with game flag 0x80000 */
int sub_350D70(int type, int mask)
{
    if ((mask & 1) && (flt_53C4F8[type].flags & mask))
        return 1;
    if (byte_7DE455 != 10 && !(g_gameFlags & 0x80000))
        return 0;
    return flt_53C4F8[type].flags & mask;
}

int sub_350DC0(Chr *chr)
{
    if (g_gameFlags & 0x40)
        return 8;
    if (byte_7DE455 == 10) {
        ChrSet *set = &dword_53D2D0[sub_6A850(dword_79094C)->chrSet];
        int i;
        for (i = 0; i < set->count; i++)
            if (set->entry[i].type == chr->type48)
                return set->entry[i].value[byte_7DE457];
    }
    if (g_gameFlags & 0x80000)
        return dword_53A3C8[chr->type48].unk14;
    return (5 - byte_7DE434[chr->index]) * 3;
}

int sub_350E70(Chr *chr, int mask)
{
    int type = chr->type48;

    if ((mask & 1) && (flt_53C4F8[type].flags & mask))
        return 1;
    if (byte_7DE455 != 10 && !(g_gameFlags & 0x80000))
        return 0;
    return flt_53C4F8[type].flags & mask;
}
