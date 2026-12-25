#include <string.h>
#include "editor.h"
#include "menu.h"
#include "game.h"
#include "system.h"
#include "menuadd.h"
#include "draw.h"
#include "text.h"
#include "texture.h"
#include "screen.h"
#include "storage.h"
#include "icons.h"
#include "maptiles.h"
#include "panels.h"
#include "uicalls.h"
#include "mapview.h"
#include "mapcalls.h"

int   sprintf(char *out, const char *format, ...);
int   sub_31E1F0(int target);
void  sub_31C570(Menu *menu);
void  sub_31C770(Menu *item);
void  sub_31C650(Menu *item);

#define BUTTONS() (menuGetFocused(dword_7BA260[dword_7BA9E0].root)->buttons)


static int sub_31BB60(int kind, Menu *menu);
void sub_31C480(Menu *menu);

int  sub_308AA0(int i);
void sub_308AC0(EditorObject *obj);
extern int   dword_52E060[];
static unsigned char byte_762F94;       /* object being edited */
extern MenuDef off_52E088[1];

static char *dword_762F90;                      /* the name of a deleted object */
static int dword_52E074 = -1;                /* object to be deleted */

void sub_323330(int);

int sub_31BA70(int i) { return dword_52E060[i]; }

unsigned char editorObjectCurrent(void) { return byte_762F94; }

void editorObjectSetCurrent(unsigned char i) { byte_762F94 = i; }

EditorObject *editorObjectGet(unsigned char i) { return &dword_7844A8->objects[i]; }

/* remember the object, to see later whether it was changed */
void sub_31BAC0(void)
{
    EditorObject *object = &dword_7844A8->objects[byte_762F94];
    Editor *editor = dword_7844A8;

    editor->flags |= 0x1000;
    editor->objectCopy = *object;
}

void sub_31BB00(void)
{
    dword_7844A8->flags &= ~0x1000;
    memset(&dword_7844A8->objectCopy, 0, sizeof(EditorObject));
}

int sub_31BB30(void)
{
    return memcmp(&dword_7844A8->objectCopy, &dword_7844A8->objects[byte_762F94], sizeof(EditorObject)) != 0;
}

/* adds an object; kind 5 is the player */
static int sub_31BB60(int kind, Menu *menu)
{
    int object = dword_7844A8->numObjects;
    int i, j, used;

    dword_7844A8->unk11488[99]++;
    memset(&dword_7844A8->objects[object], 0, sizeof(EditorObject));
    if (kind == 5)
        strcpy(dword_7844A8->objects[object].name, sub_3D7B0(2989));
    else
        sprintf(dword_7844A8->objects[object].name, sub_3D7B0(2988), dword_7844A8->unk11488[99]);
    dword_7844A8->objects[object].unk20 = 1;
    dword_7844A8->objects[object].kind = kind;
    dword_7844A8->objects[object].unk44 = kind != 5 ? 2 : 1;
    dword_7844A8->objects[object].unk4C = 2;
    dword_7844A8->objects[object].unk40 = -1;
    dword_7844A8->objects[object].numTargets = 0;
    dword_7844A8->objects[object].unk38 = 1;
    dword_7844A8->objects[object].unk3C = 0;
    dword_7844A8->objects[object].unk30 = 1;
    dword_7844A8->objects[object].unk48 = 0;
    if (kind == 5) {
        sub_308AC0(&dword_7844A8->objects[object]);
    } else {
        for (i = 0; i < 50; i++) {
            used = 0;
            for (j = 0; j < dword_7844A8->numObjects; j++)
                if (dword_7844A8->objects[j].type == i)
                    used = 1;
            if (!used && !sub_308AA0(i))
                break;
        }
        dword_7844A8->objects[object].type = i;
    }
    dword_7844A8->numObjects++;
    if (menu)
        sub_746D0(menu);
    dword_7844A8->flags |= 0x40;
    showHelp(17);
    return object;
}

int sub_31BD70(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numObjects; i++)
        if (dword_7844A8->objects[i].kind == 5 && dword_7844A8->objects[i].numTargets > 0)
            return 1;
    return 0;
}

int sub_31BDB0(void)
{
    int i;

    for (i = 0; i < dword_7844A8->numObjects; i++)
        if (dword_7844A8->objects[i].kind == 5)
            return 1;
    return 0;
}

