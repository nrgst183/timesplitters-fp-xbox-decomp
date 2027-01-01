#include <string.h>
#include <stdio.h>
#include <math.h>
#include "actors.h"
#include "draw.h"
#include "system.h"
#include "game.h"
#include "rooms.h"
#include "loadList.h"
#include "model.h"
#include "sound.h"
#include "texture.h"
#include "effects.h"
#include "text.h"
#include "maths.h"
#include "pak.h"
#include "propparts.h"
#include "scenes.h"
#include "loading.h"
#include "drawcalls.h"
#include "level.h"
#include "animcalls.h"
#include "drawstate.h"
#include "matchvars.h"
#include "cpu.h"
#include "worldcalls.h"
#include "capsule.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "contact.h"

/* ObjInst: per-object render state layered over a shared model */
extern int   dword_7497AC;
extern int dword_6D7878;

struct XbtHeader;
typedef struct DrawCmd { char unk0[2]; unsigned char size; signed char type; char unk4[6]; } DrawCmd;
typedef struct ModelEntry { int model; char pad04[176]; } ModelEntry;       /* 180 bytes, the models of a file; model: offset */
typedef struct MeshCmd { short tex; char unk2; signed char type; char unk4[6]; } MeshCmd;   /* a DrawCmd as sub_8E800 uses it */
#define MESH_CMDS(m)     ((MeshCmd **)(m)->unk60)

void  debugNull();
void  sub_5C2B0(int i);
Mtx  *sub_59CD0(void);
void  vtxWritePacked(float *in, ObjModel *model, float *origin, short *out);
void  vtxPackNormal(float *in, ObjModel *model, int *out);
void  sub_12BE0(float *out, ObjModel *model, void *in);
void  sub_12CB0(float *in, ObjModel *model, unsigned int *out);
void *pakGetLoadedFile(char *name, int);
void  sub_637E0(int id, int arg, int *out);
void  sub_22110(float *colour, int count, float *in);
void  sub_127830(int *flag);
void  sub_12C1B0(Prop *p);
void  sub_18FB10(ObjModel *model);
void  sub_18EA90(ObjInst *o, int part, int pass, int);
void  sub_18F8E0(ObjInst *obj, int pass, int);
void  sub_18FA20(ObjInst *obj, int pass, Vec3 *dir, int, unsigned int colour);
int   materialGetTex1(Material *mat, ObjPartTex *unused);
int   materialGetTex2(Material *mat, ObjPartTex *unused);
int   materialGetTex3(Material *mat, ObjPartTex *unused);

#define AT(base, offset) ((offset) ? (void *)((char *)(base) + (offset)) : 0)

#define FIXUP(p, base) if ((unsigned int)(p) < (unsigned int)(base)) (p) = (p) ? (p) + (base) : 0

/* five offsets from the start of a file become pointers; returns whether there is any */
int sub_8DC70(int *p, int base)
{
    FIXUP(p[0], base);
    FIXUP(p[1], base);
    FIXUP(p[2], base);
    FIXUP(p[3], base);
    FIXUP(p[4], base);
    return p[0] || p[1] || p[2] || p[3] || p[4];
}

/* the textures of an animation are used. A function of its own, as in the preview build of Second Sight of June 2004 (0x48598); its name and __forceinline are guesses */
static __forceinline void texAnimMark(TexRef *refs, TexAnim *anim)
{
    int i;
    for (i = 0; i < anim->numFrames; i++)
        refs[anim->frame[i].tex].flags |= 0x200000;
}

/* NONMATCHING: esi and edi are exchanged. Differential test: INCOMPLETE (memory limit, 0% reached)
   The offsets in the materials of a file become pointers */
void sub_8DD10(Material *mat, void *data, TexRef *refs)
{
    for (; mat->unk10 != -1; mat++) {
        mat->unk20[0] = (int)AT(data, mat->unk20[0]);
        if (mat->unk20[0] && sub_8DC70((int *)mat->unk20[0], (int)data))
            mat->flags |= 4;
        mat->unk20[1] = (int)AT(data, mat->unk20[1]);
        if (mat->unk20[1] && sub_8DC70((int *)mat->unk20[1], (int)data))
            mat->flags |= 4;
        mat->unk20[2] = (int)AT(data, mat->unk20[2]);
        if (mat->unk20[2] && sub_8DC70((int *)mat->unk20[2], (int)data))
            mat->flags |= 4;
        mat->unk20[3] = (int)AT(data, mat->unk20[3]);
        if (mat->unk20[3] && sub_8DC70((int *)mat->unk20[3], (int)data))
            mat->flags |= 4;
        if (mat->flags & 8) {
            mat->slot[0].anim = AT(data, mat->slot[0].tex);
            texAnimMark(refs, mat->slot[0].anim);
        } else if (mat->slot[0].tex >= 0)
            refs[mat->slot[0].tex].flags |= 0x200000;
        if (mat->flags & 0x10) {
            mat->slot[1].anim = AT(data, mat->slot[1].tex);
            texAnimMark(refs, mat->slot[1].anim);
        } else if (mat->slot[1].tex >= 0)
            refs[mat->slot[1].tex].flags |= 0x200000;
        if (mat->flags & 0x20) {
            mat->slot[2].anim = AT(data, mat->slot[2].tex);
            texAnimMark(refs, mat->slot[2].anim);
        } else if (!(mat->flags & 0x100) && mat->slot[2].tex >= 0)
            refs[mat->slot[2].tex].flags |= 0x200000;
        if (mat->flags & 0x40) {
            mat->slot[3].anim = AT(data, mat->slot[3].tex);
            texAnimMark(refs, mat->slot[3].anim);
        } else if (mat->slot[3].tex >= 0)
            refs[mat->slot[3].tex].flags |= 0x200000;
        if (mat->unk18 == 19)
            mat->flags |= 0x20000;
    }
}

#define REL(x) (x) = (x) ? (int)data + (x) : 0

/* the offsets in the parts of a model become pointers */
void sub_8DF60(ObjModel *m, int *data)
{
    RoomMesh *parts;
    int i, k;
    REL(S32(m, 0x44));
    parts = (RoomMesh *)m - m->numParts;
    for (i = 0; i < m->numParts; i++) {
        for (k = 0; k < 3; k++) {
            if (((int *)parts[i].unk60)[k])
                ((int *)parts[i].unk60)[k] += (int)data;
            REL(parts[i].unk00[k][0]);
            REL(parts[i].unk00[k][1]);
            REL(parts[i].unk00[k][2]);
            REL(parts[i].unk00[k][4]);
            REL(parts[i].unk00[k][3]);
            REL(parts[i].unk00[k][5]);
            if (((int *)parts[i].unk60)[k])
                m->flags |= 1 << k;
        }
        REL(S32(&parts[i], 0x6C));
        REL(S32(&parts[i], 0x78));
        REL(S32(&parts[i], 0x7C));
        if (S32(&parts[i], 0x7C)) {
            for (k = 0; k < parts[i].unk50; k++)
                REL(FIELD(int *, &parts[i], 0x7C)[k]);
        }
        REL(S32(&parts[i], 0x80));
        if (S32(&parts[i], 0x80)) {
            for (k = 0; k < parts[i].unk52; k++) {
                REL(FIELD(int *, &parts[i], 0x80)[k]);
                REL(FIELD(int **, &parts[i], 0x80)[k][12]);
                REL(FIELD(int **, &parts[i], 0x80)[k][13]);
                REL(FIELD(int **, &parts[i], 0x80)[k][14]);
            }
        }
        REL(S32(&parts[i], 0x84));
        if (S32(&parts[i], 0x84)) {
            for (k = 0; k < parts[i].numPanes; k++)
                REL(FIELD(int *, &parts[i], 0x84)[k]);
        }
        REL(S32(&parts[i], 0x88));
        if (S32(&parts[i], 0x88)) {
            for (k = 0; k < parts[i].numEmitters; k++) {
                REL(FIELD(int *, &parts[i], 0x88)[k]);
                REL(FIELD(int **, &parts[i], 0x88)[k][19]);
            }
        }
        REL(S32(&parts[i], 0xB4));
        REL(S32(&parts[i], 0x8C));
        if (S32(&parts[i], 0xA8)) {
            S32(&parts[i], 0xA8) += (int)data;
            REL(FIELD(int *, &parts[i], 0xA8)[7]);
            REL(FIELD(int *, &parts[i], 0xA8)[9]);
            REL(FIELD(int *, &parts[i], 0xA8)[11]);
            REL(FIELD(int *, &parts[i], 0xA8)[13]);
        }
        REL(S32(&parts[i], 0xAC));
        REL(S32(&parts[i], 0xB0));
        for (k = 0; k < 3; k++) {
            DrawCmd *cmd;
            int *list;
            REL(((int *)parts[i].unkBC)[k]);
            cmd = ((DrawCmd **)parts[i].unk60)[k];
            list = (int *)parts[i].unkBC[k];
            if (list && cmd) {
                for (; cmd->type >= 0; cmd++, list += 2)
                    REL(*list);
            }
        }
    }
    sub_18FB10(m);
}

