#ifndef GAME_SBGAMEGROUP_H
#define GAME_SBGAMEGROUP_H

#include "game/system/CopyableValueArray.h"
#include "engine/EngineTypes.h"
#include "engine/util/SharedString.h"
#include "engine/files/Streams.h"
#include "engine/macros.h"
#include "gmUserObject.h"

// The file name is made up (the original's isn't known).
// The game's saved data (SBGameGroup.cpp): the settings, three profiles, what is unlocked, the
// movies and the score limits, all written to and read from a save. SBGameGroup is a real name (a
// script type); the other names are made up. Unknown things keep their address names.

class gmMachine;
class gmThread;

// The number of the game with the given id, -1 if there's none (SBGame.cpp)
int GetMiniGameIndex(const char* a_name);

// A game in a group
struct SBGameGroupGame {
    /* 0x00 */ char m_id[0x20];
    /* 0x20 */ char m_gameNameStringId[0x40];
    /* 0x60 */ char m_gameHelpStringId[0x20];
    /* 0x80 */ char m_gameInstructionsStringId[0x20];
    /* 0xA0 */ int m_gameHasMultiCharacter;  // several characters can play it
};

// A group of games, with its script functions
class SBGameGroup {  // real (script)
public:
    SBGameGroup() {
        m_scriptObject = 0;
        m_games.Clear();
        m_gameCount = 0;
    }
    ~SBGameGroup();
    virtual void Serialize(StreamBuffer* a_stream);

    // Adds the game with the given id (false if there's none)
    bool AddGame(const char* a_id);
    gmUserObject* GetScriptObject();  // made on first use
    // RemoveAllGames also picks again if this is the picked group; DeleteGames doesn't
    void DeleteGames();
    void RemoveAllGames();
    // False if the game isn't in the group
    bool RemoveGame(const char* a_id);
    void ReleaseScriptObject() {
        if (m_scriptObject != 0) {
            m_scriptObject->m_user = 0;
            m_scriptObject = 0;
        }
    }
    // -1 or 0 if there's no such game
    int FindGameIndex(const char* a_id) {
        for (unsigned int i = 0; i < m_games.m_size; i++) {
            if (stricmp(m_games.m_data[i]->m_id, a_id) == 0) {
                return i;
            }
        }
        return -1;
    }
    SBGameGroupGame* FindGame(const char* a_id) {
        int index = FindGameIndex(a_id);
        if (index == -1) {
            return 0;
        }
        return m_games.m_data[index];
    }

    /* 0x04 */ Array<SBGameGroupGame*> m_games;
    /* 0x14 */ char m_name[0x20];
    /* 0x34 */ gmUserObject* m_scriptObject;
    /* 0x38 */ int m_gameCount;
};

// The index of a group's first game
extern int g_firstGameIndex;

// The sound and rumble settings
class DeviceSettings {
public:
    DeviceSettings() {
        m_isInitialized = false;
        m_isPadSettingsPending = false;
    }
    // Sets the defaults the first time, then applies them
    void InitDefaults();
    // Applies the sound settings, and the rumble ones if they're pending
    bool ApplyPending();
    void ApplyDeviceProfile();
    void ApplySoundSettings();
    void ApplyGamePadSettings(int a_player);
    void SerializeSettings(StreamBuffer* a_stream);

    /* 0x00 */ float m_musicVolume;
    /* 0x04 */ float m_sfxVolume;
    /* 0x08 */ bool m_stereo;
    /* 0x09 */ bool m_rumbleEnabled[4];
    /* 0x0D */ bool unkD[4];  // set to 0, only saved and loaded
    /* 0x11 */ bool m_isPadSettingsPending;
    /* 0x12 */ bool m_isInitialized;
};

// A player: name, score in each game (by the game's number) and pad
class PlayerRecord {
public:
    void SerializePlayer(StreamBuffer* a_stream);
    // An empty id means the game being played
    float GetProgressiveScore(const char* a_gameId);
    void SetProgressiveScore(float a_score, const char* a_gameId);
#if AVOID_UB
    // An unknown id gives -1, and there are more game ids than scores: either would be past the array
    bool HasScore(const char* a_gameId) {
        int game = GetMiniGameIndex(a_gameId);
        return game >= 0 && game < ARRAY_SIZE(m_scores);
    }
#endif
    // The sum of its scores
    float GetTotalScore();
    void SetName(const char* a_name);
    void Reset(const char* a_name, int a_padIndex) {
        SetName(a_name);
        for (int i = 0; i < ARRAY_SIZE(m_scores); i++) {
            m_scores[i] = 0.0f;
        }
        m_skill = 0.5f;
        m_padIndex = a_padIndex;
        m_lastScore = 0.0f;
    }

