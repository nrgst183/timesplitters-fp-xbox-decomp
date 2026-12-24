/* 0x05FFF0-0x061680: d:/build/game/anim/cs_anim.c, cut-scene animation streamed from the disc, and the events of animations */
#include <stdio.h>
#include <string.h>
#include "types.h"
#include "text.h"
#include "actors.h"
#include "model.h"
#include "game.h"
#include "maths.h"
#include "system.h"
#include "pak.h"
#include "level.h"
#include "pose.h"
#include "animcalls.h"

/* what a cut-scene animation starts with; the offsets count from here. Only these fields are known. */
typedef struct CsAnim {
    int   unk00;
    int   first;                /* 0x04 offset of the first frame, always in memory */
    int   unk08[3];
    int   blockSize;            /* 0x14 */
    int   numBlocks;            /* 0x18 */
    int   blocks;               /* 0x1C offset of the CsBlocks */
    int   frames;               /* 0x20 offset of the place of each frame in its block */
    int   tracks;               /* 0x24 offset of the place of each track in a frame */
} CsAnim;

typedef struct CsBlock { int frame, count; } CsBlock;       /* frames in a block */

extern int dword_4D19C8;                                    /* the stream, -1 = none */
extern int dword_4D19CC, dword_4D19D0, dword_4D19D4;        /* track and frames of the two results kept below */
extern char *dword_6D782C, *dword_6D7830;
extern CsAnim *dword_6D7818;
extern int dword_6D7820, dword_6D7824, dword_6D7828;
extern CsBlock *dword_6D7834;
extern int *dword_6D7838, *dword_6D783C;
extern int dword_7DE520[4], dword_7DE540[4];                /* state and number of the block in each of the four buffers */
extern char *dword_7DE530;                                  /* the buffers */

char *sub_6F510(void);

static __inline float distSq(Vec3 *a, Vec3 *b)
{
    float x = b->x - a->x, y = b->y - a->y, z = b->z - a->z;
    return x * x + y * y + z * z;
}

void sub_5FFF0(int size)
{
    if (byte_7DE455 == 10 && !(g_gameFlags & 0x20000000))
        dword_7DE530 = (char *)(((int)blockGetMem() + blockGetSize() - ((size + 31) & ~31) + 31) & ~31);
    else
        dword_7DE530 = memAllocAligned(32, size, 0);
}

void sub_60050(void)
{
    char *name = sub_6F510();
    char *text = 0;
    char word[128];
    char path[128];
    int i;

    text = cutsceneGetInfo();
    path[0] = 0;
    dword_4D19CC = -1000;
    dword_4D19D0 = -1000;
    dword_4D19D4 = -1000;
    dword_6D782C = 0;
    dword_6D7830 = 0;
    while (parseToken(&text, word) > -1) {
        if (strncmp(word, "STREAM", 6) == 0) {
            parseToken(&text, word);
            sprintf(path, "%s%s%s/%s", "assets/ts/cutscenes/", name, "/xbox/output", word);
        }
    }
    if (dword_7BB260.unk28) {
        dword_6D7834 = (CsBlock *)((char *)dword_6D7818 + dword_6D7818->blocks);
        dword_6D7838 = (int *)((char *)dword_6D7818 + dword_6D7818->frames);
        dword_6D783C = (int *)((char *)dword_6D7818 + dword_6D7818->tracks);
        dword_6D7820 = 0;
        dword_6D7824 = 0;
        dword_6D7828 = dword_6D7818->blockSize;
        dword_4D19C8 = pakGetSortKey(path, 0, "d:/build/game/anim/cs_anim.c", 173);
        sub_5FFF0(dword_6D7818->blockSize * 4);
        for (i = 0; i < 4; i++) {
            if (i >= dword_6D7818->numBlocks)
                break;
            sub_29850(dword_4D19C8, dword_7DE530 + dword_6D7818->blockSize * i, dword_6D7818->blockSize * i, dword_6D7818->blockSize);
            while (!streamIsDone(dword_4D19C8))
                sub_62B60();
            dword_7DE540[i] = dword_6D7820++;
            dword_7DE520[i] = 0;
        }
    }
}

