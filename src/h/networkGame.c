/* networkGame.c: messages about the running match. Most handlers take a pointer to the packet body.
   The original file is d:/build/game/net/networkGame.c (sub_35AD90 names it). */
#include <math.h>
#include <string.h>
#include "netGame.h"
#include "physics.h"
#include "actors.h"
#include "effects.h"
#include "maths.h"
#include "net.h"
#include "text.h"
#include "pool.h"
#include "game.h"
#include "system.h"
#include "weapons.h"
#include "level.h"
#include "shots.h"
#include "scenes.h"
#include "propcalls.h"
#include "uicalls.h"
#include "hits.h"
#include "chrcalls.h"
#include "worldcalls.h"
#include "netcalls.h"
#include "menucalls.h"
#include "gamecalls.h"
#include "contact.h"

void sub_2EC650(void);
void gameSetMode(int mode);
void sub_2FF10(int client), sub_35E300(int client), sub_352B80(int client), sub_35E5F0(int isPublic);
void sub_3561D0(NetPlayer *player);
typedef int (*DropClient)(int address);     /* entry 0x18 of a NetDriver */
extern int dword_7A20C4;


static int dword_541EA0 = -1;
static int dword_541EA4 = -1;
extern int dword_76B164, dword_76B184;
static unsigned char byte_76B15C;
extern int    dword_76B178;

/* set while a received message is applied, so that it is not sent out again. They have to be static to match,
   yet sub_356620 also clears them: it probably belongs to this file */
static int dword_76B160, dword_76B168, dword_76B16C, dword_76B170, dword_76B174, dword_76B17C, dword_76B180, dword_76B188, dword_76B18C;
extern int dword_76B19C;
static int dword_76B190, dword_76B194, dword_76B198, dword_76B1A0, dword_76B1B4, dword_76B1B8, dword_76B1BC;

typedef struct NetPlayerInfo { short name[17]; short unk22; } NetPlayerInfo;
typedef struct Name16 { short text[17]; } Name16;

void sub_1CE850(void);
void  sub_357160(unsigned char **, NetPlayer *);
void  sub_357320(unsigned char **p);
int   sub_359910(NetClient *);
void  sub_35A020(unsigned int flags);
int   sub_431C0(int);
void  sub_BFDF0(void *, int);
void  sub_BFF70(Prop *, Prop *);
Prop *sub_DC680(Chr *, int, int);
void  sub_11D8F0(ChrFx *);
void  sub_1255E0(ChrFx *, Prop *);
int   sub_177CE0(void *data);
void  sub_176960(Prop *);
void  sub_242F60(Unit *, Prop *);
Prop *sub_247A10(int);
int   sub_247A70(Prop *, int *);
void  sub_2B23D0(Prop *, int);
void  sub_2B6630(int, int);
void  sub_1CC130(void);
void  sub_1BF9E0(Chr *, int weapon);
void  sub_1B57C0(Gun *, HeldGun *, int);

static float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

static __inline void writeFullFloat(unsigned char **p, float value)
{
    *(float *)*p = value;
    *p += 4;
}

static float readFullFloat(unsigned char **p)
{
    float value;

    *(int *)&value = *(int *)*p;
    *p += 4;
    return value;
}

static Prop *entityFromId(unsigned int *id)
{
    if (*id) {
        Prop *entity = &g_props[*id >> 22];
        if (entity->id == *id)
            return entity;
        *id = 0;
    }
    return 0;
}

void sub_356D90(void)
{
    off_541E30.unk6C = 1;
    dword_76B170 = 0;
    dword_76B174 = 0;
    dword_76B180 = 0;
    dword_76B188 = 0;
    dword_76B17C = 0;
    dword_76B168 = 0;
    dword_76B16C = 0;
    dword_76B184 = 0;
    dword_76B164 = 0;
    dword_76B18C = 0;
    dword_76B160 = 0;
}

int sub_356DE0(void)
{
    if (dword_76B1A4 == 15 || dword_76B1A4 == 16)
        return 1;
    if (dword_7DE30C == 2 || dword_7DE30C == 8 || dword_7DE30C == 6 || dword_7DE30C == 7 || dword_7DE30C == 11)
        return 1;
    return 0;
}

/* the tick of a player in a network game: those of other machines go on towards the place that was received last */
void sub_356E20(void)
{
    NetPlayer *player = &unk_777240[dword_7B0C7C->num];

    if (netIsActive() && (player->client || !player->unk120)) {
        if (!sub_3568C0(dword_7B0C7C->num) && !player->unk120) {
            player->unk120 = 1;
            if (dword_7B0C7C->controller >= 0)
                sub_CCAB0();
            if (unk_777240[dword_7B0C7C->num].flags & 2)
                sub_D0CE0(dword_7B0C7C, "d:/build/game/net/networkGame.c", 351);
        } else if (dword_7B0C7C->controller < 0 && dword_7DE318 >= player->unk108 + dword_4E8CEC) {
            if (player->client->index == dword_774040.client && dword_7DE318 > dword_4E8CEC * 60 + player->unk108
                && dword_7DE30C == 7 && dword_76B190) {
                if (player->unk108 < 0)
                    player->unk108 = dword_7DE318;
                else if (!dword_76B178) {
                    sub_2EC850(6173);
                    dword_76B178 = 1;
                }
            }
            dword_7B0C7C->prop->pos.x = dword_7B0C7C->unk0A8;
            dword_7B0C7C->prop->pos.y = dword_7B0C7C->unk0AC;
            dword_7B0C7C->prop->pos.z = dword_7B0C7C->unk0B0;
        } else {
            Vec3 old, way;
            float length, step;

            player->unk120 = 1;
            if (dword_7B0C7C->controller < 0) {
                old.x = dword_7B0C7C->prop->pos.x;
                old.y = dword_7B0C7C->prop->pos.y;
                old.z = dword_7B0C7C->prop->pos.z;
            }
            sub_1CE850();
            if (dword_7B0C7C->controller < 0) {
                way.x = dword_7B0C7C->unk0A8 - old.x;
                way.y = dword_7B0C7C->unk0AC - old.y;
                way.z = dword_7B0C7C->unk0B0 - old.z;
                length = (float)sqrt((way.z * way.z) + (way.y * way.y) + (way.x * way.x));
                step = dword_4E794C * 0.2f;
                if (length > step && length < 20.0f) {
                    step /= length;
                    dword_7B0C7C->prop->pos.x = step * way.x + old.x;
                    dword_7B0C7C->prop->pos.y = step * way.y + old.y;
                    dword_7B0C7C->prop->pos.z = step * way.z + old.z;
                }
            }
        }
    } else if (!netIsActive() || (dword_7B0C7C->num == 0 && dword_79094C == 101))
        sub_1CE850();
}

/* host: has every client finished the match? Also puts our own client into state 7 */
int sub_3570D0(void)
{
    int i;
    int clients = 0;
    int done = 0;

    if (dword_774028->state != 7)
        dword_774180[dword_774028->index].state = 7;
    for (i = 0; i < MAX_CLIENTS; i++) {
        if (dword_774180[i].flags & 1) {
            clients++;
            if (dword_774180[i].state == 7)
                done++;
        }
    }
    return done == clients;
}

void sub_3574C0(NetClient *client)
{
    dword_774180[client->index].state = 7;
}

void sub_3574E0(NetClient *client)
{
    unsigned char packet[256];

    packet[4] = client->index;
    netSendToAll(dword_774028, 10, packet, 5, 1);
}

void sub_357510(unsigned char *p)
{
    NetClient *client = &dword_774180[*p];

    client->flags |= 4;
    dword_774180[client->index].state = 5;
}

static int weaponAmmo(int weapon)
{
    return weapon == -1 ? 0 : off_4F9BAC[weapon].ammo;
}

static int weaponAmmo2(int weapon)
{
    return weapon == -1 ? 0 : off_4F9BAC[weapon].ammo2;
}

static void writeByte(unsigned char **p, int value)
{
    *(*p)++ = value;
}

static void writeShort(unsigned char **p, int value)
{
    *(short *)*p = value;
    *p += 2;
}

static void writeInt(unsigned char **p, int value)
{
    *(int *)*p = value;
    *p += 4;
}

#define CHR_AMMO(chr) (&S16(chr, 0x61E))        /* rounds carried, by ammo type */

/* what a player holds: 25 bytes */
void sub_357160(unsigned char **p, NetPlayer *player)
{
    Chr *chr;
    int ammo, ammo2;

    writeByte(p, player->index);
    chr = &g_chrs[player->index];
    writeByte(p, chr->unk094);
    ammo = weaponAmmo(chr->gun[1].weapon);
    ammo2 = weaponAmmo2(chr->gun[1].weapon);
    writeByte(p, ammo);
    writeShort(p, CHR_AMMO(chr)[ammo]);
    writeShort(p, chr->gun[1].ammo[ammo]);
    writeByte(p, ammo2);
    writeShort(p, CHR_AMMO(chr)[ammo2]);
    writeShort(p, chr->gun[1].ammo[ammo2]);
    writeByte(p, g_players[player->index].gun[1].mode);
    ammo = weaponAmmo(chr->gun[0].weapon);
    ammo2 = weaponAmmo2(chr->gun[0].weapon);
    writeByte(p, ammo);
    writeShort(p, CHR_AMMO(chr)[ammo]);
    writeShort(p, chr->gun[0].ammo[ammo]);
    writeByte(p, ammo2);
    writeShort(p, CHR_AMMO(chr)[ammo2]);
    writeShort(p, chr->gun[0].ammo[ammo2]);
    writeByte(p, g_players[player->index].gun[0].mode);
}

/* read what sub_357160 wrote; ignored for a player of this machine */
void sub_357320(unsigned char **p)
{
    int slot = readByte(p);
    Chr *chr = &g_chrs[slot];
    int weapon, ammo;

    if (chr->prop->player->controller >= 0) {
        *p += 23;
        return;
    }
    weapon = readByte(p);
    U8(chr, 0x54C + chr->unk094) = 1;
    sub_1BF9E0(chr, weapon);
    ammo = readByte(p);
    CHR_AMMO(chr)[ammo] = readShort(p);
    chr->gun[1].ammo[ammo] = readShort(p);
    ammo = readByte(p);
    CHR_AMMO(chr)[ammo] = readShort(p);
    chr->gun[1].ammo[ammo] = readShort(p);
    g_players[slot].gun[1].mode = readByte(p);
    chr->gun[1].mode = g_players[slot].gun[1].mode;
    ammo = readByte(p);
    CHR_AMMO(chr)[ammo] = readShort(p);
    chr->gun[0].ammo[ammo] = readShort(p);
    ammo = readByte(p);
    CHR_AMMO(chr)[ammo] = readShort(p);
    chr->gun[0].ammo[ammo] = readShort(p);
    g_players[slot].gun[0].mode = readByte(p);
    chr->gun[0].mode = g_players[slot].gun[0].mode;
    if (weapon == 32)
        sub_1B57C0(&g_players[slot].gun[1], &chr->gun[1], 0);
    else if (weapon == 33)
        sub_1B57C0(&g_players[slot].gun[1], &chr->gun[1], 1);
}

/* the stage is loaded: put the local players in place and tell the others */
void sub_357540(void)
{
    unsigned char packet[256];
    Damage damage;
    int i;

    if (sub_64CE0() && netIsActive()) {
        dword_76B1A4 = 15;
        dword_76B1A8 = 0;
        for (i = 0; i < g_numPlayers; i++) {
            Player *player = &g_players[i];
            int old = player->unk1504;
            Chr *chr = player->prop->chr;
            int team = chr->team;

            chr->team = i % 2 + 1;
            player->unk1504 = sub_6C1E0(chr, 0);
            chr->team = team;
            dword_76B180 = 1;
            sub_D50E0(player, 1);
            dword_76B180 = 0;
            sub_B91F0(&damage);
            damage.target = player->prop;
            sub_D5480(&damage);
            player->prop->flags &= ~1;
            player->unk1504 = old;
        }
        packet[4] = dword_774028->index;
        netSendToAll(dword_774028, 10, packet, 5, 1);
        dword_774180[dword_774028->index].state = 5;
        dword_774028->flags |= 4;
    }
}

