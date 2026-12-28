/* The tile or the item that a menu of the map maker shows from all sides: its window, its camera and the models it needs. */
#include <string.h>
#include <math.h>
#include "editor.h"
#include "preview.h"
#include "menu.h"
#include "text.h"
#include "actors.h"
#include "model.h"
#include "weapons.h"
#include "draw.h"
#include "game.h"
#include "maths.h"
#include "storage.h"
#include "system.h"
#include "cpu.h"
#include "uicalls.h"
#include "effects.h"
#include "random.h"
#include "propparts.h"
#include "animcalls.h"
#include "loading.h"
#include "maptiles.h"
#include "mapview.h"
#include "mapcalls.h"
#include "menucalls.h"
#include "worldcalls.h"
#include "viewplace.h"

#define DEGREES 0.017453292f
#define NO_TURN 15656.342f              /* Preview 0x74: nothing to turn */


#define PREVIEW_TOP    ((dword_7BA188 * 6.5f) + dword_7BA184)
#define PREVIEW_HEIGHT (((dword_7BA188 * 93.5f) + dword_7BA184) - PREVIEW_TOP - 2.0f)
#define PREVIEW_Y      ((int)(PREVIEW_HEIGHT * 0.5f + PREVIEW_TOP + 4.0f))
#define TILE_MODEL(n)  dword_7844A8->linkModels[n]   /* the links of the tile that is shown, 32 */
#define PREVIEW_PROP   dword_7844A8->previewProp
#define PREVIEW_PROP2  dword_7844A8->previewProp2

typedef struct ViewPair { float a, b; } ViewPair;
#define PREVIEW_TILES dword_778D34->tiles

static float dword_765B08, dword_765B0C;                /* speed and direction of the turning */
static Vec3  dword_765B10;                             /* where the view looks, for the order of the tiles */
extern float flt_52EAC8[];                              /* distance of the camera by size of the tile */

int   sprintf(char *out, const char *format, ...);
void  sub_338110(void);
void  sub_3120E0(void);
void sub_71030(void);
void  sub_3157A0(void);
void  sub_945C0(void *obj, int light, int alpha, int colour);
void  sub_94570(void *obj, int alpha);
int   sub_2FC680(MapTile *t, struct SavedTile *out);
void  qsort(void *base, unsigned int count, unsigned int size, int (*compare)());
int   abs(int);
#pragma intrinsic(abs)
int   sub_315E10(int item);
void  textGetLine(char *text, int line, char *out);

/* load the models of the map maker, and the names of the paths of the tiles */
void sub_32CAB0(void)
{
    int i, k;
    int most = 0;
    char *name;

    dword_778D34 = memAlloc(sizeof(Preview), 1);
    dword_778D34->numParts = 0;
    memset(dword_778D34->parts, 0, 64 * sizeof(PreviewPart));
    if (gameFlag20()) {
        for (i = 0; i < 29; i++) {
            sub_A5E40(1980 + i);
            sub_A5E40(1980 + 29 + i);
            sub_A5E40(1980 + 58 + i);
            sub_A5E40(1980 + 87 + i);
            sub_A5E40(1980 + 116 + i);
            sub_A5E40(1980 + 145 + i);
        }
    }
    for (i = 0; i < 45; i++)
        if (dword_529510[i].unk11 > most)
            most = dword_529510[i].unk11;
    for (i = 0; i < most; i++) {
        for (k = 0; k < 6; k++) {
            name = byte_7850C0[k][i];
            sprintf(name, "pad/data/tile%d_%d.raw", k + 1, i + 1);
            sub_639E0(name, 0);
        }
    }
    sub_338110();
    sub_A5E40(2197);
    sub_A5E40(2198);
    sub_A5E40(2199);
    for (i = 0; i < 80; i++) {
        if (!(word_524F58[i].flags & 0x100) && word_524F58[i].category != 8 && word_524F58[i].category != 9) {
            if (word_524F58[i].flags & 4) {
                for (k = 0; k < 6; k++)
                    if (word_524F58[i].variant[k].unk00 > -1)
                        sub_A5E40(word_524F58[i].variant[k].unk00);
            } else if (sub_2FE840(i) > -1) {
                sub_A5E40(sub_2FE840(i));
            }
        }
    }
    for (i = 1; i < 44; i++)
        if (dword_4EA3F8[i].model != -1)
            sub_A5E40(sub_DB2C0((Callback *)&dword_4EA3F8[i].text));
}

/* load what the tiles can show */
void sub_32CCB0(void)
{
    int i, model;
    char *name;
    int set = dword_784020;

    sub_3120E0();
    PREVIEW_PROP = 0;
    PREVIEW_PROP2 = 0;
    dword_778D34->item = -1;
    dword_778D34->shape = -1;
    dword_778D34->shape2 = -1;
    for (i = 0; i < 80; i++) {
        if (!(word_524F58[i].flags & 0x100) && word_524F58[i].category != 8) {
            if (word_524F58[i].flags & 4) {
                model = word_524F58[i].variant[set].unk00;
                name = dword_791D4C[word_78B860[model]].tex0;
                if (dword_791D4C[word_78B860[model]].header == 0)
                    dword_791D4C[word_78B860[model]].header = sub_96410(name, model);
            } else {
                model = sub_2FE840(i);
                if (model != -1) {
                    name = dword_791D4C[word_78B860[model]].tex0;
                    dword_791D4C[word_78B860[model]].header = sub_96410(name, model);
                }
            }
        }
    }
    for (i = 0; i < 32; i++)
        TILE_MODEL(i) = 0;
}

/* the models for the links of a tile: one for each kind */
void sub_32CFE0(int type)
{
    TileShape *shape = dword_783F40[type];
    int i, model;
    int n = 0;
    float matrix[16];

    for (i = 0; i < shape->numLinks; i++) {
        TileLink *link = &shape->links[i];
        Vec3 pos = { 0.0f, 0.0f, 0.0f };
        Vec3 rot = { 0.0f, 0.0f, 0.0f };

        if (link->kind <= 4 && link->unk05 != 2) {
            sub_153240(matrix);
            sub_153600(matrix, 0.3f, 0.3f, 0.3f);
            if (TILE_MODEL(n)) {
                propFree(TILE_MODEL(n));
                TILE_MODEL(n) = 0;
            }
            model = -1;
            switch (link->side) {
            case 1: model = 2197; break;
            case 2: model = 2198; break;
            case 3: model = 2199; break;
            }
            TILE_MODEL(n) = propCreate(model, &pos, &rot, 0, 0);
            FIELD(int, TILE_MODEL(n)->obj, 0x30) |= 1;
            FIELD(int, TILE_MODEL(n), 0x28) |= 1;
            FIELD(int, TILE_MODEL(n), 0x10) |= 1;
            n++;
        }
    }
}

static __inline float distSqOf(Vec3 *a, Vec3 *b)
{
    float z = a->z - b->z, y = a->y - b->y, x = a->x - b->x;
    return x * x + y * y + z * z;
}

