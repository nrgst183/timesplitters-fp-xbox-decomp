#include <string.h>
#include <math.h>
#include "maths.h"
#include "model.h"
#include "draw.h"
#include "game.h"
#include "menu.h"
#include "system.h"
#include "texture.h"
#include "modellight.h"
#include "screen.h"
#include "sound.h"
#include "drawcalls.h"
#include "drawstate.h"


extern int dword_4D9700;
extern int   dword_4D9708, dword_4D970C, dword_4D9710;
extern int   dword_7B67D0, dword_7B6984, dword_70AAD8;
extern int   dword_70AAE8, dword_70AAEC;            /* what sub_8F4E0 has changed: filter, blending */

void  sub_56FF0(ObjInst *obj);


static int texAnimGetFrame(TexAnim *a)
{
    int result = -1;
    float t, whole;
    int i;
    if (dword_7DE318 == a->lastTime)
        result = a->lastTex;
    else {
        t = dword_7DE318 * (1.0f / dword_4E8CEC);
        whole = (float)floor(t / a->period);
        t -= whole * a->period;
        i = a->numFrames;
        while (i != 0) {
            i--;
            if (t >= a->frame[i].time) {
                result = a->frame[i].tex;
                a->lastTime = dword_7DE318;
                a->lastTex = result;
                break;
            }
        }
    }
    return result;
}

/* the texture in each slot of a material, -1: none. The callers pass the texture states of the part too; nothing here reads them */
int materialGetTex0(Material *m, ObjPartTex *unused)
{
    int tex = -1;
    if (m) {
        if (!(m->flags & 8))
            tex = m->slot[0].tex;
        else
            tex = texAnimGetFrame(m->slot[0].anim);
    }
    return tex;
}

int materialGetTex1(Material *m, ObjPartTex *unused)
{
    int tex = -1;
    if (m) {
        if (!(m->flags & 0x10))
            tex = m->slot[1].tex;
        else
            tex = texAnimGetFrame(m->slot[1].anim);
    }
    return tex;
}

int materialGetTex2(Material *m, ObjPartTex *unused)
{
    int tex = -1;
    if (m) {
        if (!(m->flags & 0x20))
            tex = m->slot[2].tex;
        else
            tex = texAnimGetFrame(m->slot[2].anim);
    }
    return tex;
}

int materialGetTex3(Material *m, ObjPartTex *unused)
{
    int tex = -1;
    if (m) {
        if (!(m->flags & 0x40))
            tex = m->slot[3].tex;
        else
            tex = texAnimGetFrame(m->slot[3].anim);
    }
    return tex;
}

int materialGetTexAt(int index, Material *materials, ObjPartTex *unused)
{
    int tex = -1;
    if (index >= 0)
        tex = materialGetTex0(&materials[index], unused);
    return tex;
}

void sub_8E7D0(ObjModel *m, int *size, void *mem)
{
    if (size)
        *size = 0;
    dword_4D9700 = dword_6F73B0 == 0;
}

/* an object goes: so do its lights */
void sub_8E9D0(void *anim)
{
    ObjInst *o = anim;
    int i;
    for (i = dword_70AAE0 - 1; i >= 0; i--) {
        if (MODEL_LIGHTS[i].obj == o) {
            MODEL_LIGHTS[i].def = 0;
            MODEL_LIGHTS[i].obj = 0;
            MODEL_LIGHTS[i].part = -1;
        }
    }
    o->model = 0;
    S32(o, 0x1B8) = 0;
    dword_7B6984++;
    sub_56FF0(o);
}

/* scale stored in a model; zero means one */
float sub_8E5F0(ObjModel *model)
{
    return model->scale != 0.0f ? model->scale : 1.0f;
}


int sub_8E630(void *mtx, char *a)
{
    if (*(int *)(a + 12) & 0x10) {
        sub_153550(mtx, *(float *)(a + 56), *(float *)(a + 60), *(float *)(a + 64));
        return 1;
    }
    sub_153240(mtx);
    return 0;
}

void sub_8F470(void)
{
    dword_4D9708 = sub_19640();
    dword_4D970C = sub_19D50();
    dword_4D9710 = sub_19D60();
}

/* undoes what sub_8F4E0 has set */
void sub_8F490(void)
{
    if (dword_70AAEC) {
        sub_19650(dword_4D9708);
        dword_70AAEC = 0;
    }
    if (dword_70AAE8) {
        sub_19D40(dword_4D9710);
        sub_19D70(dword_4D970C);
        dword_70AAE8 = 0;
    }
}

/* The states for drawing with the flags of a texture */
void sub_8F4E0(int flags, int tex)
{
    sub_8F490();
    if (flags & 0x1C80) {
        if (flags & 0x80) {
            sub_19D70(14);
            dword_6652E0[0] = tex;
        } else if (flags & 0x800) {
            sub_19D70(2);
            dword_6652E0[0] = tex;
        } else if (flags & 0x400) {
            sub_19D70(13);
            dword_6652E0[0] = tex;
        } else {
            if (flags & 0x1000) {
                sub_19D40(255);
                sub_19D70(21);
                sub_1F790(-6, -1, 1, 0, 0);
            }
        }
        dword_70AAE8 = 1;
    } else
        dword_6652E0[0] = tex;
    if (flags & 0x10000) {
        sub_19650(4);
        dword_70AAEC = 1;
        sub_214C0();
    } else if (dword_70AAEC || dword_70AAE8)
        sub_214C0();
}

void sub_8C8C0(void)
{
    dword_70AAE0 = 0;
    memset(dword_7B69A0, 0, 0x2DB4);
}

void sub_8DBB0(void)
{
    dword_7B67D0 = 0;
    dword_7B6984 = 0;
    memset(dword_70AADC, 0, (dword_70AAD8 * 512 + 15) & ~15);
    dword_4D9700 = dword_6F73B0 == 0;
}

void sub_8DBF0(void)
{
    dword_70AAD8 = dword_79094C == 101 ? 20 : 550;
    dword_70AADC = memAlloc((dword_70AAD8 * 512 + 15) & ~15, 1);
    dword_7B67D0 = 0;
    dword_7B6984 = 0;
    memset(dword_70AADC, 0, (dword_70AAD8 * 512 + 15) & ~15);
    dword_4D9700 = dword_6F73B0 == 0;
}

int sub_94620(Material *materials, int index)
{
    if (index >= 0) {
        Material *m = &materials[index];
        if (m->unk20[0] || m->unk20[1] || m->unk20[2] || m->unk20[3])
            return 1;
    }
    return 0;
}
