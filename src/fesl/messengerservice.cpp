/* flags: /GS */
/* the questions to the server of friends and messages */
#include "fesl/servicehub.h"
#include "fesl/messengerservice.h"
#include "fesl/platform.h"
#include "fesl/messengerconn.h"

static const char *service = "msgr";

/* those without "static" are named by the game as well, in its table 0x4C02D0 (a/friendlist.cpp) */
ServiceTag authTag(service, 'AUTH');
static ServiceTag discTag(service, 'DISC');
ServiceTag uschTag(service, 'USCH');
ServiceTag userTag(service, 'USER');
static ServiceTag paddTag(service, 'PADD');
static ServiceTag pdelTag(service, 'PDEL');
ServiceTag psetTag(service, 'PSET');
ServiceTag pgetTag(service, 'PGET');
ServiceTag raddTag(service, 'RADD');
ServiceTag radmTag(service, 'RADM');
ServiceTag rrspTag(service, 'RRSP');
ServiceTag rdelTag(service, 'RDEL');
static ServiceTag rdemTag(service, 'RDEM');
ServiceTag rnotTag(service, 'RNOT');
ServiceTag rgetTag(service, 'RGET');
ServiceTag rostTag(service, 'ROST');
static ServiceTag mlstTag(service, 'MLST');
static ServiceTag tcklTag(service, 'TCKL');
ServiceTag ginvTag(service, 'GINV');
ServiceTag grspTag(service, 'GRSP');
ServiceTag grvkTag(service, 'GRVK');
ServiceTag gnotTag(service, 'GNOT');
ServiceTag sendTag(service, 'SEND');
ServiceTag recvTag(service, 'RECV');
static ServiceTag brdcTag(service, 'BRDC');
ServiceTag epstTag(service, 'EPST');
ServiceTag epgtTag(service, 'EPGT');
ServiceTag admnTag(service, 'ADMN');
ServiceTag messengerPingTag(service, 'PING');

static ServiceTag *tags[] = {
    &authTag, &discTag, &uschTag, &userTag, &paddTag, &pdelTag, &psetTag, &pgetTag, &raddTag, &rrspTag, &radmTag, &rdelTag,
    &rdemTag, &rnotTag, &rgetTag, &rostTag, &mlstTag, &tcklTag, &ginvTag, &grspTag, &grvkTag, &gnotTag, &sendTag, &recvTag,
    &brdcTag, &epstTag, &epgtTag, &admnTag, &messengerPingTag, 0
};

/* every question needs a connection that is signed on */
static inline void begin(FeslBuffer *question, int kind)
{
    question->sub_3AC070();
    question->kind = kind;
    question->state = 3;
}

void MessengerServiceImpl::login(FeslBuffer *question, const char *session, const char *product, const char *version, const char *game, const char *resource)
{
    begin(question, 'AUTH');
    question->sub_3ABFC0("LKEY", session);
    question->sub_3ABFC0("PROD", product);
    question->sub_3ABFC0("VERS", version);
    question->sub_3ABFC0("PRES", game);
    if (resource && resource[0])
        question->sub_3ABFC0("RSRC", resource);
    else
        question->sub_3ABFC0("RSRC", "XBL");
}

void MessengerServiceImpl::loginName(FeslBuffer *question, const char *user, const char *password, const char *product, const char *version, const char *game, const char *resource)
{
    begin(question, 'AUTH');
    question->sub_3ABFC0("USER", user);
    question->sub_3ABFC0("PASS", password);
    question->sub_3ABFC0("PROD", product);
    question->sub_3ABFC0("VERS", version);
    question->sub_3ABFC0("PRES", game);
    if (resource && resource[0])
        question->sub_3ABFC0("RSRC", resource);
    else
        question->sub_3ABFC0("RSRC", "XBL");
}

void MessengerServiceImpl::leave(FeslBuffer *question)
{
    begin(question, 'DISC');
}

void MessengerServiceImpl::find(FeslBuffer *question, const char *name, const char *domain, const char *resource, bool distinct, int max)
{
    begin(question, 'USCH');
    question->sub_3ABFC0("USER", name);
    if (domain && strlen(domain))
        question->sub_3ABFC0("DOMN", domain);
    if (resource && strlen(resource))
        question->sub_3ABFC0("RSRC", resource);
    if (distinct)
        question->sub_3ABFC0("DIST", "T");
    else
        question->sub_3ABFC0("DIST", "F");
    question->sub_3ABE80("MAXR", max);
}

void MessengerServiceImpl::addPresence(FeslBuffer *question, const char *name)
{
    begin(question, 'PADD');
    question->sub_3ABFC0("USER", name);
}