static __inline float dotOf(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* draws the models of the links of a tile */
static void sub_32CE00(TileShape *shape)
{
    int i, n = 0;

    for (i = 0; i < shape->numLinks; i++) {
        TileLink *link = &shape->links[i];
        if (link->kind <= 4 && link->unk05 != 2) {
            Prop *prop = TILE_MODEL(n);
            n++;
            if (prop->flags & 1)
                objDrawAllPasses(prop->obj);
        }
    }
}

/* puts the model of a link beside its tile */
static void sub_32CE50(TileLink *link, Vec3 *offset, int n, float *matrix)
{
    float half = (link->side * 6.0f) * 0.5f;
    Prop *prop = TILE_MODEL(n);
    Vec3 pos;

    pos.x = link->unk01 * 6.0f;
    pos.y = link->level * 5.0f;
    pos.z = link->unk02 * 6.0f;
    switch (link->kind) {
    case 1:
        prop->heading = 0.0f;
        pos.x += half;
        break;
    case 2:
        prop->heading = 270.0f;
        pos.z += half;
        break;
    case 3:
        prop->heading = 180.0f;
        pos.x += half;
        break;
    case 4:
        prop->heading = 90.0f;
        pos.z += half;
        break;
    }
    pos.x = offset->x + pos.x;
    pos.y = offset->y + pos.y;
    pos.z = offset->z + pos.z;
    matTransformPoint(matrix, &pos);
    prop->heading = dword_778D34->angle + prop->heading;
    while (prop->heading >= 360.0f)
        prop->heading -= 360.0f;
    prop->pos.x = pos.x;
    prop->pos.y = pos.y;
    prop->pos.z = pos.z;
}

/* how large an item is shown */
float sub_32D120(int item)
{
    ItemDef *def = &word_524F58[item];
    float size;

    if (def->flags & 4)
        size = FIELD(float, &def->variant[dword_784020], 0x18);
    else
        size = FIELD(float, &def->variant[0], 0x18);
    if (item == 17 || item == 18 || item == 19 || item == 20 || item == 21 || item == 22)
        size = 1.7f / sub_2FE780(item - 17)->scale;
    return size * 0.6666667f;
}

/* the window: its middle and its size, with the sides of the screen */
void sub_32D1A0(int x, int y, int width, int height)
{
    dword_778D34->asked[0] = x;
    dword_778D34->asked[1] = y;
    dword_778D34->asked[2] = width;
    dword_778D34->asked[3] = height;
    dword_778D34->x = x;
    dword_778D34->y = y;
    if (width * dword_4E8CF4 / dword_4E8CF0 > height) {
        dword_778D34->width = width;
        dword_778D34->height = width * dword_4E8CF4 / dword_4E8CF0;
    } else {
        dword_778D34->width = height * dword_4E8CF0 / dword_4E8CF4;
        dword_778D34->height = height;
    }
    dword_778D34->time = 0;
}

/* the same, but it moves there */
void sub_32D260(int x, int y, int width, int height, int time)
{
    dword_778D34->asked[0] = x;
    dword_778D34->asked[1] = y;
    dword_778D34->asked[2] = width;
    dword_778D34->asked[3] = height;
    dword_778D34->toX = x;
    dword_778D34->toY = y;
    if (width * dword_4E8CF4 / dword_4E8CF0 > height) {
        dword_778D34->toWidth = width;
        dword_778D34->toHeight = width * dword_4E8CF4 / dword_4E8CF0;
    } else {
        dword_778D34->toWidth = height * dword_4E8CF0 / dword_4E8CF4;
        dword_778D34->toHeight = height;
    }
    dword_778D34->time = time;
}

void sub_32D320(void)
{
    if (dword_778D34->on && dword_778D34->time > 0) {
        dword_778D34->x += (dword_778D34->toX - dword_778D34->x) / dword_778D34->time;
        dword_778D34->y += (dword_778D34->toY - dword_778D34->y) / dword_778D34->time;
        dword_778D34->width += (dword_778D34->toWidth - dword_778D34->width) / dword_778D34->time;
        dword_778D34->height += (dword_778D34->toHeight - dword_778D34->height) / dword_778D34->time;
        dword_778D34->time--;
    }
}

/* how far the camera stands from a tile of this shape */
float sub_32D3A0(int type, char table)
{
    TileShape *shape = dword_783F40[type];
    int size;

    if (shape->width < 2 && shape->depth < 2)
        size = 0;
    else if (shape->width < 3 && shape->depth < 3 && shape->height < 3)
        size = 1;
    else if (shape->width < 4 && shape->depth < 4 && shape->height < 3)
        size = 2;
    else if (shape->width < 3 && shape->depth < 3)
        size = 3;
    else
        size = 4;
    return flt_52EAC8[table + size];
}

/* show a tile */
void sub_32D440(int type, float angle)
{
    dword_778D34->shape = type;
    dword_778D34->shape2 = -1;
    dword_778D34->prop = type == -1 ? 0 : (Prop *)dword_7844A8->unk040DC[dword_529510[type].unk10 - 1];
    dword_778D34->distance = type == -1 ? 0.0f : sub_32D3A0(type, 0);
    dword_778D34->angle = angle;
    dword_778D34->pitch = 55.0f;
    dword_778D34->item = -1;
    FIELD(int, dword_778D34->prop->obj, 0x30) = sub_311C00(type);
    FIELD(int, dword_778D34->prop->obj, 0x30) &= ~0x2000000;
}

/* a view of the map, with a tile in the middle; -1 = none */
static void sub_32D530(int type)
{
    dword_778D34->shape2 = type;
    dword_778D34->shape = -1;
    dword_778D34->prop = type == -1 ? 0 : (Prop *)dword_7844A8->unk040DC[dword_529510[type].unk10 - 1];
    dword_778D34->distance = 55.0f;
    dword_778D34->angle = 225.0f;
    dword_778D34->pitch = 45.0f;
    dword_778D34->level = dword_7844A8->floor;
    dword_778D34->flags |= 0x80;
    dword_778D34->item = -1;
    dword_778D34->place.x = (int)((dword_7BA260[dword_7BA9E0].cursorX - dword_783EE0) * dword_783DD4 + dword_783DD8) * 6.0f + 3.0f;
    dword_778D34->place.y = dword_778D34->level * 5.0f;
    dword_778D34->place.z = (int)((dword_7BA260[dword_7BA9E0].cursorY - dword_783DC4) * dword_783F20 + dword_783CC0) * 6.0f + 3.0f;
    dword_778D34->centre.x = dword_778D34->place.x;
    dword_778D34->centre.y = dword_778D34->place.y + 0.01f;
    dword_778D34->centre.z = dword_778D34->place.z;
    dword_778D34->unk68.x = dword_778D34->centre.x;
    dword_778D34->unk68.y = dword_778D34->centre.y;
    dword_778D34->unk68.z = dword_778D34->centre.z;
    dword_778D34->home.x = dword_778D34->centre.x;
    dword_778D34->home.y = dword_778D34->centre.y;
    dword_778D34->home.z = dword_778D34->centre.z;
    dword_778D34->numTiles = -1;
}

/* the parts of a colour as floats */
static void sub_32D720(unsigned int colour, Vec3 *out)
{
    out->x = (float)(colour >> 24);
    out->y = (float)((colour >> 16) & 0xFF);
    out->z = (float)((colour >> 8) & 0xFF);
}

/* order in which the tiles are drawn, for qsort: by the square of the distance times how far ahead the middle is */
int sub_32D780(PreviewTile *a, PreviewTile *b)
{
    Vec3 one, two, toOne, toTwo;
    float farOne, farTwo;

    one.x = (a->high.x + a->low.x) * 0.5f;
    one.y = (a->high.y + a->low.y) * 0.5f;
    one.z = (a->high.z + a->low.z) * 0.5f;
    two.x = (b->high.x + b->low.x) * 0.5f;
    two.y = (b->high.y + b->low.y) * 0.5f;
    two.z = (b->high.z + b->low.z) * 0.5f;
    toOne.x = one.x - dword_7B0D00.pos.x;
    toOne.y = one.y - dword_7B0D00.pos.y;
    toOne.z = one.z - dword_7B0D00.pos.z;
    toTwo.x = two.x - dword_7B0D00.pos.x;
    toTwo.y = two.y - dword_7B0D00.pos.y;
    toTwo.z = two.z - dword_7B0D00.pos.z;
    farOne = distSqOf(&dword_7B0D00.pos, &one) * dotOf(&dword_765B10, &toOne);
    farTwo = distSqOf(&dword_7B0D00.pos, &two) * dotOf(&dword_765B10, &toTwo);
    if (farOne > farTwo)
        return -1;
    if (farTwo > farOne)
        return 1;
    return 0;
}

/* the two numbers of an item for the view */
static void sub_32D950(ViewPlace *view, int item)
{
    ItemDef *def = &word_524F58[item];
    ViewPair pair;

    if (def->flags & 4)
        pair = *(ViewPair *)def->variant[dword_784020].unk10;
    else
        pair = *(ViewPair *)def->variant[0].unk10;
    view->unk18 = pair.a;
    view->unk1C = pair.b;
}

/* the four bytes of a colour, each of the upper three doubled */
unsigned int sub_32D9B0(unsigned int colour)
{
    return (((colour >> 24) * 2 & 0xFF) << 24) | (((colour >> 16) * 2 & 0xFF) << 16) | (((colour >> 8) * 2 & 0xFF) << 8) | (colour & 0xFF);
}

/* a text broken into lines with a number in front of it, -1 none, and a line under each of its lines. Returns its height */
static int sub_32D9F0(int x, int y, int number, char *text, int width, int underline)
{
    int left = x;
    int top = y;
    int room = width;
    char head[8], line[64];
    char *wrapped;
    int allWidth, allHeight;
    int i, count;

    if (!text)
        return 0;
    if (number > -1 && (number < 80 || number < 45)) {
        int w, h;

        sprintf(head, "%d. ", number);
        sub_41E30(left, top, head, 0x7F7F7F7F, 0x0F1E3250);
        textSizeInt(&w, &h, head);
        left += w;
        room -= w;
    }
    wrapped = textWrap(text, room);
    count = (int)sub_40F30(text, room);
    textSizeInt(&allWidth, &allHeight, wrapped);
    sub_41E30(left, top, wrapped, 0x7F7F7F7F, 0x0F1E3250);
    if (underline) {
        for (i = 0; i < count; i++) {
            int w, h;

            memset(line, 0, sizeof(line));
            textGetLine(wrapped, i + 1, line);
            textSizeInt(&w, &h, line);
            top = (int)(top + flt_7E7264);
            sub_1B090(left, top, left + w, top, 0x7F7F7F7F);
        }
    }
    return (int)(count * flt_7E7264);
}


/* the camera goes round the middle of the tile */
void sub_32E7F0(void)
{
    float matrix[16];

    dword_7B0D00.pos.x = dword_778D34->distance;
    dword_7B0D00.pos.y = 0.0f;
    dword_7B0D00.pos.z = 0.0f;
    sub_153240(matrix);
    matFromEuler(matrix, 0.0f, dword_778D34->angle * DEGREES, dword_778D34->pitch * DEGREES);
    matRotateVec(matrix, &dword_7B0D00.pos);
    dword_7B0D00.pos.x += dword_778D34->centre.x;
    dword_7B0D00.pos.y += dword_778D34->centre.y;
    dword_7B0D00.pos.z += dword_778D34->centre.z;
    dword_7B0D00.at.x = dword_778D34->centre.x;
    dword_7B0D00.at.y = dword_778D34->centre.y;
    dword_7B0D00.at.z = dword_778D34->centre.z;
}

#define NORMALISE(X, Y, Z) { \
    float square = (Z * Z + Y * Y) + X * X;   /* in the order of the original: the last bits follow it */ \
    if (square > 0.0000001f) { \
        float factor = divSqrt(1.0f, square); \
        X *= factor; \
        Y *= factor; \
        Z *= factor; \
    } \
}

