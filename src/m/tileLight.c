#include <string.h>
#include <math.h>
#include "editor.h"
#include "menu.h"
#include "system.h"
#include "text.h"
#include "draw.h"
#include "maths.h"
#include "screen.h"
#include "texture.h"
#include "menuadd.h"
#include "storage.h"
#include "icons.h"
#include "maptiles.h"
#include "mapview.h"
#include "gamecalls.h"
#include "mapcalls.h"
#include "menucalls.h"

#define BUTTONS() (menuGetFocused(dword_7BA260[dword_7BA9E0].root)->buttons)
#define RADIANS(degrees) ((degrees) * 0.017453292f)

extern MenuDef off_52DFE0[1], off_52DFF0[1];

extern float flt_783B80[3];             /* hue, saturation, value of the colour being edited */
static float flt_762F84[3];              /* the same in red, green and blue */
extern MenuDef off_52E000[1];


extern Colours   dword_52DEE0;          /* default palette */
static TileLight *dword_762F7C;
extern MenuDef off_52E020[1], off_52E030[], off_52E040[1];

void  sub_311900(int);
void  groupPickTiles(void);
void  sub_31A330(Menu *menu);
void  sub_2F7AB0(void);

void floatRangeWiden(float *lo, float *hi)
{
    float a = *lo;
    float b = *hi;

    *lo = a > -5.0f ? -5.0f : a;
    *hi = b < 5.0f ? 5.0f : b;
}

void tileLightInit(TileLight *light, int useCurrent)
{
    light->colour = useCurrent ? sub_3118F0() : 0;
    light->unk04 = 0;
    light->unk08 = 0;
    light->unk0C = 0.25f;
    light->unk10 = 0.0f;
    light->flags = 7;
}

