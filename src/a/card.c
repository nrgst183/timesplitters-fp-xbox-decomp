#include <string.h>
#include <stdio.h>
#include "types.h"
#include "system.h"
#include "text.h"
#include "../f/saveData.h"
#include "systime.h"
#include "storage.h"

/* save devices (memory units and hard disk), 0x30 bytes each */
typedef struct {
    char used;          /* 0x00 */
    char pad1[2];
    char mounted;       /* 0x03 */
    int  unk4;          /* 0x04 result of the last action: 1 = good, 2 = full, 3, 6 = gone, 7 = damaged, 8, 11, 12 */
    int  unk8;          /* 0x08 its bit in the masks of XGetDevices */
    int  unkC;          /* 0x0C serial number */
    char unk10[32];     /* 0x10 name */
} SaveDevice;

extern SaveDevice g_cardDevices[11];    /* 8 memory units, 8 = ?, 9 = saves and 10 = content on the hard disk */
static char g_saveHeader[1024];
static unsigned int g_saveHeaderSize;

typedef unsigned short wide;
typedef struct FileTime { int low, high; } FileTime;
typedef struct FindData {       /* 320 bytes, WIN32_FIND_DATA */
    int      attributes;
    FileTime created, read, written;
    int      unk1C[73];
} FindData;
typedef struct SaveFind { FindData file; char path[260]; wide name[128]; } SaveFind;                    /* XGAME_FIND_DATA */
typedef struct ContentFind { FindData file; int unk140[3]; char path[260]; wide name[128]; } ContentFind;   /* XCONTENT_FIND_DATA */
typedef struct OnlineSignature { int size; void *signature; int dataSize; void *data; } OnlineSignature;

int __stdcall XCalculateSignatureGetSize(int flags);
int __stdcall XCalculateSignatureBegin(int flags);
int __stdcall XCalculateSignatureUpdate(int handle, void *data, int size);
int __stdcall XCalculateSignatureEnd(int handle, void *signature);
int __stdcall XOnlineSignatureVerify(OnlineSignature *signatures, int count, int event, int *task);
int __stdcall XOnlineSignatureVerifyGetResults(int task, int *count, int *results);
int __stdcall XOnlineTaskContinue(int task);
int __stdcall GetLastError(void);
int __stdcall CreateFileA(char *name, int access, int share, void *security, int create, int flags, int template_);
int __stdcall ReadFile(int file, void *dst, int size, int *got, void *overlapped);
int __stdcall WriteFile(int file, void *src, int size, int *put, void *overlapped);
int __stdcall SetFilePointer(int file, int offset, int *high, int from);
int __stdcall GetFileSize(int file, int *high);
int __stdcall SetEndOfFile(int file);
int __stdcall CloseHandle(int file);
int __stdcall GetVolumeInformationA(char *root, char *name, int nameSize, int *serial, int *length, int *flags, char *system, int systemSize);
int __stdcall GetDiskFreeSpaceExA(char *root, unsigned __int64 *mine, unsigned __int64 *total, unsigned __int64 *free);
int __stdcall FileTimeToLocalFileTime(FileTime *time, FileTime *local);
int __stdcall FileTimeToSystemTime(FileTime *time, SystemTime *system);
extern int XDEVICE_TYPE_MEMORY_UNIT_TABLE[];
int __stdcall XGetDevices(void *type);
int __stdcall XGetDeviceChanges(void *type, int *added, int *removed);
unsigned int __stdcall XMountMUA(int port, int slot, char *drive);
unsigned int __stdcall XUnmountMU(int port, int slot);
unsigned int __stdcall XMUNameFromDriveLetter(unsigned char drive, wide *name, int length);
unsigned int __stdcall XCreateSaveGame(char *root, wide *name, int disposition, int flags, char *path, int size);
unsigned int __stdcall XDeleteSaveGame(char *root, wide *name);
int __stdcall XFindFirstSaveGame(char *root, SaveFind *find);
int __stdcall XFindNextSaveGame(int handle, SaveFind *find);
int __stdcall XFindFirstContent(char *root, int type, ContentFind *find);
int __stdcall XFindNextContent(int handle, ContentFind *find);
int __stdcall XFindClose(int handle);
int __stdcall XGetContentInstallLocationFromIDs(int title, unsigned __int64 content, char *path);
int __stdcall XCreateContentSimple(int title, unsigned __int64 content, int flags, wide *name, char *path);
int __stdcall XRemoveContent(char *path);

