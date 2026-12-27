#include <xtl.h>
#include <string.h>

#ifndef ERROR_NO_USER_BUFFER
#define ERROR_NO_USER_BUFFER 1784
#endif

/* low level file access: numbered handles with 2 KB sector caching, and asynchronous streams */

#include "cpu.h"
#include "system.h"
#include "game.h"
#include "drawcalls.h"

#define MAX_FILES   40
#define MAX_STREAMS 200
#define SECTOR      2048

typedef struct StreamFile {
    OVERLAPPED         ov;          /* 0x00 */
    HANDLE             handle;      /* 0x14 */
    int                base;        /* 0x18 start offset inside the file */
    unsigned int       size;        /* 0x1C */
    char               ownsHandle;  /* 0x20 */
    union {
        int            id;          /* 0x24 slot number + 0x10000 */
        short          slot;
    };
    int                request;     /* 0x28 bytes in the current read */
    int                remaining;   /* 0x2C */
    int                deadline;    /* 0x30 */
    int                state;       /* 0x34 1 = ready to read, 2 = read pending */
    char              *dst;         /* 0x38 */
    struct StreamFile *prev;        /* 0x3C */
    struct StreamFile *next;        /* 0x40 */
} StreamFile;

static int         g_fileFirstUse = 1;
static HANDLE      g_fileThread = INVALID_HANDLE_VALUE;
static int         g_fileCacheOwner = -1;
static int         g_fileCacheOffset = -1;
static char        g_streamFirstUse = 1;
static int         g_filePos[MAX_FILES];
static char        g_fileNames[MAX_FILES][128];
static HANDLE      g_fileHandles[MAX_FILES];
static StreamFile  g_streams[MAX_STREAMS];
static StreamFile  g_streamList;
static StreamFile *g_streamCurrent;
static int         g_numStreams;
static HANDLE      g_streamEvent;
static char        g_filePath[128];
static char        g_filePathRead[264];        /* 257 to 264: the room up to g_fileCache. Which of them is a guess */
static char        g_fileCache[SECTOR];


static int fileAllocSlot(void)
{
    int i;
    if (g_fileFirstUse) {
        for (i = 0; i < MAX_FILES; i++)
            g_fileHandles[i] = INVALID_HANDLE_VALUE;
        g_fileFirstUse = 0;
    }
    for (i = 0; i < MAX_FILES; i++)
        if (g_fileHandles[i] == INVALID_HANDLE_VALUE)
            return i;
    return -1;
}

static char *filePathWrite(char *name)
{
    int i, len;
    char *p = strstr(name, ":");
    if (p) p++;
    else p = name;
    strcpy(g_filePath, "d:\\");
    strcat(g_filePath, p);
    len = strlen(g_filePath);
    for (i = 0; i < len; i++)
        if (g_filePath[i] == '/')
            g_filePath[i] = '\\';
    return g_filePath;
}

static char *filePathRead(char *name)
{
    int i, len;
    char *p = strstr(name, ":");
    if (p) p++;
    else p = name;
    strcpy(g_filePathRead, "d:\\");
    strcat(g_filePathRead, p);
    len = strlen(g_filePathRead);
    for (i = 0; i < len; i++)
        if (g_filePathRead[i] == '/')
            g_filePathRead[i] = '\\';
    return g_filePathRead;
}

char *fileGetPath(char *name)
{
    return filePathRead(name);
}