/* reads the next block into its buffer, when the one that is in it was played */
void sub_60210(void)
{
    int i;
    CsBlock *block;
    if (!dword_7BB260.unk28 || dword_4D19C8 < 0)
        return;
    for (i = 0; i < 4; i++) {
        if (dword_7DE520[i] && streamIsDone(dword_4D19C8))
            dword_7DE520[i] = 0;
    }
    block = &dword_6D7834[dword_7DE540[dword_6D7824]];
    if (dword_7BB260.frame > block->frame + block->count && streamIsDone(dword_4D19C8) && dword_6D7820 < dword_6D7818->numBlocks) {
        sub_29850(dword_4D19C8, dword_7DE530 + dword_6D7824 * dword_6D7818->blockSize, dword_6D7820 * dword_6D7818->blockSize, dword_6D7818->blockSize);
        dword_7DE540[dword_6D7824] = dword_6D7820++;
        dword_7DE520[dword_6D7824++] = 1;
        if (dword_6D7824 >= 4)
            dword_6D7824 = 0;
    }
}

void sub_60310(void)
{
    if (dword_4D19C8 != -1) {
        streamClose(dword_4D19C8);
        dword_4D19C8 = -1;
    }
    dword_4D19CC = -1000;
    dword_6D782C = 0;
    dword_4D19D0 = -1000;
    dword_6D7830 = 0;
    dword_4D19D4 = -1000;
    dword_7DE530 = 0;
    if (dword_7BB248 != -1) {
        if (!sub_1CEB00(dword_79094C))
            pakClose(dword_7BB248);
        dword_7BB248 = -1;
    }
}

/* the data of a frame, or the first one when its block is not loaded */
char *sub_60390(int frame)
{
    int i;
    if (!frame)
        return (char *)dword_6D7818 + dword_6D7818->first;
    for (i = 0; i < 4; i++) {
        if (frame >= dword_6D7834[dword_7DE540[i]].frame
            && frame < dword_6D7834[dword_7DE540[i]].frame + dword_6D7834[dword_7DE540[i]].count) {
            if (dword_7DE520[i])
                break;
            return dword_7DE530 + dword_6D7818->blockSize * i + dword_6D7838[frame];
        }
    }
    return (char *)dword_6D7818 + dword_6D7818->first;
}

/* one track of a frame; the last two answers for a track are kept */
char *sub_60410(int frame, int track)
{
    char *result;

    if (!dword_7DE530 || frame < 0)
        frame = 0;
    if (frame >= dword_7BB260.length)
        frame = dword_7BB260.length - 1;
    if (dword_4D19CC == track) {
        if (frame == dword_4D19D0)
            return dword_6D782C;
        if (frame == dword_4D19D4)
            return dword_6D7830;
    } else {
        dword_4D19D0 = -1000;
        dword_4D19D4 = -1000;
        dword_4D19CC = track;
    }
    result = sub_60390(frame) + dword_6D783C[dword_7BB260.numActors * frame + track];
    if ((frame > dword_4D19D0 && dword_4D19D0 < dword_4D19D4) || (frame < dword_4D19D0 && dword_4D19D0 < dword_4D19D4)) {
        dword_4D19D0 = frame;
        dword_6D782C = result;
    } else {
        dword_4D19D4 = frame;
        dword_6D7830 = result;
    }
    return result;
}

