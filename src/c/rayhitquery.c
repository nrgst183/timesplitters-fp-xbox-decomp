#include "rooms.h"
#include "texture.h"
#include "model.h"
#include "effects.h"
#include "actors.h"
#include "worldcalls.h"


/* separate from rayhit.c: the original calls rayHitGet instead of inlining it */

int rayHitGetTex(void)
{
    RayHit h;
    rayHitGet(&h);
    return h.tex;
}

#define HIT_OBJ ((ObjInst *)h.obj)

/* mean colour of the corners of the face that was hit. A function of its own is a guess: it rests only on a stack place of sub_DCFB0, the fourth word, where
   the original stores colours twice (0xDD02E, 0xDD07B); it reads h.obj again behind the loop (0xDD0F4). Written out, 19 of 128 instructions differ.
   Chosen because they fit: the name and the sums in front of faces; __forceinline because plain __inline keeps the call (119 differ) */
static __forceinline unsigned int faceLight(RayHit *h, RoomMesh *mesh, ModelSurface *surface, int *colours)
{
    unsigned int blue = 0, green = 0, red = 0, alpha = 0, average;
    PartFaces *faces = mesh->faces;
    Face *face = &faces->faces[h->unk10];
    signed char *corners = &faces->corners[face->corners];
    int i;

    colours += surface[h->unk0C].first;
    for (i = 0; i < face->numCorners; i++) {
        unsigned int colour = colours[corners[i]];
        blue += colour & 0xFF;
        green += (colour >> 8) & 0xFF;
        red += (colour >> 16) & 0xFF;
        alpha += colour >> 24;
    }
    average = alpha / face->numCorners;
    average = average << 8 | red / face->numCorners;
    average = average << 8 | green / face->numCorners;
    average = average << 8 | blue / face->numCorners;
    return average;
}

/* the light on the surface that was hit, from the colours of its corners; grey where there are none */
int sub_DCFB0(void)
{
    RayHit h;

    rayHitGet(&h);
    if (h.obj && h.part != -1) {
        RoomMesh *mesh = (RoomMesh *)HIT_OBJ->model + (h.part - HIT_OBJ->model->numParts);
        ModelSurface *surface = mesh->unk60[h.unk08];
        if (surface) {
            int *part = mesh->unk00[h.unk08];

            if (!HIT_OBJ->model->unk08 || (g_rooms[HIT_OBJ->prop->roomNum].flags & 0x80)) {
                int *colours = (int *)part[4];
                if (colours) {
                    return sub_1164C0(faceLight(&h, mesh, surface, colours), HIT_OBJ->prop->roomNum);
                }
            }
            return 0x5F5F5F5F;
        }
    }
    return 0;
}

int rayHitGetTexUsage(void)
{
    int usage = 0;
    RayHit h;
    rayHitGet(&h);
    if (h.tex >= 0 && h.tex < g_texTable->count)
        usage = g_texTable->usage[h.tex];
    return usage;
}

int sub_DD170(void)
{
    RayHit h;
    rayHitGet(&h);
    if (h.material >= 0 && !(h.materialFlags & 0x1000000))
        return 1;
    return 0;
}
