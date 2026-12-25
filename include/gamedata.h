/* Objects of the game that no code names: only pointers in other tables lead to them. A build has to have them; none is defined yet (docs/BUILD_READINESS.md).
   Address, type and number are read from the pointers and counts of the original. No file needs this header but the one that will define them. */
#ifndef GAMEDATA_H
#define GAMEDATA_H
#include "level.h"
#include "modes.h"
#include "weapons.h"
#include "chrtype.h"
#include "weather.h"
#include "levelparts.h"
#include "scenelists.h"
#include "rooms.h"
#include "font.h"

/* the weapons: off_4F9BAC holds the address. Behind it stand as many as there are WeaponReach in dword_4ECA78 */
extern WeaponDef dword_4EEF74[66];

/* WeaponDef.anims, and the weapons that use the list */
extern WeaponAnim unk_4ED3F8[32];        /* 1 */
extern WeaponAnim unk_4ED578[36];        /* 30 */
extern WeaponAnim unk_4ED728[4];         /* 22, 23, 24 */
extern WeaponAnim unk_4ED758[29];        /* 4 */
extern WeaponAnim unk_4ED8B8[12];        /* 8, 9 */
extern WeaponAnim unk_4ED948[11];        /* 29 */
extern WeaponAnim unk_4ED9D0[23];        /* 36 */
extern WeaponAnim unk_4EDAE8[10];        /* 37 */
extern WeaponAnim unk_4EDB60[14];        /* 12 */
extern WeaponAnim unk_4EDC08[35];        /* 31, 62 */
extern WeaponAnim unk_4EDDB0[12];        /* 5 */
extern WeaponAnim unk_4EDE40[32];        /* 0, 2 */
extern WeaponAnim unk_4EDFC0[12];        /* 17 */
extern WeaponAnim unk_4EE050[11];        /* 15, 58 */
extern WeaponAnim unk_4EE0D8[11];        /* 19 */
extern WeaponAnim unk_4EE160[16];        /* 16 */
extern WeaponAnim unk_4EE220[11];        /* 32 */
extern WeaponAnim unk_4EE2A8[11];        /* 33 */
extern WeaponAnim unk_4EE330[11];        /* 18 */
extern WeaponAnim unk_4EE3B8[11];        /* 10 */
extern WeaponAnim unk_4EE440[11];        /* 13 */
extern WeaponAnim unk_4EE4C8[12];        /* 3 */
extern WeaponAnim unk_4EE558[29];        /* 14 */
extern WeaponAnim unk_4EE6B8[11];        /* 7 */
extern WeaponAnim unk_4EE740[10];        /* 11 */
extern WeaponAnim unk_4EE7B8[10];        /* 38 */
extern WeaponAnim unk_4EE830[11];        /* 20 */
extern WeaponAnim unk_4EE8B8[11];        /* 21 */
extern WeaponAnim unk_4EE940[11];        /* 39 */
extern WeaponAnim unk_4EE9C8[11];        /* 6 */
extern WeaponAnim unk_4EEA50[11];        /* 25, 26, 28 */
extern WeaponAnim unk_4EEAD8[10];        /* 27 */
extern WeaponAnim unk_4EEB50[11];        /* 34 */

/* the levels: Stage.story and Stage.versus of g_stages, by Stage.id, each with the lists that no other above it has */
extern LevelSetup unk_4FD9A8;    /* versus 1 */
    extern void (*unk_4FD9A0[1])(void);
extern LevelSetup unk_4FDEC0;    /* story 1 */
    extern AreaGroup unk_4FCEA0[32];
    extern WeatherDef unk_4FCE78[1];
extern LevelSetup unk_4FE018;    /* story 61; versus 61 */
extern LevelSetup unk_4FE1B0;    /* story 8, 35, 37 */
    extern StartSetup unk_4FE170[2];
extern LevelSetup unk_4FE308;    /* versus 3 */
extern LevelSetup unk_4FE8C8;    /* versus 4, 30 */
extern LevelSetup unk_4FF470;    /* story 4 */
    extern AreaGroup unk_4FEA78[29];
    extern void (*unk_4FE560[1])(void);
    extern AlarmSetup unk_4FE898[2];
