/* 0x055D90-0x05FFFF: animation tables and per-model animation state */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "types.h"
#include "actors.h"
#include "draw.h"
#include "maths.h"
#include "system.h"
#include "model.h"
#include "rooms.h"
#include "game.h"
#include "level.h"
#include "net.h"
#include "pak.h"
#include "cpu.h"
#include "texture.h"
#include "weapons.h"
#include "random.h"
#include "scenes.h"
#include "uicalls.h"
#include "chrcalls.h"
#include "hits.h"
#include "animcalls.h"
#include "matchvars.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "worldcalls.h"
#include "vertexPut.h"
#include "frontvars.h"

extern struct AnimEvents *dword_7E1BE0[];                   /* by index; the record is in csanim.c */
static int dword_6D77F8, dword_6D77FC, dword_6D6E14, dword_6D77E4;
extern int dword_7E3F6C, dword_6D613C;
extern Skeleton dword_7E3960[];

extern int dword_7E71C4, dword_7E71CC, dword_7E71D0, dword_7E71D4, dword_7E71D8, dword_7E71DC, dword_7E71E0, dword_7E71E4, dword_7E71E8, dword_7E71EC;
extern int dword_6B7A94, dword_6B7A98, dword_6B7A9C, dword_6B7AA0, dword_6B7AA4, dword_4C0468;
extern int dword_6D6108, dword_6D610C, dword_6D6110, dword_6D6140, dword_6D615C;
extern Pool unk_6D77D0;
extern PartPoints unk_6D6E20[10];
extern int dword_4D1998[4][3];

extern AnimHeader *dword_7E2AA0[941];
static void *dword_6D7800;
int sub_1B9D90(Player *player);
void sub_5C5B0(Prop *prop, AnimSlot *slot, AnimSlot *slot2, ObjBlend *blend, int first, int last);
void sub_1C8520(void), sub_1C8540(void), sub_1CA2F0(void), sub_350EC0(void), sub_6F8F0(void);

void sub_23150(int, int, int, int, float, float);
void sub_58A40(ObjInst *obj, int, float seconds, int);
void sub_56E30(void);
void sub_5F040(ObjInst *obj);
void sub_5C420(int);

AnimHeader *animGetHeader(int anim)
{
    short index = g_animIndex[anim];
    if (index >= 0)
        return g_animHeaders[index];
    return 0;
}

void animSetFlags(int anim, unsigned __int64 flags)
{
    g_animFlags[g_animIndex[anim]] = flags;
}

struct AnimEvents *animExists(int anim)
{
    if (anim > 0 && anim >= 37 && anim < 3075)
        return dword_7E1BE0[g_animIndex[anim]];
    return 0;
}

void sub_56050(int a, int b, int c, int d) { sub_55D90(dword_7E71C8, a, b, c, d); }

void sub_55E40(Camera *p, float a, float b, float c) { p->unk3C = a; p->unk38 = b; p->unk40 = c; }

void sub_55E70(float a, float b, float c) { sub_55E40(dword_7E71C8, a, b, c); }

/* swap the current camera(?) block with the saved copy */
void sub_55EC0(void)
{
    Camera tmp = *dword_7E71C8;
    *dword_7E71C8 = dword_6D6058;
    dword_6D6058 = tmp;
}

float sub_560E0(int a, float b)
{
    float result;
    int size = texGetWidth(a);
    if (size)
        result = b / (float)size;
    else
        result = 0.0f;
    return result;
}

float sub_56120(int a, float b)
{
    float result;
    int size = texGetHeight(a);
    if (size)
        result = b / (float)size;
    else
        result = 0.0f;
    return result;
}

void sub_56630(void)
{
    sub_1C5D0((Mtx *)PTR(dword_7B0CC0, 516));
    sub_1C6F0((Mtx *)PTR(dword_7B0CC0, 520));
}

int sub_56E90(void)
{
    if (dword_6D60D8 == 1 || dword_6D60D8 == 3 || dword_6D60D8 == 7 ||
        dword_6D60D8 == 11 || dword_6D60D8 == 12 || dword_6D60D8 == 13)
        return 1;
    return 0;
}

void sub_56F30(void)
{
    if (dword_6D60A8 == dword_7E3F6C && (padGetButtons(sub_356800(0)) & 0x200)) {
        sub_56E30();
        if (!dword_6D613C)
            gameSetPaused(0);
    }
}

void animSlotGetFrames(AnimSlot *slot, int *frame, int *frame2)
{
    if (frame)
        *frame = (int)(slot->frame * dword_4D1994);
    if (frame2)
        *frame2 = (int)(slot->frame2 * dword_4D1994);
}

int animSlotIsFinished(ObjInst *state)
{
    return state->slot[0].unk50 && state->slot[0].frame >= g_animHeaders[state->slot[0].index]->numFrames;
}

/* the slot being blended in, or the main one */
AnimSlot *modelGetAnimSlot(Prop *model)
{
    ObjInst *state = model->obj;
    if (state->blend > 0.0f)
        return &state->slot[1];
    return &state->slot[0];
}

int modelIsPlaying(Prop *model, int anim)
{
    ObjInst *state = model->obj;
    return state->slot[0].anim == anim || state->slot[1].anim == anim;
}

int sub_59DD0(ObjInst *obj)
{
    if (obj) {
        if (!obj->slot[1].anim)
            return obj->slot[0].unk50;
        return obj->slot[1].unk50;
    }
    return 0;
}

int modelMainAnimHasFlags(Prop *model, unsigned __int64 flags)
{
    int index = model->obj->slot[0].index;
    return g_animHeaders[index] && (g_animFlags[index] & flags);
}

int modelBlendAnimHasFlags(Prop *model, unsigned __int64 flags)
{
    int index = model->obj->slot[1].index;
    return g_animHeaders[index] && (g_animFlags[index] & flags);
}

void sub_5A0E0(int i, int a, char *name, int unused, int keep)
{
    Skeleton *req = &dword_7E3960[i];
    req->type = i;
    req->unk00 = 1;
    if (!keep)
        req->anim = a;
    sub_57F30(name, a, 0);
}

int animStateIsBlending(ObjInst *state) { return state->blend != 0.0f; }

float sub_5A180(void *p)
{
    if (p) {
        if (S32(p, 32) == 8)
            return F32(PTR(p, 124), 2824);
        if (S32(p, 32) == 4096)
            return F32(PTR(p, 124), 64);
    }
    return 1.0f;
}

float sub_5A1B0(void *p)
{
    if (p) {
        if (S32(p, 32) == 8)
            return F32(PTR(p, 124), 2832);
        if (S32(p, 32) == 4096)
            return F32(PTR(p, 124), 68);
    }
    return 1.0f;
}

int modelIsActiveAnim(Prop *model, int anim)
{
    ObjInst *state = model->obj;
    return (state->blend > 0.0f && state->slot[1].anim == anim) ||
           (state->blend <= 0.0f && state->slot[0].anim == anim);
}

float modelGetAnimFrame(Prop *model)
{
    AnimSlot *slot = modelGetAnimSlot(model);
    float frame;
    if (slot)
        frame = slot->frame;
    else
        frame = 0.0f;
    return frame;
}

void sub_5BA00(ObjInst *state)
{
    float frame = 0.0f;
    AnimHeader *header;
    state->slot[0].unk34 = 0.0f;
    header = g_animHeaders[state->slot[0].index];
    if (header && header->numFrames < 0.0f)
        frame = header->numFrames;
    state->slot[0].frame2 = frame;
    state->slot[0].frame = frame;
}

void sub_5C2B0(int i)
{
    matMul(&unk_6D6188[dword_6D77F0 + 1], &dword_6D6E18[i], &unk_6D6188[dword_6D77F0]);
    dword_6D77F4 = 1;
}

void sub_5F430(void *p)
{
    sub_5F040(FIELD(ObjInst *, p, 4));
    S32(p, 24) |= 2;
    S32(p, 40) |= 0x200000;
}

void sub_5FC60(void)
{
    dword_6D780C = 0;
    dword_6D77F8 = dword_6D77FC;
    dword_6D6E14 = dword_6D77E4;
    sub_5C420(0);
    sub_5C2F0();
}

/* this one and sub_59210 are inline functions: sub_59320 calls them and does not know which registers they leave alone */
__inline void copyWordAligned(void *dst, void *src, unsigned int size)
{
    short *d = dst;
    short *s = src;
    if ((int)src & 2) {
        *d++ = *s++;
        size -= 2;
    }
    memcpy(d, s, size);
}

static __forceinline float absf(float f)
{
    int bits = *(int *)&f & 0x7FFFFFFF;
    return *(float *)&bits;
}

float animSlotGetProgress(ObjInst *state)
{
    AnimHeader *header = g_animHeaders[state->slot[0].index];
    if (header && !(1.1920929e-7f > absf(header->numFrames)))
        return state->slot[0].frame / header->numFrames;
    return 0.0f;
}

float modelGetAnimProgress(Prop *model)
{
    AnimSlot *slot = modelGetAnimSlot(model);
    if (!slot->anim)
        return 0.0f;
    return slot->frame / g_animHeaders[slot->index]->numFrames;
}

int animStateNearEnd(ObjInst *state, float margin)
{
    return state->blend == 0.0f &&
           state->slot[0].frame > g_animHeaders[state->slot[0].index]->numFrames - margin;
}

void animSlotSetFrame(AnimSlot *slot, float frame)
{
    AnimHeader *header;
    if (slot) {
        header = g_animHeaders[slot->index];
        if (header && frame > header->numFrames)
            frame = header->numFrames;
        else if (frame < 0.0f)
            frame = 0.0f;
        slot->frame2 = frame;
        slot->frame = frame;
    }
}

/* the size of a view and what follows from it */
void sub_55D90(Camera *camera, int x0, int y0, int x1, int y1)
{
    camera->x1 = x1;
    camera->x0 = x0;
    camera->y1 = y1;
    camera->y0 = y0;
    camera->cx = (x0 + x1 + 1) >> 1;
    camera->halfWidth = (x1 - x0 + 1) >> 1;
    camera->width = x1 - x0 + 1;
    camera->scaleX = (float)(x1 - x0 + 1) / (float)dword_7E71EC;
    camera->smallX = x1 - x0 + 1 <= dword_4E8CF0 >> 1;
    camera->cy = (y0 + y1 + 1) >> 1;
    camera->halfHeight = (y1 - y0 + 1) >> 1;
    camera->height = y1 - y0 + 1;
    camera->scaleY = (float)(y1 - y0 + 1) / (float)dword_7E71C4;
    camera->smallY = y1 - y0 + 1 <= dword_4E8CF4 >> 1;
}

/* use a view of the whole screen */
void sub_55F50(void)
{
    dword_7E7180.x0 = dword_7E71E0;
    dword_7E7180.x1 = dword_7E71D4;
    dword_7E7180.cx = dword_7E71E4;
    dword_7E7180.width = dword_7E71EC;
    dword_7E7180.halfWidth = dword_7E71DC;
    dword_7E7180.scaleX = (float)dword_7E71EC / (float)dword_7E71EC;
    dword_7E7180.smallX = 0;
    dword_7E7180.y0 = dword_7E71CC;
    dword_7E7180.y1 = dword_7E71E8;
    dword_7E7180.cy = dword_7E71D8;
    dword_7E7180.height = dword_7E71C4;
    dword_7E7180.halfHeight = dword_7E71D0;
    dword_7E7180.scaleY = (float)dword_7E71C4 / (float)dword_7E71C4;
    dword_7E7180.smallY = 0;
    dword_7E7180.unk3C = dword_4D1920 + 8355841.0f;
    dword_7E7180.unk38 = 0.0f - (dword_4D1920 + 8355841.0f);
    dword_7E7180.unk40 = 256.0f;
    dword_7E71C8 = &dword_7E7180;
}

void sub_56040(void) { sub_55F50(); }

void sub_56080(void)
{
    sub_23150(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->width, dword_7E71C8->height,
              1.0f - dword_7E71C8->unk3C * 1.1920929e-7f,
              1.0f - (dword_7E71C8->unk38 + dword_7E71C8->unk3C) * 1.1920929e-7f);
}

void sub_56160(int texture, int frame, int x0, int y0, int x1, int y1)
{
    sub_1ED50(texture);
    sub_1EDE0(frame, -1);
    sub_1F090(x0, y0, x1, y1, x0 * 16 + 8, y0 * 16 + 8, x1 * 16 + 8, y1 * 16 + 8, 0x7F7F7F80);
}

/* matrices for drawing in pixels */
void sub_565D0(void)
{
    Mtx m;
    matOrtho(&m, (float)dword_7E71C8->x0, (float)dword_7E71C8->y1, (float)dword_7E71C8->x1,
               (float)dword_7E71C8->y0, 0.0f, -1.0f);
    sub_1C5D0(&m);
    sub_1C6F0(&unk_7A5900);
}

void sub_56EC0(void)
{
    dword_6D6128 = dword_6B7A94;
    dword_6D612C = dword_6B7A98;
    dword_4D1940 = dword_4C0468;
    dword_6D6108 = dword_6B7A9C;
    dword_6D610C = dword_6B7AA0;
    dword_6D6110 = dword_6B7AA4;
    dword_6D615C = 0;
    dword_6D6140 = (unsigned int)viewGetFov(dword_7B0CC0);
}

/* ObjInst + 0x98: something with points that follow the parts; free it when it belongs to this prop */
void sub_56FF0(ObjInst *obj)
{
    if (PTR(obj, 0x98)) {
        if (obj->prop->id == FIELD(unsigned int, PTR(obj, 0x98), 0xF4)) {
            poolFree(&unk_6D77D0, PTR(obj, 0x98));
            S32(PTR(obj, 0x98), 0xF0) = 0;
        }
        PTR(obj, 0x98) = 0;
    }
}

/* copies the places of some parts there, in the order of the parts; only the loop runs backwards */
void sub_57040(ObjInst *obj)
{
    char *points = PTR(obj, 0x98);
    Prop *prop = obj->prop;
    int i;
    if (points && obj->mtx && (!prop || (prop->flags & 0x200000))) {
        for (i = S32(points, 0xF0); i; ) {
            i--;
            ((Vec3 *)points)[i].x = obj->mtx[(*(int **)obj->bones)[i] * 16 + 12];
            ((Vec3 *)points)[i].y = obj->mtx[(*(int **)obj->bones)[i] * 16 + 13];
            ((Vec3 *)points)[i].z = obj->mtx[(*(int **)obj->bones)[i] * 16 + 14];
        }
    }
}

/* speed of a point relative to the prop, per second */
void sub_570E0(ObjInst *obj, int i, Vec3 *out)
{
    Mtx m;
    Vec3 move;
    if (obj && obj->partPoints && obj->bones) {
        float *mtx;
        sub_A14B0(&m, obj->prop, 0, 0);
        mtx = &obj->mtx[(*(int **)obj->bones)[i] * 16];
        move.x = mtx[12] - obj->partPoints->pos[i].x;
        move.y = mtx[13] - obj->partPoints->pos[i].y;
        move.z = mtx[14] - obj->partPoints->pos[i].z;
        matRotateVec(&m, &move);
        out->x = (dword_4E8CEC / dword_4E794C) * move.x;
        out->y = (dword_4E8CEC / dword_4E794C) * move.y;
        out->z = (dword_4E8CEC / dword_4E794C) * move.z;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    }
}

void sub_57200(Prop *prop)
{
    prop->unk1C0.x = 2.0f;
    prop->unk1C0.y = 2.0f;
    prop->unk1C0.z = 2.0f;
    prop->centre.x = prop->obj->mtx[12];
    prop->centre.y = prop->obj->mtx[13];
    prop->centre.z = prop->obj->mtx[14];
}

/* matrices of a part, its children (S8 0x4B) and the parts after it (0x4C), from relative to the parent to absolute */
void sub_582A0(ObjInst *obj, Mtx *mtx, int part, int parent)
{
    RoomMesh *parts = (RoomMesh *)obj->model - obj->model->numParts;
    RoomMesh *mesh = &parts[part];
    int above = parent;
    if (mesh->type == 0) {
        if (parent >= 0)
            matMul(&mtx[mesh->matrix], &mtx[mesh->matrix], &mtx[parts[parent].matrix]);
        parent = part;
    }
    if (mesh->child >= 0 && mesh->type != 3)
        sub_582A0(obj, mtx, mesh->child, parent);
    if (mesh->next >= 0)
        sub_582A0(obj, mtx, mesh->next, above);
}

/* the same for parts of kind 2 */
void sub_58340(ObjInst *obj, Mtx *mtx, int part, int parent)
{
    RoomMesh *parts = (RoomMesh *)obj->model - obj->model->numParts;
    RoomMesh *mesh = &parts[part];
    int above = parent;
    if (mesh->type == 2 && parent >= 0)
        matMul(&mtx[mesh->matrix], &mtx[mesh->matrix], &mtx[parts[parent].matrix]);
    if (mesh->type == 0)
        parent = part;
    if (mesh->child >= 0 && mesh->type != 3)
        sub_58340(obj, mtx, mesh->child, parent);
    if (mesh->next >= 0)
        sub_58340(obj, mtx, mesh->next, above);
}

