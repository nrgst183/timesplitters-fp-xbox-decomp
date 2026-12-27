/* Map files: the chunks of a loaded map, the list of saved maps, and the screens that load, save and delete them. */
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "loadList.h"
#include "mapFile.h"
#include "menu.h"
#include "text.h"
#include "sound.h"
#include "system.h"
#include "net.h"
#include "rooms.h"
#include "maths.h"
#include "draw.h"
#include "game.h"
#include "pak.h"
#include "loading.h"
#include "maptiles.h"
#include "uicalls.h"
#include "menucalls.h"
#include "worldcalls.h"

char *sub_82860(void);
void sub_2D85D0(Menu *menu);

#define MAX_SAVED_MAPS 50

typedef struct FileItem {
    char  pad00[0xE];
    short type;                 /* 0x0E */
    char  pad10[4];
    unsigned char numUnk;       /* 0x14 words at the end */
    char  pad15[3];
} FileItem;

typedef void (*PopupFn)(Menu *);

static Menu     *dword_764A50;
static unsigned int dword_764A54;       /* chosen entry of the list */
static unsigned int dword_765A80;       /* 1 = go to a screen afterwards, 8 = online game */
static int       dword_7657A0;          /* 0 = load, 1 = save */
static int       dword_7630C8;          /* the list shows the built-in maps */
static int       dword_7630D0, dword_763E28, dword_765AF4, dword_765AF8, dword_765B04;
static void     *dword_765AFC, *dword_7630CC;       /* screens to go to afterwards */
static int       dword_7657F8;
static float     dword_7630D4;
static char      byte_7630D8;
static char      unk_7630E0[100][34], byte_763E2C[32];     /* dates in the list. 3,400 bytes are shown, 50 rows are used; that all are rows, 100 of them, is a guess */
static char      unk_765800[512];
extern MenuDef off_52EA68[1], off_52EA78[1], off_52EA88[1], off_52EA98[1], off_52EAA8[1], off_52EAB8[1];
void  sub_32C910(Menu *menu);
static char      byte_7657A8[80];       /* title of the list */
static char      byte_765A00[128];      /* text about the free space */
static char      unk_764A58[100][34];   /* names in the list; its length as that of unk_7630E0, the same guess */
int   sub_190AA0(void);
char *sub_82800(int device);
void  sub_191470(Menu *menu, MenuItem *item, float *box);
void  debugNull();
int   sub_1908A0(void);
int   sub_190A70(void);
int   sub_190680(void);
int   sub_190620(int a1, char *name);
int   sub_190900(SavedMap *entry, char *buf, int isNew);
char *sub_82890(void);

static LaunchData dword_763E50;

void  sub_827D0(int device);
char *sub_82820(void);
int   sub_827C0(void);
unsigned long __stdcall XLaunchNewImageA(const char *path, void *data);
BuiltInMap *sub_3377D0(int i);
void  sub_3377C0(int i);
void  sub_337E80(int i);
int   sub_190690(void);
void  sub_190A80(void);
char *sub_82950(int message, char *name);
void  sub_82650(Menu *, int param, char *text, PopupFn yes, PopupFn no);
void  popupMessage(Menu *, int param, char *text, PopupFn done);
void  popupQuestion(Menu *, int param, char *text, PopupFn yes, PopupFn no);
void  popupTimed(Menu *, int param, char *text, PopupFn done, float seconds);
void sub_82EC0(void);

int sub_32A370(int on)
{
    int old = (dword_765A80 >> 1) & 1;

    if (on)
        dword_765A80 |= 2;
    else
        dword_765A80 &= ~2;
    return old;
}

int sub_32A3A0(void)
{
    if (dword_765A80 & 2)
        return 1;
    return 0;
}

int sub_32A3B0(void)
{
    if (dword_765A80 & 4)
        return 1;
    return 0;
}

/* restarts into the dashboard to free space */
void sub_32A3C0(Menu *menu)
{
    memset(&dword_763E50, 0, sizeof(dword_763E50));
    dword_763E50.unk00 = 2;
    dword_763E50.unk04 = 0;
    dword_763E50.unk08 = sub_25B80(sub_827F0());
    dword_763E50.unk0C = saveBlocksNeeded(0x8000);
    XLaunchNewImageA(0, &dword_763E50);
}

void sub_32A420(void)
{
    if (dword_765A80 & 1) {
        sub_771D0(dword_7BB1E8);
        sub_2D85D0(dword_7BB1E8);
    } else {
        sub_77320(dword_7BB1E8, menuTop());
    }
}

/* list the built-in maps */
void sub_32A4A0(void)
{
    int i;

    dword_778D38->count = 8;
    for (i = 0; i < 8; i++) {
        strncpy(dword_778D38->map[i].name, sub_3D7B0(sub_3377D0(i)->name), 31);
        dword_778D38->map[i].name[31] = 0;
    }
}

