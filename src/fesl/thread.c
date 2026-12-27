/* the library's thread, its locks and the clock, in C (the original's name of the file is not known) */
#include "fesl/platform.h"

static FeslLock g_feslLock;                                             /* 0x772378 */
static struct { FeslIdleCall *call; void *arg; } g_threadCalls[32];     /* 0x7723A0 */
static FeslLock g_threadLock;                                           /* 0x7724A0 taken while the calls run */
static int g_threadCallCount;                                           /* 0x7724C8 */
static HANDLE g_thread;                                        /* 0x7724CC 0 = it is to end */
static int g_threadRuns = -1;                                  /* 0x54D790 */

unsigned int sub_3C0CC0(void)
{
    return GetTickCount();
}

void sub_3C0CD0(FeslLock *lock)
{
    if (lock == 0)
        lock = &g_feslLock;
    lock->owner = 0;
    lock->count = 0;
    lock->taken = 0;
    InitializeCriticalSection(&lock->section);
}

void sub_3C0D00(FeslLock *lock)
{
    if (lock == 0)
        lock = &g_feslLock;
    lock->taken = 0;
}

/* two endings, one for each question (the lock is mine already; I have just got it): shown by the store of the count in front of the next load where this stands inlined (0x3C0F3D in 0x3C0F00) */
int sub_3C0D20(FeslLock *lock)
{
    if (lock == 0)
        lock = &g_feslLock;
    if (lock->owner == GetCurrentThreadId()) {
        lock->count++;
        return 1;
    }
    if (InterlockedExchange(&lock->taken, 1) != 0)
        return 0;
    EnterCriticalSection(&lock->section);
    lock->owner = GetCurrentThreadId();
    lock->count++;
    return 1;
}

void sub_3C0D70(FeslLock *lock)
{
    FeslLock *own = lock ? lock : &g_feslLock;

    while (!sub_3C0D20(lock)) {
        EnterCriticalSection(&own->section);
        if (InterlockedExchange(&own->taken, 1) == 0) {
            own->owner = GetCurrentThreadId();
            own->count++;
            break;
        }
        LeaveCriticalSection(&own->section);
        Sleep(1);
    }
}

void sub_3C0E00(FeslLock *lock)
{
    if (lock == 0)
        lock = &g_feslLock;
    if (lock->count > 1) {
        lock->count--;
    } else {
        lock->owner = 0;
        lock->count = 0;
        lock->taken = 0;
        LeaveCriticalSection(&lock->section);
    }
}

void sub_3C0E30(FeslIdleCall *call, void *arg)
{
    if (call && arg) {
        g_threadCalls[g_threadCallCount].call = call;
        g_threadCalls[g_threadCallCount].arg = arg;
        g_threadCallCount++;
    }
}

void sub_3C0E60(FeslIdleCall *call, void *arg)
{
    int i;

    if (call && arg) {
        for (i = 0; i < g_threadCallCount; i++) {
            if (g_threadCalls[i].call == call && g_threadCalls[i].arg == arg) {
                g_threadCalls[i].call = 0;
                g_threadCalls[i].arg = 0;
                break;
            }
        }
    }
}

void sub_3C0EC0(void)
{
    sub_3C0D70(&g_threadLock);
    sub_3C0E00(&g_threadLock);
}

/* one round of the calls; a place that was given back is filled with the last one */
static void sub_3C0F00(void)
{
    int i;
    FeslIdleCall *call;
    void *arg;

    if (sub_3C0D20(&g_threadLock)) {
        for (i = 0; i < g_threadCallCount; i++) {
            call = g_threadCalls[i].call;
            arg = g_threadCalls[i].arg;
            if (call && arg) {
                call(arg);
            } else {
                g_threadCalls[i].call = g_threadCalls[g_threadCallCount - 1].call;
                g_threadCalls[i].arg = g_threadCalls[g_threadCallCount - 1].arg;
                g_threadCalls[g_threadCallCount - 1].call = 0;
                g_threadCalls[g_threadCallCount - 1].arg = 0;
                g_threadCallCount--;
                i--;
            }
        }
        sub_3C0E00(&g_threadLock);
    }
}

/* the original gives back no 4 bytes at its end, as a thread's function should: it has no argument */
static void sub_3C0FE0(void)
{
    g_threadRuns = 1;
    while (g_thread) {
        sub_3C0F00();
        Sleep(50);
    }
    g_threadRuns = 0;
}

void sub_3C1020(int priority)
{
    DWORD id;

    g_threadCallCount = 0;
    g_threadRuns = -1;
    sub_3C0CD0(&g_feslLock);
    sub_3C0CD0(&g_threadLock);
    g_thread = (HANDLE)1;
    g_thread = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)sub_3C0FE0, 0, 0, &id);
    if (g_thread) {
        SetThreadPriority(g_thread, priority);
        CloseHandle(g_thread);
    }
}

void sub_3C10B0(void)
{
    g_thread = 0;
    while (g_threadRuns > 0)
        Sleep(1);
    sub_3C0D00(&g_feslLock);
    sub_3C0D00(&g_threadLock);
}
