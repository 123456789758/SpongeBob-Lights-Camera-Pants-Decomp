// The file name is made up (the original's isn't known).
// The level: the players' objects, the music, the texture aliases (which texture a player's
// character uses), the movies and the MusicManager and SBLevel script functions. SBLevel and the
// script functions' names are real (scripts); the rest is made up, unknown things keep addresses.
#include "game/system/SBLevel.h"
#include "game/system/SaveStreams.h"
#include "game/system/SBGame.h"
#include "game/system/SBZone.h"
#include "game/system/GameMain.h"
#include "game/rendering/PrimitivePasses.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/ui/OverlayLayout.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionTrigger.h"
#include "game/rendering/Viewport.h"
#include "engine/world/Zone.h"
#include "engine/files/XmlDocument.h"
#include "engine/objects/parts/Module.h"
#include "engine/cutscenes/CutScenePlayer.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/util/Clock.h"
#include "engine/files/ResourceSystem.h"
#include "engine/files/TextureLoader.h"
#include "game/players/IThinkPlayer.h"
#include "game/system/SBGameGroup.h"
#include "game/UnlockIds.h"
#include "engine/macros.h"
#include "gmArrayLib.h"
#include "gmCallScript.h"
#if FASTER_LOADING
#include "engine/cutscenes/CutSceneObject.h"
#include "engine/files/DiscCache.h"
#include "engine/world/ObjectWorld.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline void DestroyAliasPair(TextureAliasPair* a_pair) {
    if (a_pair != 0) {
        a_pair->~TextureAliasPair();
    }
    MemFree(a_pair);
}

// A player's own texture aliases (frees them)
struct PlayerAliasList : public TextureAliasList {
    PlayerAliasList() {
        m_last = 0;
        m_first = 0;
    }
    ~PlayerAliasList() {
        TextureAliasPair* pair = m_first;
        while (pair != 0) {
            TextureAliasPair* next = pair->m_next;
            DestroyAliasPair(pair);
            pair = next;
        }
        m_last = 0;
        m_first = 0;
    }
};

// Walks the list of pairs
struct AliasPairIterator {
    AliasPairIterator(const TextureAliasList& a_list) { m_pair = a_list.m_first; }
    bool IsValid() const { return m_pair != 0; }
    void operator++() {
        if (m_pair != 0) {
            m_pair = m_pair->m_next;
        }
    }
    TextureAliasPair* operator->() const { return m_pair; }

    /* 0x00 */ TextureAliasPair* m_pair;
};

// Whether loading is going on, and one step of it (ResourceSystem.cpp)
bool IsLoadingResources();
int UpdateResourceLoading();
bool g_ignorePadErrors;
// The scripts' vector type
extern gmType GM_VECTOR3;
// The object playing the cut scene
extern GameObject* g_cutSceneObject;
extern "C" {
int stricmp(const char* a_first, const char* a_second);
}

static String GetLevelTextureAlias(const char* a_name);

// Done callbacks of the sound over the music, and of the music
static void OnSoundDone(SoundInstance* a_sound, void* a_data, int a_status);
static void OnMusicDone(SoundInstance* a_sound, void* a_data, int a_status);

static void LoadAliasTexture(const char* a_name) {
    LoadResourceOfType(a_name, FindResourceType("texture"), 0);
}

// Whether the button is held. Not Gamepad::IsHeld, which takes an int and changes the code here.
static inline bool IsHeld(Gamepad* a_pad, unsigned char a_button) {
    int bit = a_pad->m_buttonMap != 0 ? (int)a_pad->m_buttonMap[a_button] : a_button;
    return (a_pad->m_buttons & (1 << bit)) != 0;
}

static inline bool IsHeld(int a_pad, unsigned char a_button) {
    if (a_pad >= 0) {
        Gamepad* gamepad = g_input->GetPad(a_pad, INPUT_ALL);
        if (gamepad != 0 && IsHeld(gamepad, a_button)) {
            return true;
        }
    }
    return false;
}

static inline bool IsNewlyPressed(int a_pad, unsigned int a_mask) {
    if (a_pad >= 0) {
        Gamepad* gamepad = g_input->GetPad(a_pad, INPUT_ALL);
        if (gamepad != 0 && IsNewlyPressed(gamepad, a_mask)) {
            return true;
        }
    }
    return false;
}

// A segment's a_index'th role: its name, its character and who plays it
static inline const char* GetRoleName(MovieSegment* a_segment, int a_index) {
    return a_segment->m_strings->GetString(a_segment->m_roleNames[a_index]);
}

static inline const char* GetCharacterName(MovieSegment* a_segment, int a_index) {
    return a_segment->m_strings->GetString(a_segment->m_characterNames[a_index]);
}

static inline const char* GetPlayerName(MovieSegment* a_segment, int a_index) {
    return a_segment->m_players[a_index].m_chars;
}

static inline void SetPlayerName(MovieSegment* a_segment, int a_index, const char* a_name) {
    a_segment->m_players[a_index] = a_name;
}

// Both need a movie and a playback object
inline bool SBLevel::IsSegmentPlayable(const char* a_segmentName) {
    if (m_currentMovie == 0) {
        return false;
    }
    if (GetObject(m_moviePlaybackObject) == 0) {
        return false;
    }
    if (m_currentMovie != 0) {
        MovieSegment* segment = m_currentMovie->FindSegment(a_segmentName);
        if (segment != 0) {
            return segment->m_isPlayable;
        }
    }
    return false;
}

inline bool SBLevel::IsMoviePlayable() {
    if (m_currentMovie == 0) {
        return false;
    }
    if (GetObject(m_moviePlaybackObject) == 0) {
        return false;
    }
    if (m_currentMovie != 0) {
        return m_currentMovie->AreAllSegmentsPlayable();
    }
    return false;
}

// 0x800CB2A0
SBLevel::SBLevel() : m_textureAliases(0x40), m_isScoringDisabled(false), m_framesSinceLoad(2) {
    m_canZonesStart = true;
    m_arePlayersSpawned = false;
    m_music = 0;
    m_sound = 0;
    m_errorPadIndex = -1;
#if FASTER_LOADING
    m_segmentIndex = -1;
#endif
}

// 0x800CB384
SBLevel::~SBLevel() {
    g_getOtherTextureName = 0;
}

// 0x800CB468
bool SBLevel::Load(const char* a_name) {
    if (World::Load(a_name)) {
        g_getOtherTextureName = GetLevelTextureAlias;
        return true;
    }
    return false;
}

// 0x800CB4A8
// Also stops the music and forgets the players' objects
bool SBLevel::Unload() {
    if (m_loaded) {
        if (m_sound != 0) {
            m_sound->SetCallback(0, 0);
            m_sound->Stop(0.0f, false);
            m_sound = 0;
        }
        if (m_music != 0) {
            m_music->SetCallback(0, 0);
            m_music->Stop(0.0f, false);
            m_music = 0;
        }
        m_musicName.Empty();
        bool result = World::Unload();
        m_playerObjects.Clear();
        m_arePlayersSpawned = false;
        return result;
    }
    return true;
}

// 0x800CB590
void SBLevel::Update(float a_dt) {
    World::Update(a_dt);
#if FASTER_LOADING
    ReadMovieAhead(a_dt);
#endif
    switch (m_framesSinceLoad) {
    case 0:
        m_framesSinceLoad = 1;
        break;
    case 1:
        m_framesSinceLoad = 2;
        break;
    }
}

// 0x800CB5EC
void SBLevel::Draw() {
    World::Draw();
    m_shadows.Draw();
}

// 0x800CB620
Zone* SBLevel::CreateZone(ObjectDataChunk* a_data) {
    if (a_data->m_type == 0xA0002) {
        return new SBZone(this, static_cast<ZoneData*>(a_data));
    }
    return 0;
}

// 0x800CB690
ZoneCollisionWorld* SBLevel::CreateCollisionWorld() {
    return World::CreateCollisionWorld();
}

// 0x800CB6B0
// Objects with any of the flags in the named room, or in the named trigger object; in all rooms
// if the name is empty
int SBLevel::CountObjects(const char* a_name, unsigned int a_flags) {
    if (a_name == 0 || *a_name == '\0') {
        m_scratchObjects.Resize(0);
        GetObjectsWithFlags(&m_scratchObjects, a_flags);
        return m_scratchObjects.m_size;
    }
    Zone* room = FindZone(a_name);
    if (room != 0) {
        int count = 0;
        for (unsigned int i = 0; i < room->m_objects.m_size; i++) {
            GameObject* object = room->m_objects[i];
            if ((object->m_typeFlags & a_flags) != 0) {
                count++;
            }
        }
        return count;
    }
    GameObject* target = FindObject(a_name);
    if (target != 0) {
        int count = 0;
        if (target->m_collide != 0) {
            CollisionObject* collision = target->m_collide->m_object;
            if (collision != 0 && collision->m_kind == 4) {
                CollisionTrigger* trigger = static_cast<CollisionTrigger*>(collision);
                for (int i = 0; i < (int)trigger->m_objects.m_size; i++) {
                    ICollide* object = trigger->m_objects[i]->m_collide;
                    if (object != 0 && (object->m_owner->m_typeFlags & a_flags) != 0) {
                        count++;
                    }
                }
            }
        }
        return count;
    }
    return 0;
}

