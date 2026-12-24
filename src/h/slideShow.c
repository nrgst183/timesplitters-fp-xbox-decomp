/* A board that shows pictures one after the other, two of them loaded at a time (0x365580-0x3660A1) */
#include <string.h>
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "maths.h"
#include "model.h"
#include "pak.h"
#include "rooms.h"
#include "system.h"
#include "texture.h"
#include "weapons.h"
#include "loading.h"

void sub_6D230(void);

/* one of the two pictures in memory, 36 bytes */
typedef struct Slide {
    TexRef ref;                 /* 0x00 */
    char *data;                 /* 0x10 its file is loaded to */
    int   tex;                  /* 0x14 */
    int   stream;               /* 0x18 -1 = none */
    int   number;               /* 0x1C the picture that waits until a stream is free */
    int   state;                /* 0x20 0 nothing to do, 1 waits, 2 is loading */
} Slide;
ASSERT_SIZE(Slide, 36);

/* Prop.data of the board */
typedef struct SlideShow {
    char  pad00[0x10];
    float angle;                /* 0x10 of the texture (guess) */
    char  pad14[0x90];
    float time;                 /* 0xA4 seconds since the last change */
    char  padA8[4];
    int   flags;                /* 0xAC 1 on, 2 changes to the next picture, 4 stopped by a hit, 8 broken */
    char  padB0[0x18];
    int   current;              /* 0xC8 */
    char  padCC[0x24];
    int   count;                /* 0xF0 */
} SlideShow;
ASSERT_OFFSET(SlideShow, current, 0xC8);
ASSERT_OFFSET(SlideShow, count, 0xF0);

#define SLIDE_NAME 45           /* bytes of a name */
#define SECTORS(size) (((size) + 2047) & ~2047)

static Slide dword_76C0B8[2];
static char *dword_76C100[30];
static unsigned int dword_76C178;   /* size of the largest file */
extern int dword_5476A8;            /* texture that the change is drawn into */
extern int dword_78E3C4;

int  streamRead(int id, char *dst, int offset, int size, int late);
int  pakGetSortKeyIn(char *name, int offset, int slot);
void texMakePath(char *dst, char *name);

static void sub_365580(int number, int i, int later)
{
    char path[152];
    unsigned int size;

    texMakePath(path, dword_76C100[number]);
    size = SECTORS(pakFileSize(path));
    if (size > 0) {
        if (later) {
            if (dword_76C0B8[0].stream == -1 && dword_76C0B8[1].stream == -1)
                dword_76C0B8[i].stream = pakGetSortKeyIn(path, 0, dword_78E3C4);
            if (dword_76C0B8[i].stream != -1) {
                streamRead(dword_76C0B8[i].stream, dword_76C0B8[i].data, 0, size, 0);
                dword_76C0B8[i].state = 2;
            } else {
                dword_76C0B8[i].number = number;
                dword_76C0B8[i].state = 1;
            }
        } else {
            pakFileRead(path, dword_76C0B8[i].data, size);
            sub_18A30(dword_76C0B8[i].data, &dword_76C0B8[i].ref, &dword_76C0B8[i].tex);
            dword_76C0B8[i].ref.tex = dword_76C0B8[i].tex;
        }
    }
}

static void sub_3656A0(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        switch (dword_76C0B8[i].state) {
        case 1:
            sub_365580(dword_76C0B8[i].number, i, 1);
            break;
        case 2:
            if (streamIsDone(dword_76C0B8[i].stream)) {
                streamClose(dword_76C0B8[i].stream);
                dword_76C0B8[i].stream = -1;
                sub_18A30(dword_76C0B8[i].data, &dword_76C0B8[i].ref, &dword_76C0B8[i].tex);
                dword_76C0B8[i].ref.tex = dword_76C0B8[i].tex;
                dword_76C0B8[i].state = 0;
            }
            break;
        }
    }
}

