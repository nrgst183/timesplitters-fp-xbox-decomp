/* level scripts, 0x20C800 - 0x20FFF0 */
#include <stdio.h>
#include <math.h>
#include "cpu.h"
#include "i.h"
#include "level20.h"
#include "../g/scripts.h"
#include "game.h"
#include "text.h"
#include "actors.h"
#include "effects.h"
#include "level.h"
#include "maths.h"
#include "model.h"
#include "random.h"
#include "randomSigned.h"
#include "draw.h"
#include "system.h"
#include "screen.h"
#include "texture.h"
#include "weapons.h"
#include "rooms.h"
#include <string.h>
#include "physics.h"
#include "scenes.h"
#include "menu.h"
#include "shots.h"
#include "sound.h"
#include "hits.h"
#include "menucalls.h"
#include "loadList.h"
#include "rooms.h"
#include "propcalls.h"
#include "uicalls.h"
#include "vertexPut.h"


/* running mission timer: its objective or -1, the tick it began, seconds */
static int   dword_75C094;
static int   dword_75C098;
static float dword_75C09C;
static LevelState20 *dword_75C0A0;
int  sub_265460();
#define ALIGN16(x) (((x) + 15) & ~15)
extern CameraDef dword_505E90;     /* at the big gun */
extern int dword_505F50[5];       /* lengths of the lines of sub_20E860 */

extern int dword_78DB8C;        /* texture of the screen before the camera was shown, -1 none */
extern int dword_78DB90;

extern CsPak dword_505CD8[9], dword_505DB0[9];
void sub_18AB60(void);

static float dword_75C0A4;      /* volume of the shots */

int  sub_665C0(void);
void sub_37A7A0(int);
void sub_20D3A0();
void sub_20DA50();
void sub_20DFA0();
void sub_20E2E0(Prop *prop);
void sub_20F2B0();
void sub_20F6B0();
void sub_20EE40();

/* tell everyone who is down, then end the round */
int sub_20C800(Prop *prop, int msg, Damage *hit)
{
    int result = 0;

    if (msg == 3) {
        char *data = prop->data;
        char text[256];
        int i;

        if (hit->weapon && hit->weapon->player)
            sprintf(text, sub_3D7B0(5701), S32(data, 0x70));
        else
            sprintf(text, sub_3D7B0(5702), S32(data, 0x70));
        for (i = 0; i < sub_1CDAE0(); i++)
            sub_12D350(i, 4, text, 1.6f);
        dword_7DE45C |= 0x10000;
        sub_67450(0);
        result = -2;
    }
    return result;
}

/* fraction of the running timer that is left, -1 without one */
float sub_20C8D0(void)
{
    if (dword_75C094 > -1 && dword_75C09C > 0) {
        float elapsed = (dword_7DE318 - dword_75C098) * (1.0f / dword_4E8CEC);
        return 1.0f - elapsed / dword_75C09C;
    }
    return -1.0f;
}

void sub_20C920(Action *trigger)
{
    ActionDef *def = trigger->def;
    dword_75C094 = def->unk0C;
    dword_75C098 = dword_7DE318;
    dword_75C09C = def->float10;
    sub_227650(dword_75C094, 0);
}

void sub_20C960(void)
{
    sub_2274C0(dword_75C094, 0);
    dword_75C094 = -1;
}

/* a or b at random, or the one there is */
#define PICK_ONE(a, b)                                                              \
    if (!a)                                                                         \
        a = b;                                                                      \
    else if (b && (unsigned int)(syncRand() * (1.0f / 4294967296.0f) + 0.5f) == 1)  \
        a = b

void sub_20C980(void)
{
    dword_75C0A0 = memAlloc(ALIGN16(sizeof(LevelState20)), 1);
    sub_A5E40(929);
    sub_A5E40(947);
    sub_A5E40(931);
    sub_A5E40(936);
    sub_A5E40(932);
    sub_A5E40(1861);
    sub_45590(129);
    sub_45590(3376);
    sub_45590(1585);
    sub_18A950();
    sub_45590(1609);
    sub_45590(1610);
    sub_F4830(30);
}

