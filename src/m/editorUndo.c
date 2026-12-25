/* Undo of the map maker. After each change nearly the whole map file is kept in runs, changed or not (see sub_3367A0),
   with a line of text that says what was done. 64 KB in a ring: the oldest step goes first. */
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "mapFile.h"
#include "text.h"
#include "system.h"
#include "mapcalls.h"

#define UNDO_SIZE 0x10000
#define MAX_RUNS (MAP_FILE_SIZE / 2)

typedef struct UndoRun { int offset, size; } UndoRun;       /* offset -1 = unused */

/* one step, followed by its text, its runs and the bytes */
typedef struct UndoStep {
    int   offset;               /* 0x00 in the buffer */
    int   numRuns;              /* 0x04 */
    char *text;                 /* 0x08 */
    char *data;                 /* 0x0C */
    struct UndoStep *next;      /* 0x10 older */
    UndoRun *runs;              /* 0x14 */
} UndoStep;

extern void (*dword_52EB20[29])(char *dst);  /* the texts, by message number */

static int       dword_765C20;          /* where the next step goes */
static char     *dword_765C24;          /* the buffer */
static UndoStep *dword_765C28;          /* what can be undone, newest first */
static UndoRun  *dword_765C2C;
static UndoStep *dword_765C30;          /* what can be done again */
static char      byte_765C38[512];      /* text of the change being made */
static char     *dword_765E38;          /* the map as it was before */

char *sub_303430(MapItem *item);
int   sub_2FBB10(void);
EditorObject *editorObjectGet(unsigned char i);
unsigned char editorObjectCurrent(void);
EditorAction *sub_31DA50(void);
int   sub_31DC10(int);


#include "slidePanel.h"
#include "uicalls.h"
#define PANEL unk_778A00[8]             /* the panel with this text */
static int dword_52EB94 = -1;               /* item of the menu that was highlighted last time */

char *sub_3365D0(void)
{
    if (dword_765C28)
        return dword_765C28->text;
    return 0;
}

char *sub_3365E0(void)
{
    if (dword_765C30)
        return dword_765C30->text;
    return 0;
}

void *sub_3365F0(void) { return dword_765E38; }

void sub_336600(void)
{
    dword_765C24 = memAlloc(UNDO_SIZE, 2);
    memset(dword_765C24, 0, UNDO_SIZE);
    dword_765C28 = 0;
    dword_765C30 = 0;
    dword_765C20 = 0;
}

void sub_336640(int save)
{
    char *map = dword_765E38;

    dword_765C20 = 0;
    dword_765C28 = 0;
    dword_765C30 = 0;
    memset(dword_765C24, 0, UNDO_SIZE);
    memset(map, 0, 0x8000);
    if (save)
        sub_3006C0(map, 5);
}

void sub_3366A0(void)
{
    dword_765C2C = memAlloc(MAX_RUNS * sizeof(UndoRun), 1);
    memset(byte_765C38, 0, sizeof(byte_765C38));
    dword_765E38 = memAlloc(0x8000, 1);
    memset(dword_765E38, 0, 0x8000);
    sub_3006C0(dword_765E38, 1);
}

/* puts the bytes of a step into the map, and what was there before into the step */
static void sub_3366F0(UndoStep *step, char *map)
{
    int i, pos;

    for (i = 0, pos = 0; i < step->numRuns; i++) {
        UndoRun *run = &step->runs[i];
        memcpy(map + run->offset, step->data + pos, run->size);
        pos += run->size;
    }
    for (i = 0, pos = 0; i < step->numRuns; i++) {
        UndoRun *run = &step->runs[i];
        memcpy(step->data + pos, dword_765E38 + run->offset, run->size);
        pos += run->size;
    }
    sub_32A600(map);
}

/* cuts the map into runs to keep and returns their number. The 32 counts the bytes since the run began, equal or not, so a run
   starts at once, has at least 32 bytes and ends at the first equal byte after them: nearly the whole map is kept */
static int sub_3367A0(UndoRun *runs, char *a, char *b, int sizeA, int sizeB)
{
    int i = 0;
    int count = 0;
    int size = sizeA < sizeB ? sizeA : sizeB;
    int length = 0;

    while (i < size) {
        while (i < size && (a[i] != b[i] || length < 32)) {
            if (runs[count].offset == -1)
                runs[count].offset = i;
            runs[count].size++;
            i++;
            length++;
        }
        if (runs[count].offset != -1)
            count++;
        i++;
        length = 0;
    }
    if (sizeB > sizeA) {
        runs[count].size = sizeB - sizeA;
        runs[count].offset = sizeA;
        count++;
    } else if (sizeA > sizeB) {
        runs[count].offset = sizeB;
        runs[count].size = sizeA - sizeB;
        count++;
    }
    return count;
}