/* the names of the pictures are known: as .xbt, and how large the largest is */
void sub_365720(int count)
{
    char path[64];
    int i;

    for (i = 0; i < count; i++) {
        char *name = dword_76C100[i];
        unsigned int size;

        if (!strcmp(name + strlen(name) - 3, "raw")) {
            int length = strlen(name);
            name[length - 3] = 'x';
            name[length - 2] = 'b';
            name[length - 1] = 't';
        }
        texMakePath(path, dword_76C100[i]);
        size = SECTORS(pakFileSize(path));
        if (size > dword_76C178)
            dword_76C178 = size;
    }
    for (i = 0; i < 2; i++) {
        dword_76C0B8[i].data = 0;
        dword_76C0B8[i].tex = dword_76C0B8[i].ref.tex = texGetId(0);
        dword_76C0B8[i].ref.unk04[0] = 'BANK';
        dword_76C0B8[i].ref.unk04[1] = 0;
        dword_76C0B8[i].ref.flags = 0;
        dword_76C0B8[i].stream = -1;
        dword_76C0B8[i].state = 0;
    }
}

/* place for both at the end of the memory for models */
void sub_365820(void)
{
    int size = SECTORS(dword_76C178) * 2;
    char *at = (char *)(((int)blockGetMem() + blockGetSize() + 31 - size) & ~31);
    int i;

    for (i = 0; i < 2; i++) {
        dword_76C0B8[i].data = at;
        at += SECTORS(dword_76C178);
        dword_76C0B8[i].tex = dword_76C0B8[i].ref.tex = texGetId(0);
        dword_76C0B8[i].ref.unk04[0] = 'BANK';
        dword_76C0B8[i].ref.unk04[1] = 0;
        dword_76C0B8[i].ref.flags = 0;
        dword_76C0B8[i].stream = -1;
        dword_76C0B8[i].state = 0;
        if (i == 0)
            sub_365580(0, 0, 1);
    }
}

static void sub_3658E0(int i)
{
    int tex = dword_76C0B8[i].tex;

    if (tex != texGetId(0))
        texRelease(tex);
    dword_76C0B8[i].tex = texGetId(0);
}

void sub_365920(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        int tex;

        if (dword_76C0B8[i].state) {
            streamClose(dword_76C0B8[i].stream);
            dword_76C0B8[i].stream = -1;
            dword_76C0B8[i].state = 0;
        }
        tex = dword_76C0B8[i].tex;
        if (tex != texGetId(0))
            texRelease(tex);
        dword_76C0B8[i].tex = texGetId(0);
    }
}

void sub_365980(void)
{
    sub_18680(256, 256, &dword_5476A8);
}

/* the board is hit */
void sub_3659A0(Damage *hit)
{
    SlideShow *show = hit->target->data;
    RayHit ray;

    rayHitGet(&ray);
    if (ray.part == 0 || ray.part == 2 || ray.part == 3)
        hit->target->health -= hit->amount;
    if (ray.part == 3 || hit->target->health <= 0.0f)
        show->flags |= 8;
    else if (ray.part == 0 || ray.part == 2)
        show->flags |= 4;
}

/* every tick */
void sub_365A20(Prop *prop)
{
    sub_3656A0();
    if (prop->room & 0x80000000) {
        SlideShow *show = prop->data;
        ObjInst *obj = prop->obj;
        Vec3 *centre = &((RoomMesh *)obj->model - obj->model->numParts)->points->pos;
        Vec3 axis = { 0.0f, 1.0f, 0.0f };

        if (show->flags & 8) {
            obj->shownParts = 2;
        } else if (show->flags & 1) {
            float before = show->time;

            if (!(show->flags & 4))
                show->time += (1.0f / dword_4E8CEC) * dword_4E7944;
            prop->obj->shownParts |= 5;
            if (show->flags & 2) {
                if (show->time > 0.35f && show->time < 1.05f)
                    prop->obj->shownParts &= ~4;
                if (show->time >= 0.875f && before < 0.875f) {
                    sub_3658E0(show->current % 2);
                    sub_365580((show->current + 2) % show->count, show->current % 2, 1);
                }
                if (show->time > 1.4f) {
                    show->flags &= ~2;
                    show->current = (show->current + 1) % show->count;
                    show->angle += 0.031415928f;
                    show->time = 0.0f;
                }
            } else if (show->time > 4.0f) {
                show->flags |= 2;
                show->time = 0.0f;
            }
        }
        sub_1536E0(prop->obj->mtx + 32, show->angle, &axis, centre);
    }
}