/* NONMATCHING: esi/ebp are swapped */
int fileRead(int file, char *dst, int size)
{
    OVERLAPPED ov;
    DWORD read, got;
    int pos, skip, n, left, total;

    if (file < 0 || file >= MAX_FILES || g_fileHandles[file] == INVALID_HANDLE_VALUE)
        return -1;
    left = size;
    total = 0;
    if (g_fileThread != INVALID_HANDLE_VALUE)
        SuspendThread(g_fileThread);
    pos = g_filePos[file];
    ov.Offset = pos & ~(SECTOR - 1);
    ov.OffsetHigh = 0;
    ov.hEvent = 0;
    __wbinvd();
    skip = pos & (SECTOR - 1);
    if (skip) {
        if (g_fileCacheOwner == file && g_fileCacheOffset == ov.Offset) {
            got = SECTOR;
        } else {
            if (!ReadFile(g_fileHandles[file], g_fileCache, SECTOR, &read, &ov))
                if (GetLastError() != ERROR_IO_PENDING)
                    sub_235E0();
            if (!GetOverlappedResult(g_fileHandles[file], &ov, &got, TRUE))
                if (GetLastError() != ERROR_IO_PENDING)
                    sub_235E0();
            g_fileCacheOwner = file;
            g_fileCacheOffset = ov.Offset;
        }
        n = SECTOR - skip;
        if (n > size)
            n = size;
        memcpy(dst, g_fileCache + skip, n);
        dst += n;
        total += (int)got > n ? n : got;
        left -= n;
        ov.Offset += SECTOR;
    }
    n = left & ~(SECTOR - 1);
    if (n) {
        if (!ReadFile(g_fileHandles[file], dst, n, &read, &ov))
            if (GetLastError() != ERROR_IO_PENDING)
                sub_235E0();
        if (!GetOverlappedResult(g_fileHandles[file], &ov, &got, TRUE))
            if (GetLastError() != ERROR_IO_PENDING)
                sub_235E0();
        dst += n;
        left -= n;
        total += got;
        ov.Offset += n;
    }
    if (left) {
        if (g_fileCacheOwner == file && g_fileCacheOffset == ov.Offset) {
            got = left;
        } else {
            if (!ReadFile(g_fileHandles[file], g_fileCache, SECTOR, &read, &ov))
                if (GetLastError() != ERROR_IO_PENDING)
                    sub_235E0();
            if (!GetOverlappedResult(g_fileHandles[file], &ov, &got, TRUE))
                if (GetLastError() != ERROR_IO_PENDING)
                    sub_235E0();
            g_fileCacheOwner = file;
            g_fileCacheOffset = ov.Offset;
        }
        memcpy(dst, g_fileCache, left);
        total += (int)got > left ? left : got;
    }
    if (total != size)
        sub_235E0();
    g_filePos[file] += size;
    if (g_fileThread != INVALID_HANDLE_VALUE)
        ResumeThread(g_fileThread);
    return total;
}

int fileSeek(int file, int offset, int whence)
{
    if (file < 0 || file >= MAX_FILES || g_fileHandles[file] == INVALID_HANDLE_VALUE)
        return -1;
    if (whence == 0)
        g_filePos[file] = GetFileSize(g_fileHandles[file], 0) + offset;
    else if (whence == 1)
        g_filePos[file] = offset;
    return g_filePos[file];
}

int fileClose(int file)
{
    if (file < 0 || file >= MAX_FILES || g_fileHandles[file] == INVALID_HANDLE_VALUE)
        return 1;
    CloseHandle(g_fileHandles[file]);
    g_fileNames[file][0] = 0;
    g_fileHandles[file] = INVALID_HANDLE_VALUE;
    if (g_fileCacheOwner == file) {
        g_fileCacheOwner = -1;
        return 1;
    }
    return 1;
}

int fileGetSortKey(int file, int offset)
{
    int key;
    if (file < 0 || file >= MAX_FILES || g_fileHandles[file] == INVALID_HANDLE_VALUE)
        return 0;
    key = XGetFilePhysicalSortKey(g_fileHandles[file]);
    if (key == -1)
        return 0;
    return key + offset / SECTOR;
}

__forceinline StreamFile *streamGet(int id)
{
    id &= 0xFFFF;
    if (id >= 0 && id < MAX_STREAMS)
        return &g_streams[id];
    return 0;
}

static void streamPickNext(void)
{
    StreamFile *best = 0;
    StreamFile *s;
    for (s = g_streamList.next; s != &g_streamList; s = s->next)
        if (!best || s->deadline < best->deadline)
            best = s;
    g_streamCurrent = best;
}

