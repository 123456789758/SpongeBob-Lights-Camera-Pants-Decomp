#ifndef ENGINE_SOUNDSYSTEM_H
#define ENGINE_SOUNDSYSTEM_H

// The file name is made up (the original's isn't known).
// The interface to the sound system. The names are made up; unknown things keep their address names.

#include "engine/EngineTypes.h"
#include "engine/physics/Transform.h"

// A sound being played (GCSoundSystem.h)
struct PlayingSound;

// A sound's flags
enum {
    SOUND_STREAMED = 1,
    SOUND_STEREO = 2,  // a pair with the next sound
    SOUND_MUSIC = 4,
    SOUND_LOOPED = 8,
    SOUND_POSITIONAL = 0x10,
    SOUND_DOPPLER = 0x20,
    SOUND_STEREO_SECOND = 0x400  // the second of a pair
};

// What a sound's callback is told
enum { SOUND_STOPPED, SOUND_PAUSED, SOUND_RESUMED, SOUND_STARTED };

typedef void (*SoundEventCallback)(PlayingSound* sound, void* data, int event);

class SoundSystem {
public:
    // 0x80021498
    virtual void Release() { delete this; }
    // Loads and unloads a bank of sounds
    virtual bool LoadBank(const char* a_name) = 0;
    virtual void UnloadBank() = 0;
    // Looks up a sound: its SOUND_ flags, the distances it's heard between, its length, volume and
    // pitch (any pointer can be NULL); false if there's no such sound
    virtual bool GetSoundInfo(const char* a_name, unsigned int* a_flags, float* a_min, float* a_max,
                              float* a_length, float* a_volume, float* a_pitch) = 0;
    // Plays a sound, fading in over fade seconds
    virtual PlayingSound* Play(const char* a_name, SoundEventCallback a_callback,
                               void* a_data, float a_fade) = 0;
    // Stop (fading out), pause, resume and forget the callback
    virtual void Stop(PlayingSound* a_sound, float a_fade) = 0;
    virtual void Pause(PlayingSound* a_sound) = 0;
    virtual void Resume(PlayingSound* a_sound) = 0;
    virtual void ClearCallback(PlayingSound* a_sound) = 0;
    virtual void SetPitch(PlayingSound* a_sound, float a_pitch) = 0;
    virtual void SetVolume(PlayingSound* a_sound, float a_volume) = 0;
    virtual void SetLevel(PlayingSound* a_sound, float a_level) = 0;
    // Set* copies the value; Attach* follows the pointer each frame
    virtual void SetPosition(PlayingSound* a_sound, const Vector3* a_position) = 0;
    virtual void AttachPosition(PlayingSound* a_sound, const Vector3* a_position) = 0;
    virtual void ClearPosition(PlayingSound* a_sound) = 0;
    virtual bool IsPositional(PlayingSound* a_sound) = 0;
    virtual void SetVelocity(PlayingSound* a_sound, const Vector3* a_velocity) = 0;
    virtual void AttachVelocity(PlayingSound* a_sound, const Vector3* a_velocity) = 0;
    virtual void ClearVelocity(PlayingSound* a_sound) = 0;
    virtual bool HasVelocity(PlayingSound* a_sound) = 0;
    virtual void SetReverb(PlayingSound* a_sound, int a_reverb, float a_value1, float a_value2,
                           float a_value3) = 0;
    virtual bool IsAudible(PlayingSound* a_sound) = 0;
    virtual void SetListenerPosition(const RwV3d* a_position) = 0;
    virtual void AttachListenerPosition(const RwV3d* a_position) = 0;
    virtual void SetListenerVelocity(const RwV3d* a_velocity) = 0;
    virtual void AttachListenerVelocity(const RwV3d* a_velocity) = 0;
    virtual void SetListenerTransform(const Transform* a_matrix) = 0;
    virtual void AttachListenerTransform(const Transform* a_matrix) = 0;
    virtual void ResetListener() = 0;
    // Updates the sounds
    virtual void Update(float a_dt) = 0;
    // Set the sound effects' and the music's volumes
    virtual void SetSFXVolume(float a_volume) = 0;
    virtual void SetMusicVolume(float a_volume) = 0;
    virtual float GetSFXVolume() = 0;
    virtual float GetMusicVolume() = 0;
    // How much speed changes the pitch, and the distance within which sounds are panned less
    virtual void SetDopplerFactor(float a_factor) = 0;
    virtual void SetPanDistance(float a_distance) = 0;
    // Pause, resume and stop every sound (waiting until they've stopped if wait)
    virtual void PauseAll() = 0;
    virtual void ResumeAll() = 0;
    virtual void StopAll(bool a_wait) = 0;
    // The level of every sound
    virtual void SetMasterLevel(float a_level) = 0;
    virtual bool IsStereo() = 0;
    virtual void SetStereo(bool a_stereo) = 0;
    // 0x800214D0
    virtual ~SoundSystem() {}
};

// Makes the sound system
SoundSystem* CreateSoundSystem();
// The game's one (GameLoop.cpp)
extern SoundSystem* g_soundSystem;

#endif
