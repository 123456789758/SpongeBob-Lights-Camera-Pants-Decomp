// Beats Me: A player's think part, Squilliam's too: it takes the pad's or the computer player's presses
// against the phrase's notes, plays the instrument animations and turns to point at other players.
// The file name is made up (the original's isn't known). The BM_ function names are real
// (scripts), the rest made up.

#include "game/minigames/sandstadium/beatsme/IThink_BM_Player.h"
#include "game/minigames/sandstadium/beatsme/BM_PlayerScriptCall.h"
#include "game/system/CallScriptFunction.h"
#include "game/minigames/boatingschool/floorit/FIManager.h"
#include "game/minigames/sandstadium/beatsme/BMPlayer.h"
#include "game/util/MotionUtil.h"
#include "game/system/Inventory.h"
#include "game/system/SBZone.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/sound/SoundManager.h"
#include "engine/objects/parts/Module.h"
#include "engine/animation/AnimClip.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include "gmCallScript.h"
#include "engine/macros.h"
#include "engine/scripts/ScriptThis.h"

// The event that says when an animation touches the instrument
static const char s_contactEvent[] = "OnInstrumentContact";

// 0x8020DAE8
IThink_BM_Player::IThink_BM_Player() : m_hasHitAnim(false) {
    m_startPos = -1;
    m_numContacts = 0;
    m_sound = 0;
    unk7B4 = 0.0f;
    m_computer = 0;
    m_stateTime = 0.0f;
    m_timeSincePointing = 0.0f;
    unk7B8 = false;
    m_isHitAnimStarted = false;
    m_isPointAnimStarted = false;
    m_hit = 0;
    m_isPlaying = false;
    m_isAreaHighlighted = false;
    m_playSpeed = 1.0f;
    m_playerBit = 0;
    m_turnsLeft = 0;
    m_streak = 0;
    // Activate reads m_state before anything sets it
#if AVOID_UB
    m_state = BM_PLAYER_PLAY;
    m_scriptedState = false;
    m_hitAnim = 0;
#endif
}

// 0x8020DC28
IThink_BM_Player::~IThink_BM_Player() {
    if (m_computer != 0) {
        m_computer->~BM_ComputerPlayer();
        MemFree(m_computer);
        m_computer = 0;
    }
    if (m_sound != 0) {
        m_sound->SetCallback(0, 0);
        m_sound->Stop(0.0f, false);
        m_sound = 0;
    }
}

