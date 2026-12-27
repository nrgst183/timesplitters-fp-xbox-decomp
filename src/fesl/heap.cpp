/* flags: /GS */
/* new and delete of the library's objects (the original's name of the file is not known; it is not that of the allocator, whose sub_3ABBE0 is called here and not inlined) */
#include "fesl/base.h"

void *FeslHeap::operator new(unsigned int size)
{
    return sub_3ABBE0()->alloc(size, 0);
}

void FeslHeap::operator delete(void *object, unsigned int size)
{
    sub_3ABBE0()->release(object, 0);
}
