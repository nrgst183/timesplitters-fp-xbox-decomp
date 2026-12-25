/* text overlays placed in the world, and the credits timers */
#include <math.h>
#include <string.h>
#include "draw.h"
#include "sound.h"
#include "effects.h"
#include "texture.h"
#include "game.h"
#include "maths.h"
#include "actors.h"
#include "random.h"
#include "model.h"
#include "rooms.h"
#include "text.h"
#include "system.h"
#include "screen.h"
#include "propparts.h"
#include "drawcalls.h"
#include "animcalls.h"
#include "propcalls.h"
#include "drawstate.h"
#include "chrcalls.h"
#include "worldcalls.h"
#include "gamecalls.h"
#include "vertexPut.h"

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define DEGREES(a) ((a) * 57.295776f)
#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }
#define SWAP_COLOUR(c) (((((c) & 0xFF0000) | ((c) >> 16)) >> 8) | ((((c) & 0xFF00) | ((c) << 16)) << 8))

typedef struct OverlayPreset {      /* 0x2C */
    int   unk00, unk04;             /* 0x00 TextOverlay.id: 1 and 3 stand upright, 0 faces the view */
    float unk08[3];                 /* 0x08 */
    float unk14;                    /* 0x14 */
    int   unk18;
    float duration;                 /* 0x1C */
    float unk20;                    /* 0x20 seconds that it stays, 0 = always */
    float unk24;                    /* 0x24 and to fade out */
    float unk28;                    /* 0x28 */
} OverlayPreset;

static int   dword_766790;          /* overlays in use */
extern OverlayPreset unk_535238[];
/* a line of the credits(?), 28 bytes at dword_52F330 */
typedef struct CreditLine {
    int   height;                   /* 0x00 or the font */
    int   colour;                   /* 0x04 */
    int   fades;                    /* 0x08 */
    int   kind;                     /* 0x0C 0 counts for the height, 1 left, 2 middle, 3 right, 4 ends a page, -1 all of them */
    short text;                     /* 0x10 */
    short unk12;
    float unk14, unk18;             /* 0x14 seconds of the page, in its last line */
} CreditLine;
ASSERT_SIZE(CreditLine, 28);

extern CreditLine dword_52F330[867];             /* kind -1 is the last */
int   dword_7789E0;          /* height of the page */
extern float dword_7789E8, dword_7789EC, dword_7789F0;
extern TextOverlay dword_765FC8[3];
extern struct { float x, y; } dword_7666F0[20];     /* a circle */
extern int   dword_7666E8[2];       /* their flag 0x800000 before */
extern unsigned int dword_765E50[2];    /* ids of Props that are hidden while mode 1 lasts */
static int   dword_765F34, dword_765FC4;
static int   dword_765F38;
extern TextOverlay *dword_765E58;   /* drawn by sub_344400 */
extern CutsceneActor *dword_765E5C[2];
extern float dword_7789DC, dword_7789E4;
int   dword_7789F4;
extern float dword_7669FC;
extern int   dword_7669F0, dword_7669F4, dword_7669F8;
/* props that a sight marks, sub_344B40 */
typedef struct SeenProp { unsigned int id; int unk04, unk08; } SeenProp;
extern SeenProp unk_766798[];
extern unsigned char byte_535234;

void sub_341980(TextOverlay *, int, int, float);
void sub_A1FA0(Prop *prop, Vec4 *corners);      /* of its box */
unsigned int sub_19CC0(int);
int  sub_18060(int kind, void *key, int index, float x, float y, float depth);
void sub_FA190(int count, int size, int flag, float x0, float y0, float x1, float y1, float dx0, float dy0, float dx1, float dy1, int colour);
extern ParticleDef dword_765F40;
extern EmitterDef dword_765E68;
/* half width and half height of three outlines, by TextOverlay.id */
typedef struct OverlayShape { float x[4], y[4]; } OverlayShape;
extern OverlayShape dword_5352E8[];
void sub_341280(void);

void sub_341630(void)
{
    dword_7789DC = 0.0f;
    dword_7789F4 = 0;
    dword_7789E4 = 0.0f;
}

/* the page of the credits that is shown, and when the next one comes */
void sub_341150(void)
{
    int i = dword_7789F4;

    while (dword_52F330[i].kind != 4)
        i++;
    dword_7789DC += dword_4E794C / dword_4E8CEC;
    if (dword_7789DC > dword_52F330[i].unk14 + dword_52F330[i].unk18 + 7.68f) {
        dword_7789DC = 0.0f;
        dword_7789F4 = i + 1;
        if (dword_52F330[dword_7789F4].kind == -1)
            dword_7789F4 = 0;
    }
    dword_7789E0 = 0;
    for (i = dword_7789F4; dword_52F330[i].kind != 4; i++)
        if (dword_52F330[i].kind == 0)
            dword_7789E0 += dword_52F330[i].height;
    dword_7789EC = dword_52F330[i].unk14;
    dword_7789E8 = dword_52F330[i].unk18;
    dword_7789F0 = (float)(dword_7E71C8->height / 2 - dword_7789E0 / 2);
}

void sub_341650(void)
{
    dword_7789E4 += (1.0f / dword_4E8CEC) * dword_4E794C;
    sub_341150();
}

static __inline float turnToAngle(float turn)
{
    float angle = turn * 6.2831855f;

    return angle;
}

/* place of an angle in the sine table */
static __inline int tableIndex(float angle)
{
    angle *= 325.94931f;
    return (int)(angle + 0.5f);
}

static __inline float tableCos(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[((int)(angle + 0.5f) + 512) & 2047];
}

static __inline float tableSin(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[(int)(angle + 0.5f) & 2047];
}

static __inline float wrapped(float x, float n)
{
    return x - (float)floor(x * (1.0f / n)) * n;
}

/* part of the time that a page takes to come */
static __inline float scrolled(float seconds)
{
    float part = seconds * 0.26041669f;

    return part;
}

static __inline float halfTurns(float n)
{
    float angle = n * 3.1415927f;

    return angle;
}

#define SCROLL_IN 3.84f         /* seconds in which a page comes, and goes */

/* the credits: a slowly changing camera, and the lines of the page, which fade in and out.
   NONMATCHING: 17 instructions, ebx and edi exchanged (the kind of the line and its text).
   Differential test, seeds 1, 77, 5303: INCOMPLETE, 4% of the code reached, so it says nothing */