// 0x800CB810
// True once the game screen has switched to its cut scene state (masks the input)
bool SBLevel::PrepareCutScene() {
    LevelScreenBase* screen = static_cast<LevelScreenBase*>(GetScreen(1));
    if (screen == 0) {
        screen = static_cast<LevelScreenBase*>(GetScreen(2));
        if (screen == 0) {
            return false;
        }
        if (screen->SetState(9)) {
            g_input->PushMask(INPUT_CUTSCENE);
            return true;
        }
    } else if (screen->SetState(5)) {
        g_input->PushMask(INPUT_CUTSCENE);
        return true;
    }
    return false;
}

// 0x800CB8B8
bool SBLevel::BeginCutScene(unsigned int a_mask) {
    LevelScreenBase* screen = static_cast<LevelScreenBase*>(GetScreen(1));
    if (screen == 0) {
        screen = static_cast<LevelScreenBase*>(GetScreen(2));
    }
    if (screen == 0 || screen->m_state != 5) {
        return false;
    }
    m_shadows.RemoveAll();
    if (g_cutSceneObject != 0) {
        CutScenePlayer* player = static_cast<CutScenePlayer*>(g_cutSceneObject->m_think);
        // what this loop did was compiled out
        for (unsigned int i = 0; i < player->m_actors.m_size; i++) {
        }
    }
    return World::BeginCutScene(~(TYPE_FLAG_GAME_OBJECT | TYPE_FLAG_MODEL_OBJECT | TYPE_FLAG_SCRIPTED_OBJECT |
                                  TYPE_FLAG_EFFECT_OBJECT | TYPE_FLAG_WIND_FOLLOWER));
}

// 0x800CB984
bool SBLevel::EndCutScene() {
    LevelScreenBase* screen = static_cast<LevelScreenBase*>(GetScreen(1));
    if (screen == 0) {
        screen = static_cast<LevelScreenBase*>(GetScreen(2));
        if (screen == 0 || screen->m_state != 9) {
            return false;
        }
        g_input->PopMask(INPUT_CUTSCENE);
        screen->SetState(3);
    } else {
        if (screen == 0 || screen->m_state != 5) {
            return false;
        }
        g_input->PopMask(INPUT_CUTSCENE);
        screen->SetState(3);
    }
    return World::EndCutScene();
}

// 0x800CBA54
// Plays a sound over the music, which stops (or pauses if a_pauseMusic). With a_restore the
// music comes back when the sound ends
SoundInstance* SBLevel::PlaySound(float a_fadeTime, const char* a_name, bool a_restore, bool a_pauseMusic) {
    bool stopped = false;
    bool paused = false;
    if (m_music != 0 && !a_pauseMusic) {
        m_music->SetCallback(0, 0);
        m_music->Stop(a_fadeTime, false);
        m_music = 0;
        stopped = true;
    } else if (m_music != 0 && a_pauseMusic) {
        m_music->Pause();
        paused = true;
    }
    m_sound = m_sounds->PlaySound(String(a_name), false, a_fadeTime);
    if (m_sound != 0 && a_restore) {
        m_sound->SetCallback(OnSoundDone, this);
        return m_sound;
    }
    if (a_restore) {
        // The sound failed to start: the music plays on
        if (stopped) {
            m_music = m_sounds->PlaySound(m_musicName, false, 0.0f);
            if (m_music != 0) {
                m_music->SetCallback(OnMusicDone, this);
            }
        } else if (paused && m_music != 0) {
            m_music->Resume();
        }
    } else {
        if (m_sound != 0) {
            m_sound->SetCallback(ClearSoundCallback, &m_sound);
        }
        m_musicName.Empty();
    }
    return m_sound;
}

// 0x800CBBDC
void SBLevel::StopSound(float a_fadeTime) {
    if (m_sound != 0) {
        m_sound->Stop(a_fadeTime, false);
    }
}

// 0x800CBC0C
static void OnSoundDone(SoundInstance* a_sound, void* a_data, int a_status) {
    SBLevel* level = static_cast<SBLevel*>(a_data);
    if (a_status != 0) {
        return;
    }
    level->m_sound = 0;
    if (level->m_music == 0 && level->m_musicName.Length() != 0) {
        level->m_music = level->m_sounds->PlaySound(level->m_musicName, false, 0.0f);
        if (level->m_music != 0) {
            level->m_music->SetCallback(OnMusicDone, level);
        }
    } else if (level->m_music != 0) {
        if (level->m_music->IsPaused()) {
            level->m_music->Resume();
        }
    }
}

// 0x800CBCCC
static void OnMusicDone(SoundInstance* a_sound, void* a_data, int a_status) {
    SBLevel* level = static_cast<SBLevel*>(a_data);
    if (a_status != 0) {
        return;
    }
    if (level->m_music != a_sound) {
        return;
    }
    level->m_music = 0;
}

// 0x800CBCEC
// Only the first four are kept
bool SBLevel::AddPlayerObject(GameObject* a_object) {
    if (a_object != 0) {
        RemovePlayerObject(a_object);
    }
    if (m_playerObjects.m_size >= 4) {
        return false;
    }
    Append(m_playerObjects, a_object);
    return true;
}

// 0x800CBD7C
void SBLevel::RemovePlayerObject(GameObject* a_object) {
    for (unsigned int i = 0; i < m_playerObjects.m_size; i++) {
        if (GetObject(m_playerObjects.m_data[i]) == a_object) {
            m_playerObjects.RemoveAt(i);
            return;
        }
    }
}

// 0x800CBE1C
// -1 if it has none
int SBLevel::GetPlayerPadIndex(int a_index) {
#if AVOID_UB
    // the number isn't checked against the players there are
    if (a_index < 0 || a_index >= (int)m_playerObjects.m_size) {
        return -1;
    }
#endif
    if (m_playerObjects.m_size != 0) {
        GameObject* object = GetObject(m_playerObjects.m_data[a_index]);
        if (object != 0 && object->m_think != 0) {
            return static_cast<IThinkPlayer*>(object->m_think)->m_padIndex;
        }
    }
    return -1;
}

// 0x800CBE88
bool SBLevel::AddJellyfish(GameObject* a_object) {
    RemoveJellyfish(a_object);
    Append(m_jellyfish, a_object);
    return true;
}

// 0x800CBF04
void SBLevel::RemoveJellyfish(GameObject* a_object) {
    for (unsigned int i = 0; i < m_jellyfish.m_size; i++) {
        if (m_jellyfish.m_data[i] == a_object) {
            m_jellyfish.RemoveAt(i);
            return;
        }
    }
}

// 0x800CBFB8
// The XML gives aliases (AliasToAlias) and the players' own prefix (PlayerTextureAliasPrefix)
bool SBLevel::LoadTextureAliasXML(const char* a_path) {
    ArchiveFile file;
    if (!file.Open(a_path, ARCHIVE_OPEN_READ)) {
        return false;
    }
    XmlDocument document;
    if (document.Load(&file)) {
        XmlElement* root = document.m_root;
        if (strcmp(root->m_name.m_chars, "TextureAliases") == 0) {
            for (XmlElement* element = root->FirstChild(); element != 0; element = element->NextSibling()) {
                if (strcmp(element->m_name.m_chars, "AliasToAlias") == 0) {
                    const char* name = element->m_attributes.Get("name");
                    const char* target = element->m_attributes.Get("targetAlias");
                    String key(name);
                    key.ToLower();
                    TextureAlias alias;
                    alias.m_name = target;
                    alias.m_name.ToLower();
                    alias.m_isAlias = true;
                    m_textureAliases.Insert(key, alias);
                } else if (strcmp(element->m_name.m_chars, "PlayerTextureAliasPrefix") == 0) {
                    m_playerAliasPrefix = element->m_attributes.Get("name");
                }
            }
        } else {
            return false;
        }
    }
    return true;
}