int textCharValid(unsigned short c);
unsigned int datePack(int year, int month, int day, int hour, int minute, int second);
void fileMakeDirs(char *path);

/* a signature: a hash of the data, with the key of the console or of the game */
typedef struct Signature {
    int   handle;       /* 0x00 -1: none is being worked out */
    unsigned int size;  /* 0x04 */
    int   flags;        /* 0x08 1, 4 and 8, for XCalculateSignatureBegin */
    void *data;         /* 0x0C */
} Signature;

/* what sub_26320 looks for */
typedef struct SaveSearch {
    char *name;                 /* 0x000 */
    char *file;                 /* 0x004 */
    char  path[260];            /* 0x008 */
    int  *device;               /* 0x10C where the device goes, -1 so far */
    int   size;                 /* 0x110 */
    int   crc;                  /* 0x114 0: not checked */
    int   serial;               /* 0x118 the only device, 0: any */
} SaveSearch;

typedef struct DeviceEntry { int device; char name[32]; } DeviceEntry;

static __inline void toWide(wide *dst, char *src)
{
    while (*src)
        *dst++ = (unsigned char)*src++;
    *dst = 0;
}

static __inline void sigInit(Signature *sig)
{
    sig->data = 0;
    sig->size = -1;
    sig->handle = -1;
    sig->flags = 0;
}

static __inline void sigUpdate(Signature *sig, void *data, int size)
{
    if (data && size && sig->handle != -1)
        XCalculateSignatureUpdate(sig->handle, data, size);
}

static __inline void sigEnd(Signature *sig)
{
    if (sig->handle != -1)
        XCalculateSignatureEnd(sig->handle, sig->data);
}

static void sub_251D0(Signature *sig);

/* the name of a device in our letters: others become a sign of two bytes. 1 when all of it fits */
static char sub_248A0(char *dst, wide *src, unsigned int size)
{
    size--;
    while (*src && size) {
        if (!textCharValid(*src)) {
            src++;
            if (size > 1) {
                *dst++ = 0xB;
                *dst++ = 0x38;
                size--;
            } else {
                *dst++ = 0;
            }
        } else {
            *dst++ = (char)*src;
            src++;
        }
        size--;
    }
    *dst = 0;
    return *src == 0;
}

/* our number for an error of the system */
static int sub_24900(unsigned int error, int other)
{
    switch (error) {
    case 0:     return 1;
    case 14:
    case 82:
    case 85:    return 3;
    case 112:   return 2;
    case 1005:  return 12;
    case 1167:  return 6;
    }
    return other;
}

/* mounts a memory unit and works out its name */
void sub_24B30(unsigned int device)
{
    SaveDevice *d = &g_cardDevices[device];
    int port = device >> 1;
    int slot = device & 1;
    unsigned int result;

    if (d->used) {
        char name[32];
        wide wideName[32];
        result = XMountMUA(port, slot, &d->mounted);
        if (!result) {
            unsigned int length = 29 - strlen(sub_3D7B0(6543));
            if (length >= 15)
                length = 15;
            sub_3D7F0(d->unk10, sub_3D7B0(6543), "cc", port + '1', slot + 'A');
            result = XMUNameFromDriveLetter(d->mounted, wideName, 32);
            if (!result && wideName[0]) {
                if (!sub_248A0(name, wideName, length))
                    strcpy(&name[length - 4], "...");
                strcat(d->unk10, " (");
                strcat(d->unk10, name);
                strcat(d->unk10, ")");
            }
            sprintf(name, "%c:\\", d->mounted);
            GetVolumeInformationA(name, 0, 0, &d->unkC, 0, 0, 0, 0);
        } else {
            sub_3D7F0(d->unk10, sub_3D7B0(6543), "cc", port + '1', slot + 'A');
            strcat(d->unk10, " (");
            strcat(d->unk10, sub_3D7B0(6555));
            strcat(d->unk10, ")");
            d->mounted = 0;
        }
        d->unk4 = sub_24900(result, 1);
    }
}

void sub_24D80(int device)
{
    SaveDevice *d = &g_cardDevices[device];
    unsigned int result = XUnmountMU((unsigned int)device >> 1, device & 1);
    d->mounted = 0;
    d->unk4 = sub_24900(result, 1);
}

