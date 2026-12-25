/* what the cut-scenes show beside the picture: src/b/cutscene.c, src/j/anim25.c */
#ifndef SCENELISTS_H
#define SCENELISTS_H
#include "level.h"

typedef struct Subtitle {
    float start, length;        /* 0x00 frames(?), as Clock.unk08 */
    unsigned int colour, shadow;        /* 0x08 */
    int   text;                 /* 0x10 */
    int   flags;                /* 0x14 1 it scrolls */
} Subtitle;
ASSERT_SIZE(Subtitle, 24);

/* the texts and effects of one cut-scene */
typedef struct SceneList {
    Subtitle *texts;            /* 0x00 */
    int   numTexts;
    CutsceneEffect *effects;    /* 0x08 */
    int   numEffects;
} SceneList;
ASSERT_SIZE(SceneList, 16);
#endif
