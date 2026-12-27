/* games made known in the local net by packets to everybody, in C (the original's name of the file is not known) */
#include "fesl/platform.h"
#include "fesl/advert.h"

#define ADVERT_PORT 9999

typedef struct AdvertPacket {           /* 0x180 bytes */
    char  magic[3];                     /* 0x000 'gEA' */
    unsigned char period;               /* 0x003 seconds to the next one */
    unsigned char number[4];            /* 0x004 tells two of the same name apart */
    char  kind[32];                     /* 0x008 '?' alone = everybody is to answer */
    char  name[32];                     /* 0x028 */
    char  note[192];                    /* 0x048 */
    char  address[120];                 /* 0x108 'TCP:~1:1024', a tab between two; empty = gone */
} AdvertPacket;
ASSERT_SIZE(AdvertPacket, 0x180);

typedef struct Advert {
    AdvertPacket packet;
    unsigned int time;                  /* 0x180 ours: when it is sent next; of others: when it is forgotten. 0 = at once */
    char  from[16];                     /* 0x184 the sender's address as a text */
    unsigned int fromAddress;           /* 0x194 */
    unsigned int ownAddress;            /* 0x198 */
    int   own;                          /* 0x19C sent by this console */
    struct Advert *next;                /* 0x1A0 */
} Advert;
ASSERT_SIZE(Advert, 0x1A4);

typedef struct FeslAdverts {
    FeslLock lock;                      /* 0x00 */
    Advert *ours;                       /* 0x28 */
    Advert *list;                       /* 0x2C those of the net */
    Advert *end;                        /* 0x30 */
    int   ask;                          /* 0x34 */
    int   unk38;
    FeslNetSocket *socket;                 /* 0x3C */
    struct sockaddr_in everybody;       /* 0x40 */
    int   changes;                      /* 0x50 */
} FeslAdverts;
ASSERT_SIZE(FeslAdverts, 0x54);

static int g_advertUsers;                       /* 0x7724EC */
static FeslAdverts *g_adverts;                  /* 0x7724F0 one for all */

/* 0 = the same but for capitals */
static int sub_3C76C0(const char *a, const char *b)
{
    char one, other;
    int difference;

    do {
        one = *a++;
        if (one >= 'A' && one <= 'Z')
            one ^= 0x20;
        other = *b++;
        if (other >= 'A' && other <= 'Z')
            other ^= 0x20;
        difference = one - other;
    } while (one != 0 && difference == 0);
    return difference;
}

static void sub_3C7700(FeslAdverts *adverts)
{
    AdvertPacket packet;

    memset(&packet, 0, sizeof(packet));
    packet.magic[0] = 'g';
    packet.magic[1] = 'E';
    packet.magic[2] = 'A';
    packet.kind[0] = '?';
    sub_3BC920(adverts->socket, (char *)&packet, sizeof(packet), 0, (struct sockaddr *)&adverts->everybody, sizeof(adverts->everybody));
}

/* the socket's call: takes what has come, forgets the old, sends ours */
static int sub_3C7760(FeslNetSocket *s, int flags, void *arg)
{
    FeslAdverts *adverts = arg;
    AdvertPacket packet;
    struct sockaddr from, local;
    int size, own;
    unsigned int now;
    Advert *item, *empty, **link;

    if (!sub_3C0D20(&adverts->lock))
        return 0;
    while (adverts->socket) {
        if (adverts->ask > 0) {
            adverts->ask = 0;
            sub_3C7700(adverts);
        }
        packet.kind[0] = 0;
        size = sizeof(from);
        if (sub_3BCA00(adverts->socket, (char *)&packet, sizeof(packet), 0, &from, &size) <= 0 || packet.kind[0] == 0)
            break;
        sub_3BCF50(&local, sizeof(local), &from, sizeof(from));
        own = 0;
        if (local.sa_family == from.sa_family && from.sa_family == AF_INET)
            own = memcmp(from.sa_data, local.sa_data, 6) == 0;
        if (packet.magic[0] != 'g' || packet.magic[1] != 'E' || packet.magic[2] != 'A')
            continue;
        if (packet.kind[0] == '?' && packet.kind[1] == 0) {
            now = sub_3C0CC0() + 1000;
            for (item = adverts->ours; item; item = item->next) {
                if (item->time > now)
                    item->time = now;
            }
        } else if (packet.name[0] != 0) {
            empty = 0;
            for (item = adverts->list; item != adverts->end; item++) {
                if (empty == 0 && item->packet.name[0] == 0)
                    empty = item;
                if (sub_3C76C0(packet.kind, item->packet.kind) == 0 && sub_3C76C0(packet.name, item->packet.name) == 0
                    && sub_3C76C0(packet.note, item->packet.note) == 0 && memcmp(packet.number, item->packet.number, sizeof(packet.number)) == 0)
                    break;
            }
            if (item == adverts->end && empty) {
                item = empty;
                memset(item, 0, sizeof(*item));
                memcpy(item->packet.number, packet.number, sizeof(packet.number));
                strcpy(item->packet.kind, packet.kind);
                strcpy(item->packet.name, packet.name);
                strcpy(item->packet.note, packet.note);
                adverts->changes++;
            }
            if (item != adverts->end) {
                strcpy(item->packet.address, packet.address);
                item->time = sub_3C0CC0() + packet.period * 2000 + 1000;
                item->own = own;
                item->fromAddress = NET_GET(SOCKADDR_BYTES(&from, 4));
                item->ownAddress = NET_GET(SOCKADDR_BYTES(&local, 4));
                sub_3BD170(&from, item->from, sizeof(item->from));
                adverts->changes++;
            }
        }
    }
    now = sub_3C0CC0();
    for (item = adverts->list; item != adverts->end; item++) {
        if (item->packet.name[0] && (item->packet.address[0] == 0 || item->time == 0 || now > item->time)) {
            item->packet.name[0] = 0;
            item->packet.kind[0] = 0;
            adverts->changes++;
        }
    }
    for (link = &adverts->ours; *link; ) {
        item = *link;
        if (item->time == 0) {
            *link = item->next;
            item->packet.address[0] = 0;
            sub_3BC920(adverts->socket, (char *)&item->packet, sizeof(item->packet), 0, (struct sockaddr *)&adverts->everybody, sizeof(adverts->everybody));
            sub_3ABC50(item);
        } else {
            link = &item->next;
        }
    }
    now = sub_3C0CC0();
    for (item = adverts->ours; item; item = item->next) {
        if (now > item->time) {
            sub_3BC920(adverts->socket, (char *)&item->packet, sizeof(item->packet), 0, (struct sockaddr *)&adverts->everybody, sizeof(adverts->everybody));
            item->time = now + item->packet.period * 1000;
        }
    }
    sub_3C0E00(&adverts->lock);
    return 0;
}

