#ifndef VOICE_H
#define VOICE_H
/* the list of those who are heard in a match, for voice.cpp and voicemanager.cpp. The names of the class and of its functions are guesses */
#include <xtl.h>
#include <xonline.h>
#include <xhv.h>

/* somebody who is heard, 60 bytes */
typedef struct Talker {
    XUID  id;                   /* 0x00 */
    DWORD priority[4];          /* 0x0C for each of our pads */
    BOOL  mutedByUs[4];         /* 0x1C */
    BOOL  mutedByHim[4];        /* 0x2C */
} Talker;

class VoiceManager {
public:
    VoiceManager();
    ~VoiceManager();
    HRESULT init(XHV_RUNTIME_PARAMS *params, ITitleXHV *callback);
    HRESULT shutdown();
    HRESULT removeAll();
    HRESULT updatePriorities(Talker *t);
    HRESULT setSpeakers(BOOL on);
    HRESULT find(XUID id, DWORD *index);
    HRESULT add(XUID id);
    HRESULT remove(XUID id);
    HRESULT setPriority(XUID id, DWORD port, DWORD priority);
    BOOL    isTalking(XUID id, DWORD port);

    XHVEngine *engine;          /* 0x00 */
    DWORD   numPorts;           /* 0x04 */
    DWORD   maxTalkers;         /* 0x08 */
    DWORD   numTalkers;         /* 0x0C */
    Talker *talkers;            /* 0x10 */
    BOOL    speakers;           /* 0x14 heard from the speakers, not the headset */
};
#endif
