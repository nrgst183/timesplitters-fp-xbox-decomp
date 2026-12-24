/* 0x27CEF0: hands an event of a character on to the handler of its kind */
#include "actors.h"
#include "game.h"
#include "level.h"
#include "model.h"

/* all are given four arguments; most use two or three */
int  sub_260760(), sub_261CD0(), sub_263C80(), sub_265460(), sub_26B5E0(), sub_271CB0();
int  sub_2778A0(), sub_27CC20(), sub_27CCD0(), sub_27CDA0(), sub_27CE70(), sub_27CEA0();
int  sub_281620(), sub_281F30(), sub_283F80(), sub_2847C0(), sub_28D0A0(), sub_292430();
int  sub_294520(), sub_29CBF0(), sub_2A5C00(), sub_2BA100(), sub_37B1F0();

/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

/* the handler of a character with flag 0x400, which only waits */
static __forceinline int waitEvent(Prop *prop, Chr *chr, int event)
{
    int result = 0;
    if (event == 7) {
        if (!modelIsPlaying(prop, 37))
            sub_5F460(prop, 37, 0.33f, 0.5f);
        chr->unk684 = -1;
        result = -1;
    }
    return result;
}

int sub_27CEF0(Prop *prop, int event, int arg, int arg2)
{
    Chr *chr = prop->chr;
    int result = 0;
    if (chrFlags(chr) & 0x400) {
        result = waitEvent(prop, chr, event);
    } else if (byte_7DE455 == 10) {
        switch ((unsigned __int64)chr->flags10) {
        case 0x1:
            result = sub_27CE70(prop, event, arg, arg2);
            break;
        case 0x2:
            result = sub_27CEA0(prop, event, arg, arg2);
            break;
        case 0x4:
            if (sub_D6DD0(chr->type48))
                result = sub_283F80(prop, event, arg, arg2);
            else if (sub_D6EC0(chr->type48))
                result = sub_260760(prop, event, arg, arg2);
            break;
        case 0x100:
            result = sub_27CCD0(prop, event, arg, arg2);
            break;
        case 0x2000:
            result = sub_2778A0(prop, event, arg, arg2);
            break;
        case 0x10000:
        case 0x20000:
        case 0x40000:
            result = sub_2A5C00(prop, event, arg, arg2);
            break;
        case 0x80000:
            result = sub_261CD0(prop, event, arg, arg2);
            break;
        case 0x100000:
            result = sub_27CC20(prop, event, arg, arg2);
            break;
        case 0x1000000:
            result = sub_27CDA0(prop, event, arg, arg2);
            break;
        case 0x40000000:
            result = sub_2BA100(prop, event, arg, arg2);
            break;
        case 0x80000000:
            result = sub_263C80(prop, event, arg, arg2);
            break;
        case 0x8000000000:
            result = sub_281620(prop, event, arg, arg2);
            break;
        case 0x20000000000:
            result = sub_281F30(prop, event, arg, arg2);
            break;
        case 0x100000000000:
            result = sub_2847C0(prop, event, arg, arg2);
            break;
        case 0x200000000000:
            result = sub_37B1F0(prop, event, arg, arg2);
            break;
        case 0x400000000000:
            result = sub_26B5E0(prop, event, arg, arg2);
            break;
        case 0x1000000000000:
            result = sub_265460(prop, event, arg, arg2);
            break;
        case 0x2000000000000:
            result = sub_28D0A0(prop, event, arg, arg2);
            break;
        case 0x4000000000000:
            result = sub_292430(prop, event, arg, arg2);
            break;
        case 0x8000000000000:
            result = sub_294520(prop, event, arg, arg2);
            break;
        case 0x10000000000000:
            result = sub_29CBF0(prop, event, arg, arg2);
            break;
        }
    } else {
        switch ((unsigned __int64)chr->flags18) {
        case 0x200000:
            result = sub_271CB0(prop, event, arg, arg2);
            break;
        }
    }
    return result;
}
