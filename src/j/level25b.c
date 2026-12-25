/* 0x257A40 - 0x25F9C0 */
#include <math.h>
#include <string.h>
#include "j.h"
#include "level.h"
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "model.h"
#include "weapons.h"
#include "net.h"
#include "system.h"
#include "cpu.h"
#include "maths.h"
#include "rooms.h"
#include "chrmove.h"
#include "animcalls.h"
#include "hits.h"
#include "chrcalls.h"
#include "worldcalls.h"
#include "contact.h"

typedef struct AlarmSetup { int id, filter; float seconds; int alarms, setOffBy, flags; } AlarmSetup;  /* an alarm of a level, 0x9C of LevelSetup: sub_25F9C0 makes an AlarmState of it. Was SlotSrc */


int  sub_1B7E30(Gun *);
void sub_D9510(Chr *chr, Vec3 *, Vec3 *, float *);


/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

void sub_D9230(int player, Vec3 *move, float *heading);
void sub_25F520(int);

/* which set of assets a level uses */
int sub_257A40(int level)
{
    switch (level) {
    case 30:
    case 32:
        return 4;
    case 45:
        return 18;
    case 33:
    case 34:
        return 11;
    case 35:
    case 8:
    case 37:
        return 1;
    case 47:
    case 41:
        return 14;
    case 24:
    case 44:
        return 2;
    case 19:
    case 23:
        return 6;
    case 57:
    case 16:
        return 22;
    case 40:
        return 5;
    case 43:
    case 82:
    case 36:
        return 9;
    }
    return -1;
}

/* the buttons of the six layouts */
void sub_2586C0(int layout, ControlMap *s)
{
    s->button[6] = 4;
    s->button[7] = 8;
    s->button[11] = 4;
    s->button[8] = 1;
    s->button[9] = 2;
    s->button[12] = 8;
    switch (layout) {
    case 5:
        s->button[4] = 0x400;
        s->button[1] = 0x2000;
        s->button[13] = 0x1000;
        s->button[5] = 0x10;
        s->button[14] = 4;
        s->button[16] = 2;
        s->button[15] = 1;
        s->button[17] = 3;
        s->button[0] = 0x800;
        s->button[3] = 0x40;
        s->button[2] = 0x80;
        break;
    case 6:
        s->button[4] = 0x400;
        s->button[1] = 0x1000;
        s->button[12] = 8;
        s->button[13] = 0x2000;
        s->button[5] = 0x20;
        s->button[14] = 2;
        s->button[16] = 4;
        s->button[15] = 3;
        s->button[17] = 1;
        s->button[0] = 0x800;
        s->button[3] = 0x40;
        s->button[2] = 0x80;
        break;
    case 2:
        s->button[4] = 0x400;
        s->button[1] = 0x2000;
        s->button[13] = 0x1000;
        s->button[5] = 0x10;
        s->button[14] = 2;
        s->button[16] = 4;
        s->button[15] = 1;
        s->button[17] = 3;
        s->button[0] = 0x800;
        s->button[3] = 0x40;
        s->button[2] = 0x80;
        break;
    case 3:
        s->button[17] = 1;
        s->button[0] = 0x400;
        s->button[4] = 0x800;
        s->button[1] = 0x1000;
        s->button[13] = 0x2000;
        s->button[5] = 0x10;
        s->button[14] = 4;
        s->button[16] = 2;
        s->button[15] = 3;
        s->button[3] = 0x40;
        s->button[2] = 0x80;
        break;
    case 1:
        s->button[15] = 1;
        s->button[0] = 0x800;
        s->button[1] = 0x400;
        s->button[4] = 0x2000;
        s->button[5] = 0x1000;
        s->button[3] = 0x10;
        s->button[13] = 0x20;
        s->button[14] = 2;
        s->button[16] = 4;
        s->button[17] = 3;
        s->button[2] = 0x80;
        break;
    case 4:
        s->button[1] = 0x400;
        s->button[4] = 0x1000;
        s->button[5] = 0x2000;
        s->button[13] = 0x10;
        s->button[14] = 2;
        s->button[16] = 4;
        s->button[15] = 1;
        s->button[17] = 3;
        s->button[0] = 0x800;
        s->button[3] = 0x40;
        s->button[2] = 0x80;
        break;
    }
}

