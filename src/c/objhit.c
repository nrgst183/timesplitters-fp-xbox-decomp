#include "actors.h"
#include "rooms.h"
#include "model.h"
#include "maths.h"
#include "../b/boxray.h"
#include "boxes.h"
#include "capsule.h"
#include "physics.h"
#include "game.h"
#include "../d/glass.h"
#include "propcalls.h"
#include "contact.h"

/* a line against the parts of an object */

/* a node of the tree of the faces of a part, 12 bytes: two more nodes, or a run of faces */
typedef struct FaceNode {
    unsigned char box[6];       /* 0x00 least and greatest corner in 255ths of the box around it, models with flag 0x80 */
    unsigned short isLeaf;      /* 0x06 */
    unsigned short first;       /* 0x08 first face, or first node */
    unsigned short count;       /* 0x0A how many faces, or second node */
} FaceNode;
ASSERT_SIZE(FaceNode, 12);

static RayHit dword_70AA58;                     /* the face that sub_913F0 has found */
extern RayHit unk_70AAAC;

void sub_91390(void) { unk_70AAAC = dword_70AA58; }
void rayHitSet(RayHit *h) { unk_70AAAC = *h; }
void rayHitGet(RayHit *h) { *h = unk_70AAAC; }

/* the box of a node inside that of the one above it */
#define NODE_BOX(out, node, in) { \
    float x = (in[1].x - in[0].x) * (1.0f / 255.0f); \
    float y = (in[1].y - in[0].y) * (1.0f / 255.0f); \
    float z = (in[1].z - in[0].z) * (1.0f / 255.0f); \
    out[0].x = node->box[0] * x + in[0].x; \
    out[0].y = node->box[1] * y + in[0].y; \
    out[0].z = node->box[2] * z + in[0].z; \
    out[1].x = node->box[3] * x + in[0].x; \
    out[1].y = node->box[4] * y + in[0].y; \
    out[1].z = node->box[5] * z + in[0].z; \
}

/* the faces of list 0 count only from the front, those of list 2 only for most props */
static __forceinline int oneSided(Face *face, Prop *p)
{
    unsigned char list = face->unk04 >> 6;
    if (list == 0 || (list == 2 && p->kind != 0x10000))
        return 1;
    return 0;
}

/* the nearest face of a part that a line meets, from this node of its tree on */
int sub_913F0(ObjInst *obj, int part, PartFaces *faces, FaceNode *node, Vec3 *box, BoxRay *ray, Vec3 *pos, Vec3 *normal, int flags)
{
    int result = 0;
    if (node->isLeaf) {
        ObjModel *model = obj->model;
        RoomMesh *mesh = (RoomMesh *)model + (part - model->numParts);
        Prop *p = obj->prop;
        int i;
        for (i = 0; i < node->count; i++) {
            Face *face = &faces->faces[node->first + i];
            int list = face->unk04 >> 6;
            short *strip = (short *)((char *)mesh->unk60[list] + face->strip * 10);
            Material *mat = 0;
            Vec3 at, side;
            void *vertices;
            if ((flags & 8) && (face->unk04 & 0xC0) == 0x40)
                continue;
            if ((flags & 0x10) && (face->unk04 & 0xC0) == 0x80)
                continue;
            if (strip[0] >= 0) {
                mat = &model->materials[strip[0]];
                if (mat->flags & 2) {
                    if (!(mat->flags & 1))
                        continue;
                } else {
                    if (mat->flags & 0x80000)
                        continue;
                    if ((face->unk04 & 0xC0) == 0x40)
                        continue;
                }
            }
            {
                int *lists = mesh->unk00[list];
                if (model->flags & 0x10)
                    vertices = (char *)lists[1] + (unsigned short)strip[3] * 8;
                else
                    vertices = (char *)lists[1] + (unsigned short)strip[3] * 16;
            }
            if (sub_47D50(ray, vertices, faces, &model->origin, model->flags & 0x10, face, oneSided(face, p), &at, &side)) {
                result = 1;
                if (mat) {
                    if (mat->slot[0].tex >= 0)
                        dword_70AA58.tex = model->partTex[mat->slot[0].tex].a;
                    else
                        dword_70AA58.tex = -1;
                    dword_70AA58.material = mat->unk18;
                    dword_70AA58.materialFlags = mat->flags;
                } else {
                    dword_70AA58.tex = -1;
                    dword_70AA58.material = 0;
                    dword_70AA58.materialFlags = 0;
                }
                dword_70AA58.obj = (int *)obj;
                dword_70AA58.part = part;
                dword_70AA58.unk08 = face->unk04 >> 6;
                dword_70AA58.unk0C = face->strip;
                dword_70AA58.unk10 = node->first + i;
                pos->x = at.x;
                pos->y = at.y;
                pos->z = at.z;
                normal->x = side.x;
                normal->y = side.y;
                normal->z = side.z;
                result = 1;
            }
        }
    } else if (obj->model->flags & 0x80) {
        Vec3 inner[2];
        FaceNode *next = &((FaceNode *)faces->tree)[node->first];
        NODE_BOX(inner, next, box)
        if (sub_47BD0(ray, inner))
            result = sub_913F0(obj, part, faces, next, inner, ray, pos, normal, flags);
        next = &((FaceNode *)faces->tree)[node->count];
        NODE_BOX(inner, next, box)
        if (sub_47BD0(ray, inner))
            result |= sub_913F0(obj, part, faces, next, inner, ray, pos, normal, flags);
    } else {
        result = sub_913F0(obj, part, faces, &((FaceNode *)faces->tree)[node->first], box, ray, pos, normal, flags);
        result |= sub_913F0(obj, part, faces, &((FaceNode *)faces->tree)[node->count], box, ray, pos, normal, flags);
    }
    return result;
}

