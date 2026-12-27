/* flags: /GS */
/* the one library that runs, with its memory and its log when the game has made none */
#include "fesl/hubsingle.h"
#include "fesl/debug.h"
#define SOURCE FESL_SOURCE("hubsingle.cpp")


ServiceHubImpl *ServiceHubImpl::gInstance;
static bool g_madeAllocator;                                        /* 0x771C5C */
static bool g_madeDebug;                                            /* 0x771C5D */

void sub_3AB8F0(const char *client, const char *key, char *locale, const char *version, int a, int b)
{
    if (!gAllocator) {
        sub_3ABD10(0, 0);
        g_madeAllocator = true;
    }
    if (!sub_3AA340()) {
        sub_3AA570();
        g_madeDebug = true;
    }
    FESL_ASSERT(!ServiceHubImpl::gInstance, 53);
    ServiceHubImpl::gInstance = new ServiceHubImpl(client, key, locale, version, a, b);
}

/* the game knows it as sub_3AB990 and as a FeslCore */
ServiceHubImpl *HubSingle::Instance()
{
    return ServiceHubImpl::gInstance;
}

void sub_3AB9A0()
{
    if (ServiceHubImpl::gInstance) {
        ServiceHubImpl::gInstance->sub_3AA8D0();
        delete ServiceHubImpl::gInstance;
        ServiceHubImpl::gInstance = 0;
    }
    if (g_madeDebug)
        sub_3AA360();
    if (g_madeAllocator)
        sub_3ABC80();
}
