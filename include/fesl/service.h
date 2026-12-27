#ifndef FESL_SERVICE_H
#define FESL_SERVICE_H
/* what all services of the library have in common: the names of the classes are ours */
#include "transactor.h"

/* second base of each service, table 0x4B544C: knows the library it belongs to */
class HubUser {
public:
    HubUser(class ServiceHubImpl *newHub) { hub = newHub; }
    virtual class ServiceHubImpl *getHub() { return hub; }          /* 0x00: 0x3C1140, folded */
    class ServiceHubImpl *hub;                                      /* 0x04 */
};
#endif
