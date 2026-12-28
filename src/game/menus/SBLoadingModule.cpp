// The file name is real (from a comment in the game's scripts).
// The loading screen module, which loads a minigame's resources behind a screen, with tips, a
// rehearsal menu and a continue prompt, and the game's system that runs it next to the HUD.
// SBLoadingModule is a real name; the other names are made up, and unknown things keep their
// address names.

#include "engine/macros.h"
#include "game/menus/SBLoadingModule.h"
#include "engine/objects/GameObject.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/system/SBGameGroup.h"
#include "game/system/SBGameScreen.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/system/GameMain.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "game/system/SBLevel.h"
#include "game/system/SBGame.h"
#include "game/UnlockIds.h"
#include "engine/text/FontCache.h"
#include "engine/system/GameLoop.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "engine/text/StringTable.h"
#include "engine/world/Zone.h"
#include "engine/text/TextRenderer.h"
#include "game/rendering/Viewport.h"
#include "gmCallScript.h"

extern "C" {
RwCamera* RwCameraClear(RwCamera* a_camera, RwRGBA* a_color, int a_clearMode);
RwCamera* RwCameraShowRaster(RwCamera* a_camera, void* a_device, unsigned int a_flags);
}

extern RwCamera* g_rwCamera;             // GameLoop.cpp
extern void (*g_fontLoadCallback)();             // TextWidget.cpp
extern const char* g_blackTextureName;           // SBInGamePauseModule.cpp
extern const float g_menuBackgroundAlpha;     // SBInGamePauseModule.cpp
extern const float g_menuBackgroundFadeTime;  // SBInGamePauseModule.cpp

bool LoadBootScript();  // World.cpp
bool IsLoadingResources();  // ResourceSystem.cpp

inline void DrawLoadingFrame();
void OnChooseRehearsal(void* a_data);
void OnChooseNormal(void* a_data);

bool g_skipRehearsalMenu;
void* g_bootLoadingMemory;
const char* g_rehearsalTextIds[2] = {"999-216", "999-217"};
int g_loadingScreenId = -1;

// The names of the screen's panes and of its layout
static const char s_paneName[] = "SBLoadingPane";
static const char s_layoutNameLoading[] = "SBLoadingScreenLayout";

// The loading screen's fonts
static const char s_fontNames[3][0x40] = {"sbloading.fon", "sbloadingheader.fon", "sbpausemenu.fon"};

// The boot loading screen's texture, strings and font
static const char s_bootTextureName[] = "tex_hud_loadquarter";
static const char s_bootStringFile[] = "boot.str";
static const char s_bootFontName[] = "sbloadingheader.fon";

// The rehearsal menu's names, textures and font
static const char s_rehearsalLayoutName[] = "RehearsalMenu";
static const char s_blackTextureName[] = "tex_hud_black";
static const char s_waterTextureName[] = "tx1_hud_watersquare";
static const char s_rehearsalFontName[] = "sbpausemenu.fon";
static const char s_backgroundTextureName[] = "tex_fe_blacksolid";
static const char s_emptyName[] = "";

// The kind of screen for some minigames
struct LoadingScreenType {
    /* 0x00 */ const char* m_name;
    /* 0x04 */ int m_type;
};
static const LoadingScreenType s_screenTypes[24] = {
    {"mg_0001", 0}, {"mg_0018", 0}, {"mg_0043", 0}, {"mg_0005", 1}, {"mg_0035", 1},
    {"mg_0026", 1}, {"mg_0027", 2}, {"mg_0032", 2}, {"mg_0028", 2}, {"mg_0013", 3},
    {"mg_0033", 3}, {"mg_0036", 3}, {"mg_0002", 4}, {"mg_0017", 4}, {"mg_0004", 4},
    {"mg_0019", 5}, {"mg_0044", 5}, {"mg_0015", 5}, {"mg_0045", 6}, {"mg_0012", 6},
    {"mg_0042", 6}, {"mg_0011", 7}, {"mg_0006", 7}, {"mg_0010", 7},
};

// The kind of screen for a minigame (-1 if it has none of its own)
inline int GetLoadingScreenType(const char* a_levelName) {
    for (unsigned int i = 0; i < ARRAY_SIZEU(s_screenTypes); i++) {
        if (stricmp(s_screenTypes[i].m_name, a_levelName) == 0) {
            return s_screenTypes[i].m_type;
        }
    }
    return -1;
}

// 0x801F8B5C
SBLoadingModule::SBLoadingModule()
    : m_mode(MODE_STARTING), m_fadeColor(0.0f, 0.0f, 0.0f, 0.0f), m_fadeOutColor(0.0f, 0.0f, 0.0f, 1.0f),
      m_isLoadFailed(false), m_isLoadingScreenFinished(false), m_isFinishing(false), m_resourceCount(0),
      m_teamConfiguration(0), m_screenType(-1), m_isSkipped(false), m_rehearsalMenu(0), m_menuTree(0),
      m_isRehearsal(false), m_isScreenMade(false), m_isScreenShown(false), m_isMenuShown(false),
      m_isChosen(false), m_isRewardsLevel(false), m_isMoviePlayerLevel(false), m_isFrontEnd(false),
      m_tip(-1), m_tipCount(0) {
    m_isFontLoaded[0] = false;
    m_isFontLoaded[1] = false;
    m_isFontLoaded[2] = false;
    m_minigameNumber = -1;
    m_screenId = -1;
    m_isDeletedWhenDone = false;
    unk8D = false;
    unk8C = false;
    m_sound = 0;
    m_soundName.Empty();
    m_phase = PHASE_FADE_IN_WAIT;
}