void sub_258870(ControlMap *s)
{
    int t;
    s->button[18] = s->button[14];
    s->button[19] = s->button[15];
    s->button[20] = s->button[16];
    s->button[21] = s->button[17];
    if ((s->button[21] == 3 && s->button[20] == 2) || (s->button[21] == 1 && s->button[20] == 4)) {
        t = s->button[20];
        s->button[20] = s->button[18];
        s->button[18] = t;
    }
}

void sub_2588B0(int a, ControlMap *s)
{
    memset(s, 0, sizeof(ControlMap));
    sub_2586C0(a, s);
    sub_258870(s);
}

/* the action button on a unit that the player carries(?) in one hand or the other */
void sub_258B80(float x, float y, float *stick)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    Prop *a = chr->unkC14;
    Unit *ua = a->unit;
    if (dword_7B0C7C->unk14F8 == 10 || dword_7B0C7C->unk14F8 == 33) {
        Prop *b = FIELD(Prop *, chr, 0xC18);
        Unit *ub = 0;
        if (b)
            ub = b->unit;
        if (sub_243040(a)) {
            if (ua->state == 1) {
                if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[3])
                    sub_243AE0(ua);
            } else {
                if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[3])
                    sub_243AB0(ua);
            }
        }
        if (b && sub_243040(b)) {
            if (ub->state == 1) {
                if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[3])
                    sub_243AE0(ub);
            } else {
                if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[3])
                    sub_243AB0(ub);
            }
        }
    }
}

void sub_258C90(Player *pl)
{
    if ((pl->state & 0x200) && pl->prop) {
        Chr *c = pl->prop->chr;
        playerSetState(pl, 2);
        pl->unkFF8 = 0;
        sub_1B6650(c);
        if (pl->view)
            sub_CBCF0(pl->view, 0, pl->prop);
    }
}

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* how fast he moves in this kind of view (guess) */
#define SPEED(p) (&(p)->unk070)[S32(p, 0x11C)]

/* hit->t, the part of the way, stands where the z of a direction is used: as in the original.
   He walks against the edge of a low piece that can be climbed: starts the climbing (guess). Returns 1 if he does */
int sub_258CE0(Player *player, Vec3 *move, float *forward, float ahead, MoveHit *hit, Piece *piece)
{
    int result = 0;

    if ((piece->unk04 & 0x20) && !(g_gameFlags & 0x200) && ahead > 0.02f && player->crouchHeight + player->unk0AC >= piece->a.y
        && piece->b.y > player->unk0B4.y && forward[1] * hit->t + forward[0] * hit->x < -0.866f) {
        float x = player->unk0C0, z = player->unk0C8;
        float square = z * z + x * x;

        if (square > 0.0000001f) {
            float inv = divSqrt(1.0f, square);

            x = inv * x;
            z = inv * z;
        }
        if (hit->t * z + hit->x * x < -0.866f
            && absFloat(player->unk0AC - piece->a.y) < absFloat(player->unk0AC - piece->b.y)) {
            Chr *chr = player->prop->chr;

            switch ((unsigned int)floor((piece->b.y - piece->a.y - 0.25f) * 2.0f)) {
            case 32:
                sub_5BC20(player->prop, 1639, 0.0f, 1.0f, sub_5A180(player->prop));
                break;
            case 11:
                sub_5BC20(player->prop, 2970, 0.0f, 1.0f, sub_5A180(player->prop));
                break;
            }
            result = 1;
            playerSetState(player, 0x200);
            player->unkFF8 = (int)piece;
            S32(player, 0x1518) = 0;
            sub_1B6600(chr);
            if (player->view) {
                sub_CAFB0(player->view, 1.5f, 0.5f, 20.0f, 24.0f, 0.0f, 14.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.33f, 50.0f);
                sub_CBCF0(player->view, 5, player->prop);
            }
        }
    }
    return result;
}

