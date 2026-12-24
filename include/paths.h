#ifndef PATHS_H
#define PATHS_H
/* ways from node to node: src/c/pathnode.c, src/e/chrwalk.c. Needs level.h */
int   sub_9B540(int from, int to, short *out, int max);
int   sub_9BAE0(int from, int to, short *out, int max);
int   sub_9BEF0(Vec3 *pos, float range, int max, int *out);
int   sub_9C320(Vec3 *pos, int count, int *nearest);
void  sub_15AB80(Prop *prop, int fresh);
void  sub_15AF30(Prop *prop);
void  sub_15D1F0(void);

PathNode *pathGetNode(int node);
#endif