int sub_24810(void)
{
    g_saveHeaderSize = 0;
    memset(g_cardDevices, 0, sizeof(g_cardDevices));
    memset(g_saveHeader, 0, sizeof(g_saveHeader));
    g_cardDevices[0].unk8 = 1;
    g_cardDevices[1].unk8 = 0x10000;
    g_cardDevices[2].unk8 = 2;
    g_cardDevices[3].unk8 = 0x20000;
    g_cardDevices[4].unk8 = 4;
    g_cardDevices[5].unk8 = 0x40000;
    g_cardDevices[6].unk8 = 8;
    g_cardDevices[7].unk8 = 0x80000;
    g_cardDevices[9].used = 1;
    g_cardDevices[9].mounted = 'U';
    g_cardDevices[10].used = 1;
    g_cardDevices[10].mounted = 'T';
    return 1;
}

void saveCloseAll(void)
{
    int i;
    for (i = 0; (unsigned int)i < 8; i++)
        if (g_cardDevices[i].used && g_cardDevices[i].mounted)
            sub_24D80(i);
}

int  sub_24E40(int device) { return g_cardDevices[device].unk4; }

char sub_24E60(unsigned int device)
{
    if (device < 11) {
        SaveDevice *d = &g_cardDevices[device];
        if (d->used && d->mounted)
            return 1;
    }
    return 0;
}

char sub_24E90(unsigned int device)
{
    if (device >= 11)
        return 0;
    return g_cardDevices[device].used;
}

char *sub_24EB0(int device) { return g_cardDevices[device].unk10; }

/* calls it for each device, the preferred one first */
void sub_24EC0(int device, void *callback, int arg)
{
    DeviceEntry entry;
    unsigned int first, i;

    first = device < 0 || device >= 11 ? 9 : device;
    i = first;
    do {
        SaveDevice *d = &g_cardDevices[i];
        if (d->used) {
            strcpy(entry.name, d->unk10);
            entry.device = i;
            ((void (*)(int, DeviceEntry *))callback)(arg, &entry);
        }
        i = (i + 1) % 11;
    } while (i != first);
}

/* starts a signature: 2 or 4 = one is wanted, 8 = other key, 0x40000000 = to be checked online, 0x80000000 = only room for one, 0x20 = the one kept */
static int sub_24F40(Signature *sig, int flags)
{
    if (flags & 6) {
        sig->flags = 0;
        if (flags & 8)
            sig->flags = 1;
        if (flags & 0x40000000)
            sig->flags |= 4;
        else if (flags & 4)
            sig->flags |= 8;
        sig->size = XCalculateSignatureGetSize(sig->flags);
        if (!(flags & 0x80000020)) {
            sig->handle = XCalculateSignatureBegin(sig->flags);
            if (sig->handle == -1)
                return sub_24900(GetLastError(), 3);
        }
        if (!(flags & 0x20)) {
            sig->data = memAlloc(sig->size, 0);
            memset(sig->data, 0, sig->size);
        } else {
            sig->data = memAlloc(g_saveHeaderSize, 0);
            memcpy(sig->data, g_saveHeader, g_saveHeaderSize);
        }
    }
    return 1;
}

static int sub_25020(Signature *sig, int file)
{
    int got;

    if (!sig->data)
        return 1;
    if (!ReadFile(file, sig->data, sig->size, &got, 0))
        return sub_24900(GetLastError(), 8);
    return got != sig->size ? 7 : 1;
}

static int sub_25070(Signature *sig, int file)
{
    int put;

    if (!sig->data)
        return 1;
    if (!WriteFile(file, sig->data, sig->size, &put, 0))
        return sub_24900(GetLastError(), 3);
    return put != sig->size ? 3 : 1;
}

static int sub_250C0(Signature *theirs, Signature *ours)
{
    if (!theirs->data || ours->handle == -1)
        return 1;
    if (theirs->flags & 8) {
        OnlineSignature signature;
        int task, count, result;

        if (!(ours->flags & 4))
            return 8;
        signature.size = ours->size;
        signature.signature = ours->data;
        signature.dataSize = theirs->size;
        signature.data = theirs->data;
        if (XOnlineSignatureVerify(&signature, 1, 0, &task))
            return 8;
        while (!XOnlineTaskContinue(task))
            ;
        XOnlineSignatureVerifyGetResults(task, &count, &result);
        if (result < 0)
            return 7;
    } else if (theirs->size != ours->size || memcmp(theirs->data, ours->data, ours->size)) {
        return 7;
    }
    return 1;
}

/* keeps a signature */
static void sub_25180(Signature *sig)
{
    if (sig->data && sig->size) {
        memset(g_saveHeader, 0, sizeof(g_saveHeader));
        g_saveHeaderSize = sig->size;
        memcpy(g_saveHeader, sig->data, sig->size < 1024 ? sig->size : 1024);
    }
}

