// Beats Me: The manager's think part: it runs the rounds and phrases, plays the music, loads the track
// files and answers the manager's BM_ script functions.
// The file name is made up (the original's isn't known). The BM_ function names are real
// (scripts), the rest made up.

#include "game/system/SBLevel.h"
#include "game/minigames/sandstadium/beatsme/IThink_BM_Manager.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "game/minigames/sandstadium/beatsme/BMManager.h"
#include "game/minigames/sandstadium/beatsme/IThink_BM_Player.h"
#include "engine/files/XmlDocument.h"
#include "game/minigames/sandstadium/beatsme/BM_ManagerScriptCall.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include <dolphin/os.h>

template <class T>
unsigned int BM_Array<T>::s_minCapacity = 2;

static inline int MinInt(int a_first, int a_second)
{
    return a_first < a_second ? a_first : a_second;
}

// The level's players (Squilliam isn't one of them)
static inline Array<GameObjectHandle>& GetPlayers()
{
    return static_cast<SBLevel*>(g_world)->m_playerObjects;
}

// 0x80209CBC
IThink_BM_Manager::IThink_BM_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0)
{
    m_isMusicReady = false;
    m_music = 0;
    m_musicStartTicks = -1;
    m_playedTicks = 0;
    m_musicTime = 0.0f;
    m_ticksPerSecond = 0;
    m_isPhraseActive = false;
    m_stepsPerBeat = 1.0f;
    m_highlightLead = 0.0f;
    m_delay = 0.0f;
    m_trackRate = 1.0f;
    m_nextPlayerBit = 1;
    m_round = 0;
    m_phrase = 0;
    m_track = 0;
    m_numPointedAt = 0;
    m_areCombinationsUsedUp = false;
    m_state = BM_MANAGER_WAIT;
    m_stateTime = 0.0f;
    m_doneTime = 0.0f;
    m_squilliam.m_value = 0;
    m_isSquilliamDone = false;
    m_isAreaHighlighted = false;
    m_isRoundBegun = false;
    m_isPaused = false;
    m_songTime = 0.0f;
    m_barMarkTime = 0.0f;
    m_phraseStartTime = 0.0f;
    m_stepTime = 0.5f;
}

// 0x80209E28
IThink_BM_Manager::~IThink_BM_Manager()
{
    ClearNotes();
    StopMusic();
    if (m_sections.m_first != 0) {
        // only the first section has tracks
        BM_Section* section = m_sections.m_first;
        for (unsigned int level = 0; level < ARRAY_SIZEU(section->m_tracks); level++) {
            BM_Array<BM_Track*>& tracks = section->m_tracks[level];
            for (unsigned int i = 0; i < tracks.m_size; i++) {
                BM_Track* track = tracks.m_data[i];
                track->~BM_Track();
                MemFree(track);
            }
            tracks.Resize(0);
        }
    }
}

// 0x80209FFC
void IThink_BM_Manager::ClearNotes()
{
    IThink_BM_Player* squilliam = GetSquilliam();
    if (squilliam != 0) {
        squilliam->ForgetNotes();
    }
    SBLevel* world = static_cast<SBLevel*>(g_world);
    for (int i = 0; i < world->m_playerObjects.m_size; i++) {
        BMPlayer* player = BM_GetPlayer(world->m_playerObjects[i]);
        player->GetPlayerPart()->ForgetNotes();
    }
    m_track = 0;
}

// 0x8020A0B8
IThink_BM_Manager* CreateIThink_BM_Manager(GameObject* a_object, ObjectData* a_data)
{
    IThink_BM_ManagerData* data = static_cast<IThink_BM_ManagerData*>(a_data);
    IThink_BM_Manager* manager = (IThink_BM_Manager*)MemAlloc(sizeof(IThink_BM_Manager), 0);
    new (manager) IThink_BM_Manager;
    manager->SetOwner(a_object);
    manager->m_highlightLead = data->m_highlightLead;
    manager->m_delay = data->m_delay;
    manager->LoadTracks(data->m_trackFiles[0], 0);
    manager->LoadTracks(data->m_trackFiles[1], 1);
    manager->LoadTracks(data->m_trackFiles[2], 2);
    manager->LoadTracks(data->m_trackFiles[3], 3);
    manager->LoadTracks(data->m_trackFiles[4], 4);
    manager->LoadTracks(data->m_trackFiles[5], 5);
    manager->LoadTracks(data->m_trackFiles[6], 6);
    manager->LoadTracks(data->m_trackFiles[7], 7);
    manager->LoadTracks(data->m_trackFiles[8], 8);
    BindBMManagerLib(g_scriptMachine);
    return manager;
}

