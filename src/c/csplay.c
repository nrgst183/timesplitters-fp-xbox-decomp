/* 0x97FB0-0x99E40: cut-scenes while they run: their time, their actors, and drawing the actors that are no props */
#include <string.h>
#include "game.h"
#include "actors.h"
#include "level.h"
#include "maths.h"
#include "draw.h"
#include "texture.h"
#include "system.h"
#include "effects.h"
#include "loadList.h"
#include "pose.h"
#include "pak.h"
#include "storage.h"
#include "loading.h"
#include "sound.h"
#include "menu.h"
#include "nearby.h"
#include "soundcalls.h"
#include "drawstate.h"
#include "matchvars.h"
#include "animcalls.h"
#include "chrcalls.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "worldcalls.h"
#include "drawcalls.h"

extern int   dword_70E158, dword_70E160, dword_7B67C4, dword_7B67C8, dword_7B67CC, dword_4D977C;
extern int dword_4D9780, dword_70E168;
extern void *dword_6F73B4, *dword_70E15C;
extern float dword_70AAF0;
extern Pose  unk_70AAF8[60];
extern int   dword_6D60F0, dword_6D60F4;

LoadFile *sub_63140(char *name);
void  animSetFlags(int anim, unsigned __int64 flags);
void  sub_60B30(Clock *scene, int actor, Pose *pose, int absolute);
int   sub_60880(Clock *scene, int actor, int frame, int n, char **out);
void  sub_5AAA0(Clock *scene, int actor, ObjInst *obj, float scale);
void sub_6EE10(void), sub_257B30(void), sub_257B50(void), sub_60210(void), sub_60310(void), sub_6F5F0(void), sub_6F6F0(void);
int   sub_6F6E0(void);
int   sub_6F430(int i);
void sub_45A40(void);
void  sub_6F3C0(Clock *scene);
void  sub_23EB10(Clock *scene);
int   sub_234030(int name);
void  sub_2340A0(int name);
void  sub_CBD10(PlayerView *v, Vec3 *pos, float seconds, Vec3 *dir, float fov);
int   sub_233FC0(int name);
int   sub_992F0(void);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define FIXUP(p, data) ((p) ? (void *)((char *)(data) + (int)(p)) : 0)
/* is the actor there at this time? */
#define PRESENT(scene, i) ((scene)->unk08 >= (scene)->actors[i].start && (scene)->unk08 < (scene)->actors[i].end)

void sub_97FB0(void)
{
    if (!dword_7DE304)
        sub_257B30();
}

/* a file with a model becomes a Skin: offsets into pointers */
Skin *sub_97FC0(char *name)
{
    LoadFile *file = sub_63140(name);
    int *data = file ? file->data : pakGetFile(name, 0);
    Skin *skin = FIXUP(data[2], data);
    SkinGroup *group;
    SkinDraw *draw;
    int i, j;

    skin->textures = FIXUP(data[0], data);
    texRefsFixup(skin->textures, data);
    skin->materials = FIXUP(data[1], data);
    sub_8DD10(skin->materials, data, skin->textures);
    skin->vertices = FIXUP(skin->vertices, data);
    skin->coords = FIXUP(skin->coords, data);
    skin->normals = FIXUP(skin->normals, data);
    skin->groups = FIXUP(skin->groups, data);
    skin->links = FIXUP(skin->links, data);
    group = skin->groups;
    for (i = 0; i < skin->numGroups; group++, i++) {
        group->draws = FIXUP(group->draws, data);
        group->list = FIXUP(group->list, data);
        draw = group->draws;
        for (j = 0; j < group->numDraws; draw++, j++)
            draw->indices = FIXUP(draw->indices, data);
    }
    skin->rest = memAlloc((skin->numParts * 64 + 15) & ~15, 0);
    {
        TexRef *textures = skin->textures;
        for (i = 0; textures[i].tex != -1; i++)
            sub_18A30(textures[i].tex, &textures[i], &textures[i]);
    }
    return skin;
}