static void sub_251D0(Signature *sig)
{
    if (sig->data)
        memFree(sig->data);
    sig->data = 0;
    sig->handle = -1;
}

void sub_251F0(char **data, int *size)
{
    *data = g_saveHeader;
    *size = g_saveHeaderSize;
}

void sub_25210(void *data, unsigned int size)
{
    if (size <= 1024) {
        memcpy(g_saveHeader, data, size);
        g_saveHeaderSize = size;
    }
}

int sub_25240(int flags)
{
    int f = 0;
    if (flags & 8)
        f = 1;
    if (flags & 0x40000000)
        return XCalculateSignatureGetSize(f | 4);
    if (flags & 4)
        f |= 8;
    return XCalculateSignatureGetSize(f);
}

/* reads a file of a save and checks its signatures: flags 2 = one, 8 = with the other key, 4 = one from the servers, 0x10 = keep that one */
int sub_25280(int device, char *path, char *file, void *dst, int size, int flags)
{
    SaveDevice *d = &g_cardDevices[device];
    char full[260];
    int handle;

    d->unk4 = 1;
    sprintf(full, "%s%s", path, file);
    handle = CreateFileA(full, 0x80000000, 1, 0, 3, 0, 0);
    if (handle != -1) {
        Signature read, readOnline, own, ownOnline;
        void *online = 0;
        int got, fileSize;

        sigInit(&read);
        sigInit(&readOnline);
        sigInit(&own);
        sigInit(&ownOnline);
        read.flags = 0;
        read.size = XCalculateSignatureGetSize(0);
        readOnline.flags = 8;
        readOnline.size = XCalculateSignatureGetSize(8);
        fileSize = GetFileSize(handle, 0);
        if ((unsigned int)fileSize > (unsigned int)(readOnline.size + read.size + size)) {
            CloseHandle(handle);
            d->unk4 = 7;
            return 7;
        }
        if (!ReadFile(handle, dst, size, &got, 0) || got != size)
            d->unk4 = sub_24900(GetLastError(), 8);
        if (d->unk4 == 1) {
            d->unk4 = sub_24F40(&read, (flags & 10) | 0x80000000);
            if (d->unk4 == 1)
                d->unk4 = sub_24F40(&readOnline, (flags & 4) | 0x80000000);
            if (d->unk4 == 1)
                d->unk4 = sub_25020(&readOnline, handle);
            if (fileSize - size == readOnline.size + read.size) {
                SetFilePointer(handle, size, 0, 0);
                online = memAlloc(readOnline.size, 0);
                if (!ReadFile(handle, online, readOnline.size, &got, 0) || got != readOnline.size)
                    d->unk4 = sub_24900(GetLastError(), 8);
            }
            SetFilePointer(handle, fileSize - read.size, 0, 0);
            if (d->unk4 == 1)
                d->unk4 = sub_25020(&read, handle);
            sigEnd(&readOnline);
            sigEnd(&read);
            if (d->unk4 == 1) {
                d->unk4 = sub_24F40(&own, flags & 10);
                if (d->unk4 == 1)
                    d->unk4 = sub_24F40(&ownOnline, (flags & 4) | 0x40000000);
            }
            sigUpdate(&own, dst, size);
            sigUpdate(&own, online, readOnline.size);
            sigUpdate(&ownOnline, dst, size);
            sigEnd(&own);
            sigEnd(&ownOnline);
            if (d->unk4 == 1)
                d->unk4 = sub_250C0(&read, &own);
            if (d->unk4 == 1)
                d->unk4 = sub_250C0(&readOnline, &ownOnline);
            if (d->unk4 == 1 && (flags & 0x10))
                sub_25180(&readOnline);
            sub_251D0(&ownOnline);
            sub_251D0(&own);
            if (online)
                memFree(online);
            sub_251D0(&readOnline);
            sub_251D0(&read);
        }
        CloseHandle(handle);
        return d->unk4;
    }
    d->unk4 = sub_24900(GetLastError(), 8);
    return d->unk4;
}

int sub_25670(int device, char *name)
{
    SaveDevice *d = &g_cardDevices[device];
    char root[5];
    wide wideName[260];

    if (!sub_24E60(device)) {
        d->unk4 = 6;
        return 6;
    }
    sprintf(root, "%c:\\", d->mounted);
    toWide(wideName, name);
    d->unk4 = sub_24900(XDeleteSaveGame(root, wideName), 11);
    return d->unk4;
}

