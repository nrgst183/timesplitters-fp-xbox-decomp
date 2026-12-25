#ifndef CHRTYPE_H
#define CHRTYPE_H
/* what belongs to a kind of character. Not in actors.h: 0x1A2470 depends on the declarations in sight */

typedef struct ChrTypeInfo {    /* 20 bytes, by Chr.type48 */
    float unk00;
    float unk04, unk08;         /* 0x04 copied to Chr.turnLimit and Chr.unkB24 */
    int   unk0C;
    int   flags;                /* 0x10 */
} ChrTypeInfo;
ASSERT_SIZE(ChrTypeInfo, 20);
extern ChrTypeInfo flt_53C4F8[177];                         /* as many as dword_53A3C8 */
/* the lists of sounds of a kind, ChrType.sounds */
typedef struct ChrSounds {
    short unk00[18];            /* 0x00 ends with 0 */
    short unk24[6];             /* 0x24 the same */
    short unk30[4];             /* 0x30 by the argument of sub_D82F0 */
    int   num00, num24;         /* 0x38 how many are loaded, sub_D76D0 */
} ChrSounds;
ASSERT_SIZE(ChrSounds, 64);
#endif