int sub_357690(void)
{
    if (netIsActive() && netIsHost())
        return sub_3570D0();
    return dword_76B194;
}

void sub_3576B0(void)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;
    int i, count, time;

    if (netIsActive() && netIsHost()) {
        count = 0;
        for (i = 0; i < 16; i++)
            if (dword_7A3580[i])
                count++;
        *p++ = count;
        *p++ = dword_7DE30C;
        *(int *)p = dword_7DE318 * 60 / dword_4E8CEC;
        p += 4;
        *(int *)p = dword_7DE460 * 60 / dword_4E8CEC;
        p += 4;
        if (dword_7DE30C == 8)
            *p++ = dword_6F11A4;
        for (i = 0; i < 16; i++) {
            Chr *actor = dword_7A3580[i];
            if (actor) {
                *p++ = actor->index;
                *p++ = actor->rank;
                if (byte_7DE455 == 1 || byte_7DE456 == 12) {
                    if (actor->time == -1000)
                        time = actor->time;
                    else
                        time = actor->time * 60 / dword_4E8CEC;
                } else if (actor->lives <= 0 && dword_7DE474) {
                    time = actor->time * 60 / dword_4E8CEC;
                    if (g_players[actor->index].state != 16)
                        {
                        dword_76B174 = 1;
                        sub_BD090(actor->prop);
                        dword_76B174 = 0;
                    }
                } else {
                    time = actor->time;
                }
                *(int *)p = time;
                p += 4;
                *(int *)p = actor->lives;
                p += 4;
            }
        }
        count = 0;
        if (g_gameFlags & 1)
            count = byte_7DE456 == 4 ? 4 : 2;
        *p++ = count;
        for (i = 0; i < count; i++) {
            *(int *)p = sub_64160(i + 1);
            p += 4;
        }
        sub_353990(dword_774028, 37, packet, p - packet, 0, 1);
    }
}

void sub_3578A0(NetClient *client, unsigned char *p)
{
    unsigned char packet[256];
    unsigned char count, teams;
    int i, winner, over, time;

    winner = 0;
    count = readByte(&p);
    over = readByte(&p) == 8;
    time = readInt(&p);
    dword_7DE460 = readInt(&p) * dword_4E8CEC / 60;
    if (dword_7DE30C < 9) {
        if (over)
            winner = readByte(&p);
        dword_7DE318 = time * dword_4E8CEC / 60;
        if (!dword_76B190)
            for (i = 0; i < 16; i++)
                unk_777240[i].unk108 = dword_7DE318;
        dword_76B190 = 1;
        if (!dword_76B194)
            dword_76B194 = over;
        for (i = 0; i < count; i++) {
            int slot = readByte(&p);
            int rank = readByte(&p);
            Chr *actor = &g_chrs[slot];
            int value = readInt(&p);
            int lives = readInt(&p);

            if (byte_7DE455 == 1 || byte_7DE456 == 12) {
                if (value != -1000)
                    value = value * dword_4E8CEC / 60;
            } else if (lives <= 0 && dword_7DE474) {
                value = value * dword_4E8CEC / 60;
                if (g_players[actor->index].state != 16)
                    {
                        dword_76B174 = 1;
                        sub_BD090(actor->prop);
                        dword_76B174 = 0;
                    }
            }
            actor->rank = rank;
            actor->time = value;
            actor->lives = lives;
            if (byte_7DE455 == 1)
                actor->unkA64 = value;
        }
        teams = readByte(&p);
        for (i = 0; i < teams; i++)
            sub_64180(i + 1, readInt(&p));
        sub_64810(1);
        if (dword_7DE30C != 8 && over)
            sub_67450(winner);
        if (dword_7DE30C == 8 && dword_76B194)
            netSendToAll(dword_774028, 50, packet, 4, 1);
    }
}

void sub_357B00(void)
{
    struct { NetPlayerInfo info[16]; char slots[16]; } message;
    int i;

    for (i = 0; i < 16; i++) {
        char *s = (char *)sub_63EA0(i);
        *(Name16 *)message.info[i].name = *(Name16 *)(s + 2);
        message.info[i].unk22 = *(short *)(s + 0x4E);
        message.slots[i] = dword_7DE4C0[i];
    }
    netSendMessage(0, 69, &message, sizeof(message), 1);
}

void sub_357B70(void)
{
    dword_76B19C = 1;
}

void sub_357B80(NetClient *client)
{
    unsigned char packet[256];

    if (client)
        netSendPacket(client, 62, packet, 4, 1, 0);
    else
        netSendToAll(dword_774028, 62, packet, 4, 1);
}

int sub_357BD0(void)
{
    int i, ready;

    if (sub_64CE0() && netIsActive()) {
        if (dword_7497A8 % 120 == 1)
            sub_3574E0(dword_774028);
        if (netIsHost()) {
            ready = 1;
            for (i = 0; i < MAX_CLIENTS; i++)
                if (!(dword_774180[i].flags & 4) && (dword_774180[i].flags & 1))
                    ready = 0;
            if (ready || (dword_7DE30C == 4 && dword_7DE300 > 5.0f) || dword_7DE30C == 7) {
                if (!dword_76B19C) {
                    unsigned char packet[256];
                    netSendToAll(dword_774028, 62, packet, 4, 1);
                    dword_76B19C = 1;
                }
                return 1;
            }
            return 0;
        }
        if (netIsClient())
            return dword_76B19C;
    } else if (!netIsActive()) {
        return 1;
    }
    return dword_76B1A4 == 15;
}

int sub_357D20(void)
{
    return dword_541EA0;
}

void sub_357D30(unsigned char *p)
{
    Chr *actor = &g_chrs[readByte(&p)];

    dword_76B17C = 1;
    sub_11D920(&actor->fx);
    dword_76B17C = 0;
}

void sub_357D70(unsigned char *p)
{
    int slot = readByte(&p);
    unsigned short value;

    memcpy(&value, p, 2);
    dword_76B18C = 1;
    if (g_players[slot].controller < 0)
        sub_2B23D0(g_chrs[slot].prop, value);
    dword_76B18C = 0;
}

void sub_357DD0(Prop *owner, char *object, int part, float *at)
{
    if (object) {
        *(Prop **)(object + 0x158) = owner;
        owner->flags |= 0x10000;
        *(int *)(object + 0x15C) = part;
        *(float *)(object + 0x64) = 0.0f;
        *(float *)(object + 0x68) = 0.0f;
        *(float *)(object + 0x6C) = 0.0f;
        *(float *)(object + 0x1C) = at[0];
        *(float *)(object + 0x20) = at[1];
        *(float *)(object + 0x24) = at[2];
        if (*(char **)(object + 0xA8)) {
            *(float *)(*(char **)(object + 0xA8) + 0x64) = *(float *)(object + 0x1C);
            *(float *)(*(char **)(object + 0xA8) + 0x68) = *(float *)(object + 0x20);
            *(float *)(*(char **)(object + 0xA8) + 0x6C) = *(float *)(object + 0x24);
        }
    }
}

void sub_357E50(unsigned char *p)
{
    int slot = readByte(&p);
    int target = readByte(&p);
    int part = readByte(&p);
    int bone = readByte(&p);
    float id = readFloat24(&p);
    float at[3];

    at[0] = readFloat24(&p);
    at[1] = readFloat24(&p);
    at[2] = readFloat24(&p);
    if (g_players[g_chrs[slot].index].controller >= 0 && target != -1) {
        char *object = (char *)sub_DC680(&g_chrs[target], part, (int)id);
        sub_357DD0(g_chrs[slot].prop, object, bone, at);
    }
}

void sub_357F70(int slot, unsigned char *object, int part, float *at)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;

    if (netIsActive()) {
        *p++ = slot;
        if (*(Chr **)(object + 0x104))
            *p++ = (*(Chr **)(object + 0x104))->index;
        else
            *p++ = -1;
        *p++ = object[0];
        *p++ = part;
        writeFloat(&p, *(float *)(object + 0x98));
        writeFloat(&p, at[0]);
        writeFloat(&p, at[0]);
        writeFloat(&p, at[0]);
        sub_353990(dword_774028, 25, packet, p - packet, 1, 1);
    }
}

void sub_358060(unsigned char *p)
{
    Prop *object;

    if (netIsActive()) {
        int slot = readByte(&p);
        int part = readByte(&p);
        float id = readFloat24(&p);
        object = sub_DC680(&g_chrs[slot], part, (int)id);
        if (object)
            sub_F3950((struct Projectile *)object, 0);
    }
}

int sub_3580D0(NetClient *client, unsigned char *p, int type, int size)
{
    Prop *entity;
    int seed;
    Chr *actor = &g_chrs[readByte(&p)];

    actor->prop->life = *(unsigned short *)p;
    p += 2;
    memcpy(&seed, p, 4);
    randSeed(seed);
    entity = actor->prop;
    dword_76B168 = 1;
    sub_15F8C0(entity);
    dword_76B168 = 0;
    return type == 31;
}

int sub_358130(void)
{
    if (netIsActive() && !netIsHost()) {
        int old = off_541E30.unk6C;
        off_541E30.unk6C = 1;
        return old;
    }
    return 0;
}

int sub_358160(void)
{
    if (netIsActive()) {
        if (!netIsHost() && (dword_7DE30C == 7 || dword_7DE30C == 6)) {
            int id = dword_541EA4;
            dword_541EA4 = -1;
            return id;
        }
        return dword_519750++;
    }
    return 0;
}

/* the host tells the others that something was thrown or dropped: the thing with its place and speed, who did it and, when a gun was thrown, what is left in it */
void sub_3581B0(Prop *item, Prop *owner, int part, Chr *chr, HeldGun *gun, Prop *thrown, int node)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;

    if (netIsActive() && netIsHost()) {
        if (gun) {
            writeByte(&p, 0);
            writeInt(&p, thrown->netId);
            writeByte(&p, chr - g_chrs);
            writeInt(&p, owner->flags);
            writeFloat(&p, owner->pos.x);
            writeFloat(&p, owner->pos.y);
            writeFloat(&p, owner->pos.z);
            writeFloat(&p, item->unk248.x);
            writeFloat(&p, item->unk248.y);
            writeFloat(&p, item->unk248.z);
            writeFloat(&p, item->pos.x);
            writeFloat(&p, item->pos.y);
            writeFloat(&p, item->pos.z);
            writeShort(&p, item->modelNum);
            *p++ = gun->weapon;
            writeByte(&p, chr->unk094);
            writeShort(&p, CHR_AMMO(chr)[off_4F9BAC[gun->weapon].ammo]);
            writeShort(&p, node);
        } else {
            writeByte(&p, 1);
            writeInt(&p, item->netId);
            writeByte(&p, chr - g_chrs);
            writeInt(&p, owner->flags);
            writeFloat(&p, owner->pos.x);
            writeFloat(&p, owner->pos.y);
            writeFloat(&p, owner->pos.z);
            writeFloat(&p, item->unk248.x);
            writeFloat(&p, item->unk248.y);
            writeFloat(&p, item->unk248.z);
            writeFloat(&p, item->pos.x);
            writeFloat(&p, item->pos.y);
            writeFloat(&p, item->pos.z);
            writeShort(&p, node);
        }
        sub_353990(dword_774028, 22, packet, p - packet, 1, 1);
    }
}

int sub_358560(Prop *entity)
{
    if (netIsActive()) {
        if (entity->chr->index - g_numPlayers < 0)
            return 0;
        return netIsHost() != 0;
    }
    return 1;
}

void sub_358590(unsigned char *p)
{
    int slot = readByte(&p);
    int kind = readByte(&p);
    Chr *actor = &g_chrs[slot];

    if (g_players[slot].controller >= 0) {
        switch (kind) {
        case 2:
            if (g_players[slot].state == 0x400)
                sub_176960(g_players[slot].prop);
            g_players[slot].state = 2;
            actor->flags24 = 1;
            if (actor->unkC14) {
                Chr *a = actor->unkC14->chr;
                a->unk010 = 5;
                *(int *)((char *)a + 0xD8) = 0;
                actor->unkC14 = 0;
            }
            sub_1B6650(actor);
            if (!actor->unk094)
                actor->unk094 = 1;
            break;
        }
    }
}