int sub_336840(void) { return dword_765C28 != 0; }
int sub_336850(void) { return dword_765C30 != 0; }

/* name of the selected item or entry */
char *sub_336860(void)
{
    MapItem *item = dword_7844A8->selItem;
    PlacedEntry *entry = &dword_7844A8->list[0].entry[dword_7844A8->selZone];
    char *name = 0;

    if (item)
        name = sub_303430(item);
    else if (entry)
        name = sub_3D7B0(word_524F58[sub_2F8020(entry->kind)].text);
    return name;
}

void sub_3368B0(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3398), sub_336860());
}

void sub_3368E0(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3400), sub_336860());
}

void sub_336910(char *dst)
{
    MapItem *item = &dword_7844A8->newItem;

    _snprintf(dst, 511, sub_3D7B0(3402), sub_303430(item));
}

void sub_336950(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3407), sub_336860());
}

void sub_336980(char *dst)
{
    MapTile *tile = dword_7844A8->selTile;

    if (sub_2FBB10())
        _snprintf(dst, 511, sub_3D7B0(3399), sub_3D7B0(2680));
    else
        _snprintf(dst, 511, sub_3D7B0(3398), sub_3D7B0(dword_529510[tile->type].unk08));
}

void sub_3369F0(char *dst)
{
    MapTile *tile = dword_7844A8->held;

    if (tile->next)
        _snprintf(dst, 511, sub_3D7B0(3401), sub_3D7B0(2680));
    else
        _snprintf(dst, 511, sub_3D7B0(3400), sub_3D7B0(dword_529510[tile->type].unk08));
}

void sub_336A60(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3399), sub_3D7B0(2682));
}

void sub_336A90(char *dst)
{
    MapTile *tile = dword_7844A8->held;

    if (tile->next)
        _snprintf(dst, 511, sub_3D7B0(3403), sub_3D7B0(2680));
    else
        _snprintf(dst, 511, sub_3D7B0(3402), sub_3D7B0(dword_529510[tile->type].unk08));
}

void sub_336B00(char *dst)
{
    int several = sub_2FBB10() > 1;

    _snprintf(dst, 511, sub_3D7B0(3405), sub_3D7B0(several ? 3408 : 3409));
}

void sub_336B50(char *dst)
{
    int several = sub_2FBB10() > 1;

    _snprintf(dst, 511, sub_3D7B0(3406), sub_3D7B0(several ? 3408 : 3409));
}

void sub_336BA0(char *dst)
{
    int several = sub_2FBB10() > 1;

    _snprintf(dst, 511, sub_3D7B0(3407), sub_3D7B0(several ? 3408 : 3409));
}

void sub_336BF0(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3405), sub_3D7B0(2508));
}

void sub_336C20(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3406), sub_3D7B0(2508));
}

/* name of an object; one that has several targets gets the number of the target as well */
static int sub_336C50(char *dst, int object, int target, int text)
{
    EditorObject *obj = &dword_7844A8->objects[object];

    if (sub_31D2D0(obj)) {
        char name[42];
        int number = target + 1;
        int len;

        memset(name, 0, sizeof(name));
        strcpy(name, (char *)obj);
        len = strlen(name);
        name[len] = ' ';
        _snprintf(&name[len + 1], 41, sub_3D7B0(3098), number);
        return _snprintf(dst, 511, sub_3D7B0(text), name);
    }
    return _snprintf(dst, 511, sub_3D7B0(text), (char *)obj);
}

int sub_336D30(char *dst)
{
    return sub_336C50(dst, dword_7844A8->curObject, dword_7844A8->curSlot, 3402);
}

int sub_336D60(char *dst)
{
    return sub_336C50(dst, dword_7844A8->selObject >> 16, dword_7844A8->selObject & 0xFFFF, 3398);
}

int sub_336D90(char *dst)
{
    return sub_336C50(dst, dword_7844A8->selObject >> 16, dword_7844A8->selObject & 0xFFFF, 3400);
}

int sub_336DC0(char *dst)
{
    return sub_336C50(dst, dword_7844A8->selObject >> 16, dword_7844A8->selObject & 0xFFFF, 3407);
}

