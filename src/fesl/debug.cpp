/* flags: /GS */
/* messages for the developers */
#include <stdio.h>
#include <stdarg.h>
#include "fesl/debug.h"
#define SOURCE FESL_SOURCE("debug.cpp")

static Debug *gDebug;                                               /* 0x771C54 */

void Debug::listen(int newArg, void (*newCallback)(int))
{
    callback = (DebugCallback)newCallback;
    arg = newArg;
}

void Debug::v04(const char *text)
{
    if (callback)
        callback(arg, text);
}

/* a new buffer, larger than size */
void Debug::sub_3AA2D0(unsigned int size)
{
    if (mVarArgBuffer) {
        sub_3ABBE0()->release(mVarArgBuffer, 0);
        mVarArgBuffer = 0;
        mVarArgBufferSize = 0;
    }
    mVarArgBufferSize = (size & ~7) + 128;
    mVarArgBuffer = (char *)sub_3ABBE0()->alloc(mVarArgBufferSize, 0);
    memset(mVarArgBuffer, 0, mVarArgBufferSize);
}

FeslLog *sub_3AA340(void)
{
    return gDebug;
}

/* who gets the texts when nobody has asked for them */
static void sub_3AA350(int arg, const char *text)
{
    printf("%s", text);
}

void sub_3AA360()
{
    delete gDebug;
    gDebug = 0;
}

Debug::~Debug()
{
    sub_3ABBE0()->release(mVarArgBuffer, 0);
}

void Debug::print(int size, const char *format, ...)
{
    va_list args;

    if ((unsigned int)size > mVarArgBufferSize || !mVarArgBuffer)
        sub_3AA2D0(size);
    va_start(args, format);
    vsprintf(mVarArgBuffer, format, args);
    va_end(args);
    v04(mVarArgBuffer);
    FESL_ASSERT(!mVarArgBuffer[mVarArgBufferSize - 1], 123);
}

int Debug::failed(const char *test, const char *file, int line)
{
    char buf[384];

    sprintf(buf, "assert '%.128s' at %.128s:%ld failed\n", test, file, line);
    FESL_ASSERT(strlen(buf) < sizeof(buf), 137);
    v04(buf);
    return 0;
}

int Debug::error(int code, const char *test, const char *file, int line)
{
    char buf[384];

    if (code) {
        sprintf(buf, "error %d from '%.128s' at %.128s:%ld\n", code, test, file, line);
        FESL_ASSERT(strlen(buf) < sizeof(buf), 161);
        v04(buf);
    }
    return 0;
}

Debug::Debug()
{
    callback = sub_3AA350;
    arg = 0;
    mVarArgBuffer = 0;
    mVarArgBufferSize = 0;
}

void sub_3AA570()
{
    if (!gDebug)
        gDebug = new Debug;
}
