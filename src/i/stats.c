/* per player statistics, 0x2382B0 - 0x23A040 */
#include <string.h>
#include "i.h"
#include "system.h"
#include "game.h"
#include "text.h"
#include "net.h"
#include "actors.h"
#include "level.h"
#include "chrcalls.h"
#include "rules.h"
#include "profile.h"
#include "weapons.h"
#include "maths.h"
#include "matchvars.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define MAX_STAT_PLAYERS (byte_7DE455 == 10 ? 2 : 26)

typedef struct PlayerStats {    /* 2508 bytes */
    float stat[97];
    float weapon[70][5];
    float versus[26][6];        /* per opponent */
    int   streak;               /* 0x96C opponents beaten since he last died */
    float times[20];            /* 0x970 of the last ones, seconds, a ring */
    int   newest;               /* 0x9C0 in times */
    int   quick;                /* 0x9C4 how many followed each other within 4 seconds */
    float last;                 /* 0x9C8 seconds, the last one */
} PlayerStats;
ASSERT_SIZE(PlayerStats, 2508);


int   sub_35DE70(void);

static PlayerStats *dword_75CCC0;   /* 26 players, 2 in story mode */
extern float dword_78CD60[11];  /* challenge statistics */
static int   dword_75CCD0[16][3];      /* medals each player has won, -1 none */
static int   dword_75CE50, dword_75CCC4;
static int   dword_75CCC8, dword_75CE54;
static int   dword_75CD90[16][3];


static int statPlayerValid(int player)
{
    return byte_7DE455 != 10
        ? dword_79094C == 101
            ? player < 26 && player < dword_5236C4
            : player < 26 && player < (!(g_gameFlags & 0x40) ? g_numPlayers + dword_7A2958 : netIsActive() ? 16 : g_numPlayers + dword_7A2958)
        : player < 2 && player < (netIsActive() ? 16 : g_numPlayers + dword_7A2958);
}

void statsClear(void)
{
    int i, j;
    for (i = 0; i < MAX_STAT_PLAYERS; i++) {
        PlayerStats *stats = &dword_75CCC0[i];
        memset(stats->stat, 0, sizeof(stats->stat));
        stats->stat[70] = 3.4028235e38f;
        memset(stats->weapon, 0, sizeof(stats->weapon));
        memset(stats->versus, 0, sizeof(stats->versus));
        for (j = 0; j < 11; j++)
            dword_78CD60[j] = 0;
        stats->streak = 0;
        stats->newest = 0;
        stats->last = -100.0f;
        stats->quick = 0;
    }
    memset(dword_75CD90, 0, sizeof(dword_75CD90));
    memset(dword_75CCD0, -1, sizeof(dword_75CCD0));
    dword_75CE50 = 0;
    dword_75CCC4 = 1;
}

void statSet(int stat, int player, float value)
{
    if (statPlayerValid(player) && dword_7DE30C == 7)
        dword_75CCC0[player].stat[stat] = value;
}

void challengeStatSet(int stat, int player, float value)
{
    if (statPlayerValid(player) && (g_gameFlags & 0x40))
        dword_78CD60[stat] = value;
}

void challengeStatAdd(int stat, int player, float value)
{
    if (statPlayerValid(player) && (g_gameFlags & 0x40))
        dword_78CD60[stat] += value;
}

void statAdd(int stat, int player, float value)
{
    if (statPlayerValid(player) && dword_7DE30C == 7)
        dword_75CCC0[player].stat[stat] += value;
}

float challengeStatGet(int stat, int player)
{
    if (statPlayerValid(player) && (g_gameFlags & 0x40))
        return dword_78CD60[stat];
    return 0;
}

float statGet(int stat, int player)
{
    if (statPlayerValid(player)) {
        PlayerStats *stats = &dword_75CCC0[player];
        return stats->stat[stat];
    }
    return 0;
}

void statAddWeapon(int stat, int player, int weapon, float value)
{
    if (statPlayerValid(player) && weapon < 70 && dword_7DE30C == 7)
        dword_75CCC0[player].weapon[weapon][stat] += value;
}

void statAddVersus(int stat, int player, int opponent, float value)
{
    if (statPlayerValid(player) && statPlayerValid(opponent) && dword_7DE30C == 7)
        dword_75CCC0[player].versus[opponent][stat] += value;
}

static float statGetWeapon(int stat, int player, int weapon)
{
    if (statPlayerValid(player) && weapon < 70) {
        PlayerStats *stats = &dword_75CCC0[player];
        return stats->weapon[weapon][stat];
    }
    return 0;
}