static __inline float tableSin(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

static __inline float tableCos(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[((int)(x + 0.5f) + 512) & 0x7FF];
}


/* palette colour, doubled, with full alpha */
unsigned int lightColourGet(int i)
{
    return ((dword_783A80.c[i] & 0xFF7F7F00) << 1) + 0xFF;
}

unsigned char lightColourFind(int rgba)
{
    int i;

    for (i = 0; i < 64; i++)
        if ((dword_783A80.c[i] & 0xFFFFFF00) == (rgba & 0xFFFFFF00))
            return i;
    return 0;
}

void lightMenuApply(Menu *item)
{
    if (dword_7844A8->selTile && item->def != off_52E020 && item->def != off_52E030 && item->def != off_52E040) {
        sub_2FAFA0();
        sub_2F7AB0();
    } else {
        sub_7A7A0(item);
    }
}

/* The colour wheel, with a mark at the colour being edited */
void sub_319550(Menu *menu, MenuItem *item, Rect *rect)
{
    Corner corners[98];
    int *p = (int *)corners;
    float cx = (rect->x0 + rect->x1) * 0.5f;
    float cy = (rect->y0 + rect->y1) * 0.5f;
    float rx = (rect->x1 - rect->x0) * 0.5f;
    float ry = (rect->y1 - rect->y0) * 0.5f;
    float angle;
    float hsv[3];
    float c, s;
    int i;

    if (rx > ry)
        rx = ry;
    else
        ry = rx;
    angle = 0.0f;
    for (i = 0; i <= 48; i++) {
        float radians = RADIANS(angle);

        c = tableCos(radians);
        s = tableSin(radians);
        if (i == 48) {
            memcpy(p, corners, 2 * sizeof(Corner));
        } else {
            hsv[0] = angle;
            hsv[1] = 1.0f;
            hsv[2] = 1.0f;
            *p++ = 0x7F7F7F80;
            *p++ = (int)cx;
            *p++ = (int)cy;
            *p++ = sub_154B50(hsv);
            *p++ = (int)(c * rx + cx);
            *p++ = (int)(cy - s * ry);
        }
        angle += 7.5f;
    }
    sub_1B100((int *)corners, 98, 0);
    iconDraw((float)(int)(tableCos(RADIANS(flt_783B80[0])) * flt_783B80[1] * rx + cx), (float)(int)(cy - tableSin(RADIANS(flt_783B80[0])) * flt_783B80[1] * ry), 14, 0x7F7F7F80);
}

/* the cursor picks a colour from the wheel */
void sub_3197E0(Menu *menu)
{
    Rect rect;
    float cx, cy, rx, ry, dx, dy, dist;
    float old[3];
    int i;

    sub_71E90(menu, menu->items, &rect);
    cx = (rect.x0 + rect.x1) * 0.5f;
    cy = (rect.y0 + rect.y1) * 0.5f;
    rx = (rect.x1 - rect.x0) * 0.5f;
    ry = (rect.y1 - rect.y0) * 0.5f;
    if (rx > ry)
        rx = ry;
    else
        ry = rx;
    rect.x0 -= 10.0f;
    rect.y0 -= 10.0f;
    rect.x1 += 10.0f;
    rect.y1 += 10.0f;
    if ((menuGetFocused(dword_7BA260[dword_7BA9E0].root)->unkC8 & 0x10) && menuCursorInRect(&rect)) {
        dx = dword_7BA260[dword_7BA9E0].cursorX - cx;
        dy = dword_7BA260[dword_7BA9E0].cursorY - cy;
        dist = (float)(sqrt(dy * dy + dx * dx) * 2.0f / (ry + rx));
        if (dist > 1.0f) {
            sub_71140(tableCos(RADIANS(flt_783B80[0])) * rx + cx, cy - tableSin(RADIANS(flt_783B80[0])) * ry);
            dist = 1.0f;
        }
        flt_783B80[1] = dist;
        flt_783B80[0] = ((float)atan2(dy, -dx) + 3.1415927f) * 57.295776f;
        sub_154990(flt_783B80, flt_762F84);
        for (i = 0; i < menu->unk17C[0]; i++) {
            switch (menu->items[i].id) {
            case 1:
                menuBindPercent(&flt_762F84[0], &menu->items[i]);
                break;
            case 2:
                menuBindPercent(&flt_762F84[1], &menu->items[i]);
                break;
            case 3:
                menuBindPercent(&flt_762F84[2], &menu->items[i]);
                break;
            }
        }
    }
    if (flt_762F84[0] > 1.0f)
        flt_762F84[0] = 1.0f;
    else if (flt_762F84[0] < 0.0f)
        flt_762F84[0] = 0.0f;
    if (flt_762F84[1] > 1.0f)
        flt_762F84[1] = 1.0f;
    else if (flt_762F84[1] < 0.0f)
        flt_762F84[1] = 0.0f;
    if (flt_762F84[2] > 1.0f)
        flt_762F84[2] = 1.0f;
    else if (flt_762F84[2] < 0.0f)
        flt_762F84[2] = 0.0f;
    if (flt_783B80[2] > 1.0f)
        flt_783B80[2] = 1.0f;
    else if (flt_783B80[2] < 0.0f)
        flt_783B80[2] = 0.0f;
    old[0] = flt_783B80[0];
    old[1] = flt_783B80[1];
    old[2] = flt_783B80[2];
    sub_154890(flt_762F84, flt_783B80);
    flt_783B80[2] = old[2];                 /* the brightness stays as it was chosen */
}

void sub_319B20(Menu *menu, MenuItem *item, float *box)
{
    sub_1A2E0(box[0], box[1], box[2], box[3], sub_154B50(flt_783B80));
}

void sub_319B50(Menu *menu)
{
    if (sub_71880(menu, 1)) {
        int old = dword_783A80.c[dword_783A60.colour];

        dword_783A80.c[dword_783A60.colour] = sub_154B50(flt_783B80);
        if (old != dword_783A80.c[dword_783A60.colour])
            showHelp(11);
    }
    sub_7A7A0(menu);
}

/* menu for a colour (guess) */
void sub_319BD0(Menu *menu)
{
    sub_75B70(0x10400, 0, 50.0f, 0, sub_319B50);
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_74A00(1, sub_3D7B0(2744), 0, 0);
    sub_792B0(0, 0, 4, 30.0f, 30.0f, 0, sub_319550);
    sub_79DE0(sub_3D7B0(2706), 1, 0, 0, 0);
    sub_7D680(0, 0.0f, 0, 0, 0);
    menuBindPercent(&flt_762F84[0], sub_71630());
    sub_783D0();
    sub_79DE0(sub_3D7B0(2707), 2, 0, 0, 0);
    sub_7D680(0, 0.0f, 0, 0, 0);
    menuBindPercent(&flt_762F84[1], sub_71630());
    sub_783D0();
    sub_79DE0(sub_3D7B0(2708), 3, 0, 0, 0);
    sub_7D680(0, 0.0f, 0, 0, 0);
    menuBindPercent(&flt_762F84[2], sub_71630());
    sub_783D0();
    sub_79DE0(sub_3D7B0(2709), 4, 0, 0, sub_319B20);
    sub_7D680(0, 0.0f, 0, 0, 0);
    menuBindPercent(&flt_783B80[2], sub_71630());
    sub_783D0();
    sub_77320(dword_7BB1E8, menuTop());
}

/* a field of the palette */
void sub_319DA0(Menu *menu, MenuItem *item, float *rect)
{
    int selected = sub_757E0(item);
    unsigned int alpha = (unsigned int)(menu->alpha * 127.0f);
    int colour = colourScaleAlpha(dword_783A80.c[item->id], menu->alpha);

    if (selected)
        sub_1EFB0((int)rect[0], (int)rect[1], (int)rect[2], (int)rect[3], (alpha & 0xFF) | 0x78787800);
    else
        sub_1EFB0((int)rect[0], (int)rect[1], (int)rect[2], (int)rect[3], alpha & 0xFF);
    sub_1EFB0((int)rect[0] + 1, (int)rect[1] + 1, (int)rect[2] - 1, (int)rect[3] - 1, colour);
}

/* the text beside a picture, in the smaller font when it is too high */
void sub_319E60(Menu *menu, MenuItem *item, Rect *rect)
{
    int id = menu->def == off_52EA48 ? item->id : 3010;
    float x = rect->x0;
    float width = rect->x1 - dword_7BA038 - rect->x0;
    float y = rect->y0;
    int colour, shadow;
    char *text;

    sub_75F60(menu, item, &colour, &shadow);
    textSetFont(sub_70EF0(menu, 0));
    text = textWrap(sub_3D7B0(id), width);
    if (textHeight(text) > rect->y1 - rect->y0) {
        textSetFont(2);
        text = textWrap(sub_3D7B0(id), width);
    }
    sub_41E30(x, y, text, colour, shadow);
}

/* fade the light of the selected tiles in or out */
void lightFadeSelected(int up)
{
    MapTile *tile;
    float step;

    for (tile = dword_78400C; tile; tile = tile->next) {
        if (tile == dword_7844A8->selTile || (tile->flags & 2)) {
            step = 1.0f / 11.0f;
            if (up != 1)
                step = -step;
            tile->light.unk10 += step;
            if (tile->light.unk10 > 1.0f)
                tile->light.unk10 = 1.0f;
            if (tile->light.unk10 < 0.0f)
                tile->light.unk10 = 0.0f;
        }
    }
}

/* the picture for the brightness of the light, 12 steps */
void sub_319FC0(float x0, float y0, float x1, float y1)
{
    float value = (dword_7844A8->selTile ? dword_7844A8->selTile->light.unk10 : dword_783A60.unk10) * 11.0f;
    int up = (int)ceil(value);
    int down = (int)floor(value);
    int step = value - down < up - value ? down : up;

    sub_81CE0(x0, y0, x1, y1, step ? step + 24 : 24, 0x7F7F7F80);
}

void sub_31A070(int unk1, int unk2, float *pos)
{
    sub_319FC0(pos[0], pos[1], dword_7BA038 * 6.25f + pos[0], dword_7BA188 * 7.14f + pos[1]);
}

int tileLightDiffers(TileLight *a, TileLight *b)
{
    return a->colour != b->colour || a->flags != b->flags || a->unk04 != b->unk04 || a->unk08 != b->unk08 ||
           a->unk0C != b->unk0C || a->unk10 != b->unk10;
}

int tileLightColourDiffers(TileLight *a, TileLight *b)
{
    return a->colour != b->colour;
}

/* Does the light of the tile, or of one of the selected tiles, differ? Without a light only the colour counts.
   FORM UNCERTAIN, a named exception of the maintainer against the general rule (docs/STANDARDS.md), no precedent: a question on light with the same call in both arms.
   Shown by the original: light is kept in a saved register (0x31A135) and copied from there (0x31A142); behind that nothing reads the register.
   By our compiler: this question gives the bytes; the same question on colour, or an unread copy of light in the loop, does not.
   SPECULATION: the arms may once have differed, or what told them apart stood in code left out of the retail build. Nothing in the original shows either */
int sub_31A130(MapTile *tile, int colour, TileLight *light, int (*differs)(TileLight *, TileLight *))
{
    int result = 0;
    TileLight *own = &tile->light;
    TileLight *wanted = light;

    if (!light)
        wanted = (TileLight *)&colour;
    if (tile->flags & 2) {
        for (tile = dword_78400C; tile; tile = tile->next) {
            own = &tile->light;
            if (tile->flags & 2) {
                if (light ? differs(own, wanted) : differs(own, wanted)) {
                    result = 1;
                    break;
                }
            }
        }
    } else if (differs(own, wanted)) {
        result = 1;
    }
    return result;
}

static __inline int lightIsChanged(TileLight *light)
{
    return light->colour != sub_3118F0() || light->unk04 || light->unk08 || light->unk0C != 0.25f || light->unk10 != 0.0f || light->flags != 7;
}

/* is the light of the tile, or of one of the selected tiles, not the default one? */
int sub_31A1B0(MapTile *tile)
{
    int result = 0;

    if (tile->flags & 2) {
        for (tile = dword_78400C; tile; tile = tile->next)
            if ((tile->flags & 2) && lightIsChanged(&tile->light)) {
                result = 1;
                break;
            }
    } else if (lightIsChanged(&tile->light)) {
        result = 1;
    }
    return result;
}

/* give every tile the same light colour */
void lightSetAll(Menu *item)
{
    MapTile *tile = dword_78400C;

    if (item)
        sub_311900(dword_783A60.colour);
    for (; tile; tile = tile->next)
        tile->light.colour = sub_3118F0();
    if (item)
        lightMenuApply(item);
}

void lightAskSetAll(Menu *item)
{
    sub_7A080(item, sub_3D7B0(3011), lightSetAll, 0);
    dword_783A60.colour = item->item;
}

/* a colour or a state of the light was chosen */
void sub_31A330(Menu *menu)
{
    if (menu->item > -1 && !(dword_7844A8->flags2 & 0x1000000)) {
        if (menu->def == off_52E020) {
            if (dword_7844A8->selTile)
                dword_7844A8->selTile->light.colour = menu->item;
            else
                dword_783A60.colour = menu->item;
            lightMenuApply(menu);
        }
        if (menu->def == off_52E030) {
            if (dword_7844A8->selTile)
                dword_7844A8->selTile->light.flags = menu->item;
            else
                dword_783A60.flags = menu->item;
            lightMenuApply(menu);
        } else if (menu->def == off_52DFF0) {
            if (dword_7844A8->selTile) {
                MapTile *tile;

                if (sub_31A130(dword_7844A8->selTile, menu->item, 0, tileLightColourDiffers) && !(dword_7844A8->flags & 0x20)) {
                    sub_3370A0(8);
                    dword_7844A8->flags |= 0x20;
                }
                dword_7844A8->selTile->light.colour = menu->item;
                for (tile = dword_78400C; tile; tile = tile->next)
                    if (tile->flags & 2)
                        tile->light.colour = menu->item;
            } else {
                sub_2F79E0(5496);
                dword_783A60.colour = menu->item;
                dword_7844A8->flags2 |= 0x100000;
            }
            sub_2FB090(menu);
        } else if (menu->def == off_52E000) {
            dword_783A60.colour = menu->item;
        } else if (menu->def == off_52E040) {
            lightAskSetAll(menu);
        }
    }
}

void sub_31A4E0(Menu *item)
{
    dword_7844A8->flags2 &= ~0x1000000;
    dword_784010 = 16;
    sub_746D0(item);
}

static void sub_31A500(Menu *menu)
{
    if (menu->def == off_52E040 || menu->def == off_52E020 || menu->def == off_52E030 || menu->def == off_52E000) {
        sub_7A7A0(menu);
    } else if (menu->def == off_52DFF0) {
        sub_31A4E0(menu);
        sub_2FB090(menu);
    }
}

Menu *sub_31A540(Menu *item) { return sub_79B70(item->parent, off_52E040); }
Menu *sub_31A560(Menu *item) { return sub_79B70(item->parent, off_52E020); }
Menu *sub_31A580(Menu *item) { return sub_79B70(item->parent, off_52E030); }

void lightPaletteReset(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        if (dword_783A80.c[i] != dword_52DEE0.c[i]) {
            if (!(dword_7844A8->flags & 0x20)) {
                sub_3370A0(12);
                dword_7844A8->flags |= 0x20;
            }
            break;
        }
    }
    dword_783A80 = dword_52DEE0;
}