/* matrices of a part, its children and the parts after it: from relative to the parent to absolute */
/* NONMATCHING: eax and ecx are swapped */
void sub_604D0(char **model, Mtx *mtx, int part)
{
    do {
        if (FIELD(BoneLink *, *model, 0x14)[part].parent >= 0)
            matMul(&mtx[part], &mtx[part], &mtx[FIELD(BoneLink *, *model, 0x14)[part].parent]);
        if (FIELD(BoneLink *, *model, 0x14)[part].child >= 0)
            sub_604D0(model, mtx, FIELD(BoneLink *, *model, 0x14)[part].child);
        part = FIELD(BoneLink *, *model, 0x14)[part].next;
    } while (part >= 0);
}

/* frame of an actor's animation from the time of the cut-scene; negative ones are wrapped */
void sub_60670(void *scene, int actor, AnimSlot *slot, float unused)
{
    float length = g_animHeaders[slot->index]->numFrames;
    if (length > 0.0f) {
        slot->frame = F32(scene, 8) - F32(scene, actor * 44 + 0x34);
        if (slot->frame > length)
            slot->frame = length;
        while (slot->frame < 0.0f)
            slot->frame += length;
    }
}

/* NONMATCHING: eax and ecx are swapped after the division */
CsCamera *sub_606E0(int frame)
{
    int *p, n;
    if (frame < 0)
        frame = 0;
    if (frame >= dword_7BB260.length)
        frame = dword_7BB260.length - 1;
    if (dword_7BB260.unk28)
        return (CsCamera *)sub_60410(frame, 0);
    p = (int *)dword_6D780C;
    p += p[2] / 4;
    n = *p++;
    return (CsCamera *)p + p[n * 16 + frame];
}

void sub_60740(int frame, Quat *rot, Vec3 *pos, int *unk1C)
{
    CsCamera *camera = sub_606E0(frame);
    if (camera) {
        if (rot)
            rot->x = camera->rot.x, rot->y = camera->rot.y, rot->z = camera->rot.z, rot->w = camera->rot.w;
        if (pos)
            pos->x = camera->pos.x, pos->y = camera->pos.y, pos->z = camera->pos.z;
        if (unk1C)
            *unk1C = camera->unk1C;
    }
}

/* camera values between the frame of the slot and `next` */
void sub_607A0(AnimSlot *slot, int next, float *unk20, float *unk24, int *unk2C, int *unk30, int *unk28)
{
    int frame = (int)(dword_4D1994 * slot->frame);
    float start = frame * (1.0f / dword_4D1994);
    float end = (next + 1) * (1.0f / dword_4D1994);
    float t = (slot->frame - start) / (end - start);
    CsCamera *a, *b;

    if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    a = sub_606E0(next);
    b = sub_606E0(frame);
    if (unk20)
        *unk20 = (b->unk20 - a->unk20) * t + a->unk20;
    if (unk24)
        *unk24 = (b->unk24 - a->unk24) * t + a->unk24;
    if (unk2C)
        *unk2C = a->unk2C;
    if (unk30)
        *unk30 = a->unk30;
    if (unk28)
        *unk28 = a->unk28;
}

/* where the values of track n (from 1) of an actor stand in a frame; 0: it has none */
int sub_60880(void *scene, int actor, int frame, int n, char **out)
{
    char *data = PTR(scene, actor * 44 + 0x44);
    char *place;

    if (frame < 0)
        frame = 0;
    if (frame >= dword_7BB260.length)
        frame = dword_7BB260.length - 1;
    if (S32(scene, 0x28)) {
        AnimHeader *header;

        if (n < 1 || n > S32(data, 0x18))
            return 0;
        header = (AnimHeader *)(data + S32(data, 4));
        place = sub_60410(frame, *(int *)header->unk20) + (n - 1) * 24;
    } else {
        if (!S32(data, n * 4 + 0x14))
            return 0;
        place = data + (S32(data, n * 4 + 0x14) / 4 + frame * 6) * 4;
    }
    *out = place;
    return 1;
}

