/* sparks and smoke of what is damaged or carried away (guess), and the glow round lights on the screen; 0x345780 - 0x346368 */
#include "actors.h"
#include "effects.h"
#include "draw.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "screen.h"
#include "text.h"
#include "texture.h"
#include "icons.h"
#include "blast.h"
#include "scenes.h"
#include "drawstate.h"
#include "chrcalls.h"
#include "worldcalls.h"

extern EmitterDef unk_766A00, unk_766B58, unk_766D38, unk_766E90;
void emitterDefCopy(EmitterDef *def, EmitterDef *src);
void particleDefCopy(ParticleDef *def, int id, ParticleDef *src);

extern ParticleDef unk_766AD0, unk_766C28, unk_766CB0, unk_766E08;
extern int dword_535368, dword_53536C;      /* strength of its passes */
int  playerGetViewNum(int controller);
void emitterHandleRelease(Emitter **handle);
int  sub_345710(void);
void debugNull();

#define COLOUR_PART(colour, n) (((unsigned char *)&(colour))[n])
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* something waiting to be drawn into the glow */
typedef struct GlowDraw {
    void (*draw)(int arg);
    int   colour;               /* 0x04 */
    int   arg;                  /* 0x08 */
} GlowDraw;

static GlowDraw dword_766F60[32];
static int dword_7670E0;                    /* how many */
static int dword_7670E4;                    /* colour of the one that is drawn, and its parts */
static float dword_7670E8, dword_7670EC, dword_7670F0;

int sub_345780(Chr *chr)
{
    if (chr && chr->index < g_numPlayers && g_numPlayers <= 1)
        return 0;
    if (sub_D6ED0(chr->unk04A) && !(chr->fx.flags & 0x40000) && chr->type48 != 28 && chr->type48 != 53 && !(chr->def->flags58 & 0x40000))
        return 1;
    return 0;
}

int sub_3457E0(Chr *chr)
{
    if (sub_345780(chr) && !sub_278040(chr))
        return 1;
    return 0;
}

void sub_345810(void)
{
    emitterDefInit(&unk_766A00, 0, 0, 3, 0.3f, 959, 0, 1.0f);
    sub_111680(0x28282800, 0x1E1E1E00, 0x14141400, 1.0f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.1f, 0.0f, 0.3f, 0.0f, 1.0f, 1.0f);
    sub_111860(0.0f, 1.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 0.98f, 0.0f);
    particleDefInit(&unk_766AD0, (int)&unk_766A00, 0, 1, 2.0f, 0.6f, 0.4f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.2f, 0.0f, 50.0f, 0.9f);
    emitterDefInit(&unk_766B58, 0, 0, 3, 1.0f, 959, 0, 1.0f);
    sub_111680(0x3C282800, 0x1E1E1E00, 0x14141400, 1.0f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.4f, 0.3f, 0.7f, 0.4f, 1.0f, 1.0f);
    sub_111860(0.0f, 1.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 2.0f, 0.0f);
    particleDefInit(&unk_766CB0, (int)&unk_766B58, 0, 1, 2.0f, 11.0f, 0.4f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.0f, 0.0f, 10.0f, 0.0f);
    emitterDefCopy(&unk_766D38, &unk_766B58);
    sub_111980(960);
    sub_111680(0xA0A0A00, 0, 0x14141400, 1.0f, 0.0f, 0.1f, 0.1f);
    particleDefCopy(&unk_766C28, (int)&unk_766D38, &unk_766CB0);
    emitterDefInit(&unk_766E90, 0, 0, 3, 0.5f, 959, 0, 1.0f);
    sub_111680(0x50282800, 0x1E1E1E00, 0x14141400, 1.0f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.1f, 0.1f, 0.1f, 0.2f, 1.0f, 1.0f);
    sub_111860(0.0f, 1.0f, 0.0f, 1.0f);
    sub_111920(0.1f, 0.0f, 2.5f, 0.0f);
    particleDefInit(&unk_766E08, (int)&unk_766E90, 0, 1, 2.0f, 2.0f, 0.2f);
    sub_1114D0(1.0f, 0.2f);
    sub_111510(5.0f, 0.0f, 120.0f, 0.15f);
    unk_766E08.rot.x = 1.0f;
    unk_766E08.rot.y = 0.0f;
    unk_766E08.rot.z = 0.0f;
}

