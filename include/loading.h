#ifndef LOADING_H
#define LOADING_H
/* files that come with the level: src/b/stage.c, src/a/tex.c. */
struct TexRef;
struct XbtHeader;
void  sub_18A30(struct XbtHeader *file, struct TexRef *ref, int *out);
int   gameIsPaused(void);

int sub_3C230(char *name);
void sub_30280(char *name, int canSkip);
int sub_61CA0(void);
int sub_61CB0(int id);
char *sub_62FB0(char *path);
void sub_639E0(char *name, void *data);
int gameFlag20(void);
void sub_1553E0(int a, int b, int c, int d);
#endif