/* loads one texture of a model from a loose file */
static void sub_8E310(int i, TexRef *refs)
{
    char name[256];
    TexRef *ref;
    void *file;
    int tex;
    sprintf(name, "textures/%06x%s", refs[i].tex, ".xbt");
    ref = &refs[i];
    file = pakGetLoadedFile(name, dword_6D7878);
    tex = sub_18380((int)file);
    if (tex > 0)
        ref->tex = tex;
    else
        sub_18A30(file, ref, &ref->tex);
}

/* gives the textures of a model back */
void sub_8E380(void *header)
{
    ObjModel *m = header;
    if (m) {
        if (m->partTex) {
            int i;
            for (i = 0; m->partTex[i].a != -1; i++) {
                ObjPartTex *t = &m->partTex[i];
                texRelease(t->a);
                t->a = 0x40000000;
            }
            debugNull();
        }
    }
}

/* turns the offsets of a loaded model's texture list into pointers */
void texRefsFixup(TexRef *t, void *data)
{
    int i;
    for (i = 0; t[i].tex != -1; i++)
        if (t[i].tex != 0x40000000 && (t[i].flags & 0x10000000))
            t[i].tex = t[i].tex ? (int)data + t[i].tex : 0;
}

/* model number n of a file that has been read; the offsets in it become pointers the first time */
static ObjModel *sub_8E420(int n, int *data, LoadFile *file)
{
    ModelEntry *list = AT(data, data[1]);
    ObjModel *m;
    if (n) {
        m = AT(data, list[n].model);
        m->numMatrices = 1;
        if (!file || !(file->flags & 1) || n > 1) {
            m->partTex = AT(data, data[0]);
            m->materials = AT(data, data[10]);
            sub_8DF60(m, data);
            sub_8DD10(m->materials, data, (TexRef *)m->partTex);
            if (file)
                *(unsigned char *)&file->flags |= 1;
        }
        return m;
    }
    return 0;
}

/* a model and its textures from loose files */
void *sub_8E4B0(char *name, int n)
{
    char path[200], texture[256];
    LoadFile *file = sub_631C0(name);
    int *data;
    TexRef *refs;
    int i;
    sprintf(path, "assets/ts/models/%s/xbox/output/%s.xbr", name, sub_62FB0(name));
    data = pakGetLoadedFile(path, dword_6D7878);
    refs = AT(data, data[0]);
    for (i = 0; refs[i].tex != -1; i++) {
        TexRef *ref = &refs[i];
        void *bitmap;
        int tex;
        sprintf(texture, "textures/%06x%s", ref->tex, ".xbt");
        bitmap = pakGetLoadedFile(texture, dword_6D7878);
        tex = sub_18380((int)bitmap);
        if (tex > 0)
            ref->tex = tex;
        else
            sub_18A30(bitmap, ref, &ref->tex);
    }
    return sub_8E420(n, data, file);
}

void *sub_8E590(char *name, int n)
{
    LoadFile *file = sub_631C0(name);
    int *data;
    if (file)
        data = file->data;
    else {
        data = pakGetFile(name, 0);
        if (!data)
            data = pakLoadFile(name, 1, 0);
    }
    return sub_8E420(n, data, file);
}

/* adds to the numbers of materials and textures in the parts of a model, from one part on */
void sub_8E800(ObjModel *m, int part, int materials, int textures)
{
    RoomMesh *mesh = (RoomMesh *)m + (part - m->numParts);
    MeshGlow *surfaces = mesh->lights;
    char *records = (char *)mesh->unkB4;
    int i;
    for (i = 0; i < 3; i++) {
        MeshCmd *cmd = MESH_CMDS(mesh)[i];
        if (cmd) {
            for (; cmd->type >= 0; cmd++)
                if (cmd->tex >= 0)
                    cmd->tex += textures;
        }
    }
    {
        char *e = (char *)surfaces;
        for (i = 0; i < mesh->numLights; e += 180, i++)
            if (S32(e, 8) >= 0)
                S32(e, 8) += materials;
    }
    for (i = 0; i < mesh->unk5A; i++)
        if (S32(records, i * 48 + 4) >= 0)
            S32(records, i * 48 + 4) += materials;
    for (i = 0; i < mesh->numEmitters; i++) {
        char *e = FIELD(char *, mesh->unk88[i], 0x4C);
        if (S32(e, 0x10) >= 0)
            S32(e, 0x10) += textures;
    }
    if (mesh->child >= 0 && mesh->type != 3)
        sub_8E800(m, mesh->child, materials, textures);
    if (mesh->next >= 0)
        sub_8E800(m, mesh->next, materials, textures);
}

/* a model gets longer lists of textures and materials; its own begin at the given numbers */
void sub_8E920(ObjModel *m, ObjPartTex *partTex, int textures, Material *materials, int firstMaterial)
{
    Material *mat;
    for (mat = m->materials; mat->unk10 > -1; mat++)
        if (mat->slot[0].tex >= 0)
            mat->slot[0].tex += textures;
    sub_8E800(m, 0, textures, firstMaterial);
    m->partTex = partTex;
    m->materials = materials;
}

void sub_8E970(ObjInst *o)
{
    S32(o, 0x1B8) = 0;
    o->partTex = 0;
    o->partAnim = 0;
    o->unk1F6 = 0;
    o->unk1F8 = -1;
    o->unk1F9 = -1;
    o->unk1FA = 0;
    o->unk087 = 0;
    o->unk1FB = 0;
    o->unk1FC = 0;
    o->unk1FD = 0;
    o->unk07C = -1;
}

/* starts an animation in one slot and clears the other */
void sub_8EA20(AnimSlot *slot, AnimSlot *other, int anim, float speed)
{
    slot->anim = anim;
    slot->index = g_animIndex[anim];
    slot->frame = 0.0f;
    slot->frame2 = 0.0f;
    slot->unk34 = speed;
    slot->moved.x = 0.0f;
    slot->moved.y = 0.0f;
    slot->moved.z = 0.0f;
    slot->pos.x = 0.0f;
    slot->pos.y = 0.0f;
    slot->pos.z = 0.0f;
    slot->prevPos.x = 0.0f;
    slot->prevPos.y = 0.0f;
    slot->prevPos.z = 0.0f;
    slot->flags = 0;
    slot->unk50 = 0;
    other->flags = 0;
    other->moved.x = 0.0f;
    other->moved.y = 0.0f;
    other->moved.z = 0.0f;
    other->pos.x = 0.0f;
    other->pos.y = 0.0f;
    other->pos.z = 0.0f;
    other->prevPos.x = 0.0f;
    other->prevPos.y = 0.0f;
    other->prevPos.z = 0.0f;
    other->unk50 = 0;
}

/* draws one part and what hangs on it */
void sub_8F5E0(ObjInst *o, int part, int pass, int arg)
{
    ObjModel *model = o->model;
    RoomMesh *meshes = (RoomMesh *)model - model->numParts;
    int old = stateGet(6);
    if (o->prop->flags & 0x20000000)
        stateSet(6, 0x901);
    else
        stateSet(6, old);
    if (part >= 0 && part < model->numParts) {
        RoomMesh *mesh = &meshes[part];
        if (!mesh->parts || (mesh->parts & o->shownParts))
            sub_18EA90(o, part, pass, arg);
        if (mesh->child >= 0 && mesh->type != 3)
            sub_8F5E0(o, mesh->child, pass, arg);
        if (mesh->next >= 0)
            sub_8F5E0(o, mesh->next, pass, arg);
        stateSet(6, old);
    }
}

