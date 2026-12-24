/* 0x062FB0-0x063B40: list of files to load, kept in the order they are stored on the disc, and a second list for textures */
#include <stdio.h>
#include <string.h>
#include "types.h"
#include "loadList.h"
#include "texture.h"
#include "net.h"
#include "pak.h"
#include "loading.h"
#include "matchvars.h"
#include "gamecalls.h"
#include "netcalls.h"

enum { LOAD_FILE = 0, LOAD_MODEL = 1, LOAD_TEXTURE = 2, LOAD_TEXTURE_ID = 3, LOAD_4 = 4, LOAD_5 = 5, LOAD_6 = 6 };

extern int dword_6F0B00, dword_6DC2D8;
extern LoadFile *dword_6D7C84;
extern LoadTexture *dword_6D7C80;

int   pakOpenStream(char *name);
void  sub_96220(char *name);
void  debugNull();
void  modelLoad(char *name);
void  sub_18A50(char *name, TexRef *ref, int *out);
int   sub_18B90(int id, TexRef *ref, int *out);

/* file name without the folders */
char *sub_62FB0(char *path)
{
    char *p = path + strlen(path);
    while (p > path && *p != '/')
        p--;
    if (*p == '/')
        p++;
    return p;
}

void sub_62FF0(void)
{
    int i;
    for (i = 0; i < 750; i++) {
        unk_6D7C88[i].kind = 0;
        unk_6D7C88[i].flags = 0;
        unk_6D7C88[i].name = 0;
        unk_6D7C88[i].data = 0;
        unk_6D7C88[i].size = 0;
    }
    dword_6F0B00 = 0;
    dword_6DC2D8 = 0;
    dword_6D7C84 = 0;
    dword_6D7C80 = 0;
}

static void sub_63040(LoadFile *file)
{
    int done = 0;
    LoadFile *prev, *p;

    p = dword_6D7C84;
    if (!p) {
        dword_6D7C84 = file;
    } else if (file->key <= p->key) {
        file->next = p;
        dword_6D7C84 = file;
    } else {
        prev = p;
        p = p->next;
        while (p && !done) {
            if (file->key <= p->key) {
                file->next = p;
                prev->next = file;
                done = 1;
            } else {
                prev = p;
                p = p->next;
            }
        }
        if (!done) {
            file->next = 0;
            prev->next = file;
        }
    }
    if (dword_6D7C5C)
        file->flags |= 4;
}

LoadFile *sub_630C0(char *name)
{
    int i;
    if (!name)
        return 0;
    for (i = 0; i < dword_6F0B00; i++) {
        LoadFile *file = &unk_6D7C88[i];
        if (file->kind == LOAD_FILE && strcmp(file->name, name) == 0)
            return file;
    }
    return 0;
}

LoadFile *sub_63140(char *name)
{
    int i;
    if (!name)
        return 0;
    for (i = 0; i < dword_6F0B00; i++) {
        LoadFile *file = &unk_6D7C88[i];
        if (file->kind == LOAD_4 && strcmp(file->name, name) == 0)
            return file;
    }
    return 0;
}

LoadFile *sub_631C0(char *name)
{
    int i;
    if (!name)
        return 0;
    for (i = 0; i < dword_6F0B00; i++) {
        LoadFile *file = &unk_6D7C88[i];
        if (file->kind == LOAD_MODEL && strcmp(file->name, name) == 0)
            return file;
        if (file->kind == LOAD_5 && strcmp(file->name, name) == 0)
            return file;
    }
    return 0;
}

LoadFile *sub_63290(char *name)
{
    int i;
    if (!name)
        return 0;
    for (i = 0; i < dword_6F0B00; i++) {
        LoadFile *file = &unk_6D7C88[i];
        if (file->kind == LOAD_6 && strcmp(file->name, name) == 0)
            return file;
    }
    return 0;
}

