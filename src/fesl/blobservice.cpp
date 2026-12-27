/* flags: /GS */
/* maps and replays on the server */
#include <stdio.h>
#include <string.h>
#include <xtl.h>
#include "fesl/servicehub.h"
#include "fesl/service.h"
#include "fesl/matches.h"
#include "fesl/tagfield.h"
#include "fesl/blobquery.h"
#define SOURCE FESL_SOURCE("blobservice.cpp")
#define ANY (-1)                                                    /* a value that is not asked for */
#define LARGEST_BLOB 0x19000
#define MOST_RECORDS 20000

/* tables 0x4B3C64, 0x4B544C at 4 */
class BlobServiceImpl : public FeslBlobs, public HubUser, public FeslHeap {
public:
    BlobServiceImpl(ServiceHubImpl *newHub) : HubUser(newHub) {}
    virtual FeslSender *sender();                                   /* 0x3B1670, folded */
    virtual const ServiceTag *tag(FeslBuffer *message);             /* 0x3ACD80 */
    virtual void add(FeslBuffer *question, BlobOwner *owner, int kind, void *data, int size, BlobInfo *info);       /* 0x3ACE40 */
    virtual void remove(FeslBuffer *question, __int64 id);          /* 0x3ACC30 */
    virtual void change(FeslBuffer *question, __int64 id, bool resetDownloads, const char **removed, int numRemoved, BlobInfo *info);       /* 0x3AD0D0 */
    virtual void replace(FeslBuffer *question, __int64 id, void *data, int size, const char *version);              /* 0x3AD310 */
    virtual void rate(FeslBuffer *question, __int64 id, int rating);        /* 0x3ACC80 */
    virtual void info(FeslBuffer *question, __int64 id);            /* 0x3ACCE0 */
    virtual void fetch(FeslBuffer *question, __int64 id);           /* 0x3ACD30 */
    virtual void search(FeslBuffer *question, int ratingMin, int ratingMax, int downloadsMin, int downloadsMax, int max, int perChunk, BlobQuery *query);       /* 0x3AD380 */
    virtual void topRatings(FeslBuffer *question, int ratingMin, int ratingMax, int count, int period, int periodsPast, int perChunk, BlobQuery *query);        /* 0x3AD6C0 */
    virtual void topDownloads(FeslBuffer *question, int downloadsMin, int downloadsMax, int count, int period, int periodsPast, int perChunk, BlobQuery *query);        /* 0x3AD770 */
    void sub_3AD020(FeslBuffer *question, void *data, int size);    /* the content, base 64 */
    void sub_3AD420(FeslBuffer *question, int max, int perChunk, BlobQuery *query);     /* what has to fit */
};
ASSERT_SIZE(BlobServiceImpl, 12);

static const char *service = "blob";

static ServiceTag addBlobTag(service, "AddBlob");
static ServiceTag removeBlobTag(service, "RemoveBlob");
static ServiceTag updateBlobInfoTag(service, "UpdateBlobInfo");
static ServiceTag updateBlobContentTag(service, "UpdateBlobContent");
static ServiceTag updateBlobRatingTag(service, "UpdateBlobRating");
static ServiceTag getBlobInfoTag(service, "GetBlobInfo");
static ServiceTag getBlobContentTag(service, "GetBlobContent");
static ServiceTag listBlobInfoTag(service, "ListBlobInfo");
static ServiceTag topNBlobDownloadsTag(service, "TopNBlobDownloads");
static ServiceTag topNBlobRatingsTag(service, "TopNBlobRatings");

static ServiceTag *tags[] = {
    &addBlobTag, &removeBlobTag, &updateBlobInfoTag, &updateBlobContentTag, &updateBlobRatingTag,
    &getBlobInfoTag, &getBlobContentTag, &listBlobInfoTag, &topNBlobDownloadsTag, &topNBlobRatingsTag, 0
};

/* so many letters are so many bytes in base 64 */
static inline unsigned int base64Length(unsigned int size)
{
    return (size + 2) / 3 * 4;
}

