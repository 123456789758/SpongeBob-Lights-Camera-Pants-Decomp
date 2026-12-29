// Rock Bottom: The player's think part: it shows the player's instrument, plays its sound and
// animations, and judges the buttons against the notes. The buttons come from the pad, or from a
// computer player that hits notes as well as its curves say.
// The file name is made up (the original's isn't known). The RS_ names are real (scripts), the other
// names are made up.
#include "game/minigames/sandstadium/rockbottom/IThink_RS_Player.h"
#include "game/minigames/sandstadium/rockbottom/IThink_RS_Manager.h"
#include "engine/system/GameLoop.h"
#include "engine/animation/AnimBlender.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "engine/sound/SoundSystem.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/CodeModule.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>

// Gamepad::IsHeld changes the code here
static bool IsButtonHeld(const Gamepad* a_pad, int a_action)
{
    return (a_pad->m_buttons & (1 << (a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_action] : a_action))) != 0;
}

// (inlined in CreateIThink_RS_Player, so it isn't in the game on its own)
IThink_RS_Player::IThink_RS_Player()
{
    m_state = RS_PLAYER_IDLE;
    m_anim = RS_ANIM_IDLE;
    m_nextAnimChange = 0;
    m_instrumentIndex = -1;
    m_stage = 0;
    m_instrument = 0;
    m_sound = 0;
    m_isSoundReady = false;
    m_isMuted = false;
    m_pressAllowance = 0.2f;
    m_releaseAllowance = 0.2f;
    m_botTimingError = 0.0f;
    m_botAccuracy = 1.0f;
    m_botTimingCurve = 0;
    m_botAccuracyCurve = 0;
    // only GetReady with a valid instrument sets these
#if AVOID_UB
    m_notes = 0;
    m_animChanges = 0;
#endif
}

// 0x80198F7C
IThink_RS_Player::~IThink_RS_Player()
{
    if (m_sound != 0) {
        m_sound->SetCallback(0, 0);
        m_sound->Stop(0.0f, false);
        m_sound = 0;
    }
}

// 0x80199030
IThink_RS_Player* CreateIThink_RS_Player(GameObject* a_object, IThink_RS_PlayerSetup* a_setup)
{
    IThink_RS_Player* part = (IThink_RS_Player*)MemAlloc(sizeof(IThink_RS_Player), 0);
    new (part) IThink_RS_Player;
    part->SetOwner(a_object);
    part->ReadSetup(a_setup);
    return part;
}

// 0x80199140
void IThink_RS_Player::ReadSetup(IThink_RS_PlayerSetup* a_setup)
{
    m_instrumentIndex = a_setup->m_instrument;
    unk9E4 = a_setup->unk4;
    m_blendInTime = a_setup->m_blendInTime;
    if (IComponent::m_owner->m_world->m_data != 0) {
        if (a_setup->m_timingCurveName != 0) {
            m_botTimingCurve = static_cast<Curve*>(FindSymbolAddress(a_setup->m_timingCurveName));
        }
        if (a_setup->m_accuracyCurveName != 0) {
            m_botAccuracyCurve = static_cast<Curve*>(FindSymbolAddress(a_setup->m_accuracyCurveName));
        }
    }
}

// 0x801991C8
void IThink_RS_Player::Update(float a_dt)
{
    m_animController.BeginUpdate(IComponent::m_owner->m_animate);
    if (m_state == RS_PLAYER_PLAYING) {
        if (!m_isMuted && m_anim != RS_ANIM_IDLE) {
            m_anims[m_anim].SetWeight(1.0f);
        } else {
            m_anims[RS_ANIM_IDLE].SetWeight(1.0f);
        }
    } else {
        m_anims[m_anim].SetWeight(1.0f);
    }
    m_animController.EndUpdate();
    UpdateEffects(a_dt);
}

// 0x8019928C
bool IThink_RS_Player::Activate()
{
    return IThinkPlayer::Activate();
}

// 0x801992AC
void IThink_RS_Player::Deactivate()
{
    IThinkPlayer::Deactivate();
}

static void OnSoundEvent(SoundInstance* a_sound, void* a_data, int a_event);

