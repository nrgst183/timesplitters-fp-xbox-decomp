/* flags: /GS */
/* the library itself: makes each service when it is asked for first */
#include "fesl/connectservice.h"
#include "fesl/ariesudp.h"
#include "fesl/gamebrowser.h"
#include "fesl/messengerconn.h"
#include "fesl/messengerservice.h"
#include "fesl/naming.h"
#include "fesl/platform.h"
#include "fesl/protocol.h"
#include "fesl/theaterservice.h"
#define SOURCE FESL_SOURCE("servicehub.cpp")

#define PORT_MESSENGER 13505
#define PORT_THEATER 14300
#define ERROR_CLOSED -205
#define ERROR_NO_SERVER -203

FeslBlobs *FeslCore::sub_3AA5B0()
{
    if (!impl->blobService)
        impl->blobService = sub_3AD860(impl);
    return impl->blobService;
}

FeslPages *FeslCore::sub_3AA5F0()
{
    if (!impl->chunkService)
        impl->chunkService = sub_3B0BA0(impl);
    return impl->chunkService;
}

unsigned int ServiceHubImpl::sub_3AA630()
{
    return impl->unk334;
}

FeslAccounts *FeslCore::sub_3AA640()
{
    if (!impl->mAccountService)
        impl->mAccountService = sub_3AFB50(impl);
    return impl->mAccountService;
}

FeslFeedback *FeslCore::sub_3AA680()
{
    if (!impl->feedbackService)
        impl->feedbackService = sub_3B1050(impl);
    return impl->feedbackService;
}

FeslStats *FeslCore::sub_3AA6C0()
{
    if (!impl->mRankingService)
        impl->mRankingService = sub_3AE410(impl);
    return impl->mRankingService;
}

FeslClans *FeslCore::sub_3AA700()
{
    if (!impl->mClubService)
        impl->mClubService = sub_3B06A0(impl);
    return impl->mClubService;
}

NetEngine *FeslCore::sub_3AA740()
{
    if (!impl->mGameBrowser)
        impl->mGameBrowser = sub_3B4EF0(impl);
    return impl->mGameBrowser;
}

TransactorImpl *ServiceHubImpl::sub_3AA780()
{
    return mFeslConnTransactor;
}

TransactorImpl *ServiceHubImpl::sub_3AA790()
{
    return mMessengerConnTransactor;
}

TransactorImpl *ServiceHubImpl::sub_3AA7A0()
{
    return mTheaterConnTransactor;
}

void ServiceHubImpl::sub_3AA7B0(int port, unsigned int address)
{
    if (address) {
        feslAddress.ip = address;
        feslAddress.port = port;
        mFeslConnTransactor->states->set(2, 0);

        int error = mFeslConn->sub_3B06F0(&feslAddress, unk338);

        if (error) {
            int status = error;

            mFeslConnTransactor->states->set(0, &status);
        }
    } else {
        unk3C0 = false;

        int error = ERROR_NO_SERVER;

        mFeslConnTransactor->states->set(0, &error);
    }
}

void ServiceHubImpl::sub_3AA850(int *status)
{
    if (mFeslConnTransactor) {
        StateMachine *states = mFeslConnTransactor->states;

        states->set(0, status);
        mFeslConn->sub_3B0750();
    }
    if (mTheaterConnTransactor) {
        StateMachine *states = mTheaterConnTransactor->states;

        states->set(0, status);
        mTheaterConn->sub_3B0750();
    }
    if (mMessengerConnTransactor) {
        StateMachine *states = mMessengerConnTransactor->states;

        states->set(0, status);
        mMessengerConn->sub_3B0750();
    }
}

