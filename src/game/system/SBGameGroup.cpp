// The file name is made up (the original's isn't known).
// The game's saved data: the settings, the three profiles, what is unlocked, the movies' segments
// and the score limits, all written to and read from a save. Also SBGameGroup's script functions.
// SBGameGroup and its script functions' names are real (scripts); the other names are made up.
#include "game/system/SBGameGroup.h"
#include "game/system/SBGame.h"
#include "game/UnlockIds.h"
#include "engine/world/World.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/input/Input.h"
#include "engine/sound/SoundSystem.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmUserObject.h"
#if HALF_LENGTH_MINIGAMES
#include "gmStringObject.h"
#include "gmTableObject.h"
#endif
#include <dolphin/os.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

gmType s_SBGameGroupType;
gmType GM_SBGAMEGROUP;
unsigned int g_groupGameCount;
unsigned int g_groupCount;
int g_bestPlayerCount;

// The index of a group's first game
#pragma explicit_zero_data on
int g_firstGameIndex = 0;
#pragma explicit_zero_data off
// The games a bronze and a silver play-through unlock (SBTallyModule has its own copies)
const char* g_bronzeAwardGame = "mg_0003";
const char* g_silverAwardGame = "mg_0097";
// Byte-swapped
static inline unsigned int SwapBytes(unsigned int a_value) {
    return (a_value << 24) | ((a_value & 0xFF00) << 8) | ((a_value >> 8) & 0xFF00) | (a_value >> 24);
}

static inline int SwapBytes(int a_value) {
    return (a_value << 24) | ((a_value & 0xFF00) << 8) | ((a_value >> 8) & 0xFF00) | ((a_value >> 24) & 0xFF);
}

static inline short SwapBytes(short a_value) {
    return (a_value << 8) | ((a_value >> 8) & 0xFF);
}

// The value in the save's byte order
static inline int ToSaveOrder(StreamBuffer* a_stream, int a_value) {
    if (a_stream->m_swapBytes != 0) {
        a_value = SwapBytes(a_value);
    }
    return a_value;
}

static inline unsigned int ToSaveOrder(StreamBuffer* a_stream, unsigned int a_value) {
    long isSwapped = a_stream->m_swapBytes;
    if (isSwapped != 0) {
        a_value = SwapBytes(a_value);
    }
    return a_value;
}

static inline short ToSaveOrder(StreamBuffer* a_stream, short a_value) {
    if (a_stream->m_swapBytes != 0) {
        a_value = SwapBytes(a_value);
    }
    return a_value;
}

static inline float ToSaveOrder(StreamBuffer* a_stream, float a_value) {
    if (a_stream->m_swapBytes != 0) {
#if AVOID_UB
        // reading a float through an int pointer is undefined: copy its bytes
        unsigned int bits;
        memcpy(&bits, &a_value, sizeof(bits));
        bits = SwapBytes(bits);
        memcpy(&a_value, &bits, sizeof(a_value));
#else
        *(unsigned int*)&a_value = SwapBytes(*(unsigned int*)&a_value);
#endif
    }
    return a_value;
}

template <class T>
static inline void WriteValue(StreamBuffer* a_stream, const T& a_value) {
    T ordered = ToSaveOrder(a_stream, a_value);
    a_stream->Write(&ordered, sizeof(T));
}

static inline void WriteValue(StreamBuffer* a_stream, unsigned int a_value) {
    unsigned int ordered = ToSaveOrder(a_stream, a_value);
    a_stream->Write(&ordered, sizeof(ordered));
}

static inline void WriteValue(StreamBuffer* a_stream, short a_value) {
    short ordered = ToSaveOrder(a_stream, a_value);
    a_stream->Write(&ordered, sizeof(ordered));
}

static inline void WriteByte(StreamBuffer* a_stream, char a_byte) {
    a_stream->Write(&a_byte, 1);
}

static inline void ReadValue(StreamBuffer* a_stream, unsigned int& a_value) {
    a_stream->Read(&a_value, 4);
    if (a_stream->m_swapBytes != 0) {
        a_value = SwapBytes(a_value);
    }
}

static inline void ReadValue(StreamBuffer* a_stream, int& a_value) {
    a_stream->Read(&a_value, 4);
    if (a_stream->m_swapBytes != 0) {
        a_value = SwapBytes(a_value);
    }
}

static inline void ReadValue(StreamBuffer* a_stream, short& a_value) {
    a_stream->Read(&a_value, 2);
    if (a_stream->m_swapBytes != 0) {
        a_value = SwapBytes(a_value);
    }
}

static inline void ReadValue(StreamBuffer* a_stream, float& a_value) {
    a_stream->Read(&a_value, 4);
    if (a_stream->m_swapBytes != 0) {
#if AVOID_UB
        // as in ToSaveOrder
        unsigned int bits;
        memcpy(&bits, &a_value, sizeof(bits));
        bits = SwapBytes(bits);
        memcpy(&a_value, &bits, sizeof(a_value));
#else
        *(unsigned int*)&a_value = SwapBytes(*(unsigned int*)&a_value);
#endif
    }
}

static inline void ReadByte(StreamBuffer* a_stream, char& a_byte) {
    a_stream->Read(&a_byte, 1);
}

static inline char ReadByte(StreamBuffer* a_stream) {
    char value;
    a_stream->Read(&value, 1);
    return value;
}

// Copies a name, always ending it
static inline void CopyName(char* a_dest, const char* a_source, int a_size) {
    strncpy(a_dest, a_source, a_size - 1);
    if (strlen(a_source) > a_size - 1) {
        a_dest[a_size - 1] = 0;
    }
#if AVOID_UB
    // a name of exactly a_size - 1 characters gets no end mark above
    a_dest[a_size - 1] = 0;
#endif
}

// Like GM_CHECK_STRING_PARAM, but gives the string object
#define GM_CHECK_STRING_OBJECT_PARAM(VAR, PARAM) \
    if (GM_THREAD_ARG->ParamType((PARAM)) != GM_STRING) { return GM_EXCEPTION; } \
    gmStringObject* VAR = (gmStringObject*)GM_OBJECT(GM_THREAD_ARG->ParamRef((PARAM)));

// The script's this as a group (NULL if it isn't one)
static inline SBGameGroup* GetThisGroup(gmThread* a_thread) {
    return (SBGameGroup*)a_thread->ThisUserCheckType(GM_SBGAMEGROUP);
}

SBGameGroup::~SBGameGroup() {
    ReleaseScriptObject();
    RemoveAllGames();
}

void SBGameGroup::DeleteGames() {
    for (unsigned int i = 0; i < m_games.m_size; i++) {
        delete m_games.m_data[i];
    }
    m_games.Clear();
    m_gameCount = 0;
    g_groupGameCount = m_gameCount;
}

// Also picks the game before if this is the picked group
void SBGameGroup::RemoveAllGames() {
    DeleteGames();
    int group = g_gameData->GetProfile()->FindGroupIndex(m_name);
    if (group >= 0) {
        SBProfile* profile = g_gameData->GetProfile();
        if (profile->m_groupIndex == group) {
            profile->PopGameIndex();
        }
    }
}

