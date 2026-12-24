/* A question about the cells of a kind of tile. */
#include "types.h"
#include "editor.h"
#include "maptiles.h"

/* 1 when a cell of the layer has one of the flags */
int sub_247A0(TileShape *shape, int layer, int flags)
{
    int found = 0;
    int x, z;

    for (x = 0; x < shape->width; x++)
        for (z = 0; z < shape->depth; z++)
            if (shape->cells[layer][z * shape->width + x] & flags) {
                found = 1;
                break;
            }
    return found;
}
