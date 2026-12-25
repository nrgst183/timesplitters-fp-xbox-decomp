/* 0x17F2F0 - 0x182C90, making the vehicles of a level and the places they go back to. A file of its own: only these functions use
   0x74C508 to 0x74C670, and they call the small 0x172C10 of vehicle.c, which would be inlined there */
#include <string.h>
#include <math.h>
#include "actors.h"
#include "weapons.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "physics.h"
#include "rooms.h"
#include "spawn.h"
#include "system.h"
#include "sound.h"
#include "effects.h"
#include "vehicle.h"
#include "worldcalls.h"

static int dword_74C66C;
extern int dword_74C59C;
static Vehicle *dword_74C508, **dword_74C50C;    /* the four vehicles, and those that are free */
static unsigned int dword_74C670;                           /* how many are free */
extern int dword_7A20C4;
extern EmitterDef unk_74C5A0;
extern ParticleDef unk_74C518;
extern VehicleDef unk_4E84A8[6];
extern WheelDef unk_4E8270[];
extern UnitSetup unk_4E8300[];

void sub_172C10(Prop *obj, int i, int value);
void sub_17BB10(Damage *hit);
void sub_17BC90(Prop *obj, Contact *contact, float speed);
int  sub_17BDC0(int body, Contact *contact, int unused, float speed, Vec3 *velocity);
void sub_17CAE0(Prop *obj, BodyPush *push);
void sub_177960(Prop *obj, VehicleInput *input);
void sub_1764F0(Prop *obj);
void sub_176510(Prop *obj);
void sub_17C2E0(Prop *obj);
void sub_17E680(Prop *obj);
void sub_173790(Prop *prop);
void sub_59A40(Prop *prop, int anim, Vec3 *out);
void sub_174120(Prop *prop);
void sub_176150(Prop *prop, Contact *contact);
void sub_176360(Prop *prop, Contact *contact);
void sub_177AE0(Prop *prop);
char *sub_177C20(Prop *prop, char *text);
void debugNull(void);

/* object handles: the top 10 bits index a 744-byte slot whose +44 must equal the handle */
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

static __forceinline Vec3 *partPoint(ObjModel *model, int n)
{
    RoomMesh *mesh = (RoomMesh *)model - model->numParts;

    return &mesh[n >> 16].points[n & 0xFFFF].pos;
}

/* empty the list of the vehicles and make the emitter of the dust they raise */
void sub_17F2F0(void)
{
    dword_74C66C = 0;
    dword_7A20C4 = 0;
    dword_7A20C0 = 0;
    memset(dword_74C510, 0, 368);
    memset(dword_74C508, 0, 4 * sizeof(Vehicle));
    for (dword_74C670 = 0; dword_74C670 < 4; dword_74C670++)
        dword_74C50C[dword_74C670] = &dword_74C508[dword_74C670];

    emitterDefInit(&unk_74C5A0, 0, 0, 1, 1.0f, 0x326, 0, 1.0f);
    sub_111680(0x12121300, 0x10101100, 0xC0C0D00, 0.5f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(0.8f, 0.0f, 1.2f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 8.0f, 0.1f, 1.0f);
    sub_111920(0.1f, 0.0f, 0.8f, 0.0f);
    particleDefInit(&unk_74C518, (int)&unk_74C5A0, 0, 0, 1.4f, 0.2f, 0.05f);
    sub_111510(0.16f, 0.05f, 20.0f, 0.05f);
}

#define SQ(x) ((x) * (x))
#define SUM_SQ(x, y, z) (SQ(y) + SQ(x) + SQ(z))
#define TO_FLOAT(x) ((float)(x))
#define LENGTH(x, y, z) TO_FLOAT(sqrt(SUM_SQ(x, y, z)))
#define DISTANCE(a, b) LENGTH((a)->x - (b)->x, (a)->y - (b)->y, (a)->z - (b)->z)
/* the radius of a wheel: from its hub to a point of its rim */
#define RADIUS(out, a, b) { \
        float length = DISTANCE(a, b); \
        out = length; \
    }

/* the same with the order of the sum stated: the square on the axis `last` is added to the two others */
#define RADIUS_ORDER(out, a, b, last, p, q) { \
        float length = TO_FLOAT(sqrt(SQ((a)->last - (b)->last) + (SQ((a)->p - (b)->p) + SQ((a)->q - (b)->q)))); \
        out = length; \
    }

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* wheel i of a vehicle, of a kind of the table */
static __inline void wheelInit(Prop *prop, int i, int kind)
{
    Vehicle *v = (Vehicle *)prop->data;
    WheelDef *def = &unk_4E8270[kind];

    v->wheel[i].unk00 = &def->radius;
    v->wheel[i].unk18 = 0.0f;
    v->wheel[i].angle = 0.0f;
    v->wheel[i].unk4C = 0.0f;
    v->wheel[i].unk54 = 0.0f;
    v->wheel[i].unk58 = 0.0f;
    v->wheel[i].unk20 = 1.0f / def->radius;
    v->wheel[i].tick = 0;
}

/* half the distance between two places on one axis */
#define HALF_WIDTH(out, difference) { \
        float value = difference; \
        float width = absFloat(value); \
        \
        out = width * 0.5f; \
    }

