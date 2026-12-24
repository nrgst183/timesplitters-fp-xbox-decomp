/* 0x246EB0, 0x246D50 - 0x247640: three wheels that show one of ten symbols each */
#include "j.h"
#include "sound.h"
#include "maths.h"
#include "actors.h"
#include "level.h"
#include "rooms.h"
#include "system.h"
#include "uicalls.h"
#include "chrcalls.h"

extern int dword_75EAE8;
extern int dword_75EAF4, dword_75EAFC;
extern int dword_75EB00;
extern int dword_51AE34;
extern int dword_51AC70[][5];           /* what wins: three symbols, -2 is any; 10 ends the list */
extern int dword_51AE38[3], dword_51AE44[3];        /* of each wheel: the point it turns round, its matrix */

void sub_246DC0(Prop *p);
int  sub_2474E0(void);
void sub_247510(void);

#define DEGREES(x) ((x) * 0.017453292f)


void sub_246EB0(Prop *p)
{
    int i;
    for (i = 0; i < 3; i++) {
        dword_75EAB0[i].symbol = syncRand() % 10;
        dword_75EAB0[i].target = dword_75EAB0[i].symbol * 36;
        dword_75EAB0[i].flags = 0;
        dword_75EAB0[i].angle = dword_75EAB0[i].target;
    }
    dword_75EAE0 = 0;
    dword_75EAE4 = 0;
    dword_75EAE8 = 0;
    dword_75EAF4 = 0;
    p->obj->shownParts = 7;
    dword_75EAEC = 0;
    dword_75EAF0 = 0;
    p->flags |= 0x400;
    dword_75EAF8 = 0;
    dword_75EAFC = syncRand() % 10 + 5;
}

/* attachment point: part in the high half, number in the low one */
static __forceinline Vec3 *wheelPoint(ObjModel *model, int n)
{
    return &((RoomMesh *)model + ((n >> 16) - model->numParts))->points[n & 0xFFFF].pos;
}

/* turn the three wheels and the lever */
void sub_246F50(Prop *p)
{
    int i;
    Vec3 *at;
    float m[16];
    sub_153240(p->obj->mtx);
    for (i = 0; i < p->obj->model->numMatrices; i++)
        sub_153240(p->obj->mtx + i * 16);
    for (i = 0; i < 3; i++) {
        at = wheelPoint(p->obj->model, dword_51AE38[i]);
        sub_153550(m, at->x, at->y, at->z);
        sub_153650(p->obj->mtx + dword_51AE44[i] * 16, m);
        matFromEuler(m, DEGREES((float)dword_75EAB0[i].angle), 0, 0);
        sub_153650(p->obj->mtx + dword_51AE44[i] * 16, m);
        sub_153550(m, 0.0f - at->x, 0.0f - at->y, 0.0f - at->z);
        sub_153650(p->obj->mtx + dword_51AE44[i] * 16, m);
    }
    at = wheelPoint(p->obj->model, 0);
    sub_153550(m, at->x, at->y, at->z);
    sub_153650(p->obj->mtx + 16, m);
    matFromEuler(m, DEGREES((float)dword_75EAF4), 0, 0);
    sub_153650(p->obj->mtx + 16, m);
    sub_153550(m, 0.0f - at->x, 0.0f - at->y, 0.0f - at->z);
    sub_153650(p->obj->mtx + 16, m);
    p->flags |= 0x200000;
}

/* let a wheel run, unless it is held; symbol -1 = by chance */
static __forceinline void setWheel(Wheel *w, int symbol)
{
    w->spinning = 1;
    if (!w->held) {
        if (symbol == -1)
            w->symbol = syncRand() % 10;
        else
            w->symbol = symbol;
        w->target = w->symbol * 36;
    }
}

/* start the wheels: those that are held keep their symbol */
void sub_247190(Prop *p, Prop *user)
{
    int i;
    unsigned int held;
    SoundRequest s;
    if (dword_75EAE4 != 1 && dword_75EAE4 != 4)
        return;
    dword_75EAE4 = 2;
    p->obj->shownParts = 0x40007;
    if (dword_75EAFC)
        dword_75EAFC--;
    held = dword_75EAB0[2].held + dword_75EAB0[1].held + dword_75EAB0[0].held;
    for (i = 0; i < 3; i++) {
        if (held == 2 && syncRand() % 100 > 40) {
            if (!dword_75EAB0[i].held) {
                setWheel(&dword_75EAB0[i], dword_75EAB0[i ? i - 1 : 1].symbol);
            }
        } else if (!dword_75EAFC && i) {
            setWheel(&dword_75EAB0[i], dword_75EAB0[i - 1].symbol);
        } else if (held == 0 && i == 1 && syncRand() % 100 > 85) {
            setWheel(&dword_75EAB0[1], dword_75EAB0[0].symbol);
        } else if (held == 1 && dword_75EAB0[2].held && i == 0 && syncRand() % 100 > 75) {
            setWheel(&dword_75EAB0[0], dword_75EAB0[2].symbol);
        } else {
            setWheel(&dword_75EAB0[i], -1);
        }
    }
    dword_75EAE0 = 0;
    sub_45390(&s);
    s.id = 926;
    sub_45820(&s);
}

/* do the wheels show this row of dword_51AC70? */
static __forceinline int rowWins(int *row)
{
    int j;
    for (j = 0; j < 3; j++) {
        if (row[j] != dword_75EAB0[j].symbol && row[j] != -2)
            return 0;
    }
    return 1;
}

