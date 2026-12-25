#include <stdio.h>
#include "online.h"
#include "system.h"
#include "net.h"
#include "maths.h"
#include "text.h"
#include "game.h"

/* the query that is running */
static unsigned char byte_76BD70;
static int      dword_76BD6C, dword_76BD7C, dword_76BD80, dword_76BD84;
static StatRow *dword_76BD74;

extern OnlineId dword_76BCB0;
static FriendInfo *dword_76BCD0;        /* 102, ourselves first */
static StatRow *dword_76BCA8;           /* 101, the results of each */
static int     *dword_76BCD8;           /* 101, whether they have come */
static StatRow *dword_76BCC8;           /* 20, just received */
static int     *dword_76BCD4;           /* 20, who was asked for */
static int      dword_76BCCC;           /* how many of those */
int   sub_38890(int player, FriendInfo *out, int *error);

int   sub_366F0(void);
int   sub_36700(int *count, StatRow *rows);
void  sub_36870(int count, StatBatch *batch);

/* facts shown in turn on the online menu */
typedef struct StatFact {           /* 0x10 */
    int   isPlayer;                 /* own value rather than the leader's name */
    int   stat;
    int   text;                     /* string id */
    int   unk0C;
} StatFact;

extern StatFact dword_545AD8[34];
extern int      dword_545CF8;           /* current fact */
extern unsigned int dword_545CFC;       /* number of facts */
extern int      dword_76BDA0;           /* 0 idle, 1 waiting, 2 ready */
extern int      dword_76BDA4;           /* attempts */
extern int      dword_76BDA8;
extern StatRow  dword_76BCE0;
extern char     byte_76BBE0[];

static int      dword_76BD88;
static int      dword_76BD8C;           /* friends in the list, with ourselves; -1: failed */
extern int      dword_76BD90, dword_76BD94, dword_76BD98, dword_76BD9C;
extern char     byte_545D00[];          /* which of the two values of a result goes with statistic 93 and up */


void sub_35EA70(void)
{
    byte_76BD70 = 0;
    byte_76BD68 = 0;
    sub_366B0();
}

char *sub_35EA90(int stat)
{
    return sub_3D7B0(dword_541EB0[stat].name);
}

int sub_35EAB0(int stat)
{
    return dword_541EB0[stat].unk07;
}

int sub_35EAC0(int stat)
{
    return dword_541EB0[stat].unk06 == 0;
}

int sub_35EAE0(int stat)
{
    return dword_541EB0[stat].type;
}

void sub_35EAF0(void)
{
    if (onlineIsLive() && !dword_76BD6C) {
        dword_76BD6C = 1;
        byte_76BD68 = byte_76BD68 % 254 + 1;
    }
}

/* set a stat for the next upload, optionally tagged with the session it came from; the value is a float for the types 1 to 3 */
void onlineStatSet(int player, int stat, int value, __int64 *session)
{
    if (!onlineIsLive())
        return;
    if (dword_541EB0[stat].unk05 == 3) {
        if ((dword_541EB0[stat].type == 1 || dword_541EB0[stat].type == 2 || dword_541EB0[stat].type == 3) && !value)
            return;
        if ((dword_541EB0[stat].type == 0 || dword_541EB0[stat].type == 4) && !value)
            return;
    } else if (dword_541EB0[stat].unk05 == 2) {
        if ((dword_541EB0[stat].type == 3 || dword_541EB0[stat].type == 4 || dword_541EB0[stat].type == 0) && !value)
            return;
    }
    dword_541EB0[stat].batch = byte_76BD68;
    if (dword_541EB0[stat].type == 1 || dword_541EB0[stat].type == 2 || dword_541EB0[stat].type == 3)
        dword_541EB0[stat].value.f = *(float *)&value;
    else
        dword_541EB0[stat].value.i = value;
    if (session)
        sprintf(dword_541EB0[stat].text, "%08x%08x:%02d:%d", (unsigned int)((unsigned __int64)*session >> 32), (unsigned int)*session, dword_4E8CEC, dword_74CF60 + 1);
    else
        memset(dword_541EB0[stat].text, 0, 25);
}