/* the bytes of a colour the other way round */
#define COLOUR_BYTE(c, n) (((unsigned char *)&(c))[n])
#define SWAP_COLOUR(c) (((((c << 8) | COLOUR_BYTE(c, 1)) << 8 | COLOUR_BYTE(c, 2)) << 8) | COLOUR_BYTE(c, 3))

/* a random number round 0; a guess: without its brackets 3 bytes of sub_32DBA0 differ */
#define RANDOM_AROUND_0(wide) ((randomFloat() - 0.5f) * (wide))

/* draws the window: the map round a tile, a tile or an item, and a text about it */
void sub_32DBA0(void)
{
    int blend = sub_19650(-1);
    float bias;

    if (!dword_778D34->on)
        return;
    if (dword_778D34->x - dword_778D34->width / 2 + 1 >= dword_778D34->x + dword_778D34->width / 2)
        return;
    if (dword_778D34->y - dword_778D34->height / 2 + 1 >= dword_778D34->y + dword_778D34->height / 2)
        return;
    sub_55EA0();
    sub_56050(dword_778D34->x - dword_778D34->width / 2 + 1, dword_778D34->y - dword_778D34->height / 2 + 1, dword_778D34->x + dword_778D34->width / 2, dword_778D34->y + dword_778D34->height / 2);
    if (dword_7844A8->flags2 & 0x2000000)
        sub_81EC0(dword_778D34->asked[0] - dword_778D34->asked[2] / 2, dword_778D34->asked[1] - dword_778D34->asked[3] / 2 + 1, dword_778D34->asked[0] + dword_778D34->asked[2] / 2, dword_778D34->asked[1] + dword_778D34->asked[3] / 2, 120, 0x78787878);
    sub_1A010(dword_778D34->asked[0] - dword_778D34->asked[2] / 2 + 1, dword_778D34->asked[1] - dword_778D34->asked[3] / 2 + 1, dword_778D34->asked[0] + dword_778D34->asked[2] / 2, dword_778D34->asked[1] + dword_778D34->asked[3] / 2);
    bias = dword_4D1920 + 8355841.0f;
    sub_55E70(bias, 0.0f - bias, 256.0f);
    sub_56080();
    if (dword_778D34->shape2 >= 0) {
        Vec3 light;
        int i;

        light.x = 0.5f;
        light.y = -1.5f;
        light.z = 0.25f;
        NORMALISE(light.x, light.y, light.z)
        sub_19650(4);
        sub_19D70(0);
        for (i = 0; i < dword_778D34->numTiles; i++) {
            if (PREVIEW_TILES[i].alpha >= 127) {
                Prop *prop = dword_7844A8->setModels2[dword_529510[PREVIEW_TILES[i].tile->type].unk10 - 1];
                int shown;
                unsigned short drawn;

                prop->pos.x = PREVIEW_TILES[i].pos.x;
                prop->pos.y = PREVIEW_TILES[i].pos.y;
                prop->pos.z = PREVIEW_TILES[i].pos.z;
                sub_1531D0(prop->obj->mtx, PREVIEW_TILES[i].matrix);
                shown = prop->obj->shownParts;
                drawn = prop->unk014;
                prop->obj->shownParts = PREVIEW_TILES[i].shownParts;
                prop->flags |= 0x200008;
                sub_945C0(prop->obj, (int)&light, PREVIEW_TILES[i].alpha, sub_32D9B0(sub_30A2D0(&PREVIEW_TILES[i].tile->light)));
                prop->pos.x = 0.0f;
                prop->pos.y = 0.0f;
                prop->pos.z = 0.0f;
                prop->obj->shownParts = shown;
                prop->unk014 = drawn;
            }
        }
        for (i = 0; i < dword_778D34->numTiles; i++) {
            if (PREVIEW_TILES[i].alpha >= 25 && PREVIEW_TILES[i].alpha < 127) {
                Prop *prop = dword_7844A8->setModels2[dword_529510[PREVIEW_TILES[i].tile->type].unk10 - 1];
                int shown;
                unsigned short drawn;

                prop->pos.x = PREVIEW_TILES[i].pos.x;
                prop->pos.y = PREVIEW_TILES[i].pos.y;
                prop->pos.z = PREVIEW_TILES[i].pos.z;
                sub_1531D0(prop->obj->mtx, PREVIEW_TILES[i].matrix);
                shown = prop->obj->shownParts;
                drawn = prop->unk014;
                prop->obj->shownParts = PREVIEW_TILES[i].shownParts;
                prop->flags |= 0x200008;
                sub_945C0(prop->obj, (int)&light, PREVIEW_TILES[i].alpha, sub_32D9B0(sub_30A2D0(&PREVIEW_TILES[i].tile->light)));
                prop->pos.x = 0.0f;
                prop->pos.y = 0.0f;
                prop->pos.z = 0.0f;
                prop->obj->shownParts = shown;
                prop->unk014 = drawn;
            }
        }
        sub_19D70(1);
        sub_19650(10);
    }
    if (dword_778D34->shape >= 0) {
        if (dword_778D34->flags & 4) {
            Prop *prop = dword_7844A8->setModels[dword_529510[dword_778D34->shape].unk10 - 1];

            prop->flags |= 0x200008;
            sub_94570(prop->obj, 127);
        } else {
            Vec3 light;
            Prop *prop;
            int colour;

            light.x = 0.5f;
            light.y = -1.5f;
            light.z = 0.25f;
            prop = dword_7844A8->setModels2[dword_529510[dword_778D34->shape].unk10 - 1];
            prop->flags |= 0x200008;
            if (dword_7844A8->held)
                colour = sub_32D9B0(sub_30A2D0(&dword_7844A8->held->light));
            else if (dword_7844A8->selTile)
                colour = sub_32D9B0(sub_30A2D0(&dword_7844A8->selTile->light));
            else
                colour = -1;
            NORMALISE(light.x, light.y, light.z)
            sub_945C0(prop->obj, (int)&light, 127, colour);
        }
        sub_19D70(1);
        sub_19650(10);
    } else if (dword_778D34->item >= 0 && dword_778D34->prop) {
        Prop *prop = PREVIEW_PROP;

        if (prop->modelNum == 1953 && dword_7844A8->screen == 1) {        /* a flame that starts again after a while */
            Fx *fx = (Fx *)PREVIEW_PROP->data;
            float wait = PREVIEW_PROP->unk14C;
            Vec3 way = { 0.0f, 0.0f, 0.0f };
            wait -= (1.0f / dword_4E8CEC) * dword_4E794C;

            if (wait < 0.0f) {
                wait = randomFloat() * 0.4f + 0.7f;
                if (fx)
                    fxSetConeAngle(fx, 0.0f);
            }
            if (fx && fx->coneAngle < 0.01f) {
                fxSetConeAngle(fx, 0.0f);
                fx->handle = 0;
                fx = 0;
            }
            if (!fx) {
                Vec3 pos, spread;

                pos.x = 2.2f;
                pos.y = 999.0f;
                pos.z = -4.0f;
                spread.x = RANDOM_AROUND_0(0.3f);
                spread.y = RANDOM_AROUND_0(0.3f);
                spread.z = RANDOM_AROUND_0(0.3f);
                dword_778D34->pitch = 15.0f;
                fx = sub_1006D0(&fx, 95, 0x20000000, &pos, &spread, &way, 0, -3.4028235e38f);
                fxSetConeAngle(fx, 8.0f);
                ((int *)fx->data)[1001] = SWAP_COLOUR(word_524F58[dword_778D34->item].unk04);
            }
            if (fx)
                PREVIEW_PROP->data = fx;
            PREVIEW_PROP->unk14C = wait;
        } else if (dword_778D34->item == 70 || dword_778D34->item == 71) {
            Prop *second = PREVIEW_PROP2;

            sub_19650(4);
            objDrawAllPasses(prop->obj);
            sub_19650(4);
            objDrawAllPasses(second->obj);
        } else {
            sub_19650(4);
            objDrawAllPasses(PREVIEW_PROP->obj);
        }
    }
    if (dword_778D34->flags & 0x40) {
        if (dword_778D34->shape >= 0) {
            TileShape *shape = &dword_529510[dword_778D34->shape];
            int story = dword_7844A8->gameMode != 0;
            int x, y, width;

            textSetFont(4);
            x = (int)((dword_7BA260[dword_7BA9E0].unkE4[0] + 5.0f) * dword_7BA038 + dword_7BA180);
            y = (int)(sub_22B90() + dword_7BA188 * 8.0f);
            width = (int)(dword_7BA038 * 96.0f + dword_7BA180 - x);
            sub_32D9F0(x, y, story ? (unsigned char)shape->unk04 : -1, sub_3D7B0(dword_529510[dword_778D34->shape].unk08), width, 1);
        } else if (dword_778D34->item >= 0) {
            int count = mapCountItemsOf(dword_778D34->item);
            ItemDef *def = &word_524F58[dword_778D34->item];
            int story = dword_7844A8->gameMode != 0;
            char *text = sub_3D7B0(def->text);
            int number = sub_315E10(dword_778D34->item);
            char *note = 0;
            int x, y, width;

            if (def->flags & 0x1000)
                note = sub_303350(dword_778D34->item);
            textSetFont(4);
            x = (int)((dword_7BA260[dword_7BA9E0].unkE4[0] + 5.0f) * dword_7BA038 + dword_7BA180);
            width = (int)(dword_7BA038 * 96.0f + dword_7BA180 - x);
            y = (int)(sub_22B90() + dword_7BA188 * 8.0f);
            y += sub_32D9F0(x, y, story ? number : -1, text, width, 1);
            textSetFont(18);
            if (note)
                y += sub_32D9F0(x, y, -1, note, width, 0);
            sub_41E30(x, y, strFormat(sub_3D7B0(3448), count), 0x5050507F, 0x40);
        }
    }
    if (dword_778D34->shape >= 0 && (dword_778D34->flags & 0x10))
        sub_32CE00(dword_783F40[dword_778D34->shape]);
    sub_19D70(1);
    sub_19650(blend);
    sub_55EC0();
    sub_56080();
    if (PREVIEW_PROP && PREVIEW_PROP->modelNum == 1953)
        sub_10ADF0();
}