/* checks data that ends with a signature of the servers; length: without it */
int sub_25710(void *data, unsigned int size, int *length, int flags)
{
    Signature read, own;
    unsigned int n;
    int result;

    sigInit(&read);
    sigInit(&own);
    read.flags = 8;
    read.size = XCalculateSignatureGetSize(8);
    if (size <= (unsigned int)read.size)
        return 7;
    n = size - read.size;
    result = sub_24F40(&read, (flags & 4) | 0x80000000);
    if (result == 1)
        memcpy(read.data, (char *)data + n, read.size);
    sigEnd(&read);
    if (result == 1)
        result = sub_24F40(&own, (flags & 4) | 0x40000000);
    sigUpdate(&own, data, n);
    sigEnd(&own);
    if (result == 1) {
        result = sub_250C0(&read, &own);
        if (result == 1 && (flags & 0x10))
            sub_25180(&read);
    }
    sub_251D0(&own);
    sub_251D0(&read);
    if (length)
        *length = n;
    return result;
}

static __inline void deviceAdd(SaveDevice *d)
{
    d->used = 1;
    d->pad1[0] = 1;
    d->mounted = 0;
    d->unk4 = 1;
}

/* what went wrong with a device, as a text. op: 1 = loading, 2 = saving, 3 = deleting (guesses); name: of the save; kind: what is in it */
char *sub_24950(int device, int error, char *dst, int op, char *name, char *kind)
{
    SaveDevice *d = 0;

    if ((unsigned int)device < 11)
        d = &g_cardDevices[device];
    switch (error) {
    case 1:
    case 2:
        break;
    case 4:
    case 6:
        if (d) {
            switch (op) {
            case 1:  sub_3D7F0(dst, sub_3D7B0(6524), "s", d->unk10); break;
            case 2:  sub_3D7F0(dst, sub_3D7B0(6525), "s", d->unk10); break;
            case 3:  sub_3D7F0(dst, sub_3D7B0(6526), "s", d->unk10); break;
            default: sub_3D7F0(dst, sub_3D7B0(6523), "s", d->unk10); break;
            }
        }
        break;
    case 7:
    case 12:
        if (kind)
            sub_3D7F0(dst, sub_3D7B0(6535), "s", kind);
        else
            strcpy(dst, sub_3D7B0(6536));
        break;
    case 11:
        if (d) {
            if (name)
                sub_3D7F0(dst, sub_3D7B0(6527), "ss", name, d->unk10);
            else
                sub_3D7F0(dst, sub_3D7B0(6532), d->unk10);
        }
        break;
    case 8:
        if (d) {
            if (name)
                sub_3D7F0(dst, sub_3D7B0(6528), "ss", name, d->unk10);
            else
                sub_3D7F0(dst, sub_3D7B0(6533), d->unk10);
        }
        break;
    case 5:
        strcpy(dst, sub_3D7B0(6537));
        break;
    default:
        if (d) {
            switch (op) {
            case 1:
                if (name)
                    sub_3D7F0(dst, sub_3D7B0(6528), "ss", name, d->unk10);
                else
                    sub_3D7F0(dst, sub_3D7B0(6533), d->unk10);
                break;
            case 2:
                if (name)
                    sub_3D7F0(dst, sub_3D7B0(6530), "ss", name, d->unk10);
                else
                    sub_3D7F0(dst, sub_3D7B0(6531), d->unk10);
                break;
            case 3:
                if (name)
                    sub_3D7F0(dst, sub_3D7B0(6527), "ss", name, d->unk10);
                else
                    sub_3D7F0(dst, sub_3D7B0(6532), d->unk10);
                break;
            default:
                strcpy(dst, sub_3D7B0(6536));
                break;
            }
        }
        break;
    }
    return dst;
}

/* the devices there are at the start */
void sub_25860(void)
{
    char root[5];
    int devices;
    unsigned int i;

    sprintf(root, "%c:\\", g_cardDevices[9].mounted);
    GetVolumeInformationA(root, 0, 0, &g_cardDevices[9].unkC, 0, 0, 0, 0);
    sprintf(root, "%c:\\", g_cardDevices[10].mounted);
    GetVolumeInformationA(root, 0, 0, &g_cardDevices[10].unkC, 0, 0, 0, 0);
    devices = XGetDevices(XDEVICE_TYPE_MEMORY_UNIT_TABLE);
    for (i = 0; i < 8; i++) {
        SaveDevice *d = &g_cardDevices[i];
        d->pad1[0] = 0;
        d->pad1[1] = 0;
        d->used = 0;
        d->unk4 = 1;
        if (devices & d->unk8)
            deviceAdd(d);
    }
}