/* the results of a game go into the totals of a profile */
void sub_238670(StatTotals *totals, int player)
{
    int i, j, weapon;

    totals->unk0C += statGet(41, player);
    totals->unk10 += statGet(0, player);
    totals->unk14 += statGet(1, player);
    totals->unk20 += statGet(8, player);
    totals->unk24 += statGet(9, player);
    totals->unk28 += statGet(13, player);
    totals->unk2C += statGet(15, player);
    totals->unk30 += statGet(16, player);
    totals->unk34 += statGet(17, player);
    totals->unk38 += statGet(23, player) - statGet(24, player);
    totals->unk3C += statGet(24, player);
    totals->unk40 += statGet(25, player);
    totals->unk44 += statGet(33, player);
    totals->unk48 += statGet(68, player);
    totals->unk294 += statGet(48, player);
    totals->unk298 += statGet(75, player);
    totals->unk28C += statGet(77, player);
    totals->unk2A0 += statGet(78, player);
    if (sub_65250()) {
        if (statGet(5, player) > totals->unk18)
            totals->unk18 = statGet(5, player);
        if (statGet(7, player) > totals->unk1C)
            totals->unk1C = statGet(7, player);
        for (weapon = 0; weapon < 70; weapon++) {
            totals->hits[weapon] += statGetWeapon(0, player, weapon);
            totals->time[weapon] += statGetWeapon(3, player, weapon);
        }
        totals->hits[70] += statGet(64, player);
        totals->time[70] += statGet(65, player);
    }
    if (byte_7DE455 == 10 && !(g_gameFlags & 0x40)) {
        totals->unk284 += statGet(66, player);
        totals->unk288 += statGet(67, player);
        totals->unk290 += statGet(76, player);
    }
    for (i = 0; i < 59; i++)
        for (j = 0; j < 3; j++)
            if (dword_75CCD0[player][j] == i && byte_7DE455 != 10 && !(g_gameFlags & 0x40))
                totals->medals[i] = 1;
}

int sub_238D20(int row, int column)
{
    if (row >= 0 && row < 16 && column >= 0 && column < 3)
        return dword_75CD90[row][column];
    return 0;
}

int sub_238D50(int row)
{
    int n = 0;
    if (row < 16) {
        if (dword_75CD90[row][0])
            n = 1;
        if (dword_75CD90[row][1])
            n++;
        if (dword_75CD90[row][2])
            n++;
    }
    return n;
}

/* metres to kilometres or miles; returns 1 for kilometres */
int statConvertDistance(float metres, float *out)
{
    float unit = 1609.344f;
    int metric = g_language != 0;
    if (metric)
        unit = 1000.0f;
    *out = metres / unit;
    return metric;
}

void statsAlloc(void)
{
    dword_75CCC0 = memAlloc(MAX_STAT_PLAYERS * sizeof(PlayerStats), 1);
    statsClear();
}

#define NOW ((1.0f / dword_4E8CEC) * dword_7DE318)

/* who beat chr (0 or chr himself: nobody else) */
void sub_238E00(Chr *who, Chr *chr)
{
    statAdd(1, chr->index, 1.0f);
    if (who && who != chr) {
        statAdd(0, who->index, 1.0f);
        statAddVersus(1, chr->index, who->index, 1.0f);
        statAddVersus(0, who->index, chr->index, 1.0f);
        statAddWeapon(1, who->index, who->unk094, 1.0f);
        if (chr->unk044 == 2)
            statAdd(66, who->index, 1.0f);
        else if (sub_160F50(chr->prop))
            statAdd(67, who->index, 1.0f);
        if (chr->type48 == 93 || chr->type48 == 94 || chr->type48 == 95 || chr->type48 == 135 || chr->type48 == 154
         || chr->type48 == 155 || chr->type48 == 172)
            statAdd(77, who->index, 1.0f);
    }
    if (statPlayerValid(chr->index)) {
        dword_75CCC0[chr->index].streak = 0;
        dword_75CCC0[chr->index].quick = 0;
        dword_75CCC0[chr->index].newest = 0;
    }
    if (who == chr) {
        statAdd(2, chr->index, 1.0f);
    } else {
        statAdd(4, chr->index, 1.0f);
        if (who) {
            statAdd(3, who->index, 1.0f);
            if (statPlayerValid(who->index)) {
                int at, count, i;
                float newest;

                if (dword_75CCC0[who->index].streak)
                    dword_75CCC0[who->index].newest = (dword_75CCC0[who->index].newest + 1) % 20;
                dword_75CCC0[who->index].times[dword_75CCC0[who->index].newest] = NOW;
                dword_75CCC0[who->index].streak++;
                if (dword_75CCC0[who->index].streak > dword_75CCC0[who->index].stat[5])
                    statSet(5, who->index, (float)dword_75CCC0[who->index].streak);
                /* how many within the last 3 seconds; the most of it is statistic 6 */
                at = dword_75CCC0[who->index].newest;
                newest = dword_75CCC0[who->index].times[at];
                count = 0;
                for (i = 0; i < MIN(dword_75CCC0[who->index].streak, 20); i++) {
                    if (dword_75CCC0[who->index].times[at] > newest - 3.0f)
                        count++;
                    at = (at + 19) % 20;
                }
                if (count > dword_75CCC0[who->index].stat[6])
                    statSet(6, who->index, (float)count);
                if (!dword_75CCC0[who->index].quick)
                    dword_75CCC0[who->index].quick = 1;
                if (NOW < dword_75CCC0[who->index].last + 4.0f)
                    dword_75CCC0[who->index].quick++;
                if (dword_75CCC0[who->index].quick > statGet(7, who->index))
                    statSet(7, who->index, (float)dword_75CCC0[who->index].quick);
                dword_75CCC0[who->index].last = NOW;
                if (who->prop && who->prop->player && who->prop->player->controller >= 0) {
                    if (dword_75CCC0[who->index].streak != 3) {
                        if (dword_75CCC0[who->index].streak >= 15 && dword_75CCC0[who->index].streak % 15 == 0)
                            sub_164A30(30);
                    } else {
                        sub_164A30(25);
                    }
                }
            }
        }
    }
    if (statPlayerValid(chr->index)) {
        if (statGet(69, chr->index) < statGet(70, chr->index))
            statSet(70, chr->index, statGet(69, chr->index));
        if (statGet(69, chr->index) > statGet(71, chr->index))
            statSet(71, chr->index, statGet(69, chr->index));
        statSet(69, chr->index, 0.0f);
    }
}