// Keeps the picked profile's choice right if this is its group
bool SBGameGroup::RemoveGame(const char* a_id) {
    int index = FindGameIndex(a_id);
    if (index == -1) {
        return false;
    }
    m_games.EraseOrdered(index);
    m_gameCount = m_games.m_size;
    g_groupGameCount = m_gameCount;
    int group = g_gameData->GetProfile()->FindGroupIndex(m_name);
    if (group >= 0) {
        SBProfile* profile = g_gameData->GetProfile();
        if (profile->m_groupIndex == group) {
            int game = profile->m_gameIndex;
            if (m_gameCount == 0) {
                profile->PopGameIndex();
            } else if (index < game) {
                profile->SetGameIndex(game - 1);
            } else if (index == game) {
                if (index == 0) {
                    profile->PopGameIndex();
                } else {
                    profile->SetGameIndex(game - 1);
                }
            }
        }
    }
    return true;
}

// Set once the picked group's last game has been played
extern unsigned char g_isGroupFinished;

// 0x800FD4DC
void SBGameGroup::Serialize(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        const char* name = m_name;
        for (int i = 0; i < ARRAY_SIZE(m_name); i++) {
            WriteByte(a_stream, name[i]);
        }
        int count = m_gameCount;
        WriteValue(a_stream, (unsigned int)count);
        Array<SBGameGroupGame*> games = m_games;
        for (int i = 0; i < count; i++) {
            const char* id = games[i]->m_id;
            for (int j = 0; j < 0x20; j++) {
                WriteByte(a_stream, id[j]);
            }
        }
    } else {
        int count;
        ReadValue(a_stream, count);
        for (int i = 0; i < count; i++) {
            char character;
            char id[0x20];
            for (int j = 0; j < ARRAY_SIZE(id); j++) {
                ReadByte(a_stream, character);
                id[j] = character;
            }
            AddGame(id);
        }
    }
}

// 0x800FD790
bool SBGameGroup::AddGame(const char* a_id) {
    int number = GetMiniGameIndex(a_id);
    if (number != -1) {
        const MiniGameInfo* info = GetMiniGame(number);
        SBGameGroupGame* entry = new SBGameGroupGame;
        strncpy(entry->m_id, info->m_id, sizeof(entry->m_id) - 1);
        entry->m_id[0x1F] = 0;
        strncpy(entry->m_gameNameStringId, info->m_nameTextId, sizeof(entry->m_gameNameStringId) - 1);
        //! @bug: ends the name at 0x1F, not at 0x3F, and the two lines below end the id again instead
        //! of the help and instructions ids. The text ids are short and strncpy pads with zeros, so
        //! nothing comes of it.
#if FIX_BUGS
        entry->m_gameNameStringId[sizeof(entry->m_gameNameStringId) - 1] = 0;
#else
        entry->m_gameNameStringId[0x1F] = 0;
#endif
        strncpy(entry->m_gameHelpStringId, info->m_helpTextId, sizeof(entry->m_gameHelpStringId) - 1);
#if FIX_BUGS
        entry->m_gameHelpStringId[sizeof(entry->m_gameHelpStringId) - 1] = 0;
#else
        entry->m_id[0x1F] = 0;
#endif
        strncpy(entry->m_gameInstructionsStringId, info->m_instructionsTextId,
                sizeof(entry->m_gameInstructionsStringId) - 1);
#if FIX_BUGS
        entry->m_gameInstructionsStringId[sizeof(entry->m_gameInstructionsStringId) - 1] = 0;
#else
        entry->m_id[0x1F] = 0;
#endif
        entry->m_gameHasMultiCharacter = info->m_hasMultiCharacter;
        m_games.Add(entry);
        m_gameCount = m_games.m_size;
        g_groupGameCount = m_gameCount;
        return true;
    }
    return false;
}

// 0x800FD8A8
gmUserObject* SBGameGroup::GetScriptObject() {
    if (m_scriptObject != 0) {
        return m_scriptObject;
    }
    m_scriptObject = g_scriptMachine->AllocUserObject(this, s_SBGameGroupType);
    return m_scriptObject;
}

