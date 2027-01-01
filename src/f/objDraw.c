/* 0x18EA90 - 0x18FEAC, drawing one part of an object, an object in two layers, and the kinds of drawing that the pieces of a model get.
   Names are guesses. */
#include "draw.h"
#include "effects.h"
#include "maths.h"
#include "model.h"
#include "propparts.h"
#include "rooms.h"
#include "sound.h"
#include "system.h"
#include "game.h"
#include "maths.h"
#include "drawstate.h"
#include "scenes.h"
#include "../a/effect.h"
#include "../d/room_light.h"
#include "drawcalls.h"
#include "worldcalls.h"

int   sub_94620(Material *materials, int index);

static __inline void vec4Set(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

/* the constants of an effect: the plain light, then three lights of three each (where from, colour, from which to which distance) */
extern Vec4 dword_6653A8;           /* the eye */
extern Material unk_4E8D00;         /* for pieces without one */
extern int dword_6B7ABC, dword_6B7AC8;      /* triangles of rooms, and of the room the player is in */
extern short *dword_55F978;         /* where the next index goes */

void  sub_8F470(void);
void  sub_8F490(void);
void  sub_8F4E0(int flags, int texture);
float *sub_948B0(Material *material, ObjPartTex *partTex, int slot);
int   sub_949C0(ModelSurface *surface);
int   sub_19380(int *pos, int posStride, int *colour, int colourStride, int *colour2, int colour2Stride, int *place, int placeStride, int *weight, int weightStride,
                int *normal, int normalStride, int count);
void  sub_1535B0(void *matrix, float scale);
void  sub_8EAC0(Prop *prop, int part, RoomMesh *mesh, Mtx *view, Mtx *world, int);

#define SHORT_NORMALS 0x40          /* ObjModel.flags: normals packed in one word */
#define NO_NEAR 0.0001f
#define BYTE_OF(c, n) (((unsigned int)(c) >> ((n) * 8)) & 0xFF)

/* draw one part of an object, in one of three passes: its vertices from the card or, when the object has buffers of its own, copied for this once;
   the matrices and the light for the effect of each surface; the indices once for each pass of the effect */
/* FORM UNCERTAIN: that `own` starts at 0 is a guess; nobody reads that value and no instruction shows it. Shown: behind the loop over the surfaces the original loads pass, o, mesh (0x18F794 to 0x18F7A2);
   our compiler does that when a pointer of the head has a start value, `materials = 0` gives the same bytes. Pointers that are set to 0 and set again unread stand in the original at 0x60061 and 0x6F700.
   Guesses: that the second colour is set behind the first and normalStride beside colourStride (found by trying: it puts the start values at 0x18EC50 right); that the two uses of view are distinct locals.
   Slot 9 can retain the first view for effect dispatch after the setup block. Keep it alive through deselection. This does not establish initialization on other paths.
   Prior difftest INCOMPLETE (seeds 1, 77, 5303: instruction limit; no conclusive run). On 100 made-up valid records the same, 972 of 975 instructions run; the three others are the
   correction of two unsigned bytes, which no input reaches, and a filler */
void sub_18EA90(ObjInst *o, int part, int pass, int player)
{
    int changed = 0, direct = 0;
    ObjModel *model;
    Prop *prop;
    RoomMesh *parts, *mesh;
    ObjPartTex *partTex;
    Material *materials;
    ObjBuffers *own = 0;
    float *matrices;
    Mtx plain, world, turned, both, scale;
    ModelSurface *surface;
    SurfaceIndices *batch;
    int *lists;

    sub_22FF0();
    sub_8F470();
    model = o->model;
    prop = o->prop;
    parts = (RoomMesh *)model - model->numParts;
    mesh = &parts[part];
    partTex = o->partTex ? o->partTex : model->partTex;
    materials = o->partAnim ? (Material *)o->partAnim : model->materials;
    own = o->buffers ? &o->buffers[part * 3 + pass] : 0;
    if (own && (own->b[0] || own->b[1] || own->b[2] || own->b[4] || own->b[3]))
        changed = 1;
    matrices = (float *)o->unk020[player];
    sub_153240(&plain);
    sub_A14B0(&world, prop, 1, player);
    if (!pass) {
        dword_6B7AB0 += mesh->unk70;
        dword_6B7AB4 += mesh->unk72;
        if (!dword_7B0CC0->num && prop->kind == 2) {
            dword_6B7ABC += mesh->unk72;
            if (dword_7B0CC0->room == prop->modelNum - 2311)
                dword_6B7AC8 += mesh->unk72;
        }
    }
    surface = mesh->unk60[pass];
    batch = mesh->unkBC[pass];
    lists = mesh->unk00[pass];
    if (surface) {
        int *pos = (int *)lists[1];
        int *uv = (int *)lists[2];
        int *normal = (int *)lists[3];
        int *colour = (int *)lists[4];
        int *colour2 = 0;
        int *tangent = (int *)lists[5];
        int colourStride = 1;
        int normalStride = model->flags & SHORT_NORMALS ? 2 : 4;
        float dark = 0.0f;
        int first = 0;
        int shared = 1;
        int *weight;
        int mode;
        int *flicker;
        float *matrix;
        Mtx view;

        if (own && changed) {
            pos = own->b[1] ? (int *)own->b[1] : (int *)lists[1];
            uv = own->b[2] ? (int *)own->b[2] : (int *)lists[2];
            colour = own->b[4] ? (int *)own->b[4] : (int *)lists[4];
            normal = own->b[3] ? (int *)own->b[3] : (int *)lists[3];
            shared = 0;
        }
        flicker = mesh->flicker;
        if (flicker) {
            dark = 1.0f - sub_1570B0(flicker + 1, *flicker);
            colour2 = colour + 1;
            colourStride = 2;
        }
        if (mesh->type == 1 || mesh->type == 2 || mesh->type == 3)
            weight = pos + 3;
        else
            weight = 0;
        if (shared) {
            int format = 1;

            if (normal)
                format |= model->flags & SHORT_NORMALS ? 0x8000 : 0x40;
            if (colour) {
                format |= 8;
                if (colour2)
                    format |= 0x20000;
            }
            if (uv)
                format |= 0x80;
            if (weight)
                format |= 0x10;
            if (tangent)
                format |= model->flags & SHORT_NORMALS ? 0x10000 : 0x100;
            sub_1E7F0(6, weight, 16, 0);
            sub_1E7F0(0, pos, 16, 0);
            sub_1E7F0(2, colour, colourStride * 4, 0);
            sub_1E7F0(3, colour2, colourStride * 4, 0);
            sub_1E7F0(1, uv, 12, 0);
            sub_1E7F0(4, normal, normalStride * 4, 0);
            sub_204B0(format);
            direct = 1;
        } else {
            int count = sub_949C0(mesh->unk60[pass]);

            if (mesh->type == 1 || mesh->type == 2 || mesh->type == 3)
                first = sub_19380(pos, 4, colour, colourStride, colour2, colourStride, uv, 3, pos + 3, 4, normal, normalStride, count);
            else
                first = sub_19380(pos, 4, colour, colourStride, colour2, colourStride, uv, 3, 0, 0, normal, normalStride, count);
        }
        if (normal)
            mode = weight ? 0xD0 : 0x90;
        else
            mode = 0x10;
        if (uv)
            mode |= 4;
        if (colour) {
            mode |= 2;
            if (colour2)
                mode |= 0x10000000;
        }
        if (prop->kind == 2)
            matrix = (float *)&plain;
        else
            matrix = o->mtx + mesh->matrix * 16;
        if (mesh->type) {
            dword_665268[1] = matrices + parts[mesh->parent].matrix * 16;
            dword_665268[2] = matrices + parts[mesh->child].matrix * 16;
            if (mesh->matrix >= 0)
                dword_665268[3] = matrices + mesh->matrix * 16;
        } else {
            float *projection = dword_665268[0];

            sub_1530E0(&turned, matrices + mesh->matrix * 16);
            matMul(&both, projection, &turned);
            dword_665268[1] = (float *)&turned;
            dword_665268[2] = (float *)&both;
        }
        if (o->unk078) {
            float *light = (float *)o->unk078;
            int k;

            vec4Set(&dword_665308[0], o->ambient.x, o->ambient.y, o->ambient.z, 0.5f);
            for (k = 0; k < 3; k++) {
                vec4Set(&dword_665308[1 + k * 3], light[0], light[1], light[2], light[3]);
                light += 4;
                vec4Set(&dword_665308[1 + k * 3 + 1], light[0], light[1], light[2], light[3]);
                light += 4;
                vec4Set(&dword_665308[1 + k * 3 + 2], light[0], light[1], light[1] - light[0] < NO_NEAR ? 1.0f : 1.0f / (light[1] - light[0]), 0.0f);
                light += 2;
            }
        }
        for (; surface->last >= 0; surface++, batch++) {
            Material *material = surface->material >= 0 ? &materials[surface->material] : &unk_4E8D00;
            int state, effect, texture, passes, i, n;

            if (!batch->index || material->unk18 == 2 || material->unk18 == 1)
                continue;
            state = mode;
            effect = 0;
            if (o->unk07C >= 0)
                effect = o->unk07C;
            else if (surface->unk08 >= 0 && surface->unk08 < 55)
                effect = surface->unk08;
            if (material->flags & 0x80) {
                if (material->flags & 0x100)
                    dword_6652E0[2] = material->slot[2].tex;
                else
                    dword_6652E0[2] = partTex[material->slot[2].tex].texture;
            }
            if (uv && surface->material >= 0) {
                texture = materialGetTex0(material, partTex);
                sub_8F4E0(material->flags, texture >= 0 ? partTex[texture].texture : -1);
                if (material->slot[1].tex >= 0)
                    dword_6652E0[1] = partTex[material->slot[1].tex].texture;
                if (material->slot[3].tex >= 0)
                    dword_6652E0[3] = partTex[material->slot[3].tex].texture;
                if ((unk_476270[effect].unk0C & 4) || material->slot[3].tex >= 0 || surface->last == 7 || (material->flags & 4)) {
                    float *moved;

                    if (material->slot[0].tex >= 0) {
                        state |= 0x400000;
                        moved = sub_948B0(material, partTex, 0);
                        dword_665268[5] = moved ? moved : (float *)&plain;
                    }
                    if (material->slot[1].tex >= 0) {
                        state |= 0x800000;
                        moved = sub_948B0(material, partTex, 1);
                        dword_665268[6] = moved ? moved : (float *)&plain;
                    }
                    if (material->slot[2].tex >= 0) {
                        state |= 0x1000000;
                        moved = sub_948B0(material, partTex, 2);
                        dword_665268[7] = moved ? moved : (float *)&plain;
                    }
                    if (material->slot[3].tex >= 0) {
                        state |= 0x2000000;
                        moved = sub_948B0(material, partTex, 3);
                        if (moved) {
                            dword_665268[8] = moved;
                        } else {
                            sub_1535B0(&scale, 5.0f);
                            dword_665268[8] = (float *)&scale;
                        }
                    }
                    if (state & 0x3C00000) {
                        if (effect) {
                            if (effect == 29)
                                effect = 38;
                        } else {
                            effect = 24;
                        }
                    }
                }
                if (effect == 2 || effect == 39 || effect == 40 || effect == 50 || effect == 51 || effect == 52) {
                    Vec3 eye;

                    eye.x = dword_7B0CC0->unk27C.x;
                    eye.y = dword_7B0CC0->unk27C.y;
                    eye.z = dword_7B0CC0->unk27C.z;
                    if (!prop->unk031) {
                        matMul(&view, matrix, &world);
                    } else {
                        matMul(&view, &world, dword_7B0CC0->mtx210);
                        sub_153650(&view, matrix);
                    }
                    dword_665268[9] = (float *)&view;
                    vec4Set(&dword_6653A8, eye.x, eye.y, eye.z, 0.0f);
                } else if (effect == 29 || effect == 38) {
                    RoomLight *light = roomLightGet(prop->roomNum);

                    if (light) {
                        vec4Set(&dword_665308[0], BYTE_OF(light->unk10, 0) * 0.001953125f, BYTE_OF(light->unk10, 1) * 0.001953125f,
                                BYTE_OF(light->unk10, 2) * 0.001953125f, 1.0f);
                        vec4Set(&dword_665308[1], BYTE_OF(light->colour, 0) * 0.0039215689f, BYTE_OF(light->colour, 1) * 0.0039215689f,
                                BYTE_OF(light->colour, 2) * 0.0039215689f, 1.0f);
                    }
                } else if (effect == 41 || effect == 42) {
                    vec4Set(&dword_665308[0], dark, 1.0f - dark, 0.0f, 0.0f);
                }
            } else {
                dword_6652E0[0] = -1;
            }
            sub_2A2D0(effect);
            passes = sub_2A360();
            for (i = 0; i < passes; i++) {
                unsigned short *index = batch->index;

                sub_2A310(i);
                if (direct) {
                    sub_2A340();
                    sub_1E7D0(2, index, batch->count);
                } else {
                    sub_18FF0(2, state, batch->count);
                    for (n = 0; n < batch->count; n++)
                        *dword_55F978++ = first + *index++;
                    sub_22FF0();
                }
            }
            sub_2A320();
        }
        sub_2A2D0(-1);
    }
    sub_8F490();
    if (dword_7B0CC0 && (dword_7B0CC0->flags & 0x10) && !pass && mesh->numLights > 0) {
        Mtx view, result;

        if (prop->unk032 == 3) {
            if (!prop->unk031) {
                matMul(&result, &world, dword_7B0CC0->mtx208);
                matMul(&view, prop->obj->mtx, &result);
            } else {
                matMul(&view, prop->obj->mtx, &world);
            }
        } else {
            if (!prop->unk031)
                matMul(&view, &world, dword_7B0CC0->mtx20C);
            else
                matMul(&view, &world, dword_7B0CC0->mtx204);
        }
        if (o->mtx) {
            matMul(&world, prop->obj->mtx + part * 16, &world);
            matMul(&view, prop->obj->mtx + part * 16, &view);
        }
        sub_8EAC0(prop, part, mesh, &view, &world, player);
    }
}

/* an object with other matrices, twice: the second time over the first one */
void sub_18F8E0(ObjInst *obj, int pass, int unused)
{
    int blend = sub_19640();
    int filter = sub_19D50();
    int i = obj->model->numParts;
    int old;
    RoomMesh *mesh;
    Mtx *from, *to;

    if (obj->mtx)
        sub_A1B80(obj->prop);
    mesh = (RoomMesh *)obj->model - i;
    from = (Mtx *)obj->unk020[0];
    to = (Mtx *)dbAlloc(i * 64);
    for (; i > 0; i--, mesh++)
        sub_1531D0(&to[mesh->matrix], &from[mesh->matrix]);
    switch (pass) {
    case 0:
        sub_19D70(0);
        sub_19650(4);
        break;
    case 1:
        sub_19D70(1);
        sub_19650(2);
        break;
    case 2:
        sub_19D70(1);
        sub_19650(5);
        break;
    }
    old = stateSet(6, 0x900);
    sub_8F950(obj, pass, 0);
    switch (pass) {
    case 0:
        sub_19D70(16);
        sub_19650(2);
        break;
    case 1:
        sub_19D70(16);
        sub_19650(2);
        break;
    case 2:
        sub_19D70(16);
        sub_19650(0);
        break;
    }
    sub_19D40(20);
    stateSet(6, 0x901);
    sub_8F950(obj, pass, 0);
    sub_19650(blend);
    sub_19D70(filter);
    stateSet(6, old);
}

/* the same with a colour and a direction for its shader */
void sub_18FA20(ObjInst *obj, int pass, Vec3 *dir, int unused, unsigned int colour)
{
    sub_94290(obj, 32);
    dword_665308[0].x = (colour >> 24) * 0.0039215689f;
    dword_665308[0].y = ((colour >> 16) & 0xFF) * 0.0039215689f;
    dword_665308[0].z = ((colour >> 8) & 0xFF) * 0.0039215689f;
    dword_665308[0].w = 1.0f;
    vec4Set(&dword_665308[1], dir->x, dir->y, dir->z, 10.0f / 255.0f);
    sub_18F8E0(obj, pass, unused);
}

/* choose how each piece of a model is drawn, from its kind and what its material has */
void sub_18FB10(ObjModel *model)
{
    RoomMesh *mesh = (RoomMesh *)model - model->numParts;
    Material *materials = model->materials;
    int i, k;

    for (i = 0; i < model->numParts; i++, mesh++) {
        for (k = 0; k < 3; k++) {
            ModelSurface *s;

            s = mesh->unk60[k];
            while (s && s->last >= 0) {
                Material *m;

                if (s->material < 0) {
                    s++;
                    continue;
                }
                m = &materials[s->material];
                switch (s->last) {
                case 0:
                case 11:
                    if (m->slot[3].tex >= 0) {
                        s->unk08 = 34;
                    } else if (sub_94620(materials, s->material)) {
                        s->last = 7;
                        s->unk08 = 24;
                    } else if (m->flags & 0x8000) {
                        s->unk08 = 24;
                    } else if (m->flags & 0x40300000) {
                        s->unk08 = m->flags & 0x100000 ? 40 : m->flags & 0x40000000 ? 39 : 2;
                    } else {
                        s->unk08 = m->flags & 0x800000 ? 41 : 0;
                    }
                    break;
                case 1:
                case 2:
                    s->unk08 = m->flags & 0x100000 ? 40 : m->flags & 0x40000000 ? 39 : 2;
                    break;
                case 3:
                    if (m->slot[1].tex >= 0) {
                        s->unk08 = 15;
                    } else if (m->flags & 0x80) {
                        s->unk08 = m->flags & 0x100 ? 7 : 8;
                    } else if (m->slot[3].tex >= 0) {
                        s->unk08 = 35;
                    } else if (sub_94620(materials, s->material) || m->flags & 0x8000) {
                        s->unk08 = 43;
                    } else if (m->flags & 0x40300000) {
                        s->unk08 = m->flags & 0x100000 ? 52 : m->flags & 0x40000000 ? 51 : 50;
                    } else {
                        s->unk08 = 3;
                    }
                    break;
                case 4:
                    if (m->slot[1].tex >= 0)
                        s->unk08 = 16;
                    else if (m->flags & 0x80)
                        s->unk08 = m->flags & 0x100 ? 10 : 12;
                    else
                        s->unk08 = 4;
                    break;
                case 7:
                    s->unk08 = 24;
                    break;
                case 8:
                    s->unk08 = 1;
                    break;
                case 9:
                    s->unk08 = sub_94620(materials, s->material) ? 42 : 41;
                    break;
                case 5:
                case 6:
                    break;
                default:
                    s->unk08 = 0;
                    s->material = 0;
                    break;
                }
                s++;
            }
        }
    }
}

/* the pieces of one kind whose material has a flag of `need` and none of `without` are drawn in another way */
void sub_18FDC0(ObjModel *model, short kind, short how, int need, int without)
{
    Material *materials = model->materials;
    RoomMesh *mesh = (RoomMesh *)model - model->numParts;
    int i, k;

    for (i = 0; i < model->numParts; i++, mesh++) {
        for (k = 0; k < 3; k++) {
            ModelSurface *s;

            for (s = mesh->unk60[k]; s && s->last >= 0; s++) {
                if (s->material >= 0) {
                    Material *m = &materials[s->material];
                    int misses = 1;

                    if (m->flags & need)
                        misses = 0;
                    if (m->flags & without)
                        misses = 1;
                    if (misses)
                        continue;
                }
                if (s->last == kind)
                    s->unk08 = how;
            }
        }
    }
}
