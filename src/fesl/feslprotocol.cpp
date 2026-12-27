/* flags: /GS */
/* the messages of the main server: number, question or answer and piece stand in the flags (the original's name of the file is not known) */
#include "fesl/protocol.h"
#define NUMBER 0x00FFFFFF                                           /* the bits of the flags */
#define PIECE 0x30000000
#define FROM_CLIENT 0x80000000                                      /* (guess) */
#define LONGEST 2048                                                /* a longer text goes in pieces */

static char *errorTag = "errorCode";
static char *errorTextTag = "localizedMessage";
static char *sizeTag = "decodedSize";
static FeslProtocol protocol;

int FeslProtocol::number(FeslBuffer *message)
{
    return message->flags & NUMBER;
}

int FeslProtocol::error(FeslBuffer *message)
{
    return message->sub_3ABEB0(errorTag, 0);
}

bool FeslProtocol::errorText(FeslBuffer *message, char *out, int size)
{
    return message->sub_3AC030(errorTextTag, out, size);
}

FeslService *FeslProtocol::service(ServiceHubImpl *hub, FeslBuffer *message)
{
    switch (message->kind) {
    case 'fsys': return (FeslService *)hub->mConnectService;
    case 'acct': return (FeslService *)hub->mAccountService;
    case 'rank': return (FeslService *)hub->mRankingService;
    case 'recp': return (FeslService *)hub->mRecordService;
    case 'club': return (FeslService *)hub->mClubService;
    case 'fdbk': return (FeslService *)hub->feedbackService;
    }
    return 0;
}

unsigned int FeslProtocol::flags(FeslBuffer *message, bool question, bool piece)
{
    unsigned int result = (message->question & NUMBER) | FROM_CLIENT;

    if (piece)
        result |= PIECE;
    return result;
}

bool FeslProtocol::isPiece(FeslBuffer *message)
{
    return (message->flags >> 29) & 1;
}

int FeslProtocol::wholeSize(FeslBuffer *message)
{
    return message->sub_3ABEB0(sizeTag, 0);
}

bool FeslProtocol::tooLong(FeslBuffer *message)
{
    return strlen(message->text) > LONGEST;
}

Protocol *sub_3B60C0()
{
    return &protocol;
}