void sub_358640(NetClient *client, int a2, int a3)
{
    unsigned char packet[256];

    if (netIsActive() && netIsHost()) {
        packet[4] = a2;
        packet[5] = a3;
        netSendPacket(client, 60, packet, 6, 1, 1);
    }
}

/* a player of another machine stands up again: its model and the places of the last tick */
static void sub_3586A0(Player *own)
{
    Prop *prop = own->prop;

    prop->obj->slot[0].pos.x = 0.0f;
    prop->obj->slot[0].pos.y = 0.0f;
    prop->obj->slot[0].pos.z = 0.0f;
    prop->obj->slot[0].prevPos.x = 0.0f;
    prop->obj->slot[0].prevPos.y = 0.0f;
    prop->obj->slot[0].prevPos.z = 0.0f;
    prop->obj->slot[0].anim = 0;
    prop->obj->slot[1].pos.x = 0.0f;
    prop->obj->slot[1].pos.y = 0.0f;
    prop->obj->slot[1].pos.z = 0.0f;
    prop->obj->slot[1].prevPos.x = 0.0f;
    prop->obj->slot[1].prevPos.y = 0.0f;
    prop->obj->slot[1].prevPos.z = 0.0f;
    prop->obj->slot[1].anim = 0;
    sub_5F460(prop, 37, 0.0f, 1.0f);
    sub_5F460(prop, 37, 0.0f, 1.0f);
    prop->obj->slot[0].moved.x = 0.0f;
    prop->obj->slot[0].moved.y = 0.0f;
    prop->obj->slot[0].moved.z = 0.0f;
    prop->obj->slot[0].pos.x = own->unk0A8;
    prop->obj->slot[0].pos.y = own->unk0AC;
    prop->obj->slot[0].pos.z = own->unk0B0;
    prop->obj->slot[0].prevPos.x = own->unk0A8;
    prop->obj->slot[0].prevPos.y = own->unk0AC;
    prop->obj->slot[0].prevPos.z = own->unk0B0;
    prop->pos.x = own->unk0A8;
    prop->pos.y = own->unk0AC;
    prop->pos.z = own->unk0B0;
    prop->heading = own->yaw;
    F32(own, 0x100C) = own->yaw;
    prop->prevPos.x = prop->pos.x;
    prop->prevPos.y = prop->pos.y;
    prop->prevPos.z = prop->pos.z;
    own->unkFF8 = 0;
    prop->flags |= 0x161;
    own->flags &= ~0x30;
    own->unk0B4.x = own->unk0A8;
    own->unk0B4.y = own->unk0AC + own->eyeHeight;
    own->unk0B4.z = own->unk0B0;
    own->unk14C.x = own->unk0A8;
    own->unk14C.y = own->unk0AC;
    own->unk14C.z = own->unk0B0;
    own->unk158.x = own->unk0B4.x;
    own->unk158.y = own->unk0B4.y;
    own->unk158.z = own->unk0B4.z;
    own->unk0A0 = dword_53A3C8[byte_7DE414[own->num]].unk24;
}

void sub_3588D0(NetClient *client)
{
    int i;
    NetPad pad;

    for (i = 0; i < client->numPlayers; i++) {
        NetPlayer *p = client->players[i];
        if (p) {
            Player *player = &g_players[p->index];
            if (p->client && p->client == dword_774028 && sub_431C0(p->guest)) {
                pad.buttons = 0;
                pad.sticks[0] = 0x80;
                pad.sticks[1] = 0x80;
                pad.sticks[2] = 0x80;
                pad.sticks[3] = 0x80;
            } else {
                sub_43A90(p->unk044, &pad, sizeof(pad));
            }
            p->padChanged = memcmp(&p->pad, &pad, sizeof(pad)) != 0;
            if (dword_7DE318 - p->padTime > dword_4E8CEC
                || ((player->state == 0x400 || player->state == 0x1000)
                    && !(absf(sub_42970(player->num, 5)) < 0.001f && absf(sub_42970(player->num, 6)) < 0.001f))
                || (dword_7DE30C == 4 && !p->padTime))
                p->padChanged = 1;
            if (p->padChanged)
                p->pad = pad;
        }
    }
}

void sub_358A90(unsigned char **out, int id)
{
    unsigned char *p = *out;
    Prop *entity = sub_247A10(id);
    float *body = (float *)bodyGet(entity->body);

    *p++ = id;
    *p++ = sub_1679A0(entity->body);
    writeFloat(&p, body[80]);
    writeFloat(&p, body[81]);
    writeFloat(&p, body[82]);
    *(float *)p = body[64];
    p += 4;
    *(float *)p = body[65];
    p += 4;
    *(float *)p = body[66];
    p += 4;
    *(float *)p = body[67];
    p += 4;
    writeFloat(&p, body[83]);
    writeFloat(&p, body[84]);
    writeFloat(&p, body[85]);
    *out = p;
}

void sub_358BF0(unsigned char **p)
{
    Prop *entity = sub_247A10(readByte(p));
    float *body = (float *)bodyGet(entity->body);
    int moving = readByte(p);

    if (sub_247A70(entity, 0)) {
        *p += 34;
    } else {
        body[80] = readFloat24(p);
        body[81] = readFloat24(p);
        body[82] = readFloat24(p);
        body[64] = readFullFloat(p);
        body[65] = readFullFloat(p);
        body[66] = readFullFloat(p);
        body[67] = readFullFloat(p);
        body[83] = readFloat24(p);
        body[84] = readFloat24(p);
        body[85] = readFloat24(p);
        if (entity->obj && *(int *)((char *)entity->obj + 0x10)) {
            sub_165A40(entity->body);
            entity->pos.x = body[80] - entity->centre.x;
            entity->pos.y = body[81] - entity->centre.y;
            entity->pos.z = body[82] - entity->centre.z;
            sub_167780(entity);
            sub_16CA00((Body *)body, 0.0f);
        }
        if (!moving)
            sub_167880(entity->body);
    }
}

int sub_358E40(void)
{
    return dword_76B1A0 == 1;
}

int sub_358E50(void)
{
    return dword_76B1A0 == 2;
}

static __inline void readInto(unsigned char **p, void *to, int size)
{
    memcpy(to, *p, size);
    *p += size;
}

/* player settings arrived */
void sub_358E60(unsigned char *p)
{
    int slot = readByte(&p);

    readInto(&p, g_players[slot].settings, 124);
    unk_777240[slot].flags |= 0x10;
}

void sub_358EB0(NetPlayer *p)
{
    unsigned char packet[256];
    unsigned char *out = packet + 4;

    if (netIsActive()) {
        *out++ = p->index;
        memcpy(out, g_players[p->index].settings, sizeof(p->settings));
        if (memcmp(p->settings, out, sizeof(p->settings))) {
            memcpy(p->settings, out, sizeof(p->settings));
            out += sizeof(p->settings);
            netSendToAll(dword_774028, 15, packet, out - packet, 1);
        }
    }
}

void sub_358F40(NetPlayer *p)
{
    unsigned char packet[256];
    unsigned char *out = packet + 4;
    unsigned char *start;
    Player *player;
    int i;

    if (netIsActive()) {
        player = &g_players[p->index];
        *out++ = p->index;
        start = out;
        for (i = 0; i < 22; i++) {
            *(unsigned short *)out = player->controls.button[i];
            out += 2;
        }
        if (memcmp(p->controls, start, sizeof(p->controls))) {
            memcpy(p->controls, start, sizeof(p->controls));
            netSendToAll(dword_774028, 41, packet, out - packet, 1);
        }
    }
}

void sub_358FE0(NetClient *client)
{
    unsigned char packet[256];
    unsigned char *out, *start;
    Player *player;
    int i, j;

    if (netIsActive()) {
        for (i = 0; i < 16; i++) {
            NetPlayer *p;

            if (sub_3568C0(i) && unk_777240[i].client->index != client->index) {
                p = &unk_777240[i];
                player = &g_players[p->index];
                out = packet + 4;
                *out++ = p->index;
                memcpy(out, g_players[p->index].settings, 124);
                memcpy(p->settings, out, 124);
                out += 124;
                netSendPacket(client, 15, packet, out - packet, 1, 1);
                out = packet + 4;
                *out++ = p->index;
                start = out;
                for (j = 0; j < 22; j++) {
                    *(unsigned short *)out = player->controls.button[j];
                    out += 2;
                }
                memcpy(p->controls, start, 44);
                netSendPacket(client, 41, packet, out - packet, 1, 1);
            }
        }
    }
}

/* ammunition counts arrived */
void sub_359100(unsigned char *p)
{
    int i;
    int slot = readByte(&p);

    for (i = 0; i < 22; i++) {
        g_players[slot].controls.button[i] = readShort(&p);
    }
    unk_777240[slot].flags |= 8;
}

/* tell everyone the checksum byte in use; the host first changes to a new one */
void sub_359160(void)
{
    unsigned char packet[256];

    if (netIsActive()) {
        if (netIsHost()) {
            unsigned char value = sub_352640() + 1;
            if (!value)
                value = 1;
            sub_352650(value);
        }
        packet[4] = sub_352640();
        netSendToAll(dword_774028, 1, packet, 5, 1);
    }
}

int sub_3591C0(void)
{
    return dword_76B1B8;
}

void sub_3591D0(void)
{
    dword_76B1B8 = 0;
}

void sub_3591E0(unsigned char value)
{
    dword_76B1B8 = 1;
    byte_76B15C = value;
}

void sub_359200(unsigned char value)
{
    byte_76B15C = value;
}

unsigned char sub_359210(void)
{
    return byte_76B15C;
}

/* tell everyone that a client has gone */
void sub_359220(NetClient *client, char reason)
{
    unsigned char packet[256];

    if (netIsActive()) {
        packet[4] = client->index;
        packet[5] = reason;
        netSendToAll(dword_774028, 7, packet, 6, 1);
    }
}

void sub_359270(void)
{
    unsigned char packet[256];

    if (netIsActive()) {
        dword_76B1A0 = 0;
        dword_76B1A4 = 18;
        dword_76B1A8 = 0;
        netSendToAll(dword_774028, 0, packet, 4, 1);
    }
}

void sub_3592C0(void)
{
    unsigned char packet[256];

    netSendToAll(dword_774028, 11, packet, 4, 1);
}

void sub_3592F0(void)
{
    if (!dword_76B178) {
        dword_76B164 = 1;
        if (dword_7DE30C == 7)
            sub_668F0();
        sub_2D2BC0(0x10000);
        sub_2EC650();
        dword_76B164 = 0;
    }
}

void sub_359330(unsigned char *p)
{
    char value;

    memcpy(&value, p, 1);
    sub_352650(value);
    dword_76B1A0 = 0;
    if (!dword_76B178 && netIsActive()) {
        dword_76B1A4 = 13;
        dword_76B1A8 = 0;
        sub_653B0(0);
    }
}

static Prop *netEntityFromId(unsigned int netId)
{
    int i;

    for (i = 0; i < dword_7B4FAC; i++)
        if (g_props[i].netId == netId)
            return &g_props[i];
    return 0;
}

int sub_3593D0(Prop *entity)
{
    if (!entity)
        return 1;
    if (entity->player)
        return 1;
    return entity->netId > 0;
}

/* how an entity is named in a packet: 0 none, 1 player, 2 shared id, 3 place in the item list */
static void netWriteEntity(unsigned char **p, Prop *entity)
{
    PlacedProp *item;
    int index;

    if (!entity) {
        *(*p)++ = 0;
    } else if (entity->kind == 0x400000) {
        index = 0;
        for (item = dword_7A20C0; item; item = item->next) {
            if (item->prop == entity)
                break;
            index++;
        }
        if (!item) {
            *(*p)++ = 3;
            *(*p)++ = 255;
        } else {
            *(*p)++ = 3;
            *(*p)++ = index;
        }
    } else if (entity->player) {
        *(*p)++ = 1;
        *(*p)++ = entity->player->num;
    } else if (entity->netId > 0) {
        *(*p)++ = 2;
        *(unsigned int *)*p = entity->netId;
        *p += 4;
    }
}

