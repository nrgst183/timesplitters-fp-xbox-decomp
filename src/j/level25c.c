/* 0x25C5C0 - 0x25FAF0 */
#include <string.h>
#include "j.h"
#include "level.h"
#include "sound.h"
#include "actors.h"
#include "game.h"
#include "paths.h"


extern int dword_5201F4;

void sub_349E20(int);
void sub_162060(void), sub_276160(void), sub_28D0C0(void), sub_292550(void), sub_3796E0(void), sub_297690(void), sub_287860(void);

extern int dword_5201F0;
extern float dword_75F5DC;          /* volume of the alarm(?), -0.1 to 1 */

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}


void sub_A0640(int);
void sub_2760F0(void);
void sub_287E00(void);
void sub_28D6D0(void);
void sub_292630(void);
void sub_3796B0(void);
void sub_2976F0(void);

/* a neighbouring node in the same area, or the node itself */
PathNode *sub_25C5C0(PathNode *n)
{
    int list[20];
    int count = sub_9D9E0(pathGetNodeNum(n), list, 20, 0, 0);
    int i;
    for (i = 0; i < count; i++)
        if (sub_9C590(g_pathNodes[list[i]].index) == sub_9C590(n->index))
            return &g_pathNodes[list[i]];
    return n;
}

/* does any view with flag 0x80000000 list the node's room; the other views are skipped */
int sub_25F2A0(int node)
{
    PathNode *n = pathGetNode(node);
    int i, j;
    for (i = 0; i < g_numViews; i++) {
        PlayerView *v = &g_views[i];
        if (v->flags & 0x80000000)
            for (j = 0; j < v->numRooms; j++)
                if (n->room == v->rooms[j])
                    return 1;
    }
    return 0;
}

/* the slots and the parts of the levels start again */
void sub_25F6A0(void)
{
    int level = dword_79094C;

    memset(dword_78B2E0, 0, sizeof(dword_78B2E0));
    dword_78B520 = 0;
    sub_162060();
    sub_276160();
    if (level == 14) {
        sub_28D0C0();
        sub_292550();
    } else if (level == 22) {
        sub_3796E0();
    } else if (level == 81) {
        sub_297690();
    } else if (level == 1 || level == 17) {
        sub_287860();
    }
    dword_75F5E0 = 0;
    dword_5201F0 = -1;
    dword_75F5DC = 0.0f;
}

void sub_25F720(void)
{
    dword_5201F4 = -1;
    sub_2760F0();
    switch (dword_79094C) {
    case 6:
        dword_5201F4 = 128;
        break;
    case 14:
        sub_28D6D0();
        sub_292630();
        sub_2A62C0();
        break;
    case 22:
        dword_5201F4 = 128;
        sub_3796B0();
        break;
    case 81:
        sub_2976F0();
        break;
    case 1:
    case 17:
        sub_287E00();
        break;
    }
    sub_45590(dword_5201F4);
}

void sub_25FA50(int i, int event, Prop *link)
{
    AlarmState *s = &dword_78B2E0[i];
    switch (event) {
    case 1:
        if (s->state != 1 && s->state != 2) {
            sub_349E20(2);
            s->time = 0;
            s->prop = link;
            s->state = 1;
            sub_267FF0(1, s, 0);
            sub_A0640(i);
            dword_7A2B80++;
        }
        break;
    case 0:
        if (s->state == 1) {
            sub_349E20(0);
            dword_7A2B80--;
        }
        if (s->flags & 1)
            s->state = 2;
        else
            s->state = 0;
        break;
    }
}

void sub_25FAF0(int mask)
{
    int i;
    for (i = 0; i < dword_78B520; i++)
        if (dword_78B2E0[i].state != 1 && (dword_78B2E0[i].setOffBy & mask))
            sub_25FA50(i, 1, 0);
}

/* count the seconds of the slots that are switched on, and let the alarm swell or fade. */
void sub_2664D0(void)
{
    int on = dword_75F5E0;
    int i;
    for (i = 0; i < dword_78B520; i++) {
        AlarmState *slot = &dword_78B2E0[i];
        slot->time += (1.0f / dword_4E8CEC) * dword_4E794C;
        switch (slot->state) {
        case 1:
            if (absFloat(-1.0f - slot->seconds) < 0.001f || !(slot->time >= slot->seconds))
                on = 1;
            else
                sub_25FA50(i, 0, 0);
            break;
        }
    }
    if (dword_5201F4 != -1) {
        dword_75F5DC += on ? 0.3f : -0.05f;
        dword_75F5DC = MAX(-0.1f, MIN(1.0f, dword_75F5DC));
        sub_468A0(&dword_5201F0, 0, dword_5201F4, dword_75F5DC, 50.0f, 1.0f, 0);
    }
}
