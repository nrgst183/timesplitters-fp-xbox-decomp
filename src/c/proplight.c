#include <string.h>
#include <math.h>
#include "actors.h"
#include "system.h"
#include "game.h"
#include "rooms.h"
#include "model.h"
#include "level.h"
#include "effects.h"
#include "weapons.h"
#include "maths.h"
#include "net.h"
#include "cpu.h"
#include "modellight.h"
#include "scenes.h"
#include "drawstate.h"
#include "chrcalls.h"
#include "drawcalls.h"


/* The light that falls on a prop: up to three directions with a colour each, and a plain colour (ambient) */

extern NearLight unk_70A920, unk_70A954, unk_70A988, unk_70A9BC, unk_70A9F0, unk_70AA24;
extern NearLight unk_70AA78;
extern int dword_70AAE4, dword_4D1928;
extern void *off_4D96F4;

int   sub_157320(void *tree, Vec3 *pos, unsigned short **list);
int   sub_1B75B0(Player *player, int second);
int   sub_1B75E0(Player *player);
void  sub_DCA40(int i, int *out);
void  sub_18E9E0(ObjInst *o, int arg, Vec3 **dirs, Vec3 **colours, Vec3 **places);

void  sub_A1450(Vec3 *out, Prop *prop);

#define SINE(a)   dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 512) & 0x7FF]

/* does a lamp belong to an object? As a function this is a guess: the original asks it at 94A53 and 94B1D, and the operands of sub_94A00 hang on it.
   Its two returns and the first loop's own counter k (sub_94A00) are guesses too, they rest on the count */
static __forceinline int lampInUse(int n)
{
    if (MODEL_LIGHTS[n].obj)
        return 1;
    return 0;
}

/* lamps without a prop get the part 0 */
void sub_8C8E0(void)
{
    int i;

    for (i = 0; i < dword_70AAE0; i++) {
        if (!lampInUse(i) && MODEL_LIGHTS[i].part == -1)
            MODEL_LIGHTS[i].part = 0;
    }
}

/* the lamps that belong to props go with them: where each is now, and which way it shines */
void sub_8C690(void)
{
    int i, n = dword_70AAE0;

    for (i = dword_70AAE4; i < n; i++) {
        ModelLight *lamp = &MODEL_LIGHTS[i];

        if (lamp->obj) {
            Prop *prop = lamp->obj->prop;
            Vec4  old;

            old.x = lamp->pos.x;
            lamp->pos.x = lamp->def->middle.x;
            old.y = lamp->pos.y;
            lamp->pos.y = lamp->def->middle.y;
            old.z = lamp->pos.z;
            lamp->pos.z = lamp->def->middle.z;
            if (prop->unk032) {
                int turns = lamp->flags & 2;
                Mtx m;
                float *mtx;

                sub_A14B0(&m, prop, 1, 0);
                mtx = lamp->obj->mtx;
                if (mtx) {
                    Mtx part;

                    matMul(&part, mtx + lamp->part * 16, &m);
                    matTransformPoint(&part, &lamp->pos);
                    if (turns) {
                        Vec3 *way = &lamp->def->way;
                        Vec4  dir;

                        dir.x = way->x;
                        dir.y = way->y;
                        dir.z = way->z;
                        matRotateVec(&part, (Vec3 *)&dir);
                        lamp->dir[0] = (int)(dir.x * 127.0f);
                        lamp->dir[1] = (int)(dir.y * 127.0f);
                        lamp->dir[2] = (int)(dir.z * 127.0f);
                    }
                } else {
                    matTransformPoint(&m, &lamp->pos);
                    if (turns) {
                        Vec3 *way = &lamp->def->way;
                        Vec4  dir;

                        dir.x = way->x;
                        dir.y = way->y;
                        dir.z = way->z;
                        matRotateVec(&m, (Vec3 *)&dir);
                        lamp->dir[0] = (int)(dir.x * 127.0f);
                        lamp->dir[1] = (int)(dir.y * 127.0f);
                        lamp->dir[2] = (int)(dir.z * 127.0f);
                    }
                }
            }
            if (old.x == lamp->pos.x && old.y == lamp->pos.y && old.z == lamp->pos.z)
                lamp->flags &= ~8;
            else
                lamp->flags |= 8;
        }
    }
}

/* puts a light into the list of the five nearest; *entry becomes the record that fell out */
void sub_8CBC0(NearLight **list, NearLight **entry)
{
    NearLight *last = list[4];
    int i;
    if (last->light < 0 || last->distance > (*entry)->distance) {
        for (i = 3; i >= 0; i--) {
            if (list[i]->light >= 0 && !(list[i]->distance > (*entry)->distance)) {
                list[i + 1] = *entry;
                *entry = last;
                return;
            }
            list[i + 1] = list[i];
            if (i == 0) {
                list[0] = *entry;
                *entry = last;
            }
        }
    }
}

/* keeps those of five lights that the place can see, at most count */
void sub_8CC20(NearLight **list, Vec3 *pos, int room, int count, int unused)
{
    int i, n = 0;
    if (room > 0 && room <= g_numRooms) {
        for (i = 0; i < 5; i++) {
            if (list[i]->light >= 0) {
                Vec3 d;
                d.x = list[i]->pos.x - pos->x;
                d.y = list[i]->pos.y - pos->y;
                d.z = list[i]->pos.z - pos->z;
                if (sub_888A0(pos, room, &d, 0) == list[i]->room) {
                    NearLight *t = list[n];
                    list[n] = list[i];
                    list[i] = t;
                    n++;
                    if (n >= count)
                        return;
                } else
                    list[i]->light = -1;
            }
        }
    } else {
        list[0]->light = -1;
        list[1]->light = -1;
        list[2]->light = -1;
        list[3]->light = -1;
        list[4]->light = -1;
    }
}

/* a colour between two */
static void sub_8CD10(unsigned int b, unsigned int a, float t, Vec3 *out)
{
    Vec3 to, from;
    to.x = ((float)(b >> 24));
    to.y = ((float)(b >> 16 & 0xFF));
    to.z = ((float)(b >> 8 & 0xFF));
    from.x = ((float)(a >> 24));
    from.y = ((float)(a >> 16 & 0xFF));
    from.z = ((float)(a >> 8 & 0xFF));
    to.x *= t;
    to.y *= t;
    to.z *= t;
    from.x *= 1.0f - t;
    from.y *= 1.0f - t;
    from.z *= 1.0f - t;
    out->x = from.x + to.x;
    out->y = from.y + to.y;
    out->z = from.z + to.z;
}

