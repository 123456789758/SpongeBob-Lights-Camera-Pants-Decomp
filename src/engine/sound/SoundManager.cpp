// The file name is made up (the original's isn't known).
// The sounds: a sound playing (waiting while it's too far from every listener to be heard), the
// objects' sound parts, the world's sound manager (the listeners, where a sound seems to come from
// between them, the voice-overs waiting their turn, pausing and stopping everything) and the scripts'
// functions. The code of the templates in ObjectArray.h and StringKeyTable.h comes last.
// SoundInstance and the gmf functions' script names are real (scripts); the other names are made up,
// and the functions whose purpose is unknown keep their address names.
#include "engine/sound/SoundManager.h"
#include "engine/math/MatrixUtil.h"
#include "engine/math/Origin.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/math/Vector3Normalize.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

inline Vector3::Vector3() {}

extern gmMachine* g_scriptMachine;
extern World* g_world;

// The scripts' type for the sounds
gmType GM_SOUNDINSTANCE;

// Takes a link out of its list and clears it
static inline void UnlinkAndClear(ListLink* a_link) {
    a_link->m_next->m_prev = a_link->m_prev;
    a_link->m_prev->m_next = a_link->m_next;
    a_link->m_prev = 0;
    a_link->m_next = 0;
}

// Takes the first entry out of a list and clears its links (NULL if the list is empty)
template <class T>
static inline T* PopFront(ListLink* a_head) {
    if (a_head->m_next == a_head) {
        return 0;
    }
    ListLink* link = a_head->m_next;
    link->m_next->m_prev = link->m_prev;
    link->m_prev->m_next = link->m_next;
    link->m_prev = 0;
    link->m_next = 0;
    return static_cast<T*>(link);
}

// The same, leaving the entry's links
template <class T>
static inline T* TakeFront(ListLink* a_head) {
    if (a_head->m_next == a_head) {
        return 0;
    }
    ListLink* link = a_head->m_next;
    link->m_next->m_prev = link->m_prev;
    link->m_prev->m_next = link->m_next;
    return static_cast<T*>(link);
}

// Puts an entry at the end of a list
template <class T>
static inline void PushBack(ListLink* a_head, T* a_entry) {
    a_entry->ListLink::m_prev = a_head->m_prev;
    a_entry->ListLink::m_next = a_head;
    a_head->m_prev->m_next = a_entry;
    a_head->m_prev = a_entry;
}

// The velocity of something that isn't moving
static inline const Vector3& NoVelocity() {
    return g_origin;
}

static inline SoundManager* GetSoundManager(GameObject* a_object) {
    return a_object->m_world->m_sounds;
}

// 0x80047788
// A sound's callback: clears the SoundInstance pointer that a_data points at, once the sound stops
void ClearSoundCallback(SoundInstance* a_sound, void* a_data, int a_event) {
    if (a_event != SOUND_STOPPED) {
        return;
    }
    if (*(SoundInstance**)a_data == 0) {
        return;
    }
    *(SoundInstance**)a_data = 0;
}

// 0x800477A8
// The voice's callback
static void SoundVoiceCallback(PlayingSound* a_voice, void* a_data, int a_event) {
    ((SoundInstance*)a_data)->OnVoiceEvent(a_voice, a_event);
}

SoundInstance::SoundInstance() {
    m_prev = 0;
    m_next = 0;
    m_voice = 0;
    m_userObject = 0;
    m_isPlaying = false;
    m_isPaused = false;
    m_isWaiting = false;
    m_isStreamed = false;
    m_isPositional = false;
    m_isLooped = false;
    m_isMusic = false;
    m_isStereo = false;
    m_ignoresPauseAll = false;
    m_pauseCount = 0;
    m_hasPosition = false;
    m_hasVelocity = false;
    m_position.z = 0.0f;
    m_position.y = 0.0f;
    m_position.x = 0.0f;
    m_pitch = 0.0f;
    m_pitchAdjust = 0.0f;
    m_volume = 1.0f;
    m_maxDistance = 0.0f;
    m_reverb = 0;
    m_callback = 0;
    m_callbackData = 0;
}

// 0x800477D4
SoundInstance::~SoundInstance() {
    Stop(0.0f, false);
    if (m_userObject != 0) {
        m_userObject->m_user = 0;
        m_userObject = 0;
    }
}

// 0x8004785C
bool SoundInstance::Setup(const String& a_name, bool a_delayed, bool a_ignoresPauseAll, float a_fade) {
    m_name = a_name;
    Stop(0.0f, false);
    unsigned int flags;
    if (g_soundSystem->GetSoundInfo(a_name.m_chars, &flags, 0, &m_maxDistance, 0, &m_volume, &m_pitch)) {
        m_isStreamed = flags & SOUND_STREAMED;
        m_isPositional = (flags & SOUND_POSITIONAL) != 0;
        m_isLooped = (flags & SOUND_LOOPED) != 0;
        m_isMusic = (flags & SOUND_MUSIC) != 0;
        m_isStereo = (flags & SOUND_STEREO) != 0;
        m_isWaiting = a_delayed;
        m_ignoresPauseAll = a_ignoresPauseAll;
        if (a_delayed) {
            return true;
        }
        return Start(a_fade);
    }
    return false;
}

