/* Sets of up to eight props with bodies and joints that stand for one thing (0x351210-0x352120). "Ragdoll" is a guess. */
#include "actors.h"
#include "game.h"
#include "pool.h"
#include "weapons.h"
#include "physics.h"
#include "maths.h"
#include "system.h"
#include "net.h"
#include "chrcalls.h"
#include "propcalls.h"

typedef struct RagdollPart {            /* 28 bytes, a body */
    int   node;                         /* 0x00 special part of the model that it follows */
    int   model;                        /* 0x04 */
    int   unk08;
    Vec3  pos;                          /* 0x0C from the node */
    float unk18;                        /* 0x18 how much of the turn of the prop goes into its speed (guess) */
} RagdollPart;
ASSERT_SIZE(RagdollPart, 28);

typedef struct RagdollJoint {           /* 76 bytes */
    int   node;                         /* 0x00 */
    Vec3  pos;                          /* 0x04 from the node */
    int   axis;                         /* 0x10 row of the matrix of the node */
    int   partA, partB;                 /* 0x14 partB < 0: none */
    float unk1C, unk20;                 /* 0x1C for sub_16B870 */
    float rotation[4];                  /* 0x24 */
    float limit[2][3];                  /* 0x34 for sub_16B590 */
} RagdollJoint;
ASSERT_SIZE(RagdollJoint, 76);

typedef struct RagdollDef {             /* 1244 bytes, 7 of them */
    int   numParts;                     /* 0x00 */
    int   unk04;
    int   joint;                        /* 0x08 joint that gives the position, < 0: the first body */
    RagdollPart *parts;                 /* 0x0C */
    RagdollJoint *joints;               /* 0x10 one less than parts */
    int  *partOfNode;                   /* 0x14 -1 = none */
    int  *parent;                       /* 0x18 of each node, -1 = none */
    Mtx   offset[19];                   /* 0x1C of each node from its part */
} RagdollDef;
ASSERT_SIZE(RagdollDef, 1244);

extern RagdollDef unk_53FA58[7];
/* what they lead to */
extern RagdollPart unk_53EBE0[8], unk_53ECC0[6], unk_53ED68[5], unk_53EDF8[4], unk_53EE68[3], unk_53EEC0[3], unk_53EF18[5];
extern RagdollJoint unk_53EFA8[7], unk_53F1C0[5], unk_53F340[4], unk_53F470[3], unk_53F558[2], unk_53F5F0[2], unk_53F688[4];
extern Pool unk_76ADD0;
extern Ragdoll unk_76AAB8[11];
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern int dword_76A9A0;                /* how many of dword_76AAAC are free */
extern int dword_76AAA8;
extern int dword_76AAAC[3];
typedef struct { Ragdoll *ragdoll; int part; Vec3 pos, force; } RagdollPush;    /* 32 bytes; part < 0: all */
extern RagdollPush unk_76A9A8[8];       /* dword_76AAA8 is the first one in use */


void  sub_16B5D0(int joint, int side, float *out);
int   sub_16B170(int joint);
void  sub_16B550(int joint, float *q);
void  sub_16B590(int joint, int side, float *v);
void  sub_16B800(int joint, float a, float b);
void  sub_570E0(ObjInst *obj, int i, Vec3 *out);
void  sub_B2E50(Prop *prop, Ragdoll *r, int);


typedef struct { int unk00; struct { int unk00[5]; float unk14[1]; } *unk04; } KeyFrames;

/* load the models */
/* works out, for each kind, where the nodes of its model lie from its parts, and the turns and places of the joints, from the first
   frame of an animation. The second half of the page is given back, not its start, as in the original */
