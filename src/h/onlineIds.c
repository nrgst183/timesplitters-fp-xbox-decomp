#include "online.h"

void sub_35E150(void)
{
    sub_376A0();
    memset(dword_76B250, 0, sizeof(dword_76B250));
    memset(dword_76B210, 0, sizeof(dword_76B210));
    memset(dword_76B2B0, 0, sizeof(dword_76B2B0));
    dword_76BBB0 = 0;
}

void sub_35E190(void)
{
    memset(dword_76B2B0, 0, sizeof(dword_76B2B0));
}

OnlineFriend *sub_35E1B0(int index)
{
    if (dword_76B2B0[index].valid)
        return &dword_76B2B0[index];
    return 0;
}

void sub_35E1D0(int client, OnlineId *id)
{
    dword_76BA30[client] = *id;
    dword_76B210[client] = 1;
}

OnlineId *sub_35E220(int client)
{
    if (dword_76B210[client])
        return &dword_76BA30[client];
    return 0;
}

OnlineId *sub_35E240(int player)
{
    return &dword_76B250[player];
}

void sub_35E250(int player, OnlineId *id)
{
    dword_76B250[player] = *id;
    dword_76BBB0 = 1;
}

int sub_35E290(void)
{
    return dword_76BBB0 != 0;
}

/* is somebody with this account in the match? */
int sub_35E2A0(Xuid *xuid)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (dword_76B210[i]) {
            OnlineId *id = &dword_76BA30[i];
            if (id && (unk_777240[i].flags & 1) && id->unk00[0] == xuid->lo && id->unk00[1] == xuid->hi)
                return 1;
        }
    }
    return 0;
}

/* remembers a player who leaves: to the front of the last sixteen */
void sub_35E300(int client)
{
    OnlineId *id = sub_35E220(client);
    OnlineFriend found;
    int i;

    dword_76B210[client] = 0;
    for (i = 0; i < 16; i++) {
        OnlineFriend *f = &dword_76B2B0[i];

        if (f->id.unk00[0] == id->unk00[0] && f->id.unk00[1] == id->unk00[1] && !strcmp(dword_76B2B0[i].text, netPlayerLabel(client))) {
            if (i != 0) {
                found = *f;
                if (i != 15)
                    memmove(&dword_76B2B0[i], &dword_76B2B0[i + 1], (15 - i) * sizeof(OnlineFriend));
                memmove(&dword_76B2B0[1], &dword_76B2B0[0], i * sizeof(OnlineFriend));
                dword_76B2B0[0] = found;
            }
            return;
        }
    }
    memmove(&dword_76B2B0[1], &dword_76B2B0[0], 15 * sizeof(OnlineFriend));
    memset(&dword_76B2B0[0], 0, sizeof(OnlineFriend));
    strncpy(dword_76B2B0[0].name, netPlayerName(client), 50);
    dword_76B2B0[0].id = *id;
    strncpy(dword_76B2B0[0].text, netPlayerLabel(client), 42);
    dword_76B2B0[0].flags = 0;
    if (unk_777240[client].guest > 0) {
        OnlineId *own = &dword_76BA30[client];

        dword_76B2B0[0].id = *own;
        dword_76B2B0[0].flags = 1;
    }
}
