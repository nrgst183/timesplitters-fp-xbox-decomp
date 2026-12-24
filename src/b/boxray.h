#ifndef BOXRAY_H
#define BOXRAY_H
/* a line ready for the test against boxes and faces, filled by sub_47B30 */
typedef struct BoxRay {
    Vec3  from, dir;
    Vec3  inv;                  /* 0x18 1 / dir, 0 where dir is 0 */
    float limit;                /* 0x24 the length up to which a hit counts, in units of dir */
} BoxRay;

void sub_47B30(BoxRay *ray, Vec3 *from, Vec3 *dir, float limit);
int  sub_47BD0(BoxRay *ray, Vec3 *box);
int  sub_47D50(BoxRay *ray, void *vertices, PartFaces *faces, Vec3 *origin, int packed, Face *face, int oneSided, Vec3 *pos, Vec3 *normal);
#endif