/* parts of kind 2 lie between two others; whole: with full weight */
void sub_583E0(ObjInst *obj, int part, int whole)
{
    RoomMesh *parts = (RoomMesh *)obj->model - obj->model->numParts;
    RoomMesh *mesh = &parts[part];
    if (mesh->type == 2) {
        RoomMesh *child = &parts[mesh->child];
        if (whole)
            matInterpolate(&obj->bones->mtx[obj->bones->unk04[part]], &((Mtx *)obj->mtx)[child->matrix],
                       &((Mtx *)obj->mtx)[mesh->matrix], 1.0f);
        else
            matInterpolate(&obj->bones->mtx[obj->bones->unk04[part]], &((Mtx *)obj->mtx)[child->matrix],
                       &((Mtx *)obj->mtx)[mesh->matrix], mesh->weight);
    }
    if (mesh->child >= 0 && mesh->type != 3)
        sub_583E0(obj, mesh->child, whole);
    if (mesh->next >= 0)
        sub_583E0(obj, mesh->next, whole);
}

/* the two key frames around a time */
static void sub_584A0(AnimHeader *header, float time, int *from, int *to)
{
    int lo, hi, i;
    float scale, a, b;

    if (0.0f >= time || header->numKeys == 1) {
        *to = 0;
        *from = 0;
    } else if (time >= header->numFrames) {
        *from = *to = header->numKeys - 1;
    } else {
        scale = 1.0f / dword_4D1994;
        lo = 0;
        hi = header->numKeys - 1;
        i = hi / 2;
        a = header->keyFrames[i] * scale;
        b = header->keyFrames[i + 1] * scale;
        for (;;) {
            if (time == a) {
                *to = i;
                *from = i;
                return;
            }
            if (time == b) {
                *from = *to = i + 1;
                return;
            }
            if (time > a && time <= b) {
                *from = i;
                *to = i + 1;
                return;
            }
            if (time < a) {
                hi = i;
                i = lo + (i - lo) / 2;
            } else if (time > b) {
                lo = i;
                i += (hi - i) / 2;
            }
            a = header->keyFrames[i] * scale;
            b = header->keyFrames[i + 1] * scale;
        }
    }
}

void sub_585B0(AnimSlot *slot, int *from, int *to)
{
    sub_584A0(g_animHeaders[slot->index], slot->frame, from, to);
}

/* an angle in degrees that the animation gives for a time, 0-360, or -1 */
float sub_58690(AnimHeader *header, float time)
{
    float result = -1.0f;
    int from, to;
    if (header->keyAngles) {
        float t, a, b, angle;
        sub_584A0(header, time, &from, &to);
        if (from != to) {
            float start = header->keyFrames[from] * (1.0f / dword_4D1994);
            float end = header->keyFrames[to] * (1.0f / dword_4D1994);
            t = (time - start) / (end - start);
        } else {
            t = 0.0f;
        }
        a = header->keyAngles[from];
        b = header->keyAngles[to];
        angle = ((b - a) * t + a) * 57.295776f;
        result = angle - (float)floor(angle * 0.0027777778f) * 360.0f;
    }
    return result;
}

/* a character gets another size(?), 0xB08; the usual one is at 0xB0C */
void sub_58C70(Chr *chr, float scale)
{
    chr->flags28 |= 0x20;
    chr->size = scale;
    if (chr->index < g_numPlayers) {
        g_players[chr->index].height = chr->size * 1.8f;
        g_players[chr->index].crouchHeight = chr->size;
        g_players[chr->index].eyeDist = chr->size * 0.2f;
        if (g_players[chr->index].eyeHeight < 1.05f)
            g_players[chr->index].eyeHeight = 1.05f;
    }
}

void sub_58D30(Chr *chr)
{
    chr->flags28 &= ~0x20;
    chr->size = chr->fullSize;
    if (chr->index < g_numPlayers) {
        g_players[chr->index].height = chr->fullSize * 1.8f;
        g_players[chr->index].crouchHeight = chr->fullSize;
        g_players[chr->index].eyeDist = chr->fullSize * 0.2f;
        if (g_players[chr->index].eyeHeight < 1.05f)
            g_players[chr->index].eyeHeight = 1.05f;
    }
}

/* one track at a frame; the camera of a cut-scene comes from the stream (csanim.c), in centimetres */
void sub_59110(void *anim, int track, int frame, TrackKey *out, float unused)
{
    if (frame >= S32(anim, 0x10))
        frame = S32(anim, 0x10) - 1;
    if (U8(anim, 8) & 2) {
        sub_60740(frame, &out->rot, &out->pos, &out->unk1C);
        out->pos.x *= 0.01f;
        out->pos.y *= 0.01f;
        out->pos.z *= 0.01f;
    } else {
        Track *t = &FIELD(Track *, anim, 0x28)[track];
        TrackKey *key = t->keys ? &t->keys[frame] : 0;
        out->pos.x = key->pos.x;
        out->pos.y = key->pos.y;
        out->pos.z = key->pos.z;
        out->rot.x = key->rot.x;
        out->rot.y = key->rot.y;
        out->rot.z = key->rot.z;
        out->rot.w = key->rot.w;
        out->unk1C = key->unk1C;
    }
}

/* a rotation in 32 bits: two bits for the largest component, ten for each of the others */
__inline void sub_59210(void *src, void *out)
{
    unsigned int packed;
    int largest;
    float *q = (float *)((char *)out + 12);
    int *order;
    float x, y, z;
    double root;
    copyWordAligned(&packed, src, 4);
    largest = packed & 3;
    order = dword_4D1998[largest];
    q[order[0]] = ((packed >> 2) & 0x3FF) * 0.0013880742f - 0.71f;
    q[order[1]] = ((packed >> 12) & 0x3FF) * 0.0013880742f - 0.71f;
    q[order[2]] = (packed >> 22) * 0.0013880742f - 0.71f;
    z = q[order[2]];
    y = q[order[1]];
    x = q[order[0]];
    root = (float)sqrt(1.0f - (x * x + y * y + z * z));
    q[largest] = (float)root;
}

#define TRACK_DATA(t, offset) ((t)->data ? (unsigned short *)((char *)(t)->data + (offset)) : 0)

/* three parts of a rotation, 16 bits each for -1 to 1 */
static __inline void unpackRot(Quat *q, unsigned short *p)
{
    q->x = p[0] * (2.0f / 65535.0f) - 1.0f;
    q->y = p[1] * (2.0f / 65535.0f) - 1.0f;
    q->z = p[2] * (2.0f / 65535.0f) - 1.0f;
}

static __inline void unpackRot4(Quat *q, unsigned short *p)
{
    q->x = p[0] * (2.0f / 65535.0f) - 1.0f;
    q->y = p[1] * (2.0f / 65535.0f) - 1.0f;
    q->z = p[2] * (2.0f / 65535.0f) - 1.0f;
    q->w = p[3] * (2.0f / 65535.0f) - 1.0f;
}

/* a place, 16 bits each for -4 to 4 */
static __inline void unpackPos(Vec3 *v, unsigned short *p)
{
    v->x = p[0] * (8.0f / 65535.0f) - 4.0f;
    v->y = p[1] * (8.0f / 65535.0f) - 4.0f;
    v->z = p[2] * (8.0f / 65535.0f) - 4.0f;
}

void sub_58DF0(void *header, int part, int frame, AnimFrame *out, float scale);

/* place and rotation of a part in a frame. Kinds of track: 0 one key, 2 place fixed, 4 rotation fixed, 8 both change; flag 1 of the file: rotations in
   16 bits; flag 0x10: w is left out; 10 floats, 11 both packed, 12 place fixed, 13 rotation fixed */
void sub_59320(void *header, int part, int frame, AnimFrame *out, float scale)
{
    Track *t;
    int packed, noW;
    unsigned int flags = FIELD(unsigned int, header, 8);

    if (flags & 2) {
        sub_58DF0(header, part, frame, out, scale);
        return;
    }
    packed = flags & 1;
    noW = (flags >> 4) & 1;
    if (frame >= S32(header, 0x10))
        frame = S32(header, 0x10) - 1;
    t = &FIELD(Track *, header, 0x28)[part];
    switch (t->kind) {
    case 0:
        if (!packed) {
            if (noW)
                copyWordAligned(out, t->data, 24);
            else
                copyWordAligned(out, t->data, 28);
        } else {
            unsigned short *rot = TRACK_DATA(t, 12);
            copyWordAligned(out, t->data, 12);
            unpackRot(&out->rot, rot);
            if (!noW)
                out->rot.w = rot[3] * (2.0f / 65535.0f) - 1.0f;
        }
        break;
    case 2:
        copyWordAligned(out, t->data, 12);
        if (!packed) {
            /* the 12 bytes of the place are not skipped here */
            if (noW)
                copyWordAligned(&out->rot, TRACK_DATA(t, frame * 12), 12);
            else
                copyWordAligned(&out->rot, TRACK_DATA(t, frame * 12), 16);
        } else {
            unsigned short *rot = TRACK_DATA(t, frame * (4 - noW) * 2 + 12);
            unpackRot(&out->rot, rot);
            if (!noW)
                out->rot.w = rot[3] * (2.0f / 65535.0f) - 1.0f;
        }
        break;
    case 4:
        if (!frame) {
            if (!packed) {
                if (noW)
                    copyWordAligned(out, t->data, 24);
                else
                    copyWordAligned(out, t->data, 28);
            } else {
                unsigned short *rot = TRACK_DATA(t, 12);
                copyWordAligned(out, t->data, 12);
                unpackRot(&out->rot, rot);
                if (!noW)
                    out->rot.w = rot[3] * (2.0f / 65535.0f) - 1.0f;
            }
        } else {
            if (!packed) {
                int offset = (frame * 3 - noW) * 4 + 16;
                copyWordAligned(&out->rot, TRACK_DATA(t, 12), (4 - noW) * 4);
                copyWordAligned(out, TRACK_DATA(t, offset), 12);
            } else {
                unsigned short *rot = TRACK_DATA(t, 12);
                unpackRot(&out->rot, rot);
                if (!noW)
                    out->rot.w = rot[3] * (2.0f / 65535.0f) - 1.0f;
                copyWordAligned(out, TRACK_DATA(t, (frame * 6 - noW) * 2 + 8), 12);
            }
        }
        break;
    case 8:
        if (!packed) {
            copyWordAligned(out, TRACK_DATA(t, frame * (7 - noW) * 4), (7 - noW) * 4);
        } else {
            int offset = frame * (10 - noW) * 2;
            unsigned short *rot;
            copyWordAligned(out, TRACK_DATA(t, offset), 12);
            rot = TRACK_DATA(t, offset + 12);
            unpackRot(&out->rot, rot);
            if (!noW)
                out->rot.w = rot[3] * (2.0f / 65535.0f) - 1.0f;
        }
        break;
    case 10: {
        int at = frame * 8;

        out->pos.x = ((float *)t->data)[at];
        out->pos.y = ((float *)t->data)[at + 1];
        out->pos.z = ((float *)t->data)[at + 2];
        out->rot.x = ((float *)t->data)[at + 3];
        out->rot.y = ((float *)t->data)[at + 4];
        out->rot.z = ((float *)t->data)[at + 5];
        out->rot.w = ((float *)t->data)[at + 6];
        break;
    }
    case 11: {
        unsigned short *key = TRACK_DATA(t, frame * 10);
        unpackPos(&out->pos, key);
        sub_59210(key + 3, out);
        noW = 0;                /* unpacked with the rest, so not worked out again */
        break;
    }
    case 12: {
        unsigned short *rot = TRACK_DATA(t, frame * 4 + 6);
        unpackPos(&out->pos, t->data);
        sub_59210(rot, out);
        noW = 0;
        break;
    }
    case 13: {
        unsigned short *pos = TRACK_DATA(t, frame * 6 + 4);
        unsigned short *rot = t->data;
        unpackPos(&out->pos, pos);
        sub_59210(rot, out);
        noW = 0;
        break;
    }
    }
    if (noW) {
        float w = 1.0f - (out->rot.x * out->rot.x + out->rot.y * out->rot.y + out->rot.z * out->rot.z);
        out->rot.w = w > 0.00001f ? (float)sqrt(w) : 0.0f;
    }
    out->pos.x *= scale;
    out->pos.y *= scale;
    out->pos.z *= scale;
}

/* put a matrix on the stack: 1 as a new entry, 2 relative to the top */
void sub_59C00(void *m, int flags)
{
    if (flags & 2) {
        if (flags & 1) {
            matMul(&unk_6D6188[dword_6D77F0 + 1], m, &unk_6D6188[dword_6D77F0]);
            dword_6D77F0++;
            dword_6D77F4 = 0;
        } else {
            matMul(&unk_6D6188[dword_6D77F0 + 1], m, &unk_6D6188[dword_6D77F0]);
            dword_6D77F4 = 1;
        }
    } else {
        if (flags & 1) {
            sub_1531D0(&unk_6D6188[dword_6D77F0 + 1], m);
            dword_6D77F0++;
            dword_6D77F4 = 0;
        } else {
            sub_1531D0(&unk_6D6188[dword_6D77F0], m);
        }
    }
}

int sub_59E00(Prop *model, unsigned __int64 flags)
{
    if (modelMainAnimHasFlags(model, flags))
        return 1;
    if (modelBlendAnimHasFlags(model, flags))
        return 1;
    return 0;
}

int sub_59F90(Prop *model, unsigned __int64 flags)
{
    ObjInst *state = model->obj;
    return (state->blend > 0.0f && modelBlendAnimHasFlags(model, flags))
        || (state->blend == 0.0f && modelMainAnimHasFlags(model, flags));
}

/* speed of the animations; slower while time is */
void sub_5A070(ObjInst *obj, float speed)
{
    if ((g_gameFlags & 0x800) && !(dword_7DE45C & 0x2000000) && sub_C6140() && sub_C6140()->unk218 != 27)
        speed = dword_7DE4A4 * speed;
    if (obj->prop && obj->prop->kind == 8 && speed < 0.0f)
        speed = 0.0f;
    obj->slot[0].unk34 = speed;
    obj->slot[1].unk34 = speed;
}

float sub_5A220(Prop *model)
{
    ObjInst *state = model->obj;
    AnimHeader *header = g_animHeaders[state->slot[0].index];
    if (header->keyAngles)
        return sub_58690(header, state->slot[0].frame);
    return 0.0f;
}

void sub_5A2F0(Prop *model, float frame)
{
    animSlotSetFrame(modelGetAnimSlot(model), frame);
}

static __inline Prop *propFromId(unsigned int *id)
{
    Prop *prop;
    if (*id) {
        prop = &g_props[*id >> 22];
        if (prop->id == *id)
            return prop;
        *id = 0;
    }
    return 0;
}

/* a record of points of a prop that is gone, has no model or is not visible(?) */
static __forceinline PartPoints *partPointsTake(void)
{
    int i = 10;
    do {
        PartPoints *p = &unk_6D6E20[--i];
        Prop *prop = propFromId(&p->prop);
        if (!prop || !prop->obj)
            return &unk_6D6E20[i];
        if (!(prop->flags & 1) || prop->id != p->prop) {
            prop->obj->partPoints = 0;
            return &unk_6D6E20[i];
        }
    } while (i != 0);
    return 0;
}

/* gives a model a record of points, one from the pool or one that another prop no longer needs */
void sub_5A5B0(ObjInst *obj, int count)
{
    PartPoints *points;

    if (obj->partPoints && obj->prop->id == obj->partPoints->prop)
        return;
    points = poolAlloc(&unk_6D77D0);
    obj->partPoints = 0;
    if (!points) {
        points = partPointsTake();
        if (!points)
            return;
    }
    obj->partPoints = points;
    memset(points, 0, sizeof(PartPoints));
    obj->partPoints->count = count < 20 ? count : 20;
    obj->partPoints->prop = obj->prop->id;
}

/* start or stop(?) a movement of the arms; slower while time is */
void sub_5C1C0(ObjInst *obj, int which, float seconds)
{
    if ((g_gameFlags & 0x800) && !(dword_7DE45C & 0x2000000) && sub_C6140() && sub_C6140()->unk218 != 27) {
        if (seconds > 0.0f) {
            obj->unk1B4 = seconds;
            seconds = seconds / (dword_7DE4A4 * seconds) * seconds;
        }
    }
    if (obj->skeleton->type == 0 || obj->skeleton->type == 1 || obj->skeleton->type == 21 || obj->skeleton->type == 124) {
        sub_58A40(obj, which, seconds, -1);
    } else if (which == 2) {
        if (!(obj->unk0D0 & 6)) {
            obj->unk0D0 = 4;
            obj->unk0C8 = seconds;
        }
    } else if (which == 1) {
        if (!(obj->unk0D0 & 9)) {
            obj->unk0D0 = 8;
            obj->unk0C8 = seconds;
        }
    }
}

/* time slows down or gets back: speed and blending of everything that is animated */
void sub_5FED0(int slow)
{
    Prop *prop;
    for (prop = dword_7B4CB8 = dword_7B4CC0; prop; prop = dword_7B4CB8 = dword_7B4CB8->next) {
        if (prop->kind == 8 || ((prop->handler[2] == (PropHandler)sub_5CEF0 || prop->handler[2] == (PropHandler)sub_5FEB0) && prop->kind != 0x2000000 && prop->kind != 16)) {
            if (slow) {
                prop->obj->unk1A8 = prop->obj->slot[0].unk34;
                prop->obj->unk1AC = prop->obj->slot[1].unk34;
                prop->obj->slot[0].unk34 = dword_7DE4A4 * prop->obj->slot[0].unk34;
                prop->obj->slot[1].unk34 *= dword_7DE4A4;
                prop->obj->unk0B0 /= dword_7DE4A4;
                prop->obj->unk0B4 = prop->obj->unk0B0 * prop->obj->unk0AC;
            } else {
                prop->obj->slot[0].unk34 = prop->obj->unk1A8;
                prop->obj->slot[1].unk34 = prop->obj->unk1AC;
            }
        }
    }
}

