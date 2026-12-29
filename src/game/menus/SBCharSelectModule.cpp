// The file name is made up (the original's isn't known).
// The character select screen: up to four players join, pick their characters and the computer
// players' characters and skills, which are saved in the profile before going on to the level
// select. The names are made up; unknown things keep their address names.

#include "game/menus/SBCharSelectModule.h"
#include "game/menus/FrontEndScreen.h"
#include "game/menus/SBLevelSelectModule.h"

#include "engine/camera/Camera.h"
#include "engine/camera/CameraMode.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "game/rendering/Viewport.h"
#include "engine/input/Input.h"
#include "game/system/SBGame.h"
#include "game/system/SBLevel.h"
#include "engine/system/GameLoop.h"
#include "game/system/SBGameGroup.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/ui/OverlayLayout.h"
#include "game/ui/widgets/SpinnerWidget.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "game/UnlockIds.h"
#include <new>
#include <string.h>
#if QUICK_MENU_SCROLLING
#include "game/menus/QuickMenuScrolling.h"
#endif

extern "C" int stricmp(const char* a_first, const char* a_second);

// The parts of a texture: each quarter, and all of it
static const float s_topLeftUv[4] = {0.0f, 0.0f, 0.5f, 0.5f};
static const float s_topRightUv[4] = {0.5f, 0.0f, 1.0f, 0.5f};
static const float s_bottomLeftUv[4] = {0.0f, 0.5f, 0.5f, 1.0f};
static const float s_bottomRightUv[4] = {0.5f, 0.5f, 1.0f, 1.0f};
static const float s_fullUv[4] = {0.0f, 0.0f, 1.0f, 1.0f};

// The screen's strings, fonts, widgets and textures
const char* g_charSelectHeadingTextId = "1000-305";
const char* g_optionsFont = "sbOptions.fon";
const char* g_promptFont = "sbcharselprompts.fon";
const char* g_charSelectLayoutName = "CharSelection";
const char* g_backgroundName = "PlayerBackground";
const char* g_skillName = "PlayerSkill";
const char* g_numberName = "PlayerNumber";
const char* g_selectedName = "PlayerSelected";
const char* g_spinnerName = "CharSpinner";
const char* g_characterName = "Character";
const char* g_playerFxName = "PlayerFx";
const char* g_skillMenuName = "SkillMenu";
const char* g_promptName = "PlayerPrompt";
const char* g_squareTexture = "tx8_fe_character_square";
const char* g_selectedSquareTexture = "tx8_fe_character_square_selected";
const char* g_cpuSquareTexture = "tx8_fe_character_square_com";
const char* g_bubbleTexture = "tx8_hud_bubble";
const char* g_bubblePopTexture = "tx8_hud_bubble_pop";
const char* g_chooseCpuTexture = "tx8_hud_bubble_choose_com";
const char* g_cpuCharacterTexture = "tx8_hud_bubble_com_character";
const char* g_pressStartTexture = "tx8_hud_bubble_press_start";
const char* g_noGamepadTexture = "tx8_hud_bubble_no_gamepad";
const char* g_playerNumberTexture = "tx8_fe_player_number";
const char* g_inSuffix = "_in";
const char* g_outSuffix = "_out";
const char* g_spongebobTexture = "tx8_fe_sponge";
const char* g_squidwardTexture = "tx8_fe_squidward";
const char* g_sandyTexture = "tx8_fe_sandy";
const char* g_planktonTexture = "tx8_fe_plankton";
const char* g_patrickTexture = "tx8_fe_patrick";
const char* g_krabsTexture = "tx8_fe_krabs";
const char* g_countDownName = "CountDown";
const char* g_countDownTexture = "tx8_fe_countdown";
const char* g_bubbleEffectName = "FX_PlayerBubble";
const char* g_bubblePopEffectName = "FX_PlayerBubblePop";
const char* g_ownEasyTextId = "1000-450";
const char* g_ownMediumTextId = "1000-451";
const char* g_ownHardTextId = "1000-452";
const char* g_cpuEasyTextId = "1000-453";
const char* g_cpuMediumTextId = "1000-454";
const char* g_cpuHardTextId = "1000-455";
const char* g_easyMenuName = "SkillMenuEasy";
const char* g_mediumMenuName = "SkillMenuMed";
const char* g_hardMenuName = "SkillMenuHard";
const char* g_bubbleSoundName = "fe_bubble";
const char* g_bubblePopSoundName = "css_bubblepop";
const char* g_joinPromptTextId = "1000-461";
const char* g_waitPromptTextId = "1000-460";
// Nothing uses the next six
const char* g_textId462 = "1000-462";
const char* g_textId463 = "1000-463";
const char* g_textId464 = "1000-464";
const char* g_textId465 = "1000-465";
const char* g_textId466 = "1000-466";
const char* g_textId467 = "1000-467";
const char* g_chooser1TextId = "1000-468";
const char* g_chooser2TextId = "1000-469";
const char* g_chooser3TextId = "1000-470";
const char* g_chooser4TextId = "1000-471";

// Nothing uses this list (SpongeBob, Patrick, Sandy and Squidward)
static CharacterInfo* s_unusedCharacters[4] = {
    GetCharacter(0),
    GetCharacter(4),
    GetCharacter(2),
    GetCharacter(1),
};

#if E3_DEMO_MODE
// How many human players (1 to 4) character select waits for in E3 demo mode
static const int E3_NUM_PLAYERS = 1;
#endif

// 0x80293A48
SBCharSelectModule::SBCharSelectModule() {
    m_savedOverlayStyle = 0;
    m_phase = PHASE_NONE;
    m_isEnabled = false;
    m_isEntered = false;
    m_isLoaded = false;
    m_hud = 0;
    m_screen = 0;
    unk209 = true;
    unk1B8 = -1;
    m_joinedCount = 0;
    m_doneCount = 0;
    m_isEveryoneDone = false;
    m_bubbleSound = 0;
    m_isSetFromProfile = false;
    unk211 = false;
    m_characterSelectNumPlayers = 0;
#if E3_DEMO_MODE
    // E3 mode has no screen that asks
    m_characterSelectNumPlayers = E3_NUM_PLAYERS;
#endif
    m_wasHeadingVisible = false;
    unk214 = -1;
    m_chooser = -1;
    m_isDone = false;
}

// 0x80293C6C
SBCharSelectModule::~SBCharSelectModule() {
    if (m_isLoaded) {
        Stop();
    }
}

static inline void LoadTexture(DisplayLayout* a_screen, const char* a_name) {
    a_screen->CacheResource(a_name, "texture");
}