/* a place and a direction as a matrix sees them */
static void sub_91960(Vec3 *fromOut, Vec3 *dirOut, float *m, Vec3 *from, Vec3 *dir)
{
    float turned[16];
    fromOut->x = from->x - m[12];
    fromOut->y = from->y - m[13];
    fromOut->z = from->z - m[14];
    dirOut->x = dir->x;
    dirOut->y = dir->y;
    dirOut->z = dir->z;
    sub_1530E0(turned, m);
    matRotateVec(turned, fromOut);
    matRotateVec(turned, dirOut);
}

/* where a line first meets an object; without endless it ends at dir */
int sub_919D0(ObjInst *obj, Vec3 *from, Vec3 *dir, int endless, Vec3 *pos, Vec3 *normal, int flags)
{
    ObjModel *model = obj->model;
    RoomMesh *parts = (RoomMesh *)model - model->numParts;
    Vec3 hit = { 0.0f, 0.0f, 0.0f };
    Vec3 side = { 0.0f, 1.0f, 0.0f };
    Prop *p = obj->prop;
    BoxRay ray;
    Vec3 box[2];
    Mtx world;
    Vec3 at, way;
    float limit;
    int own, i;
    if (model->numMatrices > 0 && (p->flags & 0x100))
        return 0;
    limit = ray.limit = endless ? 3.4028235e38f : 1.0f;
    box[0].x = p->centre.x + p->pos.x - p->unk1C0.x;
    box[1].x = p->centre.x + p->unk1C0.x + p->pos.x;
    box[0].y = p->pos.y + p->centre.y - p->unk1C0.y;
    box[1].y = p->unk1C0.y + p->pos.y + p->centre.y;
    box[0].z = p->pos.z + p->centre.z - p->unk1C0.z;
    box[1].z = p->pos.z + p->centre.z + p->unk1C0.z;
    sub_47B30(&ray, from, dir, ray.limit);
    if (!sub_47BD0(&ray, box))
        return 0;
    if ((flags & 0x80) && p->kind != 2)
        return 1;
    if (model->numMatrices > 0 && (p->flags & 8) && (p->flags & 0x200000))
        own = 1;
    else
        own = 0;
    if (p->unk032) {
        sub_A14B0(&world, p, 1, 0);
        at.x = from->x;
        at.y = from->y;
        at.z = from->z;
        way.x = dir->x;
        way.y = dir->y;
        way.z = dir->z;
        sub_91960(&at, &way, (float *)&world, &at, &way);
        if (!own)
            sub_47B30(&ray, &at, &way, ray.limit);
    } else if (own) {
        at.x = from->x;
        at.y = from->y;
        at.z = from->z;
        way.x = dir->x;
        way.y = dir->y;
        way.z = dir->z;
    }
    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = &parts[i];
        if ((!part->parts || (obj->shownParts & part->parts)) && part->faces && part->faces->tree) {
            if (own) {
                Vec3 partAt, partWay;
                sub_91960(&partAt, &partWay, obj->mtx + part->matrix * 16, &at, &way);
                sub_47B30(&ray, &partAt, &partWay, ray.limit);
            }
            if (sub_47BD0(&ray, part->faces->box) && sub_913F0(obj, i, part->faces, part->faces->tree, part->faces->box, &ray, &hit, &side, flags) && own) {
                matTransformPoint(obj->mtx + part->matrix * 16, &hit);
                matRotateVec(obj->mtx + part->matrix * 16, &side);
            }
        }
    }
    if (limit > ray.limit) {
        if (pos) {
            if (p->unk032)
                matTransformPoint(&world, &hit);
            pos->x = hit.x;
            pos->y = hit.y;
            pos->z = hit.z;
        }
        if (normal) {
            if (p->unk032)
                matRotateVec(&world, &side);
            if (dir->z * side.z + dir->y * side.y + dir->x * side.x <= 0.0f) {
                normal->x = side.x;
                normal->y = side.y;
                normal->z = side.z;
            } else {
                normal->x = -side.x;
                normal->y = -side.y;
                normal->z = -side.z;
            }
        }
        return 1;
    }
    return 0;
}