/* the camera jumps between this frame and the next, or between the next two */
int sub_60920(void *scene)
{
    Vec3 a, b;
    int frame;

    if (!dword_6D780C || !scene)
        return 0;
    frame = (int)(F32(scene, 8) * dword_4D1994);
    if (frame < 1 || frame > S32(scene, 0) - 10)
        return 0;
    sub_60740(frame, 0, &a, 0);
    sub_60740(frame + 1, 0, &b, 0);
    if (distSq(&a, &b) > 100.0f)
        return 1;
    if ((int)((1.0f / dword_4E8CEC + F32(scene, 8)) * dword_4D1994) - frame == 2) {
        sub_60740(frame + 1, 0, &a, 0);
        sub_60740(frame + 2, 0, &b, 0);
        if (distSq(&a, &b) > 100.0f)
            return 1;
    }
    return 0;
}

/* matrices of the vertices that follow more than one part; whole: with full weight */
static void sub_60540(Pose *pose, int whole)
{
    int *part = pose->skin->groups->list;                  /* pairs: number of the part, weight */
    float *weight = (float *)part + 1;
    int i;
    for (i = 0; i < pose->skin->numWeights; part += 2, weight += 2, i++) {
        if (*weight != 1.0f) {
            if (whole)
                matInterpolate(&pose->skin->rest[*part], &pose->mtx[*part], &pose->skinMtx[i], 1.0f);
            else
                matInterpolate(&pose->skin->rest[*part], &pose->mtx[*part], &pose->skinMtx[i], *weight);
        }
    }
}

static void sub_605D0(Pose *pose)
{
    int *part = pose->skin->groups->list;                  /* pairs: number of the part, weight */
    float *weight = (float *)part + 1;
    int i;
    for (i = 0; i < pose->skin->numWeights; part += 2, weight += 2, i++) {
        if (*weight == 1.0f) {
            sub_1531D0(&pose->skinMtx[i], &pose->mtx[*part]);
        } else {
            int parent = pose->skin->links[*part].parent;
            if (parent != -1)
                matMul(&pose->skinMtx[i], &pose->skinMtx[i], &pose->mtx[parent]);
        }
    }
}

int cutsceneLoadAnim(char *name, int index)
{
    char path[512];
    index += 5;
    sprintf(path, "%s%s", "assets/ts/cutscenes/", name);
    sub_57F30(path, index, 0);
    return index;
}

/* matrices of an actor at the time of the cut-scene */
void sub_60B30(void *scene, int actor, Pose *pose, int absolute)
{
    int cut = sub_60920(scene);
    AnimSlot *slot = &pose->slot;
    AnimHeader *header;
    __int64 flags;
    int from, to, i;
    float t;

    sub_60670(scene, actor, slot, 1.0f);
    header = g_animHeaders[slot->index];
    flags = g_animFlags[slot->index];
    sub_585B0(slot, &from, &to);
    if (from != to) {
        float start = header->keyFrames[from] * (1.0f / dword_4D1994);
        float end = header->keyFrames[to] * (1.0f / dword_4D1994);
        t = (slot->frame - start) / (end - start);
    } else {
        t = 0.0f;
    }
    if (cut) {
        if (t < 0.5f)
            t = 0.0f;
        else
            t = 1.0f;
    }
    for (i = 0; i < header->numParts; i++) {
        AnimFrame a, b;
        Quat p, q, r;
        sub_59320(header, i, from, &a, 1.0f);
        sub_59320(header, i, to, &b, 1.0f);
        p.x = a.rot.x; p.y = a.rot.y; p.z = a.rot.z; p.w = a.rot.w;
        q.x = b.rot.x; q.y = b.rot.y; q.z = b.rot.z; q.w = b.rot.w;
        sub_150960(&p.x, &q.x, t, &r.x);
        quatToMatrix(pose->mtx[i].m[0], &r.x);
        if (i == 0) {
            if (flags & 0x180000000082) {
                pose->pos.x = (b.pos.x - a.pos.x) * t + a.pos.x;
                pose->pos.y = (b.pos.y - a.pos.y) * t + a.pos.y;
                pose->pos.z = (b.pos.z - a.pos.z) * t + a.pos.z;
                pose->mtx[0].m[3][0] = pose->pos.x;
                pose->mtx[0].m[3][1] = pose->pos.y;
                pose->mtx[0].m[3][2] = pose->pos.z;
            } else {
                pose->mtx[0].m[3][0] = 0.0f;
                pose->mtx[0].m[3][1] = (b.pos.y - a.pos.y) * t + a.pos.y;
                pose->mtx[0].m[3][2] = 0.0f;
            }
        } else {
            pose->mtx[i].m[3][0] = (b.pos.x - a.pos.x) * t + a.pos.x;
            pose->mtx[i].m[3][1] = (b.pos.y - a.pos.y) * t + a.pos.y;
            pose->mtx[i].m[3][2] = (b.pos.z - a.pos.z) * t + a.pos.z;
        }
    }
    if (absolute) {
        for (i = 0; i < pose->skin->numParts; i++)
            sub_1531D0(&pose->skin->rest[i], &pose->mtx[i]);
    }
    sub_60540(pose, absolute);
    sub_604D0((char **)pose, pose->mtx, 0);
    sub_605D0(pose);
    if (flags & 0x180000000082) {
        pose->move.x = pose->pos.x - pose->last.x;
        pose->move.y = pose->pos.y - pose->last.y;
        pose->move.z = pose->pos.z - pose->last.z;
        pose->last.x = pose->pos.x;
        pose->last.y = pose->pos.y;
        pose->last.z = pose->pos.z;
    } else {
        pose->move.x = 0.0f;
        pose->move.y = 0.0f;
        pose->move.z = 0.0f;
    }
}