void sub_341280(void)
{
    float shade = 0.0f;
    int x = 0;
    float a, left;
    int i, b, c, y;
    float shown, out, end;
    CameraDef *camera;

    if (dword_7789EC > dword_7789DC)
        return;
    a = wrapped(levelTimerSeconds() * 0.52083337f, 16.0f);
    b = (int)wrapped(levelTimerSeconds() * 0.032552086f, 16.0f);
    c = (int)wrapped(levelTimerSeconds() * 0.52083337f, 8.0f);
    camera = sub_C6100('CRD\0' | (((int)a + b) % 8 + '1'));
    sub_CB450(dword_7B0CC0, camera, 0);
    dword_7B0CC0->fov = (viewGetFov(dword_7B0CC0) - 20.0f) * (c % 4) * 0.33333334f + 20.0f;
    dword_7B0CC0->wantedFov = dword_7B0CC0->fov;
    left = dword_7789DC - dword_7789EC;
    shown = dword_7789E8;
    out = shown + SCROLL_IN;
    end = shown + SCROLL_IN;
    end += SCROLL_IN;
    if (left < SCROLL_IN) {
        float angle = halfTurns(scrolled(left)) - 1.5707964f;

        shade = (tableSin(angle) + 1.0f) * 0.5f;
    } else if (shown > 0.0f && out > left) {
        shade = 1.0f;
    } else if (end > 0.0f) {
        float angle = halfTurns(scrolled(left - out));

        shade = (tableCos(angle) + 1.0f) * 0.5f;
    }
    shade = MAX(MIN(shade, 1.0f), 0.0f);
    sub_19D70(1);
    y = (int)dword_7789F0;
    for (i = dword_7789F4; dword_52F330[i].kind != 4; i++) {
        if (dword_52F330[i].kind == 0) {
            y += dword_52F330[i].height;
        } else {
            char *text;
            int at;

            textSetFont(dword_52F330[i].height);
            text = sub_3D7B0(dword_52F330[i].text);
            switch (dword_52F330[i].kind) {
            case 1:
                x = 64;
                break;
            case 2:
                x = (int)((float)(dword_4E8CF0 / 2) - textWidth(text) * 0.5f);
                break;
            case 3:
                x = (int)((float)(dword_4E8CF0 - 64) - textWidth(text));
                break;
            }
            textHeight(text);
            at = x;
            if (!dword_52F330[i].fades)
                sub_42490(&at, &y, text, dword_52F330[i].colour);
            else
                sub_42190((float)x, (float)y, text, dword_52F330[i].colour, (int)(shade * 128.0f));
        }
    }
}

void sub_341690(void)
{
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_19D70(1);
    sub_19650(0);
    sub_341280();
    sub_F8ED0(byte_535234, 1);
    sub_19D70(1);
    sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, 15);
}

void sub_3417E0(void)
{
    int i;

    for (i = 0; i < 20; i++) {
        float part = i * 0.052631579f;
        float angle = turnToAngle(part);

        dword_7666F0[i].x = tableCos(angle);
        dword_7666F0[i].y = tableSin(angle);
    }
}

/* a new text overlay at a place; 0 when three are in use */
TextOverlay *sub_341850(int id, float *pos, float turn, int unk10, float unk25C)
{
    if (dword_766790 < 3) {
        TextOverlay *overlay;
        int i;

        for (i = 0; i < 3; i++) {
            overlay = &dword_765FC8[i];
            if (overlay->id == -1)
                break;
        }
        if (i < 3) {
            memset(overlay, 0, sizeof(TextOverlay));
            overlay->id = id;
            overlay->room = unk10;
            overlay->unk014.x = pos[0];
            overlay->unk014.y = pos[1];
            overlay->unk014.z = pos[2];
            overlay->unk02C.x = pos[0];
            overlay->unk02C.y = pos[1];
            overlay->unk02C.z = pos[2];
            overlay->unk038.x = pos[0];
            overlay->unk038.y = pos[1];
            overlay->unk038.z = pos[2];
            overlay->unk020.x = pos[0];
            overlay->unk020.y = pos[1];
            overlay->unk020.z = pos[2];
            overlay->turn = turn;
            overlay->unk06C = 0.0f;
            overlay->unk070 = 0.0f;
            overlay->mix = 1.0f;
            overlay->prevTexture = -1;
            overlay->texture = -1;
            overlay->preset = -1;
            overlay->sound = -1;
            dword_766790++;
            overlay->state = 0;
            overlay->unk25C = unk25C;
            return overlay;
        }
    }
    return 0;
}

void sub_341940(TextOverlay *overlay)
{
    int sound = overlay->sound;

    dword_766790--;
    overlay->id = -1;
    if (sound >= 0) {
        sub_45460(sound);
        overlay->sound = -1;
    }
}

/* another picture; it is mixed with the one before for a time */
void sub_341980(TextOverlay *overlay, int texture, int colour, float seconds)
{
    if (S32(overlay, 0x78) != texture) {
        S32(overlay, 0x74) = S32(overlay, 0x78);
        S32(overlay, 0x7C) = S32(overlay, 0x80);
        S32(overlay, 0x78) = texture;
        S32(overlay, 0x80) = colour;
        if (seconds > 0.0f) {
            F32(overlay, 0x84) = (F32(overlay, 0x88) / seconds) * (1.0f - F32(overlay, 0x84));
            F32(overlay, 0x88) = seconds;
        } else {
            F32(overlay, 0x84) = 1.0f;
            S32(overlay, 0x74) = texture;
            S32(overlay, 0x7C) = colour;
            F32(overlay, 0x88) = 1.0f;
        }
    }
}