/* the feedback service is not among them: nobody gives it back (as in the original) */
void ServiceHubImpl::sub_3AA8D0()
{
    int error = ERROR_CLOSED;

    sub_3AA850(&error);
    delete mGameBrowser;
    mGameBrowser = 0;
    delete mDemangler;
    mDemangler = 0;
    delete mTheaterService;
    mTheaterService = 0;
    delete mMessengerService;
    mMessengerService = 0;
    delete mClubService;
    mClubService = 0;
    delete blobService;
    blobService = 0;
    delete chunkService;
    chunkService = 0;
    delete unk358;
    unk358 = 0;
    delete mRecordService;
    mRecordService = 0;
    delete mRankingService;
    mRankingService = 0;
    delete mAccountService;
    mAccountService = 0;
    delete mConnectService;
    mConnectService = 0;
    delete mFeslConnTransactor;
    mFeslConnTransactor = 0;
    delete mMessengerConnTransactor;
    mMessengerConnTransactor = 0;
    delete mTheaterConnTransactor;
    mTheaterConnTransactor = 0;
    delete mSharedConn;
    mSharedConn = 0;
    delete mTheaterConn;
    mTheaterConn = 0;
    delete mMessengerConn;
    mMessengerConn = 0;
    delete mFeslConn;
    mFeslConn = 0;
    delete mFeslNaming;
    mFeslNaming = 0;
    if (!(flags & 1) && sub_3B59D0('open', 0, 0))
        sub_3B5C50(0);
    unk324 = 0;
    unk328 = 0;
    unk32C = 0;
    unk334 = 0;
    lastIdle = 0;
    unk90[0] = 0;
    unkA0[0] = 0;
    platform[0] = 0;
    unkE1[0] = 0;
    unk201[0] = 0;
    unk242[0] = 0;
    unk3C0 = false;
    unk338 = true;
}

void FeslCore::sub_3AAB10()
{
    impl->sub_3AA8D0();
}

void ServiceHubImpl::sub_3AAB20(int error)
{
    int status = error;

    sub_3AA850(&status);
}

void ServiceHubImpl::sub_3AAB40(int port, unsigned int address)
{
    if (address) {
        messengerAddress.ip = address;
        messengerAddress.port = port;
        mMessengerConn->sub_3B06F0(&messengerAddress, false);
    } else {
        int error = ERROR_NO_SERVER;

        mMessengerConnTransactor->states->set(0, &error);
    }
}

void ServiceHubImpl::sub_3AABA0(int port, unsigned int address)
{
    if (address) {
        theaterAddress.ip = address;
        theaterAddress.port = port;
        mTheaterConn->sub_3B06F0(&theaterAddress, false);
    } else {
        int error = ERROR_NO_SERVER;

        mTheaterConnTransactor->states->set(0, &error);
    }
}

void ServiceHubImpl::sub_3AAC00(const char *text)
{
    strncpy(impl->unk283, text, sizeof(unk283) - 1);
}

void FeslCore::sub_3AAC20(const char *name)
{
    sub_3A9CB0(impl->unk90, sizeof(impl->unk90), name);
}

void ServiceHubImpl::sub_3AAC40(FeslSocket *socket)
{
    impl->needSharedConn();
    impl->mSharedConn->setSocket(socket);
}

FeslListener *FeslCore::sub_3AAC70()
{
    impl->needSharedConn();
    return impl->mSharedConn->listener();
}

/* wants work at every idle */
void ServiceHubImpl::sub_3AACA0(FeslIdler *who)
{
    for (int i = 0; i < 8; i++) {
        if (!idlers[i]) {
            idlers[i] = who;
            return;
        }
    }
    FESL_ASSERT(false, 732);
}

/* no more */
void ServiceHubImpl::sub_3AACE0(FeslIdler *who)
{
    for (int i = 0; i < 8; i++) {
        if (idlers[i] == who) {
            idlers[i] = 0;
            return;
        }
    }
    FESL_ASSERT(false, 747);
}

void ServiceHubImpl::sub_3AAD30()
{
    sub_3ABD20()->lock();

    unsigned int now = sub_3ABD20()->now();

    if (now < lastIdle)
        FESL_ASSERT(false, 756);

    unsigned int waited = now - lastIdle;

    if (waited > 10000 && lastIdle > 0)
        sub_3AA340()->print(0, "ServiceHub::Idle starved - %d ms\n", waited);
    lastIdle = now;
    for (int i = 0; i < 8; i++) {
        if (idlers[i])
            idlers[i]->idle(now);
    }
    sub_3ABD20()->unlock();
    if (!(flags & 2))
        sub_3B5E70();
}