/* -1 to -4 = the kind, name, note or address cannot be used */
int sub_3C7B90(FeslAdverts *adverts, const char *kind, const char *name, const char *note, const char *address, int period)
{
    Advert *item;

    if (period == 0)
        period = 30;
    else if (period < 2)
        period = 2;
    else if (period > 250)
        period = 250;
    if (kind == 0 || *kind == 0 || strlen(kind) > sizeof(item->packet.kind) - 1)
        return -1;
    if (name == 0 || *name == 0 || strlen(name) > sizeof(item->packet.name) - 1)
        return -2;
    if (note == 0 || strlen(note) > sizeof(item->packet.note) - 1)
        return -3;
    if (address == 0 || strlen(address) > sizeof(item->packet.address) - 1)
        return -4;
    for (item = adverts->ours; item; item = item->next) {
        if (sub_3C76C0(kind, item->packet.kind) == 0 && sub_3C76C0(name, item->packet.name) == 0) {
            if (sub_3C76C0(address, item->packet.address) != 0) {
                strcpy(item->packet.address, address);
                item->time = sub_3C0CC0() - 1;
            }
            if (sub_3C76C0(note, item->packet.note) != 0) {
                strcpy(item->packet.note, note);
                item->time = sub_3C0CC0() - 1;
            }
            return 0;
        }
    }
    item = sub_3ABC20(sizeof(*item));
    item->packet.period = (unsigned char)period;
    item->packet.magic[0] = 'g';
    item->packet.magic[1] = 'E';
    item->packet.magic[2] = 'A';
    /* the original takes the time before it is set: the number is what the memory held */
    item->packet.number[0] = (unsigned char)(item->time >> 24);
    item->packet.number[1] = (unsigned char)(item->time >> 16);
    item->packet.number[2] = (unsigned char)(item->time >> 8);
    item->packet.number[3] = (unsigned char)item->time;
    strcpy(item->packet.kind, kind);
    strcpy(item->packet.name, name);
    strcpy(item->packet.address, address);
    strcpy(item->packet.note, note);
    sub_3BC920(adverts->socket, (char *)&item->packet, sizeof(item->packet), 0, (struct sockaddr *)&adverts->everybody, sizeof(adverts->everybody));
    item->time = sub_3C0CC0() + 250;
    sub_3C0D70(&adverts->lock);
    item->next = adverts->ours;
    adverts->ours = item;
    sub_3C0E00(&adverts->lock);
    return 0;
}

int sub_3C7E10(FeslAdverts *adverts, const char *kind, const char *name)
{
    Advert *item;

    sub_3C0D70(&adverts->lock);
    for (item = adverts->ours; item; item = item->next) {
        if ((kind == 0 || sub_3C76C0(kind, item->packet.kind) == 0) && (name == 0 || sub_3C76C0(name, item->packet.name) == 0)) {
            item->time = 0;
            break;
        }
    }
    sub_3C0E00(&adverts->lock);
    return item ? 0 : -1;
}

