#include <string.h>
#include <stdio.h>
#include "model.h"
#include "system.h"
#include "draw.h"
#include "pak.h"
#include "game.h"
#include "loading.h"
#include "blocks.h"
#include "worldcalls.h"

/* memstreamblock.c: two pools of fixed size buffers that models are streamed into */

typedef struct {
    char        *mem;       /* 0x00 */
    int          arg;       /* 0x04 */
    int          used;      /* 0x08 */
    int        (*callback)(char *mem, int index, int arg, int freeIt);
    int          model;     /* 0x10, -1 = none */
    int          loaded;    /* 0x14 */
    int          stream;    /* 0x18 */
    int          pos;       /* 0x1C */
    int          size;      /* 0x20 */
    int          unk24;
    ObjModel *header;    /* 0x28 */
    int          state;     /* 0x2C */
} StreamBlock;

typedef struct {
    int    count;
    int    size;
    char  *mem;
    StreamBlock *blocks;
} BlockPool;

static BlockPool g_blockPools[2];


void  debugNull();
static ObjPartTex *dword_6B83F8;      /* the model that was read last */
static ObjModel *dword_6B83FC;
char *sub_9E610(int model);

extern struct { int level, size; } dword_4C81C0[13];

/* memory a level needs for its blocks, in steps of 2 KB; -1 = not in the table */
int sub_3EE30(void)
{
    int i;
    for (i = 0; i < 13; i++) {
        if (dword_4C81C0[i].level == dword_79094C)
            return (dword_4C81C0[i].size + 2047) & ~2047;
    }
    return -1;
}

void blockClearPools(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        g_blockPools[i].count = 0;
        g_blockPools[i].size = 0;
        g_blockPools[i].mem = 0;
        g_blockPools[i].blocks = 0;
    }
}

void blockFreeAll(int pool)
{
    int i;
    for (i = 0; i < g_blockPools[pool].count; i++) {
        StreamBlock *b = &g_blockPools[pool].blocks[i];
        if (b->used)
            b->callback(b->mem, i, b->arg, 1);
        b->used = 0;
        b->model = -1;
        b->unk24 = -1;
        b->loaded = 0;
        b->header = 0;
        b->stream = -1;
    }
}

void blockFreePools(void)
{
    int i;
    for (i = 0; i < 2; i++)
        blockFreeAll(i);
}

void blockForgetPool(void)
{
    g_blockPools[0].mem = 0;
    g_blockPools[0].blocks = 0;
}

void blockInitPool(int pool, int count, int size)
{
    int i;
    g_blockPools[pool].count = count;
    g_blockPools[pool].size = size;
    g_blockPools[pool].mem = memAllocAligned(128, count * size, 1);
    g_blockPools[pool].blocks = memAlloc(count * sizeof(StreamBlock), 1);
    memset(g_blockPools[pool].blocks, 0, count * sizeof(StreamBlock));
    for (i = 0; i < count; i++)
        g_blockPools[pool].blocks[i].mem = g_blockPools[pool].mem + i * size;
    blockFreeAll(pool);
}

void blockInit(int count, int size)
{
    blockInitPool(0, count, size);
}

int blockAlloc(void **mem, int (*callback)(), int arg)
{
    int i;
    int count = g_blockPools[0].count;
    StreamBlock *b;

    for (i = 0; i < count; i++) {
        b = &g_blockPools[0].blocks[i];
        if (!b->used)
            goto found;
    }
    for (i = 0; i < count; i++) {
        b = &g_blockPools[0].blocks[i];
        if (b->callback && b->callback(b->mem, i, b->arg, 0))
            goto found;
    }
    *mem = 0;
    return -1;
found:
    b->callback = callback;
    b->used = 1;
    b->arg = arg;
    *mem = b->mem;
    return b - g_blockPools[0].blocks;
}

void blockFree(void *mem)
{
    int i;
    for (i = 0; i < g_blockPools[0].count; i++) {
        StreamBlock *b = &g_blockPools[0].blocks[i];
        if (b->mem == mem) {
            b->callback(b->mem, i, b->arg, 1);
            b->used = 0;
            b->callback = 0;
            return;
        }
    }
}

int blockGetSize(void) { return g_blockPools[0].size; }
void *blockGetMem(void) { return g_blockPools[0].mem; }

static __inline void textureRelease(ObjPartTex *t)
{
    if (!(t->flags & 0x40000))
        texRelease(t->texture);
}

void blockUnloadModel(int pool, int index)
{
    StreamBlock *b = &g_blockPools[pool].blocks[index];
    if (b->model != -1) {
        ModelInfo *info = &dword_791D4C[word_78B860[b->model]];
        if (b->stream >= 0) {
            streamClose(b->stream);
            b->stream = -1;
        }
        if (b->header) {
            int i;
            for (i = 0; b->header->partTex; i++) {
                if (b->header->partTex[i].texture == -1)
                    break;
                textureRelease(&b->header->partTex[i]);
            }
            debugNull();
            b->header = 0;
            info->header = 0;
        }
    }
    b->model = -1;
    b->unk24 = -1;
}

typedef struct BlockFile { int textures, header, materials; } BlockFile;    /* where the parts are in what was read, 0 = none */
#define PART(file, offset) ((offset) ? (void *)((char *)(file) + (offset)) : 0)