/* box around the parts of an actor at the time of the cut-scene */
void sub_60F80(void *scene, int actor, Pose *pose, Vec3 *lo, Vec3 *hi)
{
    AnimSlot *slot = &pose->slot;
    int cut = sub_60920(scene);
    float saved = slot->frame;
    AnimHeader *header;
    __int64 flags;
    int from, to, i;
    float t;

    sub_60670(scene, actor, slot, 1.0f);
    header = g_animHeaders[slot->index];
    flags = g_animFlags[slot->index];
    sub_585B0(slot, &from, &to);
    if (from != to) {
        float start = header->keyFrames[from] * (1.0f / dword_4D1994);
        float end = header->keyFrames[to] * (1.0f / dword_4D1994);
        t = (slot->frame - start) / (end - start);
    } else {
        t = 0.0f;
    }
    if (cut) {
        if (t < 0.5f)
            t = 0.0f;
        else
            t = 1.0f;
    }
    pose->mtx = memAlloc(250 * sizeof(Mtx), 0);
    for (i = 0; i < header->numParts; i++) {
        AnimFrame a, b;
        Quat p, q, r;
        sub_59320(header, i, from, &a, 1.0f);
        sub_59320(header, i, to, &b, 1.0f);
        p.x = a.rot.x; p.y = a.rot.y; p.z = a.rot.z; p.w = a.rot.w;
        q.x = b.rot.x; q.y = b.rot.y; q.z = b.rot.z; q.w = b.rot.w;
        sub_150960(&p.x, &q.x, t, &r.x);
        quatToMatrix(pose->mtx[i].m[0], &r.x);
        if (i <= 0 && !(flags & 0x180000000082)) {
            pose->mtx[i].m[3][0] = 0.0f;
            pose->mtx[i].m[3][1] = (b.pos.y - a.pos.y) * t + a.pos.y;
            pose->mtx[i].m[3][2] = 0.0f;
        } else {
            pose->mtx[i].m[3][0] = (b.pos.x - a.pos.x) * t + a.pos.x;
            pose->mtx[i].m[3][1] = (b.pos.y - a.pos.y) * t + a.pos.y;
            pose->mtx[i].m[3][2] = (b.pos.z - a.pos.z) * t + a.pos.z;
        }
    }
    sub_604D0((char **)pose, pose->mtx, 0);
    lo->x = 3.4028235e38f;
    lo->y = 3.4028235e38f;
    lo->z = 3.4028235e38f;
    hi->x = -3.4028235e38f;
    hi->y = -3.4028235e38f;
    hi->z = -3.4028235e38f;
    for (i = 0; i < header->numParts; i++) {
        if (lo->x > pose->mtx[i].m[3][0])
            lo->x = pose->mtx[i].m[3][0];
        if (hi->x < pose->mtx[i].m[3][0])
            hi->x = pose->mtx[i].m[3][0];
        if (lo->y > pose->mtx[i].m[3][1])
            lo->y = pose->mtx[i].m[3][1];
        if (hi->y < pose->mtx[i].m[3][1])
            hi->y = pose->mtx[i].m[3][1];
        if (lo->z > pose->mtx[i].m[3][2])
            lo->z = pose->mtx[i].m[3][2];
        if (hi->z < pose->mtx[i].m[3][2])
            hi->z = pose->mtx[i].m[3][2];
    }
    memFree(pose->mtx);
    pose->mtx = 0;
    slot->frame = saved;
}

