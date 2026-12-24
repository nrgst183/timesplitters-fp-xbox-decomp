/* the four controllers: opened and closed as they come and go, read, and made to rumble (0x18FEB0-0x190518) */
#include <xtl.h>
#include "actors.h"
#include "game.h"
#include "../b/pad.h"
#include "storage.h"
#include "net.h"
#include "panels.h"

int   sub_190D50(void);
int   saveCountPlayers(void);

extern int g_padsDisabled;                        /* controllers are not read */
extern int dword_6B9898;                        /* mask of controllers that were taken out */
extern const unsigned int dword_47DF00[16];     /* pairs: digital button, and the bit the game uses */
extern const unsigned int dword_47DF40[16];     /* pairs: number of an analog button, and the bit */

static DWORD dword_74CF70[4];                   /* packet number of the last state */
static XINPUT_FEEDBACK dword_74CF80[4];
static XINPUT_CAPABILITIES unk_74D098[4];
static int dword_74D0FC;                        /* mask of controllers that are there */
static HANDLE g_padHandles[4];
static DWORD dword_4E8D30[4] = { XDEVICE_PORT0, XDEVICE_PORT1, XDEVICE_PORT2, XDEVICE_PORT3 };

void sub_18FEB0(void)
{
    int i;
    XDEVICE_PREALLOC_TYPE types[4] = {
        { XDEVICE_TYPE_MEMORY_UNIT, 8 },
        { XDEVICE_TYPE_VOICE_HEADPHONE, 4 },
        { XDEVICE_TYPE_VOICE_MICROPHONE, 4 },
        { XDEVICE_TYPE_GAMEPAD, 4 }
    };

    dword_74D0FC = 0;
    word_7E7240 = 0;
    XInitDevices(4, types);
    for (i = 0; i < 4; i++) {
        dword_74CF80[i].Header.dwStatus = 0;
        g_padHandles[i] = 0;
    }
    padSetMapping(0, 0);
    padSetMapping(1, 1);
    padSetMapping(2, 2);
    padSetMapping(3, 3);
    sub_25860();
}

/* 0 to 255 with 128 in the middle; a tenth of the range round it counts as the middle */
static __forceinline int padStick(int value, int range)
{
    int result;

    if (range > 1) {
        int dead;

        range /= 2;
        dead = (int)((float)range * 0.1f);
        range -= dead;
        if (value < -dead)
            value += dead;
        else if (value > dead)
            value -= dead;
        else
            value = 0;
        result = value * 127 / range + 128;
        if (result < 0)
            result = 0;
        else if (result > 255)
            result = 255;
    } else
        result = 128;
    return result;
}

static __forceinline int padTrigger(int value, int range)
{
    int result;

    if (range > 1) {
        int dead = (int)((float)range * 0.1f);

        range -= dead;
        if (value < -dead)
            value += dead;
        else if (value > dead)
            value -= dead;
        else
            value = 0;
        result = value * 127 / range + 128;
        if (result < 0)
            result = 0;
        else if (result > 255)
            result = 255;
    } else
        result = 128;
    return result;
}

static __forceinline int padMotor(int range, int strength)
{
    int speed = (int)((float)range * (float)strength / 128.0f);

    if (speed > range)
        speed = range;
    if (speed < 0)
        speed = 0;
    return speed;
}

/* reads one controller and makes it rumble
   NONMATCHING: a register that holds 0 (esi, the original) is given to the index in ours, which the original loads again from the stack at the end;
   every constant, call and store is the same. With `char index` 17 instead of 35 instructions differ.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (8% of the code run), no difference */
