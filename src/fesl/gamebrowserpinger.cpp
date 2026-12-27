/* flags: /GS */
/* how far away the games of the lists are */
#include "fesl/gamebrowserpinger.h"

#define SOURCE FESL_SOURCE("gamebrowser\\gamebrowserpinger.cpp")
#define NO_ANSWER_YET 0x7FFFFFFF

Pinger::~Pinger()
{
    FESL_ASSERT(mProtoPingRef == 0, 0x45);
    FESL_ASSERT(mPendingQueue == 0, 0x46);
    FESL_ASSERT(mNumPendingRequests == 0, 0x47);
}

/* ends it */
void Pinger::sub_3BFB40()
{
    if (mNumPendingRequests > 0)
        browser->hub->sub_3AACE0(this);
    if (mPendingQueue) {
        delete mPendingQueue;
        mPendingQueue = 0;
    }
    mNumPendingRequests = 0;
    if (mProtoPingRef) {
        sub_3C4190(mProtoPingRef);
        mProtoPingRef = 0;
    }
}

/* so many questions are on their way now: we want work at every idle as long as there is one */
void Pinger::sub_3BFB90(int count)
{
    if (count > 0 && mNumPendingRequests == 0)
        browser->hub->sub_3AACA0(this);
    else if (count == 0 && mNumPendingRequests > 0)
        browser->hub->sub_3AACE0(this);
    mNumPendingRequests = count;
}

Pinger::Pinger(GameBrowserImpl *browser_)
{
    browser = browser_;
    mProtoPingRef = 0;
    mPendingQueue = 0;
    mNumPendingRequests = 0;
}

/* begins */
void Pinger::sub_3BFC20()
{
    mNumPendingRequests = 0;
    mProtoPingRef = sub_3C4170();
}

/* asks a game */
void Pinger::sub_3BFC40(FeslAddressBase *address, const EngineId &lobby, const EngineId &game)
{
    char text[20];

    if (mProtoPingRef == 0) {
        FESL_ASSERT(false, 0x79);
        return;
    }
    if (mNumPendingRequests == 128) {
        FESL_ASSERT(false, 0x80);
        return;
    }
    PingedGame which;
    which.game = game.value;
    which.lobby = lobby.value;
    if (sub_3BB3A0((FeslAddress *)address, text)) {
        if (sub_3C41F0(mProtoPingRef, text, (const char *)&which, sizeof(which)) >= 0)
            sub_3BFB90(mNumPendingRequests + 1);
        else
            FESL_ASSERT(false, 0xA4);
    }
}

/* takes the answers that have come */
void Pinger::idle(unsigned int now)
{
    FeslPingInfo answer;
    PingedGame which;
    int size = sizeof(which);

    memset(&answer, 0, sizeof(answer));
    answer.id = NO_ANSWER_YET;
    sub_3C4230(mProtoPingRef, (char *)&which, &size, &answer);
    while (answer.id != NO_ANSWER_YET) {
        sub_3BFB90(mNumPendingRequests - 1);
        if (size != sizeof(which)) {
            FESL_ASSERT(FALSE, 0xD6);
        } else {
            NetLobby *lobby = browser->lobbyById(which.lobby);
            if (lobby) {
                GameImpl *game = (GameImpl *)lobby->matchById(which.game);
                if (game) {
                    if (answer.time == 0)
                        game->pingTime = -3;
                    else
                        game->pingTime = answer.time;
                    EngineListener *listener = browser->listener;
                    if (listener)
                        listener->v20(which.lobby, which.game);
                }
            }
            memset(&answer, 0, sizeof(answer));
            answer.id = NO_ANSWER_YET;
            sub_3C4230(mProtoPingRef, (char *)&which, &size, &answer);
        }
    }
}