extern LevelSetup unk_4FF608;    /* story 16, 23, 24, 30, 32, 36, 40, 41, 43, 44, 45, 47, 57 */
    extern StartSetup unk_4FF5C8[2];
extern LevelSetup unk_4FF760;    /* versus 8, 16, 23, 24, 32, 33, 34, 35, 36, 37, 40, 41, 43, 44, 45, 47, 57 */
extern LevelSetup unk_4FF8B8;    /* story 80; versus 80 */
extern LevelSetup unk_500108;    /* versus 11 */
extern LevelSetup unk_500948;    /* story 11 */
    extern AreaGroup unk_500268[20];
    extern void (*unk_4FFA10[1])(void);
extern LevelSetup unk_500AE0;    /* story 33, 34 */
    extern StartSetup unk_500AA0[2];
extern LevelSetup unk_5034F0;    /* versus 18 */
    extern void (*unk_502CD8[1])(void);
extern LevelSetup unk_503648;    /* story 18 */
    extern AreaGroup unk_502DB8[21];
extern LevelSetup unk_5037A0;    /* story 76; versus 76 */
extern LevelSetup unk_504118;    /* versus 14 */
    extern void (*unk_5038F8[1])(void);
extern LevelSetup unk_504270;    /* story 14 */
    extern AreaGroup unk_503C48[14];
extern LevelSetup unk_5043C8;    /* story 65, 78; versus 65, 78 */
extern LevelSetup unk_504540;    /* story 28, 31, 50, 51, 54 */
    extern StartSetup unk_504520[1];
extern LevelSetup unk_504698;    /* versus 7, 10, 12, 28, 31, 50, 51, 54 */
extern LevelSetup unk_5047F0;    /* versus 13 */
extern LevelSetup unk_504950;    /* versus 15 */
    extern void (*unk_504948[1])(void);
extern LevelSetup unk_504AA8;    /* story 72; versus 72 */
extern LevelSetup unk_504CF8;    /* versus 29 */
    extern AreaGroup unk_504C48[2];
    extern void (*unk_504C44[1])(void);
extern LevelSetup unk_504E50;    /* story 29 */
extern LevelSetup unk_5058D0;    /* versus 6 */
    extern void (*unk_5051EC[1])(void);
extern LevelSetup unk_505A28;    /* story 6 */
    extern AreaGroup unk_5051F0[20];
    extern AlarmSetup unk_505130[7];
extern LevelSetup unk_505B80;    /* story 66; versus 66 */
extern LevelSetup unk_505F68;    /* versus 22 */
    extern void (*unk_505E88[1])(void);
extern LevelSetup unk_506748;    /* story 22 */
    extern AreaGroup unk_5060C0[19];
extern LevelSetup unk_5068A0;    /* story 62; versus 62 */
extern LevelSetup unk_507490;    /* versus 17 */
    extern void (*unk_506C08[1])(void);
extern LevelSetup unk_507740;    /* story 17 */
    extern AreaGroup unk_506EB8[17];
extern LevelSetup unk_508238;    /* versus 2 */
    extern void (*unk_5078C0[1])(void);
extern LevelSetup unk_508390;    /* story 2 */
    extern AreaGroup unk_507DC0[13];
    extern WeatherDef unk_507898[1];
extern LevelSetup unk_5084E8;    /* story 64; versus 64 */
extern LevelSetup unk_508920;    /* story 20 */
    extern StartSetup unk_5088FC[1];
extern LevelSetup unk_508A78;    /* versus 20 */
extern LevelSetup unk_508BD0;    /* story 79; versus 79 */
    extern void (*unk_5088F8[1])(void);
extern LevelSetup unk_509470;    /* versus 5 */
    extern void (*unk_508EA0[1])(void);
    extern WeatherDef unk_508D28[1];
extern LevelSetup unk_5095C8;    /* story 5 */
    extern AreaGroup unk_509050[12];
extern LevelSetup unk_5099B8;    /* story 48 */
    extern AreaGroup unk_5097A8[6];
extern LevelSetup unk_509B10;    /* versus 48 */
extern LevelSetup unk_509C68;    /* story 73; versus 73 */
    extern void (*unk_5097A0[1])(void);
extern LevelSetup unk_509E08;    /* story 53 */
    extern StartSetup unk_509DE8[1];
extern LevelSetup unk_509F60;    /* versus 53 */
    extern WeatherDef unk_509DC0[1];