// 0x801F8D74
// Frees the strings and fonts it loaded
SBLoadingModule::~SBLoadingModule() {
    if (m_stringFile.Length() != 0) {
        UnloadStringTable(m_stringFile.CStr());
        m_stringFile.Empty();
    }
    for (unsigned int i = 0; i < ARRAY_SIZEU(s_fontNames); i++) {
        if (m_isFontLoaded[i]) {
            UnloadFont(s_fontNames[i]);
        }
    }
    if (gmCallScript::BeginGlobal("OnLoadingScreenDestroy")) {
        gmCallScript::End();
    }
}

// 0x801F9090
bool SBLoadingModule::Start() {
    return true;
}

// 0x801F9098
bool SBLoadingModule::Update(float a_dt) {
    Viewport* fade = g_viewportManager->m_sky;
    if (fade == 0) {
        return false;
    }
    if (IsWaiting() && HideFullBackground()) {
        return true;
    }
    if (IsSkippable()) {
        if (IsDemoRunning(true)) {
            m_isSkipped = true;
        } else if (((SBLevel*)g_world)->IsVersusScreenSkipButtonDown(MENU_SKIP_VERSUS, true)) {
            m_isSkipped = true;
        }
    }
    switch (m_phase) {
    case PHASE_FADE_IN_WAIT:
        UpdateFadeIn(a_dt);
        break;
    case PHASE_FADING_IN:
        if (IsViewportFadeDone(fade)) {
            m_phase = PHASE_SHOWN;
        }
        break;
    case PHASE_SHOWN:
        UpdateLoaded(a_dt);
        break;
    case PHASE_REHEARSAL_MENU:
        UpdateRehearsalMenu(a_dt);
        break;
    case PHASE_FADING_OUT:
        UpdateFadeOut(a_dt);
        break;
    case PHASE_SEND_FINISHED:
        if (IsViewportFadeDone(fade) && SendFinished()) {
            m_list->RemoveModule(this);
            Stop();
            delete this;
            return false;
        }
        break;
    }
    if (m_isFinishing) {
        StartFadeOut();
    }
    if (m_mode == MODE_LOADING || m_mode == MODE_CONTINUE) {
        AnimateScreen(0.01f);
    }
    ResourceModule::Update(a_dt);
    return true;
}

// 0x801F92E4
bool SBLoadingModule::AnimateScreen(float a_minTime) {
    float elapsed = m_updateClock.Elapsed();
    if (elapsed < a_minTime) {
        return false;
    }
    m_updateClock.Restart();
    if (m_resourceCount != 0 && m_phase >= PHASE_SHOWN && m_isScreenMade) {
        DisplayLayout* screen = GetLayout();
        if (m_isFrontEnd) {
            if (gmCallScript::BeginGlobal("OnFrontEndLoadingScreenUpdate")) {
                int result = 0;
                gmCallScript::SetReturnInt(result);
                gmCallScript::AddParamUser(screen->GetScriptObject());
                gmCallScript::AddParamFloat(elapsed);
                if (m_tipCount < 2) {
                    if (m_tip < 0) {
                        if (m_tips.m_size == 0) {
                            CollectTips();
                        }
                        unsigned int count = m_tips.m_size;
                        if (count != 0) {
                            unsigned int picked = rand() % count;
                            m_tip = m_tips.m_data[picked];
                            m_tips.RemoveAt(picked);
                        }
                    }
                    gmCallScript::AddParamInt(m_tip);
                } else {
                    gmCallScript::AddParamInt(-1);
                }
                gmCallScript::End();
                if (result != 0) {
                    m_tip = -1;
                    m_tipCount++;
                }
                return true;
            }
        } else {
            if (gmCallScript::BeginGlobal("OnLoadingScreenUpdate")) {
                gmCallScript::AddParamUser(screen->GetScriptObject());
                gmCallScript::AddParamFloat(elapsed);
                gmCallScript::AddParamString(s_paneName);
                gmCallScript::End();
                return true;
            }
        }
    }
    return false;
}