void sub_31A600(void)
{
    EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];

    if (group->unk7C == 0) {
        TileLight *light = groupLight(group);

        light->colour = sub_3118F0();
        light->unk0C = 0.25f;
        light->unk04 = 0;
        light->unk08 = 0;
        light->unk10 = 0.0f;
        light->flags = 7;
    }
    dword_7844A8->flags2 |= 0x10000000;
    sub_79B70(dword_7842A8, off_52E000);
}

/* the light of the group is edited: it has one from now on */
void sub_31A690(Menu *menu)
{
    EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];

    dword_7844A8->flags2 &= ~0x10000000;
    tileLightInit(&dword_783A60, 1);
    if (!group->unk7C)
        group->unk7C = 1;
    sub_79B70(dword_7842A8, off_52EA48);
}

static void sub_31A710(Menu *menu)
{
    if (((MenuDef *)menu->parent->unk174)->fill != off_52E030[0].fill)
        dword_783A60 = *groupLight(&dword_7844A8->groups[dword_7844A8->editAction->group]);
}

/* what the buttons do on the map: other things while something is held (guess) */
void sub_31A780(void)
{
    if (dword_7844A8->flags2 & 0x1000000) {
        sub_74A00(2, sub_3D7B0(2676), 0, 0);
        sub_74A00(3, sub_3D7B0(2677), 0, 0);
        sub_74A00(1, sub_3D7B0(2678), 0, 0);
    } else {
        sub_74A00(0, sub_3D7B0(2718), 0, 0);
        sub_74A00(1, sub_3D7B0(2744), 0, 0);
        sub_74A00(2, sub_3D7B0(2823), 0, 0);
        sub_74A00(3, sub_3D7B0(2675), 0, 0);
    }
}