/* the wheels, the seats and the springs of one kind of car */
void sub_17F830(Prop *prop, Setup64 *setup)
{
    Vehicle *v = (Vehicle *)prop->data;
    float side, end;

    v->wheel[0].part = 4;
    v->wheel[1].part = 5;
    v->wheel[2].part = 3;
    v->wheel[3].part = 2;
    v->wheel[0].point = partPoint(prop->obj->model, 3);
    v->wheel[1].point = partPoint(prop->obj->model, 4);
    v->wheel[2].point = partPoint(prop->obj->model, 2);
    v->wheel[3].point = partPoint(prop->obj->model, 1);
    RADIUS(v->wheel[0].radius, v->wheel[0].point, partPoint(prop->obj->model, 7))
    RADIUS(v->wheel[1].radius, v->wheel[1].point, partPoint(prop->obj->model, 8))
    RADIUS(v->wheel[2].radius, v->wheel[2].point, partPoint(prop->obj->model, 6))
    RADIUS(v->wheel[3].radius, v->wheel[3].point, partPoint(prop->obj->model, 5))
    v->wheel[0].place.x = v->wheel[0].point->x;
    v->wheel[0].place.y = v->wheel[0].point->y;
    v->wheel[0].place.z = v->wheel[0].point->z;
    v->wheel[0].flags |= 3;
    v->wheel[1].place.x = v->wheel[1].point->x;
    v->wheel[1].place.y = v->wheel[1].point->y;
    v->wheel[1].place.z = v->wheel[1].point->z;
    v->wheel[1].flags |= 1;
    v->wheel[2].place.x = v->wheel[2].point->x;
    v->wheel[2].place.y = v->wheel[2].point->y;
    v->wheel[2].place.z = v->wheel[2].point->z;
    v->wheel[2].flags |= 1;
    v->wheel[3].place.x = v->wheel[3].point->x;
    v->wheel[3].place.y = v->wheel[3].point->y;
    v->wheel[3].place.z = v->wheel[3].point->z;
    v->wheel[3].flags |= 3;
    wheelInit(prop, 0, setup->unk24[1]);
    wheelInit(prop, 1, setup->unk24[2]);
    wheelInit(prop, 2, setup->unk24[2]);
    wheelInit(prop, 3, setup->unk24[1]);

    v->seat[0].kind = 0;
    v->seat[0].rider = 0;
    v->seat[0].point = 9;
    v->seat[0].gun = -1;
    v->seat[0].anim[0] = 132;
    v->seat[0].anim[1] = 133;
    v->seat[0].idle = 134;
    v->seat[0].unk14 = 138;
    v->seat[0].unk18 = 129;
    v->seat[0].unk1C = 130;
    v->seat[1].kind = 1;
    v->seat[1].rider = 0;
    v->seat[1].point = 10;
    v->seat[1].anim[0] = 136;
    v->seat[1].anim[1] = 137;
    v->seat[1].idle = 135;
    v->seat[1].unk14 = 0;
    v->seat[1].unk18 = 127;
    v->seat[1].unk1C = 128;
    HALF_WIDTH(side, v->wheel[3].place.x - v->wheel[0].place.x)
    HALF_WIDTH(end, v->wheel[0].place.z - v->wheel[1].place.z)
    v->numGuns = 0;
    v->numSeats = 2;
    v->seat[1].gun = -1;
    v->unk4F4 = 6;
    v->springPoint = 0;

    v->spring[0].x = 0.0f;
    v->spring[0].y = 0.0f;
    v->spring[0].z = end;
    v->spring[1].x = -side;
    v->spring[1].y = 0.0f;
    v->spring[1].z = 0.0f;
    v->spring[2].x = 0.0f;
    v->spring[2].y = 0.0f;
    v->spring[2].z = -end;
    v->spring[3].x = side;
    v->spring[3].y = 0.0f;
    v->spring[3].z = 0.0f;
    sub_111AE0(&v->wheel[1].smoke, &unk_74C518, 64, 0, 0);
    sub_111AE0(&v->wheel[2].smoke, &unk_74C518, 64, 0, 0);
}

