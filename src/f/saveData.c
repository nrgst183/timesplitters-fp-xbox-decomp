#include <stdio.h>
#include <string.h>
#include "front.h"
#include "sound.h"
#include "profile.h"
#include "actors.h"
#include "editor.h"
#include "menu.h"
#include "text.h"
#include "game.h"
#include "net.h"
#include "rooms.h"
#include "system.h"
#include "pak.h"
#include "draw.h"
#include "texture.h"
#include "saveData.h"
#include "storage.h"
#include "rules.h"
#include "worldcalls.h"
#include "frontvars.h"

extern MenuDef off_4E8D54[1];

/* storage units shown in the save/load screens */
typedef struct Device {
    unsigned int unit;      /* 10 = list terminator / online storage */
    int   rest[8];
} Device;


SlotInfo *sub_69820(char *name, int, int);
void  playerDataFree(SlotInfo *);

static int dword_74F9E4;
extern int       dword_74F9E8, g_numSaveDevices, g_numSaveEntries;
extern int       dword_74E914[4];
extern int       g_saveState[4];               /* save screen state per player */
extern int       g_saveDevice[4];               /* chosen device per player */
extern char      g_saveName[4][30];            /* profile name per player */
static int dword_74E938;
static int dword_74E93C;
extern int dword_74E934, dword_74E944;
static LaunchData dword_74D110, dword_74DD10, dword_74EDD8;
static float      flt_74E94C[4];                /* how far the text of a player is scrolled */
extern int        dword_74E910, dword_74F9D8, dword_74FA04, dword_7A1564;
extern unsigned int dword_74FA08;
extern Device    g_saveDevices[];
extern SaveEntry g_saveEntries[];
extern Menu     *dword_74F9E0;
extern int       dword_74F9DC, dword_74FA00;
extern int       dword_74FA0C, dword_74E940, dword_74FA14, dword_74FA18, dword_74FA1C;
extern float     dword_74FA10;
extern MenuDef off_4E8D40[1], off_4E8D64[1], off_4E8D74[1], off_4E8D84[1];

extern char      byte_74E960[];                 /* save error text */
extern int       dword_4E8D50, dword_7A1560, dword_74E948;

unsigned long __stdcall XLaunchNewImageA(const char *path, void *data);
int   padGetMapping(int player);
void  padSetMapping(int player, int pad);
int   sub_696A0(void);
int   sub_69790(int slot);
void  sub_7CCA0(Menu *);
void  sub_190F20(int, SaveEntry *);
void  sub_823E0(void);
void  sub_823F0(void);
void  sub_192770(Menu *);

static __inline void saveSound(int id)
{
    SoundRequest sound;
    sub_45390(&sound);
    sound.id = id;
    sub_45820(&sound);
}

/* checksum of a player's profile, worked out without the pointer in it */
static __inline unsigned int saveChecksum(int player)
{
    PlayerSlot *profile = playerSlotGet(player);
    SlotInfo *info = profile->info;
    unsigned int crc;

    profile->info = 0;
    crc = crc32((unsigned char *)profile, sizeof(PlayerSlot));
    profile->info = info;
    return crc;
}

/* another player uses this pad already */
static __inline int savePadTaken(int pad)
{
    int i;

    for (i = 0; i < dword_5236C4; i++)
        if (dword_74E914[i] == pad)
            return 1;
    return 0;
}

int saveAnyPadButtons(void)
{
    return padGetButtons(3) | padGetButtons(2) | padGetButtons(1) | padGetButtons(0);
}

void sub_190B10(Menu *menu)
{
    float width, height, x, y = 50.0f;

    height = dword_74E934 < 3 ? 100.0f : 45.0f;
    if (dword_74E934 == 1)
        width = 100.0f;
    else
        width = 47.5f;
    if (dword_74E934 > 2)
        x = dword_7BA9E0 == 0 || dword_7BA9E0 == 1 ? 5.0f : 50.0f;
    else
        x = 0.0f;
    y = dword_7BA9E0 == 0 || dword_7BA9E0 == 2 ? 2.5f : 50.0f;
    sub_77250(menu, y, x, width, height);
}

/* a save failed: the message, or the question for the storage unit of a player */
void sub_190BD0(Menu *menu)
{
    switch (dword_74E948) {
    case 2:
        sprintf(byte_74E960, sub_3D7B0(6529), sub_69720(dword_74F9DC));
        break;
    case 1:
        sub_24950(dword_74E910, dword_74F9D8, byte_74E960, 2, sub_69720(dword_74F9DC), sub_3D7B0(6541));
        strcat(byte_74E960, "\n");
        strcat(byte_74E960, sub_3D7B0(6545));
        break;
    }
    sub_75B70(0x20000, byte_74E960, 80.0f, 0, 0);
    sub_71BE0(1, 3.0f, 5.0f);
    sub_79D60(sub_3D7B0(3750), -3, 0x32604, 2.0f, 0, 0);
    sub_79710(0);
    sub_795B0(1.0f);
    sub_78050(57.0f, 1);
    sub_79D60(byte_74E960, -1, 0xC44, 0.0f, 0, 0);
    sub_781A0();
    sub_77110(menu, 0);
    menu->unk60 = 10.0f;
    menu->unk64 = 17.3f;
}

int sub_190D50(void)
{
    return dword_74F9E4 != 0;
}

int saveCountPlayers(void)
{
    int i, n;

    for (i = 1, n = 1; i < dword_5236C4; i++)
        n += dword_74E914[i] >= 0;
    return n;
}

int saveNameIsFree(char *name, int device)
{
    int i;
    int count = g_numSaveEntries;

    for (i = 0; i < count; i++)
        if (g_saveEntries[i].device == device && strcmp(g_saveEntries[i].name, name) == 0)
            return 0;
    return 1;
}

SaveEntry *saveFindEntry(char *name, int device)
{
    int i;
    int count = g_numSaveEntries;

    for (i = 0; i < count; i++)
        if (g_saveEntries[i].device == device && strcmp(g_saveEntries[i].name, name) == 0)
            return &g_saveEntries[i];
    return 0;
}

/* set or clear the profile name shown for a player */
static void saveSetPlayerName(char *name, int player)
{
    if (name)
        strcpy(g_saveName[player], name);
    else
        g_saveName[player][0] = 0;
}

/* no other player has chosen this profile */
static int saveNotTaken(int player, int device, char *name)
{
    int i;

    for (i = 0; i < 4; i++)
        if (i != player && g_saveDevice[i] == device && strcmp(g_saveName[i], name) == 0)
            return 0;
    return 1;
}

/* one profile was found on a storage unit: remember it unless it is a map */
void sub_190F20(int unused, SaveEntry *found)
{
    if (g_numSaveEntries < 30 && !mapTitlePrefix(found->name, 0))
    {
        SaveEntry *entry = &g_saveEntries[g_numSaveEntries++];
        *entry = *found;
    }
}

