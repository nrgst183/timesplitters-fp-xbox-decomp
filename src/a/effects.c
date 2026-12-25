/* 0x2A630-0x2D556: the effects surfaces are drawn with: textures, matrices and programs of each */
#include <string.h>
#include <math.h>
#include "types.h"
#include "texture.h"
#include "draw.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "uicalls.h"
#include "drawcalls.h"
#include "drawstate.h"

/* the effects a surface can be drawn with */

/* what the caller asks for: matrices, textures, constants of the shaders, number of lights or bones */
extern int dword_66540C, dword_665410, dword_665448;
extern float dword_66547C;
extern Vec4 dword_6653A8;

static int dword_6654B8, dword_6654BC, dword_6654C0, dword_6654C4;      /* states of the drawing before an effect */
static int dword_6654E0, dword_6654E4;                                  /* light of this pass */

typedef struct EffectLight { Vec4 dir, colour, unk20; } EffectLight;    /* 48 bytes */
#define LIGHT(i) (((EffectLight *)&dword_665308[1])[i])

extern int dword_4B9184, dword_4B9188;

extern int dword_6654E8[];      /* header of a cube texture */
extern int dword_665504[];
extern struct { int format, size; } dword_4BFC10[];
extern float dword_4D1988, dword_4D198C, dword_4D1990;

/* the XDK's own copies of the states, written by its inline functions */
extern int dword_3E3AB8;            /* which have changed */
extern int dword_3E3AC0[4][32];     /* states of each texture stage */
extern int dword_3E3E98, dword_3E3E9C;

/* vertex programs: a word with the number of instructions, then four words for each */
extern int unk_4B9190[1 + 10 * 4], unk_4B9238[1 + 15 * 4], unk_4B9510[1 + 35 * 4], unk_4B9748[1 + 36 * 4], unk_4B9990[1 + 37 * 4], unk_4B9BE8[1 + 24 * 4];
extern int unk_4B9EF8[1 + 26 * 4], unk_4BA248[1 + 40 * 4], unk_4BA628[1 + 42 * 4], unk_4BAE18[1 + 9 * 4], unk_4BAEB0[1 + 13 * 4], unk_4BAF88[1 + 26 * 4];
extern int unk_4BB130[1 + 29 * 4], unk_4BB3F8[1 + 13 * 4], unk_4BBB90[1 + 6 * 4], unk_4BBBF8[1 + 4 * 4], unk_4BC000[1 + 34 * 4], unk_4BC408[1 + 9 * 4];
extern int unk_4BC4A0[1 + 11 * 4], unk_4BC828[1 + 49 * 4], unk_4BCB40[1 + 49 * 4], unk_4BCE58[1 + 49 * 4], unk_4BD170[1 + 24 * 4], unk_4BD2F8[1 + 24 * 4];
extern int unk_4BD480[1 + 24 * 4], unk_4BDAB8[1 + 14 * 4], unk_4BDBA0[1 + 15 * 4], unk_4BDC98[1 + 12 * 4], unk_4BDE50[1 + 27 * 4], unk_4BE0F8[1 + 12 * 4];
extern int unk_4BE1C0[1 + 37 * 4], unk_4BE418[1 + 5 * 4], unk_4BEB00[1 + 12 * 4], unk_4BEBC8[1 + 13 * 4], unk_4BECA0[1 + 13 * 4], unk_4BED78[1 + 18 * 4];
extern int unk_4BEEA0[1 + 39 * 4], unk_4BF118[1 + 45 * 4], unk_4BF3F0[1 + 15 * 4], unk_4BF4E8[1 + 21 * 4], unk_4BF730[1 + 9 * 4], unk_4BF9A8[1 + 8 * 4];
/* pixel programs: the 60 words of a D3DPIXELSHADERDEF */
extern int unk_4B9330[60], unk_4BAA58[60], unk_4BAB48[60], unk_4BAC38[60], unk_4BAD28[60], unk_4BB308[60], unk_4BB9B0[60], unk_4BBC40[60];
extern int unk_4BBD30[60], unk_4BBE20[60], unk_4BBF10[60], unk_4BC228[60], unk_4BC318[60], unk_4BC558[60], unk_4BC648[60], unk_4BC738[60];
extern int unk_4BD608[60], unk_4BD6F8[60], unk_4BD7E8[60], unk_4BD8D8[60], unk_4BD9C8[60], unk_4BDD60[60], unk_4BE008[60], unk_4BE470[60];
extern int unk_4BE560[60], unk_4BE650[60], unk_4BE740[60], unk_4BE830[60], unk_4BE920[60], unk_4BEA10[60], unk_4BF640[60], unk_4BF7C8[60];
extern int unk_4BF8B8[60], unk_4BFA30[60], unk_4BFB20[60];