/* callers pass whole numbers */
void sub_35EC20(int player, int stat, unsigned int value)
{
    onlineStatSet(player, stat, value, 0);
}

static void clearBatch(StatBatch *batch)
{
    batch->used = 0;
    batch->count = 0;
    batch->ready = 0;
}

static StatBatch *sub_35EC40(void)
{
    int i;

    for (i = 0; i < MAX_BATCHES; i++) {
        if (!dword_76BD78[i].used) {
            StatBatch *batch = &dword_76BD78[i];
            batch->used = 1;
            batch->count = 0;
            batch->ready = 0;
            batch->id = i + 1;
            return batch;
        }
    }
    return 0;
}

static void sub_35EC90(int id)
{
    clearBatch(&dword_76BD78[id - 1]);
}

static void uploadBatch(StatBatch *batch)
{
    sub_36870(batch->count, batch);
    byte_76BD70 = batch->id;
}

/* gather the stats of the current batch number and upload them */
void sub_35ECC0(void)
{
    int i;
    StatBatch *batch;

    if (!onlineIsLive())
        return;
    batch = sub_35EC40();
    for (i = 0; i < MAX_STATS; i++) {
        if (!batch)
            continue;
        if (dword_541EB0[i].batch == (char)byte_76BD68) {
            batch->rows[batch->count].id = *sub_35E240(0);
            batch->rows[batch->count].stat = i;
            batch->rows[batch->count].type = dword_541EB0[i].type;
            batch->rows[batch->count].unk81 = dword_541EB0[i].unk05;
            if (dword_541EB0[i].type == 0)
                batch->rows[batch->count].value.i = dword_541EB0[i].value.i;
            else if (dword_541EB0[i].type == 1)
                batch->rows[batch->count].value.i = dword_541EB0[i].value.i;
            else if (dword_541EB0[i].type == 2)
                batch->rows[batch->count].value.i = dword_541EB0[i].value.i;
            else if (dword_541EB0[i].type == 3)
                batch->rows[batch->count].value.f = (float)(60 / dword_4E8CEC) * dword_541EB0[i].value.f;
            else if (dword_541EB0[i].type == 4)
                batch->rows[batch->count].value.i = dword_541EB0[i].value.i;
            strncpy(batch->rows[batch->count].text, dword_541EB0[i].text, 25);
            batch->count++;
        }
        if (batch->count == 19) {
            batch->ready = 1;
            batch = sub_35EC40();
        }
    }
    if (batch) {
        if (!batch->count) {
            clearBatch(batch);
        } else {
            batch->ready = 1;
            if (!byte_76BD70) {
                int count = batch->count;

                sub_36870(count, batch);
                byte_76BD70 = batch->id;
            }
        }
    }
    dword_76BD6C = 0;
}

int sub_35EEC0(void)
{
    int i, status;

    if (onlineIsLive() && byte_76BD70 > 0) {
        status = sub_366F0();
        if (status == 1) {
            return 1;
        } else if (status == 0) {
            sub_35EC90(byte_76BD70);
            byte_76BD70 = 0;
        } else if (status == 2) {
            sub_35EC90(byte_76BD70);
            byte_76BD70 = 0;
        }
        for (i = 0; i < MAX_STATS; i++)
            if (dword_541EB0[i].batch)
                dword_541EB0[i].batch = 0;
    }
    return 0;
}

/* start a query for one stat; rows are added with the functions below */
int sub_35EF20(int stat)
{
    if (dword_76BD7C)
        return 0;
    if (dword_76BD6C)
        return 0;
    dword_76BD7C = 1;
    dword_76BD6C = 1;
    dword_76BD80 = 0;
    dword_76BD84 = stat;
    *(int *)dword_76BD74 = 0;
    return 1;
}

void sub_35EF70(OnlineId *id)
{
    int i = dword_76BD80;
    StatRow *row = &dword_76BD74[i];

    row->stat = dword_76BD84;
    row->id = *id;
    dword_76BD80 = i + 1;
}

void sub_35EFD0(__int64 *xuid)
{
    int i = dword_76BD80;
    StatRow *row = &dword_76BD74[i];

    row->stat = dword_76BD84;
    row->xuid = *xuid;
    dword_76BD80 = i + 1;
}