// 0x8020A1D0
void IThink_BM_Manager::Release()
{
    this->~IThink_BM_Manager();
    MemFree(this);
}

// 0x8020A214
bool IThink_BM_Manager::Activate()
{
    SetState(BM_MANAGER_WAIT, true);
    m_ticksPerSecond = OS_TIMER_CLOCK;
    return true;
}

// 0x8020A264
void IThink_BM_Manager::Deactivate()
{
}

// 0x8020A268
void IThink_BM_Manager::SetState(int a_state, bool a_force)
{
    if (m_state != a_state || a_force) {
        m_state = a_state;
        m_stateTime = 0.0f;
        switch (a_state) {
        case BM_MANAGER_DEMONSTRATE:
            m_isSquilliamDone = false;
            m_isAreaHighlighted = false;
            break;
        case BM_MANAGER_WAIT:
            StartPhraseIfDue();
            break;
        case BM_MANAGER_POINT:
            UpdatePointing(0.0f);
            break;
        }
    }
}

// 0x8020A2E4
void IThink_BM_Manager::Update(float a_dt)
{
    if (m_isMusicReady) {
        m_isMusicReady = false;
        m_musicStartTicks = OSGetTime();
        m_playedTicks = 0;
        m_music->Resume();
        m_musicSignal.Send("Start");
    }
    UpdateMusicTime();
    if (!m_isPaused) {
        m_stateTime += a_dt;
        UpdateSongTime(a_dt);
        if (m_track != 0 && GetTrackTime() >= m_phraseStartTime) {
            float time = m_track->m_cursor.m_time;
            m_track->Advance(GetTrackTime() - m_phraseStartTime - time);
        }
        switch (m_state) {
        case BM_MANAGER_WAIT:
            if (m_stateTime > 0.0f) {
                StartPhraseIfDue();
            }
            break;
        case BM_MANAGER_DEMONSTRATE:
            UpdateDemonstration(a_dt);
            break;
        case BM_MANAGER_POINT:
            UpdatePointing(a_dt);
            break;
        case BM_MANAGER_REPEAT:
            UpdateRepeat(a_dt);
            break;
        }
        BM_CallScript(GetOwnerObject(), "OnUpdate", a_dt);
    }
}

// 0x8020A46C
void IThink_BM_Manager::StartPhrase()
{
    m_isPhraseActive = true;
    m_phrasePlayers.Resize(0);
    ClearNotes();
    bool isFirstPhrase = m_phrase == 0;
    if (isFirstPhrase) {
        Array<GameObjectHandle>& players = GetPlayers();
        int turns = 0;
        GetPhraseCount(&turns);
        for (int i = 0; i < players.m_size; i++) {
            BMPlayer* player = BM_GetPlayer(players[i]);
            player->GetPlayerPart()->SetTurns(turns);
        }
        AddCombinations(GetPhraseCount(0));
    }
    BM_Section* section = m_sections.m_first;
    PickPhrasePlayers(&m_phrasePlayers);
    unsigned int level = PickLevel(m_phrasePlayers, m_round);
    BM_Array<BM_Track*>& tracks = section->m_tracks[level];
    m_track = tracks.m_data[RandomBelow(tracks.m_size)];
    m_trackRate = m_track->m_beatLength / m_stepTime;
    SetState(BM_MANAGER_DEMONSTRATE, false);
    m_doneTime = 0.0f;
    m_track->Rewind();
    if (isFirstPhrase) {
        CallScriptFunction(GetOwnerObject(), "OnRoundBegin");
    }
    const String& name = m_track->m_name;
    BM_CallScript(GetOwnerObject(), "OnPhraseBegin", (int)level, name.m_chars);
    IThink_BM_Player* squilliam = GetSquilliam();
    if (squilliam != 0) {
        BM_CallScript(GetOwnerObject(), "OnSquilliamPlayPhrase", true);
        squilliam->SetPlaying(m_track, true);
    }
}

