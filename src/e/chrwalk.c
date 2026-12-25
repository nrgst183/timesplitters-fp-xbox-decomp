/* Characters on the path nodes: the next node of a walk, the node a character stands at, and what a new one does when it is hit. */
#include <float.h>
#include <math.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "rooms.h"
#include "hits.h"
#include "net.h"
#include "maths.h"
#include "effects.h"
#include "editor.h"
#include "sound.h"
#include "weapons.h"
#include "scenes.h"
#include "vec.h"
#include "paths.h"
#include "chrcalls.h"
#include "propcalls.h"
#include "rules.h"
#include "worldcalls.h"

typedef struct Damage Damage;

void  sub_BC180(Damage *hit);
void  sub_BC1B0(Damage *hit);
void  sub_BC2E0(Damage *hit);
void  sub_BC310(Damage *hit);
void  sub_BC360(Damage *hit);
void  sub_BC4A0(Damage *hit);
void  sub_2084C0(Damage *hit);
void  sub_228E90(Damage *hit);
void  sub_D9230(int player, Vec3 *move, float *heading);
void  sub_27EE70(Prop *prop);
extern int dword_7B6658, dword_7B65E0[];
extern int dword_74C3A0, dword_74C3A4;          /* updates since a character was last looked after, and which one is next */

#define CHR_FLAGS(chr) (byte_7DE455 == 10 ? (chr)->flags10 : (chr)->flags18)
#define DIST_SQ(a, b) (((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y) + ((a).z - (b).z) * ((a).z - (b).z))

static __inline int isPickupNode(int number)
{
    return number >= 8000 && number < 8350;
}

static __inline int isOtherNode(int number)      /* those of g_pathTempNodes */
{
    return number >= 8350 && number < 8370;
}

/* index of the node that comes next on the way to walk->target; -1 there, -2 no way */
int sub_1596F0(Prop *prop, int *start, int unused)
{
    NodeWalk *walk = (NodeWalk *)start;
    Chr *chr = 0;
    PathLink *link;
    int target, next, i;
    if (prop)
        chr = prop->chr;
    target = walk->target;
    if (isPickupNode(walk->target) || isOtherNode(walk->target)) {
        if (pathGetNode(walk->target))
            target = sub_9CC40(pathGetNode(walk->target)->index);
        else {
            PathNode *node;
            target = walk->target;
            if (isPickupNode(target))
                node = &g_pathPickupNodes[target - 8000];
            else
                node = &g_pathTempNodes[target - 8350];
            if (node)
                target = sub_9CC40(node->index);
            else
                target = walk->node;
            if (target < 0)
                chr->unk684 = g_players[0].prop->chr->node;
            else
                chr->unk684 = target;
            chr->unk9AC = 0;
            chr->unk9A8 = 0;
        }
    }
    if (walk->node == target || target < 0) {
        walk->unk330 = 0;
        walk->unk334 = 0;
        return -1;
    }
    if (walk->node == -1) {
        walk->unk330 = 0;
        walk->unk334 = 0;
        return -2;
    }
    if (!walk->unk330 && !walk->unk334) {
        if (g_pathNodes[walk->node].index != g_pathNodes[target].index) {
            walk->unk334 = sub_9B540(walk->node, target, walk->areas, 300);
            if (!walk->unk334)
                return -2;
        } else
            walk->unk330 = sub_9BAE0(walk->node, target, walk->links, 100);
    }
    if (!walk->unk330) {
        int area = g_pathNodes[walk->node].index;
        walk->unk334--;
        walk->links[0] = walk->areas[walk->unk334];
        link = &g_pathLinks[walk->links[0]];
        next = g_pathNodes[link->nodeA].index == area ? link->nodeA : link->nodeB;
        if (walk->node == next)
            walk->unk330 = 1;
        else
            walk->unk330 = sub_9BAE0(walk->node, next, &walk->links[1], 99) + 1;
    }
    link = &g_pathLinks[walk->links[walk->unk330 - 1]];
    next = link->nodeA == walk->node ? link->nodeB : link->nodeA;
    for (i = 0; i < dword_7B6658; i++) {
        if (next == dword_7B65E0[i]) {
            if (chr)
                chr->flags28 |= 0x200;
            return -2;
        }
    }
    return next;
}