/* the tables of the animations; load: with the files of the list */
void sub_5C420(int load)
{
    int loaded = 0;
    int i;

    if (dword_79094C != 103) {
        g_animHeaders = dword_7E2AA0 + 1;
        dword_7E2AA0[0] = 0;
        if ((g_gameFlags & 0x20000000) || ((sub_64CE0() || sub_1CEBA0()) && !dword_6D781C)) {
            memset(g_animIndex, 0xFF, 6150);
            memset(dword_7E2AA0, 0, 0xEB4);
            dword_6D77F8 = 0;
            memset(g_animFlags, 0, 0x1D60);
            dword_6D7800 = memAlloc(5120, 1);
            dword_6D6E14 = 0;
            dword_6D77E4 = 0;
            for (i = 0; i < 35; i++)
                g_animIndex[i] = i;
            dword_6D77F8 = 35;
        }
        if ((sub_64CE0() || sub_1CEBA0()) && !dword_6D781C) {
            loadStageSet(3);
            loaded = 1;
            sub_1C8540();
        }
        if (load) {
            if (byte_7DE49B != -1)
                sub_6F8F0();
            sub_63730();
        }
        if (!dword_6D781C && dword_79094C != 106) {
            if (!loaded)
                loaded = 1;
            sub_1C8520();
        }
        if ((sub_64CE0() || sub_1CEBA0()) && !dword_6D781C) {
            sub_1CA2F0();
            sub_350EC0();
            poolInit(&unk_6D77D0, sizeof(PartPoints), unk_6D6E20, 10);
            dword_6D781C = 1;
        }
        if (loaded) {
            dword_6D77FC = dword_6D77F8;
            dword_6D77E4 = dword_6D6E14;
        }
    }
}

/* poses a character: with two animations when sub_1B9D90 says so, the second for parts 8-19 from the Player */
void sub_5FCF0(void *work)
{
    int parts = S32(work, 0x0C) | S32(work, 0x10);
    ObjInst *obj = FIELD(ObjInst *, work, 4);
    Player *player = &g_players[S32(work, 0x8C)];

    if (!sub_1B9D90(player)) {
        sub_5C5B0((Prop *)work, &FIELD(ObjInst *, work, 4)->slot[0], &FIELD(ObjInst *, work, 4)->slot[1], &FIELD(ObjInst *, work, 4)->blending, 0, 19);
    } else {
        sub_5C5B0((Prop *)work, &FIELD(ObjInst *, work, 4)->slot[0], &FIELD(ObjInst *, work, 4)->slot[1], &FIELD(ObjInst *, work, 4)->blending, 0, 7);
        sub_5C5B0((Prop *)work, (AnimSlot *)((char *)player + 0xEA4), (AnimSlot *)((char *)player + 0xEFC), (ObjBlend *)((char *)player + 0xE88), 8, 19);
    }
    if (parts & 0xFFFF) {
        sub_583E0(obj, 0, 1);
        sub_582A0(obj, (Mtx *)obj->mtx, 0, -1);
        sub_58340(obj, (Mtx *)obj->mtx, 0, -1);
    }
}

/* how far a time is between two keys, 0-1 */
static __inline float keyFraction(AnimHeader *header, float time, int from, int to)
{
    float t;
    if (from != to) {
        float start = header->keyFrames[from] * (1.0f / dword_4D1994);
        float end = header->keyFrames[to] * (1.0f / dword_4D1994);
        t = (time - start) / (end - start);
    } else
        t = 0.0f;
    return t;
}

void sub_5ADC0(AnimSlot *slot, float, Prop *prop);
int  sub_1C8C20(Prop *prop, int anim);
void sub_1C8D70(Prop *prop, int anim, float, float);
void sub_1C91C0(ObjInst *obj, int);
void sub_60670(void *scene, int actor, AnimSlot *slot, float scale);

/* drop the animations that belong to a level (flag 46); whatever plays one gets the first animation or goes */
void sub_5C2F0(void)
{
    Prop *prop;
    int i;
    for (prop = dword_7B4CB8 = dword_7B4CC0; prop; prop = dword_7B4CB8 = dword_7B4CB8->next) {
        AnimSlot *slot = &prop->obj->slot[0];
        if (slot->anim) {
            if ((g_animHeaders[prop->obj->slot[0].index] && (g_animFlags[prop->obj->slot[0].index] & 0x400000000000)) ||
                (g_animHeaders[prop->obj->slot[1].index] && (g_animFlags[prop->obj->slot[1].index] & 0x400000000000))) {
                if (prop->kind != 8)
                    propFree(prop);
                else if (!sub_15C310(prop, 1003, (int)slot, 0))
                    sub_5BC20(prop, 37, 0.0f, 1.0f, 1.0f);
            }
        }
    }
    for (i = 0; i < 3070; i++)
        if (g_animIndex[i] >= 0 && g_animHeaders[g_animIndex[i]] && (g_animFlags[g_animIndex[i]] & 0x400000000000)) {
            g_animHeaders[g_animIndex[i]] = 0;
            g_animIndex[i] = -1;
        }
    dword_6D77F8 = dword_6D77FC;
    dword_6D6E14 = dword_6D77E4;
}

/* a model with one part that moves: its place goes to the prop, the turn to every matrix */
void sub_5F040(ObjInst *obj)
{
    Prop *prop = obj->prop;
    AnimSlot *slot = &obj->slot[0];
    AnimHeader *header;
    int from, to, i;
    float t;
    AnimFrame a, b;
    Quat qa, qb, q;

    prop->heading = prop->unk0C4;
    sub_5ADC0(slot, 1.0f, 0);
    header = g_animHeaders[slot->index];
    sub_584A0(header, slot->frame, &from, &to);
    t = keyFraction(header, slot->frame, from, to);
    sub_59320(header, 0, from, &a, 1.0f);
    sub_59320(header, 0, to, &b, 1.0f);
    qa.x = a.rot.x;
    qa.y = a.rot.y;
    qa.z = a.rot.z;
    qa.w = a.rot.w;
    qb.x = b.rot.x;
    qb.y = b.rot.y;
    qb.z = b.rot.z;
    qb.w = b.rot.w;
    sub_150960(&qa.x, &qb.x, t, &q.x);
    quatToMatrix(obj->mtx, &q.x);
    for (i = 0; i < obj->model->numMatrices; i++)
        sub_1531D0(&obj->mtx[i * 16], obj->mtx);
    prop->pos.x = (b.pos.x - a.pos.x) * t + a.pos.x;
    prop->pos.y = (b.pos.y - a.pos.y) * t + a.pos.y;
    prop->pos.z = (b.pos.z - a.pos.z) * t + a.pos.z;
    obj->mtx[12] = 0.0f;
    obj->mtx[13] = 0.0f;
    obj->mtx[14] = 0.0f;
}

/* the matrix of the first part of an animation, which goes on */
void sub_5F260(AnimSlot *slot, float *mtx)
{
    AnimHeader *header;
    int from, to;
    float t;
    AnimFrame a, b;
    Quat qa, qb, q;

    sub_5ADC0(slot, 1.0f, 0);
    header = g_animHeaders[slot->index];
    sub_584A0(header, slot->frame, &from, &to);
    t = keyFraction(header, slot->frame, from, to);
    sub_59320(header, 0, from, &a, 1.0f);
    sub_59320(header, 0, to, &b, 1.0f);
    qa.x = a.rot.x;
    qa.y = a.rot.y;
    qa.z = a.rot.z;
    qa.w = a.rot.w;
    qb.x = b.rot.x;
    qb.y = b.rot.y;
    qb.z = b.rot.z;
    qb.w = b.rot.w;
    sub_150960(&qa.x, &qb.x, t, &q.x);
    quatToMatrix(mtx, &q.x);
    mtx[12] = (b.pos.x - a.pos.x) * t + a.pos.x;
    mtx[13] = (b.pos.y - a.pos.y) * t + a.pos.y;
    mtx[14] = (b.pos.z - a.pos.z) * t + a.pos.z;
}

/* pose a model for an actor of a cut-scene */
void sub_5AAA0(void *scene, int actor, ObjInst *obj, float scale)
{
    AnimSlot *slot = &obj->slot[0];
    AnimHeader *header = g_animHeaders[slot->index];
    __int64 flags = g_animFlags[slot->index];
    int from, to;
    float t;
    AnimFrame a, b;
    Quat qa, qb, q;

    sub_60670(scene, actor, slot, scale);
    if (obj->mtx) {
        sub_584A0(g_animHeaders[slot->index], slot->frame, &from, &to);
        if (from != to) {
            float start = header->keyFrames[from] * (1.0f / dword_4D1994);
            float end = header->keyFrames[to] * (1.0f / dword_4D1994);
            t = (slot->frame - start) / (end - start);
        } else {
            t = 0.0f;
        }
        if ((g_gameFlags & 0x20000000) && sub_60920(scene))
            t = t < 0.5f ? 0.0f : 1.0f;
        sub_59320(header, 0, from, &a, scale);
        sub_59320(header, 0, to, &b, scale);
        qa.x = a.rot.x;
        qa.y = a.rot.y;
        qa.z = a.rot.z;
        qa.w = a.rot.w;
        qb.x = b.rot.x;
        qb.y = b.rot.y;
        qb.z = b.rot.z;
        qb.w = b.rot.w;
        sub_150960(&qa.x, &qb.x, t, &q.x);
        quatToMatrix(obj->mtx, &q.x);
        obj->mtx[12] = (b.pos.x - a.pos.x) * t + a.pos.x;
        obj->mtx[13] = (b.pos.y - a.pos.y) * t + a.pos.y;
        obj->mtx[14] = (b.pos.z - a.pos.z) * t + a.pos.z;
        sub_582A0(obj, (Mtx *)obj->mtx, 0, -1);
        if (flags & 0x180000000082) {
            obj->slot[0].moved.x = obj->slot[0].pos.x - obj->slot[0].prevPos.x;
            obj->slot[0].moved.y = obj->slot[0].pos.y - obj->slot[0].prevPos.y;
            obj->slot[0].moved.z = obj->slot[0].pos.z - obj->slot[0].prevPos.z;
            obj->slot[0].prevPos.x = obj->slot[0].pos.x;
            obj->slot[0].prevPos.y = obj->slot[0].pos.y;
            obj->slot[0].prevPos.z = obj->slot[0].pos.z;
        } else {
            obj->slot[0].moved.x = 0.0f;
            obj->slot[0].moved.y = 0.0f;
            obj->slot[0].moved.z = 0.0f;
        }
        obj->prop->flags |= 8;
    }
}

/* size of a character or a unit, sub_5A180 */
static __forceinline float propSize(Prop *prop)
{
    if (prop) {
        if (prop->kind == 8)
            return prop->chr->size;
        if (prop->kind == 0x1000)
            return F32(prop->data, 0x40);
    }
    return 1.0f;
}

/* start an animation; 0 when it is not there or not allowed */
int sub_5F460(Prop *prop, int anim, float blend, float speed)
{
    int index = g_animIndex[anim];
    if (byte_7DE455 != 10 && !byte_7DE457 && sub_64CE0() && (!g_animHeaders[index] || !(g_animFlags[g_animIndex[anim]] & 0x20)))
        speed *= 0.8f;
    if (g_animHeaders[index] && anim >= 37 && anim < 3070 && index >= 0 && sub_1C8C20(prop, anim)) {
        sub_1C8D70(prop, anim, blend, speed);
        sub_5BC20(prop, anim, blend, speed, propSize(prop));
        return 1;
    }
    return 0;
}

/* fade the pose of the arms(?) in (2) or out (1) over a time. State at 0xD0: 1 out, 2 in, 4 coming, 8 going */
void sub_58A40(ObjInst *obj, int which, float seconds, int d)
{
    Prop *prop;
    if (absf(seconds) < 1.1920929e-7f) {
        obj->unk0CC = 0.0f;
        obj->unk0D0 = which == 2 ? 2 : 1;
        return;
    }
    if (which == 2) {
        if (!(obj->unk0D0 & 6)) {
            int old = obj->unk0D0;
            obj->unk0D0 = 4;
            if (old & 8) {
                float t = 1.0f - obj->unk0CC / obj->unk0C8;
                obj->unk0C8 = seconds;
                obj->unk0CC = t * seconds;
            } else {
                obj->unk0C8 = seconds;
                obj->unk0CC = 0.0f;
                prop = obj->prop;
                if (prop->kind == 8) {
                    Chr *chr = prop->chr;
                    chr->unkB94 = -999.0f;
                    chr->unkB9C = 1;
                }
                obj->unk0C4 = -999.0f;
                obj->unk0C0 = -999.0f;
            }
        } else if ((obj->unk0D0 & 4) && !(absf(seconds - obj->unk0C8) < 0.00001f)) {
            float t = obj->unk0CC / obj->unk0C8;
            obj->unk0C8 = seconds;
            obj->unk0CC = t * seconds;
        }
        if (obj->prop->kind == 8)
            sub_1C91C0(obj, d);
    } else if (which == 1) {
        if (!(obj->unk0D0 & 9)) {
            int old = obj->unk0D0;
            obj->unk0D0 = 8;
            if (old & 4) {
                float t = 1.0f - obj->unk0CC / obj->unk0C8;
                obj->unk0C8 = seconds;
                obj->unk0CC = t * seconds;
            } else {
                obj->unk0C8 = seconds;
                obj->unk0CC = 0.0f;
            }
        } else if ((obj->unk0D0 & 8) && !(absf(seconds - obj->unk0C8) < 0.00001f)) {
            float t = obj->unk0CC / obj->unk0C8;
            obj->unk0C8 = seconds;
            obj->unk0CC = t * seconds;
        }
    }
}

static __inline int isBlending(Prop *prop)
{
    return prop->obj->blend > 0.0f;
}

/* the animation in the slot that `blending` stands for: 1 while two are mixed */
static __inline int animOf(Prop *prop, int blending)
{
    ObjInst *obj = prop->obj;

    return blending ? obj->slot[1].anim : obj->slot[0].anim;
}

/* what an animation adds to the place and the heading of a prop when it takes over from the one before; before: flags of the one before */
void sub_58760(Prop *prop, __int64 before, float angle)
{
    int blending = isBlending(prop);
    ObjInst *obj = prop->obj;
    int anim = animOf(prop, blending);
    __int64 now = g_animFlags[g_animIndex[anim]];
    if ((before & 0x2000000000000) && !(now & 0x2000000000000)) {
        float ground = sub_C3E60(&prop->pos, 1.0f, 0.0f, 0, 0, 0);
        AnimSlot *old = &obj->slot[1];
        if (ground > -3.4028235e38f) {
            if (blending) {
                old->unk3C.x = 0.0f;
                old->unk3C.y = ground - prop->pos.y;
                old->unk3C.z = 0.0f;
                old->flags |= 0x400;
                obj->slot[0].unk3C.x = 0.0f;
                obj->slot[0].unk3C.y = prop->pos.y - ground;
                obj->slot[0].unk3C.z = 0.0f;
                obj->slot[0].flags |= 0x100;
            } else {
                obj->slot[0].unk3C.x = 0.0f;
                obj->slot[0].unk3C.y = ground - prop->pos.y;
                obj->slot[0].unk3C.z = 0.0f;
                obj->slot[0].flags |= 0x400;
            }
        }
        if (angle >= 0.0f) {
            if (blending) {
                obj->slot[0].unk48 = 360.0f - angle;
                obj->slot[0].flags |= 0x200;
                old->unk48 = angle;
                old->flags |= 0x800;
            } else {
                obj->slot[0].unk48 = angle;
                obj->slot[0].flags |= 0x800;
            }
        }
    } else if (!(before & 0x2000000000000) && (now & 0x2000000000000)) {
        if (blending) {
            obj->slot[0].unk3C.x = prop->pos.x - obj->slot[1].pos.x;
            obj->slot[0].unk3C.y = prop->pos.y - obj->slot[1].pos.y;
            obj->slot[0].unk3C.z = prop->pos.z - obj->slot[1].pos.z;
            obj->slot[0].flags |= 0x100;
            obj->slot[0].unk48 = 360.0f - prop->heading;
            obj->slot[0].flags |= 0x200;
        }
    } else if ((before & 0x8000000000) && angle >= 0.0f) {
        if (blending) {
            obj->slot[0].unk48 = 360.0f - angle;
            obj->slot[0].flags |= 0x200;
            obj->slot[1].unk48 = angle;
            obj->slot[1].flags |= 0x800;
        } else {
            obj->slot[0].unk48 = angle;
            obj->slot[0].flags |= 0x800;
        }
    }
}

int dword_6D77EC;
static int dword_6D7810;
extern char *dword_7DE560[60];

/* the line of a text that starts with a word */
char *sub_57B80(char *text, char *word, int size)
{
    int length, i, k;
    if (!text || !word || !*word)
        return 0;
    length = strlen(word);
    for (i = 0; i < size; i++) {
        if ((i == 0 || text[i - 1] == '\n') && text[i] == *word) {
            for (k = 1; k < length && i + k < size; k++)
                if (text[i + k] != word[k])
                    break;
            if (k == length)
                return &text[i];
        }
    }
    return 0;
}