extern LevelSetup unk_50A0B8;    /* story 68, 77; versus 68, 77 */
    extern void (*unk_50A0B4[1])(void);
extern LevelSetup unk_50A238;    /* story 56 */
    extern StartSetup unk_50A214[1];
    extern void (*unk_50A210[1])(void);
extern LevelSetup unk_50A390;    /* versus 56 */
extern LevelSetup unk_50A4E8;    /* story 69, 75; versus 69, 75 */
extern LevelSetup unk_50AB18;    /* versus 26 */
    extern void (*unk_50A670[1])(void);
extern LevelSetup unk_50AC70;    /* story 26 */
    extern AreaGroup unk_50A6A0[13];
    extern WeatherDef unk_50A674[1];
extern LevelSetup unk_50AFD0;    /* story 27 */
    extern StartSetup unk_50ADF4[1];
    extern AreaGroup unk_50AE18[5];
    extern void (*unk_50ADF0[1])(void);
extern LevelSetup unk_50B128;    /* versus 27 */
extern LevelSetup unk_50B2A8;    /* story 46 */
    extern StartSetup unk_50B284[1];
extern LevelSetup unk_50B400;    /* versus 46 */
extern LevelSetup unk_50B558;    /* story 63; versus 63 */
    extern void (*unk_50B280[1])(void);
extern LevelSetup unk_50B6B8;    /* story 39 */
extern LevelSetup unk_50B810;    /* versus 39 */
extern LevelSetup unk_50B968;    /* story 60, 74; versus 60, 74 */
    extern void (*unk_50B6B4[1])(void);
extern LevelSetup unk_50C128;    /* versus 9 */
    extern void (*unk_50BAF0[1])(void);
extern LevelSetup unk_50C280;    /* story 9 */
    extern AreaGroup unk_50BAF8[15];
extern LevelSetup unk_50C3D8;    /* story 81 */
    extern AreaGroup unk_50C020[3];
extern LevelSetup unk_50C578;    /* story 38 */
    extern StartSetup unk_50C558[1];
extern LevelSetup unk_50C6D0;    /* versus 38 */
extern LevelSetup unk_50C828;    /* story 67; versus 67 */
extern LevelSetup unk_50C9A0;    /* story 49 */
    extern StartSetup unk_50C980[1];
extern LevelSetup unk_50CAF8;    /* versus 49 */
extern LevelSetup unk_50CC50;    /* story 71; versus 71 */
extern LevelSetup unk_50CDC8;    /* story 58 */
    extern StartSetup unk_50CDA8[1];
extern LevelSetup unk_50CF20;    /* versus 58 */
extern LevelSetup unk_50D158;    /* story 59 */
extern LevelSetup unk_50D2B0;    /* versus 59 */
    extern AreaGroup unk_50D0A8[2];
extern LevelSetup unk_50D4C0;    /* story 52 */
    extern StartSetup unk_50D490[1];
extern LevelSetup unk_50D618;    /* versus 52 */
extern LevelSetup unk_50D770;    /* story 25 */
extern LevelSetup unk_50D8C8;    /* story 70; versus 25, 70 */
extern LevelSetup unk_50DA40;    /* story 19 */
    extern StartSetup unk_50DA20[1];
extern LevelSetup unk_50DB98;    /* versus 19 */
extern LevelSetup unk_50DCF8;    /* versus 82 */
    extern void (*unk_50DCF0[1])(void);
extern LevelSetup unk_50DE50;    /* story 82 */

