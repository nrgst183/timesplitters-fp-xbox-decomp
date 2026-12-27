/* flags: /GS */
/* a lobby and the games in it (the original's name of the file is not known) */
#include <string.h>
#include "fesl/gamebrowser.h"

int LobbyImpl::gameOrderCount;
GameOrder *LobbyImpl::gameOrderRules;

void LobbyImpl::sub_3BEEE0(LobbyRecord *record, GameBrowserImpl *games_)
{
    browser = games_;
    nameText.sub_3BB690(record->name);
    localeText.sub_3BB690(record->locale);
    number.value = record->id;
    passingCount = record->passing;
    favoriteGameCount = record->favoriteGames;
    favoritePlayerCount = record->favoritePlayers;
    maxGameCount = record->maxGames;
    gameCount = record->numGames;
}

/* the lobby of System Link has the number -2 */
bool LobbyImpl::online()
{
    return number.value != -2;
}

EngineId LobbyImpl::id()
{
    return number;
}

int LobbyImpl::favoriteGames()
{
    return favoriteGameCount;
}

int LobbyImpl::favoritePlayers()
{
    return favoritePlayerCount;
}

int LobbyImpl::maxGames()
{
    return maxGameCount;
}

int LobbyImpl::numGames()
{
    return gameCount;
}

void LobbyImpl::search(bool favorites, bool notFull, bool notPrivate, int minSize, NetPair *settings, int numSettings, const char *favoritePlayers, const char *favoriteMatches, __int64 *players, int numPlayers,
    const char **matches, int numMatches, int max, int after)
{
    clear();
    browser->sub_3B2E50(number.value, favorites, notFull, notPrivate, minSize, settings, numSettings, favoritePlayers, favoriteMatches, players, numPlayers, matches, numMatches, max, after);
}

/* which of two games comes first. NONMATCHING: 576 bytes for 502: textB is in ebx there and the rule on the stack, here the rule has a register and textB has none */
int LobbyImpl::compareGames(NetMatch *a, NetMatch *b)
{
    int order = 0;

    for (int i = 0; i < gameOrderCount; i++) {
        GameOrder *rule = &gameOrderRules[i];
        char *textA = 0, *textB = 0;
        int numberA = 0, numberB = 0;
        bool flagA = false, flagB = false;

        order = 0;
        switch (rule->what) {
        case 0:
            textA = a->name();
            textB = b->name();
            break;
        case 5:
            if (rule->name) {
                textA = a->get(rule->name);
                textB = b->get(rule->name);
            }
            break;
        case 6:
            if (rule->name) {
                textA = a->status(rule->name);
                textB = b->status(rule->name);
            }
            break;
        case 1:
            flagA = a->favorite();
            flagB = b->favorite();
            break;
        case 2:
            numberA = a->maxPlayers();
            numberB = b->maxPlayers();
            break;
        case 3:
            numberA = a->numPlayers();
            numberB = b->numPlayers();
            break;
        case 4:
            numberA = a->ping();
            numberB = b->ping();
            break;
        }
        switch (rule->what) {
        case 0:
        case 5:
        case 6:
            if (textA && textB)
                order = strcmp(textA, textB);
            break;
        case 1:
            if (flagA && !flagB)
                order = 1;
            else if (!flagA && flagB)
                order = -1;
            break;
        case 2:
        case 3:
        case 4:
            if (numberA < numberB)
                order = -1;
            else if (numberA > numberB)
                order = 1;
            break;
        }
        if (order > 0)
            return rule->ascending ? 1 : -1;
        if (order < 0)
            return rule->ascending ? -1 : 1;
    }
    return order;
}

void LobbyImpl::sub_3BF3A0(GameDetailRecord *record)
{
    GameImpl *game = this->game(record->game);

    if (game)
        game->sub_3BE2E0(record);
}

/* true when it was the last player of the game */
bool LobbyImpl::sub_3BF3F0(PlayerRecord *record, int question)
{
    GameImpl *game = this->game(record->game);

    if (game)
        return game->sub_3BE3B0(record, question);
    return false;
}

NetMatch *LobbyImpl::matchById(int id)
{
    return games.find(id);
}

/* the next game of the list, true when it was the last; or news of one we have */
bool LobbyImpl::sub_3BF4E0(GameRecord *record, bool listed, int question)
{
    if (listed) {
        if (question == this->question) {
            GameImpl *game = games[gamesReceived];
            if (game) {
                gamesReceived++;
                game->sub_3BE6F0(record, browser, listed, question);
                return gamesReceived >= games.count;
            }
        }
    } else {
        GameImpl *game = games.find(record->game);
        if (game)
            game->sub_3BE6F0(record, browser, listed, question);
    }
    return false;
}

void LobbyImpl::clear()
{
    games.clear();
    gamesReceived = 0;
    question = 0;
}

NetMatch *LobbyImpl::match(int i)
{
    return games[i];
}

void LobbyImpl::sortMatchesBy(int (*order)(NetMatch *a, NetMatch *b))
{
    if (order)
        games.sort(order);
}

void LobbyImpl::sortMatches(int count, GameOrder *order)
{
    if (count > 0 && order) {
        gameOrderCount = count;
        gameOrderRules = order;
        games.sort(compareGames);
    }
}

LobbyImpl::LobbyImpl() : number(0)
{
    browser = 0;
    gamesReceived = 0;
    passingCount = 0;
    favoriteGameCount = 0;
    favoritePlayerCount = 0;
    maxGameCount = 0;
    gameCount = 0;
}

LobbyImpl::~LobbyImpl()
{
    browser = 0;
}

/* so many games follow */
void LobbyImpl::sub_3BF730(GameListRecord *record, int question)
{
    games.resize(record->numGames);
    gamesReceived = 0;
    this->question = question;
}