/* Plain light at an object, worked out once a tick */
void sub_8CE30(ObjInst *o, Vec3 *out)
{
    Prop *p = o->prop;
    float old[4];
    old[0] = U8(o, 0x7E) * 0.003921569f;
    old[1] = U8(o, 0x7F) * 0.003921569f;
    old[2] = U8(o, 0x80) * 0.003921569f;
    if (!(p->unk00C & 0x1000000)) {
        ObjInst *from = 0;
        int room = p->roomNum;
        if (room >= 202 && room < 206)
        {
            Player *player = &g_players[sub_356800(room - 202)];
            from = player->prop->obj;
        }
        else if (p->parent)
            from = p->parent->prop->obj;
        if (from)
            sub_8CE30(from, out);
        else {
            if (room == 213) {
                out->x = 0.4f;
                out->y = 0.4f;
                out->z = 0.4f;
            } else if (dword_79094C == 100) {
                out->x = dword_7AC880[room].x;
                out->y = dword_7AC880[room].y;
                out->z = dword_7AC880[room].z;
            } else {
                out->x = 0.1f;
                out->y = 0.1f;
                out->z = 0.1f;
            }
            if (out->x < 0.0f) {
                out->x = 0.3f;
                out->y = 0.3f;
                out->z = 0.3f;
            }
            if (!dword_4D1928) {
                out->x = 0.0f;
                out->y = 0.0f;
                out->z = 0.0f;
            }
            if ((p->flags & 0x100000) && (p->room & 0x1000000)) {
                out->x = (out->x - old[0]) * 0.05f + old[0];
                out->y = (out->y - old[1]) * 0.05f + old[1];
                out->z = (out->z - old[2]) * 0.05f + old[2];
            }
        }
        p->unk00C |= 0x1000000;
        U8(o, 0x7E) = (unsigned char)(out->x * 255.0f);
        U8(o, 0x7F) = (unsigned char)(out->y * 255.0f);
        U8(o, 0x80) = (unsigned char)(out->z * 255.0f);
    } else {
        out->x = old[0];
        out->y = old[1];
        out->z = old[2];
    }
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* NONMATCHING: 4 instructions: held is set to 1 in front of the call and to 0 on the other way; size exact, but more bytes differ by place than before (65 for 48).
   That held is the answer of the question about the room, kept and asked, is a guess; it gives player and out their registers.
   Differential test INCOMPLETE (seeds 1, 77, 5303: none different, 52 to 53%); 100 made-up valid records the same, all of the code, 8 of 8 planted mistakes seen
   The same with what the object, a gun being fired and a fade add */
void sub_8D040(ObjInst *o, Vec3 *out)
{
    Player *player = 0;
    ObjInst *from = o;
    int held = o->prop->roomNum >= 202 && o->prop->roomNum < 206;
    if (held) {
        player = &g_players[sub_356800(o->prop->roomNum - 202)];
        from = player->prop->obj;
    } else if (o->prop->parent)
        from = o->prop->parent->prop->obj;
    sub_8CE30(o, out);
    out->x = MIN(from->added[0] * 0.003921569f + out->x, 1.0f);
    out->y = MIN(from->added[1] * 0.003921569f + out->y, 1.0f);
    out->z = MIN(from->added[2] * 0.003921569f + out->z, 1.0f);
    if (held) {
        int first = sub_1B75B0(player, 0);
        int second = sub_1B75B0(player, 1);
        if (first || second) {
            int kind = sub_1B75E0(player);
            if (kind != -1) {
                union { int bits[3]; float value[3]; } flash;
                float f;
                sub_DCA40(kind, flash.bits);
                if ((first && player->gun[0].model->obj == o) || (second && player->gun[1].model->obj == o))
                    f = 0.1f;
                else
                    f = 0.05f;
                out->x += flash.value[0] * f;
                out->y += flash.value[1] * f;
                out->z += flash.value[2] * f;
                {
                    float *c = &out->x;
                    int k;
                    for (k = 0; k < 3; k++)
                        if (c[k] > 1.0f)
                            c[k] = 1.0f;
                }
            }
        }
    }
    if (o->unk087) {
        float part = o->unk087;
        float keep = 1.0f - part * 0.003921569f;
        float add = part * (1.0f / (255.0f * 255.0f));
        out->x = (o->unk1FB * add) + (out->x * keep);
        out->y = (o->unk1FC * add) + (out->y * keep);
        out->z = (o->unk1FD * add) + (out->z * keep);
    }
}

/* the lights of explosions, and the flash of the player's own gun */
void sub_8D2C0(ObjInst *o, int number, Vec3 *pos, int room, NearLight **out)
{
    int n = o->prop->roomNum;
    unk_70AA78.light = -1;
    if (n >= 202 && n < 206) {
        Player *player = &g_players[sub_356800(n - 202)];
        int first = sub_1B75B0(player, 0);
        int second = sub_1B75B0(player, 1);
        Gun *gun = first ? &player->gun[0] : second ? &player->gun[1] : 0;
        if (gun) {
            int kind = sub_1B75E0(player);
            if (kind != -1) {
                unk_70AA78.light = 0;
                unk_70AA78.distance = 1.0f;
                sub_DCA40(kind, (int *)&unk_70AA78.colour);
                unk_70AA78.pos.x = player->view->unk364.x * 0.5f + gun->unk00.x;
                unk_70AA78.pos.y = player->view->unk364.y * 0.5f + gun->unk00.y;
                unk_70AA78.pos.z = player->view->unk364.z * 0.5f + gun->unk00.z;
                unk_70AA78.dir.x = unk_70AA78.pos.x - pos->x;
                unk_70AA78.dir.y = unk_70AA78.pos.y - pos->y;
                unk_70AA78.dir.z = unk_70AA78.pos.z - pos->z;
            }
        }
    }
    sub_E8ED0(o, number, pos, room, out);
    if (unk_70AA78.light >= 0)
        out[2] = &unk_70AA78;
}

static __forceinline void setNormalized(Vec3 *out, Vec3 *v)
{
    float inv = divSqrt(1.0f, v->z * v->z + v->y * v->y + v->x * v->x);
    out->x = inv * v->x;
    out->y = inv * v->y;
    out->z = inv * v->z;
}

/* a prop with a light of its own */
static void sub_8D430(ObjInst *o, int arg, Prop *p)
{
    PropLight *light = p->light;
    Vec3 b, c, a;
    Vec3 dirA, at;
    Vec3 *places[3];
    Vec3 dirC;
    Vec3 *dirs[3];
    Vec3 dirB;
    Vec3 *colours[4];
    places[0] = &a;
    places[1] = &b;
    places[2] = &c;
    dirs[0] = &dirA;
    dirs[1] = &dirB;
    dirs[2] = &dirC;
    a.x = -(COSINE(light->yaw[0]) * light->strength[0]);
    a.y = -(SINE(light->pitch[0]) * light->strength[0]);
    a.z = -(COSINE(light->pitch[0]) * SINE(light->yaw[0]) * light->strength[0]);
    b.x = -(COSINE(light->yaw[1]) * light->strength[1]);
    b.y = -(SINE(light->pitch[1]) * light->strength[1]);
    b.z = -(COSINE(light->pitch[1]) * SINE(light->yaw[1]) * light->strength[1]);
    c.x = -(COSINE(light->yaw[2]) * light->strength[2]);
    c.y = -(SINE(light->pitch[2]) * light->strength[2]);
    c.z = -(COSINE(light->pitch[2]) * SINE(light->yaw[2]) * light->strength[2]);
    setNormalized(&dirA, &a);
    setNormalized(&dirB, &b);
    setNormalized(&dirC, &c);
    sub_A1450(&at, p);
    a.x = at.x + a.x;
    a.y = at.y + a.y;
    a.z = at.z + a.z;
    b.x = at.x + b.x;
    b.y = at.y + b.y;
    b.z = at.z + b.z;
    c.x = at.x + c.x;
    c.y = at.y + c.y;
    c.z = at.z + c.z;
    colours[0] = &light->colour[0];
    colours[1] = &light->colour[1];
    colours[2] = &light->colour[2];
    colours[3] = &light->ambient;
    sub_18E9E0(o, arg, dirs, colours, places);
}

/* its directions and colours, those that are used */
static void sub_8D930(Prop *p, Vec3 **colours, Vec3 **dirs)
{
    PropLight *light = p->light;
    Vec3 a, b, c;
    a.x = -COSINE(light->yaw[0]);
    a.y = -SINE(light->pitch[0]);
    a.z = -(COSINE(light->pitch[0]) * SINE(light->yaw[0]));
    b.x = -COSINE(light->yaw[1]);
    b.y = -SINE(light->pitch[1]);
    b.z = -(COSINE(light->pitch[1]) * SINE(light->yaw[1]));
    c.x = -COSINE(light->yaw[2]);
    c.y = -SINE(light->pitch[2]);
    c.z = -(COSINE(light->pitch[2]) * SINE(light->yaw[2]));
    if (light->colour[0].x >= 0.0f) {
        colours[0]->x = light->colour[0].x;
        colours[0]->y = light->colour[0].y;
        colours[0]->z = light->colour[0].z;
        dirs[0]->x = a.x;
        dirs[0]->y = a.y;
        dirs[0]->z = a.z;
    }
    if (light->colour[1].x >= 0.0f) {
        colours[1]->x = light->colour[1].x;
        colours[1]->y = light->colour[1].y;
        colours[1]->z = light->colour[1].z;
        dirs[1]->x = b.x;
        dirs[1]->y = b.y;
        dirs[1]->z = b.z;
    }
    if (light->colour[2].x >= 0.0f) {
        colours[2]->x = light->colour[2].x;
        colours[2]->y = light->colour[2].y;
        colours[2]->z = light->colour[2].z;
        dirs[2]->x = c.x;
        dirs[2]->y = c.y;
        dirs[2]->z = c.z;
    }
    if (light->ambient.x >= 0.0f) {
        colours[3]->x = light->ambient.x;
        colours[3]->y = light->ambient.y;
        colours[3]->z = light->ambient.z;
    }
}

static __forceinline RoomMesh *lampPart(ObjInst *obj, int part)
{
    ObjModel *model = obj->model;
    return (RoomMesh *)model + (part - model->numParts);
}

static __forceinline int lampShown(int n)
{
    ObjInst *obj = MODEL_LIGHTS[n].obj;
    RoomMesh *part = lampPart(obj, MODEL_LIGHTS[n].part);
    if (!part->parts || (part->parts & obj->shownParts))
        return 1;
    return 0;
}

/* The three lamps nearest to a place, from out[first] on. An object looks for new ones every eighth tick, else it works the kept three out again */
void sub_94A00(ObjInst *o, int number, Vec3 *pos, int room, NearLight **out, int first)
{
    short *kept;                            /* numbers of lamps, -1: none */
    NearLight *l;
    NearLight *near5[5];
    int i, k;
    near5[0] = &unk_70A920;
    near5[1] = &unk_70A954;
    near5[2] = &unk_70A988;
    near5[3] = &unk_70A9BC;
    near5[4] = &unk_70A9F0;
    kept = o->prop->closestLight;
    for (k = 0; k < 3; k++)
    {
        int n = kept[k];
        if (n >= 0 && !lampInUse(n))
            kept[k] = -1;
    }
    if (!((number ^ dword_6B7AF0) & 7) && !o->prop->parent) {
        unsigned short *list;
        int count, more, total;
        unk_70A920.light = -1;
        unk_70A954.light = -1;
        unk_70A988.light = -1;
        unk_70A9BC.light = -1;
        unk_70A9F0.light = -1;
        l = &unk_70AA24;
        count = sub_157320(off_4D96F4, pos, &list);
        more = dword_70AAE4 - count;
        total = dword_70AAE0 - dword_70AAE4 + count;
        for (i = 0; i < total; i++) {
            int n = i < count ? list[i] : i + more;
            if (lampInUse(n)) {
                if (lampShown(n)) {
                    l->light = n;
                    l->dir.x = MODEL_LIGHTS[n].pos.x - pos->x;
                    l->dir.y = MODEL_LIGHTS[n].pos.y - pos->y;
                    l->dir.z = MODEL_LIGHTS[n].pos.z - pos->z;
                    l->pos.x = MODEL_LIGHTS[n].pos.x;
                    l->pos.y = MODEL_LIGHTS[n].pos.y;
                    l->pos.z = MODEL_LIGHTS[n].pos.z;
                    l->distance = l->dir.x * l->dir.x + l->dir.y * l->dir.y + l->dir.z * l->dir.z;
                    if (l->distance < MODEL_LIGHTS[l->light].range) {
                        MeshGlow *def = MODEL_LIGHTS[l->light].def;
                        float inv;
                        l->distance = (float)sqrt(l->distance);
                        inv = 1.0f / l->distance;
                        l->dir.x *= inv;
                        l->dir.y *= inv;
                        l->dir.z *= inv;
                        if (!MODEL_LIGHTS[n].def->cone || !(MODEL_LIGHTS[n].def->way.y * l->dir.y + MODEL_LIGHTS[n].def->way.z * l->dir.z + MODEL_LIGHTS[n].def->way.x * l->dir.x >= -def->cosine)) {
                            l->room = MODEL_LIGHTS[n].obj->prop->roomNum;
                            sub_8CBC0(near5, &l);
                        }
                    }
                }
            }
        }
        sub_8CC20(near5, pos, room, 3, 0);
        kept[0] = near5[0]->light;
        kept[1] = near5[1]->light;
        kept[2] = near5[2]->light;
    } else {
        for (i = 0; i < 3; i++) {
            l = near5[i];
            l->light = kept[i];
            if (l->light >= 0) {
                if (!lampShown(l->light))
                    l->light = -1;
                else {
                    l->dir.x = MODEL_LIGHTS[l->light].pos.x - pos->x;
                    l->dir.y = MODEL_LIGHTS[l->light].pos.y - pos->y;
                    l->dir.z = MODEL_LIGHTS[l->light].pos.z - pos->z;
                    l->pos.x = MODEL_LIGHTS[l->light].pos.x;
                    l->pos.y = MODEL_LIGHTS[l->light].pos.y;
                    l->pos.z = MODEL_LIGHTS[l->light].pos.z;
                    l->distance = l->dir.x * l->dir.x + l->dir.y * l->dir.y + l->dir.z * l->dir.z;
                    if (l->distance >= MODEL_LIGHTS[l->light].range)
                        l->light = -1;
                    else {
                        float inv;
                        l->distance = (float)sqrt(l->distance);
                        inv = 1.0f / l->distance;
                        l->dir.x *= inv;
                        l->dir.y *= inv;
                        l->dir.z *= inv;
                    }
                }
            }
        }
    }
    for (i = 0; i < 3 - first; i++) {
        if (near5[i]->light >= 0) {
            MeshGlow *def = MODEL_LIGHTS[near5[i]->light].def;
            RoomMesh *part = lampPart(MODEL_LIGHTS[near5[i]->light].obj, MODEL_LIGHTS[near5[i]->light].part);
            float f;
            if (near5[i]->distance <= def->range[0])
                f = 1.0f;
            else
                f = (def->range[1] - near5[i]->distance) / (def->range[1] - def->range[0]);
            f = def->onNow * f * 3.08784947e-05f;
            if (part->flicker) {
                float t = sub_1570B0(part->flicker + 1, *part->flicker);
                sub_8CD10(def->colour, def->colour2, t, &near5[i]->colour);
                near5[i]->colour.x *= f;
                near5[i]->colour.y *= f;
                near5[i]->colour.z *= f;
            } else {
                Vec3 c;
                c.x = def->bytes[3];
                c.y = def->bytes[2];
                c.z = def->bytes[1];
                near5[i]->colour.x = c.x * f;
                near5[i]->colour.y = c.y * f;
                near5[i]->colour.z = c.z * f;
            }
        }
        out[i + first] = near5[i];
    }
}

int   sub_115F10(int room);
int   sub_363880(Prop *holder, Vec3 *colour, Vec3 *dir);

#define OBJ_NUMBER(o)     (((char *)(o) - (char *)dword_70AADC) >> 9)
#define OBJ_LAMP(o)       ((int *)&(o)->unk034)             /* the two lamps that light it now, -1: none */
#define OBJ_LAMP_POS(o)   ((Vec3 *)&(o)->unk03C)            /* they go over to a new one slowly */
#define OBJ_LAMP_COLOUR(o) ((Vec3 *)&(o)->unk054)
#define STAGE_COLOUR(offset) FIELD(Vec3, stageGetCurrent(), offset)

#define SWAP_LIGHTS(a, b) { NearLight *t = a; a = b; b = t; }

/* the other lamp becomes the first */
static __forceinline void swapLamps(ObjInst *o)
{
    int k, lamp;
    for (k = 0; k < 3; k++) {
        float t = (&OBJ_LAMP_POS(o)[0].x)[k];
        (&OBJ_LAMP_POS(o)[0].x)[k] = (&OBJ_LAMP_POS(o)[1].x)[k];
        (&OBJ_LAMP_POS(o)[1].x)[k] = t;
        t = (&OBJ_LAMP_COLOUR(o)[0].x)[k];
        (&OBJ_LAMP_COLOUR(o)[0].x)[k] = (&OBJ_LAMP_COLOUR(o)[1].x)[k];
        (&OBJ_LAMP_COLOUR(o)[1].x)[k] = t;
    }
    lamp = o->unk034;
    o->unk034 = o->unk038;
    o->unk038 = lamp;
}

#define SQ(x) ((x) * (x))
#define SUM_SQ(x, y, z) (SQ(x) + SQ(y) + SQ(z))
#define TO_FLOAT(x) ((float)(x))

#define NORMALIZE_IF_LONG(v) { \
    float square = (v).x * (v).x + (v).y * (v).y + (v).z * (v).z; \
    if (square > 1e-7f) { \
        float inv = divSqrt(1.0f, square); \
        (v).x *= inv; \
        (v).y *= inv; \
        (v).z *= inv; \
    } \
}