/* the modes of off_510788 and the challenges of dword_513D58, each with its goals and its items; the last item has the id -1 */
extern ModeDef unk_50E118; extern ModeGoal unk_50E080[5]; extern ModeItem unk_50E0E4[3];    /* mode 0 */
extern ModeDef unk_50E270; extern ModeGoal unk_50E1D8[5]; extern ModeItem unk_50E23C[3];    /* mode 1 */
extern ModeDef unk_50E3E8; extern ModeGoal unk_50E330[5]; extern ModeItem unk_50E398[5];    /* mode 2 */
extern ModeDef unk_50E6F0; extern ModeGoal unk_50E618[9]; extern ModeItem unk_50E6CC[2];    /* mode 3 */
extern ModeDef unk_50E558; extern ModeGoal unk_50E4A8[7]; extern ModeItem unk_50E534[2];    /* mode 4 */
extern ModeDef unk_50E870; extern ModeGoal unk_50E7B0[8]; extern ModeItem unk_50E850[2];    /* mode 5 */
extern ModeDef unk_50EC10; extern ModeGoal unk_50EB50[8]; extern ModeItem unk_50EBF0[2];    /* mode 6 */
extern ModeDef unk_50ED70; extern ModeGoal unk_50ECD0[8];    /* mode 7 */
extern ModeDef unk_50EED0; extern ModeGoal unk_50EE30[8];    /* mode 8 */
extern ModeDef unk_50F250; extern ModeGoal unk_50F178[9]; extern ModeItem unk_50F22C[2];    /* mode 9 */
extern ModeDef unk_50F428; extern ModeGoal unk_50F310[9]; extern ModeItem unk_50F3C8[6];    /* mode 10 */
extern ModeDef unk_50F0B8; extern ModeGoal unk_50EF90[9]; extern ModeItem unk_50F048[7];    /* mode 11 */
extern ModeDef unk_50F818; extern ModeGoal unk_50F4E8[7]; extern ModeItem unk_50F698[6];    /* mode 12 */
extern ModeDef unk_50F8D8; extern ModeGoal unk_50F608[7]; extern ModeItem unk_50F7A8[7];    /* mode 13 */
extern ModeDef unk_50F998; extern ModeGoal unk_50F578[7]; extern ModeItem unk_50F6F8[11];    /* mode 14 */
extern ModeDef unk_50FC08; extern ModeGoal unk_50FA68[7]; extern ModeItem unk_50FAF8[17];    /* mode 15 */
extern ModeDef unk_50FDF8; extern ModeGoal unk_50FCC8[7]; extern ModeItem unk_50FD58[10];    /* mode 16 */
extern ModeDef unk_510108; extern ModeGoal unk_510038[7]; extern ModeItem unk_5100C8[4];    /* mode 17 */
extern ModeDef unk_510430; extern ModeGoal unk_510358[9]; extern ModeItem unk_51040C[2];    /* mode 18 */
extern ModeDef unk_5106B8; extern ModeGoal unk_510640[6]; extern ModeItem unk_510530[17];    /* mode 19 */
extern ModeDef unk_510278; extern ModeGoal unk_5101C8[7]; extern ModeItem unk_510254[2];    /* mode 20 */
extern ModeDef unk_511BD0; extern ModeGoal unk_511B58[6]; extern ModeItem unk_511AC8[9];    /* challenge 21 */
extern ModeDef unk_511DC0; extern ModeGoal unk_511D30[7]; extern ModeItem unk_511C90[10];    /* challenge 22 */
extern ModeDef unk_511F78; extern ModeGoal unk_511F00[6]; extern ModeItem unk_511E80[8];    /* challenge 23 */
extern ModeDef unk_511640; extern ModeGoal unk_511588[9]; extern ModeItem unk_5114E8[10];    /* challenge 24 */
extern ModeDef unk_511818; extern ModeGoal unk_5117A0[6]; extern ModeItem unk_511700[10];    /* challenge 25 */
extern ModeDef unk_511A08; extern ModeGoal unk_511978[7]; extern ModeItem unk_5118D8[10];    /* challenge 26 */
extern ModeDef unk_512558; extern ModeGoal unk_512490[10]; extern ModeItem unk_512420[7];    /* challenge 27 */
extern ModeDef unk_512168; extern ModeGoal unk_5120D8[7]; extern ModeItem unk_512038[10];    /* challenge 28 */
extern ModeDef unk_513378; extern ModeGoal unk_513300[6]; extern ModeItem unk_513240[12];    /* challenge 29 */
extern ModeDef unk_510A68; extern ModeGoal unk_5109D8[7]; extern ModeItem unk_510968[7];    /* challenge 30 */
extern ModeDef unk_510C80; extern ModeGoal unk_510BC8[9]; extern ModeItem unk_510B28[10];    /* challenge 31 */
extern ModeDef unk_510E50; extern ModeGoal unk_510DC0[7]; extern ModeItem unk_510D40[8];    /* challenge 32 */
extern ModeDef unk_512710; extern ModeGoal unk_512698[6]; extern ModeItem unk_512618[8];    /* challenge 33 */
extern ModeDef unk_5128D8; extern ModeGoal unk_512860[6]; extern ModeItem unk_5127D0[9];    /* challenge 34 */
extern ModeDef unk_512A80; extern ModeGoal unk_512A18[5]; extern ModeItem unk_512998[8];    /* challenge 35 */
extern ModeDef unk_513180; extern ModeGoal unk_513108[6]; extern ModeItem unk_513078[9];    /* challenge 36 */
extern ModeDef unk_512360; extern ModeGoal unk_5122E8[6]; extern ModeItem unk_512228[12];    /* challenge 37 */
extern ModeDef unk_513560; extern ModeGoal unk_5134E8[6]; extern ModeItem unk_513438[11];    /* challenge 38 */
extern ModeDef unk_511020; extern ModeGoal unk_510F90[7]; extern ModeItem unk_510F10[8];    /* challenge 39 */
extern ModeDef unk_511210; extern ModeGoal unk_511180[7]; extern ModeItem unk_5110E0[10];    /* challenge 40 */
extern ModeDef unk_511428; extern ModeGoal unk_511370[9]; extern ModeItem unk_5112D0[10];    /* challenge 41 */
extern ModeDef unk_512C70; extern ModeGoal unk_512BE0[7]; extern ModeItem unk_512B40[10];    /* challenge 42 */
extern ModeDef unk_512DF0; extern ModeGoal unk_512D60[7]; extern ModeItem unk_512D2C[3];    /* challenge 43 */
extern ModeDef unk_512FB8; extern ModeGoal unk_512F50[5]; extern ModeItem unk_512EB0[10];    /* challenge 44 */
extern ModeDef unk_513700; extern ModeGoal unk_513670[7]; extern ModeItem unk_513620[5];    /* challenge 45 */
extern ModeDef unk_5138C8; extern ModeGoal unk_513850[6]; extern ModeItem unk_5137C0[9];    /* challenge 46 */
extern ModeDef unk_513AA0; extern ModeGoal unk_513A28[6]; extern ModeItem unk_513988[10];    /* challenge 47 */