/* The second argument is 0 for events and 1 in sub_35D150. Nothing uses its value, but callers still push it, which the
   compiler only does when the address of the parameter is taken: something compiled out of the release build did that. */
static Prop *netReadEntity(unsigned char **p, int unused)
{
    int i, index;
    PlacedProp *item;
    int *flag = &unused;

    switch (readByte(p)) {
    case 0:
        return 0;
    case 1:
        index = readByte(p);
        if (unk_777240[index].flags & 1)
            return g_players[index].prop;
        break;
    case 3:
        index = readByte(p);
        item = dword_7A20C0;
        i = 0;
        if (index != 255) {
            while (item) {
                if (i == index)
                    break;
                item = item->next;
                i++;
            }
            if (item)
                return item->prop;
        }
        break;
    case 2:
        return netEntityFromId(readInt(p));
    }
    return 0;
}

void sub_359550(void)
{
    unsigned char packet[256];
    unsigned char *p;
    unsigned char count = 0;
    int i;

    if (netIsActive() && netIsHost()) {
        p = packet + 5;
        for (i = 0; i < 32; i++) {
            if (dword_732D3C[i].state && (dword_732D3C[i].flags & 4)) {
                *p++ = i;
                *p++ = dword_732D3C[i].state;
                *p++ = dword_732D3C[i].holder ? (dword_732D3C[i].holder->player ? dword_732D3C[i].holder->player->num : 255) : 255;
                count++;
            }
        }
        packet[4] = count;
        sub_353990(dword_774028, 34, packet, p - packet, 0, 1);
    }
}

void sub_3596F0(unsigned char *p)
{
    int i, count;

    if (netIsActive() && netIsClient() && dword_76B1A4 == 15 && dword_7DE30C == 7) {
        count = readByte(&p);
        for (i = 0; i < count; i++) {
            int n = readByte(&p);
            int slot;
            dword_732D3C[n].state = readByte(&p);
            slot = readByte(&p);
            if (slot != 255)
                sub_242F60(&dword_732D3C[n], g_players[slot].prop);
            else
                dword_732D3C[n].holder = 0;
        }
    }
}

void sub_3597A0(unsigned char *p)
{
    unsigned char i;
    unsigned char count = readByte(&p);

    for (i = 0; i < count; i++) {
        void *object = sub_2744E0(readByte(&p));
        switch (readByte(&p)) {
        case 1:
            sub_BFDF0(object, readShort(&p));
            break;
        case 2:
            sub_BFF70(object, g_chrs[readByte(&p)].prop);
            break;
        }
    }
}

void sub_359810(NetClient *client)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;
    int i;

    if (netIsHost()) {
        *p++ = dword_732A08;
        for (i = 0; i < dword_732A08; i++)
            *p++ = dword_732A04[i].state;
        netSendPacket(client, 70, packet, p - packet, 1, 1);
    }
}

void sub_359880(unsigned char *p)
{
    unsigned char i, count;

    if (netIsClient()) {
        count = readByte(&p);
        for (i = 0; i < count; i++) {
            unsigned char state = readByte(&p);
            Prop *entity = entityFromId(&dword_732A04[i].propId);
            if (entity) {
                switch (state) {
                case 0:
                case 3:
                    sub_B0E30(entity);
                    break;
                case 1:
                case 2:
                    sub_B0DD0(entity);
                    break;
                }
            }
        }
    }
}

/* lowest score among the players on machines other than this client's */
int sub_359910(NetClient *client)
{
    int i;
    int lowest = 0x7FFFFFFF;

    for (i = 0; i < 16; i++)
        if (sub_3568C0(i) && unk_777240[i].client->index != client->index && g_chrs[i].score < lowest)
            lowest = g_chrs[i].score;
    return lowest;
}

void sub_359970(NetClient *client, int all)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;
    unsigned char count, kind, id;
    int i;

    switch (byte_7DE456) {
    case 5:
        count = 2;
        break;
    case 6:
        count = 1;
        break;
    default:
        return;
    }
    *p++ = count;
    for (i = 0; i < count; i++) {
        Prop *flag;
        int *data;

        kind = 0;
        if (byte_7DE456 == 6)
            id = 5;
        else
            id = i + 1;
        flag = sub_2744E0(id);
        data = (int *)flag->data;
        *p++ = id;
        if (byte_7DE456 == 6 || (byte_7DE456 == 5 && (flag->flags & 0x80))) {
            Prop *holder = (Prop *)data[1];
            if (holder && holder->kind == 8 && *(Prop **)((char *)holder->data + 0x80) == flag)
                kind = 2;
            else if (data[14] != data[15])
                kind = 1;
        } else {
            kind = 0;
        }
        *p++ = kind;
        switch (kind) {
        case 1:
            *(short *)p = data[14];
            p += 2;
            break;
        case 2:
            *p++ = ((Prop *)data[1])->chr->index;
            break;
        }
    }
    if (all)
        sub_353990(client, 67, packet, p - packet, 0, 1);
    else
        netSendPacket(client, 67, packet, p - packet, 0, 1);
}

void sub_359AA0(NetClient *client)
{
    char text[128];
    int i, j, found;
    int lowest = 0x7FFFFFFF;

    if (dword_76B1A4 == 15 && !(dword_774180[client->index].flags & 8)) {
        if (dword_774028->index == client->index) {
            for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
                if (sub_3568C0(i) && unk_777240[i].client->index != client->index && sub_640C0(&g_chrs[i]) > 0) {
                    dword_7DE45C |= 0x4000;
                    break;
                }
            }
        }
        client->flags |= 8;
        if (byte_7DE456 == 9 || byte_7DE456 == 7)
            lowest = sub_359910(client);
        for (i = 0; i < client->numPlayers; i++) {
            NetPlayer *p = client->players[i];
            Player *player = &g_players[p->index];
            Prop *entity = player->prop;

            sub_3D7F0(text, sub_3D7B0(7219), "s", p->player->info->name);
            for (j = 0; j < sub_1CDAE0(); j++)
                sub_12D350(j, 2, text, 0.0f);
            if (entity) {
                Chr *actor;
                entity->life = 0;
                actor = player->prop->chr;
                actor->name = (int)netPlayerLabel(player->num);
                actor->team = p->team;
                if (byte_7DE456 == 9 || byte_7DE456 == 7) {
                    actor->score = lowest;
                    if (lowest <= 0)
                        actor->unkA64 = dword_4E8CEC * 3;
                }
                memset((char *)actor + 0xA10, 0, 0x42);
                *(short *)((char *)actor + 0xA52) = 0;
                byte_7DE424[actor->index] = *(char *)&actor->team;
                if (client != dword_774028) {
                    found = 0;
                    for (j = 0; j < dword_74C37C; j++)
                        if (entity->chr == dword_7A3580[j])
                            found = 1;
                    if (!found)
                        sub_15BCA0(entity);
                }
            }
        }
        if (netIsHost())
            for (i = 0; i < MAX_CLIENTS; i++)
                if (dword_774180[i].state == 3)
                    sub_3563C0(&dword_774180[i]);
    }
}

void sub_359D30(void)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;
    int i;

    if (netIsActive() && netIsHost()) {
        *p++ = dword_74C3B0->count;
        for (i = 0; i < dword_74C3B0->count; i++) {
            *(short *)p = dword_74C3B0->sections[i].done;
            p += 2;
        }
        sub_353990(dword_774028, 55, packet, p - packet, 0, 1);
    }
}

void sub_359DB0(unsigned char *p)
{
    int i;
    int count = readByte(&p);

    dword_76B1B4++;
    if (dword_76B1B4 > 50) {
        for (i = 0; i < count; i++)
            dword_74C3B0->sections[i].done = readShort(&p);
    } else {
        for (i = 0; i < count; i++)
            dword_74C3B0->sections[i].done = 0;
    }
}

void sub_359E30(int kind, char value, int client)
{
    NetClient *c = &dword_774180[client];

    switch (kind) {
    case 0:
        c->unk2FA[0] = value;
        break;
    case 1:
        c->unk2FA[1] = value;
        break;
    }
}

void sub_359E70(int kind)
{
    int i;

    for (i = 0; i < MAX_CLIENTS; i++) {
        NetClient *c = &dword_774180[i];
        c->unk2FC[kind] = 0;
        c->unk2FA[kind] = 0;
    }
}

void sub_359EB0(int kind, char value)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;

    if (dword_774028) {
        *p++ = kind;
        *p++ = value;
        *p++ = dword_774028->index;
        *(int *)p = dword_7497A8;
        p += 4;
        netSendToAll(dword_774028, 63, packet, p - packet, 1);
        sub_359E30(kind, value, dword_774028->index);
    }
}

void sub_359F40(NetClient *client, unsigned char *p)
{
    int kind, slot;
    unsigned char value;
    unsigned int time;
    NetClient *c;

    if (client) {
        kind = readByte(&p);
        value = readByte(&p);
        slot = readByte(&p);
        time = readInt(&p);
        c = &dword_774180[slot];
        if (time > (unsigned int)client->unk2FC[kind]) {
            c->unk2FC[kind] = time;
            c = &dword_774180[c->index];
            switch (kind) {
            case 0:
                break;
            case 1:
                break;
            default:
                return;
            }
            c->unk2FA[kind] = value;
        }
    }
}

int sub_359FB0(void)
{
    int i, state = 0;

    if (netIsHost() && byte_7DE455 == 6) {
        state = sub_160AF0() & 0xF;
        for (i = 0; i < sub_160AF0(); i++)
            state |= (dword_7A2C60[i].prop->pickup->team & 3) << (i * 2 + 4);
    }
    return state;
}

/* the teams of the bases as the host sent them: how many, then two bits for each */
void sub_35A020(unsigned int flags)
{
    if (netIsClient() && byte_7DE455 == 6) {
        int count = flags & 0xF;
        int i;

        for (i = 0; i < count; i++) {
            Prop *prop = dword_7A2C60[i].prop;

            prop->pickup->team = (flags >> (i * 2 + 4)) & 3;
            prop->obj->shownParts = 1 << prop->pickup->team;
        }
    }
}

void sub_35A090(Player *player)
{
    unsigned char packet[256];

    if (netIsHost()) {
        packet[4] = player->num;
        *(int *)(packet + 5) = player->unk1504;
        *(int *)(packet + 9) = sub_359FB0();
        netSendPacket(unk_777240[player->num].client, 64, packet, 13, 1, 1);
    }
}

void sub_35A0F0(unsigned char *p)
{
    int slot = readByte(&p);

    g_players[slot].unk1504 = *(int *)p;
    p += 4;
    sub_35A020(*(unsigned int *)p);
}

void sub_35A120(void)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;
    unsigned int count;
    int i, n, chosen, mask;

    if (netIsActive() && netIsHost()) {
        chosen = 0;
        count = 0;
        mask = 0;
        for (i = 0; i < 16; i++) {
            if (sub_3568C0(i)) {
                if (dword_7A2BC8 & (1 << i)) {
                    chosen++;
                    sub_1255E0(&g_chrs[i].fx, 0);
                } else {
                    sub_11D8F0(&g_chrs[i].fx);
                }
                count++;
            }
        }
        if (chosen <= 0) {
            unsigned int pick = syncRand() % count;
            n = 0;
            for (i = 0; i < 16; i++) {
                if (sub_3568C0(i)) {
                    if (pick == n) {
                        dword_7A2BC8 = 1 << i;
                        sub_1255E0(&g_chrs[i].fx, 0);
                        break;
                    }
                    n++;
                }
            }
        }
        for (i = 0; i < 16; i++)
            if (sub_3568C0(i) && (dword_7A2BC8 & (1 << i)))
                mask |= 1 << i;
        *(int *)p = mask;
        p += 4;
        sub_353990(dword_774028, 39, packet, p - packet, 1, 1);
    }
}

void sub_35A270(NetClient *client, unsigned char *p)
{
    int i;
    int mask = *(int *)p;

    dword_7A2BC8 = 0;
    for (i = 0; i < 16; i++) {
        if (sub_3568C0(i)) {
            if (mask & (1 << i)) {
                dword_7A2BC8 |= 1 << i;
                sub_1255E0(&g_chrs[i].fx, 0);
            } else {
                sub_11D8F0(&g_chrs[i].fx);
            }
        }
    }
}