void sub_239590(Chr *a, Chr *b, int kind)
{
    switch (kind) {
    case 0: case 1: case 2:
        if (a)
            statAdd(15, a->index, 1.0f);
        break;
    case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
        if (a)
            statAdd(16, a->index, 1.0f);
        break;
    case 3: case 4:
        if (a)
            statAdd(13, a->index, 1.0f);
        statAdd(28, b->index, 1.0f);
        break;
    case 13: case 14: case 15: case 16: case 17: case 18:
        if (a)
            statAdd(17, a->index, 1.0f);
        break;
    }
}

int statFindHighest(int stat, int count)
{
    int best = -1;
    float bestValue = -1.0f;
    int i;
    for (i = 0; i < count; i++) {
        if (sub_3568C0(i) && statGet(stat, i) > bestValue) {
            best = i;
            bestValue = statGet(stat, i);
        }
    }
    return best;
}

int statFindLowest(int stat, int count)
{
    int best = -1;
    float bestValue = 3.4028235e38f;
    int i;
    for (i = 0; i < count; i++) {
        if (sub_3568C0(i) && statGet(stat, i) < bestValue) {
            best = i;
            bestValue = statGet(stat, i);
        }
    }
    return best;
}

float statAverage(int stat, int count)
{
    float total = 0;
    int n = 0;
    int i;
    for (i = 0; i < count; i++) {
        if (sub_3568C0(i)) {
            total += statGet(stat, i);
            n++;
        }
    }
    return total / n;
}

/* set at the end of a game */
static void statSetResult(int stat, int player, float value)
{
    if (statPlayerValid(player) && dword_7DE30C == 8)
        dword_75CCC0[player].stat[stat] = value;
}

static __inline int statNumPlayers(void)
{
    if (byte_7DE455 == 10 || (g_gameFlags & 0x40))
        return netIsActive() ? 16 : g_numPlayers + dword_7A2958;
    return g_numPlayers + dword_7A2958;
}

/* the game is over: works out the shares and the favourite weapon of each player */
void sub_239820(void)
{
    float seconds = NOW;
    int i, j;

    dword_75CCC8 = sub_356940();
    dword_75CE54 = g_chrs[sub_356800(0)].rank;
    if (seconds == 0.0f)
        seconds = 0.1f;
    for (i = 0; i < statNumPlayers(); i++) {
        if (statGet(8, i) != 0.0f) {
            statSetResult(10, i, statGet(9, i) / statGet(8, i));
            statSetResult(11, i, (statGet(8, i) - statGet(9, i)) / statGet(8, i));
        } else {
            statSetResult(10, i, 0.0f);
            statSetResult(11, i, 1.0f);
        }
        if (statGet(9, i) != 0.0f) {
            statSetResult(18, i, statGet(13, i) / statGet(9, i));
            statSetResult(19, i, statGet(15, i) / statGet(9, i));
            statSetResult(20, i, statGet(16, i) / statGet(9, i));
            statSetResult(21, i, statGet(17, i) / statGet(9, i));
            statSetResult(22, i, statGet(12, i) / statGet(9, i));
        } else {
            statSetResult(18, i, 0.0f);
            statSetResult(19, i, 0.0f);
            statSetResult(20, i, 0.0f);
            statSetResult(21, i, 0.0f);
            statSetResult(22, i, 0.0f);
        }
    }
    for (i = 0; i < statNumPlayers(); i++) {
        int favourite = 0, hits = 0;
        float longest = 0.0f, total = 0.0f;

        for (j = 0; j < 70; j++) {
            if (statGetWeapon(3, i, j) > longest) {
                favourite = j;
                hits = (int)statGetWeapon(0, i, j);
                longest = statGetWeapon(3, i, j);
            }
            total += statGetWeapon(4, i, j);
        }
        if (statGet(65, i) > longest) {
            favourite = 70;
            longest = statGet(65, i);
            hits = (int)statGet(64, i);
        }
        statSetResult(45, i, (float)favourite);
        statSetResult(46, i, (float)hits);
        if (statGet(8, i) > 0.0f)
            statSetResult(47, i, hits / statGet(8, i));
        else
            statSetResult(47, i, 0.0f);
        statSetResult(61, i, total / seconds);
    }
}

