/* 0x069620-0x06ED70: player slots, the stage table and what a level is made of */
#include <string.h>
#include <stdlib.h>
#include "types.h"
#include "cpu.h"
#include "loadList.h"
#include "model.h"
#include "actors.h"
#include "profile.h"
#include "level.h"
#include "game.h"
#include "maths.h"
#include "physics.h"
#include "modes.h"
#include "net.h"
#include "menu.h"
#include "text.h"
#include "system.h"
#include "weapons.h"
#include "editor.h"
#include "rooms.h"
#include "sound.h"
#include "pickuplook.h"
#include "paths.h"
#include "sections.h"
#include "loading.h"
#include "rules.h"
#include "menucalls.h"
#include "netcalls.h"
#include "worldcalls.h"
#include "contact.h"





extern StageSetB  off_515778[];
extern SlotInfo   unk_7BC9C0[144];                          /* profiles that are loaded */
extern ReplayHeader *dword_6F1E14;
static PropSetup *dword_6F32F4;                             /* the prop that is being made */
typedef struct PropMask { unsigned int prop; int groups; int flags; } PropMask;     /* 12 bytes */
extern PropMask unk_6F1E70[350];

extern IdSet word_6F1E28;
static int dword_6F1E20, *dword_6F1E18;                     /* models to be freed, sub_6D0B0 */
static struct PropState *dword_6F2ED8, *dword_6F1E1C;       /* one for each prop, and for each of the 140-byte records */
static int dword_6F2EE0[256];                               /* start places that can be used, sub_6C1E0 */
extern Prop **dword_7BC5A0;                                 /* pick-ups of the level */
static int *dword_6F32E0;                                   /* their flags at the checkpoint */
extern int dword_4D2CF0[8][3];                              /* by row and difficulty */
extern int dword_524F64[][7][7];

int memGetDebug(void);
void  sub_695C0(PlayerSettings *settings), sub_2C7010(GameSettings *settings);
ChrSet *sub_33EBC0(LevelSetup *setup);
void  sub_6D7A0(int), debugNull();
int sub_2BE850(int *out);
void sub_46170(int level), sub_233EF0(), sub_23F390(void), sub_AEB70(int *), sub_228FA0(int *), sub_36C9D0(void);
struct VehicleSetup;
void  sub_1807A0(Setup64 *setup);
extern int dword_6F32EC;
int sub_618A0(void), sub_160BD0(Chr *chr, int node);
void  sub_1F24D0(void), sub_160850(Prop *obj);
void sub_1CD170(void), sub_164770(void), sub_1F2520(void), sub_AB610(void);
void sub_240290(Prop *p), sub_2279D0(Prop *prop), sub_1609A0(int unused, Prop *obj), sub_160970(Prop *obj, int name);
void sub_17F660(Prop *prop), sub_182A20(Prop *prop, Setup64 *setup);
int sub_230CC0(int mode), sub_25EEB0(), sub_9E730(int model);
int sub_9BF90(Vec3 *pos, int *rooms, int count);
void *sub_C0EB0(int kind, int type, int);

struct SlotSrc;
int sub_9A330(PathNode *node);
void sub_240C50(LevelSetup *setup), sub_25F9C0(struct SlotSrc *src), sub_23FE50(void), sub_23FE80(void), sub_A8C40(void), sub_C5C40(void);
void sub_119AB0(int, int), sub_AFF10(), sub_2292B0(void), sub_36CDF0(void), sub_340A60(void);
void  sub_160820(Prop *obj, int name), sub_1608E0(Prop *obj, int name), sub_160910(Prop *obj, int name), sub_160940(Prop *obj, int name);
Prop *sub_B8FA0(SwitchSetup *setup);
Prop *sub_C2D40(int a, int b, int c, int d, int node, PickupRule *rule, int g, int h, int i, int j);
Prop *sub_B05E0(int model, int name, Vec3 *pos, Vec3 *rot, int node, int type, float travel, float speed, int holdTime, int flags,
                float range, int unk44, int portal);
extern int dword_7B9754;                                    /* number of portals */
GameSettings *sub_69640(void)
{
    if (!netIsActive())
        return &g_playerSlots[0].game;
    return &g_playerSlots[sub_356800(0)].game;
}

/* controller settings of a new profile */
void sub_695C0(PlayerSettings *settings)
{
    settings->layout = 1;
    settings->unk74 = 2;
    settings->team = 0;
    settings->unk68 = 4;
    settings->unk78 = 0.5f;
    settings->handicap = 3;
    settings->unk70 = 0;
    settings->unk02 = 0xFF;
    sub_2588B0(0, &settings->custom);
    settings->character = sub_2BE850(&settings->variant);
}

void playerSlotsInit(void)
{
    memset(g_playerSlots, 0, sizeof(g_playerSlots));
    memset(unk_7BC9C0, 0, sizeof(unk_7BC9C0));
    dword_6F1E0C = 0;
}

int sub_696A0(void)
{
    int seconds = (dword_7497B0 % 60) << 26;
    return seconds | (dateNow() & 0x3FFFFFF);
}

PlayerSlot *playerSlotGet(int i)
{
    if (i >= 0 && i < 16 && g_playerSlots[i].info)
        return &g_playerSlots[i];
    return 0;
}

char *sub_69720(int i)
{
    PlayerSlot *slot = playerSlotGet(i);
    if (slot)
        return slot->info->name;
    return 0;
}

int sub_69750(int i) { return playerSlotGet(i)->info->unk24; }
int sub_69790(int i) { return playerSlotGet(i)->info->unk28; }

void sub_697D0(int i, int a, int b)
{
    PlayerSlot *slot = playerSlotGet(i);
    slot->info->loaded = 0;
    slot->info->unk24 = a;
    slot->info->unk28 = b;
}

void playerDataFree(SlotInfo *data)
{
    if (data && data->active) {
        if (data->slot)
            data->slot->info = 0;
        memset(data, 0, sizeof(*data));
    }
}

Progress *sub_69900(int i)
{
    if (g_gameFlags & 0x800000)
        return &dword_6F11C0;
    if (!g_playerSlots[i].info)
        return &dword_6F11C0;
    return &g_playerSlots[i].progress;
}

Score *sub_69930(int slot, int n) { return &sub_69900(slot)->best[0][n]; }

/* times of a level */
TimeCheck *sub_69980(int slot, int n) { return &((TimeCheck *)((char *)sub_69900(slot) + 0x288))[n]; }

static __inline void addTo(int *total, int n) { *total += n; }

/* what the profiles of all local players have achieved together, and the features that are unlocked with it */
void sub_69A60(int count)
{
    int i, j, k;

    if (g_gameFlags & 0x800000) {
        memset(&dword_6F11C0, 0, sizeof(dword_6F11C0));
        dword_6F1E0C = &dword_6F11C0;
        return;
    }
    if (count == 1) {
        i = sub_356870(0);
        if (i >= 0 && g_playerSlots[i].info) {
            dword_6F1E0C = sub_69900(i);
        } else {
            dword_6F1E0C = &dword_6F11C0;
            return;
        }
    } else {
        memset(&dword_6F11C0, 0, sizeof(dword_6F11C0));
        for (i = 0; i < count; i++) {
            int slot = sub_356870(i);
            if (slot >= 0 && slot < 16) {
                Progress *progress = sub_69900(slot);
                for (j = 0; j < 160; j++)
                    addTo(&dword_6F11C0.items[j], progress->items[j]);
                for (j = 0; j < 4; j++)
                    for (k = 0; k < 4; k++)
                        dword_6F11C0.challenges[j][k] |= progress->challenges[j][k];
                for (j = 0; j < 3; j++) {
                    dword_6F11C0.levels[0][j] |= progress->levels[0][j];
                    dword_6F11C0.levels[1][j] |= progress->levels[1][j];
                }
                dword_6F11C0.unlocked |= progress->unlocked;
                for (j = 0; j < 48; j++) {
                    if (!dword_6F11C0.best[0][j].unk00) {
                        dword_6F11C0.best[0][j].unk04 = progress->best[0][j].unk04;
                    } else if (progress->best[0][j].unk00) {
                        int value = progress->best[0][j].unk04;
                        int best = dword_6F11C0.best[0][j].unk04;
                        switch (sub_230530(j)->compare) {
                        case 0:
                        case 1:
                            if (value < best)
                                best = value;
                            break;
                        case 2:
                            if (value == best)
                                best = value;
                            break;
                        case 3:
                        case 4:
                            if (value > best)
                                best = value;
                            break;
                        }
                        dword_6F11C0.best[0][j].unk04 = best;
                    }
                    dword_6F11C0.best[0][j].unk00 += progress->best[0][j].unk00;
                }
            }
        }
        dword_6F1E0C = &dword_6F11C0;
    }
    sub_1CD170();
}

void playerSlotRelease(PlayerSlot *slot)
{
    SlotInfo *data = slot->info;
    if (data) {
        int own = data->loaded;
        data->slot = 0;
        if (own)
            playerDataFree(slot->info);
        slot->info = 0;
    } else
        slot->info = 0;
}

void playerSlotReleaseIndex(int i) { playerSlotRelease(&g_playerSlots[i]); }

void playerSlotMove(int dst, int src)
{
    PlayerSlot *from = &g_playerSlots[src];
    if (dst != src) {
        g_playerSlots[dst] = *from;
        from->info = 0;
    }
}

Stage *stageFind(int id)
{
    int i;
    for (i = 0; g_stages[i].valid; i++)
        if (g_stages[i].id == id)
            return &g_stages[i];
    return 0;
}

Stage *stageGetCurrent(void) { return stageFind(dword_79094C); }

int sub_6A580(char *text) { return atoi(text); }

int sub_6A610(void)
{
    Stage *stage = stageGetCurrent();
    if (stage)
        return off_5149A8[stage->setA].unk04;
    return -1;
}

StageSetA *stageGetSetA(void)
{
    Stage *stage = stageGetCurrent();
    if (stage)
        return &off_5149A8[stage->setA];
    return 0;
}

StageSetB *stageGetSetB(void)
{
    Stage *stage = stageGetCurrent();
    if (stage)
        return &off_515778[stage->setB];
    return 0;
}

/* a free record for a profile with this name */
SlotInfo *sub_69820(char *name, int device, int checksum)
{
    SlotInfo *info;
    int i, length = strlen(name);
    if (length >= 30)
        length = 30;
    for (i = 0; i < 144; i++) {
        info = &unk_7BC9C0[i];
        if (!info->active) {
            memset(info->name, 0, 31);
            strncpy(info->name, name, length);
            info->unk28 = checksum;
            info->active = 1;
            info->unk24 = device;
            info->unk30 = 1;
            info->loaded = 0;
            info->unk38 = 0;
            info->slot = 0;
            return info;
        }
    }
    return 0;
}

