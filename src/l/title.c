/* the title sequence: spinning pictures in front of a camera that sways */
#include <math.h>
#include <string.h>
#include "front.h"
#include "menu.h"
#include "draw.h"
#include "game.h"
#include "maths.h"
#include "menulook.h"
#include "screen.h"
#include "system.h"
#include "title.h"
#include "spinner.h"
#include "texture.h"
#include "panels.h"
#include "nearby.h"
#include "menucalls.h"
#include "gamecalls.h"
#include "frontvars.h"

void sub_2D75B0(void), sub_2D95B0(void);
void sub_2D9300(Menu *menu), sub_2D9370(Menu *menu);
void sub_80800(int a), sub_80820(float a), sub_80840(float a);
void debugNull();
extern char  unk_789840[0x15C];
extern int   dword_78999C;
extern float dword_78982C, dword_789828, dword_789830, dword_789838, dword_7899A0;

/* the menus of the front end: how their lines and boxes look, and what turns in the title sequence behind them */
void sub_2D9650(void)
{
    int   pictures[2][20];      /* front and back (guess) */
    SpinPictures pair;
    float bottom;
    HelpLine *help;
    int   i, j;

    for (i = 0; i < 2; i++)
        for (j = 0; j < 20; j++)
            pictures[i][j] = 0;
    dword_789834 = memAlloc(sizeof(AttractState), 1);

    itemStyleCreate(0, -1);
    sub_805A0(0x5020);
    sub_80610(2.0f, 2.0f);
    sub_805D0(1.0f, 2.2f, 1.0f, 2.0f);
    sub_80630(6.5f, 6.5f);
    sub_80650(1.5f, 0.5f);
    sub_806F0(1, -3.0f, 0.0f, 0);
    sub_80670(0.0f, 0.6f, 0.25f, 0.25f);
    sub_80B30(17, 3, 4);
    sub_806B0(0.2f, 0.9f, 0.9f, 0.0f, 0.0f);
    sub_80730(0, (int)sub_2D8060, 0, (int)sub_2D7AE0, 0, (int)sub_2D9390);
    boxStyleCreate(0, -1);
    sub_809D0(0, 0x7878787F, 0x1E1E1E7F);
    sub_809D0(1, 0x7F7F7F7F, 0x05235A50);
    sub_809D0(2, 0x7F7F7F7F, 0x7F7F7F7F);
    sub_809D0(3, 0x2828287F, 0x2828287F);
    sub_809D0(4, 0x28283250, 0x0A0A1E40);
    sub_809F0(0, 0x1E2D4646);
    sub_809F0(1, 0x2D4B697F);
    sub_809F0(2, 0x69737F7F);
    sub_809F0(3, 0x1E283237);
    sub_80A10(2, 0x120A1B7F);
    sub_80A10(3, 0x0000007F);
    sub_80A10(4, 0x0014383C);
    sub_80A60(0x2D2F377F, 0x2D2F377F, 0x14151E7F, 0x14141E7F, 0x0000007F, 1.3f);
    sub_80AA0(0x484A5A7F, 0x1A1B227F, 1.33f);
    sub_80AD0(0x1E235A00, 0, 0);
    frameStyleCreate(-1, -1);
    frameStyleSet(20.0f, 20.0f, 20.0f, 20.0f);
    bottom = ((float)dword_7E71C8->height * 0.1375f - dword_7BA184) * dword_7BA030;
    dword_789834->unk650 = 0.1375f;
    sub_80820(17.0f);
    sub_80840(100.0f - bottom);
    sub_807A0((int)sub_2D91F0);
    sub_807C0((int)sub_2D82F0, (int)sub_2D82F0);
    sub_807E0(0);
    sub_80800((int)sub_2D9370);
    itemStyleCreate(1, 0);
    sub_80B30(17, 21, 4);
    menuStyleCreate(0, -1);
    menuStyleSetIds(-1, 0, 0);
    menuStyleSetIds(5, 1, 0);
    itemStyleCreate(2, 0);
    sub_805A0(0x1000);
    sub_80610(0.0f, 0.0f);
    sub_805D0(0.0f, 0.0f, 0.0f, 0.0f);
    sub_80630(0.0f, 0.0f);
    sub_80730(0, 0, 0, 0, 0, 0);
    sub_807A0((int)sub_2D9300);
    menuStyleCreate(1, 0);
    menuStyleSetIds(-1, 2, 0);
    menuStyleClearEdit();

    if (dword_79094C == 106 || dword_79094C == 107) {
        sub_2D95B0();
        return;
    }
    memset(unk_789840, 0, sizeof(unk_789840));
    dword_78999C = -64;
    dword_78982C = 0.0f;
    sub_C6390(1);
    dword_789828 = 0.0f;
    dword_789830 = 0.0f;
    dword_789838 = 0.0f;
    dword_7899A0 = 0.0f;
    pictures[0][0] = texGetId(730);
    pictures[0][1] = texGetId(731);
    texGetId(717);
    texGetId(709);
    pictures[0][10] = texGetId(713);
    pictures[0][11] = texGetId(710);
    pictures[0][12] = texGetId(711);
    pictures[0][13] = texGetId(712);
    pictures[0][14] = texGetId(11);
    pictures[0][15] = texGetId(707);
    pictures[0][16] = texGetId(732);
    pictures[0][17] = texGetId(710);
    pictures[0][18] = texGetId(733);
    pictures[0][19] = texGetId(734);
    sub_2DA830(&dword_789834->band[3], 1.3f, 3, 49, 0.25f, 0.4f, 1.0f, pictures[0][18], 0.0f, 1.0f, 2.0f, -2.0f, 0, 1, 0x547F7F7F);
    sub_2DA830(&dword_789834->band[4], 1.3f, 3, 49, -1.1f, 0.4f, 1.0f, pictures[0][18], 0.0f, 1.0f, 2.0f, -2.0f, 0, 1, 0x547F7F7F);
    sub_2DA830(&dword_789834->band[5], 1.3f, 3, 49, -0.95f, 0.45f, 1.0f, pictures[0][19], 0.0f, 1.0f, -3.0f, -3.0f, 0, 0, 0x547F7F7F);
    pair.first = pictures[0][16];
    pair.second = pictures[1][16];
    if ((char)sub_3C420())
        sub_2DAD90(&dword_789834->panel, 2.5f, 8, 8, -2.0f, 3.6f, -62.0f, 124.0f, 1.0f, -1.0f, 0.0f, 1.0f, 0.1f, &pair);
    else
        sub_2DAD90(&dword_789834->panel, 2.5f, 8, 8, -2.0f, 3.6f, -58.0f, 116.0f, 1.0f, -1.0f, 0.0f, 1.0f, 0.1f, &pair);
    dword_789834->panel.angle = 0.0f;
    sub_2DA830(&dword_789834->band[0], 1.3f, 3, 49, -0.5f, 0.5f, 1.0f, pictures[0][0], 0.0f, 0.99f, -3.0f, -3.0f, 0, 0, 0x7F7F7F7F);
    sub_2DA830(&dword_789834->band[2], 1.3f, 3, 49, -0.5f, 0.25f, 1.0f, pictures[0][17], 0.0f, 0.16667f, 2.0f, 2.0f, 0, 0, 0x7F7F7F7F);
    sub_2DA830(&dword_789834->band[1], 1.3f, 3, 49, -0.9f, 0.4f, 1.0f, pictures[0][1], 0.0f, 1.0f, -3.0f, -3.0f, 0, 0, 0x7F7F7F7F);
    dword_789834->band[1].speed = -0.15f;
    dword_789834->band[5].speed = 0.1f;
    dword_789834->band[0].speed = -0.3f;
    dword_789834->band[2].speed = 0.0f;
    pictures[0][0] = texGetId(714);
    pictures[0][1] = texGetId(715);
    pictures[0][2] = texGetId(716);
    pictures[0][3] = texGetId(717);
    pictures[0][4] = texGetId(718);
    pictures[0][5] = texGetId(719);
    pictures[0][6] = texGetId(720);
    pictures[0][7] = texGetId(721);
    pictures[0][8] = texGetId(721);
    pictures[0][9] = texGetId(735);
    pictures[1][0] = texGetId(722);
    pictures[1][1] = texGetId(723);
    pictures[1][2] = texGetId(724);
    pictures[1][3] = texGetId(725);
    pictures[1][4] = texGetId(726);
    pictures[1][5] = texGetId(727);
    pictures[1][6] = texGetId(728);
    pictures[1][7] = texGetId(729);
    dword_789834->tick = 1.0f;
    dword_789834->unk0C0 = 1.0f;
    dword_789834->time = 0.0f;
    dword_789834->hidden = 0.0f;
    for (i = 0; i < 8; i++) {
        pair.first = pictures[0][9];
        pair.second = pictures[0][9];
        sub_2DAD90(&dword_789834->panels[0][i], 1.3f, 4, 4, -0.5f, 0.64f, -18.82353f, 37.64706f, 1.0f, -1.0f, 0.0f, 1.0f, 0.1f, &pair);
        dword_789834->panels[0][i].angle = (float)i * 45.0f;
        dword_789834->panels[0][i].speed = 0.24f;
    }
    for (i = 0; i < 8; i++) {
        pair.first = pictures[0][i];
        pair.second = pictures[1][i];
        sub_2DAD90(&dword_789834->panels[1][i], 1.3f, 4, 4, -0.5f, 0.78f, -21.17647f, 42.35294f, 1.0f, -1.0f, 0.0f, 1.0f, 0.1f, &pair);
        dword_789834->panels[1][i].angle = (float)-i * 45.0f;
        dword_789834->panels[1][i].speed = 0.12f;
    }
    help = &dword_789834->help;
    help->text[0] = 0;
    help->x = 0.0f;
    help->alpha = 0.0f;
}

