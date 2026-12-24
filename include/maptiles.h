#ifndef MAPTILES_H
#define MAPTILES_H
/* functions of the map maker that src/l and src/m share */
#include "editor.h"

int  sub_2F8140(float x, float y, float z);
int  sub_2F8780(MapTile *tile, int x, int y, int z, int kind, int length);
void sub_30DD40(MapTile *tile);
int  sub_334730(MapTile *tile, int layer);
int  sub_3344E0(ItemPos pos, int kind);
void floatRangeWiden(float *low, float *high);

int  sub_247A0(TileShape *shape, int layer, int flags);

int sub_2FDF50(int type);
int  sub_333700(int type);                                 /* these two in this order: it decides which one a sum calls first (0x23F390, 0x23FD10, 0x303A30, 0x307EF0) */
char *sub_303350(int item);
int sub_3129D0(void);
void sub_308F40(void);
void sub_309050(void);
unsigned int sub_30A2D0(TileLight *light);
ItemPos *sub_320FA0(EditorGroup *group, int i);
int groupCountEntries(int kind);
#endif