/* put a profile in a slot; without one an empty profile of that name */
PlayerSlot *sub_69D90(int i, char *name, SlotInfo *info)
{
    PlayerSlot *slot = &g_playerSlots[i];
    int same = 0;
    if (g_playerSlots[i].info) {
        if (info && slot->info == info)
            same = 1;
        else
            playerSlotReleaseIndex(i);
    }
    if (info) {
        if (info->slot)
            info->slot->info = 0;
        slot->info = info;
        info->slot = slot;
        if (!same && info->unk24 != -1 && info->unk24 != 11)
            info->unk38 = 1;
    } else {
        slot->info = sub_69820(name, -1, 0);
        slot->info->slot = slot;
        slot->info->loaded = 1;
    }
    if (slot->info && slot->info->unk24 == -1) {
        sub_695C0(&slot->settings);
        memset(&slot->game, 0, sizeof(slot->game));
        sub_2C7010(&slot->game);
        memset(&slot->progress, 0, sizeof(slot->progress));
    }
    return &g_playerSlots[i];
}

void sub_69EA0(int a) { dword_6F1E10->size = a; }
void sub_69EB0(void)
{
    if (dword_6F1E10->size > 0) {
        dword_78AD2C = 16;
        sub_2BEAA0();
    }
}
void sub_69ED0(void) { sub_65470(); sub_668F0(); }

/* tables that turn the numbers in a level file into addresses */
extern int dword_4D29C8[], dword_4D2A5C[], dword_4D2A88[], dword_4D2AEC[], dword_4D2ACC[], dword_4D2B10[], dword_4D2CA0[], dword_4D2CD8[], dword_4D2CC8[];
extern int dword_6F32E4[];

/* the parts of a level that are in a file (its name is at 0x11C): offset and number of each list */
static void sub_69F30(LevelSetup *setup)
{
    char *name = PTR(setup, 0x11C);
    int *file;
    int size, i, j;

    if (!name)
        return;
    debugNull(name, 0);
    file = sub_62F50(name, 1, &size);
    if (!file)
        return;
    PTR(setup, 0xC) = (char *)file + file[6];
    S32(setup, 0x10) = file[7];
    PTR(setup, 0x74) = (char *)file + file[3];
    S32(setup, 0x78) = file[4];
    PTR(setup, 0xAC) = (char *)file + file[9];
    S32(setup, 0xB0) = file[10];
    PTR(setup, 0xA4) = (char *)file + file[12];
    S32(setup, 0xA8) = file[13];
    PTR(setup, 0x1C) = (char *)file + file[15];
    S32(setup, 0x20) = file[16];
    PTR(setup, 0x84) = (char *)file + file[21];
    S32(setup, 0x88) = file[22];
    PTR(setup, 0xDC) = (char *)file + file[24];
    S32(setup, 0xE0) = file[25];
    PTR(setup, 0x14) = (char *)file + file[27];
    S32(setup, 0x18) = file[28];
    PTR(setup, 0x24) = (char *)file + file[30];
    S32(setup, 0x28) = file[31];
    PTR(setup, 0xD4) = (char *)file + file[33];
    S32(setup, 0xD8) = file[34];
    PTR(setup, 0xCC) = (char *)file + file[36];
    S32(setup, 0xD0) = file[37];
    PTR(setup, 0xE4) = (char *)file + file[57];
    S32(setup, 0xE8) = file[58];
    PTR(setup, 0xEC) = (char *)file + file[60];
    S32(setup, 0xF0) = file[61];
    PTR(setup, 0xF4) = (char *)file + file[63];
    S32(setup, 0xF8) = file[64];
    PTR(setup, 0x44) = (char *)file + file[39];
    S32(setup, 0x48) = file[40];
    PTR(setup, 0x4C) = (char *)file + file[42];
    S32(setup, 0x50) = file[43];
    PTR(setup, 0x54) = (char *)file + file[45];
    S32(setup, 0x58) = file[46];
    PTR(setup, 0x5C) = (char *)file + file[48];
    S32(setup, 0x60) = file[49];
    if (g_gameFlags & 0x40) {
        PTR(setup, 0xFC) = (char *)file + file[66];
        S32(setup, 0x100) = file[67];
    }
    if (file[52]) {
        ScriptSteps *list = (ScriptSteps *)((char *)file + file[51]);
        ScriptStep *steps = (ScriptStep *)((char *)file + file[2]);
        setup->stepLists = list;
        S32(setup, 0x38) = file[52];
        for (i = 0; i < (unsigned int)file[52]; i++) {
            int count = list->count;
            list->steps = steps;
            steps += count;
            list++;
        }
    }
    setup->chrs = (ChrSetup *)((char *)file + file[54]);
    setup->numChrs = file[55];
    for (i = 0; i < setup->numChrs; i++) {
        setup->chrs[i].unk3E = 0;
        switch (setup->chrs[i].type) {
        case 0:
        case 3:
        case 5:
            if (setup->chrs[i].flags & 0x7FA0) {
                for (j = 0; j < setup->numChrs; j++) {
                    if (setup->chrs[j].id == S32(&setup->chrs[i], 0x38)) {
                        S32(&setup->chrs[i], 0x38) = j;
                        break;
                    }
                }
            }
            break;
        case 6:
        case 7:
        case 23:
        case 24:
        case 25:
        case 27:
        case 29:
        case 31:
        case 35:
            for (j = 0; j < setup->numChrs; j++) {
                if (setup->chrs[j].id == S32(&setup->chrs[i], 0x38)) {
                    S32(&setup->chrs[i], 0x38) = j;
                    break;
                }
            }
            break;
        }
    }
    for (i = 0; i < setup->numObjectives; i++) {
        ChrDef *def;
        setup->objectives[i].unk6C = (void *)dword_4D29C8[(int)setup->objectives[i].unk6C];
        setup->objectives[i].findTarget = (Prop *(*)(Prop *))dword_4D2A5C[(int)setup->objectives[i].findTarget];
        setup->objectives[i].unk7C = (void *)dword_4D2A88[(int)setup->objectives[i].unk7C];
        if ((setup->objectives[i].unk00 & 0x82000) && setup->objectives[i].stepList) {
            for (j = 0; j < setup->numChrs; j++) {
                if (setup->objectives[i].stepList == setup->chrs[j].id) {
                    setup->objectives[i].stepList = j;
                    break;
                }
            }
        }
        def = &setup->objectives[i];
        if ((def->unk00 & 0x80000) && def->stepList) {
            ChrSetup *chr = &setup->chrs[def->stepList];
            if (chr->type == 5 && def->anim48 == -1)
                def->anim48 = chr->anim;
        }
    }
    for (i = 0; i < setup->numObjectives; i++)
        dword_7BC5C0[i] = setup->objectives[i].type;
    for (i = 0; i < setup->numProps; i++) {
        if (!(dword_791D4C[word_78B860[setup->props[i].model]].flags & 0x200000))
            setup->props[i].node = dword_6F32E4[setup->props[i].node];
    }
    for (i = 0; i < S32(setup, 0xB0); i++) {
        S32(PTR(setup, 0xAC), i * 76 + 0x44) = dword_4D2AEC[S32(PTR(setup, 0xAC), i * 76 + 0x44)];
        if (!S32(PTR(setup, 0xAC), i * 76 + 0x2C))
            S32(PTR(setup, 0xAC), i * 76 + 0x2C) = (int)sub_2345B0;
        else
            S32(PTR(setup, 0xAC), i * 76 + 0x2C) = dword_4D2ACC[S32(PTR(setup, 0xAC), i * 76 + 0x2C)];
    }
    sub_233EF0();
    for (i = 0; i < S32(setup, 0xD0); i++) {
        S32(PTR(setup, 0xCC), i * 200 + 0x3C) = dword_4D2B10[S32(PTR(setup, 0xCC), i * 200 + 0x3C)];
        S32(PTR(setup, 0xCC), i * 200 + 0x38) = dword_4D2B10[S32(PTR(setup, 0xCC), i * 200 + 0x38)];
        if (S32(PTR(setup, 0xCC), i * 200 + 8) == 72) {
            for (j = 0; j < setup->numChrs; j++) {
                if (S32(PTR(setup, 0xCC), i * 200 + 0xC) == setup->chrs[j].id) {
                    S32(PTR(setup, 0xCC), i * 200 + 0x10) = j;
                    break;
                }
            }
        }
    }
    for (i = 0; i < S32(setup, 0xD8); i++)
        S32(PTR(setup, 0xD4), i * 56 + 0x1C) = dword_4D2CA0[S32(PTR(setup, 0xD4), i * 56 + 0x1C)];
    for (i = 0; i < setup->numLifts; i++)
        S32(&setup->lifts[i], 0xA8) = dword_4D2CD8[S32(&setup->lifts[i], 0xA8)];
    for (i = 0; i < setup->numUnits; i++)
        setup->units[i].unk18[16] = dword_4D2CC8[setup->units[i].unk18[16]];
}

/* memory for a recorded game; keep: use the one there is */
void sub_69EE0(int keep)
{
    if (!keep || !dword_6F1E14) {
        if (memGetDebug())
            dword_6F1E14 = memDebugAlloc(0x32000);
    }
    if (dword_6F1E14 && dword_6F1E10 != dword_6F1E14) {
        dword_6F1E10 = dword_6F1E14;
        dword_6F1E10->size = 0;
    }
}

/* number of the current stage in the table */
int sub_6A590(void)
{
    int i;
    if (sub_3C230("") || sub_3C230(""))
        return 0;
    for (i = 0; sub_3D7B0(g_stages[i].valid); i++)
        if (g_stages[i].id == dword_79094C)
            return i;
    return -1;
}

int sub_6A670(void)
{
    Stage *stage = stageGetCurrent();
    if (stage)
        return off_5149A8[stage->setA].unk0C;
    return dword_79094C == 101 ? 0 : 0xFF000080;
}

int  sub_6A660(int i) { return off_5149A8[i].unk04; }

