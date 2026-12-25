#include <stdio.h>
#include <string.h>
#include "pak.h"
#include "editor.h"
#include "system.h"
#include "game.h"
#include "loadList.h"
#include "loading.h"

extern int       g_pakExcluded, g_pakSearchOnly, g_pakLast, g_pakPrev;
extern int       g_numPaks, g_numMemPaks;
extern PakFile  *g_pakCurrent;
extern PakFile   g_paks[MAX_PAKS];
extern PakEntry *g_pakLastEntry;

int   fileOpen(char *name, int mode);
int   fileSeek(int file, int offset, int whence);
int   fileRead(int file, char *dst, int size);
void  debugNull(int);

extern char  g_pakSuffix[], g_pakPath[];
extern int dword_6D7C4C, dword_7DE510;

void  sub_350CC0(char *name);
char *sub_338170(int);
int   sub_35DE70(void *packed, int packedSize, void *dst);
int   streamOpenFile(int file, int offset);
int   fileGetSortKey(int file, int offset);
void streamUpdate(void);

int gameFlag20(void)
{
    return ((unsigned int)g_gameFlags >> 20) & 1;
}

int pakAllocSlot(char *name, int memType)
{
    int i;
    PakFile *pak;

    for (i = 0; i < g_numPaks; i++)
        if (g_paks[i].memType == -1)
            goto found;
    i = g_numPaks++;
found:
    pak = &g_paks[i];
    pak->name = memAlloc(strlen(name) + 1, memType);
    strcpy(pak->name, name);
    return i;
}

/* register an archive that is already in memory */
int pakOpenMemory(char *data, int size, int memType)
{
    int i;
    PakFile *pak;
    PakHeader header;

    if (g_numPaks >= MAX_PAKS)
        return -1;
    header = *(PakHeader *)data;
    for (i = 0; i < g_numPaks; i++)
        if (g_paks[i].memType == -1)
            goto found;
    i = g_numPaks++;
found:
    pak = &g_paks[i];
    pak->memType = memType;
    pak->entries = (PakEntry *)(data + (size - header.dirSize));
    pak->data = data;
    pak->name = 0;
    pak->file = -1;
    pak->numEntries = header.dirSize / sizeof(PakEntry);
    return i;
}

int pakReadDirectory(int slot, int file, int inMemory, int memType, char *data, int size)
{
    PakHeader header;
    int total = 0;
    PakFile *pak = &g_paks[slot];

    if (g_numPaks >= MAX_PAKS)
        return -1;
    if (inMemory) {
        total = size;
        fileSeek(file, 0, 1);
        if (fileRead(file, data, total) != total)
            return -1;
        header = *(PakHeader *)data;
    } else {
        if (fileRead(file, (char *)&header, sizeof(header)) != sizeof(header))
            return -1;
    }
    if (header.magic[0] != 'P' || header.magic[1] != '5' || header.magic[2] != 'C' || header.magic[3] != 'K')
        return -1;
    if (header.dirSize > 0x80000)
        return -1;
    pak->memType = memType;
    if (inMemory) {
        pak->entries = (PakEntry *)(data + total - header.dirSize);
        pak->file = -1;
        pak->data = data;
    } else {
        if (!pak->entries)
            pak->entries = memAllocAligned(64, header.dirSize, memType);
        if (fileSeek(file, -(int)header.dirSize, 0) <= 0)
            return -1;
        if (fileRead(file, (char *)pak->entries, header.dirSize) != header.dirSize)
            return -1;
        pak->file = file;
        pak->data = 0;
    }
    pak->numEntries = header.dirSize / sizeof(PakEntry);
    if (inMemory && memType == 1)
        g_numMemPaks++;
    return slot;
}

int pakFind(char *name)
{
    int i;
    int slot = -1;
    for (i = 0; i < g_numPaks; i++) {
        if (g_paks[i].name && strcmp(name, g_paks[i].name) == 0) {
            slot = i;
            break;
        }
    }
    return slot;
}