static __forceinline int standsOn(Prop *p, Wall **out)
{
    if (p->kind == 8 && p->chr->unkC00) {
        *out = p->chr->unkC00;
        return 1;
    }
    if (p->unk21C) {
        *out = p->unk21C;
        return 1;
    }
    return 0;
}

/* The light of an object: the sun or the sky of the level, then lamps, then flashes of shots and explosions.
   dirSun to lightRest: with sun and sky, the first two of dirs and colours are these; without sun the first holds the sky, and nothing is ever put into the third (none and unit take its place).
   The names are guesses, and part of the match: the compiler places these six by the spelling of their names, and they were chosen for it among names that fit */
void sub_94FE0(ObjInst *o)
{
    Prop *p = o->prop;
    int number;
    Vec3 none = { 0.0f, 0.0f, 0.0f };
    Vec3 unit = { 1.0f, 0.0f, 0.0f };
    Vec3 dirSun, dirSky, dirRest;
    Vec3 lightSun, lightSky, lightRest;
    Vec3 ambient;
    Vec3 *colours[4];
    Vec3 *dirs[3];
    NearLight *lights[9];
    Vec3 pos;
    int room = p->roomNum;
    Prop *holder = p;
    Wall *stand = 0;
    int first, both, sunlit;
    int i, j, n, m;
    char *out;
    number = OBJ_NUMBER(o);
    if (p->unk00C & 0x20000000)
        return;
    p->unk00C |= 0x20000000;
    dirs[0] = &dirSun;
    dirs[1] = &dirSky;
    dirs[2] = &dirRest;
    colours[0] = &lightSun;
    colours[1] = &lightSky;
    colours[2] = &lightRest;
    colours[3] = &ambient;
    if (p->light && !(o->unk1F6 & 0x10)) {
        sub_8D430(o, 0, p);
        return;
    }
    if (o->prop->parent)
        for (i = 0; i < 9; i++)
            o->prop->closestLight[i] = o->prop->parent->prop->closestLight[i];
    if (room >= 202 && room < 206) {
        Player *player = &g_players[sub_356800(room - 202)];
        pos.x = player->unk0B4.x;
        pos.y = player->unk0B4.y;
        pos.z = player->unk0B4.z;
        room = player->unkF54;
    } else {
        pos.x = p->pos.x + p->centre.x;
        pos.y = p->pos.y + p->centre.y;
        pos.z = p->pos.z + p->centre.z;
        room = p->roomNum;
    }
    first = 1;
    both = 1;
    sunlit = 0;
    if (p->roomNum >= 202 && p->roomNum < 206)
        holder = g_players[sub_356800(p->roomNum - 202)].prop;
    else if (p->parent)
        holder = p->parent->prop;
    if (standsOn(holder, &stand) && stand) {
        if (stand->unk08 & 0x200) {
            sunlit = 1;
            first = 2;
        }
        if (stand->unk08 & 0x400) {
            first--;
            both = 0;
        }
    } else if (p->def->flags & 0x10000000) {
        sunlit = 1;
        both = 0;
    }
    lights[0] = 0;
    lights[1] = 0;
    sub_94A00(o, number, &pos, room, lights, first);
    sub_8D2C0(o, number, &pos, room, &lights[3]);
    sub_1099E0(o, number, &pos, room, &lights[6]);
    ambient.x = STAGE_COLOUR(0x5C).x;
    ambient.y = STAGE_COLOUR(0x5C).y;
    ambient.z = STAGE_COLOUR(0x5C).z;
    n = 0;
    m = 0;
    for (i = first; i < 9; i++) {
        if (lights[i]->light >= 0) {
            if (lights[i]->distance <= 0.01f)
                lights[i]->score = 0.0f;
            else
                lights[i]->score = (lights[i]->colour.x + lights[i]->colour.y + lights[i]->colour.z) / lights[i]->distance;
            lights[first + n + m] = lights[i];
            if (i < 3)
                n++;
            else
                m++;
        }
    }
    for (i = 0; i < n; i++)
        for (j = i + 1; j < n; j++)
            if (lights[first + i]->score < lights[first + j]->score)
                SWAP_LIGHTS(lights[first + i], lights[first + j])
    for (i = first + n; i < first + n + m; i++)
        for (j = i + 1; j < first + n + m; j++)
            if (lights[i]->score < lights[j]->score)
                SWAP_LIGHTS(lights[i], lights[j])
    if (!first) {
        if (n > 1 && lights[1] && lights[0]) {
            if (o->unk034 == lights[1]->light || o->unk038 == lights[0]->light)
                SWAP_LIGHTS(lights[0], lights[1])
        } else if (n == 1 && lights[0] && o->unk038 == lights[0]->light)
            swapLamps(o);
    }
    for (i = 0; i < 2; i++) {
        if (n > i) {
            if (OBJ_LAMP(o)[i] >= 0) {
                OBJ_LAMP_POS(o)[i].x += (MODEL_LIGHTS[lights[first + i]->light].pos.x - OBJ_LAMP_POS(o)[i].x) * 0.05f;
                OBJ_LAMP_POS(o)[i].y += (MODEL_LIGHTS[lights[first + i]->light].pos.y - OBJ_LAMP_POS(o)[i].y) * 0.05f;
                OBJ_LAMP_POS(o)[i].z += (MODEL_LIGHTS[lights[first + i]->light].pos.z - OBJ_LAMP_POS(o)[i].z) * 0.05f;
            } else {
                OBJ_LAMP_POS(o)[i].x = MODEL_LIGHTS[lights[first + i]->light].pos.x;
                OBJ_LAMP_POS(o)[i].y = MODEL_LIGHTS[lights[first + i]->light].pos.y;
                OBJ_LAMP_POS(o)[i].z = MODEL_LIGHTS[lights[first + i]->light].pos.z;
            }
            lights[first + i]->dir.x = OBJ_LAMP_POS(o)[i].x - pos.x;
            lights[first + i]->dir.y = OBJ_LAMP_POS(o)[i].y - pos.y;
            lights[first + i]->dir.z = OBJ_LAMP_POS(o)[i].z - pos.z;
            NORMALIZE_IF_LONG(lights[first + i]->dir)
            OBJ_LAMP_COLOUR(o)[i].x += (lights[first + i]->colour.x - OBJ_LAMP_COLOUR(o)[i].x) * 0.05f;
            OBJ_LAMP_COLOUR(o)[i].y += (lights[first + i]->colour.y - OBJ_LAMP_COLOUR(o)[i].y) * 0.05f;
            OBJ_LAMP_COLOUR(o)[i].z += (lights[first + i]->colour.z - OBJ_LAMP_COLOUR(o)[i].z) * 0.05f;
            OBJ_LAMP(o)[i] = lights[first + i]->light;
            if (first + i < 2) {
                dirs[first + i] = &lights[first + i]->dir;
                colours[first + i] = &OBJ_LAMP_COLOUR(o)[i];
            }
        } else {
            if (first + i < 2) {
                dirs[first + i]->x = OBJ_LAMP_POS(o)[i].x - pos.x;
                dirs[first + i]->y = OBJ_LAMP_POS(o)[i].y - pos.y;
                dirs[first + i]->z = OBJ_LAMP_POS(o)[i].z - pos.z;
                NORMALIZE_IF_LONG(*dirs[first + i])
            }
            OBJ_LAMP_COLOUR(o)[i].x -= OBJ_LAMP_COLOUR(o)[i].x * 0.05f;
            OBJ_LAMP_COLOUR(o)[i].y -= OBJ_LAMP_COLOUR(o)[i].y * 0.05f;
            OBJ_LAMP_COLOUR(o)[i].z -= OBJ_LAMP_COLOUR(o)[i].z * 0.05f;
            if (OBJ_LAMP_COLOUR(o)[i].z * OBJ_LAMP_COLOUR(o)[i].z + OBJ_LAMP_COLOUR(o)[i].y * OBJ_LAMP_COLOUR(o)[i].y + OBJ_LAMP_COLOUR(o)[i].x * OBJ_LAMP_COLOUR(o)[i].x < 0.0001f)
                OBJ_LAMP(o)[i] = -1;
            if (first + i < 2)
                colours[first + i] = &OBJ_LAMP_COLOUR(o)[i];
        }
    }
    if (first > 0) {
        if (sunlit) {
            if (both) {
                dirs[0]->x = STAGE_COLOUR(0x2C).x;
                dirs[0]->y = STAGE_COLOUR(0x2C).y;
                dirs[0]->z = STAGE_COLOUR(0x2C).z;
                dirs[1]->x = STAGE_COLOUR(0x44).x;
                dirs[1]->y = STAGE_COLOUR(0x44).y;
                dirs[1]->z = STAGE_COLOUR(0x44).z;
            } else {
                dirs[0]->x = STAGE_COLOUR(0x2C).x;
                dirs[0]->y = STAGE_COLOUR(0x2C).y;
                dirs[0]->z = STAGE_COLOUR(0x2C).z;
            }
        } else {
            dirs[0]->x = STAGE_COLOUR(0x44).x;
            dirs[0]->y = STAGE_COLOUR(0x44).y;
            dirs[0]->z = STAGE_COLOUR(0x44).z;
        }
    }
    dirs[2] = &unit;
    colours[2] = &none;
    for (i = first, j = 0; i < 3; i++) {
        if (j >= m)
            break;
        if (colours[i]->x < 0.1f && colours[i]->y < 0.1f && colours[i]->z < 0.1f) {
            dirs[i] = &lights[first + n + j]->dir;
            colours[i] = &lights[first + n + j]->colour;
            j++;
        }
    }
    if (first > 0) {
        float bright = 0.0f, total = 0.0f, sun = 1.0f;
        if (sunlit) {
            if (stand) {
                float distance[10];
                int count = stand->numPoints;
                if (count > 10)
                    count = 10;
                for (i = 0; i < count; i++) {
                    distance[i] = TO_FLOAT(sqrt(SUM_SQ(o->prop->pos.x - stand->points[i].pos.x, o->prop->pos.y - stand->points[i].pos.y, o->prop->pos.z - stand->points[i].pos.z)));
                    total += distance[i];
                }
                for (i = 0; i < count; i++)
                    bright += (1.0f - distance[i] * (1.0f / total)) * ((unsigned char *)&stand->points[i].unk14)[3];
                bright /= (count - 1) * 255.0f;
                sun = (bright - F32(holder->obj, 0x188)) * 0.05f + F32(holder->obj, 0x188);
                F32(holder->obj, 0x188) = sun;
            }
            colours[0]->x = STAGE_COLOUR(0x38).x * sun;
            colours[0]->y = STAGE_COLOUR(0x38).y * sun;
            colours[0]->z = STAGE_COLOUR(0x38).z * sun;
            if (both) {
                colours[1]->x = STAGE_COLOUR(0x50).x * 0.5f;
                colours[1]->y = STAGE_COLOUR(0x50).y * 0.5f;
                colours[1]->z = STAGE_COLOUR(0x50).z * 0.5f;
            }
        } else {
            colours[0]->x = STAGE_COLOUR(0x50).x * 0.5f;
            colours[0]->y = STAGE_COLOUR(0x50).y * 0.5f;
            colours[0]->z = STAGE_COLOUR(0x50).z * 0.5f;
        }
    }
    if (dword_79094C == 100 && p->obj->unk087 && (p->obj->prop->flags018 & 4)) {
        colours[3]->x = dword_7AC880[sub_115F10(p->roomNum)].x;
        colours[3]->y = dword_7AC880[sub_115F10(p->roomNum)].y;
        colours[3]->z = dword_7AC880[sub_115F10(p->roomNum)].z;
    }
    if (o->unk1F6 & 2)
        sub_363880(holder, colours[2], dirs[2]);
    else if (o->unk1F6 & 4) {
        float glow = (dword_7A38A0[(unsigned int)(((float)fmod(dword_7DE318 * (1.0f / dword_4E8CEC) * 12.0f, 6.2831855f) - 3.1415927f) * 325.94931f + 0.5f) & 0x7FF] + 1.0f) * 0.4f + colours[2]->x;
        colours[2]->x = MIN(glow, 0.999f);
    } else if (o->unk1F6 & 0x10)
        sub_8D930(p, colours, dirs);
    S32(o, 0x78) = (int)dbAlloc(128);
    out = (char *)S32(o, 0x78);
    for (i = 0; i < 3; i++) {
        int on = colours[i]->x * colours[i]->x + colours[i]->y * colours[i]->y + colours[i]->z * colours[i]->z > 0.0f;
        dirs[i]->x *= 8000.0f;
        dirs[i]->y *= 8000.0f;
        dirs[i]->z *= 8000.0f;
        sub_18E910((float *)out, on, dirs[i], colours[i]);
        out += 40;
    }
    F32(o, 0x6C) = colours[3]->x;
    F32(o, 0x70) = colours[3]->y;
    F32(o, 0x74) = colours[3]->z;
}

