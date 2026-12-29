// The file name is made up (the original's isn't known).
// The GameCube's sound system: loads a bank of sounds into sound memory (the long ones are streamed
// from disc), plays them on the DSP's voices and places them around the listener (volume by
// distance, pan by angle, pitch by speed). The names are made up; unknown things keep their address
// names.
#include "engine/sound/GCSoundSystem.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/Streams.h"
#include "engine/macros.h"
#include "dolphin/ai.h"
#include "dolphin/mix.h"
#include "dolphin/vi.h"
#include "game/movies/HVQM4PlayerEx.h"
#include "dolphin/gx.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

inline Vector3::Vector3() {}

// Whether the disc is busy
bool IsResetting();
// The disc's entry number of a file
int GetFileNumber(const char* name);

static GCSoundSystem* s_gcSoundSystem;
// Zeros, copied to sound memory at the end of a stream
static void* s_silence;
// Waits for a copy to sound memory
static OSThreadQueue s_copyQueue;
static volatile bool s_copyDone;

#pragma explicit_zero_data on
// The ranges of a sound's values
float g_minPan = 0.0f;
float g_maxPan = 1.0f;
float g_minVolume = 0.0f;
float g_maxVolume = 1.0f;
float g_minLevel = 0.0f;
float g_maxLevel = 1.0f;
float g_minMasterLevel = 0.0f;
float g_maxMasterLevel = 1.0f;
#pragma explicit_zero_data off

// 0x8007164C
// The DSP's frame callback
static void AudioFrameCallback() {
    if (s_gcSoundSystem != 0) {
        s_gcSoundSystem->UpdateVoices();
        s_gcSoundSystem->UpdateStreams();
    }
    MIXUpdateSettings();
}

static unsigned int HashSoundName(const void* key);
static int CompareSoundNames(const void* first, const void* second);
static void VoiceDropped(void* voice);

// 0x80071684
GCSoundSystem::GCSoundSystem() : m_nameTable(0x80, HashSoundName, CompareSoundNames) {
    s_gcSoundSystem = this;
    for (int i = 0; i < ARRAY_SIZE(m_voices); i++) {
        m_voices[i].m_state = VOICE_UNUSED;
        m_voices[i].m_voice = 0;
        m_voices[i].m_handle = 0;
    }
    m_musicVolume = 1.0f;
    m_sfxVolume = 1.0f;
    m_dopplerFactor = 1.0f;
    m_panDistance = 6.0f;
    m_masterLevel = 1.0f;
    m_isStereo = true;
    m_streamFile = -1;
    m_bankData = 0;
    m_sounds = 0;
    m_names = 0;
    m_soundCount = 0;
    m_nameCount = 0;
    m_playing = 0;
    s_silence = MemAlloc(0x4000, 0);
    memset(s_silence, 0, 0x4000);
    InitStreams();
    ResetListener();
    AIInit(0);
    ARInit(0, 0);
    ARQInit();
    InitSilence();
    AXInit();
    MIXInit();
    AXRegisterCallback(AudioFrameCallback);
}

// 0x80071890
GCSoundSystem::~GCSoundSystem() {
    UnloadBank();
    free(m_streamBuffers);
    MemFree(s_silence);
    s_silence = 0;
    AXRegisterCallback(0);
    MIXQuit();
    AXQuit();
    ARQReset();
    ARReset();
    AIReset();
    if (s_gcSoundSystem == this) {
        s_gcSoundSystem = 0;
    }
}

// 0x80071974
// A copy to sound memory finished
static void SoundCopyDone(u32 a_request) {
    s_copyDone = true;
    OSWakeupThread(&s_copyQueue);
}

// Copies size bytes to sound memory at dest, and waits for it
static inline void CopyToSoundMemory(ARQRequest* a_request, u32 a_source, u32 a_dest, u32 a_size) {
    BOOL level = OSDisableInterrupts();
    s_copyDone = false;
    ARQPostRequest(a_request, 0, 0, 1, a_source, a_dest, a_size, SoundCopyDone);
    while (!s_copyDone) {
        OSSleepThread(&s_copyQueue);
    }
    OSRestoreInterrupts(level);
}

// 0x800719A0
void GCSoundSystem::InitSilence() {
    ARQRequest request;
    unsigned char buffer[0x1000 + 0x1F];
    m_silenceAddress = 0x1800002;
    unsigned char* zero = (unsigned char*)(((u32)buffer + 0x1F) & ~0x1F);
    memset(zero, 0, 0x1000);
    DCStoreRange(zero, 0x1000);
    CopyToSoundMemory(&request, (u32)zero, 0xC00000, 0x1000);
}

// The header of a bank of sounds
struct SoundBankHeader {
    /* 0x00 */ unsigned int m_magic;
    /* 0x04 */ unsigned int m_headerSize;
    /* 0x08 */ unsigned int m_fileSize;
    /* 0x0C */ unsigned int m_samplesStart;
    /* 0x10 */ unsigned int m_samplesEnd;
    /* 0x14 */ unsigned int m_soundCount;
    /* 0x18 */ unsigned int m_nameCount;
};

// 0x80071A4C
// Loads a bank of sounds
bool GCSoundSystem::LoadBank(const char* a_name) {
    UnloadBank();
    ArchiveFile file;
    if (!file.Open(a_name, ARCHIVE_OPEN_READ)) {
        return false;
    }
    unsigned int start = file.m_start;
    String archive(GetArchiveName(a_name));
    m_streamFile = GetFileNumber(archive.m_chars);
    SoundBankHeader header;
    if (file.Read(&header, sizeof(header)) != sizeof(header)) {
        return false;
    }
    if (header.m_magic != 'gcsp') {
        return false;
    }
    m_bankData = MemAlloc(header.m_headerSize, 0);
    if (file.Read(m_bankData, header.m_headerSize - sizeof(header)) != header.m_headerSize - sizeof(header)) {
        UnloadBank();
        return false;
    }
    m_sounds = (SoundData*)m_bankData;
    m_names = (SoundNameEntry*)(m_sounds + header.m_soundCount);
    char* strings = (char*)(m_names + header.m_nameCount);
    unsigned int size = header.m_samplesEnd - header.m_samplesStart;
    if (size > 0x3CF000) {
        UnloadBank();
        return false;
    }
    if (size != 0) {
        file.Seek(header.m_samplesStart, 0);
        void* buffer = malloc(size + 0x20);
        if (buffer != 0) {
            u32 aligned = ((u32)buffer + 0x1F) & ~0x1F;
            if (file.Read((void*)aligned, size) == size) {
                ARQRequest request;
                CopyToSoundMemory(&request, aligned, 0xC31000, size);
            } else {
                free(buffer);
                UnloadBank();
                return false;
            }
            free(buffer);
        } else {
            UnloadBank();
            return false;
        }
    }
    for (unsigned int i = 0; i < header.m_soundCount; i++) {
        SoundData* sound = &m_sounds[i];
        if (sound->m_flags & SOUND_STREAMED) {
            sound->m_address += start;
        } else {
            // In the DSP's addresses (nibbles)
            sound->m_address = ((sound->m_address + 0xC31000) - header.m_samplesStart) * 2 + 2;
        }
    }
    for (int i = 0; i < ARRAY_SIZE(m_streams); i++) {
        for (int j = 0; j < ARRAY_SIZE(m_streams[i].m_buffers); j++) {
            DiscBuffer* discBuffer = &m_streams[i].m_buffers[j];
            DVDFastOpen(m_streamFile, &discBuffer->m_file);
            discBuffer->m_file.cb.userData = &discBuffer->m_state;
            discBuffer->m_isOpen = true;
        }
    }
    for (unsigned int i = 0; i < header.m_nameCount; i++) {
        SoundNameEntry* entry = &m_names[i];
        // The file has the name's offset in the strings
        entry->m_name = (const char*)((unsigned int)entry->m_name + (unsigned int)strings);
        m_nameTable.Insert((void*)entry->m_name, entry, false);
    }
    m_soundCount = header.m_soundCount;
    m_nameCount = header.m_nameCount;
    return true;
}

