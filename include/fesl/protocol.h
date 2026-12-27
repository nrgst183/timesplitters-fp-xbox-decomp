#ifndef FESL_PROTOCOL_H
#define FESL_PROTOCOL_H
/* how the three servers write what every message needs: its number, its error, whom it is for. One object of each, made at the start.
   The base has no destructor: each of the three brings its own, as the last place of its table */
#include "servicehub.h"
#include "service.h"

class Protocol {
public:
    virtual void setNumber(FeslBuffer *message, int question) = 0;                      /* 0x00 */
    virtual int  number(FeslBuffer *message) = 0;                                       /* 0x04 of the question; 0 = nobody asked */
    virtual int  error(FeslBuffer *message) = 0;                                        /* 0x08 */
    virtual bool errorText(FeslBuffer *message, char *out, int size) = 0;               /* 0x0C */
    virtual FeslService *service(ServiceHubImpl *hub, FeslBuffer *message) = 0;         /* 0x10 whom a message is for that nobody asked for */
    virtual unsigned int flags(FeslBuffer *message, bool question, bool piece) = 0;     /* 0x14 */
    virtual bool isRequest(FeslBuffer *message) = 0;                                    /* 0x18 (guess) all three say no */
    virtual bool isPiece(FeslBuffer *message) = 0;                                      /* 0x1C a part of a long message */
    virtual int  wholeSize(FeslBuffer *message) = 0;                                    /* 0x20 of the message its pieces make */
    virtual bool tooLong(FeslBuffer *message) = 0;                                      /* 0x24 has to go in pieces */
};

/* table 0x4B5038 */
class FeslProtocol : public Protocol {
public:
    virtual void setNumber(FeslBuffer *message, int question) {}                        /* 0x31780, folded: it goes into the flags */
    virtual int  number(FeslBuffer *message);
    virtual int  error(FeslBuffer *message);
    virtual bool errorText(FeslBuffer *message, char *out, int size);
    virtual FeslService *service(ServiceHubImpl *hub, FeslBuffer *message);
    virtual unsigned int flags(FeslBuffer *message, bool question, bool piece);
    virtual bool isRequest(FeslBuffer *message) { return false; }                       /* 0x3B60A0 */
    virtual bool isPiece(FeslBuffer *message);
    virtual int  wholeSize(FeslBuffer *message);
    virtual bool tooLong(FeslBuffer *message);
    virtual ~FeslProtocol() {}
};

/* table 0x4B535C */
class MessengerProtocol : public Protocol {
public:
    virtual void setNumber(FeslBuffer *message, int question);
    virtual int  number(FeslBuffer *message);
    virtual int  error(FeslBuffer *message);
    virtual bool errorText(FeslBuffer *message, char *out, int size) { return false; }  /* 0x3B6090 */
    virtual FeslService *service(ServiceHubImpl *hub, FeslBuffer *message);
    virtual unsigned int flags(FeslBuffer *message, bool question, bool piece) { return 0; }    /* 0x3B97F0 */
    virtual bool isRequest(FeslBuffer *message) { return false; }
    virtual bool isPiece(FeslBuffer *message) { return false; }
    virtual int  wholeSize(FeslBuffer *message) { return 0; }                           /* 0x3B60B0 */
    virtual bool tooLong(FeslBuffer *message) { return false; }
    virtual ~MessengerProtocol() {}
};

/* table 0x4B5628 */
class TheaterProtocol : public Protocol {
public:
    virtual void setNumber(FeslBuffer *message, int question);
    virtual int  number(FeslBuffer *message);
    virtual int  error(FeslBuffer *message);
    virtual bool errorText(FeslBuffer *message, char *out, int size) { return false; }
    virtual FeslService *service(ServiceHubImpl *hub, FeslBuffer *message);
    virtual unsigned int flags(FeslBuffer *message, bool question, bool piece) { return 0; }
    virtual bool isRequest(FeslBuffer *message) { return false; }
    virtual bool isPiece(FeslBuffer *message) { return false; }
    virtual int  wholeSize(FeslBuffer *message) { return 0; }
    virtual bool tooLong(FeslBuffer *message) { return false; }
    virtual ~TheaterProtocol() {}
};

Protocol *sub_3B60C0();                                             /* the three objects */
Protocol *sub_3B8320();
Protocol *sub_3B9820();
#endif
