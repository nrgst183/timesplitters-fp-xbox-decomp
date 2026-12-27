/* the friends and the muted players of the console's online service, in C (the original's name of the file is not known) */
#include <stdio.h>
#include <stdarg.h>
#include "fesl/platform.h"
#include <xonline.h>
#include "fesl/friends.h"

static void sub_3C1290(FeslFriendsC *f, const char *format, ...)
{
    char text[4096];
    va_list args;

    va_start(args, format);
    vsprintf(text, format, args);
    va_end(args);
    if (f->logCall)
        f->logCall(f->logArg, text);
}

XONLINE_FRIEND *sub_3C12E0(FeslFriendList *list, const char *name)
{
    int i;

    for (i = 0; i < list->count; i++) {
        if (_stricmp(list->friends[i].szGamertag, name) == 0)
            return &list->friends[i];
    }
    return 0;
}

/* 0 = the list is there, -1 = not yet or a mistake, -2 = the reading has ended */
int sub_3C1330(FeslFriendsC *f, DWORD user, XONLINETASK_HANDLE startTask, XONLINETASK_HANDLE listTask, FeslFriendList *list)
{
    HRESULT result;
    int i;

    if (startTask == 0 || listTask == 0)
        return -1;
    if (FAILED(XOnlineTaskContinue(startTask))) {
        sub_3C1290(f, " ERROR: XOnlineTaskContinue(hFriends) returned FAILURE\n");
        return -1;
    }
    result = XOnlineTaskContinue(listTask);
    if (result == XONLINETASK_S_RESULTS_AVAIL) {
        list->count = XOnlineFriendsGetLatest(user, MAX_FRIENDS, list->friends);
        sub_3C1290(f, " **** ENUM COUNT *** %d \n", list->count);
        for (i = 0; i < list->count; i++)
            sub_3C1290(f, "**** %s %x tid:%x xuid:%I64u  $%016I64x \n", list->friends[i].szGamertag, list->friends[i].dwFriendState, list->friends[i].dwTitleID, list->friends[i].xuid.qwUserID, list->friends[i].xuid.qwUserID);
        sub_3C1290(f, " **** ENUM\n");
        return 0;
    }
    return result == XONLINETASK_S_SUCCESS ? -2 : -1;
}

/* tells of friends who took our invitation and are there now */
void sub_3C1400(FeslFriendsC *f, int count, FeslFriendList *list, FeslFriendChange *changes)
{
    XONLINE_FRIEND *who;
    int i;

    if (count > 25)
        count = 25;
    for (i = 0; i < count; i++) {
        if (changes[i].kind == 'C' && (changes[i].changed & XONLINE_FRIENDSTATE_FLAG_ONLINE)) {
            who = sub_3C12E0(list, changes[i].name);
            if (who && (who->dwFriendState & XONLINE_FRIENDSTATE_FLAG_INVITEACCEPTED) && (who->dwFriendState & XONLINE_FRIENDSTATE_FLAG_SENTINVITE)
                && (who->dwFriendState & XONLINE_FRIENDSTATE_FLAG_ONLINE) && XOnlineTitleIdIsSameTitle(who->dwTitleID) && f->inviteCall)
                f->inviteCall(f, who->szGamertag, 1, who->dwFriendState, who->dwTitleID, f->inviteArg);
        }
    }
}

/* tells whom the user has muted, once they are read */
void sub_3C14B0(FeslFriendsC *f)
{
    char text[4000];

    if (f->muteTask && XOnlineTaskContinue(f->muteTask) != XONLINETASK_S_RUNNING) {
        unsigned int i = 0;
        int length = 0;

        XOnlineTaskClose(f->muteTask);
        f->muteTask = 0;
        text[0] = 0;
        for (; i < f->mutedCount && length < 3980; i++)
            length += sprintf(text + length, "%I64x,", f->muted[i].xuid.qwUserID);
        if (f->muteCall)
            f->muteCall(f, text, f->muteArg);
    }
}

int sub_3C1550(FeslFriendsC *f)
{
    HRESULT result;

    if (f->listTask) {
        XOnlineFriendsEnumerateFinish(f->listTask);
        do {
            result = XOnlineTaskContinue(f->listTask);
            XOnlineTaskContinue(f->startTask);
        } while (result == XONLINETASK_S_RUNNING);
        XOnlineTaskClose(f->listTask);
        f->listTask = 0;
    }
    if (f->startTask) {
        XOnlineTaskClose(f->startTask);
        f->startTask = 0;
    }
    if (f->otherTask) {
        XOnlineTaskClose(f->otherTask);
        f->otherTask = 0;
    }
    return 0;
}

