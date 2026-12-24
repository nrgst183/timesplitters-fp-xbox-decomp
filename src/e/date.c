#include <stdio.h>
#include <string.h>
#include "game.h"
#include "systime.h"

/* packed date, two BCD digits per field */
typedef struct BcdDate {
    unsigned char hundredths, second, minute, hour, unk4, day, month, year;
} BcdDate;

/* the running clock; only this file and the frame timer touch it, so it was probably static */
static int dword_74914C, dword_749160, dword_749150, dword_749158, dword_749154, dword_749148, dword_74915C;
extern char aXxXxXxXxXxXx[];

void __stdcall GetLocalTime(SystemTime *);

static __inline unsigned char toBcd(int n)
{
    n %= 100;
    return n + n / 10 * 6;
}

static __inline int fromBcd(int b)
{
    return (b >> 4) * 10 + (b & 0xF);
}

static unsigned int packDate(BcdDate *d)
{
    unsigned int t;
    t = fromBcd(d->year) * 12 + fromBcd(d->month) - 1;
    t = t * 31 + fromBcd(d->day) - 1;
    t = t * 24 + fromBcd(d->hour);
    t = t * 60 + fromBcd(d->minute);
    t = t * 60 + fromBcd(d->second);
    return t;
}

static void unpackDate(unsigned int t, BcdDate *d)
{
    unsigned int q;
    q = t / 60;
    d->second = toBcd(t - q * 60);
    t = q;
    q = t / 60;
    d->minute = toBcd(t - q * 60);
    t = q;
    q = t / 24;
    d->hour = toBcd(t - q * 24);
    t = q;
    q = t / 31;
    d->day = toBcd(t - q * 31 + 1);
    t = q;
    q = t / 12;
    d->month = toBcd(t - q * 12 + 1);
    t = q;
    d->year = toBcd(t);
}

/* set the in-game clock from the system clock */
void clockSetFromSystem(void)
{
    SystemTime t;
    GetLocalTime(&t);
    dword_74914C = 0;
    dword_749150 = dword_749160 = t.hour % 24;
    dword_749154 = dword_749158 = t.minute % 60;
    dword_74915C = dword_749148 = t.second % 60;
}

/* the clock of the game goes on */
void sub_150190(void)
{
    dword_74914C += dword_4E7940;
    if (dword_74914C >= dword_4E8CEC) {
        dword_74914C -= dword_4E8CEC;
        if (++dword_749148 == 60) {
            dword_749148 = 0;
            if (++dword_749158 == 60) {
                dword_749158 = 0;
                if (++dword_749160 == 24)
                    dword_749160 = 0;
            }
        }
    }
}

void clockGet(int *hour, int *minute, int *second)
{
    *hour = dword_749160;
    *minute = dword_749158;
    *second = dword_749148;
}

unsigned int dateNow(void)
{
    BcdDate d;
    SystemTime t;
    GetLocalTime(&t);
    d.second = toBcd(t.second);
    d.minute = toBcd(t.minute);
    d.hour = toBcd(t.hour);
    d.day = toBcd(t.day);
    d.month = toBcd(t.month);
    d.year = toBcd(t.year);
    return packDate(&d);
}

unsigned int datePack(int year, int month, int day, int hour, int minute, int second)
{
    BcdDate d;
    d.second = toBcd(second);
    d.minute = toBcd(minute);
    d.hour = toBcd(hour);
    d.day = toBcd(day);
    d.month = toBcd(month);
    d.year = toBcd(year);
    return packDate(&d);
}

/* date and time as text, in a static buffer */
char *dateToString(unsigned int t)
{
    BcdDate d;
    if (t != -1) {
        int day, month, year, hour, minute, second;
        unpackDate(t, &d);
        day = d.day;
        month = d.month;
        year = d.year;
        hour = d.hour;
        minute = d.minute;
        second = d.second;
        if (!dword_74CF60) {
            sprintf(aXxXxXxXxXxXx, "%.2x/%.2x/%.2x %.2x:%.2x:%.2x", day, month, year, hour, minute, second);
            return aXxXxXxXxXxXx;
        }
        sprintf(aXxXxXxXxXxXx, "%.2x/%.2x/%.2x %.2x:%.2x:%.2x", month, day, year, hour, minute, second);
        return aXxXxXxXxXxXx;
    }
    strcpy(aXxXxXxXxXxXx, "Invalid");
    return aXxXxXxXxXxXx;
}