void sub_350EC0(void)
{
    Mtx *inverse = sub_3D6E0(1);        /* of the parts */
    Mtx *node = inverse + 8;
    int last = -1;
    int k, i;

    for (k = 0; k < 7; k++) {
        RagdollDef *def = &unk_53FA58[k];
        AnimHeader *anim = g_animHeaders[g_animIndex[def->unk04]];

        if (def->unk04 != last) {
            last = def->unk04;
            for (i = 0; i < anim->numParts; i++) {
                int parent = def->parent[i];
                AnimFrame frame;
                Quat q;

                sub_59320(anim, i, 0, &frame, 1.0f);
                q.x = frame.rot.x;
                q.y = frame.rot.y;
                q.z = frame.rot.z;
                q.w = frame.rot.w;
                sub_153240(&node[i]);
                quatToMatrix((float *)&node[i], &q.x);
                node[i].m[3][0] = frame.pos.x;
                node[i].m[3][1] = frame.pos.y;
                node[i].m[3][2] = frame.pos.z;
                if (parent != -1)
                    matMul(&node[i], &node[i], &node[parent]);
            }
        }
        for (i = 0; i < def->numParts; i++) {
            RagdollPart *part = &def->parts[i];
            Mtx *m = &node[part->node];
            Vec3 pos;

            pos.x = part->pos.x;
            pos.y = part->pos.y;
            pos.z = part->pos.z;
            matRotateVec(m, &pos);
            m->m[3][0] += pos.x;
            m->m[3][1] += pos.y;
            m->m[3][2] += pos.z;
            matInvertAffine((float *)&inverse[i], (float *)m);
        }
        for (i = 0; i < anim->numParts; i++)
            if (def->partOfNode[i] != -1)
                matMul(&def->offset[i], &node[i], &inverse[def->partOfNode[i]]);
        for (i = 0; i < def->numParts - 1; i++) {
            RagdollJoint *joint = &def->joints[i];
            Mtx *a = &node[def->parts[joint->partA].node];
            Mtx *b = &node[def->parts[joint->partB].node];
            float qa[4], qb[4], back[4];

            quatFromMatrix(qa, a);
            quatFromMatrix(qb, b);
            quatConjugate(back, qa);
            quatMul(joint->rotation, back, qb);
            joint->limit[0][0] = a->m[joint->axis][0];
            joint->limit[0][1] = a->m[joint->axis][1];
            joint->limit[0][2] = a->m[joint->axis][2];
            matInvRotateVec((float *)a, joint->limit[0]);
            joint->limit[1][0] = a->m[joint->axis][0];
            joint->limit[1][1] = a->m[joint->axis][1];
            joint->limit[1][2] = a->m[joint->axis][2];
            matInvRotateVec((float *)b, joint->limit[1]);
        }
    }
    sub_3D6B0(node);
}

void sub_351210(void)
{
    int i, j;

    if (g_gameFlags & 0x20000000)
        return;
    for (i = 0; i < 7; i++)
        for (j = 0; j < unk_53FA58[i].numParts; j++)
            sub_A5E40(unk_53FA58[i].parts[j].model);
}

/* pass a hit on a character to the part that was hit */
void sub_351260(Damage *hit)
{
    Prop *target = hit->target;
    int index = sub_D6A80();
    int node = (*(int **)((char *)target->obj->bones + 0x5C))[index];
    Ragdoll *r = target->chr->ragdoll;
    int part = unk_53FA58[r->type].partOfNode[node];


    if (part != -1) {
        int body = r->parts[part]->body;
        if (body) {
            hit->target = sub_1656B0(body);
            sub_1711D0(hit, 0);
            hit->target = target;
        }
    }
}

/* the pose of the model from the matrices of the nodes */
static void sub_3512C0(Ragdoll *r, AnimHeader *pose, Mtx *nodes)
{
    RagdollDef *def = &unk_53FA58[r->type];
    int n = g_animHeaders[g_animIndex[def->unk04]]->numParts;
    int i;

    for (i = 0; i < n; i++) {
        Quat *out = (Quat *)(*(char **)(FIELD(char *, pose, 0x28) + i * 32 + 20) + 12);
        int parent = def->parent[i];
        Mtx *m = &nodes[i];
        Mtx tmp;
        if (parent != -1) {
            matInvertAffine(tmp.m[0], nodes[parent].m[0]);
            matMul(&tmp, m, &tmp);
            m = &tmp;
        }
        if (def->partOfNode[i] != -1) {
            Quat q;
            quatFromMatrix(&q.x, m);
            out->x = q.x;
            out->y = q.y;
            out->z = q.z;
            out->w = q.w;
        }
    }
}