// 0x80293D38
bool SBCharSelectModule::Start() {
    m_screen = m_hud->AddLayout(g_charSelectLayoutName, String::EmptyString());
    if (m_screen == 0) {
        return false;
    }
    LoadTexture(m_screen, g_squareTexture);
    LoadTexture(m_screen, g_selectedSquareTexture);
    LoadTexture(m_screen, g_cpuSquareTexture);
    LoadTexture(m_screen, g_chooseCpuTexture);
    LoadTexture(m_screen, g_pressStartTexture);
    LoadTexture(m_screen, g_noGamepadTexture);
    LoadTexture(m_screen, g_playerNumberTexture);
    String name;
    name.Format("%s%s", g_spongebobTexture, g_inSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_spongebobTexture, g_outSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_squidwardTexture, g_inSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_squidwardTexture, g_outSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_sandyTexture, g_inSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_sandyTexture, g_outSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_planktonTexture, g_inSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_planktonTexture, g_outSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_patrickTexture, g_inSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_patrickTexture, g_outSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_krabsTexture, g_inSuffix);
    LoadTexture(m_screen, name.CStr());
    name.Format("%s%s", g_krabsTexture, g_outSuffix);
    LoadTexture(m_screen, name.CStr());
    LoadTexture(m_screen, g_countDownTexture);
    m_screen->m_enterTransition = 1;
    m_screen->m_exitTransition = 2;
    m_screen->m_justify = JT_MIDDLE_CENTER;
    ReadProfile();
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        if (!CreateFrame(i) || !CreateSpinner(i) || !CreateCpuBubble(i) || !CreateSkillMenu(i) ||
            !CreatePrompt(i)) {
            return false;
        }
    }
    m_screen->Init();
    m_screen->m_visible = false;
    m_isLoaded = true;
    return true;
}

// Whether any of the inputs in the mask happened
static inline bool HasInput(unsigned int a_input, unsigned int a_mask)
{
    return a_input & a_mask ? true : false;
}

// 0x80294210
bool SBCharSelectModule::Update(float a_dt) {
    if (!m_isLoaded) {
        return false;
    }
    if (GetPhase() == PHASE_TO_LEVEL_SELECT) {
        static_cast<FrontEndScreen*>(m_list)->SetState(7);
        m_phase = PHASE_LEFT;
        return true;
    }
    DisplayLayout* shown = m_hud->m_activeLayout;
    if (shown != 0 && shown->m_name.Length() != 0 && stricmp(shown->m_name.CStr(), g_charSelectLayoutName) != 0) {
        return true;
    }
    if (unk214 >= 0) {
        return true;
    }
    if (m_isEntered && GetPhase() == PHASE_IDLE && m_screen->m_state == 0) {
        for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
            char name[64];
            m_input.Read(a_dt, i);
            if (m_places[i].m_isSkillChanged) {
                ShowPickedSkill(i);
                m_places[i].m_isSkillChanged = false;
            }
            g_input->GetPad(i, CharSelectInput::PAD_LOCK);
            if (m_doneCount == ARRAY_SIZE(m_places) &&
                HasInput(m_input.m_pressed[i], CharSelectInput::CONFIRM) &&
                m_places[i].m_state == CharSelectPlace::DONE) {
                if (g_gameData->m_profileType == 0) {
                    WriteProfile();
                    SaveGame();
                    Send("success");
                    unk209 = true;
                    m_phase = PHASE_LEFT;
                    static_cast<FrontEndScreen*>(m_list)->SetState(3);
                } else {
                    GoToLevelSelect();
                    m_isDone = true;
                }
                return true;
            }
            switch (m_places[i].m_state) {
            case CharSelectPlace::NOT_JOINED:
                if (HasInput(m_input.m_pressed[i], CharSelectInput::START)) {
                    PlayUISound("ui_accept");
                    SetPlaceState(i, CharSelectPlace::CHOOSING_CHARACTER);
                    if (m_joinedCount == m_characterSelectNumPlayers) {
                        SetEmptyPlacesWaiting();
                    }
                } else if (HasInput(m_input.m_pressed[i], CharSelectInput::CANCEL) && m_joinedCount == 0) {
                    PlayUISound("ui_cancel");
                    Leave();
                }
                break;
            case CharSelectPlace::CHOOSING_CPU_CHARACTER: {
                int chooser = m_places[i].m_chooser;
                if (HasInput(m_input.m_pressed[chooser], CharSelectInput::LEFT) ||
                    HasInput(m_input.m_pressed[chooser], CharSelectInput::RIGHT)) {
                    PlaySound("css_changecharacter", false, false, 0.0f);
                    int character;
                    if (HasInput(m_input.m_pressed[chooser], CharSelectInput::RIGHT)) {
                        character = NextFreeCharacter(i, true);
                    } else {
                        character = NextFreeCharacter(i, false);
                    }
                    GetCharacterName(character, name);
                    m_places[i].m_character = name;
                    m_places[i].m_spinner->SetSpinnerIndex(character, true);
                } else if (HasInput(m_input.m_pressed[chooser], CharSelectInput::CONFIRM)) {
                    PlaySound(g_bubblePopSoundName, false, false, 0.0f);
                    SetPlaceState(i, CharSelectPlace::CHOOSING_CPU_SKILL);
                } else if (HasInput(m_input.m_pressed[chooser], CharSelectInput::CANCEL)) {
                    PlayUISound("ui_cancel");
                    CancelAll();
                }
                break;
            }
            case CharSelectPlace::CHOOSING_CHARACTER:
                if (HasInput(m_input.m_pressed[i], CharSelectInput::LEFT) ||
                    HasInput(m_input.m_pressed[i], CharSelectInput::RIGHT)) {
                    PlaySound("css_changecharacter", false, false, 0.0f);
                    int character;
                    if (HasInput(m_input.m_pressed[i], CharSelectInput::RIGHT)) {
                        character = NextFreeCharacter(i, true);
                    } else {
                        character = NextFreeCharacter(i, false);
                    }
                    GetCharacterName(character, name);
                    m_places[i].m_character = name;
                    m_places[i].m_spinner->SetSpinnerIndex(character, true);
                } else if (HasInput(m_input.m_pressed[i], CharSelectInput::CONFIRM)) {
                    PlaySound(g_bubblePopSoundName, false, false, 0.0f);
                    SetPlaceState(i, CharSelectPlace::CHOOSING_SKILL);
                } else if (HasInput(m_input.m_pressed[i], CharSelectInput::CANCEL)) {
                    PlayUISound("ui_cancel");
                    CancelAll();
                }
                break;
            case CharSelectPlace::CHOOSING_CPU_SKILL: {
                int chooser = m_places[i].m_chooser;
                if (HasInput(m_input.m_pressed[chooser], CharSelectInput::LEFT) ||
                    HasInput(m_input.m_pressed[chooser], CharSelectInput::RIGHT)) {
                    PlaySound("css_changeskill", false, false, 0.0f);
                    if (HasInput(m_input.m_pressed[chooser], CharSelectInput::RIGHT)) {
                        m_places[i].m_skillMenu->TakeBranch(1);
                    } else {
                        m_places[i].m_skillMenu->TakeBranch(0);
                    }
                } else if (HasInput(m_input.m_pressed[chooser], CharSelectInput::CONFIRM)) {
                    PlayUISound("ui_accept");
                    SetPlaceState(i, CharSelectPlace::CPU_DONE);
                } else if (HasInput(m_input.m_pressed[chooser], CharSelectInput::CANCEL)) {
                    PlayUISound("ui_cancel");
                    CancelAll();
                }
                break;
            }
            case CharSelectPlace::CHOOSING_SKILL:
                if (HasInput(m_input.m_pressed[i], CharSelectInput::LEFT) ||
                    HasInput(m_input.m_pressed[i], CharSelectInput::RIGHT)) {
                    PlayUISound("ui_change");
                    if (HasInput(m_input.m_pressed[i], CharSelectInput::RIGHT)) {
                        m_places[i].m_skillMenu->TakeBranch(1);
                    } else {
                        m_places[i].m_skillMenu->TakeBranch(0);
                    }
                } else if (HasInput(m_input.m_pressed[i], CharSelectInput::CONFIRM)) {
                    PlaySound("css_changeskill", false, false, 0.0f);
                    SetPlaceState(i, CharSelectPlace::DONE);
                } else if (HasInput(m_input.m_pressed[i], CharSelectInput::CANCEL)) {
                    PlayUISound("ui_cancel");
                    CancelAll();
                }
                break;
            case CharSelectPlace::CPU_DONE:
                if (HasInput(m_input.m_pressed[m_places[i].m_chooser], CharSelectInput::CANCEL)) {
                    PlayUISound("ui_cancel");
                    CancelAll();
                }
                break;
            case CharSelectPlace::DONE:
                if (HasInput(m_input.m_pressed[i], CharSelectInput::START) &&
                    m_doneCount >= m_characterSelectNumPlayers && i == m_chooser) {
                    for (int j = 0; j < ARRAY_SIZE(m_places); j++) {
                        if (m_places[j].m_state == CharSelectPlace::WAITING) {
                            int count = m_places[i].m_cpuPlaces.m_size;
                            if (count == 0 ||
                                m_places[m_places[i].m_cpuPlaces[count - 1]].m_state == CharSelectPlace::CPU_DONE) {
                                m_places[i].m_cpuPlaces.Add(j);
                                m_places[j].m_chooser = i;
                                SetPlaceState(j, CharSelectPlace::CHOOSING_CPU_CHARACTER);
                                break;
                            }
                        }
                    }
                }
                if (HasInput(m_input.m_pressed[i], CharSelectInput::CANCEL) && m_places[i].m_cpuPlaces.m_size == 0) {
                    CancelAll();
                }
                break;
            }
        }
    }
    return true;
}