/* load the pose in which the skin was made and take it out of the vertices; first: 0 for a skin that has been there before (guess) */
void sub_98120(Pose *pose, char *name, int first)
{
    sub_57F30(name, 2, 0);
    animSetFlags(2, 0x180000000082);
    pose->slot.anim = 2;
    pose->slot.index = g_animIndex[2];
    pose->slot.frame = 0.0f;
    pose->slot.unk34 = 0.0f;
    if (first) {
        int total = (pose->skin->numParts + pose->skin->numWeights) * sizeof(Mtx);
        SkinVertex *vertex = pose->skin->vertices;
        SkinNormal *normal = pose->skin->normals;
        int *matrix = &pose->skin->normals->matrix;
        Mtx *block = memAlloc(total, 0);
        int i, j, k;

        pose->mtx = block;
        pose->skinMtx = &block[pose->skin->numParts];
        sub_60B30(0, 0, pose, first);
        if (!(pose->skin->flags & 0x100)) {
            for (i = 0; i < pose->skin->numGroups; i++) {
                SkinGroup *group = &pose->skin->groups[i];
                for (j = 0; j < group->numDraws; j++) {
                    int count = group->draws[j].numVertices;
                    for (k = 0; k < count; k++) {
                        int bone = (*matrix & 0x7FFE) << 2;
                        Mtx *m, inverse;
                        Vec3 v;
                        *matrix = (bone >> 1) - 32;
                        m = &pose->skinMtx[(bone >> 3) + group->firstMatrix];
                        sub_1530E0(&inverse, m);
                        v.x = vertex->x - m->m[3][0];
                        v.y = vertex->y - m->m[3][1];
                        v.z = vertex->z - m->m[3][2];
                        matRotateVec(&inverse, &v);
                        vertex->x = v.x;
                        vertex->y = v.y;
                        vertex->z = v.z;
                        if (normal) {
                            matRotateVec(&inverse, (Vec3 *)normal);
                            normal++;
                        }
                        vertex++;
                        matrix += 4;
                    }
                }
            }
        }
        memFree(block);
        pose->skinMtx = 0;
        pose->mtx = 0;
    } else {
        pose->skinMtx = 0;
        pose->mtx = 0;
    }
}

/* is the actor to be seen? its data lists pairs of frames */
int sub_98380(Clock *scene, int actor)
{
    int *data = (int *)scene->actors[actor].data;
    int frame = (int)((scene->unk08 - scene->actors[actor].start) * dword_4D1994);
    int *range = data + data[4] / 4;
    int count = data[5];
    int always = 0, i;

    if (!count)
        always = 1;
    for (i = 0; i < count; range += 2, i++) {
        if (frame >= range[0] - 1 && frame <= range[1] + 1) {
            always = 1;
            break;
        }
        if (frame < range[1])
            break;
    }
    if (!always)
        return 0;
    return 1;
}

/* how far the animation of a prop or a pose is between two keys, 0 to 1 */
float sub_98400(Pose *pose, Prop *prop)
{
    AnimSlot *slot = prop ? &prop->obj->slot[0] : &pose->slot;
    int anim = slot->anim;
    int from, to;
    float part;

    sub_585B0(slot, &from, &to);
    if (from != to) {
        int *keys = g_animHeaders[g_animIndex[anim]]->keyFrames;
        float start = keys[from] * (1.0f / dword_4D1994);
        float end = keys[to] * (1.0f / dword_4D1994);
        if (prop)
            part = (prop->obj->slot[0].frame - start) / (end - start);
        else
            part = (pose->slot.frame - start) / (end - start);
    } else {
        part = 0.0f;
    }
    return part;
}

/* a free pose for a skin */
Pose *sub_984D0(Skin *skin)
{
    Pose *pose = 0;
    int i;
    for (i = 0; i < 60; i++)
        if (!unk_70AAF8[i].skin)
            pose = &unk_70AAF8[i];
    pose->skin = skin;
    pose->mtx = 0;
    pose->skinMtx = 0;
    pose->unk0C = 0;
    pose->place.x = 0.0f;
    pose->place.y = 0.0f;
    pose->place.z = 0.0f;
    pose->heading = 0.0f;
    memset(&pose->slot, 0, sizeof(pose->slot));
    return pose;
}

