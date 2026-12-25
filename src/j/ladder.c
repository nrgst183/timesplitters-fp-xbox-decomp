/* 0x25DD70: climbing a ladder */
#include <math.h>
#include "j.h"
#include "level.h"
#include "actors.h"
#include "game.h"
#include "maths.h"
#include "model.h"
#include "rooms.h"
#include "sound.h"
#include "chrtype.h"
#include "chrmove.h"
#include "chrcalls.h"

int sub_614B0(Prop *prop, unsigned short flags, int n);
void sub_159E50(Prop *prop, Vec3 *to, int);

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* what is over the whole number below */
static __inline double fraction(double x)
{
    return x - floor(x);
}

/* the player's step on the ladder, odd and even for the two feet, and its sound in two of the levels */
#define LADDER_STEP(player) S32(player, 0x1518)

/* the upper and the lower end of a character */
static __inline float propTop(Prop *prop)
{
    return prop->pos.y + prop->centre.y + prop->unk1C0.y;
}

static __inline float propBottom(Prop *prop)
{
    return prop->pos.y + prop->centre.y - prop->unk1C0.y;
}

/* has the foot reached the rung (guess); with its sound */
static __forceinline int stepHeard(Prop *prop, int n, int odd)
{
    if (n > 0) {
        if (odd && sub_614B0(prop, 1, n)) {
            if (dword_79094C == 11)
                sub_21780(917);
            else if (dword_79094C == 18)
                sub_21780(1537);
            return 1;
        }
        if (!odd && sub_614B0(prop, 2, n)) {
            if (dword_79094C == 11)
                sub_21780(918);
            else if (dword_79094C == 18)
                sub_21780(1538);
            return 1;
        }
    }
    return 0;
}

#define SUM_SQ(x, y) ((x) * (x) + (y) * (y))
#define TO_FLOAT(x) ((float)(x))
#define LENGTH(x, y) TO_FLOAT(sqrt(SUM_SQ(x, y)))
#define HALF(x) ((x) * 0.5f)

/* where a character is on a ladder, and how fast its animation runs; climb is the stick, up or down. 1 when it has come off */
int sub_25DD70(Chr *chr, Piece *ladder, float climb)
{
    Prop *prop = chr->prop;
    AnimSlot *slot = &prop->obj->slot[0];
    AnimHeader *header = g_animHeaders[slot->index];
    int rungs = (int)floor(((ladder->b.y - ladder->a.y) - 0.25f) * 2.0f);
    int up = 1, down = 1;
    int i;
    float depth, side, height, angle;
    Vec3 base, root, half;
    float m[16];

    for (i = 0; i < g_numPlayers; i++) {
        Prop *other = g_players[i].prop;
        if (other != prop && g_players[i].unkFF8 == (int)ladder && g_players[i].state == 0x200) {
            float a = propBottom(prop), b = propTop(prop);
            float c = propBottom(other), d = propTop(other);
            float top = MAX(a, b);
            float bottom = MIN(a, b);
            if (MAX(c, d) > top && top > MIN(c, d))
                up = 0;
            if (MAX(c, d) > bottom && bottom > MIN(c, d))
                down = 0;
        }
    }

    if (prop->player) {
        Player *player = prop->player;
        if (slot->unk34 > 0.0f) {
            if (stepHeard(prop, LADDER_STEP(player) / 2 + 1, LADDER_STEP(player) & 1))
                LADDER_STEP(player)++;
        } else if (slot->unk34 < 0.0f) {
            if (stepHeard(prop, LADDER_STEP(player) / 2, LADDER_STEP(player) & 1))
                LADDER_STEP(player)--;
        }
    }

    base.x = HALF(ladder->b.x - ladder->a.x) + ladder->a.x;
    base.y = ladder->a.y + 0.05f;
    base.z = HALF(ladder->b.z - ladder->a.z) + ladder->a.z;
    depth = ladder->b.z - ladder->a.z;
    side = -(ladder->b.x - ladder->a.x);
    angle = -TO_FLOAT(atan2(depth, side));
    angle *= 57.295776f;
    prop->heading = angle - TO_FLOAT(floor(angle * (1.0f / 360.0f))) * 360.0f;
    sub_153440(m, prop->heading * 0.017453292f);
    half.x = HALF(LENGTH(side, depth));
    half.y = 0.0f;
    half.z = 0.0f;
    matTransformPoint(m, &half);
    base.x += half.x;
    base.y += half.y;
    base.z += half.z;
    root.x = slot->pos.x;
    root.y = slot->pos.y;
    root.z = slot->pos.z;
    matTransformPoint(m, &root);
    prop->pos.x = root.x + base.x;
    prop->pos.y = root.y + base.y;
    prop->pos.z = root.z + base.z;

    height = (prop->pos.y - (base.y + 0.25f)) * 2.0f;
    if ((height < 2.0f && slot->unk34 < 0.01f) || (floor(height) + 2.0 >= rungs && slot->unk34 > 0.0f)) {
        if (prop->player && prop->player->view && (prop->player->view->unk218 == 24 || prop->player->view->unk218 == 25))
            sub_CBCF0(prop->player->view, 6, prop);
        if (absFloat(slot->unk34) <= 1.0f)
            slot->unk34 *= 1.4f;
    } else if ((ladder->b.y - ladder->a.y - 0.5f) * 2.0f >= height || slot->unk34 == 0.0f) {
        float part = (float)fraction(height);
        if (absFloat(part) < 0.1f) {
            if (climb > 0.01f && up)
                slot->unk34 = 1.0f;
            else if (climb < -0.01f && down)
                slot->unk34 = -1.0f;
            else
                slot->unk34 = 0.0f;
        }
    }
    if (slot->frame <= 0.0f || slot->frame >= header->numFrames) {
        chr->floorHeight = sub_C3E60(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, &prop->unk21C, 0, 0);
        sub_5F460(prop, 37, 0.0f, 1.0f);
        sub_159E50(prop, 0, 1);
        return 1;
    }
    return 0;
}