void sub_190F70(int arg, Device *device)
{
    if (device->unit != 10)
        sub_25E40(device->unit, "tsftrpft", sub_190F20, arg);
}

void saveAddDevice(int arg, Device *device)
{
    if (device->unit != 10) {
        Device *slot = &g_saveDevices[g_numSaveDevices++];
        *slot = *device;
    }
}

/* one more player finished loading; opens the next screen after the last one */
static void savePlayerLoaded(int player)
{
    dword_74F9E4 &= ~(1 << player);
    if (dword_74F9E4 == 0) {
        sub_69A60(dword_74E934);
        sub_79B70(dword_74F9E0, off_524598);
        dword_74F9E4 = 0;
    } else {
        dword_74E938 = 1;
        g_saveState[player] = 14;
    }
}

void saveLoadProfile(Menu *menu)
{
    SaveEntry *entry = &g_saveEntries[menu->item];
    PlayerSlot *profile = playerSlotGet(menu->player);
    int result, player;
    unsigned int crc;
    SlotInfo *info;

    if (!profile)
        return;
    sub_746A0(menu);
    info = profile->info;
    result = sub_25280(entry->device, entry->path, "tsftrpft", playerSlotGet(menu->player), sizeof(PlayerSlot), 2);
    profile->info = info;
    if (profile->version != 2)
        result = 7;
    if (result != 1) {
        sub_24950(entry->device, result, byte_74E960, 1, entry->name, sub_3D7B0(6541));
        strcat(byte_74E960, "\n");
        strcat(byte_74E960, sub_3D7B0(6545));
        dword_4E8D50 = -1;
        dword_7A1560 = 2;
        player = menu->player;
        dword_74E938 = 1;
        g_saveState[player] = 8;
        return;
    }
    playerDataFree(info);
    profile->info = sub_69820(entry->name, -1, 0);
    profile->info->slot = profile;
    profile->info->loaded = 1;
    profile->info->unk2C = sub_25BB0(entry->device);
    player = menu->player;
    profile = playerSlotGet(player);
    info = profile->info;
    profile->info = 0;
    crc = crc32((unsigned char *)profile, sizeof(PlayerSlot));
    profile->info = info;
    g_saveDevice[menu->player] = entry->device;
    sub_697D0(menu->player, g_saveDevice[menu->player], crc);
    savePlayerLoaded(menu->player);
    saveSetPlayerName(entry->name, menu->player);
}

void saveCheckRoom(Menu *menu)
{
    int player;

    sub_746A0(menu);
    if (g_numSaveEntries < 30)
        g_saveState[menu->player] = 3;
    else {
        dword_4E8D50 = -1;
        sub_24950(g_saveDevice[menu->player], 5, byte_74E960, 2, sub_3D7B0(6541), sub_3D7B0(6541));
        strcat(byte_74E960, "\n");
        strcat(byte_74E960, sub_3D7B0(6545));
        dword_7A1560 = 2;
        player = menu->player;
        dword_74E938 = 1;
        g_saveState[player] = 8;
    }
}

void saveDeleteProfile(Menu *menu)
{
    int error;
    SaveEntry *entry = saveFindEntry(g_saveName[menu->player], g_saveDevice[menu->player]);

    saveSetPlayerName(0, menu->player);
    if (!entry) {
        g_saveState[menu->player] = 2;
        dword_74E938 = 1;
        return;
    }
    error = sub_25670(entry->device, entry->name);
    if (error != 1) {
        sub_24950(entry->device, error, byte_74E960, 3, entry->name, sub_3D7B0(6541));
        strcat(byte_74E960, "\n");
        strcat(byte_74E960, sub_3D7B0(6545));
        dword_4E8D50 = -1;
        dword_7A1560 = 2;
        g_saveState[menu->player] = 8;
        dword_74E938 = 1;
    } else {
        g_saveState[menu->player] = 2;
        dword_74E938 = 1;
    }
}

/* a picture of 16 by 16 beside a line, halfway up */
static __forceinline void saveDrawIcon(int picture, float *box, float up, unsigned int colour)
{
    if (picture != -1) {
        float x = box[0] + 20.0f;
        float y = (box[3] - box[1]) * 0.5f + box[1] - up;
        int texture = texGetId(picture);

        sub_1ED50(texture);
        sub_1BA70(x, y, x + 16.0f, y + 16.0f, 0, 0, g_texTable->info[texture].width * 16, g_texTable->info[texture].height * 16,
                  colour, colour, colour, colour);
    }
}

/* the picture of a storage unit in the list of units */
void sub_191470(Menu *menu, MenuItem *item, float *box)
{
    unsigned int device;
    int picture;
    unsigned int colour;

    if (dword_74F9E4 || dword_74F9E8)
        device = g_saveDevices[item->id].unit;
    else
        device = item->id;
    if (device < 8)
        picture = sub_24E60(device) ? 340 : 341;
    else
        picture = 339;
    colour = ((unsigned int)(menu->alpha * 127.0f) << 24) | 0x7F7F7F;
    sub_19D70(2);
    saveDrawIcon(picture, box, 8.0f, colour);
}

void sub_191450(Menu *menu)
{
    g_saveState[menu->player] = 3;
}

/* the picture of the unit a saved profile is on */
void sub_1915B0(Menu *menu, MenuItem *item, float *box)
{
    unsigned int colour;
    int picture;

    if (item->id == -6) {
        colour = ((unsigned int)(menu->alpha * 160.0f) << 24) | 0x647F64;
        sub_19D70(1);
        picture = 338;
    } else if (item->id == -7) {
        colour = ((unsigned int)(menu->alpha * 160.0f) << 24) | 0x5A6E;
        sub_19D70(2);
        picture = 339;
    } else {
        if (item->id >= 0 && (unsigned int)g_saveEntries[item->id].device < 8) {
            if (sub_24E60(g_saveEntries[item->id].device)) {
                picture = 340;
                colour = ((unsigned int)(menu->alpha * 160.0f) << 24) | 0x7F7F7F;
            } else {
                picture = 341;
                colour = ((unsigned int)(menu->alpha * 80.0f) << 24) | 0x7F7F7F;
            }
        } else {
            picture = 339;
            colour = ((unsigned int)(menu->alpha * 160.0f) << 24) | 0x7F7F7F;
        }
        sub_19D70(2);
    }
    saveDrawIcon(picture, box, 10.0f, colour);
}

