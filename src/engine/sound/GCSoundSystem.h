#ifndef ENGINE_GCSOUNDSYSTEM_H
#define ENGINE_GCSOUNDSYSTEM_H

// The file name is made up (the original's isn't known).
// The GameCube's sound system (GCSoundSystem.cpp). The names are made up; unknown things keep their
// address names.

#include "engine/sound/SoundSystem.h"
#include "engine/math/MatrixUtil.h"
#include "engine/util/SharedString.h"
#include "dolphin/ax.h"
#include "dolphin/ar.h"
#include "dolphin/dvd.h"

class GCSoundSystem;

// VoiceSlot::m_state
enum {
    VOICE_UNUSED,
    VOICE_START,
    VOICE_STARTED,
    VOICE_PLAYING,  // playing and watched
    VOICE_STOPPED,
    VOICE_FREE,  // to be freed
    VOICE_PAUSE,
    VOICE_PAUSED,
    VOICE_RESUME
};

// SoundStream::m_state
enum { STREAM_FREE, STREAM_PLAYING, STREAM_STOPPING };

// DiscBuffer::m_state
enum { BUFFER_EMPTY, BUFFER_READ, BUFFER_READING, BUFFER_COPYING };

// PlayingSound::m_changed: what the next update has to redo
enum { CHANGED_PITCH = 1, CHANGED_VOLUME = 2, CHANGED_ALL = 0xFFFF };

// Streams are read in blocks of this size
enum { STREAM_BLOCK_SIZE = 0x4000 };

// A sound of the loaded bank
struct SoundData {
    /* 0x00 */ unsigned int m_address;  // in the disc file if streamed, else in sound memory
    /* 0x04 */ unsigned int m_size;
    /* 0x08 */ unsigned int m_flags;  // SOUND_
    /* 0x0C */ unsigned int m_sampleCount;
    /* 0x10 */ unsigned int m_nibbleCount;
    /* 0x14 */ AXPBADPCM m_adpcm;
    /* 0x3C */ AXPBADPCMLOOP m_adpcmLoop;
    /* 0x42 */ unsigned short m_pad;
};

// A name of a sound, with the settings it's played with
struct SoundNameEntry {
    /* 0x00 */ const char* m_name;
    /* 0x04 */ unsigned int m_soundIndex;
    /* 0x08 */ unsigned int m_flags;  // SOUND_
    /* 0x0C */ float m_volume;
    /* 0x10 */ float m_pitch;
    /* 0x14 */ float m_minDistance;  // the pan if it isn't positional
    /* 0x18 */ float m_maxDistance;
};

struct VoiceSlot;
struct SoundStream;

// A sound on a voice; a stereo sound's two form a ring, and most methods act on the whole ring
struct VoiceHandle {
    // With another handle, joins that one's ring
    void Init(SoundData* a_sound, SoundStream* a_stream, VoiceSlot* a_voice, VoiceHandle* a_with);

    void Free();  // stops the voices and frees the ring
    void Pause();
    void Resume();
    void SetPan(float a_pan);
    void SetStereoPan();  // full left and full right
    void SetVolume(float a_volume);
    void SetPitch(float a_pitch);
    // Whether the streams have read enough to start
    bool IsReady();
    SoundStream* GetStream() { return m_stream; }

    /* 0x00 */ SoundData* m_sound;
    /* 0x04 */ SoundStream* m_stream;
    /* 0x08 */ VoiceSlot* m_voice;
    /* 0x0C */ VoiceHandle* m_next;
};

// A transform whose flags start cleared
struct ClearedTransform : public Transform {
    ClearedTransform() { m_flags = 0; }
};

// The hash table of the sounds' names
struct SoundNameTable : public HashTable {
    SoundNameTable(unsigned int min, unsigned int (*hash)(const void* key),
                   int (*compare)(const void* first, const void* second))
        : HashTable(min, hash, compare) {}
};

// One of the DSP's voices
struct VoiceSlot {
    /* 0x00 */ unsigned int m_state;  // VOICE_
    /* 0x04 */ AXVPB* m_voice;
    /* 0x08 */ VoiceHandle* m_handle;
};