/* another car, with its own animations */
void sub_17FF70(Prop *prop, Setup64 *setup)
{
    Vehicle *v = (Vehicle *)prop->data;
    float side, end;

    v->wheel[0].part = 3;
    v->wheel[1].part = 5;
    v->wheel[2].part = 4;
    v->wheel[3].part = 2;
    v->wheel[0].point = partPoint(prop->obj->model, 3);
    v->wheel[1].point = partPoint(prop->obj->model, 4);
    v->wheel[2].point = partPoint(prop->obj->model, 2);
    v->wheel[3].point = partPoint(prop->obj->model, 1);
    RADIUS(v->wheel[0].radius, v->wheel[0].point, partPoint(prop->obj->model, 7))
    RADIUS(v->wheel[1].radius, v->wheel[1].point, partPoint(prop->obj->model, 8))
    RADIUS(v->wheel[2].radius, v->wheel[2].point, partPoint(prop->obj->model, 6))
    RADIUS(v->wheel[3].radius, v->wheel[3].point, partPoint(prop->obj->model, 5))
    v->wheel[0].place.x = v->wheel[0].point->x;
    v->wheel[0].place.y = v->wheel[0].point->y;
    v->wheel[0].place.z = v->wheel[0].point->z;
    v->wheel[0].flags |= 3;
    v->wheel[1].place.x = v->wheel[1].point->x;
    v->wheel[1].place.y = v->wheel[1].point->y;
    v->wheel[1].place.z = v->wheel[1].point->z;
    v->wheel[1].flags |= 1;
    v->wheel[2].place.x = v->wheel[2].point->x;
    v->wheel[2].place.y = v->wheel[2].point->y;
    v->wheel[2].place.z = v->wheel[2].point->z;
    v->wheel[2].flags |= 1;
    v->wheel[3].place.x = v->wheel[3].point->x;
    v->wheel[3].place.y = v->wheel[3].point->y;
    v->wheel[3].place.z = v->wheel[3].point->z;
    v->wheel[3].flags |= 3;
    wheelInit(prop, 0, setup->unk24[1]);
    wheelInit(prop, 1, setup->unk24[2]);
    wheelInit(prop, 2, setup->unk24[2]);
    wheelInit(prop, 3, setup->unk24[1]);

    v->seat[0].kind = 0;
    v->seat[0].rider = 0;
    v->seat[0].point = 9;
    v->seat[0].gun = -1;
    v->seat[0].anim[0] = 139;
    v->seat[0].anim[1] = 140;
    v->seat[0].idle = 145;
    v->seat[0].unk14 = 143;
    v->seat[0].unk18 = 129;
    v->seat[0].unk1C = 130;
    v->seat[1].kind = 1;
    v->seat[1].rider = 0;
    v->seat[1].point = 10;
    v->seat[1].anim[0] = 141;
    v->seat[1].anim[1] = 142;
    v->seat[1].idle = 144;
    v->seat[1].unk14 = 0;
    v->seat[1].unk18 = 127;
    v->seat[1].unk1C = 128;
    HALF_WIDTH(side, v->wheel[3].place.x - v->wheel[0].place.x)
    HALF_WIDTH(end, v->wheel[0].place.z - v->wheel[1].place.z)
    v->numGuns = 0;
    v->numSeats = 2;
    v->seat[1].gun = -1;
    v->unk4F4 = 6;
    v->springPoint = 0;

    v->spring[0].x = 0.0f;
    v->spring[0].y = 0.0f;
    v->spring[0].z = end;
    v->spring[1].x = -side;
    v->spring[1].y = 0.0f;
    v->spring[1].z = 0.0f;
    v->spring[2].x = 0.0f;
    v->spring[2].y = 0.0f;
    v->spring[2].z = -end;
    v->spring[3].x = side;
    v->spring[3].y = 0.0f;
    v->spring[3].z = 0.0f;
    sub_111AE0(&v->wheel[1].smoke, &unk_74C518, 64, 0, 0);
    sub_111AE0(&v->wheel[2].smoke, &unk_74C518, 64, 0, 0);
}

void sub_1806B0(void)
{
    dword_74C508 = memAlloc(4 * sizeof(Vehicle), 1);
    dword_74C50C = memAlloc(4 * sizeof(Vehicle *), 1);
    dword_74C510 = memAlloc(368, 1);
    dword_74C514 = memAlloc(368, 1);
    sub_17F2F0();
}

/* remember the place of a vehicle */
static void sub_17F5E0(int i, Prop *obj)
{
    Vehicle *v = (Vehicle *)obj->data;
    float *matrix = (float *)bodyGet(obj->body);
    VehiclePlace *place = &((VehiclePlace *)dword_74C510)[i];
    Vec3 *pos = (Vec3 *)sub_1679D0(obj->body);

    place->pos.x = pos->x;
    place->pos.y = pos->y;
    place->pos.z = pos->z;
    sub_1528A0(matrix, &place->angle.x, &place->angle.y, &place->angle.z);
    place->setup = obj->setup;
    place->health = obj->health;
    place->unk20 = S32(v, 0x558);
}

/* put a vehicle down at a place, without one where its record in the level says */
void sub_17F420(Prop *prop, Vec3 *pos, Vec3 *angle)
{
    Vehicle *v = (Vehicle *)prop->data;
    Setup64 *setup = (Setup64 *)prop->setup;
    float matrix[16];
    Vec3 box[2];

    if (!angle)
        angle = &setup->rot;
    if (pos) {
        sub_167CA0(prop->body, &pos->x);
    } else {
        Vec3 centre;

        prop->pos.x = setup->pos.x;
        prop->pos.y = setup->pos.y;
        prop->pos.z = setup->pos.z;
        centre.x = prop->centre.x + prop->pos.x;
        centre.y = prop->centre.y + prop->pos.y;
        centre.z = prop->centre.z + prop->pos.z;
        sub_167CA0(prop->body, &centre.x);
    }
    matFromEuler(matrix, angle->x, angle->y, angle->z);
    sub_165D80(prop->body, matrix, 0);
    sub_165A40(prop->body);
    sub_165B90(prop->body);
    v->ground = sub_C3E60(&prop->pos, 1.0f, 1.0f, &prop->unk21C, 0, 0);
    {
        float x = prop->centre.x + prop->pos.x;
        float y = prop->centre.y + prop->pos.y;
        float z = prop->centre.z + prop->pos.z;

        box[1].x = prop->unk1C0.x + x;
        box[1].y = prop->unk1C0.y + y;
        box[1].z = prop->unk1C0.z + z;
        box[0].x = x - prop->unk1C0.x;
        box[0].y = y - prop->unk1C0.y;
        box[0].z = z - prop->unk1C0.z;
    }
    prop->numRooms = bgFindRooms(0, box, prop->rooms, 10);
    if (prop->numRooms)
        prop->roomNum = prop->rooms[0];
    sub_A1DC0(prop);
    sub_173790(prop);
}

static __inline int placeFind(Prop *obj)
{
    int i;

    for (i = 0; i < dword_74C66C; i++)
        if (((VehiclePlace *)dword_74C510)[i].setup == obj->setup)
            return i;
    return dword_74C66C++;
}

