/* small state around the capture-the-flag and king-of-the-hill objects */
#include "net.h"
#include "model.h"
#include "rooms.h"
#include "editor.h"
#include "actors.h"
#include "level.h"
#include "sections.h"
#include "game.h"
#include "sound.h"
#include "propparts.h"
#include "weapons.h"
#include "preview.h"



void  sub_33D6F0(Prop *prop);

extern float dword_765E40;
extern int   dword_765E48;

void sub_33ACB0(void);
void sub_33AA80(LevelSetup *);

/* 0x88 of the data of these props is the handle of a linked one; the kind is not known */
static Prop *entityFromHandle(unsigned int *handle)
{
    if (*handle) {
        Prop *entity = &g_props[*handle >> 22];
        if (entity->id == *handle)
            return entity;
        *handle = 0;
    }
    return 0;
}

static __forceinline RoomMesh *modelGetPart(ObjModel *model, int i)
{
    return (RoomMesh *)model + (i - model->numParts);
}

/* which parts a door and the one linked with it show: by the key it needs, and locked or not */
void sub_33FEC0(Prop *prop, Prop *second)
{
    ObjModel *model = prop->obj->model;
    Door *door = prop->door;
    ObjModel *model2 = second->obj->model;
    int shown = 0, shown2 = 0;
    PartChoice *own = 0, *other;
    int i;

    for (i = 0; i < 10; i++) {
        PartChoice *choice = &dword_52EE98[i];

        if (prop->modelNum == choice->model) {
            own = choice;
            break;
        }
    }
    other = &dword_52EE98[own->other];
    if (own->part != -1)
        shown = modelGetPart(model, own->part)->parts;
    if (other->part != -1)
        shown2 = modelGetPart(model2, other->part)->parts;
    if (door->item > 0 && byte_7DE455 == 10) {
        switch (sub_DB2C0((Callback *)&dword_4DDAE8[door->item])) {
#define KEY(n) \
            for (i = 0; i < own->unk20; i++) \
                shown |= modelGetPart(model, own->follow[i * 4 + n])->parts; \
            for (i = 0; i < other->unk20; i++) \
                shown2 |= modelGetPart(model2, other->follow[i * 4 + n])->parts; \
            break;
        case 2279: case 2280: case 2281: case 2282: case 2283: case 2284:
            KEY(1)
        case 2285: case 2286: case 2287: case 2288: case 2289: case 2290:
            KEY(2)
        case 2291: case 2292: case 2293: case 2294: case 2295: case 2296:
            KEY(3)
        case 2297: case 2298: case 2299: case 2300: case 2301: case 2302:
            KEY(0)
#undef KEY
        }
    }
    if (door->flags & 2) {
        if (!shown || own->part != -1)
            shown |= modelGetPart(model, own->unk0C)->parts;
        if (!shown2 || other->part != -1)
            shown2 |= modelGetPart(model2, other->unk0C)->parts;
    } else {
        shown |= modelGetPart(model, own->part2)->parts;
        shown2 |= modelGetPart(model2, other->part2)->parts;
    }
    prop->obj->shownParts = shown;
    second->obj->shownParts = shown2;
}

void sub_3401F0(Prop *entity)
{
    void *data = entity->data;
    Prop *linked;

    entity->flags018 |= 2;
    entity->flags |= 8;
    if (FIELD(unsigned int, data, 0x88)) {
        linked = entityFromHandle(&FIELD(unsigned int, data, 0x88));
        if (linked) {
            sub_33FEC0(entity, linked);
            linked->flags018 |= 2;
            linked->flags |= 8;
        }
    }
}