bool IThink_BM_Manager::IsBarDue(float* a_startTime)
{
    if (!(m_track->m_cursor.m_time - m_delay > 0.5f * GetBarLength())) {
        return false;
    }
    float barLength = GetBarLength();
    float mark = m_barMarkTime;
    float intoBar = fmod(mark, barLength);
    if (intoBar < 0.9f * m_delay) {
        mark -= barLength;
    }
    // the bar line after the mark, less the delay the notes' times have
    *a_startTime = barLength + ((mark - m_delay) - intoBar);
    return GetTrackTime() > *a_startTime;
}

// 0x8020A730
void IThink_BM_Manager::UpdateDemonstration(float a_dt)
{
    bool done = false;
    IThink_BM_Player* squilliam = GetSquilliam();
    if (m_track != 0) {
        if (!m_isAreaHighlighted && m_track->GetTimeLeft() < m_highlightLead) {
            m_isAreaHighlighted = true;
            for (unsigned int i = 0; i < m_phrasePlayers.m_size; i++) {
                BM_GetPlayerPart(m_phrasePlayers.m_data[i])->CallOnHighlightPlayerArea(true);
            }
        }
        if ((m_track->IsOver() && squilliam->IsPhraseDone()) || squilliam->HasPlayedAllNotes()) {
            if (!m_isSquilliamDone) {
                m_isSquilliamDone = true;
                BM_CallScript(GetOwnerObject(), "OnSquilliamPlayPhrase", false);
            }
            m_doneTime += a_dt;
            if (m_doneTime > 0.1f) {
                done = true;
            }
        }
    }
    if (done) {
        squilliam->SetPlaying(m_track, false);
        CallOnBeginSquilliamPointingSequence();
    }
}

// 0x8020A8C4
void IThink_BM_Manager::UpdatePointing(float a_dt)
{
    if (m_state != BM_MANAGER_POINT) {
        return;
    }
    IThink_BM_Player* squilliam = GetSquilliam();
    if (squilliam == 0) {
        return;
    }
    float startTime = 0.0f;
    if (m_barMarkTime < 0.0f && m_track->m_cursor.m_time - m_delay > 0.5f * GetBarLength()) {
        m_barMarkTime = GetTrackTime();
    }
    if (!IsBarDue(&startTime)) {
        return;
    }
    if (m_numPointedAt == 0) {
        m_numPointedAt = m_phrasePlayers.m_size;
        squilliam->PointAt(&m_phrasePlayers);
    }
    CallScriptFunction(GetOwnerObject(), "OnPhraseRepeatBegin");
    if (m_track != 0) {
        m_track->Rewind();
        m_phraseStartTime = startTime;
    }
    for (unsigned int i = 0; i < m_phrasePlayers.m_size; i++) {
        BMPlayer* player = BM_GetPlayer(m_phrasePlayers.m_data[i]);
        if (player != 0) {
            player->GetPlayerPart()->SetPlaying(m_track, true);
        }
    }
    SetState(BM_MANAGER_REPEAT, false);
}

// 0x8020AC80
void IThink_BM_Manager::UpdateRepeat(float a_dt)
{
    if (m_track != 0) {
        if (m_track->IsOver() && AreAllPlayersDone()) {
            m_doneTime += a_dt;
            if (m_doneTime > 0.0f &&
                m_track->m_cursor.m_time - m_delay > 0.5f * GetBarLength()) {
                EndRepeat();
                if (EndPhrase()) {
                    CallScriptFunction(GetOwnerObject(), "OnRoundEnd");
                }
                SetState(BM_MANAGER_WAIT, false);
            }
        } else {
            m_doneTime = 0.0f;
        }
    }
}

// 0x8020AD7C
void IThink_BM_Manager::UpdateMusicTime()
{
    if (m_music != 0 && !m_music->IsPaused()) {
        unsigned long long now = OSGetTime();
        unsigned long long played = now - m_musicStartTicks;
        m_musicTime = 0.001f * (float)((played + m_playedTicks) * 1000 / m_ticksPerSecond);
    }
}

static inline bool AreAllDone(const Array<GameObjectHandle>& a_players)
{
    for (unsigned int i = 0; i < a_players.m_size; i++) {
        BMPlayer* player = BM_GetPlayer(a_players.m_data[i]);
        if (player != 0 && !player->GetPlayerPart()->IsPhraseDone()) {
            return false;
        }
    }
    return true;
}

// 0x8020AE2C
bool IThink_BM_Manager::AreAllPlayersDone() const
{
    return AreAllDone(m_phrasePlayers);
}

