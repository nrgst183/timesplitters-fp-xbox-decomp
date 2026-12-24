/* 0x048350-0x048589: is a point in the plane of a polygon inside it? */
#include "types.h"
#include "rooms.h"

/* is a point in the plane of a face inside its corners? packed: the vertices are shorts, 1024 to a unit, counted from the origin */
int sub_48350(float *pos, void *vertices, PartFaces *faces, float *origin, int packed, Face *face)
{
    signed char *corners = faces->corners + face->corners;
    int u = face->unk04 & 3;
    int v = (face->unk04 >> 2) & 3;

    if (packed) {
        short x = (short)((pos[u] - origin[u]) * 1024.0f);
        short y = (short)((pos[v] - origin[v]) * 1024.0f);
        int num = face->numCorners, i;
        short *last = (short *)vertices + corners[num - 1] * 4;
        for (i = 0; i < num; i++) {
            short *next = (short *)vertices + corners[i] * 4;
            if ((next[v] - last[v]) * (x - last[u]) + (last[u] - next[u]) * (y - last[v]) > 0)
                return 0;
            last = next;
        }
    } else {
        float x = pos[u], y = pos[v];
        int num = face->numCorners, i;
        float *last = (float *)vertices + corners[num - 1] * 4;
        for (i = 0; i < num; i++) {
            float *next = (float *)vertices + corners[i] * 4;
            if ((next[v] - last[v]) * (x - last[u]) + (last[u] - next[u]) * (y - last[v]) > 0.0f)
                return 0;
            last = next;
        }
    }
    return 1;
}

/* the same for a piece of glass */
int sub_484D0(float *pos, Pane *pane)
{
    int u = pane->axis[0], v = pane->axis[1];
    float x = pos[u], y = pos[v];
    int num = pane->numCorners, i;
    PaneVertex *last = &pane->v[num - 1];

    for (i = 0; i < num; i++) {
        PaneVertex *next = &pane->v[i];
        float *a = &last->pos.x, *b = &next->pos.x;
        if ((a[u] - b[u]) * (y - a[v]) + (b[v] - a[v]) * (x - a[u]) > 0.0f)
            return 0;
        last = next;
    }
    return 1;
}
