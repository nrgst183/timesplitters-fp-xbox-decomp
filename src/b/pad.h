#ifndef PAD_H
#define PAD_H
/* state of a controller; pad.c and src/f/padState.c */
typedef struct Pad {            /* 60 bytes */
    float unk00;                /* 0.25 by default */
    int present;                /* 0x04 */
    int unk08;
    int unk0C;
    int buttons;                /* 0x10 */
    int buttonsPressed;         /* 0x14 */
    int axis[7];                /* 0x18 0-255, 128 = centred */
    int unk34;
    int consumed;               /* 0x38 buttons masked out by padConsume */
} Pad;
ASSERT_SIZE(Pad, 60);

int  padSetDisabled(int disabled);
int  padGetMapping(int player);
void padReset(Pad *pad);
void padSetMapping(int player, int pad);
int  sub_42F90(void);
void sub_18FEB0(void);
void sub_18FF70(Pad *pad, int index);
void sub_190340(void);

#endif
