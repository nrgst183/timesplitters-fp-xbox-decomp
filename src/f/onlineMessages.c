#include <stdio.h>
#include <string.h>
#include <float.h>
#include "front.h"
#include "serverMaps.h"
#include "../h/online.h"
#include "modes.h"
#include "draw.h"
#include "pak.h"

#include "net.h"
#include "menu.h"
#include "profile.h"
#include "text.h"
#include "maths.h"
#include "game.h"
#include "sound.h"
#include "uicalls.h"
#include "netcalls.h"
#include "menucalls.h"

extern Xuid dword_74FA70;
extern MenuDef off_4E97F4[];
void sub_19E800(Menu *menu);

extern int dword_756F04, dword_752330;
static int dword_75230C;                        /* step of sending a recording, sub_19FF60 */
extern char *dword_74FE30;
extern unsigned short word_75237C;
extern MenuDef off_4E9244[], off_4E9B54[];
extern char byte_74FB80[][32], byte_74FE00[];
extern Friend byte_74FC20;                      /* copy of the friend that was chosen */
extern char  byte_74FDC0[], byte_74FE40[], byte_750920[];
extern int dword_7991A0[];
extern char  byte_74FA90[80], byte_74FAE0[80], byte_74FB30[80];

/* texts in the friend's record: a game(?) and the number of a session or map */
#define FRIEND_GAME ((char *)&byte_74FC20 + 0x39)
#define FRIEND_SESSION ((char *)&byte_74FC20 + 0x5A)

extern MenuDef off_4E9484[];

void  sub_38F50(Friend *out, int i);
void  sub_361950(char *name, OnlineId *id, int back);
int   sub_38E40(int *);
void  sub_38F30(int);
void  sub_3B110(char *);
void  sub_39720(int);
void  sub_3AB20(int, char *to, char *subject, char *body, int);
int   sub_352B40(int);
int   sub_352A90(void);
int   sub_3BD10(int *, void *, int *);
int   sub_3BCA0(int *, Xuid *);
int   sub_3BF40(int *, Lobby *);
int   sub_3C150(int *);
int   sub_3BBA0(int *);
int   sub_3B220(int *);
int   sub_3B1C0(int *);
void  sub_3B380(void);
void  sub_3BA50(Xuid *);
void  sub_19E040(Menu *);
void  sub_19E3A0(Menu *, int);

int   sub_35EAC0(int stat);
int   sub_35EEC0(void);

void sub_19DAB0(Menu *menu)
{
    char  friendInfo[136];
    char  to[60];
    char  body[20];
    int   unused;
    unsigned __int64 id = sub_1B2930();

    sub_38830(menu->player, friendInfo, &unused, menu->list->id);
    sprintf(to, "%s@messaging.ea.com/%s", friendInfo + 4, off_4777DC);
    sprintf(body, "%08x:%08x", (int)(id >> 32), (int)id);
    dword_750A30 = 168;
    dword_750A04 = 169;
    sub_3AB20(0, to, sub_3D7B0(7223), body, 0);
    frontGoto(menu, 170);
}

void sub_19DE50(Menu *menu)
{
    if (dword_756EF4 < 16) {
        if (dword_756EF8 > 0)
            dword_756EF8--;
        else {
            if (dword_774180[dword_756EF4].flags & 1) {
                if (!sub_352B40(dword_756EF4)) {
                    sub_3563A0(&dword_774180[dword_756EF4]);
                    dword_756EF8 = dword_4E8CEC;
                }
            }
            dword_756EF4++;
        }
    }
    if (dword_756EF4 == 16) {
        dword_756EF8 = dword_4E8CEC * 15;
        dword_756EF4 = 17;
    }
    if (dword_756EF4 == 17) {
        if (dword_756EF8 > 0)
            dword_756EF8--;
        else
            dword_756EF4 = 0;
    }
    if (sub_352A90())
        sub_79B70(dword_7613E4, off_5236DC);
}