// 0x80047974
bool SoundInstance::Start(float a_fade) {
    if (m_voice != 0) {
        return true;
    }
    m_isWaiting = false;
    m_voice = g_soundSystem->Play(m_name.m_chars, SoundVoiceCallback, this, a_fade);
    if (m_voice != 0) {
        m_isPlaying = true;
        SoundSystem* system = g_soundSystem;
        system->SetPitch(m_voice, m_pitch);
        system->SetVolume(m_voice, m_volume);
        if (m_reverb > 0) {
            system->SetReverb(m_voice, m_reverb, unk44, unk48, unk4C);
        }
        if (IsPaused()) {
            system->Pause(m_voice);
        }
        return true;
    }
    return false;
}

// 0x80047AB4
void SoundInstance::Stop(float a_fade, bool a_keep) {
    if (!m_isPlaying && !m_isWaiting) {
        return;
    }
    if (a_fade >= 0.1f && m_isPlaying && m_voice != 0) {
        g_soundSystem->Stop(m_voice, a_fade);
        return;
    }
    m_isPlaying = false;
    m_isWaiting = a_keep;
    if (m_voice != 0) {
        g_soundSystem->ClearCallback(m_voice);
        g_soundSystem->Stop(m_voice, 0.0f);
        m_voice = 0;
    }
    if (!a_keep) {
        OnVoiceEvent(m_voice, SOUND_STOPPED);
    }
}

// 0x80047BA4
void SoundInstance::Pause() {
    m_isPaused = true;
    if (m_voice != 0) {
        g_soundSystem->Pause(m_voice);
    }
}

// 0x80047BE8
void SoundInstance::Resume() {
    m_isPaused = false;
    if (m_voice != 0) {
        g_soundSystem->Resume(m_voice);
    }
}

// 0x80047C2C
void SoundInstance::SetPitch(float a_pitch) {
    m_pitch = a_pitch;
    if (m_voice != 0) {
        g_soundSystem->SetPitch(m_voice, m_pitch + m_pitchAdjust);
    }
}

// 0x80047C7C
void SoundInstance::SetVolume(float a_volume) {
    m_volume = a_volume;
    if (m_voice != 0) {
        g_soundSystem->SetVolume(m_voice, m_volume);
    }
}

// 0x80047CC4
void SoundInstance::LevelAdjust(float a_level) {
    if (m_voice != 0) {
        g_soundSystem->SetLevel(m_voice, a_level);
    }
}

// 0x80047D00
gmUserObject* SoundInstance::GetUserObject() {
    if (m_userObject == 0) {
        m_userObject = g_scriptMachine->AllocUserObject(this, GM_SOUNDINSTANCE);
    }
    return m_userObject;
}

// 0x80047D4C
void SoundInstance::OnVoiceEvent(PlayingSound* a_voice, int a_event) {
    switch (a_event) {
    case SOUND_STOPPED:
        m_isPlaying = false;
        m_voice = 0;
        if (m_userObject != 0) {
            g_scriptMachine->Signal(gmVariable(GM_SOUNDINSTANCE, (gmptr)m_userObject), 0, 0);
        }
        break;
    case SOUND_PAUSED:
    case SOUND_RESUMED:
        break;
    }
    if (m_callback != 0) {
        m_callback(this, m_callbackData, a_event);
        if (a_event == SOUND_STOPPED) {
            m_callback = 0;
            m_callbackData = 0;
        }
    }
}

// 0x80047DF8
ISound::~ISound() {
}

// 0x80047E7C
void ISound::Release() {
    StopAll();
    if (ListLink::m_next != 0) {
        ListLink::m_next->m_prev = ListLink::m_prev;
        ListLink::m_prev->m_next = ListLink::m_next;
        ListLink::m_prev = 0;
        ListLink::m_next = 0;
    }
    this->~ISound();
    MemFree(this);
}

// 0x80047EF4
void ISound::SetOwner(GameObject* a_object) {
    IComponent::m_owner = a_object;
}

// 0x80047EFC
void ISound::Deactivate() {
    StopAll();
}

// 0x80047F1C
void ISound::SetVisible(bool a_show) {
    if (a_show) {
        if (m_shownSound.Length() != 0) {
            Play(m_shownSound, false, 0.0f);
        }
    } else {
        StopAll();
    }
}

// 0x80047F68
SoundInstance* ISound::Play(const String& a_name, bool a_ignoresPauseAll, float a_fade) {
    SoundManager* manager = GetSoundManager(IComponent::m_owner);
    if (manager == 0) {
        return 0;
    }
    if (ListLink::m_next == 0) {
        manager->AddSoundPart(this);
    }
    if ((IComponent::m_owner->m_flags & OBJECT_SHOWN) != OBJECT_SHOWN) {
        return 0;
    }
    String full;
    unsigned int flags;
    float radius;
    if (m_prefix.Length() > 0 &&
        g_soundSystem->GetSoundInfo((m_prefix + a_name).m_chars, &flags, 0, &radius, 0, 0, 0)) {
        full = m_prefix + a_name;
    } else {
        if (g_soundSystem->GetSoundInfo(a_name.m_chars, &flags, 0, &radius, 0, 0, 0)) {
            full = a_name;
        } else {
            return 0;
        }
    }
    if (~flags & SOUND_POSITIONAL) {
        return 0;
    }
    Vector3 position(RwFrameGetLTM(IComponent::m_owner->m_frame)->pos);
    bool heard = manager->IsHeard(radius, &position);
    bool loops = (flags & SOUND_LOOPED) != 0;
    if (loops || (!loops && heard && IComponent::m_owner->m_isLoaded)) {
        SoundInstance* sound = manager->NewSound();
        if (sound->Setup(full, !heard || !IComponent::m_owner->m_isLoaded, a_ignoresPauseAll, a_fade)) {
            Vector3 apparent;
            apparent = manager->GetApparentPosition(radius, &position);
            sound->SetPosition(apparent);
            sound->SetPitchAdjust(m_pitchAdjust);
            if (flags & SOUND_DOPPLER) {
                sound->SetVelocity(NoVelocity());
            }
            PushBack(&m_sounds, sound);
            return sound;
        }
        manager->DeleteSound(sound);
    }
    return 0;
}

