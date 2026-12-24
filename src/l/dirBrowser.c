#include <string.h>
#include "front.h"
#include "texture.h"
#include "system.h"
#include "dirBrowser.h"
#include "game.h"
#include "editor.h"
#include "panels.h"

int sub_1B2970(DirEntry *entry, void *dst);

/* directory browser: a stack of listings that slide in and out */

extern int dword_76140C;            /* error codes */

int   sub_1B2A40(char *, DirBrowser *);
int   sub_1B5200(DirEntry *entry, DirLevel *dst);
int   sub_1B2B80(float *progress);
int   sub_35DE70(void);
void  sub_73E00(void);

/* starts at the top. saved: the listing is not read (guess) */
void sub_2DB220(int saved)
{
    int i, now;

    dword_789824->current = 0;
    dword_789824->slide = 1.0f;
    dword_789824->slideDir = 1.0f;
    dword_789824->slideSpeed = 0.0f;
    dword_789824->busy = 0;
    dword_789824->readAhead = 0;
    now = dword_7DE318;
    dword_789824->searching = 0;
    dword_789824->selectedY = 0;
    dword_76140C = now - 20;
    dword_789824->scroll = 0;
    dword_789824->scrollSpeed = 0.0f;
    dword_789824->endY = 0;
    dword_789824->topY = 0;
    dword_789824->lastY = 0.0f;
    dword_789824->right = 0;
    dword_789824->shift = 0;
    dword_789824->top = 0;
    dword_789824->left = 0;
    dword_789824->width = 0.0f;
    if (!saved) {
        sub_1B5200(0, dword_789824->level);
        dword_789824->refresh = 1;
    }
    dword_789824->depth = 0;
    dword_789824->saved = saved;
    dword_789824->ready = 0;
    dword_789824->level[0].selected = -1;
    dword_789824->level[1].selected = -1;
    dword_789824->level[2].selected = -1;
    dword_789824->level[3].selected = -1;
    dword_789824->level[4].selected = -1;
    dword_789824->level[5].selected = -1;
    dword_789824->level[6].selected = -1;
    dword_789824->level[7].selected = -1;
    dword_789824->level[8].selected = -1;
    dword_789824->level[9].selected = -1;
    dword_789824->level[10].selected = -1;
    for (i = 0; i < 60; i++)
        dword_789824->entrySlide[i] = 0.0f;
}

void sub_2DB420(int a)
{
    dword_789820 = memAlloc(sizeof(DirBrowser), 1);
    dword_789824 = memAlloc(sizeof(DirBrowser), 1);
    sub_2DB220(a);
}

int sub_2DB450(void)
{
    return dword_789824->depth == 0 && (dword_789824->level[0].count == 0 || dword_789824->current < 0);
}

void sub_2DB480(char *path)
{
    sub_1B2A40(path, dword_789824);
    dword_789824->refresh = 1;
}

void sub_2DB4B0(void)
{
    sub_1B5140(dword_789824->level);
    dword_789824->refresh = 1;
}

void sub_2DB4D0(void)
{
    *dword_789820 = *dword_789824;
}

void sub_2DB4F0(void)
{
    *dword_789824 = *dword_789820;
}

/* open entry i of the current listing */
void sub_2DB510(int i)
{
    if (!dword_789824->busy && dword_789824->depth < 9 && dword_789824->slide == 1.0f) {
        int error = sub_1B5200(&dword_789824->level[dword_789824->depth].entry[i], &dword_789824->level[dword_789824->depth + 1]);
        if (error == 0) {
            dword_789824->level[dword_789824->depth].selected = i;
            dword_789824->busy = 1;
        } else if (error == 1) {
            dword_76140C = dword_7DE318;
        }
    }
}

static __forceinline void slideOut(void)
{
    if (!dword_789824->busy) {
        dword_789824->slide -= 0.15f / dword_789824->level[dword_789824->depth].count;
        dword_789824->slideDir = -1.0f;
    }
}

void sub_2DB5C0(int i)
{
    if (!dword_789824->busy && dword_789824->depth < 9 && dword_789824->slide == 1.0f) {
        int error = sub_1B5200(&dword_789824->level[dword_789824->depth].entry[i], &dword_789824->level[10]);
        if (error == 0) {
            slideOut();
            dword_789824->busy = 1;
            dword_789824->readAhead = 1;
        } else if (error == 1) {
            dword_76140C = dword_7DE318;
        }
    }
}