// 0x800CC1D8
// The engine's texture alias lookup
static String GetLevelTextureAlias(const char* a_name) {
    if (g_world != 0 && a_name != 0) {
        return GetLevel()->GetTextureAlias(a_name);
    }
    return String("");
}

// 0x800CC238
// An alias of an alias is followed once
String SBLevel::GetTextureAlias(const char* a_name) {
    String key(a_name);
    TextureAlias* alias = m_textureAliases.Find(key);
    if (alias != 0) {
        if (alias->m_isAlias) {
            TextureAlias* target = m_textureAliases.Find(alias->m_name);
            if (target != 0) {
                return String(target->m_name);
            }
        }
        return String(alias->m_name);
    }
    return String("");
}

// 0x800CC308
// Lets the zones start; loaded zones start when it turns on
void SBLevel::SetZonesCanStart(bool a_canStart) {
    if (m_canZonesStart != a_canStart) {
        m_canZonesStart = a_canStart;
        if (a_canStart) {
            for (unsigned int i = 0; i < m_zoneCount; i++) {
                if (m_zones[i] != 0) {
                    static_cast<SBZone*>(m_zones[i])->StartIfPending();
                }
            }
        }
    }
}

// 0x800CC390
// Whether a player's pad holds the button; true with a_anyIfNone if no player has a pad. With
// no player objects, the players doing best are checked (true if there are none)
bool SBLevel::IsVersusScreenSkipButtonDown(unsigned char a_button, bool a_anyIfNone) {
    unsigned int pads = 0;
    unsigned int objects = 0;
    SBLevel* const level = GetLevel();
    for (int i = 0; i < level->m_playerObjects.m_size; i++) {
        GameObjectHandle handle = level->m_playerObjects[i];
        GameObject* object = GetObject(handle);
        if (object != 0) {
            objects++;
            int pad = static_cast<IThinkPlayer*>(object->m_think)->m_padIndex;
            if (pad >= 0) {
                pads++;
                if (IsHeld(pad, a_button)) {
                    return true;
                }
            }
        }
    }
    if (a_anyIfNone && pads == 0) {
        return true;
    }
    if (objects == 0) {
        SBProfile* profile = g_gameData->GetProfile();
        if (profile->m_bestPlayers.m_size != 0) {
            pads = 0;
            for (int i = 0; i < (int)profile->m_bestPlayers.m_size; i++) {
                int pad = g_gameData->GetProfile()->GetPlayer(profile->m_bestPlayers[i])->m_padIndex;
                if (pad >= 0) {
                    pads++;
                    if (IsHeld(pad, a_button)) {
                        return true;
                    }
                }
            }
            if (a_anyIfNone && pads == 0) {
                return true;
            }
        } else {
            return true;
        }
    }
    return false;
}

// 0x800CC604
// Whether the button was just pressed on a player's pad (on any pad if a_anyPad or if no
// player has one)
bool SBLevel::IsButtonPressed(int a_button, bool a_anyPad) {
    if (!a_anyPad && g_gameData->m_profileType != -1 && g_gameData->GetProfile()->HasPadAssigned()) {
        for (unsigned int i = 0; i < 4; i++) {
            int pad = g_gameData->GetProfile()->GetPlayer(i)->m_padIndex;
            if (pad >= 0 && IsNewlyPressed(pad, 1 << a_button)) {
                return true;
            }
        }
    } else {
        for (unsigned int i = 0; i < 4; i++) {
            if (IsNewlyPressed(i, 1 << a_button)) {
                return true;
            }
        }
    }
    return false;
}

// 0x800CC7D0
// Whether a controller is missing. Nothing calls it, and nothing ever sets m_errorPadIndex, so levels
// go on without a message when one is unplugged
int SBLevel::HasPadError() {
    if (g_ignorePadErrors) {
        ClearPadError();
        return 0;
    }
    return m_errorPadIndex >= 0 ? 1 : 0;
}

// 0x800CC810
// Forgets the pad error and hides the HUD's message
void SBLevel::ClearPadError() {
    m_errorPadIndex = -1;
    OverlayLayout* overlay = GetHUD()->m_overlay;
    overlay->SetOverlayStyle(OT_NONE);
    overlay->SetHeadingVisible(false, 0.0f);
    overlay->m_visible = false;
    overlay->SetOverLayPadErrorMessage(false, 0);
}

// 0x800CC878
void SBLevel::OnSetUpdateEnabled(bool a_enabled) {
    if (!a_enabled) {
        ListIterator<IThink> it;
        for (it.Begin(&m_thinkParts); it.IsValid(); ++it) {
            if (*it != 0) {
                (*it)->OnPause();
            }
        }
    }
}

// 0x800CC930
// Casts a_character in the picked group's role in the movie of the current play-through type
void SBLevel::SetPickedRoleCharacter(const char* a_character) {
    int group = g_gameData->GetProfile()->m_groupIndex;
    if (group >= 0 && group < GetCutSceneCharacterCount()) {
        if (g_gameData->m_unlocks.m_playThruType == 0) {
            SetCharacterInRole("bronze", GetCutSceneCharacter(group)->m_name, a_character);
        } else if (g_gameData->m_unlocks.m_playThruType == 1) {
            SetCharacterInRole("silver", GetCutSceneCharacter(group)->m_name, a_character);
        } else {
            SetCharacterInRole("gold", GetCutSceneCharacter(group)->m_name, a_character);
        }
    }
}

// 0x800CCA24
// Gives the role (and the roles sharing its character) to a_character, then works out which
// segments are playable
void SBLevel::SetCharacterInRole(const char* a_movieName, const char* a_role, const char* a_character) {
    String name(a_character);
    if (name.Length() != 0) {
        // as the movies spell it
        name.ToLower();
        if (strcmp(name.m_chars, "spongebob") == 0) {
            name = "bob";
        } else if (strcmp(name.m_chars, "squidward") == 0) {
            name = "squid";
        } else if (strcmp(name.m_chars, "plankton") == 0) {
            name = "plank";
        } else if (strcmp(name.m_chars, "patrick") == 0) {
            name = "pat";
        }
    }
    unsigned int count;
    Movie* movie = g_gameData->FindMovie(a_movieName);
    unsigned int j;
    bool missing;
    if (movie != 0) {
        count = movie->m_segments.m_size;
        for (unsigned int index = 0; index < count; index++) {
            MovieSegment* segment = movie->GetSegment(index);
            if (segment != 0) {
                missing = false;
                for (j = 0; j < ARRAY_SIZE(segment->m_roleNames); j++) {
                    if (strcmp(GetRoleName(segment, j), a_role) == 0) {
                        SetPlayerName(segment, j, name.m_chars);
                        for (unsigned int k = 0; k < ARRAY_SIZE(segment->m_roleNames); k++) {
                            if (j != k) {
                                const char* other = GetCharacterName(segment, k);
                                if (strcmp(GetCharacterName(segment, j), other) == 0) {
                                    SetPlayerName(segment, k, name.m_chars);
                                }
                            }
                        }
                    }
                }
                for (j = 0; j < ARRAY_SIZE(segment->m_roleNames); j++) {
                    if (*GetRoleName(segment, j) != '\0' && *GetPlayerName(segment, j) == '\0') {
                        missing = true;
                        break;
                    }
                }
                segment->m_isPlayable = !missing;
            }
        }
    }
}

// "" if the movie has no such role
static inline const char* GetRoleCharacter(const char* a_movieName, const char* a_role) {
    Movie* movie = g_gameData->FindMovie(a_movieName);
    if (movie != 0) {
        unsigned int count = movie->m_segments.GetSize();
        for (unsigned int index = 0; index < count; index++) {
            MovieSegment* segment = movie->GetSegment(index);
            if (segment != 0) {
                for (unsigned int j = 0; j < ARRAY_SIZE(segment->m_roleNames); j++) {
                    if (strcmp(GetRoleName(segment, j), a_role) == 0) {
                        return GetPlayerName(segment, j);
                    }
                }
            }
        }
    }
    return "";
}

static inline int GetPickedGroup() {
    return g_gameData->GetProfile()->m_groupIndex;
}