static __inline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

static __inline float vecDistance(Vec3 *a, Vec3 *b)
{
    float dz = a->z - b->z;
    float dy = a->y - b->y;
    float dx = a->x - b->x;

    return (float)sqrt(dx * dx + dy * dy + dz * dz);
}

#define NORMALISE_VEC(v) { \
    float square = (v)->x * (v)->x + (v)->y * (v)->y + (v)->z * (v)->z; \
    if (square > 0.0000001f) { \
        float factor = divSqrt(1.0f, square); \
        (v)->x *= factor; \
        (v)->y *= factor; \
        (v)->z *= factor; \
    } \
}

/* NONMATCHING: 2 instructions; the product for x where `move` is brought to length 1 has its operands turned.
   Same constants, calls and stores. Differential test, seeds 1, 77, 5303: INCOMPLETE (74% executed, no run different);
   on made-up records 1,000 runs the same, all of the code executed
   Two buttons move the camera nearer or away, 42 to 100 from where it began */
static void sub_32E8E0(Vec3 *ahead, Vec3 *move)
{
    int nearer = sub_42760(0) & 0x8000;
    int further = sub_42760(0) & 0x4000;

    if (!(dword_778D34->flags & 0xC00)) {
        float speed = 0.0f;
        float push = nearer ? dword_4E7948 : 0.0f;

        speed += push;
        push = further ? 0.0f - dword_4E7948 : 0.0f;
        speed += push;

        if (speed != 0.0f) {
            Vec3 step;
            Vec3 place;
            float distance;

            step.x = ahead->x * speed;
            step.y = ahead->y * speed;
            step.z = ahead->z * speed;
            NORMALISE_VEC(&step)
            vecAdd(&place, &dword_7B0D00.pos, &step);
            distance = vecDistance(&place, &dword_778D34->home);
            if (!(distance < 42.0f) && !(distance > 100.0f)) {
                vecAdd(move, move, &step);
                NORMALISE_VEC(move)
            }
        }
    }
}