/* a random vertex of a prop: of its first part or of any */
int sub_3416F0(Prop *prop, int first, MeshPlace *place)
{
    ObjModel *model = prop->obj->model;
    RoomMesh *parts = (RoomMesh *)model - model->numParts;
    RoomMesh *mesh;
    ModelSurface *run, *s;
    unsigned int count = 0, part = 0;

    memset(place, 0, sizeof(MeshPlace));
    if (!first)
        part = syncRand() % model->numParts;
    mesh = &parts[part];
    run = mesh->unk60[0];
    for (s = run; s; s++) {
        if (s->last < 0)
            break;
        count++;
    }
    if (count) {
        run += syncRand() % count;
        if (run->count) {
            int vertex = syncRand() % run->count;
            char *at;

            if (model->flags & 0x10)
                at = (char *)mesh->unk00[0][1] + run->first * 8;
            else
                at = (char *)mesh->unk00[0][1] + run->first * 16;
            place->prop = prop;
            place->part = part;
            sub_12D80(&place->pos.x, at, &model->origin.x, model->flags & 0x10, vertex);
            return 1;
        }
    }
    return 0;
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

static __inline float randomBoth(float range)
{
    float r = (sub_153BD0() - 0.5f) * range;

    return r + r;
}

#define SQ(x) ((x) * (x))
#define SUM_SQ(x, y, z) (SQ(x) + SQ(y) + SQ(z))
#define LENGTH(x, y, z) ((float)sqrt(SUM_SQ(x, y, z)))

/* a line of an overlay goes to another place of the room, and sparks fly there
   NONMATCHING: one load behind the call of matRotateVec stands two places later, nothing else. Constants and calls are the same.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (4 to 6 of 360 runs hit a limit), none of the others differs, all of the code executed */
static void sub_341A40(int index, TextOverlay *overlay)
{
    OverlayRay *ray = &overlay->ray[index];
    OverlayShape *shape = &dword_5352E8[overlay->id];

    if (overlay->room > 0 && overlay->room <= g_numRooms && sub_3416F0(g_roomObjs[overlay->room], 1, &ray->place)) {
        float inv = 0.0f;
        float a, b, length, range, step;
        Vec3 dir, side, up, way;
        int i;

        ray->time = 0.0f;
        ray->duration = randomFloat() * 0.5f + 0.5f;
        ray->end.x = ray->place.pos.x;
        ray->end.y = ray->place.pos.y;
        ray->end.z = ray->place.pos.z;
        dir.x = ray->end.x - overlay->unk020.x;
        dir.y = ray->end.y - overlay->unk020.y;
        dir.z = ray->end.z - overlay->unk020.z;
        length = LENGTH(dir.x, dir.y, dir.z);
        if (length > 0.0f)
            inv = 1.0f / length;
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
        if (absf(dir.y) > 0.70710677f) {
            side.x = dir.y * 0.0f - dir.z * 0.0f;
            side.y = dir.z - dir.x * 0.0f;
            side.z = dir.x * 0.0f - dir.y;
        } else {
            side.x = dir.y * 0.0f - dir.z;
            side.y = dir.z * 0.0f - dir.x * 0.0f;
            side.z = dir.x - dir.y * 0.0f;
        }
        up.x = side.y * dir.z - side.z * dir.y;
        up.y = side.z * dir.x - side.x * dir.z;
        up.z = side.x * dir.y - side.y * dir.x;
        way.x = shape->x[0] * dir.x;
        way.y = shape->x[0] * dir.y;
        way.z = shape->x[0] * dir.z;
        ray->start.x = way.x;
        ray->start.y = way.y;
        ray->start.z = way.z;
        if (overlay->id == 1 || overlay->id == 3) {
            Mtx m;
            int turn = tableIndex(turnToAngle(randomFloat()));

            ray->start.x = dword_7A38A0[(turn + 512) & 2047] * shape->x[0];
            ray->start.y = dword_7A38A0[turn & 2047] * shape->y[0];
            ray->start.z = 0.0f;
            sub_153440(&m, overlay->turn * 0.017453292f);
            matRotateVec(&m, &ray->start);
        }
        range = (length - shape->x[0]) * 0.4f;
        step = (length - shape->x[0]) * 0.33f;
        way.x = step * dir.x;
        way.y = step * dir.y;
        way.z = step * dir.z;
        for (i = 0; i < 2; i++) {
            a = randomBoth(range);
            b = randomBoth(range);
            ray->near[i].x = up.x * b + a * side.x + overlay->unk020.x + ray->start.x + way.x;
            ray->near[i].y = (up.y * b + a * side.y + overlay->unk020.y + ray->start.y) + way.y;
            ray->near[i].z = b * up.z + a * side.z + ray->start.z + way.z + overlay->unk020.z;
        }
        step = length * 0.66f;
        way.x = step * dir.x;
        way.y = step * dir.y;
        way.z = step * dir.z;
        for (i = 0; i < 2; i++) {
            a = randomBoth(range);
            b = randomBoth(range);
            ray->far[i].x = up.x * b + a * side.x + overlay->unk020.x + ray->start.x + way.x;
            ray->far[i].y = (up.y * b + a * side.y + overlay->unk020.y + ray->start.y) + way.y;
            ray->far[i].z = b * up.z + a * side.z + ray->start.z + way.z + overlay->unk020.z;
        }
        way.x = dir.x * -0.5f;
        way.y = dir.y * -0.5f;
        way.z = dir.z * -0.5f;
        sub_111AE0(0, &dword_765F40, 0, &ray->end, &way);
    }
}

void sub_341A10(TextOverlay *overlay, float duration)
{
    if (overlay) {
        if (overlay->state != 3)
            overlay->time = 0.0f;
        overlay->state = 3;
        overlay->duration = duration;
    }
}

static __forceinline int viewSeesRoom(int view, int room)
{
    if (view >= g_numViews)
        return 0;
    return g_views[view].roomVisible[room];
}

/* how well each point is seen in each view: up fast, down slowly */
void sub_342F60(TextOverlay *overlay)
{
    int i, j;

    for (i = 0; i < g_numViews; i++) {
        if (viewSeesRoom(i, overlay->room)) {
            for (j = 0; j < 20; j++) {
                if (sub_18000(dword_7B0CC0->num, overlay, j)) {
                    int step = (int)(((1.0f / dword_4E8CEC) * dword_4E794C * 10.0f) * 255.0f);

                    if (overlay->visible[i][j] >= 255 - step)
                        overlay->visible[i][j] = 255;
                    else
                        overlay->visible[i][j] += step;
                } else {
                    int step = (int)(((1.0f / dword_4E8CEC) * dword_4E794C * 2.0f) * 255.0f);

                    if (overlay->visible[i][j] < step)
                        overlay->visible[i][j] = 0;
                    else
                        overlay->visible[i][j] -= step;
                }
            }
        }
    }
}

/* a view that does not see the room: the points go down */
static void sub_343070(TextOverlay *overlay)
{
    int i, j, step;

    if (overlay->unk1DC) {
        step = (int)(((1.0f / dword_4E8CEC) * dword_4E794C * 2.0f) * 255.0f);
        overlay->unk1DC = 0;
        for (i = 0; i < 6; i++) {
            for (j = 0; j < 20; j++) {
                if (overlay->visible[i][j]) {
                    overlay->unk1DC = 1;
                    if (overlay->visible[i][j] < step)
                        overlay->visible[i][j] = 0;
                    else
                        overlay->visible[i][j] -= step;
                }
            }
        }
    }
}

void sub_344270(TextOverlay *value)
{
    dword_765E58 = value;
}

/* vertex of the picture of an overlay */
typedef struct OverlayVertex { Vec3 pos; float u, v; } OverlayVertex;

/* the picture of an overlay, a disc of 19 rings that waves. pass 0 a mask without a picture, 1 the picture fading outwards, 2 fading inwards;
   the texture before and the present one are mixed. `extra` is never added: no part lies below 0.
   The loops over the points have counters of their own; with i and k of the loops over the pictures, angle and x change places on the stack (0x342022) */
void sub_341F30(TextOverlay *overlay, int pass)
{
    OverlayVertex grid[19][20];
    OverlayShape *shape = &dword_5352E8[overlay->id];
    float turn1 = turnToAngle(overlay->unk08C);
    float turn2 = turnToAngle(overlay->unk090);
    int count = (pass != 0) + 1;
    int i, j, k, spoke, ring;

    for (spoke = 0; spoke < 19; spoke++) {
        for (ring = 0; ring < 20; ring++) {
            float round = spoke * 0.052631579f;
            float angle = turnToAngle(round);
            float x = (tableCos(angle) * shape->x[0]) * overlay->unk098;
            float y = (tableSin(angle) * overlay->unk098) * shape->y[0];
            float part = ring * 0.052631579f;
            float phase1 = part * 12.566371f + turn1;
            float wave = tableSin(phase1) * 0.2f;
            float phase2 = turnToAngle(part) + turn2;
            float bent = tableCos(phase2) * 0.1f + angle;
            float c = tableCos(bent);
            float s = tableSin(bent);
            float extra = 0.0f;
            OverlayVertex *v = &grid[spoke][ring];
            float size;

            x *= part;
            y *= part;
            if (part < 0.0f) {
                float half = halfTurns(part);

                extra = tableCos(half);
                if (part > 0.8f)
                    extra = (part - 0.8f) * extra * 5.0f;
            }
            size = extra * 0.4f + wave + 1.05f;
            v->pos.x = overlay->up.x * y + overlay->side.x * x + overlay->unk020.x;
            v->pos.y = overlay->up.y * y + overlay->side.y * x + overlay->unk020.y;
            v->pos.z = overlay->up.z * y + overlay->side.z * x + overlay->unk020.z;
            /* the two pairs round the products are a guess: without them the original's mulss at 0x34228B, below, has the field first */
            v->u = ((size * c * part) + 1.0f) * 0.5f;
            v->v = 0.5f - (size * s * part * 0.5f);
        }
    }
    if (pass)
        sub_19D70(1);
    sub_19650(2);
    for (i = 0; i < count; i++) {
        unsigned int colour;
        int texture;
        float alpha;

        if (i) {
            texture = overlay->texture;
            colour = overlay->colour;
            alpha = overlay->mix;
        } else {
            texture = overlay->prevTexture;
            colour = overlay->prevColour;
            alpha = 1.0f - overlay->mix;
        }
        /* set once behind the choice, a guess: with the product in both arms alpha and shade change places with turn1 and turn2 */
        alpha *= overlay->unk09C;
        if (!pass) {
            texture = texGetId(0);
            colour = 0x7F00007F;
            alpha = 1.0f;
        }
        if (texture != -1 && alpha > 0.0f) {
            float shade = (colour & 0xFF) * alpha;

            colour = (colour & 0xFFFFFF00) | (int)shade;
            for (k = 0; k < 19; k++) {
                int next = k + 1;
                unsigned int first = SWAP_COLOUR(colour);
                unsigned int second = first;

                if (pass) {
                    float a = k * 0.052631579f, b = next * 0.052631579f;

                    int alphaA, alphaB;

                    if (pass == 1) {
                        alphaA = (int)((1.0f - a * a) * shade);
                        alphaB = (int)((1.0f - b * b) * shade);
                    } else {
                        alphaA = (int)(a * a * shade);
                        alphaB = (int)(b * b * shade);
                    }
                    first = (first & 0xFFFFFF) | (alphaA << 24);
                    second = (second & 0xFFFFFF) | (alphaB << 24);
                }
                sub_1CD90(2, 146, 0, 40, texture);
                for (j = 0; j < 20; j++) {
                    int at = (unsigned int)j % 19;
                    OverlayVertex *p = &grid[at][k], *q = &grid[at][next];

                    PUT_FLOAT(p->pos.x);
                    PUT_FLOAT(p->pos.y);
                    PUT_FLOAT(p->pos.z);
                    PUT_INT(first);
                    PUT_FLOAT(p->u);
                    PUT_FLOAT(p->v);
                    PUT_FLOAT(q->pos.x);
                    PUT_FLOAT(q->pos.y);
                    PUT_FLOAT(q->pos.z);
                    PUT_INT(second);
                    PUT_FLOAT(q->u);
                    PUT_FLOAT(q->v);
                }
                sub_1D380();
            }
        }
    }
}

/* a light behind the overlay: lines from its edge away from its middle on the screen, by how well each point of the edge is seen
   NONMATCHING: the two factors of the length are exchanged at the left edge (0x3433DF to 0x3433EE) and at the right one (0x343403 to 0x34340F), 12 bytes; all else is the same.
   Guesses: `seen` as a local (with the product written into the call the field is not loaded first, 0x34323C, and the swap of colour goes the other way round, 0x343480),
   and the pairs round the quotients and the products of the edges (without them the ends of the two edges are joined, 12 bytes less).
   Differential test INCOMPLETE with seeds 1, 77 and 5303; on made-up valid records 1,000 runs the same, all of the code (evidence, not a verdict) */
static void sub_343110(TextOverlay *overlay)
{
    OverlayShape *shape = &dword_5352E8[overlay->id];
    int texture = texGetId(650);
    unsigned int none = colourScaleAlpha(0x7F7F7F7F, 0.0f);
    float midX, midY, midDepth;
    int i;

    if (!(worldToScreenF(&overlay->unk020.x, &midX, &midY, &midDepth, 1) & 2)) {
        sub_19D70(1);
        sub_19650(2);
        sub_565D0();
        sub_1CD90(2, 146, 0, 40, texture);
        for (i = 0; i < 20; i++) {
            unsigned int farColour = SWAP_COLOUR(none);      /* in the loop, as `first` in sub_341F30: the original moved it out, i = 0 stands inside it (0x3431AB) */
            float v = i * 0.052631579f;
            float x = (dword_7666F0[i].x * overlay->unk098 * shape->x[0]) * 0.97f;
            float y = (dword_7666F0[i].y * overlay->unk098 * shape->y[0]) * 0.97f;
            float u = (float)(dword_7DE318 % (7 * dword_4E8CEC)) / (float)(7 * dword_4E8CEC);
            float seen = overlay->visible[dword_7B0CC0->num][i] * (1.0f / 255);
            unsigned int colour = colourScaleAlpha(0x7F7F7F7F, overlay->unk09C * seen);
            float atX, atY, atDepth, farX, farY, dx, dy;
            Vec3 at;
            int where;

            at.x = overlay->up.x * y + overlay->side.x * x + overlay->unk020.x;
            at.y = overlay->up.y * y + overlay->side.y * x + overlay->unk020.y;
            at.z = overlay->up.z * y + overlay->side.z * x + overlay->unk020.z;
            where = worldToScreenF(&at.x, &atX, &atY, &atDepth, 1);
            if (!(where & 3))
                sub_18060(dword_7B0CC0->num, overlay, i, atX, atY, atDepth);
            dx = atX - midX;
            dy = atY - midY;
            if (where & 2) {
                farX = dx + atX;
                farY = dy + atY;
            } else {
                if (dy < 0.0f) {
                    farX = dx == 0.0f ? midX : ((dword_7E71C8->y0 - midY) / (dy / dx)) + midX;
                    farY = (float)dword_7E71C8->y0;
                } else {
                    farX = dx == 0.0f ? midX : ((dword_7E71C8->y1 - midY) / (dy / dx)) + midX;
                    farY = (float)dword_7E71C8->y1;
                }
                if (farX < dword_7E71C8->x0) {
                    farX = (float)dword_7E71C8->x0;
                    farY = midY - ((midX - (float)dword_7E71C8->x0) * (dy / dx));
                } else if (farX > dword_7E71C8->x1) {
                    farX = (float)dword_7E71C8->x1;
                    farY = midY - ((midX - (float)dword_7E71C8->x1) * (dy / dx));
                }
            }
            putPos(atX, atY, 0.0f);
            PUT_INT(SWAP_COLOUR(colour));
            putUV(u, v * 4.0f);
            putPos(farX, farY, 0.0f);
            PUT_INT(farColour);
            putUV(u, v * 4.0f);
        }
        sub_1D380();
        sub_56630();
    }
}

/* a point of the plane of an overlay, a to its side and b up */
#define PLACE(v, a, b) { \
    (v).x = overlay->up.x * (b) + overlay->side.x * (a) + overlay->unk020.x; \
    (v).y = overlay->up.y * (b) + overlay->side.y * (a) + overlay->unk020.y; \
    (v).z = overlay->up.z * (b) + overlay->side.z * (a) + overlay->unk020.z; }