/* one pass over the parts of an object: 0 solid, 2 and 1 transparent. With a filter of its own all three are drawn in the last one */
void sub_8F6B0(ObjInst *o, int pass, int arg)
{
    Prop *p = o->prop;
    int filter, blend, old;
    char tint;
    if (!(p->flags & 0x200000)) {
        S32(p, 0x0C) |= 1 << dword_7B0CC0->num;
        return;
    }
    if (!((1 << dword_7B0CC0->num) & FIELD(unsigned short, p, 0x14)))
        sub_A1B80(p);
    S32(p, 0x0C) |= 1 << dword_7B0CC0->num;
    if (p->flags & 0x100)
        return;
    filter = -1;
    blend = -1;
    if (pass == 1 && FIELD(int *, p, 0x204) && FIELD(int *, p, 0x204)[8] && !(FIELD(int *, p, 0x204)[9] & 0x10))
        sub_127830(FIELD(int *, p, 0x204));
    if (o->unk1F6 & 0x20)
        sub_19D40(o->unk1FA);
    if (o->unk1F8 != -1 && (!(o->unk1F6 & 0x80) || !pass)) {
        sub_19D40(o->unk1FA);
        filter = sub_19D70(o->unk1F8);
    }
    if (o->unk1F6 & 1) {
        sub_19C60(1);
        sub_1ED60(3);
    }
    if (o->unk1F9 != -1)
        blend = sub_19650(o->unk1F9);
    if (o->model->unk08)
        sub_22110((float *)((char *)o + 0x6C), 3, (float *)S32(o, 0x78));
    if (!pass && ((S32(p->def, 0x28) & 0x20000) || (p->flags & 0x40000)))
        old = stateSet(6, 0);
    tint = o->unk1F8;
    if (tint == -1 || tint == 0 || tint == 14) {
        if ((1 << pass) & o->model->flags)
            sub_8F5E0(o, 0, pass, arg);
    } else if (arg) {
        if (pass == 2) {
            sub_8F5E0(o, 0, 0, arg);
            sub_8F5E0(o, 0, 2, arg);
            sub_8F5E0(o, 0, 1, arg);
        }
    } else if (pass == 1) {
        sub_8F5E0(o, 0, 0, arg);
        sub_8F5E0(o, 0, 2, arg);
        sub_8F5E0(o, 0, 1, arg);
    }
    if (!pass) {
        if ((S32(p->def, 0x28) & 0x20000) || (p->flags & 0x40000))
            stateSet(6, old);
    } else if (pass == 1) {
        sub_12AA90(p, 0);
        sub_12C1B0(p);
    }
    if (filter != -1)
        sub_19D70(filter);
    if (o->unk1F6 & 1) {
        sub_19C60(0);
        sub_1ED60(1);
    }
    if (blend != -1)
        sub_19650(blend);
}

/* draws an object with what it carries; far away with the simpler model of its definition */
void sub_8F950(ObjInst *o, int pass, int arg)
{
    Prop *p = o->prop;
    ModelInfo *def = p->def;
    if (p->kind == 8 && o->unk008 && ((1 << dword_7B0CC0->num) & p->u0A0.all)) {
        o->model = (ObjModel *)o->unk008;
        o->mtx = FIELD(float *, o, 0x14);
    }
    if (S32(def, 8)) {
        float x = p->pos.x - dword_7B0CC0->unk27C.x, y = (p->pos.y - dword_7B0CC0->unk27C.y) * 2.0f, z = p->pos.z - dword_7B0CC0->unk27C.z;
        if (z * z + y * y + x * x > F32(def, 0x18)) {
            S32(p->obj, 0xC) = S32(p->obj, 4);
            S32(p->obj, 4) = S32(def, 8);
        }
    }
    sub_8F6B0(o, pass, arg);
    if (o->prop->unk208 && !(o->prop->unk208->flags & 0x100))
        sub_8F6B0(o->prop->unk208->obj, pass, arg);
    if (o->prop->kind == 8 && o->unk008 && ((1 << dword_7B0CC0->num) & o->prop->u0A0.all)) {
        o->model = o->unk00C;
        o->mtx = o->mtx018;
    }
    if (S32(def, 8) && S32(p->obj, 0xC)) {
        S32(p->obj, 4) = S32(p->obj, 0xC);
        S32(p->obj, 0xC) = 0;
    }
}

/* for each part the number of parts without a kind in front of it, or what its parent has */
void sub_8FAA0(int *out, int part, RoomMesh *meshes, int count)
{
    RoomMesh *mesh = &meshes[part], *m;
    int own = count;
    if (mesh->type == 0) {
        count = 0;
        for (m = meshes; m != mesh; m++)
            if (m->type == 0)
                count++;
    }
    out[part] = count;
    if (mesh->child >= 0 && mesh->type != 3)
        sub_8FAA0(out, mesh->child, meshes, count);
    if (mesh->next >= 0)
        sub_8FAA0(out, mesh->next, meshes, own);
}

/* which matrix belongs to which part of a body, by the kind of skeleton; the parts of a figure always come in the same order */
static void sub_8FB20(Skeleton *skeleton, Bones *bones, ObjModel *model)
{
    RoomMesh *parts;
    int i, n, count, done;
    switch (skeleton->type) {
    case 0:
    case 1:
    case 21:
    case 39:
    case 124:
        n = 0;
        parts = (RoomMesh *)model - model->numParts;
        done = 0;
        sub_8FAA0(bones->nodes, 0, parts, 0);
        if (skeleton->type == 21)
            count = 23;
        else if (skeleton->type == 124)
            count = 20;
        else if (skeleton->type == 1)
            count = 21;
        else if (skeleton->type == 0)
            count = 19;
        else
            count = skeleton->type == 39 ? 25 : 0;
        for (i = 0; i < model->numParts; i++) {
            RoomMesh *part = &parts[i];
            if (!done) {
                switch (n) {
                case 9: bones->part[4] = part->matrix; break;
                case 5: bones->part[5] = part->matrix; break;
                case 10: bones->part[6] = part->matrix; break;
                case 6: bones->part[7] = part->matrix; break;
                case 12: bones->part[8] = part->matrix; break;
                case 8: bones->part[9] = part->matrix; break;
                case 11: bones->part[10] = part->matrix; break;
                case 7: bones->part[11] = part->matrix; break;
                case 0: bones->part[0] = part->matrix; break;
                case 2: bones->part[2] = part->matrix; break;
                case 1: bones->part[1] = part->matrix; break;
                case 3: bones->part[3] = part->matrix; break;
                case 4: bones->part[18] = part->matrix; break;
                case 16: bones->part[12] = part->matrix; break;
                case 13: bones->part[13] = part->matrix; break;
                case 17: bones->part[14] = part->matrix; break;
                case 14: bones->part[15] = part->matrix; break;
                case 18: bones->part[16] = part->matrix; break;
                case 15: bones->part[17] = part->matrix; break;
                case 19: bones->jaw = part->matrix; break;
                }
                if (part->type == 0) {
                    if (n == count - 1)
                        done = 1;
                    else if (n < count - 1)
                        n++;
                }
            }
            if (part->type == 3 || part->type == 1) {
                if (parts[part->parent].matrix == bones->part[18] || parts[part->child].matrix == bones->part[18])
                    bones->nodes[i] = 4;
            }
        }
        break;
    default:
        bones->part[0] = bones->part[1] = bones->part[2] = bones->part[3] = bones->part[4] = bones->part[5] = bones->part[6]
            = bones->part[7] = bones->part[8] = bones->part[9] = bones->part[10] = bones->part[11] = bones->part[12] = bones->part[13]
            = bones->part[14] = bones->part[15] = bones->part[16] = bones->part[17] = bones->part[18] = bones->jaw = 0;
        F32(bones, 8) = 0.0f;
        break;
    }
}

void objSetTint(ObjInst *o, char a, int unused, char b, unsigned char c)
{
    o->unk1F8 = a;
    o->unk1F9 = b;
    o->unk1FA = c;
    o->prop->flags018 |= 4;
}

void objSetFade(ObjInst *o, float alpha, char a, char b, char c)
{
    o->unk087 = (unsigned char)(alpha * 255.0f);
    o->unk1FB = a;
    o->unk1FC = b;
    o->unk1FD = c;
    o->prop->flags018 |= 4;
}

void sub_94290(ObjInst *o, short a)
{
    o->unk07C = a;
    o->prop->flags018 |= 4;
}

void sub_942B0(ObjInst *o, short bits)
{
    o->unk1F6 |= bits;
    o->prop->flags018 |= 4;
}

void sub_942D0(ObjInst *o, short bits) { o->unk1F6 &= ~bits; }

int objModelCountTex(ObjModel *m)
{
    int n = 0;
    ObjPartTex *t = m->partTex;
    while (t->a >= 0) {
        n++;
        t++;
    }
    return n;
}

/* private copy of the part texture table, so that single parts can be changed */
ObjPartTex *objMakePartTex(ObjInst *o)
{
    if (o->model->partTex) {
        int n = 0;
        int size;
        while (o->model->partTex[n].a >= 0)
            n++;
        size = (n + 1) * sizeof(ObjPartTex);
        o->partTex = dbAlloc((size + 15) & ~15);
        memcpy(o->partTex, o->model->partTex, size);
        o->prop->flags018 |= 4;
    }
    return o->partTex;
}

/* the same with room for more entries */
ObjPartTex *sub_94390(ObjInst *o, int more)
{
    if (o->model->partTex) {
        int n = 0;
        int size;
        while (o->model->partTex[n].a >= 0)
            n++;
        size = (n + more + 1) * sizeof(ObjPartTex);
        o->partTex = dbAlloc((size + 15) & ~15);
        memcpy(o->partTex, o->model->partTex, size);
        o->prop->flags018 |= 4;
    }
    return o->partTex;
}

static __inline int materialCount(ObjModel *model)
{
    int n = 0;
    if (model->materials) {
        while (model->materials[n].unk10 >= 0)
            n++;
        return n;
    }
    return 0;
}

/* and one of the materials */
ObjPartAnim *sub_94410(ObjInst *o)
{
    if (o->model->materials) {
        int size = (materialCount(o->model) + 1) * sizeof(Material);
        o->partAnim = dbAlloc((size + 15) & ~15);
        memcpy(o->partAnim, o->model->materials, size);
        o->prop->flags018 |= 4;
    }
    return o->partAnim;
}