// 0x8020DDA8
IThink_BM_Player* CreateIThink_BM_Player(GameObject* a_object, IThink_BM_PlayerData* a_data) {
    IThink_BM_Player* player = (IThink_BM_Player*)MemAlloc(sizeof(IThink_BM_Player), 0);
    new (player) IThink_BM_Player;
    player->SetOwner(a_object);
    player->SetUp(a_data, !a_data->m_isSquilliam);
    player->m_pressWindow = a_data->m_pressWindow;
    player->m_pressWindowScale = a_data->m_pressWindowScale;
    player->m_managerName = a_data->m_managerName;
    player->m_isSquilliam = a_data->m_isSquilliam;
    player->m_botMaxError = a_data->m_botMaxError;
    player->m_botMaxErrorBeats = a_data->m_botMaxErrorBeats;
    if (a_object->m_move != 0 && a_object->m_move->GetType() == 3) {
        a_object->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    BindBMPlayerLib(g_scriptMachine);
    return player;
}

// 0x8020DEA4
void IThink_BM_Player::Release() {
    this->~IThink_BM_Player();
    MemFree(this);
}

// 0x8020DEE8
// Also tells the manager who Squilliam is, and makes the computer player if no pad plays it
bool IThink_BM_Player::Activate() {
    bool result = IThinkPlayer::Activate();
    SetState(m_state, true);  // m_state hasn't been set yet
    if (m_isSquilliam || !IsPadControlled()) {
        m_computer = static_cast<BM_ComputerPlayer*>(MemAlloc(sizeof(BM_ComputerPlayer), 0));
        new (m_computer) BM_ComputerPlayer;
        GameObjectHandle object = GetPlayerObject()->m_handle;
        m_computer->SetPlayerObject(object);
        m_computer->Start();
    }
    if (GetManagerObject() != 0) {
        if (m_isSquilliam) {
            GameObjectHandle squilliam = GetPlayerObject()->m_handle;
            GetManagerObject()->GetManagerPart()->m_squilliam = squilliam;
            m_difficulty = 1.0f;
        }
        m_playerBit = GetManagerObject()->GetManagerPart()->TakePlayerBit();
    }
    return result;
}

// 0x8020DFF4
void IThink_BM_Player::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x8020E014
BM_Track* IThink_BM_Player::GetTrack() {
    return GetManagerObject()->GetManagerPart()->m_track;
}

// 0x8020E03C
void IThink_BM_Player::SetPlaying(BM_Track* a_track, bool a_isPlaying) {
    if (m_isPlaying != a_isPlaying) {
        m_numContacts = 0;
        m_isPlaying = a_isPlaying;
        if (!m_isSquilliam) {
            BM_CallPlayerScript(GetPlayerObject(), "OnPhraseRepeat",
                                a_isPlaying ? (int)a_track->m_events.m_size : 0);
        }
        if (!a_isPlaying) {
            if (m_computer != 0) {
                m_computer->PressHeldEvent();
            }
            if (!m_isSquilliam) {
                CallOnHighlightPlayerArea(false);
            }
            Press(BM_HIT_NONE);
            ForgetNotes();
        }
        a_track->SetPlayerBit(m_playerBit, a_isPlaying);
        a_track->SetListener(*this, a_isPlaying);
        if (m_computer != 0) {
            m_computer->SetPlaying(a_isPlaying);
            a_track->SetListener(*m_computer, a_isPlaying);
        }
        if (a_isPlaying) {
            float time = a_track->m_minGap;
            m_playSpeed = 1.0f;
            FitAnimSpeed(&m_anims[BM_ANIM_PRIMARY], time);
            FitAnimSpeed(&m_anims[BM_ANIM_PRIMARY2], time);
            FitAnimSpeed(&m_anims[BM_ANIM_SECONDARY], time);
            FitAnimSpeed(&m_anims[BM_ANIM_SECONDARY2], time);
        }
    }
}

// 0x8020E1B8
void IThink_BM_Player::FitAnimSpeed(AnimControllerEntry* a_anim, float a_time) {
    float contact;
    if (FindContactTime(a_anim, &contact)) {
        contact += 0.1f;
        //! @bug: the speed wanted is multiplied by m_playSpeed, so once one animation has raised
        //! it, the later ones raise it more. Nothing in the game needs a speed above 1.
#if FIX_BUGS
        float speed = contact / a_time;
#else
        float speed = contact * m_playSpeed / a_time;
#endif
        if (m_playSpeed > speed) {
            speed = m_playSpeed;
        }
        if (speed > m_playSpeed) {
            m_playSpeed = speed;
        }
    }
}

// 0x8020E238
void IThink_BM_Player::Press(int a_hit) {
    BM_Track* track = GetTrack();
    if (track == 0) {
        return;
    }
    m_hasHitAnim = false;
    if (a_hit != BM_HIT_NONE) {
        if (m_computer != 0) {
            m_computer->OnPressed();
        }
        bool isGood = HitNote(track, a_hit);
        BM_CallPlayerScript(GetPlayerObject(), "OnInstrumentHit", isGood, a_hit == BM_HIT_PRIMARY);
        int anim;
        if (GetAnimForHit(a_hit, &anim)) {
            // one of the instrument's two animations
            if (anim == BM_ANIM_PRIMARY) {
                if (!(rand() % 2)) {
                    anim = BM_ANIM_PRIMARY2;
                }
            } else if (anim == BM_ANIM_SECONDARY) {
                if (!(rand() % 2)) {
                    anim = BM_ANIM_SECONDARY2;
                }
            }
            m_animController.FadeOut(0.0f, &m_anims[anim]);
            m_hitAnim = anim;
            m_hasHitAnim = true;
        }
    }
    m_isHitAnimStarted = false;
    m_hit = a_hit;
}

// 0x8020E38C
bool IThink_BM_Player::GetHitForNote(int a_noteType, int* a_hit) {
    switch (a_noteType) {
    case BM_NOTE_PRIMARY:
        *a_hit = BM_HIT_PRIMARY;
        return true;
    case BM_NOTE_SECONDARY:
        *a_hit = BM_HIT_SECONDARY;
        return true;
    default:
        return false;
    }
}

static inline bool GetNoteForHit(int a_hit, int* a_noteType) {
    switch (a_hit) {
    case BM_HIT_PRIMARY:
        *a_noteType = BM_NOTE_PRIMARY;
        return true;
    case BM_HIT_SECONDARY:
        *a_noteType = BM_NOTE_SECONDARY;
        return true;
    default:
        return false;
    }
}

// False if it's there already
static inline bool AddOnce(Array<BM_TrackEvent*>& a_notes, BM_TrackEvent* a_note) {
    if (a_notes.Find(a_note) == -1) {
        a_notes.Add(a_note);
        return true;
    }
    return false;
}

// 0x8020E3CC
bool IThink_BM_Player::HitNote(BM_Track* a_track, int a_hit) {
    int noteType;
    if (GetNoteForHit(a_hit, &noteType)) {
        float window = GetPressWindow();
        Array<BM_TrackEvent*> notes;
        float contactTime = GetContactTime(a_hit);
        a_track->FindEvents(noteType, &notes, contactTime / m_playSpeed, window);
        bool found = false;
        qsort(notes.m_data, notes.m_size, sizeof(BM_TrackEvent*), BM_CompareEventPointers);
        for (unsigned int i = 0; i < notes.m_size; i++) {
            BM_TrackEvent* note = notes.m_data[i];
            if (!note->IsDone(m_playerBit) && AddOnce(m_hitNotes, note)) {
                found = true;
                break;
            }
        }
        return found;
    }
    return true;
}

// 0x8020E5A8
void IThink_BM_Player::OnTrackEvent(BM_TrackEvent* a_event) {
    m_pendingNotes.PushBack(a_event);
}

// 0x8020E628
void IThink_BM_Player::fn_vt0C(BM_TrackEvent* a_event) {
}

// 0x8020E62C
float IThink_BM_Player::GetPressWindow() {
    float narrowest = m_pressWindow;
    float skill = GetSkill();
    float widest = narrowest * m_pressWindowScale;
    return skill * (narrowest - widest) + widest;
}

// 0x8020E67C
void IThink_BM_Player::DropOldNotes() {
    BM_Track* track = GetTrack();
    if (track == 0) {
        return;
    }
    float oldest = track->m_cursor.m_time - GetPressWindow();
    while (m_pendingNotes.m_head != 0) {
        BM_TrackEvent* note = m_pendingNotes.m_head->value;
        if (note != 0 && note->m_time >= oldest) {
            break;
        }
        m_pendingNotes.PopFront();
        ResolveNote(note);
    }
}

// 0x8020E770
bool IThink_BM_Player::IsPhraseDone() {
    BM_Track* track = GetTrack();
    if (track != 0) {
        return track->IsOver() ? m_pendingNotes.m_head == 0 : false;
    }
    return true;
}

// 0x8020E7D4
bool IThink_BM_Player::HasPlayedAllNotes() {
    return m_numContacts >= GetTrack()->m_events.m_size;
}

// 0x8020E824
void IThink_BM_Player::CountPhrase(bool a_isPlayed) {
    if (a_isPlayed) {
        m_turnsLeft--;
        if (m_streak < 0) {
            m_streak = 0;
        }
        m_streak++;
    } else {
        if (m_streak > 0) {
            m_streak = 0;
        }
        m_streak--;
    }
}

// 0x8020E880
void IThink_BM_Player::ForgetNotes() {
    if (m_computer != 0) {
        m_computer->ForgetEvents();
    }
    m_hitNotes.Resize(0);
    m_pendingNotes.Clear();
}

// 0x8020E90C
void IThink_BM_Player::ResolveNote(BM_TrackEvent* a_note) {
    bool isHit = TakeOut(m_hitNotes, a_note);
    if (!isHit) {
        CallOnInstrumentMissed(a_note->m_type);
    }
    a_note->MarkDone(m_playerBit, isHit);
}

// 0x8020EA04
void IThink_BM_Player::CallOnInstrumentMissed(int a_noteType) {
    if (!m_isSquilliam) {
        CallScriptFunction(GetPlayerObject(), "OnInstrumentMissed");
    }
}

// 0x8020EA40
bool IThink_BM_Player::GetAnimForHit(int a_hit, int* a_anim) {
    switch (a_hit) {
    case BM_HIT_PRIMARY:
        *a_anim = BM_ANIM_PRIMARY;
        return true;
    case BM_HIT_SECONDARY:
        *a_anim = BM_ANIM_SECONDARY;
        return true;
    default:
        return false;
    }
}

static inline float GetKeptContactTime(const IThink_BM_Player* a_player, int a_hit) {
    return a_player->m_contactTimes[a_hit].m_value;
}

// 0x8020EA80
float IThink_BM_Player::GetContactTime(int a_hit) {
    if (m_contactTimes[a_hit].m_isSet) {
        return GetKeptContactTime(this, a_hit);
    }
    int index;
    AnimControllerEntry* anim = GetAnimForHit(a_hit, &index) ? &m_anims[index] : 0;
    float time = 0.0f;
    if (FindContactTime(anim, &time)) {
        m_contactTimes[a_hit].Set(time);
        return time;
    }
    m_contactTimes[a_hit].Set(0.0f);
    return 0.0f;
}

// 0x8020EB78
bool IThink_BM_Player::FindContactTime(AnimControllerEntry* a_anim, float* a_time) {
    if (m_isSquilliam) {
        AnimClip* clip = a_anim->m_anim;
        if (clip == 0) {
            return false;
        }
        for (unsigned int i = 0; i < clip->m_events.m_size; i++) {
            AnimEvent& event = clip->m_events[i];
            if (event.m_name.FindFirst(s_contactEvent) == 0) {
                *a_time = event.m_time;
                return true;
            }
        }
        return false;
    }
    *a_time = 0.0f;
    return true;
}

// 0x8020EC28
void IThink_BM_Player::NameAnimations() {
    m_anims[BM_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[BM_ANIM_IDLE].m_blendInTime = 0.15f;
    m_anims[BM_ANIM_IDLE].m_fadeOutTime = 0.05f;
    m_anims[BM_ANIM_IDLE].m_name = "Idle";
    m_anims[BM_ANIM_PRIMARY].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[BM_ANIM_PRIMARY].m_blendInTime = 0.0f;
    m_anims[BM_ANIM_PRIMARY].m_fadeOutTime = 0.06f;
    m_anims[BM_ANIM_PRIMARY].m_blendOutTime = 0.06f;
    m_anims[BM_ANIM_PRIMARY].m_name = "PrimaryInstrument";
    m_anims[BM_ANIM_PRIMARY2].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[BM_ANIM_PRIMARY2].m_blendInTime = 0.0f;
    m_anims[BM_ANIM_PRIMARY2].m_fadeOutTime = 0.06f;
    m_anims[BM_ANIM_PRIMARY2].m_blendOutTime = 0.06f;
    m_anims[BM_ANIM_PRIMARY2].m_name = "PrimaryInstrument2";
    m_anims[BM_ANIM_SECONDARY].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[BM_ANIM_SECONDARY].m_blendInTime = 0.0f;
    m_anims[BM_ANIM_SECONDARY].m_fadeOutTime = 0.06f;
    m_anims[BM_ANIM_SECONDARY].m_blendOutTime = 0.06f;
    m_anims[BM_ANIM_SECONDARY].m_name = "SecondaryInstrument";
    m_anims[BM_ANIM_SECONDARY2].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[BM_ANIM_SECONDARY2].m_blendInTime = 0.0f;
    m_anims[BM_ANIM_SECONDARY2].m_fadeOutTime = 0.06f;
    m_anims[BM_ANIM_SECONDARY2].m_blendOutTime = 0.06f;
    m_anims[BM_ANIM_SECONDARY2].m_name = "SecondaryInstrument2";
    for (BM_PlayerAnim i = BM_ANIM_TURN_FIRST; i <= BM_ANIM_TURN_LAST; i = (BM_PlayerAnim)(i + 1)) {
        m_anims[i].m_flags = ANIM_BLEND_OUT_AFTER;
        m_anims[i].m_blendInTime = 0.01f;
        m_anims[i].m_blendOutTime = 0.1f;
        m_anims[i].m_name = "";
    }
    m_anims[1].m_name = "TurnPointP1";
    m_anims[2].m_name = "TurnPointP2";
    m_anims[4].m_name = "TurnPointP3";
    m_anims[8].m_name = "TurnPointP4";
    m_anims[3].m_name = "TurnPointP12";
    m_anims[5].m_name = "TurnPointP13";
    m_anims[9].m_name = "TurnPointP14";
    m_anims[6].m_name = "TurnPointP23";
    m_anims[10].m_name = "TurnPointP24";
    m_anims[12].m_name = "TurnPointP34";
    m_anims[7].m_name = "TurnPointP123";
    m_anims[11].m_name = "TurnPointP124";
    m_anims[13].m_name = "TurnPointP134";
    m_anims[14].m_name = "TurnPointP234";
    m_anims[15].m_name = "TurnPointP1234";
}

// 0x8020EED0
void IThink_BM_Player::SetAnimBlendTimes() {
    m_anims[BM_ANIM_PRIMARY].m_blendInTime = 0.03f;
    m_anims[BM_ANIM_PRIMARY2].m_blendInTime = 0.03f;
    m_anims[BM_ANIM_SECONDARY].m_blendInTime = 0.03f;
    m_anims[BM_ANIM_SECONDARY2].m_blendInTime = 0.03f;
    m_anims[BM_ANIM_IDLE].m_fadeOutTime = 0.03f;
}

// 0x8020EEEC
void IThink_BM_Player::SetState(int a_state, bool a_force) {
    if (!a_force && a_state == m_state) {
        return;
    }
    switch (m_state) {
    case BM_PLAYER_PLAY:
        break;
    case BM_PLAYER_POINT:
        m_pointAnim.m_isSet = false;
        break;
    }
    m_state = a_state;
    m_stateTime = 0.0f;
}

// 0x8020EF2C
void IThink_BM_Player::Update(float a_dt) {
    m_stateTime += a_dt;
    m_timeSincePointing += a_dt;
    HandleInput(a_dt);
    UpdateState(a_dt);
    DropOldNotes();
    UpdateAnims(a_dt);
    UpdateEffects(a_dt);
    UpdateBlink(false, a_dt);
}

// 0x8020EFCC
void IThink_BM_Player::UpdateState(float a_dt) {
    if (m_state == BM_PLAYER_POINT && !m_pointAnim.m_isSet) {
        SetState(BM_PLAYER_PLAY, false);
    }
}

// 0x8020F018
void IThink_BM_Player::HandleInput(float a_dt) {
    if (GetTrack() == 0) {
        return;
    }
    bool primary = false;
    bool secondary = false;
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            // the game pad's secondary and primary instrument buttons
            if (pad->JustPressed(BM_ACTION_SECONDARY)) {
                secondary = true;
            }
            if (pad->JustPressed(BM_ACTION_PRIMARY)) {
                primary = true;
            }
        }
    } else if (m_computer != 0) {
        m_computer->Update(a_dt);
        primary = m_computer->m_isPrimaryPressed;
        secondary = m_computer->m_isSecondaryPressed;
    }
    if (primary) {
        Press(BM_HIT_PRIMARY);
    } else if (secondary) {
        Press(BM_HIT_SECONDARY);
    }
}