/* a random path node; bits of `range`: 0x40000000 at least (range & 0xFF) away from pos, 0x20000000 at most (range >> 8 & 0xFF) */
int sub_6A8B0(int range, Vec3 *pos)
{
    int i, ok, tries = (int)(dword_7B6664 * 0.5f);
    float nearest = 0.0f, farthest = 0.0f;
    PathNode *node;

    if (range & 0x40000000)
        nearest = (float)(range & 0xFF) * (float)(range & 0xFF);
    if (range & 0x20000000)
        farthest = (float)((range >> 8) & 0xFF) * (float)((range >> 8) & 0xFF);
    ok = 0;
    for (i = 0; i < tries; i++) {
        float d;
        int n = (unsigned int)((syncRand() * 2.3283064e-10f) * dword_7B6664);
        float x, y, z;
        node = &g_pathNodes[n];
        x = node->pos.x - pos->x;
        y = node->pos.y - pos->y;
        z = node->pos.z - pos->z;
        d = x * x + y * y + z * z;
        ok = 1;
        if (d > farthest || nearest > d)
            ok = 0;
        if (dword_79094C == 100 && !(node->flags & 0x10))
            ok = 0;
        else if (ok) {
            if (!(node->flags & 1))
                ok = 0;
            else
                i = tries;
        }
    }
    if (ok)
        return node->id;
    return 0;
}

#define LENGTH_SQ(x, y, z) ((x) * (x) + (y) * (y) + (z) * (z))

/* cosine of the angle between the view of a player and the way from him to a point; square: the length of that way, squared */
static __forceinline float viewCos(int player, float x, float y, float z, float square)
{
    Vec3 dir;

    dir.x = x;
    dir.y = y;
    dir.z = z;
    if (square > 0.0000001f) {
        float scale = divSqrt(1.0f, square);

        dir.x = scale * x;
        dir.y = scale * y;
        dir.z = scale * z;
    }
    return (g_players[player].view->unk334.x * dir.x) + (g_players[player].view->unk334.y * dir.y) + (g_players[player].view->unk334.z * dir.z);
}

/* a path node near a random player. Bits of `range`: 0x40000000 at least (range & 0xFF) away, 0x20000000 at most (range >> 8 & 0xFF),
   0x10000000, 0x8000000 and 0x4000000 in front of him within 16, 45 and 90 degrees, 0x2000000 behind him */
int sub_6AA50(int range)
{
    int tries = dword_7B6664 / 2;
    float nearest = 0.0f, farthest = 0.0f, angle = 0.0f;
    int behind, i, ok = 0;
    PathNode *node;

    if (range & 0x40000000)
        nearest = (float)(range & 0xFF) * (float)(range & 0xFF);
    if (range & 0x20000000)
        farthest = (float)((range >> 8) & 0xFF) * (float)((range >> 8) & 0xFF);
    if (range & 0x10000000)
        angle = 0.96f;
    if (range & 0x8000000)
        angle = 0.71f;
    if (range & 0x4000000)
        angle = 0.0f;
    behind = range & 0x2000000;
    if (behind)
        angle = 0.0f;
    if (g_numPlayers != 1 && !(syncRand() * 2.3283064e-10f > 0.5f)) {
        for (i = 0; i < tries; i++) {
            int side = i & 1 ? i : -i;
            int n = g_chrs[1].node + side;
            float x, y, z;
            if (n >= dword_7B6664)
                n -= dword_7B6664;
            if (n < 0)
                n += dword_7B6664;
            node = &g_pathNodes[n];
            x = node->pos.x - g_players[1].unk0A8;
            y = node->pos.y - g_players[1].unk0AC;
            z = node->pos.z - g_players[1].unk0B0;
            ok = 1;
            if (LENGTH_SQ(x, y, z) > farthest)
                ok = 0;
            else if (nearest > LENGTH_SQ(x, y, z))
                ok = 0;
            else if ((range & 0x1C000000) && angle > viewCos(1, x, y, z, LENGTH_SQ(x, y, z)))
                ok = 0;
            else if (behind && viewCos(1, x, y, z, LENGTH_SQ(x, y, z)) > angle)
                ok = 0;
            else
                i = tries;
        }
    } else {
        for (i = 0; i < tries; i++) {
            int side = i & 1 ? i : -i;
            int n = g_chrs[0].node + side;
            float x, y, z;
            if (n >= dword_7B6664)
                n -= dword_7B6664;
            if (n < 0)
                n += dword_7B6664;
            node = &g_pathNodes[n];
            x = node->pos.x - g_players[0].unk0A8;
            y = node->pos.y - g_players[0].unk0AC;
            z = node->pos.z - g_players[0].unk0B0;
            ok = 1;
            if (LENGTH_SQ(x, y, z) > farthest)
                ok = 0;
            else if (nearest > LENGTH_SQ(x, y, z))
                ok = 0;
            else if ((range & 0x1C000000) && angle > viewCos(0, x, y, z, LENGTH_SQ(x, y, z)))
                ok = 0;
            else if (behind && viewCos(0, x, y, z, LENGTH_SQ(x, y, z)) > angle)
                ok = 0;
            else
                i = tries;
        }
    }
    if (ok)
        return node->id;
    return 0;
}

/* number of a random path node in a room */
int sub_6A9F0(int room)
{
    int found[20];
    int count = 0, i = 0;
    do {
        if (g_pathNodes[i].room == room)
            found[count++] = i;
        i++;
    } while (i < dword_7B6664 && count < 20);
    if (!count)
        return -1;
    return found[syncRand() % count];
}

int sub_6AF90(int a)
{
    if (a & 0x80000000)
        return sub_6AA50(a);
    return a;
}

/* gives a prop the body its setup asks for */
void sub_6AFB0(Prop *prop, PropSetup *setup)
{
    if (setup->bodyKind >= 0) {
        if (!prop->body) {
            if (prop->health < 0.0f || !(prop->flags & 0x10)) {
                prop->flags |= 0x10;
                prop->maxHealth = 0.0f;
                prop->health = 0.0f;
            }
            prop->body = sub_16C170(prop, 1);
            sub_172760(prop->body, prop, U8(setup, 0x50), setup->unk54, setup->unk58);
        }
        if (prop->kind != 0x10000000 && prop->kind != 0x400000 && netIsActive()) {
            bodyClearFlags(prop->body, 0x800100);
            bodyAddFlags(prop->body, 0x40400000);
        }
    }
}

void sub_6B060(Prop *prop, PropSetup *setup)
{
    if (setup && setup == dword_6F32F4) {
        float health = setup->health;
        dword_6F32F4 = 0;
        if (health >= 0.0f && !(prop->flags & 0x10)) {
            prop->flags |= 0x10;
            prop->health = prop->maxHealth = setup->health;
            prop->unk1DC = prop->health * 0.5f;
        }
        prop->flags09C |= setup->flags09C;
        if (setup->shownParts)
            prop->obj->shownParts = setup->shownParts;
        if (dword_79094C != 100)
            sub_6AFB0(prop, setup);
    }
}

/* does the filter of a level record fit the game: mode, difficulty and number of players */
int sub_6B100(int filter)
{
    if (!(g_gameFlags & 0x40) && !(g_gameFlags & 0x8000000)) {
        if ((filter & 0x80000000) && netIsActive())
            return 0;
        if ((filter & 0x600000) && !((filter & 0x200000) && g_numPlayers == 1) && !((filter & 0x400000) && g_numPlayers == 2))
            return 0;
        switch (byte_7DE455) {
        case 1:
            if (filter & 2)
                return 1;
            break;
        case 2:
            if (filter & 4)
                return 1;
            break;
        case 3:
            if (filter & 1)
                return 1;
            break;
        case 7:
            if (filter & 0x10)
                return 1;
            break;
        case 5:
            if (filter & 0x40)
                return 1;
            break;
        case 6:
            if (filter & 0x20)
                return 1;
            break;
        case 4:
        case 9:
            if (filter & 8)
                return 1;
            break;
        case 10: {
            int masks[3] = { 0x800, 0x1000, 0x2000 };
            int wanted = filter & 0x3800;
            if (wanted && !(wanted & masks[byte_7DE49A]))
                return 0;
            if (byte_7DE457 == 0) {
                if (filter & 0x100)
                    return 1;
                break;
            } else if (byte_7DE457 == 1) {
                if (filter & 0x200)
                    return 1;
                break;
            } else if (byte_7DE457 == 2) {
                if (filter & 0x400)
                    return 1;
                break;
            }
            break;
        }
        }
        return 0;
    }
    if ((sub_230CC0(gameModeGet()) & filter) != 0)
        return 1;
    return 0;
}

int sub_6B2B0(int a)
{
    if (g_gameFlags & 0x20000000)
        return ((unsigned int)a >> 18) & 1;
    return sub_6B100(a);
}

void sub_6B2D0(Callback *a) { sub_A5E40(sub_DB2C0(a)); }

/* loads the models that the game mode needs */
void sub_6B2F0(void)
{
    int i;
    if (byte_7DE455 == 2)
        for (i = 0; i < 2; i++)
            sub_A5E40(sub_DB2C0((Callback *)sub_BE860(1, i)));
    if (byte_7DE456 == 10)
        sub_A5E40(sub_DB2C0((Callback *)sub_BE860(0x400, 0)));
    if (byte_7DE455 == 10)
        sub_164770();
}

void sub_6B360(void) { dword_6F1E20 = 0; dword_6F1E18 = memAlloc(224, 1); }

/* add a model to the list of those that sub_6D0B0 frees */
int sub_6B380(int model)
{
    int i;
    for (i = 0; i < dword_6F1E20; i++)
        if (dword_6F1E18[i] == model)
            return i;
    dword_6F1E18[dword_6F1E20] = model;
    i = dword_79094C == 102 ? 55 : 30;
    if (dword_6F1E20 < i)
        dword_6F1E20++;
    return i;
}

/* one of the two sets of characters that a game of the arcade can use */
static IdSet *sub_6A760(int own, IdSet *set)
{
    if (own) {
        *set = *sub_2D3A30(0);
        if (!set->count)
            set->count = 6;
    } else {
        *set = *sub_2BE7C0();
    }
    return set;
}

static __inline int modelHasFlag25(int model)
{
    return ((unsigned int)dword_791D4C[word_78B860[model]].flags >> 25) & 1;
}

/* does a prop of the level with this name have a model with flag 25 */
int sub_6B3D0(int name)
{
    int i;
    for (i = 0; i < dword_74C36C->numProps; i++) {
        PropSetup *p = &dword_74C36C->props[i];
        if (p->unk00 == name)
            return modelHasFlag25(p->model);
    }
    for (i = 0; i < dword_74C36C->numUnits; i++) {
        UnitSetup *p = &dword_74C36C->units[i];
        if (p->name == name)
            return modelHasFlag25(p->model);
    }
    for (i = 0; i < dword_74C36C->numUnkDC; i++) {
        Setup64 *p = &dword_74C36C->unkDC[i];
        if (p->name == name)
            return modelHasFlag25(p->model);
    }
    return 0;
}