MapHeader *sub_32A5B0(void *map, int tag)
{
    char *p, *end;

    if (((MapFile *)map)->magic != MAP_FILE_MAGIC || ((MapFile *)map)->version != MAP_FILE_VERSION)
        return 0;
    p = (char *)map + 8;
    end = (char *)map + MAP_FILE_SIZE;
    while (p < end) {
        MapChunk *chunk = (MapChunk *)p;
        p += sizeof(MapChunk);
        if (chunk->tag == tag)
            return (MapHeader *)p;
        if (chunk->tag == MAP_CHUNK_END)
            return 0;
        p += chunk->size;
    }
    return 0;
}

void *sub_32A600(void *map)
{
    return sub_32A5B0(map, MAP_CHUNK_END);
}

int sub_32A620(void)
{
    if (g_mapData && *(char *)sub_32A5B0(g_mapData, MAP_CHUNK_HEADER))
        return 1;
    return 0;
}

static __inline char *skipItem(char *p)
{
    return p + ((sizeof(FileItem) + ((FileItem *)p)->numUnk * 4 + 3) & ~3);
}

/* how many items of this type are on the map */
int sub_32A650(void *map, int type)
{
    int count = 0;
    char *p = (char *)sub_32A5B0(map, MAP_CHUNK_TILES);
    int numTiles = ((int *)sub_32A5B0(map, MAP_CHUNK_HEADER))[1];
    int i, k;

    for (i = 0; i < numTiles; i++) {
        SavedTile *tile = (SavedTile *)p;
        p += tile->size;
        if (tile->numItems > 0) {
            for (k = 0; k < tile->numItems; k++) {
                if (type == ((FileItem *)p)->type)
                    count++;
                p = skipItem(p);
            }
        }
    }
    return count;
}

/* the n-th tile of the file */
SavedTile *sub_32A6D0(void *map, int n)
{
    int i = 0, k;
    char *p = (char *)sub_32A5B0(map, MAP_CHUNK_TILES);

    for (; i < ((int *)sub_32A5B0(map, MAP_CHUNK_HEADER))[1]; i++) {
        SavedTile *tile = (SavedTile *)p;
        if (i == n)
            return tile;
        p += tile->size;
        if (tile->numItems > 0)
            for (k = 0; k < tile->numItems; k++)
                p = skipItem(p);
    }
    return 0;
}

/* tile in the same place as this one that reaches the given level */
SavedTile *sub_32A770(SavedTile *which, void *map, int z)
{
    SavedTile *result = 0;
    char *p = (char *)sub_32A5B0(map, MAP_CHUNK_TILES);
    int numTiles = ((int *)sub_32A5B0(map, MAP_CHUNK_HEADER))[1];
    int i, k;

    for (i = 0; i < numTiles; i++) {
        SavedTile *tile = (SavedTile *)p;
        TileShape *shape, *wanted;
        p += tile->size;
        shape = &dword_529510[tile->type];
        wanted = &dword_529510[which->type];
        if (tile->z <= z && shape->height + tile->z - 1 >= z
                && tile->x == which->x && tile->y == which->y
                && shape->width == wanted->width && shape->depth == wanted->depth)
            result = tile;
        if (result)
            break;
        if (tile->numItems)
            for (k = 0; k < tile->numItems; k++)
                p = skipItem(p);
    }
    return result;
}

static __inline void clearMapList(void)
{
    memset(dword_778D38, 0, sizeof(MapList));
    dword_778D38->state = 0;
    dword_778D38->count = 0;
}

void sub_32A860(void)
{
    int size = dword_79094C == EDITOR_LEVEL ? 0x190000 + sizeof(MapList) : sizeof(MapList);

    dword_778D38 = memAlloc(size, 1);
    clearMapList();
}

/* first free index, MAX_SAVED_MAPS when there is none */
int sub_32A8B0(void)
{
    char used[MAX_SAVED_MAPS];
    int i;

    memset(used, 0, sizeof(used));
    for (i = 0; i < dword_778D38->count; i++)
        used[dword_778D38->map[i].index] = 1;
    for (i = 0; i < MAX_SAVED_MAPS; i++)
        if (!used[i])
            break;
    return i;
}

int sub_32A940(SavedMap *map)
{
    int i = -1;

    if (dword_778D38->count < MAX_SAVED_MAPS) {
        i = dword_778D38->count++;
        dword_778D38->map[i] = *map;
    }
    return i;
}

void sub_32A980(unsigned int i)
{
    if (i < (unsigned int)dword_778D38->count) {
        if ((int)i < dword_778D38->count - 1)
            memcpy(&dword_778D38->map[i], &dword_778D38->map[i + 1], (dword_778D38->count - i - 1) * sizeof(SavedMap));
        dword_778D38->count--;
    }
}