/* the events of an animation, from a text file with one entry for each animation: name, number of events, then a frame and flags in each line */
void sub_57DB0(char *name, int anim, int keep)
{
    AnimEvents *events = 0;
    char *base = name;
    char *list = sub_613C0(name);
    char *text;
    int size, count, i;
    AnimHeader *header;

    base += strlen(base);
    while (*base != '/')
        base--;
    text = pakGetFile(list, 0);
    size = pakFileSize(list);
    dword_7E1BE0[g_animIndex[anim]] = 0;
    header = g_animHeaders[g_animIndex[anim]];
    if (text) {
        text = sub_57B80(text, base + 1, size);
        if (text) {
            while (*text != '\n')
                text++;
            text++;
            count = atoi(text);
            if (count > 0) {
                if (keep) {
                    events = memAlloc((count * 4 + 8 + 15) & ~15, 0);
                } else {
                    int bytes = (count * 4 + 8 + 3) & ~3;
                    if (dword_6D6E14 + bytes > 5120) {
                        count = 0;
                    } else {
                        events = (AnimEvents *)((char *)dword_6D7800 + dword_6D6E14);
                        dword_6D6E14 += bytes;
                    }
                }
            }
            events->count = count;
            S16(events, 4) = header->numKeys;
            for (i = 0; i < count; i++) {
                while (*text != '\n')
                    text++;
                text++;
                events->event[i].frame = atoi(text);
                while (*text != ' ' && *text != '\t')
                    text++;
                while (*text == ' ' || *text == '\t')
                    text++;
                events->event[i].flags = atoi(text);
            }
            dword_7E1BE0[g_animIndex[anim]] = events;
        }
    }
}

/* takes in a loaded animation: its number gets an index, the offsets become pointers */
/* NONMATCHING: 20 of 233 instructions: the new index has a register of its own (ecx) in the original, ours leaves it in eax, and the registers behind it follow.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (instruction limit, none of the code executed); on made-up records 400 runs the same, 99% executed (evidence, not a verdict).
   Cases 8 and 9 are written apart: only then packed has the original's register */
void sub_57F30(char *name, int anim, int keep)
{
    char *data = pakGetFile(name, 0);
    AnimHeader *header;
    unsigned int *flags;
    int index, packed, noW, i;

    if (!strncmp(data, "ANR1", 4) || !strncmp(data, "ANRS", 4)) {
        if (dword_6D77EC) {
            if (!dword_6D780C)
                dword_6D780C = (int)data;
            dword_7DE560[dword_6D7810] = (char *)data;
            if (dword_6D7810 < 60)
                dword_6D7810++;
        }
        if (!S32(data, 4))
            return;
        data += S32(data, 4);
    }
    header = (AnimHeader *)data;
    if (g_animIndex[anim] != -1) {
        index = g_animIndex[anim];
    } else {
        g_animIndex[anim] = dword_6D77F8;
        index = dword_6D77F8;
    }
    g_animFlags[index] = 0;
    g_animHeaders[index] = (AnimHeader *)data;
    flags = (unsigned int *)(data + 8);
    if (*flags & 4) {
        if (sub_64CE0())
            sub_57DB0(name, anim, keep);
        return;
    }
    g_animHeaders[index]->numFrames = (g_animHeaders[index]->unk0C - 1.0f) / dword_4D1994;
    packed = *flags & 1;
    noW = (*flags >> 4) & 1;

    data += 56;
    header->keyFrames = (int *)data;
    data += header->numKeys * 4;
    header->tracks = (Track *)data;
    data += header->numTracks * sizeof(Track);
    if (*flags & 8) {
        header->keyAngles = (float *)data;
        data += header->numKeys * 4;
    } else {
        header->keyAngles = 0;
    }
    if (header->numKeys == 1) {
        data += 8;
        if (dword_6D77EC) {
            if (dword_6D7810 > 0 && dword_6D7810 < 60)
                dword_6D7810--;
        }
    }
    for (i = 0; i < header->numTracks; i++) {
        Track *t = &header->tracks[i];
        t->data = data;
        switch (t->kind) {
        case 0:
            data += !packed ? (7 - noW) * 4 : (10 - noW) * 2;
            break;
        case 2:
            data += !packed ? (4 - noW) * t->numKeys * 4 + 12 : (4 - noW) * t->numKeys * 2 + 12;
            break;
        case 4:
            data += !packed ? (t->numKeys * 3 - noW) * 4 + 16 : (t->numKeys * 6 - noW) * 2 + 8;
            break;
        case 8:
            data += !packed ? (7 - noW) * t->numKeys * 4 : (10 - noW) * t->numKeys * 2;
            break;
        case 9:
            data += !packed ? (7 - noW) * t->numKeys * 4 : (10 - noW) * t->numKeys * 2;
            break;
        case 10:
            data += t->numKeys * 32;
            break;
        case 11:
            data += t->numKeys * 10;
            break;
        case 12:
            data += t->numKeys * 4 + 6;
            break;
        case 13:
            data += t->numKeys * 6 + 4;
            break;
        }
        t->keyFrames = header->keyFrames;
    }
    sub_57DB0(name, anim, keep);
    *flags |= 4;
    if (index == dword_6D77F8)
        dword_6D77F8++;
}

/* how far the first part moves in an animation */
void sub_59A40(Prop *prop, int anim, Vec3 *out)
{
    float scale;
    int index;
    AnimFrame a, b;
    if (prop && prop->kind == 8)
        scale = prop->chr->size;
    else
        scale = 1.0f;
    index = g_animIndex[anim];
    sub_59320(g_animHeaders[index], 0, 0, &a, scale);
    sub_59320(g_animHeaders[index], 0, g_animHeaders[index]->numKeys - 1, &b, scale);
    out->x = b.pos.x - a.pos.x;
    out->y = b.pos.y - a.pos.y;
    out->z = b.pos.z - a.pos.z;
}

/* one coordinate of the first part at both ends of the animation of the main slot, and its number of frames(?) */
void sub_59B00(Prop *prop, float *first, float *last, float *frames, int axis)
{
    float scale;
    AnimHeader *header;
    AnimFrame a, b;
    if (prop && prop->kind == 8)
        scale = prop->chr->size;
    else
        scale = 1.0f;
    header = g_animHeaders[prop->obj->slot[0].index];
    sub_59320(header, 0, 0, &a, scale);
    sub_59320(header, 0, header->numKeys - 1, &b, scale);
    switch (axis) {
    case 0:
        *first = a.pos.x;
        *last = b.pos.x;
        break;
    case 1:
        *first = a.pos.y;
        *last = b.pos.y;
        break;
    case 2:
        *first = a.pos.z;
        *last = b.pos.z;
        break;
    }
    *frames = header->unk0C;
}

/* puts a slot at the start of its animation */
static __inline void slotRewind(AnimSlot *slot)
{
    float frame = 0.0f;
    if (slot) {
        AnimHeader *header = g_animHeaders[slot->index];
        if (header && header->numFrames < 0.0f)
            frame = header->numFrames;
        slot->frame2 = frame;
        slot->frame = frame;
    }
}

/* starts an animation in a pair of slots that does not belong to an ObjInst */
void sub_5A360(int anim, float time, float speed, float scale, ObjBlend *blend, AnimSlot *slot, AnimSlot *slot2)
{
    int index = g_animIndex[anim];
    AnimFrame a;

    if (time == 0.0f) {
        blend->blend = time;
        blend->unk14 = 0.0f;
        slot->anim = anim;
        slot->index = index;
        slot->unk34 = speed;
        slotRewind(slot);
        slot->unk38 = 0.0f;
        slot->unk3C.x = 0.0f;
        slot->unk3C.y = 0.0f;
        slot->unk3C.z = 0.0f;
        slot->unk48 = 0.0f;
        slot->unk50 = 0;
        slot->flags &= 0xFFFFF01B;
        sub_59320(g_animHeaders[index], 0, 0, &a, scale);
        slot->pos.x = slot->prevPos.x = a.pos.x;
        slot->pos.y = a.pos.y;
        slot->pos.z = slot->prevPos.z = a.pos.z;
        slot->prevPos.y = slot->pos.y;
        slot2->anim = 0;
        slot2->index = g_animIndex[0];
    } else {
        if (slot2->anim && slot2->anim != anim) {
            if ((g_animFlags[index] & 1) && (g_animFlags[index] & 0x200))
                return;
            *slot = *slot2;
        }
        blend->blend = time;
        blend->unk14 = 0.0f;
        slot2->anim = anim;
        slot2->index = index;
        slot2->unk34 = speed;
        slotRewind(slot2);
        slot2->unk38 = 0.0f;
        slot2->unk3C.x = 0.0f;
        slot2->unk3C.y = 0.0f;
        slot2->unk3C.z = 0.0f;
        slot2->unk48 = 0.0f;
        slot2->unk50 = 0;
        slot2->flags &= 0xFFFFF01B;
        sub_59320(g_animHeaders[index], 0, 0, &a, scale);
        slot2->pos.x = slot2->prevPos.x = a.pos.x;
        slot2->pos.y = a.pos.y;
        slot2->pos.z = slot2->prevPos.z = a.pos.z;
    }
    slot->prevPos.x = slot->pos.x;
    slot->prevPos.y = slot->pos.y;
    slot->prevPos.z = slot->pos.z;
    slot2->prevPos.x = slot2->pos.x;
    slot2->prevPos.y = slot2->pos.y;
    slot2->prevPos.z = slot2->pos.z;
    slot->moved.x = 0.0f;
    slot->moved.y = 0.0f;
    slot->moved.z = 0.0f;
    slot2->moved.x = 0.0f;
    slot2->moved.y = 0.0f;
    slot2->moved.z = 0.0f;
}

/* where an animation takes a character: 0 when that is close to its path node; 1: it ends more than a step lower, 2: something is in the way */
int sub_5B720(Prop *prop, int anim, float part, Vec3 *out)
{
    AnimHeader *header = g_animHeaders[g_animIndex[anim]];
    Chr *chr = prop->chr;
    int result = 0;
    AnimFrame a, b;
    Mtx m;
    Vec3 move, to;
    float dx, dz;

    sub_59320(header, 0, 0, &a, chr->size);
    sub_59320(header, 0, (int)((header->numKeys - 1) * part), &b, chr->size);
    move.x = b.pos.x - a.pos.x;
    move.y = 0.0f;
    move.z = b.pos.z - a.pos.z;
    sub_153440(&m, prop->heading * 0.017453292f);
    matRotateVec(&m, &move);
    to.x = prop->pos.x;
    to.y = prop->pos.y;
    to.x += move.x;
    to.y += move.y;
    to.z = prop->pos.z;
    to.z += move.z;
    dx = g_pathNodes[chr->node].pos.x - to.x;
    dz = g_pathNodes[chr->node].pos.z - to.z;
    if (((pathNodeTypeValue(chr->node)) * (pathNodeTypeValue(chr->node))) > dz * dz + dx * dx) {
        if (out) {
            out->x = to.x;
            out->y = to.y;
            out->z = to.z;
        }
        return 0;
    }
    if (sub_C5A50(chr - g_chrs, &prop->pos, &to, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0, 0) & 2)
        result = 2;
    if (prop->pos.y - to.y > (chr->index < g_numPlayers ? 1.01f : 0.85f))
        result |= 1;
    if (out) {
        out->x = to.x;
        out->y = to.y;
        out->z = to.z;
    }
    return result;
}

/* files of a list of animations in a folder */
void sub_5B980(char *folder, const AnimEntry *list, int count)
{
    char path[128];
    int i;
    for (i = 0; i < count; i++) {
        sprintf(path, "%s%s%s", folder, list[i].name, ".raw");
        sub_57F30(path, list[i].anim, 0);
        g_animFlags[g_animIndex[list[i].anim]] = list[i].flags;
    }
}

static __inline AnimSlot *animSlotOf(ObjInst *obj)
{
    AnimSlot *slot = &obj->slot[0];
    if (obj->blend != 0.0f)
        slot = &obj->slot[1];
    return slot;
}

/* a correction of the speed, at most `limit`, with which an animation of steps ends at a distance */
void sub_5BA40(Prop *prop, float start, int steps, float scale, float distance, float limit)
{
    AnimSlot *slot;
    AnimFrame a, b;
    float length;

    if (distance <= 0.0f)
        return;
    limit = absf(limit);
    slot = animSlotOf(prop->obj);
    sub_59320(g_animHeaders[slot->index], 0, 0, &a, scale);
    sub_59320(g_animHeaders[slot->index], 0, g_animHeaders[slot->index]->numKeys - 1, &b, scale);
    length = (b.pos.z - a.pos.z) / steps;
    if (length <= 0.0f)
        return;
    if (g_animFlags[slot->index] & 1) {
        float step = g_animHeaders[slot->index]->numFrames / steps;
        float t = slot->frame - start;
        float rest, n, speed;
        while (t < 0.0f)
            t += step;
        while (t > step)
            t -= step;
        rest = 1.0f - t / step;
        n = (distance - rest * length) / length;
        if (n < 0.0f)
            n = 0.0f;
        if (n - (int)n >= 0.5f)
            n = (int)n + 1 + rest;
        else
            n = (int)n + rest;
        speed = (distance - n * length) * slot->unk34 / (dword_4E8CEC * n * step);
        if (absf(speed) > limit) {
            if (speed > 0.0f)
                speed = limit;
            else
                speed = 0.0f - limit;
        }
        slot->unk4C = speed;
        slot->flags |= 0x20;
    }
}

void sub_58760(Prop *prop, __int64 before, float angle);

/* start an animation, at once or blended in over a time; one with the flags 1 and 0x200 is not started while another is being blended in */
void sub_5BC20(Prop *prop, int anim, float time, float speed, float scale)
{
    short index = g_animIndex[anim];
    __int64 flags = g_animFlags[index], before;
    float size, angle;
    AnimSlot *slot;
    AnimHeader *header;
    AnimFrame a;
    float x, y, z;

    size = flags & 0x20000000000 ? 1.0f : scale;
    slot = modelGetAnimSlot(prop);
    before = g_animFlags[g_animIndex[slot->anim]];
    header = g_animHeaders[slot->index];
    angle = -1.0f;
    if (header)
        angle = sub_58690(header, slot->frame);
    if ((g_gameFlags & 0x800) && !(dword_7DE45C & 0x2000000) && sub_C6140() && sub_C6140()->unk218 != 27
        && prop->kind != 0x2000000 && prop->kind != 16) {
        if (time == 0.0f)
            prop->obj->unk1A8 = speed;
        else
            prop->obj->unk1AC = speed;
        speed = dword_7DE4A4 * speed;
        time = time / dword_7DE4A4;
    }
    if (time == 0.0f) {
        prop->obj->blend = time;
        prop->obj->unk1A0 = 0.0f;
        prop->obj->slot[0].anim = anim;
        prop->obj->slot[0].index = index;
        prop->obj->slot[0].unk34 = speed;
        slotRewind(&prop->obj->slot[0]);
        prop->obj->slot[0].unk38 = 0.0f;
        prop->obj->slot[0].unk3C.x = 0.0f;
        prop->obj->slot[0].unk3C.y = 0.0f;
        prop->obj->slot[0].unk3C.z = 0.0f;
        prop->obj->slot[0].unk48 = 0.0f;
        prop->obj->slot[0].unk50 = 0;
        prop->obj->slot[0].flags &= 0xFFFFF01B;
        sub_59320(g_animHeaders[index], 0, 0, &a, size);
        y = a.pos.y;
        if (g_animFlags[index] & 0x20000) {
            prop->obj->slot[0].moved.y = y - prop->obj->slot[0].prevPos.y;
            prop->obj->slot[0].pos.y = y;
        }
        x = a.pos.x;
        prop->obj->slot[0].pos.x = prop->obj->slot[0].prevPos.x = x;
        z = a.pos.z;
        prop->obj->slot[0].pos.y = y;
        prop->obj->slot[0].pos.z = prop->obj->slot[0].prevPos.z = z;
        prop->obj->slot[0].prevPos.y = prop->obj->slot[0].pos.y;
        prop->obj->slot[1].anim = 0;
    } else {
        if (prop->obj->slot[1].anim && prop->obj->slot[1].anim != anim) {
            if ((g_animFlags[index] & 1) && (g_animFlags[index] & 0x200))
                return;
            prop->obj->slot[0] = prop->obj->slot[1];
        }
        prop->obj->blend = time;
        prop->obj->unk1A0 = 0.0f;
        prop->obj->slot[1].anim = anim;
        prop->obj->slot[1].index = index;
        prop->obj->slot[1].unk34 = speed;
        slotRewind(&prop->obj->slot[1]);
        prop->obj->slot[1].unk38 = 0.0f;
        prop->obj->slot[1].unk3C.x = 0.0f;
        prop->obj->slot[1].unk3C.y = 0.0f;
        prop->obj->slot[1].unk3C.z = 0.0f;
        prop->obj->slot[1].unk48 = 0.0f;
        prop->obj->slot[1].unk50 = 0;
        prop->obj->slot[1].flags &= 0xFFFFF01B;
        sub_59320(g_animHeaders[index], 0, 0, &a, size);
        y = a.pos.y;
        if (g_animFlags[index] & 0x20000) {
            prop->obj->slot[0].moved.y = y - prop->obj->slot[0].prevPos.y;
            prop->obj->slot[0].pos.y = y;
        }
        x = a.pos.x;
        prop->obj->slot[1].pos.x = prop->obj->slot[1].prevPos.x = x;
        z = a.pos.z;
        prop->obj->slot[1].pos.y = y;
        prop->obj->slot[1].pos.z = prop->obj->slot[1].prevPos.z = z;
    }
    prop->pos.y -= prop->obj->slot[0].moved.y;
    prop->obj->slot[0].prevPos.x = prop->obj->slot[0].pos.x;
    prop->obj->slot[0].prevPos.y = prop->obj->slot[0].pos.y;
    prop->obj->slot[0].prevPos.z = prop->obj->slot[0].pos.z;
    prop->obj->slot[1].prevPos.x = prop->obj->slot[1].pos.x;
    prop->obj->slot[1].prevPos.y = prop->obj->slot[1].pos.y;
    prop->obj->slot[1].prevPos.z = prop->obj->slot[1].pos.z;
    prop->obj->slot[0].moved.x = 0.0f;
    prop->obj->slot[0].moved.y = 0.0f;
    prop->obj->slot[0].moved.z = 0.0f;
    prop->obj->slot[1].moved.x = 0.0f;
    prop->obj->slot[1].moved.y = 0.0f;
    prop->obj->slot[1].moved.z = 0.0f;
    sub_58760(prop, before, angle);
    if (prop->kind == 8) {
        if (flags & 0x100000000000000)
            sub_DB5E0(prop, anim);
        else
            sub_DB590(prop);
    }
}