static __inline Prop *propFromId(unsigned int *id)
{
    Prop *prop;
    if (*id) {
        prop = &g_props[*id >> 22];
        if (prop->id == *id)
            return prop;
        *id = 0;
    }
    return 0;
}

/* add an entry for sub_6B4E0; kind: 0x20000000 also hidden when its group is not shown, 0x40000000 */
static void sub_6B480(unsigned int prop, int groups, int kind)
{
    int i;
    for (i = 0; i < 350; i++) {
        PropMask *entry = &unk_6F1E70[i];
        if (!(entry->flags & 4)) {
            entry->prop = prop;
            entry->groups = groups;
            if (kind == 0x20000000)
                entry->flags = 1;
            else if (kind == 0x40000000)
                entry->flags = 2;
            entry->flags |= 4;
            return;
        }
    }
}

/* shows the props that belong to the groups in the mask, and hides those with flag 1 in their entry (not Prop.kind) that do not */
void sub_6B4E0(unsigned int groups)
{
    int i;
    for (i = 0; i < 350; i++) {
        PropMask *entry = &unk_6F1E70[i];
        Prop *prop = propFromId(&entry->prop);
        if (entry->flags & 4) {
            if (prop && prop->body && sub_1656D0(prop->body)) {
                prop->flags |= 1;
            } else if (!prop) {
                entry->prop = 0;
                entry->groups = -1;
                entry->flags = 0;
            } else if (entry->groups & groups) {
                if (prop->kind != 64 || (prop->flags & 2))
                    prop->flags |= 1;
            } else if (entry->flags & 1) {
                prop->flags &= ~1;
            }
        }
    }
}

/* finds the rooms a prop of the level is in; flags as in PropSetup.flags */
void sub_6B5A0(Prop *prop, int flags, int room)
{
    if (!(flags & 0x10000) && !(prop->flags & 0x40000000)) {
        prop->flags |= 0x40000000;
        if (flags & 0x8000) {
            prop->numRooms = 1;
            prop->rooms[0] = room;
            prop->roomNum = room;
        } else if (flags & 0x100000) {
            prop->roomNum = prop->rooms[0] = sub_C3C50(&prop->pos, 0.1f, 0.1f);
            prop->numRooms = 1;
            prop->flags |= 0x20000;
        } else {
            Vec3 box[2];
            float x = prop->centre.x + prop->pos.x;
            float y = prop->centre.y + prop->pos.y;
            float z = prop->centre.z + prop->pos.z;
            box[1].x = x + prop->unk1C0.x;
            x -= prop->unk1C0.x;
            box[1].y = y + prop->unk1C0.y;
            y -= prop->unk1C0.y;
            box[1].z = z + prop->unk1C0.z;
            z -= prop->unk1C0.z;
            box[0].x = x;
            box[0].y = y;
            box[0].z = z;
            prop->numRooms = bgFindRooms(0, box, prop->rooms, 10);
            prop->roomNum = prop->rooms[0];
            if (prop->numRooms > 1)
                prop->flags &= ~0x40000000;
        }
    }
}

/* two values of a weapon by difficulty(?), or one of eight rows of a table */
void *sub_6B6E0(int item, int row)
{
    if (row == -1) {
        if (item >= 0 && item < 70) {
            int weapon = dword_4FA128[item].weapons[1];
            if (weapon >= 0 && weapon < 66) {
                if (byte_7DE455 == 10)
                    return (char *)&off_4F9BAC[weapon] + 0x24;
                return (char *)&off_4F9BAC[weapon] + 0x28;
            }
        }
    } else if (row > -1 && row < 8) {
        return &dword_4D2CF0[row][byte_7DE457];
    }
    return 0;
}

/* what is kept of a prop or unit of the level at a checkpoint, 20 bytes */
typedef struct PropState {
    unsigned int prop;          /* 0x00 id */
    int   shownParts;           /* 0x04 */
    float health;               /* 0x08 */
    int   update;               /* 0x0C Prop.onHit, or Unit.state */
    char  flags;                /* 0x10 1 kept, 0x40 not to be changed any more */
    char  gone;                 /* 0x11 */
    char  pad12[2];
} PropState;
ASSERT_SIZE(PropState, 20);

static void sub_6B750(PropState *state, int isProp)
{
    if (state->prop > 0 && !(state->flags & 0x40)) {
        Prop *prop = propFromId(&state->prop);
        if (prop && prop->obj) {
            state->flags = 1;
            state->gone = 0;
            state->health = prop->health;
            state->shownParts = prop->obj->shownParts;
            if (isProp)
                state->update = (int)prop->onHit;
            else if (prop->unit)
                state->update = prop->unit->state;
        } else {
            state->flags = 1;
            state->health = 0.0f;
            state->gone = 1;
            state->update = 0;
        }
    }
}

int sub_6B7E0(int i)
{
    PropState *state = &dword_6F2ED8[i];
    if (state->flags && state->gone)
        return 1;
    return 0;
}

/* back to what was kept */
static __forceinline void restoreProp(PropState *state)
{
    if (state->flags) {
        Prop *prop = propFromId(&state->prop);
        if (prop && prop->obj) {
            if (state->gone) {
                propFree(prop);
            } else {
                prop->health = state->health;
                prop->obj->shownParts = state->shownParts;
                sub_9E720(prop, (void *)state->update);
            }
        }
    }
}

static __forceinline void restoreUnit(PropState *state)
{
    if (state->flags) {
        Prop *prop = propFromId(&state->prop);
        if (prop && prop->obj) {
            if (state->gone) {
                if (prop->unit)
                    prop->unit->prop = 0;
                propFree(prop);
            } else {
                prop->health = state->health;
                prop->obj->shownParts = state->shownParts;
                if (prop->unit)
                    prop->unit->state = state->update;
            }
        }
    }
}

void sub_6B810(Prop *prop)
{
    int i = prop->setup - dword_74C36C->props;
    if (i >= 0 && i < dword_74C36C->numProps)
        restoreProp(&dword_6F2ED8[i]);
}

/* keep the state of all props, units and pick-ups at a checkpoint */
void sub_6B8B0(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i;
    for (i = 0; i < setup->numProps; i++)
        sub_6B750(&dword_6F2ED8[i], 1);
    for (i = 0; i < setup->numUnits; i++)
        sub_6B750(&dword_6F1E1C[i], 0);
    for (i = 0; i < S32(setup, 0x18); i++)
        if (dword_7BC5A0[i])
            dword_6F32E0[i] = dword_7BC5A0[i]->flags;
}

void sub_6BA10(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i;
    for (i = 0; i < setup->numProps; i++)
        restoreProp(&dword_6F2ED8[i]);
    for (i = 0; i < setup->numUnits; i++)
        restoreUnit(&dword_6F1E1C[i]);
    for (i = 0; i < S32(setup, 0x18); i++)
        if (dword_7BC5A0[i])
            dword_7BC5A0[i]->flags = dword_6F32E0[i];
}

/* where a player starts again: the pair of start places that belongs to the checkpoint, 32-byte records */
int *sub_6BB90(int checkpoint, int player)
{
    int found = 0;
    LevelSetup *setup = sub_6A850(dword_79094C);
    if (setup && dword_79094C != 100) {
        int count = S32(setup, 0x28);
        int i;
        for (i = 0; i < count; i++) {
            int *start = (int *)(PTR(setup, 0x24) + i * 32);
            if (start[0] & 0x1800000) {
                if (found == checkpoint * 2) {
                    if (player > 0)
                        start = (int *)(PTR(setup, 0x24) + (i + 1) * 32);
                    return start;
                }
                found++;
            }
        }
    }
    return 0;
}

/* number of characters in the level's set */
int sub_6BC00(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int set = setup->chrSet;
    if (set == -1)
        return 0;
    if (g_gameFlags & 0x40)
        return sub_230670();
    if (dword_79094C == 100)
        return sub_33EBC0(setup)->count;
    return dword_53D2D0[set].count;
}

/* its types: four shorts for each entry */
static __inline short *levelChrs(int level)
{
    LevelSetup *setup = sub_6A850(level);
    if (level == 100)
        return &sub_33EBC0(setup)->entry[0].type;
    return &dword_53D2D0[setup->chrSet].entry[0].type;
}

/* the n-th character of the level, twice */
void sub_6BC50(int n, int *a, int *b)
{
    ModeDef *map;
    if (n > 19)
        n = 0;
    map = gameModeGetCurrentDef();
    *a = -1;
    if (g_gameFlags & 0x40)
        *a = map->items[n].id;
    else
        *a = levelChrs(dword_79094C)[n * 4];
    if (g_gameFlags & 0x40)
        *b = map->items[n].id;
    else
        *b = levelChrs(dword_79094C)[n * 4];
}

/* the characters that the computer plays with */
IdSet *sub_6BD30(void)
{
    LevelSetup *setup;
    ModeDef *map;
    int i;

    if (!(g_gameFlags & 0x40) && !(g_gameFlags & 0x8000000)) {
        if (byte_7DE455 == 10 && dword_79094C != 100) {
            setup = sub_6A850(dword_79094C);
            if (setup) {
                if (setup->botSet == -1)
                    return 0;
                return &unk_518BF8[setup->botSet];
            }
            return &unk_518BF8[13];
        }
        if (dword_79094C == 100 && gameFlag20())
            return &unk_518BF8[13];
        if (dword_79094C != 100 && (!dword_761404 || (g_gameFlags & 0x800000))) {
            setup = sub_6A850(dword_79094C);
            if (setup)
                return &unk_518BF8[setup->botSet];
        }
        if (dword_79094C == 100) {
            sub_6A760(dword_761404, &word_6F1E28);
        } else {
            word_6F1E28.id = 1061;
            word_6F1E28.count = 6;
            for (i = 0; i < word_6F1E28.count; i++)
                word_6F1E28.item[i] = sub_2D3B00(i);
        }
        for (i = 0; i < word_6F1E28.count; i++)
            if (sub_64E70(byte_7DE456, word_6F1E28.item[i]))
                word_6F1E28.item[i] = 0;
        if (byte_7DE455 == 3) {
            switch (dword_79094C) {
            case 27:
                word_6F1E28.item[6] = 42;
                word_6F1E28.count++;
                break;
            case 29:
                word_6F1E28.item[6] = 46;
                word_6F1E28.count++;
                break;
            }
        }
        return &word_6F1E28;
    }
    map = gameModeGetCurrentDef();
    if (map->botSet != -1)
        return &unk_518BF8[map->botSet];
    return &map->bots;
}

/* is it one of the characters that the computer plays with */
int sub_6BEC0(int chr)
{
    IdSet *set = sub_6BD30();
    int i;
    for (i = 0; i < set->count; i++)
        if (set->item[i] == chr)
            return 1;
    if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000))
        return S32(gameModeGetCurrentDef(), 0x74) == chr;
    return 0;
}

