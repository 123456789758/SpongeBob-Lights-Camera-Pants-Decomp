#ifndef GAME_ITHINK_BM_MANAGER_H
#define GAME_ITHINK_BM_MANAGER_H

#include "engine/sound/SoundManager.h"
#include "engine/files/ResourceSystem.h"
#include "engine/world/World.h"
#include "game/minigames/sandstadium/beatsme/BMManager.h"
#include "game/minigames/sandstadium/beatsme/BM_Array.h"
#include <new>

class gmMachine;
class gmThread;

// Beats Me: The manager's think part (IThink_BM_Manager.cpp): it runs the rounds and phrases, plays the
// music, loads the track files and answers the manager's BM_ script functions.
// The file name is made up (the original's isn't known). The BM_ function names are real
// (scripts), the rest made up.

class IThink_BM_Player;

// The order of a round's three difficulties, in the track files and tables: level = round * 3 + one
enum { BM_TRACKS_EASY, BM_TRACKS_HARD, BM_TRACKS_MEDIUM };
enum { BM_NUM_ROUNDS = 3, BM_NUM_LEVELS = 9 };

// What the manager is doing
enum {
    BM_MANAGER_WAIT,         // waiting for the next phrase
    BM_MANAGER_DEMONSTRATE,  // Squilliam plays the phrase
    BM_MANAGER_POINT,        // waiting for the bar; Squilliam then points at the players
    BM_MANAGER_REPEAT        // the players repeat the phrase
};

// A section of a song, with each level's tracks
struct BM_Section {
    BM_Section() : m_startTime(0.0f), m_endTime(0.0f), m_beatLength(0.0f) {}

    /* 0x000 */ float m_startTime;
    /* 0x004 */ float m_endTime;
    /* 0x008 */ float m_beatLength;
    /* 0x00C */ BM_TrackTable m_trackIndices[BM_NUM_LEVELS];  // a track's place in m_tracks by name
    /* 0x078 */ BM_Array<BM_Track*> m_tracks[BM_NUM_LEVELS];
    /* 0x108 */ BM_Section* m_prev;
    /* 0x10C */ BM_Section* m_next;
};

// A song's sections
struct BM_SectionList {
    BM_SectionList() { m_first = m_last = 0; }
    ~BM_SectionList() { Clear(); }
    // Frees them all
    void Clear() {
        BM_Section* section = m_first;
        while (section != 0) {
            BM_Section* next = section->m_next;
            if (section != 0) {
                section->~BM_Section();
            }
            MemFree(section);
            section = next;
        }
        m_last = 0;
        m_first = 0;
    }
    void PushBack(BM_Section* a_section) {
        if (m_last == 0) {
            m_last = a_section;
            m_first = a_section;
            a_section->m_next = 0;
            a_section->m_prev = 0;
        } else {
            m_last->m_next = a_section;
            a_section->m_prev = m_last;
            a_section->m_next = 0;
            m_last = a_section;
        }
    }

    /* 0x00 */ BM_Section* m_first;
    /* 0x04 */ BM_Section* m_last;
};

// Walks a song's sections
struct BM_SectionIter {
    BM_SectionIter(BM_Section* a_section) { m_section = a_section; }
    void Next() {
        if (m_section != 0) {
            m_section = m_section->m_next;
        }
    }
    /* 0x00 */ BM_Section* m_section;  // NULL past the last
};

// What the manager's think part is made from
struct IThink_BM_ManagerData : public ScriptedObjectData {
    /* 0x78 */ float m_highlightLead;
    /* 0x7C */ float m_delay;
    // The track files: easy, hard, medium of each round
    /* 0x80 */ const char* m_trackFiles[BM_NUM_LEVELS];
};

// The think part of the manager object that runs the minigame
class IThink_BM_Manager : public IThink {
public:
    IThink_BM_Manager();
    virtual ~IThink_BM_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    // Has Squilliam and the players forget the phrase's notes
    void ClearNotes();
    void SetState(int a_state, bool a_force);
    void StartPhrase();
    // Update while Squilliam plays, while waiting to point, and while the players repeat
    void UpdateDemonstration(float a_dt);
    void UpdatePointing(float a_dt);
    void UpdateRepeat(float a_dt);
    void UpdateMusicTime();
    // Whether all the players of the phrase are done
    bool AreAllPlayersDone() const;
    // The music's time in the tracks' units
    float GetTrackTime();
    void UpdateSongTime(float a_dt);
    // Adds the numbers 0 to a_count - 1 to the combinations left
    void AddCombinations(unsigned int a_count);
    // Reads a file's notes into a level's tracks
    void LoadTracks(const char* a_fileName, int a_level);
    // Adds a note ("Primary" or "Secondary" and a phrase's name) to the phrase's track
    void AddNote(BM_Section* a_section, const char* a_data, float a_time, unsigned int* a_maxEvents,
                 int a_level);
    // The level of the tracks for these players in this round
    static int PickLevel(const Array<GameObjectHandle>& a_players, int a_round);
    void EndRepeat();
    void CallOnBeginSquilliamPointingSequence();
    // Ends a phrase (true when that ends the round)
    bool EndPhrase();
    // Starts the next phrase if its time has come
    void StartPhraseIfDue();
    void EndRound();
    // How many phrases the round has (and, in a_turns, how many of them each player plays)
    int GetPhraseCount(int* a_turns);
    // Picks the players who play the phrase
    bool PickPhrasePlayers(Array<GameObjectHandle>* a_players);
    void StopMusic();
    // Squilliam's think part
    IThink_BM_Player* GetSquilliam();
    // Gives out the bits that stand for the players
    int TakePlayerBit();
    float GetStepTime();