/* a new prop: in the map maker it shows the parts that go with its model, and the other one with it */
void sub_340260(Prop *prop)
{
    if (dword_79094C == 102) {
        int shown = 0, shown2 = 0;
        Prop *second = FIELD(Prop *, dword_7844A8, 0x4150);
        ObjInst *obj = prop->obj;
        ObjModel *model = obj->model;
        ObjModel *model2 = second->obj->model;
        PartChoice *own = 0, *other;
        int i;

        for (i = 0; i < 10; i++) {
            PartChoice *choice = &dword_52EE98[i];

            if (prop->modelNum == choice->model) {
                own = choice;
                break;
            }
        }
        other = &dword_52EE98[own->other];
        if (own->part != -1)
            shown = modelGetPart(model, own->part)->parts;
        if (other->part != -1)
            shown2 = modelGetPart(model2, other->part)->parts;
        shown2 |= modelGetPart(model2, other->part2)->parts;
        shown |= modelGetPart(model, own->part2)->parts;
        obj->shownParts = shown;
        second->obj->shownParts = shown2;
    } else {
        sub_A5CE0(prop, 3, sub_3401F0);
        sub_A5CE0(prop, 13, sub_33D6F0);
        sub_A5CE0(prop, 14, sub_33D6F0);
    }
}

extern int dword_524F64[][7][7], dword_784020;

/* which parts a mounted weapon shows by its kind, whole and broken; 104 bytes. Names are guesses */
typedef struct GunLook { int weapon, whole, broken; } GunLook;    /* parts of the model, -1 none */
typedef struct UnitLook {
    int   type;                 /* 0x00 Unit.type */
    GunLook look[8];            /* 0x04 by HeldGun.weapon */
    int   part;                 /* 0x64 shown while it is whole */
} UnitLook;
ASSERT_SIZE(UnitLook, 104);
extern UnitLook dword_52F190[4];

/* show the parts of a mounted weapon that go with its kind and its health */
static void sub_33DCA0(Prop *prop)
{
    Unit *unit = prop->unit;
    ObjModel *model = prop->obj->model;
    UnitLook *own = 0;
    GunLook *look;
    int i, on, off;

    for (i = 0; i < 4; i++) {
        UnitLook *entry = &dword_52F190[i];

        if (unit->type == entry->type) {
            own = entry;
            break;
        }
    }
    look = 0;
    for (i = 0; i < 8; i++) {
        GunLook *entry = &own->look[i];

        if (unit->gun->weapon == entry->weapon) {
            look = entry;
            break;
        }
    }
    if (prop->health > 0.0f) {
        on = look->whole;
        off = look->broken;
        prop->obj->shownParts |= modelGetPart(model, own->part)->parts;
    } else {
        on = look->broken;
        off = look->whole;
        prop->obj->shownParts &= ~modelGetPart(model, own->part)->parts;
    }
    if (on > -1 && off > -1) {
        prop->obj->shownParts |= modelGetPart(model, on)->parts;
        prop->obj->shownParts &= ~modelGetPart(model, off)->parts;
    }
}

/* the parts of a prop for the item that is chosen in the editor(?), otherwise as sub_33DCA0 */
void sub_340900(Prop *prop)
{
    if (dword_778D34 && dword_79094C == 102) {
        int part = -1;
        ObjModel *model = prop->obj->model;

        switch (dword_524F64[dword_778D34->item][dword_784020][1]) {
        case 24:
            part = 11;
            break;
        case 25:
            part = 10;
            break;
        }
        prop->obj->shownParts |= modelGetPart(model, part)->parts;
    } else {
        sub_33DCA0(prop);
    }
}

void sub_340970(Prop *prop)
{
    if (dword_778D34 && dword_79094C == 102) {
        int part = -1;
        ObjModel *model = prop->obj->model;

        switch (dword_524F64[dword_778D34->item][dword_784020][1]) {
        case 27:
            part = 7;
            break;
        case 28:
            part = 7;
            break;
        }
        prop->obj->shownParts |= modelGetPart(model, part)->parts;
    } else {
        sub_33DCA0(prop);
    }
}

void sub_340A60(void)
{
    LevelSetup *stage;

    switch (byte_7DE455) {
    case 3:
        stage = sub_6A850(dword_79094C);
        if (!dword_761404)
            sub_33ACB0();
        sub_15C560();
        sub_33AA80(stage);
        sub_33FD90(stage);
        sub_2338D0();
        break;
    case 10:
        sub_15C560();
        sub_33AA80(&dword_78CC00);
        break;
    default:
        sub_15C560();
        break;
    }
    dword_765E40 = 0.0f;
    dword_765E48 = -1;
}