/* what the three symbols win, -1 = nothing */
static int sub_246D50(int *symbols)
{
    int i, j;
    for (i = 0; dword_51AC70[i][0] != 10; i++) {
        if (rowWins(dword_51AC70[i]))
            return i;
    }
    for (j = 1; j < 3; j++) {
        if (symbols[j] != symbols[0])
            return -1;
    }
    return i;
}

static void sub_247420(Wheel *w)
{
    w->spinning = 0;
    if (w->angle == w->target) {
        SoundRequest s;
        sub_45390(&s);
        s.id = 929;
        sub_45820(&s);
    }
}

static void sub_247460(Wheel *w)
{
    if (w->held)
        w->flags &= ~3;
    if (w->spinning) {
        w->angle += 6;
        if (w->angle >= 360)
            w->angle -= 360;
    } else if (w->angle != w->target) {
        w->angle += 6;
        if (w->angle >= 360)
            w->angle -= 360;
        if (w->angle == w->target) {
            SoundRequest s;
            sub_45390(&s);
            s.id = 929;
            sub_45820(&s);
        }
    }
}

/* buttons of the player at the machine */
static void sub_247550(void)
{
    if (dword_75EAF8 && dword_75EAF8->player->state == 0x100 && dword_75EB00 && !sub_2E4B80(dword_75EAF8->player->num)) {
        unsigned short pressed = padGetButtons(dword_75EAF8->player->num);
        padConsume(dword_75EAF8->player->num, 0x870);
        if (dword_75EAE4 == 4) {
            if (pressed & 0x10) {
                dword_75EAB0[0].flags ^= 2;
                sub_21780(929);
            }
            if (pressed & 0x40) {
                dword_75EAB0[1].flags ^= 2;
                sub_21780(929);
            }
            if (pressed & 0x20) {
                dword_75EAB0[2].flags ^= 2;
                sub_21780(929);
            }
        }
        if (pressed & 0x800)
            sub_246E40();
    }
}

void sub_247640(Prop *p)
{
    int i, parts;
    int symbols[3];
    SoundRequest s;
    sub_247550();
    switch (dword_75EAE4) {
    case 0:
        sub_246DC0(p);
        break;
    case 1:
        p->obj->shownParts = 0x40007;
        if (!dword_75EB00)
            dword_75EAE4 = 0;
        break;
    case 2:
        if (dword_75EAF4 < 96) {
            dword_75EAF4 += 6;
            return;
        }
        dword_75EAE4 = 3;
        sub_247510();
        p->sound22C = dword_51AE34;
        break;
    case 3:
        dword_75EAE0++;
        for (i = 0; i < 3; i++) {
            if (dword_75EAE0 == (i + 1) * 120)
                sub_247420(&dword_75EAB0[i]);
            sub_247460(&dword_75EAB0[i]);
        }
        parts = 0;
        switch ((dword_75EAE0 >> 3) % 3) {
        case 0:
            parts = 0x9240;
            break;
        case 1:
            parts = 0x12480;
            break;
        case 2:
            parts = 0x24900;
            break;
        }
        if (!dword_75EAB0[0].spinning && dword_75EAB0[0].angle == dword_75EAB0[0].target)
            parts = (parts & ~0x140) | 0x480;
        if (!dword_75EAB0[1].spinning && dword_75EAB0[1].angle == dword_75EAB0[1].target)
            parts = (parts & ~0xA00) | 0x2400;
        if (!dword_75EAB0[2].spinning && dword_75EAB0[2].angle == dword_75EAB0[2].target)
            parts = (parts & ~0x2D000) | 0x12000;
        p->obj->shownParts = parts | 0x40007;
        if (sub_2474E0()) {
            if (dword_51AE34 >= 0) {
                sub_45460(dword_51AE34);
                dword_51AE34 = -1;
            }
            p->sound22C = -1;
            symbols[0] = dword_75EAB0[0].symbol;
            symbols[1] = dword_75EAB0[1].symbol;
            symbols[2] = dword_75EAB0[2].symbol;
            i = sub_246D50(symbols);
            dword_75EAE0 = 0;
            if (i >= 0) {
                dword_75EAE4 = 6;
                sub_45390(&s);
                s.id = 928;
                sub_45820(&s);
                dword_75EAFC = syncRand() % 10 + 5;
            } else if (syncRand() % 100 > 70) {
                dword_75EAE4 = 4;
                sub_45390(&s);
                s.id = 927;
                sub_45820(&s);
            } else {
                dword_75EAE4 = 7;
                p->obj->shownParts = 0x52487;
            }
        }
        break;
    case 4:
        p->obj->shownParts = 0x52480;
        if (dword_75EAE0 & 4) {
            p->obj->shownParts |= 0x38;
        } else {
            p->obj->shownParts |= dword_75EAB0[0].held ? 8 : 1;
            p->obj->shownParts |= dword_75EAB0[1].held ? 16 : 4;
            p->obj->shownParts |= dword_75EAB0[2].held ? 32 : 2;
        }
        dword_75EAE0++;
        break;
    case 6:
        if (dword_75EAE0 >= 120)
            dword_75EAE4 = 1;
        if (dword_75EAE0 & 8)
            p->obj->shownParts = 0x92487;
        else
            p->obj->shownParts = 0x80007;
        dword_75EAE0++;
        break;
    case 7:
        if (dword_75EAE0 >= 60)
            dword_75EAE4 = 1;
        dword_75EAE0++;
        break;
    }
    if (dword_75EAE4 != 2 && dword_75EAF4 > 0)
        dword_75EAF4 -= 2;
}
