#include <string.h>
#include "weapons.h"
#include "effects.h"
#include "game.h"
#include "sound.h"
#include "actors.h"
#include "draw.h"
#include "rooms.h"
#include "maths.h"
#include "physics.h"
#include "random.h"
#include "system.h"
#include "text.h"
#include "../d/projectile.h"
#include "modellight.h"
#include "cpu.h"
#include "scenes.h"
#include "matchvars.h"
#include "animcalls.h"
#include "contact.h"

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* Each character keeps up to 20 ChrHit records in a used list and a free list. */

/* an empty list */
void sub_DB2E0(ChrHits *hits)
{
    int i;
    hits->timer = 0.0f;
    hits->count = 0;
    hits->first = 0;
    hits->free = &hits->hit[0];
    hits->hit[0].prev = 0;
    for (i = 1; i < 20; i++)
        hits->hit[i].prev = &hits->hit[i - 1];
    for (i = 0; i < 19; i++)
        hits->hit[i].next = &hits->hit[i + 1];
    hits->hit[19].next = 0;
}

ChrHit *chrHitsAlloc(ChrHits *h)
{
    if (h->count < 20) {
        ChrHit *first = h->first;
        h->first = h->free;
        h->free = h->free->next;
        if (h->free)
            h->free->prev = 0;
        h->first->next = first;
        h->first->prev = 0;
        if (first)
            first->prev = h->first;
        h->count++;
        return h->first;
    }
    return 0;
}

void chrHitsRemove(ChrHits *h, ChrHit *hit)
{
    ChrHit *oldFree = h->free;
    if (hit->prev)
        hit->prev->next = hit->next;
    else
        h->first = hit->next;
    if (hit->next)
        hit->next->prev = hit->prev;
    h->free = hit;
    hit->prev = 0;
    h->free->next = oldFree;
    oldFree->prev = h->free;
    h->count--;
}

ChrHit *chrHitsAdd(ChrHits *h, Prop *p)
{
    ChrHit *hit = chrHitsAlloc(h);
    Pickup *d = p->pickup;
    int gun;
    hit->prop = p;
    hit->kind = d->kind;
    gun = d->type;
    hit->index = gun;
    hit->info = (int *)&dword_4DDAE8[gun];
    return hit;
}

ChrHit *chrHitsFind(ChrHits *h, int kind, int index)
{
    ChrHit *hit;
    for (hit = h->first; hit; hit = hit->next)
        if (hit->kind == kind && hit->index == index)
            return hit;
    return 0;
}

void chrHitsRemoveKind(ChrHits *h, int kind, int index)
{
    ChrHit *hit;
    for (hit = h->first; hit; hit = hit->next)
        if (hit->kind == kind && hit->index == index) {
            chrHitsRemove(h, hit);
            return;
        }
}

void chrHitsTick(ChrHits *h)
{
    if (h->timer > 0.0f) {
        h->timer -= dword_4E794C * (1.0f / dword_4E8CEC);
        if (h->timer < 0.0f)
            h->timer = 0.0f;
    }
}

typedef struct Slot16 { int unk0, unk4, a, b; } Slot16;
extern Slot16 unk_735780[4];
static int    dword_7357C0;         /* tick of the last cue -106 */
static Vec3   dword_7357C4;         /* and where that was */

#define SOUND_INFO(i) (&((SoundInfo *)off_4CA9B4)[i])

int   modelIsActiveAnim(Prop *model, int anim);
float modelGetAnimFrame(Prop *model);
int   sub_21E60(int sound, float volume, float unk14, Vec3 *pos);
void  sub_2BA090(Vec3 *pos);

void sub_DB520(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        unk_735780[i].a = 0;
        unk_735780[i].b = -1;
    }
    dword_7357C0 = -666;
}


static void chrSoundStop(ChrSound **s)
{
    sub_46570(&(*s)->handle, 1.0f, 0.1f, 0);
    (*s)->unk08 = 0;
    *s = 0;
}

void sub_DB590(Prop *p)
{
    Chr *c = p->data;
    if (c->sound)
        chrSoundStop(&c->sound);
}

/* a lip-sync cue list, 12 bytes, 123 at 0x4DE548, sorted by animation */
typedef struct LipCues { int anim; int cues, count; } LipCues;
extern LipCues dword_4DE548[123];

