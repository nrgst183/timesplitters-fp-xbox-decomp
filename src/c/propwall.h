#ifndef PROPWALL_H
#define PROPWALL_H
#include "rooms.h"

/* parts of a model; Wall and Piece are in rooms.h */
#define MODEL(obj) ((RoomModel *)(obj)->model)
#define PART(obj, i) modelGetPart(MODEL(obj), i)

__inline RoomMesh *modelGetPart(RoomModel *model, int i) { return &((RoomMesh *)model)[i - model->numParts]; }
#endif
