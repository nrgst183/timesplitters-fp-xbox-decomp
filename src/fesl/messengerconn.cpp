/* flags: /GS */
/* the friends of Xbox Live beside the server of messages */
#include <stdio.h>
#include "fesl/messengerconn.h"

/* nothing to do; the original has one empty function for this and three other places (0x3C4720) */
void MessengerConn::setReceiver(PacketReceiver *)
{
}

int MessengerConn::idle(unsigned int now)
{
    server->idle(now);
    if (friends && signedOn)
        sub_3C1D20(friends);
    return 0;
}

void MessengerConn::failed(int error)
{
    transactor->failed(error);
}

void MessengerConn::receive(FeslPacket *packet)
{
    FeslBuffer message;

    message.text = packet->data;
    message.size = packet->mSize;
    message.flags = packet->flags;
    message.kind = packet->kind;
    if (message.kind == 'AUTH' && message.sub_3BE4D0() == 0)
        signedOn = true;
    transactor->receive(packet);
}

void MessengerConn::sub_3B7860()
{
    if (friends) {
        sub_3C1550(friends);
        sub_3C16E0(friends);
        friends = 0;
    }
}

int MessengerConn::sub_3B7890(const char *name, int what)
{
    int result = -1;

    if (friends)
        result = sub_3C1750(friends, name, what);
    return result;
}

int MessengerConn::sub_3B78B0(const char *name, int what)
{
    int result = -1;

    if (friends)
        result = sub_3C18A0(friends, name, what);
    return result;
}

/* the first list is no change */
void MessengerConn::sub_3B78D0(int count, int known, FeslFriendChange *changes)
{
    if (known == 1) {
        char values[2048];
        char list[1024];
        char entry[256];
        FeslBuffer question(values, sizeof(values));

        list[0] = 0;
        for (int i = 0; i < count; i++) {
            sprintf(entry, "%s|%c|%x|%x", changes[i].name, changes[i].kind, changes[i].state, changes[i].changed);
            strcat(list, entry);
            if (i < count - 1)
                strcat(list, ",");
        }
        service->tickle(&question, list);
        service->sender()->send(&question, 0, 0, 10000);
    }
}

void MessengerConn::sub_3B7A20(const char *users)
{
    char values[1024];
    FeslBuffer question(values, sizeof(values));

    service->change(&question, users, 0, 0);
    service->sender()->send(&question, 0, 0, 0);
}

/* the name without what stands behind @ */
void MessengerConn::sub_3B7AA0(const char *name)
{
    if (friends) {
        char text[128];
        sub_3A9CB0(text, sizeof(text), name);
        char *at = strchr(text, '@');
        if (at)
            *at = 0;
        sub_3C18A0(friends, text, 'N');
    }
}

MessengerConn::MessengerConn(FeslFriends *newService)
{
    transactor = 0;
    server = 0;
    friends = 0;
    attached = false;
    signedOn = false;
    service = newService;
    attach((TransactorImpl *)service->sender());
}

MessengerConn::~MessengerConn()
{
    if (attached) {
        transactor->sub_3B64B0(server);
        server->setReceiver(transactor);
        attached = false;
    }
    sub_3B7860();
    service = 0;
    transactor = 0;
    server = 0;
    friends = 0;
}

void MessengerConn::broken()
{
    signedOn = false;
    sub_3B7860();
    transactor->broken();
}

void MessengerConn::sub_3B7C40(FeslBuffer *message)
{
    FeslPacket packet;

    packet.kind = message->kind;
    packet.flags = message->flags;
    packet.data = message->text;
    packet.mSize = message->size;
    transactor->receive(&packet);
}

static void changed(FeslFriendsC *f, int count, int known, FeslFriendChange *changes, void *arg)
{
    ((MessengerConn *)arg)->sub_3B78D0(count, known, changes);
}

static void muted(FeslFriendsC *f, const char *users, void *arg)
{
    ((MessengerConn *)arg)->sub_3B7A20(users);
}

/* an answer has the numbers of its question, if there are any */
static inline void copyNumber(FeslBuffer *question, FeslBuffer *answer, char *tag)
{
    int number = question->sub_3ABEB0(tag, -1);

    if (number != -1)
        answer->sub_3ABE80(tag, number);
}