/* the same for a character that is put somewhere else; sub_57200 becomes its handler 11 */
void sub_5EFD0(Prop *prop, int anim, float time, float speed)
{
    Chr *chr = prop->chr;
    sub_5BC20(prop, anim, time, speed, 1.0f);
    sub_A5CE0(prop, 11, sub_57200);
    prop->unk0C4 = 0.0f;
    prop->pos.x = 0.0f;
    prop->pos.y = 0.0f;
    prop->pos.z = 0.0f;
    prop->room |= 0xFFFF;
    chr->unkB3C = 0.0f;
}

/* the point a character aims at; when the arms(?) come back the direction follows it with a delay */
static void sub_57880(Vec3 *out, Prop *prop)
{
    Chr *chr = prop->chr;
    if (chr->unkB9C) {
        float dx = chr->unkB88.x - prop->pos.x;
        float dz = chr->unkB88.z - prop->pos.z;
        float t = ((60.0f / dword_4E8CEC) * dword_4E794C) * 0.1f;
        float dist = (float)sqrt(dz * dz + dx * dx);
        float angle = (float)atan2(dx, dz) * 57.295776f;
        float turn;
        if (angle < 0.0f)
            angle += 360.0f;
        if (chr->unkB94 == -999.0f)
            chr->unkB98 = chr->unkB88.y;
        if (chr->unkB94 != -999.0f && t < 1.0f) {
            turn = angle - chr->unkB94;
            while (turn <= -180.0f)
                turn += 360.0f;
            while (turn > 180.0f)
                turn -= 360.0f;
            angle = turn * t + chr->unkB94;
            if (angle < 0.0f)
                angle += 360.0f;
            else if (angle >= 360.0f)
                angle -= 360.0f;
        }
        chr->unkB94 = angle;
        out->x = (float)sin(angle * 0.017453292f) * dist + prop->pos.x;
        out->y = (chr->unkB88.y - chr->unkB98) * t + chr->unkB98;
        chr->unkB98 = out->y;
        out->z = (float)cos(angle * 0.017453292f) * dist + prop->pos.z;
    } else {
        out->x = chr->unkB88.x;
        out->y = chr->unkB88.y;
        out->z = chr->unkB88.z;
        chr->unkB94 = -999.0f;
    }
}

