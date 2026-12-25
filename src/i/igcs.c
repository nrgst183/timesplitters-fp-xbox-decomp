/* in-game cutscenes: names and which ones were seen, 0x23E930 - 0x23F2E0; and other small things */
#include <string.h>
#include "i.h"
#include "actors.h"
#include "draw.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "menu.h"
#include "model.h"
#include "rooms.h"
#include "system.h"
#include "igcs.h"
#include "propcalls.h"
#include "soundcalls.h"
#include "chrcalls.h"
#include "worldcalls.h"
#include "menucalls.h"
#include "gamecalls.h"

void  sub_234110(int name, int fade);
void  sub_1DE540(void);
void  sub_1F0300(void);
void  sub_1F0310(void);
void  sub_212060(void);
void  sub_258C90(Player *player);
void  sub_344270(TextOverlay *overlay);
void  sub_344280();
int   sub_35DE70(void);
void  sub_1EFEF0(float frame);
void  sub_3441A0(TextOverlay *overlay, Vec3 *pos);


#define NUM_IGCS 24
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

extern int  dword_78CD54;       /* one bit per cutscene */
extern int  dword_78CD58;       /* cutscene that is playing */
static int  dword_75CE58;
static TextOverlay *dword_75CE5C;       /* what cutscene 2 shows */

/* a cutscene begins: nobody holds a gun or uses a screen */
void sub_23E930(int igcs)
{
    int i;

    g_gameFlags |= 0x200;
    sub_665A0();
    for (i = 0; i < g_numPlayers; i++) {
        sub_42B60(i, 0);
        sub_1B6600(g_players[i].prop->chr);
        S32(&g_players[i], 0x1574) = 1;
        sub_258C90(&g_players[i]);
    }
    letterboxEnd(0x7FFFFFFF, (unsigned char)sub_3C420());
    sub_CB110(g_players);
}

/* start a cutscene */
void sub_23E9D0(int igcs, int a)
{
    int i;

    dword_78CD58 = igcs;
    dword_75CE58 = a;
    sub_15C430();
    for (i = 0; i < g_numPlayers; i++)
        sub_42B60(i, 0);
    switch (dword_78CD58) {
    case 2: {
        CutsceneActor *actor = &dword_70E164->actors[3];
        float pos[3];

        pos[0] = 0.0f;
        pos[1] = 0.0f;
        pos[2] = 0.0f;
        dword_75CE5C = sub_341850(1, pos, 0.0f, 213, -1.0f);
        sub_3445E0(dword_75CE5C, 0.5f);
        sub_344270(dword_75CE5C);
        sub_344290(actor);
        break;
    }
    case 3:
        for (i = 0; i < g_numPlayers; i++)
            sub_1BFC00(&g_chrs[i], 29);
        break;
    case 5:
        sub_212060();
        break;
    case 18:
        dword_75CE5C = 0;
        break;
    }
}

/* what a cutscene shows besides its actors, every tick */
void sub_23EB10(Cutscene *scene)
{
    switch (dword_78CD58) {
    case 2:
        if (dword_75CE5C) {
            AnimFrame at;
            Vec3 pos;

            sub_59320(g_animHeaders[g_animIndex[scene->actors[5].anim]], 0, (int)(scene->unk08 * dword_4D1994), &at, 1.0f);
            pos.x = at.pos.x;
            pos.y = at.pos.y;
            pos.z = at.pos.z;
            sub_3441A0(dword_75CE5C, &pos);
            if (scene->unk08 > 40.97f) {
                sub_344280(dword_75CE5C);
                sub_341A10(dword_75CE5C, 3.0f);
            }
        }
        break;
    case 4:
        sub_1EFEF0(scene->unk08);
        break;
    case 1:
        if (scene->unk08 > 21.2f)
            sub_1DE540();
        break;
    case 18: {
        AnimFrame at;
        Vec3 pos;

        sub_59320(g_animHeaders[g_animIndex[scene->actors[8].anim]], 0, (int)(scene->unk08 * dword_4D1994), &at, 1.0f);
        pos.x = at.pos.x;
        pos.y = at.pos.y;
        pos.z = at.pos.z;
        if (!dword_75CE5C && scene->unk08 > 5.0f && scene->unk08 < 10.0f) {
            dword_75CE5C = sub_341850(1, &pos.x, 0.0f, 213, -1.0f);
            sub_3445E0(dword_75CE5C, 0.5f);
        }
        if (dword_75CE5C) {
            sub_3441A0(dword_75CE5C, &pos);
            if (scene->unk08 > 18.0f) {
                sub_341A10(dword_75CE5C, 0.5f);
                dword_75CE5C = 0;
            }
        }
        break;
    }
    case 22: {
        int frame = (int)(scene->unk08 * dword_4D1994);

        if (frame >= 4153 && frame <= 4183) {
            float amount = MAX(0.0f, MIN(1.0f, 1.0f - (frame - 4153) * (1.0f / 30.0f)));
            int actors[5];

            memset(actors, 0, sizeof(actors));
            actors[0] = 1;
            sub_347DD0(1, amount, scene, actors);
        } else if (frame >= 4226 && frame <= 4256) {
            float amount = MAX(0.0f, MIN(1.0f, (frame - 4226) * (1.0f / 30.0f)));
            int actors[5];

            memset(actors, 0, sizeof(actors));
            actors[0] = 1;
            sub_347DD0(1, amount, scene, actors);
        } else if (frame >= 4954 && frame <= 4984) {
            float amount = MAX(0.0f, MIN(1.0f, (frame - 4954) * (1.0f / 30.0f)));
            int actors[5];

            memset(actors, 0, sizeof(actors));
            actors[0] = 2;
            sub_347DD0(1, amount, scene, actors);
        }
        break;
    }
    }
}