/* the type of a pick-up of a level: for characters (kinds 2, 64 and 2048) the number stands for one of the set */
int sub_6BF10(int kind, int n)
{
    switch (kind) {
    case 2:
    case 64:
    case 2048:
        if (n >= sub_6BD30()->count)
            return -1;
        if (n == 0 && (g_gameFlags & 0x400) && kind == 2 && dword_79094C != 100)
            return -1;
        n = sub_6BD30()->item[n];
        if (!n)
            return -1;
        return n;
    }
    return n;
}

static __inline int actionArg(ActionDef *def, int which)
{
    if (!(S32(def, 0xB8) & 0x200)) {
        if (S32(def, 0xB8) & 4)
            return S32(def, which * 28 + 0xC);
        if (S32(def, 0xB8) & 8)
            return S32(def, 0xC);
    }
    return S32(def, 8);
}

/* the pick-up that a record of 0x23F390 names (at least 0xBC bytes; type unknown) */
void *sub_6BF70(void *def, int which)
{
    int kind = 0, type = 0;
    int value = actionArg(def, which);
    if (value == 0x80000000)
        return 0;
    switch (S16(def, 2)) {
    case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 35:
        return 0;
    case 4: case 5: case 6: case 7:
        kind = 32;
        type = value;
        break;
    case 8:
        kind = 2;
        type = value;
        break;
    case 9:
        kind = 64;
        type = value;
        break;
    case 14: case 15: case 16: case 17: case 18:
        kind = 256;
        type = value;
        break;
    case 19:
        kind = 8;
        type = value;
        break;
    case 20:
        kind = 16;
        type = sub_BDA80(value);
        break;
    case 21:
        kind = 128;
        type = value;
        break;
    case 22: case 23:
        kind = 1;
        type = value;
        break;
    case 10: case 11: case 12: case 13: case 31:
        kind = 512;
        type = value;
        break;
    }
    return sub_BE860(kind, sub_6BF10(kind, type));
}

/* and its model */
int sub_6C090(void *def, int which)
{
    int kind = 0, type = 0;
    Callback *item;
    int value = actionArg(def, which);
    if (value == 0x80000000)
        return -1;
    switch (S16(def, 2)) {
    case 4: case 5: case 6: case 7:
        kind = 32;
        type = value;
        break;
    case 8:
        kind = 2;
        type = value;
        break;
    case 9:
        kind = 64;
        type = value;
        break;
    case 14: case 15: case 16: case 17: case 18:
        kind = 256;
        type = value;
        break;
    case 19:
        kind = 8;
        type = value;
        break;
    case 20:
        kind = 16;
        type = sub_BDA80(value);
        break;
    case 21:
        kind = 128;
        type = value;
        break;
    case 22: case 23:
        kind = 1;
        type = value;
        break;
    case 10: case 11: case 12: case 13: case 31:
        kind = 512;
        type = value;
        break;
    case 24: case 25: case 26: case 27: case 28: case 29: case 33: case 34: case 35: case 36:
        return value;
    case 30:
        return -1;
    }
    item = sub_BE860(kind, sub_6BF10(kind, type));
    if (!item || !item->arg)
        return -1;
    if (gameFlag20()) {
        if (item->fn)
            return dword_524F64[item->arg][which][0];
        return item->arg;
    }
    return sub_DB2C0(item);
}

/* works out the path nodes of the pick-ups (88-byte records at 0x14) and the start places */
void sub_6C620(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i;
    if (setup) {
        for (i = 0; i < S32(setup, 0x18); i++) {
            char *item = PTR(setup, 0x14) + i * 88;
            Callback *def = sub_C0EB0(S32(item, 4), sub_6BF10(S32(item, 4), S16(item, 0x10)), S16(item, 0x12));
            if (def && sub_DB2C0(def) >= 0)
                S32(item, 0x18) = sub_9CC40(S32(item, 0x14));
        }
        for (i = 0; i < S32(setup, 0x28); i++) {
            char *start = PTR(setup, 0x24) + i * 32;
            S32(start, 0xC) = sub_9CC40(S32(start, 4));
        }
    }
}

/* node of a start place, taken from the list that sub_6C1E0 made */
static __inline int startNode(LevelSetup *setup, int i)
{
    if (byte_7DE455 == 3 || byte_7DE455 == 7)
        return sub_9CC40(dword_6F2EE0[i]);
    return sub_9CC40(S32(PTR(setup, 0x24), dword_6F2EE0[i] * 32 + 4));
}

static __inline int isStartNode(int node)
{
    PathNode *p = &g_pathNodes[node];
    return (p->flags & 0x280) && (p->flags & 1) && !(p->flags & 0x84000);
}

/* a path node where a character can start; flags: what the start place must have */
int sub_6C1E0(Chr *chr, int flags)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int count, i, node, current, first;

    if (setup && S32(setup, 0x28)) {
        node = sub_357D20();
        if (node >= 0)
            return node;
        if ((g_gameFlags & 1) && !(g_gameFlags & 0x2000000))
            flags |= 1 << (chr->team + 1);
        if (byte_7DE455 == 3) {
            Section *section = sub_232150();
            count = 0;
            if (chr->team == 1) {
                for (i = 0; i < section->unk0C; i++)
                    dword_6F2EE0[count++] = S16(section, 0x10 + i * 2);
            } else {
                for (i = 0; i < section->unk0E; i++)
                    dword_6F2EE0[count++] = S16(section, 0x30 + i * 2);
            }
        } else {
            for (i = 0, count = 0; i < S32(setup, 0x28); i++)
                if (sub_6B100(S32(PTR(setup, 0x24), i * 32)) && (S32(PTR(setup, 0x24), i * 32 + 8) & flags) == flags)
                    dword_6F2EE0[count++] = i;
        }
        if (!count) {
            for (i = 0, count = 0; i < S32(setup, 0x28); i++)
                if (sub_6B100(S32(PTR(setup, 0x24), i * 32)))
                    dword_6F2EE0[count++] = i;
        }
        if (!count)
            return syncRand() % dword_7B6664;
        current = syncRand() % count;
        first = current;
        for (;;) {
            int taken = 0;
            int id;
            if (byte_7DE455 == 3 || byte_7DE455 == 7)
                id = dword_6F2EE0[current];
            else
                id = S32(PTR(setup, 0x24), dword_6F2EE0[current] * 32 + 4);
            if (id >= 9001)
                node = sub_9A3C0(id);
            else
                node = sub_9CC40(id);
            if (node == -1) {
                current++;
                if (current == count)
                    current = 0;
                if (current == first)
                    return startNode(setup, syncRand() % count);
            }
            for (i = 0; i < dword_74C37C; i++) {
                Chr *other = dword_7A3580[i];
                if (other->index != chr->index && other->prop) {
                    taken = sub_160BD0(other, node);
                    if (netIsActive() && g_players[i].unk1504 == node)
                        taken = 1;
                    if (taken)
                        break;
                }
            }
            if (taken) {
                current++;
                if (current == count)
                    current = 0;
                if (current == first)
                    return startNode(setup, syncRand() % count);
            } else if (node != -1) {
                return node;
            }
        }
    }
    if (dword_79094C == 100) {
        int tries = 0, ok;
        node = syncRand() % dword_7B6664;
        ok = isStartNode(node);
        while (!ok && tries < 1000) {
            node = syncRand() % dword_7B6664;
            ok = isStartNode(node);
            tries++;
        }
        return node;
    }
    return syncRand() % dword_7B6664;
}

int  sub_6C600(Chr *a) { return sub_6C1E0(a, 2); }
int  sub_6C610(Chr *a) { return sub_6C1E0(a, 1); }

/* makes a prop of the level; keep: its state is to be kept at checkpoints */
Prop *sub_6C740(PropSetup *setup, int index, int keep)
{
    Prop *prop = 0;
    dword_6F32F4 = setup;
    switch (sub_9E730(setup->model)) {
    case 0x400:
        break;
    default:
        prop = propCreate(setup->model, &setup->pos, &setup->rot, 0, setup);
        break;
    case 0x80:
        prop = sub_AB590(setup->model, &setup->pos, &setup->rot, setup->node, 0, 0, (int)setup);
        break;
    }
    if (prop) {
        prop->setup = setup;
        if (prop->body)
            setup->flags |= 0x10000;
        sub_6B5A0(prop, setup->flags, S32(setup, 0x2C));
        sub_1609A0((int)setup, prop);
        if ((setup->flags & 1) && setup->model == 52)
            sub_160970(prop, sub_9CC40(setup->node));
        if (setup->flags & 0x4000)
            sub_2279D0(prop);
        prop->unk110 = sub_9BF90(&prop->pos, prop->rooms, prop->numRooms);
        prop->unk114 = S32(setup, 0x30);
        propSetName(setup->unk00, prop);
        sub_240290(prop);
        sub_240360(setup->unk04, prop);
        if (keep && dword_6F2ED8)
            dword_6F2ED8[index].prop = prop->id;
        if (setup->anim >= 0)
            sub_5BC20(prop, setup->anim, 0.0f, setup->animSpeed, 1.0f);
    }
    return prop;
}

/* does a record of the level fit the game mode and the section that is being played */
int sub_6C890(int filter, int sections)
{
    int section;
    if (dword_79094C == 100)
        return sub_6B2B0(filter);
    section = sub_25EEB0(0);
    if (sections & 0x10000) {
        sections &= ~0x10000;
        if ((!section && sections) || !(sections & (1 << (section - 1))))
            return 0;
    } else if (section > 0 && !(sections & (1 << (section - 1)))) {
        return 0;
    }
    return sub_6B2B0(filter);
}

int  sub_6CDB0(Prop *prop) { return sub_6B380(prop->modelInfo); }