// 0x801992CC
void IThink_RS_Player::GetReady(IThink_RS_Manager* a_stage)
{
    m_stage = a_stage;
    m_state = RS_PLAYER_READY;
    m_posID = IComponent::m_owner->m_script->GetInt("m_posID", 0);
    m_nextNote = 0;
    m_isHolding = false;
    m_buttons = 0;
    m_notePresses = 0;
    m_anim = RS_ANIM_IDLE;
    m_nextAnimChange = 0;
    float difficulty = m_difficulty;
    m_pressAllowance = m_stage->GetPressAllowance(difficulty);
    m_releaseAllowance = m_stage->GetReleaseAllowance(difficulty);
    m_botState = RS_BOT_PICK;
    m_botTime = 0.0f;
    m_botNote = 0;
    m_botButtons = 0;
    m_botTimingError = m_botTimingCurve != 0 ? RS_GetCurveValue(m_botTimingCurve, difficulty) : 0.0f;
    m_botAccuracy = m_botAccuracyCurve != 0 ? RS_GetCurveValue(m_botAccuracyCurve, difficulty) : 1.0f;
    int instrument = m_instrumentIndex;
    if (instrument >= 0 && instrument < (int)m_stage->m_instruments.m_size) {
        m_instrument = &m_stage->m_instruments.m_data[instrument];
        m_notes = &m_instrument->m_notes[difficulty < 0.2f   ? RS_LEVEL_EASY
                                         : difficulty > 0.8f ? RS_LEVEL_HARD
                                         : RS_LEVEL_MEDIUM];
        m_animChanges = &m_instrument->m_anims;
        String name(m_instrument->m_sound);
        if (g_soundSystem->GetSoundInfo(name.CStr(), 0, 0, 0, 0, &m_volume, 0)) {
            m_sound = g_world->m_sounds->PlaySound(name, false, 0.0f);
            if (m_sound != 0) {
                m_isMuted = false;
                m_sound->Pause();
                m_sound->SetCallback(OnSoundEvent, this);
            }
        }
    }
}

// 0x801994D0
void IThink_RS_Player::StartPlaying()
{
    m_state = RS_PLAYER_PLAYING;
    m_sound->Resume();
    Mute(0.0f);
}

// 0x80199514
void IThink_RS_Player::StopPlaying()
{
    m_state = RS_PLAYER_IDLE;
    m_stage = 0;
    m_instrument = 0;
    PlayIdle();
    if (m_sound != 0) {
        m_sound->Stop(0.0f, false);
    }
}

// 0x80199568
void IThink_RS_Player::PlayAnim(unsigned int a_anim)
{
    if (m_anim != a_anim || m_isMuted) {
        m_anim = a_anim;
        if (m_anim != RS_ANIM_IDLE) {
            AnimInstance* instance = m_anims[m_anim].GetBlend();
            if (instance != 0) {
                instance->SetPhase(0.0f);
            }
        }
    }
    unk9D8 = 0;
}

// 0x801995CC
void IThink_RS_Player::PlayIdle()
{
    m_anim = RS_ANIM_IDLE;
}

// 0x801995D8
void IThink_RS_Player::Mute(float a_unused)
{
    if (m_sound != 0 && !m_isMuted) {
        m_sound->SetVolume(0.0f);
    }
    m_isMuted = true;
}

// 0x80199628
// The computer player presses each note around its start (off by its timing error). It gets the
// buttons right if it chose the same ones last time, else as often as its accuracy says (with a
// second roll when the note before had the same buttons)
unsigned int IThink_RS_Player::GetBotButtons()
{
    unsigned int buttons = 0;
    float time = m_stage->m_songTime;
    if (m_botState == RS_BOT_PICK) {
        while (m_botNote < m_notes->m_size && time > m_notes->m_data[m_botNote].m_startTime) {
            m_botNote++;
        }
        if (m_botNote < m_notes->m_size) {
            m_botTime = m_notes->m_data[m_botNote].m_startTime - RandRange(-m_botTimingError, m_botTimingError) - 0.1f;
            if (m_botTime < time) {
                m_botTime = time;
            }
            m_botState = RS_BOT_WAIT;
        } else {
            m_botState = RS_BOT_DONE;
        }
    }
    if (m_botState == RS_BOT_WAIT) {
        if (time >= m_botTime) {
            const RS_Note& note = m_notes->m_data[m_botNote];
            const unsigned short wanted = note.m_buttons;
            float length = note.m_length;
            if (m_botButtons == wanted || RandRange(0.0f, 1.0f) <= m_botAccuracy
                || (m_botNote != 0 && wanted == (*m_notes)[m_botNote - 1].m_buttons
                    && RandRange(0.0f, 1.0f) <= m_botAccuracy)) {
                buttons = wanted;
                if (length > 0.0f) {
                    m_botTime = m_notes->m_data[m_botNote].GetEndTime()
                                + RandRange(-m_botTimingError, m_botTimingError) - 0.1f;
                } else {
                    m_botTime = time + RandRange(0.05f, 0.1f);
                }
            } else {
                do {
                    buttons = 1 << (rand() % RS_BUTTON_COUNT);
                } while (buttons == wanted || buttons == m_botButtons);
                if (length > 0.0f) {
                    float longest = RS_Min(0.5f * length, 0.5f);
                    m_botTime = time + RandRange(0.05f, longest);
                } else {
                    m_botTime = time + RandRange(0.05f, 0.1f);
                }
            }
            m_botButtons = buttons;
            m_botState = RS_BOT_HOLD;
        }
    } else if (m_botState == RS_BOT_HOLD) {
        if (time >= m_botTime) {
            m_botNote++;
            m_botState = RS_BOT_PICK;
        } else {
            buttons = m_buttons;
        }
    }
    return buttons;
}

