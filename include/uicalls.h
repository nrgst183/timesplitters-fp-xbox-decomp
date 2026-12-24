#ifndef UICALLS_H
#define UICALLS_H
/* text, fading, counts of friends and names of game modes, called from the screens of several areas. Needs actors.h and menu.h.
   A header of its own, so that the number of declarations in the large ones stays */
void  textSizeInt(int *outW, int *outH, char *text);
void  textScaleX(float s);
float sub_40F30(char *text, float width);                   /* height of a text broken into lines (guess) */
void  sub_40370(char *dst, char *src, int button);
float sub_560E0(int a, float b);
float sub_56120(int a, float b);
int   texGetWidth(int texture);
int   texGetHeight(int texture);
int   sub_2FB90(int slot, int player);
int   sub_38D10(int player, int fresh);
int   sub_38E90(int fresh, int unseen);
int   sub_396B0(int player, int fresh);
int   sub_73E10(void *menu, int i);
int   sub_76510(struct Menu *menu, int i);
int   sub_2305B0(void);
int   sub_230630(void);
void  sub_22D110(char **a, char **b, int n);

int sub_3FA80(int v);
void sub_40B60(char *text, char *out, float width);
void sub_70DB0(int a);
void sub_74F70(void);
int menuGetSelectedValue(struct Menu *page, int id);
void sub_7A7B0(struct Menu *menu);
struct Menu *sub_7D090(struct Menu *parent, char *text, int max, float width, int *value, int flags, void *done, void *cancel);
int sub_70D10(void *item, int state);
void sub_42D10(int button, char *text);
void sub_814B0(float value, int x, int y, int width, int height, unsigned int frame, unsigned int colour0, unsigned int colour1, int fromRight);
void sub_36CEA0(int value);
void sub_371840(int a, int b);
void sub_1446A0(float seconds, void (*end)(void), void (*tick)(int seconds));
int sub_664E0(int medal, float alpha);
void sub_656A0(char *dst, int place, int other, int kind);
int sub_2E4B80(int player);
float sub_2E6430(float size);

float sub_409D0(char *text, float width, int grow);

/* src/d/hud.c: how much health is left; how light and how dark the two halves and their glow are */
struct Message;
void sub_13AB60(struct Message *message, float x, float y, float scale, unsigned int light, unsigned int dark, unsigned int glow, unsigned int glowDark);
#endif
