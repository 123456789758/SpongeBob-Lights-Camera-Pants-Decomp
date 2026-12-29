#ifndef GAME_SBLEVEL_H
#define GAME_SBLEVEL_H

#include "engine/objects/GameObject.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "game/system/Inventory.h"
#include "game/rendering/BlobShadows.h"

// The file name is made up (the original's isn't known).
// The level (SBLevel.cpp): the world with the players, their texture aliases, music and movies.
// SBLevel is a real name (a script table); the other names are made up. Unknown things keep their
// address names.

class gmMachine;
class Movie;

// What a texture name stands for
struct TextureAlias {
    /* 0x00 */ String m_name;
    /* 0x04 */ bool m_isAlias;  // the name is an alias too
};

// The level: the players' objects, texture aliases, music and movie
class SBLevel : public World {  // real (script)
public:
    SBLevel();
    virtual ~SBLevel();
    virtual bool Load(const char* a_name);
    virtual bool Unload();
    // Only zones of the level's own type
    virtual Zone* CreateZone(ObjectDataChunk* a_data);
    // Switch the game screen to its cut scene state and back
    virtual bool PrepareCutScene();
    virtual bool BeginCutScene(unsigned int a_mask);
    virtual bool EndCutScene();
    virtual void Update(float a_dt);
    virtual void Draw();
    virtual ZoneCollisionWorld* CreateCollisionWorld();
    virtual bool IsButtonPressed(int a_button, bool a_anyPad);
    virtual int HasPadError();
    // Objects with any of the flags in the named room or trigger
    virtual int CountObjects(const char* a_name, unsigned int a_flags);
    virtual void OnSetUpdateEnabled(bool a_enabled);

    const Array<GameObjectHandle>& GetPlayerObjects() const { return m_playerObjects; }

    // Plays a sound over the music (see SBLevel.cpp)
    SoundInstance* PlaySound(float a_fadeTime, const char* a_name, bool a_restore, bool a_pauseMusic);
    // Stops the sound
    void StopSound(float a_fadeTime);
    bool AddPlayerObject(GameObject* a_object);
    void RemovePlayerObject(GameObject* a_object);
    int GetPlayerPadIndex(int a_index);
    // Adds and removes an object of the second list (jellyfish)
    bool AddJellyfish(GameObject* a_object);
    void RemoveJellyfish(GameObject* a_object);
    bool LoadTextureAliasXML(const char* a_path);
    String GetTextureAlias(const char* a_name);
    // Lets the zones start
    void SetZonesCanStart(bool a_canStart);
    bool IsVersusScreenSkipButtonDown(unsigned char a_button, bool a_anyIfNone);
    // Casts the character in the picked group's role
    void SetPickedRoleCharacter(const char* a_character);
    void SetCharacterInRole(const char* a_movieName, const char* a_role, const char* a_character);
    int FindRoleCharacter(const char* a_role);
    // Call the movie callbacks
    void PlayMovieSegment(const char* a_segmentName);
    void PlayMovie();
    void GetMovieSegmentData(int a_index);
#if FASTER_LOADING
    // Reads the movie's next segment ahead while one is playing
    void ReadMovieAhead(float a_dt);
#endif
    bool IsSegmentPlayable(const char* a_segmentName);
    bool IsMoviePlayable();
    // Sorts the player objects in the profile's order
    void OrderPlayers();
    void ClearPadError();

    // The music's name, the music and the sound
    /* 0x170 */ String m_musicName;
    /* 0x174 */ SoundInstance* m_music;
    /* 0x178 */ SoundInstance* m_sound;
    /* 0x17C */ Array<GameObject*> m_scratchObjects;
    /* 0x18C */ Array<GameObjectHandle> m_playerObjects;
    /* 0x19C */ Array<GameObjectHandle> m_jellyfish;  // jellyfish
    /* 0x1AC */ NameHashTable<TextureAlias> m_textureAliases;
    /* 0x1B8 */ String m_playerAliasPrefix;
    /* 0x1BC */ int m_errorPadIndex;
    /* 0x1C0 */ bool m_canZonesStart;
    /* 0x1C1 */ bool m_arePlayersSpawned;
    /* 0x1C4 */ ShadowManager m_shadows;
    /* 0x21C */ bool m_isScoringDisabled;  // scoring is off
    /* 0x220 */ int m_framesSinceLoad;
    /* 0x224 */ GameObjectHandle m_moviePlaybackObject;
    /* 0x228 */ Movie* m_currentMovie;
#if FASTER_LOADING
    // The movie's segment last asked for (-1 if none), and the objects made here for it and the next one
    int m_segmentIndex;
    GameObjectHandle m_segmentObject;
    GameObjectHandle m_nextSegmentObject;
#endif
};

void BindSBLevelLib(gmMachine* a_machine);

// The world, which in the game is always an SBLevel
static inline SBLevel* GetLevel() {
    return static_cast<SBLevel*>(g_world);
}

#endif