// 0x801F9A18
void SBLoadingModule::UpdateRehearsalMenu(float a_dt) {
    if (!m_isMenuShown) {
        SBHUDisplayModule* hud = GetHUD();
        hud->m_topLayout = m_rehearsalMenu;
        m_widgets.m_background->SetAlpha(0.7f, 0.5f);
        m_isMenuShown = true;
    } else {
        int oldLock = g_menuNav.m_inputLock;
        g_menuNav.m_inputLock = INPUT_UNK1000000;
        g_menuNav.m_isEnabled = true;
        if (g_menuNav.IsPressed(MENU_DOWN)) {
            m_menuTree->TakeBranch(3);
        } else if (g_menuNav.IsPressed(MENU_UP)) {
            m_menuTree->TakeBranch(2);
        } else if (g_menuNav.IsPressed(MENU_SELECT) || g_menuNav.IsPressed(MENU_START)) {
            m_menuTree->Confirm();
        }
        g_menuNav.m_inputLock = oldLock;
    }
}

// 0x801F9B64
// Waits for the screen's resources, then fades it in
void SBLoadingModule::UpdateFadeIn(float a_dt) {
    Viewport* fade = g_viewportManager->m_sky;
    m_resourceSet.Update();
    bool ready = m_resourceUser.m_isLoaded || m_resourceUser.m_resourceSet == 0;
    if (gmCallScript::BeginGlobal("AreLoadingScreenResourcesLoaded")) {
        int result = 0;
        gmCallScript::SetReturnInt(result);
        gmCallScript::End();
        if (result == 0) {
            ready = false;
        }
    }
    bool idle = !IsLoadingResources();
    if (m_mode == MODE_STARTING) {
        if (ready && idle && IsViewportFadeDone(fade)) {
            SetMode(MODE_LOADING);
        }
    } else if (m_phase == PHASE_FADE_IN_WAIT) {
        if (!m_isScreenShown) {
            SBHUDisplayModule* hud = GetHUD();
            hud->SwitchLayout(s_layoutNameLoading, true);
            GetLayout()->SetFade(0.0f, 0.0f);
            m_isScreenShown = true;
        }
        if (ready && idle && IsViewportFadeDone(fade)) {
            fn_801FC5F8();
            m_phase = PHASE_FADING_IN;
            FadeViewportTo(fade, 0.225f, &m_fadeColor, 0);
            GetLayout()->SetFade(1.0f, 0.0f);
        }
    }
}

// 0x801F9EC0
// Starts the sound, and shows the continue prompt once it can
void SBLoadingModule::UpdateLoaded(float a_dt) {
    if (m_soundName.Length() != 0 && IsShown()) {
        g_world->m_sounds->LevelAdjustAllSounds(0.0f);
        m_sound = g_world->m_sounds->PlaySound(m_soundName, false, 0.0f);
        if (m_sound != 0) {
            SetSoundCallback(m_sound, ClearSoundCallback, &m_sound);
            m_sound->LevelAdjust(1.0f);
            m_soundName.Empty();
        }
    }
    if (m_mode == MODE_LOADING && IsRoomLoaded() && m_isLoadingScreenFinished) {
        SetMode(MODE_CONTINUE);
    }
}

// 0x801F9FA4
void SBLoadingModule::UpdateFadeOut(float a_dt) {
    Viewport* fade = g_viewportManager->m_sky;
    if (IsViewportFadeDone(fade)) {
        m_phase = PHASE_SEND_FINISHED;
        SBLoadingModuleColor color = m_fadeOutColor;
        color.alpha = 0.0f;
        DeleteScreen();
        FadeViewportTo(fade, 0.0f, &color, 0);
        SBHUDisplayModule* hud = GetHUD();
        if (hud != 0) {
            hud->m_topLayout = 0;
            for (unsigned int i = 0; i < m_pendingLayouts.m_size; i++) {
                hud->SwitchLayout(m_pendingLayouts.m_data[i], true);
            }
        }
        g_world->m_sounds->LevelAdjustAllSounds(1.0f);
    }
}

// 0x801FA0A8
bool SBLoadingModule::SendFinished() {
    Send("finished");
    m_phase = PHASE_DONE;
    if (g_activeScreen == 1) {
        Screen* screen = GetScreen(g_activeScreen);
        if (screen != 0 && IsShown()) {
            static_cast<SBGameScreen*>(screen)->ResetPauseMenuPadMask();
        }
    }
    if (m_isDeletedWhenDone) {
        return true;
    }
    return false;
}

// 0x801FA140
DisplayLayout* SBLoadingModule::GetLayout() {
    SBHUDisplayModule* hud = GetHUD();
    DisplayLayout* screen = hud->GetLayout(s_layoutNameLoading);
    return screen;
}

// 0x801FA1B0
SBHUDisplayModule* SBLoadingModule::GetHUD() {
    SBHUDisplayModule* hud = ::GetHUD();
    return hud;
}