void sub_17F660(Prop *obj)
{
    sub_17F5E0(placeFind(obj), obj);
}

/* back to where it was at the last checkpoint */
static void sub_17F6A0(Prop *prop)
{
    int i;

    for (i = 0; i < dword_74C66C; i++) {
        VehiclePlace *place = &((VehiclePlace *)dword_74C510)[i];

        if (place->setup == prop->setup) {
            Vehicle *v = (Vehicle *)prop->data;

            sub_17F420(prop, &place->pos, &place->angle);
            prop->health = place->health;
            S32(v, 0x558) = place->unk20;
            return;
        }
    }
}

/* remember the places of all vehicles */
void sub_17F700(void)
{
    PlacedProp *placed;
    int n;

    for (placed = dword_7A20C0; placed; placed = placed->next) {
        Prop *obj = placed->prop;
        if (obj)
            sub_17F5E0(placeFind(obj), obj);
    }
    n = dword_74C66C;
    memcpy(dword_74C514, dword_74C510, 360);
    dword_74C59C = n;
}

void sub_17F780(void)
{
    int n = dword_74C59C;
    memcpy(dword_74C510, dword_74C514, 360);
    dword_74C66C = n;
}

/* point of a part of a model: the part in the high half, its number in the low one */

/* each spring carries a quarter of it */
static void sub_17F7B0(Prop *prop)
{
    Vehicle *v = (Vehicle *)prop->data;
    float quarter = bodyMass(prop->body) * 0.25f;
    int i;

    for (i = 0; i < 4; i++) {
        int kind = 1 - (i & 1);

        v->spring[i].stiff = (float)sqrt(quarter * v->def->spring[kind].stiff);
        v->spring[i].damping = v->def->spring[kind].damping * (quarter * 0.5f);
    }
}

/* load what a kind of vehicle needs: its sounds, and for one of them three models */
void sub_180700(int set)
{
    VehicleDef *def = &unk_4E84A8[set];

    sub_45590(def->startSound);
    sub_45590(def->sounds[0]);
    sub_45590(def->sounds[1]);
    sub_45590(def->sounds[2]);
    sub_45590(def->sounds[3]);
    sub_45590(def->skidSound);
    sub_45590(def->unkCC);
    if (set == 2) {
        sub_A5E40(1357);
        sub_A5E40(1358);
        sub_A5E40(1359);
    }
}

/* the same for a vehicle of a level, with its guns */
void sub_1807A0(Setup64 *setup)
{
    sub_A5E40(setup->model);
    sub_180700(setup->unk24[0]);
    if (setup->unk24[3] >= 0)
        sub_B3B20(&unk_4E8300[setup->unk24[3]]);
    if (setup->unk24[4] >= 0)
        sub_B3B20(&unk_4E8300[setup->unk24[4]]);
}

/* a vehicle goes away: its guns too, and the riders get out */
void sub_180800(Prop *prop)
{
    Vehicle *v = (Vehicle *)prop->data;
    int i;

    if (v->sound >= 0) {
        sub_45460(v->sound);
        v->sound = -1;
    }
    for (i = 0; i < v->numGuns; i++) {
        if (v->gun[i].target && v->gun[i].target->prop && !(v->gun[i].target->prop->flags & 0x80000000))
            propFree(v->gun[i].target->prop);
        v->gun[i].target = 0;
    }
    for (i = 0; i < v->numSeats; i++) {
        Prop *rider = resolve(&v->seat[i].rider);

        if (rider)
            sub_17C740(prop, rider, 0, 1);
    }
    dword_74C50C[dword_74C670++] = v;
    dword_7A20C4--;
    if (v->prev)
        v->prev->next = v->next;
    else
        dword_7A20C0 = (PlacedProp *)v->next;
    if (v->next)
        v->next->prev = v->prev;
    memset(v, 0, sizeof(*v));
}

/* where the riders sit: the animation of getting in ends there */
static void sub_180AB0(Prop *prop)
{
    Vehicle *v = (Vehicle *)prop->data;
    int i;

    for (i = 0; i < v->numSeats; i++) {
        if (v->seat[i].anim[0]) {
            Vec3 *point = partPoint(prop->obj->model, v->seat[i].point);
            float matrix[16];
            Vec3 move;

            sub_153440(matrix, point->x > 0.0f ? -90.0f : 90.0f);
            sub_59A40(prop, v->seat[i].anim[0], &move);
            matRotateVec(matrix, &move);
            v->seat[i].pos.x = point->x - move.x;
            v->seat[i].pos.y = point->y - move.y;
            v->seat[i].pos.z = point->z - move.z;
        }
    }
}

/* a gun of a vehicle: made as a prop of its own at its point */
static void sub_180920(Prop *prop, int kind, int i)
{
    float *matrix = (float *)bodyGet(prop->body);
    Vehicle *v = (Vehicle *)prop->data;
    VehicleGun *gun = &v->gun[i];
    UnitSetup *setup = &unk_4E8300[kind];
    float pitch, yaw, roll;
    Vec3 pos;
    Prop *made;

    pos.x = partPoint(prop->obj->model, gun->point)->x;
    pos.y = partPoint(prop->obj->model, gun->point)->y;
    pos.z = partPoint(prop->obj->model, gun->point)->z;
    matRotateVec(matrix, &pos);
    pos.x = prop->pos.x + pos.x;
    pos.y = prop->pos.y + pos.y;
    pos.z = prop->pos.z + pos.z;
    sub_1528A0(matrix, &pitch, &yaw, &roll);
    made = sub_B3B80(setup, &pos, yaw);
    gun->target = made->unit;
    gun->part = -1;
    v->seat[gun->seat].gun = i;
    gun->target->state = 8;
    gun->target->unk58 = setup->unk48 * 0.5f;
    gun->target->unk5C = setup->unk48;
    made->flags &= ~0x60;
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))