int lightEditSelected(void)
{
    if (dword_7844A8->selTile && (dword_7844A8->flags2 & 0x4000000))
        dword_783A60 = dword_7844A8->selTile->light;
    return dword_7844A8->selTile != 0;
}

Menu *sub_31A8C0(Menu *item)
{
    return sub_7A270(item, sub_3D7B0(2507), 0);
}

void sub_31A8E0(TileLight *light)
{
    sub_79DE0(sub_3D7B0(2498), 101, 0x4000, 0, 0);
    sub_7D4D0(0x4000, 0.0f);
    menuAddOption((int)sub_3D7B0(2499));
    sub_716D0(163);
    menuAddOption((int)sub_3D7B0(2500));
    sub_716D0(164);
    menuAddOption((int)sub_3D7B0(2501));
    sub_716D0(165);
    menuAddOption((int)sub_3D7B0(2502));
    sub_716D0(166);
    menuBindBool(&light->unk04);
    sub_783D0();
}

void sub_31A990(TileLight *light)
{
    sub_79DE0(sub_3D7B0(2503), -1, 0, 0, 0);
    sub_7D680(0, 0.0f, 11, (int)sub_3D7B0(2504), (int)sub_3D7B0(2505));
    sub_716D0(167);
    menuBindPercent(&light->unk0C, sub_71630());
    sub_783D0();
}

