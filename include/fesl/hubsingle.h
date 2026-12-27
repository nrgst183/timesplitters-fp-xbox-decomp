#ifndef FESL_HUBSINGLE_H
#define FESL_HUBSINGLE_H
/* hubsingle.cpp: the one hub. The names HubSingle and Instance stand in the original's texts of asserts */
#include "servicehub.h"

class HubSingle {
public:
    static ServiceHubImpl *Instance();                              /* 0x3AB990, sub_3AB990 for the game */
};
#endif
