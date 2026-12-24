#include "front.h"
#include "editor.h"
#include "mapview.h"

/* map maker item table; an item can look different in each tile set */






static __forceinline ItemVariant *getVariant(ItemDef *def, void *map)
{
    if (def->flags & 4)
        return &def->variant[sub_32A5B0(map, 0xC77668)->tileSet];
    return &def->variant[0];
}

ItemGroup *sub_2F7770(int item)
{
    return &dword_524BE0[word_524F58[item].category];
}

int sub_2F7790(int item)
{
    return getVariant(&word_524F58[item], g_mapData)->unk00;
}

int sub_2F77E0(int item)
{
    return getVariant(&word_524F58[item], g_mapData)->flags & 1;
}

int sub_2F7830(int item)
{
    return getVariant(&word_524F58[item], g_mapData)->flags & 2;
}

int sub_2F7880(int item, void *map)
{
    return getVariant(&word_524F58[item], map)->flags & 1;
}

int sub_2F78D0(int item, void *map)
{
    return getVariant(&word_524F58[item], map)->flags & 2;
}

int sub_2F7920(int item)
{
    return word_524F58[item].unkC0;
}

int sub_2F7940(int item)
{
    return getVariant(&word_524F58[item], g_mapData)->unk0C;
}

int sub_2F7990(int item)
{
    return getVariant(&word_524F58[item], g_mapData)->unk04;
}

void sub_2F79E0(int sound)
{
    if (dword_7844A8->soundOn)
        playSound(sound);
}

void sub_2F7A20(void)
{
    dword_7840A0.unk00[0] = (float)dword_783EE0;
    dword_7840A0.unk00[1] = (float)dword_783DC4;
    dword_7840A0.unk00[2] = (float)dword_783DE4;
    dword_7840A0.unk00[3] = (float)dword_783CCC;
    dword_7840A0.unk00[4] = dword_783DD8;
    dword_7840A0.unk00[5] = dword_783CC0;
    dword_7840A0.unk00[6] = dword_783DE0;
    dword_7840A0.floor = dword_7844A8->floor;
}

int sub_2F7DA0(int item)
{
    return word_524F58[item].category == 34;
}

int sub_2F7DC0(int item)
{
    return word_524F58[item].category == 33;
}

int sub_2F8020(int kind)
{
    switch (kind) {
    case 0:
        return 70;
    case 1:
        return 71;
    case 2:
        return -1;
    }
    return -1;
}