// A buffer of a stream being read from disc
struct DiscBuffer {
    /* 0x00 */ unsigned int m_state;  // BUFFER_
    /* 0x04 */ DVDFileInfo m_file;
    /* 0x40 */ bool m_isOpen;
};

// A sound streamed from disc through two buffers of a block each
struct SoundStream {
    void Stop();
    // Reads the next block, or copies a read one to sound memory
    void Update();

    /* 0x00 */ int m_state;  // STREAM_
    /* 0x04 */ int m_blocksCopied;
    /* 0x08 */ int m_blockPlaying;
    /* 0x0C */ int m_lastBlock;
    /* 0x10 */ ARQRequest m_request;
    /* 0x30 */ unsigned int m_buffer;      // in main memory
    /* 0x34 */ unsigned int m_aramBuffer;  // in sound memory
    /* 0x38 */ SoundData* m_sound;
    /* 0x3C */ VoiceHandle* m_handle;
    /* 0x40 */ PlayingSound* m_playing;
    /* 0x44 */ DiscBuffer m_buffers[2];
    /* 0xCC */ int m_bufferBlocks[2];
};

// A sound being played
struct PlayingSound {
    // Each Source pointer, when set, is copied into the value before it every update
    /* 0x00 */ PlayingSound* m_next;
    /* 0x04 */ VoiceHandle* m_handle;
    /* 0x08 */ SoundEventCallback m_callback;
    /* 0x0C */ void* m_callbackData;
    /* 0x10 */ Vector3 m_position;
    /* 0x1C */ const Vector3* m_positionSource;
    /* 0x20 */ Vector3 m_velocity;
    /* 0x2C */ const Vector3* m_velocitySource;
    /* 0x30 */ float m_pitch;
    /* 0x34 */ float m_volume;
    /* 0x38 */ float m_masterLevel;
    /* 0x3C */ float m_currentVolume;  // after level, fade and distance
    /* 0x40 */ float m_pan;
    /* 0x44 */ float m_currentPitch;
    /* 0x48 */ float m_minDistance;
    /* 0x4C */ float m_maxDistance;
    /* 0x50 */ float m_fade;            // 0 to 1
    /* 0x54 */ float m_fadeRate;        // per second
    /* 0x58 */ unsigned short m_changed;  // CHANGED_
    /* 0x5A */ bool m_hasVelocity;
    /* 0x5B */ bool m_hasPosition;
    /* 0x5C */ bool m_isAudible;
    /* 0x5D */ bool m_isFadingIn;
    /* 0x5E */ bool m_isFadingOut;
    /* 0x5F */ bool m_isPaused;
    /* 0x60 */ bool m_wasPaused;  // was already paused before everything was
    /* 0x61 */ bool m_isMusic;
    /* 0x62 */ bool m_isStreamed;
    /* 0x63 */ bool m_isStarting;  // waiting for its stream's data
    /* 0x64 */ bool m_hasStarted;
};