void MessengerConn::sub_3B7CF0(FeslBuffer *question)
{
    char values[64];
    FeslBuffer answer(values, sizeof(values));

    copyNumber(question, &answer, "TID");
    copyNumber(question, &answer, "ID");
    answer.kind = question->kind;
    sub_3B7C40(&answer);
}

void MessengerConn::sub_3B7D90(FeslBuffer *question)
{
    char values[64];
    FeslBuffer answer(values, sizeof(values));

    copyNumber(question, &answer, "TID");
    copyNumber(question, &answer, "ID");
    answer.kind = question->kind;
    answer.sub_3ABE70(-103);
    sub_3B7C40(&answer);
}

void MessengerConn::sub_3B7E60()
{
    if (!friends) {
        friends = sub_3C16A0((void *(*)(int))FeslHeap::operator new, (void (*)(void *))FeslHeap::operator delete);
        sub_3C1650(friends, 0, changed, this);
        sub_3C1680(friends, muted, this);
    }
}

/* NONMATCHING (0x3B7EA0): 964 bytes for 942. The original has one ending for all cases and the call of server->send seven times; here the compiler joins most of those calls and
   copies the ending three times over (11 texts). refs.py names three counts of calls (0x3A9D40, 0x3B7CF0, the cookie) and leaves 12 places of the
   original without a partner. */
/* a question of our own side: what is for a friend of Xbox Live is done there, all else goes on to the server */
int MessengerConn::send(FeslPacket *packet)
{
    FeslBuffer message;
    char name[128];

    message.text = packet->data;
    message.size = packet->mSize;
    message.flags = packet->flags;
    message.kind = packet->kind;
    message.sub_3AC030("USER", name, sizeof(name));
    char *at = strchr(name, '@');
    if (at)
        *at = 0;
    switch (message.kind) {
    case 'GRSP': {
        char code[2];
        message.sub_3AC030("ANSW", code, sizeof(code));
        switch (code[0]) {
        case 'Y': sub_3B78B0(name, 'E'); break;
        case 'R': sub_3B78B0(name, 'R'); break;
        case 'N': sub_3B78B0(name, 'J'); break;
        }
        sub_3B7CF0(&message);
        break;
    }
    case 'GINV': {
        if (friends) {
            char text[32];
            if (message.sub_3AC030("GSTR", text, sizeof(text)))
                sub_3C1A90(friends, text);
            else
                sub_3C1A90(friends, "NODATA");
        }
        sub_3B78B0(name, 'I');
        return server->send(packet);
    }
    case 'GRVK':
        if (friends)
            sub_3C18A0(friends, name, 'V');
        sub_3B7CF0(&message);
        break;
    case 'PSET': {
        char letters[8];
        message.sub_3AC030("ATTR", letters, sizeof(letters));
        if (strchr(letters, 'P')) {
            sub_3B7860();
            return server->send(packet);
        } else {
            sub_3B7E60();
            return server->send(packet);
        }
    }
    case 'RADD':
    case 'RDEL': {
        char code[2];
        message.sub_3AC030("LIST", code, sizeof(code));
        if (code[0] == 'B') {
            sub_3B7D90(&message);
            break;
        }
        return server->send(packet);
    }
    case 'RADM': {
        if (friends)
            sub_3C1750(friends, name, 'I');
        {
            /* our own side is told so, as the server would */
            char values[64];
            FeslBuffer note(values, sizeof(values));

            note.question = -1;
            note.kind = 'RNOT';
            note.sub_3ABFC0("USER", name);
            note.sub_3ABFC0("CHNG", "A");
            note.sub_3ABFC0("ATTR", "S");
            sub_3B7C40(&note);
        }
        return server->send(packet);
    }
    case 'RDEM':
        if (friends)
            sub_3C1750(friends, name, 'R');
        return server->send(packet);
    case 'RRSP': {
        char code[2];
        message.sub_3AC030("ANSW", code, sizeof(code));
        switch (code[0]) {
        case 'Y':
            sub_3B7890(name, 'E');
            return server->send(packet);
        case 'N':
            sub_3B7890(name, 'J');
            return server->send(packet);
        case 'B':
            if (friends)
                sub_3C1750(friends, name, 'B');
            break;
        }
        return server->send(packet);
    }
    default:
        return server->send(packet);
    }
    return 0;
}

void MessengerConn::connected()
{
    sub_3B7E60();
    transactor->connected();
}