#define FULL(texture) g_texTable->info[texture].width << 4, g_texTable->info[texture].height << 4

/* the change from one picture to the next, kind 0 fades, 1 rolls the old one up and the new one down */
static void sub_365BF0(int old, int next, int shown, int kind, float part)
{
    if (kind == 0) {
        sub_1ED50(old);
        sub_1F090(0, 0, 256, 256, 0, 0, FULL(old), 0x7F7F7F7F);
        sub_1ED50(next);
        sub_1F090(0, 0, 256, 256, 0, 0, FULL(next), 0x7F7F7F00 | ((int)(part * 127.0f) & 0xFF));
    } else if (kind == 1) {
        sub_1ED50(shown);
        sub_1F090(0, 0, 256, 256, 0, 0, FULL(shown), 0x7F7F7F7F);
        if (part >= 0.55f) {
            float y = (1.0f - (part - 0.55f) * (1.0f / 0.45f)) * 306.0f;

            sub_1ED50(next);
            sub_1F090(0, (int)(0.0f - y), 256, (int)(256.0f - y), 0, 0, FULL(next), 0x7F7F7F5F);
            sub_1ED50(texGetId(0));
            sub_1F090(0, (int)(256.0f - y), 256, (int)(256.0f - y + 50.0f), 0, 0, FULL(old), 0x5F);
        } else if (part <= 0.45f) {
            float down = part * (1.0f / 0.45f);
            float y = down * 306.0f;

            sub_1ED50(old);
            sub_1F090(0, (int)(0.0f - y), 256, (int)(256.0f - y), 0, 0, FULL(old), 0x7F7F7F5F);
            sub_1ED50(texGetId(0));
            sub_1F090(0, (int)(256.0f - y), 256, (int)(256.0f - y + 50.0f), 0, 0, FULL(old), 0x5F);
        }
    }
}

void sub_365EA0(void)
{
    sub_6D230();
    sub_365820();
}

/* before it is drawn: the texture of its sixth part */
void sub_365EB0(Prop *prop)
{
    ObjPartTex *tex = objMakePartTex(prop->obj);
    SlideShow *show = prop->data;
    int texture;

    if ((show->flags & 2) && !(show->flags & 8)) {
        int filter, old, blend;

        sub_1A010(0, 0, 256, 256);
        filter = sub_19D70(1);
        old = sub_1ED60(2);
        blend = sub_19650(0);
        sub_1EFB0(0, 0, 256, 256, 127);
        sub_1ED60(1);
        sub_365BF0(dword_76C0B8[show->current % 2].tex, dword_76C0B8[(show->current + 1) % 2].tex, tex[5].a, 1, show->time * (1.0f / 1.4f));
        sub_18950(dword_5476A8);
        sub_1A0D0(15, 0, 0, 256, 256, 0);
        sub_1ED60(old);
        sub_19650(blend);
        sub_19D70(filter);
        texture = dword_5476A8;
    } else
        texture = dword_76C0B8[show->current % 2].tex;
    if (!(show->flags & 8))
        tex[5].a = texture;
}

void sub_366000(Prop *prop, char *names, int count)
{
    SlideShow *show = prop->data;
    int i;

    for (i = 0; i < count; i++)
        dword_76C100[i] = names + i * SLIDE_NAME;
    show->count = count;
    show->current = 0;
    show->time = 0.0f;
    show->flags = 1;
    sub_A5CE0(prop, 8, sub_365EB0);
    sub_A5CE0(prop, 3, sub_365A20);
    sub_A5CE0(prop, 12, sub_365920);
    sub_9E720(prop, sub_3659A0);
    prop->health = 1.0f;
    sub_365720(count);
}