// Sounds loaded into sound memory (or streamed from disc) and played on the DSP's voices
class GCSoundSystem : public SoundSystem {
public:
    GCSoundSystem();
    virtual ~GCSoundSystem();
    virtual bool LoadBank(const char* a_name);
    virtual void UnloadBank();
    virtual bool GetSoundInfo(const char* a_name, unsigned int* a_flags, float* a_min, float* a_max,
                              float* a_length, float* a_volume, float* a_pitch);
    virtual PlayingSound* Play(const char* a_name, SoundEventCallback a_callback,
                               void* a_data, float a_fade);
    virtual void Stop(PlayingSound* a_sound, float a_fade);
    virtual void Pause(PlayingSound* a_sound);
    virtual void Resume(PlayingSound* a_sound);
    virtual void ClearCallback(PlayingSound* a_sound);
    virtual void SetPitch(PlayingSound* a_sound, float a_pitch);
    virtual void SetVolume(PlayingSound* a_sound, float a_volume);
    virtual void SetLevel(PlayingSound* a_sound, float a_level);
    virtual void SetPosition(PlayingSound* a_sound, const Vector3* a_position);
    virtual void AttachPosition(PlayingSound* a_sound, const Vector3* a_position);
    virtual void ClearPosition(PlayingSound* a_sound);
    virtual bool IsPositional(PlayingSound* a_sound);
    virtual void SetVelocity(PlayingSound* a_sound, const Vector3* a_velocity);
    virtual void AttachVelocity(PlayingSound* a_sound, const Vector3* a_velocity);
    virtual void ClearVelocity(PlayingSound* a_sound);
    virtual bool HasVelocity(PlayingSound* a_sound);
    virtual void SetReverb(PlayingSound* a_sound, int a_reverb, float a_value1, float a_value2,
                           float a_value3);
    virtual bool IsAudible(PlayingSound* a_sound);
    virtual void SetListenerPosition(const RwV3d* a_position);
    virtual void AttachListenerPosition(const RwV3d* a_position);
    virtual void SetListenerVelocity(const RwV3d* a_velocity);
    virtual void AttachListenerVelocity(const RwV3d* a_velocity);
    virtual void SetListenerTransform(const Transform* a_matrix);
    virtual void AttachListenerTransform(const Transform* a_matrix);
    virtual void ResetListener();
    virtual void Update(float a_dt);
    virtual void SetSFXVolume(float a_volume);
    virtual void SetMusicVolume(float a_volume);
    virtual float GetSFXVolume();
    virtual float GetMusicVolume();
    virtual void SetDopplerFactor(float a_factor);
    virtual void SetPanDistance(float a_distance);
    virtual void PauseAll();
    virtual void ResumeAll();
    virtual void StopAll(bool a_wait);
    virtual void SetMasterLevel(float a_level);
    virtual bool IsStereo();
    virtual void SetStereo(bool a_stereo);

    void InitSilence();  // clears a block of sound memory
    void InitStreams();
    void UpdateStreams();
    int CountStreams();  // the streams in use
    // Starts a sound (and its stereo pair) on voices
    VoiceHandle* StartVoice(float a_pan, SoundData* a_sound, unsigned char a_positional);
    // Called from the DSP's callback
    void UpdateVoices();

    /* 0x04 */ float m_musicVolume;
    /* 0x08 */ float m_sfxVolume;
    /* 0x0C */ float m_dopplerFactor;
    /* 0x10 */ float m_panDistance;  // closer than this, sounds are panned less
    /* 0x14 */ float m_masterLevel;
    /* 0x18 */ bool m_isStereo;
    /* 0x1C */ PlayingSound* m_playing;  // list of the sounds playing
    /* 0x20 */ VoiceSlot m_voices[AX_MAX_VOICES];
    // The listener, each value with the pointer it follows (or NULL)
    /* 0x320 */ Vector3 m_listenerPosition;
    /* 0x32C */ const RwV3d* m_listenerPositionSource;
    /* 0x330 */ Vector3 m_listenerVelocity;
    /* 0x33C */ const RwV3d* m_listenerVelocitySource;
    /* 0x340 */ ClearedTransform m_listener;
    /* 0x380 */ const Transform* m_listenerSource;
    /* 0x384 */ int unk384[3];  // never used
    /* 0x390 */ String unk390;  // never used
    // The loaded bank
    /* 0x394 */ void* m_bankData;
    /* 0x398 */ unsigned int m_soundCount;
    /* 0x39C */ SoundData* m_sounds;
    /* 0x3A0 */ unsigned int m_nameCount;
    /* 0x3A4 */ SoundNameEntry* m_names;
    /* 0x3A8 */ SoundNameTable m_nameTable;
    /* 0x3C4 */ unsigned int m_silenceAddress;  // of silence in sound memory
    /* 0x3C8 */ int m_streamFile;                // disc entry of the streamed sounds
    /* 0x3CC */ void* m_streamBuffers;
    /* 0x3D0 */ SoundStream m_streams[6];
};

#endif
