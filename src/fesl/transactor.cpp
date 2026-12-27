/* flags: /GS */
/* questions, their answers and what the server says without being asked */
#include <ctype.h>
#include "fesl/protocol.h"
#include "fesl/tagfield.h"
#define SOURCE FESL_SOURCE("transactor.cpp")
#define IS_PIECE 0x20000000                                         /* flags of a message of the main server */
#define PIECE_LENGTH 2016
#define PIECE_ROOM 2048

/* what an answer gets that did not come from the server */
#define ANSWER_TOO_LONG (-100)
#define TOO_MANY_QUESTIONS (-101)
#define TIMED_OUT (-102)
#define BAD_QUESTION (-103)                                         /* it carries an error already */
#define GIVEN_UP (-104)
#define WRONG_STATE (-105)                                          /* the connection is not where the question may go */
#define IN_CALLBACK (-109)                                          /* nobody may wait inside a callback */

void TransactorImpl::connected()
{
    sub_3AA340()->v04("conn made\n");
    states->set(3, 0);
}

void TransactorImpl::broken()
{
    sub_3AA340()->v04("conn broken\n");
    states->set(0, 0);
}

void TransactorImpl::failed(int error)
{
    int status = error;

    sub_3AA340()->print(0, "conn err %d\n", error);
    states->set(0, &status);
}

/* writes a packet into the log */
void sub_3B6170(FeslPacket *packet, const char *direction)
{
    char value[64];

    if (direction)
        sub_3AA340()->print(0, "%s ", direction);
    if (packet->flags & 0x80000000) {
        if (packet->flags & 0x40000000)
            sub_3AA340()->print(0, "req ");
        else
            sub_3AA340()->print(0, "res ");
    }
    char a = packet->kind >> 24;
    char b = packet->kind >> 16;
    char c = packet->kind >> 8;
    char d = packet->kind;
    if (isprint(a) && isprint(b) && isprint(c) && isprint(d))
        sub_3AA340()->print(0, "%c%c%c%c ", a, b, c, d);
    else
        sub_3AA340()->print(0, "0x%02x%02x%02x%02x ", a, b, c, d);
    if (packet->flags)
        sub_3AA340()->print(0, "0x%08x ", packet->flags);
    sub_3AA340()->print(0, "{");
    const char *at = packet->data;
    bool first = true;
    int length = sub_3BA0E0(at, value, sizeof(value), "");
    while (length) {
        sub_3AA340()->print(128, "%s%.120s", first ? "" : ", ", value);
        at += length;
        if (*at == '\n') {
            at++;
            first = false;
        } else {
            first = true;
        }
        length = sub_3BA0E0(at, value, sizeof(value), "");
    }
    sub_3AA340()->print(0, "}\n");
}

/* sends a message */
int sub_3B6350(FeslBuffer *message, const char *direction, PacketConn *conn)
{
    FeslPacket packet;

    packet.kind = message->kind;
    packet.flags = message->flags;
    packet.data = message->text;
    packet.mSize = strlen(message->text) + 1;
    packet.plain = message->plain;
    packet.address.ip = message->address.ip;
    packet.address.port = message->address.port;
    sub_3B6170(&packet, direction);
    return conn->send(&packet);
}

/* a free place for one who listens */
MessageHandler *TransactorImpl::sub_3B6400()
{
    for (int i = 0; i < 32; i++) {
        if (!handlers[i].used) {
            handlers[i].used = true;
            if (i + 1 > numHandlers)
                numHandlers = i + 1;
            return &handlers[i];
        }
    }
    FESL_ASSERT(false, 685);
    return 0;
}

/* who listens to a kind of message */
MessageHandler *TransactorImpl::sub_3B6460(const ServiceTag *tag)
{
    for (int i = 0; tag && i < numHandlers; i++) {
        MessageHandler *handler = &handlers[i];

        if (handler->used && *(ServiceTag *)tag == handler->tag)
            return handler;
    }
    return 0;
}

/* the connection its packets go to */
void TransactorImpl::sub_3B64B0(PacketConn *to)
{
    conn = to;
}

