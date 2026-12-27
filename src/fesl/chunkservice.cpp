/* flags: /GS */
/* long answers come in pieces: asks for the next one, or for no more (the original's name of the file is not known) */
#include <string.h>
#include "fesl/servicehub.h"
#include "fesl/service.h"

/* tables 0x4B47F8, 0x4B544C at 4 */
class ChunkServiceImpl : public FeslPages, public HubUser, public FeslHeap {
public:
    ChunkServiceImpl(ServiceHubImpl *newHub) : HubUser(newHub) {}
    virtual FeslSender *sender();                                   /* 0x3B1670, folded */
    virtual const ServiceTag *tag(FeslBuffer *message);             /* 0x3B0AB0 */
    virtual void more(FeslBuffer *question);                        /* 0x3B0A50 */
    virtual void end(FeslBuffer *question);                         /* 0x3B0A80 */
};
ASSERT_SIZE(ChunkServiceImpl, 12);

static const char *service = "chunk";

static ServiceTag getNextChunkTag(service, "GetNextChunk");
static ServiceTag expireAllChunksTag(service, "ExpireAllChunks");

static ServiceTag *tags[] = { &getNextChunkTag, &expireAllChunksTag, 0 };

/* every question begins with its name */
static inline void begin(FeslBuffer *question, const char *name)
{
    question->sub_3AC070();
    question->kind = 'chnk';
    question->sub_3ABFC0("TXN", name);
}

void ChunkServiceImpl::more(FeslBuffer *question)
{
    begin(question, getNextChunkTag.text);
}

void ChunkServiceImpl::end(FeslBuffer *question)
{
    begin(question, expireAllChunksTag.text);
}

const ServiceTag *ChunkServiceImpl::tag(FeslBuffer *message)
{
    char name[32];

    if (!message->sub_3AC030("TXN", name, sizeof(name)))
        return 0;
    for (ServiceTag **t = tags; *t; t++) {
        if (strcmp((*t)->text, name) == 0)
            return *t;
    }
    return 0;
}

FeslSender *ChunkServiceImpl::sender()
{
    return getHub()->sub_3AA780();
}

extern "C" FeslPages *sub_3B0BA0(ServiceHubImpl *hub)
{
    return new ChunkServiceImpl(hub);
}
