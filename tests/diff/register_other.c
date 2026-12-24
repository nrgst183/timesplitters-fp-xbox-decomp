/* EXPECT: INCOMPLETE sub_234C00
   a static function that takes its one argument in another register than the original (eax): it was DIFFERENT, although only the register is another. The same behaviour, but never SAME */
typedef struct Thing { char pad00[0x30]; int unk30; char pad34[8]; int unk3C; } Thing;
extern Thing *dword_78CDE0[];
extern int dword_75CCB0;

static void sub_234C00(Thing *thing)
{
    int n = dword_75CCB0;
    dword_78CDE0[n / 7 * 7 + n % 7] = thing;     /* n; the division needs eax and edx, so the argument goes somewhere else */
    dword_75CCB0 = n + 1;
    thing->unk30 = 2;
    thing->unk3C = -1;
}

void testOne(Thing *thing) { sub_234C00(thing); sub_234C00(thing + 1); }
int testTwo(Thing *thing) { sub_234C00(thing); return thing->unk30; }