// 0x800482F4
void ISound::StopAll() {
    SoundManager* manager = GetSoundManager(IComponent::m_owner);
    SoundInstance* sound;
    while ((sound = PopFront<SoundInstance>(&m_sounds)) != 0) {
        manager->DeleteSound(sound);
    }
}

// 0x80048390
bool ISound::Update(float a_dt) {
    GameObject* object = IComponent::m_owner;
    SoundManager* manager = GetSoundManager(object);
    Vector3 position(RwFrameGetLTM(object->m_frame)->pos);
    for (ListIterator<SoundInstance> it(&m_sounds); it.IsValid();) {
        SoundInstance* sound = *it;
        ++it;
        if (sound->m_isWaiting) {
            // Waiting to be heard
            if (manager->IsHeard(sound->m_maxDistance, &position)) {
                sound->Start(0.0f);
                Vector3 apparent = manager->GetApparentPosition(sound->m_maxDistance, &position);
                sound->SetPosition(apparent);
                if (sound->m_hasVelocity) {
                    sound->SetVelocity(NoVelocity());
                }
            }
            continue;
        }
        if (sound->m_isPlaying && !sound->IsPaused()) {
            bool playing = false;
            if (sound->m_isPlaying && sound->m_voice != 0 && g_soundSystem->IsAudible(sound->m_voice)) {
                playing = true;
            }
            if (!playing) {
                if (sound->m_isLooped) {
                    sound->Stop(0.0f, true);
                } else {
                    sound->Stop(0.0f, false);
                }
            }
        }
        if (sound->m_isPlaying) {
            Vector3 apparent = manager->GetApparentPosition(sound->m_maxDistance, &position);
            Vector3 moved = apparent - sound->m_position;
            sound->SetPosition(apparent);
            if (a_dt > 0.01f && sound->m_hasVelocity) {
                sound->SetVelocity(moved * (1.0f / a_dt));
            }
        } else if (!sound->m_isWaiting) {
            UnlinkAndClear(sound);
            manager->DeleteSound(sound);
        }
    }
    if (CountLinks(&m_sounds) == 0) {
        ListLink::m_next->m_prev = ListLink::m_prev;
        ListLink::m_prev->m_next = ListLink::m_next;
        ListLink::m_prev = 0;
        ListLink::m_next = 0;
        return m_shownSound.Length() > 0 || m_prefix.Length() > 0 || m_pitchAdjust != 0.0f;
    }
    return true;
}

// 0x800489D8
SoundManager::SoundManager() : m_soundPool(sizeof(SoundInstance), 0x10), m_voHistory(0x80) {
    m_time = 0.0f;
    m_masterLevel = 1.0f;
    m_listenerPosition.z = 0.0f;
    m_listenerPosition.y = 0.0f;
    m_listenerPosition.x = 0.0f;
    g_soundSystem->AttachListenerPosition(&m_listenerPosition);
}

// 0x80048AAC
SoundManager::~SoundManager() {
    StopAllSounds();
    ClearListeners();
    g_soundSystem->ResetListener();
}

// 0x80048B6C
// Makes a_object's sound part (a_manager: the world's sound manager)
IComponent* CreateISound(void* a_manager, GameObject* a_object, void* a_data) {
    SoundManager* manager = (SoundManager*)a_manager;
    ISound* part = static_cast<ISound*>(MemAlloc(sizeof(ISound), 0));
    new (part) ISound;
    part->SetOwner(a_object);
    if (a_data != 0) {
        const char** names = (const char**)a_data;
        part->m_shownSound = names[0];
        part->m_prefix = String(names[1]);
    }
    PushBack(&manager->m_soundParts, part);
    return part;
}

// 0x80048CC4
void SoundManager::Update(float a_dt) {
    m_time += a_dt;
    for (ListIterator<ISound> it(&m_soundParts); it.IsValid();) {
        ISound* part = *it;
        ++it;
        if (!part->Update(a_dt)) {
            part->IComponent::m_owner->ReleaseSound();
        }
    }
    FreeFinishedSounds();
    UpdateVoiceOvers();
}

// 0x80048DAC
// Frees the finished sounds that aren't from anywhere
void SoundManager::FreeFinishedSounds() {
    for (ListIterator<SoundInstance> it(&m_sounds); it.IsValid();) {
        SoundInstance* sound = *it;
        it++;
        if (!sound->m_isPlaying) {
            UnlinkAndClear(sound);
            DeleteSound(sound);
        }
    }
}

// 0x80048E54
void SoundManager::AddSoundPart(ISound* a_part) {
    PushBack(&m_soundParts, a_part);
}