/* the next pair of an entry; false at the end */
bool BlobEntry::pair(char *pairName, int nameSize, char *value, int valueSize)
{
    char field[64];

    if (message) {
        if (index > -1)
            sprintf(field, "blobs.%d.attributes.%d.name", index, unk224);
        else
            sprintf(field, "attributes.%d.name", unk224);
        if (message->sub_3AC030(field, pairName, nameSize)) {
            if (index > -1)
                sprintf(field, "blobs.%d.attributes.%d.value", index, unk224);
            else
                sprintf(field, "attributes.%d.value", unk224);
            message->sub_3AC030(field, value, valueSize);
            unk224++;
            return true;
        }
    }
    return false;
}

BlobData::BlobData(OnlineMessage *m)
{
    message = m;
    id = message->sub_3ABEE0("blobId", -1);
    size = message->sub_3ABEB0("size", -1) / 4 * 3 - 1;
}

bool BlobData::copy(void *dst, int size)
{
    char *text = (char *)sub_3ABBE0()->alloc(base64Length(size) + 1, 2);

    if (!text) {
        sub_3AA340()->print(0, "--- out of memory\n");
        FESL_ASSERT(false, 526);
        return false;
    }
    if (!message->sub_3AC030("content", text, base64Length(size) + 1)) {
        sub_3ABBE0()->release(text, 0);
        return false;
    }
    sub_3BA3C0((size + 2) / 3 * 4, text, (char *)dst);
    sub_3ABBE0()->release(text, 0);
    return true;
}

BlobList::BlobList(OnlineMessage *m)
{
    message = m;
    more = message->sub_3ABF70("nextChunkFlag", false);
    index = 0;
}

/* the next entry. Oddities of the original: ownerType and updateDate are read without their place in the list, and the date may be longer than its room */
bool BlobList::next(BlobEntry *entry)
{
    char field[64];
    char date[12];
    char number[64];
    float rating;

    sprintf(field, "blobs.%d.blobId", index);
    entry->id = message->sub_3ABEE0(field, -1);
    if (entry->id == -1)
        return false;
    sprintf(field, "blobs.%d.ownerId", index);
    entry->owner.id = message->sub_3ABEE0(field, -1);
    sprintf(field, "blobs.%d.ownerType", index);
    entry->owner.kind = message->sub_3ABEB0("ownerType", -1);
    sprintf(field, "blobs.%d.type", index);
    entry->type = message->sub_3ABEB0(field, -1);
    sprintf(field, "blobs.%d.formatType", index);
    entry->formatType = message->sub_3ABEB0(field, -1);
    sprintf(field, "blobs.%d.iconId", index);
    entry->iconId = message->sub_3ABEE0(field, -1);
    date[0] = 0;
    sprintf(field, "blobs.%d.createDate", index);
    message->sub_3AC030(field, date, 32);
    entry->createDate.sub_3BA620(date);
    sprintf(field, "blobs.%d.updateDate", index);
    message->sub_3AC030("updateDate", date, 32);
    entry->updateDate.sub_3BA620(date);
    sprintf(field, "blobs.%d.creator", index);
    message->sub_3AC030(field, entry->author, sizeof(entry->author));
    sprintf(field, "blobs.%d.name", index);
    message->sub_3AC030(field, entry->name, sizeof(entry->name));
    sprintf(field, "blobs.%d.downloadCount", index);
    entry->downloadCount = message->sub_3ABEB0(field, -1);
    sprintf(field, "blobs.%d.rating", index);
    message->sub_3AC030(field, number, sizeof(number));
    sscanf(number, "%f", &rating);
    entry->rating = rating;
    sprintf(field, "blobs.%d.reviewCount", index);
    entry->reviewCount = message->sub_3ABEB0(field, -1);
    sprintf(field, "blobs.%d.version", index);
    message->sub_3AC030(field, entry->version, sizeof(entry->version));
    sprintf(field, "blobs.%d.shortDescription", index);
    message->sub_3AC030(field, entry->shortDescription, sizeof(entry->shortDescription));
    sprintf(field, "blobs.%d.longDescription", index);
    message->sub_3AC030(field, entry->text, sizeof(entry->text));
    sprintf(field, "blobs.%d.locale", index);
    message->sub_3AC030(field, entry->locale, 32);
    entry->unk224 = 0;
    entry->message = message;
    entry->index = index;
    index++;
    return true;
}

