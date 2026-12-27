/* flags: /GS */
/* the clock and the lock of the library on this machine (the original's name of the file is not known) */
#include "fesl/base.h"

/* 8 bytes, table 0x4B3600, the one object is at 0x771C64 */
class Platform : public FeslClock {
public:
    Platform() { mutex = CreateMutex(0, FALSE, 0); }
    virtual ~Platform();                                            /* 0x3ABD90 */
    virtual void wait(int milliseconds);                            /* 0x3ABD30 */
    virtual unsigned int now();                                     /* 0x3C0CC0 */
    virtual void lock();                                            /* 0x3ABD40 */
    virtual void unlock();                                          /* 0x3ABD70 */
    HANDLE mutex;                                                   /* 0x04 */
};
ASSERT_SIZE(Platform, 8);

static Platform gPlatform;

FeslClock *sub_3ABD20(void)
{
    return &gPlatform;
}

void Platform::wait(int milliseconds)
{
    Sleep(milliseconds);
}

unsigned int Platform::now()
{
    return GetTickCount();
}

void Platform::lock()
{
    if (WaitForSingleObject(mutex, INFINITE) != WAIT_OBJECT_0)
        sub_3AA340()->v04("Error entering critical section\n");
}

void Platform::unlock()
{
    if (!ReleaseMutex(mutex))
        sub_3AA340()->v04("Error leaving critical section\n");
}

inline Platform::~Platform()
{
    if (mutex)
        CloseHandle(mutex);
}