/* start a query for one player */
int sub_35F010(OnlineId *id)
{
    if (dword_76BD7C)
        return 0;
    if (dword_76BD6C)
        return 0;
    dword_76BD7C = 1;
    dword_76BD6C = 1;
    dword_76BD80 = 0;
    dword_76BCB0 = *id;
    *(int *)dword_76BD74 = 0;
    return 1;
}

void sub_35F090(int stat)
{
    int i = dword_76BD80;
    StatRow *row = &dword_76BD74[i];

    row->stat = stat;
    row->id = dword_76BCB0;
    dword_76BD80 = i + 1;
}

void sub_35F0F0(void)
{
    if (dword_76BD80 > 0)
        sub_36C00(dword_76BD80, dword_76BD74);
}

/* poll the query; 1 when it has finished, with up to max rows copied out */
int sub_35F110(int *outCount, int max, StatRow *out)
{
    int count, status;

    if (!dword_76BD80)
        return 1;
    status = sub_36700(&count, dword_76BD74);
    if (status == 1)
        return 0;
    if (status == 0) {
        if (count >= max)
            count = max;
        *outCount = count;
        memcpy(out, dword_76BD74, count * sizeof(StatRow));
        dword_76BD6C = 0;
    } else if (status == 2) {
        *outCount = 0;
        dword_76BD6C = 0;
    }
    dword_76BD7C = 0;
    return 1;
}

void sub_35F1A0(void)
{
    int i;
    StatBatch *batches = dword_76BD78;

    byte_76BD70 = 0;
    byte_76BD68 = 0;
    dword_76BD6C = 0;
    for (i = 0; i < MAX_BATCHES; i++) {
        batches[i - 1].used = 0;
        batches[i - 1].count = 0;
        batches[i - 1].ready = 0;
    }
}

void sub_35F1E0(void)
{
    dword_76BCD0 = memDebugAlloc(13872);
    memset(dword_76BCD0, 0, 13872);
    dword_76BCA8 = memDebugAlloc(13736);
    memset(dword_76BCA8, 0, 13736);
    dword_76BCD8 = memDebugAlloc(404);
    memset(dword_76BCD8, 0, 404);
    dword_76BD74 = memDebugAlloc(20 * sizeof(StatRow));
    memset(dword_76BD74, 0, 20 * sizeof(StatRow));
    dword_76BD78 = memDebugAlloc(MAX_BATCHES * sizeof(StatBatch));
    memset(dword_76BD78, 0, MAX_BATCHES * sizeof(StatBatch));
    dword_76BCC8 = memDebugAlloc(20 * sizeof(StatRow));
    memset(dword_76BCC8, 0, 20 * sizeof(StatRow));
    dword_76BCD4 = memDebugAlloc(80);
    memset(dword_76BCD4, 0, 80);
}

/* there is nobody to ask, or the question was refused: this round is over */
static __inline void askNobody(void)
{
    dword_76BCCC = 0;
    dword_76BD88 = 5;
}

/* the list of friends with their results in one statistic, one step a tick: asks for the friends, puts ourselves in front, asks for the
   results of one after the other, and sorts what has come by rank. count: rows written to out, -1 when it failed.
   Nobody left to ask and a refused question are two cases that take the same step, askNobody: with one test for both the code is another one
   (0x35F43E, 0x35F7C1), and with nobody left its first store writes a 0 over a 0. least = best stands in the head of the loop: at the end of its body
   9 bytes differ. */