// 0x80048E90
SoundInstance* SoundManager::NewSound() {
    SoundInstance* sound = (SoundInstance*)m_soundPool.Alloc();
    new (sound) SoundInstance;
    return sound;
}

// 0x80048F74
void SoundManager::DeleteSound(SoundInstance* a_sound) {
    a_sound->~SoundInstance();
    m_soundPool.Free(a_sound);
}

// 0x80048FD4
SoundInstance* SoundManager::PlaySound(const String& a_name, bool a_ignoresPauseAll, float a_fade) {
    unsigned int flags;
    if (!g_soundSystem->GetSoundInfo(a_name.m_chars, &flags, 0, 0, 0, 0, 0)) {
        return 0;
    }
    if (flags & SOUND_POSITIONAL) {
        return 0;
    }
    SoundInstance* sound = NewSound();
    if (sound->Setup(a_name, false, a_ignoresPauseAll, a_fade)) {
        PushBack(&m_sounds, sound);
        return sound;
    }
    DeleteSound(sound);
    return 0;
}

// 0x800491BC
void SoundManager::UpdateVoiceOvers() {
    for (ListIterator<SoundInstance> it(&m_voPlaying); it.IsValid();) {
        SoundInstance* sound = *it;
        it++;
        if (!sound->m_isPlaying) {
            UnlinkAndClear(sound);
            DeleteSound(sound);
        }
    }
    // Plays the voice-overs waiting, until one can't play yet; the expired ones don't count as played
    QueuedVO* queued;
    while (static_cast<ListLink*>(queued = static_cast<QueuedVO*>(m_voQueue.m_next)) != &m_voQueue) {
        if (m_time >= queued->m_expireTime) {
            m_voHistory.Find(queued->m_name)->m_playCount--;
        } else if (!StartVO(queued->m_name, queued->m_priority, &queued->m_position)) {
            return;
        }
        UnlinkAndClear(queued);
        delete queued;
    }
}

// 0x80049338
bool SoundManager::StartVO(const String& a_name, int a_priority, const Vector3* a_position) {
    // At most two play at once
    if (!IsEmpty(&m_voPlaying) && (m_voPriority < a_priority || CountLinks(&m_voPlaying) >= 2)) {
        return false;
    }
    m_voPriority = a_priority;
    SoundInstance* sound = NewSound();
    if (!sound->Setup(a_name, false, false, 0.0f)) {
        DeleteSound(sound);
        return false;
    }
    if (sound->m_isPositional) {
        sound->SetPosition(GetApparentPosition(sound->m_maxDistance, a_position));
    }
    PushBack(&m_voPlaying, sound);
    return true;
}

// 0x80049564
void SoundManager::QueueVO(const String& a_name, int a_priority, float a_wait, const GameObjectHandle* a_from) {
    unsigned int flags;
    if (!g_soundSystem->GetSoundInfo(a_name.m_chars, &flags, 0, 0, 0, 0, 0)) {
        return;
    }
    Vector3 position;
    position.x = position.y = position.z = 0.0f;
    if (flags & SOUND_POSITIONAL) {
        GameObject* object = GetObject(*a_from);
        if (object != 0) {
            position = RwFrameGetLTM(object->m_frame)->pos;
        } else {
            return;
        }
    }
    // A more important one (a lower number) stops the ones playing
    if (!IsEmpty(&m_voPlaying) && m_voPriority > a_priority) {
        SoundInstance* sound;
        while ((sound = TakeFront<SoundInstance>(&m_voPlaying)) != 0) {
            DeleteSound(sound);
        }
    }
    VOHistory* history = m_voHistory.Find(a_name);
    if (history != 0) {
        history->m_playCount++;
        history->m_lastPlayTime = m_time;
    } else {
        VOHistory first(1, m_time);
        m_voHistory.Add(a_name, first);
    }
    if (StartVO(a_name, a_priority, &position)) {
        return;
    }
    //! @bug: a voice-over dropped here still counts as played (one that expires in the queue doesn't)
    if (a_wait < 1e-06f) {
#if FIX_BUGS
        // Dropped: it doesn't count as played, like one that expires in the queue
        m_voHistory.Find(a_name)->m_playCount--;
#endif
        return;
    }
    // It waits behind the ones at least as important
    QueuedVO* queued = new QueuedVO(a_name, m_time + a_wait, a_priority, &position);
    ListIterator<QueuedVO> it;
    for (it.Begin(&m_voQueue); it.IsValid(); ++it) {
        if ((*it)->m_priority > a_priority) {
            break;
        }
    }
    ListLink* next = it.m_node;
    queued->m_next = next;
    queued->m_prev = next->m_prev;
    queued->m_prev->m_next = queued;
    queued->m_next->m_prev = queued;
}