/* balls, boxes and capsules against the parts of an object: every contact goes into a query */

int   sub_4B310(MovingBall *ball, void *vertices, PartFaces *faces, float *origin, int packed, Face *all, Face *face, int twoSided, Vec3 *pos, Vec3 *normal, float *depth, float *time, int onlyInside);
void  paneBroken(Prop *prop, Pane *pane, Vec3 *pos, Vec3 *normal, Vec3 *dir, float force, Prop *who);

/* sub_4C560, never changed */
extern int (*off_4D1858)(TurnedBox *box, Vec4 *points, float *depths, Vec3 *normal, int twoSided, int max, int stride, void *vertices, PartFaces *faces, float *origin, int packed, Face *face);

/* do the parts of this object move by themselves? Then each has a matrix of its own */
#define OWN_MATRICES(model, p) ((model)->numMatrices > 0 && ((p)->flags & 8) && ((p)->flags & 0x200000))

/* the first vertex of a strip */
static __inline void *stripVertices(int *lists, short *strip, int packed)
{
    if (packed)
        return (char *)lists[1] + (unsigned short)strip[3] * 8;
    return (char *)lists[1] + (unsigned short)strip[3] * 16;
}

/* the contacts of a moving ball with the faces of a part, from this node of its tree on; returns the numbers of points, joined with "or" */
int sub_91EC0(ObjInst *obj, int part, PartFaces *faces, FaceNode *node, Vec3 *box, MovingBall *ball, int shape, Prop *other, ContactQuery *query, Mtx *world, int without)
{
    int result = 0;
    if (node->isLeaf) {
        ObjModel *model = obj->model;
        RoomMesh *mesh = (RoomMesh *)model + (part - model->numParts);
        Prop *p = obj->prop;
        int i;
        for (i = 0; i < node->count; i++) {
            Face *face = &faces->faces[node->first + i];
            short *strip = (short *)((char *)mesh->unk60[face->unk04 >> 6] + face->strip * 10);
            int twoSided = (face->unk04 & 0xC0) == 0;
            Vec3 pos, normal;
            float depth, time;
            void *vertices;
            int n;
            if (strip[0] >= 0) {
                Material *mat = &model->materials[strip[0]];
                if (mat->flags & 2) {
                    if (!(mat->flags & 1))
                        continue;
                } else {
                    if (mat->flags & without)
                        continue;
                    if ((face->unk04 & 0xC0) == 0x40)
                        continue;
                }
            }
            vertices = stripVertices(mesh->unk00[face->unk04 >> 6], strip, model->flags & 0x10);
            n = sub_4B310(ball, vertices, faces, &model->origin.x, model->flags & 0x10, faces->faces, face, twoSided, &pos, &normal, &depth, &time, (unsigned char)query->unk05);
            if (n && time < 1.0f) {
                Contact *c;
                if (OWN_MATRICES(model, p)) {
                    matTransformPoint(obj->mtx + mesh->matrix * 16, &pos);
                    matRotateVec(obj->mtx + mesh->matrix * 16, &normal);
                }
                if (p->unk032) {
                    matTransformPoint(world, &pos);
                    matRotateVec(world, &normal);
                }
                c = contactAlloc();
                if (!c)
                    return result;
                sub_1665F0(c, &pos, &normal, time, depth, shape, p, other, strip[0]);
                contactInsertSorted(&query->first, c);
                result |= n;
            }
        }
    } else if (obj->model->flags & 0x80) {
        Vec3 inner[2];
        FaceNode *next = &((FaceNode *)faces->tree)[node->first];
        NODE_BOX(inner, next, box)
        if (sub_4A210(ball, inner))
            result = sub_91EC0(obj, part, faces, next, inner, ball, shape, other, query, world, without);
        next = &((FaceNode *)faces->tree)[node->count];
        NODE_BOX(inner, next, box)
        if (sub_4A210(ball, inner))
            result |= sub_91EC0(obj, part, faces, next, inner, ball, shape, other, query, world, without);
    }
    return result;
}