// 0x80071E7C
// Stops everything and frees the bank
void GCSoundSystem::UnloadBank() {
    StopAll(true);
    for (int i = 0; i < ARRAY_SIZE(m_streams); i++) {
        if (m_streams[i].m_state == STREAM_PLAYING) {
            m_streams[i].Stop();
        }
    }
    for (int i = 0; i < 0x78 && CountStreams() != 0; i++) {
        VIWaitForRetrace();
    }
    for (int i = 0; i < ARRAY_SIZE(m_streams); i++) {
        for (int j = 0; j < ARRAY_SIZE(m_streams[i].m_buffers); j++) {
            DiscBuffer* buffer = &m_streams[i].m_buffers[j];
            if (buffer->m_isOpen) {
                DVDClose(&buffer->m_file);
                buffer->m_isOpen = false;
            }
        }
    }
    m_nameTable.Clear();
    if (m_bankData != 0) {
        MemFree(m_bankData);
        m_bankData = 0;
        m_sounds = 0;
        m_names = 0;
        m_soundCount = 0;
        m_nameCount = 0;
    }
    m_masterLevel = 1.0f;
}

// 0x80071F90
// The settings of a named sound (null pointers are skipped)
bool GCSoundSystem::GetSoundInfo(const char* a_name, unsigned int* a_flags, float* a_min, float* a_max,
                                 float* a_length, float* a_volume, float* a_pitch) {
    String key(a_name);
    key.ToLower();
    SoundNameEntry* entry = (SoundNameEntry*)m_nameTable.Find(key.m_chars);
    if (entry == 0) {
        return false;
    }
    SoundData* sound = &m_sounds[entry->m_soundIndex];
    if (sound == 0) {
        return false;
    }
    if (a_flags != 0) {
        *a_flags = sound->m_flags | entry->m_flags;
    }
    if (a_min != 0) {
        *a_min = (entry->m_flags & SOUND_POSITIONAL) ? entry->m_minDistance : 0.0f;
    }
    if (a_max != 0) {
        *a_max = (entry->m_flags & SOUND_POSITIONAL) ? entry->m_maxDistance : 0.0f;
    }
    if (a_length != 0) {
        *a_length = sound->m_sampleCount / 22050.0f;
    }
    if (a_volume != 0) {
        *a_volume = entry->m_volume;
    }
    if (a_pitch != 0) {
        *a_pitch = entry->m_pitch;
    }
    return true;
}

// 0x800720F0
// Plays a named sound, fading it in over fade seconds
PlayingSound* GCSoundSystem::Play(const char* a_name, SoundEventCallback a_callback,
                                  void* a_data, float a_fade) {
    String key(a_name);
    key.ToLower();
    SoundNameEntry* entry = (SoundNameEntry*)m_nameTable.Find(key.m_chars);
    if (entry == 0) {
        return 0;
    }
    if (&m_sounds[entry->m_soundIndex] == 0) {
        return 0;
    }
    const bool positional = (entry->m_flags & SOUND_POSITIONAL) != 0;
    float pan = positional ? 0.5f : Clamp(entry->m_minDistance, g_minPan, g_maxPan);
    VoiceHandle* handle = StartVoice(pan, &m_sounds[entry->m_soundIndex], positional);
    if (handle == 0) {
        return 0;
    }
    PlayingSound* sound = (PlayingSound*)MemAlloc(sizeof(PlayingSound), 0);
    sound->m_handle = handle;
    sound->m_position.x = 0.0f;
    sound->m_position.y = 0.0f;
    sound->m_position.z = 0.0f;
    sound->m_positionSource = 0;
    sound->m_velocity.x = 0.0f;
    sound->m_velocity.y = 0.0f;
    sound->m_velocity.z = 0.0f;
    sound->m_velocitySource = 0;
    sound->m_pitch = 0.0f;
    sound->m_volume = 1.0f;
    sound->m_masterLevel = m_masterLevel;
    sound->m_pan = pan;
    sound->m_currentVolume = 1.0f;
    sound->m_currentPitch = 0.0f;
    sound->m_isMusic = (handle->m_sound->m_flags & SOUND_MUSIC) != 0;
    if (entry->m_flags & SOUND_POSITIONAL) {
        sound->m_minDistance = entry->m_minDistance;
        sound->m_maxDistance = entry->m_maxDistance;
    } else {
        sound->m_minDistance = 0.0f;
        sound->m_maxDistance = 0.0f;
    }
    sound->m_hasPosition = (entry->m_flags & SOUND_POSITIONAL) != 0;
    sound->m_hasVelocity = (entry->m_flags & SOUND_DOPPLER) != 0;
    if (handle->m_stream != 0) {
        handle->m_stream->m_playing = sound;
        sound->m_isStarting = true;
        sound->m_isStreamed = true;
        sound->m_hasStarted = false;
    } else {
        sound->m_isStarting = true;
        sound->m_isStreamed = false;
        sound->m_hasStarted = true;
    }
    sound->m_isAudible = true;
    sound->m_isPaused = false;
    sound->m_wasPaused = false;
    sound->m_isFadingOut = false;
    if (a_fade >= 0.1f) {
        sound->m_fade = 0.0f;
        sound->m_isFadingIn = true;
        sound->m_fadeRate = 1.0f / a_fade;
    } else {
        sound->m_isFadingIn = false;
        sound->m_fade = 1.0f;
        sound->m_fadeRate = 0.0f;
    }
    sound->m_callback = a_callback;
    sound->m_callbackData = a_data;
    sound->m_changed = CHANGED_ALL;
    sound->m_next = m_playing;
    m_playing = sound;
    return sound;
}

