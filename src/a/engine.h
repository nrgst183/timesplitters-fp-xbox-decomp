#ifndef A_ENGINE_H
#define A_ENGINE_H
/* what the online code of the game shares: the objects of the network library that it calls through their tables, and its own messages */
#include "fesl.h"
#include "fesl/address.h"
#include "fesl/owner.h"
#include "fesl/matches.h"
#include "fesl/log.h"

/* one of our own to another machine; it goes out behind four bytes of 0xFF, all numbers with the high byte first */
struct NetMessage {                /* 20 bytes */
    int   kind, target;         /* "GRES", "HALB" for the answer to a player who joins */
    char *data;
    unsigned int size;
    FeslAddress *address;
    NetMessage(char *buffer = 0, unsigned int length = 0)
    {
        kind = 0;
        target = 0;
        data = buffer;
        size = length;
        memset(buffer, 0, length);
    }
};

/* what the host tells a machine that wants to join, 60 bytes */
struct JoinInfo { XNKID id; XNKEY key; XNADDR address; };

#endif