/* the ring round an overlay: from its edge inwards, where it is transparent */
static __forceinline void overlayRing1(TextOverlay *overlay)
{
    OverlayShape *shape = &dword_5352E8[overlay->id];
    int texture = texGetId(1);
    float width = shape->x[0] * 0.8f;
    float height = shape->y[0] * 0.8f;
    unsigned int outer = colourScaleAlpha(0x64647F7F, overlay->unk09C);
    unsigned int inner = colourScaleAlpha(0x64647F7F, 0.0f);
    int i;

    sub_1CD90(2, 146, 0, 40, texture);
    for (i = 0; i < 20; i++) {
        float x = dword_7666F0[i].x, y = dword_7666F0[i].y;
        float u = i * 0.052631579f;
        float outX = x * (shape->x[0] * overlay->unk098) * 0.99f;
        float outY = (shape->y[0] * overlay->unk098) * y * 0.99f;
        float inX = overlay->unk098 * x * width * 0.99f;
        float inY = overlay->unk098 * y * height * 0.99f;
        Vec3 out, in;

        PLACE(out, outX, outY);
        PLACE(in, inX, inY);
        putPos(out.x, out.y, out.z);
        PUT_INT(SWAP_COLOUR(outer));
        putUV(u, 0.5f);
        putPos(in.x, in.y, in.z);
        PUT_INT(SWAP_COLOUR(inner));
        putUV(u, 1.0f);
    }
    sub_1D380();
}