// 0x80072378
// Stops a sound, fading it out over fade seconds
void GCSoundSystem::Stop(PlayingSound* a_sound, float a_fade) {
    if (a_sound->m_handle == 0) {
        return;
    }
    if (a_fade >= 0.1f) {
        a_sound->m_isFadingIn = false;
        a_sound->m_isFadingOut = true;
        a_sound->m_fadeRate = 1.0f / a_fade;
    } else {
        a_sound->m_handle->Free();
        a_sound->m_handle = 0;
    }
}

// 0x800723E8
void GCSoundSystem::Pause(PlayingSound* a_sound) {
    if (a_sound->m_handle == 0 || a_sound->m_isPaused) {
        return;
    }
    a_sound->m_isPaused = true;
    if (!a_sound->m_isStarting) {
        a_sound->m_handle->Pause();
    }
    if (a_sound->m_callback != 0) {
        a_sound->m_callback(a_sound, a_sound->m_callbackData, SOUND_PAUSED);
    }
}

// 0x80072468
void GCSoundSystem::Resume(PlayingSound* a_sound) {
    if (a_sound->m_handle == 0 || !a_sound->m_isPaused) {
        return;
    }
    a_sound->m_isPaused = false;
    if (!a_sound->m_isStarting) {
        a_sound->m_handle->Resume();
    }
    if (a_sound->m_callback != 0) {
        a_sound->m_callback(a_sound, a_sound->m_callbackData, SOUND_RESUMED);
    }
}

// 0x800724E8
void GCSoundSystem::ClearCallback(PlayingSound* a_sound) {
    a_sound->m_callback = 0;
}

// 0x800724F4
void GCSoundSystem::SetPitch(PlayingSound* a_sound, float a_pitch) {
    a_sound->m_pitch = a_pitch;
    a_sound->m_changed |= CHANGED_PITCH;
}

// 0x80072508
void GCSoundSystem::SetVolume(PlayingSound* a_sound, float a_volume) {
    a_sound->m_volume = Clamp(a_volume, g_minVolume, g_maxVolume);
    a_sound->m_changed |= CHANGED_VOLUME;
}

// 0x80072540
void GCSoundSystem::SetLevel(PlayingSound* a_sound, float a_level) {
    a_sound->m_masterLevel = Clamp(a_level, g_minLevel, g_maxLevel);
    a_sound->m_changed |= CHANGED_VOLUME;
}

// 0x80072578
void GCSoundSystem::SetPosition(PlayingSound* a_sound, const Vector3* a_position) {
    a_sound->m_hasPosition = true;
    a_sound->m_position = *a_position;
}

// 0x8007259C
void GCSoundSystem::AttachPosition(PlayingSound* a_sound, const Vector3* a_position) {
    a_sound->m_positionSource = a_position;
    if (a_position == 0) {
        a_sound->m_hasPosition = false;
        return;
    }
    a_sound->m_hasPosition = true;
}

// 0x800725C0
void GCSoundSystem::ClearPosition(PlayingSound* a_sound) {
    a_sound->m_hasPosition = false;
    a_sound->m_positionSource = 0;
}

// 0x800725D0
bool GCSoundSystem::IsPositional(PlayingSound* a_sound) {
    return a_sound->m_hasPosition;
}

// 0x800725D8
void GCSoundSystem::SetVelocity(PlayingSound* a_sound, const Vector3* a_velocity) {
    a_sound->m_hasVelocity = true;
    a_sound->m_velocity = *a_velocity;
}

// 0x800725FC
void GCSoundSystem::AttachVelocity(PlayingSound* a_sound, const Vector3* a_velocity) {
    a_sound->m_velocitySource = a_velocity;
    if (a_velocity == 0) {
        a_sound->m_hasVelocity = false;
        return;
    }
    a_sound->m_hasVelocity = true;
}

// 0x80072620
void GCSoundSystem::ClearVelocity(PlayingSound* a_sound) {
    a_sound->m_hasVelocity = false;
    a_sound->m_velocitySource = 0;
}

// 0x80072630
bool GCSoundSystem::HasVelocity(PlayingSound* a_sound) {
    return a_sound->m_hasVelocity;
}

// 0x80072638
// Reverb isn't implemented
void GCSoundSystem::SetReverb(PlayingSound* a_sound, int a_reverb, float a_value1, float a_value2,
                              float a_value3) {
    if (a_sound->m_isStreamed) {
        return;
    }
}

// 0x80072644
bool GCSoundSystem::IsAudible(PlayingSound* a_sound) {
    return a_sound->m_isAudible;
}

// 0x8007264C
void GCSoundSystem::ResetListener() {
    m_listener.m_right.x = 1.0f;
    m_listener.m_up.x = 0.0f;
    m_listener.m_at.x = 0.0f;
    m_listener.m_pos.x = 0.0f;
    m_listener.m_right.y = 0.0f;
    m_listener.m_up.y = 1.0f;
    m_listener.m_at.y = 0.0f;
    m_listener.m_pos.y = 0.0f;
    m_listener.m_right.z = 0.0f;
    m_listener.m_up.z = 0.0f;
    m_listener.m_at.z = 1.0f;
    m_listener.m_pos.z = 0.0f;
    m_listener.m_flags = 0;
    m_listener.m_pad1 = 0;
    m_listener.m_pad2 = 0;
    m_listener.m_pad3 = 0;
    m_listenerPosition.x = 0.0f;
    m_listenerPosition.y = 0.0f;
    m_listenerPosition.z = 0.0f;
    m_listenerVelocity.x = 0.0f;
    m_listenerVelocity.y = 0.0f;
    m_listenerVelocity.z = 0.0f;
    m_listenerSource = 0;
    m_listenerPositionSource = 0;
    m_listenerVelocitySource = 0;
}

// 0x800726C0
void GCSoundSystem::SetListenerPosition(const RwV3d* a_position) {
    m_listenerPosition = *a_position;
}

// 0x800726DC
void GCSoundSystem::AttachListenerPosition(const RwV3d* a_position) {
    m_listenerPositionSource = a_position;
}

// 0x800726E4
void GCSoundSystem::SetListenerVelocity(const RwV3d* a_velocity) {
    m_listenerVelocity = *a_velocity;
}

// 0x80072700
void GCSoundSystem::AttachListenerVelocity(const RwV3d* a_velocity) {
    m_listenerVelocitySource = a_velocity;
}

// 0x80072708
void GCSoundSystem::SetListenerTransform(const Transform* a_matrix) {
    m_listener.Transform::operator=(*a_matrix);
    TransformInvertRigid(&m_listener);
}

// 0x800727B0
void GCSoundSystem::AttachListenerTransform(const Transform* a_matrix) {
    m_listenerSource = a_matrix;
}

