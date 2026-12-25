/* The weather of a level. A header of its own: with the type in level.h sub_85920 has other code. */
#ifndef WEATHER_H
#define WEATHER_H
#include "types.h"

typedef struct WeatherDef { /* 40 bytes, the step of the loop in sub_119960; lists in LevelSetup.weather */
    int   type;             /* 1 rain, 2 rain with splashes, 3 snow, 5 other (docs/REFERENCES.md) */
    int   unk04[9];
} WeatherDef;
ASSERT_SIZE(WeatherDef, 40);

void weatherSetDefs(int count, WeatherDef *defs);           /* count 0: one without weather */
#endif
