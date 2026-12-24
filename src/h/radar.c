/* the radar of each player; 0x349570 - 0x34BB20 (names are guesses) */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "random.h"
#include "texture.h"
#include "text.h"
#include "rooms.h"
#include "paths.h"
#include "chrcalls.h"
#include "screen.h"
#include "radar.h"
#include "net.h"
#include "propcalls.h"
#include "uicalls.h"
#include "drawcalls.h"
#include "matchvars.h"
#include "nearby.h"

static float dword_767684, dword_767688, dword_76768C;
static Prop *dword_767694;
static int   dword_7676B4;
static float dword_7676B0;          /* 0 to 2, goes round */
extern int   dword_6D6104;


void sub_349570(void)
{
    int i;

    dword_767694 = 0;
    dword_7676B4 = 0;
    dword_767684 = 0.0f;
    dword_767688 = 0.0f;
    dword_76768C = 0.0f;
    for (i = 0; i < 4; i++) {
        memset(&unk_778800[i], 0, sizeof(Radar));
        unk_778800[i].state = 2;
        unk_778800[i].texture = -1;
    }
}

void sub_3495D0(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        Radar *r = &unk_778800[i];

        memset(r, 0, sizeof(Radar));
        r->state = 2;
        r->texture = -1;
    }
}

void sub_349600(int player, int flags, int a3, int x, int y, int width, int height, float range)
{
    Radar *r = &unk_778800[player];

    r->flags = flags;
    r->unk04 = a3;
    if (flags & 1) {
        int size = (int)sqrt((float)(width * width + height * height));

        r->x = width;
        r->y = y;
        r->width = size;
        r->height = size;
        r->x3 = x;
        r->y3 = y;
        r->width3 = width;
        r->height3 = height;
    } else {
        r->x = x;
        r->y = y;
        r->width = width;
        r->height = height;
        r->x3 = x;
        r->y3 = y;
        r->width3 = width;
        r->height3 = height;
    }
    r->x2 = r->x;
    r->y2 = y;
    r->width2 = r->width;
    r->height2 = r->height;
    r->range = range;
    r->state = 0;
    r->unk3C = 0;
    r->flash = 0.0f;
    r->roll = 0.0f;
    r->jolt = 0.0f;
}

int sub_3496D0(int player)
{
    Radar *r = &unk_778800[player];
    int *texture = &r->texture;

    if (*texture == -1)
        sub_18680(r->width3, r->height3, texture);
    r->flags |= 2;
    return *texture;
}

void sub_349710(int player)
{
    Radar *r = &unk_778800[player];

    r->state = 2;
    r->flags &= ~2;
}

/* the radars move in and out, and their pictures are disturbed now and then */
void sub_349730(void)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    int i;

    if (dword_767694 && (dword_767694->flags & 0x80000000))
        dword_767694 = 0;
    else if (dword_767694 || dword_7676B4) {
        dword_7676B0 += dt * 1.5f;
        if (dword_7676B0 > 2.0f)
            dword_7676B0 -= 2.0f;
    }
    for (i = 0; i < sub_1CDAE0(); i++) {
        Radar *r = &unk_778800[i];

        if (dword_6D6104) {
            if (r->state == 2 && !(r->flags & 2))
                r->state = 0;
        } else if (r->state == 0 && !(r->flags & 2))
            r->state = 2;
        switch (r->state) {
        case 1:
            if (r->y > -r->height)
                r->y--;
            else {
                r->state = 2;
                r->y = -r->height;
            }
            break;
        case 3:
            if (r->y < r->y2)
                r->y++;
            else {
                r->state = 0;
                r->y = r->y2;
            }
            break;
        }
        if (r->state != 2 && (r->flags & 1) && dword_4E7944 > 0) {
            if (r->flash > 0.0f) {
                r->flash -= r->flashSpeed * dt;
                if (r->flash < 0.0f)
                    r->flash = 0.0f;
            }
            if (r->roll > 0.0f) {
                r->roll -= r->rollSpeed * dt;
                if (r->roll < 0.0f)
                    r->roll = 0.0f;
            } else if (r->jolt > 0.0f) {
                r->jolt -= r->joltSpeed * dt;
                if (r->jolt < 0.0f)
                    r->jolt = 0.0f;
            } else if (r->flash <= 0.0f && sub_153BD0() < dword_4E794C * 0.002f) {
                switch (localRand() & 3) {
                case 2:
                    r->flashSpeed = sub_153BD0() * 3.0f + 2.0f;
                    r->flash = 1.0f;
                    r->strength = (sub_153BD0() + 1.0f) * 0.5f;
                    break;
                case 3:
                    r->rollSpeed = sub_153BD0() * 3.0f + 2.0f;
                    r->roll = 1.0f;
                    r->strength = (sub_153BD0() + 1.0f) * 0.5f;
                    break;
                }
            }
        }
    }
}