// 0x80049830
void SoundManager::PlayVO(const StringArray& a_names, int a_priority, float a_wait,
                          const GameObjectHandle* a_from) {
    if (a_names.m_size == 0) {
        return;
    }
    if (a_names.m_size == 1) {
        QueueVO(a_names.m_data[0], a_priority, a_wait, a_from);
        return;
    }
    // Picks one of those played least; if all were played as often, not the last one played
    StringArray least;
    int fewest = 0x7FFFFFFF;
    // The cast drops const, so names.m_size is read again for this loop
    for (unsigned int i = 0; i < ((StringArray&)a_names).m_size; i++) {
        VOHistory* history = m_voHistory.Find(a_names.m_data[i]);
        int count = history != 0 ? history->m_playCount : 0;
        if (count < fewest) {
            fewest = count;
            least.Resize(0);
            least.Add(a_names.m_data[i]);
        } else if (count == fewest) {
            least.Add(a_names.m_data[i]);
        }
    }
    if (fewest > 0 && least.m_size == a_names.m_size) {
        float latest = 0.0f;
        unsigned int last = -1;
        for (unsigned int i = 0; i < a_names.m_size; i++) {
            VOHistory* history = m_voHistory.Find(a_names.m_data[i]);
            if (history->m_lastPlayTime > latest) {
                last = i;
                latest = history->m_lastPlayTime;
            }
        }
        if ((int)last >= 0 && last < least.m_size) {
            for (unsigned int i = last + 1; i < least.m_size; i++) {
                least.m_data[i - 1] = least.m_data[i];
            }
            least.m_size--;
            least.m_data[least.m_size].~String();
        }
    }
    QueueVO(least.m_data[RandomBelow(least.m_size)], a_priority, a_wait, a_from);
}

static inline void DeleteSounds(SoundManager* a_manager, ListLink* a_head) {
    SoundInstance* sound;
    while ((sound = TakeFront<SoundInstance>(a_head)) != 0) {
        a_manager->DeleteSound(sound);
    }
}

static inline void DeleteQueued(ListLink* a_head) {
    QueuedVO* queued;
    while ((queued = TakeFront<QueuedVO>(a_head)) != 0) {
        delete queued;
    }
}

// 0x80049AC8
void SoundManager::StopAllSounds() {
    ISound* part;
    while ((part = PopFront<ISound>(&m_soundParts)) != 0) {
        part->StopAll();
        if (part->m_shownSound.Length() == 0 && part->m_pitchAdjust == 0.0f) {
            part->IComponent::m_owner->ReleaseSound();
        }
    }
    DeleteSounds(this, &m_sounds);
    DeleteSounds(this, &m_voPlaying);
    DeleteQueued(&m_voQueue);
    g_soundSystem->Update(0.0f);
    m_soundPool.m_free = 0;
    m_soundPool.m_pool.Reset();
}

// 0x80049D3C
// Pauses the sounds (a_all: music too) once more; those that ignore it keep playing
void SoundManager::PushPauseAllSounds(bool a_all) {
    ListIterator<SoundInstance> it;
    for (ListIterator<ISound> parts(&m_soundParts); parts.IsValid(); ++parts) {
        for (it.Begin(&(*parts)->m_sounds); it.IsValid(); ++it) {
            if (a_all || !(*it)->m_isMusic) {
                SoundInstance* sound = *it;
                if (sound->m_isPlaying && !sound->IsPaused() && !sound->m_ignoresPauseAll) {
                    g_soundSystem->Pause(sound->m_voice);
                }
                sound->m_pauseCount++;
            }
        }
    }
    for (it.Begin(&m_sounds); it.IsValid(); ++it) {
        if (a_all || !(*it)->m_isMusic) {
            SoundInstance* sound = *it;
            if (sound->m_isPlaying && !sound->IsPaused() && !sound->m_ignoresPauseAll) {
                g_soundSystem->Pause(sound->m_voice);
            }
            sound->m_pauseCount++;
        }
    }
    for (it.Begin(&m_voPlaying); it.IsValid(); ++it) {
        SoundInstance* sound = *it;
        if (sound->m_isPlaying && !sound->IsPaused() && !sound->m_ignoresPauseAll) {
            g_soundSystem->Pause(sound->m_voice);
        }
        sound->m_pauseCount++;
    }
}

// 0x8004A040
// Undoes one pause: a sound plays again once it's been resumed as often as it was paused
void SoundManager::PopPauseAllSounds() {
    ListIterator<SoundInstance> it;
    for (ListIterator<ISound> parts(&m_soundParts); parts.IsValid(); ++parts) {
        for (it.Begin(&(*parts)->m_sounds); it.IsValid(); ++it) {
            SoundInstance* sound = *it;
            if (sound->m_pauseCount != 0) {
                sound->m_pauseCount--;
                if (sound->m_isPlaying && !sound->IsPaused()) {
                    g_soundSystem->Resume(sound->m_voice);
                }
            }
        }
    }
    for (it.Begin(&m_sounds); it.IsValid(); ++it) {
        SoundInstance* sound = *it;
        if (sound->m_pauseCount != 0) {
            sound->m_pauseCount--;
            if (sound->m_isPlaying && !sound->IsPaused()) {
                g_soundSystem->Resume(sound->m_voice);
            }
        }
    }
    for (it.Begin(&m_voPlaying); it.IsValid(); ++it) {
        SoundInstance* sound = *it;
        if (sound->m_pauseCount != 0) {
            sound->m_pauseCount--;
            if (sound->m_isPlaying && !sound->IsPaused()) {
                g_soundSystem->Resume(sound->m_voice);
            }
        }
    }
}

// 0x8004A2E4
void SoundManager::LevelAdjustAllSounds(float a_volume) {
    m_masterLevel = a_volume;
    g_soundSystem->SetMasterLevel(a_volume);
}

// 0x8004A318
void SoundManager::ClearListeners() {
    m_listeners.Resize(0);
}