void sub_35F300(int *count, StatRow *out)
{
    int i, n;

    switch (dword_76BD88) {
    case 1: {
        int rows;

        if (sub_35F110(&rows, 20, dword_76BCC8))
            dword_76BD88 = 2;
        break;
    }
    case 2: {
        int error;

        n = sub_38890(dword_76BD94, dword_76BCD0, &error);
        if (n == -1) {
            dword_76BD8C = 1;
        } else {
            dword_76BD8C = n + 1;
            if (dword_76BD8C > 1)
                memmove(dword_76BCD0 + 1, dword_76BCD0, n * sizeof(FriendInfo));
        }
        dword_76BCD0[0].id = *sub_35E240(0);
        strncpy(dword_76BCD0[0].name, sub_373A0(0), 32);
        dword_76BD88 = 3;
        break;
    }
    case 3:
        n = 0;
        for (i = 0; i < dword_76BD8C; i++)
            if (dword_76BCD8[i])
                n++;
        if (n == dword_76BD8C) {
            dword_76BD88 = 5;
            break;
        }
        dword_76BCCC = 0;
        for (i = 0; i < dword_76BD8C && dword_76BCCC < 1; i++)
            if (!dword_76BCD8[i] && *(__int64 *)&dword_76BCD0[i].id)
                dword_76BCD4[dword_76BCCC++] = i;
        if (dword_76BCCC) {
            if (sub_35EF20(dword_76BD9C)) {
                for (i = 0; i < dword_76BCCC; i++)
                    sub_35EF70(&dword_76BCD0[dword_76BCD4[i]].id);
                sub_35F0F0();
                dword_76BD88 = 4;
            } else {
                askNobody();
            }
        } else {
            askNobody();
        }
        break;
    case 4: {
        int used[101] = { 0 };
        int place = 0;
        int least, best, found;
        int rows;

        if (sub_35F110(&rows, 20, dword_76BCC8)) {
            for (i = 0; i < rows && i < dword_76BCCC; i++) {
                dword_76BCA8[dword_76BCD4[i]] = dword_76BCC8[i];
                strncpy(dword_76BCA8[dword_76BCD4[i]].name, dword_76BCD0[dword_76BCD4[i]].name, 55);
                dword_76BCD8[dword_76BCD4[i]] = 1;
            }
            if (dword_76BCCC != 1)
                dword_76BD88 = 5;
            if (!rows) {
                memset(&dword_76BCA8[dword_76BCD4[0]], 0, sizeof(StatRow));
                strncpy(dword_76BCA8[dword_76BCD4[0]].name, dword_76BCD0[dword_76BCD4[0]].name, 55);
                dword_76BCD8[dword_76BCD4[0]] = 1;
            }
            least = 1;
            for (; place < dword_76BD8C; place++, least = best) {
                found = 0x7FFFFFFF;
                best = 0x7FFFFFFF;
                for (i = 0; i < dword_76BD8C; i++)
                    if (dword_76BCD8[i] && dword_76BCA8[i].unk78 < best && dword_76BCA8[i].unk78 >= least && !used[i]) {
                        best = dword_76BCA8[i].unk78;
                        found = i;
                    }
                if (found == 0x7FFFFFFF)
                    for (i = 0; i < dword_76BD8C; i++)
                        if (dword_76BCD8[i] && dword_76BCA8[i].unk78 < best && dword_76BCA8[i].unk78 == 0 && !used[i]) {
                            best = dword_76BCA8[i].unk78;
                            found = i;
                        }
                if (found == 0x7FFFFFFF)
                    break;
                used[found] = 1;
                strncpy(out[place].name, dword_76BCA8[found].name, 55);
                out[place].unk78 = dword_76BCA8[found].unk78;
                out[place].value = dword_76BCA8[found].value;
            }
            *count = place;
            dword_76BD88 = 3;
        }
        break;
    }
    case 5:
        dword_76BD6C = 0;
        break;
    }
    if (dword_76BD8C == -1)
        *count = -1;
}

void sub_35F830(void)
{
    int fact = syncRand() % dword_545CFC;

    memset(&dword_76BCE0, 0, sizeof(dword_76BCE0));
    dword_76BDA0 = 1;
    if (!dword_545AD8[fact].isPlayer) {
        sub_36F30(0, 1, 1, dword_545AD8[fact].stat);
    } else if (sub_35EF20(dword_545AD8[fact].stat)) {
        sub_35EF70(sub_35E240(0));
        sub_35F0F0();
    }
    dword_545CF8 = fact;
    dword_76BDA4++;
}

