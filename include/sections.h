#ifndef SECTIONS_H
#define SECTIONS_H
#include "level.h"
#include "editor.h"
/* the sections of a mission: what the players have to reach in each, src/h/mapScript.c */

/* what the player has to do for a condition: an entry of the list for one section, 12 bytes */
typedef struct ScriptTarget {
    Prop *prop;                 /* 0x00 from propFindByName */
    EditorAction *action;       /* 0x04 */
    int   index;                /* 0x08 of the action */
} ScriptTarget;
typedef struct ScriptTargets { ScriptTarget *list; int count; int unk08; } ScriptTargets;

/* a condition or a result while the mission runs, 36 bytes */
typedef struct ScriptState {
    int   action;               /* 0x00 index of its EditorAction, -1 none */
    int   type;                 /* 0x04 EditorAction.type */
    int   index;                /* 0x08 EditorAction.group, or the record made for that group */
    unsigned char flags;        /* 0x0C 0x10 done, 0x20: not shown(?) */
    int (*run)();               /* 0x10 */
    union {                     /* 0x14 */
        unsigned int prop;      /* id */
        int   value;
        char *text;
    };
    int   state;                /* 0x18 5 at first */
    int   time;                 /* 0x1C */
    int   unk20;                /* 0x20 set to 1 when it is done */
} ScriptState;
ASSERT_SIZE(ScriptState, 36);

/* tiles that somebody has to go to */
typedef struct ScriptArea {
    int   group;                /* 0x00 */
    int   count;                /* 0x04 */
    int   node[10];             /* 0x08 path nodes */
    int   inside[10];           /* 0x30 */
} ScriptArea;
ASSERT_SIZE(ScriptArea, 88);

ScriptState *sub_3383A0(int action);            /* the condition made from that action, 0: none */
ScriptArea *sub_3397F0(int i);
int  sub_3384F0(int type, Pickup **list, int all, int kind);    /* the pick-ups of a type, how many */
int  sub_2F7990(int item);                      /* the kind of pick-up that an item of the editor is */
ScriptTargets *sub_33ADE0(int section);         /* 0: none */
int  sub_33B000(ScriptTarget *target);          /* is it done? */
void sub_33B040(int section);                   /* carries out its results */
int  sub_33B650(int *nodes, Vec3 *points, Prop **props, int max);   /* the targets of the current section that are left, how many; max is not read */
char *sub_33C4F0(int which, int section);       /* a text about it, -1: the current one */
int  sub_33C050(Prop *user);
void sub_33C670(Prop *prop);
/* the next three: LevelSetup.tick by kind of game (sub_240590). The first two declared in src/j/mapSetup.c instead: sub_240590 loses its match */
void sub_33CC90(void);
void sub_33CCA0(void);
void sub_33D1B0(void);
void sub_33F730(void);
int  sub_33F980(void);                          /* is the current one done? */
void sub_33FD90(LevelSetup *level);
#endif