// 0x8004A364
void SoundManager::AddListener(const Transform* a_matrix) {
    if (m_listeners.m_size == 0) {
        m_listenerPosition.x = a_matrix->m_pos.x;
        m_listenerPosition.y = a_matrix->m_pos.y;
        m_listenerPosition.z = a_matrix->m_pos.z;
        g_soundSystem->SetListenerTransform(a_matrix);
    }
    m_listeners.Add(*a_matrix);
}

// 0x8004A488
bool SoundManager::IsHeard(float a_radius, const Vector3* a_position) {
    for (int i = 0; i < (int)m_listeners.m_size; i++) {
        const Transform& listener = m_listeners.m_data[i];
        float distanceSq = Vector3(listener.m_pos.x - a_position->x, listener.m_pos.y - a_position->y,
                                   listener.m_pos.z - a_position->z)
                               .LengthSquared();
        if (distanceSq < a_radius * a_radius) {
            return true;
        }
    }
    return false;
}

// A 4x4 matrix copied as a whole
struct MatrixCopy {
    /* 0x00 */ RwMatrixTag m_matrix;
};

// A listener's matrix; its flags are cleared when it's made
struct ListenerMatrix : public Transform {
    ListenerMatrix() { m_flags = 0; }
    ListenerMatrix(const Transform& a_matrix) {
        *reinterpret_cast<MatrixCopy*>(this) = reinterpret_cast<const MatrixCopy&>(a_matrix);
    }
    ListenerMatrix& operator=(const Transform& a_matrix) {
        *reinterpret_cast<MatrixCopy*>(this) = reinterpret_cast<const MatrixCopy&>(a_matrix);
        return *this;
    }
    Vector3 GetPosition() const { return Vector3(m_pos.x, m_pos.y, m_pos.z); }
    void ClearPosition() {
        m_pos.x = g_origin.x;
        m_pos.y = g_origin.y;
        m_pos.z = g_origin.z;
    }
};

static inline Vector3 Rotate(const Vector3& a_vector, const Transform& a_matrix) {
    return Vector3(a_vector.x * a_matrix.m_right.x + a_vector.y * a_matrix.m_up.x + a_vector.z * a_matrix.m_at.x,
                   a_vector.x * a_matrix.m_right.y + a_vector.y * a_matrix.m_up.y + a_vector.z * a_matrix.m_at.y,
                   a_vector.x * a_matrix.m_right.z + a_vector.y * a_matrix.m_up.z + a_vector.z * a_matrix.m_at.z);
}

// 0x8004A514
Vector3 SoundManager::GetApparentPosition(float a_radius, const Vector3* a_position) {
    int heard[4];
    float weights[4];
    int count = 0;
    float nearest = a_radius;
    for (int i = 0; i < (int)m_listeners.m_size; i++) {
        const Transform& listener = m_listeners[i];
        float offset = Vector3(listener.m_pos.x - a_position->x, listener.m_pos.y - a_position->y,
                               listener.m_pos.z - a_position->z)
                           .LengthSquared();
        if (offset < a_radius * a_radius) {
            offset = sqrtf(offset);
            if (offset < nearest) {
                nearest = offset;
            }
            heard[count] = i;
            weights[count] = (a_radius - offset) * (a_radius - offset);
            count++;
#if AVOID_UB
            // there's only room for four listeners, and nothing limits how many are added
            if (count == ARRAY_SIZE(heard)) {
                break;
            }
#endif
        }
    }
    Vector3 result;
    if (count == 0) {
        result = *a_position;
    } else if (count == 1) {
        if (heard[0] == 0) {
            result = *a_position;
        } else {
            // Where it is from that listener, seen from the first one
            ListenerMatrix listener = m_listeners[heard[0]];
            Vector3 listenerPosition = listener.GetPosition();
            ListenerMatrix first = m_listeners[0];
            Vector3 firstPosition = first.GetPosition();
            listener.ClearPosition();
            first.ClearPosition();
            ListenerMatrix relative;
            MatrixInvert((RwMatrixTag*)&listener);
            TransformMultiply(&relative, &first, &listener);
            Vector3 offset(a_position->x - listenerPosition.x, a_position->y - listenerPosition.y,
                           a_position->z - listenerPosition.z);
            result = firstPosition + Rotate(offset, relative);
        }
    } else {
        // Between the listeners that hear it, weighted by how near each is
        ListenerMatrix first = m_listeners[0];
        Vector3 firstPosition = first.GetPosition();
        first.ClearPosition();
        Vector3 sum;
        sum.x = sum.y = sum.z = 0.0f;
        float total = 0.0f;
        ListenerMatrix listener;
        ListenerMatrix relative;
        for (int i = 0; i < count; i++) {
            total += weights[i];
            if (heard[i] == 0) {
                sum += *a_position * weights[i];
            } else {
                listener = m_listeners[heard[i]];
                Vector3 listenerPosition;
                listenerPosition.x = listener.m_pos.x;
                listenerPosition.y = listener.m_pos.y;
                listenerPosition.z = listener.m_pos.z;
                listener.ClearPosition();
                MatrixInvert((RwMatrixTag*)&listener);
                TransformMultiply(&relative, &first, &listener);
                Vector3 offset(a_position->x - listenerPosition.x, a_position->y - listenerPosition.y,
                               a_position->z - listenerPosition.z);
                Vector3 moved = firstPosition + Rotate(offset, relative);
                sum += moved * weights[i];
            }
        }
        Vector3 offset = sum * (1.0f / total);
        offset -= firstPosition;
        Normalize(offset);
        result = firstPosition + offset * nearest;
    }
    return result;
}