LoadFile *sub_63310(char *name)
{
    int i;
    if (!name)
        return 0;
    for (i = 0; i < dword_6F0B00; i++) {
        LoadFile *file = &unk_6D7C88[i];
        if (file->kind == LOAD_TEXTURE && strcmp(file->name, name) == 0)
            return file;
    }
    return 0;
}

/* the texture files on the disc are converted ones */
static __inline void toDiscName(char *path, char *name)
{
    char *p;
    strcpy(path, name);
    p = strstr(path, ".raw");
    if (p)
        strcpy(p, ".xbt");
}

static __forceinline void removeExtensions(LoadFile *file)
{
    char *p = file->name;
    p += strlen(file->name) - 1;
    for (; p >= file->name; p--) {
        if (*p == '.')
            *p = 0;
        else if (*p == '/' || *p == ':')
            break;
    }
}

/* load every file of the list */
/* NONMATCHING: the original uses the second read of the name as the base in removeExtensions; differential test: INCOMPLETE (27% of the code executed) */
void sub_63390(void)
{
    LoadFile *file;
    int count = 0, failed = 0;

    file = dword_6D7C84;
    loadStageSet(7);
    while (file) {
        if (file->flags & 4)
            dword_6D7C5C = 1;
        switch ((unsigned short)file->kind) {
        case LOAD_FILE:
            debugNull(file->name, 0);
            if (file->data)
                file->size = pakFileRead(file->name, file->data, 0x2000000);
            else
                file->data = sub_62F50(file->name, 1, &file->size);
            break;
        case LOAD_4:
            if (file->data)
                file->size = pakFileRead(file->name, file->data, 0x2000000);
            else
                file->data = sub_62F50(file->name, 0, &file->size);
            break;
        case LOAD_MODEL: {
            char path[512];
            char *model = 0, *header = 0;
            sprintf(path, "assets/ts/models/%s/xbox/output/%s.xbr", file->name, sub_62FB0(file->name));
            if (!(file->flags & 0x20))
                debugNull(path, 0);
            if (file->data)
                file->size = pakFileRead(path, file->data, 0x2000000);
            else
                file->data = sub_62F50(path, 1, &file->size);
            if (file->size != -1) {
                model = file->data;
                header = model ? model + S32(model, 4) : 0;
            }
            if (file->size == -1) {
                file->flags |= 8;
                failed = 1;
            } else if (header) {
                int version = S32(header, 0x48);
                if (strstr(path, "tileset") && strstr(path + 8, "tile"))
                    version = S32(S32(header, 0xB4) ? model + S32(header, 0xB4) : 0, 0x48);
                if (version != 16) {
                    file->flags |= 0x10;
                    failed = 1;
                } else {
                    sub_96220(file->name);
                }
            }
            break;
        }
        case LOAD_TEXTURE: {
            char path[64];
            toDiscName(path, file->name);
            debugNull(path, 0);
            sub_18A50(file->name, (TexRef *)file->data, &file->size);
            break;
        }
        case LOAD_TEXTURE_ID:
            sub_18B90((int)file->name, (TexRef *)file->data, &file->size);
            break;
        }
        if (file->flags & 4)
            dword_6D7C5C = 0;
        file = file->next;
        count++;
        loadProgressSet((float)count / (float)dword_6F0B00);
        if (count % 50 == 0 && onlineIsLive())
            sub_370C0();
    }
    if (failed) {
        LoadFile *first = dword_6D7C84, *p;
        for (p = first; p; p = p->next)
            if ((p->flags & 8) && p->kind == LOAD_MODEL)
                removeExtensions(p);
        for (p = first; p; p = p->next)
            if ((p->flags & 0x10) && p->kind == LOAD_MODEL)
                removeExtensions(p);
        debugNull(1);
    }
    loadProgressSet(1.0f);
}

void sub_63730(void)
{
    LoadFile *p;
    for (p = dword_6D7C84; p; p = p->next) {
        if (p->kind == LOAD_6) {
            p->data = pakGetFile(p->name, 0);
            modelLoad(p->name);
        }
    }
}

