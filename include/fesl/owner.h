#ifndef FESL_OWNER_H
#define FESL_OWNER_H
/* FESL: the owner of a map or of statistics */

/* who something belongs to: 1 = a player, 2 = a clan (guesses) */
struct BlobOwner { __int64 id; int kind; BlobOwner() { id = 0; kind = 0; } BlobOwner(__int64 user, int k) { id = user; kind = k; } };
#endif