/* the frame of an actor's data to use now: the nearest one, no way between two across a cut */
static __forceinline int frameOfData(Clock *scene, int actor, Pose *pose, Prop *prop)
{
    int frame = (int)((scene->unk08 - scene->actors[actor].start) * dword_4D1994);
    int cut = sub_60920(scene);
    float part = sub_98400(pose, prop);
    if (cut) {
        if (part < 0.5f)
            part = 0.0f;
        else
            part = 1.0f;
    }
    if (part >= 0.5f)
        frame++;
    return frame;
}

/* the matrices of a pose, seen from the view, and the directions of its three lights */
void sub_98590(Clock *scene, int actor)
{
    int from = scene->actors[actor].other;
    Pose *pose = scene->actors[actor].pose;
    Vec3 dir1, dir2, dir3;
    float *data;
    char *source;
    Mtx view, place, old;
    int i;

    if (from == -1)
        from = actor;
    source = scene->actors[from].data;
    dir1.x = 0.0f; dir1.y = 0.0f; dir1.z = 0.0f;
    dir2.x = 0.0f; dir2.y = 0.0f; dir2.z = 0.0f;
    dir3.x = 0.0f; dir3.y = 0.0f; dir3.z = 0.0f;
    if (source) {
        int frame = frameOfData(scene, from, pose, 0);
        if (sub_60880(scene, from, frame, 1, (char **)&data)) {
            dir1.x = data[0]; dir1.y = data[1]; dir1.z = data[2];
        }
        if (sub_60880(scene, from, frame, 2, (char **)&data)) {
            dir2.x = data[0]; dir2.y = data[1]; dir2.z = data[2];
        }
        if (sub_60880(scene, from, frame, 3, (char **)&data)) {
            dir3.x = data[0]; dir3.y = data[1]; dir3.z = data[2];
        }
    }
    pose->unk0C = 0;
    sub_60B30(scene, actor, pose, 0);
    sub_1534E0(&place, pose->place.x, pose->place.y, pose->place.z, pose->heading * 0.017453292f);
    matMul(&view, &place, (void *)S32(dword_7B0CC0, 0x208));
    for (i = 0; i < pose->skin->numWeights; i++) {
        sub_1530E0(&old, &pose->skinMtx[i]);
        matMul(&pose->skinMtx[i], &pose->skinMtx[i], &view);
    }
    matRotateVec(&view, &dir1);
    matRotateVec(&view, &dir2);
    matRotateVec(&view, &dir3);
    pose->light[0].dir.x = dir1.x;
    pose->light[0].dir.y = dir1.y;
    pose->light[0].dir.z = dir1.z;
    pose->light[0].dir.w = 0.0f;
    pose->light[1].dir.x = dir2.x;
    pose->light[1].dir.y = dir2.y;
    pose->light[1].dir.z = dir2.z;
    pose->light[1].dir.w = 0.0f;
    pose->light[2].dir.x = dir3.x;
    pose->light[2].dir.y = dir3.y;
    pose->light[2].dir.z = dir3.z;
    pose->light[2].dir.w = 0.0f;
}

/* one of the three lights */
static __forceinline void lightFrom(float *out, Vec3 *dir, float r, float g, float b)
{
    Vec3 half;
    half.x = r * 0.5f;
    half.y = g * 0.5f;
    half.z = b * 0.5f;
    sub_18E910(out, half.x * half.x + half.y * half.y + half.z * half.z > 0.0f, dir, &half);
}