static float statGetVersus(int stat, int player, int opponent)
{
    if (statPlayerValid(player) && statPlayerValid(opponent)) {
        PlayerStats *stats = &dword_75CCC0[player];
        return stats->versus[opponent][stat];
    }
    return 0;
}

static void statSetVersusResult(int stat, int player, int opponent, float value)
{
    if (statPlayerValid(player) && statPlayerValid(opponent) && dword_7DE30C == 8)
        dword_75CCC0[player].versus[opponent][stat] = value;
}

static void statAddResult(int stat, int player, float value)
{
    if (statPlayerValid(player) && dword_7DE30C == 8)
        dword_75CCC0[player].stat[stat] += value;
}

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

/* a time or a distance is handed to the online service as the float itself */
static __inline unsigned int floatBits(float x)
{
    unsigned int bits = *(unsigned int *)&x;

    return bits;
}

/* 0 to 2 for the best three, 3 for the others */
static __inline int rankPlace(void)
{
    switch (dword_75CE54) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 3:
        return 2;
    default:
        return 3;
    }
}

/* the game had an end that could be reached: only then it counts online (guess) */
static __inline int hasLimit(void)
{
    return dword_7DE460
        || (byte_7DE455 == 9 && dword_7DE464)
        || (byte_7DE455 != 9 && ((byte_7DE455 != 2 && byte_7DE455 != 6) || dword_7DE468));
}

/* The results of player i for the online service. The original stores each float, reads it back and copies it: only a volatile variable gives that. */
#define SEND_COUNT(number, stat) sub_35EC20(g_players[i].controller, number, (unsigned int)statGet(stat, i))
#define SEND_FLOAT(number, x) (value = (x), sub_35EC20(g_players[i].controller, number, floatBits(value)))
/* one number for the time played in a level, the one 16 further on for the games there */
#define SEND_LEVEL(number) (sub_35EC20(0, number, floatBits(value)), sub_35EC20(0, (number) + 16, 1))

