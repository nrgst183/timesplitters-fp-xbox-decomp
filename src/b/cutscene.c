/* 0x06EE00-0x06F960: cut-scenes: texts, fades and the files they load */
#include <stdio.h>
#include <string.h>
#include "types.h"
#include "effects.h"
#include "system.h"
#include "actors.h"
#include "model.h"
#include "pak.h"
#include "game.h"
#include "level.h"
#include "net.h"
#include "maths.h"
#include "draw.h"
#include "text.h"
#include "panels.h"
#include "uicalls.h"
#include "gamecalls.h"
#include "pose.h"
#include "propcalls.h"
#include "animcalls.h"

/* a text shown during a cut-scene, 24 bytes */
typedef struct Subtitle {
    float start, length;        /* 0x00 frames(?), as Clock.unk08 */
    unsigned int colour, shadow;        /* 0x08 */
    int   text;                 /* 0x10 */
    int   flags;                /* 0x14 1 it scrolls */
} Subtitle;

/* 276 bytes, 60 at 0x6F3300; the names are guesses */
typedef struct CsModel {
    int   loaded;               /* 0x000 1 a skin, 2 a prop; the names of the fields are guesses */
    char  name[128];            /* 0x004 its file */
    char  second[128];          /* 0x084 of a skin: the file for sub_98120 */
    Skin *skin;                 /* 0x104 */
    int   model;                /* 0x108 of a prop: its model number, 104 and up */
    int   prop;                 /* 0x10C the first actor that uses it, -1 none */
    unsigned char flags;        /* 0x110 1 sub_98120 has seen the skin, 2 the first prop is made */
} CsModel;
ASSERT_SIZE(CsModel, 276);

static char *dword_6F73D0;                                  /* its name */
static char *dword_6F73D4;                                  /* folder of its streams */
static CsModel dword_6F3300[60];
static int dword_6F32F8;                                    /* how many */
extern int dword_7BB220[10];
extern int dword_6D77EC;                                    /* 1 while the files of a cut-scene are loaded, src/b/anim.c */
extern char *dword_7DE560[60];                               /* their data, by actor */
extern char byte_7BBCE0[28][80];                            /* names of the files of props */

#define MIN(a, b) ((a) < (b) ? (a) : (b))

void sub_2581C0(Cutscene *scene);
void sub_63AF0(char *name), sub_151160(char *text, char *from, char *to), debugNull();
void sub_F8BB0(int, float, float, float, float, float, int, int, int, int, int, int);
void  sub_607A0(AnimSlot *slot, int next, float *unk20, float *unk24, int *unk2C, int *unk30, int *unk28);

int parseInt(char **cursor);
void sub_57C40(char *name);
int cutsceneLoadAnim(char *name, int index);                /* src/b/csanim.c */

void sub_6EE00(void) { dword_7BB248 = -1; }

void sub_6EE10(void)
{
    int i;
    memset(&dword_7BB260, 0, sizeof(dword_7BB260));
    for (i = 0; i < 60; i++)
        dword_7BB260.actors[i].other = -1;
    memset(dword_7BB220, 0, sizeof(dword_7BB220));
    dword_6F73B8.unk00 = 0;
    dword_6F73B8.effects = 0;
    dword_6F73B8.numEffects = 0;
    dword_6F73B8.unk0C[0] = 0;
    dword_6F73B8.unk0C[1] = 0;
    dword_7BB204 = 0;
    dword_6F73CC = 0;
}

