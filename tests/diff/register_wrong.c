/* EXPECT: DIFFERENT sub_234C00
   as register_other.c, and a wrong constant: another register must not hide it */
typedef struct Thing { char pad00[0x30]; int unk30; char pad34[8]; int unk3C; } Thing;
extern Thing *dword_78CDE0[];
extern int dword_75CCB0;

static void sub_234C00(Thing *thing)
{
    int n = dword_75CCB0;
    dword_78CDE0[n / 7 * 7 + n % 7] = thing;     /* n; the division needs eax and edx, so the argument goes somewhere else */
    dword_75CCB0 = n + 1;
    thing->unk30 = 3;
    thing->unk3C = -1;
}

void testOne(Thing *thing) { sub_234C00(thing); sub_234C00(thing + 1); }
int testTwo(Thing *thing) { sub_234C00(thing); return thing->unk30; }
