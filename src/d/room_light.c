/* Per-room light state: 40 bytes for each room. */
#include <math.h>
#include "fx.h"
#include "system.h"
#include "actors.h"
#include "roominfo.h"
#include "room_light.h"

static RoomLight *g_roomLights;
extern int dword_73D970;
extern RoomInfo *dword_7AC87C;
#include "rooms.h"
static float dword_73D964, dword_73D968;

#include "game.h"
#include "net.h"
#include "maths.h"
#include "effects.h"
#include "model.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))

void sub_115BF0(TileLight *src, int room)
{
    RoomInfo *info = &dword_7AC87C[room - 1];
    RoomLight *light = &g_roomLights[room];

    sub_338BC0(src, info);
    light->type = info->type;
    switch (info->type) {
    case 0:
        info->unk04 = 0.5f;
        info->unk08 = 1.0f;
        break;
    case 3:
        light->unk08 = 3.0f;
        light->unk0C = 0.7f;
        info->unk04 = 3.0f;
        info->unk08 = 0.7f;
        break;
    case 2:
        S32(light, 8) = S32(src, 0xC);
        break;
    case 1:
        S32(light, 8) = S32(src, 0xC);
        break;
    }
    dword_7AC880[room].x = dword_7AC87C[room - 1].bytes14[3] * 0.001953125f;
    dword_7AC880[room].y = dword_7AC87C[room - 1].bytes14[2] * 0.001953125f;
    dword_7AC880[room].z = dword_7AC87C[room - 1].bytes14[1] * 0.001953125f;
}

void sub_115D00(void)
{
    int i;
    RoomLight *light;

    if (dword_79094C == 100) {
        sub_338D80();
        for (i = 0; i < g_numRooms; i++) {
            light = &g_roomLights[i + 1];
            if (dword_7AC87C) {
                RoomInfo *info = &dword_7AC87C[i];
                light->type = info->type;
                light->unk08 = info->unk04;
                light->unk0C = info->unk08;
                light->unk10 = 0x0F0F0F;
                light->unk14 = info->unk0C;
                light->unk18 = info->unk10;
            } else {
                light->type = 0;
                light->unk08 = 0.0f;
                light->unk0C = 1.0f;
                light->unk10 = 0x0F0F0F;
                light->unk14 = -1;
                light->unk18 = -1;
            }
            light->unk24 = 0x12345678;
            light->unk20 = 0x12345678;
            light->unk04 = 0;
        }
    }
    for (i = 0; i < 213; i++) {
        dword_7AC880[i].x = -1.0f;
        dword_7AC880[i].y = -1.0f;
        dword_7AC880[i].z = -1.0f;
    }
    if (dword_79094C == 100) {
        for (i = 0; i < g_numRooms; i++) {
            RoomInfo *info = &dword_7AC87C[i];
            if (info) {
                dword_7AC880[i + 1].x = info->bytes14[3] * 0.001953125f;
                dword_7AC880[i + 1].y = info->bytes14[2] * 0.001953125f;
                dword_7AC880[i + 1].z = info->bytes14[1] * 0.001953125f;
            } else {
                dword_7AC880[i + 1].x = 0.5f;
                dword_7AC880[i + 1].y = 0.5f;
                dword_7AC880[i + 1].z = 0.5f;
            }
        }
    }
}

void roomLightsInit(void)
{
    int hasFlag = dword_7DE304 != 0;
    g_roomLights = memAlloc((g_numRooms * sizeof(RoomLight) + 55) & ~15, hasFlag);
    dword_73D970 = 0;
    sub_115D00();
}

void roomLightsShutdown(void)
{
    if (!dword_6B7AA8)
        g_roomLights = 0;
}

int sub_115EC0(int room, unsigned int *a, int *b)
{
    if (!dword_7AC87C || dword_79094C == 102)
        return 0;
    *a = (dword_7AC87C[room - 1].unk14 >> 1) & 0x7FFFFF00;
    *b = g_roomLights[room].colour & 0xFF;
    return 1;
}

int sub_115F10(int room)
{
    if (room >= 202 && room < 206) {
        Player *p = &g_players[sub_356800(room - 202)];
        return p->prop->roomNum;
    }
    return room;
}

extern int dword_4D1984;            /* not 0: only the room asked for */

static __forceinline void tintObj(ObjInst **obj, int red, int green, int blue)
{
    if (*obj) {
        objSetFade(*obj, 1.0f, red, green, blue);
        if (!(*obj)->model->unk08)
            sub_94290(*obj, 29);
    }
}

/* the light of a room on the things in it: on what the players hold when they are in it, and on the props; the room itself is drawn again. */
static void sub_115F50(int room, int red, int green, int blue)
{
    int i;

    for (i = 0; i < dword_7B4FAC; i++) {
        Prop *p = &g_props[i];
        int number = p->roomNum;

        if (number == room && p->kind != 2) {
            tintObj(&p->obj, red, green, blue);
        } else if (number >= 202 && number < 206) {
            Player *player = &g_players[sub_356800(number - 202)];

            if (player->prop && player->prop->roomNum == room) {
                if (player->gun[0].model)
                    tintObj(&player->gun[0].model->obj, red, green, blue);
                if (player->gun[1].model)
                    tintObj(&player->gun[1].model->obj, red, green, blue);
                if (player->unkE84)
                    tintObj(&player->unkE84->obj, red, green, blue);
            }
        } else if (p->kind == 2 && (dword_4D1984 ? number == room : 1)) {
            Room *other = &g_rooms[number];

            if (!(other->flags & 0x80))
                other->flags |= 0x80;
        }
    }
}