static __inline int hasObjectOfKind(int kind)
{
    int i;

    for (i = 0; i < dword_7844A8->numObjects; i++)
        if (dword_7844A8->objects[i].kind == kind)
            return 1;
    return 0;
}

int sub_31BDF0(void)
{
    return !hasObjectOfKind(5);
}

Menu *sub_31BE40(void)
{
    dword_7844A8->flags |= 1;
    return sub_79860(dword_7842A8, off_52CD50[dword_7844A8->screen], -1);
}

/* a new object, if there is room for it in the map file */
void sub_31BE70(Menu *menu)
{
    int room = 0;

    if (sub_300670(88))
        room = 1;
    if (dword_7844A8->numObjects < 50 && room) {
        sub_31BB60(0, menu);
    } else if (!room) {
        sub_7A270(menu, sub_3D7B0(2486), 0);
    } else {
        sprintf(dword_7844A8->text, sub_3D7B0(2992), 50);
        sub_7A270(menu, dword_7844A8->text, 0);
    }
}

Menu *editorObjectEdit(Menu *item)
{
    byte_762F94 = item->item;
    sub_31BAC0();
    return sub_79B70(item->parent, off_52E088);
}

/* a line of the list: the weapon, the name and what the object does */
void sub_31BF60(Menu *menu, MenuItem *item, Rect *rect)
{
    char text[128];
    int object = item->id;
    int current;
    WeaponSet *set;
    unsigned int alpha;
    int weapon, variant, width, tall, colour2, colour3, texture, front, shadow;
    float x0, y0, x, y, y1, height;

    if (menu->item > dword_7844A8->numObjects)
        current = menu->item >> 16;
    else
        current = menu->item;
    set = sub_2C0290(sub_3129D0());
    weapon = set->slot[dword_7844A8->objects[object].unk28].weapon;
    variant = set->slot[dword_7844A8->objects[object].unk28].ammo;
    alpha = (unsigned int)(menu->alpha * 127.0f);
    alpha = (alpha & 0xFF) | 0x7F7F7F00;
    colour2 = sub_70D30(menu, 0);
    colour3 = sub_70D30(menu, 1);
    texture = sub_2BE690(weapon, variant) == -1 ? dword_7BA040[19] : texGetId(sub_2BE690(weapon, variant));
    y0 = (dword_7BA188 * 0.5f) + rect->y0;
    y1 = rect->y1 - dword_7BA188 * 0.75f;
    x0 = rect->x0;
    width = g_texTable->info[texture].width;
    tall = g_texTable->info[texture].height;
    height = y1 - y0;
    x = height + x0;
    sub_1ED50(texture);
    sub_1B7B0(x0, y0, x, y1, 0, 0, width << 4, tall << 4, alpha);
    sub_75F60(menu, item, &front, &shadow);
    textSetFont(4);
    x = dword_7BA038 * 2.0f + x;
    y = dword_7BA188 + rect->y0;
    if (textWidth(dword_7844A8->objects[object].name) > rect->x1 - x)
        textSetFont(5);
    sub_40B60(dword_7844A8->objects[object].name, text, rect->x1 - x);
    sub_41E30(x, y, text, front, shadow);
    text[0] = 0;
    switch (dword_7844A8->objects[object].kind) {
    case -1: strcat(text, sub_3D7B0(3081)); break;
    case 0:  strcat(text, sub_3D7B0(3082)); break;
    case 1:  strcat(text, sub_3D7B0(3083)); break;
    case 2:  strcat(text, sub_3D7B0(3072)); break;
    case 4:  strcat(text, sub_3D7B0(3073)); break;
    case 3:  strcat(text, sub_3D7B0(3074)); break;
    }
    textSetFont(17);
    sub_40A40(text, rect->x1 - x, 0, 1);
    sub_41E30(x, height * 0.5f + y0, text, colour2, colour3);
    textSetScale(1.0f, 1.0f, 1.0f);
    sub_74860(menu, 2);
    if (menu->item > -1 && sub_74760(menu) && dword_7844A8->objects[current].numTargets > 0) {
        sub_74990(menu, 2, sub_3D7B0(3075), 0, 0);
        if (BUTTONS() & 0x40) {
            Vec3 place;

            place.x = dword_7844A8->objects[current].target[0].pos.x + dword_7844A8->objects[current].target[0].tile->x;
            place.y = dword_7844A8->objects[current].target[0].pos.y + dword_7844A8->objects[current].target[0].tile->y;
            place.z = dword_7844A8->objects[current].target[0].tile->z;
            dword_7844A8->flags2 |= 0x40000000;
            sub_2FEA00(&place, (MenuItem *)menu, 3, 0);
        }
    }
}