/* give a character that has lost its node the nearest one it can get to */
void sub_159AE0(int n)
{
    int nodes[20];
    Vec3 from, to, dir;
    Chr *chr = &g_chrs[n];
    Prop *prop = chr->prop;
    float nearest, distance;
    int i, best, count;
    if (!chr->unk67C)
        return;
    if (chr->flags10 & 0x1000000)
        return;
    if (CHR_FLAGS(chr) & 0x201)
        return;
    from.x = prop->pos.x;
    from.y = prop->pos.y;
    from.z = prop->pos.z;
    to.x = chr->unk67C->pos.x;
    to.y = chr->unk67C->pos.y;
    to.z = chr->unk67C->pos.z;
    if (to.y - from.y > 0.25f) {
        from.y += 0.25f;
        dir.x = chr->unk67C->pos.x - prop->pos.x;
        dir.y = chr->unk67C->pos.y - prop->pos.y;
        dir.z = chr->unk67C->pos.z - prop->pos.z;
        if (!sub_88C60(prop->roomNum, &from, &dir, 0, 0, 0, 0, 0x2000078, 0, 0))
            return;
    } else {
        sub_C5B50(chr->index, &from, &to, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0x200008);
        if (DIST_SQ(to, chr->unk67C->pos) < 0.45f * 0.45f)
            return;
    }
    best = -1;
    nearest = FLT_MAX;
    count = sub_9BEF0(&prop->pos, 4.0f, 20, nodes);
    if (!count)
        count = sub_9BEF0(&prop->pos, 8.0f, 20, nodes);
    from.x = prop->pos.x;
    from.y = prop->pos.y + 0.25f;
    from.z = prop->pos.z;
    for (i = 0; i < count; i++) {
        dir.x = g_pathNodes[nodes[i]].pos.x - prop->pos.x;
        dir.y = g_pathNodes[nodes[i]].pos.y - prop->pos.y;
        dir.z = g_pathNodes[nodes[i]].pos.z - prop->pos.z;
        if (!sub_88C60(prop->roomNum, &from, &dir, 0, 0, 0, 0, 0x2000078, 0, 0)) {
            distance = DIST_SQ(prop->pos, g_pathNodes[nodes[i]].pos);
            if (distance < nearest) {
                nearest = distance;
                best = i;
            }
        }
    }
    if (best != -1) {
        chr->node = nodes[best];
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
    }
}

/* choose what happens when the character is hit, by its flags and its kind */
void sub_15A2E0(Prop *prop)
{
    Chr *chr = prop->chr;
    if ((chr->flags10 & 0x100000000) && chr->unk044 == 1)
        sub_9E720(prop, sub_BC470);
    if (chr->flags10 & 0x2000)
        sub_9E720(prop, sub_BC520);
    if (chr->def->flags58 & 0x2000000)
        sub_9E720(prop, sub_BC4A0);
    if (chr->def->flags58 & 0x8000)
        sub_9E720(prop, sub_BC470);
    if (chr->def->flags58 & 0x20000)
        sub_9E720(prop, sub_BC180);
    if (chr->def->flags58 & 0x10000)
        sub_9E720(prop, sub_BC140);
    if (sub_D6DD0(chr->type48))
        sub_9E720(prop, sub_BC1B0);
    if (chr->unk044 == 1)
        sub_9E720(prop, sub_BC210);
    switch (chr->type48) {
    case 12:
    case 72:
    case 90:
    case 116:
        if (chr->def->type == 'PARF')
            sub_9E720(prop, sub_BC3C0);
        else if (chr->def->type == 'PARP')
            sub_9E720(prop, sub_BC3C0);
        else if (chr->def->type == '4WAY')
            sub_9E720(prop, sub_BC360);
        break;
    }
    if (chr->def->flags58 & 0x40000) {
        sub_9E720(prop, sub_BC2E0);
        prop->flags09C &= ~2;
    }
    if (sub_D6DC0(chr->type48))
        sub_9E720(prop, sub_BC310);
    if (chr->prop->modelNum == 1475 && (g_gameFlags & 0x40))
        sub_9E720(prop, sub_228E90);
    if ((chr->flags10 & 0x2000) && chr->def->team == 'ACHN' && dword_79094C == 6)
        sub_9E720(prop, sub_2084C0);
}

