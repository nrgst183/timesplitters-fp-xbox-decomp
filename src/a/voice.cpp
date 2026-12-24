/* 0x02F920-0x03020F: talking to the players of a match */
#include <string.h>
#include "voice.h"

extern "C" {
#include "net.h"
#include "accounts.h"

int  padGetMapping(int player);
int  padFindPlayer(int pad);
int  sub_27030(void);
int  sub_37400(int a);
void sub_3AAC0(int a);
void sub_3AC50(int player, OnlineId id, char *name);
void sub_35DEB0(int value);
void sub_35E0A0(int channel, void *data, int size);
char *netPlayerName(int client);
int  sub_35E290(void);
char *sub_353760(int client);
int  sub_356080(int client);
void sub_352970(void);
void sub_2FC90(void);
extern int dword_4E7944;                        /* since the last call (guess) */
extern int dword_687E28;
}

/* ten bytes of sound for each packet, with the player in front */
#pragma pack(push, 1)
typedef struct VoicePacket { unsigned char player; int data[2]; short data8; } VoicePacket;    /* 11 bytes */
#pragma pack(pop)

typedef struct { int text; XHV_VOICE_MASK mask; } VoiceMask;    /* 20 bytes, as in online.cpp */

extern "C" {
char *sub_3D7B0(int text);
extern VoiceManager dword_687E2C;
extern int dword_687E1C, dword_687DE4[4];       /* heard from the speakers; voice mask of each player */
extern int dword_687DF4, dword_687DF8;          /* 0x687DF4: (unknown); the engine is running */
extern int dword_687DFC[4], dword_687E0C[4];    /* packets that wait; 0x687E0C: (unknown) */
extern VoicePacket dword_687D00[4][5];
extern struct { int on; char unk04; char pad05[3]; } dword_687C80[MAX_CLIENTS];
extern int dword_687E20, dword_687E24;
extern HANDLE dword_687DDC, dword_687DE0;
extern VoiceMask dword_4BFC30[];
extern int dword_4BFC2C[1];                     /* the callback object */
}