void sub_31AA00(TileLight *light)
{
    sub_79DE0(sub_3D7B0(2506), -1, 0, 0, 0);
    sub_78320(0, 0, 2);
    sub_792B0(0, 0, 4, 7.0f, 7.0f, 0, sub_31A070);
    sub_792B0(0, 0, 0, 0.0f, 7.0f, 0, 0);
    sub_7D680(0, 0.0f, 11, 0, 0);
    sub_716D0(168);
    menuBindPercent(&light->unk10, sub_71630());
    sub_78380();
    sub_783D0();
}

/* keep a copy of a light, to see later whether it was changed */
void tileLightClone(TileLight *src)
{
    dword_762F7C = memAlloc(sizeof(TileLight), 0);
    *dword_762F7C = *src;
}

void sub_31AAE0(Menu *menu)
{
    memFree(dword_762F7C);
    if (!(dword_762F7C->colour == dword_783A60.colour && dword_762F7C->flags == dword_783A60.flags && dword_762F7C->unk04 == dword_783A60.unk04
          && dword_762F7C->unk08 == dword_783A60.unk08 && dword_762F7C->unk0C == dword_783A60.unk0C && dword_762F7C->unk10 == dword_783A60.unk10))
        showHelp(10);
    sub_2FB3C0(menu);
}

