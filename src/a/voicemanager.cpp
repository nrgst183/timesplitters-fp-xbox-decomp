/* 0x02F330-0x02F912: the list of those who are heard in a match (XHV). voice.cpp calls these functions, none is inlined: another file */
#include "voice.h"

extern "C" {
#include "system.h"
void memDebugFree(void *p);
}

VoiceManager::VoiceManager() : engine(0), numPorts(0), maxTalkers(0), numTalkers(0), talkers(0), speakers(0)
{
}

HRESULT VoiceManager::init(XHV_RUNTIME_PARAMS *params, ITitleXHV *callback)
{
    HRESULT hr = XHVEngineCreate(params, &engine);
    if (FAILED(hr))
        return hr;
    engine->EnableProcessingMode(XHV_VOICECHAT_MODE);
    engine->EnableProcessingMode(XHV_LOOPBACK_MODE);
    engine->SetCallbackInterface(callback);
    numPorts = params->dwMaxLocalTalkers;
    maxTalkers = params->dwMaxRemoteTalkers;
    for (DWORD i = 0; i < numPorts; i++) {
        engine->RegisterLocalTalker(i);
        engine->SetProcessingMode(i, XHV_INACTIVE_MODE);
    }
    talkers = (Talker *)memDebugAlloc(maxTalkers * sizeof(Talker));
    return S_OK;
}

HRESULT VoiceManager::shutdown()
{
    if (engine) {
        engine->Release();
        engine = 0;
    }
    if (talkers) {
        memDebugFree(talkers);
        talkers = 0;
    }
    numPorts = 0;
    maxTalkers = 0;
    numTalkers = 0;
    return S_OK;
}

VoiceManager::~VoiceManager()
{
    shutdown();
}

HRESULT VoiceManager::removeAll()
{
    for (DWORD i = 0; i < numTalkers; i++)
        engine->UnregisterRemoteTalker(talkers[i].id);
    numTalkers = 0;
    return S_OK;
}

/* who is muted by one of us is not heard from the speakers either */
HRESULT VoiceManager::updatePriorities(Talker *t)
{
    if (!speakers) {
        DWORD best = XHV_PLAYBACK_PRIORITY_MAX;
        for (DWORD i = 0; i < numPorts; i++) {
            if (t->mutedByUs[i] || t->mutedByHim[i])
                best = XHV_PLAYBACK_PRIORITY_NEVER;
            engine->SetPlaybackPriority(t->id, i, best);
        }
        engine->SetPlaybackPriority(t->id, XHV_PLAYBACK_TO_SPEAKERS, XHV_PLAYBACK_PRIORITY_NEVER);
    } else {
        DWORD best = XHV_PLAYBACK_PRIORITY_MAX;
        for (DWORD i = 0; i < numPorts; i++) {
            engine->SetPlaybackPriority(t->id, i, XHV_PLAYBACK_PRIORITY_NEVER);
            if (t->mutedByUs[i] || t->mutedByHim[i]) {
                best = XHV_PLAYBACK_PRIORITY_NEVER;
                break;
            }
            if (t->priority[i] < best)
                best = t->priority[i];
        }
        engine->SetPlaybackPriority(t->id, XHV_PLAYBACK_TO_SPEAKERS, best);
    }
    return S_OK;
}

HRESULT VoiceManager::setSpeakers(BOOL on)
{
    speakers = on;
    for (DWORD i = 0; i < numTalkers; i++)
        updatePriorities(&talkers[i]);
    return S_OK;
}

HRESULT VoiceManager::find(XUID id, DWORD *index)
{
    for (DWORD i = 0; i < numTalkers; i++) {
        if (XOnlineAreUsersIdentical(&talkers[i].id, &id)) {
            if (index)
                *index = i;
            return S_OK;
        }
    }
    return E_FAIL;
}

HRESULT VoiceManager::add(XUID id)
{
    if (FAILED(find(id, 0))) {
        HRESULT hr = engine->RegisterRemoteTalker(id);
        if (FAILED(hr))
            return hr;
        DSMIXBINVOLUMEPAIR pair = { DSMIXBIN_FXSEND_15, 0 };
        DSMIXBINS bins = { 1, &pair };
        engine->SetMixBinMapping(id, XHV_PLAYBACK_TO_SPEAKERS, &bins);

        Talker *t = &talkers[numTalkers];
        t->id = id;
        for (DWORD i = 0; i < 4; i++) {
            t->priority[i] = XHV_PLAYBACK_PRIORITY_NEVER;
            t->mutedByUs[i] = FALSE;
            t->mutedByHim[i] = FALSE;
        }
        engine->SetPlaybackPriority(id, 0, XHV_PLAYBACK_PRIORITY_MAX);
        engine->SetPlaybackPriority(id, XHV_PLAYBACK_TO_SPEAKERS, XHV_PLAYBACK_PRIORITY_MAX);
        numTalkers++;
    }
    return S_OK;
}

HRESULT VoiceManager::remove(XUID id)
{
    DWORD i;

    if (FAILED(find(id, &i)))
        return E_FAIL;
    talkers[i] = talkers[numTalkers - 1];
    numTalkers--;
    HRESULT hr = engine->UnregisterRemoteTalker(id);
    if (FAILED(hr))
        return hr;
    return S_OK;
}

HRESULT VoiceManager::setPriority(XUID id, DWORD port, DWORD priority)
{
    DWORD i;

    if (FAILED(find(id, &i)))
        return E_FAIL;
    Talker *t = &talkers[i];
    t->priority[port] = priority;
    if (FAILED(updatePriorities(t)))
        return E_FAIL;
    return S_OK;
}

/* does he talk, and do we hear it? */
BOOL VoiceManager::isTalking(XUID id, DWORD port)
{
    BOOL talks = engine->IsTalking(id);

    if (talks) {
        DWORD index;
        if (FAILED(find(id, &index)))
            return FALSE;
        Talker *t = &talkers[index];
        if (!speakers) {
            if (t->mutedByUs[port] || t->mutedByHim[port])
                talks = FALSE;
        } else {
            for (DWORD i = 0; i < numPorts; i++) {
                if (t->mutedByUs[i] || t->mutedByHim[i])
                    talks = FALSE;
            }
        }
    }
    return talks;
}
