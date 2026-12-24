#include "online.h"
#include "net.h"
#include "system.h"
#include "actors.h"
#include "game.h"
#include "netcalls.h"

typedef int (*SendVoice)(int client, void *data, int size);    /* entry 0x68 of a NetDriver */

extern int dword_76B1C8[16];            /* clients that hear each channel, one bit per client */


void sub_35DAF0(int slot, int reason)
{
    sub_35BEF0(unk_777240[slot].client, reason);
}


/* message 28 or 29 without flag 2 of the player, which is put back */
void sub_35DB10(Player *player)
{
    int flag = unk_777240[player->num].flags & 2;

    unk_777240[player->num].flags &= ~2;
    sub_35CE80(player);
    if (flag)
        unk_777240[player->num].flags |= 2;
}

void sub_35DE00(void)
{
    dword_76B1C0 = 1;
}

int sub_35DE10(void)
{
    dword_76B1C0 = 2;
    return 1;
}

void sub_35DE20(void)
{
    dword_76B1C4 = 1;
}

int sub_35DE30(void)
{
    dword_76B1C4 = 2;
    return 1;
}

void sub_35DE40(void)
{
    dword_76B1C4 = 0;
}

int sub_35DE50(void)
{
    dword_76B1C0 = 0;
    return 1;
}

int sub_35DE60(void)
{
    return 1;
}

int sub_35DE70(void)
{
    return 0;
}

/* first client other than the given one, else ourselves */
int sub_35DE80(int except)
{
    int i;

    for (i = 0; i < MAX_CLIENTS; i++)
        if (i != except && (dword_774180[i].flags & 1))
            return i;
    return dword_774028->index;
}

void sub_35DEB0(int value)
{
    dword_76B208 = value;
}

void sub_35DEC0(int channel)
{
    int i;

    if (channel == -1) {
        for (i = 0; i < 16; i++)
            dword_76B1C8[i] = 0;
    } else
        dword_76B1C8[channel] = 0;
}

/* which clients hear which channel; everybody hears everything except in team games during the match */
void sub_35DF30(void)
{
    int i, j, k;

    switch (dword_76B208) {
    case 2:
        if (dword_7DE30C == 7 && dword_79094C != 101 && byte_7DE455 == 3) {
            for (i = 0; i < 4; i++) {
                Player *player = &g_players[sub_356800(i)];
                int team = player->prop->chr->team;
                for (j = 0; j < MAX_CLIENTS; j++) {
                    NetClient *client = &dword_774180[j];
                    if (dword_774180[j].flags & 2) {
                        for (k = 0; k < client->numPlayers; k++) {
                            if (team == g_players[client->players[k]->index].prop->chr->team) {
                                dword_76B1C8[i] |= 1 << j;
                                break;
                            }
                        }
                    }
                }
            }
        } else {
            for (i = 0; i < 16; i++)
                for (j = 0; j < MAX_CLIENTS; j++)
                    dword_76B1C8[i] |= 1 << j;
        }
        break;
    case 0:
        for (i = 0; i < 16; i++)
            for (j = 0; j < MAX_CLIENTS; j++)
                dword_76B1C8[i] |= 1 << j;
        break;
    }
}

/* send voice of a channel to the clients that should hear it */
void sub_35E0A0(int channel, void *data, int size)
{
    int i;

    for (i = 0; i < 4; i++)
        sub_35DEC0(i);
    sub_35DF30();
    for (i = 0; i < MAX_CLIENTS; i++) {
        if ((dword_774180[i].flags & 2) && dword_774180[i].index != dword_774028->index) {
            NetPlayer *player = dword_774180[i].players[0];

            if (player && !sub_2FA00(0, sub_35E220(player->index), netPlayerName(player->index))
                && (dword_76B1C8[channel] & (1 << i)))
                FIELD(SendVoice, off_541CD4, 0x68)(i, data, size);
        }
    }
}
