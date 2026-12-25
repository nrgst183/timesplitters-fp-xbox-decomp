/* 0x25B910: the prop that a player means by a place on the screen */
#include <math.h>
#include <stdlib.h>
#include "j.h"
#include "level.h"
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "rooms.h"
#include "worldcalls.h"
#include "matchvars.h"



#define SQ(x) ((x) * (x))

/* the best of the props whose middle is within width and height of the place x, y (-1 to 1), nearer than reach and not hidden */
int sub_25B910(float x, float y, float width, float height, float reach, Prop **found, float *distance, int arg)
{
    float score[20];
    Prop *props[20];
    Vec3 pos[20];
    Vec3 dir;
    Prop *prop;
    int count = 0;
    int i, j, k, hidden;
    int cx, cy;

    *found = 0;
    cx = dword_7E71C8->cx - (int)((int)(dword_7E71C8->halfWidth * -0.8f) * x);
    cy = dword_7E71C8->cy - (int)((int)(dword_7E71C8->halfHeight * -0.8f) * y);
    for (prop = dword_7B4CB8 = dword_7B4CC0; prop; prop = dword_7B4CB8 = dword_7B4CB8->next) {
        if ((prop->flags & 0x60) && (prop->room & 0xFFFF) && !(prop->flags & 0x80000000) && (prop->flags & 1)
            && (!dword_78B540 || dword_78B540(arg, prop))) {
            Vec3 places[2];
            int n = 1;
            places[0].x = prop->centre.x + prop->pos.x;
            places[0].y = prop->centre.y + prop->pos.y;
            places[0].z = prop->centre.z + prop->pos.z;
            if (prop->kind == 8) {
                Chr *chr = prop->chr;
                places[1].x = chr->neckPos.x;
                places[1].y = chr->neckPos.y;
                n = 2;
                places[1].z = chr->neckPos.z;
            }
            while (n--) {
                float square;
                int sx, sy, dx, dy;
                dir.x = places[n].x - dword_7B0CC0->unk27C.x;
                dir.y = places[n].y - dword_7B0CC0->unk27C.y;
                dir.z = places[n].z - dword_7B0CC0->unk27C.z;
                square = (dir.z * dir.z) + (dir.y * dir.y) + (dir.x * dir.x);
                if (square < SQ(reach) && !worldToScreenXY(&places[n], &sx, &sy)) {
                    dx = cx - sx;
                    dy = cy - sy;
                    if (abs(dx) < width && abs(dy) < height && count < 20
                        && (!dword_78B550 || dword_78B550(arg, prop, (float)cx, (float)cy, reach))) {
                        if (dword_78B544)
                            score[count] = SQ(dword_78B544(arg, prop, square, (float)dx, (float)dy));
                        else
                            score[count] = square;
                        if (dword_78B548) {
                            float less = dword_78B548(arg, prop, (float)dx, (float)dy);
                            score[count] -= less * less;
                        }
                        pos[count].x = places[n].x;
                        pos[count].y = places[n].y;
                        pos[count].z = places[n].z;
                        props[count] = prop;
                        count++;
                    }
                }
            }
            if (count >= 20)
                break;
        }
    }
    if (!count)
        return 0;

    for (i = count - 2; i >= 0; i--) {
        int sorted = 1;
        for (j = 0; j <= i; j++) {
            if (score[j] > score[j + 1]) {
                float s = score[j];
                Prop *p = props[j];
                float px = pos[j].x, py = pos[j].y, pz = pos[j].z;
                props[j] = props[j + 1];
                score[j] = score[j + 1];
                pos[j].x = pos[j + 1].x;
                pos[j].y = pos[j + 1].y;
                pos[j].z = pos[j + 1].z;
                props[j + 1] = p;
                score[j + 1] = s;
                pos[j + 1].x = px;
                pos[j + 1].y = py;
                pos[j + 1].z = pz;
                sorted = 0;
            }
        }
        if (sorted)
            break;
    }

    hidden = dword_7B0C7C->prop->flags & 0x60;
    dword_7B0C7C->prop->flags &= ~hidden;
    for (k = 0; k < count; k++) {
        if (dword_78B54C) {
            if (!dword_78B54C(arg, props[k], x, y, reach))
                continue;
        } else {
            int bits = props[k]->flags & 0x60;
            props[k]->flags &= ~bits;
            dir.x = pos[k].x - dword_7B0CC0->unk27C.x;
            dir.y = pos[k].y - dword_7B0CC0->unk27C.y;
            dir.z = pos[k].z - dword_7B0CC0->unk27C.z;
            if (sub_88C60(dword_7B0CC0->room, &dword_7B0CC0->unk27C, &dir, 0, 0, 0, 0, 0x2010070, 24, 0)) {
                props[k]->flags |= bits;
                continue;
            }
            props[k]->flags |= bits;
        }
        *found = props[k];
        if (distance) {
            dir.x = props[k]->pos.x - dword_7B0CC0->unk27C.x;
            dir.y = props[k]->pos.y - dword_7B0CC0->unk27C.y;
            dir.z = props[k]->pos.z - dword_7B0CC0->unk27C.z;
            *distance = (float)sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        }
        break;
    }
    dword_7B0C7C->prop->flags |= hidden;
    return *found != 0;
}