/* the pose of the model from the bodies */
void sub_3513C0(Prop *prop, Ragdoll *r)
{
    RagdollDef *def = &unk_53FA58[r->type];
    Mtx *m = sub_3D6E0(1);
    Mtx *parts = m + 2;
    Mtx *inv = m + 1;
    Mtx *nodes = m + 2 + def->numParts;
    int n = g_animHeaders[g_animIndex[def->unk04]]->numParts;
    int i;

    sub_A14B0(m, prop, 1, 0);
    matInvertAffine(inv, m);
    for (i = 0; i < def->numParts; i++) {
        if (r->parts[i]->body) {
            sub_1531D0(&parts[i], bodyGet(r->parts[i]->body));
            parts[i].m[3][0] = sub_1679D0(r->parts[i]->body)[0];
            parts[i].m[3][1] = sub_1679D0(r->parts[i]->body)[1];
            parts[i].m[3][2] = sub_1679D0(r->parts[i]->body)[2];
            matMul(&parts[i], &parts[i], inv);
        } else
            sub_1531D0(&parts[i], inv);
    }
    for (i = 0; i < n; i++) {
        Mtx *p = &nodes[i];
        if (def->partOfNode[i] == -1)
            sub_153240(p);
        else
            matMul(p, &def->offset[i], &parts[def->partOfNode[i]]);
    }

    sub_3512C0(r, g_animHeaders[g_animIndex[r->unk00]], nodes);
    sub_3D6B0(nodes);                       /* not the start of the block: so in the original */
}

void sub_351570(Ragdoll *r, int owner) { r->unk00 = owner; }

int sub_351580(void)
{
    if (dword_76A9A0)
        return dword_76AAAC[--dword_76A9A0];
    return -1;
}

void sub_3515A0(int a)
{
    if (dword_76A9A0 < 3 && a >= 229 && a < 232)
        dword_76AAAC[dword_76A9A0++] = a;
}

/* the prop with this id; clears the id when it is gone */
static __inline Prop *propFromId(unsigned int *id)
{
    Prop *prop;

    if (*id == 0)
        return 0;
    prop = &g_props[*id >> 22];
    if (prop->id != *id) {
        *id = 0;
        return 0;
    }
    return prop;
}

/* the pushes that were put off */
void sub_3515D0(void)
{
    while (dword_76AAA8 < 8) {
        RagdollPush *p = &unk_76A9A8[dword_76AAA8++];
        Ragdoll *r = p->ragdoll;
        int i;

        if (propFromId(&r->propId)) {
            RagdollDef *def = &unk_53FA58[r->type];
            if (p->part < 0 || p->part >= def->numParts) {
                for (i = 0; i < def->numParts; i++)
                    if (r->parts[i]->body)
                        sub_16C630(r->parts[i]->body, &p->force.x);
            } else if (r->parts[p->part]->body)
                sub_171100(r->parts[p->part]->body, &p->pos, &p->force);
        }
    }
}

void sub_3516A0(Ragdoll *r)
{
    RagdollDef *def = &unk_53FA58[r->type];
    int i;

    for (i = 0; i < def->numParts; i++)
        if (r->parts[i]->body)
            sub_167880(r->parts[i]->body);
}

void sub_3516F0(Ragdoll *r)
{
    RagdollDef *def = &unk_53FA58[r->type];
    int i;

    for (i = 0; i < def->numParts; i++)
        if (r->parts[i]->body)
            sub_1677E0(r->parts[i]->body);
}

int sub_351740(Ragdoll *r)
{
    int body = r->parts[0]->body;

    if (body)
        return sub_1679A0(body);
    return 1;
}

/* does it lie still? */
int sub_351760(Ragdoll *r)
{
    RagdollDef *def = &unk_53FA58[r->type];
    Vec3 v, w;
    int i;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    w.x = 0.0f;
    w.y = 0.0f;
    w.z = 0.0f;
    for (i = 0; i < def->numParts; i++) {
        int body = r->parts[i]->body;
        float *p;
        if (bodyGetFlags(body) & 0x4000)
            return 0;
        if (body && !sub_1679A0(body)) {
            v.x += sub_1679F0(r->parts[i]->body)[0];
            v.y += sub_1679F0(r->parts[i]->body)[1];
            v.z += sub_1679F0(r->parts[i]->body)[2];
            p = sub_167A10(r->parts[i]->body);
            w.x += p[0];
            p = sub_167A10(r->parts[i]->body);
            w.y += p[1];
            p = sub_167A10(r->parts[i]->body);
            w.z += p[2];
        }
    }
    if ((v.x * v.x) + (v.y * v.y) + (v.z * v.z) > 0.1f)
        return 0;
    if ((w.x * w.x) + (w.y * w.y) + (w.z * w.z) > 0.1f)
        return 0;
    return 1;
}