/* and outwards */
static __forceinline void overlayRing2(TextOverlay *overlay)
{
    OverlayShape *shape = &dword_5352E8[overlay->id];
    int texture = texGetId(1);
    float width = shape->x[1];
    float height = shape->y[1];
    unsigned int outer = colourScaleAlpha(0x5A647F7F, overlay->unk09C);
    unsigned int inner = colourScaleAlpha(0x5A647F7F, 0.0f);
    int i;

    sub_1CD90(2, 146, 0, 40, texture);
    for (i = 0; i < 20; i++) {
        float x = dword_7666F0[i].x, y = dword_7666F0[i].y;
        float u = i * 0.052631579f;
        float outX = shape->x[0] * overlay->unk098 * x * 0.99f;
        float outY = shape->y[0] * overlay->unk098 * y * 0.99f;
        float inX = overlay->unk098 * x * width * 0.99f;
        float inY = overlay->unk098 * y * height * 0.99f;
        Vec3 out, in;

        PLACE(out, outX, outY);
        PLACE(in, inX, inY);
        putPos(out.x, out.y, out.z);
        PUT_INT(SWAP_COLOUR(outer));
        putUV(u, 0.5f);
        putPos(in.x, in.y, in.z);
        PUT_INT(SWAP_COLOUR(inner));
        putUV(u, 1.0f);
    }
    sub_1D380();
}

/* a third one with a picture that moves */
static __forceinline void overlayRing3(TextOverlay *overlay)
{
    OverlayShape *shape = &dword_5352E8[overlay->id];
    int texture = texGetId(808);
    float width = shape->x[2];
    float height = shape->y[2];
    float turnU = 1.0f - (float)(dword_7DE318 % (10 * dword_4E8CEC)) / (float)(10 * dword_4E8CEC);
    float turnV = 1.0f - (float)(dword_7DE318 % (5 * dword_4E8CEC)) / (float)(5 * dword_4E8CEC);
    unsigned int outer = colourScaleAlpha(0x6E757F0F, overlay->unk09C);
    unsigned int inner = colourScaleAlpha(0x6E757F0F, 0.0f);
    int i;

    sub_1CD90(2, 146, 0, 40, texture);
    for (i = 0; i < 20; i++) {
        float x = dword_7666F0[i].x, y = dword_7666F0[i].y;
        float outX = (x * shape->x[0]) * overlay->unk098 * 0.99f;
        float outY = (y * overlay->unk098) * shape->y[0] * 0.99f;
        float inX = overlay->unk098 * (x * width) * 0.99f;
        float inY = overlay->unk098 * (y * height) * 0.99f;
        float u = i * 0.052631579f + turnU;
        Vec3 out, in;

        PLACE(out, outX, outY);
        PLACE(in, inX, inY);
        putPos(out.x, out.y, out.z);
        PUT_INT(SWAP_COLOUR(outer));
        putUV(u, turnV + 0.8f);
        putPos(in.x, in.y, in.z);
        PUT_INT(SWAP_COLOUR(inner));
        putUV(u, turnV + 2.0f);
    }
    sub_1D380();
}

/* draws an overlay. pass 0 all of it, 1 and 2 only what is behind the picture
   NONMATCHING: the loop of the first ring is aligned and that of the second is not, in the original the other way round, and the order of the factors in two products of the first ring: 9 instructions without places.
   DEGREES is a guess at the original's macro: with the product written out one product of the second ring and the factors of the third come in another order too, 17 instructions.
   The three tests of pass one after the other give the original's order of blocks (the one for 1 and 2 behind the ret). Constants and calls are the same.
   Differential test INCOMPLETE with seeds 1, 77 and 5303 (nothing executed); on made-up valid records 1,000 runs the same, all of the code (evidence, not a verdict) */