/* state 2: he walks. move: where to; side and ahead: how far, in the directions aside and forward */
void sub_258F50(Vec3 *move, int b, float side, float *aside, float *forward, float ahead)
{
    Prop *prop = dword_7B0C7C->prop;
    Chr *chr = prop->chr;
    float x = 0.0f, z = 0.0f;
    int slides = 0;
    float length = (float)sqrt((side * side) + (ahead * ahead));
    float limit = absFloat((1.0f / dword_4E8CEC) * SPEED(dword_7B0C7C) * dword_4E794C);
    Wall *wall;

    if (length > limit) {
        float part = limit / length;

        ahead = part * ahead;
        side = part * side;
    }
    if (byte_7DE456 == 17 && dword_7B0C7C->num == byte_7DE498) {
        if ((sub_42760(dword_7B0C7C->num) & 0x800) && prop->armour > 0.0f) {
            ahead *= 1.6f;
            side *= 1.6f;
            prop->armour -= 0.006f;
            prop->unk1D4 = dword_7DE318;
        }
    }
    if (dword_7B0C7C->unk156C > 0.0f) {
        float part = 1.0f - dword_7B0C7C->unk156C;

        ahead = part * ahead;
        side = part * side;
    }
    wall = chr->unkC00;
    if (wall && (wall->unk08 & 2)) {
        float uy = wall->points[1].pos.y - wall->points[2].pos.y;
        float vy = wall->points[1].pos.y - wall->points[0].pos.y;
        float uz = wall->points[1].pos.z - wall->points[2].pos.z;
        float vx = wall->points[1].pos.x - wall->points[0].pos.x;
        float vz = wall->points[1].pos.z - wall->points[0].pos.z;
        float ux = wall->points[1].pos.x - wall->points[2].pos.x;
        float nx, ny, nz, len;

        nx = vz * uy - uz * vy;
        ny = vx * uz - ux * vz;
        nz = ux * vy - vx * uy;
        len = (float)sqrt(nz * nz + ny * ny + nx * nx);
        if (len > ny) {
            float inv = 1.0f / len;

            x = inv * nx;
            z = inv * nz;
            move->x = SPEED(dword_7B0C7C) * dword_4E794C * x / dword_4E8CEC + dword_7B0C7C->unk0A8;
            move->y = dword_7B0C7C->unk0AC - 0.5f;
            move->z = SPEED(dword_7B0C7C) * dword_4E794C * z / dword_4E8CEC + dword_7B0C7C->unk0B0;
            slides = 1;
        }
    }
    if (!slides) {
        if (sub_59F90(prop, 0x40000)) {
            move->x = dword_7B0C7C->unk0A8;
            move->y = dword_7B0C7C->unk0AC;
            move->z = dword_7B0C7C->unk0B0;
        } else {
            if (S32(dword_7B0C7C, 0x11C) == 1) {
                move->x = F32(dword_7B0C7C, 0x120) + dword_7B0C7C->unk0A8;
                move->y = dword_7B0C7C->unk0AC;
                move->z = F32(dword_7B0C7C, 0x124) + dword_7B0C7C->unk0B0;
            } else {
                move->x = forward[0] * ahead + dword_7B0C7C->unk0A8;
                move->y = dword_7B0C7C->unk0AC;
                move->z = forward[1] * ahead + dword_7B0C7C->unk0B0;
            }
            move->x = aside[0] * side + move->x;
            move->z = aside[1] * side + move->z;
            move->x += dword_7B0C7C->unk0F4.x;
            move->y += dword_7B0C7C->unk0F4.y;
            move->z += dword_7B0C7C->unk0F4.z;
        }
    }
    if (!dword_4D1940 && dword_7B0C7C->controller >= 0) {
        if (sub_42760(dword_7B0C7C->num) & 0x800)
            move->y -= 0.05f;
        if (sub_42760(dword_7B0C7C->num) & 0x400)
            move->y += 0.05f;
    } else {
        MoveHit store;
        float height, before;
        int hit;

        move->y -= dword_4E794C * 0.02f;
        height = move->y;
        if (!chr->unkC00 || !(chr->unkC00->unk08 & 0x2000))
            sub_D9230(dword_7B0C7C->num, move, &dword_7B0C7C->yaw);
        height -= move->y;
        before = chr->floorHeight;
        if (dword_7B0C7C->flags & 0x10)
            hit = sub_C5B50(dword_7B0C7C->num, &dword_7B0C7C->place, move, dword_7B0C7C->wantedEyeHeight + dword_7B0C7C->eyeDist,
                            dword_7B0C7C->unk0A0, (int)&store, 1, 0);
        else
            hit = sub_C5B50(dword_7B0C7C->num, &dword_7B0C7C->place, move, dword_7B0C7C->wantedEyeHeight + dword_7B0C7C->eyeDist,
                            dword_7B0C7C->unk0A0, (int)&store, 1, 0);
        if (hit & 14) {
            Piece *piece = store.piece;

            if (piece || (piece = store.nearPiece))
                hit |= sub_258CE0(dword_7B0C7C, move, forward, ahead, &store, piece);
        }
        if (dword_7B0C7C->state == 2) {
            float step = (before - chr->floorHeight) - height;

            if (absFloat(step) <= 1.01f) {
                move->y = chr->floorHeight;
                F32(dword_7B0C7C, 0x9C) = step + F32(dword_7B0C7C, 0x9C);
                hit |= 1;
            }
        }
        if (!(hit & 1)) {
            playerSetState(dword_7B0C7C, 4);
            dword_7B0C7C->flags |= 0x200;
            if (slides) {
                dword_7B0C7C->unkFA0 = SPEED(dword_7B0C7C) * x / dword_4E8CEC;
                dword_7B0C7C->unkFA8 = SPEED(dword_7B0C7C) * z / dword_4E8CEC;
                chr->unkB1C = 0.0f;
            } else {
                dword_7B0C7C->unkFA0 = (aside[0] * side + forward[0] * ahead) / dword_4E794C;
                dword_7B0C7C->unkFA8 = (aside[1] * side + forward[1] * ahead) / dword_4E794C;
                chr->unkB1C = 0.0f;
                if (S32(dword_7B0C7C, 0x11C) == 1)
                    chr->unkB1C = 0.1f;
            }
        }
        if (chr->unkB1C < 0.0f || F32(dword_7B0C7C, 0x98) < 0.0f) {
            if (chr->unkB1C < -0.3f)
                chr->unkB1C = -0.3f;
            chr->unkB1C += dword_4E794C * 0.03f;
            F32(dword_7B0C7C, 0x98) += chr->unkB1C * dword_4E794C * 0.4f;
            if (F32(dword_7B0C7C, 0x98) > 0.0f)
                F32(dword_7B0C7C, 0x98) = 0.0f;
            if (F32(dword_7B0C7C, 0x98) + dword_7B0C7C->eyeHeight < 0.5f)
                F32(dword_7B0C7C, 0x98) = 0.5f - dword_7B0C7C->eyeHeight;
        } else if (F32(dword_7B0C7C, 0x98) > 0.0f) {
            F32(dword_7B0C7C, 0x98) -= dword_4E794C * 0.03f;
            if (F32(dword_7B0C7C, 0x98) < 0.0f)
                F32(dword_7B0C7C, 0x98) = 0.0f;
        }
    }
    dword_7B0C7C->unk0A8 = move->x;
    dword_7B0C7C->unk0AC = move->y;
    dword_7B0C7C->unk0B0 = move->z;
    sub_D1E20(dword_7B0C7C, dword_7B0C7C->unk0A8, dword_7B0C7C->unk0AC + F32(dword_7B0C7C, 0x98) + dword_7B0C7C->eyeHeight, dword_7B0C7C->unk0B0);
    chr->flags24 = chr->flags24 & ~8 | 1;
}