/* the last emitter is not drawn for the player it belongs to */
void sub_345B10(Prop *prop)
{
    if (prop && prop->kind == 8 && prop->chr && prop->chr->index < g_numPlayers) {
        int view = playerGetViewNum((int)prop->chr->prop->player);
        if (view >= 0)
            lastEmitterSetPlayerMask(~(1 << view));
    }
}

void sub_345B60(int kind, Prop *prop, Emitter **handle, Vec3 *pos, Vec3 *rot)
{
    ParticleDef *def;

    switch (kind) {
    case 0:
        def = &unk_766AD0;
        break;
    case 1:
        def = &unk_766CB0;
        break;
    case 2:
        def = &unk_766C28;
        break;
    default:
        return;
    }
    sub_111AE0(handle, def, 0, pos, rot);
    sub_345B10(prop);
}

void sub_345BB0(Prop *prop, int part, Vec3 *pos, Vec3 *rot)
{
    Emitter *emitter;

    emitterHandleInit(&emitter);
    sub_111DF0(&emitter, &unk_766E08, prop, part);
    sub_345B10(prop);
    emitterSetFlags2(emitter, 2, 0);
    emitterSetPos(emitter, pos);
    emitterSetRot(emitter, rot);
    emitterHandleRelease(&emitter);
}

int sub_345C60(Vec3 *pos, Vec3 *dir, int room, float size, int flags)
{
    return sub_1128C0(sub_345710(), 1, 0x7F323232, flags, ((syncRand() * 2.3283064e-10f) * 0.9f + 0.3f) * size, 1, room, pos, dir);
}

int sub_345CC0(Prop *prop)
{
    Vec3 pos, dir;
    float size;

    dir.x = 0.0f;
    dir.y = -1.0f;
    dir.z = 0.0f;
    size = (syncRand() * 2.3283064e-10f) * 1.2f + 0.5f;
    pos.x = prop->centre.x + prop->pos.x;
    pos.y = prop->centre.y + prop->pos.y;
    pos.z = prop->centre.z + prop->pos.z;
    pos.x += ((syncRand() * 2.3283064e-10f) - 0.5f) * prop->unk1C0.x * 0.3f;
    pos.y += 0.1f;
    pos.z += ((syncRand() * 2.3283064e-10f) - 0.5f) * prop->unk1C0.z * 0.3f;
    return sub_1128C0(texGetId(957), 1, 0x7F1E1E32, 4, size, 1, prop->roomNum, &pos, &dir);
}

/* blurs a picture in two passes and draws it over the view */
void sub_345E00(int texture, int target, int width, int height, int filter, int colour)
{
    int u = width << 4, v = height << 4;
    int tint = (dword_535368 >> 2) | 0x7F7F7F00;
    unsigned int i;

    for (i = 0; i < 2; i++) {
        int w = (width / 2) >> i;
        int h = (height / 2) >> i;
        int right = MIN((unsigned int)(width / 2), (unsigned int)(w + 1));
        int bottom = MIN((unsigned int)(height / 2), (unsigned int)(h + 1));
        int back = (dword_53536C >> (i + 1)) | 0x7F7F7F00;

        sub_1EDE0(target, 0);
        sub_19D70(14);
        sub_1ED60(2);
        sub_1A010(0, 0, right, bottom);
        debugNull(0);
        sub_1A0D0(15, 0, 0, right, bottom, 0x80000000);
        sub_19D70(24);
        sub_1ED60(1);
        sub_1A010(0, 0, w - 1, h - 1);
        debugNull(1);
        sub_1ED50(texture);
        sub_204F0(0, 0, w, h, 0, 0, u, v, 1, 1, tint, 0);
        sub_1EDE0(texture, 0);
        sub_1ED50(target);
        sub_1A010(0, 0, width, height);
        sub_1F090(0, 0, width, height, 0, 0, w << 4, h << 4, back);
    }
    sub_19D70(filter);
    sub_1EDE0(-6, -1);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_1ED50(texture);
    sub_1F090(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 0, 0, u, v, colour);
}