// 0x800727B8
// The update: restarts and starts sounds, fades them, places them and drops the finished ones
void GCSoundSystem::Update(float a_dt) {
    // Through a reference, as Vector3's operator= does (written this way to match)
    if (m_listenerPositionSource != 0) {
        const RwV3d& position = *m_listenerPositionSource;
        m_listenerPosition.x = position.x;
        m_listenerPosition.y = position.y;
        m_listenerPosition.z = position.z;
    }
    if (m_listenerVelocitySource != 0) {
        const RwV3d& velocity = *m_listenerVelocitySource;
        m_listenerVelocity.x = velocity.x;
        m_listenerVelocity.y = velocity.y;
        m_listenerVelocity.z = velocity.z;
    }
    const Transform* matrix = m_listenerSource;
    if (matrix != 0) {
        m_listener.m_right.x = matrix->m_right.x;
        m_listener.m_up.x = matrix->m_up.x;
        m_listener.m_at.x = matrix->m_at.x;
        m_listener.m_pos.x = matrix->m_pos.x;
        m_listener.m_right.y = matrix->m_right.y;
        m_listener.m_up.y = matrix->m_up.y;
        m_listener.m_at.y = matrix->m_at.y;
        m_listener.m_pos.y = matrix->m_pos.y;
        m_listener.m_right.z = matrix->m_right.z;
        m_listener.m_up.z = matrix->m_up.z;
        m_listener.m_at.z = matrix->m_at.z;
        m_listener.m_pos.z = matrix->m_pos.z;
        TransformInvertRigid(&m_listener);
    }
    for (PlayingSound* sound = m_playing; sound != 0; sound = sound->m_next) {
        VoiceHandle* handle = sound->m_handle;
        if (handle == 0) {
            continue;
        }
        if (handle->m_voice == 0) {
            // The voices have ended, or the DSP took one: a looped stream starts again
            if (sound->m_isStreamed && (handle->m_sound->m_flags & SOUND_LOOPED)) {
                SoundData* data = handle->m_sound;
                handle->Free();
                //! @bug: the new stream isn't given the sound (Play sets its m_playing), so from
                //! the second time through, an underrun stops the voices and StopRing can't mark the
                //! sound to resume: it stays silent until it's paused and resumed
                sound->m_handle = StartVoice(sound->m_pan, data, sound->m_hasPosition);
#if FIX_BUGS
                if (sound->m_handle != 0 && sound->m_handle->m_stream != 0) {
                    sound->m_handle->m_stream->m_playing = sound;
                }
#endif
                sound->m_isStarting = true;
                sound->m_changed = CHANGED_ALL;
            } else {
                handle->Free();
                sound->m_handle = 0;
            }
        } else if (sound->m_isStarting && handle->IsReady()) {
            if (!sound->m_isPaused) {
                sound->m_isStarting = false;
                sound->m_handle->Resume();
            }
            if (!sound->m_hasStarted && sound->m_callback != 0) {
                sound->m_callback(sound, sound->m_callbackData, SOUND_STARTED);
            }
            sound->m_hasStarted = true;
        }
        if (sound->m_handle == 0) {
            continue;
        }
        if (sound->m_hasPosition) {
            sound->m_changed |= CHANGED_VOLUME;
            if (sound->m_positionSource != 0) {
                sound->m_position = *sound->m_positionSource;
            }
        }
        if (sound->m_hasVelocity) {
            sound->m_changed |= CHANGED_PITCH;
            if (sound->m_velocitySource != 0) {
                sound->m_velocity = *sound->m_velocitySource;
            }
        }
        if (sound->m_isFadingIn) {
            sound->m_fade = a_dt * sound->m_fadeRate + sound->m_fade;
            if (sound->m_fade >= 1.0f) {
                sound->m_isFadingIn = false;
                sound->m_fade = 1.0f;
            }
            sound->m_changed |= CHANGED_VOLUME;
        } else if (sound->m_isFadingOut) {
            sound->m_fade = -(a_dt * sound->m_fadeRate - sound->m_fade);
            if (sound->m_fade <= 0.0f) {
                sound->m_isFadingOut = false;
                sound->m_fade = 0.0f;
                sound->m_handle->Free();
                sound->m_handle = 0;
                continue;
            }
            sound->m_changed |= CHANGED_VOLUME;
        }
        if (sound->m_changed & CHANGED_VOLUME) {
            sound->m_currentVolume = sound->m_volume * sound->m_masterLevel * sound->m_fade;
            if (sound->m_hasPosition) {
                sound->m_pan = 0.5f;
                float dx = sound->m_position.x - m_listenerPosition.x;
                float dy = sound->m_position.y - m_listenerPosition.y;
                float dz = sound->m_position.z - m_listenerPosition.z;
                float distance = sqrtf(dx * dx + dy * dy + dz * dz);
                if (distance > sound->m_maxDistance) {
                    sound->m_isAudible = false;
                    sound->m_currentVolume = 0.0f;
                } else {
                    sound->m_isAudible = true;
                    if (distance > sound->m_minDistance) {
                        sound->m_currentVolume *= 1.0f - (distance - sound->m_minDistance) /
                                                             (sound->m_maxDistance - sound->m_minDistance);
                    }
                    if (m_isStereo) {
                        float side = dz * m_listener.m_at.x + (dx * m_listener.m_right.x + dy * m_listener.m_up.x);
                        float front = dz * m_listener.m_at.z + (dx * m_listener.m_right.z + dy * m_listener.m_up.z);
                        if (fabsf(side) > 0.01f) {
                            float angle = atan2(side, fabsf(front));
                            float pan = -(float)sin(angle);
                            if (distance < m_panDistance) {
                                pan *= distance / m_panDistance;
                            }
                            sound->m_pan = 0.5f * pan + 0.5f;
                        }
                        sound->m_handle->SetPan(sound->m_pan);
                    }
                }
            }
            if (sound->m_isMusic) {
                sound->m_currentVolume *= m_musicVolume;
            } else {
                sound->m_currentVolume *= m_sfxVolume;
            }
            sound->m_handle->SetVolume(sound->m_currentVolume);
        }
        if (sound->m_changed & CHANGED_PITCH) {
            sound->m_currentPitch = sound->m_pitch;
            if (sound->m_hasVelocity) {
                float speed = 0.0f;
                if (sound->m_hasPosition) {
                    Vector3 direction = sound->m_position;
                    direction -= m_listenerPosition;
                    if (fabsf(direction.x) > 0.001f || fabsf(direction.z) > 0.001f) {
                        Normalize(direction);
                        Vector3 relative = sound->m_velocity;
                        relative -= m_listenerVelocity;
                        speed = -1.0f * Dot(relative, direction);
                    }
                } else {
                    Vector3 relative = sound->m_velocity;
                    relative -= m_listenerVelocity;
                    speed = sqrtf(relative.LengthSquared());
                }
                sound->m_currentPitch = 0.033f * (speed * m_dopplerFactor) + sound->m_currentPitch;
            }
            sound->m_handle->SetPitch(sound->m_currentPitch);
        }
        sound->m_changed = 0;
    }
    // Takes the sounds that stopped off the list and tells their callbacks
    PlayingSound* done = 0;
    PlayingSound* sound = m_playing;
    PlayingSound* current;
    m_playing = 0;
    while (sound != 0) {
        current = sound;
        sound = sound->m_next;
        if (current->m_handle == 0) {
            current->m_next = done;
            done = current;
        } else {
            current->m_next = m_playing;
            m_playing = current;
        }
    }
    while (done != 0) {
        current = done;
        done = done->m_next;
        if (current->m_callback != 0) {
            current->m_callback(current, current->m_callbackData, SOUND_STOPPED);
        }
        MemFree(current);
    }
}