static void streamUnlink(StreamFile *s)
{
    if (s->prev)
        s->prev->next = s->next;
    if (s->next)
        s->next->prev = s->prev;
    s->next = 0;
    s->prev = 0;
    if (g_streamCurrent == s)
        g_streamCurrent = 0;
}

static void streamInit(void)
{
    int i;
    for (i = 0; i < MAX_STREAMS; i++) {
        g_streams[i].next = 0;
        g_streams[i].prev = 0;
        g_streams[i].handle = INVALID_HANDLE_VALUE;
    }
    g_streamCurrent = 0;
    g_streamList.next = &g_streamList;
    g_streamList.prev = &g_streamList;
}

static int streamAlloc(void)
{
    int i;
    if (g_streamFirstUse) {
        streamInit();
        g_streamFirstUse = 0;
        g_streamEvent = CreateEvent(0, 0, 0, 0);
    }
    for (i = 0; i < MAX_STREAMS; i++) {
        if (g_streams[i].handle == INVALID_HANDLE_VALUE) {
            g_streams[i].id = i + 0x10000;
            g_numStreams++;
            return i + 0x10000;
        }
    }
    return -1;
}

__forceinline int streamFileSize(HANDLE h)
{
    BY_HANDLE_FILE_INFORMATION info;
    return GetFileInformationByHandle(h, &info) ? info.nFileSizeLow : 0;
}

int streamOpenFile(int file, int base)
{
    int id = streamAlloc();
    if (id != -1) {
        StreamFile *s = streamGet(id);
        __wbinvd();
        s->handle = g_fileHandles[file];
        s->size = streamFileSize(s->handle);
        s->base = base;
        s->ownsHandle = 0;
        s->remaining = 0;
        s->next = 0;
        s->prev = 0;
    }
    return id;
}

int streamOpenName(char *name, int base)
{
    int id = streamAlloc();
    if (id != -1) {
        StreamFile *s = streamGet(id);
        __wbinvd();
        s->handle = CreateFile(filePathRead(name), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING,
                               FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING, 0);
        if (s->handle != INVALID_HANDLE_VALUE) {
            s->size = streamFileSize(s->handle);
            s->base = base;
            s->ownsHandle = 1;
            s->remaining = 0;
            s->next = 0;
            s->prev = 0;
            return id;
        }
    }
    return -1;
}

int streamRead(int id, char *dst, int offset, int size, int late)
{
    StreamFile *s = streamGet(id);
    if (!s)
        return 0;
    __wbinvd();
    s->ov.Offset = s->base + offset;
    s->ov.OffsetHigh = 0;
    s->ov.hEvent = 0;
    s->remaining = (size + SECTOR - 1) & ~(SECTOR - 1);
    s->deadline = dword_7497A8 - late;
    s->state = 1;
    s->dst = dst;
    if (!s->next) {
        s->next = g_streamList.next;
        s->prev = &g_streamList;
        g_streamList.next->prev = s;
        g_streamList.next = s;
    }
    return 1;
}

/* the same, due at once */
int sub_29850(int stream, void *dst, int offset, int size)
{
    return streamRead(stream, dst, offset, size, 0);
}

__forceinline void streamFree(int id)
{
    StreamFile *s = streamGet(id);
    if (s) {
        s->slot = 0;
        s->handle = INVALID_HANDLE_VALUE;
        g_numStreams--;
    }
}

int streamClose(int id)
{
    StreamFile *s = streamGet(id);
    if (!s)
        return 0;
    __wbinvd();
    if (s->ownsHandle)
        CloseHandle(s->handle);
    streamUnlink(s);
    streamFree(id);
    return 1;
}

int streamIsDone(int id)
{
    StreamFile *s = streamGet(id);
    if (!s)
        return 1;
    return s->remaining == 0;
}

