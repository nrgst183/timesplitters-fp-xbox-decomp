#ifndef BLOCKS_H
#define BLOCKS_H
#include "model.h"
/* pools of memory blocks with a model in each, src/a/block.c */
void blockInitPool(int pool, int count, int size);
void blockInitSingle(int size);
void blockLoadModel(int pool, int index, int model);
void blockUnloadModel(int pool, int index);
int blockGetModel(int pool, int index);
ObjModel *blockGetHeader(int pool, int index);
int blockIsLoaded(int pool, int index);
int blockIsLoading(int pool, int index);
int blockAnyLoading(int pool, int first, int count);
int blockFindModel(int pool, int first, int count, int model);
#endif
