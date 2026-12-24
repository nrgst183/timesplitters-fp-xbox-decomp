/* 0x257900 - 0x25866E: what happens during the cut-scenes of the levels; 0x25B350 */
#include <math.h>
#include <string.h>
#include "j.h"
#include "game.h"
#include "level.h"
#include "actors.h"
#include "maths.h"
#include "model.h"
#include "weapons.h"
#include "effects.h"
#include "rooms.h"
#include "system.h"
#include "propcalls.h"
#include "gamecalls.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* the texts and effects of one cut-scene */
typedef struct SceneList {
    struct Subtitle *texts;     /* 0x00 src/b/cutscene.c */
    int   numTexts;
    CutsceneEffect *effects;    /* 0x08 */
    int   numEffects;
} SceneList;
ASSERT_SIZE(SceneList, 16);

extern SceneList dword_51FF00[20];                          /* by sub_257900 */
extern SceneList dword_520040[24];                          /* by igcs, the scenes that the game draws itself */
extern int dword_78CD58;                                    /* cutscene that is playing */
static TextOverlay *dword_75F5A8;                           /* what kinds 0 and 1 show */
static int   dword_75F5AC;                                  /* the frame at the last call */
static float flt_75F5B0;                                    /* brightness, 0 or 1 */
extern Vec3 dword_5201C0, dword_75F5B4;                     /* place and angles of a flag, level 30 */
extern Vec3 flt_75F5C0;                                     /* place of the tracks at the last call */

void sub_151160(char *text, char *from, char *to);
void sub_1F2560(void);
void sub_1F6620(void);
void bgSetRoomFlags(int room, unsigned short flags);
void fxSetGlobalBrightness(float brightness);

int sub_257900(int level)
{
    switch (level) {
    case 30: return 2;
    case 32: return 3;
    case 45: return 4;
    case 33: return 5;
    case 34: return 6;
    case 35: return 7;
    case 8:  return 8;
    case 37: return 9;
    case 47: return 15;
    case 41: return 16;
    case 19: return 10;
    case 23: return 11;
    case 57: return 12;
    case 16: return 13;
    case 24: return 0;
    case 44: return 1;
    case 40: return 14;
    case 43: return 17;
    case 82: return 19;
    case 36: return 18;
    }
    return -1;
}

float sub_257B20(void)
{
    return flt_75F5B0;
}

/* before the cut-scene of a level is loaded(?): the flag of level 30 */
void sub_257B30(void)
{
    if (dword_79094C == 30)
        sub_A5E40(589);
}

/* the cut-scenes of a level start over */
void sub_257B50(void)
{
    dword_75F5AC = -10;
    dword_75F5A8 = 0;
    flt_75F5B0 = 0.0f;
    if (dword_79094C == 30) {
        sub_128440(1, 589, 0, &dword_5201C0, &dword_75F5B4);
        bgSetRoomFlags(2, 8);
    } else if (dword_79094C == 33 || dword_79094C == 34) {
        sub_1F2560();
    }
}

/* a prop that enters the atmosphere: it glows, and the light goes off behind frame 2899 */
static void sub_257BB0(Cutscene *scene)
{
    int actor = sub_6F5C0("cs_01_reenter_prop.xbr");
    int frame = (int)(scene->unk08 * dword_4D1994);
    Prop *prop;

    flt_75F5B0 = frame <= 2899 ? 1.0f : 0.0f;
    fxSetGlobalBrightness(2.5f);
    if (actor >= 0) {
        prop = scene->actors[actor].prop;
        if (prop) {
            float glow = 0.0f;

            if (frame >= 3430 && frame <= 3800)
                glow = 0.7f;
            if (frame >= 3430 && frame <= 3530)
                glow = (frame - 3430) * 0.01f * 0.7f;
            else if (frame >= 3750 && frame <= 3800)
                glow = (1.0f - (frame - 3750) * 0.02f) * 0.7f;
            sub_94290(prop->obj, 53);
            objSetTint(prop->obj, -1, -1, -1, (unsigned char)(glow * 127.0f));
            sub_942B0(prop->obj, 32);
        }
    }
}

/* the platform fades out, then the whole picture(?) comes and goes */
static void sub_257CD0(Cutscene *scene)
{
    int frame = (int)(scene->unk08 * dword_4D1994);

    if (frame >= 4324 && frame <= 4354) {
        int actor = sub_6F5C0("cs_20_platform_prop.xbr");

        if (actor >= 0) {
            Prop *prop = scene->actors[actor].prop;

            if (prop)
                sub_347EF0(1, 1.0f - (frame - 4324) * (1.0f / 30.0f), scene, 19, prop);
        }
    } else if (frame >= 5731 && frame <= 5751) {
        sub_347FA0((frame - 5731) * 0.05f);
    } else if (frame >= 5752 && frame <= 5772) {
        sub_347FA0(1.0f - (frame - 5752) * 0.05f);
    }
}