/* the angles of the arms(?) for the point a character aims at */
void sub_57A40(Prop *prop)
{
    Chr *chr = prop->chr;
    float *hold = chr->unkC24;
    Mtx m, n;
    Vec3 to;
    float x, y, z;

    sub_1534E0(&m, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
    matMul(hold, hold, &((Mtx *)prop->obj->mtx)[prop->obj->bones->part[1]]);
    matMul(hold, hold, &((Mtx *)prop->obj->mtx)[prop->obj->bones->part[0]]);
    matMul(&n, hold, &m);
    matInvertAffine(m.m[0], n.m[0]);
    sub_57880(&to, prop);
    to.x += (sub_1B9AD0(chr));
    to.y += sub_1B9AB0(chr);
    matTransformPoint(&m, &to);
    x = to.x;
    y = to.y;
    z = to.z;
    prop->obj->unk0B8 = (-((float)atan2(y, z) * 57.295776f));
    prop->obj->unk0BC = (float)atan2(x, (float)sqrt(z * z + y * y)) * 57.295776f;
    prop->obj->unk0D0 |= 0x10;
}

extern char *dword_6D7814;
extern struct CsAnim *dword_6D7818;
void sub_60050(void);

/* puts an animation of a cut-scene into the tables under its number. That this is a function of its own is a guess: written out, 41 lines of sub_57C40 differ */
static __inline void csAnimAdd(AnimHeader *header, int number)
{
    g_animHeaders[number] = header;
    g_animHeaders[number]->numFrames = (g_animHeaders[number]->unk0C - 1.0f) / dword_4D1994;
    g_animFlags[number] = 0x180000000082;
}

/* takes in the animations of a cut-scene: the table of its actors(?), then one animation for each, the first for the camera */
void sub_57C40(char *name)
{
    char *p = pakGetFile(name, 0);
    AnimHeader *header;
    int i, j, anim;

    dword_6D7814 = p;
    dword_6D7818 = (struct CsAnim *)p;
    p += 40;
    for (dword_6D7810 = 0; dword_6D7810 < S32(dword_6D7818, 0x0C); dword_6D7810++) {
        dword_7DE560[dword_6D7810] = (char *)p;
        p += S32(p, 0x14) * 8 + 72;
    }
    for (i = 0, anim = 5; i < S32(dword_6D7818, 0x0C); i++, anim++) {
        p = (char *)(((int)p + 7) & ~7);
        header = (AnimHeader *)p;
        g_animIndex[anim] = dword_6D77F8;
        csAnimAdd(header, dword_6D77F8++);
        p += 56;
        header->unk20 = header->unk20 ? (int)(dword_6D7814 + header->unk20) : 0;
        if (i != 0) {
            header->tracks = (Track *)p;
            p += header->numTracks * sizeof(Track);
            header->keyFrames = (int *)p;
            p += header->numKeys * 4;
            for (j = 0; j < header->numTracks; j++)
                header->tracks[j].keyFrames = header->keyFrames;
        }
    }
    sub_60050();
}

void blockForgetPool(void);

void sub_5FC90(int load)
{
    dword_6D780C = 0;
    if (!dword_7DE304) {
        sub_5C420(load);
        dword_6D7810 = 0;
    } else {
        if ((byte_7DE455 == 10 || dword_79094C == 102) && !dword_6D781C)
            blockForgetPool();
        sub_5C420(0);
        dword_6D7810 = 0;
    }
}

/* moves a slot on by one tick, backwards too; an animation of flag 1 starts again, the others stay at their end.
   FORM UNCERTAIN: now is a second name for slot, a plain copy without a role that is known. Shown: in the three sums of prevPos the place of b is loaded first for x and z, that of prevPos for y
   (0x5AF5E, 0x5AF74, 0x5AF8A). With slot alone our compiler turns all three and nothing else. That the original had a second name is a guess;
   kept as a named exception of the maintainer against the general rule (docs/STANDARDS.md); replaced as soon as a plainer text matches; no precedent.
   Not the same bytes: one to three steps without code in its place, a second name for header, now for the three sums alone, a pointer to prevPos, the sums or the whole advance as an inlined function */
void sub_5ADC0(AnimSlot *slot, float scale, Prop *prop)
{
    int wrapped = 0;
    AnimHeader *header = g_animHeaders[slot->index];
    __int64 flags = g_animFlags[slot->index];
    float length = header->numFrames;
    AnimFrame a, b;
    if (length > 0.0f) {
        AnimSlot *now = slot;       /* see above */
        slot->frame2 = slot->frame;
        slot->unk50 = 0;
        now->frame += now->unk34 * dword_4E794C / dword_4E8CEC;
        if (flags & 1) {
            while (now->frame > length) {
                wrapped = 1;
                now->frame -= length;
                now->unk50 = 1;
                if (prop && prop->kind == 8 && (flags & 0x100000000000000))
                    sub_DB5E0(prop, now->anim);
            }
        } else if (now->frame > length) {
            now->unk50 = 1;
            now->frame = length;
            wrapped = 1;
        }
        if (flags & 1) {
            while (now->frame < 0.0f) {
                wrapped = -1;
                now->frame += length;
                now->unk50 = 1;
            }
        } else if (now->frame < 0.0f) {
            now->unk50 = 1;
            now->frame = 0.0f;
            wrapped = -1;
        }
        if (now->unk50 && (flags & 1)) {
            if (wrapped > 0) {
                sub_59320(header, 0, header->numKeys - 1, &a, scale);
                sub_59320(header, 0, 0, &b, scale);
            } else {
                sub_59320(header, 0, 0, &a, scale);
                sub_59320(header, 0, header->numKeys - 1, &b, scale);
            }
            now->prevPos.x = b.pos.x + now->prevPos.x - a.pos.x;
            now->prevPos.y = b.pos.y + now->prevPos.y - a.pos.y;
            now->prevPos.z = b.pos.z + now->prevPos.z - a.pos.z;
        }
    }
}

char *sub_60410(int frame, int track);
void debugNull();

/* sub_59320 for a cut-scene that is streamed: what a track lacks comes from the first frame, which is always in memory */
void sub_58DF0(void *anim, int part, int frame, AnimFrame *out, float scale)
{
    AnimHeader *header = anim;
    int *place = (int *)header->unk20;
    int scene = place[0];
    char *actor = dword_7DE560[scene];
    int packed = header->flags & 1;
    Track *track;
    char *first, *key, *block;
    int own;                     /* the frame has keys for this track */

    if (frame >= header->numKeys)
        frame = header->numKeys - 1;
    track = &header->tracks[part];
    first = (char *)dword_6D7818 + place[1] + S32(actor, 0x18) * 24;
    if (!packed)
        first += part * 28;
    else
        first += part * 20;
    key = 0;
    if (frame) {
        block = sub_60410(frame, scene);
        key = block + (int)track->data;
    }
    own = frame && track->kind != 0;
    if (own) {
        switch (track->kind) {
        default:
            debugNull(0);
            break;
        case 8:
            out->pos.x = F32(key, 0);
            out->pos.y = F32(key, 4);
            out->pos.z = F32(key, 8);
            if (!packed) {
                out->rot.x = F32(key, 12);
                out->rot.y = F32(key, 16);
                out->rot.z = F32(key, 20);
                out->rot.w = F32(key, 24);
            } else {
                unpackRot4(&out->rot, (unsigned short *)(key + 12));
            }
            break;
        case 4:
            out->pos.x = F32(key, 0);
            out->pos.y = F32(key, 4);
            out->pos.z = F32(key, 8);
            if (!packed) {
                out->rot.x = F32(first, 12);
                out->rot.y = F32(first, 16);
                out->rot.z = F32(first, 20);
                out->rot.w = F32(first, 24);
            } else {
                unpackRot4(&out->rot, (unsigned short *)(first + 12));
            }
            break;
        case 2:
            out->pos.x = F32(first, 0);
            out->pos.y = F32(first, 4);
            out->pos.z = F32(first, 8);
            if (!packed) {
                out->rot.x = F32(key, 0);
                out->rot.y = F32(key, 4);
                out->rot.z = F32(key, 8);
                out->rot.w = F32(key, 12);
            } else {
                unpackRot4(&out->rot, (unsigned short *)key);
            }
            break;
        }
    } else {
        out->pos.x = F32(first, 0);
        out->pos.y = F32(first, 4);
        out->pos.z = F32(first, 8);
        if (!packed) {
            out->rot.x = F32(first, 12);
            out->rot.y = F32(first, 16);
            out->rot.z = F32(first, 20);
            out->rot.w = F32(first, 24);
        } else {
            unpackRot4(&out->rot, (unsigned short *)(first + 12));
        }
    }
    out->pos.x *= scale;
    out->pos.y *= scale;
    out->pos.z = scale * out->pos.z;
}

static int dword_6D7804;                                    /* 1: the four values below have to be worked out for this character */
static int dword_6D77E0, dword_6D6E10, dword_6D6180, dword_6D77E8;      /* column and the next, row and the next in the 10 x 10 poses of the arms(?) */
static float dword_6D6E08, dword_6D6E0C;                    /* between the columns, between the rows */

/* the angles of the arms(?) follow what sub_57A40 found, within 90 degrees; then the four poses around them */
static void sub_57550(Prop *prop)
{
    Chr *chr = prop->chr;
    int clamped = 0;
    int type;
    float yaw, pitch;

    dword_6D7804 = 0;
    if (!chr->unk044) {
        float t, step;
        if (prop->obj->unk0B8 > 90.0f) {
            prop->obj->unk0B8 = 90.0f;
            clamped = 1;
        }
        if (prop->obj->unk0B8 < -90.0f) {
            prop->obj->unk0B8 = -90.0f;
            clamped = 1;
        }
        if (prop->obj->unk0BC > 90.0f) {
            prop->obj->unk0BC = 90.0f;
            clamped = 1;
        }
        if (prop->obj->unk0BC < -90.0f) {
            prop->obj->unk0BC = -90.0f;
            clamped = 1;
        }
        if (prop->obj->unk0C0 == -999.0f) {
            prop->obj->unk0C0 = prop->obj->unk0B8;
            prop->obj->unk0C4 = prop->obj->unk0BC;
        }
        t = ((60.0f / dword_4E8CEC) * dword_4E794C) * 0.1f;
        if (clamped)
            chr->unkB9C = 0;
        if (chr->unkB9C || (absf(prop->obj->unk0B8 - prop->obj->unk0C0) < 0.5f && absf(prop->obj->unk0BC - prop->obj->unk0C4) < 0.5f) || t > 1.0f) {
            chr->unkB9C = 1;
            yaw = prop->obj->unk0B8;
            pitch = prop->obj->unk0BC;
        } else {
            step = dword_4E794C * 10.0f;
            if (absf(prop->obj->unk0B8 - prop->obj->unk0C0) < step)
                yaw = prop->obj->unk0B8;
            else if (prop->obj->unk0B8 > prop->obj->unk0C0)
                yaw = prop->obj->unk0C0 + step;
            else
                yaw = prop->obj->unk0C0 - step;
            if (absf(prop->obj->unk0BC - prop->obj->unk0C4) < step)
                pitch = prop->obj->unk0BC;
            else if (prop->obj->unk0BC > prop->obj->unk0C4)
                pitch = prop->obj->unk0C4 + step;
            else
                pitch = prop->obj->unk0C4 - step;
        }
    } else {
        yaw = prop->obj->unk0B8;
        pitch = prop->obj->unk0BC;
    }
    prop->obj->unk0C0 = yaw;
    prop->obj->unk0C4 = pitch;
    type = prop->obj->skeleton->type;
    if (type == 0 || type == 69 || type == 124) {
        yaw += 90.0f;
        dword_6D77E0 = (int)(yaw * 0.05f);
        dword_6D6E10 = dword_6D77E0 == 9 ? 9 : dword_6D77E0 + 1;
        dword_6D6E08 = (yaw - dword_6D77E0 * 20.0f) * 0.05f;
        pitch += 90.0f;
        dword_6D6180 = (int)(pitch * 0.05f);
        dword_6D77E8 = dword_6D6180 == 9 ? 9 : dword_6D6180 + 1;
        dword_6D6E0C = (pitch - dword_6D6180 * 20.0f) * 0.05f;
    }
}

#define COPY_QUAT(d, s) ((d).x = (s).x, (d).y = (s).y, (d).z = (s).z, (d).w = (s).w)

/* the pose of one part of the arms(?) of a character that aims, between four of the 100 frames, and between two such animations when there are two */
void sub_5AFB0(Prop *prop, AnimFrame *out, int part)
{
    ObjInst *obj = prop->obj;
    Chr *chr = prop->chr;
    float scale = chr->size;
    AnimHeader *header, *header2;
    AnimFrame a, b, c, d, e, f, g, h;
    Quat qa, qb, qc, qd, qe, qf, qg, qh;
    Quat r0, r1, r2, r3, s0, s1, q;

    if (dword_6D7804 == 1)
        sub_57550(prop);
    if (!obj->unk0A8) {
        header = g_animHeaders[g_animIndex[obj->unk0A0]];
        if (chr->unk080 && part > 8 && part < 13) {
            sub_59320(g_animHeaders[g_animIndex[37]], part, 0, out, scale);
            return;
        }
        sub_59320(header, part, dword_6D77E0 + dword_6D6180 * 10, &a, scale);
        sub_59320(header, part, dword_6D6E10 + dword_6D6180 * 10, &b, scale);
        sub_59320(header, part, dword_6D77E0 + dword_6D77E8 * 10, &c, scale);
        sub_59320(header, part, dword_6D6E10 + dword_6D77E8 * 10, &d, scale);
        COPY_QUAT(qa, a.rot);
        COPY_QUAT(qb, b.rot);
        COPY_QUAT(qc, c.rot);
        COPY_QUAT(qd, d.rot);
        sub_150960(&qa.x, &qb.x, dword_6D6E08, &r0.x);
        sub_150960(&qc.x, &qd.x, dword_6D6E08, &r1.x);
        sub_150960(&r0.x, &r1.x, dword_6D6E0C, &q.x);
        out->pos.x = a.pos.x;
        out->pos.y = a.pos.y;
        out->pos.z = a.pos.z;
        out->rot.x = q.x;
        out->rot.y = q.y;
        out->rot.z = q.z;
        out->rot.w = q.w;
    } else {
        header = g_animHeaders[g_animIndex[obj->unk0A0]];
        header2 = g_animHeaders[g_animIndex[obj->unk0A4]];
        sub_59320(header, part, dword_6D77E0 + dword_6D6180 * 10, &a, scale);
        sub_59320(header, part, dword_6D6E10 + dword_6D6180 * 10, &b, scale);
        sub_59320(header, part, dword_6D77E0 + dword_6D77E8 * 10, &c, scale);
        sub_59320(header, part, dword_6D6E10 + dword_6D77E8 * 10, &d, scale);
        sub_59320(header2, part, dword_6D77E0 + dword_6D6180 * 10, &e, scale);
        sub_59320(header2, part, dword_6D6E10 + dword_6D6180 * 10, &f, scale);
        sub_59320(header2, part, dword_6D77E0 + dword_6D77E8 * 10, &g, scale);
        sub_59320(header2, part, dword_6D6E10 + dword_6D77E8 * 10, &h, scale);
        COPY_QUAT(qa, a.rot);
        COPY_QUAT(qb, b.rot);
        COPY_QUAT(qc, c.rot);
        COPY_QUAT(qd, d.rot);
        COPY_QUAT(qe, e.rot);
        COPY_QUAT(qf, f.rot);
        COPY_QUAT(qg, g.rot);
        COPY_QUAT(qh, h.rot);
        sub_150960(&qa.x, &qb.x, dword_6D6E08, &r0.x);
        sub_150960(&qc.x, &qd.x, dword_6D6E08, &r1.x);
        sub_150960(&qe.x, &qf.x, dword_6D6E08, &r2.x);
        sub_150960(&qg.x, &qh.x, dword_6D6E08, &r3.x);
        sub_150960(&r0.x, &r1.x, dword_6D6E0C, &s0.x);
        sub_150960(&r2.x, &r3.x, dword_6D6E0C, &s1.x);
        sub_150960(&s0.x, &s1.x, obj->unk0AC, &q.x);
        out->pos.x = a.pos.x;
        out->pos.y = a.pos.y;
        out->pos.z = a.pos.z;
        out->rot.x = q.x;
        out->rot.y = q.y;
        out->rot.z = q.z;
        out->rot.w = q.w;
    }
}

static float dword_6D7808;                                  /* angle of the head(?) with cheat 0x800 */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define CHEAT(bit) ((sub_1CD040() & dword_790954 & dword_790958 & (bit)) && (dword_79094C != 101 || frontVars.kind == 5))

/* a new animation begins at event 0x100: the flags 0x800, 0x400 and 0x1000 of the old one turn the prop */
static float sub_57250(ObjInst *obj, int *turned, float t)
{
    *turned = 0;
    if (obj && obj->prop && sub_61570(obj->prop, 0x100) && !(obj->slot[0].flags & 4)) {
        __int64 flags;
        obj->slot[0].flags |= 4;
        *turned = 1;
        flags = g_animFlags[obj->slot[0].index];
        if (flags & 0x800)
            obj->prop->heading = obj->prop->heading - 90.0f;
        else if (flags & 0x400)
            obj->prop->heading = obj->prop->heading + 90.0f;
        else if (flags & 0x1000)
            obj->prop->heading = obj->prop->heading + 180.0f;
        t = t > 0.5f ? 1.0f : 0.0f;
        obj->prop->unk0C4 = obj->prop->heading;
    }
    return t;
}

/* cheats that turn the head(?) or make everything wide; then the size. actor: the record of a prop of kind 0x1000 */
static void sub_57350(ObjInst *obj, void *person, void *actor, float size)
{
    Chr *chr = person;
    Mtx m;
    int i;
    if (sub_1CD080()) {
        if (CHEAT(0x800)) {
            int type;
            if (chr)
                type = chr->type48;
            else if (actor)
                type = S32(actor, 8);
            else
                goto next;
            {
                if (!sub_350D70(type, 0x10000) && !obj->skeleton->type) {
                    dword_6D7808 += 2.0f;
                    if (dword_6D7808 > 360.0f)
                        dword_6D7808 -= 360.0f;
                    sub_1533E0(&m, dword_6D7808 * 0.017453292f);
                    sub_153650(&((Mtx *)obj->mtx)[obj->bones->head], &m);
                }
            }
        }
    next:
        if (CHEAT(0x40)) {
            if (!chr && !actor)
                return;
            sub_153600(&m, 1.0f, 1.5f, 1.5f);
            for (i = 0; i < obj->model->numMatrices; i++)
                sub_153650(&((Mtx *)obj->mtx)[i], &m);
        }
    }
    if ((chr && (chr->flags28 & 0x20)) || (actor && byte_7DE455 != 10)) {
        float scale;
        if (actor)
            scale = size / F32(actor, 0x0C);
        else
            scale = size / chr->fullSize;
        sub_153600(&m, scale, scale, scale);
        for (i = 0; i < obj->model->numMatrices; i++)
            sub_153650(&((Mtx *)obj->mtx)[i], &m);
    }
}

/* a computer character that is far away(?) or in no room */
static __inline int chrIsAway(Chr *chr)
{
    return chr->prop && chr->index >= g_numPlayers && ((chr->prop->flags & 0x100) || !(chr->prop->room & 0xFFFF));
}

static __forceinline int hasHead(ObjInst *obj)
{
    return obj->skeleton->type == 0 || obj->skeleton->type == 1 || obj->skeleton->type == 21 || obj->skeleton->type == 124;
}

/* cheats that change the size of parts, and parts that are shot off(?) */
static void sub_5A6B0(ObjInst *obj, Chr *chr, void *actor)
{
    Mtx m;
    if (sub_1CD080()) {
        if ((chr && !chrIsAway(chr)) || (actor && S32(actor, 8))) {
            if (CHEAT(0x400)) {
                sub_153600(&m, 1.0f, 0.05f, 1.0f);
                sub_153650(obj->mtx, &m);
            }
            if (CHEAT(1) && hasHead(obj)) {
                sub_153600(&m, 2.0f, 2.0f, 2.0f);
                sub_153650(&((Mtx *)obj->mtx)[obj->bones->neck], &m);
            }
            if (CHEAT(2) && hasHead(obj)) {
                sub_153600(&m, 0.5f, 0.5f, 0.5f);
                sub_153650(&((Mtx *)obj->mtx)[obj->bones->neck], &m);
            }
            if (CHEAT(8) && hasHead(obj)) {
                sub_153600(&m, 2.0f, 2.0f, 2.0f);
                sub_153650(&((Mtx *)obj->mtx)[obj->bones->hand[0]], &m);
                sub_153650(&((Mtx *)obj->mtx)[obj->bones->hand[1]], &m);
            }
        }
    }
    if ((chr && !chrIsAway(chr) && (chr->limbsOff & 0xFC0)) || (actor && (S32(actor, 0x34) & 0xFC0))) {
        int parts = actor ? S32(actor, 0x34) : chr->limbsOff;
        if (parts & 0x40) {
            sub_153600(&m, 0.01f, 0.01f, 0.01f);
            sub_153650(&((Mtx *)obj->mtx)[obj->bones->head], &m);
        }
        if (parts & 0x80) {
            sub_153600(&m, 0.01f, 0.01f, 0.01f);
            sub_153650(&((Mtx *)obj->mtx)[obj->bones->unk34[0]], &m);
        }
        if (parts & 0x100) {
            sub_153600(&m, 0.01f, 0.01f, 0.01f);
            sub_153650(&((Mtx *)obj->mtx)[obj->bones->unk34[1]], &m);
        }
        if (parts & 0x200) {
            sub_153600(&m, 0.01f, 0.01f, 0.01f);
            sub_153650(&((Mtx *)obj->mtx)[obj->bones->unk34[4]], &m);
        }
        if (parts & 0x400) {
            sub_153600(&m, 0.01f, 0.01f, 0.01f);
            sub_153650(&((Mtx *)obj->mtx)[obj->bones->unk34[5]], &m);
        }
    }
    if (chr)
        lipSyncApply(chr);
}

/* v = b * kb + v * ka */
static __inline void mixInto(Vec3 *v, Vec3 *b, float kb, float ka)
{
    v->x = b->x * kb + v->x * ka;
    v->y = b->y * kb + v->y * ka;
    v->z = b->z * kb + v->z * ka;
}

#define MOVES 0x100080000080                                /* the animation moves the prop */

/* a part of what sub_5CEF0 does, for the parts first to last: moves both slots on, ends blending, works out the matrices */
void sub_5C5B0(Prop *prop, AnimSlot *slot, AnimSlot *slot2, ObjBlend *blend, int first, int last)
{
    ObjInst *obj = prop->obj;
    float angle = prop->unk0C4;
    float t, t2 = 0.0f, scale, scale2 = 0.0f;
    AnimHeader *header, *header2 = 0;
    __int64 flags;
    int from, to, from2, to2, i;
    AnimFrame a, b, c, d;
    Quat q1, q2, q3, q4, r, r1, r2;
    float px, py, pz, p2x, p2y, p2z;

    prop->heading = prop->unk0C4 = angle - ((float)floor(angle * 0.0027777778f)) * 360.0f;
    if (blend->blend > 0.0f) {
        blend->unk14 += dword_4E794C / dword_4E8CEC;
        blend->part = blend->unk14 / blend->blend;
        if (blend->part >= 1.0f) {
            blend->blend = 0.0f;
            blend->part = 0.0f;
            blend->unk14 = 0.0f;
            *slot = *slot2;
            slot2->anim = 0;
            slot2->flags = 0;
        }
    }
    slot->prevPos.x = slot->pos.x;
    slot->prevPos.y = slot->pos.y;
    slot->prevPos.z = slot->pos.z;
    slot2->prevPos.x = slot2->pos.x;
    slot2->prevPos.y = slot2->pos.y;
    slot2->prevPos.z = slot2->pos.z;
    header = g_animHeaders[slot->index];
    flags = g_animFlags[slot->index];
    scale = flags & 0x20000000000 ? 1.0f : propSize(prop);
    sub_5ADC0(slot, scale, prop);
    sub_585B0(slot, &from, &to);
    t = keyFraction(header, slot->frame, from, to);
    if (blend->blend > 0.0f) {
        header2 = g_animHeaders[slot2->index];
        scale2 = g_animFlags[slot2->index] & 0x20000000000 ? 1.0f : propSize(prop);
        sub_5ADC0(slot2, scale2, prop);
        sub_585B0(slot2, &from2, &to2);
        if (from2 != to2) {
            float start = header2->keyFrames[from2] * (1.0f / dword_4D1994);
            float end = header2->keyFrames[to2] * (1.0f / dword_4D1994);
            t2 = (slot2->frame - start) / (end - start);
        } else {
            t2 = 0.0f;
        }
    }
    prop->flags018 |= 2;
    prop->flags |= 0x200000;
    dword_6D7804 = 0;
    if (blend->blend == 0.0f) {
        for (i = first; i < last + 1; i++) {
            int part = obj->bones->parts[i];
            sub_59320(header, i, from, &a, scale);
            sub_59320(header, i, to, &b, scale);
            COPY_QUAT(q1, a.rot);
            COPY_QUAT(q2, b.rot);
            sub_150960(&q1.x, &q2.x, t, &r.x);
            quatToMatrix(&obj->mtx[part * 16], &r.x);
            px = (b.pos.x - a.pos.x) * t + a.pos.x;
            py = (b.pos.y - a.pos.y) * t + a.pos.y;
            pz = (b.pos.z - a.pos.z) * t + a.pos.z;
            if (!i) {
                __int64 now = flags;
                if (U8(blend, 0x18) & 1)
                    now |= 0x100000000080;
                slot->pos.x = px;
                slot->pos.y = py;
                slot->pos.z = pz;
                if (now & 0x80)
                    px = 0.0f;
                if ((now & 0x100000000) || sub_C63D0() == 9)
                    py = 0.0f;
                if (now & 0x100000000000)
                    pz = 0.0f;
            }
            obj->mtx[part * 16 + 12] = px;
            obj->mtx[part * 16 + 13] = py;
            obj->mtx[part * 16 + 14] = pz;
        }
    } else {
        for (i = first; i < last + 1; i++) {
            int part = obj->bones->parts[i];
            sub_59320(header, i, from, &a, scale);
            sub_59320(header, i, to, &b, scale);
            sub_59320(header2, i, from2, &c, scale2);
            sub_59320(header2, i, to2, &d, scale2);
            COPY_QUAT(q1, a.rot);
            COPY_QUAT(q2, b.rot);
            COPY_QUAT(q3, c.rot);
            COPY_QUAT(q4, d.rot);
            sub_150960(&q1.x, &q2.x, t, &r1.x);
            sub_150960(&q3.x, &q4.x, t2, &r2.x);
            sub_150960(&r1.x, &r2.x, obj->blendPart, &r.x);
            quatToMatrix(&obj->mtx[part * 16], &r.x);
            px = (b.pos.x - a.pos.x) * t + a.pos.x;
            py = (b.pos.y - a.pos.y) * t + a.pos.y;
            pz = (b.pos.z - a.pos.z) * t + a.pos.z;
            p2x = (d.pos.x - c.pos.x) * t2 + c.pos.x;
            p2y = (d.pos.y - c.pos.y) * t2 + c.pos.y;
            p2z = (d.pos.z - c.pos.z) * t2 + c.pos.z;
            obj->mtx[part * 16 + 12] = (p2x - px) * blend->part + px;
            obj->mtx[part * 16 + 13] = (p2y - py) * blend->part + py;
            obj->mtx[part * 16 + 14] = (p2z - pz) * blend->part + pz;
        }
    }
    slot->moved.x = 0.0f;
    slot->moved.y = 0.0f;
    slot->moved.z = 0.0f;
    slot2->moved.x = 0.0f;
    slot2->moved.y = 0.0f;
    slot2->moved.z = 0.0f;
}

/* the way that an animation left for its prop to go */
static __inline void moveBy(Prop *prop, AnimSlot *slot)
{
    if (slot->flags & 0x400) {
        prop->pos.x += slot->unk3C.x;
        prop->pos.y += slot->unk3C.y;
        prop->pos.z += slot->unk3C.z;
        slot->flags &= ~0x400;
    }
}

/* handler: animates a prop by one tick: moves both slots on, ends blending, works out the matrices of the parts and how far the prop moves */
/* NONMATCHING: 14 of 2,000 instructions: registers of the four flag constants at the top, one load of the last mixture stands earlier; differential test: INCOMPLETE with 1, 77 and 5303 (instruction limit; 1, 3 and 2 conclusive runs, none different); 600 runs on made-up valid records with stubs for the callees: none different, 99% executed, also with the registers left alone that the callees do not write (box11.py) */
void sub_5CEF0(Prop *prop)
{
    ObjInst *obj = prop->obj;
    float t, t2 = 0.0f, scale, scale2 = 0.0f, size, angle;
    AnimHeader *header, *header2 = 0;
    __int64 flags, flags2 = 0;
    Chr *chr = 0;
    void *actor = 0;
    int turned = 0;
    int shown, numParts, total, count, i, part, from, to, from2, to2;
    AnimFrame a, b, c, d;
    Quat q1, q2, q3, q4, r, r1, r2;
    float px, py, pz, p2x, p2y, p2z;

    if (obj->skeleton)
        numParts = g_animHeaders[g_animIndex[obj->skeleton->anim]]->numParts;
    else
        numParts = 0;
    shown = prop->unk00C | prop->room;
    if (obj->slot[0].anim == 0 || obj->slot[0].anim == 1)
        return;
    if (prop->kind == 8) {
        chr = prop->chr;
        if (!(byte_7DE455 == 10 ? chr->flags10 : chr->flags18) && !(prop->flags & 1)) {
            sub_56FF0(obj);
            return;
        }
    }
    if (prop->kind == 0x1000)
        actor = prop->data;
    if (obj->slot[0].flags & 0x800) {
        prop->unk0C4 += obj->slot[0].unk48;
        obj->slot[0].flags &= ~0x800;
    }
    moveBy(prop, &obj->slot[0]);
    if (obj->blend > 0.0f) {
        if (obj->slot[1].flags & 0x800) {
            prop->unk0C4 += obj->slot[1].unk48;
            obj->slot[1].flags &= ~0x800;
        }
        moveBy(prop, &obj->slot[1]);
    }
    angle = prop->unk0C4;
    prop->heading = prop->unk0C4 = angle - ((float)floor(angle * 0.0027777778f)) * 360.0f;
    if (obj->blend > 0.0f) {
        obj->unk1A0 += dword_4E794C / dword_4E8CEC;
        obj->blendPart = obj->unk1A0 / obj->blend;
        if (obj->blendPart >= 1.0f) {
            obj->slot[0] = obj->slot[1];
            obj->blend = 0.0f;
            obj->blendPart = 0.0f;
            obj->unk1A0 = 0.0f;
            obj->slot[1].anim = 0;
            obj->slot[1].index = g_animIndex[0];
            obj->slot[1].flags = 0;
        }
    }
    if (obj->unk0A8) {
        if (obj->unk0A8 == 1)
            obj->unk0B4 += dword_4E794C / dword_4E8CEC;
        else
            obj->unk0B4 -= dword_4E794C / dword_4E8CEC;
        obj->unk0AC = obj->unk0B4 / obj->unk0B0;
        if (obj->unk0AC >= 1.0f) {
            obj->unk0A8 = 2;
            obj->unk0AC = 1.0f;
        }
        if (obj->unk0AC <= 0.0f) {
            obj->unk0A8 = 0;
            obj->unk0B0 = 0.0f;
            obj->unk0B4 = 0.0f;
            obj->unk0AC = 0.0f;
        }
    }
    if (obj->unk0D0 & 0xC) {
        obj->unk0CC += dword_4E794C / dword_4E8CEC;
        if (obj->unk0CC >= obj->unk0C8) {
            obj->unk0CC = 0.0f;
            obj->unk0D0 = obj->unk0D0 & 4 ? 2 : 1;
        }
    }
    obj->slot[0].prevPos.x = obj->slot[0].pos.x;
    obj->slot[0].prevPos.y = obj->slot[0].pos.y;
    obj->slot[0].prevPos.z = obj->slot[0].pos.z;
    obj->slot[1].prevPos.x = obj->slot[1].pos.x;
    obj->slot[1].prevPos.y = obj->slot[1].pos.y;
    obj->slot[1].prevPos.z = obj->slot[1].pos.z;
    if (prop->kind == 8)
        size = prop->chr->size;
    else if (prop->kind == 0x1000)
        size = F32(prop->data, 0x40);
    else
        size = 1.0f;

    {
        AnimSlot *slot = &obj->slot[0];

        header = g_animHeaders[slot->index];
        flags = g_animFlags[slot->index];
        if (flags & 0x20000000000)
            scale = 1.0f;
        else
            scale = sub_5A180(prop);
        sub_5ADC0(slot, scale, prop);
        sub_585B0(slot, &from, &to);
        if (from != to) {
            float start = header->keyFrames[from] * (1.0f / dword_4D1994);
            float end = header->keyFrames[to] * (1.0f / dword_4D1994);
            t = (slot->frame - start) / (end - start);
        } else {
            t = 0.0f;
        }
    }
    if (chr && (flags & 0x8000000000000))
        obj->unk0D0 = 1;
    if (obj->blend > 0.0f) {
        AnimSlot *slot = &obj->slot[1];
        header2 = g_animHeaders[slot->index];
        flags2 = g_animFlags[slot->index];
        if (flags2 & 0x20000000000)
            scale2 = 1.0f;
        else
            scale2 = sub_5A180(prop);
        sub_5ADC0(slot, scale2, prop);
        sub_585B0(slot, &from2, &to2);
        if (from2 != to2) {
            float start = header2->keyFrames[from2] * (1.0f / dword_4D1994);
            float end = header2->keyFrames[to2] * (1.0f / dword_4D1994);
            t2 = (slot->frame - start) / (end - start);
        } else {
            t2 = 0.0f;
        }
    }
    if (chr && (flags2 & 0x8000000000000))
        obj->unk0D0 = 1;

    if (prop->kind == 0x1000) {
        if (shown & 0xFFFF) {
            total = numParts;
            count = MIN(header->numParts, total);
            if (header2)
                count = MIN(header2->numParts, count);
            prop->flags018 |= 2;
            prop->flags |= 0x200000;
        } else {
            count = 1;
            total = 1;
        }
        dword_6D7804 = 0;
    } else if (chr) {
        if (chr->index >= g_numPlayers && !(shown & 0xFFFF)) {
            count = 1;
            total = 1;
            prop->flags018 |= 2;
            dword_6D7804 = 0;
        } else {
            total = numParts;
            count = MIN(header->numParts, total);
            if (header2)
                count = MIN(header2->numParts, count);
            dword_6D7804 = 1;
            prop->flags018 |= 2;
            prop->flags |= 0x200000;
        }
    } else {
        count = total = header->numParts;
        prop->flags018 |= 2;
        prop->flags |= 0x200000;
        dword_6D7804 = 0;
    }
    if (prop->flags & 0x200000)
        sub_5A5B0(prop->obj, count);
    else
        sub_56FF0(prop->obj);

    if (obj->blend == 0.0f) {
        if ((flags & 0x4000000000000) && (dword_7B0CC0->flags & 0x80000))
            t = t < 0.5f ? 0.0f : 1.0f;
        if ((flags & 0x1C00) && !obj->slot[0].unk50)
            t = sub_57250(obj, &turned, t);
        for (i = 0; i < count; i++) {
            part = obj->bones->parts[i];
            if (!(obj->unk0D0 & 2) || !(obj->unk09C & (1 << i))) {
                sub_59320(header, i, from, &a, scale);
                sub_59320(header, i, to, &b, scale);
                COPY_QUAT(q1, a.rot);
                COPY_QUAT(q2, b.rot);
                sub_150960(&q1.x, &q2.x, t, &r.x);
                if ((obj->slot[0].flags & 0x200) && !i) {
                    /* the result goes to r1, which nothing uses in this branch */
                    Vec3 axis;
                    Quat turn, sum;
                    axis.x = 0.0f;
                    axis.y = 1.0f;
                    axis.z = 0.0f;
                    quatFromAxisAngle(&turn.x, &axis.x, obj->slot[0].unk48 * 0.017453292f);
                    quatMul(&sum.x, &turn.x, &r1.x);
                    COPY_QUAT(r1, sum);
                }
            }
            if (!(obj->unk0D0 & 1) && (obj->unk09C & (1 << i))) {
                if (obj->unk0D0 & 0xC) {
                    sub_5AFB0(prop, &a, i);
                    COPY_QUAT(q1, a.rot);
                    b = a;
                    COPY_QUAT(q3, r);
                    if (obj->unk0D0 & 4)
                        sub_150960(&q3.x, &q1.x, obj->unk0CC / obj->unk0C8, &r.x);
                    else
                        sub_150960(&q1.x, &q3.x, obj->unk0CC / obj->unk0C8, &r.x);
                } else {
                    sub_5AFB0(prop, &a, i);
                    COPY_QUAT(r, a.rot);
                    b = a;
                }
            }
            quatToMatrix(&obj->mtx[part * 16], &r.x);
            if (chr && !chr->unk044) {
                if (i == 2) {
                    sub_1531D0(chr->unkC24, &obj->mtx[part * 16]);
                    chr->unkC24[12] = a.pos.x;
                    chr->unkC24[13] = a.pos.y;
                    chr->unkC24[14] = a.pos.z;
                    if (!(obj->unk0D0 & 1))
                        sub_57A40(prop);
                }
                if (!(obj->unk0D0 & 1) && i > 0 && i < 3 && (obj->unk09C & (1 << (i + 1)))) {
                    Mtx m;
                    sub_5AFB0(prop, &a, i);
                    COPY_QUAT(q1, a.rot);
                    b = a;
                    quatToMatrix(m.m[0], &q1.x);
                    sub_153650(&obj->mtx[part * 16], &m);
                    if (obj->unk0D0 & 0xC) {
                        quatFromMatrix(&q2.x, &obj->mtx[part * 16]);
                        if (obj->unk0D0 & 4)
                            sub_150960(&r.x, &q2.x, obj->unk0CC / obj->unk0C8, &q1.x);
                        else
                            sub_150960(&q2.x, &r.x, obj->unk0CC / obj->unk0C8, &q1.x);
                        quatToMatrix(&obj->mtx[part * 16], &q1.x);
                    }
                }
            }
            px = (b.pos.x - a.pos.x) * t + a.pos.x;
            py = (b.pos.y - a.pos.y) * t + a.pos.y;
            pz = (b.pos.z - a.pos.z) * t + a.pos.z;
            if (!i) {
                __int64 now;
                if (flags & 0x1000000000000) {
                    float k = sub_5A1B0(prop) / scale;
                    px *= k;
                    py *= k;
                    pz *= k;
                }
                now = flags;
                if (obj->unk1A4 & 1)
                    now |= 0x100000000080;
                obj->slot[0].pos.x = px;
                obj->slot[0].pos.y = py;
                obj->slot[0].pos.z = pz;
                if (now & 0x80)
                    px = 0.0f;
                if ((now & 0x100000000) || sub_C63D0() == 9)
                    py = 0.0f;
                if (now & 0x100000000000)
                    pz = 0.0f;
                if (obj->slot[0].flags & 0x100) {
                    px += obj->slot[0].unk3C.x;
                    py += obj->slot[0].unk3C.y;
                    pz += obj->slot[0].unk3C.z;
                }
            }
            obj->mtx[part * 16 + 12] = px;
            obj->mtx[part * 16 + 13] = py;
            obj->mtx[part * 16 + 14] = pz;
        }
    } else {
        for (i = 0; i < count; i++) {
            part = obj->bones->parts[i];
            if (!(obj->unk0D0 & 2) || !(obj->unk09C & (1 << i))) {
                sub_59320(header, i, from, &a, scale);
                sub_59320(header, i, to, &b, scale);
                sub_59320(header2, i, from2, &c, scale2);
                sub_59320(header2, i, to2, &d, scale2);
                COPY_QUAT(q1, a.rot);
                COPY_QUAT(q2, b.rot);
                COPY_QUAT(q3, c.rot);
                COPY_QUAT(q4, d.rot);
                sub_150960(&q1.x, &q2.x, t, &r1.x);
                sub_150960(&q3.x, &q4.x, t2, &r2.x);
                if ((obj->slot[0].flags & 0x200) && !i) {
                    Vec3 axis;
                    Quat turn, sum;
                    axis.x = 0.0f;
                    axis.y = 1.0f;
                    axis.z = 0.0f;
                    quatFromAxisAngle(&turn.x, &axis.x, obj->slot[0].unk48 * 0.017453292f);
                    quatMul(&sum.x, &turn.x, &r1.x);
                    COPY_QUAT(r1, sum);
                }
                if ((obj->slot[1].flags & 0x200) && !i) {
                    Vec3 axis;
                    Quat turn, sum;
                    axis.x = 0.0f;
                    axis.y = 1.0f;
                    axis.z = 0.0f;
                    quatFromAxisAngle(&turn.x, &axis.x, obj->slot[1].unk48 * 0.017453292f);
                    quatMul(&sum.x, &turn.x, &r2.x);
                    COPY_QUAT(r2, sum);
                }
                if ((flags2 & 0x400000000) && !i)
                    COPY_QUAT(r, r2);
                else
                    sub_150960(&r1.x, &r2.x, obj->blendPart, &r.x);
            }
            if (!(obj->unk0D0 & 1) && (obj->unk09C & (1 << i))) {
                if (obj->unk0D0 & 0xC) {
                    sub_5AFB0(prop, &a, i);
                    COPY_QUAT(q1, a.rot);
                    b = a;
                    c = a;
                    d = a;
                    COPY_QUAT(q2, r);
                    if (obj->unk0D0 & 4)
                        sub_150960(&q2.x, &q1.x, obj->unk0CC / obj->unk0C8, &r.x);
                    else
                        sub_150960(&q1.x, &q2.x, obj->unk0CC / obj->unk0C8, &r.x);
                } else {
                    sub_5AFB0(prop, &a, i);
                    COPY_QUAT(r, a.rot);
                    b = a;
                    c = a;
                    d = a;
                }
            }
            quatToMatrix(&obj->mtx[part * 16], &r.x);
            if (chr && !chr->unk044) {
                if (i == 2) {
                    sub_1531D0(chr->unkC24, &obj->mtx[part * 16]);
                    chr->unkC24[12] = a.pos.x;
                    chr->unkC24[13] = a.pos.y;
                    chr->unkC24[14] = a.pos.z;
                    if (!(obj->unk0D0 & 1))
                        sub_57A40(prop);
                }
                if (!(obj->unk0D0 & 1) && i > 0 && i < 3 && (obj->unk09C & (1 << (i + 1)))) {
                    Mtx m;
                    sub_5AFB0(prop, &a, i);
                    COPY_QUAT(q1, a.rot);
                    b.pos.x = a.pos.x;
                    b.pos.y = a.pos.y;
                    b.pos.z = a.pos.z;
                    c = a;
                    d = b;
                    quatToMatrix(m.m[0], &q1.x);
                    sub_153650(&obj->mtx[part * 16], &m);
                    if (obj->unk0D0 & 0xC) {
                        quatFromMatrix(&q2.x, &obj->mtx[part * 16]);
                        if (obj->unk0D0 & 4)
                            sub_150960(&r.x, &q2.x, obj->unk0CC / obj->unk0C8, &q1.x);
                        else
                            sub_150960(&q2.x, &r.x, obj->unk0CC / obj->unk0C8, &q1.x);
                        quatToMatrix(&obj->mtx[part * 16], &q1.x);
                    }
                }
            }
            px = (b.pos.x - a.pos.x) * t + a.pos.x;
            py = (b.pos.y - a.pos.y) * t + a.pos.y;
            pz = (b.pos.z - a.pos.z) * t + a.pos.z;
            p2x = (d.pos.x - c.pos.x) * t2 + c.pos.x;
            p2y = (d.pos.y - c.pos.y) * t2 + c.pos.y;
            p2z = (d.pos.z - c.pos.z) * t2 + c.pos.z;
            if (!i) {
                if (flags & 0x1000000000000) {
                    float k = sub_5A1B0(prop) / scale;
                    px *= k;
                    py *= k;
                    pz *= k;
                }
                if (flags2 & 0x1000000000000) {
                    float k = sub_5A1B0(prop) / scale2;
                    p2x *= k;
                    p2y *= k;
                    p2z *= k;
                }
                if (flags2 & 0x20000)
                    py = p2y;
                obj->slot[0].pos.x = px;
                obj->slot[0].pos.y = py;
                obj->slot[0].pos.z = pz;
                obj->slot[1].pos.x = p2x;
                obj->slot[1].pos.y = p2y;
                obj->slot[1].pos.z = p2z;
                if (flags & 0x80)
                    px = 0.0f;
                if ((flags & 0x100000000) || sub_C63D0() == 9)
                    py = 0.0f;
                if (flags & 0x100000000000)
                    pz = 0.0f;
                if (obj->slot[0].flags & 0x100) {
                    px += obj->slot[0].unk3C.x;
                    py += obj->slot[0].unk3C.y;
                    pz += obj->slot[0].unk3C.z;
                }
                if (flags2 & 0x80)
                    p2x = 0.0f;
                if ((flags2 & 0x100000000) || sub_C63D0() == 9)
                    p2y = 0.0f;
                if (flags2 & 0x100000000000)
                    p2z = 0.0f;
                if (obj->slot[1].flags & 0x100) {
                    p2x += obj->slot[1].unk3C.x;
                    p2y += obj->slot[1].unk3C.y;
                    p2z += obj->slot[1].unk3C.z;
                }
                obj->mtx[part * 16 + 12] = (p2x - px) * obj->blendPart + px;
                obj->mtx[part * 16 + 14] = (p2z - pz) * obj->blendPart + pz;
                obj->mtx[part * 16 + 13] = (p2y - py) * obj->blendPart + py;
            } else {
                obj->mtx[part * 16 + 12] = (p2x - px) * obj->blendPart + px;
                obj->mtx[part * 16 + 13] = (p2y - py) * obj->blendPart + py;
                obj->mtx[part * 16 + 14] = (p2z - pz) * obj->blendPart + pz;
            }
        }
    }
    if (obj->bones->mtx) {
        for (i = count; i < total; i++)
            sub_1531D0(&((Mtx *)obj->mtx)[obj->bones->parts[i]], &obj->bones->mtx[i]);
    }
    sub_5A6B0(obj, chr, actor);
    if ((!chr && !actor) || (shown & 0xFFFF) || (chr && chr->index < g_numPlayers)) {
        if (prop->kind == 0x4000000) {
            if (!(flags & 0x40000000000000)) {
                prop->pos.x = obj->mtx[12];
                prop->pos.y = obj->mtx[13];
                prop->pos.z = obj->mtx[14];
            }
            obj->mtx[12] = 0.0f;
            obj->mtx[13] = 0.0f;
            obj->mtx[14] = 0.0f;
        }
        if ((actor && byte_7DE455 != 10) || (chr && (chr->flags28 & 0x20)))
            sub_583E0(obj, 0, 1);
        else
            sub_583E0(obj, 0, 0);
        sub_582A0(obj, (Mtx *)obj->mtx, 0, -1);
        sub_58340(obj, (Mtx *)obj->mtx, 0, -1);
        sub_57350(obj, chr, actor, size);
    }
    if (!(obj->unk1A4 & 1) && ((flags & MOVES) || (header2 && (flags2 & MOVES)))) {
        if (flags & MOVES) {
            obj->slot[0].moved.x = obj->slot[0].pos.x - obj->slot[0].prevPos.x;
            obj->slot[0].moved.y = obj->slot[0].pos.y - obj->slot[0].prevPos.y;
            obj->slot[0].moved.z = obj->slot[0].pos.z - obj->slot[0].prevPos.z;
            if (obj->slot[0].flags & 0x20)
                obj->slot[0].moved.z += obj->slot[0].unk4C * dword_4E794C;
            if (turned) {
                float x = obj->slot[0].moved.x, z = obj->slot[0].moved.z;
                if (flags & 0x800) {
                    obj->slot[0].moved.x = z;
                    obj->slot[0].moved.z = 0.0f - x;
                } else if (flags & 0x400) {
                    obj->slot[0].moved.x = z;
                    obj->slot[0].moved.z = x;
                } else if (flags & 0x1000) {
                    obj->slot[0].moved.x = 0.0f - x;
                    obj->slot[0].moved.z = 0.0f - z;
                }
            }
            if (!(flags & 2))
                obj->slot[0].moved.x = 0.0f;
            if (!(flags & 0x80000000))
                obj->slot[0].moved.y = 0.0f;
            if (!(flags & 0x80000000000))
                obj->slot[0].moved.z = 0.0f;
        } else {
            obj->slot[0].moved.x = 0.0f;
            obj->slot[0].moved.y = 0.0f;
            obj->slot[0].moved.z = 0.0f;
        }
        if (header2 && (flags2 & MOVES)) {
            obj->slot[1].moved.x = obj->slot[1].pos.x - obj->slot[1].prevPos.x;
            obj->slot[1].moved.y = obj->slot[1].pos.y - obj->slot[1].prevPos.y;
            obj->slot[1].moved.z = obj->slot[1].pos.z - obj->slot[1].prevPos.z;
            if (obj->slot[1].flags & 0x20)
                obj->slot[1].moved.z += obj->slot[1].unk4C * dword_4E794C;
            if (!(flags2 & 2))
                obj->slot[1].moved.x = 0.0f;
            if (!(flags2 & 0x80000000))
                obj->slot[1].moved.y = 0.0f;
            if (!(flags2 & 0x80000000000))
                obj->slot[1].moved.z = 0.0f;
        } else {
            obj->slot[1].moved.x = 0.0f;
            obj->slot[1].moved.y = 0.0f;
            obj->slot[1].moved.z = 0.0f;
        }
        if (obj->blend > 0.0f) {
            if (g_animHeaders[prop->obj->slot[1].index] && (g_animFlags[prop->obj->slot[1].index] & 0x200000000)) {
                obj->slot[0].moved.x = obj->slot[1].moved.x;
                obj->slot[0].moved.y = obj->slot[1].moved.y;
                obj->slot[0].moved.z = obj->slot[1].moved.z;
            } else {
                mixInto(&obj->slot[0].moved, &obj->slot[1].moved, obj->blendPart, 1.0f - obj->blendPart);
            }
        }
    } else {
        obj->slot[0].moved.x = 0.0f;
        obj->slot[0].moved.y = 0.0f;
        obj->slot[0].moved.z = 0.0f;
        obj->slot[1].moved.x = 0.0f;
        obj->slot[1].moved.y = 0.0f;
        obj->slot[1].moved.z = 0.0f;
    }
}

#define PUT(x)       (*g_vtxOut = (x), g_vtxOut++)
#define PUT_COLOUR(c) (*(unsigned int *)g_vtxOut = (c), g_vtxOut++)

static __inline void cross(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

/* a ribbon along a line of points that always faces the viewer. fade: 1 none, 2 from nothing at the first point, 3 and 4 strongest or weakest in the
   middle, all else to nothing at the last point; strength: more of it for each point, or 0 */
void sub_56660(float radius, Vec3 *points, float *strength, int count, int texture, unsigned int colour, int fade)
{
    float step = 1.0f / count;
    float alpha = (float)(colour >> 24);
    float left;
    int i;

    sub_1CD90(2, 146, 0, count * 2, texture);
    left = 1.0f;
    for (i = 0; i < count; i++) {
        float a = alpha, x, y, z, l;
        Vec3 next, t, s;
        unsigned int c;
        int n;

        if (strength)
            a = strength[i] * alpha;
        switch (fade) {
        case 1:
            n = (int)a;
            break;
        case 2:
            n = (int)((1.0f - left) * a);
            break;
        case 3:
            n = (int)((1.0f - absf(left * 2.0f - 1.0f)) * a);
            break;
        case 4:
            n = (int)(absf(left * 2.0f - 1.0f) * a);
            break;
        default:
            n = (int)(a * left);
            break;
        }
        c = (n << 24) | (colour & 0xFFFFFF);
        if (i > 0) {
            x = points[i].x - points[i - 1].x;
            y = points[i].y - points[i - 1].y;
            z = points[i].z - points[i - 1].z;
        } else {
            x = points[i + 1].x - points[i].x;
            y = points[i + 1].y - points[i].y;
            z = points[i + 1].z - points[i].z;
        }
        if (i < count - 1) {
            next.x = points[i + 1].x - points[i].x;
            next.y = points[i + 1].y - points[i].y;
            next.z = points[i + 1].z - points[i].z;
        } else {
            next.x = points[i].x - points[i - 1].x;
            next.y = points[i].y - points[i - 1].y;
            next.z = points[i].z - points[i - 1].z;
        }
        l = x * x + y * y + z * z;
        if (0.000001f > l) {
            t.x = x;
            t.y = y;
            t.z = z;
        } else {
            float ratio = (float)sqrt((next.x * next.x + next.y * next.y + next.z * next.z) / l);
            if (ratio > 0.0f) {
                float inv = 1.0f / ratio;
                t.x = inv * next.x + ratio * x;
                t.y = inv * next.y + ratio * y;
                t.z = inv * next.z + ratio * z;
            } else {
                t.x = next.x;
                t.y = next.y;
                t.z = next.z;
            }
        }
        l = t.x * t.x + t.y * t.y + t.z * t.z;
        if (l > 0.0000001f) {
            l = divSqrt(1.0f, l);
            t.x = l * t.x;
            t.y = l * t.y;
            t.z = l * t.z;
        }
        cross(&s, &t, &dword_7B0CC0->unk334);
        l = s.x * s.x + s.y * s.y + s.z * s.z;
        if (l > 0.000001f) {
            l = divSqrt(radius, l);
            s.x = l * s.x;
            s.y = l * s.y;
            s.z = l * s.z;
        }
        {
            float px = s.x;
            px += points[i].x;
            putPos(px, points[i].y + s.y, points[i].z + s.z);
        }
        PUT_COLOUR(c);
        putUV(0.0f, 0.0f);
        putPos(points[i].x - s.x, points[i].y - s.y, points[i].z - s.z);
        PUT_COLOUR(c);
        putUV(0.0f, 1.0f);
        left -= step;
    }
    sub_1D380();
}

void sub_1E690();                                           /* its second argument here is not used */

/* the same of one colour and without a picture */
void sub_56BA0(Vec3 *points, float radius, int colour, int count)
{
    int i, n = count * 2;

    sub_1E690(colour, n);
    sub_1CD90(2, 2, 0, n, texGetId(0));
    for (i = count - 1; i >= 0; i--) {
        int j = i > 0 ? i - 1 : i;
        float x = points[j + 1].x - points[j].x, y = points[j + 1].y - points[j].y, z = points[j + 1].z - points[j].z;
        float sx, sy, sz, l;
        l = (x * x) + (y * y) + (z * z);
        if (l > 0.0000001f) {
            l = divSqrt(1.0f, l);
            x = l * x;
            y = l * y;
            z = l * z;
        }
        sx = (y * dword_7B0CC0->unk334.z) - (z * dword_7B0CC0->unk334.y);
        sy = (z * dword_7B0CC0->unk334.x) - (x * dword_7B0CC0->unk334.z);
        sz = (x * dword_7B0CC0->unk334.y) - (y * dword_7B0CC0->unk334.x);
        l = sx * sx + sy * sy + sz * sz;
        if (l > 0.0000001f) {
            l = divSqrt(1.0f, l);
            sx = l * sx;
            sy = l * sy;
            sz = l * sz;
        }
        sx *= radius;
        sy *= radius;
        sz *= radius;
        putPos(points[i].x + sx, points[i].y + sy, points[i].z + sz);
        putPos(points[i].x - sx, points[i].y - sy, points[i].z - sz);
    }
    sub_1D380();
}

#ifndef SWAP_COLOUR
#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))
#endif

/* a picture that fades towards the top (from inTop, where it is not seen, to inBottom) or towards the bottom (outTop to outBottom) */
void sub_561C0(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, unsigned int colour, float inTop, float inBottom, float outTop,
               float outBottom)
{
    unsigned int rgb = colour & 0xFFFFFF00, alpha = colour & 0xFF;
    unsigned int c0, c1;

    if (inBottom > y0) {
        if (y1 >= inTop) {
            float height = y1 - y0, range = inBottom - inTop, top, bottom, scale, v;
            top = y0 > inTop ? y0 : inTop;
            bottom = inBottom > y1 ? y1 : inBottom;
            scale = 1.0f / height;
            v = ((bottom - y0) * scale) * (v1 - v0) + v0;
            if (range > 0.0f) {
                float inv = 1.0f / range, a = (float)alpha;
                c0 = rgb | (unsigned int)(((top - inTop) * inv) * a);
                c1 = rgb | (unsigned int)(((bottom - inTop) * inv) * a);
                c0 = SWAP_COLOUR(c0);
                c1 = SWAP_COLOUR(c1);
                sub_1BA70(x0, top, x1, bottom, u0, (int)(((top - y0) * scale) * (v1 - v0) + v0), u1, (int)v, c0, c0, c1, c1);
            }
            if (y1 > bottom)
                sub_1B7B0(x0, bottom, x1, y1, u0, (int)v, u1, v1, colour);
        }
    } else if (y1 >= outTop) {
        if (outBottom > y0) {
            float height = y1 - y0, range = outBottom - outTop, top, bottom, scale, v;
            top = y0 > outTop ? y0 : outTop;
            bottom = outBottom > y1 ? y1 : outBottom;
            scale = 1.0f / height;
            v = ((top - y0) * scale) * (v1 - v0) + v0;
            if (range > 0.0f) {
                float inv = 1.0f / range, a = (float)alpha;
                c0 = rgb | (unsigned int)((1.0f - (top - outTop) * inv) * a);
                c1 = rgb | (unsigned int)((1.0f - (bottom - outTop) * inv) * a);
                c0 = SWAP_COLOUR(c0);
                c1 = SWAP_COLOUR(c1);
                sub_1BA70(x0, top, x1, bottom, u0, (int)v, u1, (int)(((bottom - y0) * scale) * (v1 - v0) + v0), c0, c0, c1, c1);
            }
            if (top > y0)
                sub_1B7B0(x0, y0, x1, top, u0, v0, u1, (int)v, colour);
        }
    } else {
        sub_1B7B0(x0, y0, x1, y1, u0, v0, u1, v1, colour);
    }
}

/* the measures of a view of the whole screen */
void sub_55D20(void)
{
    dword_7E71E0 = 0;
    dword_7E71D4 = dword_4E8CF0 - 1;
    dword_7E71E4 = dword_4E8CF0 >> 1;
    dword_7E71EC = dword_4E8CF0;
    dword_7E71DC = dword_4E8CF0 >> 1;
    dword_7E71CC = 0;
    dword_7E71E8 = dword_4E8CF4 - 1;
    dword_7E71D8 = dword_4E8CF4 >> 1;
    dword_7E71C4 = dword_4E8CF4;
    dword_7E71D0 = dword_4E8CF4 >> 1;
}

/* from -1 to 1 to a place on the screen */
void sub_55F00(Vec3 *out, Vec4 *p)
{
    out->x = dword_7E71C8->halfWidth * p->x + dword_7E71C8->cx;
    out->y = (p->y * -dword_7E71C8->halfHeight) + dword_7E71C8->cy;
    out->z = p->z;
}

int sub_56F70(void)
{
    if (dword_6D60A8 == dword_7E3F6C || dword_6D60D8 == 1 || dword_6D60D8 == 3 || dword_6D60D8 == 7 || dword_6D60D8 == 11 || dword_6D60D8 == 12 ||
        dword_6D60D8 == 13 || dword_6D60D8 == 8 || dword_6D60D8 == 9)
        return 1;
    return 0;
}

extern int dword_7E3F98[199][16], dword_6D60B0, dword_6D60AC, dword_6D60B4, dword_6D60C0;
extern float dword_6D60C8, dword_6D60CC;

void sub_56E30(void)
{
    int i;
    for (i = 198; i >= 0; i--)
        dword_7E3F98[i][0] = 0;
    dword_6D60C8 = 1.0f;
    dword_6D60A8 = 0;
    dword_6D60B0 = 0;
    dword_6D60AC = 0;
    dword_6D60B4 = 0;
    dword_6D60CC = 0.0f;
    dword_6D60C0 = 0;
}

/* one tick of a prop with an animation. move 0: only its parts are worked out, no time passes and both slots stay as they were */
void sub_5FDC0(void *p, int move)
{
    Prop *prop = p;
    ObjInst *obj = prop->obj;
    int ticks;
    AnimSlot a, b;
    if (prop->kind == 8 && (S32(PTR(prop, 0x7C), 0x2C) & 4))
        move = 0;
    if ((prop->kind == 0x1000 && !((int (*)(Prop *))sub_35DE60)(prop)) || !move) {
        ticks = dword_4E7944;
        a = obj->slot[0];
        b = obj->slot[1];
        dword_4E7944 = 0;
        dword_4E794C = 0.0f;
        sub_5CEF0(prop);
        dword_4E7944 = ticks;
        dword_4E794C = (float)ticks;
        obj->slot[0] = a;
        obj->slot[1] = b;
    } else {
        sub_5CEF0(prop);
    }
}

void sub_5FEC0(Prop *prop, int move) { sub_5FDC0(prop, move); }

int  sub_17C640();                                          /* uses its first argument only, but the caller pushes the hit too */
int  sub_2A1AE0();                                          /* the same */

/* the animation of a character that is hit; how: 1 not after more than 5 of something */
void sub_5F570(Prop *prop, int how, Damage *hit)
{
    Chr *chr = prop->chr;
    float speed;
    Prop *other;
    if (byte_7DE455 == 10) {
        speed = 1.0f;
    } else {
        speed = 1.5f;
        if (chr->unkB04 > 5 && (how == 1 || chr->unkB04 > 10))
            return;
    }
    if (S32(chr, 0xC6C) & 4)
        return;
    if (g_animFlags[prop->obj->slot[0].index] & 0x10000)
        return;
    if (chr->type48 == 54 || chr->type48 == 98 || chr->unk044 == 2)
        return;
    if (modelIsPlaying(prop, 57) || modelIsPlaying(prop, 58) || sub_174E0(chr, 0x501))
        return;
    if (hit->type == 36) {
        sub_1C8EE0(prop, hit);
        return;
    }
    if (sub_174E0(chr, 0x8000) && objFromId(&chr->unkC08)) {
        sub_17C640(prop, hit);
        return;
    }
    if (sub_D6DD0(chr->unk04A) && !sub_124C70((char *)chr) && byte_7DE455 == 10 && dword_79094C != 100) {
        if (!(g_animFlags[prop->obj->slot[0].index] & 8) && hit->type != 26)
            sub_5F460(prop, 2481, 0.0f, 1.0f);
        return;
    }
    if (sub_D6DC0(chr->unk04A) && byte_7DE455 == 10 && dword_79094C != 100) {
        if (!(g_animFlags[prop->obj->slot[0].index] & 8) && hit->type != 26)
            sub_5F460(prop, 1904, 0.0f, 1.0f);
        return;
    }
    if (chr->unk044 == 1) {
        int side = sub_161B50(prop, hit->direction, 0);
        if ((g_animFlags[prop->obj->slot[0].index] & 8) && prop->obj->slot[0].frame < 0.36f)
            return;
        if (side == 2 && (hit->type == 6 || hit->type == 7)) {
            switch ((int)(randomFloat() * 4.0f + 0.5f)) {
            case 0:
            case 1:
            case 2:
                sub_5F460(prop, 287, 0.0f, 1.4f);
                return;
            case 3:
                sub_5F460(prop, 286, 0.0f, 1.4f);
                return;
            }
        }
        switch ((int)(randomFloat() + 0.5f)) {
        case 0:
            sub_5F460(prop, 284, 0.2f, 1.0f);
            break;
        case 1:
            sub_5F460(prop, 285, 0.2f, 1.0f);
            break;
        }
        return;
    }
    if (hit->type == 6 || hit->type == 7) {
        switch (sub_161B50(prop, hit->direction, 0)) {
        case 2:
            sub_5F460(prop, 68, 0.0f, 1.4f);
            return;
        case 1:
            sub_5F460(prop, 67, 0.0f, 1.4f);
            return;
        case 3:
        case 4:
            other = hit->weapon;
            if (other && (!modelIsPlaying(prop, 68) || modelGetAnimProgress(prop) > 0.1f)) {
                sub_158F80(prop, other, 1);
                sub_5F460(prop, 68, 0.0f, 1.4f);
                return;
            }
            break;
        }
    }
    if ((g_animFlags[prop->obj->slot[0].index] & 8) && prop->obj->slot[0].frame < 0.3333f)
        return;
    if (sub_17510(chr, 0x70000) && sub_2A1AE0(prop, how))
        return;
    if (sub_59E00(prop, 0x80000000000000)) {
        if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1) {
            if (!(int)(randomFloat() + 0.5f))
                sub_5F460(prop, 69, 0.0f, speed);
            else
                sub_5F460(prop, 70, 0.0f, speed);
        } else {
            if (!(int)(randomFloat() + 0.5f))
                sub_5F460(prop, 71, 0.0f, speed);
            else
                sub_5F460(prop, 72, 0.0f, speed);
        }
    } else if (modelIsPlaying(prop, 1540) || modelIsPlaying(prop, 1541) || modelIsPlaying(prop, 1542)) {
        sub_5F460(prop, 60, 0.0f, speed * 1.2f);
    } else if (modelIsPlaying(prop, 1557) || modelIsPlaying(prop, 1558) || modelIsPlaying(prop, 1559)) {
        sub_5F460(prop, 59, 0.0f, speed * 1.2f);
    } else if (!chr->gun[1].prop && !chr->gun[0].prop) {
        if (syncRand() % 3 == 0)
            sub_5F460(prop, 63, 0.0f, speed);
        else
            sub_5F460(prop, 66, 0.0f, speed);
    } else if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1) {
        if (syncRand() % 3 == 0)
            sub_5F460(prop, 61, 0.0f, speed);
        else
            sub_5F460(prop, 64, 0.0f, speed);
    } else {
        if (syncRand() % 3 == 0)
            sub_5F460(prop, 62, 0.0f, speed);
        else
            sub_5F460(prop, 65, 0.0f, speed);
    }
}