static __inline Shape *partShapes(ObjModel *model, int part)
{
    return ((RoomMesh *)model + (part - model->numParts))->shapes;
}

/* the two boxes of the body from three points of the model: two corners below and above, and the edge of the cabin */
static __forceinline void shapesSet(Shape *shape, Vec3 *a, Vec3 *b, Vec3 *c)
{
    float low;

    shape[0].size.x = absFloat(b->x - a->x) * 0.5f;
    shape[0].size.y = absFloat(b->y - a->y) * 0.5f;
    shape[0].size.z = absFloat(b->z - c->z) * 0.5f;
    low = MIN(a->x, b->x);
    shape[0].pos.x = shape[0].size.x + low;
    low = MIN(a->y, b->y);
    shape[0].pos.y = shape[0].size.y + low;
    low = MIN(c->z, b->z);
    shape[0].pos.z = shape[0].size.z + low;
    shape[1].size.x = absFloat(b->x - a->x) * 0.5f;
    shape[1].size.y = absFloat(c->y - a->y) * 0.5f;
    shape[1].size.z = absFloat(c->z - a->z) * 0.5f;
    low = MIN(a->x, b->x);
    shape[1].pos.x = shape[1].size.x + low;
    low = MIN(a->y, c->y);
    shape[1].pos.y = shape[1].size.y + low;
    low = MIN(a->z, c->z);
    shape[1].pos.z = shape[1].size.z + low;
}

/* a car with a place for a gun */
void sub_180BA0(Prop *prop, Setup64 *setup)
{
    Vehicle *v = (Vehicle *)prop->data;
    Vec3 *a, *b, *c;
    Shape *shape;
    float side, end, dx, dy, dz;

    b = partPoint(prop->obj->model, 1);
    c = partPoint(prop->obj->model, 15);
    a = partPoint(prop->obj->model, 0);
    shape = partShapes(prop->obj->model, 0);
    shapesSet(shape, a, b, c);

    v->wheel[0].point = partPoint(prop->obj->model, 6);
    v->wheel[1].point = partPoint(prop->obj->model, 8);
    v->wheel[2].point = partPoint(prop->obj->model, 10);
    v->wheel[3].point = partPoint(prop->obj->model, 12);
    v->wheel[0].place.x = v->wheel[0].point->x;
    v->wheel[0].place.y = v->wheel[0].point->y;
    v->wheel[0].place.z = v->wheel[0].point->z;
    v->wheel[1].place.x = v->wheel[1].point->x;
    v->wheel[1].place.y = v->wheel[1].point->y;
    v->wheel[1].place.z = v->wheel[1].point->z;
    v->wheel[2].place.x = v->wheel[2].point->x;
    v->wheel[2].place.y = v->wheel[2].point->y;
    v->wheel[2].place.z = v->wheel[2].point->z;
    v->wheel[3].place.x = v->wheel[3].point->x;
    v->wheel[3].place.y = v->wheel[3].point->y;
    v->wheel[3].place.z = v->wheel[3].point->z;
    dx = partPoint(prop->obj->model, 7)->x - v->wheel[0].point->x;
    dy = partPoint(prop->obj->model, 7)->y - v->wheel[0].point->y;
    dz = partPoint(prop->obj->model, 7)->z - v->wheel[0].point->z;
    v->wheel[0].radius = LENGTH(dx, dy, dz);
    dx = partPoint(prop->obj->model, 9)->x - v->wheel[1].point->x;
    dy = partPoint(prop->obj->model, 9)->y - v->wheel[1].point->y;
    dz = partPoint(prop->obj->model, 9)->z - v->wheel[1].point->z;
    v->wheel[1].radius = LENGTH(dx, dy, dz);
    dx = partPoint(prop->obj->model, 11)->x - v->wheel[2].point->x;
    dy = partPoint(prop->obj->model, 11)->y - v->wheel[2].point->y;
    dz = partPoint(prop->obj->model, 11)->z - v->wheel[2].point->z;
    v->wheel[2].radius = LENGTH(dx, dy, dz);
    dx = partPoint(prop->obj->model, 13)->x - v->wheel[3].point->x;
    dy = partPoint(prop->obj->model, 13)->y - v->wheel[3].point->y;
    dz = partPoint(prop->obj->model, 13)->z - v->wheel[3].point->z;
    v->wheel[3].radius = LENGTH(dx, dy, dz);
    v->wheel[0].part = 4;
    v->wheel[1].part = 5;
    v->wheel[2].part = 6;
    v->wheel[3].part = 7;
    v->wheel[0].flags |= 3;
    v->wheel[1].flags |= 1;
    v->wheel[2].flags |= 1;
    v->wheel[3].flags |= 3;

    v->seat[0].kind = 0;
    v->seat[0].rider = 0;
    v->seat[0].point = 17;
    v->seat[0].gun = -1;
    v->seat[0].anim[0] = 121;
    v->seat[0].anim[1] = 122;
    v->seat[0].idle = 120;
    v->seat[0].unk14 = 126;
    v->seat[0].unk18 = 129;
    v->seat[0].unk1C = 130;
    v->seat[1].kind = 1;
    v->seat[1].rider = 0;
    v->seat[1].point = 16;
    v->seat[1].gun = -1;
    v->seat[1].anim[0] = 124;
    v->seat[1].anim[1] = 125;
    v->seat[1].idle = 123;
    v->seat[1].unk14 = 0;
    v->seat[1].unk18 = 127;
    v->seat[1].unk1C = 128;

    if (setup->unk24[3] >= 0) {
        v->numGuns = 1;
        v->numSeats = 3;
        v->seat[2].rider = 0;
        v->seat[2].point = 5;
        v->seat[2].gun = -1;
        v->seat[2].anim[0] = 0;
        v->seat[2].anim[1] = 0;
        v->seat[2].unk14 = 0;
        v->seat[2].unk18 = 0;
        v->seat[2].unk1C = 0;
        v->seat[2].pos.x = 0.0f;
        v->seat[2].pos.y = -0.4f;
        v->seat[2].pos.z = -4.0f;
        v->seat[2].kind = 4;
        v->seat[2].idle = 131;
        v->gun[0].seat = 2;
        v->gun[0].point = 2;
        v->gun[0].unk08 = 0.0f;
        v->gun[0].target = 0;
        sub_180920(prop, 0, 0);
        prop->obj->shownParts |= 1;
        v->gun[0].part = 3;
    } else {
        v->numSeats = 2;
    }

    v->unk4F4 = 2;
    side = absFloat(v->wheel[3].place.x - v->wheel[0].place.x) * 0.5f;
    end = absFloat(v->wheel[0].place.z - v->wheel[1].place.z) * 0.5f;
    v->springPoint = 14;
    v->spring[0].x = 0.0f;
    v->spring[0].y = 0.0f;
    v->spring[0].z = end;
    v->spring[1].x = -side;
    v->spring[1].y = 0.0f;
    v->spring[1].z = 0.0f;
    v->spring[2].x = 0.0f;
    v->spring[2].y = 0.0f;
    v->spring[2].z = -end;
    v->spring[3].x = side;
    v->spring[3].y = 0.0f;
    v->spring[3].z = 0.0f;
    sub_111AE0(&v->wheel[1].smoke, &unk_74C518, 64, 0, 0);
    sub_111AE0(&v->wheel[2].smoke, &unk_74C518, 64, 0, 0);
    wheelInit(prop, 0, setup->unk24[1]);
    wheelInit(prop, 1, setup->unk24[2]);
    wheelInit(prop, 2, setup->unk24[2]);
    wheelInit(prop, 3, setup->unk24[1]);
}

