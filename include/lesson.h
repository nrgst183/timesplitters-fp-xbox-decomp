#ifndef LESSON_H
#define LESSON_H
#include "types.h"
/* a lesson of the map maker: a ring of 10 pages, 652 bytes in use (sub_2FBAB0 allocates 656) */
typedef struct LessonPage {     /* 64 bytes */
    int   id;                   /* 0x00 */
    int   title, text;          /* 0x04 a guess: the first is in the list dword_52D9A0, the second in dword_52D9C8 */
    int   unk0C;                /* 0x0C -1 */
    int   unk10;
    int   next;                 /* 0x14 id of the next page */
    char *link;                 /* 0x18 "link" */
    int   unk1C[9];
} LessonPage;
typedef struct Lesson { int unk00, unk04, unk08; LessonPage page[10]; } Lesson;
ASSERT_SIZE(LessonPage, 64);
ASSERT_SIZE(Lesson, 652);
extern Lesson *dword_783B90;
#endif
