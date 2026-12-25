/* musicXB.cpp: music slots, played through one SoundStream */

extern "C" {
int   sub_45B60(int slot);
int   pakGetSortKey(char *name, int mode, char *file, int line);
int   pakFileSize(char *name);
int   sub_350C40(int track);
int   streamClose(int id);
extern int   g_musicStream[20];
extern int   g_musicSize[20];
extern int   g_musicRate[20];
extern int   g_musicSlot;
extern float g_musicVolume;
extern char *g_musicNames[202];
extern int   dword_6B7AA8;
}

#include "soundstream.h"
extern "C" SoundStream g_music;

extern "C" {

void musicOpen(int slot, int track)
{
    if (track) {
        char *name = g_musicNames[track];
        g_musicStream[slot] = pakGetSortKey(name, 0, "d:/build/game/sound/musicXB.cpp", 37);
        g_musicSize[slot] = pakFileSize(name);
        g_musicRate[slot] = sub_350C40(track);
    } else {
        g_musicStream[slot] = -1;
        g_musicSize[slot] = -1;
        g_musicRate[slot] = 44100;
    }
}

void sub_28A40(void) { g_music.pause(); }
void sub_28A50(void) { g_music.resume(); }

void musicInit(void)
{
    int i;
    for (i = 0; i < 20; i++)
        g_musicStream[i] = -1;
    g_music.init(0);
}

void musicUpdate(void)
{
    if (g_musicSlot >= 0) {
        int v = (int)(sub_45B60(g_musicSlot) * g_musicVolume);
        g_music.setVolume(v, v);
    }
    g_music.update();
}

void musicPlay(int slot, int loop)
{
    int v = (int)(sub_45B60(slot) * 0.01f);
    g_musicSlot = slot;
    g_musicVolume = 1.0f;
    g_music.start(-1, g_musicStream[slot], g_musicSize[slot], (float)v, 0, loop, g_musicRate[slot], 0, 0);
}

void musicStop(void) { g_music.stop(); }
int  musicIsPlaying(void) { return g_music.isStarving() != 0; }

void musicShutdown(void)
{
    int i;
    if (!dword_6B7AA8)
        for (i = 0; i < 20; i++)
            if (g_musicStream[i] != -1) {
                streamClose(g_musicStream[i]);
                g_musicStream[i] = -1;
            }
    g_music.stop();
}

void musicAlloc(void) { g_music.allocBuffer(); }

}
