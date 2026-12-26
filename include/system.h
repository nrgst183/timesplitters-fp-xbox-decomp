#ifndef SYSTEM_H
#define SYSTEM_H
/* memory, files and other services */

void *memAlloc(int size, int memType);
void *dbAlloc(int size);
int fileClose(int file);
int streamClose(int id);
void sub_356BB0(char *file, int line, int);
int sub_5A130(char *pak);
void sub_431F0(int mode, int a, int size);
void gameSetPaused(int pause);
void sub_6F4D0(void);
int sub_35DE60(void);                       /* returns 1; the linker folded several functions into this address: */
int returnOne(int);                         /* callers of this one push an argument (0x196570, 0x5FDC0, ...) */

void *sub_245C0(void *, void *, int);                     /* memcpy for blocks of any length; gives back dst */
char *sub_24950(int device, int error, char *dst, int op, char *name, char *kind);
int sub_25980(void);                                        /* 1 when the devices have changed (guess) */
int streamOpenName(char *name, int base);
int streamIsDone(int id);
int sub_2A2D0(int effect);
void sub_2A310(int);
void sub_2A320(void);
void sub_3D6B0(void *);
int blockGetSize(void);
int padIsPresent(int pad);
int sub_42760(int player);
int padGetButtons(int player);
void padConsumeAll(int player);
float sub_42970(int a, int b);
unsigned char padGetAxis(int player, int axis);
int padGetButtonsRaw(int pad);
void sub_43A90(int, void *, int);
struct Emitter;
void sub_379650(struct Emitter **list);                  /* releases four */

char sub_24E60(unsigned int device);
char sub_24E90(unsigned int device);
int sub_25BB0(unsigned int device);
int sub_29850(int stream, void *dst, int offset, int size);
void *memAllocAligned(int align, int size, int memType);
void *memDebugAlloc(int size);
void heapFree(void *p);

void memFree(void *block);
void *heapAlloc(int size, int type, void *owner, void (*callback)());         /* owner: a pointer that is cleared when the block goes, unless there is a callback, which gets it */
int blockAlloc(void **mem, int (*callback)(), int arg);     /* callback(block, number, arg, force) says whether the block may be taken */
void blockFree(void *mem);
void *blockGetMem(void);

int sub_24E40(int device);
int sub_25670(int device, char *name);
char sub_25B80(unsigned int device);
int saveBlocksNeeded(int bytes);
char sub_25C30(unsigned int device, int *total, int *blocks);
int crc32Check(unsigned char *data, int size, unsigned int crc);

unsigned char sub_23270(unsigned char value);
/* what the dashboard is told when it is started to free space (LAUNCH_DATA of the XDK) */
typedef struct LaunchData { int unk00, unk04, unk08, unk0C; char pad10[0xBF0]; } LaunchData;

void sub_42B60(int player, int amount);                     /* rumble(?) */
int sub_42BF0(int player);

void sub_24EC0(int device, void *callback, int arg);        /* calls it for each storage unit (guess) */
char *sub_24EB0(int device);
char sub_25D60(unsigned int device, char *text);
void sub_14E770(int controller, int);
void sub_14E960(int controller, int);
void sub_14EB20(int controller, int);
void sub_14ECB0(int controller, int);
void padConsume(int player, int buttons);
#endif
