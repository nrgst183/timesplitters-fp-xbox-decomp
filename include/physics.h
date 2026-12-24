#ifndef PHYSICS_H
#define PHYSICS_H
#include "types.h"

/* Callbacks of a body, set by sub_165D50. The first is asked about a contact before it is resolved, not 0 = leave it
   (0x16DACA, 0x16DFB8). The second is told afterwards, with the speed (0x170AA0). */
typedef int  (*BodyCallback)(int body, struct Contact *contact, float friction, float speed, Vec3 *v, float impulse);
typedef void (*ContactCallback)(struct Prop *prop, struct Contact *contact, float speed);
typedef void (*JointCallback)(int joint, int bodyA, int bodyB);     /* set by sub_16B7C0: 0x16ACBB */

/* Rigid body, 512 bytes. Handles are 32-bit; the low 16 bits index dword_74C458. */
typedef struct Body {
    float unk000[32];
    float matrix[16];       /* 0x080 */
    float unk0C0[16];
    float rotation[4];      /* 0x100 quaternion */
    float force[3];         /* 0x110 added up by sub_16C630 */
    float torque[3];        /* 0x11C sub_16C6A0 */
    float unk128[3];        /* 0x128 */
    float unk134[3];        /* 0x134 */
    float pos[3];           /* 0x140 in the world */
    float velocity[3];      /* 0x14C */
    float lastPos[3];       /* 0x158 pos at the last tick, sub_1719E0 */
    float massCentre[3];    /* 0x164 relative to the prop */
    float centre[3];        /* 0x170 of its box */
    float unk17C[3];        /* 0x17C */
    float unk188[8];        /* 0x188 */
    float invMass;          /* 0x1A8 1 / mass, 0 = it is not moved: sub_170F90 */
    float unk1AC[3];
    float *unk1B8;          /* 0x1B8 a copy of force and torque, dbAlloc(24) in e/physbody.c */
    int   unk1BC;           /* 0x1BC frame, sub_167880 */
    int   flags;            /* 0x1C0 */
    int   unk1C4;           /* 0x1C4 */
    char  unk1C8;           /* 0x1C8 */
    unsigned char unk1C9;           /* 0x1C9 */
    char  unk1CA;           /* 0x1CA */
    char  unk1CB;
    unsigned char material; /* 0x1CC for sub_2561B0 */
    char  unk1CD;           /* 0x1CD */
    char  unk1CE[2];
    int   unk1D0;           /* 0x1D0 frame number, > 0 when set */
    int   soundTick;        /* 0x1D4 of its last sound(?), sub_172180 */
    float unk1D8;           /* 0x1D8 factor of the volume */
    int   unk1DC;
    float volume;           /* 0x1E0 of its rolling or sliding sound */
    int   unk1E4;           /* 0x1E4 own handle */
    BodyCallback unk1E8;    /* 0x1E8 */
    ContactCallback unk1EC; /* 0x1EC */
    int   unk1F0;
    struct Body *next;      /* 0x1F4 */
    struct Body *prevActive, *nextActive;   /* 0x1F8 list dword_7A20C8 */
} Body;

/* Joint between two bodies, 128 bytes, 93 of them */
typedef struct Joint {
    float anchor[2][4];     /* 0x00 */
    float axis[2][4];       /* 0x20 */
    float unk40, unk44;     /* 0x40 limits, -FLT_MAX and FLT_MAX by default */
    float rotation[4];      /* 0x48 quaternion */
    int   used;             /* 0x58 */
    float unk5C;            /* 0x5C 0.2 */
    float unk60;            /* 0x60 0.00001 */
    float unk64;            /* 0x64 */
    float unk68, unk6C;     /* 0x68 */
    int   bodyA, bodyB;     /* 0x70 */
    int   owner;            /* 0x78 */
    JointCallback unk7C;    /* 0x7C */
} Joint;

/* dword_74C458 is private to the physics module: `src/e/physbody.c` has `static Body *dword_74C458;` (sub_166060 needs it) */
#define BODY(h) (&dword_74C458[(h) & 0xFFFF])

