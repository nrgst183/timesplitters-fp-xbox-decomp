/* Ripples on the cloth of flags: drops are drawn into a height map, which spreads from picture to picture, and the flag is drawn with it (0x194A10-0x19576F). */
#include "draw.h"
#include "texture.h"
#include "effects.h"
#include "level.h"
#include "actors.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "game.h"
#include "drawstate.h"
#include "cloth.h"

#define PUT(x) (*g_vtxOut = (x), g_vtxOut++)
#define PUT_COLOUR(c) (*(unsigned int *)g_vtxOut = (c), g_vtxOut++)

extern int  unk_74FA20[5][4];               /* the pictures that are drawn to */
extern ClothStyle off_4E8D98[4];


/* make the four pictures of a cloth */
void sub_194A10(int n, Cloth *cloth)
{
    int i;

    for (i = 0; i < 4; i++) {
        sub_185D0(128, 128, &unk_74FA20[n][i]);
        g_texTable->info[unk_74FA20[n][i]].flags &= ~0x100000;
    }
}

/* load the pictures of the level's flags */
void sub_194A60(void)
{
    Stage *stage = stageGetCurrent();

    if (stage->flagStyle[0])
        texLoad(off_4E8D98[unk_515EC0[stage->flagStyle[0]].texture].texture);
    if (stage->flagStyle[1])
        texLoad(off_4E8D98[unk_515EC0[stage->flagStyle[1]].texture].texture);
    if (stage->flagStyle[2])
        texLoad(off_4E8D98[unk_515EC0[stage->flagStyle[2]].texture].texture);
    if (stage->flagStyle[3])
        texLoad(off_4E8D98[unk_515EC0[stage->flagStyle[3]].texture].texture);
}

void sub_194B00(int n, Cloth *cloth)
{
    cloth->style = &off_4E8D98[cloth->texture];
    cloth->targets = unk_74FA20[n];
    cloth->front = 0;
    cloth->unk2C = 1;
    cloth->back = 2;
    cloth->unk30 = 3;
    cloth->numDrops = 0;
    sub_1EDE0(cloth->targets[0], -1);
    sub_1A0D0(15, 0, 0, 128, 128, 0x40404040);
    sub_1EDE0(cloth->targets[cloth->back], -1);
    sub_1A0D0(15, 0, 0, 128, 128, 0x40404040);
    sub_1EDE0(-6, -1);
}

/* a square with one picture on it */
static void sub_194BB0(float x, float y, float u, float v, float size)
{
    sub_18EA0(2, 13, 22, 4);
    PUT(x); PUT(y); PUT(0.001f); PUT_COLOUR(0x7F7F7F7F); PUT(u); PUT(v);
    PUT(x); PUT(y + size); PUT(0.001f); PUT_COLOUR(0x7F7F7F7F); PUT(u); PUT(v + 1.0f);
    PUT(x + size); PUT(y); PUT(0.001f); PUT_COLOUR(0x7F7F7F7F); PUT(u + 1.0f); PUT(v);
    PUT(x + size); PUT(y + size); PUT(0.001f); PUT_COLOUR(0x7F7F7F7F); PUT(u + 1.0f); PUT(v + 1.0f);
    sub_459D0();
}

static __inline void setConstant(Vec4 *constant, float x, float y, float z, float w)
{
    constant->x = x;
    constant->y = y;
    constant->z = z;
    constant->w = w;
}

/* draw a flag */
void sub_194DB0(Flag *flag, ClothMesh *mesh)
{
    Mtx view, both;
    Cloth *cloth = flag->cloth;
    ClothStyle *style = cloth->style;
    void *projection = dword_665268[0];
    FlagStyle *shape;
    int blend, filter, state, i, n;
    float x, y, z, a, b, c, u, v;

    if (flag->flags & 8)
        blend = sub_19650(4);
    else
        blend = sub_19650(2);
    filter = sub_19D70(1);
    sub_1ED60(1);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    state = stateSet(6, 0x900);
    sub_214C0();
    sub_1530E0(&view, dword_7B0CC0->mtx208);
    matMul(&both, projection, &view);
    dword_665268[2] = (float *)&both;
    shape = flag->style;
    z = dword_7B0CC0->unk27C.z;
    y = dword_7B0CC0->unk27C.y;
    x = dword_7B0CC0->unk27C.x;
    if (shape) {
        x -= flag->pos.x;
        y -= flag->pos.y;
        z -= flag->pos.z;
    }
    b = shape->unk2C;
    c = shape->unk30;
    a = shape->unk28;
    dword_665308[0].x = x;
    dword_665308[0].y = y;
    dword_665308[0].z = z;
    dword_665308[0].w = 1.0f;
    v = style->unk0C;
    u = style->unk08;
    dword_665308[1].x = u;
    dword_665308[1].y = v;
    dword_665308[1].z = 1.0f / a;
    dword_665308[1].w = 0.0f;
    dword_665308[2].x = b;
    dword_665308[2].y = b;
    dword_665308[2].z = b;
    dword_665308[2].w = c;
    dword_6652E0[0] = cloth->targets[cloth->unk30];
    dword_6652E0[3] = texGetId(cloth->style->texture);
    sub_2A2D0(21);
    for (i = 0, n = 0; i < mesh->numStrips; i++) {
        int end = n + mesh->strip[i];
        sub_2A310(0);
        sub_18EA0(2, 13, 22, mesh->strip[i]);
        for (; n < end; n++) {
            float *uv;

            PUT(mesh->point[n].x);
            PUT(mesh->point[n].y);
            PUT(mesh->point[n].z);
            PUT_COLOUR(mesh->colour[n]);
            uv = &mesh->uv[n].u;
            PUT(uv[0]);
            PUT(uv[1]);
        }
        sub_459D0();
        sub_2A320();
    }
    sub_2A2D0(-1);
    sub_19D70(filter);
    stateSet(6, state);
    sub_19650(blend);
}