/* position and forward direction of an actor of a cutscene at the current frame */
void sub_257DC0(Cutscene *c, CutsceneEffect *e, int actor, int part, Vec3 *pos, Vec3 *dir)
{
    AnimFrame f;
    Quat q;
    float m[16];
    sub_59320(g_animHeaders[g_animIndex[c->actors[actor].anim]], 0, (int)(c->unk08 * dword_4D1994), &f, 1.0f);
    pos->x = f.pos.x;
    pos->y = f.pos.y;
    pos->z = f.pos.z;
    dir->x = 0;
    dir->y = 0;
    dir->z = 1.0f;
    q.x = f.rot.x;
    q.y = f.rot.y;
    q.z = f.rot.z;
    q.w = f.rot.w;
    quatToMatrix(m, &q.x);
    matTransformPoint(m, dir);
}

int sub_257EB0(Cutscene *a, int b, CutsceneEffect *def, int event, int c)
{
    Vec3 pos, dir;
    if (event == 1 || event == 2) {
        sub_257DC0(a, def, b, c, &pos, &dir);
        sub_EFBD0(def->type, 23, &pos, 0, 0, 0, 0, 1);
    }
    return 1;
}

int sub_257F10(Cutscene *c, int actor, CutsceneEffect *e, int event, int part)
{
    Vec3 pos, dir;
    float scale;
    int room;
    if (event == 1 || event == 2) {
        sub_257DC0(c, e, actor, part, &pos, &dir);
        scale = e->seconds;
        room = sub_C3C50(&pos, 0, 0);
        if (!room)
            room = 213;
        sub_EA9C0(e->type, &pos, &dir, scale, c->actors[actor].prop, 0, 0, 0, room, 0, -1, 0);
    }
    return 1;
}

/* the tracks of the vehicle run as fast as it moves */
void sub_257FB0(Cutscene *scene)
{
    char name[64];
    int actor;

    switch (dword_78CD58) {
    case 16:
        strcpy(name, "igcs_14_tracks_prop.raw");
        break;
    case 18:
        strcpy(name, "igcs_16_tracks_prop.raw");
        break;
    case 17:
    case 23:
        strcpy(name, "igcs_15_tracks_prop.raw");
        break;
    }
    sub_151160(name, ".raw", ".xbr");
    actor = sub_6F5C0(name);
    if (actor >= 0) {
        Prop *prop = scene->actors[actor].prop;

        if (prop) {
            float x = prop->obj->mtx[12] - flt_75F5C0.x;
            float y = prop->obj->mtx[13] - flt_75F5C0.y;
            float z = prop->obj->mtx[14] - flt_75F5C0.z;
            float *turn = &F32(prop, 0x7C);                 /* how far the tracks went round, 0 to 1 */
            float way;

            flt_75F5C0.x = prop->obj->mtx[12];
            flt_75F5C0.y = prop->obj->mtx[13];
            flt_75F5C0.z = prop->obj->mtx[14];
            way = (float)sqrt(x * x + y * y + z * z) * (1.0f / dword_4E8CEC) * dword_4E7944 * 6.0f + *turn;
            *turn = way - (float)floor(way);
            if (prop->obj->partAnim || sub_94410(prop->obj)) {
                void *m;

                S32(prop->obj->partAnim, 0x1C) |= 0x8000;
                m = dbAlloc(64);
                sub_153550(m, *turn, 0.0f, 0.0f);
                objSetPartAnim(prop->obj, 0, m);
            }
        }
    }
}

