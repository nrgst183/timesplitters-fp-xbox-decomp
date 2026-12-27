/* Render state that is changed only after the vertices before it are drawn. */
#define D3DCOMPILE_PUREDEVICE 1         /* the inline functions do not keep the simple states */
#include <xtl.h>
#include <string.h>
#include <float.h>
#include "sound.h"
#include "system.h"
#include "draw.h"
#include "text.h"
#include "game.h"
#include "texture.h"
#include "prims.h"
#include "effect.h"
#include "cpu.h"
#include "model.h"
#include "actors.h"
#include "spawn.h"
#include "loading.h"
#include "menu.h"
#include "drawcalls.h"
#include "drawstate.h"



void sub_1C600(void);
extern int dword_4B907C[8];             /* how the pictures of the four stages are repeated across and down, -1 = not known */
extern TexInfo *dword_563944[4];        /* the picture of each stage that the card has */
extern TexInfo unk_56516C;              /* stands for: not known */

#define TWICE_COLOUR(c) (((((c) | ((c) << 7)) & 0xFFFFFFC0) << 18) | (((((((c) & 0x3FC000) | ((c) & 0x3FC00000)) | ((c) & 0xC0003FFF)) >> 7) | ((c) & 0x7000000) | ((c) & 0x7F0000) | ((c) & 0x7F00)) >> 7))

extern int dword_4B917C;                /* effect in use */
extern const Effect *dword_665470;
extern int dword_4B909C, dword_4B90A0, dword_4B90A4, dword_4B90A8;     /* what the card has: state, format, size and stream of the vertices */
extern int  dword_563914;
extern char byte_563034[];
extern Mtx  unk_563188[];
extern float dword_563078[40];

int  sub_1E6B0(void);
int  sub_1E970(VtxInput *in, int format);
void sub_19240(int stream, int stride);
void sub_21060(void);
void sub_210A0(int state);
void sub_389B0(void);                   /* empty */
int  langGet(void);
void loadThreadStop(void);

/* the last step of the pixel shader for the blend in use; an effect may do one or both parts for itself */
/* NONMATCHING: three registers exchanged (blend, inputs, mask), 24 of 111 instructions; differential test: INCOMPLETE with seeds 1, 77 and 5303 (49% executed, nothing different, instruction limit) */
void sub_22560(void)
{
    int blend = sub_19D50();

    if (!dword_665470 || !(unk_476270[dword_4B917C].unk0C & 1)) {
        unsigned int inputs = D3D__RenderState[D3DRS_PSFINALCOMBINERINPUTSABCD];
        unsigned int mask, set;

        if (blend == 19 || blend == 10) {
            mask = 0xFF;
            set = 0x10002000;
        } else {
            mask = 0xFFFF;
            set = stateGet(8) ? 0x13030000 : 0x10000000;
        }
        D3DDevice_SetRenderState(D3DRS_PSFINALCOMBINERINPUTSABCD, (inputs & mask) | set);
    }
    if (!dword_665470 || !(unk_476270[dword_4B917C].unk0C & 2)) {
        unsigned int inputs = D3D__RenderState[D3DRS_PSFINALCOMBINERINPUTSEFG];
        unsigned int set;

        if (blend == 19) {
            D3DDevice_SetRenderState(D3DRS_PSFINALCOMBINERCONSTANT0, SWAP_COLOUR((unsigned int)sub_19D60()));
            set = 0x1100;
        } else if ((blend >= 15 && blend <= 23) || blend == 24) {
            D3DDevice_SetRenderState(D3DRS_PSFINALCOMBINERCONSTANT0, TWICE_COLOUR((unsigned int)sub_19D60()));
            set = 0x1100;
        } else {
            set = 0x1C00;
        }
        D3DDevice_SetRenderState(D3DRS_PSFINALCOMBINERINPUTSEFG, (inputs & 0xFFFF00FF) | set);
    }
}

extern int dword_565164, dword_565168;  /* programs that the card has */

/* a vertex shader; select: use it at once */
void sub_226E0(void *program, int address, int select)
{
    D3DDevice_LoadVertexShaderProgram((DWORD *)program, address);
    dword_565164 = (int)program;
    if (select && dword_5608C8)
        D3DDevice_SelectVertexShaderDirect((D3DVERTEXATTRIBUTEFORMAT *)dword_55FB90, address);
}