/* 5 is the player */
EditorObject *editorObjectFindPlayer(void)
{
    EditorObject *result = 0;
    int i;

    for (i = 0; i < dword_7844A8->numObjects; i++) {
        if (dword_7844A8->objects[i].kind == 5) {
            result = &dword_7844A8->objects[i];
            break;
        }
    }
    return result;
}

int sub_31D360(void)
{
    int result = 0;
    int i;

    for (i = 0; i < dword_7844A8->numObjects; i++) {
        if (dword_7844A8->objects[i].numTargets > 0) {
            result = 1;
            break;
        }
    }
    return result;
}

void sub_31D3A0(Menu *menu)
{
    int object = sub_31BB60(5, 0);

    menu->item = object << 16;
    dword_7844A8->screen = 3;
    sub_31C480(menu);
}

int sub_31D3E0(int i)
{
    EditorObject *obj = &dword_7844A8->objects[i];

    if (obj->kind == 5)
        return 9;
    return obj->unk28 + 56;
}

int sub_31D2C0(EditorObject *obj) { return obj->kind == 5; }

int sub_31D2D0(EditorObject *obj)
{
    switch (obj->kind) {
    case 1:
    case 3:
    case 5:
        return 1;
    }
    return 0;
}

int sub_31D2F0(int kind)
{
    if (byte_7DE455 != 7)
        return kind != 5;
    return kind == 5;
}

/* go to an object: the view moves to the tile of the chosen place */
void sub_31C480(Menu *menu)
{
    if (menu->item > -1) {
        int object = menu->item >> 16;

        if (dword_7844A8->objects[object].numTargets == 0) {
            dword_7844A8->curObject = object;
            dword_7844A8->curSlot = menu->item;
        } else {
            int target = menu->item - (object << 16);
            MapTile *tile = dword_7844A8->objects[object].target[target].tile;

            dword_783DD8 = tile->shape[tile->rot]->width * 0.5f + tile->x;
            dword_783CC0 = tile->shape[tile->rot]->depth * 0.5f + tile->y;
            dword_783DD8 -= dword_783DE0 * 0.5f;
            dword_783CC0 -= dword_783DDC * 0.5f;
        }
        sub_2FB090(menu);
    }
}

/* the view moves to the tile of the chosen place */
void sub_31C570(Menu *menu)
{
    if (menu->item > -1) {
        int object = menu->item >> 16;
        int target = menu->item - (object << 16);
        MapTile *tile = dword_7844A8->objects[object].target[target].tile;

        dword_783DD8 = tile->shape[tile->rot]->width * 0.5f + tile->x;
        dword_783CC0 = tile->shape[tile->rot]->depth * 0.5f + tile->y;
        dword_783DD8 -= dword_783DE0 * 0.5f;
        dword_783CC0 -= dword_783DDC * 0.5f;
        sub_2FB090(menu);
    }
}

void sub_31C620(Menu *menu, MenuItem *item, float *rect)
{
    int i = (short)(item->id >> 16);

    sub_81CE0(rect[0], rect[1], rect[2], rect[3], 49, editorObjectColour(i));
}

void sub_31C650(Menu *item)
{
    int i = item->item;

    if (i > -1) {
        i >>= 16;
        if (dword_7844A8->objects[i].numTargets < 8) {
            dword_7844A8->curObject = i;
            dword_7844A8->curSlot = item->item;
        }
        sub_2FB090(item);
    }
}

