/* Story and arcade stage table, 88 bytes per stage. */
#include "text.h"
#include "editor.h"


StageDef *stageGet(int i)         { return &dword_52CF38[i]; }
int   stageUnk54(int i)           { return dword_52CF38[i].unk54; }
char *stageName(int i)            { return sub_3D7B0(dword_52CF38[i].text); }
int   stageUnk04(int i)           { return dword_52CF38[i].unk04; }
int   stageUnk08(int i)           { return dword_52CF38[i].unk08; }
int   stageUnk0A(int i)           { return dword_52CF38[i].unk0A; }
int   stageUnk0B(int i)           { return dword_52CF38[i].unk0B; }
int   stageUnk0C(int i)           { return dword_52CF38[i].unk0C; }
int   stageUnk0D(int i)           { return dword_52CF38[i].unk0D; }
int   stageUnk0E(int i)           { return dword_52CF38[i].unk0E; }

void stageCopyUnk10(StageInfo *dst, int i)
{
    *dst = dword_52CF38[i].unk10;
}

int   sub_3118D0(void)            { return 11; }
int   sub_3118E0(int i)           { return dword_52D150[i].value; }
int   sub_3118F0(void)            { return dword_78402C; }
void  sub_311900(int v)           { dword_78402C = v; }
int   sub_311910(void)            { return 15; }
int  *sub_311920(void)            { return dword_762F34; }
