/* The model of an object of the edited map, dword_52CE00[EditorObject.type]. In a file of its own because of its address, 0x308AA0, far from src/m/editorObjects.c. */
#include "editor.h"

extern int   dword_525640;              /* model of the player: a guess */

int sub_308AA0(int i) { return dword_525640 == dword_52CE00[i]; }

void sub_308AC0(EditorObject *obj)
{
    int i;

    for (i = 0; i < 50; i++) {
        if (dword_525640 == dword_52CE00[i]) {
            obj->type = i;
            return;
        }
    }
}

int editorObjectModel(int i) { return dword_52CE00[dword_7844A8->objects[i].type]; }