/* the contacts of a moving ball with an object go into the query, with glass also those with its panes, which break unless the query forbids it */
int sub_92360(ObjInst *obj, Vec3 *from, Vec3 *way, float radius, int shape, Prop *other, ContactQuery *query, int glass, int without)
{
    ObjModel *model = obj->model;
    RoomMesh *parts = (RoomMesh *)model - model->numParts;
    Prop *p = obj->prop;
    int result = 0;
    MovingBall ball;
    Vec3 box[2];
    Mtx world;
    Vec3 at, dir;
    int own, i;
    box[0].x = p->centre.x + p->pos.x - p->unk1C0.x;
    box[1].x = p->centre.x + p->pos.x + p->unk1C0.x;
    box[0].y = p->pos.y + p->centre.y - p->unk1C0.y;
    box[1].y = p->pos.y + p->centre.y + p->unk1C0.y;
    box[0].z = p->pos.z + p->centre.z - p->unk1C0.z;
    box[1].z = p->pos.z + p->centre.z + p->unk1C0.z;
    sub_4A800(&ball, from, way, radius);
    if (!sub_4A210(&ball, box))
        return 0;
    if (OWN_MATRICES(model, p))
        own = 1;
    else
        own = 0;
    if (p->unk032) {
        Mtx turned;
        Vec3 offset;
        sub_A14B0(&world, p, 1, 0);
        offset.x = from->x - world.m[3][0];
        offset.y = from->y - world.m[3][1];
        offset.z = from->z - world.m[3][2];
        dir.x = way->x;
        dir.y = way->y;
        dir.z = way->z;
        at.x = offset.x;
        at.y = offset.y;
        at.z = offset.z;
        sub_1530E0(&turned, &world);
        matRotateVec(&turned, &at);
        matRotateVec(&turned, &dir);
        if (!own)
            sub_4A800(&ball, &at, &dir, radius);
    } else if (own) {
        at.x = from->x;
        at.y = from->y;
        at.z = from->z;
        dir.x = way->x;
        dir.y = way->y;
        dir.z = way->z;
    }
    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = &parts[i];
        if ((!part->parts || (obj->shownParts & part->parts)) && part->faces && part->faces->tree) {
            if (own) {
                float *m = obj->mtx + part->matrix * 16;
                Vec3 partAt, partDir;
                Mtx turned;
                partAt.x = at.x - m[12];
                partAt.y = at.y - m[13];
                partAt.z = at.z - m[14];
                partDir.x = dir.x;
                partDir.y = dir.y;
                partDir.z = dir.z;
                sub_1530E0(&turned, m);
                matRotateVec(&turned, &partAt);
                matRotateVec(&turned, &partDir);
                sub_4A800(&ball, &partAt, &partDir, radius);
            }
            if (sub_4A210(&ball, part->faces->box)) {
                if (part->numShapes) {
                    Mtx unturned;
                    Vec3 point, normal;
                    float depth;
                    int k, n = 0;
                    sub_153240(&unturned);
                    for (k = 0; k < part->numShapes; k++) {
                        Shape *s = &part->shapes[k];
                        if (s->type == 0)
                            n = sub_4A670(&s->pos, s->size.x, from, radius, &point, &normal, &depth);
                        else if (s->type == 1)
                            n = sub_4FE00(from, radius, &s->pos, &s->size, (float *)&unturned, &point, &normal, &depth);
                        else if (s->type == 2)
                            n = sub_52550(from, radius, &s->pos, &s->size, (float *)&unturned, &point, &normal, &depth);
                        if (n) {
                            Contact *c = contactAlloc();
                            if (c) {
                                sub_1665F0(c, &point, &normal, 0.0f, depth, shape, p, other, -1);
                                contactPush(&query->first, c);
                                result |= n;
                            }
                        }
                    }
                } else {
                    result |= sub_91EC0(obj, i, part->faces, part->faces->tree, part->faces->box, &ball, shape, other, query, &world, without);
                }
            }
        }
    }
    if (glass) {
        PropHits hits;
        hits.count = 0;
        hits.stop = 0;
        sub_128760(p, other, from, way, radius, &hits, &query->first);
        if (!query->unk04) {
            for (i = 0; i < hits.count; i++) {
                PropHit *hit = &hits.hit[i];
                if (hit->pane->time >= 0.0f && !(hit->pane->flags & 0x40C)) {
                    sub_129F50(hit->prop, hit->pane, &hit->pos, &hit->normal, &hit->dir, 1.0f);
                    paneBroken(hit->prop, hit->pane, &hit->pos, &hit->normal, &hit->dir, 1.0f, dword_7B0C7C->prop);
                }
            }
        }
    }
    return result;
}