static __forceinline LipCues *lipCuesFind(int anim)
{
    int lo = 0, hi = 122;
    do {
        int i = (hi + lo) >> 1;
        if (dword_4DE548[i].anim == anim)
            return &dword_4DE548[i];
        if (dword_4DE548[i].anim < anim)
            lo = i + 1;
        else
            hi = i - 1;
    } while (hi >= lo);
    return 0;
}

static __inline ChrSound *chrSoundAlloc(void)
{
    int i;
    for (i = 0; i < 4; i++)
        if (!unk_735780[i].a)
            return (ChrSound *)&unk_735780[i];
    return 0;
}

/* an animation begins: starts its cues */
void sub_DB5E0(Prop *p, int anim)
{
    LipCues *cues = lipCuesFind(anim);
    if (cues) {
        Chr *chr = p->chr;
        if (!chr->sound) {
            chr->sound = chrSoundAlloc();
            if (!chr->sound)
                return;
        }
        chr->sound->unk08 = anim;
        S32(chr->sound, 0) = cues->cues;
        S32(chr->sound, 4) = cues->count;
    }
}

/* shakes the view of every player within a range of a place, less the further away */
static void sub_DB690(Vec3 *pos, float range, float amount)
{
    int i;
    range *= range;
    amount /= range;
    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].controller > -1) {
            Prop *p = g_players[i].prop;
            float x = pos->x - p->pos.x, y = pos->y - p->pos.y, z = pos->z - p->pos.z;
            float d = z * z + y * y + x * x;
            if (range > d) {
                float a = (range - d) * amount;
                if (a > 1.0f)
                    a = 1.0f;
                playerSetShake(&g_players[i], a * 0.5f, a, a * 0.2f);
                g_players[i].unkFBC = 2.75f;
                g_players[i].unkFC0 = MIN(a, 0.9f);
            }
        }
    }
}

/* a while after cue -103: the ground shakes round the prop with that id */
void sub_DB7D0(int id)
{
    if (id) {
        Prop *p = &g_props[(unsigned int)id >> 22];
        if (p->id == id)
            sub_DB690(&p->pos, 15.0f, 0.5f);
    }
}

/* one cue: a sound at the place of the prop, or, below -1, something else. Returns the handle of the sound, or -1 */
static int sub_DBCC0(Prop *p, int sound)
{
    float range = 50.0f, volume = 1.2f;
    int handle = -1;
    if (sound < -1) {
        switch (sound) {
        case -100:
            sub_D82F0(p->chr, 1);
            return -1;
        case -101: {
            Vec3 up;
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            sub_EFBD0(48, 36, &p->pos, &up, 0, 0, 0.0f, 1);
            return -1;
        }
        case -102:
            sub_21E60(syncRand() & 1 ? 1256 : 1257, 4.0f, (syncRand() * 2.3283064e-10f - 0.5f) * 0.2f + 1.0f, &p->pos);
            sub_DB690(&p->pos, 40.0f, 1.25f);
            return -1;
        case -103:
            sub_21E60(1272, 2.0f, (syncRand() * 2.3283064e-10f - 0.5f) * 0.2f + 1.0f, &p->pos);
            sub_1654A0(0, 0.3f, p->id, sub_DB7D0);
            return -1;
        case -105: {
            Vec3 at;
            at.x = (randomFloat() - 0.5f) * 2.0f;
            at.y = (randomFloat() - 0.5f) * 2.0f;
            at.z = (randomFloat() - 0.5f) * 2.0f;
            at.x *= 3.0f;
            at.z *= 3.0f;
            at.x += p->pos.x;
            at.y += p->pos.y;
            at.z += p->pos.z;
            at.x += p->centre.x;
            at.y += p->centre.y;
            at.z += p->centre.z;
            sub_2BA090(&at);
            return -1;
        }
        case -106: {
            Chr *chr = p->chr;
            sub_21C10(325, 25.0f, 1.5f, sub_A5A60(p));
            dword_7357C0 = dword_7DE318;
            dword_7357C4.x = chr->neckPos.x;
            dword_7357C4.y = chr->neckPos.y;
            dword_7357C4.z = chr->neckPos.z;
            return -1;
        }
        case -107:
            if (!dword_75F6EC)
                return -1;
            sound = 5667;
            break;
        case -108:
            sound = 1609;
            range = 10.0f;
            volume = 1.0f;
            break;
        case -109:
            sound = 1610;
            range = 10.0f;
            volume = 1.0f;
            break;
        default:
            return -1;
        }
    }
    switch (p->modelNum) {
    case 1512:
    case 1591:
        volume = 1.5f;
        range = 100.0f;
        break;
    case 1513:
        volume = 2.5f;
        range = 200.0f;
        break;
    }
    if (SOUND_INFO(sound)->flags & 0x10) {
        handle = sub_21D00(sound, range, 1.0f, volume, &p->pos);
    } else if (sub_45310(&p->pos, range)) {
        ObjInst *obj = p->obj;
        float speed = obj->blend > 0.0f ? obj->slot[1].unk34 : obj->slot[0].unk34;
        speed = MAX(0.0f, MIN(speed, 2.0f));
        sub_21D00(sound, range, (speed * 0.5f) + 0.5f, volume, &p->pos);
    }
    return handle;
}