// 0x8020AEF8
float IThink_BM_Manager::GetTrackTime()
{
    return m_songTime * m_trackRate;
}

// 0x8020AF08
void IThink_BM_Manager::UpdateSongTime(float a_dt)
{
    m_songTime = m_musicTime;
}

// 0x8020AF14
void IThink_BM_Manager::AddCombinations(unsigned int a_count)
{
    for (unsigned int i = 0; i < a_count; i++) {
        m_combinations.Add(i);
    }
}

// 0x8020AF9C
void IThink_BM_Manager::LoadTracks(const char* a_fileName, int a_level)
{
    XmlDocument doc;
    ArchiveFile file;
    if (file.Open(a_fileName, ARCHIVE_OPEN_READ) && doc.Load(&file)) {
        XmlElement* const root = doc.m_root;
        const char* version = root->m_attributes.Get("version");
        if (version != 0 && atoi(version) != 4) {
            return;
        }
        m_musicName = root->m_attributes.Get("music");
        XmlElement* sections = root->FindChild("Sections");
        XmlElement* element;
        for (element = sections->FirstChild(); element != 0; element = element->NextSibling()) {
            BM_Section* section =
                new (MemAlloc(sizeof(BM_Section), 0)) BM_Section;
            m_sections.PushBack(section);
            section->m_startTime = atof(element->m_attributes.Get("startTime"));
            section->m_endTime = atof(element->m_attributes.Get("endTime"));
            section->m_beatLength = atof(element->m_attributes.Get("beatLength"));
        }
        XmlElement* events = root->FindChild("Events");
        if (events != 0 && events->m_attributes.Get("count") != 0) {
            atoi(events->m_attributes.Get("count"));  // not used
            // The list keeps the earlier files' sections, so every file's notes go into the first
            // file's. In the game's files they're all in the first section, the only one played.
            BM_SectionIter iter(m_sections.m_first);
            unsigned int maxEvents = 0;
            for (element = events->FirstChild(); element != 0; element = element->NextSibling()) {
                const char* data = element->m_attributes.Get("data");
                float time = atof(element->m_attributes.Get("time"));
                if (time >= iter.m_section->m_endTime) {
                    iter.Next();
                    if (iter.m_section == 0) {
                        break;
                    }
                }
                AddNote(iter.m_section, data, time, &maxEvents, a_level);
            }
        }
    }
    BM_Section* first = m_sections.m_first;
    if (first == 0) {
        return;
    }
    BM_Array<BM_Track*>& tracks = first->m_tracks[a_level];
    for (unsigned int i = 0; i < tracks.m_size; i++) {
        tracks.m_data[i]->FindMinGap();
        tracks.m_data[i]->GetLastEvent();  // not used
    }
}

// 0x8020B320
void IThink_BM_Manager::AddNote(BM_Section* a_section, const char* a_data, float a_time,
                                unsigned int* a_maxEvents, int a_level)
{
    int type;
    const char* name;
    if (strstr(a_data, "Primary") == a_data) {
        type = BM_NOTE_PRIMARY;
        name = a_data + strlen("Primary");
    } else if (strstr(a_data, "Secondary") == a_data) {
        type = BM_NOTE_SECONDARY;
        name = a_data + strlen("Secondary");
    } else {
        return;
    }
    BM_TrackTable& table = a_section->m_trackIndices[a_level];
    BM_Array<BM_Track*>& tracks = a_section->m_tracks[a_level];
    if (name != 0) {
        BM_Track* track;
        int* index = table.Find(name);
        if (index != 0) {
            track = tracks.m_data[*index];
        } else {
            track = (BM_Track*)MemAlloc(sizeof(BM_Track), 0);
            new (track) BM_Track;
            int newIndex = tracks.m_size;
            tracks.Add(track);
            track->ReserveEvents(*a_maxEvents);
            track->SetLength(a_section->m_endTime);
            track->m_beatLength = a_section->m_beatLength;
            track->m_name = name;
            table.Add(name, newIndex);
        }
        track->AddEvent(type, m_delay + a_time);
        unsigned int count = track->m_events.m_size;
        *a_maxEvents = *a_maxEvents > count ? *a_maxEvents : count;
    }
}

// The levels a skilled and a middling player ask for
static int s_hardLevel = BM_TRACKS_HARD;
static int s_mediumLevel = BM_TRACKS_MEDIUM;