void sub_35A2F0(void)
{
    unsigned char packet[256];
    unsigned char count = 0;
    unsigned char *p = packet + 5;
    int i;

    if (poolNumUsed(&dword_78B720)) {
        MountedGun *s = sub_156E50(&dword_78B720);
        i = poolCapacity(&dword_78B720);
        while (i--) {
            if (s[i].state && s[i].prop) {
                if (sub_247A70(s[i].prop, 0) || netIsHost()) {
                    sub_358A90(&p, s[i].prop->netId);
                    count++;
                }
            }
        }
        if (count > 0) {
            packet[4] = count;
            sub_353990(dword_774028, 68, packet, p - packet, 0, 1);
        }
    }
}

/* forgets what was agreed about the match and what was sent last */
void sub_35A3C0(void)
{
    int i;

    dword_76B190 = 0;
    dword_76B194 = 0;
    dword_76B198 = 0;
    dword_76B1A0 = 0;
    dword_76B19C = 0;
    dword_76B1B4 = 0;
    for (i = 0; i < MAX_CLIENTS; i++)
        dword_774180[i].flags &= ~0x1C;
    for (i = 0; i < 16; i++) {
        NetPlayer *player = &unk_777240[i];

        memset(&player->pad, 0xFF, sizeof(player->pad));
        player->flags &= ~2;
        player->unk114 = -1;
        memset(player->settings, 0xFF, sizeof(player->settings));
        memset(player->controls, 0xFF, sizeof(player->controls));
        player->padTime = 0;
    }
    for (i = 0; i < MAX_CLIENTS; i++) {
        dword_774180[i].unk2FC[1] = 0;
        dword_774180[i].unk2FA[1] = 0;
    }
}

void sub_35A480(void)
{
    unsigned char packet[256];
    unsigned char *p;
    int i, count = 0;

    if (netIsHost()) {
        p = packet + 4;
        *p++ = 0;
        for (i = 0; i < 16; i++) {
            if (unk_777240[i].flags & 1) {
                sub_357160(&p, &unk_777240[i]);
                count++;
                if (count >= 10) {
                    packet[4] = count;
                    count = 0;
                    sub_353990(dword_774028, 33, packet, p - packet, 0, 1);
                    p = packet + 4;
                    *p++ = 0;
                }
            }
        }
    } else {
        packet[4] = dword_774028->numPlayers;
        p = packet + 5;
        for (i = 0; i < dword_774028->numPlayers; i++) {
            sub_357160(&p, dword_774028->players[i]);
            count++;
        }
    }
    if (count) {
        packet[4] = count;
        sub_353990(dword_774028, 33, packet, p - packet, 0, 1);
    }
}

void sub_35A590(NetClient *client, unsigned char *p)
{
    int i;
    int count = readByte(&p);

    for (i = 0; i < count; i++)
        sub_357320(&p);
}

void sub_35A5C0(void)
{
    unsigned char packet[256];
    unsigned char *p;
    Damage damage;

    if (netIsActive()) {
        p = packet + 4;
        if (byte_7DE456 == 18 && netIsHost()) {
            if (!dword_7DE320 || !dword_7DE320->chr || !sub_3568C0(dword_7DE320->chr->index)) {
                sub_B91F0(&damage);
                damage.target = dword_7DE320;
                damage.weapon = 0;
                sub_27C2F0(&damage);
            }
            netWriteEntity(&p, dword_7DE320);
            sub_353990(dword_774028, 40, packet, p - packet, 1, 1);
        }
    }
}

void sub_35A670(NetClient *client, unsigned char *p)
{
    Damage damage;
    Prop *entity = netReadEntity(&p, 0);
    Chr *actor = 0;

    if (byte_7DE456 == 18) {
        if (dword_7DE320)
            actor = dword_7DE320->chr;
        if (!entity)
            entity = g_players->prop;
        sub_B91F0(&damage);
        if (!actor || actor->index != entity->chr->index) {
            damage.target = dword_7DE320;
            damage.weapon = entity;
            sub_27C2F0(&damage);
        }
    }
}

void sub_35A6F0(unsigned char *p)
{
    int slot = readByte(&p);
    float amount = readFloat24(&p);
    Prop *entity = netReadEntity(&p, 0);

    if (entity || byte_7DE456 == 12) {
        dword_76B188 = 1;
        sub_1252C0(&g_chrs[slot].fx, amount, entity);
        dword_76B188 = 0;
    }
}

int sub_35A770(NetClient *client, unsigned char *p, int type, int size)
{
    Damage damage;
    Vec3 position, direction;
    int flags;

    sub_B91F0(&damage);
    flags = readByte(&p);
    damage.target = netReadEntity(&p, 0);
    if (!damage.target)
        return 0;
    if (flags & 4)
        damage.attacker = netReadEntity(&p, 0);
    if (flags & 2)
        damage.weapon = damage.attacker;
    if (!damage.attacker)
        return 0;
    damage.amount = readFloat24(&p);
    damage.type = (char)readByte(&p);
    damage.unk14 = (char)readByte(&p);
    if (flags & 8) {
        position.x = readFloat24(&p);
        position.y = readFloat24(&p);
        position.z = readFloat24(&p);
        damage.position = &position;
    }
    if (flags & 0x10) {
        direction.x = readFloat24(&p);
        direction.y = readFloat24(&p);
        direction.z = readFloat24(&p);
        damage.direction = &direction;
    }
    if (flags & 0x20)
        damage.weapon = netReadEntity(&p, 0);
    if (flags & 0x40)
        damage.unk24 = readByte(&p);
    damage.unk34 = readFloat24(&p);
    damage.unk40 = readByte(&p);
    sub_D6A90(readByte(&p));
    if (readShort(&p) < damage.target->life || (damage.target->health == 0.0f && !damage.target->body))
        return 0;
    dword_76B170 = 1;
    sub_BB6C0(&damage);
    dword_76B170 = 0;
    return type == 17;
}

void sub_35AA20(unsigned char *p)
{
    unsigned char slot = readByte(&p);
    Prop *entity = netReadEntity(&p, 0);

    if (!dword_76B198 && entity) {
        dword_76B198 = 1;
        sub_A0D30(slot, entity);
        dword_76B198 = 0;
    }
}

static Prop *propFromId(unsigned int id)
{
    if (!id)
        return 0;
    return g_props[id >> 22].id != id ? 0 : &g_props[id >> 22];
}

void sub_35AA70(int slot, unsigned int id)
{
    unsigned char packet[256];
    unsigned char *p;
    Prop *entity;

    if (netIsActive()) {
        entity = propFromId(id);
        if (g_players[slot].controller >= 0) {
            p = packet + 4;
            *p++ = slot;
            netWriteEntity(&p, entity);
            sub_353990(dword_774028, 54, packet, p - packet, 1, 1);
        }
    }
}

int sub_35AB10(NetClient *client, unsigned char *p, int type, int size)
{
    Damage damage;
    Vec3 position, direction;
    unsigned char flags;
    int seed;

    sub_B91F0(&damage);
    flags = readByte(&p);
    damage.target = netReadEntity(&p, 0);
    if (!damage.target)
        return 0;
    if (flags & 1)
        damage.attacker = netReadEntity(&p, 0);
    damage.type = readByte(&p);
    if (flags & 2) {
        position.x = readFloat24(&p);
        position.y = readFloat24(&p);
        position.z = readFloat24(&p);
        damage.position = &position;
    }
    if (flags & 4) {
        direction.x = readFloat24(&p);
        direction.y = readFloat24(&p);
        direction.z = readFloat24(&p);
        damage.direction = &direction;
    }
    if (flags & 8)
        damage.weapon = netReadEntity(&p, 0);
    damage.unk34 = readFloat24(&p);
    damage.unk48 = readByte(&p);
    damage.unk40 = readByte(&p);
    seed = readShort(&p);
    if (seed < damage.target->life)
        return 0;
    {
        Player *owner = (Player *)damage.target->player;
        dword_76B174 = 1;
        if (owner && owner->state != 16) {
            sub_BABA0(&damage);
            if (damage.target->life < seed)
                damage.target->life = seed;
            if (damage.unk40 & 0x10)
                sub_CF4A0(damage.target);
        }
        dword_76B174 = 0;
    }
    return type == 19;
}

/* a player enters or re-enters the match */
int sub_35AD90(NetClient *client, unsigned char *p, int type, int size)
{
    unsigned char flags = readByte(&p);
    int slot = readByte(&p);
    int team = readByte(&p);
    Player *player = &g_players[slot];
    Chr *actor = player->prop->chr;
    NetPlayer *np;
    int seed;

    actor->team = team;
    actor->colour = dword_4D1E38[team - 1].colour;
    byte_7DE424[actor->index] = actor->team;
    unk_777240[player->num].team = actor->team;
    unk_777240[player->num].flags |= 2;
    if (flags & 1) {
        unk_777240[player->num].flags |= 2;
        if (netIsHost()) {
            if (player->unk1504 != 0x7FFFFFFF)
                sub_35A090(player);
            else
                sub_D0CE0(player, "d:/build/game/net/networkGame.c", 2324);
        }
    } else {
        player->prop->life = readShort(&p);
        dword_541EA0 = readShort(&p);
        seed = readInt(&p);
        np = &unk_777240[player->num];
        np->team = actor->team;
        randSeed(seed);
        memset(&np->pad, 0, sizeof(np->pad));
        if (player->state == 16 && (player->prop->flags & 1) && (player->prop->room & 0xFFFF))
            sub_B3630(player->prop);
        sub_B2D20(player->prop);
        dword_76B180 = 1;
        sub_D50E0(player, 0);
        dword_76B180 = 0;
        dword_541EA0 = -1;
    }
    return type == 29;
}

/* whether this machine decides what happens to an entity */
static int netOwnsEntity(Prop *entity)
{
    if (netIsHost()) {
        if (!entity)
            return 1;
        if (entity->player)
            return entity->player->controller >= 0;
        if (entity->kind == 8)
            return sub_358560(entity);
        return entity->kind != 0x200;
    }
    if (entity) {
        if (entity->player) {
            if (entity->player->controller >= 0)
                return 1;
        } else if (entity->kind == 8) {
            return sub_358560(entity);
        }
    }
    return 0;
}

int sub_35AFB0(Player *player)
{
    if (!netIsActive() || dword_76B180)
        return 1;
    return netOwnsEntity(player->prop);
}

int sub_35B140(Prop *item, Prop *user)
{
    if (netIsActive()) {
        int *data = (int *)item->data;
        if (!dword_76B16C) {
            if (data[3] == 32 || data[3] == 1)
                return netIsHost() != 0;
            return netOwnsEntity(user);
        }
    }
    return 1;
}

/* a character loses a gun, or a pick-up its carrier. The records that sub_C2090 reads are made up from the message.
   NONMATCHING: one increment of the packet pointer, between the weapon and the next byte (3 instructions, one byte shorter).
   Differential test, seeds 1, 77, 5303: INCOMPLETE (memory and instruction limit), 115 runs the same, none different */