/* the height of the eyes above the feet */
#define EYES(prop) (((prop)->flags & 0x100) ? 1.8f : (prop)->obj->mtx[13] + 0.65f)

/* the room at the end of a way that starts in `room` */
static __forceinline int roomAlong(int room, Vec3 *from, Vec3 *way)
{
    int last = 0, next = 0;
    while (room != last) {
        next = sub_88430(from, way, room, last, 0, from, way);
        last = room;
        room = next;
    }
    return next;
}

/* find the room of a character and put it on the ground; when it is nowhere, it goes back to its node */
void sub_15AB80(Prop *prop, int fresh)
{
    Chr *chr = prop->chr;
    PathNode *node;
    Vec3 from, way, at;
    int room;
    if ((chr->flags2C & 0x10000) && chr->node != -1) {
        node = pathGetNode(chr->node);
        if (node->flags & 0x800)
            node = sub_9CCA0(node->index);
        prop->roomNum = node->room;
        chr->shotPos.x = prop->pos.x;
        chr->shotPos.y = prop->pos.y + EYES(prop);
        chr->shotPos.z = prop->pos.z;
        from.x = node->pos.x;
        from.y = node->pos.y + EYES(prop);
        from.z = node->pos.z;
        way.x = chr->shotPos.x - from.x;
        way.y = chr->shotPos.y - from.y;
        way.z = chr->shotPos.z - from.z;
        prop->roomNum = roomAlong(prop->roomNum, &from, &way);
        if (!prop->roomNum)
            prop->roomNum = node->room;
        return;
    }
    if (fresh) {
        chr->shotPos.x = prop->pos.x;
        chr->shotPos.y = prop->pos.y + EYES(prop);
        chr->shotPos.z = prop->pos.z;
        room = sub_C3C50(&chr->shotPos, 0.1f, 0.1f);
    } else {
        from.x = chr->shotPos.x;
        from.y = chr->shotPos.y;
        from.z = chr->shotPos.z;
        way.x = prop->pos.x - from.x;
        way.y = prop->pos.y + EYES(prop) - from.y;
        way.z = prop->pos.z - from.z;
        chr->shotPos.x = way.x + from.x;
        chr->shotPos.y = way.y + from.y;
        chr->shotPos.z = way.z + from.z;
        room = roomAlong(prop->roomNum, &from, &way);
    }
    prop->roomNum = room;
    if (room || !(prop->room & 0xFFFF))
        return;
    node = pathGetNode(chr->node);
    if (node->flags & 0x800)
        node = sub_9CCA0(node->index);
    {
        int type = chr->type48;
        at.x = prop->pos.x;
        at.y = prop->pos.y + 1.2f;
        at.z = prop->pos.z;
        prop->pos.y = at.y = sub_C3E60(&at, dword_53A3C8[type].unk1C, dword_53A3C8[type].unk24, 0, 0, 0);
    }
    prop->roomNum = sub_C3C50(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24);
    if (!prop->roomNum) {
        prop->pos.x = node->pos.x;
        prop->pos.y = node->pos.y;
        prop->pos.z = node->pos.z;
        prop->roomNum = node->room;
    }
    chr->shotPos.x = prop->pos.x;
    chr->shotPos.y = prop->pos.y;
    chr->shotPos.z = prop->pos.z;
}