/* the texts of the cut-scene at this moment */
void sub_6EEA0(void)
{
    Clock *clock = sub_98DA0();
    int i;

    sub_1A010(0, 0, dword_4E8CF0, dword_4E8CF4);
    sub_19D70(1);
    sub_19650(0);
    if (clock) {
        textSetFont(21);
        dword_7E7260 = 1;
        if (sub_64CD0()) {
            for (i = 0; i < dword_6F73CC; i++) {
                Subtitle *line = &dword_7BB204[i];
                if (clock->unk08 >= line->start && line->start + line->length >= clock->unk08) {
                    float t = (clock->unk08 - line->start) / line->length;
                    char *text = sub_3D7B0(line->text);
                    float y = dword_4E8CF4 * 0.935f;
                    float width = dword_4E8CF0 * 0.8f;
                    int   lines = (unsigned int)sub_40F30(text, width);
                    float height = lines * flt_7E7264;
                    float wrap = textWidth(text) + 2.0f > width ? width : textWidth(text) + 2.0f;
                    float x = (float)(dword_4E8CF0 / 2);
                    text = textWrap(text, wrap);
                    if (line->flags & 1) {
                        float top = dword_4E8CF4 * 0.8f;
                        float edge = dword_4E8CF4 * 0.02f;
                        sub_42010(x, y - (y - top + height) * t, 0.0f, text, line->colour, line->shadow, top, edge + top, y - edge, y);
                    } else {
                        float low = (dword_4E8CF4 - (unsigned int)(0.145f * dword_4E8CF4)) + dword_4E8CF4 * 0.015f;
                        low += (flt_7E7264 + flt_7E7264 - height) * 0.5f;
                        if (lines > 1)
                            low = y - height;
                        sub_42130(x, low, text, line->colour, line->shadow);
                    }
                }
            }
        }
        dword_7E7260 = 0;
    }
}


/* what lies over the picture of a cut-scene: blur, fades, the black bars and the texts */
void sub_6F150(void)
{
    Clock *clock = sub_98DA0();
    float blur, noise;
    unsigned int colour, light;
    int unused;

    if (clock) {
        sub_607A0((AnimSlot *)clock, clock->frame, &blur, &noise, (int *)&colour, (int *)&light, &unused);
        if (blur > 0.0f)
            sub_F8BB0(1, blur, blur, blur, blur, 1.0f, 0x7F7F7F3F, -6, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1);
        if (noise > 0.0f)
            sub_F8ED0((unsigned char)(noise * 127.0f), 1);
        if (colour > 0) {
            sub_19D70(1);
            sub_19650(0);
            sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, colour);
        }
        if (light > 0) {
            sub_19D70(2);
            sub_19650(0);
            light |= 0xFF;
            sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, light);
        }
        sub_19D70(1);
        sub_19650(0);
        if (S32(clock, 0x1C)) {
            float t = F32(clock, 0x18) / F32(clock, 0x10);
            t = MIN(t, 1.0f);
            sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, (int)(127.0f - t * 127.0f) & 0xFF);
        } else if (clock->unk08 < 0.5f) {
            float t = clock->unk08 <= 0.0f ? 0.0f : MIN(clock->unk08 * 2.0f, 1.0f);
            sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, (int)(127.0f - t * 127.0f) & 0xFF);
        }
        if (!(char)sub_3C420()) {
            sub_1EFB0(0, 0, dword_4E8CF0, (int)(dword_4E8CF4 * 0.145f), 0x7F);
            sub_1EFB0(0, dword_4E8CF4 - (int)(dword_4E8CF4 * 0.145f), dword_4E8CF0, dword_4E8CF4, 0x7F);
        }
        sub_6EEA0();
        if (!S32(clock, 0x20) && (g_gameFlags & 0x20000000))
            sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, 0xFF);
        if (g_gameFlags & 0x20000200)
            return;
    }
    sub_1EFB0(0, 0, dword_4E8CF0, dword_4E8CF4, 0xFF);
}

void sub_6F3C0(Clock *scene)
{
    sub_606E0(scene->frame);
    sub_2581C0(scene);
}

/* is a bit set for the running cut-scene at its current frame */
int sub_6F3E0(int bit)
{
    struct CsCamera *camera;
    int mask;
    Clock *clock = sub_98DA0();
    if (!clock)
        return 0;
    camera = sub_606E0(clock->frame);
    mask = 1 << (bit % 32);
    return (mask & camera->flags[bit / 32]) != 0;
}

int sub_6F430(int i)
{
    if (i >= 0 && i < 20)
        return dword_51FC30[i].unk18;
    return -1;
}