static void sub_343550(TextOverlay *overlay, int pass)
{
    int state = sub_19D30();
    int blend = sub_19640();

    if (overlay->id == 0) {
        overlay->up.x = dword_7B0CC0->unk364.x;
        overlay->up.y = dword_7B0CC0->unk364.y;
        overlay->up.z = dword_7B0CC0->unk364.z;
        overlay->side.x = dword_7B0CC0->unk370.x;
        overlay->side.y = dword_7B0CC0->unk370.y;
        overlay->side.z = dword_7B0CC0->unk370.z;
        overlay->front.x = dword_7B0CC0->unk334.x * -1.0f;
        overlay->front.y = dword_7B0CC0->unk334.y * -1.0f;
        overlay->front.z = dword_7B0CC0->unk334.z * -1.0f;
    } else {
        Mtx m;

        overlay->up.x = 0.0f;
        overlay->up.y = 1.0f;
        overlay->up.z = 0.0f;
        overlay->side.x = 1.0f;
        overlay->side.y = 0.0f;
        overlay->side.z = 0.0f;
        overlay->front.x = 0.0f;
        overlay->front.y = 0.0f;
        overlay->front.z = 1.0f;
        if (overlay->id == 3)
            overlay->turn = DEGREES((float)atan2(dword_7B0CC0->unk334.x, dword_7B0CC0->unk334.z));
        sub_153440(&m, overlay->turn * 0.017453292f);
        matRotateVec(&m, &overlay->side);
        matRotateVec(&m, &overlay->front);
    }
    sub_19D70(2);
    sub_19650(2);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    if (pass == 0) {
        overlayRing1(overlay);
        overlayRing2(overlay);
        overlayRing3(overlay);
    }
    if (pass == 1 || pass == 2) {
        if (pass == 1)
            sub_19C60(1);
        sub_1ED60(3);
        sub_19D70(0);
        sub_341F30(overlay, 0);
        sub_19C60(0);
        sub_1ED60(1);
    }
    if (pass == 0) {
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        sub_341F30(overlay, 1);
        sub_1ED60(3);
        sub_341F30(overlay, 2);
        sub_343110(overlay);
        sub_1ED60(1);
        sub_FA190(4, 2, 1, (float)dword_7E71C8->x0, (float)dword_7E71C8->y0, (float)dword_7E71C8->x1, (float)dword_7E71C8->y1, -4.0f, -4.0f, 4.0f, 4.0f,
                  0x7F7F7F00);
        sub_19D70(14);
        sub_1A0D0(8, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0);
    }
    sub_19CC0(state);
    sub_19650(blend);
}

/* the overlays that the view sees */
void sub_344150(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        TextOverlay *overlay = &dword_765FC8[i];

        if (overlay->id != -1 && overlay->state && dword_7B0CC0->roomVisible[overlay->room])
            sub_343550(overlay, 0);
    }
}

/* moves an overlay with all its places */
void sub_3441A0(TextOverlay *overlay, Vec3 *pos)
{
    float x = pos->x - F32(overlay, 0x20);
    float y = pos->y - F32(overlay, 0x24);
    float z = pos->z - F32(overlay, 0x28);

    F32(overlay, 0x20) += x;
    F32(overlay, 0x24) += y;
    F32(overlay, 0x28) += z;
    F32(overlay, 0x14) += x;
    F32(overlay, 0x18) += y;
    F32(overlay, 0x1C) += z;
    F32(overlay, 0x2C) += x;
    F32(overlay, 0x30) += y;
    F32(overlay, 0x34) += z;
    F32(overlay, 0x38) += x;
    F32(overlay, 0x3C) += y;
    F32(overlay, 0x40) += z;
}

void sub_344280(void)
{
    dword_765E58 = 0;
}

void sub_344290(CutsceneActor *actor)
{
    if (dword_765F38 < 2)
        dword_765E5C[dword_765F38++] = actor;
}

/* the Props of a list are taken out for the picture, and put back after it */
void sub_3442B0(void)
{
    int i;

    if (dword_765FC4 == 1) {
        for (i = 0; i < dword_765F34; i++)
            if (dword_765E50[i]) {
                Prop *prop = &g_props[dword_765E50[i] >> 22];

                if (prop->id != dword_765E50[i])
                    dword_765E50[i] = 0;
                else {
                    dword_7666E8[i] = prop->flags & 0x800000;
                    prop->flags |= 0x800000;
                }
            }
        for (i = 0; i < dword_765F38; i++)
            dword_765E5C[i]->flags |= 1;
    }
}

void sub_344350(void)
{
    int i;

    if (dword_765FC4 == 1) {
        for (i = 0; i < dword_765F34; i++)
            if (dword_765E50[i]) {
                Prop *prop = &g_props[dword_765E50[i] >> 22];

                if (prop->id != dword_765E50[i])
                    dword_765E50[i] = 0;
                else {
                    prop->flags &= ~0x800000;
                    prop->flags |= dword_7666E8[i];
                }
            }
        for (i = 0; i < dword_765F38; i++)
            dword_765E5C[i]->flags &= ~1;
    }
}

int sub_3443F0(void)
{
    return dword_765E58 != 0;
}

/* the room without the Props of the lists, the overlay over it, and those Props on top */
void sub_344400(void)
{
    int blend = sub_19640();
    int i;

    dword_765FC4 = 1;
    sub_86C40();
    dword_765FC4 = 0;
    sub_343550(dword_765E58, 1);
    sub_19650(6);
    sub_1ED60(1);
    sub_19D70(0);
    for (i = 0; i < dword_765F34; i++) {
        if (dword_765E50[i]) {
            Prop *prop = &g_props[dword_765E50[i] >> 22];

            if (prop->id != dword_765E50[i])
                dword_765E50[i] = 0;
            else
                sub_A2740(prop, 0);
        }
    }
    if (g_gameFlags & 0x20000200)
        for (i = 0; i < dword_765F38; i++)
            sub_99D50(dword_765E5C[i], 0);
    sub_1A0D0(8, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0);
    sub_19650(blend);
}

/* the definitions of the sparks, and nothing in use */
void sub_344500(void)
{
    dword_766790 = 0;
    dword_765FC8[0].id = -1;
    dword_765FC8[1].id = -1;
    dword_765FC8[2].id = -1;
    emitterDefInit(&dword_765E68, 2, 1, 1, 0.9f, 829, 0, 1.0f);
    sub_111680(0x40507F00, 0x40507F00, 0x14141400, 1.0f, 0.0f, 0.1f, 0.2f);
    sub_111840(0.02f, 0.03f);
    sub_111920(0.02f, 0.5f, 17.0f, 0.0f);
    particleDefInit(&dword_765F40, (int)&dword_765E68, 0, 3, 5.0f, 2.0f, 0.4f);
    sub_111510(0.0f, 0.0f, 16.0f, 0.0f);
    dword_765F34 = 0;
    dword_765F38 = 0;
    dword_765E58 = 0;
    dword_765FC4 = 0;
}