void __fastcall D3DDevice_SetVertexShaderConstant1Fast(int reg, void *data);
void __fastcall D3DDevice_SetVertexShaderConstant4(int reg, void *data);
void __fastcall D3DDevice_SetVertexShaderConstantNotInlineFast(int reg, void *data, int count);
void __stdcall D3DDevice_SetPixelShaderConstant(int reg, void *data, int count);
void __stdcall D3DDevice_SetTexture(int stage, void *texture);
void __stdcall D3DDevice_SetVertexData2f(int reg, float a, float b);
void __stdcall D3DDevice_SetVertexDataColor(int reg, unsigned int colour);
void __stdcall D3DResource_Register(void *resource, void *data);
int  __stdcall XGSetCubeTextureHeader(int edge, int levels, int usage, int format, int pool, void *texture, int data, int pitch);


#define PIXEL(program) sub_22720(program)
#define VERTEX(program) sub_226E0(program, 0, 1)
#define NO_TEXTURE(stage) sub_22790(0, stage)

/* a matrix for the vertex shader, as it is or transposed */
#define MATRIX(reg, m) \
    if (m) \
        D3DDevice_SetVertexShaderConstantNotInlineFast(reg, m, 16);
#define TURNED(reg, m) \
    if (m) { \
        sub_1530E0(turned, m); \
        D3DDevice_SetVertexShaderConstantNotInlineFast(reg, turned, 16); \
    }

static __forceinline void stageState(int stage, int state, int value)
{
    dword_3E3AB8 |= 1 << stage;
    dword_3E3AC0[stage][state] = value;
}

/* a texture for one of the four stages; numbers below 0 are the targets of the drawing */
static void sub_2A630(int texture, int stage)
{
    if (texture == -1 || texture >= g_texTable->count) {
        sub_22790(0, stage);
    } else if (texture >= 0) {
        sub_22790(&g_texTable->info[texture], stage);
    } else {
        if (texture == -8)
            return;
        switch (texture) {
        case -2:
            sub_22790(&g_texTable->info[dword_4E0D6C], stage);
            break;
        case -5:
            sub_22790(&unk_563120[1 - sub_22950()], stage);
            break;
        case -4:
        case -3:
            break;
        default:
            sub_22790(&unk_563120[sub_22950()], stage);
            break;
        }
    }
}

static __forceinline int isPowerOf2(unsigned int n)
{
    return n && (n & (~n + 1)) == n;
}

/* the four neighbours of a point of a texture, for blurring */
static void sub_2A6D0(int kind, int texture, float scale)
{
    float offset[4][4];
    float width, height, u, v;
    int i;
    memset(offset, 0, sizeof(offset));
    width = (float)(unsigned int)texGetWidth(texture);
    height = (float)(unsigned int)texGetHeight(texture);
    if (isPowerOf2((unsigned int)width) && isPowerOf2((unsigned int)height)) {
        u = 1.0f / width;
        v = 1.0f / height;
    } else {
        u = 1.0f;
        v = 1.0f;
    }
    switch (kind) {
    case 0:
        offset[0][0] = 0.0f - u;
        offset[1][0] = u;
        offset[2][1] = v;
        offset[3][1] = 0.0f - v;
        break;
    case 1:
        offset[0][1] = 0.0f - v;
        offset[1][0] = u;
        offset[2][1] = v;
        offset[3][0] = 0.0f - u;
        break;
    case 3:
        offset[1][0] = 0.0f - u;
        offset[1][1] = 0.0f - v;
        offset[2][0] = u;
        offset[2][1] = 0.0f - v;
        offset[3][0] = u;
        offset[3][1] = v;
        break;
    case 4:
        offset[1][0] = 0.0f - u;
        offset[1][1] = v;
        break;
    case 2:
        offset[2][1] = v * 2.0f;
        offset[1][1] = v * 3.0f;
        offset[3][1] = v;
        offset[0][1] = v * 4.0f;
        break;
    }
    for (i = 0; i < 4; i++) {
        offset[i][0] *= scale;
        offset[i][1] *= scale;
    }
    D3DDevice_SetVertexShaderConstantNotInlineFast(17, offset, 16);
}

#define IS_LIT(i) (LIGHT(i).colour.x * LIGHT(i).colour.x + LIGHT(i).colour.y * LIGHT(i).colour.y + LIGHT(i).colour.z * LIGHT(i).colour.z > 0.0f)

static __forceinline void setAll(Vec4 *v, float f)
{
    v->x = f;
    v->y = f;
    v->z = f;
    v->w = f;
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define CLAMP1(v) MAX(-1.0f, MIN(1.0f, v))

void sub_2A900(void)
{
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    PIXEL(unk_4B9330);
    VERTEX(unk_4B9190);
}

void sub_2A940(void)
{
    float turned[16];
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x3C, dword_665268[0])
    TURNED(0x40, dword_665268[1])
    TURNED(0x44, dword_665268[2])
    TURNED(0x48, dword_665268[3])
    PIXEL(unk_4B9330);
    VERTEX(unk_4B9238);
}