/* the entry of the table with the name at 4; 100 if there is none */
int sub_6F450(char *p)
{
    int i;
    int found = 100;

    for (i = 0; i < 20; i++) {
        if (!strcmp(dword_51FC30[i].name, p + 4)) {
            found = i;
            break;
        }
    }
    return found;
}

void sub_6F4B0(char *a, char *b) { dword_6F73D0 = a; dword_6F73D4 = b; }

/* look up the files of the cut-scene that belongs to the level */
void sub_6F4D0(void)
{
    int i = sub_257900(dword_79094C);
    dword_6F73D0 = 0;
    if (i >= 0 && i < 20) {
        dword_6F73D0 = dword_51FC30[i].name;
        dword_6F73D4 = dword_51FC30[i].stream;
    }
}

char *sub_6F510(void)
{
    if (!dword_6F73D0 && byte_7DE49B != -1)
        sub_6F4D0();
    return dword_6F73D0;
}

int sub_6F530(CsModel *models, int count, char *name)
{
    int i;
    for (i = 0; i < count; i++)
        if (!strcmp(name, models[i].name) && strlen(name) == strlen(models[i].name))
            return i;
    return -1;
}

int sub_6F5C0(char *name)
{
    int i = sub_6F530(dword_6F3300, dword_6F32F8, name);
    if (i >= 0)
        return dword_6F3300[i].prop;
    return -1;
}

void sub_6F5F0(void)
{
    int i, j;
    for (i = 59; i >= 0; i--) {
        if (dword_6F3300[i].prop != -1) {
            char *data = (char *)dword_6F3300[i].skin;
            if (!data || !PTR(data, 0x24) || dword_6F3300[i].loaded != 1)
                continue;
            for (j = 0; S32(PTR(data, 0x24), j * 16) != -1; j++)
                ;
            for (j = 0; S32(PTR(data, 0x24), j * 16) != -1; j++) {
                int *texture = (int *)(PTR(data, 0x24) + j * 16);
                texRelease(*texture);
                *texture = 0x40000000;
            }
            debugNull();
            memFree(PTR(data, 0x2C));
        }
        dword_6F3300[i].prop = -1;
    }
}

void *cutsceneGetInfo(void)
{
    char path[512];
    if (!dword_6F73D0 && byte_7DE49B != -1)
        sub_6F4D0();
    sprintf(path, "%s%s%s/csinfo.txt", "assets/ts/cutscenes/", dword_6F73D0, "/xbox/output");
    return pakGetFile(path, 0);
}

/* is there a cut-scene? */
int sub_6F6E0(void) { return cutsceneGetInfo() != 0; }

/* read the list of files of the cut-scene: names of props, and the stream, which is opened */
void sub_6F6F0(void)
{
    char *cursor = 0;
    char path[128], word[256];
    char *name = sub_6F510();
    int i = 0;

    memset(byte_7BBCE0, 0, sizeof(byte_7BBCE0));
    cursor = cutsceneGetInfo();
    path[0] = 0;
    while (parseToken(&cursor, word) > -1) {
        if (!strncmp(word, "PROP", 4)) {
            parseToken(&cursor, word);
            sub_151160(word, ".raw", ".xbr");
            sprintf(byte_7BBCE0[i], "%s%s%s/%s", "assets/ts/cutscenes/", name, "/xbox/output", word);
            sub_63AF0(byte_7BBCE0[i]);
            i++;
        }
        if (!strncmp(word, "STREAM", 6)) {
            parseToken(&cursor, word);
            if (!dword_6F73D4 && byte_7DE49B != -1)
                sub_6F4D0();
            sprintf(path, "%s/%s", dword_6F73D4, word);
            sprintf(&path[strlen(path) - 4], ".pak");           /* in place of the ending */
        }
    }
    dword_7BB248 = -1;
    if (path[0]) {
        dword_7BB248 = pakOpen(path, 0, 0);
        if (dword_7BB248 == -1)
            debugNull(0);
    }
}