/* a long text that the player can scroll */
void sub_191760(Menu *menu, MenuItem *item, float *box)
{
    float y = box[1] - flt_74E94C[menu->player];
    float x = menu->marginLeft * dword_7BA038 + box[0];
    float width = box[2] - menu->marginRight * dword_7BA038 - x;
    float height = box[3] - box[1];
    float area[4];
    int up = 0, down = 0;
    int colour, outline;
    char *text;
    float rest;

    area[0] = box[0];
    area[1] = box[1];
    area[2] = menu->unkB0 + menu->unkA8;
    area[3] = box[3];
    sub_75F60(menu, item, &colour, &outline);
    sub_19D70(1);
    sub_19650(0);
    textSetFont(item->font);
    text = textWrap(byte_74E960, width);
    sub_41DC0(x, y, text, colour);
    rest = textHeight(text);
    rest -= height;
    if (rest > flt_74E94C[menu->player]) {
        if (menu->unkC8 & 2) {
            flt_74E94C[menu->player] += menu->unk98 * dword_7BA188;
            if (flt_74E94C[menu->player] > rest)
                flt_74E94C[menu->player] = rest;
        }
        down = 1;
    }
    if (flt_74E94C[menu->player] > 0.0f) {
        if (menu->unkC8 & 1) {
            flt_74E94C[menu->player] -= menu->unk98 * dword_7BA188;
            if (flt_74E94C[menu->player] < 0.0f)
                flt_74E94C[menu->player] = 0.0f;
            menu->height = 100.0f;
        }
        up = 1;
    }
    sub_73E40(menu, area, up, down);
}

/* add that text to the menu being built */
static void sub_191950(Menu *menu, float height, float gap)
{
    int font;

    menu->unk6C = menu->unk68 + gap;
    font = sub_70EF0(menu, 256);
    sub_793E0(1, height, sub_191760)->font = font;
    menu->unk70 = height + menu->unk6C;
}

void sub_1919A0(Menu *menu)
{
    if (menu->player == 0 && g_saveState[0] == 2) {
        dword_74F9E4 = 0;
        sub_79C00(dword_74F9E0);
        return;
    }
    switch (g_saveState[menu->player]) {
    case 2:
        g_saveState[menu->player] = 1;
        dword_74E914[menu->player] = -1;
        break;
    case 4:
        g_saveState[menu->player] = 2;
        dword_74E938 = 1;
        break;
    case 14:
        dword_74E938 = 1;
        dword_74F9E4 += 1 << menu->player;
        g_saveName[menu->player][0] = 0;
        g_saveState[menu->player] = 2;
        break;
    case 6:
    case 9:
    case 10:
    case 12:
    case 13:
        g_saveState[menu->player] = 3;
        break;
    case 11:
        memset(&dword_74D110, 0, sizeof(dword_74D110));
        dword_74D110.unk00 = 2;
        dword_74D110.unk04 = 0;
        dword_74D110.unk08 = sub_25B80(g_saveDevice[menu->player]);
        dword_74D110.unk0C = saveBlocksNeeded(0);
        XLaunchNewImageA(0, &dword_74D110);
        break;
    case 15:
        saveSetPlayerName(0, menu->player);
        g_saveState[menu->player] = 2;
        dword_74E938 = 1;
        break;
    }
}

/* the load screens of all players side by side */
void sub_191B10(Menu *menu)
{
    int i;
    int flags = dword_74E934 > 2 ? 0x44000000 : 0;

    sub_75B70(flags | 0x200000, sub_3D7B0(6541), 0.0f, 0, 0);
    for (i = 0; i < dword_74E934; i++) {
        dword_7BA9E0 = i;
        sub_78E50(menu, off_4E8D54, 3)->unk224[1] |= 0x10;
    }
    sub_75E70();
}

/* open the screen where every player chooses a profile */
void sub_191BA0(Menu *menu)
{
    int i;

    dword_74F9E0 = menu;
    dword_74E934 = dword_5236C4;
    dword_74E938 = 1;
    dword_74E914[0] = padGetMapping(0);
    dword_74F9E4 = 1;
    g_saveState[0] = 2;
    for (i = 1; i < dword_74E934; i++) {
        dword_74E914[i] = -1;
        g_saveState[i] = 1;
        flt_74E94C[i] = 0.0f;
        dword_74F9E4 += 1 << i;
    }
    for (i = 0; i < 4; i++) {
        g_saveDevice[i] = -1;
        g_saveName[i][0] = 0;
    }
    sub_7D030(sub_3D7B0(925), sub_3D7B0(926), sub_3D7B0(927), sub_3D7B0(928));
    sub_79B70(dword_74F9E0, off_4E8D64);
}

/* the way back from the save screen */
void sub_191CC0(Menu *menu)
{
    switch (g_saveState[frontVars.profile]) {
    case 1:
        dword_74F9E8 = 0;
        if (dword_74FA00)
            sub_79860(dword_74F9E0, (void *)dword_74FA00, -1);
        else
            sub_79C00(dword_74F9E0);
        break;
    case 2:
        g_saveState[frontVars.profile] = 1;
        break;
    case 3:
        memset(&dword_74EDD8, 0, sizeof(dword_74EDD8));
        dword_74EDD8.unk00 = 2;
        dword_74EDD8.unk04 = 0;
        dword_74EDD8.unk08 = sub_25B80(g_saveDevice[frontVars.profile]);
        dword_74EDD8.unk0C = saveBlocksNeeded(sizeof(PlayerSlot));
        XLaunchNewImageA(0, &dword_74EDD8);
        break;
    }
}

void sub_191D70(void)
{
    sub_2D8E20(0, 0, 0.0f, 0, sub_2D8440(1));
}

void sub_191D90(void)
{
    g_saveState[frontVars.profile] = 1;
}

void sub_191DB0(Menu *menu, int a2)
{
    dword_74F9E0 = menu;
    dword_74E93C = 1;
    g_saveDevice[frontVars.profile] = -1;
    dword_74F9E8 = 1;
    dword_74FA00 = a2;
    sub_25980();
    g_saveState[frontVars.profile] = sub_82840() > 1;
    sub_79B70(dword_74F9E0, off_4E8D74);
}

static void sub_191E20(void)
{
    sub_823F0();
    sub_79B70(dword_74F9E0, (void *)dword_74FA14);
}