/* the light on an actor that is a prop */
static void sub_988F0(Clock *scene, int actor)
{
    int from = scene->actors[actor].other;
    Prop *prop = scene->actors[actor].prop;
    float colourX1, colourY1, colourZ1, colourX2, colourY2, colourZ2, colourX3, colourY3, colourZ3;
    Vec3 dir1, dir2, dir3;
    float *data;
    char *source;
    float *out;
    ObjInst *obj;

    if (from == -1)
        from = actor;
    source = scene->actors[from].data;
    colourX1 = 0.0f; colourY1 = 0.0f; colourZ1 = 0.0f;
    colourX2 = 0.0f; colourY2 = 0.0f; colourZ2 = 0.0f;
    colourX3 = 0.0f; colourY3 = 0.0f; colourZ3 = 0.0f;
    dir1.x = 0.0f; dir1.y = 0.0f; dir1.z = 0.0f;
    dir2.x = 0.0f; dir2.y = 0.0f; dir2.z = 0.0f;
    dir3.x = 0.0f; dir3.y = 0.0f; dir3.z = 0.0f;
    if (source) {
        int frame = frameOfData(scene, from, 0, prop);
        if (sub_60880(scene, from, frame, 1, (char **)&data)) {
            dir1.x = data[0]; dir1.y = data[1]; dir1.z = data[2];
            colourX1 = data[3]; colourY1 = data[4]; colourZ1 = data[5];
        }
        if (sub_60880(scene, from, frame, 2, (char **)&data)) {
            dir2.x = data[0]; dir2.y = data[1]; dir2.z = data[2];
            colourX2 = data[3]; colourY2 = data[4]; colourZ2 = data[5];
        }
        if (sub_60880(scene, from, frame, 3, (char **)&data)) {
            dir3.x = data[0]; dir3.y = data[1]; dir3.z = data[2];
            colourX3 = data[3]; colourY3 = data[4]; colourZ3 = data[5];
        }
    }
    obj = prop->obj;
    obj->unk078 = (int)dbAlloc(128);
    out = (float *)obj->unk078;
    dir1.x = prop->pos.x - dir1.x * 1000.0f;
    dir1.y = prop->pos.y - dir1.y * 1000.0f;
    dir1.z = prop->pos.z - dir1.z * 1000.0f;
    dir2.x = prop->pos.x - dir2.x * 1000.0f;
    dir2.y = prop->pos.y - dir2.y * 1000.0f;
    dir2.z = prop->pos.z - dir2.z * 1000.0f;
    dir3.x = prop->pos.x - dir3.x * 1000.0f;
    dir3.y = prop->pos.y - dir3.y * 1000.0f;
    dir3.z = prop->pos.z - dir3.z * 1000.0f;
    lightFrom(out, &dir1, colourX1, colourY1, colourZ1);
    out += 10;
    lightFrom(out, &dir2, colourX2, colourY2, colourZ2);
    out += 10;
    lightFrom(out, &dir3, colourX3, colourY3, colourZ3);
    obj->ambient.x = 0.2f;
    obj->ambient.y = 0.2f;
    obj->ambient.z = 0.2f;
    prop->unk00C |= 0x30000000;
}

static __inline void reset(void)
{
    memset(unk_70AAF8, 0, sizeof(unk_70AAF8));
    dword_7B67C4 = 0;
    dword_7B67CC = 0;
    dword_70E164 = 0;
    dword_4D9780 = 10;
    dword_6F73B4 = 0;
    dword_6F73B0 = 0;
    sub_6EE10();
    sub_61E60();
}

void sub_98DB0(int unused)
{
    if (dword_70E164) {
        dword_70E164->unk1C = 1;
        dword_4D977C = 0;
    }
}

void sub_98DD0(void)
{
    dword_70E158 = 0;
    dword_70AAF0 = 0.0f;
    reset();
    if (!dword_7DE304)
        sub_257B50();
}

void sub_98E40(void) { sub_98DD0(); }

/* its length in seconds */
static __inline float sceneLength(void)
{
    if (dword_70E164)
        return (dword_70E164->length - 1) / dword_4D1994;
    return 0.0f;
}

/* one tick after the other, not by the clock (guess) */
static __inline int isStepped(void)
{
    if (dword_6D60F0 || dword_6D60F4)
        return 1;
    return 0;
}

/* the time of the cut-scene goes on */
void sub_98E50(Clock *scene)
{
    if ((scene->unk08 > -1.0f || dword_4E794C > 0.0f)
        && (sceneLength() + 1.0f > scene->unk08 || dword_4E794C < 0.0f)) {
        if (isStepped())
            scene->unk08 += dword_4E794C / dword_4D1994;
        else if (gameIsPaused())
            scene->start = (int)(dword_7497A8 - dword_4E8CEC * scene->unk08);
        else
            scene->unk08 = (float)((double)(dword_7497A8 - scene->start) / dword_4E8CEC);
        scene->frame = (int)(dword_4D1994 * scene->unk08);
    } else {
        scene->unk08 = sceneLength();
    }
    sub_60210();
}