// 0x8020F18C
void IThink_BM_Player::OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event) {
    IThinkPlayer::OnAnimationEvent(a_anim, a_event);
    if (a_event != 0 && strstr(a_event, s_contactEvent) == a_event) {
        if (a_anim == &m_anims[BM_ANIM_PRIMARY] || a_anim == &m_anims[BM_ANIM_PRIMARY2]) {
            BM_CallPlayerScript(GetPlayerObject(), "OnInstrumentContact", true);
        } else if (a_anim == &m_anims[BM_ANIM_SECONDARY] || a_anim == &m_anims[BM_ANIM_SECONDARY2]) {
            BM_CallPlayerScript(GetPlayerObject(), "OnInstrumentContact", false);
        }
        m_numContacts++;
    }
}

// If it's playing
static inline void SetAnimSpeed(AnimControllerEntry* a_anim, float a_speed) {
    if (a_anim->m_blend != 0) {
        a_anim->m_blend->m_speed = a_speed;
    }
}

static inline unsigned int CountLinks(ListLink& a_list) {
    unsigned int count = 0;
    for (ListLink* link = a_list.m_next; link != &a_list; link = link->m_next) {
        count++;
    }
    return count;
}

// 0x8020F260
void IThink_BM_Player::UpdateAnims(float a_dt) {
    IAnimate* animate = GetPlayerObject() != 0 ? GetPlayerObject()->m_animate : 0;
    m_animController.BeginUpdate(animate);
    bool idle = true;
    if (IsPointing() && m_pointAnim.m_isSet) {
        AnimControllerEntry* turn = &m_anims[m_pointAnim.m_value];
        if (StepAnimToEnd(turn, &m_isPointAnimStarted, 0)) {
            m_pointedPlayers.Resize(0);
            m_pointAnim.m_isSet = false;
            m_timeSincePointing = 0.0f;
        } else {
            // hold it while another animation is still blending
            if (CountLinks(animate->m_anims) > 1) {
                SetAnimSpeed(turn, 0.0f);
            } else {
                SetAnimSpeed(turn, 1.0f);
            }
            idle = false;
        }
    } else if (m_hit != BM_HIT_NONE) {
        if (StepAnimToEnd(&m_anims[m_hitAnim], &m_isHitAnimStarted, 0)) {
            Press(BM_HIT_NONE);
        } else {
            idle = false;
        }
    }
    if (idle) {
        m_anims[BM_ANIM_IDLE].m_weight = 1.0f;
    }
    m_animController.EndUpdate();
    if (m_isSquilliam) {
        // Squilliam's idle keeps the music's beat: one loop every two beats
        IThink_BM_Manager* manager = GetManagerObject()->GetManagerPart();
        AnimControllerEntry* idleAnim = &m_anims[BM_ANIM_IDLE];
        if (idleAnim->m_blend != 0) {
            SetAnimSpeed(idleAnim, 0.0f);
            float time = manager->m_musicTime;
            float stepsPerBeat = manager->m_stepsPerBeat;
            float beatTime = manager->GetStepTime();
            beatTime *= stepsPerBeat;
            if (beatTime > 0.0f) {
                float phase = 0.5f * fmodf(0.25f + time / beatTime, 2.0f);
                if (idleAnim->m_blend != 0) {
                    idleAnim->m_blend->m_jumpTime = phase * idleAnim->m_blend->m_anim->m_duration;
                }
                idleAnim->m_flags |= ANIM_JUMP;
                if (idleAnim->m_blend != 0) {
                    idleAnim->m_blend->m_flags |= ANIM_JUMP;
                }
            }
        }
    }
    if (m_anims[BM_ANIM_PRIMARY].m_blend != 0) {
        SetAnimSpeed(&m_anims[BM_ANIM_PRIMARY], m_playSpeed);
    }
    if (m_anims[BM_ANIM_PRIMARY2].m_blend != 0) {
        SetAnimSpeed(&m_anims[BM_ANIM_PRIMARY2], m_playSpeed);
    }
    if (m_anims[BM_ANIM_SECONDARY].m_blend != 0) {
        SetAnimSpeed(&m_anims[BM_ANIM_SECONDARY], m_playSpeed);
    }
    if (m_anims[BM_ANIM_SECONDARY2].m_blend != 0) {
        SetAnimSpeed(&m_anims[BM_ANIM_SECONDARY2], m_playSpeed);
    }
}