/* loads the models and sounds that the level needs */
void sub_6C920(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    void (*fn)(void);
    int i;

    if (!setup)
        return;
    sub_46170(dword_79094C);
    if (dword_79094C == 100) {
        dword_6F32EC = 0;
        sub_23F390();
        sub_6B2F0();
        sub_233EF0();
        return;
    }
    sub_69F30(setup);
    for (i = 0; i < setup->numProps; i++) {
        PropSetup *p = &setup->props[i];
        int flags = p->flags;

        if (sub_6B100(flags))
            sub_A5E40(p->model);
    }
    for (i = 0; i < setup->numItems; i++)
        sub_A5E40(setup->items[i].unk00[2]);
    sub_6B2F0();
    for (i = 0; i < S32(setup, 0x18); i++) {
        char *p = PTR(setup, 0x14) + i * 88;
        int type = sub_6BF10(S32(p, 4), S16(p, 0x10));
        int flags = S32(p, 0);

        if (sub_6B100(flags)) {
            if ((S32(p, 4) == 2 || S32(p, 4) == 64) && (g_gameFlags & 0x100000)
                    && (dword_79094C == 100 || dword_79094C == 102 || (g_gameFlags & 0x40) || byte_7DE455 != 10)) {
                continue;
            } else {
                Callback *item = sub_C0EB0(S32(p, 4), type, S16(p, 0x12));
                if (item)
                    sub_A5E40(sub_DB2C0(item));
                if (S32(p, 4) == 1024)
                    sub_A5E40(300);
            }
        }
    }
    for (i = 0; i < setup->numObjectives; i++) {
        ChrDef *p = &setup->objectives[i];
        if (p->unk14 != -1)
            sub_A5E40(sub_DB2C0((Callback *)sub_BE860(512, p->unk14)));
        sub_45590(p->sound);
    }
    for (i = 0; i < S32(setup, 0x20); i++) {
        char *p = PTR(setup, 0x1C) + i * 108;
        sub_A5E40(S32(p, 8));
        sub_45590(S32(p, 0x2C));
        sub_45590(S32(p, 0x30));
        sub_45590(S32(p, 0x34));
        sub_45590(S32(p, 0x38));
    }
    if (byte_7DE455 == 3) {
        for (i = 0; i < S32(setup, 0xE8); i++) {
            char *p = PTR(setup, 0xE4) + i * 96;
            sub_45590(sub_461C0(S32(p, 8)));
            sub_45590(sub_461C0(S32(p, 0xC)));
            sub_45590(sub_461C0(S32(p, 0x10)));
        }
        sub_45590(2972);
    }
    for (i = 0; i < S32(setup, 0x80); i++) {
        char *p = PTR(setup, 0x7C) + i * 24;
        int flags = S32(p, 0);

        if (sub_6B100(flags))
            sub_A5E40(S32(p, 4));
    }
    for (i = 0; i < setup->numUnits; i++)
        sub_B3B20(&setup->units[i]);
    for (i = 0; i < S32(setup, 0x100); i++)
        if (g_gameFlags & 0x40)
            sub_228FA0((int *)(PTR(setup, 0xFC) + i * 64));
    for (i = 0; i < setup->numLifts; i++) {
        LiftSetup *p = &setup->lifts[i];
        int flags = p->filter;

        if (sub_6B100(flags))
            sub_AEB70((int *)p);
    }
    for (i = 0; i < S32(setup, 0xB0); i++)
        sub_A5E40(S32(PTR(setup, 0xAC), i * 76 + 8));
    netIsActive();
    for (i = 0; i < setup->numUnkDC; i++)
        sub_1807A0((Setup64 *)&setup->unkDC[i]);
    fn = (void (*)(void))PTR(setup, 0x104);
    if (fn)
        fn();
    if (sub_65250())
        sub_A5E40(229);
    sub_36C9D0();
}

/* makes the prop of the level with this name */
Prop *sub_6CDD0(int name)
{
    int i;
    for (i = 0; i < dword_74C36C->numProps; i++) {
        PropSetup *setup = &dword_74C36C->props[i];
        if (setup->unk00 == name)
            return sub_6C740(setup, i, 1);
    }
    return 0;
}

static __inline Prop *makeSetup64(Setup64 *setup)
{
    Prop *prop = propCreate(setup->model, &setup->pos, &setup->rot, 0, setup);
    if (prop) {
        sub_182A20(prop, setup);
        propSetName(setup->name, prop);
        return prop;
    }
    return 0;
}

Prop *sub_6CE10(int name)
{
    int i;
    netIsActive();
    for (i = 0; i < dword_74C36C->numUnkDC; i++) {
        Setup64 *setup = &dword_74C36C->unkDC[i];
        if (setup->name == name)
            return makeSetup64(setup);
    }
    return 0;
}

/* makes a unit of the level */
static Prop *sub_6CE80(UnitSetup *setup, int index)
{
    Vec3 pos;
    float heading;
    Prop *prop;

    if (setup->unk18[3] != -1 && !(setup->flags & 0x4000000)) {
        PathNode *node = sub_9CCA0(setup->unk18[3]);
        pos.x = node->pos.x;
        pos.y = node->pos.y;
        pos.z = node->pos.z;
        heading = node->heading;
    } else {
        pos.x = F32(setup, 0x74);
        pos.y = F32(setup, 0x78);
        pos.z = F32(setup, 0x7C);
        heading = F32(setup, 0x80);
    }
    if (setup->unk18[2] >= 0 && dword_79094C != 100)
        setup->unk18[2] = sub_25FA10(setup->unk18[2]);
    prop = sub_B3B80(setup, &pos, heading);
    sub_160850(prop);
    sub_6B5A0(prop, setup->unk04[1], setup->unk18[19]);
    if (setup->unk04[1] & 0x8000)
        prop->unit->room = setup->unk18[19];
    propSetName(prop->unit->unk04, prop);
    sub_240290(prop);
    sub_240360(setup->unk04[0], prop);
    if (dword_6F1E1C && !(prop->unit->flags & 0x2000000))
        dword_6F1E1C[index].prop = prop->id;
    return prop;
}

/* sum over the objectives of this kind */
int sub_6CF90(int kind)
{
    int total = 0, i;
    LevelSetup *setup = sub_6A850(dword_79094C);
    for (i = 0; i < setup->numObjectives; i++) {
        ChrDef *def = &setup->objectives[i];
        if (sub_6C890(def->unk0C, def->unk2C) && def->team == kind)
            total += def->maxMade;
    }
    return total;
}

static void sub_6D010(Prop *prop)
{
    PropState *state = 0;
    int i;
    if (prop->id) {
        if (prop->kind != 0x200) {
            if (prop->setup) {
                i = prop->setup - dword_74C36C->props;
                if (i >= 0 && i < dword_74C36C->numProps) {
                    state = &dword_6F2ED8[i];
                    sub_6B750(state, 1);
                }
            }
        } else {
            for (i = 0; i < dword_74C36C->numUnits; i++) {
                if (prop->id == dword_6F1E1C[i].prop) {
                    state = &dword_6F1E1C[i];
                    break;
                }
            }
            if (state)
                sub_6B750(state, 0);
        }
        if (state)
            state->flags |= 0x40;
    }
}

/* frees the models in the list, and the props that use them */
void sub_6D0B0(void)
{
    Prop *list[80];
    int count = 0;
    int i, j;

    if (dword_79094C == 11)
        sub_1F2520();
    for (i = 0; i < dword_7B4FAC; i++) {
        Prop *prop = &g_props[i];
        if (!(prop->flags & 0x80000000)) {
            for (j = 0; j < dword_6F1E20; j++) {
                if (prop->modelInfo == dword_6F1E18[j]) {
                    list[count] = prop;
                    if (count < 80)
                        count++;
                }
            }
        }
    }
    for (i = 0; i < dword_6F1E20; i++) {
        sub_8E380(dword_791D4C[dword_6F1E18[i]].header);
        dword_791D4C[dword_6F1E18[i]].header = 0;
    }
    for (i = 0; i < count; i++) {
        Prop *prop = list[i];
        if (dword_7DE30C == 7)
            sub_6D010(prop);
        if (!(prop->flags & 0x80000000)) {
            if (prop->kind == 0x400000)
                sub_17F660(prop);
            if (prop->kind == 8) {
                sub_15DDA0(prop);
            } else {
                if (prop->data && prop->kind == 0x80 && !(dword_791D4C[word_78B860[prop->modelNum]].flags & 8))
                    sub_AB610();
                propFree(prop);
            }
        }
    }
    dword_6F1E20 = 0;
}

/* does a model come with a section of the level, and is this a game that has sections */
static __inline int bySection(int model)
{
    if (!(g_gameFlags & 0x40) && dword_79094C != 100 && dword_79094C != 56 && (byte_7DE455 == 10 || dword_79094C == 102))
        return dword_791D4C[word_78B860[model]].flags & 0x2000000;
    return 0;
}

/* sub_6B2B0 again; written like this it gives the original code in sub_6D230 */
static __inline int filterFits(int filter)
{
    if (g_gameFlags & 0x20000000) {
        if (filter & 0x40000)
            return 1;
        return 0;
    }
    return sub_6B100(filter);
}

/* makes the props, units and other things that belong to the section of the level that was loaded */
void sub_6D230(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int sections = sub_618A0();
    int i;

    for (i = 0; i < setup->numProps; i++) {
        PropSetup *p = &setup->props[i];
        if (bySection(p->model) && (p->unk40 & sections) && filterFits(p->flags)) {
            Prop *prop = sub_6C740(p, i, 1);
            PropState *state = &dword_6F2ED8[i];
            if (state && prop && state->prop == prop->id) {
                restoreProp(state);
                state->flags &= ~0x40;
            }
            if (prop) {
                sub_6B380(prop->modelInfo);
                if (p->flags & 0x20000000) {
                    sub_6B480(prop->id, p->unk40, 0x20000000);
                    if (!(p->unk40 & (1 << dword_7B0C7C->unk1568)))
                        prop->flags &= ~1;
                }
            }
        }
    }
    for (i = 0; i < setup->numUnits; i++) {
        UnitSetup *p = &setup->units[i];
        if (bySection(p->model) && (p->unk18[0] & sections) && filterFits(p->unk04[1])) {
            Prop *prop = sub_6CE80(p, i);
            PropState *state;
            sub_6B380(prop->modelInfo);
            state = &dword_6F1E1C[i];
            if (state && state->prop == prop->id) {
                restoreUnit(state);
                state->flags &= ~0x40;
            }
            if (p->unk04[1] & 0x20000000) {
                sub_6B480(prop->id, p->unk18[0], 0x20000000);
                if (!(p->unk18[0] & (1 << dword_7B0C7C->unk1568)))
                    prop->flags &= ~1;
            }
        }
    }
    netIsActive();
    for (i = 0; i < setup->numUnkDC; i++) {
        Setup64 *p = &setup->unkDC[i];
        if (bySection(p->model) && (p->unk24[5] & sections) && filterFits(p->unk04)) {
            Prop *prop = makeSetup64(p);
            sub_6B380(prop->modelInfo);
        }
    }
    if (dword_79094C == 11)
        sub_1F24D0();
}

/* the first model of a pair of doors (the second has the next number) that close against each other */
static __inline int isDoorPair(int model)
{
    return model == 2170 || model == 2172 || model == 2174 || model == 2176 || model == 2178 || model == 2180;
}