/* frame of the n-th event with one of these flags, -1 = none */
int sub_613D0(int anim, unsigned short flags, int n)
{
    AnimEvents *events = animExists(anim);
    int i;
    if (!events)
        return -1;
    for (i = 0; i < events->count; i++)
        if ((unsigned short)(events->event[i].flags & flags) && --n == 0)
            break;
    if (n == 0)
        return events->event[i].frame;
    return -1;
}

int sub_61450(int anim, unsigned short flags)
{
    AnimEvents *events;
    int i;
    if (anim <= 0)
        return 0;
    events = animExists(anim);
    if (!events)
        return 0;
    for (i = 0; i < events->count; i++)
        if ((unsigned short)(events->event[i].flags & flags))
            return 1;
    return 0;
}

/* did the animation pass the n-th event in this tick; it may run backwards */
int sub_614B0(Prop *prop, unsigned short flags, int n)
{
    int to, from;
    AnimSlot *slot = modelGetAnimSlot(prop);
    int frame = sub_613D0(slot->anim, flags, n);

    if (frame < 0)
        return 0;
    animSlotGetFrames(slot, &to, &from);
    if (slot->unk34 > 0.0f) {
        if (frame == 0) {
            if (to != 0)
                return 0;
        } else if (from <= to) {
            if (frame <= from || frame > to)
                return 0;
        } else if (frame <= from && frame > to)
            return 0;
        return 1;
    }
    if (slot->unk34 < 0.0f) {
        if (from >= to) {
            if (frame >= from || frame < to)
                return 0;
        } else if (frame >= from && frame < to)
            return 0;
        return 1;
    }
    return 0;
}

/* did it pass any such event */
int sub_61570(Prop *prop, unsigned short flags)
{
    AnimSlot *slot = modelGetAnimSlot(prop);
    AnimEvents *events = animExists(slot->anim);
    int i, to, from;

    if (!events)
        return 0;
    animSlotGetFrames(slot, &to, &from);
    for (i = 0; i < events->count; i++) {
        if ((unsigned short)(events->event[i].flags & flags)) {
            int frame = events->event[i].frame;
            if (frame == 0) {
                if (to == 0)
                    return 1;
            } else if (from <= to) {
                if (frame > from && frame <= to)
                    return 1;
            } else if (frame > from || frame <= to) {
                return 1;
            }
        }
    }
    return 0;
}

int sub_61630(Prop *prop, unsigned short flags, int n)
{
    int to;
    AnimSlot *slot = modelGetAnimSlot(prop);
    int frame = sub_613D0(slot->anim, flags, n);
    if (frame == -1)
        return 0;
    animSlotGetFrames(slot, &to, 0);
    return to >= frame;
}