void sub_35B190(unsigned char *p)
{
    unsigned char carried = readByte(&p);
    Chr chr;
    Prop owner, made;
    ObjInst model;
    HeldGun held;
    Prop *item;
    HeldGun *gun;
    int slot;

    memset(&chr, 0, sizeof(chr));
    memset(&owner, 0, sizeof(owner));
    memset(&model, 0, sizeof(model));
    memset(&held, 0, sizeof(held));
    memset(&made, 0, sizeof(made));
    if (!carried) {
        dword_541EA4 = readInt(&p);
        slot = readByte(&p);
        item = &made;
        gun = &held;
        item->parent = &model;
        model.prop = &owner;
        chr.index = g_chrs[slot].index;
        owner.flags = readInt(&p);
        owner.pos.x = readFloat24(&p);
        owner.pos.y = readFloat24(&p);
        owner.pos.z = readFloat24(&p);
        item->unk248.x = readFloat24(&p);
        item->unk248.y = readFloat24(&p);
        item->unk248.z = readFloat24(&p);
        item->pos.x = readFloat24(&p);
        item->pos.y = readFloat24(&p);
        item->pos.z = readFloat24(&p);
        item->modelNum = readShort(&p);
        held.weapon = readByte(&p);
        chr.unk094 = readByte(&p);
        chr.ammo[off_4F9BAC[held.weapon].ammo] = readShort(&p);
        dword_541EA0 = *(unsigned short *)p;
    } else {
        item = netEntityFromId(readInt(&p));
        if (!item || item->kind != 0x40 || !item->data)
            return;
        slot = readByte(&p);
        item->parent = &model;
        model.prop = &owner;
        chr.index = g_chrs[slot].index;
        gun = 0;
        owner.flags = readInt(&p);
        owner.pos.x = readFloat24(&p);
        owner.pos.y = readFloat24(&p);
        owner.pos.z = readFloat24(&p);
        item->unk248.x = readFloat24(&p);
        item->unk248.y = readFloat24(&p);
        item->unk248.z = readFloat24(&p);
        item->pos.x = readFloat24(&p);
        item->pos.y = readFloat24(&p);
        item->pos.z = readFloat24(&p);
        dword_541EA0 = *(unsigned short *)p;
    }
    off_541E30.unk6C = 0;
    sub_C2090(item, &chr, gun);
    off_541E30.unk6C = 1;
    dword_541EA0 = -1;
}

void sub_35B540(unsigned char *p)
{
    Prop *entity = netReadEntity(&p, 0);

    if (entity) {
        off_541E30.unk6C = 0;
        sub_BEF00(entity);
        off_541E30.unk6C = 1;
    }
}

void sub_35B570(Prop *entity)
{
    unsigned char packet[256];
    unsigned char *p;

    if (netIsActive() && netIsHost()) {
        p = packet + 4;
        netWriteEntity(&p, entity);
        sub_353990(dword_774028, 27, packet, p - packet, 1, 1);
    }
}

/* state of one physics object of the level, 35 bytes and the name of the prop */
void sub_35B990(unsigned char **out, Prop *prop)
{
    unsigned char *p = *out;

    if (prop) {
        Body *body = bodyGet(prop->body);
        char *data = prop->data;

        netWriteEntity(&p, prop);
        { unsigned char state = sub_1679A0(prop->body) ? 0x80 : 0; state |= U8(data, 0x54) & 0x7F; *p++ = state; }

        writeFloat(&p, body->pos[0]);
        writeFloat(&p, body->pos[1]);
        writeFloat(&p, body->pos[2]);
        writeFullFloat(&p, body->rotation[0]);
        writeFullFloat(&p, body->rotation[1]);
        writeFullFloat(&p, body->rotation[2]);
        writeFullFloat(&p, body->rotation[3]);
        writeFloat(&p, body->velocity[0]);
        writeFloat(&p, body->velocity[1]);
        writeFloat(&p, body->velocity[2]);
        *out = p;
    }
}

void sub_35BB10(unsigned char **p)
{
    Prop *prop = netReadEntity(p, 1);
    unsigned char state = readByte(p);
    int still = state >> 7;

    if (prop && !sub_177CE0(prop->data)) {
        Body *body;

        S32(prop->data, 0x54) = state & 0x7F;
        body = bodyGet(prop->body);
        body->pos[0] = readFloat24(p);
        body->pos[1] = readFloat24(p);
        body->pos[2] = readFloat24(p);
        body->rotation[0] = readFullFloat(p);
        body->rotation[1] = readFullFloat(p);
        body->rotation[2] = readFullFloat(p);
        body->rotation[3] = readFullFloat(p);
        body->velocity[0] = readFloat24(p);
        body->velocity[1] = readFloat24(p);
        body->velocity[2] = readFloat24(p);
        if (prop->obj && prop->obj->mtx) {
            sub_165A40(prop->body);
            prop->pos.x = body->pos[0] - prop->centre.x;
            prop->pos.y = body->pos[1] - prop->centre.y;
            prop->pos.z = body->pos[2] - prop->centre.z;
            sub_167780(prop);
            sub_16CA00(body, 0.0f);
        }
        if (!still)
            sub_167880(prop->body);
    } else
        *p += 34;
}

/* send an event about an entity we own; the host announces it, a client asks for it */
static int netSendOwned(Prop *entity, int hostType, int clientType, void *packet, int size, int reliable)
{
    if (netIsActive() && netOwnsEntity(entity)) {
        if (netIsHost())
            netSendToAll(dword_774028, hostType, packet, size, reliable);
        else
            netSendToAll(dword_774028, clientType, packet, size, reliable);
        return 1;
    }
    return 0;
}

/* a machine has left, or is thrown out: its players leave the match */
void sub_35BEF0(NetClient *client, int reason)
{
    int i, j;
    int host = client->index == dword_774040.client;

    if (!(dword_774180[client->index].flags & 1) || dword_76B1BC)
        return;
    dword_76B1BC = 1;
    sub_352B80(client->index);
    if (netIsHost() && dword_76B1A4 != 18)
        sub_359220(client, reason);
    dword_774180[client->index].state = 9;
    sub_359E30(0, 0, client->index);
    sub_359E30(1, 0, client->index);
    if (!(dword_774180[client->index].flags & 1)) {
        dword_76B1BC = 0;
        return;
    }
    FIELD(DropClient, off_541CD4, 0x18)(client->unk004);
    for (i = 0; i < client->numPlayers; i++) {
        NetPlayer *player = client->players[i];

        if (sub_352880() && (dword_774180[client->index].flags & 2)) {
            sub_2FF10(player->index);
            sub_35E300(player->index);
        }
    }
    for (i = 0; i < client->numPlayers; i++) {
        NetPlayer *player = client->players[i];

        if ((sub_356DE0() || netIsHost()) && (dword_774180[client->index].flags & 2)) {
            if (sub_356DE0() && sub_64CE0()) {
                char text[128];

                for (j = 0; j < sub_1CDAE0(); j++) {
                    sub_3D7F0(text, sub_3D7B0(7218), "s", player->player->info->name);
                    sub_12D350(j, 2, text, 0.0f);
                }
                if (dword_7B0C7C && dword_7DE30C != 2 && dword_76B1A4 == 15) {
                    Player *own = &g_players[player->index];
                    Chr *chr = own->prop->chr;

                    if (own->state != 16) {
                        Damage hit;

                        sub_B91F0(&hit);
                        hit.target = own->prop;
                        dword_76B174 = 1;
                        sub_BABA0(&hit);
                        dword_76B174 = 0;
                    }
                    for (j = 0; j < 16; j++)
                        if (sub_3568C0(j) && g_chrs[j].team != chr->team) {
                            g_chrs[j].unkA50 += g_chrs[j].kills[chr->index];
                            g_chrs[j].kills[chr->index] = 0;
                        }
                    sub_11D8F0(&chr->fx);
                    chr->score = 0;
                    chr->unkA64 = 0;
                    chr->rank = 0;
                    chr->time = 0;
                    chr->lives = 0;
                    memset(chr->kills, 0, sizeof(chr->kills) + sizeof(chr->unkA50));
                    sub_15BCC0(own->prop);
                    own->prop->flags &= ~1;
                    own->prop->flags &= ~0x60;
                }
            }
            if (sub_352880() && netIsHost())
                sub_35E5F0(!(player->flags & 4));
        }
        if (player)
            sub_3561D0(player);
    }
    memset(client->unk2FA, 0, sizeof(client->unk2FA));
    memset(client->unk2FC, 0, sizeof(client->unk2FC));
    sub_355F60(client);
    for (i = 0; i < 16; i++)
        sub_3568C0(i);
    if (!sub_352880()) {
        if (sub_356DE0()) {
            if (host)
                sub_65420();
        } else if (host && dword_76B1A4 != 18) {
            sub_356BB0("d:/build/game/net/networkGame.c", 4668, 1);
        }
    }
    dword_76B1BC = 0;
    if (sub_352880() && host && dword_76B1A4 != 18 && dword_79094C > 100) {
        sub_356BB0("d:/build/game/net/networkGame.c", 4676, 1);
        dword_76B1B8 = 1;
    }
}

void sub_35C3D0(NetClient *client)
{
    int i, lowest;

    dword_774180[client->index].state = 6;
    if (netIsHost()) {
        if (dword_76B19C)
            sub_357B80(client);
        sub_358FE0(client);
        if (byte_7DE456 == 5 || byte_7DE456 == 6)
            sub_359970(client, 0);
        if (byte_7DE456 == 9 || byte_7DE456 == 7) {
            lowest = sub_359910(client);
            for (i = 0; i < client->numPlayers; i++) {
                Prop *entity = g_players[client->players[i]->index].prop;
                if (entity) {
                    Chr *actor = entity->chr;
                    actor->score = lowest;
                    if (lowest <= 0)
                        actor->unkA64 = dword_4E8CEC * 3;
                }
            }
        }
        if (dword_79094C == 100)
            sub_359810(client);
    }
}

void sub_35C4B0(NetClient *client, unsigned char *p)
{
    int i;
    int count = readByte(&p);

    for (i = 0; i < count; i++)
        sub_358BF0(&p);
}

int sub_35C4E0(int slot, float amount, Prop *entity)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;

    if (!netIsActive())
        return 1;
    if (dword_76B188) {
        if (netIsHost()) {
            *p++ = slot;
            writeFloat(&p, amount);
            netWriteEntity(&p, entity);
            sub_353990(dword_774028, 23, packet, p - packet, 1, 1);
        }
        return 1;
    }
    *p++ = slot;
    writeFloat(&p, amount);
    netWriteEntity(&p, entity);
    return netSendOwned(entity, 23, 23, packet, p - packet, 1);
}

int sub_35C5F0(int slot)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;

    if (!netIsActive())
        return 1;
    if (dword_76B17C) {
        if (netIsHost()) {
            *p++ = slot;
            sub_353990(dword_774028, 24, packet, p - packet, 1, 1);
        }
        return 1;
    }
    *p++ = slot;
    return netSendOwned(g_chrs[slot].prop, 24, 24, packet, p - packet, 1);
}

int sub_35C690(int slot, int value)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;

    if (!netIsActive())
        return 1;
    if (dword_76B160) {
        if (netIsHost()) {
            *p++ = slot;
            *(short *)p = value;
            p += 2;
            sub_353990(dword_774028, 36, packet, p - packet, 1, 1);
        }
        return 1;
    }
    *p++ = slot;
    *(short *)p = value;
    p += 2;
    return netSendOwned(g_chrs[slot].prop, 36, 36, packet, p - packet, 1);
}

void sub_35C740(unsigned char *p)
{
    int slot = readByte(&p);
    int value = readShort(&p);

    dword_76B160 = 1;
    if (g_players[slot].controller < 0) {
        sub_2B6630(slot, value);
        if (netIsHost())
            sub_35C690(slot, value);
    }
    dword_76B160 = 0;
}

int sub_35C7A0(Prop *entity, int value)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;
    int slot;

    if (netIsActive()) {
        if (!entity->chr)
            return 0;
        slot = entity->chr->index;
        if (dword_76B18C) {
            if (netIsHost()) {
                *p++ = slot;
                *(short *)p = value;
                p += 2;
                sub_353990(dword_774028, 35, packet, p - packet, 1, 1);
            }
            return 1;
        }
        *p++ = slot;
        *(short *)p = value;
        p += 2;
        return netSendOwned(g_chrs[slot].prop, 35, 35, packet, p - packet, 1);
    }
    return 1;
}

static int isUnsharedModel(Prop *prop)
{
    int model = (unsigned short)prop->modelNum;

    return model >= 20 && model <= 22;
}

static __inline int isUnshared(Prop *prop)
{
    return prop && isUnsharedModel(prop);
}