char *sub_35F8F0(void)
{
    char time[32];

    if (dword_76BDA0 == 2) {
    dword_76BDA4 = 0;
    if (!dword_545AD8[dword_545CF8].isPlayer) {
        sub_3D7F0(byte_76BBE0, sub_3D7B0(dword_545AD8[dword_545CF8].text), "s", &dword_76BCE0);
    } else if (dword_541EB0[dword_545AD8[dword_545CF8].stat].type == 0) {
        sub_3D7F0(byte_76BBE0, sub_3D7B0(dword_545AD8[dword_545CF8].text), "d", dword_76BCE0.value.i);
    } else if (dword_541EB0[dword_545AD8[dword_545CF8].stat].type == 1) {
        sub_3D7F0(byte_76BBE0, sub_3D7B0(dword_545AD8[dword_545CF8].text), "f", dword_76BCE0.value.f);
    } else if (dword_541EB0[dword_545AD8[dword_545CF8].stat].type == 2) {
        sub_3D7F0(byte_76BBE0, sub_3D7B0(dword_545AD8[dword_545CF8].text), "f", dword_76BCE0.value.f * 100.0f);
    } else if (dword_541EB0[dword_545AD8[dword_545CF8].stat].type == 3) {
        sub_65040(time, (int)((float)dword_4E8CEC * dword_76BCE0.value.f));
        sub_3D7F0(byte_76BBE0, sub_3D7B0(dword_545AD8[dword_545CF8].text), "s", time);
    }
    return byte_76BBE0;
    }
    return 0;
}

static StatBatch *nextReadyBatch(void)
{
    int i;

    for (i = 0; i < MAX_BATCHES; i++)
        if (dword_76BD78[i].ready == 1)
            return &dword_76BD78[i];
    return 0;
}

void sub_35FBA0(void)
{
    int count = 1;

    if (!sub_35EEC0()) {
        StatBatch *batch = nextReadyBatch();
        if (batch) {
            uploadBatch(batch);
        }
    }
    if (dword_76BDA0 == 1) {
        if (!dword_545AD8[dword_545CF8].isPlayer) {
            if (sub_36820(0, &dword_76BCE0, 0, &count))
                return;
            if (strlen((char *)&dword_76BCE0))
                dword_76BDA0 = 2;
            else if (dword_76BDA4 < 5)
                sub_35F830();
        } else if (sub_35F110(&count, 1, &dword_76BCE0)) {
            if (count == 1 && dword_76BCE0.value.f != 0.0f)
                dword_76BDA0 = 2;
            else if (dword_76BDA4 < 5)
                sub_35F830();
            else
                dword_76BDA0 = 0;
        }
    }
}

int sub_35FD00(void)
{
    int result = sub_35EEC0();

    if (nextReadyBatch())
        result = 1;
    return result;
}

/* the mode of the next request for a list of results */
void sub_35F2A0(int a, int player)
{
    memset(dword_76BCA8, 0, 13736);
    memset(dword_76BCD8, 0, 404);
    dword_76BD90 = 0;
    dword_76BD8C = 0;
    dword_76BD98 = 0;
    dword_76BD94 = a;
    dword_76BD9C = player;
    sub_3A680(a);
    dword_76BD88 = (dword_76BD88 == 5) + 1;
}

/* put the best results and times of the first profile that changed among the values to upload; 1 when there were any
   NONMATCHING: one store is two instructions earlier */
int sub_35FA30(void)
{
    int changed = 0;
    char *which;                    /* by statistic, from 93 on */
    int i, j, stat;

    dword_76BDA8 = 1;
    sub_35EAF0();
    which = byte_545D00 - 93;
    for (i = 21; i < 48; i++) {
        Score *score = sub_69930(0, i);

        if (score->flags & 1) {
            int stat2 = i + 72;
            int value;


            if (!which[stat2])
                value = score->unk04;
            else
                value = score->unk08;
            if (value > 0) {
                StatValue v;

                if (dword_541EB0[stat2].type == 4)
                    value /= 800;
                v.i = value;
                onlineStatSet(0, stat2, v.i, 0);
            }
            changed = 1;
            score->flags &= ~1;
        }
    }
    for (i = 0, stat = 1; stat < 40; i++, stat += 3) {
        TimeCheck *times = sub_69980(0, i);

        for (j = 0; j < 3; j++)
            if (times->changed & (1 << j)) {
                StatValue v;

                v.f = sub_17440(j, times);
                onlineStatSet(0, stat + j, v.i, 0);
                changed = 1;
                times->changed &= ~(1 << j);
            }
    }
    sub_35ECC0();
    return changed;
}