/* the contacts of a turned box with the faces of a part, from this node of its tree on; returns the numbers of points, joined with "or" */
int sub_92A10(ObjInst *obj, int part, PartFaces *faces, FaceNode *node, Vec3 *box, TurnedBox *turnedBox, int shape, Prop *other, ContactQuery *query, Mtx *world, int without)
{
    int result = 0;
    if (node->isLeaf) {
        ObjModel *model = obj->model;
        RoomMesh *mesh = (RoomMesh *)model + (part - model->numParts);
        Prop *p = obj->prop;
        int i;
        for (i = 0; i < node->count; i++) {
            Face *face = &faces->faces[node->first + i];
            short *strip = (short *)((char *)mesh->unk60[face->unk04 >> 6] + face->strip * 10);
            void *vertices = stripVertices(mesh->unk00[face->unk04 >> 6], strip, model->flags & 0x10);
            int twoSided, n, k;
            Vec3 normal;
            float depths[8];
            Vec4 points[8];
            twoSided = face->unk04 >> 6 == 0;
            if (strip[0] >= 0) {
                Material *mat = &model->materials[strip[0]];
                if (mat->flags & 2) {
                    if (!(mat->flags & 1))
                        continue;
                } else {
                    if (mat->flags & without)
                        continue;
                    if (face->unk04 >> 6 == 1)
                        continue;
                }
            }
            n = off_4D1858(turnedBox, points, depths, &normal, twoSided, 8, 4, vertices, faces, &model->origin.x, model->flags & 0x10, face);
            if (n) {
                if (OWN_MATRICES(model, p)) {
                    for (k = 0; k < n; k++)
                        matTransformPoint(obj->mtx + mesh->matrix * 16, (Vec3 *)&points[k]);
                    matRotateVec(obj->mtx + mesh->matrix * 16, &normal);
                }
                if (p->unk032) {
                    for (k = 0; k < n; k++)
                        matTransformPoint(world, (Vec3 *)&points[k]);
                    matRotateVec(world, &normal);
                }
                for (k = 0; k < n; k++) {
                    Contact *c = contactAlloc();
                    if (!c)
                        return result;
                    sub_1665F0(c, (Vec3 *)&points[k], &normal, 0.0f, depths[k], shape, p, other, strip[0]);
                    contactPush(&query->first, c);
                    result |= n;
                }
            }
        }
    } else if (obj->model->flags & 0x80) {
        Vec3 inner[2];
        FaceNode *next = &((FaceNode *)faces->tree)[node->first];
        NODE_BOX(inner, next, box)
        if (sub_4C3E0(turnedBox, inner))
            result = sub_92A10(obj, part, faces, next, inner, turnedBox, shape, other, query, world, without);
        next = &((FaceNode *)faces->tree)[node->count];
        NODE_BOX(inner, next, box)
        if (sub_4C3E0(turnedBox, inner))
            result |= sub_92A10(obj, part, faces, next, inner, turnedBox, shape, other, query, world, without);
    }
    return result;
}