void sub_18FF70(Pad *pad, int index)
{
    if ((dword_74D0FC & (1 << index)) && g_padHandles[index]) {
        XINPUT_STATE state;
        XINPUT_CAPABILITIES *caps;
        XINPUT_FEEDBACK *feedback;

        pad->present = 1;
        XInputGetState(g_padHandles[index], &state);
        caps = &unk_74D098[index];
        feedback = &dword_74CF80[index];
        if (!g_padsDisabled) {
            int buttons = state.Gamepad.wButtons;
            unsigned int i;

            pad->unk08 = pad->unk0C;
            pad->unk0C = 0;
            for (i = 0; i < 16; i += 2)
                if (buttons & dword_47DF00[i])
                    pad->unk0C |= dword_47DF00[i + 1];
            for (i = 0; i < 16; i += 2)
                if (state.Gamepad.bAnalogButtons[dword_47DF40[i]] > 60)
                    pad->unk0C |= dword_47DF40[i + 1];
            pad->axis[1] = padStick(state.Gamepad.sThumbLX, (WORD)caps->In.Gamepad.sThumbLX);
            pad->axis[2] = padStick(state.Gamepad.sThumbLY, (WORD)caps->In.Gamepad.sThumbLY);
            pad->axis[3] = padStick(state.Gamepad.sThumbRX, (WORD)caps->In.Gamepad.sThumbRX);
            pad->axis[4] = padStick(state.Gamepad.sThumbRY, (WORD)caps->In.Gamepad.sThumbRY);
            pad->axis[5] = padTrigger(state.Gamepad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER], caps->In.Gamepad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER]);
            pad->axis[6] = padTrigger(state.Gamepad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER], caps->In.Gamepad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER]);
            pad->buttons = pad->unk0C & ~pad->unk08;
            pad->buttonsPressed = pad->unk08 & ~pad->unk0C;
        } else {
            padReset(pad);
            pad->unk34 = 0;
        }
        if (feedback->Header.dwStatus != ERROR_IO_PENDING) {
            int strength = pad->unk34;

            feedback->Rumble.wLeftMotorSpeed = padMotor(caps->Out.Rumble.wLeftMotorSpeed, strength);
            feedback->Rumble.wRightMotorSpeed = padMotor(caps->Out.Rumble.wRightMotorSpeed, strength);
            XInputSetState(g_padHandles[index], feedback);
        }
        dword_74CF70[index] = state.dwPacketNumber;
    } else {
        padReset(pad);
        pad->present = 0;
    }
}

/* opens the controllers that were put in, closes those that were taken out, and works out whether one is missing that is in use */
void sub_190340(void)
{
    DWORD in, out;
    int i, count, used;

    XGetDeviceChanges(XDEVICE_TYPE_GAMEPAD, &in, &out);
    dword_74D0FC = (dword_74D0FC & ~out) | in;
    dword_6B9898 |= out;
    for (i = 0; i < 4; i++) {
        int mask = 1 << i;

        if (out & mask) {
            if (g_padHandles[i])
                XInputClose(g_padHandles[i]);
            g_padHandles[i] = 0;
            unk_74D098[i].Out.Rumble.wLeftMotorSpeed = 0;
            unk_74D098[i].Out.Rumble.wRightMotorSpeed = 0;
        }
        if (in & mask) {
            g_padHandles[i] = XInputOpen(XDEVICE_TYPE_GAMEPAD, dword_4E8D30[i], XDEVICE_NO_SLOT, 0);
            if (g_padHandles[i]) {
                if (XInputGetCapabilities(g_padHandles[i], &unk_74D098[i]) == ERROR_SUCCESS)
                    dword_6B9898 &= ~mask;
                else {
                    dword_74D0FC &= ~mask;
                    unk_74D098[i].Out.Rumble.wLeftMotorSpeed = 0;
                    unk_74D098[i].Out.Rumble.wRightMotorSpeed = 0;
                    XInputClose(g_padHandles[i]);
                    g_padHandles[i] = 0;
                }
            } else {
                dword_74D0FC &= ~mask;
                unk_74D098[i].Out.Rumble.wLeftMotorSpeed = 0;
                unk_74D098[i].Out.Rumble.wRightMotorSpeed = 0;
            }
        }
    }
    if (dword_79094C <= 100) {
        if ((dword_79094C == 100 && (g_gameFlags & 0x4000000)) || (g_gameFlags & 0x20000000))
            count = dword_5236C4;
        else if (netIsActive())
            count = sub_1CDAE0();
        else
            count = g_numPlayers;
    } else {
        if (sub_190D50())
            count = saveCountPlayers();
        else
            count = dword_5236C4;
    }
    if (count >= 4)
        count = 4;
    used = 0;
    for (i = 0; i < count; i++)
        used |= 1 << padGetMapping(i);
    word_7E7240 = (word_7E7240 | dword_6B9898) & ~dword_74D0FC & used;
    if (!sub_2D2250())
        word_7E7240 = 0;
    if (sub_42F90())
        padSetDisabled(word_7E7240);
}