    /* 0x00 */ char m_name[0x20];
    /* 0x20 */ float m_scores[0x20];
    /* 0xA0 */ float m_skill;
    /* 0xA4 */ float m_lastScore;
    /* 0xA8 */ int m_padIndex;
};

// A profile: players, groups of games, the picked group and game, and the players doing best
class SBProfile {
public:
    SBProfile();
    ~SBProfile();
    bool IsValidPlayer(int a_index) { return a_index >= 0 && a_index < ARRAY_SIZE(m_players); }
    PlayerRecord* GetPlayer(int a_index) { return IsValidPlayer(a_index) ? &m_players[a_index] : 0; }
    // Starts over; in the first profile no player has a pad yet
    void InitProfile(int a_index);
    void ResetToDefaults(int a_index);
    void ClearGroups();
    void SerializeProfile(StreamBuffer* a_stream);
    PlayerRecord* FindPlayer(const char* a_name);
    // The tie breaker for the players doing best (-1 if there's none)
    int GetTieBreakerGame();
    void FindBestPlayers();
    // The game number of the picked group's a_index'th game
    int GetGameSceneIndex(int a_index) const;
    // Adds a group (NULL if the name is empty or taken)
    SBGameGroup* AddGroup(const char* a_name);
    bool RemoveAllGroups();
    // The games in all groups, and whether the picked game is its group's last
    int GetTotalGameCount();
    bool IsLastGameOfGroup();
    bool IsLastGame();
    // The game after (or before) the picked one, and the group it's in
    int GetAdjacentGame(int* a_group, bool a_back);
    PlayerRecord* GetPlayerAt(int a_index) {
        bool valid = a_index >= 0;
        if (valid) {
            valid = a_index < ARRAY_SIZE(m_players);
        }
        if (valid) {
            return &m_players[a_index];
        }
        return 0;
    }
    SBGameGroup* GetGroup(unsigned int a_index) const { return m_groups.m_data[a_index]; }
    // NULL if there's no such group
    SBGameGroup* GetGroupAt(unsigned int a_index) { return a_index < m_groups.m_size ? m_groups.m_data[a_index] : 0; }
    bool IsValidGroup(int a_index) { return a_index >= 0 && a_index < (int)m_groups.m_size; }
    // Out of range picks the first
    void SetGroupIndex(int a_index) { m_groupIndex = IsValidGroup(a_index) ? a_index : 0; }
    void SetGameIndex(int a_index) { m_gameIndex = g_firstGameIndex > a_index ? g_firstGameIndex : a_index; }
    // The next (or previous) group with games, -1 if none
    int FindNextGroup(bool a_back) {
        int group = m_groupIndex;
        int step = a_back ? -1 : 1;
        int last = a_back ? 0 : (int)m_groups.m_size - 1;
        bool found = false;
        while (group * step < last) {
            group += step;
            if (GetGroup(group)->m_games.m_size != 0) {
                found = true;
                break;
            }
        }
        return found ? group : -1;
    }
    // Pick the next game, and the one before
    int PushGameIndex();
    void PopGameIndex();
    int FindGroupIndex(const char* a_name);
    // Whether any player has a pad
    bool HasPadAssigned() const;

    /* 0x00 */ PlayerRecord m_players[4];
    /* 0x2B0 */ Array<int> m_bestPlayers;
    /* 0x2C0 */ Array<SBGameGroup*> m_groups;
    /* 0x2D0 */ int m_gameIndex;
    /* 0x2D4 */ int m_groupIndex;
    /* 0x2D8 */ int m_groupCount;
};

// What is unlocked of a game: the game itself and its three medals
struct GameUnlocks {
    // 0x80104274
    GameUnlocks() {
        m_unlocked = 0;
        m_bronze = 0;
        m_silver = 0;
        m_gold = 0;
    }