#define PERIOD (dword_4E8CEC / light->unk08)
#define PHASE ((dword_7DE318 % (int)PERIOD) / PERIOD + light->unk0C)

/* the light of a room: steady, in waves, on and off, or flickering; mixed from its two colours */
void sub_116130(Prop *prop)
{
    RoomLight *light = &g_roomLights[prop->roomNum];
    int n = prop->roomNum - 1;
    float bright = 0.0f;
    int red, green, blue;

    switch (light->type) {
    case 0:
        bright = light->unk0C;
        break;
    case 1: {
        float phase = PHASE;

        while (phase >= 1.0f)
            phase -= 1.0f;
        bright = ((float)sin(phase * 6.2831855f) + 1.0f) * 0.5f;
        break;
    }
    case 2: {
        float phase = PHASE;

        while (phase >= 1.0f)
            phase -= 1.0f;
        bright = phase >= 0.5f ? 1.0f : 0.0f;
        break;
    }
    case 3:
        if (dword_4E7944) {
            float wait = (float)(dword_4E7944 * (int)((1.0f - light->unk08) * 10.0f));
            float phase = PHASE;

            while (phase >= 1.0f)
                phase -= 1.0f;
            if (light->unk04 <= dword_7DE318) {
                bright = light->unk0C > syncRand() * 2.3283064e-10f ? 1.0f : 0.0f;
                light->unk04 = (int)(dword_7DE318 + wait);
            } else {
                bright = phase >= 0.5f ? 1.0f : 0.0f;
            }
        }
        break;
    default:
        bright = 1.0f;
        break;
    }
    red = (int)(dword_7AC87C[n].bytes14[3] * bright + dword_7AC87C[n].bytes18[3] * (1.0f - bright));
    green = (int)(dword_7AC87C[n].bytes14[2] * bright + dword_7AC87C[n].bytes18[2] * (1.0f - bright));
    blue = (int)(dword_7AC87C[n].bytes14[1] * bright + dword_7AC87C[n].bytes18[1] * (1.0f - bright));
    light->colour = ((((0xFFFFFF00 | blue) << 8) | green) << 8) | red;
    if (light->type) {
        dword_7AC880[prop->roomNum].x = red * 0.001953125f;
        dword_7AC880[prop->roomNum].y = green * 0.001953125f;
        dword_7AC880[prop->roomNum].z = blue * 0.001953125f;
    }
    sub_115F50(prop->roomNum, red, green, blue);
}

void sub_116410(void)
{
    if (dword_79094C == 100) {
        float dt = 1.0f / dword_4E8CEC;
        dt *= dword_4E794C;
        dword_73D968 += dt * 0.054f;
        dword_73D964 += dt * 0.54f;
        while (dword_73D964 > 1.0f)
            dword_73D964 -= 1.0f;
        while (dword_73D968 > 1.0f)
            dword_73D968 -= 1.0f;
    }
}

RoomLight *roomLightGet(int room)
{
    return &g_roomLights[room];
}

int sub_1164C0(int colour, int room)
{
    if (dword_79094C == 100 && (g_rooms[room].flags & 0x80))
        return sub_154D50(g_roomLights[room].colour, colour, 0.6f);
    return colour;
}

static float sinLookup(float a)
{
    a *= 325.94931f;
    return dword_7A38A0[(int)(a + 0.5f) & 0x7FF];
}

static float cosLookup(float a)
{
    a *= 325.94931f;
    return dword_7A38A0[((int)(a + 0.5f) + 512) & 0x7FF];
}

void sub_116510(Vec3 *v, float t)
{
    float a, b, c, d;

    v->x = sinLookup(t * 0.15707964f) * 0.6f;
    v->y = 0.0f;
    v->z = cosLookup(t * 0.15707964f) * 0.6f;
    b = sinLookup(t * 2.5132742f);
    a = cosLookup(t * 1.5707964f);
    c = sinLookup(t * 1.8849558f);
    d = cosLookup(t * 2.1991148f);
    v->x *= MAX(b, 0.0f);
    v->x *= MAX(c, 0.0f);
    v->z *= MAX(a, 0.0f);
    v->z *= MAX(d, 0.0f);
}

void sub_116680(Vec3 *pos, int unused, Vec3 *a)
{
    sub_116510(a, pos->x / dword_7AC814.x + pos->y / dword_7AC814.y + pos->z / dword_7AC814.z + dword_7AC820);
}

void sub_1166D0(void)
{
    float dt = 1.0f / dword_4E8CEC;

    dword_7AC820 += dt * dword_4E794C;
    sub_116510(&dword_7AC814, dword_7AC820);
    dword_7AC814.x *= 14.0f;
    dword_7AC814.z *= 14.0f;
    if (dword_7AC814.x >= 0.0f) {
        if (dword_7AC814.x < 9.0f)
            dword_7AC814.x = 9.0f;
    } else if (dword_7AC814.x > -9.0f)
        dword_7AC814.x = -9.0f;
    if (dword_7AC814.y < 9.0f)
        dword_7AC814.y = 9.0f;
    if (dword_7AC814.x >= 0.0f) {
        if (dword_7AC814.z < 9.0f)
            dword_7AC814.z = 9.0f;
    } else if (dword_7AC814.z > -9.0f)
        dword_7AC814.z = -9.0f;
}