#define SINE_OF(x) ((float)sin((x)))      /* a guess: without its brackets 32 bytes of sub_2DA0E0 differ */

/* the title sequence moves on: its camera sways, the texts of the menu fade in and out, the spinners turn */
void sub_2DA0E0(int texture)
{
    float dt = (1.0f / (float)dword_4E8CEC) * dword_4E7948;
    float ratio = ((float)dword_7E71C8->height / (float)sub_3C410()) / ((float)dword_7E71C8->width / (float)sub_3C400());
    float zNear = dword_4DCB08, zFar = dword_4DCB0C;
    float aspect = (float)dword_7E71C8->width / (float)dword_7E71C8->height;
    float up[3], target[3], eye[3];
    Menu *top, *below;
    float shown, a, b, fade;
    int   i, j;

    up[0] = 0.0f;
    up[1] = 1.0f;
    up[2] = 0.0f;
    target[0] = 0.0f;
    target[1] = -0.225f;
    target[2] = 0.0f;
    eye[0] = 0.0f;
    eye[1] = -0.225f;
    eye[2] = -1.0f;
    dword_789834->time += dt;
    matPerspective(dword_789834->projection, aspect * ratio, 1.0471976f, zNear, zFar);
    matLookAt(dword_789834->view, eye, target, up);
    matMul(dword_789834->both, dword_789834->view, dword_789834->projection);
    eye[0] += SINE_OF(dword_789834->time * 0.75f) * 0.05f;
    eye[1] += SINE_OF((dword_789834->time + 0.5f) * 0.25f) * 0.02f;
    matLookAt(dword_789834->view, eye, target, up);
    if (frontVars.titleState >= 0)
        sub_2D75B0();
    top = sub_774B0();
    below = (Menu *)sub_746E0();
    shown = sub_74BC0();
    a = 1.0f;
    b = 1.0f;
    if (below && (below->flags & 0x40000000))
        b = 0.0f;
    if (top && (top->flags & 0x40000000))
        a = 0.0f;
    fade = (1.0f - shown) * b + a * shown;
    if (fade > 0.0f)
        fade = (float)sqrt(fade);
    dword_789834->lineY = fade * 15.0f;
    dword_789834->fade = fade;
    dword_789834->picture = texture;
    dword_789834->tick = dword_4E7948;
    sub_2DAB30(&dword_789834->band[0], dword_789834->tick);
    sub_2DAB30(&dword_789834->band[1], dword_789834->tick);
    sub_2DAB30(&dword_789834->band[5], dword_789834->tick);
    sub_2DAB30(&dword_789834->band[3], dword_789834->tick);
    sub_2DAB30(&dword_789834->band[4], dword_789834->tick);
    for (i = 0; i < 2; i++)
        for (j = 0; j < 8; j++)
            sub_2DAF90(&dword_789834->panels[i][j], dword_789834->tick);
}

