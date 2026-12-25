/* One-line accessors whose owning system is not identified yet, in address order. */
#include "actors.h"
#include "game.h"
#include "level.h"
#include "texture.h"
#include "chrcalls.h"
#include "nearby.h"
#include "propcalls.h"
extern int dword_73308C, dword_7330D8, dword_7356DC, dword_7356E0;
extern int dword_4D9704, dword_703460[];

int sub_80430(int a) { return **(int **)(a + 28); }
int sub_81C10(int i) { return dword_7BA040[i]; }
void sub_823E0(void) { dword_7B9790 = 0; }
void sub_823F0(void) { dword_7B9790 = 1; }
int sub_827C0(void) { return dword_7B9798; }
void sub_827B0(int a) { dword_7B9794 = dword_7B9798 = a; }

void sub_827D0(int a)
{
    if (a == -1) {
        dword_4D9658 = 1;
        dword_7B979C = a;
    } else
        dword_7B979C = a;
}

int sub_827F0(void) { return dword_7B979C; }

void sub_82EC0(void)
{
    dword_7B9798 = -1;
    dword_7B9794 = -1;
    dword_4D9658 = 1;
}

int sub_83970(int i) { return dword_703460[i]; }
void sub_8E3D0(int a) { dword_4D9704 = a; }
Clock *sub_98DA0(void) { return dword_70E164; }
int sub_9A120(void) { return g_numPathLinks; }
PathLink *sub_9A130(void) { return g_pathLinks; }
int sub_9E2A0(void) { return dword_7B625C; }
Prop *sub_9E2B0(int i) { return dword_716148[i]; }
void sub_9E380(int (*a)(PropSpawnSetup *)) { dword_7161C0 = a; }
Vec3 *sub_C5C30(void) { return &dword_733094; }
PlayerView *sub_C6140(void) { return g_views; }
int sub_C63D0(void) { return dword_7B0CE8; }
int sub_C9B50(void) { return dword_73308C; }
PlayerView *sub_C9F50(void) { return dword_733108; }
int sub_C9BB0(void) { return dword_733108 != 0; }
int sub_CB0F0(void) { return dword_7330D8; }
void sub_CB100(int a) { dword_7330D8 = a; }
void sub_D1C80(void) { dword_7B0C7C = 0; }
void sub_D6A70(void) { dword_7356DC = dword_7356E0; }
int sub_D6A80(void) { return dword_7356DC; }
void sub_D6A90(int a) { dword_7356DC = a; }

