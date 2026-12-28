// The file name is made up (the original's isn't known).
// The title screen's module: plays the title movie and music, and leaves for the menus on a button
// press. When the movie ends it shows a random demonstration level or movie. The names are made up.

#include "game/menus/SBTitleModule.h"
#include "game/menus/FrontEndScreen.h"
#include "game/system/SBGame.h"
#include "game/system/GameMain.h"
#include "game/system/SBLevel.h"
#include "game/system/SBZone.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/world/World.h"
#include "engine/input/Input.h"
#include "engine/macros.h"
#include <stdlib.h>

static const char* s_demoLevels[8] = {  // demonstration levels
    "mg_0002", "mg_0005", "mg_0010", "mg_0013", "mg_0027", "mg_0028", "mg_0044", "mg_0045",
};

// Whether the buttons held changed (and some are held)
static inline bool HasNewButtons(const Gamepad* a_pad)
{
    return a_pad->m_buttons != 0 && a_pad->m_buttons != a_pad->m_prevButtons;
}

// 0x80298B14
SBTitleModule::SBTitleModule()
{
    m_state = STATE_IDLE;
}

// 0x80298B68
SBTitleModule::~SBTitleModule()
{
}

// 0x80298BDC
bool SBTitleModule::Start()
{
    m_demoMovies.Resize(0);
    SetState(STATE_START);
    return true;
}

// 0x80298C2C
bool SBTitleModule::Stop()
{
    return true;
}

// 0x80298C34
bool SBTitleModule::Update(float a_dt)
{
    if (m_state == STATE_START) {
        g_moviePlayer->Close();
        if (!PlayMovie("title.fmv", false, 1)) {
            SetMusicPlaying(true);
            LeaveTitle();
            return true;
        }
        SetMusicPlaying(true);
        m_time = 0.0f;
        SetState(STATE_WAIT);
    } else if (m_state == STATE_WAIT) {
        m_time += a_dt;
        for (int i = 0; i < 4; i++) {
            Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
            if (pad != 0 && IsNewlyPressed(pad, 1 << GAMEPAD_START)) {
                if (g_world != 0) {
                    static_cast<SBLevel*>(g_world)->PlaySound(0.0f, "fe_selection", true, false);
                }
                LeaveTitle();
                return true;
            }
        }
        if (m_time >= 5.0f && g_moviePlayer->GetState() == 0) {
            StopMovie();
            SetMusicPlaying(false);
            SetState(STATE_CHOOSE_DEMO);
        }
    } else if (m_state == STATE_CHOOSE_DEMO) {
        g_moviePlayer->Close();
        int choice = rand() % (m_demoMovies.m_size + ARRAY_SIZEU(s_demoLevels));
        if (choice < (int)m_demoMovies.m_size) {
            PlayDemoMovie(choice);
            SetState(STATE_DEMO);
        } else {
            g_isDemo = true;
            g_isDemoCutShort = false;
            g_demoTime = 0.0f;
            SetNextLevel(GetMiniGameIndex(s_demoLevels[choice - m_demoMovies.m_size]));
        }
    } else if (m_state == STATE_DEMO) {
        for (int i = 0; i < 4; i++) {
            Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
            if (pad != 0) {
                if (IsNewlyPressed(pad, 1 << GAMEPAD_START)) {
                    LeaveTitle();
                    return true;
                }
                if (HasNewButtons(pad)) {
                    StopMovie();
                    SetState(STATE_START);
                }
            }
        }
        if (g_moviePlayer->GetState() == 0) {
            SetState(STATE_START);
        }
    }
    return FMVModule::Update(a_dt);
}

// 0x80298FA4
bool SBTitleModule::Draw(float a_dt)
{
    return FMVModule::Draw(a_dt);
}

// 0x80298FC4
void SBTitleModule::PlayDemoMovie(unsigned int a_index)
{
    if (a_index < m_demoMovies.m_size) {
        String name(m_demoMovies.m_data[a_index]);
        PlayMovie(name.CStr(), false, 0);
    }
}

// 0x8029902C
void SBTitleModule::StopMovie()
{
    FMVModule::StopMovie(true);
    g_moviePlayer->Close();
}

// 0x80299064
bool SBTitleModule::SetState(int a_state)
{
    if (a_state == m_state) {
        return true;
    }
    m_state = a_state;
    return true;
}

// 0x80299084
void SBTitleModule::LeaveTitle()
{
    FMVModule::StopMovie(true);
    g_moviePlayer->Close();
    if (m_list != 0) {
        static_cast<FrontEndScreen*>(m_list)->SetState(3);
    }
}

// 0x802990E8
void SBTitleModule::SetMusicPlaying(bool a_play)
{
    if (m_list != 0) {
        if (a_play) {
            static_cast<FrontEndScreen*>(m_list)->StartMusic(0.0f);
        } else {
            static_cast<FrontEndScreen*>(m_list)->StopMusic(0.0f);
        }
    }
}

// 0x8029912C
// Coming from the menus, the title starts again at once
void SBTitleModule::OnSetUpdateEnabled(bool a_fromMenu)
{
    m_time = 0.0f;
    if (a_fromMenu) {
        g_menuNav.m_isEnabled = false;
        SetState(STATE_START);
    } else {
        g_menuNav.m_isEnabled = true;
        SetState(STATE_IDLE);
    }
}