void sub_19E0C0(Menu *menu)
{
    int error;

    if (sub_3BD10(&error, dword_7991A0, &dword_7973D0) == 2) {
        if (error == 0) {
            if (dword_7973D0 == 0)
                frontGoto(menu, 88);
            else
                frontGoto(menu, 89);
        } else
            frontGoto(menu, 92);
    }
}

/* the chosen friend (guess) */
void sub_19E120(Menu *menu)
{
    dword_750B18 = *(Xuid *)&dword_7991A0[menu->list->id * 270];
    dword_74FA70 = *(Xuid *)&dword_7991A0[menu->list->id * 270];
    frontGoto(menu, 85);
}

void sub_19E1C0(Menu *menu)
{
    int error;

    if (sub_3BCA0(&error, &dword_750B18) == 2) {
        if (error == 0 && (dword_750B18.lo || dword_750B18.hi))
            frontGoto(menu, 105);
        else
            frontGoto(menu, 107);
    }
}

void sub_19E220(Menu *menu)
{
    int error;

    if (sub_3BCA0(&error, &dword_750B18) == 2) {
        if (error == 0 && (dword_750B18.lo || dword_750B18.hi))
            frontGoto(menu, 108);
        else
            frontGoto(menu, 109);
    }
}

void sub_19E3D0(Menu *menu)
{
    char text[512];

    dword_750A00 = menu->list->id;
    sub_3D7F0(text, sub_3D7B0(7039), "ss", sub_379C0(dword_750A00, 1), dword_7973E0.tag);
    sub_3615A0(menu->player, text, sub_3D7B0(6820), sub_3D7B0(6789), sub_19E3A0);
}

void sub_19E460(Menu *menu)
{
    sub_79D60(sub_3D7B0(7040), -1, 0x33006, 0, 0, 0);
    sub_78540();
    sub_79D60(sub_379C0(10, 1), 10, 0x32000, 0, sub_19E3D0, 0);
    sub_78540();
    sub_79D60(sub_3D7B0(7041), -1, 0x33002, 0, sub_19E040, 0);
}

void sub_19E520(Menu *menu)
{
    int error;

    if (sub_3BF40(&error, &dword_7973E0) == 2) {
        if (error == 0)
            frontGoto(menu, 82);
        else if (error == 888)
            frontGoto(menu, 217);
        else
            frontGoto(menu, 92);
    }
}

void sub_19E580(Menu *menu)
{
    int error;

    if (sub_3BCA0(&error, &dword_750B18) == 2) {
        if (error == 0 && (dword_750B18.lo || dword_750B18.hi))
            frontGoto(menu, 86);
        else {
            sub_3B380();
            frontGoto(menu, 87);
        }
    }
}

void sub_19E610(Menu *menu)
{
    int error = 0;
    int status = sub_3C150(&error);

    if (status == 2) {
        if (error == 0)
            frontGoto(menu, 104);
        else if (error == 889)
            frontGoto(menu, 218);
        else if (error == 888)
            frontGoto(menu, 217);
        else
            frontGoto(menu, 92);
    } else if (status == -1) {
        if (error == 889)
            frontGoto(menu, 218);
        else if (error == 888)
            frontGoto(menu, 217);
        else
            frontGoto(menu, 92);
    }
}

void sub_19E6A0(Menu *menu)
{
    int error;

    if (sub_3BBA0(&error) == 2) {
        if (error == 0)
            frontGoto(menu, 102);
        else
            frontGoto(menu, 92);
    }
}

void sub_19E6E0(Menu *menu)
{
    int error;

    if (sub_3B220(&error) == 2) {
        if (error == 0)
            frontGoto(menu, 100);
        else
            frontGoto(menu, 92);
    }
}

