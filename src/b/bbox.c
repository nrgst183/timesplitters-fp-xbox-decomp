/* axis-aligned box tests from three different modules */
#include "contact.h"

int sub_4A210(MovingBall *ball, Vec3 *box)
{
    if (box[0].x > ball->box[1].x || ball->box[0].x > box[1].x || box[0].y > ball->box[1].y || ball->box[0].y > box[1].y ||
        box[0].z > ball->box[1].z || ball->box[0].z > box[1].z)
        return 0;
    return 1;
}

int sub_4C3E0(TurnedBox *turned, Vec3 *box)
{
    if (box[0].x > turned->box[1].x || turned->box[0].x > box[1].x || box[0].y > turned->box[1].y || turned->box[0].y > box[1].y ||
        box[0].z > turned->box[1].z || turned->box[0].z > box[1].z)
        return 0;
    return 1;
}

int sub_524F0(Capsule *capsule, Vec3 *box)
{
    if (box[0].x > capsule->max.x || capsule->min.x > box[1].x || box[0].y > capsule->max.y || capsule->min.y > box[1].y ||
        box[0].z > capsule->max.z || !(box[1].z >= capsule->min.z))
        return 0;
    return 1;
}

int pointInBox(float *p, float *min, float *max)
{
    return p[0] >= min[0] && p[0] <= max[0] && p[1] >= min[1] && p[1] <= max[1] &&
           p[2] >= min[2] && p[2] <= max[2];
}