/* the first enemy that a ray from a player hits: a guess */
Prop *sub_259830(Player *player, Vec3 *from, Vec3 *to)
{
    Chr *own = &g_chrs[player->num];
    int i;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        Vec3 a, b;
        float size;
        if (i != player->num && (chr->prop->room & 0xFFFF) && !(chr->flags24 & 8) && own->team != chr->team && !(chrFlags(chr) & 0x18000)) {
            sub_D9510(chr, &a, &b, &size);
            if (sub_48FE0(from, to, &b, &a, size, (Vec3 *)((char *)player + 0xF88), (Vec3 *)((char *)player + 0xF94)))
                return chr->prop;
        }
    }
    return 0;
}

int sub_259D90(void)
{
    Chr *c = dword_7B0C7C->prop->chr;
    if ((dword_7B0C7C->state & 0x40)
        || ((c->unk094 || dword_7B0C7C->state == 0x80) && c->unk094 == c->unk098
            && !(dword_7B0C7C->state & 0x740) && sub_1B7E30(&dword_7B0C7C->gun[1]))
        || sub_56E90())
        return 1;
    return 0;
}

void sub_25A3B0(void)
{
    Prop *p = dword_7B0C7C->prop;
    Chr *c = p->chr;
    if ((!c->gun[1].prop && !c->gun[0].prop) || c->unk094 == 54) {
        sub_5C1C0(p->obj, 1, 0.4f);
        return;
    }
    if (g_animFlags[g_animIndex[p->obj->slot[0].anim]] & 0x100)
        sub_5C1C0(p->obj, 2, 0.4f);
    else
        sub_5C1C0(p->obj, 1, 0.4f);
}