void sub_19E720(Menu *menu)
{
    memset(byte_752388, 0, sizeof(byte_752388));
    memset(dword_750A0C, 0, sizeof(dword_750A0C));
    memset(byte_750A38, 0, sizeof(byte_750A38));
    sub_3BA50(&dword_750B18);
}

void sub_19E780(Menu *menu)
{
    int error;

    if (sub_3B1C0(&error) == 2) {
        if (error == 0)
            frontGoto(menu, 94);
        else
            frontGoto(menu, 92);
    }
}

void sub_19E7C0(Menu *menu)
{
    int error;

    if (sub_3B220(&error) == 2) {
        if (error == 0)
            frontGoto(menu, 98);
        else
            frontGoto(menu, 92);
    }
}

void sub_19E800(Menu *menu) { frontGoto(menu, 16); }

void sub_19E810(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7051), 0.0f, 0, 0);
    sub_71E20();
    sub_7D090(menu, byte_74FE00, 12, 0.0f, 0, 0x4000, sub_19E800, sub_361710);
}

void sub_19E860(Menu *menu)
{
    strncpy(dword_7899C0.text[0], byte_74FB80[menu->list->id], 32);
    frontGoto(menu, 153);
}

void sub_19E8A0(Menu *menu)
{
    int i;

    for (i = 0; i < dword_752330; i++)
        sub_79D60(byte_74FB80[i], i, 0x30000, 0, sub_19E860, 0);
}

void sub_19E8E0(Menu *menu)
{
    strncpy(byte_74FE00, byte_74FB80[menu->list->id], 13);
    frontGoto(menu, 16);
}

void sub_19E920(Menu *menu)
{
    int i;

    for (i = 0; i < dword_752330; i++)
        sub_79D60(byte_74FB80[i], i, 0x30000, 0, sub_19E8E0, 0);
}

short sub_19E960(void)
{
    return dword_750B0C;
}

void sub_19F410(Menu *menu, int choice)
{
    switch (choice) {
    case 0:
        sub_38F30(byte_74FC20.index);
        sub_79B70(dword_7613E4, off_4E9B54);
        break;
    case 1:
        sub_7A7A0(menu);
        break;
    }
}

void sub_19F460(Menu *menu, int choice)
{
    switch (choice) {
    case 0:
        sub_3B110(byte_74FC20.name);
        sub_79B70(dword_7613E4, off_4E9B54);
        break;
    case 1:
        sub_7A7A0(menu);
        break;
    }
}

/* what to do with a friend was chosen */
void sub_19F4A0(Menu *menu)
{
    char text[512];
    MenuOption *option;

    if (!menu->list)
        return;
    option = menuGetCurrentOption(menu->list);
    sub_38F50(&byte_74FC20, menu->list->id & 0xFFFF);
    if (!option)
        return;
    if (dword_79094C > 100) {
        SoundRequest sound;
        sub_45390(&sound);
        sound.id = 3358;
        sub_45820(&sound);
    }
    if (option->value == 6) {
        if (!byte_74FC20.unk001)
            sub_3D7F0(text, sub_3D7B0(7054), "s", byte_74FC20.name);
        else if (!FRIEND_GAME[0])
            sub_3D7F0(text, sub_3D7B0(7055), "s", byte_74FC20.name);
        else
            sub_3D7F0(text, sub_3D7B0(7056), "ss", FRIEND_GAME, byte_74FC20.name);
        sub_3615A0(menu->player, text, sub_3D7B0(6820), sub_3D7B0(6789), sub_19F410);
    } else if (option->value == 8)
        frontGoto(menu, 165);
    else if (option->value == 11) {
        OnlineId none;
        memset(&none, 0, sizeof(none));
        sub_39440(0, none, byte_74FC20.name);
    } else if (option->value == 9) {
        sub_3D7F0(text, sub_3D7B0(7057), "ss", byte_74FC20.name);
        sub_3615A0(menu->player, text, sub_3D7B0(6820), sub_3D7B0(6789), sub_19F460);
    } else if (option->value == 10) {
        sub_361950(byte_74FC20.name, &byte_74FC20.id, 173);
        frontGoto(menu, 118);
    } else if (option->value == 7) {
        if (sub_32010()) {
            unsigned int hi, lo;
            sscanf(FRIEND_SESSION, "%08x:%08x", &hi, &lo);
            sub_1B2880(((unsigned __int64)hi << 32) | lo);
            sub_1B2820(0);
            dword_79E6EC = off_4E9B54;
            sub_79B70(dword_7613E4, off_4E9484);
        } else {
            dword_74FE28 = off_4E9B54;
            frontGoto(menu, 216);
        }
    }
}