/* actors begin, move and end */
void sub_98F60(Clock *scene)
{
    int i;
    for (i = 0; i < scene->numActors; i++) {
        Pose *pose = scene->actors[i].pose;
        Prop *prop = scene->actors[i].prop;
        if (pose) {
            pose->filter = -1;
            pose->blend = -1;
        }
        if ((pose || prop) && scene->unk08 >= scene->actors[i].start && !scene->actors[i].started) {
            if (prop) {
                sub_966E0(prop->obj, scene->actors[i].anim, 1.0f);
                prop->obj->slot[0].frame = scene->unk08 - scene->actors[i].start - (1.0f / dword_4E8CEC) * 0.0f;
            } else {
                pose->slot.anim = scene->actors[i].anim;
                pose->slot.index = g_animIndex[pose->slot.anim];
                pose->slot.frame = scene->unk08 - scene->actors[i].start - (1.0f / dword_4E8CEC);
                pose->slot.unk34 = 1.0f;
                pose->place.x = 0.0f;
                pose->place.y = 0.0f;
                pose->place.z = 0.0f;
                pose->heading = 0.0f;
            }
            scene->actors[i].started = 1;
        } else if (!pose && !prop) {
            continue;
        } else if (scene->actors[i].started && scene->actors[i].end >= scene->unk08) {
            if (prop) {
                sub_5AAA0(scene, i, prop->obj, 1.0f);
                prop->roomNum = 213;
                prop->rooms[0] = 213;
                prop->numRooms = 1;
                prop->pos.x = 0.0f;
                prop->pos.y = 0.0f;
                prop->pos.z = 0.0f;
                prop->heading = 0.0f;
                prop->flags |= 0x40000000;
                prop->flags018 |= 2;
            } else {
                pose->place.x = 0.0f;
                pose->place.y = 0.0f;
                pose->place.z = 0.0f;
                pose->heading = 0.0f;
                continue;
            }
        }
        if (prop) {
            sub_A6530(prop);
            if (scene->unk08 >= scene->actors[i].start && scene->actors[i].end > scene->unk08) {
                if (sub_98380(scene, i))
                    prop->flags |= 1;
                else
                    prop->flags &= ~1;
            } else {
                prop->flags &= ~1;
            }
        }
    }
}

/* the light on a prop, when it is an actor of the cut-scene */
void sub_99160(Prop *prop)
{
    int i;
    if (dword_70E164) {
        for (i = 0; i < dword_70E164->numActors; i++) {
            if (dword_70E164->actors[i].prop && prop && dword_70E164->unk08 >= dword_70E164->actors[i].start
                && dword_70E164->actors[i].end > dword_70E164->unk08)
                sub_988F0(dword_70E164, i);
        }
    }
}

void sub_991C0(void)
{
    dword_70E164->unk08 = 0.0f;
    dword_70E164->start = dword_7497A8;
    dword_70E158 = 0;
    dword_70E160 = 0;
    dword_7B67C8 = 0;
}

/* gives the props of the cut-scene and their models back */
void sub_991F0(void)
{
    unsigned int i;
    if ((g_gameFlags & 0x200) && dword_70E164) {
        for (i = 0; i < dword_70E164->numActors; i++) {
            Prop *prop = dword_70E164->actors[i].prop;
            if (prop) {
                ModelInfo *info = &dword_791D4C[word_78B860[prop->modelNum]];
                sub_8E380(info->header);
                info->header = 0;
                propFree(prop);
                dword_70E164->actors[i].prop = 0;
            }
        }
    }
}

void sub_99280(void)
{
    sub_6F5F0();
    sub_991F0();
    reset();
    sub_60310();
    sub_6F4B0(0, 0);
    dword_70E164 = 0;
}

int sub_992F0(void)
{
    dword_70AAF0 += dword_4E794C;
    if (dword_70AAF0 > dword_4E8CEC * 0.2f && (!dword_4D977C || !sub_45AA0()))
        return 1;
    return 0;
}