static __inline int isPropPair(int model)
{
    return model == 2182 || model == 2184 || model == 2186 || model == 2188 || model == 2190 || model == 2192;
}

#define PORTAL_CORNERS(p) ((Vec3 *)((char *)(p) + 0x18))

typedef struct Ammo { short clip, spare; } Ammo;            /* a guess */

/* the props of a level, without its pick-ups, doors and units. A function of its own: with this loop in sub_6D7A0 the compiler writes sub_6BF10 into the next one, which the original calls.
   That one of the loops in front was a function is sure, that it was this one is a guess */
static __forceinline void propsMake(LevelSetup *setup)
{
    int i;

    for (i = 0; i < setup->numProps; i++) {
        PropSetup *p = &setup->props[i];
        if (!bySection(p->model) && filterFits(p->flags) && !(p->flags & 0x10000000)) {
            Prop *prop = sub_6C740(p, i, 1);
            if (p->flags & 0x20000000) {
                sub_6B480(prop->id, p->unk40, 0x20000000);
                prop->flags &= ~1;
            }
        }
    }
}

/* makes everything a level is made of: props, pick-ups, doors, units, vehicles, switches and lifts */
/* NONMATCHING: 63 of 1,366 instructions, 46 without registers and places on the stack: at the heads of the loops over the pick-ups and the doors p is added up before it is read (0x6D990, 0x6DD31); the sum of a portal's corners, which the original keeps in
   registers behind its loop, with y of a corner loaded first (0x6E270); when the pair of props moved by its angle is stored (0x6E5DE). The six limits lie apart in the frame (0x6E164 to 0x6E1C5), so they are floats
   and no vectors. Both doors of a pair are made in each arm: the original cleans the two calls up together (0x6E0F1).
   On made-up valid records 1,000 runs the same, 98% of the code (evidence, not a verdict). All calls agree. Differential test: INCOMPLETE (1% of the code executed) */
void sub_6D7A0(int unused)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i;

    dword_519750 = 1;
    if (!setup)
        return;
    memset(unk_6F1E70, 0, sizeof(unk_6F1E70));
    if (byte_7DE455 == 3 && dword_79094C != 100)
        sub_2338D0();
    if (dword_79094C == 100 && !dword_6F32EC) {
        sub_240C50(setup);
        dword_6F32EC = 1;
    }
    sub_6C620();
    for (i = 0; i < S32(setup, 0xA0); i++) {
        struct SlotSrc *p = (struct SlotSrc *)(PTR(setup, 0x9C) + i * 24);
        if (filterFits(S32(p, 4)))
            sub_25F9C0(p);
    }
    sub_23FE50();
    sub_23FE80();
    propsMake(setup);
    sub_A8C40();
    for (i = 0; i < setup->numPickups; i++) {
        int gun = 0, gun2 = 0, count = 0, count2 = 0;
        PickupSetup *p = &setup->pickups[i];
        if (p->nodeId != -1 && p->node != -1 && sub_9A330(pathGetNode(p->node)) && filterFits(p->filter)
                && (p->kind != 128 || (g_gameFlags & 0x40000)) && !(byte_7DE456 == 8 && p->kind == 128 && p->type == 2)) {
            int type = sub_6BF10(p->kind, p->type);
            if (type != -1) {
                int flags = p->unk08[1];
                Prop *prop;
                if (p->filter & 0x4000) {
                    if (byte_7DE455 == 3)
                        flags |= 2;
                    else
                        flags |= 4;
                }
                if (p->kind == 2 || p->kind == 64 || p->kind == 2048) {
                    Ammo ammo;
                    if (S16(p, byte_7DE457 * 4 + 0x28) != -1 && S16(p, byte_7DE457 * 4 + 0x2A) != -1) {
                        ammo.clip = S16(p, byte_7DE457 * 4 + 0x28);
                        ammo.spare = S16(p, byte_7DE457 * 4 + 0x2A);
                    } else {
                        ammo = *(Ammo *)sub_6B6E0(type, p->set);
                        if (S16(p, byte_7DE457 * 4 + 0x28) != -1)
                            ammo.clip = S16(p, byte_7DE457 * 4 + 0x28);
                        if (S16(p, byte_7DE457 * 4 + 0x2A) != -1)
                            ammo.spare = S16(p, byte_7DE457 * 4 + 0x2A);
                    }
                    if (dword_79094C == 100)
                        ammo = *(Ammo *)sub_6B6E0(type, p->set);
                    if (type >= 0 && type < 70) {
                        int hands = dword_4FA128[type].weapons[0] != -1 && dword_4FA128[type].weapons[1] != -1 ? 2 : 1;
                        gun = sub_1B99B0(type);
                        gun2 = sub_1B99F0(type);
                        count = ammo.clip * hands;
                        count2 = ammo.spare * hands;
                    }
                }
                if (p->filter & 0x10000000)
                    continue;
                if (p->kind == 1024)
                    continue;
                if ((p->kind == 8 || p->kind == 16) && (byte_7DE456 == 13 || byte_7DE456 == 14))
                    continue;
                prop = sub_C2D40(flags, p->kind, type, p->unk08[0], p->nodeId, (PickupRule *)&p->unk1C[6], gun, count, gun2, count2);
                if (p->filter & 0x20000000) {
                    sub_6B480(prop->id, p->unk1C[2], 0x20000000);
                    prop->flags &= ~1;
                }
                sub_6B5A0(prop, p->filter, -1);
                if (byte_7DE455 == 2 && p->kind == 32) {
                    Prop *base = sub_C2D40(0, 1, type, p->unk08[0], p->nodeId, (PickupRule *)&p->unk1C[6], 0, 0, 0, 0);
                    sub_1608E0(base, sub_9CC40(p->nodeId));
                    sub_240290(base);
                }
                propSetName(p->unk1C[0], prop);
                sub_240360(p->unk1C[1], prop);
                if (prop) {
                    if (byte_7DE455 != 10) {
                        sub_240290(prop);
                        switch (p->kind) {
                        case 8:
                        case 16:
                            if (byte_7DE456 != 13 && byte_7DE456 != 14)
                                sub_160940(prop, p->node);
                            break;
                        case 1:
                            sub_1608E0(prop, p->node);
                            break;
                        case 2:
                        case 2048:
                            sub_160820(prop, p->node);
                            break;
                        case 128:
                            sub_160910(prop, p->node);
                            break;
                        case 32:
                            sub_160970(prop, p->node);
                            break;
                        }
                    }
                    if (dword_7BC5A0)
                        dword_7BC5A0[i] = prop;
                }
            }
        }
    }
    for (i = 0; i < setup->numDoors; i++) {
        DoorSetup *p = &setup->doors[i];
        int type = p->type;
        Prop *prop = 0;
        if (type != 15 && type != 16) {
            Vec3 rot;
            if (p->unk04 & 0x10000000)
                continue;
            if (p->node != -1 && p->node != -5 && !sub_9A330(sub_9CCA0(p->node)))
                continue;
            if (!filterFits(p->unk04))
                continue;
            rot.x = 0.0f;
            rot.y = p->heading;
            rot.z = 0.0f;
            prop = propCreate(p->model, &p->pos, &rot, (int)p, 0);
            prop->name = p->key;
        } else {
            int node2 = p->unk10;
            int node = p->node;
            int j;
            p->unk10 = 0;
            for (j = 0; j < g_numPathLinks; j++) {
                PathLink *link = &g_pathLinks[j];
                if ((g_pathNodes[link->nodeA].id == node && g_pathNodes[link->nodeB].id == node2)
                        || (g_pathNodes[link->nodeB].id == node && g_pathNodes[link->nodeA].id == node2)) {
                    if (type == 16)
                        g_pathLinks[j].flags &= ~0x10000;
                    else
                        g_pathLinks[j].flags |= 4;
                    break;
                }
            }
            if (p->type == 15) {
                Vec3 rot;
                rot.x = 0.0f;
                rot.y = p->heading;
                rot.z = 0.0f;
                if (!isDoorPair(p->model)) {
                    prop = sub_B05E0(p->model, p->key, &p->pos, &rot, node, 15, p->travel, p->speed, (int)p->holdTime, p->flags,
                                     p->range, p->unk44, -1);
                    prop->unk032 = 1;
                } else {
                    Vec3 a, b;
                    Vec3 *pos = &p->pos;
                    float ax, az, bx, bz;
                    Prop *other;
                    Door *door;
                    int *list;
                    int count;
                    float middleX, middleY, middleZ, lowX, lowY, lowZ, highX, highY, highZ;
                    a.x = ax = pos->x;
                    a.y = pos->y;
                    a.z = az = pos->z;
                    b.x = bx = pos->x;
                    b.y = pos->y;
                    b.z = bz = pos->z;
                    switch ((int)rot.y) {
                    case 0:
                        a.z = az;
                        b.z = bz;
                        break;
                    case 90:
                        a.x = ax;
                        b.x = bx;
                        break;
                    case 180:
                        a.z = az;
                        b.z = bz;
                        break;
                    case 270:
                        a.x = ax;
                        b.x = bx;
                        break;
                    case 45:
                        a.x = ax - 0.551f;
                        b.x = bx - 0.551f;
                        a.z = az - 0.551f;
                        b.z = bz - 0.551f;
                        break;
                    case 135:
                        a.x = ax + 0.551f;
                        b.x = bx + 0.551f;
                        a.z = az - 0.551f;
                        b.z = bz - 0.551f;
                        break;
                    case 225:
                        a.x = ax + 0.551f;
                        b.x = bx + 0.551f;
                        a.z = az + 0.551f;
                        b.z = bz + 0.551f;
                        break;
                    case 315:
                        a.x = ax - 0.551f;
                        b.x = bx - 0.551f;
                        a.z = az + 0.551f;
                        b.z = bz + 0.551f;
                        break;
                    }
                    if (p->model != 2170 && p->model != 2172 && p->model != 2174 && p->model != 2176 && p->model != 2178 && p->model != 2180) {
                        prop = sub_B05E0(p->model, p->key, &a, &rot, node, 15, p->travel, p->speed, (int)p->holdTime, p->flags,
                                         p->range, p->unk44, -1);
                        other = propCreate(p->model + 1, &b, &rot, 0, 0);
                    } else {
                        prop = sub_B05E0(p->model, p->key, &a, &rot, node, 15, 0.0f - p->travel, p->speed, (int)p->holdTime, p->flags,
                                         p->range, p->unk44, -1);
                        other = propCreate(p->model + 1, &b, &rot, 0, 0);
                    }
                    if (dword_79094C == 100) {
                        sub_33C670(prop);
                        sub_33C670(other);
                        prop->flags |= 0x40000000;
                        other->flags |= 0x40000000;
                    }
                    /* the portal between them */
                    list = (int *)g_rooms[prop->rooms[0]].unk04[0];
                    door = prop->door;
                    middleX = (other->pos.x + prop->pos.x) * 0.5f;
                    middleY = (other->pos.y + prop->pos.y) * 0.5f;
                    middleZ = (other->pos.z + prop->pos.z) * 0.5f;
                    lowX = middleX - 0.5f;
                    highX = middleX + 0.5f;
                    lowY = middleY - 0.5f;
                    highY = middleY + 0.5f;
                    lowZ = middleZ - 0.5f;
                    highZ = middleZ + 0.5f;
                    count = list[0];
                    for (j = 0; j < count; j++) {
                        Vec3 sum = { 0.0f, 0.0f, 0.0f };
                        Vec3 least = { 3.4028235e38f, 3.4028235e38f, 3.4028235e38f };
                        Vec3 most = { -3.4028235e38f, -3.4028235e38f, -3.4028235e38f };
                        Portal *portal = sub_88E90(list[j + 1]);
                        if (portal && !portal->unk16) {
                            float scale;
                            int k;
                            for (k = 0; k < portal->numCorners; k++) {
                                Vec3 next;
                                next.x = sum.x + PORTAL_CORNERS(portal)[k].x;
                                next.y = sum.y + PORTAL_CORNERS(portal)[k].y;
                                next.z = sum.z + PORTAL_CORNERS(portal)[k].z;
                                sum.x = next.x;
                                sum.y = next.y;
                                sum.z = next.z;
                                if (PORTAL_CORNERS(portal)[k].x > most.x)
                                    most.x = PORTAL_CORNERS(portal)[k].x;
                                if (PORTAL_CORNERS(portal)[k].y > most.y)
                                    most.y = PORTAL_CORNERS(portal)[k].y;
                                if (PORTAL_CORNERS(portal)[k].z > most.z)
                                    most.z = PORTAL_CORNERS(portal)[k].z;
                                if (least.x > PORTAL_CORNERS(portal)[k].x)
                                    least.x = PORTAL_CORNERS(portal)[k].x;
                                if (least.y > PORTAL_CORNERS(portal)[k].y)
                                    least.y = PORTAL_CORNERS(portal)[k].y;
                                if (least.z > PORTAL_CORNERS(portal)[k].z)
                                    least.z = PORTAL_CORNERS(portal)[k].z;
                            }
                            scale = 1.0f / portal->numCorners;
                            sum.x *= scale;
                            sum.y *= scale;
                            sum.z *= scale;
                            if (sum.x > lowX && sum.x < highX && sum.y > lowY && sum.y < highY && sum.z > lowZ && sum.z < highZ) {
                                Vec3 from, to;
                                from.x = lowX - prop->unk1C0.x - 1.0f;
                                from.y = lowY - prop->unk1C0.y - 1.0f;
                                from.z = lowZ - prop->unk1C0.z - 1.0f;
                                to.x = highX + prop->unk1C0.x + 1.0f;
                                to.y = highY + prop->unk1C0.y + 1.0f;
                                to.z = highZ + prop->unk1C0.z + 1.0f;
                                if (least.x > from.x && least.y > from.y && least.z > from.z && most.x < to.x && most.y < to.y && most.z < to.z) {
                                    portal->unk16 = 0xFFFF;
                                    break;
                                }
                            }
                        }
                    }
                    if (j < count && list[j + 1] > -1 && list[j + 1] <= dword_7B9754) {
                        int n = list[j + 1];
                        door->portal = n;
                        if (door->flags & 1)
                            sub_879E0(n);
                    } else {
                        door->portal = -1;
                    }
                    door->item = p->item;
                    door->unk88 = other->id;
                }
            } else if (p->type == 16) {
                Vec3 rot;
                rot.x = 0.0f;
                rot.y = p->heading;
                rot.z = 0.0f;
                if (!isPropPair(p->model)) {
                    prop = propCreate(p->model, &p->pos, &rot, 0, 0);
                } else {
                    Vec3 a, b;
                    Vec3 *pos = &p->pos;
                    float ax, az, bx, bz;
                    Prop *other;
                    a.x = ax = pos->x;
                    a.y = pos->y;
                    a.z = az = pos->z;
                    b.x = bx = pos->x;
                    b.y = pos->y;
                    b.z = bz = pos->z;
                    switch ((int)rot.y) {
                    case 0:
                        a.z = az;
                        b.z = bz;
                        break;
                    case 90:
                        a.x = ax;
                        b.x = bx;
                        break;
                    case 180:
                        a.z = az;
                        b.z = bz;
                        break;
                    case 270:
                        a.x = ax;
                        b.x = bx;
                        break;
                    case 45:
                        a.x = ax - 0.551f;
                        b.x = bx - 0.551f;
                        a.z = az - 0.551f;
                        b.z = bz - 0.551f;
                        break;
                    case 135:
                        a.x = ax + 0.551f;
                        b.x = bx + 0.551f;
                        a.z = az - 0.551f;
                        b.z = bz - 0.551f;
                        break;
                    case 225:
                        a.x = ax + 0.551f;
                        b.x = bx + 0.551f;
                        a.z = az + 0.551f;
                        b.z = bz + 0.551f;
                        break;
                    case 315:
                        a.x = ax - 0.551f;
                        b.x = bx - 0.551f;
                        a.z = az + 0.551f;
                        b.z = bz + 0.551f;
                        break;
                    }
                    prop = propCreate(p->model, &a, &rot, 0, 0);
                    other = propCreate(p->model + 1, &b, &rot, 0, 0);
                    if (dword_79094C == 100) {
                        sub_33C670(prop);
                        sub_33C670(other);
                        prop->flags |= 0x40000000;
                        other->flags |= 0x40000000;
                    }
                }
            }
        }
        sub_6B5A0(prop, p->unk04, -1);
        {
            int node = p->node < 0 ? -1 : sub_9CC40(p->node);
            int roomA = 0, roomB = 0;
            PathNode *n = pathGetNode(node);
            if (n)
                roomA = n->room;
            n = pathGetNode(node);
            if (n)
                roomB = n->room;
            if (roomA && roomB) {
                if (roomA != roomB) {
                    prop->rooms[0] = roomA;
                    prop->rooms[1] = roomB;
                    prop->numRooms = 2;
                } else {
                    prop->rooms[0] = roomA;
                    prop->numRooms = 1;
                }
                prop->roomNum = roomA;
            }
        }
        prop->unk110 = sub_9C0E0(&prop->pos, prop->roomNum, 0.0f);
        sub_240290(prop);
    }
    for (i = 0; i < setup->numUnits; i++) {
        UnitSetup *p = &setup->units[i];
        if (!(p->unk04[1] & 0x10000000) && !bySection(p->model) && filterFits(p->unk04[1])) {
            Prop *prop = sub_6CE80(p, i);
            if ((p->unk04[1] & 0x20000000) && prop) {
                sub_6B480(prop->id, p->unk18[0], 0x20000000);
                prop->flags &= ~1;
            }
        }
    }
    sub_119AB0(S32(setup, 0x98), S32(setup, 0x94));
    netIsActive();
    for (i = 0; i < setup->numUnkDC; i++) {
        Setup64 *p = &setup->unkDC[i];
        Prop *prop = 0;
        if (p->unk04 & 0x10000000)
            continue;
        if (!bySection(p->model) && filterFits(p->unk04))
            prop = makeSetup64(p);
        if ((p->unk04 & 0x20000000) && prop)
            prop->flags &= ~1;
    }
    if (!dword_6B7AA8)
        sub_C5C40();
    for (i = 0; i < setup->numUnkAC; i++) {
        SwitchSetup *p = (SwitchSetup *)&setup->unkAC[i];
        if (!(p->filter & 0x10000000) && filterFits(p->filter)) {
            Prop *prop = sub_B8FA0(p);
            if (p->filter & 0x4000) {
                if (byte_7DE455 == 10) {
                    void (*fn)(Prop *) = (void (*)(Prop *))S32(p, 0x44);
                    if (fn)
                        fn(prop);
                } else if (byte_7DE455 == 3) {
                    sub_2279D0(prop);
                }
            }
            if (dword_79094C == 100)
                propSetName(p->key, prop);
            sub_240290(prop);
        }
    }
    sub_AFF10(0);
    if (g_gameFlags & 0x40)
        sub_2292B0();
    sub_36CDF0();
    if (dword_79094C == 100)
        sub_340A60();
    if (!(g_gameFlags & 0x20000000)) {
        if (dword_79094C != 100)
            sub_15C560();
        for (i = 0; i < sub_356940(); i++)
            if (!netIsActive())
                sub_D50E0(&g_players[i], 1);
    }
}

