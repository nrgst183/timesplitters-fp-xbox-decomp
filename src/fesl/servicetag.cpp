/* flags: /GS */
/* which kind of message is meant (the original's name of the file is not known) */
#include <string.h>
#include "fesl/servicetag.h"

ServiceTag::ServiceTag()
{
    service = "";
    text = 0;
    number = 0;
}

ServiceTag::ServiceTag(const char *newService, const char *newText)
{
    service = newService;
    text = newText;
    number = 0;
}

ServiceTag::ServiceTag(const char *newService, int newNumber)
{
    service = newService;
    number = newNumber;
    text = "";
}

bool ServiceTag::operator==(const ServiceTag &other)
{
    if (strcmp(service, other.service) != 0)
        return false;
    if (number)
        return number == other.number;
    return strcmp(text, other.text) == 0;
}
