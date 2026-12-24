/* The shaders of the ordinary state of the drawing: they are put together from pieces and assembled when a state is met for the first time. */
#include <xtl.h>
#include <xgraphics.h>
#include <string.h>
#include "types.h"
#include "prims.h"
#include "drawcalls.h"

void sub_389B0(int);                    /* empty */

/* a vertex shader */
typedef struct {
    XGBuffer *code;             /* 0x00 */
    unsigned int state;         /* 0x04 */
    unsigned int address;       /* 0x08 where the card has it, -1 = not */
    unsigned int length;        /* 0x0C */
} VertexShader;

/* a pixel shader */
typedef struct {
    XGBuffer *code;             /* 0x00 */
    unsigned int state;         /* 0x04 */
} PixelShader;

#define VERTEX_SHADERS 140
#define PIXEL_SHADERS 110
#define SHADER_ROOM 136                 /* instructions that the card has room for */

extern VertexShader  unk_55FC90[VERTEX_SHADERS];
extern PixelShader   unk_560550[PIXEL_SHADERS];
extern int           dword_5608C0;      /* vertex shaders that there are */
extern int           dword_5608C4;      /* and pixel shaders */
extern VertexShader *dword_5608CC;      /* in use */
extern int           dword_4B8D20, dword_4B8D24;        /* states of the two in use */
static unsigned int  dword_563010;      /* where the next one goes */

/* pieces of vertex shaders, as tokens */
extern DWORD dword_4B8714[37], dword_4B87B4[40], dword_4B8AA8[8], dword_4B8B64[3], dword_4B8888[11], dword_4B8AD4[20], dword_4B88BC[23], dword_4B8B2C[12];
extern DWORD dword_4B8600[3], dword_4B85EC[3], dword_4B8920[3];
extern DWORD dword_4B8CC4[4], dword_4B8BB0[4], dword_4B8C1C[17];
extern DWORD dword_4B8CDC[4], dword_4B8CF4[4], dword_4B8D0C[4], dword_4B8BCC[17];
extern DWORD dword_4B8934[91], dword_4B8654[46], dword_4B885C[9], dword_4B8614[8], dword_4B8B78[12];
extern DWORD dword_5608D0[2512];

static __inline int addPiece(DWORD *piece, int count, int n)
{
    memcpy(&dword_5608D0[n], piece, count * sizeof(DWORD));
    return n + count;
}
#define PIECE(p) n = addPiece(p, sizeof(p) / sizeof(DWORD), n);

static XGBuffer *sub_208B0(unsigned int state)
{
    int n = 1;
    XGBuffer *code = 0;
    int kind;

    memset(dword_5608D0, 0, sizeof(dword_5608D0));
    kind = state & 0x11F0;
    dword_5608D0[0] = 0xFFFE0101;
    if (kind == 0x190)
        PIECE(dword_4B8714)
    else if (kind == 0x1D0)
        PIECE(dword_4B87B4)
    else if (kind == 0x10)
        PIECE(dword_4B8AA8)
    else if (kind == 0x30)
        PIECE(dword_4B8B64)
    else if (kind == 0x50)
        PIECE(dword_4B8888)
    else if (kind == 0x90)
        PIECE(dword_4B8AD4)
    else if (kind == 0xD0)
        PIECE(dword_4B88BC)
    else if (kind == 0x1000)
        PIECE(dword_4B8B2C)
    if (state & 1)
        PIECE(dword_4B8600)
    else if (state & 2)
        PIECE(dword_4B85EC)
    else
        PIECE(dword_4B8920)
    if (state & 0x400000)
        PIECE(dword_4B8CC4)
    else if (state & 4)
        PIECE(dword_4B8BB0)
    else if (state & 0x10000)
        PIECE(dword_4B8C1C)
    if (state & 0x800000)
        PIECE(dword_4B8CDC)
    if (state & 0x1000000)
        PIECE(dword_4B8CF4)
    if (state & 0x2000000)
        PIECE(dword_4B8D0C)
    if (state & 0x8000)
        PIECE(dword_4B8BCC)
    if (state & 0x200)
        PIECE(dword_4B8934)
    else if (state & 0x400)
        PIECE(dword_4B8654)
    if (state & 0x4000000)
        PIECE(dword_4B885C)
    if (state & 8)
        PIECE(dword_4B8614)
    else if (!(state & 0x20))
        PIECE(dword_4B8B78)
    dword_5608D0[n++] = 0xFFFF;
    if (XGAssembleShader(0, dword_5608D0, n * sizeof(DWORD), 288, 0, &code, 0, 0, 0, 0, 0))
        sub_389B0(1);
    return code;
}

/* a place for a vertex shader that the card has not; those that stood there are gone */
static void sub_20C40(int i)
{
    VertexShader *s = &unk_55FC90[i];

    if (s->address == -1) {
        unsigned int end = dword_563010 + s->length;
        int k;

        if (end >= SHADER_ROOM) {
            dword_563010 = 0;
            end = s->length;
        }
        for (k = 0; k < dword_5608C0; k++)
            if (unk_55FC90[k].address != SHADER_ROOM && unk_55FC90[k].address <= end && unk_55FC90[k].address + unk_55FC90[k].length > dword_563010)
                unk_55FC90[k].address = -1;
        s->address = dword_563010;
        dword_563010 = end;
    }
}

