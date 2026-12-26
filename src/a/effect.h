#ifndef A_EFFECT_H
#define A_EFFECT_H
typedef struct Effect {         /* 16 bytes, table at 0x476270; the functions are in effects.c */
    int  (*passes)(void);       /* how often to draw */
    void (*begin)(int pass);
    void (*end)(void);
    int  unk0C;                 /* parts of the last step of the pixel shader that it does for itself: sub_22560 */
} Effect;
extern const Effect unk_476270[];
#endif
