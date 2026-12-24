#include "sound.h"
extern float g_musicVolume;
void sub_28A80(float percent) { g_musicVolume = percent * 0.01f; }
