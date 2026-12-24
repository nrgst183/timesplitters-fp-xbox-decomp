/* 0x045FD0-0x046206: the song a stage goes back to, and the sounds of the spoken lines. Neither sub_45A00 nor sub_462D0 is inlined: another file than music.c and music2.c */
#include "types.h"
#include "sound.h"
#include "game.h"
#include "level.h"
#include "storage.h"
#include "system.h"
#include "soundcalls.h"

int sub_462D0(void);
extern int dword_6B7AAC;

/* the spoken lines of a stage: the sound of each text */
typedef struct SpokenText { int stage, text, sound; } SpokenText;
extern SpokenText dword_4CB550[2110];
typedef struct SpokenRange {
    int *sounds;                /* 0x00 by text, -1: none */
    int  count;                 /* 0x04 */
    int  first;                 /* 0x08 the first text */
} SpokenRange;
extern SpokenRange dword_7E7200, dword_7E7210;

void sub_45FD0(void)
{
    if (!(g_gameFlags & 0x20000000)) {
        if (dword_6B7AAC) {
            sub_45A00(sub_462D0(), 1);
        } else {
            LevelSetup *setup = sub_6A850(dword_79094C);
            int track;
            if (setup)
                track = S32(setup, 0x120);
            else
                track = 0;
            sub_45A00(track, 1);
        }
    }
}

/* collects the spoken lines of a stage */
static void sub_46030(int stage, SpokenRange *range, int load)
{
    int last = 0, i;

    if (stage == 79)
        stage = 20;
    range->first = 7611;
    for (i = 0; i < 2110; i++) {
        if (dword_4CB550[i].stage == stage) {
            if (range->first > dword_4CB550[i].text)
                range->first = dword_4CB550[i].text;
            if (last < dword_4CB550[i].text)
                last = dword_4CB550[i].text;
        }
    }
    range->count = last - range->first + 1;
    if (range->count <= 0) {
        range->count = 0;
        range->sounds = 0;
        return;
    }
    range->sounds = memAlloc((range->count * 4 + 15) & ~15, 1);
    for (i = 0; i < range->count; i++)
        range->sounds[i] = -1;
    for (i = 0; i < 2110; i++) {
        if (dword_4CB550[i].stage == stage) {
            range->sounds[dword_4CB550[i].text - range->first] = dword_4CB550[i].sound;
            if (load)
                sub_45590(dword_4CB550[i].sound);
        }
    }
}

void sub_46170(int level)
{
    int common = 254, load = 1;

    if (byte_7DE456 == 16) {
        common = 255;
        load = 0;
    }
    sub_46030(level, &dword_7E7200, 1);
    sub_46030(common, &dword_7E7210, load);
}

/* the sound of a text, or -1 */
int sub_461C0(int text)
{
    int i;

    if (text) {
        i = text - dword_7E7200.first;
        if (i >= 0 && i < dword_7E7200.count && dword_7E7200.sounds[i] != -1)
            return dword_7E7200.sounds[i];
        i = text - dword_7E7210.first;
        if (i >= 0 && i < dword_7E7210.count)
            return dword_7E7210.sounds[i];
    }
    return -1;
}