/* the original asks whether there is an object for the first half only */
int sub_3C15C0(FeslFriendsC *f)
{
    if (f) {
        if (FAILED(XOnlineFriendsStartup(0, &f->startTask)) || (f->listTask == 0 && FAILED(XOnlineFriendsEnumerate(0, 0, &f->listTask)))) {
            sub_3C1290(f, " ERROR: XOnlineFriendsStartup returned FAILURE\n");
            return -1;
        }
    }
    f->mutedCount = -1;
    if (FAILED(XOnlineMutelistGet(0, MAX_MUTELISTUSERS, 0, &f->muteTask, f->muted, &f->mutedCount)))
        f->muteTask = 0;
    sub_3C14B0(f);
    return 0;
}

int sub_3C1650(FeslFriendsC *f, int unused, void (*call)(FeslFriendsC *, int, int, FeslFriendChange *, void *), void *arg)
{
    int result = -1;

    if (f) {
        f->changeCall = call;
        f->changeArg = arg;
        result = sub_3C15C0(f);
    }
    return result;
}

void sub_3C1680(FeslFriendsC *f, void (*call)(FeslFriendsC *, const char *, void *), void *arg)
{
    f->muteCall = call;
    f->muteArg = arg;
}

FeslFriendsC *sub_3C16A0(void *(*alloc)(int size), void (*release)(void *memory))
{
    FeslFriendsC *f;

    if (alloc == 0 || release == 0)
        return 0;
    f = alloc(sizeof(*f));
    memset(f, 0, sizeof(*f));
    f->alloc = alloc;
    f->release = release;
    return f;
}

void sub_3C16E0(FeslFriendsC *f)
{
    if (f && f->release)
        f->release(f);
}

/* waits for the answer */
int sub_3C1700(FeslFriendsC *f, const char *name)
{
    XONLINETASK_HANDLE task;
    HRESULT result = XOnlineFriendsRequestByName(0, name, 0, &task);

    if (result == 0) {
        result = XOnlineTaskContinue(task);
        while (result != XONLINETASK_S_SUCCESS && result >= 0)
            result = XOnlineTaskContinue(task);
    }
    if (result == XONLINE_E_NOTIFICATION_USER_ALREADY_EXISTS || result == XONLINETASK_S_SUCCESS)
        result = 0;
    return result;
}

/* 'I' asks to be a friend, 'E' yes, 'J' no, 'D', 'R' and 'V' no longer a friend, 'M' mutes */
int sub_3C1750(FeslFriendsC *f, const char *name, int what)
{
    int result = -1;
    XONLINE_FRIEND *who;
    int next;

    if (f == 0)
        return -1;
    next = f->next;
    sub_3C1290(f, " **** DOING Operation On  %d:%c  on:%s: \n", what, (char)what, name);
    who = sub_3C12E0(&f->lists[(next + 1) % 2], name);
    if (who == 0) {
        if (what == 'D' || what == 'R')
            return 0;
        if (what != 'I')
            return -1;
    }
    switch (what) {
    case 'D':
    case 'R':
    case 'V':
        result = XOnlineFriendsRemove(0, who);
        if (result == 0 || result == 1)
            result = 0;
        break;
    case 'J':
        result = XOnlineFriendsAnswerRequest(0, who, XONLINE_REQUEST_NO);
        break;
    case 'E':
        result = XOnlineFriendsAnswerRequest(0, who, XONLINE_REQUEST_YES);
        break;
    case 'I':
        result = sub_3C1700(f, name);
        break;
    case 'M':
        result = XOnlineMutelistAdd(0, who->xuid);
        break;
    default:
        sub_3C1290(f, "\n UNKNOWN ACTION TYPE --- NOT DONE \n");
        break;
    }
    return result;
}

