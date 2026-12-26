#ifndef M_MAPFILE_H
#define M_MAPFILE_H
/* Layout of a map file, for mapFile.c, mapText.c and editorUndo.c. MAP_CHUNK_HEADER is in editor.h. */
#define MAP_FILE_SIZE 0x7FE0
#define MAP_FILE_MAGIC 0xC77667
#define MAP_FILE_VERSION 301
#define MAP_CHUNK_TILES 0xC77669
#define MAP_CHUNK_END 0xC7766A
#define MAP_CHUNK_OBJECT 0xC7766C
#define MAP_CHUNK_ACTION 0xC7766D
#define MAP_CHUNK_GROUP 0xC7766F
#define MAP_CHUNK_GROUP_DATA 0xC77673

typedef struct MapChunk { int tag, size; } MapChunk;
typedef struct MapFile { int magic, version; } MapFile;     /* the chunks follow */

/* map that comes with the game, 20 bytes, 8 at dword_52EBB0 */
typedef struct BuiltInMap { int firstText, unk04, name; char *file; int unk10; } BuiltInMap;

/* a tile in the map file, chunk MAP_CHUNK_TILES: 40 bytes, its links, and behind them its items */
typedef struct SavedLink {      /* 8 bytes, filled in by sub_333BA0 */
    unsigned short unk00, unk02;
    int   unk04;
} SavedLink;
ASSERT_SIZE(SavedLink, 8);

typedef struct SavedTile {
    int   type;                 /* 0x00 index into dword_529510 */
    signed char x, y, z, rot;   /* 0x04 */
    int   open;                 /* 0x08 sub_2FC680 */
    unsigned int colour[2];     /* 0x0C of the light: sub_338C40 */
    float unk14, unk18;         /* 0x14 TileLight.unk10, unk0C */
    unsigned short unk1C;  /* 0x1C */
    unsigned short numItems;    /* 0x1E */
    unsigned short numLinks;    /* 0x20 */
    unsigned char unk22;        /* 0x22 TileLight.unk04 */
    unsigned char unk23;
    short size;                 /* 0x24 of the record without its items */
    char  pad26[2];
    SavedLink links[1];         /* 0x28 */
} SavedTile;
ASSERT_OFFSET(SavedTile, links, 0x28);
SavedTile *sub_32A6D0(void *map, int n);

/* an item in the map file, 24 bytes and a word for each path node; what the first five hold depends on the type */
typedef struct SavedItem {
    int   unk00, unk04;
    short unk08;
    unsigned short unk0A;
    unsigned char unk0C;
    unsigned char drop;  /* 0x0D */
    short type;                 /* 0x0E */
    unsigned short unk10;
    short variant;              /* 0x12 */
    unsigned char numNodes;     /* 0x14 */
    unsigned char x, y, z;  /* 0x15 */
    int   node[1];              /* 0x18 */
} SavedItem;
ASSERT_OFFSET(SavedItem, node, 0x18);

/* a PlacedEntry in the map file, chunk 0xC7766B, 32 bytes: a door, j/mapSetup.c makes a DoorSetup of it */
typedef struct SavedEntry {
    signed char x, z, y;        /* 0x00 */
    char  kind;                 /* 0x03 PlacedEntry.unk06: below 11 one of the sides */
    unsigned char unk04, unk05, unk06, pad07;
    short id;                   /* 0x08 */
    char  pad0A[2];
    int   unk0C;                /* 0x0C 1 */
    SavedLink link[2];          /* 0x10 the first is known */
} SavedEntry;
ASSERT_SIZE(SavedEntry, 32);

typedef struct SavedTarget { unsigned short node; unsigned char tile, unk03; } SavedTarget;
/* an EditorObject in the map file, chunk MAP_CHUNK_OBJECT, 68 bytes and its targets */
typedef struct SavedObject {
    char  name[32];
    char  kind;                 /* 0x20 */
    char  pad21;
    short index;                /* 0x22 */
    unsigned short unk24;
    short unk26;
    unsigned char unk28;
    char  pad29;
    short unk2A;
    unsigned short numTargets;  /* 0x2C */
    unsigned short unk2E;
    unsigned char unk30, unk31;
    int   direction;            /* 0x34 */
    int   unk38, unk3C;
    unsigned short unk40;
    unsigned short type;        /* 0x42 */
    SavedTarget target[1];      /* 0x44 */
} SavedObject;
ASSERT_OFFSET(SavedObject, target, 0x44);

#endif
