/* Ejected shell casings: ring of 200 entries at 0x742510. */

#include "types.h"
#include "draw.h"
#include "maths.h"
#include "game.h"
#include "effects.h"
#include "chrcalls.h"
#include "propcalls.h"

typedef struct {            /* 0x38 bytes */
    int   active;           /* 00 1: for one frame, 3: until its time is over */
    int   unk04;            /* 04 from sub_157CC0 */
    Vec3  pos;              /* 08 */
    Vec3  rot;              /* 14 ? */
    float time;             /* 20 */
    float unk24;            /* 24 time at the start */
    float scale;            /* 28 */
    float unk2C;
    float unk30;            /* 30 random at each drawing */
    unsigned int colour;    /* 34 */
} Casing;

extern Casing g_casings[200];
extern int g_nextCasing;

void  sub_1580A0(int, float, Vec3 *pos, Vec3 *rot);
void  sub_56BA0(Vec3 *points, float radius, int colour, int count);
void  sub_346250(void (*draw)(void), int colour, int);
int   sub_346290(void);
unsigned int sub_346320(float);

void casingsReset(void)
{
    int i;
    for (i = 0; i < 200; i++)
        g_casings[i].active = 0;
    g_nextCasing = 0;
}

void sub_12B5D0(void)
{
    int fps = dword_4E8CEC;
    int ticks = dword_4E7944;
    int i;
    float dt;

    for (i = 0; i < 200; i++) {
        if (g_casings[i].active == 1)
            g_casings[i].active = 0;
        else if (g_casings[i].active == 3) {
            if (g_casings[i].time <= 0.0f)
                g_casings[i].active = 0;
            dt = 1.0f / fps;
            dt *= ticks;
            g_casings[i].time -= dt;
        }
    }
    g_nextCasing = 0;
}

/* draw the ones of one colour */
void sub_12B650(void)
{
    int colour = sub_346290();
    int i;

    sub_19D70(1);
    for (i = 0; i < 200; i++) {
        Casing *c = &g_casings[i];
        if (c->active && c->colour == colour) {
            int shade = sub_346320(1.0f);
            sub_1580A0(c->unk04, c->unk30 * c->unk2C, &c->pos, &c->rot);
            sub_56BA0(unk_7A37C0, c->scale, shade, 16);
        }
    }
}

void sub_12B6D0(void)
{
    int colours[4];
    int n = 0;
    int i, j;

    sub_19650(2);
    sub_19D70(1);
    for (i = 0; i < 200; i++) {
        Casing *c = &g_casings[i];
        if (c->active) {
            c->unk30 = sub_153BD0();
            sub_1580A0(c->unk04, c->unk30 * c->unk2C, &c->pos, &c->rot);
            sub_56BA0(unk_7A37C0, c->scale, 0x837F7F7F, 16);
            if (n == 0) {
                colours[0] = c->colour;
                n = 1;
            } else {
                int found = 0;
                for (j = n - 1; j >= 0; j--)
                    found |= colours[j] == c->colour;
                if (!found && n < 4)
                    colours[n++] = c->colour;
            }
        }
    }
    while (--n >= 0)
        sub_346250(sub_12B650, colours[n], 0);
}

void sub_12B7B0(Vec3 *pos, Vec3 *rot)
{
    Casing *c = &g_casings[g_nextCasing];

    c->active = 1;
    c->unk04 = sub_157CC0();
    c->unk2C = 1.0f;
    c->scale = 0.01f;
    c->colour = 0x103000;
    c->pos.x = pos->x;
    c->pos.y = pos->y;
    c->pos.z = pos->z;
    c->rot.x = rot->x;
    c->rot.y = rot->y;
    c->rot.z = rot->z;
    if (++g_nextCasing >= 200)
        g_nextCasing = 0;
}

void sub_12B840(Vec3 *pos, Vec3 *rot, float time)
{
    Casing *c = &g_casings[g_nextCasing];

    c->active = 3;
    c->unk04 = sub_157CC0();
    c->time = time;
    c->unk2C = 1.0f;
    c->scale = 0.01f;
    c->colour = 0x103000;
    c->unk24 = time;
    c->pos.x = pos->x;
    c->pos.y = pos->y;
    c->pos.z = pos->z;
    c->rot.x = rot->x;
    c->rot.y = rot->y;
    c->rot.z = rot->z;
    if (++g_nextCasing >= 200)
        g_nextCasing = 0;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
void casingSetScale(float scale)
{
    int i = g_nextCasing - 1;
    Casing *c;

    if (i < 0)
        i += 200;
    c = &g_casings[i];
    c->scale = MAX(0.005f, MIN(0.01f, scale * 0.1f));
}

void sub_12B940(float a)
{
    int i = g_nextCasing - 1;
    if (i < 0)
        i += 200;
    g_casings[i].unk2C = a;
}

/* colour of the last one: a third of the one given, whose bytes are in another order */
void sub_12B960(unsigned int colour)
{
    int i = g_nextCasing - 1;
    if (i < 0)
        i += 200;
    g_casings[i].colour = (((((colour & 0xFF) / 3) << 8) | (((colour >> 8) & 0xFF) / 3 & 0xFF)) << 8
                           | (((colour >> 16) & 0xFF) / 3 & 0xFF)) << 8;
}
