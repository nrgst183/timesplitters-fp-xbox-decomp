/* the directory browser as a menu: the list of the maps and players on the server */
#include "front.h"
#include "menu.h"
#include "text.h"
#include "draw.h"
#include "dirBrowser.h"
#include "panels.h"
#include "menucalls.h"

extern int   dword_78A120;                      /* what the browser does now */
extern float dword_78AEB4;

void sub_2DB5C0(int entry), sub_1958B0(Menu *menu), sub_2CF720(void);
int sub_1B2830(int entry);

/* an entry was chosen: a directory is opened, a map that is not the player's own is fetched */
void sub_2CF6C0(Menu *menu)
{
    DirLevel *level = sub_2DB830();
    int item = menu->item;

    if (level->entry[item].type == 0) {
        sub_2DB510(item);
        return;
    }
    if (level->entry[item].type == 2) {
        sub_2DB5C0(item);
        return;
    }
    if (!(level->entry[item].flags & 1)) {
        sub_1B2830(item);
        frontGoto(menu, 27);
    }
}

/* follows the browser, and draws the list with its arrows */
void sub_2CF740(Menu *menu)
{
    int up = 0;
    int down = 0;

    menu->flags &= ~0x4000000;
    if (dword_78A120 == 2) {
        char *title = menu->title;

        menu->item = sub_2DB870();
        sub_74460(menu, menu->item, 0);
        menu->flags |= 0x4000000;
        menu->title = sub_3D7B0(2601);
        sub_1958B0(menu);
        menu->title = title;
    } else if (dword_78A120 == 3) {
        menu->item = 0;
        sub_2DB850(0);
        sub_74460(menu, menu->item, 0);
    } else if (dword_78A120 == 4) {
        menu->item = sub_2DB870();
        sub_74460(menu, menu->item, 0);
    } else {
        sub_2DB850(menu->item);
    }
    dword_78A120 = sub_2DB880((float *)&dword_78AEB4);
    if (!sub_2DB450()) {
        int more;

        sub_1A010((int)(menu->unkA8 + 5.0f), (int)(menu->unkAC + 5.0f), (int)(menu->unkA8 + menu->unkB0 - 5.0f), (int)(menu->unkB4 + menu->unkAC - 8.0f));
        more = sub_2DCBC0((int)menu->unkA8, (int)menu->unkAC, (int)menu->unkB0, 250, (int)menu->unkB4, menu->alpha);
        if (more) {
            if (more & 1)
                up = 1;
            if (more & 2)
                down = 1;
            sub_73E40(menu, &menu->unkE4, up, down);
        }
    }
}

/* the lines of the list */
void sub_2CF8E0(Menu *menu)
{
    DirLevel *level = sub_2DB830();
    int i;

    sub_75B70(0x28000, 0, 92.0f, sub_2CF6C0, sub_2CF720);
    sub_780E0(43.0f, 0);
    for (i = 0; i < level->count; i++)
        sub_79D60(level->entry[i].name, i, 0x4000, 5.0f, 0, 0);
    sub_781A0();
    sub_70F40(menu);
    menu->unk64 = 11.0f;
    sub_77140(dword_7BB1E8);
    sub_75E70();
}