/* the waves of the next picture from the last two */
static void sub_1950B0(Cloth *cloth)
{
    sub_2A2D0(18);
    sub_1EDE0(cloth->targets[cloth->back], -1);
    dword_665478 = 1.0f;
    dword_6652E0[0] = cloth->targets[cloth->front];
    sub_2A310(0);
    sub_194BB0(0.0f, 0.0f, 0.0f, 0.0f, 128.0f);
    sub_2A320();
    sub_2A2D0(-1);
}

static void sub_195110(Cloth *cloth)
{
    float a = cloth->style->unk10[0];
    float b = cloth->style->unk10[1];
    float c = cloth->style->unk10[2];
    float d = cloth->style->unk10[3];

    sub_2A2D0(20);
    dword_665308[0].x = a;
    dword_665308[0].y = a;
    dword_665308[0].z = a;
    dword_665308[0].w = a;
    dword_665308[1].x = 0.0f;
    dword_665308[1].y = b;
    dword_665308[1].z = 0.0f;
    dword_665308[1].w = 0.0f;
    dword_665308[2].x = 0.0f;
    dword_665308[2].y = 0.0f;
    dword_665308[2].z = c;
    dword_665308[2].w = c;
    dword_665308[3].x = 0.0f;
    dword_665308[3].y = 0.0f;
    dword_665308[3].z = d;
    dword_665308[3].w = d;
    sub_1EDE0(cloth->targets[cloth->unk2C], -1);
    dword_6652E0[0] = cloth->targets[cloth->front];
    sub_2A310(0);
    sub_194BB0(0.0f, 0.0f, 0.0f, 0.0f, 128.0f);
    sub_1EDE0(cloth->targets[cloth->back], -1);
    dword_6652E0[0] = cloth->targets[cloth->unk2C];
    dword_6652E0[1] = cloth->targets[cloth->front];
    sub_2A310(1);
    sub_194BB0(0.0f, 0.0f, 0.0f, 0.0f, 128.0f);
    sub_2A320();
    sub_2A2D0(-1);
}

/* the slopes of the picture, for the light */
static void sub_195280(Cloth *cloth)
{
    sub_2A2D0(22);
    sub_1EDE0(cloth->targets[cloth->unk30], -1);
    dword_6652E0[0] = cloth->targets[cloth->back];
    sub_2A310(0);
    sub_194BB0(0.0f, 0.0f, 0.0f, 0.0f, 128.0f);
    sub_2A320();
    sub_2A2D0(-1);
}

/* some noise everywhere */
static void sub_1952D0(Cloth *cloth)
{
    int tex = texGetId(869);

    sub_2A2D0(19);
    sub_1EDE0(cloth->targets[cloth->front], -1);
    dword_665308[0].x = 0.0f;
    dword_665308[0].y = 1.0f;
    dword_665308[0].z = 0.0f;
    dword_665308[0].w = 0.0f;
    dword_6652E0[0] = tex;
    sub_2A310(0);
    sub_194BB0(0.0f, 0.0f, syncRand() * 2.3283064e-10f, syncRand() * 2.3283064e-10f, g_texTable->info[tex].width);
    sub_2A320();
    sub_2A2D0(-1);
}

#define DROP_CORNER(a, b, u, v) { \
    float x = cloth->drop[count].x, y = cloth->drop[count].y; \
    PUT(x a half); PUT(y b half); PUT(0.001f); PUT_COLOUR(0x7F7F7F7F); PUT(u); PUT(v); \
}

/* the drops that fell since the last picture */
static void sub_1953B0(Cloth *cloth)
{
    int count = cloth->numDrops;

    if (!count)
        return;
    sub_1EDE0(cloth->targets[cloth->front], -1);
    sub_2A2D0(19);
    dword_665308[0].x = 0.0f;
    dword_665308[0].y = 1.0f;
    dword_665308[0].z = 0.0f;
    dword_665308[0].w = 0.0f;
    dword_6652E0[0] = texGetId(868);
    sub_2A310(0);
    sub_18EA0(6, 13, 22, count * 4);
    while (count--) {
        float half = cloth->drop[count].size * 0.5f;
        DROP_CORNER(-, -, 0.0f, 0.0f);
        DROP_CORNER(+, -, 1.0f, 0.0f);
        DROP_CORNER(+, +, 1.0f, 1.0f);
        DROP_CORNER(-, +, 0.0f, 1.0f);
    }
    sub_459D0();
    sub_2A320();
    sub_2A2D0(-1);
    cloth->numDrops = 0;
}

/* one step of the waves of a cloth */
void sub_1956A0(Cloth *cloth)
{
    if (dword_4E7944) {
        int blend = sub_19650(0);
        int unit = sub_1ED60(1);
        int value = sub_23270(0);
        int state6 = stateSet(6, 0);
        int state0 = stateSet(0, 0);
        int front;

        sub_214C0();
        front = cloth->front;
        cloth->front = cloth->back;
        cloth->back = front;
        sub_1953B0(cloth);
        sub_1952D0(cloth);
        sub_1ED60(2);
        sub_1950B0(cloth);
        front = cloth->front;
        cloth->front = cloth->back;
        cloth->back = front;
        sub_195110(cloth);
        sub_195280(cloth);
        sub_1ED60(1);
        sub_1EDE0(-6, -1);
        sub_23270(value);
        stateSet(6, state6);
        stateSet(0, state0);
        sub_19650(blend);
    }
}