// 0x8020F524
void IThink_BM_Player::PointAt(const Array<GameObjectHandle>* a_players) {
    unsigned int count = a_players->m_size;
    if (count == 0) {
        return;
    }
    // the turn animation's number is the bits of the players' start positions
    unsigned int bits = 0;
    for (unsigned int i = 0; i < count; i++) {
        int startPos = BM_GetPlayerPart(a_players->m_data[i])->GetStartPos();
        if (startPos >= 0 && startPos < 4) {
            bits |= 1 << startPos;
        }
    }
    SetState(BM_PLAYER_POINT, false);
    m_pointAnim.m_value = bits;
    m_pointAnim.m_isSet = true;
    m_isPointAnimStarted = false;
    m_pointedPlayers.Resize(a_players->m_size);
    memcpy(m_pointedPlayers.m_data, a_players->m_data, m_pointedPlayers.m_size * sizeof(GameObjectHandle));
}

// 0x8020F690
bool IThink_BM_Player::IsPointing() {
    return m_state == BM_PLAYER_POINT;
}

// 0x8020F6A4
void IThink_BM_Player::CallOnHighlightPlayerArea(bool a_isHighlighted) {
    if (m_isAreaHighlighted != a_isHighlighted) {
        m_isAreaHighlighted = a_isHighlighted;
        BM_CallPlayerScript(GetPlayerObject(), "OnHighlightPlayerArea", a_isHighlighted);
    }
}

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "GetScore";
}