#define SINE(a)   dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 512) & 0x7FF]

extern int   dword_5353D8[][10];         /* colours, by Radar.unk04 */
static float dword_767690;                      /* pixels for a metre */
static Vec3  dword_767698[2];                  /* the box of the world that it shows */


#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* where a place is on the screen: x, y in pixels from the middle of the radar */
static __inline float radarX(Radar *r, float x)
{
    return r->width / 2 + (float)r->x + x;
}

static __inline float radarY(Radar *r, float y)
{
    return r->height / 2 + (float)r->y + y;
}

/* between the lower and the upper end of a unit */
#define UNIT_HEIGHT(unit) ((unit)->high - (unit)->low)

/* the farther above or below the player, the fainter the dot */
#define FADE(alpha, away, rate) { \
    alpha = 128.0f - (away) * (rate); \
    if (alpha < 0.0f) \
        alpha = 0.0f; \
}

/* a gun on a stand or a camera on the radar: a dot, and the triangle it can see */
void sub_349970(Radar *r, Unit *unit)
{
    Corner c[4];
    float heading, reach;
    Player *player = dword_7B0C7C;
    Prop *prop = unit->prop;
    int state = unit->state;
    int row = (state == 3) + 6;
    float alpha, x, y, dy;
    int colour;

    if (prop->pos.x > dword_767698[1].x || prop->pos.x < dword_767698[0].x || prop->pos.z > dword_767698[1].z || prop->pos.z < dword_767698[0].z)
        return;
    dy = (prop->pos.y - player->unk0AC);
    if (unit->low != unit->high) {
        if (unit->low >= player->unk0B4.y || player->unk0B4.y >= unit->high)
            return;
        if (player->unk0AC > prop->pos.y) {
            FADE(alpha, player->unk0AC - prop->pos.y, UNIT_HEIGHT(unit))
        } else if (prop->pos.y > player->unk0B4.y) {
            FADE(alpha, prop->pos.y - player->unk0B4.y, UNIT_HEIGHT(unit))
        } else
            alpha = 128.0f;
    } else {
        if (dy > 10.0f || dy < -1.0f)
            return;
        if (player->unk0AC > prop->pos.y) {
            FADE(alpha, player->unk0AC - prop->pos.y, 192.0f)
        } else if (prop->pos.y > player->unk0B4.y) {
            FADE(alpha, prop->pos.y - player->unk0B4.y, 32.0f)
        } else
            alpha = 128.0f;
    }
    x = (player->unk1010.x - prop->pos.x) * dword_767690;
    y = (player->unk1010.z - prop->pos.z) * dword_767690;
    colour = (dword_5353D8[r->unk04][row] & ~0xFF) | (int)alpha;
    if (state != 1 && state != 9) {
        if (!sub_242EE0(prop) && !(unit->flags & 1)) {
            struct { float s, c; } middle, first, last;

            prop->flags |= 0x8000000;
            heading = prop->heading + unit->unk24;
            middle.s = SINE(heading * 0.017453292f);
            middle.c = COSINE(heading * 0.017453292f);
            first.s = SINE((heading - unit->unkC8) * 0.017453292f);
            first.c = COSINE((heading - unit->unkC8) * 0.017453292f);
            last.s = SINE((heading + unit->unkC8) * 0.017453292f);
            last.c = COSINE((heading + unit->unkC8) * 0.017453292f);
            reach = unit->reach * dword_767690;
            c[0].colour = colour;
            c[0].x = (int)(radarX(r, x) - reach * first.s);
            c[0].y = (int)(radarY(r, y) - reach * first.c);
            c[1].colour = colour;
            c[1].x = (int)radarX(r, x);
            c[1].y = (int)radarY(r, y);
            c[2].colour = colour;
            c[2].x = (int)(radarX(r, x) - reach * middle.s);
            c[2].y = (int)(radarY(r, y) - reach * middle.c);
            c[3].colour = colour;
            c[3].x = (int)(radarX(r, x) - reach * last.s);
            c[3].y = (int)(radarY(r, y) - reach * last.c);
            sub_1B100((int *)c, 4, 0);
        }
    }
    {
        float midY = radarY(r, y);
        float midX = radarX(r, x);

        sub_1F090((int)(midX - 2.0f), (int)(midY - 2.0f), (int)(midX + 2.0f), (int)(midY + 2.0f), 0, 0, 80, 80, colour);
    }
}