// The result for a note that was missed
static inline int GetMissResult(unsigned int a_pressed)
{
    return a_pressed == 0 ? (int)RS_PRESS_NONE : (int)RS_PRESS_WRONG;
}

// 0x80199A3C
// Gets the buttons, changes the animation as the song says, and judges the next note: at its start,
// the buttons pressed since it came within reach must be exactly its own
void IThink_RS_Player::Play()
{
    unsigned int held;
    unsigned int heldBefore = m_buttons;
    if (m_padIndex >= 0) {
        held = 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            for (int i = 0; i < RS_BUTTON_COUNT; i++) {
                if (IsButtonHeld(pad, RS_FIRST_NOTE_ACTION + i)) {
                    held |= 1 << i;
                }
            }
        }
    } else {
        held = GetBotButtons();
    }
    m_buttons = held;
    float time = m_stage->m_songTime + 0.01f;
    unsigned int pressed = m_buttons & (heldBefore ^ m_buttons);
    while (m_nextAnimChange < m_animChanges->m_size && time >= m_animChanges->m_data[m_nextAnimChange].m_time) {
        PlayAnim((*m_animChanges)[m_nextAnimChange++].m_anim);
    }
    if (m_nextNote == m_notes->m_size) {
        if (pressed != 0) {
            IScript* script = IComponent::m_owner->m_script;
            if (script != 0) {
                if (gmCallScript::BeginObject("OnButtonPress", &script->m_table, script->GetUserObject(),
                                              false)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamInt(RS_PRESS_NO_NOTE);
                    //! @bug: passes m_notePresses (0 by now) instead of pressed: once a player's last
                    //! note is over, the HUD no longer shows the buttons they press going down
#if FIX_BUGS
                    gmCallScript::AddParamInt(pressed);
#else
                    gmCallScript::AddParamInt(m_notePresses);
#endif
                    gmCallScript::AddParamInt(m_posID);
                    gmCallScript::AddParamFloat(0.0f);
                    gmCallScript::End();
                }
            }
        }
        return;
    }
    RS_Note& note = (*m_notes)[m_nextNote];
    unsigned int wanted = note.m_buttons;
    if (m_isHolding) {
        float end = note.m_startTime + note.m_length;
        bool isOver = time >= end + m_releaseAllowance;
        if ((wanted & m_buttons) != wanted || isOver) {
            bool isEarly = time < note.m_startTime + note.m_length - m_releaseAllowance;
            if (isEarly) {
                // What's left of the note goes on showing
                float played = m_stage->m_songTime - note.m_startTime;
                note.m_startTime += played;
                note.m_length -= played;
                note.m_state = RS_NOTE_PLAYED;
            }
            m_isHolding = false;
            m_nextNote++;
            if (isEarly || isOver) {
                Mute(0.0f);
            }
            IScript* script = IComponent::m_owner->m_script;
            if (script != 0) {
                if (gmCallScript::BeginObject("OnButtonRelease", &script->m_table,
                                              script->GetUserObject(), false)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamInt(isOver ? RS_RELEASE_LATE : isEarly != 0);
                    gmCallScript::AddParamInt(wanted);
                    gmCallScript::AddParamInt(m_posID);
                    gmCallScript::End();
                }
            }
        }
        return;
    }
    float start = note.m_startTime;
    float timeLeft = start - time;
    if (pressed != 0) {
        if (timeLeft <= m_pressAllowance) {
            m_notePresses |= pressed;
        } else {
            IScript* script = IComponent::m_owner->m_script;
            if (script != 0) {
                if (gmCallScript::BeginObject("OnButtonPress", &script->m_table, script->GetUserObject(),
                                              false)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamInt(RS_PRESS_NO_NOTE);
                    gmCallScript::AddParamInt(pressed);
                    gmCallScript::AddParamInt(m_posID);
                    gmCallScript::AddParamFloat(0.0f);
                    gmCallScript::End();
                }
            }
        }
    }
    if (time >= start) {
        float length = note.m_length;
        if (m_notePresses == wanted) {
            if (length > 0.0f) {
                note.m_state = RS_NOTE_HELD;
                m_isHolding = true;
            } else {
                note.m_state = RS_NOTE_PLAYED;
                m_nextNote++;
            }
            if (m_sound != 0 && m_isMuted) {
                m_sound->SetVolume(m_volume);
            }
            m_isMuted = false;
        } else {
            Mute(0.0f);
            note.m_state = RS_NOTE_MISSED;
            m_nextNote++;
        }
        IScript* script = IComponent::m_owner->m_script;
        if (script != 0) {
            if (gmCallScript::BeginObject("OnButtonPress", &script->m_table, script->GetUserObject(),
                                          false)) {
                gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                gmCallScript::AddParamInt(m_notePresses == wanted ? RS_PRESS_RIGHT : GetMissResult(m_notePresses));
                gmCallScript::AddParamInt(m_notePresses);
                gmCallScript::AddParamInt(m_posID);
                gmCallScript::AddParamFloat(length);
                gmCallScript::End();
            }
        }
        m_notePresses = 0;
    }
}