/* the mark between two places, in the colour of the object */
void sub_31C6B0(Menu *menu, MenuItem *item, Rect *rect)
{
    int object = (short)(item->id >> 16);
    int texture = texGetId(652);
    float border = (rect->y1 - rect->y0) * 0.2f;
    float top = rect->y0 + border;
    float bottom = rect->y1 - border;

    sub_1ED50(texture);
    sub_1B7B0(rect->x0, top, rect->x1, bottom, 0, 0, g_texTable->info[texGetId(652)].width << 4, g_texTable->info[texGetId(652)].height << 4,
              editorObjectColour(object));
}

void sub_31C770(Menu *item)
{
    int i = item->item;

    if (i > -1) {
        dword_7844A8->objects[i].unk5C++;
        dword_7844A8->objects[i].unk5C %= 2;
    }
}

/* a picture for the way an object moves between its places (a guess) */
void sub_31C7C0(Menu *menu, MenuItem *item, Rect *rect)
{
    float width = (float)iconGetWidth(51);
    float height = (float)iconGetHeight(51);
    float x = (rect->x1 - rect->x0 - width) * 0.5f + rect->x0;
    float y = (rect->y1 - rect->y0 - height) * 0.5f + rect->y0;
    int object = item->id;
    int colour, shadow;

    sub_75F60(menu, item, &colour, &shadow);
    sub_81CE0(x, y, x + width, y + height, dword_7844A8->objects[object].unk5C + 51, colour);
}

int sub_31C930(void)
{
    memFree(dword_762F90);
    return (int)dword_762F90;
}

void editorObjectDelete(int i)
{
    int after = dword_7844A8->numObjects - i - 1;

    if (dword_7844A8->objects[i].kind == 5 && (dword_7844A8->flags & 1))
        dword_7844A8->flags &= ~1;
    sub_323330(i);
    memcpy(&dword_7844A8->objects[i], &dword_7844A8->objects[i + 1], after * sizeof(EditorObject));
    dword_7844A8->numObjects--;
}

static void sub_31C950(Menu *menu)
{
    EditorObject *object = editorObjectGet((unsigned char)dword_52E074);

    dword_762F90 = memAlloc(sizeof(object->name), 0);
    memcpy(dword_762F90, object->name, sizeof(object->name));
    editorObjectDelete(dword_52E074);
    menu->item = -2;
    sub_78980(menu);
    showHelp(18);
}

/* the button that deletes the highlighted object */
void sub_31C9E0(Menu *menu)
{
    if (dword_7844A8->flags & 0x40) {
        sub_736F0(menu, 1.0f);
        dword_7844A8->flags &= ~0x40;
    }
    sub_74860(menu, 3);
    if (menu->item > -1 && menu->item < dword_7844A8->numObjects && !menu->unk190[0]) {
        sub_74990(menu, 3, sub_3D7B0(2719), 0, 0);
        if (menu->buttons & 0x800000) {
            dword_52E074 = menu->item;
            if (sub_31E1F0(dword_52E074))
                sub_7A080(menu, sub_3D7B0(2955), sub_31C950, 0);
            else
                sub_31C950(menu);
        }
    }
}

void sub_31CAC0(Menu *menu)
{
    EditorObject *object = &dword_7844A8->objects[byte_762F94];

    if (object->numTargets > 1 && object->kind != 1 && object->kind != 3)
        object->numTargets = 1;
    if (sub_71880(menu, 1) || memcmp(&dword_7844A8->objectCopy, object, sizeof(EditorObject)) != 0)
        showHelp(19);
    dword_7844A8->flags &= ~0x1000;
    memset(&dword_7844A8->objectCopy, 0, sizeof(EditorObject));
    sub_7A7A0(menu);
}

void sub_31CB80(Menu *menu) { sub_78980(menu); }