void sub_2AA00(void)
{
    float scale[4] = { 1.0f, 0.15f, 0.4f, 0.0f };
    float ones[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float turned[16];
    PIXEL(unk_4BD608);
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    TURNED(0x48, dword_665268[9])
    D3DDevice_SetVertexShaderConstant1Fast(15, &dword_6653A8);
    D3DDevice_SetVertexShaderConstant1Fast(21, scale);
    D3DDevice_SetVertexShaderConstant1Fast(25, ones);
}

void sub_2AAE0(void)
{
    float scale[4] = { 1.0f, 0.15f, 0.4f, 0.0f };
    float ones[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float turned[16];
    PIXEL(unk_4BD608);
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x40, dword_665268[1])
    MATRIX(0x44, dword_665268[2])
    TURNED(0x48, dword_665268[9])
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    D3DDevice_SetVertexShaderConstant1Fast(15, &dword_6653A8);
    D3DDevice_SetVertexShaderConstant1Fast(21, scale);
    D3DDevice_SetVertexShaderConstant1Fast(25, ones);
}

void sub_2ABE0(void)
{
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x40, dword_665268[1])
    MATRIX(0x44, dword_665268[2])
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    PIXEL(unk_4B9330);
    VERTEX(unk_4B9510);
}

void sub_2AC50(void)
{
    float turned[16];
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x40, dword_665268[1])
    MATRIX(0x44, dword_665268[2])
    TURNED(0xA0, dword_665268[5])
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    PIXEL(unk_4B9330);
    VERTEX(unk_4B9748);
}

void sub_2ACE0(void)
{
    sub_2A630(dword_6652E0[0], 0);
    sub_2A630(dword_4B9184, 1);
    MATRIX(0x40, dword_665268[1])
    MATRIX(0x44, dword_665268[2])
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    PIXEL(unk_4BAA58);
    VERTEX(unk_4B9BE8);
}

void sub_2AD60(void)
{
    float turned[16];
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x3C, dword_665268[0])
    TURNED(0x40, dword_665268[1])
    TURNED(0x44, dword_665268[2])
    TURNED(0x48, dword_665268[3])
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    PIXEL(unk_4B9330);
    VERTEX(unk_4B9990);
}

void sub_2AE30(void)
{
    float turned[16];
    sub_2A630(dword_6652E0[0], 0);
    sub_2A630(dword_4B9184, 1);
    MATRIX(0x3C, dword_665268[0])
    TURNED(0x40, dword_665268[1])
    TURNED(0x44, dword_665268[2])
    TURNED(0x48, dword_665268[3])
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    PIXEL(unk_4BAA58);
    VERTEX(unk_4B9EF8);
}

void sub_2AF10(void)
{
    sub_2A630(dword_6652E0[0], 0);
    NO_TEXTURE(1);
    D3DDevice_SetTexture(1, dword_6654E8);
    sub_2A630(dword_4B9184, 3);
    MATRIX(0x44, dword_665268[2])
    MATRIX(0x40, dword_665268[1])
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    PIXEL(unk_4BAB48);
    VERTEX(unk_4BA248);
    D3DDevice_SetPixelShaderConstant(0, &dword_665308[2], 1);
}

void sub_2AFB0(void)
{
    float turned[16];
    sub_2A630(dword_6652E0[0], 0);
    NO_TEXTURE(1);
    D3DDevice_SetTexture(1, dword_6654E8);
    sub_2A630(dword_4B9184, 3);
    MATRIX(0x3C, dword_665268[0])
    TURNED(0x40, dword_665268[1])
    TURNED(0x44, dword_665268[2])
    TURNED(0x48, dword_665268[3])
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    PIXEL(unk_4BAB48);
    VERTEX(unk_4BA628);
    D3DDevice_SetPixelShaderConstant(0, &dword_665308[2], 1);
}

void sub_2B0B0(void)
{
    MATRIX(0x44, dword_665268[2])
    MATRIX(0x40, dword_665268[1])
    D3DDevice_SetVertexShaderConstant1Fast(0, &dword_665308[0]);
    PIXEL(unk_4BAD28);
    VERTEX(unk_4BAE18);
}

void sub_2B110(void)
{
    float turned[16];
    MATRIX(0x3C, dword_665268[0])
    TURNED(0x40, dword_665268[1])
    TURNED(0x44, dword_665268[2])
    TURNED(0x48, dword_665268[3])
    D3DDevice_SetVertexShaderConstant1Fast(0, &dword_665308[0]);
    PIXEL(unk_4BAD28);
    VERTEX(unk_4BAEB0);
}