/* NONMATCHING: two instructions swapped. Differential test SAME (seeds 1, 77, 5303) */
void sub_3445E0(TextOverlay *overlay, float duration)
{
    if (overlay && overlay->state != 2) {
        if (overlay->state != 1) {
            overlay->time = 0.0f;
            overlay->unk09C = 1.0f;
            overlay->unk098 = 0.0f;
            memset(overlay->visible, 0, sizeof(overlay->visible));
            overlay->unk1DC = 0;
        }
        overlay->state = 1;
        overlay->duration = duration;
        sub_341980(overlay, texGetId(795), 0x7F7F7F7F, 0.0f);
    }
}

static void sub_344660(TextOverlay *overlay)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    int i;

    overlay->time += dt;
    if (overlay->state == 1) {
        if (overlay->duration > 0.0f)
            overlay->unk098 = MIN(1.0f, overlay->time / overlay->duration);
        if (overlay->time >= overlay->duration) {
            overlay->time = 0.0f;
            overlay->duration = 0.0f;
            overlay->state = 2;
            overlay->unk098 = 1.0f;
        }
    } else if (overlay->state == 3) {
        overlay->unk098 = 1.0f;
        if (overlay->duration > 0.0f) {
            float part = overlay->time / overlay->duration;

            overlay->unk09C = 1.0f - MIN(1.0f, part);
            overlay->unk098 = MIN(1.0f, part) * 0.5f + 1.0f;
        }
        if (overlay->time >= overlay->duration) {
            sub_341940(overlay);
            return;
        }
    }
    if (overlay->prevTexture != overlay->texture && overlay->mixTime > 0.0f) {
        overlay->mix += dt / overlay->mixTime;
        if (overlay->mix >= 1.0f) {
            overlay->mix = 1.0f;
            overlay->prevTexture = overlay->texture;
            overlay->prevColour = overlay->colour;
        }
    }
    if (overlay->texture != -1)
        overlay->shown = MIN(dt * 0.3f + overlay->shown, 1.0f);
    else
        overlay->shown = MAX(overlay->shown - dt * 0.3f, 0.0f);
    if (overlay->unk25C > 0.0f)
        sub_468A0(&overlay->sound, &overlay->unk020, 129, overlay->unk098, overlay->unk25C, 1.0f, 0);
    if (g_roomVisible[overlay->room]) {
        float part;

        overlay->unk06C += dt;
        if (overlay->unk06C >= overlay->unk070) {
            float range = (1.0f - overlay->shown) * 0.025f;

            overlay->unk02C.x = overlay->unk020.x;
            overlay->unk02C.y = overlay->unk020.y;
            overlay->unk02C.z = overlay->unk020.z;
            overlay->unk038.x = ((syncRand() * 2.3283064e-10f - 0.5f) * range) * 2.0f + overlay->unk014.x;
            overlay->unk038.y = ((syncRand() * 2.3283064e-10f - 0.5f) * range) * 2.0f + overlay->unk014.y;
            overlay->unk038.z = ((syncRand() * 2.3283064e-10f - 0.5f) * range) * 2.0f + overlay->unk014.z;
            overlay->unk06C = 0.0f;
            overlay->unk070 = randomFloat() * 0.03f + 0.01f;
        }
        part = overlay->unk06C / overlay->unk070;
        overlay->unk020.x = (overlay->unk038.x - overlay->unk02C.x) * part + overlay->unk02C.x;
        overlay->unk020.y = (overlay->unk038.y - overlay->unk02C.y) * part + overlay->unk02C.y;
        overlay->unk020.z = (overlay->unk038.z - overlay->unk02C.z) * part + overlay->unk02C.z;
        for (i = 0; i < 3; i++) {
            OverlayRay *ray = &overlay->ray[i];

            ray->time += dt;
            if (ray->time >= ray->duration)
                sub_341A40(i, overlay);
            ray->unk64 = sub_157CC0();
        }
        overlay->unk08C -= dt;
        if (overlay->unk08C <= 0.0f)
            overlay->unk08C += 1.0f;
        overlay->unk090 += dt * 0.2f;
        if (overlay->unk090 >= 1.0f)
            overlay->unk090 -= 1.0f;
        sub_342F60(overlay);
    } else {
        sub_343070(overlay);
    }
    if (overlay->preset >= 0) {
        OverlayPreset *p = &unk_535238[overlay->preset];

        if (p->unk20 > 0.0f && overlay->state == 2 && overlay->time >= p->unk20) {
            sub_341A10(overlay, p->unk24);
        }
    }
}

void sub_344A90(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        TextOverlay *overlay = &dword_765FC8[i];

        if (overlay->id != -1 && overlay->state)
            sub_344660(overlay);
    }
}

TextOverlay *sub_344AC0(int preset)
{
    OverlayPreset *p = &unk_535238[preset];
    TextOverlay *overlay = sub_341850(p->unk00, p->unk08, p->unk14, p->unk18, p->unk28);

    overlay->preset = preset;
    sub_3445E0(overlay, p->duration);
    return overlay;
}

void sub_344B10(void)
{
    dword_7669FC = 0.0f;
    dword_7669F0 = -1;
    dword_7669F8 = 0;
    dword_7669F4 = -1;
}

/* the props that can be marked: the kind of model says so, or they are characters or of kind 0x1000 in a game without some rule */
int sub_344B40(SeenProp *list, int max)
{
    int count = 0;
    int i;

    for (i = 0; i < dword_7B4FAC; i++) {
        Prop *prop = &g_props[i];

        if (!(prop->flags & 0x80000000) && ((prop->def->flags & 0x8000000) || (!sub_64D10() && (prop->kind == 8 || prop->kind == 0x1000)))) {
            if ((prop->flags & 1) && (prop->kind == 8 || prop->kind == 0x1000 || prop->health > 0.0f)) {
                list->id = prop->id;
                count++;
                list++;
                if (count == max)
                    return count;
            }
        }
    }
    return count;
}

void sub_344BF0(void)
{
    dword_7669FC = 1.0f;
    if (dword_7669F4 < dword_7DE318) {
        dword_7669F8 = sub_344B40(unk_766798, 50);
        dword_7669F4 = dword_7DE318;
    }
}

/* the props that were seen are drawn in another way: not the player himself, nor one with flag 0x800000 */
void sub_344E20(void)
{
    int i;

    for (i = 0; i < dword_7669F8; i++) {
        if (unk_766798[i].id) {
            Prop *prop = &g_props[unk_766798[i].id >> 22];

            if (prop->id != unk_766798[i].id)
                unk_766798[i].id = 0;
            else if (prop != dword_7B0C7C->prop && !(prop->flags & 0x800000))
                sub_942B0(prop->obj, 8);
        }
    }
    dword_7B0CC0->flags |= 0x8000;
}