/* how long we wait for an answer */
void TransactorImpl::sub_3B64C0(PendingQuestion *p, int milliseconds)
{
    p->timeout = sub_3ABD20()->now() + milliseconds;
    if (!nextTimeout || p->timeout < nextTimeout)
        nextTimeout = p->timeout;
}

FeslSender::~FeslSender()
{
}

/* a message nobody asked for goes to who listens to its kind */
bool TransactorImpl::sub_3B6500(FeslBuffer *message)
{
    FeslService *service = protocol->service(hub, message);

    if (!service) {
        char name[32] = "";

        message->sub_3AC030("TXN", name, sizeof(name));
        sub_3AA340()->print(0, "Received serviceless TXN: %s\n", name);
        FESL_ASSERT(false, 266);
        return false;
    }
    MessageHandler *handler = sub_3B6460(service->tag(message));
    if (!handler)
        return false;
    inCallback++;
    handler->callback(message, handler->arg);
    inCallback--;
    return true;
}

/* NONMATCHING: 397 of 402 bytes. The original puts text into its register before it loads the size for the next call, here the size comes first; everything else is the same.
   A piece of a long answer; after the last one the whole goes the way of a packet */
void TransactorImpl::sub_3B65F0(FeslBuffer *message, PendingQuestion *p)
{
    PieceCollector *pieces = p->pieces;

    if (!pieces) {
        pieces = new PieceCollector;
        p->pieces = pieces;
        pieces->size = protocol->wholeSize(message);
        pieces->data = (char *)sub_3ABBE0()->alloc(pieces->size + 4, 1);
    }
    char *text = (char *)sub_3ABBE0()->alloc(message->size, 0);
    message->sub_3AC030("data", text, message->size);
    unsigned int len = strlen(text);
    FESL_ASSERT((len & 0x3) == 0, 316);
    unsigned int more = len / 4 * 3;
    int result = sub_3BA3C0(len, text, pieces->data + pieces->used);
    FESL_ASSERT(result, 319);
    pieces->used += more;
    sub_3ABBE0()->release(text, 0);
    if (pieces->used < pieces->size)
        return;
    FeslPacket packet;
    packet.kind = message->kind;
    packet.flags = message->flags & ~IS_PIECE;
    packet.data = pieces->data;
    packet.mSize = pieces->size;
    packet.address = message->address;
    receive(&packet);
}

/* puts a copy into the queue, its text behind it */
int TransactorImpl::sub_3B6790(FeslBuffer *message)
{
    int length = strlen(message->text) + 1;
    FeslBuffer *copy = (FeslBuffer *)queue.sub_3BB8E0(sizeof(FeslBuffer) + length);

    *copy = *message;
    copy->text = (char *)(copy + 1);
    strncpy(copy->text, message->text, length);
    return 0;
}

void TransactorImpl::listen(const ServiceTag *tag, OnlineCallback callback, int arg)
{
    MessageHandler *handler = sub_3B6460(tag);

    if (!handler)
        handler = sub_3B6400();
    handler->tag = *tag;
    handler->callback = callback;
    handler->arg = arg;
}

/* a new question gets a number */
PendingQuestion *TransactorImpl::sub_3B6860()
{
    for (int i = 0; i < 32; i++) {
        PendingQuestion *p = &pending[i];

        if (p->question == 0) {
            p->reset();
            p->question = ++lastQuestion;
            p->state = PENDING_FREE;
            return p;
        }
    }
    return 0;
}

void TransactorImpl::sub_3B68A0(PendingQuestion *p)
{
    p->clear();
}

TransactorImpl::TransactorImpl(ServiceHubImpl *newHub)
{
    hub = newHub;
    lastQuestion = 0;
    numHandlers = 0;
    nextTimeout = 0;
    conn = 0;
    protocol = 0;
    for (int i = 0; i < 32; i++)
        pending[i].reset();
    states = sub_3C1260();
    inCallback = 0;
}

TransactorImpl::~TransactorImpl()
{
    delete states;
    states = 0;
}