void sub_2B1D0(int pass)
{
    if (pass == 0) {
        sub_2A630(dword_6652E0[0], 0);
        sub_2A630(dword_6652E0[1], 1);
        NO_TEXTURE(2);
        D3DDevice_SetTexture(2, dword_6654E8);
        MATRIX(0x44, dword_665268[2])
        MATRIX(0x40, dword_665268[1])
        stageState(2, 3, 1);
        stageState(2, 4, 1);
        PIXEL(unk_4BB308);
        VERTEX(unk_4BAF88);
        D3DDevice_SetPixelShaderConstant(0, &dword_665308[0], 1);
        dword_6654E0 = 0;
        dword_6654B8 = -1;
    } else if (pass == 1) {
        float black[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        dword_6654B8 = stateSet(14, 1);
        dword_6654BC = stateSet(7, 1);
        dword_6654C0 = stateSet(0, 1);
        dword_6654C4 = stateSet(4, 0x8006);
        sub_214C0();
        D3DDevice_SetPixelShaderConstant(0, black, 1);
    }
    /* the next light that shines */
    while (dword_6654E0 < 3 && LIGHT(dword_6654E0).colour.x * LIGHT(dword_6654E0).colour.x + LIGHT(dword_6654E0).colour.y * LIGHT(dword_6654E0).colour.y
            + LIGHT(dword_6654E0).colour.z * LIGHT(dword_6654E0).colour.z < 0.0001f)
        dword_6654E0++;
    D3DDevice_SetPixelShaderConstant(1, &LIGHT(dword_6654E0).colour, 1);
    D3DDevice_SetVertexShaderConstantNotInlineFast(1, &LIGHT(dword_6654E0), 12);
}

/* a pass for each light that shines, one at least */
int sub_2B3B0(void)
{
    int n = IS_LIT(0);
    n += IS_LIT(1);
    n += IS_LIT(2);
    return n > 1 ? n : 1;
}

void sub_2B490(int pass)
{
    float turned[16];
    if (pass == 0) {
        sub_2A630(dword_6652E0[0], 0);
        sub_2A630(dword_6652E0[1], 1);
        NO_TEXTURE(2);
        D3DDevice_SetTexture(2, dword_6654E8);
        MATRIX(0x3C, dword_665268[0])
        TURNED(0x40, dword_665268[1])
        TURNED(0x44, dword_665268[2])
        TURNED(0x48, dword_665268[3])
        stageState(2, 3, 1);
        stageState(2, 4, 1);
        PIXEL(unk_4BB308);
        VERTEX(unk_4BB130);
        D3DDevice_SetPixelShaderConstant(0, &dword_665308[0], 1);
        dword_6654E4 = 0;
        dword_6654B8 = -1;
    } else if (pass == 1) {
        float black[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        dword_6654B8 = stateSet(14, 1);
        dword_6654BC = stateSet(7, 1);
        dword_6654C0 = stateSet(0, 1);
        dword_6654C4 = stateSet(4, 0x8006);
        sub_214C0();
        D3DDevice_SetPixelShaderConstant(0, black, 1);
    }
    /* the next light that shines */
    while (dword_6654E4 < 3 && LIGHT(dword_6654E4).colour.x * LIGHT(dword_6654E4).colour.x + LIGHT(dword_6654E4).colour.y * LIGHT(dword_6654E4).colour.y
            + LIGHT(dword_6654E4).colour.z * LIGHT(dword_6654E4).colour.z < 0.0001f)
        dword_6654E4++;
    D3DDevice_SetPixelShaderConstant(1, &LIGHT(dword_6654E4).colour, 1);
    D3DDevice_SetVertexShaderConstantNotInlineFast(1, &LIGHT(dword_6654E4), 12);
}

void sub_2B6D0(void)
{
    if (dword_6654B8 != -1) {
        stateSet(14, dword_6654B8);
        stateSet(7, dword_6654BC);
        stateSet(0, dword_6654C0);
        stateSet(4, dword_6654C4);
        sub_214C0();
    }
}

int sub_2B720(void)
{
    int n = (dword_665408 + 1) / 2;
    return n >= 1 ? n : 1;
}

void sub_2B740(void)
{
    if (dword_665408 > 2) {
        stateSet(14, dword_6654B8);
        stateSet(7, dword_6654BC);
        stateSet(0, dword_6654C0);
        stateSet(4, dword_6654C4);
        sub_214C0();
    }
}

void sub_2B790(int pass)
{
    if (pass == 0) {
        sub_2A630(dword_6652E0[0], 0);
        MATRIX(0x44, dword_665268[2])
        MATRIX(0x40, dword_665268[1])
        D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
        PIXEL(unk_4B9330);
        VERTEX(unk_4B9510);
    } else if (pass == 1) {
        dword_6654B8 = stateSet(14, 0x302);
        dword_6654BC = stateSet(7, 1);
        dword_6654C0 = stateSet(0, 1);
        dword_6654C4 = stateSet(4, 0x8006);
        sub_214C0();
        sub_2A630(dword_6652E0[2], 0);
        NO_TEXTURE(1);
        D3DDevice_SetTexture(1, dword_6654E8);
        sub_2A630(dword_4B9184, 3);
        PIXEL(unk_4BAC38);
        VERTEX(unk_4BA248);
    } else if (pass > 1) {
        D3DDevice_SetVertexShaderConstantNotInlineFast(0, &LIGHT(pass), 12);
    }
}

void sub_2B8B0(void)
{
    stateSet(14, dword_6654B8);
    stateSet(7, dword_6654BC);
    stateSet(0, dword_6654C0);
    stateSet(4, dword_6654C4);
    sub_214C0();
}

void sub_2B900(int pass)
{
    float turned[16];
    if (pass == 0) {
        sub_2A630(dword_6652E0[0], 0);
        MATRIX(0x3C, dword_665268[0])
        TURNED(0x40, dword_665268[1])
        D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
        PIXEL(unk_4B9330);
        VERTEX(unk_4B9990);
    } else if (pass == 1) {
        dword_6654B8 = stateSet(14, 0x302);
        dword_6654BC = stateSet(7, 1);
        dword_6654C0 = stateSet(0, 1);
        dword_6654C4 = stateSet(4, 0x8006);
        sub_214C0();
        sub_2A630(dword_6652E0[2], 0);
        NO_TEXTURE(1);
        D3DDevice_SetTexture(1, dword_6654E8);
        sub_2A630(dword_4B9184, 3);
        PIXEL(unk_4BAC38);
        VERTEX(unk_4BA628);
    } else if (pass > 1) {
        D3DDevice_SetVertexShaderConstantNotInlineFast(0, &LIGHT(pass), 12);
    }
}

void sub_2BA40(void)
{
    stateSet(14, dword_6654B8);
    stateSet(7, dword_6654BC);
    stateSet(0, dword_6654C0);
    stateSet(4, dword_6654C4);
}

void sub_2BA80(void)
{
    int i;
    PIXEL(unk_4BBC40);
    VERTEX(unk_4BBB90);
    for (i = 0; i < 4; i++) {
        sub_2A630(dword_6652E0[0], i);
        if (isPowerOf2(texGetWidth(dword_6652E0[0])) && isPowerOf2(texGetHeight(dword_6652E0[0]))) {
            stageState(i, 0, 1);
            stageState(i, 1, 1);
        }
        stageState(i, 5, 0);
    }
    sub_2A6D0(1, dword_6652E0[0], dword_665478);
}

void sub_2BC90(void)
{
    int i;
    PIXEL(unk_4BBC40);
    VERTEX(unk_4BBB90);
    for (i = 0; i < 4; i++) {
        sub_2A630(dword_6652E0[0], i);
        stageState(i, 5, 0);
    }
    sub_2A6D0(2, dword_6652E0[0], 1.0f);
}

void sub_2BDE0(void)
{
    NO_TEXTURE(1);
    NO_TEXTURE(2);
    NO_TEXTURE(3);
    stageState(0, 5, 2);
    stageState(1, 5, 2);
    stageState(2, 5, 2);
    stageState(3, 5, 2);
}

void sub_2BE30(int pass)
{
    VERTEX(unk_4BBBF8);
    PIXEL(unk_4BBD30);
    sub_2A630(dword_6652E0[0], 0);
    D3DDevice_SetPixelShaderConstant(0, &dword_665308[0], 1);
    stageState(0, 0, 1);
    stageState(0, 1, 1);
    if (pass == 0) {
        dword_6654B8 = stateSet(0, 1);
        dword_6654BC = stateSet(14, 1);
        dword_6654C0 = stateSet(7, 1);
        sub_214C0();
    }
}

void sub_2BED0(void)
{
    stateSet(0, dword_6654B8);
    stateSet(14, dword_6654BC);
    stateSet(7, dword_6654C0);
    sub_214C0();
}

void sub_2BF10(int pass)
{
    VERTEX(unk_4BBB90);
    if (pass == 0) {
        PIXEL(unk_4BBE20);
        sub_2A6D0(3, dword_6652E0[0], 1.0f);
        D3DDevice_SetPixelShaderConstant(0, &dword_665308[0], 1);
        sub_2A630(dword_6652E0[0], 0);
        sub_2A630(dword_6652E0[0], 1);
        sub_2A630(dword_6652E0[0], 2);
        sub_2A630(dword_6652E0[0], 3);
    } else if (pass == 1) {
        PIXEL(unk_4BBF10);
        sub_2A6D0(4, dword_6652E0[1], 1.0f);
        D3DDevice_SetPixelShaderConstant(0, &dword_665308[1], 1);
        D3DDevice_SetPixelShaderConstant(1, &dword_665308[2], 1);
        D3DDevice_SetPixelShaderConstant(2, &dword_665308[3], 1);
        sub_2A630(dword_6652E0[0], 0);
        sub_2A630(dword_6652E0[1], 1);
        NO_TEXTURE(2);
        NO_TEXTURE(3);
    }
}

void sub_2C1B0(int pass)
{
    if (pass == 0) {
        PIXEL(unk_4BC228);
        VERTEX(unk_4BC000);
        sub_2A630(dword_6652E0[0], 0);
        NO_TEXTURE(1);
        NO_TEXTURE(2);
        sub_2A630(dword_6652E0[3], 3);
        stageState(0, 0, 1);
        stageState(0, 1, 1);
        stageState(3, 0, 3);
        stageState(3, 1, 3);
        dword_6654B8 = stateSet(0, 1);
        dword_6654BC = stateSet(14, 0x303);
        dword_6654C0 = stateSet(7, 0x302);
        dword_6654C4 = stateSet(13, 1);
        MATRIX(0x44, dword_665268[2])
        sub_214C0();
    }
    D3DDevice_SetVertexShaderConstant1Fast(15, &dword_665308[0]);
    D3DDevice_SetVertexShaderConstant1Fast(21, &dword_665308[1]);
    D3DDevice_SetPixelShaderConstant(0, &dword_665308[2], 1);
}

void sub_2C2D0(void)
{
    NO_TEXTURE(3);
    stateSet(0, dword_6654B8);
    stateSet(14, dword_6654BC);
    stateSet(7, dword_6654C0);
    stateSet(13, dword_6654C4);
    sub_214C0();
}

void sub_2C320(void)
{
    float blend[4] = { 0.6f, 0.0f, 0.0f, 0.0f };
    PIXEL(unk_4BC318);
    VERTEX(unk_4BBB90);
    sub_2A630(dword_6652E0[0], 0);
    sub_2A630(dword_6652E0[0], 1);
    sub_2A630(dword_6652E0[0], 2);
    sub_2A630(dword_6652E0[0], 3);
    D3DDevice_SetPixelShaderConstant(0, blend, 1);
    blend[1] = blend[0];
    blend[0] = 0.0f;
    D3DDevice_SetPixelShaderConstant(1, blend, 1);
    sub_2A6D0(0, dword_6652E0[0], 1.0f);
    MATRIX(0x3C, dword_665268[0])
}

void sub_2C400(void)
{
    NO_TEXTURE(1);
    NO_TEXTURE(2);
    NO_TEXTURE(3);
}

void sub_2C420(void)
{
    PIXEL(unk_4B9330);
    VERTEX(unk_4BC408);
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
}

void sub_2C460(void)
{
    float turned[16];
    PIXEL(unk_4B9330);
    VERTEX(unk_4BC4A0);
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    TURNED(0xA0, dword_665268[5])
}

void sub_2C4D0(void)
{
    PIXEL(unk_4BC558);
    VERTEX(unk_4BBBF8);
    D3DDevice_SetPixelShaderConstant(0, &dword_665308[0], 1);
}

void sub_2C500(void)
{
    PIXEL(unk_4BC648);
    VERTEX(unk_4BBBF8);
    D3DDevice_SetPixelShaderConstant(0, &dword_665308[0], 1);
}

void sub_2C530(void)
{
    NO_TEXTURE(1);
    NO_TEXTURE(2);
}

void sub_2C550(void)
{
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    PIXEL(unk_4BC738);
    VERTEX(unk_4B9190);
    D3DDevice_SetPixelShaderConstant(0, &dword_665308[0], 1);
}

void sub_2C5A0(void)
{
    Vec4 a, b, c;
    PIXEL(unk_4BD6F8);
    VERTEX(unk_4BBBF8);
    setAll(&a, dword_4D1988);
    setAll(&b, dword_4D198C * (1.0f / 255.0f));
    setAll(&c, dword_4D1990);
    D3DDevice_SetPixelShaderConstant(1, &a, 1);
    D3DDevice_SetPixelShaderConstant(2, &b, 1);
    D3DDevice_SetPixelShaderConstant(4, &c, 1);
    stageState(0, 0, 3);
    stageState(0, 1, 3);
}

void sub_2C680(void)
{
    float glow[4] = { 0.039215688f, 0.039215688f, 0.039215688f, 0.039215688f };
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    PIXEL(unk_4B9330);
    VERTEX(unk_4BDAB8);
    D3DDevice_SetVertexShaderConstant1Fast(25, &dword_665308[0]);
    D3DDevice_SetVertexShaderConstant1Fast(21, &dword_665308[1]);
    D3DDevice_SetVertexShaderConstant1Fast(0, glow);
}

void sub_2C710(void)
{
    float glow[4] = { 0.039215688f, 0.039215688f, 0.039215688f, 0.039215688f };
    float turned[16];
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    TURNED(0xA0, dword_665268[5])
    PIXEL(unk_4B9330);
    VERTEX(unk_4BDBA0);
    D3DDevice_SetVertexShaderConstant1Fast(25, &dword_665308[0]);
    D3DDevice_SetVertexShaderConstant1Fast(21, &dword_665308[1]);
    D3DDevice_SetVertexShaderConstant1Fast(0, glow);
}

void sub_2C7D0(void)
{
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    PIXEL(unk_4B9330);
    VERTEX(unk_4BDC98);
    D3DDevice_SetVertexShaderConstant1Fast(25, &dword_665308[0]);
    D3DDevice_SetVertexShaderConstant1Fast(0, &dword_665308[1]);
}

void sub_2C830(void)
{
    float turned[16];
    float grey[4];
    sub_2A630(dword_6652E0[0], 1);
    sub_2A630(dword_4B9188, 2);
    MATRIX(0x44, dword_665268[2])
    TURNED(0xA0, dword_665268[5])
    PIXEL(unk_4BB9B0);
    VERTEX(unk_4BB3F8);
    D3DDevice_SetVertexShaderConstant1Fast(26, &dword_665308[0]);
    grey[0] = grey[1] = grey[2] = grey[3] = 0.1171875f;
    D3DDevice_SetPixelShaderConstant(0, grey, 1);
}

/* a surface that follows several bones */
void sub_2C8F0(void)
{
    float turned[16];
    int i, count = dword_665408;
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x3C, dword_665268[0])
    for (i = 0; i < count; i++) {
        float *matrix = dword_665268[1 + i];
        TURNED(0x40 + i * 4, matrix)
    }
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    PIXEL(unk_4BDD60);
    VERTEX(unk_4BDE50);
}

void sub_2C990(void)
{
    float colour[4];
    colour[0] = 0.0f;
    colour[1] = 0.0f;
    colour[2] = 0.0f;
    colour[3] = ((float)((unsigned int)sub_19D60() & 0xFF)) / 127.0f;
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    PIXEL(unk_4BD7E8);
    VERTEX(unk_4B9190);
    D3DDevice_SetPixelShaderConstant(0, colour, 1);
}

void sub_2CA20(void)
{
    float colour[4];
    float turned[16];
    colour[0] = 0.0f;
    colour[1] = 0.0f;
    colour[2] = 0.0f;
    colour[3] = ((float)((unsigned int)sub_19D60() & 0xFF)) / 127.0f;
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    TURNED(0xA0, dword_665268[5])
    PIXEL(unk_4BD7E8);
    VERTEX(unk_4BC4A0);
    D3DDevice_SetPixelShaderConstant(0, colour, 1);
}

void sub_2CAE0(void)
{
    float colour[4] = { 0.0f, 0.0f, 0.0f, 0.5f };
    float turned[16];
    sub_2A630(dword_6652E0[0], 0);
    sub_2A630(dword_6652E0[3], 1);
    MATRIX(0x44, dword_665268[2])
    TURNED(0xA0, dword_665268[8])
    PIXEL(unk_4BE008);
    VERTEX(unk_4BE0F8);
    D3DDevice_SetPixelShaderConstant(0, colour, 1);
}

void sub_2CB90(void)
{
    float turned[16];
    sub_2A630(dword_6652E0[0], 0);
    sub_2A630(dword_6652E0[3], 1);
    MATRIX(0x44, dword_665268[2])
    MATRIX(0x40, dword_665268[1])
    TURNED(0xA0, dword_665268[8])
    D3DDevice_SetVertexShaderConstantNotInlineFast(0, dword_665308, 40);
    PIXEL(unk_4BE008);
    VERTEX(unk_4BE1C0);
}

void sub_2CC30(void)
{
    switch (dword_665408) {
    case -1:
        PIXEL(unk_4B9330);
        break;
    case 0:
        PIXEL(unk_4BE470);
        break;
    case 1:
        PIXEL(unk_4BE560);
        break;
    case 2:
        PIXEL(unk_4BE650);
        break;
    case 3:
        PIXEL(unk_4BE740);
        break;
    case 4:
        PIXEL(unk_4BE830);
        break;
    case 5:
        PIXEL(unk_4BE920);
        break;
    case 6:
        PIXEL(unk_4BEA10);
        break;
    }
    VERTEX(unk_4BE418);
    sub_22790(dword_55FB7C[0], 0);
}

void sub_2CCC0(void)
{
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    D3DDevice_SetVertexShaderConstant1Fast(25, &dword_665308[0]);
    PIXEL(unk_4B9330);
    VERTEX(unk_4BEB00);
}

void sub_2CD10(void)
{
    float turned[16];
    sub_2A630(dword_6652E0[0], 0);
    MATRIX(0x44, dword_665268[2])
    TURNED(0xA0, dword_665268[5])
    D3DDevice_SetVertexShaderConstant1Fast(25, &dword_665308[0]);
    PIXEL(unk_4B9330);
    VERTEX(unk_4BEBC8);
}

void sub_2CD90(void)
{
    sub_2A630(dword_6652E0[0], 0);
    sub_2A630(dword_6652E0[1], 1);
    PIXEL(unk_4BD8D8);
    VERTEX(unk_4BBBF8);
}

void sub_2CDD0(void)
{
    NO_TEXTURE(1);
}

void sub_2CDE0(void)
{
    sub_2A630(dword_6652E0[0], 0);
    PIXEL(unk_4BD9C8);
    VERTEX(unk_4BBBF8);
}

void sub_2CE10(void)
{
    D3DDevice_SetVertexShaderConstant1Fast(13, &dword_665308[0]);
    if (dword_66540C)
        D3DDevice_SetVertexDataColor(2, dword_665448);
    if (dword_665410) {
        D3DDevice_SetVertexData2f(13, dword_665478, dword_665478);
        dword_3E3AB8 |= 0x100;
        dword_3E3E98 = 1;
        dword_3E3AB8 |= 0x800;
        dword_3E3E9C = 1;
        NO_TEXTURE(0);
        sub_2A630(dword_6652E0[0], 3);
        PIXEL(unk_4BF640);
    } else {
        sub_2A630(dword_6652E0[0], 0);
        PIXEL(unk_4B9330);
    }
    if (dword_665408) {
        D3DDevice_SetVertexShaderConstant1Fast(39, &dword_665308[1]);
        D3DDevice_SetVertexShaderConstant1Fast(40, &dword_665308[2]);
        if (dword_665410)
            VERTEX(unk_4BF4E8);
        else
            VERTEX(unk_4BF118);
    } else {
        if (dword_665410)
            VERTEX(unk_4BF3F0);
        else
            VERTEX(unk_4BEEA0);
    }
}

void sub_2CF30(void)
{
    if (dword_665410) {
        dword_3E3AB8 |= 0x100;
        dword_3E3E98 = 0;
        dword_3E3AB8 |= 0x800;
        dword_3E3E9C = 0;
        NO_TEXTURE(3);
    }
}

void sub_2CF70(void)
{
    sub_2A630(dword_6652E0[0], 0);
    D3DDevice_SetVertexShaderConstant1Fast(13, &dword_665308[0]);
    PIXEL(unk_4B9330);
    if (dword_66540C)
        D3DDevice_SetVertexDataColor(2, dword_665448);
    if (dword_665408) {
        D3DDevice_SetVertexShaderConstant1Fast(39, &dword_665308[1]);
        D3DDevice_SetVertexShaderConstant1Fast(40, &dword_665308[2]);
        VERTEX(unk_4BED78);
    } else {
        VERTEX(unk_4BECA0);
    }
}

void sub_2D000(void)
{
    Vec4 a, b;
    sub_2A630(dword_6652E0[0], 0);
    VERTEX(unk_4BE418);
    PIXEL(unk_4BF8B8);
    setAll(&a, dword_665478);
    setAll(&b, dword_66547C);
    D3DDevice_SetPixelShaderConstant(0, &a, 1);
    D3DDevice_SetPixelShaderConstant(1, &b, 1);
}

/* one half of a blur, across or down */
void sub_2D0A0(int pass)
{
    Vec4 weight[4] = {
        { 0.25f, 0.25f, 0.25f, 0.25f }, { 0.25f, 0.25f, 0.25f, 0.25f }, { 0.25f, 0.25f, 0.25f, 0.25f }, { 0.25f, 0.25f, 0.25f, 0.25f }
    };
    sub_2A630(dword_6652E0[0], 0);
    sub_2A630(dword_6652E0[0], 1);
    sub_2A630(dword_6652E0[0], 2);
    sub_2A630(dword_6652E0[0], 3);
    VERTEX(unk_4BF730);
    PIXEL(unk_4BF7C8);
    if (pass) {
        Vec4 offset[4] = { { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 3.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f, 0.0f }, { 0.0f, -3.0f, 0.0f, 0.0f } };
        D3DDevice_SetVertexShaderConstant4(17, offset);
    } else {
        Vec4 offset[4] = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, { -3.0f, 0.0f, 0.0f, 0.0f } };
        D3DDevice_SetVertexShaderConstant4(17, offset);
    }
    D3DDevice_SetPixelShaderConstant(0, weight, 4);
}