static inline float ClampVolume(float a_value) {
    if (a_value > 1.0f) {
        a_value = 1.0f;
    } else if (a_value < 0.0f) {
        a_value = 0.0f;
    }
    return a_value;
}

// 0x800730DC
// Sets the volume of the sound effects
void GCSoundSystem::SetSFXVolume(float a_volume) {
    m_sfxVolume = ClampVolume(a_volume);
    for (PlayingSound* sound = m_playing; sound != 0; sound = sound->m_next) {
        if (!sound->m_isMusic) {
            sound->m_changed |= CHANGED_VOLUME;
        }
    }
}

// 0x80073134
// Sets the volume of the music
void GCSoundSystem::SetMusicVolume(float a_volume) {
    m_musicVolume = ClampVolume(a_volume);
    for (PlayingSound* sound = m_playing; sound != 0; sound = sound->m_next) {
        if (sound->m_isMusic) {
            sound->m_changed |= CHANGED_VOLUME;
        }
    }
}

// 0x8007318C
float GCSoundSystem::GetSFXVolume() {
    return m_sfxVolume;
}

// 0x80073194
float GCSoundSystem::GetMusicVolume() {
    return m_musicVolume;
}

// 0x8007319C
// Sets how strong the Doppler effect is
void GCSoundSystem::SetDopplerFactor(float a_factor) {
    m_dopplerFactor = a_factor;
}

// 0x800731A4
// Sets the distance within which sounds are panned less
void GCSoundSystem::SetPanDistance(float a_distance) {
    m_panDistance = a_distance;
}

// 0x800731AC
// Stops every sound; wait: until they're all gone
void GCSoundSystem::StopAll(bool a_wait) {
    for (PlayingSound* sound = m_playing; sound != 0; sound = sound->m_next) {
        Stop(sound, 0.0f);
    }
    if (a_wait) {
        while (m_playing != 0) {
            Update(0.0f);
        }
    }
}

// 0x80073248
// Pauses every sound, remembering which were paused already
void GCSoundSystem::PauseAll() {
    for (PlayingSound* sound = m_playing; sound != 0; sound = sound->m_next) {
        if (sound->m_isPaused) {
            sound->m_wasPaused = true;
        } else {
            sound->m_wasPaused = false;
            Pause(sound);
        }
    }
}

// 0x800732D4
// Resumes the sounds that PauseAll paused
void GCSoundSystem::ResumeAll() {
    for (PlayingSound* sound = m_playing; sound != 0; sound = sound->m_next) {
        if (!sound->m_wasPaused) {
            Resume(sound);
        }
    }
}

// 0x8007333C
void GCSoundSystem::SetMasterLevel(float a_level) {
    float level = Clamp(a_level, g_minMasterLevel, g_maxMasterLevel);
    m_masterLevel = level;
    for (PlayingSound* sound = m_playing; sound != 0; sound = sound->m_next) {
        sound->m_masterLevel = level;
        sound->m_changed |= CHANGED_VOLUME;
    }
}

// 0x8007338C
bool GCSoundSystem::IsStereo() {
    return m_isStereo;
}

// 0x80073394
// Switches between stereo and mono
void GCSoundSystem::SetStereo(bool a_stereo) {
    if (m_isStereo == a_stereo) {
        return;
    }
    m_isStereo = a_stereo;
    for (PlayingSound* sound = m_playing; sound != 0; sound = sound->m_next) {
        sound->m_changed |= CHANGED_VOLUME;
        // A sound stopped without a fade stays listed until the next update, with no handle. This
        // loop doesn't check for that: switching in such a frame would read through NULL
        if (sound->m_hasPosition) {
            sound->m_handle->SetPan(0.5f);
        } else {
            if (m_isStereo) {
                if (sound->m_handle->m_sound->m_flags & SOUND_STEREO) {
                    sound->m_handle->SetStereoPan();
                } else {
                    sound->m_handle->SetPan(sound->m_pan);
                }
            } else {
                sound->m_handle->SetPan(0.5f);
            }
        }
    }
}

// 0x80073454
void GCSoundSystem::InitStreams() {
    m_streamBuffers = malloc(0x30020);
    u32 buffer = ((u32)m_streamBuffers + 0x1F) & ~0x1F;
    u32 aram = 0xC01000;
    for (int i = 0; i < ARRAY_SIZE(m_streams); i++) {
        m_streams[i].m_playing = 0;
        m_streams[i].m_state = STREAM_FREE;
        m_streams[i].m_buffer = buffer;
        m_streams[i].m_aramBuffer = aram;
        for (int j = 0; j < ARRAY_SIZE(m_streams[i].m_buffers); j++) {
            m_streams[i].m_buffers[j].m_isOpen = false;
        }
        buffer += 0x8000;
        aram += 0x8000;
    }
}

// 0x80073530
void GCSoundSystem::UpdateStreams() {
    for (int i = 0; i < ARRAY_SIZE(m_streams); i++) {
        if (m_streams[i].m_state != STREAM_FREE) {
            m_streams[i].Update();
        }
    }
}

// 0x80073588
// A read from disc finished (or failed)
static void StreamReadDone(s32 a_result, DVDFileInfo* a_info) {
    BOOL level = OSDisableInterrupts();
    unsigned int* state = (unsigned int*)a_info->cb.userData;
    if (*state == BUFFER_READING) {
        if (a_result >= 0) {
            *state = BUFFER_READ;
        } else if (a_result == -1) {
            *state = BUFFER_EMPTY;
        } else if (a_result == -3) {
            *state = BUFFER_EMPTY;
        }
    }
    OSRestoreInterrupts(level);
}

// 0x8007360C
// A copy of a stream's buffer to sound memory finished
static void StreamCopyDone(u32 a_request) {
    BOOL level = OSDisableInterrupts();
    SoundStream* stream = (SoundStream*)((ARQRequest*)a_request)->owner;
    int index = stream->m_blocksCopied % ARRAY_SIZE(stream->m_buffers);
    unsigned int& state = stream->m_buffers[index].m_state;
    if (state != BUFFER_COPYING) {
        OSRestoreInterrupts(level);
        return;
    }
    if (index == 0 && stream->m_handle != 0 && stream->m_handle->m_voice != 0) {
        AXPBADPCMLOOP loop;
        // The first byte of the block is its ADPCM predictor and scale
        loop.loop_pred_scale = *(unsigned char*)(stream->m_buffer + index * STREAM_BLOCK_SIZE);
        loop.loop_yn1 = 0;
        loop.loop_yn2 = 0;
        AXSetVoiceAdpcmLoop(stream->m_handle->m_voice->m_voice, &loop);
    }
    stream->m_bufferBlocks[stream->m_blocksCopied % ARRAY_SIZE(stream->m_bufferBlocks)] = stream->m_blocksCopied;
    state = BUFFER_EMPTY;
    stream->m_blocksCopied++;
    OSRestoreInterrupts(level);
}