int sub_35C870(Damage *damage)
{
    unsigned char packet[256];
    unsigned char flags;
    unsigned char *p = packet + 4;
    Prop *owner;
    if (netIsActive()) {
        owner = damage->attacker;
        flags = 0;
        if (dword_76B170)
            return 1;
        if (isUnshared(damage->target) || isUnshared(owner))
            return 0;
        if (!sub_3593D0(damage->target))
            return 0;
        if (owner && owner->kind == 0x200) {
            if (!netOwnsEntity(damage->target))
                return 0;
            owner = damage->target;
        }
        if (!netOwnsEntity(owner))
            return 0;
        if (damage->type == 21)
            return damage->target->kind == 8;
        if (damage->weapon && damage->weapon == damage->attacker)
            flags = 2;
        if (damage->attacker && sub_3593D0(damage->attacker))
            flags |= 4;
        if (damage->position)
            flags |= 8;
        if (damage->direction)
            flags |= 0x10;
        if (damage->weapon && damage->weapon != damage->attacker && sub_3593D0(damage->weapon))
            flags |= 0x20;
        if (damage->unk24 != -1)
            flags |= 0x40;
        *p++ = flags;
        netWriteEntity(&p, damage->target);
        if (flags & 4)
            netWriteEntity(&p, damage->attacker);
        writeFloat(&p, damage->amount);
        *p++ = damage->type;
        *p++ = damage->unk14;
        if (flags & 8) {
            writeFloat(&p, damage->position->x);
            writeFloat(&p, damage->position->y);
            writeFloat(&p, damage->position->z);
        }
        if (flags & 0x10) {
            writeFloat(&p, damage->direction->x);
            writeFloat(&p, damage->direction->y);
            writeFloat(&p, damage->direction->z);
        }
        if (flags & 0x20)
            netWriteEntity(&p, damage->weapon);
        if (flags & 0x40)
            *p++ = damage->unk24;
        writeFloat(&p, damage->unk34);
        *p++ = damage->unk40;
        *p++ = sub_D6A80();
        *(short *)p = damage->target->life;
        p += 2;
        return netSendOwned(owner, 16, 17, packet, p - packet, 1);
    }
    return 1;
}

int sub_35CB80(unsigned char *object, Prop *entity)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;

    int result = netIsActive();

    if (result) {
        if (*(Chr **)(object + 0x104))
            *p++ = (*(Chr **)(object + 0x104))->index;
        else
            *p++ = -1;
        *p++ = object[0];
        writeFloat(&p, *(float *)(object + 0x98));
        result = netSendOwned(entity, 26, 26, packet, p - packet, 1);
    }
    return result;
}

/* announce a hit whose random numbers start from `seed` */
int sub_35CC10(Damage *damage, int seed)
{
    unsigned char packet[256];
    unsigned char *p;
    unsigned char flags;
    Prop *owner;

    if (netIsActive()) {
        owner = damage->attacker;
        flags = 0;
        if (dword_76B174)
            return 1;
        if (damage->type == 21 && damage->target->kind == 8) {
            if (g_players[damage->target->chr->index].controller >= 0)
                owner = damage->target;
            else
                return 0;
        }
        if (owner && owner->kind == 0x200) {
            if (!netOwnsEntity(damage->target))
                return 0;
            owner = damage->target;
        }
        if (damage->attacker)
            flags = 1;
        if (damage->position)
            flags |= 2;
        if (damage->direction)
            flags |= 4;
        if (damage->weapon) {
            if (damage->weapon->kind == 8 && damage->type != 21)
                owner = damage->weapon;
            flags |= 8;
        }
        p = packet + 4;
        *p++ = flags;
        netWriteEntity(&p, damage->target);
        if (flags & 1)
            netWriteEntity(&p, damage->attacker);
        *p++ = damage->type;
        if (flags & 2) {
            writeFloat(&p, damage->position->x);
            writeFloat(&p, damage->position->y);
            writeFloat(&p, damage->position->z);
        }
        if (flags & 4) {
            writeFloat(&p, damage->direction->x);
            writeFloat(&p, damage->direction->y);
            writeFloat(&p, damage->direction->z);
        }
        if (flags & 8)
            netWriteEntity(&p, damage->weapon);
        writeFloat(&p, damage->unk34);
        *p++ = damage->unk48;
        *p++ = damage->unk40;
        *(short *)p = seed;
        p += 2;
        return netSendOwned(owner, 18, 19, packet, p - packet, 1);
    }
    return 1;
}

/* message 28 or 29 about a player (0xD50E0) */
int sub_35CE80(Player *player)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;

    if (netIsActive()) {
        unsigned int seed = syncRand();
        int slot = player->num;
        int team = unk_777240[slot].team;
        unsigned char ask = 0;
        if (dword_76B180)
            return 1;
        if (!(unk_777240[slot].flags & 2))
            ask = 1;
        randSeed(seed);
        *p++ = ask;
        *p++ = player->num;
        *p++ = team;
        if (ask & 1)
            return netSendOwned(player->prop, 28, 29, packet, p - packet, 1);
        *(short *)p = player->prop->life;
        p += 2;
        *(short *)p = player->prop->chr->node;
        p += 2;
        *(int *)p = seed;
        p += 4;
        memset(&unk_777240[slot].pad, 0, sizeof(NetPad));
        return netSendOwned(player->prop, 28, 29, packet, p - packet, 1);
    }
    return 1;
}

/* message 30 or 31 about a character */
int sub_35CF80(Chr *chr)
{
    unsigned char packet[256];
    unsigned char *p = packet + 4;

    if (netIsActive()) {
        unsigned int seed = syncRand();
        if (dword_76B168)
            return 1;
        randSeed(seed);
        *p++ = chr->index;
        *(short *)p = chr->prop->life;
        p += 2;
        *(int *)p = seed;
        p += 4;
        return netSendOwned(chr->prop, 30, 31, packet, p - packet, 1);
    }
    return 1;
}

/* message 20 or 21: somebody takes a pick-up; only the host may send it for kinds 1 and 32 */
int sub_35D010(Prop *item, Prop *user)
{
    unsigned char packet[256];
    unsigned char *p;

    if (netIsActive()) {
        Pickup *pickup = item->pickup;
        p = packet + 4;
        if (dword_76B16C)
            return 1;
        netWriteEntity(&p, item);
        netWriteEntity(&p, user);
        *(short *)p = pickup->unk9C;
        p += 2;
        *(short *)p = pickup->kind;
        p += 2;
        *(short *)p = pickup->unk08;
        p += 2;
        *(short *)p = pickup->unk10;
        p += 2;
        *p++ = pickup->team;
        *p++ = pickup->type;
        *(short *)p = pickup->unk44;
        p += 2;
        *p++ = pickup->unk40;
        *(short *)p = pickup->unk4C;
        p += 2;
        *p++ = pickup->unk48;
        if (pickup->kind == 32 || pickup->kind == 1) {
            if (netIsHost()) {
                sub_353990(dword_774028, 20, packet, p - packet, 1, 1);
                return 1;
            }
            return 0;
        }
        return netSendOwned(user, 20, 21, packet, p - packet, 1);
    }
    return 1;
}

/* the host drops a client, or us */
void sub_35DA10(NetClient *from, unsigned char *p)
{
    int client, reason;

    if (from == &dword_774180[dword_774040.client]) {
        client = p[0];
        reason = p[1];
        if (client == dword_774028->index) {
            dword_76B1B8 = 1;
            byte_76B15C = reason;
            if (reason == 2) {
                sub_35EAF0();
                sub_35EC20(0, 143, 1);
                sub_35ECC0();
            }
            if (dword_7DE30C == 4 || dword_7DE30C == 5 || dword_7DE30C == 7 || dword_7DE30C == 6 || dword_7DE30C == 8) {
                sub_65420();
                sub_1CC130();
            } else {
                sub_356BB0("d:/build/game/net/networkGame.c", 4453, 1);
                sub_1CC130();
            }
        } else
            sub_35BEF0(&dword_774180[client], 0);
        dword_774180[client].sendSeq = 1;
        dword_774180[client].unk009 = 0;
    }
}

/* message 21 or 22: somebody takes a pick-up. When it is not there it is made again from the message, but the kind of that Prop stays 0,
   so it is never taken and the function returns 0, as in the original */
int sub_35AFE0(NetClient *client, unsigned char *p, int type, int size)
{
    Prop *item = netReadEntity(&p, 0);
    Prop *user = netReadEntity(&p, 0);
    Pickup pickup;
    Prop prop;

    if (item && user) {
        memset(&pickup, 0, sizeof(pickup));
        memset(&prop, 0, sizeof(prop));
        pickup.unk9C = readShort(&p);
        pickup.kind = readShort(&p);
        pickup.unk08 = readShort(&p);
        pickup.unk10 = readShort(&p);
        pickup.team = readByte(&p);
        pickup.type = readByte(&p);
        pickup.unk44 = readShort(&p);
        pickup.unk40 = readByte(&p);
        pickup.unk4C = readShort(&p);
        pickup.unk48 = readByte(&p);
        if (pickup.kind != 32 && pickup.kind != 1) {
            if (item->kind == 0x40) {
                if (item->pickup->kind != pickup.kind) {
                    prop.pickup = &pickup;
                    item = &prop;
                    pickup.unk08 = -1;
                }
            } else {
                prop.pickup = &pickup;
                item = &prop;
                pickup.unk08 = -1;
            }
        }
        if (item->kind == 0x40) {
            dword_76B16C = 1;
            sub_C1360(item, user);
            dword_76B16C = 0;
            return type == 21;
        }
    }
    return 0;
}

/* the sticks of each player as they were sent last */
typedef struct SentSticks { int sent; int stick[4]; } SentSticks;
extern SentSticks dword_7785A0[16];
void  padSetAxis(int player, int axis, unsigned char value);
int   sub_B4B60(Prop *p, Player *player);
void  sub_17CE00(struct Vehicle *v, Prop *rider, int n);

/* -360 to 360 degrees in 16 bits */
static __forceinline void writeAngle(unsigned char **p, float angle)
{
    if (angle >= 360.0f)
        angle -= 360.0f;
    if (angle <= -360.0f)
        angle += 360.0f;
    *(unsigned short *)*p = (unsigned short)((angle * 0.0027777778f) * 32767.0f);
    *p += 2;
}

static __forceinline int highestBit(unsigned int bits)
{
    int i, result = 0;

    for (i = 0; i < 16; i++)
        if (bits & (1 << i))
            result = i;
    return result;
}

/* the state of one of our players in message 13 */
void sub_35B5D0(unsigned char **out, NetPlayer *player)
{
    Player *own = &g_players[player->index];
    unsigned char *p = *out;
    unsigned char *first;
    int flags = player->index;          /* and what follows: 0x80 a state, 0x20 and 0x40 an entity, 0x10 two axes */
    Chr *chr = own->prop->chr;

    first = p++;
    *(short *)p = own->prop->life;
    p += 2;
    if (player->padChanged) {
        unsigned char bits;
        Prop *held;

        *(NetPad *)p = player->pad;
        p += sizeof(NetPad);
        dword_7785A0[player->index].sent = 1;
        dword_7785A0[player->index].stick[0] = player->pad.sticks[0];
        dword_7785A0[player->index].stick[1] = player->pad.sticks[1];
        dword_7785A0[player->index].stick[2] = player->pad.sticks[2];
        dword_7785A0[player->index].stick[3] = player->pad.sticks[3];
        flags |= 0x80;
        writeFullFloat(&p, own->unk0A8);
        writeFullFloat(&p, own->unk0AC);
        writeFullFloat(&p, own->unk0B0);
        writeAngle(&p, own->yaw);
        writeAngle(&p, own->pitch);
        *p++ = highestBit(own->state);
        if ((g_gameFlags & 1) && !(player->flags & 2))
            *p++ = 0;
        else
            *p++ = player->team;
        if (own->state == 2 && own->prop->health > 0.0f && dword_7DE30C != 6)
            own->prop->flags |= 0x61;
        bits = 0;
        if (own->flags & 0x10)
            bits = 1;
        if (own->flags & 0x20)
            bits |= 2;
        if (own->prop->flags & 1)
            bits |= 4;
        if (own->prop->flags & 0x60)
            bits |= 8;
        if (own->controller >= 0 && sub_2E4B80(own->controller))
            bits |= 0x10;
        if (player->flags & 2)
            bits |= 0x20;
        *p++ = bits;
        if (own->state == 0x20 || own->state == 0x40) {
            flags |= 0x20;
            netWriteEntity(&p, chr->unkC14);
        }
        if (own->state == 0x400 || own->state == 0x1000) {
            *p++ = padGetAxis(own->num, 5);
            *p++ = padGetAxis(own->num, 6);
            flags |= 0x10;
        }
        if (own->state == 0x400 && (held = entityFromId(&chr->unkC08)) != 0) {
            flags |= 0x40;
            netWriteEntity(&p, held);
            *p++ = chr->unkC0C;
        }
        *p++ = own->unkF54;
        *p++ = chr->unk094;
        player->padTime = dword_7DE318;
    }
    *first = flags;
    *out = p;
}

