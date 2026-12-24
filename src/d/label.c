/* Queued 3D labels and preloaded textures (0x12C130-0x12C730). */
#include "actors.h"
#include "draw.h"
#include "effects.h"
#include "game.h"
#include <math.h>
#include "level.h"
#include "maths.h"
#include "model.h"
#include "rooms.h"
#include "texture.h"

extern int dword_4E66A8[2];
int sub_240580(void);

typedef struct {            /* 0x18 bytes */
    int  player;
    int  unk04;
    Vec3 pos;
    int  unk14;
} Label;

extern Label g_labels[8];

extern struct { int unk00[2]; Vec3 unk08, unk14; } unk_4E6678;
extern void *dword_7ABF60;
extern Vec3 dword_7ABF64, dword_7ABF70;
extern float dword_7ABF7C;
extern int dword_4E66B0;                /* number of the pictures of a label */
extern float flt_4E66B4, flt_4E66B8;
extern float dword_4E66BC[], flt_4E670C[];
extern int dword_4E675C[];
extern Vec4 dword_4E67AC[];

void  sub_12C3A0(Label *);
int   sub_2BE260(void);
int   sub_2BE670(int);

void sub_12C130(void)
{
    dword_7ABF60 = &unk_4E6678;
    dword_7ABF7C = 1.0f;
    dword_7ABF64.x = unk_4E6678.unk08.x;
    dword_7ABF64.y = unk_4E6678.unk08.y;
    dword_7ABF64.z = unk_4E6678.unk08.z;
    dword_7ABF70.x = unk_4E6678.unk14.x;
    dword_7ABF70.y = unk_4E6678.unk14.y;
    dword_7ABF70.z = unk_4E6678.unk14.z;
}

void sub_12C1B0(int a)
{
    int filter = sub_19D70(2);
    int blend = sub_19650(2);

    sub_19D70(filter);
    sub_19650(blend);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
}

static __inline RoomMesh *partOf(ObjModel *model, int part)
{
    return (RoomMesh *)model + (part - model->numParts);
}


/* the lamps of a prop from those of its model; moving: with the matrices of its parts */
void sub_12C1F0(Prop *prop, int moving)
{
    Mtx m;
    int i, k, n = 0;

    sub_A14B0(&m, prop, 1, 0);
    for (i = 0; i < prop->obj->model->numParts; i++) {
        RoomMesh *part = partOf(prop->obj->model, i);
        for (k = 0; k < part->unk5A; k++) {
            MeshRec48 *def = &part->unkB4[k];
            PropLamp  *lamp = prop->unk200[n++];
            if (!moving) {
                lamp->def = def;
                lamp->level = 1.0f;
                lamp->pos.x = def->pos.x;
                lamp->pos.y = def->pos.y;
                lamp->pos.z = def->pos.z;
                lamp->dir.x = def->dir.x;
                lamp->dir.y = def->dir.y;
                lamp->dir.z = def->dir.z;
            } else {
                int matrix;
                lamp->pos.x = def->pos.x;
                lamp->pos.y = def->pos.y;
                lamp->pos.z = def->pos.z;
                lamp->dir.x = def->dir.x;
                lamp->dir.y = def->dir.y;
                lamp->dir.z = def->dir.z;
                matrix = part->matrix;
                matTransformPoint(prop->obj->mtx + matrix * 16, &lamp->pos);
                matRotateVec(prop->obj->mtx + matrix * 16, &lamp->dir);
            }
            matTransformPoint(&m, &lamp->pos);
            matRotateVec(&m, &lamp->dir);
        }
    }
}

void sub_12C370(void)
{
    int i;

    if (sub_240580())
        for (i = 0; i < 2; i++)
            texLoad(dword_4E66A8[i]);
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define ASPECT (((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458))

/* a row of lights on the line from the place through the middle of the screen */
void sub_12C3A0(Label *label)
{
    Vec4 v;
    float inv;
    Vec3 at;

    matTransformPoint4(dword_7B0CC0->mtx20C, &label->pos, &v);
    inv = 1.0f / v.w;
    at.x = v.x * inv;
    at.y = v.y * inv;
    at.z = v.z * inv;
    if (v.z >= 0.0f && at.z >= 0.0f && at.x >= -1.0f && at.x <= 1.0f && at.y >= -1.0f && at.y <= 1.0f) {
        float far_ = (float)sqrt(at.y * at.y + at.x * at.x);
        float strength = MIN(1.4f - far_, 1.0f);
        int alpha, i;

        alpha = (int)(unsigned int)(((unsigned int)label->unk14 * strength) * flt_4E66B8);
        for (i = 0; i < dword_4E66B0; i++) {
            int texture = texGetId(dword_4E66A8[dword_4E675C[i]]);
            int width = g_texTable->info[texture].width << 4;
            int height = g_texTable->info[texture].height << 4;
            unsigned int colour = ((((((unsigned int)(dword_4E67AC[i].x * 127.0f) << 8) | (unsigned int)(dword_4E67AC[i].y * 127.0f)) << 8)
                | (unsigned int)(dword_4E67AC[i].z * 127.0f)) << 8) | alpha;
            float sx = (dword_7E71C8->halfWidth * dword_4E66BC[i]) * at.x + dword_7E71C8->cx;
            float sy = (0.0f - (dword_7E71C8->halfHeight * dword_4E66BC[i]) * at.y) + dword_7E71C8->cy;
            float scale = sub_1CDAE0() > 1 ? 0.5f : 1.0f;
            float w = ((viewGetFov(dword_7B0CC0) / dword_7B0CC0->unk384) * flt_4E670C[i] * scale) * flt_4E66B4 * 256.0f;
            float h = ASPECT * w;

            sub_1ED50(texture);
            sub_1B7B0(sx - w, sy - h, sx + w, sy + h, 0, 0, width, height, colour);
        }
    }
}

void labelsDraw(void)
{
    int i;
    sub_19D70(2);
    for (i = 0; i < g_numLabels; i++)
        if (g_labels[i].player == dword_7B0CC0->num)
            sub_12C3A0(&g_labels[i]);
}

void labelAdd(int player, int a, Vec3 *pos, int b)
{
    Label *l;
    if (g_numLabels < 8) {
        l = &g_labels[g_numLabels++];
        l->player = player;
        l->unk04 = a;
        l->pos.x = pos->x;
        l->pos.y = pos->y;
        l->pos.z = pos->z;
        l->unk14 = b;
    }
}

void sub_12C730(void)
{
    int i, t;
    texLoad(482);
    texLoad(173);
    texLoad(248);
    texLoad(246);
    texLoad(247);
    texLoad(245);
    for (i = 0; i < sub_2BE260(); i++) {
        t = sub_2BE670(i);
        if (t != -1)
            texLoad(t);
    }
}