/* the texts and effects of the running cut-scene */
void sub_2581C0(Cutscene *scene)
{
    int frame = (int)(scene->unk08 * dword_4D1994);
    int own = g_gameFlags & 0x200;
    int level = dword_79094C;
    int i, k;

    if (own) {
        dword_6F73B8.effects = dword_520040[dword_78CD58].effects;
        dword_6F73B8.numEffects = dword_520040[dword_78CD58].numEffects;
        dword_7BB204 = dword_520040[dword_78CD58].texts;
        dword_6F73CC = dword_520040[dword_78CD58].numTexts;
    } else {
        int list = sub_257900(level);

        dword_6F73B8.effects = dword_51FF00[list].effects;
        dword_6F73B8.numEffects = dword_51FF00[list].numEffects;
        dword_7BB204 = dword_51FF00[list].texts;
        dword_6F73CC = dword_51FF00[list].numTexts;
    }
    if (level != 33 && level != 34) {
        if (level == 24) {
            sub_257BB0(scene);
            frame -= 2700;
        } else if (level == 5) {
            if (own)
                sub_257FB0(scene);
        } else if (level == 82) {
            sub_257CD0(scene);
        }
    } else {
        sub_1F6620();
    }
    dword_6F73B8.unk00 = 0;
    if (dword_6F73B8.effects) {
        for (i = 0; i < dword_6F73B8.numEffects; i++) {
            CutsceneEffect *effect = &dword_6F73B8.effects[i];
            int actor = effect->actors[0];
            int due = 0;                                    /* 1 it starts, 2 once more, 3 it has just ended */
            int last;

            if (effect->end != 0.0f && effect->every >= 1) {
                if (frame >= effect->start && effect->end >= frame) {
                    last = (int)effect->start;
                    while (effect->every + last <= frame)
                        last += effect->every;
                    if (frame >= last && dword_75F5AC <= last) {
                        if (last >= effect->start && dword_4E7944 + effect->start > last)
                            due = 1;
                        else
                            due = 2;
                    }
                } else if (frame >= effect->start && effect->end >= dword_75F5AC) {
                    due = 3;
                }
            } else {
                last = (int)effect->start;
                if (frame >= last && dword_75F5AC < last)
                    due = 1;
            }

            if (due) {
                switch (effect->kind) {
                case 0:                                     /* a text appears */
                    if (due == 1) {
                        dword_75F5A8 = sub_341850(0, &effect->pos.x, 0.0f, 213, -1.0f);
                        sub_3445E0(dword_75F5A8, (effect->end - effect->start) / dword_4D1994);
                    }
                    break;
                case 1:                                     /* the same at an actor */
                    if (due == 1) {
                        Vec3 pos, dir;

                        sub_257DC0(scene, effect, actor, (int)effect->start, &pos, &dir);
                        dword_75F5A8 = sub_341850(1, &pos.x, 90.0f, 213, -1.0f);
                        sub_3445E0(dword_75F5A8, 1.0f);
                    }
                    break;
                case 2:
                    if (due == 1) {
                        sub_341A10(dword_75F5A8, (effect->end - effect->start) / dword_4D1994);
                        dword_75F5A8 = 0;
                    }
                    break;
                case 9:
                    sub_257EB0(scene, actor, effect, due, (int)effect->start);
                    break;
                case 3:
                    sub_257F10(scene, actor, effect, due, (int)effect->start);
                    break;
                case 4: {
                    float now = (float)frame;
                    int at = -1;

                    for (k = 0; k < effect->numFrames; k++) {
                        if (now >= effect->frames[k] && dword_75F5AC <= effect->frames[k]) {
                            at = (int)now;
                            break;
                        }
                    }
                    if (at != -1)
                        sub_257F10(scene, actor, effect, due, at);
                    break;
                }
                case 5: {                                   /* actors come */
                    float part = (frame - effect->start) / (effect->end - effect->start);
                    int actors[5];

                    actors[0] = actor;
                    actors[1] = effect->actors[1];
                    actors[2] = effect->actors[2];
                    actors[3] = effect->actors[3];
                    actors[4] = effect->actors[4];
                    sub_347DD0(1, MAX(0.0f, MIN(1.0f, part)), scene, actors);
                    break;
                }
                case 6: {                                   /* actors go */
                    float part = 1.0f - (frame - effect->start) / (effect->end - effect->start);
                    int actors[5];

                    actors[0] = actor;
                    actors[1] = effect->actors[1];
                    actors[2] = effect->actors[2];
                    actors[3] = effect->actors[3];
                    actors[4] = effect->actors[4];
                    sub_347DD0(1, MAX(0.0f, MIN(1.0f, part)), scene, actors);
                    break;
                }
                case 7:
                    scene->actors[actor].flags |= 1;
                    break;
                case 8:
                    scene->actors[actor].flags &= ~1;
                    break;
                }
            }
        }
        dword_75F5AC = frame;
    }
}

static __inline float randomFloat(void)
{
    return (float)syncRand() * 2.3283064e-10f;
}

void sub_25B350(Prop **pp)
{
    Prop *p = *pp;
    if (p->chr->fx.flags & 4)
        return;
    switch (p->player->state) {
    case 0x40:
    case 0x200:
    case 0x400:
    case 0x2000:
        return;
    }
    if (randomFloat() > 0.5f)
        sub_5F460(p, 61, 0, 1.0f);
    else
        sub_5F460(p, 64, 0, 1.0f);
}