// 0x80294934
bool SBCharSelectModule::Draw(float a_dt) {
    return true;
}

// 0x8029493C
bool SBCharSelectModule::Stop() {
    m_screen->RemoveAllWidgets();
    m_joinedCount = 0;
    m_doneCount = 0;
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        CharSelectPlace& place = m_places[i];
        place.m_skillTexts.Clear();
        place.m_portraits.Clear();
        place.m_spinner = 0;
        place.m_bubble = 0;
        place.m_cpuBubble = 0;
        place.m_state = CharSelectPlace::NOT_JOINED;
        place.m_frame = 0;
        place.m_number = 0;
        place.m_skillMenu = 0;
        place.unk18 = 0;
        place.m_prompt = 0;
        place.m_character = String::EmptyString();
        place.m_chooser = -1;
        place.m_cpuPlaces.Clear();
    }
    m_hud = 0;
    m_screen = 0;
    if (m_bubbleSound != 0) {
        StopBubbleSound();
        m_bubbleSound = 0;
    }
    m_isLoaded = false;
    return true;
}

// 0x80294A74
void ShowCharSelectModule(SBCharSelectModule* a_select, SBHUDisplayModule* a_hud) {
    if (a_select->m_hud != 0) {
        SBDisplayModule* oldHud = a_select->m_screen->m_displayModule;
        if (a_hud != oldHud) {
            oldHud->MoveLayout(a_select->m_screen->m_name, a_hud);
            a_select->m_hud = static_cast<SBHUDisplayModule*>(a_select->m_screen->m_displayModule);
        }
    } else {
        a_select->m_hud = a_hud;
    }
}

// 0x80294AD8
void SBCharSelectModule::OnSetUpdateEnabled(bool a_isEnabled) {
    if (m_screen != 0 && m_isLoaded) {
        m_phase = PHASE_BUSY;
        if (a_isEnabled && !m_isEnabled) {
            m_isEnabled = true;
        } else if (m_isEnabled) {
            m_isEnabled = false;
        }
        m_phase = PHASE_IDLE;
    }
}

// 0x80294B38
// Enters the screen (putting up its heading), or leaves it
void SBCharSelectModule::OnSetDrawEnabled(bool a_enter) {
    m_phase = PHASE_BUSY;
    if (a_enter) {
        ReadProfile();
        if (m_isSetFromProfile) {
            m_characterSelectNumPlayers = 0;
            bool isChooserSet = false;
            for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
                if (m_places[i].m_pad >= 0) {
                    m_places[i].m_state = CharSelectPlace::DONE;
                    if (!isChooserSet) {
                        m_chooser = i;
                        isChooserSet = true;
                    }
                    m_characterSelectNumPlayers++;
                } else {
                    m_places[i].m_state = CharSelectPlace::CPU_DONE;
                }
            }
            m_isSetFromProfile = false;
            GoToLevelSelect();
            return;
        }
        m_hud->SetActiveLayout(m_screen->m_name);
        if (g_input->m_masks[g_input->m_maskCount - 1] != CharSelectInput::PAD_LOCK) {
            g_input->PushMask(CharSelectInput::PAD_LOCK);
        }
        SBHUDisplayModule* hud = GetHUD();
        m_savedOverlayStyle = hud->m_overlay->m_overlayStyle;
        TextWidget* heading = hud->m_overlay->m_headingText;
        if (heading != 0) {
            m_savedHeading = *heading->GetTextId();
            heading->SetTextId(g_charSelectHeadingTextId);
            m_wasHeadingVisible = hud->m_overlay->m_isHeadingVisible;
            hud->m_overlay->SetHeadingVisible(true, 0.0f);
        }
        m_screen->m_visible = true;
        if (m_isDone) {
            hud->m_overlay->SetOverlayStyle(OT_CLEAR_ACCEPT);
        } else {
            hud->m_overlay->SetOverlayStyle(OT_BACK);
            StartBubbleSound();
            CancelAll();
        }
        m_isEntered = true;
    } else if (m_isEntered) {
        StopBubbleSound();
        m_screen->m_visible = false;
        GetHUD()->m_overlay->SetOverlayStyle(m_savedOverlayStyle);
        m_isEntered = false;
        if (g_input->m_masks[g_input->m_maskCount - 1] == CharSelectInput::PAD_LOCK) {
            g_input->PopMask(CharSelectInput::PAD_LOCK);
        }
    }
    m_phase = PHASE_IDLE;
}

// 0x80294E1C
void OnChooseEasy(void* a_data) {
    CharSelectPlace* place = static_cast<CharSelectPlace*>(a_data);
    if (place != 0) {
        place->m_skill = SKILL_EASY;
        place->m_isSkillChanged = true;
    }
}

// 0x80294E38
void OnChooseMedium(void* a_data) {
    CharSelectPlace* place = static_cast<CharSelectPlace*>(a_data);
    if (place != 0) {
        place->m_skill = SKILL_MEDIUM;
        place->m_isSkillChanged = true;
    }
}

// 0x80294E50
void OnChooseHard(void* a_data) {
    CharSelectPlace* place = static_cast<CharSelectPlace*>(a_data);
    if (place != 0) {
        place->m_skill = SKILL_HARD;
        place->m_isSkillChanged = true;
    }
}

// 0x80294E6C
void SBCharSelectModule::CancelAll() {
    PlayUISound("ui_cancel");
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        ResetSkillTexts(i, true);
        SetPlaceState(i, CharSelectPlace::NOT_JOINED);
        m_places[i].m_cpuPlaces.Clear();
    }
    GetHUD()->m_overlay->SetOverlayStyle(OT_BACK);
    m_isDone = false;
}