    /* 0x00 */ bool m_unlocked;
    /* 0x01 */ bool m_bronze;
    /* 0x02 */ bool m_silver;
    /* 0x03 */ bool m_gold;
};

// What a prize awards: a game's medal (0 bronze, 1 silver, 2 gold)
struct Prize {
    void Set(const char* a_gameId, int a_medal) {
        m_gameId = a_gameId;
        m_medal = a_medal;
    }

    /* 0x00 */ const char* m_gameId;
    /* 0x04 */ int m_medal;
};

// The unlocks, how many games have each, and the table of prizes
class Unlocks {
public:
    Unlocks();
    int GetPlayThruType() const { return m_playThruType; }
    void ResetUnlocks();
    void UnlockStartingGames();
    // Award a medal in every game
    void AwardAllBronze();
    void AwardAllSilver();
    // Award the first 28 prizes of the table, and the rest
    void AwardFirstPrizes();
    void AwardSecondPrizes();
    void UnlockMovieMaker();
    void UnlockEverything();
    void FillPrizeTable();
    void SerializeUnlocks(StreamBuffer* a_stream);
    bool IsValidGame(int a_game) { return a_game > -1 && a_game < ARRAY_SIZE(m_games); }
    void UnlockGame(int a_game) {
        if (IsValidGame(a_game) && !m_games[a_game].m_unlocked) {
            m_isChanged = true;
            m_games[a_game].m_unlocked = true;
            m_counts[0]++;
        }
    }
    void AwardBronze(int a_game) {
        if (IsValidGame(a_game) && !m_games[a_game].m_bronze) {
            m_isChanged = true;
            m_games[a_game].m_bronze = true;
            m_counts[1]++;
        }
    }
    void AwardSilver(int a_game) {
        if (IsValidGame(a_game) && !m_games[a_game].m_silver) {
            m_isChanged = true;
            m_games[a_game].m_silver = true;
            m_counts[2]++;
        }
    }
    void AwardGold(int a_game) {
        if (IsValidGame(a_game) && !m_games[a_game].m_gold) {
            m_isChanged = true;
            m_games[a_game].m_gold = true;
            m_counts[3]++;
        }
    }
    void LockGame(int a_game) {
        if (IsValidGame(a_game) && m_games[a_game].m_unlocked) {
            m_games[a_game].m_unlocked = false;
            m_counts[0]--;
        }
    }
    void AwardPrize(Prize a_prize) {
        int game = GetMiniGameIndex(a_prize.m_gameId);
        switch (a_prize.m_medal) {
        case 0:
            AwardBronze(game);
            break;
        case 1:
            AwardSilver(game);
            break;
        case 2:
            AwardGold(game);
            break;
        }
    }

    /* 0x00 */ GameUnlocks m_games[0x20];
    /* 0x80 */ int m_playThruType;
    /* 0x84 */ bool m_isChanged;
    /* 0x85 */ unsigned char m_counts[4];
    /* 0x8C */ Prize m_prizes[0x37];
};

// The strings the movie's segments use, referred to by offset
class StringPool {
public:
    StringPool() {
        m_size = 0;
        m_empty = "";
    }
    void Serialize(StreamBuffer* a_stream);
    // The string's offset (adding it if it isn't there)
    short AddString(const char* a_string);
    // The empty string if the offset is negative
    const char* GetString(int a_offset);

    /* 0x00 */ short m_size;
    /* 0x02 */ char m_data[0x400];
    /* 0x404 */ String m_empty;
};

// A movie's segment: the player, role and character for each role
struct MovieSegment {
    MovieSegment();
    void SerializeSegment(StreamBuffer* a_stream);

    /* 0x00 */ String m_players[0x1A];
    /* 0x68 */ short m_name;
    /* 0x6A */ short m_roleNames[0x1A];
    /* 0x9E */ short m_characterNames[0x1A];
    /* 0xD4 */ StringPool* m_strings;
    /* 0xD8 */ bool unkD8;  // set to 0, only saved and loaded
    /* 0xD9 */ bool m_isPlayable;
};