/* menu for a character placed on the map: name, weapons, what it does */
void sub_31CB90(Menu *menu, void (*done)(Menu *), int flags)
{
    EditorObject *object = &dword_7844A8->objects[byte_762F94];
    WeaponSet *set = sub_2C0290(sub_3129D0());
    int canChoose = object->kind != 2 && object->kind != 4 && object->kind != 3;
    int i;

    sub_75B70(0x8400, 0, 50.0f, 0, done);
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);

    sub_79DE0(sub_3D7B0(3444), -1, 0x800, 0, 0);
    sub_7D560(0, 0, object->name, 31, 70.0f, (int)&object->unk20, 0x2000);
    sub_716D0(183);
    sub_783D0();

    sub_79DE0(sub_3D7B0(3445), 0, 0x8000800, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(184);
    for (i = 0; i < 10; i++)
        if (set->slot[i].weapon != -1)
            menuAddOptionValue((int)sub_303350(i + 56), i);
        else
            menuAddOptionValue((int)sub_3D7B0(3452), i);
    menuBindValue(&object->unk28);
    sub_783D0();

    if (object->kind != 5) {
        sub_79DE0(sub_3D7B0(3446), 1, 0x8000800, 0, 0);
        sub_7D4A0(0, 0.0f);
        sub_716D0(185);
        menuAddOptionValue((int)sub_3D7B0(6166), -1);
        for (i = 0; i < 6; i++)
            menuAddOptionValue((int)sub_303350(i + 17), i);
        menuBindValue(&object->unk2C);
        sub_795B0(1.0f);

        sub_79D60(sub_3D7B0(6015), -1, 0x800, 0.0f, 0, 0);
        sub_7D4F0(0, 0.0f);
        sub_716D0(186);
        menuBindBool(&object->unk30);
        sub_783D0();

        sub_79DE0(sub_3D7B0(3441), -1, 0x800, 0, 0);
        sub_716D0(187);
        sub_7D4A0(0, 0.0f);
        menuAddOptionValue((int)sub_3D7B0(3103), 0);
        for (i = 0; i < 4; i++)
            menuAddOptionValue((int)sub_303350(i + 29), i + 30);
        menuBindValue(&object->unk48);
        sub_783D0();

        sub_79DE0(sub_3D7B0(3447), 2, 0x800, 0, 0);
        sub_716D0(188);
        sub_7D4A0(0, 0.0f);
        for (i = 0; i < 6; i++) {
            switch (i) {
            case -1: menuAddOptionValue((int)sub_3D7B0(3081), i); break;
            case 0:  menuAddOptionValue((int)sub_3D7B0(3082), i); break;
            case 1:  menuAddOptionValue((int)sub_3D7B0(3083), i); break;
            case 2:  menuAddOptionValue((int)sub_3D7B0(3072), i); break;
            case 4:  menuAddOptionValue((int)sub_3D7B0(3073), i); break;
            case 3:  menuAddOptionValue((int)sub_3D7B0(3074), i); break;
            }
        }
        menuBindValue(&object->kind);
        sub_783D0();
    }

    sub_79DE0(sub_3D7B0(3085), 3, 0x800, 0, 0);
    sub_7D4A0(0, 0.0f);
    sub_716D0(189);
    menuAddOptionValue((int)sub_3D7B0(3086), 0);
    menuAddOptionValue((int)sub_3D7B0(3087), 1);
    menuAddOptionValue((int)sub_3D7B0(3088), 2);
    menuAddOptionValue((int)sub_3D7B0(3089), 3);
    menuAddOptionValue((int)sub_3D7B0(3090), 4);
    menuBindValue(&object->unk4C);
    sub_783D0();

    if (object->kind != 5) {
        sub_79DE0(sub_3D7B0(6013), -1, canChoose, 0, 0);
        sub_7D5E0(0, 0.0f, &object->unk38, 1, 999, 1, 0, 0);
        sub_716D0(191);
        sub_783D0();

        sub_79DE0(sub_3D7B0(6014), -1, canChoose, 0, 0);
        sub_7D5E0(0, 0.0f, &object->unk3C, 0, 600, 1, 0, 0x20);
        sub_716D0(192);
        sub_783D0();
    }

    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(3443), -1, 0, 0.0f, done, 0);
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
    menu->unk218 |= flags;
}

void sub_31D140(Menu *menu)
{
    sub_31CB90(menu, sub_31CAC0, 4);
}

void sub_31D160(Menu *menu)
{
    sub_31CB90(menu, sub_2FB3C0, 5);
}

/* menu for a target of the selected object */
void sub_31D180(Menu *menu)
{
    struct { int object, target; } at;

    at.object = dword_7844A8->selObject >> 16;
    at.target = dword_7844A8->selObject & 0xFFFF;
    sub_75B70(0x8400, 0, 55.0f, 0, sub_2FB3C0);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);

    sub_79DE0(sub_3D7B0(3099), -1, 0x4000, 0, 0);
    sub_7D4D0(0x4000, 0.0f);
    menuAddOption((int)sub_3D7B0(3101));
    sub_716D0(193);
    menuAddOption((int)sub_3D7B0(3102));
    sub_716D0(194);
    menuBindBool(&dword_7844A8->objects[at.object].target[at.target].unk0C);
    sub_783D0();

    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_2FB3C0, 0);
    sub_75E70();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
}