void sub_336DF0(char *dst)
{
    int last = dword_7844A8->numObjects - 1;

    _snprintf(dst, 511, sub_3D7B0(3404), (char *)editorObjectGet(last));
}

void sub_336E30(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3398), sub_31C930());
}

void sub_336E60(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3407), (char *)editorObjectGet(editorObjectCurrent()));
}

void sub_336E90(char *dst)
{
    int last = dword_7844A8->numActions - 1;

    _snprintf(dst, 511, sub_3D7B0(3404), (char *)&dword_7844A8->actions[last] + 0x20);
}

void sub_336ED0(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3398), sub_31E430());
}

void sub_336F00(char *dst)
{
    EditorAction *action = dword_7844A8->editAction;

    _snprintf(dst, 511, sub_3D7B0(3407), (char *)action + 0x20);
}

void sub_336F30(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3407), (char *)sub_31DA50() + 0x20);
}

void sub_336F60(char *dst)
{
    int start, count;

    sub_31FD60(1, &start, &count);
    _snprintf(dst, 511, sub_3D7B0(3404), sub_3D7B0(sub_31DC10(count + 2)));
}

void sub_336FB0(char *dst)
{
    int start, count;

    sub_31FD60(2, &start, &count);
    _snprintf(dst, 511, sub_3D7B0(3398), sub_3D7B0(sub_31DC10(count + 2)));
}

void sub_337000(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3405), sub_3D7B0(2773));
}

void sub_337030(char *dst)
{
    _snprintf(dst, 511, sub_3D7B0(3405), sub_3D7B0(2779));
}

void sub_337060(char *dst)
{
    char *text = sub_3D7B0(3410);

    memcpy(dst, text, strlen(text));
}

void sub_3370A0(int message)
{
    memset(byte_765C38, 0, sizeof(byte_765C38));
    dword_52EB20[message](byte_765C38);
}

static __inline UndoStep *oldest(void)
{
    UndoStep *last = dword_765C28;
    UndoStep *step;

    if (!dword_765C28)
        return 0;
    for (step = last->next; step; step = last->next)
        last = step;
    return last;
}

/* the same walk as oldest(), written the other way: the original holds both */
static __inline UndoStep *lastStep(void)
{
    UndoStep *last = dword_765C28;

    if (!dword_765C28)
        return 0;
    while (last->next)
        last = last->next;
    return last;
}

static __inline int isBefore(UndoStep *list, UndoStep *step)
{
    for (; list; list = list->next)
        if (list->offset < step->offset)
            return 1;
    return 0;
}

/* the text of what can be undone or done again, beside the menu; slides in when the highlighted item changes */
void sub_3370D0(Menu *menu)
{
    float width = dword_7BA038 * 92.5f + dword_7BA180 - PANEL.fromX;

    if (dword_52EB94 <= -1)
        dword_52EB94 = menu->item;
    if (PANEL.state == 0) {
        char *text = 0;
        int font = textSetFont(5);
        float y = ((menu->unk64 * dword_7BA188) + dword_7BA184) + (menu->list->y * dword_7BA188);

        if (sub_311A80(menu->item) && sub_311A80(dword_52EB94))
            text = sub_3365D0();
        if (sub_311A90(menu->item) && sub_311A90(dword_52EB94))
            text = sub_3365E0();
        if (text) {
            int   lines = (int)sub_40F30(text, width);
            char *wrapped = textWrap(text, width);

            width = textWidth(wrapped) + (dword_7BA038 * 1.2f) + (dword_7BA038 * 1.2f);

            memcpy(text, wrapped, strlen(wrapped));
            PANEL.width = width;
            PANEL.toX = PANEL.fromX - width;
            PANEL.fromY = y;
            PANEL.toY = y;
            PANEL.awayY = y;
            PANEL.x = PANEL.fromX - width;
            PANEL.y = y;
            PANEL.height = (dword_7BA188 * 6.0f + dword_7BA184) * lines;
            PANEL.shown = 1;
            sub_3356F0(8);
        } else
            sub_335840(8);
        textSetFont(font);
    } else if (dword_52EB94 != menu->item)
        sub_335840(8);
    dword_52EB94 = menu->item;
}