extern "C" {

void sub_2F920(void)
{
    dword_687E2C.shutdown();
    dword_687DF8 = 0;
}

/* everybody hears himself, to try the headset */
void sub_2F940(void)
{
    int i;

    dword_687DF4 = 0;
    for (i = 0; i < 4; i++)
        dword_687DFC[i] = 0;
    for (i = 0; i < sub_1CDAE0(); i++) {
        int pad = padGetMapping(i);

        dword_687E2C.engine->SetProcessingMode(pad, XHV_LOOPBACK_MODE);
    }
}

void sub_2F9A0(void)
{
    int i, n;

    dword_687DF4 = 0;
    for (i = 0, n = 4; n; i++, n--)
        dword_687E2C.engine->SetProcessingMode(i, XHV_INACTIVE_MODE);
}

void sub_2F9E0(int speakers)
{
    dword_687E1C = speakers;
    dword_687E2C.setSpeakers(speakers);
}

int sub_2FA00(int player, OnlineId *id, char *name) { return sub_394A0(player, id, name); }

/* mutes a player, or no longer */
void sub_2FA10(int player, OnlineId id, int mute, char *name)
{
    if (mute)
        sub_3AC50(player, id, name);
    else
        sub_39440(player, id, name);
}

void sub_2FAD0(int player, int mask)
{
    dword_687DE4[player] = mask;
    dword_687E2C.engine->SetVoiceMask(player, &dword_4BFC30[mask].mask);
}

/* has a player both a microphone and headphones? */
int sub_2FB00(int player)
{
    DWORD microphones = XGetDevices(XDEVICE_TYPE_VOICE_MICROPHONE);
    DWORD headphones = XGetDevices(XDEVICE_TYPE_VOICE_HEADPHONE);
    DWORD mask;
    int pad = padGetMapping(player);

    if (pad == 0)
        mask = XDEVICE_PORT0_MASK;
    else if (pad == 1)
        mask = XDEVICE_PORT1_MASK;
    else if (pad == 2)
        mask = XDEVICE_PORT2_MASK;
    else if (pad == 3)
        mask = XDEVICE_PORT3_MASK;
    return (mask & headphones & microphones) != 0;
}

/* sends the packets that wait */
void sub_2FC90(void)
{
    int i;

    dword_687DF4 = 0;
    for (i = 0; i < 4; i++) {
        if (dword_687DFC[i]) {
            sub_35E0A0(i, dword_687D00[i], dword_687DFC[i] * 10);
            dword_687DFC[i] = 0;
        }
    }
}

/* the engine has a packet of a player; five go out together */
HRESULT __stdcall sub_2FCE0(void *, int pad, int size, void *data)
{
    int player = padFindPlayer(pad);

    if (player >= 0) {
        int n = dword_687DFC[player];
        if (!dword_774028 || !dword_774028->players[player] || sub_37400(player) || sub_31FE0())
            return S_OK;
        dword_687D00[player][n].player = dword_774028->players[player]->index;
        memcpy(dword_687D00[player][n].data, data, 10);
        dword_687DFC[player]++;
        dword_687E0C[player] = 0;
        if (dword_687DFC[player] == 5)
            sub_2FC90();
    }
    return S_OK;
}

/* a headset is plugged in (0) or out */
HRESULT __stdcall sub_2FD90(void *, int pad, int status)
{
    int player = padFindPlayer(pad);

    if (status == 0) {
        if (player == 0) {
            sub_2F9E0(0);
            sub_3AAC0(0);
        }
    } else if (player == 0) {
        sub_3AAC0(0);
    }
    return S_OK;
}

/* does a player speak? channel: -1 any, otherwise the pad that hears him */
int sub_2FB90(int client, int channel)
{
    int i, talking;
    OnlineId *id;
    XUID *who;

    if (channel > 0 || !dword_687DF8)
        return 0;
    id = sub_35E220(client);
    if (!id)
        return 0;
    who = (XUID *)&id->unk00[2];
    talking = 0;
    if (sub_3560C0(&unk_777240[client])) {
        int player = sub_356080(client);
        if (player <= 0 && (float)dword_687E0C[player] < (float)dword_4E8CEC * (1.0f / 6.0f))
            return 1;
        return 0;
    }
    if (channel == -1) {
        for (i = 0; i < 4; i++) {
            if (!talking)
                talking = dword_687E2C.isTalking(*who, i);
        }
    } else {
        talking = dword_687E2C.isTalking(*who, channel);
    }
    return talking;
}

/* voice came from a machine */
/* NONMATCHING: esi and edi exchanged, 15 of 62 instructions; differential test: INCOMPLETE with seeds 1, 77 and 5303 (96% executed, nothing different, instruction limit) */
void sub_2FDE0(char *data, int machine, int size)
{
    int count = size / 10;
    NetPlayer *who = dword_774180[machine].players[0];

    if (who) {
        char *name = sub_353760(who->index);
        OnlineId *speaker = sub_35E220(who->index);
        if (!sub_394A0(0, speaker, name)) {
            for (; count > 0; count--) {
                OnlineId *id = sub_35E220(((VoicePacket *)data)->player);
                if (id) {
                    XUID *from = (XUID *)&id->unk00[2];
                    dword_687E2C.engine->SubmitIncomingVoicePacket(*from, data + 1, 10);
                }
                data += 11;
            }
        }
    }
}

/* a machine joins the talk; it is noted four times, once for each player(?) */
void sub_2FE90(int client, int a)
{
    int i;

    dword_687C80[client].on = 1;
    dword_687C80[client].unk04 = a;
    for (i = 0; i < 4; i++) {
        OnlineId *id = sub_35E220(client);
        if (id) {
            XUID *who = (XUID *)&id->unk00[2];
            dword_687E2C.add(*who);
            dword_687E2C.setPriority(*who, 0, XHV_PLAYBACK_PRIORITY_MAX);
        }
    }
}

void sub_2FF10(int client)
{
    XUID *who;

    dword_687C80[client].on = 0;
    who = (XUID *)&sub_35E220(client)->unk00[2];
    if (who) {
        dword_687E2C.remove(*who);
        memset(&dword_687C80[client], 0, sizeof(dword_687C80[client]));
    }
}

void sub_2FF60(void)
{
    if (dword_687E24) {
        dword_687E20 = 1;
        WaitForSingleObject(dword_687DDC, INFINITE);
        CloseHandle(dword_687DDC);
        SetThreadPriorityBoost(dword_687DE0, FALSE);
    }
}

int  sub_2F9D0(void) { return dword_687E1C; }
int  sub_2FAC0(int i) { return dword_687DE4[i]; }
char *sub_2FAA0(int i) { return sub_3D7B0(dword_4BFC30[i].text); }

HRESULT __stdcall sub_2FFA0(int, int, int, int, int) { return E_NOTIMPL; }
HRESULT __stdcall sub_2FFB0(int, int, int, int) { return E_NOTIMPL; }
HRESULT __stdcall sub_2FFC0(int, int) { return E_NOTIMPL; }

void sub_2FFD0(void)
{
    DWORD i;

    dword_687DF4 = 0;
    if (dword_687DF8) {
        dword_687E2C.removeAll();
        for (i = 0; i < 4; i++)
            dword_687E2C.engine->SetProcessingMode(i, XHV_INACTIVE_MODE);
    }
    XHV_RUNTIME_PARAMS params = { 0 };
    params.dwMaxLocalTalkers = 4;
    params.dwMaxRemoteTalkers = 16;
    params.dwMaxCompressedBuffers = 8;
    params.dwFlags = 0;
    params.pEffectImageDesc = (DSEFFECTIMAGEDESC *)sub_27030();
    params.dwEffectsStartIndex = 5;
    params.dwOutOfSyncThreshold = 40;
    dword_687E2C.init(&params, (ITitleXHV *)dword_4BFC2C);
    dword_687E2C.engine->SetMaxPlaybackStreamsCount(15);
    dword_687DF8 = 1;
    sub_35DEB0(2);
    sub_2FAD0(0, 0);
    sub_2F9E0(0);
}

/* moves the sound of all players on */
void sub_300D0(void)
{
    int i;

    if (!dword_687DF8)
        return;
    dword_687E2C.engine->DoWork();
    if (dword_687DF4 > dword_687E28)
        sub_2FC90();
    dword_687DF4 += dword_4E7944;
    for (i = 0; i < sub_35E290(); i++) {
        if (!sub_2FB00(i) && !dword_687E1C) {
            dword_687E1C = 1;
            dword_687E2C.setSpeakers(1);
        }
        dword_687E0C[i] += dword_4E7944;
    }
}

/* the thread that does this while a level is loaded */
static DWORD WINAPI sub_30160(void *)
{
    DWORD code;

    for (;;) {
        if (netIsActive())
            sub_352970();
        if (onlineIsLive())
            sub_300D0();
        WaitForSingleObjectEx(dword_687DE0, 16, FALSE);
        if (dword_687E20) {
            GetExitCodeThread(dword_687DDC, &code);
            ExitThread(code);
        }
    }
}

void sub_301B0(void)
{
    dword_687DE0 = (HANDLE)-2;
    dword_687E20 = 0;
    dword_687E24 = 1;
    SetThreadPriorityBoost((HANDLE)-2, TRUE);
    dword_687DDC = CreateThread(0, 0, sub_30160, 0, 0, 0);
    SetThreadPriority(dword_687DE0, THREAD_PRIORITY_NORMAL);
    SetThreadPriority(dword_687DDC, THREAD_PRIORITY_HIGHEST);
    SwitchToThread();
}

}