void sub_351950(void)
{
    poolInit(&unk_76ADD0, sizeof(Ragdoll), unk_76AAB8, 11);
    dword_76A9A0 = 3;
    dword_76AAAC[0] = 229;
    dword_76AAAC[1] = 230;
    dword_76AAAC[2] = 231;
    dword_76AAA8 = 8;
}

/* position; returns the first body */
int sub_3519A0(Ragdoll *r, Vec3 *pos)
{
    RagdollDef *def = &unk_53FA58[r->type];

    if (def->joint >= 0) {
        sub_16B5D0(r->joints[def->joint], 0, (float *)pos);
        return r->parts[0]->body;
    } else {
        float *p = sub_1679D0(r->parts[0]->body);
        pos->x = p[0];
        pos->y = p[1];
        pos->z = p[2];
        return r->parts[0]->body;
    }
}

int sub_351A10(Prop *prop, Ragdoll *r, int part, int node)
{
    Mtx m, world;

    if (prop->flags & 0x200000) {
        Prop *p = r->parts[part];
        sub_A14B0(&world, prop, 1, 0);
        matMul(&m, &prop->obj->mtx[node * 16], &world);
        return sub_16B1C0(p->body, 0, m.m[3]);
    }
    return -1;
}

void sub_351AA0(Ragdoll *r, Vec3 *v)
{
    RagdollDef *def = &unk_53FA58[r->type];
    int i;

    for (i = 0; i < def->numParts; i++)
        if (r->parts[i]->body)
            sub_16C8F0(r->parts[i]->body, v);
}

static __inline void propAddRoom(Prop *prop, int *room)
{
    int i;

    for (i = 0; i < prop->numRooms; i++)
        if (prop->rooms[i] == *room)
            return;
    prop->rooms[prop->numRooms] = *room;
    prop->numRooms++;
}

/* moves the prop to its bodies; the callers pass the seconds of a tick too, which is not used */
void sub_351AF0(Prop *prop, Ragdoll *r, float dt)
{
    if (sub_351760(r)) {
        if (r->parts[0]->body && !sub_1679A0(r->parts[0]->body))
            sub_3516F0(r);
    } else if (prop->flags & 0x200000) {
        RagdollDef *def = &unk_53FA58[r->type];
        Mtx m, world;
        Vec3 pos;
        int i, j;

        sub_A14B0(&world, prop, 1, 0);
        matMul(&m, &prop->obj->mtx[prop->obj->bones->neck * 16], &world);
        if (def->joint >= 0)
            sub_16B5D0(r->joints[def->joint], 1, (float *)&pos);
        else {
            float *p = sub_1679D0(r->parts[0]->body);
            pos.x = p[0];
            pos.y = p[1];
            pos.z = p[2];
        }
        { Vec3 d; d.x = pos.x - m.m[3][0]; d.y = pos.y - m.m[3][1]; d.z = pos.z - m.m[3][2];
        prop->pos.x += d.x;
        prop->pos.y += d.y;
        prop->pos.z += d.z; }

        prop->unk0B4 = r->parts[0]->unk0B4;
        prop->unk0B8 = r->parts[0]->unk0B8;
        prop->unk0BC = r->parts[0]->unk0BC;
        prop->roomNum = r->parts[0]->roomNum;
        prop->numRooms = 0;
        for (i = 0; i < def->numParts && prop->numRooms < 10; i++) {
            Prop *part = r->parts[i];
            for (j = 0; j < part->numRooms && prop->numRooms < 10; j++) {
                propAddRoom(prop, &part->rooms[j]);
            }
        }
    }
    prop->unk00C |= 1;
}