/* menu for the light of the selected tile */
void sub_31AB80(Menu *menu)
{
    TileLight *light = &dword_7844A8->selTile->light;

    sub_75B70(0x8400, 0, 50.0f, 0, sub_2FB3C0);
    menu->unk218 = 1;
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_79DE0(sub_3D7B0(2506), -1, 0, 0, 0);
    sub_7D680(0, 0.0f, 0, 0, 0);
    menuBindPercent(&light->unk10, sub_71630());
    sub_783D0();
    sub_79DE0(sub_3D7B0(2503), -1, 0, 0, 0);
    sub_7D680(0, 0.0f, 0, (int)sub_3D7B0(2504), (int)sub_3D7B0(2505));
    menuBindPercent(&light->unk0C, sub_71630());
    sub_783D0();
    sub_784A0(2.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_2FB3C0, 0);
    sub_75E70();
    sub_77320(dword_7BB1E8, 90.5f - menu->unk68);
}

/* the 64 colours of the palette and a line below them */
void sub_31ACD0(void *callback, int id, int text)
{
    int i;

    sub_79460(sub_3D7B0(2490), -1, 0, 0, 0);
    sub_795B0(1.0f);
    sub_78320(1, 1, 8);
    for (i = 0; i < 64; i++) {
        sub_792B0(0, i, 0, 4.65f, 4.65f, sub_31A330, sub_319DA0);
        sub_716D0(161);
    }
    sub_78380();
    sub_795B0(1.0f);
    sub_79D60(sub_3D7B0(text), id, 0x800, 3.0f, callback, 0);
    sub_716D0(162);
    sub_783D0();
}

/* the light an item of the menu stands for */
void sub_31AD90(Menu *menu, MenuItem *item, float *rect)
{
    void *callback = (void *)item->unk38;
    TileLight light;
    unsigned int colour = 0;

    if (callback == (void *)groupPickTiles) {
        TileLight none = { 0, 0, 0, 0, 0.0f };

        light = none;
    } else if (callback == (void *)sub_31A600 && dword_7844A8->editAction) {
        EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];

        light = *groupLight(group);
    } else if (callback == (void *)sub_31A540) {
        tileLightInit(&light, 1);
    } else if ((callback == (void *)sub_31A580 || callback == (void *)sub_31A8C0 || callback == (void *)sub_31A560)
               && (dword_7844A8->selTile || dword_7844A8->editAction)) {
        EditorGroup *group = 0;

        if (dword_7844A8->editAction)
            group = &dword_7844A8->groups[dword_7844A8->editAction->group];
        if (callback == (void *)sub_31A560)
            colour = dword_783A80.c[dword_7844A8->selTile ? dword_7844A8->selTile->light.colour : groupLight(group)->colour];
        else
            colour = dword_783A80.c[dword_7844A8->selTile ? (unsigned char)dword_7844A8->selTile->light.flags : (unsigned char)groupLight(group)->flags];
    } else {
        light = dword_783A60;
    }
    if (!colour)
        colour = sub_30A2D0(&light);
    sub_315E50(menu->alpha, sub_757E0(item), rect, sub_81C10(39), colour, 0x0A0A0A20, 0);
}

