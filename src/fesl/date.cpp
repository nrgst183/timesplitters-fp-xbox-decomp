/* flags: /GS */
/* a day, as the server writes it */
#include <stdio.h>
#include <string.h>
#include "fesl/blobentry.h"

static bool isLeapYear(int year)
{
    if (year % 4 == 0 && year % 100 != 0 || year % 400 == 0)
        return true;
    return false;
}

int FeslDate::sub_3BA5A0(int newDay)
{
    int days;

    switch (month) {
    case 2:
        if (isLeapYear(year))
            days = 29;
        else
            days = 28;
        break;
    case 4:
    case 6:
    case 9:
    case 11:
        days = 30;
        break;
    case 1:
    case 3:
    case 5:
    case 7:
    case 8:
    case 10:
    case 12:
        days = 31;
        break;
    default:
        return -1;
    }
    if (newDay > 0 && newDay <= days) {
        day = newDay;
        return 0;
    }
    return -2;
}

int FeslDate::sub_3BA620(const char *text)
{
    char name[4];
    int newDay, newYear, newMonth;

    name[0] = 0;
    sscanf(text, "%3s-%d-%d", name, &newDay, &newYear);
    if (strcmp(name, "JAN") == 0)
        newMonth = 1;
    else if (strcmp(name, "FEB") == 0)
        newMonth = 2;
    else if (strcmp(name, "MAR") == 0)
        newMonth = 3;
    else if (strcmp(name, "APR") == 0)
        newMonth = 4;
    else if (strcmp(name, "MAY") == 0)
        newMonth = 5;
    else if (strcmp(name, "JUN") == 0)
        newMonth = 6;
    else if (strcmp(name, "JUL") == 0)
        newMonth = 7;
    else if (strcmp(name, "AUG") == 0)
        newMonth = 8;
    else if (strcmp(name, "SEP") == 0)
        newMonth = 9;
    else if (strcmp(name, "OCT") == 0)
        newMonth = 10;
    else if (strcmp(name, "NOV") == 0)
        newMonth = 11;
    else if (strcmp(name, "DEC") == 0)
        newMonth = 12;
    else
        return -1;
    return set(newMonth, newDay, newYear);
}

FeslDate::FeslDate()
{
    set(1, 1, 1900);
}