/* draws the title sequence */
void sub_2DA440(void)
{
    float offset[3], up[3], target[3], eye[3];
    int   i;

    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = 0.0f;
    up[0] = 0.0f;
    up[1] = 1.0f;
    up[2] = 0.0f;
    target[0] = 0.0f;
    target[1] = -0.225f;
    target[2] = 0.0f;
    eye[0] = 0.0f;
    eye[1] = -0.225f;
    eye[2] = -1.0f;
    sub_19650(0);
    sub_19D70(14);
    sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0x7F);
    if (dword_789834->picture & 0x10)
        sub_19D70(1);
    else
        sub_19D70(14);
    debugNull(1);
    sub_2DB010(&dword_789834->panel, dword_789834->view, 1.0f, dword_789834->tick, offset);
    sub_1C6F0((Mtx *)dword_789834->view);
    sub_19650(0);
    sub_19D70(2);
    for (i = 0; i < 8; i++)
        sub_2DB010(&dword_789834->panels[1][i], dword_789834->view, 1.0f, dword_789834->tick, offset);
    for (i = 0; i < 8; i++)
        sub_2DB010(&dword_789834->panels[0][i], dword_789834->view, 1.0f, dword_789834->tick, offset);
    sub_19D70(1);
    sub_2DAB80(&dword_789834->band[3], dword_789834->view, offset);
    sub_2DAB80(&dword_789834->band[4], dword_789834->view, offset);
    sub_2DAB80(&dword_789834->band[5], dword_789834->view, offset);
    sub_19D70(2);
    sub_2DAB80(&dword_789834->band[0], dword_789834->view, offset);
    sub_2DAB80(&dword_789834->band[2], dword_789834->view, offset);
    sub_2DAB80(&dword_789834->band[1], dword_789834->view, offset);
    matLookAt(dword_789834->view, eye, target, up);
    sub_1C6F0((Mtx *)dword_789834->view);
    sub_19D70(1);
    sub_1F790(-6, -1, 0, 0, 0);
    sub_1F090(0, 0, dword_4E8CF0, dword_4E8CF4, 0, 0, dword_4E8CF0 << 4, dword_4E8CF4 << 4, 0x002D7F63);
    sub_19D70(2);
    sub_1F790(-6, -1, 0, 0, 0);
    sub_1F090(0, 0, dword_4E8CF0, dword_4E8CF4, 0, 0, dword_4E8CF0 << 4, dword_4E8CF4 << 4, 0x7F7F7F3C);
    sub_19D70(1);
    sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, 0x3C);
}