// 0x80073704
void SoundStream::Update() {
    if (m_state == STREAM_STOPPING) {
        if (m_buffers[0].m_state <= BUFFER_READ && m_buffers[1].m_state <= BUFFER_READ) {
            m_state = STREAM_FREE;
        }
        return;
    }
    for (int j = 0; j < ARRAY_SIZE(m_buffers); j++) {
        int block = j + m_blocksCopied;
        int index = block % 2;
        DiscBuffer* buffer = &m_buffers[index];
        switch (buffer->m_state) {
        case BUFFER_EMPTY:
            // Past the end, silence follows
            if (block * STREAM_BLOCK_SIZE >= m_sound->m_size) {
                if (j != 0) {
                    return;
                }
                if (m_blocksCopied >= m_blockPlaying + 2) {
                    return;
                }
                ARQPostRequest(&m_request, (u32)this, 0, 1, (u32)s_silence,
                               m_aramBuffer + (m_blocksCopied % 2) * STREAM_BLOCK_SIZE, STREAM_BLOCK_SIZE,
                               StreamCopyDone);
                buffer->m_state = BUFFER_COPYING;
                return;
            }
            if (!DVDReadAsyncPrio(&buffer->m_file, (void*)(m_buffer + index * STREAM_BLOCK_SIZE), STREAM_BLOCK_SIZE,
                                  m_sound->m_address + block * STREAM_BLOCK_SIZE, StreamReadDone, 1)) {
                return;
            }
            buffer->m_state = BUFFER_READING;
            return;
        case BUFFER_READ:
            if (j > 0) {
                break;
            }
            if (m_blocksCopied >= m_blockPlaying + 2) {
                break;
            }
            ARQPostRequest(&m_request, (u32)this, 0, 1, m_buffer + index * STREAM_BLOCK_SIZE,
                           m_aramBuffer + (m_blocksCopied % 2) * STREAM_BLOCK_SIZE, STREAM_BLOCK_SIZE, StreamCopyDone);
            buffer->m_state = BUFFER_COPYING;
            break;
        case BUFFER_READING:
            break;
        }
    }
}

// 0x800738EC
void SoundStream::Stop() {
    if (m_state != STREAM_PLAYING) {
        return;
    }
    BOOL level = OSDisableInterrupts();
    bool busy = IsResetting();
    m_handle = 0;
    m_state = STREAM_STOPPING;
    m_playing = 0;
    for (int i = 0; i < ARRAY_SIZE(m_buffers); i++) {
        if (m_buffers[i].m_state == BUFFER_READING && !busy) {
            DVDCancel(&m_buffers[i].m_file.cb);
        }
        m_buffers[i].m_state = BUFFER_EMPTY;
    }
    OSRestoreInterrupts(level);
}

// 0x8007397C
int GCSoundSystem::CountStreams() {
    int count = 0;
    for (int i = 0; i < ARRAY_SIZE(m_streams); i++) {
        if (m_streams[i].m_state != STREAM_FREE) {
            count++;
        }
    }
    return count;
}

// A free stream, set up for sound (NULL if there's none)
static inline SoundStream* TakeStream(GCSoundSystem* a_system, SoundData* a_sound) {
    for (int i = 0; i < ARRAY_SIZE(a_system->m_streams); i++) {
        SoundStream* stream = &a_system->m_streams[i];
        if (stream->m_state == STREAM_FREE) {
            BOOL level = OSDisableInterrupts();
            stream->m_playing = 0;
            stream->m_state = STREAM_PLAYING;
            stream->m_sound = a_sound;
            stream->m_blocksCopied = 0;
            stream->m_blockPlaying = 0;
            stream->m_lastBlock = ((a_sound->m_size + STREAM_BLOCK_SIZE - 1) / STREAM_BLOCK_SIZE) - 1;
            stream->m_buffers[0].m_state = BUFFER_EMPTY;
            stream->m_buffers[1].m_state = BUFFER_EMPTY;
            stream->m_bufferBlocks[0] = -1;
            stream->m_bufferBlocks[1] = -1;
            OSRestoreInterrupts(level);
            return stream;
        }
    }
    return 0;
}