/* start of the level: its state, the scenes, path nodes, objectives and effects; nothing in a game with flag 0x40 */
void sub_20CA10(void)
{
    Vec3 scale = { 0.0f, 0.0f, 7.5f };
    Vec3 pos, dir;
    Prop *room;

    if (!(g_gameFlags & 0x40)) {
        dword_78DB90 = 1;
        dword_78DB8C = -1;
        memset(dword_75C0A0, 0, sizeof(LevelState20));
        dword_75C0A0->hallSound = -1;
        dword_75C0A0->alarmSounds[0] = -1;
        dword_75C0A0->alarmSounds[1] = -1;
        dword_75C0A0->sound = -1;
        dword_75C0A0->humSounds[0] = -1;
        dword_75C0A0->humSounds[1] = -1;
        dword_75C0A0->humSounds[2] = -1;
        if (g_players[0].prop)
            sub_A7070(g_players[0].prop, 1539);
        if (g_numPlayers > 1 && g_players[1].prop)
            sub_A7070(g_players[1].prop, 1537);
        sub_616D0(0, dword_505CD8, 9);
        sub_616D0(1, dword_505DB0, 9);
        sub_61720(dword_505CD8, dword_505DB0);
        sub_18AB60();
        sub_36CEA0(2);
        emitterHandleInit(&dword_75C0A0->emitter);
        dword_75C094 = -1;
        g_pathNodes[sub_9CC40(1360)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1367)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1366)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1364)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1362)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1373)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1375)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1370)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1378)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1380)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1443)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1441)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1449)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1453)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1656)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1310)].flags |= 0x20000;
        sub_227850(11, 0, 2, 2, 2);
        sub_227850(7, 0, 2, 2, 2);
        sub_227850(8, 0, 2, 2, 2);
        sub_227850(9, 0, 2, 2, 2);
        sub_227850(10, 0, 2, 2, 2);
        sub_227850(13, 0, 2, 2, 2);
        emitterDefInit(&dword_75C0A0->emitters[0], 0, 0, 1, 1.2f, 809, 0, 1.0f);
        sub_111680(0x4F0000FF, 0x4F0000FF, 0x202020FF, 1.0f, 0.0f, 0.0f, 0.8f);
        sub_111860(0.0f, 6.2831855f, 0.31415927f, 0.15707964f);
        sub_1117F0(0.0f, 0.01f, 3.5f, 0.0f, 1.0f, 3.5f);
        sub_111920(0.0f, 0.8f, 9.8f, 0.78f);
        particleDefInit(&dword_75C0A0->particles[0], (int)&dword_75C0A0->emitters[0], 0, 0x4200000, 2.5f, 0.12f, 0.3f);
        sub_111510(35.0f, 0.0f, 125.0f, 0.0f);
        sub_1114F0(35.0f, 0.0f);
        pos.x = -79.15f;
        pos.y = 10.68f;
        pos.z = 51.22f;
        dir.x = 0.0f;
        dir.y = -1.0f;
        dir.z = 0.0f;
        sub_111AE0(0, dword_75C0A0->particles, 0, &pos, &dir);
        pos.x = -84.42f;
        sub_111AE0(0, dword_75C0A0->particles, 0, &pos, &dir);
        pos.x = -71.55f;
        pos.y = 10.68f;
        pos.z = 43.58f;
        sub_111AE0(0, dword_75C0A0->particles, 0, &pos, &dir);
        pos.z = 38.26f;
        sub_111AE0(0, dword_75C0A0->particles, 0, &pos, &dir);
        pos.x = -92.0f;
        pos.y = 10.68f;
        pos.z = 43.58f;
        sub_111AE0(0, dword_75C0A0->particles, 0, &pos, &dir);
        pos.z = 38.26f;
        sub_111AE0(0, dword_75C0A0->particles, 0, &pos, &dir);
        emitterDefInit(&dword_75C0A0->emitters[1], 0, 0, 3, 0.15f, 850, 0, 1.0f);
        sub_111680(0x3F3F4FFF, 0x3F3F4FFF, 0xF0F0FFF, 1.0f, 0.0f, 0.0f, 0.5f);
        sub_111860(0.0f, 6.2831855f, 0.31415927f, 0.15707964f);
        sub_1117F0(0.1f, 0.01f, 0.05f, 0.0f, 1.0f, 0.05f);
        sub_111920(0.0f, 0.8f, 9.8f, 0.78f);
        sub_111960(10.0f);
        particleDefInit(&dword_75C0A0->particles[1], (int)&dword_75C0A0->emitters[1], 0, 0x200001, 2.5f, 0.5f, 0.05f);
        sub_111510(5.0f, 0.0f, 100.0f, 0.0f);
        sub_1114F0(5.0f, 0.0f);
        emitterDefInit(&dword_75C0A0->emitters[2], 0, 1, 1, 1.0f, 809, 0, 1.0f);
        sub_111680(0x606F60FF, 0x606F60FF, 0x101010FF, 1.0f, 0.0f, 0.0f, 0.8f);
        sub_111860(0.0f, 6.2831855f, 0.31415927f, 0.15707964f);
        sub_1117F0(0.0f, 0.01f, 1.5f, 0.0f, 1.0f, 1.5f);
        sub_111920(0.0f, 0.8f, 9.8f, 0.78f);
        particleDefInit(&dword_75C0A0->particles[2], (int)&dword_75C0A0->emitters[2], 3, 0x4200006, 1.5f, 0.4f, 0.3f);
        sub_111510(5.0f, 0.0f, 400.0f, 0.0f);
        sub_1114F0(5.0f, 0.0f);
        particleDefSetScale(&scale);
        room = bgGetRoomObj(15);
        if (room)
            ownerDisableEmitters(room);
    }
}

/* one of two props, by the objectives that are done */
Prop *sub_20D1F0(void)
{
    Prop *a = 0;
    Prop *b;

    if (!sub_2273C0(7)) {
        a = propFindByName('1CZ2');
        b = propFindByName('1CZ4');
        PICK_ONE(a, b);
    } else if (!sub_2273C0(8)) {
        a = g_players[0].prop;
        b = propFindByName('2CZ4');
        PICK_ONE(a, b);
    } else if (!sub_2273C0(9)) {
        a = propFindByName('3CZ2');
        b = propFindByName('4CZ4');
        PICK_ONE(a, b);
    } else if (!sub_2273C0(10)) {
        a = propFindByName('4CZ2');
        b = propFindByName('4CZ4');
        PICK_ONE(a, b);
    }
    return a;
}

/* move the offset of the first matrix into the position of the prop */
void sub_20D330(Prop *prop)
{
    ObjInst *obj;

    sub_5CEF0(prop);
    obj = prop->obj;
    prop->pos.x = obj->mtx[12];
    prop->pos.y = obj->mtx[13];
    prop->pos.z = obj->mtx[14];
    prop->obj->mtx[12] = 0.0f;
    prop->obj->mtx[13] = 0.0f;
    prop->obj->mtx[14] = 0.0f;
}

#define TEX_WIDTH(id) (g_texTable->info[id].width)

/* picture of a screen: the camera's, a grid of five by three and a tint */
void sub_20D3B0(void)
{
    int stepX = dword_7E71C8->width / 5;
    int stepY = dword_7E71C8->height / 3;
    int w, h;
    int x, y, i, j;

    sub_1ED60(1);
    sub_19D70(1);
    sub_19650(0);
    if (dword_78DB8C != -1 && dword_78DB90) {
        sub_1ED50(dword_78DB8C);
        sub_1F090(0, 0, dword_7E71C8->width, dword_7E71C8->height, 0, 0,
                  TEX_WIDTH(dword_78DB8C) << 4, TEX_WIDTH(dword_78DB8C) << 4, 0x7F7F7F7F);
    }
    sub_1ED50(texGetId(27));
    w = TEX_WIDTH(texGetId(27));
    h = TEX_WIDTH(texGetId(27));
    sub_1ED60(3);
    sub_19D70(1);
    sub_19650(0);
    w <<= 4;
    h <<= 4;
    x = 0;
    for (i = 0; i < 5; i++) {
        int right = x + stepX;

        y = 0;
        for (j = 0; j < 3; j++) {
            sub_1F090(x, y, right, y + stepY, 0, 0, w, h, 0x0808087F);
            y += stepY;
        }
        x = right;
    }
    sub_1ED60(1);
    sub_19D70(2);
    sub_1EFB0(0, 0, dword_7E71C8->width, dword_7E71C8->height, 0x7F6F000F);
}

