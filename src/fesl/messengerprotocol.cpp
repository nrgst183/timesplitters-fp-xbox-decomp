/* flags: /GS */
/* the messages of the messenger (the original's name of the file is not known) */
#include "fesl/protocol.h"

static char *numberTag = "ID";
static MessengerProtocol protocol;

void MessengerProtocol::setNumber(FeslBuffer *message, int question)
{
    message->sub_3ABE80(numberTag, question);
}

int MessengerProtocol::number(FeslBuffer *message)
{
    return message->sub_3ABEB0(numberTag, 0);
}

int MessengerProtocol::error(FeslBuffer *message)
{
    return message->flags;
}

FeslService *MessengerProtocol::service(ServiceHubImpl *hub, FeslBuffer *message)
{
    return (FeslService *)hub->mMessengerService;
}

Protocol *sub_3B8320()
{
    return &protocol;
}