/* a line for each address: name, note and address with the sender's in place of '~1', a tab between them. ways: 'TCP', 'UDP' as they are wanted, empty = all.
   What does not fit is left out, with '...' at the end. How many there are */
int sub_3C7E80(FeslAdverts *adverts, const char *kind, const char *ways, char *out, int size, int all)
{
    int count = 0;
    Advert *item;
    char address[256], line[512];
    const char *from;
    char *to;

    if (size < 5)
        return -1;
    *out = 0;
    for (item = adverts->list; item != adverts->end; item++) {
        if (item->packet.name[0] == 0)
            continue;
        if (sub_3C76C0(kind, item->packet.kind) != 0)
            continue;
        if (!all && item->own)
            continue;
        for (from = item->packet.address; *from; ) {
            char *next;

            for (to = address; *from && *from != '\t'; )
                *to++ = *from++;
            *to = 0;
            if (*from == '\t')
                from++;
            if (strlen(address) < 5 || address[3] != ':')
                continue;
            address[3] = 0;
            if (*ways && strstr(ways, address) == 0)
                continue;
            address[3] = ':';
            strcpy(line, item->packet.name);
            for (to = line; *to; to++)
                ;
            *to++ = '\t';
            strcpy(to, item->packet.note);
            for (; *to; to++)
                ;
            *to++ = '\t';
            for (next = address; *next; next++) {
                if (next[0] == '~' && next[1] == '1') {
                    if (item->from[0] == 0)
                        break;
                    strcpy(to, item->from);
                    for (; *to; to++)
                        ;
                    next++;
                } else if (next[0] == '~' && next[1] == '2') {
                    break;
                } else {
                    *to++ = *next;
                }
            }
            if (*next)
                continue;
            *to++ = '\n';
            *to = 0;
            if (strlen(line) + 5 > (unsigned int)size) {
                *out++ = '.';
                *out++ = '.';
                *out++ = '.';
                *out++ = '\n';
                *out = 0;
                return count;
            }
            strcpy(out, line);
            out += strlen(line);
            size -= strlen(line);
            count++;
        }
    }
    return count;
}

FeslAdverts *sub_3C8170(int count)
{
    FeslAdverts *adverts;
    FeslNetSocket *s;
    struct sockaddr_in address, everybody;

    if (g_adverts) {
        g_advertUsers++;
        return g_adverts;
    }
    adverts = sub_3ABC20(sizeof(*adverts));
    if (adverts == 0)
        return 0;
    memset(adverts, 0, sizeof(*adverts));
    if (count < 4)
        count = 4;
    adverts->list = sub_3ABC20(count * sizeof(*adverts->list));
    if (adverts->list == 0) {
        sub_3ABC50(adverts);
        return 0;
    }
    adverts->end = adverts->list + count;
    memset(adverts->list, 0, (char *)adverts->end - (char *)adverts->list);
    adverts->changes = 1;
    s = sub_3BC580(AF_INET, SOCK_DGRAM, 0);
    if (s == 0) {
        sub_3ABC50(adverts);                    /* the original forgets the list */
        return 0;
    }
    g_adverts = adverts;
    g_advertUsers = 1;
    sub_3C0CD0(&adverts->lock);
    sub_3C0D70(&adverts->lock);
    SOCKADDR_CLEAR(&address);
    SOCKADDR_BYTES(&address, 2)[0] = (unsigned char)(ADVERT_PORT >> 8);
    SOCKADDR_BYTES(&address, 2)[1] = (unsigned char)ADVERT_PORT;
    sub_3BC6D0(s, (struct sockaddr *)&address, sizeof(address));
    SOCKADDR_CLEAR(&everybody);
    SOCKADDR_BYTES(&everybody, 2)[0] = (unsigned char)(ADVERT_PORT >> 8);
    SOCKADDR_BYTES(&everybody, 2)[1] = (unsigned char)ADVERT_PORT;
    NET_SET(SOCKADDR_BYTES(&everybody, 4), INADDR_BROADCAST);
    adverts->everybody = everybody;
    adverts->ask = 1;
    adverts->socket = s;
    sub_3BCD20(s, 2, 100, adverts, sub_3C7760);
    sub_3C0E00(&adverts->lock);
    sub_3C7700(adverts);
    return adverts;
}

void sub_3C82E0(FeslAdverts *adverts)
{
    FeslNetSocket *s;

    if (adverts == 0)
        return;
    if (g_advertUsers > 1) {
        g_advertUsers--;
        return;
    }
    g_adverts = 0;
    g_advertUsers = 0;
    while (adverts->ours) {
        sub_3C7E10(adverts, adverts->ours->packet.kind, adverts->ours->packet.name);
        sub_3C7760(adverts->socket, 0, adverts);
    }
    sub_3C0D70(&adverts->lock);
    s = adverts->socket;
    adverts->socket = 0;
    sub_3BC630(s);
    sub_3C0E00(&adverts->lock);
    sub_3C0D00(&adverts->lock);
    sub_3ABC50(adverts->list);
    sub_3ABC50(adverts);
}
