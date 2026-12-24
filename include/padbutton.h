#ifndef PADBUTTON_H
#define PADBUTTON_H
/* the buttons of the pad that menus show. Not in menu.h: 0x328D20 depends on the declarations in sight */
typedef struct PadButton { int mask, button; char *name; } PadButton;     /* 12 bytes */
extern PadButton dword_4C8478[4];
#endif