// 0x8020F6F0
BMManager* IThink_BM_Player::GetManagerObject() {
    return m_managerName != 0
               ? static_cast<BMManager*>(GetPlayerObject()->m_world->FindObject(m_managerName))
               : 0;
}

// 0x8020F72C
// The bot_skill curve at its difficulty
float IThink_BM_Player::GetSkill() {
    return GetCurveValue(0, true, m_difficulty);
}

// The player's think part of the object the script function was called on (NULL if it isn't one)
static inline IThink_BM_Player* GetThisPlayer(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_BM_PLAYER) {
        return 0;
    }
    return static_cast<IThink_BM_Player*>(object->m_think);
}

// 0x8020F758
// The wrong_instrument_prob curve at its difficulty
float IThink_BM_Player::GetWrongInstrumentChance() {
    return GetCurveValue(2, true, m_difficulty);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x8020F784
// BM_SetScriptedState(state); no script calls it
static int gmfBM_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_BM_Player* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->m_scriptedState = on != 0;
    return GM_OK;
}

// 0x8020F85C
// BM_WasInLastPhraseRepeat(); no script calls it (the script's calls are commented out)
static int gmfBM_WasInLastPhraseRepeat(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_BM_Player* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_isPlaying);
    return GM_OK;
}

static gmFunctionEntry s_BM_PlayerLib[] = {
    { "BM_SetScriptedState", gmfBM_SetScriptedState },
    { "BM_WasInLastPhraseRepeat", gmfBM_WasInLastPhraseRepeat },
};

// 0x8020F93C
void BindBMPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_BM_PlayerLib, ARRAY_SIZE(s_BM_PlayerLib));
}