/* the picture of an object; a mark while it has no place */
void sub_31D410(Menu *menu, MenuItem *item, Rect *rect)
{
    int object = (short)(item->id >> 16);
    int picture = dword_7844A8->objects[object].kind == 5 ? 9 : dword_7844A8->objects[object].unk28 + 56;

    sub_315E50(menu->alpha, sub_757E0(item), &rect->x0, sub_315D20(picture), editorObjectColour(object), 0x0A0A0A20, 0);
    if (dword_7844A8->objects[object].numTargets < 1)
        sub_31EB40(rect->x1 - 12.0f, rect->y0, menu->alpha);
}

void sub_31D4C0(int i, void *edit, void *show)
{
    EditorObject *object = &dword_7844A8->objects[i];

    sub_78320(0, 0, 2);
    sub_792B0(0, i, 0x40000, sub_71C60() - 8.6400003f, 10.799999f, edit, sub_31BF60);
    sub_716D0(object->kind == 5 ? 171 : 177);
    sub_792B0(0, i << 16, 0, 0.0f, 10.799999f, show, sub_31D410);
    sub_716D0(object->kind == 5 ? 172 : 178);
    sub_78380();
}

/* the list of the objects, each with its places */
void sub_31D580(Menu *menu)
{
    int i;

    sub_75B70(0x8400, 0, 55.0f, 0, sub_2FB090);
    menu->unk218 = 1;
    sub_71B10(0, 0.0f, 1, 1);
    sub_71C50(0x28000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_79D60(sub_3D7B0(2886), -1, 0x800, 9.0f, sub_31BE70, 0);
    sub_716D0(176);
    sub_784A0(2.0f);
    for (i = 0; i < dword_7844A8->numObjects; i++) {
        float room = sub_71C60() - 8.6400003f;
        EditorObject *object = &dword_7844A8->objects[i];

        if (object->numTargets && sub_31D2D0(object)) {
            int id = i << 16;
            int count = 0;
            int texture = texGetId(652);
            float width = iconGetWidth(49) * 0.25f;
            float height = iconGetHeight(49) * 0.25f;
            float markWidth = g_texTable->info[texture].width * 0.0625f;
            float markHeight = iconGetHeight(49) * 0.25f;
            int other = object->kind != 5;

            if (other) {
                sub_78320(0, 0, 2);
                sub_792B0(0, i, 0x40000, room, 10.799999f, editorObjectEdit, sub_31BF60);
                sub_716D0(177);
                sub_792B0(0, i, 0, 0.0f, 10.799999f, sub_31C770, sub_31C7C0);
                sub_716D0(179);
                sub_78380();
            } else {
                sub_31D4C0(i, editorObjectEdit, sub_31C480);
            }
            sub_78320(0, 0, 16);
            if (object->numTargets < 8) {
                sub_792B0(0, id, 0, markWidth, markHeight, sub_31C650, sub_31C6B0);
                sub_716D0(other ? 181 : 174);
                while (count < object->numTargets) {
                    sub_792B0(0, id + count, 0, width, height, sub_31C570, sub_31C620);
                    sub_716D0(other ? 180 : 173);
                    sub_792B0(0, id + count + 1, 0, markWidth, markHeight, sub_31C650, sub_31C6B0);
                    count++;
                    sub_716D0(other ? 181 : 174);
                }
            } else {
                if (object->numTargets > 0) {
                    int text = other ? 180 : 174;
                    int at = id;

                    do {
                        sub_792B0(0, at, 4, markWidth, markHeight, 0, 0);
                        count++;
                        sub_792B0(0, at, 0, width, height, sub_31C570, sub_31C620);
                        at++;
                        sub_716D0(text);
                    } while (count < object->numTargets);
                }
            }
            sub_78380();
        } else {
            sub_31D4C0(i, editorObjectEdit, sub_31C480);
        }
    }
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
    sub_75E70();
}
