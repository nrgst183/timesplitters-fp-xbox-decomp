#include "online.h"
#include "net.h"
#include "sound.h"
#include "rules.h"

void sub_323E0(void);
void sub_35F1E0(void);
void sub_36FC0(void);
void sub_37050(void);
void sub_372C0(void);
void sub_37410(void);
void sub_386E0(void);

void sub_35E510(void)
{
    if (!dword_76BBB4) {
        sub_3A5F0();
        dword_76BBB4 = 1;
    }
}

void sub_35E530(void)
{
    if (dword_76BBB4) {
        sub_38760();
        dword_76BBB4 = 0;
    }
}

int sub_35E550(void)
{
    if (dword_76BBB4)
        return sub_3AFD0();
    return 0;
}

void sub_35E570(void)
{
    dword_76BBBC = 0;
    dword_76BBC0 = 0;
    dword_76BBC4 = 0;
}

int sub_35E590(int publicOnly, int count)
{
    if (dword_76BBBC >= count)
        return 1;
    if (!publicOnly && dword_76BBBC + dword_76BBC4 >= count)
        return 1;
    return 0;
}

/* take a slot; 1 if it was a private one */
int sub_35E5C0(int publicOnly)
{
    dword_76BBC0++;
    if (!publicOnly && dword_76BBC4) {
        dword_76BBC4--;
        return 1;
    }
    dword_76BBBC--;
    return 0;
}

void sub_35E5F0(int isPublic)
{
    if (isPublic)
        dword_76BBBC++;
    else
        dword_76BBC4++;
    dword_76BBC0--;
}

int sub_35E620(void)
{
    return dword_76BBBC + dword_76BBC4;
}

int sub_35E630(void)
{
    if (onlineIsLive())
        return dword_76BBBC + dword_76BBC4 + dword_76BBC0;
    return 16;
}

int sub_35E660(void)
{
    return dword_76BBC0;
}

int sub_35E670(void)
{
    return onlineIsLive() ? dword_76BBBC : 16;
}

int sub_35E690(void)
{
    return dword_76BBC4;
}

void sub_35E6A0(int publicSlots, int privateSlots, int filled)
{
    dword_76BBBC = publicSlots;
    dword_76BBC4 = privateSlots;
    if (netIsClient() && filled > 0)
        dword_76BBC0 = filled;
}

void sub_35E6D0(void)
{
    int open = dword_76BBBC + dword_76BBC4;

    if (open != dword_76BBB8) {
        if (!open || !dword_76BBB8)
            sub_3AAC0(0);
        dword_76BBB8 = open;
    }
}

void sub_35E710(void)
{
    dword_774024 = 1;
    dword_76BBC8 = 0;
    sub_37050();
    sub_372C0();
    sub_459D0();
    sub_389B0();
}

void sub_35E740(void)
{
    sub_36FC0();
    sub_386E0();
    sub_323E0();
    sub_35F1E0();
    sub_37410();
}