static XGBuffer *sub_20CC0(unsigned int state)
{
    XGBuffer *code = 0;
    char text[2048];

    text[0] = 0;
    strcat(text, "xps.1.1\n");
    if (state & 0x80000000)
        strcat(text, "tex t0\ndp3 r1.rgb, c1, t0\nmov r0.a, t0.a\nadd t1.a, v0.a, v0.a\nlrp r0.rgb, t1.a, r1, t0\n");
    else {
        if (state & 0x800)
            strcat(text, "tex t0\ntex t1\nadd r1.rgb, t0, t1_bias\nmov r1.a, t0\nmul_x2 r0, v0, r1\n");
        else if (state & 0x10004) {
            if (state & 0x8000)
                strcat(text, "tex t0\ntex t3\nmov r1.a, t0.a\nlrp r1.rgb, t0.a, t0, t3\nmul_x2 r0, v0, r1\n");
            else if (state & 0x40000)
                strcat(text, "tex t0\nmul_x2 r0.rgb, v0, t0\nmov_x2 r0.a, v0.a\n");
            else
                strcat(text, "tex t0\nmul_x2 r0, v0, t0\n");
        } else if (!(state & 0x8000000))
            strcat(text, "mov_x2 r0, v0\n");
        if (state & 0x2000)
            strcat(text, "mov_x2 r0.a, c0\n");
        if (state & 0x4000)
            strcat(text, "mov_x2 r0.rgb, c1\n");
        if (state & 0x8000000)
            strcat(text, "mov_x2 r0.rgba, c6\n");
        if (state & 0x20000)
            strcat(text, "mov r0.rgb, r0.a\n");
        if (state & 0x40000000)
            strcat(text, "mul_x2 r0, r0, c1\n");
    }
    if (state & 0x4000000)
        strcat(text, "xfc fog_sat.a, fog_sat.rgb, r0_sat.rgb, zero_sat, zero_sat, zero_sat, r0_sat.a\n");
    else
        strcat(text, "xfc zero_sat, zero_sat, zero_sat, r0_sat.rgb, zero_sat, zero_sat, r0_sat.a\n");
    if (XGAssembleShader(0, text, strlen(text), 0, 0, &code, 0, 0, 0, 0, 0))
        sub_389B0(1);
    return code;
}

/* the pixel shader for a state */
void sub_20FE0(unsigned int state)
{
    PixelShader *s;
    int i;

    state &= 0xC83FE804;
    dword_4B8D24 = state;
    for (i = 0; i < dword_5608C4; i++) {
        s = &unk_560550[i];
        if (s->state == state) {
            XGBuffer *code = s->code;

            sub_22720(XGBuffer_GetBufferPointer(code));
            return;
        }
    }
    if (dword_5608C4 == PIXEL_SHADERS)
        sub_389B0(1);
    s = &unk_560550[dword_5608C4++];
    s->state = state;
    s->code = sub_20CC0(state);
    sub_22720(XGBuffer_GetBufferPointer(s->code));
}

/* forgets which shaders the card has */
void sub_21060(void)
{
    int i;
    for (i = 0; i < dword_5608C0; i++)
        unk_55FC90[i].address = -1;
    dword_4B8D20 = -1;
    dword_5608CC = 0;
    dword_4B8D24 = -1;
}

/* the shaders for a state */
void sub_210A0(unsigned int state)
{
    unsigned int key = state & 0xFFFD9FFF;
    VertexShader *s;
    XGBuffer *code;
    void *program;
    int i;

    if (key != dword_4B8D20) {
        dword_4B8D20 = key;
        for (i = 0; i < dword_5608C0; i++) {
            s = &unk_55FC90[i];
            if (s->state == key) {
                sub_20C40(i);
                dword_5608CC = s;
                code = s->code;
                program = XGBuffer_GetBufferPointer(code);
                sub_226E0(program, s->address, 1);
                sub_20FE0(state);
                return;
            }
        }
        if (dword_5608C0 == VERTEX_SHADERS)
            sub_389B0(1);
        s = &unk_55FC90[dword_5608C0++];
        s->state = key;
        s->code = sub_208B0(key);
        s->length = XGSUCode_GetVertexShaderLength(XGBuffer_GetBufferPointer(s->code));
        s->address = -1;
        sub_20C40(dword_5608C0 - 1);
        code = s->code;
        program = XGBuffer_GetBufferPointer(code);
        sub_226E0(program, s->address, 1);
        dword_5608CC = s;
    } else {
        code = dword_5608CC->code;
        program = XGBuffer_GetBufferPointer(code);
        sub_226E0(program, dword_5608CC->address, 1);
    }
    sub_20FE0(state);
}