/* load the files of the cut-scene; without its pak go back to the menu(?) */
void sub_6F8F0(void)
{
    char path[256];
    CutsceneFiles *files = &dword_51FC30[byte_7DE49B];
    sprintf(path, "%s/%s.pak", files->stream, files->name);
    if (pakOpen(path, 1, 0) == -1)
        sub_65C70();
    else
        sub_6F6F0();
}

/* read the list of files of the cut-scene, load them and make its actors; returns the scene. The list is read twice: the actors that follow another
   (sub_60880) are looked up when all have their number */
void *sub_6F960(void)
{
    char *cursor = 0;
    int   frames = 0;
    char *name = sub_6F510();
    int   n, numProps, i;
    char *file;
    char  word[256], path[512], sizePath[512];

    memset(dword_6F3300, 0, sizeof(dword_6F3300));
    dword_6F32F8 = 0;
    for (i = 0; i < 60; i++)
        dword_6F3300[i].prop = -1;
    dword_6D77EC = 1;
    file = cutsceneGetInfo();
    sub_6F510();
    sprintf(sizePath, "%s%s%s/csinfo.txt", "assets/ts/cutscenes/", dword_6F73D0, "/xbox/output");
    pakFileSize(sizePath);                                      /* the original does not use it */
    cursor = file;
    sub_6EE10();
    dword_7BB260.length = 0;
    dword_7BB260.frame = 0;
    dword_7BB260.unk08 = 0.0f;
    dword_7BB260.unk10 = 0.5f;
    dword_7BB260.unk14 = 0.5f;
    dword_7BB260.unk18 = 0.5f;
    dword_7BB260.unk1C = 0;
    dword_7BB260.unk20 = 1;
    dword_7BB260.numActors = 0;
    dword_7BB260.unk28 = 0;
    n = 0;
    numProps = 0;
    while (parseToken(&cursor, word) > -1) {
        if (!strncmp(word, "STREAM", 6)) {
            parseToken(&cursor, word);
            parseToken(&cursor, word);
            sub_151160(word, ".raw", ".raw");
            sprintf(path, "%s%s%s/%s", "assets/ts/cutscenes/", name, "/xbox/output", word);
            if (pakGetFile(path, 0)) {
                dword_7BB260.unk28 = 1;
                sub_57C40(path);
            }
        }
        if (!strncmp(word, "FRAMES", 6)) {
            frames = parseInt(&cursor);
        } else if (!strncmp(word, "CAMERA", 6)) {
            parseToken(&cursor, word);
            sub_151160(word, ".raw", ".raw");
            sprintf(path, "%s/%s", name, word);
            dword_7BB260.actors[0].anim = dword_7BB260.unk28 ? 5 : cutsceneLoadAnim(path, 0);
            dword_7BB260.actors[0].data = dword_7DE560[0];
            n++;
        } else if (!strncmp(word, "CHR", 3)) {
            dword_6F3300[dword_6F32F8].loaded = 1;
            parseToken(&cursor, dword_6F3300[dword_6F32F8].name);
            sub_151160(dword_6F3300[dword_6F32F8].name, ".raw", ".xbr");
            sprintf(path, "%s%s%s/%s", "assets/ts/cutscenes/", name, "/xbox/output", dword_6F3300[dword_6F32F8].name);
            dword_6F3300[dword_6F32F8].skin = sub_97FC0(path);
            dword_7BB260.actors[n].pose = sub_984D0(0);
            parseToken(&cursor, dword_6F3300[dword_6F32F8].second);
            sub_151160(dword_6F3300[dword_6F32F8].second, ".raw", ".raw");
            dword_7BB260.numPoses++;
            dword_6F32F8++;
        } else if (!strncmp(word, "PROP", 4)) {
            dword_6F3300[dword_6F32F8].loaded = 2;
            parseToken(&cursor, dword_6F3300[dword_6F32F8].name);
            sub_151160(dword_6F3300[dword_6F32F8].name, ".raw", ".xbr");
            dword_6F32F8++;
        } else if (!strncmp(word, "ANIM", 4)) {
            parseToken(&cursor, word);
            sub_151160(word, ".raw", ".raw");
            sprintf(path, "%s/%s", name, word);
            if (dword_7BB260.unk28)
                dword_7BB260.actors[n].anim = n + 5;
            else
                dword_7BB260.actors[n].anim = cutsceneLoadAnim(path, n);
            dword_7BB260.actors[n].data = dword_7DE560[n];
            parseToken(&cursor, path);
            sub_151160(path, ".raw", ".xbr");
            if (strcmp(path, "NONE")) {
                int m = sub_6F530(dword_6F3300, dword_6F32F8, path);

                if (dword_6F3300[m].loaded == 1) {
                    dword_7BB260.actors[n].prop = 0;
                    dword_7BB260.actors[n].pose = sub_984D0(dword_6F3300[m].skin);
                    sprintf(path, "%s%s%s/%s", "assets/ts/cutscenes/", name, "/xbox/output", dword_6F3300[m].second);
                    if (dword_6F3300[m].flags & 1) {
                        sub_98120(dword_7BB260.actors[n].pose, path, 0);
                    } else {
                        sub_98120(dword_7BB260.actors[n].pose, path, 1);
                        dword_6F3300[m].flags |= 1;
                    }
                    if (dword_6F3300[m].prop == -1)
                        dword_6F3300[m].prop = n;
                } else if (dword_6F3300[m].loaded == 2) {
                    Vec3 pos = { 0.0f, 0.0f, 0.0f }, rot = { 0.0f, 0.0f, 0.0f };
                    ModelInfo *info;
                    int model;

                    if (dword_6F3300[m].flags & 2) {
                        model = dword_6F3300[m].model;
                    } else {
                        model = numProps + 104;
                        dword_6F3300[m].model = model;
                    }
                    info = &dword_791D4C[word_78B860[model]];
                    sprintf(path, "%s%s%s/%s", "assets/ts/cutscenes/", name, "/xbox/output", dword_6F3300[m].name);
                    info->tex0 = path;
                    dword_7BB260.actors[n].pose = 0;
                    dword_7BB260.actors[n].prop = propCreate(model, &pos, &rot, 0, 0);
                    if (!(dword_6F3300[m].flags & 2)) {
                        dword_6F3300[m].flags |= 2;
                        dword_6F3300[m].prop = n;
                    }
                    sub_966E0(dword_7BB260.actors[n].prop->obj, dword_7BB260.actors[n].anim, 1.0f);
                    info->tex0 = 0;
                    dword_7BB260.actors[n].prop->flags |= 0x40000000;
                    dword_7BB260.actors[n].prop->flags018 |= 2;
                    numProps++;
                }
                parseToken(&cursor, word);
            }
            n++;
        }
    }
    cursor = file;
    n = 0;
    while (parseToken(&cursor, word) > -1) {
        if (!strncmp(word, "CAMERA", 6)) {
            n++;
        } else if (!strncmp(word, "ANIM", 4)) {
            parseToken(&cursor, word);
            parseToken(&cursor, word);
            parseToken(&cursor, word);
            if (!strncmp(word, "THIS", 4)) {
                dword_7BB260.actors[n].other = -1;
            } else {
                int m;

                sprintf(path, "%s_%s_chr.xbr", name, word);
                m = sub_6F530(dword_6F3300, dword_6F32F8, path);
                if (m == -1) {
                    sprintf(path, "%s_%s_prop.xbr", name, word);
                    m = sub_6F530(dword_6F3300, dword_6F32F8, path);
                    if (m == -1)
                        m = 0;
                }
                dword_7BB260.actors[n].other = dword_6F3300[m].prop;
            }
            n++;
        }
    }
    dword_7BB260.numActors = n;
    dword_7BB260.length = frames;
    for (i = 0; i < n; i++)
        dword_7BB260.actors[i].end = frames / dword_4D1994;
    dword_6D77EC = 0;
    return &dword_7BB260;
}

int modelGetAnimFrameInt(Prop *model)
{
    int frame;
    AnimSlot *slot = modelGetAnimSlot(model);
    animSlotGetFrames(slot, &frame, 0);
    return frame;
}