void sub_19F730(void)
{
    dword_74FE30 = byte_750A38;
    word_75237C = 200;
    sub_79B70(dword_7613E4, off_4E9244);
}

void sub_19F760(void)
{
    dword_74FE30 = dword_750A0C;
    word_75237C = 32;
    sub_79B70(dword_7613E4, off_4E9244);
}

void sub_19F790(Menu *menu) { sub_1CC440(menu); }

void sub_19F7A0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7063), 0.0f, 0, 0);
    sub_71E20();
    sub_7D090(menu, dword_74FE30, word_75237C, 0.0f, 0, 0, sub_361710, sub_361710)->unk224[1] |= 0x10;
}

void sub_19F800(char *name, int nextScreen)
{
    if (name != byte_752388) {
        dword_756EFC = 0;
        sprintf(byte_752388, "%s@messaging.ea.com/%s", name, off_4777DC);
    } else
        dword_756EFC = 1;
    dword_750A30 = nextScreen;
    dword_750A04 = 0;
}

void sub_19F860(Menu *menu)
{
    char body[512];

    strcpy(body, latin1ToUtf8(byte_750A38));
    sub_3AB20(1, byte_752388, latin1ToUtf8(dword_750A0C), body, 0);
}

void sub_19F8B0(Menu *menu)
{
    int error;
    int status = sub_38E40(&error);

    if (status == 2)
        frontGoto(menu, dword_750A30);
    else if (status == -1) {
        if (dword_750A04)
            frontGoto(menu, dword_750A04);
        else
            frontGoto(menu, dword_750A30);
    }
}

void sub_19F900(Menu *menu)
{
    char *at;

    if (dword_756EFC) {
        sprintf(byte_74FA90, "%s: %s\n", sub_3D7B0(7066), dword_7973E0.tag);
        sub_79D60(byte_74FA90, 0, 0x20C04, 0, 0, 0);
    } else {
        sprintf(byte_74FA90, "%s: %s\n", sub_3D7B0(7066), byte_752388);
        at = strchr(byte_74FA90, '@');
        if (at)
            *at = 0;
        sub_79D60(byte_74FA90, 0, 0x20C04, 0, 0, 0);
    }
    sprintf(byte_74FAE0, "%s: ", sub_3D7B0(7151));
    strncat(byte_74FAE0, dword_750A0C, 76 - strlen(byte_74FAE0));
    strcat(byte_74FAE0, "...");
    sub_79D60(byte_74FAE0, 0, 0x20C00, 0, sub_19F760, 0);
    sprintf(byte_74FB30, "%s: ", sub_3D7B0(7152));
    strncat(byte_74FB30, byte_750A38, 76 - strlen(byte_74FB30));
    strcat(byte_74FB30, "...");
    sub_79D60(byte_74FB30, 0, 0x20C00, 0, sub_19F730, 0);
}

void sub_19FAA0(Menu *menu)
{
    sub_39720(byte_74FC20.index);
    sprintf(byte_74FDC0, "%s: %s\n", sub_3D7B0(7065), byte_74FC20.name);
    sprintf(byte_74FE40, "%s: %s\n", sub_3D7B0(7067), FRIEND_GAME);
    sprintf(byte_750920, "%s\n", FRIEND_SESSION);
    sub_79D60(byte_74FDC0, 0, 0x20004, 0, 0, 0);
    sub_79D60(byte_74FE40, 0, 0x20C04, 0, 0, 0);
    sub_78540();
    sub_79D60(byte_750920, 0, 0x20C04, 0, 0, 0);
}