// 0x800FD8F8
// AddGame(id)
static int gmfSBGameGroupAddGame(gmThread* a_thread) {
    SBGameGroup* group = (SBGameGroup*)a_thread->ThisUserCheckType(GM_SBGAMEGROUP);
    if (group != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        if (group->AddGame(*id)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FDAA0
// RemoveGame(id)
static int gmfSBGameGroupRemoveGame(gmThread* a_thread) {
    SBGameGroup* group = GetThisGroup(a_thread);
    if (group != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(id, 0);
        if (group->RemoveGame(id)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FDCCC
// RemoveAllGames()
static int gmfSBGameGroupRemoveAllGames(gmThread* a_thread) {
    SBGameGroup* group = GetThisGroup(a_thread);
    if (group != 0) {
        GM_CHECK_NUM_PARAMS(0);
        group->RemoveAllGames();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800FDE18
// GetGameNameStringId(id)
static int gmfSBGameGroupGetGameNameStringId(gmThread* a_thread) {
    SBGameGroup* group = (SBGameGroup*)a_thread->ThisUserCheckType(GM_SBGAMEGROUP);
    if (group != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        SBGameGroupGame* game = group->FindGame(*id);
        if (game != 0) {
            a_thread->PushNewString(game->m_gameNameStringId);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FDF78
// GetGameHelpStringId(id)
static int gmfSBGameGroupGetGameHelpStringId(gmThread* a_thread) {
    SBGameGroup* group = (SBGameGroup*)a_thread->ThisUserCheckType(GM_SBGAMEGROUP);
    if (group != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        SBGameGroupGame* game = group->FindGame(*id);
        if (game != 0) {
            a_thread->PushNewString(game->m_gameHelpStringId);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FE0D8
// GetGameInstructionsStringId(id)
static int gmfSBGameGroupGetGameInstructionsStringId(gmThread* a_thread) {
    SBGameGroup* group = (SBGameGroup*)a_thread->ThisUserCheckType(GM_SBGAMEGROUP);
    if (group != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        SBGameGroupGame* game = group->FindGame(*id);
        if (game != 0) {
            a_thread->PushNewString(game->m_gameInstructionsStringId);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FE238
// GetGameHasMultiCharacter(id)
static int gmfSBGameGroupGetGameHasMultiCharacter(gmThread* a_thread) {
    SBGameGroup* group = (SBGameGroup*)a_thread->ThisUserCheckType(GM_SBGAMEGROUP);
    if (group != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        SBGameGroupGame* game = group->FindGame(*id);
        if (game != 0) {
            a_thread->PushInt(game->m_gameHasMultiCharacter);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

static gmFunctionEntry s_SBGameGroupLib[] = {
    {"AddGame", gmfSBGameGroupAddGame},
    {"RemoveGame", gmfSBGameGroupRemoveGame},
    {"RemoveAllGames", gmfSBGameGroupRemoveAllGames},
    {"GetGameNameStringId", gmfSBGameGroupGetGameNameStringId},
    {"GetGameHelpStringId", gmfSBGameGroupGetGameHelpStringId},
    {"GetGameInstructionsStringId", gmfSBGameGroupGetGameInstructionsStringId},
    {"GetGameHasMultiCharacter", gmfSBGameGroupGetGameHasMultiCharacter},
};

// 0x800FE38C
// Nothing to mark
static void SBGameGroupGCTrace(gmMachine* a_machine, gmUserObject* a_object, unsigned int a_mark) {
}

// 0x800FE390
static void SBGameGroupGCDestruct(gmMachine* a_machine, gmUserObject* a_object, unsigned int a_mark) {
    if (a_object->m_user != 0) {
        static_cast<SBGameGroup*>(a_object->m_user)->ReleaseScriptObject();
    }
}

// 0x800FE3B8
void BindSBGameGroupLib(gmMachine* a_machine) {
    GM_SBGAMEGROUP = a_machine->CreateUserType("SBGameGroup");
    s_SBGameGroupType = GM_SBGAMEGROUP;
    a_machine->RegisterTypeLibrary(s_SBGameGroupType, s_SBGameGroupLib, ARRAY_SIZE(s_SBGameGroupLib));
    a_machine->RegisterUserCallbacks(s_SBGameGroupType, SBGameGroupGCTrace, SBGameGroupGCDestruct, 0);
}

// 0x800FE430
SBGameData::SBGameData() : m_movies(8) {
    m_profileType = 0;
    m_isTripletComplete = false;
    m_isLoading = 0;
}

// 0x800FE4CC
// Everything as a new game has it
void SBGameData::ResetAll() {
    m_settings.InitDefaults();
    for (unsigned int i = 0; i < ARRAY_SIZEU(m_profiles); i++) {
        m_profiles[i].InitProfile(i);
    }
    m_unlocks.ResetUnlocks();
    m_isLoading = 0;
}

// 0x800FE540
void SBGameData::RemoveAllGroups() {
    for (unsigned int i = 0; i < ARRAY_SIZEU(m_profiles); i++) {
        m_profiles[i].ClearGroups();
    }
}

// 0x800FE58C
// Profiles as a new game has them, and no movies
void SBGameData::ResetProfile() {
    for (unsigned int i = 0; i < ARRAY_SIZEU(m_profiles); i++) {
        m_profiles[i].ResetToDefaults(i);
    }
    m_unlocks.ResetUnlocks();
    m_movies.Clear();
    m_profileType = 0;
    m_isTripletComplete = false;
    m_isLoading = 0;
}

// 0x800FE608
void SBGameData::SerializeAll(StreamBuffer* a_stream) {
    m_settings.SerializeSettings(a_stream);
    for (unsigned int i = 0; i < ARRAY_SIZEU(m_profiles); i++) {
        m_profiles[i].SerializeProfile(a_stream);
    }
    m_unlocks.SerializeUnlocks(a_stream);
    SerializeProfileType(a_stream);
    SerializeMovies(a_stream);
    SerializeScoreLimits(a_stream);
}

// 0x800FE6A8
void SBGameData::SerializeProfileType(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        WriteValue(a_stream, (unsigned int)m_profileType);
        a_stream->Write(&m_isTripletComplete, sizeof(m_isTripletComplete));
    } else {
        unsigned int type = 0;
        ReadValue(a_stream, type);
        m_profileType = type;
        a_stream->Read(&m_isTripletComplete, sizeof(m_isTripletComplete));
    }
}

// 0x800FE83C
void DeviceSettings::InitDefaults() {
    if (!m_isInitialized) {
        m_musicVolume = 1.0f;
        m_sfxVolume = 1.0f;
        m_stereo = OSGetSoundMode() == 1;
        for (int i = 0; i < ARRAY_SIZE(m_rumbleEnabled); i++) {
            unkD[i] = 0;
            m_rumbleEnabled[i] = 1;
        }
        m_isInitialized = 1;
    }
    ApplyDeviceProfile();
}

// 0x800FE8C4
bool DeviceSettings::ApplyPending() {
    if (m_isPadSettingsPending) {
        for (int i = 0; i < ARRAY_SIZE(m_rumbleEnabled); i++) {
            ApplyGamePadSettings(i);
        }
    }
    ApplySoundSettings();
    return true;
}

// 0x800FE928
void DeviceSettings::ApplyDeviceProfile() {
    ApplySoundSettings();
    m_isPadSettingsPending = 1;
}

// 0x800FE95C
void DeviceSettings::ApplySoundSettings() {
    SoundSystem* const sound = g_soundSystem;
    sound->SetMusicVolume(m_musicVolume);
    sound->SetSFXVolume(m_sfxVolume);
    sound->SetStereo(m_stereo);
    OSSetSoundMode(m_stereo != 0);
}

// 0x800FE9EC
// Stays pending until the pad is there
void DeviceSettings::ApplyGamePadSettings(int a_player) {
    Gamepad* pad = g_input->GetPad(a_player, INPUT_ALL);
    if (pad != 0) {
        pad->SetFlag(PAD_RUMBLE_ON, m_rumbleEnabled[a_player]);
        m_isPadSettingsPending = 0;
    }
}

// 0x800FEA58
void DeviceSettings::SerializeSettings(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        WriteValue(a_stream, m_musicVolume);
        WriteValue(a_stream, m_sfxVolume);
        WriteByte(a_stream, m_stereo);
        for (int i = 0; i < ARRAY_SIZE(m_rumbleEnabled); i++) {
            WriteByte(a_stream, unkD[i]);
            WriteByte(a_stream, m_rumbleEnabled[i]);
        }
    } else {
        char byte;
        ReadValue(a_stream, m_musicVolume);
        ReadValue(a_stream, m_sfxVolume);
        // The sound mode isn't taken from the save
        ReadByte(a_stream, byte);
        for (int i = 0; i < ARRAY_SIZE(m_rumbleEnabled); i++) {
            ReadByte(a_stream, byte);
            unkD[i] = byte != 0;
            ReadByte(a_stream, byte);
            m_rumbleEnabled[i] = byte != 0;
        }
    }
}

// 0x800FEE0C
void PlayerRecord::SerializePlayer(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        for (int i = 0; i < ARRAY_SIZE(m_name); i++) {
            WriteByte(a_stream, m_name[i]);
        }
        for (int i = 0; i < ARRAY_SIZE(m_scores); i++) {
            WriteValue(a_stream, m_scores[i]);
        }
        WriteValue(a_stream, m_skill);
        WriteValue(a_stream, m_padIndex);
        WriteValue(a_stream, m_lastScore);
    } else {
        char byte;
        for (int i = 0; i < ARRAY_SIZE(m_name); i++) {
            ReadByte(a_stream, byte);
            m_name[i] = byte;
        }
        for (int i = 0; i < ARRAY_SIZE(m_scores); i++) {
            ReadValue(a_stream, m_scores[i]);
        }
        ReadValue(a_stream, m_skill);
        ReadValue(a_stream, m_padIndex);
        ReadValue(a_stream, m_lastScore);
    }
}

// 0x800FF250
// An empty id means the game being played
float PlayerRecord::GetProgressiveScore(const char* a_gameId) {
    if (strlen(a_gameId) != 0) {
#if AVOID_UB
        if (!HasScore(a_gameId)) {
            return 0.0f;
        }
#endif
        return m_scores[GetMiniGameIndex(a_gameId)];
    }
    if (g_world != 0) {
#if AVOID_UB
        if (!HasScore(g_world->m_data->m_levelName)) {
            return 0.0f;
        }
#endif
        return m_scores[GetMiniGameIndex(g_world->m_data->m_levelName)];
    }
    return 0.0f;
}

// 0x800FF2D8
float PlayerRecord::GetTotalScore() {
    float total = 0.0f;
    for (int i = 0; i < ARRAY_SIZE(m_scores); i++) {
        total += m_scores[i];
    }
    return total;
}

// 0x800FF370
void PlayerRecord::SetName(const char* a_name) {
    CopyName(m_name, a_name, sizeof(m_name));
}

// 0x800FF3C4
void PlayerRecord::SetProgressiveScore(float a_score, const char* a_gameId) {
    if (strlen(a_gameId) != 0) {
#if AVOID_UB
        if (!HasScore(a_gameId)) {
            return;
        }
#endif
        m_scores[GetMiniGameIndex(a_gameId)] = a_score;
        return;
    }
    if (g_world != 0) {
#if AVOID_UB
        if (!HasScore(g_world->m_data->m_levelName)) {
            return;
        }
#endif
        m_scores[GetMiniGameIndex(g_world->m_data->m_levelName)] = a_score;
    }
}

// 0x800FF450
SBProfile::SBProfile() {
    m_groupCount = 0;
    g_bestPlayerCount = 0;
}

// 0x800FF480
SBProfile::~SBProfile() {
    ClearGroups();
}

// 0x800FF500
void SBProfile::InitProfile(int a_index) {
    ResetToDefaults(a_index);
}

// 0x800FF520
// Default names and no scores; only in other profiles than the first does SpongeBob have a pad
void SBProfile::ResetToDefaults(int a_index) {
    if (a_index != 0) {
        m_players[0].Reset("SpongeBob", 0);
    } else {
        m_players[0].Reset("SpongeBob", -1);
    }
    m_players[1].Reset("Squidward", -1);
    m_players[2].Reset("Sandy", -1);
    m_players[3].Reset("Plankton", -1);
    m_bestPlayers.Clear();
    g_groupCount = 0;
    m_gameIndex = -1;
    m_groupIndex = -1;
}

// 0x800FF990
void SBProfile::ClearGroups() {
    RemoveAllGroups();
    m_bestPlayers.Clear();
    g_bestPlayerCount = 0;
}

// 0x800FF9E4
void SBProfile::SerializeProfile(StreamBuffer* a_stream) {
    for (int i = 0; i < ARRAY_SIZE(m_players); i++) {
        m_players[i].SerializePlayer(a_stream);
    }
    if (a_stream->m_isWriting) {
        WriteValue(a_stream, m_gameIndex);
        WriteValue(a_stream, m_groupIndex);
        unsigned int count = m_bestPlayers.m_size;
        WriteValue(a_stream, count);
        for (unsigned int i = 0; i < count; i++) {
            WriteValue(a_stream, m_bestPlayers.m_data[i]);
        }
        unsigned int groups = m_groupCount;
        WriteValue(a_stream, groups);
        for (unsigned int i = 0; i < groups; i++) {
            GetGroup(i)->Serialize(a_stream);
        }
    } else {
        RemoveAllGroups();
        ReadValue(a_stream, m_gameIndex);
        ReadValue(a_stream, m_groupIndex);
        unsigned int count = 0;
        ReadValue(a_stream, count);
        for (unsigned int i = 0; i < count; i++) {
            int player = -1;
            ReadValue(a_stream, player);
            m_bestPlayers.Add(player);
        }
        g_bestPlayerCount = count;
        unsigned int groups = 0;
        ReadValue(a_stream, groups);
        for (unsigned int i = 0; i < groups; i++) {
            char byte;
            char name[0x20];
            for (int j = 0; j < ARRAY_SIZE(name); j++) {
                ReadByte(a_stream, byte);
                name[j] = byte;
            }
            AddGroup(name)->Serialize(a_stream);
        }
    }
}

// 0x800FFF6C
// NULL if there's no player of that name
PlayerRecord* SBProfile::FindPlayer(const char* a_name) {
    for (int i = 0; i < ARRAY_SIZE(m_players); i++) {
        if (stricmp(a_name, m_players[i].m_name) == 0) {
            return &m_players[i];
        }
    }
    return 0;
}

// 0x800FFFEC
// The tie breaker for the players doing best (-1 if fewer than two)
int SBProfile::GetTieBreakerGame() {
    FindBestPlayers();
    if (g_bestPlayerCount == 3) {
        return GetMiniGameIndex("mg_0098");
    }
    if (g_bestPlayerCount == 2 || g_bestPlayerCount == 4) {
        return GetMiniGameIndex("mg_0099");
    }
    return -1;
}

// Adds the player's scores in the group's games to a_total
static inline void AddGroupScores(SBProfile* a_profile, SBGameGroup* a_group, int a_player, float& a_total) {
    for (int j = 0; j < a_group->m_gameCount; j++) {
        PlayerRecord* player = a_profile->GetPlayerAt(a_player);
        a_total += player->GetProgressiveScore(a_group->m_games[j]->m_id);
    }
}

// 0x80100054
// The players with the highest total in the picked group's games (in profile 2, in the game
// being played)
void SBProfile::FindBestPlayers() {
    float total;
    int bestPlayer = -1;
    int i;
    float best = 0.0f;
    for (i = 0; i < ARRAY_SIZE(m_players); i++) {
        if (g_gameData->m_profileType == 2) {
            total = GetPlayerAt(i)->GetProgressiveScore("");
        } else {
            total = 0.0f;
            int group = g_gameData->GetProfile()->m_groupIndex;
            if (group >= 0 && group < GetCutSceneCharacterCount()) {
                SBGameGroup* picked = g_gameData->GetProfile()->GetGroup(group);
                AddGroupScores(this, picked, i, total);
            }
        }
        if (total > best) {
            m_bestPlayers.Clear();
            best = total;
            bestPlayer = i;
            g_bestPlayerCount = 0;
        } else if (total == best) {
            if (m_bestPlayers.m_size == 0 && bestPlayer >= 0 && bestPlayer < 4) {
                m_bestPlayers.Add(bestPlayer);
                g_bestPlayerCount++;
            }
            if (i >= 0 && i < 4) {
                m_bestPlayers.Add(i);
                g_bestPlayerCount++;
            }
        }
    }
}

// 0x80100368
int SBProfile::GetGameSceneIndex(int a_index) const {
    int game = 0;
    Array<SBGameGroupGame*> games = GetGroup(m_groupIndex)->m_games;
    if (a_index >= 0 && a_index < (int)games.m_size) {
        game = GetMiniGameIndex(games.m_data[a_index]->m_id);
    }
    return game;
}

// 0x8010043C
SBGameGroup* SBProfile::AddGroup(const char* a_name) {
    if (strlen(a_name) == 0) {
        return 0;
    }
    if (FindGroupIndex(a_name) != -1) {
        return 0;
    }
    SBGameGroup* group = new SBGameGroup;
    strcpy(group->m_name, a_name);
    m_groups.Add(group);
    int count = m_groups.m_size;
    if (count > 0) {
        m_groupCount = count;
        int last = count - 1;
        g_groupCount = m_groupCount;
        return GetGroup(last);
    }
    return 0;
}

// 0x8010057C
bool SBProfile::RemoveAllGroups() {
    while (m_groups.m_size != 0) {
        SBGameGroup* group = GetGroup(0);
        group->RemoveAllGames();
        m_groups.RemoveAt(0);
        delete group;
    }
    m_groups.Clear();
    m_groupCount = 0;
    g_groupCount = m_groupCount;
    m_gameIndex = -1;
    m_groupIndex = -1;
    return true;
}

// 0x801007DC
int SBProfile::GetTotalGameCount() {
    int total = 0;
    for (unsigned int i = 0; i < m_groups.m_size; i++) {
        total += GetGroup(i)->m_games.m_size;
    }
    return total;
}

// 0x801008CC
bool SBProfile::IsLastGameOfGroup() {
    bool last = false;
    int game = m_gameIndex;
    if (m_groupIndex < 0 || game == (int)GetGroup(m_groupIndex)->m_games.m_size - 1) {
        last = true;
    }
    return last;
}

// 0x80100908
bool SBProfile::IsLastGame() {
    int group = m_groupIndex;
    if (group == -1) {
        return false;
    }
    return GetAdjacentGame(&group, false) == -1;
}

// 0x80100954
// Returns the game's index in *a_group (-1 if there's none)
int SBProfile::GetAdjacentGame(int* a_group, bool a_back) {
    int game = m_gameIndex;
    if (a_back) {
        if (game <= 0) {
            *a_group = FindNextGroup(a_back);
            if (*a_group == -1) {
                return -1;
            }
            return GetGroup(*a_group)->m_games.m_size - 1;
        }
        return game - 1;
    }
    if (m_groupIndex < 0 || game == (int)GetGroup(m_groupIndex)->m_games.m_size - 1) {
        *a_group = FindNextGroup(false);
        if (*a_group == -1) {
            return -1;
        }
        return 0;
    }
    return game + 1;
}

// 0x80100AC4
// Returns the new game's number, or 0 if there's none
int SBProfile::PushGameIndex() {
    int group = m_groupIndex;
    int game = GetAdjacentGame(&group, false);
    if (group == -1) {
        m_gameIndex = -1;
        m_groupIndex = -1;
        return 0;
    }
    SetGroupIndex(group);
    if (game == -1) {
        m_gameIndex = -1;
        return 0;
    }
    SetGameIndex(game);
    Array<SBGameGroupGame*> games = GetGroup(group)->m_games;
    int number = GetMiniGameIndex(games.m_data[game]->m_id);
    if (number < 0) {
        return 0;
    }
    return number;
}

// 0x80100CB4
void SBProfile::PopGameIndex() {
    int group = -1;
    int game = GetAdjacentGame(&group, true);
    if (game == -1 || group == -1) {
        m_gameIndex = -1;
        m_groupIndex = -1;
        return;
    }
    SetGameIndex(game);
    SetGroupIndex(group);
}

// 0x80100DB0
int SBProfile::FindGroupIndex(const char* a_name) {
    for (unsigned int i = 0; i < m_groups.m_size; i++) {
        if (stricmp(GetGroup(i)->m_name, a_name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x80100E3C
bool SBProfile::HasPadAssigned() const {
    const PlayerRecord* player = m_players;
    for (int i = 0; i < ARRAY_SIZE(m_players); i++, player++) {
        if (player->m_padIndex >= 0) {
            return true;
        }
    }
    return false;
}

// 0x80100E9C
Unlocks::Unlocks() {
    ResetUnlocks();
    FillPrizeTable();
}

#if UNLOCK_EVERYTHING
// Unlocks every mini-game with all three awards, and with them the extras; story mode keeps its
// place. It stays if the game's saved.
static void UnlockAll(Unlocks& a_unlocks) {
    int count = GetMiniGameCount();
    for (int i = 0; i < count; i++) {
        a_unlocks.m_games[i].m_unlocked = true;
        a_unlocks.m_games[i].m_bronze = true;
        a_unlocks.m_games[i].m_silver = true;
        a_unlocks.m_games[i].m_gold = true;
    }
    for (int i = 0; i < ARRAY_SIZE(a_unlocks.m_counts); i++) {
        a_unlocks.m_counts[i] = count;
    }
}
#endif

// 0x80100EF0
void Unlocks::SerializeUnlocks(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        for (int i = 0; i < ARRAY_SIZE(m_games); i++) {
            WriteByte(a_stream, m_games[i].m_unlocked);
            WriteByte(a_stream, m_games[i].m_bronze);
            WriteByte(a_stream, m_games[i].m_silver);
            WriteByte(a_stream, m_games[i].m_gold);
        }
        WriteValue(a_stream, (unsigned int)m_playThruType);
    } else {
        char byte;
        m_counts[0] = m_counts[1] = m_counts[2] = m_counts[3] = 0;
        for (int i = 0; i < ARRAY_SIZE(m_games); i++) {
            ReadByte(a_stream, byte);
            m_games[i].m_unlocked = byte != 0;
            if (m_games[i].m_unlocked) {
                m_counts[0]++;
            }
            ReadByte(a_stream, byte);
            m_games[i].m_bronze = byte != 0;
            if (m_games[i].m_bronze) {
                m_counts[1]++;
            }
            ReadByte(a_stream, byte);
            m_games[i].m_silver = byte != 0;
            if (m_games[i].m_silver) {
                m_counts[2]++;
            }
            ReadByte(a_stream, byte);
            m_games[i].m_gold = byte != 0;
            if (m_games[i].m_gold) {
                m_counts[3]++;
            }
        }
        unsigned int type = 0;
        ReadValue(a_stream, type);
        m_playThruType = type;
#if UNLOCK_EVERYTHING
        UnlockAll(*this);
#endif
    }
}

// 0x80101328
void Unlocks::ResetUnlocks() {
    for (int i = 0; i < ARRAY_SIZE(m_games); i++) {
        m_games[i].m_unlocked = false;
        m_games[i].m_bronze = false;
        m_games[i].m_silver = false;
        m_games[i].m_gold = false;
    }
    m_isChanged = false;
    m_counts[0] = 0;
    m_counts[1] = 0;
    m_counts[2] = 0;
    m_counts[3] = 0;
    m_playThruType = 0;
    UnlockStartingGames();
}

// 0x801013F8
void Unlocks::UnlockStartingGames() {
    const char* games[3] = {"mg_0001", "mg_0018", "mg_0043"};
    for (int i = 0; i < ARRAY_SIZE(games); i++) {
        UnlockGame(GetMiniGameIndex(games[i]));
    }
#if UNLOCK_EVERYTHING
    UnlockAll(*this);
#endif
}

// 0x801014C0
// Also unlocks the bronze play-through's game; locks the rest of the extras
void Unlocks::AwardAllBronze() {
    int count = GetMiniGameCount();
    for (int i = 0; i < count; i++) {
        UnlockGame(i);
        AwardBronze(i);
    }
    m_playThruType = 1;
    UnlockGame(GetMiniGameIndex(g_bronzeAwardGame));
    LockGame(GetMiniGameIndex("mg_0097"));
    LockGame(GetMiniGameIndex("mg_0008"));
    LockGame(GetMiniGameIndex("mg_0046"));
    SaveGame();
}

// 0x801016EC
// Also awards bronze, and unlocks the silver and gold play-throughs' games
void Unlocks::AwardAllSilver() {
    AwardAllBronze();
    for (int i = 0; i < GetMiniGameCount(); i++) {
        AwardSilver(i);
    }
    m_playThruType = 2;
    UnlockGame(GetMiniGameIndex(g_silverAwardGame));
    UnlockGame(GetMiniGameIndex("mg_0008"));
    SaveGame();
}

// 0x80101A48
void Unlocks::AwardFirstPrizes() {
    for (int i = 0; i < 0x1C; i++) {
        AwardPrize(m_prizes[i]);
    }
    m_playThruType = 0;
    SaveGame();
}

// 0x80101BCC
void Unlocks::AwardSecondPrizes() {
    for (int i = 0; i < ARRAY_SIZE(m_prizes) - 0x1C; i++) {
        AwardPrize(m_prizes[0x1C + i]);
    }
    m_playThruType = 0;
    SaveGame();
}

// 0x80101D50
void Unlocks::UnlockMovieMaker() {
    AwardGold(GetMiniGameIndex("mg_0046"));
}

// 0x80101DD4
void Unlocks::UnlockEverything() {
    AwardAllSilver();
    int count = GetMiniGameCount();
    for (int i = 0; i < count; i++) {
        UnlockGame(i);
        AwardBronze(i);
        AwardSilver(i);
        AwardGold(i);
    }
    m_playThruType = 2;
    UnlockMovieMaker();
    SaveGame();
}

// 0x80101F9C
// The medal (0 bronze, 1 silver, 2 gold) of each prize
void Unlocks::FillPrizeTable() {
    m_prizes[0x00].Set("mg_0010", 2);
    m_prizes[0x01].Set("mg_0044", 0);
    m_prizes[0x02].Set("mg_0017", 1);
    m_prizes[0x03].Set("mg_0032", 1);
    m_prizes[0x04].Set("mg_0003", 1);
    m_prizes[0x05].Set("mg_0042", 2);
    m_prizes[0x06].Set("mg_0032", 0);
    m_prizes[0x07].Set("mg_0017", 0);
    m_prizes[0x08].Set("mg_0026", 2);
    m_prizes[0x09].Set("mg_0010", 0);
    m_prizes[0x0A].Set("mg_0043", 2);
    m_prizes[0x0B].Set("mg_0026", 1);
    m_prizes[0x0C].Set("mg_0044", 1);
    m_prizes[0x0D].Set("mg_0044", 2);
    m_prizes[0x0E].Set("mg_0042", 0);
    m_prizes[0x0F].Set("mg_0013", 1);
    m_prizes[0x10].Set("mg_0003", 2);
    m_prizes[0x11].Set("mg_0003", 0);
    m_prizes[0x12].Set("mg_0010", 1);
    m_prizes[0x13].Set("mg_0026", 0);
    m_prizes[0x14].Set("mg_0008", 2);
    m_prizes[0x15].Set("mg_0017", 2);
    m_prizes[0x16].Set("mg_0013", 0);
    m_prizes[0x17].Set("mg_0043", 1);
    m_prizes[0x18].Set("mg_0013", 2);
    m_prizes[0x19].Set("mg_0032", 2);
    m_prizes[0x1A].Set("mg_0043", 0);
    m_prizes[0x1B].Set("mg_0042", 1);
    m_prizes[0x1C].Set("mg_0001", 2);
    m_prizes[0x1D].Set("mg_0005", 2);
    m_prizes[0x1E].Set("mg_0012", 2);
    m_prizes[0x1F].Set("mg_0002", 2);
    m_prizes[0x20].Set("mg_0002", 0);
    m_prizes[0x21].Set("mg_0012", 0);
    m_prizes[0x22].Set("mg_0011", 2);
    m_prizes[0x23].Set("mg_0036", 2);
    m_prizes[0x24].Set("mg_0027", 0);
    m_prizes[0x25].Set("mg_0046", 2);
    m_prizes[0x26].Set("mg_0005", 0);
    m_prizes[0x27].Set("mg_0019", 2);
    m_prizes[0x28].Set("mg_0001", 0);
    m_prizes[0x29].Set("mg_0036", 0);
    m_prizes[0x2A].Set("mg_0027", 2);
    m_prizes[0x2B].Set("mg_0002", 1);
    m_prizes[0x2C].Set("mg_0001", 1);
    m_prizes[0x2D].Set("mg_0005", 1);
    m_prizes[0x2E].Set("mg_0012", 1);
    m_prizes[0x2F].Set("mg_0097", 2);
    m_prizes[0x30].Set("mg_0011", 0);
    m_prizes[0x31].Set("mg_0019", 1);
    m_prizes[0x32].Set("mg_0036", 1);
    m_prizes[0x33].Set("mg_0027", 1);
    m_prizes[0x34].Set("mg_0097", 1);
    m_prizes[0x35].Set("mg_0011", 1);
    m_prizes[0x36].Set("mg_0019", 0);
}

// 0x801021C8
short StringPool::AddString(const char* a_string) {
    if (m_size > 0) {
        const char* cursor = m_data;
        int position = 0;
        while (position < m_size) {
            if (strcmp(cursor, a_string) == 0) {
                return position;
            }
            position += strlen(cursor) + 1;
            cursor = &m_data[position];
        }
    }
#if AVOID_UB
    // the pool has no room left: -1 reads as the empty string
    if (m_size + strlen(a_string) + 1 > sizeof(m_data)) {
        return -1;
    }
#endif
    strcpy(&m_data[m_size], a_string);
    short offset = m_size;
    short length = strlen(a_string);
    m_size += length + 1;
    return offset;
}

// 0x8010229C
const char* StringPool::GetString(int a_offset) {
    if (a_offset >= 0) {
        return &m_data[a_offset];
    }
    return m_empty.CStr();
}

MovieSegment::MovieSegment() {
    m_name = -1;
    m_strings = 0;
    for (int i = 0; i < ARRAY_SIZE(m_roleNames); i++) {
        m_roleNames[i] = -1;
        m_characterNames[i] = -1;
        m_players[i] = "";
    }
    unkD8 = 0;
    m_isPlayable = 0;
}

// 0x801022BC
void MovieSegment::SerializeSegment(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        int i;
        int j;
        WriteValue(a_stream, m_name);
        for (i = 0; i < ARRAY_SIZE(m_roleNames); i++) {
            WriteValue(a_stream, m_roleNames[i]);
        }
        for (i = 0; i < ARRAY_SIZE(m_characterNames); i++) {
            WriteValue(a_stream, m_characterNames[i]);
        }
        for (i = 0; i < ARRAY_SIZE(m_players); i++) {
            char player[0x20];
#if AVOID_UB
            // a longer name would run past the buffer
            strncpy(player, m_players[i].CStr(), sizeof(player));
#else
            strcpy(player, m_players[i].CStr());
#endif
            for (j = 0; j < 8; j++) {
                WriteByte(a_stream, player[j]);
            }
        }
        WriteByte(a_stream, unkD8);
        WriteByte(a_stream, m_isPlayable);
    } else {
        int i;
        int j;
        short value;
        char byte;
        ReadValue(a_stream, value);
        m_name = value;
        for (i = 0; i < ARRAY_SIZE(m_roleNames); i++) {
            ReadValue(a_stream, value);
            m_roleNames[i] = value;
        }
        for (i = 0; i < ARRAY_SIZE(m_characterNames); i++) {
            ReadValue(a_stream, value);
            m_characterNames[i] = value;
        }
        for (i = 0; i < ARRAY_SIZE(m_players); i++) {
            char player[8];
            for (j = 0; j < ARRAY_SIZE(player); j++) {
                ReadByte(a_stream, byte);
                player[j] = byte;
            }
#if AVOID_UB
            // 8 bytes with no end mark: assigning them would read past the array
            char ended[ARRAY_SIZE(player) + 1];
            memcpy(ended, player, sizeof(player));
            ended[sizeof(player)] = 0;
            m_players[i] = ended;
#else
            m_players[i] = player;
#endif
        }
        ReadByte(a_stream, byte);
        unkD8 = byte != 0;
        ReadByte(a_stream, byte);
        m_isPlayable = byte != 0;
    }
}

Movie::Movie() {
    m_name = "";
    m_segments.m_growStep = 0x10;
}

inline void StringPool::Serialize(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        WriteValue(a_stream, m_size);
        for (int i = 0; i < ARRAY_SIZE(m_data); i++) {
            WriteByte(a_stream, m_data[i]);
        }
    } else {
        short value;
        ReadValue(a_stream, value);
        m_size = value;
        for (int i = 0; i < ARRAY_SIZE(m_data); i++) {
            m_data[i] = ReadByte(a_stream);
        }
        printf("Done\n");
    }
}

// 0x801027E4
void Movie::AddSegment(const char* a_name) {
    MovieSegment* segment = m_segments.AddNew();
    segment->m_strings = &m_strings;
    segment->m_name = segment->m_strings->AddString(a_name);
}

// 0x8010296C
// NULL if there's none
MovieSegment* Movie::FindSegment(const char* a_name) {
    for (unsigned int i = 0; i < m_segments.m_size; i++) {
        int offset = m_segments.m_data[i].m_name;
        if (stricmp(m_segments.m_data[i].m_strings->GetString(offset), a_name) == 0) {
            return &m_segments.m_data[i];
        }
    }
    return 0;
}

// 0x80102A1C
// NULL if there's no such segment
MovieSegment* Movie::GetSegment(unsigned int a_index) {
    //! @bug: lets a_index == the number of segments through, one past the last one. Only the
    //! GetMovieSegmentData script function could pass it, and CallbackPlayMovie stops before it,
    //! so nothing does.
#if AVOID_UB || FIX_BUGS
    if (a_index == m_segments.m_size) {
        return 0;
    }
#endif
    if (a_index <= m_segments.m_size) {
        return &m_segments.m_data[a_index];
    }
    return 0;
}

// 0x80102A40
bool Movie::AreAllSegmentsPlayable() {
    if (m_segments.m_size == 0) {
        return false;
    }
    for (unsigned int i = 0; i < m_segments.m_size; i++) {
        if (!m_segments.m_data[i].m_isPlayable) {
            return false;
        }
    }
    return true;
}

// 0x80102A8C
void Movie::SerializeMovie(StreamBuffer* a_stream) {
    m_strings.Serialize(a_stream);
    if (a_stream->m_isWriting) {
        unsigned int count = m_segments.m_size;
        WriteValue(a_stream, count);
        char name[0x20];
#if AVOID_UB
        // a longer name would run past the buffer
        strncpy(name, m_name.CStr(), sizeof(name) - 1);
        name[sizeof(name) - 1] = 0;
#else
        strcpy(name, m_name.CStr());
#endif
        for (int i = 0; i < ARRAY_SIZE(name); i++) {
            WriteByte(a_stream, name[i]);
        }
        for (unsigned int i = 0; i < count; i++) {
            m_segments.m_data[i].SerializeSegment(a_stream);
        }
    } else {
        m_segments.Clear();
        unsigned int count;
        ReadValue(a_stream, count);
        char byte;
        char name[0x20];
        for (int i = 0; i < ARRAY_SIZE(name); i++) {
            ReadByte(a_stream, byte);
            name[i] = byte;
        }
        m_name = name;
        for (unsigned int i = 0; i < count; i++) {
            MovieSegment* segment = m_segments.AddNew();
            segment->m_strings = &m_strings;
            segment->SerializeSegment(a_stream);
        }
    }
}

// 0x80102F18
void SBGameData::AddMovie(const char* a_name) {
    Movie* movie = m_movies.AddNew();
    movie->m_name = a_name;
}

// 0x80103010
// NULL if there's none
Movie* SBGameData::FindMovie(const char* a_name) {
    for (unsigned int i = 0; i < m_movies.m_size; i++) {
        if (stricmp(m_movies.m_data[i].m_name.CStr(), a_name) == 0) {
            return &m_movies.m_data[i];
        }
    }
    return 0;
}

// 0x801030A0
void SBGameData::SerializeMovies(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        unsigned int count = m_movies.GetSize();
        WriteValue(a_stream, count);
        for (unsigned int i = 0; i < count; i++) {
            m_movies.m_data[i].SerializeMovie(a_stream);
        }
    } else {
        m_movies.Clear();
        unsigned int count;
        ReadValue(a_stream, count);
        for (unsigned int i = 0; i < count; i++) {
            m_movies.AddNew()->SerializeMovie(a_stream);
        }
    }
}

// 0x801032AC
void ScoreLimit::SerializeScoreLimit(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        WriteValue(a_stream, m_game);
        WriteValue(a_stream, m_bestScore);
        for (int i = 0; i < ARRAY_SIZE(m_scoreMultipliers); i++) {
            WriteValue(a_stream, m_scoreMultipliers[i]);
            WriteValue(a_stream, m_goalShares[i]);
        }
        WriteValue(a_stream, m_maxScore);
    } else {
        ReadValue(a_stream, m_game);
        ReadValue(a_stream, m_bestScore);
        for (int i = 0; i < ARRAY_SIZE(m_scoreMultipliers); i++) {
            ReadValue(a_stream, m_scoreMultipliers[i]);
            ReadValue(a_stream, m_goalShares[i]);
        }
        ReadValue(a_stream, m_maxScore);
    }
}

// 0x801036E8
// Skips the multipliers and shares; only when reading
void ScoreLimit::LoadBestScore(StreamBuffer* a_stream) {
    if (!a_stream->m_isWriting) {
        float skipped;
        ReadValue(a_stream, m_game);
        ReadValue(a_stream, m_bestScore);
        for (int i = 0; i < ARRAY_SIZE(m_scoreMultipliers); i++) {
            ReadValue(a_stream, skipped);
            ReadValue(a_stream, skipped);
        }
        ReadValue(a_stream, skipped);
    }
}

// 0x801038E8
// While loading, only the best scores of the existing limits are read
void SBGameData::SerializeScoreLimits(StreamBuffer* a_stream) {
    if (a_stream->m_isWriting) {
        unsigned int count = m_scoreLimits.m_size;
        WriteValue(a_stream, count);
        for (unsigned int i = 0; i < m_scoreLimits.m_size; i++) {
            m_scoreLimits.m_data[i].SerializeScoreLimit(a_stream);
        }
    } else {
        unsigned int count;
        ReadValue(a_stream, count);
        if (m_isLoading == 0) {
            m_scoreLimits.Clear();
            for (unsigned int i = 0; i < count; i++) {
                m_scoreLimits.AddNew().SerializeScoreLimit(a_stream);
            }
        } else {
#if AVOID_UB
            // a save with more limits than the game has would run past the array
            for (unsigned int i = 0; i < count && i < m_scoreLimits.m_size; i++)
#else
            for (unsigned int i = 0; i < count; i++)
#endif
            {
                m_scoreLimits.m_data[i].LoadBestScore(a_stream);
            }
        }
    }
}

#if HALF_LENGTH_MINIGAMES
// These have no time limit, so they last as long as in the original
static const char* s_untimedMiniGames[] = {
    "mg_0005",  // Inflatable Pants
    "mg_0011",  // Blistering Barnacles
    "mg_0013",  // Rock Bottom
    "mg_0028",  // Floor It
    "mg_0033",  // Jig on the Brig
    "mg_0036",  // Beats Me
    "mg_0098",  // Two Up
    "mg_0099",  // Rock, Paper, Scissors
};

static bool IsHalfLength(int a_game) {
    for (int i = 0; i < ARRAY_SIZE(s_untimedMiniGames); i++) {
        if (GetMiniGameIndex(s_untimedMiniGames[i]) == a_game) {
            return false;
        }
    }
    return true;
}

float ScoreLimit::GetMaxScore() const {
    // The points a role needs are a share of this
    return IsHalfLength(m_game) ? m_maxScore / 2.0f : m_maxScore;
}

extern gmMachine* g_scriptMachine;

// boot.gm's g_Unlockables holds, per mini-game ("mg_43" is mg_0043), the score (type 1) or the count
// of some feat (type 0) each medal needs. Half as much is needed, rounded up (0 stays 0).
void HalveMedalScores() {
    static const char* s_medals[] = {"bronze", "silver", "gold"};
    gmVariable table = g_scriptMachine->GetGlobals()->Get(g_scriptMachine, "g_Unlockables");
    if (table.m_type != GM_TABLE) {
        return;
    }
    gmTableObject* unlockables = (gmTableObject*)table.m_value.m_ref;
    gmTableIterator it;
    for (gmTableNode* node = unlockables->GetFirst(it); node != 0; node = unlockables->GetNext(it)) {
        if (node->m_key.m_type != GM_STRING || node->m_value.m_type != GM_TABLE) {
            continue;
        }
        gmStringObject* key = (gmStringObject*)node->m_key.m_value.m_ref;
        gmTableObject* needed = (gmTableObject*)node->m_value.m_value.m_ref;
        char name[16];
        sprintf(name, "mg_%04d", atoi(key->GetString() + 3));
        if (!IsHalfLength(GetMiniGameIndex(name))) {
            continue;
        }
        for (int i = 0; i < ARRAY_SIZE(s_medals); i++) {
            gmVariable value = needed->Get(g_scriptMachine, s_medals[i]);
            if (value.m_type == GM_INT) {
                value.SetInt((value.m_value.m_int + 1) / 2);
                needed->Set(g_scriptMachine, s_medals[i], value);
            }
        }
    }
}
#endif

// 0x80103AE8
void SBGameData::CreateScoreLimit(int a_game, float a_bestScore, float a_bronzeMultiplier,
                                  float a_silverMultiplier, float a_goldMultiplier, float a_bronzeShare,
                                  float a_silverShare, float a_goldShare, float a_maxScore) {
    ScoreLimit* limit = &m_scoreLimits.AddNew();
    limit->m_game = a_game;
    limit->m_bestScore = a_bestScore;
    limit->m_scoreMultipliers[0] = a_bronzeMultiplier;
    limit->m_scoreMultipliers[1] = a_silverMultiplier;
    limit->m_scoreMultipliers[2] = a_goldMultiplier;
    limit->m_goalShares[0] = a_bronzeShare;
    limit->m_goalShares[1] = a_silverShare;
    limit->m_goalShares[2] = a_goldShare;
    limit->m_maxScore = a_maxScore;
}

// 0x80103BA8
// NULL if the game has none
ScoreLimit* SBGameData::FindScoreLimit(int a_game) {
    for (unsigned int i = 0; i < m_scoreLimits.m_size; i++) {
        if (m_scoreLimits.m_data[i].m_game == a_game) {
            return &m_scoreLimits.m_data[i];
        }
    }
    return 0;
}

static inline int GetPickedGroup() {
    int group = g_gameData->GetProfile()->m_groupIndex;
    return group;
}

// 0x80103BF0
// The player with the best total in the picked group, if it reaches the games' limits
bool SBGameData::GetGroupWinner(String* a_name) {
    int group = GetPickedGroup();
    if (group >= 0 && group < GetCutSceneCharacterCount()) {
        float totals[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        int difficulty = g_gameData->m_unlocks.GetPlayThruType();
        float tuned = 0.0f;
        SBGameGroup* picked = g_gameData->GetProfile()->m_groups[group];
        for (int i = 0; i < picked->m_gameCount; i++) {
            const char* id = picked->m_games[i]->m_id;
            ScoreLimit* limit = FindScoreLimit(GetMiniGameIndex(id));
#if HALF_LENGTH_MINIGAMES
            tuned += limit->GetMaxScore() * limit->m_goalShares[difficulty];
#else
            tuned += limit->m_maxScore * limit->m_goalShares[difficulty];
#endif
            for (int player = 0; player < ARRAY_SIZE(totals); player++) {
                totals[player] += g_gameData->GetProfile()->GetPlayer(player)->GetProgressiveScore(id);
            }
        }
        float best = 0.0f;
        int bestPlayer = -1;
        for (int player = 0; player < ARRAY_SIZE(totals); player++) {
            if (totals[player] > best) {
                best = totals[player];
                bestPlayer = player;
            }
        }
        if (bestPlayer >= 0 && best >= tuned) {
            *a_name = g_gameData->GetProfile()->GetPlayer(bestPlayer)->m_name;
            return true;
        }
    }
    return false;
}

// 0x80103EB0
// Only for tie breakers: always in profile 2, in profile 1 if the picked group holds it and the
// group isn't finished
bool SBGameData::IsTieBreakerPlayedAsAudition(const char* a_gameId) {
    if (!IsTieBreaker(a_gameId)) {
        return false;
    }
    if (m_profileType == 2) {
        return true;
    }
    if (m_profileType == 1) {
        if (g_isGroupFinished != 0) {
            return false;
        }
        SBProfile* profile = GetProfile();
        if (profile->m_groupIndex != -1) {
            SBGameGroup* group = profile->GetGroupAt(profile->m_groupIndex);
            if (group != 0 && group->FindGame(a_gameId) != 0) {
                return true;
            }
        }
    }
    return false;
}