int pakOpen(char *name, int inMemory, int memType)
{
    int slot = pakFind(name);
    if (slot == -1) {
        int file = fileOpen(name, 1);
        int size = 0;
        void *data = 0;
        if (file < 0) {
            slot = -1;
            debugNull(0);
        } else {
            if (inMemory) {
                size = fileSeek(file, 0, 0);
                data = memAllocAligned(128, size, memType);
            }
            slot = pakAllocSlot(name, memType);
            slot = pakReadDirectory(slot, file, inMemory, memType, data, size);
            if (inMemory)
                fileClose(file);
        }
    }
    return slot;
}

static PakEntry *pakFindEntry(unsigned int hash, int slot)
{
    PakEntry *entry = g_paks[slot].entries;
    int i;

    if (slot == g_pakExcluded)
        return 0;
    for (i = 0; i < g_paks[slot].numEntries; entry++, i++) {
        if (entry->hash == hash) {
            g_pakLastEntry = entry;
            g_pakPrev = g_pakLast;
            g_pakLast = slot;
            g_pakCurrent = &g_paks[slot];
            return entry;
        }
    }
    return 0;
}

void pakClose(int slot)
{
    if (g_paks[slot].file != -1)
        fileClose(g_paks[slot].file);
    if (g_paks[slot].memType == 0) {
        if (g_paks[slot].data == 0 && g_paks[slot].entries)
            memFree(g_paks[slot].entries);
        if (g_paks[slot].name)
            memFree(g_paks[slot].name);
        if (g_paks[slot].data)
            memFree(g_paks[slot].data);
    }
    g_paks[slot].name = 0;
    g_paks[slot].data = 0;
    g_paks[slot].numEntries = 0;
    g_paks[slot].entries = 0;
    g_paks[slot].memType = -1;
    g_pakLastEntry = 0;
    g_pakLast = -1;
    g_pakPrev = -1;
}

void pakSetSearchOnly(int slot) { g_pakSearchOnly = slot; }

void pakSetExcluded(int slot) { g_pakExcluded = slot; }

int pakClearExcluded(void)
{
    int old = g_pakExcluded;
    g_pakExcluded = -1;
    return old;
}

void *pakGetLoadedFile(char *name, int slot)
{
    PakEntry *entry;

    if (g_numPaks) {
        entry = pakFindEntry(crc32String(name), slot);
        if (entry && g_pakCurrent->data && entry->packedSize == 0 && (entry->offset & 0xF) == 0)
            return g_pakCurrent->data + entry->offset;
    }
    return 0;
}

int fileGetSize(char *name)
{
    int size;
    int file = fileOpen(name, 1);
    if (file >= 0) {
        size = fileSeek(file, 0, 0);
        fileClose(file);
        return size;
    }
    return -1;
}

char *pakLevelSuffix(int level, int isMusic)
{
    g_pakSuffix[0] = 0;
    if (level < 100) {
        if (sub_1CEB00(level))
            strcat(g_pakSuffix, "_cs");
        else if (g_gameFlags & 0x40)
            strcat(g_pakSuffix, "_ch");
        else if (byte_7DE455 == 10 && dword_79094C != 100)
            strcat(g_pakSuffix, "_st");
        else
            strcat(g_pakSuffix, "_ar");
    }
    if (isMusic == 1)
        strcat(g_pakSuffix, "m");
    return g_pakSuffix;
}

char *pakLevelName(int level, int isMusic)
{
    char *dir, *sub;

    if (sub_1CEB00(level))
        dir = "cutscene";
    else if (g_gameFlags & 0x40)
        dir = "challenge";
    else if (byte_7DE455 == 10 && dword_79094C != 100)
        dir = "story";
    else
        dir = "arcade";
    sub = "";
    if (isMusic == 1)
        sub = "mem";
    sprintf(g_pakPath, "pak/%s%s/l_%d%s.pak", dir, sub, level, pakLevelSuffix(level, isMusic));
    return g_pakPath;
}

