#ifndef FESL_SERVICETAG_H
#define FESL_SERVICETAG_H
/* servicetag.cpp: which kind of message is meant: a service with a text or a number, 12 bytes */
class ServiceTag {
public:
    ServiceTag();                                                   /* 0x3BA810 */
    ServiceTag(const char *newService, const char *newText);        /* 0x3BA830 */
    ServiceTag(const char *newService, int newNumber);              /* 0x3BA850 */
    bool operator==(const ServiceTag &other);                       /* 0x3BA870 */
    const char *service;                                            /* 0x00 */
    const char *text;                                               /* 0x04 */
    int   number;                                                   /* 0x08 0 = the text counts */
};
#endif