/* the box around a character from its bodies */
void sub_351D40(Prop *prop)
{
    Chr *chr = prop->chr;

    if (prop->kind == 8 && chr->ragdoll && chr->ragdoll->parts[0]->body && !sub_1679A0(chr->ragdoll->parts[0]->body)) {
        Ragdoll *r = chr->ragdoll;
        RagdollDef *def = &unk_53FA58[r->type];
        Vec3 box[2], size;          /* its lowest and highest corner */
        int i;

        box[0].x = 3.4028235e38f;
        box[0].y = 3.4028235e38f;
        box[0].z = 3.4028235e38f;
        box[1].x = -3.4028235e38f;
        box[1].y = -3.4028235e38f;
        box[1].z = -3.4028235e38f;

        for (i = 0; i < def->numParts; i++) {
            Prop *p = r->parts[i];
            Vec3 c, a, b;
            c.x = p->centre.x + p->pos.x;
            c.y = p->centre.y + p->pos.y;
            c.z = p->centre.z + p->pos.z;
            b.x = p->unk1C0.x + c.x;
            a.x = c.x - p->unk1C0.x;
            b.y = p->unk1C0.y + c.y;
            a.y = c.y - p->unk1C0.y;
            b.z = p->unk1C0.z + c.z;
            a.z = c.z - p->unk1C0.z;
            box[0].x = MIN(box[0].x, a.x);
            box[0].y = MIN(box[0].y, a.y);
            box[0].z = MIN(box[0].z, a.z);
            box[1].x = MAX(box[1].x, b.x);
            box[1].y = MAX(box[1].y, b.y);
            box[1].z = MAX(box[1].z, b.z);
        }
        size.x = box[1].x - box[0].x;
        size.y = box[1].y - box[0].y;
        size.z = box[1].z - box[0].z;
        prop->unk1C0.x = size.x * 0.5f;
        prop->unk1C0.y = size.y * 0.5f;
        prop->unk1C0.z = size.z * 0.5f;
        prop->centre.x = prop->unk1C0.x + box[0].x - prop->pos.x;
        prop->centre.y = prop->unk1C0.y + box[0].y - prop->pos.y;
        prop->centre.z = prop->unk1C0.z + box[0].z - prop->pos.z;
    }
}

void sub_351F30(Prop *a, Ragdoll *r)
{
    int body = r->parts[0]->body;

    if (body && !sub_1679A0(body))
        sub_3513C0(a, r);
}

void sub_351F60(Ragdoll **handle)
{
    RagdollDef *def = &unk_53FA58[(*handle)->type];
    Prop *prop;
    int i;

    for (i = 0; i < def->numParts - 1; i++)
        if (sub_16B170((*handle)->joints[i]))
            jointFree((*handle)->joints[i]);
    for (i = 0; i < def->numParts; i++)
        propFree((*handle)->parts[i]);
    prop = propFromId(&(*handle)->propId);
    if (prop) {
        prop->flags &= 0xBFFDFFFF;
        sub_9E720(prop, 0);
        sub_A5CE0(prop, 11, 0);
        sub_A5CE0(prop, 13, 0);
    }
    (*handle)->propId = 0;
    sub_3515A0((*handle)->unk00);
    (*handle)->unk00 = 0;
    poolFree(&unk_76ADD0, *handle);
    *handle = 0;
    if (prop && prop->kind == 8)
        prop->chr->ragdoll = 0;
}