void sub_19FB60(Menu *menu)
{
    __int64 id = 3921;
    sub_32670(&id);
}

void sub_19FB80(Menu *menu)
{
    int result = 0;
    sub_326E0(&result);
}

void sub_19FBA0(Menu *menu)
{
    sub_32EA0((__int64 *)&dword_4E8E98, sub_69E60());
}

void sub_19FEB0(Menu *menu)
{
    dword_75230C = 0;
}

void sub_19FEC0(Menu *menu)
{
    sub_79B70(dword_7613E4, off_524730);
}

void sub_19FD10(void)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.0f, 1, 1);
    sub_79D60(sub_3D7B0(7299), -1, 0x32804, 0, 0, 0);
    sub_79D60(sub_3D7B0(7300), -1, 0x30804, 0, 0, 0);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), -1, 0x30000, 0, sub_19FEC0, 0);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_19FDE0(void)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.0f, 1, 1);
    sub_79D60(sub_3D7B0(3738), -1, 0x32804, 0, 0, 0);
    sub_79D60(sub_3D7B0(7298), -1, 0x30804, 0, 0, 0);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), -1, 0x30000, 0, sub_19FEC0, 0);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_19FEE0(Menu *menu)
{
    if (dword_756F04)
        sub_79D60(sub_3D7B0(47), -1, 0x804, 0, 0, 0);
    else
        sub_79D60(sub_3D7B0(46), -1, 0x804, 0, 0, 0);
    dword_756F04 = 0;
}

void sub_19FF20(Menu *menu)
{
    sub_79D60(sub_360090(), -1, 0x804, 0, 0, 0);
}

extern MenuDef off_4E9254[], off_4E9264[], off_4E9CD4[];
static int dword_4E9274 = -1;                   /* challenge the record below belongs to */
static int dword_752340;                        /* ticks in the present step */
static int dword_756F00;                        /* send the recording although it is no record */
static __int64 g_replayId;                    /* number of the recording on the server */


static __forceinline void replayStep(int step)
{
    dword_752340 = 0;
    dword_75230C = step;
}

static __forceinline void replayFailed(void)
{
    dword_756F04 = 0;
    replayStep(12);
}

void sub_19FF40(Menu *menu)
{
    dword_756F00 = 1;
    sub_79B70(dword_7613E4, off_4E97F4);
}

/* sends the recording of a challenge to the server, one step after the other: the record there is asked for (1, 2), and when the new result
   is better the old recording is deleted (3 to 6), the new one is sent (7, 8) and the result is entered (9, 10) */