// 0x80294F2C
bool SBCharSelectModule::CreateFrame(int a_place) {
    String num;
    num.Format("%d", a_place);
    m_places[a_place].m_frame = AddNewWidget<TextureWidget>(m_screen, String(g_backgroundName + num));
    if (m_places[a_place].m_frame == 0) {
        return false;
    }
    float positionX = 0.26f;
    float anchor = 0.15f;
    const float* uv = s_topLeftUv;
    float positionY = positionX;
    switch (a_place) {
    case 3:
        positionX = 0.74f;
        uv = s_bottomRightUv;
        positionY = 0.75f;
        anchor = 0.85f;
        break;
    case 2:
        positionY = 0.75f;
        uv = s_bottomLeftUv;
        break;
    case 1:
        positionX = 0.74f;
        uv = s_topRightUv;
        anchor = 0.85f;
        break;
    case 0:
        break;
    }
    SetupImage(m_places[a_place].m_frame, g_squareTexture, s_fullUv, 4, false, 2, positionX, positionY, 256.0f, 200.0f);
    m_places[a_place].m_number = AddNewWidget<TextureWidget>(m_screen, String(g_numberName + num));
    if (m_places[a_place].m_number == 0) {
        return false;
    }
    SetupImage(m_places[a_place].m_number, g_playerNumberTexture, uv, 4, false, 2, 0.0f, 0.0f, 64.0f, 64.0f);
    m_places[a_place].m_number->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(m_places[a_place].m_number, anchor, 0.2f);
    m_places[a_place].m_number->SetWobble(0.9f, 1.0f, 0.8f + a_place / 10.0f, 0.0f);
    m_places[a_place].m_frame->AttachChild(m_places[a_place].m_number);
    return true;
}

// 0x8029521C
bool SBCharSelectModule::CreateCpuBubble(int a_place) {
    String num;
    num.Format("%d", a_place);
    m_places[a_place].m_cpuBubble = AddNewWidget<TextureWidget>(m_screen, String(g_selectedName + num));
    if (m_places[a_place].m_cpuBubble == 0) {
        return false;
    }
    SetupImage(m_places[a_place].m_cpuBubble, g_playerNumberTexture, s_fullUv, 4, false, 2, 0.0f, 0.0f, 156.0f, 156.0f);
    m_places[a_place].m_cpuBubble->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(m_places[a_place].m_cpuBubble, 0.5f, 0.4f);
    m_places[a_place].m_cpuBubble->SetVisible(false);
    m_places[a_place].m_frame->AttachChild(m_places[a_place].m_cpuBubble);
    return true;
}

// A little aside for SpongeBob in the places on the left. Inlined into SetPlaceState.
void SBCharSelectModule::ShowThought(int a_place, const char* a_character) {
    float offset = 0.0f;
    if (a_place == 0 || a_place == 2) {
        if (stricmp(a_character, GetCharacter(0)->m_name) == 0) {
            offset = 0.08f;
        }
    }
    SetWidgetAnchor(m_places[a_place].m_cpuBubble, 0.5f + offset, 0.4f);
    m_places[a_place].m_cpuBubble->SetVisible(true);
    m_places[a_place].m_cpuBubble->SetScale(0.3f, 0.3f, 0.0f, 3);
    m_places[a_place].m_cpuBubble->SetScale(1.0f, 1.0f, 0.25f, 3);
}

// 0x802953C8
// The character spinner with its portraits, and the thought bubble
bool SBCharSelectModule::CreateSpinner(int a_place) {
    String num;
    num.Format("%d", a_place);
    m_places[a_place].m_spinner = AddNewWidget<SpinnerWidget>(m_screen, String(g_spinnerName + num));
    if (m_places[a_place].m_spinner == 0) {
        return false;
    }
    m_places[a_place].m_spinner->SetPosition(0.0f, 0.0f, 0.0f, 3);
    m_places[a_place].m_spinner->m_justify = JT_MIDDLE_CENTER;
    m_places[a_place].m_spinner->m_useLayout = false;
    m_places[a_place].m_spinner->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(m_places[a_place].m_spinner, 0.5f, 0.55f);
    m_places[a_place].m_spinner->m_arrowPadding = 0.04f;
    m_places[a_place].m_frame->AttachChild(m_places[a_place].m_spinner);
    m_places[a_place].GetPortraits().Resize(GetCharacterCount());
    for (int character = 0; character < GetCharacterCount(); character++) {
        String key;
        key.Format("%d%d", a_place, character);
        m_places[a_place].GetPortraits()[character] =
            AddNewWidget<TextureWidget>(m_screen, String(g_characterName + key));
        if (m_places[a_place].GetPortraits()[character] == 0) {
            return false;
        }
        char texture[64];
        GetPortraitTexture(character, texture, false);
        SetupImage(m_places[a_place].GetPortraits()[character], texture, s_fullUv, 4, false, 2, 0.0f,
                   0.0f, 132.0f, 132.0f);
        m_places[a_place].GetPortraits()[character]->SetPosRelativeToParent(true, true);
        SetWidgetAnchor(m_places[a_place].GetPortraits()[character], 0.5f, 0.5f);
        m_places[a_place].GetPortraits()[character]->SetWobble(0.9f, 1.0f, 0.8f + a_place / 10.0f, 0.0f);
        m_places[a_place].m_spinner->AddWidget(m_places[a_place].GetPortraits()[character]);
        m_places[a_place].m_spinner->AttachChild(m_places[a_place].GetPortraits()[character]);
    }
    m_places[a_place].m_spinner->SetSpinnerIndex(0, true);
    m_places[a_place].m_spinner->SetVisible(false);
    num.Format("_bubble%d", a_place);
    m_places[a_place].m_bubble = AddNewWidget<TextureWidget>(m_screen, String(g_characterName + num));
    if (m_places[a_place].m_bubble == 0) {
        return false;
    }
    SetupImage(m_places[a_place].m_bubble, g_bubbleTexture, s_fullUv, 4, false, 2, 0.0f, 0.0f, 156.0f, 156.0f);
    m_places[a_place].m_bubble->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(m_places[a_place].m_bubble, 0.5f, 0.5f);
    m_places[a_place].m_bubble->SetWobble(0.9f, 1.0f, 0.8f + a_place / 10.0f, 0.0f);
    m_places[a_place].m_frame->AttachChild(m_places[a_place].m_bubble);
    return true;
}