/* ChrType.sounds of dword_53A3C8 */
extern ChrSounds unk_537408, unk_537448, unk_537508, unk_537548, unk_5375C8, unk_537608, unk_5376C8, unk_537708, unk_537788, unk_5377C8, unk_537808,
    unk_537888, unk_537A48, unk_537A88, unk_537AC8, unk_537BC8, unk_537C48, unk_537D48, unk_537DC8, unk_537E48, unk_537F08, unk_538048, unk_5380C8,
    unk_538188, unk_538288, unk_5382C8, unk_538308, unk_538388, unk_5383C8, unk_538408, unk_538448, unk_538488, unk_5384C8, unk_538588, unk_538608,
    unk_538648, unk_538688, unk_5386C8, unk_538708, unk_538748, unk_538788, unk_5388C8, unk_538908, unk_538A08, unk_538A48, unk_538AC8, unk_538B08,
    unk_538B88, unk_538C08, unk_538C88, unk_538D08, unk_538DC8, unk_538E08, unk_538E48, unk_538EC8, unk_538F08, unk_538F48, unk_539008, unk_539048,
    unk_539088, unk_5390C8, unk_539108, unk_539148, unk_539188, unk_539208, unk_539288, unk_5392C8, unk_539348, unk_539388, unk_539408, unk_539448,
    unk_539488, unk_5394C8, unk_539508, unk_539548, unk_539588, unk_5395C8, unk_539608, unk_539648, unk_539688, unk_5396C8, unk_539708, unk_539748,
    unk_539788, unk_5397C8, unk_539808, unk_539848, unk_539888, unk_5398C8, unk_539908, unk_539948, unk_539988, unk_5399C8, unk_539A08, unk_539A48,
    unk_539A88, unk_539AC8, unk_539B48, unk_539B88, unk_539BC8, unk_539C08, unk_539C48, unk_539C88, unk_539CC8, unk_539D08, unk_539D48, unk_539D88,
    unk_539DC8, unk_539E08, unk_539E48, unk_539E88, unk_539EC8, unk_539F08, unk_539F48, unk_539F88, unk_539FC8, unk_53A008, unk_53A048, unk_53A088,
    unk_53A0C8, unk_53A108, unk_53A148, unk_53A188, unk_53A1C8, unk_53A208, unk_53A248, unk_53A288, unk_53A308, unk_53A348, unk_53A388;