/* the same for a turned box */
int sub_92F30(ObjInst *obj, Vec3 *pos, Vec3 *half, float *matrix, int shape, Prop *other, ContactQuery *query, int glass, int without)
{
    ObjModel *model = obj->model;
    RoomMesh *parts = (RoomMesh *)model - model->numParts;
    Prop *p = obj->prop;
    int result = 0;
    TurnedBox turnedBox;
    Vec3 box[2];
    Mtx world, turnedMatrix;
    Vec3 at;
    int own, i;
    box[0].x = p->centre.x + p->pos.x - p->unk1C0.x;
    box[1].x = p->centre.x + p->pos.x + p->unk1C0.x;
    box[0].y = p->pos.y + p->centre.y - p->unk1C0.y;
    box[1].y = p->pos.y + p->centre.y + p->unk1C0.y;
    box[0].z = p->pos.z + p->centre.z - p->unk1C0.z;
    box[1].z = p->pos.z + p->centre.z + p->unk1C0.z;
    sub_4BBD0(&turnedBox, pos, half, matrix);
    if (!sub_4C3E0(&turnedBox, box))
        return 0;
    if (OWN_MATRICES(model, p))
        own = 1;
    else
        own = 0;
    if (p->unk032) {
        Mtx turned;
        sub_A14B0(&world, p, 1, 0);
        at.x = pos->x - world.m[3][0];
        at.y = pos->y - world.m[3][1];
        at.z = pos->z - world.m[3][2];
        sub_1530E0(&turned, &world);
        matRotateVec(&turned, &at);
        matMul(&turnedMatrix, matrix, &turned);
        if (!own)
            sub_4BBD0(&turnedBox, &at, half, (float *)&turnedMatrix);
    } else if (own) {
        at.x = pos->x;
        at.y = pos->y;
        at.z = pos->z;
        sub_1531D0(&turnedMatrix, matrix);
    }
    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = &parts[i];
        if ((!part->parts || (obj->shownParts & part->parts)) && part->faces && part->faces->tree) {
            if (own) {
                Vec3 partAt;
                Mtx turned, partMatrix;
                partAt.x = at.x - (obj->mtx + part->matrix * 16)[12];
                partAt.y = at.y - (obj->mtx + part->matrix * 16)[13];
                partAt.z = at.z - (obj->mtx + part->matrix * 16)[14];
                sub_1530E0(&turned, obj->mtx + part->matrix * 16);
                matRotateVec(&turned, &partAt);
                matMul(&partMatrix, &turnedMatrix, &turned);
                sub_4BBD0(&turnedBox, &partAt, half, (float *)&partMatrix);
            }
            if (sub_4C3E0(&turnedBox, part->faces->box)) {
                if (part->numShapes) {
                    Mtx unturned;
                    Vec3 points[8], normal;
                    float depths[8];
                    int j, k, n = 0;
                    sub_153240(&unturned);
                    for (k = 0; k < part->numShapes; k++) {
                        Shape *s = &part->shapes[k];
                        Vec3 centre;
                        centre.x = s->pos.x + part->centre.x;
                        centre.y = s->pos.y + part->centre.y;
                        centre.z = s->pos.z + part->centre.z;
                        if (p->unk032) {
                            matTransformPoint(&world, &centre);
                        } else {
                            centre.x = p->pos.x + centre.x;
                            centre.y = p->pos.y + centre.y;
                            centre.z = p->pos.z + centre.z;
                        }
                        if (s->type == 0) {
                            n = sub_4FE00(&centre, s->size.x, pos, half, matrix, points, &normal, depths);
                            normal.x = 0.0f - normal.x;
                            normal.y = 0.0f - normal.y;
                            normal.z = 0.0f - normal.z;
                        } else if (s->type == 1) {
                            n = sub_50630(&centre, &s->size, (float *)&unturned, pos, half, matrix, points, &normal, depths, 8, 3);
                        } else if (s->type == 2) {
                            n = sub_52DE0(pos, half, matrix, &centre, &s->size, (float *)&unturned, points, &normal, depths, 4, 3);
                            normal.x = 0.0f - normal.x;
                            normal.y = 0.0f - normal.y;
                            normal.z = 0.0f - normal.z;
                        }
                        for (j = 0; j < n; j++) {
                            Contact *c = contactAlloc();
                            if (c) {
                                sub_1665F0(c, &points[j], &normal, 0.0f, depths[j], shape, p, other, -1);
                                contactPush(&query->first, c);
                                result |= n;
                            }
                        }
                    }
                } else {
                    result |= sub_92A10(obj, i, part->faces, part->faces->tree, part->faces->box, &turnedBox, shape, other, query, &world, without);
                }
            }
        }
    }
    if (glass) {
        PropHits hits;
        sub_4BBD0(&turnedBox, pos, half, matrix);
        hits.count = 0;
        hits.stop = 0;
        sub_128910(p, other, &turnedBox, &hits, &query->first);
        if (!query->unk04) {
            for (i = 0; i < hits.count; i++) {
                PropHit *hit = &hits.hit[i];
                if (hit->pane->time >= 0.0f && !(hit->pane->flags & 0x40C)) {
                    sub_129F50(hit->prop, hit->pane, &hit->pos, &hit->normal, &hit->dir, 1.0f);
                    paneBroken(hit->prop, hit->pane, &hit->pos, &hit->normal, &hit->dir, 1.0f, dword_7B0C7C->prop);
                }
            }
        }
    }
    return result;
}

