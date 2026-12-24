#ifndef MAPCALLS_H
#define MAPCALLS_H
#include "types.h"
#include "editor.h"
#include "menu.h"
#include "weapons.h"
/* the maps and the map maker, for other areas. A header of its own, so that the number of declarations in the large ones stays */

/* src/h/mapScript.c */
int sub_33DDA0(int item, int variant);

/* src/h/tileCells.c */
int sub_331920(int type, int open);
int sub_331970(int type);
int sub_331990(int open);
int sub_331A20(int type, int open);

/* src/l/mapFind.c */
int sub_2FC470(MapTile *t);
WeaponInfo *sub_2FE780(int i);
int sub_2FE840(int item);
void sub_2FEA00(Vec3 *place, MenuItem *window, int kind, int *out);
void sub_2FEBF0(int fresh);

/* src/l/mapItems.c */
int sub_2F77E0(int item);
int sub_2F7830(int item);
int sub_2F7DA0(int item);
int sub_2F7DC0(int item);

/* src/m/editorObjects.c */
int sub_31BDB0(void);
void editorObjectDelete(int i);
int sub_31D2D0(EditorObject *obj);
int sub_31D2F0(int kind);

/* src/m/editorSets.c */
int sub_311A80(int i);
int sub_311A90(int i);
void *sub_311BB0(void);
int sub_311C00(int type);
int sub_312AD0(void);

/* src/m/editorUndo.c */
void sub_337760(char *map);

/* src/m/itemMenus.c */
int sub_3162B0(MapTile *tile);

/* src/m/mapDraw.c */
void sub_30DE40(float x, float y, TileShape *shape, int mode, MapTile *tile, float alpha, int links);

/* src/m/mapFile.c */
void sub_32A500(void);
void *sub_32A600(void *map);
void sub_32A860(void);

/* src/m/mapText.c */
void sub_338180(int tileSet, int a);

/* src/m/mapTiles.c, stageTable.c, tileLight.c */
MapItem *mapItemAdd(MapTile *tile, ItemPos pos, MapItem *item);
StageDef *stageGet(int i);
int sub_31A130(MapTile *tile, int colour, TileLight *light, int (*differs)(TileLight *, TileLight *));
int mapAddTiles(MapTile *tiles, int *size);
MapTile *mapTileCreate(int type, float x, float y, int z, int rot, int unk);
int mapCountTiles(void);
int mapCountItems(int type);

/* src/m/mission.c */
GroupKind *groupKindGet(int i);
int sub_31DA80(void);
int sub_31DBC0(int target);
void sub_31DD10(int *out, unsigned char bits);
void sub_31EB40(float x, float y, float alpha);
void sub_320EA0(TileLight *in, int n);
void sub_320FC0(ItemPos *in, unsigned int size);
TileLight *groupLight(EditorGroup *group);
void groupSetTileLight(TileLight *light, int group, int i);
char *sub_321480(EditorGroup *group, int i);
int sub_322190(int group);
void sub_326280(Menu *menu);

/* src/m/stageTable.c */
int stageUnk0D(int i);

/* src/m/tileLight.c */
unsigned char lightColourFind(int rgba);
#endif