    // Whether the next bar has come (once the track is half a bar in), and when it starts
    bool IsBarDue(float* a_startTime);
    static void SetMusicCallback(SoundInstance* a_sound, void (*a_callback)(SoundInstance*, void*, int),
                                 void* a_data) {
        a_sound->m_callback = a_callback;
        a_sound->m_callbackData = a_data;
    }
    GameObject* GetOwnerObject() const { return IComponent::m_owner; }
    float GetStepsPerBeat() const { return m_stepsPerBeat; }
    // How long a bar (four beats) of the phrase's track is
    float GetBarLength() { return 4.0f * (m_stepsPerBeat * m_track->GetBeatLength()); }
    void ReleaseMusic() {
        if (m_music != 0) {
            SetMusicCallback(m_music, 0, 0);
            m_music->Stop(0.0f, false);
            m_music = 0;
        }
    }
    void ResetMusicTime() {
        m_musicTime = 0.0f;
        m_musicStartTicks = -1;
        m_playedTicks = 0;
    }

    /* 0x28 */ int m_round;                                // from 0
    /* 0x2C */ int m_phrase;                               // from 0, in the round
    /* 0x30 */ BM_Track* m_track;                          // the phrase's track
    /* 0x34 */ Array<GameObjectHandle> m_phrasePlayers;    // who plays the phrase
    /* 0x44 */ int m_numPointedAt;                         // how many Squilliam is to point at
    /* 0x48 */ Array<unsigned long> m_combinations;        // picks of players not used yet
    /* 0x58 */ bool m_areCombinationsUsedUp;               // not read
    /* 0x5C */ int m_state;                                // BM_MANAGER_
    /* 0x60 */ float m_stateTime;
    /* 0x64 */ float m_doneTime;                           // how long the phrase has been done
    /* 0x68 */ float m_songTime;                           // m_musicTime at the last update
    /* 0x6C */ int unk6C;                                  // never used
    /* 0x70 */ float m_barMarkTime;                        // bars are counted from here (-1: none)
    /* 0x74 */ float m_phraseStartTime;                    // the track time the phrase starts at
    /* 0x78 */ float m_stepsPerBeat;
    /* 0x7C */ int m_nextPlayerBit;
    /* 0x80 */ bool m_isSquilliamDone;                     // with the phrase
    /* 0x81 */ bool m_isAreaHighlighted;                   // the phrase's players' areas
    /* 0x82 */ bool m_isRoundBegun;
    /* 0x83 */ bool m_isPaused;
    /* 0x84 */ bool m_isMusicReady;                        // to be resumed at the next update
    /* 0x88 */ float m_trackRate;                          // track time units a second
    /* 0x8C */ Signal m_musicSignal;                       // sends "Start"
    /* 0x9C */ SoundInstance* m_music;
    /* 0xA0 */ bool m_isPhraseActive;                      // not read
    /* 0xA8 */ unsigned long long m_musicStartTicks;       // when the music last started or resumed
    /* 0xB0 */ unsigned long long m_playedTicks;           // how long it had played before that
    /* 0xB8 */ float m_musicTime;                          // in seconds
    /* 0xBC */ GameObjectHandle m_squilliam;
    /* 0xC0 */ unsigned long long m_ticksPerSecond;
    /* 0xC8 */ float m_highlightLead;                      // highlight when this much is left
    /* 0xCC */ float m_delay;                              // added to the notes' times
    /* 0xD0 */ String m_musicName;                         // not read
    /* 0xD4 */ float m_stepTime;                           // seconds per step
    /* 0xD8 */ BM_SectionList m_sections;
};

IThink_BM_Manager* CreateIThink_BM_Manager(GameObject* a_object, ObjectData* a_data);
void BM_MusicCallback(SoundInstance* a_sound, void* a_data, int a_event);

// Named after their script functions (real); the gmf prefix is made up
int gmfBM_BeginRound(gmThread* a_thread);
int gmfBM_PrepareForRound(gmThread* a_thread);
int gmfBM_Pause(gmThread* a_thread);
int gmfBM_GetBackingTrackElapsedTimeMilli(gmThread* a_thread);
int gmfBM_GetMusicTime(gmThread* a_thread);
int gmfBM_PlayMusic(gmThread* a_thread);
int gmfBM_StopMusic(gmThread* a_thread);
void BindBMManagerLib(gmMachine* a_machine);

#endif
