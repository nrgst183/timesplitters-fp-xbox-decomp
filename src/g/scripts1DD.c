#include "scripts.h"
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "maths.h"
#include "model.h"
#include "rooms.h"
#include "weapons.h"

/* Props that sway, 0x1DDE30 to 0x1DE250: models 47 to 51 */

float sub_AB530(Vec3 *, Vec3 *);
void  sub_AB050(Prop *);
void  sub_AB380(Prop *);
void  sub_116680(Vec3 *pos, int unused, Vec3 *a);
void  sub_257860();             /* takes one argument although two are passed */

/* damage of the model 50: swings away from the shot, and breaks */
void sub_1DDE30(Damage *hit)
{
    Prop *prop = hit->target;
    BreakData *data = prop->data;

    if (hit->direction) {
        if (prop->heading >= 180.0f)
            data->unk0F0 += hit->direction->z * data->hitSensitivity * hit->amount;
        else
            data->unk0F0 -= hit->direction->z * data->hitSensitivity * hit->amount;
        data->unk0F4 += hit->direction->x * data->hitSensitivity * hit->amount;
    }
    if (prop->health > 0.0f) {
        prop->health -= hit->amount;
        if (prop->health <= 0.0f) {
            if (prop->flags & 0x10000)
                sub_E0520(prop);
            prop->health = 0.0f;
            prop->obj->shownParts &= ~2;
            prop->obj->shownParts |= 4;
            sub_1129B0(prop);
        }
    }
}

/* moved by the wind */
void sub_1DDF10(Prop *prop)
{
    BreakData *data = prop->data;
    Vec3 wind;
    int i;

    sub_116680(&prop->pos, prop->roomNum, &wind);
    data->unk0F0 += data->windSensitivity * dword_4E794C * wind.x;
    data->unk0F4 += data->windSensitivity * dword_4E794C * wind.z;
    for (i = 0; i < dword_4E7944; i++)
        sub_AB050(prop);
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        matFromEuler(prop->obj->mtx + i * 16, DEG(data->unk0E8), 0.0f, DEG(data->unk0EC));
}

void sub_1DE020(Damage *ride)
{
    BreakData *data = ride->target->data;

    if (ride->direction)
        data->speed += sub_AB530(ride->direction, &data->unk0BC) * data->hitSensitivity * ride->amount;
    sub_257760(ride);
}

void sub_1DE070(Prop *prop)
{
    BreakData *data = prop->data;
    int i;

    for (i = 0; i < dword_4E7944; i++)
        sub_AB380(prop);
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        matFromAxisAngle(prop->obj->mtx + i * 16, &data->unk0B0.x, DEG(data->angle));
}

/* scroll the texture coordinates of the parts after the first: part 1 along y, the others along x.
   The copy goes by plain float pointers, as the colours do in prop.c and walker53.c */
void sub_1DE100(Prop *prop)
{
    RoomMesh *meshes = (RoomMesh *)prop->obj->model - prop->obj->model->numParts;
    float *data = prop->data;
    int part;

    for (part = 1; part < prop->obj->model->numParts; part++) {
        RoomMesh *mesh = &meshes[part];
        float speed = 0.03f;
        float dt;
        int buffer, count, i;
        float *phase = &data[part + 6];

        if (part != 1)
            speed = 0.06f;
        dt = 1.0f / dword_4E8CEC;
        *phase += (dt * speed) * dword_4E794C;
        while (*phase > 1.0f)
            *phase -= 1.0f;
        sub_96A40(prop->obj, part, 1, 2);
        buffer = sub_968C0(prop->obj, part, 1, 2, 0, 0, &count);
        if (buffer) {
            float *in = (float *)mesh->unk00[1][2];
            float *out = (float *)buffer;

            for (i = 0; i < count; i++) {
                if (part == 1) {
                    out[0] = in[0];
                    out[1] = in[1] + data[7];
                } else {
                    out[0] = *phase + in[0];
                    out[1] = in[1];
                }
                out[2] = in[2];
                out += 3;
                in += 3;
            }
        }
    }
}

/* called for a new prop */
void sub_1DE250(Prop *prop, void *setup)
{
    BreakData *data;

    switch (prop->modelNum) {
    case 51:
        sub_A5CE0(prop, 3, sub_1DE100);
        break;
    case 47:
        data = prop->data;
        sub_257860(prop, setup);
        sub_9E720(prop, sub_1DE020);
        sub_966E0(prop->obj, 1, 0.0f);
        data->unk0B0.x = 0.0f;
        data->unk0B0.y = 0.0f;
        data->unk0B0.z = -1.0f;
        data->unk0BC.x = 1.0f;
        data->unk0BC.y = 0.0f;
        data->unk0BC.z = 0.0f;
        data->hitSensitivity = 5.0f;
        data->windSensitivity = 0.0f;
        data->gravity = 5.0f;
        data->damping = 0.9f;
        data->limit = 80.0f;
        data->unk0DC = 0.0f;
        sub_A5CE0(prop, 3, sub_1DE070);
        prop->unk032 = 2;
        break;
    case 48:
        prop->obj->shownParts |= 2;
        prop->flags |= 0x10;
        prop->flags09C |= 4;
        sub_9E720(prop, sub_BD650);
        prop->maxHealth = 1.1f;
        prop->health = 1.1f;
        prop->unk1DC = 0.5f;
        break;
    case 50:
        data = prop->data;
        prop->obj->shownParts |= 2;
        prop->flags |= 0x10;
        sub_9E720(prop, sub_1DDE30);
        prop->maxHealth = 1.0f;
        prop->health = 1.0f;
        sub_966E0(prop->obj, 1, 0.0f);
        data->hitSensitivity = 10.0f;
        data->windSensitivity = 0.25f;
        data->gravity = 3.0f;
        data->damping = 0.9f;
        data->limit = 80.0f;
        data->unk0DC = 0.0f;
        sub_A5CE0(prop, 3, sub_1DDF10);
        prop->unk032 = 2;
        break;
    case 49:
        prop->flags |= 0x10;
        prop->obj->shownParts |= 2;
        prop->maxHealth = 1.0f;
        prop->health = 1.0f;
        prop->flags09C |= 0x100102;
        sub_9E720(prop, sub_BD190);
        break;
    }
}