int fileLoadInto(char *name, void *dst, int size)
{
    int read;
    int file = fileOpen(name, 1);
    if (file < 0)
        debugNull(0);
    read = fileRead(file, dst, size);
    fileClose(file);
    return read;
}

void pakInit(void)
{
    g_numPaks = 0;
    g_pakExcluded = -1;
}

void pakResetCache(void)
{
    g_pakLastEntry = 0;
    g_pakPrev = g_pakLast = -1;
}

void pakCloseAll(void)
{
    int i;
    for (i = 0; i < g_numPaks; i++)
        if (g_paks[i].file >= 0)
            fileClose(g_paks[i].file);
    g_pakLast = -1;
    g_pakPrev = -1;
    g_pakLastEntry = 0;
    g_numMemPaks = 0;
    g_numPaks = 0;
    memset(g_paks, 0, sizeof(g_paks));
}

void pakOpenLevel(void)
{
    char buf[100];
    char *name;
    int level;

    if (dword_6D7C4C)
        return;
    level = dword_79094C;
    if (dword_7DE340.flags & 0x800000)
        level = dword_7DE340.stage;
    sprintf(buf, "pak/musicts.pak");
    pakOpen(buf, 0, 1);
    sub_350CC0(buf);
    dword_7DE510 = pakOpen(buf, 0, 1);
    if (dword_79094C <= 100 || level == 100 || level == 102 || level == 101) {
        name = pakLevelName(level, 1);
        loadStageSet(1);
        pakOpen(name, 1, 1);
    }
    name = pakLevelName(level, 0);
    if (level == 100) {
        if (!(g_gameFlags & 0x100000)) {
            char *modelPak = sub_338170(sub_32A5B0(g_mapData, 0xC77668)->tileSet);
            pakOpen(modelPak, 1, 1);
        }
        pakOpen(name, 0, 1);
    } else {
        loadStageSet(2);
        pakOpen(name, 1, 1);
    }
    if ((byte_7DE455 != 10 || dword_79094C == 100 || (g_gameFlags & 0x40) || dword_79094C == 56)
        && dword_79094C != 103 && dword_79094C != 106) {
        if (dword_79094C != 107) {
            pakOpen("pak/gun.pak", 0, 1);
            pakOpen("pak/chr.pak", 0, 1);
        }
        if (dword_79094C == 101 || dword_79094C == 107)
            pakOpen("pak/overlay.pak", 0, 1);
    }
    dword_7DE510 = pakOpen(buf, 0, 1);
    pakOpen("pak/xbpad.pak", 0, 1);
}

void pakCloseFiles(void)
{
    int i;

    g_pakLastEntry = 0;
    g_pakLast = -1;
    g_pakPrev = -1;
    if (dword_6B7AA8)
        return;
    for (i = 0; i < g_numPaks; i++) {
        if (g_paks[i].memType != 2 && g_paks[i].file >= 0) {
            fileClose(g_paks[i].file);
            g_paks[i].file = -1;
        }
    }
}

int pakGetSortKeyIn(char *name, int offset, int slot)
{
    int key;
    PakEntry *entry;

    if (g_numPaks) {
        entry = pakFindEntry(crc32String(name), slot);
        if (entry)
            key = streamOpenFile(g_pakCurrent->file, entry->offset + offset);
        else
            key = streamOpenName(name, offset);
    } else {
        key = streamOpenName(name, offset);
    }
    return key;
}

void sub_62B60(void) { streamUpdate(); }