/* show a character through a camera on a screen, or a fixed place while he is not there */
void sub_20D550(Prop *prop)
{
    dword_78DB90 = 1;
    if (!sub_A5AB0(prop) || !sub_665C0()) {
        Prop *who = sub_15BA10('FRAK');

        dword_78DB90 = 0;
        if (who && who->chr && who->chr->step) {
            dword_4DCB10[9].flags |= 0xA00;
            sub_CC170(&dword_4DCB10[9], 5.0f * (1.0f / dword_4E8CEC), who);
            sub_C9BE0(0, 0x440000);
            sub_37A7A0(0);
            sub_C9C00(sub_20D3A0);
        } else {
            Prop *other = sub_163730('CRWM');
            CameraDef *camera = sub_C6100('CRWM');

            if (camera) {
                camera->flags |= 0xA00;
                sub_CEED0(camera, 5.0f * (1.0f / dword_4E8CEC));
                sub_C9BE0(0, 0x440000);
                sub_C9C00(sub_20D3B0);
            }
            if (!other)
                dword_78DB90 = 1;
        }
        if (sub_C9BB0()) {
            ObjPartTex *tex = objMakePartTex(prop->obj);

            if (prop->modelNum == 957)
                dword_78DB8C = tex[1].a;
            else
                dword_78DB8C = tex[0].a;
            if (prop->modelNum == 957) {
                sub_942B0(prop->obj, 0x80);
                objSetTint(prop->obj, 14, 0, -1, 0);
                tex[1].a = sub_C9B50();
            } else {
                tex[0].a = sub_C9B50();
            }
        }
    }
}

void sub_20D700(Prop *prop)
{
    float *data = prop->data;
    int n = prop->obj->model->numMatrices;
    Vec3 v;
    float m[16];

    sub_5CEF0(prop);
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = data[1];
    matRotateVec(prop->obj->mtx, &v);
    sub_153550(m, v.x, v.y, v.z);
    while (n--)
        matMul(prop->obj->mtx + n * 16, prop->obj->mtx + n * 16, m);
}

void sub_20D7D0(void)
{
    if (dword_75C0A0->sound >= 0) {
        sub_45460(dword_75C0A0->sound);
        dword_75C0A0->sound = -1;
    }
    dword_75C0A0->climb = 0.0f;
}

/* 0 beside the player, 1 from 5 away */
static __forceinline float distanceTo(Prop *prop, Player *player)
{
    float z = prop->pos.z - player->unk0B0;
    float x = prop->pos.x - player->unk0A8;
    float d = (x * x + z * z) * 0.04f;

    return MAX(0.0f, MIN(1.0f, d));
}

/* a lever that goes up and down on the left or on the right */
void sub_20D810(Prop *prop)
{
    float side = prop->name == 'SLVE' ? -1.0f : 1.0f;
    float phase = prop->state * 6.2831855f;
    float slow = cosineOf(phase / (dword_4E8CEC * 5.0f));
    float fast = cosineOf(phase / (dword_4E8CEC * 2.0f));

    prop->state += dword_4E7944;
    prop->timer = (fast * 0.3926991f - 0.34906587f) * side;
    prop->pos.x = (slow + 1.0f) * side * 0.36666667f + prop->unk0A8.x;
    if (!sub_2273C0(4)) {
        prop->unk0D0 = distanceTo(prop, &g_players[0]);
        if (byte_7DE455 == 10 && g_numPlayers > 1)
            prop->unk0D0 = MIN(prop->unk0D0, distanceTo(prop, &g_players[1]));
    } else {
        prop->unk0D0 = 1.0f;
    }
}

void sub_20E430(Action *action)
{
    if (action->def->unk0C) {
        Vec3 pos, dir;

        pos.x = -121.5f;
        pos.y = 3.67f;
        pos.z = 15.3f;
        dir.x = 0.0f;
        dir.y = -1.0f;
        dir.z = 0.0f;
        if (emitterValid(dword_75C0A0->emitter))
            emitterRelease(dword_75C0A0->emitter);
        sub_111AE0(&dword_75C0A0->emitter, &dword_75C0A0->particles[2], 0, &pos, &dir);
        dword_75C0A0->humGoal = 1.0f;
    } else {
        if (emitterValid(dword_75C0A0->emitter))
            emitterDisable(dword_75C0A0->emitter);
        dword_75C0A0->humGoal = 0.0f;
    }
}

