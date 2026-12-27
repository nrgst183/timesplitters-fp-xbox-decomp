/* flags: /GS */
/* the key and address of the game on a secured net */
#include <xtl.h>
#include <xonline.h>
#include "fesl/xboxsession.h"
#include "fesl/hubsingle.h"
#define SOURCE FESL_SOURCE("xboxsession.cpp")
#define NO_SESSION (-305)

static XboxSession gXboxSession;

IN_ADDR *XboxSession::address()
{
    return &hostAddress;
}

XboxSessionInfo *XboxSession::info()
{
    return &session;
}

void XboxSession::set(const XboxSessionInfo *what)
{
    session = *what;
}

/* the value of a hex digit, small letters */
static inline unsigned char hexDigit(unsigned char c)
{
    return c - (c >= '0' && c < '0' + 10 ? '0' : 'a' - 10);
}

/* NONMATCHING: 209 of 211 bytes. The original keeps the begin of the text in edx and copies it into edi for the loop (0x3BF7F2), ours has one register; the three registers behind it follow from that */
/* asks for the session of the user whose number is the text of the address, in hex; idle() goes on when the answer has come */
bool XboxSession::connect(FeslAddressBase *address, int user, XboxSessionCall *newCall, void *newArg)
{
    if (asking)
        return false;
    if (!newCall)
        return false;

    unsigned __int64 number = 0;
    XUID peer;

    const char *text = ((FeslXboxAddress *)address)->name;

    arg = newArg;
    call = newCall;
    for (const char *digit = text; *digit; digit++) {
        number <<= 4;
        number |= hexDigit(*digit);
    }
    peer.qwUserID = number;
    if (XOnlineGetUserSession(user, peer, 0, (PXONLINETASK_HANDLE)&task, (PXONLINE_PEER_SESSION_RESULTS)&session) != 0)
        return false;
    asking = true;
    FESL_ASSERT(HubSingle::Instance(), 96);
    HubSingle::Instance()->sub_3AACA0(this);
    return true;
}

void XboxSession::idle(unsigned int now)
{
    if (asking && XOnlineTaskContinue((XONLINETASK_HANDLE)task) == XONLINETASK_S_SUCCESS) {
        XOnlineTaskClose((XONLINETASK_HANDLE)task);
        asking = false;
        if (XNetRegisterKey(&session.id, &session.key) != 0)
            call(arg, &hostAddress, NO_SESSION);
        if (XNetXnAddrToInAddr(&session.address, &session.id, &hostAddress) != 0)
            call(arg, &hostAddress, NO_SESSION);
        call(arg, &hostAddress, 0);
        FESL_ASSERT(HubSingle::Instance(), 132);
        HubSingle::Instance()->sub_3AACE0(this);
    }
}

int XboxSession::disconnect()
{
    if (hostAddress.s_addr == 0)
        return NO_SESSION;
    sub_3AA340()->print(0, "Successfully unregistered Xbox session.\n");
    XNetUnregisterInAddr(hostAddress);
    XNetUnregisterKey(&session.id);
    hostAddress.s_addr = 0;
    return 0;
}

XboxSession *sub_3BF9C0()
{
    return &gXboxSession;
}