// 0x80295944
bool SBCharSelectModule::CreateSkillMenu(int a_place) {
    String num;
    num.Format("%d", a_place);
    m_places[a_place].m_skillMenu = AddNewWidget<MenuTreeWidget>(m_screen, String(g_skillName + num));
    if (m_places[a_place].m_skillMenu == 0) {
        return false;
    }
    TextWidget* easy = AddNewWidget<TextWidget>(m_screen, String(g_easyMenuName + num));
    TextWidget* medium = AddNewWidget<TextWidget>(m_screen, String(g_mediumMenuName + num));
    TextWidget* hard = AddNewWidget<TextWidget>(m_screen, String(g_hardMenuName + num));
    if (easy == 0 || medium == 0 || hard == 0) {
        return false;
    }
    easy->SetFont(g_optionsFont);
    easy->SetCharSpacing(1);
    easy->SetTextId(g_ownEasyTextId);
    easy->m_justify = JT_MIDDLE_CENTER;
    easy->m_useLayout = false;
    easy->SetPosition(0.0f, 0.0f, 0.0f, 3);
    easy->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(easy, 0.2f, 0.85f);
    medium->SetFont(g_optionsFont);
    medium->SetCharSpacing(1);
    medium->SetTextId(g_ownMediumTextId);
    medium->m_justify = JT_MIDDLE_CENTER;
    medium->m_useLayout = false;
    medium->SetPosition(0.0f, 0.0f, 0.0f, 3);
    medium->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(medium, 0.5f, 0.85f);
    hard->SetFont(g_optionsFont);
    hard->SetCharSpacing(1);
    hard->SetTextId(g_ownHardTextId);
    hard->m_justify = JT_MIDDLE_CENTER;
    hard->m_useLayout = false;
    hard->SetPosition(0.0f, 0.0f, 0.0f, 3);
    hard->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(hard, 0.8f, 0.85f);
    m_places[a_place].m_frame->AttachChild(easy);
    m_places[a_place].m_frame->AttachChild(medium);
    m_places[a_place].m_frame->AttachChild(hard);
    m_places[a_place].m_skillMenu->FindOrAddState(easy);
    m_places[a_place].m_skillMenu->FindOrAddState(medium);
    m_places[a_place].m_skillMenu->FindOrAddState(hard);
    m_places[a_place].m_skillMenu->SetOnEnter(easy, MenuCallback(DefaultOnWidgetFocus, easy));
    m_places[a_place].m_skillMenu->SetOnLeave(easy, MenuCallback(DefaultOnWidgetLoseFocus, easy));
    m_places[a_place].m_skillMenu->SetOnConfirm(easy, MenuCallback(OnChooseEasy, &m_places[a_place]));
    m_places[a_place].m_skillMenu->SetOnEnter(medium, MenuCallback(DefaultOnWidgetFocus, medium));
    m_places[a_place].m_skillMenu->SetOnLeave(medium, MenuCallback(DefaultOnWidgetLoseFocus, medium));
    m_places[a_place].m_skillMenu->SetOnConfirm(medium, MenuCallback(OnChooseMedium, &m_places[a_place]));
    m_places[a_place].m_skillMenu->SetOnEnter(hard, MenuCallback(DefaultOnWidgetFocus, hard));
    m_places[a_place].m_skillMenu->SetOnLeave(hard, MenuCallback(DefaultOnWidgetLoseFocus, hard));
    m_places[a_place].m_skillMenu->SetOnConfirm(hard, MenuCallback(OnChooseHard, &m_places[a_place]));
    m_places[a_place].m_skillMenu->SetBranch(easy, 1, medium);
    m_places[a_place].m_skillMenu->SetBranch(easy, 0, hard);
    m_places[a_place].m_skillMenu->SetBranch(medium, 1, hard);
    m_places[a_place].m_skillMenu->SetBranch(medium, 0, easy);
    m_places[a_place].m_skillMenu->SetBranch(hard, 1, easy);
    m_places[a_place].m_skillMenu->SetBranch(hard, 0, medium);
    m_places[a_place].m_skillMenu->CallAllOnLeave();
    m_places[a_place].m_skillMenu->GoTo(medium);
    Array<Widget*>& texts = m_places[a_place].m_skillTexts;
    texts.Add(easy);
    texts.Add(medium);
    texts.Add(hard);
    ShowSkillTexts(a_place, false);
    return true;
}

// 0x802960BC
void SBCharSelectModule::ShowPickedSkill(int a_place) {
    String num;
    num.Format("%d", a_place);
    Widget* unpicked1;
    Widget* unpicked2;
    Widget* picked;
    switch (m_places[a_place].m_skill) {
    case SKILL_EASY:
        unpicked1 = m_screen->GetWidget(String(g_mediumMenuName + num));
        unpicked2 = m_screen->GetWidget(String(g_hardMenuName + num));
        picked = m_screen->GetWidget(String(g_easyMenuName + num));
        break;
    case SKILL_MEDIUM:
        unpicked1 = m_screen->GetWidget(String(g_easyMenuName + num));
        unpicked2 = m_screen->GetWidget(String(g_hardMenuName + num));
        picked = m_screen->GetWidget(String(g_mediumMenuName + num));
        break;
    case SKILL_HARD:
    default:
        unpicked1 = m_screen->GetWidget(String(g_easyMenuName + num));
        unpicked2 = m_screen->GetWidget(String(g_mediumMenuName + num));
        picked = m_screen->GetWidget(String(g_hardMenuName + num));
        break;
    }
    unpicked1->SetVisible(false);
    unpicked2->SetVisible(false);
    picked->StopRock(0.0f);
    picked->SetScale(1.3f, 1.3f, 0.0f, 3);
    picked->SetWobble(1.0f, 1.5f, 0.25f, 0.0f);
    picked->StopWobble(0.25f);
    SetWidgetAnchor(picked, 0.5f, 0.85f);
}

// 0x80296474
void SBCharSelectModule::ResetSkillTexts(int a_place, bool a_isOwn) {
    String num;
    num.Format("%d", a_place);
    TextWidget* text =
        static_cast<TextWidget*>(m_screen->GetWidget(String(g_easyMenuName + num)));
    SetWidgetAnchor(text, 0.2f, 0.85f);
    text->SetVisible(true);
    text->SetScale(1.0f, 1.0f, 0.0f, 3);
    text->SetTextId(a_isOwn ? g_ownEasyTextId : g_cpuEasyTextId);
    text = static_cast<TextWidget*>(m_screen->GetWidget(String(g_mediumMenuName + num)));
    SetWidgetAnchor(text, 0.5f, 0.85f);
    text->SetVisible(true);
    text->SetScale(1.0f, 1.0f, 0.0f, 3);
    m_places[a_place].m_skillMenu->GoTo(text->m_name);
    text->SetTextId(a_isOwn ? g_ownMediumTextId : g_cpuMediumTextId);
    text = static_cast<TextWidget*>(m_screen->GetWidget(String(g_hardMenuName + num)));
    SetWidgetAnchor(text, 0.8f, 0.85f);
    text->SetVisible(true);
    text->SetScale(1.0f, 1.0f, 0.0f, 3);
    text->SetTextId(a_isOwn ? g_ownHardTextId : g_cpuHardTextId);
}

// 0x8029675C
bool SBCharSelectModule::CreatePrompt(int a_place) {
    String num;
    num.Format("%d", a_place);
    m_places[a_place].m_prompt = AddNewWidget<TextWidget>(m_screen, String(g_promptName + num));
    if (m_places[a_place].m_prompt == 0) {
        return false;
    }
    m_places[a_place].m_prompt->SetFont(g_promptFont);
    m_places[a_place].m_prompt->m_style = 4;
    SetLineSpacing(m_places[a_place].m_prompt, 0.1f);
    m_places[a_place].m_prompt->SetTextId(g_joinPromptTextId);
    m_places[a_place].m_prompt->m_justify = JT_MIDDLE_CENTER;
    m_places[a_place].m_prompt->m_useLayout = false;
    m_places[a_place].m_prompt->SetPosition(0.0f, 0.0f, 0.0f, 3);
    m_places[a_place].m_prompt->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(m_places[a_place].m_prompt, 0.5f, 0.5f);
    SetWidgetColor(m_places[a_place].m_prompt, 255, 255, 255, 0);
    m_places[a_place].m_frame->AttachChild(m_places[a_place].m_prompt);
    return true;
}