#define ALIGN16(n) (((n) + 15) & ~15)

/* memory for what is kept of the props, units and pick-ups at a checkpoint; then makes them */
void sub_6EC10(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    dword_6F2ED8 = 0;
    dword_6F1E1C = 0;
    dword_6F32E0 = 0;
    dword_7BC5A0 = 0;
    if (dword_79094C != 102) {
        dword_6F1E20 = 0;
        dword_6F1E18 = memAlloc(128, 1);
    }
    if (setup && dword_79094C != 100) {
        if (setup->numProps > 0) {
            dword_6F2ED8 = memAlloc(ALIGN16(setup->numProps * 20), 1);
            memset(dword_6F2ED8, 0, ALIGN16(setup->numProps * 20));
        }
        if (setup->numUnits > 0) {
            dword_6F1E1C = memAlloc(ALIGN16(setup->numUnits * 20), 1);
            memset(dword_6F1E1C, 0, ALIGN16(setup->numUnits * 20));
        }
        if (S32(setup, 0x18) > 0) {
            dword_6F32E0 = memAlloc(ALIGN16(S32(setup, 0x18) * 4), 1);
            dword_7BC5A0 = memAlloc(ALIGN16(S32(setup, 0x18) * 4), 1);
            memset(dword_7BC5A0, 0, ALIGN16(S32(setup, 0x18) * 4));
        }
    }
    sub_6D7A0(1);
    if (netIsActive())
        debugNull();
}

/* the props of the level */
void sub_6ED70(void)
{
    if (!sub_25EE60(0)) {
        if (dword_6F2ED8)
            memset(dword_6F2ED8, 0, (dword_74C36C->numProps * 20 + 15) & ~15);
        if (dword_6F1E1C)
            memset(dword_6F1E1C, 0, (dword_74C36C->numUnits * 20 + 15) & ~15);
    }
    sub_6D7A0(0);
    dword_6F1E20 = 0;
    if (netIsActive())
        debugNull();
}