// 0x8019AA34
// The instrument's sound's callback
static void OnSoundEvent(SoundInstance* a_sound, void* a_data, int a_event)
{
    IThink_RS_Player* player = static_cast<IThink_RS_Player*>(a_data);
    if (a_event == SOUND_STARTED) {
        player->m_isSoundReady = true;
    } else if (a_event == SOUND_STOPPED) {
        player->m_isSoundReady = false;
        player->m_sound = 0;
    }
}

// 0x8019AA60
void IThink_RS_Player::NameAnimations()
{
    m_anims[RS_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[RS_ANIM_IDLE].m_name = "Idle";
    m_anims[1].m_flags = ANIM_CYCLE;
    m_anims[1].m_name = "Play1";
    m_anims[2].m_flags = ANIM_CYCLE;
    m_anims[2].m_name = "Play2";
    m_anims[3].m_flags = ANIM_CYCLE;
    m_anims[3].m_name = "Play3";
    m_anims[4].m_flags = ANIM_CYCLE;
    m_anims[4].m_name = "Play4";
    m_anims[5].m_flags = ANIM_CYCLE;
    m_anims[5].m_name = "Play5";
    m_anims[6].m_flags = ANIM_CYCLE;
    m_anims[6].m_name = "Play6";
    m_anims[7].m_flags = ANIM_CYCLE;
    m_anims[7].m_name = "Play7";
    m_anims[8].m_flags = ANIM_CYCLE;
    m_anims[8].m_name = "Play8";
    m_anims[9].m_flags = ANIM_CYCLE;
    m_anims[9].m_name = "Play9";
    m_anims[10].m_flags = ANIM_CYCLE;
    m_anims[10].m_name = "Play10";
    m_anims[11].m_flags = ANIM_CYCLE;
    m_anims[11].m_name = "Play11";
    m_anims[12].m_flags = ANIM_CYCLE;
    m_anims[12].m_name = "Play12";
    m_anims[13].m_flags = ANIM_CYCLE;
    m_anims[13].m_name = "Play13";
    m_anims[14].m_flags = ANIM_CYCLE;
    m_anims[14].m_name = "Play14";
    m_anims[15].m_flags = ANIM_CYCLE;
    m_anims[15].m_name = "Play15";
    m_anims[16].m_flags = ANIM_CYCLE;
    m_anims[16].m_name = "Play16";
    m_anims[17].m_flags = ANIM_CYCLE;
    m_anims[17].m_name = "Play17";
    m_anims[18].m_flags = ANIM_CYCLE;
    m_anims[18].m_name = "Play18";
    m_anims[19].m_flags = ANIM_CYCLE;
    m_anims[19].m_name = "Play19";
    m_anims[20].m_flags = ANIM_CYCLE;
    m_anims[20].m_name = "Play20";
    m_anims[21].m_flags = ANIM_CYCLE;
    m_anims[21].m_name = "Play21";
    m_anims[22].m_flags = ANIM_CYCLE;
    m_anims[22].m_name = "Play22";
    m_anims[23].m_flags = ANIM_CYCLE;
    m_anims[23].m_name = "Play23";
    m_anims[24].m_flags = ANIM_CYCLE;
    m_anims[24].m_name = "Play24";
    m_anims[25].m_flags = ANIM_CYCLE;
    m_anims[25].m_name = "Play25";
    m_anims[26].m_flags = ANIM_CYCLE;
    m_anims[26].m_name = "Play26";
    m_anims[27].m_flags = ANIM_CYCLE;
    m_anims[27].m_name = "Play27";
    m_anims[28].m_flags = ANIM_CYCLE;
    m_anims[28].m_name = "Play28";
    m_anims[29].m_flags = ANIM_CYCLE;
    m_anims[29].m_name = "Play29";
    m_anims[30].m_flags = ANIM_CYCLE;
    m_anims[30].m_name = "Play30";
    m_anims[RS_ANIM_WIN].m_flags = ANIM_CYCLE;
    m_anims[RS_ANIM_WIN].m_name = "Win";
    m_anims[RS_ANIM_LOSE].m_flags = ANIM_CYCLE;
    m_anims[RS_ANIM_LOSE].m_name = "Lose";
}