void sub_32A9D0(Menu *menu)
{
    dword_765AF4 = 1;
    sub_79B70(dword_764A50, off_52EA98);
}

void sub_32A9F0(void)
{
    dword_7630D4 = 0.0f;
    clearMapList();
    sub_190A80();
    sub_79B70(dword_764A50, off_52EA68);
}

void sub_32AA40(Menu *menu)
{
    if (dword_7657A0 == 1 && dword_778D38->state != -1)
        dword_765AF8 = 1;
    else
        dword_765AF8 = 0;
    sub_79B70(dword_764A50, off_52EA88);
}

/* the chosen map is to be deleted */
void sub_32AA80(Menu *menu)
{
    byte_765A88 = dword_778D38->map[dword_764A54];
    dword_765AF4 = 5;
    sub_79B70(dword_764A50, off_52EA98);
}

/* the chosen map is to be overwritten */
void sub_32AAD0(Menu *menu)
{
    byte_765A88 = dword_778D38->map[dword_764A54];
    dword_7630D0 = 1;
    byte_7630D8 = 0;
    dword_765AF4 = 7;
    menu->flags |= 0x20002;
    sub_71DA0(menu);
    sub_79B70(dword_764A50, off_52EA98);
}

static __inline void playSound(int id)
{
    SoundRequest s;
    sub_45390(&s);
    s.id = id;
    sub_45820(&s);
}

/* a storage unit was chosen; 999 = the built-in maps */
void sub_32AB40(Menu *menu)
{
    if (menu->item > -1 && menu->item < 11) {
        if (!sub_24E60(menu->item)) {
            if (dword_7BA16C)
                playSound(dword_7BA178->error);
        } else {
            dword_7630C8 = 0;
            sub_827D0(menu->item);
            dword_765B04 = 4;
            dword_765AF4 = 1;
            sub_79B70(dword_764A50, off_52EA98);
        }
    } else if (menu->item == 999) {
        sub_827D0(-1);
        dword_7630C8 = 1;
        sub_32A4A0();
        dword_765AF8 = 0;
        sub_79B70(dword_764A50, off_52EA88);
    }
}

void sub_32AC30(Menu *menu)
{
    dword_765AF4 = 1;
    byte_7630D8 = 0;
    sub_79B70(dword_764A50, off_52EA98);
}

/* a name was typed: ask before a map of that name is replaced */
void sub_32AC60(Menu *menu)
{
    int i;

    if (byte_765A88.name[0]) {
        for (i = 0; i < dword_778D38->count; i++) {
            if (strcmp(dword_778D38->map[i].name, byte_765A88.name) == 0) {
                dword_764A54 = i;
                sub_82650(menu, -1, sub_82950(42, dword_778D38->map[i].name), sub_32AAD0, sub_32A9D0);
                return;
            }
        }
        dword_7630D0 = 0;
        dword_765AF4 = 7;
        sub_79B70(dword_764A50, off_52EA98);
    } else {
        dword_765AF4 = 1;
        byte_7630D8 = 0;
        sub_79B70(dword_764A50, off_52EA98);
    }
}

void sub_32AD60(Menu *menu)
{
    sub_32AC60(menu);
}