/* where its eyes are; in story mode Chr.neckHeight follows the height slowly */
void sub_15AF30(Prop *prop)
{
    Chr *chr = prop->chr;
    if (chr->type48 == 69) {
        chr->neckPos.x = prop->pos.x;
        chr->neckPos.y = prop->pos.y + 1.3f;
        chr->neckPos.z = prop->pos.z;
    } else if (chr->type48 == 77) {
        chr->neckPos.x = prop->pos.x;
        chr->neckPos.y = prop->pos.y + 1.5f;
        chr->neckPos.z = prop->pos.z;
    } else if (sub_D6EA0(chr->type48)) {
        sub_37A6F0(prop, &chr->neckPos);
    } else if (sub_D6EC0(chr->unk04A)) {
        chr->neckPos.x = prop->pos.x;
        chr->neckPos.y = prop->pos.y + 1.5f;
        chr->neckPos.z = prop->pos.z;
    } else if (!(prop->flags & 0x100) && (prop->room & 0xFFFF)) {
        float world[16], m[16];
        int part = (prop->flags & 0x200000) ? prop->obj->bones->neck : 0;
        sub_A14B0((Mtx *)world, prop, 1, 0);
        matMul(m, &prop->obj->mtx[part * 16], world);
        chr->neckPos.x = m[12];
        chr->neckPos.y = m[13];
        chr->neckPos.z = m[14];
        if (!sub_D6C90(chr->unk04A))
            chr->neckPos.y -= 0.15f;
    } else {
        chr->neckPos.x = prop->pos.x;
        chr->neckPos.y = prop->pos.y + EYES(prop);
        chr->neckPos.z = prop->pos.z;
    }
    if (byte_7DE455 == 10) {
        if (absf(chr->neckPos.y - chr->neckHeight) <= 0.01f)
            chr->neckHeight = chr->neckPos.y;
        else if (chr->neckPos.y > chr->neckHeight)
            chr->neckHeight += 0.01f;
        else
            chr->neckHeight -= 0.01f;
    } else
        chr->neckHeight = chr->neckPos.y;
}

/* the nodes of the players, and one character of all in ten updates */
void sub_15D1F0(void)
{
    int links[19];
    int nodes[21];
    int i, count, node;
    for (i = 0; i < g_numPlayers; i++) {
        Chr *chr;
        if (!sub_3568C0(i))
            continue;
        chr = g_players[i].prop->chr;
        if (chr->node > -1) {
            chr->unk67C = pathGetNode(chr->node);
            if (!chr->unk67C)
                chr->node = -1;
            else
                chr->unk9B0 = DIST_SQ(chr->prop->pos, chr->unk67C->pos);
        } else
            chr->unk67C = 0;
        if (chr->node == -1)
            chr->node = sub_9BCF0(&chr->prop->pos, 0.0f);
        if (chr->node == -1)
            return;
        count = sub_9D830(chr->node, &nodes[1], links, 19, 0x80000, 0);
        nodes[0] = chr->node;
        node = sub_9C320(&g_players[i].place, count + 1, nodes);
        if (node != chr->node) {
            if (g_players[i].state != 0x4000) {
                Vec3 to;
                to.x = g_pathNodes[node].pos.x;
                to.y = g_pathNodes[node].pos.y;
                to.z = g_pathNodes[node].pos.z;
                sub_C5B50(chr->index, &g_players[i].place, &to, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 8);
                if (!(DIST_SQ(to, g_pathNodes[node].pos) < 0.45f * 0.45f))
                    continue;
            }
            chr->node = node;
        }
    }
    if (++dword_74C3A0 > 10) {
        sub_159AE0(dword_74C3A4);
        dword_74C3A0 = 0;
        if (++dword_74C3A4 >= g_numPlayers)
            dword_74C3A4 = 0;
    }
}