extern int dword_7A20C4;

/* message 13: our players and the physics objects this machine decides about */
void sub_35BD70(void)
{
    unsigned char packet[256];
    unsigned char players = 0, objects = 0;
    unsigned char *p;

    if (dword_7DE30C == 7 || dword_7DE30C == 5 || dword_7DE30C == 6 || dword_7DE30C == 4) {
        unsigned char *count;
        int i;

        sub_3588D0(dword_774028);
        packet[4] = dword_774028->flags;
        p = packet + 6;
        for (i = 0; i < sub_1CDAE0(); i++) {
            sub_35B5D0(&p, dword_774028->players[i]);
            players++;
        }
        count = p++;
        if (dword_7A20C4) {
            PlacedProp *item;

            for (item = dword_7A20C0; item; item = item->next)
                if (sub_177CE0(item)) {
                    sub_35B990(&p, item->prop);
                    objects++;
                }
        }
        if (players > 0 || objects > 0) {
            packet[5] = players;
            *count = objects;
            sub_353990(dword_774028, 13, packet, p - packet, 0, 1);
        }
        sub_35A2F0();
    }
}

static __forceinline float readAngle(unsigned char **p)
{
    return ((short)readShort(p) * 3.0518509e-05f) * 360.0f;
}

/* comes back into the game, or goes to another state in which it is not (0x800) */
static __forceinline void comeBack(Player *own, int state)
{
    Chr *chr = own->prop ? own->prop->chr : 0;

    if (own->state == 0x400)
        sub_176960(own->prop);
    own->state = state;
    S32(own, 0x11C) = 0;
    own->unk1504 = 0x7FFFFFFF;
    chr->flags24 = 1;
    chr->fx.flags &= ~0x40000;
    sub_3586A0(own);
}

#define GOES(from, into) (own->state == (from) && state == (into))

/* the state of one player in message 13, as sub_35B5D0 wrote it. The first life number that arrives is taken over */
static void sub_35D150(unsigned char **p)
{
    unsigned char flags = readByte(p);
    unsigned char slot = flags & 0xF;
    Player *own = &g_players[slot];
    NetPlayer *player;
    Chr *chr;
    int life;

    if (!own->prop)
        return;
    chr = own->prop->chr;
    life = readShort(p);
    player = &unk_777240[slot];
    if (own->prop->life == -1)
        own->prop->life = life;
    if (life != own->prop->life) {
        if (flags & 0x80)
            *p += 27;
        if (flags & 0x20)
            *p += 5;
        if (flags & 0x40)
            *p += 3;
        if (flags & 0x10)
            *p += 2;
        if (netIsHost() && life < own->prop->life) {
            Damage hit;

            sub_B91F0(&hit);
            hit.target = own->prop;
            hit.weapon = 0;
            hit.unk48 = 0;
            sub_35CC10(&hit, life);
            return;
        }
        if (life >= own->prop->life)
            own->prop->life = life;
        return;
    }
    if (player->unk108 == -1 && player->client)
        sub_35C3D0(player->client);
    if (!dword_76B190 && !netIsHost())
        player->unk108 = -2;
    else
        player->unk108 = dword_7DE318;
    if (flags & 0x80) {
        Vec3 pos;
        float pitch, yaw;
        unsigned short state;
        unsigned char bits;
        int old;

        player->padChanged = 1;
        sub_43AF0(player->unk044, *p, 6);
        *p += 6;
        player->unk110 = dword_7DE318;
        pos.x = readFullFloat(p);
        pos.y = readFullFloat(p);
        pos.z = readFullFloat(p);
        yaw = readAngle(p);
        pitch = readAngle(p);
        state = 1 << readByte(p);
        chr->team = readByte(p);
        chr->colour = dword_4D1E38[chr->team - 1].colour;
        byte_7DE424[chr->index] = chr->team;
        unk_777240[own->num].team = chr->team;
        if (own->state == 0x10 && state != 0x10) {
            if ((own->prop->flags & 1) && (own->prop->room & 0xFFFF))
                sub_B3630(own->prop);
            sub_B2D20(own->prop);
        }
        own->unk0A8 = pos.x;
        own->unk0AC = pos.y;
        own->unk0B0 = pos.z;
        own->prop->pos.x = own->unk0A8;
        own->prop->pos.y = own->unk0AC;
        own->prop->pos.z = own->unk0B0;
        chr->floorHeight = own->unk0AC;
        own->yaw = yaw;
        own->pitch = pitch;
        if (GOES(4, 2) || GOES(0x10, 0x400) || GOES(0x10, 0x20) || GOES(0x10, 0x40) || GOES(0x400, 2) || GOES(2, 0x400)
            || GOES(0x1000, 2) || GOES(2, 0x1000) || GOES(0x10, 2)) {
            comeBack(own, 2);
        } else if (GOES(0x10, 0x800)) {
            comeBack(own, 0x800);
        }
        bits = readByte(p);
        if (bits & 1)
            own->flags |= 0x10;
        else
            own->flags &= ~0x10;
        if (bits & 2)
            own->flags |= 0x20;
        else
            own->flags &= ~0x20;
        if (bits & 4)
            own->prop->flags |= 1;
        else
            own->prop->flags &= ~1;
        if (bits & 8)
            own->prop->flags |= 0x60;
        else
            own->prop->flags &= ~0x60;
        if (bits & 0x10)
            own->flags |= 0x2000;
        else
            own->flags &= ~0x2000;
        old = unk_777240[own->num].flags & 2;
        if (bits & 0x20)
            unk_777240[own->num].flags |= 2;
        else
            unk_777240[own->num].flags &= ~2;
        if (!(unk_777240[own->num].flags & 2) && old)
            own->unk1504 = 0x7FFFFFFF;
        if (state == 0x10) {
            if (own->state == 0x400)
                sub_176960(own->prop);
            own->state = 0x10;
            if (netIsHost() && dword_7DE318 - player->unk114 > dword_4E8CEC * 1.5f) {
                sub_35A090(own);
                player->unk114 = dword_7DE318;
            }
        } else if (state == 0x20 || state == 0x40) {
            Prop *held = netReadEntity(p, 1);

            if (held) {
                if (held->chr->unk010 == 5)
                    sub_B4B60(held, own);
                else if (FIELD(Prop *, held->chr, 0xD8) && FIELD(Prop *, held->chr, 0xD8) != own->prop)
                    sub_358640(unk_777240[own->num].client, own->num, 2);
            } else
                sub_358640(unk_777240[own->num].client, own->num, 2);
        }
        if (flags & 0x10) {
            unsigned char x = readByte(p);
            unsigned char y = readByte(p);

            padSetAxis(own->num, 5, x);
            padSetAxis(own->num, 6, y);
        }
        if (flags & 0x40) {
            Prop *rider = own->prop;
            Prop *vehicle = netReadEntity(p, 1);
            unsigned char seat = readByte(p);

            if (vehicle && rider && vehicle->kind == 0x400000)
                sub_17CE00(vehicle->data, rider, seat);
        }
        own->unkF54 = readByte(p);
        own->prop->roomNum = own->unkF54;
        chr->unk094 = readByte(p);
        chr->unk54C[chr->unk094] = 1;
    } else {
        player->padChanged = 0;
    }
    sub_9FBE0(own->prop);
}

/* message 13: players and physics objects of another machine, written by sub_35BD70 */
void sub_35D980(NetClient *client, unsigned char *p)
{
    unsigned char flags = readByte(&p);
    unsigned char players = readByte(&p);
    int i, objects;

    if (flags & 0x10)
        client->flags |= 0x10;
    else
        client->flags &= ~0x10;
    if (flags & 0x20)
        client->flags |= 0x20;
    else
        client->flags &= ~0x20;
    for (i = 0; i < players; i++)
        sub_35D150(&p);
    objects = readByte(&p);
    if (objects <= dword_7A20C4)
        for (i = 0; i < objects; i++)
            sub_35BB10(&p);
}

/* message 14: the state of the match, of the clients, physics objects and players, from the host */
void sub_35D7A0(unsigned char *p)
{
    int i;

    if (dword_76B1A4 == 15) {
        unsigned char players = readByte(&p);
        unsigned char objects;

        dword_76B1A0 = readByte(&p);
        dword_774040.numPlayers = readByte(&p);
        objects = readByte(&p);
        for (i = 0; i < MAX_CLIENTS; i++)
            if (i != dword_774028->index) {
                unsigned char flags = readByte(&p);

                if (flags & 0x10)
                    dword_774180[i].flags |= 0x10;
                else
                    dword_774180[i].flags &= ~0x10;
                if (flags & 0x20)
                    dword_774180[i].flags |= 0x20;
                else
                    dword_774180[i].flags &= ~0x20;
            }
        if (objects > 0) {
            int count = readByte(&p);

            if (count <= dword_7A20C4) {
                for (i = 0; i < count; i++)
                    sub_35BB10(&p);
            } else {
                for (i = 0; i < count; i++)
                    p += 37;
            }
        }
        for (i = 0; i < players; i++)
            sub_35D150(&p);
        switch (dword_7DE30C) {
        case 4:
        case 6:
            if (netIsClient() && dword_76B1A0 == 2) {
                sub_2EC250();
                gameSetMode(8);
            }
        }
    } else {
        dword_76B1A0 = p[1];
    }
}

/* the host tells every machine in the match message 14, in several packets when one is full */
void sub_35DB60(void)
{
    unsigned char packet[256];
    unsigned char *p, *players;
    unsigned char count, objects;
    int i, j, k;

    for (i = 0; i < MAX_CLIENTS; i++)
        sub_3588D0(&dword_774180[i]);
    if (dword_6B7AA8 && dword_7DE30C > 8)
        dword_76B1A0 = 0;
    else if (dword_7DE30C == 8)
        dword_76B1A0 = 2;
    else if (dword_76B1A0 == 1 || dword_7DE30C == 7 || (dword_7DE30C == 6 && (g_gameFlags & 1)))
        dword_76B1A0 = 1;
    for (i = 0; i < MAX_CLIENTS; i++) {
        NetClient *client = &dword_774180[i];

        if ((client->flags & 1) && client != dword_774028
            && (client->state == 5 || client->state == 6 || client->state == 7 || client->state == 8)) {
            count = 0;
            packet[5] = dword_76B1A0;
            packet[6] = dword_774040.numPlayers;
            p = packet + 8;
            for (j = 0; j < MAX_CLIENTS; j++)
                if (j != i)
                    *p++ = dword_774180[j].flags;
            players = p;
            objects = dword_7A20C4;
            if (objects > 0) {
                PlacedProp *item = dword_7A20C0;
                unsigned char *q = p;

                *q++ = objects;
                for (; item; item = item->next)
                    if (item->prop)
                        sub_35B990(&q, item->prop);
                p = q;
            }
            for (j = 0; j < MAX_CLIENTS; j++) {
                NetClient *other = &dword_774180[j];

                if (j != i && (other->flags & 1)) {
                    for (k = 0; k < other->numPlayers; k++)
                        if (other->players[k]) {
                            sub_35B5D0(&p, other->players[k]);
                            count++;
                            if (p - packet > 205) {
                                packet[4] = count;
                                packet[5] = dword_76B1A0;
                                packet[7] = objects;
                                netSendPacket(client, 14, packet, p - packet, 0, 1);
                                count = 0;
                                objects = 0;
                                p = players;
                            }
                        }
                }
            }
            if (count > 0 || objects > 0) {
                packet[7] = objects;
                packet[5] = dword_76B1A0;
                packet[4] = count;
                netSendPacket(client, 14, packet, p - packet, 0, 1);
            }
        }
    }
    sub_359550();
    sub_35A2F0();
}
