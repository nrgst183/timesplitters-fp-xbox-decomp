#ifndef MAPVIEW_H
#define MAPVIEW_H
#include "editor.h"
/* the window with the map, and the tiles, for the screens of the map maker and for the maps in the game: src/m/mapDraw.c, tileLight.c, src/l,
   src/h/tileCells.c. A header of its own, so that the number of declarations in the large ones stays */

extern TileLight dword_783A60;   /* the light being edited */
extern Colours dword_783A80;   /* palette of light colours, rgb in the upper bytes */
extern int   dword_783DE4, dword_783CCC;                    /* size of the window with the map, in pixels */
extern float dword_783DE0, dword_783DDC;                    /* cells in the window */
extern float dword_7844AC;
extern Mtx   unk_528DA8[4];                                 /* by turn, for mirrored tiles */
extern char  byte_7850C0[6][45][64];                        /* names of the files of path nodes by tile set, for TileShape.unk11 from 1 on */
extern MenuDef off_52EA38[], off_52EA48[];                  /* menus */
#endif
