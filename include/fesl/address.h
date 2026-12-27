#ifndef FESL_ADDRESS_H
#define FESL_ADDRESS_H
/* FESL: who gets the packets of a socket; the address itself is in ../fesl.h */
#include "../fesl.h"

/* an address of Xbox Live, 0x2C bytes; the name of the class is ours */
class FeslXboxAddress : public FeslAddressBase {
public:
    FeslXboxAddress() { type = 1; name[0] = 0; port = 0; }
    void sub_3A9DB0(const char *text, int newPort);
    char name[28];                                                      /* 0x10 as text; 0x3BB3A0 writes it behind $ */
};

/* who gets the packets of a socket, table 0x4B31C8 */
class FeslListener {
public:
    virtual ~FeslListener() {}
    virtual bool wants(FeslAddress *from, char *data, int size) = 0;    /* 0x04 */
    virtual bool take(FeslAddress *from, char *data, int size) = 0;     /* 0x08 */
};
#endif