/* the same car without a gun */
void sub_1814D0(Prop *prop, Setup64 *setup)
{
    Vehicle *v = (Vehicle *)prop->data;
    Vec3 *a, *b, *c;
    Shape *shape;
    float side, end, dx, dy, dz;

    b = partPoint(prop->obj->model, 1);
    c = partPoint(prop->obj->model, 17);
    a = partPoint(prop->obj->model, 0);
    shape = partShapes(prop->obj->model, 0);
    shapesSet(shape, a, b, c);

    v->wheel[0].point = partPoint(prop->obj->model, 8);
    v->wheel[1].point = partPoint(prop->obj->model, 10);
    v->wheel[2].point = partPoint(prop->obj->model, 12);
    v->wheel[3].point = partPoint(prop->obj->model, 14);
    v->wheel[0].place.x = v->wheel[0].point->x;
    v->wheel[0].place.y = v->wheel[0].point->y;
    v->wheel[0].place.z = v->wheel[0].point->z;
    v->wheel[1].place.x = v->wheel[1].point->x;
    v->wheel[1].place.y = v->wheel[1].point->y;
    v->wheel[1].place.z = v->wheel[1].point->z;
    v->wheel[2].place.x = v->wheel[2].point->x;
    v->wheel[2].place.y = v->wheel[2].point->y;
    v->wheel[2].place.z = v->wheel[2].point->z;
    v->wheel[3].place.x = v->wheel[3].point->x;
    v->wheel[3].place.y = v->wheel[3].point->y;
    v->wheel[3].place.z = v->wheel[3].point->z;
    dx = partPoint(prop->obj->model, 9)->x - v->wheel[0].point->x;
    dy = partPoint(prop->obj->model, 9)->y - v->wheel[0].point->y;
    dz = partPoint(prop->obj->model, 9)->z - v->wheel[0].point->z;
    v->wheel[0].radius = LENGTH(dx, dy, dz);
    dx = partPoint(prop->obj->model, 11)->x - v->wheel[1].point->x;
    dy = partPoint(prop->obj->model, 11)->y - v->wheel[1].point->y;
    dz = partPoint(prop->obj->model, 11)->z - v->wheel[1].point->z;
    v->wheel[1].radius = LENGTH(dx, dy, dz);
    dx = partPoint(prop->obj->model, 13)->x - v->wheel[2].point->x;
    dy = partPoint(prop->obj->model, 13)->y - v->wheel[2].point->y;
    dz = partPoint(prop->obj->model, 13)->z - v->wheel[2].point->z;
    v->wheel[2].radius = LENGTH(dx, dy, dz);
    dx = partPoint(prop->obj->model, 15)->x - v->wheel[3].point->x;
    dy = partPoint(prop->obj->model, 15)->y - v->wheel[3].point->y;
    dz = partPoint(prop->obj->model, 15)->z - v->wheel[3].point->z;
    v->wheel[3].radius = LENGTH(dx, dy, dz);
    v->wheel[0].part = 3;
    v->wheel[1].part = 4;
    v->wheel[2].part = 5;
    v->wheel[3].part = 6;
    v->wheel[0].flags |= 3;
    v->wheel[1].flags |= 1;
    v->wheel[2].flags |= 1;
    v->wheel[3].flags |= 3;

    v->seat[0].kind = 0;
    v->seat[0].rider = 0;
    v->seat[0].point = 3;
    v->numSeats = 2;
    v->seat[1].kind = 1;
    v->seat[0].gun = -1;
    v->seat[1].gun = -1;
    v->seat[0].anim[0] = 121;
    v->seat[0].anim[1] = 122;
    v->seat[0].idle = 120;
    v->seat[0].unk14 = 126;
    v->seat[0].unk18 = 129;
    v->seat[0].unk1C = 130;
    v->seat[1].rider = 0;
    v->seat[1].point = 7;
    v->seat[1].anim[0] = 124;
    v->seat[1].anim[1] = 125;
    v->seat[1].idle = 123;
    v->seat[1].unk14 = 0;
    v->seat[1].unk18 = 127;
    v->seat[1].unk1C = 128;
    ((Vehicle *)prop->data)->parts[0] = 1;
    v->numGuns = 0;
    v->gun[0].seat = -1;
    v->gun[0].unk08 = 0.0f;

    v->unk4F4 = 2;
    side = absFloat(v->wheel[3].place.x - v->wheel[0].place.x) * 0.5f;
    end = absFloat(v->wheel[0].place.z - v->wheel[1].place.z) * 0.5f;
    v->springPoint = 16;
    v->spring[0].x = 0.0f;
    v->spring[0].y = 0.0f;
    v->spring[0].z = end;
    v->spring[1].x = -side;
    v->spring[1].y = 0.0f;
    v->spring[1].z = 0.0f;
    v->spring[2].x = 0.0f;
    v->spring[2].y = 0.0f;
    v->spring[2].z = -end;
    v->spring[3].x = side;
    v->spring[3].y = 0.0f;
    v->spring[3].z = 0.0f;
    sub_111AE0(&v->wheel[1].smoke, &unk_74C518, 64, 0, 0);
    sub_111AE0(&v->wheel[2].smoke, &unk_74C518, 64, 0, 0);
    wheelInit(prop, 0, setup->unk24[1]);
    wheelInit(prop, 1, setup->unk24[2]);
    wheelInit(prop, 2, setup->unk24[2]);
    wheelInit(prop, 3, setup->unk24[1]);
}