void sub_20E540(Prop *prop)
{
    prop->unk0C8 += dword_4E794C * (1.0f / dword_4E8CEC) * 720.0f;
    if (sub_468A0(&prop->sound22C, &prop->pos, 1607, 1.3f, 25.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

/* a valve: opens and closes, with a jet of the same strength */
void sub_20E5F0(Prop *prop)
{
    Emitter **jet = prop->data;
    Vec3 *pos = sub_877C0(prop->roomNum, prop->setup->node);

    switch (prop->state) {
    case 0:
        approachValue(&prop->unk0D0, 50.0f, dword_4E794C * (1.0f / dword_4E8CEC) * 50.0f);
        if (emitterValid(*jet)) {
            sub_10EB90(*jet, prop->unk0D0 * 0.02f);
            sub_10EB10(*jet, prop->unk0D0 * 0.02f, 1.0f);
        } else {
            Vec3 dir;

            dir.x = 0.0f;
            dir.y = -1.0f;
            dir.z = 0.0f;
            sub_111AE0(jet, &dword_75C0A0->particles[1], 0, pos, &dir);
        }
        break;
    case 1:
        approachValue(&prop->unk0D0, 0.0f, dword_4E794C * (1.0f / dword_4E8CEC) * 50.0f);
        if (emitterValid(*jet)) {
            sub_10EB90(*jet, prop->unk0D0 * 0.02f);
            sub_10EB10(*jet, prop->unk0D0 * 0.02f, 1.0f);
        }
        break;
    }
    if (sub_468A0(&prop->sound22C, &prop->pos, 3068, prop->unk0D0 * 0.02f, 10.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
    prop->heading = prop->setup->rot.y - prop->unk0D0;
}

#define RANDOM (syncRand() * 2.3283064e-10f)

#define DISTANCE_SQ(a, b) (((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y) + ((a).z - (b).z) * ((a).z - (b).z))

#define SINE(x)   dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) >> 16) | ((c) & 0xFF0000)) >> 8))
#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }


/* sine and cosine from the table */
static __inline float sine(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[(int)(angle + 0.5f) & 0x7FF];
}

static __inline float cosine(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[((int)(angle + 0.5f) + 512) & 0x7FF];
}

/* where line n of the beam ends: 3 below the lamp, the lines 0.12 apart, turned by angle */
static __inline void beamEnd(Vec3 *to, Vec3 *from, float angle, float n)
{
    to->y = (cosine(angle + 1.5707964f) * n * 0.12f) - (cosine(angle) * 3.0f) + from->y;
    to->x = (sine(angle + 1.5707964f) * n * 0.12f) - (sine(angle) * 3.0f) + from->x;
    to->z = from->z;
}

/* the beam of a lamp that swings: 21 thin lines and a triangle */
void sub_20DA50(Prop *prop)
{
    float angle = prop->timer;
    float time = sub_153890();
    float on = prop->unk0D0;
    float off = 1.0f - on;
    unsigned int colour = ((((unsigned int)(off * 127.0f + on * 63.0f) << 8 | (unsigned int)(on * 127.0f + off * 15.0f) & 0xFF) << 8)
                           | (unsigned int)(on * 63.0f + off * 15.0f) & 0xFF) << 8;
    int n, i;
    float time2;
    unsigned int bright;

    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    for (n = 0; n < 1; n++) {
        Vec3 from, to;

        from.x = prop->pos.x + prop->centre.x;
        from.y = prop->centre.y + prop->pos.y;
        from.z = prop->pos.z + prop->centre.z;
        if (n == 1) {
            from.x = 2.2f - (from.x - prop->unk0A8.x) + prop->unk0A8.x;
            angle = 0.0f - angle;
        }
        sub_1ED60(1);
        sub_19D70(2);
        sub_19650(2);
        time2 = sub_153890() * (1.0f / dword_4E8CEC) * 0.25f;
        for (i = -10; i < 11; i++) {
            int flicker = syncRand() & 0x1F;

            beamEnd(&to, &from, angle, i);
            sub_1FE920(from.x, from.y, from.z, to.x, to.y, to.z, colour | (flicker + 79), 0);
        }
        bright = colour | 0x2F;
        sub_1CD90(2, 146, 0, 3, texGetId(808));
        putVec(&from);
        PUT_INT(SWAP_COLOUR(bright));
        putUV(((from.x - prop->unk0A8.x) + time2 * 0.25f) * 0.5f, time2 * 0.5f);
        putVec(&to);
        PUT_INT(SWAP_COLOUR(colour));
        putUV(((to.x - prop->unk0A8.x) + time2 * 0.25f) * 0.5f, ((to.y - prop->unk0A8.y) + time2) * 0.5f);
        to.y = from.y - (cosine(angle + 1.5707964f) * (10.0f * 0.12f) + cosine(angle) * 3.0f);
        to.x = from.x - (sine(angle) * 3.0f + sine(angle + 1.5707964f) * (10.0f * 0.12f));
        putVec(&to);
        PUT_INT(SWAP_COLOUR(colour));
        putUV(((to.x - prop->unk0A8.x) + time2 * 0.25f) * 0.5f, ((to.y - prop->unk0A8.y) + time2) * 0.5f);
        sub_1D380();
    }
}

/* the points of light that sub_20E2E0 draws: they fly about in a box and are bright near the camera */
void sub_20DFA0(Prop *prop)
{
    if (prop->obj->shownParts & 1) {
        Spots20 *s = &dword_75C0A0->spots;
        int i, k;

        if (!s->made) {
            s->lo.x = -71.2f;
            s->lo.y = 6.94f;
            s->lo.z = 8.03f;
            s->hi.x = -68.6f;
            s->hi.y = 9.73f;
            s->hi.z = 15.1f;
            for (i = 0; i < 20; i++) {
                s->spots[i].pos.x = sub_153BD0() * (s->hi.x - s->lo.x) + s->lo.x;
                s->spots[i].pos.y = sub_153BD0() * (s->hi.y - s->lo.y) + s->lo.y;
                s->spots[i].pos.z = sub_153BD0() * (s->hi.z - s->lo.z) + s->lo.z;
                s->spots[i].speed.x = randomSigned();
                s->spots[i].speed.y = randomSigned();
                s->spots[i].speed.z = randomSigned();
                s->spots[i].speed.x *= 4.0f;
                s->spots[i].speed.y *= 4.0f;
                s->spots[i].speed.z *= 4.0f;
                *(int *)s->spots[i].colour = 0x7F5F5F7F;
            }
            s->made = 1;
            s->count = 0;
        } else {
            s->count = 0;
            for (i = 0; i < 20; i++) {
                unsigned int colour;
                float dist;

                s->spots[i].pos.x += ((1.0f / dword_4E8CEC) * dword_4E794C) * s->spots[i].speed.x;
                s->spots[i].pos.y += ((1.0f / dword_4E8CEC) * dword_4E794C) * s->spots[i].speed.y;
                s->spots[i].pos.z += ((1.0f / dword_4E8CEC) * dword_4E794C) * s->spots[i].speed.z;
                for (k = 0; k < 3; k++)
                    if ((&s->spots[i].pos.x)[k] > (&s->hi.x)[k] || (&s->spots[i].pos.x)[k] < (&s->lo.x)[k])
                        (&s->spots[i].speed.x)[k] = 0.0f - (&s->spots[i].speed.x)[k];
                dist = DISTANCE_SQ(s->spots[i].pos, dword_7B0CC0->unk27C) * 0.25f;
                colour = ((unsigned int)((1.0f - MAX(0.0f, MIN(1.0f, dist))) * 127.0f) & 0xFF) | 0x7F0F0F00;
                *(int *)s->spots[i].colour = colour;
                if (colour & 0x7F)
                    s->count++;
            }
        }
    }
}

/* draw the twenty points of light, while the first part of the prop is shown */
void sub_20E2E0(Prop *prop)
{
    if (prop->obj->shownParts & 1) {
        Spots20 *spots = &dword_75C0A0->spots;

        if (spots->count) {
            int oldFilter = sub_19D70(2);
            int oldBlend = sub_19650(2);
            int i;

            sub_1D3E0(spots->count * 4, texGetId(653), ((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458),
                      dword_7B0CC0->unk268 * 2.0f, 0.0f, 0, 0, 1);
            for (i = 0; i < 20; i++) {
                unsigned char *c = spots->spots[i].colour;

                if (c[0] & 0x7F)
                    sub_1D5F0(spots->spots[i].pos.x, spots->spots[i].pos.y, spots->spots[i].pos.z, (((((*(int *)&c[0] << 8) | c[1]) << 8) | c[2]) << 8) | c[3], dword_7B0CC0->unk268 * 2.0f, 0.0f, 0.0f);
            }
            sub_1D380();
            sub_19D70(oldFilter);
            sub_19650(oldBlend);
        }
    }
}

void sub_20E830(Prop *prop)
{
    ObjInst *obj = prop->obj;
    if (obj->shownParts == 1) {
        ObjPartTex *p = objMakePartTex(obj);
        p[7].a = dword_75C0A0->texture;
    }
}

/* the picture of a monitor, 64 by 64: lines that run up, four kinds of 40 lines each.
   One x for the edge of the bar and the place of the stripe: nothing in the original shows it but the order of one sum, step + x (0x20E996) */
void sub_20E860(Prop *prop)
{
    if (prop->obj->shownParts == 1 && dword_7DE318 != dword_75C0A0->drawn) {
        int y = 1;
        int row = (int)(sub_153890() * (1.0f / dword_4E8CEC) * 20.0f);

        sub_1ED60(2);
        sub_19D70(1);
        sub_1EFB0(0, 0, 64, 64, 0x7F);
        sub_1ED60(1);
        sub_1ED50(texGetId(822));
        do {
            int x = dword_505F50[row % 5];              /* right edge of a bar, or the place of a stripe */
            int line = row % 40;
            int kind = row / 40 % 4;
            int v = row * 16 + 8;

            if (kind == 0) {
                if (line > 1)
                    sub_1F090(0, y, x, y + 2, 0, v, x * 16, v, 0x7F7F7F);
            } else if ((kind == 1 || kind == 3) && line > 1) {
                int step = 5;

                if (kind == 3)
                    step = 2;
                for (x = step; x < 64; x += step * 2)
                    sub_1F090(x, y, x + step, y + 2, x * 16, v, (x + step) * 16, v, 0x7F1F7F);
            } else if (kind == 2 && row % 2) {
                x = line / 2 * 64 / 20;
                sub_1F090(0, y, x, y + 2, 0, v, x * 16, v, 0x7F00007F);
            }
            y = (int)(y + 3.0f);
            row++;
        } while (y < 64);
        dword_75C0A0->drawn = dword_7DE318;
        sub_18950(dword_75C0A0->texture);
    }
}

/* the prop with this id; the id is cleared when it is gone */
static __inline Prop *propFromId(unsigned int *id)
{
    unsigned int n = *id;
    Prop *prop;

    if (n == 0)
        return 0;
    prop = &g_props[n >> 22];
    if (prop->id != n) {
        *id = 0;
        return 0;
    }
    return prop;
}

static __inline float absF(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float signOf(float x)
{
    int bits = *(int *)&x & 0x80000000 | 0x3F800000;
    return *(float *)&bits;
}

static __forceinline void normalize(Vec3 *v)
{
    float lenSq = v->z * v->z + v->y * v->y + v->x * v->x;

    if (lenSq > 0.0000001f) {
        float s = divSqrt(1.0f, lenSq);

        v->x = s * v->x;
        v->y = s * v->y;
        v->z = s * v->z;
    }
}

/* what happens at certain frames of the animations of this level */
void sub_20EA60(void)
{
    Prop *who = sub_15BA10('IGTS');
    Chr *chr;

    if (who && sub_61570(who, 1) && modelGetAnimSlot(who)->anim == 1851) {
        Chr *data = who->chr;

        data->unk094 = 58;
        data->unk54C[0] = 0;
    }
    chr = sub_277FE0();
    if (chr) {
        Prop *prop = chr->prop;

        if (prop) {
            if (modelIsPlaying(prop, 1839) && sub_61570(prop, 1)) {
                chr->unk094 = 0;
                chr->unk54C[8] = 0;
            }
            if (modelIsPlaying(prop, 1845) && sub_61570(prop, 1)) {
                chr->unk094 = 8;
                chr->unk54C[0] = 0;
                sub_1BA220(chr, 1, 1000);
            }
            if (modelIsPlaying(prop, 1875)) {
                if (sub_61570(prop, 1)) {
                    chr->unk094 = 65;
                    chr->unk54C[0] = 0;
                    chr->unk54C[65] = 1;
                }
                if (sub_61570(prop, 0x4000)) {
                    Vec3 dir;

                    dir.x = ((sub_153BD0() * 2.0f) - 1.0f) * 0.2f;
                    dir.y = 1.0f;
                    dir.z = ((sub_153BD0() * 2.0f) - 1.0f) * 0.2f;
                    normalize(&dir);
                    sub_345B60(0, 0, 0, &chr->gun[1].prop->pos, &dir);
                }
                if (sub_61570(prop, 2)) {
                    chr->unk094 = 0;
                    chr->unk54C[65] = 0;
                }
            }
        }
    }
    who = sub_163730('CSCZ');
    if (who) {
        if (modelGetAnimSlot(who)->anim == 1910) {
            if (sub_61570(who, 1)) {
                Prop *ornament = propFindByName('ORN2');

                sub_C1360(ornament, dword_7B0C7C->prop);
            } else if (sub_61570(who, 2)) {
                Chr *user = dword_7B0C7C->prop->chr;
                Chr *data = who->chr;

                sub_1BA220(user, 33, 20);
                sub_1BFCA0(user, 58);
                data->unk094 = 58;
                data->unk54C[0] = 0;
            }
        }
        if (sub_61570(who, 0x2000) && modelGetAnimSlot(who)->anim == 1910)
            who->flags |= 0x1000000;
    }
    who = sub_163730('CRW1');
    if (who && modelGetAnimSlot(who)->anim == 1812) {
        sub_124C90(&who->chr->fx);
        if (sub_61570(who, 1))
            sub_18AC60('NNH1');
        else if (sub_61570(who, 2))
            sub_18AC60('NNH4');
        else if (sub_61570(who, 4))
            sub_18AC60('NNH3');
        else if (sub_61570(who, 8))
            sub_18AC60('NNH2');
        else if (sub_61570(who, 0x10))
            sub_18AC80('SM1G');
    }
}


static __inline float clampF(float x, float lo, float hi)
{
    return lo > (x > hi ? hi : x) ? lo : (x > hi ? hi : x);
}

/* the camera of a player at the big gun; it also reads his controls */
void sub_20EE40(CameraDef *camera, Player *player)
{
    Prop *cannon = propFindByName('PINC');
    Machine20 *machine = &dword_75C0A0->machine;
    float turn = -sub_42AE0(player->num, 4, 4, 8);
    float m[16];
    Vec3 pos;

    if (!machine->turning && absF(turn) > 0.05f) {
        SoundRequest request;
        float angle;

        sub_45390(&request);
        request.hasPos = 1;
        request.id = 1595;
        request.pos.x = -30.06184f;
        request.pos.y = -0.84852f;
        request.pos.z = -32.33202f;
        sub_45820(&request);
        angle = signOf(turn) * 1.5707964f + machine->angle;
        machine->angle = angle - ((float)floor((angle - -3.1415927f) * (1.0f / 6.2831855f))) * 6.2831855f;
        machine->turning = 1;
    }
    if (dword_4E7944) {
        float step = (1.0f / dword_4E8CEC) * dword_4E794C;
        float reach = step * 0.8f;
        float before = machine->height;
        float climb, change;

        if (machine->state == 0)
            climb = -sub_42AE0(player->num, 1, 2, 1);
        else
            climb = 0.0f;
        machine->fire = sub_42760(player->num) & dword_7B0C7C->controls.button[2];
        machine->aimX += climb * step * 0.03f;
        machine->aimY += climb * step * 0.03f;
        machine->aimX = clampF(machine->aimX, -1.0f, 1.0f);
        machine->aimY = clampF(machine->aimY, -1.0f, 1.0f);
        approachValue(&dword_75C0A0->climb, climb, step * 2.0f);
        machine->height += dword_75C0A0->climb * reach;
        machine->height = clampF(machine->height, -0.74f, 1.12f);
        change = absF((machine->height - before) / reach);
        sub_468A0(&dword_75C0A0->sound, &cannon->pos, 1596, (float)sqrt(change) * 0.75f, 50.0f, (change + 1.0f) * 0.5f, 1);
    }
    sub_A14B0((Mtx *)m, cannon, 1, 0);
    pos.x = cannon->obj->mtx[12];
    pos.y = cannon->obj->mtx[13];
    pos.z = cannon->obj->mtx[14];
    pos.y += machine->recoil;
    matTransformPoint(m, &pos);
    camera->pos.x = pos.x + 2.5f;
    camera->pos.y = pos.y;
    camera->pos.z = pos.z - 6.0f;
    camera->rot.x = machine->aimX * 0.3f - 0.5f;
    camera->rot.y = machine->aimY * 0.1f - 0.8f;
    camera->rot.z = 3.0f;
    {
        float lenSq = camera->rot.x * camera->rot.x + camera->rot.y * camera->rot.y + camera->rot.z * camera->rot.z;

        if (lenSq > 0.0000001f) {
            float s = divSqrt(1.0f, lenSq);

            camera->rot.x *= s;
            camera->rot.y *= s;
            camera->rot.z *= s;
        }
    }
}

/* the gun of the machine: winds up, fires while the button is held, winds down */
void sub_20F2B0(Prop *prop)
{
    Machine20 *machine = prop->data;
    float step = (1.0f / dword_4E8CEC) * dword_4E794C;

    dword_75C0A4 *= 0.8f;
    switch (machine->state) {
    case 0:
        if (machine->fire) {
            machine->state = 1;
            sub_5F460(prop, 1799, 0.33f, 1.66f);
        }
        break;
    case 1:
        if (!machine->fire) {
            machine->state = 2;
            sub_5F460(prop, 1800, 0.33f, 1.66f);
            sub_217B0(1604, &prop->pos);
        } else {
            if (modelIsPlaying(prop, 1802)) {
                Vec3 from, dir, pos, normal;
                Damage hit;
                float m[16];
                Prop *target;

                dword_75C0A4 += 0.2f;
                from.x = 0.1f;
                from.y = 0.0f;
                from.z = 0.0f;
                dir.x = prop->obj->mtx[128] * -0.4f;
                dir.y = prop->obj->mtx[129] * -0.4f;
                dir.z = prop->obj->mtx[130] * -0.4f;
                matTransformPoint(prop->obj->mtx + 8 * 16, &from);
                sub_A14B0((Mtx *)m, prop, 1, 0);
                matTransformPoint(m, &from);
                matRotateVec(m, &dir);
                target = sub_88C60(prop->roomNum, &from, &dir, 0, &pos, &normal, 0, 0x2000070, 0, 0);
                if (target) {
                    sub_B91F0(&hit);
                    hit.amount = 0.15f;
                    hit.target = target;
                    hit.position = &pos;
                    hit.unk2C = &normal;
                    hit.attacker = prop;
                    hit.weapon = g_players[0].prop;
                    hit.unk24 = 2;
                    hit.type = 4;
                    sub_BB6C0(&hit);
                    sub_2274C0(13, 0.0f);
                }
            } else if (modelIsPlaying(prop, 1801)) {
                if (sub_59DD0(prop->obj))
                    sub_5F460(prop, 1802, 0.33f, 1.66f);
            } else if (modelIsPlaying(prop, 1799) && sub_59DD0(prop->obj)) {
                sub_5F460(prop, 1801, 0.33f, 1.66f);
                sub_217B0(1602, &prop->pos);
            }
            machine->recoil = MAX(-0.1f, machine->recoil - step * 0.2f);
        }
        break;
    case 2:
        if (machine->fire) {
            machine->state = 1;
            sub_5F460(prop, 1799, 0.33f, 1.66f);
            sub_217B0(1601, &prop->pos);
        } else if (modelIsPlaying(prop, 1800) && sub_59DD0(prop->obj)) {
            machine->state = 0;
        }
        break;
    }
    if (!machine->fire)
        machine->recoil = MIN(0.0f, step * 0.1f + machine->recoil);
    machine->aimX *= 0.98f;
    machine->fire = 0;
    machine->aimY *= 0.98f;
    sub_468A0(&prop->sound22C, &prop->pos, 1603, dword_75C0A4 - 0.1f, 50.0f, 1.0f, 0);
}

/* the ring that turns to the angle of the level and carries the four seats 'SDM1' to 'SDM4' on its points */
void sub_20F6B0(Prop *prop)
{
    int nodes[4];
    Prop *seats[4];
    PartPoint *points[4];
    float m[16];
    Vec3 pos;
    float turn = dword_75C0A0->machine.angle - prop->unk0CC;
    float step;
    int i;

    nodes[0] = 1;
    nodes[1] = 0;
    nodes[2] = 2;
    nodes[3] = 3;
    while (turn <= -3.1415927f)
        turn += 6.2831855f;
    while (turn > 3.1415927f)
        turn -= 6.2831855f;
    step = ((1.0f / dword_4E8CEC) * dword_4E794C);
    if (absF(turn) <= 0.25f && absF(prop->unk0D0) > 0.0f && signOf(turn) != signOf(prop->unk0D0)) {
        prop->unk0D0 = 0.0f;
        prop->unk0CC = dword_75C0A0->machine.angle;
        dword_75C0A0->machine.turning = 0;
    } else if (absF(turn) > 0.0f) {
        prop->unk0D0 = SINE(turn * 1.9f) * 0.9f;
        if (absF(prop->unk0D0) < 0.25f)
            prop->unk0D0 = signOf(turn) * 0.25f;
        prop->unk0CC += step * prop->unk0D0;
        prop->flags018 |= 0x82;
    }
    sub_A14B0((Mtx *)m, prop, 1, 0);
    for (i = 0; i < 4; i++) {
        seats[i] = propFromId(&dword_75C0A0->props[i]);
        if (seats[i]) {
            Prop *seat = seats[i];
            float angle;

            points[i] = &((RoomMesh *)prop->obj->model + (nodes[i] >> 16) - prop->obj->model->numParts)->points[nodes[i] & 0xFFFF];
            pos.x = points[i]->pos.x;
            pos.y = points[i]->pos.y;
            pos.z = points[i]->pos.z;
            matTransformPoint(prop->obj->mtx, &pos);
            angle = (float)atan2(pos.x, pos.z);
            seat->unk0C4 = seat->heading = ((angle - ((float)floor((angle - -3.1415927f) * (1.0f / 6.2831855f))) * 6.2831855f)) * 57.295776f;
            matTransformPoint(m, &pos);
            seat->pos.x = pos.x;
            seat->pos.y = pos.y;
            seat->pos.z = pos.z;
        } else {
            seats[i] = propFindByName((char)i + '1' | 'SDM\0');
            if (seats[i]) {
                dword_75C0A0->props[i] = seats[i]->id;
                seats[i]->chr->handler = sub_265460;
            }
        }
    }
}

/* a prop was replaced by another */
void sub_20FA50(Prop *old, Prop *new)
{
    LevelState20 *level = dword_75C0A0;
    int i;

    for (i = 0; i < 4; i++) {
        if (propFromId(&level->props[i]) == old)
            level->props[i] = new->id;
    }
}

void sub_20FB50(Action *action)
{
    Prop *who = (Prop *)action->unk44;
    Prop *prop;

    if (who && who->player)
        prop = g_players[who->player->num].prop;
    else
        prop = g_players[0].prop;
    if (prop && prop->player && prop->player->state != 0x100) {
        sub_20EE40(&dword_505E90, prop->player);
        sub_D4B00(prop->player, &dword_505E90, sub_20EE40, 2, 27, sub_20D7D0);
    }
}

static void sub_20FF20(Prop *prop)
{
    Machine20 *machine = &dword_75C0A0->machine;

    prop->data = machine;
    memset(machine, 0, sizeof(*machine));
    machine->height = 0.61f;
    machine->state = 0;
    machine->recoil = 0.0f;
    machine->unk44 = 0.0f;
    sub_5F460(prop, 1800, 0.0f, 1.66f);
    prop->flags |= 0x60;
    sub_A5CE0(prop, 3, sub_20F2B0);
    sub_A5CE0(prop, 2, sub_20D700);
}

static void sub_20FF90(Prop *prop)
{
    sub_966E0(prop->obj, 1, 0.0f);
    prop->unk0CC = 0.0f;
    prop->unk0D0 = 0.0f;
    prop->flags |= 0x60;
    sub_A5CE0(prop, 3, sub_20F6B0);
    sub_A5CE0(prop, 2, sub_20D7A0);
    memset(dword_75C0A0->props, 0, sizeof(dword_75C0A0->props));
}


/* mesh of the first part of a room's model */
static __inline RoomMesh *firstMesh(Prop *room)
{
    return (RoomMesh *)room->obj->model - room->obj->model->numParts;
}

/* every tick of the level: its sounds, the two lamps, and the timer that ends the round */
void sub_20FBD0(void)
{
    Vec3 hall;
    Prop *room;

    hall.x = -81.74f;
    hall.y = 7.77f;
    hall.z = 54.45f;
    sub_468A0(&dword_75C0A0->hallSound, &hall, 1583, 1.3f, 30.0f, 1.0f, 0);
    sub_20EA60();
    if (g_roomVisible[12]) {
        room = bgGetRoomObj(12);
        if (room && room->obj && room->obj->model) {
            RoomMesh *mesh = firstMesh(room);
            int i;

            for (i = 0; i < room->obj->model->numParts; i++, mesh++) {
                if (mesh && mesh->flicker) {
                    int *light = mesh->flicker;
                    unsigned int colour = (((unsigned char)((1.0f - sub_1570B0(light + 1, light[0])) * 63.0f) + 16) << 24) & 0xFF000000 | 0x101000;

                    dword_75C0A0->lampColour = colour;
                    dword_75C0A0->lampColour2 = colour;
                    break;
                }
            }
        }
    }
    if (!g_roomVisible[7] && !g_roomVisible[6] && dword_75C0A0->alarmSounds[0] < 0 && dword_75C0A0->alarmSounds[1] < 0) {
        Vec3 a, b, c;

        a.x = -121.43f;
        a.y = 3.0f;
        a.z = 12.0f;
        b.x = -121.43f;
        b.y = 3.0f;
        b.z = 15.5f;
        c.x = -121.43f;
        c.y = 3.0f;
        c.z = 19.0f;
        approachValue(&dword_75C0A0->hum, dword_75C0A0->humGoal, 0.1f);
        sub_468A0(&dword_75C0A0->humSounds[0], &a, 1584, dword_75C0A0->hum, 9.0f, 0.95f, 0);
        sub_468A0(&dword_75C0A0->humSounds[1], &b, 1584, dword_75C0A0->hum, 9.0f, 1.05f, 0);
        sub_468A0(&dword_75C0A0->humSounds[2], &c, 1584, dword_75C0A0->hum, 9.0f, 1.0f, 0);
    } else {
        Vec3 a, b;

        a.x = -69.17f;
        a.y = 5.0f;
        a.z = -28.04f;
        b.x = -71.03f;
        b.y = 5.0f;
        b.z = -21.76f;
        sub_468A0(&dword_75C0A0->alarmSounds[0], &a, 1605, 1.3f, 18.0f, 1.05f, 0);
        sub_468A0(&dword_75C0A0->alarmSounds[1], &b, 1605, 1.3f, 18.0f, 1.0f, 0);
    }
    if (dword_75C094 > -1 && dword_7DE318 - dword_75C098 > dword_4E8CEC * dword_75C09C) {
        sub_2276E0(dword_75C094, 0);
        dword_7DE45C |= 0x10000;
        sub_67450(0);
    }
}

/* set up the props of this level that need it */
void sub_20FFF0(Prop *prop, int *setup)
{
    switch (prop->modelNum) {
    case 914:
    case 915:
        prop->flags |= 0x10;
        prop->health = prop->maxHealth = 5.0f;
        prop->flags09C |= 0x208;
        break;
    case 918:
        if (setup[0] == 'XFKY') {
            sub_A5CE0(prop, 8, sub_20E860);
            sub_A5CE0(prop, 3, sub_20E830);
            if (!dword_75C0A0->texture)
                sub_18680(64, 64, &dword_75C0A0->texture);
            prop->obj->shownParts = 0;
        }
    case 946:
        prop->obj->shownParts = 0;
        break;
    case 932:
        sub_20FF20(prop);
        break;
    case 930:
        if (setup && setup[0] == 'MGRD')
            sub_20FF90(prop);
        break;
    case 948:
    case 957:
        sub_A5CE0(prop, 3, sub_20D550);
        break;
    case 958:
        sub_A5CE0(prop, 3, sub_20D810);
        sub_A5CE0(prop, 10, sub_20DA50);
        break;
    case 927:
        prop->unk1C0.y *= 6.0f;
        sub_A5CE0(prop, 3, sub_20DFA0);
        sub_A5CE0(prop, 10, sub_20E2E0);
        break;
    case 963:
        sub_188840(0, prop, setup);
        break;
    case 965:
        prop->data = sub_A59F0((int)prop, (int)setup, 4);
        prop->flags |= 4;
        prop->state = 1;
        sub_A5CE0(prop, 3, sub_20E5F0);
        sub_A5CE0(prop, 0, sub_20E7F0);
        prop->unk0D0 = 0.0f;
        break;
    case 969:
        prop->unk032 = 2;
        sub_A5CE0(prop, 3, sub_20E540);
        break;
    case 968:
        prop->unk032 = 2;
        prop->unk0C8 = prop->unk0D0 = (syncRand() * (1.0f / 4294967296.0f) - 0.5f) * 80.0f;
        sub_A5CE0(prop, 3, sub_20E5B0);
        break;
    }
}