/* how far the stick is pushed along an axis; the name is a guess. Without the brackets of the cast the two results are stored earlier than in the original, as with PEDAL in j/turret3.c */
#define STICK(axis) ((float)(sub_42970(0, axis)))

static __inline void vecScale(Vec3 *out, Vec3 *v, float scale)
{
    out->x = v->x * scale;
    out->y = v->y * scale;
    out->z = v->z * scale;
}

/* The stick moves it over the map.
   FORM UNCERTAIN: ahead, side, step and sideStep start at 0 and nothing reads these values; no instruction here shows them. Shown: the factor stands first in the products at 0x32EB98 and 0x32EBE5 to 0x32EC1E,
   and our compiler does that when the vectors are set before the stick is read. For step and sideStep only the order of two sums speaks (0x32EC30, 0x32EC99). Without any one of the four values the code differs.
   Vectors that are set to 0, 0, 0 and then set anew unread stand in the original at 0x2BFD17; the like at 0x24E2FB */
static void sub_32EB00(Vec3 *dir, Vec3 *move)
{
    Vec3 ahead = { 0.0f, 0.0f, 0.0f };
    Vec3 side = { 0.0f, 0.0f, 0.0f };
    Vec3 step = { 0.0f, 0.0f, 0.0f };
    Vec3 sideStep = { 0.0f, 0.0f, 0.0f };
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    float strafe = STICK(1);
    float walk = STICK(2);

    if (!(dword_778D34->flags & 0xC00)) {
        ahead.x = dir->x;
        ahead.y = dir->y;
        ahead.z = dir->z;
        NORMALISE(ahead.x, ahead.y, ahead.z)
        CROSS(&side, &ahead, &up)
        vecScale(&step, &ahead, walk);
        vecScale(&sideStep, &side, strafe);
        NORMALISE(step.x, step.y, step.z)
        NORMALISE(sideStep.x, sideStep.y, sideStep.z)
        move->x += (sideStep.x + step.x);
        move->z += (sideStep.z + step.z);
        move->x *= dword_4E7948;
        move->z *= dword_4E7948;
        NORMALISE(move->x, move->y, move->z)
    }
}

/* two buttons change the floor, -2 to 2 */
static void sub_32EDA0(void)
{
    int up = padGetButtons(0) & 0x800;
    int down = padGetButtons(0) & 0x400;
    int climbing = dword_778D34->flags & 0x800;
    int pressed = up || down;

    if (climbing) {
        int climb = dword_778D34->climb;
        float height = dword_7B0D00.pos.y - dword_7B0D00.at.y;
        float y = (dword_4E7948 * 0.5f) * climb + dword_7B0D00.pos.y;

        if (climb != -1 ? climb == 1 && y >= dword_778D34->toLevel : y <= dword_778D34->toLevel) {
            dword_778D34->flags &= ~0x800;
            dword_778D34->climb = 0;
            dword_7B0D00.pos.y = dword_778D34->toLevel;
            dword_7B0D00.at.y = dword_7B0D00.pos.y - height;
            dword_7844A8->floor = dword_778D34->level;
        }
        dword_7B0D00.pos.y = y;
        dword_7B0D00.at.y = y - height;
    } else if (pressed) {
        float step = 0.0f;

        if (up && dword_778D34->level < 2) {
            dword_778D34->level++;
            dword_778D34->climb = 1;
            step = 10.0f;
        }
        if (down && dword_778D34->level > -2) {
            dword_778D34->level--;
            dword_778D34->climb = -1;
            step -= 10.0f;
        }
        if (step != 0.0f) {
            dword_778D34->toLevel = dword_7B0D00.pos.y + step;
            dword_778D34->flags |= 0x800;
            sub_2F79E0(5501);
        }
    }
}

/* the turning, whose speeds are 0 here.
   FORM UNCERTAIN: a loop on a value that is 0 here stood in front of the step of the angle. Shown is its head: the jump over the filling at 0x32EFF5 to 0x32F000, and nothing jumps back.
   Which loop it was is a guess: `turn` kept in a full circle, as the angle is below. Ten different loops that the compiler finds empty late left the same head in small functions; do .. while (0) and a loop of one round left none */
static void sub_32EF60(void)
{
    float turn = 0.0f, tilt = 0.0f;
    int turning = dword_778D34->flags & 0x400;
    int side;
    float angle;

    /* tested twice in a row: the original stores "turning" (0x32EF7D) and never reads it again, the trace of one local that two tests share */
    if (turning) {
        side = dword_778D34->toAngle > dword_778D34->angle ? 1 : -1;
        angle = ((dword_4E7948 * 0.5f) * turn) * side + dword_778D34->angle;
    }
    if (turning) {
        if (side != -1 ? side == 1 && angle >= dword_778D34->toAngle : angle <= dword_778D34->toAngle) {
            dword_778D34->angle = dword_778D34->toAngle;
            dword_778D34->flags &= ~0x400;
        }
    }
    while (turn > 360.0f)
        turn -= 360.0f;
    while (turn < 0.0f)
        turn += 360.0f;
    dword_778D34->angle += (dword_4E7948 * 0.5f) * turn;
    dword_778D34->pitch += (dword_4E7948 * 0.5f) * tilt;
    while (dword_778D34->angle > 360.0f)
        dword_778D34->angle -= 360.0f;
    while (dword_778D34->angle < 0.0f)
        dword_778D34->angle += 360.0f;
    dword_778D34->pitch = dword_778D34->pitch > 200.0f ? 200.0f : dword_778D34->pitch;
    dword_778D34->pitch = dword_778D34->pitch < 0.0f ? 0.0f : dword_778D34->pitch;
}