// 0x8004AD80
// A sound's user object is being freed
void SoundInstanceGCDestruct(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user == 0) {
        return;
    }
    ((SoundInstance*)a_object->m_user)->m_userObject = 0;
}

static inline ISound* GetSoundPart(GameObject* a_object) {
    return static_cast<ISound*>(a_object->m_sound);
}

static inline SoundManager* GetWorldSoundManager() {
    return g_world->m_sounds;
}

// 0x8004AD98
// IsValid()
int gmfSoundInstanceIsValid(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x8004AE50
// Stop(fade = 0)
int gmfSoundInstanceStop(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        GM_FLOAT_PARAM(fade, 0, 0.0f);
        sound->Stop(fade, false);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B03C
// Pause()
int gmfSoundInstancePause(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        sound->Pause();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B0DC
// Resume()
int gmfSoundInstanceResume(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        sound->Resume();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B17C
// SetPitch(pitch = 0)
int gmfSoundInstanceSetPitch(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        GM_FLOAT_PARAM(pitch, 0, 0.0f);
        sound->SetPitch(pitch);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B284
// SetPitchAdjust(pitch = 0)
int gmfSoundInstanceSetPitchAdjust(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        GM_FLOAT_PARAM(pitch, 0, 0.0f);
        sound->SetPitchAdjust(pitch);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B38C
// SetVolume(volume)
int gmfSoundInstanceSetVolume(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        GM_CHECK_FLOAT_PARAM(volume, 0);
        sound->SetVolume(volume);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B484
// LevelAdjust(level)
int gmfSoundInstanceLevelAdjust(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        GM_CHECK_FLOAT_PARAM(level, 0);
        sound->LevelAdjust(level);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B574
// SetReverb(reverb, value1 = 0.5, value2 = 1, value3 = 0)
int gmfSoundInstanceSetReverb(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        GM_CHECK_INT_PARAM(reverb, 0);
        GM_FLOAT_PARAM(value1, 1, 0.5f);
        GM_FLOAT_PARAM(value2, 2, 1.0f);
        GM_FLOAT_PARAM(value3, 3, 0.0f);
        sound->SetReverb(reverb, value1, value2, value3);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B744
// GetLength()
int gmfSoundInstanceGetLength(gmThread* a_thread) {
    SoundInstance* sound = (SoundInstance*)a_thread->ThisUserCheckType(GM_SOUNDINSTANCE);
    if (sound != 0) {
        float length = 0.0f;
        if (sound->m_name.Length() != 0) {
            g_soundSystem->GetSoundInfo(sound->m_name.m_chars, 0, 0, 0, &length, 0, 0);
        }
        a_thread->PushFloat(length);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B840
// ISoundPlay(name, fade = 0, ignoresPauseAll = 0): plays a sound from the object and returns it
int gmfISoundPlay(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        if ((object->m_flags & OBJECT_SHOWN) != OBJECT_SHOWN) {
            return GM_OK;
        }
        GM_CHECK_STRING_PARAM(name, 0);
        GM_FLOAT_PARAM(fade, 1, 0.0f);
        GM_INT_PARAM(ignoresPauseAll, 2, 0);
        ISound* part = object->GetOrCreateSound();
        SoundInstance* sound = part->Play(String(name), ignoresPauseAll != 0, fade);
        if (sound != 0) {
            a_thread->PushUser(sound->GetUserObject());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004BA24
// ISoundPlayVO(priority, wait, names...): plays one of the voice-overs from the object; one that
// can't play yet waits (2 seconds if wait, else not at all)
int gmfISoundPlayVO(gmThread* a_thread) {
    SoundManager* manager = GetWorldSoundManager();
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && manager != 0) {
        GM_CHECK_NUM_PARAMS(3);
        GM_CHECK_INT_PARAM(priority, 0);
        GM_CHECK_INT_PARAM(wait, 1);
        StringArray names;
        for (int i = 2; i < a_thread->GetNumParams(); i++) {
            GM_CHECK_STRING_PARAM(soundName, i);
            if (soundName != 0 && *soundName != '\0') {
                names.Add(soundName);
            }
        }
        const GameObjectHandle* from = &object->m_handle;
        manager->PlayVO(names, priority, wait > 0 ? 2.0f : 0.0f, from);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004BBD0
// ISoundStopAll()
int gmfISoundStopAll(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    ISound* part = GetSoundPart(object);
    if (part != 0) {
        part->StopAll();
    }
    return GM_OK;
}

// 0x8004BCC8
// ISoundPitchAdjustAll(pitch = 0)
int gmfISoundPitchAdjustAll(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    GM_FLOAT_PARAM(pitch, 0, 0.0f);
    ISound* part = static_cast<ISound*>(object->m_sound);
    if (part != 0) {
        part->m_pitchAdjust = pitch;
        for (ListIterator<SoundInstance> it(&part->m_sounds); it.IsValid();) {
            SoundInstance* sound = *it;
            ++it;
            sound->SetPitchAdjust(pitch);
        }
    }
    return GM_OK;
}

// 0x8004BE0C
// ISoundSetPrefix(prefix)
int gmfISoundSetPrefix(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(prefix, 0);
    String value(prefix);
    object->GetOrCreateSound()->m_prefix = value;
    return GM_OK;
}

// 0x8004BEAC
// ISoundGetPrefix()
int gmfISoundGetPrefix(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    ISound* part = static_cast<ISound*>(object->m_sound);
    if (part != 0) {
        a_thread->PushNewString(part->m_prefix.m_chars);
    }
    return GM_OK;
}

// 0x8004BF4C
// PlaySound(name, fade = 0, ignoresPauseAll = 0)
int gmfPlaySound(gmThread* a_thread) {
    SoundManager* manager = GetWorldSoundManager();
    if (manager != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
        GM_FLOAT_PARAM(fade, 1, 0.0f);
        GM_INT_PARAM(ignoresPauseAll, 2, 0);
        SoundInstance* sound = manager->PlaySound(String(name), ignoresPauseAll != 0, fade);
        if (sound != 0) {
            a_thread->PushUser(sound->GetUserObject());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C100
// PlaySoundVO(priority, wait, names...)
int gmfPlaySoundVO(gmThread* a_thread) {
    SoundManager* manager = GetWorldSoundManager();
    if (manager != 0) {
        GM_CHECK_NUM_PARAMS(3);
        GM_CHECK_INT_PARAM(priority, 0);
        GM_CHECK_INT_PARAM(wait, 1);
        StringArray names;
        for (int i = 2; i < a_thread->GetNumParams(); i++) {
            GM_CHECK_STRING_PARAM(soundName, i);
            if (soundName != 0 && *soundName != '\0') {
                names.Add(soundName);
            }
        }
        GameObjectHandle nobody;
        const GameObjectHandle* from = &nobody;
        manager->PlayVO(names, priority, wait > 0 ? 2.0f : 0.0f, from);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C298
// StopAllSounds()
int gmfStopAllSounds(gmThread* a_thread) {
    if (g_world->m_sounds != 0) {
        g_world->m_sounds->StopAllSounds();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C2D4
// PushPauseAllSounds(all = 0)
int gmfPushPauseAllSounds(gmThread* a_thread) {
    if (g_world->m_sounds != 0) {
        GM_INT_PARAM(all, 0, 0);
        g_world->m_sounds->PushPauseAllSounds(all != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C35C
// PopPauseAllSounds()
int gmfPopPauseAllSounds(gmThread* a_thread) {
    if (g_world->m_sounds != 0) {
        g_world->m_sounds->PopPauseAllSounds();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C398
// LevelAdjustAllSounds(volume)
int gmfLevelAdjustAllSounds(gmThread* a_thread) {
    if (g_world->m_sounds != 0) {
        GM_CHECK_FLOAT_PARAM(volume, 0);
        g_world->m_sounds->LevelAdjustAllSounds(volume);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C448
// GetSoundLength(name)
int gmfGetSoundLength(gmThread* a_thread) {
    if (g_world->m_sounds != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
        float length = 0.0f;
        g_soundSystem->GetSoundInfo(name, 0, 0, 0, &length, 0, 0);
        a_thread->PushFloat(length);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Named after their script functions (real); the gmf prefix is made up
gmFunctionEntry s_soundInstanceLib[] = {
    {"IsValid", gmfSoundInstanceIsValid},
    {"Stop", gmfSoundInstanceStop},
    {"Pause", gmfSoundInstancePause},
    {"Resume", gmfSoundInstanceResume},
    {"SetPitch", gmfSoundInstanceSetPitch},
    {"SetPitchAdjust", gmfSoundInstanceSetPitchAdjust},
    {"SetVolume", gmfSoundInstanceSetVolume},
    {"LevelAdjust", gmfSoundInstanceLevelAdjust},
    {"SetReverb", gmfSoundInstanceSetReverb},
    {"GetLength", gmfSoundInstanceGetLength},
};

gmFunctionEntry s_ISoundLib[] = {
    {"ISoundPlay", gmfISoundPlay},
    {"ISoundPlayVO", gmfISoundPlayVO},
    {"ISoundStopAll", gmfISoundStopAll},
    {"ISoundPitchAdjustAll", gmfISoundPitchAdjustAll},
    {"ISoundSetPrefix", gmfISoundSetPrefix},
    {"ISoundGetPrefix", gmfISoundGetPrefix},
};

gmFunctionEntry s_soundLib[] = {
    {"PlaySound", gmfPlaySound},
    {"PlaySoundVO", gmfPlaySoundVO},
    {"StopAllSounds", gmfStopAllSounds},
    {"PushPauseAllSounds", gmfPushPauseAllSounds},
    {"PopPauseAllSounds", gmfPopPauseAllSounds},
    {"LevelAdjustAllSounds", gmfLevelAdjustAllSounds},
    {"GetSoundLength", gmfGetSoundLength},
};

// 0x8004C520
void BindSoundInstanceLib(gmMachine* a_machine, int a_type) {
    GM_SOUNDINSTANCE = a_machine->CreateUserType("SoundInstance");
    a_machine->RegisterUserCallbacks(GM_SOUNDINSTANCE, 0, SoundInstanceGCDestruct, 0);
    a_machine->RegisterTypeLibrary(GM_SOUNDINSTANCE, s_soundInstanceLib, ARRAY_SIZE(s_soundInstanceLib));
    a_machine->RegisterTypeLibrary(a_type, s_ISoundLib, ARRAY_SIZE(s_ISoundLib));
    a_machine->RegisterLibrary(s_soundLib, ARRAY_SIZE(s_soundLib), 0);
}
