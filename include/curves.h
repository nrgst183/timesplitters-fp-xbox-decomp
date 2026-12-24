#ifndef CURVES_H
#define CURVES_H
/* turns of matrices and curves through four points: src/e/matturn.c, src/e/curves.c. Needs types.h. A header of its own, so that the number of declarations in
   the large ones stays */
void  sub_152B50(void *matrix, Vec3 *up);
void  sub_152CF0(void *matrix, Vec3 *side, Vec3 *up);
void  sub_152EC0(float *m, Vec3 *up);
void  sub_153DA0(Vec3 *dir, float angle, float away);
void  sub_154030(Vec3 *out, float t, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d);       /* a point of a curve */
float sub_154170(Vec3 *dir, float t, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d);       /* its direction and length */
float sub_154300(float t, float a, float b, float c, float d);
void  sub_1543A0(float *out, float t, float *a, float *b, float *c, float *d);
void  sub_154570(Vec3 *out, float t, Vec3 *pa, Vec3 *pb, Vec3 *pc, Vec3 *pd);   /* the same for angles */
float mathWrapStep(float a, float b, float step, float lo, float hi);

void matLookAlong(float *m, float eyeX, float eyeY, float eyeZ, float dirX, float dirY, float dirZ, float upX, float upY, float upZ);
void matFromAxes(float *m, Vec3 *x, Vec3 *y, Vec3 *z);         /* src/e/matrix.c */
void matScaleColumns(float *m, float x, float y, float z);
#endif