// 0x801FA1D0
void SBLoadingModule::SetupPanes(DisplayLayout* a_screen) {
    int result = 0;
    unsigned int index = 0;
    do {
        String name;
        name.Format("%s%d", s_paneName, index);
        Widget* pane = a_screen->AddWidget(name.CStr(), WT_DUMMY, -1);
        pane->SetPosition(0.0f, 0.5f, 0.0f, 3);
        Vector2 size;
        size.x = 1.0f;
        size.y = 0.5f;
        pane->SetExtents(&size);
        pane->m_useLayout = false;
        if (gmCallScript::BeginGlobal("SetupLoadingScreenPane")) {
            gmCallScript::SetReturnInt(result);
            gmCallScript::AddParamUser(a_screen->GetScriptObject());
            gmCallScript::AddParamUser(pane->GetScriptObject());
            gmCallScript::AddParamInt(index);
            gmCallScript::AddParamString(m_texturePrefix.CStr());
            gmCallScript::AddParamInt(m_minigameNumber);
            gmCallScript::End();
        } else {
            result = 0;
        }
        pane->SetVisible(index == 0);
        for (int j = 0; j < (int)pane->m_children.m_size; j++) {
            pane->GetChildByIndex(j)->SetVisible(index == 0);
        }
        index++;
    } while (result != 0 && index < 10);
}

// 0x801FA6AC
bool SBLoadingModule::HideFullBackground() {
    ShowFullBackground(false);
    return false;
}

// The players' profiles
static inline SBGameData* GetProfiles() { return g_gameData; }

// 0x801FA6D4
// Sets the screen up for the new mode
void SBLoadingModule::SetMode(int a_mode) {
    if (m_mode == a_mode) {
        return;
    }
    m_mode = a_mode;
    DisplayLayout* screen = GetLayout();
    if (screen == 0) {
        return;
    }
    switch (m_mode) {
    case MODE_LOADING: {
        int titleGroup = 0;
        int titleIndex = 0;
        sscanf(m_titleId.CStr(), "%d-%d", &titleGroup, &titleIndex);
        int result = 1;
        if (m_isFrontEnd || m_isRewardsLevel || m_isMoviePlayerLevel) {
            if (gmCallScript::BeginGlobal("SetupBasicLoadingScreen")) {
                gmCallScript::SetReturnInt(result);
                gmCallScript::AddParamUser(screen->GetScriptObject());
                gmCallScript::AddParamInt(m_minigameNumber);
                gmCallScript::AddParamInt(titleGroup);
                gmCallScript::AddParamInt(titleIndex);
                gmCallScript::AddParamInt(m_screenType);
                gmCallScript::End();
            }
        } else {
            if (gmCallScript::BeginGlobal("SetupLoadingScreen")) {
                gmCallScript::SetReturnInt(result);
                gmCallScript::AddParamUser(screen->GetScriptObject());
                gmCallScript::AddParamInt(m_minigameNumber);
                gmCallScript::AddParamInt(titleGroup);
                gmCallScript::AddParamInt(titleIndex);
                gmCallScript::AddParamString(s_paneName);
                gmCallScript::AddParamInt(m_teamConfiguration);
                String text = GetTableString8("999-103");
                int highScore = 0;
                char levelName[0x40];
                if (m_minigameNumber < 10) {
                    sprintf(levelName, "mg_000%d", m_minigameNumber);
                } else if (m_minigameNumber < 100) {
                    sprintf(levelName, "mg_00%d", m_minigameNumber);
                } else if (m_minigameNumber < 1000) {
                    sprintf(levelName, "mg_0%d", m_minigameNumber);
                } else {
                    sprintf(levelName, "mg_%d", m_minigameNumber);
                }
                ScoreLimit* record = GetProfiles()->FindScoreLimit(GetMiniGameIndex(levelName));
                if (record != 0) {
                    highScore = (int)record->m_bestScore;
                }
                String highScoreText;
                highScoreText.Format("%s %d", text.CStr(), highScore);
                gmCallScript::AddParamString(highScoreText.CStr());
                gmCallScript::AddParamInt(m_screenType);
                gmCallScript::End();
                SetupPanes(screen);
            }
        }
        screen->Init();
        break;
    }
    case MODE_CONTINUE:
        if (!m_isRewardsLevel && !m_isFrontEnd && !m_isMoviePlayerLevel) {
            int result = 1;
            if (gmCallScript::BeginGlobal("SetupLoadingScreenContinue")) {
                gmCallScript::SetReturnInt(result);
                gmCallScript::AddParamUser(screen->GetScriptObject());
                gmCallScript::AddParamInt(m_minigameNumber);
                gmCallScript::End();
            }
            screen->Init();
        }
        break;
    }
}

// 0x801FB314
bool SBLoadingModule::Draw(float a_dt) {
    return true;
}

// 0x801FB31C
bool SBLoadingModule::Stop() {
    SetAnimatesWhileLoading(false);
    if (m_sound != 0) {
        SetSoundCallback(m_sound, 0, 0);
        m_sound->Stop(0.0f, false);
        m_sound = 0;
    }
    DeleteScreen();
    ResourceModule::Stop();
    return true;
}

// 0x801FB390
void SBLoadingModule::DeleteScreen() {
    SetAnimatesWhileLoading(false);
    if (m_isScreenMade) {
        SBHUDisplayModule* hud = GetHUD();
        if (hud != 0) {
            hud->RemoveLayout(s_layoutNameLoading);
            m_isScreenMade = false;
        }
    }
}

