/* flags: /GX */
/* Global C++ objects of the sound and online code: the compiler-generated start-up
   initialisers (0x3D2000-0x3D21A5, run from the .CRT table) and the destructors they
   register with atexit (0x3D3260-0x3D330A).
   In the original these came from several files, in this order. They share one file here
   because every file numbers its initialisers from $E1 and symbol names must be unique.
   The Fesl classes are the third-party FESL 1.4 library: only size and constructor are declared. */

#include "soundstream.h"
#include "fesl.h"
#include "../a/voice.h"

struct StatSlot {               /* cleared with memset before each query at 0x36870 */
    int   unk0;
    int   unk4;
    float value;
    int   unkC;
    StatSlot() { unk0 = 0; unk4 = 0; value = 0.0f; unkC = 0; }
};

extern "C" {
extern int  dword_4E8CEC;       /* ticks per second (60) */
extern char byte_68BD20[1024], byte_68C130[1024];

SoundStream  data_5836D0[10];
SoundStream  g_music;
int          dword_687E28 = (int)(dword_4E8CEC * 0.1f);     /* voice update interval */
VoiceManager dword_687E2C;
NetSocket    dword_687F00;
int          dword_688F30 = dword_4E8CEC * 4;
OnlineObject dword_689120[16];
StatSlot     data_68BB70[25];
FeslId       data_68C5D8;
FeslBuffer   data_68C5A4(byte_68BD20, sizeof(byte_68BD20));
FeslBuffer   data_68C570(byte_68C130, sizeof(byte_68C130));
FeslBuffer   data_68C53C;
}
