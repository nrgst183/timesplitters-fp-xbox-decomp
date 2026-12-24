#ifndef LOCKON_H
#define LOCKON_H
/* the machine whose view locks on to its targets: src/i/props21.c (0x21C900), drawn in src/e/lockView.c */

/* the weapon of its camera: what it has aimed at, and for how long */
typedef struct LockOn {
    int   state;                /* 0x00 0 nothing, 1 something is in front, 2 locked */
    float time;                 /* 0x04 seconds */
    unsigned int target;        /* 0x08 id of the prop */
} LockOn;
extern LockOn *off_509048;
extern float flt_75C0FC, dword_75C100;                      /* yaw and pitch of the view, degrees */
extern int   dword_78D000;                                  /* noise over all of it */
#endif