void sub_22720(void *program)
{
    if ((int)program != dword_565168) {
        D3DDevice_SetPixelShaderProgram((D3DPIXELSHADERDEF *)program);
        dword_565168 = (int)program;
    }
    sub_22560();
}

/* forgets it */
void sub_22740(void)
{
    int i;

    for (i = 0; i < 4; i++)
        dword_563944[i] = &unk_56516C;
    for (i = 0; i < 8; i++)
        dword_4B907C[i] = -1;
    sub_1C600();
}

/* a picture for a stage, and how it is repeated */
void sub_22790(TexInfo *texture, int stage)
{
    if (stage == 1 && !dword_563944[0])
        texture = 0;
    if (dword_563944[stage] != texture) {
        if (texture) {
            if (stage == 0) {
                float scale[8];

                if (texture->flags & 0x8000000) {
                    scale[0] = texture->unk24;
                    scale[1] = texture->unk28;
                    scale[2] = 1.0f;
                    scale[3] = 1.0f;
                } else {
                    scale[0] = 1.0f;
                    scale[1] = 1.0f;
                    scale[2] = 1.0f;
                    scale[3] = 1.0f;
                }
                scale[4] = texture->unk2C;
                scale[5] = texture->unk30;
                scale[6] = 1.0f;
                scale[7] = 1.0f;
                D3DDevice_SetVertexShaderConstant(-85, scale, 2);
            }
            D3DDevice_SetTexture(stage, (D3DBaseTexture *)texture);
            if (dword_4B907C[stage] != texture->unk20) {
                if (texture->unk20)
                    D3DDevice_SetTextureStageState(stage, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
                else
                    D3DDevice_SetTextureStageState(stage, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
                dword_4B907C[stage] = texture->unk20;
            }
            if (dword_4B907C[stage + 4] != texture->unk21) {
                if (texture->unk21)
                    D3DDevice_SetTextureStageState(stage, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
                else
                    D3DDevice_SetTextureStageState(stage, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
                dword_4B907C[stage + 4] = texture->unk21;
            }
        } else
            D3DDevice_SetTexture(stage, 0);
        dword_563944[stage] = texture;
    }
}

/* which of the two pictures of the screen is drawn now */
extern int  dword_563158;
extern D3DSurface *dword_563118[2];     /* the two pictures of the screen */
int sub_22950(void)
{
    int result = 0;
    int *p = (int *)dword_563118[1]; if (dword_563158 == p[1]) result = 1;
    return result;
}

/* the shaders, the pictures and the constants for the vertices that follow */
static void sub_22BE0(void)
{
    int blend = sub_19D50();
    int i;

    if (!dword_5608C8 || dword_4B90A8 != dword_55F98C || dword_4B90A4 != dword_4B85E0) {
        sub_19240(dword_55F98C, dword_4B85E0);
        dword_4B90A8 = dword_55F98C;
        dword_4B90A4 = dword_4B85E0;
    }
    if (dword_665470) {
        if (!dword_5608C8 || dword_4B85E4) {
            sub_21060();
            sub_22740();
        }
        if (!dword_5608C8 || dword_4B90A0 != dword_4B85DC) {
            sub_1E970(dword_55FB90, dword_4B85DC);
            dword_5608C8 = 1;
            dword_4B90A0 = dword_4B85DC;
        }
        sub_2A340();
        dword_4B909C = 0;
    } else {
        float c[4];
        int textured = 0;

        for (i = 0; i < 4; i++) {
            sub_22790(dword_55FB7C[i], i);
            if (dword_55FB7C[i])
                textured = 1;
        }
        if (!textured)
            dword_4B85E4 &= ~0x10004;
        if (dword_4B85E4 & 0x10004 && (dword_55FB7C[0] == &unk_563120[0] || dword_55FB7C[0] == &unk_563120[1]))
            dword_4B85E4 |= 0x40000;
        if (blend >= 15 && blend <= 23)
            dword_4B85E4 |= 0x2000;
        if (blend == 10 || blend == 19)
            dword_4B85E4 |= 0x4000;
        if (stateGet(8))
            dword_4B85E4 |= 0x4000000;
        else
            dword_4B85E4 &= ~0x4000000;
        if (!dword_5608C8 || dword_4B909C != dword_4B85E4 || dword_4B90A0 != dword_4B85DC) {
            sub_1E970(dword_55FB90, dword_4B85DC);
            dword_5608C8 = 1;
            dword_4B90A0 = dword_4B85DC;
            sub_210A0(dword_4B85E4);
            dword_4B909C = dword_4B85E4;
        }
        if (blend >= 15 && blend <= 23) {
            float grey = ((unsigned int)sub_19D60() & 0xFF) * 0.0039215689f;

            c[0] = grey;
            c[1] = grey;
            c[2] = grey;
            c[3] = grey;
            D3DDevice_SetPixelShaderConstant(0, c, 1);
        }
        if (dword_4B85E4 & 0x40004000) {
            unsigned int colour = sub_19D60();

            c[0] = (colour >> 24) * 0.0039215689f;
            c[1] = (colour >> 16 & 0xFF) * 0.0039215689f;
            c[2] = (colour >> 8 & 0xFF) * 0.0039215689f;
            c[3] = (colour & 0xFF) * 0.0039215689f;
            D3DDevice_SetPixelShaderConstant(1, c, 1);
        }
        if (dword_4B85E4 & 0x8000000) {
            unsigned int colour = sub_1E6B0();

            c[0] = (colour & 0xFF) * 0.0039215689f;
            c[1] = (colour >> 8 & 0xFF) * 0.0039215689f;
            c[2] = (colour >> 16 & 0xFF) * 0.0039215689f;
            c[3] = (colour >> 24) * 0.0039215689f;
            D3DDevice_SetPixelShaderConstant(6, c, 1);
        }
        if (blend == 10 || blend == 19 || blend == 11) {
            c[0] = 0.5f;
            c[1] = 0.5f;
            c[2] = 0.5f;
            c[3] = 0.5f;
            D3DDevice_SetPixelShaderConstant(1, c, 1);
        }
        if (dword_4B85E4 & 0x80000000) {
            c[0] = 0.0f;
            c[1] = 0.0f;
            c[2] = 1.0f;
            c[3] = 0.0f;
            D3DDevice_SetPixelShaderConstant(1, c, 1);
        }
        sub_22560();
    }
}

/* draws the vertices that wait, and sends the constants and states that have changed */
void sub_22FF0(void)
{
    if (dword_55F96C != dword_55F970) {
        sub_22BE0();
        if (dword_55F970 - dword_55F96C > 0)
            D3DDevice_DrawIndexedVertices(dword_4B85D8, dword_55F970 - dword_55F96C, (WORD *)&word_54F968[dword_55F96C]);
        dword_55F978 = 0;
        dword_55F96C = dword_55F970;
    } else if (dword_4B85D0 != -1) {
        sub_22BE0();
        if (dword_4B85D4 - dword_4B85D0 > 0)
            D3DDevice_DrawVertices(dword_4B85D8, dword_4B85D0, dword_4B85D4 - dword_4B85D0);
        dword_4B85D0 = -1;
        dword_54F128[dword_55F988].used = (dword_54F128[dword_55F988].used + 31) & ~31;
    }
    if (byte_4B9074) {
        int i;

        for (i = 0; i <= dword_563914; i++)
            if (byte_563034[i]) {
                int first;

                byte_563034[i] = 0;
                first = i++;
                while (i <= dword_563914 && byte_563034[i])
                    byte_563034[i++] = 0;
                D3DDevice_SetVertexShaderConstant(first * 4 - 36, &unk_563188[first], (i - first) * 4);
            }
        byte_4B9074 = 0;
        dword_563914 = 0;
    }
    if (byte_563910) {
        D3DDevice_SetVertexShaderConstant(-96, dword_563078, 10);
        byte_563910 = 0;
    }
    sub_214C0();
}

/* scale and place of the picture for the vertex shader: its size, and the depth of the near and far end */
void sub_23150(int x, int y, int width, int height, float near_, float far_)
{
    float w = width * 0.5f;
    float h = height * 0.5f;

    sub_22FF0();
    dword_563058[0] = w;
    dword_563058[1] = 0.0f - h;
    dword_563058[2] = (float)((far_ - near_) * 16777215.0);
    dword_563058[3] = 1.0f;
    dword_563058[4] = x + w + 0.53125f;
    dword_563058[5] = y + h + 0.53125f;
    dword_563058[6] = (float)(near_ * 16777215.0);
    dword_563058[7] = 0.0f;
    D3DDevice_SetVertexShaderConstant(-38, dword_563058, 2);
}

/* copies the picture that is being drawn to the one that is shown */
void sub_23230(void)
{
    D3DSurface *from, *to;
    sub_22FF0();
    D3DDevice_BlockUntilIdle();
    from = D3DDevice_GetBackBuffer2(0);
    to = D3DDevice_GetBackBuffer2(-1);
    D3DDevice_CopyRects(from, 0, 0, to, 0);
    D3DResource_Release((D3DResource *)from);
    D3DResource_Release((D3DResource *)to);
    D3DDevice_BlockUntilIdle();
}

unsigned char sub_23270(unsigned char value)
{
    unsigned char old = stateGet(8);
    sub_22FF0();
    stateSet(8, value);
    sub_214C0();
    return old;
}

extern int dword_5651A0, dword_56390C;

/* fog from near_ to far_ */
void sub_22A20(unsigned char on, int colour, float near_, float far_, float least, float most)
{
    float range[4];

    range[0] = 1.0f / (far_ - near_);
    range[1] = 0.0f - range[0] * near_;
    range[2] = least;
    range[3] = most * (1.0f / 127.0f);
    D3DDevice_SetVertexShaderConstant(-72, range, 1);
    D3DDevice_SetRenderState(D3DRS_FOGCOLOR, colour);
    D3DDevice_SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    stateSet(8, on);
    sub_214C0();
}

int sub_22AC0(int on, int stage, int value)
{
    int old = dword_5651A0;

    if (on) {
        D3DDevice_SetTextureStageState(stage, D3DTSS_MINFILTER, D3DTEXF_ANISOTROPIC);
        D3DDevice_SetTextureStageState(stage, D3DTSS_MAGFILTER, D3DTEXF_ANISOTROPIC);
        D3DDevice_SetTextureStageState(stage, D3DTSS_MAXANISOTROPY, value);
    } else {
        D3DDevice_SetTextureStageState(stage, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        D3DDevice_SetTextureStageState(stage, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        D3DDevice_SetTextureStageState(stage, D3DTSS_MAXANISOTROPY, 1);
    }
    dword_5651A0 = on;
    return old;
}

/* the edge that a television may hide: at the left and right, at the top and bottom */
int sub_22B40(void)
{
    float seen = !dword_74CF64 && dword_56390C ? 0.9f : 0.93f;
    return (dword_4E8CF0 - (unsigned int)(dword_4E8CF0 * seen)) >> 1;
}

int sub_22B90(void)
{
    float seen = !dword_74CF64 && dword_56390C ? 0.9f : 0.85f;
    return (dword_4E8CF4 - (unsigned int)(dword_4E8CF4 * seen)) >> 1;
}

/* no textures, and drawing goes to the screen */
void sub_232A0(void)
{
    sub_1EDE0(-6, -1);
    sub_22FF0();
    sub_1C780(0, -1);
    sub_1C780(1, -1);
    sub_1C780(2, -1);
    sub_1C780(3, -1);
    sub_22790(0, 0);
    sub_22790(0, 1);
    sub_22790(0, 2);
    sub_22790(0, 3);
}

static __inline int floatBits(float f) { return *(int *)&f; }

/* moves surfaces a little nearer, so that they do not flicker */
void sub_23570(int on, float slope, float offset)
{
    sub_22FF0();
    if (on) {
        stateSet(11, 1);
        stateSet(12, 1);
        stateSet(9, floatBits(slope));
        stateSet(10, floatBits(offset));
    } else {
        stateSet(11, 0);
        stateSet(12, 0);
    }
}


static __inline void putPoint(float x, float y, float z)
{
    PUT(x);
    PUT(y);
    PUT(z);
}

static __inline void putPlace(float u, float v)
{
    PUT(u);
    PUT(v);
}

/* shows the picture. Effect 28 draws it over the whole screen between the two halves of the swap (guess) */
void sub_23300(void)
{
    int fog, stage;

    sub_22FF0();
    sub_389B0();
    sub_19650(0);
    sub_19D70(14);
    fog = stateSet(8, 0);
    stage = sub_1ED60(2);
    D3DDevice_Swap(D3DSWAP_BYPASSCOPY);
    sub_2A2D0(28);
    sub_2A310(0);
    sub_18EA0(2, 13, 22, 4);
    putPoint(0.0f, 0.0f, 0.0f); PUT_COLOUR(0); putPlace(0.0f, 0.0f);
    putPoint((float)dword_4E8CF0, 0.0f, 0.0f); PUT_COLOUR(0); putPlace((float)dword_4E8CF0, 0.0f);
    putPoint(0.0f, (float)dword_4E8CF4, 0.0f); PUT_COLOUR(0); putPlace(0.0f, (float)dword_4E8CF4);
    putPoint((float)dword_4E8CF0, (float)dword_4E8CF4, 0.0f); PUT_COLOUR(0); putPlace((float)dword_4E8CF0, (float)dword_4E8CF4);
    sub_389B0();
    sub_2A320();
    sub_2A2D0(-1);
    D3DDevice_Swap(D3DSWAP_FINISH);
    stateSet(8, fog);
    sub_1ED60(stage);
}

/* the disc cannot be read: shows the picture that says so, for ever */
void sub_235E0(void)
{
    int texture;
    int language = langGet();
    HANDLE section = INVALID_HANDLE_VALUE;
    void *data, *copy;
    int size;
    float far_;

    loadThreadStop();
    sub_55D80(&dword_7E7180);
    sub_56050(0, 0, dword_4E8CF0, dword_4E8CF4);
    far_ = dword_4D1920 + 8355841.0f;
    sub_55E70(far_, 0.0f - far_, 256.0f);
    sub_56080();
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_1ED60(1);
    switch (language) {
    case 0: section = XGetSectionHandleA("xbreadfail_en"); break;
    case 1: section = XGetSectionHandleA("xbreadfail_fr"); break;
    case 2: section = XGetSectionHandleA("xbreadfail_ge"); break;
    case 3: section = XGetSectionHandleA("xbreadfail_it"); break;
    case 4: section = XGetSectionHandleA("xbreadfail_sp"); break;
    }
    data = XLoadSectionByHandle(section);
    size = XGetSectionSize(section);
    copy = memAllocAligned(128, size, 0);
    memcpy(copy, data, size);
    sub_18A30(copy, 0, &texture);
    __wbinvd();
    for (;;) {
        sub_1A210(0, 0, dword_4E8CF0, dword_4E8CF4, 0);
        sub_22FF0();
        sub_19D70(0);
        sub_19650(0);
        sub_1CD90(2, 146, 3, 4, texture);
        putPoint(0.0f, 0.0f, SCREEN_Z); PUT_COLOUR(0x7F7F7F7F); putPlace(0.0f, 0.0f);
        putPoint((float)dword_4E8CF0, 0.0f, SCREEN_Z); PUT_COLOUR(0x7F7F7F7F); putPlace(1.0f, 0.0f);
        putPoint(0.0f, (float)dword_4E8CF4, SCREEN_Z); PUT_COLOUR(0x7F7F7F7F); putPlace(0.0f, 1.0f);
        putPoint((float)dword_4E8CF0, (float)dword_4E8CF4, SCREEN_Z); PUT_COLOUR(0x7F7F7F7F); putPlace(1.0f, 1.0f);
        sub_1D380();
        sub_23300();
    }
}

extern IDirect3D8 *dword_563054;
extern IDirect3DDevice8 *unk_563030;
extern D3DPRESENT_PARAMETERS unk_5638C8;
extern int   dword_4C0450, dword_6B7A24;        /* size and place of the memory for the game */
int  sub_24810(void);
void sub_192F0(void);
void sub_211C0(void);
void sub_22020(void);
void sub_2A280(void);

/* starts the card */
void sub_23930(void)
{
    D3DDISPLAYMODE mode;
    D3DPRESENT_PARAMETERS params;
    float c1[4], c2[4], c3[4], c4[4], c5[4], c6[4], c7[4], corner[4][4], place[4][4];
    int i, n;

    _controlfp(_PC_24, _MCW_PC);
    dword_563054 = Direct3DCreate8(0);
    n = Direct3D_GetAdapterModeCount(0);
    for (i = 0; i < n; i++)
        Direct3D_EnumAdapterModes(0, i, &mode);
    switch (XGetGameRegion()) {
    case XC_GAME_REGION_NA:
        dword_74CF60 = 1;
        break;
    case XC_GAME_REGION_JAPAN:
        dword_74CF60 = 1;
        break;
    case XC_GAME_REGION_RESTOFWORLD:
        dword_74CF60 = 0;
        break;
    }
    switch (XGetVideoStandard()) {
    case XC_VIDEO_STANDARD_NTSC_M:
        dword_74CF64 = 0;
        break;
    case XC_VIDEO_STANDARD_NTSC_J:
        dword_74CF64 = 0;
        break;
    case XC_VIDEO_STANDARD_PAL_I:
        dword_74CF64 = 1;
        break;
    }
    if (dword_74CF64) {
        dword_4E8CEC = 50;
        dword_4D1994 = 60.0f;
    } else {
        dword_4E8CEC = 60;
        dword_4D1994 = 60.06006f;
    }
    dword_4C0464 = 1.0f;
    dword_4C0458 = 4;
    dword_4C045C = 3;
    dword_4E8CF0 = 640;
    dword_4E8CF4 = 480;
    memset(&params, 0, sizeof(params));
    params.BackBufferWidth = dword_4E8CF0;
    params.BackBufferHeight = dword_4E8CF4;
    params.BackBufferFormat = D3DFMT_A8R8G8B8;
    params.BackBufferCount = 1;
    params.MultiSampleType = D3DMULTISAMPLE_NONE;
    params.SwapEffect = D3DSWAPEFFECT_COPY;
    params.hDeviceWindow = 0;
    params.Windowed = 0;
    params.EnableAutoDepthStencil = 1;
    params.AutoDepthStencilFormat = D3DFMT_D24S8;
    params.Flags = D3DPRESENTFLAG_10X11PIXELASPECTRATIO;
    if (XGetVideoFlags() & XC_VIDEO_FLAGS_WIDESCREEN) {
        params.Flags |= D3DPRESENTFLAG_WIDESCREEN;
        dword_4C0458 = 16;
        dword_4C045C = 9;
        dword_4C0460 = 0.75f;
    }
    if (dword_74CF64 && XGetVideoFlags() & XC_VIDEO_FLAGS_PAL_60Hz)
        dword_4E8CEC = 60;
    if (!dword_74CF64 && XGetVideoFlags() & XC_VIDEO_FLAGS_HDTV_480p) {
        params.Flags |= D3DPRESENTFLAG_PROGRESSIVE;
        dword_56390C = 1;
    }
    params.FullScreen_RefreshRateInHz = dword_4E8CEC;
    params.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    Direct3D_SetPushBufferSize(0x100000, 0x10000);
    Direct3D_CreateDevice(0, D3DDEVTYPE_HAL, 0, 0, &params, &unk_563030);
    unk_5638C8 = params;
    sub_211C0();
    sub_192F0();
    stateSet(6, 0);
    stateSet(1, 0x204);
    D3DDevice_SetShaderConstantMode(D3DSCM_192CONSTANTS | D3DSCM_NORESERVEDCONSTANTS);
    c1[0] = 1.0f;
    c1[1] = 1.0f;
    c1[2] = 1.0f;
    c1[3] = 1.0f;
    D3DDevice_SetVertexShaderConstant(-85, c1, 1);
    c2[0] = 0.0f;
    c2[1] = 1.0f;
    c2[2] = -1.0f;
    c2[3] = 0.0f;
    D3DDevice_SetVertexShaderConstant(-80, c2, 1);
    for (i = 0; i < 4; i++) {
        D3DDevice_SetTextureStageState(i, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        D3DDevice_SetTextureStageState(i, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        D3DDevice_SetTextureStageState(i, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
    }
    dword_563118[0] = D3DDevice_GetBackBuffer2(-1);
    dword_563118[1] = D3DDevice_GetBackBuffer2(0);
    for (i = 0; i < 2; i++) {
        D3DTexture *texture = (D3DTexture *)&unk_563120[i];

        *texture = *(D3DTexture *)dword_563118[i];
        texture->Common = (texture->Common & ~0x10000) | D3DCOMMON_TYPE_TEXTURE;
        unk_563120[i].unk24 = dword_4E8CF0;
        unk_563120[i].unk28 = dword_4E8CF4;
        unk_563120[i].width = dword_4E8CF0;
        unk_563120[i].height = dword_4E8CF4;
        unk_563120[i].flags = 0x8000000;
        unk_563120[i].unk20 = 1;
        unk_563120[i].unk21 = 1;
        unk_563120[i].unk23 = 255;
    }
    dword_6B7A24 = (int)XPhysicalAlloc(dword_4C0450, MAXULONG_PTR, 4096, PAGE_READWRITE);
    c3[0] = 0.0f;
    c3[1] = 1.0f;
    c3[2] = 0.5f;
    c3[3] = 0.0f;
    D3DDevice_SetVertexShaderConstant(-86, c3, 1);
    c4[0] = 2.0f;
    c4[1] = 4.0f;
    c4[2] = 0.0f;
    c4[3] = 5.0f;
    D3DDevice_SetVertexShaderConstant(-82, c4, 1);
    corner[0][0] = -1.0f; corner[0][1] = 1.0f; corner[0][2] = 1.0f; corner[0][3] = 1.0f;
    corner[1][0] = 1.0f; corner[1][1] = 1.0f; corner[1][2] = 1.0f; corner[1][3] = -1.0f;
    corner[2][0] = 1.0f; corner[2][1] = -1.0f; corner[2][2] = -1.0f; corner[2][3] = -1.0f;
    corner[3][0] = -1.0f; corner[3][1] = -1.0f; corner[3][2] = -1.0f; corner[3][3] = 1.0f;
    D3DDevice_SetVertexShaderConstant(-68, corner[0], 1);
    D3DDevice_SetVertexShaderConstant(-67, corner[1], 1);
    D3DDevice_SetVertexShaderConstant(-66, corner[2], 1);
    D3DDevice_SetVertexShaderConstant(-65, corner[3], 1);
    place[0][0] = 0.0f; place[0][1] = 0.0f; place[0][2] = 0.0f; place[0][3] = 0.0f;
    place[1][0] = 1.0f; place[1][1] = 0.0f; place[1][2] = 0.0f; place[1][3] = 0.0f;
    place[2][0] = 1.0f; place[2][1] = 1.0f; place[2][2] = 0.0f; place[2][3] = 0.0f;
    place[3][0] = 0.0f; place[3][1] = 1.0f; place[3][2] = 0.0f; place[3][3] = 0.0f;
    D3DDevice_SetVertexShaderConstant(-64, place[0], 1);
    D3DDevice_SetVertexShaderConstant(-63, place[1], 1);
    D3DDevice_SetVertexShaderConstant(-62, place[2], 1);
    D3DDevice_SetVertexShaderConstant(-61, place[3], 1);
    /* for the sine and cosine */
    c5[0] = 3.1415927f;
    c5[1] = 0.5f;
    c5[2] = 6.2831855f;
    c5[3] = 0.15915494f;
    D3DDevice_SetVertexShaderConstant(-60, c5, 1);
    c6[0] = 1.0f;
    c6[1] = -0.5f;
    c6[2] = 1.0f / 24.0f;
    c6[3] = -1.0f / 720.0f;
    D3DDevice_SetVertexShaderConstant(-59, c6, 1);
    c7[0] = 1.0f;
    c7[1] = -1.0f / 6.0f;
    c7[2] = 1.0f / 120.0f;
    c7[3] = -1.0f / 5040.0f;
    D3DDevice_SetVertexShaderConstant(-58, c7, 1);
    {
        D3DRECT rect;

        rect.x1 = 0;
        rect.y1 = 0;
        rect.x2 = dword_4E8CF0;
        rect.y2 = dword_4E8CF4;
        D3DDevice_Clear(1, &rect, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1.0f, 0);
        sub_23300();
        D3DDevice_Clear(1, &rect, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1.0f, 0);
        sub_23300();
    }
    sub_2A280();
    dword_665268[0] = (float *)unk_563188;
    D3DDevice_SetVerticalBlankCallback((D3DVBLANKCALLBACK)sub_22020);
    sub_24810();
}