// 0x8020B528
int IThink_BM_Manager::PickLevel(const Array<GameObjectHandle>& a_players, int a_round)
{
    int level = BM_TRACKS_MEDIUM;
#if FIX_BUGS
    bool hasMedium = false;
#endif
    for (unsigned int i = 0; i < a_players.m_size; i++) {
        float skill = BM_GetPlayerPart(a_players.m_data[i])->m_difficulty;
        if (skill < 0.25f) {
            level = BM_TRACKS_EASY;
        } else if (skill > 0.75f) {
            //! @bug: BM_TRACKS_HARD is less than BM_TRACKS_MEDIUM, so a medium and a hard player
            //! playing a phrase together get the hard tracks (an easy player gets everyone the
            //! easy ones). Happens in rounds 2 and 3 with players of these two skills.
            level = MinInt(level, s_hardLevel);
        } else {
            level = MinInt(level, s_mediumLevel);
#if FIX_BUGS
            hasMedium = true;
#endif
        }
    }
#if FIX_BUGS
    // BM_TRACKS_HARD comes before BM_TRACKS_MEDIUM, but a medium player mustn't get the hard tracks
    if (hasMedium && level == BM_TRACKS_HARD) {
        level = BM_TRACKS_MEDIUM;
    }
#endif
    switch (a_round) {
    case 0:
        return level;
    case 1:
        return level + 3;
    case 2:
        return level + 6;
    default:
        return 0;
    }
}

// 0x8020B664
void IThink_BM_Manager::EndRepeat()
{
    CallScriptFunction(GetOwnerObject(), "OnPhraseRepeatComplete");
    for (unsigned int i = 0; i < m_phrasePlayers.m_size; i++) {
        BMPlayer* player = BM_GetPlayer(m_phrasePlayers.m_data[i]);
        if (player != 0) {
            player->GetPlayerPart()->SetPlaying(m_track, false);
        }
    }
}

// 0x8020B740
void IThink_BM_Manager::CallOnBeginSquilliamPointingSequence()
{
    m_numPointedAt = 0;
    SetState(BM_MANAGER_POINT, false);
    CallScriptFunction(GetOwnerObject(), "OnBeginSquilliamPointingSequence");
}

// 0x8020B790
bool IThink_BM_Manager::EndPhrase()
{
    m_barMarkTime = GetTrackTime();
    m_phrase++;
    if (m_phrase >= GetPhraseCount(0)) {
        m_phrase = 0;
        EndRound();
        return true;
    }
    return false;
}

// 0x8020B804
void IThink_BM_Manager::StartPhraseIfDue()
{
    if (m_isRoundBegun && m_stateTime > 0.0f && m_round < BM_NUM_ROUNDS) {
        bool due = false;
        float startTime = -3.40282347e+38f;  // the lowest float: no bar to start at
        if (m_songTime <= 0.0f || m_barMarkTime <= 0.0f) {
            due = true;
        } else if (m_barMarkTime > 0.0f) {
            due = IsBarDue(&startTime);
        }
        if (due) {
            m_barMarkTime = -1.0f;
            StartPhrase();
            if (startTime > -3.40282347e+38f) {
                m_phraseStartTime = startTime;
            } else {
                m_phraseStartTime = GetTrackTime();
            }
        }
    }
}

// 0x8020B980
void IThink_BM_Manager::EndRound()
{
    m_isPhraseActive = false;
    m_isRoundBegun = false;
    m_round++;
    m_combinations.Resize(0);
    m_areCombinationsUsedUp = false;
}

// 0x8020B9E8
int IThink_BM_Manager::GetPhraseCount(int* a_turns)
{
    // one, two, then two to four players a phrase
    if (m_round == 0) {
        if (a_turns != 0) {
            *a_turns = 2;
        }
        return 8;
    }
    if (m_round == 1) {
        if (a_turns != 0) {
            *a_turns = 9;
        }
        return 18;
    }
    if (m_round == 2) {
        if (a_turns != 0) {
            *a_turns = 16;
        }
        return 24;
    }
    if (a_turns != 0) {
        *a_turns = 1;
    }
    return 1;
}

// Who plays together in the second and third rounds (bits of the players)
static int s_playerPairs[6] = {3, 5, 9, 6, 10, 12};
static int s_playerTriples[4] = {7, 11, 13, 14};

