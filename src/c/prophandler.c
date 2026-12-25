#include <string.h>
#include "actors.h"
#include "level.h"
#include "game.h"
#include "model.h"
#include "propcalls.h"
#include "rooms.h"

/* Every prop kind (one bit of Prop.kind) has six event handlers:
   0 tick, 1 free, others unknown. */

__inline int bitIndex(int bit)
{
    int i;
    for (i = 0; i < 32; i++) {
        if (bit == 1)
            return i;
        bit >>= 1;
    }
    return -1;
}

void sub_9E2C0(int i, int (*a)(int)) { dword_715FA8[i] = a; }

void propSetHandler(int kind, int event, void *fn) { g_propHandlers[bitIndex(kind)][event] = fn; }

int propHasHandler(int kind, int event) { return g_propHandlers[bitIndex(kind)][event] != 0; }

int propCallHandler(Prop *p, int event, void *arg)
{
    PropFn fn = g_propHandlers[bitIndex(p->kind)][event];
    if (fn) {
        fn(p, arg);
        return 1;
    }
    return 0;
}

void propInitHandlers(void)
{
    memset(g_propHandlers, 0, sizeof(g_propHandlers));
    dword_715FA8[0] = 0;
    dword_715FA8[1] = 0;
    dword_715FA8[2] = 0;
    dword_7161C0 = 0;
}


char *sub_9E610(int slot) { return dword_791D4C[slot].tex0; }
void sub_9E630(int model, void *a) { dword_791D4C[word_78B860[model]].header = a; }
int  sub_9E730(int model) { return dword_791D4C[word_78B860[model]].kind; }

/* small set of props: those with callback 9, see sub_A5CE0 */
void sub_9E650(Prop *prop)
{
    int i, found = 0;
    for (i = 0; i < dword_7B625C; i++)
        if (dword_716148[i] == prop)
            found = 1;
    if (!found)
        dword_716148[dword_7B625C++] = prop;
}

int sub_9E6F0(Prop *prop)
{
    int i;
    for (i = 0; i < dword_7B625C; i++)
        if (dword_716148[i] == prop)
            return 1;
    return 0;
}

void sub_9E720(Prop *p, void *onHit) { p->onHit = onHit; }

/* show and hide what belongs to the groups in the mask */
void sub_9A310(unsigned int groups)
{
    sub_2378C0(groups);
    sub_6B4E0(groups);
}

int sub_9FB50(Prop *p) { return p->kind == 0x1000 && ((int *)p->data)[1] == 8; }

int sub_9FB70(Prop *p) { return p->kind == 0x100000 && p->unk208->kind == 8; }

static __inline float ABSF(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* the floor below a prop: its height, and flag 8 when it is a mirror. A function of its own is a guess: it rests only on stack places of
   sub_A17C0 (0xA19DA, 0xA19E0, 0xA19F4 to 0xA1A02: the copy of z shares the word of ground). With the block in place 6 instructions differ, with its
   locals at the top 15. The name is chosen; __forceinline because plain __inline keeps the call (94 differ) */
static __forceinline void propFindFloor(Prop *top)
{
    Vec3 at;
    Wall *ground;

    at.x = top->centre.x + top->pos.x;
    at.y = top->centre.y + top->pos.y;
    at.z = top->centre.z + top->pos.z;
    top->unk2B8[0] = sub_C3E60(&at, 0.1f, 0.1f, &ground, 0, 1);
    if (ground && (ground->unk08 & 0x80))
        top->unk2B4 |= 8;
}

/* finds the mirrors of a prop, up to three: the floor when it is one (flag 1 of the room), and pieces of the walls (flag 2). A prop that is carried
   takes over those of its carrier. */
void sub_A17C0(Prop *prop)
{
    Prop *top = prop->parent ? prop->parent->prop : prop;

    if (top->unk2B4 & 0x80000000) {
        int floor = 0, walls = 0, count = 0;

        top->unk2B4 &= 0x7FFFFF00;
        if (!(top->def->flags & 0x10000)) {
            if (g_rooms[top->roomNum].flags & 1)
                floor = 1;
            if (g_rooms[top->roomNum].flags & 2)
                walls = 1;
            if (floor) {
                if (top->kind == 8) {
                    if (top->chr->unkC00 && (top->chr->unkC00->unk08 & 0x80)) {
                        top->unk2B4 |= 8;
                        top->unk2B8[0] = top->chr->floorHeight;
                        count = 1;
                    }
                } else {
                    propFindFloor(top);
                    count = 1;
                }
                if ((top->unk2B4 & 0xC) == 8 && (top->kind == 8 || sub_9FB50(top) || sub_9FB70(top))) {
                    if (top->kind == 8 && !(top->chr->flags24 & 8)) {
                        top->unk2B8[3] = 0.0f;
                    } else {
                        top->unk2B8[3] += dword_4E794C * 0.002f;
                        if (top->unk2B8[3] > 0.1f)
                            top->unk2B8[3] = 0.1f;
                    }
                    top->unk2B8[0] -= top->unk2B8[3];
                }
            }
            if (walls) {
                int i;

                for (i = 0; i < g_roomObjs[top->roomNum]->unk1E4; i++) {
                    Piece *piece = g_roomObjs[top->roomNum]->unk1F4[i];

                    if (piece->unk04 & 0x40) {
                        float z = piece->b.z - piece->a.z;
                        float x = piece->b.x - piece->a.x;

                        if (ABSF(z) > ABSF(x)) {
                            if (top->pos.z >= piece->minZ && piece->maxZ >= top->pos.z) {
                                top->unk2B4 |= 1 << (count * 2 + 2);
                                top->unk2B8[count] = piece->a.x;
                                count++;
                                if (count >= 3)
                                    break;
                            }
                        } else {
                            if (top->pos.x >= piece->minX && piece->maxX >= top->pos.x) {
                                top->unk2B4 |= 3 << (count * 2 + 2);
                                top->unk2B8[count] = piece->a.z;
                                count++;
                                if (count >= 3)
                                    break;
                            }
                        }
                    }
                }
            }
        }
    }
    if (prop != top)
        memcpy(&prop->unk2B4, &top->unk2B4, 36);
}

void sub_AEAE0(void), sub_AE930(void);

void sub_9E5C0(void)
{
    if (!dword_6B7AA8) {
        g_props = 0;
        dword_732A04 = 0;
        dword_732D3C = 0;
        dword_72F5EC = 0;
        dword_732D40 = 0;
    }
    sub_AEAE0();
    if (dword_715FA8[2])
        dword_715FA8[2](0);
    sub_AE930();
}