void objSetPartTex(ObjInst *o, int part, int tex)
{
    if (o->partTex || objMakePartTex(o))
        o->partTex[part].a = tex;
}


void objSetPartAnim(ObjInst *o, int part, void *anim)
{
    if (o->partAnim || sub_94410(o)) {
        ObjPartAnim *a = &o->partAnim[part];
        a->value = (int)anim;
        a->startTime = dword_7497AC;
    }
}

/* 72 bytes for each part, where the changed vertices go */
void *sub_94510(ObjInst *o)
{
    int size = (o->model->numParts * 72 + 15) & ~15;
    void *p = dbAlloc(size);
    o->buffers = p;
    if (p)
        memset(p, 0, size);
    o->prop->flags018 |= 4;
    return o->buffers;
}

void sub_94570(void *a, int b)
{
    sub_19650(4);
    sub_19D70(0);
    sub_18F8E0(a, 0, b);
    sub_19D70(1);
    sub_19650(5);
    sub_18F8E0(a, 2, b);
    sub_19650(2);
    sub_18F8E0(a, 1, b);
}

void sub_945C0(void *a, int b, int c, int d)
{
    sub_19650(4);
    sub_19D70(0);
    sub_18FA20(a, 0, (Vec3 *)b, c, d);
    sub_19D70(1);
    sub_19650(5);
    sub_18F8E0(a, 2, c);
    sub_19650(2);
    sub_18F8E0(a, 1, c);
}

/* a value that changes with time: the number of its keys, then the keys */
#define CURVE(c) sub_1570B0((c) + 1, *(c))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static __forceinline float clampf(float x, float lo, float hi)
{
    return MAX(lo, MIN(x, hi));
}

#define FLOOR(x) ((float)floor(x))

/* the value of a curve now, none without one */
static __forceinline float curveValue(int *curve, float none)
{
    return curve ? CURVE(curve) : none;
}

/* an angle brought into 0 to 360 */
static __forceinline float wrapDegrees(float angle)
{
    return angle - (FLOOR(angle * 0.0027777778f) * 360.0f);
}

/* the matrix of a texture that moves, grows and turns about its middle */
void sub_94660(float *m, int **move)
{
    float u, v, su, sv, turn, f;
    float t[16];
    sub_153240(m);
    f = curveValue(move[0], 0.0f);
    u = f - FLOOR(f);
    f = curveValue(move[1], 0.0f);
    v = f - FLOOR(f);
    f = curveValue(move[2], 1.0f);
    su = clampf(f, -20.0f, 20.0f);
    f = curveValue(move[3], 1.0f);
    sv = clampf(f, -20.0f, 20.0f);
    f = curveValue(move[4], 0.0f);
    turn = wrapDegrees(f) * 0.017453292f;
    m[12] = u;
    m[13] = v;
    sub_153240(t);
    t[12] = 0.5f;
    t[13] = 0.5f;
    sub_153650(m, t);
    sub_153490(t, turn);
    sub_153650(m, t);
    sub_153240(t);
    t[12] = -0.5f;
    t[13] = -0.5f;
    sub_153650(m, t);
    sub_153600(t, su, sv, 1.0f);
    sub_153650(m, t);
}

/* the matrix of the texture in one slot of a material, 0 none: worked out once a tick */
float *sub_948B0(Material *mat, ObjPartTex *partTex, int slot)
{
    if (dword_7497AC != mat->unk10) {
        int tex, **move;
        switch (slot) {
        case 0:
            tex = materialGetTex0(mat, partTex);
            move = (int **)mat->unk20[0];
            break;
        case 1:
            tex = materialGetTex1(mat, partTex);
            move = (int **)mat->unk20[1];
            break;
        case 2:
            tex = materialGetTex2(mat, partTex);
            move = (int **)mat->unk20[2];
            break;
        case 3:
            tex = materialGetTex3(mat, partTex);
            move = (int **)mat->unk20[3];
            break;
        default:
            goto done;
        }
        if (tex >= 0 && move) {
            float *m = dbAlloc(64);
            if (mat->unk1A & 1)
                memset(m, 0, 64);
            else
                sub_94660(m, move);
            if (partTex[tex].d & 0x1000000) {
                float t = m[1];
                m[1] = m[4];
                m[4] = t;
                t = m[0];
                m[0] = m[5];
                m[5] = t;
                t = m[12];
                m[12] = m[13];
                m[13] = t;
            }
            mat->unk10 = dword_7497AC;
            mat->unk14 = m;
        }
    }
done:
    return mat->unk14;
}

int sub_949C0(ModelSurface *surface)
{
    int total = 0;
    if (surface)
        for (; surface->last >= 0; surface++)
            total += surface[1].last >= 0 ? (surface->count + 3) & ~3 : surface->count;
    return total;
}

/* a model file has been read again: its textures too */
void sub_96220(char *name)
{
    LoadFile *file = sub_631C0(name);
    int *data;
    if (file && (data = file->data) != 0) {
        TexRef *refs = AT(data, data[0]);
        void *materials;
        int i;
        if (strstr(name, "tileset") && strstr(name + 8, "tile"))
            materials = AT(data, data[10]);
        else
            materials = AT(data, data[2]);
        texRefsFixup(refs, data);
        sub_8DD10(materials, data, refs);
        for (i = 0; refs[i].tex != -1; i++) {
            TexRef *ref = &refs[i];
            if (ref->tex != 0x40000000 && (ref->flags & 0x200000)) {
                if (ref->flags & 0x10000000)
                    sub_18A30((void *)ref->tex, ref, &ref->tex);
                else {
                    sub_637E0(ref->tex, (int)ref, &ref->tex);
                    if (*(unsigned char *)&file->flags & 4) {
                        dword_6D7C5C = 1;
                        debugNull(strFormat("textures/%06x.xbt", ref->tex), 0);
                        dword_6D7C5C = 0;
                    }
                }
            }
        }
    }
}

/* the offsets in a model file become pointers and its textures are loaded; returns the list of its models */
char *sub_96330(int *data, int loose)
{
    TexRef *refs = AT(data, data[0]);
    void *materials = AT(data, data[2]);
    char *models;
    int i;
    texRefsFixup(refs, data);
    models = AT(data, data[1]);
    sub_8DD10(materials, data, refs);
    for (i = 0; refs[i].tex != -1; i++) {
        TexRef *ref = &refs[i];
        if (ref->tex != 0x40000000 && (ref->flags & 0x200000)) {
            if (ref->flags & 0x10000000)
                sub_18A30((void *)ref->tex, ref, &ref->tex);
            else if (loose)
                sub_8E310(i, refs);
            else
                sub_637E0(ref->tex, (int)ref, &ref->tex);
        }
    }
    return models;
}

void modelLoad(char *name)
{
    LoadFile *f = sub_63290(name);
    if (f)
        sub_96330(f->data, 0);
}

/* whether a model is read from loose files: only in the story */
static __forceinline int modelIsLoose(int model)
{
    if ((g_gameFlags & 0x40) || dword_79094C == 100 || dword_79094C == 56 || (byte_7DE455 != 10 && dword_79094C != 102))
        return 0;
    return dword_791D4C[word_78B860[model]].flags & 0x2000000;
}

/* the first model of a file, read if it is not there */
void *sub_96410(char *name, int model)
{
    LoadFile *file = sub_631C0(name);
    int *data;
    ObjModel *m;
    int size;
    if (file)
        data = file->data;
    else {
        if (modelIsLoose(model)) {
            char text[200];
            sprintf(text, "assets/ts/models/%s/xbox/output/%s.xbr", name, sub_62FB0(name));
            data = pakGetLoadedFile(text, dword_6D7878);
            if (!data) {
                sprintf(text, "Could not load %s", name);
                debugNull();
                return 0;
            }
            sub_6B380(word_78B860[model]);
        } else
            data = pakGetFile(name, 0);
        if (!data)
            data = pakLoadFile(name, 1, &size);
    }
    m = AT(data, data[1]);
    if ((!file || !(file->flags & 1)) && !(m->flags & 0x800000)) {
        if (modelIsLoose(model))
            sub_96330(data, 1);
        m->partTex = AT(data, data[0]);
        m->materials = AT(data, data[2]);
        sub_8DF60(m, data);
        m->flags |= 0x800000;
        if (file)
            *(unsigned char *)&file->flags |= 1;
    }
    return m;
}


void objDrawAllPasses(ObjInst *o)
{
    sub_19D70(0);
    sub_8F950(o, 0, 0);
    sub_19D70(1);
    sub_19650(5);
    sub_8F950(o, 2, 0);
    sub_19650(2);
    sub_8F950(o, 1, 0);
}

/* the vertices of a command of a part: `lists` are the six numbers of RoomMesh.unk00 for one pass. The same as vtxGetPos and its neighbours in src/a/math.c, inlined */
#define FIRST_VERTEX(cmd) (*(unsigned short *)&(cmd)->unk4[2])