/* the game is over: the medals of each player, and the report to the online service */
void sub_23A040(void)
{
    float share[26];
    float award[26][59];        /* 1 or more = earned; the numbers of the medals */
    float total = 0.0f, seconds = NOW, mean26, mean33, mean48, mean48b, way;
    int i, j, k, place, best;

    if (seconds == 0.0f)
        seconds = 0.1f;
    if (byte_7DE455 == 10 || (g_gameFlags & 0x40))
        return;

    for (i = 0; i < statNumPlayers(); i++) {
        for (j = 0; j < statNumPlayers(); j++)
            statSetVersusResult(5, i, j, statGetVersus(4, i, j) / seconds);
        if (statGet(48, i) != 0.0f) {
            statSetResult(51, i, statGet(50, i) / statGet(48, i));
            statSetResult(53, i, statGet(52, i) / statGet(48, i));
        } else {
            statSetResult(51, i, 0.0f);
            statSetResult(53, i, 0.0f);
        }
        statSetResult(55, i, statGet(54, i) / seconds);
        statSetResult(57, i, statGet(56, i) / seconds);
        statSetResult(59, i, statGet(58, i) / seconds);
    }

    /* how much he had of the better weapons, against the average */
    for (i = 0; i < statNumPlayers(); i++) {
        share[i] = 0.0f;
        for (j = 0; j < 70; j++) {
            float held = statGetWeapon(3, i, j);
            float price = dword_4FA128[j].unk08;        /* percent (guess) */
            share[i] += ((1.0f / seconds) * held) * (1.0f - price * 0.01f);
        }
        total += share[i];
    }
    for (i = 0; i < statNumPlayers(); i++) {
        float value = 0.0f;
        if (total != 0.0f)
            value = share[i] / (total / statNumPlayers());
        statSetResult(44, i, value);
    }
    for (i = 0; i < statNumPlayers(); i++)
        statSetResult(60, i, 0.0f);
    for (i = 0; i < g_numPlayers; i++)
        for (j = 0; j < g_numPlayers; j++)
            statAddResult(60, i, statGetVersus(5, j, i));

    for (i = 0; i < statNumPlayers(); i++)
        memset(award[i], 0, sizeof(award[i]));

    best = statFindHighest(0, statNumPlayers());
    if (best >= 0 && statGet(0, best) > 15.0f)
        award[best][0] = 1.0f;
    best = statFindHighest(1, statNumPlayers());
    if (best >= 0 && statGet(1, best) > 10.0f)
        award[best][1] = 1.0f;
    best = statFindHighest(79, statNumPlayers());
    if (best >= 0 && statGet(79, best) > 200.0f)
        award[best][50] = 1.0f;
    for (i = 0; i < statNumPlayers(); i++)
        if (statGet(0, i) == 0.0f)
            award[i][40] = 1.0f;
    best = statFindHighest(2, g_numPlayers);
    if (best >= 0 && statGet(2, best) > 4.0f)
        award[best][2] = 1.0f;
    for (i = 0; i < statNumPlayers(); i++)
        if (dword_75CCC0[i].stat[5] >= 7.0f)
            award[i][3] = 1.0f;
    for (i = 0; i < statNumPlayers(); i++)
        if (dword_75CCC0[i].stat[6] >= 4.0f)
            award[i][4] = 1.0f;
    for (i = 0; i < statNumPlayers(); i++)
        if (dword_75CCC0[i].stat[7] >= 5.0f)
            award[i][5] = 1.0f;
    best = statFindHighest(10, g_numPlayers);
    if (best >= 0 && statGet(8, best) > 20.0f && statGet(10, best) > 0.7f)
        award[best][6] = 1.0f;
    best = statFindHighest(11, g_numPlayers);
    if (best >= 0 && statGet(8, best) > 20.0f && statGet(11, best) > 0.7f)
        award[best][7] = 1.0f;
    best = statFindHighest(22, g_numPlayers);
    if (best >= 0 && statGet(8, best) > 30.0f && statGet(22, best) > 0.1f)
        award[best][8] = 1.0f;
    best = statFindHighest(13, g_numPlayers);
    if (best >= 0 && statGet(8, best) > 15.0f && statGet(18, best) > 0.1f)
        award[best][9] = 1.0f;
    best = statFindHighest(14, statNumPlayers());
    if (best >= 0 && statGet(14, best) > 6.0f)
        award[best][10] = 1.0f;
    best = statFindHighest(29, statNumPlayers());
    if (best >= 0 && statGet(29, best) > 6.0f)
        award[best][11] = 1.0f;
    best = statFindHighest(23, statNumPlayers());
    if (best >= 0 && statGet(23, best) > 5.0f)
        award[best][12] = 1.0f;
    best = statFindHighest(24, statNumPlayers());
    if (best >= 0 && statGet(24, best) > 3.0f)
        award[best][13] = 1.0f;
    mean26 = statAverage(26, statNumPlayers());
    for (i = 0; i < statNumPlayers(); i++)
        if (mean26 > 0.0f && statGet(26, i) >= 20.0f)
            award[i][14] = 1.0f;
    mean33 = statAverage(33, statNumPlayers());
    for (i = 0; i < statNumPlayers(); i++)
        if (mean33 > 0.0f && statGet(33, i) >= 20.0f && statGet(33, i) / statGet(8, i) >= 0.04f)
            award[i][15] = 1.0f;
    best = statFindHighest(34, statNumPlayers());
    if (best >= 0 && statGet(34, best) > 3.0f) {
        award[best][16] = 1.0f;
        for (i = 0; i < g_numPlayers; i++)
            if (NOW > 120.0f && statGet(34, i) < 1.0f)
                award[i][18] = 1.0f;
    }
    best = statFindHighest(35, statNumPlayers());
    if (best >= 0 && statGet(35, best) > 2.0f) {
        award[best][17] = 1.0f;
        for (i = 0; i < g_numPlayers; i++)
            if (NOW > 120.0f && statGet(35, i) < 1.0f)
                award[i][19] = 1.0f;
    }

    /* the way each one went, against the average */
    mean48 = statAverage(48, statNumPlayers());
    for (i = 0; i < statNumPlayers(); i++) {
        if (mean48 > 0.0f) {
            float ratio = dword_75CCC0[i].stat[48] / mean48;
            if (ratio > 0.0f)
                award[i][21] = (1.0f / ratio) * 0.5f;
        }
    }
    mean48b = statAverage(48, statNumPlayers());
    for (i = 0; i < g_numPlayers; i++) {
        if (mean48b > 0.0f) {
            float ratio = dword_75CCC0[i].stat[48] / mean48b;
            if (ratio > 0.0f)
                award[i][20] = (1.0f / ratio) * statGet(61, i) * 65.0f;
        }
    }
    /* the average is counted as if it were one player more, as in the original */
    way = statAverage(48, statNumPlayers());
    for (i = 0; i < statNumPlayers(); i++)
        way += dword_75CCC0[i].stat[48];
    way /= statNumPlayers();
    for (i = 0; i < statNumPlayers(); i++) {
        float ratio = 0.0f;
        if (way > 0.0f)
            ratio = dword_75CCC0[i].stat[48] / way;
        award[i][22] = ratio * 0.8f;
        award[i][42] = ratio * 0.8f;
    }
    for (i = 0; i < statNumPlayers(); i++)
        award[i][23] = dword_75CCC0[i].stat[51] * 2.7f;
    for (i = 0; i < g_numPlayers; i++)
        award[i][24] = dword_75CCC0[i].stat[53] * 1.2f;
    for (i = 0; i < g_numPlayers; i++)
        if (statGet(55, i) > 0.1f)
            award[i][25] = 1.0f;
    if (g_numPlayers > 1)
        for (i = 0; i < g_numPlayers; i++)
            award[i][27] = (1.0f - dword_75CCC0[i].stat[60]) * 1.2f;
    for (i = 0; i < g_numPlayers; i++) {
        if (award[i][27] >= 1.0f && statAverage(0, statNumPlayers()) < statGet(0, i)) {
            award[i][26] = 1.0f;
            award[i][41] = 1.0f;
        }
    }
    for (i = 0; i < g_numPlayers; i++)
        award[i][28] = dword_75CCC0[i].stat[57] * 15.0f;
    for (i = 0; i < statNumPlayers(); i++) {
        float part = dword_75CCC0[i].stat[44];
        if (absFloat(part) > 0.0f)
            award[i][29] = 1.0f / part - 1.0f + 0.7f;
        else
            award[i][29] = 0.0f;
        award[i][37] = award[i][29];
    }
    for (i = 0; i < statNumPlayers(); i++)
        award[i][30] = (dword_75CCC0[i].stat[44] - 1.0f) * 0.5f + 0.7f;

    if (!(g_gameFlags & 1)) {
        float most = 0.0f;
        best = -1;
        for (i = 0; i < statNumPlayers(); i++) {
            float value = dword_75CCC0[i].stat[42];
            if (value > most) {
                most = value;
                best = i;
            }
        }
        if (best >= 0 && g_chrs[best].rank > 1)
            award[best][31] = 1.0f;
    }
    best = statFindHighest(62, g_numPlayers);
    if (best >= 0 && statGet(62, best) >= 15.0f)
        award[best][32] = 1.0f;
    if (byte_7DE455 == 2) {
        best = statFindHighest(39, statNumPlayers());
        if (best >= 0 && statGet(39, best) >= 2.0f)
            award[best][33] = 1.0f;
    }
    if (byte_7DE455 == 2) {
        int most = -1, fewest;
        best = -1;
        for (i = 0; i < statNumPlayers(); i++) {
            if (dword_75CCC0[i].stat[40] >= most) {
                best = i;
                most = (int)dword_75CCC0[i].stat[40];
            }
        }
        if (most >= 3)
            award[best][34] = 1.0f;
        best = -1;
        fewest = 999999;
        for (i = 0; i < statNumPlayers(); i++) {
            if (dword_75CCC0[i].stat[40] <= fewest) {
                fewest = (int)dword_75CCC0[i].stat[40];
                best = i;
            }
        }
        if (statAverage(0, statNumPlayers()) > statGet(0, best))
            award[best][35] = 1.0f;
    }
    for (i = 0; i < statNumPlayers(); i++)
        if (statGet(63, i) >= 5.0f)
            award[i][36] = 1.0f;

    /* one who went for the same opponent again and again, and that opponent */
    for (i = 0; i < statNumPlayers(); i++) {
        const int limit = 20;   /* as an int: with 20.0f written out the code differs */
        if (statGet(0, i) >= limit && statNumPlayers() > 2) {
            int beaten = 0;
            float each;
            for (j = 0; j < statNumPlayers(); j++)
                beaten += statGetVersus(0, i, j);
            each = (float)(beaten / statNumPlayers());
            if (each > 0.0f) {
                for (j = 0; j < statNumPlayers(); j++) {
                    if (statGetVersus(0, i, j) / each > 3.0f) {
                        award[i][39] = 1.0f;
                        if (statGet(1, j) > 20.0f && i < g_numPlayers)
                            award[j][38] = 1.0f;
                    }
                }
            }
        }
    }
    for (i = 0; i < statNumPlayers(); i++)
        if (award[i][39] != 0.0f)
            award[i][38] = 0.0f;
    best = statFindLowest(70, statNumPlayers());
    if (best >= 0 && sub_356940() + dword_7A2958 > 3)
        award[best][44] = 1.0f;
    best = statFindHighest(71, statNumPlayers());
    if (best >= 0 && sub_356940() + dword_7A2958 > 3 && statGet(71, best) > 25.0f) {
        award[best][45] = 1.0f;
        award[best][46] = 1.0f;
    }
    best = statFindHighest(72, g_numPlayers);
    if (best >= 0 && statGet(72, best) > 4.0f && statGet(72, best) / statGet(0, best) > 0.3f)
        award[best][47] = 1.0f;
    best = statFindHighest(73, statNumPlayers());
    if (best >= 0 && statGet(73, best) > 1.0f)
        award[best][49] = 1.0f;
    best = statFindHighest(74, statNumPlayers());
    if (best >= 0 && statGet(74, best) > 30.0f)
        award[best][48] = 1.0f;

    /* three medals for each player, drawn from what he has earned; none twice */
    for (place = 0; place < 3; place++) {
        for (i = 0; i < g_numPlayers; i++) {
            int tries = 0;
            dword_75CCD0[i][place] = -1;
            if (NOW > 60.0f && !(sub_1CD040() & dword_790954 & dword_790958)) {
                while (dword_75CCD0[i][place] == -1 && tries < 25.5f) {
                    int medal = syncRand() % 59;
                    if (award[i][medal] >= 1.0f) {
                        int taken = 0;
                        for (j = 0; j <= place; j++) {
                            if (j == place) {
                                for (k = 0; k < i; k++)
                                    if (dword_75CCD0[k][j] == medal)
                                        taken = 1;
                            } else {
                                for (k = 0; k < g_numPlayers; k++)
                                    if (dword_75CCD0[k][j] == medal)
                                        taken = 1;
                            }
                        }
                        if (!taken) {
                            switch (place) {
                            case 0:
                                dword_75CCD0[i][place] = medal;
                                break;
                            case 1:
                                if (dword_75CCD0[i][0] != -1)
                                    dword_75CCD0[i][place] = medal;
                                break;
                            case 2:
                                if (dword_75CCD0[i][0] != -1 && dword_75CCD0[i][1] != -1)
                                    dword_75CCD0[i][place] = medal;
                                break;
                            }
                        }
                    }
                    tries++;
                }
            }
            if (sub_356940() + dword_7A2958 == 1) {
                if (syncRand() % 10 == 0 && place == 0)
                    dword_75CCD0[i][place] = 43;
                else
                    dword_75CCD0[i][place] = -1;
            }
            if (dword_75CCD0[i][place] == -1)
                dword_75CD90[i][place] = 0;
            else
                dword_75CD90[i][place] = (int)sub_3D7B0(word_513DE8[dword_75CCD0[i][place]]);
        }
    }
    for (i = 0; i < statNumPlayers(); i++)
        ;                       /* the original counts and does nothing */

    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].controller >= 0) {
            StatTotals *totals = &sub_69900(i)->totals;
            if (totals->unk0C * (1.0f / 3600.0f) >= 50.0f)
                totals->medals[51] = 1;
            if (totals->unk294 * (1.0f / 1609.344f) >= 500.0f)
                totals->medals[52] = 1;
            if (totals->unk20 >= 500000)
                totals->medals[53] = 1;
            if (totals->unk298 * (1.0f / 3600.0f) >= 2.0f)
                totals->medals[54] = 1;
            if (totals->unk38 + totals->unk3C >= 200)
                totals->medals[55] = 1;
            if (totals->unk44 >= 500)
                totals->medals[56] = 1;
            if (totals->unk288 >= 100)
                totals->medals[57] = 1;
            if (totals->seconds * (1.0f / 3600.0f) >= 2.0f)
                totals->medals[58] = 1;
        }
    }
    for (i = 0; i < g_numPlayers; i++) {
        if (dword_75CD90[i][0] == dword_75CD90[i][1] && dword_75CD90[i][0])
            dword_75CD90[i][1] = 0;
        if (dword_75CD90[i][1] == dword_75CD90[i][2] && dword_75CD90[i][1])
            dword_75CD90[i][2] = 0;
        if (dword_75CD90[i][0] == dword_75CD90[i][2] && dword_75CD90[i][0])
            dword_75CD90[i][2] = 0;
    }

    if (onlineIsLive() && !dword_75CE50) {
        for (i = 0; i < statNumPlayers(); i++) {
            if (statGet(41, i) > 180.0f && !g_players[i].controller) {
                sub_35EAF0();
                sub_35EC20(g_players[i].controller, 143, 1);
                sub_35ECC0();
            }
        }
        if (dword_75CCC8 > sub_1CDAE0() && hasLimit() && !dword_75CE50 && dword_75CCC4) {
            volatile float value;
            for (i = 0; i < statNumPlayers(); i++) {
                value = dword_75CCC0[i].stat[48];
                if (!g_players[i].controller) {
                    sub_35EAF0();
                    sub_35EC20(g_players[i].controller, 144, floatBits(value));
                    SEND_FLOAT(145, dword_75CCC0[i].stat[49]);
                    SEND_FLOAT(146, dword_75CCC0[i].stat[50]);
                    SEND_FLOAT(147, dword_75CCC0[i].stat[52]);
                    SEND_FLOAT(141, statGet(41, i));
                    SEND_FLOAT(172, statGet(42, i));
                    SEND_FLOAT(175, statGet(56, i));
                    SEND_FLOAT(176, statGet(58, i));
                    SEND_FLOAT(174, statGet(54, i));
                    SEND_FLOAT(173, statGet(43, i));
                    SEND_COUNT(148, 8);
                    SEND_COUNT(186, 46);
                    SEND_COUNT(149, 9);
                    SEND_COUNT(152, 13);
                    SEND_COUNT(153, 15);
                    SEND_COUNT(151, 16);
                    SEND_COUNT(154, 17);
                    SEND_COUNT(155, 14);
                    SEND_COUNT(156, 23);
                    SEND_COUNT(159, 26);
                    SEND_COUNT(160, 27);
                    SEND_COUNT(161, 28);
                    SEND_COUNT(162, 29);
                    SEND_COUNT(163, 30);
                    SEND_COUNT(164, 32);
                    SEND_COUNT(165, 33);
                    SEND_COUNT(166, 34);
                    SEND_COUNT(167, 35);
                    SEND_FLOAT(169, statGet(37, i));
                    SEND_COUNT(170, 38);
                    SEND_COUNT(171, 39);
                    SEND_COUNT(178, 62);
                    SEND_COUNT(179, 63);
                    SEND_COUNT(180, 64);
                    SEND_FLOAT(181, statGet(65, i));
                    SEND_FLOAT(182, statGet(71, i));
                    SEND_COUNT(183, 72);
                    SEND_FLOAT(184, statGet(75, i));
                    SEND_COUNT(185, 77);
                    SEND_COUNT(190, 81);
                    SEND_COUNT(191, 82);
                    SEND_COUNT(189, 80);
                    SEND_FLOAT(192, statGet(83, i));
                    SEND_FLOAT(193, statGet(84, i));
                    SEND_FLOAT(194, statGet(85, i));
                    SEND_COUNT(199, 90);
                    SEND_COUNT(195, 86);
                    SEND_COUNT(196, 87);
                    SEND_COUNT(197, 88);
                    SEND_COUNT(198, 89);
                    SEND_COUNT(187, 0);
                    SEND_COUNT(188, 1);
                    SEND_COUNT(200, 91);
                    SEND_COUNT(201, 92);
                    SEND_COUNT(202, 93);
                    SEND_COUNT(203, 94);
                    SEND_COUNT(204, 95);
                    SEND_COUNT(205, 96);
                    switch (rankPlace()) {
                    case 0:
                        sub_35EC20(g_players[i].controller, 318, 1);
                        break;
                    case 1:
                        sub_35EC20(g_players[i].controller, 319, 1);
                        break;
                    case 2:
                        sub_35EC20(g_players[i].controller, 320, 1);
                        break;
                    }
                    SEND_COUNT(321, 2);
                    sub_35ECC0();
                    if (sub_35DE70()) {
                        sub_35EAF0();
                        SEND_FLOAT(291, statGet(41, i));
                        sub_35EC20(g_players[i].controller, 293, 1);
                        SEND_COUNT(294, 8);
                        SEND_COUNT(295, 2);
                        SEND_COUNT(296, 9);
                        SEND_COUNT(297, 13);
                        SEND_COUNT(298, 26);
                        SEND_COUNT(299, 27);
                        SEND_COUNT(300, 28);
                        SEND_COUNT(301, 32);
                        SEND_FLOAT(302, statGet(37, i));
                        SEND_COUNT(303, 38);
                        SEND_COUNT(304, 39);
                        SEND_FLOAT(305, statGet(54, i));
                        SEND_FLOAT(306, statGet(56, i));
                        SEND_FLOAT(307, statGet(58, i));
                        SEND_FLOAT(308, statGet(69, i));
                        SEND_FLOAT(309, statGet(75, i));
                        SEND_COUNT(310, 0);
                        SEND_COUNT(311, 1);
                        SEND_COUNT(312, 80);
                        SEND_COUNT(314, 81);
                        switch (rankPlace()) {
                        case 0:
                            sub_35EC20(g_players[i].controller, 315, 1);
                            break;
                        case 1:
                            sub_35EC20(g_players[i].controller, 316, 1);
                            break;
                        case 2:
                            sub_35EC20(g_players[i].controller, 317, 1);
                            break;
                        }
                        sub_35ECC0();
                    }
                }
            }
            sub_35EAF0();
            value = statGet(41, 0);
            for (i = 0; i < 3; i++) {
                int medal = dword_75CCD0[sub_356800(0)][i];
                if (medal >= 0)
                    sub_35EC20(0, medal + 206, 1);
            }
            /* the level: time played there, games there */
            switch (dword_79094C) {
            case 3:
                SEND_LEVEL(267);
                break;
            case 49:
                SEND_LEVEL(268);
                break;
            case 15:
                SEND_LEVEL(259);
                break;
            case 20:
                SEND_LEVEL(258);
                break;
            case 27:
                SEND_LEVEL(264);
                break;
            case 29:
                SEND_LEVEL(257);
                break;
            case 46:
                SEND_LEVEL(260);
                break;
            case 48:
                SEND_LEVEL(263);
                break;
            case 52:
                SEND_LEVEL(266);
                break;
            case 53:
                SEND_LEVEL(265);
                break;
            case 56:
                SEND_LEVEL(262);
                break;
            case 38:
                SEND_LEVEL(264);
                break;
            case 39:
                SEND_LEVEL(261);
                break;
            case 100:
                SEND_LEVEL(272);
                break;
            case 25:
                SEND_LEVEL(271);
                break;
            case 58:
                SEND_LEVEL(270);
                break;
            case 59:
                SEND_LEVEL(269);
                break;
            }
            sub_35ECC0();
        }
        dword_75CE50 = 1;
    } else {
        onlineIsLive();
    }
}