// 0x800CCCA4
// The index of the character playing a_role (the picked group's character if 0) in the movie of
// the current play-through type, -1 if none
int SBLevel::FindRoleCharacter(const char* a_role) {
    int group = GetPickedGroup();
    if (group >= 0 && group < GetCutSceneCharacterCount()) {
        const char* role = a_role == 0 ? GetCutSceneCharacter(group)->m_name : a_role;
        int difficulty = g_gameData->m_unlocks.GetPlayThruType();
        String character("");
        if (difficulty == 0) {
            character = GetRoleCharacter("bronze", role);
        } else if (difficulty == 1) {
            character = GetRoleCharacter("silver", role);
        } else {
            character = GetRoleCharacter("gold", role);
        }
        if (character.Length() != 0) {
            character.ToLower();
            if (strcmp(character.m_chars, "bob") == 0) {
                character = "SpongeBob";
            } else if (strcmp(character.m_chars, "squid") == 0) {
                character = "Squidward";
            } else if (strcmp(character.m_chars, "plank") == 0) {
                character = "Plankton";
            } else if (strcmp(character.m_chars, "pat") == 0) {
                character = "Patrick";
            } else if (strcmp(character.m_chars, "sandy") == 0) {
                character = "Sandy";
            } else if (strcmp(character.m_chars, "krabs") == 0) {
                character = "Krabs";
            }
            return GetCharacterIndex(character.m_chars);
        }
    }
    return -1;
}

static inline IScript* GetScript(GameObject* a_object) {
    return a_object->m_script;
}

// 0x800CD0A4
// Calls CallbackPlaySegmentStandAlone on the playback object
void SBLevel::PlayMovieSegment(const char* a_segmentName) {
    if (m_currentMovie == 0) {
        return;
    }
    GameObject* target = LookUpHandle(m_moviePlaybackObject);
    if (target == 0) {
        return;
    }
    // "role=character,role=character"
    String roles("");
    if (m_currentMovie != 0) {
        MovieSegment* segment = m_currentMovie->FindSegment(a_segmentName);
        if (segment != 0) {
            if (!segment->m_isPlayable) {
                return;
            }
            for (unsigned int j = 0; j < ARRAY_SIZE(segment->m_roleNames); j++) {
                const char* role = GetRoleName(segment, j);
                if (*role != '\0') {
                    if (roles.Length() != 0) {
                        roles += ",";
                    }
                    roles += GetRoleName(segment, j);
                    roles += "=";
                    roles += GetPlayerName(segment, j);
                }
            }
        } else {
            return;
        }
    }
    IScript* script = GetScript(target);
    if (script != 0) {
        if (gmCallScript::BeginObject("CallbackPlaySegmentStandAlone", &script->m_table,
                                      script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)target;
            gmCallScript::AddParamString(a_segmentName);
            gmCallScript::AddParamString(roles.m_chars);
            gmCallScript::End();
        }
    }
}

// 0x800CD4A4
// Calls CallbackPlayMovie with the segment count
void SBLevel::PlayMovie() {
    Movie* movie = m_currentMovie;
    if (movie == 0) {
        return;
    }
    GameObject* hud = LookUpHandle(m_moviePlaybackObject);
    if (hud != 0 && movie->AreAllSegmentsPlayable() && hud->m_script != 0) {
        IScript* script = hud->m_script;
        if (gmCallScript::BeginObject("CallbackPlayMovie", &script->m_table, script->GetUserObject(),
                                      true)) {
            gmCallScript::Thread()->m_user = (int)hud;
            gmCallScript::AddParamInt(movie->m_segments.m_size);
            gmCallScript::End();
        }
    }
}

#if FASTER_LOADING
bool HasCutSceneBuffer();

// NULL if the object is gone
static inline CutScenePlayer* GetSegmentPlayer(const GameObjectHandle& a_handle) {
    GameObject* object = LookUpHandle(a_handle);
    return object != 0 ? static_cast<CutScenePlayer*>(object->m_think) : 0;
}

static void UpdateReadingAhead(const GameObjectHandle& a_handle, float a_dt) {
    CutScenePlayer* player = GetSegmentPlayer(a_handle);
    if (player != 0 && player->IsReadingAhead()) {
        player->Update(a_dt);
    }
}

void SBLevel::ReadMovieAhead(float a_dt) {
    UpdateReadingAhead(m_segmentObject, a_dt);
    UpdateReadingAhead(m_nextSegmentObject, a_dt);
    if (m_currentMovie == 0 || m_segmentIndex < 0 || g_cutSceneObject == 0 || !HasCutSceneBuffer()) {
        return;
    }
    CutScenePlayer* player = static_cast<CutScenePlayer*>(g_cutSceneObject->m_think);
    if (player->m_state != CUTSCENE_PLAYING) {
        return;
    }
    // The first segment's start stays in the sound memory, for going back to it
    g_discCache.SetKeepingReads(false);
    int next = m_segmentIndex + 1;
    if (next == m_currentMovie->m_segments.m_size || LookUpHandle(m_nextSegmentObject) != 0 ||
        !player->HasReadEnough()) {
        return;
    }
    MovieSegment* segment = m_currentMovie->GetSegment(next);
    if (!segment->m_isPlayable) {
        return;
    }
    // What only the last segment needed is still there
    FreeUnusedResources(0);
    // As the movie's script makes it, which only does if there's none
    const char* name = segment->m_strings->GetString(segment->m_name);
    GameObject* object = CreateObject(name, name, 0, true);
    if (object != 0) {
        m_nextSegmentObject = object->m_handle;
        String roles("");
        for (int i = 0; i < ARRAY_SIZE(segment->m_roleNames); i++) {
            const char* role = GetRoleName(segment, i);
            if (*role != '\0') {
                if (roles.Length() != 0) {
                    roles += ",";
                }
                roles += role;
                roles += "=";
                roles += GetPlayerName(segment, i);
            }
        }
        GetSegmentPlayer(m_nextSegmentObject)->ReadAhead(roles.m_chars);
    }
}
#endif

// 0x800CD74C
// Calls CallbackMoviePlayDataTransfer with a segment's name and roles
void SBLevel::GetMovieSegmentData(int a_index) {
    if (m_currentMovie == 0) {
        return;
    }
#if FASTER_LOADING
    // The script only destroys the objects it made (without the buffer, none are made here)
    GameObject* last = LookUpHandle(m_segmentObject);
    if (last != 0) {
        QueueDestroy(this, last);
    }
    GameObject* next = LookUpHandle(m_nextSegmentObject);
    if (next != 0 && a_index != m_segmentIndex + 1) {
        QueueDestroy(this, next);
        m_nextSegmentObject = GameObjectHandle();
    }
    m_segmentObject = m_nextSegmentObject;
    m_nextSegmentObject = GameObjectHandle();
    m_segmentIndex = a_index;
    if (HasCutSceneBuffer()) {
        g_discCache.SetKeepingReads(a_index == 0);
    }
#endif
    GameObject* target = LookUpHandle(m_moviePlaybackObject);
    if (target == 0) {
        return;
    }
    // "role=character,role=character"
    String roles("");
    if (m_currentMovie != 0) {
        MovieSegment* segment = m_currentMovie->GetSegment(a_index);
        if (segment != 0) {
            if (!segment->m_isPlayable) {
                return;
            }
            for (unsigned int j = 0; j < ARRAY_SIZE(segment->m_roleNames); j++) {
                const char* role = GetRoleName(segment, j);
                if (*role != '\0') {
                    if (roles.Length() != 0) {
                        roles += ",";
                    }
                    roles += GetRoleName(segment, j);
                    roles += "=";
                    roles += GetPlayerName(segment, j);
                }
            }
            IScript* script = GetScript(target);
            if (script != 0) {
                if (gmCallScript::BeginObject("CallbackMoviePlayDataTransfer", &script->m_table,
                                              script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)target;
                    gmCallScript::AddParamString(segment->m_strings->GetString(segment->m_name));
                    gmCallScript::AddParamString(roles.m_chars);
                    gmCallScript::End();
                }
            }
        } else {
            return;
        }
    }
}

// NULL if the object is gone
static inline GameObject* GetObjectAt(const Array<GameObjectHandle>& a_handles, int a_index) {
    GameObjectHandle handle = a_handles[a_index];
    return GetObject(handle);
}

// 0x800CDB58
// Sorts the player objects in the profile's player order, giving each its pad and skill
void SBLevel::OrderPlayers() {
    GameObject* players[4];
    unsigned int i;
    for (i = 0; i < ARRAY_SIZEU(players); i++) {
        players[i] = 0;
    }
    for (i = 0; i < m_playerObjects.m_size; i++) {
        players[i] = GetObjectAt(m_playerObjects, i);
    }
    m_playerObjects.Resize(0);
    for (i = 0; i < 4; i++) {
        for (int k = 0; k < ARRAY_SIZE(players); k++) {
            GameObject* object = players[k];
            if (object != 0) {
                const char* name = object->m_name.m_chars;
                if (stricmp(name, g_gameData->GetProfile()->GetPlayer(i)->m_name) == 0) {
                    IThinkPlayer* player = static_cast<IThinkPlayer*>(object->m_think);
                    if (player != 0) {
                        player->m_padIndex = g_gameData->GetProfile()->GetPlayer(i)->m_padIndex;
                        player->m_difficulty = g_gameData->GetProfile()->GetPlayer(i)->m_skill;
                    }
                    AddPlayerObject(object);
                    break;
                }
            }
        }
    }
    while (m_playerObjects.m_size < 4) {
        AddPlayerObject(0);
    }
}

