#ifndef L_SPINNER_H
#define L_SPINNER_H
/* what turns in the title sequence, src/l/spinner.c */
#include "title.h"

void sub_2DA830(SpinBand *band, float radius, int numRows, int numColumns, float bottom, float height, float scale, int texture,
                float v0, float v1, float u0, float u1, int turned, int mirror, unsigned int colour);
void sub_2DAB30(SpinBand *band, float dt);
void sub_2DAB80(SpinBand *band, float *view, float *offset);
void sub_2DAD90(SpinPanel *panel, float radius, int numColumns, int numRows, float bottom, float height, float left, float width,
                float u0, float u1, float v0, float v1, float speed, SpinPictures *pictures);
void sub_2DAF90(SpinPanel *panel, float dt);
void sub_2DB010(SpinPanel *panel, float *view, float turn, float unused, float *offset);
#endif
