#ifndef ENGINE_SOUNDMANAGER_H
#define ENGINE_SOUNDMANAGER_H

// The file name is made up (the original's isn't known).
// The sounds (SoundManager.cpp): the sounds playing, the objects' sound parts and the world's sound
// manager. SoundInstance is a real name (a script type); the other names are made up, and unknown
// things keep their address names.

#include "engine/objects/GameObject.h"
#include "engine/physics/Transform.h"
#include "engine/memory/EngineHeap.h"
#include "engine/physics/CollisionIndex.h"
#include "engine/sound/SoundSystem.h"
#include "engine/sound/StringArray.h"
#include "engine/util/StringKeyTableCode.h"
#include "gmVariable.h"
#include <new>

class gmUserObject;
class gmMachine;

// A sound playing (or waiting to be heard)
class SoundInstance : public ListLink {  // real (script)
public:
    SoundInstance();
    virtual ~SoundInstance();

    // Sets it up to play the named sound and starts it, unless it's delayed until it's heard
    bool Setup(const String& a_name, bool a_delayed, bool a_ignoresPauseAll, float a_fade);
    // Starts it, fading in over fade seconds
    bool Start(float a_fade);
    // Stops it, fading out over fade seconds; keep: it goes back to waiting to be heard
    void Stop(float a_fade, bool a_keep);
    // Pauses and resumes it
    void Pause();
    void Resume();
    // Its pitch and volume, and its level
    void SetPitch(float a_pitch);
    void SetVolume(float a_volume);
    void LevelAdjust(float a_level);
    // The user object scripts see it as
    gmUserObject* GetUserObject();
    // Its voice stopped, paused, resumed or started
    void OnVoiceEvent(PlayingSound* a_voice, int a_event);
    // Moves it (to where it's heard from), and sets how fast it moves
    void SetPosition(const Vector3& a_position) {
        m_hasPosition = true;
        m_position = a_position;
        if (m_voice != 0) {
            g_soundSystem->SetPosition(m_voice, &a_position);
        }
    }
    void SetVelocity(const Vector3& a_velocity) {
        m_hasVelocity = true;
        if (m_voice != 0) {
            g_soundSystem->SetVelocity(m_voice, &a_velocity);
        }
    }
    // Sets the pitch added to its own
    void SetPitchAdjust(float a_pitch) {
        m_pitchAdjust = a_pitch;
        if (m_voice != 0) {
            g_soundSystem->SetPitch(m_voice, m_pitch + m_pitchAdjust);
        }
    }
    void SetReverb(int a_reverb, float a_value1, float a_value2, float a_value3) {
        m_reverb = a_reverb;
        if (a_reverb > 0) {
            unk44 = a_value1;
            unk48 = a_value2;
            unk4C = a_value3;
        }
        if (m_voice != 0) {
            g_soundSystem->SetReverb(m_voice, a_reverb, a_value1, a_value2, a_value3);
        }
    }
    // Sets the callback told what happens to the sound (dropped once it has stopped)
    void SetCallback(void (*a_callback)(SoundInstance*, void*, int), void* a_data) {
        m_callback = a_callback;
        m_callbackData = a_data;
    }
    // Whether it's paused (in spite of its name)
    bool IsPaused() const { return m_isPaused || m_pauseCount > 0; }

    /* 0x0C */ String m_name;
    // Its voice (NULL if none)
    /* 0x10 */ PlayingSound* m_voice;
    // Whether it's playing (also while paused), paused, waiting to be heard, and the sound's flags
    /* 0x14 */ bool m_isPlaying;
    /* 0x15 */ bool m_isPaused;
    /* 0x16 */ bool m_isWaiting;
    /* 0x17 */ bool m_isStreamed;
    /* 0x18 */ bool m_isPositional;
    /* 0x19 */ bool m_isLooped;
    /* 0x1A */ bool m_isMusic;
    /* 0x1B */ bool m_isStereo;
    /* 0x1C */ bool m_ignoresPauseAll;
    // Whether it has a position, and a velocity
    /* 0x1D */ bool m_hasPosition;
    /* 0x1E */ bool m_hasVelocity;
    /* 0x20 */ Vector3 m_position;
    // Its pitch and the pitch added to it, its volume, and how far it's heard
    /* 0x2C */ float m_pitch;
    /* 0x30 */ float m_pitchAdjust;
    /* 0x34 */ float m_volume;
    /* 0x38 */ float m_maxDistance;
    // How many times it's been paused
    /* 0x3C */ int m_pauseCount;
    // Its reverb
    /* 0x40 */ int m_reverb;
    /* 0x44 */ float unk44;  // passed to SetReverb, which ignores it
    /* 0x48 */ float unk48;  // passed to SetReverb, which ignores it
    /* 0x4C */ float unk4C;  // passed to SetReverb, which ignores it
    /* 0x50 */ gmUserObject* m_userObject;
    // The callback and its data
    /* 0x54 */ void (*m_callback)(SoundInstance* sound, void* data, int event);
    /* 0x58 */ void* m_callbackData;
};

