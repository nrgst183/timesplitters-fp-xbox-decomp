/* saving and loading the maps of the map maker */
#include <stdio.h>
#include <string.h>
#include "front.h"
#include "editor.h"
#include "text.h"
#include "net.h"
#include "rooms.h"
#include "system.h"
#include "pak.h"
#include "saveData.h"
#include "storage.h"

extern int       dword_7B978C;

int   sub_25240(int flags);
void  sub_25210(void *data, unsigned int size);
int   sub_32A3A0(void);
int   sub_32A3B0(void);

int sub_190520(void)
{
    return word_7E7240 != 0;
}

int sub_190530(SavedMap *entry, void *buf)
{
    int flags;
    int result;
    MapHeader *map;

    sub_827B0(1);
    flags = 2;
    if (sub_827F0() == 10)
        flags = 14;
    if (!onlineIsLive())
        flags &= ~4;
    result = sub_25280(sub_827F0(), entry->path, "anicemap.mkr", buf, 0x7FE0, flags);
    if (result == 1) {
        map = sub_32A5B0(buf, 0xC77668);
        entry->size = *(short *)&map->size + 4;
        if (!(flags & 4)) {
            if (map->unk08 && onlineIsLive()) {
                flags |= 0x14;
                result = sub_25280(sub_827F0(), entry->path, "anicemap.mkr", buf, 0x7FE0, flags);
                if (result == 1)
                    dword_762CBC = 1;
            } else
                dword_762CBC = 0;
        } else {
            map->unk08 = 1;
            dword_762CBC = 1;
        }
    }
    return result;
}

int sub_190620(int a1, char *name)
{
    char title[128];

    sub_827B0(3);
    if (g_language != 1)
        sprintf(title, "MapMaker: %s", name);
    else
        sprintf(title, "Carte: %s", name);
    return sub_25670(sub_827F0(), title);
}

int sub_190680(void)
{
    sub_827B0(4);
    return 3;
}

int sub_190690(void)
{
    return sub_24E60(sub_827F0()) ? 1 : 6;
}

int mapTitlePrefix(char *title, int *prefixLen)
{
    int match = 0;
    int len = strlen(title);
    int n = 9;

    if (len >= n)
        match = strncmp(title, "MapMaker: ", n) == 0;
    if (!match) {
        n = 6;
        if (len >= n)
            match = strncmp(title, "Carte: ", n) == 0;
    }
    if (match && prefixLen)
        *prefixLen = n;
    return match;
}

/* one map file was found: add it to the list */
void sub_190720(int unused, SaveEntry *found)
{
    int start;

    if (dword_778D38->count < 50 && mapTitlePrefix(found->name, &start)) {
        SavedMap *map = &dword_778D38->map[dword_778D38->count++];

        strcpy(map->name, &found->name[start] + 1);
        strcpy(map->path, found->path);
        map->date = found->date;
        map->size = 0;
        U8(map, 0x68) = found->size > 0x8000;
        if (sub_32A3B0() && found->size < 0x7FE0) {
            int length = strlen(map->name);
            int max = 26 - strlen(sub_3D7B0(6555));
            if (length >= max) {
                map->name[max] = '.';
                map->name[max + 1] = '.';
                map->name[max + 2] = '.';
                map->name[max + 3] = 0;
            }
            strcat(map->name, " (");
            strcat(map->name, sub_3D7B0(6555));
            strcat(map->name, ")");
        }
    }
}

int sub_1908A0(void)
{
    sub_827B0(0);
    dword_778D38->state = 2;
    dword_778D38->count = 0;
    if (sub_827F0() == 10)
        sub_25FF0(10, "anicemap.mkr", sub_190720, 0);
    else
        sub_25E40(sub_827F0(), "anicemap.mkr", sub_190720, 0);
    return 1;
}

int sub_190900(SavedMap *entry, char *buf, int isNew)
{
    char title[128];
    MapHeader *map = sub_32A5B0(buf, 0xC77668);
    int flags = isNew == 0;
    int crc = crc32((unsigned char *)entry->name, strlen(entry->name)) ^ entry->date;
    int extra = 0;

    if (g_language != 1)
        sprintf(title, "MapMaker: %s", entry->name);
    else
        sprintf(title, "Carte: %s", entry->name);
    sub_827B0(2);
    flags |= 2;
    if (*(char *)&map->unk08)
        flags |= 4;
    if (sub_827F0() == 10) {
        flags |= 0xC;
        extra = sub_25240(flags);
    } else if (sub_32A3A0()) {
        int result;
        flags |= 0x24;
        extra = sub_25240(flags);
        result = sub_25710(buf, extra + 0x7FE0, (int *)&map, flags);
        if (result != 1)
            return result;
        sub_25210(buf + (int)map, extra);
    }
    if (sub_827F0() == 10)
        return sub_26740(10, "anicemap.mkr", title, crc, buf, extra + 0x7FE0, flags);
    return sub_263E0(sub_827F0(), "anicemap.mkr", title, buf, 0x7FE0, flags);
}

int sub_190A70(void)
{
    return sub_24E40(sub_827F0());
}

void sub_190A80(void)
{
    sub_827B0(0);
    dword_7B978C = 0;
}

int sub_190AA0(void)
{
    if (!dword_7B978C)
        sub_25980();
    return 1;
}

int sub_190AC0(int device)
{
    return (unsigned char)sub_24E90(device);
}