static PakEntry *pakSearch(unsigned int hash)
{
    PakEntry *entry = 0;
    int i, excluded, num;

    if (g_pakSearchOnly == -2)
        return entry;
    if (g_pakSearchOnly >= 0)
        return pakFindEntry(hash, g_pakSearchOnly);
    if (g_pakLastEntry && hash == g_pakLastEntry->hash)
        return g_pakLastEntry;
    num = g_numPaks;
    if (g_pakLast >= 0 && g_pakLast < num) {
        entry = pakFindEntry(hash, g_pakLast);
        if (entry)
            return entry;
    }
    if (g_pakPrev >= 0 && g_pakPrev < num) {
        entry = pakFindEntry(hash, g_pakPrev);
        if (entry)
            return entry;
    }
    for (i = 0; i < num; i++) {
        if (i != g_pakLast && i != g_pakPrev) {
            entry = pakFindEntry(hash, i);
            if (entry)
                return entry;
        }
    }
    excluded = g_pakExcluded;
    g_pakExcluded = -1;
    if (excluded != -1)
        entry = pakFindEntry(hash, excluded);
    g_pakExcluded = excluded;
    return entry;
}

static __inline PakEntry *pakLookup(char *name)
{
    char *p = strstr(name, "host0:");
    if (p)
        name = p + 6;
    return pakSearch(crc32String(name));
}

static __inline int pakMissing(PakEntry *entry)
{
    return !entry || !g_pakCurrent->data;
}

void *pakGetFile(char *name, int *outSize)
{
    PakEntry *entry;
    PakFile *pak;
    if (g_numPaks) {
        entry = pakLookup(name);
        if (pakMissing(entry))
            return 0;
        if (entry->packedSize || (entry->offset & 0xF))
            return 0;
        pak = g_pakCurrent;
        if (outSize)
            *outSize = entry->size;
        return pak->data + entry->offset;
    }
    return 0;
}

int pakFileSize(char *name)
{
    PakEntry *entry;

    if (g_numPaks) {
        entry = pakLookup(name);
        if (entry)
            return entry->size + (entry->packedSize ? 0x100 : 0);
    }
    return fileGetSize(name);
}

int pakFileRead(char *name, void *dst, int size)
{
    PakEntry *entry;

    if (g_numPaks) {
        entry = pakLookup(name);
        if (entry) {
            fileSeek(g_pakCurrent->file, entry->offset, 1);
            if (entry->packedSize == 0)
                return fileRead(g_pakCurrent->file, dst, size);
            else {
                char *packed = (char *)((unsigned int)((char *)dst - entry->packedSize + size) & ~0x1F);
                fileRead(g_pakCurrent->file, packed, entry->packedSize);
                return sub_35DE70(packed, entry->packedSize, dst);
            }
        }
    }
    if (!(dword_7DE340.flags & 0x100000)) {
        debugNull(0);
        return 0;
    }
    return fileLoadInto(name, dst, size);
}

/* callers pass __FILE__ and __LINE__ in the last two */
int pakGetSortKey(char *name, int offset, char *srcFile, int srcLine)
{
    int key;
    PakEntry *entry;

    if (g_numPaks) {
        entry = pakLookup(name);
        if (entry)
            key = streamOpenFile(g_pakCurrent->file, entry->offset + offset);
        else
            key = streamOpenName(name, offset);
    } else {
        key = streamOpenName(name, offset);
    }
    return key;
}

int pakOpenStream(char *name)
{
    PakEntry *entry;

    if (g_numPaks) {
        entry = pakLookup(name);
        if (entry && g_pakCurrent->file != -1)
            return fileGetSortKey(g_pakCurrent->file, entry->offset);
    }
    return 0;
}

void *pakLoadFile(char *name, int memType, int *outSize)
{
    void *data = 0;
    int size = pakFileSize(name);
    if (size > 0) {
        data = memAllocAligned(128, size, memType);
        size = pakFileRead(name, data, size);
    }
    if (outSize)
        *outSize = size;
    return data;
}

/* a file of an open archive, or a new copy of it */
void *sub_62F50(char *name, int memType, int *outSize)
{
    void *data = pakGetFile(name, outSize);
    if (data)
        return data;
    return pakLoadFile(name, memType, outSize);
}