int sub_25980(void)
{
    int added = 0, removed = 0;
    unsigned int i;

    strcpy(g_cardDevices[9].unk10, sub_3D7B0(6514));
    strcpy(g_cardDevices[10].unk10, sub_3D7B0(6514));
    if (XGetDeviceChanges(XDEVICE_TYPE_MEMORY_UNIT_TABLE, &added, &removed)) {
        for (i = 0; i < 8; i++) {
            SaveDevice *d = &g_cardDevices[i];
            d->pad1[0] = 0;
            d->pad1[1] = 0;
            if (removed & d->unk8) {
                d->used = 0;
                d->pad1[1] = 1;
                if (d->mounted)
                    sub_24D80(i);
            }
        }
        for (i = 0; i < 8; i++) {
            if (added & g_cardDevices[i].unk8)
                deviceAdd(&g_cardDevices[i]);
        }
    }
    for (i = 0; i < 8; i++) {
        SaveDevice *d = &g_cardDevices[i];
        if (d->used && !d->mounted && d->unk4 == 1)
            sub_24B30(i);
    }
    return added | removed;
}

char sub_25B80(unsigned int device)
{
    if (sub_24E60(device))
        return g_cardDevices[device].mounted;
    return 0;
}

int sub_25BB0(unsigned int device)
{
    if (device < 11 && g_cardDevices[device].used && g_cardDevices[device].mounted)
        return g_cardDevices[device].unkC;
    return 0;
}

/* 16 KB blocks needed for a save */
int saveBlocksNeeded(int size)
{
    unsigned int total, blocks;
    int sig8 = XCalculateSignatureGetSize(8);
    int sig0 = XCalculateSignatureGetSize(0);
    if (!size) {
        total = (sig8 + sig0) * 2 + 40788;
        blocks = total / 16384 + 5;
    } else {
        total = sig8 + sig0 + size;
        blocks = total / 16384 + 2;
    }
    if (total % 16384)
        blocks++;
    return blocks;
}

/* blocks of 16 KB on a device: all of them, and those that are free */
char sub_25C30(unsigned int device, int *total, int *blocks)
{
    unsigned __int64 space[3] = {0, 0, 0};
    SaveDevice *d = &g_cardDevices[device];
    int ok = 0;

    if (sub_24E60(device)) {
        char root[5];
        sprintf(root, "%c:\\", d->mounted);
        ok = GetDiskFreeSpaceExA(root, &space[0], &space[1], &space[2]);
        if (blocks)
            *blocks = (int)(space[0] >> 14);
        if (total)
            *total = (int)(space[1] >> 14);
    }
    d->unk4 = sub_24900(GetLastError(), 1);
    return ok;
}

/* the blocks as text */
char sub_25D60(unsigned int device, char *text)
{
    unsigned int blocks, total;
    char totalText[12], freeText[12];

    if (sub_25C30(device, (int *)&total, (int *)&blocks)) {
        if (blocks > 50000)
            strcpy(freeText, "50000+");
        else
            sprintf(freeText, "%d", blocks);
        if (total > 50000)
            strcpy(totalText, "50000+");
        else
            sprintf(totalText, "%d", total);
        sub_3D7F0(text, sub_3D7B0(6515), "ss", freeText, totalText);
        return 1;
    }
    *text = 0;
    return 0;
}

/* calls it for each save of a device; name: the file whose size and date count */
void sub_25E40(int device, char *name, void *callback, int arg)
{
    SaveDevice *d = &g_cardDevices[device];
    char root[5], full[264];
    SaveFind find;
    SaveEntry entry;
    FileTime local;
    SystemTime time;
    int handle, file, size, sigSize;

    if (device != 10 && sub_24E60(device)) {
        sprintf(root, "%c:\\", d->mounted);
        handle = XFindFirstSaveGame(root, &find);
        if (handle != -1) {
            do {
                size = 0;
                if (name) {
                    sprintf(full, "%s%s", find.path, name);
                    file = CreateFileA(full, 0x80000000, 1, 0, 3, 0, 0);
                    if (file != -1) {
                        size = GetFileSize(file, 0);
                        CloseHandle(file);
                    }
                }
                sigSize = XCalculateSignatureGetSize(0);
                sub_248A0(entry.name, find.name, sizeof(entry.name));
                strcpy(entry.path, find.path);
                FileTimeToLocalFileTime(&find.file.written, &local);
                FileTimeToSystemTime(&local, &time);
                entry.date = datePack(time.year, time.month, time.day, time.hour, time.minute, time.second);
                entry.device = device;
                entry.size = size - sigSize;
                ((void (*)(int, SaveEntry *))callback)(arg, &entry);
            } while (XFindNextSaveGame(handle, &find));
            XFindClose(handle);
        }
    }
}