/* the one with eight wheels and up to two guns, which stay where they are
   NONMATCHING: 43 instructions, one cause: the order of the squares in the radii. All eight add them grouped as the original does; the third and the sixth load x before z.
   The original's source probably had one form for all of them, in an order the compiler chooses by the number of local variables (those of RADIUS and HALF_WIDTH count); that number is not known, so the
   last two state their order (RADIUS_ORDER; it goes when the natural source is found): with RADIUS they are grouped otherwise and differ in the last bit at the 24 bits the game sets (0x23930). Differential test: INCOMPLETE with seeds 1, 77
   and 5303, no run got through; on 1,000 made-up valid records at 24 bits the same, all of the code run */
void sub_181D40(Prop *prop, Setup64 *setup)
{
    Vehicle *v = (Vehicle *)prop->data;
    float side, end;
    int i;

    v->wheel[0].part = 2;
    v->wheel[1].part = 3;
    v->wheel[2].part = 4;
    v->wheel[3].part = 5;
    v->wheel[4].part = 6;
    v->wheel[5].part = 7;
    v->wheel[6].part = 8;
    v->wheel[7].part = 9;
    v->wheel[0].point = partPoint(prop->obj->model, 15);
    v->wheel[1].point = partPoint(prop->obj->model, 14);
    v->wheel[2].point = partPoint(prop->obj->model, 13);
    v->wheel[3].point = partPoint(prop->obj->model, 12);
    v->wheel[4].point = partPoint(prop->obj->model, 8);
    v->wheel[5].point = partPoint(prop->obj->model, 9);
    v->wheel[6].point = partPoint(prop->obj->model, 10);
    v->wheel[7].point = partPoint(prop->obj->model, 11);
    RADIUS(v->wheel[0].radius, v->wheel[0].point, partPoint(prop->obj->model, 0))
    RADIUS(v->wheel[1].radius, v->wheel[1].point, partPoint(prop->obj->model, 1))
    RADIUS(v->wheel[2].radius, v->wheel[2].point, partPoint(prop->obj->model, 2))
    RADIUS(v->wheel[3].radius, v->wheel[3].point, partPoint(prop->obj->model, 3))
    RADIUS(v->wheel[4].radius, v->wheel[4].point, partPoint(prop->obj->model, 7))
    RADIUS(v->wheel[5].radius, v->wheel[5].point, partPoint(prop->obj->model, 6))
    RADIUS_ORDER(v->wheel[6].radius, v->wheel[6].point, partPoint(prop->obj->model, 5), y, x, z)
    RADIUS_ORDER(v->wheel[7].radius, v->wheel[7].point, partPoint(prop->obj->model, 4), x, y, z)
    for (i = 0; i < 8; i++) {
        v->wheel[i].place.x = v->wheel[i].point->x;
        v->wheel[i].place.y = v->wheel[i].point->y;
        v->wheel[i].place.z = v->wheel[i].point->z;
        wheelInit(prop, i, setup->unk24[1]);
        v->wheel[i].flags |= 1;
    }

    v->numSeats = 2;
    v->seat[0].kind = 0;
    v->seat[0].rider = 0;
    v->seat[0].point = 17;
    v->seat[0].gun = -1;
    v->seat[0].anim[0] = 0;
    v->seat[0].anim[1] = 0;
    v->seat[0].idle = 0;
    v->seat[0].unk14 = 0;
    v->seat[0].unk18 = 0;
    v->seat[0].unk1C = 0;
    v->seat[0].pos.x = 5.0f;
    v->seat[0].pos.y = -1.1f;
    v->seat[0].pos.z = -2.8f;
    v->seat[1].kind = 3;
    v->seat[1].rider = 0;
    v->seat[1].point = 18;
    v->seat[1].gun = -1;
    v->seat[1].anim[0] = 0;
    v->seat[1].anim[1] = 0;
    v->seat[1].idle = 0;
    v->seat[1].unk14 = 0;
    v->seat[1].unk18 = 0;
    v->seat[1].unk1C = 0;
    v->seat[1].pos.x = 5.0f;
    v->seat[1].pos.y = -1.1f;
    v->seat[1].pos.z = -8.2f;
    v->numGuns = 0;
    if (setup->unk24[3] >= 0) {
        v->numGuns = 1;
        v->gun[0].seat = 0;
        v->gun[0].unk08 = 100.0f;
        v->gun[0].target = 0;
        v->gun[0].point = 19;
        sub_180920(prop, setup->unk24[3], 0);
    }
    if (setup->unk24[4] >= 0) {
        v->numGuns++;
        v->gun[1].seat = 1;
        v->gun[1].unk08 = 10.0f;
        v->gun[1].target = 0;
        v->gun[1].point = 19;
        sub_180920(prop, setup->unk24[4], 1);
    }

    v->unk4F4 = 1;
    HALF_WIDTH(side, v->wheel[7].place.x - v->wheel[0].place.x)
    HALF_WIDTH(end, v->wheel[0].place.z - v->wheel[3].place.z)
    v->springPoint = 0;
    v->spring[0].x = 0.0f;
    v->spring[0].y = 0.0f;
    v->spring[0].z = end;
    v->spring[1].x = -side;
    v->spring[1].y = 0.0f;
    v->spring[1].z = 0.0f;
    v->spring[2].x = 0.0f;
    v->spring[2].y = 0.0f;
    v->spring[2].z = -end;
    v->spring[3].x = side;
    v->spring[3].y = 0.0f;
    v->spring[3].z = 0.0f;
}

