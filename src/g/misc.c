/* small functions of several files between 0x1C0080 and 0x1D1970 */
#include <stdio.h>
#include <string.h>
#include "weapons.h"
#include "profile.h"
#include "system.h"
#include "game.h"



extern int   dword_75A028;                      /* skeleton archive loaded */

void  sub_1C97F0(void);

/* the archive with the animations of an item, or 0 */
#define ITEM_PAK(item) (dword_4FA128[item].animFile)

static __inline WeaponDef *weaponDef(int weapon)
{
    return &off_4F9BAC[weapon];
}

/* item 45 has a check of its own */
static __inline int itemNeedsNoAmmo(Chr *chr, int item)
{
    int weapon = dword_4FA128[item].weapons[1];

    if (item == 45) {
        if (projectileCountTargeting(chr))
            return 1;
    } else {
        if (!off_4F9BAC[weapon].ammo && !off_4F9BAC[weapon].ammo2)
            return 1;
    }
    return 0;
}

/* true when the item is empty but does use ammunition */
int sub_1C0080(Chr *chr, int item)
{
    int empty = sub_1BAE40(chr, item) + sub_1BADD0(chr, item) == 0;
    int none = itemNeedsNoAmmo(chr, item);

    return empty && !none;
}

void sub_1C1A90(Chr *chr, int item, short *ammo)
{
    sub_1BFE60(chr, dword_4FA128[item].weapons[1], ammo);
}

void sub_1C1D90(Chr *chr, int item)
{
    int i;
    WeaponDef *def;

    for (i = 0; i < 2; i++) {
        if (dword_4FA128[item].weapons[i] > -1 && dword_4FA128[item].weapons[i] < 66) {
            def = weaponDef(dword_4FA128[item].weapons[i]);
            if (off_4F9BAC[dword_4FA128[item].weapons[i]].ammo)
                sub_1BA220(chr, def->ammo, def->clip);
            if (def->ammo2 && def->ammo2 != def->ammo)
                sub_1BA220(chr, def->ammo2, def->clip2);
        }
    }
}

/* does count reach the size of entry i? the table holds running totals */
int sub_1C5210(int i, int count)
{
    if (i == 0)
        return count >= dword_4FC9A0[0];
    if (i >= 1 && i < sizeof(dword_4FC9A0) / sizeof(dword_4FC9A0[0]))
        return count >= dword_4FC9A0[i] - dword_4FC9A0[i - 1];
    return 0;
}

int sub_1C5250(void)
{
    return sizeof(dword_4FC9A0) / sizeof(dword_4FC9A0[0]);
}

void sub_1C8520(void)
{
    sub_5A130("pak/anim/skelts3.pak");
    sub_1C97F0();
    dword_75A028 = 1;
}

/* the animations of a level: those of the weapons that can be had in it, those that all levels share, and the packs for the kinds of characters in it */
void sub_1C8540(void)
{
    char path[64];

    if (dword_79094C == 102)
        return;
    if (dword_79094C <= 100) {
        IdSet *set = sub_6BD30();

        if (set) {
            int found = 0;                                  /* 56 is there */
            int i, k;

            for (i = 0; i < set->count; i++) {
                int item = set->item[i];
                int load = item && ITEM_PAK(item);

                for (k = 0; load && k < i; k++) {
                    if (item && ITEM_PAK(set->item[k]) && !strcmp(ITEM_PAK(item), ITEM_PAK(set->item[k])))
                        load = 0;
                }
                if (load) {
                    sub_5A130(ITEM_PAK(item));
                    if (set->item[i] == 56)
                        found = 1;
                }
            }
            if (!found)
                sub_5A130(ITEM_PAK(1));
        }
    }
    if (dword_79094C == 101)
        sub_5A130("pak/anim/feanims.pak");
    sub_5A130("pak/anim/anim.pak");
    sub_5A130("pak/anim/animts3.pak");
    if (byte_7DE455 == 10) {
        switch (dword_79094C) {
        case 2: case 4: case 6: case 9: case 11: case 14: case 18: case 22: case 26: case 81: case 100:
            sub_5A130("pak/anim/anim_prt.pak");
            break;
        }
    }
    if (byte_7DE455 == 10) {
        switch (dword_79094C) {
        case 2: case 4: case 5: case 6: case 9: case 11: case 14: case 18: case 22: case 26: case 72: case 73: case 100:
            sub_5A130("pak/anim/anim_cov.pak");
            break;
        }
    }
    if (byte_7DE455 == 10) {
        switch (dword_79094C) {
        case 2: case 4: case 5: case 6: case 9: case 14: case 18: case 22: case 26: case 100:
            sub_5A130("pak/anim/animgren.pak");
            break;
        }
    }
    if (byte_7DE455 == 10) {
        switch (dword_79094C) {
        case 4: case 5: case 18: case 53: case 100:
            sub_5A130("pak/anim/animcar.pak");
            break;
        }
    } else if (dword_79094C == 53 || dword_79094C == 100) {
        sub_5A130("pak/anim/animcar.pak");
    }
    if (byte_7DE455 == 10) {
        switch (dword_79094C) {
        case 1: case 17: case 22: case 56: case 74: case 100:
            sub_5A130("pak/anim/anim_z.pak");
            break;
        }
        if ((g_gameFlags & 0x40) && (dword_7DE470 == 0 || dword_7DE470 == 1 || dword_7DE470 == 2))
            sub_5A130("pak/anim/anim_z.pak");
    }
    if (byte_7DE455 != 10 || dword_79094C == 100)
        sub_5A130("pak/anim/anim_mg.pak");
    if (byte_7DE455 != 10)
        sub_5A130("pak/anim/arc_b.pak");
    if (byte_7DE455 == 10) {
        switch (dword_79094C) {
        case 5: case 9: case 14: case 72: case 81: case 100:
            sub_5A130("pak/anim/animrb.pak");
            break;
        }
    }
    if (g_gameFlags & 0x40) {
        if (dword_7DE470 == 15)
            sub_5A130("pak/anim/animrb.pak");
        if (dword_7DE470 == 19 || dword_7DE470 == 12 || dword_7DE470 == 13 || dword_7DE470 == 14)
            sub_5A130("pak/anim/anim_ts.pak");
    }
    if (byte_7DE455 == 10) {
        switch (dword_79094C) {
        case 2: case 26: case 100:
            sub_5A130("pak/anim/anim_ts.pak");
            break;
        }
    }
    if (dword_79094C == 14 || dword_79094C == 75 || dword_79094C == 56 || dword_79094C == 5 || dword_79094C == 74
        || dword_79094C == 18 || dword_79094C == 22 || dword_79094C == 46 || dword_79094C == 64 || dword_79094C == 6
        || dword_79094C == 9 || dword_79094C == 63 || dword_79094C == 11 || dword_79094C == 81 || dword_79094C == 69
        || dword_79094C == 17 || dword_79094C == 26 || dword_79094C == 71 || dword_79094C == 1 || dword_79094C == 4
        || dword_79094C == 80 || dword_79094C == 77 || dword_79094C == 61 || dword_79094C == 76 || dword_79094C == 60
        || dword_79094C == 2) {
        sprintf(path, "pak/stream/lv%d/anim/lv%d.pak", dword_79094C, dword_79094C);
        sub_5A130(path);
    }
}

void sub_1CF6B0(void)
{
    dword_75AF18 = dword_75AF14 = 0;
}
