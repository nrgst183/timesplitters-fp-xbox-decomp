/* flags: /GS */
/* the messages of the theater, the server of the matches (the original's name of the file is not known) */
#include "fesl/protocol.h"

static char *numberTag = "TID";
static TheaterProtocol protocol;

void TheaterProtocol::setNumber(FeslBuffer *message, int question)
{
    message->sub_3ABE80(numberTag, question);
}

int TheaterProtocol::number(FeslBuffer *message)
{
    return message->sub_3ABEB0(numberTag, 0);
}

int TheaterProtocol::error(FeslBuffer *message)
{
    return message->flags;
}

FeslService *TheaterProtocol::service(ServiceHubImpl *hub, FeslBuffer *message)
{
    return (FeslService *)hub->mTheaterService;
}

Protocol *sub_3B9820()
{
    return &protocol;
}