// 0x800739E8
VoiceHandle* GCSoundSystem::StartVoice(float a_pan, SoundData* a_sound, unsigned char a_positional) {
    VoiceHandle* with = 0;
    SoundStream* stream = 0;
    AXVPB* voice;
    if (a_sound->m_flags & SOUND_STREAMED) {
        if (a_sound->m_flags & SOUND_STEREO) {
            // The next sound is the other side, if it matches
            SoundData* next = a_sound + 1;
            if (next >= &m_sounds[m_soundCount] || (~next->m_flags & SOUND_STEREO_SECOND) != 0 ||
                a_sound->m_size != next->m_size ||
                (a_sound->m_flags | SOUND_STEREO_SECOND) != (next->m_flags | SOUND_STEREO)) {
                a_sound->m_flags &= ~SOUND_STEREO;
            } else {
                with = StartVoice(0.5f, next, false);
                if (with == 0) {
                    return 0;
                }
            }
        }
        stream = TakeStream(this, a_sound);
        if (stream == 0) {
            if (with != 0) {
                with->Free();
            }
            return 0;
        }
        voice = AXAcquireVoice(AX_PRIORITY_STACKS - 1, VoiceDropped, 0);
        if (voice == 0) {
            stream->Stop();
            if (with != 0) {
                with->Free();
            }
            return 0;
        }
        BOOL level = OSDisableInterrupts();
        m_voices[voice->index].m_voice = voice;
        m_voices[voice->index].m_state = VOICE_STOPPED;
        unsigned int size = a_sound->m_size;
        // Longer than both buffers: the voice loops over them
        unsigned int looped = size > 2 * STREAM_BLOCK_SIZE;
        unsigned int start = stream->m_aramBuffer * 2 + 2;
        unsigned int loopStart = looped ? start : m_silenceAddress;
        unsigned int end = looped ? start + 4 * STREAM_BLOCK_SIZE - 8 : start + size * 2 - 8;
        voice->pb.addr.loopFlag = looped != 0;
        voice->pb.addr.format = 0;
        voice->pb.addr.loopAddressHi = loopStart >> 16;
        voice->pb.addr.loopAddressLo = loopStart;
        voice->pb.addr.endAddressHi = end >> 16;
        voice->pb.addr.endAddressLo = end;
        voice->pb.addr.currentAddressHi = start >> 16;
        voice->pb.addr.currentAddressLo = start;
        memcpy(&voice->pb.adpcm, &a_sound->m_adpcm, sizeof(AXPBADPCM));
        voice->pb.src.ratioHi = 0;
        voice->pb.src.ratioLo = 0xB066;
        // The position's fraction and the last samples
#if AVOID_UB
        // one memset can't run from a field into the next
        voice->pb.src.currentAddressFrac = 0;
        memset(voice->pb.src.last_samples, 0, sizeof(voice->pb.src.last_samples));
#else
        memset(&voice->pb.src.currentAddressFrac, 0, 10);
#endif
        voice->pb.type = 1;  // stream
        voice->sync |= AX_SYNC_FLAG_COPYSRC | AX_SYNC_FLAG_COPYADPCM | AX_SYNC_FLAG_COPYADDR | AX_SYNC_FLAG_COPYTYPE;
        OSRestoreInterrupts(level);
        float pan = (a_sound->m_flags & SOUND_STEREO) ? 0.0f : (a_sound->m_flags & SOUND_STEREO_SECOND) ? 1.0f : a_pan;
        MIXInitChannel(voice, 0, -960, -960, -960, (int)(127.0f * pan), 127, 0);
    } else {
        voice = AXAcquireVoice(AX_PRIORITY_STACKS - 1, VoiceDropped, 0);
        if (voice == 0) {
            return 0;
        }
        BOOL level = OSDisableInterrupts();
        m_voices[voice->index].m_voice = voice;
        m_voices[voice->index].m_state = VOICE_STOPPED;
        unsigned int start = a_sound->m_address;
        unsigned int loop = (a_sound->m_flags & SOUND_LOOPED) != 0;
        unsigned int loopStart = loop ? start : m_silenceAddress;
        unsigned int end = start + a_sound->m_nibbleCount - 2;
        voice->pb.addr.loopFlag = loop != 0;
        voice->pb.addr.format = 0;
        voice->pb.addr.loopAddressHi = loopStart >> 16;
        voice->pb.addr.loopAddressLo = loopStart;
        voice->pb.addr.endAddressHi = end >> 16;
        voice->pb.addr.endAddressLo = end;
        voice->pb.addr.currentAddressHi = start >> 16;
        voice->pb.addr.currentAddressLo = start;
        memcpy(&voice->pb.adpcm, &a_sound->m_adpcm, sizeof(AXPBADPCM));
        voice->pb.src.ratioHi = 0;
        voice->pb.src.ratioLo = 0xB066;
#if AVOID_UB
        // one memset can't run from a field into the next
        voice->pb.src.currentAddressFrac = 0;
        memset(voice->pb.src.last_samples, 0, sizeof(voice->pb.src.last_samples));
#else
        memset(&voice->pb.src.currentAddressFrac, 0, 10);
#endif
        voice->pb.type = 0;
        voice->sync |= AX_SYNC_FLAG_COPYSRC | AX_SYNC_FLAG_COPYADPCM | AX_SYNC_FLAG_COPYADDR | AX_SYNC_FLAG_COPYTYPE;
        if (a_sound->m_flags & SOUND_LOOPED) {
            memcpy(&voice->pb.adpcmLoop, &a_sound->m_adpcmLoop, sizeof(AXPBADPCMLOOP));
            voice->sync |= AX_SYNC_FLAG_COPYADPCMLOOP;
        }
        OSRestoreInterrupts(level);
        MIXInitChannel(voice, 0, -960, -960, -960, (int)(127.0f * a_pan), 127, 0);
    }
    VoiceSlot* slot = &m_voices[voice->index];
    VoiceHandle* handle = (VoiceHandle*)MemAlloc(sizeof(VoiceHandle), 0);
    handle->Init(a_sound, stream, slot, with);
    slot->m_handle = handle;
    if (stream != 0) {
        stream->m_handle = handle;
    }
    return handle;
}

// 0x80073F0C
void VoiceHandle::Init(SoundData* a_sound, SoundStream* a_stream, VoiceSlot* a_voice, VoiceHandle* a_with) {
    m_sound = a_sound;
    m_stream = a_stream;
    m_voice = a_voice;
    if (a_with != 0) {
        m_next = a_with->m_next;
        a_with->m_next = this;
        return;
    }
    m_next = this;
}

// 0x80073F38
void VoiceHandle::Free() {
    BOOL level = OSDisableInterrupts();
    VoiceHandle* handle = this;
    VoiceHandle* next;
    do {
        next = handle->m_next;
        if (handle->m_voice != 0) {
            handle->m_voice->m_state = VOICE_FREE;
            handle->m_voice->m_handle = 0;
        }
        if (handle->m_stream != 0) {
            handle->m_stream->Stop();
        }
        MemFree(handle);
        handle = next;
    } while (next != this);
    OSRestoreInterrupts(level);
}

// 0x80074020
void VoiceHandle::Pause() {
    BOOL level = OSDisableInterrupts();
    VoiceHandle* handle = this;
    do {
        if (handle->m_voice != 0) {
            handle->m_voice->m_state = VOICE_PAUSE;
        }
        handle = handle->m_next;
    } while (handle != this);
    OSRestoreInterrupts(level);
}

// 0x80074074
void VoiceHandle::Resume() {
    BOOL level = OSDisableInterrupts();
    VoiceHandle* handle = this;
    do {
        if (handle->m_voice != 0) {
            handle->m_voice->m_state = VOICE_RESUME;
        }
        handle = handle->m_next;
    } while (handle != this);
    OSRestoreInterrupts(level);
}

// 0x800740C8
void VoiceHandle::SetPan(float a_pan) {
    BOOL level = OSDisableInterrupts();
    int value = (int)(127.0f * a_pan);
    VoiceHandle* handle = this;
    do {
        if (handle->m_voice != 0) {
            MIXSetPan(handle->m_voice->m_voice, value);
        }
        handle = handle->m_next;
    } while (handle != this);
    OSRestoreInterrupts(level);
}

// 0x80074168
void VoiceHandle::SetStereoPan() {
    BOOL level = OSDisableInterrupts();
    VoiceHandle* handle = this;
    do {
        if (handle->m_voice != 0) {
            MIXSetPan(handle->m_voice->m_voice, (handle->m_sound->m_flags & SOUND_STEREO_SECOND) ? 127 : 0);
        }
        handle = handle->m_next;
    } while (handle != this);
    OSRestoreInterrupts(level);
}

// 0x800741F4
void VoiceHandle::SetVolume(float a_volume) {
    BOOL level = OSDisableInterrupts();
    if ((m_sound->m_flags & SOUND_STEREO_SECOND) || (m_sound->m_flags & SOUND_STEREO)) {
        a_volume *= 0.8f;
    }
    int input = (int)(-960.0f * (0.11f / (0.1f + a_volume) - 0.1f));
    VoiceHandle* handle = this;
    do {
        if (handle->m_voice != 0) {
            MIXSetInput(handle->m_voice->m_voice, input);
        }
        handle = handle->m_next;
    } while (handle != this);
    OSRestoreInterrupts(level);
}

