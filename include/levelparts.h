/* records that a LevelSetup has lists of, LevelSetup.areas and 0x9C. Not in level.h, as weather.h */
#ifndef LEVELPARTS_H
#define LEVELPARTS_H
#include "types.h"

/* areas of a level that belong together, 88 bytes; the names are guesses */
typedef struct AreaGroup {
    int   name;                 /* 0x00 */
    int   count;                /* 0x04 */
    int   area[20];             /* 0x08 < 0: another group, -1 - its number */
} AreaGroup;
ASSERT_SIZE(AreaGroup, 88);

typedef struct AlarmSetup { int id, filter; float seconds; int alarms, setOffBy, flags; } AlarmSetup;  /* an alarm of a level, 0x9C of LevelSetup: sub_25F9C0 makes an AlarmState of it. Was SlotSrc */
ASSERT_SIZE(AlarmSetup, 24);
#endif