/* draws one group of a skin */
static void sub_99340(Pose *pose, SkinGroup *group)
{
    TexRef *textures = pose->skin->textures;
    Material *materials = pose->skin->materials;
    int old = stateSet(6, 0);
    SkinDraw *draw;
    int i, j;

    sub_2A2D0(31);
    for (i = 0; i < group->numMatrices; i++)
        dword_665268[i + 1] = pose->skinMtx[i + group->firstMatrix].m[0];
    dword_665408 = group->numMatrices;
    draw = group->draws;
    for (i = 0; i < group->numDraws; draw++, i++) {
        if (draw->numIndices) {
            int texture = materialGetTexAt(draw->material, materials, (ObjPartTex *)textures);
            void *indices = draw->indices;
            int passes;
            if (texture >= 0)
                texture = textures[texture].tex;
            dword_6652E0[0] = texture;
            passes = sub_2A360();
            for (j = 0; j < passes; j++) {
                sub_2A310(j);
                sub_2A340();
                sub_1E7D0(3, indices, draw->numIndices);
            }
            sub_2A320();
        }
    }
    sub_2A2D0(-1);
    stateSet(6, old);
}

/* one of the three lights of the vertex shader */
static __inline void setLight(int i, float x, float y, float z, float r, float g, float b)
{
    Vec4 *light = &dword_665308[1 + i * 3];
    light[0].x = x;
    light[0].y = y;
    light[0].z = z;
    light[0].w = 0.0f;
    light[1].x = r;
    light[1].y = g;
    light[1].z = b;
    light[1].w = 0.5f;
}

/* draws a pose with its three lights: the groups of one pass */
void sub_99450(Clock *scene, int actor, int pass)
{
    int filter = -1, blend = -1;
    int from = scene->actors[actor].other;
    Pose *pose = scene->actors[actor].pose;
    float colourX1, colourY1, colourZ1, colourX2, colourY2, colourZ2, colourX3, colourY3, colourZ3;
    float *data;
    char *source;
    int i;

    if (from == -1)
        from = actor;
    source = scene->actors[from].data;
    colourX1 = 0.0f; colourY1 = 0.0f; colourZ1 = 0.0f;
    colourX2 = 0.0f; colourY2 = 0.0f; colourZ2 = 0.0f;
    colourX3 = 0.0f; colourY3 = 0.0f; colourZ3 = 0.0f;
    if (source) {
        int frame = frameOfData(scene, from, pose, 0);
        if (sub_60880(scene, from, frame, 1, (char **)&data)) {
            colourX1 = data[3]; colourY1 = data[4]; colourZ1 = data[5];
        }
        if (sub_60880(scene, from, frame, 2, (char **)&data)) {
            colourX2 = data[3]; colourY2 = data[4]; colourZ2 = data[5];
        }
        if (sub_60880(scene, from, frame, 3, (char **)&data)) {
            colourX3 = data[3]; colourY3 = data[4]; colourZ3 = data[5];
        }
    }
    if (dword_70E158 || !(g_gameFlags & 0x200)) {
        SkinVertex *vertices;
        void *coords;
        SkinNormal *normals;
        if (pose->filter != -1) {
            sub_19D40(pose->filterArg);
            filter = sub_19D70(pose->filter);
        }
        if (pose->blend != -1)
            blend = sub_19650(pose->blend);
        if (dword_79094C == 16) {
            colourX3 = 0.0f;
            colourY3 = 0.0f;
            colourZ3 = 0.0f;
        }
        pose->ambient.x = 0.0f;
        pose->ambient.y = 0.0f;
        pose->ambient.z = 0.0f;
        pose->light[0].colour.x = colourX1 * 0.5f;
        pose->light[0].colour.y = colourY1 * 0.5f;
        pose->light[0].colour.z = colourZ1 * 0.5f;
        pose->light[0].colour.w = 0.5f;
        pose->light[1].colour.x = colourX2 * 0.5f;
        pose->light[1].colour.y = colourY2 * 0.5f;
        pose->light[1].colour.z = colourZ2 * 0.5f;
        pose->light[1].colour.w = 0.5f;
        pose->light[2].colour.x = colourX3 * 0.5f;
        pose->light[2].colour.y = colourY3 * 0.5f;
        pose->light[2].colour.z = colourZ3 * 0.5f;
        pose->light[2].colour.w = 0.5f;
        setLight(0, pose->light[0].dir.x, pose->light[0].dir.y, pose->light[0].dir.z, colourX1 * 0.5f, colourY1 * 0.5f, colourZ1 * 0.5f);
        setLight(1, pose->light[1].dir.x, pose->light[1].dir.y, pose->light[1].dir.z, colourX2 * 0.5f, colourY2 * 0.5f, colourZ2 * 0.5f);
        setLight(2, pose->light[2].dir.x, pose->light[2].dir.y, pose->light[2].dir.z, colourX3 * 0.5f, colourY3 * 0.5f, colourZ3 * 0.5f);
        vertices = pose->skin->vertices;
        coords = pose->skin->coords;
        normals = pose->skin->normals;
        sub_22FF0();
        sub_1E7F0(0, vertices, 16, 0);
        sub_1E7F0(1, coords, 8, 0);
        sub_1E7F0(4, normals, 16, 0);
        sub_1E7F0(6, &normals->matrix, 16, 0);
        sub_204B0(85);
        for (i = 0; i < pose->skin->numGroups; i++) {
            if (pose->skin->groups[i].pass == pass)
                sub_99340(pose, &pose->skin->groups[i]);
        }
        if (filter != -1)
            sub_19D70(filter);
        if (blend != -1)
            sub_19650(blend);
    }
}