// 0x800742C8
void VoiceHandle::SetPitch(float a_pitch) {
    BOOL level = OSDisableInterrupts();
    float ratio = 22050.0f * (float)pow(2.0, a_pitch / 12.0f) / 32000.0f;
    VoiceHandle* handle = this;
    do {
        if (handle->m_voice != 0) {
            AXSetVoiceSrcRatio(handle->m_voice->m_voice, ratio);
        }
        handle = handle->m_next;
    } while (handle != this);
    OSRestoreInterrupts(level);
}

// 0x80074370
bool VoiceHandle::IsReady() {
    BOOL level = OSDisableInterrupts();
    bool ready = true;
    VoiceHandle* handle = this;
    do {
        if (handle->m_stream != 0 && handle->m_stream->m_blocksCopied <= handle->m_stream->m_blockPlaying) {
            ready = false;
            break;
        }
        handle = handle->m_next;
    } while (handle != this);
    OSRestoreInterrupts(level);
    return ready;
}

// Frees the voices and streams of a ring, but not its handles
static inline void ReleaseRing(VoiceHandle* a_first) {
    BOOL level = OSDisableInterrupts();
    VoiceHandle* handle = a_first;
    do {
        if (handle->m_voice != 0) {
            handle->m_voice->m_state = VOICE_FREE;
            handle->m_voice->m_handle = 0;
            handle->m_voice = 0;
        }
        if (handle->m_stream != 0) {
            handle->m_stream->Stop();
            handle->m_stream = 0;
        }
        handle = handle->m_next;
    } while (handle != a_first);
    OSRestoreInterrupts(level);
}

// 0x800743E4
// A voice was taken back by the DSP
static void VoiceDropped(void* a_voice) {
    AXVPB* voice = (AXVPB*)a_voice;
    VoiceSlot* slot = &s_gcSoundSystem->m_voices[voice->index];
    MIXReleaseChannel(voice);
    if (slot->m_handle != 0) {
        ReleaseRing(slot->m_handle);
    }
    slot->m_state = VOICE_UNUSED;
    slot->m_voice = 0;
}

// A stream fell behind: stops the ring's voices until it has read more
static inline void StopRing(VoiceHandle* a_first) {
    BOOL level = OSDisableInterrupts();
    VoiceHandle* handle = a_first;
    do {
        if (handle->m_voice != 0) {
            AXSetVoiceState(handle->m_voice->m_voice, 0);
            handle->m_voice->m_state = VOICE_STOPPED;
        }
        if (handle->m_stream->m_playing != 0) {
            handle->m_stream->m_playing->m_isStarting = true;
        }
        handle = handle->m_next;
    } while (handle != a_first);
    OSRestoreInterrupts(level);
}

// 0x800744F8
void GCSoundSystem::UpdateVoices() {
    VoiceHandle* handle;
    for (int i = 0; i < ARRAY_SIZE(m_voices); i++) {
        VoiceSlot* slot = &m_voices[i];
        AXVPB* voice = slot->m_voice;
        if (voice == 0) {
            continue;
        }
        switch (slot->m_state) {
        case VOICE_START:
            AXSetVoiceState(voice, 1);
            slot->m_state = VOICE_STARTED;
            break;
        case VOICE_STARTED:
            slot->m_state = VOICE_PLAYING;
            break;
        case VOICE_PLAYING: {
            if (voice->pb.state != 0) {
                handle = slot->m_handle;
                SoundStream* stream = handle->GetStream();
#if AVOID_UB
                // two 16-bit fields, not one 32-bit number
                u32 pos = ((u32)voice->pb.addr.currentAddressHi << 16) | voice->pb.addr.currentAddressLo;
#else
                u32 pos = *(u32*)&voice->pb.addr.currentAddressHi;
#endif
                if (stream != 0) {
                    int played;
                    int index = 0;
                    int offset = (pos >> 1) - stream->m_aramBuffer;
                    if (offset >= 0 && (index = offset / STREAM_BLOCK_SIZE) < 2) {
                        // The block being heard against the block in the buffer it's in
                        played = stream->m_blockPlaying;
                        int block = stream->m_bufferBlocks[index];
                        if (block == played) {
                            if (stream->m_bufferBlocks[(index + 1) % 2] < block && block < stream->m_lastBlock &&
                                offset % STREAM_BLOCK_SIZE > 0x3999) {
                                StopRing(handle);
                            }
                            break;
                        }
                        if (block > played) {
                            if (index == 0 && block / 2 == stream->m_lastBlock / 2) {
                                AXSetVoiceLoop(voice, 0);
                                int remaining = stream->m_sound->m_size % (2 * STREAM_BLOCK_SIZE);
                                if (remaining > 0) {
                                    u32 end = (stream->m_aramBuffer + remaining) * 2 - 6;
                                    AXSetVoiceEndAddr(slot->m_voice, end);
                                    if (pos >= end) {
                                        slot->m_state = VOICE_FREE;
                                    }
                                }
                                AXSetVoiceLoopAddr(slot->m_voice, m_silenceAddress);
                            }
                            stream->m_blockPlaying = block;
                            if (block > stream->m_lastBlock) {
                                slot->m_state = VOICE_FREE;
                            }
                        } else if (played < stream->m_lastBlock) {
                            StopRing(handle);
                        } else {
                            slot->m_state = VOICE_FREE;
                        }
                    } else if (index >= 2) {
                        slot->m_state = VOICE_FREE;
                    } else {
                        slot->m_state = VOICE_FREE;
                    }
                } else {
                    if (pos < handle->m_sound->m_address) {
                        slot->m_state = VOICE_FREE;
                    }
                }
            } else {
                slot->m_state = VOICE_FREE;
            }
            if (slot->m_state != VOICE_FREE) {
                break;
            }
            ReleaseRing(slot->m_handle);
        }
        // fall through
        case VOICE_FREE:
            AXSetVoiceState(slot->m_voice, 0);
            MIXReleaseChannel(slot->m_voice);
            AXFreeVoice(slot->m_voice);
            slot->m_state = VOICE_UNUSED;
            slot->m_voice = 0;
            break;
        case VOICE_PAUSE:
            AXSetVoiceState(voice, 0);
            slot->m_state = VOICE_PAUSED;
            break;
        case VOICE_RESUME:
            AXSetVoiceState(voice, 1);
            slot->m_state = VOICE_STARTED;
            break;
        }
    }
}

// 0x8007490C
SoundSystem* CreateSoundSystem() {
    return new GCSoundSystem;
}

// 0x80074944
static int CompareSoundNames(const void* a_first, const void* a_second) {
    return strcmp((const char*)a_first, (const char*)a_second);
}

// 0x80074964
static unsigned int HashSoundName(const void* a_name) {
    unsigned int hash = 0;
    for (const unsigned char* cursor = (const unsigned char*)a_name; *cursor != 0; cursor++) {
        hash += (hash << 5) + *cursor;
    }
    return hash;
}