BlobInfo::BlobInfo()
{
    formatType = 0;
    iconId = -1;
    creator = 0;
    name = 0;
    version = 0;
    shortDescription = 0;
    longDescription = 0;
    locale = 0;
    attributes = 0;
    numAttributes = 0;
}

void BlobInfo::setKind(int kind)
{
    formatType = kind;
}

void BlobInfo::setAuthor(const char *text)
{
    creator = text;
}

void BlobInfo::setName(const char *text)
{
    name = text;
}

void BlobInfo::setVersion(const char *text)
{
    version = text;
}

void BlobInfo::setText(const char *text)
{
    longDescription = text;
}

BlobQuery::BlobQuery()
{
    owner = 0;
    type = ANY;
    createStart = 0;
    createEnd = 0;
    updateStart = 0;
    updateEnd = 0;
    name = 0;
    caseSensitive = true;
    wildcards = false;
    minSize = ANY;
    maxSize = ANY;
    filters = 0;
    numFilters = 0;
}

void BlobQuery::sub_3ACB30(bool on)
{
    caseSensitive = on;
}

void BlobQuery::sub_3ACB40(bool on)
{
    wildcards = on;
}

void BlobInfo::setPairs(NetPair *pairs, int count)
{
    attributes = pairs;
    numAttributes = count;
}

BlobEntry::BlobEntry()
{
    message = 0;
    id = -1;
    owner.id = -1;
    owner.kind = 1;
    type = -1;
    formatType = -1;
    iconId = -1;
    author[0] = 0;
    name[0] = 0;
    downloadCount = 0;
    rating = -1.0f;
    reviewCount = -1;
    version[0] = 0;
    shortDescription[0] = 0;
    text[0] = 0;
    locale[0] = 0;
    unk224 = 0;
    index = -1;
}

/* every question begins with its name */
static inline void begin(FeslBuffer *question, const char *name)
{
    question->sub_3AC070();
    question->kind = 'blob';
    question->sub_3ABFC0("TXN", name);
}

void BlobServiceImpl::remove(FeslBuffer *question, __int64 id)
{
    begin(question, removeBlobTag.text);
    question->sub_3AC400("blobId", id);
}

void BlobServiceImpl::rate(FeslBuffer *question, __int64 id, int rating)
{
    begin(question, updateBlobRatingTag.text);
    question->sub_3AC400("blobId", id);
    question->sub_3ABE80("rating", rating);
}

void BlobServiceImpl::info(FeslBuffer *question, __int64 id)
{
    begin(question, getBlobInfoTag.text);
    question->sub_3AC400("blobId", id);
}

void BlobServiceImpl::fetch(FeslBuffer *question, __int64 id)
{
    begin(question, getBlobContentTag.text);
    question->sub_3AC400("blobId", id);
}

const ServiceTag *BlobServiceImpl::tag(FeslBuffer *message)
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

void BlobServiceImpl::add(FeslBuffer *question, BlobOwner *owner, int kind, void *data, int size, BlobInfo *info)
{
    begin(question, addBlobTag.text);
    question->sub_3AC400("ownerId", owner->id);
    question->sub_3ABE80("ownerType", owner->kind);
    question->sub_3ABE80("type", kind);
    question->sub_3ABE80("formatType", info->formatType);
    question->sub_3AC400("iconId", info->iconId);
    question->sub_3ABFC0("creator", info->creator);
    question->sub_3ABFC0("name", info->name);
    question->sub_3ABFC0("version", info->version);
    question->sub_3ABFC0("shortDescription", info->shortDescription);
    question->sub_3ABFC0("longDescription", info->longDescription);
    question->sub_3ABFC0("locale", info->locale);
    sub_3AD020(question, data, size);
    question->sub_3ABE80("attributes.[]", info->numAttributes);
    for (unsigned int i = 0; i < info->numAttributes; i++) {
        char field[64] = "";

        sprintf(field, "attributes.%d.name", i);
        question->sub_3ABFC0(field, info->attributes[i].name);
        sprintf(field, "attributes.%d.type", i);
        question->sub_3ABE80(field, 0);
        sprintf(field, "attributes.%d.value", i);
        question->sub_3ABFC0(field, info->attributes[i].value);
    }
}

