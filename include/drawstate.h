#ifndef DRAWSTATE_H
#define DRAWSTATE_H
#include "types.h"
#include "texture.h"
/* what the drawing of several areas shares: src/a, the overlays and sparks of src/d and src/h. A header of its own, so that the number of
   declarations in the large ones stays */

extern float dword_4C0464;                                  /* size of the picture */
extern int   dword_4E0D70, dword_4E0D74;                    /* textures a view or the glow is drawn into */
extern TexInfo *dword_55FB7C[4];                            /* the textures in use */
extern float dword_563058[8];                               /* scale and offset of the screen, src/a/flush.c */
extern float *dword_665268[30];                             /* matrices for the next draw: sub_99340 writes from [1] on as many as a skin needs, [21] seen; 30 is the room up to the next name */
extern int   dword_6B7AB0, dword_6B7AB4, dword_6B7AB8;      /* counts of what was drawn */
extern int   dword_6B7AF0;                                  /* frames */
extern void *dword_70AADC;                                  /* the ObjInst of all props, 512 bytes each */
extern int   dword_70AAE0;                                  /* how many lamps */
extern int   dword_7AD29C, dword_7AF31C;                    /* size of a cell of the picture, src/d/puff.c */
int sub_2A360(void);
/* functions of src/a/tex.c that other areas call. Seven names here or in texture.h also keep the match of sub_85920 in src/c/bg.c (see its remark) */
int  sub_18380(int file);
void sub_18790(int to, int from, int x, int y, int width, int height);
int  sub_18FF0(int primitive, int state, int count);
int  sub_19260(int data);
void sub_192A0(void *data);
int  sub_19C50(int a, int b);
int  sub_19D30(void);
#endif