static __inline char *positionsOf(ObjModel *model, int *lists, DrawCmd *cmd)
{
    if (model->flags & 0x10)
        return (char *)lists[1] + FIRST_VERTEX(cmd) * 8;
    else
        return (char *)lists[1] + FIRST_VERTEX(cmd) * 16;
}

/* the number of the matrix of each vertex, stored with its position */
static __inline char *matrixNumbersOf(ObjModel *model, int *lists, DrawCmd *cmd)
{
    if (model->flags & 0x10) {
        return lists[1] ? (char *)lists[1] + FIRST_VERTEX(cmd) * 8 + 2 : 0;
    }
    return lists[1] ? (char *)lists[1] + FIRST_VERTEX(cmd) * 16 + 12 : 0;
}

static __inline char *normalsOf(ObjModel *model, int *lists, DrawCmd *cmd)
{
    if (model->flags & 0x40) {
        if (lists[3])
            return (char *)lists[3] + FIRST_VERTEX(cmd) * 8;
        return 0;
    }
    if (lists[3])
        return (char *)lists[3] + FIRST_VERTEX(cmd) * 16;
    return 0;
}

/* two vectors for each vertex, along the picture (guess) */
static __inline char *tangentsOf(ObjModel *model, int *lists, DrawCmd *cmd)
{
    if (model->flags & 0x40) {
        if (lists[5])
            return (char *)lists[5] + FIRST_VERTEX(cmd) * 8;
        return 0;
    }
    if (lists[5])
        return (char *)lists[5] + FIRST_VERTEX(cmd) * 24;
    return 0;
}

static __inline void unpackPosition(Vec3 *out, ObjModel *model, void *in)
{
    if (model->flags & 0x10) {
        short *v = in;
        out->x = v[0] * (1.0f / 1024) + model->origin.x;
        out->y = v[1] * (1.0f / 1024) + model->origin.y;
        out->z = v[2] * (1.0f / 1024) + model->origin.z;
    } else {
        float *v = in;
        out->x = v[0];
        out->y = v[1];
        out->z = v[2];
    }
}

/* three signed fields, 1023 and 511 stand for 1 */

static __inline void unpackNormal(Vec3 *out, ObjModel *model, void *in)
{
    if (model->flags & 0x40) {
        PackedNormal *n = in;
        out->x = n->x * (1.0f / 1023.0f);
        out->y = n->y * (1.0f / 1023.0f);
        out->z = n->z * (1.0f / 511.0f);
    } else {
        float *v = in;
        out->x = v[0];
        out->y = v[1];
        out->z = v[2];
    }
}

/* vtxPackNormal, inlined */
static __inline void packNormal(Vec3 *in, ObjModel *model, void *out)
{
    if (model->flags & 0x40) {
        *(unsigned int *)out = ((((unsigned int)(in->y * 1023.0f) & 0x7FF) | ((unsigned int)(in->z * 511.0f) << 11)) << 11) | ((unsigned int)(in->x * 1023.0f) & 0x7FF);
    } else {
        float *v = out;
        v[0] = in->x;
        v[1] = in->y;
        v[2] = in->z;
    }
}

/* the position of vertex `index` of a command: vtxReadPos of src/a/math.c, inlined */
static __inline void readVertex(Vec3 *out, ObjModel *model, int *lists, DrawCmd *cmd, int index)
{
    if (model->flags & 0x10) {
        short *v = (short *)((char *)lists[1] + (FIRST_VERTEX(cmd) + index) * 8);
        out->x = v[0] * (1.0f / 1024) + model->origin.x;
        out->y = v[1] * (1.0f / 1024) + model->origin.y;
        out->z = v[2] * (1.0f / 1024) + model->origin.z;
    } else {
        float *v = (float *)((char *)lists[1] + (FIRST_VERTEX(cmd) + index) * 16);
        out->x = v[0];
        out->y = v[1];
        out->z = v[2];
    }
}

#define NEXT_POSITION(model, at) if ((model)->flags & 0x10) (at) += 8; else (at) += 16
#define NEXT_NORMAL(model, at) if ((model)->flags & 0x40) (at) += 8; else (at) += 16
#define NEXT_TANGENTS(model, at) if ((model)->flags & 0x40) (at) += 8; else (at) += 24

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* from the space of a matrix into its own; the matrix only turns and moves */
#define TO_PART(v, mtx) { (v).x -= (mtx).m[3][0]; (v).y -= (mtx).m[3][1]; (v).z -= (mtx).m[3][2]; }

/* the points, pieces, walls, emitters and shapes of a part go from the space of the model into that of the part; matrix: where the part is, 0 = its own */
static void sub_8FF30(RoomMesh *part, void *matrix)
{
    Mtx place, inverse;
    int i;
    unsigned int k;

    if (part->numPoints || part->unk52 || part->unk50 || part->numEmitters || part->numShapes) {
        if (matrix) {
            sub_1531D0(&place, matrix);
        } else {
            sub_5C2B0(part->matrix);
            sub_1531D0(&place, sub_59CD0());
        }
        sub_1530E0(&inverse, &place);
        if (part->numPoints) {
            for (i = 0; i < part->numPoints; i++) {
                Vec3 pos;

                pos.x = part->points[i].pos.x;
                pos.y = part->points[i].pos.y;
                pos.z = part->points[i].pos.z;
                TO_PART(pos, place)
                matRotateVec(&inverse, &pos);
                part->points[i].pos.x = pos.x;
                part->points[i].pos.y = pos.y;
                part->points[i].pos.z = pos.z;
            }
        }
        if (part->unk52) {
            for (i = 0; i < part->unk52; i++) {
                Piece *piece = part->unk80[i];
                Vec3 a, b;

                a.x = piece->a.x - place.m[3][0];
                a.y = piece->a.y - place.m[3][1];
                a.z = piece->a.z - place.m[3][2];
                b.x = piece->b.x - place.m[3][0];
                b.y = piece->b.y - place.m[3][1];
                b.z = piece->b.z - place.m[3][2];
                matRotateVec(&inverse, &a);
                matRotateVec(&inverse, &b);
                piece->a.x = a.x;
                piece->a.y = a.y;
                piece->a.z = a.z;
                piece->b.x = b.x;
                piece->b.y = b.y;
                piece->b.z = b.z;
                if (piece->b.x > piece->a.x) {
                    piece->minX = piece->a.x;
                    piece->maxX = piece->b.x;
                } else {
                    piece->minX = piece->b.x;
                    piece->maxX = piece->a.x;
                }
                if (piece->b.z > piece->a.z) {
                    piece->minZ = piece->a.z;
                    piece->maxZ = piece->b.z;
                } else {
                    piece->minZ = piece->b.z;
                    piece->maxZ = piece->a.z;
                }
            }
        }
        if (part->unk50) {
            for (i = 0; i < part->unk50; i++) {
                Wall *wall = part->unk7C[i];

                wall->minX = 3.4028235e38f;
                wall->minZ = 3.4028235e38f;
                wall->maxX = -3.4028235e38f;
                wall->maxZ = -3.4028235e38f;
                for (k = 0; k < wall->numPoints; k++) {
                    Vec3 way;

                    TO_PART(wall->points[k].pos, place)
                    way.x = wall->points[k].unk0C;
                    way.y = 0.0f;
                    way.z = wall->points[k].unk10;
                    matRotateVec(&inverse, &wall->points[k].pos);
                    matRotateVec(&inverse, &way);
                    wall->points[k].unk0C = way.x;
                    wall->points[k].unk10 = way.z;
                    if (wall->minX > wall->points[k].pos.x)
                        wall->minX = wall->points[k].pos.x;
                    if (wall->maxX < wall->points[k].pos.x)
                        wall->maxX = wall->points[k].pos.x;
                    if (wall->minZ > wall->points[k].pos.z)
                        wall->minZ = wall->points[k].pos.z;
                    if (wall->maxZ < wall->points[k].pos.z)
                        wall->maxZ = wall->points[k].pos.z;
                }
            }
        }
        if (part->numEmitters) {
            for (i = 0; i < part->numEmitters; i++) {
                char *def = part->unk88[i];

                TO_PART(FIELD(Vec3, def, 0x08), place)
                matRotateVec(&inverse, &FIELD(Vec3, def, 0x08));
                matRotateVec(&inverse, &FIELD(Vec3, def, 0x14));
            }
        }
        if (part->numShapes) {
            for (i = 0; i < part->numShapes; i++) {
                Shape *shape = &part->shapes[i];

                TO_PART(shape->pos, place)
                matRotateVec(&inverse, &shape->pos);
            }
        }
    }
}

/* the number of the matrix in the shader (register, 0 at -32) as one of three: the part before, the one behind, its own */
static __inline int whichMatrix(ObjModel *model, char *number)
{
    if (number) {
        int place = MATRIX_NUMBER(model, number) * 2 + 64;

        if (place == 0)
            return 0;
        if (place == 8)
            return 1;
    }
    return 2;
}