static inline bool IsFirstHalf(IThink_BM_Manager* a_manager)
{
    int left = a_manager->GetPhraseCount(0) - a_manager->m_phrase;
    return left > a_manager->GetPhraseCount(0) / 2;
}

// 0x8020BA64
bool IThink_BM_Manager::PickPhrasePlayers(Array<GameObjectHandle>* a_players)
{
    unsigned int first;
    unsigned int i;
    unsigned int bits;
    unsigned int picked;
    // a bit per player (by index) in these and in the combinations
    unsigned int excluded = 0;
    unsigned int required = 0;
    Array<GameObjectHandle>& players = GetPlayers();
    if (m_round == 0) {
        for (int i = 0; i < players.m_size; i++) {
            BMPlayer* player = BM_GetPlayer(players[i]);
            // no second turn before half of the round
            if (IsFirstHalf(this) && player->GetPlayerPart()->m_turnsLeft <= 1) {
                excluded |= 1 << i;
            }
        }
    } else {
        for (int i = 0; i < players.m_size; i++) {
            BMPlayer* player = BM_GetPlayer(players[i]);
            if (player->GetPlayerPart()->m_streak > 0) {
                // not twice running while there's room enough for the player's turns
                int maxStreak = 0x7FFFFFFF;
                int room = player->GetPlayerPart()->m_turnsLeft * 3 + 1;
                if (room <= GetPhraseCount(0) - m_phrase) {
                    maxStreak = 1;
                }
                if (player->GetPlayerPart()->m_streak >= maxStreak) {
                    excluded |= 1 << i;
                }
            } else if (-player->GetPlayerPart()->m_streak >= 2) {
                required |= 1 << i;
            }
        }
    }
    // From a random place, the first combination left that will do (else the last one tried)
    unsigned int numLeft = m_combinations.Size();
    // with no combination left this would divide by zero
#if AVOID_UB
    if (numLeft == 0) {
        return false;
    }
#endif
    first = (unsigned int)rand() % numLeft;
    i = first;
    do {
        picked = i;
        unsigned int combination = m_combinations.m_data[picked];
        bits = 0;
        switch (m_round) {
        case 0:
            bits = 1 << (combination & 3);
            break;
        case 1:
            combination %= ARRAY_SIZEU(s_playerPairs);
            bits = s_playerPairs[combination];
            break;
        case 2:
            // each pair twice, each three twice, all four four times
            if (combination < 12) {
                bits = s_playerPairs[combination % ARRAY_SIZEU(s_playerPairs)];
            } else if (combination < 20) {
                bits = s_playerTriples[(combination - 12) & 3];
            } else {
                bits = 0xF;
            }
            break;
        }
        if (!(bits & excluded) && (required & bits) == required) {
            break;
        }
        i++;
        if (i >= m_combinations.m_size) {
            i = 0;
        }
    } while (i != first);
    m_combinations.RemoveAt(picked);
    if (m_combinations.m_size == 0) {
        m_areCombinationsUsedUp = true;
    }
    if (bits == 0) {
        return false;
    }
    for (int i = 0; i < players.m_size; i++) {
        BMPlayer* player = BM_GetPlayer(players[i]);
        if ((1 << i) & bits) {
            a_players->Add(player->m_handle);
            player->GetPlayerPart()->CountPhrase(true);
        } else {
            player->GetPlayerPart()->CountPhrase(false);
        }
    }
    return true;
}

// 0x8020BF48
void IThink_BM_Manager::StopMusic()
{
    ReleaseMusic();
    m_barMarkTime = 0.0f;
}

// 0x8020BFA8
IThink_BM_Player* IThink_BM_Manager::GetSquilliam()
{
    BMPlayer* player = BM_GetPlayer(m_squilliam);
    return player != 0 ? player->GetPlayerPart() : 0;
}

// 0x8020C020
void BM_MusicCallback(SoundInstance* a_sound, void* a_data, int a_event)
{
    IThink_BM_Manager* manager = static_cast<IThink_BM_Manager*>(a_data);
    switch (a_event) {
    case SOUND_STARTED:
        manager->m_isMusicReady = true;
        break;
    case SOUND_PAUSED: {
        unsigned long long now = OSGetTime();
        manager->m_playedTicks += now - manager->m_musicStartTicks;
        manager->m_musicStartTicks = -1;
        break;
    }
    case SOUND_RESUMED:
        manager->m_musicStartTicks = OSGetTime();
        break;
    case SOUND_STOPPED:
        manager->m_music = 0;
        break;
    }
}

