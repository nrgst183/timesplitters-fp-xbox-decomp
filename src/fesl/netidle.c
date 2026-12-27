/* the number of the network adapter as a text, and what the library calls at each idle, in C (the original's name of the file is not known) */
#include "fesl/platform.h"

static const char c_hexDigits[16] = "0123456789abcdef";                 /* 0x4B5008 */

static struct { FeslNetIdle *call; void *arg; } g_netCalls[16];         /* 0x7720E8 */
static unsigned char g_adapter[16];                                     /* 0x772168 */
static unsigned int g_nextIdle;                                         /* 0x772178 */
static char g_adapterText[16];                                          /* 0x77217C 14 are used, the next variable stands at 0x77218C */

const char *sub_3B5CA0(void)
{
    if (g_adapterText[0] == 0 && sub_3B59D0(FESL_TAG('m', 'a', 'c', 'x'), g_adapter, sizeof(g_adapter)) > 0) {
        g_adapterText[0] = '$';
        g_adapterText[1] = c_hexDigits[g_adapter[0] >> 4];
        g_adapterText[2] = c_hexDigits[g_adapter[0] & 15];
        g_adapterText[3] = c_hexDigits[g_adapter[1] >> 4];
        g_adapterText[4] = c_hexDigits[g_adapter[1] & 15];
        g_adapterText[5] = c_hexDigits[g_adapter[2] >> 4];
        g_adapterText[6] = c_hexDigits[g_adapter[2] & 15];
        g_adapterText[7] = c_hexDigits[g_adapter[3] >> 4];
        g_adapterText[8] = c_hexDigits[g_adapter[3] & 15];
        g_adapterText[9] = c_hexDigits[g_adapter[4] >> 4];
        g_adapterText[10] = c_hexDigits[g_adapter[4] & 15];
        g_adapterText[11] = c_hexDigits[g_adapter[5] >> 4];
        g_adapterText[12] = c_hexDigits[g_adapter[5] & 15];
        g_adapterText[13] = 0;
    }
    return g_adapterText;
}

/* -1 = it is there already, -2 = no place */
int sub_3B5DD0(FeslNetIdle *call, void *arg)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (g_netCalls[i].call == call && g_netCalls[i].arg == arg)
            return -1;
        if (g_netCalls[i].call == 0) {
            g_netCalls[i].call = call;
            g_netCalls[i].arg = arg;
            return 0;
        }
    }
    return -2;
}

int sub_3B5E20(FeslNetIdle *call, void *arg)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (g_netCalls[i].call == call && g_netCalls[i].arg == arg) {
            g_netCalls[i].call = 0;
            g_netCalls[i].arg = 0;
            return 0;
        }
    }
    return -1;
}

void sub_3B5E70(void)
{
    int i;

    if (sub_3B59D0(FESL_TAG('o', 'p', 'e', 'n'), 0, 0)) {
        if (sub_3C0CC0() < g_nextIdle)
            return;
        g_nextIdle = sub_3C0CC0() + 5;
    }
    for (i = 0; i < 16; i++) {
        if (g_netCalls[i].call)
            g_netCalls[i].call(g_netCalls[i].arg, sub_3C0CC0());
    }
}

void sub_3B5ED0(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (g_netCalls[i].call) {
            g_netCalls[i].call = 0;
            g_netCalls[i].arg = 0;
        }
    }
    g_nextIdle = 0;
}