/* is there enough room on the hard disk? */
void sub_191E40(Menu *menu)
{
    if (sub_71DE0(menu) || popupIsOpen())
        return;
    switch (dword_74E940) {
    case 0:
        if (menu->unk1B8 >= 0.5f) {
            dword_74FA10 += 1.0f / dword_4E8CEC;
            if (dword_74FA10 > 2.0f) {
                sub_25980();
                if (!sub_25C30(9, 0, &dword_74FA04)) {
                    dword_74E940 = 1;
                    sub_24950(9, sub_24E40(9), byte_74E960, 0, 0, sub_3D7B0(6542));
                    strcat(byte_74E960, "\n");
                    strcat(byte_74E960, sub_3D7B0(6545));
                } else {
                    if (dword_74FA0C)
                        dword_74FA08 = saveBlocksNeeded(0x8000);
                    else
                        dword_74FA08 = saveBlocksNeeded(sizeof(PlayerSlot));
                    if (dword_74FA08 > dword_74FA04) {
                        dword_74E940 = 2;
                        sub_3D7F0(byte_74E960, sub_3D7B0(6538), "d", dword_74FA08 - dword_74FA04);
                        if (dword_74FA0C) {
                            strcat(byte_74E960, "\n\n");
                            strcat(byte_74E960, sub_3D7B0(6521));
                        }
                    } else
                        dword_74E940 = 3;
                }
            }
        }
        break;
    case 1:
        if (menu->unk1B8 >= 0.5f && (padGetButtons(menu->player) & 0x80))
            sub_191E20();
        break;
    case 2:
        if (menu->unk1B8 >= 0.5f) {
            if (padGetButtons(menu->player) & 0x80)
                sub_191E20();
            else if (padGetButtons(menu->player) & 0x120) {
                memset(&dword_74DD10, 0, sizeof(dword_74DD10));
                dword_74DD10.unk00 = 2;
                dword_74DD10.unk04 = 0;
                dword_74DD10.unk08 = sub_25B80(9);
                dword_74DD10.unk0C = dword_74FA08;
                XLaunchNewImageA(0, &dword_74DD10);
            }
        }
        break;
    case 3:
        sub_191E20();
        break;
    }
}

void sub_192110(Menu *menu)
{
    if (!dword_74FA0C)
        return;
    sub_75B70(0x20000, 0, 50.0f, 0, 0);
    switch (dword_74E940) {
    case 0:
    case 3:
        sub_79D60(sub_3D7B0(3688), -1, 0x30C04, 2.0f, 0, 0);
        break;
    case 1:
    case 2:
        sub_79D60(byte_74E960, -1, 0x30C04, 2.0f, 0, 0);
        break;
    }
    sub_75E70();
    sub_771D0(dword_7BB1E8);
}

void sub_1921B0(Menu *menu, int a2, int a3, int a4)
{
    dword_74F9E0 = menu;
    dword_74FA0C = 1;
    dword_74FA10 = 0.0f;
    dword_74E940 = 0;
    dword_74FA14 = a2;
    dword_74FA18 = a3;
    dword_74FA1C = a4;
    sub_823E0();
    sub_79B70(dword_74F9E0, off_4E8D84);
}

void sub_192210(void)
{
    PlayerSlot *profile;

    if (dword_7BA16C) {
        int id = dword_7BA178->unk08;
        SoundRequest sound;
        sub_45390(&sound);
        sound.id = id;
        sub_45820(&sound);
    }
    frontVars.changed &= ~1;
    profile = playerSlotGet(dword_74F9DC);
    if (profile && profile->info)
        profile->info->unk24 = -1;
    sub_25980();
    if (sub_82840() <= 1)
        sub_79860(dword_74F9E0, (void *)dword_74E944, -1);
    else
        sub_191DB0(dword_74F9E0, dword_74E944);
    padConsumeAll(dword_74F9DC);
}

/* save the profiles that changed; opens a message when one cannot be saved. Returns whether it did */
int sub_1922D0(Menu *menu, void *screen, int player)
{
    int failed = 0;
    int i = 0;

    dword_74F9E0 = menu;
    if (frontVars.changed & 0x10000) {
        unsigned int players = 0;
        int n = 0;

        sub_25980();
        frontVars.changed |= 1;
        if (player == -1) {
            for (i = 0; i < dword_74E934; i++)
                if (sub_69750(i) != 11)
                    players |= 1 << i;
        } else
            players = 1 << player;
        for (; players; n++, players >>= 1) {
            if (players & 1) {
                PlayerSlot *profile = playerSlotGet(n);
                if (profile) {
                    char path[260];
                    PlayerSlot saved;
                    int result;
                    char *name = profile->info->name;
                    int device = sub_26320("tsftrpft", name, 0, 0, profile->info->unk2C, profile->info->unk24, path);

                    if (device >= 0 && device < 11) {
                        result = sub_25280(device, path, "tsftrpft", &saved, sizeof(PlayerSlot), 2);
                        if (result == 1) {
                            if (!crc32Check((unsigned char *)&saved, sizeof(PlayerSlot), sub_69790(n)))
                                result = 7;
                            else {
                                SlotInfo *info = profile->info;
                                profile->info = 0;
                                result = sub_263E0(device, "tsftrpft", name, profile, sizeof(PlayerSlot), 2);
                                profile->info = info;
                                info->unk24 = device;
                                profile->info->unk2C = sub_25BB0(device);
                            }
                        }
                        if (result != 1) {
                            dword_74E948 = 1;
                            dword_74E944 = (int)screen;
                            dword_74F9D8 = result;
                            dword_74E910 = device;
                            dword_74F9DC = n;
                            sub_79B70(dword_74F9E0, off_4E8D40);
                            failed = 1;
                        } else
                            sub_697D0(n, device, saveChecksum(n));
                    } else {
                        dword_74E948 = 2;
                        dword_74E944 = (int)screen;
                        dword_74F9D8 = -1;
                        dword_74E910 = -1;
                        dword_74F9DC = n;
                        sub_79B70(dword_74F9E0, off_4E8D40);
                        failed = 1;
                    }
                }
            }
        }
        frontVars.changed &= ~0x10000;
        if (!failed) {
            sub_79860(menu, screen, -1);
            frontVars.changed &= ~1;
        }
    } else {
        sub_79860(menu, screen, -1);
        frontVars.changed &= ~1;
    }
    return failed;
}

/* write a new profile */
static void sub_192580(Menu *menu)
{
    char *name;
    PlayerSlot *profile;
    SlotInfo *info;
    int result;

    sub_69D90(menu->player, g_saveName[menu->player], 0);
    name = sub_69720(menu->player);
    profile = playerSlotGet(menu->player);
    profile->version = 2;
    profile->unk1EDC = sub_696A0();
    info = profile->info;
    profile->info = 0;
    result = sub_263E0(g_saveDevice[menu->player], "tsftrpft", name, profile, sizeof(PlayerSlot), 3);
    profile->info = info;
    if (result != 1) {
        switch (result) {
        case 2:
            g_saveState[menu->player] = 11;
            break;
        default:
            dword_74E938 = 1;
            sub_24950(g_saveDevice[menu->player], result, byte_74E960, 2, name, sub_3D7B0(6541));
            strcat(byte_74E960, "\n");
            strcat(byte_74E960, sub_3D7B0(6545));
            dword_4E8D50 = -1;
            dword_7A1560 = 2;
            g_saveState[menu->player] = 8;
            break;
        }
    } else {
        unsigned int crc = saveChecksum(menu->player);
        profile->info->unk2C = sub_25BB0(g_saveDevice[menu->player]);
        sub_697D0(menu->player, g_saveDevice[menu->player], crc);
        saveSetPlayerName(name, menu->player);
        savePlayerLoaded(menu->player);
    }
}