// 0x8020C0CC
int IThink_BM_Manager::TakePlayerBit()
{
    int bit = m_nextPlayerBit;
    m_nextPlayerBit = bit << 1;
    return bit;
}

// 0x8020C0E0
float IThink_BM_Manager::GetStepTime()
{
    return m_stepTime;
}

// The manager's think part of the object the script function was called on (NULL if it isn't one)
static inline IThink_BM_Manager* GetThisManager(gmThread* a_thread)
{
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_BM_MANAGER) {
        return 0;
    }
    return static_cast<IThink_BM_Manager*>(object->m_think);
}

// 0x8020C0E8
int gmfBM_BeginRound(gmThread* a_thread)
{
    IThink_BM_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->m_isRoundBegun = true;
    manager->StartPhraseIfDue();
    return GM_OK;
}

// 0x8020C2CC
int gmfBM_PrepareForRound(gmThread* a_thread)
{
    IThink_BM_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_STRING_PARAM(music, 0);
        manager->m_musicName = music;
        manager->StopMusic();
    }
    manager->m_isPhraseActive = false;
    manager->m_songTime = 0.0f;
    manager->m_barMarkTime = 0.0f;
    if (a_thread->GetNumParams() > 1) {
        GM_CHECK_FLOAT_PARAM(bpm, 1);
        int stepsPerBeat = 4;
        if (a_thread->GetNumParams() > 2) {
            GM_CHECK_INT_PARAM(steps, 2);
            stepsPerBeat = steps;
        }
        manager->m_stepTime = 60.0f / (bpm * (float)stepsPerBeat);
        manager->m_stepsPerBeat = (float)stepsPerBeat;
    } else {
        manager->m_stepTime = 0.5f;
        manager->m_stepsPerBeat = 1.0f;
    }
    return GM_OK;
}

// 0x8020C4DC
// BM_Pause(); no script calls it
int gmfBM_Pause(gmThread* a_thread)
{
    IThink_BM_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(paused, 0);
    manager->m_isPaused = paused > 0;
    return GM_OK;
}

// 0x8020C5C0
// BM_GetBackingTrackElapsedTimeMilli(); no script calls it
int gmfBM_GetBackingTrackElapsedTimeMilli(gmThread* a_thread)
{
    IThink_BM_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    // (no script calls this; m_delay is in track units, not seconds)
    float seconds = manager->GetTrackTime() / manager->m_trackRate;
    seconds -= manager->m_delay;
    a_thread->PushInt((int)(1000.0f * seconds));
    return GM_OK;
}

// 0x8020C6B4
int gmfBM_GetMusicTime(gmThread* a_thread)
{
    IThink_BM_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt((int)(1000.0f * manager->m_musicTime));
    return GM_OK;
}

// 0x8020C794
int gmfBM_PlayMusic(gmThread* a_thread)
{
    IThink_BM_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    manager->ReleaseMusic();
    manager->m_music = g_world->m_sounds->PlaySound(name, false, 0.0f);
    manager->ResetMusicTime();
    if (manager->m_music != 0) {
        // Update starts it again once it has started
        manager->m_music->Pause();
        IThink_BM_Manager::SetMusicCallback(manager->m_music, BM_MusicCallback, manager);
        a_thread->PushUser(manager->m_musicSignal.GetUserObject());
    } else {
        a_thread->PushNull();
    }
    return GM_OK;
}

// 0x8020C994
int gmfBM_StopMusic(gmThread* a_thread)
{
    IThink_BM_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    manager->ReleaseMusic();
    manager->ResetMusicTime();
    return GM_OK;
}

gmFunctionEntry s_BM_ManagerLib[] = {
    {"BM_PrepareForRound", gmfBM_PrepareForRound},
    {"BM_BeginRound", gmfBM_BeginRound},
    {"BM_Pause", gmfBM_Pause},
    {"BM_GetBackingTrackElapsedTimeMilli", gmfBM_GetBackingTrackElapsedTimeMilli},
    {"BM_PlayMusic", gmfBM_PlayMusic},
    {"BM_StopMusic", gmfBM_StopMusic},
    {"BM_GetMusicTime", gmfBM_GetMusicTime},
};

// 0x8020CA90
void BindBMManagerLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_BM_ManagerLib, ARRAY_SIZE(s_BM_ManagerLib));
}
