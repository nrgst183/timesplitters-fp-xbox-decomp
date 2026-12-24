#include <string.h>
#include "editor.h"
#include "system.h"

#define NUM_SHAPES 45

extern int        dword_783FF4;
static char      *dword_762CCC;     /* memory for the rotated shapes */
static int        dword_762CD0;     /* bytes used */

void  tileShapeRotate(int type);

/* bytes of a rotated shape with its cells */
static int tileShapeSize(TileShape *shape)
{
    return (shape->width * shape->depth * shape->height * sizeof(int) + sizeof(TileShape) + 3) & ~3;
}

void tileShapesAlloc(void)
{
    int i, n, size = 0;

    for (i = 0; i < NUM_SHAPES; i++) {
        n = tileShapeSize(&dword_529510[i]);
        size += n;
        size += n;
        size += n;
    }
    size = (size + 15) & ~15;
    dword_762CCC = memAlloc(size, 1);
    memset(dword_762CCC, 0, size);
    dword_762CD0 = 0;
}

void tileShapesClear(void)
{
    memset(dword_783F40, 0, sizeof(dword_783F40));
    dword_783FF4 = 0;
}

static TileShape *tileShapeAlloc(int i)
{
    int *cells = (int *)(dword_762CCC + dword_762CD0);
    TileShape *shape = (TileShape *)cells;
    int k;

    cells += sizeof(TileShape) / sizeof(int);
    for (k = 0; k < dword_529510[i].height; k++) {
        shape->cells[k] = cells;
        cells += dword_529510[i].width * dword_529510[i].depth;
    }
    dword_762CD0 += tileShapeSize(&dword_529510[i]);
    return shape;
}

/* NONMATCHING: the order of two "or" and one shift (6 lines). Differential test INCOMPLETE (seeds 1, 77, 5303: instruction limit, 97% reached), no run different.
   Build the three other rotations of a shape */
void tileShapeRotate(int type)
{
    TileShape *shape = &dword_529510[type];
    TileShape *turned;
    int i, j, n, x, y, cell;
    int *src, *dst;

    for (n = 3; n; n--) {
        turned = tileShapeAlloc(type);
        turned->width = shape->depth;
        turned->depth = shape->width;
        turned->height = shape->height;
        turned->flags = shape->flags;
        for (i = 0; i < shape->height; i++) {
            dst = turned->cells[i];
            src = shape->cells[i];
            for (x = 0; x < shape->width; x++) {
                for (y = shape->depth - 1; y >= 0; y--) {
                    cell = src[x + y * shape->width];
                    if (!(cell & 0x100000) || !(cell & 0x200000)) {
                        if (cell & 0x100000)
                            cell = (cell & ~0x100000) | 0x200000;
                        else if (cell & 0x200000)
                            cell = (cell & ~0x200000) | 0x100000;
                    }
                    *dst++ = ((cell & 0x070707) << 1) | (((unsigned int)cell >> 3) & 0x010101) | (cell & 0xFFF0F0F0);
                }
            }
        }
        turned->numLinks = shape->numLinks;
        memcpy(turned->links, shape->links, sizeof(shape->links));
        for (j = 0; j < shape->numLinks; j++) {
            if (shape->links[j].kind == 6 || shape->links[j].kind == 5)
                continue;
            if (shape->links[j].kind > 6) {
                switch (shape->links[j].kind) {
                case 7:  turned->links[j].kind = 8;  break;
                case 8:  turned->links[j].kind = 9;  break;
                case 9:  turned->links[j].kind = 10; break;
                case 10: turned->links[j].kind = 7;  break;
                case 11: turned->links[j].kind = 12; break;
                case 12: turned->links[j].kind = 13; break;
                case 13: turned->links[j].kind = 14; break;
                case 14: turned->links[j].kind = 11; break;
                }
                if (turned->links[j].kind == 11 || turned->links[j].kind == 13) {
                    turned->links[j].unk01 = shape->depth - shape->links[j].unk02 + shape->links[j].side;
                    turned->links[j].unk02 = shape->links[j].unk01 + shape->links[j].side;
                } else {
                    turned->links[j].unk01 = shape->depth - shape->links[j].unk02;
                    if (!(shape->links[j].kind & 1) && turned->links[j].kind < 11)
                        turned->links[j].unk01 -= shape->links[j].side;
                    turned->links[j].unk02 = shape->links[j].unk01;
                }
            } else {
                turned->links[j].kind = shape->links[j].kind < 4 ? shape->links[j].kind + 1 : 1;
                turned->links[j].unk01 = shape->depth - shape->links[j].unk02;
                if (!(shape->links[j].kind & 1))
                    turned->links[j].unk01 -= shape->links[j].side;
                turned->links[j].unk02 = shape->links[j].unk01;
            }
        }
        turned->numParts = shape->numParts;
        memcpy(turned->part, shape->part, sizeof(shape->part));
        shape->rotated = turned;
        shape = turned;
    }
    shape->rotated = 0;
}

void tileShapesBuild(void)
{
    TileShape *shape;
    int i;

    for (dword_783FF4 = 0; dword_783FF4 < NUM_SHAPES; dword_783FF4++) {
        shape = &dword_529510[dword_783FF4];
        dword_783F40[dword_783FF4] = shape;
        for (i = 1; i < shape->height; i++)
            shape->cells[i] = shape->cells[i - 1] + shape->width * shape->depth;
        tileShapeRotate(dword_783FF4);
    }
}

void tileShapeCopy(TileShape *dst, TileShape *src)
{
    TileShape *p, *q;
    int i;

    dst[0] = *src;
    for (i = 0; i < 3; i++) {
        p = &dst[i];
        q = &dst[i + 1];
        q->width = p->depth;
        q->depth = p->width;
    }
}
