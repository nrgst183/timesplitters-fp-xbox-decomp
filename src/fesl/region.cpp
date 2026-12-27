/* flags: /GS */
/* a region of the server (the original's name of the file is not known) */
#include "fesl/gamebrowser.h"

void RegionImpl::sub_3BF9F0(RegionRecord *record, GameBrowserImpl *games)
{
    browser = games;
    nameText.sub_3BB690(record->name);
    localeText.sub_3BB690(record->locale);
    number.value = record->id;
}

char *RegionImpl::locale()
{
    return localeText.mBuffer;
}

RegionImpl::RegionImpl() : number(0)
{
    browser = 0;
}

RegionImpl::~RegionImpl()
{
    browser = 0;
}
