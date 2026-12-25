/* The colour of an object of the edited map, dword_52CE00[EditorObject.type]. In a file of its own because of its address, 0x308AA0, far from src/m/editorObjects.c. */
#include "editor.h"

/* the item whose colour is looked for in dword_52CE00 below; which of the 80 it is: its place, 0x52563C */
#define COLOUR_ITEM 9

int sub_308AA0(int i) { return word_524F58[COLOUR_ITEM].unk04 == dword_52CE00[i]; }

void sub_308AC0(EditorObject *obj)
{
    int i;

    for (i = 0; i < 50; i++) {
        if (word_524F58[COLOUR_ITEM].unk04 == dword_52CE00[i]) {
            obj->type = i;
            return;
        }
    }
}

int editorObjectColour(int i) { return dword_52CE00[dword_7844A8->objects[i].type]; }