void MessengerServiceImpl::removePresence(FeslBuffer *question, const char *name)
{
    begin(question, 'PDEL');
    question->sub_3ABFC0("USER", name);
}

/* what we do, for our friends. Without a session of ours it is the one of System Link */
void MessengerServiceImpl::show(FeslBuffer *question, const char *resource, int state, const char *text, const char *product, int flags, const char *session, const char *game, int titleId, const char *extra)
{
    begin(question, 'PSET');
    if (resource)
        question->sub_3ABFC0("RSRC", resource);
    switch (state) {
    case 2: question->sub_3ABFC0("SHOW", "CHAT"); break;
    case 3: question->sub_3ABFC0("SHOW", "AWAY"); break;
    case 4: question->sub_3ABFC0("SHOW", "XA"); break;
    case 5: question->sub_3ABFC0("SHOW", "DND"); break;
    case 6: question->sub_3ABFC0("SHOW", "GAME"); break;
    case 1: question->sub_3ABFC0("SHOW", "DISC"); break;
    }
    question->sub_3ABFC0("STAT", text);
    if (product)
        question->sub_3ABFC0("PROD", product);
    if (flags) {
        char letters[4] = "";
        if (flags & 1)
            strcat(letters, "V");
        if (flags & 2)
            strcat(letters, "J");
        if (flags & 4)
            strcat(letters, "P");
        question->sub_3ABFC0("ATTR", letters);
    }
    if (session) {
        question->sub_3ABFC0("SESS", session);
    } else {
        XNKID id;
        sub_3B59D0('xkid', &id, sizeof(id));
        question->sub_3ABFF0("SESS", &id, sizeof(id));
    }
    if (game)
        question->sub_3ABFC0("TITL", game);
    if (titleId)
        question->sub_3ABE80("TIID", titleId);
    if (extra)
        question->sub_3ABFC0("EXTR", extra);
}

void MessengerServiceImpl::add(FeslBuffer *question, int list, const char *name, const char *group, const char *source, bool presence, int attribute)
{
    begin(question, 'RADD');
    switch (list) {
    case 1: question->sub_3ABFC0("LIST", "B"); break;
    case 2: question->sub_3ABFC0("LIST", "I"); break;
    }
    question->sub_3ABFC0("USER", name);
    if (group)
        question->sub_3ABFC0("GROUP", group);
    if (source)
        question->sub_3ABFC0("LSRC", source);
    question->sub_3ABFC0("PRES", presence ? "Y" : "N");
    if (attribute) {
        char letters[4] = "";
        if (attribute == 1)
            strcat(letters, "A");
        else if (attribute == 2)
            strcat(letters, "M");
        else if (attribute == 3)
            strcat(letters, "I");
        question->sub_3ABFC0("ATTR", letters);
    }
}

void MessengerServiceImpl::ask(FeslBuffer *question, const char *name, const char *group, const char *source, bool presence)
{
    begin(question, 'RADM');
    question->sub_3ABFC0("USER", name);
    if (group)
        question->sub_3ABFC0("GROUP", group);
    if (source)
        question->sub_3ABFC0("LSRC", source);
    question->sub_3ABFC0("PRES", presence ? "Y" : "N");
}

void MessengerServiceImpl::answer(FeslBuffer *question, const char *name, int answer, bool presence)
{
    begin(question, 'RRSP');
    question->sub_3ABFC0("USER", name);
    switch (answer) {
    case 0: question->sub_3ABFC0("ANSW", "Y"); break;
    case 1: question->sub_3ABFC0("ANSW", "N"); break;
    case 2: question->sub_3ABFC0("ANSW", "B"); break;
    }
    if (answer == 0)
        question->sub_3ABFC0("PRES", presence ? "Y" : "N");
}

void MessengerServiceImpl::change(FeslBuffer *question, const char *name, const char *group, const char *source)
{
    begin(question, 'MLST');
    question->sub_3ABFC0("USER", name);
    if (group)
        question->sub_3ABFC0("GROUP", group);
    if (source)
        question->sub_3ABFC0("LSRC", source);
}

void MessengerServiceImpl::tickle(FeslBuffer *question, const char *name)
{
    begin(question, 'TCKL');
    if (name)
        question->sub_3ABFC0("USER", name);
}

void MessengerServiceImpl::v68(const char *name)
{
    ServiceHubImpl *library = getHub();

    library->messenger->sub_3B7AA0(name);
}