// A point's position on the HUD's view (0 to 1 across and down); false if behind the camera
static bool WorldToScreen(int a_camera, const Vector3* a_position, float* a_screen) {
    Viewport* viewport = ViewportAt(a_camera);
    float scale[2] = {0.0f, 0.0f};
    if (!GetViewportSpacePosition(viewport, a_position, a_screen, scale)) {
        return false;
    }
    if (a_screen[2] < 0.0f) {
        return false;
    }
    float viewX, viewY, viewWidth, viewHeight;
    float screenWidth, screenHeight;
    SBHUDisplayModule* hud = GetHUD();
    hud->GetViewArea(&viewX, &viewY, &viewWidth, &viewHeight);
    hud->GetScreenSize(&screenWidth, &screenHeight);
    a_screen[0] = -a_screen[0] / a_screen[2] / scale[0] / 2.0f + 0.5f;
    a_screen[1] = -a_screen[1] / a_screen[2] / scale[1] / 2.0f + 0.5f;
    if (viewport != 0) {
        float cameraX, cameraY, cameraWidth, cameraHeight;
        GetViewportRect(viewport, &cameraX, &cameraY, &cameraWidth, &cameraHeight);
        a_screen[0] = a_screen[0] * cameraWidth + cameraX;
        a_screen[1] = a_screen[1] * cameraHeight + cameraY;
    }
    a_screen[0] = a_screen[0] * (screenWidth / viewWidth) - viewX / viewWidth;
    a_screen[1] = a_screen[1] * (screenHeight / viewHeight) - viewY / viewHeight;
    return true;
}

// 0x800CDE80
// Named after their script functions (real); the gmf prefix is made up

