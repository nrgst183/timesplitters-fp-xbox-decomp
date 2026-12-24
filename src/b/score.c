/* 0x0640C0-0x064CD0: score of the players and teams in the multiplayer modes */
#include <string.h>
#include "types.h"
#include "actors.h"
#include "game.h"
#include "maths.h"
#include "random.h"
#include "net.h"
#include "rules.h"

/* kills of a character by victim, 32 shorts; then two more counts */



void sub_357B00(void);

/* a player that takes part: in a network game his machine must have flag 0x10 */
static __inline int isPlaying(int i)
{
    return !netIsActive() || (sub_3568C0(i) && unk_777240[i].client && (dword_774180[unk_777240[i].client->index].flags & 0x10));
}

/* the results of every player, taken from the characters */
void sub_63EB0(void)
{
    int count = netIsActive() ? 16 : dword_74C37C;
    int i, j;
    if (byte_7DE455 == 10)
        return;
    for (i = 0; i < count; i++) {
        if (isPlaying(i)) {
            PlayerResult *result = &unk_6F0B08[i];
            Chr *chr = &g_chrs[i];
            result->unk00 = chr->index;
            result->team = chr->team;
            if (!dword_6F118C) {
                for (j = 0; j < count; j++)
                    result->kills[j] = chr->kills[j];
                result->unk4E = chr->unkA52;
            }
            if (netIsActive())
                result->unk22 = chr->unkA50;
            if (chr->prop->player && g_players[chr->index].controller >= 0)
                g_players[chr->index].flags |= 0x40000;
            strncpy(result->name24, (char *)chr->name, 42);
            result->score = chr->score;
            result->unk54 = chr->unkA64;
            result->place = chr->rank;
            result->time = chr->time;
            result->lives = chr->lives;
            result->type48 = chr->type48;
            result->unk66 = S8(chr, 0xC0D);
        }
    }
    dword_6F1188 = 1;
    if (netIsActive() && netIsHost())
        sub_357B00();
}

int sub_640C0(Chr *chr)
{
    int i, count = g_numPlayers + dword_7A2958;
    int total = 0;

    for (i = 0; i < count; i++)
        if (g_chrs[i].team != chr->team)
            total += chr->kills[i];
    if (netIsActive())
        total += chr->unkA50;
    if (dword_7DE474)
        return chr->score;
    if (g_gameFlags & 0x20)
        total -= chr->kills[chr->index];
    else if (g_gameFlags & 0x10)
        total -= chr->unkA52;
    return total;
}

static __inline int teamScore(int team)
{
    team--;
    if (team >= 0 && team < 4)
        return dword_7DE500[team];
    return 0;
}

int sub_641C0(int i)
{
    switch (byte_7DE455) {
    case 9:
        if (byte_7DE456 != 10)
            return sub_640C0(&g_chrs[i]);
    case 1:
    case 2:
    case 5:
    case 6:
    case 10:
        return g_chrs[i].unkA64;
    case 3:
        return sub_640C0(&g_chrs[i]);
    }
    return 0;
}

/* the character with the lowest rank number, or one of them at random */
Prop *sub_64240(Chr *except)
{
    int i, best = -1, rank = 0x7FFFFFFF, count = 0;

    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        Chr *chr = &g_chrs[i];
        if (except && except == chr)
            continue;
        if (chr->flags24 & 8)
            continue;
        if (byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48))
            continue;
        if (chr->rank <= rank) {
            if (chr->rank < rank)
                count = 0;
            rank = chr->rank;
            if ((unsigned int)(randomRange(0.0f, (float)count) + 0.5f) == 0)
                best = i;
            count++;
        }
    }
    if (best == -1)
        return 0;
    return g_chrs[best].prop;
}

/* the same with the highest one */
Prop *sub_64350(Chr *except)
{
    int i, count = 0, rank = 0x80000001, best = -1;

    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        Chr *chr = &g_chrs[i];
        if (except && except == chr)
            continue;
        if (chr->flags24 & 8)
            continue;
        if (byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48))
            continue;
        if (chr->rank >= rank) {
            if (chr->rank > rank)
                count = 0;
            rank = chr->rank;
            if ((unsigned int)(randomRange(0.0f, (float)count) + 0.5f) == 0)
                best = i;
            count++;
        }
    }
    if (best == -1)
        return 0;
    return g_chrs[best].prop;
}

void sub_64460(Chr *chr, int points)
{
    if (dword_7DE30C == 7 || dword_7DE30C == 6) {
        chr->unkA64 += points;
        if (chr->prop && chr->prop->player)
            statAdd(80, chr->prop->player->num, 1.0f);
        if (g_gameFlags & 1) {
            int team = chr->team - 1;
            if (team >= 0 && team < 4)
                dword_7DE500[team] += points;
        }
    }
}

/* points for a team, by the character that did something */
static void sub_641A0(int team, int points)
{
    if (g_gameFlags & 1) {
        int i = team - 1;
        if (i >= 0 && i < 4)
            dword_7DE500[i] += points;
    }
}

