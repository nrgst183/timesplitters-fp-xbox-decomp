/* flags: /GS */
/* players: those of a game in the list, and the places in our own game (the original's name of the file is not known) */
#include "fesl/gamebrowser.h"

__int64 PlayerImpl::user()
{
    return userId;
}

/* a value of the player; 0 for a name that was not agreed on */
char *PlayerImpl::get(const char *name)
{
    int i = browser->sub_3B3900(&browser->playerKeys, name);

    if (i == -1)
        return 0;
    return values[i];
}

/* nobody any more */
void HostedPlayerImpl::sub_3BEAC0()
{
    browser = 0;
    playerState = 0;
    playerId.value = 0;
}

void HostedPlayerImpl::sub_3BEAD0(int newState)
{
    sub_3AA340()->print(0, "hpstate: %d -> %d\n", playerState, newState);
    playerState = newState;
}

__int64 HostedPlayerImpl::user()
{
    return userId;
}

PlayerImpl::PlayerImpl() : number(0)
{
    browser = 0;
    nameText = 0;
    values = 0;
}

/* counts the texts */
void PlayerImpl::sub_3BEB60(PlayerRecord *record)
{
    char value[64];

    pool.sub_3BB730(record->name);
    FeslArray<FeslString> *keys = &browser->playerKeys;
    int count = keys->count;
    pool.sub_3BB710(count * sizeof(char *));
    for (int i = 0; i < count; i++) {
        char *key = browser->sub_3B38E0(keys, i);
        value[0] = 0;
        if (record->sub_3B86B0(key, value, sizeof(value)))
            pool.sub_3BB730(value);
    }
}

char *HostedPlayerImpl::get(const char *name)
{
    int i = browser->sub_3B3900(&browser->playerKeys, name);

    if (i == -1)
        return 0;
    return values[i].mBuffer;
}

int HostedPlayerImpl::set(const char *name, const char *value)
{
    int i = browser->sub_3B3900(&browser->playerKeys, name);

    if (i == -1)
        return -301;
    values[i].sub_3BB690(value);
    return 0;
}

PlayerImpl::~PlayerImpl()
{
    browser = 0;
    nameText = 0;
    values = 0;
}

void PlayerImpl::sub_3BED00(PlayerRecord *record, GameBrowserImpl *games)
{
    char value[64];

    browser = games;
    number.value = record->id;
    userId = record->user;
    sub_3BEB60(record);
    pool.sub_3BB760();
    nameText = pool.sub_3BB800(record->name);
    FeslArray<FeslString> *keys = &browser->playerKeys;
    int count = keys->count;
    values = (char **)pool.sub_3BB7A0(count * sizeof(char *), true);
    for (int i = 0; i < count; i++) {
        char *key = browser->sub_3B38E0(keys, i);
        value[0] = 0;
        if (!record->sub_3B86B0(key, value, sizeof(value)))
            values[i] = 0;
        else
            values[i] = pool.sub_3BB800(value);
    }
}

HostedPlayerImpl::HostedPlayerImpl() : playerId(0)
{
    sub_3BEAC0();
}

/* somebody wants to have the place */
void HostedPlayerImpl::sub_3BEE30(EntrantRecord *record, GameBrowserImpl *games)
{
    browser = games;
    playerId.value = record->id;
    userId = record->user;
    nameText.sub_3BB690(record->name);
    ticketText.sub_3BB690(record->ticket);
    values.resize(browser->playerKeys.count);
    playerState = 1;
}

HostedPlayerImpl::~HostedPlayerImpl()
{
    sub_3BEAC0();
}
