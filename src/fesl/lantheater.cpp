/* flags: /GS */
/* System Link in place of the theater server (the original's name of the file is not known) */
#include "fesl/lantheater.h"

/* nothing to do; the original has one empty function for this and three other places (0x3C4720) */
void LanTheater::setReceiver(PacketReceiver *)
{
}

/* takes the place of the connection the questions go to */
void LanTheater::sub_3BFE70(TransactorImpl *questions)
{
    attached = true;
    transactor = questions;
    server = questions->conn;
    questions->sub_3B64B0(this);
    server->setReceiver(this);
    if (!alsoServer)
        transactor->connected();
}

int LanTheater::idle(unsigned int now)
{
    return emulator->sub_3C64E0(now);
}

/* what the real server's connection says goes on to the questions */
void LanTheater::connected()
{
    transactor->connected();
}

void LanTheater::broken()
{
    transactor->broken();
}

void LanTheater::receive(FeslPacket *packet)
{
    transactor->receive(packet);
}

/* CGAM: opens our game */
void LanTheater::sub_3BFEF0(FeslBuffer *question)
{
    char ugid[37];
    char name[128];

    question->sub_3AC030("NAME", name, sizeof(name));
    int port = question->sub_3ABEB0("PORT", 0);
    int maxPlayers = question->sub_3ABEB0("MAX-PLAYERS", 0);
    int number = question->sub_3ABEB0("TID", 0);
    question->sub_3AC030("UGID", ugid, sizeof(ugid));
    emulator->sub_3C4590(number, name, port, maxPlayers, ugid);
}

/* RGAM: closes it */
void LanTheater::sub_3BFFA0(FeslBuffer *question)
{
    emulator->sub_3C4FB0(question->sub_3ABEB0("TID", 0));
}

/* EGRS: may he come in */
void LanTheater::sub_3BFFC0(FeslBuffer *question)
{
    int number = question->sub_3ABEB0("TID", 0);
    bool allowed = question->sub_3ABF70("ALLOWED", false);
    int player = question->sub_3ABEB0("PID", 0);
    int reason = question->sub_3ABEB0("REASON", 0);

    emulator->sub_3C55B0(number, allowed, player, reason);
}

/* PENT: he is in */
void LanTheater::sub_3C0030(FeslBuffer *question)
{
    int number = question->sub_3ABEB0("TID", 0);
    int player = question->sub_3ABEB0("PID", 0);

    emulator->sub_3C4970(number, player);
}

/* PLVT: he has left */
void LanTheater::sub_3C0070(FeslBuffer *question)
{
    int number = question->sub_3ABEB0("TID", 0);
    int player = question->sub_3ABEB0("PID", 0);

    emulator->sub_3C5770(number, player);
}

LanTheater::LanTheater(bool server_, GameBrowserImpl *games)
{
    transactor = 0;
    server = 0;
    alsoServer = server_;
    attached = false;
    browser = games;
    emulator = new LanTheaterEmulator(this, games);
}

LanTheater::~LanTheater()
{
    if (attached) {
        transactor->sub_3B64B0(server);
        server->setReceiver(transactor);
        attached = false;
    }
    delete emulator;
    browser = 0;
    transactor = 0;
    server = 0;
}

/* the only lobby there is */
void LanTheater::sub_3C0180(int question)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));

    message.kind = 'LDAT';
    message.sub_3ABE80("TID", question);
    message.sub_3ABE80("LID", -2);
    message.sub_3ABFC0("NAME", "LAN");
    sub_3B7C40(&message);
}

/* CONN: we are the server */
void LanTheater::sub_3C0210(FeslBuffer *question)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));

    message.kind = 'CONN';
    message.sub_3ABE80("PROT", 2);
    message.sub_3ABE80("TIME", 0);
    copyNumber(question, &message);
    sub_3B7C40(&message);
}