/* may the actors be shown now? in the story mode only in scene 'SFX1' or once it has started */
static __forceinline int isShown(void)
{
    if (g_gameFlags & 0x200) {
        if (sub_233FC0('SFX1'))
            return 1;
        return dword_70E158;
    }
    return dword_70E168;
}

/* every tick */
void sub_99990(void)
{
    if (dword_70E164) {
        if (!dword_70E164->unk20)
            return;
    } else {
        dword_70E164 = sub_70330(1);
        dword_70E164->unk08 = 0.0f;
        dword_70E164->start = dword_7497A8;
        dword_4D977C = 1;
        dword_70E168 = 0;
    }
    if (!dword_7B67CC) {
        int track = sub_6F430(byte_7DE49B);
        sub_70330(1);
        if (track >= 0)
            sub_45A00(track, 0);
        sub_C6390(9);
        dword_7B67CC = 1;
    }
    dword_70E168 |= sub_45AA0();
    if (!dword_70E168)
        dword_70E164->start = dword_7497A8;
    if (dword_70E164 && (g_gameFlags & 0x20000200) && isShown()) {
        if (isStepped()) {
            dword_4E7944 = MIN(dword_4E7944, 1);
            dword_4E794C = MIN(dword_4E794C, 1.0f);
        }
        sub_98E50(dword_70E164);
        if (dword_70E164->unk08 >= sceneLength()) {
            dword_70E164->unk08 = (dword_70E164->length - 1) / dword_4D1994;
            dword_70E164->frame = dword_70E164->length - 2;
            dword_70E164->unk1C = 1;
            dword_4D977C = 0;
        }
        sub_98F60(dword_70E164);
        sub_6F3C0(dword_70E164);
        if (dword_70E164->unk1C) {
            if (dword_7DE340.flags & 0x20000000) {
                float dt = 1.0f / dword_4E8CEC;
                dt *= dword_4E794C;
                dword_70E164->unk18 -= dt;
                if (dword_70E164->unk18 < 0.0f)
                    dword_70E164->unk18 = 0.0f;
                if (dword_70E164->unk18 == 0.0f && sub_992F0()) {
                    sub_45A40();
                    sub_65C70();
                    sub_60310();
                    dword_70E164->unk1C = 0;
                    dword_70E164->unk20 = 0;
                }
            }
        } else if (dword_70E164->unk08 >= (dword_70E164->length - 1) / dword_4D1994 - dword_70E164->unk14) {
            dword_70E164->unk1C = 1;
            dword_4D977C = 0;
        }
    }
}

static __inline int isThere(Clock *scene, int i)
{
    if (scene->unk08 >= scene->actors[i].start && scene->actors[i].end > scene->unk08)
        return 1;
    return 0;
}

/* shows or hides the prop of an actor; 1: it is seen */
static __inline int propShow(Prop *prop, Clock *scene, int i)
{
    if (isThere(scene, i)) {
        if (sub_98380(scene, i)) {
            prop->flags |= 1;
            return 1;
        }
        prop->flags &= ~1;
        return 0;
    }
    prop->flags &= ~1;
    return 0;
}