/* is any part of the box of a prop on the screen? Kind 2 is not asked for */
int sub_344C30(Prop *prop)
{
    Vec4 corners[8], at[8];
    int behind = 1, out;
    int i;

    sub_A1FA0(prop, corners);
    for (i = 0; i < 8; i++) {
        matTransformPoint4(dword_7B0CC0->mtx20C, (Vec3 *)&corners[i], &at[i]);
        if (at[i].w >= 0.0f)
            behind = 0;
    }
    if (behind)
        return 0;
    out = 1;
    if (prop->kind != 2) {
        /* corners on each side of the screen: before it, level with it, behind it */
        int column[3] = { 0, 0, 0 }, row[3] = { 0, 0, 0 };

        for (i = 0; i < 8; i++) {
            float inv = 0.0f, x, y;
            float w = absf(at[i].w);

            if (w > 0.0f)
                inv = 1.0f / w;
            x = (float)dword_7E71C8->halfWidth * inv * at[i].x + (float)dword_7E71C8->cx;
            y = (float)dword_7E71C8->cy - at[i].y * (float)dword_7E71C8->halfHeight * inv;
            if (x < dword_7E71C8->x0)
                column[0] = 1;
            else if (x > dword_7E71C8->x1)
                column[2] = 1;
            else
                column[1] = 1;
            if (y < dword_7E71C8->y0)
                row[0] = 1;
            else if (y > dword_7E71C8->y1)
                row[2] = 1;
            else
                row[1] = 1;
            if ((column[1] || (column[0] && column[2])) && (row[1] || (row[0] && row[2]))) {
                out = 0;
                break;
            }
        }
    }
    return !out;
}

#define CORNER(x, y, u, v) { \
    PUT_FLOAT(x); \
    PUT_FLOAT(y); \
    PUT_FLOAT(0.001f); \
    PUT_INT(0x7F7F7F7F); \
    PUT_FLOAT(u); \
    PUT_FLOAT(v); }

/* the view through a sight that shows heat(?): grain over the picture, the marked props on it, and the picture made soft through a smaller one */
void sub_344EA0(void)
{
    int x0 = dword_7E71C8->x0, x1 = dword_7E71C8->x1 + 1;
    int y0 = dword_7E71C8->y0, y1 = dword_7E71C8->y1 + 1;
    int clip[4];
    int u, v, i, shift, target;

    if (!dword_4E7944)
        return;
    u = (int)(randomFloat() * 1024.0f);
    v = (int)(randomFloat() * 1024.0f);
    if (byte_7DE455 == 10 && g_numPlayers == 1) {
        y0 += 64;
        y1 -= 64;
    }
    sub_19D70(1);
    sub_19650(0);
    sub_19D70(11);
    sub_1EFB0(x0, y0, x1, y1, 24);
    sub_19FC0(&clip[0], &clip[1], &clip[2], &clip[3]);
    sub_1A010(x0, y0, x1, y1);
    sub_19D70(1);
    for (i = 0; i < dword_7669F8; i++) {
        if (unk_766798[i].id) {
            Prop *prop = &g_props[unk_766798[i].id >> 22];

            if (prop->id != unk_766798[i].id)
                unk_766798[i].id = 0;
            else if (prop != dword_7B0C7C->prop && sub_344C30(prop)) {
                prop->room |= 1 << dword_7B0CC0->num;
                sub_942D0(prop->obj, 8);
                objSetTint(prop->obj, 16, -1, 0, 255);
                objDrawAllPasses(prop->obj);
            }
        }
    }
    sub_19D70(3);
    sub_1ED50(texGetId(822));
    sub_1F090(x0, y0, x1, y1, x0 * 16 + u, y0 * 16 + v, x1 * 16 + u, y1 * 16 + v, 0x7F7F7F12);
    if (byte_7DE455 == 10) {
        target = dword_4E0D74;
        shift = 2;
    } else {
        target = dword_4E0D70;
        shift = 1;
    }
    sub_1EDE0(target, -1);
    sub_19D70(14);
    sub_2A2D0(45);
    dword_6652E0[0] = -6;
    for (i = 0; i < sub_2A360(); i++) {
        sub_2A310(i);
        sub_1CD90(2, 146, 3, 4, -8);
        CORNER((float)(x0 >> shift), (float)(y0 >> shift), (float)x0, (float)y0);
        CORNER((float)(x0 >> shift), (float)(y1 >> shift), (float)x0, (float)y1);
        CORNER((float)(x1 >> shift), (float)(y0 >> shift), (float)x1, (float)y0);
        CORNER((float)(x1 >> shift), (float)(y1 >> shift), (float)x1, (float)y1);
        sub_1D380();
    }
    sub_2A320();
    sub_2A2D0(-1);
    sub_1EDE0(-6, -1);
    sub_2A2D0(44);
    dword_6652E0[0] = target;
    dword_6652E0[1] = texGetId(954);
    for (i = 0; i < sub_2A360(); i++) {
        sub_2A310(i);
        sub_1CD90(2, 146, 3, 4, -8);
        CORNER((float)x0, (float)y0, (float)(x0 >> shift), (float)(y0 >> shift));
        CORNER((float)x0, (float)y1, (float)(x0 >> shift), (float)(y1 >> shift));
        CORNER((float)x1, (float)y0, (float)(x1 >> shift), (float)(y0 >> shift));
        CORNER((float)x1, (float)y1, (float)(x1 >> shift), (float)(y1 >> shift));
        sub_1D380();
    }
    sub_2A320();
    sub_2A2D0(-1);
    sub_1A010(clip[0], clip[1], clip[2], clip[3]);
    sub_1EFB0(x0, 0, x1, y0, 127);
    sub_1EFB0(x0, y1, x1, dword_4E8CF4, 127);
    for (i = 0; i < dword_7669F8; i++) {
        if (unk_766798[i].id) {
            Prop *prop = &g_props[unk_766798[i].id >> 22];

            if (prop->id != unk_766798[i].id)
                unk_766798[i].id = 0;
            else
                sub_8E970(prop->obj);
        }
    }
}

void sub_3456D0(void)
{
    sub_468A0(&dword_7669F0, 0, 3221, dword_7669FC, 50.0f, 1.0f, 0);
    dword_7669FC = -1.0f;
}

/* one of five textures */
int sub_345710(void)
{
    switch (syncRand() % 5) {
    case 0:
        return texGetId(962);
    case 1:
        return texGetId(958);
    case 2:
        return texGetId(959);
    case 3:
        return texGetId(961);
    }
    return texGetId(963);
}