// 0x80296988
void SBCharSelectModule::ShowSkillTexts(int a_place, bool a_show) {
    for (unsigned int j = 0; j < m_places[a_place].m_skillTexts.m_size; j++) {
        m_places[a_place].m_skillTexts.m_data[j]->SetVisible(a_show);
    }
}

// Gives a place's bubble its picture and fades it
static inline void SetBubble(CharSelectPlace& a_place, const char* a_texture, float a_from,
                             float a_to)
{
    a_place.m_bubble->SetTexture(a_texture);
    a_place.m_bubble->SetAlpha(a_from, a_to);
}

// Gives the computer's bubble a character's picture
static inline void SetCpuCharacter(SBCharSelectModule* a_screen, CharSelectPlace& a_place,
                                   const char* a_character)
{
    char texture[64];
    a_screen->GetPortraitTextureByName(a_character, texture, true);
    a_place.m_cpuBubble->SetTexture(texture);
}

// 0x80296A0C
void SBCharSelectModule::SetPlaceState(int a_place, int a_state) {
    bool allDone = false;
    switch (a_state) {
    case CharSelectPlace::NOT_JOINED:
        m_isEveryoneDone = false;
        m_joinedCount = 0;
        m_doneCount = 0;
        m_places[a_place].m_character = String::s_emptyChars;
        m_places[a_place].m_frame->SetTexture(g_squareTexture);
        m_places[a_place].m_spinner->SetSpinnerIndex(0, true);
        ShowSkillTexts(a_place, false);
        m_places[a_place].m_cpuBubble->SetVisible(false);
        m_places[a_place].m_cpuBubble->SetScale(0.3f, 0.3f, 0.0f, 3);
        m_places[a_place].m_cpuBubble->SetScale(1.0f, 1.0f, 0.25f, 3);
        m_places[a_place].m_spinner->SetVisible(true);
        SetBubble(m_places[a_place], g_bubbleTexture, 1.0f, 0.0f);
        m_places[a_place].m_spinner->SetVisible(false);
        m_places[a_place].m_bubble->SetVisible(false);
        m_places[a_place].m_pad = -1;
        m_places[a_place].m_prompt->SetTextId(g_joinPromptTextId);
        m_places[a_place].m_prompt->SetVisible(true);
        break;
    case CharSelectPlace::CHOOSING_CHARACTER: {
        m_places[a_place].m_spinner->SetVisible(false);
        int character = NextFreeCharacter(a_place, false);
        char name[64];
        GetCharacterName(character, name);
        m_places[a_place].m_character = name;
        m_places[a_place].m_spinner->SetSpinnerIndex(character, true);
        m_joinedCount++;
        m_places[a_place].m_prompt->SetVisible(false);
        m_places[a_place].m_spinner->SetVisible(true);
        m_places[a_place].m_bubble->SetVisible(true);
        m_places[a_place].m_pad = a_place;
        GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_CLEAR_ACCEPT);
        break;
    }
    case CharSelectPlace::CHOOSING_SKILL:
    case CharSelectPlace::CHOOSING_CPU_SKILL: {
        if (a_state == CharSelectPlace::CHOOSING_CPU_SKILL) {
            ResetSkillTexts(a_place, false);
        } else {
            ResetSkillTexts(a_place, true);
        }
        ShowSkillTexts(a_place, true);
        char prompt[32];
        GetPromptSound(m_places[a_place].m_character.CStr(), prompt);
        PlaySound(prompt, false, false, 0.0f);
        const char* characterName = m_places[a_place].m_character.CStr();
        SetCpuCharacter(this, m_places[a_place], characterName);
        ShowThought(a_place, characterName);
        m_places[a_place].m_spinner->SetVisible(false);
        SetBubble(m_places[a_place], g_bubblePopTexture, 0.0f, 0.5f);
        break;
    }
    case CharSelectPlace::DONE:
    case CharSelectPlace::CPU_DONE:
        m_places[a_place].m_skillMenu->Confirm();
        if (a_state == CharSelectPlace::CPU_DONE) {
            m_places[a_place].m_frame->SetTexture(g_cpuSquareTexture);
        } else {
            m_places[a_place].m_frame->SetTexture(g_selectedSquareTexture);
        }
        m_doneCount++;
        if (m_joinedCount == m_characterSelectNumPlayers && m_doneCount >= m_joinedCount) {
            m_isEveryoneDone = true;
            SetRemainingPlacesWaiting();
            allDone = true;
        }
        if (m_doneCount == ARRAY_SIZE(m_places)) {
            GetHUD()->m_overlay->SetOverlayStyle(OT_CLEAR_ACCEPT);
        } else {
            GetHUD()->m_overlay->SetOverlayStyle(OT_CLEAR);
        }
        break;
    case CharSelectPlace::CHOOSING_CPU_CHARACTER: {
        m_places[a_place].m_spinner->SetVisible(false);
        int character = NextFreeCharacter(a_place, false);
        char name[64];
        GetCharacterName(character, name);
        m_places[a_place].m_character = name;
        m_places[a_place].m_spinner->SetSpinnerIndex(character, true);
        m_places[a_place].m_prompt->SetVisible(false);
        m_places[a_place].m_spinner->SetVisible(true);
        m_places[a_place].m_bubble->SetVisible(true);
        m_places[a_place].m_pad = -1;
        GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_CLEAR_ACCEPT);
        break;
    }
    case CharSelectPlace::WAITING:
        m_places[a_place].m_prompt->SetTextId(g_waitPromptTextId);
        break;
    }
    m_places[a_place].m_state = a_state;
    if (allDone) {
        UpdateChooserPrompts();
    }
}

// 0x802970BC
void SBCharSelectModule::SetEmptyPlacesWaiting() {
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        if (m_places[i].m_state == CharSelectPlace::NOT_JOINED) {
            SetPlaceState(i, CharSelectPlace::WAITING);
        }
    }
}

// 0x80297128
void SBCharSelectModule::SetRemainingPlacesWaiting() {
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        if (m_places[i].m_state == CharSelectPlace::NOT_JOINED) {
            SetPlaceState(i, CharSelectPlace::WAITING);
        }
    }
}

// Nobody chooses if no player has joined
inline void SBCharSelectModule::PickChooser() {
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        if (m_places[i].m_state == CharSelectPlace::CHOOSING_CHARACTER ||
            m_places[i].m_state == CharSelectPlace::CHOOSING_SKILL ||
            m_places[i].m_state == CharSelectPlace::DONE) {
            m_chooser = i;
            return;
        }
    }
    m_chooser = -1;
}

// 0x80297194
void SBCharSelectModule::UpdateChooserPrompts() {
    PickChooser();
    int chooser = GetChooser();
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        if (m_places[i].m_state == CharSelectPlace::WAITING) {
            switch (chooser) {
            case 3:
                m_places[i].m_prompt->SetTextId(g_chooser4TextId);
                break;
            case 2:
                m_places[i].m_prompt->SetTextId(g_chooser3TextId);
                break;
            case 1:
                m_places[i].m_prompt->SetTextId(g_chooser2TextId);
                break;
            case 0:
            default:
                m_places[i].m_prompt->SetTextId(g_chooser1TextId);
                break;
            }
        }
    }
}