static void sub_346000(void)
{
    int clip[4];
    int blend = sub_19650(2);
    int oldFilter = sub_19D70(14);
    int index = sub_1ED60(2);
    int width = dword_7E71C8->width >> 1;
    int height = dword_7E71C8->height >> 1;

    sub_19FC0(&clip[0], &clip[1], &clip[2], &clip[3]);
    sub_1EDE0(dword_4E0D6C, 0);
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_1A0D0(15, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 0x7F000000);
    sub_19D70(2);
    sub_1ED60(1);
    for (dword_7670E0--; dword_7670E0 >= 0; dword_7670E0--) {
        if (dword_766F60[dword_7670E0].draw) {
            dword_7670E4 = dword_766F60[dword_7670E0].colour;
            dword_7670E8 = (float)COLOUR_PART(dword_766F60[dword_7670E0].colour, 3);
            dword_7670EC = (float)COLOUR_PART(dword_766F60[dword_7670E0].colour, 2);
            dword_7670F0 = (float)COLOUR_PART(dword_766F60[dword_7670E0].colour, 1);
            dword_766F60[dword_7670E0].draw(dword_766F60[dword_7670E0].arg);
        }
    }
    sub_19650(0);
    sub_1C720(dword_4E0D6C);
    sub_1EDE0(dword_4E0D70, -1);
    sub_1A010(0, 0, width, height);
    sub_19D70(14);
    sub_1ED60(2);
    sub_1F090(0, 0, width, height, dword_7E71C8->x0 << 4, dword_7E71C8->y0 << 4, dword_7E71C8->x1 << 4, dword_7E71C8->y1 << 4, 0x7F7F7F00);
    sub_345E00(dword_4E0D70, dword_4E0D74, width, height, 24, 0x7F7F7F40);
    sub_19650(blend);
    sub_19D70(oldFilter);
    sub_1ED60(index);
    sub_1A010(clip[0], clip[1], clip[2], clip[3]);
}

void sub_346200(void)
{
    if (dword_7670E0 > 0) {
        dword_7670E4 = 0;
        dword_7670E8 = 0.0f;
        dword_7670EC = 0.0f;
        dword_7670F0 = 0.0f;
        sub_346000();
        dword_7670E0 = 0;
    }
}

void sub_346240(void)
{
    dword_7670E0 = 0;
}

void sub_346250(void (*draw)(int), int colour, int arg)
{
    if (dword_7670E0 < 32) {
        int n = dword_7670E0;
        dword_766F60[n].draw = draw;
        dword_766F60[n].colour = colour & 0xFFFFFF00;
        dword_766F60[n].arg = arg;
        dword_7670E0 = n + 1;
    }
}

int sub_346290(void)
{
    return dword_7670E4;
}

#define MAX(a, b) ((a) < (b) ? (b) : (a))

/* the colour times amount, half transparent */
unsigned int sub_3462A0(float amount)
{
    unsigned int colour;

    amount = MAX(amount > 1.0f ? 1.0f : amount, 0.0f);
    colour = (unsigned char)(dword_7670E8 * amount);
    colour = (colour << 8) | (unsigned char)(dword_7670EC * amount);
    colour = (colour << 8) | (unsigned char)(dword_7670F0 * amount);
    return (colour << 8) | 0x7F;
}

#define SWAP(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))   /* as in src/a/prims.c */

/* the same with the bytes in the other order */
unsigned int sub_346320(float amount)
{
    return SWAP(sub_3462A0(amount));
}