/* the second colour can be chosen only when the first line is not "none" */
static __inline void lightSecondColour(Menu *menu)
{
    if (sub_75580(menu, 101)) {
        MenuItem *mode = menuFindItem(menu, 101);
        MenuItem *second = menuFindItem(menu, 102);

        if (second)
            second->unk38 = *mode->setting > 0 ? (int)sub_31A580 : (int)sub_31A8C0;
    }
}

/* buttons on the palette: copy a colour, a row of colours between two, edit one */
void sub_31AF80(Menu *menu)
{
    int isGroup = menu->def == off_52E000;
    int onColour;

    if (menu->list && menu->list->unk50[0] == (int)sub_319DA0) {
        onColour = 1;
        if (dword_7844A8->flags2 & 0x1000000) {
            sub_74910(menu, 2, 0);
            sub_74910(menu, 3, 0);
            sub_74910(menu, 1, 0);
            goto shown;
        }
    } else {
        onColour = 0;
        if (dword_7844A8->flags2 & 0x1000000) {
            sub_74910(menu, 2, 1);
            sub_74910(menu, 3, 1);
            sub_74910(menu, 1, 1);
            goto shown;
        }
    }
    if (onColour) {
            sub_74950(menu, 0, sub_3D7B0(2718));
            sub_74910(menu, 2, 0);
            sub_74910(menu, 3, 0);
    } else {
            sub_74950(menu, 0, sub_3D7B0(2711));
            sub_74910(menu, 2, 1);
            sub_74910(menu, 3, 1);
    }
shown:
    if (dword_7844A8->selTile) {
        Vec3 pos;

        pos.x = dword_7844A8->selTile->x;
        pos.y = dword_7844A8->selTile->y;
        pos.z = dword_7844A8->selTile->z;
        sub_2FEA00(&pos, (MenuItem *)menu, 2, 0);
    }
    if (isGroup)
    {
        EditorGroup *group = &dword_7844A8->groups[dword_7844A8->editAction->group];

        *groupLight(group) = dword_783A60;
    }
    lightSecondColour(menu);
    if (!sub_73DE0(menu))
        return;
    if ((BUTTONS() & 0x20) && !(dword_7844A8->flags2 & 0x1000000) && dword_7844A8->screen != 4)
        sub_31A500(menu);
    if (!onColour)
        return;
    if (dword_7844A8->flags2 & 0x1000000) {
        if (BUTTONS() & 0x20) {
            sub_2F79E0(5495);
            sub_73C80();
            sub_31A4E0(menu);
            return;
        }
        if (menu->item < 64) {
            if (BUTTONS() & 0x40) {
                sub_2F79E0(5498);
                dword_783A80.c[menu->item] = dword_783A80.c[dword_783A60.colour];
                sub_31A4E0(menu);
                return;
            }
            if (BUTTONS() & 0x80) {
                unsigned int from = dword_783A60.colour;
                unsigned int to = menu->item;

                if (to != from) {
                    int first = dword_783A80.c[to > from ? from : to];
                    int last = dword_783A80.c[to > from ? to : from];
                    int x0 = from & 7, y0 = from >> 3;
                    int x1 = to & 7, y1 = to >> 3;
                    int t, width, count, column, i, pos;

                    if (x0 > x1) {
                        t = x1;
                        x1 = x0;
                        x0 = t;
                    }
                    if (y0 > y1) {
                        t = y1;
                        y1 = y0;
                        y0 = t;
                    }
                    width = x1 - x0 + 1;
                    count = (y1 - y0 + 1) * width;
                    column = 0;
                    pos = x0 + y0 * 8;
                    for (i = 0; i < count; i++) {
                        if (column == width) {
                            column = 0;
                            pos += 8 - width;
                        }
                        dword_783A80.c[pos] = sub_154C50(last, first, (float)i / (float)(count - 1));
                        pos++;
                        column++;
                    }
                    if (!(dword_7844A8->flags & 0x20)) {
                        sub_3370A0(11);
                        dword_7844A8->flags |= 0x20;
                    }
                    sub_31A4E0(menu);
                    sub_2F79E0(5670);
                }
            }
        }
    } else if (BUTTONS() & 0x80) {
        dword_783A60.colour = menu->item;
        dword_7844A8->flags2 |= 0x1000000;
        sub_746D0(menu);
        dword_784010 = 15;
        sub_2F79E0(5496);
    } else if (BUTTONS() & 0x40) {
        sub_154BC0(dword_783A80.c[menu->item], flt_783B80);
        sub_154990(flt_783B80, flt_762F84);
        dword_783A60.colour = menu->item;
        sub_79B70(menu->parent, off_52DFE0);
    }
}