void sub_25A420(Player *pl)
{
    int mode = byte_7DE455;
    Prop *p = pl->prop;
    Chr *c = p->chr;
    switch (mode) {
    case 10:
        chrSetTeam(c, 1);
        break;
    case 5:
        sub_9E720(p, sub_BC140);
        sub_D7570(c);
        break;
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 9:
        sub_D7570(c);
        break;
    }
}

/* the part of the screen for a player */
void sub_25A570(int player, Camera *camera)
{
    int halfW = dword_4E8CF0 >> 1;
    int halfH = dword_4E8CF4 >> 1;
    int n = sub_356800(player);
    float depth = dword_4D1920 + 8355841.0f;
    sub_55E40(camera, depth, 0.0f - depth, 256.0f);
    switch (sub_1CDAE0()) {
    case 1:
        if ((g_gameFlags & 0x40) && dword_7DE470 == 19)
            sub_55D90(camera, 0, 0, halfW - 1, dword_4E8CF4 - 1);
        else
            sub_55D90(camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
        break;
    case 2:
        switch (player) {
        case 0:
            sub_55D90(camera, 0, 0, dword_4E8CF0 - 1, halfH - 1);
            break;
        case 1:
            sub_55D90(camera, 0, halfH, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
            break;
        }
        break;
    case 3:
        switch (player) {
        case 0:
            sub_55D90(camera, 0, 0, dword_4E8CF0 - 1, halfH - 1);
            g_players[n].view->fov = 45.0f;
            break;
        case 1:
            sub_55D90(camera, 0, halfH, halfW - 1, dword_4E8CF4 - 1);
            g_players[n].view->fov = 55.0f;
            break;
        case 2:
            sub_55D90(camera, halfW, halfH, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
            g_players[n].view->fov = 55.0f;
            break;
        }
        break;
    case 4: {
        int y1 = player & 2 ? dword_4E8CF4 - 1 : (dword_4E8CF4 >> 1) - 1;
        int x1 = player & 1 ? dword_4E8CF0 - 1 : (dword_4E8CF0 >> 1) - 1;
        int y0 = player & 2 ? dword_4E8CF4 >> 1 : 0;
        int x0 = player & 1 ? dword_4E8CF0 >> 1 : 0;
        sub_55D90(camera, x0, y0, x1, y1);
        break;
    }
    }
}

void sub_25A780(Damage *hit)
{
    Chr *c = hit->target->player->prop->chr;
    if (byte_7DE456 == 18)
        sub_27C2F0(hit);
    if (byte_7DE456 == 12) {
        if (hit->weapon != hit->target)
            return;
        sub_126260(&c->fx, 0);
    }
    if (byte_7DE456 == 11 && hit->weapon == hit->target)
        dword_7B0C7C->flags |= 0x1000;
}

/* is a prop, or the head(?) of a character, within a distance of the current view and in sight */
int sub_25B7B0(Prop *prop, int unused, int unused2, float range)
{
    if (!prop)
        return 0;
    if ((prop->room & 0xFFFF) && !(prop->flags & 0x80000000) && (prop->flags & 1)) {
        int a, b;
        Vec3 v[2];
        int n = 1;
        float r2;
        v[0].x = prop->centre.x + prop->pos.x;
        v[0].y = prop->centre.y + prop->pos.y;
        v[0].z = prop->centre.z + prop->pos.z;
        if (prop->kind == 8) {
                        v[1].x = prop->chr->neckPos.x;
            v[1].y = prop->chr->neckPos.y;
            n = 2;
            v[1].z = prop->chr->neckPos.z;
        }
        r2 = range * range;
        do {
            float x, y, z;
            n--;
            x = v[n].x - dword_7B0CC0->unk27C.x;
            y = v[n].y - dword_7B0CC0->unk27C.y;
            z = v[n].z - dword_7B0CC0->unk27C.z;
            if ((z * z) + (y * y) + (x * x) < r2 && !worldToScreenXY(&v[n], &a, &b))
                return 1;
        } while (n);
    }
    return 0;
}

void sub_1B6690(void), sub_1B66A0(void), sub_2488D0(void);
Prop *sub_246EA0(void);

/* the prop with this id; the id is cleared when it is gone */
static __forceinline Prop *resolve(unsigned int *handle)
{
    if (*handle) {
        Prop *slot = &g_props[*handle >> 22];
        if (slot->id == *handle)
            return slot;
        *handle = 0;
    }
    return 0;
}

/* put a player on a path node: he leaves his screen, his vehicle and what he watches; with back his view starts again, with draw his gun is taken out again */
void sub_25C440(int n, int node, int flags, int back, int draw)
{
    Player *player = &g_players[n];
    Chr *chr = player->prop->chr;
    int gun = chr->unk09C;
    Prop *vehicle;

    if (draw) {
        sub_1B6600(chr);
        sub_1B6690();
    }
    sub_36CF10(sub_36CF00(player));
    vehicle = resolve(&chr->unkC08);
    if (vehicle)
        sub_17C740(vehicle, player->prop, 0, 0);
    if (sub_246EA0() == player->prop)
        sub_246E40();
    sub_2488D0();
    sub_D6F60(chr, node, flags, player->yaw);
    if (back || (dword_79094C == 4 && byte_7DE455 == 10 && g_numPlayers > 1 && (g_gameFlags & 0x200))) {
        playerSetState(player, 2);
        if (player->view->flags & 0x10000)
            player->view->flags &= ~0x10000;
        sub_CBCF0(player->view, 0, player->prop);
    }
    player->view->fov = viewGetFov(dword_7B0CC0);
    player->view->wantedFov = player->view->fov;
    if (draw) {
        sub_1B66A0();
        sub_1B6650(chr);
        if (!chr->unk094)
            chr->unk094 = gun;
        if (!chr->unk094)
            chr->unk094 = 1;
    }
}

void sub_25EEC0(void)
{
    int i;
    for (i = 0; i < g_numPlayers; i++) {
        Rec568 *it = &dword_75F5D0[i];
        it->unk04 = 0;
        it->checkpoint = 0;
        it->unk22C = 0;
    }
    memset(dword_75F5D0, 0, (g_numPlayers * sizeof(Rec568) + 15) & ~15);
    dword_75F5D4 = 0;
    dword_75F5D8 = 0;
}

void sub_25EF20(void)
{
    dword_75F5D8 = 0;
}

void sub_25F320(Prop *p)
{
    Chr *c = p->chr;
    ChrDef *r = c->def;
    AlarmState *s;
    if (r->unk6C && r->unk6C == sub_163830) {
        s = &dword_78B2E0[sub_25FA10(r->unk38)];
        if (s->prop && s->prop->kind == 8)
            c->target = s->prop;
        else
            c->target = 0;
    }
}

void sub_25F4C0(int i)
{
    ObjectiveState *b = &dword_7A2820[i];
    int need;
    sub_1622C0(i);
    if (b->done != 1) {
        if (sub_25F370(dword_74C36C->objectives[i].unk30, &need) == need)
            b->done = 1;
    }
}

void sub_25F630(int n)
{
    ChrDef *s = &dword_74C36C->objectives[n];
    ObjectiveState *b = &dword_7A2820[n];
    int i;
    for (i = 0; i < 20; i++) {
        if ((s->alarms & (1 << i)) && dword_7A2D80[i].active) {
            b->done = 1;
            return;
        }
    }
    sub_25F520(n);
}

void sub_25F9C0(AlarmSetup *src)
{
    if (dword_78B520 < 18) {
        AlarmState *s = &dword_78B2E0[dword_78B520];
        s->id = src->id;
        s->alarms = src->alarms;
        s->setOffBy = src->setOffBy;
        s->seconds = src->seconds;
        s->flags = src->flags;
        s->prop = 0;
        s->state = 0;
        s->time = 0;
        dword_78B520++;
    }
}