// 0x80297388
void SBCharSelectModule::ReadProfile() {
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        m_places[i].m_pad = g_gameData->GetProfile()->GetPlayer(i)->m_padIndex;
        m_places[i].m_character = g_gameData->GetProfile()->GetPlayer(i)->m_name;
        PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
        if (player->m_skill < 0.5f) {
            m_places[i].m_skill = SKILL_EASY;
        } else if (player->m_skill > 0.5f) {
            m_places[i].m_skill = SKILL_HARD;
        } else {
            m_places[i].m_skill = SKILL_MEDIUM;
        }
    }
}

// The profile keeps a skill as 0, 0.5 or 1
static inline void SetPlayerSkill(PlayerRecord* a_player, float a_skill) {
    a_player->m_skill = a_skill;
}

// 0x802974F0
void SBCharSelectModule::WriteProfile() {
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        CharSelectPlace& place = m_places[i];
        g_gameData->GetProfile()->GetPlayer(i)->m_padIndex = place.m_pad;
        g_gameData->GetProfile()->GetPlayer(i)->SetName(place.m_character.CStr());
        switch (place.m_skill) {
        case SKILL_EASY:
            SetPlayerSkill(g_gameData->GetProfile()->GetPlayer(i), 0.0f);
            break;
        case SKILL_HARD:
            SetPlayerSkill(g_gameData->GetProfile()->GetPlayer(i), 1.0f);
            break;
        case SKILL_MEDIUM:
        default:
            SetPlayerSkill(g_gameData->GetProfile()->GetPlayer(i), 0.5f);
            break;
        }
    }
}

// 0x802976DC
void SBCharSelectModule::GoToLevelSelect() {
    StopBubbleSound();
    WriteProfile();
    SaveGame();
    unk209 = false;
    ModuleList* systems = GetScreen(g_activeScreen);
    if (systems != 0) {
        SBLevelSelectModule* select =
            reinterpret_cast<SBLevelSelectModule*>(systems->GetModule("LevelSelectModule"));
        if (select != 0) {
            select->ShowLevelSelectModule(m_hud);
            m_phase = PHASE_TO_LEVEL_SELECT;
        }
    }
}

// 0x8029791C
void SBCharSelectModule::SetupImage(TextureWidget* a_widget, const char* a_texture,
                                    const float* a_uv, int a_justify, bool a_useLayout,
                                    int a_addressMode, float a_positionX, float a_positionY,
                                    float a_width, float a_height) {
    a_widget->SetTexture(a_texture);
    a_widget->SetPosition(a_positionX, a_positionY, 0.0f, 3);
    a_widget->SetDimensions(a_width, a_height);
    a_widget->m_justify = a_justify;
    a_widget->SetTextureUV(a_uv[0], a_uv[1], a_uv[2], a_uv[3], 0.0f, 3);
    a_widget->m_useLayout = a_useLayout;
    a_widget->m_addressMode = a_addressMode;
}

// 0x80297A1C
void SBCharSelectModule::GetPortraitTextureByName(const char* a_name, char* a_texture, bool a_isOut) {
    if (stricmp(a_name, GetCharacter(0)->m_name) == 0) {
        GetPortraitTexture(0, a_texture, a_isOut);
    } else if (stricmp(a_name, GetCharacter(1)->m_name) == 0) {
        GetPortraitTexture(1, a_texture, a_isOut);
    } else if (stricmp(a_name, GetCharacter(2)->m_name) == 0) {
        GetPortraitTexture(2, a_texture, a_isOut);
    } else if (stricmp(a_name, GetCharacter(3)->m_name) == 0) {
        GetPortraitTexture(3, a_texture, a_isOut);
    } else if (stricmp(a_name, GetCharacter(4)->m_name) == 0) {
        GetPortraitTexture(4, a_texture, a_isOut);
    } else if (stricmp(a_name, GetCharacter(5)->m_name) == 0) {
        GetPortraitTexture(5, a_texture, a_isOut);
    } else {
        GetPortraitTexture(0, a_texture, a_isOut);
    }
}

// 0x80297BB4
void SBCharSelectModule::GetPromptSound(const char* a_name, char* a_sound) {
    if (stricmp(a_name, GetCharacter(0)->m_name) == 0) {
        strcpy(a_sound, GetCharacter(0)->m_cssTexture);
    } else if (stricmp(a_name, GetCharacter(1)->m_name) == 0) {
        strcpy(a_sound, GetCharacter(1)->m_cssTexture);
    } else if (stricmp(a_name, GetCharacter(2)->m_name) == 0) {
        strcpy(a_sound, GetCharacter(2)->m_cssTexture);
    } else if (stricmp(a_name, GetCharacter(3)->m_name) == 0) {
        strcpy(a_sound, GetCharacter(3)->m_cssTexture);
    } else if (stricmp(a_name, GetCharacter(4)->m_name) == 0) {
        strcpy(a_sound, GetCharacter(4)->m_cssTexture);
    } else if (stricmp(a_name, GetCharacter(5)->m_name) == 0) {
        strcpy(a_sound, GetCharacter(5)->m_cssTexture);
    } else {
        strcpy(a_sound, GetCharacter(0)->m_cssTexture);
    }
}

// 0x80297D50
void SBCharSelectModule::GetCharacterName(int a_character, char* a_name) {
    switch (a_character) {
    case 0:
        strcpy(a_name, GetCharacter(0)->m_name);
        break;
    case 1:
        strcpy(a_name, GetCharacter(1)->m_name);
        break;
    case 2:
        strcpy(a_name, GetCharacter(2)->m_name);
        break;
    case 3:
        strcpy(a_name, GetCharacter(3)->m_name);
        break;
    case 4:
        strcpy(a_name, GetCharacter(4)->m_name);
        break;
    default:
        strcpy(a_name, GetCharacter(5)->m_name);
        break;
    }
}

// 0x80297E30
void SBCharSelectModule::GetPortraitTexture(int a_character, char* a_texture, bool a_isOut) {
    String name;
    String suffix(g_inSuffix);
    if (a_isOut) {
        suffix.Format("%s", g_outSuffix);
    }
    switch (a_character) {
    case 0:
        name.Format("%s%s", g_spongebobTexture, suffix.CStr());
        break;
    case 1:
        name.Format("%s%s", g_squidwardTexture, suffix.CStr());
        break;
    case 2:
        name.Format("%s%s", g_sandyTexture, suffix.CStr());
        break;
    case 3:
        name.Format("%s%s", g_planktonTexture, suffix.CStr());
        break;
    case 4:
        name.Format("%s%s", g_patrickTexture, suffix.CStr());
        break;
    default:
        name.Format("%s%s", g_krabsTexture, suffix.CStr());
        break;
    }
    strcpy(a_texture, name.CStr());
}

// The number of the character with a name (-1 if none)
static inline int FindCharacterIndex(const char* a_name) {
    if (stricmp(a_name, GetCharacter(0)->m_name) == 0) {
        return 0;
    }
    if (stricmp(a_name, GetCharacter(1)->m_name) == 0) {
        return 1;
    }
    if (stricmp(a_name, GetCharacter(2)->m_name) == 0) {
        return 2;
    }
    if (stricmp(a_name, GetCharacter(3)->m_name) == 0) {
        return 3;
    }
    if (stricmp(a_name, GetCharacter(4)->m_name) == 0) {
        return 4;
    }
    if (stricmp(a_name, GetCharacter(5)->m_name) == 0) {
        return 5;
    }
    return -1;
}