/* box: the least and the most of each coordinate, as in PartFaces */
#define TAKE_IN(v) { \
    box[0].x = MIN(v.x, box[0].x); \
    box[0].y = MIN(v.y, box[0].y); \
    box[0].z = MIN(v.z, box[0].z); \
    box[1].x = MAX(box[1].x, v.x); \
    box[1].y = MAX(box[1].y, v.y); \
    box[1].z = MAX(box[1].z, v.z); \
}

/* the vertices of a part and all that hangs on it go from the space of the model into that of the part (or of the part whose matrix moves them), and its box is worked out.
   origin: of the packed positions; matrix: where the part is, 0 = its own.
   The step of `numbers` asks for the format although it is 16 in both, as in sub_D9760, where the original still has the test. Here nothing of it can be seen, so it is a guess: with a plain += 16
   `model` and `cmd` have each other's registers in the loops of the parts with three matrices (46 instructions) */
static void sub_903D0(ObjInst *obj, RoomMesh *part, Vec3 *origin, void *matrix)
{
    Vec3 box[2];
    int pass, i;
    unsigned int k;
    PartFaces *faces;
    PartCapsule *capsule;

    if (obj->model->flags & 0x2000)
        return;
    box[0].x = 3.4028235e38f;
    box[0].y = 3.4028235e38f;
    box[0].z = 3.4028235e38f;
    box[1].x = -3.4028235e38f;
    box[1].y = -3.4028235e38f;
    box[1].z = -3.4028235e38f;
    for (pass = 0; pass < 3; pass++) {
        DrawCmd *cmd = (DrawCmd *)part->unk60[pass];
        int *lists = part->unk00[pass];
        Vec3 v;

        if (!cmd)
            continue;
        if (part->type == 1 || part->type == 2 || part->type == 3) {
            ObjModel *model = obj->model;
            RoomMesh *parts = (RoomMesh *)model - model->numParts;
            RoomMesh *before = &parts[part->parent], *behind = &parts[part->child];
            Mtx places[3], inverses[3];

            if (before->matrix >= 0) {
                sub_5C2B0(before->matrix);
                sub_1531D0(&places[0], sub_59CD0());
            }
            if (behind->matrix >= 0) {
                sub_5C2B0(behind->matrix);
                sub_1531D0(&places[1], sub_59CD0());
            }
            if (part->matrix >= 0) {
                if (part->type == 3)
                    sub_5C2B0(part->matrix);
                else
                    sub_5C2B0(behind->matrix);
                sub_1531D0(&places[2], sub_59CD0());
            }
            sub_1530E0(&inverses[0], &places[0]);
            sub_1530E0(&inverses[1], &places[1]);
            sub_1530E0(&inverses[2], &places[2]);
            for (; cmd->type >= 0; cmd++) {
                char *positions = positionsOf(model, lists, cmd);
                char *normals = normalsOf(model, lists, cmd);
                char *numbers = matrixNumbersOf(model, lists, cmd);
                char *tangents = tangentsOf(model, lists, cmd);

                for (k = 0; k < cmd->size; k++) {
                    int which = whichMatrix(model, numbers);
                    Mtx *to = &places[which], *back = &inverses[which];

                    unpackPosition(&v, model, positions);
                    TO_PART(v, *to)
                    matRotateVec(back, &v);
                    vtxWritePacked(&v.x, model, &origin->x, (short *)positions);
                    NEXT_POSITION(model, positions);
                    TAKE_IN(v)
                    if (normals) {
                        Vec3 normal;

                        unpackNormal(&normal, model, normals);
                        matRotateVec(back, &normal);
                        packNormal(&normal, model, normals);
                        NEXT_NORMAL(model, normals);
                    }
                    if (tangents) {
                        Vec3 tangent[2];

                        sub_12BE0(&tangent[0].x, model, tangents);
                        matRotateVec(back, &tangent[0]);
                        matRotateVec(back, &tangent[1]);
                        sub_12CB0(&tangent[0].x, model, (unsigned int *)tangents);
                        NEXT_TANGENTS(model, tangents);
                    }
                    if (numbers) {
                        NEXT_NUMBER(model, numbers);
                    }
                }
            }
        } else {
            ObjModel *model = obj->model;
            Mtx place, inverse;

            if (matrix) {
                sub_1531D0(&place, matrix);
            } else {
                sub_5C2B0(part->matrix);
                sub_1531D0(&place, sub_59CD0());
            }
            sub_1530E0(&inverse, &place);
            for (; cmd->type >= 0; cmd++) {
                char *positions = positionsOf(model, lists, cmd);
                char *normals = normalsOf(model, lists, cmd);
                char *tangents = tangentsOf(model, lists, cmd);

                for (k = 0; k < cmd->size; k++) {
                    unpackPosition(&v, model, positions);
                    TO_PART(v, place)
                    matRotateVec(&inverse, &v);
                    vtxWritePacked(&v.x, model, &origin->x, (short *)positions);
                    NEXT_POSITION(model, positions);
                    TAKE_IN(v)
                    if (normals) {
                        Vec3 normal;

                        unpackNormal(&normal, model, normals);
                        matRotateVec(&inverse, &normal);
                        vtxPackNormal(&normal.x, model, (int *)normals);
                        NEXT_NORMAL(model, normals);
                    }
                    if (tangents) {
                        Vec3 tangent[2];

                        sub_12BE0(&tangent[0].x, model, tangents);
                        matRotateVec(&inverse, &tangent[0]);
                        matRotateVec(&inverse, &tangent[1]);
                        sub_12CB0(&tangent[0].x, model, (unsigned int *)tangents);
                        NEXT_TANGENTS(model, tangents);
                    }
                }
            }
        }
    }
    sub_8FF30(part, matrix);
    if (box[0].x == 3.4028235e38f) {
        part->half.x = 3.4028235e38f;
        part->half.y = 3.4028235e38f;
        part->half.z = 3.4028235e38f;
        part->centre.x = 3.4028235e38f;
        part->centre.y = 3.4028235e38f;
        part->centre.z = 3.4028235e38f;
    } else {
        part->half.x = (box[1].x - box[0].x) * 0.5f;
        part->half.y = (box[1].y - box[0].y) * 0.5f;
        part->half.z = (box[1].z - box[0].z) * 0.5f;
        part->centre.x = part->half.x + box[0].x;
        part->centre.y = part->half.y + box[0].y;
        part->centre.z = part->half.z + box[0].z;
    }
    faces = part->faces;
    if (faces) {
        obj->model->flags &= ~0x80;
        part->box[0].x = box[0].x;
        part->box[0].y = box[0].y;
        part->box[0].z = box[0].z;
        part->box[1].x = box[1].x;
        part->box[1].y = box[1].y;
        part->box[1].z = box[1].z;
        for (i = 0; i < faces->unk18; i++) {
            Face *face = &faces->faces[i];
            ObjModel *model = obj->model;
            DrawCmd *cmd = (DrawCmd *)part->unk60[face->unk04 >> 6] + face->strip;
            int *lists = part->unk00[face->unk04 >> 6];
            signed char *corners = faces->corners + face->corners;
            Vec3 a, b, c, normal;
            float square;

            readVertex(&a, model, lists, cmd, corners[0]);
            readVertex(&b, model, lists, cmd, corners[1]);
            readVertex(&c, model, lists, cmd, corners[2]);
            b.x -= a.x;
            b.y -= a.y;
            b.z -= a.z;
            c.x -= a.x;
            c.y -= a.y;
            c.z -= a.z;
            normal.x = b.y * c.z - b.z * c.y;
            normal.y = b.z * c.x - b.x * c.z;
            normal.z = b.x * c.y - b.y * c.x;
            square = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
            if (square > 0.0000001f) {
                float inv = divSqrt(1.0f, square);
                normal.x = inv * normal.x;
                normal.y = inv * normal.y;
                normal.z = inv * normal.z;
            }
            face->normal[0] = (signed char)(normal.x * 127.0f);
            face->normal[1] = (signed char)(normal.y * 127.0f);
            face->normal[2] = (signed char)(normal.z * 127.0f);
            /* which two coordinates are used for the face, and the third, two bits each: the largest one of the normal goes */
            if (absFloat(normal.x) > absFloat(normal.y) && absFloat(normal.x) > absFloat(normal.z)) {
                if (normal.x < 0.0f)
                    face->unk04 = face->unk04 & 0xC0 | 0x06;
                else
                    face->unk04 = face->unk04 & 0xC0 | 0x09;
            } else if (absFloat(normal.y) > absFloat(normal.x) && absFloat(normal.y) > absFloat(normal.z)) {
                if (normal.y < 0.0f)
                    face->unk04 = face->unk04 & 0xC0 | 0x18;
                else
                    face->unk04 = face->unk04 & 0xC0 | 0x12;
            } else {
                if (normal.z < 0.0f)
                    face->unk04 = face->unk04 & 0xC0 | 0x21;
                else
                    face->unk04 = face->unk04 & 0xC0 | 0x24;
            }
        }
    }
    capsule = (PartCapsule *)part->box2;
    if (capsule) {
        Mtx place, inverse;

        sub_5C2B0(capsule->partA);
        sub_1531D0(&place, sub_59CD0());
        sub_1530E0(&inverse, &place);
        TO_PART(capsule->a, place)
        matRotateVec(&inverse, &capsule->a);
        sub_5C2B0(capsule->partB);
        sub_1531D0(&place, sub_59CD0());
        sub_1530E0(&inverse, &place);
        TO_PART(capsule->b, place)
        matRotateVec(&inverse, &capsule->b);
    }
}

