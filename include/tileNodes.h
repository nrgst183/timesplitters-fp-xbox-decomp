#ifndef M_TILENODES_H
#define M_TILENODES_H
#include "level.h"
/* the path nodes that belong to a tile, as they are in its file; the links stand behind the nodes */
typedef struct TileNodes { int unk00, numNodes, numLinks; PathNode node[1]; } TileNodes;
extern TileNodes *dword_785000[45], *dword_789440[45];      /* by kind of tile: the plain ones and those for pickups; made by sub_330DF0 */
#endif