// 0x80297FD8
int SBCharSelectModule::NextFreeCharacter(int a_place, bool a_isBackward) {
    int character = FindCharacterIndex(m_places[a_place].m_character.CStr());
    while (true) {
        if (a_isBackward) {
            character--;
            if (character < 0) {
                character = GetCharacterCount() - 1;
            }
        } else {
            character++;
            character %= GetCharacterCount();
        }
        bool taken = false;
        for (int j = 0; j < ARRAY_SIZE(m_places); j++) {
            if (j != a_place && character == FindCharacterIndex(m_places[j].m_character.CStr())) {
                taken = true;
                break;
            }
        }
        if (!taken) {
            return character;
        }
    }
}

// 0x80298248
void SBCharSelectModule::StartBubbleSound() {
    World* world = g_world;
    if (world != 0) {
        m_bubbleSound = world->m_sounds->PlaySound(g_bubbleSoundName, false, 0.0f);
        if (m_bubbleSound != 0) {
            m_bubbleSound->SetCallback(ClearSoundCallback, &m_bubbleSound);
        }
    }
}

// 0x802982D4
void SBCharSelectModule::StopBubbleSound() {
    if (g_world != 0 && m_bubbleSound != 0) {
        m_bubbleSound->SetCallback(0, 0);
        m_bubbleSound->Stop(0.0f, false);
        m_bubbleSound = 0;
    }
}

// 0x80298338
void SBCharSelectModule::PlaySound(const char* a_name, bool a_restore, bool a_pauseMusic, float a_time) {
    if (g_world != 0) {
        static_cast<SBLevel*>(g_world)->PlaySound(a_time, a_name, a_restore, a_pauseMusic);
    }
}

// Takes the value if it's further from the centre than the one already there
static inline void TakeStick(float& a_out, float a_value) {
    if (a_value >= 0.0f) {
        if (a_value > a_out) {
            a_out = a_value;
        }
    } else if (a_value < 0.0f) {
        if (a_value < a_out) {
            a_out = a_value;
        }
    }
}

// Whether an action's button was pressed this frame (through the pad's button map)
static inline unsigned char WasActionPressed(const Gamepad* a_pad, unsigned char a_action) {
    unsigned int bit = 1 << MapButton(a_pad, a_action);
    bool pressed = (a_pad->m_buttons & bit) != 0;
    if (pressed) {
        pressed = (a_pad->m_prevButtons & bit) == 0;
    }
    return pressed;
}

// 0x80298364
// Nothing happens while the camera is fading
bool CharSelectInput::Read(float a_dt, int a_pad) {
    float stickX = 0.0f;
    m_pressed[a_pad] = 0;
    bool confirm = false;
    bool cancel = false;
    float stickY = 0.0f;
    bool fading = false;
    if (g_viewportManager->m_current != 0) {
        Camera* camera = g_viewportManager->m_current->GetCamera();
        if (camera != 0) {
            fading = camera->GetMode()->m_blend < 1.0f;
        }
    }
    if (!fading) {
        Gamepad* pad = g_input->GetPad(a_pad, m_padMask);
        if (pad != 0) {
            float axisX = pad->GetAxis(0) / 127.0f;
            float axisY = pad->GetAxis(1) / 127.0f;
            TakeStick(stickY, axisY);
            TakeStick(stickX, axisX);
            confirm = WasActionPressed(pad, MENU_SELECT);
            cancel = WasActionPressed(pad, MENU_BACK);
            if (IsNewlyPressed(pad, 1 << GAMEPAD_START)) {
                m_pressed[a_pad] |= START;
            }
        }
        switch (m_stickHeld[a_pad]) {
        case STICK_CENTRE:
            if (stickY <= -0.2f) {
                m_pressed[a_pad] |= UP;
                m_stickHeld[a_pad] = STICK_UP;
                m_holdTime[a_pad] = 0.0f;
            } else if (stickY >= 0.2f) {
                m_pressed[a_pad] |= DOWN;
                m_stickHeld[a_pad] = STICK_DOWN;
                m_holdTime[a_pad] = 0.0f;
            }
            if (stickX <= -0.2f) {
                m_pressed[a_pad] |= LEFT;
                m_stickHeld[a_pad] = STICK_LEFT;
                m_holdTime[a_pad] = 0.0f;
            } else if (stickX >= 0.2f) {
                m_pressed[a_pad] |= RIGHT;
                m_stickHeld[a_pad] = STICK_RIGHT;
                m_holdTime[a_pad] = 0.0f;
            } else if (confirm) {
                m_pressed[a_pad] |= CONFIRM;
            } else if (cancel) {
                m_pressed[a_pad] |= CANCEL;
            }
            break;
        case STICK_UP:
            if (stickY <= -0.2f) {
#if QUICK_MENU_SCROLLING
                if (IsMenuRepeatDue(m_holdTime[a_pad], a_dt)) {
                    m_pressed[a_pad] |= UP;
                }
#else
                if ((m_holdTime[a_pad] += a_dt) >= 0.25f) {
                    m_pressed[a_pad] |= UP;
                    m_holdTime[a_pad] = 0.0f;
                }
#endif
            } else {
                m_stickHeld[a_pad] = STICK_CENTRE;
            }
            break;
        case STICK_DOWN:
            if (stickY >= 0.2f) {
#if QUICK_MENU_SCROLLING
                if (IsMenuRepeatDue(m_holdTime[a_pad], a_dt)) {
                    m_pressed[a_pad] |= DOWN;
                }
#else
                if ((m_holdTime[a_pad] += a_dt) >= 0.25f) {
                    m_pressed[a_pad] |= DOWN;
                    m_holdTime[a_pad] = 0.0f;
                }
#endif
            } else {
                m_stickHeld[a_pad] = STICK_CENTRE;
            }
            break;
        case STICK_LEFT:
            if (stickX <= -0.2f) {
#if QUICK_MENU_SCROLLING
                if (IsMenuRepeatDue(m_holdTime[a_pad], a_dt)) {
                    m_pressed[a_pad] |= LEFT;
                }
#else
                if ((m_holdTime[a_pad] += a_dt) >= 0.25f) {
                    m_pressed[a_pad] |= LEFT;
                    m_holdTime[a_pad] = 0.0f;
                }
#endif
            } else {
                m_stickHeld[a_pad] = STICK_CENTRE;
            }
            break;
        case STICK_RIGHT:
            if (stickX >= 0.2f) {
#if QUICK_MENU_SCROLLING
                if (IsMenuRepeatDue(m_holdTime[a_pad], a_dt)) {
                    m_pressed[a_pad] |= RIGHT;
                }
#else
                if ((m_holdTime[a_pad] += a_dt) >= 0.25f) {
                    m_pressed[a_pad] |= RIGHT;
                    m_holdTime[a_pad] = 0.0f;
                }
#endif
            } else {
                m_stickHeld[a_pad] = STICK_CENTRE;
            }
            break;
        }
    }
    return true;
}

// 0x80298880
void SBCharSelectModule::Leave() {
    m_isEveryoneDone = false;
#if E3_DEMO_MODE
    // the menu script goes back to the title on this
    Send("timeoutToTitle");
#else
    Send("fail");
#endif
    unk209 = true;
    m_phase = PHASE_LEFT;
    static_cast<FrontEndScreen*>(m_list)->SetState(3);
}