void sub_1829D0(void)
{
    propSetHandler(0x400000, 2, sub_173790);
    propSetHandler(0x400000, 3, sub_17E680);
    propSetHandler(0x400000, 4, sub_17C2E0);
    propSetHandler(0x400000, 1, sub_180800);
}

/* make a vehicle of a level */
void sub_182A20(Prop *prop, Setup64 *setup)
{
    Vehicle *v;
    VehicleDef *def;
    int body, flags;

    prop->setup = (PropSetup *)setup;
    v = dword_74C50C[--dword_74C670];
    dword_7A20C4++;
    v->next = (Vehicle *)dword_7A20C0;
    dword_7A20C0 = (PlacedProp *)v;
    v->prev = 0;
    if (v->next)
        v->next->prev = v;
    prop->data = v;
    body = sub_16C170(prop, 1);
    bodyGet(body);
    v = (Vehicle *)prop->data;
    def = &unk_4E84A8[setup->unk24[0]];
    prop->flags |= 0x70;
    prop->health = prop->maxHealth = *(float *)&setup->unk24[6];
    flags = 0x302904;
    if (def->unkA4 != -1)
        flags = 0x30A904;
    sub_172760(body, prop, def->unkA0, def->unkA4, flags);
    sub_16B790(body, 1, -15);
    v->body = body;
    v->prop = prop;
    sub_165D50(body, (BodyCallback)sub_17BDC0, sub_17BC90);
    v->state = 0;
    v->unk5C = 0;
    v->def = def;
    v->lastVelocity.x = 0.0f;
    v->lastVelocity.y = 0.0f;
    v->lastVelocity.z = 0.0f;
    v->steer = 0.0f;
    v->brake = 0.0f;
    v->throttle = 0.0f;
    v->unk528 = 0.0f;
    v->flags = def->unkA8;
    v->soundVolume = 0.0f;
    v->sound = -1;
    memset(&v->entered, 0, 44);
    memset(v->spring, 0, sizeof(v->spring));
    def->made(prop, setup);
    sub_180AB0(prop);
    sub_17F7B0(prop);
    sub_165A40(body);
    sub_165B90(body);
    v->ground = sub_C3E60(&prop->pos, 1.0f, 1.0f, &prop->unk21C, 0, 0);
    v->path.walk.node = sub_9BCF0(&prop->pos, 0.0f);
    v->gear = 0;
    v->steering = sub_177960;
    v->update = sub_177AE0;
    v->gearText = sub_177C20;
    sub_9E720(prop, sub_17BB10);
    sub_A5CE0(prop, 7, sub_17CAE0);
    sub_A5CE0(prop, 2, 0);
    sub_A5CE0(prop, 1, sub_174120);
    sub_172C10(prop, 2, (int)debugNull);
    sub_172C10(prop, 6, (int)sub_176360);
    sub_172C10(prop, 9, (int)sub_176150);
    sub_172C10(prop, 8, (int)sub_176150);
    sub_172C10(prop, 3, (int)sub_1764F0);
    sub_172C10(prop, 4, (int)sub_176510);
    if (prop->setup)
        sub_17F6A0(prop);
}