/* USER: anybody may sign in */
void LanTheater::sub_3C02B0(FeslBuffer *question)
{
    char values[64];
    char name[32];
    FeslBuffer message(values, sizeof(values));

    message.kind = 'USER';
    question->sub_3AC030("NAME", name, sizeof(name));
    message.sub_3ABFC0("NAME", name);
    copyNumber(question, &message);
    emulator->sub_3C4570(name);
    sub_3B7C40(&message);
}

/* RLST: no regions */
void LanTheater::sub_3C0370(FeslBuffer *question)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));

    message.kind = 'RLST';
    message.sub_3ABE80("NUM-REGIONS", 0);
    copyNumber(question, &message);
    sub_3B7C40(&message);
}

/* LLST: one lobby, and this is it */
void LanTheater::sub_3C0400(FeslBuffer *question)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));

    message.kind = 'LLST';
    message.sub_3ABE80("NUM-LOBBIES", 1);
    copyNumber(question, &message);
    sub_3B7C40(&message);
    sub_3C0180(question->sub_3ABEB0("TID", 0));
}

/* what needs no more than an answer */
void LanTheater::sub_3C04A0(int kind, FeslBuffer *question)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));

    message.kind = kind;
    message.flags = 'unsp';
    copyNumber(question, &message);
    sub_3B7C40(&message);
}

/* a question of our own side. What is not for the cable goes on to the real server, when there is one */
int LanTheater::send(FeslPacket *packet)
{
    FeslBuffer message;

    message.text = packet->data;
    message.size = packet->mSize;
    message.flags = packet->flags;
    message.kind = packet->kind;
    if (!alsoServer) {
        switch (message.kind) {
        case 'CONN': sub_3C0210(&message); return 0;
        case 'USER': sub_3C02B0(&message); return 0;
        case 'RLST': sub_3C0370(&message); return 0;
        case 'LLST': sub_3C0400(&message); return 0;
        }
    }
    if (message.sub_3ABEB0("LID", 0) == -2) {
        switch (message.kind) {
        case 'GLST': emulator->sub_3C62D0(&message); break;
        case 'GDAT': emulator->sub_3C6340(&message); break;
        case 'EGAM': emulator->sub_3C6410(&message); break;
        case 'ECNL': emulator->sub_3C5540(&message); break;
        case 'CGAM': sub_3BFEF0(&message); break;
        case 'HGAM': sub_3C04A0('HGAM', &message); break;
        case 'KEEP': sub_3C04A0('KEEP', &message); break;
        case 'RESV': sub_3C04A0('RESV', &message); break;
        }
        return 0;
    }
    HostedGameImpl *hosted = browser->mHostedGame;
    if (hosted) {
        if (hosted->lobby().value == -2) {
            switch (message.kind) {
            case 'RGAM': sub_3BFFA0(&message); break;
            case 'EGRS': sub_3BFFC0(&message); break;
            case 'PENT': sub_3C0030(&message); break;
            case 'PLVT': sub_3C0070(&message); break;
            }
            return 0;
        }
    }
    if (alsoServer)
        return server->send(packet);
    return 0;
}

/* an answer without values */
void LanTheater::sub_3C0890(int kind, int question, int flags)
{
    char values[32];
    FeslBuffer message(values, sizeof(values));

    message.kind = kind;
    message.flags = flags;
    message.sub_3ABE80("TID", question);
    sub_3B7C40(&message);
}

/* CGAM: our game is open */
void LanTheater::sub_3C0900(int question, int game, int maxPlayers, const char *ugid)
{
    char values[64];
    FeslBuffer message(values, sizeof(values));

    message.kind = 'CGAM';
    message.sub_3ABE80("TID", question);
    message.sub_3ABE80("GID", game);
    message.sub_3ABE80("LID", -2);
    message.sub_3ABE80("MAX-PLAYERS", maxPlayers);
    message.sub_3ABFC0("UGID", ugid);
    message.sub_3ABFC0("SECRET", "0");
    sub_3B7C40(&message);
}