static __forceinline void textCopy(char *to, char *from)
{
    char c;

    do {
        c = *from++;
        *to++ = c;
    } while (c);
}

/* take the spaces off the front of the name of a player */
static __forceinline void trimName(int player)
{
    char *name = g_saveName[player];

    if (name[0] == ' ') {
        int i = 0;
        char *p = name;
        char c;

        do {
            c = *p;
            i++;
            p++;
        } while (c == ' ' && *p);
        i -= 2;
        if (g_saveName[player][i] == 0)
            name[0] = 0;
        else if (g_saveName[player][i] == ' ') {
            char copy[256];
            int n = 0;

            i++;
            do {
                c = g_saveName[player][i];
                copy[n] = c;
                n++;
                i++;
            } while (c);
            copy[n] = 0;
            textCopy(name, copy);
        }
    }
}

/* the screen where one player chooses a profile
   NONMATCHING: the registers in the removal of the spaces in case 5: the original keeps the address of the name in ebp and saves ebp for the whole function.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (38, 35 and 37% of the code run), no difference; on 1,000 made-up valid records the same, 100% of the code run */
void sub_192770(Menu *menu)
{
    int changed = sub_25980();
    int player = menu->player;

    switch (g_saveState[player]) {
    case 1:
        if (menu->unk1B8 >= 0.5f) {
            int pad;
            for (pad = 0; pad < 4; pad++) {
                if (padIsPresent(pad) && (padGetButtonsRaw(pad) & 0x200) && !savePadTaken(pad)) {
                    dword_74E914[menu->player] = pad;
                    padSetMapping(menu->player, pad);
                    padConsumeAll(menu->player);
                    g_saveState[menu->player] = 2;
                    dword_74E938 = 1;
                    return;
                }
            }
        }
        break;
    case 2: {
        MenuItem *item = sub_71A60(menu);
        int bad;

        if ((!item || !(item->flags & 1)) && menu->item != -6 && menu->item >= 0
                && saveNotTaken(menu->player, g_saveEntries[menu->item].device, g_saveEntries[menu->item].name))
            bad = 0;
        else
            bad = 1;
        if (item)
        {
            MenuItem *create = menuFindItem(menu, -5);
            sub_71C70(create, bad);
        }
        if (changed) {
            saveSetPlayerName(0, menu->player);
            dword_74E938 = 1;
            g_saveState[menu->player] = 2;
        } else if (menu->unk1B8 >= 0.5f && (padGetButtons(menu->player) & 0x40)) {
            if (bad) {
                if (dword_7BA16C)
                    sub_21780(dword_7BA178->error);
            } else {
                g_saveDevice[menu->player] = g_saveEntries[menu->item].device;
                saveSetPlayerName(g_saveEntries[menu->item].name, menu->player);
                g_saveState[menu->player] = 15;
                padConsumeAll(menu->player);
            }
        }
        break;
    }
    case 3:
        sub_746A0(menu);
        saveSetPlayerName(0, menu->player);
        g_saveState[menu->player] = 4;
        break;
    case 4:
        sub_7CCA0(menu);
        if (menu->textLength > 0)
            menuFindItem(menu, -5)->flags &= ~1;
        else
            menuFindItem(menu, -5)->flags |= 1;
        break;
    case 5: {
        trimName(player);
        if (g_saveName[menu->player][0] == 0)
            g_saveState[menu->player] = 13;
        else if (sub_82840() > 1) {
            g_saveDevice[menu->player] = -1;
            g_saveState[menu->player] = 6;
            dword_74E93C = 1;
        } else {
            g_saveDevice[menu->player] = 9;
            g_saveState[menu->player] = 7;
        }
        break;
    }
    case 6:
        if (menu->unk1B8 >= 0.5f) {
            dword_7A1564 = menu->item;
            if (changed) {
                dword_7A1564 = 0;
                dword_74E93C = 1;
                g_saveState[menu->player] = 6;
            }
        }
        break;
    case 7:
        if (!saveNotTaken(menu->player, g_saveDevice[menu->player], g_saveName[menu->player]))
            g_saveState[player] = 10;
        else if (!saveNameIsFree(g_saveName[menu->player], g_saveDevice[menu->player]))
            g_saveState[player] = 9;
        else
            sub_192580(menu);
        break;
    case 10:
        if (menu->unk1B8 >= 0.5f && (padGetButtons(player) & 0x80)) {
            padConsumeAll(menu->player);
            saveSetPlayerName(0, menu->player);
            g_saveState[menu->player] = 2;
            g_saveDevice[menu->player] = -1;
            dword_74E938 = 1;
            flt_74E94C[menu->player] = 0.0f;
        }
        break;
    case 8:
        if (menu->unk1B8 >= 0.5f && (padGetButtons(player) & 0x80)) {
            padConsumeAll(menu->player);
            g_saveState[menu->player] = dword_7A1560;
            flt_74E94C[menu->player] = 0.0f;
        }
        break;
    case 11:
        if (menu->unk1B8 >= 0.5f && (padGetButtons(player) & 0x80)) {
            if (g_saveDevice[menu->player] >= 8) {
                sub_69D90(menu->player, g_saveName[menu->player], 0);
                sub_697D0(menu->player, 11, 0);
                savePlayerLoaded(menu->player);
            } else {
                dword_7A1564 = 0;
                dword_74E93C = 1;
                g_saveState[menu->player] = 6;
            }
            flt_74E94C[menu->player] = 0.0f;
            padConsumeAll(menu->player);
        }
        break;
    case 15:
        if (menu->unk1B8 >= 0.5f && (padGetButtons(player) & 0x80)) {
            if (menu->item != -11) {
                saveSetPlayerName(0, menu->player);
                g_saveDevice[menu->player] = -1;
                g_saveState[menu->player] = 2;
                dword_74E938 = 1;
            } else {
                g_saveState[menu->player] = 16;
            }
            padConsumeAll(menu->player);
        }
        break;
    case 16:
        saveDeleteProfile(menu);
        break;
    }
}

void sub_192E60(Menu *menu)
{
    if (sub_24E60(g_saveDevices[menu->item].unit)) {
        g_saveDevice[menu->player] = g_saveDevices[menu->item].unit;
        sub_746A0(menu);
        g_saveState[menu->player] = 7;
    } else if (dword_7BA16C) {
        int id = dword_7BA178->error;
        SoundRequest sound;
        sub_45390(&sound);
        sound.id = id;
        sub_45820(&sound);
    }
}

void sub_192EF0(Menu *menu)
{
    sub_192580(menu);
}