/* Contact record, 56 bytes, 500 at dword_74C478. Filled by sub_1665F0; also handed to the callbacks set by sub_165D50. */
typedef struct Contact {
    Vec3  pos;                  /* 0x00 */
    Vec3  normal;               /* 0x0C */
    float unk18;
    float depth;                /* 0x1C */
    float bounce;               /* 0x20 of the materials, sub_1665F0 */
    struct Prop *a, *b;         /* 0x24 */
    short flags;                /* 0x2C */
    unsigned short kind;        /* 0x2E 0 static prop, 1 prop with a body, 3 character, 4, 5 */
    short part;                 /* 0x30 */
    struct Contact *next;       /* 0x34 */
} Contact;

/* what sub_88CA0 fills: the contacts of a ball that moves through the rooms */
typedef struct ContactQuery { Contact *first; char unk04, unk05; } ContactQuery;
int sub_88CA0(int room, Vec3 *pos, Vec3 *delta, float radius, int, ContactQuery *query, int mask, int flags);
ASSERT_SIZE(Contact, 56);
ASSERT_OFFSET(Contact, kind, 0x2E);
ASSERT_SIZE(Body, 512);
ASSERT_SIZE(Joint, 128);
ASSERT_OFFSET(Body, rotation, 0x100);
ASSERT_OFFSET(Body, pos, 0x140);
ASSERT_OFFSET(Body, flags, 0x1C0);
ASSERT_OFFSET(Body, volume, 0x1E0);
ASSERT_OFFSET(Body, force, 0x110);
ASSERT_OFFSET(Body, next, 0x1F4);
ASSERT_OFFSET(Body, nextActive, 0x1FC);

int bodyAddFlags(int body, int flags);
void sub_165D50(int body, BodyCallback before, ContactCallback after);
void sub_16B7C0(int joint, JointCallback callback);

extern Body *dword_7A20C8;                                  /* first of the active bodies */
extern Body *dword_7A20CC;                                  /* first of a list of bodies */
struct Prop *sub_1656B0(int body);                          /* the prop it moves */
float bodyMass(int body);                                   /* 0 when invMass is 0 */
float *sub_167A10(int body);                                /* Body.unk134, a vector */

int bodyClearFlags(int body, int flags);

struct Prop;
void sub_167880(int body);
int sub_1679A0(int body);
float *sub_1679D0(int body);
void sub_167F90(struct Prop *p);
int bodyGetFlags(int body);                                 /* flags */
void jointFree(int joint);
int sub_16B1C0(int bodyA, int bodyB, float *pos);
void sub_16B7E0(int joint, float value);
void sub_16B830(int joint, float value);
void sub_16B850(int joint, int value);
void sub_16B870(int joint, float a, float b);
int sub_16B8C0(int owner);
int sub_16C170(struct Prop *prop, unsigned char kind);
void sub_16C710(int body, Vec3 *pos, Vec3 *force);
void sub_171100(int body, Vec3 *pos, Vec3 *force);
void sub_17BF70(int *chr);
int sub_179F00(struct Player *player);
struct Unit **sub_17A190(struct Chr *chr);                  /* the gun of the vehicle seat it has (guess) */

Body *bodyGet(int body);
void contactPush(Contact **list, Contact *c);
void contactInsertSorted(Contact **list, Contact *c);

struct Prop *sub_176A40(struct Prop *obj, struct Prop *rider, int seat);
void sub_188840();                                           /* (int owner, Prop *prop); 0x20Bxxx pushes a third argument */

void sub_16B300(int joint, int side, float *v);
void sub_16C630(int body, float *force);
void sub_170ED0(struct Prop *p);
void sub_257150(int model, int kind);

float sub_168040(int body);
void sub_16B790(int body, int a, int b);
void sub_16C8F0(int body, Vec3 *v);
int sub_1EBDC0(struct Prop *prop, Contact *contact, int unused);
int sub_1EBED0(int body, Contact *contact, int unused, int d);

void sub_1677E0(int body);
float *sub_1679F0(int body);

int sub_16B380(int bodyA, int bodyB, float *pos, float *axis);
void sub_166950(int model, int kind);
void sub_16E9B0(int body, float mass);                      /* give it another mass */

void sub_174860(struct Prop *obj);
void sub_17CF30(struct Prop *obj, struct Prop *rider, int seat);
void sub_17C740(struct Prop *obj, struct Prop *rider, int anim, int camera);

void contactResetPool(void);
float *sub_167A70(int body);
void sub_16C6A0(int body, float *torque);
void sub_165A40(int body);
void sub_165B90(int body);
void sub_165D80(int body, float *matrix, float *parent);
void sub_166060(int body, Vec3 *pos, Vec3 *out);
#endif