/* 1 while every part has a body and is in a room; otherwise free the whole */
int sub_3520B0(Ragdoll **handle)
{
    if (handle && *handle) {
        Ragdoll *r = *handle;
        RagdollDef *def = &unk_53FA58[r->type];
        int i;
        for (i = 0; i < def->numParts; i++) {
            if (!r->parts[i]->body || r->parts[i]->roomNum <= 0 || r->parts[i]->roomNum > 213) {
                sub_351F60(handle);
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

/* takes hold of a part of a character; *pos is where */
int sub_352120(Prop *prop, int id, int part, int node, Vec3 *pos)
{
    int joint = sub_16B8C0(id);

    if (joint == -1) {
        if (prop && (prop->flags & 0x200000) && (prop->flags & 0x100000)) {
            Chr *chr = prop->chr;
            if (sub_3520B0(&chr->ragdoll)) {
                joint = sub_351A10(prop, chr->ragdoll, part, node);
                if (joint != -1) {
                    sub_16B850(joint, id);
                    sub_16B830(joint, 0.33f);
                    sub_16B7E0(joint, 0.05f);
                }
            }
        }
    }
    if (joint != -1) {
        sub_16B300(joint, 1, &pos->x);
        return 1;
    }
    return 0;
}

/* the character dies: its body takes the ragdoll over (guess) */
static void sub_3521C0(Prop *prop)
{
    Prop *body = sub_B3630(prop);
    Ragdoll **handle = &prop->chr->ragdoll;

    if (sub_3520B0(handle)) {
        sub_B2E50(body, *handle, 0);
        sub_351F60(handle);
    }
}

/* a new ragdoll of a type in the pose that the prop has; 0 when there is no room. The pose of an animation is overwritten with it */
Ragdoll *sub_352200(Prop *prop, int anim, int type)
{
    Mtx *nodes = (Mtx *)prop->obj->mtx;
    int *parts = prop->obj->bones->parts;
    Ragdoll *r = poolAlloc(&unk_76ADD0);
    RagdollDef *def;
    Mtx base;
    int i;

    if (!r)
        return 0;
    r->unk00 = anim;
    def = &unk_53FA58[type];
    r->type = type;
    r->propId = prop->id;
    sub_A14B0(&base, prop, 1, 0);
    if (!(prop->flags & 0x200000)) {
        prop->unk00C |= 1;
        sub_A1DC0(prop);
        nodes = (Mtx *)prop->obj->mtx;
    }
    prop->flags |= 0x40020000;
    if (prop->kind == 8) {
        sub_A5CE0(prop, 13, sub_3521C0);
        sub_A5CE0(prop, 11, sub_351D40);
        sub_9E720(prop, sub_351260);
    }
    for (i = 0; i < def->numParts; i++) {
        RagdollPart *part = &def->parts[i];
        Mtx *node = &nodes[parts[part->node]];
        Prop *piece;
        Vec3 pos, rot, speed;
        Mtx m;

        pos.x = part->pos.x;
        pos.y = part->pos.y;
        pos.z = part->pos.z;
        matMul(&m, node, &base);
        sub_1528A0(m.m[0], &rot.x, &rot.y, &rot.z);
        rot.x *= 57.295776f;
        rot.y *= 57.295776f;
        rot.z *= 57.295776f;
        matTransformPoint(&m, &pos);
        piece = propCreate(part->model, &pos, &rot, 0, 0);
        piece->data = r;
        piece->flags &= ~1;
        piece->health = 0.0f;
        piece->body = sub_16C170(piece, 0);
        sub_172760(piece->body, piece, 17, -1, 4);
        sub_16B790(piece->body, 2, -15);
        sub_167880(piece->body);
        sub_570E0(prop->obj, part->node, &speed);
        speed.x += part->unk18 * prop->unk0B4;
        speed.y += part->unk18 * prop->unk0B8;
        speed.z += prop->unk0BC * part->unk18;
        sub_167CE0(piece->body, &speed);
        r->parts[i] = piece;
    }
    for (i = 0; i < def->numParts - 1; i++) {
        RagdollJoint *joint = &def->joints[i];
        Mtx *node = &nodes[parts[joint->node]];
        Vec3 pos;
        Mtx m;

        pos.x = joint->pos.x;
        pos.y = joint->pos.y;
        pos.z = joint->pos.z;
        matMul(&m, node, &base);
        matTransformPoint(&m, &pos);
        r->joints[i] = sub_16B380(r->parts[joint->partA]->body, joint->partB >= 0 ? r->parts[joint->partB]->body : 0, &pos.x, m.m[joint->axis]);
        sub_16B550(r->joints[i], joint->rotation);
        sub_16B590(r->joints[i], 0, joint->limit[0]);
        sub_16B590(r->joints[i], 1, joint->limit[1]);
        sub_16B870(r->joints[i], joint->unk1C, joint->unk20);
        if (type == 6)
            sub_16B800(r->joints[i], 0.2f, 0.5f);
        else
            sub_16B800(r->joints[i], 0.002f, 0.015f);
    }
    sub_3512C0(r, g_animHeaders[g_animIndex[anim]], nodes);
    return r;
}