/* write the profile being edited to the chosen device */
void sub_192F00(void)
{
    char *name = sub_69720(frontVars.profile);
    PlayerSlot *profile = playerSlotGet(frontVars.profile);
    int old = profile->unk1EDC;
    int now = sub_696A0();
    SlotInfo *info = profile->info;
    int result;

    profile->unk1EDC = now;
    profile->info = 0;
    result = sub_263E0(g_saveDevice[frontVars.profile], "tsftrpft", name, profile, sizeof(PlayerSlot), 3);
    profile->info = info;
    profile->unk1EDC = old;
    if (result != 1) {
        if (dword_7BA16C)
            saveSound(dword_7BA178->error);
        switch (result) {
        case 2:
            g_saveState[frontVars.profile] = 3;
            break;
        default:
            dword_74E938 = 1;
            dword_7A1560 = 1;
            dword_4E8D50 = -1;
            sub_24950(g_saveDevice[frontVars.profile], result, byte_74E960, 2, name, sub_3D7B0(6541));
            strcat(byte_74E960, "\n");
            strcat(byte_74E960, sub_3D7B0(6545));
            g_saveState[frontVars.profile] = 5;
            break;
        }
    } else {
        if (dword_7BA16C)
            saveSound(dword_7BA178->select);
        g_saveState[frontVars.profile] = 6;
        if (profile->info->unk24 == -1) {
            profile->unk1EDC = now;
            profile->info->unk2C = sub_25BB0(g_saveDevice[frontVars.profile]);
            sub_697D0(frontVars.profile, g_saveDevice[frontVars.profile], saveChecksum(frontVars.profile));
        }
    }
}

/* the screen that saves the profile being edited */
void sub_193120(Menu *menu)
{
    int changed = sub_25980();
    int device;

    switch (g_saveState[frontVars.profile]) {
    case 1:
        if (menu->unk1B8 >= 0.5f) {
            dword_7A1564 = menu->item;
            if (changed) {
                dword_74E93C = 1;
                dword_7A1564 = 0;
                g_saveState[frontVars.profile] = 1;
            }
        }
        break;
    case 4:
        device = sub_26320("tsftrpft", sub_69720(frontVars.profile), 0, 0, 0, g_saveDevice[frontVars.profile], 0);
        if (device == g_saveDevice[frontVars.profile])
            g_saveState[frontVars.profile] = 2;
        else
            sub_192F00();
        break;
    case 5:
        if (menu->unk1B8 >= 0.5f && (padGetButtons(menu->player) & 0x80)) {
            g_saveState[frontVars.profile] = dword_7A1560;
            flt_74E94C[frontVars.profile] = 0.0f;
        }
        break;
    case 3:
        if (menu->unk1B8 >= 0.5f && (padGetButtons(menu->player) & 0x80)) {
            dword_74E93C = 1;
            dword_7A1564 = 0;
            g_saveState[frontVars.profile] = 1;
            flt_74E94C[frontVars.profile] = 0.0f;
            padConsumeAll(frontVars.profile);
        }
        break;
    case 0:
    case 6:
        if (menu->unk1B8 >= 0.5f && (padGetButtons(menu->player) & 0x80)) {
            padConsumeAll(frontVars.profile);
            dword_74F9E8 = 0;
            if (dword_74FA00)
                sub_79860(dword_74F9E0, (void *)dword_74FA00, -1);
            else
                sub_79C00(dword_74F9E0);
        }
        break;
    }
}

void sub_193310(Menu *menu)
{
    if (sub_24E60(g_saveDevices[menu->item].unit)) {
        g_saveDevice[frontVars.profile] = g_saveDevices[menu->item].unit;
        sub_746A0(menu);
        g_saveState[frontVars.profile] = 4;
    } else if (dword_7BA16C) {
        int id = dword_7BA178->error;
        SoundRequest sound;
        sub_45390(&sound);
        sound.id = id;
        sub_45820(&sound);
    }
}

void sub_1933B0(void)
{
    sub_192F00();
}

/* the screen for the storage unit of a profile, one page for each state */
void sub_1933C0(Menu *menu)
{
    char *button = 0;

    sub_75B70(0x20000, 0, 60.0f, 0, sub_191CC0);
    sub_71BE0(1, 8.0f, 8.0f);
    menu->unk21C = g_saveState[frontVars.profile];
    switch (g_saveState[frontVars.profile]) {
    case 1: {
        int i;
        PlayerSlot *profile = playerSlotGet(frontVars.profile);

        sub_79D60(sub_3D7B0(6516), -3, 0x30804, 7.0f, 0, 0);
        sub_79710(0);
        sub_780E0(24.0f, 0);
        sub_795B0(1.0f);
        if (dword_74E93C) {
            g_numSaveDevices = 0;
            dword_74E93C = 0;
            sub_24EC0(-1, saveAddDevice, 0);
        }
        for (i = 0; i < g_numSaveDevices; i++) {
            textSetFont(menu->style->font2);
            sub_79D60((char *)g_saveDevices[i].rest, i, 0x4C00, 0.0f, sub_193310, sub_191470);
            if (sub_25BB0(g_saveDevices[i].unit) == profile->info->unk2C)
                sub_71C70(sub_71630(), 1);
        }
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_25D60(g_saveDevices[dword_7A1564].unit, byte_74E960);
        sub_79D60(byte_74E960, -1, 0x30104, 4.8f, 0, 0);
        sub_74A00(0, sub_3D7B0(6694), 0, 0);
        sub_74A00(1, sub_3D7B0(6695), 0, 0);
        sub_77110(menu, 0);
        break;
    }
    case 3: {
        int blocks;

        sub_71BE0(1, 3.0f, 1.0f);
        sub_79D60(0, -3, 0x30004, 7.0f, 0, 0);
        sub_79710(0);
        if (g_saveDevice[frontVars.profile] >= 8) {
            sub_25C30(g_saveDevice[frontVars.profile], 0, &blocks);
            sub_3D7F0(byte_74E960, sub_3D7B0(6538), "d", saveBlocksNeeded(0x1F54) - blocks);
            strcat(byte_74E960, "\n(");
            strcat(byte_74E960, sub_3D7B0(6062));
            strcat(byte_74E960, ")");
        } else
            sub_3D7F0(byte_74E960, sub_3D7B0(6517), "s", sub_24EB0(g_saveDevice[frontVars.profile]));
        sub_191950(menu, 24.0f, 0.0f);
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(0, -1, 0x30104, 4.8f, 0, 0);
        sub_77110(menu, -5);
        break;
    }
    case 4:
        sub_79D60(0, -3, 0x30004, 7.0f, 0, 0);
        sub_79710(0);
        sub_780E0(24.0f, 0);
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(0, -1, 0x30104, 4.8f, 0, 0);
        sub_74A00(0, sub_3D7B0(6694), 0, 0);
        sub_74A00(1, sub_3D7B0(6695), 0, 0);
        sub_77110(menu, 0);
        break;
    case 2:
        sub_71BE0(1, 3.0f, 1.0f);
        sub_79D60(0, -3, 0x30004, 7.0f, 0, 0);
        sub_79710(0);
        sub_780E0(24.0f, 0);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(6522), -1, 0xC04, 0.0f, 0, 0);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(862), 0, 0x8000, 4.8f, sub_1933B0, 0);
        sub_79D60(sub_3D7B0(863), 1, 0x8000, 4.8f, sub_191D90, 0);
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(0, -1, 0x30104, 4.8f, 0, 0);
        sub_74A00(0, sub_3D7B0(6694), 0, 0);
        sub_74A00(1, sub_3D7B0(6695), 0, 0);
        sub_77110(menu, 1);
        break;
    case 5:
        sub_79D60(0, -3, 0x30004, 7.0f, 0, 0);
        sub_79710(0);
        sub_71BE0(1, 3.0f, 1.0f);
        if (dword_4E8D50 >= 0) {
            strcpy(byte_74E960, sub_3D7B0(dword_4E8D50));
            button = sub_3D7B0(6544);
        }
        sub_191950(menu, 24.0f, dword_7BA188);
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(0, -1, 0x30104, 4.8f, 0, 0);
        if (button)
            sub_74A00(0, button, 0, 0);
        sub_77110(menu, 0);
        break;
    case 6:
        sub_71BE0(1, 3.0f, 1.0f);
        sub_79D60(0, -3, 0x30004, 7.0f, 0, 0);
        sub_79710(0);
        sub_780E0(24.0f, 0);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(6552), -1, 0xC04, 0.0f, 0, 0);
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(0, -1, 0x30104, 4.8f, 0, 0);
        sub_77110(menu, 0);
        break;
    case 0:
        sub_71BE0(1, 3.0f, 1.0f);
        sub_79D60(0, -3, 0x30004, 7.0f, 0, 0);
        sub_780E0(24.0f, 0);
        sub_79D60(sub_3D7B0(6553), -1, 0xC04, 0.0f, 0, 0);
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(0, -1, 0x30104, 4.8f, 0, 0);
        sub_77110(menu, 0);
        break;
    }
    sub_75E70();
    sub_771D0(dword_7BB1E8);
    sub_71E20();
}