int sub_2D270(void)
{
    return (int)ceil(dword_665408 * 0.25f);
}

/* up to four textures at a time on top of each other */
void sub_2D290(int pass)
{
    int i, first = pass * 4;
    for (i = 0; i < 4; i++) {
        int n = i + first;
        if (n >= dword_665408)
            break;
        sub_2A630(dword_6652E0[n], i);
    }
    VERTEX(unk_4BF9A8);
    switch (i) {
    case 4:
    case 3:
        PIXEL(unk_4BFB20);
        break;
    case 2:
        PIXEL(unk_4BFA30);
        break;
    case 1:
        PIXEL(unk_4B9330);
        break;
    }
}

void sub_2D320(void)
{
    VERTEX(unk_4BD170);
    sub_2AA00();
}

void sub_2D340(void)
{
    VERTEX(unk_4BD2F8);
    sub_2AA00();
}

void sub_2D360(void)
{
    VERTEX(unk_4BD480);
    sub_2AA00();
}

void sub_2D380(void)
{
    VERTEX(unk_4BC828);
    sub_2AAE0();
}

void sub_2D3A0(void)
{
    VERTEX(unk_4BCB40);
    sub_2AAE0();
}

void sub_2D3C0(void)
{
    VERTEX(unk_4BCE58);
    sub_2AAE0();
}

/* size of a cube texture */
int sub_2D3E0(unsigned short edge, unsigned short format)
{
    return XGSetCubeTextureHeader(edge, 1, 0, dword_4BFC10[format].format, 0, dword_665504, 0, edge * dword_4BFC10[format].size);
}

void sub_2D420(unsigned short edge, unsigned short format, void *texture, void *data)
{
    XGSetCubeTextureHeader(edge, 1, 0, dword_4BFC10[format].format, 0, texture, 0, edge * dword_4BFC10[format].size);
    D3DResource_Register(texture, data);
    FIELD(unsigned short, texture, 0x1A) = format;
    FIELD(unsigned short, texture, 0x18) = edge;
}

/* a direction as a colour */
unsigned int sub_2D480(float x, float y, float z)
{
    x = CLAMP1(x);
    y = CLAMP1(y);
    z = CLAMP1(z);
    return 0xFF000000 | (((unsigned int)(x * 127.0f + 128.0f) & 0xFF) << 16) | (((unsigned int)(y * 127.0f + 128.0f) & 0xFF) << 8)
        | ((unsigned int)(z * 127.0f + 128.0f) & 0xFF);
}