/* choose an entry of the listing: reads what it holds */
void sub_2DB6B0(int entry)
{
    if (!dword_789824->busy && dword_789824->slideDir == 1.0f) {
        if (!sub_1B2970(&dword_789824->level[dword_789824->depth].entry[entry], g_mapData)) {
            dword_789824->level[dword_789824->depth].selected = entry;
            dword_789824->busy = 1;
        }
    }
}

/* back one level; 0 at the top */
int sub_2DB730(void)
{
    if (dword_789824->depth > 0) {
        slideOut();
        return 1;
    }
    sub_1B5130();
    return 0;
}

int sub_2DB7A0(void)
{
    int i;

    dword_789824->depth--;
    for (i = 0; i < dword_789824->level[dword_789824->depth].count; i++)
        dword_789824->entrySlide[i] = 1.0f;
    playSound(3356);
    return 1;
}

DirLevel *sub_2DB830(void)
{
    return &dword_789824->level[dword_789824->depth];
}

void sub_2DB850(int i)
{
    dword_789824->current = i;
}

int sub_2DB870(void)
{
    return dword_789824->current;
}

int sub_2DB880(float *progress)
{
    int i, status;
    int result = 0;

    if (dword_789824->slideDir == 1.0f) {
        if (dword_789824->slide < 1.0f) {
            if (dword_789824->slideSpeed < 0.5f)
                dword_789824->slideSpeed += 0.01f;
            dword_789824->slide += dword_789824->slideSpeed / dword_789824->level[dword_789824->depth].count * dword_4E7948;
            if (dword_789824->slide > 1.0f)
                dword_789824->slide = 1.0f;
        } else {
            dword_789824->slide = 1.0f;
            dword_789824->slideSpeed = 0.0f;
        }
    } else {
        if (!dword_789824->ready && !dword_789824->readAhead)
            if (!sub_35DE70())
                dword_789824->ready = 1;
        if (dword_789824->slide > 0.0f) {
            if (dword_789824->slideSpeed < 0.5f)
                dword_789824->slideSpeed += 0.015f;
            dword_789824->slide -= dword_789824->slideSpeed / dword_789824->level[dword_789824->depth].count * dword_4E7948;
            if (dword_789824->slide < 0.0f)
                dword_789824->slide = 0.0f;
        } else if (dword_789824->readAhead) {
            dword_789824->current = dword_789824->level[dword_789824->depth - 1].selected;
            dword_789824->slide = 1.0f;
            dword_789824->slideDir = 1.0f;
            dword_789824->slideSpeed = 0.0f;
            sub_2DB7A0();
            if (dword_789824->readAhead)
                result = 2;
        } else if (dword_789824->ready == 1) {
            dword_789824->current = dword_789824->level[dword_789824->depth - 1].selected;
            sub_2DB7A0();
            dword_789824->ready = 0;
            dword_789824->slide = 1.0f;
            dword_789824->slideDir = 1.0f;
            dword_789824->slideSpeed = 0.0f;
            result = 4;
        }
    }
    if (dword_789824->refresh) {
        status = sub_1B2B80(progress);
        if (status == 0) {
            dword_789824->refresh = 0;
            return 3;
        }
        if (status == 2)
            return 2;
        return 1;
    }
    if (dword_789824->busy) {
        if (dword_789824->readAhead) {
            if (dword_789824->ready == 0) {
                status = sub_1B2B80(progress);
                if (status == 0) {
                    dword_789824->ready = 1;
                } else if (status != 2) {
                    dword_76140C = dword_7DE318;
                    return 1;
                }
            } else if (dword_789824->ready == 1 && dword_789824->slideDir == 1.0f) {
                dword_789824->depth++;
                dword_789824->busy = 0;
                dword_789824->readAhead = 0;
                dword_789824->current = 0;
                dword_789824->slide = 0.0f;
                dword_789824->ready = 0;
                memcpy(&dword_789824->level[dword_789824->depth], &dword_789824->level[10], 0x5668);
                for (i = 0; i < dword_789824->level[dword_789824->depth].count; i++)
                    dword_789824->entrySlide[i] = 0.0f;
                return 3;
            }
            return 2;
        }
        if (dword_789824->level[dword_789824->depth].entry[dword_789824->level[dword_789824->depth].selected].type == 0) {
            sub_73E00();
            status = sub_1B2B80(progress);
            if (status == 0) {
                dword_789824->depth++;
                dword_789824->busy = 0;
                dword_789824->slide = 0.0f;
                for (i = 0; i < dword_789824->level[dword_789824->depth].count; i++)
                    dword_789824->entrySlide[i] = 0.0f;
                playSound(3350);
                return 3;
            }
            if (status != 2) {
                dword_76140C = dword_7DE318;
                return 1;
            }
            return 2;
        }
    }
    return result;
}