/* what comes from the server */
void TransactorImpl::receive(FeslPacket *packet)
{
    FeslBuffer message;

    message.text = packet->data;
    message.size = packet->mSize;
    message.flags = packet->flags;
    message.kind = packet->kind;
    message.address = packet->address;
    message.sub_3ABE70(protocol->error(&message));
    int number = protocol->number(&message);
    message.question = number;
    bool piece = protocol->isPiece(&message);
    if (number && !protocol->isRequest(&message)) {
        PendingQuestion *p = find(number);

        if (!p) {
            if (piece) {
                sub_3B6170(packet, "<-[bad]");
                return;
            }
            sub_3B6170(packet, "<-U");
            if (!sub_3B6500(&message))
                sub_3AA340()->print(0, "tid %d not found\n", number);
            return;
        }
        if (protocol->isPiece(&message)) {
            sub_3B65F0(&message, p);
            return;
        }
        if (p->answer) {
            sub_3B6170(packet, "<-B");
            p->answer->flags = message.flags;
            p->answer->kind = message.kind;
            p->answer->sub_3ABE70(message.sub_3BE4D0());
            if (p->answer->size < packet->mSize) {
                p->answer->sub_3ABE70(ANSWER_TOO_LONG);
            } else {
                p->answer->pieces = (void *)packet->mSize;
                memcpy(p->answer->text, packet->data, packet->mSize);
            }
            p->state = PENDING_DONE;
            return;
        }
        if (p->callback) {
            sub_3B6170(packet, "<-N");
            inCallback++;
            p->callback(&message, p->arg);
            inCallback--;
            sub_3B68A0(p);
            return;
        }
        sub_3B6170(packet, "<-?");
        sub_3AA340()->print(0, "tid %d state is wacky\n", number);
        return;
    }
    if (piece) {
        sub_3B6170(packet, "<-[bad]");
        return;
    }
    sub_3B6170(packet, "<-A");
    sub_3B6500(&message);
}

/* a long message goes in pieces: base 64, each with the size of the whole */
int TransactorImpl::sub_3B6D40(FeslBuffer *message)
{
    unsigned int length = strlen(message->text);
    unsigned int size = (length + 2) / 3 * 4;
    char *coded = (char *)sub_3ABBE0()->alloc(size + 1, 0);

    sub_3BA270(length, message->text, coded);
    FeslBuffer piece;
    piece = *message;
    piece.flags = protocol->flags(&piece, true, true);
    char *room = (char *)sub_3ABBE0()->alloc(PIECE_ROOM, 0);
    piece.text = room;
    piece.size = PIECE_ROOM;
    for (unsigned int done = 0; done < size; ) {
        char *part = coded + done;
        unsigned int more = size - done;

        if (more > PIECE_LENGTH)
            more = PIECE_LENGTH;
        char behind = part[more];
        part[more] = 0;
        room[0] = 0;
        piece.sub_3ABE80("size", size);
        piece.sub_3ABFC0("data", part);
        sub_3B6790(&piece);
        done += more;
        part[more] = behind;
    }
    sub_3ABBE0()->release(coded, 0);
    sub_3ABBE0()->release(room, 0);
    return 0;
}

/* no answer will come */
void TransactorImpl::sub_3B6EE0(PendingQuestion *p, int error)
{
    if (!p)
        return;
    if (p->answer) {
        sub_3AA340()->print(0, "TID %i --- timeout of Block request\n", p->question);
        p->answer->sub_3ABE70(error);
        p->state = PENDING_DONE;
    } else if (p->callback) {
        sub_3AA340()->print(0, "TID %i --- timeout of Nonblock request\n", p->question);
        FeslBuffer answer;
        answer.sub_3ABE70(error);
        p->callback(&answer, p->arg);
        sub_3B68A0(p);
    } else {
        sub_3AA340()->print(0, "--- ignored timeout\n");
    }
}