#define HEIGHT(chr) dword_53A3C8[(chr)->type48].unk1C
#define RADIUS(chr) dword_53A3C8[(chr)->type48].unk24
#define FPS ((float)dword_4E8CEC)

/* it falls into the water or into a hole */
static void sub_15C840(Chr *chr)
{
    Prop *prop;
    if (chr->flags24 & 8)
        return;
    prop = chr->prop;
    sub_644D0(chr, chr->index, 1);
    chr->flags28 |= 0x100;
    if (chr->unkC00->unk08 & 0x800) {
        Vec3 up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_EFBD0(25, 36, &prop->pos, &up, 0, 0, 0, 1);
        chr->flags2C |= 0x40000;
    } else if (chr->unkC00->unk08 & 0x1000) {
        chr->flags2C |= 0x80000;
    } else if (dword_79094C == 100 && sub_32A5B0(g_mapData, MAP_CHUNK_HEADER)->tileSet == 3 && (int)g_roomObjs[prop->roomNum]->nodes == 22) {
        Vec3 up, at;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        at.x = prop->centre.x + prop->pos.x;
        at.y = prop->centre.y + prop->pos.y;
        at.z = prop->centre.z + prop->pos.z;
        sub_EFBD0(11, 0, &prop->pos, &up, 0, prop, 0, 1);
        sub_EFBD0(44, 0, &at, &up, prop, prop, 0, 1);
    }
    sub_D7D10(prop, 0);
    sub_DAAE0(chr);
    sub_17570(chr, 1);
}

/* put it where its animation says */
static int sub_15C9D0(Prop *prop)
{
    int moved = 0;
    if (sub_59F90(prop, 0x2000000000000)) {
        AnimSlot *slot = modelGetAnimSlot(prop);
        Chr *chr = prop->chr;
        prop->pos.x = slot->pos.x;
        prop->pos.y = slot->pos.y;
        prop->pos.z = slot->pos.z;
        if (chr->flags28 & 0x40) {
            sub_15AB80(prop, 1);
            chr->flags28 &= ~0x40;
        } else
            sub_15AB80(prop, 0);
        sub_15AF30(prop);
        moved = 1;
    }
    return moved;
}

/* one step of a fall */
static void sub_15CA50(Prop *prop)
{
    Chr *chr = prop->chr;
    int n = chr - g_chrs;
    float turn[16];
    Vec3 move, to;
    chr->unkB1C -= ((60.0f / FPS) * dword_4E794C) * 0.01f;
    if (chr->unkB1C < -0.2f)
        chr->unkB1C = -0.2f;
    move.x = 0.0f;
    move.y = 0.0f;
    move.z = (chr->flags18 & 0x8000) ? 0.0f : (absf(chr->turnSpeed) + 0.1f) * dword_4E794C * 0.6f / FPS;
    sub_153440(turn, prop->heading * 0.0174532924f);
    matRotateVec(turn, &move);
    to.x = prop->pos.x + move.x;
    if (chr->flags18 & 0x8000)
        to.y = chr->unkB1C * dword_4E794C * 0.75f + prop->pos.y;
    else
        to.y = chr->unkB1C * dword_4E794C + prop->pos.y;
    to.z = move.z + prop->pos.z;
    if (sub_C5B50(n, &prop->pos, &to, HEIGHT(chr), RADIUS(chr), 0, 1, 0) & 1) {
        int type;
        if (chr->unkC00 && (chr->unkC00->unk08 & 0x1804)) {
            sub_15C840(chr);
            return;
        }
        chr->flags24 &= ~0x40;
        if (chr->flags24 & 8) {
            if (dword_4E7944 >= 1)
                sub_217B0(0xD52, &prop->pos);
            sub_D7D10(prop, 0);
            sub_17570(chr, 1);
            chr->flags28 |= 0x100;
            return;
        }
        chr->node = sub_9BCF0(&prop->pos, 0.0f);
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        sub_1596F0(prop, &chr->node, 0);
        sub_159AE0(chr->index);
        sub_15AB80(prop, 1);
        chr->flags28 &= ~0x40;
        type = prop->obj->skeleton->type;
        if (type == 0 || type == 1 || type == 21 || type == 124)
            sub_5F460(prop, 37, 0.15f, 1.0f);
    } else {
        sub_15AB80(prop, 0);
        chr->flags28 &= ~0x40;
    }
    prop->pos.x = to.x;
    prop->pos.y = to.y;
    prop->pos.z = to.z;
}

