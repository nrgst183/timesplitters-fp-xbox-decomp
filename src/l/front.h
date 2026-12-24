#ifndef L_FRONT_H
#define L_FRONT_H
#include "menu.h"
#include "sound.h"





extern int dword_78AD38, dword_78AD40;
extern int   dword_78AEA8;


static __inline void playSound(int id)
{
    SoundRequest s;
    sub_45390(&s);
    s.id = id;
    sub_45820(&s);
}
#endif
