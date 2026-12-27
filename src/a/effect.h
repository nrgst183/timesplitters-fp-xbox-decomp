#ifndef A_EFFECT_H
#define A_EFFECT_H
typedef struct Effect {         /* 16 bytes, table at 0x476270; the functions are in effects.c */
    int  (*passes)(void);       /* how often to draw */
    void (*begin)(int pass);
    void (*end)(void);
    int  unk0C;                 /* parts of the last step of the pixel shader that it does for itself: sub_22560 */
} Effect;
extern const Effect unk_476270[];
/* a cube texture that the game makes itself: the header of D3D, then what sub_2D420 notes behind it. The type and its names are a guess; shown are 28 bytes and the two shorts at 0x18 and 0x1A */
typedef struct CubeTexture { int header[6]; unsigned short edge, format; } CubeTexture;
extern CubeTexture dword_6654E8;
#endif