/* the same for content on the hard disk */
void sub_25FF0(int device, char *name, void *callback, int arg)
{
    SaveDevice *d = &g_cardDevices[device];
    char root[5], full[264];
    ContentFind find;
    SaveEntry entry;
    FileTime local;
    SystemTime time;
    int handle, file, size, sigSize;

    if (device == 10 && sub_24E60(device)) {
        sprintf(root, "%c:\\", d->mounted);
        handle = XFindFirstContent(root, 0, &find);
        if (handle != -1) {
            do {
                size = 0;
                if (name) {
                    sprintf(full, "%s\\%s", find.path, name);
                    file = CreateFileA(full, 0x80000000, 1, 0, 3, 0, 0);
                    if (file == -1)
                        continue;
                    size = GetFileSize(file, 0);
                    CloseHandle(file);
                }
                sigSize = XCalculateSignatureGetSize(0);
                sub_248A0(entry.name, find.name, sizeof(entry.name));
                sprintf(entry.path, "%s\\", find.path);
                FileTimeToLocalFileTime(&find.file.written, &local);
                FileTimeToSystemTime(&local, &time);
                entry.date = datePack(time.year, time.month, time.day, time.hour, time.minute, time.second);
                entry.device = 10;
                entry.size = size - sigSize;
                ((void (*)(int, SaveEntry *))callback)(arg, &entry);
            } while (XFindNextContent(handle, &find));
            XFindClose(handle);
        }
    }
}

/* takes a save with the right name and, when asked for, the right sum */
void sub_261B0(SaveSearch *search, SaveEntry *entry)
{
    if (strcmp(entry->name, search->name) == 0) {
        if (search->crc) {
            void *data = memAlloc((search->size + 15) & ~15, 0);
            memset(data, 0, (search->size + 15) & ~15);
            if (sub_25280(entry->device, entry->path, search->file, data, search->size, 0) == 1 && crc32Check(data, search->size, search->crc)) {
                *search->device = entry->device;
                strncpy(search->path, entry->path, sizeof(search->path));
            }
            memFree(data);
        } else {
            *search->device = entry->device;
            strncpy(search->path, entry->path, sizeof(search->path));
        }
    }
}

void sub_262D0(SaveSearch *search, DeviceEntry *entry)
{
    if (*search->device == -1 && (!search->serial || g_cardDevices[entry->device].unkC == search->serial))
        sub_25E40(entry->device, search->file, sub_261B0, (int)search);
}

/* the device that holds a save, or -1; its folder goes to path */
int sub_26320(char *file, char *name, int size, int crc, int serial, int device, char *path)
{
    SaveSearch search;
    int found = -1;

    search.name = name;
    search.file = file;
    search.device = &found;
    search.size = size;
    search.crc = crc;
    search.serial = serial;
    sub_24EC0(device, sub_262D0, (int)&search);
    if (path && sub_24E60(found))
        strncpy(path, search.path, sizeof(search.path));
    return found;
}

