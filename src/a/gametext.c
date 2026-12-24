/* 0x03D7B0-0x03DEFE: the texts of the game: a table for the story with the texts of the menus behind number 3463, and one for everything else.
   They are files of offsets, which become addresses once they are loaded */
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "game.h"
#include "text.h"
#include "loadList.h"
#include "system.h"
#include "net.h"
#include "pak.h"
#include "loading.h"

#define NUM_TEXTS 3463          /* of the common table */
#define NUM_STORY 4149          /* of the other */

extern char *off_4C0A30[5];                     /* the letter of each language */
extern char *off_4C0A44;                        /* stands for a text that is not there */
int *dword_6B7B08, *dword_6B7B10;              /* the story table and the common one */
static int dword_6B7B0C, dword_6B7B14;          /* their sizes */


char *sub_3D7B0(int text)
{
    if (!dword_6B7B08)
        return off_4C0A44;
    if (text >= NUM_TEXTS)
        return (char *)dword_6B7B08[text - NUM_TEXTS];
    if (text == 0)
        return byte_4766D8;
    if (dword_6B7B10)
        return (char *)dword_6B7B10[text];
    return off_4C0A44;
}

/* puts values into a text: %1 to %9 stand for the values, types has a letter for each: c, d, f or s */
void sub_3D7F0(char *dst, char *format, char *types, ...)
{
    char  buffer[16];
    char  chars[10];
    int   ints[10];
    float floats[10];
    int   kinds[10];
    char *strings[10];
    char *next;
    int   i = 1, n, length;
    va_list args;

    va_start(args, types);
    while (*types) {
        switch (*types++) {
        case 'c':
            kinds[i] = 0;
            chars[i] = va_arg(args, char);
            i++;
            break;
        case 'd':
            kinds[i] = 1;
            ints[i] = va_arg(args, int);
            i++;
            break;
        case 'f':
            kinds[i] = 3;
            floats[i] = (float)va_arg(args, double);
            i++;
            break;
        case 's':
            kinds[i] = 2;
            strings[i] = va_arg(args, char *);
            i++;
            break;
        }
    }
    va_end(args);
    dst[0] = 0;
    do {
        next = strstr(format, "%");
        if (next) {
            if (next[1] == '%') {
                strcat(dst, "%");
            } else {
                n = next[1] - '0';
                i = next - format;
                length = strlen(dst);
                memcpy(dst + length, format, i);
                dst[length + i] = 0;
                if (n <= 0 || n > 9)
                    return;
                switch (kinds[n]) {
                case 0:
                    buffer[0] = chars[n];
                    buffer[1] = 0;
                    strcat(dst, buffer);
                    break;
                case 1:
                    sprintf(buffer, "%d", ints[n]);
                    strcat(dst, buffer);
                    break;
                case 3:
                    sprintf(buffer, "%.02f", floats[n]);
                    strcat(dst, buffer);
                    break;
                case 2:
                    strcat(dst, strings[n]);
                    break;
                }
            }
            format = next + 2;
        } else {
            strcat(dst, format);
        }
    } while (next);
}

void sub_3DB70(void) { dword_6B7B10 = 0; }

/* in the story the common texts are needed on some levels only */
static __forceinline int needsTexts(void)
{
    return byte_7DE455 != 10 || sub_1CEB00(dword_79094C) || (g_gameFlags & 0x40) || (byte_7DE455 == 10 && dword_79094C == 56);
}

/* the common texts */
void sub_3DB80(void)
{
    char name[128];
    LoadFile *file;
    int i;

    if (dword_6B7B10 && !(byte_7DE455 == 10 && dword_79094C == 56)) {
        if (!needsTexts()) {
            dword_6B7B10 = 0;
            return;
        }
    } else {
        int most = 0;

        if (!needsTexts())
            return;
        for (i = 0; i < 5; i++) {
            int size;
            sprintf(name, "data/str_ts_%s%s%s.bs", "p", "x", off_4C0A30[i]);
            size = pakFileSize(name);
            if (size > most)
                most = size;
        }
        dword_6B7B14 = (most + 15) & ~15;
        dword_6B7B10 = memAlloc(dword_6B7B14, 1);
    }
    if (g_language != -1) {
        sprintf(name, "data/str_ts_%s%s%s.bs", "p", "x", off_4C0A30[g_language]);
        file = sub_630C0(name);
        if (file)
            memcpy(dword_6B7B10, file->data, file->size);
        else
            pakFileRead(name, dword_6B7B10, pakFileSize(name));
        for (i = 0; i < NUM_TEXTS; i++)
            dword_6B7B10[i] += (int)dword_6B7B10;
    }
}

/* those of the story */
void sub_3DD20(void)
{
    char name[128];
    LoadFile *file;
    int i;

    if (!dword_6B7B08) {
        int most = 0;

        for (i = 0; i < 5; i++) {
            int size;
            sprintf(name, "data/str_ts_%s%s%s_story.bs", "p", "x", off_4C0A30[i]);
            size = pakFileSize(name);
            if (size > most)
                most = size;
        }
        dword_6B7B0C = (most + 15) & ~15;
        dword_6B7B08 = memAlloc(dword_6B7B0C, 2);
    }
    if (g_language != -1) {
        sprintf(name, "data/str_ts_%s%s%s_story.bs", "p", "x", off_4C0A30[g_language]);
        file = sub_630C0(name);
        if (file)
            memcpy(dword_6B7B08, file->data, file->size);
        else
            pakFileRead(name, dword_6B7B08, pakFileSize(name));
        for (i = 0; i < NUM_STORY; i++)
            dword_6B7B08[i] += (int)dword_6B7B08;
    }
}

/* puts the files of all languages on the list of what is to be loaded */
void sub_3DE30(void)
{
    char *name;
    int i;

    for (i = 0; i < 5; i++) {
        name = memAlloc(128, 1);
        sprintf(name, "data/str_ts_%s%s%s_story.bs", "p", "x", off_4C0A30[i]);
        sub_639E0(name, 0);
    }
    if (needsTexts()) {
        for (i = 0; i < 5; i++) {
            name = memAlloc(128, 1);
            sprintf(name, "data/str_ts_%s%s%s.bs", "p", "x", off_4C0A30[i]);
            sub_639E0(name, 0);
        }
    }
}