/* the same between them. No code and no pointer names these 59: that each is a record of its own rests on its place and its form only */
extern ChrSounds unk_537488, unk_5374C8, unk_537588, unk_537648, unk_537688, unk_537748, unk_537848, unk_5378C8, unk_537908, unk_537948, unk_537988,
    unk_5379C8, unk_537A08, unk_537B08, unk_537B48, unk_537B88, unk_537C08, unk_537C88, unk_537CC8, unk_537D08, unk_537D88, unk_537E08, unk_537E88,
    unk_537EC8, unk_537F48, unk_537F88, unk_537FC8, unk_538008, unk_538088, unk_538108, unk_538148, unk_5381C8, unk_538208, unk_538248, unk_538348,
    unk_538508, unk_538548, unk_5385C8, unk_5387C8, unk_538808, unk_538848, unk_538888, unk_538948, unk_538988, unk_5389C8, unk_538A88, unk_538B48,
    unk_538BC8, unk_538C48, unk_538CC8, unk_538D48, unk_538D88, unk_538E88, unk_538F88, unk_538FC8, unk_5391C8, unk_539248, unk_539308, unk_5393C8;

/* the texts and effects of the scenes of dword_51FF00 and dword_520040 */
extern Subtitle unk_51D380[15], unk_51D4E8[24], unk_51D728[20], unk_51D908[14], unk_51DA58[8], unk_51DB18[16], unk_51DC98[21], unk_51DE90[3],
    unk_51DED8[14], unk_51E028[16], unk_51E1A8[6], unk_51E238[12], unk_51E358[2], unk_51E388[20], unk_51E568[3], unk_51E5B0[10], unk_51E6A0[5],
    unk_51E718[12], unk_51E838[6], unk_51E8C8[11], unk_51E9D0[9], unk_51EAA8[3], unk_51EAF0[36], unk_51EE50[10], unk_51EF40[5], unk_51EFB8[7],
    unk_51F060[7], unk_51F108[5], unk_51F180[2], unk_51F1B0[4], unk_51F210[5], unk_51F288[14], unk_51F3D8[9], unk_51F4B0[1], unk_51F4C8[17],
    unk_51F660[10], unk_51F750[16], unk_51F8D0[7], unk_51F978[4], unk_51F9D8[25];
extern CutsceneEffect unk_51C3D8[2], unk_51C478[3], unk_51C568[3], unk_51C658[1], unk_51C6A8[4], unk_51C7E8[1], unk_51C838[5], unk_51C9C8[3],
    unk_51CAB8[3], unk_51CBA8[5], unk_51CD38[5], unk_51CEC8[1], unk_51CF18[1], unk_51CF68[3], unk_51D080[2], unk_51D1F0[5];

/* four setups that no stage has, and what the first leads to; the numbers in them fit the lists */
extern LevelSetup unk_502B80, unk_504FA8, unk_5075E8, unk_508690;
extern PickupSetup unk_500C38[79];
extern StartSetup unk_502760[33], unk_508640[1];

/* the two fonts of g_fonts that have letters: Font.wide, glyphs, kerning (13 x 13) */
extern WideGlyph unk_4C84A8[24], unk_4C8868[24];
extern Glyph unk_4C9150[96], unk_4C9878[96];
extern int unk_4C95D0[169], unk_4C9CF8[169];
/* TileShape.cells of dword_529510, all layers of a shape: width x depth x height */
extern int unk_528EA8[2], unk_528EB0[1], unk_528EB4[4], unk_528EC4[4], unk_528ED4[6], unk_528EEC[4], unk_528EFC[1], unk_528F00[18], unk_528F48[1],
    unk_528F4C[1], unk_528F50[3], unk_528F60[18], unk_528FA8[9], unk_528FD0[18], unk_529018[1], unk_52901C[2], unk_529024[9], unk_529048[1],
    unk_52904C[3], unk_529058[6], unk_529070[18], unk_5290B8[18], unk_529100[18], unk_529148[18], unk_529190[18], unk_5291D8[18], unk_529220[18],
    unk_529268[18], unk_5292B0[8], unk_5292D0[18], unk_529318[1], unk_529320[18], unk_529368[18], unk_5293B0[18], unk_5293F8[4], unk_529408[18],
    unk_529450[18], unk_529498[18], unk_5294E0[4], unk_5294F0[8];