// An object's sound part (in the manager's list of them): the sounds it plays from where it is, and
// the prefix of their names
class ISound : public IComponent, public ListLink {
public:
    ISound() {
        m_sounds.m_next = &m_sounds;
        m_sounds.m_prev = &m_sounds;
        ListLink::m_prev = 0;
        ListLink::m_next = 0;
        m_pitchAdjust = 0.0f;
    }
    // Releases it
    virtual void Release();
    virtual ~ISound();
    virtual void SetOwner(GameObject* a_object);
    virtual void Deactivate();
    virtual void SetVisible(bool a_show);

    // Plays the named positional sound (with the part's prefix, if there's such a sound)
    SoundInstance* Play(const String& a_name, bool a_ignoresPauseAll, float a_fade);
    // Stops its sounds
    void StopAll();
    // Moves its sounds on (false once it has none)
    bool Update(float a_dt);

    // The pitch added to its sounds
    /* 0x10 */ float m_pitchAdjust;
    // The sound it plays when shown, and the prefix of its sounds' names
    /* 0x14 */ String m_shownSound;
    /* 0x18 */ String m_prefix;
    // Its sounds
    /* 0x1C */ ListLink m_sounds;
};

// A voice-over waiting to be played
struct QueuedVO : public ListLink {
    // 0x8004C6A8
    QueuedVO(String a_name, float a_expireTime, int a_priority, const Vector3* a_position)
        : m_name(a_name) {
        m_expireTime = a_expireTime;
        m_priority = a_priority;
        m_position = *a_position;
    }

    /* 0x08 */ String m_name;
    /* 0x0C */ float m_expireTime;
    /* 0x10 */ int m_priority;
    /* 0x14 */ Vector3 m_position;
};

// How many times a sound has played, and when it last did
struct VOHistory {
    VOHistory() {}
    VOHistory(int a_playCount, float a_lastPlayTime) {
        m_playCount = a_playCount;
        m_lastPlayTime = a_lastPlayTime;
    }

    /* 0x00 */ int m_playCount;
    /* 0x04 */ float m_lastPlayTime;
};

// A list's head: empty, it links to itself
struct SoundList : ListLink {
    SoundList() {
        m_next = this;
        m_prev = this;
    }
};

// The world's sound manager: the sounds playing, the listeners and the voice-overs waiting
class SoundManager {
public:
    SoundManager();
    virtual ~SoundManager();

    // Moves the sounds on
    void Update(float a_dt);
    void FreeFinishedSounds();
    void AddSoundPart(ISound* a_part);
    SoundInstance* NewSound();
    void DeleteSound(SoundInstance* a_sound);
    // Plays a sound that isn't positional
    SoundInstance* PlaySound(const String& a_name, bool a_ignoresPauseAll, float a_fade);
    void UpdateVoiceOvers();
    // Voice-overs: a lower priority number is more important. One that can't start yet waits up to
    // wait seconds; a positional one comes from the object
    bool StartVO(const String& a_name, int a_priority, const Vector3* a_position);
    void QueueVO(const String& a_name, int a_priority, float a_wait, const GameObjectHandle* a_from);
    // Queues one of the names, preferring those played least
    void PlayVO(const StringArray& a_names, int a_priority, float a_wait, const GameObjectHandle* a_from);
    // Stops every sound, pauses them (all, or only the pausable ones), and resumes them
    void StopAllSounds();
    void PushPauseAllSounds(bool a_all);
    void PopPauseAllSounds();
    void LevelAdjustAllSounds(float a_volume);
    void ClearListeners();
    // Adds a listener
    void AddListener(const Transform* a_matrix);
    // Whether a listener is within radius of the position, and where a sound there seems to come
    // from, seen from the first listener (at most 4 may hear it)
    bool IsHeard(float a_radius, const Vector3* a_position);
    Vector3 GetApparentPosition(float a_radius, const Vector3* a_position);

    /* 0x04 */ float m_time;
    // The level of all sounds
    /* 0x08 */ float m_masterLevel;
    /* 0x0C */ RwV3d m_listenerPosition;
    /* 0x18 */ Array<Transform> m_listeners;
    // The free sounds and their pool
    /* 0x28 */ FreeList m_soundPool;
    // The sound parts, the sounds not from anywhere, and the voice-overs playing (with their
    // priority) and waiting
    /* 0x40 */ SoundList m_soundParts;
    /* 0x48 */ SoundList m_sounds;
    /* 0x50 */ int m_voPriority;
    /* 0x54 */ SoundList m_voPlaying;
    /* 0x5C */ SoundList m_voQueue;
    // How often each voice-over has played
    /* 0x64 */ StringKeyTable<VOHistory> m_voHistory;
};

// A sound's callback: clears the SoundInstance pointer that data points at, once the sound stops
void ClearSoundCallback(SoundInstance* a_sound, void* a_data, int a_event);

// The scripts' type for the sounds
extern gmType GM_SOUNDINSTANCE;

inline void SetSoundCallback(SoundInstance* a_sound, void (*a_callback)(SoundInstance*, void*, int),
                             void* a_data) {
    a_sound->m_callback = a_callback;
    a_sound->m_callbackData = a_data;
}

#endif