void streamUpdate(void)
{
    DWORD got;
    int size, ok, err;

    if (g_streamFirstUse) {
        streamInit();
        g_streamFirstUse = 0;
    }
    if (g_streamCurrent) {
        switch (g_streamCurrent->state) {
        case 1:
            __wbinvd();
            size = g_streamCurrent->remaining;
            if (size > 0x40000)
                size = 0x40000;
            g_streamCurrent->ov.hEvent = g_streamEvent;
            ok = ReadFile(g_streamCurrent->handle, g_streamCurrent->dst, size, &got, &g_streamCurrent->ov);
            g_streamCurrent->deadline = dword_7497A8;
            if (!ok) {
                err = GetLastError();
                switch (err) {
                case ERROR_IO_PENDING:
                    g_streamCurrent->request = size;
                    g_streamCurrent->state = 2;
                    return;
                case ERROR_NOT_ENOUGH_MEMORY:
                case ERROR_NO_USER_BUFFER:
                    return;
                case ERROR_HANDLE_EOF:
                    if (got >= (DWORD)size) {
                        streamUnlink(g_streamCurrent);
                        break;
                    }
                default:
                    sub_235E0();
                    return;
                }
            }
            break;
        case 2:
            if (!GetOverlappedResult(g_streamCurrent->handle, &g_streamCurrent->ov, &got, FALSE)) {
                err = GetLastError();
                if (err != ERROR_IO_PENDING && err != ERROR_IO_INCOMPLETE)
                    sub_235E0();
                return;
            }
            if (got == g_streamCurrent->request || g_streamCurrent->ov.Offset + got >= g_streamCurrent->size) {
                g_streamCurrent->deadline = dword_7497A8;
                g_streamCurrent->remaining -= g_streamCurrent->request;
                g_streamCurrent->ov.Offset += g_streamCurrent->request;
                g_streamCurrent->dst += g_streamCurrent->request;
            }
            g_streamCurrent->state = 1;
            if (!g_streamCurrent->remaining)
                streamUnlink(g_streamCurrent);
            break;
        default:
            return;
        }
        streamPickNext();
    } else
        streamPickNext();
}

void fileMakeDirs(char *path)
{
    char dir[256];
    int i = 0;
    int len = strlen(path);

    while (--len && path[len] != '\\' && path[len] != '/')
        ;
    while (i < len) {
        while (i < len && (path[i] == '\\' || path[i] == '/')) {
            dir[i] = path[i];
            i++;
        }
        while (i < len && path[i] != '\\' && path[i] != '/') {
            dir[i] = path[i];
            i++;
        }
        dir[i] = 0;
        CreateDirectory(dir, 0);
    }
}

int fileOpen(char *name, int mode)
{
    DWORD access, share, create, flags;
    int file = fileAllocSlot();

    if (file == -1)
        return -1;
    access = 0;
    create = 0;
    flags = 0;
    if (mode & 1) {
        access = GENERIC_READ;
        create = OPEN_EXISTING;
        share = FILE_SHARE_READ;
        flags = FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING;
    } else {
        share = 0;
    }
    if (mode & 8) {
        access |= GENERIC_WRITE;
        share |= FILE_SHARE_WRITE;
    }
    if (mode & 4)
        create = (create & ~7) | TRUNCATE_EXISTING;
    if (mode & 2) {
        create = (create & ~7) | CREATE_ALWAYS;
        fileMakeDirs(filePathWrite(name));
    }
    if (mode & 8)
        g_fileHandles[file] = CreateFile(filePathWrite(name), access, share, 0, create, flags, 0);
    else
        g_fileHandles[file] = CreateFile(filePathRead(name), access, share, 0, create, flags, 0);
    if ((mode & 4) && g_fileHandles[file] == INVALID_HANDLE_VALUE) {
        if (mode & 8)
            g_fileHandles[file] = CreateFile(filePathWrite(name), access, share, 0, CREATE_NEW, 0, 0);
        else
            g_fileHandles[file] = CreateFile(filePathRead(name), access, share, 0, CREATE_NEW, 0, 0);
    }
    g_filePos[file] = 0;
    if (g_fileHandles[file] == INVALID_HANDLE_VALUE)
        return -1;
    strcpy(g_fileNames[file], name);
    return file;
}