void sub_19FF60(Menu *menu)
{
    int id = sub_69E60()->setup.unk6C[1];
    ModeDef *mode = gameModeGetDef(id);

    if (dword_4E9274 != id) {
        mode->best = sub_35EAC0(id + 43) ? -1.0f : FLT_MAX;
        dword_4E9274 = id;
    }
    if (dword_752340 > dword_4E8CEC * 60)
        dword_75230C = 12;
    if (!sub_2E500()) {
        dword_756F04 = 1;
        replayStep(12);
    }
    switch (dword_75230C) {
    case 0:
        replayStep(1);
        break;
    case 1:
        sub_35EF20(id + 43);
        sub_35EF70(sub_35E240(0));
        sub_35F0F0();
        replayStep(2);
        break;
    case 2: {
        int count = 0;
        StatRow row;
        if (!sub_35F110(&count, 1, &row))
            break;
        if (count) {
            int stat = id + 43;
            int type = sub_35EAE0(stat);
            float score = (float)sub_69E60()->score;
            float best;
            int better;
            if (type == 0 || type == 4)
                best = (float)row.value.i;
            else
                best = row.value.f;
            if (sub_35EAC0(stat)) {
                better = score > best && score > mode->best;
            } else {
                if (best == 0.0f)
                    best = FLT_MAX;
                if (mode->best == 0.0f)
                    mode->best = FLT_MAX;
                better = best > score && mode->best > score;
                better = score != 0.0f && better;
            }
            if (better || dword_756F00) {
                int high = 0, low = 0, rate = 0, order = 0;
                mode->best = score;
                sscanf(row.text, "%08x%08x:%02d:%d", &high, &low, &rate, &order);
                g_replayId = ((unsigned __int64)(unsigned int)high << 32) | (unsigned int)low;
                replayStep(3);
            } else {
                dword_752340 = 0;
                sub_79B70(dword_7613E4, off_4E9254);
            }
        } else
            replayStep(7);
        break;
    }
    case 3: {
        char name[52];
        sprintf(name, "TSFP_REPLAY_%05x", mode->nameId);
        sub_33CD0(name);
        replayStep(4);
        break;
    }
    case 4: {
        int error = 0;
        int status = sub_33080(&g_replayId, &error);
        if (status == -1) {
            dword_756F04 = 0;
            sub_327E0();
            replayStep(12);
        } else if (status == 2) {
            sub_327E0();
            if (g_replayId)
                replayStep(5);
            else
                replayStep(7);
        }
        break;
    }
    case 5:
        sub_32670(&g_replayId);
        replayStep(6);
        break;
    case 6: {
        int error = 0;
        int status = sub_326E0(&error);
        if (status == 2)
            replayStep(7);
        else if (status == -1) {
            if (error == 7002)
                replayStep(7);
            else if (error)
                replayFailed();
        }
        break;
    }
    case 7: {
        SharedMap map;
        strncpy(map.author, netPlayerName(0), 32);
        sprintf(map.name, "TSFP_REPLAY_%05x", mode->nameId);
        map.data = sub_69E60();
        sub_69E60()->aspectX = dword_4C0458;
        sub_69E60()->aspectY = dword_4C045C;
        sub_69E60()->ticksPerSecond = dword_4E8CEC;
        sub_69E60()->dateOrder = dword_74CF60 + 1;
        map.size = sub_69E60()->size + sizeof(ReplayHeader);
        sub_69E60()->crcAll = crc32((unsigned char *)&sub_69E60()->size, map.size - 12);
        sub_69E60()->crcStart = crc32((unsigned char *)&sub_69E60()->size, sizeof(ReplayHeader) - 12);
        sub_69E60()->crcData = crc32((unsigned char *)(sub_69E60() + 1), sub_69E60()->size);
        map.size += 10;
        if (sub_69E60()->size) {
            sub_33BA0(&map);
            replayStep(8);
        } else
            replayStep(11);
        break;
    }
    case 8: {
        int error = 0;
        int status = sub_32FB0(&error, &g_replayId);
        if (status == 2) {
            if (error)
                replayFailed();
            else
                replayStep(9);
        } else if (status == -1)
            replayFailed();
        break;
    }
    case 9: {
        int stat = id + 43;
        int type = sub_35EAE0(stat);
        float value;
        sub_35EAF0();
        if (type != 0 && type != 4) {
            value = (float)sub_69E60()->score;
            onlineStatSet(0, stat, *(int *)&value, &g_replayId);
        } else {
            onlineStatSet(0, stat, sub_69E60()->score, &g_replayId);
        }
        sub_35ECC0();
        replayStep(10);
        break;
    }
    case 10:
        if (!sub_35EEC0())
            replayStep(11);
        break;
    case 11:
        dword_756F00 = 0;
        sub_79B70(dword_7613E4, off_4E9264);
        break;
    case 12:
        dword_756F00 = 0;
        sub_79B70(dword_7613E4, off_4E9CD4);
        break;
    }
}