/* the contacts of a capsule with the faces of a part, from this node of its tree on; returns the numbers of points, joined with "or" */
int sub_93690(ObjInst *obj, int part, PartFaces *faces, FaceNode *node, Vec3 *box, Capsule *capsule, int shape, Prop *other, ContactQuery *query, Mtx *world, int without)
{
    int result = 0;
    if (node->isLeaf) {
        ObjModel *model = obj->model;
        RoomMesh *mesh = (RoomMesh *)model + (part - model->numParts);
        Prop *p = obj->prop;
        int i;
        for (i = 0; i < node->count; i++) {
            Face *face = &faces->faces[node->first + i];
            short *strip = (short *)((char *)mesh->unk60[face->unk04 >> 6] + face->strip * 10);
            void *vertices = stripVertices(mesh->unk00[face->unk04 >> 6], strip, model->flags & 0x10);
            int twoSided, n, k;
            Vec3 normal;
            float depths[8];
            Vec4 points[8];
            twoSided = face->unk04 >> 6 == 0;
            if (strip[0] >= 0) {
                Material *mat = &model->materials[strip[0]];
                if (mat->flags & 2) {
                    if (!(mat->flags & 1))
                        continue;
                } else {
                    if (mat->flags & without)
                        continue;
                    if (face->unk04 >> 6 == 1)
                        continue;
                }
            }
            n = sub_54730(capsule, points, depths, &normal, twoSided, 8, 4, vertices, faces, &model->origin.x, model->flags & 0x10, face);
            if (n) {
                if (OWN_MATRICES(model, p)) {
                    for (k = 0; k < n; k++)
                        matTransformPoint(obj->mtx + mesh->matrix * 16, (Vec3 *)&points[k]);
                    matRotateVec(obj->mtx + mesh->matrix * 16, &normal);
                }
                if (p->unk032) {
                    for (k = 0; k < n; k++)
                        matTransformPoint(world, (Vec3 *)&points[k]);
                    matRotateVec(world, &normal);
                }
                for (k = 0; k < n; k++) {
                    Contact *c = contactAlloc();
                    if (!c)
                        return result;
                    sub_1665F0(c, (Vec3 *)&points[k], &normal, 0.0f, depths[k], shape, p, other, strip[0]);
                    contactPush(&query->first, c);
                    result |= n;
                }
            }
        }
    } else if (obj->model->flags & 0x80) {
        Vec3 inner[2];
        FaceNode *next = &((FaceNode *)faces->tree)[node->first];
        NODE_BOX(inner, next, box)
        if (sub_524F0(capsule, inner))
            result = sub_93690(obj, part, faces, next, inner, capsule, shape, other, query, world, without);
        next = &((FaceNode *)faces->tree)[node->count];
        NODE_BOX(inner, next, box)
        if (sub_524F0(capsule, inner))
            result |= sub_93690(obj, part, faces, next, inner, capsule, shape, other, query, world, without);
    }
    return result;
}

