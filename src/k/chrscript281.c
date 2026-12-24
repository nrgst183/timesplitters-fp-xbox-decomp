/* 0x281FE0, a character that stands 4.3 above its path node and strikes at whoever comes near (a guess) */
#include "../j/chrscript.h"
#include "model.h"
#include "scenes.h"
#include "level.h"
#include "paths.h"

void sub_11EFF0(Vec3 *pos);

void sub_281FE0(Prop *prop)
{
    Chr *chr = prop->chr;
    PathNode *node;
    scriptUpdate(chr);
    node = pathGetNode(chr->node);
    if (!chr->target)
        return;
    switch (chr->state) {
    case 0:
        if (sub_15B240(prop)) {
            Vec3 pos;
            sub_5F460(prop, 314, 0.0f, 1.0f);
            scriptSetState(chr, 1);
            pos.x = prop->pos.x;
            pos.z = prop->pos.z;
            pos.y = node->pos.y + 4.3f - 0.2f;
            sub_11EFF0(&pos);
        }
        break;
    case 1:
        prop->flags |= 1;
        prop->pos.y = node->pos.y + 4.3f;
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, 313, 0.33f, 1.0f);
            scriptSetState(chr, 2);
        } else if (!modelIsPlaying(prop, 314))
            sub_5F460(prop, 314, 0.33f, 1.0f);
        break;
    case 2:
        prop->pos.y = node->pos.y + 4.3f;
        if (!modelIsPlaying(prop, 313))
            sub_5F460(prop, 313, 0.33f, 1.0f);
        else {
            float dz = prop->pos.z - chr->target->pos.z;
            float dx = prop->pos.x - chr->target->pos.x;
            if (dx * dx + dz * dz < 25.0f) {
                sub_5F460(prop, 312, 0.33f, 1.0f);
                scriptSetState(chr, 3);
            }
        }
        break;
    case 3:
        prop->pos.y = node->pos.y + 4.3f;
        if (!modelIsPlaying(prop, 312))
            sub_5F460(prop, 312, 0.33f, 1.0f);
        else if (sub_59DB0(prop, 312)) {
            sub_5F460(prop, 313, 0.33f, 1.0f);
            scriptSetState(chr, 2);
        }
        break;
    }
    sub_160F80(prop, 0, 0);
    sub_160F80(prop, 1, 0);
}