/* Draws an actor, or decides whether its prop is drawn. */
void sub_99C00(int actor, int pass)
{
    Prop *prop = dword_70E164->actors[actor].prop;
    Pose *pose = dword_70E164->actors[actor].pose;

    if (dword_70E164->numPoses > 0)
        dword_70E15C = memAlloc(16000, 0);
    if (pose && isThere(dword_70E164, actor) && !(dword_70E164->actors[actor].flags & 1)) {
        pose->mtx = dword_70E15C;
        pose->skinMtx = dbAlloc(pose->skin->numWeights * 64);
        sub_98590(dword_70E164, actor);
        {
            Clock *scene = dword_70E164;
            if (sub_98380(scene, actor))
                sub_99450(scene, actor, pass);
        }
        pose->mtx = 0;
        pose->skinMtx = 0;
    }
    if (prop) {
        if (propShow(prop, dword_70E164, actor) && isThere(dword_70E164, actor))
            sub_988F0(dword_70E164, actor);
    }
    if (dword_70E164->numPoses > 0)
        memFree(dword_70E15C);
    dword_70E15C = 0;
}

void sub_99D50(CutsceneActor *actor, int pass)
{
    if (dword_70E164 && (g_gameFlags & 0x20000200) && isShown())
        sub_99C00(actor - dword_70E164->actors, pass);
}

void sub_99DC0(int pass)
{
    int i;
    if (dword_70E164 && dword_70E164->unk20 && (g_gameFlags & 0x20000200) && isShown()) {
        for (i = 0; i < dword_70E164->numActors; i++)
            sub_99C00(i, pass);
    }
}

/* start the cut-scene with this name; streams: folder of its streams */
int sub_99E40(char *name, char *streams, int unused)
{
    int i;
    if (dword_70E164)
        sub_99280();
    sub_6F4B0(name, streams);
    if (!sub_6F6E0())
        return 0;
    sub_6F6F0();
    sub_63730();
    dword_70E164 = dword_6F73B4 = sub_6F960();
    dword_70E164->unk08 = 0.0f;
    dword_70E164->start = 0;
    for (i = 0; i < dword_70E164->numActors; i++)
        g_animFlags[g_animIndex[i + 5]] |= 0x804000;
    return 1;
}

/* guess: every tick of the level, before the views. The scene begins after a second, goes on, and at its end the view goes back to the player */
void sub_99EE0(void)
{
    if (dword_70E164 && (g_gameFlags & 0x20000200) && isShown()) {
        int start = 1;

        if (dword_79094C != 22) {
            if (!dword_70E158)
                dword_7B67C8++;
            start = dword_7B67C8 > dword_4E8CEC;
        }
        if (!dword_70E158 && start) {
            sub_2340A0('SFX1');
            dword_70E158 = 1;
        }
        if (dword_79094C != 22) {
            if (!dword_70E160)
                dword_70E160 = sub_234030('SFX1');
            if (dword_70E160) {
                sub_98E50(dword_70E164);
            } else {
                dword_70E164->start = dword_7497A8;
                dword_70E164->unk08 = 0.0f;
            }
        } else {
            sub_98E50(dword_70E164);
        }
        sub_23EB10(dword_70E164);
        if (dword_70E164->unk08 >= sceneLength()) {
            sub_99280();
            sub_CBD10(dword_7B0C7C->view, &dword_7B0CC0->unk27C, 0.0f, (Vec3 *)&dword_7B0C7C->unk0C0, viewGetFov(dword_7B0CC0));
            return;
        }
        sub_98F60(dword_70E164);
        sub_6F3C0(dword_70E164);
    }
}

/* the matrices of the parts in the order of the joints, for the next frame */
void sub_9A060(Prop *prop)
{
    ObjInst *obj = prop->obj;
    int count = obj->skeleton ? g_animHeaders[g_animIndex[obj->skeleton->anim]]->numParts : 0;
    int i;

    if (obj->mtx && obj->unk008) {
        obj->unk014 = dbAlloc((count * 64 + 15) & ~15);
        for (i = 0; i < count; i++)
            sub_1531D0(obj->unk014 + i * 16, obj->mtx + obj->bones->parts[i] * 16);
    }
}