/* move and turn the camera */
static void sub_32F0E0(void)
{
    Vec3 move = { 0.0f, 0.0f, 0.0f };
    Vec3 upAxis = { 0.0f, 1.0f, 0.0f };
    Vec3 sideAxis = { 1.0f, 0.0f, 0.0f };
    float homeY = dword_778D34->home.y;
    float angle = dword_778D34->angle;
    float pitch = dword_778D34->pitch;
    Vec3 ahead;
    float matrix[16], turn[16], tilt[16];

    ahead.x = dword_7B0D00.at.x - dword_7B0D00.pos.x;
    ahead.y = dword_7B0D00.at.y - dword_7B0D00.pos.y;
    ahead.z = dword_7B0D00.at.z - dword_7B0D00.pos.z;
    NORMALISE(ahead.x, ahead.y, ahead.z)
    if (dword_7844A8->gameMode)
        sub_32EDA0();
    sub_32EF60();
    sub_32E8E0(&ahead, &move);
    sub_32EB00(&ahead, &move);
    sub_153550(matrix, move.x, move.y, move.z);
    matTransformPoint(matrix, &dword_7B0D00.pos);
    matTransformPoint(matrix, &dword_7B0D00.at);
    matTransformPoint(matrix, &dword_778D34->home);
    dword_778D34->home.y = homeY;
    sub_153240(matrix);
    sub_153240(turn);
    sub_153240(tilt);
    sub_1536E0(tilt, (dword_778D34->pitch - pitch) * DEGREES, &sideAxis, &dword_7B0D00.at);
    sub_1536E0(turn, (dword_778D34->angle - angle) * DEGREES, &upAxis, &dword_7B0D00.at);
    sub_153650(matrix, turn);
    sub_153650(matrix, tilt);
    matTransformPoint(matrix, &dword_7B0D00.pos);
}

/* it turns by itself, or a fifth of what is left to a side */
void sub_32F360(int control)
{
    if (dword_778D34->flags & 4)
        dword_778D34->angle += dword_765B08 * dword_765B0C;
    if (dword_778D34->turn != NO_TURN && (dword_778D34->flags & 0x80)) {
        if (dword_778D34->turn > 1.0f || dword_778D34->turn < -1.0f) {
            dword_778D34->angle += dword_778D34->turn * 0.2f;
            dword_778D34->turn -= dword_778D34->turn * 0.2f;
        } else {
            dword_778D34->angle = dword_778D34->toAngle;
            dword_778D34->turn = NO_TURN;
        }
    }
    if (control)
        sub_32F0E0();
}

void sub_32F420(void)
{
    dword_778D34->on = 0;
    dword_765B08 = 0.3f;
    dword_765B0C = 1.0f;
    dword_778D34->angle = 0.0f;
    dword_778D34->shape = -1;
    dword_778D34->item = -1;
    dword_778D34->shape2 = -1;
    dword_778D34->pitch = 20.0f;
    dword_778D34->climb = 0;
    dword_778D34->turn = NO_TURN;
    dword_778D34->toAngle = 0.0f;
}

/* show the map round a tile, over the whole width of the screen */
void sub_32F4C0(MapTile *tile)
{
    int type = -1;

    dword_7844A8->flags |= 0x400;
    sub_32F420();
    if (tile)
        type = tile->shape[0] - dword_529510;
    sub_32D1A0(dword_4E8CF0 - dword_4E8CF0 / 2, PREVIEW_Y, dword_4E8CF0, (int)PREVIEW_HEIGHT);
    sub_32D530(type);
    sub_32E7F0();
    sub_30CD40(1, -1);
    dword_778D34->tile = tile;
    dword_778D34->shape = -1;
    dword_778D34->on = 1;
    dword_778D34->item = -1;
    sub_3157A0();
    sub_32D260(dword_4E8CF0 - dword_4E8CF0 / 2, PREVIEW_Y, dword_4E8CF0, (int)PREVIEW_HEIGHT, dword_4E8CEC / 4);
    sub_71030();
    dword_7844A8->flags2 |= 0x2000000;
    sub_3356F0(6);
    sub_335840(2);
    sub_335840(3);
    sub_335840(4);
}

/* take away the item that is shown */
void sub_32F680(void)
{
    if (dword_778D34->prop == PREVIEW_PROP || dword_778D34->prop == PREVIEW_PROP2)
        dword_778D34->prop = 0;
    if (PREVIEW_PROP) {
        if (PREVIEW_PROP->modelNum == 1953 && PREVIEW_PROP->data) {
            fxFree((struct Fx *)PREVIEW_PROP->data);
            PREVIEW_PROP->data = 0;
            dword_7B0D00.pos.y = 0.0f;
            dword_7B0D00.at.y = 0.0f;
        }
        propFree(PREVIEW_PROP);
        PREVIEW_PROP = 0;
    }
    if (PREVIEW_PROP2) {
        propFree(PREVIEW_PROP2);
        PREVIEW_PROP2 = 0;
    }
}

/* the title above it */
void sub_32F740(Menu *menu)
{
    char *text = dword_7844A8->text;
    int x = (int)(dword_7BA038 * 7.0f);
    int y = (int)(dword_7BA188 * 8.0f);

    strcpy(text, "\x0B""D");
    strcat(text, sub_3D7B0(6547));
    sprintf(text, "%s - %s", text, sub_3D7B0(2487));
    sub_42490(&x, &y, text, 0x64646480);
    sub_74990(menu, 1, sub_3D7B0(6695), 0, 0);
}

/* leave it */
void sub_32F820(void)
{
    int i;

    for (i = 0; i < dword_778D34->numParts; i++) {
        if (dword_778D34->parts && dword_778D34->parts[i].prop)
            propFree(dword_778D34->parts[i].prop);
    }
    dword_778D34->numParts = 0;
    memset(dword_778D34->parts, 0, 64 * sizeof(PreviewPart));
    if (dword_7844A8->gameMode == 0)
        sub_3356F0(4);
    sub_3356F0(2);
    sub_3356F0(3);
    sub_335840(6);
    sub_32F680();
    dword_7844A8->flags2 &= ~0x2000000;
    sub_73C80();
    sub_71010();
}

#define SINE(angle)   dword_7A38A0[(int)((angle) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(angle) dword_7A38A0[((int)((angle) * 325.94931f + 0.5f) + 512) & 0x7FF]
#define NEXT_TILE     PREVIEW_TILES[dword_778D34->numTiles]
#define MODEL_OF(tile) dword_7844A8->setModels2[dword_529510[(tile)->type].unk10 - 1]