/* starts to read the next texture; 0 when there is none left */
static __forceinline int nextTexture(StreamBlock *b, ObjPartTex *list)
{
    char path[200];
    int k = b->unk24 + 1;

    for (; b->header->partTex[k].texture != -1; k++) {
        if (list[k].flags & 0x40000) {
            b->unk24 = k;
            sprintf(path, "textures/%06x%s", list[k].texture, ".xbt");
            b->size = (pakFileSize(path) + 2047) & ~2047;
            b->stream = pakGetSortKey(path, 0, "d:/build/game/mem/memstreamblock.c", 440);
            sub_29850(b->stream, b->mem + b->pos, 0, b->size);
            return 1;
        }
    }
    return 0;
}

/* the models that are being read into blocks, each tick: first the model itself, then its textures one after the other */
/* NONMATCHING: 8 of 251 instructions (6 without registers), in nextTexture: the address of the list is copied once more, and the place of the entry that is found is worked out again.
   The same in 1,000 own runs on made-up valid records (248 of 251 instructions): a check with scratch tools, no verdict; differential test: INCOMPLETE with seeds 1, 77 and 5303 (25 to 37% executed, nothing different) */
void sub_3F050(void)
{
    int pool, i;

    for (pool = 0; pool < 2; pool++) {
        for (i = 0; i < g_blockPools[pool].count; i++) {
            StreamBlock *b = &g_blockPools[pool].blocks[i];
            if (b->model == -1 || b->loaded)
                continue;
            if (b->state) {
                b->state -= dword_4E7940;
                if (b->state <= 0) {
                    b->state = 0;
                    sub_29850(b->stream, b->mem, 0, b->size);
                }
            } else if (streamIsDone(b->stream)) {
                ModelInfo *info = &dword_791D4C[word_78B860[b->model]];
                streamClose(b->stream);
                b->stream = -1;
                if (!b->header) {
                    BlockFile *file = (BlockFile *)g_blockPools[pool].blocks[i].mem;
                    b->header = PART(file, file->header);
                    b->header->partTex = PART(file, file->textures);
                    b->header->materials = PART(file, file->materials);
                    b->pos += b->size;
                    b->size = 0;
                    dword_6B83F8 = b->header->partTex;
                    dword_6B83FC = b->header;
                    info->header = b->header;
                    sub_8DF60(b->header, (int *)file);
                    sub_8DD10(b->header->materials, file, (struct TexRef *)b->header->partTex);
                    if (b->header->partTex) {
                        int k;
                        for (k = 0; b->header->partTex[k].texture != -1; k++) {
                            ObjPartTex *t = &b->header->partTex[k];
                            if (t->texture != 0x40000000 && (t->flags & 0x200000)) {
                                if (t->flags & 0x10000000) {
                                    t->texture = (int)PART(file, t->texture);
                                    sub_18A30((void *)t->texture, (struct TexRef *)t, &t->texture);
                                } else {
                                    t->flags |= 0x40000;
                                }
                            }
                        }
                    }
                }
                if (b->header) {
                    ObjPartTex *list = b->header->partTex;
                    if (list) {
                        if (b->unk24 >= 0) {
                            char *data = b->mem + b->pos;
                            ObjPartTex *t = &list[b->unk24];
                            t->flags &= ~0x40000;
                            b->pos += b->size;
                            b->size = 0;
                            sub_18A30(data, (struct TexRef *)t, &t->texture);
                        }
                        if (nextTexture(b, b->header->partTex))
                            continue;
                    }
                    b->loaded = 1;
                }
            }
        }
    }
}

int blockGetModel(int pool, int index) { return g_blockPools[pool].blocks[index].model; }

void blockLoadModel(int pool, int index, int model)
{
    char path[200];
    StreamBlock *b = &g_blockPools[pool].blocks[index];
    if (b->model != model) {
        char *name;
        blockUnloadModel(pool, index);
        b->model = model;
        b->loaded = 0;
        b->header = 0;
        name = sub_9E610(model);
        sprintf(path, "assets/ts/models/%s/xbox/output/%s.xbr", name, sub_62FB0(name));
        b->pos = 0;
        b->size = (pakFileSize(path) + 2047) & ~2047;
        b->stream = pakGetSortKey(path, 0, "d:/build/game/mem/memstreamblock.c", 527);
        b->unk24 = -1;
        b->state = 4;
    }
}

int blockIsLoaded(int pool, int index) { return g_blockPools[pool].blocks[index].loaded; }

int blockIsLoading(int pool, int index)
{
    StreamBlock *b = &g_blockPools[pool].blocks[index];
    return b->model != -1 && !b->loaded;
}

int blockAnyLoading(int pool, int first, int count)
{
    int i;
    for (i = first; i < first + count; i++)
        if (blockIsLoading(pool, i))
            return 1;
    return 0;
}

int blockFindModel(int pool, int first, int count, int model)
{
    int i;
    for (i = first; i < first + count; i++)
        if (g_blockPools[pool].blocks[i].model == model && model != -1)
            return i;
    return -1;
}

ObjModel *blockGetHeader(int pool, int index) { return g_blockPools[pool].blocks[index].header; }

void blockInitSingle(int size)
{
    if (!g_blockPools[0].mem && !g_blockPools[0].blocks)
        blockInitPool(0, 1, size + 0x8000);
}

void blockStopStreams(void)
{
    int pool, i;
    for (pool = 0; pool < 2; pool++) {
        for (i = 0; i < g_blockPools[pool].count; i++) {
            StreamBlock *b = &g_blockPools[pool].blocks[i];
            if (b->model != -1 && !b->loaded)
                streamClose(g_blockPools[pool].blocks[i].stream);
        }
    }
}

void blockShutdown(void)
{
    int i;
    blockStopStreams();
    for (i = 0; i < 2; i++)
        blockFreeAll(i);
}