void sub_91370(ObjInst *obj, RoomMesh *part, void *matrix) { sub_903D0(obj, part, &obj->model->origin, matrix); }

/* an object starts an animation at once, without a change from the one before */
void sub_966E0(ObjInst *o, int anim, float speed)
{
    sub_8EA20(&o->slot[0], &o->slot[1], anim, speed);
    o->unk0C8 = 0.0f;
    o->unk1A4 = 0;
    if (anim == 1) {
        Prop *p = o->prop;
        if (FIELD(void *, p, 0x15C) == sub_5CEF0 || FIELD(void *, p, 0x15C) == sub_5FEB0)
            sub_A5CE0(p, 2, 0);
    }
}

#define ALIGN(n, to) (((n) + (to) - 1) & ~((to) - 1))

/* buffers for what changes in a part of an object, one bit for each kind */
void sub_96A40(ObjInst *o, int part, int pass, int kinds)
{
    if (o) {
        RoomMesh *mesh = (RoomMesh *)o->model + (part - o->model->numParts);
        int count = 0, size;
        DrawCmd *cmd = FIELD(DrawCmd *, mesh, 0x60 + pass * 4);
        if (!o->buffers && !sub_94510(o))
            return;
        if (cmd) {
            if (cmd->type >= 0) {
                count++;
                while (cmd[1].type >= 0) {
                    count++;
                    cmd++;
                }
            }
            size = sub_949C0(mesh->unk60[pass]);
            if (size) {
                if (kinds & 1)
                    o->buffers[part * 3 + pass].b[1] = (int)dbAlloc(ALIGN(size * 16, 16));
                if (kinds & 4)
                    o->buffers[part * 3 + pass].b[4] = (int)dbAlloc(ALIGN(size * 4, 32));
                if (kinds & 2)
                    o->buffers[part * 3 + pass].b[2] = (int)dbAlloc(ALIGN(size * 12, 16));
                if (kinds & 8)
                    o->buffers[part * 3 + pass].b[0] = (int)dbAlloc(ALIGN(count * 16, 16));
                if (kinds & 0x10)
                    o->buffers[part * 3 + pass].b[3] = (int)dbAlloc(ALIGN(size * 16, 16));
                if (kinds & 0x20) {
                    o->buffers[part * 3 + pass].b[2] = (int)dbAlloc(ALIGN(size * 6 + 6, 16));
                    o->buffers[part * 3 + pass].b[2] += 2;
                }
            }
        }
    }
}

void sub_96860(ObjInst *o, int part, void *c)
{
    RoomMesh *mesh = (RoomMesh *)o->model + (part - o->model->numParts);
    sub_903D0(o, mesh, c, 0);
    if (mesh->child >= 0 && mesh->type != 3)
        sub_96860(o, mesh->child, c);
    if (mesh->next >= 0)
        sub_96860(o, mesh->next, c);
}

/* the buffer of one kind that a part has in one pass, 0 none; also how many commands draw it and how long they are */
int sub_968C0(ObjInst *o, int part, int pass, int kind, int *count, int *count2, int *size)
{
    if (o) {
        RoomMesh *mesh = (RoomMesh *)o->model + (part - o->model->numParts);
        DrawCmd *cmd = FIELD(DrawCmd *, mesh, 0x60 + pass * 4);
        int unused;
        if (!count)
            count = &unused;
        *count = 0;
        if (count2)
            *count2 = 0;
        if (size)
            *size = 0;
        if (cmd) {
            if (cmd->type >= 0) {
                (*count)++;
                while (cmd[1].type >= 0) {
                    cmd++;
                    (*count)++;
                }
            }
            if (count2)
                *count2 = *count;
            if (size)
                *size = sub_949C0(mesh->unk60[pass]);
            switch (kind) {
            case 1:
                return o->buffers[part * 3 + pass].b[1];
            case 4:
                return o->buffers[part * 3 + pass].b[4];
            case 2:
                return o->buffers[part * 3 + pass].b[2];
            case 8:
                return o->buffers[part * 3 + pass].b[0];
            case 16:
                return o->buffers[part * 3 + pass].b[3];
            case 32:
                return o->buffers[part * 3 + pass].b[2];
            }
        }
    }
    return 0;
}

static Mtx *dword_70AAD4;
extern Skeleton dword_7E3960[];
void sub_582A0(ObjInst *obj, Mtx *mtx, int part, int parent);
void sub_58340(ObjInst *obj, Mtx *mtx, int part, int parent);
void sub_583E0(ObjInst *obj, int part, int whole);
void sub_59BF0(Mtx *mtx);
void sub_59C00(void *m, int flags);
void sub_59CB0(void);

#define BONES_MTX(b)    (&FIELD(Mtx *, b, 0x60))        /* six of single parts, then those of all: Bones.mtx */
#define OBJ_BONES2(o)   FIELD(Bones *, o, 0x90)         /* a character has a set of its own, */
#define OBJ_BONES3(o)   FIELD(Bones *, o, 0x94)         /* and that of the model */

/* the matrices in order go to the parts that have one of their own; the parts of kind 2 share that of their child */
static void sub_8FE30(int *next, ObjInst *o, Mtx *mtx)
{
    RoomMesh *parts = (RoomMesh *)o->model - o->model->numParts;
    int i;
    for (i = 0; i < o->model->numParts; i++) {
        RoomMesh *part = &parts[i];
        if (part->type == 0) {
            if (mtx)
                sub_1531D0((Mtx *)o->mtx + part->matrix, &mtx[*next]);
            o->bones->unk04[i] = *next;
            o->bones->parts[*next] = part->matrix;
            (*next)++;
        }
    }
    for (i = 0; i < o->model->numParts; i++) {
        RoomMesh *part = &parts[i];
        if (part->type == 2) {
            if (mtx)
                sub_1531D0((Mtx *)o->mtx + part->matrix, (Mtx *)o->mtx + parts[part->child].matrix);
            o->bones->unk04[i] = o->bones->unk04[part->child];
        }
    }
}

static __forceinline float modelScale(ObjModel *model)
{
    return model->scale != 0.0f ? model->scale : 1.0f;
}

/* the matrices of a figure at rest, from the first frame of an animation; with centre the parts are moved back to the middle */
static void sub_976E0(ObjInst *o, int anim, int centre)
{
    AnimHeader *header = animGetHeader(anim);
    Mtx *mtx = dword_70AAD4, *at = mtx;
    int type = o->skeleton->type;
    int i, next;
    Mtx m;
    AnimFrame frame;
    Quat q;
    Vec3 d;
    o->skeleton->type = 0;
    for (i = 0; i < header->numParts; i++, at++) {
        sub_59320(header, i, 0, &frame, modelScale(o->model));
        q.x = frame.rot.x;
        q.y = frame.rot.y;
        q.z = frame.rot.z;
        q.w = frame.rot.w;
        quatToMatrix((float *)at, (float *)&q);
        at->m[3][0] = frame.pos.x;
        at->m[3][1] = frame.pos.y;
        at->m[3][2] = frame.pos.z;
        sub_1531D0(&o->bones->mtx[i], at);
        
    }
    o->skeleton->type = type;
    next = 0;
    sub_8FE30(&next, o, mtx);
    sub_583E0(o, 0, 1);
    sub_582A0(o, (Mtx *)o->mtx, 0, -1);
    sub_58340(o, (Mtx *)o->mtx, 0, -1);
    sub_59BF0((Mtx *)o->mtx);
    if (o->skeleton->type == 0 || o->skeleton->type == 1 || o->skeleton->type == 21 || o->skeleton->type == 124) {
        sub_1531D0(BONES_MTX(o->bones)[0], (Mtx *)o->mtx + o->bones->parts[3]);
        sub_1531D0(BONES_MTX(o->bones)[1], (Mtx *)o->mtx + o->bones->parts[4]);
        sub_1531D0(BONES_MTX(o->bones)[2], (Mtx *)o->mtx + o->bones->parts[11]);
        sub_1531D0(BONES_MTX(o->bones)[3], (Mtx *)o->mtx + o->bones->parts[7]);
        sub_1531D0(BONES_MTX(o->bones)[4], (Mtx *)o->mtx + o->bones->parts[17]);
        sub_1531D0(BONES_MTX(o->bones)[5], (Mtx *)o->mtx + o->bones->parts[14]);
    }
    sub_153240(&m);
    sub_59C00(&m, 1);
    F32(o->bones, 8) = o->mtx[13];
    if (centre) {
        ObjModel *model = o->model;
        if (model->flags & 0x2000)
            sub_96860(o, 0, &model->origin);
        else {
            d.x = model->origin.x - o->mtx[12];
            d.y = model->origin.y - o->mtx[13];
            d.z = model->origin.z - o->mtx[14];
            sub_96860(o, 0, &d);
            model->origin.x = d.x;
            model->origin.y = d.y;
            model->origin.z = d.z;
        }
    }
    sub_59CB0();
}