/* `victim` was killed by `chr`, 0 = nobody */
void sub_644D0(Chr *chr, int victim, int points)
{
    if (chr && byte_7DE456 == 18) {
        if (chr->prop != dword_7DE320)
            return;
    } else if (byte_7DE456 == 19 && g_chrs[victim].index >= g_numPlayers && sub_D6C90(g_chrs[victim].type48)) {
        return;
    }
    if (chr && byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48)) {
        dword_7DE308->chr->kills[victim] += points;
        return;
    }
    if (dword_7DE30C == 7 || dword_7DE30C == 6) {
        Chr *dead = &g_chrs[victim];
        dead->unkA52++;
        if (dword_7DE474 && dead->score > 0)
            dead->score--;
        if (chr)
            chr->kills[victim] += points;
        if (byte_7DE455 == 9 && !dword_7DE474 && byte_7DE456 != 10) {
            if (g_gameFlags & 0x10)
                sub_641A0(dead->team, -points);
            if (chr == dead) {
                if (g_gameFlags & 0x20)
                    sub_641A0(chr->team, -points);
            } else if (chr && chr->team != dead->team) {
                sub_641A0(chr->team, points);
            }
        }
    }
}

/* how often a character was killed */
int sub_64650(Chr *chr)
{
    int i, count, total = 0;

    if (g_gameFlags & 0x40)
        return chr->unkA52;
    count = g_numPlayers + dword_7A2958;
    for (i = 0; i < count; i++)
        total += g_chrs[i].kills[chr->index];
    return total;
}


/* order of the players in a mode of two teams: by time, one team after the other */
void sub_646B0(void)
{
    int count = 0;
    int i, j, k;
    int done = 0;
    int team[2];
    int best = 0, found = -1;

    if (dword_7DE460 > 0) {
        team[0] = 1;
        team[1] = 2;
    } else {
        team[0] = 2;
        team[1] = 1;
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < g_numPlayers + dword_7A2958; j++) {
            for (k = 0; k < g_numPlayers + dword_7A2958; k++) {
                Chr *chr = &g_chrs[k];
                if (chr && sub_3568C0(chr->index) && chr->team == team[i] && chr->time > best && !(done & (1 << k))) {
                    best = chr->time;
                    found = k;
                }
            }
            if (found > -1) {
                dword_7DE4C0[count] = g_chrs[found].index;
                done |= 1 << found;
                count++;
            }
            found = -1;
            best = -1;
        }
    }
}

/* Chr.time of every character from the rules (or back into the scores), then the places. loaded: the times came from elsewhere */
void sub_64810(int loaded)
{
    int i, count, place, n, best;

    if (dword_6F1188)
        return;
    if (!loaded) {
        for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
            if (sub_3568C0(i)) {
                Chr *chr = &g_chrs[i];
                if (netIsActive() && !(unk_777240[i].flags & 2))
                    chr->time = 0;
                else if ((g_gameFlags & 1) && byte_7DE456 != 16)
                    chr->time = teamScore(chr->team);
                else
                    chr->time = sub_641C0(chr->index);
                if (dword_7DE474) {
                    if (byte_7DE456 == 7 || byte_7DE456 == 9)
                        chr->time += chr->unkA64;
                    else
                        chr->time += chr->score;
                    chr->lives = chr->score;
                }
                switch (byte_7DE456) {
                case 7:
                case 9:
                    chr->time += dword_4E8CEC * -3;
                    break;
                }
                if (byte_7DE456 == 12) {
                    if (dword_7A2BC8 & (1 << chr->index)) {
                        chr->time -= 1000;
                        chr->lives = 1;
                    } else {
                        chr->time += dword_4E8CEC * -3;
                        chr->lives = 0;
                    }
                }
                if (byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48))
                    chr->time -= 1000;
            } else {
                g_chrs[i].time = 0x80000001;
            }
        }
    } else {
        for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
            if (sub_3568C0(i)) {
                Chr *chr = &g_chrs[i];
                if (dword_7DE474)
                    chr->score = chr->lives;
                if (byte_7DE456 == 12) {
                    if (chr->lives == 1)
                        dword_7A2BC8 |= 1 << chr->index;
                    else
                        dword_7A2BC8 &= ~(1 << chr->index);
                }
            }
        }
    }
    place = 1;
    count = 0;
    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        g_chrs[i].rank = 0x80000001;
        dword_7DE4C0[i] = -1;
    }
    if (byte_7DE456 == 16 && dword_7DE30C == 8) {
        sub_646B0();
        return;
    }
    do {
        best = 0x80000001;
        n = 0;
        for (i = 0; i < g_numPlayers + dword_7A2958; i++)
            if (isPlaying(i) && g_chrs[i].rank == 0x80000001 && g_chrs[i].time > best)
                best = g_chrs[i].time;
        if (best > (int)0x80000001) {
            for (i = 0; i < g_numPlayers + dword_7A2958; i++)
                if (isPlaying(i) && g_chrs[i].time == best) {
                    g_chrs[i].rank = place;
                    dword_7DE4C0[count] = g_chrs[i].index;
                    count++;
                    n++;
                }
        }
        if (g_gameFlags & 1)
            place++;
        else
            place += n;
    } while (best > (int)0x80000001);
}

static __inline char readChar(char **p)
{
    return *(*p)++;
}

/* names and scores out of a packet */
void sub_64C60(char *packet)
{
    int i;
    for (i = 0; i < 16; i++) {
        unk_6F0B08[i].name = *(Name17 *)packet;
        packet += 34;
        unk_6F0B08[i].unk4E = *(short *)packet;
        packet += 2;
    }
    for (i = 0; i < 16; i++)
        dword_7DE4C0[i] = readChar(&packet);
    dword_6F118C = 1;
    sub_63EB0();
}