/* writes a file of a save; flags as for sub_25280, 1 = look first whether there is room, 0x20 = write the signature that was kept */
int sub_263E0(int device, char *file, char *name, void *data, unsigned int size, int flags)
{
    SaveDevice *d = &g_cardDevices[device];
    char root[5], path[260], full[260];
    wide wideName[260];
    int handle, put;
    unsigned int blocks = 0, result;

    d->unk4 = 1;
    if (!sub_24E60(device)) {
        d->unk4 = 6;
        return 6;
    }
    if (flags & 1) {
        if (!sub_25C30(device, 0, (int *)&blocks)) {
            d->unk4 = sub_24900(GetLastError(), 2);
            return d->unk4;
        }
        if (blocks < (unsigned int)saveBlocksNeeded(size)) {
            d->unk4 = 2;
            return 2;
        }
    }
    sprintf(root, "%c:\\", d->mounted);
    toWide(wideName, name);
    result = XCreateSaveGame(root, wideName, 4, 0, path, sizeof(path));
    if (result) {
        d->unk4 = sub_24900(result, 3);
        return d->unk4;
    }
    sprintf(full, "%s%s", path, file);
    handle = CreateFileA(full, 0x40000000, 0, 0, 4, 0x80, 0);
    if (handle != -1) {
        Signature own, online;

        sigInit(&own);
        sigInit(&online);
        if (d->unk4 == 1)
            d->unk4 = sub_24F40(&own, flags & 10);
        if (d->unk4 == 1)
            d->unk4 = sub_24F40(&online, flags & 0x24);
        if (data && size) {
            if (online.handle != -1)
                XCalculateSignatureUpdate(online.handle, data, size);
            if (own.handle != -1)
                XCalculateSignatureUpdate(own.handle, data, size);
        }
        sigEnd(&online);
        sigUpdate(&own, online.data, online.size);
        sigEnd(&own);
        if (d->unk4 == 1) {
            if (!WriteFile(handle, data, size, &put, 0) || put != size)
                d->unk4 = sub_24900(GetLastError(), 3);
        }
        if (d->unk4 == 1)
            d->unk4 = sub_25070(&online, handle);
        if (d->unk4 == 1)
            d->unk4 = sub_25070(&own, handle);
        if (d->unk4 == 1 && (flags & 0x10))
            sub_25180(&online);
        sub_251D0(&online);
        sub_251D0(&own);
        SetEndOfFile(handle);
        CloseHandle(handle);
    } else {
        d->unk4 = sub_24900(GetLastError(), 3);
    }
    if (d->unk4 != 1)
        XDeleteSaveGame(root, wideName);
    return d->unk4;
}

/* writes a whole piece of a file: 1 when all of it got there */
static __inline int writeAll(int file, void *data, unsigned int size)
{
    int put;
    return WriteFile(file, data, size, &put, 0) && put == size;
}

/* the same for content with a signature of the servers at its end; the first number from crc on that is free */
int sub_26740(int device, char *file, char *name, int crc, void *data, unsigned int size, int flags)
{
    SaveDevice *d = &g_cardDevices[device];
    char path[260], full[260];
    wide wideName[260];
    int handle, length;
    unsigned int blocks = 0, tries = 0;

    d->unk4 = 1;
    if (!sub_24E60(device)) {
        d->unk4 = 6;
        return 6;
    }
    if (flags & 1) {
        if (!sub_25C30(device, 0, (int *)&blocks)) {
            d->unk4 = sub_24900(GetLastError(), 2);
            return d->unk4;
        }
        if (blocks < (unsigned int)saveBlocksNeeded(size)) {
            d->unk4 = 2;
            return 2;
        }
    }
    d->unk4 = sub_25710(data, size, &length, flags);
    if (d->unk4 != 1)
        return d->unk4;
    for (;;) {
        unsigned __int64 id = ((unsigned __int64)0x45410066 << 32) | (unsigned int)crc;
        toWide(wideName, name);
        if (!XGetContentInstallLocationFromIDs(0, id, path)) {
            d->unk4 = sub_24900(GetLastError(), 3);
            return d->unk4;
        }
        sprintf(full, "%s\\%s", path, file);
        fileMakeDirs(full);
        if (!XCreateContentSimple(0, id, 0, wideName, path)) {
            d->unk4 = sub_24900(GetLastError(), 3);
            return d->unk4;
        }
        handle = CreateFileA(full, 0x40000000, 0, 0, 1, 0x80, 0);
        if (handle != -1) {
            Signature own, online;

            sigInit(&own);
            sigInit(&online);
            if (d->unk4 == 1)
                d->unk4 = sub_24F40(&own, flags & 10);
            if (d->unk4 == 1)
                d->unk4 = sub_24F40(&online, (flags & 4) | 0x80000000);
            memcpy(online.data, (char *)data + length, online.size);
            sigEnd(&online);
            sigUpdate(&own, data, size);
            sigEnd(&own);
            if (d->unk4 == 1) {
                if (!writeAll(handle, data, length))
                    d->unk4 = sub_24900(GetLastError(), 3);
                if (d->unk4 == 1)
                    d->unk4 = sub_25070(&online, handle);
                if (d->unk4 == 1)
                    d->unk4 = sub_25070(&own, handle);
            }
            if (d->unk4 == 1 && (flags & 0x10))
                sub_25180(&online);
            sub_251D0(&online);
            sub_251D0(&own);
            SetEndOfFile(handle);
            CloseHandle(handle);
            break;
        }
        if (tries >= 10) {
            d->unk4 = sub_24900(GetLastError(), 3);
            break;
        }
        crc++;
        tries++;
    }
    if (d->unk4 != 1)
        XRemoveContent(path);
    return d->unk4;
}
