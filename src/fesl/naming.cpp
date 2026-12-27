/* flags: /GS */
/* the addresses of names, up to four searches at a time */
#include "fesl/naming.h"
#define SOURCE FESL_SOURCE("naming.cpp")

#define NAMING_TOO_MANY_LOOKUPS -1

NamingImpl::NamingImpl(ServiceHubImpl *newHub)
{
    hub = newHub;
    numLookups = 0;
    name50[0] = 0;
    name90Text[0] = 0;
    portD4 = 0;
    portD0 = 0;
}

inline int NamingImpl::freeLookup()
{
    for (int i = 0; i < 4; i++) {
        if (!lookups[i].callback)
            return i;
    }
    return NAMING_TOO_MANY_LOOKUPS;
}

/* 0, or -1 when four are under way */
int NamingImpl::resolve(const char *name, int port, NamingCallback callback, int arg)
{
    if (numLookups < 4) {
        int lookupIndex = freeLookup();
        FESL_ASSERT(lookupIndex != NAMING_TOO_MANY_LOOKUPS, 96);
        lookups[lookupIndex].callback = callback;
        lookups[lookupIndex].arg = arg;
        lookups[lookupIndex].port = port;
        lookups[lookupIndex].lookup = sub_3C1280(name, 10000);
        numLookups++;
        hub->sub_3AACA0(this);
        return 0;
    }
    return -1;
}

/* tells the results of those that are done */
void NamingImpl::idle(unsigned int now)
{
    for (int i = 0; i < 4; i++) {
        Lookup *p = &lookups[i];
        if (p->callback && p->lookup && p->lookup->poll(p->lookup)) {
            if (--numLookups < 1)
                hub->sub_3AACE0(this);
            p->callback(p->arg, p->port, p->lookup->address);
            p->lookup->free(p->lookup);
            p->clear();
        }
    }
}

/* SERVICE.fesl.PART.ea.com */
int NamingImpl::resolveService(const char *service, const char *, const char *part, int port, NamingCallback callback, int arg)
{
    char name[65];

    name[0] = 0;
    strcat(name, service);
    strcat(name, ".fesl");
    if (part && *part) {
        strcat(name, ".");
        strcat(name, part);
    }
    strcat(name, ".ea.com");
    return resolve(name, port, callback, arg);
}

int NamingImpl::resolve90(const char *, const char *, NamingCallback callback, int arg)
{
    return resolve(name90Text, portD4, callback, arg);
}

int NamingImpl::resolve50(const char *, const char *, NamingCallback callback, int arg)
{
    return resolve(name50, portD0, callback, arg);
}

void NamingImpl::set50(const char *name, int port)
{
    strncpy(name50, name, sizeof(name50));
    portD0 = port;
}

void NamingImpl::set90(const char *name, int port)
{
    strncpy(name90Text, name, sizeof(name90Text));
    portD4 = port;
}

const char *NamingImpl::name90()
{
    return name90Text;
}

int NamingImpl::port90()
{
    return portD4;
}

Naming *sub_3B7750(ServiceHubImpl *hub)
{
    return new NamingImpl(hub);
}