void BlobServiceImpl::sub_3AD020(FeslBuffer *question, void *data, int size)
{
    int length = base64Length(size);
    char *text = (char *)sub_3ABBE0()->alloc(length + 1, 2);

    if (!text) {
        sub_3AA340()->print(0, "--- out of memory\n");
        FESL_ASSERT(false, 383);
        return;
    }
    sub_3BA270(size, (const char *)data, text);
    question->sub_3AC460("content", text, length + 1);
    sub_3ABBE0()->release(text, 0);
    question->sub_3ABE80("size", size);
}

/* only what is given is changed */
void BlobServiceImpl::change(FeslBuffer *question, __int64 id, bool resetDownloads, const char **removed, int numRemoved, BlobInfo *info)
{
    unsigned int i;

    begin(question, updateBlobInfoTag.text);
    question->sub_3AC400("blobId", id);
    if (info->formatType > -1)
        question->sub_3ABE80("formatType", info->formatType);
    if (info->iconId > -1)
        question->sub_3AC400("iconId", info->iconId);
    if (info->creator)
        question->sub_3ABFC0("creator", info->creator);
    if (info->name)
        question->sub_3ABFC0("name", info->name);
    if (info->version)
        question->sub_3ABFC0("version", info->version);
    if (info->shortDescription)
        question->sub_3ABFC0("shortDescription", info->shortDescription);
    if (info->longDescription)
        question->sub_3ABFC0("longDescription", info->longDescription);
    if (info->locale)
        question->sub_3ABFC0("locale", info->locale);
    if (resetDownloads)
        question->sub_3ABE80("downloadCount", 0);
    question->sub_3ABE80("attributes.[]", info->numAttributes);
    for (i = 0; i < info->numAttributes; i++) {
        char field[64] = "";

        sprintf(field, "attributes.%d.name", i);
        question->sub_3ABFC0(field, info->attributes[i].name);
        sprintf(field, "attributes.%d.type", i);
        question->sub_3ABE80(field, 0);
        sprintf(field, "attributes.%d.value", i);
        question->sub_3ABFC0(field, info->attributes[i].value);
    }
    question->sub_3ABE80("removeAttributes.[]", numRemoved);
    for (i = 0; i < (unsigned int)numRemoved; i++) {
        char field[64] = "";

        sprintf(field, "removeAttributes.%d", i);
        question->sub_3ABFC0(field, removed[i]);
    }
}

void BlobServiceImpl::replace(FeslBuffer *question, __int64 id, void *data, int size, const char *version)
{
    begin(question, updateBlobContentTag.text);
    question->sub_3AC400("blobId", id);
    sub_3AD020(question, data, size);
    question->sub_3ABFC0("version", version);
}

void BlobServiceImpl::search(FeslBuffer *question, int ratingMin, int ratingMax, int downloadsMin, int downloadsMax, int max, int perChunk, BlobQuery *query)
{
    begin(question, listBlobInfoTag.text);
    sub_3AD420(question, max, perChunk, query);
    if (ratingMin > ANY)
        question->sub_3ABE80("ratingMin", ratingMin);
    if (ratingMax > ANY)
        question->sub_3ABE80("ratingMax", ratingMax);
    if (downloadsMin > ANY)
        question->sub_3ABE80("downloadMin", downloadsMin);
    if (downloadsMax > ANY)
        question->sub_3ABE80("downloadMax", downloadsMax);
}