class Movie {
public:
    Movie();
    ~Movie() { m_segments.Clear(); }
#if AVOID_UB
    // The segments point at their movie's string pool. A copy (the movie list growing) must point
    // them at its own, or they're left with the destroyed one
    Movie(const Movie& a_other)
        : m_name(a_other.m_name), m_segments(a_other.m_segments), m_strings(a_other.m_strings) {
        for (unsigned int i = 0; i < m_segments.m_size; i++) {
            m_segments.m_data[i].m_strings = &m_strings;
        }
    }
#endif
    void AddSegment(const char* a_name);
    // By name, or by index
    MovieSegment* FindSegment(const char* a_name);
    MovieSegment* GetSegment(unsigned int a_index);
    bool AreAllSegmentsPlayable();
    void SerializeMovie(StreamBuffer* a_stream);

    /* 0x00 */ String m_name;
    /* 0x04 */ CopyableValueArray<MovieSegment> m_segments;
    /* 0x14 */ StringPool m_strings;
};

// A game's score limit: best score and the medals' score multipliers and shares
class ScoreLimit {
public:
    // LoadBestScore reads the whole record but keeps only the number and the best score
    void SerializeScoreLimit(StreamBuffer* a_stream);
    void LoadBestScore(StreamBuffer* a_stream);
    // The most points the mini-game gives. m_maxScore is the original's number, also in the save.
#if HALF_LENGTH_MINIGAMES
    float GetMaxScore() const;
#else
    // by reference, so that the original code comes out as it was (the two sums still need the
    // member itself)
    const float& GetMaxScore() const { return m_maxScore; }
#endif

    /* 0x00 */ int m_game;
    /* 0x04 */ float m_bestScore;
    /* 0x08 */ float m_scoreMultipliers[3];
    /* 0x14 */ float m_goalShares[3];
    /* 0x20 */ float m_maxScore;
};

// The movies (growing a_growStep at a time)
class MovieList : public CopyableValueArray<Movie> {
public:
    MovieList(unsigned int a_growStep) { m_growStep = a_growStep; }
    ~MovieList() { Clear(); }
};

#if HALF_LENGTH_MINIGAMES
// Halves what the medals need in the mini-games with a time limit. Run after every load of boot.gm.
void HalveMedalScores();
#endif

// The game's data, as saved
class SBGameData {
public:
    SBGameData();
    SBProfile* GetProfile() { return &m_profiles[m_profileType]; }
    void ResetAll();
    void RemoveAllGroups();
    void ResetProfile();
    void SerializeAll(StreamBuffer* a_stream);
    void SerializeProfileType(StreamBuffer* a_stream);
    void AddMovie(const char* a_name);
    Movie* FindMovie(const char* a_name);
    void SerializeMovies(StreamBuffer* a_stream);
    void SerializeScoreLimits(StreamBuffer* a_stream);
    void CreateScoreLimit(int a_game, float a_bestScore, float a_bronzeMultiplier, float a_silverMultiplier,
                          float a_goldMultiplier, float a_bronzeShare, float a_silverShare, float a_goldShare,
                          float a_maxScore);
    ScoreLimit* FindScoreLimit(int a_game);
    // The name of the picked group's winner; false if nobody reached the score limits
    bool GetGroupWinner(String* a_name);
    // Whether the tie breaker game is played as an audition
    bool IsTieBreakerPlayedAsAudition(const char* a_gameId);

    /* 0x00 */ MovieList m_movies;
    /* 0x10 */ Array<ScoreLimit> m_scoreLimits;
    /* 0x20 */ int m_isLoading;
    /* 0x24 */ DeviceSettings m_settings;
    /* 0x38 */ SBProfile m_profiles[3];
    /* 0x8CC */ Unlocks m_unlocks;
    /* 0xB10 */ long m_profileType;  // the picked profile (a long, unlike the ints around it)
    /* 0xB14 */ bool m_isTripletComplete;
};

// The game's data
extern SBGameData* g_gameData;
// The counts the save's size is worked out from
extern unsigned int g_groupGameCount;
extern unsigned int g_groupCount;
extern int g_bestPlayerCount;

void BindSBGameGroupLib(gmMachine* a_machine);

inline void ClearScores(PlayerRecord* a_player) {
    for (int i = 0; i < ARRAY_SIZE(a_player->m_scores); i++) {
        a_player->m_scores[i] = 0.0f;
    }
}

#endif