/* the cues of the animation that have come up */
void sub_DC110(Prop *p)
{
    Chr *chr = p->chr;

    if (chr->sound && modelIsActiveAnim(p, chr->sound->unk08)) {
        AnimCue *cue = chr->sound->cues;
        while (modelGetAnimFrame(p) >= cue->frame) {
            if ((p->flags & 1) || p->modelNum == 1522) {
                int handle = sub_DBCC0(p, cue->sound);
                if (handle != -1) {
                    sub_46570(&chr->sound->handle, 1.0f, 0.1f, 0);
                    chr->sound->handle = handle;
                }
            }
            chr->sound->count--;
            if (!chr->sound->count) {
                chrSoundStop(&chr->sound);
                break;
            }
            chr->sound->cues++;
            cue = chr->sound->cues;
        }
    }
}

static __inline void vertex(float x, float y, float z, int colour)
{
    *g_vtxOut = x; g_vtxOut++;
    *g_vtxOut = y; g_vtxOut++;
    *g_vtxOut = z; g_vtxOut++;
    *(int *)g_vtxOut = colour; g_vtxOut++;
}

#define EDGE_COLOUR 0x107F5F5F
#define MIDDLE_COLOUR 0x7F7F5F5F

/* in the tick of cue -106: a light over the whole view that is strongest where the cue was, or an even one when that is not in view */
void sub_DB810(void)
{
    if (dword_7357C0 >= dword_7DE318) {
        Vec3 pos;
        int x, y;

        pos.x = dword_7357C4.x;
        pos.y = dword_7357C4.y;
        pos.z = dword_7357C4.z;
        sub_19D70(2);
        sub_19650(0);
        if (worldToScreenI(&pos.x, &x, &y, 0, 1)) {
            sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 0x5F5F7F10);
            return;
        }
        sub_565D0();
        sub_1CD90(3, 0x82, 0, 12, -1);
        vertex((float)dword_7E71C8->x0, (float)dword_7E71C8->y0, 0.0f, EDGE_COLOUR);
        vertex((float)dword_7E71C8->x1, (float)dword_7E71C8->y0, 0.0f, EDGE_COLOUR);
        vertex((float)x, (float)y, 0.0f, MIDDLE_COLOUR);
        vertex((float)dword_7E71C8->x1, (float)dword_7E71C8->y0, 0.0f, EDGE_COLOUR);
        vertex((float)dword_7E71C8->x1, (float)dword_7E71C8->y1, 0.0f, EDGE_COLOUR);
        vertex((float)x, (float)y, 0.0f, MIDDLE_COLOUR);
        vertex((float)dword_7E71C8->x0, (float)dword_7E71C8->y1, 0.0f, EDGE_COLOUR);
        vertex((float)x, (float)y, 0.0f, MIDDLE_COLOUR);
        vertex((float)dword_7E71C8->x1, (float)dword_7E71C8->y1, 0.0f, EDGE_COLOUR);
        vertex((float)dword_7E71C8->x0, (float)dword_7E71C8->y0, 0.0f, EDGE_COLOUR);
        vertex((float)x, (float)y, 0.0f, MIDDLE_COLOUR);
        vertex((float)dword_7E71C8->x0, (float)dword_7E71C8->y1, 0.0f, EDGE_COLOUR);
        sub_1D380();
        sub_56630();
    }
}