/* how bright a colour looks: green counts most */
#define BRIGHTNESS(c) ((((c).x * 5.0f) + ((c).y * 6.0f)) + (c).z)

/* The light of an object in a network game or on level 102: lamps and flashes, and the plain light of its room */
void sub_96C20(ObjInst *o)
{
    Prop *p = o->prop;
    int number = OBJ_NUMBER(o);
    Vec3 none = { 0.0f, 0.0f, 0.0f };
    Vec3 unit = { 1.0f, 0.0f, 0.0f };
    Vec3 noPlace = { 0.0f, 0.0f, 0.0f };
    Vec3 dir[3];
    Vec4 ambient;
    Vec3 *dirs[3];
    Vec3 *places[3];
    Vec3 *colours[4];
    NearLight *lights[9];
    Vec3 pos;
    Player *player = 0;
    int room = p->roomNum;
    int i, j, n, m, count;
    if (!(g_gameFlags & 0x20000000) && dword_79094C != 102) {
        sub_94FE0(o);
        return;
    }
    if (p->unk00C & 0x20000000)
        return;
    p->unk00C |= 0x20000000;
    colours[3] = (Vec3 *)&ambient;
    if (p->light) {
        sub_8D430(o, 0, p);
        return;
    }
    if (p->parent)
        for (i = 0; i < 9; i++)
            p->closestLight[i] = p->parent->prop->closestLight[i];
    if (room >= 202 && room < 206) {
        player = &g_players[sub_356800(room - 202)];
        pos.x = player->unk0B4.x;
        pos.y = player->unk0B4.y;
        pos.z = player->unk0B4.z;
        room = player->unkF54;
    } else {
        pos.x = p->pos.x + p->centre.x;
        pos.y = p->pos.y + p->centre.y;
        pos.z = p->pos.z + p->centre.z;
        room = p->roomNum;
    }
    sub_94A00(o, number, &pos, room, lights, 0);
    if (!(g_gameFlags & 0x20000000)) {
        sub_8D2C0(o, number, &pos, room, &lights[3]);
        sub_1099E0(o, number, &pos, room, &lights[6]);
        count = 9;
    } else
        count = 3;
    sub_8D040(o, colours[3]);
    n = 0;
    m = 0;
    for (i = 0; i < count; i++) {
        if (lights[i]->light >= 0) {
            if (lights[i]->distance < 1.0f)
                lights[i]->score = BRIGHTNESS(lights[i]->colour);
            else
                lights[i]->score = BRIGHTNESS(lights[i]->colour) / lights[i]->distance;
            lights[n + m] = lights[i];
            if (i < 3)
                n++;
            else
                m++;
        }
    }
    for (i = 0; i < n; i++)
        for (j = i + 1; j < n; j++)
            if (lights[i]->score < lights[j]->score)
                SWAP_LIGHTS(lights[i], lights[j])
    for (i = n; i < n + m; i++)
        for (j = i + 1; j < n + m; j++)
            if (lights[i]->score < lights[j]->score)
                SWAP_LIGHTS(lights[i], lights[j])
    if (n > 1) {
        if (o->unk034 == lights[1]->light || o->unk038 == lights[0]->light)
            SWAP_LIGHTS(lights[0], lights[1])
    } else if (n == 1 && o->unk038 == lights[0]->light)
        swapLamps(o);
    for (i = 0; i < 2; i++) {
        if (n > i) {
            if (OBJ_LAMP(o)[i] >= 0) {
                OBJ_LAMP_POS(o)[i].x += (MODEL_LIGHTS[lights[i]->light].pos.x - OBJ_LAMP_POS(o)[i].x) * 0.05f;
                OBJ_LAMP_POS(o)[i].y += (MODEL_LIGHTS[lights[i]->light].pos.y - OBJ_LAMP_POS(o)[i].y) * 0.05f;
                OBJ_LAMP_POS(o)[i].z += (MODEL_LIGHTS[lights[i]->light].pos.z - OBJ_LAMP_POS(o)[i].z) * 0.05f;
            } else {
                OBJ_LAMP_POS(o)[i].x = MODEL_LIGHTS[lights[i]->light].pos.x;
                OBJ_LAMP_POS(o)[i].y = MODEL_LIGHTS[lights[i]->light].pos.y;
                OBJ_LAMP_POS(o)[i].z = MODEL_LIGHTS[lights[i]->light].pos.z;
            }
            lights[i]->dir.x = OBJ_LAMP_POS(o)[i].x - pos.x;
            lights[i]->dir.y = OBJ_LAMP_POS(o)[i].y - pos.y;
            lights[i]->dir.z = OBJ_LAMP_POS(o)[i].z - pos.z;
            NORMALIZE_IF_LONG(lights[i]->dir)
            OBJ_LAMP_COLOUR(o)[i].x += (lights[i]->colour.x - OBJ_LAMP_COLOUR(o)[i].x) * 0.05f;
            OBJ_LAMP_COLOUR(o)[i].y += (lights[i]->colour.y - OBJ_LAMP_COLOUR(o)[i].y) * 0.05f;
            OBJ_LAMP_COLOUR(o)[i].z += (lights[i]->colour.z - OBJ_LAMP_COLOUR(o)[i].z) * 0.05f;
            OBJ_LAMP(o)[i] = lights[i]->light;
            dirs[i] = &lights[i]->dir;
            places[i] = &OBJ_LAMP_POS(o)[i];
            colours[i] = &OBJ_LAMP_COLOUR(o)[i];
        } else {
            dirs[i] = &dir[i];
            dirs[i]->x = OBJ_LAMP_POS(o)[i].x - pos.x;
            dirs[i]->y = OBJ_LAMP_POS(o)[i].y - pos.y;
            dirs[i]->z = OBJ_LAMP_POS(o)[i].z - pos.z;
            NORMALIZE_IF_LONG(*dirs[i])
            OBJ_LAMP_COLOUR(o)[i].x -= OBJ_LAMP_COLOUR(o)[i].x * 0.05f;
            OBJ_LAMP_COLOUR(o)[i].y -= OBJ_LAMP_COLOUR(o)[i].y * 0.05f;
            OBJ_LAMP_COLOUR(o)[i].z -= OBJ_LAMP_COLOUR(o)[i].z * 0.05f;
            OBJ_LAMP(o)[i] = -1;
            places[i] = &OBJ_LAMP_POS(o)[i];
            colours[i] = &OBJ_LAMP_COLOUR(o)[i];
        }
    }
    places[2] = &noPlace;
    dirs[2] = &unit;
    colours[2] = &none;
    for (i = 0, j = 0; i < 3; i++) {
        if (j >= m)
            break;
        if (colours[i]->x < 0.1f && colours[i]->y < 0.1f && colours[i]->z < 0.1f) {
            dirs[i] = &lights[n + j]->dir;
            places[i] = &lights[n + j]->pos;
            colours[i] = &lights[n + j]->colour;
            j++;
        }
    }
    sub_18E9E0(o, (int)player, dirs, colours, places);
}