void MessengerServiceImpl::take(FeslBuffer *question, int list, const char *name, const char *group, const char *source, bool presence)
{
    begin(question, 'RDEL');
    switch (list) {
    case 1: question->sub_3ABFC0("LIST", "B"); break;
    case 2: question->sub_3ABFC0("LIST", "I"); break;
    }
    question->sub_3ABFC0("USER", name);
    if (group && strlen(group))
        question->sub_3ABFC0("GROUP", group);
    if (source && strlen(source))
        question->sub_3ABFC0("LSRC", source);
    question->sub_3ABFC0("PRES", presence ? "Y" : "N");
}

void MessengerServiceImpl::remove(FeslBuffer *question, const char *name, const char *group, const char *source)
{
    begin(question, 'RDEM');
    question->sub_3ABFC0("USER", name);
    if (group && strlen(group))
        question->sub_3ABFC0("GROUP", group);
    if (source && strlen(source))
        question->sub_3ABFC0("LSRC", source);
}

void MessengerServiceImpl::list(FeslBuffer *question, int list, const char *group, const char *source, bool presence, bool pending)
{
    begin(question, 'RGET');
    switch (list) {
    case 1: question->sub_3ABFC0("LIST", "B"); break;
    case 2: question->sub_3ABFC0("LIST", "I"); break;
    }
    if (group && strlen(group))
        question->sub_3ABFC0("GROUP", group);
    if (source && strlen(source))
        question->sub_3ABFC0("LSRC", source);
    question->sub_3ABFC0("PRES", presence ? "Y" : "N");
    question->sub_3ABFC0("PEND", pending ? "Y" : "N");
}

void MessengerServiceImpl::invite(FeslBuffer *question, const char *to, const char *session, int title, const char *text)
{
    begin(question, 'GINV');
    question->sub_3ABFC0("USER", to);
    if (session && strlen(session))
        question->sub_3ABFC0("SESS", session);
    if (title)
        question->sub_3ABE80("TITL", title);
    if (text && strlen(text))
        question->sub_3ABFC0("GSTR", text);
}

void MessengerServiceImpl::answerInvite(FeslBuffer *question, const char *to, int answer)
{
    begin(question, 'GRSP');
    question->sub_3ABFC0("USER", to);
    switch (answer) {
    case 0: question->sub_3ABFC0("ANSW", "Y"); break;
    case 1: question->sub_3ABFC0("ANSW", "N"); break;
    case 2: question->sub_3ABFC0("ANSW", "R"); break;
    }
}

void MessengerServiceImpl::cancelInvite(FeslBuffer *question, const char *to, const char *session)
{
    begin(question, 'GRVK');
    question->sub_3ABFC0("USER", to);
    question->sub_3ABFC0("SESS", session);
}

void MessengerServiceImpl::send(FeslBuffer *question, int kind, const char *to, const char *subject, const char *body, int seconds)
{
    begin(question, 'SEND');
    switch (kind) {
    case 1: question->sub_3ABFC0("TYPE", "C"); break;
    case 2: question->sub_3ABFC0("TYPE", "A"); break;
    }
    question->sub_3ABFC0("USER", to);
    question->sub_3ABFC0("SUBJ", subject);
    question->sub_3ABFC0("BODY", body);
    question->sub_3ABE80("SECS", seconds);
}

void MessengerServiceImpl::message(FeslBuffer *question, int kind, const char *to, const char *subject, const char *body, int seconds)
{
    begin(question, 'BRDC');
    switch (kind) {
    case 1: question->sub_3ABFC0("TYPE", "C"); break;
    case 2: question->sub_3ABFC0("TYPE", "A"); break;
    }
    question->sub_3ABFC0("USER", to);
    question->sub_3ABFC0("SUBJ", subject);
    question->sub_3ABFC0("BODY", body);
    question->sub_3ABE80("SECS", seconds);
}

void MessengerServiceImpl::setMail(FeslBuffer *question, const char *address, bool on)
{
    begin(question, 'EPST');
    question->sub_3ABFC0("ADDR", address);
    if (on)
        question->sub_3ABFC0("ENAB", "T");
    else
        question->sub_3ABFC0("ENAB", "F");
}

void MessengerServiceImpl::getMail(FeslBuffer *question)
{
    begin(question, 'EPGT');
}

/* the server's own text goes back to it */
void MessengerServiceImpl::pong(FeslBuffer *question, char *text, int size)
{
    begin(question, 'PING');
    question->text = text;
    question->size = size;
}

FeslSender *MessengerServiceImpl::sender()
{
    return getHub()->sub_3AA790();
}

const ServiceTag *MessengerServiceImpl::tag(FeslBuffer *message)
{
    if (message->kind == -1)
        return 0;
    for (ServiceTag **t = tags; *t; t++) {
        if ((*t)->number == message->kind)
            return *t;
    }
    return 0;
}

FeslFriends *sub_3AF230(ServiceHubImpl *hub)
{
    return new MessengerServiceImpl(hub);
}