int igcsGetCurrent(void)
{
    return dword_78CD58;
}

int sub_23EF10(void)
{
    return dword_75CE58;
}

int igcsGetId(int igcs)
{
    return dword_513E60[igcs].id;
}

int igcsIsSeen(int igcs)
{
    return dword_78CD54 & (1 << igcs);
}

void igcsSetSeen(int igcs)
{
    dword_78CD54 |= 1 << igcs;
}

void igcsSetSeenMask(int mask)
{
    dword_78CD54 = mask;
}

int igcsGetSeenMask(void)
{
    return dword_78CD54;
}

int igcsExists(int id)
{
    int i;
    for (i = 0; i < NUM_IGCS; i++)
        if (id == dword_513E60[i].id)
            return 1;
    return 0;
}

/* a cutscene is over */
void sub_23EFE0(void)
{
    int i;

    if (g_gameFlags & 0x200) {
        g_gameFlags &= ~0x200;
        if (!(dword_7B0CC0->flags & 0x2000000))
            letterboxStop();
        igcsSetSeen(dword_78CD58);
        dword_7B0CC0->flags &= ~0x2000000;
    }
    sub_665B0();
    sub_C63F0(dword_7B0CC0, 0);
    sub_46270(0);
    sub_15C4E0();
    sub_246E40();
    sub_234110('SFX1', 0);
    for (i = 0; i < g_numPlayers; i++) {
        Chr *chr = g_players[i].prop->chr;

        sub_36CF10(sub_36CF00(&g_players[i]));
        sub_1B6650(chr);
        if (!chr->unk094)
            chr->unk094 = chr->unk09C;
        if (!chr->unk094)
            chr->unk094 = 1;
    }
    switch (dword_78CD58) {
    case 4:
        sub_1F0310();
        break;
    case 2:
        sub_344280(dword_75CE5C);
        sub_341A10(dword_75CE5C, 0.0f);
        sub_1F0300();
        break;
    case 3:
        if (dword_7B0C7C)
            dword_7B0C7C->target = 0;
        break;
    case 1:
        sub_1DE540();
        break;
    case 18:
        if (dword_75CE5C)
            sub_341A10(dword_75CE5C, 0.0f);
        break;
    }
    sub_CB240();
    dword_78CD58 = -1;
    dword_75CE58 = -1;
}

static __inline void setAnimFrame(int name)
{
    Prop *prop = propFindByName(name);

    if (prop)
        prop->obj->slot[0].frame = 2.5f;
}

/* the sound of a cutscene stops; number 2 sets the doors to a frame */
void sub_23F1E0(void)
{
    sub_234110('SFX1', 1);
    switch (dword_78CD58) {
    case 2:
        setAnimFrame('OTH0');
        setAnimFrame('OTH1');
        setAnimFrame('OTH2');
        setAnimFrame('OTH3');
        setAnimFrame('OTH4');
        setAnimFrame('ATCR');
        break;
    }
}

/* 20 bytes each */
typedef struct Rec514710 { int unk00[5]; } Rec514710;
extern Rec514710 unk_514710[32], unk_514990;

void *sub_23F2E0(int i)
{
    if (sub_35DE70())
        return &unk_514990;
    return &unk_514710[i];
}

void igcsReset(void)
{
    dword_78CD58 = -1;
    dword_75CE58 = -1;
    dword_78CD54 = 0;
    dword_75CE5C = 0;
}