void sub_32AD70(Menu *menu)
{
    sub_75B70(0, 0, 0.0f, 0, 0);
    sub_7D090(menu, byte_765A88.name, 31, 50.0f, 0, 0, sub_32AD60, sub_361710)->unk224[1] ^= 2;
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

/* draws the date of a saved map at the end of its line */
void sub_32ADD0(Menu *menu, MenuItem *item, Rect *rect)
{
    float scale = 1.0f;
    int colour, colour2;
    float width, height;
    int date;

    if (dword_79094C == 101)
        scale = 4.5f;
    sub_75F60(menu, item, &colour, &colour2);
    sub_3FA70(1);
    date = dword_778D38->map[item->id].date;
    strcpy(unk_7630E0[item->id], dateToString(date));
    textSetFont(15);
    width = textWidth(unk_7630E0[item->id]);
    height = textHeight(unk_7630E0[item->id]);
    sub_41E30(rect->x1 - dword_7BA038 * scale - width, (rect->y1 + rect->y0) * 0.5f - height * 0.5f, unk_7630E0[item->id], colour, colour2);
    sub_3FA70(0);
}

/* the message while maps are read or written */
void sub_32AEE0(Menu *menu)
{
    if (dword_765A80 & 1) {
        sub_75B70(0x20000, 0, 45.0f, 0, 0);
        sub_79D60(sub_82860(), -1, 0xC04, 0.0f, 0, 0);
        sub_79D60(sub_3D7B0(3688), -1, 0xD04, 0.0f, 0, 0);
        sub_79D60(sub_3D7B0(6534), -1, 0xD04, 0.0f, 0, 0);
    } else {
        sub_75B70(0x20800, 0, 60.0f, 0, 0);
        sub_71B10(1, 0.0f, 1, 1);
        sub_71C50(0x20804);
        if (sub_74760(menu) && dword_765AF4 != 7 && dword_765AF4 != 9 && dword_765AF4 != 12) {
            sub_79D60(sub_82860(), -1, 0, 10.0f, 0, 0);
            sub_79D60(sub_3D7B0(6534), -1, 0x100, 10.0f, 0, 0);
        }
    }
    sub_32A420();
}

/* load a map */
void sub_32AFE0(Menu *menu, void *done, void *cancel, int a)
{
    dword_765A80 = 1;
    if (onlineIsLive() && netIsActive())
        dword_765A80 |= 8;
    dword_7630C8 = 0;
    dword_7657A0 = 0;
    dword_763E28 = 0;
    dword_7630D4 = 0.0f;
    dword_7657F8 = a;
    dword_764A50 = menu;
    dword_7630CC = done;
    dword_765AFC = cancel;
    clearMapList();
    sub_190A80();
    sub_79B70(dword_764A50, off_52EA68);
}

void sub_32B090(Menu *menu, void *done, void *cancel, int a)
{
    dword_765A80 = 5;
    dword_7630C8 = 0;
    dword_7657A0 = 0;
    dword_763E28 = 0;
    dword_7630D4 = 0.0f;
    dword_7657F8 = a;
    dword_764A50 = menu;
    dword_7630CC = done;
    dword_765AFC = cancel;
    clearMapList();
    sub_190A80();
    sub_79B70(dword_764A50, off_52EA68);
}

/* save a map, with a name to suggest */
void sub_32B120(Menu *menu, void *done, void *cancel, char *name)
{
    if (name) {
        strncpy(byte_763E2C, name, 32);
        byte_763E2C[31] = 0;
    } else {
        byte_763E2C[0] = 0;
    }
    dword_765A80 = 1;
    dword_7657A0 = 1;
    dword_764A50 = menu;
    dword_7630CC = done;
    dword_7657F8 = 0;
    dword_7630C8 = 0;
    dword_763E28 = 0;
    dword_765AFC = cancel;
    dword_7630D4 = 0.0f;
    clearMapList();
    sub_190A80();
    sub_79B70(dword_764A50, off_52EA68);
}

void sub_32B1D0(void)
{
    dword_764A50 = dword_7842A8;
    dword_765A80 = 0;
    dword_7657F8 = 1;
    dword_7630C8 = 0;
    dword_7657A0 = 0;
    dword_7630D4 = 0.0f;
    clearMapList();
    sub_190A80();
    sub_79B70(dword_764A50, off_52EA68);
}

void sub_32B240(void)
{
    dword_7657F8 = 1;
    dword_7657A0 = 1;
    dword_764A50 = dword_7842A8;
    dword_765A80 = 0;
    dword_7630C8 = 0;
    dword_7630D4 = 0.0f;
    clearMapList();
    sub_190A80();
    sub_79B70(dword_764A50, off_52EA68);
}

/* finished: go to the screen asked for */
void sub_32B2B0(Menu *menu)
{
    sub_82EC0();
    clearMapList();
    if (dword_765A80 & 1) {
        if (dword_7657A0 == 1) {
            if (dword_763E28 && dword_7630CC)
                sub_79B70(dword_764A50, dword_7630CC);
            else if (dword_765AFC && !dword_763E28)
                sub_79B70(dword_764A50, dword_765AFC);
            else
                sub_79860(dword_764A50, off_523830, -1);
        } else if (dword_7657A0 == 0) {
            if (dword_763E28 && dword_7630CC)
                sub_79B70(dword_764A50, dword_7630CC);
            else if (dword_765AFC && !dword_763E28)
                sub_79B70(dword_764A50, dword_765AFC);
            else
                sub_79860(dword_764A50, off_523830, -1);
        }
    } else {
        dword_7844A8->flags2 &= ~0x800;
        sub_311930();
    }
}

void sub_32B380(Menu *menu)
{
    if (!(dword_765A80 & 1)) {
        if (onlineIsLive() && !dword_762CBC) {
            sub_79B70(dword_764A50, off_52EAB8);
            return;
        }
        if (!onlineIsLive() && sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->unk08) {
            sub_79B70(dword_764A50, off_52EAA8);
            return;
        }
    }
    sub_32B2B0(menu);
    sub_300580();
}

/* a map was read: check it and use it */
void sub_32B400(Menu *menu)
{
    int crc = *(int *)((char *)g_mapData + byte_765A88.size - 4);

    if (dword_7630C8 || crc32Check((unsigned char *)g_mapData, byte_765A88.size - 4, crc)) {
        if (dword_765A80 & 1) {
            dword_765B04 = 0;
            dword_78407C = 0;
            popupTimed(menu, -1, sub_82950(44, 0), sub_32B2B0, 1.5f);
            dword_763E28 = 1;
            dword_784020 = sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->tileSet;
            return;
        }
        if (sub_301A90(g_mapData, 0)) {
            dword_765B04 = 0;
            sub_309050();
            sub_308F40();
            sub_336640(1);
            dword_78407C = 0;
            popupTimed(menu, -1, sub_82950(44, 0), sub_32B380, 1.5f);
            dword_763E28 = 1;
            return;
        }
    }
    memset(g_mapData, 0, MAP_FILE_SIZE);
    popupMessage(menu, -1, sub_82950(26, byte_765A88.name), sub_32B2B0);
}

/* reports an error */
void sub_32B540(Menu *menu, int error)
{
    int blocks;

    switch (error) {
    case 2:
        if (sub_827F0() >= 8) {
            sub_25C30(sub_827F0(), 0, &blocks);
            sub_3D7F0(unk_765800, sub_3D7B0(6539), "d", saveBlocksNeeded(0x8000) - blocks);
            strcat(unk_765800, " ");
            strcat(unk_765800, sub_3D7B0(6521));
            popupQuestion(menu, -1, unk_765800, sub_32A3C0, sub_32B2B0);
        } else {
            sub_3D7F0(unk_765800, sub_3D7B0(6518), "s", sub_82820());
            popupMessage(menu, -1, unk_765800, sub_32B2B0);
        }
        break;
    default:
        sub_24950(sub_827F0(), error, unk_765800, sub_827C0(), sub_3D7B0(6542), sub_3D7B0(6542));
        popupMessage(menu, -1, unk_765800, sub_32B2B0);
        break;
    }
}

/* the screen that offers the storage units; 999 = the built-in maps */
void sub_32B6A0(Menu *menu)
{
    int none = !sub_190AA0();
    int rows = 0;
    int flags, i;

    sub_82840();
    flags = 0x2000C;
    if (!none)
        flags |= 0x8000;
    if (!(dword_765A80 & 1))
        flags |= 0x800;
    dword_7630D4 += (1.0f / dword_4E8CEC) * dword_4E7948;
    sub_75B70(flags, 0, 60.0f, none ? 0 : sub_32AB40, none ? 0 : sub_32B2B0);
    menu->unk218 = 4;
    sub_71B10(1, 2.0f, 1, 1);
    sub_71C50(0x20000);
    if (dword_7657A0 == 0)
        menu->title = sub_3D7B0(3759);
    else if (dword_7657A0 == 1)
        menu->title = sub_3D7B0(3760);
    if (dword_765A80 & 1) {
        sub_79D60(menu->title, -1, 0x804, 0.0f, 0, 0);
        sub_795B0(1.5f);
        sub_784A0(1.5f);
        sub_795B0(1.5f);
    }
    sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    if (none) {
        sub_79D60(sub_3D7B0(6534), -1, 0x100, 0.0f, 0, 0);
    } else {
        if (!(dword_765A80 & 1)) {
            sub_79D60(sub_3D7B0((dword_7657A0 != 0) + 3060), -1, 4, 0.0f, 0, 0);
            sub_78540();
        }
        sub_71BE0(1, 8.0f, 8.0f);
        if (!dword_7657A0 && dword_7657F8) {
            sub_79D60(sub_3D7B0(3761), 999, 0, 0.0f, 0, 0);
            rows = 1;
        }
        debugNull(1);
        for (i = 0; i < 11; i++)
            if (i != 10 && sub_190AC0(i)) {
                sub_79D60(sub_82800(i), i, 0x4000, 0.0f, 0, sub_191470);
                rows++;
            }
    }
    sub_781A0();
    sub_75E70();
    if (!menu->list && (dword_765A80 & 1) && rows)
        sub_770E0(menu, 0);
    sub_32A420();
}

/* new entry of the list: ask for a name */
void sub_32B9C0(Menu *menu)
{
    if (sub_32A8B0() == MAX_SAVED_MAPS) {
        popupMessage(menu, -1, sub_82950(32, 0), sub_32B2B0);
        return;
    }
    byte_7630D8 = 1;
    if (dword_79094C == 101 && byte_763E2C[0]) {
        strcpy(byte_765A88.name, byte_763E2C);
    } else {
        byte_763E2C[0] = 0;
        byte_765A88.name[0] = 0;
    }
    byte_765A88.index = sub_32A8B0();
    byte_765A88.size = 0;
    if (dword_765A80 & 1) {
        sub_7D010();
        sub_79B70(dword_764A50, off_52EA78);
    } else {
        sub_7D090(menu, byte_765A88.name, 31, 50.0f, 0, 0, sub_32AC60, sub_32AC30);
    }
}

void sub_32A500(void)
{
    int i;

    for (i = 0; i < 8; i++)
        sub_639E0(sub_3377D0(i)->file, 0);
}

/* reads a built-in map */
static int sub_32A530(int i)
{
    LoadFile *file;

    memset(g_mapData, 0, MAP_FILE_SIZE);
    file = sub_630C0(sub_3377D0(i)->file);
    if (file) {
        dword_762CBC = 0;
        memcpy(g_mapData, file->data, file->size);
        if (((MapFile *)g_mapData)->magic == MAP_FILE_MAGIC && ((MapFile *)g_mapData)->version == MAP_FILE_VERSION) {
            sub_337E80(i);
            return 1;
        }
        ((MapFile *)g_mapData)->magic = 0;
    }
    return 0;
}

/* load the chosen map, or replace it when saving */
void sub_32BA90(Menu *menu)
{
    int error;

    if (!dword_7657A0) {
    if (dword_764A54 >= (unsigned int)dword_778D38->count)
        return;
    byte_765A88 = dword_778D38->map[dword_764A54];
    if (dword_7630C8) {
        if (sub_32A530(dword_764A54)) {
            sub_3377C0(dword_764A54);
            dword_765B04 = 0;
            if (dword_765A80 & 1) {
                popupTimed(menu, -1, sub_82950(44, 0), sub_32B2B0, 1.5f);
                dword_78407C = 0;
                dword_763E28 = 1;
                dword_784020 = sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->tileSet;
                return;
            }
            if (sub_301A90(g_mapData, 4)) {
                sub_309050();
                sub_308F40();
                sub_336640(1);
                popupTimed(menu, -1, sub_82950(44, 0), sub_32B380, 1.5f);
                dword_763E28 = 1;
                dword_78407C = 0;
                return;
            }
        }
        popupMessage(menu, -1, sub_82950(26, byte_765A88.name), sub_32B2B0);
    } else {
        error = sub_190530(&byte_765A88, g_mapData);
        dword_765B04 = 2;
        if (error != 0 && error != 1) {
            memset(g_mapData, 0, MAP_FILE_SIZE);
            sub_32B540(menu, error);
        } else {
            dword_765AF4 = 4;
            sub_79B70(dword_764A50, off_52EA98);
        }
    }
    } else {
        sub_82650(menu, -1, sub_82950(42, dword_778D38->map[dword_764A54].name), sub_32AAD0, sub_32A9D0);
    }
}

/* buttons of the list */
static void sub_32BC90(Menu *menu)
{
    SavedMap *map;
    int canDelete;

    sub_74910(menu, 0, 0);
    dword_764A54 = menu->item;
    if (dword_764A54 >= (unsigned int)dword_778D38->count)
        return;
    map = &dword_778D38->map[dword_764A54];
    switch (dword_7657A0) {
    case 0:
        if (menuGetFocused(dword_7BA260[dword_7BA9E0].root)->buttons & 0x10) {
            if (dword_79094C == 101)
                sub_32BA90(menu);
            else
                popupQuestion(menu, -1, sub_82950(41, map->name), sub_32BA90, sub_32B2B0);
        }
        break;
    case 1:
        canDelete = sub_827F0() == 10 ? 2 : 0;
        sub_74910(menu, 2, canDelete);
        if (menuGetFocused(dword_7BA260[dword_7BA9E0].root)->buttons & 0x10) {
            sub_32BA90(menu);
        } else if (!canDelete && (menuGetFocused(dword_7BA260[dword_7BA9E0].root)->buttons & 0x40)) {
            popupQuestion(menu, -1, sub_82950(40, map->name), sub_32AA80, sub_32A9D0);
        }
        break;
    }
}

void sub_32BDD0(Menu *menu)
{
    MenuItem *item = menu->list;
    int focused = menu == menuGetFocused(dword_7BA260[dword_7BA9E0].root);
    int error;

    if (popupIsOpen())
        return;
    sub_25980();
    if (!dword_7630C8) {
        error = sub_190690();
        if (error != 1) {
            sub_827B0(dword_7657A0 ? 2 : 1);
            sub_32B540(menu, error);
            sub_827B0(-1);
            return;
        }
    }
    if (item && item->id > -1 && focused && !(item->flags & 1)) {
        sub_32BC90(menu);
        return;
    }
    sub_746D0(menu);
    if (!dword_7630C8) {
        error = sub_190690();
        if (error != 1) {
            sub_827B0(dword_7657A0 ? 2 : 1);
            sub_32B540(menu, error);
            sub_827B0(-1);
        }
    }
}

/* The list of the saved maps, or of the built-in ones */
void sub_32BEA0(Menu *menu)
{
    float height = 60.0f;
    int rows = 0, i;
    if (dword_765A80 & 1)
        height = 80.0f;
    sub_75B70((dword_79094C == 101 ? 0 : 8) | 0x804, 0, height, 0, sub_32A9F0);
    menu->unk218 = 4;
    sub_71B10(1, 0.0f, 1, 1);
    sub_71C50(0x20000);
    if (dword_7630C8) {
        sprintf(byte_7657A8, "%s", sub_3D7B0(3761));
        menu->title = byte_7657A8;
    } else if (!(dword_765A80 & 1)) {
        if (!g_language)
            sprintf(byte_7657A8, "%s %s", sub_3D7B0(2762), sub_82820());
        else
            sprintf(byte_7657A8, "%s", sub_82820());
        menu->title = byte_7657A8;
    } else {
        sprintf(byte_7657A8, "%s %s", sub_3D7B0(2762), sub_82820());
        if (!dword_7657A0)
            menu->title = sub_3D7B0(3759);
        else
            menu->title = sub_3D7B0(3760);
    }
    if (dword_79094C == 101) {
        sub_79D60(byte_7657A8, -1, 0x804, 0.0f, 0, 0);
        sub_795B0(1.5f);
        sub_784A0(1.5f);
        sub_795B0(1.5f);
    }
    if (dword_79094C == 101)
        sub_78050(45.0f, 0);
    else
        sub_78170(88.5f - menuTop(), 0, 0.0f, 0.0f);
    if (dword_765AF8) {
        if (!(dword_765A80 & 1)) {
            sub_25D60(sub_827F0(), byte_765A00);
            sub_79D60(byte_765A00, -1, 0x104, 2.0f, 0, 0);
            sub_784A0(2.0f);
            rows = 1;
        }
        sub_79D60(sub_3D7B0(2759), -1, 0x100, 2.0f, sub_32B9C0, 0);
        sub_784A0(2.0f);
        rows++;
    }
    if (dword_778D38->count > 0) {
        if (dword_7630C8) {
            for (i = 0; i < dword_778D38->count; i++) {
                int off;
                strcpy(unk_764A58[i], dword_778D38->map[i].name);
                off = 0;
                if (!dword_778D38->map[i].unk68 && (dword_765A80 & 0xC))
                    off = 1;
                else
                    rows++;
                sub_79D60(unk_764A58[i], i, off | 0x4000100, 2.0f, 0, dword_7630C8 ? 0 : sub_32ADD0);
            }
        } else {
            for (i = dword_778D38->count - 1; i >= 0; i--) {
                int off;
                sub_71BE0(1, 1.5f, 21.0f);
                strcpy(unk_764A58[i], dword_778D38->map[i].name);
                off = 0;
                if (!dword_778D38->map[i].unk68 && (dword_765A80 & 0xC))
                    off = 1;
                else
                    rows++;
                sub_79D60(unk_764A58[i], i, off | 0x900, 2.0f, 0, dword_7630C8 ? 0 : sub_32ADD0);
            }
        }
    } else if (!dword_7657A0) {
        char *device = sub_82820();
        sub_79D60(strFormat("%s %s", sub_3D7B0(971), device), -1, 0x904, 0.0f, 0, 0);
    }
    sub_781A0();
    if (dword_765A80 & 1) {
        if (rows)
            sub_74A00(0, sub_3D7B0(6694), 0, 0);
        sub_74A00(1, sub_3D7B0(2744), 0, 0);
        sub_74A00(2, sub_3D7B0(2497), 2, 0);
    } else {
        sub_74A00(1, sub_3D7B0(2744), 0, 0);
        if (rows)
            sub_74A00(0, sub_3D7B0(2711), 2, 0);
        if (dword_7657A0 == 1)
            sub_74A00(2, sub_3D7B0(2497), 2, 0);
    }
    sub_75E70();
    sub_32A420();
}

/* says what went wrong; device chooses the text */
static __forceinline void fileError(Menu *menu, int device, int error)
{
    sub_827B0(device);
    sub_32B540(menu, error);
    sub_827B0(-1);
}

/* one step of loading, saving or deleting while the box "please wait" is open */
void sub_32C410(Menu *menu)
{
    int error, i;
    void *map;

    if (popupIsOpen() || !sub_74760(menu))
        return;
    sub_25980();
    switch (dword_765AF4) {
    case 1:                     /* look for the maps */
        if (!dword_7630C8) {
            error = sub_190690();
            if (error != 1) {
                fileError(menu, dword_7657A0 ? 2 : 1, error);
                return;
            }
            error = sub_1908A0();
            if (error != 1 && error != 0) {
                fileError(menu, dword_7657A0 ? 2 : 1, error);
                return;
            }
        }
        dword_765AF4 = 2;
        break;
    case 2:
        error = sub_190690();
        if (error != 1) {
            fileError(menu, dword_7657A0 ? 2 : 1, error);
            return;
        }
        if (menu->stateTime >= 1.5f)
            sub_32AA40(menu);
        break;
    case 4:                     /* load */
        error = sub_190A70();
        if (error == 1)
            sub_32B400(menu);
        else if (error)
            fileError(menu, 1, error);
        break;
    case 14:
    case 15:
        error = sub_190690();
        if (error == 1) {
            error = sub_190680();
            if (error == 1 || error == 0) {
                dword_765AF4 = 16;
                break;
            }
        }
        sub_32B540(menu, error);
        break;
    case 16:
        error = sub_190A70();
        if (error == 1) {
            dword_765B04 = 0;
            dword_765AF4 = 1;
        } else if (error)
            sub_32B540(menu, error);
        break;
    case 5:                     /* delete */
        error = sub_190620(dword_764A54, byte_765A88.name);
        dword_765B04 = 3;
        if (error == 1 || error == 0) {
            byte_7630D8 = 0;
            dword_764A54 = 0;
            dword_765AF4 = 13;
        } else
            sub_32B540(menu, error);
        break;
    case 6:                     /* a name was typed: is there a map of that name */
        error = sub_190A70();
        if (error == 1) {
            for (i = 0; i < dword_778D38->count; i++)
                if (strcmp(dword_778D38->map[i].name, byte_765A88.name) == 0) {
                    dword_764A54 = i;
                    sub_82650(menu, -1, sub_82950(42, dword_778D38->map[i].name), sub_32AAD0, sub_32A9D0);
                    return;
                }
            dword_7630D0 = 0;
            dword_765AF4 = 7;
        } else if (error)
            sub_32B540(menu, error);
        break;
    case 7:                     /* make the file */
        byte_765A88.date = dateNow();
        strcpy(byte_783F00, byte_765A88.name);
        if ((dword_765A80 & 1) && (dword_765A80 & 2))
            map = sub_69E60();
        else
            map = g_mapData;
        if (dword_765A80 & 1) {
            if (!sub_32A5B0(map, MAP_CHUNK_HEADER)) {
                popupMessage(menu, -1, sub_82950(27, byte_765A88.name), sub_32B2B0);
                return;
            }
            byte_765A88.size = sub_2FE0C0(map);
        } else
            byte_765A88.size = sub_3006C0(map, 11);
        if (byte_765A88.size <= 0) {
            sub_32B2B0(menu);
            return;
        }
        *(int *)((char *)map + byte_765A88.size) = crc32(map, byte_765A88.size);
        byte_765A88.size += 4;
        dword_765AF4 = 9;
        break;
    case 9:                     /* write it */
        error = sub_190690();
        if (error != 1) {
            fileError(menu, 2, error);
            return;
        }
        if (dword_765A80 & 2)
            error = sub_190900(&byte_765A88, (char *)sub_69E60(), dword_7630D0);
        else
            error = sub_190900(&byte_765A88, g_mapData, dword_7630D0);
        dword_765B04 = 1;
        if (error != 1 && error != 0) {
            fileError(menu, 2, error);
            return;
        }
        dword_765AF4 = 12;
        break;
    case 12:
        if (byte_7630D8)
            dword_764A54 = sub_32A940(&byte_765A88);
        else
            dword_778D38->map[dword_764A54] = byte_765A88;
        dword_765AF4 = 13;
        break;
    case 13:                    /* wait until it is written */
        error = sub_190A70();
        if (error == 1) {
            dword_765B04 = 0;
            if (sub_827C0() == 3) {
                popupTimed(menu, -1, sub_82950(44, 0), sub_32A9D0, 1.5f);
            } else {
                dword_763E28 = 1;
                dword_78407C = 0;
                popupTimed(menu, -1, sub_82950(44, 0), sub_32B2B0, 1.5f);
            }
        } else if (error) {
            if (byte_7630D8)
                sub_32A980(dword_764A54);
            popupMessage(menu, -1, sub_82890(), sub_32B2B0);
        }
        break;
    }
}

void sub_32C910(Menu *menu)
{
    sub_32B2B0(menu);
    sub_300580();
}

void sub_32C930(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(20), 469, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 471, 0x32000, 0.0f, sub_32C910, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_32C9F0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(19), 469, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 471, 0x32000, 0.0f, sub_32C910, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}
