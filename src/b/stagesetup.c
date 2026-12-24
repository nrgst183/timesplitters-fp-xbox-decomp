/* 0x06A7B0-0x06A8A8: the layout of a level.
   In the original these three stand between functions of stage.c, one of which (0x6A760) is static there. They are kept apart because
   0x6BB90, 0x6BC00, 0x6BC50 and 0x6BD30 read dword_79094C again after a call of 0x6A850, which the compiler does not do when it can see
   that 0x6A850 leaves it alone. The reason in the original is not known. */
#include "types.h"
#include "level.h"
#include "game.h"
#include "net.h"

static int dword_4D2CE4 = -1, dword_4D2CE8 = -1;            /* level and mode of dword_6F32F0 */
static LevelSetup *dword_6F32F0;

LevelSetup *sub_6A7B0(int id)
{
    int i;
    for (i = 0; g_stages[i].valid; i++) {
        if (g_stages[i].id == id) {
            LevelSetup *setup = dword_79094C <= 100 && dword_7DE494 ? g_stages[i].story : g_stages[i].versus;
            if (setup)
                return setup;
            break;
        }
    }
    return 0;
}

void *sub_6A810(int id)
{
    int i;
    for (i = 0; g_stages[i].valid; i++) {
        if (g_stages[i].id == id) {
            if (g_stages[i].story)
                return g_stages[i].story;
            break;
        }
    }
    return 0;
}

/* the last answer is kept */
LevelSetup *sub_6A850(int id)
{
    if (dword_4D2CE4 != id || byte_7DE455 != dword_4D2CE8) {
        dword_4D2CE8 = byte_7DE455;
        dword_4D2CE4 = id;
        if (byte_7DE455 == 10)
            dword_6F32F0 = sub_6A810(id);
        else
            dword_6F32F0 = sub_6A7B0(id);
    }
    return dword_6F32F0;
}
