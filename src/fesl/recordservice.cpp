/* flags: /GS */
/* the questions about records of our own, "recp" (the original's name of the file is not known). Nobody makes this service: ServiceHubImpl::mRecordService stays 0, and the linker left out
   its functions. What the program still has are the kinds of its messages with their start functions, and the list of them, which nothing reads */
#include "fesl/servicetag.h"

static const char *service = "recp";

static ServiceTag addRecordTag(service, "AddRecord");
static ServiceTag getRecordTag(service, "GetRecord");
static ServiceTag updateRecordTag(service, "UpdateRecord");
static ServiceTag transactionExceptionTag(service, "TransactionException");

ServiceTag *recordTags[] = { &addRecordTag, &getRecordTag, &updateRecordTag, &transactionExceptionTag, 0 };