void sub_193A80(Menu *menu)
{
    int mode = dword_74E948;

    menu->players = 3;
    switch (mode) {
    case 1:
        if (menu->unk1B8 >= 0.5f &&
            ((padGetButtons(3) | padGetButtons(2) | padGetButtons(1) | padGetButtons(0)) & 0x80))
            sub_192210();
        break;
    case 2:
        if (menu->unk1B8 >= 0.5f) {
            if ((padGetButtons(3) | padGetButtons(2) | padGetButtons(1) | padGetButtons(0)) & 0x80) {
                if (dword_7BA16C) {
                    int id = dword_7BA178->select;
                    SoundRequest sound;
                    sub_45390(&sound);
                    sound.id = id;
                    sub_45820(&sound);
                }
                frontVars.changed = (frontVars.changed & ~1) | 0x10000;
                sub_1922D0(dword_74F9E0, (void *)dword_74E944, dword_74F9DC);
                padConsumeAll(dword_74F9DC);
            } else if (saveAnyPadButtons() & 0x120)
                sub_192210();
        }
        break;
    }
}

int sub_193BB0(Menu *menu, void *screen)
{
    return sub_1922D0(menu, screen, -1);
}

void sub_193BD0(Menu *menu)
{
    g_saveState[menu->player] = 5;
    sub_192770(menu);
}

static __forceinline void saveEndTop(void)
{
    sub_795B0(1.0f);
    sub_79710(0);
    if (dword_74E934 < 3)
        sub_795B0(1.0f);
}