#define DOT(a, b) ((a).x * (b).x + (a).y * (b).y + (a).z * (b).z)
#define LENGTH(a) sqrt(DOT(a, a))
#define LIES_IN(v, limit) ((limit) > (v).x && (v).x > 0.0f - (limit) && (limit) > (v).y && (v).y > 0.0f - (limit) && (limit) > (v).z && (v).z > 0.0f - (limit))

/* the glow round the lights of a part of a prop: measures how much of each is seen, at nine points, and draws what was measured before. */
void sub_8EAC0(Prop *prop, int part, RoomMesh *mesh, Mtx *view, Mtx *world, int index)
{
    MeshGlow *glow = mesh->lights;
    float share = sub_1CDAE0() > 1 ? 0.5f : 1.0f;
    float scale = (viewGetFov(dword_7B0CC0) / dword_7B0CC0->fov) * share;
    int   n;

    for (n = 0; n < mesh->numLights; glow++, n++) {
        Vec4  point[9], seen[9];
        Vec3  screen[9];
        float size;
        Vec3  off, at;
        unsigned int roomColour, colour;
        int   on, k;

        if (glow->kind == 1) {
            glow->onNow = glow->on;
            goto next;
        }
        if (!sub_17A80(dword_7B0CC0->num, (char *)glow + index, (int)prop->obj))
            goto next;
        size = glow->size * scale;
        at.x = glow->middle.x;
        at.y = glow->middle.y;
        at.z = glow->middle.z;
        off.x = glow->way.x * 0.02f;
        point[0].x = at.x + off.x;
        off.y = glow->way.y * 0.02f;
        point[0].y = at.y + off.y;
        off.z = glow->way.z * 0.02f;
        point[0].z = at.z + off.z;
        for (k = 0; k < 4; k++) {
            at.x = glow->corners[k].x;
            at.y = glow->corners[k].y;
            at.z = glow->corners[k].z;
            point[k + 1].x = at.x + off.x;
            point[k + 1].y = at.y + off.y;
            point[k + 1].z = at.z + off.z;
        }
        for (k = 0; k < 4; k++) {
            at.x = glow->corners[k].x;
            at.y = glow->corners[k].y;
            at.z = glow->corners[k].z;
            at.x -= glow->middle.x;
            at.y -= glow->middle.y;
            at.z -= glow->middle.z;
            at.x = at.x * 0.5f + glow->middle.x;
            at.y = at.y * 0.5f + glow->middle.y;
            at.z = at.z * 0.5f + glow->middle.z;
            point[k + 5].x = at.x + off.x;
            point[k + 5].y = at.y + off.y;
            point[k + 5].z = at.z + off.z;
        }
        glow->onNow = glow->on;
        if (prop->kind == 2 && sub_115EC0(prop->roomNum, &roomColour, &on)) {
            glow->colour = roomColour;
            glow->onNow = on;
        }
        for (k = 0; k < 9; k++) {
            int   measured = 0, drawn = 0;
            float limit, wide, depth, width, x, y, z;

            matTransformPoint4(view, (Vec3 *)&point[k], &seen[k]);
            limit = seen[k].w;
            wide = limit * 2.0f;
            if (LIES_IN(seen[k], limit)) {
                measured = 1;
                if (k == 0)
                    drawn = 1;
            } else if (k == 0 && LIES_IN(seen[0], wide)) {
                drawn = 1;
            } else {
                continue;
            }
            width = size / seen[k].w;
            depth = 1.0f / seen[k].w;
            z = seen[k].z * depth;
            x = (depth * seen[k].x) * dword_7E71C8->halfWidth + dword_7E71C8->cx;
            screen[k].x = x;
            y = dword_7E71C8->cy - (seen[k].y * depth) * dword_7E71C8->halfHeight;
            screen[k].y = y;
            screen[k].z = z;
            if (glow->kind == 0 && width < 4.0f)
                goto next;
            if (measured)
                sub_17B50(x, y, z, k == 0 ? 100 : k < 5 ? 40 : 60);
            if (drawn && (glow->kind == 0 || glow->kind == 3)) {
                Vec3  way, eye;
                float cosine, facing;
                unsigned int now, level, alpha;

                way.x = glow->way.x;
                way.y = glow->way.y;
                way.z = glow->way.z;
                matRotateVec(world, &way);
                matTransformPoint(world, (Vec3 *)&point[0]);
                eye.x = dword_7B0CC0->unk27C.x - point[0].x;
                eye.y = dword_7B0CC0->unk27C.y - point[0].y;
                eye.z = dword_7B0CC0->unk27C.z - point[0].z;
                cosine = DOT(way, eye) / TO_FLOAT(sqrt(DOT(eye, eye)));
                if (cosine >= 0.0f)
                    facing = cosine >= 0.2f ? 1.0f : cosine * 5.0f;
                else
                    facing = 0.0f;
                now = (unsigned int)((sub_18000(dword_7B0CC0->num, (char *)glow + index, (int)prop->obj) * facing * 0.002f) * 127.0f);
                if (dword_7B0CC0->num < 4 && !prop->unk032) {
                    level = (glow->shown[dword_7B0CC0->num] + now) >> 1;
                    glow->shown[dword_7B0CC0->num] = level;
                } else {
                    level = now;
                }
                alpha = (unsigned int)((float)glow->bright * (float)level * (1.0f / 256.0f));
                if (alpha > 0) {
                    if (glow->kind == 3) {
                        Vec3 place;

                        place.x = glow->middle.x;
                        place.y = glow->middle.y;
                        place.z = glow->middle.z;
                        if (prop->obj->mtx)
                            matTransformPoint(prop->obj->mtx + part * 16, &place);
                        place.x = prop->pos.x + place.x;
                        place.y = prop->pos.y + place.y;
                        place.z = prop->pos.z + place.z;
                        labelAdd(dword_7B0CC0->num, glow->type, &place, alpha);
                    } else {
                        int pixels, texture;

                        if (alpha > 40)
                            pixels = (int)(alpha * width * (1.0f / 127.0f));
                        else
                            pixels = (int)((width * 40.0f) * (1.0f / 127.0f));
                        texture = -1;
                        if (mesh->flicker) {
                            float t = sub_1570B0(mesh->flicker + 1, *mesh->flicker);
                            Vec3  mix;

                            sub_8CD10(glow->colour, glow->colour2, t, &mix);
                            colour = ((((unsigned char)mix.x << 8 | (unsigned char)mix.y) << 8 | (unsigned char)mix.z) << 8) | (alpha & 0xFF);
                        } else {
                            colour = glow->colour | alpha;
                        }
                        if (glow->material >= 0)
                            texture = prop->obj->model->partTex[glow->material].texture;
                        sub_17C30(dword_7B0CC0->num, texture, glow->type, screen[0].x, screen[0].y, pixels, pixels, colour);
                    }
                }
            }
        }
        sub_17B10();
next:;
    }
}

