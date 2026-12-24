#ifndef SOUNDSTREAM_H
#define SOUNDSTREAM_H
/* One streamed sound (musicXB.cpp and soundXB.cpp): 82068 bytes, ten at 0x5836D0 and g_music. */

class DSoundStream;

/* what kind of wave it is: 4 bits = ADPCM */
typedef struct WaveFormat { short tag, channels; unsigned int rate, bytes; unsigned short block, bits; short extra, samples; } WaveFormat;

class SoundStream {
public:
    SoundStream();
    ~SoundStream();
    int   allocBuffer();
    void  setVolume(int a, int b);
    void  setFrequency(int hz);
    int   stop();
    int   findPacket(int *index);     /* 1 found */
    int   fillPacket(int unused, int *size, int *offset);
    long  submit();
    bool  isPlaying();
    bool  isStarving();
    void  setMaxDistance(float d);
    void  setFade(float f);
    void  setPosition(float *pos);
    void  setUnk64(int v);
    void  setUnk58(float v);
    void  setRolloff();
    void  pause();
    void  resume();
    int   update();                 /* always 0 */
    int   init(int is3D);
    int   start(int sound, int stream, int size, float volume, float fade, int loop, int hz, int is3D, int ownsStream);

    char          unk0;
    char          looped;           /* 0x01 */
    char          unk2;
    DSoundStream *ds;               /* 0x04 */
    void         *buffer;           /* 0x08 */
    unsigned long status[3];        /* 0x0C one per packet */
    int           unk18[3];
    int           unk24;
    unsigned int  state;            /* 0x28 0 starting, 1 paused, 2 playing, 3 stopped */
    int           unk2C;
    int           unk30[2];
    int           stream;           /* 0x38 */
    int           size;             /* 0x3C */
    int           pos;              /* 0x40 */
    int           unk44;
    int           ownsStream;       /* 0x48 */
    int           unk4C;
    int           is3D;             /* 0x50 */
    float         volume;           /* 0x54 */
    float         unk58;
    float         fade;             /* 0x5C 0..1 */
    int           unk60;
    int           unk64;
    unsigned int  flags;            /* 0x68 */
    float         position[3];      /* 0x6C */
    int           packet[7];        /* 0x78 */
    char          data[0x14000];    /* 0x94 */
};
typedef char SoundStream_size[sizeof(SoundStream) == 82068 ? 1 : -1];
#endif