/* build the screen that belongs to the state of the player */
static void sub_193BF0(Menu *menu)
{
    float line = menu->style->unk30 + 5.3f;
    float height = dword_74E934 > 2 ? 20.0f * 1.2f : 28.0f * 1.2f;
    int player = menu->player;
    int i;

    switch (g_saveState[player]) {
    case 1:
        sub_79D60(0, -3, 0x30004, 5.3f, 0, 0);
        saveEndTop();
        sub_71BE0(1, 3.0f, 5.0f);
        sub_780E0(height, 0);
        sub_795B0(1.0f);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(6546), -1, 0x30C04, 0.0f, 0, 0);
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(0, -4, 0x4030004, 4.2f, 0, 0)->font = 21;
        sub_79D60(0, -5, 0x4030004, 4.2f, 0, 0);
    case 7:
    case 16:
        sub_77110(menu, 0);
        break;
    case 2: {
        MenuItem *item;

        sub_79D60(sub_3D7B0(player + 925), -3, 0x30004, 5.3f, 0, 0)->font = 9;
        saveEndTop();
        sub_780E0(height, 0);
        item = sub_79D60(sub_3D7B0(1047), -6, 0x4000, 4.8f, saveCheckRoom, sub_1915B0);
        sub_77110(menu, -6);
        item->font = 21;
        if (dword_74E938 == 1) {
            g_numSaveEntries = 0;
            dword_74E938 = 0;
            sub_24EC0(-1, sub_190F70, 0);
        }
        for (i = 0; i < g_numSaveEntries; i++) {
            item = sub_79D60(g_saveEntries[i].name, i, 0x4024000, 4.8f, saveLoadProfile, sub_1915B0);
            sub_71C70(sub_71630(), !saveNotTaken(menu->player, g_saveEntries[i].device, g_saveEntries[i].name));
            item->font = 21;
        }
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(919), -4, 0x4030004, 4.2f, 0, 0)->font = 21;
        sub_79D60(sub_3D7B0(1050), -5, 0x4030004, 4.2f, 0, 0)->font = 21;
        break;
    }
    case 8: {
        char *text = 0;

        if (dword_4E8D50 >= 0) {
            strcpy(byte_74E960, sub_3D7B0(dword_4E8D50));
            text = sub_3D7B0(6544);
        }
        sub_71BE0(1, 3.0f, 5.0f);
        sub_79D60(0, -3, 0x30004, 5.3f, 0, 0);
        saveEndTop();
        sub_191950(menu, height, 2.0f);
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(text, -4, 0x30104, 4.2f, 0, 0)->font = 21;
        sub_79D60(0, -5, 0x30104, 4.2f, 0, 0)->font = 21;
        sub_77110(menu, 0);
        break;
    }
    case 9:
        sub_79D60(0, -3, 0x30004, 5.3f, 0, 0);
        saveEndTop();
        if (dword_74E934 > 2 && g_language == 2)
            sub_71BE0(1, 2.0f, 1.5f);
        else
            sub_71BE0(1, 3.0f, 5.0f);
        sub_780E0(height, 0);
        if (dword_74E934 < 3 || g_language != 2)
            sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(6522), -1, 0xC04, 0.0f, 0, 0);
        if (dword_74E934 < 3 || g_language != 2)
            sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(862), 0, 0x8000, 4.8f, sub_192EF0, 0);
        sub_79D60(sub_3D7B0(863), 1, 0x8000, 4.8f, sub_191450, 0);
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(919), -4, 0x4030004, 4.2f, 0, 0)->font = 21;
        sub_79D60(0, -5, 0x30004, 4.2f, 0, 0);
        sub_77110(menu, 1);
        break;
    case 10:
        sub_79D60(0, -3, 0x30004, 5.3f, 0, 0);
        saveEndTop();
        if (dword_74E934 > 2 && g_language == 2)
            sub_71BE0(1, 2.0f, 1.5f);
        else
            sub_71BE0(1, 3.0f, 5.0f);
        sub_780E0(height, 0);
        if (dword_74E934 < 3 || g_language != 2)
            sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(6554), -1, 0xC04, 0.0f, 0, 0);
        if (dword_74E934 < 3 || g_language != 2)
            sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(6545), 0, 0xC04, 4.8f, 0, 0);
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(0, -4, 0x4030004, 4.2f, 0, 0)->font = 21;
        sub_79D60(0, -5, 0x30004, 4.2f, 0, 0);
        sub_77110(menu, 0);
        break;
    case 11: {
        int device;
        int blocks;

        menu->flags |= 0x100;
        device = g_saveDevice[player];
        if (device >= 8) {
            sub_25C30(device, 0, &blocks);
            sub_3D7F0(byte_74E960, sub_3D7B0(6538), "d", saveBlocksNeeded(0) - blocks);
        } else {
            sub_3D7F0(byte_74E960, sub_3D7B0(6517), "s", sub_24EB0(device));
        }
        sub_71BE0(1, 3.0f, 1.0f);
        sub_79D60(0, -3, 0x30004, 5.3f, 0, 0)->font = 9;
        sub_795B0(1.0f);
        sub_191950(menu, height, 2.0f);
        sub_79D60(0, -1, 0x30004, 4.2f, 0, 0)->font = 21;
        sub_79D60(0, -5, 0x30004, 4.2f, 0, 0)->font = 21;
        sub_77110(menu, 0);
        break;
    }
    case 6:
        sub_79D60(sub_3D7B0(6516), -3, 0x4030004, 5.3f, 0, 0)->font = 9;
        sub_795B0(1.0f);
        sub_79710(0);
        sub_71BE0(1, 8.0f, 4.0f);
        if (dword_74E934 < 3)
            sub_795B0(1.0f);
        sub_780E0(height - 4.8f, 0);
        if (dword_74E93C) {
            g_numSaveDevices = 0;
            dword_74E93C = 0;
            sub_24EC0(-1, saveAddDevice, 0);
        }
        for (i = 0; i < g_numSaveDevices; i++) {
            textSetFont(menu->style->font2);
            sub_79D60((char *)g_saveDevices[i].rest, i, 0x24C00, 0.0f, sub_192E60, sub_191470);
        }
        sub_781A0();
        sub_25D60(g_saveDevices[dword_7A1564].unit, byte_74E960);
        sub_79D60(byte_74E960, -1, 0x30104, 4.8f, 0, 0);
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(919), -4, 0x4030104, 4.2f, 0, 0)->font = 21;
        sub_79D60(0, -5, 0x30004, 4.2f, 0, 0);
        sub_77110(menu, 0);
        break;
    case 3:
    case 4:
    case 5:
        if (dword_74E934 < 3) {
            sub_79D60(sub_3D7B0(1046), -3, 0x30004, 5.3f, 0, 0)->font = 9;
            saveEndTop();
            sub_780E0(height, 0);
        } else {
            sub_795B0(1.0f);
            sub_780E0(line * 0.9f + height, 0);
        }
        sub_7ED30(menu, g_saveName[menu->player], 29, 30.0f, 0, 0, sub_193BD0, dword_74E934 <= 2);
        menu->textLength = sub_40650(menu->text);
        sub_781A0();
        sub_77110(menu, 0);
        if (dword_74E934 > 2)
            sub_795B0(line * 0.1f);
        sub_79710(0);
        sub_795B0(1.0f);
        sub_71C50(0);
        sub_79D60(sub_3D7B0(919), -4, 0x4030004, 4.2f, 0, 0)->font = 21;
        sub_79D60(sub_3D7B0(3766), -5, 0x4030004, 4.2f, 0, 0)->font = 21;
        break;
    case 14:
        sub_69900(player);
        sub_79D60(sub_69720(player), -3, 0x30004, 5.3f, 0, 0)->font = 9;
        saveEndTop();
        sub_71BE0(1, 3.0f, 5.0f);
        sub_780E0(height, 0);
        sub_79D60(sub_3D7B0(1173), -1, 0x30004, 4.8f, 0, 0);
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(949), -1, 0x30004, 4.2f, 0, 0)->font = 21;
        sub_79D60(0, -5, 0x30004, 4.2f, 0, 0)->font = 21;
        sub_77110(menu, -3);
        break;
    case 15:
        sub_795B0(5.3f);
        sub_79710(0);
        if (dword_74E934 < 3)
            sub_795B0(1.0f);
        sub_71BE0(1, 3.0f, 5.0f);
        sub_795B0(1.0f);
        sub_780E0(height, 0);
        sub_79D60(sub_3D7B0(6540), -1, 0xC04, 0.0f, 0, 0);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(862), -11, 0x8000, 4.8f, 0, 0);
        sub_79D60(sub_3D7B0(863), -12, 0x8000, 4.8f, 0, 0);
        sub_781A0();
        sub_79710(0);
        sub_795B0(1.0f);
        sub_79D60(sub_3D7B0(919), -4, 0x4030004, 4.2f, 0, 0)->font = 21;
        sub_79D60(0, -5, 0x30004, 4.2f, 0, 0)->font = 21;
        sub_77110(menu, -12);
        break;
    case 12:
    case 13:
        break;
    }
}

/* the save screens */
void sub_194980(Menu *menu)
{
    sub_75B70((dword_74E934 <= 2 ? 0 : 0x1100) | 0x20000, 0, 45.0f, 0, sub_1919A0);
    if (dword_74E934 > 2)
        sub_71BE0(1, 8.0f, 4.0f);
    else
        sub_71BE0(1, 8.0f, 8.0f);
    sub_193BF0(menu);
    menu->unk21C = g_saveState[menu->player];
    sub_75E70();
    sub_190B10(menu);
    sub_71E20();
}
