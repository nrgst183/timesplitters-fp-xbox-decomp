/* 0x0217B0-0x021FB0: ways to start a sound, usually at a position. Each fills a SoundRequest from the defaults.
   sub_21780, sub_21860, sub_218A0 and sub_218D0 of the same family are in tex.c. The name unk14 is the field's: pitch or volume, not settled. */
#include "types.h"
#include "sound.h"

int sub_217B0(int sound, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21800(int sound, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.flags |= 0xA0;
    r.id = sound;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21910(int sound, float volume, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.volume = volume;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21970(int sound, int delay, float volume, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.flags |= 0xA0;
    r.delay = delay;
    r.id = sound;
    r.volume = volume;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_219E0(int sound, int delay, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.delay = delay;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21A40(int sound, int delay, float range, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.delay = delay;
    r.range = range;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21AA0(int sound, int delay, float range, float unk14, float volume, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.delay = delay;
    r.volume = volume;
    r.range = range;
    r.unk14 = unk14;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21B20(int sound, int delay, float range, float unk14, float volume, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.delay = delay;
    r.volume = volume;
    r.range = range;
    r.flags |= 0xA0;
    r.unk14 = unk14;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21BB0(int sound, float range, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.range = range;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21C10(int sound, float range, float volume, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.range = range;
    r.volume = volume;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21C80(int sound, float range, float volume, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.flags |= 0xA0;
    r.id = sound;
    r.range = range;
    r.volume = volume;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21D00(int sound, float range, float unk14, float volume, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.flags |= 0xA0;
    r.id = sound;
    r.range = range;
    r.unk14 = unk14;
    r.volume = volume;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21D80(int sound, float range, float volume, float unk08, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.flags |= 0x2A0;
    r.id = sound;
    r.range = range;
    r.volume = volume;
    r.unk08 = unk08;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21E00(int sound, float unk14, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.unk14 = unk14;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21E60(int sound, float volume, float unk14, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.volume = volume;
    r.unk14 = unk14;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    return sub_45820(&r);
}

int sub_21ED0(int sound, float range, float volume, float unk08, float unk14, Vec3 *pos, int flags)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.range = range;
    r.unk08 = unk08;
    r.volume = volume;
    r.unk14 = unk14;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    r.flags |= flags;
    return sub_45820(&r);
}

int sub_21F60(int sound, float volume, float unk14, int flags)
{
    SoundRequest r;
    sub_45390(&r);
    r.id = sound;
    r.flags |= flags;
    r.volume = volume;
    r.unk14 = unk14;
    return sub_45820(&r);
}

int sub_21FB0(int sound, float range, float unk14, float volume, Vec3 *pos)
{
    SoundRequest r;
    sub_45390(&r);
    r.hasPos = 1;
    r.id = sound;
    r.range = range;
    r.unk14 = unk14;
    r.pos.x = pos->x;
    r.pos.y = pos->y;
    r.pos.z = pos->z;
    r.volume = volume;
    return sub_45820(&r);
}