/* move a character by what its animation has moved, on the ground, falling or from node to node */
void sub_15F0D0(Prop *prop)
{
    Chr *chr = prop->chr;
    int n = chr - g_chrs;
    Prop *above = chr->unkC04;
    int under = (above && ((above->flags018 | above->unk008) & 2)) != 0;
    Vec3 move, to;
    float turn[16];
    if (sub_15C9D0(prop))
        return;
    move.x = prop->obj->slot[0].moved.x;
    move.y = prop->obj->slot[0].moved.y;
    move.z = prop->obj->slot[0].moved.z;
    if (chr->unkC00 && ((chr->unkC00->unk08 & 0x1004) || sub_C45F0(chr)) && chr->floorHeight >= prop->pos.y) {
        sub_15C840(chr);
        return;
    }
    if ((g_gameFlags & 0x40) && dword_79094C == 61 && !(chr->flags24 & 8) && prop->pos.y < -100.0f) {
        sub_BD090(prop);
        return;
    }
    if (chr->flags24 & 0x40)
        sub_15CA50(prop);
    else if (move.x != 0.0f || move.y != 0.0f || move.z != 0.0f || under) {
        if (!(chr->flags2C & 0x10000)) {
            __int64 flags;
            int hit;
            if (chr->flags28 & 0x40)
                sub_15AB80(prop, 1);
            sub_153440(turn, prop->heading * 0.0174532924f);
            matRotateVec(turn, &move);
            to.x = prop->pos.x + move.x;
            to.z = prop->pos.z + move.z;
            flags = g_animFlags[g_animIndex[prop->obj->slot[0].anim]];
            if ((flags & 0x20) && !(flags & 0x800000)) {
                if (prop->pos.y - 1.0f < chr->floorHeight)
                    prop->pos.y = chr->floorHeight - 0.59f;
                to.y = prop->pos.y + move.y;
                if (chr->floorHeight > to.y)
                    to.y = chr->floorHeight;
                if (to.y - chr->floorHeight > 1.0f)
                    to.y = chr->floorHeight;
            } else
                to.y = chr->floorHeight;
            if (chr->unkC00 && (chr->unkC00->unk08 & 2)) {
                Wall *wall = chr->unkC00;
                Vec3 a, b;
                float x, y, z;
                float length;
                b.y = wall->points[1].pos.y - wall->points[2].pos.y;
                a.y = wall->points[1].pos.y - wall->points[0].pos.y;
                b.z = wall->points[1].pos.z - wall->points[2].pos.z;
                a.z = wall->points[1].pos.z - wall->points[0].pos.z;
                b.x = wall->points[1].pos.x - wall->points[2].pos.x;
                a.x = wall->points[1].pos.x - wall->points[0].pos.x;
                x = a.z * b.y - b.z * a.y;
                y = a.x * b.z - b.x * a.z;
                z = b.x * a.y - a.x * b.y;
                length = (float)sqrt(x * x + y * y + z * z);
                if (length > y) {        /* not level */
                    to.x = (1.0f / length) * x * dword_4E794C * 6.25f / FPS + prop->pos.x;
                    to.y = prop->pos.y - 0.5f;
                    to.z = (1.0f / length) * z * dword_4E794C * 6.25f / FPS + prop->pos.z;
                }
            }
            sub_D9230(n, &to, &prop->heading);
            if (chr->flags28 & 0x40)
                to.x += 0.001f;
            chr->unkB70 = chr->floorHeight;
            if (!(chr->flags2C & 0x20) && !sub_59F90(prop, 0x800000)) {
                if (chr->flags24 & 8)
                    hit = sub_C5B50(n, &prop->pos, &to, HEIGHT(chr), RADIUS(chr), 0, 1, 8);
                else
                    hit = sub_C5B50(n, &prop->pos, &to, HEIGHT(chr), RADIUS(chr), 0, 1, 0);
                if (hit & 0x10)
                    prop->roomNum = 213;
                else if (prop->roomNum == 213)
                    prop->roomNum = sub_C3C50(&prop->pos, HEIGHT(chr), RADIUS(chr));
            } else if (!(chr->flags2C & 0x20) && !sub_59F90(prop, 0x40)) {
                hit = 1;
                to.y = prop->pos.y;
            } else {
                sub_DAC00(prop);
                hit = chr->floorHeight >= prop->pos.y ? 1 : 0;
                to.y = chr->floorHeight;
            }
            if (hit & 0xE)
                chr->flags2C |= 0x40;
            if (!(hit & 1) && !(chr->flags28 & 0x40) && chr->unkB70 - chr->floorHeight > 0.85f && !(chr->flags28 & 0x100)) {
                prop->pos.x = to.x;
                prop->pos.y -= 0.01f;
                prop->pos.z = to.z;
                chr->flags24 |= 0x40;
                if (sub_12E10(prop->obj->skeleton->type) && !sub_59E00(prop, 0x20))
                    sub_5BC20(prop, 51, 0.15f, 1.0f, chr->size);
                chr->unkB1C = 0.0f;
                if (!(chr->flags24 & 8) && !chr->unkC00) {
                    sub_644D0(chr, chr->index, 1);
                    sub_DAAE0(chr);
                    chr->flags2C |= 0x100000;
                }
                return;
            }
            prop->pos.x = to.x;
            if (!(chr->flags24 & 0x80))
                prop->pos.y = to.y;
            prop->pos.z = to.z;
            chr->flags28 &= ~0x40;
            sub_15AB80(prop, 0);
        } else {
            chr->flags28 |= 0x40;
            if (sub_174E0(chr, 0x20)) {
                chr->floorHeight = prop->pos.y;
                sub_15AB80(prop, 1);
            } else {
                int flags = g_pathNodes[chr->node].flags;
                PathNode *node = &g_pathNodes[chr->node];
                Vec3 way, at;
                float square, part;
                if ((flags & 0x1000000) && chr->nextNode && (g_pathNodes[chr->nextNode].flags & 0x1000000) && !(flags & 0x800000)) {
                    PathLink *link = sub_9D740(node, &g_pathNodes[chr->nextNode]);
                    if (link && (link->flags & 4))
                        goto placed;
                } else if (chr->node < 0)
                    goto placed;
                way.x = chr->unk030.x - prop->pos.x;
                way.y = chr->unk030.y - prop->pos.y;
                way.z = chr->unk030.z - prop->pos.z;
                square = (way.x * way.x) + (way.y * way.y) + (way.z * way.z);
                part = 0.0f;
                if (square > 0.0f) {
                    part = (float)sqrt(move.x * move.x + move.y * move.y + move.z * move.z) * (1.0f / (float)sqrt(square));
                    if (part < 0.001f)
                        part = 0.0f;
                }
                at.x = part * way.x + prop->pos.x;
                at.y = part * way.y + prop->pos.y;
                at.z = part * way.z + prop->pos.z;
                sub_D9230(n, &at, &prop->heading);
                prop->pos.x = at.x;
                prop->pos.y = at.y;
                prop->pos.z = at.z;
                chr->unkB70 = at.y;
                chr->floorHeight = at.y;
                sub_15AB80(prop, 0);
            }
        }
    }
placed:
    sub_15AF30(prop);
    sub_27EE70(prop);
}
