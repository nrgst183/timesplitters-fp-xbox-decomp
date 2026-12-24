/* 0x030210-0x030675: films on the whole screen, drawn with the overlay */
#include <string.h>
#include <stdio.h>
#include <xtl.h>
#include <xgraphics.h>
#include <xmv.h>
#include "draw.h"
#include "menu.h"
#include "sound.h"
#include "system.h"
#include "drawcalls.h"
#include "loading.h"
#include "soundcalls.h"
#include "gamecalls.h"

extern int dword_687E44, dword_687E48;          /* pixels left out at the left and at the top of the film */
extern int dword_4BFC6C;                        /* 1 = keep the shape of the film on a wide screen */
extern int dword_5236BC;                        /* volume of the music, 0 to 16 (guess) */

int  sub_28180(int player, float volume, float least, float scale, int flags);     /* a volume in hundredths of a decibel */
char *fileGetPath(char *name);

/* how much of the film is left out; -1 for one of the two gives it the shape of the picture */
void sub_30210(int x, int y, int keepShape)
{
    if (x == -1 && y >= 0) {
        x = (int)(y * 1.3333334f);
        dword_687E44 = x;
        dword_687E48 = y;
    } else if (y == -1 && x >= 0) {
        y = (int)(x * 0.75f);
        dword_687E44 = x;
        dword_687E48 = y;
    } else if (x >= 0 && y >= 0) {
        dword_687E44 = x;
        dword_687E48 = y;
    }
    if (keepShape == 0)
        dword_4BFC6C = 0;
    else if (keepShape == 1)
        dword_4BFC6C = 1;
}

/* play a film; canSkip: START or A ends it */
void sub_30280(char *name, int canSkip)
{
    XMVDecoder *decoder = 0;
    XMVRESULT result;
    IDirectSoundStream *stream;
    int track, size, tries = 5;
    D3DSurface *front, *back, *shown;
    XMVVIDEO_DESC video;
    RECT to, from;
    D3DTexture second, first;
    char file[260], path[260];
    char *memory, *memory2;

    sub_214C0();
    sprintf(file, "%s\\%s.xmv", "xmv", name);
    strcpy(path, fileGetPath(file));
    do {
        if (XMVDecoder_CreateDecoderForFile(0, path, &decoder) >= 0)
            goto opened;
        Sleep(50);
    } while (--tries);
    sub_235E0();
opened:
    XMVDecoder_EnableAudioStream(decoder, 0, 0, 0, &stream);
    XMVDecoder_SetSynchronizationStream(decoder, 0);
    if (stream)
        IDirectSoundStream_SetVolume(stream, sub_28180(-1, dword_5236BC * 0.0625f, 0.0f, 1.0f, 0));
    XMVDecoder_GetVideoDescriptor(decoder, &video);
    size = ((video.Width * video.Height * 4 + 127) & ~127) * 2;
    memory = memAllocAligned(128, size, 0);
    memset(memory, 0, size);
    XGSetTextureHeader(video.Width, video.Height, 1, 0, D3DFMT_YUY2, 0, &first, 0, video.Width * 4);
    D3DResource_Register((D3DResource *)&first, memory);
    memory2 = memory + ((video.Width * video.Height * 4 + 127) & ~127);
    XGSetTextureHeader(video.Width, video.Height, 1, 0, D3DFMT_YUY2, 0, &second, 0, video.Width * 4);
    D3DResource_Register((D3DResource *)&second, memory2);
    shown = 0;
    front = D3DTexture_GetSurfaceLevel2(&first, 0);
    back = D3DTexture_GetSurfaceLevel2(&second, 0);
    D3DDevice_Clear(0, 0, D3DCLEAR_TARGET, 0, 1.0f, 0);
    D3DDevice_Swap(0);
    D3DDevice_Clear(0, 0, D3DCLEAR_TARGET, 0, 1.0f, 0);
    D3DDevice_EnableOverlay(1);
    D3DDevice_Swap(0);
    from.top = dword_687E48;
    from.left = dword_687E44;
    from.right = video.Width - dword_687E44;
    from.bottom = video.Height - dword_687E48;
    to.bottom = dword_4E8CF4;
    to.top = 0;
    if (dword_4BFC6C) {
        int half = (int)((1.3333334f / ((float)dword_4C0458 / (float)dword_4C045C)) * dword_4E8CF0 * 0.5f);
        to.left = (dword_4E8CF0 >> 1) - half;
        to.right = (dword_4E8CF0 >> 1) + half;
    } else {
        to.left = 0;
        to.right = dword_4E8CF0;
    }
    sub_438B0();
    sub_42FD0();
    sub_428D0();
    track = sub_45A60();
    result = XMV_NOFRAME;
    while (result != XMV_ENDOFFILE && result != XMV_FAIL) {
        if (canSkip && (padGetButtonsRaw(3) | padGetButtonsRaw(2) | padGetButtonsRaw(1) | padGetButtonsRaw(0)) & 0x280) {
            sub_428D0();
            sub_73C80();
            XMVDecoder_TerminatePlayback(decoder);
        }
        sub_438B0();
        DirectSoundDoWork();
        if (shown && D3DDevice_GetOverlayUpdateStatus()) {
            back = front;
            front = shown;
            shown = 0;
        }
        XMVDecoder_GetNextFrame(decoder, back, &result, 0);
        if (result == XMV_NEWFRAME) {
            D3DDevice_UpdateOverlay(back, &from, &to, 0, 0);
            shown = back;
            back = 0;
        }
        sub_42FD0();
        D3DDevice_Swap(0);
    }
    D3DDevice_EnableOverlay(0);
    D3DDevice_Swap(0);
    if (stream) {
        IDirectSoundStream_Flush(stream);
        IDirectSoundStream_Release(stream);
    }
    XMVDecoder_CloseDecoder(decoder);
    D3DResource_Release((D3DResource *)&second);
    D3DResource_Release((D3DResource *)&first);
    memFree(memory);
    if (result == XMV_FAIL)
        sub_235E0();
    sub_45A00(track, 1);
}
