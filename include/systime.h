#ifndef SYSTIME_H
#define SYSTIME_H
/* SYSTEMTIME of the XDK, 16 bytes, for files that do not include xtl.h */
typedef struct SystemTime {
    unsigned short year, month, dayOfWeek, day, hour, minute, second, ms;
} SystemTime;
#endif
