#ifndef FESL_LOG_H
#define FESL_LOG_H
/* FESL: messages for the developers, and the clock */

/* messages for the developers; one object, given by sub_3AA340. The class behind it is Debug (debug.h) */
class FeslLog {
public:
    virtual void listen(int, void (*callback)(int)) = 0;
    virtual void v04(const char *text) = 0;                       /* 0x04 */
    virtual void print(int size, const char *format, ...) = 0;     /* 0x08 size: of the room for the text; it grows, 0 = as it is */
    virtual int  failed(const char *test, const char *file, int line) = 0;     /* 0x0C always 0 */
    virtual int  error(int code, const char *test, const char *file, int line) = 0;     /* 0x10 always 0; nothing without a code */
};
extern "C" FeslLog *sub_3AA340(void);

/* one object, given by sub_3ABD20; the class behind it has the table 0x4B3600 */
class FeslClock {
public:
    FeslClock();                                              /* 0x3B9830 */
    virtual ~FeslClock();                                     /* 0x3B9840 */
    virtual void wait(int milliseconds) = 0;                  /* 0x04 */
    virtual unsigned int now() = 0;                           /* 0x08 milliseconds */
    virtual void lock() = 0;                                  /* 0x0C nobody else runs in the library until unlock */
    virtual void unlock() = 0;                                /* 0x10 */
};
extern "C" FeslClock *sub_3ABD20(void);
#endif
