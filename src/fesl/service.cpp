/* flags: /GS */
/* what all services have in common (the original's name of the file is not known) */
#include "fesl/service.h"

FeslService::~FeslService()
{
}

/* who wants to know the state of the connection of this service */
void FeslService::sub_3AE450(FeslStateListener *who, int arg)
{
    TransactorImpl *transactor = (TransactorImpl *)sender();

    transactor->states->add(who, arg);
}