void BlobServiceImpl::sub_3AD420(FeslBuffer *question, int max, int perChunk, BlobQuery *query)
{
    char date[12];

    if (query->owner) {
        question->sub_3AC400("ownerId", query->owner->id);
        question->sub_3ABE80("ownerType", query->owner->kind);
    }
    question->sub_3ABE80("chunkSize", perChunk);
    if (query->type > ANY)
        question->sub_3ABE80("type", query->type);
    date[0] = 0;
    if (query->createStart) {
        sprintf(date, "%02d/%02d/%4d", query->createStart->month, query->createStart->day, query->createStart->year);
        question->sub_3ABFC0("createDateStart", date);
    }
    if (query->createEnd) {
        sprintf(date, "%02d/%02d/%4d", query->createEnd->month, query->createEnd->day, query->createEnd->year);
        question->sub_3ABFC0("createDateEnd", date);
    }
    if (query->updateStart) {
        sprintf(date, "%02d/%02d/%4d", query->updateStart->month, query->updateStart->day, query->updateStart->year);
        question->sub_3ABFC0("updateDateStart", date);
    }
    if (query->updateEnd) {
        sprintf(date, "%02d/%02d/%4d", query->updateEnd->month, query->updateEnd->day, query->updateEnd->year);
        question->sub_3ABFC0("updateDateEnd", date);
    }
    if (query->name)
        question->sub_3ABFC0("name", query->name);
    question->sub_3ABF30("nameCaseSensitive", query->caseSensitive);
    question->sub_3ABF30("nameWildcardMatch", query->wildcards);
    if (query->minSize > ANY)
        question->sub_3ABE80("sizeMin", query->minSize);
    else
        question->sub_3ABE80("sizeMin", 0);
    if (query->maxSize > ANY)
        question->sub_3ABE80("sizeMax", query->maxSize);
    else
        question->sub_3ABE80("sizeMax", LARGEST_BLOB);
    if (max > ANY)
        question->sub_3ABE80("maxRecords", max);
    else
        question->sub_3ABE80("maxRecords", MOST_RECORDS);
    question->sub_3ABE80("searchAttributes.[]", query->numFilters);
    for (unsigned int i = 0; i < query->numFilters; i++) {
        char field[64] = "";

        sprintf(field, "searchAttributes.%d.name", i);
        question->sub_3ABFC0(field, query->filters[i].pair->name);
        sprintf(field, "searchAttributes.%d.value", i);
        question->sub_3ABFC0(field, query->filters[i].pair->value);
        sprintf(field, "searchAttributes.%d.type", i);
        question->sub_3ABE80(field, query->filters[i].unk04);
    }
}

/* the original has the names of this question and the next exchanged */
void BlobServiceImpl::topRatings(FeslBuffer *question, int ratingMin, int ratingMax, int count, int period, int periodsPast, int perChunk, BlobQuery *query)
{
    begin(question, topNBlobDownloadsTag.text);
    sub_3AD420(question, count, perChunk, query);
    if (ratingMin > ANY)
        question->sub_3ABE80("ratingMin", ratingMin);
    if (ratingMax > ANY)
        question->sub_3ABE80("ratingMax", ratingMax);
    if (count > 0)
        question->sub_3ABE80("topN", count);
    if (period > ANY)
        question->sub_3ABE80("periodType", period);
    if (periodsPast > ANY)
        question->sub_3ABE80("periodsPast", periodsPast);
}

void BlobServiceImpl::topDownloads(FeslBuffer *question, int downloadsMin, int downloadsMax, int count, int period, int periodsPast, int perChunk, BlobQuery *query)
{
    begin(question, topNBlobRatingsTag.text);
    sub_3AD420(question, count, perChunk, query);
    if (downloadsMin > ANY)
        question->sub_3ABE80("downloadMin", downloadsMin);
    if (downloadsMax > ANY)
        question->sub_3ABE80("downloadMax", downloadsMax);
    if (count > ANY)
        question->sub_3ABE80("topN", count);
    if (period > ANY)
        question->sub_3ABE80("periodType", period);
    if (periodsPast > ANY)
        question->sub_3ABE80("periodsPast", periodsPast);
}

FeslSender *BlobServiceImpl::sender()
{
    return getHub()->sub_3AA780();
}

extern "C" FeslBlobs *sub_3AD860(ServiceHubImpl *hub)
{
    return new BlobServiceImpl(hub);
}
