#include <string.h>

/* soundXB.cpp: streamed sounds (music and long samples): three packets are kept filled from an async file stream */

class DSoundStream {
public:
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual long __stdcall GetInfo(void *) = 0;
    virtual long __stdcall GetStatus(unsigned long *) = 0;
    virtual long __stdcall Process(void *in, void *out) = 0;
    virtual long __stdcall Discontinuity() = 0;
};

#include "soundstream.h"

extern "C" {
long __stdcall IDirectSoundStream_SetFrequency(DSoundStream *, int);
long __stdcall IDirectSoundStream_SetMaxDistance(DSoundStream *, float, int);
long __stdcall IDirectSoundStream_SetRolloffCurve(DSoundStream *, void *, int, int);
long __stdcall IDirectSoundStream_SetPosition(DSoundStream *, float, float, float, int);
long __stdcall IDirectSoundStream_Pause(DSoundStream *, int);
long __stdcall IDirectSoundStream_FlushEx(DSoundStream *, int, int, int);
void *memAllocAligned(int align, int size, int memType);
int   streamClose(int id);
int   streamRead(int id, char *dst, int offset, int size, int late);
int   sub_29850(int id, char *dst, int offset, int size);
struct Vec3;
void  sub_26D20(Vec3 *out, Vec3 *in);
int   sub_28180(int player, float volume, float least, float factor, int flags);
int   streamIsDone(int id);
long __stdcall IDirectSoundStream_SetVolume(DSoundStream *, int);
int   sub_45B60(int);
int   pakGetSortKey(char *name, int mode, char *file, int line);
int   pakFileSize(char *name);
int   sub_350C40(int track);
long __stdcall IDirectSoundStream_SetFormat(DSoundStream *, WaveFormat *);
long __stdcall IDirectSoundStream_SetI3DL2Source(DSoundStream *, void *, int);
long __stdcall IDirectSoundStream_SetMinDistance(DSoundStream *, float, int);
long __stdcall DirectSoundCreateStream(void *description, DSoundStream **stream);
void  sub_26C90(WaveFormat *w, unsigned int rate, int bits, int channels);
extern float unk_4B914C[], unk_4B915C[], unk_4B916C[];
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

SoundStream::SoundStream()
{
    unk0 = 0;
    ds = 0;
    buffer = 0;
    status[0] = 0;
    status[1] = 0;
    status[2] = 0;
    unk18[0] = 0;
    unk18[1] = 0;
    unk2C = 0;
    state = 3;
    unk4C = -1;
}

SoundStream::~SoundStream()
{
    if (ds)
        ds->Release();
}

int SoundStream::allocBuffer()
{
    return (int)(buffer = memAllocAligned(16, 0x36000, 1));
}

void SoundStream::setVolume(int a, int b)
{
    if (ds)
        volume = (a > b ? a : b) * 0.01f;
}

void SoundStream::setFrequency(int hz)
{
    if (ds)
        IDirectSoundStream_SetFrequency(ds, hz);
    unk24 = 0;
}

int SoundStream::stop()
{
    if (ds) {
        volume = 0;
        IDirectSoundStream_Pause(ds, 1);
        IDirectSoundStream_FlushEx(ds, 0, 0, 1);
        ds->Discontinuity();
        unk2C = 0;
        state = 3;
        unk4C = -1;
        if (stream != -1) {
            if (ownsStream)
                streamClose(stream);
            stream = -1;
        }
    }
    return 0;
}

int SoundStream::fillPacket(int, int *size, int *offset)
{
    int over = 0;
    int start = pos & ~2047;
    int end = (pos + *size + 2047) & ~2047;
    if (pos + *size > this->size) {
        end = (this->size + 2047) & ~2047;
        over = this->size - pos;
    }
    sub_29850(stream, data + *offset, start, end - start);
    if (over && looped) {
        pos = 0;
        *size -= over;
        *offset += this->size - start;
        unk2C = 2;
        return 0;
    }
    pos += *size;
    *size = 0;
    unk2C = 2;
    return 0;
}

long SoundStream::submit()
{
    long hr;
    unk2C = 1;
    hr = ds->Process(packet, 0);
    return hr < 0 ? hr : 0;
}

bool SoundStream::isPlaying()
{
    bool result = false;
    unsigned long s;
    if (ds) {
        if (state == 0 || state == 1 || state == 2)
            result = true;
        else if (ds->GetStatus(&s) == 0)
            result = (s & 0x30000) == 0x10000;
    }
    return result;
}

bool SoundStream::isStarving()
{
    bool result = false;
    unsigned long s;
    if (ds && ds->GetStatus(&s) == 0)
        result = (s & 0x30000) == 0x10000;
    return result;
}

void SoundStream::setMaxDistance(float d)
{
    if (is3D)
        IDirectSoundStream_SetMaxDistance(ds, d < 1.5f ? 1.5f : d, 1);
}

void SoundStream::setFade(float f)
{
    fade = MAX(0.0f, MIN(f, 1.0f));
}

void SoundStream::setPosition(float *p)
{
    float v[3];
    if (is3D && unk64) {
        ((int *)position)[0] = ((int *)p)[0];
        ((int *)position)[1] = ((int *)p)[1];
        ((int *)position)[2] = ((int *)p)[2];
        sub_26D20((Vec3 *)v, (Vec3 *)p);
        IDirectSoundStream_SetPosition(ds, v[0], v[1], 0.0f - v[2], 1);
    }
}

void SoundStream::setUnk64(int v) { unk64 = v; }
void SoundStream::setUnk58(float v) { unk58 = v; }

void SoundStream::setRolloff()
{
    if (is3D) {
        if (flags & 0x200)
            IDirectSoundStream_SetRolloffCurve(ds, unk_4B916C, 4, 0);
        else
            IDirectSoundStream_SetRolloffCurve(ds, unk_4B915C, 4, 0);
    }
}

void SoundStream::pause()
{
    if (state == 0)
        state = 1;
    if (state == 1 || isPlaying())
        if (ds)
            IDirectSoundStream_Pause(ds, 1);
}

void SoundStream::resume()
{
    if (state == 1) {
        state = 0;
        unk24 = 0;
        return;
    }
    if (isPlaying() && ds) {
        IDirectSoundStream_Pause(ds, 0);
        state = 2;
    }
    unk24 = 0;
}

/* what DSoundStream::GetInfo gives, XMEDIAINFO of the XDK */
struct StreamInfo { unsigned long flags, inputSize, outputSize, maxLookahead; };

#define PACKET_SIZE 0x12000

/* a packet that DirectSound is done with; 0 when all three are waiting or being played */
int SoundStream::findPacket(int *index)
{
    unsigned int i;
    for (i = 0; i < sizeof(status) / sizeof(status[0]); i++) {
        if (status[i] != 0x8000000A) {
            if (index)
                *index = i;
            return 1;
        }
    }
    return 0;
}

/* once per tick: volume and place, then the next step of the packet that is being filled. Always returns 0 */
int SoundStream::update()
{
    int level = sub_28180(unk4C, volume, fade, unk58, 0);
    if (level != unk60) {
        unk60 = level;
        IDirectSoundStream_SetVolume(ds, level);
    }
    if (unk64 && is3D && state == 2) {
        float v[3];
        sub_26D20((Vec3 *)v, (Vec3 *)position);
        IDirectSoundStream_SetPosition(ds, v[0], v[1], 0.0f - v[2], 1);
    }
    switch (unk2C) {
    case 2:             /* the file is being read */
        if (streamIsDone(stream)) {
            if (unk18[2]) {
                char *to = data + unk30[1];
                while (unk30[0]) {
                    int part = unk30[0] < size ? unk30[0] : size;
                    memcpy(to, (void *)unk18[2], part);
                    unk30[0] -= part;
                    to += part;
                }
            }
            if (unk30[0]) {
                fillPacket(unk44, &unk30[0], &unk30[1]);
                return 0;
            }
            memcpy((void *)packet[0], data + packet[6], PACKET_SIZE);
            submit();
            if (state == 0) {
                resume();
                return 0;
            }
            if (state == 1) {
                state = 2;
                return 0;
            }
        }
        break;
    case 1: {           /* ready for the next packet */
        int index;
        if (pos < size && findPacket(&index)) {
            int start = pos & ~2047;
            StreamInfo info;
            ds->GetInfo(&info);
            memset(packet, 0, 6 * sizeof(int));
            packet[0] = (int)buffer + index * PACKET_SIZE;
            if (looped) {
                packet[1] = PACKET_SIZE;
            } else {
                unsigned int left = size - pos;
                packet[1] = left;
                if (left % info.inputSize)
                    packet[1] = info.inputSize - left % info.inputSize + left;
                packet[1] = MIN((unsigned int)packet[1], PACKET_SIZE);
            }
            packet[3] = (int)&status[index];
            *(unsigned long *)packet[3] = 0x8000000A;
            memset(data, 0, sizeof(data));
            packet[6] = pos - start;
            unk30[0] = PACKET_SIZE;
            unk30[1] = 0;
            unk44 = index;
            unk18[2] = 0;
            fillPacket(index, &unk30[0], &unk30[1]);
            return 0;
        }
        if (pos >= size) {
            if (!looped) {
                unsigned long status;
                if (stream != -1) {
                    ds->Discontinuity();
                    if (ownsStream)
                        streamClose(stream);
                    stream = -1;
                }
                if (!ds->GetStatus(&status) && !(status & 0x30000)) {
                    unk2C = 0;
                    unk4C = -1;
                    state = 3;
                    return 0;
                }
            } else if (pos == size) {
                pos = 0;
            }
        }
        break;
    }
    }
    return 0;
}

/* makes the stream of the driver; is3D: one channel with a place in the level. Below 0 when it fails */
int SoundStream::init(int is3D)
{
    WaveFormat wave;
    struct StreamDesc { int flags, packets; WaveFormat *wave; void *callback, *context, *mixBins; } desc;
    struct Source { int direct, directHF, room, roomHF; float roomRolloff; int obstruction; float obstructionLF; int occlusion; float occlusionLF; } source;
    int result;

    sub_26C90(&wave, 44100, 4, is3D ? 1 : 2);
    this->is3D = is3D;
    memset(&desc, 0, sizeof(desc));
    if (is3D)
        desc.flags |= 16;
    desc.packets = 3;
    desc.wave = &wave;
    result = DirectSoundCreateStream(&desc, &ds);
    if (result < 0)
        return result;
    if (is3D) {
        source.direct = 0;
        source.directHF = 0;
        source.room = -3000;
        source.roomHF = 0;
        source.roomRolloff = 0.0f;
        source.obstruction = 0;
        source.obstructionLF = 0.0f;
        source.occlusion = 0;
        source.occlusionLF = 0.0f;
        IDirectSoundStream_SetI3DL2Source(ds, &source, 0);
        IDirectSoundStream_SetMinDistance(ds, 1.0f, 0);
        IDirectSoundStream_SetRolloffCurve(ds, unk_4B914C, 4, 0);
    }
    return 0;
}

/* gives the stream a file; the first packet is read by update(). 1 when there is no file */
int SoundStream::start(int sound, int stream, int size, float volume, float fade, int loop, int hz, int is3D, int ownsStream)
{
    WaveFormat wave;
    int i;

    unk0 = 0;
    sub_26C90(&wave, hz, 4, is3D ? 1 : 2);
    IDirectSoundStream_SetFormat(ds, &wave);
    unk58 = 1.0f;
    this->volume = volume;
    unk4C = sound;
    this->fade = fade;
    unk60 = sub_28180(sound, volume, fade, 1.0f, 0);
    unk24 = 0;
    unk64 = 0;
    IDirectSoundStream_Pause(ds, 1);
    ds->Discontinuity();
    IDirectSoundStream_SetVolume(ds, unk60);
    if (stream == -1)
        return 1;
    unk2 = 0;
    looped = loop != 0;
    this->stream = stream;
    this->size = size;
    pos = 0;
    this->ownsStream = ownsStream;
    unk2C = 1;
    for (i = 0; i < 3; i++)
        status[i] = 0;
    state = 0;
    if (this->is3D) {
        IDirectSoundStream_SetPosition(ds, 0.0f, 0.0f, 0.05f, 1);
        IDirectSoundStream_SetMaxDistance(ds, 100.0f, 1);
    }
    return 0;
}