/* invitations to a game: 'I' invites, 'V' takes it back, 'E' yes, 'J' no, 'R' away with it */
int sub_3C18A0(FeslFriendsC *f, const char *name, int what)
{
    int result = -1;
    int next = f->next;
    XONLINE_FRIEND *who;
    XONLINE_FRIEND guest;

    sub_3C1290(f, " **** DOING Game On  %d:%c  on:%s: \n", what, (char)what, name);
    who = sub_3C12E0(&f->lists[(next + 1) % 2], name);
    if (who == 0)
        return -1;
    switch (what) {
    case 'I':
        if (!(who->dwFriendState & XONLINE_FRIENDSTATE_FLAG_SENTINVITE)) {
            f->session.ab[0] = 'E';
            f->session.ab[1] = 'A';
            f->session.ab[2] = 'C';
            XOnlineNotificationSetState(0, XONLINE_FRIENDSTATE_FLAG_ONLINE, f->session, strlen(f->presence), (BYTE *)f->presence);
            guest = *who;
            result = XOnlineFriendsGameInvite(0, f->session, 1, &guest);
        }
        break;
    case 'V':
        guest = *who;
        result = XOnlineFriendsRevokeGameInvite(0, f->session, 1, &guest);
        break;
    case 'R':
        result = XOnlineFriendsAnswerGameInvite(0, who, XONLINE_GAMEINVITE_REMOVE);
        if (result == 0 || result == 1)
            result = 0;
        break;
    case 'J':
        if ((who->dwFriendState & XONLINE_FRIENDSTATE_FLAG_RECEIVEDINVITE) > 0)
            result = XOnlineFriendsAnswerGameInvite(0, who, XONLINE_GAMEINVITE_NO);
        break;
    case 'E':
        if ((who->dwFriendState & XONLINE_FRIENDSTATE_FLAG_RECEIVEDINVITE) > 0)
            result = XOnlineFriendsAnswerGameInvite(0, who, XONLINE_GAMEINVITE_YES);
        break;
    case 'N':
        return -1;
    default:
        sub_3C1290(f, "\n UNKNOWN ACTION TYPE --- NOT DONE \n");
        result = -2;
        break;
    }
    sub_3C1290(f, "\n *****Did Action %d:%c  status is: %d \n", what, (char)what, result);
    return result;
}

void sub_3C1A90(FeslFriendsC *f, const char *presence)
{
    strncpy(f->presence, presence, 31);
}

/* the place of a friend in a list, -1 = not there */
static int placeOf(FeslFriendList *list, XONLINE_FRIEND *who)
{
    int i;

    for (i = 0; i < list->count; i++) {
        if (list->friends[i].xuid.qwUserID == who->xuid.qwUserID)
            return i;
    }
    return -1;
}

/* the number of changes with this one */
static int putChange(FeslFriendChange *changes, int count, XONLINE_FRIEND who, int kind, DWORD changed)
{
    changes[count].kind = kind;
    changes[count].state = who.dwFriendState;
    changes[count].changed = changed;
    strncpy(changes[count].name, who.szGamertag, sizeof(changes[count].name));
    return count + 1;
}

static void tellChanges(FeslFriendsC *f, int count, FeslFriendList *now)
{
    sub_3C1400(f, count, now, f->changes);
    if (f->changeCall)
        f->changeCall(f, count, f->known, f->changes, f->changeArg);
}

/* what is new, changed and gone; changes is f's own table */
void sub_3C1AB0(FeslFriendsC *f, FeslFriendList *before, FeslFriendList *now, FeslFriendChange *changes)
{
    int count = 0;
    int i, place;
    XONLINE_FRIEND *who;

    for (i = 0; i < now->count; i++) {
        who = &now->friends[i];
        place = placeOf(before, who);
        if (place == -1) {
            count = putChange(changes, count, *who, 'A', who->dwFriendState);
        } else {
            DWORD old = before->friends[place].dwFriendState;

            if (old != who->dwFriendState)
                count = putChange(changes, count, *who, 'C', who->dwFriendState ^ old);
        }
        if (count >= 25) {
            tellChanges(f, count, now);
            count = 0;
        }
    }
    for (i = 0; i < before->count; i++) {
        who = &before->friends[i];
        if (placeOf(now, who) == -1) {
            count = putChange(changes, count, *who, 'D', who->dwFriendState);
        }
        if (count >= 25) {
            tellChanges(f, count, now);
            count = 0;
        }
    }
    if (count)
        tellChanges(f, count, now);
}

/* goes on with everything; the two lists take turns */
void sub_3C1D20(FeslFriendsC *f)
{
    FeslFriendList *now;
    int result;

    if (f) {
        now = &f->lists[f->next];
        result = sub_3C1330(f, 0, f->startTask, f->listTask, now);
        if (result == 0) {
            f->next = (f->next + 1) % 2;
            sub_3C1AB0(f, &f->lists[f->next], now, f->changes);
            f->known = 1;
        } else if (result == -2) {
            sub_3C1550(f);
        }
        if (f->otherTask)
            XOnlineTaskContinue(f->otherTask);
        sub_3C14B0(f);
    }
}