#define BYTE_UNIT 0.0039215689f

/* takes in the lamps of a model that comes on screen: two kinds are the lights of the level, the rest go into the list */
void sub_8C910(ObjInst *obj)
{
    ObjModel *model = obj->model;
    int part, i, n = 0;
    RoomMesh *mesh = (RoomMesh *)model - model->numParts;

    for (part = 0; (void *)mesh < (void *)model; mesh++, part++) {
        for (i = 0; i < mesh->numLights; i++) {
            MeshGlow *glow = &mesh->lights[i];

            glow->onNow = glow->on;
            if (glow->unk04 & 4) {
                Stage *stage = stageGetCurrent();

                if (stage) {
                    stage->sunColour.x = glow->bytes[3] * BYTE_UNIT;
                    stage->sunColour.y = glow->bytes[2] * BYTE_UNIT;
                    stage->sunColour.z = glow->bytes[1] * BYTE_UNIT;
                    stage->sunDir.x = 0.0f - glow->way.x;
                    stage->sunDir.y = 0.0f - glow->way.y;
                    stage->sunDir.z = 0.0f - glow->way.z;
                }
            } else if (glow->unk04 & 0x80) {
                Stage *stage = stageGetCurrent();

                if (stage) {
                    stage->skyColour.x = glow->bytes[3] * BYTE_UNIT;
                    stage->skyColour.y = glow->bytes[2] * BYTE_UNIT;
                    stage->skyColour.z = glow->bytes[1] * BYTE_UNIT;
                    stage->skyDir.x = 0.0f - glow->way.x;
                    stage->skyDir.y = 0.0f - glow->way.y;
                    stage->skyDir.z = 0.0f - glow->way.z;
                }
            } else {
                while (lampInUse(n) || MODEL_LIGHTS[n].part == -1)
                    n++;
                if (n >= dword_70AAE0)
                    n = dword_70AAE0;
                if (n < 325) {
                    MODEL_LIGHTS[n].range = glow->range[1] * glow->range[1];
                    MODEL_LIGHTS[n].unk18 = mesh->parts;
                    MODEL_LIGHTS[n].obj = obj;
                    MODEL_LIGHTS[n].part = part;
                    MODEL_LIGHTS[n].def = glow;
                    MODEL_LIGHTS[n].flags = (glow->unk04 >> 4) & 1;
                    if (glow->cone) {
                        MODEL_LIGHTS[n].dir[0] = (int)(glow->way.x * 127.0f);
                        MODEL_LIGHTS[n].dir[1] = (int)(glow->way.y * 127.0f);
                        MODEL_LIGHTS[n].dir[2] = (int)(glow->way.z * 127.0f);
                        MODEL_LIGHTS[n].flags |= 2;
                    }
                    if (mesh->parts)
                        MODEL_LIGHTS[n].flags |= 4;
                    if (n >= dword_70AAE0)
                        dword_70AAE0++;
                }
            }
        }
    }
}