/* the light being edited goes to the selected tiles */
void sub_31B490(Menu *menu)
{
    MapTile *tile = dword_78400C;

    lightSecondColour(menu);
    if (dword_7844A8->selTile)
        dword_7844A8->selTile->light = dword_783A60;
    for (; tile; tile = tile->next)
        if (tile->flags & 2)
            tile->light = dword_783A60;
}

void sub_31B560(Menu *menu, int hasText, void *callback, int text)
{
    sub_79460(sub_3D7B0(text), -1, 0, 0, 0);
    sub_78320(0, 0, 2);
    sub_792B0(0, -1, 4, sub_71C60() - 8.6400003f, 10.799999f, 0, hasText ? sub_319E60 : 0);
    sub_792B0(0, 64, 0, 0.0f, 10.799999f, callback, sub_31AD90);
    sub_716D0(46);
    sub_78380();
    sub_783D0();
}

void sub_31B5F0(TileLight *light)
{
    sub_79DE0(sub_3D7B0(2492), -1, 0, 0, 0);
    sub_78320(0, 0, 3);
    sub_792B0(0, 2952, 4, sub_71C60() - 17.280001f, 10.799999f, 0, sub_319E60);
    sub_792B0(0, -1, 0, 8.6400003f, 10.799999f, sub_31A560, sub_31AD90);
    sub_792B0(0, 102, 0, 8.6400003f, 10.799999f, light->unk04 ? sub_31A580 : sub_31A8C0, sub_31AD90);
    sub_78380();
    sub_783D0();
}

void sub_31B6B0(Menu *menu)
{
    lightEditSelected();
    menu->unk218 = 1;
    sub_75B70(0x8400, 0, 50.0f, 0, sub_31AAE0);
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    sub_784A0(3.0f);
    sub_31A8E0(&dword_783A60);
    sub_31A990(&dword_783A60);
    sub_31AA00(&dword_783A60);
    sub_31B5F0(&dword_783A60);
    sub_784A0(3.0f);
    sub_79D60(sub_3D7B0(2910), -1, 0, 2.0f, sub_31AAE0, 0);
    sub_781A0();
    sub_77320(dword_7BB1E8, 9.5f);
}

/* menu with the palette, for the colours or for the light of the whole map */
void sub_31B7D0(Menu *menu)
{
    int all = menu->def == off_52E040;
    int text = all ? 2493 : 2491;
    int level = dword_784020;
    int id = all ? stageUnk0D(level) : -1;
    void *callback = all ? (void *)lightAskSetAll : (void *)lightPaletteReset;

    sub_75B70(0x8400, 0, 50.0f, 0, lightMenuApply);
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_31A780();
    sub_31ACD0(callback, id, text);
    sub_77320(dword_7BB1E8, menuTop());
}

/* the same for one light; with all its settings when it belongs to a group */
void sub_31B8B0(Menu *menu)
{
    int plain = menu->def != off_52E000;
    int text = plain ? 2947 : 3014;
    void *callback = plain ? 0 : sub_31A690;

    if (!plain)
        sub_31A710(menu);
    if (lightEditSelected()) {
        if (dword_7844A8->flags2 & 0x80)
            dword_7844A8->flags2 |= 0x20000000;
        menu->unk218 = 1;
    }
    sub_75B70(0x400, 0, 50.0f, 0, callback);
    sub_71B10(1, 0.5f, 1, 1);
    sub_71C50(0x20000);
    sub_31A780();
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    if (!plain)
        sub_31B560(menu, plain, sub_31A330, text);
    sub_31ACD0(lightPaletteReset, -1, 2491);
    if (!plain) {
        sub_31A8E0(&dword_783A60);
        sub_31A990(&dword_783A60);
        sub_31AA00(&dword_783A60);
        sub_31B5F0(&dword_783A60);
    }
    sub_781A0();
    sub_77320(dword_7BB1E8, menuTop());
}