/* makes room for a step: drops the oldest ones in the way */
static void sub_337320(int size)
{
    for (;;) {
        UndoStep *last = lastStep();
        UndoStep *before, *step;

        if (dword_765C20 + size <= UNDO_SIZE
                && (!last || dword_765C20 + size <= last->offset || dword_765C20 > last->offset))
            return;
        step = before = dword_765C28;
        if (!step)
            break;
        while (step->next)
            step = step->next;
        last = step;
        if (last == dword_765C28) {
            dword_765C28 = 0;
        } else {
            while (before->next != last)
                before = before->next;
            before->next = 0;
        }
        if (!isBefore(dword_765C28, last) && !isBefore(dword_765C30, last))
            dword_765C20 = 0;
    }
    dword_765C20 = 0;
    dword_765C28 = 0;
    dword_765C30 = 0;
}

static __inline void *undoAlloc(int size)
{
    UndoStep *last = oldest();
    int offset = dword_765C20;
    char *at;

    dword_765C20 += size;
    at = dword_765C24 + offset;
    return at;
}

#define ALIGN4(n) (((n) + 3) & ~3)

/* makes a step from the difference of two maps. */
static UndoStep *sub_337410(char *map, int size, char *old, int oldSize)
{
    UndoStep *step = 0;
    UndoRun *runs = dword_765C2C;
    int total;
    int i, j, k, count, pos, offset;
    int textLen;

    memset(runs, 0, MAX_RUNS * sizeof(UndoRun));
    for (i = 0; i < MAX_RUNS; i++)
        runs[i].offset = -1;
    count = sub_3367A0(runs, map, old, size, oldSize);
    if (count) {
        pos = 0;
        total = 0;
        for (j = 0; j < count; j++)
            total += runs[j].size;
        textLen = strlen(byte_765C38) + 1;
        sub_337320(ALIGN4(total) + ALIGN4(textLen) + ALIGN4(count * sizeof(UndoRun)) + sizeof(UndoStep));
        offset = dword_765C20;
        step = undoAlloc(sizeof(UndoStep));
        memset(step, 0, sizeof(step));          /* clears four bytes only, like the original */
        step->offset = offset;
        step->text = undoAlloc(ALIGN4(textLen));
        step->numRuns = count;
        step->runs = undoAlloc(ALIGN4(count * sizeof(UndoRun)));
        step->data = undoAlloc(ALIGN4(total));
        memcpy(step->text, byte_765C38, textLen);
        memcpy(step->runs, dword_765C2C, count * sizeof(UndoRun));
        for (k = 0; k < count; k++) {
            memcpy(step->data + pos, dword_765E38 + step->runs[k].offset, step->runs[k].size);
            pos += step->runs[k].size;
        }
        step->next = 0;
    }
    return step;
}

static __inline UndoStep *pushStep(UndoStep *list, UndoStep *step)
{
    if (step) {
        step->next = list;
        list = step;
    }
    return list;
}

/* mode 0: a change was made; 1: undo; 2: do it again */
void sub_337600(char *map, int mode)
{
    int size = 0;
    UndoStep *step;

    switch (mode) {
    case 0:
        sub_3006C0(map, 4);
        size = sub_2FE0C0(map);
        if (dword_765C30) {
            if (dword_765C28)
                dword_765C20 = dword_765C30->offset;
            else
                dword_765C20 = 0;
            dword_765C30 = 0;
        }
        step = sub_337410(map, size, dword_765E38, sub_2FE0C0(dword_765E38));
        dword_765C28 = pushStep(dword_765C28, step);
        break;
    case 1:
        step = dword_765C28;
        sub_3006C0(map, 4);
        sub_32A600(map);
        dword_765C28 = dword_765C28->next;
        step->next = dword_765C30;
        dword_765C30 = step;
        sub_3366F0(step, map);
        sub_301A90(map, 1);
        size = sub_2FE0C0(map);
        break;
    case 2:
        step = dword_765C30;
        sub_3006C0(map, 4);
        dword_765C30 = dword_765C30->next;
        step->next = dword_765C28;
        dword_765C28 = step;
        sub_3366F0(step, map);
        sub_301A90(map, 1);
        size = sub_2FE0C0(map);
        break;
    }
    memset(map + size, 0, 0x8000 - size);
    memcpy(dword_765E38, map, MAP_FILE_SIZE);
}

/* keeps the last change if there was one */
void sub_337760(char *map)
{
    if (dword_7844A8->flags & 0x20) {
        Menu *menu = menuGetFocused(dword_7BA260[dword_7BA9E0].root);

        sub_337600(map, 0);
        if (menu && menu->def == sub_311BB0())
            sub_78980(menu);
        dword_7844A8->flags &= ~0x20;
    }
}