/* the same for a capsule */
int sub_93BB0(ObjInst *obj, Vec3 *pos, Vec3 *half, float *matrix, int shape, Prop *other, ContactQuery *query, int glass, int without)
{
    ObjModel *model = obj->model;
    RoomMesh *parts = (RoomMesh *)model - model->numParts;
    Prop *p = obj->prop;
    int result = 0;
    Capsule capsule;
    Vec3 box[2];
    Mtx world, turnedMatrix;
    Vec3 at;
    int own, i;
    box[0].x = p->centre.x + p->pos.x - p->unk1C0.x;
    box[1].x = p->centre.x + p->pos.x + p->unk1C0.x;
    box[0].y = p->pos.y + p->centre.y - p->unk1C0.y;
    box[1].y = p->pos.y + p->centre.y + p->unk1C0.y;
    box[0].z = p->pos.z + p->centre.z - p->unk1C0.z;
    box[1].z = p->pos.z + p->centre.z + p->unk1C0.z;
    sub_54500(&capsule, pos, half, matrix);
    if (!sub_524F0(&capsule, box))
        return 0;
    if (OWN_MATRICES(model, p))
        own = 1;
    else
        own = 0;
    if (p->unk032) {
        Mtx turned;
        sub_A14B0(&world, p, 1, 0);
        at.x = pos->x - world.m[3][0];
        at.y = pos->y - world.m[3][1];
        at.z = pos->z - world.m[3][2];
        sub_1530E0(&turned, &world);
        matRotateVec(&turned, &at);
        matMul(&turnedMatrix, matrix, &turned);
        if (!own)
            sub_54500(&capsule, &at, half, (float *)&turnedMatrix);
    } else if (own) {
        at.x = pos->x;
        at.y = pos->y;
        at.z = pos->z;
        sub_1531D0(&turnedMatrix, matrix);
    }
    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = &parts[i];
        if ((!part->parts || (obj->shownParts & part->parts)) && part->faces && part->faces->tree) {
            if (own) {
                Vec3 partAt;
                Mtx turned, partMatrix;
                partAt.x = at.x - (obj->mtx + part->matrix * 16)[12];
                partAt.y = at.y - (obj->mtx + part->matrix * 16)[13];
                partAt.z = at.z - (obj->mtx + part->matrix * 16)[14];
                sub_1530E0(&turned, obj->mtx + part->matrix * 16);
                matRotateVec(&turned, &partAt);
                matMul(&partMatrix, &turnedMatrix, &turned);
                sub_54500(&capsule, &partAt, half, (float *)&partMatrix);
            }
            if (sub_524F0(&capsule, part->faces->box)) {
                if (part->numShapes) {
                    Mtx unturned;
                    Vec3 points[4], normal;
                    float depths[4];
                    int j, k, n = 0;
                    sub_153240(&unturned);
                    for (k = 0; k < part->numShapes; k++) {
                        Shape *s = &part->shapes[k];
                        if (s->type == 0)
                            n = sub_52550(&s->pos, s->size.x, pos, half, matrix, points, &normal, depths);
                        else if (s->type == 1)
                            n = sub_52DE0(&s->pos, &s->size, (float *)&unturned, pos, half, matrix, points, &normal, depths, 4, 3);
                        else if (s->type == 2)
                            n = sub_52740(&s->pos, &s->size, (float *)&unturned, pos, half, matrix, points, &normal, depths);
                        for (j = 0; j < n; j++) {
                            Contact *c = contactAlloc();
                            if (c) {
                                sub_1665F0(c, &points[j], &normal, 0.0f, depths[j], shape, p, other, -1);
                                contactPush(&query->first, c);
                                result |= n;
                            }
                        }
                    }
                } else {
                    result |= sub_93690(obj, i, part->faces, part->faces->tree, part->faces->box, &capsule, shape, other, query, &world, without);
                }
            }
        }
    }
    if (glass) {
        PropHits hits;
        sub_54500(&capsule, pos, half, matrix);
        hits.count = 0;
        hits.stop = 0;
        sub_128AC0(p, other, &capsule, &hits, &query->first);
        if (!query->unk04) {
            for (i = 0; i < hits.count; i++) {
                PropHit *hit = &hits.hit[i];
                if (hit->pane->time >= 0.0f && !(hit->pane->flags & 0x40C)) {
                    sub_129F50(hit->prop, hit->pane, &hit->pos, &hit->normal, &hit->dir, 1.0f);
                    paneBroken(hit->prop, hit->pane, &hit->pos, &hit->normal, &hit->dir, 1.0f, dword_7B0C7C->prop);
                }
            }
        }
    }
    return result;
}