/* gives up what has waited too long */
void TransactorImpl::sub_3B6FB0(unsigned int now)
{
    unsigned int next = 0;
    bool none = true;

    for (int i = 0; i < 32; i++) {
        PendingQuestion *p = &pending[i];

        if (p->state) {
            if (now >= p->timeout) {
                sub_3B6EE0(p, TIMED_OUT);
                none = false;
            } else if (!next || next > p->timeout) {
                next = p->timeout;
            }
        }
    }
    if (none)
        nextTimeout = next;
}

/* sends a message; what is too long, or comes while others wait, goes into the queue */
int TransactorImpl::sub_3B7030(FeslBuffer *message, const char *direction)
{
    if (protocol->tooLong(message))
        return sub_3B6D40(message);
    if (queue.count)
        return sub_3B6790(message);
    return sub_3B6350(message, direction, conn);
}

void TransactorImpl::giveUp(int question)
{
    sub_3B6EE0(find(question), GIVEN_UP);
}

/* the text of the last message is the original's: it stands where the sending went well */
void TransactorImpl::idle(unsigned int now)
{
    conn->idle(now);
    if (nextTimeout && now >= nextTimeout)
        sub_3B6FB0(now);
    if (queue.count) {
        FeslBuffer *message = (FeslBuffer *)queue.sub_3BB930();
        int err = sub_3B6350(message, "->Q", conn);

        sub_3AA340()->error(err, "err", SOURCE, 728);
        if (!err) {
            sub_3AA340()->print(0, "Send Transaction Failed\n");
            queue.sub_3BB940();
        }
    }
}

/* asks and waits for the answer */
void TransactorImpl::block(FeslBuffer *question, FeslBuffer *answer, int milliseconds)
{
    answer->sub_3AC070();
    if (question->sub_3ABE60()) {
        answer->sub_3ABE70(BAD_QUESTION);
        return;
    }
    if (!mayGo(question)) {
        answer->sub_3ABE70(WRONG_STATE);
        return;
    }
    PendingQuestion *p = sub_3B6860();
    if (!p) {
        answer->sub_3ABE70(TOO_MANY_QUESTIONS);
        return;
    }
    if (inCallback) {
        answer->sub_3ABE70(IN_CALLBACK);
        return;
    }
    p->answer = answer;
    sub_3B64C0(p, milliseconds);
    protocol->setNumber(question, p->question);
    question->question = p->question;
    p->state = PENDING_WAITS;
    question->flags = protocol->flags(question, true, false);
    sub_3B7030(question, "->B");
    do {
        hub->sub_3AAD30();
        sub_3ABD20()->wait(10);
    } while (p->state != PENDING_DONE);
    sub_3B68A0(p);
}

/* asks; the answer goes to the callback. Without one nobody waits for an answer */
void TransactorImpl::send(FeslBuffer *question, OnlineCallback callback, int arg, int milliseconds)
{
    if (callback) {
        if (question->sub_3ABE60()) {
            FeslBuffer answer;

            answer.sub_3ABE70(BAD_QUESTION);
            callback(&answer, arg);
            return;
        }
        if (!mayGo(question)) {
            question->sub_3ABE70(WRONG_STATE);
            return;
        }
        PendingQuestion *p = sub_3B6860();
        if (!p) {
            FeslBuffer answer;

            answer.sub_3ABE70(TOO_MANY_QUESTIONS);
            callback(&answer, arg);
            return;
        }
        sub_3B64C0(p, milliseconds);
        p->callback = callback;
        p->arg = arg;
        p->state = PENDING_WAITS;
        protocol->setNumber(question, p->question);
        question->question = p->question;
    } else {
        question->question = 0;
    }
    question->flags = protocol->flags(question, true, false);
    sub_3B7030(question, callback ? "->N" : "->O");
}

/* an answer to a question of the server */
int TransactorImpl::reply(FeslBuffer *answer)
{
    if (answer->sub_3ABE60())
        return BAD_QUESTION;
    if (!mayGo(answer))
        return WRONG_STATE;
    protocol->setNumber(answer, answer->question);
    answer->flags = protocol->flags(answer, false, false);
    return sub_3B7030(answer, "->R");
}