/* one step of work, for the game to call */
void FeslCore::sub_3AADE0()
{
    impl->sub_3AAD30();
}

const char *ServiceHubImpl::sub_3AADF0()
{
    return client;
}

const char *ServiceHubImpl::sub_3AAE00()
{
    return unk303;
}

const char *ServiceHubImpl::sub_3AAE10()
{
    return platform[0] ? platform : "XBOX";
}

const char *ServiceHubImpl::sub_3AAE30()
{
    return clientKey;
}

const char *ServiceHubImpl::sub_3AAE40()
{
    return locale;
}

const char *ServiceHubImpl::sub_3AAE50()
{
    return version;
}

/* everything has to be gone by now: sub_3AA8D0 */
ServiceHubImpl::~ServiceHubImpl()
{
    FESL_ASSERT(mGameBrowser == 0, 132);
    FESL_ASSERT(mDemangler == 0, 133);
    FESL_ASSERT(mTheaterService == 0, 134);
    FESL_ASSERT(mMessengerService == 0, 135);
    FESL_ASSERT(mClubService == 0, 136);
    FESL_ASSERT(mRecordService == 0, 137);
    FESL_ASSERT(mRankingService == 0, 138);
    FESL_ASSERT(mAccountService == 0, 139);
    FESL_ASSERT(mConnectService == 0, 140);
    FESL_ASSERT(mFeslConnTransactor == 0, 141);
    FESL_ASSERT(mMessengerConnTransactor == 0, 142);
    FESL_ASSERT(mTheaterConnTransactor == 0, 143);
    FESL_ASSERT(mSharedConn == 0, 144);
    FESL_ASSERT(mTheaterConn == 0, 145);
    FESL_ASSERT(mMessengerConn == 0, 146);
    FESL_ASSERT(mFeslConn == 0, 147);
    FESL_ASSERT(mFeslNaming == 0, 148);
}

void ServiceHubImpl::sub_3AB130()
{
    if (!(flags & 1))
        sub_3B5530(0);
    mFeslNaming = sub_3B7750(this);
    mFeslConn = FeslConn::sub_3B0970();
    mFeslConn->sub_3B0780(true);
    mFeslConnTransactor = new TransactorImpl(this);
    mFeslConn->setReceiver(mFeslConnTransactor);
    mFeslConnTransactor->sub_3B64B0(mFeslConn);
    mFeslConnTransactor->protocol = sub_3B60C0();
    sub_3AACA0(mFeslConnTransactor);
}

void ServiceHubImpl::sub_3AB1E0()
{
    if (mMessengerService)
        return;
    mMessengerConn = FeslConn::sub_3B0970();
    mMessengerConnTransactor = new TransactorImpl(this);
    mMessengerConn->setReceiver(mMessengerConnTransactor);
    mMessengerConnTransactor->sub_3B64B0(mMessengerConn);
    mMessengerConnTransactor->protocol = sub_3B8320();
    sub_3AACA0(mMessengerConnTransactor);
    mMessengerService = sub_3AF230(impl);
    messenger = new MessengerConn(mMessengerService);
}

FeslFriends *FeslCore::sub_3AB2B0()
{
    impl->sub_3AB1E0();
    return impl->mMessengerService;
}

void ServiceHubImpl::sub_3AB2D0()
{
    if (mTheaterService)
        return;
    mTheaterConn = FeslConn::sub_3B0970();
    mTheaterConnTransactor = new TransactorImpl(this);
    mTheaterConn->setReceiver(mTheaterConnTransactor);
    mTheaterConnTransactor->sub_3B64B0(mTheaterConn);
    mTheaterConnTransactor->protocol = sub_3B9820();
    sub_3AACA0(mTheaterConnTransactor);
    mTheaterService = sub_3B9770(impl);
}