/* MenuGroup.items of the menus of the map maker, src/m/itemMenus.c */
extern int unk_52DA08[11], unk_52DA34[4], unk_52DA44[5], unk_52DA58[6], unk_52DA70[7], unk_52DA8C[5], unk_52DAA0[5], unk_52DAB4[2], unk_52DABC[1],
    unk_52DB44[4], unk_52DB54[2], unk_52DB5C[6], unk_52DB74[6], unk_52DB8C[4], unk_52DB9C[4], unk_52DBAC[5], unk_52DBC0[3], unk_52DBCC[6],
    unk_52DBE4[4], unk_52DBF4[1], unk_52DBF8[1], unk_52DBFC[4], unk_52DC0C[1], unk_52DC10[6], unk_52DC28[2], unk_52DC30[3];
/* the solid shapes of the props, dword_51C088 in src/e/physbody.cpp */
extern Shape unk_51BB90[1], unk_51BBAC[1], unk_51BBC8[1], unk_51BBE4[1], unk_51BC00[2], unk_51BC38[2], unk_51BC70[2], unk_51BCA8[1], unk_51BCC4[1],
    unk_51BCE0[1], unk_51BD00[4], unk_51BD70[3], unk_51BDC4[1], unk_51BDE0[1], unk_51BDFC[2], unk_51BE34[1], unk_51BE50[1], unk_51BE6C[1],
    unk_51BE88[1], unk_51BEA8[8], unk_51BF88[3], unk_51BFDC[1], unk_51BFF8[1], unk_51C014[1], unk_51C030[2], unk_51C068[1];
/* WeaponMode.emitters and emitters2, -1 is the last */
extern int unk_4EEBD4[3], unk_4EEBE0[3], unk_4EEBFC[6], unk_4EEC14[6], unk_4EEC2C[4], unk_4EEC3C[3], unk_4EEC48[3], unk_4EEC54[5], unk_4EEC68[5],
    unk_4EEC7C[9], unk_4EECA0[4], unk_4EECB0[4], unk_4EECC8[4];
/* sounds of a hit by the surface, off_4DFA80 in src/d/projmove.cpp, 0 is the last */
extern int unk_4DF8A8[21], unk_4DF8FC[2], unk_4DF904[2], unk_4DF90C[15], unk_4DF948[2], unk_4DF950[2], unk_4DF958[2], unk_4DF960[2], unk_4DF968[2],
    unk_4DF970[2], unk_4DF978[2], unk_4DF980[2], unk_4DF988[4], unk_4DF998[2], unk_4DF9A0[3], unk_4DF9AC[2], unk_4DF9B4[2], unk_4DF9BC[2],
    unk_4DF9C4[2], unk_4DF9CC[2], unk_4DF9D4[2], unk_4DF9DC[2], unk_4DF9E4[2], unk_4DF9EC[2], unk_4DF9F4[2], unk_4DF9FC[2], unk_4DFA04[2],
    unk_4DFA0C[15], unk_4DFA48[2], unk_4DFA50[2], unk_4DFA58[2], unk_4DFA60[2], unk_4DFA68[2], unk_4DFA70[2], unk_4DFA78[2];
/* RagdollDef.partOfNode and parent, src/h/ragdoll.c */
extern int unk_53F7B8[19], unk_53F808[19], unk_53F858[19], unk_53F8A8[19], unk_53F8F8[19], unk_53F944[15], unk_53F980[19], unk_53F9D0[19],
    unk_53FA1C[15];

/* programs for the shaders that lie between those of src/a/effects.c and that nobody uses: vertex programs, the first word holds the number of instructions, and D3DPIXELSHADERDEFs */
extern int unk_4B9420[60], unk_4B9D70[97], unk_4BA0A0[105], unk_4BA4D0[85], unk_4BA8D0[97], unk_4BB4D0[60], unk_4BB5C0[65], unk_4BB6C8[60],
    unk_4BB7B8[65], unk_4BB8C0[60], unk_4BBAA0[60];
#endif