static void sub_63770(LoadTexture *tex)
{
    int done = 0;
    LoadTexture *prev, *p;

    p = dword_6D7C80;
    if (!p) {
        dword_6D7C80 = tex;
    } else if (tex->key <= p->key) {
        tex->next = p;
        dword_6D7C80 = tex;
    } else {
        prev = p;
        p = p->next;
        while (p && !done) {
            if (tex->key <= p->key) {
                tex->next = p;
                prev->next = tex;
                done = 1;
            } else {
                prev = p;
                p = p->next;
            }
        }
        if (!done) {
            tex->next = 0;
            prev->next = tex;
        }
    }
}

void sub_637E0(int id, int unk10, int *unk14)
{
    char path[128];
    LoadTexture *tex = &unk_6DC2E0[dword_6DC2D8];

    tex->kind = LOAD_TEXTURE_ID;
    tex->id = id;
    tex->unk10 = unk10;
    sprintf(path, "host0:textures/%06x%s", id, ".xbt");
    tex->key = pakOpenStream(path);
    tex->unk14 = unk14;
    tex->next = 0;
    dword_6DC2D8++;
    sub_63770(tex);
}

void sub_63860(char *name, int unk10, int *unk14)
{
    char path[128];
    LoadTexture *tex = &unk_6DC2E0[dword_6DC2D8];

    tex->kind = LOAD_TEXTURE;
    tex->name = name;
    toDiscName(path, name);
    tex->key = pakOpenStream(path);
    tex->unk10 = unk10;
    tex->unk14 = unk14;
    tex->next = 0;
    dword_6DC2D8++;
    sub_63770(tex);
}

void sub_63900(void)
{
    int count = 0;
    LoadTexture *tex;

    loadStageSet(9);
    tex = dword_6D7C80;
    while (tex) {
        if (tex->kind == LOAD_TEXTURE_ID) {
            sub_18B90(tex->id, (TexRef *)tex->unk10, tex->unk14);
        } else if (tex->kind == LOAD_TEXTURE) {
            char path[64];
            toDiscName(path, tex->name);
            debugNull(path, 0);
            sub_18A50(tex->name, (TexRef *)tex->unk10, tex->unk14);
        }
        tex = tex->next;
        count++;
        loadProgressSet((float)count / (float)dword_6DC2D8);
    }
    loadProgressSet(1.0f);
}

void sub_639E0(char *name, void *data)
{
    LoadFile *file;
    if (!sub_630C0(name)) {
        file = &unk_6D7C88[dword_6F0B00++];
        file->kind = LOAD_FILE;
        file->flags = 0;
        file->key = pakOpenStream(name);
        file->name = name;
        file->data = data;
        file->next = 0;
        sub_63040(file);
    }
}

void sub_63A40(char *name, void *data)
{
    char path[512];
    LoadFile *file;
    if (!sub_631C0(name)) {
        file = &unk_6D7C88[dword_6F0B00++];
        file->kind = LOAD_MODEL;
        file->flags = 0;
        sprintf(path, "assets/ts/models/%s/xbox/output/%s.xbr", name, sub_62FB0(name));
        file->key = pakOpenStream(path);
        file->name = name;
        file->data = data;
        file->next = 0;
        sub_63040(file);
    }
}

void sub_63AF0(char *name)
{
    LoadFile *file;
    if (!sub_63290(name)) {
        file = &unk_6D7C88[dword_6F0B00++];
        file->name = name;
        file->kind = LOAD_6;
        file->flags = 0;
        file->key = 0;
        file->data = 0;
        file->next = 0;
        sub_63040(file);
    }
}

void sub_63B40(char *name, void *data)
{
    char path[128];
    LoadFile *file;
    if (!sub_63310(name)) {
        file = &unk_6D7C88[dword_6F0B00++];
        file->kind = LOAD_TEXTURE;
        file->flags = 0;
        toDiscName(path, name);
        file->key = pakOpenStream(path);
        file->name = name;
        file->data = data;
        file->next = 0;
        sub_63040(file);
    }
}