// 0x801FB41C
bool SBLoadingModule::IsFadedOut() {
    if (m_phase == PHASE_SEND_FINISHED) {
        Viewport* fade = g_viewportManager->m_sky;
        if (fade != 0) {
            return IsViewportFadeDone(fade);
        }
        return true;
    }
    return false;
}

// 0x801FB468
void SBLoadingModule::FinishLoading(bool a_deleteWhenDone) {
    SetMode(MODE_FINISHED);
    m_isFinishing = true;
    m_isDeletedWhenDone = a_deleteWhenDone;
}

// 0x801FB4B0
// Once the loading screen is finished
void SBLoadingModule::StartFadeOut() {
    if (m_isFinishing && m_isLoadingScreenFinished) {
        m_isFinishing = false;
        m_phase = PHASE_FADING_OUT;
        Viewport* fade = g_viewportManager->m_sky;
        if (fade != 0) {
            FadeViewportTo(fade, 0.45f, &m_fadeOutColor, 0);
        }
        SBLevel* world = (SBLevel*)g_world;
        world->SetZonesCanStart(true);
        world->m_isScoringDisabled = m_isRehearsal;
    }
}

// 0x801FB540
void SBLoadingModule::ShowFullBackground(bool a_show) {
    SBHUDisplayModule* hud = GetHUD();
    char layoutName[] = "BackgroundLayout";
    char paneName[] = "FullBackground";
    DisplayLayout* screen = hud->GetLayout(layoutName);
    if (screen == 0) {
        if (!a_show) {
            return;
        }
        screen = hud->AddLayout(layoutName, String::EmptyString());
        TextureWidget* sprite = static_cast<TextureWidget*>(screen->AddWidget(paneName, WT_TEXTURE, -1));
        sprite->SetTexture(g_blackTextureName);
        sprite->SetTextureUV(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
        sprite->m_justify = JT_MIDDLE_CENTER;
        sprite->SetPosition(0.5f, 0.5f, 0.0f, 3);
        Vector2 size;
        size.x = 1.2f;
        size.y = 1.2f;
        sprite->SetExtents(&size);
        sprite->SetAlpha(0.0f, 0.0f);
        sprite->m_useLayout = false;
        sprite->Init();
        sprite->SetVisible(false);
    }
    Widget* sprite = screen->GetWidget(paneName);
    if (a_show != sprite->m_isVisible) {
        if (a_show) {
            sprite->SetAlpha(0.0f, 0.0f);
            sprite->SetAlpha(g_menuBackgroundAlpha, g_menuBackgroundFadeTime);
            if (hud->m_topLayout == 0) {
                hud->m_topLayout = screen;
            }
        } else if (screen == hud->m_topLayout) {
            hud->m_topLayout = 0;
        }
        sprite->SetVisible(a_show);
    }
}

// 0x801FB80C
bool SBLoadingModule::StartForLevel(const char* a_levelName, int a_screenId) {
    if (!ResourceModule::Start()) {
        return false;
    }
    m_screenId = a_screenId;
    m_stringFile = String(a_levelName) + ".str";
    if (!LoadStringTable(m_stringFile.CStr())) {
        m_stringFile.Empty();
    }
    for (unsigned int i = 0; i < ARRAY_SIZEU(s_fontNames); i++) {
        if (LoadFont(s_fontNames[i])) {
            m_isFontLoaded[i] = true;
        } else {
            m_isLoadFailed = true;
        }
    }
    SBHUDisplayModule* hud = GetHUD();
    hud->AddLayout(s_layoutNameLoading, String::EmptyString());
    m_isScreenMade = true;
    String name(a_levelName);
    if (!strcmp(name.CStr(), "mg_1004") || !strcmp(name.CStr(), "mg_1005") ||
        !strcmp(name.CStr(), "mg_1006") || !strcmp(name.CStr(), "mg_1007")) {
        m_isRewardsLevel = true;
    } else if (!strcmp(name.CStr(), "mg_1008")) {
        m_isMoviePlayerLevel = true;
    }
    m_isFrontEnd = a_screenId == 0;
    m_isDeletedWhenDone = false;
    if (!LoadBootScript()) {
        m_isLoadFailed = true;
    }
    if (name.FindFirst("intro") == 0 || name.FindFirst("outro") == 0 ||
        name.FindFirst("credits") == 0) {
        unk8D = false;
        if (name.FindFirst("credits") == 0) {
            unk8C = true;
        } else {
            unk8C = false;
        }
        m_soundName.Empty();
    } else {
        unk8D = true;
        unk8C = true;
    }
    if (a_levelName != 0) {
        const char* underscore = strchr(a_levelName, '_');
        if (underscore != 0) {
            m_minigameNumber = atoi(underscore + 1);
            m_numberText.Format("%d", m_minigameNumber);
            m_paddedNumberText.Format("%04d", m_minigameNumber);
        }
        MiniGameInfo* info = GetMiniGame(GetMiniGameIndex(a_levelName));
        m_titleId = info->m_nameTextId;
        m_teamConfiguration = info->m_teamConfiguration;
        m_texturePrefix.Format("tx8_load_%04d_", m_minigameNumber);
    }
    if (m_isMoviePlayerLevel) {
        m_screenType = 12;
    } else if (m_isRewardsLevel) {
        m_screenType = 10;
    } else if (m_isFrontEnd) {
        m_screenType = 11;
    } else if (IsTieBreaker(a_levelName)) {
        m_screenType = 9;
    } else if (IsBonusGame(a_levelName)) {
        m_screenType = 8;
    } else {
        m_screenType = GetLoadingScreenType(a_levelName);
    }
    SetPriorityLoading(true);
    if (gmCallScript::BeginGlobal("CollectLoadingScreenResources")) {
        gmCallScript::SetReturnInt(m_resourceCount);
        if (m_isRewardsLevel || m_isFrontEnd || m_isMoviePlayerLevel) {
            gmCallScript::AddParamInt(0);
        } else {
            gmCallScript::AddParamInt(10);
        }
        gmCallScript::AddParamString(m_texturePrefix.CStr());
        gmCallScript::AddParamInt(m_screenType);
        gmCallScript::End();
    }
    SetPriorityLoading(false);
    m_resourceDesc.m_name = "";
    m_resourceDesc.m_items = m_resources.m_data;
    m_resourceDesc.m_count = m_resources.m_size;
    m_resourceSet.SetDesc(&m_resourceDesc);
    m_resourceUser.TakeResources(&m_resourceSet);
    m_resourceUser.LoadResources();
    CreateRehearsalMenu();
    if (g_viewportManager->m_sky != 0) {
        SBLoadingModuleColor color = m_fadeColor;
        color.alpha = 1.0f;
        FadeViewportTo(g_viewportManager->m_sky, 0.0f, &color, 0);
    }
    m_phase = PHASE_FADE_IN_WAIT;
    SetAnimatesWhileLoading(true);
    if (m_isFrontEnd) {
        CollectTips();
    }
    return true;
}

// 0x801FBFFC
// The tips are strings 999-900 up to the first one missing
void SBLoadingModule::CollectTips() {
    m_tips.Resize(0);
    for (int i = 900; i < 1000; i++) {
        String name;
        name.Format("999-%03d", i);
        const unsigned short* text = 0;
        if (GetTableString(name.CStr(), &text, 0)) {
            m_tips.Add(i);
        } else {
            break;
        }
    }
}

// 0x801FC110
void SBLoadingModule::SetAnimatesWhileLoading(bool a_animates) {
    void (*callback)();
    if (a_animates) {
        callback = DrawLoadingFrame;
    } else {
        callback = 0;
    }
    g_fontLoadCallback = callback;
}

// 0x801FC12C
int SBLoadingModule::GetScreenSlot() {
    return GetScreenSlotFor(m_screenId);
}

// 0x801FC150
void SBLoadingModule::CreateRehearsalMenu() {
    SBHUDisplayModule* hud = GetHUD();
    m_rehearsalMenu = hud->AddLayout(s_rehearsalLayoutName, String::EmptyString());
    m_rehearsalMenu->m_enterTransition = 1;
    m_rehearsalMenu->m_exitTransition = 2;
    m_rehearsalMenu->m_displayModule = hud;
    m_rehearsalMenu->m_justify = JT_MIDDLE_CENTER;
    m_widgets.m_background = static_cast<TextureWidget*>(m_rehearsalMenu->AddWidget("FullBackground", WT_TEXTURE, -1));
    m_widgets.m_background->SetTexture(s_backgroundTextureName);
    m_widgets.m_background->SetTextureUV(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
    m_widgets.m_background->m_justify = JT_MIDDLE_CENTER;
    m_widgets.m_background->SetPosition(0.5f, 0.5f, 0.0f, 3);
    Vector2 size;
    size.x = 1.4f;
    size.y = 1.4f;
    m_widgets.m_background->SetExtents(&size);
    m_widgets.m_background->SetAlpha(0.0f, 0.0f);
    m_widgets.m_background->m_useLayout = false;
    m_widgets.m_background->Init();
    m_widgets.m_background->Update(0.0f);
    m_widgets.m_panel = m_rehearsalMenu->AddWidget(s_emptyName, WT_TEXTURE, -1);
    static_cast<TextureWidget*>(m_widgets.m_panel)->SetTexture(s_waterTextureName);
    m_widgets.m_panel->m_justify = JT_MIDDLE_CENTER;
    m_widgets.m_panel->SetPosition(0.5f, 0.5f, 0.0f, 3);
    m_widgets.m_panel->m_useLayout = false;
    Vector2 panelSize;
    panelSize.x = 0.75f;
    panelSize.y = 0.5f;
    m_widgets.m_panel->SetExtents(&panelSize);
    m_menuTree = static_cast<MenuTreeWidget*>(m_rehearsalMenu->AddWidget(s_emptyName, WT_MENU_TREE, -1));
    for (int i = 0; i < ARRAY_SIZE(m_widgets.m_items); i++) {
        String name;
        name.Format("RM_%d", i);
        TextWidget* item =
            static_cast<TextWidget*>(m_rehearsalMenu->AddWidget(name, WT_TEXT, -1));
        item->SetFont(s_rehearsalFontName);
        item->SetTextId(g_rehearsalTextIds[i]);
        item->m_justify = JT_MIDDLE_CENTER;
        m_menuTree->FindOrAddState(item);
        m_menuTree->SetOnEnter(item, MenuCallback(DefaultOnWidgetFocus, item));
        m_menuTree->SetOnLeave(item, MenuCallback(DefaultOnWidgetLoseFocus, item));
        m_widgets.m_items[i] = item;
    }
    LinkLoadingMenuItems(m_menuTree, m_widgets.m_items, ARRAY_SIZE(m_widgets.m_items));
    m_rehearsalMenu->Init();
    m_menuTree->CallAllOnLeave();
    m_menuTree->GoTo(m_widgets.m_items[0]);
    m_menuTree->SetOnConfirm(m_widgets.m_items[1], MenuCallback(OnChooseRehearsal, this));
    m_menuTree->SetOnConfirm(m_widgets.m_items[0], MenuCallback(OnChooseNormal, this));
}

// 0x801FC570
void OnChooseRehearsal(void* a_data) {
    ((SBLoadingModule*)a_data)->ChooseRehearsal(1);
}

// 0x801FC594
void OnChooseNormal(void* a_data) {
    ((SBLoadingModule*)a_data)->ChooseRehearsal(0);
}

// 0x801FC5B8
void SBLoadingModule::ChooseRehearsal(int a_choice) {
    switch (a_choice) {
    case 1:
        m_isRehearsal = true;
        break;
    case 0:
        m_isRehearsal = false;
        break;
    }
    m_phase = PHASE_SHOWN;
    m_isChosen = true;
}

// 0x801FC5F8
void SBLoadingModule::fn_801FC5F8() {
}

// 0x801FC5FC
// Whether the current room has loaded
bool SBLoadingModule::IsRoomLoaded() {
    int zone = g_world->GetFirstWaitingZoneIndex();
    if (zone < 0) {
        return true;
    }
    Zone* room = g_world->m_zones[zone];
    if (room != 0 && room->IsFullyLoaded()) {
        return true;
    }
    return false;
}

// The fade over the whole screen
static inline Viewport* GetFadeView() { return g_viewportManager->m_sky; }

// 0x801FC66C
// Draws a frame of the loading screen while files load
inline void DrawLoadingFrame() {
    static bool busy = false;
    if (!busy) {
        busy = true;
        Screen* screen = GetScreen(g_activeScreen);
        if (screen != 0) {
            SBLoadingModule* module = static_cast<SBLoadingModule*>(
                screen->GetModule("SBLoadingModule"));
            if (module != 0 && module->m_isScreenMade && module->AnimateScreen(0.05f)) {
                Viewport* fade = GetFadeView();
                SBHUDisplayModule* hud = GetHUD();
                if (fade->BeginDraw(g_rwCamera)) {
                    hud->Draw(0.01f);
                    fade->EndDraw();
                    RwCameraShowRaster(g_rwCamera, 0, 0);
                }
            }
        }
        busy = false;
    }
}

// 0x801FC768
bool IsLoadingScreenUp() {
    Screen* screen = GetScreen(g_activeScreen);
    if (screen != 0) {
        SBLoadingModule* module = static_cast<SBLoadingModule*>(
            screen->GetModule("SBLoadingModule"));
        if (module != 0 && !module->IsFadedOut()) {
            return true;
        }
    }
    return false;
}

// 0x801FC7F0
bool ShowBootLoadingScreen(unsigned int a_frameCount) {
    if (g_rwCamera == 0) {
        return false;
    }
    RwCamera* camera = g_rwCamera;
    if (!LoadFont(s_bootFontName)) {
        return false;
    }
    if (!LoadStringTable(s_bootStringFile)) {
        UnloadFont(s_bootFontName);
        return false;
    }
    SetTextFont(s_bootFontName);
    RwRGBA color = {0, 0, 0, 0};
    color.alpha = 0xFF;
    float textX = camera->frameBuffer->width;
    textX = textX - (1.0f - 0.844f) / 2.0f * textX;
    float textY = camera->frameBuffer->height;
    textY = textY - (1.0f - 0.808f) / 2.0f * textY - 5.0f;
    String text = GetTableString8("997-100");
    SetTextScale(1.2f);
    SetLetterSpacing(1);
    for (unsigned int i = 0; i < a_frameCount; i++) {
        // RenderWare's clear flags: the picture
        RwCameraClear(camera, &color, 1);
        SetTextCamera(camera);
        QueueString(text.CStr(), 2, textX, textY);
        DrawText(true);
        RwCameraShowRaster(camera, 0, 0);
    }
    SetTextScale(1.0f);
    SetLetterSpacing(0);
    UnloadStringTable(s_bootStringFile);
    UnloadFont(s_bootFontName);
    return true;
}

// 0x801FC9DC
void FreeBootLoadingScreen() {
    if (g_bootLoadingMemory != 0) {
        free(g_bootLoadingMemory);
        g_bootLoadingMemory = 0;
    }
}

// 0x801FCA10
bool SBLoadingModule::MayFinish() {
    if (IsLoaded(true)) {
        if (m_isChosen) {
            return true;
        }
        bool showMenu = true;
        if (g_skipRehearsalMenu || IsDemoRunning(true) || m_isRewardsLevel || m_isMoviePlayerLevel || m_isFrontEnd ||
            g_gameData->m_profileType == 2) {
            showMenu = false;
        }
        m_isRehearsal = false;
        if (showMenu) {
            m_phase = PHASE_REHEARSAL_MENU;
            return false;
        }
        return true;
    }
    return false;
}

// 0x801FCAE8
bool SBLoadingModule::IsLoaded(bool a_waitForPlayer) {
    if (m_phase >= PHASE_SHOWN) {
        if (IsLoadingResources()) {
            return false;
        }
        if (!IsRoomLoaded()) {
            return false;
        }
        if (!a_waitForPlayer) {
            return true;
        }
        if (m_isRewardsLevel || m_isFrontEnd || m_isMoviePlayerLevel) {
            return true;
        }
        return m_isLoadFailed || m_isSkipped;
    }
    return false;
}

// 0x801FCC04
LoadingScreen::LoadingScreen() {
    m_hud = 0;
    m_screenId = -1;
    m_loading = 0;
}

// 0x801FCC68
bool LoadingScreen::Start() {
    m_loading = new SBLoadingModule;
    AddModule(m_loading, "SBLoadingModule");
    SetModuleUpdateEnabled(m_loading, true);
    SetModuleDrawEnabled(m_loading, true);
    return ModuleList::Start();
}

// 0x801FCD24
void LoadingScreen::CreateModules() {
    m_hud = new SBHUDisplayModule;
    AddModule(m_hud, "HUD");
}

// Stand-in for stripped code that used these strings
static void dummy(const char** a_out) {
    char first[] = "BLS_Layout";
    a_out[0] = first;
    a_out[1] = "PreLoadingText";
    a_out[2] = "999-100";
    a_out[3] = "sbloadingheader.fon";
}

// 0x801FCD98
// Shows the loading screen until the screen it goes to is ready
bool LoadingScreen::Update(float a_dt) {
    if (m_loading != 0 && m_loading->m_phase >= SBLoadingModule::PHASE_SHOWN) {
        int id = m_screenId;
        DrawLoadingFrame();
        g_loadingScreenId = m_screenId;
        if (SwitchScreen(GetSlot())) {
            DrawLoadingFrame();
            if (!LoadLevelData(id)) {
                SetNextLevel(0);
            }
            g_loadingScreenId = -1;
            return true;
        }
        g_loadingScreenId = -1;
    }
    ModuleList::Update(a_dt);
    return true;
}

// 0x801FD004
bool LoadingScreen::Draw(float a_dt) {
    return ModuleList::Draw(a_dt);
}

// 0x801FD024
bool LoadingScreen::Stop() {
    ModuleList::Stop();
    if (m_hud != 0) {
        RemoveModule(m_hud);
        if (m_hud != 0) {
            delete m_hud;
            m_hud = 0;
        }
        m_hud = 0;
    }
    if (m_loading != 0) {
        RemoveModule(m_loading);
        if (m_loading != 0) {
            delete m_loading;
            m_loading = 0;
        }
        m_loading = 0;
    }
    return true;
}

// 0x801FD0E4
bool LoadingScreen::ShowFor(int a_screen) {
    m_screenId = a_screen;
    return m_loading->StartForLevel(GetMiniGame(a_screen)->m_id, a_screen);
}

// 0x801FD134
int LoadingScreen::GetSlot() const {
    return GetScreenSlotFor(m_screenId);
}

// 0x801FD158
int GetScreenSlotFor(int a_screenId) {
    int slot = 1;
    if (a_screenId == 0) {
        slot = 2;
    }
    return slot;
}

// 0x801FD16C
SBLoadingModule* LoadingScreen::TakeLoadingModule() {
    if (m_loading != 0) {
        RemoveModule(m_loading);
        SBLoadingModule* module = m_loading;
        m_loading = 0;
        return module;
    }
    return 0;
}

// 0x801FD1B8
SBHUDisplayModule* LoadingScreen::TakeHUD() {
    if (m_hud != 0) {
        RemoveModule(m_hud);
        SBHUDisplayModule* hud = m_hud;
        m_hud = 0;
        return hud;
    }
    return 0;
}

// 0x801FD204
int LoadingScreen::GetOwnSlot() {
    return 6;
}

// 0x801FD20C
void LinkLoadingMenuItems(MenuTreeWidget* a_menu, Widget** a_items, unsigned int a_count) {
    for (unsigned int i = 1; i <= a_count; i++) {
        Widget* item = a_items[i - 1];
        Widget* next = i >= a_count ? a_items[0] : a_items[i];
        a_menu->SetBranch(item, 3, next);
        a_menu->SetBranch(next, 2, item);
    }
}