/* the length of the record that a model file brings for its bones */
static __forceinline int bonesRoom(ObjModel *model)
{
    return model && FIELD(int *, model, 0x44) ? *FIELD(int *, model, 0x44) : 0;
}

/* where the lists of a figure lie in its record */
#define BONES_LAYOUT(b, model) { \
    char *at = (char *)(b) + 0x80; \
    int *list; \
    BONES_MTX(b)[0] = (Mtx *)at; at += 64; \
    BONES_MTX(b)[1] = (Mtx *)at; at += 64; \
    BONES_MTX(b)[2] = (Mtx *)at; at += 64; \
    BONES_MTX(b)[3] = (Mtx *)at; at += 64; \
    BONES_MTX(b)[4] = (Mtx *)at; at += 64; \
    BONES_MTX(b)[5] = (Mtx *)at; at += 64; \
    BONES_MTX(b)[6] = (Mtx *)at; \
    list = (int *)(at + (model)->numMatrices * 64); \
    (b)->parts = list; list += (model)->numMatrices; \
    (b)->unk04 = list; list += (model)->numParts; \
    (b)->nodes = list; \
}

/* a new object gets its skeleton and bones; the first of its kind works them out */
void sub_97A00(ObjInst *o, ModelInfo *def, int centre)
{
    if (!def->unk20) {
        int size = (((ObjModel *)def->header)->numMatrices * 68 + ((ObjModel *)def->header)->numParts * 8 + 0x20F) & ~15;
        int room = bonesRoom(def->header);
        Bones *bones;
        if (room >= size)
            bones = FIELD(Bones *, def->header, 0x44);
        else
            bones = memAlloc(size, 1);
        if (def->header && FIELD(int *, def->header, 0x44) && room != size)
            debugNull();
        def->unk20 = bones;
        BONES_LAYOUT((Bones *)def->unk20, (ObjModel *)def->header)
        if (o->prop->kind == 8) {
            OBJ_BONES2(o) = memAlloc((size + 15) & ~15, 1);
            BONES_LAYOUT(OBJ_BONES2(o), (ObjModel *)def->header)
        } else
            OBJ_BONES2(o) = 0;
    }
    o->skeleton = def->unk1C != -1 ? &dword_7E3960[def->unk1C] : 0;
    o->bones = OBJ_BONES3(o) = def->unk20;
    sub_976E0(o, o->skeleton->anim, centre);
    sub_8FB20(o->skeleton, def->unk20, def->header);
}

/* the same without matrices of its own, for a skeleton of kind 3: only the lists */
void sub_965F0(ObjInst *o, ModelInfo *def)
{
    int next;
    if (!def->unk20) {
        int size = (((ObjModel *)def->header)->numMatrices * 4 + ((ObjModel *)def->header)->numParts * 8 + 0x8F) & ~15;
        int room = bonesRoom(def->header);
        Bones *bones;
        int *list;
        if (room >= size)
            bones = (Bones *)((ObjModel *)def->header)->bonesRoom;
        else
            bones = memAlloc(size, 1);
        if (def->header && ((ObjModel *)def->header)->bonesRoom && room != size)
            debugNull();
        def->unk20 = bones;
        def->unk20->single[0] = 0;
        def->unk20->single[1] = 0;
        def->unk20->single[2] = 0;
        def->unk20->single[3] = 0;
        def->unk20->single[4] = 0;
        def->unk20->single[5] = 0;
        def->unk20->mtx = 0;
        list = (int *)((char *)bones + 0x80);
        def->unk20->parts = list; list += ((ObjModel *)def->header)->numMatrices;
        def->unk20->unk04 = list; list += ((ObjModel *)def->header)->numParts;
        def->unk20->nodes = list;
    }
    o->skeleton = 0;
    o->bones = def->unk20;
    next = 0;
    sub_8FE30(&next, o, 0);
}

extern int   dword_7B67D0, dword_7B6984;        /* how many have been used and how many of those are free again */
void sub_8C910(ObjInst *o);
#define OBJECTS ((ObjInst *)dword_70AADC)

static __forceinline void animSlotClear(AnimSlot *slot)
{
    slot->anim = 0;
    slot->index = g_animIndex[0];
    slot->frame = 0.0f;
    slot->frame2 = 0.0f;
    slot->unk34 = 0.0f;
    slot->unk50 = 0;
    slot->flags = 0;
}

/* A new object for a prop. The matrices of its parts are behind twice as many others in the pages it takes, which are given back at the end */
void *sub_97C00(Prop *p, ModelInfo *def)
{
    ObjInst *o = 0;
    int i;
    int pages = ((ObjModel *)def->header)->numMatrices * sizeof(Mtx) / 4096 + 1;
    dword_70AAD4 = sub_3D6E0(pages);
    if (!dword_7B6984)
        o = &OBJECTS[dword_7B67D0++];
    else {
        for (i = 0; !o && i < dword_7B67D0; i++)
            if (!OBJECTS[i].model)
                o = &OBJECTS[i];
        if (!o) {
            o = &OBJECTS[dword_7B67D0++];
            dword_7B6984 = 0;
        } else
            dword_7B6984--;
    }
    o->unk00C = def->header;
    o->model = o->unk00C;
    memset(&o->unk008, 0, sizeof(o->unk008));     /* a list with one place: the original fills it in a loop of one round, 0xDB07F to 0xDB0B4 */
    o->prop = p;
    S32(o, 0x1C) = 0;
    o->partPoints = 0;
    animSlotClear(&o->slot[0]);
    animSlotClear(&o->slot[1]);
    o->unk1A4 = 0;
    o->blend = 0.0f;
    o->blendPart = 0.0f;
    o->unk1A0 = 0.0f;
    F32(o, 0x190) = 0.0f;
    F32(o, 0x194) = 0.0f;
    o->unk0AC = 0.0f;
    o->unk0A4 = 0;
    o->unk0A8 = 0;
    o->unk0B8 = 0.0f;
    o->unk0BC = 0.0f;
    o->unk0D0 = 1;
    o->unk0C8 = 0.0f;
    o->unk0CC = 0.0f;
    F32(o, 0x184) = 0.0f;
    o->unk18C[0] = -1;
    memset(&o->unk1A8, 0, 16);
    F32(o, 0x188) = 0.0f;
    for (i = 0; i < 3; i++) {
        o->unk1BC.v[i] = 0;
        o->unk1BC.v[i + 3] = 0;
        o->unk1D4.v[i] = 0;
        o->unk1D4.v[i + 3] = 0;
    }
    U8(o, 0x1F4) = 0;
    U8(o, 0x1F5) = 0;
    o->buffers = 0;
    o->partTex = 0;
    o->partAnim = 0;
    o->unk1F6 = 0;
    o->unk1F8 = -1;
    o->unk1F9 = -1;
    o->unk1FA = 0;
    o->unk087 = 0;
    o->unk1FB = 0;
    o->unk1FC = 0;
    o->unk1FD = 0;
    o->unk07C = -1;
    if (((ObjModel *)def->header)->numMatrices && def->unk1C != -1) {
        o->mtx = (float *)&dword_70AAD4[o->model->numMatrices * 2];
        o->unk020[0] = 0;
        o->unk020[1] = 0;
        o->unk020[2] = 0;
        o->unk020[3] = 0;
    } else
        o->mtx = 0;
    if (def->unk1C != -1 && def->unk1C != 2) {
        if (def->unk1C == 3)
            sub_965F0(o, def);
        else if (def->flags & 0x4000000)
            sub_97A00(o, def, 0);
        else {
            sub_97A00(o, def, 1);
            def->flags |= 0x4000000;
        }
    } else {
        o->skeleton = 0;
        o->bones = 0;
    }
    if (dword_79094C <= 100 && p->kind == 2 && dword_79094C == 100)
        sub_18FDC0(o->model, 0, 29, -1, 0);
    sub_8C910(o);
    o->shownParts = o->model->flags & 0x100 ? -1 : 0;
    o->lampColour[0].x = o->lampColour[0].y = o->lampColour[0].z = o->lampColour[1].x = o->lampColour[1].y = o->lampColour[1].z = 0.0f;
    o->buffers = 0;
    o->lamp[0] = -1;
    o->lamp[1] = -1;
    o->plain[0] = o->plain[1] = o->plain[2] = 102;
    o->unk0C0 = -999.0f;
    o->unk0C4 = -999.0f;
    sub_3D6B0(dword_70AAD4);
    dword_70AAD4 = 0;
    return o;
}