void sub_349E20(int a)
{
    int i;

    for (i = 0; i < 4; i++)
        unk_778800[i].unk3C = a;
}

static __inline float vecLength(Vec3 *v)
{
    return ((float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z));
}

static __inline int isCivilian(int team)
{
    return team == 'ECIV' || team == 'OCIV';
}

/* 0 to 1 and back */
#define PULSE(phase) ((SINE((phase) * 3.1415927f) + 1.0f) * 0.5f)

/* no texture; the map is drawn round the place where the player stands (that this was a function of its own is a guess) */
static __inline void mapBegin(Player *player)
{
    sub_1C720(-1);
    player->unk1010.x = player->unk0B4.x;
    player->unk1010.y = player->unk0B4.y;
    player->unk1010.z = player->unk0B4.z;
}

/* the map itself: walls, characters, guns and cameras, places to reach, flags. a: with the rooms themselves. */
static void sub_349E40(int a)
{
    Player *player = dword_7B0C7C;
    Radar *r = &unk_778800[dword_7B0C7C->controller];
    int count = 0;
    int colour = dword_5353D8[r->unk04][r->unk3C];
    int node = -1;
    int midX, midY, num, i, j, k, n;
    Vec3 *middle;
    float m[16];
    char text[100];
    float turned[16];
    int rooms[100];

    mapBegin(dword_7B0C7C);
    if (sub_1CDAE0() > 1 && (r->flags & 1))
        colour |= 0xFF;
    sub_19650(0);
    midX = r->width / 2 + r->x;
    midY = r->height / 2 + r->y;
    sub_1A010(r->x, r->y, r->x + r->width, r->y + r->height);
    if (!(r->flags & 1) && !dword_4D1938) {
        sub_19D70(11);
        sub_1EFB0(r->x, r->y, r->x + r->width, r->y + r->height, (colour & ~0xFF) | 0x32);
        sub_19D70(1);
        sub_1B090(r->x, r->y, r->x + r->width, r->y, (colour & ~0xFF) | 0x80);
        sub_1B090(r->x, r->y, r->x, r->y + r->height, (colour & ~0xFF) | 0x80);
        sub_1B090(r->x, r->y + r->height, r->x + r->width, r->y + r->height, (colour & ~0xFF) | 0x80);
        sub_1B090(r->x + r->width, r->y + r->height, r->x + r->width, r->y, (colour & ~0xFF) | 0x80);
    }
    dword_767690 = r->width / r->range;
    middle = &player->unk1010;
    dword_767698[0].x = middle->x - r->width / (dword_767690 * 2.0f);
    dword_767698[0].y = player->unk0AC - 2.0f;
    dword_767698[0].z = middle->z - r->height / (dword_767690 * 2.0f);
    dword_767698[1].x = middle->x + r->width / (dword_767690 * 2.0f);
    dword_767698[1].y = player->unk0B4.y + 2.0f;
    dword_767698[1].z = middle->z + r->height / (dword_767690 * 2.0f);

    /* the walls of the rooms and of the props in them */
    num = sub_874B0(0, dword_767698, rooms, 100);
    sub_19D70(1);
    for (k = 0; k < num; k++) {
        for (i = a ? -1 : 0; i < dword_7B54E0[rooms[k]]; i++) {
            Prop *prop = i < 0 ? g_roomObjs[rooms[k]] : dword_7B5F00[rooms[k]][i];

            if (!(prop->flags & 0x80000000)) {
                for (j = 0; j < prop->unk1E4; j++) {
                    Piece *piece = prop->unk1F4[j];

                    if (!piece->unk00 || (prop->obj->shownParts & piece->unk00)) {
                        float x0 = (player->unk1010.x - piece->a.x) * dword_767690;
                        float x1 = (player->unk1010.x - piece->b.x) * dword_767690;
                        float y0 = (player->unk1010.z - piece->a.z) * dword_767690;
                        float y1 = (player->unk1010.z - piece->b.z) * dword_767690;
                        float low = MIN(piece->a.y, piece->b.y);
                        float high = MAX(piece->a.y, piece->b.y);
                        float alpha;

                        if (player->unk0AC > high) {
                            alpha = 128.0f - (player->unk0B4.y - high) * 48.0f;
                            if (alpha < 0.0f)
                                alpha = 0.0f;
                        } else if (low > player->unk0B4.y) {
                            alpha = 128.0f - (low - player->unk0AC) * 48.0f;
                            if (alpha < 0.0f)
                                alpha = 0.0f;
                        } else
                            alpha = 128.0f;
                        count++;
                        sub_1B090((int)(midX + x0), (int)(midY + y0), (int)(midX + x1), (int)(midY + y1), (colour & ~0xFF) | (int)alpha);
                    }
                }
            }
        }
    }
    if ((r->flags & 1) || dword_4D1938)
        sub_19D70(2);

    /* the characters: a dot, and a ring that grows round it while they move */
    for (i = 0; i < dword_74C37C; i++) {
        float fade = 1.0f;
        float phase = (dword_7DE318 % 40) * 0.025f;
        int ring = (int)((i == dword_7B0C7C->num ? 5.0f : 20.0f) * phase);
        Prop *prop = dword_7A3580[i]->prop;
        float speed, dy;

        if (prop->pos.x > dword_767698[1].x || prop->pos.x < dword_767698[0].x
            || prop->pos.z > dword_767698[1].z || prop->pos.z < dword_767698[0].z) {
            prop->flags &= ~0x8000000;
            continue;
        }
        dy = prop->pos.y - player->unk0AC;
        if (dy > 5.0f || dy < -5.0f) {
            prop->flags &= ~0x8000000;
            continue;
        }
        speed = vecLength(&prop->velocity);
        if (i != dword_7B0C7C->num) {
            if (speed < 0.01f) {
                prop->flags &= ~0x8000000;
                continue;
            }
            fade = (1.0f - phase) * (speed * 40.0f);
            if (fade > 1.0f)
                fade = 1.0f;
        }
        {
            float x = (player->unk1010.x - prop->pos.x) * dword_767690;
            float y = (player->unk1010.z - prop->pos.z) * dword_767690;
            float alpha;
            int c, dot;

            prop->flags |= 0x8000000;
            if (player->unk0AC > prop->pos.y) {
                alpha = 128.0f - (player->unk0B4.y - prop->pos.y) * 32.0f;
                if (alpha < 0.0f)
                    alpha = 0.0f;
            } else if (prop->pos.y > player->unk0B4.y) {
                alpha = 128.0f - (prop->pos.y - player->unk0AC) * 32.0f;
                if (alpha < 0.0f)
                    alpha = 0.0f;
            } else
                alpha = 128.0f;
            if ((prop->room & 0xFFFF) || i == dword_7B0C7C->num) {
                sub_1534E0(m, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
                matMul(turned, &prop->obj->mtx[prop->obj->bones->unk54 * 16], m);
            }
            if (i == dword_7B0C7C->num)
                c = dword_5353D8[r->unk04][4];
            else if (sub_160F50(dword_7A3580[i]->prop)
                || (dword_7A3580[i]->def && isCivilian(dword_7A3580[i]->def->team)))
                c = 0x328032FF;
            else
                c = dword_5353D8[r->unk04][5];
            c = (c & ~0xFF) | (int)(alpha * fade);
            dot = c;
            if (i == dword_7B0C7C->num)
                dot = dword_5353D8[r->unk04][3];
            sub_1ED50(texGetId(254));
            sub_1F090((int)(midX + x - 2.0f), (int)(midY + y - 2.0f), (int)(midX + x + 2.0f), (int)(midY + y + 2.0f), 0, 0, 80, 80, dot);
            sub_1ED50(texGetId(285));
            sub_1F090((int)(midX + x - ring), (int)(midY + y - ring), (int)((float)ring + midX + x), (int)((float)ring + midY + y),
                      0, 0, g_texTable->info[texGetId(285)].width << 4, g_texTable->info[texGetId(285)].height << 4, c);
        }
    }

    sub_1ED50(texGetId(254));
    if (byte_7DE455 == 10) {
        Unit *unit = dword_732D3C;

        for (i = 0; i < dword_732D44; i++, unit++) {
            if (unit->prop && unit->prop->obj && (unit->flags & 6) && unit->state != 9)
                sub_349970(r, unit);
        }
        if (dword_79094C == 14)
            sub_18A730(r, dword_767690);
        if (!(r->flags & 1) && !dword_4D1938) {
            int font;

            sub_1A010(0, 0, dword_7E71C8->width, dword_7E71C8->height);
            font = textSetFont(15);
            sprintf(text, "[%d][%d]\n", count, 0);
            sub_41E30((float)(r->x + 5), (float)(r->y - 15), text, 0xE1E1E17F, 0x7F);
            textSetFont(font);
        }
    }

    /* the places to reach */
    for (n = 0; n < 32; n++) {
        int *point = sub_6BB90(n, dword_7B0C7C->num);
        PathNode *at;
        int state, texture, width, height;
        unsigned int base, c;
        float x, y, phase, size, bright, alpha;

        if (point)
            node = sub_9CC40(point[1]);
        if (node < 0)
            break;
        at = pathGetNode(node);
        x = (player->unk1010.x - at->pos.x) * dword_767690;
        y = (player->unk1010.z - at->pos.z) * dword_767690;
        if (at->pos.x > dword_767698[1].x || at->pos.x < dword_767698[0].x || at->pos.z > dword_767698[1].z || at->pos.z < dword_767698[0].z)
            continue;
        state = sub_25EF30(n);
        texture = texGetId(285);
        width = g_texTable->info[texture].width << 4;
        height = g_texTable->info[texture].height << 4;
        phase = (dword_7DE318 % 60) * 0.016666668f;
        if (state == 2) {
            size = SINE(phase * 6.2831855f) * 2.0f + 6.0f;
            bright = 0.8f;
            base = 0x147F1400;
        } else if (state == 1) {
            size = SINE(phase * 6.2831855f) * 2.0f + 6.0f;
            bright = 0.8f;
            base = 0x3C3C7F00;
        } else {
            size = SINE(phase * 6.2831855f) * 5.0f + 7.0f;
            bright = PULSE(phase) * 0.2f + 0.8f;
            base = 0x6E6E00;
        }
        if (player->unk0AC > at->pos.y) {
            alpha = 128.0f - (player->unk0B4.y - at->pos.y) * 15.0f;
            if (alpha < 0.0f)
                alpha = 0.0f;
        } else if (at->pos.y > player->unk0B4.y) {
            alpha = 128.0f - (at->pos.y - player->unk0AC) * 15.0f;
            if (alpha < 0.0f)
                alpha = 0.0f;
        } else
            alpha = 128.0f;
        c = base | (unsigned int)(alpha * bright);
        sub_1ED50(texGetId(254));
        sub_1F090((int)(midX + x - 1.0f), (int)(midY + y - 1.0f), (int)(midX + x + 1.0f), (int)(midY + y + 1.0f), 0, 0, 80, 80, c);
        sub_1ED50(texture);
        sub_1F090((int)(midX + x - size), (int)(midY + y - size), (int)(midX + size + x), (int)(midY + size + y), 0, 0, width, height, c);
    }

    /* the bases and flags of the team modes */
    if (dword_79094C == 100 && (byte_7DE455 == 10 || byte_7DE455 == 3)) {
        float phase = (dword_7DE318 % 60) * 0.016666668f;

        for (n = 0; n < g_numPickups; n++) {
            Pickup *pickup = &g_pickups[n];

            if (pickup->kind == 0x200 && pickup->flags != 4
                && (pickup->type == 0 || pickup->type == 12 || pickup->type == 13 || pickup->type == 14)) {
                Vec3 *at = &pickup->home;
                float x = (player->unk1010.x - at->x) * dword_767690;
                float y = (player->unk1010.z - at->z) * dword_767690;

                if (!(at->x > dword_767698[1].x || at->x < dword_767698[0].x || at->z > dword_767698[1].z || at->z < dword_767698[0].z)) {
                    int texture = texGetId(285);
                    int width = g_texTable->info[texture].width << 4;
                    int height = g_texTable->info[texture].height << 4;
                    float size = SINE(phase * 6.2831855f) * 5.0f + 7.0f;
                    float bright = PULSE(phase) * 0.2f + 0.8f;
                    float alpha;
                    unsigned int c;

                    if (player->unk0AC > at->y) {
                        alpha = 128.0f - (player->unk0B4.y - at->y) * 15.0f;
                        if (alpha < 0.0f)
                            alpha = 0.0f;
                    } else if (at->y > player->unk0B4.y) {
                        alpha = 128.0f - (at->y - player->unk0AC) * 15.0f;
                        if (alpha < 0.0f)
                            alpha = 0.0f;
                    } else
                        alpha = 128.0f;
                    c = ((unsigned int)(alpha * bright) & 0xFF) | 0x6E6E00;
                    sub_1ED50(texGetId(254));
                    sub_1F090((int)(midX + x - 1.0f), (int)(midY + y - 1.0f), (int)(midX + x + 1.0f), (int)(midY + y + 1.0f), 0, 0, 80, 80, c);
                    sub_1ED50(texture);
                    sub_1F090((int)(midX + x - size), (int)(midY + y - size), (int)(midX + size + x), (int)(midY + size + y), 0, 0, width, height, c);
                }
            }
        }
    }
}

void sub_34B050(void);

/* the place that is marked on the radar: a small box there, and four lines that run between it and the edges; then the frame.
   The height of the texture is its width in the original, too. */
void sub_34B050(void)
{
    Player *player = dword_7B0C7C;
    Radar *r = &unk_778800[player->controller];
    float scale = r->width / r->range;

    if ((dword_767694 || dword_7676B4) && (r->flags & 1)) {
        float bright = 1.0f, near_ = 0.7f, far_ = 0.7f, to = 1.0f, from = 0.0f;
        float x, y;
        float half;                         /* half the size of the box */
        int u, v;
        unsigned int colour, c0, c1;
        Vec3 at;
        float m[16];

        sub_1A010(r->x3, r->y3, r->x3 + r->width3, r->y3 + r->height3);
        sub_19D70(2);
        if (dword_7676B0 < 1.0f) {
            bright = dword_7676B0;
            to = dword_7676B0;
            near_ = 0.8f;
            from = dword_7676B0 - 0.3f;
            far_ = 0.0f;
        } else if (dword_7676B0 > 1.5f) {
            bright = (2.0f - dword_7676B0) * 2.0f;
            near_ = bright * 0.7f;
            far_ = near_;
        }
        colour = ((unsigned int)(bright * 90.0f) & 0xFF) | 0x14327F00;
        c1 = ((unsigned int)(near_ * 90.0f) << 24) | 0x7F3214;
        c0 = ((unsigned int)(far_ * 90.0f) << 24) | 0x7F3214;
        sub_1ED50(texGetId(254));
        if (dword_767694) {
            at.x = (player->unk0B4.x - dword_767694->pos.x) * scale;
            at.y = 0.0f;
            at.z = (player->unk0B4.z - dword_767694->pos.z) * scale;
        } else {
            at.x = (player->unk0B4.x - dword_767684) * scale;
            at.y = 0.0f;
            at.z = (player->unk0B4.z - dword_76768C) * scale;
        }
        sub_153440(m, (0.0f - dword_7B0C7C->unk100) * 0.017453292f);
        matTransformPoint(m, &at);
        x = r->width3 * 0.5f + at.x;
        y = r->height3 * 0.5f + at.z;
        if (x < 5.0f)
            x = 5.0f;
        if (x > r->width3 - 9)
            x = (float)(r->width3 - 9);
        if (y < 5.0f)
            y = 5.0f;
        if (y > r->height3 - 9)
            y = (float)(r->height3 - 9);
        half = 2.0f;
        sub_1F090((int)(r->x3 + x - half), (int)(r->y3 + y - half), (int)(r->x3 + x + half), (int)(r->y3 + y + half), 0, 0, 80, 80, colour);
        half = 4.0f;
        sub_1B090((int)(r->x3 + x - half), (int)(r->y3 + y - half), (int)(r->x3 + x + half), (int)(r->y3 + y - half), colour);
        sub_1B090((int)(r->x3 + x + half), (int)(r->y3 + y - half), (int)(r->x3 + x + half), (int)(r->y3 + y + half), colour);
        sub_1B090((int)(r->x3 + x + half), (int)(r->y3 + y + half), (int)(r->x3 + x - half), (int)(r->y3 + y + half), colour);
        sub_1B090((int)(r->x3 + x - half), (int)(r->y3 + y + half), (int)(r->x3 + x - half), (int)(r->y3 + y - half), colour);
        sub_1ED50(texGetId(0));
        u = g_texTable->info[texGetId(0)].width * 16;
        v = g_texTable->info[texGetId(0)].width * 16;
        sub_1BA70(x * from + r->x3, r->y3 + y, x * to + r->x3, r->y3 + y + 2.0f, 0, 0, u, v, c0, c1, c0, c1);
        sub_1BA70((1.0f - to) * (r->width3 - x) + r->x3 + x, r->y3 + y, (1.0f - from) * (r->width3 - x) + r->x3 + x, r->y3 + y + 2.0f,
            0, 0, u, v, c1, c0, c1, c0);
        sub_1BA70(r->x3 + x, y * from + r->y3, r->x3 + x + 2.0f, y * to + r->y3, 0, 0, u, v, c0, c1, c0, c1);
        sub_1BA70(r->x3 + x, (r->height3 - y) * (1.0f - to) + r->y3 + y, r->x3 + x + 2.0f, (r->height3 - y) * (1.0f - from) + r->y3 + y,
            0, 0, u, v, c1, c0, c1, c0);
    }
    sub_34C0F0(r->x3, r->y3, r->width3, r->height3, r->x, r->y, 0);
}

/* the radar of the player who is drawn */
void sub_34BAE0(void)
{
    Radar *r = &unk_778800[dword_7B0C7C->controller];

    if (r->state != 2 && !(r->flags & 2) && !sub_2E4B80(dword_7B0C7C->controller)) {
        sub_349E40(0);
        sub_34B050();
    }
}

void sub_189C0(int texture, int left, int top, int right, int bottom);

/* the radars that have a picture of their own: drawn on the screen, turned when they are round, and copied into it */
void sub_34B700(void)
{
    int i;

    sub_19650(0);
    for (i = 0; i < sub_1CDAE0(); i++) {
        Radar *r = &unk_778800[i];

        if (r->state != 2 && (r->flags & 2) && r->texture >= 0) {
            dword_7B0C7C = &g_players[sub_356800(i)];
            sub_1ED60(2);
            sub_19D70(1);
            sub_1EFB0(r->x, r->y, r->x + r->width, r->y + r->height, 0xC0A087F);
            sub_1ED60(1);
            sub_349E40(1);
            if (r->flags & 1) {
                float angle = (45.0f - dword_7B0C7C->unk100) * 0.017453292f;
                float width = r->width3 * 0.5f, height = r->height3 * 0.5f;
                float midX = r->width * 0.5f + r->x, midY = r->height * 0.5f + r->y;
                float x0 = (float)r->x3, y0 = (float)r->y3;
                float x1 = (float)(r->x3 + r->width3), y1 = (float)r->y3;
                float x2 = (float)r->x3, y2 = (float)(r->y3 + r->height3);
                float x3 = (float)(r->x3 + r->width3), y3 = (float)(r->y3 + r->height3);
                float u0 = (0.0f - (COSINE(angle) * width)) + midX, v0 = (0.0f - (SINE(angle) * height)) + midY;
                float u1 = (SINE(angle) * width) + midX, v1 = (0.0f - (COSINE(angle) * height)) + midY;
                float u2 = (0.0f - (SINE(angle) * width)) + midX, v2 = (COSINE(angle) * height) + midY;
                float u3 = (COSINE(angle) * width) + midX, v3 = (SINE(angle) * height) + midY;

                sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
                sub_189C0(dword_4E0D6C, r->x, r->y, r->x + r->width, r->y + r->height);
                sub_1C720(dword_4E0D6C);
                sub_19D70(1);
                sub_19650(0);
                sub_1ED60(1);
                sub_1C140(0.0f, x0, y0, x1, y1, x2, y2, x3, y3,
                          (int)(u0 * 16.0f), (int)(v0 * 16.0f), (int)(u1 * 16.0f), (int)(v1 * 16.0f),
                          (int)(u2 * 16.0f), (int)(v2 * 16.0f), (int)(u3 * 16.0f), (int)(v3 * 16.0f),
                          0x7F7F7F7F, 0x7F7F7F7F, 0x7F7F7F7F, 0x7F7F7F7F);
            }
            sub_34B050();
            if (r->flags & 1) {
                sub_1A0D0(15, r->x, r->y, r->x + r->width, r->y + r->height, 0);
                sub_1ED60(1);
            }
            sub_18950(r->texture);
            sub_1A0D0(15, r->x3, r->y3, r->x3 + r->width3, r->y3 + r->height3, 0);
        }
    }
}