// 0x800CDE80
// PlayMusic(name, fade)
static int gmfMusicManagerPlayMusic(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_FLOAT_PARAM(fade, 1, 0.0f);
    SBLevel* level = GetLevel();
    if (level != 0) {
        if (level->m_music != 0) {
            level->m_music->SetCallback(0, 0);
            level->m_music->Stop(fade, false);
            level->m_music = 0;
        }
        level->m_musicName = name;
        level->m_music = level->m_sounds->PlaySound(level->m_musicName, false, fade);
        if (level->m_music != 0) {
            level->m_music->SetCallback(OnMusicDone, level);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CDFD8
// StopMusic(fade)
static int gmfMusicManagerStopMusic(gmThread* a_thread) {
    SBLevel* level = GetLevel();
    if (level != 0) {
        GM_FLOAT_PARAM(fade, 0, 0.0f);
        if (level->m_music != 0) {
            level->m_music->SetCallback(0, 0);
            level->m_music->Stop(fade, false);
            level->m_music = 0;
        }
        level->m_musicName.Empty();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CE0B0
// PlaySound(name, time, restore, pauseMusic): plays a sound over the music and returns it
static int gmfMusicManagerPlaySound(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_FLOAT_PARAM(time, 1, 0.0f);
    GM_INT_PARAM(restore, 2, 1);
    //! @bug: reads parameter 2 again, so a 4th parameter (pause the music) is ignored. No script
    //! passes one.
#if FIX_BUGS
    GM_INT_PARAM(pauseMusic, 3, 1);
#else
    GM_INT_PARAM(pauseMusic, 2, 1);
#endif
    SBLevel* level = GetLevel();
    if (level != 0) {
        SoundInstance* sound = level->PlaySound(time, name, restore != 0, pauseMusic != 0);
        if (sound != 0) {
            a_thread->PushUser(sound->GetUserObject());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CE244
// StopSound(fade)
static int gmfMusicManagerStopSound(gmThread* a_thread) {
    SBLevel* level = GetLevel();
    if (level != 0) {
        GM_FLOAT_PARAM(fade, 0, 0.0f);
        if (level->m_sound != 0) {
            level->m_sound->Stop(fade, false);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Makes the four players' objects from the level's TMP_Player templates, a_slots saying which
// player goes in each place, and writes that to a_result; false if a slot isn't a player. If
// a_mode < 0 they are named after the place's player
static bool SpawnPlayers(SBLevel* a_level, const int* a_slots, int a_mode, char* a_result) {
    for (unsigned int i = 0; i < 4; i++) {
        if (a_slots[i] < 0 || a_slots[i] >= 4) {
            return false;
        }
        char templateName[32];
        char name[32];
        sprintf(templateName, "TMP_Player_%s_%d", g_gameData->GetProfile()->GetPlayer(a_slots[i])->m_name, i);
        a_result[i] = a_slots[i] + '0';
        ObjectData* objectData = a_level->FindObjectTemplate(templateName);
        if (objectData != 0) {
            strcpy(name, g_gameData->GetProfile()->GetPlayer(a_slots[i])->m_name);
            if (a_mode < 0) {
                strcpy(name, g_gameData->GetProfile()->GetPlayer(i)->m_name);
            }
            a_level->CreateObject(templateName, name, objectData->m_parentName, true);
        }
    }
    return true;
}

// 0x800CE2F4
// LoadAndConfigurePlayers(mode, first): makes the players' objects and returns who is where.
// Mode 1 makes none, -1 puts each in its own place, -2 by pad (the rest at random), else at
// random (in order from first if it's over 0)
static int gmfSBLevelLoadAndConfigurePlayers(gmThread* a_thread) {
    GM_CHECK_INT_PARAM(mode, 0);
    GM_INT_PARAM(first, 1, 0);
    SBLevel* level = GetLevel();
    char result[5] = {0};
    if (level != 0) {
        level->SetZonesCanStart(false);
        switch (mode) {
        case 1:
            break;
        case -1:
            for (int i = 0; i < 4; i++) {
                char templateName[32];
                char name[32];
                sprintf(templateName, "TMP_Player_%s", g_gameData->GetProfile()->GetPlayer(i)->m_name);
                result[i] = i + '0';
                ObjectData* objectData = level->FindObjectTemplate(templateName);
                if (objectData != 0) {
                    strcpy(name, g_gameData->GetProfile()->GetPlayer(i)->m_name);
                    level->CreateObject(templateName, name, objectData->m_parentName, true);
                }
            }
            break;
        case -2: {
            int places[4] = {-1, -1, -1, -1};
            int isFree[4] = {1, 1, 1, 1};
            for (int i = 0; i < ARRAY_SIZE(isFree); i++) {
                int pad = g_gameData->GetProfile()->GetPlayer(i)->m_padIndex;
                if (pad > -1) {
                    places[pad] = i;
                    isFree[i] = 0;
                }
            }
            for (int i = 0; i < ARRAY_SIZE(places); i++) {
                if (places[i] == -1) {
                    places[i] = rand() % 4;
                    while (isFree[places[i]] == 0) {
                        places[i]++;
                        places[i] = places[i] % 4;
                    }
                    isFree[places[i]] = 0;
                }
            }
            SpawnPlayers(level, places, first, result);
            break;
        }
        default: {
            int order[4];
            int isFree[4] = {1, 1, 1, 1};
            for (int i = 0; i < ARRAY_SIZE(order); i++) {
                order[i] = rand() % 4;
                while (isFree[order[i]] == 0) {
                    order[i] = (order[i] + 1) % 4;
                }
                isFree[order[i]] = 0;
            }
            if (first > 0) {
#if AVOID_UB
                // a first player above 4 would write past the list
                int place = (first - 1) % 4;
#else
                int place = first - 1;
#endif
                for (int i = 0; i < ARRAY_SIZE(order); i++) {
                    order[place] = i;
                    place++;
                    place = place % 4;
                }
            } else if (first < 0) {
                for (int i = 0; i < ARRAY_SIZE(order); i++) {
                    order[i] = 0;
                }
            }
            SpawnPlayers(level, order, first, result);
            break;
        }
        }
        level->OrderPlayers();
        level->m_arePlayersSpawned = true;
    }
    a_thread->PushNewString(result);
    return GM_OK;
}

// 0x800CEB14
// LoadAndConfigureTiedPlayers(): makes the objects of the tied players, returns who is where
static int gmfSBLevelLoadAndConfigureTiedPlayers(gmThread* a_thread) {
    SBLevel* level = static_cast<SBLevel*>(g_world);
    char result[5] = {0};
    if (level != 0) {
        if (level->m_canZonesStart) {
            level->m_canZonesStart = false;
        }
        Array<int> tiedPlayers(g_gameData->GetProfile()->m_bestPlayers);
        for (int i = 0; i < (int)tiedPlayers.m_size; i++) {
            char templateName[32];
            char name[32];
            strcpy(name, g_gameData->GetProfile()->GetPlayer(tiedPlayers[i])->m_name);
            sprintf(templateName, "TMP_Player_%s", g_gameData->GetProfile()->FindPlayer(name)->m_name);
            result[i] = i + '0';
            ObjectData* objectData = level->FindObjectTemplate(templateName);
            if (objectData != 0) {
                level->CreateObject(templateName, name, objectData->m_parentName, true);
            }
        }
        level->OrderPlayers();
        level->m_arePlayersSpawned = true;
    }
    a_thread->PushNewString(result);
    return GM_OK;
}

// Destroys the player objects (walking a copy of the list)
static void FreePlayers(SBLevel* a_level) {
    Array<GameObjectHandle> players(a_level->m_playerObjects);
    for (unsigned int i = 0; i < players.m_size; i++) {
        GameObject* object = GetObject(players.m_data[i]);
        if (object != 0) {
            object->Destroy();
        }
    }
}

// 0x800CED1C
// ReConfigurePlayers(places): makes the objects again, one digit per place, and loads them
static int gmfSBLevelReConfigurePlayers(gmThread* a_thread) {
    Stopwatch timer1;
    Stopwatch timer2;
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(places, 0);
    if (strlen(places) != 4) {
        return GM_EXCEPTION;
    }
    SBLevel* const level = GetLevel();
    if (level == 0) {
        return GM_EXCEPTION;
    }
    int order[4] = {-1, -1, -1, -1};
    for (unsigned int i = 0; i < ARRAY_SIZEU(order); i++) {
        order[i] = places[i] - '0';
        if (order[i] < 0 || order[i] >= 4) {
            return GM_EXCEPTION;
        }
    }
    level->m_arePlayersSpawned = false;
    FreePlayers(level);
    char placed[5];
    if (!SpawnPlayers(level, order, 0, placed)) {
        return GM_EXCEPTION;
    }
    level->OrderPlayers();
    level->m_arePlayersSpawned = true;
    // Loads until the new objects are in
    bool loaded;
    do {
        while (IsLoadingResources()) {
            UpdateResourceLoading();
            level->UpdateLoading();
        }
        loaded = true;
        for (unsigned int i = 0; i < level->m_zoneCount; i++) {
            if (!level->m_zones[i]->IsFullyLoaded()) {
                loaded = false;
                break;
            }
        }
    } while (!loaded);
    level->m_framesSinceLoad = 0;
    return GM_OK;
}

static void AddPlayerAliases(SBLevel* a_level, GameObject* a_object) {
    PlayerAliasList list;
    static_cast<IThinkPlayer*>(a_object->m_think)->AddTextureAliases(&list, a_level->m_playerAliasPrefix);
    for (AliasPairIterator entry(list); entry.IsValid(); ++entry) {
        TextureAlias alias;
        alias.m_name = entry->m_texture;
        alias.m_isAlias = false;
        a_level->m_textureAliases.Insert(entry->m_alias, alias);
    }
}

// Aliases of aliases need no texture of their own
static void LoadAliasTextures(const NameHashTable<TextureAlias>& a_aliases) {
    SetPriorityLoading(true);
    for (NameTableIterator<TextureAlias> it(a_aliases); it.IsValid(); ++it) {
        if (!it->m_value.m_isAlias) {
            LoadAliasTexture(it->m_value.m_name.m_chars);
        }
    }
    SetPriorityLoading(false);
}

// 0x800CF10C
// LoadTextureAliasXML(path): also adds the players' own aliases and loads the textures
static int gmfSBLevelLoadTextureAliasXML(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(path, 0);
    SBLevel* level = GetLevel();
    if (level != 0) {
        level->LoadTextureAliasXML(path);
        for (int i = 0; i < level->m_playerObjects.m_size; i++) {
            GameObjectHandle handle = level->m_playerObjects[i];
            GameObject* object = GetObject(handle);
            if (object != 0 && object->m_think != 0) {
                AddPlayerAliases(level, object);
            }
        }
        LoadAliasTextures(level->m_textureAliases);
    }
    return GM_OK;
}

// 0x800CF37C
// UnLoadTextureAliases(): releases the textures and forgets the aliases
static int gmfSBLevelUnLoadTextureAliases(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBLevel* level = static_cast<SBLevel*>(g_world);
    if (level != 0) {
        for (NameTableIterator<TextureAlias> it(level->m_textureAliases); it.IsValid(); ++it) {
            if (!it->m_value.m_isAlias) {
                ResourceFile* texture = FindResource(it->m_value.m_name.m_chars);
                if (texture != 0) {
                    texture->Release();
                }
            }
        }
        level->m_textureAliases.Clear();
    }
    return GM_OK;
}

// 0x800CF474
// PlayersAreLoaded()
static int gmfSBLevelPlayersAreLoaded(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int loaded = 0;
    SBLevel* level = static_cast<SBLevel*>(g_world);
    if (level != 0 && level->m_arePlayersSpawned) {
        loaded = 1;
#if AVOID_UB
        // there may be fewer than four players
        for (int i = 0; i < (int)level->m_playerObjects.m_size; i++)
#else
        for (int i = 0; i < 4; i++)
#endif
        {
            GameObjectHandle handle = level->m_playerObjects[i];
            GameObject* object = GetObject(handle);
            if (object != 0 && !object->m_isLoaded) {
                loaded = 0;
                break;
            }
        }
    }
    a_thread->PushInt(loaded);
    return GM_OK;
}

// 0x800CF5B0
// IsVersusScreenSkipButtonDown(): the select button (A)
static int gmfSBLevelIsVersusScreenSkipButtonDown(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBLevel* level = GetLevel();
    if (level != 0) {
        a_thread->PushInt(level->IsVersusScreenSkipButtonDown(MENU_SELECT, false));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CF644
// GetPlayer(index): the player object's script object
static int gmfSBLevelGetPlayer(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    SBLevel* level = static_cast<SBLevel*>(g_world);
    if (level != 0) {
        if (index >= (int)level->m_playerObjects.m_size) {
            return GM_OK;
        }
#if AVOID_UB
        // a negative number would read before the list
        if (index < 0) {
            return GM_OK;
        }
#endif
        GameObjectHandle handle = level->m_playerObjects.m_data[index];
        GameObject* object = GetObject(handle);
        if (object != 0 && object->m_script != 0) {
            a_thread->PushUser(object->m_script->GetUserObject());
        }
    }
    return GM_OK;
}

// 0x800CF76C
// GetPlayerByName(name)
static int gmfSBLevelGetPlayerByName(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    SBLevel* level = static_cast<SBLevel*>(g_world);
    if (level != 0) {
#if AVOID_UB
        // there may be fewer than four players
        for (int i = 0; i < (int)level->m_playerObjects.m_size; i++)
#else
        for (int i = 0; i < 4; i++)
#endif
        {
            GameObjectHandle handle = level->m_playerObjects[i];
            GameObject* object = LookUpHandle(handle);
            if (object != 0 && strcmp(name, object->m_name.m_chars) == 0) {
                if (object->m_script != 0) {
                    a_thread->PushUser(object->m_script->GetUserObject());
                }
                break;
            }
        }
    }
    return GM_OK;
}

// 0x800CF8AC
// GetProgressiveScore(object): 0 if the profile is 0
static int gmfSBLevelGetProgressiveScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    SBLevel* level = static_cast<SBLevel*>(g_world);
    if (level != 0) {
#if AVOID_UB
        // there may be fewer than four players
        for (int i = 0; i < (int)level->m_playerObjects.m_size; i++)
#else
        for (int i = 0; i < 4; i++)
#endif
        {
            GameObjectHandle handle = level->m_playerObjects[i];
            GameObject* player = GetObject(handle);
            if (player != 0 && player == object) {
                if (g_gameData->m_profileType == 0) {
                    a_thread->PushFloat(0.0f);
                } else {
                    a_thread->PushFloat(g_gameData->GetProfile()->GetPlayer(i)->GetProgressiveScore(""));
                }
                return GM_OK;
            }
        }
    }
    a_thread->PushFloat(0.0f);
    return GM_OK;
}

// 0x800CFA90
// GetDifficulty(object): the object's player's skill
static int gmfSBLevelGetDifficulty(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    SBLevel* level = static_cast<SBLevel*>(g_world);
    if (level != 0) {
#if AVOID_UB
        // there may be fewer than four players
        for (int i = 0; i < (int)level->m_playerObjects.m_size; i++)
#else
        for (int i = 0; i < 4; i++)
#endif
        {
            GameObjectHandle handle = level->m_playerObjects[i];
            GameObject* player = GetObject(handle);
            if (player != 0 && player == object) {
                a_thread->PushFloat(g_gameData->GetProfile()->GetPlayer(i)->m_skill);
                return GM_OK;
            }
        }
    }
    a_thread->PushFloat(0.0f);
    return GM_OK;
}

// 0x800CFC0C
// IsWithinScreenSafe(position, camera): position is a vector or an object
static int gmfSBLevelIsWithinScreenSafe(gmThread* a_thread) {
    SBLevel* level = GetLevel();
    ModuleList* screen = GetScreen(g_activeScreen);
    Module* hud = screen->GetModule("HUD");
    if (level != 0 && hud != 0) {
        GM_CHECK_NUM_PARAMS(1);
        Vector3 position(0.0f, 0.0f, 0.0f);
        if (a_thread->ParamType(0) == GM_VECTOR3) {
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, vector, 0);
            position = *vector;
        } else {
            GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
            //! @bug: object isn't checked for NULL (see gmfSBLevelGetScreenPos). No script is known to
            //! pass a destroyed object here.
#if FIX_BUGS
            // a destroyed object isn't on the screen
            if (object == 0) {
                a_thread->PushInt(0);
                return GM_OK;
            }
#endif
            position = RwFrameGetLTM(object->m_frame)->pos;
        }
        int camera = 0;
        if (a_thread->GetNumParams() > 1) {
            GM_CHECK_INT_PARAM(number, 1);
            camera = number;
        }
        float screenPos[3];
        if (WorldToScreen(camera, &position, screenPos) && screenPos[0] >= 0.0f &&
            screenPos[0] <= 1.0f && screenPos[1] >= 0.0f && screenPos[1] <= 1.0f) {
            a_thread->PushInt(1);
            return GM_OK;
        }
        a_thread->PushInt(0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CFF98
// GetScreenPos(position, camera): an array of x and y (0 to 1), or NULL if behind the camera
static int gmfSBLevelGetScreenPos(gmThread* a_thread) {
    SBLevel* level = GetLevel();
    if (level != 0) {
        GM_CHECK_NUM_PARAMS(1);
        Vector3 position(0.0f, 0.0f, 0.0f);
        if (a_thread->ParamType(0) == GM_VECTOR3) {
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, vector, 0);
            position = *vector;
        } else {
            GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
            //! @bug: object isn't checked for NULL, which is what a script's object turns into once it's
            //! destroyed, so this reads through a null pointer. Rubble Rabble can crash here: the
            //! conveyer's OnJammed script waits for the camera shake's track to load, then asks
            //! where the jammed rock is on the screen. If the rock was pulled out with the lever
            //! (or broken) and destroyed during that wait, it's gone by now.
#if FIX_BUGS
            // the answer for a position that isn't seen (Rubble Rabble doesn't get here any more: see
            // gmfRR_Conveyer_UnregisterRock)
            if (object == 0) {
                a_thread->PushNull();
                return GM_OK;
            }
#endif
            position = RwFrameGetLTM(object->m_frame)->pos;
        }
        int camera = 0;
        if (a_thread->GetNumParams() > 1) {
            GM_CHECK_INT_PARAM(number, 1);
            camera = number;
        }
        float screenPos[3];
        if (WorldToScreen(camera, &position, screenPos)) {
            gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
            a_thread->PushNewUser(array, GM_ARRAY);
            gmVariable screenX;
            screenX.SetFloat(screenPos[0]);
            array->SetAt(0, screenX);
            gmVariable screenY;
            screenY.SetFloat(screenPos[1]);
            array->SetAt(1, screenY);
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D0330
// SetProgressiveScore(object, score): scaled and capped by the level's score limits
static int gmfSBLevelSetProgressiveScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    GM_CHECK_FLOAT_PARAM(score, 1);
    SBLevel* level = static_cast<SBLevel*>(g_world);
    if (level != 0) {
        SBGameData* const gameData = g_gameData;
        int i;
        int mode = gameData->m_profileType;
        if (level->m_isScoringDisabled || mode == 2) {
            return GM_OK;
        }
#if AVOID_UB
        // there may be fewer than four players
        for (i = 0; i < (int)level->m_playerObjects.m_size; i++)
#else
        for (i = 0; i < 4; i++)
#endif
        {
            GameObjectHandle handle = level->m_playerObjects[i];
            GameObject* player = GetObject(handle);
            if (player != 0 && player == object) {
                ScoreLimit* limit = gameData->FindScoreLimit(GetCurrentLevel());
                if (limit != 0) {
                    if (mode == 1) {
                        float previous = g_gameData->GetProfile()->GetPlayer(i)->GetProgressiveScore("");
                        score -= previous;
                        score *= limit->m_scoreMultipliers[0];
                        if (score > limit->GetMaxScore()) {
                            score = limit->GetMaxScore();
                        }
                        score += previous;
                    } else {
                        score *= limit->m_scoreMultipliers[g_gameData->m_unlocks.m_playThruType];
                        if (score > limit->GetMaxScore()) {
                            score = limit->GetMaxScore();
                        }
                    }
                }
                g_gameData->GetProfile()->GetPlayer(i)->SetProgressiveScore(score, "");
                return GM_OK;
            }
        }
    }
    return GM_OK;
}

// 0x800D05C4
// SetLastGameScore(object, score): also the level's best score if it beats it
static int gmfSBLevelSetLastGameScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    GM_CHECK_FLOAT_PARAM(score, 1);
    SBLevel* level = static_cast<SBLevel*>(g_world);
    if (level != 0) {
#if AVOID_UB
        // there may be fewer than four players
        for (int i = 0; i < (int)level->m_playerObjects.m_size; i++)
#else
        for (int i = 0; i < 4; i++)
#endif
        {
            GameObjectHandle handle = level->m_playerObjects[i];
            GameObject* player = GetObject(handle);
            if (player != 0 && player == object) {
                g_gameData->GetProfile()->GetPlayer(i)->m_lastScore = score;
                if (!level->m_isScoringDisabled) {
                    SBGameData* gameData = g_gameData;
                    ScoreLimit* limit = gameData->FindScoreLimit(GetCurrentLevel());
                    if (limit != 0 && score > limit->m_bestScore) {
                        limit->m_bestScore = score;
                    }
                }
                return GM_OK;
            }
        }
    }
    return GM_OK;
}

// 0x800D078C
// GetMovieCatalogueSize()
static int gmfSBLevelGetMovieCatalogueSize(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBLevel* level = GetLevel();
    if (level != 0) {
        a_thread->PushInt(g_gameData->m_movies.m_size);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D0824
// AddMovie(name)
static int gmfSBLevelAddMovie(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (GetLevel() != 0) {
        g_gameData->AddMovie(name);
    }
    return GM_OK;
}

static inline void AddPlayableSegment(const char* a_movieName, const char* a_segmentName) {
    Movie* movie = g_gameData->FindMovie(a_movieName);
    if (movie != 0) {
        movie->AddSegment(a_segmentName);
        MovieSegment* segment = movie->FindSegment(a_segmentName);
        segment->m_isPlayable = true;
    }
}

// 0x800D0898
// AddSegmentToMovie(movie, segment): playable, as it has no roles
static int gmfSBLevelAddSegmentToMovie(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(movieName, 0);
    GM_CHECK_STRING_PARAM(segmentName, 1);
    if (GetLevel() != 0) {
        AddPlayableSegment(movieName, segmentName);
    }
    return GM_OK;
}

// Puts the role in the segment's first empty place
static inline void AddRole(MovieSegment* a_segment, const char* a_role, const char* a_character) {
    for (unsigned int j = 0; j < ARRAY_SIZE(a_segment->m_roleNames); j++) {
        if (strcmp(GetRoleName(a_segment, j), a_role) != 0 &&
            *GetRoleName(a_segment, j) == '\0') {
            a_segment->m_roleNames[j] = a_segment->m_strings->AddString(a_role);
            a_segment->m_characterNames[j] = a_segment->m_strings->AddString(a_character);
            break;
        }
    }
}

// 0x800D095C
// AddRoleToSegment(movie, segment, role, character): the segment isn't playable until cast
static int gmfSBLevelAddRoleToSegment(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(4);
    GM_CHECK_STRING_PARAM(movieName, 0);
    GM_CHECK_STRING_PARAM(segmentName, 1);
    GM_CHECK_STRING_PARAM(role, 2);
    GM_CHECK_STRING_PARAM(character, 3);
    if (GetLevel() != 0) {
        Movie* movie = g_gameData->FindMovie(movieName);
        if (movie != 0) {
            MovieSegment* segment = movie->FindSegment(segmentName);
            if (segment != 0) {
                AddRole(segment, role, character);
                segment->m_isPlayable = false;
            }
        }
    }
    return GM_OK;
}

// 0x800D0ACC
// SetCharacterInRole(movie, role, character)
static int gmfSBLevelSetCharacterInRole(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_STRING_PARAM(movieName, 0);
    GM_CHECK_STRING_PARAM(role, 1);
    GM_CHECK_STRING_PARAM(character, 2);
    SBLevel* level = GetLevel();
    if (level != 0) {
        level->SetCharacterInRole(movieName, role, character);
    }
    return GM_OK;
}

// 0x800D0B74
// SetMoviePlaybackObject(object)
static int gmfSBLevelSetMoviePlaybackObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    SBLevel* level = GetLevel();
    if (level != 0) {
        level->m_moviePlaybackObject = object;
    }
    return GM_OK;
}

// 0x800D0BEC
// IsMoviePlaying(): whether a movie is set
static int gmfSBLevelIsMoviePlaying(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBLevel* level = GetLevel();
    if (level != 0) {
        if (level->m_currentMovie != 0) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D0CC0
// SetCurrentMovie(name): with no segment
static int gmfSBLevelSetCurrentMovie(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(name, 0);
    strcpy(g_movieName, name);
    strcpy(g_movieSegmentName, "");
    SBLevel* level = GetLevel();
    if (level != 0) {
        level->m_currentMovie = g_gameData->FindMovie(name);
    }
    return GM_OK;
}

// 0x800D0D60
// IsMovieSegmentPlayable(segment)
static int gmfSBLevelIsMovieSegmentPlayable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(segmentName, 0);
    SBLevel* level = GetLevel();
    if (level != 0) {
        if (level->IsSegmentPlayable(segmentName)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D0EF4
// IsMoviePlayable()
static int gmfSBLevelIsMoviePlayable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBLevel* level = GetLevel();
    if (level != 0) {
        if (level->IsMoviePlayable()) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D1054
// PlayMovieSegment(segment, standAlone): a standalone one is left for PlayCuedMovie
static int gmfSBLevelPlayMovieSegment(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(segmentName, 0);
    int standAlone = a_thread->ParamInt(1, 0);
    strcpy(g_movieSegmentName, segmentName);
    if (standAlone == 0 && GetLevel() != 0) {
        GetLevel()->PlayMovieSegment(segmentName);
    }
    return GM_OK;
}

// 0x800D1108
// PlayMovie()
static int gmfSBLevelPlayMovie(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (GetLevel() != 0) {
        GetLevel()->PlayMovie();
    }
    return GM_OK;
}

// 0x800D114C
// GetMovieSegmentData(index)
static int gmfSBLevelGetMovieSegmentData(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    if (GetLevel() != 0) {
        GetLevel()->GetMovieSegmentData(index);
    }
    return GM_OK;
}

// 0x800D11B8
// PlayCuedMovie(): plays the movie or segment set, then forgets them
static int gmfSBLevelPlayCuedMovie(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBLevel* level = GetLevel();
    if (level != 0) {
        level->m_currentMovie = g_gameData->FindMovie(g_movieName);
        if (g_movieSegmentName[0] != '\0') {
            level->PlayMovieSegment(g_movieSegmentName);
        } else {
            level->PlayMovie();
        }
    }
    strcpy(g_movieName, "");
    strcpy(g_movieSegmentName, "");
    return GM_OK;
}

// 0x800D1268
// ScoreLimitsExist(): the number of score limits
static int gmfSBLevelScoreLimitsExist(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->m_scoreLimits.m_size);
    return GM_OK;
}

// 0x800D12BC
// CreateScoreLimit(level, bestScore, three multipliers, three shares, maxScore)
static int gmfSBLevelCreateScoreLimit(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(9);
    GM_CHECK_STRING_PARAM(levelName, 0);
    GM_CHECK_FLOAT_PARAM(bestScore, 1);
    GM_CHECK_FLOAT_PARAM(bronzeMultiplier, 2);
    GM_CHECK_FLOAT_PARAM(silverMultiplier, 3);
    GM_CHECK_FLOAT_PARAM(goldMultiplier, 4);
    GM_CHECK_FLOAT_PARAM(bronzeShare, 5);
    GM_CHECK_FLOAT_PARAM(silverShare, 6);
    GM_CHECK_FLOAT_PARAM(goldShare, 7);
    GM_CHECK_FLOAT_PARAM(maxScore, 8);
    int game = GetMiniGameIndex(levelName);
    if (game < 0) {
        return GM_EXCEPTION;
    }
    g_gameData->CreateScoreLimit(game, bestScore, bronzeMultiplier, silverMultiplier, goldMultiplier, bronzeShare,
                                 silverShare, goldShare, maxScore);
    return GM_OK;
}

// 0x800D1674
// SetIgnorePadErrors(ignore)
static int gmfSBLevelSetIgnorePadErrors(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(ignore, 0);
    if (GetLevel() != 0) {
        g_ignorePadErrors = ignore == 1;
    }
    return GM_OK;
}

static gmFunctionEntry s_musicManagerLib[] = {
    {"PlayMusic", gmfMusicManagerPlayMusic},
    {"StopMusic", gmfMusicManagerStopMusic},
    {"PlaySound", gmfMusicManagerPlaySound},
    {"StopSound", gmfMusicManagerStopSound},
};

static gmFunctionEntry s_SBLevelLib[] = {
    {"LoadAndConfigurePlayers", gmfSBLevelLoadAndConfigurePlayers},
    {"LoadAndConfigureTiedPlayers", gmfSBLevelLoadAndConfigureTiedPlayers},
    {"ReConfigurePlayers", gmfSBLevelReConfigurePlayers},
    {"LoadTextureAliasXML", gmfSBLevelLoadTextureAliasXML},
    {"UnLoadTextureAliases", gmfSBLevelUnLoadTextureAliases},
    {"PlayersAreLoaded", gmfSBLevelPlayersAreLoaded},
    {"IsVersusScreenSkipButtonDown", gmfSBLevelIsVersusScreenSkipButtonDown},
    {"GetPlayer", gmfSBLevelGetPlayer},
    {"GetPlayerByName", gmfSBLevelGetPlayerByName},
    {"GetProgressiveScore", gmfSBLevelGetProgressiveScore},
    {"SetProgressiveScore", gmfSBLevelSetProgressiveScore},
    {"SetLastGameScore", gmfSBLevelSetLastGameScore},
    {"GetDifficulty", gmfSBLevelGetDifficulty},
    {"IsWithinScreenSafe", gmfSBLevelIsWithinScreenSafe},
    {"GetScreenPos", gmfSBLevelGetScreenPos},
    {"GetMovieCatalogueSize", gmfSBLevelGetMovieCatalogueSize},
    {"AddMovie", gmfSBLevelAddMovie},
    {"AddSegmentToMovie", gmfSBLevelAddSegmentToMovie},
    {"AddRoleToSegment", gmfSBLevelAddRoleToSegment},
    {"SetCharacterInRole", gmfSBLevelSetCharacterInRole},
    {"IsMoviePlaying", gmfSBLevelIsMoviePlaying},
    {"SetCurrentMovie", gmfSBLevelSetCurrentMovie},
    {"SetMoviePlaybackObject", gmfSBLevelSetMoviePlaybackObject},
    {"IsMovieSegmentPlayable", gmfSBLevelIsMovieSegmentPlayable},
    {"IsMoviePlayable", gmfSBLevelIsMoviePlayable},
    {"PlayMovieSegment", gmfSBLevelPlayMovieSegment},
    {"PlayMovie", gmfSBLevelPlayMovie},
    {"GetMovieSegmentData", gmfSBLevelGetMovieSegmentData},
    {"PlayCuedMovie", gmfSBLevelPlayCuedMovie},
    {"ScoreLimitsExist", gmfSBLevelScoreLimitsExist},
    {"CreateScoreLimit", gmfSBLevelCreateScoreLimit},
    {"SetIgnorePadErrors", gmfSBLevelSetIgnorePadErrors},
};

// 0x800D16D4
void BindSBLevelLib(gmMachine* a_machine) {
    a_machine->RegisterLibrary(s_musicManagerLib, ARRAY_SIZE(s_musicManagerLib), "MusicManager");
    a_machine->RegisterLibrary(s_SBLevelLib, ARRAY_SIZE(s_SBLevelLib), "SBLevel");
}