static __inline float absBits(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline int samePlace(Vec3 *a, Vec3 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* one step of the preview: places what is shown, the links of a tile and the camera */
void sub_32F8E0(void)
{
    Prop *prop = dword_778D34->prop;
    int item;
    Vec3 offset;
    float matrix[16];

    if (prop)
        prop->flags = (prop->flags & 0xDFFFFFF7) | 8;
    if (((padGetButtons(0) & 0x100) || (menuGetFocused(dword_7BA260[dword_7BA9E0].root)->buttons & 0x20)) && (dword_7844A8->flags2 & 0x2000000)) {
        sub_32F820();
        dword_7844A8->flags &= ~0x400;
        return;
    }
    if (!dword_778D34->on) {
        dword_778D34->flags = 0;
        dword_778D34->shape = -1;
        dword_778D34->item = -1;
        dword_778D34->prop = 0;
        dword_778D34->tile = 0;
        return;
    }
    if (!prop)
        return;
    prop->pos.x = 0.0f;
    prop->pos.y = 0.0f;
    prop->pos.z = 0.0f;
    dword_765B10.x = dword_7B0D00.at.x - dword_7B0D00.pos.x;
    dword_765B10.y = dword_7B0D00.at.y - dword_7B0D00.pos.y;
    dword_765B10.z = dword_7B0D00.at.z - dword_7B0D00.pos.z;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = 0.0f;
    if (dword_778D34->shape2 >= 0) {
        int i;

        if (!samePlace(&dword_778D34->centre, &dword_778D34->place)) {
            if ((dword_778D34->centre.x != dword_778D34->place.x && dword_778D34->centre.x == dword_778D34->unk68.x)
                    || (dword_778D34->centre.y != dword_778D34->place.y && dword_778D34->centre.y == dword_778D34->unk68.y)
                    || (dword_778D34->centre.z != dword_778D34->place.z && dword_778D34->centre.z == dword_778D34->unk68.z)) {
                MapTile *tile;

                dword_778D34->numTiles = 0;
                for (tile = dword_78400C; tile; tile = tile->next) {
                    float x = tile->x, z = tile->z, y = tile->y;

                    switch (tile->rot) {
                    case 0:
                        NEXT_TILE.low.x = x;
                        NEXT_TILE.low.z = y;
                        NEXT_TILE.high.x = dword_783F40[tile->type]->width + x;
                        NEXT_TILE.high.z = dword_783F40[tile->type]->depth + y;
                        break;
                    case 1:
                        NEXT_TILE.low.x = x;
                        NEXT_TILE.low.z = y;
                        x = dword_783F40[tile->type]->depth + x;
                        NEXT_TILE.high.x = x;
                        NEXT_TILE.high.z = dword_783F40[tile->type]->width + y;
                        break;
                    case 2:
                        NEXT_TILE.low.x = x;
                        NEXT_TILE.low.z = y;
                        x = dword_783F40[tile->type]->width + x;
                        y = dword_783F40[tile->type]->depth + y;
                        NEXT_TILE.high.x = x;
                        NEXT_TILE.high.z = y;
                        break;
                    case 3:
                        NEXT_TILE.low.x = x;
                        NEXT_TILE.low.z = y;
                        y = dword_783F40[tile->type]->width + y;
                        NEXT_TILE.high.x = dword_783F40[tile->type]->depth + x;
                        NEXT_TILE.high.z = y;
                        break;
                    }
                    offset.x = x * 6.0f;
                    offset.y = z * 5.0f;
                    offset.z = y * 6.0f;
                    NEXT_TILE.low.x *= 6.0f;
                    NEXT_TILE.low.y = offset.y;
                    NEXT_TILE.low.z *= 6.0f;
                    NEXT_TILE.high.x *= 6.0f;
                    NEXT_TILE.high.y = (dword_783F40[tile->type]->height * 5.0f) + offset.y;
                    NEXT_TILE.high.z *= 6.0f;
                    if ((int)tile->z == dword_778D34->level)
                        NEXT_TILE.alpha = 127;
                    else if (dword_783F40[tile->type]->height > 1 && (int)tile->z + 1 == dword_778D34->level)
                        NEXT_TILE.alpha = 127;
                    else if (abs((int)(tile->z - dword_778D34->level)) == 1)
                        NEXT_TILE.alpha = 64;
                    else
                        continue;
                    NEXT_TILE.tile = tile;
                    NEXT_TILE.pos.x = 0.0f;
                    NEXT_TILE.pos.y = 0.0f;
                    NEXT_TILE.pos.z = 0.0f;
                    NEXT_TILE.shownParts = sub_2FC680(tile, 0);
                    NEXT_TILE.shownParts &= ~0x2000000;
                    MODEL_OF(tile)->unk032 = 1;
                    MODEL_OF(tile)->flags |= 1;
                    MODEL_OF(tile)->room |= 1;
                    NEXT_TILE.pos.x = offset.x + NEXT_TILE.pos.x;
                    NEXT_TILE.pos.y = offset.y + NEXT_TILE.pos.y;
                    NEXT_TILE.pos.z = offset.z + NEXT_TILE.pos.z;
                    sub_153240(NEXT_TILE.matrix);
                    sub_153240(matrix);
                    sub_153440(matrix, (tile->rot * -90.0f) * DEGREES);
                    sub_153650(NEXT_TILE.matrix, matrix);
                    if (dword_783F40[tile->type]->flags & 1) {
                        prop->flags |= 0x20000000;
                        sub_153240(matrix);
                        sub_153600(matrix, -1.0f, 1.0f, 1.0f);
                        sub_153650(NEXT_TILE.matrix, matrix);
                        sub_153240(matrix);
                        matSetPosition(matrix, -dword_783F40[tile->type]->width * 6.0f, 0.0f, 0.0f);
                        sub_153650(NEXT_TILE.matrix, matrix);
                    }
                    NEXT_TILE.unk74 = 0;
                    NEXT_TILE.unk74 |= 1;
                    PREVIEW_TILES[dword_778D34->numTiles++].unk74 |= 2;
                }
            } else {
                for (i = 0; i < dword_778D34->numTiles; i++) {
                    MODEL_OF(PREVIEW_TILES[i].tile)->unk032 = 1;
                    MODEL_OF(PREVIEW_TILES[i].tile)->flags |= 1;
                    MODEL_OF(PREVIEW_TILES[i].tile)->room |= 1;
                    if (PREVIEW_TILES[i].tile->z == dword_778D34->level)
                        PREVIEW_TILES[i].alpha = 127;
                    else if (dword_783F40[PREVIEW_TILES[i].tile->type]->height > 1 && (int)PREVIEW_TILES[i].tile->z + 1 == dword_778D34->level)
                        NEXT_TILE.alpha = 127;      /* the entry behind the last, as in the original */
                    else
                        PREVIEW_TILES[i].alpha = abs((int)(PREVIEW_TILES[i].tile->z - dword_778D34->level)) == 1 ? 64 : 0;
                    if ((PREVIEW_TILES[i].unk74 & 2) && !(PREVIEW_TILES[i].unk74 & 1) && PREVIEW_TILES[i].alpha) {
                        if (absBits(dword_778D34->place.x - dword_778D34->centre.x) <= 6.0f)
                            PREVIEW_TILES[i].alpha = (int)((1.0f - absBits(dword_778D34->place.x - dword_778D34->centre.x) * (1.0f / 6.0f)) * PREVIEW_TILES[i].alpha);
                        if (absBits(dword_778D34->place.y - dword_778D34->centre.y) <= 5.0f)
                            PREVIEW_TILES[i].alpha = (int)((1.0f - absBits(dword_778D34->place.y - dword_778D34->centre.y) * (1.0f / 5.0f)) * PREVIEW_TILES[i].alpha);
                        if (absBits(dword_778D34->place.z - dword_778D34->centre.z) <= 6.0f)
                            PREVIEW_TILES[i].alpha = (int)((1.0f - absBits(dword_778D34->place.z - dword_778D34->centre.z) * (1.0f / 6.0f)) * PREVIEW_TILES[i].alpha);
                    } else if ((PREVIEW_TILES[i].unk74 & 1) && !(PREVIEW_TILES[i].unk74 & 2) && PREVIEW_TILES[i].alpha) {
                        if (dword_778D34->centre.x != dword_778D34->place.x)
                            PREVIEW_TILES[i].alpha = (int)((absBits(dword_778D34->centre.x - dword_778D34->place.x) * (1.0f / 6.0f)) * PREVIEW_TILES[i].alpha);
                        if (dword_778D34->centre.y != dword_778D34->place.y)
                            PREVIEW_TILES[i].alpha = (int)((absBits(dword_778D34->centre.y - dword_778D34->place.y) * (1.0f / 5.0f)) * PREVIEW_TILES[i].alpha);
                        if (dword_778D34->centre.z != dword_778D34->place.z)
                            PREVIEW_TILES[i].alpha = (int)((absBits(dword_778D34->centre.z - dword_778D34->place.z) * (1.0f / 6.0f)) * PREVIEW_TILES[i].alpha);
                    }
                }
            }
        } else {
            for (i = 0; i < dword_778D34->numTiles; i++) {
                if (PREVIEW_TILES[i].alpha > 100)
                    PREVIEW_TILES[i].alpha = 127;
                else if (PREVIEW_TILES[i].alpha > 40)
                    PREVIEW_TILES[i].alpha = 64;
                else
                    PREVIEW_TILES[i].alpha = 0;
            }
        }
        if (dword_778D34->numTiles > 1)
            qsort(PREVIEW_TILES, dword_778D34->numTiles, sizeof(PreviewTile), sub_32D780);
    } else if (dword_778D34->shape >= 0) {
        float down = 0.0f - dword_783F40[dword_778D34->shape]->height;
        Prop *model;

        offset.x = 0.0f;
        offset.y = down;
        offset.z = 0.0f;
        prop->pos.x += offset.x;
        prop->pos.y += offset.y;
        prop->pos.z += offset.z;
        prop->unk032 = 1;
        prop->flags |= 1;
        prop->room |= 1;
        sub_153440(matrix, dword_778D34->angle * DEGREES);
        sub_153650(prop->obj->mtx, matrix);
        model = dword_7844A8->setModels[dword_529510[dword_778D34->shape].unk10 - 1];
        sub_153550(matrix, 0.0f - model->centre.x, 0.0f, 0.0f - model->centre.z);
        sub_153650(prop->obj->mtx, matrix);
        if (dword_783F40[dword_778D34->shape]->flags & 1) {
            prop->flags |= 0x20000000;
            sub_153240(matrix);
            sub_153600(matrix, -1.0f, 1.0f, 1.0f);
            sub_153650(prop->obj->mtx, matrix);
            sub_153240(matrix);
            matSetPosition(matrix, -dword_783F40[dword_778D34->shape]->width * 6.0f, 0.0f, 0.0f);
            sub_153650(prop->obj->mtx, matrix);
        }
    } else {
        prop->unk032 = 1;
        prop->flags |= 1;
        prop->room |= 1;
        if (sub_2F7DC0(dword_778D34->item)) {
            prop->heading = dword_778D34->angle;
            prop->pos.x = 0.0f;
            prop->pos.y = 0.0f;
            prop->pos.z = 0.0f;
            sub_153240(matrix);
            sub_1534E0(matrix, 0.0f - prop->centre.x, 0.0f, 0.0f - prop->centre.z, prop->heading * DEGREES);
            matTransformPoint(matrix, &prop->pos);
        } else {
            if (prop->modelNum == 1969) {
                float turn[16];
                Vec3 middle, at;
                Vec3 *point = FIELD(Vec3 *, (char *)prop->obj->model + (0 - prop->obj->model->numParts) * 200, 120);

                middle.x = point->x;
                middle.y = point->y;
                middle.z = point->z;
                matFromEuler(turn, prop->unk0C0 * DEGREES, prop->heading * DEGREES, prop->unk0C8 * DEGREES);
                matRotateVec(turn, &middle);
                at.x = middle.x + prop->pos.x;
                at.z = middle.z + prop->pos.z;
                prop->pos.x = 0.0f;
                prop->pos.y = 0.0f;
                prop->pos.z = 0.0f;
                sub_153240(matrix);
                sub_1534E0(matrix, 0.0f - at.x, 0.0f, 0.0f - at.z, prop->heading * DEGREES);
                matTransformPoint(matrix, &prop->pos);
                prop->heading = dword_778D34->angle;
            } else if (prop->modelNum == 2171 || prop->modelNum == 2182 || prop->modelNum == 2173 || prop->modelNum == 2184 || prop->modelNum == 2175 || prop->modelNum == 2186
                    || prop->modelNum == 2177 || prop->modelNum == 2188 || prop->modelNum == 2179 || prop->modelNum == 2190 || prop->modelNum == 2181 || prop->modelNum == 2192) {
                sub_1534E0(matrix, 0.0f, 0.75f, 0.0f, prop->heading * DEGREES);
                matTransformPoint(matrix, &prop->pos);
                prop->heading = dword_778D34->angle;
                if (PREVIEW_PROP2) {
                    Prop *second = PREVIEW_PROP2;

                    PREVIEW_PROP2->flags |= 8;
                    PREVIEW_PROP2->pos.x = 0.0f;
                    PREVIEW_PROP2->pos.y = 0.0f;
                    PREVIEW_PROP2->pos.z = 0.0f;
                    sub_1534E0(matrix, 0.0f, 0.75f, 0.0f, second->heading * DEGREES);
                    matTransformPoint(matrix, &PREVIEW_PROP2->pos);
                    PREVIEW_PROP2->heading = dword_778D34->angle;
                }
            } else
                prop->heading = dword_778D34->angle;
        }
    }
    if (dword_778D34->shape >= 0 && (dword_778D34->flags & 0x10)) {
        TileShape *shape = dword_783F40[dword_778D34->shape];
        int i, n = 0;
        float turn[16];
        Vec3 back;

        sub_153440(turn, dword_778D34->angle * DEGREES);
        back.x = 0.0f - dword_7844A8->setModels[dword_529510[dword_778D34->shape].unk10 - 1]->centre.x;
        back.y = 0.0f;
        back.z = 0.0f - dword_7844A8->setModels[dword_529510[dword_778D34->shape].unk10 - 1]->centre.z;
        offset.x = back.x + offset.x;
        offset.y = back.y + offset.y;
        offset.z = back.z + offset.z;
        if (!TILE_MODEL(0))
            sub_32CFE0(dword_778D34->shape);
        for (i = 0; i < shape->numLinks; i++) {
            TileLink *link = &shape->links[i];
            if (link->kind <= 4 && link->unk05 != 2) {
                sub_32CE50(link, &offset, n, turn);
                n++;
            }
        }
    }
    if (prop->modelNum == 1953) {
        dword_7B0D00.pos.x = 0.0f;
        dword_7B0D00.pos.y = SINE(dword_778D34->pitch * DEGREES) * dword_778D34->distance + 1000.0f;
        dword_7B0D00.pos.z = COSINE(dword_778D34->pitch * DEGREES) * dword_778D34->distance;
        dword_7B0D00.at.x = 0.0f;
        dword_7B0D00.at.y = 1000.0f;
        dword_7B0D00.at.z = 0.0f;
    } else if (dword_778D34->shape2 <= -1) {
        if (dword_778D34->item > -1) {
            Vec3 colour;
            int r, g, b;

            if (word_524F58[dword_778D34->item].flags & 6)
                sub_32D720(0x7F7F7F7F, &colour);
            else
                sub_32D720(word_524F58[dword_778D34->item].unk04, &colour);
            b = (int)colour.z;
            g = (int)colour.y;
            r = (int)colour.x;
            objSetFade(prop->obj, 1.0f, r, g, b);
            if (PREVIEW_PROP2)
                objSetFade(PREVIEW_PROP2->obj, 1.0f, r, g, b);
        }
        dword_7B0D00.pos.x = 0.0f;
        dword_7B0D00.pos.y = SINE(dword_778D34->pitch * DEGREES) * dword_778D34->distance;
        dword_7B0D00.pos.z = COSINE(dword_778D34->pitch * DEGREES) * dword_778D34->distance;
        dword_7B0D00.at.x = 0.0f;
        dword_7B0D00.at.y = 0.0f;
        dword_7B0D00.at.z = 0.0f;
    }
    item = dword_778D34->item;
    if (item != -1)
        sub_32D950(&dword_7B0D00, item);
    else {
        dword_7B0D00.unk18 = 0.0f;
        dword_7B0D00.unk1C = -1.078125f;
    }
}
