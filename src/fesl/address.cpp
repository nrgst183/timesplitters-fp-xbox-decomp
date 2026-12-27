/* flags: /GS */
#include <stdio.h>
#include "fesl/util.h"
#define SOURCE FESL_SOURCE("address.cpp")

FeslAddressBase::FeslAddressBase()
{
    type = 0;
    ip = 0;
    port = 0;
}

FeslAddressBase::~FeslAddressBase()
{
}

/* from "1.2.3.4" */
void FeslAddress::sub_3A9D50(const char *text, int newPort)
{
    int a, b, c, d;

    sscanf(text, "%d.%d.%d.%d", &a, &b, &c, &d);
    ip = (((((a << 8) + b) << 8) + c) << 8) + d;
    port = newPort;
}

void FeslXboxAddress::sub_3A9DB0(const char *text, int newPort)
{
    sub_3A9CB0(name, sizeof(name), text);
    port = newPort;
}

/* as text */
void FeslAddressBase::sub_3A9DE0(char *out, unsigned int size)
{
    if (size < 17)
        FESL_ASSERT(false, 50);
    sprintf(out, "%u.%u.%u.%u", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
}
