/* flags: /GS */
/* files over HTTP, "httpget" (the original's name of the file is not known). Nobody uses it: the linker left out its functions. What the program still has are the one kind of its messages
   with its start function (0x3D2C00), the list of the kinds, which nothing reads, and this object's copy of the table and the deleting destructor of FeslSender (0x4B47BC, 0x3B0A00):
   they stand between "httpget" and "GetFile", so a class derived from FeslSender was made here: a guess, from the order of the addresses alone */
#include "fesl/servicetag.h"

static const char *service = "httpget";

static ServiceTag getFileTag(service, "GetFile");

ServiceTag *httpGetTags[] = { &getFileTag, 0 };