TheaterService *ServiceHubImpl::sub_3AB380()
{
    impl->sub_3AB2D0();
    return impl->mTheaterService;
}

static void feslFound(int arg, int port, unsigned int address)
{
    ((ServiceHubImpl *)arg)->sub_3AA7B0(port, address);
}

void ServiceHubImpl::sub_3AB3C0(int port)
{
    const char *adapter = sub_3B5CA0();

    strncpy(unk2E3, adapter, sizeof(unk2E3) - 1);
    if (!mConnectService)
        mConnectService = sub_3B1C60(this);
    mConnectService->v0C();
    mFeslConnTransactor->states->set(1, 0);
    unk3C0 = false;
    if (impl->unkA0[0])
        impl->mFeslNaming->resolve(unkA0, unk324 > 0 ? unk324 : port, feslFound, (int)this);
    else
        mFeslNaming->resolveService(client, locale, unk90, unk324 > 0 ? unk324 : port, feslFound, (int)this);
}

void FeslCore::sub_3AB480(int port)
{
    impl->sub_3AB3C0(port);
}

static void messengerFound(int arg, int port, unsigned int address)
{
    ((ServiceHubImpl *)arg)->sub_3AAB40(port, address);
}

void ServiceHubImpl::sub_3AB4B0()
{
    sub_3AB1E0();
    if (unk201[0])
        mFeslNaming->resolve(unk201, unk328 > 0 ? unk328 : PORT_MESSENGER, messengerFound, (int)this);
    else
        mFeslNaming->resolve90(client, locale, messengerFound, (int)this);
}

void FeslCore::sub_3AB510()
{
    impl->sub_3AB4B0();
}

static void theaterFound(int arg, int port, unsigned int address)
{
    ((ServiceHubImpl *)arg)->sub_3AABA0(port, address);
}

void ServiceHubImpl::sub_3AB540()
{
    sub_3AB2D0();
    if (unk242[0])
        mFeslNaming->resolve(unk242, unk32C > 0 ? unk32C : PORT_THEATER, theaterFound, (int)this);
    else
        mFeslNaming->resolve50(client, locale, theaterFound, (int)this);
}

ServiceHubImpl::ServiceHubImpl(const char *newClient, const char *newKey, char *newLocale, const char *newVersion, int newFlags, int new303)
{
    impl = this;
    for (int i = 0; i < 8; i++)
        idlers[i] = 0;
    flags = newFlags;
    sub_3A9CB0(client, sizeof(client), newClient);
    sub_3A9CB0(clientKey, sizeof(clientKey), newKey);
    sub_3A9CB0(locale, sizeof(locale), newLocale);
    sub_3A9CB0(version, sizeof(version), newVersion);
    if (new303)
        sub_3A9CB0(unk303, 32, (const char *)new303);     /* the game gives 0 */
    else
        unk303[0] = 0;
    unk90[0] = 0;
    unkA0[0] = 0;
    platform[0] = 0;
    unkE1[0] = 0;
    unk201[0] = 0;
    unk242[0] = 0;
    unk283[0] = 0;
    unk2E3[0] = 0;
    mAccountService = 0;
    feedbackService = 0;
    mRankingService = 0;
    mRecordService = 0;
    mClubService = 0;
    mConnectService = 0;
    mMessengerService = 0;
    mTheaterService = 0;
    mGameBrowser = 0;
    mDemangler = 0;
    mFeslConnTransactor = 0;
    mMessengerConnTransactor = 0;
    mTheaterConnTransactor = 0;
    mFeslConn = 0;
    mMessengerConn = 0;
    mTheaterConn = 0;
    mSharedConn = 0;
    mFeslNaming = 0;
    unk324 = 0;
    unk328 = 0;
    unk32C = 0;
    unk334 = 0;
    blobService = 0;
    unk358 = 0;
    chunkService = 0;
    lastIdle = 0;
    unk338 = false;
    unk3C0 = false;
    sub_3AB130();
}
